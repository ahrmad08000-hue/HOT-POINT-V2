// Un militaire IA : voir HotPointMilitaireIA.h

#include "Police/HotPointMilitaireIA.h"
#include "Police/HotPointForces.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

AHotPointMilitaireIA::AHotPointMilitaireIA()
{
	PrimaryActorTick.bCanEverTick = true;
	// un état de joueur : le camp Police (forces de l'ordre) et « bot », comme les policiers IA
	bWantsPlayerState = true;
	bSetControlRotationFromPawnOrientation = true;
}

UHotPointForces* AHotPointMilitaireIA::EtatMajor() const
{
	return UHotPointForces::Get(this);
}

void AHotPointMilitaireIA::DefinirLigne(const FHotPointLigneForce& NouvelleLigne)
{
	Ligne = NouvelleLigne;
	bLigne = true;
	bMarcheAppliquee = false;
	// ne peut pas être vaincu (GAME_DESIGN §1, colonne intouchable) : aucun dégât ne compte, jamais à terre
	if (const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetPawn()))
	{
		if (UHotPointSante* Sante = Perso->GetComposantSante())
		{
			Sante->ServeurDefinirIntouchable(Ligne.intouchable != 0);
		}
	}
}

void AHotPointMilitaireIA::DefinirCible(APawn* NouvelleCible)
{
	if (Cible.Get() != NouvelleCible)
	{
		Cible = NouvelleCible;
		ContactS = 0.f;
		ProchainCheminS = 0.f;
	}
	if (NouvelleCible)
	{
		ProchainChoixS = 5.f; // une cible donnée (par l'état-major ou par le choix) est gardée au moins 5 s
	}
}

void AHotPointMilitaireIA::OnPossess(APawn* Pion)
{
	Super::OnPossess(Pion);
	if (AHotPointEtatJoueur* EtatJoueur = GetPlayerState<AHotPointEtatJoueur>())
	{
		EtatJoueur->ServeurDefinirEquipe(EHotPointEquipe::Police);
		EtatJoueur->SetIsABot(true);
	}
	bMarcheAppliquee = false;
}

void AHotPointMilitaireIA::AppliquerMarche()
{
	AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetPawn());
	if (!Perso || !Perso->EstLigneValide() || !bLigne || Ligne.marche_cm_s <= 0.f)
	{
		return;
	}
	// le personnage relit sa vitesse dans SA ligne à chaque image : une copie avec la marche des militaires, sans course
	FHotPointLigneJoueur L = Perso->GetLigne();
	L.vitesse_marche_cm_s = Ligne.marche_cm_s;
	L.vitesse_course_cm_s = Ligne.marche_cm_s;
	Perso->AppliquerLigne(L);
	bMarcheAppliquee = true;
}

void AHotPointMilitaireIA::Retirer()
{
	StopMovement();
	APawn* Pion = GetPawn();
	UnPossess();
	if (Pion)
	{
		Pion->Destroy();
	}
	Destroy();
}

void AHotPointMilitaireIA::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (GetPawn() && HasAuthority())
	{
		Avancer(DeltaTime);
	}
}

const AActor* AHotPointMilitaireIA::CorpsDe(const APawn* Joueur)
{
	const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(Joueur);
	if (Perso && Perso->EstEnVoiture())
	{
		return Perso->GetVoiture();
	}
	return Joueur;
}

