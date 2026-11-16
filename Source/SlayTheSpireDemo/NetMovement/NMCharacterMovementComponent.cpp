#include "NMCharacterMovementComponent.h"
#include "GameFramework/Character.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

DEFINE_LOG_CATEGORY_STATIC(LogNetMovement, Log, All);

UNMCharacterMovementComponent::UNMCharacterMovementComponent()
{
	MaxWalkSpeed = 420;
	MaxWalkSpeedCrouched = 180;
	SetCrouchedHalfHeight(48);
	GetNavAgentPropertiesRef().bCanCrouch = true;
	bCanWalkOffLedgesWhenCrouching = true;
}

bool UNMCharacterMovementComponent::IsSliding() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == SlideMode;
}

bool UNMCharacterMovementComponent::IsSprinting() const
{
	return bWantsToSprint && MovementMode == MOVE_Walking && !IsCrouching() && !HasAnimRootMotion();
}

float UNMCharacterMovementComponent::GetMaxSpeed() const
{
	if (IsSliding()) { return SprintSpeed + SlideEntryBoost; }
	if (IsSprinting()) { return SprintSpeed; }
	return Super::GetMaxSpeed();
}

bool UNMCharacterMovementComponent::IsMovingOnGround() const
{
	return IsSliding() || Super::IsMovingOnGround();
}

void UNMCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	// Remote copies have no local input history. Keep their replicated mode and
	// crouch state instead of treating their empty intent as a slide release.
	if (CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
		return;
	}
	const bool bSlidePressed = bWantsToSlide && !bSlidePressedLastMove;
	bSlidePressedLastMove = bWantsToSlide;
	if (IsSliding() && (!bWantsToSlide || HasAnimRootMotion()))
	{
		SetMovementMode(CurrentFloor.IsWalkableFloor() ? MOVE_Walking : MOVE_Falling);
	}
	else if (MovementMode == MOVE_Walking && bSlidePressed && !HasAnimRootMotion())
	{
		// Start from rest/walking too. Direction uses CMC's existing simulated data;
		// only a new press gets the impulse, never a held key or replicated mode.
		FVector Direction = Velocity.GetSafeNormal2D();
		if (Direction.IsNearlyZero()) { Direction = Acceleration.GetSafeNormal2D(); }
		if (Direction.IsNearlyZero()) { Direction = CharacterOwner->GetActorForwardVector().GetSafeNormal2D(); }
		Velocity = Direction * (FMath::Max(Velocity.Size2D(), SlideEntrySpeed) + SlideEntryBoost);
		SetMovementMode(MOVE_Custom, SlideMode);
	}
	// Crouch is the slide's collision shape. Failed uncrouch under a ceiling is
	// handled by CMC and retried when there is room, independently of the key.
	bWantsToCrouch = IsSliding();
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

void UNMCharacterMovementComponent::OnMovementModeChanged(EMovementMode PreviousMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMode, PreviousCustomMode);
	if (IsSliding() && HasValidData())
	{
		bCrouchMaintainsBaseLocation = true;
		FindFloor(UpdatedComponent->GetComponentLocation(), CurrentFloor, false);
		AdjustFloorHeight();
		SetBaseFromFloor(CurrentFloor);
	}
}

void UNMCharacterMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (!IsSliding()) { Super::PhysCustom(DeltaTime, Iterations); return; }
	TRACE_CPUPROFILER_EVENT_SCOPE(NM_PhysSlide);
	// Reuse CMC's swept floor movement, steps, ramps, substeps and falling transition.
	PhysWalking(DeltaTime, Iterations);
	if (IsSliding() && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy
		&& Velocity.SizeSquared2D() < FMath::Square(SlideExitSpeed))
	{
		SetMovementMode(MOVE_Walking);
		bWantsToCrouch = false;
		// Resolve the exit shape now, so animation observes the actual ceiling
		// result instead of the preceding slide's crouch state for one frame.
		UnCrouch(false);
	}
}

void UNMCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (!IsSliding()) { Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration); return; }
	if (CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy) { return; }
	const FVector InputAcceleration = Acceleration;
	Acceleration = FVector::ZeroVector;
	Super::CalcVelocity(DeltaTime, SlideFriction, false, SlideDeceleration);
	Acceleration = InputAcceleration;
	const float Speed = Velocity.Size2D();
	const FVector Lateral = FVector::VectorPlaneProject(InputAcceleration.GetSafeNormal2D(), Velocity.GetSafeNormal2D());
	Velocity = (Velocity + Lateral * SlideSteeringAcceleration * DeltaTime).GetSafeNormal2D() * Speed;
}

