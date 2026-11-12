#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Actions/ApplyStatusAction.h"
#include "Actions/BattleActionQueue.h"
#include "Battle/BattleTextResolver.h"
#include "Battle/BattleTextTypes.h"
#include "Cards/CardEffectReactionContext.h"
#include "Cards/CardPlayContext.h"
#include "Cards/Effects/DamageCardEffect.h"
#include "Cards/Effects/DrawCardEffect.h"
#include "Cards/Effects/GainBlockCardEffect.h"
#include "Events/BattleEventDispatcher.h"
#include "Modifiers/Block/BlockFlatAddModifier.h"
#include "Presentation/BattlePresentationRecorder.h"
#include "Status/StatusContainer.h"
#include "Status/StatusData.h"
#include "Phase6ATestTypes.h"
#include "Phase6UIA1TestFixture.h"

namespace Wave1DEffects
{
	using Phase6UIA1Test::FHUDTestFixture;

	UDeckRuntime* MakeDeck(UObject* Outer, int32 Count)
	{
		UCardData* Card = Phase6UIA1Test::CreateCard(Outer, TEXT("Wave1DDrawn"), ECardTargetType::Self, 0, 5);
		TArray<TObjectPtr<UCardData>> Definitions;
		Definitions.Init(Card, Count);
		UDeckRuntime* Deck = NewObject<UDeckRuntime>(Outer);
		Deck->InitializeFromDefinitions(Definitions, 1337);
		return Deck;
	}

	FCardEffectReactionContext MakeContext(const FHUDTestFixture& Fixture, UDeckRuntime* Deck, UBattleActionQueue* Queue, int32 Amount)
	{
		FCardEffectReactionContext Context;
		Context.ActionOuter = Queue;
		Context.Source = Fixture.Player;
		Context.Target = Fixture.Player;
		Context.Deck = Deck;
		Fixture.Battle->TryBuildEventDispatchContext(Context.EventDispatcher, Context.EventCombatants);
		Context.SourcePresentationId = Fixture.Player->PresentationId;
		Context.TargetPresentationId = Fixture.Player->PresentationId;
		Context.FrozenStatusAmount = Amount;
		return Context;
	}

	FCardPlayContext MakePlayContext(const FCardEffectReactionContext& Inputs, UCardInstance* Card = nullptr)
	{
		FCardPlayContext Context;
		Context.Card = Card;
		Context.ActionOuter = Inputs.ActionOuter;
		Context.Source = Inputs.Source;
		Context.Target = Inputs.Target;
		Context.Deck = Inputs.Deck;
		Context.EventDispatcher = Inputs.EventDispatcher;
		Context.EventCombatants = Inputs.EventCombatants;
		Context.PresentationRecordWriter = Inputs.PresentationRecordWriter;
		Context.SourcePresentationId = Inputs.SourcePresentationId;
		Context.TargetPresentationId = Inputs.TargetPresentationId;
		return Context;
	}

	bool Run(FAutomationTestBase& Test, UBattleActionQueue* Queue, const TArray<UBattleAction*>& Actions)
	{
		if (!Test.TestTrue(TEXT("Batch inserts"), Queue->AddBatchToBackPreserveOrder(Actions))) return false;
		if (!Test.TestTrue(TEXT("Queue processes"), Queue->StartProcessing())) return false;
		Test.TestFalse(TEXT("Queue is idle"), Queue->IsBusy());
		return Test.TestFalse(TEXT("Queue has no Gameplay fault"), Queue->IsResolutionFaulted());
	}

	UApplyStatusAction* MakeBlockBonus(const FHUDTestFixture& Fixture, UBattleActionQueue* Queue, ACombatant* Target, int32 Amount)
	{
		UStatusData* Definition = NewObject<UStatusData>(Fixture.World);
		Definition->StatusId = TEXT("Wave1DBlockBonus");
		Definition->BlockModifiers.Add(NewObject<UBlockFlatAddModifier>(Definition));
		UApplyStatusAction* Apply = NewObject<UApplyStatusAction>(Queue);
		Apply->Initialize(Fixture.Battle, Target, Target, Definition, Amount);
		return Apply;
	}

