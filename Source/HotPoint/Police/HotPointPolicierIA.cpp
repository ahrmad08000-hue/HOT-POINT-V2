// Un policier IA à pied : voir HotPointPolicierIA.h

#include "Police/HotPointPolicierIA.h"
#include "Competences/HotPointCompetences.h"
#include "Police/HotPointPolice.h"
#include "Piste/HotPointPiste.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Player/HotPointActeur.h"
#include "Police/Voiture/HotPointPoliceVoitures.h"
#include "Sens/HotPointSens.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointBalleVitres.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "CollisionQueryParams.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

AHotPointPolicierIA::AHotPointPolicierIA()
{
	PrimaryActorTick.bCanEverTick = true;
	// un état de joueur (Core) : le camp Police, pour que la santé, le couteau et Heat le traitent comme un policier
	bWantsPlayerState = true;
	// sans cible fixée, le regard suit la marche du personnage
	bSetControlRotationFromPawnOrientation = true;
}

const TCHAR* AHotPointPolicierIA::NomEtat(EHotPointEtatPolicier E)
{
	switch (E)
	{
	case EHotPointEtatPolicier::Arrivee: return TEXT("Arrivée");
	case EHotPointEtatPolicier::Recherche: return TEXT("Recherche");
	case EHotPointEtatPolicier::Reperage: return TEXT("Repérage");
	case EHotPointEtatPolicier::Vu: return TEXT("Vu");
	default: return TEXT("?");
	}
}

UHotPointPolice* AHotPointPolicierIA::Central() const
{
	return UHotPointPolice::Get(this);
}

// ============================================================================================================
// Prise en main du personnage
// ============================================================================================================

void AHotPointPolicierIA::OnPossess(APawn* Pion)
{
	Super::OnPossess(Pion);

	bLigneValide = HotPointTablesJeu::TrouverPolice(Ligne);
	if (!bLigneValide)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Policier IA '%s' : ligne POLICE introuvable (Data/Police.csv) : valeurs par défaut"), *GetName());
	}
	AppliquerForce();
	if (AHotPointEtatJoueur* EtatJoueur = GetPlayerState<AHotPointEtatJoueur>())
	{
		EtatJoueur->ServeurDefinirEquipe(EHotPointEquipe::Police);
		EtatJoueur->SetIsABot(true);
	}
	else if (APlayerState* Simple = PlayerState)
	{
		Simple->SetIsABot(true);
	}
	bVitesseAppliquee = false;
	if (UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr)
	{
		Sante->OnTouche.RemoveAll(this);
		Sante->OnTouche.AddUObject(this, &AHotPointPolicierIA::SurTouche);
	}
	// 08.15 : changer de corps (monter, descendre) a effacé son regard ; il ne revenait qu'au prochain changement d'état
	if (Cible.IsValid() && (Etat == EHotPointEtatPolicier::Reperage || Etat == EHotPointEtatPolicier::Vu))
	{
		SetFocalPoint(DernierLieu, EAIFocusPriority::Gameplay);
	}
}

void AHotPointPolicierIA::DefinirForce(EHotPointForce NouvelleForce, const FHotPointLigneForce& LigneDeLaForce)
{
	Force = NouvelleForce;
	LigneForce = LigneDeLaForce;
	bLigneForce = true;
	bLigneCombatLue = false;
	AppliquerForce();
}

void AHotPointPolicierIA::AppliquerForce()
{
	if (!bLigneForce)
	{
		return;
	}
	if (LigneForce.vue_distance_m > 0.f)
	{
		Ligne.vue_distance_m = LigneForce.vue_distance_m;
	}
	if (LigneForce.vue_angle_deg > 0.f)
	{
		Ligne.vue_angle_deg = LigneForce.vue_angle_deg;
	}
	if (LigneForce.marche_cm_s > 0.f)
	{
		Ligne.vitesse_marche_cm_s = LigneForce.marche_cm_s;
	}
	bVitesseAppliquee = false; // la marche est reprise à l'image suivante
}

