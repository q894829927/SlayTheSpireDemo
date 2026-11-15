#include "NMGameMode.h"
#include "NMCharacter.h"
#include "NMCharacterMovementComponent.h"
#include "NMCombatComponent.h"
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
	const auto* Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
	DrawRect(FLinearColor(0.015f, .025f, .04f, .8f), 18, 18, 440, 236);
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
	Line(FString::Printf(TEXT("Intent Sprint %d Slide %d | Crouched %d"), Movement->bWantsToSprint, Movement->bWantsToSlide, Character->bIsCrouched));
	Line(FString::Printf(TEXT("Acceleration %.0f | SavedMoves %d"), Movement->GetCurrentAcceleration().Size(), Movement->GetSavedMoveCount()));
	Line(FString::Printf(TEXT("Corrections %d | Last %.1f cm | Max %.1f cm"), Movement->CorrectionCount, Movement->LastCorrectionDistance, Movement->MaxCorrectionDistance));
	const UNMCombatComponent* Combat = Character->Combat;
	Line(FString::Printf(TEXT("Attack #%d %s | End %s"), Combat->Action.Sequence, Combat->IsAttacking() ? TEXT("ACTIVE") : TEXT("IDLE"), *StaticEnum<ENMAttackEnd>()->GetNameStringByValue(int64(Combat->Action.EndReason))));
	Line(FString::Printf(TEXT("HP %.0f | Hits dealt %d received %d"), Combat->Health, Combat->HitsDealt, Combat->HitsReceived));
	DrawText(TEXT("WASD Move   Mouse Look   Space Jump   Shift Sprint   Ctrl Slide"), FColor::White, 28, Canvas->ClipY - 50, GEngine->GetSmallFont(), 1.1f);
	DrawText(TEXT("LMB Attack   RMB Cancel"), FColor::White, 28, Canvas->ClipY - 28, GEngine->GetSmallFont(), 1.1f);
}
