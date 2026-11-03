#include "MVMeleeComponent.h"

#include "MVCharacter.h"
#include "MVHealthComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

UMVMeleeComponent::UMVMeleeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UMVMeleeComponent::BeginPlay()
{
	Super::BeginPlay();
	PreviousLocation = GetOwner()->GetActorLocation();
}

void UMVMeleeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelAttack();
	Super::EndPlay(EndPlayReason);
}

double UMVMeleeComponent::Time() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

bool UMVMeleeComponent::RequestAttack()
{
	const AMVCharacter* MVCharacter = Cast<AMVCharacter>(GetOwner());
	if (!MVCharacter || !MVCharacter->CanRequestAttack() || !FMath::IsFinite(WindupTime)
		|| !FMath::IsFinite(ActiveTime) || !FMath::IsFinite(RecoveryTime)
		|| !FMath::IsFinite(InputBufferTime) || !FMath::IsFinite(ForwardOffset) || HitHalfExtent.ContainsNaN())
	{
		return false;
	}
	if (IsAttacking())
	{
		BufferedUntil = Time() + FMath::Max(0.0f, InputBufferTime);
	}
	else
	{
		StartAttack();
	}
	return true;
}

void UMVMeleeComponent::StartAttack()
{
	const AMVCharacter* MVCharacter = CastChecked<AMVCharacter>(GetOwner());
	StartedAt = Time();
	BufferedUntil = -1.0;
	CurrentWindup = FMath::Max(0.0f, WindupTime);
	CurrentActive = FMath::Max(0.001f, ActiveTime);
	CurrentDuration = CurrentWindup + CurrentActive + FMath::Max(0.0f, RecoveryTime);
	AttackFacing = MVCharacter->GetFacingSign();
	PreviousElapsed = 0.0f;
	PreviousLocation = MVCharacter->GetActorLocation();
	HitTargets.Reset();
	LastHitSpawnIds.Reset();
	OnAttackStarted.Broadcast();
}

void UMVMeleeComponent::CancelAttack()
{
	StartedAt = -1.0;
	BufferedUntil = -1.0;
	HitTargets.Reset();
	LastHitSpawnIds.Reset();
}

EMVMeleePhase UMVMeleeComponent::GetPhase() const
{
	if (!IsAttacking()) { return EMVMeleePhase::Idle; }
	const double Elapsed = Time() - StartedAt;
	if (Elapsed < CurrentWindup) { return EMVMeleePhase::Windup; }
	if (Elapsed < CurrentWindup + CurrentActive) { return EMVMeleePhase::Active; }
	return EMVMeleePhase::Recovery;
}

float UMVMeleeComponent::GetPhaseProgress() const
{
	const float Elapsed = static_cast<float>(Time() - StartedAt);
	switch (GetPhase())
	{
	case EMVMeleePhase::Windup:
		return FMath::Clamp(Elapsed / FMath::Max(0.001f, CurrentWindup), 0.0f, 1.0f);
	case EMVMeleePhase::Active:
		return FMath::Clamp((Elapsed - CurrentWindup) / CurrentActive, 0.0f, 1.0f);
	case EMVMeleePhase::Recovery:
		return FMath::Clamp((Elapsed - CurrentWindup - CurrentActive) /
			FMath::Max(0.001f, CurrentDuration - CurrentWindup - CurrentActive), 0.0f, 1.0f);
	default:
		return 0.0f;
	}
}

void UMVMeleeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const FVector Location = GetOwner()->GetActorLocation();
	if (IsAttacking())
	{
		const double AttackStartedAt = StartedAt;
		const float Elapsed = static_cast<float>(Time() - StartedAt);
		const float Begin = FMath::Max(PreviousElapsed, CurrentWindup);
		const float End = FMath::Min(Elapsed, CurrentWindup + CurrentActive);
		if (End > Begin)
		{
			// Clip the travelled segment to the active interval, including a frame
			// that crosses the entire hit window.
			const float Span = FMath::Max(0.000001f, Elapsed - PreviousElapsed);
			ResolveHits(FMath::Lerp(PreviousLocation, Location, (Begin - PreviousElapsed) / Span),
				FMath::Lerp(PreviousLocation, Location, (End - PreviousElapsed) / Span));
			// Damage callbacks may synchronously reset/end this attack or start a fresh one.
			if (!IsAttacking() || StartedAt != AttackStartedAt) { return; }
		}
		PreviousElapsed = Elapsed;
		if (IsAttacking() && Elapsed >= CurrentDuration)
		{
			const bool bBuffered = BufferedUntil >= Time();
			StartedAt = -1.0;
			BufferedUntil = -1.0;
			// A buffered intent must pass the current Character and component admission again.
			if (bBuffered) { RequestAttack(); }
		}
	}
	PreviousLocation = Location;
}

void UMVMeleeComponent::ResolveHits(const FVector& From, const FVector& To)
{
	const double AttackStartedAt = StartedAt;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MVMelee), false, GetOwner());
	const FVector Offset(AttackFacing * FMath::Max(0.0f, ForwardOffset), 0.0f, 0.0f);
	const FVector Extent = HitHalfExtent.GetAbs().ComponentMax(FVector(1.0f));
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, From + Offset, To + Offset, FQuat::Identity,
		Objects, FCollisionShape::MakeBox(Extent), Query);
	TArray<UMVHealthComponent*> Targets;
	for (const FHitResult& Hit : Hits)
	{
		AActor* TargetActor = Hit.GetActor();
		UMVHealthComponent* Health = TargetActor ? TargetActor->FindComponentByClass<UMVHealthComponent>() : nullptr;
		if (Health && Health->SpawnId > 0 && !Targets.Contains(Health))
		{
			Targets.Add(Health);
			// Damageable actors do not occlude each other; world geometry still does.
			Query.AddIgnoredActor(TargetActor);
		}
	}
	Targets.Sort([](const UMVHealthComponent& A, const UMVHealthComponent& B) { return A.SpawnId < B.SpawnId; });
	for (int32 Index = 0; Index < Targets.Num(); ++Index)
	{
		if (!IsAttacking() || StartedAt != AttackStartedAt) { return; }
		UMVHealthComponent* Health = Targets[Index];
		const bool bDuplicateId = (Index > 0 && Targets[Index - 1]->SpawnId == Health->SpawnId)
			|| (Index + 1 < Targets.Num() && Targets[Index + 1]->SpawnId == Health->SpawnId);
		if (bDuplicateId || !IsValid(Health) || !Health->IsAlive() || HitTargets.Contains(Health)) { continue; }
		const FVector TargetLocation = Health->GetOwner()->GetActorLocation();
		if ((TargetLocation.X - To.X) * AttackFacing <= 0.0f) { continue; }
		FHitResult Obstruction;
		if (GetWorld()->LineTraceSingleByChannel(Obstruction, To, TargetLocation, ECC_Visibility, Query)) { continue; }
		const FVector ImpactPoint = TargetLocation - FVector(AttackFacing * 25.0f, 0.0f, 0.0f);
		if (Health->ReceiveHit(FMath::Max(1, Damage), ImpactPoint))
		{
			if (!IsAttacking() || StartedAt != AttackStartedAt) { return; }
			HitTargets.Add(Health);
			LastHitSpawnIds.Add(Health->SpawnId);
			OnHit.Broadcast(Health, ImpactPoint);
		}
	}
}
