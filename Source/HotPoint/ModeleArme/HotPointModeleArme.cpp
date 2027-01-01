#include "ModeleArme/HotPointModeleArme.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HotPoint.h"
#include "Data/HotPointTablesJeu.h"
#include "UI/HotPointTextes.h"

// ============================================================================================================
// La table
// ============================================================================================================

namespace HotPointModeleArme
{
	namespace
	{
		struct FTables
		{
			bool bLues = false;
			TArray<FHotPointLigneModeleArme> Lignes;
			FHotPointBornesOeil Oeil;
			TArray<FString> Erreurs;
		};
		FTables& T()
		{
			static FTables Tables;
			return Tables;
		}
		void Lire()
		{
			FTables& Ta = T();
			Ta = FTables();
			Ta.bLues = true;
			TArray<TMap<FString, FString>> L;
			if (!HotPointUI::LireCsv(TEXT("Data/ModeleArme.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/ModeleArme.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				auto N = [&R](const TCHAR* C, float D) { return HotPointUI::Nombre(R, C, D); };
				FHotPointLigneModeleArme M;
				M.Nom = FName(*Nom);
				M.DispersionHancheDeg = N(TEXT("dispersion_hanche_deg"), 0.f);
				M.DispersionViseeDeg = N(TEXT("dispersion_visee_deg"), 0.f);
				M.MultImmobile = N(TEXT("mult_immobile"), 1.f);
				M.MultMarche = N(TEXT("mult_marche"), 1.5f);
				M.MultCourse = N(TEXT("mult_course"), 3.f);
				M.MultAccroupi = N(TEXT("mult_accroupi"), 0.75f);
				M.MultAir = N(TEXT("mult_air"), 5.f);
				M.MultAirVisee = N(TEXT("mult_air_visee"), 2.f);
				M.MultGlissade = N(TEXT("mult_glissade"), 2.5f);
				M.PassageEtatS = N(TEXT("passage_etat_s"), 0.2f);
				M.ChaleurTirHancheDeg = N(TEXT("chaleur_tir_hanche_deg"), 0.f);
				M.ChaleurMaxHancheDeg = N(TEXT("chaleur_max_hanche_deg"), 0.f);
				M.ChaleurTirViseeDeg = N(TEXT("chaleur_tir_visee_deg"), 0.f);
				M.ChaleurMaxViseeDeg = N(TEXT("chaleur_max_visee_deg"), 0.f);
				M.RetourDelaiS = N(TEXT("retour_delai_s"), 0.12f);
				M.RetourDureeS = N(TEXT("retour_duree_s"), 0.4f);
				M.PremierTirApresS = N(TEXT("premier_tir_apres_s"), 0.f);
				M.Exposant = FMath::Max(0.1f, N(TEXT("exposant"), 1.f));
				M.CourseVersTirS = N(TEXT("course_vers_tir_s"), 0.f);
				M.bTirEnSprint = N(TEXT("tir_en_sprint"), 0.f) > 0.5f;
				M.ReculRetourPct = N(TEXT("recul_retour_pct"), 65.f);
				M.ToleranceViseeDeg = N(TEXT("tolerance_visee_deg"), 30.f);
				M.ToleranceHeureS = N(TEXT("tolerance_heure_s"), 0.5f);
				M.ToleranceCadencePct = N(TEXT("tolerance_cadence_pct"), 10.f);
				Ta.Lignes.Add(M);
			}
			// les bornes de l'œil annoncé (Name,valeur,description)
			TArray<TMap<FString, FString>> O;
			if (!HotPointUI::LireCsv(TEXT("Data/ModeleArmeOeil.csv"), O))
			{
				Ta.Erreurs.Add(TEXT("Data/ModeleArmeOeil.csv introuvable (bornes de l'œil par défaut)"));
			}
			for (const TMap<FString, FString>& R : O)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				const float V = HotPointUI::Nombre(R, TEXT("valeur"), -1.f);
				float* Champ = Nom == TEXT("avant_max_cm") ? &Ta.Oeil.AvantMaxCm
					: Nom == TEXT("arriere_max_cm") ? &Ta.Oeil.ArriereMaxCm
					: Nom == TEXT("cote_max_cm") ? &Ta.Oeil.CoteMaxCm
					: Nom == TEXT("retard_max_s") ? &Ta.Oeil.RetardMaxS
					: Nom == TEXT("marge_s") ? &Ta.Oeil.MargeS : nullptr;
				if (Champ && V >= 0.f)
				{
					*Champ = V;
				}
				else if (!Nom.IsEmpty())
				{
					Ta.Erreurs.Add(FString::Printf(TEXT("ModeleArmeOeil.csv : ligne %s inconnue ou valeur négative"), *Nom));
				}
			}
			for (const FString& E : Ta.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Modèle d'arme : %s"), *E);
			}
		}
		FTables& Lues()
		{
			if (!T().bLues)
			{
				Lire();
			}
			return T();
		}
	}

