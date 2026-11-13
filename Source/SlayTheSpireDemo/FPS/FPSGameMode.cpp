#include "FPSGameMode.h"
#include "FPSCharacter.h"
#include "FPSRifleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

AFPSGameMode::AFPSGameMode()
{
	DefaultPawnClass = AFPSCharacter::StaticClass();
	HUDClass = AFPSHUD::StaticClass();
}

void AFPSHUD::DrawHUD()
{
	Super::DrawHUD();
	const AFPSCharacter* Character = Cast<AFPSCharacter>(GetOwningPawn());
	if (!Canvas || !Character) { return; }
	const UFPSRifleComponent* Rifle = Character->GetRifle();
	const float X = Canvas->ClipX * .5f, Y = Canvas->ClipY * .5f;
	if (Character->HasRecentTargetHit())
	{
		for (float SignX : {-1.f,1.f}) for (float SignY : {-1.f,1.f})
			DrawLine(X + 5*SignX,Y + 5*SignY,X + 10*SignX,Y + 10*SignY,FLinearColor(1,.65f,.2f),2);
	}
	else if (!Character->IsAiming())
	{
		DrawLine(X-8,Y,X-3,Y,FLinearColor::White,1.5f);
		DrawLine(X+3,Y,X+8,Y,FLinearColor::White,1.5f);
		DrawLine(X,Y-8,X,Y-3,FLinearColor::White,1.5f);
		DrawLine(X,Y+3,X,Y+8,FLinearColor::White,1.5f);
	}
	DrawText(TEXT("WASD Move   Mouse Look   Space Jump   LMB Fire   RMB Aim   R Reload"),
		FLinearColor(.8f,.85f,.9f),28,24,GEngine->GetSmallFont(),1);
	const FString AmmoText = FString::Printf(TEXT("%02d / %03d"),Rifle->GetAmmo(),Rifle->GetReserveAmmo());
	DrawText(AmmoText,FLinearColor::White,Canvas->ClipX-190,Canvas->ClipY-70,GEngine->GetLargeFont(),1);
	if (Rifle->IsReloading())
	{
		DrawText(TEXT("RELOADING"),FLinearColor::White,X-42,Canvas->ClipY-80,GEngine->GetSmallFont(),1);
		DrawRect(FLinearColor(.2f,.2f,.2f),X-60,Canvas->ClipY-55,120,3);
		DrawRect(FLinearColor(.8f,.85f,.9f),X-60,Canvas->ClipY-55,120*Rifle->GetReloadProgress(),3);
	}
}
