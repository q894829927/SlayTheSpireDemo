#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "FPSAnimInstance.generated.h"

class UAnimSequence;

/** Evaluates the copied Epic clips. No notify or animation completion owns Gameplay. */
UCLASS(Transient)
class SLAYTHESPIREDEMO_API UFPSAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
public:
	UFPSAnimInstance();
	UPROPERTY(EditDefaultsOnly, Category="FPS") TObjectPtr<UAnimSequence> HoldAnimation;
	UPROPERTY(EditDefaultsOnly, Category="FPS") TObjectPtr<UAnimSequence> FireAnimation;
	UPROPERTY(EditDefaultsOnly, Category="FPS") TObjectPtr<UAnimSequence> ReloadAnimation;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};
