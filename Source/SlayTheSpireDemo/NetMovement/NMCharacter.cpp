#include "NMCharacter.h"
#include "NMCharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ANMCharacter::ANMCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNMCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	bReplicates = true;
	SetNetUpdateFrequency(60);
	GetCapsuleComponent()->InitCapsuleSize(34, 92);
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0, 540, 0);
	GetCharacterMovement()->MaxWalkSpeed = 420;
	GetCharacterMovement()->JumpZVelocity = 500;
	GetCharacterMovement()->AirControl = .25f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetMesh()->SetRelativeLocation(FVector(0, 0, -92));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->SetCollisionProfileName(TEXT("NoCollision"));
	GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Meshes/SKM_Manny_Simple")));
	// Keep a cook-visible reference without loading the AnimBP before its plugin modules.
	MovementAnimClass = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	// ACharacter already compensates the mesh component when resizing its capsule.
	// Follow that stable origin instead of the capsule center that jumps on crouch.
	CameraBoom->SetupAttachment(GetMesh());
	CameraBoom->SetRelativeLocation(FVector(0, 0, 92));
	CameraBoom->TargetArmLength = 380;
	CameraBoom->SocketOffset = FVector(0, 45, 25);
	CameraBoom->bUsePawnControlRotation = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->FieldOfView = 85;
}

void ANMCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	GetMesh()->SetAnimInstanceClass(MovementAnimClass.LoadSynchronous());
}

void ANMCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	UEnhancedInputComponent* EIC = CastChecked<UEnhancedInputComponent>(Input);
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_NetMovement"));
	auto Action = [this](const TCHAR* Name, EInputActionValueType Type)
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
	UInputAction* JumpAction = Action(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	Mapping->MapKey(JumpAction, EKeys::SpaceBar);
	UInputAction* SprintAction = Action(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	Mapping->MapKey(SprintAction, EKeys::LeftShift);
	UInputAction* SlideAction = Action(TEXT("IA_Slide"), EInputActionValueType::Boolean);
	Mapping->MapKey(SlideAction, EKeys::LeftControl);
	EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Move);
	EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Look);
	EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &ThisClass::SprintPressed);
	EIC->BindAction(SlideAction, ETriggerEvent::Started, this, &ThisClass::SlidePressed);
	for (ETriggerEvent Event : {ETriggerEvent::Completed, ETriggerEvent::Canceled})
	{
		EIC->BindAction(SprintAction, Event, this, &ThisClass::SprintReleased);
		EIC->BindAction(SlideAction, Event, this, &ThisClass::SlideReleased);
	}
	APlayerController* PC = CastChecked<APlayerController>(GetController());
	PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Mapping, 0);
	PC->bShowMouseCursor = false;
	PC->SetInputMode(FInputModeGameOnly());
}

void ANMCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* Player = PC->GetLocalPlayer())
		{
			// Multiplayer PIE can destroy the LocalPlayer subsystem before its pawn.
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->RemoveMappingContext(Mapping);
			}
		}
	}
	Super::EndPlay(Reason);
}

void ANMCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>().GetClampedToMaxSize(1);
	const FRotator Yaw(0, GetControlRotation().Yaw, 0);
	AddMovementInput(Yaw.Vector(), Axis.Y);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis.X);
}

void ANMCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X * .12f);
	AddControllerPitchInput(-Axis.Y * .12f);
}

void ANMCharacter::SprintPressed() { CastChecked<UNMCharacterMovementComponent>(GetCharacterMovement())->SetSprintIntent(true); }
void ANMCharacter::SprintReleased() { CastChecked<UNMCharacterMovementComponent>(GetCharacterMovement())->SetSprintIntent(false); }
void ANMCharacter::SlidePressed() { CastChecked<UNMCharacterMovementComponent>(GetCharacterMovement())->SetSlideIntent(true); }
void ANMCharacter::SlideReleased() { CastChecked<UNMCharacterMovementComponent>(GetCharacterMovement())->SetSlideIntent(false); }
