#pragma once

#include "Actions/BattleAction.h"
#include "Cards/Effects/CardEffect.h"
#include "CardExpansionWave1DReactionTestTypes.generated.h"

enum class EWave1DProbeMode : uint8
{
	Build, FailAfterAppend, NullAction, Duplicate, WrongOuter, Finished, CollectGC
};

UCLASS()
class UWave1DReactionProbeEffect : public UCardEffect
{
	GENERATED_BODY()
public:
	EWave1DProbeMode Mode = EWave1DProbeMode::Build;
	mutable TWeakObjectPtr<UBattleAction> LastBuiltAction;
	virtual bool BuildActions(const FCardPlayContext&, TArray<UBattleAction*>&) const override { return true; }
	virtual bool SupportsReaction() const override { return true; }
	virtual void ValidateReactionConfiguration(TArray<FText>&) const override {}
	virtual bool BuildReactionActions(const FCardEffectReactionContext& Context, TArray<UBattleAction*>& OutActions) const override;
};

UCLASS()
class UWave1DRebindWriterAction : public UBattleAction
{
	GENERATED_BODY()
public:
	bool bRebound = false;
	void FinishForTest() { Finish(); }
	virtual void Execute(UBattleActionQueue* Queue) override;
};
