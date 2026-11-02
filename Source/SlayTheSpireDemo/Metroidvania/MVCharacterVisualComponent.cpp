#include "MVCharacterVisualComponent.h"

#include "MVAnimInstance.h"
#include "MVCharacter.h"
#include "MVHealthComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

UMVCharacterVisualComponent::UMVCharacterVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

USceneComponent* UMVCharacterVisualComponent::MakeJoint(const TCHAR* Name, USceneComponent* Parent)
{
	USceneComponent* Joint = NewObject<USceneComponent>(Character, FName(Name));
	Character->AddInstanceComponent(Joint);
	Joint->SetupAttachment(Parent);
	Joint->RegisterComponent();
	return Joint;
}

UStaticMeshComponent* UMVCharacterVisualComponent::MakeMesh(const TCHAR* Name, USceneComponent* Parent,
	UStaticMesh* Shape, const FVector& Location, const FVector& Scale, UMaterialInterface* Material)
{
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Character, FName(Name));
	Character->AddInstanceComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(Parent);
	Mesh->SetStaticMesh(Shape);
	Mesh->SetRelativeLocation(Location);
	Mesh->SetRelativeScale3D(Scale);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	if (Material) { Mesh->SetMaterial(0, Material); }
	Mesh->RegisterComponent();
	return Mesh;
}

UMaterialInstanceDynamic* UMVCharacterVisualComponent::MakeMaterial(const FLinearColor& Tint, float Emissive)
{
	if (!Surface) { return nullptr; }
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Surface, this);
	Material->SetVectorParameterValue(TEXT("Tint"), Tint);
	Material->SetScalarParameterValue(TEXT("Emissive"), Emissive);
	return Material;
}

void UMVCharacterVisualComponent::BeginPlay()
{
	Super::BeginPlay();
	Character = Cast<AMVCharacter>(GetOwner());
	if (!Character)
	{
		SetComponentTickEnabled(false);
		return;
	}
	Surface = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Materials/M_MV3CSurface"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInstanceDynamic* Grip = MakeMaterial(FLinearColor(0.035f, 0.025f, 0.02f));
	UMaterialInstanceDynamic* Brass = MakeMaterial(FLinearColor(0.65f, 0.35f, 0.09f));
	UMaterialInstanceDynamic* Steel = MakeMaterial(FLinearColor(0.52f, 0.6f, 0.68f), 0.04f);
	ArcMaterial = MakeMaterial(FLinearColor(1.0f, 0.6f, 0.2f), 1.5f);
	SparkMaterial = MakeMaterial(FLinearColor(1.0f, 0.85f, 0.45f), 3.0f);
	VisualRoot = MakeJoint(TEXT("MVVisualRoot"), Character->GetRootComponent());
	USkeletalMeshComponent* Body = Character->GetMesh();
	Sword = MakeJoint(TEXT("MVSword"), Body);
	Sword->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, TEXT("hand_r"));
	if (const USkeletalMesh* BodyMesh = Body->GetSkeletalMeshAsset())
	{
		const FReferenceSkeleton& Skeleton = BodyMesh->GetRefSkeleton();
		const int32 Middle = Skeleton.FindBoneIndex(TEXT("middle_01_r"));
		const int32 Hand = Skeleton.FindBoneIndex(TEXT("hand_r"));
		if (Middle != INDEX_NONE && Hand != INDEX_NONE)
		{
			FTransform FingerInHand = Skeleton.GetRefBonePose()[Middle];
			int32 Parent = Skeleton.GetParentIndex(Middle);
			while (Parent != Hand && Parent != INDEX_NONE)
			{
				FingerInHand *= Skeleton.GetRefBonePose()[Parent];
				Parent = Skeleton.GetParentIndex(Parent);
			}
			if (Parent == Hand) { PalmLocation = FingerInHand.GetTranslation() * 0.65f; }
		}
	}
	Sword->SetRelativeLocation(PalmLocation + SwordGripOffset);
	Sword->SetRelativeRotation(SwordGripRotation);
	MakeMesh(TEXT("MVSwordGrip"), Sword, Cylinder, FVector(0, 0, -4), FVector(0.055f, 0.055f, 0.18f), Grip);
	MakeMesh(TEXT("MVSwordGuard"), Sword, Cube, FVector(0, 0, 6), FVector(0.24f, 0.075f, 0.055f), Brass);
	MakeMesh(TEXT("MVSwordBlade"), Sword, Cube, FVector(0, 0, 43), FVector(0.075f, 0.035f, 0.70f), Steel);
	MakeMesh(TEXT("MVSwordTip"), Sword, Cube, FVector(0, 0, 79), FVector(0.045f, 0.025f, 0.035f), Steel);
	ArcRoot = MakeJoint(TEXT("MVArcRoot"), VisualRoot);
	for (int32 Index = 0; Index < 7; ++Index)
	{
		UStaticMeshComponent* Segment = MakeMesh(*FString::Printf(TEXT("MVArc%d"), Index), ArcRoot, Cube,
			FVector::ZeroVector, FVector(0.02f), ArcMaterial);
		Segment->SetCastShadow(false);
		ArcSegments.Add(Segment);
	}
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UStaticMeshComponent* Spark = MakeMesh(*FString::Printf(TEXT("MVSpark%d"), Index), VisualRoot, Cube,
			FVector::ZeroVector, FVector(0.03f), SparkMaterial);
		Spark->SetCastShadow(false);
		Sparks.Add(Spark);
	}
	SwingSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Audio/S_MV3C_Swing"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	HitSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Audio/S_MV3C_Hit"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	JumpSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Audio/S_MV3C_Jump"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	LandSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Audio/S_MV3C_Land"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (UMVMeleeComponent* Melee = Character->GetMelee())
	{
		Body->AddTickPrerequisiteComponent(Melee);
		AddTickPrerequisiteComponent(Body);
		Melee->OnAttackStarted.AddUniqueDynamic(this, &UMVCharacterVisualComponent::HandleAttackStarted);
		Melee->OnHit.AddUniqueDynamic(this, &UMVCharacterVisualComponent::HandleHit);
	}
	ResetVisuals();
}

void UMVCharacterVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Character && Character->GetMelee())
	{
		Character->GetMesh()->RemoveTickPrerequisiteComponent(Character->GetMelee());
		RemoveTickPrerequisiteComponent(Character->GetMesh());
		Character->GetMelee()->OnAttackStarted.RemoveDynamic(this, &UMVCharacterVisualComponent::HandleAttackStarted);
		Character->GetMelee()->OnHit.RemoveDynamic(this, &UMVCharacterVisualComponent::HandleHit);
	}
	Super::EndPlay(EndPlayReason);
}

void UMVCharacterVisualComponent::PlaySound(USoundBase* Sound, const FVector& Location) const
{
	if (Sound) { UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, 0.35f); }
}

void UMVCharacterVisualComponent::ResetVisuals()
{
	SparkRemaining = 0.0f;
	PosePauseUntil = -1.0;
	FrozenAttackPhase = EMVMeleePhase::Idle;
	FrozenAttackProgress = 0.0f;
	SwordTipTrail.Reset();
	PreviousJumpCount = Character ? Character->JumpCurrentCount : 0;
	bWasGrounded = Character && Character->GetCharacterMovement()->IsMovingOnGround();
	PreviousVerticalSpeed = 0.0f;
	for (UStaticMeshComponent* Segment : ArcSegments) { Segment->SetVisibility(false); }
	for (UStaticMeshComponent* Spark : Sparks) { Spark->SetVisibility(false); }
	if (Character)
	{
		if (UMVAnimInstance* Animation = Cast<UMVAnimInstance>(Character->GetMesh()->GetAnimInstance()))
		{
			Animation->ResetVisualAnimation();
		}
	}
}

void UMVCharacterVisualComponent::GetAttackPose(EMVMeleePhase& OutPhase, float& OutProgress) const
{
	const UMVMeleeComponent* Melee = Character ? Character->GetMelee() : nullptr;
	const bool bFrozen = Melee && Melee->IsAttacking() && GetWorld() && GetWorld()->GetTimeSeconds() < PosePauseUntil;
	OutPhase = bFrozen ? FrozenAttackPhase : Melee ? Melee->GetPhase() : EMVMeleePhase::Idle;
	OutProgress = bFrozen ? FrozenAttackProgress : Melee ? Melee->GetPhaseProgress() : 0.0f;
}

