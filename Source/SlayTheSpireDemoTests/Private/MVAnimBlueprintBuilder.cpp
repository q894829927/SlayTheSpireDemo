#include "MVAnimBlueprintBuilder.h"

#include "Metroidvania/MVAnimInstance.h"
#include "AnimGraphNode_ComponentToLocalSpace.h"
#include "AnimGraphNode_LocalToComponentSpace.h"
#include "AnimGraphNode_ModifyBone.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_StateMachine.h"
#include "AnimGraphNode_StateResult.h"
#include "AnimGraphNode_TransitionResult.h"
#include "AnimGraphNode_TwoWayBlend.h"
#include "AnimStateEntryNode.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimClassInterface.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimStateMachineTypes.h"
#include "Animation/Skeleton.h"
#include "AnimationStateMachineGraph.h"
#include "AnimationStateMachineSchema.h"
#include "AnimationTransitionGraph.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "IAssetTools.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Logging/TokenizedMessage.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "UObject/UnrealType.h"

namespace
{
	const FString MannyRoot = TEXT("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny");
	const FString BlueprintPackage = MannyRoot + TEXT("/Anims/ABP_MVCharacter");
	const FString BlueprintObject = BlueprintPackage + TEXT(".ABP_MVCharacter");
	const TCHAR* StateNames[] = { TEXT("Grounded"), TEXT("Jump"), TEXT("DoubleJump"), TEXT("Fall"), TEXT("Land") };
	const TCHAR* StateConditions[] = { TEXT("bPlayGrounded"), TEXT("bPlayJump"), TEXT("bPlayDoubleJump"), TEXT("bPlayFall"), TEXT("bPlayLand") };
	const TCHAR* ClipNames[] = { TEXT("Unarmed/MM_Idle"), TEXT("Unarmed/Jog/MF_Unarmed_Jog_Fwd"),
		TEXT("Unarmed/Jump/MM_Jump"), TEXT("Unarmed/Jump/MM_Fall_Loop"), TEXT("Unarmed/Jump/MM_Land"), TEXT("Unarmed/Jump/MM_Dash") };

	void SetStrings(const TSharedRef<FJsonObject>& Report, const FString& Key, const TArray<FString>& Values)
	{
		TArray<TSharedPtr<FJsonValue>> JsonValues;
		for (const FString& Value : Values) { JsonValues.Add(MakeShared<FJsonValueString>(Value)); }
		Report->SetArrayField(Key, JsonValues);
	}

	FString FinishReport(const TSharedRef<FJsonObject>& Report, const TArray<FString>& Errors)
	{
		Report->SetBoolField(TEXT("success"), Errors.IsEmpty());
		SetStrings(Report, TEXT("errors"), Errors);
		FString Result;
		FJsonSerializer::Serialize(Report, TJsonWriterFactory<>::Create(&Result));
		return Result;
	}

	UEdGraph* FindAnimGraph(UAnimBlueprint* Blueprint)
	{
		for (UEdGraph* Graph : Blueprint->FunctionGraphs)
		{
			if (Graph && Graph->GetFName() == TEXT("AnimGraph")) { return Graph; }
		}
		return nullptr;
	}

	void Require(bool bCondition, const FString& Message, TArray<FString>& Errors)
	{
		if (!bCondition) { Errors.Add(Message); }
	}

	// All graph writes use the same native node/schema lifecycle as the editor.
	struct FGraphBuilder
	{
		TArray<FString>& Errors;

		template<typename T, typename F>
		T* Add(UEdGraph* Graph, int32 X, int32 Y, F Configure)
		{
			FGraphNodeCreator<T> Creator(*Graph);
			T* Result = Creator.CreateNode(false);
			Configure(*Result);
			Result->NodePosX = X;
			Result->NodePosY = Y;
			Creator.Finalize();
			return Result;
		}

		template<typename T>
		T* Add(UEdGraph* Graph, int32 X, int32 Y)
		{
			return Add<T>(Graph, X, Y, [](T&) {});
		}

		void Connect(UEdGraphNode* From, FName Output, UEdGraphNode* To, FName Input)
		{
			UEdGraphPin* OutPin = From ? From->FindPin(Output, EGPD_Output) : nullptr;
			UEdGraphPin* InPin = To ? To->FindPin(Input, EGPD_Input) : nullptr;
			if (!OutPin || !InPin || !To->GetSchema()->TryCreateConnection(OutPin, InPin))
			{
				Errors.Add(FString::Printf(TEXT("Cannot connect %s.%s -> %s.%s"), *GetNameSafe(From), *Output.ToString(), *GetNameSafe(To), *Input.ToString()));
			}
		}

