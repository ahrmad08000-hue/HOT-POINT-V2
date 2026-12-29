// Le cerveau d'un civil : voir HotPointCivilIA.h

#include "PNJ/HotPointCivilIA.h"
#include "Player/HotPointActeur.h"

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Crime/HotPointArmeSortie.h"
#include "Piste/HotPointPisteDonnees.h"
#include "PNJ/HotPointFoule.h"
#include "PNJ/HotPointPnjTables.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Core/HotPointTypes.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sens/HotPointSens.h"
#include "HotPoint.h"
#include "Misc/ScopeExit.h"
#include "Navigation/PathFollowingComponent.h"
#include "Prison/HotPointBlessure.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Distributeurs/HotPointDistributeur.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"

namespace
{
	/** Le cerveau pense 5 fois par seconde (assez pour la marche ; la menace compte en secondes) */
	constexpr float IaPas = 0.2f;
	/** Rayon d'arrivée sur un point de trottoir [cm] */
	constexpr float IaArriveeCm = 80.f;
	/** Une scène (banc, abribus) est cherchée jusqu'à cette distance [cm] */
	constexpr float IaSceneRayonCm = 2500.f;
	/** Pas de côté : distance parcourue par le geste [cm] (animations « 0_6m » et « 1_0m » du Game Animation Sample) */
	constexpr float IaEcartCm = 100.f;
	/** Bousculade : on regarde la course du joueur jusqu'à 0,3 s en avant (plus que le pas du cerveau, 0,2 s) [s] */
	constexpr double IaBousculadeAnticipationS = 0.3;
	/** Petit pas de côté (animations « 0_6m ») [cm] */
	constexpr float IaEcartCourtCm = 60.f;
	/** Fuite accroupie (tir à moins de 15 m) pendant les premières secondes [s] ; vitesse en part de sa fuite */
	constexpr double IaAccroupiS = 2.5;
	constexpr float IaAccroupiVitesse = 0.55f;
	constexpr float IaTirProcheM = 15.f;

	const FName IaGroupeAccroupi(TEXT("FUITE_ACCROUPI"));
	const FName IaSourceTemoin(TEXT("TEMOIN"));
	const FName IaSourceCorps(TEXT("CORPS_TROUVE"));

	bool IaEstBandit(const AActor* Acteur)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
		return Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit;
	}

	bool IaArmeAFeu(const AActor* Acteur)
	{
		return HotPointActeur::ArmeAFeu(Cast<APawn>(Acteur));
	}

	bool IaEstPolicier(const AActor* Acteur)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
		return Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	}
}

AHotPointCivilIA::AHotPointCivilIA()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorTickInterval(IaPas);
	bWantsPlayerState = false;
	bSetControlRotationFromPawnOrientation = true;
}

const TCHAR* AHotPointCivilIA::NomMode(EHotPointModeCivil M)
{
	switch (M)
	{
	case EHotPointModeCivil::Promenade: return TEXT("Promenade");
	case EHotPointModeCivil::VersScene: return TEXT("VersScene");
	case EHotPointModeCivil::Activite: return TEXT("Activite");
	case EHotPointModeCivil::Discussion: return TEXT("Discussion");
	case EHotPointModeCivil::Fuite: return TEXT("Fuite");
	case EHotPointModeCivil::Cache: return TEXT("Cache");
	case EHotPointModeCivil::Couche: return TEXT("Couche");
	case EHotPointModeCivil::Appel: return TEXT("Appel");
	case EHotPointModeCivil::Curieux: return TEXT("Curieux");
	case EHotPointModeCivil::Menace: return TEXT("Menace");
	case EHotPointModeCivil::Touche: return TEXT("Touche");
	case EHotPointModeCivil::Bouscule: return TEXT("Bouscule");
	case EHotPointModeCivil::Ecart: return TEXT("Ecart");
	case EHotPointModeCivil::Poste: return TEXT("Poste");
	case EHotPointModeCivil::Client: return TEXT("Client");
	case EHotPointModeCivil::Sortie: return TEXT("Sortie");
	case EHotPointModeCivil::VersDistributeur: return TEXT("VersDistributeur");
	case EHotPointModeCivil::Distributeur: return TEXT("Distributeur");
	case EHotPointModeCivil::Riposte: return TEXT("Riposte");
	case EHotPointModeCivil::Mort: return TEXT("Mort");
	}
	return TEXT("?");
}

AHotPointCivil* AHotPointCivilIA::Civil() const
{
	return Cast<AHotPointCivil>(GetPawn());
}

double AHotPointCivilIA::Maintenant() const
{
	const AHotPointCivil* C = Civil();
	return C ? C->HeureServeur() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
}

bool AHotPointCivilIA::EstEnAlerte() const
{
	switch (Mode)
	{
	case EHotPointModeCivil::Fuite:
	case EHotPointModeCivil::Cache:
	case EHotPointModeCivil::Couche:
	case EHotPointModeCivil::Appel:
	case EHotPointModeCivil::Curieux:
	case EHotPointModeCivil::Menace:
	case EHotPointModeCivil::Touche:
	case EHotPointModeCivil::Riposte:
	case EHotPointModeCivil::Mort:
		return true;
	default:
		return false;
	}
}

void AHotPointCivilIA::OnPossess(APawn* Pion)
{
	Super::OnPossess(Pion);
	Tirage.Initialize(GetUniqueID() * 7919 + 13);
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	ProchaineActiviteS = Maintenant() + Tirage.FRandRange(F.activite_min_s, F.activite_max_s * 2.f);
	// la source de ses appels pour la piste (Civils.csv, source_temoin : TEMOIN, VU_VIGILE)
	FHotPointLigneCivilPnj Ligne;
	const AHotPointCivil* C = Civil();
	SourceAppel = C && HotPointPnjTables::Civil(C->GetTypeCivil(), Ligne) && !Ligne.source_temoin.IsEmpty() ? FName(*Ligne.source_temoin) : IaSourceTemoin;
}

double AHotPointCivilIA::DureeGroupe(FName Groupe, bool bFin)
{
	const FHotPointGroupeGestes* G = HotPointPnjTables::Groupe(Groupe);
	if (!G)
	{
		return 0.0;
	}
	auto Longueur = [](const TArray<FHotPointGestePnj>& Lignes, bool bAvecRepetitions)
	{
		double Max = 0.0;
		for (const FHotPointGestePnj& L : Lignes)
		{
			const double D = HotPointPnjTables::DureeAnimation(L.Chemin) / FMath::Max(0.05f, L.Cadence) * (bAvecRepetitions ? L.Repetitions : 1);
			Max = FMath::Max(Max, D);
		}
		return Max;
	};
	return bFin ? Longueur(G->Fin, false) : Longueur(G->Debut, false) + Longueur(G->Boucle, true);
}

