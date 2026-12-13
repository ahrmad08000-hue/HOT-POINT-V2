// Les carrosseries 3D des voitures du paquet (HotPointCarrosserie.h).

#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

FString HotPointCarrosserie::CheminCsv()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("Carrosseries.csv"));
}

FString HotPointCarrosserie::CheminRares()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("CarrosseriesRares.csv"));
}

namespace HotPointCarrosseriePrive
{
	static void Lire(const FString& Chemin, TMap<FName, FHotPointCarrosserie>& Lignes);
}

TMap<FName, FHotPointCarrosserie> HotPointCarrosserie::Toutes()
{
	TMap<FName, FHotPointCarrosserie> Lignes;
	HotPointCarrosseriePrive::Lire(CheminCsv(), Lignes);
	// les voitures rares (TC1 E19) : des voitures du paquet qui ne sont pas dans les 20, avec leur voiture détaillée
	HotPointCarrosseriePrive::Lire(CheminRares(), Lignes);
	return Lignes;
}

void HotPointCarrosseriePrive::Lire(const FString& Chemin, TMap<FName, FHotPointCarrosserie>& Lignes)
{
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *Chemin))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Carrosseries : %s illisible, ces voitures restent des boîtes"), *Chemin);
		return;
	}
	const FCsvParser Lecteur(Texte);
	const FCsvParser::FRows& Rangs = Lecteur.GetRows();
	if (Rangs.Num() < 2)
	{
		return;
	}
	// les colonnes par leur nom (l'ordre peut changer)
	TMap<FString, int32> Colonnes;
	for (int32 Index = 0; Index < Rangs[0].Num(); ++Index)
	{
		Colonnes.Add(FString(Rangs[0][Index]).TrimStartAndEnd(), Index);
	}
	auto Case = [&Colonnes](const TArray<const TCHAR*>& Rang, const TCHAR* Nom) -> FString
	{
		const int32* Index = Colonnes.Find(Nom);
		return Index && Rang.IsValidIndex(*Index) ? FString(Rang[*Index]).TrimStartAndEnd() : FString();
	};
	for (int32 Index = 1; Index < Rangs.Num(); ++Index)
	{
		const FString Nom = Case(Rangs[Index], TEXT("Name"));
		const FString Maillage = Case(Rangs[Index], TEXT("maillage"));
		const FString Modele = Case(Rangs[Index], TEXT("modele3d"));
		// une ligne a sa carrosserie simple ou sa voiture détaillée (les rares n'ont que la seconde) ; une ligne déjà lue reste
		if (Nom.IsEmpty() || (Maillage.IsEmpty() && Modele.IsEmpty()) || Lignes.Contains(FName(*Nom)))
		{
			continue;
		}
		FHotPointCarrosserie& C = Lignes.Add(FName(*Nom));
		C.Maillage = Maillage.IsEmpty() ? FSoftObjectPath() : FSoftObjectPath(Maillage);
		C.Camp = Case(Rangs[Index], TEXT("camp"));
		C.EssieuAvantCm = FCString::Atof(*Case(Rangs[Index], TEXT("essieu_avant_cm")));
		C.EssieuArriereCm = FCString::Atof(*Case(Rangs[Index], TEXT("essieu_arriere_cm")));
		C.VoieAvantCm = FCString::Atof(*Case(Rangs[Index], TEXT("voie_avant_cm")));
		C.CentreRoueZCm = FCString::Atof(*Case(Rangs[Index], TEXT("centre_roue_z_cm")));
		C.Nom = Case(Rangs[Index], TEXT("nom"));
		C.Modele3D = Modele.IsEmpty() ? FSoftObjectPath() : FSoftObjectPath(Modele);
	}
}

bool HotPointCarrosserie::Trouver(FName Ligne, FHotPointCarrosserie& Out)
{
	const TMap<FName, FHotPointCarrosserie> Lignes = Toutes();
	if (const FHotPointCarrosserie* C = Lignes.Find(Ligne))
	{
		Out = *C;
		return true;
	}
	return false;
}

bool HotPointCarrosserie::Pour(FName Ligne, const FString& Camp, FHotPointCarrosserie& Out)
{
	const TMap<FName, FHotPointCarrosserie> Lignes = Toutes();
	const FHotPointCarrosserie* Propre = Lignes.Find(Ligne);
	if (!Camp.IsEmpty() && (!Propre || Propre->Camp != Camp))
	{
		if (const FHotPointCarrosserie* DuCamp = Lignes.Find(FName(*Camp.ToUpper())))
		{
			Out = *DuCamp;
			return true;
		}
	}
	if (Propre)
	{
		Out = *Propre;
		return true;
	}
	return false;
}

bool HotPointCarrosserie::PlacementPoursuite(const FHotPointCarrosserie& C, double DemiEmpattementCm, double DemiVoieCm, double CentreRoueReposZCm,
	FVector& Lieu, FVector& Echelle)
{
	if (C.EssieuAvantCm <= C.EssieuArriereCm || DemiEmpattementCm <= 0.0)
	{
		return false;
	}
	const double K = 2.0 * DemiEmpattementCm / (C.EssieuAvantCm - C.EssieuArriereCm);
	const double KY = C.VoieAvantCm > 0.f ? K * FMath::Clamp(2.0 * DemiVoieCm / (K * C.VoieAvantCm), 0.9, 1.1) : K;
	Lieu = FVector(-K * 0.5 * (C.EssieuAvantCm + C.EssieuArriereCm), 0.0, CentreRoueReposZCm - K * C.CentreRoueZCm);
	Echelle = FVector(K, KY, K);
	return true;
}
