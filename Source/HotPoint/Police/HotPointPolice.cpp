// Le central de police : voir HotPointPolice.h

#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Weapons/HotPointSante.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Police/HotPointMilitaireIA.h"
#include "Police/HotPointProcedure.h"
#include "Police/Voiture/HotPointPoliceVoitures.h"
#include "Player/HotPointActeur.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
#include "Sens/HotPointSens.h"
#include "Weapons/HotPointArmes.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Core/HotPointTypes.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Player/HotPointPersonnage.h"
#include "HotPoint.h"
#include "Algo/Reverse.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Stats/Stats.h"

// Surfaces retirées de la navigation avant la construction du maillage (préfixes de noms de maillages statiques, séparés par « ; »).
// Paris : SM_CapSidewalk (bouchons de l'intérieur des îlots) ; SM_Template_Map_Floor (sol du gabarit). Vide : rien n'est retiré.
// Mesures du 22/10 (Atelier.DiagnostiquerNavigationParis + HotPoint.TM1.Ville, points de la grille de 30 m isolés du départ) :
// rien retiré : 240 ; bouchons seuls : 184 ; sol seul : 189 ; les deux : 29 (le sol sous les bouchons prend le relais si l'un reste).
// Prix : 5 % des points de trottoir (ceux du bord de la ville, reliés aux rues par le sol nu) ne sont plus atteints. Vide : rien n'est retiré.
static TAutoConsoleVariable<FString> CVarMaillagesExclus(
	TEXT("hotpoint.police.maillages_exclus"),
	TEXT("SM_CapSidewalk;SM_Template_Map_Floor"),
	TEXT("Préfixes des maillages statiques retirés de la navigation au départ de la partie (séparés par ;)"));

UHotPointPolice* UHotPointPolice::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPolice>() : nullptr;
}

bool UHotPointPolice::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointPolice::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointEvenements>();
	Brancher(UHotPointEvenements::Get(this));
}

void UHotPointPolice::Deinitialize()
{
	if (UHotPointEvenements* Evenements = Canal.Get())
	{
		Evenements->OnZoneRecherche.Remove(HZone);
		Evenements->OnStatutRechercheChange.Remove(HStatut);
		Evenements->OnCrime.Remove(HCrime);
		Evenements->OnChaleurChangee.Remove(HChaleur);
	}
	Canal.Reset();
	Super::Deinitialize();
}

void UHotPointPolice::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	// Le serveur décide : le maillage complet est construit une fois, chez lui ; un client n'a pas besoin de navigation.
	// Sans cet appel, la génération automatique de Paris (RuntimeGeneration = Dynamic) reste inachevée (mesure de TM1a, 19/10).
	if (Monde.GetNetMode() != NM_Client)
	{
		// Paris (pack Paris_City) : les bouchons de trottoir (SM_CapSidewalk_*, le remplissage de l'intérieur des îlots) et le sol
		// du gabarit (SM_Template_Map_Floor, sous les immeubles) portent un maillage que personne ne peut rejoindre (mesure du 22/10,
		// Atelier.DiagnostiquerNavigationParis) : on les retire de la navigation avant de construire. Rues et trottoirs restent.
		TArray<FString> MaillagesExclus;
		CVarMaillagesExclus.GetValueOnGameThread().ParseIntoArray(MaillagesExclus, TEXT(";"), true);
		int32 Exclus = 0;
		for (TActorIterator<AActor> It(&Monde); It; ++It)
		{
			TInlineComponentArray<UStaticMeshComponent*> Composants;
			It->GetComponents<UStaticMeshComponent>(Composants);
			for (UStaticMeshComponent* Composant : Composants)
			{
				const UStaticMesh* Maillage = Composant ? Composant->GetStaticMesh() : nullptr;
				if (!Maillage || !Composant->CanEverAffectNavigation())
				{
					continue;
				}
				const FString Nom = Maillage->GetName();
				for (const FString& Prefixe : MaillagesExclus)
				{
					if (!Prefixe.IsEmpty() && Nom.StartsWith(Prefixe))
					{
						Composant->SetCanEverAffectNavigation(false);
						++Exclus;
						break;
					}
				}
			}
		}
		if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&Monde))
		{
			// La ville (T37, 24/12, Tools/ville_neuve/navigation.py) apporte ses chemins déjà calculés, enregistrés avec la carte : rien à refaire
			const ANavigationData* Donnees = Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate);
			if (Donnees && Donnees->GetRuntimeGenerationMode() == ERuntimeGenerationType::Static)
			{
				UE_LOG(LogHotPoint, Display, TEXT("Police : chemins de la carte calculés d'avance (%s)"), *Donnees->GetName());
				return;
			}
			Nav->Build();
			UE_LOG(LogHotPoint, Display, TEXT("Police : construction complète du maillage de navigation demandée au départ (serveur) ; %d surfaces retirées de la navigation (bouchons d'îlots, sol du gabarit)"), Exclus);
		}
	}
}

TStatId UHotPointPolice::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointPolice, STATGROUP_Tickables);
}

void UHotPointPolice::Brancher(UHotPointEvenements* Evenements)
{
	if (UHotPointEvenements* Ancien = Canal.Get())
	{
		Ancien->OnZoneRecherche.Remove(HZone);
		Ancien->OnStatutRechercheChange.Remove(HStatut);
		Ancien->OnCrime.Remove(HCrime);
		Ancien->OnChaleurChangee.Remove(HChaleur);
	}
	Canal = Evenements;
	if (Evenements)
	{
		HZone = Evenements->OnZoneRecherche.AddUObject(this, &UHotPointPolice::SurZoneRecherche);
		HStatut = Evenements->OnStatutRechercheChange.AddUObject(this, &UHotPointPolice::SurStatutRecherche);
		HCrime = Evenements->OnCrime.AddUObject(this, &UHotPointPolice::SurCrime);
		HChaleur = Evenements->OnChaleurChangee.AddUObject(this, &UHotPointPolice::SurChaleur);
	}
}

void UHotPointPolice::RechargerTables()
{
	if (!HotPointTablesJeu::TrouverPolice(Ligne))
	{
		Ligne = FHotPointLignePolice();
		Ligne.places_police = FMath::Max(0, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_forces"), 4.f)));
	}
	bTablesChargees = true;
}

bool UHotPointPolice::PeutAgir() const
{
	const UWorld* Monde = GetWorld();
	return !Monde || UHotPointEvenements::DiffuseDans(Monde->GetNetMode());
}

// ============================================================================================================
// Les événements de Core
// ============================================================================================================

void UHotPointPolice::SurZoneRecherche(AActor* Joueur, const FVector& Centre, float RayonCm)
{
	if (!PeutAgir())
	{
		return;
	}
	AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	if (!Etat)
	{
		return;
	}
	FRecherche* Recherche = Recherches.FindByPredicate([Etat](const FRecherche& R) { return R.Etat.Get() == Etat; });
	if (!Recherche)
	{
		Recherche = &Recherches.AddDefaulted_GetRef();
		Recherche->Etat = Etat;
	}
	Recherche->Joueur = Joueur;
	Recherche->Centre = Centre;
	Recherche->RayonCm = RayonCm;
}

void UHotPointPolice::SurStatutRecherche(AActor* Joueur, bool bRecherche)
{
	if (!PeutAgir() || bRecherche)
	{
		return;
	}
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur))
	{
		Recherches.RemoveAll([Etat](const FRecherche& R) { return R.Etat.Get() == Etat; });
	}
	if (APlayerState* EtatJoueur = EtatDe(Joueur))
	{
		Armes.Remove(EtatJoueur);
	}
}

