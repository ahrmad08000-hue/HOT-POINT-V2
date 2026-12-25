// La chaleur : voir HotPointChaleur.h

#include "Heat/HotPointChaleur.h"
#include "Competences/HotPointCompetences.h"
#include "Piste/HotPointPiste.h"
#include "Partie/HotPointPartie.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointEtatJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Stats/Stats.h"

namespace
{
	/** Les noms des actes que Heat connaît par type de crime (les points sont dans ChaleurActes.csv) */
	FName ActeParDefaut(EHotPointTypeCrime Type)
	{
		switch (Type)
		{
		case EHotPointTypeCrime::Alarme: return TEXT("CAMBRIOLAGE");
		case EHotPointTypeCrime::VolVoiture: return TEXT("VOL_VOITURE");
		default: return NAME_None;
		}
	}
}

UHotPointChaleur* UHotPointChaleur::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointChaleur>() : nullptr;
}

bool UHotPointChaleur::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointChaleur::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointEvenements>();
	Brancher(UHotPointEvenements::Get(this));
}

void UHotPointChaleur::Deinitialize()
{
	if (UHotPointEvenements* Evenements = Canal.Get())
	{
		Evenements->OnCrime.Remove(HCrime);
		Evenements->OnMonte.Remove(HMonte);
		Evenements->OnVuParPolice.Remove(HVu);
		Evenements->OnPlanque.Remove(HPlanque);
		Evenements->OnButinPorte.Remove(HButin);
	}
	Canal.Reset();
	Super::Deinitialize();
}

TStatId UHotPointChaleur::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointChaleur, STATGROUP_Tickables);
}

void UHotPointChaleur::Brancher(UHotPointEvenements* Evenements)
{
	if (UHotPointEvenements* Ancien = Canal.Get())
	{
		Ancien->OnCrime.Remove(HCrime);
		Ancien->OnMonte.Remove(HMonte);
		Ancien->OnVuParPolice.Remove(HVu);
		Ancien->OnPlanque.Remove(HPlanque);
		Ancien->OnButinPorte.Remove(HButin);
	}
	Canal = Evenements;
	if (Evenements)
	{
		HCrime = Evenements->OnCrime.AddUObject(this, &UHotPointChaleur::SurCrime);
		HMonte = Evenements->OnMonte.AddUObject(this, &UHotPointChaleur::SurMonte);
		HVu = Evenements->OnVuParPolice.AddUObject(this, &UHotPointChaleur::SurVuParPolice);
		HPlanque = Evenements->OnPlanque.AddUObject(this, &UHotPointChaleur::SurPlanque);
		HButin = Evenements->OnButinPorte.AddUObject(this, &UHotPointChaleur::SurButinPorte);
	}
}

void UHotPointChaleur::RechargerTables()
{
	Paliers = HotPointTablesJeu::Paliers();
	if (!HotPointTablesJeu::TrouverOubli(Oubli))
	{
		Oubli = FHotPointLigneOubli();
	}
	bTablesChargees = true;
}

bool UHotPointChaleur::PeutAgir() const
{
	const UWorld* Monde = GetWorld();
	return !Monde || UHotPointEvenements::DiffuseDans(Monde->GetNetMode());
}

bool UHotPointChaleur::PalierPour(float Chaleur, FHotPointLignePalierChaleur& LigneOut) const
{
	if (Chaleur <= 0.f)
	{
		return false;
	}
	const int32 Entiere = FMath::Clamp(FMath::CeilToInt(Chaleur), 1, 100);
	for (const FHotPointLignePalierChaleur& Palier : Paliers)
	{
		if (Entiere >= Palier.chaleur_min && Entiere <= Palier.chaleur_max)
		{
			LigneOut = Palier;
			return true;
		}
	}
	return false;
}

int32 UHotPointChaleur::PalierDe(float Chaleur) const
{
	FHotPointLignePalierChaleur Palier;
	return PalierPour(Chaleur, Palier) ? Palier.palier : 0;
}

bool UHotPointChaleur::TrouverPalierNumero(int32 Numero, FHotPointLignePalierChaleur& LigneOut) const
{
	for (const FHotPointLignePalierChaleur& Palier : Paliers)
	{
		if (Palier.palier == Numero)
		{
			LigneOut = Palier;
			return true;
		}
	}
	return false;
}

