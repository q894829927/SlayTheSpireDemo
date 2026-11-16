#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NMCharacter.generated.h"

class UCameraComponent;
class UAnimInstance;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

UCLASS()
class SLAYTHESPIREDEMO_API ANMCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	ANMCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NetMovement") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NetMovement") TObjectPtr<UCameraComponent> Camera;
protected:
	virtual void PostInitializeComponents() override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void SprintPressed();
	void SprintReleased();
	void SlidePressed();
	void SlideReleased();
	UPROPERTY() TSoftClassPtr<UAnimInstance> MovementAnimClass;
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
};
