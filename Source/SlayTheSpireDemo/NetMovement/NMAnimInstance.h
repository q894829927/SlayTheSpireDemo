#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "NMAnimInstance.generated.h"

class UAnimSequence;
class UPoseSearchDatabase;

UENUM(BlueprintType)
enum class ENMSlideAnimation : uint8 { None, Enter, Loop, Exit };

/** Cosmetic FootOut playback. CMC alone owns slide movement and replication. */
UCLASS()
class SLAYTHESPIREDEMO_API UNMAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	UPROPERTY(EditDefaultsOnly, Category="Slide") TObjectPtr<UAnimSequence> SlideEnter;
	/** Source clip time at which Enter begins, before the 1.7 s Loop handoff. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideEnterStartTime = .9f;
	/** Time spent blending the current pose into Enter. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideEnterBlendInTime = .3f;
	UPROPERTY(EditDefaultsOnly, Category="Slide") TObjectPtr<UAnimSequence> SlideLoop;
	UPROPERTY(EditDefaultsOnly, Category="Slide") TObjectPtr<UAnimSequence> SlideExitStand;
	UPROPERTY(EditDefaultsOnly, Category="Slide") TObjectPtr<UAnimSequence> SlideExitRun;
	UPROPERTY(EditDefaultsOnly, Category="Slide") TObjectPtr<UAnimSequence> SlideExitCrouch;
	/** Manual start time until the exit's Pose Search database is configured. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideExitStartTime = .15f;
	/** Game Animation Sample idle transition: stand/crouch blend over 0.5 seconds. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideExitBlendInTime = .5f;
	/** Game Animation Sample moving transition: blend over 0.2 seconds. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideExitRunBlendInTime = .2f;
	/** Time-factor profile on this Manny skeleton; root 0.5, legs/foot IK 0.75. */
	UPROPERTY(EditDefaultsOnly, Category="Slide")
	FName SlideExitBlendProfileName = TEXT("FastFeet_FastRoot");
	/** Tag of the Pose History node recording the final AnimGraph pose. */
	UPROPERTY(EditDefaultsOnly, Category="Slide|Pose Match")
	FName SlidePoseHistoryName = TEXT("SlidePoseHistory");
	/** Each database contains only its corresponding, unmirrored Manny exit clip. */
	UPROPERTY(EditDefaultsOnly, Category="Slide|Pose Match") TObjectPtr<UPoseSearchDatabase> SlideExitStandDatabase;
	UPROPERTY(EditDefaultsOnly, Category="Slide|Pose Match") TObjectPtr<UPoseSearchDatabase> SlideExitRunDatabase;
	UPROPERTY(EditDefaultsOnly, Category="Slide|Pose Match") TObjectPtr<UPoseSearchDatabase> SlideExitCrouchDatabase;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") ENMSlideAnimation SlideAnimation = ENMSlideAnimation::None;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") bool bSlideAnimationActive = false;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") bool bUseCrouchPose = false;
private:
	void PlaySlide(UAnimSequence* Sequence, ENMSlideAnimation Phase, float Rate, int32 Loops = 1,
		UPoseSearchDatabase* ExitDatabase = nullptr);
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> ActiveSlideMontage;
	float SlideReleaseTime = 0;
	bool bExitingCrouched = false;
};
