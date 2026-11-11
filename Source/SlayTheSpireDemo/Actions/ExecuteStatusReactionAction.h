#pragma once

#include "CoreMinimal.h"
#include "BattleAction.h"
#include "ExecuteStatusReactionAction.generated.h"

class ABattleManager;
class ACombatant;
class UDeckRuntime;
class UStatusData;
class UStatusInstance;

// One admission boundary for an already-built, ordered Status reaction.
UCLASS()
class SLAYTHESPIREDEMO_API UExecuteStatusReactionAction : public UBattleAction
{
	GENERATED_BODY()

public:
	void Initialize(ABattleManager* InBattle, ACombatant* InOwner, UStatusInstance* InStatus,
		UDeckRuntime* InDeck, UBattleActionQueue* InQueue, const TArray<UBattleAction*>& InActions);
	virtual void Execute(UBattleActionQueue* Queue) override;

private:
	TWeakObjectPtr<ABattleManager> Battle;
	TWeakObjectPtr<ACombatant> Owner;
	TWeakObjectPtr<UStatusInstance> Status;
	TWeakObjectPtr<UStatusData> Definition;
	TWeakObjectPtr<UDeckRuntime> Deck;
	TWeakObjectPtr<UBattleActionQueue> ExpectedQueue;
	uint64 RuntimeSequence = 0;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBattleAction>> Actions;
};
