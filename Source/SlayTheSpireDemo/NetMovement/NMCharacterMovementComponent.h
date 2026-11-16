#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NMCharacterMovementComponent.generated.h"

UCLASS()
class SLAYTHESPIREDEMO_API UNMCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
public:
	static constexpr uint8 SlideMode = 1;
	UNMCharacterMovementComponent();
	void SetSprintIntent(bool bPressed) { bWantsToSprint = bPressed; }
	void SetSlideIntent(bool bPressed) { bWantsToSlide = bPressed; }
	UFUNCTION(BlueprintPure, Category="NetMovement") bool IsSliding() const;
	UFUNCTION(BlueprintPure, Category="NetMovement") bool IsSprinting() const;
	UFUNCTION(BlueprintPure, Category="NetMovement") int32 GetSavedMoveCount() const;
	virtual float GetMaxSpeed() const override;
	virtual bool IsMovingOnGround() const override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	UPROPERTY(BlueprintReadOnly, Transient, Category="NetMovement") bool bWantsToSprint = false;
	UPROPERTY(BlueprintReadOnly, Transient, Category="NetMovement") bool bWantsToSlide = false;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SprintSpeed = 750;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideEntrySpeed = 750;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideExitSpeed = 200;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideEntryBoost = 100;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideFriction = .12f;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideDeceleration = 200;
	UPROPERTY(EditDefaultsOnly, Category="NetMovement") float SlideSteeringAcceleration = 220;
	UPROPERTY(BlueprintReadOnly, Transient, Category="NetMovement|Debug") int32 CorrectionCount = 0;
	UPROPERTY(BlueprintReadOnly, Transient, Category="NetMovement|Debug") float LastCorrectionDistance = 0;
	UPROPERTY(BlueprintReadOnly, Transient, Category="NetMovement|Debug") float MaxCorrectionDistance = 0;
protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMode, uint8 PreviousCustomMode) override;
	virtual FRotator ComputeOrientToMovementRotation(const FRotator& CurrentRotation, float DeltaTime, FRotator& DeltaRotation) const override;
	virtual void OnClientCorrectionReceived(FNetworkPredictionData_Client_Character& ClientData, float TimeStamp,
		FVector NewLocation, FVector NewVelocity, FMovementBaseInterfaceData* NewBase, FName NewBaseBoneName,
		bool bHasBase, bool bBaseRelativePosition, uint8 ServerMovementMode, FVector ServerGravityDirection) override;
private:
	friend class FSavedMove_NM;
	bool bSlidePressedLastMove = false;
};

/** Client history. Only the intent flags are restored; authoritative corrections keep their state. */
class SLAYTHESPIREDEMO_API FSavedMove_NM : public FSavedMove_Character
{
public:
	using Super = FSavedMove_Character;
	bool bSavedSprint = false;
	bool bSavedSlide = false;
	bool bSavedSlidePressedLastMove = false;
	bool bPrecedesSlideInput = false;
	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool IsImportantMove(const FSavedMovePtr& LastAckedMove) const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, const FVector& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PrepMoveFor(ACharacter* Character) override;
};

class FNetworkPredictionData_Client_NM : public FNetworkPredictionData_Client_Character
{
public:
	explicit FNetworkPredictionData_Client_NM(const UCharacterMovementComponent& Movement) : FNetworkPredictionData_Client_Character(Movement) {}
	virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FSavedMove_NM()); }
};
