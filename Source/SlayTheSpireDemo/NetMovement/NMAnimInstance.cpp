#include "NMAnimInstance.h"
#include "NMCharacterMovementComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchLibrary.h"

namespace
{
// The complete FootOut assets contain long sliding/idle tails. These are pose
// handoff times in the source clips, not cropped assets or movement deadlines.
// The pelvis is low by 1.05 s, but the hands and feet settle later.
constexpr float EnterToLoopTime = 1.7f;
constexpr float EnterLoweringTime = .65f;
constexpr float ExitToLocomotionTime = 1.1f;
}

void UNMAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	bExitingCrouched = bSlideAnimationActive = bUseCrouchPose = false;
	SlideReleaseTime = 0;
	SlideAnimation = ENMSlideAnimation::None;
	ActiveSlideMontage = nullptr;
}

void UNMAnimInstance::PlaySlide(UAnimSequence* Sequence, ENMSlideAnimation Phase, float Rate, int32 Loops,
	UPoseSearchDatabase* ExitDatabase)
{
	float StartTime = 0.f;
	float BlendInTime = .2f;
	if (Phase == ENMSlideAnimation::Enter)
	{
		StartTime = SlideEnterStartTime;
		BlendInTime = SlideEnterBlendInTime;
	}
	else if (Phase == ENMSlideAnimation::Exit)
	{
		StartTime = bExitingCrouched ? 0.f : SlideExitStartTime;
		BlendInTime = Sequence == SlideExitRun ? SlideExitRunBlendInTime : SlideExitBlendInTime;
		if (ExitDatabase)
		{
			// One search at the transition boundary, using the pose actually displayed
			// last frame. Do not bias this search toward continuing the sliding clip.
			FPoseSearchBlueprintResult Match;
			UPoseSearchLibrary::MotionMatch(this, {ExitDatabase}, SlidePoseHistoryName, {}, {}, Match);
			if (Match.SelectedAnim == Sequence && !Match.bIsMirrored
				&& (bExitingCrouched || Match.SelectedTime < ExitToLocomotionTime))
			{
				StartTime = Match.SelectedTime;
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("Slide exit pose match failed for %s. Check Pose History, "
					"the Manny database, and its entry range. Using manual start %.3f s."), *GetNameSafe(Sequence), StartTime);
			}
		}
	}
	FMontageBlendSettings BlendIn(BlendInTime);
	if (Phase == ENMSlideAnimation::Exit)
	{
		// CHT_MoverCharacterAnimations_PoseMatch uses these for FootOut exits.
		BlendIn.Blend.BlendOption = EAlphaBlendOption::QuadraticInOut;
		BlendIn.BlendProfile = CurrentSkeleton->GetBlendProfile(SlideExitBlendProfileName);
	}
	ActiveSlideMontage = PlaySlotAnimationAsDynamicMontage_WithBlendSettings(
		Sequence, TEXT("DefaultSlot"), BlendIn, FMontageBlendSettings(.15f), Rate, Loops, -1.f, StartTime);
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
	else if (bSliding && SlideAnimation == ENMSlideAnimation::Enter && bPlaying
		&& Montage_GetPosition(ActiveSlideMontage) >= EnterToLoopTime)
	{
		// Hand off while Enter still has full weight, before its automatic fade.
		PlaySlide(SlideLoop, ENMSlideAnimation::Loop, 1.f, MAX_int32);
	}
	else if (bSliding && (!bPlaying || SlideAnimation == ENMSlideAnimation::Exit))
	{
		// An interrupted exit may still be on the ground. Rejoin the slide pose
		// instead of replaying the standing first frame of Enter on every press.
		const bool bStillLowered = bSlideAnimationActive
			&& GetSkelMeshComponent()->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z < 60.f;
		if (bStillLowered) { PlaySlide(SlideLoop, ENMSlideAnimation::Loop, 1.f, MAX_int32); }
		else { PlaySlide(SlideEnter, ENMSlideAnimation::Enter, 1.f); }
	}
	else if (!bSliding && SlideAnimation == ENMSlideAnimation::Exit && bPlaying
		&& !bExitingCrouched && Montage_GetPosition(ActiveSlideMontage) >= ExitToLocomotionTime)
	{
		// Once upright, locomotion must reflect current movement immediately;
		// the clip's idle/run tail must not hold a stationary pose over walking.
		Montage_Stop(.15f, ActiveSlideMontage);
	}
	else if (!bSliding && bPlaying && SlideReleaseTime >= .12f
		&& (SlideAnimation == ENMSlideAnimation::Enter || SlideAnimation == ENMSlideAnimation::Loop))
	{
		// Coalesce very short key-up gaps cosmetically; CMC still releases immediately.
		// Starting part-way through the clip must not make a tap look like a fully
		// established slide: allow direct cancellation until Enter has blended in.
		const float EnterCancelTime = FMath::Max(EnterLoweringTime,
			SlideEnterStartTime + SlideEnterBlendInTime * Montage_GetPlayRate(ActiveSlideMontage));
		if (SlideAnimation == ENMSlideAnimation::Enter && ActiveSlideMontage
			&& Montage_GetPosition(ActiveSlideMontage) - SlideReleaseTime * Montage_GetPlayRate(ActiveSlideMontage) < EnterCancelTime)
		{
			// Released before lowering or completing blend-in: return to locomotion.
			Montage_Stop(.1f, ActiveSlideMontage);
		}
		else
		{
			bExitingCrouched = Character->bIsCrouched;
			const bool bMovingExit = !Movement->GetCurrentAcceleration().IsNearlyZero()
				&& Character->GetVelocity().SizeSquared2D() > FMath::Square(200.f);
			UAnimSequence* Exit = bExitingCrouched ? SlideExitCrouch : (bMovingExit ? SlideExitRun : SlideExitStand);
			UPoseSearchDatabase* Database = bExitingCrouched ? SlideExitCrouchDatabase
				: (bMovingExit ? SlideExitRunDatabase : SlideExitStandDatabase);
			PlaySlide(Exit, ENMSlideAnimation::Exit, 1.f, 1, Database);
		}
	}
	// IsActive becomes false at the START of blend-out. Keep foot IK disabled
	// until the outgoing pose has actually lost its weight.
	const FAnimMontageInstance* Instance = ActiveSlideMontage ? GetInstanceForMontage(ActiveSlideMontage) : nullptr;
	bSlideAnimationActive = Instance && (Instance->IsActive() || Instance->GetWeight() > ZERO_ANIMWEIGHT_THRESH);
	if (!bSlideAnimationActive) { SlideAnimation = ENMSlideAnimation::None; }
}
