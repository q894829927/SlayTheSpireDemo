#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "NetMovement/NMCharacter.h"
#include "NetMovement/NMCharacterMovementComponent.h"
#include "NetMovement/NMAnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_PoseSearchHistoryCollector.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "PoseSearch/PoseSearchDatabase.h"
#include "PoseSearch/PoseSearchDerivedData.h"
#include "PoseSearch/PoseSearchFeatureChannel_Pose.h"
#include "PoseSearch/PoseSearchSchema.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRepeatedSlide, "SlayTheSpireDemo.NetMovement.RepeatedSlidePresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMRepeatedSlide::RunTest(const FString& Parameters)
{
	for (float FPS : {30.f, 60.f, 120.f})
	{
		FMovementLab Lab;
		Lab.Character->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		auto* Anim = CastChecked<UNMAnimInstance>(Lab.Character->GetMesh()->GetAnimInstance());
		const float CameraHeight = Lab.Character->CameraBoom->GetComponentLocation().Z;
		const FVector CameraMount = Lab.Character->CameraBoom->GetRelativeLocation();
		Lab.Movement->SetSlideIntent(true);
		float LowestPelvis = 100.f;
		float MaxEntryRebound = 0.f;
		for (int32 Frame = 0; Frame < FMath::CeilToInt(.15f * FPS); ++Frame)
		{
			Lab.Advance(1.f / FPS, FPS);
			const float Height = (Lab.Character->GetMesh()->GetSocketLocation(TEXT("pelvis"))
				- Lab.Character->GetMesh()->GetSocketLocation(TEXT("root"))).Z;
			LowestPelvis = FMath::Min(LowestPelvis, Height);
			MaxEntryRebound = FMath::Max(MaxEntryRebound, Height - LowestPelvis);
		}
		TestTrue(TEXT("首次按下不先蹲下又弹回站姿"), MaxEntryRebound < 5.f);
		Lab.Advance(.15f, FPS);
		const UAnimMontage* Entry = Anim->GetCurrentActiveMontage();
		TestNotNull(TEXT("首次滑铲播放进入动画"), Entry);
		for (int32 Press = 0; Press < 4; ++Press)
		{
			const UAnimMontage* BeforeRelease = Anim->GetCurrentActiveMontage();
			const ENMSlideAnimation PreviousPhase = Anim->SlideAnimation;
			Lab.Movement->SetSlideIntent(false);
			Lab.Advance(.05f, FPS);
			TestFalse(TEXT("短暂松键立即结束实际滑铲位移模式"), Lab.Movement->IsSliding());
			Lab.Movement->SetSlideIntent(true);
			Lab.Advance(.1f, FPS);
			TestTrue(TEXT("连按可再次产生真实滑铲"), Lab.Movement->IsSliding());
			TestTrue(TEXT("短松键连按接续当前动作，或正常从进入衔接循环"),
				Anim->GetCurrentActiveMontage() == BeforeRelease
				|| (PreviousPhase == ENMSlideAnimation::Enter && Anim->SlideAnimation == ENMSlideAnimation::Loop));
			TestTrue(TEXT("胶囊缩放不使镜头支点跳动"), FMath::Abs(Lab.Character->CameraBoom->GetComponentLocation().Z - CameraHeight) < 2.f);
		}
		Lab.Movement->SetSlideIntent(false);
		Lab.Advance(.2f, FPS);
		TestTrue(TEXT("停止连按后进入退出动作"), Anim->SlideAnimation == ENMSlideAnimation::Exit);
		Lab.Movement->SetSlideIntent(true);
		Lab.Advance(.1f, FPS);
		TestTrue(TEXT("尚未站起时重按接入滑行姿势"), Anim->SlideAnimation == ENMSlideAnimation::Loop);
		Lab.Movement->SetSlideIntent(false);
		Lab.Advance(3.f, FPS);
		TestFalse(TEXT("最终松键后清除滑铲动画"), Anim->bSlideAnimationActive);
		TestFalse(TEXT("最终松键后恢复站姿胶囊"), Lab.Character->bIsCrouched);
		TestTrue(TEXT("多次切换后镜头支点没有累积偏移"), Lab.Character->CameraBoom->GetRelativeLocation().Equals(CameraMount));
		Lab.Movement->SetSlideIntent(true);
		Lab.Advance(.1f, FPS);
		TestTrue(TEXT("站起后再次按键正常播放进入段"), Anim->SlideAnimation == ENMSlideAnimation::Enter);
		Lab.Movement->SetSlideIntent(false);
		Lab.Advance(.15f, FPS);
		TestNull(TEXT("极早松键直接混回普通移动，无多余退出动作"), Anim->GetCurrentActiveMontage());
		TestTrue(TEXT("混出姿势仍有权重时保持脚部 IK 禁用"), Anim->bSlideAnimationActive);
		Lab.Advance(.3f, FPS);
		TestFalse(TEXT("混出结束后恢复脚部 IK 条件"), Anim->bSlideAnimationActive);
	}
	return true;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMSlideTransitionPlayback, "SlayTheSpireDemo.NetMovement.SlideTransitionPlayback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMSlideTransitionPlayback::RunTest(const FString& Parameters)
{
	for (float StartTime : {0.f, .9f})
	{
		for (float FPS : {30.f, 60.f, 120.f})
		{
			FMovementLab Lab;
			USkeletalMeshComponent* Mesh = Lab.Character->GetMesh();
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Lab.Advance(.2f, FPS);
			auto* Anim = CastChecked<UNMAnimInstance>(Mesh->GetAnimInstance());
			Anim->SlideEnterStartTime = StartTime;
			Anim->SlideEnterBlendInTime = StartTime > 0.f ? .3f : .2f;
			Anim->SlideExitStartTime = StartTime > 0.f ? .15f : 0.f;
			Anim->SlideExitBlendInTime = StartTime > 0.f ? .3f : .2f;
			// This case covers the manual setup while the user builds the databases.
			Anim->SlideExitStandDatabase = nullptr;
			Lab.Movement->SetSlideIntent(true);
			FVector PreviousHand = Mesh->GetSocketLocation(TEXT("hand_r")) - Mesh->GetSocketLocation(TEXT("root"));
			float MaxHandSpeed = 0.f;
			float MaxLoopHandoffHandSpeed = 0.f;
			float LoopStartTime = -1.f;
			for (int32 Frame = 0; Frame < FMath::RoundToInt(2.f * FPS); ++Frame)
			{
				Lab.Advance(1.f / FPS, FPS);
				if (Frame == 0)
				{
					const UAnimMontage* Enter = Anim->GetCurrentActiveMontage();
					if (TestNotNull(TEXT("起滑时创建进入蒙太奇"), Enter))
					{
						TestTrue(TEXT("进入段从配置的源时间起播"),
							FMath::IsNearlyEqual(Anim->Montage_GetPosition(Enter), StartTime, 2.f / FPS));
						TestEqual(TEXT("进入蒙太奇使用配置的混入时长"), Enter->BlendIn.GetBlendTime(), Anim->SlideEnterBlendInTime);
					}
				}
				const FVector Hand = Mesh->GetSocketLocation(TEXT("hand_r")) - Mesh->GetSocketLocation(TEXT("root"));
				MaxHandSpeed = FMath::Max(MaxHandSpeed, FVector::Distance(Hand, PreviousHand) * FPS);
				if (Anim->SlideAnimation == ENMSlideAnimation::Loop)
				{
					if (LoopStartTime < 0.f) { LoopStartTime = (Frame + 1) / FPS; }
					MaxLoopHandoffHandSpeed = FMath::Max(MaxLoopHandoffHandSpeed, FVector::Distance(Hand, PreviousHand) * FPS);
				}
				PreviousHand = Hand;
			}
			TestTrue(TEXT("进入动作没有数倍加速造成的手部猛甩"), MaxHandSpeed < 1600.f);
			TestTrue(TEXT("手脚收稳后接入循环，不等待素材长尾"), Anim->SlideAnimation == ENMSlideAnimation::Loop);
			TestTrue(TEXT("循环仍在源时间 1.7 秒衔接，起播偏移不会重复等待"),
				FMath::IsNearlyEqual(LoopStartTime, 1.7f - StartTime, 2.f / FPS));
			TestTrue(TEXT("进入段衔接循环时撑地手不突然猛甩"), MaxLoopHandoffHandSpeed < 250.f);
			TestTrue(TEXT("进入循环时身体仍保持低位"),
				(Mesh->GetSocketLocation(TEXT("pelvis")) - Mesh->GetSocketLocation(TEXT("root"))).Z < 30.f);
			Lab.Movement->SetSlideIntent(false);
			bool bSawExit = false;
			float SupportHandPeak = (Mesh->GetSocketLocation(TEXT("hand_r")) - Mesh->GetSocketLocation(TEXT("root"))).Z;
			float SupportHandDrop = 0.f;
			for (int32 Frame = 0; Frame < FMath::RoundToInt(.45f * FPS); ++Frame)
			{
				Lab.Advance(1.f / FPS, FPS);
				if (Anim->SlideAnimation != ENMSlideAnimation::Exit) { continue; }
				const UAnimMontage* Exit = Anim->GetCurrentActiveMontage();
				if (!bSawExit)
				{
					bSawExit = true;
					if (TestNotNull(TEXT("松键后创建起身蒙太奇"), Exit))
					{
						TestTrue(TEXT("起身段从配置的源时间起播"),
							FMath::IsNearlyEqual(Anim->Montage_GetPosition(Exit), Anim->SlideExitStartTime, 2.f / FPS));
						TestEqual(TEXT("起身蒙太奇使用独立混入时长"), Exit->BlendIn.GetBlendTime(), Anim->SlideExitBlendInTime);
					}
				}
				const float Height = (Mesh->GetSocketLocation(TEXT("hand_r")) - Mesh->GetSocketLocation(TEXT("root"))).Z;
				SupportHandPeak = FMath::Max(SupportHandPeak, Height);
				SupportHandDrop = FMath::Max(SupportHandDrop, SupportHandPeak - Height);
			}
			TestTrue(TEXT("松开后先播放起身过程"), Anim->SlideAnimation == ENMSlideAnimation::Exit);
			if (StartTime > 0.f)
			{
				TestTrue(TEXT("开始起身时撑地手不先抬起再大幅落回"), SupportHandDrop < 3.f);
			}
			Lab.Advance(1.1f, FPS, FVector::ForwardVector);
			TestTrue(TEXT("起身期间重新移动会实际前进"), Lab.Movement->Velocity.Size2D() > 200.f);
			TestFalse(TEXT("起身完成后释放 Slot，走路不再被站立尾段覆盖"), Anim->bSlideAnimationActive);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMSlideExitPoseMatch, "SlayTheSpireDemo.NetMovement.SlideExitPoseMatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMSlideExitPoseMatch::RunTest(const FString& Parameters)
{
	// Compile a transient copy: the user's AnimGraph and assets are never saved or edited.
	auto* Source = LoadObject<UAnimBlueprint>(nullptr, TEXT("/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Anims/Unarmed/ABP_Unarmed"));
	TStrongObjectPtr<UAnimBlueprint> Blueprint(DuplicateObject<UAnimBlueprint>(Source, GetTransientPackage(),
		MakeUniqueObjectName(GetTransientPackage(), UAnimBlueprint::StaticClass(), TEXT("NM_PoseMatchTest"))));
	UEdGraph* Graph = nullptr;
	for (UEdGraph* Candidate : Blueprint->FunctionGraphs)
	{
		if (Candidate->GetFName() == TEXT("AnimGraph")) { Graph = Candidate; break; }
	}
	if (!TestNotNull(TEXT("找到 Manny 动画图的测试副本"), Graph)) { return false; }
	UAnimGraphNode_Root* Root = nullptr;
	UAnimGraphNode_PoseSearchHistoryCollector* History = nullptr;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (auto* Candidate = Cast<UAnimGraphNode_Root>(Node)) { Root = Candidate; }
		if (auto* Candidate = Cast<UAnimGraphNode_PoseSearchHistoryCollector>(Node);
			Candidate && Candidate->GetTag() == TEXT("SlidePoseHistory")) { History = Candidate; }
	}
	if (!TestNotNull(TEXT("找到最终姿势输出"), Root)) { return false; }
	if (!History)
	{
		FGraphNodeCreator<UAnimGraphNode_PoseSearchHistoryCollector> Creator(*Graph);
		History = Creator.CreateNode();
		History->SetTag(TEXT("SlidePoseHistory"));
		Creator.Finalize();
		UEdGraphPin* OutputInput = Root->FindPinChecked(TEXT("Result"));
		UEdGraphPin* PreviousOutput = OutputInput->LinkedTo[0];
		OutputInput->BreakAllPinLinks();
		PreviousOutput->MakeLinkTo(History->FindPinChecked(TEXT("Source")));
		History->FindPinChecked(TEXT("Pose"))->MakeLinkTo(OutputInput);
	}
	auto* NodeProperty = FindFProperty<FStructProperty>(History->GetClass(), TEXT("Node"));
	if (!TestNotNull(TEXT("找到 Pose History 节点设置"), NodeProperty)) { return false; }
	auto& HistorySettings = *NodeProperty->ContainerPtrToValuePtr<FAnimNode_PoseSearchHistoryCollector>(History);
	HistorySettings.SamplingInterval = 0.f;
	HistorySettings.CollectedBones.Reset();
	for (FName Bone : {FName("foot_l"), FName("foot_r"), FName("pelvis"), FName("spine_05")})
	{
		HistorySettings.CollectedBones.Emplace(Bone);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
	if (!TestTrue(TEXT("带 Pose History 的临时动画图编译成功"), Blueprint->Status != BS_Error)) { return false; }

	for (bool bMoving : {false, true})
	{
		FMovementLab Lab;
		USkeletalMeshComponent* Mesh = Lab.Character->GetMesh();
		Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Mesh->SetAnimInstanceClass(Blueprint->GeneratedClass);
		auto* Anim = CastChecked<UNMAnimInstance>(Mesh->GetAnimInstance());
		UAnimSequence* Clip = bMoving ? Anim->SlideExitRun : Anim->SlideExitStand;
		const FFloatInterval EntryRange = bMoving ? FFloatInterval(.18f, .40f) : FFloatInterval(.25f, .64f);
		TStrongObjectPtr<UPoseSearchDatabase> Database(NewObject<UPoseSearchDatabase>());
		auto* Schema = NewObject<UPoseSearchSchema>(Database.Get());
		Schema->AddSkeleton(Clip->GetSkeleton());
		auto* Pose = NewObject<UPoseSearchFeatureChannel_Pose>(Schema);
		Pose->InputQueryPose = EInputQueryPose::UseCharacterPose;
		Pose->SampledBones.Reset();
		for (FName Bone : {FName("foot_l"), FName("foot_r"), FName("pelvis"), FName("spine_05")})
		{
			auto& Sample = Pose->SampledBones.AddDefaulted_GetRef();
			Sample.Reference.BoneName = Bone;
			Sample.Flags = int32(EPoseSearchBoneFlags::Position);
			Sample.Weight = (Bone == TEXT("pelvis") || Bone == TEXT("spine_05")) ? 2.f : 1.f;
		}
		Schema->AddChannel(Pose);
		Schema->PostEditChange();
		Database->Schema = Schema;
		Database->PoseSearchMode = EPoseSearchMode::BruteForce;
		FPoseSearchDatabaseAnimationAsset Entry;
		Entry.AnimAsset = Clip;
		Entry.SamplingRange = EntryRange;
		Database->AddAnimationAsset(Entry);
		using namespace UE::PoseSearch;
		if (!TestTrue(TEXT("退出动画姿势索引构建成功"),
			FAsyncPoseSearchDatabasesManagement::RequestAsyncBuildIndex(Database.Get(),
				ERequestAsyncBuildFlag::NewRequest | ERequestAsyncBuildFlag::WaitForCompletion) == EAsyncBuildIndexResult::Success))
		{
			return false;
		}
		Anim->SlideExitStandDatabase = bMoving ? nullptr : Database.Get();
		Anim->SlideExitRunDatabase = bMoving ? Database.Get() : nullptr;
		Anim->SlideExitStartTime = 0.f; // Outside both ranges: a manual fallback must fail this test.
		Anim->SlideExitBlendInTime = .5f;
		Anim->SlideExitRunBlendInTime = .2f;
		const FVector Input = bMoving ? FVector::ForwardVector : FVector::ZeroVector;
		Lab.Advance(.3f, 60.f, Input);
		Lab.Movement->SetSlideIntent(true);
		Lab.Advance(1.4f, 60.f, Input);
		Lab.Movement->SetSlideIntent(false);
		for (int32 Frame = 0; Frame < 20 && Anim->SlideAnimation != ENMSlideAnimation::Exit; ++Frame)
		{
			Lab.Advance(1.f / 60.f, 60.f, Input);
		}
		const UAnimMontage* Exit = Anim->GetCurrentActiveMontage();
		if (!TestNotNull(TEXT("姿势匹配后创建退出蒙太奇"), Exit)) { return false; }
		const float Position = Anim->Montage_GetPosition(Exit);
		TestTrue(TEXT("查询选中允许区间内的帧，没有使用手动起播时间"),
			Position >= EntryRange.Min && Position <= EntryRange.Max + 1.f / 60.f);
		TestTrue(TEXT("选择的素材与站立／跑动出口一致"), Exit->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference() == Clip);
		TestEqual(TEXT("退出使用示例的二次缓入缓出曲线"), Exit->BlendIn.GetBlendOption(), EAlphaBlendOption::QuadraticInOut);
		TestEqual(TEXT("站立与跑动分别使用 0.5／0.2 秒混入"), Exit->BlendIn.GetBlendTime(), bMoving ? .2f : .5f);
		Lab.Advance(.15f, 60.f, Input);
		TestTrue(TEXT("选帧后连续播放，不逐帧重选而抖动"),
			FMath::IsNearlyEqual(Anim->Montage_GetPosition(Exit) - Position, .15f, .02f));
		Lab.Advance(1.4f, 60.f, Input);
		TestFalse(TEXT("匹配退出完成后归还行走动画"), Anim->bSlideAnimationActive);
		AddInfo(FString::Printf(TEXT("%s 起播 %.3f s，混入 %.2f s"), bMoving ? TEXT("跑动") : TEXT("站立"), Position, Exit->BlendIn.GetBlendTime()));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMSlideEntryRules, "SlayTheSpireDemo.NetMovement.SlideFromRestAndWalk",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMSlideEntryRules::RunTest(const FString& Parameters)
{
	for (float FPS : {30.f, 60.f, 120.f})
	{
		for (bool bWalking : {false, true})
		{
			FMovementLab Lab;
			if (bWalking) { Lab.Advance(1.f, FPS, FVector::ForwardVector); }
			const FVector Start = Lab.Character->GetActorLocation();
			Lab.Movement->SetSlideIntent(true);
			Lab.Advance(.1f, FPS);
			TestTrue(TEXT("原地或走路按 Ctrl 直接进入 Custom Slide"), Lab.Movement->IsSliding());
			Lab.Advance(.9f, FPS);
			TestTrue(TEXT("没有方向键也发生至少 5 米真实位移"), Lab.Character->GetActorLocation().X - Start.X > 500.f);
			Lab.Advance(3.f, FPS);
			TestFalse(TEXT("长按不会在减速结束后再次起滑"), Lab.Movement->IsSliding());
			TestFalse(TEXT("普通地面滑铲结束后恢复站姿"), Lab.Character->bIsCrouched);
			TestTrue(TEXT("长按不会持续增加速度"), Lab.Movement->Velocity.Size2D() < 1.f);
			Lab.Movement->SetSlideIntent(false);
			Lab.Advance(.1f, FPS);
			Lab.Movement->SetSlideIntent(true);
			Lab.Advance(.1f, FPS);
			TestTrue(TEXT("松开再按可以再次滑铲"), Lab.Movement->IsSliding());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMSavedMoveRules, "SlayTheSpireDemo.NetMovement.SavedMoveIntentReplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FNMSavedMoveRules::RunTest(const FString& Parameters)
{
	FMovementLab Lab;
	FNetworkPredictionData_Client_NM ClientData(*Lab.Movement);
	FSavedMovePtr Saved = ClientData.AllocateNewMove();
	FSavedMovePtr AckedIdle = ClientData.AllocateNewMove();
	AckedIdle->SetMoveFor(Lab.Character, 1.f/60, FVector::ZeroVector, ClientData);
	AckedIdle->PostUpdate(Lab.Character, FSavedMove_Character::PostUpdate_Record);
	FSavedMovePtr BeforeSlide = ClientData.AllocateNewMove();
	BeforeSlide->SetMoveFor(Lab.Character, 1.f/60, FVector::ZeroVector, ClientData);
	BeforeSlide->PostUpdate(Lab.Character, FSavedMove_Character::PostUpdate_Record);
	TestFalse(TEXT("普通静止帧不作为重要移动重复发送"), BeforeSlide->IsImportantMove(AckedIdle));
	ClientData.SavedMoves.Add(BeforeSlide);
	Lab.Movement->SetSprintIntent(true);
	Lab.Movement->SetSlideIntent(true);
	Saved->SetMoveFor(Lab.Character,1.f/60,FVector::ForwardVector,ClientData);
	TestTrue(TEXT("起滑前一帧参与旧移动重发，保留丢包后的输入起点"), BeforeSlide->IsImportantMove(AckedIdle));
	TestTrue(TEXT("起滑输入边界禁用原生移动合并"), Saved->bForceNoCombine && BeforeSlide->bForceNoCombine);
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
	Lab.Movement->SetMovementMode(MOVE_Walking);
	Lab.Advance(.1f);
	FSavedMovePtr Held = ClientData.AllocateNewMove();
	Held->SetMoveFor(Lab.Character, 1.f/60, FVector::ZeroVector, ClientData);
	TestFalse(TEXT("首次按下与长按移动不能合并，以保留单次起滑冲量"), Saved->CanCombineWith(Held, Lab.Character, .125f));
	Lab.Movement->SetSlideIntent(false);
	Lab.Advance(.1f);
	Lab.Movement->SetMovementMode(MOVE_Walking);
	Lab.Movement->Velocity = FVector::ZeroVector;
	Held->PrepMoveFor(Lab.Character);
	Lab.Advance(.1f);
	TestFalse(TEXT("重放已消费的长按不会重新施加起滑冲量"), Lab.Movement->IsSliding());
	Saved->Clear();
	TestEqual(TEXT("回收移动清空自定义标志"),uint8(Saved->GetCompressedFlags() & (FSavedMove_Character::FLAG_Custom_0|FSavedMove_Character::FLAG_Custom_1)),uint8(0));
	return true;
}
#endif
