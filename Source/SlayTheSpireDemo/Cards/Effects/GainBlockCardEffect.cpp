#include "GainBlockCardEffect.h"

#include "../CardInstance.h"
#include "../CardPlayContext.h"
#include "../CardEffectReactionContext.h"
#include "../../Actions/GainBlockAction.h"
#include "../../Combat/Combatant.h"
#include "../../Modifiers/Block/BlockModifierPipeline.h"
#include "../../Modifiers/Block/BlockSpec.h"
#include "../../Battle/BattleTextTypes.h"

namespace
{
	bool BuildResolvedBlockActions(
		UObject* ActionOuter,
		ACombatant* Source,
		ACombatant* Target,
		int32 Amount,
		bool bAffectedByModifiers,
		FName SourcePresentationId,
		FName TargetPresentationId,
		const FPresentationRecordWriter& Writer,
		TArray<UBattleAction*>& OutActions)
	{
		if (!IsValid(ActionOuter) || Amount < 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Block build skipped: invalid ActionOuter or Amount=%d."), Amount);
			return false;
		}

		UGainBlockAction* Action = NewObject<UGainBlockAction>(ActionOuter);
		if (!IsValid(Action))
		{
			UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Block build skipped: could not create Action."));
			return false;
		}
		// Zero base still enters the existing Execute-time modifier pipeline.
		Action->Initialize(Source, Target, Amount, bAffectedByModifiers);
		Action->SetPresentationParticipantIds(SourcePresentationId, TargetPresentationId);
		Action->SetPresentationRecordWriter(Writer);
		OutActions.Add(Action);
		return true;
	}
}

int32 UGainBlockCardEffect::GetEffectiveAmount(bool bIsUpgraded) const
{
	return bIsUpgraded ? UpgradedAmount : BaseAmount;
}

int32 UGainBlockCardEffect::GetReactionBlockAmount(int32 StatusAmount) const
{
	return static_cast<int32>(FMath::Min<int64>(
		static_cast<int64>(ReactionBlockPerStack) * StatusAmount, MAX_int32));
}

FText UGainBlockCardEffect::GetReactionDescription(int32 StatusAmount) const
{
	return FText::FormatNamed(NSLOCTEXT("CardEffect", "ReactionBlockDescription", "获得 {Block} 格挡"),
		TEXT("Block"), FText::AsNumber(GetReactionBlockAmount(StatusAmount)));
}

bool UGainBlockCardEffect::BuildActions(
	const FCardPlayContext& Context,
	TArray<UBattleAction*>& OutActions
) const
{
	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	return BuildResolvedBlockActions(
		Context.ActionOuter, Context.Source, Context.Target, GetEffectiveAmount(bIsUpgraded), true,
		Context.SourcePresentationId, Context.TargetPresentationId,
		Context.PresentationRecordWriter, OutActions);
}

bool UGainBlockCardEffect::BuildReactionActions(
	const FCardEffectReactionContext& Context,
	TArray<UBattleAction*>& OutActions
) const
{
	if (ReactionBlockPerStack < 0 || Context.FrozenStatusAmount <= 0
		|| !IsValid(Context.Source) || !IsValid(Context.Target))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Block reaction build rejected invalid amount or participants."));
		return false;
	}

	return BuildResolvedBlockActions(
		Context.ActionOuter, Context.Source, Context.Target, GetReactionBlockAmount(Context.FrozenStatusAmount), bReactionAffectedByModifiers,
		Context.SourcePresentationId, Context.TargetPresentationId,
		Context.PresentationRecordWriter, OutActions);
}

void UGainBlockCardEffect::ValidateReactionConfiguration(TArray<FText>& OutErrors) const
{
	if (ReactionBlockPerStack < 0)
	{
		OutErrors.Add(NSLOCTEXT("CardEffect", "NegativeReactionBlock", "反应的每层基础格挡不能为负数。"));
	}
}

void UGainBlockCardEffect::GetPreviewArgumentNames(TArray<FName>& OutNames) const
{
	OutNames.Add(DescriptionArgumentName);
}

void UGainBlockCardEffect::BuildPreviewArguments(
	const FCardEffectPreviewContext& Context,
	FPreviewTextArgumentBuilder& OutArguments
) const
{
	if (!IsValid(Context.Source) || !IsValid(Context.Target))
	{
		OutArguments.AddUnknown(DescriptionArgumentName, TEXT("Block preview requires a valid self target."));
		return;
	}

	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveAmount = GetEffectiveAmount(bIsUpgraded);

	FBlockSpec Spec;
	Spec.Source = Context.Source;
	Spec.Target = Context.Target;
	Spec.BaseAmount = EffectiveAmount;
	FBlockModifierPipeline::Resolve(Spec);
	OutArguments.AddIntegerWithAuthoredBase(
		DescriptionArgumentName,
		Spec.ResolvedAmount,
		EffectiveAmount);
}

FText UGainBlockCardEffect::GetAutoDescriptionFormat(const FCardEffectPreviewContext& Context) const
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
		NSLOCTEXT("CardEffect", "BlockDescriptionFormat", "获得 {Value} 点格挡。"),
		FormatArguments);
}

void UGainBlockCardEffect::ValidatePreviewConfiguration(TArray<FText>& OutErrors) const
{
	if (DescriptionArgumentName.IsNone())
	{
		OutErrors.Add(FText::FromString(TEXT("GainBlockCardEffect requires a DescriptionArgumentName.")));
	}
	if (BaseAmount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("GainBlockCardEffect BaseAmount cannot be negative.")));
	}
	if (UpgradedAmount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("GainBlockCardEffect UpgradedAmount cannot be negative.")));
	}
}

void UGainBlockCardEffect::BuildImmediatePreviewOperations(
	const FCardEffectPreviewContext& Context,
	int32 EffectIndex,
	TArray<FImmediatePreviewOperation>& OutOperations
) const
{
	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveAmount = GetEffectiveAmount(bIsUpgraded);
	if (!IsValid(Context.Source)
		|| DescriptionArgumentName.IsNone()
		|| EffectiveAmount < 0)
	{
		return;
	}

	FBlockSpec Spec;
	Spec.Source = Context.Source;
	Spec.Target = Context.Source;
	Spec.BaseAmount = EffectiveAmount;
	FBlockModifierPipeline::Resolve(Spec);

	FImmediatePreviewOperation Operation;
	Operation.EffectIndex = EffectIndex;
	Operation.SemanticArgumentName = DescriptionArgumentName;
	Operation.Type = EImmediatePreviewOperationType::Block;
	Operation.BaseAmount = EffectiveAmount;
	Operation.ResolvedAmount = Spec.ResolvedAmount;
	Operation.HitCount = 1;
	OutOperations.Add(Operation);
}
