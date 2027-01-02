#include "Progression/HotPointProgression.h"
#include "Core/HotPointEtatJoueur.h"
#include "Competences/HotPointCompetences.h"
#include "Carriere/HotPointCarriere.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPlanPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "UI/HotPointTextes.h"

// ============================================================================================================
// Les tables et la courbe
// ============================================================================================================

namespace HotPointProgression
{
	namespace
	{
		struct FLigneActe
		{
			FName Nom;
			EHotPointEquipe Camp = EHotPointEquipe::Aucune; // Aucune : les deux camps
			float Xp = 0.f;
			float XpParUnite = 0.f;
			float XpPct = 0.f;
			float PointsService = 0.f;
		};
		struct FTables
		{
			bool bLues = false;
			TMap<FString, float> Reglages;
			TArray<FLigneActe> Actes;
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
			if (!HotPointUI::LireCsv(TEXT("Data/Progression.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Progression.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					Ta.Reglages.Add(Nom, HotPointUI::Nombre(R, TEXT("valeur")));
				}
			}
			L.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Experience.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Experience.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				FLigneActe A;
				A.Nom = FName(*Nom);
				const FString Camp = HotPointUI::Chaine(R, TEXT("camp")).TrimStartAndEnd().ToUpper();
				A.Camp = Camp == TEXT("VOLEUR") ? EHotPointEquipe::Bandit : (Camp == TEXT("POLICE") ? EHotPointEquipe::Police : EHotPointEquipe::Aucune);
				if (Camp != TEXT("VOLEUR") && Camp != TEXT("POLICE") && Camp != TEXT("TOUS"))
				{
					Ta.Erreurs.Add(FString::Printf(TEXT("Experience.csv : %s, camp « %s » inconnu"), *Nom, *Camp));
				}
				A.Xp = HotPointUI::Nombre(R, TEXT("xp"));
				A.XpParUnite = HotPointUI::Nombre(R, TEXT("xp_par_unite"));
				A.XpPct = HotPointUI::Nombre(R, TEXT("xp_pct"));
				A.PointsService = HotPointUI::Nombre(R, TEXT("points_service"));
				Ta.Actes.Add(A);
			}
			for (const FString& E : Ta.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Progression : %s"), *E);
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
		const FLigneActe* Acte(FName Nom)
		{
			return Lues().Actes.FindByPredicate([Nom](const FLigneActe& A) { return A.Nom == Nom; });
		}
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Lues().Reglages.Find(Nom);
		return V ? *V : ParDefaut;
	}

	int64 XpPourNiveau(int32 N)
	{
		const int64 Base = FMath::RoundToInt64(Reglage(TEXT("xp_base"), 600.f));
		const int64 Pas = FMath::RoundToInt64(Reglage(TEXT("xp_par_niveau"), 235.f));
		const int64 K = FMath::Max(0, N - 1); // niveaux franchis
		return K * Base + Pas * (K * (K - 1) / 2);
	}

	int32 Niveau(int64 Xp)
	{
		const int32 Max = FMath::RoundToInt(Reglage(TEXT("niveau_max"), 30.f));
		int32 N = 1;
		while (N < Max && Xp >= XpPourNiveau(N + 1))
		{
			++N;
		}
		return N;
	}

	int32 PaliersReputation(int64 Xp)
	{
		const int64 Max = XpPourNiveau(FMath::RoundToInt(Reglage(TEXT("niveau_max"), 30.f)));
		const int64 Palier = FMath::Max<int64>(1, FMath::RoundToInt64(Reglage(TEXT("reputation_palier_xp"), 10000.f)));
		return Xp <= Max ? 0 : static_cast<int32>((Xp - Max) / Palier);
	}

