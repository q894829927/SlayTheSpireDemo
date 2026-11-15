#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "NMGameMode.generated.h"

UCLASS()
class SLAYTHESPIREDEMO_API ANMGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ANMGameMode();
};

UCLASS()
class SLAYTHESPIREDEMO_API ANMDebugHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