	bool Ligne(FName Arme, FHotPointLigneModeleArme& Sortie)
	{
		if (const FHotPointLigneModeleArme* L = Lues().Lignes.FindByPredicate([Arme](const FHotPointLigneModeleArme& X) { return X.Nom == Arme; }))
		{
			Sortie = *L;
			return true;
		}
		return false;
	}

	void Recharger()
	{
		Lire();
	}

	const FHotPointBornesOeil& BornesOeil()
	{
		return Lues().Oeil;
	}

	bool BornerOeil(const FVector& Annonce, const FVector& Tete, const FVector& Visee, double MargeCm, FVector& Sortie)
	{
		const FVector V = Visee.GetSafeNormal();
		if (Annonce.ContainsNaN() || V.IsNearlyZero())
		{
			Sortie = Tete;
			return !Annonce.Equals(Tete);
		}
		const FHotPointBornesOeil& B = BornesOeil();
		const double Marge = FMath::Max(0.0, MargeCm);
		// dans le repère de la visée : la part le long de la visée (devant +, derrière −) et la part de côté
		const FVector D = Annonce - Tete;
		const double Avant = FVector::DotProduct(D, V);
		const FVector Cote = D - Avant * V;
		const double AvantBorne = FMath::Clamp(Avant, -(B.ArriereMaxCm + Marge), B.AvantMaxCm + Marge);
		const double CoteMax = B.CoteMaxCm + Marge;
		const double CoteLongueur = Cote.Size();
		const bool bCote = CoteLongueur > CoteMax;
		if (AvantBorne == Avant && !bCote)
		{
			Sortie = Annonce;
			return false;
		}
		Sortie = Tete + AvantBorne * V + (bCote ? Cote * (CoteMax / CoteLongueur) : Cote);
		return true;
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& Ta = Lues();
		Erreurs.Append(Ta.Erreurs);
		for (const FHotPointLigneModeleArme& L : Ta.Lignes)
		{
			FHotPointLigneArme Jeu;
			if (!HotPointTablesJeu::TrouverArme(L.Nom, Jeu))
			{
				Erreurs.Add(FString::Printf(TEXT("ModeleArme.csv : %s absente d'Armes.csv"), *L.Nom.ToString()));
			}
			FHotPointLigneArmeTir Tir;
			if (!HotPointArmesDonnees::TrouverTir(L.Nom, Tir))
			{
				Erreurs.Add(FString::Printf(TEXT("ModeleArme.csv : %s absente d'Armes_Tir.csv"), *L.Nom.ToString()));
			}
			if (L.DispersionViseeDeg > L.DispersionHancheDeg)
			{
				Erreurs.Add(FString::Printf(TEXT("ModeleArme.csv : %s plus dispersée en visée qu'à la hanche"), *L.Nom.ToString()));
			}
			if (L.ChaleurTirHancheDeg > 0.f && (L.RetourDureeS <= 0.f || L.ChaleurMaxHancheDeg < L.ChaleurTirHancheDeg))
			{
				Erreurs.Add(FString::Printf(TEXT("ModeleArme.csv : %s, chaleur sans retour ou plafond sous un tir"), *L.Nom.ToString()));
			}
		}
		if (Ta.Lignes.Num() == 0)
		{
			Erreurs.Add(TEXT("ModeleArme.csv : aucune arme"));
		}
		return Erreurs.Num() == 0;
	}

