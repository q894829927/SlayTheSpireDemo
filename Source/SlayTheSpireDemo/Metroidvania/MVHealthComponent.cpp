#include "MVHealthComponent.h"

UMVHealthComponent::UMVHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMVHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	ResetHealth();
}

void UMVHealthComponent::ResetHealth()
{
	CurrentHealth = FMath::Max(1, MaxHealth);
}

bool UMVHealthComponent::ReceiveHit(int32 Damage, const FVector& ImpactPoint)
{
	if (Damage <= 0 || !IsAlive() || ImpactPoint.ContainsNaN())
	{
		return false;
	}
	CurrentHealth -= FMath::Min(Damage, CurrentHealth);
	OnDamaged.Broadcast(CurrentHealth, ImpactPoint);
	return true;
}
