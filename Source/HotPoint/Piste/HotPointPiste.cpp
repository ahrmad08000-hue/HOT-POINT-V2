#include "Piste/HotPointPiste.h"
#include "Competences/HotPointCompetences.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Partie/HotPointPlanPartie.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"
#include "Sens/HotPointSens.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointLignesJeu.h"
#include "Sac/HotPointSac.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Partie/HotPointPartie.h"
#include "PNJ/HotPointCivil.h"
#include "Prison/HotPointBlessure.h"
#include "PNJ/HotPointFoule.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointDossiers.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Piste/HotPointPisteDonnees.h"
#include "UI/HotPointTextes.h"
#include "HAL/IConsoleManager.h"

// ============================================================================================================
// Les tables
// ============================================================================================================

namespace HotPointPisteDonnees
{
	namespace
	{
		struct FTables
		{
			bool bLues = false;
			TArray<FPalier> Paliers;
			TArray<FSource> Sources;
			TMap<FString, float> Reglages;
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
			if (!HotPointUI::LireCsv(TEXT("Data/Piste.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Piste.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				FPalier P;
				P.Palier = FMath::RoundToInt(HotPointUI::Nombre(R, TEXT("palier")));
				P.DelaiS = HotPointUI::Nombre(R, TEXT("delai_s"));
				P.PrecisionMult = HotPointUI::Nombre(R, TEXT("precision_mult"), 1.f);
				P.AlerteRayonM = HotPointUI::Nombre(R, TEXT("alerte_rayon_m"));
				P.AlertePeriodeS = HotPointUI::Nombre(R, TEXT("alerte_periode_s"));
				P.TraquePeriodeS = HotPointUI::Nombre(R, TEXT("traque_periode_s"));
				P.TraqueRayonM = HotPointUI::Nombre(R, TEXT("traque_rayon_m"));
				if (P.Palier >= 1)
				{
					Ta.Paliers.Add(P);
				}
			}
			Ta.Paliers.Sort([](const FPalier& A, const FPalier& B) { return A.Palier < B.Palier; });
			L.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Signalements.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Signalements.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				FSource S;
				S.Nom = FName(*Nom);
				S.DelaiS = HotPointUI::Nombre(R, TEXT("delai_s"));
				S.PrecisionM = HotPointUI::Nombre(R, TEXT("precision_m"));
				S.RepetitionS = HotPointUI::Nombre(R, TEXT("repetition_s"));
				S.bLieuExact = HotPointUI::Nombre(R, TEXT("lieu_exact")) > 0.5f;
				S.bSansDelaiCentral = HotPointUI::Nombre(R, TEXT("sans_delai_central")) > 0.5f;
				S.bVoleurVoit = HotPointUI::Nombre(R, TEXT("voleur_voit"), 1.f) > 0.5f;
				Ta.Sources.Add(S);
			}
			L.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/PisteReglages.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/PisteReglages.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					Ta.Reglages.Add(Nom, HotPointUI::Nombre(R, TEXT("valeur")));
				}
			}
			for (const FString& E : Ta.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Piste : %s"), *E);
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

	const FPalier& Palier(int32 N)
	{
		static const FPalier Vide;
		const TArray<FPalier>& P = Lues().Paliers;
		if (P.Num() == 0)
		{
			return Vide;
		}
		const int32 I = FMath::Clamp(N, 1, P.Num()) - 1;
		return P[I];
	}

	const FSource* Source(FName Nom)
	{
		return Lues().Sources.FindByPredicate([Nom](const FSource& S) { return S.Nom == Nom; });
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Lues().Reglages.Find(Nom);
		return V ? *V : ParDefaut;
	}

	void Recharger()
	{
		Lire();
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& Ta = Lues();
		Erreurs.Append(Ta.Erreurs);
		for (int32 N = 1; N <= 4; ++N)
		{
			if (!Ta.Paliers.ContainsByPredicate([N](const FPalier& P) { return P.Palier == N; }))
			{
				Erreurs.Add(FString::Printf(TEXT("Piste.csv : palier %d absent"), N));
			}
		}
		for (int32 I = 1; I < Ta.Paliers.Num(); ++I)
		{
			if (Ta.Paliers[I].DelaiS > Ta.Paliers[I - 1].DelaiS || Ta.Paliers[I].PrecisionMult > Ta.Paliers[I - 1].PrecisionMult)
			{
				Erreurs.Add(FString::Printf(TEXT("Piste.csv : le palier %d traite moins vite ou moins précis que le %d"), Ta.Paliers[I].Palier, Ta.Paliers[I - 1].Palier));
			}
		}
		for (const TCHAR* N : { TEXT("croissance_pied_m_s"), TEXT("croissance_voiture_m_s"), TEXT("rayon_max_m"), TEXT("perdu_apres_s"), TEXT("vu_humain_portee_m"), TEXT("vu_humain_demi_angle_deg"), TEXT("vu_humain_duree_s"), TEXT("planque_longue_s"), TEXT("planque_sac_min"), TEXT("passant_vue_m"), TEXT("passant_vue_palier4_m"), TEXT("zone_elargir_s") })
		{
			if (!Ta.Reglages.Contains(N))
			{
				Erreurs.Add(FString::Printf(TEXT("PisteReglages.csv : %s absent"), N));
			}
		}
		if (Ta.Sources.Num() == 0)
		{
			Erreurs.Add(TEXT("Signalements.csv : aucune source"));
		}
		return Erreurs.Num() == 0;
	}
}

// ============================================================================================================
// Le canal privé
// ============================================================================================================

AHotPointPisteJoueur::AHotPointPisteJoueur()
{
	bReplicates = true;
	bAlwaysRelevant = false;
	bOnlyRelevantToOwner = true;
	SetNetUpdateFrequency(4.f);
}

void AHotPointPisteJoueur::ServeurDefinir(APlayerState* Joueur, const TArray<FHotPointPointChaud>& Nouveaux)
{
	if (!HasAuthority())
	{
		return;
	}
	EtatJoueur = Joueur;
	Points = Nouveaux;
	ForceNetUpdate();
	if (const AController* C = Cast<AController>(GetOwner()); C && C->IsLocalController())
	{
		OnRep_Points(); // l'hôte qui joue le voit aussi
	}
}

void AHotPointPisteJoueur::OnRep_Points()
{
	if (UHotPointPiste* P = UHotPointPiste::Get(this))
	{
		P->ClientPointsRecus(this);
	}
}

void AHotPointPisteJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPisteJoueur, EtatJoueur);
	DOREPLIFETIME(AHotPointPisteJoueur, Points);
}

