#include "FPSAnimInstance.h"
#include "FPSCharacter.h"
#include "FPSRifleComponent.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_ApplyMeshSpaceAdditive.h"
#include "Animation/AnimNodeSpaceConversions.h"
#include "Animation/AnimSequence.h"
#include "AnimNodes/AnimNode_SequenceEvaluator.h"
#include "AnimNodes/AnimNode_TwoWayBlend.h"
#include "BoneControllers/AnimNode_TwoBoneIK.h"
#include "BoneControllers/AnimNode_ModifyBone.h"
#include "Engine/World.h"

namespace
{
struct FFPSAnimProxy : FAnimInstanceProxy
{
	FAnimNode_SequenceEvaluator_Standalone Hold, Fire, Reload;
	FAnimNode_ApplyMeshSpaceAdditive Firing;
	FAnimNode_TwoWayBlend Result;
	FAnimNode_ConvertLocalToComponentSpace ToComponent;
	FAnimNode_TwoBoneIK LeftGrip;
	TArray<FAnimNode_ModifyBone> Fingers;
	FAnimNode_ConvertComponentToLocalSpace ToLocal;
	explicit FFPSAnimProxy(UAnimInstance* Owner) : FAnimInstanceProxy(Owner) {}
	virtual void Initialize(UAnimInstance* Instance) override
	{
		FAnimInstanceProxy::Initialize(Instance);
		UFPSAnimInstance* Anim = CastChecked<UFPSAnimInstance>(Instance);
		Hold.SetSequence(Anim->HoldAnimation);
		Fire.SetSequence(Anim->FireAnimation);
		Reload.SetSequence(Anim->ReloadAnimation);
		Firing.Base.SetLinkNode(&Hold);
		Firing.Additive.SetLinkNode(&Fire);
		Result.A.SetLinkNode(&Firing);
		Result.B.SetLinkNode(&Reload);
		ToComponent.LocalPose.SetLinkNode(&Result);
		LeftGrip.ComponentPose.SetLinkNode(&ToComponent);
		LeftGrip.IKBone.BoneName = TEXT("hand_l");
		LeftGrip.EffectorLocationSpace = BCS_BoneSpace;
		LeftGrip.EffectorTarget.BoneReference.BoneName = TEXT("hand_r");
		// Template rifle's foregrip, expressed in the right wrist's space.
		LeftGrip.EffectorLocation = FVector(-35.5f,-5.5f,3);
		LeftGrip.JointTargetLocationSpace = BCS_ComponentSpace;
		LeftGrip.JointTargetLocation = FVector(-65,10,100);
		LeftGrip.bMaintainEffectorRelRot = true;
		Fingers.SetNum(15);
		FAnimNode_Base* Previous = &LeftGrip;
		int32 Index = 0;
		for (const TCHAR* Finger : {TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky"),TEXT("thumb")})
		{
			for (int32 Joint=1; Joint<=3; ++Joint)
			{
				FAnimNode_ModifyBone& Node = Fingers[Index++];
				Node.BoneToModify.BoneName = FName(FString::Printf(TEXT("%s_%02d_l"),Finger,Joint));
				Node.RotationMode = BMM_Additive;
				Node.RotationSpace = BCS_BoneSpace;
				Node.Rotation = FRotator(FCString::Strcmp(Finger,TEXT("thumb")) == 0 ? 15 : (Joint == 1 ? 45 : 50),0,0);
				Node.ComponentPose.SetLinkNode(Previous);
				Previous = &Node;
			}
		}
		ToLocal.ComponentPose.SetLinkNode(Previous);
		ToLocal.Initialize_AnyThread(FAnimationInitializeContext(this));
	}
	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
		const AFPSCharacter* Character = Cast<AFPSCharacter>(Instance->TryGetPawnOwner());
		if (!Character) { return; }
		const UFPSRifleComponent* Rifle = Character->GetRifle();
		const float Now = Character->GetWorld()->GetTimeSeconds();
		Hold.SetExplicitTime(FMath::Fmod(Now, Hold.GetSequence()->GetPlayLength()));
		const float SinceShot = Rifle->GetTimeSinceShot();
		Fire.SetExplicitTime(FMath::Min(SinceShot, Fire.GetSequence()->GetPlayLength()));
		Firing.Alpha = SinceShot < Fire.GetSequence()->GetPlayLength() && !Rifle->IsReloading() ? 1 : 0;
		const float Progress = Rifle->GetReloadProgress();
		Reload.SetExplicitTime(Progress * Reload.GetSequence()->GetPlayLength());
		Result.Alpha = Rifle->IsReloading() ? FMath::Min(FMath::Clamp(Progress * 18,0.f,1.f),
			FMath::Clamp((1-Progress)*18,0.f,1.f)) : 0;
		LeftGrip.Alpha = 1 - Result.Alpha;
		for (FAnimNode_ModifyBone& Finger : Fingers) { Finger.Alpha = 1 - Result.Alpha; }
	}
	virtual void CacheBones() override { ToLocal.CacheBones_AnyThread(FAnimationCacheBonesContext(this)); }
	virtual void UpdateAnimationNode(const FAnimationUpdateContext& Context) override { ToLocal.Update_AnyThread(Context); }
	virtual bool Evaluate(FPoseContext& Output) override { ToLocal.Evaluate_AnyThread(Output); return true; }
};
}

UFPSAnimInstance::UFPSAnimInstance()
{
	RootMotionMode = ERootMotionMode::IgnoreRootMotion;
	HoldAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/FPS/Characters/Manny/Anims/Rifle/MF_Rifle_Idle_ADS"));
	FireAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/FPS/Characters/Manny/Anims/Rifle/MM_Rifle_Fire"));
	ReloadAnimation = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/SlayTheSpireDemo/FPS/Characters/Manny/Anims/Rifle/MM_Rifle_Reload"));
}
FAnimInstanceProxy* UFPSAnimInstance::CreateAnimInstanceProxy() { return new FFPSAnimProxy(this); }
void UFPSAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete Proxy; }
