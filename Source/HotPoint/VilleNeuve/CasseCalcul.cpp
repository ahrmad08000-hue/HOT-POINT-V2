#include "VilleNeuve/CasseCalcul.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	/** Colonnes obligatoires du CSV des types (la colonne « note », libre, est la dernière et peut contenir des virgules) */
	const TCHAR* const Colonnes[] = { TEXT("Name"), TEXT("cassable"), TEXT("maillages"), TEXT("forme"), TEXT("rayon_m"), TEXT("perte_pct"),
		TEXT("perte_max_kmh"), TEXT("masse_kg"), TEXT("envol"), TEXT("eclats"), TEXT("couleur_eclats"), TEXT("retour_s"), TEXT("valeur") };

	bool LireNombre(const FString& Texte, double& Sortie)
	{
		const FString Propre = Texte.TrimStartAndEnd();
		return !Propre.IsEmpty() && LexTryParseString(Sortie, *Propre);
	}
}

FString HotPointCasseCalcul::Chemin()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Cassables.csv"));
}

bool HotPointCasseCalcul::Lire(const FString& Texte, TArray<FHotPointCasseType>& Types, FHotPointCasseReglages& Reglages, TArray<FString>& Erreurs)
{
	Types.Reset();
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes, true);
	int32 Premiere = 0;
	while (Premiere < Lignes.Num() && (Lignes[Premiere].TrimStart().IsEmpty() || Lignes[Premiere].TrimStart().StartsWith(TEXT("#"))))
	{
		++Premiere;
	}
	if (Premiere >= Lignes.Num())
	{
		Erreurs.Add(TEXT("Cassables.csv vide"));
		return false;
	}
	TArray<FString> Tete;
	Lignes[Premiere].ParseIntoArray(Tete, TEXT(","), false);
	TMap<FString, int32> Index;
	for (int32 I = 0; I < Tete.Num(); ++I)
	{
		Index.Add(Tete[I].TrimStartAndEnd(), I);
	}
	bool bColonnes = true;
	for (const TCHAR* C : Colonnes)
	{
		if (!Index.Contains(C))
		{
			Erreurs.Add(FString::Printf(TEXT("Cassables.csv : colonne « %s » absente"), C));
			bColonnes = false;
		}
	}
	if (!bColonnes)
	{
		return false;
	}
	auto Champ = [&Index](const TArray<FString>& V, const TCHAR* Nom) -> FString
	{
		const int32 I = Index.FindChecked(Nom);
		return V.IsValidIndex(I) ? V[I].TrimStartAndEnd() : FString();
	};

	for (int32 L = Premiere + 1; L < Lignes.Num(); ++L)
	{
		const FString& Ligne = Lignes[L];
		if (Ligne.TrimStart().IsEmpty() || Ligne.TrimStart().StartsWith(TEXT("#")))
		{
			continue;
		}
		TArray<FString> V;
		Ligne.ParseIntoArray(V, TEXT(","), false);
		const FString Nom = Champ(V, TEXT("Name"));
		if (Nom.IsEmpty())
		{
			continue;
		}
		const int32 NumeroLigne = L + 1;
		auto Nombre = [&](const TCHAR* Colonne, double Defaut, bool bObligatoire) -> double
		{
			const FString T = Champ(V, Colonne);
			double D = Defaut;
			if (T.IsEmpty())
			{
				if (bObligatoire)
				{
					Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d (%s) : « %s » vide"), NumeroLigne, *Nom, Colonne));
				}
				return Defaut;
			}
			if (!LireNombre(T, D))
			{
				Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d (%s) : « %s » = « %s » n'est pas un nombre"), NumeroLigne, *Nom, Colonne, *T));
				return Defaut;
			}
			return D;
		};

		// les réglages communs
		if (Nom.StartsWith(TEXT("_")))
		{
			const double Valeur = Nombre(TEXT("valeur"), 0.0, true);
			const FString Cle = Nom.Mid(1);
			if (Cle == TEXT("intervalle_perte_s")) { Reglages.IntervallePerteS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("perte_max_pct_par_s")) { Reglages.PerteMaxPctParS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("retour_distance_m")) { Reglages.RetourDistanceM = static_cast<float>(Valeur); }
			else if (Cle == TEXT("confirmation_s")) { Reglages.ConfirmationS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("debris_max")) { Reglages.DebrisMax = FMath::RoundToInt(Valeur); }
			else if (Cle == TEXT("eclats_max")) { Reglages.EclatsMax = FMath::RoundToInt(Valeur); }
			else if (Cle == TEXT("debris_duree_s")) { Reglages.DebrisDureeS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("eclats_duree_s")) { Reglages.EclatsDureeS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("debris_distance_m")) { Reglages.DebrisDistanceM = static_cast<float>(Valeur); }
			else if (Cle == TEXT("envol_max_ms")) { Reglages.EnvolMaxMS = static_cast<float>(Valeur); }
			else if (Cle == TEXT("marge_bas_m")) { Reglages.MargeBasM = static_cast<float>(Valeur); }
			else if (Cle == TEXT("case_m")) { Reglages.CaseM = static_cast<float>(FMath::Max(1.0, Valeur)); }
			else if (Cle == TEXT("secousse_echelle")) { Reglages.SecousseEchelle = static_cast<float>(FMath::Max(0.0, Valeur)); }
			else if (Cle == TEXT("secousse_pleine_kmh")) { Reglages.SecoussePleineKmh = static_cast<float>(FMath::Max(0.1, Valeur)); }
			else if (Cle == TEXT("secousse_duree_s")) { Reglages.SecousseDureeS = static_cast<float>(FMath::Max(0.0, Valeur)); }
			else if (Cle == TEXT("secousse_frequence_hz")) { Reglages.SecousseFrequenceHz = static_cast<float>(FMath::Max(0.0, Valeur)); }
			else if (Cle == TEXT("secousse_tangage_deg")) { Reglages.SecousseTangageDeg = static_cast<float>(Valeur); }
			else if (Cle == TEXT("secousse_roulis_deg")) { Reglages.SecousseRoulisDeg = static_cast<float>(Valeur); }
			else if (Cle == TEXT("secousse_hauteur_cm")) { Reglages.SecousseHauteurCm = static_cast<float>(Valeur); }
			else if (Cle == TEXT("vitre_maintien_s")) { Reglages.VitreMaintienS = static_cast<float>(FMath::Max(0.0, Valeur)); }
			else if (Cle == TEXT("vitre_proche_m")) { Reglages.VitreProcheM = static_cast<float>(FMath::Max(0.1, Valeur)); }
			else if (Cle == TEXT("vitre_crime_distance_m")) { Reglages.VitreCrimeDistanceM = static_cast<float>(FMath::Max(0.0, Valeur)); }
			else if (Cle == TEXT("son_variantes")) { Reglages.SonVariantes = FMath::Clamp(FMath::RoundToInt(Valeur), 0, 50); }
			else if (Cle == TEXT("son_distance_m")) { Reglages.SonDistanceM = static_cast<float>(FMath::Max(1.0, Valeur)); }
			else if (Cle == TEXT("son_simultanes")) { Reglages.SonSimultanes = FMath::Clamp(FMath::RoundToInt(Valeur), 1, 32); }
			else if (Cle == TEXT("solide_rayon_m")) { Reglages.SolideRayonM = static_cast<float>(FMath::Clamp(Valeur, 0.0, 50.0)); }
			else if (Cle == TEXT("solide_max")) { Reglages.SolideMax = FMath::Clamp(FMath::RoundToInt(Valeur), 0, 2048); }
			else
			{
				Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d : réglage inconnu « %s »"), NumeroLigne, *Nom));
			}
			continue;
		}

		FHotPointCasseType T;
		T.Nom = FName(*Nom);
		T.bCassable = Nombre(TEXT("cassable"), 1.0, true) != 0.0;
		TArray<FString> Maillages;
		Champ(V, TEXT("maillages")).ParseIntoArray(Maillages, TEXT("|"), true);
		for (const FString& M : Maillages)
		{
			T.Maillages.Add(FName(*M.TrimStartAndEnd()));
		}
		const FString Forme = Champ(V, TEXT("forme"));
		if (Forme != TEXT("poteau") && Forme != TEXT("boite") && Forme != TEXT("vitre"))
		{
			Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d (%s) : forme « %s » (poteau, boite ou vitre)"), NumeroLigne, *Nom, *Forme));
		}
		T.bVitre = Forme == TEXT("vitre");
		T.bPoteau = Forme == TEXT("poteau");
		// une vitre vient de Vitres.csv (aucun maillage) ; les autres types sont reconnus par leurs maillages
		if (T.Maillages.IsEmpty() && !T.bVitre)
		{
			Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d (%s) : aucun maillage"), NumeroLigne, *Nom));
		}
		T.RayonM = static_cast<float>(Nombre(TEXT("rayon_m"), T.RayonM, T.bPoteau));
		T.PertePct = static_cast<float>(Nombre(TEXT("perte_pct"), T.PertePct, true));
		T.PerteMaxKmh = static_cast<float>(Nombre(TEXT("perte_max_kmh"), T.PerteMaxKmh, true));
		T.MasseKg = static_cast<float>(Nombre(TEXT("masse_kg"), T.MasseKg, true));
		T.Envol = static_cast<float>(Nombre(TEXT("envol"), T.Envol, true));
		T.Eclats = FMath::Max(0, FMath::RoundToInt(Nombre(TEXT("eclats"), 0.0, false)));
		const FString Couleur = Champ(V, TEXT("couleur_eclats"));
		if (!Couleur.IsEmpty())
		{
			T.CouleurEclats = FLinearColor(FColor::FromHex(Couleur));
		}
		T.RetourS = static_cast<float>(Nombre(TEXT("retour_s"), T.RetourS, true));
		// la colonne « son » est facultative (08/11) : un ancien CSV sans elle se lit encore
		if (Index.Contains(TEXT("son")))
		{
			const FString Son = Champ(V, TEXT("son"));
			T.Son = Son.IsEmpty() ? NAME_None : FName(*Son);
		}
		if (T.PertePct < 0.f || T.PertePct > 100.f || T.PerteMaxKmh < 0.f || T.RetourS < 0.f || T.MasseKg <= 0.f)
		{
			Erreurs.Add(FString::Printf(TEXT("Cassables.csv ligne %d (%s) : perte entre 0 et 100 %%, plafond, retour positifs, masse > 0"), NumeroLigne, *Nom));
		}
		Types.Add(MoveTemp(T));
	}
	if (Types.IsEmpty())
	{
		Erreurs.Add(TEXT("Cassables.csv : aucun type d'objet"));
	}
	return !Types.IsEmpty();
}