// ============================================================================================================
// Lot A (13/11) : la posture « armé » (GAME_DESIGN §5) et les jetons d'attaque (d'après Narrative Pro)
// ============================================================================================================

const AActor* UHotPointPolice::Sujet(const AActor* Acteur)
{
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
	return E ? static_cast<const AActor*>(E) : Acteur;
}

AActor* UHotPointPolice::CorpsDe(AActor* Sujet)
{
	const APlayerState* E = Cast<APlayerState>(Sujet);
	return E && E->GetPawn() ? E->GetPawn() : Sujet;
}

APlayerState* UHotPointPolice::EtatDe(const AActor* Acteur)
{
	if (const APlayerState* Etat = Cast<APlayerState>(Acteur))
	{
		return const_cast<APlayerState*>(Etat);
	}
	if (const APawn* Pion = Cast<APawn>(Acteur))
	{
		return Pion->GetPlayerState();
	}
	if (const AController* Controleur = Cast<AController>(Acteur))
	{
		return Controleur->PlayerState;
	}
	return nullptr;
}

void UHotPointPolice::SurCrime(const FHotPointCrime& Crime)
{
	// une violence signalée rend son auteur « armé » (ChaleurActes.csv, colonne « violence ») ; la posture garde le palier du moment
	// et retombe quand il en perd un sans nouvelle violence (GAME_DESIGN §5)
	if (Crime.Type == EHotPointTypeCrime::Tir && Crime.Auteur && PeutAgir()) { Attaques.Add(Sujet(Crime.Auteur), GetWorld()->GetTimeSeconds()); } // chaque balle
	if (!PeutAgir() || Crime.Acte.IsNone())
	{
		return;
	}
	FHotPointLigneActeChaleur Acte;
	if (!HotPointTablesJeu::TrouverActeChaleur(Crime.Acte, Acte) || !Acte.violence)
	{
		return;
	}
	APlayerState* Etat = EtatDe(Crime.Auteur);
	const AHotPointEtatJoueur* EtatHP = Cast<AHotPointEtatJoueur>(Etat);
	if (!Etat || (EtatHP && EtatHP->GetEquipe() == EHotPointEquipe::Police))
	{
		return; // un policier (joueur ou IA) n'a pas de posture
	}
	const int32 Palier = EtatHP ? FMath::Max(1, EtatHP->GetPalier()) : 1;
	const bool bNouveau = !Armes.Contains(Etat);
	Armes.Add(Etat, Palier);
	if (bNouveau)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Police : %s est « armé » (%s, palier %d) : la police IA peut tirer"), *Etat->GetPlayerName(), *Crime.Acte.ToString(), Palier);
	}
}

bool UHotPointPolice::VientDAttaquer(const AActor* Qui) const
{
	const double* Le = Attaques.Find(Sujet(Qui));
	return Le && GetWorld()->GetTimeSeconds() - *Le < HotPointSens::Reglage(TEXT("ia_attaque_recente_s"), 5.f);
}

bool UHotPointPolice::SommerPuisAgir(AHotPointPolicierIA* Agent, APawn* Recherche, bool bArme)
{
	if (bArme && VientDAttaquer(Recherche)) { return true; }
	const APawn* Moi = Agent ? Agent->GetPawn() : nullptr;
	if (!Moi || !Recherche) { return false; }
	const double T = GetWorld()->GetTimeSeconds();
	const AActor* Qui = Sujet(Recherche);
	const double* Le = Sommations.Find(Qui);
	if (!Le || T - *Le > HotPointSens::Reglage(TEXT("sommation_vaut_s"), 30.f))
	{
		// un « à interpeller » encore loin : il court d'abord, il criera à portée de voix
		if (!bArme && FVector::Dist(Moi->GetActorLocation(), Recherche->GetActorLocation()) > HotPointSens::Reglage(TEXT("sommation_portee_m"), 15.f) * 100.f) { return true; }
		for (auto It = Sommations.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
		Le = &Sommations.Add(Qui, T);
		++NbSommations;
		if (UHotPointOuie* Ouie = UHotPointOuie::Get(this)) { Ouie->ServeurBruit(TEXT("SOMMATION"), Moi->GetActorLocation(), const_cast<APawn*>(Moi)); }
		// (08.15 : au volant, le pion est la voiture ; la sommation est pour celui qui la conduit)
		const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Recherche);
		if (UHotPointProcedure* Sien = UHotPointProcedure::De(Voiture ? HotPointActeur::Conducteur(Voiture) : Recherche)) { Sien->ServeurEtreSomme(); }
		UE_LOG(LogHotPoint, Display, TEXT("T37 : %s somme %s (%s)"), *Agent->GetName(), *Recherche->GetName(), bArme ? TEXT("armé") : TEXT("à interpeller"));
	}
	return !bArme || T - *Le >= HotPointSens::Reglage(TEXT("ia_sommation_s"), 1.5f);
}

bool UHotPointPolice::EstPoste(const AHotPointPolicierIA* Agent) const
{
	return Agent && Postes.ContainsByPredicate([Agent](const FPoste& P) { return P.Agent.Get() == Agent; });
}

bool UHotPointPolice::VientDEtreTouche(const AHotPointPolicierIA* Agent) const
{
	const FAgentTouche* A = Touches.Find(Agent);
	const double T = GetWorld()->GetTimeSeconds();
	if (A) { for (const auto& P : A->Par) { if (T - P.Value < HotPointSens::Reglage(TEXT("ia_attaque_recente_s"), 5.f)) { return true; } } }
	return false;
}

void UHotPointPolice::SurAgentTouche(AHotPointPolicierIA* Agent, AActor* Auteur)
{
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Auteur);
	const APawn* Moi = Agent ? Agent->GetPawn() : nullptr;
	if (!Moi || !E || E->GetEquipe() == EHotPointEquipe::Police || !PeutAgir()) { return; }
	const double T = GetWorld()->GetTimeSeconds();
	Attaques.Add(Sujet(Auteur), T);
	for (auto It = Touches.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } }
	FAgentTouche& A = Touches.FindOrAdd(Agent);
	A.Par.Add(Auteur, T);
	const float Fenetre = HotPointSens::Reglage(TEXT("ia_renfort_fenetre_s"), 10.f);
	for (auto It = A.Par.CreateIterator(); It; ++It) { if (!It.Key().IsValid() || T - It.Value() > Fenetre) { It.RemoveCurrent(); } }
	if (A.Par.Num() < HotPointSens::Reglage(TEXT("ia_renfort_voleurs"), 2.f) || T - A.Renfort < HotPointSens::Reglage(TEXT("ia_renfort_reprise_s"), 30.f)) { return; }
	A.Renfort = T;
	++NbRenforts;
	const FVector Lieu = Moi->GetActorLocation();
	if (UHotPointOuie* Ouie = UHotPointOuie::Get(this)) { Ouie->ServeurBruit(TEXT("RADIO"), Lieu, const_cast<APawn*>(Moi)); } // les voleurs tout proches entendent sa radio
	TArray<AHotPointPolicierIA*> Libres = GetPoliciers();
	const double Portee = HotPointSens::Reglage(TEXT("ia_renfort_portee_m"), 150.f) * 100.0;
	Libres.RemoveAll([&](const AHotPointPolicierIA* P) { return P == Agent || !P->GetPawn() || FVector::Dist(P->GetPawn()->GetActorLocation(), Lieu) > Portee; });
	Libres.Sort([&Lieu](const AHotPointPolicierIA& X, const AHotPointPolicierIA& Y) { return FVector::DistSquared(X.GetPawn()->GetActorLocation(), Lieu) < FVector::DistSquared(Y.GetPawn()->GetActorLocation(), Lieu); });
	int32 Venus = 0;
	for (AHotPointPolicierIA* P : Libres)
	{
		if (Venus >= HotPointSens::Reglage(TEXT("ia_renfort_nb"), 3.f)) { break; }
		Venus += P->AllerVoir(Lieu, 30.f) ? 1 : 0;
	}
	UE_LOG(LogHotPoint, Display, TEXT("T37 : %s demande du renfort (%d voleurs) : %d agents viennent"), *Agent->GetName(), A.Par.Num(), Venus);
}

