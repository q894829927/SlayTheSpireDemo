#include "ExecuteStatusReactionAction.h"

#include "BattleActionQueue.h"
#include "../Battle/BattleManager.h"
#include "../Combat/Combatant.h"
#include "../Deck/DeckRuntime.h"
#include "../Status/StatusContainer.h"
#include "../Status/StatusData.h"
#include "../Status/StatusInstance.h"

void UExecuteStatusReactionAction::Initialize(ABattleManager* InBattle, ACombatant* InOwner,
	UStatusInstance* InStatus, UDeckRuntime* InDeck, UBattleActionQueue* InQueue,
	const TArray<UBattleAction*>& InActions)
{
	Battle = InBattle;
	Owner = InOwner;
	Status = InStatus;
	Definition = IsValid(InStatus) ? InStatus->GetDefinition() : nullptr;
	RuntimeSequence = IsValid(InStatus) ? InStatus->GetRuntimeSequence() : 0;
	Deck = InDeck;
	ExpectedQueue = InQueue;
	Actions.Reset(InActions.Num());
	for (UBattleAction* Action : InActions) Actions.Add(Action);
}

void UExecuteStatusReactionAction::Execute(UBattleActionQueue* Queue)
{
	ABattleManager* CurrentBattle = Battle.Get();
	ACombatant* CurrentOwner = Owner.Get();
	UStatusInstance* CurrentStatus = Status.Get();
	if (!IsValid(Queue) || Queue != ExpectedQueue.Get()
		|| !IsValid(CurrentBattle) || !CurrentBattle->IsAuthoritativeActionQueue(Queue)
		|| !Deck.IsValid() || !CurrentBattle->IsAuthoritativeDeckRuntime(Deck.Get())
		|| !IsValid(CurrentOwner) || CurrentOwner != CurrentBattle->Player.Get() || CurrentOwner->IsDead()
		|| !IsValid(CurrentStatus) || CurrentStatus->GetOwner() != CurrentOwner
		|| !Definition.IsValid() || CurrentStatus->GetDefinition() != Definition.Get()
		|| CurrentStatus->GetRuntimeSequence() != RuntimeSequence || CurrentStatus->GetAmount() <= 0
		|| !IsValid(CurrentOwner->GetStatusContainer())
		|| !CurrentOwner->GetStatusContainer()->ContainsStatusInstance(CurrentStatus))
	{
		Actions.Reset();
		Finish();
		return;
	}

	TArray<UBattleAction*> Batch;
	for (UBattleAction* Action : Actions)
	{
		if (IsValid(Action))
		{
			// The pending wrapper may have crossed an interactive segment boundary.
			Action->SetPresentationRecordWriter(GetPresentationRecordWriter());
			Action->ClearSelectionPresentationActionContext();
		}
		Batch.Add(Action);
	}
	if (!Queue->AddBatchToFrontPreserveOrder(Batch))
	{
		Queue->RequestResolutionFault(TEXT("Status reaction failed to insert its complete dependent batch."));
	}
	Actions.Reset();
	Finish();
}
