#include "FPSPracticeTarget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"

AFPSPracticeTarget::AFPSPracticeTarget()
{
	PrimaryActorTick.bCanEverTick = false;
	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	SetRootComponent(Plate);
	Plate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube")));
	Plate->SetRelativeScale3D(FVector(.15f,.7f,1.1f));
	Plate->SetCollisionProfileName(TEXT("BlockAll"));
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Hits"));
	Label->SetupAttachment(Plate);
	Label->SetAbsolute(false,false,true);
	Label->SetRelativeLocation(FVector(-53,0,65));
	Label->SetRelativeRotation(FRotator(0,180,0));
	Label->SetWorldSize(22);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetText(FText::FromString(TEXT("HITS 0")));
}

float AFPSPracticeTarget::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	const float Applied = Super::TakeDamage(Damage, Event, EventInstigator, Causer);
	if (Applied > 0)
	{
		++HitCount;
		Label->SetText(FText::FromString(FString::Printf(TEXT("HITS %d"), HitCount)));
	}
	return Applied;
}