void UHotPointPolice::SurChaleur(AActor* Joueur, float Ancienne, float Nouvelle)
{
	if (Nouvelle >= Ancienne)
	{
		return;
	}
	APlayerState* Etat = EtatDe(Joueur);
	const AHotPointEtatJoueur* EtatHP = AHotPointEtatJoueur::De(Joueur);
	const int32* PalierArme = Etat ? Armes.Find(Etat) : nullptr;
	if (PalierArme && EtatHP && EtatHP->GetPalier() < *PalierArme)
	{
		Armes.Remove(Etat);
		UE_LOG(LogHotPoint, Display, TEXT("Police : %s n'est plus « armé » (palier perdu sans nouvelle violence)"), *Etat->GetPlayerName());
	}
}

bool UHotPointPolice::EstArme(const AActor* Recherche) const
{
	if (ArmesSansEtat.Contains(Recherche))
	{
		return true;
	}
	const APlayerState* Etat = EtatDe(Recherche);
	return Etat && Armes.Contains(Etat);
}

void UHotPointPolice::DefinirArmePourTest(AActor* Recherche, bool bArme)
{
	APlayerState* Etat = EtatDe(Recherche);
	if (bArme)
	{
		if (Etat)
		{
			const AHotPointEtatJoueur* EtatHP = Cast<AHotPointEtatJoueur>(Etat);
			Armes.Add(Etat, EtatHP ? FMath::Max(1, EtatHP->GetPalier()) : 1);
		}
		else
		{
			ArmesSansEtat.Add(Recherche);
		}
	}
	else
	{
		if (Etat)
		{
			Armes.Remove(Etat);
		}
		ArmesSansEtat.Remove(Recherche);
	}
}

void UHotPointPolice::NettoyerJetons()
{
	const UWorld* Monde = GetWorld();
	const double Maintenant = Monde ? Monde->GetTimeSeconds() : 0.0;
	for (int32 I = Jetons.Num() - 1; I >= 0; --I)
	{
		AHotPointPolicierIA* Agent = Jetons[I].Agent.Get();
		if (!Agent || !Jetons[I].Cible.IsValid())
		{
			Jetons.RemoveAt(I);
		}
		else if (Maintenant - Jetons[I].Debut > Jetons[I].DureeS)
		{
			Jetons.RemoveAt(I);
			ReposJusqua.Add(Agent, Maintenant + Agent->LireLigneCombat().combat_repos_s);
		}
	}
	for (auto It = ReposJusqua.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid() || It->Value < Maintenant)
		{
			It.RemoveCurrent();
		}
	}
}

bool UHotPointPolice::AJeton(const AHotPointPolicierIA* Agent) const
{
	return Jetons.ContainsByPredicate([Agent](const FJeton& J) { return J.Agent.Get() == Agent; });
}

int32 UHotPointPolice::NbJetons(const AActor* Cible) const
{
	int32 N = 0;
	for (const FJeton& J : Jetons)
	{
		N += (J.Cible.Get() == Cible && J.Agent.IsValid()) ? 1 : 0;
	}
	return N;
}

bool UHotPointPolice::DemanderJeton(AHotPointPolicierIA* Agent, AActor* Cible)
{
	UWorld* Monde = GetWorld();
	if (!Agent || !Cible || !Monde || !Agent->GetPawn())
	{
		return false;
	}
	NettoyerJetons();
	const FHotPointLigneForce L = Agent->LireLigneCombat();
	if (L.combat_tireurs_par_cible <= 0)
	{
		return false;
	}
	// il en a déjà un sur cette cible ; sur une autre : il le rend d'abord
	if (const FJeton* Le = Jetons.FindByPredicate([Agent](const FJeton& J) { return J.Agent.Get() == Agent; }))
	{
		if (Le->Cible.Get() == Cible)
		{
			return true;
		}
		RendreJeton(Agent);
	}
	const double Maintenant = Monde->GetTimeSeconds();
	if (const double* Repos = ReposJusqua.Find(Agent))
	{
		if (*Repos > Maintenant)
		{
			return false;
		}
	}
	const auto Prendre = [this, Agent, Cible, Maintenant, &L]()
	{
		FJeton J;
		J.Agent = Agent;
		J.Cible = Cible;
		J.Debut = Maintenant;
		J.DureeS = FMath::Max(0.5f, L.combat_jeton_s);
		Jetons.Add(J);
		return true;
	};
	if (NbJetons(Cible) < L.combat_tireurs_par_cible)
	{
		return Prendre();
	}
	// plus de place : vol au tireur le plus loin, si l'agent est nettement plus près (Narrative : jetons volés par la proximité)
	const float MaDistance = FVector::Dist(Agent->GetPawn()->GetActorLocation(), Cible->GetActorLocation());
	int32 PlusLoin = INDEX_NONE;
	float DistancePlusLoin = 0.f;
	for (int32 I = 0; I < Jetons.Num(); ++I)
	{
		const AHotPointPolicierIA* Autre = Jetons[I].Agent.Get();
		if (Jetons[I].Cible.Get() == Cible && Autre && Autre->GetPawn())
		{
			const float D = FVector::Dist(Autre->GetPawn()->GetActorLocation(), Cible->GetActorLocation());
			if (D > DistancePlusLoin)
			{
				DistancePlusLoin = D;
				PlusLoin = I;
			}
		}
	}
	if (PlusLoin != INDEX_NONE && MaDistance < DistancePlusLoin * (1.f - FMath::Clamp(L.combat_vol_part, 0.f, 0.95f)))
	{
		AHotPointPolicierIA* Vole = Jetons[PlusLoin].Agent.Get();
		Jetons.RemoveAt(PlusLoin);
		ReposJusqua.Add(Vole, Maintenant + Vole->LireLigneCombat().combat_repos_s);
		return Prendre();
	}
	return false;
}

void UHotPointPolice::RendreJeton(AHotPointPolicierIA* Agent)
{
	const int32 Avant = Jetons.Num();
	Jetons.RemoveAll([Agent](const FJeton& J) { return J.Agent.Get() == Agent || !J.Agent.IsValid(); });
	if (Jetons.Num() < Avant && Agent)
	{
		if (const UWorld* Monde = GetWorld())
		{
			ReposJusqua.Add(Agent, Monde->GetTimeSeconds() + Agent->LireLigneCombat().combat_repos_s);
		}
	}
}

// ============================================================================================================
// Ce que le central sait
// ============================================================================================================

