#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FPSPracticeTarget.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class SLAYTHESPIREDEMO_API AFPSPracticeTarget : public AActor
{
	GENERATED_BODY()
public:
	AFPSPracticeTarget();
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	UFUNCTION(BlueprintPure, Category="FPS") int32 GetHitCount() const { return HitCount; }
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Plate;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
private:
	int32 HitCount = 0;
};
