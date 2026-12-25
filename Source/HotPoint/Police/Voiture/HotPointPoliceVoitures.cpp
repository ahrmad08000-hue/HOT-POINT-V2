// Les voitures des policiers IA : voir HotPointPoliceVoitures.h

#include "Police/Voiture/HotPointPoliceVoitures.h"

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Police/HotPointForcesDonnees.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "Salon/HotPointSalon.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointPoliceVoituresForme
{
	/** Débutant : jusqu'à ce niveau (T86, T91 : l'aide des premiers niveaux) */
	constexpr int32 NiveauDebutant = 4;
	/** Une voiture visible en ligne droite jusqu'à cette distance ne doit pas apparaître [cm] */
	constexpr float VueApparitionCm = 26000.f;
	/** Une voiture laissée disparaît si aucun joueur n'est à moins de cela, ni ne la voit à moins du double [cm] */
	constexpr float AbandonLoinCm = 6000.f;
	/** Voitures posées ici en même temps au plus, vides comprises : au-delà, les vides partent sans attendre */
	constexpr int32 MaxVoitures = 6;
	/** Le chemin jusqu'à la zone ne fait pas plus de fois la ligne droite */
	constexpr float DetourMax = 3.5f;
	constexpr int32 Essais = 40;
}

static TAutoConsoleVariable<int32> CVarVoituresPolice(
	TEXT("HotPoint.Police.Voitures"),
	1,
	TEXT("Policiers IA en voiture (08.15) : 0 jamais, 1 oui sauf pendant les essais automatiques des autres tâches, 2 toujours"));

UHotPointPoliceVoitures* UHotPointPoliceVoitures::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPoliceVoitures>() : nullptr;
}

bool UHotPointPoliceVoitures::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

bool UHotPointPoliceVoitures::Permises()
{
	const int32 Valeur = CVarVoituresPolice.GetValueOnGameThread();
	return Valeur >= 2 || (Valeur == 1 && !GIsAutomationTesting);
}

int32 UHotPointPoliceVoitures::NbEquipages(const UHotPointPolice& Police)
{
	int32 Nb = 0;
	for (const AHotPointPolicierIA* Agent : Police.GetPoliciers())
	{
		Nb += Agent && !Agent->EstHorsQuota() && (Agent->GetVoiture() || Agent->GetVoitureLaissee()) ? 1 : 0;
	}
	return Nb;
}

int32 UHotPointPoliceVoitures::Voulues(const FHotPointLignePolice& L, int32 Palier, bool bDebutants, int32& PalierConducteur)
{
	const int32 Nb = L.VoituresPourPalier(Palier);
	PalierConducteur = FMath::Clamp(bDebutants ? Palier - 1 : Palier, 2, 4);
	return bDebutants && Nb > 0 ? FMath::Max(1, Nb - 1) : Nb;
}

bool UHotPointPoliceVoitures::SontDebutants(const TArray<APlayerState*>& Joueurs)
{
	for (const APlayerState* J : Joueurs)
	{
		const UHotPointSalon* Salon = J ? J->FindComponentByClass<UHotPointSalon>() : nullptr;
		if (!Salon || !Salon->EstProfilLu() || Salon->GetNiveau(false) > HotPointPoliceVoituresForme::NiveauDebutant)
		{
			return false; // un seul joueur aguerri suffit : la police n'est pas plus douce parce qu'un débutant l'accompagne
		}
	}
	return Joueurs.Num() > 0;
}

bool UHotPointPoliceVoitures::UnJoueurVoit(const FVector& Lieu, float ProcheCm, float VueCm) const
{
	const UWorld* Monde = GetWorld();
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (!P)
		{
			continue;
		}
		const double D = FVector::Dist(P->GetActorLocation(), Lieu);
		if (D < ProcheCm)
		{
			return true;
		}
		if (D < VueCm)
		{
			// la caméra d'une voiture est derrière et plus haut qu'elle ; le sens du regard ne compte pas (il peut se retourner)
			FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureVue), false, P);
			const FVector Oeil = P->GetActorLocation() + FVector(0.0, 0.0, P->IsA<ACharacter>() ? 70.0 : 250.0);
			if (!Monde->LineTraceTestByChannel(Oeil, Lieu + FVector(0.0, 0.0, 120.0), ECC_Visibility, Q))
			{
				return true;
			}
		}
	}
	return false;
}

