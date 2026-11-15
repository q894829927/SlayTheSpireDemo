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
	return bWantsToSprint && MovementMode == MOVE_Walking && !IsCrouching() && !bCombatMovementLocked && !HasAnimRootMotion();
}

float UNMCharacterMovementComponent::GetMaxSpeed() const
{
	if (bCombatMovementLocked) { return 0; }
	if (IsSliding()) { return SprintSpeed + SlideEntryBoost; }
	if (IsSprinting()) { return SprintSpeed; }
	return Super::GetMaxSpeed();
}

float UNMCharacterMovementComponent::GetMaxAcceleration() const
{
	return bCombatMovementLocked ? 0.f : Super::GetMaxAcceleration();
}

void UNMCharacterMovementComponent::SetCombatMovementLocked(bool bLocked)
{
	bCombatMovementLocked = bLocked;
	if (bLocked && IsSliding())
	{
		SetMovementMode(CurrentFloor.IsWalkableFloor() ? MOVE_Walking : MOVE_Falling);
	}
	// Unlock never forces Walking: hit launches and ledges retain their real mode.
}

bool UNMCharacterMovementComponent::IsMovingOnGround() const
{
	return IsSliding() || Super::IsMovingOnGround();
}

void UNMCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	const bool bBlockSlide = bCombatMovementLocked || HasAnimRootMotion();
	if (bCombatMovementLocked) { Acceleration = FVector::ZeroVector; }
	if (IsSliding() && (!bWantsToSlide || bBlockSlide))
	{
		SetMovementMode(CurrentFloor.IsWalkableFloor() ? MOVE_Walking : MOVE_Falling);
	}
	else if (MovementMode == MOVE_Walking && bWantsToSlide && !bBlockSlide && Velocity.SizeSquared2D() >= FMath::Square(SlideEntrySpeed))
	{
		// The boost is an input-driven transition, never a replicated-mode callback.
		Velocity += Velocity.GetSafeNormal2D() * SlideEntryBoost;
		SetMovementMode(MOVE_Custom, SlideMode);
	}
	// Holding Ctrl below the slide threshold remains crouched; it cannot repeatedly boost.
	bWantsToCrouch = bWantsToSlide && IsMovingOnGround() && !bBlockSlide;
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
	if (IsSliding() && Velocity.SizeSquared2D() < FMath::Square(SlideExitSpeed))
	{
		SetMovementMode(MOVE_Walking);
	}
}

void UNMCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (!IsSliding()) { Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration); return; }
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
	if (bCombatMovementLocked) { return CurrentRotation; }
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
	bSavedSprint = bSavedSlide = false;
}

uint8 FSavedMove_NM::GetCompressedFlags() const
{
	return Super::GetCompressedFlags() | (bSavedSprint ? FLAG_Custom_0 : 0) | (bSavedSlide ? FLAG_Custom_1 : 0);
}

bool FSavedMove_NM::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const
{
	const FSavedMove_NM& Other = static_cast<const FSavedMove_NM&>(*NewMove);
	return bSavedSprint == Other.bSavedSprint && bSavedSlide == Other.bSavedSlide && Super::CanCombineWith(NewMove, Character, MaxDelta);
}

void FSavedMove_NM::SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
	const auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	bSavedSprint = Movement->bWantsToSprint;
	bSavedSlide = Movement->bWantsToSlide;
}

void FSavedMove_NM::PrepMoveFor(ACharacter* Character)
{
	Super::PrepMoveFor(Character);
	auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	Movement->SetSprintIntent(bSavedSprint);
	Movement->SetSlideIntent(bSavedSlide);
}