bool HotPointCasseCalcul::LireFichier(TArray<FHotPointCasseType>& Types, FHotPointCasseReglages& Reglages, TArray<FString>& Erreurs)
{
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *Chemin()))
	{
		Erreurs.Add(FString::Printf(TEXT("%s introuvable"), *Chemin()));
		return false;
	}
	return Lire(Texte, Types, Reglages, Erreurs);
}

double HotPointCasseCalcul::PerteBrute(const FHotPointCasseType& Type, double VitesseCmS)
{
	const double V = FMath::Max(0.0, VitesseCmS);
	return FMath::Min(V * Type.PertePct / 100.0, Type.PerteMaxKmh / 0.036);
}

bool HotPointCasseCalcul::Touche(const FVector& PlaceAvant, const FVector& Place, const FQuat& Rotation, const FVector& Demi, double MargeBas,
	const FVector2D& Centre, double Rayon, double Bas, double Haut)
{
	// hauteurs : la boîte sur tout le pas (les roues comprises) contre l'objet
	const double BasVoiture = FMath::Min(PlaceAvant.Z, Place.Z) - Demi.Z - MargeBas;
	const double HautVoiture = FMath::Max(PlaceAvant.Z, Place.Z) + Demi.Z;
	if (Bas >= HautVoiture || Haut <= BasVoiture)
	{
		return false;
	}
	// vu d'en haut, dans le repère de la voiture (son cap à la fin du pas) : l'objet va de L0 à L1 ; la boîte élargie du rayon
	const double Cap = FMath::DegreesToRadians(Rotation.Rotator().Yaw);
	const double C = FMath::Cos(Cap);
	const double S = FMath::Sin(Cap);
	auto Local = [C, S, &Centre](const FVector& P)
	{
		const double Dx = Centre.X - P.X;
		const double Dy = Centre.Y - P.Y;
		return FVector2D(C * Dx + S * Dy, -S * Dx + C * Dy);
	};
	const FVector2D L0 = Local(PlaceAvant);
	const FVector2D L1 = Local(Place);
	const FVector2D D = L1 - L0;
	const double Ex = Demi.X + Rayon;
	const double Ey = Demi.Y + Rayon;
	double TMin = 0.0;
	double TMax = 1.0;
	auto Tranche = [&TMin, &TMax](double Debut, double Dir, double Limite)
	{
		if (FMath::Abs(Dir) < 1.0e-9)
		{
			return Debut >= -Limite && Debut <= Limite;
		}
		double T1 = (-Limite - Debut) / Dir;
		double T2 = (Limite - Debut) / Dir;
		if (T1 > T2)
		{
			Swap(T1, T2);
		}
		TMin = FMath::Max(TMin, T1);
		TMax = FMath::Min(TMax, T2);
		return TMin <= TMax;
	};
	return Tranche(L0.X, D.X, Ex) && Tranche(L0.Y, D.Y, Ey);
}

