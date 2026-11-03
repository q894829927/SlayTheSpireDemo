#include "MVAnimInstance.h"

#include "MVCharacter.h"
#include "MVCharacterVisualComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	FMVSwordArmPose BlendArmPose(const FMVSwordArmPose& A, const FMVSwordArmPose& B, float Alpha)
	{
		FMVSwordArmPose Result;
		Result.UpperArmDirection = FMath::Lerp(A.UpperArmDirection, B.UpperArmDirection, Alpha);
		Result.ForearmDirection = FMath::Lerp(A.ForearmDirection, B.ForearmDirection, Alpha);
		Result.BladeDirection = FMath::Lerp(A.BladeDirection, B.BladeDirection, Alpha);
		return Result;
	}
}

UMVAnimInstance::UMVAnimInstance()
{
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
	IdleAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/MM_Idle"));
	RunAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd"));
	JumpAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Jump"));
	FallAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Fall_Loop"));
	LandAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Land"));
	DashAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Dash"));
	AttackAnimation = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Combat/MM_Attack_01"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	WindupPose.UpperArmDirection = FVector(-0.2f, 0.12f, 0.98f);
	WindupPose.ForearmDirection = FVector(-0.7f, 0.0f, 0.75f);
	WindupPose.BladeDirection = FVector(-0.35f, 0.0f, 0.95f);
	StrikePose.UpperArmDirection = FVector(0.9f, 0.05f, -0.25f);
	StrikePose.ForearmDirection = FVector(0.75f, 0.0f, -0.55f);
	StrikePose.BladeDirection = FVector(0.7f, 0.0f, -0.7f);
}

void UMVAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
	CacheReferencePose();
	ResetVisualAnimation();
}

void UMVAnimInstance::ResetSnapshot()
{
	GroundSpeed = VerticalSpeed = AttackProgress = 0.0f;
	AttackAnimationTime = AttackAlpha = AttackFullBodyAlpha = StationaryAttackWeight = 0.0f;
	bIsGrounded = bPlayGrounded = true;
	bIsDashing = bPlayJump = bPlayDoubleJump = bPlayFall = bPlayLand = false;
	JumpCount = 0;
	LocomotionState = TEXT("Idle");
	AttackPhase = EMVMeleePhase::Idle;
	RunPlayRate = 0.25f;
	GroundBlendAlpha = LandingAlpha = DashBlendAlpha = 0.0f;
	IdleAnimationTime = RunAnimationTime = 0.0f;
	JumpAnimationTime = FallAnimationTime = LandingAnimationTime = DashAnimationTime = 0.0f;
	LandingRemaining = 0.0f;
	bWasGrounded = true;
	bWasDashing = false;
}

void UMVAnimInstance::ResetVisualAnimation()
{
	ResetSerial = ResetSerial == MAX_int32 ? 1 : ResetSerial + 1;
	ResetSnapshot();
	const AMVCharacter* Owner = Cast<AMVCharacter>(TryGetPawnOwner());
	JumpSerial = Owner ? Owner->GetJumpAnimationSerial() : 0;
	DashSerial = Owner ? Owner->GetDashAnimationSerial() : 0;
	PreviousJumpSerial = JumpSerial;
	PreviousDashSerial = DashSerial;
	UpdateSwordPose(Owner ? Owner->FindComponentByClass<UMVCharacterVisualComponent>() : nullptr);
}

void UMVAnimInstance::CacheReferencePose()
{
	bReferenceArmValid = false;
	RootLockAlpha = 0.0f;
	RootTranslation = FVector::ZeroVector;
	RootRotation = FRotator::ZeroRotator;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Mesh || !Mesh->GetSkeletalMeshAsset()) { return; }
	const FReferenceSkeleton& ReferenceSkeleton = Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
	TArray<FTransform> ComponentPose = ReferenceSkeleton.GetRefBonePose();
	for (int32 Index = 1; Index < ComponentPose.Num(); ++Index)
	{
		ComponentPose[Index] *= ComponentPose[ReferenceSkeleton.GetParentIndex(Index)];
	}
	const int32 RootIndex = ReferenceSkeleton.FindBoneIndex(TEXT("root"));
	if (RootIndex != INDEX_NONE)
	{
		RootTranslation = ComponentPose[RootIndex].GetTranslation();
		RootRotation = ComponentPose[RootIndex].GetRotation().Rotator();
		RootLockAlpha = 1.0f;
	}
	const int32 Upper = ReferenceSkeleton.FindBoneIndex(TEXT("upperarm_r"));
	const int32 Lower = ReferenceSkeleton.FindBoneIndex(TEXT("lowerarm_r"));
	const int32 Hand = ReferenceSkeleton.FindBoneIndex(TEXT("hand_r"));
	if (Upper == INDEX_NONE || Lower == INDEX_NONE || Hand == INDEX_NONE) { return; }
	ReferenceArmRotation[0] = ComponentPose[Upper].GetRotation();
	ReferenceArmRotation[1] = ComponentPose[Lower].GetRotation();
	ReferenceArmRotation[2] = ComponentPose[Hand].GetRotation();
	ReferenceArmDirection[0] = (ComponentPose[Lower].GetLocation() - ComponentPose[Upper].GetLocation()).GetSafeNormal();
	ReferenceArmDirection[1] = (ComponentPose[Hand].GetLocation() - ComponentPose[Lower].GetLocation()).GetSafeNormal();
	bReferenceArmValid = true;
}

