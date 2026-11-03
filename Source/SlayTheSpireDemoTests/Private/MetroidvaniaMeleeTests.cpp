#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Metroidvania/MVCharacter.h"
#include "Metroidvania/MVCharacterMovementComponent.h"
#include "Metroidvania/MVHealthComponent.h"
#include "Metroidvania/MVMeleeComponent.h"
#include "Components/BoxComponent.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

namespace MetroidvaniaMeleeTests
{

// Keep the same real-world lifecycle as the movement tests, including engine-frame advancement.
struct FMeleeWorld
{

	UWorld* World = nullptr;
	TWeakObjectPtr<AMVCharacter> Character;
	float StepSeconds;
	const uint64 SavedFrameCounter = GFrameCounter;

	explicit FMeleeWorld(float FPS = 120.0f) : StepSeconds(1.0f / FPS)
	{
		World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false);
		World->SetShouldTick(false);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		AddWall(FVector(0, 0, -50), FVector(10000, 500, 50));
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Character = World->SpawnActor<AMVCharacter>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
		Character->GetMVMovement()->bRunPhysicsWithNoController = true;
	}

	~FMeleeWorld()
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = SavedFrameCounter;
	}

	void AddWall(const FVector& Center, const FVector& HalfExtent)
	{
		AActor* Wall = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
		Wall->SetRootComponent(Box);
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionObjectType(ECC_WorldStatic);
		Box->SetGenerateOverlapEvents(false);
		Wall->SetActorLocation(Center);
		Box->RegisterComponent();
	}

	UMVHealthComponent* AddTarget(int32 SpawnId, const FVector& Location, int32 MaxHealth = 3,
		bool bSecondShape = false, float HalfWidth = 20.0f)
	{
		AActor* Target = World->SpawnActor<AActor>();
		for (int32 Index = 0; Index < (bSecondShape ? 2 : 1); ++Index)
		{
			UBoxComponent* Box = NewObject<UBoxComponent>(Target);
			if (Index == 0) { Target->SetRootComponent(Box); }
			else { Box->SetupAttachment(Target->GetRootComponent()); }
			Box->SetBoxExtent(FVector(HalfWidth, 20, 40));
			Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Box->SetCollisionObjectType(ECC_WorldDynamic);
			Box->SetCollisionResponseToAllChannels(ECR_Overlap);
			Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Box->SetGenerateOverlapEvents(false);
			Box->RegisterComponent();
		}
		Target->SetActorLocation(Location);
		UMVHealthComponent* Health = NewObject<UMVHealthComponent>(Target);
		Health->SpawnId = SpawnId;
		Health->MaxHealth = MaxHealth;
		Health->RegisterComponent();
		return Health;
	}

	void Begin()
	{
		World->InitializeActorsForPlay(FURL());
		World->GetWorldSettings()->NotifyBeginPlay();
		World->BeginPlay();
		Advance(0.15f);
	}

	void Tick(float DeltaSeconds, float HorizontalInput = 0.0f)
	{
		if (Character.IsValid()) { Character->MoveHorizontal(HorizontalInput); }
		World->Tick(LEVELTICK_All, DeltaSeconds);
		++GFrameCounter;
	}

	void Advance(float Seconds, float HorizontalInput = 0.0f)
	{
		for (int32 Index = 0; Index < FMath::CeilToInt(Seconds / StepSeconds); ++Index)
		{
			Tick(StepSeconds, HorizontalInput);
		}
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMeleeWindowAndDedupTest,
	"SlayTheSpireDemo.Metroidvania.Melee.WindowAndDedup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMeleeWindowAndDedupTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMeleeTests;
	for (const float FPS : {30.0f, 60.0f, 120.0f})
	{
		FMeleeWorld Lab(FPS);
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90), 3, true);
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("An idle character accepts an attack"), Melee->RequestAttack());
		Lab.Advance(0.04f);
		TestTrue(TEXT("The attack has a real windup phase"), Melee->GetPhase() == EMVMeleePhase::Windup);
		TestEqual(TEXT("Windup cannot damage an overlapping target"), Target->GetHealth(), 3);
		Lab.Advance(0.16f);
		TestEqual(FString::Printf(TEXT("%.0f FPS: active ticks and two target shapes commit one hit"), FPS), Target->GetHealth(), 2);
		TestEqual(TEXT("One target produces one committed identity"), Melee->LastHitSpawnIds.Num(), 1);
		Lab.Advance(0.45f);
		TestFalse(TEXT("Recovery finishes without animation or feedback callbacks"), Melee->IsAttacking());
		TestEqual(TEXT("Finishing recovery cannot repeat damage"), Target->GetHealth(), 2);
		TestTrue(TEXT("The next attack is accepted"), Melee->RequestAttack());
		Lab.Advance(0.21f);
		TestEqual(TEXT("The same target can be hit once by a later attack"), Target->GetHealth(), 1);
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90));
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("A coarse-frame attack starts"), Melee->RequestAttack());
		Lab.Tick(0.24f); // This single step crosses the entire [0.08, 0.18] active interval.
		TestEqual(TEXT("Crossing the complete active window still commits exactly one hit"), Target->GetHealth(), 2);
		TestTrue(TEXT("The coarse step reaches recovery"), Melee->GetPhase() == EMVMeleePhase::Recovery);
		Lab.Advance(0.30f);
		TestFalse(TEXT("The coarse-frame attack completes"), Melee->IsAttacking());
		TestEqual(TEXT("No later tick repeats the crossed-window hit"), Target->GetHealth(), 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMeleeTargetingAndOrderTest,
	"SlayTheSpireDemo.Metroidvania.Melee.TargetingAndStableOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMeleeTargetingAndOrderTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMeleeTests;
	for (const bool bReverseSpawnOrder : {false, true})
	{
		FMeleeWorld Lab;
		UMVHealthComponent* FirstSpawned = Lab.AddTarget(bReverseSpawnOrder ? 102 : 101, FVector(100, -20, 90));
		UMVHealthComponent* SecondSpawned = Lab.AddTarget(bReverseSpawnOrder ? 101 : 102, FVector(140, 20, 90));
		UMVHealthComponent* Behind = Lab.AddTarget(201, FVector(-10, 0, 90), 3, false, 40);
		UMVHealthComponent* TooFar = Lab.AddTarget(202, FVector(300, 0, 90));
		UMVHealthComponent* WrongDepth = Lab.AddTarget(203, FVector(100, 250, 90));
		UMVHealthComponent* MissingId = Lab.AddTarget(0, FVector(110, 0, 90));
		UMVHealthComponent* DuplicateA = Lab.AddTarget(301, FVector(90, 35, 90));
		UMVHealthComponent* DuplicateB = Lab.AddTarget(301, FVector(130, -35, 90));
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("The multi-target attack starts"), Melee->RequestAttack());
		Lab.Advance(0.22f);
		TestEqual(TEXT("The first valid target is damaged"), FirstSpawned->GetHealth(), 2);
		TestEqual(TEXT("The second valid target is damaged"), SecondSpawned->GetHealth(), 2);
		TestEqual(TEXT("Only the two unique valid identities commit"), Melee->LastHitSpawnIds.Num(), 2);
		if (Melee->LastHitSpawnIds.Num() == 2)
		{
			TestEqual(TEXT("The first commit uses the lower explicit SpawnId"), Melee->LastHitSpawnIds[0], 101);
			TestEqual(TEXT("The next commit uses the higher explicit SpawnId"), Melee->LastHitSpawnIds[1], 102);
		}
		TestEqual(TEXT("A collider reaching into the box from behind cannot be hit"), Behind->GetHealth(), 3);
		TestEqual(TEXT("A target beyond the attack range is untouched"), TooFar->GetHealth(), 3);
		TestEqual(TEXT("A target outside the gameplay depth is untouched"), WrongDepth->GetHealth(), 3);
		TestEqual(TEXT("A missing stable identity cannot receive a hit"), MissingId->GetHealth(), 3);
		TestEqual(TEXT("The first duplicate identity is rejected"), DuplicateA->GetHealth(), 3);
		TestEqual(TEXT("The other duplicate identity is also rejected"), DuplicateB->GetHealth(), 3);
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(120, 0, 90));
		Lab.AddWall(FVector(60, 0, 160), FVector(5, 300, 160));
		Lab.Begin();
		TestTrue(TEXT("The attack beside a wall starts"), Lab.Character->GetMelee()->RequestAttack());
		Lab.Advance(0.22f);
		TestEqual(TEXT("A solid visibility blocker prevents damage through a wall"), Target->GetHealth(), 3);
		TestTrue(TEXT("A blocked target produces no committed hit identity"), Lab.Character->GetMelee()->LastHitSpawnIds.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMeleeDashAirAndFacingTest,
	"SlayTheSpireDemo.Metroidvania.Melee.DashAirAndFacing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMeleeDashAirAndFacingTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMeleeTests;
	{
		FMeleeWorld Lab;
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("角色统一入口开始攻击并锁定朝向"), Lab.Character->RequestAttack());
		TestFalse(TEXT("An active attack refuses dash"), Lab.Character->RequestDash());
		TestFalse(TEXT("直接调用移动组件也不能绕过攻击与冲刺互斥"), Lab.Character->GetMVMovement()->RequestDash(1.0f));
		Lab.Advance(0.04f, -1.0f);
		TestTrue(TEXT("The character keeps its facing while attacking"), Lab.Character->GetFacingSign() > 0.0f);
		TestTrue(TEXT("The in-flight attack retains its captured direction"), Melee->GetAttackFacing() > 0.0f);
		TestTrue(TEXT("Attacking does not lock horizontal movement"), Lab.Character->GetActorLocation().X < -1.0f);
		Lab.Advance(0.40f);
		Lab.Tick(Lab.StepSeconds, -1.0f);
		TestTrue(TEXT("Ordinary movement may turn the character after recovery"), Lab.Character->GetFacingSign() < 0.0f);
		TestTrue(TEXT("A dash is accepted after attack recovery"), Lab.Character->RequestDash());
		TestFalse(TEXT("冲刺期间角色攻击入口拒绝请求"), Lab.Character->RequestAttack());
		TestFalse(TEXT("An active dash refuses a new attack"), Melee->RequestAttack());
		TestFalse(TEXT("A rejected dash-time attack does not start an attack"), Melee->IsAttacking());
		Lab.Advance(0.60f);
		TestFalse(TEXT("A dash-time rejected attack is not silently buffered"), Melee->IsAttacking());
	}
	{
		FMeleeWorld Lab;
		Lab.Begin();
		Lab.Character->PressJump();
		Lab.Tick(Lab.StepSeconds);
		Lab.Character->ReleaseJump();
		TestEqual(TEXT("The initial jump spends one jump"), Lab.Character->JumpCurrentCount, 1);
		TestTrue(TEXT("An airborne character can attack"), Lab.Character->GetMelee()->RequestAttack());
		Lab.Advance(0.02f, 1.0f);
		TestEqual(TEXT("An air attack preserves the spent jump"), Lab.Character->JumpCurrentCount, 1);
		Lab.Character->PressJump();
		Lab.Tick(Lab.StepSeconds);
		Lab.Character->ReleaseJump();
		TestEqual(TEXT("Double jump remains available while attacking"), Lab.Character->JumpCurrentCount, 2);
		TestTrue(TEXT("Double jump during attack still gives upward motion"), Lab.Character->GetVelocity().Z > 0.0f);
		Lab.Character->PressJump();
		Lab.Tick(Lab.StepSeconds);
		Lab.Character->ReleaseJump();
		TestEqual(TEXT("Attacking cannot grant a third jump"), Lab.Character->JumpCurrentCount, 2);
	}
	{
		FMeleeWorld Lab;
		Lab.Begin();
		Lab.Character->SetActorLocation(FVector(0, 0, 1000), false, nullptr, ETeleportType::TeleportPhysics);
		Lab.Character->GetMVMovement()->SetMovementMode(MOVE_Falling);
		TestTrue(TEXT("The first air dash is accepted"), Lab.Character->RequestDash());
		Lab.Advance(0.17f);
		TestTrue(TEXT("Attack becomes available after the air dash ends"), Lab.Character->GetMelee()->RequestAttack());
		Lab.Advance(0.60f);
		TestTrue(TEXT("The test character is still airborne"), Lab.Character->GetMVMovement()->IsFalling());
		TestTrue(TEXT("The independent dash cooldown has elapsed"), FMath::IsNearlyZero(Lab.Character->GetDashCooldownRemaining()));
		TestFalse(TEXT("An air attack does not restore the spent air dash"), Lab.Character->RequestDash());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMeleeBufferAndResetTest,
	"SlayTheSpireDemo.Metroidvania.Melee.BufferAndReset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMeleeBufferAndResetTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMeleeTests;
	for (const bool bValidBuffer : {false, true})
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90), 10);
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("The buffer scenario attack starts"), Melee->RequestAttack());
		Lab.Advance(bValidBuffer ? 0.27f : 0.02f);
		Melee->RequestAttack();
		Melee->RequestAttack(); // Multiple clicks store one pending intent, not a queue.
		Lab.Advance(0.90f);
		TestEqual(bValidBuffer ? TEXT("A valid late buffer adds exactly one attack") : TEXT("An early expired press cannot create a delayed attack"),
			Target->GetHealth(), bValidBuffer ? 8 : 9);
		TestFalse(TEXT("Buffered attacks eventually return to idle"), Melee->IsAttacking());
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90), 10);
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("An attack before reset starts"), Melee->RequestAttack());
		Lab.Advance(0.02f);
		Melee->RequestAttack();
		Lab.Character->ResetToStart();
		Lab.Advance(0.60f);
		TestFalse(TEXT("Reset clears both current attack and pending input"), Melee->IsAttacking());
		TestEqual(TEXT("A pre-active reset cannot leave a ghost hit"), Target->GetHealth(), 10);
		TestTrue(TEXT("Attack is usable after reset"), Melee->RequestAttack());
		Lab.Advance(0.12f);
		TestEqual(TEXT("The fresh attack commits damage"), Target->GetHealth(), 9);
		Lab.Character->ResetToStart();
		TestTrue(TEXT("Another reset clears active attack ownership"), Melee->RequestAttack());
		Lab.Advance(0.22f);
		TestEqual(TEXT("Reset clears old per-attack hit deduplication"), Target->GetHealth(), 8);
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90));
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		Melee->OnAttackStarted.AddDynamic(Lab.Character.Get(), &AMVCharacter::ResetToStart);
		TestTrue(TEXT("攻击开始监听者可以同步复位"), Lab.Character->RequestAttack());
		Lab.Advance(0.60f);
		TestEqual(TEXT("开始回调内复位不会留下幽灵命中"), Target->GetHealth(), 3);
		Melee->OnAttackStarted.RemoveDynamic(Lab.Character.Get(), &AMVCharacter::ResetToStart);
		TestTrue(TEXT("同步取消后新请求无需等待旧攻击"), Lab.Character->RequestAttack());
		Lab.Advance(0.12f);
		TestEqual(TEXT("同步取消后的新攻击正常提交"), Target->GetHealth(), 2);
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90));
		Lab.Begin();
		UMVMeleeComponent* Melee = Lab.Character->GetMelee();
		TestTrue(TEXT("EndPlay 场景先接受攻击"), Lab.Character->RequestAttack());
		Melee->RequestAttack();
		Lab.Character->PressJump();
		Lab.Character->MoveHorizontal(1.0f);
		Lab.Character->EndPlay(EEndPlayReason::RemovedFromWorld);
		TestTrue(TEXT("EndPlay 测试角色仍是有效对象，未依赖 Destroy 拦截"), Lab.Character.IsValid());
		TestTrue(TEXT("EndPlay 清理攻击、跳跃意图和移动输入"), !Melee->IsAttacking()
			&& !Lab.Character->CanExecuteBufferedJump() && Lab.Character->GetPendingMovementInputVector().IsNearlyZero());
		TestFalse(TEXT("EndPlay 后角色攻击入口保持关闭"), Lab.Character->RequestAttack());
		TestFalse(TEXT("EndPlay 后组件攻击入口也保持关闭"), Melee->RequestAttack());
		TestFalse(TEXT("EndPlay 后组件冲刺入口也保持关闭"), Lab.Character->GetMVMovement()->RequestDash(1.0f));
		Lab.Character->ResetToStart();
		Lab.Character->PressJump();
		Lab.Advance(0.60f);
		TestEqual(TEXT("EndPlay 后复位或新输入不能重开旧命中"), Target->GetHealth(), 3);
		TestFalse(TEXT("EndPlay 后复位不会重新开放角色冲刺准入"), Lab.Character->CanRequestDash());
	}
	{
		FMeleeWorld Lab;
		UMVHealthComponent* Target = Lab.AddTarget(101, FVector(100, 0, 90));
		Lab.Begin();
		TestTrue(TEXT("The teardown attack starts"), Lab.Character->GetMelee()->RequestAttack());
		Lab.Character->GetMelee()->RequestAttack();
		Lab.Character->Destroy();
		Lab.Advance(0.60f);
		TestEqual(TEXT("Destroyed attack owners cannot deliver pending hits"), Target->GetHealth(), 3);
	}
	return true;
}

#endif