FRotator UNMCharacterMovementComponent::ComputeOrientToMovementRotation(const FRotator& CurrentRotation, float DeltaTime, FRotator& DeltaRotation) const
{
	return IsSliding() && !Velocity.IsNearlyZero() ? Velocity.Rotation() : Super::ComputeOrientToMovementRotation(CurrentRotation, DeltaTime, DeltaRotation);
}

FNetworkPredictionData_Client* UNMCharacterMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		auto* MutableThis = const_cast<UNMCharacterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_NM(*this);
	}
	return ClientPredictionData;
}

int32 UNMCharacterMovementComponent::GetSavedMoveCount() const
{
	return ClientPredictionData ? ClientPredictionData->SavedMoves.Num() : -1;
}

void UNMCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsToSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsToSlide = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

void UNMCharacterMovementComponent::OnClientCorrectionReceived(FNetworkPredictionData_Client_Character& ClientData, float TimeStamp,
	FVector NewLocation, FVector NewVelocity, FMovementBaseInterfaceData* NewBase, FName NewBaseBoneName,
	bool bHasBase, bool bBaseRelativePosition, uint8 ServerMovementMode, FVector ServerGravityDirection)
{
	Super::OnClientCorrectionReceived(ClientData, TimeStamp, NewLocation, NewVelocity, NewBase, NewBaseBoneName,
		bHasBase, bBaseRelativePosition, ServerMovementMode, ServerGravityDirection);
	++CorrectionCount;
	if (ClientData.LastAckedMove.IsValid())
	{
		LastCorrectionDistance = FVector::Distance(ClientData.LastAckedMove->SavedLocation, NewLocation);
		MaxCorrectionDistance = FMath::Max(MaxCorrectionDistance, LastCorrectionDistance);
		UE_LOG(LogNetMovement, Log, TEXT("Correction %s t=%.3f distance=%.3f mode=%u saved=%d"),
			*GetNameSafe(CharacterOwner), TimeStamp, LastCorrectionDistance, ServerMovementMode, ClientData.SavedMoves.Num());
	}
}

void FSavedMove_NM::Clear()
{
	Super::Clear();
	bSavedSprint = bSavedSlide = bSavedSlidePressedLastMove = bPrecedesSlideInput = false;
}

uint8 FSavedMove_NM::GetCompressedFlags() const
{
	return Super::GetCompressedFlags() | (bSavedSprint ? FLAG_Custom_0 : 0) | (bSavedSlide ? FLAG_Custom_1 : 0);
}

bool FSavedMove_NM::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	const FSavedMove_NM& Other = static_cast<const FSavedMove_NM&>(*NewMove);
	return bSavedSprint == Other.bSavedSprint && bSavedSlide == Other.bSavedSlide
		&& bSavedSlidePressedLastMove == Other.bSavedSlidePressedLastMove
		&& Super::CanCombineWith(NewMove, Character, MaxDelta);
}

bool FSavedMove_NM::IsImportantMove(const FSavedMovePtr& LastAckedMove) const
{
	return bPrecedesSlideInput || Super::IsImportantMove(LastAckedMove);
}

void FSavedMove_NM::SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
	const auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	bSavedSprint = Movement->bWantsToSprint;
	bSavedSlide = Movement->bWantsToSlide;
	bSavedSlidePressedLastMove = Movement->bSlidePressedLastMove;
	if (bSavedSlide != bSavedSlidePressedLastMove)
	{
		bForceNoCombine = true;
		// If the first slide packet is lost, resend the preceding timestamp too.
		// Otherwise the server applies the impulse to the missing idle interval.
		if (!ClientData.SavedMoves.IsEmpty())
		{
			auto& Previous = static_cast<FSavedMove_NM&>(*ClientData.SavedMoves.Last());
			Previous.bPrecedesSlideInput = true;
			Previous.bForceNoCombine = true;
		}
	}
}

void FSavedMove_NM::PrepMoveFor(ACharacter* Character)
{
	Super::PrepMoveFor(Character);
	auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	Movement->SetSprintIntent(bSavedSprint);
	Movement->SetSlideIntent(bSavedSlide);
	Movement->bSlidePressedLastMove = bSavedSlidePressedLastMove;
}
