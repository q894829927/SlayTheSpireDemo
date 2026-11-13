#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleHUDTypes.h"
#include "../Battle/BattleImmediatePreview.h"
#include "BattleCardWidget.generated.h"

class UButton;
class UCardFaceStyleSet;
class UImage;
class URichTextBlock;
class UTextBlock;
class UBattleCardWidget;

// The formal Hand owner may claim a press/capture before its leaf button.
DECLARE_DELEGATE_RetVal_TwoParams(FReply, FNativeCardPointerPressReply, UBattleCardWidget*, const FPointerEvent&);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnBattleCardRequested,
	int32,
	RuntimeId
);

/**
 * Native card presentation/input boundary for the A2N migration.
 *
 * The Widget owns only the supplied FBattleHUDCardView and optional transient A3
 * card-face Preview presentation. It never queries Gameplay, BattleManager or
 * PresentationController and never treats Preview values as authoritative state.
 */
UCLASS(Blueprintable)
class SLAYTHESPIREDEMO_API UBattleCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Battle HUD|Card")
	void SetCardView(const FBattleHUDCardView& View);

	// A3 card-face presentation only. The DTO is already resolved by Gameplay.
	// This changes only the visible description/value styling of this card.
	void ApplyImmediatePreview(const FImmediateCardPreview& Preview);
	void ClearImmediatePreview();

	// Shared visual feedback for ordinary drafts and pending selection choices.
	void SetSelectionHighlighted(bool bSelected);

	// C0-5 Presentation-only exact-N selection feedback. This never changes the
	// frozen card DTO or Gameplay playability; it only dims non-candidates and
	// highlights and slightly scales a locally selected RuntimeId.
	void SetPendingSelectionPresentation(
		bool bSelectionActive,
		bool bCandidate,
		bool bSelected
	);

	UFUNCTION(BlueprintPure, Category = "Battle HUD|Card")
	int32 GetRuntimeId() const { return CurrentCardView.RuntimeId; }

	UFUNCTION(BlueprintPure, Category = "Battle HUD|Card")
	FName GetCardId() const { return CurrentCardView.CardId; }

	UFUNCTION(BlueprintPure, Category = "Battle HUD|Card")
	FBattleHUDCardView GetCardView() const { return CurrentCardView; }

#if WITH_DEV_AUTOMATION_TESTS
	// Semantic branch probe only. Rendering now comes from per-value RichText tags.
	int8 GetImmediatePreviewToneForTesting() const { return ImmediatePreviewTone; }
#endif

	UPROPERTY(BlueprintAssignable, Category = "Battle HUD|Card")
	FOnBattleCardRequested OnBattleCardRequested;
	FNativeCardPointerPressReply OnNativePointerPressed;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	void RefreshFromCardView();
	void RefreshCardArtwork();
	void RefreshVisualStyle();
	void ClearDecorativeVisualStyle();

	UFUNCTION()
	void HandleCardClicked();

	// Explicit authored Presentation configuration. Null is a supported visual
	// degradation path and must never disable core card content/input.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle HUD|Card|Style")
	TObjectPtr<UCardFaceStyleSet> CardFaceStyleSet;

	// Presentation-only style. The authored DisplayName remains unchanged;
	// upgraded instances are rendered as "DisplayName+" in the Widget and use
	// the bright yellow-green title color sampled from the visual reference.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Battle HUD|Card|Style")
	FLinearColor UpgradedNameColor = FLinearColor::FromSRGBColor(FColor(127, 255, 0, 255));

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Card;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_CardName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Cost;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<URichTextBlock> Txt_CardDescription;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_CardType;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_CardArt;

	// CFV decorative surfaces are intentionally optional. Production assets are
	// expected to provide them, but transient probes and legacy tests do not have
	// to create fake decorative Widgets.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_CardBackground;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_CardFrame;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_CardBanner;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_CostOrb;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_SelectionGlow;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FNativeCardPointerPressTestProbe;
#endif
	// Use a native-only name distinct from the duplicated Legacy Blueprint's
	// retained `CardView` member variable. R4 takes runtime ownership without
	// requiring a binary asset edit solely to remove that inert migration residue.
	UPROPERTY(Transient)
	FBattleHUDCardView CurrentCardView;

	FSlateColor DefaultCardNameColor;
	bool bDefaultCardNameColorCaptured = false;
	bool bNativeBindingsValid = false;
	bool bCardDelegateBound = false;
	bool bImmediatePreviewApplied = false;
	bool bSelectionHighlighted = false;
	// -1 = at least one decrease and no increase, 0 = neutral, +1 = any increase.
	// This is test-only semantic evidence; RichText may style multiple values independently.
	int8 ImmediatePreviewTone = 0;
};
