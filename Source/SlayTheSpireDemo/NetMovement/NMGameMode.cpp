#include "NMGameMode.h"
#include "NMCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

ANMGameMode::ANMGameMode()
{
	DefaultPawnClass = ANMCharacter::StaticClass();
	HUDClass = ANMDebugHUD::StaticClass();
}

void ANMDebugHUD::DrawHUD()
{
	Super::DrawHUD();
	const ANMCharacter* Character = Cast<ANMCharacter>(GetOwningPawn());
	if (!Canvas || !Character) { return; }
	const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	DrawRect(FLinearColor(0.015f, .025f, .04f, .8f), 18, 18, 420, 124);
	float Y = 27;
	auto Line = [&](const FString& Value)
	{
		DrawText(Value, FColor(220, 235, 245), 28, Y, GEngine->GetSmallFont(), 1.15f);
		Y += 23;
	};
	Line(TEXT("NET MOVEMENT LAB"));
	Line(FString::Printf(TEXT("%s | %s"), *UEnum::GetValueAsString(Character->GetLocalRole()), *GetNameSafe(Character)));
	Line(FString::Printf(TEXT("Speed %.0f | Mode %d/%d"), Character->GetVelocity().Size(), int32(Movement->MovementMode), Movement->CustomMovementMode));
	const APlayerState* State = Character->GetPlayerState();
	Line(FString::Printf(TEXT("RTT %.0f ms | Root Motion %s"), State ? State->GetPingInMilliseconds() : 0.f, Character->IsPlayingRootMotion() ? TEXT("ON") : TEXT("OFF")));
	DrawText(TEXT("WASD  Move    Mouse  Look    Space  Jump"), FColor::White, 28, Canvas->ClipY - 35, GEngine->GetSmallFont(), 1.15f);
}
