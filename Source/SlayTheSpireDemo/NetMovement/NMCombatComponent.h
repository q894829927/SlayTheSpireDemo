#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NMCombatComponent.generated.h"

class ANMCharacter;
class UAnimMontage;

UENUM(BlueprintType)
enum class ENMAttackEnd : uint8 { None, Completed, Cancelled, Interrupted };

/** Durable state: a late observer can reconstruct an active action from server time. */
USTRUCT(BlueprintType)
struct FNMActionState
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) int32 Sequence = 0;
	UPROPERTY(BlueprintReadOnly) bool bActive = false;
	UPROPERTY(BlueprintReadOnly) double ServerStartTime = 0;
	UPROPERTY(BlueprintReadOnly) ENMAttackEnd EndReason = ENMAttackEnd::None;
};

UCLASS(ClassGroup=(NetMovement), meta=(BlueprintSpawnableComponent))
class SLAYTHESPIREDEMO_API UNMCombatComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UNMCombatComponent();
	UFUNCTION(BlueprintCallable, Category="NetMovement") void RequestAttack();
	UFUNCTION(BlueprintCallable, Category="NetMovement") void RequestCancel();
	UFUNCTION(BlueprintPure, Category="NetMovement") bool IsAttacking() const { return Action.bActive; }
	UPROPERTY(ReplicatedUsing=OnRep_Action, BlueprintReadOnly, Category="NetMovement") FNMActionState Action;
	UPROPERTY(Replicated, BlueprintReadOnly, Category="NetMovement") float Health = 100;
	UPROPERTY(Replicated, BlueprintReadOnly, Category="NetMovement") int32 HitsReceived = 0;
	UPROPERTY(Replicated, BlueprintReadOnly, Category="NetMovement") int32 HitsDealt = 0;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") TObjectPtr<UAnimMontage> AttackMontage;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float Damage = 10;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float HitRadius = 35;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float HitWindowStart = 1.0f;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float HitWindowEnd = 1.45f;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
private:
	UFUNCTION(Server, Reliable) void ServerRequestAttack();
	UFUNCTION(Server, Reliable) void ServerRequestCancel();
	UFUNCTION() void OnRep_Action();
	void ApplyAction();
	void FinishAttack(ENMAttackEnd Reason);
	void MontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Sequence);
	void ReceiveHit(const UNMCombatComponent& Attacker);
	double ServerTime() const;
	UPROPERTY(Transient) TObjectPtr<ANMCharacter> Character;
	int32 PlayingSequence = 0;
	FVector PreviousHand = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> HitActors;
};