		void Expose(UAnimGraphNode_Base* Node, FName Input)
		{
			if (Node->FindPin(Input, EGPD_Input)) { return; }
			for (int32 Index = 0; Index < Node->ShowPinForProperties.Num(); ++Index)
			{
				if (Node->ShowPinForProperties[Index].PropertyName == Input)
				{
					Node->SetPinVisibility(true, Index);
					return;
				}
			}
			Errors.Add(TEXT("No optional input ") + Node->GetName() + TEXT(".") + Input.ToString());
		}

		void Bind(UAnimGraphNode_Base* Target, FName Input, FName Member, int32 Row = 0)
		{
			Expose(Target, Input);
			const FProperty* Field = FindFProperty<FProperty>(UMVAnimInstance::StaticClass(), Member);
			if (!Field || !Field->HasAnyPropertyFlags(CPF_BlueprintVisible))
			{
				Errors.Add(TEXT("Missing Blueprint-readable snapshot field: ") + Member.ToString());
				return;
			}
			UK2Node_VariableGet* Getter = Add<UK2Node_VariableGet>(Target->GetGraph(), Target->NodePosX - 240, Target->NodePosY + Row * 90,
				[Field](UK2Node_VariableGet& NewNode) { NewNode.SetFromProperty(Field, true, UMVAnimInstance::StaticClass()); });
			Connect(Getter, Member, Target, Input);
		}

		UAnimGraphNode_SequenceEvaluator* Evaluator(UEdGraph* Graph, UAnimSequence* Clip, FName TimeField, int32 X, int32 Y)
		{
			UAnimGraphNode_SequenceEvaluator* Result = Add<UAnimGraphNode_SequenceEvaluator>(Graph, X, Y,
				[Clip](UAnimGraphNode_SequenceEvaluator& NewNode) { NewNode.SetAnimationAsset(Clip); });
			Bind(Result, TEXT("ExplicitTime"), TimeField);
			return Result;
		}

		UAnimGraphNode_TwoWayBlend* GroundPose(UEdGraph* Graph, const TArray<UAnimSequence*>& Clips)
		{
			UAnimGraphNode_SequenceEvaluator* Idle = Evaluator(Graph, Clips[0], TEXT("IdleAnimationTime"), -650, -100);
			UAnimGraphNode_SequenceEvaluator* Run = Evaluator(Graph, Clips[1], TEXT("RunAnimationTime"), -650, 140);
			UAnimGraphNode_TwoWayBlend* Blend = Add<UAnimGraphNode_TwoWayBlend>(Graph, -150, 0);
			Bind(Blend, TEXT("Alpha"), TEXT("GroundBlendAlpha"), 3);
			Connect(Idle, TEXT("Pose"), Blend, TEXT("A"));
			Connect(Run, TEXT("Pose"), Blend, TEXT("B"));
			return Blend;
		}
	};

	void VisitUpstream(UEdGraphNode* Node, TSet<const UEdGraphNode*>& Visited)
	{
		if (!Node || Visited.Contains(Node)) { return; }
		Visited.Add(Node);
		for (const UEdGraphPin* Pin : Node->Pins)
		{
			if (Pin->Direction == EGPD_Input)
			{
				for (const UEdGraphPin* Link : Pin->LinkedTo) { VisitUpstream(Link->GetOwningNode(), Visited); }
			}
		}
	}

	FName LinkedMember(const UEdGraphNode* Node, FName Input)
	{
		const UEdGraphPin* Pin = Node->FindPin(Input, EGPD_Input);
		const UK2Node_VariableGet* Getter = Pin && Pin->LinkedTo.Num() == 1
			? Cast<UK2Node_VariableGet>(Pin->LinkedTo[0]->GetOwningNode()) : nullptr;
		return Getter ? Getter->VariableReference.GetMemberName() : NAME_None;
	}

