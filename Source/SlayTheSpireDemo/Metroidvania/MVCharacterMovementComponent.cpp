#include "MVCharacterMovementComponent.h"

#include "MVCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

UMVCharacterMovementComponent::UMVCharacterMovementComponent()
{
	MaxWalkSpeed = 600.0f;
	MaxAcceleration = 6000.0f;
	BrakingDecelerationWalking = 6000.0f;
	JumpZVelocity = 850.0f;
	GravityScale = 2.4f;
	AirControl = 0.75f;
	bOrientRotationToMovement = false;
	SetPlaneConstraintNormal(FVector::RightVector);
	SetPlaneConstraintOrigin(FVector::ZeroVector);
	SetPlaneConstraintEnabled(true);
	bSnapToPlaneAtStart = true;
}

bool UMVCharacterMovementComponent::IsDashing() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == DashMode;
}

float UMVCharacterMovementComponent::GetDashCooldownRemaining() const
{
	return GetWorld() ? static_cast<float>(FMath::Max(0.0, DashReadyAt - GetWorld()->GetTimeSeconds())) : 0.0f;
}

bool UMVCharacterMovementComponent::RequestDash(float Direction)
{
	AMVCharacter* Character = Cast<AMVCharacter>(CharacterOwner);
	if (!Character || !Character->CanRequestDash() || !HasValidData() || GetDashCooldownRemaining() > 0.0f
		|| (!IsMovingOnGround() && !IsFalling()) || (!IsMovingOnGround() && bAirDashUsed)
		|| !FMath::IsFinite(Direction) || FMath::IsNearlyZero(Direction)
		|| DashDuration <= 0.0f || DashSpeed <= 0.0f)
	{
		return false;
	}
	bAirDashUsed |= !IsMovingOnGround();
	DashDirection = Direction > 0.0f ? 1.0f : -1.0f;
	DashTimeRemaining = DashDuration;
	SetMovementMode(MOVE_Custom, DashMode);
	Velocity = FVector(DashDirection * DashSpeed, 0.0f, 0.0f);
	Character->HandleDashStarted();
	return true;
}

void UMVCharacterMovementComponent::FinishDash(float RemainingFrameTime)
{
	DashTimeRemaining = 0.0f;
	// World time is the end of the current frame. Preserve the true within-frame end.
	DashReadyAt = GetWorld()->GetTimeSeconds() - FMath::Max(0.0f, RemainingFrameTime) + FMath::Max(0.0f, DashCooldown);
	Velocity = FVector(FMath::Clamp(Velocity.X, -MaxWalkSpeed, MaxWalkSpeed), 0.0f, 0.0f);
	FFindFloorResult Floor;
	FindFloor(UpdatedComponent->GetComponentLocation(), Floor, false);
	if (Floor.IsWalkableFloor() && Floor.FloorDist <= MAX_FLOOR_DIST)
	{
		CurrentFloor = Floor;
		SetMovementMode(MOVE_Walking);
	}
	else
	{
		SetMovementMode(MOVE_Falling);
	}
}

void UMVCharacterMovementComponent::CancelDash()
{
	if (IsDashing())
	{
		FinishDash(0.0f);
	}
}

void UMVCharacterMovementComponent::ResetLabMovement()
{
	StopMovementImmediately();
	ClearAccumulatedForces();
	DashTimeRemaining = 0.0f;
	DashReadyAt = -1.0;
	bAirDashUsed = false;
	SetMovementMode(MOVE_Falling);
}

void UMVCharacterMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (!IsDashing())
	{
		Super::PhysCustom(DeltaTime, Iterations);
		return;
	}
	if (DashTimeRemaining <= MIN_TICK_TIME)
	{
		FinishDash(DeltaTime);
		StartNewPhysics(DeltaTime, Iterations);
		return;
	}
	float RemainingTime = DeltaTime;
	while (RemainingTime >= MIN_TICK_TIME && Iterations < MaxSimulationIterations && HasValidData())
	{
		++Iterations;
		const float TimeTick = FMath::Min(GetSimulationTimeStep(RemainingTime, Iterations), DashTimeRemaining);
		RemainingTime -= TimeTick;
		DashTimeRemaining -= TimeTick;
		Velocity = FVector(DashDirection * DashSpeed, 0.0f, 0.0f);
		const FVector Delta = Velocity * TimeTick;
		FHitResult Hit;
		SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);
		if (Hit.IsValidBlockingHit())
		{
			HandleImpact(Hit, TimeTick, Delta);
			if (HasValidData())
			{
				const float UnusedTime = RemainingTime + TimeTick * (1.0f - Hit.Time);
				FinishDash(UnusedTime);
				StartNewPhysics(UnusedTime, Iterations);
			}
			return;
		}
		if (DashTimeRemaining <= MIN_TICK_TIME)
		{
			FinishDash(RemainingTime);
			StartNewPhysics(RemainingTime, Iterations);
			return;
		}
	}
}

void UMVCharacterMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
	if (IsMovingOnGround())
	{
		bAirDashUsed = false;
	}
}

void UMVCharacterMovementComponent::OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity)
{
	Super::OnMovementUpdated(DeltaSeconds, OldLocation, OldVelocity);
	if (AMVCharacter* Character = Cast<AMVCharacter>(CharacterOwner))
	{
		Character->HandleMovementUpdated();
	}
}