// ============================================================================================================
// Le service
// ============================================================================================================

UHotPointPiste* UHotPointPiste::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPiste>() : nullptr;
}

#if !UE_BUILD_SHIPPING
namespace
{
	// essais et captures (T91) : le serveur seul signale ; chez un client la commande ne fait rien
	FAutoConsoleCommandWithWorldAndArgs CommandeSignaler(TEXT("HotPoint.Piste.Signaler"),
		TEXT("Développement : signale le premier joueur à la police. Argument : la source (Data/Signalements.csv), VU_GARDE par défaut."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const APlayerController* PC = Monde && Monde->GetNetMode() != NM_Client ? Monde->GetFirstPlayerController() : nullptr;
			UHotPointPiste* Piste = UHotPointPiste::Get(Monde);
			if (!PC || !PC->PlayerState || !PC->GetPawn() || !Piste) { return; }
			FHotPointSignalement S;
			S.Source = Args.Num() ? FName(*Args[0]) : FName(TEXT("VU_GARDE"));
			S.Suspect = PC->PlayerState;
			S.Position = PC->GetPawn()->GetActorLocation();
			const bool bPris = Piste->ServeurSignaler(S);
			UE_LOG(LogHotPoint, Warning, TEXT("PISTE : signalement d'essai %s : %s"), *S.Source.ToString(), bPris ? TEXT("pris") : TEXT("refusé"));
		}));
}
#endif

bool UHotPointPiste::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointPiste::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hasard.GenerateNewSeed();
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>();
	if (P)
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointPiste::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointPiste::SurMoment);
		HInscrit = P->OnJoueurInscrit.AddUObject(this, &UHotPointPiste::SurInscrit);
		HParti = P->OnJoueurParti.AddUObject(this, &UHotPointPiste::SurParti);
		HCamp = P->OnCampDefini.AddLambda([this](APlayerState*) { Publier(); });
	}
	if (V)
	{
		HVie = V->OnViePerdue.AddUObject(this, &UHotPointPiste::SurViePerdue);
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		// absent (L10) : sa piste (paliers, points) est rangée sous son identité et lui est rendue s'il revient ; son canal part avec lui
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			const int32 I = Suivis.IndexOfByPredicate([J](const FSuivi& S) { return S.Voleur.Get() == J; });
			if (I != INDEX_NONE)
			{
				// Le serveur garde les deux versions de la piste, sans retenir
				// de pointeur vers l'état joueur détruit lors de la déconnexion.
				FSuivi& Reserve = SuivisAbsents.Add(A.Identite, Suivis[I]);
				Reserve.Voleur.Reset();
				Reserve.Police.Suspect = nullptr;
				Reserve.VuParLui.Suspect = nullptr;
				Reserve.VuParPolicierDepuis.Reset();
				Suivis.RemoveAt(I);
			}
			EnAttente.RemoveAll([J](const FAttente& X) { return X.S.Suspect == J; });
			TWeakObjectPtr<AHotPointPisteJoueur> C;
			if (Canaux.RemoveAndCopyValue(J, C) && C.IsValid())
			{
				C->Destroy();
			}
			Publier();
		});
		HRevenu = D->OnRevenu.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FSuivi S;
			if (SuivisAbsents.RemoveAndCopyValue(A.Identite, S))
			{
				S.Voleur = J;
				if (S.bPolice) { S.Police.Suspect = J; }
				if (S.bVuParLui) { S.VuParLui.Suspect = J; }
				Suivis.Add(S);
				Publier();
			}
		});
		HAbsenceFinie = D->OnAbsenceFinie.AddLambda([this](const FHotPointAbsence& A, bool) { SuivisAbsents.Remove(A.Identite); });
	}
}

void UHotPointPiste::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
		P->OnJoueurInscrit.Remove(HInscrit);
		P->OnJoueurParti.Remove(HParti);
		P->OnCampDefini.Remove(HCamp);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnViePerdue.Remove(HVie);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
		D->OnRevenu.Remove(HRevenu);
		D->OnAbsenceFinie.Remove(HAbsenceFinie);
	}
	if (UHotPointEvenements* E = UHotPointEvenements::Get(this))
	{
		E->OnPlanque.Remove(HPlanque);
		E->OnCrime.Remove(HCrime);
		E->OnVoitureVolee.Remove(HVoitureVolee);
	}
	if (UHotPointFoule* F = UHotPointFoule::Get(this)) { F->OnTemoinAppel.Remove(HTemoin); }
	Super::Deinitialize();
}

void UHotPointPiste::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UHotPointEvenements* E = Monde.GetSubsystem<UHotPointEvenements>())
	{
		HPlanque = E->OnPlanque.AddUObject(this, &UHotPointPiste::SurPlanqueCore);
		HCrime = E->OnCrime.AddUObject(this, &UHotPointPiste::SurCrimeCore);
		HVoitureVolee = E->OnVoitureVolee.AddUObject(this, &UHotPointPiste::SurVoitureVoleeCore);
	}
	if (UHotPointFoule* F = Monde.GetSubsystem<UHotPointFoule>()) { HTemoin = F->OnTemoinAppel.AddUObject(this, &UHotPointPiste::SurTemoin); }
	// les joueurs déjà inscrits (le service de la partie a pu les inscrire avant nous)
	if (const UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		for (APlayerState* J : P->GetJoueurs())
		{
			SurInscrit(J);
		}
	}
}

