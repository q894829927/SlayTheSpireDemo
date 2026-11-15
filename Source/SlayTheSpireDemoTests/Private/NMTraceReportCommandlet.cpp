#include "NMTraceReportCommandlet.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonSerializer.h"
#include "TraceServices/AnalysisService.h"
#include "TraceServices/ITraceServicesModule.h"
#include "TraceServices/Model/NetProfiler.h"

int32 UNMTraceReportCommandlet::Main(const FString& Params)
{
	FString InputTrace, Output;
	if (!FParse::Value(*Params,TEXT("InputTrace="),InputTrace) || !FParse::Value(*Params,TEXT("Output="),Output)
		|| !FPaths::FileExists(InputTrace))
	{
		UE_LOG(LogTemp,Error,TEXT("Usage: -run=NMTraceReport -InputTrace=<file.utrace> -Output=<report.json>"));
		return 1;
	}
	auto& Module = FModuleManager::LoadModuleChecked<ITraceServicesModule>(TEXT("TraceServices"));
	const auto Session = Module.GetAnalysisService()->Analyze(*InputTrace);
	if (!Session) { UE_LOG(LogTemp,Error,TEXT("Could not analyze trace: %s"),*InputTrace); return 1; }
	TraceServices::FAnalysisSessionReadScope ReadScope(*Session);
	const TraceServices::INetProfilerProvider* Provider = TraceServices::ReadNetProfilerProvider(*Session);
	if (!Provider || Provider->GetNetTraceVersion() == 0 || Provider->GetGameInstanceCount() == 0)
	{
		UE_LOG(LogTemp,Error,TEXT("Trace has no Networking Insights data; enable net trace before starting PIE."));
		return 1;
	}
	const TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	Report->SetStringField(TEXT("source"),TEXT("UE 5.8 TraceServices::INetProfilerProvider (Networking Insights)"));
	Report->SetStringField(TEXT("trace"),FPaths::ConvertRelativePathToFull(InputTrace));
	Report->SetNumberField(TEXT("net_trace_version"),Provider->GetNetTraceVersion());
	Report->SetNumberField(TEXT("duration_seconds"),Session->GetDurationSeconds());
	TArray<TSharedPtr<FJsonValue>> Connections;
	Provider->ReadGameInstances([&](const TraceServices::FNetProfilerGameInstance& Instance)
	{
		Provider->ReadConnections(Instance.GameInstanceIndex,[&](const TraceServices::FNetProfilerConnection& Connection)
		{
			for (const auto Direction : {TraceServices::Outgoing,TraceServices::Incoming})
			{
				const uint32 Count = Provider->GetPacketCount(Connection.ConnectionIndex,Direction);
				if (Count == 0) { continue; }
				const TSharedRef<FJsonObject> Item = MakeShared<FJsonObject>();
				Item->SetNumberField(TEXT("game_instance"),Instance.GameInstanceIndex);
				Item->SetBoolField(TEXT("server"),Instance.bIsServer);
				Item->SetNumberField(TEXT("connection"),Connection.ConnectionIndex);
				Item->SetStringField(TEXT("direction"),Direction==TraceServices::Outgoing ? TEXT("outgoing") : TEXT("incoming"));
				Item->SetNumberField(TEXT("packets"),Count);
				uint64 Bytes=0, ContentBits=0;
				uint32 Delivered=0, Dropped=0, Unknown=0;
				double First=DBL_MAX, Last=0;
				Provider->EnumeratePackets(Connection.ConnectionIndex,Direction,0,Count-1,[&](const TraceServices::FNetProfilerPacket& Packet)
				{
					Bytes+=Packet.TotalPacketSizeInBytes;
					ContentBits+=Packet.ContentSizeInBits;
					First=FMath::Min(First,Packet.TimeStamp); Last=FMath::Max(Last,Packet.TimeStamp);
					if (Packet.DeliveryStatus==TraceServices::ENetProfilerDeliveryStatus::Delivered) { ++Delivered; }
					else if (Packet.DeliveryStatus==TraceServices::ENetProfilerDeliveryStatus::Dropped) { ++Dropped; }
					else { ++Unknown; }
				});
				Item->SetNumberField(TEXT("first_packet_seconds"),First);
				Item->SetNumberField(TEXT("last_packet_seconds"),Last);
				Item->SetNumberField(TEXT("packet_bytes"),Bytes);
				Item->SetNumberField(TEXT("content_bits"),ContentBits);
				Item->SetNumberField(TEXT("delivered"),Delivered);
				Item->SetNumberField(TEXT("dropped"),Dropped);
				Item->SetNumberField(TEXT("unknown_delivery"),Unknown);
				TArray<TSharedPtr<FJsonValue>> Events;
				TUniquePtr<TraceServices::ITable<TraceServices::FNetProfilerAggregatedStats>> Table(
					Provider->CreateAggregation(Connection.ConnectionIndex,Direction,0,Count-1,0,MAX_uint32));
				TUniquePtr<TraceServices::ITableReader<TraceServices::FNetProfilerAggregatedStats>> Reader(Table->CreateReader());
				for (; Reader->IsValid(); Reader->NextRow())
				{
					const auto& Row = *Reader->GetCurrentRow();
					const TSharedRef<FJsonObject> Event = MakeShared<FJsonObject>();
					Provider->ReadEventType(Row.EventTypeIndex,[&](const TraceServices::FNetProfilerEventType& Type)
					{
						Event->SetStringField(TEXT("name"),Type.Name);
						Event->SetNumberField(TEXT("level"),Type.Level);
					});
					Event->SetNumberField(TEXT("count"),Row.InstanceCount);
					Event->SetNumberField(TEXT("inclusive_bits"),Row.TotalInclusive);
					Event->SetNumberField(TEXT("exclusive_bits"),Row.TotalExclusive);
					Event->SetNumberField(TEXT("max_inclusive_bits"),Row.MaxInclusive);
					Events.Add(MakeShared<FJsonValueObject>(Event));
				}
				Item->SetArrayField(TEXT("events"),Events);
				Connections.Add(MakeShared<FJsonValueObject>(Item));
			}
		});
	});
	Report->SetArrayField(TEXT("connections"),Connections);
	FString Json;
	FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Json));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Output),true);
	if (!FFileHelper::SaveStringToFile(Json,*Output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { return 1; }
	UE_LOG(LogTemp,Display,TEXT("Exported %d connection/direction rows to %s"),Connections.Num(),*Output);
	return Connections.IsEmpty() ? 1 : 0;
}