	void Inspect(UAnimBlueprint* Blueprint, const TSharedRef<FJsonObject>& Report, TArray<FString>& Errors)
	{
		if (!Blueprint) { Errors.Add(TEXT("Manny AnimBlueprint could not be loaded")); return; }
		Report->SetStringField(TEXT("asset"), Blueprint->GetPathName());
		Report->SetStringField(TEXT("parent_class"), GetPathNameSafe(Blueprint->ParentClass));
		Report->SetStringField(TEXT("target_skeleton"), GetPathNameSafe(Blueprint->TargetSkeleton));
		Report->SetStringField(TEXT("preview_mesh"), GetPathNameSafe(Blueprint->GetPreviewMesh(false)));
		Report->SetStringField(TEXT("generated_class"), GetPathNameSafe(Blueprint->GeneratedClass));
		Report->SetNumberField(TEXT("blueprint_status"), static_cast<int32>(Blueprint->Status));
		Require(Blueprint->ParentClass == UMVAnimInstance::StaticClass(), TEXT("Incorrect native parent class"), Errors);
		Require(GetPathNameSafe(Blueprint->TargetSkeleton) == MannyRoot + TEXT("/Meshes/SK_Mannequin.SK_Mannequin"), TEXT("Incorrect skeleton"), Errors);
		Require(GetPathNameSafe(Blueprint->GetPreviewMesh(false)) == MannyRoot + TEXT("/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"), TEXT("Incorrect preview mesh"), Errors);
		Require(Blueprint->GeneratedClass && Blueprint->GeneratedClass->GetSuperClass() == UMVAnimInstance::StaticClass(), TEXT("Incorrect generated class parent"), Errors);
		const UMVAnimInstance* Defaults = Blueprint->GeneratedClass ? Cast<UMVAnimInstance>(Blueprint->GeneratedClass->GetDefaultObject()) : nullptr;
		const bool bIgnoresRootMotion = Defaults && Defaults->RootMotionMode == ERootMotionMode::IgnoreRootMotion;
		Report->SetBoolField(TEXT("ignore_root_motion"), bIgnoresRootMotion);
		Require(bIgnoresRootMotion, TEXT("Root Motion authority changed"), Errors);
		Require(Blueprint->Status == BS_UpToDate || Blueprint->Status == BS_UpToDateWithWarnings, TEXT("Blueprint is not compiled"), Errors);

		TArray<UEdGraph*> Graphs;
		Blueprint->GetAllGraphs(Graphs);
		int32 NodeCount = 0, StateCount = 0, TransitionCount = 0, WriteNodeCount = 0;
		int32 EditorInertialFallbackCount = 0, EditorNonstandardBlendCount = 0;
		TArray<UAnimGraphNode_ModifyBone*> BoneNodes;
		TArray<FString> ObservedStates, ClipPaths, WriteNodeDetails, TransitionNodePaths;
		TArray<UAnimGraphNode_StateMachine*> Machines;
		for (UEdGraph* Graph : Graphs)
		{
			NodeCount += Graph->Nodes.Num();
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (UAnimStateNode* State = Cast<UAnimStateNode>(Node))
				{
					++StateCount;
					ObservedStates.Add(State->GetStateName());
					Require(State->bAlwaysResetOnEntry, TEXT("State does not reset on entry: ") + State->GetStateName(), Errors);
					UEdGraphPin* Sink = State->GetPoseSinkPinInsideState();
					Require(Sink && Sink->LinkedTo.Num() == 1, TEXT("State pose is disconnected: ") + State->GetStateName(), Errors);
				}
				if (UAnimStateTransitionNode* Transition = Cast<UAnimStateTransitionNode>(Node))
				{
					++TransitionCount;
					TransitionNodePaths.Add(Transition->GetPathName());
					EditorInertialFallbackCount += Transition->bAllowInertializationForSelfTransitions ? 1 : 0;
					EditorNonstandardBlendCount += Transition->LogicType != ETransitionLogicType::TLT_StandardBlend ? 1 : 0;
					const UAnimStateNodeBase* Target = Transition->GetNextState();
					int32 TargetIndex = INDEX_NONE;
					for (int32 Index = 0; Target && Index < UE_ARRAY_COUNT(StateNames); ++Index)
					{
						if (Target->GetStateName() == StateNames[Index]) { TargetIndex = Index; break; }
					}
					UAnimationTransitionGraph* RuleGraph = Cast<UAnimationTransitionGraph>(Transition->BoundGraph);
					UEdGraphPin* Rule = RuleGraph && RuleGraph->MyResultNode ? RuleGraph->MyResultNode->FindPin(TEXT("bCanEnterTransition")) : nullptr;
					UK2Node_VariableGet* Getter = Rule && Rule->LinkedTo.Num() == 1 ? Cast<UK2Node_VariableGet>(Rule->LinkedTo[0]->GetOwningNode()) : nullptr;
					Require(Transition->GetPreviousState() && TargetIndex != INDEX_NONE && Getter
						&& Getter->VariableReference.GetMemberName() == StateConditions[TargetIndex], TEXT("Transition rule is not the target snapshot condition"), Errors);
				}
				if (UAnimGraphNode_StateMachine* Machine = Cast<UAnimGraphNode_StateMachine>(Node)) { Machines.Add(Machine); }
				if (UAnimGraphNode_ModifyBone* Bone = Cast<UAnimGraphNode_ModifyBone>(Node)) { BoneNodes.Add(Bone); }
				if (UAnimGraphNode_AssetPlayerBase* Player = Cast<UAnimGraphNode_AssetPlayerBase>(Node))
				{
					if (UAnimationAsset* Clip = Player->GetAnimationAsset()) { ClipPaths.AddUnique(Clip->GetPathName()); }
				}
				if (Node->IsA<UK2Node_VariableSet>() || Node->IsA<UK2Node_CallFunction>())
				{
					++WriteNodeCount;
					WriteNodeDetails.Add(Node->GetPathName() + TEXT(" [") + Node->GetClass()->GetName() + TEXT("]"));
				}
			}
		}
		for (const TCHAR* Name : StateNames) { Require(ObservedStates.Contains(Name), TEXT("Missing state: ") + FString(Name), Errors); }
		for (const TCHAR* ClipName : ClipNames)
		{
			const FString Package = MannyRoot + TEXT("/Anims/") + ClipName;
			Require(ClipPaths.Contains(Package + TEXT(".") + FPackageName::GetShortName(Package)), TEXT("Missing clip: ") + Package, Errors);
		}
		ClipPaths.Sort();
		ObservedStates.Sort();
		Report->SetNumberField(TEXT("graph_count"), Graphs.Num());
		Report->SetNumberField(TEXT("node_count"), NodeCount);
		Report->SetNumberField(TEXT("state_count"), StateCount);
		Report->SetNumberField(TEXT("transition_count"), TransitionCount);
		SetStrings(Report, TEXT("transition_node_paths"), TransitionNodePaths);
		Report->SetNumberField(TEXT("editor_inertial_fallback_count"), EditorInertialFallbackCount);
		Report->SetNumberField(TEXT("editor_nonstandard_blend_count"), EditorNonstandardBlendCount);
		Report->SetNumberField(TEXT("modify_bone_count"), BoneNodes.Num());
		Report->SetNumberField(TEXT("write_or_call_nodes"), WriteNodeCount);
		SetStrings(Report, TEXT("write_or_call_node_details"), WriteNodeDetails);
		SetStrings(Report, TEXT("state_names"), ObservedStates);
		SetStrings(Report, TEXT("clip_paths"), ClipPaths);
		Require(StateCount == 5 && TransitionCount == 20 && Machines.Num() == 1, TEXT("Incorrect editor state-machine topology"), Errors);
		Require(EditorInertialFallbackCount == 0 && EditorNonstandardBlendCount == 0, TEXT("Editor transitions must use StandardBlend without inertialization fallback"), Errors);
		Require(BoneNodes.Num() == 19 && WriteNodeCount == 0 && ClipPaths.Num() == 6, TEXT("Incorrect pose nodes or unexpected execution logic"), Errors);