void HotPointCasseCalcul::CerclesBoite(const FBox& Boite, const FTransform& Transfo, TArray<FVector2D>& Centres, double& Rayon)
{
	Centres.Reset();
	const FVector Echelle = Transfo.GetScale3D().GetAbs();
	const FVector Milieu = Boite.GetCenter();
	const FVector Demi = Boite.GetExtent();
	const double Ex = Demi.X * FMath::Max(Echelle.X, 0.01);
	const double Ey = Demi.Y * FMath::Max(Echelle.Y, 0.01);
	const bool bLongX = Ex >= Ey;
	const double Long = bLongX ? Ex : Ey;
	Rayon = FMath::Max(10.0, bLongX ? Ey : Ex);
	const int32 N = FMath::Clamp(FMath::CeilToInt(Long / Rayon), 1, 12);
	for (int32 I = 0; I < N; ++I)
	{
		// de -Long + Rayon à +Long - Rayon, régulièrement (au milieu s'il n'y en a qu'un)
		const double U = N == 1 ? 0.0 : (-1.0 + 2.0 * I / (N - 1)) * FMath::Max(0.0, Long - Rayon);
		FVector Point = Milieu;
		if (bLongX)
		{
			Point.X += U / FMath::Max(Echelle.X, 0.01);
		}
		else
		{
			Point.Y += U / FMath::Max(Echelle.Y, 0.01);
		}
		const FVector Monde = Transfo.TransformPosition(Point);
		Centres.Add(FVector2D(Monde.X, Monde.Y));
	}
}

