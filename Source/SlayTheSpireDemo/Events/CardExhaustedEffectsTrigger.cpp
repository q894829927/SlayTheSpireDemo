#include "CardExhaustedEffectsTrigger.h"

#include "BattleEvent.h"
#include "BattleEventDispatcher.h"
#include "../Actions/BattleActionQueue.h"
#include "../Actions/ExecuteStatusReactionAction.h"
#include "../Battle/BattleManager.h"
#include "../Cards/CardEffectReactionContext.h"
#include "../Cards/CardInstance.h"
#include "../Cards/Effects/CardEffect.h"
#include "../Combat/Combatant.h"
#include "../Deck/DeckRuntime.h"
#include "../Status/StatusContainer.h"
#include "../Status/StatusData.h"
#include "../Status/StatusInstance.h"
#include "UObject/StrongObjectPtr.h"

FText UCardExhaustedEffectsTrigger::GetStatusDescription(int32 StatusAmount) const
{
	TArray<FText> Clauses;
	for (const UCardEffect* Effect : Effects)
	{
		if (!IsValid(Effect)) return FText::GetEmpty();
		const FText Clause = Effect->GetReactionDescription(StatusAmount);
		if (Clause.IsEmpty()) return FText::GetEmpty();
		Clauses.Add(Clause);
	}
	if (Clauses.IsEmpty()) return FText::GetEmpty();
	return FText::FormatNamed(NSLOCTEXT("ExhaustReaction", "Description", "每消耗一张牌，{Effects}。"),
		TEXT("Effects"), FText::Join(NSLOCTEXT("ExhaustReaction", "EffectSeparator", "，"), Clauses));
}

bool UCardExhaustedEffectsTrigger::CanReact(const FBattleEvent& Event, const FTriggerContext& Context) const
{
	const FCardExhaustedEvent* Exhaust = Event.TryGet<FCardExhaustedEvent>();
	ABattleManager* Battle = Context.GetBattle();
	ACombatant* Owner = Context.GetOwner();
	UStatusInstance* Status = Context.GetRuntimeSource();
	UBattleActionQueue* Queue = Cast<UBattleActionQueue>(Context.GetActionOuter());
	if (!Exhaust || !IsValid(Exhaust->Deck) || !IsValid(Exhaust->Card)
		|| Exhaust->ToZone != ECardZone::ExhaustPile
		|| (Exhaust->FromZone != ECardZone::Hand && Exhaust->FromZone != ECardZone::PlayArea)
		|| Exhaust->CardRuntimeId == INDEX_NONE
		|| !IsValid(Battle) || !IsValid(Queue) || !Battle->IsAuthoritativeActionQueue(Queue)
		|| !Battle->IsAuthoritativeDeckRuntime(Exhaust->Deck)
		|| !IsValid(Owner) || Owner != Battle->Player.Get()
		|| !IsValid(Status) || Status->GetOwner() != Owner || Status->GetAmount() <= 0
		|| !IsValid(Status->GetDefinition()) || Status->GetStatusId() != Context.GetSourceId()
		|| Status->GetRuntimeSequence() != Context.GetRuntimeSequence()
		|| !IsValid(Owner->GetStatusContainer()) || !Owner->GetStatusContainer()->ContainsStatusInstance(Status))
	{
		return false;
	}

	UBattleEventDispatcher* Dispatcher = nullptr;
	TArray<ACombatant*> Combatants;
	if (!Battle->TryBuildEventDispatchContext(Dispatcher, Combatants)
		|| !IsValid(Dispatcher) || Dispatcher != Context.GetEventDispatcher()
		|| Dispatcher->GetBattleContext() != Battle || Combatants.Num() != Context.GetEventCombatants().Num())
	{
		return false;
	}
	for (ACombatant* Combatant : Combatants)
	{
		if (!IsValid(Combatant) || !Context.GetEventCombatants().Contains(Combatant)) return false;
	}
	return true;
}

