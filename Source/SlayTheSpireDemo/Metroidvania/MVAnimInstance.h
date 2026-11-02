#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MVMeleeComponent.h"
#include "MVAnimInstance.generated.h"

class UAnimSequence;
struct FMVAnimInstanceProxy;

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

/** Small native animation graph. Movement and damage remain entirely in Gameplay. */
UCLASS(Transient, Blueprintable)
class SLAYTHESPIREDEMO_API UMVAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UMVAnimInstance();
	void ResetVisualAnimation();

	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;
	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> RunAnimation;
	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> JumpAnimation;
	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> FallAnimation;
	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> LandAnimation;
	UPROPERTY(EditDefaultsOnly, Category = "Metroidvania|Animation")
	TObjectPtr<UAnimSequence> DashAnimation;

	UPROPERTY(EditAnywhere, Category = "Metroidvania|Animation", meta = (ClampMin = "1"))
	float RunReferenceSpeed = 600.0f;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Animation", meta = (ClampMin = "0.01"))
	float TransitionTime = 0.07f;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Animation", meta = (ClampMin = "0.01"))
	float LandingBlendTime = 0.14f;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FMVSwordArmPose ReadyPose;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FMVSwordArmPose WindupPose;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FMVSwordArmPose StrikePose;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FRotator FingerCurl = FRotator(65.0f, 0.0f, 0.0f);
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FRotator ThumbCurl = FRotator(25.0f, -20.0f, 0.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float GroundSpeed = 0.0f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	FName LocomotionState = TEXT("Idle");
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	EMVMeleePhase AttackPhase = EMVMeleePhase::Idle;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Metroidvania|Animation")
	float AttackProgress = 0.0f;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	friend struct FMVAnimInstanceProxy;
	uint32 ResetSerial = 0;
};