bool UHotPointPiste::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

UHotPointPiste::FSuivi& UHotPointPiste::Suivi(APlayerState* Voleur)
{
	if (FSuivi* S = TrouverSuivi(Voleur))
	{
		return *S;
	}
	FSuivi& S = Suivis.AddDefaulted_GetRef();
	S.Voleur = Voleur;
	return S;
}

UHotPointPiste::FSuivi* UHotPointPiste::TrouverSuivi(const APlayerState* Voleur)
{
	return Voleur ? Suivis.FindByPredicate([Voleur](const FSuivi& S) { return S.Voleur.Get() == Voleur; }) : nullptr;
}

const UHotPointPiste::FSuivi* UHotPointPiste::TrouverSuivi(const APlayerState* Voleur) const
{
	return Voleur ? Suivis.FindByPredicate([Voleur](const FSuivi& S) { return S.Voleur.Get() == Voleur; }) : nullptr;
}

// ---- Entrées --------------------------------------------------------------------------------------------------

bool UHotPointPiste::ServeurSignaler(const FHotPointSignalement& S)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const HotPointPisteDonnees::FSource* Src = HotPointPisteDonnees::Source(S.Source);
	if (!EstServeur() || !P || !Src || !S.Suspect)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Piste : signalement %s refusé (%s)"), *S.Source.ToString(), !Src ? TEXT("source inconnue") : TEXT("client ou sans suspect"));
		return false;
	}
	if (!P->EstJouee())
	{
		return false;
	}
	if (P->GetCamp(S.Suspect) != EHotPointEquipe::Bandit)
	{
		// une force de l'ordre n'est jamais signalée (N1) ; un joueur sans camp non plus
		UE_LOG(LogHotPoint, Display, TEXT("Piste : %s n'est pas un voleur : aucun signalement"), *S.Suspect->GetPlayerName());
		return false;
	}
	const float Heure = P->GetHeurePartieS();
	if (Src->RepetitionS > 0.f)
	{
		const FString Cle = FString::Printf(TEXT("%d|%s|%s"), S.Suspect->GetPlayerId(), *S.Source.ToString(), S.Emetteur ? *S.Emetteur->GetPathName() : TEXT("-"));
		if (const float* D = DerniereRepetition.Find(Cle); D && Heure - *D < Src->RepetitionS)
		{
			return false; // la même source ne redit pas avant son délai de répétition
		}
		DerniereRepetition.Add(Cle, Heure);
	}
	const int32 Palier = FMath::Max(1, GetPalier(S.Suspect)); // un voleur signalé avant d'être recherché : traité comme au palier 1
	const HotPointPisteDonnees::FPalier& L = HotPointPisteDonnees::Palier(Palier);
	FAttente A;
	A.S = S;
	A.Palier = Palier;
	A.bLieuExact = Src->bLieuExact;
	A.bVoleurVoit = Src->bVoleurVoit;
	// L21 : alertes de lieu sans délai du central ni précision du palier
	// T13 : le meilleur policier humain presse le central pour tout le monde (cela ne s'additionne pas)
	A.TraiterA = Heure + (Src->DelaiS + (Src->bSansDelaiCentral ? 0.f : L.DelaiS)) * (1.f - HotPointCompetences::Meilleur(this, TEXT("SIGNALEMENT")) / 100.f);
	A.PrecisionM = Src->PrecisionM * (Src->bSansDelaiCentral ? 1.f : L.PrecisionMult);
	UE_LOG(LogHotPoint, Display, TEXT("Piste : %s signale %s (palier %d) : traité dans %.0f s, %.0f m"), *S.Source.ToString(), *S.Suspect->GetPlayerName(),
		Palier, A.TraiterA - Heure, A.PrecisionM);
	if (A.TraiterA <= Heure + KINDA_SMALL_NUMBER)
	{
		Traiter(A, Heure);
		Publier();
	}
	else
	{
		EnAttente.Add(A);
	}
	return true;
}

void UHotPointPiste::ServeurDefinirPalier(APlayerState* Voleur, int32 Palier)
{
	if (EstServeur() && Voleur)
	{
		Suivi(Voleur).PalierImpose = FMath::Clamp(Palier, 0, 4);
	}
}

void UHotPointPiste::ServeurDefinirPlanque(APlayerState* Voleur, bool bEnPlanque)
{
	if (EstServeur() && Voleur)
	{
		Suivi(Voleur).bPlanque = bEnPlanque;
	}
}

void UHotPointPiste::ServeurEffacer(APlayerState* Voleur)
{
	if (FSuivi* S = EstServeur() ? TrouverSuivi(Voleur) : nullptr)
	{
		EnAttente.RemoveAll([Voleur](const FAttente& A) { return A.S.Suspect == Voleur; });
		if (S->bPolice || S->bVuParLui)
		{
			Perdre(*S);
		}
		S->ProchaineAlerteA = -1.f;
		S->ProchaineTraqueA = -1.f;
		Publier();
	}
}

int32 UHotPointPiste::GetPalier(const APlayerState* Voleur) const
{
	if (const FSuivi* S = TrouverSuivi(Voleur); S && S->PalierImpose >= 0)
	{
		return S->PalierImpose;
	}
	if (const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Voleur))
	{
		return E->GetPalier();
	}
	return 0;
}

const FHotPointPointChaud* UHotPointPiste::GetPointPolice(const APlayerState* Voleur) const
{
	const FSuivi* S = TrouverSuivi(Voleur);
	return S && S->bPolice ? &S->Police : nullptr;
}

