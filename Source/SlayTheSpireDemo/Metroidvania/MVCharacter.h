#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MVCharacter.generated.h"

class UMVCharacterMovementComponent;
class UMVCharacterVisualComponent;
class UMVMeleeComponent;
class UMVHealthComponent;

/** Single-player realtime movement. Lab abilities are not permanent world progress. */
UCLASS()
class SLAYTHESPIREDEMO_API AMVCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMVCharacter(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void CheckJumpInput(float DeltaTime) override;
	virtual bool CanJumpWhileFalling() const override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PrevCustomMode = 0) override;
	virtual void OnWalkingOffLedge_Implementation(const FVector& PreviousFloorImpactNormal,
		const FVector& PreviousFloorContactNormal, const FVector& PreviousLocation, float TimeDelta) override;

	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Movement")
	void MoveHorizontal(float Value);
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Movement")
	void PressJump();
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Movement")
	void ReleaseJump();
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Movement")
	bool RequestDash();
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Melee")
	bool RequestAttack();
	/** Character admission; components still validate their numeric and movement resources. */
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	bool CanRequestAttack() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Movement")
	bool CanRequestDash() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Jump")
	bool CanExecuteBufferedJump() const;
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Lab")
	void ResetToStart();
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Lab")
	void SetLabDashEnabled(bool bEnabled);
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Lab")
	void SetLabDoubleJumpEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Metroidvania|Lab")
	bool IsLabDashEnabled() const { return bLabDashEnabled; }
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Lab")
	bool IsLabDoubleJumpEnabled() const { return bLabDoubleJumpEnabled; }
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Movement")
	bool IsDashing() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Movement")
	float GetDashCooldownRemaining() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Movement")
	UMVCharacterMovementComponent* GetMVMovement() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	UMVMeleeComponent* GetMelee() const { return Melee; }
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Movement")
	float GetFacingSign() const { return FacingSign; }
	/** Accepted motion facts for animation replay; these counters never grant abilities. */
	int32 GetJumpAnimationSerial() const { return JumpAnimationSerial; }
	int32 GetDashAnimationSerial() const { return DashAnimationSerial; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Jump", meta = (ClampMin = "0"))
	float CoyoteTime = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Jump", meta = (ClampMin = "0"))
	float JumpBufferTime = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Jump", meta = (ClampMin = "0", ClampMax = "1"))
	float ReleasedJumpVelocityScale = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Lab")
	float RecoveryHeight = -600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "100"))
	float CameraDistance = 1600.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "1", ClampMax = "170"))
	float CameraFOV = 60.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "0"))
	float CameraHorizontalDeadZone = 80.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "0"))
	float CameraVerticalDeadZone = 90.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "0"))
	float CameraLookAhead = 120.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Camera", meta = (ClampMin = "0"))
	float CameraFollowSpeed = 7.0f;

private:
	friend class UMVCharacterMovementComponent;
	bool CanAcceptActionInput() const;
	void CancelActions();
	void HandleDashStarted();
	void HandleMovementUpdated();
	void ApplyReleasedJumpCut();
	UFUNCTION()
	void HandleMeleeHit(UMVHealthComponent* Target, FVector ImpactPoint);
	double MovementTime() const;

	UPROPERTY(VisibleAnywhere, Category = "Metroidvania|Visual")
	TObjectPtr<UMVCharacterVisualComponent> Visual;
	UPROPERTY(VisibleAnywhere, Category = "Metroidvania|Melee")
	TObjectPtr<UMVMeleeComponent> Melee;

	bool bLabDashEnabled = true;
	bool bLabDoubleJumpEnabled = true;
	bool bJumpInputHeld = false;
	bool bJumpRequestPending = false;
	bool bJumpCutAvailable = false;
	bool bCameraInitialized = false;
	bool bEndingPlay = false;
	bool bCancellingActions = false;
	int32 JumpAnimationSerial = 0;
	int32 DashAnimationSerial = 0;
	float FacingSign = 1.0f;
	double JumpBufferExpiresAt = -1.0;
	double CoyoteExpiresAt = -1.0;
	FVector StartLocation = FVector::ZeroVector;
	FVector CameraFocus = FVector::ZeroVector;
	double LastMeleeHitAt = -1.0;
};