void AHotPointCivilIA::Changer(EHotPointModeCivil Nouveau, EHotPointEtatCivil Etat, FName Groupe, double DureeS)
{
	AHotPointCivil* C = Civil();
	if (!C || (Mode == EHotPointModeCivil::Mort && Nouveau != EHotPointModeCivil::Mort))
	{
		return;
	}
	if (Scene != INDEX_NONE && Nouveau != EHotPointModeCivil::Activite)
	{
		if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
		{
			Foule->LibererScene(Scene, C);
		}
		Scene = INDEX_NONE;
	}
	if (Distributeur.IsValid() && Nouveau != EHotPointModeCivil::Distributeur && Nouveau != EHotPointModeCivil::VersDistributeur)
	{
		if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
		{
			Foule->LibererDistributeur(Distributeur.Get(), C);
		}
		Distributeur.Reset();
		Derriere.Reset();
	}
	// pendant un pas de côté, le corps ne pivote pas vers son déplacement (le geste est latéral)
	C->GetCharacterMovement()->bOrientRotationToMovement = Nouveau != EHotPointModeCivil::Ecart;
	if (Nouveau != EHotPointModeCivil::Mort && C->GetCharacterMovement()->MovementMode == MOVE_None)
	{
		// il quitte une scène (banc, abribus) : il remarche
		C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	Mode = Nouveau;
	bEnFin = false;
	GroupeEnCours = Groupe;
	FinModeS = DureeS > 0.0 ? Maintenant() + DureeS : 0.0;
	C->ServeurDefinirGeste(Etat, Groupe, false);
}

void AHotPointCivilIA::FinirPuis(EHotPointModeCivil Suite)
{
	AHotPointCivil* C = Civil();
	const double Duree = GroupeEnCours.IsNone() ? 0.0 : DureeGroupe(GroupeEnCours, true);
	if (!C || Duree <= 0.05)
	{
		bEnFin = false;
		ModeApresFin = Suite;
		ApresMode();
		return;
	}
	// la FIN du groupe (mains baissées, se relever du sol, se lever du banc), immobile, puis la suite
	StopMovement();
	bEnFin = true;
	ModeApresFin = Suite;
	FinModeS = Maintenant() + Duree;
	C->ServeurDefinirGeste(C->GetEtat(), GroupeEnCours, true);
}

void AHotPointCivilIA::AllerVers(const FVector& Ou, float AcceptationCm)
{
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	const bool bChemin = Foule && Foule->NavigationPrete() && EchecsChemin < 2;
	const EPathFollowingRequestResult::Type R = MoveToLocation(Ou, AcceptationCm, false, bChemin, bChemin, false, nullptr, true);
	// arrivé tout de suite (AlreadyAtGoal) : OnMoveCompleted est déjà passé (AIController.cpp l.729-733) : pas « en marche »
	bEnMarche = R == EPathFollowingRequestResult::RequestSuccessful;
	if (R == EPathFollowingRequestResult::Failed && bChemin)
	{
		// pas de chemin (maillage de navigation en construction, point hors du maillage) : tout droit
		++EchecsChemin;
		bEnMarche = MoveToLocation(Ou, AcceptationCm, false, false, false, false, nullptr, true) == EPathFollowingRequestResult::RequestSuccessful;
	}
}

void AHotPointCivilIA::Promener()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	if (!C || !Foule)
	{
		return;
	}
	if (Mode != EHotPointModeCivil::Promenade)
	{
		Changer(EHotPointModeCivil::Promenade, EHotPointEtatCivil::Marche, NAME_None, 0.0);
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const float Mefiance = Maintenant() < MefianceJusquaS ? 1.15f : 1.f;
	C->ServeurDefinirVitesse(C->GetVitesseMarche() * Mefiance);
	FVector Point;
	const bool bPoint = Voie == INDEX_NONE ? Foule->EntrerSurVoie(C->GetActorLocation(), Voie, IndexPoint, Sens, Point)
		: Foule->PointSuivant(Voie, IndexPoint, Sens, Point);
	if (!bPoint && !Foule->PointAuHasard(C->GetActorLocation(), 3000.f, Point))
	{
		return;
	}
	(void)F;
	AllerVers(Point, IaArriveeCm);
}

void AHotPointCivilIA::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Resultat)
{
	Super::OnMoveCompleted(RequestID, Resultat);
	if (Resultat.HasFlag(FPathFollowingResultFlags::NewRequest))
	{
		return;   // remplacée par une nouvelle demande (PathFollowingComponent.cpp l.385-389) : la nouvelle marche continue
	}
	bEnMarche = false;
	if (Resultat.IsSuccess())
	{
		EchecsChemin = 0;
	}
	AHotPointCivil* C = Civil();
	if (!C)
	{
		return;
	}
	switch (Mode)
	{
	case EHotPointModeCivil::Promenade:
		break;   // le prochain pas du cerveau repart
	case EHotPointModeCivil::VersScene:
		if (FVector::Dist2D(C->GetActorLocation(), PlaceScene) > 150.f)
		{
			// pas arrivé (chemin coupé) : la place est rendue, il reprend sa promenade
			if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
			{
				Foule->LibererScene(Scene, C);
			}
			Scene = INDEX_NONE;
			Mode = EHotPointModeCivil::Promenade;
			break;
		}
		// arrivé à sa place : il s'y met (dos au banc, face à la route), immobile, et commence la scène
		C->SetActorLocationAndRotation(FVector(PlaceScene.X, PlaceScene.Y, C->GetActorLocation().Z), FRotator(0.f, LacetScene, 0.f));
		{
			const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
			const bool bBanc = GroupeScene == TEXT("BANC");
			const double Duree = bBanc ? Tirage.FRandRange(F.banc_min_s, F.banc_max_s) : Tirage.FRandRange(F.abribus_min_s, F.abribus_max_s);
			const int32 Garde = Scene;
			Scene = INDEX_NONE;   // Changer ne la libère pas : on la garde pour l'activité
			Changer(EHotPointModeCivil::Activite, EHotPointEtatCivil::Activite, GroupeScene, Duree);
			Scene = Garde;
			// assis ou posté : immobile (après Changer, qui remet la marche)
			C->GetCharacterMovement()->DisableMovement();
		}
		break;
	case EHotPointModeCivil::VersDistributeur:
		if (!Distributeur.IsValid() || FVector::Dist2D(C->GetActorLocation(), PlaceDistributeur) > 120.f)
		{
			Promener();   // place prise ou chemin coupé : il passe son chemin
			break;
		}
		// devant l'écran : 10 s de retrait (Data/Distributeurs.csv, civil_retrait_s), tourné vers la machine
		C->SetActorRotation(FRotator(0.f, LacetDistributeur, 0.f));
		{
			UHotPointDistributeurs* Distributeurs = UHotPointDistributeurs::Get(this);
			const float Duree = Distributeurs ? FMath::Max(1.f, Distributeurs->GetRegles().civil_retrait_s) : 10.f;
			Changer(EHotPointModeCivil::Distributeur, EHotPointEtatCivil::Activite, TEXT("DISTRIBUTEUR"), Duree);
		}
		break;
	default:
		break;
	}
}

void AHotPointCivilIA::CommencerActivite(FName Groupe, float DureeS)
{
	if (Mode == EHotPointModeCivil::Mort)
	{
		return;
	}
	StopMovement();
	Changer(EHotPointModeCivil::Activite, EHotPointEtatCivil::Activite, Groupe, DureeS);
}

