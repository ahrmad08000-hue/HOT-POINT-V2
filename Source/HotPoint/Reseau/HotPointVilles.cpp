#include "Reseau/HotPointVilles.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ConfigCacheIni.h"

FString HotPointVilles::Annuaire()
{
	FString Url;
	GConfig->GetString(TEXT("PointChaud.Villes"), TEXT("Annuaire"), Url, GGameIni);
	return Url.StartsWith(TEXT("https://")) ? Url : FString();
}

bool HotPointVilles::Configure() { return !Annuaire().IsEmpty(); }

FString HotPointVilles::Choisir(const FString& Json, bool bPolice, const FString& Exclue)
{
	TArray<TSharedPtr<FJsonValue>> Villes;
	if (Json.Len() > 262144 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Villes)) { return {}; }
	const int32 MaxV = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_voleurs"), 10.f));
	const int32 MaxP = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_forces"), 5.f));
	const int32 Fin = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f));
	FString Cible;
	int32 Meilleur = -1, Age = MAX_int32;
	for (const auto& Entree : Villes)
	{
		const TSharedPtr<FJsonObject>* Valeur = nullptr;
		if (!Entree.IsValid() || !Entree->TryGetObject(Valeur) || !Valeur || !Valeur->IsValid()) { continue; }
		const FJsonObject& O = **Valeur;
		FString Hote;
		int32 Port, V, P, RV, RP, S;
		if (!O.TryGetStringField(TEXT("hote"), Hote) || Hote.IsEmpty() || Hote.Len() > 253
			|| Hote.StartsWith(TEXT(".")) || Hote.EndsWith(TEXT(".")) || Hote.Contains(TEXT(".."))
			|| !O.TryGetNumberField(TEXT("port"), Port) || Port < 1 || Port > 65535
			|| !O.TryGetNumberField(TEXT("voleurs"), V) || V < 0 || V > MaxV
			|| !O.TryGetNumberField(TEXT("policiers"), P) || P < 0 || P > MaxP
			|| !O.TryGetNumberField(TEXT("reservesV"), RV) || RV < 0 || RV > MaxV - V
			|| !O.TryGetNumberField(TEXT("reservesP"), RP) || RP < 0 || RP > MaxP - P
			|| !O.TryGetNumberField(TEXT("secondes"), S) || S < 0 || S >= Fin) { continue; }
		bool bValide = true;
		for (TCHAR C : Hote)
		{
			if (!(FChar::IsAlnum(C) || C == TEXT('.') || C == TEXT('-')) || C > 127) { bValide = false; break; }
		}
		if (!bValide || (bPolice ? P + RP >= MaxP : V + RV >= MaxV)) { continue; }
		const FString Adresse = FString::Printf(TEXT("%s:%d"), *Hote, Port);
		if (Adresse.Equals(Exclue, ESearchCase::IgnoreCase)) { continue; }
		const int32 Opposes = bPolice ? V : P;
		if (Opposes > Meilleur || (Opposes == Meilleur && S < Age))
		{
			Meilleur = Opposes;
			Age = S;
			Cible = Adresse;
		}
	}
	return Cible;
}