TArray<AHotPointPolicierIA*> UHotPointPolice::GetPoliciers() const
{
	TArray<AHotPointPolicierIA*> Liste;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
	{
		if (AHotPointPolicierIA* Policier = P.Get())
		{
			Liste.Add(Policier);
		}
	}
	return Liste;
}

int32 UHotPointPolice::NbPoliciers(bool bQuotaSeulement) const
{
	int32 Nb = 0;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
	{
		const AHotPointPolicierIA* Policier = P.Get();
		if (Policier && (!bQuotaSeulement || !Policier->EstHorsQuota()))
		{
			++Nb;
		}
	}
	return Nb;
}

int32 UHotPointPolice::NbAgentsDebout() const
{
	int32 Nombre = 0;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
	{
		const AHotPointPolicierIA* Agent = P.Get();
		if (!Agent || (Agent->EstHorsQuota() && !EstPoste(Agent))) continue;
		const APawn* Corps = Agent->GetPawn();
		if (!IsValid(Corps)) continue;
		const UHotPointSante* Sante = Corps->FindComponentByClass<UHotPointSante>();
		if (!Sante || (!Sante->EstMort() && !Sante->EstATerre())) ++Nombre;
	}
	return Nombre;
}

int32 UHotPointPolice::NbPoliciersHumains() const
{
	const UWorld* Monde = GetWorld();
	int32 Nb = 0;
	if (!Monde)
	{
		return 0;
	}
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const AHotPointEtatJoueur* Etat = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
		if (Etat && Etat->GetEquipe() == EHotPointEquipe::Police)
		{
			++Nb;
		}
	}
	return Nb;
}

int32 UHotPointPolice::PlacesLibres() const
{
	const int32 Places = PlacesPourTest >= 0 ? PlacesPourTest : Ligne.places_police;
	return FMath::Max(0, Places - NbPoliciersHumains());
}

int32 UHotPointPolice::PalierMax() const
{
	int32 Max = 0;
	for (const FRecherche& R : Recherches)
	{
		if (const AHotPointEtatJoueur* Etat = R.Etat.Get())
		{
			Max = FMath::Max(Max, Etat->GetPalier());
		}
	}
	return Max;
}

int32 UHotPointPolice::PoliciersVoulus() const
{
	return FMath::Max(0, Ligne.PoliciersPourPalier(PalierMax()));
}

bool UHotPointPolice::DerniereZone(const AActor* Joueur, FVector& CentreOut, float& RayonCmOut) const
{
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	for (const FRecherche& R : Recherches)
	{
		if (Etat && R.Etat.Get() == Etat)
		{
			CentreOut = R.Centre;
			RayonCmOut = R.RayonCm;
			return true;
		}
	}
	return false;
}

int32 UHotPointPolice::NbQuiVoient(const AActor* Joueur) const
{
	int32 Nb = 0;
	for (const TPair<TWeakObjectPtr<AActor>, TArray<TWeakObjectPtr<AHotPointPolicierIA>>>& Paire : Vus)
	{
		if (Paire.Key.Get() == Sujet(Joueur))
		{
			for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Paire.Value)
			{
				Nb += P.IsValid() ? 1 : 0;
			}
		}
	}
	return Nb;
}

// ============================================================================================================
// « Vu » : un joueur est vu tant qu'au moins un policier le voit
// ============================================================================================================

void UHotPointPolice::SignalerVu(AActor* Joueur, AHotPointPolicierIA* Qui, bool bVu)
{
	if (!Joueur || !Qui || !PeutAgir())
	{
		return;
	}
	// 08.15 : rangé par joueur, pas par corps : vu en voiture puis à pied, c'est le même (sinon « plus vu » n'était jamais dit de la
	// voiture quittée, et la barre « se faire oublier » restait figée)
	AActor* Cle = const_cast<AActor*>(Sujet(Joueur));
	TArray<TWeakObjectPtr<AHotPointPolicierIA>>& Liste = Vus.FindOrAdd(Cle);
	Liste.RemoveAll([](const TWeakObjectPtr<AHotPointPolicierIA>& P) { return !P.IsValid(); });
	const int32 Avant = Liste.Num();
	if (bVu)
	{
		Liste.AddUnique(Qui);
	}
	else
	{
		Liste.Remove(Qui);
	}
	const int32 Apres = Liste.Num();
	if (UHotPointEvenements* Evenements = Canal.Get())
	{
		if (Avant == 0 && Apres > 0)
		{
			Evenements->DiffuserVuParPolice(CorpsDe(Cle), true);
		}
		else if (Avant > 0 && Apres == 0)
		{
			Evenements->DiffuserVuParPolice(CorpsDe(Cle), false);
		}
	}
	if (Apres == 0)
	{
		Vus.Remove(Cle);
	}
}

void UHotPointPolice::SignalerDepart(AHotPointPolicierIA* Qui)
{
	Policiers.Remove(Qui);
	Jetons.RemoveAll([Qui](const FJeton& J) { return J.Agent.Get() == Qui || !J.Agent.IsValid(); });
	ReposJusqua.Remove(Qui);
	// un policier qui disparaît en voyant quelqu'un l'a déjà signalé ; au cas où, on nettoie
	for (auto It = Vus.CreateIterator(); It; ++It)
	{
		const int32 Avant = It->Value.Num();
		It->Value.RemoveAll([Qui](const TWeakObjectPtr<AHotPointPolicierIA>& P) { return !P.IsValid() || P.Get() == Qui; });
		if (Avant > 0 && It->Value.Num() == 0)
		{
			if (UHotPointEvenements* Evenements = Canal.Get())
			{
				if (AActor* Joueur = It->Key.Get())
				{
					Evenements->DiffuserVuParPolice(CorpsDe(Joueur), false);
				}
			}
			It.RemoveCurrent();
		}
	}
}

void UHotPointPolice::EcrireJauges()
{
	// 03.5 : la jauge la plus haute ET la place de ce policier (le voleur voit d'où on le repère : flèche autour du viseur)
	TMap<AHotPointEtatJoueur*, TPair<float, FVector>> Jauges;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
	{
		const AHotPointPolicierIA* Policier = P.Get();
		AHotPointEtatJoueur* Etat = Policier ? AHotPointEtatJoueur::De(Policier->GetCible()) : nullptr;
		if (Etat && Policier->GetJauge() > 0.f)
		{
			TPair<float, FVector>& Jauge = Jauges.FindOrAdd(Etat, { 0.f, FVector::ZeroVector });
			if (Policier->GetJauge() >= Jauge.Key)
			{
				Jauge = { Policier->GetJauge(), Policier->GetPawn() ? Policier->GetPawn()->GetActorLocation() : FVector::ZeroVector };
			}
		}
	}
	// 03.5 : la posture de chaque joueur va dans son état (à lui seul) : « armé » ou « à interpeller »
	if (const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr)
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AHotPointEtatJoueur* EtatHP = Cast<AHotPointEtatJoueur>(PS))
			{
				EtatHP->ServeurDefinirPosture(Armes.Contains(PS));
			}
		}
	}
	// ceux que plus personne ne repère retombent à zéro
	for (auto It = EtatsReperes.CreateIterator(); It; ++It)
	{
		AHotPointEtatJoueur* Etat = It->Get();
		if (!Etat || !Jauges.Contains(Etat))
		{
			if (Etat)
			{
				Etat->ServeurDefinirReperage(0.f);
			}
			It.RemoveCurrent();
		}
	}
	for (const TPair<AHotPointEtatJoueur*, TPair<float, FVector>>& Paire : Jauges)
	{
		Paire.Key->ServeurDefinirReperage(Paire.Value.Key, Paire.Value.Value);
		EtatsReperes.Add(Paire.Key);
	}
}

