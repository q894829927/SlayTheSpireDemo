#include "NMCombatComponent.h"
#include "NMCharacter.h"
#include "NMCharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogNMCombat, Log, All);

UNMCombatComponent::UNMCombatComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	AttackMontage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Anims/AM_NMLunge"));
}

void UNMCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	Character = CastChecked<ANMCharacter>(GetOwner());
	// Socket sampling follows this frame's pose, including dedicated-server bone refresh.
	AddTickPrerequisiteComponent(Character->GetMesh());
	if (Action.bActive) { ApplyAction(); }
}

void UNMCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UNMCombatComponent, Action);
	DOREPLIFETIME(UNMCombatComponent, Health);
	DOREPLIFETIME(UNMCombatComponent, HitsReceived);
	DOREPLIFETIME(UNMCombatComponent, HitsDealt);
}

double UNMCombatComponent::ServerTime() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void UNMCombatComponent::RequestAttack() { ServerRequestAttack(); }
void UNMCombatComponent::RequestCancel() { ServerRequestCancel(); }

void UNMCombatComponent::ServerRequestAttack_Implementation()
{
	auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	if (Action.bActive || !Movement->IsMovingOnGround()) { return; }
	// A slide may become an attack only where the standing attack actually fits.
	Movement->UnCrouch(false);
	if (Character->bIsCrouched) { return; }
	++Action.Sequence;
	Action.bActive = true;
	Action.ServerStartTime = ServerTime();
	Action.EndReason = ENMAttackEnd::None;
	HitActors.Reset();
	PreviousHand = Character->GetMesh()->GetSocketLocation(TEXT("hand_r"));
	ApplyAction();
	Character->ForceNetUpdate();
	UE_LOG(LogNMCombat, Log, TEXT("Start %s seq=%u time=%.3f"), *Character->GetName(), Action.Sequence, Action.ServerStartTime);
}

void UNMCombatComponent::ServerRequestCancel_Implementation()
{
	FinishAttack(ENMAttackEnd::Cancelled);
}

void UNMCombatComponent::OnRep_Action()
{
	// Initial component replication can precede BeginPlay.
	if (Character) { ApplyAction(); }
}

void UNMCombatComponent::ApplyAction()
{
	auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance();
	Movement->SetCombatMovementLocked(Action.bActive);
	SetComponentTickEnabled(Character->HasAuthority() && Action.bActive);
	if (!Action.bActive)
	{
		Anim->Montage_Stop(0.f, AttackMontage);
		return;
	}
	if (PlayingSequence == Action.Sequence) { return; }
	PlayingSequence = Action.Sequence;
	const float Elapsed = FMath::Max(0., ServerTime() - Action.ServerStartTime);
	if (Elapsed >= AttackMontage->GetPlayLength()) { return; }
	Movement->StopMovementImmediately();
	Anim->Montage_Play(AttackMontage, 1.f, EMontagePlayReturnType::MontageLength, Elapsed);
	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::MontageEnded, Action.Sequence);
	Anim->Montage_SetEndDelegate(EndDelegate, AttackMontage);
}

void UNMCombatComponent::MontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Sequence)
{
	if (Character->HasAuthority() && Action.bActive && Action.Sequence == Sequence)
	{
		FinishAttack(bInterrupted ? ENMAttackEnd::Interrupted : ENMAttackEnd::Completed);
	}
}

void UNMCombatComponent::FinishAttack(ENMAttackEnd Reason)
{
	if (!Action.bActive) { return; }
	Action.bActive = false;
	Action.EndReason = Reason;
	ApplyAction();
	HitActors.Reset();
	Character->ForceNetUpdate();
	UE_LOG(LogNMCombat, Log, TEXT("End %s seq=%u reason=%d mode=%d"), *Character->GetName(), Action.Sequence, int32(Reason), int32(Character->GetCharacterMovement()->MovementMode));
}

void UNMCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TRACE_CPUPROFILER_EVENT_SCOPE(NM_ServerMeleeSweep);
	const FVector Hand = Character->GetMesh()->GetSocketLocation(TEXT("hand_r"));
	const float Position = Character->GetMesh()->GetAnimInstance()->Montage_GetPosition(AttackMontage);
	if (Position >= HitWindowStart && Position <= HitWindowEnd)
	{
		TArray<FHitResult> Hits;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NMMelee), false, Character);
		GetWorld()->SweepMultiByChannel(Hits, PreviousHand, Hand, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(HitRadius), Params);
		for (const FHitResult& Hit : Hits)
		{
			ANMCharacter* Target = Cast<ANMCharacter>(Hit.GetActor());
			if (Target && !HitActors.Contains(Target))
			{
				HitActors.Add(Target);
				++HitsDealt;
				Target->Combat->ReceiveHit(*this);
			}
		}
	}
	PreviousHand = Hand;
}

void UNMCombatComponent::ReceiveHit(const UNMCombatComponent& Attacker)
{
	check(Character->HasAuthority());
	Health = FMath::Max(0.f, Health - Attacker.Damage);
	++HitsReceived;
	FinishAttack(ENMAttackEnd::Interrupted);
	const FVector Away = (Character->GetActorLocation() - Attacker.Character->GetActorLocation()).GetSafeNormal2D();
	Character->LaunchCharacter(Away * 220.f + FVector(0,0,240), true, true);
	Character->ForceNetUpdate();
	UE_LOG(LogNMCombat, Log, TEXT("Hit %s -> %s seq=%u health=%.0f received=%d"), *Attacker.Character->GetName(), *Character->GetName(), Attacker.Action.Sequence, Health, HitsReceived);
}