namespace
{
	// Le geste de relevage existe déjà sur le personnage et se réplique avec la blessure.
	void GesteSecoursPolice(APawn* Pion, AHotPointCivil* Secouru)
	{
		const bool bCommencer = Secouru != nullptr;
		AHotPointPersonnage* Agent = Cast<AHotPointPersonnage>(Pion);
		UHotPointBlessure* Geste = Agent ? Agent->GetBlessure() : nullptr;
		if (Geste && Geste->GetGesteMains() == (bCommencer ? EHotPointGesteMains::Aucun : EHotPointGesteMains::Relever))
		{
			Geste->ServeurDefinirGesteMains(bCommencer ? EHotPointGesteMains::Relever : EHotPointGesteMains::Aucun, Secouru);
		}
	}
}

void AHotPointPolicierIA::OnUnPossess()
{
	if (SecoursS > 0.f) { GesteSecoursPolice(GetPawn(), nullptr); }
	SecoursS = 0.f;
	Victime.Reset();
	ClearFocus(EAIFocusPriority::Gameplay);
	Super::OnUnPossess();
}

void AHotPointPolicierIA::AppliquerVitesse()
{
	AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetPawn());
	if (!Perso || !Perso->EstLigneValide() || !bLigneValide)
	{
		return;
	}
	// le personnage relit sa vitesse dans SA ligne à chaque image : on lui donne une copie avec la marche des policiers
	FHotPointLigneJoueur L = Perso->GetLigne();
	const float Course = LireLigneCombat().course_cm_s;
	L.vitesse_marche_cm_s = (bCourt && Course > 0.f) ? Course : Ligne.vitesse_marche_cm_s;
	L.vitesse_course_cm_s = FMath::Max(L.vitesse_course_cm_s, L.vitesse_marche_cm_s);
	Perso->AppliquerLigne(L);
	bVitesseAppliquee = true;
}

void AHotPointPolicierIA::EndPlay(const EEndPlayReason::Type Raison)
{
	QuitterCombat();
	if (Etat == EHotPointEtatPolicier::Vu)
	{
		SignalerVu(false);
	}
	if (UHotPointPolice* Police = Central())
	{
		Police->SignalerDepart(this);
	}
	Super::EndPlay(Raison);
}

void AHotPointPolicierIA::Retirer()
{
	if (Etat == EHotPointEtatPolicier::Vu)
	{
		SignalerVu(false);
		Etat = EHotPointEtatPolicier::Arrivee;
	}
	Cible.Reset();
	CibleEtat.Reset();
	Jauge = 0.f;
	StopMovement();
	// 08.15 : au volant, son pion est la voiture : il en sort d'abord (sinon elle disparaîtrait et son corps resterait) ; elle est rendue
	// au sous-système des voitures, qui la retire hors de vue
	if (GetVoiture())
	{
		DescendreDeVoiture(true);
	}
	APawn* Pion = GetPawn();
	UnPossess();
	if (Pion)
	{
		Pion->Destroy();
	}
	Destroy();
}

// ============================================================================================================
// La zone
// ============================================================================================================

void AHotPointPolicierIA::DefinirZone(const FVector& Centre, float RayonCm)
{
	const bool bMeme = bZoneConnue && Centre.Equals(ZoneCentre, 1.f) && FMath::IsNearlyEqual(RayonCm, ZoneRayonCm, 1.f);
	ZoneCentre = Centre;
	ZoneRayonCm = RayonCm;
	bZoneConnue = true;
	if (bMeme)
	{
		return;
	}
	// une nouvelle zone : s'il n'est pas dedans, il y retourne (sauf s'il est en train de repérer quelqu'un)
	if ((Etat == EHotPointEtatPolicier::Arrivee || Etat == EHotPointEtatPolicier::Recherche) && !EstDansLaZone())
	{
		StopMovement();
		PauseRestanteS = 0.f;
		ChangerEtat(EHotPointEtatPolicier::Arrivee);
	}
}

