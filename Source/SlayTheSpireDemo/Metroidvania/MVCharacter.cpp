#include "MVCharacter.h"

#include "MVCharacterMovementComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AMVCharacter::AMVCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMVCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetMesh()->SetHiddenInGame(true);
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	JumpMaxCount = 2;
	JumpMaxHoldTime = 0.0f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LabBody"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetStaticMesh(Cube.Object);
	Body->SetRelativeScale3D(FVector(0.50f, 0.45f, 1.45f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FacingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FacingMarker"));
	FacingMarker->SetupAttachment(GetCapsuleComponent());
	FacingMarker->SetStaticMesh(Cube.Object);
	FacingMarker->SetRelativeLocation(FVector(34.0f, 0.0f, 25.0f));
	FacingMarker->SetRelativeScale3D(FVector(0.20f, 0.50f, 0.20f));
	FacingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMVCharacter::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	StartLocation.Y = 0.0f;
	JumpMaxCount = bLabDoubleJumpEnabled ? 2 : 1;
	Body->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.08f, 0.55f, 0.95f));
	FacingMarker->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(1.0f, 0.55f, 0.05f));
}

double AMVCharacter::MovementTime() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

UMVCharacterMovementComponent* AMVCharacter::GetMVMovement() const
{
	return Cast<UMVCharacterMovementComponent>(GetCharacterMovement());
}

void AMVCharacter::MoveHorizontal(float Value)
{
	if (!FMath::IsFinite(Value))
	{
		return;
	}
	Value = FMath::Clamp(Value, -1.0f, 1.0f);
	if (!FMath::IsNearlyZero(Value))
	{
		FacingSign = Value > 0.0f ? 1.0f : -1.0f;
		SetActorRotation(FRotator(0.0f, FacingSign > 0.0f ? 0.0f : 180.0f, 0.0f));
	}
	AddMovementInput(FVector::ForwardVector, Value);
}

void AMVCharacter::PressJump()
{
	// Repeated held input must not create another pending press.
	if (bJumpInputHeld)
	{
		return;
	}
	bJumpInputHeld = true;
	bJumpRequestPending = true;
	JumpBufferExpiresAt = MovementTime() + FMath::Max(0.0f, JumpBufferTime);
}

void AMVCharacter::ReleaseJump()
{
	bJumpInputHeld = false;
	Super::StopJumping();
	ApplyReleasedJumpCut();
	// A short press just before landing remains buffered, but produces a short jump.
}

void AMVCharacter::ApplyReleasedJumpCut()
{
	if (bJumpCutAvailable && !bJumpInputHeld)
	{
		if (GetCharacterMovement()->Velocity.Z > 0.0f)
		{
			GetCharacterMovement()->Velocity.Z *= FMath::Clamp(ReleasedJumpVelocityScale, 0.0f, 1.0f);
		}
		bJumpCutAvailable = false;
	}
}

void AMVCharacter::CheckJumpInput(float DeltaTime)
{
	if (!bJumpRequestPending)
	{
		return;
	}
	if (MovementTime() > JumpBufferExpiresAt)
	{
		bJumpRequestPending = false;
		return;
	}
	if (IsDashing() || !CanJump())
	{
		return;
	}

	bPressedJump = true;
	bWasJumping = false;
	Super::CheckJumpInput(DeltaTime);
	if (bWasJumping)
	{
		bJumpRequestPending = false;
		CoyoteExpiresAt = -1.0;
		bJumpCutAvailable = true;
		ApplyReleasedJumpCut();
	}
	// Variable height is a release cut, not a repeated engine jump force.
	bPressedJump = false;
	bWasJumping = false;
	JumpForceTimeRemaining = 0.0f;
	JumpKeyHoldTime = 0.0f;
}

bool AMVCharacter::CanJumpWhileFalling() const
{
	return JumpCurrentCount == 0 && CoyoteExpiresAt >= 0.0 && MovementTime() <= CoyoteExpiresAt;
}

void AMVCharacter::OnWalkingOffLedge_Implementation(const FVector& PreviousFloorImpactNormal,
	const FVector& PreviousFloorContactNormal, const FVector& PreviousLocation, float TimeDelta)
{
	Super::OnWalkingOffLedge_Implementation(PreviousFloorImpactNormal, PreviousFloorContactNormal, PreviousLocation, TimeDelta);
	CoyoteExpiresAt = JumpCurrentCount == 0 ? MovementTime() + FMath::Max(0.0f, CoyoteTime) : -1.0;
}

void AMVCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PrevCustomMode)
{
	const int32 PreviousJumpCount = JumpCurrentCount;
	const int32 PreviousPreJumpCount = JumpCurrentCountPreJump;
	const bool bPreserveBudget = (IsDashing() || PrevMovementMode == MOVE_Custom)
		&& !GetCharacterMovement()->IsMovingOnGround();
	Super::OnMovementModeChanged(PrevMovementMode, PrevCustomMode);
	if (bPreserveBudget)
	{
		// ACharacter resets counts on entering Custom. An air dash is not a landing.
		JumpCurrentCount = PreviousJumpCount;
		JumpCurrentCountPreJump = PreviousPreJumpCount;
	}
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		CoyoteExpiresAt = -1.0;
		bJumpCutAvailable = false;
	}
}

bool AMVCharacter::RequestDash()
{
	return bLabDashEnabled && GetMVMovement()->RequestDash(FacingSign);
}

bool AMVCharacter::IsDashing() const
{
	return GetMVMovement()->IsDashing();
}

float AMVCharacter::GetDashCooldownRemaining() const
{
	return GetMVMovement()->GetDashCooldownRemaining();
}

void AMVCharacter::SetLabDashEnabled(bool bEnabled)
{
	bLabDashEnabled = bEnabled;
	if (!bEnabled)
	{
		GetMVMovement()->CancelDash();
	}
}

void AMVCharacter::SetLabDoubleJumpEnabled(bool bEnabled)
{
	bLabDoubleJumpEnabled = bEnabled;
	JumpMaxCount = bEnabled ? 2 : 1;
}

void AMVCharacter::ResetToStart()
{
	bJumpRequestPending = false;
	bJumpInputHeld = false;
	bJumpCutAvailable = false;
	JumpBufferExpiresAt = -1.0;
	CoyoteExpiresAt = -1.0;
	ConsumeMovementInputVector();
	Super::StopJumping();
	GetMVMovement()->ResetLabMovement();
	JumpCurrentCount = 0;
	JumpCurrentCountPreJump = 0;
	SetActorLocation(StartLocation, false, nullptr, ETeleportType::TeleportPhysics);
	FacingSign = 1.0f;
	SetActorRotation(FRotator::ZeroRotator);
	bCameraInitialized = false;
}

void AMVCharacter::HandleMovementUpdated()
{
	if (GetActorLocation().Z < RecoveryHeight)
	{
		ResetToStart();
		return;
	}
	// Landing has now committed Walking and reset native jump counts.
	CheckJumpInput(0.0f);
}

void AMVCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	const FVector ActorLocation = GetActorLocation();
	const FVector DesiredFocus(ActorLocation.X + FacingSign * CameraLookAhead, 0.0f, ActorLocation.Z + 40.0f);
	if (!bCameraInitialized)
	{
		CameraFocus = DesiredFocus;
		bCameraInitialized = true;
	}
	const FVector Target(
		FMath::Clamp(CameraFocus.X, DesiredFocus.X - CameraHorizontalDeadZone, DesiredFocus.X + CameraHorizontalDeadZone),
		0.0f,
		FMath::Clamp(CameraFocus.Z, DesiredFocus.Z - CameraVerticalDeadZone, DesiredFocus.Z + CameraVerticalDeadZone));
	const float Alpha = 1.0f - FMath::Exp(-FMath::Max(0.0f, CameraFollowSpeed) * FMath::Max(0.0f, DeltaTime));
	CameraFocus = FMath::Lerp(CameraFocus, Target, Alpha);
	OutResult.Location = CameraFocus + FVector(0.0f, FMath::Max(100.0f, CameraDistance), 0.0f);
	OutResult.Rotation = FRotator(0.0f, -90.0f, 0.0f);
	OutResult.FOV = CameraFOV;
	OutResult.ProjectionMode = ECameraProjectionMode::Perspective;
	OutResult.bConstrainAspectRatio = false;
	// Keep the lab's world-space route labels readable while the camera follows.
	OutResult.PostProcessBlendWeight = 1.0f;
	OutResult.PostProcessSettings.bOverride_MotionBlurAmount = true;
	OutResult.PostProcessSettings.MotionBlurAmount = 0.0f;
}
