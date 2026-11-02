#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MVCharacterMovementComponent.generated.h"

/** A swept, time-bounded dash in the existing CharacterMovement simulation. */
UCLASS()
class SLAYTHESPIREDEMO_API UMVCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UMVCharacterMovementComponent();
	bool RequestDash(float Direction);
	void CancelDash();
	void ResetLabMovement();
	bool IsDashing() const;
	float GetDashCooldownRemaining() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Dash", meta = (ClampMin = "1"))
	float DashSpeed = 1400.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Dash", meta = (ClampMin = "0.001"))
	float DashDuration = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Dash", meta = (ClampMin = "0"))
	float DashCooldown = 0.5f;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity) override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

private:
	void FinishDash(float RemainingFrameTime);
	static constexpr uint8 DashMode = 1;
	float DashTimeRemaining = 0.0f;
	float DashDirection = 1.0f;
	double DashReadyAt = -1.0;
	bool bAirDashUsed = false;
};