void AHotPointCivilIA::CommencerDiscussion(AHotPointCivil* Autre, float DureeS, int32 Graine)
{
	AHotPointCivil* C = Civil();
	if (!C || !Autre || Mode == EHotPointModeCivil::Mort)
	{
		return;
	}
	StopMovement();
	const FVector Vers = (Autre->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
	if (!Vers.IsNearlyZero())
	{
		C->SetActorRotation(Vers.Rotation());
	}
	Changer(EHotPointModeCivil::Discussion, EHotPointEtatCivil::Activite, TEXT("PARLER"), DureeS);
	if (Graine >= 0)
	{
		// les deux jouent le même salut (même graine, même heure du serveur) : une poignée de main se fait à deux
		C->ServeurDefinirGeste(EHotPointEtatCivil::Activite, TEXT("PARLER"), false, Graine);
	}
}

void AHotPointCivilIA::DefinirPoste(const FVector& Ou, float LacetDeg, FName Repos)
{
	AHotPointCivil* C = Civil();
	Poste = Ou;
	LacetPoste = LacetDeg;
	GroupeRepos = Repos.IsNone() ? FName(TEXT("POSTE")) : Repos;
	if (C)
	{
		StopMovement();
		const FVector Place = Ou + FVector(0.f, 0.f, C->GetDefaultHalfHeight() + 2.f);
		if (FVector::Dist(C->GetActorLocation(), Place) > 30.f)
		{
			C->SetActorLocation(Place, false, nullptr, ETeleportType::TeleportPhysics);
		}
		C->SetActorRotation(FRotator(0.f, LacetDeg, 0.f));
		C->ServeurDefinirVitesse(0.f);
	}
	Changer(EHotPointModeCivil::Poste, EHotPointEtatCivil::Poste, GroupeRepos, 0.0);
}

void AHotPointCivilIA::DevenirClient(float DureeS)
{
	StopMovement();
	Changer(EHotPointModeCivil::Client, EHotPointEtatCivil::Activite, TEXT("CLIENT"), DureeS);
}


// ------------------------------------------------------------------------------------------------ réactions

void AHotPointCivilIA::Entendre(const FVector& Lieu, AActor* Auteur, bool bTir, bool bVictime)
{
	AHotPointCivil* C = Civil();
	if (!C || Mode == EHotPointModeCivil::Mort || Mode == EHotPointModeCivil::Touche || Mode == EHotPointModeCivil::Riposte)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	if (Mode == EHotPointModeCivil::Menace)
	{
		// braqué : un coup de feu (même en l'air) rompt la menace : il fuit et appelle (GAME_DESIGN §4)
		if (!bTir)
		{
			return;
		}
		Menaceur.Reset();
		MenaceS = 0.f;
		bBraquageDeclare = false;
		PhaseDonner = 0;
		DernierDanger = Lieu;
		DernierAuteur = Auteur;
		Fuir(Lieu, F.peur_s, true, true);
		return;
	}
	if (Mode == EHotPointModeCivil::Couche && OrdreBandit.IsValid() && !bVictime)
	{
		return;   // couché sur ordre : il ne bouge pas tant que le bandit est là
	}
	DernierDanger = Lieu;
	DernierAuteur = Auteur;
	if (bVictime)
	{
		// volé : parfois il riposte (GAME_DESIGN §6 ; 15 % se défendent, JP-StreetRobbery), sinon il s'éloigne tout de suite, puis appelle
		FHotPointLigneCivilPnj Ligne;
		const bool bLigne = HotPointPnjTables::Civil(C->GetTypeCivil(), Ligne);
		const float Courage = bLigne ? FMath::Max(0.f, Ligne.riposte) : 1.f;
		const bool bAge = bLigne && Ligne.allure == TEXT("AGE");
		const float R = Tirage.FRand();
		if (Auteur && !IaEstPolicier(Auteur) && !bAge && R < F.riposte_tir_part * Courage)
		{
			Riposter(Auteur, true);
			return;
		}
		if (Auteur && !IaEstPolicier(Auteur) && FVector::Dist2D(Auteur->GetActorLocation(), C->GetActorLocation()) <= F.riposte_frappe_portee_m * 100.f + 60.f
			&& R < (F.riposte_tir_part + F.riposte_frappe_part) * Courage)
		{
			Riposter(Auteur, false);
			return;
		}
		Fuir(Auteur ? Auteur->GetActorLocation() : Lieu, F.peur_s, true);
		return;
	}
	if (Mode == EHotPointModeCivil::Distributeur && bTir)
	{
		// en plein retrait, un coup de feu : il abandonne et fuit (T06d D10)
		Fuir(Lieu, F.peur_s, true, FVector::Dist2D(C->GetActorLocation(), Lieu) < IaTirProcheM * 100.f);
		return;
	}
	// déjà à l'abri ou couché : un nouveau coup de feu prolonge (Watch Dogs 2 : la peur retombe à son rythme)
	if (Mode == EHotPointModeCivil::Cache || Mode == EHotPointModeCivil::Couche)
	{
		if (!bEnFin)
		{
			FinModeS = FMath::Max(FinModeS, Maintenant() + Tirage.FRandRange(F.cache_min_s, F.cache_max_s));
		}
		return;
	}
	if (Mode == EHotPointModeCivil::Fuite)
	{
		FinModeS = FMath::Max(FinModeS, Maintenant() + F.peur_s);
		return;
	}
	if (ReactionS > 0.0)
	{
		return;   // une réaction est déjà prévue
	}
	ReactionS = Maintenant() + Tirage.FRandRange(F.delai_min_s, F.delai_max_s);
	ReactionLieu = Lieu;
	ReactionAuteur = Auteur;
	bReactionTir = bTir;
	bReactionContagion = false;
}

void AHotPointCivilIA::Contagion(const FVector& Lieu, AActor* Auteur)
{
	if (EstEnAlerte() || ReactionS > 0.0 || Mode == EHotPointModeCivil::Poste)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	if (Tirage.FRand() > F.part_contagion)
	{
		return;
	}
	ReactionS = Maintenant() + Tirage.FRandRange(F.delai_min_s, F.delai_max_s) + 0.3;
	ReactionLieu = Lieu;
	ReactionAuteur = Auteur;
	bReactionTir = false;
	bReactionContagion = true;
}

void AHotPointCivilIA::Reagir()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	if (!C || EstEnAlerte())
	{
		ReactionS = 0.0;
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const FVector Lieu = ReactionLieu;
	AActor* Auteur = ReactionAuteur.Get();
	const bool bContagion = bReactionContagion;
	ReactionS = 0.0;
	DernierDanger = Lieu;
	DernierAuteur = Auteur;

	// commerçant : il reste derrière son comptoir et s'y cache
	if (Mode == EHotPointModeCivil::Poste)
	{
		Changer(EHotPointModeCivil::Cache, EHotPointEtatCivil::Cache, TEXT("CACHE"), Tirage.FRandRange(F.cache_min_s, F.cache_max_s));
		ModeApresFin = EHotPointModeCivil::Poste;
		return;
	}
	if (bContagion)
	{
		// il n'a rien vu : il suit la panique sans appeler
		Fuir(Lieu, F.peur_s, false);
		return;
	}
	const bool bTirProche = bReactionTir && FVector::Dist2D(C->GetActorLocation(), Lieu) < IaTirProcheM * 100.f;
	// le tirage des réactions (Foule.csv) ; tout près, plus de cachés et de couchés ; loin, plus de fuites
	const float Distance = FVector::Dist2D(C->GetActorLocation(), Lieu) / 100.f;
	float Fuite = F.part_fuite, Cache = F.part_cache, Couche = F.part_couche, Appel = F.part_appel, Curieux = F.part_curieux;
	if (Distance < 15.f)
	{
		Curieux = 0.f;
		Appel *= 0.5f;
	}
	else if (Distance > 40.f)
	{
		Cache *= 0.5f;
		Couche *= 0.5f;
	}
	// témoin direct : il fuit, se cache ou se couche, puis appelle s'il a un téléphone (GAME_DESIGN §6 : « s'alarme, fuit, puis appelle »)
	float R = Tirage.FRandRange(0.f, Fuite + Cache + Couche + Appel + Curieux);
	if ((R -= Fuite) <= 0.f)
	{
		Fuir(Lieu, F.peur_s, true, bTirProche);
	}
	else if ((R -= Cache) <= 0.f)
	{
		StopMovement();
		Changer(EHotPointModeCivil::Cache, EHotPointEtatCivil::Cache, TEXT("CACHE"), Tirage.FRandRange(F.cache_min_s, F.cache_max_s));
		ModeApresFin = EHotPointModeCivil::Fuite;
		bAppelerApres = true;
	}
	else if ((R -= Couche) <= 0.f)
	{
		StopMovement();
		Changer(EHotPointModeCivil::Couche, EHotPointEtatCivil::Couche, TEXT("COUCHE"), Tirage.FRandRange(F.cache_min_s, F.cache_max_s));
		ModeApresFin = EHotPointModeCivil::Fuite;
		bAppelerApres = true;
	}
	else if ((R -= Appel) <= 0.f)
	{
		Appeler();
	}
	else
	{
		this->Curieux(Lieu, Tirage.FRandRange(F.curieux_min_s, F.curieux_max_s));
	}
	if (Foule && (Mode == EHotPointModeCivil::Fuite || Mode == EHotPointModeCivil::Cache || Mode == EHotPointModeCivil::Couche))
	{
		Foule->Contagion(C, Lieu, Auteur);
	}
}

void AHotPointCivilIA::Fuir(const FVector& Danger, double DureeS, bool bAppelerEnsuite, bool bAccroupi)
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	if (!C || !Foule)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	FVector Direction = (C->GetActorLocation() - Danger).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = FRotator(0.f, Tirage.FRandRange(0.f, 360.f), 0.f).Vector();
	}
	FVector Loin;
	if (!Foule->PointLoin(C->GetActorLocation(), Direction, F.fuite_distance_m * 100.f, Loin))
	{
		Loin = C->GetActorLocation() + Direction * F.fuite_distance_m * 100.f;
	}
	// un tir tout près : les premières secondes, il se faufile accroupi (sa course de fuite ensuite)
	const bool bBas = bAccroupi && HotPointPnjTables::Groupe(IaGroupeAccroupi) != nullptr;
	Changer(EHotPointModeCivil::Fuite, EHotPointEtatCivil::Fuite, bBas ? IaGroupeAccroupi : NAME_None, DureeS);
	AccroupiJusquaS = bBas ? Maintenant() + IaAccroupiS : 0.0;
	bAppelerApres = bAppelerEnsuite;
	Voie = INDEX_NONE;
	C->ServeurDefinirVitesse(C->GetVitesseFuite() * (bBas ? IaAccroupiVitesse : 1.f));
	AllerVers(Loin, IaArriveeCm);
}

void AHotPointCivilIA::Appeler()
{
	AHotPointCivil* C = Civil();
	if (!C)
	{
		return;
	}
	bAppelerApres = false;
	// tant que l'homme armé est là, il n'appelle pas : il fuit encore (GAME_DESIGN §6, GDD 11 §2.2)
	AActor* Auteur = DernierAuteur.Get();
	if (Auteur && !IaEstPolicier(Auteur) && IaArmeAFeu(Auteur)
		&& FVector::Dist2D(Auteur->GetActorLocation(), C->GetActorLocation()) <= HotPointPnjTables::Foule().a_terre_bandit_m * 100.f)
	{
		DernierDanger = Auteur->GetActorLocation();
		Fuir(DernierDanger, HotPointPisteDonnees::Reglage(TEXT("arme_fuite_s"), 10.f), true);
		return;
	}
	if (!C->PeutAppeler())
	{
		// sans téléphone, il n'appelle pas (GAME_DESIGN §6) : il reprend sa route, méfiant
		MefianceJusquaS = Maintenant() + HotPointPnjTables::Foule().mefiance_s;
		Promener();
		return;
	}
	StopMovement();
	// T26 : un voleur connu est reconnu plus vite
	const HotPointCarriereTables::FPalierNotoriete* Connu = UHotPointCarriere::PalierDe(DernierAuteur.Get());
	Changer(EHotPointModeCivil::Appel, EHotPointEtatCivil::Appel, TEXT("APPEL"), FMath::Max(3.f, HotPointPnjTables::Foule().appel_s + (Connu ? Connu->TemoinS : 0.f)));
}

void AHotPointCivilIA::Curieux(const FVector& Lieu, double DureeS)
{
	AHotPointCivil* C = Civil();
	if (!C)
	{
		return;
	}
	// curieux : il regarde et filme, à distance (Watch Dogs 2) ; la piste lit l'état Curieux
	StopMovement();
	const FVector Vers = (Lieu - C->GetActorLocation()).GetSafeNormal2D();
	if (!Vers.IsNearlyZero())
	{
		C->SetActorRotation(Vers.Rotation());
	}
	Changer(EHotPointModeCivil::Curieux, EHotPointEtatCivil::Curieux, TEXT("CURIEUX"), DureeS);
}