const FHotPointPointChaud* UHotPointPiste::GetPointVoleur(const APlayerState* Voleur) const
{
	const FSuivi* S = TrouverSuivi(Voleur);
	return S && S->bVuParLui ? &S->VuParLui : nullptr;
}

float UHotPointPiste::RayonActuelM(const FHotPointPointChaud& Point) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	return Point.RayonA(P ? P->GetHeurePartieS() : Point.SignaleA,
		HotPointPisteDonnees::Reglage(TEXT("croissance_pied_m_s"), 3.f), HotPointPisteDonnees::Reglage(TEXT("croissance_voiture_m_s"), 12.f),
		HotPointPisteDonnees::Reglage(TEXT("rayon_max_m"), 400.f));
}

// ---- Le central et le point chaud -----------------------------------------------------------------------------

void UHotPointPiste::Traiter(const FAttente& A, float Heure)
{
	APlayerState* Voleur = A.S.Suspect;
	if (!Voleur)
	{
		return;
	}
	FSuivi& S = Suivi(Voleur);
	FHotPointPointChaud Point;
	Point.Suspect = Voleur;
	Point.Centre = A.S.Position;
	// T26 : un coup signé donne sa méthode à la police : elle le cherche au plus près
	const UHotPointPlanPartie* Plans = UHotPointPlanPartie::Get(this);
	Point.RayonBaseM = A.PrecisionM * (Plans ? Plans->FacteurRayon(Voleur) : 1.f);
	// T37 (GDD 02 §2.6) : des sources DIFFÉRENTES, proches dans le temps et le lieu, se recoupent ; la même répétée ne prouve rien
	S.Recents.RemoveAll([&](const FSuivi::FRecent& R) { return R.Source == A.S.Source || Heure - R.A > HotPointSens::Reglage(TEXT("recoupement_s"), 60.f); });
	int32 Sources = 1;
	for (const FSuivi::FRecent& R : S.Recents)
	{
		// une porte forcée fait un bruit ET sonner l'alarme : un seul acte, une seule preuve
		const FString Une = R.Source.ToString(), Autre = A.S.Source.ToString();
		const bool bMemeActe = Heure - R.A <= 10.f && ((Une.StartsWith(TEXT("BRUIT_")) && Autre.StartsWith(TEXT("ALARME_"))) || (Une.StartsWith(TEXT("ALARME_")) && Autre.StartsWith(TEXT("BRUIT_"))));
		Sources += !bMemeActe && FVector::Dist2D(R.Ou, A.S.Position) <= HotPointSens::Reglage(TEXT("recoupement_m"), 150.f) * 100.f ? 1 : 0;
	}
	S.Recents.Add({ A.S.Source, A.S.Position, Heure });
	const float Mieux = HotPointCompetences::Meilleur(this, TEXT("RECOUPEMENT")) / 100.f;
	Point.RayonBaseM *= Sources >= 3 ? HotPointSens::Reglage(TEXT("recoupement_3_x"), 0.5f) - Mieux : Sources == 2 ? HotPointSens::Reglage(TEXT("recoupement_2_x"), 0.65f) - Mieux : 1.f;
	Point.RayonBaseM *= 1.f - HotPointCompetences::Meilleur(this, TEXT("ZONE")) / 100.f;
	if (const UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		// T13 : un seul profileur sert à la fois ; les autres gardent le leur
		for (APlayerState* J : P->GetJoueurs())
		{
			UHotPointCompetences* C = J && P->GetCamp(J) == EHotPointEquipe::Police && J->GetPawn() ? UHotPointCompetences::De(J) : nullptr;
			if (!C || !C->ServeurPrendreProfileur(GetWorld()->GetTimeSeconds())) { continue; }
			Point.RayonBaseM *= 1.f - HotPointCompetences::Bonus(J, TEXT("PROFILEUR")) / 100.f;
			break;
		}
	}
	Point.SignaleA = Heure;
	Point.bVoiture = A.S.bEnVoiture;
	Point.Source = A.S.Source;
	Point.Lieu = A.bLieuExact ? A.S.Lieu : NAME_None;
	Point.Description = A.S.Description;
	Point.Palier = static_cast<uint8>(A.Palier);
	PoserPoint(S, Point, A.bVoleurVoit);
	OnSignalementTraite.Broadcast(A.S, Point);
}

void UHotPointPiste::PoserPoint(FSuivi& S, const FHotPointPointChaud& Point, bool bVoleurVoit)
{
	S.Police = Point;
	S.bPolice = true;
	if (bVoleurVoit)
	{
		S.VuParLui = Point;
		S.VuParLui.Lieu = NAME_None; // le lieu exact n'est que pour la police
		S.bVuParLui = true;
	}
	// les policiers IA existants (canal Core) : même cercle que la police
	if (HotPointPisteDonnees::Reglage(TEXT("diffuser_zone_core"), 1.f) > 0.5f)
	{
		if (UHotPointEvenements* E = UHotPointEvenements::Get(this))
		{
			if (APlayerState* V = S.Voleur.Get(); V && V->GetPawn())
			{
				E->DiffuserZoneRecherche(V->GetPawn(), Point.Centre, Point.RayonBaseM * 100.f);
			}
		}
	}
}

