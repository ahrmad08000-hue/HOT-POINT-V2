// TM4 — circulation civile : lecture des CSV (voir l'en-tête).

#include "Circulation/HotPointCirculationDonnees.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"

namespace HotPointCircCsv
{
	void DecouperLigne(const FString& Ligne, TArray<FString>& Champs)
	{
		Champs.Reset();
		FString Courant;
		bool bGuillemets = false;
		for (int32 I = 0; I < Ligne.Len(); ++I)
		{
			const TCHAR C = Ligne[I];
			if (C == TEXT('"'))
			{
				if (bGuillemets && I + 1 < Ligne.Len() && Ligne[I + 1] == TEXT('"'))
				{
					Courant.AppendChar(TEXT('"'));
					++I;
				}
				else
				{
					bGuillemets = !bGuillemets;
				}
			}
			else if (C == TEXT(',') && !bGuillemets)
			{
				Champs.Add(Courant.TrimStartAndEnd());
				Courant.Reset();
			}
			else
			{
				Courant.AppendChar(C);
			}
		}
		Champs.Add(Courant.TrimStartAndEnd());
	}

	bool Lire(const FString& Chemin, TArray<TMap<FString, FString>>& Lignes, FString& Erreur)
	{
		Lignes.Reset();
		TArray<FString> Texte;
		if (!FFileHelper::LoadFileToStringArray(Texte, *Chemin) || Texte.Num() == 0)
		{
			Erreur = FString::Printf(TEXT("fichier absent ou vide : %s"), *Chemin);
			return false;
		}
		TArray<FString> Entetes;
		FString Premiere = Texte[0];
		Premiere.RemoveFromStart(TEXT("\xFEFF"));
		DecouperLigne(Premiere, Entetes);
		TArray<FString> Champs;
		for (int32 L = 1; L < Texte.Num(); ++L)
		{
			if (Texte[L].TrimStartAndEnd().IsEmpty())
			{
				continue;
			}
			DecouperLigne(Texte[L], Champs);
			TMap<FString, FString>& Ligne = Lignes.AddDefaulted_GetRef();
			for (int32 C = 0; C < Entetes.Num(); ++C)
			{
				Ligne.Add(Entetes[C], Champs.IsValidIndex(C) ? Champs[C] : FString());
			}
		}
		return true;
	}

	float Nombre(const TMap<FString, FString>& Ligne, const TCHAR* Colonne, float Defaut)
	{
		const FString* V = Ligne.Find(Colonne);
		if (!V || V->IsEmpty() || !FCString::IsNumeric(**V))
		{
			return Defaut;
		}
		return FCString::Atof(**V);
	}

	FString Champ(const TMap<FString, FString>& Ligne, const TCHAR* Colonne)
	{
		const FString* V = Ligne.Find(Colonne);
		return V ? *V : FString();
	}
}