bool AHotPointPolicierIA::EstDansLaZone() const
{
	const APawn* Pion = GetPawn();
	if (!Pion || !bZoneConnue)
	{
		return false;
	}
	return FVector::Dist2D(Pion->GetActorLocation(), ZoneCentre) <= FMath::Max(ZoneRayonCm, Ligne.arrivee_rayon_cm);
}

// ============================================================================================================
// Image par image
// ============================================================================================================

void AHotPointPolicierIA::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime); // le regard (rotation de contrôle) : vers la cible fixée, sinon dans le sens de la marche
	if (GetPawn() && HasAuthority())
	{
		SansPionS = 0.f;
		Avancer(DeltaTime);
	}
	else if (HasAuthority() && (SansPionS += DeltaTime) > 3.f)
	{
		// 08.15 : sa voiture (ou son corps) a été détruite sous lui : il tiendrait une place de police pour rien
		SansPionS = 0.f;
		if (UHotPointPolice* Police = Central())
		{
			Police->RetirerPolicier(this);
		}
	}
}

void AHotPointPolicierIA::Avancer(float DeltaS)
{
	if (GetVoiture())
	{
		AvancerAuVolant(DeltaS);
		return;
	}
	if (!bVitesseAppliquee)
	{
		AppliquerVitesse();
	}
	Voir(DeltaS);
	if (Secourir(DeltaS) || RejoindreVoiture(DeltaS))
	{
		return;
	}
	if (Etat == EHotPointEtatPolicier::Arrivee || Etat == EHotPointEtatPolicier::Recherche)
	{
		Marcher(DeltaS);
	}
	else if (Etat == EHotPointEtatPolicier::Vu && bCibleVisible && CombatPermis())
	{
		Combattre(DeltaS);
	}
	else if (APawn* Pion = GetPawn())
	{
		// arrêté face au bandit : le corps se tourne vers lui (le regard, lui, est déjà fixé dessus)
		if (Cible.IsValid())
		{
			const FVector Vers = DernierLieu - Pion->GetActorLocation();
			if (!Vers.IsNearlyZero())
			{
				Pion->SetActorRotation(FRotator(0.f, Vers.Rotation().Yaw, 0.f));
			}
		}
	}
}

void AHotPointPolicierIA::ChangerEtat(EHotPointEtatPolicier Nouveau)
{
	if (Nouveau == Etat)
	{
		return;
	}
	const EHotPointEtatPolicier Ancien = Etat;
	Etat = Nouveau;

	const bool bRegarde = Nouveau == EHotPointEtatPolicier::Reperage || Nouveau == EHotPointEtatPolicier::Vu;
	const bool bRegardait = Ancien == EHotPointEtatPolicier::Reperage || Ancien == EHotPointEtatPolicier::Vu;
	if (bRegarde && !bRegardait)
	{
		StopMovement();
		SetFocalPoint(DernierLieu, EAIFocusPriority::Gameplay);
	}
	else if (!bRegarde && bRegardait)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
		PauseRestanteS = 0.f;
	}
	if (Ancien == EHotPointEtatPolicier::Vu && Nouveau != EHotPointEtatPolicier::Vu)
	{
		QuitterCombat();
	}
	if (Nouveau == EHotPointEtatPolicier::Vu)
	{
		SignalerVu(true);
	}
	else if (Ancien == EHotPointEtatPolicier::Vu)
	{
		SignalerVu(false);
	}
	UE_LOG(LogHotPoint, Verbose, TEXT("Policier IA '%s' : %s -> %s"), *GetName(), NomEtat(Ancien), NomEtat(Nouveau));
}

void AHotPointPolicierIA::SignalerVu(bool bVu)
{
	if (UHotPointPolice* Police = Central())
	{
		// 08.15 : « plus vu » se dit de celui qui avait été dit « vu », même s'il a changé de corps depuis
		if (bVu)
		{
			AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Cible.Get());
			SujetVu = E ? static_cast<AActor*>(E) : Cible.Get();
		}
		Police->SignalerVu(SujetVu.Get(), this, bVu);
	}
}

// ============================================================================================================
// Vision et jauge de repérage
// ============================================================================================================

