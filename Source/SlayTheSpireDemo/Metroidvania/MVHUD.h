#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MVHUD.generated.h"

/** Read-only instrumentation for the P1 laboratory. */
UCLASS()
class SLAYTHESPIREDEMO_API AMVHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
