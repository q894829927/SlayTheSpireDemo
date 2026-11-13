#include "FPSRifleComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UFPSRifleComponent::UFPSRifleComponent() { PrimaryComponentTick.bCanEverTick = false; }

void UFPSRifleComponent::BeginPlay()
{
	Super::BeginPlay();
	Ammo = MagazineSize;
	ReserveAmmo = StartingReserve;
}

void UFPSRifleComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(Reason);
}

void UFPSRifleComponent::StartFire()
{
	if (bReloading || bTriggerHeld || Ammo <= 0) { return; }
	bTriggerHeld = true;
	NextShotAt = FMath::Max(NextShotAt, static_cast<double>(GetWorld()->GetTimeSeconds()));
	Fire();
}

void UFPSRifleComponent::StopFire()
{
	bTriggerHeld = false;
	GetWorld()->GetTimerManager().ClearTimer(FireTimer);
}

void UFPSRifleComponent::Fire()
{
	if (!bTriggerHeld || bReloading || Ammo <= 0) { return; }
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now + UE_KINDA_SMALL_NUMBER < NextShotAt)
	{
		GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &ThisClass::Fire, NextShotAt - Now);
		return;
	}
	--Ammo;
	LastShotAt = Now;
	NextShotAt = FMath::Max(NextShotAt + FireInterval, Now + 0.001);
	FVector Eye;
	FRotator Aim;
	GetOwner()->GetActorEyesViewPoint(Eye, Aim);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(FPSRifle), true, GetOwner());
	FHitResult ViewHit;
	const FVector End = Eye + Aim.Vector() * Range;
	GetWorld()->LineTraceSingleByChannel(ViewHit, Eye, End, ECC_Visibility, Query);
	const FVector AimPoint = ViewHit.bBlockingHit ? ViewHit.ImpactPoint : End;
	const FVector Muzzle = MuzzleMesh ? MuzzleMesh->GetSocketLocation(TEXT("Muzzle")) : Eye;
	FHitResult Hit;
	// Check the eye-to-muzzle segment as well: the visible gun can protrude through cover.
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Muzzle, ECC_Visibility, Query))
	{
		GetWorld()->LineTraceSingleByChannel(Hit, Muzzle, AimPoint + Aim.Vector() * 2, ECC_Visibility, Query);
	}
	if (AActor* Target = Hit.GetActor())
	{
		const APawn* Pawn = Cast<APawn>(GetOwner());
		UGameplayStatics::ApplyPointDamage(Target, Damage, Aim.Vector(), Hit,
			Pawn ? Pawn->GetController() : nullptr, GetOwner(), nullptr);
	}
	OnShot.Broadcast(Hit);
	if (Ammo > 0 && bTriggerHeld)
	{
		GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &ThisClass::Fire, NextShotAt - Now);
	}
}

bool UFPSRifleComponent::RequestReload()
{
	if (bReloading || Ammo == MagazineSize || ReserveAmmo <= 0) { return false; }
	StopFire();
	bReloading = true;
	ReloadStartedAt = GetWorld()->GetTimeSeconds();
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &ThisClass::FinishReload, ReloadDuration);
	return true;
}

void UFPSRifleComponent::FinishReload()
{
	const int32 Transfer = FMath::Min(MagazineSize - Ammo, ReserveAmmo);
	Ammo += Transfer;
	ReserveAmmo -= Transfer;
	bReloading = false;
}

float UFPSRifleComponent::GetReloadProgress() const
{
	return bReloading ? FMath::Clamp((GetWorld()->GetTimeSeconds() - ReloadStartedAt) / ReloadDuration, 0.0, 1.0) : 0.0f;
}

float UFPSRifleComponent::GetTimeSinceShot() const { return GetWorld()->GetTimeSeconds() - LastShotAt; }