bool UHotPointPoliceVoitures::ChoisirDepart(const FHotPointLignePolice& L, const FVector& Centre, FVector& Lieu, float& LacetDeg)
{
	using namespace HotPointPoliceVoituresForme;
	const UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(this);
	UWorld* Monde = GetWorld();
	if (!C || !C->GetReseau().EstValide() || !Monde)
	{
		return false;
	}
	const FHotPointCirculationReseau& R = C->GetReseau();
	const FCollisionShape Caisse = FCollisionShape::MakeBox(FVector(270.f, 115.f, 55.f));
	for (int32 I = 0; I < Essais; ++I)
	{
		FVector Voie, Sens;
		if (!HotPointRoutesPolice::PointAuHasard(R, Centre, L.voiture_apparition_min_m * 100.f, L.voiture_apparition_max_m * 100.f, Hasard, Voie, Sens))
		{
			continue;
		}
		// le sol sous la voie, tout près de la hauteur du plan ; pas encore chargé là-bas : on n'y pose rien
		FHitResult Sol;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PoliceVoitureSol), false);
		if (!Monde->LineTraceSingleByChannel(Sol, Voie + FVector(0.0, 0.0, 250.0), Voie - FVector(0.0, 0.0, 400.0), ECC_Vehicle, Q) || Sol.ImpactNormal.Z < 0.8f)
		{
			continue;
		}
		const float Lacet = static_cast<float>(Sens.Rotation().Yaw);
		if (Monde->OverlapBlockingTestByChannel(Sol.ImpactPoint + FVector(0.0, 0.0, 95.0), FRotator(0.f, Lacet, 0.f).Quaternion(), ECC_Vehicle, Caisse, Q)
			|| UnJoueurVoit(Sol.ImpactPoint, L.voiture_loin_des_joueurs_m * 100.f, VueApparitionCm))
		{
			continue;
		}
		FHotPointCheminRoute Chemin;
		if (!HotPointRoutesPolice::Chemin(R, Voie, Sens, Centre, Chemin) || Chemin.bDemiTour || Chemin.LongueurCm > FVector::Dist2D(Voie, Centre) * DetourMax)
		{
			continue;
		}
		Lieu = Sol.ImpactPoint;
		LacetDeg = Lacet;
		return true;
	}
	return false;
}

AHotPointVoiture* UHotPointPoliceVoitures::Equiper(AHotPointPolicierIA* Agent, const FVector& Lieu, float LacetDeg, int32 PalierConducteur, int32 Rang)
{
	UWorld* Monde = GetWorld();
	if (!Agent || !Monde || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	const FTransform Ou(FRotator(0.f, LacetDeg, 0.f), Lieu + FVector(0.f, 0.f, 60.f));
	AHotPointVoiture* V = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!V)
	{
		return nullptr;
	}
	V->bGaree = false;
	V->TypeVoiture = TEXT("POLICE");
	// les modèles de la cour du commissariat, à tour de rôle : les joueurs les ont déjà en mémoire
	FHotPointLigneCommissariat Cour;
	if (HotPointForcesDonnees::TrouverCommissariat(Cour))
	{
		const TArray<FName> Modeles = HotPointForcesDonnees::Liste(Cour.voitures);
		if (Modeles.Num() > 0)
		{
			V->PreparerModele(Modeles[ProchainModele++ % Modeles.Num()]);
		}
	}
	V->FinishSpawning(Ou);
	Agent->DefinirConducteur(PalierConducteur, Rang);
	if (!V->EstVoitureValide() || !Agent->MonterEnVoiture(V))
	{
		V->Destroy();
		return nullptr;
	}
	Suivre(V);
	return V;
}

void UHotPointPoliceVoitures::Suivre(AHotPointVoiture* Voiture)
{
	if (Voiture)
	{
		Voitures.AddUnique(Voiture);
	}
}

bool UHotPointPoliceVoitures::RetirerSiPersonneNeVoit(AHotPointPolicierIA* Agent)
{
	using namespace HotPointPoliceVoituresForme;
	AHotPointVoiture* V = Agent ? Agent->GetVoiture() : nullptr;
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	if (!V || !Police || UnJoueurVoit(V->GetActorLocation(), AbandonLoinCm, AbandonLoinCm * 2.f))
	{
		return false;
	}
	Police->RetirerPolicier(Agent);
	V->Destroy();
	return true;
}

void UHotPointPoliceVoitures::Avancer(UHotPointPolice& Police, const FHotPointLignePolice& L, int32 PalierConducteur, float DeltaS)
{
	using namespace HotPointPoliceVoituresForme;
	int32 Rang = 0;
	TSet<const AHotPointVoiture*> Tenues;
	for (AHotPointPolicierIA* Agent : Police.GetPoliciers())
	{
		if (Agent && Agent->GetVoiture())
		{
			Tenues.Add(Agent->GetVoiture());
			if (!Agent->EstHorsQuota())
			{
				Agent->DefinirConducteur(PalierConducteur, Rang++ % 3);
			}
		}
	}
	// une fois par seconde : les voitures vides (abandonnées, ou volées puis laissées) partent quand personne n'est là
	ReleveS += DeltaS;
	if (ReleveS < 1.f)
	{
		return;
	}
	const float Pas = ReleveS;
	ReleveS = 0.f;
	Voitures.RemoveAll([](const TWeakObjectPtr<AHotPointVoiture>& V) { return !V.IsValid(); });
	for (auto It = VideDepuis.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	const bool bTrop = Voitures.Num() > MaxVoitures;
	for (const TWeakObjectPtr<AHotPointVoiture>& Faible : TArray<TWeakObjectPtr<AHotPointVoiture>>(Voitures))
	{
		AHotPointVoiture* V = Faible.Get();
		if (Tenues.Contains(V) || V->GetController() || V->GetConducteur())
		{
			VideDepuis.Remove(V);
			continue;
		}
		float& Depuis = VideDepuis.FindOrAdd(V);
		Depuis += Pas;
		if ((bTrop || Depuis >= L.voiture_abandon_s) && !UnJoueurVoit(V->GetActorLocation(), AbandonLoinCm, AbandonLoinCm * 2.f))
		{
			UE_LOG(LogHotPoint, Display, TEXT("08.15 : voiture de police laissée, retirée après %.0f s"), Depuis);
			V->Destroy();
		}
	}
}
