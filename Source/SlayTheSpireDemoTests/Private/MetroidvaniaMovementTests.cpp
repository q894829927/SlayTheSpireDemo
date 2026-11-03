#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Metroidvania/MVCharacter.h"
#include "Metroidvania/MVCharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

namespace MetroidvaniaMovementTests
{

// A real collision world, advanced by elapsed game time rather than synthetic rule calls.
struct FMovementWorld
{

	UWorld* World = nullptr;
	AMVCharacter* Character = nullptr;
	float StepSeconds = 1.0f / 120.0f;
	const uint64 SavedFrameCounter = GFrameCounter;

	explicit FMovementWorld(float FloorHalfWidth = 10000.0f, float InStepSeconds = 1.0f / 120.0f)
		: StepSeconds(InStepSeconds)
	{
		World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false);
		World->SetShouldTick(false); // Only the fixture advances this world.
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		AddBlock(FVector(0, 0, -50), FVector(FloorHalfWidth, 500, 50));
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Character = World->SpawnActor<AMVCharacter>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
		Character->GetMVMovement()->bRunPhysicsWithNoController = true;
		World->InitializeActorsForPlay(FURL());
		World->GetWorldSettings()->NotifyBeginPlay();
		World->BeginPlay();
		Advance(0.15f);
	}

