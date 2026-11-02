#include "MVGameMode.h"

#include "MVCharacter.h"
#include "MVHUD.h"
#include "MVPlayerController.h"

AMVGameMode::AMVGameMode()
{
	DefaultPawnClass = AMVCharacter::StaticClass();
	PlayerControllerClass = AMVPlayerController::StaticClass();
	HUDClass = AMVHUD::StaticClass();
}