bool UHotPointChaleur::DerniereZone(const AHotPointEtatJoueur* Etat, FZone& ZoneOut) const
{
	for (const TPair<TWeakObjectPtr<AHotPointEtatJoueur>, TSharedPtr<FFiche>>& Paire : Fiches)
	{
		if (Paire.Key.Get() == Etat && Paire.Value.IsValid() && Paire.Value->bZoneDonnee)
		{
			ZoneOut = Paire.Value->DerniereZone;
			return true;
		}
	}
	return false;
}

UHotPointChaleur::FFiche* UHotPointChaleur::FicheDe(AActor* Joueur, AActor* Autre, AHotPointEtatJoueur** EtatOut)
{
	AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Joueur);
	if (!Etat && Autre)
	{
		Etat = AHotPointEtatJoueur::De(Autre);
	}
	if (!Etat)
	{
		return nullptr;
	}
	TSharedPtr<FFiche>& Fiche = Fiches.FindOrAdd(Etat);
	if (!Fiche.IsValid())
	{
		Fiche = MakeShared<FFiche>();
	}
	if (Joueur)
	{
		Fiche->Joueur = Joueur;
	}
	if (EtatOut)
	{
		*EtatOut = Etat;
	}
	return Fiche.Get();
}

// ============================================================================================================
// Les événements
// ============================================================================================================

void UHotPointChaleur::SurCrime(const FHotPointCrime& Crime)
{
	if (!PeutAgir())
	{
		return;
	}
	if (!bTablesChargees)
	{
		RechargerTables();
	}

	AHotPointEtatJoueur* Etat = nullptr;
	FFiche* Fiche = FicheDe(Crime.Auteur, nullptr, &Etat);
	if (!Fiche || Etat->GetEquipe() == EHotPointEquipe::Police)
	{
		return; // la police n'a jamais de chaleur
	}

	float Points = 0.f;
	const FName Acte = Crime.Acte.IsNone() ? ActeParDefaut(Crime.Type) : Crime.Acte;
	FHotPointLigneActeChaleur Ligne;
	if (!Acte.IsNone() && HotPointTablesJeu::TrouverActeChaleur(Acte, Ligne))
	{
		// T13 : un acte discret (qui ne rend pas recherché) chauffe moins entre de bonnes mains
		Points += Ligne.rend_recherche ? Ligne.points : HotPointCompetences::Reduire(Etat, TEXT("CHALEUR_DISCRETE"), Ligne.points);
	}
	if (Crime.ValeurButin > 0.f && HotPointTablesJeu::TrouverActeChaleur(TEXT("BUTIN_PAR_100_PIECES"), Ligne))
	{
		Points += HotPointCompetences::Reduire(Etat, TEXT("CHALEUR_BUTIN"), Ligne.points * Crime.ValeurButin / 100.f);
	}

	if (Points > 0.f)
	{
		AjouterChaleur(Etat, *Fiche, Points, Crime.Lieu);
	}
	else if (Etat->GetChaleur() > 0.f)
	{
		// un délit sans point de chaleur remet quand même la barre d'oubli à zéro (« nouveau délit »)
		Fiche->DernierDelit = Crime.Lieu;
		Fiche->VuDepuisS = 0.f;
		Etat->ServeurDefinirOubli(0.f);
	}
}

void UHotPointChaleur::SurMonte(AActor* Joueur, AActor* Voiture)
{
	if (!PeutAgir())
	{
		return;
	}
	if (!bTablesChargees)
	{
		RechargerTables();
	}

	AHotPointEtatJoueur* Etat = nullptr;
	FFiche* Fiche = FicheDe(Joueur, Voiture, &Etat);
	if (!Fiche)
	{
		return;
	}
	// « changer de voiture » : monter dans une voiture autre que la dernière
	const bool bChange = Fiche->DerniereVoiture.IsValid() && Fiche->DerniereVoiture.Get() != Voiture;
	Fiche->DerniereVoiture = Voiture;

	const float Chaleur = Etat->GetChaleur();
	FHotPointLignePalierChaleur Palier;
	if (!bChange || Chaleur <= 0.f || Etat->GetEquipe() == EHotPointEquipe::Police || !PalierPour(Chaleur, Palier))
	{
		return;
	}
	if (Fiche->PalierBonusVoiture == Palier.palier)
	{
		return; // une seule fois par palier
	}
	Fiche->PalierBonusVoiture = Palier.palier;

	const float Barre = Etat->GetOubli() + Oubli.bonus_voiture;
	if (Barre >= 1.f)
	{
		BaisserUnPalier(Etat, *Fiche, Palier);
	}
	else
	{
		Etat->ServeurDefinirOubli(Barre);
	}
}

