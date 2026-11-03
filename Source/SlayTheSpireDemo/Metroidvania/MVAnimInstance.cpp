#include "MVAnimInstance.h"

#include "MVCharacter.h"
#include "MVCharacterVisualComponent.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimNodeSpaceConversions.h"
#include "Animation/AnimSequence.h"
#include "AnimNodes/AnimNode_TwoWayBlend.h"
#include "BoneControllers/AnimNode_ModifyBone.h"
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

struct FMVAnimInstanceProxy final : FAnimInstanceProxy
{
	using Super = FAnimInstanceProxy;
	FAnimNode_SequencePlayer_Standalone Idle, Run, Jump, Fall, Land, Dash;
	FAnimNode_TwoWayBlend GroundBlend, AirBlend, GroundAirBlend, LandBlend, DashBlend;
	FAnimNode_ConvertLocalToComponentSpace ToComponent;
	FAnimNode_ModifyBone RootLock;
	FAnimNode_ModifyBone Arm[3];
	FAnimNode_ModifyBone Fingers[15];
	FAnimNode_ConvertComponentToLocalSpace ToLocal;
	FQuat ReferenceArmRotation[3];
	FVector ReferenceArmDirection[2];
	bool bReferenceArmValid = false;
	bool bWasGrounded = true;
	bool bWasDashing = false;
	int32 PreviousJumpCount = 0;
	float LandingRemaining = 0.0f;
	uint32 AppliedResetSerial = 0;