		UEdGraph* AnimGraph = FindAnimGraph(Blueprint);
		TArray<UAnimGraphNode_Root*> Roots;
		if (AnimGraph) { AnimGraph->GetNodesOfClass(Roots); }
		TSet<const UEdGraphNode*> Reachable;
		if (Roots.Num() == 1) { VisitUpstream(Roots[0], Reachable); }
		bool bOutputConnected = Roots.Num() == 1 && Machines.Num() == 1 && Reachable.Contains(Machines[0]);
		for (UAnimGraphNode_ModifyBone* Bone : BoneNodes) { bOutputConnected &= Reachable.Contains(Bone); }
		bool bDashConnected = false;
		for (const UEdGraphNode* Node : Reachable)
		{
			if (const UAnimGraphNode_SequenceEvaluator* Evaluator = Cast<UAnimGraphNode_SequenceEvaluator>(Node))
			{
				bDashConnected |= GetPathNameSafe(Evaluator->GetAnimationAsset()) == MannyRoot + TEXT("/Anims/Unarmed/Jump/MM_Dash.MM_Dash")
					&& LinkedMember(Evaluator, TEXT("ExplicitTime")) == TEXT("DashAnimationTime");
			}
		}
		Report->SetBoolField(TEXT("state_machine_and_all_bones_reach_output"), bOutputConnected);
		Report->SetBoolField(TEXT("dash_evaluator_reaches_output"), bDashConnected);
		Require(bOutputConnected, TEXT("Output does not include Locomotion and all 19 bone modifiers"), Errors);
		Require(bDashConnected, TEXT("Timed Dash evaluator is disconnected from output"), Errors);

