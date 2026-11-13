#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FPSCharacter.generated.h"

class UCameraComponent;
class UFPSRifleComponent;
class UInputMappingContext;
class UPointLightComponent;
struct FInputActionValue;

UCLASS()
class SLAYTHESPIREDEMO_API AFPSCharacter : public ACharacter
{
	GENERATED_BODY()
public:
	AFPSCharacter();
	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetPawnViewLocation() const override;
	virtual void GetActorEyesViewPoint(FVector& Location, FRotator& Rotation) const override;
	UFPSRifleComponent* GetRifle() const { return Rifle; }
	UFUNCTION(BlueprintPure, Category="FPS") bool IsAiming() const;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS") TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS") TObjectPtr<USkeletalMeshComponent> Arms;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS") TObjectPtr<USkeletalMeshComponent> WeaponMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS") TObjectPtr<UFPSRifleComponent> Rifle;
	UPROPERTY(EditDefaultsOnly, Category="FPS") FVector HipOffset = FVector(-6.2f, -37.5f, -144.8f);
	UPROPERTY(EditDefaultsOnly, Category="FPS") FVector AimOffset = FVector(-6.2f, -51.5f, -141.8f);
	UPROPERTY(EditDefaultsOnly, Category="FPS") FRotator ViewMeshRotation = FRotator(18.05f,-98.2f,9.47f);
	bool HasRecentTargetHit() const;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void FirePressed();
	void FireReleased();
	void AimPressed() { bAimHeld = true; }
	void AimReleased() { bAimHeld = false; }
	void Reload();
	void ShotFeedback(const FHitResult& Hit);
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleFlash;
	bool bAimHeld = false;
	float AimAlpha = 0;
	float RecoilOffset = 0;
	double LastTargetHit = -1000;
};
