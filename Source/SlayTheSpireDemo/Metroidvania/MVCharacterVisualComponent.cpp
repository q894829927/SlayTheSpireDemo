#include "MVCharacterVisualComponent.h"

#include "MVCharacter.h"
#include "MVHealthComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float SwordIdlePitch = -25.0f;
	constexpr float SwordReadyPitch = -60.0f;
	constexpr float SwordFinishPitch = -125.0f;
}

UMVCharacterVisualComponent::UMVCharacterVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

USceneComponent* UMVCharacterVisualComponent::MakeJoint(const TCHAR* Name, USceneComponent* Parent, const FVector& Location)
{
	USceneComponent* Joint = NewObject<USceneComponent>(Character, FName(Name));
	Character->AddInstanceComponent(Joint);
	Joint->SetupAttachment(Parent);
	Joint->SetRelativeLocation(Location);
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
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInstanceDynamic* Armor = MakeMaterial(FLinearColor(0.035f, 0.09f, 0.14f));
	UMaterialInstanceDynamic* Joints = MakeMaterial(FLinearColor(0.015f, 0.025f, 0.035f));
	UMaterialInstanceDynamic* Steel = MakeMaterial(FLinearColor(0.25f, 0.36f, 0.42f));
	UMaterialInstanceDynamic* Brass = MakeMaterial(FLinearColor(0.7f, 0.32f, 0.08f));
	UMaterialInstanceDynamic* Visor = MakeMaterial(FLinearColor(0.05f, 0.8f, 1.0f), 1.5f);
	UMaterialInstanceDynamic* Blade = MakeMaterial(FLinearColor(1.0f, 0.65f, 0.25f), 1.1f);
	ArcMaterial = MakeMaterial(FLinearColor(1.0f, 0.42f, 0.08f), 2.0f);
	SparkMaterial = MakeMaterial(FLinearColor(1.0f, 0.85f, 0.45f), 3.0f);

	VisualRoot = MakeJoint(TEXT("MVVisualRoot"), Character->GetRootComponent(), FVector(0, 0, -88));
	Hips = MakeJoint(TEXT("MVHips"), VisualRoot, FVector(0, 0, 78));
	MakeMesh(TEXT("MVPelvis"), Hips, Cube, FVector::ZeroVector, FVector(0.32f, 0.28f, 0.22f), Armor);
	MakeMesh(TEXT("MVBelt"), Hips, Cube, FVector(0, 0, 5), FVector(0.36f, 0.30f, 0.06f), Brass);
	Torso = MakeJoint(TEXT("MVTorso"), Hips, FVector(0, 0, 10));
	MakeMesh(TEXT("MVChest"), Torso, Cube, FVector(0, 0, 25), FVector(0.44f, 0.32f, 0.48f), Armor);
	MakeMesh(TEXT("MVChestInset"), Torso, Cube, FVector(7, 17, 27), FVector(0.16f, 0.035f, 0.20f), Visor);
	MakeMesh(TEXT("MVBackInset"), Torso, Cube, FVector(7, -17, 27), FVector(0.16f, 0.035f, 0.20f), Visor);
	Head = MakeJoint(TEXT("MVHead"), Torso, FVector(0, 0, 49));
	MakeMesh(TEXT("MVNeck"), Head, Cylinder, FVector(0, 0, 3), FVector(0.14f, 0.14f, 0.16f), Joints);
	MakeMesh(TEXT("MVHelmet"), Head, Sphere, FVector(0, 0, 18), FVector(0.36f, 0.34f, 0.36f), Armor);
	MakeMesh(TEXT("MVNearVisor"), Head, Cube, FVector(7, 15, 20), FVector(0.26f, 0.06f, 0.095f), Visor);
	MakeMesh(TEXT("MVFarVisor"), Head, Cube, FVector(7, -15, 20), FVector(0.26f, 0.06f, 0.095f), Visor);
	MakeMesh(TEXT("MVHelmetCrest"), Head, Cube, FVector(-3, 0, 37), FVector(0.18f, 0.10f, 0.055f), Brass);

	for (int32 Index = 0; Index < 2; ++Index)
	{
		const float Side = Index == 0 ? 1.0f : -1.0f;
		const FString Prefix = Index == 0 ? TEXT("MVNear") : TEXT("MVFar");
		USceneComponent* Upper = MakeJoint(*(Prefix + TEXT("Shoulder")), Torso, FVector(0, Side * 24, 42));
		UpperArms.Add(Upper);
		MakeMesh(*(Prefix + TEXT("Pauldron")), Upper, Cube, FVector(0, 0, -3), FVector(0.24f, 0.23f, 0.20f), Steel);
		MakeMesh(*(Prefix + TEXT("UpperArm")), Upper, Cube, FVector(0, 0, -17), FVector(0.15f, 0.16f, 0.29f), Armor);
		USceneComponent* Elbow = MakeJoint(*(Prefix + TEXT("Elbow")), Upper, FVector(0, 0, -30));
		Forearms.Add(Elbow);
		MakeMesh(*(Prefix + TEXT("Forearm")), Elbow, Cube, FVector(0, 0, -13), FVector(0.18f, 0.18f, 0.27f), Steel);
		MakeMesh(*(Prefix + TEXT("Glove")), Elbow, Sphere, FVector(0, 0, -28), FVector(0.18f), Joints);
		USceneComponent* Thigh = MakeJoint(*(Prefix + TEXT("Hip")), Hips, FVector(0, Side * 12, -4));
		Thighs.Add(Thigh);
		MakeMesh(*(Prefix + TEXT("Thigh")), Thigh, Cube, FVector(0, 0, -18), FVector(0.21f, 0.22f, 0.36f), Armor);
		USceneComponent* Knee = MakeJoint(*(Prefix + TEXT("Knee")), Thigh, FVector(0, 0, -37));
		Shins.Add(Knee);
		MakeMesh(*(Prefix + TEXT("Kneecap")), Knee, Sphere, FVector(3, 0, 0), FVector(0.20f), Brass);
		MakeMesh(*(Prefix + TEXT("Shin")), Knee, Cube, FVector(0, 0, -14), FVector(0.18f, 0.19f, 0.29f), Steel);
		MakeMesh(*(Prefix + TEXT("Boot")), Knee, Cube, FVector(8, 0, -32), FVector(0.29f, 0.21f, 0.12f), Joints);
	}
	Sword = MakeJoint(TEXT("MVSword"), Forearms[0], FVector(0, 0, -30));
	MakeMesh(TEXT("MVSwordGrip"), Sword, Cylinder, FVector(0, 0, -4), FVector(0.065f, 0.065f, 0.20f), Joints);
	MakeMesh(TEXT("MVSwordGuard"), Sword, Cube, FVector(0, 0, 7), FVector(0.27f, 0.085f, 0.065f), Brass);
	MakeMesh(TEXT("MVSwordBlade"), Sword, Cube, FVector(0, 0, 47), FVector(0.095f, 0.055f, 0.75f), Blade);
	MakeMesh(TEXT("MVSwordTip"), Sword, Sphere, FVector(0, 0, 84), FVector(0.09f, 0.05f, 0.10f), Blade);
	ArcRoot = MakeJoint(TEXT("MVArcRoot"), VisualRoot, FVector::ZeroVector);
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
		AddTickPrerequisiteComponent(Melee);
		Melee->OnAttackStarted.AddUniqueDynamic(this, &UMVCharacterVisualComponent::HandleAttackStarted);
		Melee->OnHit.AddUniqueDynamic(this, &UMVCharacterVisualComponent::HandleHit);
	}
	ResetVisuals();
}

void UMVCharacterVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Character && Character->GetMelee())
	{
		RemoveTickPrerequisiteComponent(Character->GetMelee());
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
	LandingRemaining = PosePauseRemaining = SparkRemaining = 0.0f;
	CachedAttackPhase = EMVMeleePhase::Idle;
	CachedAttackProgress = 0.0f;
	Stride = PoseClock = 0.0f;
	PreviousJumpCount = Character ? Character->JumpCurrentCount : 0;
	bWasGrounded = Character && Character->GetCharacterMovement()->IsMovingOnGround();
	PreviousVerticalSpeed = 0.0f;
	for (UStaticMeshComponent* Segment : ArcSegments) { Segment->SetVisibility(false); }
	for (UStaticMeshComponent* Spark : Sparks) { Spark->SetVisibility(false); }
	if (VisualRoot) { VisualRoot->SetRelativeScale3D(FVector::OneVector); }
}

void UMVCharacterVisualComponent::HandleAttackStarted()
{
	PosePauseRemaining = 0.0f;
	CachedAttackPhase = EMVMeleePhase::Windup;
	CachedAttackProgress = 0.0f;
	if (Character) { PlaySound(SwingSound, Character->GetActorLocation()); }
}

void UMVCharacterVisualComponent::HandleHit(UMVHealthComponent* Target, FVector ImpactPoint)
{
	if (!IsValid(Target)) { return; }
	if (Character && Character->GetMelee())
	{
		// A confirmed hit must hold its current pose, never last frame's windup.
		CachedAttackPhase = Character->GetMelee()->GetPhase();
		CachedAttackProgress = Character->GetMelee()->GetPhaseProgress();
	}
	if (SparkRemaining <= 0.0f) { PlaySound(HitSound, ImpactPoint); }
	ImpactLocation = ImpactPoint;
	SparkRemaining = 0.12f;
	PosePauseRemaining = 0.035f;
}

void UMVCharacterVisualComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Character || !VisualRoot) { return; }
	const float Step = FMath::Max(0.0f, DeltaTime);
	const FVector Velocity = Character->GetVelocity();
	const bool bGrounded = Character->GetCharacterMovement()->IsMovingOnGround();
	if (Character->JumpCurrentCount > PreviousJumpCount && Velocity.Z > 100.0f)
	{
		PlaySound(JumpSound, Character->GetActorLocation());
	}
	if (bGrounded && !bWasGrounded && PreviousVerticalSpeed < -150.0f)
	{
		LandingRemaining = FMath::Max(0.01f, LandingResponseTime);
		PlaySound(LandSound, Character->GetActorLocation());
	}
	PreviousJumpCount = Character->JumpCurrentCount;
	PreviousVerticalSpeed = Velocity.Z;
	bWasGrounded = bGrounded;
	LandingRemaining = FMath::Max(0.0f, LandingRemaining - Step);
	PosePauseRemaining = FMath::Max(0.0f, PosePauseRemaining - Step);
	UMVMeleeComponent* Melee = Character->GetMelee();
	if (PosePauseRemaining <= 0.0f || !Melee || !Melee->IsAttacking())
	{
		CachedAttackPhase = Melee ? Melee->GetPhase() : EMVMeleePhase::Idle;
		CachedAttackProgress = Melee ? Melee->GetPhaseProgress() : 0.0f;
	}
	const float Speed = FMath::Clamp(FMath::Abs(Velocity.X) / 600.0f, 0.0f, 1.0f);
	PoseClock += Step;
	Stride += Step * 2.0f * PI * StrideCyclesPerSecond * Speed;
	const float Alpha = 1.0f - FMath::Exp(-FMath::Max(1.0f, AnimationFollowSpeed) * Step);
	const float Landing = LandingRemaining > 0.0f ? FMath::Sin(PI * LandingRemaining / FMath::Max(0.01f, LandingResponseTime)) : 0.0f;
	VisualRoot->SetRelativeScale3D(FVector(1.0f + Landing * 0.07f, 1.0f + Landing * 0.07f, 1.0f - Landing * 0.14f));
	const float Bob = bGrounded ? FMath::Abs(FMath::Sin(Stride)) * Speed * 2.0f : 0.0f;
	Hips->SetRelativeLocation(FVector(0, 0, 78.0f + Bob));
	Torso->SetRelativeLocation(FVector(0, 0, 10.0f + FMath::Sin(PoseClock * 2.4f) * 0.4f * (1.0f - Speed)));
	const float Lean = Character->IsDashing() ? -22.0f : bGrounded ? -8.0f * Speed : FMath::Clamp(-Velocity.Z * 0.007f, -7.0f, 7.0f);
	Torso->SetRelativeRotation(FMath::Lerp(Torso->GetRelativeRotation(), FRotator(Lean, 0, 0), Alpha));
	Head->SetRelativeRotation(FRotator(-Lean * 0.3f, 0, 0));
	const int32 NearHand = Character->GetFacingSign() >= 0.0f ? 0 : 1;
	if (WeaponHand != NearHand)
	{
		WeaponHand = NearHand;
		Sword->AttachToComponent(Forearms[WeaponHand], FAttachmentTransformRules::KeepRelativeTransform);
		Sword->SetRelativeLocation(FVector(0, 0, -30));
	}
	float SwordPitch = SwordIdlePitch;
	const float Progress = FMath::SmoothStep(0.0f, 1.0f, CachedAttackProgress);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const float Wave = FMath::Sin(Stride + (Index == 0 ? 0.0f : PI));
		const float HipPitch = bGrounded ? Wave * Speed * 32.0f : Index == 0 ? 42.0f : -25.0f;
		const float KneePitch = bGrounded ? FMath::Max(0.0f, -Wave) * Speed * 42.0f : Index == 0 ? 76.0f : 42.0f;
		Thighs[Index]->SetRelativeRotation(FMath::Lerp(Thighs[Index]->GetRelativeRotation(), FRotator(HipPitch, 0, 0), Alpha));
		Shins[Index]->SetRelativeRotation(FMath::Lerp(Shins[Index]->GetRelativeRotation(), FRotator(KneePitch, 0, 0), Alpha));
		float Shoulder = Index == WeaponHand ? 14.0f : -Wave * Speed * 24.0f;
		float Elbow = Index == WeaponHand ? 75.0f : 18.0f;
		if (Index == WeaponHand)
		{
			switch (CachedAttackPhase)
			{
			case EMVMeleePhase::Windup:
				Shoulder = FMath::Lerp(14.0f, 75.0f, Progress); Elbow = FMath::Lerp(75.0f, 65.0f, Progress);
				SwordPitch = FMath::Lerp(SwordIdlePitch, SwordReadyPitch, Progress); break;
			case EMVMeleePhase::Active:
				Shoulder = FMath::Lerp(75.0f, 55.0f, Progress); Elbow = FMath::Lerp(65.0f, 15.0f, Progress);
				SwordPitch = FMath::Lerp(SwordReadyPitch, SwordFinishPitch, Progress); break;
			case EMVMeleePhase::Recovery:
				Shoulder = FMath::Lerp(55.0f, 14.0f, Progress); Elbow = FMath::Lerp(15.0f, 75.0f, Progress);
				SwordPitch = FMath::Lerp(SwordFinishPitch, SwordIdlePitch, Progress); break;
			default: break;
			}
			Sword->SetRelativeRotation(FRotator(SwordPitch - Shoulder - Elbow, 0, 0));
		}
		UpperArms[Index]->SetRelativeRotation(FRotator(Shoulder, 0, 0));
		Forearms[Index]->SetRelativeRotation(FRotator(Elbow, 0, 0));
	}
	UpdateEffects(Step, CachedAttackPhase, CachedAttackProgress);
}

