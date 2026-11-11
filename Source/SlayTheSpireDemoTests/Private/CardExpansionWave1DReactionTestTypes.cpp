#include "CardExpansionWave1DReactionTestTypes.h"

#include "Actions/BattleActionQueue.h"
#include "Actions/GainBlockAction.h"
#include "Cards/CardEffectReactionContext.h"
#include "UObject/GarbageCollection.h"

bool UWave1DReactionProbeEffect::BuildReactionActions(const FCardEffectReactionContext& Context,
	TArray<UBattleAction*>& OutActions) const
{
	if (Mode == EWave1DProbeMode::CollectGC)
	{
		CollectGarbage(RF_NoFlags);
		return true;
	}
	if (Mode == EWave1DProbeMode::NullAction)
	{
		OutActions.Add(nullptr);
		return true;
	}
	if (Mode == EWave1DProbeMode::Finished)
	{
		UWave1DRebindWriterAction* Action = NewObject<UWave1DRebindWriterAction>(Context.ActionOuter);
		Action->FinishForTest();
		OutActions.Add(Action);
		return true;
	}
	UGainBlockAction* Action = NewObject<UGainBlockAction>(
		Mode == EWave1DProbeMode::WrongOuter ? GetTransientPackage() : Context.ActionOuter);
	Action->Initialize(Context.Source, Context.Target, 30);
	LastBuiltAction = Action;
	OutActions.Add(Action);
	if (Mode == EWave1DProbeMode::Duplicate) OutActions.Add(Action);
	return Mode != EWave1DProbeMode::FailAfterAppend;
}

void UWave1DRebindWriterAction::Execute(UBattleActionQueue* Queue)
{
	bRebound = Queue->RebindPendingPresentationRecordWriter(this, GetPresentationRecordWriter());
	Finish();
}
