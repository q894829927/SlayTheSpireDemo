#include "MVHUD.h"

#include "MVCharacter.h"
#include "MVMeleeComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void AMVHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !GEngine) { return; }
	const APlayerController* Player = GetOwningPlayerController();
	const AMVCharacter* Character = Player ? Cast<AMVCharacter>(Player->GetPawn()) : nullptr;
	if (!Character) { return; }

	const float Scale = FMath::Clamp(Canvas->ClipX / 1300.0f, 0.6f, 1.0f);
	DrawRect(FLinearColor(0.015f, 0.025f, 0.04f, 0.86f), 16, 16, 650 * Scale, 176 * Scale);
	float Y = 23;
	auto Line = [&](const FString& Text, const FLinearColor& Color)
	{
		DrawText(Text, Color, 26, Y, GEngine->GetMediumFont(), Scale);
		Y += 25 * Scale;
	};
	Line(TEXT("METROIDVANIA / MOVEMENT + MELEE LAB"), FLinearColor(0.5f, 0.9f, 1.0f));
	Line(TEXT("A/D or arrows: Move    Space: Jump    Shift: Dash"), FLinearColor::White);
	Line(TEXT("R: Reset    1: Toggle dash    2: Toggle double jump"), FLinearColor::White);
	Line(TEXT("Left mouse: Slash    Move / jump during attacks"), FLinearColor(0.7f, 0.75f, 0.8f));
	Line(FString::Printf(TEXT("Dash: %s   Double jump: %s   Cooldown: %.2fs"),
		Character->IsLabDashEnabled() ? TEXT("ON") : TEXT("OFF"),
		Character->IsLabDoubleJumpEnabled() ? TEXT("ON") : TEXT("OFF"),
		Character->GetDashCooldownRemaining()), FLinearColor(0.7f, 1.0f, 0.65f));
	Line(FString::Printf(TEXT("X: %.0f   Z: %.0f   Jumps: %d/%d   %s"),
		Character->GetActorLocation().X, Character->GetActorLocation().Z,
		Character->JumpCurrentCount, Character->JumpMaxCount,
		Character->IsDashing() ? TEXT("DASHING") : TEXT("")), FLinearColor::White);
}