FString HotPointCasseCalcul::CheminVitres()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Vitres.csv"));
}

bool HotPointCasseCalcul::LireVitres(const FString& Texte, TArray<FHotPointVitre>& Vitres, TArray<FString>& Erreurs)
{
	Vitres.Reset();
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes, true);
	if (Lignes.IsEmpty())
	{
		Erreurs.Add(TEXT("Vitres.csv vide"));
		return false;
	}
	TArray<FString> Tete;
	Lignes[0].ParseIntoArray(Tete, TEXT(","), false);
	TMap<FString, int32> Index;
	for (int32 I = 0; I < Tete.Num(); ++I)
	{
		Index.Add(Tete[I].TrimStartAndEnd(), I);
	}
	const TCHAR* const ColonnesVitres[] = { TEXT("Name"), TEXT("type"), TEXT("x_cm"), TEXT("y_cm"), TEXT("z_cm"), TEXT("nx"), TEXT("ny"),
		TEXT("largeur_cm"), TEXT("hauteur_cm") };
	int32 Col[9];
	int32 ColMax = 0;
	for (int32 C = 0; C < 9; ++C)
	{
		const int32* I = Index.Find(ColonnesVitres[C]);
		if (!I)
		{
			Erreurs.Add(FString::Printf(TEXT("Vitres.csv : colonne « %s » absente"), ColonnesVitres[C]));
			return false;
		}
		Col[C] = *I;
		ColMax = FMath::Max(ColMax, *I);
	}
	Vitres.Reserve(Lignes.Num());
	for (int32 L = 1; L < Lignes.Num(); ++L)
	{
		TArray<FString> V;
		Lignes[L].ParseIntoArray(V, TEXT(","), false);
		if (V.Num() <= ColMax)
		{
			if (!Lignes[L].TrimStartAndEnd().IsEmpty())
			{
				Erreurs.Add(FString::Printf(TEXT("Vitres.csv ligne %d : colonnes manquantes"), L + 1));
			}
			continue;
		}
		double N[7];
		bool bLu = true;
		for (int32 C = 0; C < 7; ++C)
		{
			bLu &= LireNombre(V[Col[C + 2]], N[C]);
		}
		const FVector Normale = FVector(N[3], N[4], 0.0).GetSafeNormal();
		if (!bLu || Normale.IsNearlyZero() || N[5] <= 0.0 || N[6] <= 0.0)
		{
			Erreurs.Add(FString::Printf(TEXT("Vitres.csv ligne %d (%s) : nombre illisible, normale nulle ou taille nulle"), L + 1, *V[Col[0]]));
			continue;
		}
		FHotPointVitre Vitre;
		Vitre.Nom = FName(*V[Col[0]].TrimStartAndEnd());
		Vitre.Type = FName(*V[Col[1]].TrimStartAndEnd());
		Vitre.Centre = FVector(N[0], N[1], N[2]);
		Vitre.Normale = Normale;
		Vitre.LargeurCm = static_cast<float>(N[5]);
		Vitre.HauteurCm = static_cast<float>(N[6]);
		Vitres.Add(Vitre);
	}
	return true;
}

