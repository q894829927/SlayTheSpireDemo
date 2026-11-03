#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MVMeleeComponent.h"
#include "MVAnimInstance.generated.h"

class UAnimSequence;
class UMVCharacterVisualComponent;

/** Directions in character space: +X forward, +Y right, +Z up. Cosmetic only. */
USTRUCT(BlueprintType)
struct FMVSwordArmPose
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Sword")
	FVector UpperArmDirection = FVector(0.25f, 0.1f, -1.0f);
	UPROPERTY(EditAnywhere, Category = "Sword")
	FVector ForearmDirection = FVector(0.8f, 0.0f, 0.25f);
	UPROPERTY(EditAnywhere, Category = "Sword")
	FVector BladeDirection = FVector(0.45f, 0.0f, 0.9f);
};

/** Game-thread presentation snapshot consumed by the standard AnimBP graph. */
UCLASS(Transient, Blueprintable)
class SLAYTHESPIREDEMO_API UMVAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UMVAnimInstance();
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	void ResetVisualAnimation();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> RunAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> JumpAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> FallAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> LandAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> DashAnimation;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Metroidvania|Attack")
	TObjectPtr<UAnimSequence> AttackAnimation;

	/** Source-clip positions sampled by the Gameplay windup, active and recovery phases. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackWindupEndRatio = 0.40f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackActiveEndRatio = 0.60f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Attack", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackFinishRatio = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Animation", meta = (ClampMin = "1"))
	float RunReferenceSpeed = 600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Animation", meta = (ClampMin = "0.01"))
	float TransitionTime = 0.07f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Animation", meta = (ClampMin = "0.01"))
	float LandingBlendTime = 0.14f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Sword")
	FMVSwordArmPose ReadyPose;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Sword")
	FMVSwordArmPose WindupPose;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Sword")
	FMVSwordArmPose StrikePose;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Sword")
	FRotator FingerCurl = FRotator(65.0f, 0.0f, 0.0f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Metroidvania|Sword")
	FRotator ThumbCurl = FRotator(25.0f, -20.0f, 0.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float GroundSpeed = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	FName LocomotionState = TEXT("Idle");
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	EMVMeleePhase AttackPhase = EMVMeleePhase::Idle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float AttackProgress = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Attack")
	float AttackAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Attack")
	float AttackAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Attack")
	float AttackFullBodyAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float VerticalSpeed = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bIsGrounded = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bIsDashing = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	int32 JumpCount = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	int32 JumpSerial = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	int32 DashSerial = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	int32 ResetSerial = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float RunPlayRate = 0.25f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float GroundBlendAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float LandingAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float DashBlendAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float IdleAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float RunAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float JumpAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float FallAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float LandingAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float DashAnimationTime = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bPlayGrounded = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bPlayJump = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bPlayDoubleJump = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bPlayFall = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	bool bPlayLand = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	FVector RootTranslation = FVector::ZeroVector;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	FRotator RootRotation = FRotator::ZeroRotator;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float RootLockAlpha = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Sword")
	FRotator UpperArmRotation = FRotator::ZeroRotator;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Sword")
	FRotator ForearmRotation = FRotator::ZeroRotator;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Sword")
	FRotator HandRotation = FRotator::ZeroRotator;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Sword")
	float SwordPoseAlpha = 0.0f;

private:
	void ResetSnapshot();
	void CacheReferencePose();
	void UpdateAttackAnimation(float DeltaSeconds);
	void UpdateSwordPose(const UMVCharacterVisualComponent* Visual);
	FQuat ReferenceArmRotation[3] = {FQuat::Identity, FQuat::Identity, FQuat::Identity};
	FVector ReferenceArmDirection[2] = {FVector::ForwardVector, FVector::ForwardVector};
	bool bReferenceArmValid = false;
	bool bWasGrounded = true;
	bool bWasDashing = false;
	int32 PreviousJumpSerial = 0;
	int32 PreviousDashSerial = 0;
	float LandingRemaining = 0.0f;
	float StationaryAttackWeight = 0.0f;
};
