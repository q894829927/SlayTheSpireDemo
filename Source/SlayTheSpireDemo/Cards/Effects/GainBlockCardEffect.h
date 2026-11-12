#pragma once

#include "CoreMinimal.h"
#include "CardEffect.h"
#include "GainBlockCardEffect.generated.h"

UCLASS(EditInlineNew, DefaultToInstanced)
class SLAYTHESPIREDEMO_API UGainBlockCardEffect : public UCardEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Description")
	FName DescriptionArgumentName = FName(TEXT("Block"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect", meta = (ClampMin = "0"))
	int32 BaseAmount = 5;

	// No sentinel/fallback semantics. If block is unchanged by upgrade, author
	// the same explicit value here as BaseAmount.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Upgrade", meta = (ClampMin = "0"))
	int32 UpgradedAmount = 5;

	// Reaction-only coefficient; ordinary card play/preview never reads it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Reaction", meta = (ClampMin = "0"))
	int32 ReactionBlockPerStack = 1;

	// Fixed-value reactions can opt out; ordinary card play keeps its modifier pipeline.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Reaction")
	bool bReactionAffectedByModifiers = true;

	int32 GetEffectiveAmount(bool bIsUpgraded) const;
	int32 GetReactionBlockAmount(int32 StatusAmount) const;

	virtual bool BuildActions(
		const FCardPlayContext& Context,
		TArray<UBattleAction*>& OutActions
	) const override;
	virtual bool SupportsReaction() const override { return true; }
	virtual FText GetReactionDescription(int32 StatusAmount) const override;
	virtual bool BuildReactionActions(
		const FCardEffectReactionContext& Context,
		TArray<UBattleAction*>& OutActions
	) const override;
	virtual void ValidateReactionConfiguration(TArray<FText>& OutErrors) const override;
	virtual void GetPreviewArgumentNames(TArray<FName>& OutNames) const override;
	virtual void BuildPreviewArguments(
		const FCardEffectPreviewContext& Context,
		FPreviewTextArgumentBuilder& OutArguments
	) const override;
	virtual FText GetAutoDescriptionFormat(const FCardEffectPreviewContext& Context) const override;
	virtual void ValidatePreviewConfiguration(TArray<FText>& OutErrors) const override;
	virtual void BuildImmediatePreviewOperations(
		const FCardEffectPreviewContext& Context,
		int32 EffectIndex,
		TArray<FImmediatePreviewOperation>& OutOperations
	) const override;
};