		TMap<FName, FName> ExpectedRotations = { { TEXT("root"), TEXT("RootRotation") }, { TEXT("upperarm_r"), TEXT("UpperArmRotation") },
			{ TEXT("lowerarm_r"), TEXT("ForearmRotation") }, { TEXT("hand_r"), TEXT("HandRotation") } };
		const TCHAR* FingerNames[] = { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		for (int32 Finger = 0; Finger < UE_ARRAY_COUNT(FingerNames); ++Finger)
		{
			for (int32 Joint = 1; Joint <= 3; ++Joint)
			{
				ExpectedRotations.Add(FName(*FString::Printf(TEXT("%s_0%d_r"), FingerNames[Finger], Joint)), Finger == 0 ? TEXT("ThumbCurl") : TEXT("FingerCurl"));
			}
		}
		TSet<FName> ObservedBones;
		TArray<FString> BoneBindings;
		for (const UAnimGraphNode_ModifyBone* Bone : BoneNodes)
		{
			const FName BoneName = Bone->Node.BoneToModify.BoneName;
			const FName* RotationField = ExpectedRotations.Find(BoneName);
			const bool bRoot = BoneName == TEXT("root");
			const bool bArm = BoneName == TEXT("upperarm_r") || BoneName == TEXT("lowerarm_r") || BoneName == TEXT("hand_r");
			bool bValid = RotationField && !ObservedBones.Contains(BoneName)
				&& LinkedMember(Bone, TEXT("Rotation")) == *RotationField
				&& Bone->Node.RotationMode == (bRoot || bArm ? BMM_Replace : BMM_Additive)
				&& Bone->Node.RotationSpace == (bRoot || bArm ? BCS_ComponentSpace : BCS_ParentBoneSpace)
				&& Bone->Node.TranslationMode == (bRoot ? BMM_Replace : BMM_Ignore)
				&& Bone->Node.ScaleMode == BMM_Ignore;
			if (bRoot)
			{
				bValid &= Bone->Node.TranslationSpace == BCS_ComponentSpace
					&& LinkedMember(Bone, TEXT("Translation")) == TEXT("RootTranslation")
					&& LinkedMember(Bone, TEXT("Alpha")) == TEXT("RootLockAlpha");
			}
			if (bArm) { bValid &= LinkedMember(Bone, TEXT("Alpha")) == TEXT("SwordPoseAlpha"); }
			ObservedBones.Add(BoneName);
			BoneBindings.Add(BoneName.ToString() + TEXT(" <- ") + LinkedMember(Bone, TEXT("Rotation")).ToString());
			Require(bValid, TEXT("Incorrect bone mode, space or snapshot binding: ") + BoneName.ToString(), Errors);
		}
		BoneBindings.Sort();
		SetStrings(Report, TEXT("bone_rotation_bindings"), BoneBindings);

		const IAnimClassInterface* AnimClass = Blueprint->GeneratedClass ? IAnimClassInterface::GetFromClass(Blueprint->GeneratedClass) : nullptr;
		const FBakedAnimationStateMachine* Baked = nullptr;
		if (AnimClass)
		{
			for (const FBakedAnimationStateMachine& Candidate : AnimClass->GetBakedStateMachines())
			{
				if (Candidate.MachineName == TEXT("Locomotion")) { Baked = &Candidate; }
			}
		}
		Report->SetNumberField(TEXT("baked_state_count"), Baked ? Baked->States.Num() : 0);
		Report->SetNumberField(TEXT("baked_transition_count"), Baked ? Baked->Transitions.Num() : 0);
		Require(Baked && Baked->States.Num() == 5 && Baked->Transitions.Num() == 20, TEXT("Locomotion was not baked into the generated class"), Errors);
		int32 BakedInertialFallbackCount = 0, BakedNonstandardBlendCount = 0;
		if (Baked)
		{
			for (const TCHAR* Name : StateNames) { Require(Baked->FindStateIndex(Name) != INDEX_NONE, TEXT("Missing baked state: ") + FString(Name), Errors); }
			for (const FAnimationTransitionBetweenStates& Transition : Baked->Transitions)
			{
				BakedInertialFallbackCount += Transition.bAllowInertializationForSelfTransitions ? 1 : 0;
				BakedNonstandardBlendCount += Transition.LogicType != ETransitionLogicType::TLT_StandardBlend ? 1 : 0;
			}
		}
		Report->SetNumberField(TEXT("baked_inertial_fallback_count"), BakedInertialFallbackCount);
		Report->SetNumberField(TEXT("baked_nonstandard_blend_count"), BakedNonstandardBlendCount);
		Require(BakedInertialFallbackCount == 0 && BakedNonstandardBlendCount == 0, TEXT("Baked transitions must use StandardBlend without inertialization fallback"), Errors);
	}
}

