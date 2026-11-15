#pragma once

#include "Commandlets/Commandlet.h"
#include "NMTraceReportCommandlet.generated.h"

/** Offline export of the same packet/event provider used by Networking Insights. */
UCLASS()
class UNMTraceReportCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	virtual int32 Main(const FString& Params) override;
};
