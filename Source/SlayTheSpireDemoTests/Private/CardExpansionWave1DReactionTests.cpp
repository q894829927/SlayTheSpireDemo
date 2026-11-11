#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CardExpansionWave1DReactionTestTypes.h"
#include "Phase6UIA1TestFixture.h"
#include "Actions/ExhaustCardAction.h"
#include "Actions/FinishCardPlayAction.h"
#include "Actions/ExecuteStatusReactionAction.h"
#include "Actions/GainBlockAction.h"
#include "Cards/Effects/DrawCardEffect.h"
#include "Cards/Effects/DamageCardEffect.h"
#include "Events/BattleEvent.h"
#include "Events/BattleEventDispatcher.h"
#include "Events/CardExhaustedEffectsTrigger.h"
#include "Modifiers/Block/BlockFlatAddModifier.h"
#include "Status/StatusContainer.h"
#include "Status/StatusData.h"
#include "Status/StatusInstance.h"
#include "Misc/DataValidation.h"
#include "UObject/GarbageCollection.h"
#include "UObject/StrongObjectPtr.h"

namespace Wave1DReaction
{
	using FFixture = Phase6UIA1Test::FHUDTestFixture;

	void Prepare(FFixture& F, int32 Cards = 6, bool bHistory = false)
	{
		UCardData* Card = F.Battle->DebugStartingDeck[0];
		F.Battle->DebugStartingDeck.Init(Card, Cards);
		F.Battle->OpeningHandDrawCount = 1;
		F.Battle->bEnableCommittedPresentationRecording = bHistory;
		F.Battle->StartBattle();
		F.DrainInitialReady();
	}

	UGainBlockCardEffect* Block(UObject* Outer, int32 PerStack = 1)
	{
		UGainBlockCardEffect* Effect = NewObject<UGainBlockCardEffect>(Outer);
		Effect->ReactionBlockPerStack = PerStack;
		return Effect;
	}

	UDrawCardEffect* Draw(UObject* Outer, int32 PerStack = 1)
	{
		UDrawCardEffect* Effect = NewObject<UDrawCardEffect>(Outer);
		Effect->ReactionDrawCountPerStack = PerStack;
		return Effect;
	}

	UStatusInstance* Install(FFixture& F, const TArray<UCardEffect*>& Effects, int32 Amount = 1,
		FName Id = TEXT("Wave1DReaction"))
	{
		UStatusData* Definition = NewObject<UStatusData>(F.World);
		Definition->StatusId = Id;
		Definition->DisplayName = FText::FromString(TEXT("消耗反应"));
		Definition->Description = FText::FromString(TEXT("反应层数 {Amount}。"));
		UCardExhaustedEffectsTrigger* Trigger = NewObject<UCardExhaustedEffectsTrigger>(Definition);
		for (UCardEffect* Effect : Effects) Trigger->Effects.Add(Effect);
		Definition->Triggers.Add(Trigger);
		return F.Player->GetStatusContainer()->ApplyStatusCommit(
			Definition, Amount, F.Battle->AllocateRuntimeSequence()).EffectiveInstance;
	}

	FTriggerContext Context(FFixture& F, UStatusInstance* Status, const FPresentationRecordWriter& Writer = {})
	{
		UBattleEventDispatcher* Dispatcher = nullptr;
		TArray<ACombatant*> Combatants;
		F.Battle->TryBuildEventDispatchContext(Dispatcher, Combatants);
		return FTriggerContext(FTriggerRuntimeSource::FromStatus(Status), F.Battle->GetActionQueueForTesting(),
			F.Battle, Writer, Dispatcher, Combatants);
	}

	FBattleEvent CommitExhaust(FFixture& F)
	{
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		UCardInstance* Card = Deck->GetFirstHandCard();
		return FBattleEvent::MakeCardExhausted(Deck, Card, Deck->TryExhaustHandCardCommit(Card));
	}