	float AlphaVisee(FName Arme, const FHotPointEtatTireur& Etat, float FacteurDuree)
	{
		if (!Etat.bVisee)
		{
			return 0.f;
		}
		FHotPointLigneArmeTir Tir;
		const float Duree = HotPointArmesDonnees::TrouverTir(Arme, Tir) ? Tir.visee_duree_s * FacteurDuree : 0.f;
		return Duree <= 0.f ? 1.f : FMath::Clamp(Etat.ViseeDepuisS / Duree, 0.f, 1.f);
	}

	namespace
	{
		float MultAllure(const FHotPointLigneModeleArme& L, EHotPointAllure A, float AlphaVisee)
		{
			switch (A)
			{
			case EHotPointAllure::Immobile: return L.MultImmobile;
			case EHotPointAllure::Marche: return L.MultMarche;
			case EHotPointAllure::Course:
			case EHotPointAllure::Sprint: return L.MultCourse;
			case EHotPointAllure::Accroupi: return L.MultAccroupi;
			case EHotPointAllure::Air: return FMath::Lerp(L.MultAir, L.MultAirVisee, AlphaVisee);
			case EHotPointAllure::Glissade: return L.MultGlissade;
			}
			return 1.f;
		}
	}

	float MultEtat(const FHotPointLigneModeleArme& L, const FHotPointEtatTireur& Etat, float AlphaVisee)
	{
		const float Cible = MultAllure(L, Etat.Allure, AlphaVisee);
		if (L.PassageEtatS <= 0.f || Etat.AllureDepuisS >= L.PassageEtatS || Etat.AllurePrecedente == Etat.Allure)
		{
			return Cible;
		}
		const float Avant = MultAllure(L, Etat.AllurePrecedente, AlphaVisee);
		return FMath::Lerp(Avant, Cible, FMath::Clamp(Etat.AllureDepuisS / L.PassageEtatS, 0.f, 1.f));
	}

	uint32 Graine(int32 Sel, uint32 Numero, int32 Plomb)
	{
		return HashCombine(HashCombine(static_cast<uint32>(Sel), Numero * 2654435761u), static_cast<uint32>(Plomb) * 40503u + 17u);
	}

	FVector Disperser(const FVector& Visee, float DispersionDeg, float Exposant, uint32 Graine)
	{
		const FVector Axe = Visee.GetSafeNormal();
		if (DispersionDeg <= 0.f || Axe.IsNearlyZero())
		{
			return Axe;
		}
		FRandomStream Flux(static_cast<int32>(Graine));
		const float U = Flux.FRand();
		const float V = Flux.FRand();
		// angle dans le cône : exposant 1 = répartition uniforme dans le disque ; plus grand = tirs serrés vers le centre (Lyra, Valorant)
		const float Angle = FMath::DegreesToRadians(DispersionDeg) * FMath::Pow(U, 0.5f * Exposant);
		const float Tour = 2.f * PI * V;
		FVector Droite;
		FVector Haut;
		Axe.FindBestAxisVectors(Droite, Haut);
		const FVector Ecart = Droite * FMath::Cos(Tour) + Haut * FMath::Sin(Tour);
		return (Axe * FMath::Cos(Angle) + Ecart * FMath::Sin(Angle)).GetSafeNormal();
	}

	FRotator ReculRendu(FName Arme, const FRotator& ReculCumule, double DepuisDernierTirS)
	{
		FHotPointLigneArmeTir Tir;
		FHotPointLigneModeleArme L;
		if (!HotPointArmesDonnees::TrouverTir(Arme, Tir) || !Ligne(Arme, L) || DepuisDernierTirS <= Tir.recul_retour_delai_s)
		{
			return FRotator::ZeroRotator;
		}
		const float Avance = Tir.recul_retour_s <= 0.f ? 1.f : FMath::Clamp(static_cast<float>((DepuisDernierTirS - Tir.recul_retour_delai_s) / Tir.recul_retour_s), 0.f, 1.f);
		return ReculCumule * (L.ReculRetourPct / 100.f * Avance);
	}