bool AHotPointPolicierIA::EstUneCible(const APawn* Pion) const
{
	if (!Pion || Pion == GetPawn() || Pion->IsHidden() || Pion->GetAttachParentActor())
	{
		return false; // soi-même, ou quelqu'un caché dans une voiture
	}
	const AHotPointEtatJoueur* EtatCible = AHotPointEtatJoueur::De(Pion);
	if (!EtatCible || !EtatCible->EstRecherche() || EtatCible->GetEquipe() == EHotPointEquipe::Police)
	{
		return false;
	}
	// menotté ou en cellule : l'affaire est faite (lot A ; T133)
	const UHotPointArrestation* Arrestation = Pion->FindComponentByClass<UHotPointArrestation>();
	return !Arrestation || (!Arrestation->EstMenotte() && !Arrestation->EstEnCellule());
}

bool AHotPointPolicierIA::PeutVoir(const APawn* Pion, float& DistanceCmOut) const
{
	const APawn* Moi = GetPawn();
	UWorld* Monde = GetWorld();
	if (!Moi || !Pion || !Monde)
	{
		return false;
	}

	FVector Oeil;
	FRotator Regard;
	Moi->GetActorEyesViewPoint(Oeil, Regard);
	const FVector Centre = Pion->GetActorLocation();
	const FVector Vers = Centre - Oeil;
	DistanceCmOut = static_cast<float>(Vers.Size());
	// 08.15 : au volant, il regarde devant sa voiture ; une VOITURE se voit de plus loin qu'un piéton, et ses rétroviseurs gardent celle
	// qu'il suit
	float PorteeM = Ligne.vue_distance_m;
	float AngleDeg = Ligne.vue_angle_deg;
	if (GetVoiture())
	{
		Regard = Moi->GetActorRotation();
		AngleDeg = Ligne.voiture_vue_angle_deg;
		PorteeM = Pion->IsA<AHotPointVoiture>() ? FMath::Max(PorteeM, Ligne.voiture_vue_distance_m) : PorteeM;
		if (Pion == Cible.Get() && DistanceCmOut < FHotPointVolantPolice::RetroviseursCm)
		{
			AngleDeg = 360.f;
		}
	}
	else if (Etat == EHotPointEtatPolicier::Vu && Pion == Cible.Get() && CombatPermis())
	{
		// 27/12 : à pied, il ne lâche pas des yeux celui qu'il poursuit ; il faut passer derrière quelque chose pour lui échapper
		AngleDeg = FMath::Max(AngleDeg, Ligne.poursuite_vue_angle_deg);
		PorteeM = FMath::Max(PorteeM, Ligne.poursuite_vue_distance_m);
	}
	// T13 : accroupi, un voleur discret se voit de moins loin
	if (const ACharacter* Perso = Cast<ACharacter>(Pion); Perso && Perso->bIsCrouched) { PorteeM = HotPointCompetences::Reduire(Pion, TEXT("REPERAGE_ACCROUPI"), PorteeM); }
	if (DistanceCmOut > PorteeM * 100.f || DistanceCmOut < 1.f)
	{
		return DistanceCmOut < 1.f; // collés : vu
	}

	// le cône : l'angle entre le regard et la direction du bandit (à plat : la hauteur ne compte pas)
	const FVector RegardPlat = FVector(Regard.Vector().X, Regard.Vector().Y, 0.0).GetSafeNormal();
	const FVector VersPlat = FVector(Vers.X, Vers.Y, 0.0).GetSafeNormal();
	const double Cosinus = FVector::DotProduct(RegardPlat, VersPlat);
	if (Cosinus < FMath::Cos(FMath::DegreesToRadians(static_cast<double>(AngleDeg) * 0.5)))
	{
		return false;
	}

	// la ligne de vue : des yeux du policier aux yeux du bandit, puis à son centre ; le décor bloque, les personnages non
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(VuePolicier), true, Moi);
	Requete.AddIgnoredActor(Pion);
	FVector YeuxCible;
	FRotator RegardCible;
	Pion->GetActorEyesViewPoint(YeuxCible, RegardCible);
	FHitResult Touche;
	// (27/12 : on voit à travers une vitre)
	if (!FHotPointBalle::Trace(*Monde, Oeil, YeuxCible, Requete, Touche))
	{
		return true;
	}
	return !FHotPointBalle::Trace(*Monde, Oeil, Centre, Requete, Touche);
}

