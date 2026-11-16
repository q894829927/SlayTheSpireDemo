#include "NMAnimInstance.h"
#include "NMCharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

void UNMAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	bExitingCrouched = bSlideAnimationActive = bUseCrouchPose = false;
	SlideReleaseTime = 0;
	SlideAnimation = ENMSlideAnimation::None;
	ActiveSlideMontage = nullptr;
}

void UNMAnimInstance::PlaySlide(UAnimSequence* Sequence, ENMSlideAnimation Phase, float Rate, int32 Loops)
{
	ActiveSlideMontage = PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), .1f, .15f, Rate, Loops);
	SlideAnimation = ActiveSlideMontage ? Phase : ENMSlideAnimation::None;
}

void UNMAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner());
	const auto* Movement = Character ? Cast<UNMCharacterMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Movement) { return; }
	const bool bSliding = Movement->IsSliding();
	// Slide uses a crouched collision capsule, but its base pose must stay in
	// locomotion while Enter blends in. The fixed crouch pose otherwise dips
	// the body before Enter pulls it upright again in the next few frames.
	bUseCrouchPose = Character->bIsCrouched && !bSliding;
	SlideReleaseTime = bSliding ? 0.f : SlideReleaseTime + DeltaSeconds;
	const bool bPlaying = ActiveSlideMontage && Montage_IsPlaying(ActiveSlideMontage);
	if (Movement->IsFalling()
		|| (SlideAnimation == ENMSlideAnimation::Exit && bExitingCrouched && !Character->bIsCrouched && !bSliding))
	{
		if (bPlaying) { Montage_Stop(.1f, ActiveSlideMontage); }
	}
	else if (bSliding && (!bPlaying || SlideAnimation == ENMSlideAnimation::Exit))
	{
		// An interrupted exit may still be on the ground. Rejoin the slide pose
		// instead of replaying the standing first frame of Enter on every press.
		const bool bStillLowered = bSlideAnimationActive
			&& GetSkelMeshComponent()->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z < 60.f;
		if (bStillLowered) { PlaySlide(SlideLoop, ENMSlideAnimation::Loop, 1.f, MAX_int32); }
		else { PlaySlide(SlideEnter, ENMSlideAnimation::Enter, 4.5f); }
	}
	else if (bSliding && SlideAnimation == ENMSlideAnimation::Enter && ActiveSlideMontage
		&& Montage_GetPosition(ActiveSlideMontage) >= ActiveSlideMontage->GetPlayLength() - .02f)
	{
		PlaySlide(SlideLoop, ENMSlideAnimation::Loop, 1.f, MAX_int32);
	}
	else if (!bSliding && bPlaying && SlideReleaseTime >= .12f
		&& (SlideAnimation == ENMSlideAnimation::Enter || SlideAnimation == ENMSlideAnimation::Loop))
	{
		// Coalesce very short key-up gaps cosmetically; CMC still releases immediately.
		if (SlideAnimation == ENMSlideAnimation::Enter && ActiveSlideMontage
			&& Montage_GetPosition(ActiveSlideMontage) - SlideReleaseTime * Montage_GetPlayRate(ActiveSlideMontage) < .9f)
		{
			// Released before the body lowered: blend directly back to locomotion.
			Montage_Stop(.1f, ActiveSlideMontage);
		}
		else
		{
			bExitingCrouched = Character->bIsCrouched;
			const bool bMovingExit = !Movement->GetCurrentAcceleration().IsNearlyZero()
				&& Character->GetVelocity().SizeSquared2D() > FMath::Square(200.f);
			UAnimSequence* Exit = bExitingCrouched ? SlideExitCrouch : (bMovingExit ? SlideExitRun : SlideExitStand);
			PlaySlide(Exit, ENMSlideAnimation::Exit, 2.f);
		}
	}
	// IsActive becomes false at the START of blend-out. Keep foot IK disabled
	// until the outgoing pose has actually lost its weight.
	const FAnimMontageInstance* Instance = ActiveSlideMontage ? GetInstanceForMontage(ActiveSlideMontage) : nullptr;
	bSlideAnimationActive = Instance && (Instance->IsActive() || Instance->GetWeight() > ZERO_ANIMWEIGHT_THRESH);
	if (!bSlideAnimationActive) { SlideAnimation = ENMSlideAnimation::None; }
}