	bool Dispatch(FFixture& F, const FBattleEvent& Event, const FPresentationRecordWriter* Writer = nullptr)
	{
		UBattleEventDispatcher* Dispatcher = nullptr;
		TArray<ACombatant*> Combatants;
		F.Battle->TryBuildEventDispatchContext(Dispatcher, Combatants);
		return Dispatcher->Dispatch(Event, F.Battle->GetActionQueueForTesting(), Combatants, nullptr, Writer);
	}

	bool Run(FAutomationTestBase& Test, UBattleActionQueue* Queue)
	{
		Test.TestTrue(TEXT("Queue starts"), Queue->StartProcessing());
		Test.TestFalse(TEXT("Queue idle"), Queue->IsBusy());
		return Test.TestFalse(TEXT("No Gameplay fault"), Queue->IsResolutionFaulted());
	}

	UBattlePresentationRecorder* BeginRecords(UObject* Outer, FPresentationRecordWriter& Writer)
	{
		UBattlePresentationRecorder* Recorder = NewObject<UBattlePresentationRecorder>(Outer);
		Recorder->ResetForBattle(71);
		Recorder->BeginResolution(EPresentationResolutionOrigin::System, Writer);
		return Recorder;
	}

	bool Seal(FAutomationTestBase& Test, UBattlePresentationRecorder* Recorder, FPresentationResolutionEnvelope& Out)
	{
		FPresentationStateSnapshot Snapshot;
		Snapshot.BattleId = 71;
		Snapshot.StateRevision = 1;
		return Test.TestTrue(TEXT("Records seal"), Recorder->SealResolution(Snapshot, Out));
	}
}