// ============================================================================================================
// Apparitions et retraits
// ============================================================================================================

APawn* UHotPointPolice::PionDe(const FRecherche& Recherche)
{
	if (APawn* Pion = Cast<APawn>(Recherche.Joueur.Get()))
	{
		return Pion;
	}
	const AHotPointEtatJoueur* Etat = Recherche.Etat.Get();
	return Etat ? Etat->GetPawn() : nullptr;
}

FVector UHotPointPolice::ChoisirLieuApparition(const FRecherche& Recherche) const
{
	// les recherchés présents : on n'apparaît jamais sous leur nez
	TArray<FVector> Bandits;
	for (const FRecherche& R : Recherches)
	{
		if (const APawn* Pion = PionDe(R))
		{
			Bandits.Add(Pion->GetActorLocation());
		}
	}
	return ChoisirLieu(Recherche.Centre, Ligne.apparition_distance_min_m, Ligne.apparition_distance_max_m, Ligne.apparition_loin_des_bandits_m, Bandits);
}

FVector UHotPointPolice::ChoisirLieu(const FVector& CentreZone, float MinM, float MaxM, float LoinM, const TArray<FVector>& AEviter) const
{
	UWorld* Monde = GetWorld();
	UNavigationSystemV1* Nav = Monde ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Monde) : nullptr;
	const float LoinCm = LoinM * 100.f;

	// le centre de la zone sur le maillage : un point d'apparition n'est bon que s'il y mène par un chemin complet (pas un îlot)
	ANavigationData* Donnees = Nav ? Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) : nullptr;
	FNavLocation CentreNav;
	const bool bCentreNav = Donnees && Nav->ProjectPointToNavigation(CentreZone, CentreNav, FVector(500.f, 500.f, 500.f));

	// la place doit être libre : le maillage ne contourne pas les voitures garées ou de passage, et un agent posé dessus se
	// retrouvait sur le toit, hors du maillage (11/11, T07a.Arrivee) ; capsule du joueur un peu réduite (bordures de trottoir)
	FHotPointLigneJoueur Joueur;
	const bool bJoueur = HotPointTableJoueur::Trouver(Joueur);
	const float Rayon = (bJoueur ? Joueur.rayon_capsule_cm : 34.f) - 4.f;
	const float DemiHauteur = (bJoueur ? Joueur.demi_hauteur_capsule_cm : 90.f) - 10.f;
	auto PlaceLibre = [Monde, Rayon, DemiHauteur](const FVector& Pieds)
	{
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(PlaceApparitionPolicier), false);
		return !Monde || !Monde->OverlapBlockingTestByChannel(Pieds + FVector(0.f, 0.f, DemiHauteur + 25.f), FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Rayon, DemiHauteur), Requete);
	};

	FVector Secours = CentreZone;
	bool bSecoursTrouve = false;
	FVector Occupe = CentreZone;
	bool bOccupeTrouve = false;
	// sur le maillage mais sans chemin confirmé vers le centre (maillage en reconstruction au départ, quand les autres systèmes
	// posent leurs objets) : bien meilleur qu'un point hors du maillage, posé par une trace sur ce qu'elle touche (un toit à
	// 96 cm le 11/11, T07a.Arrivee)
	FVector SansChemin = CentreZone;
	bool bSansCheminTrouve = false;
	int32 NbProjetes = 0;
	int32 NbChemins = 0;
	for (int32 Essai = 0; Essai < 24; ++Essai)
	{
		const float Angle = FMath::FRand() * UE_TWO_PI;
		const float Distance = FMath::FRandRange(MinM, FMath::Max(MinM, MaxM)) * 100.f;
		FVector Candidat = CentreZone + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.f);

		bool bSurMaillage = false;
		bool bProjete = false;
		FNavLocation Projete;
		if (Nav && Nav->ProjectPointToNavigation(Candidat, Projete, FVector(500.f, 500.f, 500.f)))
		{
			Candidat = Projete.Location;
			bSurMaillage = true;
			bProjete = true;
			++NbProjetes;
			if (bCentreNav)
			{
				FPathFindingQuery Requete(nullptr, *Donnees, Candidat, CentreNav.Location);
				const FPathFindingResult Chemin = Nav->FindPathSync(Requete);
				bSurMaillage = Chemin.IsSuccessful() && !Chemin.IsPartial();
			}
		}
		else if (Monde)
		{
			// sans maillage : au sol, par une trace vers le bas
			FHitResult Touche;
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(ApparitionPolicier), false);
			if (Monde->LineTraceSingleByChannel(Touche, Candidat + FVector(0.f, 0.f, 300.f), Candidat - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Requete))
			{
				Candidat.Z = Touche.ImpactPoint.Z;
			}
		}

		bool bLoin = true;
		for (const FVector& Point : AEviter)
		{
			bLoin = bLoin && FVector::Dist2D(Point, Candidat) >= LoinCm;
		}
		NbChemins += bSurMaillage ? 1 : 0;
		if (bSurMaillage && bLoin)
		{
			if (PlaceLibre(Candidat))
			{
				return Candidat;
			}
			if (!bOccupeTrouve)
			{
				Occupe = Candidat;
				bOccupeTrouve = true;
			}
			continue;
		}
		if (bProjete && bLoin && !bSansCheminTrouve && PlaceLibre(Candidat))
		{
			SansChemin = Candidat;
			bSansCheminTrouve = true;
			continue;
		}
		if (!bSecoursTrouve || (bLoin && !bSurMaillage))
		{
			Secours = Candidat;
			bSecoursTrouve = bLoin || !bSecoursTrouve;
		}
	}
	// pas de place idéale : une place du maillage occupée (le moteur décale l'agent), une place du maillage sans chemin confirmé,
	// sinon le secours
	UE_LOG(LogHotPoint, Display, TEXT("Police : aucune place idéale d'apparition (%d points sur le maillage sur 24, %d avec chemin) : %s"),
		NbProjetes, NbChemins, bOccupeTrouve ? TEXT("place du maillage occupée") : bSansCheminTrouve ? TEXT("place du maillage sans chemin confirmé") : TEXT("secours hors du maillage"));
	return bOccupeTrouve ? Occupe : bSansCheminTrouve ? SansChemin : Secours;
}

AHotPointPolicierIA* UHotPointPolice::CreerAgent(const FVector& Pieds, float LacetDeg, EHotPointForce Force)
{
	UWorld* Monde = GetWorld();
	if (!Monde || !PeutAgir())
	{
		return nullptr;
	}
	if (!bTablesChargees)
	{
		RechargerTables();
	}
	FHotPointLigneJoueur Joueur;
	const float DemiHauteur = HotPointTableJoueur::Trouver(Joueur) ? Joueur.demi_hauteur_capsule_cm : 90.f;
	const FTransform Ou(FRotator(0.f, LacetDeg, 0.f), Pieds + FVector(0.f, 0.f, DemiHauteur + 5.f));

	// le personnage de tout le monde, piloté par un contrôleur IA créé avec lui ; le corps se tourne dans le sens de la marche
	AHotPointPersonnage* Perso = Monde->SpawnActorDeferred<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Perso)
	{
		return nullptr;
	}
	Perso->AIControllerClass = AHotPointPolicierIA::StaticClass();
	Perso->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	Perso->bUseControllerRotationYaw = false;
	Perso->GetCharacterMovement()->bOrientRotationToMovement = true;
	Perso->GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	Perso->FinishSpawning(Ou);

	AHotPointPolicierIA* Agent = Cast<AHotPointPolicierIA>(Perso->GetController());
	if (!Agent)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Police : le personnage '%s' n'a pas reçu de contrôleur IA"), *Perso->GetName());
		Perso->Destroy();
		return nullptr;
	}
	// S10 : la vue et la marche de sa force (SWAT), puis son allure (T07s A1 à A4)
	FHotPointLigneForce LigneForce;
	if (HotPointForcesDonnees::TrouverForce(Force, LigneForce))
	{
		Agent->DefinirForce(Force, LigneForce);
	}
	Habiller(Perso, Force);
	Equiper(Perso, ArmePour(Force));
	return Agent;
}