void UHotPointPiste::Zone(FSuivi& S, float RayonM, FName Source, float Heure)
{
	APlayerState* V = S.Voleur.Get();
	const APawn* Pion = V ? V->GetPawn() : nullptr;
	if (!Pion || RayonM <= 0.f)
	{
		return;
	}
	// une zone ne remplace pas un point plus précis : seulement si elle n'est pas plus large que le cercle actuel
	if (S.bPolice && RayonActuelM(S.Police) < RayonM)
	{
		return;
	}
	const float Decalage = RayonM * 100.f * FMath::Clamp(HotPointPisteDonnees::Reglage(TEXT("decalage_pct"), 50.f), 0.f, 100.f) / 100.f;
	const float Angle = Hasard.FRandRange(0.f, 2.f * PI);
	const float Distance = Decalage * FMath::Sqrt(Hasard.FRand());
	FHotPointPointChaud Point;
	Point.Suspect = V;
	Point.Centre = Pion->GetActorLocation() + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.f);
	Point.RayonBaseM = RayonM;
	Point.SignaleA = Heure;
	Point.bVoiture = S.bPolice && S.Police.bVoiture;
	Point.Source = Source;
	Point.Description = S.bPolice ? S.Police.Description : FString();
	Point.Palier = static_cast<uint8>(GetPalier(V));
	PoserPoint(S, Point, true);
}

void UHotPointPiste::Perdre(FSuivi& S)
{
	S.bPolice = false;
	S.bVuParLui = false;
	S.Recents.Reset();
	UE_LOG(LogHotPoint, Display, TEXT("Piste : piste perdue (%s)"), S.Voleur.IsValid() ? *S.Voleur->GetPlayerName() : TEXT("?"));
	OnPistePerdue.Broadcast(S.Voleur.Get());
}

void UHotPointPiste::SurAvance(float Avant, float Apres)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P || !P->EstJouee())
	{
		return;
	}
	bool bChange = false;
	// 1. le central traite ce qui est dû (dans l'ordre)
	EnAttente.StableSort([](const FAttente& X, const FAttente& Y) { return X.TraiterA < Y.TraiterA; });
	while (EnAttente.Num() > 0 && EnAttente[0].TraiterA <= Apres + KINDA_SMALL_NUMBER)
	{
		const FAttente A = EnAttente[0];
		EnAttente.RemoveAt(0);
		Traiter(A, A.TraiterA);
		bChange = true;
	}
	// 2. paliers 3 et 4 : la ville connaît son visage. 27/12 (créateur : « j'arrive à les semer, mais ils me retrouvent, on ne sait pas
	// comment ») : la police n'est plus prévenue toute seule ; il faut qu'un passant le voie. Sans témoin, elle n'a que son dernier cercle.
	for (FSuivi& S : Suivis)
	{
		APlayerState* V = S.Voleur.Get();
		if (!V || P->GetCamp(V) != EHotPointEquipe::Bandit)
		{
			continue;
		}
		const int32 N = GetPalier(V);
		const HotPointPisteDonnees::FPalier& L = HotPointPisteDonnees::Palier(N);
		if (N >= 1 && L.AlertePeriodeS > 0.f)
		{
			if (S.ProchaineAlerteA < 0.f)
			{
				S.ProchaineAlerteA = Apres + L.AlertePeriodeS;
			}
			else if (Apres >= S.ProchaineAlerteA)
			{
				S.ProchaineAlerteA = Apres + L.AlertePeriodeS;
				if (!S.bPlanque && PassantReconnait(V->GetPawn(), HotPointPisteDonnees::Reglage(TEXT("passant_vue_m"), 25.f)))
				{
					Zone(S, L.AlerteRayonM, TEXT("ALERTE_PALIER"), Apres);
					bChange = true;
				}
			}
		}
		else
		{
			S.ProchaineAlerteA = -1.f;
		}
		if (N >= 1 && L.TraquePeriodeS > 0.f && !S.bPlanque)
		{
			// T26 : Légende vivante : un point chaud de plus par tour de traque
			const HotPointCarriereTables::FPalierNotoriete* Connu = UHotPointCarriere::PalierDe(V);
			const float Periode = L.TraquePeriodeS / (1.f + (N >= 4 && Connu ? Connu->PointsChaudsPalier4 : 0));
			if (S.ProchaineTraqueA < 0.f)
			{
				S.ProchaineTraqueA = Apres + Periode;
			}
			else if (Apres >= S.ProchaineTraqueA)
			{
				S.ProchaineTraqueA = Apres + Periode;
				if (PassantReconnait(V->GetPawn(), HotPointPisteDonnees::Reglage(TEXT("passant_vue_palier4_m"), 35.f)))
				{
					Zone(S, L.TraqueRayonM, TEXT("TRAQUE"), Apres);
					bChange = true;
				}
			}
		}
		else
		{
			S.ProchaineTraqueA = -1.f;
		}
	}
	// 3. la piste se perd après 90 s sans signalement
	const float Perdu = HotPointPisteDonnees::Reglage(TEXT("perdu_apres_s"), 90.f);
	for (FSuivi& S : Suivis)
	{
		if (S.bPolice && Apres - S.Police.SignaleA >= Perdu)
		{
			Perdre(S);
			bChange = true;
		}
		else if (S.bVuParLui && Apres - S.VuParLui.SignaleA >= Perdu)
		{
			S.bVuParLui = false; // sa propre vue (une alarme silencieuse a pu garder la police sur lui)
			bChange = true;
		}
		// 27/12 : les policiers IA fouillent le cercle qui grandit, comme les policiers joueurs le voient (avant : le cercle du départ)
		if (S.bPolice && HotPointPisteDonnees::Reglage(TEXT("diffuser_zone_core"), 1.f) > 0.5f)
		{
			const APlayerState* V = S.Voleur.Get();
			S.DiffuseA = FMath::Max(S.DiffuseA > Apres ? -1.f : S.DiffuseA, S.Police.SignaleA);
			if (V && V->GetPawn() && Apres - S.DiffuseA >= HotPointPisteDonnees::Reglage(TEXT("zone_elargir_s"), 5.f))
			{
				S.DiffuseA = Apres;
				if (UHotPointEvenements* E = UHotPointEvenements::Get(this))
				{
					E->DiffuserZoneRecherche(V->GetPawn(), S.Police.Centre, RayonActuelM(S.Police) * 100.f);
				}
			}
		}
	}
	SourcesDuPas(Apres);
	if (bChange)
	{
		Publier();
	}
}

