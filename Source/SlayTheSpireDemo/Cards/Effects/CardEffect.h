#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "../../Battle/BattleImmediatePreview.h"
#include "CardEffect.generated.h"

class UBattleAction;
struct FCardPlayContext;
struct FCardEffectReactionContext;
struct FCardEffectPreviewContext;
class FPreviewTextArgumentBuilder;

UCLASS(Abstract, EditInlineNew, DefaultToInstanced)
class SLAYTHESPIREDEMO_API UCardEffect : public UObject
{
	GENERATED_BODY()

public:
	// Success may append no Actions. Failure leaves OutActions unchanged and
	// rejects the whole card before its energy or zone commits.
	virtual bool BuildActions(
		const FCardPlayContext& Context,
		TArray<UBattleAction*>& OutActions
	) const PURE_VIRTUAL(UCardEffect::BuildActions, return false;);

	virtual bool SupportsReaction() const { return false; }

	// Localized reaction clause without a trailing separator or full stop.
	virtual FText GetReactionDescription(int32 StatusAmount) const { return FText::GetEmpty(); }

	// Success may append no Actions (for example Draw(0)). Failure must leave
	// OutActions unchanged, so callers can reject a whole authored reaction.
	virtual bool BuildReactionActions(
		const FCardEffectReactionContext& Context,
		TArray<UBattleAction*>& OutActions
	) const
	{
		return false;
	}

	virtual void ValidateReactionConfiguration(TArray<FText>& OutErrors) const
	{
		OutErrors.Add(NSLOCTEXT("CardEffect", "UnsupportedReaction", "此效果不支持反应调用。"));
	}

	// Read-only player-facing facts. Every concrete Effect must explicitly expose
	// its deterministic numeric values so future Effects cannot silently fall back
	// to stale hand-authored numbers.
	virtual void GetPreviewArgumentNames(TArray<FName>& OutNames) const
		PURE_VIRTUAL(UCardEffect::GetPreviewArgumentNames, );
	virtual void BuildPreviewArguments(
		const FCardEffectPreviewContext& Context,
		FPreviewTextArgumentBuilder& OutArguments
	) const PURE_VIRTUAL(UCardEffect::BuildPreviewArguments, );

	// Returns the localized card-face sentence contributed by this Effect. The
	// returned format keeps semantic argument names (for example {Damage}) so
	// the card description resolver can fill the final preview values later.
	virtual FText GetAutoDescriptionFormat(const FCardEffectPreviewContext& Context) const
	{
		return FText::GetEmpty();
	}

	// Automatic descriptions use the same deterministic values as the legacy
	// preview path unless an Effect needs a different local argument contract.
	virtual void BuildAutoDescriptionArguments(
		const FCardEffectPreviewContext& Context,
		FPreviewTextArgumentBuilder& OutArguments
	) const
	{
		BuildPreviewArguments(Context, OutArguments);
	}

	virtual void ValidatePreviewConfiguration(TArray<FText>& OutErrors) const
		PURE_VIRTUAL(UCardEffect::ValidatePreviewConfiguration, );

	// A3 target-specific numeric preview contribution. Unsupported effects are
	// intentionally absent from Operations rather than fabricating an outcome.
	// This read-only hook must never call BuildActions or mutate Gameplay state.
	virtual void BuildImmediatePreviewOperations(
		const FCardEffectPreviewContext& Context,
		int32 EffectIndex,
		TArray<FImmediatePreviewOperation>& OutOperations
	) const
	{
	}
};