APawn* AHotPointPolicierIA::ChoisirCible(float& DistanceCmOut) const
{
	APawn* Meilleur = nullptr;
	DistanceCmOut = 0.f;
	// une seule liste par image pour tous les agents : ceux qui ont un état de joueur (la ville a des centaines de pions)
	static TArray<TWeakObjectPtr<APawn>> Pions;
	static TWeakObjectPtr<const UWorld> DeMonde;
	static uint64 Image = 0;
	if (Image != GFrameCounter || DeMonde.Get() != GetWorld())
	{
		Image = GFrameCounter;
		DeMonde = GetWorld();
		Pions.Reset();
		for (TActorIterator<APawn> It(GetWorld()); It; ++It) { if (AHotPointEtatJoueur::De(*It)) { Pions.Add(*It); } }
	}
	for (const TWeakObjectPtr<APawn>& P : Pions)
	{
		float Distance = 0.f;
		if (EstUneCible(P.Get()) && PeutVoir(P.Get(), Distance) && (!Meilleur || Distance < DistanceCmOut))
		{
			Meilleur = P.Get();
			DistanceCmOut = Distance;
		}
	}
	return Meilleur;
}

void AHotPointPolicierIA::Voir(float DeltaS)
{
	// la cible du moment, tant qu'elle est visible ; sinon, jauge à zéro, la plus proche des visibles
	SuivreSujet();
	float Distance = 0.f;
	bool bVisible = false;
	if (APawn* Actuelle = Cast<APawn>(Cible.Get()))
	{
		bVisible = EstUneCible(Actuelle) && PeutVoir(Actuelle, Distance);
	}
	if (!bVisible && Jauge <= 0.f)
	{
		Cible = ChoisirCible(Distance);
		bVisible = Cible.IsValid();
		CibleEtat = AHotPointEtatJoueur::De(Cible.Get());
		CibleAPiedLe = -1.0;
		VoitureQuittee.Reset();
	}
	// 08.15 : où il l'a vue, et comment elle allait (la piste, quand il la perd)
	// Ne pas garder un MoveToActor ni un regard attaché à un suspect derrière un mur.
	if (bCibleVisible && !bVisible && !GetVoiture() && Etat == EHotPointEtatPolicier::Vu && CombatPermis())
	{
		StopMovement();
		QuitterCombat();
		DecisionS = SuivreS = 0.f;
		if (EstUneCible(Cast<APawn>(Cible.Get())) && FVector::DistSquared2D(GetPawn()->GetActorLocation(), DernierLieu) > FMath::Square(180.0))
		{
			MoveToLocation(DernierLieu, 100.f, true, true, true, false);
		}
	}
	bCibleVisible = bVisible;
	if (bVisible)
	{
		const double T = GetWorld()->GetTimeSeconds();
		DernierLieu = Cible->GetActorLocation();
		SetFocalPoint(DernierLieu, EAIFocusPriority::Gameplay);
		DerniereVitesse = Cible->GetVelocity();
		VuLe = T;
		CibleAPiedLe = Cible->IsA<AHotPointVoiture>() ? -1.0 : (CibleAPiedLe < 0.0 ? T : CibleAPiedLe);
	}

	if (bVisible)
	{
		const float Temps = FMath::Max(0.05f, Ligne.TempsReperageS(Distance / 100.f));
		Jauge = FMath::Min(1.f, Jauge + DeltaS / Temps);
	}
	else
	{
		Jauge = FMath::Max(0.f, Jauge - Ligne.reperage_baisse_par_s * DeltaS);
	}

	// 03.2 : un voleur vu (jauge pleine) est signalé au central, toutes les 2 s tant qu'il est vu (répétition de Signalements.csv)
	if (bVisible && Jauge >= 1.f)
	{
		if (UHotPointPiste* Piste = UHotPointPiste::Get(this))
		{
			if (APawn* Vu = Cast<APawn>(Cible.Get()))
			{
				FHotPointSignalement S;
				S.Source = TEXT("VU_POLICIER_IA");
				S.Suspect = AHotPointEtatJoueur::De(Vu) ? static_cast<APlayerState*>(AHotPointEtatJoueur::De(Vu)) : Vu->GetPlayerState();
				S.Position = Vu->GetActorLocation();
				S.bEnVoiture = Vu->IsA<AHotPointVoiture>();
				S.Emetteur = this;
				if (S.Suspect)
				{
					Piste->ServeurSignaler(S);
				}
			}
		}
	}
	if (Etat == EHotPointEtatPolicier::Vu)
	{
		if (Jauge <= 0.f)
		{
			// perdu de vue depuis assez longtemps : « plus vu », retour à la zone
			ChangerEtat(EstDansLaZone() ? EHotPointEtatPolicier::Recherche : EHotPointEtatPolicier::Arrivee);
			Cible.Reset();
			SuivreLaPiste();
		}
		return;
	}
	if (Jauge >= 1.f)
	{
		if (Etat != EHotPointEtatPolicier::Reperage)
		{
			ChangerEtat(EHotPointEtatPolicier::Reperage); // s'arrête et fixe, puis « vu » dans la foulée
		}
		ChangerEtat(EHotPointEtatPolicier::Vu);
	}
	else if (Jauge > 0.f)
	{
		ChangerEtat(EHotPointEtatPolicier::Reperage);
	}
	else if (Etat == EHotPointEtatPolicier::Reperage)
	{
		Cible.Reset();
		ChangerEtat(EstDansLaZone() ? EHotPointEtatPolicier::Recherche : EHotPointEtatPolicier::Arrivee);
	}
}

