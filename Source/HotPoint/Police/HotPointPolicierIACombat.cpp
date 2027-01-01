// Lot A (S10, 13/11) : un policier IA face au recherché qu'il voit (état Vu). GAME_DESIGN §5 « Posture » :
//   - « à interpeller » (délits seulement) : il court vers lui, le plaque, puis le menotte (arrestation de S5, T08a) ; il ne tire pas ;
//   - « armé » (une violence signalée) : il combat, d'après l'IA de combat de Narrative Pro (asset du créateur) : un JETON d'attaque
//     par tireur (peu de tireurs à la fois sur une cible, jeton volé par un agent nettement plus près, rendu après un temps), à couvert
//     sans jeton (couverture basse : cachée de la cible en bas, dégagée en haut pour tirer), par rafales avec un jeton ;
//   - plaqué ou à terre : il le menotte.
// Le tir passe par S8 (UHotPointArmes::ServeurTirer, au serveur) : mêmes dégâts, mêmes règles, mêmes effets que les tirs des joueurs.
// Pourquoi le cerveau de Narrative et pas son personnage IA entier : ses tirs passent par ses capacités et sa propre vie (une 2e voie de
// dégâts), et sa grille de couvertures exige son maillage de navigation (ANarrativeRecastNavMesh) : T07s, « Comparaison du 13/11 ».

#include "Police/HotPointPolicierIA.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Police/HotPointPolice.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointTableArrestation.h"
#include "Prison/HotPointLigneArrestation.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointBalleVitres.h"
#include "Weapons/HotPointSante.h"
#include "Data/HotPointTablesJeu.h"
#include "HotPoint.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	TAutoConsoleVariable<int32> CVarCombatPolice(
		TEXT("HotPoint.Police.Combat"),
		1,
		TEXT("Policiers IA qui interpellent et tirent (lot A de S10) : 0 jamais, 1 oui sauf pendant les essais automatiques des autres tâches, 2 toujours"));

	/** Toutes les combien le combat se décide [s] (Narrative : services d'arbre de comportement à ~0,25 s) */
	constexpr float CombatDecisionS = 0.25f;
	/** Toutes les combien une poursuite refait son chemin [s] */
	constexpr float CombatSuivreS = 0.5f;
	/** Une couverture se cherche au plus toutes les … [s] */
	constexpr float CombatCouvertureS = 3.f;
	/** Hauteurs testées pour une couverture, au-dessus du sol [cm] : le bas (accroupi derrière) et le haut (debout pour tirer) */
	constexpr float CouvertureBasCm = 70.f;
	constexpr float CouvertureHautCm = 155.f;
}

bool AHotPointPolicierIA::CombatPermis()
{
	const int32 Valeur = CVarCombatPolice.GetValueOnGameThread();
	return Valeur >= 2 || (Valeur == 1 && !GIsAutomationTesting);
}

const TCHAR* AHotPointPolicierIA::NomAction(EHotPointActionPolicier A)
{
	switch (A)
	{
	case EHotPointActionPolicier::Interpeller: return TEXT("Interpeller");
	case EHotPointActionPolicier::Menotter: return TEXT("Menotter");
	case EHotPointActionPolicier::Avancer: return TEXT("Avancer");
	case EHotPointActionPolicier::Couvrir: return TEXT("Couvrir");
	case EHotPointActionPolicier::Tirer: return TEXT("Tirer");
	case EHotPointActionPolicier::Sommer: return TEXT("Sommer");
	case EHotPointActionPolicier::Secourir: return TEXT("Secourir");
	default: return TEXT("Aucune");
	}
}

const FHotPointLigneForce& AHotPointPolicierIA::LireLigneCombat() const
{
	if (!bLigneCombatLue)
	{
		if (bLigneForce)
		{
			LigneCombat = LigneForce;
		}
		else if (!HotPointForcesDonnees::TrouverForce(Force, LigneCombat))
		{
			LigneCombat = FHotPointLigneForce();
		}
		bLigneCombatLue = true;
	}
	return LigneCombat;
}

