#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSRifleComponent.generated.h"

class USkeletalMeshComponent;
DECLARE_MULTICAST_DELEGATE_OneParam(FFPSShot, const FHitResult&);

/** Single-player rifle authority. Timers use world simulation time, never animation callbacks. */
UCLASS(ClassGroup=(FPS), meta=(BlueprintSpawnableComponent))
class SLAYTHESPIREDEMO_API UFPSRifleComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UFPSRifleComponent();
	void SetMuzzleMesh(USkeletalMeshComponent* Mesh) { MuzzleMesh = Mesh; }
	UFUNCTION(BlueprintCallable, Category="FPS") void StartFire();
	UFUNCTION(BlueprintCallable, Category="FPS") void StopFire();
	UFUNCTION(BlueprintCallable, Category="FPS") bool RequestReload();
	UFUNCTION(BlueprintPure, Category="FPS") int32 GetAmmo() const { return Ammo; }
	UFUNCTION(BlueprintPure, Category="FPS") int32 GetReserveAmmo() const { return ReserveAmmo; }
	UFUNCTION(BlueprintPure, Category="FPS") bool IsReloading() const { return bReloading; }
	UFUNCTION(BlueprintPure, Category="FPS") float GetReloadProgress() const;
	UFUNCTION(BlueprintPure, Category="FPS") float GetTimeSinceShot() const;
	FFPSShot OnShot;

	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="1")) int32 MagazineSize = 30;
	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="0")) int32 StartingReserve = 120;
	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="0.02")) float FireInterval = 0.12f;
	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="0.1")) float ReloadDuration = 2.2f;
	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="0")) float Damage = 25.0f;
	UPROPERTY(EditDefaultsOnly, Category="FPS", meta=(ClampMin="1")) float Range = 15000.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
	void Fire();
	void FinishReload();
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> MuzzleMesh;
	int32 Ammo = 0;
	int32 ReserveAmmo = 0;
	bool bTriggerHeld = false;
	bool bReloading = false;
	double NextShotAt = 0;
	double LastShotAt = -1000;
	double ReloadStartedAt = 0;
	FTimerHandle FireTimer;
	FTimerHandle ReloadTimer;
};