	void Recharger()
	{
		Lire();
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& Ta = Lues();
		Erreurs.Append(Ta.Erreurs);
		for (const TCHAR* N : { TEXT("xp_base"), TEXT("xp_par_niveau"), TEXT("niveau_max"), TEXT("victoire_bonus_pct"), TEXT("malus_mort_pct"), TEXT("malus_mort_plafond_pct") })
		{
			if (!Ta.Reglages.Contains(N))
			{
				Erreurs.Add(FString::Printf(TEXT("Progression.csv : %s absent"), N));
			}
		}
		if (const FLigneActe* Tir = Acte(TEXT("TIR")); Tir && (Tir->Xp != 0.f || Tir->XpParUnite != 0.f || Tir->XpPct != 0.f))
		{
			Erreurs.Add(TEXT("Experience.csv : TIR doit rapporter 0 XP (socle G)"));
		}
		return Erreurs.Num() == 0;
	}
}

// ============================================================================================================
// Le canal privé
// ============================================================================================================

AHotPointProgressionJoueur::AHotPointProgressionJoueur()
{
	bReplicates = true;
	bAlwaysRelevant = false;
	bOnlyRelevantToOwner = true;
	SetNetUpdateFrequency(1.f);
}

void AHotPointProgressionJoueur::ServeurEnvoyer(const FHotPointXpPartie& Sienne)
{
	if (HasAuthority())
	{
		Feuille = Sienne;
		bFeuille = true;
		ForceNetUpdate();
	}
}

void AHotPointProgressionJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointProgressionJoueur, Feuille);
	DOREPLIFETIME(AHotPointProgressionJoueur, bFeuille);
}

// ============================================================================================================
// Le relevé et le calcul
// ============================================================================================================

UHotPointProgressionPartie* UHotPointProgressionPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointProgressionPartie>() : nullptr;
}

bool UHotPointProgressionPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointProgressionPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>();
	UHotPointCompteurPartie* K = Collection.InitializeDependency<UHotPointCompteurPartie>();
	Collection.InitializeDependency<UHotPointPiste>();
	if (P)
	{
		HMoment = P->OnMoment.AddLambda([this](EHotPointMomentPartie, EHotPointMomentPartie N)
		{
			if (N == EHotPointMomentPartie::MiseEnPlace)
			{
				Remettre();
			}
		});
		HInscrit = P->OnJoueurInscrit.AddLambda([this](APlayerState* J)
		{
			UWorld* Monde = GetWorld();
			if (!EstServeur() || !Monde || !J || Canaux.Contains(J))
			{
				return;
			}
			FActorSpawnParameters Param;
			Param.Owner = J->GetOwner();
			Param.ObjectFlags |= RF_Transient;
			if (AHotPointProgressionJoueur* C = Monde->SpawnActor<AHotPointProgressionJoueur>(Param))
			{
				Canaux.Add(J, C);
			}
			if (const UHotPointPartie* Pa = UHotPointPartie::Get(this))
			{
				Releve(J).EnJeuDepuis = FMath::Max(0.f, Pa->GetHeurePartieS()); // arrivé en cours : son temps compte d'ici
			}
		});
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		// absent (L10) : son relevé est rangé sous son identité, son canal privé part avec lui ; revenu : le relevé lui est rendu
		// (le canal est refait à sa réinscription)
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FReleve R;
			if (Releves.RemoveAndCopyValue(J, R))
			{
				if (const UHotPointCarriere* C = UHotPointCarriere::De(J)) { R.GradesPerdus = C->GetGradesPerdus(); }
				RelevesAbsents.Add(A.Identite, MoveTemp(R));
			}
			TWeakObjectPtr<AHotPointProgressionJoueur> C;
			if (Canaux.RemoveAndCopyValue(J, C) && C.IsValid())
			{
				C->Destroy();
			}
		});
		HRevenu = D->OnRevenu.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FReleve R;
			if (RelevesAbsents.RemoveAndCopyValue(A.Identite, R))
			{
				if (UHotPointCarriere* C = UHotPointCarriere::De(J)) { C->ServeurReprendreGradesPerdus(R.GradesPerdus); }
				Releves.Add(J, MoveTemp(R));
			}
		});
		HAbsenceFinie = D->OnAbsenceFinie.AddLambda([this](const FHotPointAbsence& A, bool) { RelevesAbsents.Remove(A.Identite); });
	}
	if (V)
	{
		HVie = V->OnViePerdue.AddUObject(this, &UHotPointProgressionPartie::SurViePerdue);
		HEtat = V->OnEtatChange.AddUObject(this, &UHotPointProgressionPartie::SurEtat);
	}
	if (K)
	{
		HBilan = K->OnBilan.AddUObject(this, &UHotPointProgressionPartie::Faire);
		HExtraction = K->OnExtraction.AddLambda([this](APlayerState* J, int32 D)
		{
			ServeurNoterActe(J, TEXT("BUTIN_EXTRAIT"), static_cast<float>(D));
			ServeurNoterActe(J, TEXT("EXTRACTION"));
		});
		HSaisie = K->OnSaisie.AddLambda([this](APlayerState* J, int32 D)
		{
			if (J)
			{
				ServeurNoterActe(J, TEXT("BUTIN_REPRIS"), static_cast<float>(D));
			}
		});
	}
}

void UHotPointProgressionPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
		P->OnJoueurInscrit.Remove(HInscrit);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
		D->OnRevenu.Remove(HRevenu);
		D->OnAbsenceFinie.Remove(HAbsenceFinie);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnViePerdue.Remove(HVie);
		V->OnEtatChange.Remove(HEtat);
	}
	if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this))
	{
		K->OnBilan.Remove(HBilan);
		K->OnExtraction.Remove(HExtraction);
		K->OnSaisie.Remove(HSaisie);
	}
	Super::Deinitialize();
}

bool UHotPointProgressionPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

UHotPointProgressionPartie::FReleve& UHotPointProgressionPartie::Releve(APlayerState* Joueur)
{
	return Releves.FindOrAdd(Joueur);
}

void UHotPointProgressionPartie::Remettre()
{
	for (TPair<TWeakObjectPtr<APlayerState>, FReleve>& R : Releves)
	{
		const int64 Garde = R.Value.XpCarriere;
		R.Value = FReleve();
		R.Value.XpCarriere = Garde;
		R.Value.EnJeuDepuis = 0.f; // tout le monde commence la partie en jeu
	}
	Feuilles.Reset();
}

float UHotPointProgressionPartie::XpDe(FName NomActe, float Valeur)
{
	const HotPointProgression::FLigneActe* A = HotPointProgression::Acte(NomActe);
	return A ? A->Xp + A->XpParUnite * Valeur : 0.f;
}

bool UHotPointProgressionPartie::ServeurNoterActe(APlayerState* Joueur, FName Acte, float Valeur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const HotPointProgression::FLigneActe* A = HotPointProgression::Acte(Acte);
	if (!EstServeur() || !P || !Joueur || !A || !P->EstJouee())
	{
		return false;
	}
	if (A->Camp != EHotPointEquipe::Aucune && A->Camp != P->GetCamp(Joueur))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Progression : %s ne compte pas pour le camp de %s"), *Acte.ToString(), *Joueur->GetPlayerName());
		return false;
	}
	FActe& N = Releve(Joueur).Actes.FindOrAdd(Acte);
	++N.Nombre;
	N.Valeur += Valeur;
	return true;
}

void UHotPointProgressionPartie::ServeurSignalerMortApresTerre(APlayerState* Policier, bool bExcuse)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (EstServeur() && P && Policier && P->GetCamp(Policier) == EHotPointEquipe::Police && !bExcuse)
	{
		++Releve(Policier).MortsApresTerre;
	}
}

void UHotPointProgressionPartie::ServeurSignalerInactif(APlayerState* Joueur)
{
	if (EstServeur() && Joueur)
	{
		Releve(Joueur).bInactif = true;
	}
}