void UMVCharacterVisualComponent::UpdateEffects(float DeltaTime, EMVMeleePhase Phase, float Progress)
{
	const bool bShowArc = Phase == EMVMeleePhase::Active && Progress > 0.01f;
	ArcRoot->SetWorldLocation(Sword->GetComponentLocation());
	ArcRoot->SetWorldRotation(Torso->GetComponentRotation());
	const float ArcEnd = FMath::Lerp(SwordReadyPitch, SwordFinishPitch, FMath::SmoothStep(0.0f, 1.0f, Progress));
	for (int32 Index = 0; Index < ArcSegments.Num(); ++Index)
	{
		UStaticMeshComponent* Segment = ArcSegments[Index];
		Segment->SetVisibility(bShowArc);
		if (!bShowArc) { continue; }
		const float AngleA = FMath::DegreesToRadians(FMath::Lerp(SwordReadyPitch, ArcEnd, static_cast<float>(Index) / ArcSegments.Num()));
		const float AngleB = FMath::DegreesToRadians(FMath::Lerp(SwordReadyPitch, ArcEnd, static_cast<float>(Index + 1) / ArcSegments.Num()));
		const FVector A(-FMath::Sin(AngleA) * 76.0f, 2.0f, FMath::Cos(AngleA) * 76.0f);
		const FVector B(-FMath::Sin(AngleB) * 76.0f, 2.0f, FMath::Cos(AngleB) * 76.0f);
		Segment->SetRelativeLocation((A + B) * 0.5f);
		Segment->SetRelativeRotation(FRotationMatrix::MakeFromZ(B - A).Rotator());
		Segment->SetRelativeScale3D(FVector(0.025f, 0.045f, FMath::Max(0.001f, static_cast<float>((B - A).Size()) / 100.0f)));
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
