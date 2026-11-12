#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Phase6UIA1TestFixture.h"
#include "Actions/ApplyStatusAction.h"
#include "Actions/UpgradeCardAction.h"
#include "Actions/AdvanceRelicCounterAction.h"
#include "Actions/GainEnergyAction.h"
#include "Battle/BattleSelectionRequest.h"
#include "Battle/BattleTextResolver.h"
#include "Cards/Effects/ApplyStatusCardEffect.h"
#include "Cards/Effects/DrawCardEffect.h"
#include "Cards/Effects/SelectExhaustHandCardEffect.h"
#include "Containers/Ticker.h"
#include "Events/CardExhaustedEffectsTrigger.h"
#include "Phase6UIA2ATestTypes.h"
#include "Presentation/BattlePresentationController.h"
#include "Relics/RelicContainer.h"
#include "Relics/RelicData.h"
#include "Relics/RelicInstance.h"
#include "SelectionPresentationG6TestTypes.h"
#include "Status/StatusContainer.h"
#include "Status/StatusData.h"
#include "Status/StatusInstance.h"
#include "Misc/DataValidation.h"

namespace Wave1DPowerContent
{
	using FFixture = Phase6UIA1Test::FHUDTestFixture;

	UCardData* LoadCard(const TCHAR* Folder, const TCHAR* Id)
	{
		return LoadObject<UCardData>(nullptr, *FString::Printf(
			TEXT("/Game/SlayTheSpireDemo/Data/Cards/Ironclad/%s/DA_Card_%s.DA_Card_%s"), Folder, Id, Id));
	}

	bool Prepare(FAutomationTestBase& Test, FFixture& F, const TArray<UCardData*>& Cards, bool bRecorded = false)
	{
		F.Battle->DebugStartingDeck.Reset();
		for (UCardData* Card : Cards)
		{
			if (!Test.TestNotNull(TEXT("Production card loads"), Card)) return false;
			F.Battle->DebugStartingDeck.Add(Card);
		}
		F.Battle->MaxEnergy = 10;
		F.Battle->OpeningHandDrawCount = Cards.Num();
		F.Battle->PlayerTurnDrawCount = 1;
		F.Battle->bEnableCommittedPresentationRecording = bRecorded;
		F.Battle->StartBattle();
		F.DrainInitialReady();
		return Test.TestEqual(TEXT("Complete starting Hand"), F.Battle->GetDeckRuntimeForTesting()->GetHandCount(),
			FMath::Min(Cards.Num(), F.Battle->GetDeckRuntimeForTesting()->GetMaxHandSize()));
	}

	UCardInstance* Find(FFixture& F, FName Id)
	{
		for (UCardInstance* Card : F.Battle->GetDeckRuntimeForTesting()->GetHandCards())
			if (Card->GetCardId() == Id) return Card;
		return nullptr;
	}

	bool Upgrade(FAutomationTestBase& Test, FFixture& F, UCardInstance* Card)
	{
		if (!Test.TestNotNull(TEXT("Upgrade subject"), Card)) return false;
		UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
		UUpgradeCardAction* Action = NewObject<UUpgradeCardAction>(Queue);
		Action->Initialize(Card);
		if (!Queue->AddToBack(Action) || !Queue->StartProcessing()) return false;
		F.DrainInitialReady();
		return Test.TestTrue(TEXT("Runtime upgrade committed"), Card->IsUpgraded());
	}

	bool Play(FAutomationTestBase& Test, FFixture& F, UCardInstance* Card)
	{
		if (!Test.TestNotNull(TEXT("Played card exists in Hand"), Card)) return false;
		F.DrainInitialReady();
		const bool bAccepted = Test.TestTrue(TEXT("Real card Request accepted"), F.Battle->RequestPlayCard(Card, F.Player).IsAcceptedForResolution());
		F.DrainInitialReady();
		Test.TestFalse(TEXT("Card resolution idle"), F.Battle->GetActionQueueForTesting()->IsBusy());
		Test.TestFalse(TEXT("No Gameplay fault"), F.Battle->GetActionQueueForTesting()->IsResolutionFaulted());
		return bAccepted;
	}

	void SeedDrawFuel(FFixture& F)
	{
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		const TArray<TObjectPtr<UCardInstance>> Hand = Deck->GetHandCards();
		for (UCardInstance* Card : Hand)
			if (Card->GetCardId() == TEXT("Defend")) Deck->TryDiscardCardCommit(Card);
	}

	struct FRecords
	{
		ABattleManager* Battle;
		TArray<FPresentationRecord> Items;
		FDelegateHandle Handle;
		explicit FRecords(ABattleManager* InBattle) : Battle(InBattle)
		{
			Handle = Battle->OnPresentationResolutionReady.AddLambda(
				[this](const FPresentationResolutionEnvelope& E) { Items.Append(E.Records); });
		}
		~FRecords() { Battle->OnPresentationResolutionReady.Remove(Handle); }
	};

	bool IsDraw(const FPresentationRecord& R)
	{
		return R.Type == EBattlePresentationRecordType::CardZoneChanged
			&& R.CardZoneChanged.FromZone == ECardZone::DrawPile && R.CardZoneChanged.ToZone == ECardZone::Hand;
	}

	bool IsExhaust(const FPresentationRecord& R)
	{
		return R.Type == EBattlePresentationRecordType::CardZoneChanged && R.CardZoneChanged.ToZone == ECardZone::ExhaustPile;
	}
}

