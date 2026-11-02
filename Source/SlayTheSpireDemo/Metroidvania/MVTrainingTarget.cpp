#include "MVTrainingTarget.h"

#include "MVHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AMVTrainingTarget::AMVTrainingTarget()
{
	PrimaryActorTick.bCanEverTick = true;
	Health = CreateDefaultSubobject<UMVHealthComponent>(TEXT("Health"));
	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->SetBoxExtent(FVector(28.0f, 34.0f, 88.0f));
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	auto Part = [this](const TCHAR* Name, UStaticMesh* Mesh, FVector Location, FVector Scale)
	{
		UStaticMeshComponent* Result = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Result->SetupAttachment(Collision);
		Result->SetStaticMesh(Mesh);
		Result->SetRelativeLocation(Location);
		Result->SetRelativeScale3D(Scale);
		Result->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Result;
	};
	Body = Part(TEXT("Body"), Cylinder.Object, FVector(0, 0, -4), FVector(.48f, .48f, 1.05f));
	Head = Part(TEXT("Head"), Sphere.Object, FVector(0, 0, 61), FVector(.49f, .49f, .49f));
	Base = Part(TEXT("Base"), Cylinder.Object, FVector(0, 0, -80), FVector(.90f, .90f, .12f));
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthLabel"));
	Label->SetupAttachment(Collision);
	Label->SetRelativeLocation(FVector(0, 45, 117));
	Label->SetRelativeRotation(FRotator(0, 90, 0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(27);
}

void AMVTrainingTarget::BeginPlay()
{
	Super::BeginPlay();
	Health->OnDamaged.AddDynamic(this, &AMVTrainingTarget::HandleDamaged);
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Materials/M_MV3CSurface.M_MV3CSurface")))
	{
		Surface = UMaterialInstanceDynamic::Create(Material, this);
		Body->SetMaterial(0, Surface);
		Head->SetMaterial(0, Surface);
		Base->SetMaterial(0, Surface);
	}
	UpdateLabel();
}

void AMVTrainingTarget::UpdateLabel()
{
	Label->SetText(FText::FromString(Health->IsAlive()
		? FString::Printf(TEXT("TRAINING  %d / %d"), Health->GetHealth(), Health->MaxHealth)
		: TEXT("RESETTING...")));
}

void AMVTrainingTarget::HandleDamaged(int32 RemainingHealth, FVector ImpactPoint)
{
	Feedback = 1.0f;
	RecoilSign = ImpactPoint.X < GetActorLocation().X ? 1.0f : -1.0f;
	UpdateLabel();
	if (RemainingHealth == 0)
	{
		GetWorldTimerManager().SetTimer(ResetTimer, this, &AMVTrainingTarget::RestoreTarget, FMath::Max(.1f, ResetDelay), false);
	}
}

void AMVTrainingTarget::RestoreTarget()
{
	Health->ResetHealth();
	UpdateLabel();
}

void AMVTrainingTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Feedback = FMath::Max(0.0f, Feedback - DeltaSeconds * 12.0f);
	Body->SetRelativeLocation(FVector(RecoilSign * Feedback * 7, 0, -4));
	Head->SetRelativeLocation(FVector(RecoilSign * Feedback * 11, 0, 61));
	if (Surface)
	{
		Surface->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(
			Health->IsAlive() ? FLinearColor(.85f, .35f, .06f) : FLinearColor(.16f, .11f, .07f),
			FLinearColor::White, Feedback));
		Surface->SetScalarParameterValue(TEXT("Emissive"), Feedback * 2.0f);
	}
}

void AMVTrainingTarget::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResetTimer);
	Health->OnDamaged.RemoveDynamic(this, &AMVTrainingTarget::HandleDamaged);
	Super::EndPlay(EndPlayReason);
}
