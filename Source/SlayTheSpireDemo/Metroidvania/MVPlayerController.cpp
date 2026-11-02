#include "MVPlayerController.h"

#include "MVCharacter.h"
#include "MVMeleeComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

void AMVPlayerController::BeginPlay()
{
	Super::BeginPlay();
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	SetInputMode(FInputModeGameOnly());
}

void AMVPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!ensure(EnhancedInput))
	{
		return;
	}

	EnhancedInput->ClearBindingsForObject(this);
	RemoveMappingContext();
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_MVGameplay"));
	auto MakeAction = [this](const TCHAR* Name)
	{
		return NewObject<UInputAction>(MappingContext, FName(Name));
	};
	MoveAction = MakeAction(TEXT("IA_MVMove"));
	MoveAction->ValueType = EInputActionValueType::Axis1D;
	MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
	JumpAction = MakeAction(TEXT("IA_MVJump"));
	DashAction = MakeAction(TEXT("IA_MVDash"));
	ResetAction = MakeAction(TEXT("IA_MVReset"));
	ToggleDashAction = MakeAction(TEXT("IA_MVToggleDash"));
	ToggleDoubleJumpAction = MakeAction(TEXT("IA_MVToggleDoubleJump"));
	AttackAction = MakeAction(TEXT("IA_MVAttack"));

	MappingContext->MapKey(MoveAction, EKeys::D);
	MappingContext->MapKey(MoveAction, EKeys::Right);
	for (const FKey Key : { EKeys::A, EKeys::Left })
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, Key);
		Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
	}
	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(DashAction, EKeys::LeftShift);
	MappingContext->MapKey(DashAction, EKeys::RightShift);
	MappingContext->MapKey(ResetAction, EKeys::R);
	MappingContext->MapKey(ToggleDashAction, EKeys::One);
	MappingContext->MapKey(ToggleDoubleJumpAction, EKeys::Two);
	MappingContext->MapKey(AttackAction, EKeys::LeftMouseButton);

	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMVPlayerController::Move);
	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMVPlayerController::Move);
	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Canceled, this, &AMVPlayerController::Move);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AMVPlayerController::JumpPressed);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMVPlayerController::JumpReleased);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Canceled, this, &AMVPlayerController::JumpReleased);
	EnhancedInput->BindAction(DashAction, ETriggerEvent::Started, this, &AMVPlayerController::DashPressed);
	EnhancedInput->BindAction(ResetAction, ETriggerEvent::Started, this, &AMVPlayerController::ResetPressed);
	EnhancedInput->BindAction(ToggleDashAction, ETriggerEvent::Started, this, &AMVPlayerController::ToggleDash);
	EnhancedInput->BindAction(ToggleDoubleJumpAction, ETriggerEvent::Started, this, &AMVPlayerController::ToggleDoubleJump);
	EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &AMVPlayerController::AttackPressed);

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void AMVPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EnhancedInput->ClearBindingsForObject(this);
	}
	RemoveMappingContext();
	Super::EndPlay(EndPlayReason);
}

void AMVPlayerController::RemoveMappingContext()
{
	if (MappingContext)
	{
		if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Subsystem->RemoveMappingContext(MappingContext);
			}
		}
	}
}

AMVCharacter* AMVPlayerController::GetMVCharacter() const
{
	return Cast<AMVCharacter>(GetPawn());
}

void AMVPlayerController::Move(const FInputActionValue& Value)
{
	if (AMVCharacter* MVCharacter = GetMVCharacter())
	{
		MVCharacter->MoveHorizontal(FMath::Clamp(Value.Get<float>(), -1.0f, 1.0f));
	}
}

void AMVPlayerController::JumpPressed()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->PressJump(); }
}

void AMVPlayerController::JumpReleased()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->ReleaseJump(); }
}

void AMVPlayerController::DashPressed()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->RequestDash(); }
}

void AMVPlayerController::ResetPressed()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->ResetToStart(); }
}

void AMVPlayerController::ToggleDash()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->SetLabDashEnabled(!MVCharacter->IsLabDashEnabled()); }
}

void AMVPlayerController::ToggleDoubleJump()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->SetLabDoubleJumpEnabled(!MVCharacter->IsLabDoubleJumpEnabled()); }
}

void AMVPlayerController::AttackPressed()
{
	if (AMVCharacter* MVCharacter = GetMVCharacter()) { MVCharacter->GetMelee()->RequestAttack(); }
}