void AHotPointPolicierIA::DefinirCourse(bool bCourir)
{
	if (bCourt != bCourir)
	{
		bCourt = bCourir;
		bVitesseAppliquee = false;
		AppliquerVitesse();
	}
}

void AHotPointPolicierIA::SuivreA(AActor* But, float AcceptationCm)
{
	if (SuivreS > 0.f && GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}
	SuivreS = CombatSuivreS;
	if (MoveToActor(But, AcceptationCm, true, true, true) == EPathFollowingRequestResult::RequestSuccessful)
	{
		bADejaMarche = true;
	}
}

void AHotPointPolicierIA::QuitterCombat()
{
	CibleAnnoncee.Reset();
	UHotPointAnnonceAttaque::Annuler(GetPawn());
	if (UHotPointPolice* Police = Central())
	{
		Police->RendreJeton(this);
	}
	Action = EHotPointActionPolicier::Aucune;
	MenotteS = 0.f;
	RafaleRestante = 0;
	bCouverture = false;
	CouvertureS = 0.f;
	if (GetPawn())
	{
		DefinirCourse(false);
	}
}

void AHotPointPolicierIA::Combattre(float DeltaS)
{
	APawn* Moi = GetPawn();
	APawn* C = Cast<APawn>(Cible.Get());
	UHotPointPolice* Police = Central();
	if (!Moi || !C || !Police || !HasAuthority())
	{
		return;
	}
	SuivreS -= DeltaS;
	CouvertureS -= DeltaS;
	DecisionS -= DeltaS;
	UHotPointArrestation* Arrestation = C->FindComponentByClass<UHotPointArrestation>();
	const UHotPointSante* Sante = C->FindComponentByClass<UHotPointSante>();

	// menotté (ou plus recherché) : l'affaire est faite, on ne tire ni ne court plus (il reste regardé jusqu'à ce que la jauge retombe)
	if (!EstUneCible(C))
	{
		if (Police->AJeton(this))
		{
			Police->RendreJeton(this);
		}
		if (Action != EHotPointActionPolicier::Aucune)
		{
			StopMovement();
			DefinirCourse(false);
		}
		Action = EHotPointActionPolicier::Aucune;
		RafaleRestante = 0;
		return;
	}

	// plaqué ou à terre : on le menotte (armé ou non)
	if (Arrestation && (Arrestation->EstPlaque() || (Sante && Sante->EstATerre())))
	{
		if (Police->AJeton(this))
		{
			Police->RendreJeton(this);
		}
		Menotter(C, Arrestation, DeltaS);
		return;
	}
	MenotteS = 0.f;

	// « à interpeller » : jamais de tir (GAME_DESIGN §5)
	if (!Police->EstArme(C))
	{
		if (Police->AJeton(this))
		{
			Police->RendreJeton(this);
		}
		Police->SommerPuisAgir(this, C, false);
		Interpeller(C, Arrestation, DeltaS);
		return;
	}

	// « armé » : le combat
	const FHotPointLigneForce& L = LireLigneCombat();
	if (L.combat_tireurs_par_cible <= 0)
	{
		Interpeller(C, Arrestation, DeltaS); // une force qui ne tire pas (militaires : ils ont leur propre contrôleur)
		return;
	}
	// T37 : il crie d'abord, face à lui, et ne tire qu'après (sauf si l'autre vient de tirer)
	if (!Police->SommerPuisAgir(this, C, true))
	{
		Action = EHotPointActionPolicier::Sommer;
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		Moi->SetActorRotation(FRotator(0.f, (C->GetActorLocation() - Moi->GetActorLocation()).Rotation().Yaw, 0.f));
		return;
	}
	DefinirCourse(true);
	const float Distance = FVector::Dist(Moi->GetActorLocation(), C->GetActorLocation());
	const float MaxCm = FMath::Max(100.f, L.combat_distance_max_m * 100.f);
	if (DecisionS <= 0.f)
	{
		DecisionS = CombatDecisionS;
		FVector Oeil;
		FRotator Regard;
		Moi->GetActorEyesViewPoint(Oeil, Regard);
		const bool bLibre = TirLibre(C, Oeil, C->GetActorLocation());
		const bool bJeton = bLibre && Distance <= MaxCm && Police->DemanderJeton(this, C);
		if (bJeton)
		{
			Action = EHotPointActionPolicier::Tirer;
		}
		else if (Distance > MaxCm || !bLibre)
		{
			// trop loin, ou rien à viser d'ici : il avance (sans tirer)
			if (Police->AJeton(this))
			{
				Police->RendreJeton(this);
			}
			Action = EHotPointActionPolicier::Avancer;
		}
		else
		{
			Action = EHotPointActionPolicier::Couvrir;
		}
	}

	// le jeton a pu expirer ou être volé depuis la dernière décision : sans jeton, on ne tire plus (jamais plus de tireurs que de jetons)
	if (Action == EHotPointActionPolicier::Tirer && !Police->AJeton(this))
	{
		Action = EHotPointActionPolicier::Couvrir;
		RafaleRestante = 0;
	}

	switch (Action)
	{
	case EHotPointActionPolicier::Tirer:
		// arrêté, face à lui (à couvert s'il y était déjà) ; le personnage ne se tourne que vers sa marche : on le tourne
		if (GetMoveStatus() != EPathFollowingStatus::Idle && (!bCouverture || FVector::Dist2D(Moi->GetActorLocation(), Couverture) < 150.f))
		{
			StopMovement();
		}
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			const FVector Vers = C->GetActorLocation() - Moi->GetActorLocation();
			if (!Vers.IsNearlyZero())
			{
				Moi->SetActorRotation(FRotator(0.f, Vers.Rotation().Yaw, 0.f));
			}
		}
		TirerSur(C);
		break;
	case EHotPointActionPolicier::Avancer:
		bCouverture = false;
		SuivreA(C, FMath::Max(100.f, MaxCm * 0.6f));
		break;
	case EHotPointActionPolicier::Couvrir:
		if ((!bCouverture || CouvertureS <= 0.f) && L.couverture_rayon_m > 0.f)
		{
			CouvertureS = CombatCouvertureS;
			FVector Point;
			if (ChercherCouverture(C, Point))
			{
				bCouverture = true;
				Couverture = Point;
				MoveToLocation(Point, 40.f, true, true, true, false);
				bADejaMarche = true;
			}
		}
		break;
	default:
		break;
	}
}

