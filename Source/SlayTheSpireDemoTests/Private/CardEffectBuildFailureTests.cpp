#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Actions/UpgradeCardAction.h"
#include "Cards/Effects/ApplyStatusCardEffect.h"
#include "Cards/Effects/DamageCardEffect.h"
#include "Cards/Effects/DrawCardEffect.h"
#include "Cards/Effects/GainEnergyCardEffect.h"
#include "Cards/Effects/SelectExhaustHandCardEffect.h"
#include "Cards/Effects/SelectHandCardToDrawPileTopEffect.h"
#include "Presentation/PresentationTypes.h"
#include "Selection/SelectionResolver.h"
#include "Phase6UIA1TestFixture.h"

namespace CardEffectBuildFailureTest
{
	using Phase6UIA1Test::FHUDTestFixture;

	UCardEffect* MakeInvalidEffect(UCardData* Card, int32 Case)
	{
		switch (Case)
		{
		case 0:
		{
			UDamageCardEffect* Effect = NewObject<UDamageCardEffect>(Card);
			Effect->BaseAmount = Effect->UpgradedAmount = -1;
			return Effect;
		}
		case 1:
		{
			UDrawCardEffect* Effect = NewObject<UDrawCardEffect>(Card);
			Effect->DrawCount = Effect->UpgradedDrawCount = -1;
			return Effect;
		}
		case 2:
		{
			UGainBlockCardEffect* Effect = NewObject<UGainBlockCardEffect>(Card);
			Effect->BaseAmount = Effect->UpgradedAmount = -1;
			return Effect;
		}
		case 3:
			// The missing StatusDefinition is a required dependency failure.
			return NewObject<UApplyStatusCardEffect>(Card);
		case 4:
		{
			UGainEnergyCardEffect* Effect = NewObject<UGainEnergyCardEffect>(Card);
			Effect->BaseAmount = Effect->UpgradedAmount = -1;
			return Effect;
		}
		case 5:
		{
			USelectExhaustHandCardEffect* Effect = NewObject<USelectExhaustHandCardEffect>(Card);
			Effect->BaseSelectionCount = Effect->UpgradedSelectionCount = -1;
			return Effect;
		}
		case 6:
		{
			USelectHandCardToDrawPileTopEffect* Effect = NewObject<USelectHandCardToDrawPileTopEffect>(Card);
			Effect->BaseSelectionCount = Effect->UpgradedSelectionCount = -1;
			return Effect;
		}
		default:
		{
			USelectExhaustHandCardEffect* Effect = NewObject<USelectExhaustHandCardEffect>(Card);
			Effect->BaseSelectionMode = Effect->UpgradedSelectionMode = static_cast<ESelectExhaustSelectionMode>(255);
			return Effect;
		}
		}
	}

