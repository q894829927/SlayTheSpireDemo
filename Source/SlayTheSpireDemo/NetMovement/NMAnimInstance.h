#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "NMAnimInstance.generated.h"

class UAnimSequence;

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
	/** Source start time for standing/running exits; crouched exits keep their full lead-in. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideExitStartTime = .15f;
	/** Blend from the sliding pose into a standing/running exit. */
	UPROPERTY(EditDefaultsOnly, Category="Slide", meta=(ClampMin="0.0", Units="s"))
	float SlideExitBlendInTime = .3f;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") ENMSlideAnimation SlideAnimation = ENMSlideAnimation::None;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") bool bSlideAnimationActive = false;
	UPROPERTY(BlueprintReadOnly, Transient, Category="Slide") bool bUseCrouchPose = false;
private:
	void PlaySlide(UAnimSequence* Sequence, ENMSlideAnimation Phase, float Rate, int32 Loops = 1);
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> ActiveSlideMontage;
	float SlideReleaseTime = 0;
	bool bExitingCrouched = false;
};