void AHotPointCivilIA::ReagirPourEssai(EHotPointModeCivil Reaction, const FVector& Lieu, float DureeS)
{
	AHotPointCivil* C = Civil();
	if (!C)
	{
		return;
	}
	ReactionS = 0.0;
	DernierDanger = Lieu;
	switch (Reaction)
	{
	case EHotPointModeCivil::Cache:
	case EHotPointModeCivil::Couche:
		StopMovement();
		Changer(Reaction, Reaction == EHotPointModeCivil::Cache ? EHotPointEtatCivil::Cache : EHotPointEtatCivil::Couche,
			Reaction == EHotPointModeCivil::Cache ? FName(TEXT("CACHE")) : FName(TEXT("COUCHE")), DureeS);
		ModeApresFin = EHotPointModeCivil::Fuite;
		bAppelerApres = true;
		break;
	case EHotPointModeCivil::Appel:
		Appeler();
		if (Mode == EHotPointModeCivil::Appel)
		{
			FinModeS = Maintenant() + DureeS;
		}
		break;
	case EHotPointModeCivil::Curieux:
		Curieux(Lieu, DureeS);
		break;
	default:
		Fuir(Lieu, DureeS, true);
		break;
	}
}

void AHotPointCivilIA::SurTouche(AActor* Auteur, float Degats, bool bBalle)
{
	AHotPointCivil* C = Civil();
	if (!C || Mode == EHotPointModeCivil::Mort)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	StopMovement();
	DernierAuteur = Auteur;
	DernierDanger = Auteur ? Auteur->GetActorLocation() : C->GetActorLocation();
	Menaceur.Reset();
	// à terre (geste de S5), puis relevé (TM2, décision du 08/11 ; repère : les piétons de GTA V)
	Changer(EHotPointModeCivil::Touche, EHotPointEtatCivil::Activite, NAME_None,
		bBalle ? HotPointSens::Reglage(TEXT("civil_blesse_balle_s"), 20.f) : Tirage.FRandRange(F.a_terre_min_s, F.a_terre_max_s)); // T37 : une balle, il attend de l'aide
	if (UHotPointBlessure* B = C->GetBlessure())
	{
		B->ServeurPnjATerre(Auteur);
	}
	(void)Degats;
}

void AHotPointCivilIA::SurMort()
{
	StopMovement();
	if (Distributeur.IsValid())
	{
		if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
		{
			Foule->LibererDistributeur(Distributeur.Get(), Civil());
		}
		Distributeur.Reset();
	}
	if (Scene != INDEX_NONE)
	{
		if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
		{
			Foule->LibererScene(Scene, Civil());
		}
		Scene = INDEX_NONE;
	}
	Mode = EHotPointModeCivil::Mort;
	ReactionS = 0.0;
	SetActorTickEnabled(false);
}

// ------------------------------------------------------------------------------------------------ le pas du cerveau

void AHotPointCivilIA::ApresMode()
{
	AHotPointCivil* C = Civil();
	if (!C)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const EHotPointModeCivil Suite = ModeApresFin;
	ModeApresFin = EHotPointModeCivil::Promenade;
	bEnFin = false;
	switch (Suite)
	{
	case EHotPointModeCivil::Poste:
		DefinirPoste(Poste, LacetPoste, GroupeRepos);
		break;
	case EHotPointModeCivil::Fuite:
		Fuir(DernierDanger, F.peur_s * 0.5f, bAppelerApres);
		break;
	case EHotPointModeCivil::Appel:
		Appeler();
		break;
	case EHotPointModeCivil::Sortie:
	{
		// le client sort du commerce jusqu'au trottoir le plus proche, puis redevient un passant
		Changer(EHotPointModeCivil::Sortie, EHotPointEtatCivil::Marche, NAME_None, 0.0);
		C->ServeurDefinirVitesse(C->GetVitesseMarche());
		Voie = INDEX_NONE;
		FVector Trottoir;
		UHotPointFoule* Foule = UHotPointFoule::Get(this);
		if (Foule && Foule->EntrerSurVoie(C->GetActorLocation(), Voie, IndexPoint, Sens, Trottoir))
		{
			AllerVers(Trottoir, IaArriveeCm);
		}
		else
		{
			Promener();
		}
		break;
	}
	default:
		MefianceJusquaS = FMath::Max(MefianceJusquaS, Maintenant());
		Promener();
		break;
	}
}

