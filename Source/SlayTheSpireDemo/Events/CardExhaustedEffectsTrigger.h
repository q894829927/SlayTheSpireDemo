#pragma once

#include "CoreMinimal.h"
#include "BattleTrigger.h"
#include "CardExhaustedEffectsTrigger.generated.h"

class UCardEffect;

UCLASS(EditInlineNew, DefaultToInstanced, meta = (DisplayName = "消耗后"))
class SLAYTHESPIREDEMO_API UCardExhaustedEffectsTrigger : public UBattleTrigger
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Trigger|Effects")
	TArray<TObjectPtr<UCardEffect>> Effects;

	virtual bool CanReact(const FBattleEvent& Event, const FTriggerContext& Context) const override;
	virtual FText GetStatusDescription(int32 StatusAmount) const override;
	virtual void BuildReactions(const FBattleEvent& Event, const FTriggerContext& Context,
		TArray<UBattleAction*>& OutActions) const override;
	virtual void ValidateConfiguration(TArray<FText>& OutErrors) const override;
};