	~FMovementWorld()
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = SavedFrameCounter;
	}

	void AddBlock(const FVector& Center, const FVector& HalfExtent)
	{
		AActor* Block = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Block);
		Block->SetRootComponent(Box);
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetGenerateOverlapEvents(false);
		Block->SetActorLocation(Center);
		Box->RegisterComponent();
	}

	void Step(float HorizontalInput = 0)
	{
		Character->MoveHorizontal(HorizontalInput);
		World->Tick(LEVELTICK_All, StepSeconds);
		// Match FTestWorldWrapper: tick functions run only once per engine frame.
		++GFrameCounter;
	}

	void Advance(float Seconds, float HorizontalInput = 0)
	{
		for (int32 Index = 0; Index < FMath::CeilToInt(Seconds / StepSeconds); ++Index)
		{
			Step(HorizontalInput);
		}
	}

	bool WalkOffEdge()
	{
		for (int32 Index = 0; Index < 180; ++Index)
		{
			Step(1);
			if (Character->GetMVMovement()->IsFalling()) { return true; }
		}
		return false;
	}

	bool WaitForLanding()
	{
		for (int32 Index = 0; Index < 240; ++Index)
		{
			Step();
			if (Character->GetMVMovement()->IsMovingOnGround()) { return true; }
		}
		return false;
	}

	void TapJump()
	{
		Character->PressJump();
		Step();
		Character->ReleaseJump();
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVJumpBudgetAndCoyoteTest,
	"SlayTheSpireDemo.Metroidvania.Movement.JumpBudgetAndCoyote",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVJumpBudgetAndCoyoteTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMovementTests;
	{
		FMovementWorld Lab;
		TestTrue(TEXT("Character settles on the real floor"), Lab.Character->GetMVMovement()->IsMovingOnGround());
		Lab.TapJump();
		TestEqual(TEXT("Ground jump consumes one jump"), Lab.Character->JumpCurrentCount, 1);
		TestTrue(TEXT("An airborne dash is accepted"), Lab.Character->RequestDash());
		Lab.Advance(0.17f);
		TestEqual(TEXT("Entering and leaving dash preserves jump budget"), Lab.Character->JumpCurrentCount, 1);
		Lab.TapJump();
		TestEqual(TEXT("The second jump remains available after dash"), Lab.Character->JumpCurrentCount, 2);
		Lab.Character->PressJump();
		Lab.Step();
		TestEqual(TEXT("A third jump is refused"), Lab.Character->JumpCurrentCount, 2);
		Lab.Advance(1.1f);
		TestTrue(TEXT("Holding a consumed press does not auto-jump on landing"), Lab.Character->GetMVMovement()->IsMovingOnGround());
		Lab.Character->ReleaseJump();
	}
	{
		FMovementWorld Lab(100);
		TestTrue(TEXT("The character actually walks off a finite platform"), Lab.WalkOffEdge());
		Lab.Advance(0.025f);
		Lab.TapJump();
		TestTrue(TEXT("A coyote jump produces upward motion"), Lab.Character->GetVelocity().Z > 0);
		TestEqual(TEXT("Coyote jump uses the ground-jump slot"), Lab.Character->JumpCurrentCount, 1);
		Lab.TapJump();
		TestEqual(TEXT("Coyote jump leaves exactly one extra jump"), Lab.Character->JumpCurrentCount, 2);
	}
	{
		FMovementWorld Lab(100);
		Lab.Character->SetLabDoubleJumpEnabled(false);
		TestTrue(TEXT("Single-jump character leaves the platform"), Lab.WalkOffEdge());
		Lab.Advance(0.14f);
		Lab.TapJump();
		TestTrue(TEXT("Expired coyote time cannot create an air jump without the ability"), Lab.Character->GetVelocity().Z < 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVBufferedJumpAndCutTest,
	"SlayTheSpireDemo.Metroidvania.Movement.BufferedJumpAndCut",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVBufferedJumpAndCutTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMovementTests;
	for (const bool bExpired : {false, true})
	{
		FMovementWorld Lab;
		Lab.Character->SetLabDoubleJumpEnabled(false);
		Lab.Character->PressJump();
		Lab.Step();
		Lab.Character->ReleaseJump();
		bool bQueued = false;
		bool bRebounded = false;
		for (int32 Index = 0; Index < 180; ++Index)
		{
			const float FeetZ = Lab.Character->GetActorLocation().Z - Lab.Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			if (!bQueued && Lab.Character->GetVelocity().Z < 0 && FeetZ < (bExpired ? 85.0f : 15.0f))
			{
				// A quick tap must remain buffered after its release.
				Lab.Character->PressJump();
				Lab.Character->ReleaseJump();
				bQueued = true;
			}
			Lab.Step();
			if (bQueued && Lab.Character->GetVelocity().Z > 1)
			{
				bRebounded = true;
				break;
			}
			if (bQueued && Lab.Character->GetMVMovement()->IsMovingOnGround()) { break; }
		}
		TestTrue(TEXT("The descending trajectory reached the buffer test point"), bQueued);
		TestEqual(bExpired ? TEXT("An expired buffered press does not jump") : TEXT("A released but valid buffered press jumps once"), bRebounded, !bExpired);
	}

	for (const bool bLatePress : {false, true})
	{
		FMovementWorld Lab;
		TestTrue(TEXT("跳跃缓冲场景开始冲刺"), Lab.Character->RequestDash());
		if (bLatePress) { Lab.Advance(0.09f); }
		Lab.Character->PressJump();
		Lab.Character->ReleaseJump();
		TestFalse(TEXT("冲刺期间只保存意图，不执行跳跃"), Lab.Character->CanExecuteBufferedJump());
		Lab.Advance(0.04f);
		TestEqual(TEXT("冲刺未结束时跳跃次数不变"), Lab.Character->JumpCurrentCount, 0);
		Lab.Advance(0.14f);
		TestEqual(bLatePress ? TEXT("末段按下的有效缓冲在冲刺结束后只跳一次") : TEXT("早按且过期的缓冲不会在冲刺结束后补跳"),
			Lab.Character->JumpCurrentCount, bLatePress ? 1 : 0);
	}

	float PeakHeight[2] = {0, 0};
	for (int32 Held = 0; Held < 2; ++Held)
	{
		FMovementWorld Lab;
		const float StartZ = Lab.Character->GetActorLocation().Z;
		Lab.Character->PressJump();
		Lab.Step();
		if (!Held) { Lab.Character->ReleaseJump(); }
		for (int32 Index = 0; Index < 80; ++Index)
		{
			Lab.Step();
			PeakHeight[Held] = FMath::Max(PeakHeight[Held], static_cast<float>(Lab.Character->GetActorLocation().Z - StartZ));
		}
	}
	TestTrue(TEXT("Short press creates a substantially lower jump than holding"), PeakHeight[0] + 40 < PeakHeight[1]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVDashSweepAndTimingTest,
	"SlayTheSpireDemo.Metroidvania.Movement.DashSweepAndTiming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVDashSweepAndTimingTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMovementTests;
	for (const float FPS : {30.0f, 60.0f, 120.0f})
	{
		FMovementWorld Lab(10000, 1.0f / FPS);
		Lab.Character->GetMVMovement()->SetMovementMode(MOVE_Falling);
		const float StartX = Lab.Character->GetActorLocation().X;
		TestTrue(FString::Printf(TEXT("%.0f FPS dash starts"), FPS), Lab.Character->RequestDash());
		// Capture only the exact dash lifetime; the final simulation step may contain ordinary movement.
		for (int32 Step = 0; Step < FMath::CeilToInt(FPS) && Lab.Character->IsDashing(); ++Step)
		{
			Lab.Step();
		}
		TestFalse(FString::Printf(TEXT("%.0f FPS dash finishes within one second"), FPS), Lab.Character->IsDashing());
		const float Distance = Lab.Character->GetActorLocation().X - StartX;
		TestTrue(FString::Printf(TEXT("%.0f FPS dash stays within duration plus one normal frame"), FPS), Distance >= 209 && Distance <= 210 + 600 / FPS + 2);
		TestTrue(TEXT("Dash ends and starts cooldown"), Lab.Character->GetDashCooldownRemaining() > 0);
		TestTrue(TEXT("Plane constraint keeps depth fixed"), FMath::IsNearlyZero(Lab.Character->GetActorLocation().Y, 0.01));
	}
	for (const float FPS : {30.0f, 60.0f, 120.0f})
	{
		FMovementWorld Lab(10000, 1.0f / FPS);
		Lab.AddBlock(FVector(150, 0, 250), FVector(10, 500, 250));
		TestTrue(TEXT("Dash toward the wall starts"), Lab.Character->RequestDash());
		Lab.Advance(0.2f);
		const float RightEdge = Lab.Character->GetActorLocation().X + Lab.Character->GetCapsuleComponent()->GetScaledCapsuleRadius();
		TestTrue(FString::Printf(TEXT("%.0f FPS swept capsule cannot pass through the wall"), FPS), RightEdge <= 140.1f);
		TestFalse(TEXT("Blocking wall terminates dash"), Lab.Character->IsDashing());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVAirDashCooldownAndResetTest,
	"SlayTheSpireDemo.Metroidvania.Movement.AirDashCooldownAndReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVAirDashCooldownAndResetTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMovementTests;
	FMovementWorld Lab;
	Lab.Character->SetActorLocation(FVector(0, 0, 1000), false, nullptr, ETeleportType::TeleportPhysics);
	Lab.Character->GetMVMovement()->SetMovementMode(MOVE_Falling);
	TestTrue(TEXT("First air dash is accepted"), Lab.Character->RequestDash());
	Lab.Advance(0.17f);
	TestFalse(TEXT("Another dash cannot bypass cooldown"), Lab.Character->RequestDash());
	Lab.Advance(0.51f);
	TestTrue(TEXT("High test position leaves the character airborne past cooldown"), Lab.Character->GetMVMovement()->IsFalling());
	TestFalse(TEXT("A second air dash is refused after cooldown"), Lab.Character->RequestDash());
	TestTrue(TEXT("Character lands normally after the dash"), Lab.WaitForLanding());
	Lab.Advance(0.51f);
	TestTrue(TEXT("Landing restores dash availability after cooldown"), Lab.Character->RequestDash());
	Lab.Character->PressJump();
	Lab.Character->ResetToStart();
	Lab.Advance(0.05f);
	TestFalse(TEXT("Lab reset clears an active dash"), Lab.Character->IsDashing());
	TestEqual(TEXT("Lab reset clears jump budget"), Lab.Character->JumpCurrentCount, 0);
	TestFalse(TEXT("复位同时清除冲刺期间暂存的跳跃"), Lab.Character->CanExecuteBufferedJump());
	TestTrue(TEXT("Lab reset clears cooldown"), FMath::IsNearlyZero(Lab.Character->GetDashCooldownRemaining()));
	Lab.Character->SetLabDashEnabled(false);
	TestFalse(TEXT("Disabled lab dash cannot be requested"), Lab.Character->RequestDash());
	TestFalse(TEXT("直接调用移动组件也不能绕过实验冲刺开关"), Lab.Character->GetMVMovement()->RequestDash(1.0f));
	{
		FMovementWorld LowJump;
		LowJump.TapJump();
		TestTrue(TEXT("Low airborne dash starts"), LowJump.Character->RequestDash());
		TestTrue(TEXT("Low dash lands before cooldown ends"), LowJump.WaitForLanding());
		TestTrue(TEXT("Cooldown remains after landing"), LowJump.Character->GetDashCooldownRemaining() > 0);
		TestFalse(TEXT("Landing cannot bypass the independent cooldown"), LowJump.Character->RequestDash());
	}
	return true;
}

#endif