void UHotPointChaleur::SurVuParPolice(AActor* Joueur, bool bVu)
{
	if (PeutAgir())
	{
		if (FFiche* Fiche = FicheDe(Joueur))
		{
			Fiche->bVu = bVu;
			if (!bVu)
			{
				Fiche->VuDepuisS = 0.f;
			}
		}
	}
}

void UHotPointChaleur::SurPlanque(AActor* Joueur, bool bEnPlanque)
{
	if (PeutAgir())
	{
		if (FFiche* Fiche = FicheDe(Joueur))
		{
			Fiche->bPlanque = bEnPlanque;
		}
	}
}

void UHotPointChaleur::SurButinPorte(AActor* Joueur, bool bPorte)
{
	if (PeutAgir())
	{
		if (FFiche* Fiche = FicheDe(Joueur))
		{
			Fiche->bButin = bPorte;
		}
	}
}

// ============================================================================================================
// La chaleur, la zone, le temps
// ============================================================================================================

void UHotPointChaleur::DiffuserChaleur(AHotPointEtatJoueur* Etat, FFiche& Fiche, float Ancienne)
{
	if (UHotPointEvenements* Evenements = Canal.Get())
	{
		if (!FMath::IsNearlyEqual(Ancienne, Etat->GetChaleur()))
		{
			Evenements->DiffuserChaleurChangee(Fiche.Joueur.Get(), Ancienne, Etat->GetChaleur());
		}
	}
}

void UHotPointChaleur::AjouterChaleur(AHotPointEtatJoueur* Etat, FFiche& Fiche, float Points, const FVector& Lieu)
{
	const float Ancienne = Etat->GetChaleur();
	Etat->ServeurDefinirChaleur(Ancienne + Points);
	const float Nouvelle = Etat->GetChaleur();

	Fiche.DernierDelit = Lieu;
	Fiche.VuDepuisS = 0.f;
	Etat->ServeurDefinirOubli(0.f); // nouveau délit : la barre repart de zéro
	if (PalierDe(Nouvelle) != PalierDe(Ancienne))
	{
		Fiche.PalierBonusVoiture = 0; // le bonus « changer de voiture » se renouvelle à chaque palier
	}

	// la zone est donnée tout de suite, puis toutes les `zone_periode_s`
	FHotPointLignePalierChaleur Palier;
	if (PalierPour(Nouvelle, Palier))
	{
		DonnerLaZone(Etat, Fiche, Palier);
	}
	DiffuserChaleur(Etat, Fiche, Ancienne);
}

void UHotPointChaleur::BaisserUnPalier(AHotPointEtatJoueur* Etat, FFiche& Fiche, const FHotPointLignePalierChaleur& Palier)
{
	const float Ancienne = Etat->GetChaleur();
	FHotPointLignePalierChaleur Dessous;
	// la chaleur redescend au sommet du palier inférieur ; du palier 1, elle tombe à zéro
	const float Nouvelle = (Palier.palier > 1 && TrouverPalierNumero(Palier.palier - 1, Dessous)) ? static_cast<float>(Dessous.chaleur_max) : 0.f;
	Etat->ServeurDefinirChaleur(Nouvelle);
	Etat->ServeurDefinirOubli(0.f);
	Fiche.VuDepuisS = 0.f;
	Fiche.PalierBonusVoiture = 0;
	if (Nouvelle <= 0.f)
	{
		Fiche.bZoneDonnee = false;
	}
	else
	{
		Fiche.ZoneRestanteS = FMath::Min(Fiche.ZoneRestanteS, Dessous.zone_periode_s);
	}
	DiffuserChaleur(Etat, Fiche, Ancienne);
}

