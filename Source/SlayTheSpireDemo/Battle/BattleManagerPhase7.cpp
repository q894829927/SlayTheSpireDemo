#include "BattleManager.h"

#include "../Deck/DeckRuntime.h"
#include "../Actions/BattleActionQueue.h"
#include "../Presentation/EnergyPresentationRecord.h"

bool ABattleManager::IsAuthoritativeDeckRuntime(const UDeckRuntime* Deck) const
{
	return IsValid(DeckRuntime.Get()) && DeckRuntime.Get() == Deck;
}

bool ABattleManager::IsAuthoritativeActionQueue(const UBattleActionQueue* Queue) const
{
	return IsValid(ActionQueue.Get()) && ActionQueue.Get() == Queue;
}

void ABattleManager::AppendEnergyChangedPresentationRecord(
	const FEnergyCommitResult& CommitResult,
	const FPresentationRecordWriter& Writer)
{
	EnergyPresentationRecord::AppendCommittedEnergyChanged(CommitResult, Writer);
}