bool HotPointCasseCalcul::LireFichierVitres(TArray<FHotPointVitre>& Vitres, TArray<FString>& Erreurs)
{
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *CheminVitres()))
	{
		Erreurs.Add(FString::Printf(TEXT("%s introuvable"), *CheminVitres()));
		return false;
	}
	return LireVitres(Texte, Vitres, Erreurs);
}

bool HotPointCasseCalcul::DansVitre(const FHotPointVitre& Vitre, const FVector& Point, double MargeCm)
{
	const FVector D = Point - Vitre.Centre;
	return FMath::Abs(FVector::DotProduct(D, Vitre.Normale)) <= MargeCm
		&& FMath::Abs(FVector::DotProduct(D, Vitre.Largeur())) <= 0.5 * Vitre.LargeurCm
		&& FMath::Abs(D.Z) <= 0.5 * Vitre.HauteurCm;
}

double HotPointCasseCalcul::DistanceVitre(const FHotPointVitre& Vitre, const FVector& Point)
{
	const FVector D = Point - Vitre.Centre;
	const double Devant = FVector::DotProduct(D, Vitre.Normale);
	const double Cote = FMath::Max(0.0, FMath::Abs(FVector::DotProduct(D, Vitre.Largeur())) - 0.5 * Vitre.LargeurCm);
	const double Haut = FMath::Max(0.0, FMath::Abs(D.Z) - 0.5 * Vitre.HauteurCm);
	return FMath::Sqrt(Devant * Devant + Cote * Cote + Haut * Haut);
}

void HotPointCasseCalcul::CerclesVitre(const FHotPointVitre& Vitre, double RayonCm, TArray<FVector2D>& Centres)
{
	Centres.Reset();
	const FVector Sens = Vitre.Largeur();
	const double Demi = 0.5 * Vitre.LargeurCm;
	const int32 N = FMath::Clamp(FMath::CeilToInt(Vitre.LargeurCm / FMath::Max(1.0, 2.0 * RayonCm)), 1, 64);
	for (int32 I = 0; I < N; ++I)
	{
		// de -Demi + Rayon à +Demi - Rayon, régulièrement (au milieu s'il n'y en a qu'un)
		const double U = N == 1 ? 0.0 : (-1.0 + 2.0 * I / (N - 1)) * FMath::Max(0.0, Demi - RayonCm);
		const FVector P = Vitre.Centre + Sens * U;
		Centres.Add(FVector2D(P.X, P.Y));
	}
}

void HotPointCasseCalcul::VariantesSon(int32 N, int32 Total, TArray<int32>& Numeros)
{
	Numeros.Reset();
	const int32 Garde = FMath::Clamp(N, 0, Total);
	for (int32 I = 0; I < Garde; ++I)
	{
		Numeros.AddUnique(Garde == 1 ? 1 : 1 + FMath::RoundToInt(static_cast<double>(I) * (Total - 1) / (Garde - 1)));
	}
}

FString HotPointCasseCalcul::CheminSon(FName Famille, int32 Numero)
{
	const FString Nom = FString::Printf(TEXT("%s_%03d_Cue"), *Famille.ToString(), Numero);
	return FString::Printf(TEXT("/Game/Crash_and_Smash-Designed/cues/%s.%s"), *Nom, *Nom);
}

