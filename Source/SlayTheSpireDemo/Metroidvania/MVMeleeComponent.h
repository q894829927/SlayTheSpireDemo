#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MVMeleeComponent.generated.h"

class UMVHealthComponent;
UENUM(BlueprintType)
enum class EMVMeleePhase : uint8 { Idle, Windup, Active, Recovery };
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMVMeleeStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMVMeleeHit, UMVHealthComponent*, Target, FVector, ImpactPoint);

/** Time-driven melee; cosmetics never own the hit window. */
UCLASS(ClassGroup = (Metroidvania), meta = (BlueprintSpawnableComponent))
class SLAYTHESPIREDEMO_API UMVMeleeComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UMVMeleeComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Melee")
	bool RequestAttack();
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Melee")
	void CancelAttack();
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	bool IsAttacking() const { return StartedAt >= 0.0; }
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	EMVMeleePhase GetPhase() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	float GetPhaseProgress() const;
	UFUNCTION(BlueprintPure, Category = "Metroidvania|Melee")
	float GetAttackFacing() const { return AttackFacing; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "0"))
	float WindupTime = 0.08f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "0.001"))
	float ActiveTime = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "0"))
	float RecoveryTime = 0.16f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "0"))
	float InputBufferTime = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "1"))
	int32 Damage = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee", meta = (ClampMin = "0"))
	float ForwardOffset = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metroidvania|Melee")
	FVector HitHalfExtent = FVector(75.0f, 65.0f, 65.0f);
	UPROPERTY(BlueprintAssignable, Category = "Metroidvania|Melee")
	FMVMeleeStarted OnAttackStarted;
	UPROPERTY(BlueprintAssignable, Category = "Metroidvania|Melee")
	FMVMeleeHit OnHit;
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Metroidvania|Melee")
	TArray<int32> LastHitSpawnIds;
private:
	void StartAttack();
	void ResolveHits(const FVector& From, const FVector& To);
	double Time() const;
	double StartedAt = -1.0;
	double BufferedUntil = -1.0;
	float PreviousElapsed = 0.0f;
	float CurrentWindup = 0.0f;
	float CurrentActive = 0.0f;
	float CurrentDuration = 0.0f;
	float AttackFacing = 1.0f;
	FVector PreviousLocation = FVector::ZeroVector;
	TSet<TWeakObjectPtr<UMVHealthComponent>> HitTargets;
};