FName UHotPointPolice::ArmePour(EHotPointForce Force)
{
	FHotPointLigneForce LigneForce;
	if (!HotPointForcesDonnees::TrouverForce(Force, LigneForce))
	{
		return NAME_None;
	}
	const TArray<FName> ParPalier = HotPointForcesDonnees::Liste(LigneForce.armes_paliers);
	if (ParPalier.Num() > 0)
	{
		// le palier le plus haut des recherchés (0 : personne, l'arme du palier 1)
		return ParPalier[FMath::Clamp(PalierMax() - 1, 0, ParPalier.Num() - 1)];
	}
	const TArray<FName> Reserve = HotPointForcesDonnees::Liste(LigneForce.armes);
	return Reserve.Num() > 0 ? Reserve[Hasard.RandRange(0, Reserve.Num() - 1)] : NAME_None;
}

void UHotPointPolice::Equiper(APawn* Pion, FName Arme)
{
	UHotPointArmes* Armes = UHotPointArmes::De(Pion);
	if (!Armes || Arme.IsNone() || Armes->GetArme() == Arme)
	{
		return;
	}
	// l'arme va dans un emplacement libre, sinon elle remplace celle en main (le couteau du kit de départ) ; une IA ne laisse rien au
	// sol et a ses munitions sans fin (S8) ; le pistolet du kit reste à l'étui
	Armes->ServeurDonnerArme(Arme, -1, true);
	if (Armes->GetArme() != Arme)
	{
		Armes->ServeurChoisirArme(Arme);
	}
}

AHotPointPolicierIA* UHotPointPolice::CreerPolicier(const FVector& Pieds, float LacetDeg)
{
	AHotPointPolicierIA* Policier = CreerAgent(Pieds, LacetDeg, EHotPointForce::Police);
	if (Policier)
	{
		Policiers.Add(Policier);
	}
	return Policier;
}

FHotPointAllure UHotPointPolice::Habiller(ACharacter* Personnage, EHotPointForce Force)
{
	if (!Personnage || !PeutAgir())
	{
		return FHotPointAllure();
	}
	const FHotPointAllure Allure = HotPointAllure::TirerDifferente(Force, Hasard, AlluresEnJeu(Force));
	if (Allure.EstVide())
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Police : aucune tenue pour la force %s (Data/PoliceForces.csv, PoliceTenues.csv) : '%s' reste en mannequin"),
			*HotPointForcesDonnees::NomForce(Force).ToString(), *Personnage->GetName());
		return Allure;
	}
	UHotPointAllureForce::Poser(Personnage, Allure);
	return Allure;
}

TArray<FHotPointAllure> UHotPointPolice::AlluresEnJeu(EHotPointForce Force) const
{
	TArray<FHotPointAllure> Allures;
	if (const UWorld* Monde = GetWorld())
	{
		for (TActorIterator<AHotPointPersonnage> It(Monde); It; ++It)
		{
			const UHotPointAllureForce* Composant = UHotPointAllureForce::De(*It);
			if (Composant && Composant->GetForce() == Force && !Composant->GetAllure().EstVide())
			{
				Allures.Add(Composant->GetAllure());
			}
		}
	}
	return Allures;
}

void UHotPointPolice::DefinirPoste(FName Lieu, FName Nom, const FTransform& Ou, bool bActif)
{
	if (!PeutAgir())
	{
		return;
	}
	FPoste* Poste = Postes.FindByPredicate([Lieu, Nom](const FPoste& P) { return P.Lieu == Lieu && P.Nom == Nom; });
	if (!Poste)
	{
		Poste = &Postes.AddDefaulted_GetRef();
		Poste->Lieu = Lieu;
		Poste->Nom = Nom;
	}
	Poste->Ou = Ou;
	Poste->bActif = bActif;
}

TArray<AHotPointPolicierIA*> UHotPointPolice::GetPostes() const
{
	TArray<AHotPointPolicierIA*> Liste;
	for (const FPoste& Poste : Postes)
	{
		if (AHotPointPolicierIA* Agent = Poste.Agent.Get())
		{
			Liste.Add(Agent);
		}
	}
	return Liste;
}

void UHotPointPolice::AvancerPostes(int32 PlacesApresPoursuite)
{
	// un seul lieu à la fois : le premier déclaré qui a un poste actif (GAME_DESIGN §6, décision 7 = B)
	FName LieuGarde = NAME_None;
	for (const FPoste& Poste : Postes)
	{
		if (Poste.bActif)
		{
			LieuGarde = Poste.Lieu;
			break;
		}
	}
	int32 Restantes = FMath::Max(0, PlacesApresPoursuite);
	for (FPoste& Poste : Postes)
	{
		AHotPointPolicierIA* Agent = Poste.Agent.Get();
		const bool bVoulu = Poste.bActif && Poste.Lieu == LieuGarde && Restantes > 0;
		if (bVoulu)
		{
			--Restantes;
			if (!Agent)
			{
				// posé à son poste, tourné comme le repère ; hors des quotas de la poursuite, mais sur une place de police
				Agent = CreerAgent(Poste.Ou.GetLocation(), static_cast<float>(Poste.Ou.Rotator().Yaw), EHotPointForce::Police);
				if (Agent)
				{
					InscrireHorsQuota(Agent);
					Poste.Agent = Agent;
					UE_LOG(LogHotPoint, Display, TEXT("Police : policier IA posté à %s (%s)"), *Poste.Lieu.ToString(), *Poste.Nom.ToString());
				}
			}
			if (Agent)
			{
				// il ne quitte pas son poste : sa « zone » est le poste lui-même
				Agent->DefinirZone(Poste.Ou.GetLocation(), 0.f);
			}
		}
		else if (Agent)
		{
			UE_LOG(LogHotPoint, Display, TEXT("Police : policier IA posté à %s (%s) retiré (%s)"), *Poste.Lieu.ToString(), *Poste.Nom.ToString(),
				Poste.bActif ? TEXT("la poursuite a besoin de la place") : TEXT("poste fermé"));
			RetirerPolicier(Agent);
			Poste.Agent.Reset();
		}
	}
}

void UHotPointPolice::InscrireHorsQuota(AHotPointPolicierIA* Agent)
{
	if (Agent)
	{
		Agent->DefinirHorsQuota(true);
		Policiers.AddUnique(Agent);
	}
}

