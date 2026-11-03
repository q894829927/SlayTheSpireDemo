#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Metroidvania/MVAnimInstance.h"
#include "Metroidvania/MVCharacter.h"
#include "Metroidvania/MVCharacterMovementComponent.h"
#include "Metroidvania/MVCharacterVisualComponent.h"
#include "Metroidvania/MVGameMode.h"
#include "Metroidvania/MVHealthComponent.h"
#include "Metroidvania/MVMeleeComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

namespace MetroidvaniaMannyTests
{

// Use the proven Movement/Melee world lifecycle. Refresh animation without a render viewport.
struct FMannyWorld
{

	UWorld* World = nullptr;
	AMVCharacter* Character = nullptr;
	const uint64 SavedFrameCounter = GFrameCounter;
	static constexpr float StepSeconds = 1.0f / 60.0f;

	FMannyWorld()
	{
		World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false);
		World->SetShouldTick(false);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		AActor* Floor = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Floor);
		Floor->SetRootComponent(Box);
		Box->SetBoxExtent(FVector(10000, 500, 50));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionObjectType(ECC_WorldStatic);
		Box->SetGenerateOverlapEvents(false);
		Floor->SetActorLocation(FVector(0, 0, -50));
		Box->RegisterComponent();
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Character = World->SpawnActor<AMVCharacter>(FVector(0, 0, 100), FRotator::ZeroRotator, Spawn);
		Character->GetMVMovement()->bRunPhysicsWithNoController = true;
		Character->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}

	~FMannyWorld()
	{
		World->BeginTearingDown();
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
		GFrameCounter = SavedFrameCounter;
	}

	UMVHealthComponent* AddTarget()
	{
		AActor* Target = World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Target);
		Target->SetRootComponent(Box);
		Box->SetBoxExtent(FVector(20, 20, 40));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionObjectType(ECC_WorldDynamic);
		Box->SetCollisionResponseToAllChannels(ECR_Overlap);
		Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Box->SetGenerateOverlapEvents(false);
		Target->SetActorLocation(FVector(100, 0, 90));
		Box->RegisterComponent();
		UMVHealthComponent* Health = NewObject<UMVHealthComponent>(Target);
		Health->SpawnId = 101;
		Health->MaxHealth = 3;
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

	void Advance(float Seconds, float HorizontalInput = 0.0f)
	{
		for (int32 Index = 0; Index < FMath::CeilToInt(Seconds / StepSeconds); ++Index)
		{
			Character->MoveHorizontal(HorizontalInput);
			World->Tick(LEVELTICK_All, StepSeconds);
			++GFrameCounter;
		}
	}

	USceneComponent* FindSceneComponent(FName Name) const
	{
		TArray<USceneComponent*> Components;
		Character->GetComponents(Components);
		for (USceneComponent* Component : Components)
		{
			if (Component->GetFName() == Name) { return Component; }
		}
		return nullptr;
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMannyAssemblyTest,
	"SlayTheSpireDemo.Metroidvania.Manny.NativeAssembly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMannyAssemblyTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMannyTests;
	USkeletalMesh* ExpectedMesh = LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	USkeleton* ExpectedSkeleton = LoadObject<USkeleton>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Meshes/SK_Mannequin.SK_Mannequin"));
	if (!TestNotNull(TEXT("真实 Manny 模板网格可载入"), ExpectedMesh)
		|| !TestNotNull(TEXT("真实模板骨架可载入"), ExpectedSkeleton)) { return false; }
	TestTrue(TEXT("Manny 使用迁入的共同骨架"), ExpectedMesh->GetSkeleton() == ExpectedSkeleton);
	for (const TCHAR* Path : {
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/MM_Idle.MM_Idle"),
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"),
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Jump.MM_Jump"),
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Fall_Loop.MM_Fall_Loop"),
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Land.MM_Land"),
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/Unarmed/Jump/MM_Dash.MM_Dash")})
	{
		UAnimSequence* Sequence = LoadObject<UAnimSequence>(nullptr, Path);
		if (TestNotNull(FString::Printf(TEXT("实际动画可载入：%s"), Path), Sequence))
		{
			TestTrue(TEXT("动画与 Manny 使用相同骨架且有实际时长"),
				Sequence->GetSkeleton() == ExpectedSkeleton && Sequence->GetPlayLength() > 0.0f);
		}
	}
	UClass* CharacterBlueprint = LoadClass<AMVCharacter>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter.BP_MVCharacter_C"));
	if (!TestNotNull(TEXT("Manny 目录的角色蓝图生成类可载入"), CharacterBlueprint)) { return false; }
	TestTrue(TEXT("角色蓝图直接继承原生 MVCharacter"), CharacterBlueprint->GetSuperClass() == AMVCharacter::StaticClass());
	TestTrue(TEXT("原生 GameMode 默认生成角色蓝图"), GetDefault<AMVGameMode>()->DefaultPawnClass.Get() == CharacterBlueprint);
	FMannyWorld Lab;
	Lab.Begin();
	USkeletalMeshComponent* Mesh = Lab.Character->GetMesh();
	TestTrue(TEXT("原生角色实例装配 Manny 网格"), Mesh->GetSkeletalMeshAsset() == ExpectedMesh);
	UMVAnimInstance* Animation = Cast<UMVAnimInstance>(Mesh->GetAnimInstance());
	if (!TestNotNull(TEXT("角色实际初始化原生 MV 动画实例"), Animation)) { return false; }
	UClass* ExpectedAnimation = LoadClass<UMVAnimInstance>(nullptr,
		TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter.ABP_MVCharacter_C"));
	if (!TestNotNull(TEXT("真正的角色 AnimBP 生成类可载入"), ExpectedAnimation)) { return false; }
	TestTrue(TEXT("实际动画类精确匹配 AnimBP，不能只依赖原生基类转换"), Animation->GetClass() == ExpectedAnimation);
	TestTrue(TEXT("实际 AnimBP 包含可执行的 Locomotion 状态机"), Animation->GetStateMachineIndex(TEXT("Locomotion")) != INDEX_NONE);
	for (UAnimSequence* Sequence : {Animation->IdleAnimation.Get(), Animation->RunAnimation.Get(),
		Animation->JumpAnimation.Get(), Animation->FallAnimation.Get(), Animation->LandAnimation.Get(), Animation->DashAnimation.Get()})
	{
		if (TestNotNull(TEXT("实际动画实例强持有各状态所需序列"), Sequence))
		{
			TestTrue(TEXT("实例绑定的序列与角色骨架一致"), Sequence->GetSkeleton() == ExpectedSkeleton);
		}
	}
	TestTrue(TEXT("动画提取并忽略 Root Motion，不拥有移动权限"), Animation->RootMotionMode == ERootMotionMode::IgnoreRootMotion);
	TestTrue(TEXT("骨骼表现不参与碰撞或物理模拟"),
		Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision && !Mesh->IsSimulatingPhysics());
	TestTrue(TEXT("骨架存在右手挂点"), Mesh->DoesSocketExist(TEXT("hand_r")));
	USceneComponent* Sword = Lab.FindSceneComponent(TEXT("MVSword"));
	if (TestNotNull(TEXT("真实实例已创建剑组件"), Sword))
	{
		TestTrue(TEXT("剑固定附在骨骼右手，不再挂粗模关节"),
			Sword->GetAttachParent() == Mesh && Sword->GetAttachSocketName() == TEXT("hand_r"));
	}
	for (const TCHAR* Name : {TEXT("MVPelvis"), TEXT("MVChest"), TEXT("MVHelmet"),
		TEXT("MVNearUpperArm"), TEXT("MVFarUpperArm"), TEXT("MVNearThigh"), TEXT("MVFarThigh")})
	{
		TestNull(FString::Printf(TEXT("旧粗模体块已移除：%s"), Name), Lab.FindSceneComponent(FName(Name)));
	}
	TArray<UStaticMeshComponent*> Cosmetics;
	Lab.Character->GetComponents(Cosmetics);
	for (UStaticMeshComponent* Cosmetic : Cosmetics)
	{
		TestTrue(TEXT("剑及特效几何不扩大玩法碰撞"), Cosmetic->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	}
	const FVector Before = Lab.Character->GetActorLocation();
	Lab.Advance(0.3f);
	TestTrue(TEXT("空闲动画不会平移胶囊"), Lab.Character->GetActorLocation().Equals(Before, 0.1f));
	Lab.Advance(0.2f, 1.0f);
	TestTrue(TEXT("原生动画实际消费移动快照并进入跑动状态"),
		Animation->GroundSpeed > 10.0f && Animation->LocomotionState == TEXT("Run"));
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AMVCharacter* BlueprintCharacter = Lab.World->SpawnActor<AMVCharacter>(CharacterBlueprint,
		FVector(1000, 0, 100), FRotator::ZeroRotator, Spawn);
	if (TestNotNull(TEXT("独立位置可实际生成角色蓝图实例"), BlueprintCharacter))
	{
		BlueprintCharacter->GetMVMovement()->bRunPhysicsWithNoController = true;
		Lab.Advance(0.15f);
		TestTrue(TEXT("蓝图实例 Tick 后使用 Manny 副本网格"), BlueprintCharacter->GetMesh()->GetSkeletalMeshAsset() == ExpectedMesh);
		TestNotNull(TEXT("蓝图实例 Tick 后实际初始化原生 MV 动画"),
			Cast<UMVAnimInstance>(BlueprintCharacter->GetMesh()->GetAnimInstance()));
		TestTrue(TEXT("角色 BP 的实例也使用精确的 AnimBP 生成类"),
			BlueprintCharacter->GetMesh()->GetAnimInstance()
			&& BlueprintCharacter->GetMesh()->GetAnimInstance()->GetClass() == ExpectedAnimation);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMannyMissingPresentationTest,
	"SlayTheSpireDemo.Metroidvania.Manny.MissingPresentationCannotGateGameplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMannyMissingPresentationTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMannyTests;
	FMannyWorld Lab;
	UMVHealthComponent* Target = Lab.AddTarget();
	Lab.Begin();
	// Fault injection uses existing component APIs; the cosmetic tick still runs.
	Lab.Character->GetMesh()->SetAnimInstanceClass(nullptr);
	Lab.Character->GetMesh()->SetSkeletalMeshAsset(nullptr);
	TArray<UStaticMeshComponent*> Cosmetics;
	Lab.Character->GetComponents(Cosmetics);
	for (UStaticMeshComponent* Cosmetic : Cosmetics) { Cosmetic->SetStaticMesh(nullptr); }
	TestTrue(TEXT("缺少动画与网格时仍接受攻击"), Lab.Character->GetMelee()->RequestAttack());
	Lab.Advance(0.12f);
	TestEqual(TEXT("没有动画回调仍按真实生效窗口提交伤害"), Target->GetHealth(), 2);
	Lab.Advance(0.4f);
	TestFalse(TEXT("缺失表现不会卡住攻击后摇"), Lab.Character->GetMelee()->IsAttacking());
	const float BeforeX = Lab.Character->GetActorLocation().X;
	Lab.Advance(0.2f, 1.0f);
	TestTrue(TEXT("缺失人物和武器网格后 CharacterMovement 仍推进"), Lab.Character->GetActorLocation().X > BeforeX + 10.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVMannyResetPresentationTest,
	"SlayTheSpireDemo.Metroidvania.Manny.ResetClearsPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVMannyResetPresentationTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMannyTests;
	FMannyWorld Lab;
	UMVHealthComponent* Target = Lab.AddTarget();
	Lab.Begin();
	UMVCharacterVisualComponent* Visual = Lab.Character->FindComponentByClass<UMVCharacterVisualComponent>();
	UMVAnimInstance* Animation = Cast<UMVAnimInstance>(Lab.Character->GetMesh()->GetAnimInstance());
	if (!TestNotNull(TEXT("角色有实际表现组件"), Visual)
		|| !TestNotNull(TEXT("角色有实际原生动画实例"), Animation)) { return false; }
	TestTrue(TEXT("复位场景开始攻击"), Lab.Character->GetMelee()->RequestAttack());
	Lab.Advance(0.12f);
	TestEqual(TEXT("复位发生在已命中的真实攻击中"), Target->GetHealth(), 2);
	EMVMeleePhase PosePhase = EMVMeleePhase::Idle;
	float PoseProgress = 0.0f;
	Visual->GetAttackPose(PosePhase, PoseProgress);
	TestTrue(TEXT("复位前表现确实处于攻击姿态"), PosePhase != EMVMeleePhase::Idle);
	Lab.Character->ResetToStart();
	Visual->GetAttackPose(PosePhase, PoseProgress);
	TestTrue(TEXT("R 同步清理命中停顿及攻击姿态缓存"), PosePhase == EMVMeleePhase::Idle && FMath::IsNearlyZero(PoseProgress));
	TestTrue(TEXT("R 同步清理原生动画的攻击状态"),
		Animation->AttackPhase == EMVMeleePhase::Idle && FMath::IsNearlyZero(Animation->AttackProgress));
	TArray<UStaticMeshComponent*> Cosmetics;
	Lab.Character->GetComponents(Cosmetics);
	for (UStaticMeshComponent* Cosmetic : Cosmetics)
	{
		const FString Name = Cosmetic->GetName();
		if (Name.StartsWith(TEXT("MVArc")) || Name.StartsWith(TEXT("MVSpark")))
		{
			TestFalse(TEXT("R 立即隐藏刀光和命中火花"), Cosmetic->IsVisible());
		}
	}
	TestTrue(TEXT("清理表现后无需等待动画即可再次攻击"), Lab.Character->GetMelee()->RequestAttack());
	Lab.Advance(0.22f);
	TestEqual(TEXT("复位后的下一刀正常命中，没有残留补刀"), Target->GetHealth(), 1);
	Lab.Advance(0.3f);
	TestFalse(TEXT("再次攻击可自然结束"), Lab.Character->GetMelee()->IsAttacking());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMVAnimBlueprintStateTest,
	"SlayTheSpireDemo.Metroidvania.Manny.AnimBlueprintTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMVAnimBlueprintStateTest::RunTest(const FString& Parameters)
{
	using namespace MetroidvaniaMannyTests;
	FMannyWorld Lab;
	Lab.Begin();
	USkeletalMeshComponent* Mesh = Lab.Character->GetMesh();
	UMVAnimInstance* Animation = Cast<UMVAnimInstance>(Mesh->GetAnimInstance());
	if (!TestNotNull(TEXT("状态机测试取得实际动画实例"), Animation)) { return false; }
	const int32 Machine = Animation->GetStateMachineIndex(TEXT("Locomotion"));
	if (!TestTrue(TEXT("运行实例拥有烘焙后的状态机"), Machine != INDEX_NONE)) { return false; }
	auto State = [&]() { return Animation->GetCurrentStateName(Machine); };
	auto CheckRoot = [&]()
	{
		const FTransform Root = Mesh->GetSocketTransform(TEXT("root"), RTS_Component);
		TestTrue(TEXT("实际动画输出根骨平移保持参考原点"), Root.GetLocation().IsNearlyZero(0.05f));
		TestTrue(TEXT("实际动画输出根骨旋转保持参考姿势"), Root.GetRotation().Equals(FQuat::Identity, 0.001f));
	};
	TestEqual(TEXT("站稳后进入 Grounded"), State(), FName(TEXT("Grounded")));
	const int32 JumpBefore = Animation->JumpSerial;
	Lab.Character->PressJump();
	Lab.Advance(0.05f);
	TestEqual(TEXT("实际起跳进入 Jump 状态"), State(), FName(TEXT("Jump")));
	TestTrue(TEXT("成功起跳更新只读序号"), Animation->JumpSerial != JumpBefore);
	Lab.Character->ReleaseJump();
	const int32 FirstJump = Animation->JumpSerial;
	Lab.Character->PressJump();
	Lab.Advance(0.035f);
	TestEqual(TEXT("上升期间二段跳进入独立状态并重播"), State(), FName(TEXT("DoubleJump")));
	TestTrue(TEXT("二段跳有新的成功序号且动作时间重新开始"),
		Animation->JumpSerial != FirstJump && Animation->JumpAnimationTime < 0.08f);
	Lab.Character->ReleaseJump();
	CheckRoot();
	bool bSawFall = false;
	bool bSawLand = false;
	for (int32 Index = 0; Index < 100; ++Index)
	{
		Lab.Advance(FMannyWorld::StepSeconds);
		bSawFall |= State() == TEXT("Fall");
		bSawLand |= State() == TEXT("Land");
		if (bSawLand && State() == TEXT("Grounded")) { break; }
	}
	TestTrue(TEXT("实际下降和落地分别经过 Fall／Land"), bSawFall && bSawLand);
	TestEqual(TEXT("落地表现结束返回 Grounded"), State(), FName(TEXT("Grounded")));
	const int32 DashBefore = Animation->DashSerial;
	TestTrue(TEXT("状态机场景可请求原生冲刺"), Lab.Character->RequestDash());
	Lab.Advance(0.05f);
	TestTrue(TEXT("冲刺通过独立覆盖层输出，序号和时间已更新"),
		Animation->bIsDashing && Animation->DashBlendAlpha > 0.1f
		&& Animation->DashSerial != DashBefore && Animation->DashAnimationTime < 0.09f);
	CheckRoot();
	const int32 ResetBefore = Animation->ResetSerial;
	Lab.Character->ResetToStart();
	TestTrue(TEXT("R 同步重绕全部六种动作采样时间"),
		FMath::IsNearlyZero(Animation->IdleAnimationTime) && FMath::IsNearlyZero(Animation->RunAnimationTime)
		&& FMath::IsNearlyZero(Animation->JumpAnimationTime) && FMath::IsNearlyZero(Animation->FallAnimationTime)
		&& FMath::IsNearlyZero(Animation->LandingAnimationTime) && FMath::IsNearlyZero(Animation->DashAnimationTime));
	// The fixture respawns above the floor; allow physics to land, then the 0.14 s cosmetic blend.
	Lab.Advance(0.35f);
	TestTrue(TEXT("R 清理覆盖层并更新复位序号"), Animation->ResetSerial != ResetBefore
		&& !Animation->bIsDashing && Animation->DashBlendAlpha < 0.1f);
	TestEqual(TEXT("R 后恢复地面动画"), State(), FName(TEXT("Grounded")));
	USceneComponent* Sword = Lab.FindSceneComponent(TEXT("MVSword"));
	if (TestNotNull(TEXT("新动画图仍有右手剑"), Sword))
	{
		for (const float Facing : {1.0f, -1.0f})
		{
			Lab.Advance(0.05f, Facing);
			const FVector Expected = Lab.Character->GetActorQuat().RotateVector(Animation->ReadyPose.BladeDirection.GetSafeNormal());
			TestTrue(TEXT("左右朝向的真实剑轴保持持剑修饰方向"), FVector::DotProduct(Sword->GetUpVector(), Expected) > 0.97f);
		}
	}
	return true;
}

#endif
