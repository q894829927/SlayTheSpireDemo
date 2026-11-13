#include "CardFaceStyleSet.h"

#if WITH_EDITOR
#include "Engine/Texture2D.h"
#include "Misc/DataValidation.h"

EDataValidationResult UCardFaceStyleSet::IsDataValid(FDataValidationContext& Context) const
{
	bool bValid = Super::IsDataValid(Context) != EDataValidationResult::Invalid;
	const auto ValidateRegion = [&Context, &bValid](const FCardFaceTextureRegion& Region, const FString& Path)
	{
		if (!IsValid(Region.Texture))
		{
			Context.AddError(FText::FromString(Path + TEXT("：缺少贴图。")));
			bValid = false;
		}
		if (Region.Placement.Position.ContainsNaN() || Region.Placement.Size.ContainsNaN()
			|| Region.Placement.Size.X <= KINDA_SMALL_NUMBER || Region.Placement.Size.Y <= KINDA_SMALL_NUMBER)
		{
			Context.AddError(FText::FromString(Path + TEXT("：位置和尺寸须为有限值，宽高须大于零。")));
			bValid = false;
		}
	};

	if (Config.ColorStyles.IsEmpty())
	{
		Context.AddError(FText::FromString(TEXT("ColorStyles：至少配置一种卡牌颜色。")));
		bValid = false;
	}
	for (const auto& Entry : Config.ColorStyles)
	{
		const FString Path = FString::Printf(TEXT("ColorStyles[%s]."), *StaticEnum<ECardColor>()->GetNameStringByValue(static_cast<int64>(Entry.Key)));
		ValidateRegion(Entry.Value.AttackBackground, Path + TEXT("AttackBackground"));
		ValidateRegion(Entry.Value.SkillBackground, Path + TEXT("SkillBackground"));
		ValidateRegion(Entry.Value.PowerBackground, Path + TEXT("PowerBackground"));
		ValidateRegion(Entry.Value.CostOrb, Path + TEXT("CostOrb"));
	}
	const auto ValidateRarity = [&ValidateRegion](const FCardRarityVisualStyle& Style, const FString& Path)
	{
		ValidateRegion(Style.Banner, Path + TEXT(".Banner"));
		ValidateRegion(Style.AttackFrame, Path + TEXT(".AttackFrame"));
		ValidateRegion(Style.SkillFrame, Path + TEXT(".SkillFrame"));
		ValidateRegion(Style.PowerFrame, Path + TEXT(".PowerFrame"));
	};
	ValidateRarity(Config.CommonStyle, TEXT("CommonStyle"));
	ValidateRarity(Config.UncommonStyle, TEXT("UncommonStyle"));
	ValidateRarity(Config.RareStyle, TEXT("RareStyle"));
	ValidateRegion(Config.AttackSelectionGlow, TEXT("AttackSelectionGlow"));
	ValidateRegion(Config.SkillSelectionGlow, TEXT("SkillSelectionGlow"));
	ValidateRegion(Config.PowerSelectionGlow, TEXT("PowerSelectionGlow"));
	return bValid ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
}
#endif

namespace
{
	ECardFaceVisualShape ResolveVisualShape(ECardType CardType)
	{
		switch (CardType)
		{
		case ECardType::Attack:
			return ECardFaceVisualShape::Attack;
		case ECardType::Power:
			return ECardFaceVisualShape::Power;
		case ECardType::Skill:
		case ECardType::Status:
		case ECardType::Curse:
		default:
			return ECardFaceVisualShape::Skill;
		}
	}

	const FCardRarityVisualStyle& ResolveRarityStyle(
		ECardRarity Rarity,
		const FCardFaceStyleConfig& Config)
	{
		switch (Rarity)
		{
		case ECardRarity::Uncommon:
			return Config.UncommonStyle;
		case ECardRarity::Rare:
			return Config.RareStyle;
		case ECardRarity::Basic:
		case ECardRarity::Common:
		case ECardRarity::Special:
		case ECardRarity::Curse:
		default:
			return Config.CommonStyle;
		}
	}

	FCardFaceTextureRegion ResolveBackground(
		const FCardColorVisualStyle& ColorStyle,
		ECardFaceVisualShape Shape)
	{
		switch (Shape)
		{
		case ECardFaceVisualShape::Attack:
			return ColorStyle.AttackBackground;
		case ECardFaceVisualShape::Power:
			return ColorStyle.PowerBackground;
		case ECardFaceVisualShape::Skill:
		default:
			return ColorStyle.SkillBackground;
		}
	}

	FCardFaceTextureRegion ResolveFrame(
		const FCardRarityVisualStyle& RarityStyle,
		ECardFaceVisualShape Shape)
	{
		switch (Shape)
		{
		case ECardFaceVisualShape::Attack:
			return RarityStyle.AttackFrame;
		case ECardFaceVisualShape::Power:
			return RarityStyle.PowerFrame;
		case ECardFaceVisualShape::Skill:
		default:
			return RarityStyle.SkillFrame;
		}
	}
}

FResolvedCardFaceStyle ResolveCardFaceStyle(
	ECardColor CardColor,
	ECardType CardType,
	ECardRarity Rarity,
	const FCardFaceStyleConfig& Config)
{
	FResolvedCardFaceStyle Resolved;
	Resolved.VisualShape = ResolveVisualShape(CardType);
	switch (Resolved.VisualShape)
	{
	case ECardFaceVisualShape::Attack:
		Resolved.SelectionGlowRegion = Config.AttackSelectionGlow;
		break;
	case ECardFaceVisualShape::Power:
		Resolved.SelectionGlowRegion = Config.PowerSelectionGlow;
		break;
	case ECardFaceVisualShape::Skill:
		Resolved.SelectionGlowRegion = Config.SkillSelectionGlow;
		break;
	}

	if (const FCardColorVisualStyle* ColorStyle = Config.ColorStyles.Find(CardColor))
	{
		Resolved.BackgroundRegion = ResolveBackground(*ColorStyle, Resolved.VisualShape);
		Resolved.CostOrbRegion = ColorStyle->CostOrb;
	}

	const FCardRarityVisualStyle& RarityStyle = ResolveRarityStyle(Rarity, Config);
	Resolved.FrameRegion = ResolveFrame(RarityStyle, Resolved.VisualShape);
	Resolved.BannerRegion = RarityStyle.Banner;

	return Resolved;
}
