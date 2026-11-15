#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "NetMovement/NMCharacter.h"
#include "NetMovement/NMCharacterMovementComponent.h"
#include "NetMovement/NMCombatComponent.h"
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
	Lab.Movement->SetCombatMovementLocked(true);
	Saved->PrepMoveFor(Lab.Character);
	TestTrue(TEXT("校正后重放恢复原输入"),Lab.Movement->bWantsToSprint && Lab.Movement->bWantsToSlide);
	TestTrue(TEXT("重放输入不会覆盖权威空中模式"),Lab.Movement->IsFalling());
	TestTrue(TEXT("移动重放不覆盖已确认的战斗限制"),Lab.Movement->bCombatMovementLocked);
	Saved->Clear();
	TestEqual(TEXT("回收移动清空自定义标志"),uint8(Saved->GetCompressedFlags() & (FSavedMove_Character::FLAG_Custom_0|FSavedMove_Character::FLAG_Custom_1)),uint8(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMCombatLifecycle, "SlayTheSpireDemo.NetMovement.CombatLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMCombatLifecycle::RunTest(const FString& Parameters)
{
	FMovementLab Lab;
	Lab.Movement->SetSprintIntent(true);
	Lab.Advance(.9f,60,FVector::ForwardVector);
	Lab.Movement->SetSlideIntent(true);
	Lab.Advance(.1f,60,FVector::ForwardVector);
	TestTrue(TEXT("前置条件：角色处于滑铲"),Lab.Movement->IsSliding());
	UNMCombatComponent* Combat = Lab.Character->Combat;
	Combat->RequestAttack();
	TestTrue(TEXT("地面滑铲能够请求攻击"),Combat->IsAttacking());
	TestFalse(TEXT("攻击立即退出滑铲"),Lab.Movement->IsSliding());
	TestFalse(TEXT("攻击使用站姿胶囊"),Lab.Character->bIsCrouched);
	TestEqual(TEXT("攻击期间移动输入加速度为零"),Lab.Movement->GetMaxAcceleration(),0.f);
	TestFalse(TEXT("攻击期间不能跳跃覆盖根运动"),Lab.Character->CanJump());
	const int32 Sequence = Combat->Action.Sequence;
	Combat->RequestAttack();
	TestEqual(TEXT("攻击中重复请求不会重启或递增序号"),Combat->Action.Sequence,Sequence);
	const FVector Start = Lab.Character->GetActorLocation();
	Lab.Movement->SetSlideIntent(false);
	Lab.Advance(2.f,60,FVector::ForwardVector);
	const float Distance = Lab.Character->GetActorLocation().X-Start.X;
	TestTrue(TEXT("持续前进键下仍使用约 150cm 根位移"),Distance>120 && Distance<250);
	TestFalse(TEXT("正常结束解除攻击"),Combat->IsAttacking());
	TestEqual(TEXT("记录正常结束原因"),Combat->Action.EndReason,ENMAttackEnd::Completed);
	TestTrue(TEXT("结束恢复当前 Shift 冲刺意图"),Lab.Movement->IsSprinting());
	Combat->RequestAttack();
	Lab.Advance(.3f);
	Lab.Movement->SetMovementMode(MOVE_Falling);
	Combat->RequestCancel();
	TestFalse(TEXT("取消解除移动限制"),Lab.Movement->bCombatMovementLocked);
	TestTrue(TEXT("取消不将空中角色强制设为 Walking"),Lab.Movement->IsFalling());
	TestFalse(TEXT("取消停止根运动 Montage"),Lab.Character->IsPlayingRootMotion());
	const int32 AirSequence = Combat->Action.Sequence;
	Combat->RequestAttack();
	TestEqual(TEXT("服务端拒绝空中攻击"),Combat->Action.Sequence,AirSequence);
	Lab.Movement->SetMovementMode(MOVE_Walking);
	Lab.Movement->StopMovementImmediately();
	Lab.Movement->SetSlideIntent(true);
	Lab.Advance(.1f);
	const FVector Position = Lab.Character->GetActorLocation();
	Lab.Box(FVector(Position.X,Position.Y,140),FVector(100,100,20));
	Combat->RequestAttack();
	TestEqual(TEXT("低顶无法站起时拒绝攻击"),Combat->Action.Sequence,AirSequence);
	TestTrue(TEXT("攻击被拒绝后仍保留低顶蹲姿"),Lab.Character->bIsCrouched);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMCombatHits, "SlayTheSpireDemo.NetMovement.ServerHitAndInterrupt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMCombatHits::RunTest(const FString& Parameters)
{
	FMovementLab Lab;
	ANMCharacter* Target = Lab.World->SpawnActor<ANMCharacter>(FVector(230,0,96),FRotator::ZeroRotator);
	Target->GetCharacterMovement()->bRunPhysicsWithNoController = true;
	Target->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Lab.Advance(.2f);
	TestTrue(TEXT("前置条件：无控制器测试目标已初始化贴地模式"),Target->GetCharacterMovement()->IsMovingOnGround());
	Lab.Character->Combat->RequestAttack();
	Lab.Advance(.3f);
	Target->Combat->RequestAttack();
	TestTrue(TEXT("前置条件：受击者正在攻击"),Target->Combat->IsAttacking());
	Lab.Advance(1.1f);
	TestEqual(TEXT("真实手部 Sweep 命中只结算一次"),Target->Combat->HitsReceived,1);
	TestEqual(TEXT("攻击者记录一次命中"),Lab.Character->Combat->HitsDealt,1);
	TestEqual(TEXT("服务端扣除配置伤害"),Target->Combat->Health,90.f);
	TestFalse(TEXT("命中中断目标攻击"),Target->Combat->IsAttacking());
	TestEqual(TEXT("中断原因保留"),Target->Combat->Action.EndReason,ENMAttackEnd::Interrupted);
	TestFalse(TEXT("受击解除目标移动限制"),CastChecked<UNMCharacterMovementComponent>(Target->GetCharacterMovement())->bCombatMovementLocked);
	TestTrue(TEXT("命中产生真实离地反应"),Target->GetCharacterMovement()->IsFalling());
	Lab.Advance(1.2f);
	TestEqual(TEXT("同一序号后续帧不重复伤害"),Target->Combat->HitsReceived,1);
	TestTrue(TEXT("受击后落地恢复贴地移动"),Target->GetCharacterMovement()->IsMovingOnGround());
	return true;
}
#endif
