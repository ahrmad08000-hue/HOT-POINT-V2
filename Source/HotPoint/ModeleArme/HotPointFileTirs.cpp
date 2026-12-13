#include "ModeleArme/HotPointFileTirs.h"

#include "HotPoint.h"
#include "UI/HotPointTextes.h"

const FHotPointReglagesFileTirs& FHotPointFileTirs::Reglages()
{
	static FHotPointReglagesFileTirs R;
	static bool bLu = false;
	if (!bLu)
	{
		bLu = true;
		TArray<TMap<FString, FString>> Lignes;
		if (!HotPointUI::LireCsv(TEXT("Data/ModeleArmeFile.csv"), Lignes))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("File de tirs : Data/ModeleArmeFile.csv introuvable, réglages par défaut"));
		}
		for (const TMap<FString, FString>& L : Lignes)
		{
			const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
			const float V = HotPointUI::Nombre(L, TEXT("valeur"), -1.f);
			if (V < 0.f)
			{
				continue;
			}
			if (Nom == TEXT("file_max_s"))
			{
				R.FileMaxS = V;
			}
			else if (Nom == TEXT("marge_cadence_pct"))
			{
				R.MargeCadencePct = V;
			}
			else if (Nom == TEXT("remontee_max_s"))
			{
				R.RemonteeMaxS = V;
			}
		}
	}
	return R;
}

double FHotPointFileTirs::Intervalle(float CadenceParS)
{
	if (CadenceParS <= 0.f)
	{
		return 0.0;
	}
	return (1.0 / CadenceParS) / (1.0 + FMath::Max(0.f, Reglages().MargeCadencePct) / 100.0);
}

bool FHotPointFileTirs::Recevoir(int32 Id, double ArriveeS, double HeureTirS, float CadenceParS)
{
	const double I = Intervalle(CadenceParS);
	// sa place : après le précédent d'au moins un intervalle, jamais avant son arrivée (aucun crédit accumulé pendant un silence)
	const double Place = FMath::Max(DernierePlaceS + I, ArriveeS);
	if (Place > ArriveeS + Reglages().FileMaxS + 1.0e-6)
	{
		return false; // plus de 0,5 s de tir en attente : le surplus est refusé
	}
	DernierePlaceS = Place;
	FHotPointTirEnFile& T = Attente.AddDefaulted_GetRef();
	T.Id = Id;
	T.ArriveeS = ArriveeS;
	T.HeureTirS = HeureTirS;
	T.PlaceS = Place;
	return true;
}

int32 FHotPointFileTirs::Traiter(double MaintenantS, TFunctionRef<void(const FHotPointTirEnFile&, double)> Executer)
{
	int32 N = 0;
	const double Remontee = FMath::Max(0.f, Reglages().RemonteeMaxS);
	while (Attente.Num() > 0 && Attente[0].PlaceS <= MaintenantS + 1.0e-6)
	{
		const FHotPointTirEnFile T = Attente[0];
		Attente.RemoveAt(0);
		// jugé à l'heure où il a été tiré, jamais remonté de plus de remontee_max_s, jamais dans le futur
		const double Juge = FMath::Clamp(T.HeureTirS, MaintenantS - Remontee, MaintenantS);
		Executer(T, Juge);
		++N;
	}
	return N;
}