void UHotPointProgressionPartie::ServeurDefinirXpCarriere(APlayerState* Joueur, int64 Xp)
{
	if (EstServeur() && Joueur)
	{
		Releve(Joueur).XpCarriere = FMath::Max<int64>(0, Xp);
	}
}

void UHotPointProgressionPartie::SurViePerdue(APlayerState* Voleur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs)
{
	if (!HotPointPartie::EstArrestation(Cause))
	{
		return; // 0 XP pour une mort (tirer, mettre à terre, tuer : socle G)
	}
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointPiste* Piste = UHotPointPiste::Get(this);
	const int32 Palier = Piste ? Piste->GetPalier(Voleur) : 0;
	const int32 MaxCouple = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("meme_couple_par_partie"), 1.f));
	TSet<APlayerState*> Vus;
	for (AActor* A : Auteurs)
	{
		APlayerState* PS = Cast<APlayerState>(A);
		if (!PS)
		{
			const APawn* Pion = Cast<APawn>(A);
			PS = Pion ? Pion->GetPlayerState() : nullptr;
		}
		if (!PS || Vus.Contains(PS) || !P || P->GetCamp(PS) != EHotPointEquipe::Police)
		{
			continue;
		}
		Vus.Add(PS);
		int32& Deja = Releve(PS).ArrestationsPar.FindOrAdd(Voleur);
		if (Deja >= MaxCouple)
		{
			continue; // anti-entente : le même voleur par le même policier ne rapporte qu'une fois
		}
		++Deja;
		ServeurNoterActe(PS, TEXT("ARRESTATION"), static_cast<float>(Palier));
	}
}

void UHotPointProgressionPartie::SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !Joueur)
	{
		return;
	}
	FReleve& R = Releve(Joueur);
	const float Heure = FMath::Max(0.f, P->GetHeurePartieS());
	if (Ancien == EHotPointEtatVie::EnJeu && R.EnJeuDepuis >= 0.f)
	{
		R.SecondesVivant += FMath::Max(0.f, Heure - R.EnJeuDepuis);
		R.EnJeuDepuis = -1.f;
	}
	if (Nouveau == EHotPointEtatVie::EnJeu)
	{
		R.EnJeuDepuis = Heure;
	}
}

