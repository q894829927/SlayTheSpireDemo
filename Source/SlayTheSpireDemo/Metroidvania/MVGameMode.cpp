#include "MVGameMode.h"

#include "MVCharacter.h"
#include "MVHUD.h"
#include "MVPlayerController.h"

AMVGameMode::AMVGameMode()
{
	UClass* CharacterBlueprint = LoadClass<AMVCharacter>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter.BP_MVCharacter_C"),
		nullptr, LOAD_NoWarn | LOAD_Quiet);
	DefaultPawnClass = CharacterBlueprint ? CharacterBlueprint : AMVCharacter::StaticClass();
	PlayerControllerClass = AMVPlayerController::StaticClass();
	HUDClass = AMVHUD::StaticClass();
}
