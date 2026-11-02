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

/** Procedural lab swordsman. Every pose, sound and impact is cosmetic. */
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

	UPROPERTY(EditAnywhere, Category = "Metroidvania|Visual", meta = (ClampMin = "1"))
	float AnimationFollowSpeed = 18.0f;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Visual", meta = (ClampMin = "0.1"))
	float StrideCyclesPerSecond = 2.2f;
	UPROPERTY(EditAnywhere, Category = "Metroidvania|Visual", meta = (ClampMin = "0.01"))
	float LandingResponseTime = 0.14f;

private:
	USceneComponent* MakeJoint(const TCHAR* Name, USceneComponent* Parent, const FVector& Location);
	UStaticMeshComponent* MakeMesh(const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Shape,
		const FVector& Location, const FVector& Scale, UMaterialInterface* Material);
	UMaterialInstanceDynamic* MakeMaterial(const FLinearColor& Tint, float Emissive = 0.0f);
	void PlaySound(USoundBase* Sound, const FVector& Location) const;
	void UpdateEffects(float DeltaTime, EMVMeleePhase Phase, float Progress);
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
	TObjectPtr<USceneComponent> Hips;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Torso;
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Head;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> UpperArms;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Forearms;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Thighs;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USceneComponent>> Shins;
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

	int32 WeaponHand = 0;
	int32 PreviousJumpCount = 0;
	bool bWasGrounded = false;
	float PreviousVerticalSpeed = 0.0f;
	float Stride = 0.0f;
	float PoseClock = 0.0f;
	float LandingRemaining = 0.0f;
	float PosePauseRemaining = 0.0f;
	float SparkRemaining = 0.0f;
	float CachedAttackProgress = 0.0f;
	EMVMeleePhase CachedAttackPhase = EMVMeleePhase::Idle;
	FVector ImpactLocation = FVector::ZeroVector;
};
