#include "DamageCardEffect.h"

#include "../CardInstance.h"
#include "../CardPlayContext.h"
#include "../../Actions/DamageAction.h"
#include "../../Combat/Combatant.h"
#include "../../Modifiers/Damage/DamageModifierPipeline.h"
#include "../../Modifiers/Damage/DamageSpec.h"
#include "../../Battle/BattleTextTypes.h"

int32 UDamageCardEffect::GetEffectiveAmount(bool bIsUpgraded) const
{
	return bIsUpgraded ? UpgradedAmount : BaseAmount;
}

int32 UDamageCardEffect::GetEffectiveHitCount(bool bIsUpgraded) const
{
	return bIsUpgraded ? UpgradedHitCount : HitCount;
}

bool UDamageCardEffect::BuildActions(
	const FCardPlayContext& Context,
	TArray<UBattleAction*>& OutActions
) const
{
	if (!IsValid(Context.ActionOuter))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CardEffect] Damage build skipped: invalid ActionOuter."));
		return false;
	}

	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveAmount = GetEffectiveAmount(bIsUpgraded);
	const int32 EffectiveHitCount = GetEffectiveHitCount(bIsUpgraded);
	if (EffectiveAmount < 0 || EffectiveHitCount <= 0)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("[CardEffect] Damage build skipped: invalid effective values Amount=%d HitCount=%d."),
			EffectiveAmount,
			EffectiveHitCount);
		return false;
	}

	for (int32 HitIndex = 0; HitIndex < EffectiveHitCount; ++HitIndex)
	{
		UDamageAction* Action = NewObject<UDamageAction>(Context.ActionOuter);
		Action->Initialize(Context.Source, Context.Target, EffectiveAmount, DamageKind);
		Action->SetPresentationParticipantIds(
			Context.SourcePresentationId,
			Context.TargetPresentationId
		);
		OutActions.Add(Action);
	}
	return true;
}

void UDamageCardEffect::GetPreviewArgumentNames(TArray<FName>& OutNames) const
{
	OutNames.Add(DescriptionArgumentName);
}

void UDamageCardEffect::BuildPreviewArguments(
	const FCardEffectPreviewContext& Context,
	FPreviewTextArgumentBuilder& OutArguments
) const
{
	if (!IsValid(Context.Source))
	{
		OutArguments.AddUnknown(DescriptionArgumentName, TEXT("Damage preview has no valid Source."));
		return;
	}

	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveAmount = GetEffectiveAmount(bIsUpgraded);

	FDamageSpec Spec;
	Spec.Source = Context.Source;
	Spec.Target = Context.Target;
	Spec.DamageKind = DamageKind;
	Spec.BaseAmount = EffectiveAmount;
	FDamageModifierPipeline::Resolve(Spec);
	OutArguments.AddIntegerWithAuthoredBase(
		DescriptionArgumentName,
		Spec.ResolvedAmount,
		EffectiveAmount);
}

FText UDamageCardEffect::GetAutoDescriptionFormat(const FCardEffectPreviewContext& Context) const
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

	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveHitCount = GetEffectiveHitCount(bIsUpgraded);
	if (EffectiveHitCount > 1)
	{
		FormatArguments.Add(
			TEXT("Hits"),
			FFormatArgumentValue(FText::AsNumber(EffectiveHitCount)));
		return FText::Format(
			NSLOCTEXT(
				"CardEffect",
				"DamageMultipleDescriptionFormat",
				"造成 {Value} 点伤害 {Hits} 次。"),
			FormatArguments);
	}

	return FText::Format(
		NSLOCTEXT("CardEffect", "DamageDescriptionFormat", "造成 {Value} 点伤害。"),
		FormatArguments);
}

void UDamageCardEffect::ValidatePreviewConfiguration(TArray<FText>& OutErrors) const
{
	if (DescriptionArgumentName.IsNone())
	{
		OutErrors.Add(FText::FromString(TEXT("DamageCardEffect requires a DescriptionArgumentName.")));
	}
	if (BaseAmount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DamageCardEffect BaseAmount cannot be negative.")));
	}
	if (UpgradedAmount < 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DamageCardEffect UpgradedAmount cannot be negative.")));
	}
	if (HitCount <= 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DamageCardEffect HitCount must be greater than zero.")));
	}
	if (UpgradedHitCount <= 0)
	{
		OutErrors.Add(FText::FromString(TEXT("DamageCardEffect UpgradedHitCount must be greater than zero.")));
	}
}

void UDamageCardEffect::BuildImmediatePreviewOperations(
	const FCardEffectPreviewContext& Context,
	int32 EffectIndex,
	TArray<FImmediatePreviewOperation>& OutOperations
) const
{
	const bool bIsUpgraded = IsValid(Context.Card) && Context.Card->IsUpgraded();
	const int32 EffectiveAmount = GetEffectiveAmount(bIsUpgraded);
	const int32 EffectiveHitCount = GetEffectiveHitCount(bIsUpgraded);
	if (!IsValid(Context.Source)
		|| !IsValid(Context.Target)
		|| DescriptionArgumentName.IsNone()
		|| EffectiveAmount < 0
		|| EffectiveHitCount <= 0)
	{
		return;
	}

	FDamageSpec Spec;
	Spec.Source = Context.Source;
	Spec.Target = Context.Target;
	Spec.DamageKind = DamageKind;
	Spec.BaseAmount = EffectiveAmount;
	FDamageModifierPipeline::Resolve(Spec);

	FImmediatePreviewOperation Operation;
	Operation.EffectIndex = EffectIndex;
	Operation.SemanticArgumentName = DescriptionArgumentName;
	Operation.Type = EImmediatePreviewOperationType::Damage;
	Operation.BaseAmount = EffectiveAmount;
	Operation.ResolvedAmount = Spec.ResolvedAmount;
	Operation.HitCount = EffectiveHitCount;
	OutOperations.Add(Operation);
}