bool UHotPointPolice::ServeurRemplacerAgent(AController* Controleur)
{
	if (!PeutAgir())
	{
		return false;
	}
	if (AHotPointMilitaireIA* Militaire = Cast<AHotPointMilitaireIA>(Controleur))
	{
		// intouchable, il ne devrait jamais être à terre ; s'il l'est, il n'est pas refait au point de départ non plus
		Militaire->Retirer();
		return true;
	}
	AHotPointPolicierIA* Agent = Cast<AHotPointPolicierIA>(Controleur);
	if (!Agent)
	{
		return false;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Police : agent IA '%s' (%s) resté à terre : retiré ; un autre viendra près de la zone s'il en manque"),
		*Agent->GetName(), *HotPointForcesDonnees::NomForce(Agent->GetForce()).ToString());
	RetirerPolicier(Agent);
	return true;
}

AHotPointPolicierIA* UHotPointPolice::FaireApparaitre(const FRecherche& Recherche)
{
	FVector Pieds = ChoisirLieuApparition(Recherche);
	// 27/12 : jamais sous les yeux d'un joueur ; aucune place cachée : on attend un peu, puis on prend la dernière
	const UHotPointPoliceVoitures* Voitures = AHotPointPolicierIA::CombatPermis() ? UHotPointPoliceVoitures::Get(this) : nullptr;
	if (Voitures)
	{
		const auto Vue = [Voitures, this](const FVector& P) { return Voitures->UnJoueurVoit(P, Ligne.apparition_loin_des_bandits_m * 100.f, 15000.f); };
		bool bVu = Vue(Pieds);
		for (int32 I = 0; I < 5 && bVu; ++I)
		{
			Pieds = ChoisirLieuApparition(Recherche);
			bVu = Vue(Pieds);
		}
		const double T = GetWorld()->GetTimeSeconds();
		if (bVu && (AttenteCacheDepuis < 0.0 || T - AttenteCacheDepuis < 15.0))
		{
			AttenteCacheDepuis = AttenteCacheDepuis < 0.0 ? T : AttenteCacheDepuis;
			DepuisApparitionS = Ligne.apparition_intervalle_s - 1.f; // (nouvel essai dans une seconde)
			return nullptr;
		}
		AttenteCacheDepuis = -1.0;
	}
	const FVector Vers = Recherche.Centre - Pieds;
	AHotPointPolicierIA* Policier = CreerPolicier(Pieds, Vers.IsNearlyZero() ? 0.f : static_cast<float>(Vers.Rotation().Yaw));
	if (Policier)
	{
		Policier->DefinirZone(Recherche.Centre, Recherche.RayonCm);
		UE_LOG(LogHotPoint, Display, TEXT("Police : policier IA '%s' apparu à %.0f m du centre de la zone (palier %d, %d / %d)"), *Policier->GetName(),
			FVector::Dist2D(Pieds, Recherche.Centre) / 100.f, PalierMax(), NbPoliciers(), FMath::Min(PoliciersVoulus(), PlacesLibres()));
	}
	return Policier;
}

AHotPointPolicierIA* UHotPointPolice::PoserPolicier(const FVector& Pieds, float LacetDeg)
{
	if (!bTablesChargees)
	{
		RechargerTables();
	}
	AHotPointPolicierIA* Policier = CreerPolicier(Pieds, LacetDeg);
	if (Policier)
	{
		Policier->DefinirHorsQuota(true);
	}
	return Policier;
}

void UHotPointPolice::RetirerPolicier(AHotPointPolicierIA* Qui)
{
	if (Qui)
	{
		Policiers.Remove(Qui);
		Qui->Retirer();
	}
}

void UHotPointPolice::RetirerTous()
{
	for (AHotPointPolicierIA* Policier : GetPoliciers())
	{
		RetirerPolicier(Policier);
	}
}

void UHotPointPolice::Nettoyer()
{
	Policiers.RemoveAll([](const TWeakObjectPtr<AHotPointPolicierIA>& P) { return !P.IsValid(); });
	for (auto It = Vus.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid())
		{
			It.RemoveCurrent(); // le joueur vu n'existe plus : rien à dire à Heat
		}
	}
	Recherches.RemoveAll([](const FRecherche& R)
	{
		const AHotPointEtatJoueur* Etat = R.Etat.Get();
		return !Etat || !Etat->EstRecherche();
	});
}

// ============================================================================================================
// Le temps
// ============================================================================================================

void UHotPointPolice::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (PeutAgir())
	{
		Avancer(DeltaTime);
	}
}

void UHotPointPolice::AvancerVoitures(float DeltaS, int32 Voulus)
{
	UHotPointPoliceVoitures* Voitures = UHotPointPoliceVoitures::Get(this);
	if (!Voitures)
	{
		return;
	}
	const int32 Palier = PalierMax();
	TArray<APlayerState*> Joueurs;
	for (const FRecherche& R : Recherches)
	{
		if (R.Etat.IsValid())
		{
			Joueurs.Add(R.Etat.Get());
		}
	}
	int32 PalierConducteur = 2;
	const int32 Demandees = FMath::Min(UHotPointPoliceVoitures::Voulues(Ligne, Palier, UHotPointPoliceVoitures::SontDebutants(Joueurs), PalierConducteur), Voulus);
	Voitures->Avancer(*this, Ligne, PalierConducteur, DeltaS);
	DepuisVoitureS += DeltaS;
	const int32 Equipages = UHotPointPoliceVoitures::NbEquipages(*this);
	if (!UHotPointPoliceVoitures::Permises() || Recherches.Num() == 0 || Equipages >= Demandees || DepuisVoitureS < Ligne.voiture_renfort_s)
	{
		return;
	}
	// une place libre, sinon la relève d'un agent à pied trop loin pour servir, que personne ne voit
	AHotPointPolicierIA* Releve = nullptr;
	if (NbPoliciers() >= Voulus)
	{
		double PlusLoin = Ligne.voiture_releve_m * 100.0;
		for (AHotPointPolicierIA* A : GetPoliciers())
		{
			const bool bLibre = A->GetEtat() == EHotPointEtatPolicier::Arrivee || A->GetEtat() == EHotPointEtatPolicier::Recherche;
			const double D = A->GetPawn() && A->ZoneConnue() ? FVector::Dist2D(A->GetPawn()->GetActorLocation(), A->GetZoneCentre()) : 0.0;
			if (!A->EstHorsQuota() && !A->GetVoiture() && bLibre && D > PlusLoin && !Voitures->UnJoueurVoit(A->GetPawn()->GetActorLocation(), 4000.f, 12000.f))
			{
				PlusLoin = D;
				Releve = A;
			}
		}
		if (!Releve)
		{
			return;
		}
	}
	const FRecherche R = Recherches[ProchaineRecherche % Recherches.Num()];
	FVector Lieu;
	float Lacet = 0.f;
	if (!Voitures->ChoisirDepart(Ligne, R.Centre, Lieu, Lacet))
	{
		DepuisVoitureS = Ligne.voiture_renfort_s - 2.f; // pas de rue libre et cachée : nouvel essai dans 2 s
		return;
	}
	const FVector Cote = FRotator(0.f, Lacet - 90.f, 0.f).Vector() * 170.f;
	AHotPointPolicierIA* Agent = CreerPolicier(Lieu + Cote, Lacet);
	if (!Agent)
	{
		return;
	}
	Agent->DefinirZone(R.Centre, R.RayonCm);
	if (!Voitures->Equiper(Agent, Lieu, Lacet, PalierConducteur, Equipages % 3))
	{
		RetirerPolicier(Agent);
		DepuisVoitureS = Ligne.voiture_renfort_s - 2.f;
		return;
	}
	++ProchaineRecherche;
	DepuisVoitureS = 0.f;
	DepuisApparitionS = 0.f;
	UE_LOG(LogHotPoint, Display, TEXT("08.15 : une voiture de police arrive, à %.0f m du centre de la zone (palier %d, %d / %d voitures)%s"), FVector::Dist2D(Lieu, R.Centre) / 100.f,
		Palier, Equipages + 1, Demandees, Releve ? TEXT(", relève un agent à pied trop loin") : TEXT(""));
	if (Releve)
	{
		RetirerPolicier(Releve);
	}
}

