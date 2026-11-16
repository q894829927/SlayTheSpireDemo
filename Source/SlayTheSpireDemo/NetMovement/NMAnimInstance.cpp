#include "NMAnimInstance.h"
#include "NMCharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"

void UNMAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	bWasSliding = bExitingCrouched = bSlideAnimationActive = false;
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
	if (bSliding && !bWasSliding)
	{
		// Keep the complete captured sequence, including its settled slide tail.
		PlaySlide(SlideEnter, ENMSlideAnimation::Enter, 4.5f);
	}
	else if (bSliding && SlideAnimation == ENMSlideAnimation::Enter && ActiveSlideMontage
		&& (!Montage_IsPlaying(ActiveSlideMontage)
			|| Montage_GetPosition(ActiveSlideMontage) >= ActiveSlideMontage->GetPlayLength() - .02f))
	{
		PlaySlide(SlideLoop, ENMSlideAnimation::Loop, 1.f, MAX_int32);
	}
	else if (!bSliding && bWasSliding && !Movement->IsFalling())
	{
		if (SlideAnimation == ENMSlideAnimation::Enter && ActiveSlideMontage
			&& Montage_GetPosition(ActiveSlideMontage) < .9f)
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
	// Falling must show the airborne pose; a low-ceiling exit must not keep the
	// character visually crouched once CMC has successfully stood up.
	if (ActiveSlideMontage && Montage_IsPlaying(ActiveSlideMontage) && (Movement->IsFalling()
		|| (SlideAnimation == ENMSlideAnimation::Exit && bExitingCrouched && !Character->bIsCrouched)))
	{
		Montage_Stop(.1f, ActiveSlideMontage);
	}
	bWasSliding = bSliding;
	bSlideAnimationActive = ActiveSlideMontage && Montage_IsActive(ActiveSlideMontage);
	if (!bSlideAnimationActive) { SlideAnimation = ENMSlideAnimation::None; }
}