void AHotPointCivilIA::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const double DebutCout = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { UHotPointFoule::CoutServeurS += FPlatformTime::Seconds() - DebutCout; };
	AHotPointCivil* C = Civil();
	if (!C || !HasAuthority() || Mode == EHotPointModeCivil::Mort)
	{
		return;
	}
	const double T = Maintenant();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();

	// la blessure (S5) fige le corps : à terre, en train de se relever
	if (UHotPointBlessure* B = C->GetBlessure())
	{
		if (B->EstMort())
		{
			SurMort();
			return;
		}
		if (B->EstATerre() || B->EstEnRelevement())
		{
			if (Mode == EHotPointModeCivil::Touche && FinModeS > 0.0 && T >= FinModeS && B->EstATerre())
			{
				B->ServeurPnjRelever();
				FinModeS = 0.0;
			}
			return;
		}
		if (Mode == EHotPointModeCivil::Touche)
		{
			// relevé : il fuit son agresseur, puis appelle
			Fuir(DernierAuteur.IsValid() ? DernierAuteur->GetActorLocation() : DernierDanger, F.peur_s, true);
			return;
		}
	}

	if (Mode == EHotPointModeCivil::Riposte)
	{
		SuivreRiposte();
		return;
	}
	if (Mode == EHotPointModeCivil::Couche && OrdreBandit.IsValid())
	{
		SuivreOrdreATerre();
	}
	VerifierMenace(DeltaTime);
	if (Mode == EHotPointModeCivil::Menace)
	{
		return;
	}
	if (ReactionS > 0.0 && T >= ReactionS)
	{
		Reagir();
	}
	VerifierBousculade();
	VerifierVoitures();
	VerifierCorps();
	VerifierArmeVue();
	if (Mode == EHotPointModeCivil::Poste)
	{
		VerifierCommerce();
	}
	if (Mode == EHotPointModeCivil::Distributeur)
	{
		VerifierDistributeur();
	}
	// la fuite accroupie (tir tout près) devient sa course de fuite
	if (Mode == EHotPointModeCivil::Fuite && AccroupiJusquaS > 0.0 && T >= AccroupiJusquaS)
	{
		AccroupiJusquaS = 0.0;
		GroupeEnCours = NAME_None;
		C->ServeurDefinirGeste(EHotPointEtatCivil::Fuite);
		C->ServeurDefinirVitesse(C->GetVitesseFuite());
	}
	// une place (banc, abribus, distributeur) qu'il n'arrive pas à atteindre : rendue, il reprend sa route
	if ((Mode == EHotPointModeCivil::VersScene || Mode == EHotPointModeCivil::VersDistributeur) && !bEnMarche && GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		Promener();
		return;
	}

	// fin du mode en cours
	if (FinModeS > 0.0 && T >= FinModeS)
	{
		if (bEnFin)
		{
			ApresMode();
			return;
		}
		switch (Mode)
		{
		case EHotPointModeCivil::Fuite:
			if (bAppelerApres)
			{
				Appeler();
			}
			else
			{
				MefianceJusquaS = T + F.mefiance_s;
				Promener();
			}
			return;
		case EHotPointModeCivil::Appel:
			if (UHotPointFoule* Foule = UHotPointFoule::Get(this))
			{
				// l'appel abouti : la piste (T04b) reçoit le témoin, l'auteur vu, le lieu et la source (TEMOIN, CORPS_TROUVE, VU_VIGILE)
				Foule->TemoinAppel(C, DernierAuteur.Get(), DernierDanger, SourceCourante.IsNone() ? SourceAppel : SourceCourante);
			}
			SourceCourante = NAME_None;
			ModeApresFin = EHotPointModeCivil::Fuite;
			bAppelerApres = false;
			ApresMode();
			return;
		case EHotPointModeCivil::Cache:
		case EHotPointModeCivil::Couche:
			FinirPuis(ModeApresFin == EHotPointModeCivil::Poste ? EHotPointModeCivil::Poste : EHotPointModeCivil::Fuite);
			return;
		case EHotPointModeCivil::Activite:
			FinirPuis(EHotPointModeCivil::Promenade);
			return;
		case EHotPointModeCivil::Client:
			FinirPuis(EHotPointModeCivil::Sortie);
			return;
		case EHotPointModeCivil::Distributeur:
		{
			// retrait fini (10 s) : sa carte est dans son portefeuille ; un bandit resté derrière lui tout le retrait a vu le code (T06d D8)
			C->ServeurNoterRetrait();
			if (UHotPointDistributeurs* Distributeurs = UHotPointDistributeurs::Get(this))
			{
				for (const TWeakObjectPtr<AActor>& Bandit : Derriere)
				{
					if (Bandit.IsValid())
					{
						Distributeurs->ServeurApprendreCode(Bandit.Get());
					}
				}
			}
			Derriere.Reset();
			Promener();
			return;
		}
		case EHotPointModeCivil::Riposte:
			Fuir(RiposteCible.IsValid() ? RiposteCible->GetActorLocation() : DernierDanger, F.peur_s, true);
			return;
		case EHotPointModeCivil::Poste:
			// fin d'un ENCAISSER ou d'un imposé : retour au repos du comptoir
			DefinirPoste(Poste, LacetPoste, GroupeRepos);
			return;
		case EHotPointModeCivil::Bouscule:
		case EHotPointModeCivil::Ecart:
		case EHotPointModeCivil::Discussion:
		case EHotPointModeCivil::Curieux:
			MefianceJusquaS = Mode == EHotPointModeCivil::Curieux ? T + F.mefiance_s : MefianceJusquaS;
			Promener();
			return;
		default:
			break;
		}
	}

	// la promenade : un pas de plus, ou une activité de temps en temps
	if (Mode == EHotPointModeCivil::Promenade || Mode == EHotPointModeCivil::Sortie)
	{
		if (Mode == EHotPointModeCivil::Promenade && T >= ProchaineActiviteS && T >= MefianceJusquaS)
		{
			ProchaineActiviteS = T + Tirage.FRandRange(F.activite_min_s, F.activite_max_s) / FMath::Max(0.05f, F.part_activite);
			UHotPointFoule* Foule = UHotPointFoule::Get(this);
			FName GroupeTrouve;
			float LacetTrouve = 0.f;
			FVector PlaceTrouvee = FVector::ZeroVector;
			(void)GroupeTrouve;
			(void)LacetTrouve;
			(void)PlaceTrouvee;
			if (Tirage.FRand() < F.scene_part && ChercherScene())
			{
				return;
			}
			// une activité sur le trottoir, selon qui il est (rôle TOURISTE : il photographie) et où il est (une vitrine proche)
			FHotPointLigneCivilPnj Ligne;
			const bool bTouriste = HotPointPnjTables::Civil(C->GetTypeCivil(), Ligne) && HotPointPnjTables::ARole(Ligne, TEXT("TOURISTE"));
			FVector Vitrine;
			const bool bVitrine = Foule && Foule->CommerceProche(C->GetActorLocation(), F.vitrine_rayon_m * 100.f, Vitrine);
			const FName Choix[] = { TEXT("TELEPHONE"), TEXT("PAUSE"), TEXT("FLANER"), TEXT("LACETS"), TEXT("ATTENTE"), TEXT("PHOTO"), TEXT("VITRINE") };
			const bool bTelephone = C->PeutAppeler();
			const bool bPhoto = bTelephone || Ligne.objets_portes.Contains(TEXT("appareil_photo"));
			const float Poids[] = { bTelephone ? F.poids_telephone : 0.f, F.poids_pause, F.poids_flaner, F.poids_lacets, F.poids_attente,
				bPhoto ? (bTouriste ? F.poids_photo_touriste : F.poids_photo) : 0.f, bVitrine ? F.poids_vitrine : 0.f };
			float Total = 0.f;
			for (const float P : Poids) { Total += FMath::Max(0.f, P); }
			float R = Tirage.FRandRange(0.f, Total);
			int32 Indice = 0;
			for (; Indice < static_cast<int32>(UE_ARRAY_COUNT(Choix)) - 1 && (Poids[Indice] <= 0.f || (R -= Poids[Indice]) > 0.f); ++Indice) {}
			if (Choix[Indice] == TEXT("VITRINE"))
			{
				const FVector Vers = (Vitrine - C->GetActorLocation()).GetSafeNormal2D();
				if (!Vers.IsNearlyZero())
				{
					C->SetActorRotation(Vers.Rotation());
				}
			}
			CommencerActivite(Choix[Indice], Tirage.FRandRange(F.activite_min_s, F.activite_max_s));
			return;
		}
		// un distributeur libre à quelques mètres : il s'y arrête retirer (T06d D10)
		if (Mode == EHotPointModeCivil::Promenade && T >= ProchainDistributeurS && T >= MefianceJusquaS)
		{
			ProchainDistributeurS = T + 1.0;
			UHotPointFoule* Foule = UHotPointFoule::Get(this);
			AActor* Machine = nullptr;
			if (Foule && C->APortefeuille() && (Machine = Foule->ReserverDistributeur(C, PlaceDistributeur, LacetDistributeur)) != nullptr)
			{
				StopMovement();
				Distributeur = Machine;
				Derriere.Reset();
				Mode = EHotPointModeCivil::VersDistributeur;
				AllerVers(PlaceDistributeur, 30.f);
				return;
			}
		}
		if (!bEnMarche && GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			Promener();
		}
	}
	else if (Mode == EHotPointModeCivil::Fuite && !bEnMarche && GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		// arrivé loin du danger avant la fin de sa peur : il continue de s'éloigner
		Fuir(DernierDanger, FMath::Max(1.0, FinModeS - T), bAppelerApres);
	}
}

// ------------------------------------------------------------------------------------------------ menace, bousculade, voitures

void AHotPointCivilIA::VerifierMenace(float DeltaS)
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	// qui fuit (un tir vient de rompre une menace, une panique) ne s'arrête pas pour lever les mains (GTA V) ; couché sur ordre non plus
	if (!C || !Foule || Mode == EHotPointModeCivil::Touche || Mode == EHotPointModeCivil::Riposte || Mode == EHotPointModeCivil::Fuite
		|| (Mode == EHotPointModeCivil::Couche && OrdreBandit.IsValid() && bCoucheSurOrdre))
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const FVector Poitrine = C->GetActorLocation() + FVector(0.f, 0.f, 30.f);
	AActor* Vise = nullptr;
	for (const TWeakObjectPtr<APawn>& Faible : Foule->Joueurs())
	{
		APawn* Pion = Faible.Get();
		if (!Pion || FVector::Dist(Pion->GetActorLocation(), Poitrine) > F.menace_m * 100.f + 100.f)
		{
			continue;
		}
		// le joueur actuel a presque toujours une arme en main : il menace quand il vise
		if (!HotPointActeur::EnJoue(Pion))
		{
			continue;
		}
		// arme braquée sur lui : le rayon de visée du serveur (Pawn.cpp l.1005-1015, GetBaseAimRotation) passe près de sa poitrine
		const FVector Yeux = Pion->GetPawnViewLocation();
		const FVector Direction = Pion->GetBaseAimRotation().Vector();
		const double Avant = FVector::DotProduct(Poitrine - Yeux, Direction);
		if (Avant <= 0.0 || Avant > F.menace_m * 100.f)
		{
			continue;
		}
		if (FVector::Dist(Poitrine, Yeux + Direction * Avant) > F.visee_tolerance_cm)
		{
			continue;
		}
		FHitResult Touche;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointCivilMenace), false, Pion);
		Params.AddIgnoredActor(C);
		if (GetWorld()->LineTraceSingleByChannel(Touche, Yeux, Poitrine, ECC_Visibility, Params))
		{
			continue;   // un mur entre eux
		}
		Vise = Pion;
		break;
	}

	if (Vise)
	{
		NonViseS = 0.f;
		if (Mode != EHotPointModeCivil::Menace)
		{
			if (Mode == EHotPointModeCivil::Mort)
			{
				return;
			}
			StopMovement();
			ReactionS = 0.0;
			OrdreBandit.Reset();
			Menaceur = Vise;
			MenaceS = 0.f;
			bADonne = false;
			PhaseDonner = 0;
			ModeApresFin = Mode == EHotPointModeCivil::Poste ? EHotPointModeCivil::Poste : EHotPointModeCivil::Fuite;
			Changer(EHotPointModeCivil::Menace, EHotPointEtatCivil::MainsLevees, TEXT("MAINS_LEVEES"), 0.0);
			// braquer un civil : violence (Data/ChaleurActes.csv, BRAQUAGE_CIVIL 10), une fois par menace ; un policier qui vise : rien
			if (!bBraquageDeclare && !IaEstPolicier(Vise))
			{
				bBraquageDeclare = true;
				HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Vise, C, C->GetActorLocation(), TEXT("BRAQUAGE_CIVIL"));
			}
		}
		Menaceur = Vise;
		const FVector Vers = (Vise->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
		if (!Vers.IsNearlyZero() && Mode != EHotPointModeCivil::Poste)
		{
			C->SetActorRotation(Vers.Rotation());
		}
		MenaceS += DeltaS;
		// 6 s braqué : il donne son portefeuille et dit son code (T06d D8 ; une seule fois par civil), son sac à main (S6 : OnCivilCede) ;
		// il n'a plus rien : il garde les mains levées
		if (!bADonne && MenaceS >= F.menace_s && !IaEstPolicier(Vise))
		{
			bADonne = true;
			const bool bPortefeuille = C->ServeurDonnerPortefeuille(Vise);
			if (bPortefeuille || C->PorteSacAMain())
			{
				PhaseDonner = 1;
				C->ServeurDefinirGeste(EHotPointEtatCivil::Donner, TEXT("DONNER"));
				FinModeS = Maintenant() + DureeGroupe(TEXT("DONNER"), false);
			}
			Foule->CivilCede(C, Vise);
		}
		else if (PhaseDonner == 1 && FinModeS > 0.0 && Maintenant() >= FinModeS)
		{
			// il a tendu : il ramène les bras (fin du geste de donner)...
			PhaseDonner = 2;
			C->ServeurDefinirGeste(EHotPointEtatCivil::Donner, TEXT("DONNER"), true);
			FinModeS = Maintenant() + FMath::Max(0.2, DureeGroupe(TEXT("DONNER"), true));
		}
		else if (PhaseDonner == 2 && FinModeS > 0.0 && Maintenant() >= FinModeS)
		{
			// ... puis garde les mains en l'air, sans les relever une seconde fois
			PhaseDonner = 3;
			FinModeS = 0.0;
			GroupeEnCours = TEXT("MAINS_LEVEES_SUITE");
			C->ServeurDefinirGeste(EHotPointEtatCivil::MainsLevees, GroupeEnCours);
		}
		return;
	}
	if (Mode != EHotPointModeCivil::Menace)
	{
		return;
	}
	NonViseS += DeltaS;
	if (NonViseS < F.apres_menace_s)
	{
		return;
	}
	// l'arme baissée (ou le bandit parti) depuis 3 s : mains baissées, puis il fuit et appelle (un policier : il repart)
	AActor* Ancien = Menaceur.Get();
	DernierAuteur = Ancien;
	DernierDanger = Ancien ? Ancien->GetActorLocation() : C->GetActorLocation();
	const bool bPolicier = IaEstPolicier(Ancien);
	Menaceur.Reset();
	MenaceS = 0.f;
	bAppelerApres = !bPolicier;
	bBraquageDeclare = false;
	GroupeEnCours = PhaseDonner >= 3 ? FName(TEXT("MAINS_LEVEES_SUITE")) : FName(TEXT("MAINS_LEVEES"));
	PhaseDonner = 0;
	FinirPuis(ModeApresFin == EHotPointModeCivil::Poste ? EHotPointModeCivil::Poste : (bPolicier ? EHotPointModeCivil::Promenade : EHotPointModeCivil::Fuite));
	if (Mode == EHotPointModeCivil::Menace)
	{
		Mode = ModeApresFin == EHotPointModeCivil::Poste ? EHotPointModeCivil::Poste : EHotPointModeCivil::Activite;
	}
}