void UHotPointPolice::Avancer(float DeltaS)
{
	if (!PeutAgir())
	{
		return;
	}
	if (!bTablesChargees)
	{
		RechargerTables();
	}
	Nettoyer();

	// chaque policier du quota reçoit la zone d'un recherché, à tour de rôle
	if (Recherches.Num() > 0)
	{
		int32 I = 0;
		for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
		{
			AHotPointPolicierIA* Policier = P.Get();
			if (Policier && !Policier->EstHorsQuota())
			{
				const FRecherche& R = Recherches[I++ % Recherches.Num()];
				Policier->DefinirZone(R.Centre, R.RayonCm);
			}
		}
	}

	const int32 Libres = PlacesLibres();
	const int32 Voulus = FMath::Min(PoliciersVoulus(), Libres);
	AvancerVoitures(DeltaS, Voulus);
	const int32 Nb = NbPoliciers();

	// il en manque : un à la fois, toutes les `apparition_intervalle_s`
	DepuisApparitionS += DeltaS;
	if (Nb < Voulus && Recherches.Num() > 0 && DepuisApparitionS >= Ligne.apparition_intervalle_s)
	{
		const FRecherche R = Recherches[ProchaineRecherche++ % Recherches.Num()]; // une copie : la liste peut bouger pendant l'apparition
		if (FaireApparaitre(R))
		{
			DepuisApparitionS = 0.f;
		}
	}

	// il y en a trop : tout de suite si un humain a pris la place, après `retrait_s` si c'est la chaleur qui est retombée
	int32 ARetirer = 0;
	if (Nb > Libres)
	{
		ARetirer = Nb - Libres;
		ExcedentDepuisS = 0.f;
	}
	else if (Nb > Voulus)
	{
		ExcedentDepuisS += DeltaS;
		if (ExcedentDepuisS >= Ligne.retrait_s)
		{
			ARetirer = Nb - Voulus;
			ExcedentDepuisS = 0.f;
		}
	}
	else
	{
		ExcedentDepuisS = 0.f;
	}
	if (ARetirer > 0)
	{
		// les derniers arrivés d'abord, et ceux qui ne voient personne avant ceux qui repèrent quelqu'un
		TArray<AHotPointPolicierIA*> Candidats;
		for (AHotPointPolicierIA* Policier : GetPoliciers())
		{
			// (08.15 : une voiture de police ne disparaît pas sous les yeux d'un joueur, sauf si un humain attend sa place)
			const UHotPointPoliceVoitures* Voitures = UHotPointPoliceVoitures::Get(this);
			const bool bSousLesYeux = Nb <= Libres && Policier->GetVoiture() && Voitures && Voitures->UnJoueurVoit(Policier->GetVoiture()->GetActorLocation(), 6000.f, 15000.f);
			if (!Policier->EstHorsQuota() && !bSousLesYeux)
			{
				Candidats.Add(Policier);
			}
		}
		Algo::Reverse(Candidats);
		Candidats.StableSort([](const AHotPointPolicierIA& A, const AHotPointPolicierIA& B)
		{
			const bool bA = A.GetEtat() == EHotPointEtatPolicier::Reperage || A.GetEtat() == EHotPointEtatPolicier::Vu;
			const bool bB = B.GetEtat() == EHotPointEtatPolicier::Reperage || B.GetEtat() == EHotPointEtatPolicier::Vu;
			return !bA && bB;
		});
		for (int32 I = 0; I < ARetirer && I < Candidats.Num(); ++I)
		{
			UE_LOG(LogHotPoint, Display, TEXT("Police : policier IA '%s' retiré (%d en place, %d voulus, %d places libres)"), *Candidats[I]->GetName(), Nb, Voulus, Libres);
			RetirerPolicier(Candidats[I]);
		}
	}

	// l'équipement des policiers de poursuite suit la chaleur (GAME_DESIGN §5 : pistolet, mitraillette, fusil à pompe)
	// (l'arme voulue n'est cherchée dans la table que s'il y a un policier à équiper : rien à chaque image sans poursuite)
	FName ArmeVoulue;
	bool bArmeConnue = false;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Policiers)
	{
		const AHotPointPolicierIA* Agent = P.Get();
		if (Agent && !Agent->EstHorsQuota() && Agent->GetForce() == EHotPointForce::Police)
		{
			if (!bArmeConnue)
			{
				ArmeVoulue = ArmePour(EHotPointForce::Police);
				bArmeConnue = true;
			}
			Equiper(Agent->GetPawn(), ArmeVoulue);
		}
	}

	// les postes prennent les places qui restent après la poursuite (celle d'aujourd'hui, ou celle que la chaleur demande)
	AvancerPostes(Libres - FMath::Max(NbPoliciers(), Voulus));

	EcrireJauges();
}

#if !UE_BUILD_SHIPPING
/** T37, essais (serveur) : devant le premier joueur, une violence signalée puis un policier IA à 14 m ; « secours » : un délit, et un civil blessé près de lui */
static FAutoConsoleCommandWithWorldAndArgs CmdEssaiPoliceIA(TEXT("HotPoint.Police.EssaiIA"), TEXT("T37, essais : « sommation » ou « secours » devant le joueur"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		UHotPointPolice* Police = UHotPointPolice::Get(Monde);
		UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde);
		APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		APawn* P = PC ? PC->GetPawn() : nullptr;
		if (!Police || !Canal || !P || Monde->GetNetMode() == NM_Client) { return; }
		// envoyé au tic suivant : lancé par Python, le moteur jouerait les appels réseau en local
		const bool bSecours = Args.Num() && Args[0] == TEXT("secours");
		Monde->GetTimerManager().SetTimerForNextTick([Police, Canal, P, bSecours]
		{
			FHotPointCrime Crime;
			Crime.Type = EHotPointTypeCrime::Alarme;
			Crime.Auteur = P;
			Crime.Lieu = P->GetActorLocation();
			Crime.Acte = bSecours ? TEXT("CAMBRIOLAGE") : TEXT("TIR_PISTOLET");
			Canal->DiffuserCrime(Crime);
			const FVector Avant = P->GetActorForwardVector().GetSafeNormal2D();
			const FVector Pieds = P->GetActorLocation() - FVector(0.f, 0.f, 90.f) + Avant * 1400.f;
			if (AHotPointPolicierIA* Agent = Police->PoserPolicier(Pieds, (-Avant).Rotation().Yaw)) { Agent->DefinirZone(P->GetActorLocation(), 2000.f); }
			if (UHotPointFoule* Foule = bSecours ? UHotPointFoule::Get(P) : nullptr)
			{
				if (AHotPointCivil* C = Foule->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, Pieds - Avant * 500.f + FVector(-Avant.Y, Avant.X, 0.f) * 250.f, 0.f))
				{
					C->TakeDamage(20.f, FPointDamageEvent(20.f, FHitResult(), Avant, nullptr), nullptr, nullptr);
				}
			}
		});
	}));
#endif