bool UHotPointPiste::ServeurZoneVerifiee(const FVector& Ou, float Facteur, float MinM)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P) { return false; }
	bool bUne = false;
	for (FSuivi& S : Suivis)
	{
		if (!S.bPolice) { continue; }
		const float Rayon = S.Police.RayonA(P->GetHeurePartieS(), HotPointPisteDonnees::Reglage(TEXT("croissance_pied_m_s"), 3.f), HotPointPisteDonnees::Reglage(TEXT("croissance_voiture_m_s"), 12.f), HotPointPisteDonnees::Reglage(TEXT("rayon_max_m"), 400.f));
		if (FVector::Dist2D(S.Police.Centre, Ou) > Rayon * 100.0) { continue; }
		// l'âge du signalement ne change pas : une zone vérifiée n'empêche pas la piste de se perdre
		S.Police.RayonBaseM -= Rayon - FMath::Max(FMath::Min(Rayon, MinM), Rayon * Facteur);
		bUne = true;
	}
	if (bUne) { Publier(); }
	return bUne;
}

float UHotPointPiste::PorteeVueCm(const APlayerState* Voleur) const
{
	const UHotPointDossiers* D = UHotPointDossiers::Get(this);
	return 100.f * (D && D->EstIdentifie(Voleur) ? HotPointPisteDonnees::Reglage(TEXT("identifie_portee_m"), 70.f) : HotPointPisteDonnees::Reglage(TEXT("vu_humain_portee_m"), 50.f));
}

namespace { APlayerState* PisteEtatDe(const AActor* A); }

bool UHotPointPiste::PolicierVoit(const APawn* Policier, const APawn* Voleur) const
{
	const AController* C = Policier ? Policier->GetController() : nullptr;
	UWorld* Monde = GetWorld();
	if (!C || !Voleur || !Monde || Voleur->IsHidden())
	{
		return false;
	}
	const FVector Oeil = Policier->GetPawnViewLocation();
	const FVector Cible = Voleur->GetActorLocation();
	const FVector Vers = Cible - Oeil;
	if (Vers.Size() > PorteeVueCm(PisteEtatDe(Voleur)) + 100.f * HotPointCompetences::Bonus(Policier, TEXT("VUE_RECHERCHE")))
	{
		return false;
	}
	const float DemiAngle = FMath::DegreesToRadians(HotPointPisteDonnees::Reglage(TEXT("vu_humain_demi_angle_deg"), 45.f));
	if (FVector::DotProduct(C->GetControlRotation().Vector(), Vers.GetSafeNormal()) < FMath::Cos(DemiAngle))
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointPisteVu), false, Policier);
	if (AActor* Monture = Policier->GetAttachParentActor())
	{
		Params.AddIgnoredActor(Monture); // le policier au volant ne se cache pas derrière sa propre voiture
	}
	FHitResult Impact;
	if (!Monde->LineTraceSingleByChannel(Impact, Oeil, Cible, ECC_Visibility, Params))
	{
		return true;
	}
	// touché le voleur, ou la voiture où il est assis : il est vu (par la vitre)
	const AActor* Touche = Impact.GetActor();
	return Touche == Voleur || (Touche && Touche == Voleur->GetAttachParentActor());
}

bool UHotPointPiste::PassantReconnait(const APawn* Voleur, float PorteeM) const
{
	if (PassantPourTest)
	{
		return PassantPourTest(Voleur, PorteeM);
	}
	const UHotPointFoule* Foule = UHotPointFoule::Get(this);
	const UWorld* Monde = GetWorld();
	if (!Foule || !Monde || !Voleur)
	{
		return false;
	}
	const AActor* Voiture = Voleur->GetAttachParentActor();
	const ACharacter* Corps = Cast<ACharacter>(Voleur);
	// derrière un pare-brise ou accroupi, on le reconnaît de moins loin
	const float Portee = PorteeM * 100.f * (Voiture || !Corps || Corps->bIsCrouched ? 0.6f : 1.f);
	const FVector Tete = Voleur->GetActorLocation() + FVector(0.0, 0.0, Voiture || !Corps ? 40.0 : 55.0);
	for (const AHotPointCivil* C : Foule->Civils())
	{
		if (!C || C->EstMort() || (C->GetBlessure() && C->GetBlessure()->EstATerre()) || !C->PeutAppeler())
		{
			continue;
		}
		const FVector Vers = Tete - C->GetPawnViewLocation();
		if (Vers.SizeSquared() > FMath::Square(Portee) || FVector::DotProduct(Vers.GetSafeNormal2D(), C->GetActorForwardVector()) < 0.2)
		{
			continue;
		}
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointPistePassant), false, C);
		Q.AddIgnoredActor(Voleur);
		Q.AddIgnoredActor(Voiture);
		if (!Monde->LineTraceTestByChannel(C->GetPawnViewLocation(), Tete, ECC_Visibility, Q))
		{
			return true;
		}
	}
	return false;
}