void UCardExhaustedEffectsTrigger::BuildReactions(const FBattleEvent& Event, const FTriggerContext& Context,
	TArray<UBattleAction*>& OutActions) const
{
	if (!CanReact(Event, Context)) return;

	// Pin synchronous construction across virtual validation and Effect calls.
	TStrongObjectPtr<const UCardExhaustedEffectsTrigger> TriggerPin(this);
	TStrongObjectPtr<UStatusInstance> StatusPin(Context.GetRuntimeSource());
	TStrongObjectPtr<ABattleManager> BattlePin(Context.GetBattle());
	TStrongObjectPtr<UBattleActionQueue> QueuePin(CastChecked<UBattleActionQueue>(Context.GetActionOuter()));
	TStrongObjectPtr<UDeckRuntime> DeckPin(Event.TryGet<FCardExhaustedEvent>()->Deck);
	TArray<FText> Errors;
	ValidateConfiguration(Errors);
	if (!Errors.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[ExhaustReaction] Status=%s Trigger=%s: %s"),
			*Context.GetSourceId().ToString(), *GetPathName(), *Errors[0].ToString());
		return;
	}

	FCardEffectReactionContext Reaction;
	Reaction.ActionOuter = QueuePin.Get();
	Reaction.Source = Context.GetOwner();
	Reaction.Target = Context.GetOwner();
	Reaction.Deck = DeckPin.Get();
	Reaction.EventDispatcher = Context.GetEventDispatcher();
	Reaction.EventCombatants = Context.GetEventCombatants();
	Reaction.PresentationRecordWriter = Context.GetPresentationRecordWriter();
	Reaction.FrozenStatusAmount = StatusPin->GetAmount();
	BattlePin->TryResolveCombatantPresentationId(Reaction.Source, Reaction.SourcePresentationId);
	Reaction.TargetPresentationId = Reaction.SourcePresentationId;

	TArray<UBattleAction*> Batch;
	TArray<TStrongObjectPtr<UBattleAction>> ActionPins;
	TSet<UBattleAction*> Seen;
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		TArray<UBattleAction*> Local;
		if (!Effects[Index]->BuildReactionActions(Reaction, Local))
		{
			UE_LOG(LogTemp, Warning, TEXT("[ExhaustReaction] Status=%s Trigger=%s Effect[%d] failed; entire reaction discarded."),
				*Context.GetSourceId().ToString(), *GetPathName(), Index);
			return;
		}
		for (UBattleAction* Action : Local)
		{
			if (!IsValid(Action) || Action->IsFinished() || Action->GetOuter() != QueuePin.Get() || Seen.Contains(Action))
			{
				UE_LOG(LogTemp, Warning, TEXT("[ExhaustReaction] Status=%s Trigger=%s Effect[%d] built invalid Actions; entire reaction discarded."),
					*Context.GetSourceId().ToString(), *GetPathName(), Index);
				return;
			}
			Seen.Add(Action);
			ActionPins.Emplace(Action);
			Batch.Add(Action);
		}
	}
	if (Batch.IsEmpty()) return;

	UExecuteStatusReactionAction* Action = NewObject<UExecuteStatusReactionAction>(QueuePin.Get());
	Action->Initialize(BattlePin.Get(), Reaction.Source, StatusPin.Get(), DeckPin.Get(), QueuePin.Get(), Batch);
	Action->SetPresentationRecordWriter(Reaction.PresentationRecordWriter);
	OutActions.Add(Action);
}

void UCardExhaustedEffectsTrigger::ValidateConfiguration(TArray<FText>& OutErrors) const
{
	if (Effects.IsEmpty())
	{
		OutErrors.Add(NSLOCTEXT("ExhaustReaction", "EmptyEffects", "消耗后 Effects 列表至少需要一项。"));
	}
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		const UCardEffect* Effect = Effects[Index].Get();
		TArray<FText> Errors;
		if (!IsValid(Effect))
			Errors.Add(NSLOCTEXT("ExhaustReaction", "NullEffect", "Effect 不能为空。"));
		else if (!Effect->SupportsReaction())
			Errors.Add(NSLOCTEXT("ExhaustReaction", "UnsupportedEffect", "此 Effect 不支持反应调用。"));
		else
			Effect->ValidateReactionConfiguration(Errors);
		for (const FText& Error : Errors)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("ExhaustReaction", "EffectError", "Effects[{0}] ({1})：{2}"),
				FText::AsNumber(Index), FText::FromString(GetNameSafe(Effect)), Error));
		}
	}
}