FString UMVAnimBlueprintBuilder::BuildMannyAnimBlueprint()
{
	TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	TArray<FString> Errors;
	Report->SetBoolField(TEXT("saved"), false);
	Require(GEditor && !GEditor->PlayWorld, TEXT("Authoring requires Editor outside PIE"), Errors);
	Require(!FPackageName::DoesPackageExist(BlueprintPackage) && !FindObject<UObject>(nullptr, *BlueprintObject), TEXT("Target already exists; refusing to overwrite user edits"), Errors);
	if (!Errors.IsEmpty()) { return FinishReport(Report, Errors); }
	USkeleton* Skeleton = LoadObject<USkeleton>(nullptr, *(MannyRoot + TEXT("/Meshes/SK_Mannequin")));
	USkeletalMesh* Preview = LoadObject<USkeletalMesh>(nullptr, *(MannyRoot + TEXT("/Meshes/SKM_Manny_Simple")));
	Require(Skeleton && Preview && Preview->GetSkeleton() == Skeleton, TEXT("Manny preview/skeleton missing or mismatched"), Errors);
	TArray<UAnimSequence*> Clips;
	for (const TCHAR* ClipName : ClipNames)
	{
		UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *(MannyRoot + TEXT("/Anims/") + ClipName));
		Require(Clip && Clip->GetSkeleton() == Skeleton, TEXT("Missing or incompatible clip: ") + FString(ClipName), Errors);
		Clips.Add(Clip);
	}
	const TCHAR* RequiredFields[] = { TEXT("bPlayGrounded"), TEXT("bPlayJump"), TEXT("bPlayDoubleJump"), TEXT("bPlayFall"), TEXT("bPlayLand"),
		TEXT("GroundBlendAlpha"), TEXT("IdleAnimationTime"), TEXT("RunAnimationTime"), TEXT("JumpAnimationTime"), TEXT("FallAnimationTime"), TEXT("LandingAnimationTime"),
		TEXT("LandingAlpha"), TEXT("DashAnimationTime"), TEXT("DashBlendAlpha"), TEXT("RootTranslation"), TEXT("RootRotation"), TEXT("RootLockAlpha"),
		TEXT("UpperArmRotation"), TEXT("ForearmRotation"), TEXT("HandRotation"), TEXT("SwordPoseAlpha"), TEXT("ThumbCurl"), TEXT("FingerCurl") };
	for (const TCHAR* FieldName : RequiredFields)
	{
		const FProperty* Field = FindFProperty<FProperty>(UMVAnimInstance::StaticClass(), FieldName);
		Require(Field && Field->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("Missing Blueprint-readable field: ") + FString(FieldName), Errors);
	}
	if (!Errors.IsEmpty()) { return FinishReport(Report, Errors); }

	UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
	Factory->ParentClass = UMVAnimInstance::StaticClass();
	Factory->TargetSkeleton = Skeleton;
	Factory->PreviewSkeletalMesh = Preview;
	UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get().CreateAsset(
		TEXT("ABP_MVCharacter"), MannyRoot + TEXT("/Anims"), UAnimBlueprint::StaticClass(), Factory));
	UEdGraph* AnimGraph = Blueprint ? FindAnimGraph(Blueprint) : nullptr;
	Require(Blueprint && AnimGraph, TEXT("AnimBlueprint factory did not create an AnimGraph"), Errors);
	if (!Errors.IsEmpty()) { return FinishReport(Report, Errors); }
	// This asset was just created: clear only its factory EventGraph templates.
	// AnimationBlueprintEditor adds an unused TryGetPawnOwner call in its creation
	// callback. NativeUpdateAnimation is called independently by UAnimInstance;
	// the read-only pose graph needs no Blueprint event execution chain.
	TArray<FString> RemovedFactoryNodes;
	for (UEdGraph* EventGraph : Blueprint->UbergraphPages)
	{
		const TArray<TObjectPtr<UEdGraphNode>> TemplateNodes = EventGraph->Nodes;
		for (UEdGraphNode* Node : TemplateNodes)
		{
			RemovedFactoryNodes.Add(Node->GetPathName() + TEXT(" [") + Node->GetClass()->GetName() + TEXT("]"));
			Node->DestroyNode();
		}
	}
	SetStrings(Report, TEXT("removed_factory_event_nodes"), RemovedFactoryNodes);
	FGraphBuilder Builder{ Errors };
	UAnimGraphNode_StateMachine* Machine = Builder.Add<UAnimGraphNode_StateMachine>(AnimGraph, 0, 0);
	FBlueprintEditorUtils::RenameGraph(Machine->EditorStateMachineGraph, TEXT("Locomotion"));
	UAnimationStateMachineGraph* MachineGraph = Machine->EditorStateMachineGraph;
	TArray<UAnimStateNode*> States;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(StateNames); ++Index)
	{
		UAnimStateNode* State = FEdGraphSchemaAction_NewStateNode::SpawnNodeFromTemplate<UAnimStateNode>(
			MachineGraph, NewObject<UAnimStateNode>(), FVector2f(Index * 350.0f, Index % 2 ? -200.0f : 150.0f), false);
		State->bAlwaysResetOnEntry = true;
		FBlueprintEditorUtils::RenameGraph(State->BoundGraph, StateNames[Index]);
		States.Add(State);
		UEdGraph* StateGraph = State->BoundGraph;
		UAnimGraphNode_Base* Pose = nullptr;
		if (Index == 0 || Index == 4)
		{
			Pose = Builder.GroundPose(StateGraph, Clips);
			if (Index == 4)
			{
				UAnimGraphNode_SequenceEvaluator* Landing = Builder.Evaluator(StateGraph, Clips[4], TEXT("LandingAnimationTime"), -100, 320);
				UAnimGraphNode_TwoWayBlend* LandBlend = Builder.Add<UAnimGraphNode_TwoWayBlend>(StateGraph, 350, 0);
				Builder.Bind(LandBlend, TEXT("Alpha"), TEXT("LandingAlpha"), 3);
				Builder.Connect(Pose, TEXT("Pose"), LandBlend, TEXT("A"));
				Builder.Connect(Landing, TEXT("Pose"), LandBlend, TEXT("B"));
				Pose = LandBlend;
			}
		}
		else { Pose = Builder.Evaluator(StateGraph, Index == 3 ? Clips[3] : Clips[2], Index == 3 ? TEXT("FallAnimationTime") : TEXT("JumpAnimationTime"), -200, 0); }
		Builder.Connect(Pose, TEXT("Pose"), State->GetResultNodeInsideState(), TEXT("Result"));
		State->GetResultNodeInsideState()->NodePosX = 800;
	}
	Builder.Connect(MachineGraph->EntryNode, TEXT("Entry"), States[0], TEXT("In"));
	for (int32 From = 0; From < States.Num(); ++From)
	{
		for (int32 To = 0; To < States.Num(); ++To)
		{
			if (From == To) { continue; }
			UAnimStateTransitionNode* Transition = FEdGraphSchemaAction_NewStateNode::SpawnNodeFromTemplate<UAnimStateTransitionNode>(
				MachineGraph, NewObject<UAnimStateTransitionNode>(), FVector2f(From * 350.0f + 160, To * 80.0f), false);
			Transition->CreateConnections(States[From], States[To]);
			Transition->LogicType = ETransitionLogicType::TLT_StandardBlend;
			// PostPlacedNewNode enables fallback by default, but this graph has no
			// inertialization node and retains ordinary crossfades on re-entry.
			Transition->bAllowInertializationForSelfTransitions = false;
			Transition->CrossfadeDuration = From == 4 || To == 4 ? 0.0f : 0.07f;
			Transition->PriorityOrder = To + 1;
			UAnimationTransitionGraph* RuleGraph = CastChecked<UAnimationTransitionGraph>(Transition->BoundGraph);
			Builder.Bind(RuleGraph->MyResultNode, TEXT("bCanEnterTransition"), StateConditions[To]);
		}
	}

	UAnimGraphNode_SequenceEvaluator* Dash = Builder.Evaluator(AnimGraph, Clips[5], TEXT("DashAnimationTime"), 0, 320);
	UAnimGraphNode_TwoWayBlend* DashBlend = Builder.Add<UAnimGraphNode_TwoWayBlend>(AnimGraph, 500, 0);
	Builder.Bind(DashBlend, TEXT("Alpha"), TEXT("DashBlendAlpha"), 4);
	Builder.Connect(Machine, TEXT("Pose"), DashBlend, TEXT("A"));
	Builder.Connect(Dash, TEXT("Pose"), DashBlend, TEXT("B"));
	UAnimGraphNode_LocalToComponentSpace* ToComponent = Builder.Add<UAnimGraphNode_LocalToComponentSpace>(AnimGraph, 850, 0);
	Builder.Connect(DashBlend, TEXT("Pose"), ToComponent, TEXT("LocalPose"));
	UAnimGraphNode_Base* Previous = ToComponent;
	FName OutputPin = TEXT("ComponentPose");
	for (int32 Index = 0; Index < 19; ++Index)
	{
		FName BoneName;
		FName RotationField;
		if (Index == 0) { BoneName = TEXT("root"); RotationField = TEXT("RootRotation"); }
		else if (Index <= 3)
		{
			const TCHAR* ArmBones[] = { TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r") };
			const TCHAR* ArmFields[] = { TEXT("UpperArmRotation"), TEXT("ForearmRotation"), TEXT("HandRotation") };
			BoneName = ArmBones[Index - 1]; RotationField = ArmFields[Index - 1];
		}
		else
		{
			const TCHAR* Fingers[] = { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
			const int32 JointIndex = Index - 4;
			BoneName = FName(*FString::Printf(TEXT("%s_0%d_r"), Fingers[JointIndex / 3], JointIndex % 3 + 1));
			RotationField = JointIndex < 3 ? TEXT("ThumbCurl") : TEXT("FingerCurl");
		}
		UAnimGraphNode_ModifyBone* Modifier = Builder.Add<UAnimGraphNode_ModifyBone>(AnimGraph, 1200 + Index * 450, 0,
			[Index, BoneName](UAnimGraphNode_ModifyBone& NewNode)
			{
				NewNode.Node.BoneToModify.BoneName = BoneName;
				NewNode.Node.TranslationMode = Index == 0 ? BMM_Replace : BMM_Ignore;
				NewNode.Node.TranslationSpace = BCS_ComponentSpace;
				NewNode.Node.RotationMode = Index < 4 ? BMM_Replace : BMM_Additive;
				NewNode.Node.RotationSpace = Index < 4 ? BCS_ComponentSpace : BCS_ParentBoneSpace;
				NewNode.Node.ScaleMode = BMM_Ignore;
			});
		Builder.Bind(Modifier, TEXT("Rotation"), RotationField);
		if (Index == 0)
		{
			Builder.Bind(Modifier, TEXT("Translation"), TEXT("RootTranslation"), 1);
			Builder.Bind(Modifier, TEXT("Alpha"), TEXT("RootLockAlpha"), 2);
		}
		else if (Index < 4) { Builder.Bind(Modifier, TEXT("Alpha"), TEXT("SwordPoseAlpha"), 2); }
		Builder.Connect(Previous, OutputPin, Modifier, TEXT("ComponentPose"));
		Previous = Modifier;
		OutputPin = TEXT("Pose");
	}
	UAnimGraphNode_ComponentToLocalSpace* ToLocal = Builder.Add<UAnimGraphNode_ComponentToLocalSpace>(AnimGraph, 10000, 0);
	Builder.Connect(Previous, OutputPin, ToLocal, TEXT("ComponentPose"));
	TArray<UAnimGraphNode_Root*> Roots;
	AnimGraph->GetNodesOfClass(Roots);
	Require(Roots.Num() == 1, TEXT("AnimGraph requires exactly one output root"), Errors);
	if (Roots.Num() == 1)
	{
		Roots[0]->NodePosX = 10400;
		Builder.Connect(ToLocal, TEXT("Pose"), Roots[0], TEXT("Result"));
	}
	if (!Errors.IsEmpty()) { return FinishReport(Report, Errors); }
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	FCompilerResultsLog CompilerLog;
	FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::None, &CompilerLog);
	Report->SetNumberField(TEXT("compile_errors"), CompilerLog.NumErrors);
	Report->SetNumberField(TEXT("compile_warnings"), CompilerLog.NumWarnings);
	TArray<FString> Messages;
	for (const TSharedRef<FTokenizedMessage>& Message : CompilerLog.Messages) { Messages.Add(Message->ToText().ToString()); }
	SetStrings(Report, TEXT("compile_messages"), Messages);
	Require(CompilerLog.NumErrors == 0, TEXT("AnimBlueprint compilation failed; asset not saved"), Errors);
	Inspect(Blueprint, Report, Errors);
	if (Errors.IsEmpty())
	{
		const bool bSaved = GEditor->GetEditorSubsystem<UEditorAssetSubsystem>()->SaveLoadedAsset(Blueprint, false);
		Report->SetBoolField(TEXT("saved"), bSaved);
		Require(bSaved, TEXT("Saving the new AnimBlueprint failed"), Errors);
	}
	return FinishReport(Report, Errors);
}

FString UMVAnimBlueprintBuilder::InspectMannyAnimBlueprint()
{
	TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	TArray<FString> Errors;
	Inspect(LoadObject<UAnimBlueprint>(nullptr, *BlueprintObject), Report, Errors);
	return FinishReport(Report, Errors);
}