void UHotPointPiste::SourcesDuPas(float Heure)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P)
	{
		return;
	}
	TArray<APawn*> Policiers;
	for (APlayerState* J : P->GetJoueurs())
	{
		if (J && P->GetCamp(J) == EHotPointEquipe::Police && J->GetPawn())
		{
			Policiers.Add(J->GetPawn());
		}
	}
	const float DureeVu = HotPointPisteDonnees::Reglage(TEXT("vu_humain_duree_s"), 1.f);
	const float PlanqueLongue = HotPointPisteDonnees::Reglage(TEXT("planque_longue_s"), 180.f);
	const float SacMin = HotPointPisteDonnees::Reglage(TEXT("planque_sac_min"), 200.f);
	const HotPointPisteDonnees::FSource* Planque = HotPointPisteDonnees::Source(TEXT("PLANQUE_LONGUE"));
	const float PlanqueRepete = Planque ? FMath::Max(1.f, Planque->RepetitionS) : 120.f;

	// on note d'abord, on signale ensuite : ServeurSignaler peut ajouter un suivi (le tableau ne doit pas bouger pendant la boucle)
	TArray<FHotPointSignalement> ASignaler;
	for (FSuivi& S : Suivis)
	{
		APlayerState* V = S.Voleur.Get();
		APawn* Pion = V ? V->GetPawn() : nullptr;
		if (!V || !Pion || P->GetCamp(V) != EHotPointEquipe::Bandit)
		{
			S.VuParPolicierDepuis.Reset();
			S.PlanqueDepuis = S.ProchainePlanqueLongueA = -1.f;
			continue;
		}
		// recherché sans chaleur (T60 : arme ou butin qui se voit) : un policier qui le voit le signale aussi
		const AHotPointEtatJoueur* EtatV = Cast<AHotPointEtatJoueur>(V);
		const bool bRecherche = GetPalier(V) >= 1 || (EtatV && EtatV->EstRecherche());

		// vu par un policier joueur : l'étiquette rouge tenue 1 s (GAME_DESIGN §5) ; un voleur non recherché n'est pas signalé
		for (APawn* Pol : Policiers)
		{
			const TWeakObjectPtr<APlayerState> Cle(Pol->GetPlayerState());
			if (bRecherche && !S.bPlanque && PolicierVoit(Pol, Pion))
			{
				const float Depuis = S.VuParPolicierDepuis.FindOrAdd(Cle, Heure);
				if (Heure - Depuis >= DureeVu - KINDA_SMALL_NUMBER)
				{
					FHotPointSignalement X;
					X.Source = TEXT("VU_POLICIER_HUMAIN");
					X.Suspect = V;
					X.Position = Pion->GetActorLocation();
					X.bEnVoiture = Pion->GetAttachParentActor() != nullptr || Pion->GetVelocity().Size2D() > 1000.f;
					X.Emetteur = Pol; // la répétition (5 s) se compte par policier
					ASignaler.Add(X);
				}
			}
			else
			{
				S.VuParPolicierDepuis.Remove(Cle);
			}
		}

		// planque longue (L30) : plus de 3 min, recherché ou avec plus de 200 $ dans le sac
		if (S.bPlanque)
		{
			if (S.PlanqueDepuis < 0.f)
			{
				S.PlanqueDepuis = Heure;
			}
			const UHotPointSac* Sac = UHotPointSac::De(Pion);
			const bool bSuspect = bRecherche || (Sac && Sac->GetValeurButin() > SacMin);
			if (bSuspect && Heure - S.PlanqueDepuis >= PlanqueLongue && (S.ProchainePlanqueLongueA < 0.f || Heure >= S.ProchainePlanqueLongueA))
			{
				S.ProchainePlanqueLongueA = Heure + PlanqueRepete;
				FHotPointSignalement X;
				X.Source = TEXT("PLANQUE_LONGUE");
				X.Suspect = V;
				X.Position = Pion->GetActorLocation();
				ASignaler.Add(X);
			}
		}
		else
		{
			S.PlanqueDepuis = S.ProchainePlanqueLongueA = -1.f;
		}
	}
	for (const FHotPointSignalement& X : ASignaler)
	{
		ServeurSignaler(X);
	}
}

// ---- Abonnements ----------------------------------------------------------------------------------------------

void UHotPointPiste::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace || Nouveau == EHotPointMomentPartie::Bilan)
	{
		EnAttente.Reset();
		DerniereRepetition.Reset();
		for (FSuivi& S : Suivis)
		{
			S.bPolice = S.bVuParLui = false;
			S.ProchaineAlerteA = S.ProchaineTraqueA = -1.f;
		}
		Publier();
	}
}

void UHotPointPiste::SurInscrit(APlayerState* Joueur)
{
	UWorld* Monde = GetWorld();
	if (!EstServeur() || !Monde || !Joueur || Canaux.Contains(Joueur))
	{
		return;
	}
	FActorSpawnParameters Param;
	Param.Owner = Joueur->GetOwner();
	Param.ObjectFlags |= RF_Transient;
	if (AHotPointPisteJoueur* Canal = Monde->SpawnActor<AHotPointPisteJoueur>(Param))
	{
		Canaux.Add(Joueur, Canal);
	}
	Publier();
}

void UHotPointPiste::SurParti(APlayerState* Joueur)
{
	if (TWeakObjectPtr<AHotPointPisteJoueur>* C = Canaux.Find(Joueur))
	{
		if (AHotPointPisteJoueur* Canal = C->Get())
		{
			Canal->Destroy();
		}
		Canaux.Remove(Joueur);
	}
	ServeurEffacer(Joueur);
}

void UHotPointPiste::SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs)
{
	// mort ou arrestation confirmée : sa recherche repart de zéro (R1) ; la police perd sa piste
	ServeurEffacer(Joueur);
}

namespace
{
	/** L'état du joueur derrière un acteur : son personnage (assis dans une voiture compris) ou son pion */
	APlayerState* PisteEtatDe(const AActor* A)
	{
		APlayerState* E = AHotPointEtatJoueur::De(A);
		if (!E)
		{
			if (const APawn* Pion = Cast<APawn>(A))
			{
				E = Pion->GetPlayerState();
			}
		}
		return E;
	}
}