void AHotPointCivilIA::VerifierBousculade()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	const double T = Maintenant();
	if (!C || !Foule || T < ProchaineBousculadeS
		|| !(Mode == EHotPointModeCivil::Promenade || Mode == EHotPointModeCivil::Activite || Mode == EHotPointModeCivil::Discussion || Mode == EHotPointModeCivil::Curieux)
		|| Scene != INDEX_NONE)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	for (const TWeakObjectPtr<APawn>& Faible : Foule->Joueurs())
	{
		const ACharacter* Pion = Cast<ACharacter>(Faible.Get());
		if (!Pion)
		{
			continue;
		}
		const FVector Vitesse = Pion->GetVelocity();
		const FVector Ecart = C->GetActorLocation() - Pion->GetActorLocation();
		if (Vitesse.Size2D() < F.bouscule_vitesse_cms || FVector::DotProduct(Vitesse.GetSafeNormal2D(), Ecart.GetSafeNormal2D()) < 0.3f)
		{
			continue;
		}
		// le cerveau ne regarde que 5 fois par seconde, et le coureur s'arrête net contre la capsule : on anticipe
		// le point le plus proche de sa course dans les 0,3 s qui viennent (une fenêtre plus longue que 0,2 s : jamais manquée)
		const FVector2D Relatif(Ecart);
		const FVector2D Relative(Vitesse - C->GetVelocity());
		const double V2 = Relative.SizeSquared();
		const double Contact = V2 > 1.0 ? FMath::Clamp(FVector2D::DotProduct(Relatif, Relative) / V2, 0.0, IaBousculadeAnticipationS) : 0.0;
		if ((Relatif - Relative * Contact).Size() > F.bouscule_rayon_cm + 2.f * 34.f)
		{
			continue;
		}
		// d'où vient le coup, vu par le civil : de face, de dos, de gauche, de droite
		const FVector Venue = (-Ecart).GetSafeNormal2D();
		const float Face = FVector::DotProduct(Venue, C->GetActorForwardVector());
		const float Droite = FVector::DotProduct(Venue, C->GetActorRightVector());
		const TCHAR* Groupe = FMath::Abs(Face) >= FMath::Abs(Droite) ? (Face > 0.f ? TEXT("BOUSCULE_F") : TEXT("BOUSCULE_B"))
			: (Droite > 0.f ? TEXT("BOUSCULE_R") : TEXT("BOUSCULE_L"));
		StopMovement();
		ProchaineBousculadeS = T + F.bouscule_repos_s;
		Changer(EHotPointModeCivil::Bouscule, EHotPointEtatCivil::Bouscule, Groupe, FMath::Max(0.8, DureeGroupe(Groupe, false)));
		return;
	}
}

void AHotPointCivilIA::VerifierVoitures()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	if (!C || !Foule || EstEnAlerte() || Mode == EHotPointModeCivil::Ecart || Mode == EHotPointModeCivil::Poste || Mode == EHotPointModeCivil::Client)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	for (const TWeakObjectPtr<APawn>& Faible : Foule->Voitures())
	{
		const APawn* Voiture = Faible.Get();
		if (!Voiture || Voiture->IsA<ACharacter>())
		{
			continue;   // un joueur à pied : la bousculade
		}
		const FVector V = Voiture->GetVelocity();
		const float Vitesse = V.Size2D();
		const FVector Rel = C->GetActorLocation() - Voiture->GetActorLocation();
		if (FMath::Abs(Rel.Z) > 250.f || Vitesse < F.voiture_vitesse_cms || Rel.Size2D() > F.voiture_ecart_m * 100.f)
		{
			continue;
		}
		const float Temps = FVector::DotProduct(FVector(Rel.X, Rel.Y, 0.f), FVector(V.X, V.Y, 0.f)) / FMath::Square(Vitesse);
		if (Temps <= 0.f || Temps > F.voiture_delai_s)
		{
			continue;
		}
		const FVector Passage = FVector(Rel.X, Rel.Y, 0.f) - FVector(V.X, V.Y, 0.f) * Temps;
		if (Passage.Size2D() > F.voiture_passage_cm)
		{
			continue;
		}
		// s'écarter de la trajectoire (perpendiculaire, du côté où il est déjà)
		FVector Sortie = FVector::CrossProduct(FVector(V.X, V.Y, 0.f).GetSafeNormal(), FVector::UpVector);
		if (FVector::DotProduct(Sortie, Passage) < 0.f)
		{
			Sortie = -Sortie;
		}
		if (Rel.Size2D() < F.voiture_fuite_cm)
		{
			Fuir(Voiture->GetActorLocation(), 2.0, false);
			return;
		}
		// le temps le permet : un petit pas (0,6 m) ; sinon le grand (1 m) ; la sortie dans son dos : un pas en arrière
		const float DemiLargeur = static_cast<float>(Voiture->CalculateComponentsBoundingBoxInLocalSpace(true).GetExtent().Y) + 34.f + F.voiture_marge_cm;
		const bool bCourt = Temps > F.voiture_ecart_court_s && Passage.Size2D() + IaEcartCourtCm > DemiLargeur;
		const float Pas = bCourt ? IaEcartCourtCm : IaEcartCm;
		const float Avant = FVector::DotProduct(Sortie, C->GetActorForwardVector());
		float Droite = FVector::DotProduct(Sortie, C->GetActorRightVector());
		const TCHAR* Groupe = nullptr;
		if (bCourt && Avant < -0.7f)
		{
			Groupe = TEXT("ECART_AR");
		}
		else
		{
			if (FMath::Abs(Droite) < 0.5f)
			{
				// la sortie est devant ou derrière lui : il se tourne pour faire un pas sur sa droite (les pas de côté du pack)
				C->SetActorRotation((Sortie.Rotation() + FRotator(0.f, -90.f, 0.f)).GetNormalized());
				Droite = 1.f;
			}
			Groupe = Droite >= 0.f ? (bCourt ? TEXT("ECART_D") : TEXT("ECART_D_LOIN")) : (bCourt ? TEXT("ECART_G") : TEXT("ECART_G_LOIN"));
		}
		const double Duree = FMath::Max(0.6, DureeGroupe(Groupe, false));
		StopMovement();
		Changer(EHotPointModeCivil::Ecart, EHotPointEtatCivil::Ecart, Groupe, Duree);
		// le geste est joué sur place : c'est le serveur qui déplace la capsule de la longueur du pas, pendant le geste
		C->ServeurDefinirVitesse(Pas / Duree * 1.2f);
		MoveToLocation(C->GetActorLocation() + Sortie * Pas, 10.f, false, false, false, true, nullptr, true);
		return;
	}
}