float HotPointCasseCalcul::VolumeSon(double VitesseCmS)
{
	return static_cast<float>(FMath::Lerp(0.4, 1.0, FMath::Clamp(VitesseCmS / 3000.0, 0.0, 1.0)));
}

float HotPointCasseCalcul::EchelleSecousse(double PerteKmh, const FHotPointCasseReglages& Reglages)
{
	if (Reglages.SecousseEchelle <= 0.f || PerteKmh <= 0.0)
	{
		return 0.f;
	}
	return Reglages.SecousseEchelle * static_cast<float>(FMath::Min(1.0, PerteKmh / FMath::Max(0.1, static_cast<double>(Reglages.SecoussePleineKmh))));
}

bool HotPointCasseCalcul::Secousse(double T, const FHotPointCasseReglages& Reglages, FRotator& Rotation, double& HauteurCm)
{
	Rotation = FRotator::ZeroRotator;
	HauteurCm = 0.0;
	const double Duree = Reglages.SecousseDureeS;
	if (Duree <= 0.0 || T < 0.0 || T >= Duree)
	{
		return false;
	}
	// une onde qui s'éteint vite : forte au choc, nulle à la fin (pas de saut à l'arrêt)
	const double Reste = 1.0 - T / Duree;
	const double Enveloppe = Reste * Reste;
	const double Phase = 2.0 * UE_DOUBLE_PI * Reglages.SecousseFrequenceHz * T;
	Rotation.Pitch = Reglages.SecousseTangageDeg * Enveloppe * FMath::Sin(Phase);
	Rotation.Roll = Reglages.SecousseRoulisDeg * Enveloppe * FMath::Sin(1.37 * Phase + 1.0);
	HauteurCm = Reglages.SecousseHauteurCm * Enveloppe * FMath::Sin(Phase + 0.5);
	return true;
}

double FHotPointCasseLimiteur::Appliquer(double T, double Voulue, const FHotPointCasseReglages& Reglages)
{
	Pertes.RemoveAll([T](const TPair<double, double>& P) { return P.Key <= T - 1.0; });
	if (Voulue <= 0.0 || T - DernierePerte < Reglages.IntervallePerteS - 1.0e-6)
	{
		return 0.0;
	}
	double Deja = 0.0;
	for (const TPair<double, double>& P : Pertes)
	{
		Deja += P.Value;
	}
	const double Part = FMath::Min(Voulue, FMath::Max(0.0, Reglages.PerteMaxPctParS / 100.0 - Deja));
	if (Part <= 1.0e-6)
	{
		return 0.0;
	}
	DernierePerte = T;
	Pertes.Add(TPair<double, double>(T, Part));
	return Part;
}

FIntPoint FHotPointCasseGrille::Case(double X, double Y) const
{
	return FIntPoint(FMath::FloorToInt(X / Taille), FMath::FloorToInt(Y / Taille));
}

void FHotPointCasseGrille::Vider(double TailleCm)
{
	Taille = FMath::Max(100.0, TailleCm);
	RayonMax = 0.0;
	Cercles.Reset();
	Cases.Reset();
}

void FHotPointCasseGrille::Ajouter(int32 Objet, const FVector2D& Centre, double Rayon)
{
	FCercle C;
	C.Objet = Objet;
	C.X = static_cast<float>(Centre.X);
	C.Y = static_cast<float>(Centre.Y);
	C.Rayon = static_cast<float>(Rayon);
	const int32 I = Cercles.Add(C);
	Cases.FindOrAdd(Case(Centre.X, Centre.Y)).Add(I);
	RayonMax = FMath::Max(RayonMax, Rayon);
}

void FHotPointCasseGrille::Chercher(const FBox2D& Zone, TArray<int32>& Sortie) const
{
	Sortie.Reset();
	if (!Zone.bIsValid)
	{
		return;
	}
	const FIntPoint A = Case(Zone.Min.X - RayonMax, Zone.Min.Y - RayonMax);
	const FIntPoint B = Case(Zone.Max.X + RayonMax, Zone.Max.Y + RayonMax);
	for (int32 X = A.X; X <= B.X; ++X)
	{
		for (int32 Y = A.Y; Y <= B.Y; ++Y)
		{
			if (const TArray<int32>* Liste = Cases.Find(FIntPoint(X, Y)))
			{
				Sortie.Append(*Liste);
			}
		}
	}
}