bool FHotPointCircDonnees::Charger(const FString& DossierData, FString& Erreur)
{
	using namespace HotPointCircCsv;
	Valeurs.Reset();
	Textes.Reset();
	Types.Reset();
	Modeles.Reset();
	Teintes.Reset();
	Surfaces.Reset();

	TArray<TMap<FString, FString>> L;
	if (!Lire(DossierData / TEXT("CirculationReglages.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		const FName Nom(*Champ(R, TEXT("Name")));
		Valeurs.Add(Nom, Nombre(R, TEXT("valeur"), 0.f));
		Textes.Add(Nom, Champ(R, TEXT("texte")));
	}

	// les types de route du plan (TypesRoutes.csv), puis ce qu'en fait la circulation (CirculationRoutes.csv)
	if (!Lire(DossierData / TEXT("VilleNeuve/TypesRoutes.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		FHotPointCircTypeRoute T;
		T.Nom = FName(*Champ(R, TEXT("Name")));
		T.VoiesParSens = FMath::Max(1, FMath::RoundToInt(Nombre(R, TEXT("voies_par_sens"), 1.f)));
		T.LargeurVoieM = Nombre(R, TEXT("largeur_voie_m"), 4.f);
		T.TerrePleinM = Nombre(R, TEXT("terre_plein_m"), 0.f);
		T.bSensUnique = Nombre(R, TEXT("sens_unique"), 0.f) > 0.5f;
		Types.Add(T.Nom, T);
	}
	if (!Lire(DossierData / TEXT("CirculationRoutes.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		const FName Nom(*Champ(R, TEXT("Name")));
		FHotPointCircTypeRoute& T = Types.FindOrAdd(Nom);
		T.Nom = Nom;
		T.bCirculation = Nombre(R, TEXT("circulation"), 0.f) > 0.5f;
		T.VitesseKmh = Nombre(R, TEXT("vitesse_kmh"), 50.f);
		T.PoidsApparition = Nombre(R, TEXT("poids_apparition"), 1.f);
		const FString S = Champ(R, TEXT("surface"));
		T.Surface = S.IsEmpty() ? FName(TEXT("Tarmac")) : FName(*S);
	}

	if (!Lire(DossierData / TEXT("CirculationVoitures.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		FHotPointCircModele M;
		M.Nom = FName(*Champ(R, TEXT("Name")));
		M.Modele = Champ(R, TEXT("modele"));
		M.LongueurM = Nombre(R, TEXT("longueur_m"), 4.5f);
		M.LargeurM = Nombre(R, TEXT("largeur_m"), 1.8f);
		M.HauteurM = Nombre(R, TEXT("hauteur_m"), 1.45f);
		M.MasseKg = Nombre(R, TEXT("masse_kg"), 1200.f);
		M.EmpattementM = Nombre(R, TEXT("empattement_m"), 2.6f);
		M.VoieM = Nombre(R, TEXT("voie_m"), 1.5f);
		M.RayonRoueM = Nombre(R, TEXT("rayon_roue_m"), 0.3f);
		// 27/12 : la taille des voitures de rue (Data/VoituresDeRue.csv) ; le maillage suit (HotPointVoitureCirculation)
		const float K = HotPointCarrosserie::ReglageRue(TEXT("echelle"), 1.f);
		for (float* Mesure : { &M.LongueurM, &M.LargeurM, &M.HauteurM, &M.EmpattementM, &M.VoieM, &M.RayonRoueM })
		{
			*Mesure *= K;
		}
		M.Poids = Nombre(R, TEXT("poids"), 1.f);
		M.Teintes = Champ(R, TEXT("teintes"));
		M.RoueModele = Champ(R, TEXT("roue_modele"));
		M.SonBanque = Champ(R, TEXT("son_banque"));
		if (M.Poids > 0.f)
		{
			Modeles.Add(M);
		}
	}
	if (Modeles.Num() == 0)
	{
		Erreur = TEXT("CirculationVoitures.csv : aucune voiture");
		return false;
	}

	if (!Lire(DossierData / TEXT("CirculationCouleurs.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		FHotPointCircTeinte T;
		T.Nom = FName(*Champ(R, TEXT("Name")));
		T.Couleur = FLinearColor(Nombre(R, TEXT("r"), 1.f), Nombre(R, TEXT("g"), 1.f), Nombre(R, TEXT("b"), 1.f), 1.f);
		T.bCommune = Nombre(R, TEXT("commune"), 0.f) > 0.5f;
		T.Poids = Nombre(R, TEXT("poids"), 1.f);
		Teintes.Add(T);
	}

	if (!Lire(DossierData / TEXT("CirculationSurfaces.csv"), L, Erreur))
	{
		return false;
	}
	for (const TMap<FString, FString>& R : L)
	{
		FHotPointCircSurface S;
		S.Nom = FName(*Champ(R, TEXT("Name")));
		S.AdherenceSeche = Nombre(R, TEXT("adherence_seche"), 0.7f);
		S.AdherenceMouillee = Nombre(R, TEXT("adherence_mouillee"), 0.5f);
		S.FrottementStatique = Nombre(R, TEXT("frottement_statique"), 0.f);
		S.Rebond = Nombre(R, TEXT("rebond"), 0.3f);
		S.TypeSurface = FMath::RoundToInt(Nombre(R, TEXT("type_surface"), 0.f));
		S.bRoulable = Nombre(R, TEXT("roulable"), 0.f) > 0.5f;
		Surfaces.Add(S);
	}
	if (Surfaces.Num() == 0)
	{
		Erreur = TEXT("CirculationSurfaces.csv : aucun sol");
		return false;
	}
	return true;
}

float FHotPointCircDonnees::Valeur(FName Nom, float Defaut) const
{
	const float* V = Valeurs.Find(Nom);
	return V ? *V : Defaut;
}

FString FHotPointCircDonnees::Texte(FName Nom) const
{
	const FString* T = Textes.Find(Nom);
	return T ? *T : FString();
}

int32 FHotPointCircDonnees::IndexSurface(FName Nom) const
{
	for (int32 I = 0; I < Surfaces.Num(); ++I)
	{
		if (Surfaces[I].Nom == Nom)
		{
			return I;
		}
	}
	return INDEX_NONE;
}

float FHotPointCircDonnees::Adherence(int32 IndexSurfaceSol, float Mouille01) const
{
	if (!Surfaces.IsValidIndex(IndexSurfaceSol))
	{
		return 0.9f;
	}
	const FHotPointCircSurface& S = Surfaces[IndexSurfaceSol];
	return FMath::Lerp(S.AdherenceSeche, S.AdherenceMouillee, FMath::Clamp(Mouille01, 0.f, 1.f));
}