// ============================================================================================================
// La marche : vers la zone, puis de point en point dedans
// ============================================================================================================

void AHotPointPolicierIA::Marcher(float DeltaS)
{
	if (SuivreBruit(DeltaS))
	{
		return;
	}
	if (!bZoneConnue)
	{
		return; // rien à chercher encore
	}
	if (Etat == EHotPointEtatPolicier::Arrivee && EstDansLaZone())
	{
		StopMovement();
		PauseRestanteS = 0.f;
		ChangerEtat(EHotPointEtatPolicier::Recherche);
	}
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return; // en chemin
	}
	PauseRestanteS -= DeltaS;
	if (PauseRestanteS > 0.f)
	{
		return;
	}

	FVector But = ZoneCentre;
	if (Etat == EHotPointEtatPolicier::Recherche)
	{
		// un point au hasard de la zone, atteignable à pied ; sans maillage de navigation, on attend
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		FNavLocation Point;
		if (!Nav || !Nav->GetRandomReachablePointInRadius(ZoneCentre, FMath::Max(ZoneRayonCm, Ligne.arrivee_rayon_cm), Point))
		{
			PauseRestanteS = Ligne.recherche_pause_s;
			return;
		}
		But = Point.Location;
	}

	const EPathFollowingRequestResult::Type Resultat = MoveToLocation(But, Ligne.arrivee_rayon_cm, true, true, true, false);
	if (Resultat == EPathFollowingRequestResult::RequestSuccessful)
	{
		bADejaMarche = true;
	}
	else
	{
		// pas de chemin (pas de maillage, point hors carte) : on réessaie après la pause
		PauseRestanteS = Ligne.recherche_pause_s;
	}
}

void AHotPointPolicierIA::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Resultat)
{
	Super::OnMoveCompleted(RequestID, Resultat);
	PauseRestanteS = Ligne.recherche_pause_s;
}

// ---- T37 (24/12, fiche TASKS/T37-police-ia.md) : écouter, porter renfort, secourir ----

const AActor* AHotPointPolicierIA::GetVictime() const { return Victime.Get(); }

bool AHotPointPolicierIA::VaVoir() const
{
	return GetWorld()->GetTimeSeconds() < BruitJusqua;
}