	EHotPointAllure AllureDepuisPersonnage(const ACharacter* Perso, bool bSprint)
	{
		const UCharacterMovementComponent* M = Perso ? Perso->GetCharacterMovement() : nullptr;
		if (!M)
		{
			return EHotPointAllure::Immobile;
		}
		if (M->IsFalling())
		{
			return EHotPointAllure::Air;
		}
		if (M->IsCrouching())
		{
			return EHotPointAllure::Accroupi;
		}
		const float Max = FMath::Max(1.f, M->GetMaxSpeed());
		const float Rapport = static_cast<float>(M->Velocity.Size2D()) / Max;
		if (Rapport <= FHotPointEtatTireur::SeuilImmobile)
		{
			return EHotPointAllure::Immobile;
		}
		if (bSprint)
		{
			return EHotPointAllure::Sprint;
		}
		return Rapport < 0.75f ? EHotPointAllure::Marche : EHotPointAllure::Course;
	}

	bool PlusPrecis(FName Arme, const FHotPointEtatTireur& A, const FHotPointEtatTireur& B, float MargePct, float FacteurDuree)
	{
		FHotPointLigneModeleArme L;
		if (!Ligne(Arme, L))
		{
			return false;
		}
		const float AlphaA = AlphaVisee(Arme, A, FacteurDuree);
		const float AlphaB = AlphaVisee(Arme, B, FacteurDuree);
		const float DA = FMath::Lerp(L.DispersionHancheDeg, L.DispersionViseeDeg, AlphaA) * MultEtat(L, A, AlphaA);
		const float DB = FMath::Lerp(L.DispersionHancheDeg, L.DispersionViseeDeg, AlphaB) * MultEtat(L, B, AlphaB);
		return DA < DB * (1.f - MargePct / 100.f);
	}
}

// ============================================================================================================
// Le modèle d'une arme
// ============================================================================================================

void FHotPointModeleArme::Prendre(FName NouvelleArme)
{
	if (NouvelleArme == Arme)
	{
		return;
	}
	Arme = NouvelleArme;
	Chaleur = 0.f;
	DernierTirS = -1.0e9;
	Motif = FHotPointMotifRecul();
}

float FHotPointModeleArme::ChaleurA(const FHotPointLigneModeleArme& L, double HeureS, float AlphaVisee) const
{
	const float Max = FMath::Lerp(L.ChaleurMaxHancheDeg, L.ChaleurMaxViseeDeg, AlphaVisee);
	const double Depuis = HeureS - DernierTirS - L.RetourDelaiS;
	const float Reste = Depuis <= 0.0 ? 1.f : (L.RetourDureeS <= 0.f ? 0.f : FMath::Max(0.f, 1.f - static_cast<float>(Depuis / L.RetourDureeS)));
	// la chaleur se compte à l'échelle de la hanche ; en visée, elle est ramenée à l'échelle de la visée
	const float Echelle = L.ChaleurMaxHancheDeg > 0.f ? Max / L.ChaleurMaxHancheDeg : 0.f;
	return FMath::Min(Max, Chaleur * Reste * Echelle);
}

float FHotPointModeleArme::Dispersion(const FHotPointEtatTireur& Etat, double HeureS) const
{
	FHotPointLigneModeleArme L;
	if (!HotPointModeleArme::Ligne(Arme, L))
	{
		return 0.f;
	}
	const float Alpha = HotPointModeleArme::AlphaVisee(Arme, Etat, Effets.MiseEnJoue);
	// premier tir précis : en visée complète, immobile, sans tirer depuis premier_tir_apres_s (Fortnite, Lyra)
	if (L.PremierTirApresS > 0.f && Alpha >= 1.f && Etat.Allure == EHotPointAllure::Immobile && HeureS - DernierTirS >= L.PremierTirApresS)
	{
		return 0.f;
	}
	// T16 : le laser resserre la hanche, le viseur la visée ; la crosse stable retire une part de la gêne de la marche en visant
	const float Base = FMath::Lerp(L.DispersionHancheDeg * Effets.Hanche, L.DispersionViseeDeg * Effets.Visee, Alpha);
	float Allure = HotPointModeleArme::MultEtat(L, Etat, Alpha);
	if (Allure > 1.f && (Etat.Allure == EHotPointAllure::Marche || Etat.Allure == EHotPointAllure::Course))
	{
		Allure = 1.f + (Allure - 1.f) * FMath::Lerp(1.f, Effets.Marche, Alpha);
	}
	return (Base + ChaleurA(L, HeureS, Alpha)) * Allure * Effets.Dispersion;
}

EHotPointRefusTir FHotPointModeleArme::PeutTirer(const FHotPointEtatTireur& Etat, double HeureS) const
{
	FHotPointLigneModeleArme L;
	FHotPointLigneArme Jeu;
	if (!HotPointModeleArme::Ligne(Arme, L) || !HotPointTablesJeu::TrouverArme(Arme, Jeu))
	{
		return EHotPointRefusTir::ArmeInconnue;
	}
	if (Etat.Allure == EHotPointAllure::Sprint && !L.bTirEnSprint)
	{
		return EHotPointRefusTir::Sprint;
	}
	if (Etat.SprintFiniDepuisS < L.CourseVersTirS)
	{
		return EHotPointRefusTir::CourseVersTir;
	}
	const double Intervalle = Jeu.cadence_par_s > 0.f ? 1.0 / Jeu.cadence_par_s : 0.0;
	if (HeureS - DernierTirS < Intervalle * (1.0 - L.ToleranceCadencePct / 100.0))
	{
		return EHotPointRefusTir::Cadence;
	}
	return EHotPointRefusTir::Aucun;
}

FHotPointResultatTir FHotPointModeleArme::Tirer(const FHotPointEtatTireur& Etat, double HeureS, const FVector& Visee, int32 Sel)
{
	FHotPointResultatTir R;
	FHotPointLigneModeleArme L;
	FHotPointLigneArmeTir Tir;
	FHotPointLigneArme Jeu;
	if (!HotPointModeleArme::Ligne(Arme, L) || !HotPointArmesDonnees::TrouverTir(Arme, Tir) || !HotPointTablesJeu::TrouverArme(Arme, Jeu))
	{
		return R;
	}
	R.Numero = ++Numero;
	R.HeureTirS = HeureS;
	R.DispersionDeg = Dispersion(Etat, HeureS);
	const float Alpha = HotPointModeleArme::AlphaVisee(Arme, Etat, Effets.MiseEnJoue);
	// chaque plomb : la même graine des deux côtés ; les plombs du fusil à pompe s'écartent en plus de leur cône
	const int32 Plombs = FMath::Clamp(Tir.plombs, 1, 20);
	const FVector Centre = HotPointModeleArme::Disperser(Visee, R.DispersionDeg, L.Exposant, HotPointModeleArme::Graine(Sel, R.Numero, 0));
	for (int32 P = 0; P < Plombs; ++P)
	{
		const FVector D = (P == 0 || Tir.plombs_cone_deg <= 0.f) ? Centre
			: HotPointModeleArme::Disperser(Centre, Tir.plombs_cone_deg, 1.f, HotPointModeleArme::Graine(Sel, R.Numero, P));
		R.Directions.Add(FVector_NetQuantizeNormal(D));
	}
	// le recul : motif existant, tiré sur la graine du tir
	R.Recul = Motif.Tirer(Tir, Jeu.cadence_par_s, HeureS, Alpha, static_cast<int32>(HotPointModeleArme::Graine(Sel, R.Numero, 99)));
	R.Recul.Pitch *= Effets.ReculV;
	R.Recul.Yaw *= Effets.ReculH;
	// la chaleur monte (à l'échelle de la hanche), plafonnée
	const float Echelle = (L.ChaleurMaxHancheDeg > 0.f && L.ChaleurMaxViseeDeg > 0.f) ? L.ChaleurMaxHancheDeg / FMath::Lerp(L.ChaleurMaxHancheDeg, L.ChaleurMaxViseeDeg, Alpha) : 1.f;
	const float Restante = L.ChaleurMaxHancheDeg > 0.f ? ChaleurA(L, HeureS, 0.f) : 0.f;
	const float Ajout = FMath::Lerp(L.ChaleurTirHancheDeg, L.ChaleurTirViseeDeg, Alpha) * Echelle;
	Chaleur = FMath::Min(L.ChaleurMaxHancheDeg, Restante + Ajout);
	DernierTirS = HeureS;
	R.ReticuleApresDeg = Dispersion(Etat, HeureS);
	return R;
}