void UHotPointPiste::SurCrimeCore(const FHotPointCrime& Crime)
{
	APlayerState* Suspect = PisteEtatDe(Crime.Auteur);
	if (!Suspect)
	{
		return;
	}
	FHotPointSignalement S;
	if (Crime.Type == EHotPointTypeCrime::Alarme)
	{
		S.Source = Crime.bMuette ? TEXT("ALARME_SILENCIEUSE") : TEXT("ALARME_LIEU");
	}
	else
	{
		FHotPointLigneActeChaleur Ligne;
		if (Crime.Acte.IsNone() || !HotPointTablesJeu::TrouverActeChaleur(Crime.Acte, Ligne) || Ligne.signalement.IsNone())
		{
			return; // un acte sans source (vol discret, coup de couteau) : personne n'appelle
		}
		S.Source = Ligne.signalement;
	}
	S.Suspect = Suspect;
	S.Position = Crime.Lieu.IsNearlyZero() && Crime.Auteur ? Crime.Auteur->GetActorLocation() : Crime.Lieu;
	S.Lieu = Crime.NomLieu; // l'alarme d'un lieu : son nom, chez la police seulement (le voleur ne reçoit jamais le lieu)
	S.Emetteur = Crime.Auteur;
	const bool bPris = ServeurSignaler(S); // refusé pour un policier (N1), une partie pas jouée, une répétition trop rapprochée
	UE_LOG(LogHotPoint, Verbose, TEXT("Piste : crime %s de %s -> %s %s"), *Crime.Acte.ToString(), *GetNameSafe(Crime.Auteur), *S.Source.ToString(), bPris ? TEXT("signalé") : TEXT("refusé"));
}

void UHotPointPiste::SurTemoin(AHotPointCivil* Temoin, AActor* Auteur, const FVector& Ou, FName Source)
{
	FHotPointSignalement S;
	S.Suspect = PisteEtatDe(Auteur);
	if (!S.Suspect)
	{
		return; // un corps trouvé, un bruit : il n'a vu personne
	}
	// un vigile en ville (Civils.csv, VU_VIGILE) est un garde ; tous les autres sont des témoins
	S.Source = Source == TEXT("VU_VIGILE") ? TEXT("VU_GARDE") : TEXT("TEMOIN");
	const HotPointPisteDonnees::FSource* Src = HotPointPisteDonnees::Source(S.Source);
	// son adresse est approximative : le centre du cercle n'est pas l'endroit exact (l'endroit vrai reste dedans)
	S.Position = Ou + FRotator(0.f, Hasard.FRandRange(0.f, 360.f), 0.f).Vector() * Hasard.FRandRange(0.15f, 0.4f) * (Src ? Src->PrecisionM : 50.f) * 100.f;
	S.Emetteur = Temoin;
	ServeurSignaler(S);
}

void UHotPointPiste::SurVoitureVoleeCore(AActor* Voiture, AActor* Voleur)
{
	APlayerState* Suspect = PisteEtatDe(Voleur);
	// 27/12 : crochetée sans bruit, ou prise à son conducteur (c'est lui le témoin) : l'antivol ne sonne pas
	const AHotPointVoiture* V = Cast<AHotPointVoiture>(Voiture);
	if (!Suspect || !Voiture || (V && V->bVolDiscret))
	{
		return;
	}
	FHotPointSignalement S;
	S.Source = TEXT("ALARME_VOITURE");
	S.Suspect = Suspect;
	S.Position = Voiture->GetActorLocation();
	S.bEnVoiture = true;
	S.Emetteur = Voiture;
	ServeurSignaler(S);
}

void UHotPointPiste::SurPlanqueCore(AActor* Joueur, bool bEnPlanque)
{
	APlayerState* PS = Cast<APlayerState>(Joueur);
	if (!PS)
	{
		const APawn* Pion = Cast<APawn>(Joueur);
		PS = Pion ? Pion->GetPlayerState() : nullptr;
	}
	ServeurDefinirPlanque(PS, bEnPlanque);
}

// ---- Ce que voit chaque joueur --------------------------------------------------------------------------------

void UHotPointPiste::Publier()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P)
	{
		return;
	}
	TArray<FHotPointPointChaud> PourPolice;
	for (const FSuivi& S : Suivis)
	{
		if (S.bPolice && S.Voleur.IsValid())
		{
			PourPolice.Add(S.Police);
		}
	}
	for (const TPair<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<AHotPointPisteJoueur>>& C : Canaux)
	{
		APlayerState* J = C.Key.Get();
		AHotPointPisteJoueur* Canal = C.Value.Get();
		if (!J || !Canal)
		{
			continue;
		}
		const EHotPointEquipe Camp = P->GetCamp(J);
		TArray<FHotPointPointChaud> Sien;
		if (Camp == EHotPointEquipe::Police)
		{
			Sien = PourPolice;
		}
		else if (Camp == EHotPointEquipe::Bandit)
		{
			if (const FSuivi* S = TrouverSuivi(J); S && S->bVuParLui)
			{
				Sien.Add(S->VuParLui);
			}
		}
		Canal->ServeurDefinir(J, Sien);
	}
}

void UHotPointPiste::ClientPointsRecus(AHotPointPisteJoueur* Canal)
{
	if (!Canal)
	{
		return;
	}
	if (!EstServeur())
	{
		CanalLocal = Canal;
	}
	OnPointsChauds.Broadcast(Canal->GetPoints());
}

const TArray<FHotPointPointChaud>* UHotPointPiste::GetPointsRecus() const
{
	if (const AHotPointPisteJoueur* C = CanalLocal.Get())
	{
		return &C->GetPoints();
	}
	// T91 : partie jouée seul ou hébergée par un joueur : cette machine est le serveur, rien n'arrive par le réseau ; le joueur assis
	// devant lit son propre canal, et seulement le sien
	const UWorld* Monde = GetWorld();
	if (EstServeur() && Monde && Monde->GetNetMode() != NM_DedicatedServer)
	{
		const APlayerController* PC = Monde->GetFirstPlayerController();
		const TWeakObjectPtr<AHotPointPisteJoueur>* C = PC && PC->IsLocalController() && PC->PlayerState ? Canaux.Find(PC->PlayerState) : nullptr;
		if (C && C->IsValid()) { return &C->Get()->GetPoints(); }
	}
	return nullptr;
}