using namespace Wave1DReaction;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DCompositionTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.CompositionOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DCompositionTest::RunTest(const FString& Parameters)
{
	for (int32 Mode = 0; Mode < 4; ++Mode)
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F);
		const bool bDraw = Mode != 0, bBlock = Mode != 1;
		TArray<UCardEffect*> Effects;
		if (bBlock) Effects.Add(Block(F.World, 3));
		if (bDraw) Effects.Add(Draw(F.World));
		if (Mode == 3) Effects.Swap(0, 1);
		Install(F, Effects, 2);
		UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		FPresentationRecordWriter Writer;
		UBattlePresentationRecorder* Recorder = BeginRecords(F.World, Writer);
		UBattleEventDispatcher* Dispatcher = nullptr;
		TArray<ACombatant*> Combatants;
		F.Battle->TryBuildEventDispatchContext(Dispatcher, Combatants);
		UExhaustCardAction* Exhaust = NewObject<UExhaustCardAction>(Queue);
		UCardInstance* Card = Deck->GetFirstHandCard();
		Exhaust->Initialize(Deck, Card, F.Player, Dispatcher, Combatants);
		Exhaust->SetPresentationRecordWriter(Writer);
		FSelectionPresentationActionContext Group;
		Group.Group.Kind = EPresentationGroupKind::SelectionDestination;
		TestTrue(TEXT("Allocate Group in the record segment"), Writer.TryAllocatePresentationGroupId(Group.Group.GroupId));
		Group.Group.ExpectedMemberCount = 1;
		Group.CanonicalSelectedRuntimeIds = {Card->GetRuntimeId()};
		FPresentationGroupDeclaration Declaration;
		Declaration.Group = Group.Group;
		Declaration.CanonicalSelectedRuntimeIds = Group.CanonicalSelectedRuntimeIds;
		TestTrue(TEXT("Declare Group before its member"), Writer.TryDeclarePresentationGroup(Declaration));
		Exhaust->SetSelectionPresentationActionContext(Group);
		Queue->AddToBack(Exhaust);
		if (!Run(*this, Queue)) return false;
		TestEqual(TEXT("Frozen per-stack Block"), F.Player->Block, bBlock ? 6 : 0);
		TestEqual(TEXT("Frozen per-stack Draw"), Deck->GetHandCount(), bDraw ? 2 : 0);
		FPresentationResolutionEnvelope Envelope;
		if (!Seal(*this, Recorder, Envelope)
			|| !TestEqual(TEXT("Exact output count"), Envelope.Records.Num(), 1 + (bBlock ? 1 : 0) + (bDraw ? 2 : 0))) return false;
		TestTrue(TEXT("Original exhaust retains its Group"), Envelope.Records[0].Group.IsValid());
		for (int32 Index = 1; Index < Envelope.Records.Num(); ++Index)
		{
			const bool bExpectedBlock = bBlock && (Mode == 3 ? Index == 3 : Index == 1);
			TestTrue(TEXT("Authored Effect order"), Envelope.Records[Index].Type ==
				(bExpectedBlock ? EBattlePresentationRecordType::BlockChanged : EBattlePresentationRecordType::CardZoneChanged));
			TestFalse(TEXT("Reaction does not inherit selected-card Group"), Envelope.Records[Index].Group.IsValid());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DContinuationTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.DrawContinuation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DContinuationTest::RunTest(const FString& Parameters)
{
	FFixture F(ECardTargetType::Self);
	Prepare(F, 4);
	UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
	for (int32 Index = 0; Index < 2; ++Index)
	{
		UCardInstance* Card = nullptr;
		TestTrue(TEXT("Seed draw"), Deck->TryDrawTopCardCommit(Card).bCommitted);
		TestTrue(TEXT("Seed discard"), Deck->TryDiscardCardCommit(Card).bCommitted);
	}
	Install(F, {Draw(F.World, 3), Block(F.World, 2)});
	FPresentationRecordWriter Writer;
	UBattlePresentationRecorder* Recorder = BeginRecords(F.World, Writer);
	TestTrue(TEXT("Dispatch committed exhaust"), Dispatch(F, CommitExhaust(F), &Writer));
	if (!Run(*this, F.Battle->GetActionQueueForTesting())) return false;
	FPresentationResolutionEnvelope Envelope;
	if (!Seal(*this, Recorder, Envelope) || !TestEqual(TEXT("Complete draw chain and final Block"), Envelope.Records.Num(), 5)) return false;
	TestEqual(TEXT("All cards drawn across shuffle"), Deck->GetHandCount(), 3);
	TestTrue(TEXT("Shuffle follows first draw"), Envelope.Records[1].Type == EBattlePresentationRecordType::DeckShuffled);
	for (int32 Index : {0, 2, 3}) TestTrue(TEXT("Draw before subsequent Effect"),
		Envelope.Records[Index].Type == EBattlePresentationRecordType::CardZoneChanged);
	TestTrue(TEXT("Block only after Remaining Draws"), Envelope.Records[4].Type == EBattlePresentationRecordType::BlockChanged);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DProducerFactsTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.RealProducersAndNonEvents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DProducerFactsTest::RunTest(const FString& Parameters)
{
	for (int32 Mode = 0; Mode < 4; ++Mode)
	{
		FFixture F(ECardTargetType::Self);
		UCardData* Definition = F.Battle->DebugStartingDeck[0];
		Definition->DefaultDestination = Mode == 0 ? ECardDestination::Exhaust
			: Mode == 1 ? ECardDestination::Discard : ECardDestination::Removed;
		Prepare(F);
		Install(F, {Block(F.World, 4)});
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
		UCardInstance* Card = Deck->GetFirstHandCard();
		UBattleEventDispatcher* Dispatcher = nullptr;
		TArray<ACombatant*> Combatants;
		F.Battle->TryBuildEventDispatchContext(Dispatcher, Combatants);
		int32 Events = 0;
		const FDelegateHandle Handle = UBattleEventDispatcher::OnEventDispatchedForTesting.AddLambda(
			[&](const FBattleEvent& Event)
			{
				if (const FCardExhaustedEvent* Exhaust = Event.TryGet<FCardExhaustedEvent>())
				{
					++Events;
					TestTrue(TEXT("Producer supplies exact Deck and Card"), Exhaust->Deck == Deck && Exhaust->Card == Card);
					TestTrue(TEXT("Event follows committed move"), !Deck->IsCardInHand(Card) && !Deck->IsCardInPlayArea(Card));
					TestTrue(TEXT("Committed origin"), Exhaust->FromZone == (Mode == 3 ? ECardZone::Hand : ECardZone::PlayArea));
				}
			});
		if (Mode == 3)
		{
			// The second exact attempt fails normally and must emit no new fact.
			AddExpectedError(TEXT("is no longer in Hand"), EAutomationExpectedErrorFlags::Contains, 1);
			for (int32 Attempt = 0; Attempt < 2; ++Attempt)
			{
				UExhaustCardAction* Action = NewObject<UExhaustCardAction>(Queue);
				Action->Initialize(Deck, Card, F.Player, Dispatcher, Combatants);
				Queue->AddToBack(Action);
			}
		}
		else
		{
			TestTrue(TEXT("Card enters PlayArea"), Deck->TryMoveHandCardToPlayAreaCommit(Card).bCommitted);
			UFinishCardPlayAction* Action = NewObject<UFinishCardPlayAction>(Queue);
			Action->Initialize(Deck, Card, F.Player, Dispatcher, Combatants);
			Queue->AddToBack(Action);
		}
		const bool bPassed = Run(*this, Queue);
		UBattleEventDispatcher::OnEventDispatchedForTesting.Remove(Handle);
		if (!bPassed) return false;
		TestEqual(TEXT("Exactly one event for each successful exhaust only"), Events, Mode == 0 || Mode == 3 ? 1 : 0);
		TestEqual(TEXT("No duplicate or non-exhaust rewards without Presentation"), F.Player->Block, Events * 4);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DAtomicBuildTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.AtomicConstruction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DAtomicBuildTest::RunTest(const FString& Parameters)
{
	for (EWave1DProbeMode Mode : {EWave1DProbeMode::FailAfterAppend, EWave1DProbeMode::NullAction,
		EWave1DProbeMode::Duplicate, EWave1DProbeMode::WrongOuter, EWave1DProbeMode::Finished})
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F);
		UWave1DReactionProbeEffect* Probe = NewObject<UWave1DReactionProbeEffect>(F.World);
		Probe->Mode = Mode;
		Install(F, {Block(F.World, 3), Probe, Draw(F.World)});
		Install(F, {Block(F.World, 5)}, 1, TEXT("HealthyOtherSource"));
		AddExpectedError(TEXT("entire reaction discarded"), EAutomationExpectedErrorFlags::Contains, 1);
		TestTrue(TEXT("Other Trigger remains admissible"), Dispatch(F, CommitExhaust(F)));
		TestEqual(TEXT("Only complete healthy reaction is queued"), F.Battle->GetActionQueueForTesting()->GetPendingCount(), 1);
		if (!Run(*this, F.Battle->GetActionQueueForTesting())) return false;
		TestEqual(TEXT("No half-batch Block"), F.Player->Block, 5);
		TestEqual(TEXT("No half-batch Draw"), F.Battle->GetDeckRuntimeForTesting()->GetHandCount(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DSourceQualificationTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.SourceQualification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DSourceQualificationTest::RunTest(const FString& Parameters)
{
	FFixture F(ECardTargetType::Self);
	Prepare(F);
	UStatusInstance* Status = Install(F, {Block(F.World)});
	const UBattleTrigger* Trigger = Status->GetDefinition()->Triggers[0];
	const FTriggerContext Good = Context(F, Status);
	UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
	UCardInstance* Card = Deck->GetFirstHandCard();
	const FCardZoneMutationResult Commit = Deck->TryExhaustHandCardCommit(Card);
	const FBattleEvent Event = FBattleEvent::MakeCardExhausted(Deck, Card, Commit);
	TestTrue(TEXT("Exact current source accepted"), Trigger->CanReact(Event, Good));
	TestFalse(TEXT("Missing Deck rejected"), Trigger->CanReact(FBattleEvent::MakeCardExhausted(nullptr, Card, Commit), Good));
	TestFalse(TEXT("Other Deck rejected"), Trigger->CanReact(
		FBattleEvent::MakeCardExhausted(NewObject<UDeckRuntime>(F.World), Card, Commit), Good));
	TestFalse(TEXT("Other event rejected"), Trigger->CanReact(FBattleEvent::MakeTurnEnded(F.Player), Good));
	FCardZoneMutationResult WrongZone = Commit;
	WrongZone.ToZone = ECardZone::DiscardPile;
	TestFalse(TEXT("Non-exhaust destination rejected"), Trigger->CanReact(FBattleEvent::MakeCardExhausted(Deck, Card, WrongZone), Good));
	WrongZone = Commit;
	WrongZone.FromZone = ECardZone::DrawPile;
	TestFalse(TEXT("Non-producer origin rejected"), Trigger->CanReact(FBattleEvent::MakeCardExhausted(Deck, Card, WrongZone), Good));
	for (int32 Mode = 0; Mode < 7; ++Mode)
	{
		FTriggerRuntimeSource Source = FTriggerRuntimeSource::FromStatus(Status);
		UObject* Outer = Good.GetActionOuter();
		UBattleEventDispatcher* Dispatcher = Good.GetEventDispatcher();
		TArray<ACombatant*> Combatants = Good.GetEventCombatants();
		if (Mode == 0) Outer = NewObject<UBattleActionQueue>(F.World);
		if (Mode == 1) Source.CombatantOwner = F.Enemy;
		if (Mode == 2) Source.Kind = ETriggerRuntimeSourceKind::Relic;
		if (Mode == 3) ++Source.RuntimeSequence;
		if (Mode == 4) Source.SourceId = TEXT("UnrelatedStatus");
		if (Mode == 5) Dispatcher = nullptr;
		if (Mode == 6) Combatants = {F.Player, F.Player};
		TestFalse(TEXT("Invalid runtime context rejected"), Trigger->CanReact(Event,
			FTriggerContext(Source, Outer, F.Battle, {}, Dispatcher, Combatants)));
	}
	TArray<ACombatant*> Reversed = Good.GetEventCombatants();
	Reversed.Swap(0, 1);
	TestTrue(TEXT("Combatant input order is irrelevant"), Trigger->CanReact(Event, FTriggerContext(
		FTriggerRuntimeSource::FromStatus(Status), Good.GetActionOuter(), F.Battle, {}, Good.GetEventDispatcher(), Reversed)));
	FFixture Other(ECardTargetType::Self);
	TestFalse(TEXT("Cross-battle context rejected"), Trigger->CanReact(Event, FTriggerContext(
		FTriggerRuntimeSource::FromStatus(Status), Other.Battle->GetActionQueueForTesting(), Other.Battle,
		{}, Good.GetEventDispatcher(), Good.GetEventCombatants())));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DSourceInvalidationTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.SourceInvalidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DSourceInvalidationTest::RunTest(const FString& Parameters)
{
	for (int32 Mode = 0; Mode < 7; ++Mode)
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F);
		TStrongObjectPtr<UWorld> WorldPin(F.World);
		TStrongObjectPtr<ABattleManager> BattlePin(F.Battle);
		TStrongObjectPtr<UBattleActionQueue> OldQueue(F.Battle->GetActionQueueForTesting());
		UStatusInstance* Status = Install(F, {Block(F.World, 3), Draw(F.World)});
		TWeakObjectPtr<UStatusInstance> WeakStatus(Status);
		// Except for the GC case, keep the old object alive to prove identity checks,
		// rather than merely relying on a null weak pointer after collection.
		TStrongObjectPtr<UStatusInstance> OldStatus(Mode == 6 ? nullptr : Status);
		TArray<UBattleAction*> Built;
		Status->GetDefinition()->Triggers[0]->BuildReactions(CommitExhaust(F), Context(F, Status), Built);
		if (!TestEqual(TEXT("One guarded reaction"), Built.Num(), 1)) return false;
		TStrongObjectPtr<UBattleAction> Guard(Built[0]);
		if (Mode == 0 || Mode == 1 || Mode == 6)
		{
			F.Player->GetStatusContainer()->RemoveStatusCommit(Status);
			if (Mode == 1) Install(F, {Block(F.World, 99)}, 1, Status->GetStatusId());
		}
		if (Mode == 2) { F.Battle->StartBattle(); F.DrainInitialReady(); }
		if (Mode == 3) F.Battle->Player = F.Enemy;
		if (Mode == 4) F.Player->HP = 0;
		if (Mode == 5)
		{
			UBattleActionQueue* OtherQueue = NewObject<UBattleActionQueue>(F.World);
			Guard->Execute(OtherQueue);
			TestEqual(TEXT("Wrong Queue receives nothing"), OtherQueue->GetPendingCount(), 0);
		}
		else
		{
			OldQueue->AddToBack(Guard.Get());
			if (Mode == 6)
			{
				CollectGarbage(RF_NoFlags);
				TestFalse(TEXT("Removed Status can be collected while reaction waits"), WeakStatus.IsValid());
			}
			if (!Run(*this, OldQueue.Get())) return false;
		}
		TestTrue(TEXT("Invalid source completes normally"), Guard->IsFinished());
		TestEqual(TEXT("Old reaction grants no Block"), F.Player->Block, 0);
		TestEqual(TEXT("Old reaction draws no cards"), F.Battle->GetDeckRuntimeForTesting()->GetHandCount(), Mode == 2 ? 1 : 0);
		F.Battle->Player = F.Player;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DFrozenAndLiveTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.FrozenValuesAndLiveConditions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DFrozenAndLiveTest::RunTest(const FString& Parameters)
{
	for (bool bFillHand : {false, true})
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F, 15);
		UStatusInstance* Status = Install(F, {Block(F.World, 3), Draw(F.World)}, 2);
		TestTrue(TEXT("Freeze complete reaction"), Dispatch(F, CommitExhaust(F)));
		F.Player->GetStatusContainer()->ApplyStatusCommit(Status->GetDefinition(), 5, F.Battle->AllocateRuntimeSequence());
		TestEqual(TEXT("Live source has since increased"), Status->GetAmount(), 7);
		UStatusData* Dexterity = NewObject<UStatusData>(F.World);
		Dexterity->StatusId = TEXT("LiveBlockModifier");
		Dexterity->BlockModifiers.Add(NewObject<UBlockFlatAddModifier>(Dexterity));
		F.Player->GetStatusContainer()->ApplyStatusCommit(Dexterity, 4, F.Battle->AllocateRuntimeSequence());
		UDeckRuntime* Deck = F.Battle->GetDeckRuntimeForTesting();
		if (bFillHand)
		{
			for (int32 Index = 0; Index < Deck->GetMaxHandSize(); ++Index)
			{
				UCardInstance* Card = nullptr;
				TestTrue(TEXT("Hand fills after build"), Deck->TryDrawTopCardCommit(Card).bCommitted);
			}
		}
		if (!Run(*this, F.Battle->GetActionQueueForTesting())) return false;
		TestEqual(TEXT("Frozen base 6 plus live modifier 4"), F.Player->Block, 10);
		TestEqual(TEXT("Frozen draw amount respects execution-time capacity"), Deck->GetHandCount(), bFillHand ? Deck->GetMaxHandSize() : 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DConstructionGCTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.ConstructionAndPendingGC",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DConstructionGCTest::RunTest(const FString& Parameters)
{
	FFixture F(ECardTargetType::Self);
	Prepare(F);
	TStrongObjectPtr<UWorld> WorldPin(F.World);
	TStrongObjectPtr<ABattleManager> BattlePin(F.Battle);
	UWave1DReactionProbeEffect* GC = NewObject<UWave1DReactionProbeEffect>(F.World);
	GC->Mode = EWave1DProbeMode::CollectGC;
	Install(F, {Block(F.World, 2), GC, Draw(F.World)}, 1, TEXT("FirstReaction"));
	Install(F, {GC, Block(F.World, 4)}, 1, TEXT("SecondReaction"));
	TestTrue(TEXT("GC inside later Effect and later Trigger preserves prior builds"), Dispatch(F, CommitExhaust(F)));
	TestEqual(TEXT("Both complete reactions queued"), F.Battle->GetActionQueueForTesting()->GetPendingCount(), 2);
	CollectGarbage(RF_NoFlags);
	if (!Run(*this, F.Battle->GetActionQueueForTesting())) return false;
	TestEqual(TEXT("Children survive pending GC"), F.Player->Block, 6);
	TestEqual(TEXT("Deck and event context survive GC"), F.Battle->GetDeckRuntimeForTesting()->GetHandCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DWriterRebindTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.WriterRebind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DWriterRebindTest::RunTest(const FString& Parameters)
{
	FFixture F(ECardTargetType::Self);
	Prepare(F);
	Install(F, {Draw(F.World), Block(F.World, 2)});
	FPresentationRecordWriter OldWriter, NewWriter;
	UBattlePresentationRecorder* OldRecorder = BeginRecords(F.World, OldWriter);
	UBattlePresentationRecorder* NewRecorder = BeginRecords(F.World, NewWriter);
	TestTrue(TEXT("Reaction built with old writer"), Dispatch(F, CommitExhaust(F), &OldWriter));
	UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
	UWave1DRebindWriterAction* Boundary = NewObject<UWave1DRebindWriterAction>(Queue);
	Boundary->SetPresentationRecordWriter(NewWriter);
	Queue->AddToFront(Boundary);
	if (!Run(*this, Queue)) return false;
	TestTrue(TEXT("Real Queue rebind accepted at current Action boundary"), Boundary->bRebound);
	FPresentationResolutionEnvelope OldEnvelope, NewEnvelope;
	if (!Seal(*this, OldRecorder, OldEnvelope) || !Seal(*this, NewRecorder, NewEnvelope)) return false;
	TestEqual(TEXT("Old segment receives no late children"), OldEnvelope.Records.Num(), 0);
	TestEqual(TEXT("Rebound segment receives both Effects"), NewEnvelope.Records.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DReactionValidationTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.AssetValidationAndZeroOutput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DReactionValidationTest::RunTest(const FString& Parameters)
{
	for (int32 Mode = 0; Mode < 5; ++Mode)
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F);
		TArray<UCardEffect*> Effects;
		if (Mode == 0) Effects = {NewObject<UDamageCardEffect>(F.World)};
		if (Mode == 1) Effects = {nullptr};
		if (Mode == 3) Effects = {Draw(F.World, -1)};
		if (Mode == 4) Effects = {Block(F.World, -1)};
		UStatusInstance* Status = Install(F, Effects);
		FDataValidationContext Validation;
		TestTrue(TEXT("Invalid configuration rejects Status asset"), Status->GetDefinition()->IsDataValid(Validation) == EDataValidationResult::Invalid);
		TArray<FText> Warnings, Errors;
		Validation.SplitIssues(Warnings, Errors);
		if (!TestTrue(TEXT("Validation reports contextual error"), Errors.Num() > 0)) return false;
		TestTrue(TEXT("Error identifies Status and Trigger index"), Errors[0].ToString().Contains(Status->GetDefinition()->GetPathName())
			&& Errors[0].ToString().Contains(TEXT("Trigger[0]")));
		if (Mode != 2) TestTrue(TEXT("Error identifies Effect index"), Errors[0].ToString().Contains(TEXT("Effects[0]")));
	}
	for (bool bIncludeBlock : {false, true})
	{
		FFixture F(ECardTargetType::Self);
		Prepare(F);
		TArray<UCardEffect*> Effects{Draw(F.World, 0)};
		if (bIncludeBlock) Effects.Add(Block(F.World, 0));
		UStatusInstance* Status = Install(F, Effects);
		FDataValidationContext Validation;
		TestTrue(TEXT("Zero coefficients are valid"), Status->GetDefinition()->IsDataValid(Validation) != EDataValidationResult::Invalid);
		UStatusData* Dexterity = NewObject<UStatusData>(F.World);
		Dexterity->StatusId = TEXT("ZeroBaseModifier");
		Dexterity->BlockModifiers.Add(NewObject<UBlockFlatAddModifier>(Dexterity));
		F.Player->GetStatusContainer()->ApplyStatusCommit(Dexterity, 4, F.Battle->AllocateRuntimeSequence());
		FPresentationRecordWriter Writer;
		UBattlePresentationRecorder* Recorder = BeginRecords(F.World, Writer);
		TestTrue(TEXT("Zero output is successful construction"), Dispatch(F, CommitExhaust(F), &Writer));
		TestEqual(TEXT("Draw zero is empty, Block zero remains an Action"), F.Battle->GetActionQueueForTesting()->GetPendingCount(), bIncludeBlock ? 1 : 0);
		if (bIncludeBlock && !Run(*this, F.Battle->GetActionQueueForTesting())) return false;
		FPresentationResolutionEnvelope Envelope;
		if (!Seal(*this, Recorder, Envelope)) return false;
		TestEqual(TEXT("Block zero passes through the live modifier pipeline"), F.Player->Block, bIncludeBlock ? 4 : 0);
		TestEqual(TEXT("Positive resolved Block commits its record"), Envelope.Records.Num(), bIncludeBlock ? 1 : 0);
	}
	for (const TCHAR* Id : {TEXT("Dexterity"), TEXT("Frailty"), TEXT("Strength"), TEXT("Vulnerable"), TEXT("Weak")})
	{
		const FString Path = FString::Printf(TEXT("/Game/SlayTheSpireDemo/Data/Status/DA_Status_%s.DA_Status_%s"), Id, Id);
		UStatusData* Definition = LoadObject<UStatusData>(nullptr, *Path);
		if (!TestNotNull(TEXT("Existing production Status loads"), Definition)) return false;
		FDataValidationContext Validation;
		TestTrue(TEXT("Existing Status validation preserved"), Definition->IsDataValid(Validation) != EDataValidationResult::Invalid);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWave1DDependencyInsertionTest,
	"SlayTheSpireDemo.CardExpansion.Wave1D.Reactions.DependencyInsertionFailure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWave1DDependencyInsertionTest::RunTest(const FString& Parameters)
{
	FFixture F(ECardTargetType::Self);
	Prepare(F);
	UWave1DReactionProbeEffect* Probe = NewObject<UWave1DReactionProbeEffect>(F.World);
	Install(F, {Block(F.World, 3), Probe});
	TestTrue(TEXT("Complete batch built"), Dispatch(F, CommitExhaust(F)));
	UBattleActionQueue* Queue = F.Battle->GetActionQueueForTesting();
	TestTrue(TEXT("Inject child admission conflict"), Queue->AddToBack(Probe->LastBuiltAction.Get()));
	AddExpectedError(TEXT("is already pending"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedError(TEXT("Resolution fault requested: Status reaction failed to insert its complete dependent batch"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedError(TEXT("Resolution faulted. Reason=Status reaction failed to insert its complete dependent batch"), EAutomationExpectedErrorFlags::Contains, 2);
	Queue->StartProcessing();
	TestTrue(TEXT("Required dependency failure follows Queue fault contract"), Queue->IsResolutionFaulted());
	TestEqual(TEXT("Atomic insertion prevents partial rewards"), F.Player->Block, 0);
	TestEqual(TEXT("Fault leaves no pending work"), Queue->GetPendingCount(), 0);
	return true;
}

#endif