bool AHotPointPolicierIA::AllerVoir(const FVector& Lieu, float DureeS)
{
	const UHotPointPolice* Police = Central();
	const bool bLibre = Etat == EHotPointEtatPolicier::Arrivee || Etat == EHotPointEtatPolicier::Recherche;
	if (!HasAuthority() || !GetPawn() || !bLibre || Victime.IsValid() || HotPointActeur::Neutralise(GetPawn()) || (Police && Police->EstPoste(this)))
	{
		return false;
	}
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Sol;
	if (!Nav || !Nav->ProjectPointToNavigation(Lieu, Sol, FVector(1500.f, 1500.f, 1000.f)))
	{
		return false;
	}
	if (!GetVoiture())
	{
		StopMovement();
	}
	BruitLieu = Sol.Location;
	InspectionDepuis = -1.0;
	BruitJusqua = GetWorld()->GetTimeSeconds() + DureeS;
	bCherche = true;
	SuivreS = 0.f;
	return true;
}

void AHotPointPolicierIA::SuivreLaPiste()
{
	// ce qu'il a vu, et rien d'autre : le dernier endroit, prolongé d'un instant dans le sens où l'autre allait
	if (!GetVoiture() && CombatPermis() && Ligne.poursuite_piste_s > 0.f)
	{
		AllerVoir(DernierLieu + DerniereVitesse.GetClampedToMaxSize(800.0) * 1.5, Ligne.poursuite_piste_s);
	}
}

bool AHotPointPolicierIA::SuivreBruit(float DeltaS)
{
	if (!bCherche)
	{
		return false;
	}
	APawn* Moi = GetPawn();
	const double T = GetWorld()->GetTimeSeconds();
	if (!Moi || T >= BruitJusqua)
	{
		// rien trouvé : il reprend sa zone
		bCherche = false;
		StopMovement();
		DefinirCourse(false);
		PauseRestanteS = 0.f;
		if (bZoneConnue)
		{
			ChangerEtat(EstDansLaZone() ? EHotPointEtatPolicier::Recherche : EHotPointEtatPolicier::Arrivee);
		}
		return false;
	}
	if (FVector::Dist2D(Moi->GetActorLocation(), BruitLieu) < 300.f)
	{
		// Sur place, trois secteurs successifs avec un temps d’observation entre deux pivots.
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		DefinirCourse(false);
		if (InspectionDepuis < 0.0)
		{
			InspectionDepuis = T;
			CapInspection = Moi->GetActorRotation().Yaw;
			BruitJusqua = FMath::Min(BruitJusqua, T + 3.0);
		}
		const float Ecoule = static_cast<float>(T - InspectionDepuis);
		const float Sens = (GetUniqueID() & 1) ? 1.f : -1.f;
		const float Angle = 80.f * FMath::SmoothStep(0.f, .55f, Ecoule)
			+ 120.f * FMath::SmoothStep(.92f, 1.57f, Ecoule)
			+ 100.f * FMath::SmoothStep(1.95f, 2.55f, Ecoule);
		Moi->SetActorRotation(FRotator(0.f, CapInspection + Sens * Angle, 0.f));
		return true;
	}
	DefinirCourse(true);
	SuivreS -= DeltaS;
	if (GetMoveStatus() == EPathFollowingStatus::Idle && SuivreS <= 0.f)
	{
		SuivreS = 0.5f;
		if (MoveToLocation(BruitLieu, 200.f, true, true, true, false) == EPathFollowingRequestResult::Failed)
		{
			BruitJusqua = T;
		}
		else
		{
			bADejaMarche = true;
		}
	}
	return true;
}