void UMVCharacterVisualComponent::HandleAttackStarted()
{
	PosePauseUntil = -1.0;
	SwordTipTrail.Reset();
	if (Character) { PlaySound(SwingSound, Character->GetActorLocation()); }
}

void UMVCharacterVisualComponent::HandleHit(UMVHealthComponent* Target, FVector ImpactPoint)
{
	if (!IsValid(Target)) { return; }
	if (Character && Character->GetMelee())
	{
		FrozenAttackPhase = Character->GetMelee()->GetPhase();
		FrozenAttackProgress = Character->GetMelee()->GetPhaseProgress();
	}
	if (SparkRemaining <= 0.0f) { PlaySound(HitSound, ImpactPoint); }
	ImpactLocation = ImpactPoint;
	SparkRemaining = 0.12f;
	PosePauseUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 0.035 : -1.0;
}

void UMVCharacterVisualComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Character || !Sword) { return; }
	const FVector Velocity = Character->GetVelocity();
	const bool bGrounded = Character->GetCharacterMovement()->IsMovingOnGround();
	if (Character->JumpCurrentCount > PreviousJumpCount && Velocity.Z > 100.0f) { PlaySound(JumpSound, Character->GetActorLocation()); }
	if (bGrounded && !bWasGrounded && PreviousVerticalSpeed < -150.0f) { PlaySound(LandSound, Character->GetActorLocation()); }
	PreviousJumpCount = Character->JumpCurrentCount;
	PreviousVerticalSpeed = Velocity.Z;
	bWasGrounded = bGrounded;
	Sword->SetRelativeLocation(PalmLocation + SwordGripOffset);
	Sword->SetRelativeRotation(SwordGripRotation);
	EMVMeleePhase Phase;
	float Progress;
	GetAttackPose(Phase, Progress);
	UpdateEffects(FMath::Max(0.0f, DeltaTime), Phase);
}

void UMVCharacterVisualComponent::UpdateEffects(float DeltaTime, EMVMeleePhase Phase)
{
	if (Phase == EMVMeleePhase::Active)
	{
		// Sample the actual held blade after this frame's skeletal pose, in either facing direction.
		SwordTipTrail.Add(Sword->GetComponentTransform().TransformPosition(FVector(0, 0, 80)));
		if (SwordTipTrail.Num() > ArcSegments.Num() + 1) { SwordTipTrail.RemoveAt(0); }
	}
	else { SwordTipTrail.Reset(); }
	for (int32 Index = 0; Index < ArcSegments.Num(); ++Index)
	{
		UStaticMeshComponent* Segment = ArcSegments[Index];
		const bool bShow = Index + 1 < SwordTipTrail.Num();
		Segment->SetVisibility(bShow);
		if (!bShow) { continue; }
		const FVector A = SwordTipTrail[Index];
		const FVector B = SwordTipTrail[Index + 1];
		if (A.Equals(B, 0.01f)) { Segment->SetVisibility(false); continue; }
		Segment->SetWorldLocation((A + B) * 0.5f);
		Segment->SetWorldRotation(FRotationMatrix::MakeFromZ(B - A).Rotator());
		Segment->SetWorldScale3D(FVector(0.025f, 0.045f, FMath::Max(0.001f, static_cast<float>((B - A).Size()) / 100.0f)));
	}
	SparkRemaining = FMath::Max(0.0f, SparkRemaining - DeltaTime);
	const float Age = 1.0f - SparkRemaining / 0.12f;
	for (int32 Index = 0; Index < Sparks.Num(); ++Index)
	{
		UStaticMeshComponent* Spark = Sparks[Index];
		Spark->SetVisibility(SparkRemaining > 0.0f);
		if (SparkRemaining <= 0.0f) { continue; }
		const float Angle = Index * 2.0f * PI / Sparks.Num() + 0.2f;
		const FVector Direction(FMath::Cos(Angle), 0.0f, FMath::Sin(Angle));
		Spark->SetWorldLocation(ImpactLocation + Direction * (8.0f + Age * 24.0f) + FVector(0, 8, 0));
		Spark->SetWorldRotation(FRotationMatrix::MakeFromZ(Direction).Rotator());
		Spark->SetWorldScale3D(FVector(0.025f, 0.025f, FMath::Max(0.01f, (1.0f - Age) * 0.18f)));
	}
}
