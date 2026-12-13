#include "DVKTuningLibrary.h"

#include "DVKTuningPart.h"
#include "DVKVehicleDataAsset.h"

#include "Engine/DataTable.h"

int32 UDVKTuningLibrary::ApplyHighestStages(UDVKVehicleDataAsset* Asset, const UDataTable* PartsTable, const FString& CarName, bool bIncludeNitro)
{
	if (!Asset || !PartsTable) return 0;

	TMap<FString, const FDVKTuningPartRow*> Best;
	TMap<FString, int32> BestStage;
	for (const TPair<FName, uint8*>& Pair : PartsTable->GetRowMap())
	{
		const FDVKTuningPartRow* Part = reinterpret_cast<const FDVKTuningPartRow*>(Pair.Value);
		if (!Part || Part->Car != CarName) continue;
		if (Part->DisplayName.Contains(TEXT("Supercharger")) || Part->DisplayName.Contains(TEXT("Conversion"))) continue;
		if (!bIncludeNitro && Part->DisplayName.Contains(TEXT("Nitro"))) continue;

		FString Family = Part->DisplayName;
		int32 Stage = 0;
		int32 At = INDEX_NONE;
		if (Family.FindLastChar(TEXT('_'), At) && Family.Mid(At + 1).StartsWith(TEXT("Stage")))
		{
			Stage = FCString::Atoi(*Family.Mid(At + 6));
			Family = Family.Left(At);
		}
		if (!BestStage.Contains(Family) || Stage > BestStage[Family])
		{
			BestStage.Add(Family, Stage);
			Best.Add(Family, Part);
		}
	}

	TArray<FDVKTuningModifier> All;
	for (const TPair<FString, const FDVKTuningPartRow*>& P : Best) All.Append(P.Value->Modifiers);
	Asset->ApplyTuningModifiers(All);
	return Best.Num();
}
