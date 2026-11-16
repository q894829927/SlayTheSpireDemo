#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "NetMovement/NMCharacter.h"
#include "NetMovement/NMCharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

namespace
{
struct FMovementLab
{
	UWorld* World;
	ANMCharacter* Character;
	UNMCharacterMovementComponent* Movement;
	UBoxComponent* Floor;
	uint64 PreviousFrame = GFrameCounter;
	FMovementLab()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false);
		World->SetShouldTick(false);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		Floor = Box(FVector(0,0,-25), FVector(10000,2000,25));
		Character = World->SpawnActor<ANMCharacter>(FVector(0,0,96), FRotator::ZeroRotator);
		Movement = CastChecked<UNMCharacterMovementComponent>(Character->GetCharacterMovement());
		Movement->bRunPhysicsWithNoController = true;
		World->InitializeActorsForPlay(FURL());
		World->GetWorldSettings()->NotifyBeginPlay();
		World->BeginPlay();
		Advance(.2f);
	}
	~FMovementLab()
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = PreviousFrame;
	}
	UBoxComponent* Box(FVector Center, FVector Extent)
	{
		AActor* Actor = World->SpawnActor<AActor>();
		UBoxComponent* Component = NewObject<UBoxComponent>(Actor);
		Actor->SetRootComponent(Component);
		Component->SetBoxExtent(Extent);
		Component->SetCollisionProfileName(TEXT("BlockAll"));
		Component->RegisterComponent();
		Actor->SetActorLocation(Center);
		return Component;
	}
	void Advance(float Seconds, float FPS=60, FVector Input=FVector::ZeroVector)
	{
		const int32 Steps = FMath::RoundToInt(Seconds*FPS);
		for (int32 Index=0; Index<Steps; ++Index)
		{
			Character->AddMovementInput(Input, 1, true);
			World->Tick(LEVELTICK_All, Seconds/Steps);
			++GFrameCounter;
		}
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMMovementRules, "SlayTheSpireDemo.NetMovement.SprintSlideAndLowCeiling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMMovementRules::RunTest(const FString& Parameters)
{
	for (float FPS : {30.f,60.f,120.f})
	{
		FMovementLab Lab;
		Lab.Movement->SetSprintIntent(true);
		Lab.Advance(1,FPS,FVector::ForwardVector);
		TestTrue(TEXT("冲刺沿用 Walking"), Lab.Movement->IsWalking());
		TestTrue(TEXT("冲刺达到配置速度"), FMath::IsNearlyEqual(Lab.Movement->Velocity.Size2D(), Lab.Movement->SprintSpeed, 2));
		Lab.Movement->SetSlideIntent(true);
		Lab.Advance(.1f,FPS,FVector::ForwardVector);
		TestTrue(TEXT("达到速度后进入滑铲"), Lab.Movement->IsSliding());
		TestTrue(TEXT("滑铲降低真实碰撞胶囊"), Lab.Character->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() <= 48.1f);
		const float InitialSlideSpeed = Lab.Movement->Velocity.Size2D();
		Lab.Advance(.5f,FPS,FVector::ForwardVector);
		TestTrue(TEXT("持续前进输入仍按摩擦减速"), Lab.Movement->Velocity.Size2D() < InitialSlideSpeed-50);
		const FVector Position = Lab.Character->GetActorLocation();
		UBoxComponent* Ceiling = Lab.Box(FVector(Position.X,Position.Y,140), FVector(1500,300,20));
		Lab.Movement->SetSlideIntent(false);
		Lab.Advance(.2f,FPS);
		TestFalse(TEXT("松开 Ctrl 退出滑铲"), Lab.Movement->IsSliding());
		TestTrue(TEXT("低顶下不能强行站起"), Lab.Character->bIsCrouched);
		TestTrue(TEXT("低顶下不会因 Shift 加速"), Lab.Movement->GetMaxSpeed() <= 180);
		Ceiling->GetOwner()->Destroy();
		Lab.Advance(.2f,FPS);
		TestFalse(TEXT("空间恢复后自动站起"), Lab.Character->bIsCrouched);
		TestTrue(TEXT("恢复后按仍然按住的 Shift 冲刺"), Lab.Movement->IsSprinting());
		Lab.Movement->SetSprintIntent(false);
		TestEqual(TEXT("松开 Shift 恢复普通最大速度"),Lab.Movement->GetMaxSpeed(),420.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMCollisionRules, "SlayTheSpireDemo.NetMovement.SlideCollisionAndFalling",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMCollisionRules::RunTest(const FString& Parameters)
{
	FMovementLab Lab;
	UBoxComponent* Wall = Lab.Box(FVector(650,0,150),FVector(20,300,150));
	Lab.Movement->SetSprintIntent(true);
	Lab.Advance(.7f,60,FVector::ForwardVector);
	Lab.Movement->SetSlideIntent(true);
	Lab.Advance(.5f,60,FVector::ForwardVector);
	TestTrue(TEXT("滑铲 Sweep 被墙阻挡"),Lab.Character->GetActorLocation().X<=596.1);
	TestTrue(TEXT("撞墙后没有持续穿透速度"),Lab.Movement->Velocity.Size2D()<10);
	Wall->GetOwner()->Destroy();
	Lab.Floor->SetBoxExtent(FVector(1100,2000,25));
	Lab.Movement->SetSlideIntent(false);
	Lab.Advance(.7f,60,FVector::ForwardVector);
	Lab.Movement->SetSlideIntent(true);
	Lab.Advance(.45f,60,FVector::ForwardVector);
	TestTrue(TEXT("滑铲离开地面切换 Falling"),Lab.Movement->IsFalling());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMSavedMoveRules, "SlayTheSpireDemo.NetMovement.SavedMoveIntentReplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMSavedMoveRules::RunTest(const FString& Parameters)
{
	FMovementLab Lab;
	FNetworkPredictionData_Client_NM ClientData(*Lab.Movement);
	FSavedMovePtr Saved = ClientData.AllocateNewMove();
	Lab.Movement->SetSprintIntent(true);
	Lab.Movement->SetSlideIntent(true);
	Saved->SetMoveFor(Lab.Character,1.f/60,FVector::ForwardVector,ClientData);
	Lab.Movement->SetSprintIntent(false);
	Lab.Movement->SetSlideIntent(false);
	Lab.Movement->UpdateFromCompressedFlags(Saved->GetCompressedFlags());
	TestTrue(TEXT("移动包标志恢复冲刺意图"),Lab.Movement->bWantsToSprint);
	TestTrue(TEXT("移动包标志恢复滑铲意图"),Lab.Movement->bWantsToSlide);
	FSavedMovePtr Different = ClientData.AllocateNewMove();
	Different->Clear();
	TestFalse(TEXT("状态切换不能合并移动"),Saved->CanCombineWith(Different,Lab.Character,.125f));
	Lab.Movement->SetSprintIntent(false);
	Lab.Movement->SetSlideIntent(false);
	Lab.Movement->SetMovementMode(MOVE_Falling);
	Saved->PrepMoveFor(Lab.Character);
	TestTrue(TEXT("校正后重放恢复原输入"),Lab.Movement->bWantsToSprint && Lab.Movement->bWantsToSlide);
	TestTrue(TEXT("重放输入不会覆盖权威空中模式"),Lab.Movement->IsFalling());
	Saved->Clear();
	TestEqual(TEXT("回收移动清空自定义标志"),uint8(Saved->GetCompressedFlags() & (FSavedMove_Character::FLAG_Custom_0|FSavedMove_Character::FLAG_Custom_1)),uint8(0));
	return true;
}
#endif