void AHotPointPolicierIA::Interpeller(APawn* C, UHotPointArrestation* Arrestation, float DeltaS)
{
	APawn* Moi = GetPawn();
	UWorld* Monde = GetWorld();
	Action = EHotPointActionPolicier::Interpeller;
	DefinirCourse(true);
	if (Arrestation && Monde && Arrestation->PeutEtrePlaquePar(Moi, true))
	{
		StopMovement();
		UHotPointAnnonceAttaque::Preparer(Moi, TEXT("PLAQUAGE"),
			[IA = MakeWeakObjectPtr(this), Agent = MakeWeakObjectPtr(Moi), Vise = MakeWeakObjectPtr(C), Arr = MakeWeakObjectPtr(Arrestation)]()
			{
				if (!IA.IsValid() || !Agent.IsValid() || !Vise.IsValid() || !Arr.IsValid()
					|| IA->GetPawn() != Agent.Get() || IA->GetCible() != Vise.Get() || IA->Action != EHotPointActionPolicier::Interpeller
					|| !IA->EstUneCible(Vise.Get()) || !Arr->PeutEtrePlaquePar(Agent.Get(), true)) return;
				if (Arr->ServeurPlaquer(Agent.Get(), Agent->GetWorld()->GetTimeSeconds())) ++IA->NbPlaquages;
			});
		return;
	}
	SuivreA(C, 60.f);
}