void AHotPointCivilIA::VerifierCommerce()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	const double T = Maintenant();
	if (!C || !Foule || bEnFin || T < ProchainSalutS || GroupeEnCours != GroupeRepos)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	for (const TWeakObjectPtr<APawn>& Faible : Foule->Joueurs())
	{
		const APawn* Pion = Faible.Get();
		if (Pion && Pion->IsA<ACharacter>() && FVector::Dist(Pion->GetActorLocation(), C->GetActorLocation()) < F.salut_rayon_m * 100.f)
		{
			// un joueur entre ou passe : il le salue (le serveur de terrasse : ACCUEIL ; au comptoir : début d'ENCAISSER), puis reprend
			ProchainSalutS = T + F.salut_intervalle_s;
			const FName Salut = GroupeRepos == TEXT("SERVIR") ? FName(TEXT("ACCUEIL")) : FName(TEXT("ENCAISSER"));
			Changer(EHotPointModeCivil::Poste, EHotPointEtatCivil::Poste, Salut, DureeGroupe(Salut, false));
			return;
		}
	}
}

// ------------------------------------------------------------------------------------------------ scènes, ordre, riposte, corps, distributeur

bool AHotPointCivilIA::ChercherScene()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	if (!C || !Foule || EstEnAlerte())
	{
		return false;
	}
	FName GroupeTrouve;
	float LacetTrouve = 0.f;
	FVector PlaceTrouvee = FVector::ZeroVector;
	const int32 S = Foule->ReserverScene(C, C->GetActorLocation(), IaSceneRayonCm, PlaceTrouvee, LacetTrouve, GroupeTrouve);
	if (S == INDEX_NONE)
	{
		return false;
	}
	StopMovement();
	if (Mode != EHotPointModeCivil::Promenade)
	{
		Changer(EHotPointModeCivil::Promenade, EHotPointEtatCivil::Marche, NAME_None, 0.0);
	}
	Scene = S;
	PlaceScene = PlaceTrouvee;
	LacetScene = LacetTrouve;
	GroupeScene = GroupeTrouve;
	Mode = EHotPointModeCivil::VersScene;
	C->ServeurDefinirVitesse(C->GetVitesseMarche());
	AllerVers(PlaceScene, 40.f);
	return true;
}

void AHotPointCivilIA::VerifierArmeVue()
{
	AHotPointCivil* C = Civil();
	const UHotPointArmeSortie* Sorties = UHotPointArmeSortie::Get(this);
	const double T = Maintenant();
	// l'employé d'un commerce a sa propre règle (HotPointCommerce) ; qui est déjà en alerte aussi, et qui finit un geste (volé, il baisse les mains puis fuit)
	if (!C || !Sorties || T < ProchaineArmeS || bEnFin || EstEnAlerte() || Mode == EHotPointModeCivil::Poste || ReactionS > 0.0)
	{
		return;
	}
	ProchaineArmeS = T + 0.5;
	const FVector Yeux = C->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	const double Portee = HotPointPisteDonnees::Reglage(TEXT("arme_vue_m"), 15.f) * 100.0;
	APawn* Vu = nullptr;
	bool bPointee = false;
	for (const TWeakObjectPtr<APawn>& Faible : Sorties->Armes())
	{
		APawn* P = Faible.Get();
		const FVector Vers = P ? P->GetActorLocation() - Yeux : FVector::ZeroVector;
		// devant lui ou presque ; tout près, il le sent dans son dos. Le tracé (cher) seulement après ces deux tests
		if (!P || IaEstPolicier(P) || !IaArmeAFeu(P) || Vers.Size() > Portee || (Vers.Size2D() > 300.0 && FVector::DotProduct(Vers.GetSafeNormal2D(), C->GetActorForwardVector()) < -0.17))
		{
			continue;
		}
		FHitResult Touche;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointCivilArmeVue), false, C);
		Q.AddIgnoredActor(P);
		// murs, portes et voitures cachent l'arme ; les autres passants, non (une foule la cacherait à la moitié des gens)
		FCollisionObjectQueryParams Solides(ECC_WorldStatic);
		Solides.AddObjectTypesToQuery(ECC_WorldDynamic);
		Solides.AddObjectTypesToQuery(ECC_Vehicle);
		if (GetWorld()->LineTraceSingleByObjectType(Touche, Yeux, P->GetActorLocation() + FVector(0.f, 0.f, 30.f), Solides, Q))
		{
			continue;
		}
		Vu = P;
		bPointee = HotPointActeur::EnJoue(P);
		if (bPointee) { break; }
	}
	ArmeVueS = FMath::Max(0.f, ArmeVueS + (Vu ? 0.5f : -0.5f)); // un coup d'œil ailleurs ne lui fait pas tout oublier
	ArmePointeeS = bPointee ? ArmePointeeS + 0.5f : 0.f;
	// pointée : une seconde pour choisir sa victime, sinon elle fuirait avant d'être en joue (VerifierMenace) ; le temps « baissée » court toujours,
	// viser par à-coups ne calme donc personne
	if (!Vu || (bPointee ? ArmePointeeS < HotPointPisteDonnees::Reglage(TEXT("arme_pointee_s"), 1.f) : ArmeVueS < HotPointPisteDonnees::Reglage(TEXT("arme_baissee_s"), 3.f)))
	{
		return;
	}
	ArmeVueS = ArmePointeeS = 0.f;
	DernierAuteur = Vu;
	DernierDanger = Vu->GetActorLocation();
	UE_LOG(LogHotPoint, Verbose, TEXT("Civil %s : arme %s vue (%s)"), *C->GetName(), bPointee ? TEXT("pointée") : TEXT("baissée"), *Vu->GetName());
	const float Fuite = HotPointPisteDonnees::Reglage(TEXT("arme_part_fuite"), 0.4f);
	const float Couche = HotPointPisteDonnees::Reglage(TEXT("arme_part_couche"), 0.25f);
	const float Mains = HotPointPisteDonnees::Reglage(TEXT("arme_part_mains"), 0.25f);
	const float R = Tirage.FRand();
	if (R < Fuite)
	{
		Fuir(DernierDanger, HotPointPisteDonnees::Reglage(TEXT("arme_fuite_s"), 10.f), true);
		// il crie et court : une partie de ceux qui tournaient le dos le suivent, comme pour un coup de feu
		if (UHotPointFoule* Foule = UHotPointFoule::Get(this)) { Foule->Contagion(C, DernierDanger, Vu); }
	}
	else if (R < Fuite + Couche) { SeSoumettre(Vu, EHotPointEtatCivil::Couche, TEXT("COUCHE")); }
	else if (R < Fuite + Couche + Mains) { SeSoumettre(Vu, EHotPointEtatCivil::MainsLevees, TEXT("MAINS_LEVEES")); }
	else { SeSoumettre(Vu, EHotPointEtatCivil::Cache, TEXT("CACHE")); }
}

void AHotPointCivilIA::OrdreATerre(AActor* Bandit)
{
	SeSoumettre(Bandit, EHotPointEtatCivil::Couche, TEXT("COUCHE"));
	bCoucheSurOrdre = true;
}

void AHotPointCivilIA::SeSoumettre(AActor* Bandit, EHotPointEtatCivil Etat, FName Groupe)
{
	AHotPointCivil* C = Civil();
	if (!C || !Bandit || Mode == EHotPointModeCivil::Mort || Mode == EHotPointModeCivil::Touche || Mode == EHotPointModeCivil::Riposte)
	{
		return;
	}
	// couché, il n'appelle pas tant que le bandit armé reste là ; ensuite il se relève, fuit et appelle (GAME_DESIGN §6, TB1 QB7)
	StopMovement();
	Menaceur.Reset();
	ReactionS = 0.0;
	OrdreBandit = Bandit;
	bCoucheSurOrdre = false;
	OrdreFinS = 0.0;
	DernierAuteur = Bandit;
	DernierDanger = Bandit->GetActorLocation();
	const EHotPointModeCivil Avant = Mode;
	if (Mode != EHotPointModeCivil::Couche || bEnFin || C->GetEtat() != Etat)
	{
		Changer(EHotPointModeCivil::Couche, Etat, Groupe, 0.0);
	}
	FinModeS = 0.0;
	ModeApresFin = Avant == EHotPointModeCivil::Poste ? EHotPointModeCivil::Poste : EHotPointModeCivil::Fuite;
	bAppelerApres = Avant != EHotPointModeCivil::Poste;
}

void AHotPointCivilIA::SuivreOrdreATerre()
{
	AHotPointCivil* C = Civil();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	AActor* Bandit = OrdreBandit.Get();
	const bool bLa = C && Bandit && IaArmeAFeu(Bandit)
		&& FVector::Dist2D(Bandit->GetActorLocation(), C->GetActorLocation()) <= F.a_terre_bandit_m * 100.f;
	if (bLa)
	{
		OrdreFinS = 0.0;
		FinModeS = 0.0;
		DernierDanger = Bandit->GetActorLocation();
		return;
	}
	if (OrdreFinS <= 0.0)
	{
		// le bandit est parti (ou a rangé son arme) : encore 10 s couché
		OrdreFinS = Maintenant() + F.a_terre_relever_s;
		FinModeS = OrdreFinS;
	}
	if (Maintenant() >= OrdreFinS)
	{
		OrdreBandit.Reset();
	}
}

