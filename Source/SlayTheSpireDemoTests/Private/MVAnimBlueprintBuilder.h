#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MVAnimBlueprintBuilder.generated.h"

/** Fixed Editor-only authoring entry point. Generated assets never reference this class. */
UCLASS()
class SLAYTHESPIREDEMOTESTS_API UMVAnimBlueprintBuilder final : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Create, compile, inspect and save the new Manny AnimBP. Refuses an existing asset. Returns JSON. */
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Editor")
	static FString BuildMannyAnimBlueprint();

	/** Inspect the actual editor graphs and baked state machine without editing or saving. Returns JSON. */
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Editor")
	static FString InspectMannyAnimBlueprint();

	/** Duplicate one of the four official unarmed attacks into Manny/Anims/Combat. Never changes the source. */
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Editor")
	static FString PrepareMannyAttackSequence(FString SourcePath);

	/** Upgrade the verified original pose graph once; caller must verify its on-disk hash before calling. */
	UFUNCTION(BlueprintCallable, Category = "Metroidvania|Editor")
	static FString UpgradeMannyAttackGraph(FString AttackSequencePath);
};
