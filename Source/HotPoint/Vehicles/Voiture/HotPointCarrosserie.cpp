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
	static void Lire(const FString& Chemin, TMap<FName, FHotPointCarrosserie>& Lignes, bool bRue = false);
}

TMap<FName, FHotPointCarrosserie> HotPointCarrosserie::Toutes()
{
	TMap<FName, FHotPointCarrosserie> Lignes;
	HotPointCarrosseriePrive::Lire(CheminCsv(), Lignes);
	// les voitures rares (TC1 E19) : des voitures du paquet qui ne sont pas dans les 20, avec leur voiture détaillée
	HotPointCarrosseriePrive::Lire(CheminRares(), Lignes);
	return Lignes;
}

const TMap<FName, FHotPointCarrosserie>& HotPointCarrosserie::Legeres()
{
	static const TMap<FName, FHotPointCarrosserie> Catalogue = []()
	{
		TMap<FName, FHotPointCarrosserie> Lignes;
		HotPointCarrosseriePrive::Lire(FPaths::ProjectDir() / TEXT("Data/CarrosseriesLegeres.csv"), Lignes, true);
		return Lignes;
	}();
	return Catalogue;
}

float HotPointCarrosserie::ReglageRue(FName Nom, float ParDefaut)
{
	static const TMap<FName, float> Valeurs = []()
	{
		TMap<FName, float> V;
		FString Texte;
		if (FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/VoituresDeRue.csv"))))
		{
			const FCsvParser Lecteur(Texte);
			for (const TArray<const TCHAR*>& Rang : Lecteur.GetRows())
			{
				if (Rang.Num() > 1 && FString(Rang[1]).IsNumeric())
				{
					V.Add(FName(Rang[0]), FCString::Atof(Rang[1]));
				}
			}
		}
		return V;
	}();
	const float* V = Valeurs.Find(Nom);
	return V ? *V : ParDefaut;
}

void HotPointCarrosseriePrive::Lire(const FString& Chemin, TMap<FName, FHotPointCarrosserie>& Lignes, bool bRue)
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
		if (bRue)
		{
			// Même repère que les instances de la carte (Tools/ville_neuve/voitures_s2.py) : sol à 0, essieux centrés.
			const TArray<const TCHAR*>& Rang = Rangs[Index];
			const FName Ligne(*Case(Rang, TEXT("voiture_paquet")));
			const FName Type(*Case(Rang, TEXT("type_garee")));
			if (Ligne.IsNone() || Type.IsNone() || Lignes.Contains(Ligne))
			{
				continue; // le scooter du décor n'a pas de place de stationnement
			}
			FHotPointCarrosserie C;
			C.TypeGaree = Type;
			const FString Usine = Case(Rang, TEXT("usine_srgb"));
			if (Usine.Len() == 7 && Usine[0] == '#') C.LaqueRue = FLinearColor::FromSRGBColor(FColor::FromHex(Usine));
			C.Camp = TEXT("civil");
			C.Nom = Case(Rang, TEXT("nom"));
			C.Maillage = FSoftObjectPath(Case(Rang, TEXT("modele")));
			C.MaillageRoue = FSoftObjectPath(Case(Rang, TEXT("roue_modele")));
			C.EssieuAvantCm = 50.f * FCString::Atof(*Case(Rang, TEXT("empattement_m")));
			C.EssieuArriereCm = -C.EssieuAvantCm;
			C.VoieAvantCm = 100.f * FCString::Atof(*Case(Rang, TEXT("voie_m")));
			C.CentreRoueZCm = 100.f * FCString::Atof(*Case(Rang, TEXT("rayon_roue_m")));
			if (!C.Nom.IsEmpty() && C.Maillage.IsValid() && C.MaillageRoue.IsValid()
				&& C.EssieuAvantCm > 0.f && C.VoieAvantCm > 0.f && C.CentreRoueZCm > 0.f)
			{
				Lignes.Add(Ligne, MoveTemp(C));
			}
			continue;
		}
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
	// Même collection immuable que pour Legeres. La relecture des réglages ne doit pas
	// analyser deux fichiers par voiture deux fois par seconde.
	static const TMap<FName, FHotPointCarrosserie> Lignes = Toutes();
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
