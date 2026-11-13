#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "FPS/FPSRifleComponent.h"
#include "FPS/FPSPracticeTarget.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"

namespace
{
struct FFPSWorld
{
	UWorld* World;
	APawn* Owner;
	UFPSRifleComponent* Rifle;
	AFPSPracticeTarget* Target;
	uint64 PreviousFrame = GFrameCounter;
	FFPSWorld()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false);
		World->SetShouldTick(false);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		Owner = World->SpawnActor<APawn>();
		Rifle = NewObject<UFPSRifleComponent>(Owner);
		Owner->AddInstanceComponent(Rifle);
		Rifle->RegisterComponent();
		Target = World->SpawnActor<AFPSPracticeTarget>(FVector(500,0,0),FRotator::ZeroRotator);
		World->InitializeActorsForPlay(FURL());
		World->GetWorldSettings()->NotifyBeginPlay();
		World->BeginPlay();
		// Pawn initialization restores the class default eye height; align after BeginPlay.
		Owner->BaseEyeHeight = 0;
	}
	~FFPSWorld()
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = PreviousFrame;
	}
	void Advance(float Seconds, float FPS=60)
	{
		for (int32 I=0; I<FMath::CeilToInt(Seconds*FPS); ++I)
		{
			World->Tick(LEVELTICK_All,1/FPS);
			++GFrameCounter;
		}
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFPSRifleRules,"SlayTheSpireDemo.FPS.Rifle.CadenceReloadAndEmpty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FFPSRifleRules::RunTest(const FString& Parameters)
{
	for (float FPS : {30.f,60.f,120.f})
	{
		FFPSWorld Lab;
		TestFalse(TEXT("满弹匣不接受换弹"),Lab.Rifle->RequestReload());
		Lab.Rifle->StartFire();
		TestEqual(TEXT("按下立即开一枪"),Lab.Rifle->GetAmmo(),29);
		Lab.Rifle->StopFire();
		Lab.Rifle->StartFire();
		TestEqual(TEXT("快速松按无法绕过射速"),Lab.Rifle->GetAmmo(),29);
		Lab.Advance(1,FPS);
		Lab.Rifle->StopFire();
		const int32 Before = Lab.Rifle->GetAmmo();
		TestEqual(TEXT("一秒按住合计九枪"),Before,21);
		TestEqual(TEXT("每次开火命中靶子一次"),Lab.Target->GetHitCount(),9);
		Lab.Advance(.3f,FPS);
		TestEqual(TEXT("松开停止连射"),Lab.Rifle->GetAmmo(),Before);
		TestTrue(TEXT("部分弹匣接受换弹"),Lab.Rifle->RequestReload());
		TestFalse(TEXT("重复换弹不重置计时"),Lab.Rifle->RequestReload());
		Lab.Rifle->StartFire();
		Lab.Advance(1,FPS);
		TestEqual(TEXT("换弹中不能射击或提前装填"),Lab.Rifle->GetAmmo(),Before);
		Lab.Advance(1.3f,FPS);
		TestFalse(TEXT("无需动画回调也完成换弹"),Lab.Rifle->IsReloading());
		TestEqual(TEXT("换弹仅补足缺失弹药"),Lab.Rifle->GetAmmo(),30);
		TestEqual(TEXT("储备正确扣除"),Lab.Rifle->GetReserveAmmo(),111);
		Lab.Rifle->StartFire();
		Lab.Advance(4,FPS);
		TestEqual(TEXT("弹匣耗尽不会负数"),Lab.Rifle->GetAmmo(),0);
		const int32 Hits = Lab.Target->GetHitCount();
		Lab.Advance(.5f,FPS);
		TestEqual(TEXT("空弹不继续造成命中"),Lab.Target->GetHitCount(),Hits);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFPSRifleOcclusion,"SlayTheSpireDemo.FPS.Rifle.WallBlocksHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FFPSRifleOcclusion::RunTest(const FString& Parameters)
{
	FFPSWorld Lab;
	AActor* Wall = Lab.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
	Wall->SetRootComponent(Box);
	Box->SetBoxExtent(FVector(20,200,200));
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Box->RegisterComponent();
	Wall->SetActorLocation(FVector(200,0,0));
	Lab.Rifle->StartFire();
	Lab.Rifle->StopFire();
	TestEqual(TEXT("墙体挡住靶子"),Lab.Target->GetHitCount(),0);
	TestEqual(TEXT("打墙仍消耗子弹"),Lab.Rifle->GetAmmo(),29);
	return true;
}
#endif