void AHotPointPolicierIA::Menotter(APawn* C, UHotPointArrestation* Arrestation, float DeltaS)
{
	APawn* Moi = GetPawn();
	Action = EHotPointActionPolicier::Menotter;
	DefinirCourse(true);
	FHotPointLigneArrestation L;
	if (!HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), L))
	{
		L = FHotPointLigneArrestation();
	}
	const float PorteeCm = FMath::Max(100.f, L.plaquage_portee_m * 100.f);
	if (FVector::Dist(Moi->GetActorLocation(), C->GetActorLocation()) > PorteeCm)
	{
		MenotteS = 0.f;
		SuivreA(C, PorteeCm * 0.5f);
		return;
	}
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		StopMovement();
	}
	if (!Arrestation->PeutEtreMenottePar(Moi))
	{
		MenotteS = 0.f;
		return;
	}
	// le geste des menottes dure comme pour un joueur (E maintenu, Arrestation.csv)
	MenotteS += DeltaS;
	if (MenotteS >= L.menottes_s)
	{
		MenotteS = 0.f;
		if (Arrestation->ServeurMenotter(Moi))
		{
			++NbMenottes;
			UE_LOG(LogHotPoint, Display, TEXT("Policier IA '%s' : menotte %s"), *GetName(), *C->GetName());
		}
	}
}

bool AHotPointPolicierIA::TirLibre(const APawn* C, const FVector& Oeil, const FVector& Vise) const
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return false;
	}
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(TirLibrePolicier), true, GetPawn());
	FHitResult Touche;
	if (!FHotPointBalle::Trace(*Monde, Oeil, Vise, Requete, Touche))
	{
		return true; // (27/12 : une vitre ne bouche pas le tir)
	}
	// le premier obstacle : la cible elle-même (ou ce qu'elle porte), sinon le tir est bouché (décor, collègue, civil)
	const AActor* Touchee = Touche.GetActor();
	return Touchee && (Touchee == C || Touchee->GetOwner() == C || Touchee->GetAttachParentActor() == C);
}

void AHotPointPolicierIA::TirerSur(APawn* C, bool bPremierAnnonce)
{
	APawn* Moi = GetPawn();
	UWorld* Monde = GetWorld();
	UHotPointArmes* Armes = UHotPointArmes::De(Moi);
	if (!Moi || !Monde || !Armes)
	{
		return;
	}
	if (Armes->GetChargeur() <= 0)
	{
		Armes->ServeurRecharger();
		return;
	}
	const double Maintenant = Monde->GetTimeSeconds();
	if (Maintenant < ProchainTir)
	{
		return;
	}
	const FHotPointLigneForce& L = LireLigneCombat();
	if (RafaleRestante <= 0)
	{
		RafaleRestante = FMath::RandRange(FMath::Max(1, L.combat_rafale_min), FMath::Max(1, FMath::Max(L.combat_rafale_min, L.combat_rafale_max)));
	}

	FVector Oeil;
	FRotator Regard;
	Moi->GetActorEyesViewPoint(Oeil, Regard);
	const FVector Vise = C->GetActorLocation() + FVector(0.f, 0.f, 20.f); // la poitrine
	if (!TirLibre(C, Oeil, Vise))
	{
		ProchainTir = Maintenant + CombatDecisionS;
		return;
	}
	// Un avertissement à l'ouverture du feu. La rafale suit la cadence existante.
	if (!bPremierAnnonce && CibleAnnoncee.Get() != C)
	{
		UHotPointAnnonceAttaque::Preparer(Moi, TEXT("TIR_IA"),
			[IA = MakeWeakObjectPtr(this), Agent = MakeWeakObjectPtr(Moi), VisePion = MakeWeakObjectPtr(C)]()
			{
				if (!IA.IsValid() || !Agent.IsValid() || !VisePion.IsValid() || IA->GetPawn() != Agent.Get()
					|| IA->GetCible() != VisePion.Get() || IA->Action != EHotPointActionPolicier::Tirer
					|| !IA->EstUneCible(VisePion.Get()) || !IA->Central() || !IA->Central()->AJeton(IA.Get())) return;
				IA->TirerSur(VisePion.Get(), true);
			});
		return;
	}
	if (!bPremierAnnonce && UHotPointAnnonceAttaque::Phase(Moi) != EHotPointPhaseAttaque::Libre) return;
	// l'erreur de l'agent (un cône), plus grande sur une cible qui court, en plus de la dispersion de l'arme (S8)
	const float ErreurDeg = FMath::Max(0.f, L.combat_erreur_deg + L.combat_erreur_vitesse_deg * static_cast<float>(C->GetVelocity().Size()) / 100.f);
	const FVector Direction = FMath::VRandCone((Vise - Oeil).GetSafeNormal(), FMath::DegreesToRadians(ErreurDeg));
	if (Armes->ServeurTirer(Oeil, Direction, Maintenant))
	{
		CibleAnnoncee = C;
		++NbTirs;
		--RafaleRestante;
	}

	FHotPointLigneArme LigneArme;
	const float Cadence = HotPointTablesJeu::TrouverArme(Armes->GetArme(), LigneArme) ? FMath::Max(0.5f, LigneArme.cadence_par_s) : 2.f;
	ProchainTir = Maintenant + 1.0 / Cadence + 0.02;
	if (RafaleRestante <= 0)
	{
		ProchainTir += L.combat_pause_s * FMath::FRandRange(0.7f, 1.3f);
	}
}