bool AHotPointPolicierIA::Secourir(float DeltaS)
{
	APawn* Moi = GetPawn();
	UHotPointPolice* Police = Central();
	const auto Laisser = [this]
	{
		// l'action aussi : un blessé disparu entre-temps n'est plus valide, l'agent restait « au secours »
		if (Victime.IsValid() || Action == EHotPointActionPolicier::Secourir)
		{
			StopMovement();
			DefinirCourse(false);
			PauseRestanteS = 0.f;
			Action = EHotPointActionPolicier::Aucune;
		}
		if (SecoursS > 0.f) { GesteSecoursPolice(GetPawn(), nullptr); }
		Victime.Reset();
		SecoursS = 0.f;
		return false;
	};
	const bool bMenace = Etat == EHotPointEtatPolicier::Vu && Police && Police->EstArme(Cible.Get());
	if (!Victime.IsValid() && Action == EHotPointActionPolicier::Secourir) { return Laisser(); }
	if (!Moi || !Police || Force != EHotPointForce::Police || !CombatPermis() || bMenace || Police->VientDEtreTouche(this) || Police->EstPoste(this) || HotPointActeur::Neutralise(Moi))
	{
		return Laisser();
	}
	const auto ATerre = [](const AHotPointCivil* C) { return C && !C->EstMort() && C->GetBlessure() && C->GetBlessure()->EstATerre(); };
	const double Portee = HotPointSens::Reglage(TEXT("ia_secours_portee_m"), 25.f) * 100.0;
	if (!Victime.IsValid())
	{
		ChercheVictimeS -= DeltaS;
		if (ChercheVictimeS > 0.f)
		{
			return false;
		}
		ChercheVictimeS = 0.5f;
		const UHotPointFoule* Foule = UHotPointFoule::Get(this);
		double Mieux = Portee;
		for (AHotPointCivil* C : Foule ? Foule->Civils() : TArray<AHotPointCivil*>())
		{
			const double D = FVector::Dist(Moi->GetActorLocation(), C->GetActorLocation());
			// un seul agent par blessé : frapper un passant n'arrête pas toute la police
			if (D < Mieux && ATerre(C) && !Police->GetPoliciers().ContainsByPredicate([C](const AHotPointPolicierIA* P) { return P->GetVictime() == C; }))
			{
				Mieux = D;
				Victime = C;
			}
		}
		if (!Victime.IsValid())
		{
			return false;
		}
		StopMovement();
		SuivreS = 0.f;
	}
	AHotPointCivil* C = Victime.Get();
	if (!ATerre(C) || FVector::Dist(Moi->GetActorLocation(), C->GetActorLocation()) > Portee * 1.5)
	{
		return Laisser();
	}
	Action = EHotPointActionPolicier::Secourir;
	SuivreS -= DeltaS;
	// Deux capsules de 34 cm. L’ancien arrêt à 170 cm laissait le blessé hors de portée.
	if (FVector::DistSquared(Moi->GetActorLocation(), C->GetActorLocation()) > FMath::Square(94.0))
	{
		if (SecoursS > 0.f) { GesteSecoursPolice(Moi, nullptr); }
		SecoursS = 0.f;
		DefinirCourse(true);
		SuivreA(C, 5.f);
		return true;
	}
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		StopMovement();
	}
	DefinirCourse(false);
	const FVector VersBlesse = C->GetActorLocation() - Moi->GetActorLocation();
	if (VersBlesse.SizeSquared2D() > 1.0)
	{
		const FRotator Face(0.f, VersBlesse.Rotation().Yaw, 0.f);
		Moi->SetActorRotation(FMath::RInterpConstantTo(Moi->GetActorRotation(), Face, DeltaS, 540.f));
	}
	if (SecoursS <= 0.f) { GesteSecoursPolice(Moi, C); }
	SecoursS += DeltaS;
	if (SecoursS >= HotPointSens::Reglage(TEXT("ia_secours_s"), 3.f))
	{
		C->GetBlessure()->ServeurPnjRelever();
		UE_LOG(LogHotPoint, Display, TEXT("T37 : %s relève le civil %s"), *GetName(), *C->GetName());
		return Laisser();
	}
	return true;
}

void AHotPointPolicierIA::SurTouche(UHotPointSante* Sante, AActor* Auteur)
{
	if (UHotPointPolice* Police = Central())
	{
		Police->SurAgentTouche(this, Auteur);
	}
}