void UHotPointChaleur::DonnerLaZone(AHotPointEtatJoueur* Etat, FFiche& Fiche, const FHotPointLignePalierChaleur& Palier)
{
	// 03.2 (R2) : pendant une partie jouée, la piste décide : la police n'apprend rien par magie, plus de zone à période fixe,
	// seuls les points chauds des signalements (UHotPointPiste::PoserPoint) donnent la zone. Hors partie (jeu libre, salon) ou
	// sans piste (regles_actives 0), la piste ne reçoit rien (ServeurSignaler refuse) : l'ancienne zone reste en repli.
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	if (UHotPointPiste::Get(this) && Partie && Partie->EstJouee())
	{
		return;
	}
	FZone Zone;
	Zone.RayonCm = Palier.zone_rayon_m * 100.f;
	if (Palier.zone_sur_dernier_delit || !Fiche.Joueur.IsValid())
	{
		Zone.Centre = Fiche.DernierDelit;
	}
	else
	{
		// le joueur est toujours dans la zone, mais pas au milieu : on ne donne jamais sa position exacte
		const float Decalage = Zone.RayonCm * Palier.zone_decalage_pct * 0.01f * FMath::FRand();
		const float Angle = FMath::FRand() * UE_TWO_PI;
		Zone.Centre = Fiche.Joueur->GetActorLocation() + FVector(FMath::Cos(Angle) * Decalage, FMath::Sin(Angle) * Decalage, 0.f);
	}
	Fiche.DerniereZone = Zone;
	Fiche.bZoneDonnee = true;
	Fiche.ZoneRestanteS = Palier.zone_periode_s;
	if (UHotPointEvenements* Evenements = Canal.Get())
	{
		Evenements->DiffuserZoneRecherche(Fiche.Joueur.Get(), Zone.Centre, Zone.RayonCm);
	}
}

void UHotPointChaleur::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (PeutAgir())
	{
		Avancer(DeltaTime);
	}
}

void UHotPointChaleur::Avancer(float DeltaS)
{
	if (!bTablesChargees)
	{
		RechargerTables();
	}

	// une copie : un abonné peut ajouter un joueur pendant une diffusion
	TArray<TPair<TWeakObjectPtr<AHotPointEtatJoueur>, TSharedPtr<FFiche>>> Joueurs;
	for (auto It = Fiches.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
		else
		{
			Joueurs.Emplace(It.Key(), It.Value());
		}
	}

	for (const TPair<TWeakObjectPtr<AHotPointEtatJoueur>, TSharedPtr<FFiche>>& Paire : Joueurs)
	{
		AHotPointEtatJoueur* Etat = Paire.Key.Get();
		FFiche* Fiche = Paire.Value.Get();
		FHotPointLignePalierChaleur Palier;
		if (!Etat || !Fiche || Etat->GetEquipe() == EHotPointEquipe::Police || !PalierPour(Etat->GetChaleur(), Palier))
		{
			continue;
		}

		// la zone de recherche, toutes les `zone_periode_s`
		Fiche->ZoneRestanteS -= DeltaS;
		if (Fiche->ZoneRestanteS <= 0.f)
		{
			DonnerLaZone(Etat, *Fiche, Palier);
		}

		// « Se faire oublier » : figée si un policier voit le joueur, remise à zéro s'il le voit trop longtemps
		if (Fiche->bVu)
		{
			Fiche->VuDepuisS += DeltaS;
			if (Fiche->VuDepuisS > Oubli.vu_remise_a_zero_s)
			{
				Etat->ServeurDefinirOubli(0.f);
			}
			continue;
		}
		Fiche->VuDepuisS = 0.f;

		float Vitesse = Oubli.duree_palier_s > 0.f ? 1.f / Oubli.duree_palier_s : 0.f;
		if (Fiche->bPlanque)
		{
			Vitesse *= Oubli.multiplicateur_planque;
		}
		if (Fiche->bButin)
		{
			Vitesse *= Oubli.multiplicateur_butin;
		}
		Vitesse = HotPointCompetences::Augmenter(Etat, TEXT("OUBLI"), Vitesse);
		if (Palier.palier >= Oubli.palier_planque_seulement && !Fiche->bPlanque)
		{
			Vitesse = 0.f; // aux paliers hauts, on ne se fait oublier qu'en planque
		}

		const float Barre = Etat->GetOubli() + Vitesse * DeltaS;
		if (Barre >= 1.f)
		{
			BaisserUnPalier(Etat, *Fiche, Palier);
		}
		else if (Vitesse > 0.f)
		{
			Etat->ServeurDefinirOubli(Barre);
		}
	}
}