void AHotPointCivilIA::Riposter(AActor* Voleur, bool bTir)
{
	AHotPointCivil* C = Civil();
	if (!C || !Voleur || Mode == EHotPointModeCivil::Mort)
	{
		return;
	}
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	StopMovement();
	RiposteCible = Voleur;
	RiposteDebutS = Maintenant();
	RiposteCoups = 0;
	bRiposteTir = bTir;
	DernierAuteur = Voleur;
	DernierDanger = Voleur->GetActorLocation();
	const FVector Vers = (Voleur->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
	if (!Vers.IsNearlyZero())
	{
		C->SetActorRotation(Vers.Rotation());
	}
	double Duree = DureeGroupe(TEXT("RIPOSTE_FRAPPE"), false);
	if (bTir)
	{
		TArray<FString> Instants;
		F.riposte_tir_instants_s.ParseIntoArray(Instants, TEXT("|"), true);
		double Dernier = 1.0;
		for (const FString& I : Instants)
		{
			Dernier = FMath::Max(Dernier, FCString::Atod(*I));
		}
		Duree = Dernier + 0.6;
	}
	Changer(EHotPointModeCivil::Riposte, EHotPointEtatCivil::Riposte, bTir ? FName(TEXT("RIPOSTE_TIR")) : FName(TEXT("RIPOSTE_FRAPPE")), FMath::Max(0.6, Duree));
}

void AHotPointCivilIA::SuivreRiposte()
{
	AHotPointCivil* C = Civil();
	AActor* Cible = RiposteCible.Get();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const double Ecoule = Maintenant() - RiposteDebutS;
	if (C && Cible)
	{
		const FVector Vers = (Cible->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
		if (!Vers.IsNearlyZero())
		{
			C->SetActorRotation(Vers.Rotation());
		}
		if (!bRiposteTir)
		{
			// le coup part à l'instant du geste, s'il est encore à portée de main (légitime défense : aucune infraction, GAME_DESIGN §6)
			if (RiposteCoups == 0 && Ecoule >= F.riposte_frappe_instant_s)
			{
				RiposteCoups = 1;
				if (FVector::Dist2D(Cible->GetActorLocation(), C->GetActorLocation()) <= F.riposte_frappe_portee_m * 100.f)
				{
					if (UHotPointSante* Sante = Cible->FindComponentByClass<UHotPointSante>())
					{
						Sante->RecevoirDegats(F.riposte_frappe_degats, C);
					}
				}
			}
		}
		else
		{
			TArray<FString> Instants;
			F.riposte_tir_instants_s.ParseIntoArray(Instants, TEXT("|"), true);
			if (Instants.IsValidIndex(RiposteCoups) && Ecoule >= FCString::Atod(*Instants[RiposteCoups]))
			{
				++RiposteCoups;
				const FVector Bouche = C->GetActorLocation() + FVector(0.f, 0.f, 50.f) + C->GetActorForwardVector() * 40.f;
				const FVector Vise = Cible->GetActorLocation() + FVector(0.f, 0.f, 30.f);
				// rien de solide ni personne d'autre sur la ligne (même règle que l'employé armé de S13, A7)
				FHitResult Touche;
				FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointCivilRiposte), false, C);
				// un coup de feu : les autres l'entendent (pas de chaleur : l'auteur n'est pas un joueur ; piste : COUP_DE_FEU, T06d)
				HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Tir, C, Cible, C->GetActorLocation(), NAME_None);
				const bool bLigne = !GetWorld()->LineTraceSingleByChannel(Touche, Bouche, Vise, ECC_Pawn, Params) || Touche.GetActor() == Cible;
				if (bLigne && FVector::Dist(Bouche, Vise) <= F.riposte_tir_portee_m * 100.f && Tirage.FRand() * 100.f < F.riposte_tir_precision_pct)
				{
					if (UHotPointSante* Sante = Cible->FindComponentByClass<UHotPointSante>())
					{
						Sante->RecevoirDegats(F.riposte_tir_degats, C);
					}
				}
			}
		}
	}
	if (FinModeS > 0.0 && Maintenant() >= FinModeS)
	{
		Fuir(Cible ? Cible->GetActorLocation() : DernierDanger, F.peur_s, true);
	}
}

void AHotPointCivilIA::QuitterPoste()
{
	if (Mode == EHotPointModeCivil::Poste && !bEnFin)
	{
		FinirPuis(EHotPointModeCivil::Promenade);
	}
}

void AHotPointCivilIA::SurPoussee(const AActor* Voiture)
{
	AHotPointCivil* C = Civil();
	// un commerçant ou un client ne quitte pas sa place pour une voiture au pas
	if (!C || !Voiture || EstEnAlerte() || Mode == EHotPointModeCivil::Bouscule || Mode == EHotPointModeCivil::Poste || Mode == EHotPointModeCivil::Client)
	{
		return;
	}
	const FVector Venue = (Voiture->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
	const float Face = FVector::DotProduct(Venue, C->GetActorForwardVector());
	const float Droite = FVector::DotProduct(Venue, C->GetActorRightVector());
	const TCHAR* Groupe = FMath::Abs(Face) >= FMath::Abs(Droite) ? (Face > 0.f ? TEXT("BOUSCULE_F") : TEXT("BOUSCULE_B"))
		: (Droite > 0.f ? TEXT("BOUSCULE_R") : TEXT("BOUSCULE_L"));
	StopMovement();
	ProchaineBousculadeS = Maintenant() + HotPointPnjTables::Foule().bouscule_repos_s;
	Changer(EHotPointModeCivil::Bouscule, EHotPointEtatCivil::Bouscule, Groupe, FMath::Max(0.8, DureeGroupe(Groupe, false)));
}

void AHotPointCivilIA::VerifierCorps()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	const double T = Maintenant();
	if (!C || !Foule || T < ProchainCorpsS || EstEnAlerte() || Mode == EHotPointModeCivil::Poste || ReactionS > 0.0)
	{
		return;
	}
	ProchainCorpsS = T + 1.0;
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	AActor* Corps = Foule->CorpsVisible(C, F.corps_vu_m * 100.f, CorpsVus);
	if (!Corps)
	{
		return;
	}
	// un corps vu de près : il fuit puis appelle (CORPS_TROUVE : appel immédiat pour la piste, T06d D8)
	CorpsVus.Add(Corps);
	DernierAuteur.Reset();
	DernierDanger = Corps->GetActorLocation();
	SourceCourante = IaSourceCorps;
	Fuir(DernierDanger, F.peur_s, true);
	Foule->Contagion(C, DernierDanger, nullptr);
}

void AHotPointCivilIA::VerifierDistributeur()
{
	AHotPointCivil* C = Civil();
	UHotPointFoule* Foule = UHotPointFoule::Get(this);
	UHotPointDistributeurs* Distributeurs = UHotPointDistributeurs::Get(this);
	if (!C || !Foule || !Distributeurs || bEnFin)
	{
		return;
	}
	const FHotPointLigneDistributeur& R = Distributeurs->GetRegles();
	const float Portee = R.code_vu_distance_cm > 0.f ? R.code_vu_distance_cm : 200.f;
	const float CosCone = FMath::Cos(FMath::DegreesToRadians((R.code_vu_cone_deg > 0.f ? R.code_vu_cone_deg : 120.f) * 0.5f));
	TArray<TWeakObjectPtr<AActor>> Presents;
	for (const TWeakObjectPtr<APawn>& Faible : Foule->Joueurs())
	{
		APawn* Pion = Faible.Get();
		if (!Pion || !Pion->IsA<ACharacter>() || !IaEstBandit(Pion))
		{
			continue;
		}
		const FVector Vers = Pion->GetActorLocation() - C->GetActorLocation();
		if (Vers.Size2D() > Portee)
		{
			continue;
		}
		if (FVector::DotProduct(Vers.GetSafeNormal2D(), C->GetActorForwardVector()) >= CosCone)
		{
			// un bandit à 2 m dans son champ : il s'inquiète, abandonne et repart (GTA V ; T06d D8) : pas de code vu
			Derriere.Reset();
			MefianceJusquaS = Maintenant() + HotPointPnjTables::Foule().mefiance_s;
			Promener();
			return;
		}
		Presents.Add(Pion);
	}
	// le code n'est vu que par celui qui est resté derrière lui depuis le début du retrait
	if (Maintenant() - (FinModeS - FMath::Max(1.f, R.civil_retrait_s)) < 0.6)
	{
		Derriere = Presents;
	}
	else
	{
		Derriere.RemoveAll([&Presents](const TWeakObjectPtr<AActor>& B) { return !Presents.Contains(B); });
	}
}