	bool Seal(FAutomationTestBase& Test, UBattlePresentationRecorder* Recorder, FPresentationResolutionEnvelope& Envelope)
	{
		FPresentationStateSnapshot Snapshot;
		Snapshot.BattleId = Recorder->GetBattleId();
		Snapshot.StateRevision = 1;
		return Test.TestTrue(TEXT("Recorded result seals"), Recorder->SealResolution(Snapshot, Envelope));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DCardAndReactionParityTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.CardAndReactionParity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DCardAndReactionParityTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	for (const bool bUpgraded : {false, true})
	{
		for (const bool bReaction : {false, true})
		{
			FHUDTestFixture Fixture(ECardTargetType::Self);
			if (!TestNotNull(TEXT("Battle"), Fixture.Battle)) return false;
			UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(Fixture.World);
			UDeckRuntime* Deck = MakeDeck(Fixture.World, 6);
			UCardData* Definition = Phase6UIA1Test::CreateCard(Fixture.World, TEXT("Wave1DParity"), ECardTargetType::Self, 0);
			UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(Definition);
			Draw->DrawCount = 1;
			Draw->UpgradedDrawCount = 3;
			UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(Definition);
			Block->BaseAmount = 2;
			Block->UpgradedAmount = 6;
			Block->ReactionBlockPerStack = 2;
			Definition->Effects = {Draw, Block};
			UCardInstance* Card = NewObject<UCardInstance>(Fixture.World);
			Card->Initialize(Definition, 100, bUpgraded);
			const int32 ExpectedDraw = bUpgraded ? 3 : 1;
			const int32 ExpectedBlock = bUpgraded ? 6 : 2;
			const FCardEffectReactionContext Reaction = MakeContext(Fixture, Deck, Queue, ExpectedDraw);
			const FCardPlayContext Play = MakePlayContext(Reaction, Card);
			TArray<UBattleAction*> Actions;
			for (const TObjectPtr<UCardEffect>& Effect : Definition->Effects)
			{
				if (bReaction)
				{
					if (!TestTrue(TEXT("Reaction builds"), Effect->BuildReactionActions(Reaction, Actions))) return false;
				}
				else Effect->BuildActions(Play, Actions);
			}
			TestEqual(TEXT("Both entries build two Actions"), Actions.Num(), 2);
			TestEqual(TEXT("Build does not enqueue"), Queue->GetPendingCount(), 0);
			TestEqual(TEXT("Build does not draw"), Deck->GetHandCount(), 0);
			TestEqual(TEXT("Build does not grant Block"), Fixture.Player->Block, 0);
			TestEqual(TEXT("Chinese card face retains base/upgrade values"),
				FBattleTextResolver::ResolveCardDescription(Card, Fixture.Player).ToString(),
				FString::Printf(TEXT("抽 %d 张牌。\n获得 %d 点格挡。"), ExpectedDraw, ExpectedBlock));
			FCardEffectPreviewContext Preview{Card, Fixture.Player, Fixture.Player};
			TArray<FImmediatePreviewOperation> Operations;
			Block->BuildImmediatePreviewOperations(Preview, 1, Operations);
			if (!TestEqual(TEXT("One Block preview"), Operations.Num(), 1)) return false;
			TestEqual(TEXT("Preview still uses card upgrade"), Operations[0].ResolvedAmount, ExpectedBlock);
			TestEqual(TEXT("Preview preserves effect identity"), Operations[0].EffectIndex, 1);
			if (!Run(*this, Queue, Actions)) return false;
			TestEqual(TEXT("Correct draw result without Presentation"), Deck->GetHandCount(), ExpectedDraw);
			TestEqual(TEXT("Correct Block result without Presentation"), Fixture.Player->Block, ExpectedBlock);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DSharedDefinitionSnapshotTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.SharedDefinitionSnapshot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DSharedDefinitionSnapshotTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	FHUDTestFixture A(ECardTargetType::Self), B(ECardTargetType::Self);
	if (!TestNotNull(TEXT("Battle A"), A.Battle) || !TestNotNull(TEXT("Battle B"), B.Battle)) return false;
	UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(A.World);
	UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(A.World);
	Block->ReactionBlockPerStack = 2;
	UBattleActionQueue* QueueA = NewObject<UBattleActionQueue>(A.World);
	UBattleActionQueue* QueueB = NewObject<UBattleActionQueue>(B.World);
	UDeckRuntime* DeckA = MakeDeck(A.World, 5);
	UDeckRuntime* DeckB = MakeDeck(B.World, 5);
	FCardEffectReactionContext ContextA = MakeContext(A, DeckA, QueueA, 1);
	FCardEffectReactionContext ContextB = MakeContext(B, DeckB, QueueB, 3);
	TArray<UBattleAction*> ActionsA, ActionsB;
	if (!TestTrue(TEXT("A Draw"), Draw->BuildReactionActions(ContextA, ActionsA))
		|| !TestTrue(TEXT("B Draw"), Draw->BuildReactionActions(ContextB, ActionsB))
		|| !TestTrue(TEXT("B Block"), Block->BuildReactionActions(ContextB, ActionsB))
		|| !TestTrue(TEXT("A Block"), Block->BuildReactionActions(ContextA, ActionsA))) return false;
	ContextA.FrozenStatusAmount = 99;
	ContextB.FrozenStatusAmount = 99;
	// The bonus commits after construction, before the captured Block executes.
	ActionsA.Insert(MakeBlockBonus(A, QueueA, A.Player, 4), 0);
	if (!Run(*this, QueueB, ActionsB) || !Run(*this, QueueA, ActionsA)) return false;
	TestEqual(TEXT("A retains its frozen count"), DeckA->GetHandCount(), 1);
	TestEqual(TEXT("B retains its independent count"), DeckB->GetHandCount(), 3);
	TestEqual(TEXT("A uses frozen base 2 plus live bonus 4"), A.Player->Block, 6);
	TestEqual(TEXT("B uses frozen base 6 with no A bonus"), B.Player->Block, 6);
	TestEqual(TEXT("Shared Draw base unchanged"), Draw->DrawCount, 1);
	TestEqual(TEXT("Shared Draw upgrade unchanged"), Draw->UpgradedDrawCount, 1);
	TestEqual(TEXT("Shared reaction draw unchanged"), Draw->ReactionDrawCountPerStack, 1);
	TestEqual(TEXT("Shared Block base unchanged"), Block->BaseAmount, 5);
	TestEqual(TEXT("Shared Block upgrade unchanged"), Block->UpgradedAmount, 5);
	TestEqual(TEXT("Shared reaction Block unchanged"), Block->ReactionBlockPerStack, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DDrawContextAndContinuationTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.DrawContextAndContinuation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DDrawContextAndContinuationTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	for (const bool bReaction : {false, true})
	{
		FHUDTestFixture Fixture(ECardTargetType::Self);
		if (!TestNotNull(TEXT("Battle"), Fixture.Battle)) return false;
		// World Outer makes a lost explicit event context fail, rather than use Battle fallback.
		UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(Fixture.World);
		UDeckRuntime* Deck = MakeDeck(Fixture.World, 3);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			UCardInstance* Card = nullptr;
			if (!TestTrue(TEXT("Seed discard"), Deck->TryDrawTopCardCommit(Card).bCommitted)
				|| !TestTrue(TEXT("Discard commits"), Deck->TryDiscardCardCommit(Card).bCommitted)) return false;
		}
		if (!Run(*this, Queue, {MakeBlockBonus(Fixture, Queue, Fixture.Player, 2)})) return false;
		UPhase6ATestExecutionRecorder* Included = NewObject<UPhase6ATestExecutionRecorder>(Fixture.World);
		UPhase6ATestExecutionRecorder* Excluded = NewObject<UPhase6ATestExecutionRecorder>(Fixture.World);
		for (ACombatant* Owner : {Fixture.Player, Fixture.Enemy})
		{
			UStatusData* Status = NewObject<UStatusData>(Fixture.World);
			Status->StatusId = TEXT("Wave1DShuffleProbe");
			UPhase6ATestRecordTrigger* Trigger = NewObject<UPhase6ATestRecordTrigger>(Status);
			Trigger->InitializeForDeckShuffled(Owner == Fixture.Enemy ? Included : Excluded, Deck);
			Status->Triggers.Add(Trigger);
			bool bCreated = false;
			if (!TestNotNull(TEXT("Install event probe"), Owner->GetStatusContainer()->ApplyStatus(
				Status, 1, Fixture.Battle->AllocateRuntimeSequence(), bCreated))) return false;
		}
		FCardEffectReactionContext Context = MakeContext(Fixture, Deck, Queue, 3);
		Context.EventDispatcher = NewObject<UBattleEventDispatcher>(Fixture.World);
		Context.EventCombatants = {Fixture.Enemy};
		UBattlePresentationRecorder* Recorder = NewObject<UBattlePresentationRecorder>(Fixture.World);
		Recorder->ResetForBattle(41);
		if (!TestTrue(TEXT("Begin draw recording"), Recorder->BeginResolution(
			EPresentationResolutionOrigin::System, Context.PresentationRecordWriter))) return false;
		UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(Fixture.World);
		Draw->DrawCount = 3;
		TArray<UBattleAction*> Actions;
		if (bReaction)
		{
			if (!TestTrue(TEXT("Reaction draw builds"), Draw->BuildReactionActions(Context, Actions))) return false;
		}
		else Draw->BuildActions(MakePlayContext(Context), Actions);
		if (!Run(*this, Queue, Actions)) return false;
		TestEqual(TEXT("Correct Deck drawn across shuffle"), Deck->GetHandCount(), 3);
		TestEqual(TEXT("Battle's other Deck untouched"), Fixture.Battle->GetDeckRuntimeForTesting()->GetHandCount(), 1);
		TestEqual(TEXT("Exactly the explicit combatant receives shuffle"), Included->GetValues().Num(), 1);
		if (Included->GetValues().Num() == 1) TestEqual(TEXT("Shuffle reaction precedes Remaining draws"), Included->GetValues()[0], 2);
		TestEqual(TEXT("Excluded combatant receives nothing"), Excluded->GetValues().Num(), 0);
		FPresentationResolutionEnvelope Envelope;
		if (!Seal(*this, Recorder, Envelope) || !TestEqual(TEXT("Three draws and one shuffle recorded"), Envelope.Records.Num(), 4)) return false;
		TestTrue(TEXT("Available card draws first"), Envelope.Records[0].Type == EBattlePresentationRecordType::CardZoneChanged);
		TestTrue(TEXT("Shuffle occurs before remaining draws"), Envelope.Records[1].Type == EBattlePresentationRecordType::DeckShuffled);
		for (const int32 Index : {0, 2, 3})
		{
			TestTrue(TEXT("Draw continuation keeps writer"), Envelope.Records[Index].Type == EBattlePresentationRecordType::CardZoneChanged);
			TestEqual(TEXT("Draw continuation keeps source for frozen card face"),
				Envelope.Records[Index].CardZoneChanged.Card.Description.ToString(), FString(TEXT("获得 7 点格挡。")));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DBlockParticipantsTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.BlockParticipants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DBlockParticipantsTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	for (const bool bReaction : {false, true})
	{
		FHUDTestFixture Fixture(ECardTargetType::Self);
		if (!TestNotNull(TEXT("Battle"), Fixture.Battle)) return false;
		UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(Fixture.World);
		FCardEffectReactionContext Context = MakeContext(Fixture, nullptr, Queue, 3);
		Context.Target = Fixture.Enemy;
		Context.TargetPresentationId = Fixture.Enemy->PresentationId;
		UBattlePresentationRecorder* Recorder = NewObject<UBattlePresentationRecorder>(Fixture.World);
		Recorder->ResetForBattle(42);
		if (!TestTrue(TEXT("Begin Block recording"), Recorder->BeginResolution(
			EPresentationResolutionOrigin::System, Context.PresentationRecordWriter))) return false;
		UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(Fixture.World);
		Block->BaseAmount = 6;
		Block->ReactionBlockPerStack = 2;
		TArray<UBattleAction*> Actions;
		if (bReaction)
		{
			if (!TestTrue(TEXT("Reaction Block builds"), Block->BuildReactionActions(Context, Actions))) return false;
		}
		else Block->BuildActions(MakePlayContext(Context), Actions);
		Actions.Insert(MakeBlockBonus(Fixture, Queue, Fixture.Enemy, 5), 0);
		if (!Run(*this, Queue, Actions)) return false;
		TestEqual(TEXT("Source does not receive target Block"), Fixture.Player->Block, 0);
		TestEqual(TEXT("Target receives frozen 6 and live bonus 5"), Fixture.Enemy->Block, 11);
		FPresentationResolutionEnvelope Envelope;
		if (!Seal(*this, Recorder, Envelope) || !TestEqual(TEXT("One Block record"), Envelope.Records.Num(), 1)) return false;
		TestTrue(TEXT("Record is BlockChanged"), Envelope.Records[0].Type == EBattlePresentationRecordType::BlockChanged);
		TestEqual(TEXT("Frozen source identity"), Envelope.Records[0].BlockChanged.SourcePresentationId, Fixture.Player->PresentationId);
		TestEqual(TEXT("Frozen target identity"), Envelope.Records[0].BlockChanged.TargetPresentationId, Fixture.Enemy->PresentationId);
		TestEqual(TEXT("Recorded actual delta"), Envelope.Records[0].BlockChanged.BlockDelta, 11);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DZeroAndBuildFailuresTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.ZeroAndBuildFailures",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DZeroAndBuildFailuresTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	FHUDTestFixture Fixture(ECardTargetType::Self);
	if (!TestNotNull(TEXT("Battle"), Fixture.Battle)) return false;
	UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(Fixture.World);
	FCardEffectReactionContext Valid = MakeContext(Fixture, MakeDeck(Fixture.World, 2), Queue, 1);
	UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(Fixture.World);
	UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(Fixture.World);
	UDamageCardEffect* Unsupported = NewObject<UDamageCardEffect>(Fixture.World);
	Draw->ReactionDrawCountPerStack = 0;
	Draw->DrawCount = 0;
	Block->ReactionBlockPerStack = 0;
	Block->BaseAmount = 0;
	TArray<UBattleAction*> Actions;
	UBattleAction* Sentinel = NewObject<UPhase6ATestRecordAction>(Queue);
	Actions.Add(Sentinel);
	TestTrue(TEXT("Draw supports reaction"), Draw->SupportsReaction());
	TestTrue(TEXT("Block supports reaction"), Block->SupportsReaction());
	TestTrue(TEXT("Zero draw succeeds"), Draw->BuildReactionActions(Valid, Actions));
	Draw->BuildActions(MakePlayContext(Valid), Actions);
	TestEqual(TEXT("Both zero draws preserve existing output"), Actions.Num(), 1);
	TestTrue(TEXT("Zero Block succeeds"), Block->BuildReactionActions(Valid, Actions));
	Block->BuildActions(MakePlayContext(Valid), Actions);
	TestEqual(TEXT("Both zero Blocks retain pipeline Actions"), Actions.Num(), 3);
	TestFalse(TEXT("Other effects explicitly unsupported"), Unsupported->SupportsReaction());
	TestFalse(TEXT("Unsupported call fails"), Unsupported->BuildReactionActions(Valid, Actions));
	TArray<FText> Errors;
	Draw->ValidateReactionConfiguration(Errors);
	Block->ValidateReactionConfiguration(Errors);
	TestEqual(TEXT("Zero reaction configuration valid"), Errors.Num(), 0);
	Unsupported->ValidateReactionConfiguration(Errors);
	TestEqual(TEXT("Unsupported validation reports an error"), Errors.Num(), 1);

	AddExpectedError(TEXT("[CardEffect]"), EAutomationExpectedErrorFlags::Contains, 15);
	Draw->ReactionDrawCountPerStack = -1;
	Block->ReactionBlockPerStack = -1;
	TestFalse(TEXT("Negative Draw coefficient fails"), Draw->BuildReactionActions(Valid, Actions));
	TestFalse(TEXT("Negative Block coefficient fails"), Block->BuildReactionActions(Valid, Actions));
	Draw->ValidateReactionConfiguration(Errors);
	Block->ValidateReactionConfiguration(Errors);
	TestEqual(TEXT("Both negative configurations report errors"), Errors.Num(), 3);
	Draw->ReactionDrawCountPerStack = 0;
	Block->ReactionBlockPerStack = 0;
	for (int32 Case = 0; Case < 8; ++Case)
	{
		FCardEffectReactionContext Bad = Valid;
		switch (Case)
		{
		case 0: Bad.FrozenStatusAmount = 0; break;
		case 1: Bad.FrozenStatusAmount = -1; break;
		case 2: Bad.ActionOuter = nullptr; break;
		case 3: Bad.Deck = nullptr; break;
		case 4: Bad.Source = nullptr; break;
		case 5: Bad.EventDispatcher = nullptr; break;
		case 6: Bad.EventCombatants.Reset(); break;
		case 7: Bad.EventCombatants.Add(nullptr); break;
		}
		TestFalse(TEXT("Invalid Draw context is failure, even for zero"), Draw->BuildReactionActions(Bad, Actions));
		TestEqual(TEXT("Draw failure preserves output"), Actions.Num(), 3);
	}
	for (int32 Case = 0; Case < 5; ++Case)
	{
		FCardEffectReactionContext Bad = Valid;
		switch (Case)
		{
		case 0: Bad.FrozenStatusAmount = 0; break;
		case 1: Bad.FrozenStatusAmount = -1; break;
		case 2: Bad.ActionOuter = nullptr; break;
		case 3: Bad.Source = nullptr; break;
		case 4: Bad.Target = nullptr; break;
		}
		TestFalse(TEXT("Invalid Block context fails"), Block->BuildReactionActions(Bad, Actions));
		TestEqual(TEXT("Block failure preserves output"), Actions.Num(), 3);
	}
	TestTrue(TEXT("Existing first Action untouched"), Actions[0] == Sentinel);
	TestEqual(TEXT("Builders never enqueue"), Queue->GetPendingCount(), 0);
	Actions.Insert(MakeBlockBonus(Fixture, Queue, Fixture.Player, 2), 0);
	if (!Run(*this, Queue, Actions)) return false;
	TestEqual(TEXT("Two zero-base Blocks each resolve the live plus-two modifier"), Fixture.Player->Block, 4);
	TestEqual(TEXT("Zero draws never draw"), Valid.Deck->GetHandCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DSaturatedReactionValuesTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.SaturatedReactionValues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DSaturatedReactionValuesTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	FHUDTestFixture Fixture(ECardTargetType::Self);
	if (!TestNotNull(TEXT("Battle"), Fixture.Battle)) return false;
	UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(Fixture.World);
	UDeckRuntime* Deck = MakeDeck(Fixture.World, 12);
	FCardEffectReactionContext Context = MakeContext(Fixture, Deck, Queue, MAX_int32);
	UDrawCardEffect* Draw = NewObject<UDrawCardEffect>(Fixture.World);
	UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(Fixture.World);
	Draw->ReactionDrawCountPerStack = MAX_int32;
	Block->ReactionBlockPerStack = MAX_int32;
	TArray<UBattleAction*> Actions;
	if (!TestTrue(TEXT("Large Draw product builds safely"), Draw->BuildReactionActions(Context, Actions))
		|| !TestTrue(TEXT("Large Block product builds safely"), Block->BuildReactionActions(Context, Actions))) return false;
	if (!Run(*this, Queue, Actions)) return false;
	TestEqual(TEXT("Large request respects live Hand capacity"), Deck->GetHandCount(), Deck->GetMaxHandSize());
	TestEqual(TEXT("Block saturates instead of overflowing"), Fixture.Player->Block, MAX_int32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DReactionModifierPolicyTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Effects.ReactionModifierPolicy",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DReactionModifierPolicyTest::RunTest(const FString& Parameters)
{
	using namespace Wave1DEffects;
	FHUDTestFixture F(ECardTargetType::Self);
	UBattleActionQueue* Queue = NewObject<UBattleActionQueue>(F.World);
	const FCardEffectReactionContext Context = MakeContext(F, MakeDeck(F.World, 1), Queue, 3);
	UGainBlockCardEffect* Block = NewObject<UGainBlockCardEffect>(F.World);
	Block->BaseAmount = 3;
	Block->bReactionAffectedByModifiers = false;
	TArray<UBattleAction*> Fixed;
	if (!TestTrue(TEXT("Fixed reaction builds"), Block->BuildReactionActions(Context, Fixed))) return false;
	Block->ReactionBlockPerStack = 0;
	if (!TestTrue(TEXT("Fixed zero reaction builds"), Block->BuildReactionActions(Context, Fixed))) return false;
	TestEqual(TEXT("Fixed zero still builds an Action"), Fixed.Num(), 2);
	// Changing the definition after construction cannot change either pending Action's policy.
	Block->bReactionAffectedByModifiers = true;
	Fixed.Insert(MakeBlockBonus(F, Queue, F.Player, 2), 0);
	if (!Run(*this, Queue, Fixed)) return false;
	TestEqual(TEXT("Fixed positive and zero Block ignore the subsequently applied bonus"), F.Player->Block, 3);

	TArray<UBattleAction*> ModifiedZero;
	if (!TestTrue(TEXT("Default zero reaction builds"), Block->BuildReactionActions(Context, ModifiedZero))) return false;
	if (!Run(*this, Queue, ModifiedZero)) return false;
	TestEqual(TEXT("Default zero still gains the live bonus"), F.Player->Block, 5);

	Block->bReactionAffectedByModifiers = false;
	TArray<UBattleAction*> Ordinary;
	Block->BuildActions(MakePlayContext(Context), Ordinary);
	if (!Run(*this, Queue, Ordinary)) return false;
	TestEqual(TEXT("Reaction policy does not change ordinary card behavior"), F.Player->Block, 10);
	return true;
}

#endif
