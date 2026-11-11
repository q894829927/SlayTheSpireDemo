#pragma once

#include "CoreMinimal.h"
#include "../Presentation/BattlePresentationRecorder.h"

class ACombatant;
class UBattleEventDispatcher;
class UDeckRuntime;

// Synchronous, explicit construction inputs. Actions capture their own values
// and GC-safe dependencies; neither this context nor an event is retained.
struct FCardEffectReactionContext
{
	UObject* ActionOuter = nullptr;
	ACombatant* Source = nullptr;
	ACombatant* Target = nullptr;
	UDeckRuntime* Deck = nullptr;
	UBattleEventDispatcher* EventDispatcher = nullptr;
	TArray<ACombatant*> EventCombatants;
	FPresentationRecordWriter PresentationRecordWriter;
	FName SourcePresentationId = NAME_None;
	FName TargetPresentationId = NAME_None;
	int32 FrozenStatusAmount = 0;
};
