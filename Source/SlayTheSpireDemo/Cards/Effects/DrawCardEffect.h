#pragma once

#include "CoreMinimal.h"
#include "CardEffect.h"
#include "DrawCardEffect.generated.h"

UCLASS(EditInlineNew, DefaultToInstanced)
class SLAYTHESPIREDEMO_API UDrawCardEffect : public UCardEffect
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Description")
	FName DescriptionArgumentName = FName(TEXT("Draw"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect", meta = (ClampMin = "0"))
	int32 DrawCount = 1;

	// No sentinel/fallback semantics. If draw count is unchanged by upgrade,
	// author the same explicit value here as DrawCount.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Upgrade", meta = (ClampMin = "0"))
	int32 UpgradedDrawCount = 1;

	// Reaction-only coefficient; ordinary card play/preview never reads it.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Card|Effect|Reaction", meta = (ClampMin = "0"))
	int32 ReactionDrawCountPerStack = 1;

	int32 GetEffectiveDrawCount(bool bIsUpgraded) const;
	int32 GetReactionDrawCount(int32 StatusAmount) const;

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
};