APawn* AHotPointMilitaireIA::ChoisirCible() const
{
	const UHotPointForces* Forces = EtatMajor();
	const APawn* Moi = GetPawn();
	if (!Forces || !Moi)
	{
		return nullptr;
	}
	// le plus proche parmi ceux qui n'ont pas encore leurs poursuivants (par_joueur : 2 chacun), sinon le plus proche de tous :
	// les militaires se répartissent au lieu de converger tous sur un seul joueur
	APawn* Meilleure = nullptr;
	APawn* MeilleureLibre = nullptr;
	double MeilleureDistance = 0.0;
	double MeilleureDistanceLibre = 0.0;
	const int32 ParJoueur = FMath::Max(1, Ligne.par_joueur);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!Pion || !Forces->EstCibleDesMilitaires(Pion))
		{
			continue;
		}
		const AActor* Corps = CorpsDe(Pion);
		const double Distance = FVector::DistSquared(Corps ? Corps->GetActorLocation() : Pion->GetActorLocation(), Moi->GetActorLocation());
		if (!Meilleure || Distance < MeilleureDistance)
		{
			Meilleure = Pion;
			MeilleureDistance = Distance;
		}
		const int32 Poursuivants = Forces->NbPoursuivants(Pion) - (Cible.Get() == Pion ? 1 : 0);
		if (Poursuivants < ParJoueur && (!MeilleureLibre || Distance < MeilleureDistanceLibre))
		{
			MeilleureLibre = Pion;
			MeilleureDistanceLibre = Distance;
		}
	}
	return MeilleureLibre ? MeilleureLibre : Meilleure;
}

void AHotPointMilitaireIA::Avancer(float DeltaS)
{
	APawn* Moi = GetPawn();
	UHotPointForces* Forces = EtatMajor();
	if (!Moi || !Forces)
	{
		return;
	}
	if (!bMarcheAppliquee)
	{
		AppliquerMarche();
	}

	// la cible : gardée tant qu'elle reste libre (une cible arrêtée ou partie est lâchée tout de suite) ; revue toutes les 5 s, mais
	// jamais en plein contact (on ne lâche pas un joueur qu'on est en train d'arrêter)
	ProchainChoixS -= DeltaS;
	APawn* Actuelle = Cible.Get();
	if (!Actuelle || !Forces->EstCibleDesMilitaires(Actuelle) || (ProchainChoixS <= 0.f && ContactS <= 0.f))
	{
		DefinirCible(ChoisirCible());
		ProchainChoixS = 5.f;
		Actuelle = Cible.Get();
	}
	if (!Actuelle)
	{
		StopMovement();
		ContactS = 0.f;
		return;
	}

	// l'arrestation : à moins de arret_distance_m pendant arret_duree_s sans interruption
	const AActor* Corps = CorpsDe(Actuelle);
	const FVector But = Corps ? Corps->GetActorLocation() : Actuelle->GetActorLocation();
	const double Distance = FVector::Dist(Moi->GetActorLocation(), But);
	const double Portee = FMath::Max(1.f, Ligne.arret_distance_m) * 100.0;
	if (Distance <= Portee && Forces->PeutEtreArreteMaintenant(Actuelle))
	{
		ContactS += DeltaS;
		if (Ligne.arret_duree_s > 0.f && ContactS >= Ligne.arret_duree_s)
		{
			if (Forces->ServeurArreterParMilitaires(Actuelle, Moi))
			{
				++NbArrestations;
			}
			DefinirCible(nullptr);
			ProchainChoixS = 0.f;
			return;
		}
	}
	else
	{
		ContactS = 0.f;
	}

	// la marche : par le maillage de navigation (chemin redemandé chaque demi-seconde, la cible bouge) ; sans maillage, tout droit
	ProchainCheminS -= DeltaS;
	if (!bToutDroit && ProchainCheminS <= 0.f)
	{
		ProchainCheminS = 0.5f;
		const EPathFollowingRequestResult::Type Resultat = MoveToLocation(But, static_cast<float>(Portee * 0.4), false, true, true, false);
		bToutDroit = Resultat == EPathFollowingRequestResult::Failed;
	}
	if (bToutDroit)
	{
		FVector Vers = But - Moi->GetActorLocation();
		Vers.Z = 0.0;
		if (Vers.Size() > Portee * 0.4)
		{
			Moi->AddMovementInput(Vers.GetSafeNormal(), 1.f);
		}
		// un maillage peut apparaître (construit au départ du serveur) : on réessaie le chemin de temps en temps
		if (ProchainCheminS <= -5.f)
		{
			bToutDroit = false;
		}
	}
}
