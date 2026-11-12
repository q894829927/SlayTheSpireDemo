#include "StatusData.h"

FText UStatusData::BuildAutoDescription(int32 StatusAmount) const
{
	TArray<FText> Lines;
	for (const UBattleTrigger* Trigger : Triggers)
	{
		if (!IsValid(Trigger)) return FText::GetEmpty();
		const FText Line = Trigger->GetStatusDescription(StatusAmount);
		if (Line.IsEmpty()) return FText::GetEmpty();
		Lines.Add(Line);
	}
	return FText::Join(FText::AsCultureInvariant(TEXT("\n")), Lines);
}

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#include "../Battle/BattleTextResolver.h"

EDataValidationResult UStatusData::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult ParentResult = Super::IsDataValid(Context);
	TArray<FText> Errors;
	FBattleTextResolver::ValidateStatusDefinition(this, Errors);
	for (int32 Index = 0; Index < Triggers.Num(); ++Index)
	{
		TArray<FText> TriggerErrors;
		if (IsValid(Triggers[Index]))
		{
			Triggers[Index]->ValidateConfiguration(TriggerErrors);
		}
		else
		{
			TriggerErrors.Add(NSLOCTEXT("Status", "NullTrigger", "Trigger 不能为空。"));
		}
		for (const FText& Error : TriggerErrors)
		{
			Errors.Add(FText::Format(NSLOCTEXT("Status", "TriggerConfigurationError", "Status {0}，Trigger[{1}]：{2}"),
				FText::FromString(GetPathName()), FText::AsNumber(Index), Error));
		}
	}
	if (!Errors.IsEmpty())
	{
		for (const FText& Error : Errors)
		{
			Context.AddError(Error);
		}
		return EDataValidationResult::Invalid;
	}

	return ParentResult == EDataValidationResult::Invalid
		? EDataValidationResult::Invalid
		: EDataValidationResult::Valid;
}
#endif
