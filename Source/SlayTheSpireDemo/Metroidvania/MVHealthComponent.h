#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MVHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMVHealthDamaged, int32, RemainingHealth, FVector, ImpactPoint);

/** Authoritative health for the realtime platform domain. */
UCLASS(ClassGroup = (Metroidvania), meta = (BlueprintSpawnableComponent))
class SLAYTHESPIREDEMO_API UMVHealthComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UMVHealthComponent();
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania", meta = (ClampMin = "1"))
	int32 SpawnId = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania", meta = (ClampMin = "1"))
	int32 MaxHealth = 3;
	UFUNCTION(BlueprintPure, Category = "Metroidvania")
	int32 GetHealth() const { return CurrentHealth; }
	UFUNCTION(BlueprintPure, Category = "Metroidvania")
	bool IsAlive() const { return CurrentHealth > 0; }
	bool ReceiveHit(int32 Damage, const FVector& ImpactPoint);
	UFUNCTION(BlueprintCallable, Category = "Metroidvania")
	void ResetHealth();
	UPROPERTY(BlueprintAssignable, Category = "Metroidvania")
	FMVHealthDamaged OnDamaged;
private:
	UPROPERTY(Transient)
	int32 CurrentHealth = 3;
};
