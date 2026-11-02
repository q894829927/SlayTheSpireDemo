#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MVTrainingTarget.generated.h"

class UBoxComponent;
class UMVHealthComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

/** Resetting practice dummy, not an exploration enemy or save point. */
UCLASS()
class SLAYTHESPIREDEMO_API AMVTrainingTarget : public AActor
{
	GENERATED_BODY()
public:
	AMVTrainingTarget();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Metroidvania")
	TObjectPtr<UMVHealthComponent> Health;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania", meta = (ClampMin = "0.1"))
	float ResetDelay = 1.2f;
private:
	UFUNCTION()
	void HandleDamaged(int32 RemainingHealth, FVector ImpactPoint);
	void RestoreTarget();
	void UpdateLabel();
	UPROPERTY()
	TObjectPtr<UBoxComponent> Collision;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Base;
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Surface;
	FTimerHandle ResetTimer;
	float Feedback = 0.0f;
	float RecoilSign = 1.0f;
};
