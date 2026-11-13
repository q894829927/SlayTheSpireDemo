#include "FPSCharacter.h"
#include "FPSAnimInstance.h"
#include "FPSRifleComponent.h"
#include "FPSPracticeTarget.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

AFPSCharacter::AFPSCharacter()
{
	PrimaryActorTick.bCanEverTick = true; // Aim/recoil presentation only; rifle authority uses timers.
	GetCapsuleComponent()->InitCapsuleSize(34, 92);
	GetCharacterMovement()->MaxWalkSpeed = 440;
	GetCharacterMovement()->JumpZVelocity = 440;
	GetCharacterMovement()->AirControl = 0.25f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FPSCamera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0, 0, 68));
	Camera->bUsePawnControlRotation = true;
	Camera->FieldOfView = 90;
	Camera->bEnableFirstPersonFieldOfView = true;
	Camera->bEnableFirstPersonScale = true;
	Camera->FirstPersonFieldOfView = 70;
	Camera->FirstPersonScale = 0.6f;
	Arms = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Arms"));
	Arms->SetupAttachment(Camera);
	Arms->SetRelativeLocation(HipOffset);
	Arms->SetRelativeRotation(ViewMeshRotation);
	Arms->SetCollisionProfileName(TEXT("NoCollision"));
	Arms->SetOnlyOwnerSee(true);
	Arms->SetCastShadow(false);
	Arms->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	Arms->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Arms->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/SlayTheSpireDemo/FPS/Characters/Manny/Meshes/SKM_Manny_Simple")));
	Arms->SetAnimInstanceClass(UFPSAnimInstance::StaticClass());
	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RifleMesh"));
	WeaponMesh->SetupAttachment(Arms, TEXT("HandGrip_R"));
	WeaponMesh->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/SlayTheSpireDemo/FPS/Weapons/Rifle/Meshes/SKM_Rifle")));
	WeaponMesh->SetCollisionProfileName(TEXT("NoCollision"));
	WeaponMesh->SetOnlyOwnerSee(true);
	WeaponMesh->SetCastShadow(false);
	WeaponMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
	MuzzleFlash->SetupAttachment(WeaponMesh, TEXT("Muzzle"));
	MuzzleFlash->SetIntensity(0);
	MuzzleFlash->SetAttenuationRadius(160);
	MuzzleFlash->SetLightColor(FLinearColor(1,.65f,.2f));
	MuzzleFlash->SetCastShadows(false);
	Rifle = CreateDefaultSubobject<UFPSRifleComponent>(TEXT("Rifle"));
}

void AFPSCharacter::BeginPlay()
{
	Super::BeginPlay();
	Arms->HideBoneByName(TEXT("neck_01"), EPhysBodyOp::PBO_None);
	Arms->HideBoneByName(TEXT("thigh_l"), EPhysBodyOp::PBO_None);
	Arms->HideBoneByName(TEXT("thigh_r"), EPhysBodyOp::PBO_None);
	Rifle->SetMuzzleMesh(WeaponMesh);
	Rifle->OnShot.AddUObject(this, &ThisClass::ShotFeedback);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
		PC->PlayerCameraManager->ViewPitchMin = -80;
		PC->PlayerCameraManager->ViewPitchMax = 80;
	}
}

void AFPSCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	UEnhancedInputComponent* EIC = CastChecked<UEnhancedInputComponent>(Input);
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_FPS"));
	auto Action = [this](const TCHAR* Name, EInputActionValueType Type = EInputActionValueType::Boolean)
	{
		UInputAction* Result = NewObject<UInputAction>(Mapping, Name);
		Result->ValueType = Type;
		return Result;
	};
	UInputAction* MoveAction = Action(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	Mapping->MapKey(MoveAction, EKeys::D);
	Mapping->MapKey(MoveAction, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
	for (const FKey Key : {EKeys::W, EKeys::S})
	{
		FEnhancedActionKeyMapping& KeyMap = Mapping->MapKey(MoveAction, Key);
		KeyMap.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Mapping));
		if (Key == EKeys::S) { KeyMap.Modifiers.Add(NewObject<UInputModifierNegate>(Mapping)); }
	}
	UInputAction* LookAction = Action(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	UInputAction* JumpAction = Action(TEXT("IA_Jump"));
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	UInputAction* FireAction = Action(TEXT("IA_Fire"));
	Mapping->MapKey(FireAction, EKeys::LeftMouseButton);
	UInputAction* AimAction = Action(TEXT("IA_Aim"));
	Mapping->MapKey(AimAction, EKeys::RightMouseButton);
	UInputAction* ReloadAction = Action(TEXT("IA_Reload"));
	Mapping->MapKey(ReloadAction, EKeys::R);
	EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Move);
	EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Look);
	EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	EIC->BindAction(FireAction, ETriggerEvent::Started, this, &ThisClass::FirePressed);
	EIC->BindAction(AimAction, ETriggerEvent::Started, this, &ThisClass::AimPressed);
	for (ETriggerEvent Event : {ETriggerEvent::Completed, ETriggerEvent::Canceled})
	{
		EIC->BindAction(FireAction, Event, this, &ThisClass::FireReleased);
		EIC->BindAction(AimAction, Event, this, &ThisClass::AimReleased);
	}
	EIC->BindAction(ReloadAction, ETriggerEvent::Started, this, &ThisClass::Reload);
	APlayerController* PC = CastChecked<APlayerController>(GetController());
	PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Mapping, 0);
}

void AFPSCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* Player = PC->GetLocalPlayer())
		{
			Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->RemoveMappingContext(Mapping);
		}
	}
	Super::EndPlay(Reason);
}

void AFPSCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>().GetClampedToMaxSize(1);
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void AFPSCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const float Sensitivity = IsAiming() ? 0.065f : 0.1f;
	AddControllerYawInput(Axis.X * Sensitivity);
	AddControllerPitchInput(-Axis.Y * Sensitivity);
}

void AFPSCharacter::FirePressed() { Rifle->StartFire(); }
void AFPSCharacter::FireReleased() { Rifle->StopFire(); }
void AFPSCharacter::Reload() { Rifle->RequestReload(); }
bool AFPSCharacter::IsAiming() const { return bAimHeld && !Rifle->IsReloading(); }
FVector AFPSCharacter::GetPawnViewLocation() const { return Camera->GetComponentLocation(); }
void AFPSCharacter::GetActorEyesViewPoint(FVector& Location, FRotator& Rotation) const
{
	Location = Camera->GetComponentLocation();
	Rotation = Camera->GetComponentRotation();
}

void AFPSCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Blend = 1 - FMath::Exp(-DeltaSeconds * 15);
	AimAlpha = FMath::Lerp(AimAlpha, IsAiming() ? 1.f : 0.f, Blend);
	Camera->SetFieldOfView(FMath::Lerp(90.f,65.f,AimAlpha));
	Camera->FirstPersonFieldOfView = FMath::Lerp(70.f,55.f,AimAlpha);
	RecoilOffset = FMath::FInterpTo(RecoilOffset, 0, DeltaSeconds, 18);
	Arms->SetRelativeLocation(FMath::Lerp(HipOffset, AimOffset, AimAlpha) + FVector(-RecoilOffset,0,0));
	GetCharacterMovement()->MaxWalkSpeed = IsAiming() ? 240 : 440;
	MuzzleFlash->SetIntensity(Rifle->GetTimeSinceShot() < .04f ? 1800 : 0);
}

void AFPSCharacter::ShotFeedback(const FHitResult& Hit)
{
	RecoilOffset = 1.8f;
	if (Cast<AFPSPracticeTarget>(Hit.GetActor())) { LastTargetHit = GetWorld()->GetTimeSeconds(); }
	if (Hit.bBlockingHit)
	{
		DrawDebugPoint(GetWorld(), Hit.ImpactPoint, 10, FColor(255,190,50), false, .35f);
	}
}

bool AFPSCharacter::HasRecentTargetHit() const { return GetWorld()->GetTimeSeconds() - LastTargetHit < .12; }
