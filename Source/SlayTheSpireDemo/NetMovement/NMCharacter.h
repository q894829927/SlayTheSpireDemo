#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NMCharacter.generated.h"

class UCameraComponent;
class UInputMappingContext;
class USpringArmComponent;
class UNMCombatComponent;
struct FInputActionValue;

UCLASS()
class SLAYTHESPIREDEMO_API ANMCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	ANMCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NetMovement") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NetMovement") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NetMovement") TObjectPtr<UNMCombatComponent> Combat;
protected:
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void SprintPressed();
	void SprintReleased();
	void SlidePressed();
	void SlideReleased();
	void AttackPressed();
	void CancelPressed();
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
};