void UHotPointProgressionPartie::Faire(const FHotPointBilanPartie& Bilan)
{
	Feuilles.Reset();
	const float Fin = FMath::Max(0.f, Bilan.HeureFinS);
	const float XpMin = HotPointProgression::Reglage(TEXT("temps_xp_par_min"), 10.f);
	const float XpTempsMax = HotPointProgression::Reglage(TEXT("temps_xp_max"), 450.f);
	const float Victoire = HotPointProgression::Reglage(TEXT("victoire_bonus_pct"), 20.f);
	const float BonusMax = HotPointProgression::Reglage(TEXT("bonus_cumul_max_pct"), 60.f);
	const float MalusPar = HotPointProgression::Reglage(TEXT("malus_mort_pct"), 5.f);
	const float MalusMax = HotPointProgression::Reglage(TEXT("malus_mort_plafond_pct"), 50.f);
	const int32 MortsInsigne = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("malus_insigne_des_mort"), 3.f));
	const int32 NiveauMax = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("niveau_max"), 30.f));
	const int32 PointsParNiveau = FMath::RoundToInt(HotPointProgression::Reglage(TEXT("points_par_niveau"), 1.f));
	const UHotPointPlanPartie* Plans = UHotPointPlanPartie::Get(this);
	for (const FHotPointLigneBilan& L : Bilan.Lignes)
	{
		APlayerState* J = L.Joueur;
		FReleve& R = Releve(J);
		FHotPointXpPartie F;
		F.Joueur = J;
		F.Camp = L.Camp;
		float Base = 0.f;
		for (const TPair<FName, FActe>& A : R.Actes)
		{
			const HotPointProgression::FLigneActe* Ligne = HotPointProgression::Acte(A.Key);
			if (!Ligne)
			{
				continue;
			}
			const float Xp = Ligne->Xp * A.Value.Nombre + Ligne->XpParUnite * A.Value.Valeur + Ligne->XpPct / 100.f * A.Value.Valeur;
			F.PointsService += FMath::RoundToInt(Ligne->PointsService * A.Value.Nombre);
			if (Xp != 0.f)
			{
				FHotPointLigneXp& LX = F.Lignes.AddDefaulted_GetRef();
				LX.Cle = A.Key;
				LX.Nombre = A.Value.Nombre;
				LX.Xp = FMath::RoundToInt(Xp);
				Base += Xp;
			}
		}
		// le temps vivant (rien si retiré pour inactivité, L11)
		float Vivant = R.SecondesVivant + (R.EnJeuDepuis >= 0.f ? FMath::Max(0.f, Fin - R.EnJeuDepuis) : 0.f);
		if (const auto* Agent = Cast<AHotPointEtatJoueur>(J); Agent && L.Camp == EHotPointEquipe::Police && Agent->GetService().FinS >= 0.f)
		{
			Vivant = FMath::Min(Vivant, Agent->GetService().TempsPaye(Fin));
		}
		if (!R.bInactif)
		{
			const float XpTemps = FMath::Min(XpTempsMax, FMath::FloorToFloat(Vivant / 60.f) * XpMin);
			if (XpTemps > 0.f)
			{
				FHotPointLigneXp& LX = F.Lignes.AddDefaulted_GetRef();
				LX.Cle = TEXT("TEMPS");
				LX.Nombre = FMath::FloorToInt(Vivant / 60.f);
				LX.Xp = FMath::RoundToInt(XpTemps);
				Base += XpTemps;
			}
		}
		F.XpBase = FMath::RoundToInt(Base);
		// les bonus s'additionnent (plafond), le malus de mort du policier se retire ensuite
		// GD §9 bis : + le renfort (camp en sous-nombre au choix), additionné à la victoire sous le même plafond
		F.BonusPct = FMath::RoundToInt(FMath::Min(BonusMax, (L.bGagnant ? Victoire : 0.f) + static_cast<float>(L.RenfortPct)
			+ (Plans ? Plans->BonusXpPct(J) : 0.f) + HotPointCompetences::XpEquipePct(J))); // T23 : + un plan réussi
		if (L.Camp == EHotPointEquipe::Police)
		{
			F.MalusPct = FMath::RoundToInt(FMath::Min(MalusMax, R.MortsApresTerre * MalusPar));
			F.bInsigneSuspendu = R.MortsApresTerre >= MortsInsigne;
		}
		F.XpTotale = FMath::Max(0, FMath::RoundToInt(Base * (1.f + F.BonusPct / 100.f) * (1.f - F.MalusPct / 100.f)));
		F.NiveauAvant = HotPointProgression::Niveau(R.XpCarriere);
		F.NiveauApres = HotPointProgression::Niveau(R.XpCarriere + F.XpTotale);
		F.PointsCompetence = FMath::Max(0, FMath::Min(F.NiveauApres, NiveauMax) - F.NiveauAvant) * PointsParNiveau;
		UE_LOG(LogHotPoint, Display, TEXT("Progression : %s : %d XP (base %d, +%d %%, -%d %%), niveau %d → %d"), *L.Nom, F.XpTotale, F.XpBase, F.BonusPct, F.MalusPct,
			F.NiveauAvant, F.NiveauApres);
		Feuilles.Add(F);
		if (TWeakObjectPtr<AHotPointProgressionJoueur>* C = Canaux.Find(J); C && C->IsValid())
		{
			(*C)->ServeurEnvoyer(F);
		}
	}
	OnFeuilles.Broadcast(Feuilles);
}

const FHotPointXpPartie* UHotPointProgressionPartie::GetFeuille(const APlayerState* Joueur) const
{
	return Feuilles.FindByPredicate([Joueur](const FHotPointXpPartie& F) { return F.Joueur == Joueur; });
}