	explicit FMVAnimInstanceProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance)
	{
		for (FQuat& Rotation : ReferenceArmRotation) { Rotation = FQuat::Identity; }
		for (FVector& Direction : ReferenceArmDirection) { Direction = FVector::ForwardVector; }
		GroundBlend.A.SetLinkNode(&Idle); GroundBlend.B.SetLinkNode(&Run);
		AirBlend.A.SetLinkNode(&Jump); AirBlend.B.SetLinkNode(&Fall);
		GroundAirBlend.A.SetLinkNode(&GroundBlend); GroundAirBlend.B.SetLinkNode(&AirBlend);
		LandBlend.A.SetLinkNode(&GroundAirBlend); LandBlend.B.SetLinkNode(&Land);
		DashBlend.A.SetLinkNode(&LandBlend); DashBlend.B.SetLinkNode(&Dash);
		ToComponent.LocalPose.SetLinkNode(&DashBlend);
		// Lock only the visual root, preserving the pelvis/legs and the shared source assets.
		RootLock.BoneToModify.BoneName = TEXT("root");
		RootLock.TranslationMode = BMM_Replace;
		RootLock.TranslationSpace = BCS_ComponentSpace;
		RootLock.RotationMode = BMM_Replace;
		RootLock.RotationSpace = BCS_ComponentSpace;
		RootLock.Alpha = 0.0f;
		RootLock.ComponentPose.SetLinkNode(&ToComponent);
		const FName ArmBones[] = { TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r") };
		FAnimNode_Base* Previous = &RootLock;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Arm[Index].BoneToModify.BoneName = ArmBones[Index];
			Arm[Index].RotationMode = BMM_Replace;
			Arm[Index].RotationSpace = BCS_ComponentSpace;
			Arm[Index].ComponentPose.SetLinkNode(Previous);
			Previous = &Arm[Index];
		}
		const TCHAR* FingerNames[] = { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		for (int32 Finger = 0; Finger < 5; ++Finger)
		{
			for (int32 Joint = 0; Joint < 3; ++Joint)
			{
				FAnimNode_ModifyBone& Node = Fingers[Finger * 3 + Joint];
				Node.BoneToModify.BoneName = FName(*FString::Printf(TEXT("%s_0%d_r"), FingerNames[Finger], Joint + 1));
				Node.RotationMode = BMM_Additive;
				Node.RotationSpace = BCS_ParentBoneSpace;
				Node.ComponentPose.SetLinkNode(Previous);
				Previous = &Node;
			}
		}
		ToLocal.ComponentPose.SetLinkNode(Previous);
	}

	virtual FAnimNode_Base* GetCustomRootNode() override { return &ToLocal; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override
	{
		OutNodes.Append({ &Idle, &Run, &Jump, &Fall, &Land, &Dash, &GroundBlend, &AirBlend,
			&GroundAirBlend, &LandBlend, &DashBlend, &ToComponent, &RootLock, &ToLocal });
		for (FAnimNode_ModifyBone& Node : Arm) { OutNodes.Add(&Node); }
		for (FAnimNode_ModifyBone& Node : Fingers) { OutNodes.Add(&Node); }
	}

	virtual void Initialize(UAnimInstance* Instance) override
	{
		UMVAnimInstance* Animation = CastChecked<UMVAnimInstance>(Instance);
		Idle.SetSequence(Animation->IdleAnimation); Run.SetSequence(Animation->RunAnimation);
		Jump.SetSequence(Animation->JumpAnimation); Fall.SetSequence(Animation->FallAnimation);
		Land.SetSequence(Animation->LandAnimation); Dash.SetSequence(Animation->DashAnimation);
		Jump.SetLoopAnimation(false); Land.SetLoopAnimation(false); Dash.SetLoopAnimation(false);
		Super::Initialize(Instance);
		CacheReferenceArm(Instance->GetSkelMeshComponent());
	}

	void CacheReferenceArm(const USkeletalMeshComponent* Mesh)
	{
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
			RootLock.Translation = ComponentPose[RootIndex].GetTranslation();
			RootLock.Rotation = ComponentPose[RootIndex].GetRotation().Rotator();
			RootLock.Alpha = 1.0f;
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

	void ResetPlayers()
	{
		for (FAnimNode_SequencePlayer_Standalone* Player : { &Idle, &Run, &Jump, &Fall, &Land, &Dash })
		{
			Player->SetAccumulatedTime(0.0f);
		}
		GroundBlend.Alpha = AirBlend.Alpha = GroundAirBlend.Alpha = LandBlend.Alpha = DashBlend.Alpha = 0.0f;
		LandingRemaining = 0.0f;
		bWasGrounded = true;
		bWasDashing = false;
		PreviousJumpCount = 0;
	}

	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		Super::PreUpdate(Instance, DeltaSeconds);
		UMVAnimInstance* Animation = CastChecked<UMVAnimInstance>(Instance);
		AMVCharacter* Owner = Cast<AMVCharacter>(Instance->TryGetPawnOwner());
		if (!Owner) { return; }
		const UCharacterMovementComponent* Movement = Owner->GetCharacterMovement();
		UMVCharacterVisualComponent* Visual = Owner->FindComponentByClass<UMVCharacterVisualComponent>();
		if (AppliedResetSerial != Animation->ResetSerial)
		{
			ResetPlayers();
			AppliedResetSerial = Animation->ResetSerial;
		}
		const float Step = FMath::Max(0.0f, DeltaSeconds);
		const FVector Velocity = Owner->GetVelocity();
		const bool bGrounded = Movement->IsMovingOnGround();
		const bool bDashing = Owner->IsDashing();
		const float BlendAlpha = 1.0f - FMath::Exp(-Step / FMath::Max(0.01f, Animation->TransitionTime));
		Animation->GroundSpeed = FMath::Abs(Velocity.X);
		if (Owner->JumpCurrentCount > PreviousJumpCount && Velocity.Z > 0.0f) { Jump.SetAccumulatedTime(0.0f); }
		if (bDashing && !bWasDashing) { Dash.SetAccumulatedTime(0.0f); }
		if (bGrounded && !bWasGrounded && !bWasDashing)
		{
			Land.SetAccumulatedTime(0.0f);
			LandingRemaining = Animation->LandingBlendTime;
		}
		else { LandingRemaining = FMath::Max(0.0f, LandingRemaining - Step); }
		if (!bGrounded) { LandingRemaining = 0.0f; }
		Run.SetPlayRate(FMath::Clamp(Animation->GroundSpeed / FMath::Max(1.0f, Animation->RunReferenceSpeed), 0.25f, 1.8f));
		GroundBlend.Alpha = FMath::Lerp(GroundBlend.Alpha, FMath::Clamp(Animation->GroundSpeed / 150.0f, 0.0f, 1.0f), BlendAlpha);
		AirBlend.Alpha = FMath::Lerp(AirBlend.Alpha, Velocity.Z > 10.0f ? 0.0f : 1.0f, BlendAlpha);
		GroundAirBlend.Alpha = FMath::Lerp(GroundAirBlend.Alpha, bGrounded ? 0.0f : 1.0f, BlendAlpha);
		LandBlend.Alpha = Land.GetSequence() ? FMath::Clamp(LandingRemaining / FMath::Max(0.01f, Animation->LandingBlendTime), 0.0f, 1.0f) : 0.0f;
		DashBlend.Alpha = FMath::Lerp(DashBlend.Alpha, bDashing && Dash.GetSequence() ? 1.0f : 0.0f, BlendAlpha);
		Animation->LocomotionState = bDashing ? TEXT("Dash") : !bGrounded ? (Velocity.Z > 10.0f ? TEXT("Jump") : TEXT("Fall"))
			: LandingRemaining > 0.0f ? TEXT("Land") : Animation->GroundSpeed > 5.0f ? TEXT("Run") : TEXT("Idle");
		Animation->AttackPhase = EMVMeleePhase::Idle;
		Animation->AttackProgress = 0.0f;
		if (Visual) { Visual->GetAttackPose(Animation->AttackPhase, Animation->AttackProgress); }
		FMVSwordArmPose Pose = Animation->ReadyPose;
		const float Progress = FMath::SmoothStep(0.0f, 1.0f, Animation->AttackProgress);
		switch (Animation->AttackPhase)
		{
		case EMVMeleePhase::Windup: Pose = BlendArmPose(Animation->ReadyPose, Animation->WindupPose, Progress); break;
		case EMVMeleePhase::Active: Pose = BlendArmPose(Animation->WindupPose, Animation->StrikePose, Progress); break;
		case EMVMeleePhase::Recovery: Pose = BlendArmPose(Animation->StrikePose, Animation->ReadyPose, Progress); break;
		default: break;
		}
		const FQuat CharacterToMesh = Instance->GetSkelMeshComponent()->GetRelativeRotation().Quaternion().Inverse();
		const FVector Desired[] = { Pose.UpperArmDirection, Pose.ForearmDirection, Pose.BladeDirection };
		const FVector HandAxis = Visual ? Visual->SwordGripRotation.RotateVector(FVector::UpVector) : FVector::UpVector;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector Reference = Index < 2 ? ReferenceArmDirection[Index] : ReferenceArmRotation[2].RotateVector(HandAxis);
			const FVector Target = CharacterToMesh.RotateVector(Desired[Index]).GetSafeNormal();
			Arm[Index].Alpha = bReferenceArmValid && !Target.IsNearlyZero() ? 1.0f : 0.0f;
			if (Arm[Index].Alpha > 0.0f)
			{
				Arm[Index].Rotation = (FQuat::FindBetweenNormals(Reference, Target) * ReferenceArmRotation[Index]).Rotator();
			}
		}
		for (int32 Index = 0; Index < 15; ++Index)
		{
			Fingers[Index].Rotation = Index < 3 ? Animation->ThumbCurl : Animation->FingerCurl;
		}
		PreviousJumpCount = Owner->JumpCurrentCount;
		bWasGrounded = bGrounded;
		bWasDashing = bDashing;
	}
};

UMVAnimInstance::UMVAnimInstance()
{
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
	IdleAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/MM_Idle"));
	RunAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd"));
	JumpAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Jump"));
	FallAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Fall_Loop"));
	LandAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Land"));
	DashAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Dash"));
	WindupPose.UpperArmDirection = FVector(-0.2f, 0.12f, 0.98f);
	WindupPose.ForearmDirection = FVector(-0.7f, 0.0f, 0.75f);
	WindupPose.BladeDirection = FVector(-0.35f, 0.0f, 0.95f);
	StrikePose.UpperArmDirection = FVector(0.9f, 0.05f, -0.25f);
	StrikePose.ForearmDirection = FVector(0.75f, 0.0f, -0.55f);
	StrikePose.BladeDirection = FVector(0.7f, 0.0f, -0.7f);
}

void UMVAnimInstance::ResetVisualAnimation()
{
	++ResetSerial;
	GroundSpeed = AttackProgress = 0.0f;
	LocomotionState = TEXT("Idle");
	AttackPhase = EMVMeleePhase::Idle;
}

FAnimInstanceProxy* UMVAnimInstance::CreateAnimInstanceProxy() { return new FMVAnimInstanceProxy(this); }
void UMVAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) { delete InProxy; }