	UCardInstance* StartWithCard(FHUDTestFixture& Fixture, UCardData* Definition, bool bUpgraded)
	{
		UCardData* Other = Phase6UIA1Test::CreateCard(Fixture.World, TEXT("BuildControl"), ECardTargetType::Self, 0);
		Fixture.Battle->DebugStartingDeck = {Other, Definition, Other};
		Fixture.Battle->OpeningHandDrawCount = 3;
		Fixture.Battle->StartBattle();
		Fixture.FlushReady();
		for (const TObjectPtr<UCardInstance>& Card : Fixture.Battle->GetDeckRuntimeForTesting()->GetHandCards())
		{
			if (Card->GetDefinition() == Definition)
			{
				if (bUpgraded)
				{
					UBattleActionQueue* Queue = Fixture.Battle->GetActionQueueForTesting();
					UUpgradeCardAction* Upgrade = NewObject<UUpgradeCardAction>(Queue);
					Upgrade->Initialize(Card.Get());
					Queue->AddToBack(Upgrade);
					Queue->StartProcessing();
					Fixture.FlushReady();
				}
				return Card.Get();
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardBuildFailurePreservesCardTest,
	"SlayTheSpireDemo.Cards.BuildFailure.RejectsWholeCardBeforeCommit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCardBuildFailurePreservesCardTest::RunTest(const FString& Parameters)
{
	using namespace CardEffectBuildFailureTest;
	AddExpectedError(TEXT("\\[CardEffect\\]"), EAutomationExpectedErrorFlags::Contains, 16);
	AddExpectedError(TEXT("Effect\\[1\\]"), EAutomationExpectedErrorFlags::Contains, 16);
	for (const bool bUpgraded : {false, true})
	{
		for (int32 Case = 0; Case < 8; ++Case)
		{
			TArray<FPresentationRecord> Records;
			FHUDTestFixture Fixture(ECardTargetType::Self);
			UCardData* Definition = Phase6UIA1Test::CreateCard(
				Fixture.World, TEXT("RejectedBuild"), ECardTargetType::Self, 1, 5);
			Definition->UpgradedCost = 1;
			Definition->Effects.Add(MakeInvalidEffect(Definition, Case));
			UGainEnergyCardEffect* LaterEffect = NewObject<UGainEnergyCardEffect>(Definition);
			LaterEffect->BaseAmount = LaterEffect->UpgradedAmount = 3;
			Definition->Effects.Add(LaterEffect);
			UCardInstance* Played = StartWithCard(Fixture, Definition, bUpgraded);
			if (!TestNotNull(TEXT("待出牌实例存在"), Played)) return false;
			UDeckRuntime* Deck = Fixture.Battle->GetDeckRuntimeForTesting();
			UBattleActionQueue* Queue = Fixture.Battle->GetActionQueueForTesting();
			const TArray<TObjectPtr<UCardInstance>> HandBefore = Deck->GetHandCards();
			const int32 EnergyBefore = Fixture.Battle->Energy;
			const int32 HPBefore = Fixture.Player->HP;
			Fixture.Battle->OnPresentationResolutionReady.AddLambda(
				[&Records](const FPresentationResolutionEnvelope& Envelope) { Records.Append(Envelope.Records); });

			TestTrue(TEXT("请求进入实际出牌结算"), Fixture.Battle->RequestPlayCard(Played, Fixture.Player).IsAcceptedForResolution());
			Fixture.FlushReady();
			TestEqual(TEXT("构建失败不扣费或发放能量"), Fixture.Battle->Energy, EnergyBefore);
			TestTrue(TEXT("保留精确手牌身份及顺序"), Deck->GetHandCards() == HandBefore);
			TestEqual(TEXT("没有进入出牌区"), Deck->GetPlayAreaCount(), 0);
			TestEqual(TEXT("没有进入弃牌堆"), Deck->GetDiscardCount(), 0);
			TestEqual(TEXT("没有消耗卡牌"), Deck->GetExhaustCount(), 0);
			TestEqual(TEXT("前置格挡效果未执行"), Fixture.Player->Block, 0);
			TestEqual(TEXT("生命值未变化"), Fixture.Player->HP, HPBefore);
			TestEqual(TEXT("无已提交的出牌或收益记录"), Records.Num(), 0);
			TestEqual(TEXT("无半批动作残留"), Queue->GetPendingCount(), 0);
			TestFalse(TEXT("队列完成本次请求"), Queue->IsBusy());
			TestFalse(TEXT("配置失败不变成队列故障"), Queue->IsResolutionFaulted());
			TestFalse(TEXT("没有开启选择"), Fixture.Battle->GetSelectionResolver()->HasPendingSelection());

			UCardInstance* Other = HandBefore[0] == Played ? HandBefore[1].Get() : HandBefore[0].Get();
			TestTrue(TEXT("失败后仍可正常出其他牌"), Fixture.Battle->RequestPlayCard(Other, Fixture.Player).IsAcceptedForResolution());
			Fixture.FlushReady();
			TestTrue(TEXT("后续正常牌完成清理"), Deck->GetDiscardCards().Contains(Other));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardBuildNoOpContinuesTest,
	"SlayTheSpireDemo.Cards.BuildFailure.LegalNoOpContinues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCardBuildNoOpContinuesTest::RunTest(const FString& Parameters)
{
	using namespace CardEffectBuildFailureTest;
	for (const bool bUpgraded : {false, true})
	{
		FHUDTestFixture Fixture(ECardTargetType::Self);
		UCardData* Definition = Phase6UIA1Test::CreateCard(Fixture.World, TEXT("LegalNoOp"), ECardTargetType::Self, 1);
		Definition->UpgradedCost = 1;
		UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(Definition);
		Draw->DrawCount = Draw->UpgradedDrawCount = 0;
		UGainEnergyCardEffect* Energy = NewObject<UGainEnergyCardEffect>(Definition);
		Energy->BaseAmount = Energy->UpgradedAmount = 0;
		USelectExhaustHandCardEffect* Exhaust = NewObject<USelectExhaustHandCardEffect>(Definition);
		Exhaust->BaseSelectionCount = Exhaust->UpgradedSelectionCount = 0;
		USelectHandCardToDrawPileTopEffect* Top = NewObject<USelectHandCardToDrawPileTopEffect>(Definition);
		Top->BaseSelectionCount = Top->UpgradedSelectionCount = 0;
		UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(Definition);
		Block->BaseAmount = 4;
		Block->UpgradedAmount = 6;
		Definition->Effects = {Draw, Energy, Exhaust, Top, Block};
		UCardInstance* Played = StartWithCard(Fixture, Definition, bUpgraded);
		if (!TestNotNull(TEXT("合法空操作卡牌存在"), Played)) return false;
		const int32 EnergyBefore = Fixture.Battle->Energy;
		TestTrue(TEXT("合法空操作不阻止出牌"), Fixture.Battle->RequestPlayCard(Played, Fixture.Player).IsAcceptedForResolution());
		Fixture.FlushReady();
		UDeckRuntime* Deck = Fixture.Battle->GetDeckRuntimeForTesting();
		TestEqual(TEXT("正常支付一次费用"), Fixture.Battle->Energy, EnergyBefore - 1);
		TestEqual(TEXT("后续格挡按基础或升级配置执行"), Fixture.Player->Block, bUpgraded ? 6 : 4);
		TestEqual(TEXT("零数量效果不改变其他手牌"), Deck->GetHandCount(), 2);
		TestEqual(TEXT("零数量选择不消耗卡牌"), Deck->GetExhaustCount(), 0);
		TestTrue(TEXT("本牌完成正常清理"), Deck->GetDiscardCards().Contains(Played));
		TestFalse(TEXT("没有等待无意义的选择"), Fixture.Battle->GetSelectionResolver()->HasPendingSelection());
		TestFalse(TEXT("队列没有故障"), Fixture.Battle->GetActionQueueForTesting()->IsResolutionFaulted());
	}
	return true;
}

#endif
