#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MVPlayerController.generated.h"

class AMVCharacter;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class SLAYTHESPIREDEMO_API AMVPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Move(const FInputActionValue& Value);
	void JumpPressed();
	void JumpReleased();
	void DashPressed();
	void ResetPressed();
	void ToggleDash();
	void ToggleDoubleJump();
	void AttackReserved();
	AMVCharacter* GetMVCharacter() const;
	void RemoveMappingContext();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DashAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ResetAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleDashAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleDoubleJumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AttackAction;
};
