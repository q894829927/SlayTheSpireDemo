#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "FPSGameMode.generated.h"

UCLASS()
class SLAYTHESPIREDEMO_API AFPSGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AFPSGameMode();
};

UCLASS()
class SLAYTHESPIREDEMO_API AFPSHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
