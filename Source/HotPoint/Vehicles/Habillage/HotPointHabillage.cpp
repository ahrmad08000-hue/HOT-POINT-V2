// L'habillage des voitures jouables (HotPointHabillage.h).

#include "Vehicles/Habillage/HotPointHabillage.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/Csv/CsvParser.h"

namespace HotPointHabillagePrive
{
	struct FTableaux
	{
		bool bLus = false;
		TMap<FString, TArray<FHotPointPeinture>> Peintures;
		TMap<FName, FHotPointEquipementPolice> Police;
	};
	static FTableaux Tableaux;
	static FCriticalSection Verrou;

	/** Un tableau CSV : chaque rang en colonnes nommées */
	static TArray<TMap<FString, FString>> Lire(const FString& Chemin)
	{
		TArray<TMap<FString, FString>> Lignes;
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *Chemin))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Habillage : %s illisible (les voitures gardent leur couleur par défaut)"), *Chemin);
			return Lignes;
		}
		const FCsvParser Lecteur(Texte);
		const FCsvParser::FRows& Rangs = Lecteur.GetRows();
		for (int32 Index = 1; Index < Rangs.Num(); ++Index)
		{
			TMap<FString, FString>& L = Lignes.AddDefaulted_GetRef();
			for (int32 Col = 0; Col < Rangs[Index].Num() && Col < Rangs[0].Num(); ++Col)
			{
				L.Add(FString(Rangs[0][Col]).TrimStartAndEnd(), FString(Rangs[Index][Col]).TrimStartAndEnd());
			}
		}
		return Lignes;
	}

	static float Nombre(const TMap<FString, FString>& L, const TCHAR* Nom, float Defaut)
	{
		const FString* V = L.Find(Nom);
		return V && !V->IsEmpty() ? FCString::Atof(**V) : Defaut;
	}

	static float CadenceDuMotif(const FString& Motif)
	{
		if (Motif.Contains(TEXT("strobo")))
		{
			return 6.f;
		}
		if (Motif.Contains(TEXT("quadruple")))
		{
			return 3.5f;
		}
		if (Motif.Contains(TEXT("triple")))
		{
			return 3.f;
		}
		if (Motif.Contains(TEXT("double")))
		{
			return 2.5f;
		}
		if (Motif.Contains(TEXT("lent")) || Motif.Contains(TEXT("rotation")))
		{
			return 1.5f;
		}
		return 2.f;
	}

	static const FTableaux& Charger()
	{
		FScopeLock Garde(&Verrou);
		if (Tableaux.bLus)
		{
			return Tableaux;
		}
		Tableaux = FTableaux();
		Tableaux.bLus = true;
		for (const TMap<FString, FString>& L : Lire(HotPointHabillage::CheminPeintures()))
		{
			const FString* Voiture = L.Find(TEXT("voiture"));
			const FString* Srgb = L.Find(TEXT("srgb"));
			if (!Voiture || !Srgb || Voiture->IsEmpty() || Srgb->IsEmpty())
			{
				continue;
			}
			FHotPointPeinture P;
			P.Nom = L.FindRef(TEXT("nom_couleur"));
			P.Famille = L.FindRef(TEXT("famille"));
			P.Couleur = FLinearColor::FromSRGBColor(FColor::FromHex(*Srgb));
			P.Metal = Nombre(L, TEXT("metal"), 0.4f);
			P.Rugosite = Nombre(L, TEXT("rugosite"), 0.35f);
			P.RugositeVernis = Nombre(L, TEXT("rugosite_vernis"), 0.03f);
			P.Paillettes = Nombre(L, TEXT("paillettes"), 0.f);
			P.bLivree = L.FindRef(TEXT("sorte")) == TEXT("livree");
			const int32 N = FCString::Atoi(*L.FindRef(TEXT("n")));
			TArray<FHotPointPeinture>& Liste = Tableaux.Peintures.FindOrAdd(*Voiture);
			if (Liste.Num() <= N)
			{
				Liste.SetNum(N + 1);
			}
			Liste[N] = P;
		}
		for (const TMap<FString, FString>& L : Lire(HotPointHabillage::CheminPolice()))
		{
			const FString Nom = L.FindRef(TEXT("nom"));
			if (Nom.IsEmpty())
			{
				continue;
			}
			FHotPointEquipementPolice E;
			E.Livree = L.FindRef(TEXT("livree"));
			E.Feux = L.FindRef(TEXT("feux"));
			E.Motif = L.FindRef(TEXT("motif_feux"));
			E.CadenceHz = CadenceDuMotif(E.Motif);
			E.SirenePatrouille = L.FindRef(TEXT("sirene_patrouille"));
			E.SirenePoursuite = L.FindRef(TEXT("sirene_poursuite"));
			Tableaux.Police.Add(FName(*Nom), E);
		}
		return Tableaux;
	}
}

FString HotPointHabillage::CheminPeintures()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("Peintures.csv"));
}

FString HotPointHabillage::CheminPolice()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("CarrosseriesPolice.csv"));
}

TArray<FHotPointPeinture> HotPointHabillage::Peintures(const FString& Voiture)
{
	const HotPointHabillagePrive::FTableaux& T = HotPointHabillagePrive::Charger();
	const TArray<FHotPointPeinture>* Liste = T.Peintures.Find(Voiture);
	return Liste ? *Liste : TArray<FHotPointPeinture>();
}

bool HotPointHabillage::Police(const FString& Voiture, FHotPointEquipementPolice& Out)
{
	const HotPointHabillagePrive::FTableaux& T = HotPointHabillagePrive::Charger();
	if (const FHotPointEquipementPolice* E = T.Police.Find(FName(*Voiture)))
	{
		Out = *E;
		return true;
	}
	return false;
}

void HotPointHabillage::Recharger()
{
	FScopeLock Garde(&HotPointHabillagePrive::Verrou);
	HotPointHabillagePrive::Tableaux = HotPointHabillagePrive::FTableaux();
}

bool HotPointHabillage::CouleurInterditeHorsPolice(const FColor& Srgb)
{
	const FLinearColor Hsv = FLinearColor(Srgb.R / 255.f, Srgb.G / 255.f, Srgb.B / 255.f).LinearRGBToHSV();
	const float Teinte = Hsv.R;
	const float Saturation = Hsv.G;
	// un noir ou un gris (très sombre, ou presque sans couleur) n'est d'aucune famille vive (même règle que Tools/voitures_3d/peintures.py)
	if (Hsv.B < 0.16f || Saturation < 0.12f)
	{
		return false;
	}
	const bool bBleu = Teinte >= 180.f && Teinte <= 255.f && Saturation > 0.35f;
	const bool bOrange = Teinte >= 15.f && Teinte <= 40.f && Saturation > 0.5f;
	return bBleu || bOrange;
}