bool AHotPointPolicierIA::ChercherCouverture(const APawn* C, FVector& Out) const
{
	const APawn* Moi = GetPawn();
	UWorld* Monde = GetWorld();
	UNavigationSystemV1* Nav = Monde ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Monde) : nullptr;
	const UHotPointPolice* Police = Central();
	if (!Moi || !C || !Nav)
	{
		return false;
	}
	const FHotPointLigneForce& L = LireLigneCombat();
	FVector YeuxCible;
	FRotator RegardCible;
	C->GetActorEyesViewPoint(YeuxCible, RegardCible);
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(CouverturePolicier), true, Moi);
	Requete.AddIgnoredActor(C);
	const float MinCm = L.combat_distance_min_m * 100.f;
	const float MaxCm = FMath::Max(MinCm + 100.f, L.combat_distance_max_m * 100.f);

	float MeilleurScore = -1.0e9f;
	bool bTrouve = false;
	for (int32 Essai = 0; Essai < 16; ++Essai)
	{
		FNavLocation Point;
		if (!Nav->GetRandomReachablePointInRadius(Moi->GetActorLocation(), L.couverture_rayon_m * 100.f, Point))
		{
			continue;
		}
		const float VersCible = FVector::Dist2D(Point.Location, C->GetActorLocation());
		if (VersCible < MinCm || VersCible > MaxCm)
		{
			continue;
		}
		// pas sur un collègue
		bool bPrise = false;
		if (Police)
		{
			for (const AHotPointPolicierIA* Autre : Police->GetPoliciers())
			{
				const APawn* PionAutre = Autre ? Autre->GetPawn() : nullptr;
				bPrise = bPrise || (Autre != this && PionAutre && FVector::Dist2D(PionAutre->GetActorLocation(), Point.Location) < 200.f);
			}
		}
		if (bPrise)
		{
			continue;
		}
		// Narrative, types de couverture : basse = le bas caché de la cible, le haut dégagé (il tire debout) ; haute = tout caché
		FHitResult Touche;
		const bool bBasCache = Monde->LineTraceSingleByChannel(Touche, YeuxCible, Point.Location + FVector(0.f, 0.f, CouvertureBasCm), ECC_Visibility, Requete);
		const bool bHautCache = Monde->LineTraceSingleByChannel(Touche, YeuxCible, Point.Location + FVector(0.f, 0.f, CouvertureHautCm), ECC_Visibility, Requete);
		if (!bBasCache)
		{
			continue;
		}
		const float Score = (bHautCache ? 1.f : 3.f) - FVector::Dist(Moi->GetActorLocation(), Point.Location) / 1000.f;
		if (Score > MeilleurScore)
		{
			MeilleurScore = Score;
			Out = Point.Location;
			bTrouve = true;
		}
	}
	return bTrouve;
}
