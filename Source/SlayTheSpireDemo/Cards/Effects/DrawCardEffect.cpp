#include "DrawCardEffect.h"

#include "../CardInstance.h"
#include "../CardPlayContext.h"
#include "../CardEffectReactionContext.h"
#include "../../Actions/DrawCardsAction.h"
#include "../../Combat/Combatant.h"
#include "../../Deck/DeckRuntime.h"
#include "../../Events/BattleEventDispatcher.h"
#include "../../Battle/BattleTextTypes.h"

namespace
{
	bool BuildResolvedDrawActions(
		UObject* ActionOuter,
		UDeckRuntime* Deck,
		int32 Count,
		UBattleEventDispatcher* Dispatcher,
		const TArray<ACombatant*>& Combatants,
		ACombatant* Source,
		const FPresentationRecordWriter& Writer,
		TArray<UBattleAction*>& OutActions)
	{
		if (!IsValid(ActionOuter) || !IsValid(Deck) || Count < 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Draw build skipped: invalid ActionOuter, Deck or count."));
			return false;
		}
		if (Count == 0)
		{
			return true;
		}

		UDrawCardsAction* Action = NewObject<UDrawCardsAction>(ActionOuter);
		if (!IsValid(Action))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Draw build skipped: could not create Action."));
			return false;
		}
		if (IsValid(Dispatcher) && Combatants.Num() > 0)
		{
			Action->Initialize(Deck, Count, Dispatcher, Combatants, Source);
		}
		else
		{
			Action->Initialize(Deck, Count, Source);
		}
		Action->SetPresentationRecordWriter(Writer);
		OutActions.Add(Action);
		return true;
	}
}

int32 UDrawCardEffect::GetEffectiveDrawCount(bool bIsUpgraded) const
{
	return bIsUpgraded ? UpgradedDrawCount : DrawCount;
}

int32 UDrawCardEffect::GetReactionDrawCount(int32 StatusAmount) const
{
	return static_cast<int32>(FMath::Min<int64>(
		static_cast<int64>(ReactionDrawCountPerStack) * StatusAmount, MAX_int32));
}

FText UDrawCardEffect::GetReactionDescription(int32 StatusAmount) const
{
	return FText::FormatNamed(NSLOCTEXT("CardEffect", "ReactionDrawDescription", "抽 {Count} 张牌"),
		TEXT("Count"), FText::AsNumber(GetReactionDrawCount(StatusAmount)));
}

bool UDrawCardEffect::BuildActions(
	const FCardPlayContext& Context,
	TArray<UBattleAction*>& OutActions
) const
{
	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	return BuildResolvedDrawActions(
		Context.ActionOuter, Context.Deck, GetEffectiveDrawCount(bIsUpgraded),
		Context.EventDispatcher, Context.EventCombatants, Context.Source,
		Context.PresentationRecordWriter, OutActions);
}

bool UDrawCardEffect::BuildReactionActions(
	const FCardEffectReactionContext& Context,
	TArray<UBattleAction*>& OutActions
) const
{
	if (ReactionDrawCountPerStack < 0 || Context.FrozenStatusAmount <= 0
		|| !IsValid(Context.Source) || !IsValid(Context.EventDispatcher)
		|| Context.EventCombatants.IsEmpty()
		|| Context.EventCombatants.ContainsByPredicate([](const ACombatant* Combatant) { return !IsValid(Combatant); }))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Draw reaction build rejected invalid amount or event context."));
		return false;
	}

	return BuildResolvedDrawActions(
		Context.ActionOuter, Context.Deck, GetReactionDrawCount(Context.FrozenStatusAmount),
		Context.EventDispatcher, Context.EventCombatants, Context.Source,
		Context.PresentationRecordWriter, OutActions);
}

void UDrawCardEffect::ValidateReactionConfiguration(TArray<FText>& OutErrors) const
{
	if (ReactionDrawCountPerStack < 0)
	{
		OutErrors.Add(NSLOCTEXT("CardEffect", "NegativeReactionDrawCount", "反应的每层抽牌数量不能为负数。"));
	}
}

void UDrawCardEffect::GetPreviewArgumentNames(TArray<FName>& OutNames) const
{
	OutNames.Add(DescriptionArgumentName);
}

void UDrawCardEffect::BuildPreviewArguments(
	const FCardEffectPreviewContext& Context,
	FPreviewTextArgumentBuilder& OutArguments
) const
{
	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	OutArguments.AddInteger(DescriptionArgumentName, GetEffectiveDrawCount(bIsUpgraded));
}

FText UDrawCardEffect::GetAutoDescriptionFormat(const FCardEffectPreviewContext& Context) const
{
	if (DescriptionArgumentName.IsNone())
	{
		return FText::GetEmpty();
	}

	FFormatNamedArguments FormatArguments;
	FormatArguments.Add(
		TEXT("Value"),
		FFormatArgumentValue(FText::FromString(
			FString::Printf(TEXT("{%s}"), *DescriptionArgumentName.ToString()))));
	return FText::Format(
		NSLOCTEXT("CardEffect", "DrawDescriptionFormat", "抽 {Value} 张牌。"),
		FormatArguments);
}

void UDrawCardEffect::ValidatePreviewConfiguration(TArray<FText>& OutErrors) const
{
	if (DescriptionArgumentName.IsNone())
	{
		OutErrors.Add(FText::FromString(TEXT("DrawCardEffect requires a DescriptionArgumentName.")));
	}
	if (DrawCount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DrawCardEffect DrawCount cannot be negative.")));
	}
	if (UpgradedDrawCount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DrawCardEffect UpgradedDrawCount cannot be negative.")));
	}
}
