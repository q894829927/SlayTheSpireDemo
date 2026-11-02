#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MVMeleeComponent.h"
#include "MVCharacterVisualComponent.generated.h"

class AMVCharacter;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USceneComponent;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;
class UMVHealthComponent;

/** Manny's weapon, audio and impact feedback. Never owns movement or damage. */
UCLASS(ClassGroup = (Metroidvania), meta = (BlueprintSpawnableComponent))
class SLAYTHESPIREDEMO_API UMVCharacterVisualComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UMVCharacterVisualComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void ResetVisuals();
	void GetAttackPose(EMVMeleePhase& OutPhase, float& OutProgress) const;

	/** Offset from the middle of the palm; the weapon remains on hand_r in both directions. */
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FVector SwordGripOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Sword")
	FRotator SwordGripRotation = FRotator::ZeroRotator;

private:
	USceneComponent* MakeJoint(const TCHAR* Name, USceneComponent* Parent);
	UStaticMeshComponent* MakeMesh(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Shape,
		const FVector& Location, const FVector& Scale, UMaterialInterface* Material);
	UMaterialInstanceDynamic* MakeMaterial(const FLinearColor& Tint, float Emissive = 0.0f);
	void PlaySound(USoundBase* Sound, const FVector& Location) const;
	void UpdateEffects(float DeltaTime, EMVMeleePhase Phase);
	UFUNCTION()
	void HandleAttackStarted();
	UFUNCTION()
	void HandleHit(UMVHealthComponent* Target, FVector ImpactPoint);

	UPROPERTY(Transient)
	TObjectPtr<AMVCharacter> Character;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Surface;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> VisualRoot;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Sword;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ArcRoot;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ArcSegments;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Sparks;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ArcMaterial;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SparkMaterial;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SwingSound;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> HitSound;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> JumpSound;
	UPROPERTY(Transient)
	TObjectPtr<USoundBase> LandSound;

	int32 PreviousJumpCount = 0;
	bool bWasGrounded = false;
	float PreviousVerticalSpeed = 0.0f;
	float SparkRemaining = 0.0f;
	double PosePauseUntil = -1.0;
	float FrozenAttackProgress = 0.0f;
	EMVMeleePhase FrozenAttackPhase = EMVMeleePhase::Idle;
	FVector PalmLocation = FVector::ZeroVector;
	FVector ImpactLocation = FVector::ZeroVector;
	TArray<FVector> SwordTipTrail;
};
