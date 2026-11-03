#include "MVCharacter.h"

#include "MVAnimInstance.h"
#include "MVCharacterMovementComponent.h"
#include "MVCharacterVisualComponent.h"
#include "MVMeleeComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

AMVCharacter::AMVCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMVCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	GetMesh()->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Meshes/SKM_Manny_Simple")));
	GetMesh()->SetHiddenInGame(false);
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetRelativeScale3D(FVector(0.95f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCanEverAffectNavigation(false);
	UClass* AnimationBlueprint = LoadClass<UMVAnimInstance>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter.ABP_MVCharacter_C"),
		nullptr, LOAD_NoWarn | LOAD_Quiet);
	GetMesh()->SetAnimInstanceClass(AnimationBlueprint ? AnimationBlueprint : UMVAnimInstance::StaticClass());
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->PrimaryComponentTick.TickGroup = TG_PostPhysics;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	JumpMaxCount = 2;
	JumpMaxHoldTime = 0.0f;

	Melee = CreateDefaultSubobject<UMVMeleeComponent>(TEXT("Melee"));
	Visual = CreateDefaultSubobject<UMVCharacterVisualComponent>(TEXT("Visual"));
}

void AMVCharacter::BeginPlay()
{
	bEndingPlay = false;
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	StartLocation.Y = 0.0f;
	JumpMaxCount = bLabDoubleJumpEnabled ? 2 : 1;
	Melee->OnHit.AddDynamic(this, &AMVCharacter::HandleMeleeHit);
}

void AMVCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bEndingPlay = true;
	CancelActions();
	if (IsValid(Melee)) { Melee->OnHit.RemoveDynamic(this, &AMVCharacter::HandleMeleeHit); }
	Super::EndPlay(EndPlayReason);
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
	if (!CanAcceptActionInput() || !FMath::IsFinite(Value))
	{
		return;
	}
	Value = FMath::Clamp(Value, -1.0f, 1.0f);
	if (!FMath::IsNearlyZero(Value) && !Melee->IsAttacking())
	{
		FacingSign = Value > 0.0f ? 1.0f : -1.0f;
		SetActorRotation(FRotator(0.0f, FacingSign > 0.0f ? 0.0f : 180.0f, 0.0f));
	}
	AddMovementInput(FVector::ForwardVector, Value);
}

void AMVCharacter::PressJump()
{
	// Repeated held input must not create another pending press.
	if (!CanAcceptActionInput() || bJumpInputHeld)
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
	if (!CanExecuteBufferedJump())
	{
		return;
	}

	bPressedJump = true;
	bWasJumping = false;
	Super::CheckJumpInput(DeltaTime);
	if (bWasJumping)
	{
		JumpAnimationSerial = JumpAnimationSerial == MAX_int32 ? 1 : JumpAnimationSerial + 1;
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
	return CanRequestDash() && GetMVMovement()->RequestDash(FacingSign);
}

bool AMVCharacter::RequestAttack()
{
	return CanRequestAttack() && Melee->RequestAttack();
}

void AMVCharacter::HandleDashStarted()
{
	DashAnimationSerial = DashAnimationSerial == MAX_int32 ? 1 : DashAnimationSerial + 1;
}

bool AMVCharacter::CanAcceptActionInput() const
{
	return !bEndingPlay && !bCancellingActions && !IsActorBeingDestroyed();
}

bool AMVCharacter::CanRequestAttack() const
{
	// An in-flight attack may accept one buffered intent; it does not block this request gate.
	return CanAcceptActionInput() && IsValid(Melee) && IsValid(GetMVMovement()) && !IsDashing();
}

bool AMVCharacter::CanRequestDash() const
{
	return CanAcceptActionInput() && bLabDashEnabled && IsValid(Melee) && !Melee->IsAttacking()
		&& IsValid(GetMVMovement()) && !IsDashing();
}

bool AMVCharacter::CanExecuteBufferedJump() const
{
	return CanAcceptActionInput() && bJumpRequestPending && MovementTime() <= JumpBufferExpiresAt
		&& !IsDashing() && CanJump();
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

void AMVCharacter::CancelActions()
{
	TGuardValue<bool> CancelGuard(bCancellingActions, true);
	if (IsValid(Melee)) { Melee->CancelAttack(); }
	LastMeleeHitAt = -1.0;
	bJumpRequestPending = false;
	bJumpInputHeld = false;
	bJumpCutAvailable = false;
	JumpBufferExpiresAt = -1.0;
	CoyoteExpiresAt = -1.0;
	ConsumeMovementInputVector();
	Super::StopJumping();
	if (UMVCharacterMovementComponent* Movement = GetMVMovement())
	{
		Movement->CancelDash();
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
	}
	if (IsValid(Visual)) { Visual->ResetVisuals(); }
}

void AMVCharacter::ResetToStart()
{
	if (!CanAcceptActionInput()) { return; }
	CancelActions();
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
	if (!CanAcceptActionInput()) { return; }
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
	const double HitAge = MovementTime() - LastMeleeHitAt;
	if (LastMeleeHitAt >= 0.0 && HitAge < 0.08)
	{
		// A small, cosmetic impulse. The focus and movement state remain untouched.
		OutResult.Location.X += FacingSign * 3.0f * FMath::Sin(HitAge / 0.08 * PI) * FMath::Exp(-HitAge * 22.0);
	}
	// Keep the lab's world-space route labels readable while the camera follows.
	OutResult.PostProcessBlendWeight = 1.0f;
	OutResult.PostProcessSettings.bOverride_MotionBlurAmount = true;
	OutResult.PostProcessSettings.MotionBlurAmount = 0.0f;
}

void AMVCharacter::HandleMeleeHit(UMVHealthComponent* Target, FVector ImpactPoint)
{
	LastMeleeHitAt = MovementTime();
}