using namespace Wave1DPowerContent;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DPowerAssetContractTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Content.SavedAssetContracts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DPowerAssetContractTest::RunTest(const FString& Parameters)
{
	for (const bool bBlock : {true, false})
	{
		const TCHAR* Id = bBlock ? TEXT("FeelNoPain") : TEXT("DarkEmbrace");
		const TCHAR* Name = bBlock ? TEXT("无惧疼痛") : TEXT("黑暗之拥");
		UCardData* Card = LoadCard(TEXT("powers"), Id);
		if (!TestNotNull(TEXT("Saved card loads"), Card)) return false;
		FDataValidationContext CardValidation;
		TestTrue(TEXT("Card asset validates"), Card->IsDataValid(CardValidation) == EDataValidationResult::Valid);
		TestEqual(TEXT("Localized name"), Card->DisplayName.ToString(), FString(Name));
		TestTrue(TEXT("Production Power/Self/Removed metadata"), Card->CardType == ECardType::Power
			&& Card->TargetType == ECardTargetType::Self && Card->DefaultDestination == ECardDestination::Removed);
		TestTrue(TEXT("Authored color and rarity"), Card->CardColor == ECardColor::Red && Card->Rarity == ECardRarity::Uncommon);
		TestTrue(TEXT("两张能力卡均使用自动描述"), Card->bAutoGenerateDescription);
		if (!TestNotNull(TEXT("Imported card art"), Card->CardArt.Get())) return false;
		TestTrue(TEXT("Card art has image data"), Card->CardArt->GetSizeX() > 0 && Card->CardArt->GetSizeY() > 0);
		if (!TestEqual(TEXT("One authored ApplyStatus effect"), Card->Effects.Num(), 1)) return false;
		const UApplyStatusCardEffect* Apply = Cast<UApplyStatusCardEffect>(Card->Effects[0]);
		if (!TestNotNull(TEXT("Existing ApplyStatus class"), Apply)) return false;
		UStatusData* Status = Apply->StatusDefinition;
		if (!TestNotNull(TEXT("Persistent Status definition"), Status)) return false;
		TestTrue(TEXT("状态说明由触发规则自动生成"), Status->bAutoGenerateDescription);
		TestEqual(TEXT("Status identity"), Status->StatusId, FName(Id));
		TestEqual(TEXT("Localized Status name"), Status->DisplayName.ToString(), FString(Name));
		FDataValidationContext StatusValidation;
		TestTrue(TEXT("Status and reaction recursively validate"), Status->IsDataValid(StatusValidation) == EDataValidationResult::Valid);
		TestTrue(TEXT("Status icon uses a bounded nonempty atlas region"), Status->IconRegion.bUseAtlasIcon
			&& Status->IconRegion.UVScale.X > 0 && Status->IconRegion.UVScale.Y > 0
			&& Status->IconRegion.UVOffset.X >= 0 && Status->IconRegion.UVOffset.Y >= 0
			&& Status->IconRegion.UVOffset.X + Status->IconRegion.UVScale.X <= 1
			&& Status->IconRegion.UVOffset.Y + Status->IconRegion.UVScale.Y <= 1);
		if (!TestEqual(TEXT("Only the exhaust trigger; no turn decay"), Status->Triggers.Num(), 1)) return false;
		const UCardExhaustedEffectsTrigger* Trigger = Cast<UCardExhaustedEffectsTrigger>(Status->Triggers[0]);
		if (!TestNotNull(TEXT("Data-composed exhaust trigger"), Trigger)
			|| !TestEqual(TEXT("One reaction Effect"), Trigger->Effects.Num(), 1)) return false;
		if (bBlock)
		{
			const UGainBlockCardEffect* Effect = Cast<UGainBlockCardEffect>(Trigger->Effects[0]);
			if (!TestNotNull(TEXT("Existing Block Effect"), Effect)) return false;
			TestEqual(TEXT("One Block per layer"), Effect->ReactionBlockPerStack, 1);
			TestFalse(TEXT("Fixed reaction Block does not apply modifiers"), Effect->bReactionAffectedByModifiers);
		}
		else
		{
			const UDrawCardEffect* Effect = Cast<UDrawCardEffect>(Trigger->Effects[0]);
			if (!TestNotNull(TEXT("Existing Draw Effect"), Effect)) return false;
			TestEqual(TEXT("One Draw per layer"), Effect->ReactionDrawCountPerStack, 1);
		}
		for (const bool bUpgrade : {false, true})
		{
			UCardInstance* Instance = NewObject<UCardInstance>();
			Instance->Initialize(Card, 1, bUpgrade);
			const int32 Amount = bBlock ? (bUpgrade ? 4 : 3) : 1;
			TestEqual(TEXT("Authored base/upgrade application amount"), Apply->GetEffectiveAmount(bUpgrade), Amount);
			TestEqual(TEXT("Authored base/upgrade cost"), Instance->GetCurrentCost(), bBlock || bUpgrade ? 1 : 2);
			TestEqual(TEXT("Chinese card face matches application"), FBattleTextResolver::ResolveCardDescription(Instance, nullptr).ToString(),
				bBlock ? FString::Printf(TEXT("每消耗一张牌，获得 %d 格挡。"), Amount)
				: FString::Printf(TEXT("每消耗一张牌，抽 %d 张牌。"), Amount));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DPowerExecutionTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Content.BaseUpgradeRealPlay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DPowerExecutionTest::RunTest(const FString& Parameters)
{
	for (const bool bBlock : {true, false}) for (const bool bUpgrade : {false, true})
	{
		FFixture F(ECardTargetType::Self);
		const TCHAR* Id = bBlock ? TEXT("FeelNoPain") : TEXT("DarkEmbrace");
		UCardData* Power = LoadCard(TEXT("powers"), Id);
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		UCardData* Fuel = LoadCard(TEXT("Skills"), TEXT("Defend"));
		if (!Prepare(*this, F, {Power, Exhaust, Fuel, Fuel})) return false;
		SeedDrawFuel(F);
		UCardInstance* PowerCard = Find(F, Id);
		UCardInstance* ExhaustCard = Find(F, TEXT("SeeingRed"));
		if (bUpgrade && !Upgrade(*this, F, PowerCard)) return false;
		// Deliberately opposite upgrade state: the consumed card cannot select the Power's amount.
		if (!bUpgrade && !Upgrade(*this, F, ExhaustCard)) return false;
		const int32 EnergyBefore = F.Battle->Energy;
		if (!Play(*this, F, PowerCard)) return false;
		TestEqual(TEXT("Power pays its own effective cost"), F.Battle->Energy, EnergyBefore - (bBlock || bUpgrade ? 1 : 2));
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		TestTrue(TEXT("Power leaves play into Removed"), Deck->GetRemovedCards().Contains(PowerCard));
		const UStatusInstance* Status = F.Player->GetStatusContainer()->FindStatusById(Id);
		if (!TestNotNull(TEXT("Status remains after Power leaves"), Status)) return false;
		const int32 Amount = bBlock ? (bUpgrade ? 4 : 3) : 1;
		TestEqual(TEXT("Application resolved the Power upgrade"), Status->GetAmount(), Amount);
		TestEqual(TEXT("Chinese Status amount matches behavior"), FBattleTextResolver::ResolveStatusDescription(Status).ToString(),
			bBlock ? FString::Printf(TEXT("每消耗一张牌，获得 %d 格挡。"), Amount)
			: FString(TEXT("每消耗一张牌，抽 1 张牌。")));
		if (!Play(*this, F, ExhaustCard)) return false;
		TestEqual(TEXT("One real self-exhaust"), Deck->GetExhaustCount(), 1);
		TestEqual(TEXT("Correct reaction Block after Power removal"), F.Player->Block, bBlock ? Amount : 0);
		TestEqual(TEXT("Correct reaction Draw after Power removal"), Deck->GetHandCount(), bBlock ? 0 : 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DPowerStackingTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Content.MixedUpgradeStacking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DPowerStackingTest::RunTest(const FString& Parameters)
{
	for (const bool bBlock : {true, false})
	{
		FFixture F(ECardTargetType::Self);
		const TCHAR* Id = bBlock ? TEXT("FeelNoPain") : TEXT("DarkEmbrace");
		UCardData* Power = LoadCard(TEXT("powers"), Id);
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		UCardData* Fuel = LoadCard(TEXT("Skills"), TEXT("Defend"));
		if (!Prepare(*this, F, {Power, Power, Exhaust, Fuel, Fuel, Fuel})) return false;
		SeedDrawFuel(F);
		if (!Play(*this, F, Find(F, Id))) return false;
		const UStatusInstance* First = F.Player->GetStatusContainer()->FindStatusById(Id);
		if (!TestNotNull(TEXT("First applied Status"), First)) return false;
		const uint64 Sequence = First->GetRuntimeSequence();
		UCardInstance* Second = Find(F, Id);
		if (!Upgrade(*this, F, Second) || !Play(*this, F, Second)) return false;
		TestTrue(TEXT("Reapplication keeps the exact Status"), F.Player->GetStatusContainer()->FindStatusById(Id) == First);
		TestEqual(TEXT("Reapplication keeps runtime order"), First->GetRuntimeSequence(), Sequence);
		TestEqual(TEXT("Base and upgraded applications add"), First->GetAmount(), bBlock ? 7 : 2);
		TestEqual(TEXT("One listener source"), F.Player->GetStatusContainer()->GetStatuses().Num(), 1);
		if (!Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		TestEqual(TEXT("One stacked Block reaction"), F.Player->Block, bBlock ? 7 : 0);
		TestEqual(TEXT("One stacked Draw reaction"), F.Battle->GetDeckRuntimeForTesting()->GetHandCount(), bBlock ? 0 : 2);
		TestEqual(TEXT("Both played Powers are Removed"), F.Battle->GetDeckRuntimeForTesting()->GetRemovedCount(), 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DPowerLifetimeTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Content.PersistsAcrossTurnAndClearsOnRestart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DPowerLifetimeTest::RunTest(const FString& Parameters)
{
	for (const bool bBlock : {true, false})
	{
		FFixture F(ECardTargetType::Self);
		const TCHAR* Id = bBlock ? TEXT("FeelNoPain") : TEXT("DarkEmbrace");
		UCardData* Power = LoadCard(TEXT("powers"), Id);
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		if (!Prepare(*this, F, {Power, Exhaust, Exhaust, Exhaust, Exhaust})) return false;
		if (!Play(*this, F, Find(F, Id)) || !Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		const UStatusInstance* Status = F.Player->GetStatusContainer()->FindStatusById(Id);
		if (!TestNotNull(TEXT("Persistent Status"), Status)) return false;
		const uint64 Sequence = Status->GetRuntimeSequence();
		TestTrue(TEXT("Formal end-turn request accepted"), F.Battle->RequestEndPlayerTurn().IsAcceptedForResolution());
		F.DrainInitialReady();
		TestTrue(TEXT("Same Status survives enemy and new player turn"), F.Player->GetStatusContainer()->FindStatusById(Id) == Status);
		TestEqual(TEXT("No decay or listener recreation"), Status->GetRuntimeSequence(), Sequence);
		TestEqual(TEXT("No turn-based amount loss"), Status->GetAmount(), bBlock ? 3 : 1);
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		TestEqual(TEXT("Next turn opens with one card"), Deck->GetHandCount(), 1);
		const int32 BeforeBlock = F.Player->Block;
		if (!Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		TestEqual(TEXT("Ability reacts in the next turn"), F.Player->Block - BeforeBlock, bBlock ? 3 : 0);
		TestEqual(TEXT("Next-turn Draw is still active"), Deck->GetHandCount(), bBlock ? 0 : 1);
		F.Battle->StartBattle();
		F.DrainInitialReady();
		TestNull(TEXT("Restart clears Power Status"), F.Player->GetStatusContainer()->FindStatusById(Id));
		TestEqual(TEXT("Restart clears prior Removed cards"), F.Battle->GetDeckRuntimeForTesting()->GetRemovedCount(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DPowerDexterityTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Content.FixedBlockIgnoresExternalModifiers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DPowerDexterityTest::RunTest(const FString& Parameters)
{
	for (const bool bUpgrade : {false, true}) for (const bool bFrailty : {false, true})
	{
		FFixture F(ECardTargetType::Self);
		UCardData* Power = LoadCard(TEXT("powers"), TEXT("FeelNoPain"));
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
		if (!Prepare(*this, F, {Power, Power, Exhaust, Defend})) return false;
		UCardInstance* First = Find(F, TEXT("FeelNoPain"));
		if (bUpgrade && !Upgrade(*this, F, First)) return false;
		if (!Play(*this, F, First)) return false;
		if (!Play(*this, F, Find(F, TEXT("FeelNoPain")))) return false;
		const int32 Amount = bUpgrade ? 7 : 6;
		const UStatusInstance* Status = F.Player->GetStatusContainer()->FindStatusById(TEXT("FeelNoPain"));
		if (!TestNotNull(TEXT("Stacked Power Status"), Status)) return false;
		TestEqual(TEXT("Concise Status text follows total applied amount"),
			FBattleTextResolver::ResolveStatusDescription(Status).ToString(),
			FString::Printf(TEXT("每消耗一张牌，获得 %d 格挡。"), Amount));

		UStatusData* Dexterity = LoadObject<UStatusData>(nullptr,
			TEXT("/Game/SlayTheSpireDemo/Data/Status/DA_Status_Dexterity.DA_Status_Dexterity"));
		if (!TestNotNull(TEXT("Production Dexterity"), Dexterity)) return false;
		UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
		UApplyStatusAction* Apply = NewObject<UApplyStatusAction>(Queue);
		Apply->Initialize(F.Battle, F.Player, F.Player, Dexterity, 5);
		if (!Queue->AddToBack(Apply)) return false;
		if (bFrailty)
		{
			UStatusData* Frailty = LoadObject<UStatusData>(nullptr,
				TEXT("/Game/SlayTheSpireDemo/Data/Status/DA_Status_Frailty.DA_Status_Frailty"));
			if (!TestNotNull(TEXT("Production Frailty"), Frailty)) return false;
			UApplyStatusAction* ApplyFrailty = NewObject<UApplyStatusAction>(Queue);
			ApplyFrailty->Initialize(F.Battle, F.Player, F.Player, Frailty, 1);
			if (!Queue->AddToBack(ApplyFrailty)) return false;
		}
		if (!Queue->StartProcessing()) return false;
		F.DrainInitialReady();
		if (!Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		TestEqual(TEXT("Real exhaust grants the accumulated Power amount despite Dexterity and Frailty"), F.Player->Block, Amount);

		UCardInstance* DefendCard = Find(F, TEXT("Defend"));
		const int32 ExpectedDefendBlock = bFrailty ? 7 : 10;
		TestEqual(TEXT("Ordinary Block preview retains both modifiers"),
			FBattleTextResolver::ResolveCardDescription(DefendCard, F.Player).ToString(),
			FString::Printf(TEXT("获得 %d 点格挡。"), ExpectedDefendBlock));
		if (!Play(*this, F, DefendCard)) return false;
		TestEqual(TEXT("Ordinary card Block still uses execution-time modifiers"), F.Player->Block, Amount + ExpectedDefendBlock);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DDualPowerOrderTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.DualPowersStableOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DDualPowerOrderTest::RunTest(const FString&)
{
	for (bool bBlockFirst : {true, false})
	{
		FFixture F(ECardTargetType::Self);
		UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
		if (!Prepare(*this, F, {LoadCard(TEXT("powers"), TEXT("FeelNoPain")), LoadCard(TEXT("powers"), TEXT("DarkEmbrace")),
			LoadCard(TEXT("Skills"), TEXT("SeeingRed")), Defend, Defend}, true)) return false;
		SeedDrawFuel(F);
		const FName First = bBlockFirst ? TEXT("FeelNoPain") : TEXT("DarkEmbrace");
		const FName Second = bBlockFirst ? TEXT("DarkEmbrace") : TEXT("FeelNoPain");
		if (!Play(*this, F, Find(F, First)) || !Play(*this, F, Find(F, Second))) return false;
		TestTrue(TEXT("反应来源按施加顺序取得稳定序号"),
			F.Player->GetStatusContainer()->FindStatusById(First)->GetRuntimeSequence()
			< F.Player->GetStatusContainer()->FindStatusById(Second)->GetRuntimeSequence());
		FRecords Records(F.Battle);
		if (!Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		TestEqual(TEXT("每次真实消耗仅触发一次格挡"), F.Player->Block, 3);
		TestEqual(TEXT("每次真实消耗仅抽一张"), Records.Items.FilterByPredicate(IsDraw).Num(), 1);
		TestEqual(TEXT("只有一条消耗记录"), Records.Items.FilterByPredicate(IsExhaust).Num(), 1);
		const int32 BlockIndex = Records.Items.IndexOfByPredicate([](const auto& R) { return R.Type == EBattlePresentationRecordType::BlockChanged; });
		const int32 DrawIndex = Records.Items.IndexOfByPredicate(IsDraw);
		TestTrue(TEXT("反应顺序跟随来源序号，包括抽牌跨洗牌的 continuation"), BlockIndex >= 0 && DrawIndex >= 0
			&& (bBlockFirst ? BlockIndex < DrawIndex : DrawIndex < BlockIndex));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DSelectionChainsTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.SelectionCardChains",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DSelectionChainsTest::RunTest(const FString&)
{
	for (bool bWarcry : {false, true})
	{
		FFixture F(ECardTargetType::Self);
		UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
		const FName ConsumerId = bWarcry ? TEXT("Warcry") : TEXT("BurningPact");
		if (!Prepare(*this, F, {LoadCard(TEXT("powers"), TEXT("FeelNoPain")), LoadCard(TEXT("powers"), TEXT("DarkEmbrace")),
			LoadCard(TEXT("Skills"), *ConsumerId.ToString()), Defend, Defend, Defend, Defend}, true)) return false;
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		UCardInstance* Chosen = Find(F, TEXT("Defend"));
		const auto Hand = Deck->GetHandCards();
		for (UCardInstance* Card : Hand)
			if (Card->GetCardId() == TEXT("Defend") && Card != Chosen) Deck->TryMoveHandCardToDrawPileTopCommit(Card);
		if (!Play(*this, F, Find(F, TEXT("DarkEmbrace"))) || !Play(*this, F, Find(F, TEXT("FeelNoPain")))) return false;
		UCardInstance* Consumer = Find(F, ConsumerId);
		FRecords Records(F.Battle);
		TestTrue(TEXT("真实选择牌开始结算"), F.Battle->RequestPlayCard(Consumer, F.Player).IsAcceptedForResolution());
		F.FlushReady();
		FPendingCardSelectionReadView Choice;
		if (!TestTrue(TEXT("产生一次选择请求"), BattleSelectionRequest::TryBuildPendingCardSelectionReadView(F.Battle, Choice))) return false;
		TestTrue(TEXT("指定手牌是当前候选"), Choice.CandidateRuntimeIds.Contains(Chosen->GetRuntimeId()));
		TestTrue(TEXT("提交精确选择身份"), BattleSelectionRequest::SubmitPendingCardSelection(F.Battle, Choice.RequestIdentity, {Chosen->GetRuntimeId()}));
		F.FlushReady();
		TestFalse(TEXT("选择完成后无残留请求"), BattleSelectionRequest::TryBuildPendingCardSelectionReadView(F.Battle, Choice));
		TestFalse(TEXT("队列结束"), F.Battle->GetActionQueueForTesting()->IsBusy());
		TestFalse(TEXT("无结算故障"), F.Battle->GetActionQueueForTesting()->IsResolutionFaulted());
		TestEqual(TEXT("能力获得一次格挡"), F.Player->Block, 3);
		TestEqual(TEXT("消耗只提交一次"), Records.Items.FilterByPredicate(IsExhaust).Num(), 1);
		const auto Draws = Records.Items.FilterByPredicate(IsDraw);
		TestEqual(TEXT("卡牌抽牌与能力抽牌各按配置执行"), Draws.Num(), bWarcry ? 2 : 3);
		const int32 ExhaustIndex = Records.Items.IndexOfByPredicate(IsExhaust);
		const int32 BlockIndex = Records.Items.IndexOfByPredicate([](const auto& R) { return R.Type == EBattlePresentationRecordType::BlockChanged; });
		TestTrue(TEXT("消耗提交后才获得能力格挡"), ExhaustIndex >= 0 && BlockIndex > ExhaustIndex);
		if (bWarcry)
		{
			TestTrue(TEXT("Warcry 自身进入消耗区"), Deck->GetExhaustCards().Contains(Consumer));
			TestTrue(TEXT("刚置顶的精确卡牌被黑暗之拥抽回"), Deck->GetHandCards().Contains(Chosen)
				&& Draws.Num() == 2 && Draws.Last().CardZoneChanged.Card.RuntimeId == Chosen->GetRuntimeId());
			TestTrue(TEXT("Warcry 原抽牌发生在自身消耗前"), Records.Items.IndexOfByPredicate(IsDraw) < ExhaustIndex);
		}
		else
		{
			TestTrue(TEXT("Burning Pact 消耗指定手牌并正常弃置自身"), Deck->GetExhaustCards().Contains(Chosen) && Deck->GetDiscardCards().Contains(Consumer));
			int32 DrawsBeforeBlock = 0;
			int32 DrawsAfterBlock = 0;
			for (int32 I = 0; I < Records.Items.Num(); ++I) if (IsDraw(Records.Items[I]))
				(I < BlockIndex ? DrawsBeforeBlock : DrawsAfterBlock)++;
			TestEqual(TEXT("先执行黑暗之拥的一次抽牌"), DrawsBeforeBlock, 1);
			TestEqual(TEXT("全部消耗反应完成后，才执行原卡两次抽牌"), DrawsAfterBlock, 2);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DMultiSelectGroupTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.MultiSelectDrawKeepsGroup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DMultiSelectGroupTest::RunTest(const FString&)
{
	FFixture F(ECardTargetType::Self);
	UCardData* Multi = DuplicateObject<UCardData>(LoadCard(TEXT("Skills"), TEXT("BurningPact")), F.World);
	Multi->CardId = TEXT("Wave1DSelectTwo");
	USelectExhaustHandCardEffect* Select = Cast<USelectExhaustHandCardEffect>(Multi->Effects[0]);
	if (!TestNotNull(TEXT("复用消耗选择 Effect"), Select)) return false;
	Select->BaseSelectionCount = Select->UpgradedSelectionCount = 2;
	UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
	if (!Prepare(*this, F, {LoadCard(TEXT("powers"), TEXT("FeelNoPain")), LoadCard(TEXT("powers"), TEXT("DarkEmbrace")),
		Multi, Defend, Defend, Defend, Defend, Defend, Defend}, true)) return false;
	UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
	TArray<int32> Chosen;
	const auto Hand = Deck->GetHandCards();
	for (UCardInstance* Card : Hand) if (Card->GetCardId() == TEXT("Defend"))
	{
		if (Chosen.Num() < 2) Chosen.Add(Card->GetRuntimeId());
		else Deck->TryMoveHandCardToDrawPileTopCommit(Card);
	}
	if (!Play(*this, F, Find(F, TEXT("FeelNoPain"))) || !Play(*this, F, Find(F, TEXT("DarkEmbrace")))) return false;
	FRecords Records(F.Battle);
	TestTrue(TEXT("多选消耗开始"), F.Battle->RequestPlayCard(Find(F, Multi->CardId), F.Player).IsAcceptedForResolution());
	F.FlushReady();
	F.InitializeViewModel();
	USelectionPresentationG6ControllerWidget* Widget = NewObject<USelectionPresentationG6ControllerWidget>(F.World);
	UBattlePresentationController* Controller = NewObject<UBattlePresentationController>(F.World);
	Widget->SetViewModel(F.ViewModel); Widget->SetPresentationController(Controller);
	Controller->Initialize(F.Battle, F.ViewModel, Widget);
	FPendingCardSelectionReadView Choice;
	const bool bPending = BattleSelectionRequest::TryBuildPendingCardSelectionReadView(F.Battle, Choice);
	TestTrue(TEXT("多选请求存在"), bPending);
	if (bPending) TestTrue(TEXT("逆序提交仍使用确认时的卡牌集合"),
		BattleSelectionRequest::SubmitPendingCardSelection(F.Battle, Choice.RequestIdentity, {Chosen[1], Chosen[0]}));
	F.FlushReady();
	TestEqual(TEXT("只消耗原确认的两张牌"), Deck->GetExhaustCount(), 2);
	for (UCardInstance* Card : Deck->GetExhaustCards()) TestTrue(TEXT("消耗身份来自原确认集合"), Chosen.Contains(Card->GetRuntimeId()));
	TestEqual(TEXT("两次能力抽牌加原卡两次抽牌"), Deck->GetHandCount(), 4);
	TestEqual(TEXT("两次独立能力格挡"), F.Player->Block, 6);
	for (const auto& R : Records.Items)
	{
		if (IsExhaust(R)) TestTrue(TEXT("原选择成员保留 G6 标签"), R.Group.IsValid() && R.Group.ExpectedMemberCount == 2);
		if (IsDraw(R)) TestFalse(TEXT("反应抽牌不混入消耗组"), R.Group.IsValid());
	}
	TestEqual(TEXT("穿插格挡和抽牌仍接受一次并行消耗播放"), Widget->GroupPlayCallCount, 1);
	Widget->CompleteAcceptedGroup();
	FTSTicker::GetCoreTicker().Tick(0.0f);
	TestFalse(TEXT("组合播放结束"), Controller->IsWaitingForCompletionForTesting());
	TestEqual(TEXT("Reducer 最终手牌与 Gameplay 一致"), F.ViewModel->HandCards.Num(), Deck->GetHandCount());
	TestEqual(TEXT("并行播放标记已清空"), Controller->GetG6VisuallyPresentedRecordCountForTesting(), 0);
	TestFalse(TEXT("无结算故障"), F.Battle->GetActionQueueForTesting()->IsResolutionFaulted());
	Controller->Shutdown();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DDrawBoundariesTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.DrawBoundaries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DDrawBoundariesTest::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FFixture F(ECardTargetType::Self);
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
		TArray<UCardData*> Cards{Exhaust};
		if (Mode == 0) for (int32 I = 0; I < 13; ++I) Cards.Add(Exhaust);
		if (Mode == 2) Cards.Append({Defend, Defend, Defend});
		if (!Prepare(*this, F, Cards)) return false;
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		if (Mode == 2)
		{
			Deck->TryMoveHandCardToDrawPileTopCommit(Find(F, TEXT("Defend")));
			SeedDrawFuel(F);
		}
		UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
		for (const TCHAR* Id : {TEXT("FeelNoPain"), TEXT("DarkEmbrace")})
		{
			const auto* Effect = Cast<UApplyStatusCardEffect>(LoadCard(TEXT("powers"), Id)->Effects[0]);
			UApplyStatusAction* Apply = NewObject<UApplyStatusAction>(Queue);
			Apply->Initialize(F.Battle, F.Player, F.Player, Effect->StatusDefinition, 3);
			Queue->AddToBack(Apply);
		}
		Queue->StartProcessing(); F.FlushReady();
		if (!Play(*this, F, Find(F, TEXT("SeeingRed")))) return false;
		TestEqual(TEXT("边界条件下能力仍获得一次格挡"), F.Player->Block, 3);
		TestEqual(TEXT("手牌满、空牌库、跨洗牌的实际抽牌量"), Deck->GetHandCount(), Mode == 0 ? 10 : Mode == 1 ? 0 : 3);
		TestEqual(TEXT("满手牌留下未抽的牌；空牌库正确结束"), Deck->GetDrawCount(), Mode == 0 ? 3 : 0);
		TestEqual(TEXT("仅原卡消耗"), Deck->GetExhaustCount(), 1);
		TestEqual(TEXT("洗牌 continuation 已清空弃牌堆"), Deck->GetDiscardCount(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DRelicTailTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.RelicTailAfterPowerContinuation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DRelicTailTest::RunTest(const FString&)
{
	FFixture F(ECardTargetType::Self);
	for (const TCHAR* Id : {TEXT("Sundial"), TEXT("Abacus")})
	{
		URelicData* Relic = LoadObject<URelicData>(nullptr, *FString::Printf(
			TEXT("/Game/SlayTheSpireDemo/Data/Relics/DA_Relic_%s.DA_Relic_%s"), Id, Id));
		if (!TestNotNull(TEXT("生产遗物加载"), Relic)) return false;
		F.Battle->DebugStartingRelics.Add(Relic);
	}
	UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
	if (!Prepare(*this, F, {LoadCard(TEXT("powers"), TEXT("FeelNoPain")), LoadCard(TEXT("powers"), TEXT("DarkEmbrace")),
		LoadCard(TEXT("Skills"), TEXT("BurningPact")), Defend, Defend, Defend, Defend}, true)) return false;
	UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
	UCardInstance* Chosen = Find(F, TEXT("Defend"));
	const auto Hand = Deck->GetHandCards();
	for (UCardInstance* Card : Hand) if (Card->GetCardId() == TEXT("Defend") && Card != Chosen) Deck->TryDiscardCardCommit(Card);
	UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
	URelicInstance* Sundial = nullptr;
	for (URelicInstance* Relic : F.Battle->GetPlayerRelicContainer()->GetRelics())
		if (Relic->GetDefinition()->RelicId == TEXT("Sundial")) Sundial = Relic;
	if (!TestNotNull(TEXT("日晷运行实例"), Sundial)) return false;
	// 把计数器准备到阈值前；被测第三次推进来自能力抽牌引起的真实洗牌。
	for (int32 I = 0; I < 2; ++I)
	{
		UGainEnergyAction* Reward = NewObject<UGainEnergyAction>(Queue); Reward->Initialize(F.Battle, 2);
		UAdvanceRelicCounterAction* Count = NewObject<UAdvanceRelicCounterAction>(Queue);
		if (!Count->Initialize(Sundial, 3, {Reward})) return false;
		Queue->AddToBack(Count);
	}
	Queue->StartProcessing(); F.FlushReady();
	if (!Play(*this, F, Find(F, TEXT("FeelNoPain"))) || !Play(*this, F, Find(F, TEXT("DarkEmbrace")))) return false;
	FRecords Records(F.Battle);
	UCardInstance* Consumer = Find(F, TEXT("BurningPact"));
	TestTrue(TEXT("Burning Pact 开始"), F.Battle->RequestPlayCard(Consumer, F.Player).IsAcceptedForResolution());
	F.FlushReady();
	FPendingCardSelectionReadView Choice;
	if (!TestTrue(TEXT("消耗选择请求"), BattleSelectionRequest::TryBuildPendingCardSelectionReadView(F.Battle, Choice))) return false;
	TestTrue(TEXT("提交消耗"), BattleSelectionRequest::SubmitPendingCardSelection(F.Battle, Choice.RequestIdentity, {Chosen->GetRuntimeId()}));
	F.FlushReady();
	TestEqual(TEXT("能力与算盘分别获得 3、6 格挡"), F.Player->Block, 9);
	TestEqual(TEXT("日晷到阈值后归零"), Sundial->GetCounter(), 0);
	TestEqual(TEXT("能力抽牌及卡牌后续抽牌完成"), Records.Items.FilterByPredicate(IsDraw).Num(), 3);
	const int32 Destination = Records.Items.IndexOfByPredicate([&](const auto& R) { return R.Type == EBattlePresentationRecordType::CardZoneChanged
		&& R.CardZoneChanged.Card.RuntimeId == Consumer->GetRuntimeId() && R.CardZoneChanged.ToZone == ECardZone::DiscardPile; });
	const int32 EnergyReward = Records.Items.IndexOfByPredicate([](const auto& R) { return R.Type == EBattlePresentationRecordType::EnergyChanged && R.EnergyChanged.Delta == 2; });
	const int32 BlockReward = Records.Items.IndexOfByPredicate([](const auto& R) { return R.Type == EBattlePresentationRecordType::BlockChanged && R.BlockChanged.BlockDelta == 6; });
	TestTrue(TEXT("完整卡牌离场后才执行两件遗物收益"), Destination >= 0 && EnergyReward > Destination && BlockReward > Destination);
	for (int32 I = 0; I < Records.Items.Num(); ++I) if (IsDraw(Records.Items[I])) TestTrue(TEXT("全部抽牌先于卡牌离场"), I < Destination);
	const int32 PreviousCount = Records.Items.Num();
	if (!Play(*this, F, Deck->GetHandCards()[0])) return false;
	TestTrue(TEXT("下一张牌在遗物收益之后执行"), Records.Items.Num() > PreviousCount && EnergyReward < PreviousCount && BlockReward < PreviousCount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DG9RecoveryTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Integration.G9QueuedPowersAndRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DG9RecoveryTest::RunTest(const FString&)
{
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		FFixture F(ECardTargetType::Self, 0, 0);
		UCardData* Defend = LoadCard(TEXT("Skills"), TEXT("Defend"));
		UCardData* Exhaust = LoadCard(TEXT("Skills"), TEXT("SeeingRed"));
		if (!Prepare(*this, F, {LoadCard(TEXT("powers"), TEXT("FeelNoPain")), LoadCard(TEXT("powers"), TEXT("DarkEmbrace")),
			Exhaust, Exhaust, Defend, Defend}, true)) return false;
		SeedDrawFuel(F);
		if (!Play(*this, F, Find(F, TEXT("FeelNoPain"))) || !Play(*this, F, Find(F, TEXT("DarkEmbrace")))) return false;
		F.InitializeViewModel();
		UPhase6UIA2APlaybackWidget* Widget = NewObject<UPhase6UIA2APlaybackWidget>(F.World);
		UBattlePresentationController* Controller = NewObject<UBattlePresentationController>(F.World);
		Widget->SetViewModel(F.ViewModel); Widget->SetPresentationController(Controller);
		Controller->Initialize(F.Battle, F.ViewModel, Widget);
		Widget->SetBufferedPlayerInputEnabled(true);
		auto Drain = [&]()
		{
			for (int32 Step = 0; Step < 8; ++Step)
			{
				F.FlushReady();
				for (int32 Record = 0; Record < 32 && Controller->IsWaitingForCompletionForTesting(); ++Record)
					Controller->NotifyPresentationFinished(Controller->GetActivePlaybackTokenForTesting());
				FTSTicker::GetCoreTicker().Tick(0.0f);
			}
		};
		FRecords Records(F.Battle);
		TestTrue(TEXT("第一张牌开始结算"), F.Battle->RequestPlayCard(Find(F, TEXT("SeeingRed")), F.Player).IsAcceptedForResolution());
		F.FlushReady();
		TestTrue(TEXT("能力历史正在播放"), Controller->IsWaitingForCompletionForTesting());
		const auto OldToken = Controller->GetActivePlaybackTokenForTesting();
		UCardInstance* Second = Find(F, TEXT("SeeingRed"));
		TestTrue(TEXT("播放期间可确认第二张牌"), Widget->SelectCard(Second->GetRuntimeId()));
		TestTrue(TEXT("完整捕获自身目标"), Widget->SelectTarget(1));
		TestFalse(TEXT("重复确认不增加请求"), Widget->ConfirmSelectedCard());
		if (Mode == 0)
		{
			TestTrue(TEXT("结束回合排在已确认卡牌后"), Widget->EndTurn());
			TestFalse(TEXT("重复结束回合被拒绝"), Widget->EndTurn());
		}
		else
		{
			if (Mode == 1) Widget->SkipPresentation();
			else Controller->ReconcileActiveEnvelopeToFinalSnapshotForTesting();
			Controller->NotifyPresentationFinished(OldToken);
			Drain();
			TestEqual(TEXT("Skip／恢复清除尚未执行的请求"), Widget->GetBufferedPlayerInputShadowForTesting().GetConfirmedPlayCount(), 0);
			TestEqual(TEXT("旧回调不重复消耗"), F.Battle->GetDeckRuntimeForTesting()->GetExhaustCount(), 1);
			TestEqual(TEXT("旧回调不重复收益"), F.Player->Block, 3);
			TestTrue(TEXT("恢复后可重新选牌"), Widget->SelectCard(Second->GetRuntimeId()));
			TestTrue(TEXT("恢复后正常出牌"), Widget->SelectTarget(1));
		}
		Drain();
		TestEqual(TEXT("两张牌各消耗一次"), F.Battle->GetDeckRuntimeForTesting()->GetExhaustCount(), 2);
		TestEqual(TEXT("两条能力格挡记录"), Records.Items.FilterByPredicate([](const auto& R) {
			return R.Type == EBattlePresentationRecordType::BlockChanged && R.BlockChanged.BlockDelta == 3; }).Num(), 2);
		TestEqual(TEXT("出牌请求和顺序记录恰好两次"), Records.Items.FilterByPredicate([](const auto& R) { return R.Type == EBattlePresentationRecordType::CardPlayed; }).Num(), 2);
		FPlayerTurnAuthorityToken Turn; F.Battle->TryGetCurrentPlayerTurnAuthorityToken(Turn);
		TestEqual(TEXT("结束回合仅在请求后推进一次"), Turn.PlayerTurnSerial, uint64(Mode == 0 ? 2 : 1));
		TestFalse(TEXT("无残留播放"), Controller->IsWaitingForCompletionForTesting());
		TestFalse(TEXT("输入锁解除"), F.ViewModel->bInputLocked);
		TestEqual(TEXT("无残留确认请求"), Widget->GetBufferedPlayerInputShadowForTesting().GetConfirmedPlayCount(), 0);
		TestFalse(TEXT("无残留结束回合请求"), Widget->HasAcceptedBufferedEndTurn());
		Controller->Shutdown();
	}
	return true;
}

#endif