void UMVAnimInstance::UpdateAttackAnimation(float DeltaSeconds)
{
	const float StationaryTarget = bIsGrounded ? 1.0f - FMath::Clamp(GroundSpeed / 150.0f, 0.0f, 1.0f) : 0.0f;
	const float Blend = 1.0f - FMath::Exp(-FMath::Max(0.0f, DeltaSeconds) / 0.05f);
	StationaryAttackWeight = FMath::Lerp(StationaryAttackWeight, StationaryTarget, Blend);
	AttackAnimationTime = AttackAlpha = AttackFullBodyAlpha = 0.0f;
	const float Length = AttackAnimation ? AttackAnimation->GetPlayLength() : 0.0f;
	if (Length <= 0.0f || AttackPhase == EMVMeleePhase::Idle) { return; }

	// Sample the frozen phase snapshot, rather than advancing a second attack clock.
	const float Progress = FMath::Clamp(AttackProgress, 0.0f, 1.0f);
	const float Envelope = FMath::SmoothStep(0.0f, 1.0f, Progress);
	const float Finish = FMath::Clamp(AttackFinishRatio, 0.0f, 1.0f);
	const float WindupEnd = FMath::Clamp(AttackWindupEndRatio, 0.0f, Finish);
	const float ActiveEnd = FMath::Clamp(AttackActiveEndRatio, WindupEnd, Finish);
	float SourceRatio = 0.0f;
	switch (AttackPhase)
	{
	case EMVMeleePhase::Windup:
		SourceRatio = FMath::Lerp(0.0f, WindupEnd, Progress);
		AttackAlpha = Envelope;
		break;
	case EMVMeleePhase::Active:
		SourceRatio = FMath::Lerp(WindupEnd, ActiveEnd, Progress);
		AttackAlpha = 1.0f;
		break;
	case EMVMeleePhase::Recovery:
		SourceRatio = FMath::Lerp(ActiveEnd, Finish, Progress);
		AttackAlpha = 1.0f - Envelope;
		break;
	default: break;
	}
	AttackAnimationTime = SourceRatio * Length;
	AttackFullBodyAlpha = AttackAlpha * StationaryAttackWeight;
}

void UMVAnimInstance::UpdateSwordPose(const UMVCharacterVisualComponent* Visual)
{
	FMVSwordArmPose Pose = ReadyPose;
	const float Progress = FMath::SmoothStep(0.0f, 1.0f, AttackProgress);
	switch (AttackPhase)
	{
	case EMVMeleePhase::Windup: Pose = BlendArmPose(ReadyPose, WindupPose, Progress); break;
	case EMVMeleePhase::Active: Pose = BlendArmPose(WindupPose, StrikePose, Progress); break;
	case EMVMeleePhase::Recovery: Pose = BlendArmPose(StrikePose, ReadyPose, Progress); break;
	default: break;
	}
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const FQuat CharacterToMesh = Mesh ? Mesh->GetRelativeRotation().Quaternion().Inverse() : FQuat::Identity;
	const FVector Desired[] = {Pose.UpperArmDirection, Pose.ForearmDirection, Pose.BladeDirection};
	const FVector HandAxis = Visual ? Visual->SwordGripRotation.RotateVector(FVector::UpVector) : FVector::UpVector;
	FRotator* Rotations[] = {&UpperArmRotation, &ForearmRotation, &HandRotation};
	SwordPoseAlpha = bReferenceArmValid ? 1.0f - AttackAlpha : 0.0f;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Reference = Index < 2 ? ReferenceArmDirection[Index] : ReferenceArmRotation[2].RotateVector(HandAxis);
		const FVector Target = CharacterToMesh.RotateVector(Desired[Index]).GetSafeNormal();
		if (!bReferenceArmValid || Target.IsNearlyZero())
		{
			SwordPoseAlpha = 0.0f;
			*Rotations[Index] = FRotator::ZeroRotator;
			continue;
		}
		*Rotations[Index] = (FQuat::FindBetweenNormals(Reference, Target) * ReferenceArmRotation[Index]).Rotator();
	}
}

void UMVAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const float Step = FMath::Max(0.0f, DeltaSeconds);
	const AMVCharacter* Owner = Cast<AMVCharacter>(TryGetPawnOwner());
	if (!Owner || !Owner->GetCharacterMovement())
	{
		// The AnimBP preview has a mesh but no gameplay pawn.
		const float PreviousIdleTime = IdleAnimationTime;
		ResetSnapshot();
		const float IdleLength = IdleAnimation ? IdleAnimation->GetPlayLength() : 0.0f;
		IdleAnimationTime = IdleLength > 0.0f ? FMath::Fmod(PreviousIdleTime + Step, IdleLength) : 0.0f;
		UpdateSwordPose(nullptr);
		return;
	}
	const bool bWasPlayingFall = bPlayFall;
	const FVector Velocity = Owner->GetVelocity();
	GroundSpeed = FMath::Abs(Velocity.X);
	VerticalSpeed = Velocity.Z;
	bIsGrounded = Owner->GetCharacterMovement()->IsMovingOnGround();
	bIsDashing = Owner->IsDashing();
	JumpCount = Owner->JumpCurrentCount;
	JumpSerial = Owner->GetJumpAnimationSerial();
	DashSerial = Owner->GetDashAnimationSerial();
	const bool bNewJump = JumpSerial != PreviousJumpSerial;
	const bool bNewDash = DashSerial != PreviousDashSerial || (bIsDashing && !bWasDashing);
	const bool bLanded = bIsGrounded && !bWasGrounded && !bWasDashing && !bNewJump;

	if (bLanded) { LandingRemaining = LandingBlendTime; }
	else { LandingRemaining = FMath::Max(0.0f, LandingRemaining - Step); }
	if (!bIsGrounded || bIsDashing || bNewJump) { LandingRemaining = 0.0f; }
	const float BlendAlpha = 1.0f - FMath::Exp(-Step / FMath::Max(0.01f, TransitionTime));
	RunPlayRate = FMath::Clamp(GroundSpeed / FMath::Max(1.0f, RunReferenceSpeed), 0.25f, 1.8f);
	const float IdleLength = IdleAnimation ? IdleAnimation->GetPlayLength() : 0.0f;
	const float RunLength = RunAnimation ? RunAnimation->GetPlayLength() : 0.0f;
	IdleAnimationTime = IdleLength > 0.0f ? FMath::Fmod(IdleAnimationTime + Step, IdleLength) : 0.0f;
	RunAnimationTime = RunLength > 0.0f ? FMath::Fmod(RunAnimationTime + Step * RunPlayRate, RunLength) : 0.0f;
	GroundBlendAlpha = FMath::Lerp(GroundBlendAlpha, FMath::Clamp(GroundSpeed / 150.0f, 0.0f, 1.0f), BlendAlpha);
	LandingAlpha = LandAnimation ? FMath::Clamp(LandingRemaining / FMath::Max(0.01f, LandingBlendTime), 0.0f, 1.0f) : 0.0f;
	DashBlendAlpha = FMath::Lerp(DashBlendAlpha, bIsDashing && DashAnimation ? 1.0f : 0.0f, BlendAlpha);

	// The locomotion state machine keeps running beneath the outer dash blend.
	bPlayLand = bIsGrounded && LandingAlpha > 0.0f;
	bPlayGrounded = bIsGrounded && !bPlayLand;
	bPlayJump = !bIsGrounded && VerticalSpeed > 10.0f && JumpCount < 2;
	bPlayDoubleJump = !bIsGrounded && VerticalSpeed > 10.0f && JumpCount >= 2;
	bPlayFall = !bIsGrounded && VerticalSpeed <= 10.0f;

	const float JumpLength = JumpAnimation ? JumpAnimation->GetPlayLength() : 0.0f;
	// Outgoing evaluator poses keep advancing through the state-machine crossfade.
	if (bNewJump) { JumpAnimationTime = 0.0f; }
	else if (JumpSerial > 0) { JumpAnimationTime = FMath::Min(JumpAnimationTime + Step, JumpLength); }
	const float FallLength = FallAnimation ? FallAnimation->GetPlayLength() : 0.0f;
	FallAnimationTime = bPlayFall && !bWasPlayingFall ? 0.0f
		: FallLength > 0.0f ? FMath::Fmod(FallAnimationTime + Step, FallLength) : 0.0f;
	if (bLanded) { LandingAnimationTime = 0.0f; }
	else if (LandAnimation && (bPlayLand || LandingAnimationTime > 0.0f))
	{
		LandingAnimationTime = FMath::Min(LandingAnimationTime + Step, LandAnimation->GetPlayLength());
	}
	if (bNewDash) { DashAnimationTime = 0.0f; }
	else if (DashSerial > 0 && DashAnimation) { DashAnimationTime = FMath::Min(DashAnimationTime + Step, DashAnimation->GetPlayLength()); }

	LocomotionState = bIsDashing ? TEXT("Dash") : !bIsGrounded ? (VerticalSpeed > 10.0f ? TEXT("Jump") : TEXT("Fall"))
		: LandingRemaining > 0.0f ? TEXT("Land") : GroundSpeed > 5.0f ? TEXT("Run") : TEXT("Idle");
	AttackPhase = EMVMeleePhase::Idle;
	AttackProgress = 0.0f;
	const UMVCharacterVisualComponent* Visual = Owner->FindComponentByClass<UMVCharacterVisualComponent>();
	if (Visual) { Visual->GetAttackPose(AttackPhase, AttackProgress); }
	UpdateAttackAnimation(Step);
	UpdateSwordPose(Visual);
	PreviousJumpSerial = JumpSerial;
	PreviousDashSerial = DashSerial;
	bWasGrounded = bIsGrounded;
	bWasDashing = bIsDashing;
}
