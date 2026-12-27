#include "Partie/HotPointProfilPartie.h"
#include "Planque/HotPointPlanque.h"

#include "Carriere/HotPointCarriere.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPlanPartie.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointSalon.h"

UHotPointProfilPartie* UHotPointProfilPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointProfilPartie>() : nullptr;
}

bool UHotPointProfilPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives();
}

void UHotPointProfilPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointCompteurPartie>();
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointProfilPartie::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointProfilPartie::SurMoment);
	}
	if (UHotPointProgressionPartie* X = Collection.InitializeDependency<UHotPointProgressionPartie>())
	{
		HFeuilles = X->OnFeuilles.AddUObject(this, &UHotPointProfilPartie::SurFeuilles);
	}
}

void UHotPointProfilPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this))
	{
		X->OnFeuilles.Remove(HFeuilles);
	}
	Super::Deinitialize();
}

bool UHotPointProfilPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointProfilPartie::SurAvance(float Avant, float Apres)
{
	if (!EstServeur() || Apres < ProchainTour)
	{
		return;
	}
	ProchainTour = Apres + 1.f;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this);
	if (!P || !X)
	{
		return;
	}
	// l'XP de carrière du camp de chacun, lue dans son profil (et relue s'il change de camp)
	for (APlayerState* J : P->GetJoueurs())
	{
		const EHotPointEquipe Camp = J ? P->GetCamp(J) : EHotPointEquipe::Aucune;
		const UHotPointSalon* Salon = UHotPointSalon::De(J);
		if (!Salon || (Camp != EHotPointEquipe::Bandit && Camp != EHotPointEquipe::Police))
		{
			continue;
		}
		const EHotPointEquipe* Deja = XpDonnee.Find(J);
		if (!Deja || *Deja != Camp)
		{
			const bool bPolice = Camp == EHotPointEquipe::Police;
			const int64 Xp = FMath::Max<int64>(Salon->GetXp(bPolice), HotPointProgression::XpPourNiveau(Salon->GetNiveau(bPolice)));
			X->ServeurDefinirXpCarriere(J, Xp);
			XpDonnee.Add(J, Camp);
		}
	}
}

void UHotPointProfilPartie::SurFeuilles(const TArray<FHotPointXpPartie>& Feuilles)
{
	const UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this);
	if (!EstServeur() || !K)
	{
		return;
	}
	const FHotPointBilanPartie& B = K->GetBilan();
	for (const FHotPointXpPartie& F : Feuilles)
	{
		APlayerState* J = F.Joueur.Get();
		UHotPointSalon* Salon = UHotPointSalon::De(J);
		if (!J || !Salon || Ecrits.Contains(J) || (F.Camp != EHotPointEquipe::Bandit && F.Camp != EHotPointEquipe::Police))
		{
			continue;
		}
		const FHotPointLigneBilan* L = B.Lignes.FindByPredicate([J](const FHotPointLigneBilan& X) { return X.Joueur == J; });
		int32 Dollars = L ? FMath::Max(L->DollarsGagnes, L->Dollars) : 0;
		// T15 : les travaux avancent ; ce qui est gardé pour la planque n'est pas payé, le receleur attitré ajoute sa part
		const bool bSorti = F.Camp == EHotPointEquipe::Bandit && Dollars > 0;
		if (UHotPointPlanque* Planque = UHotPointPlanque::De(J)) { Dollars = Planque->ServeurFinDePartie(F, Dollars, bSorti); }
		// T102 à T107 : la facture de la partie : solde du policier, gros lots, voiture, équipement, logement
		Dollars = Salon->ServeurFacturer(F.Camp == EHotPointEquipe::Police, Dollars, F, L, bSorti || UHotPointPlanque::VraiePartie(F));
		Salon->ServeurEcrireFinDePartie(F.Camp == EHotPointEquipe::Police, F.XpTotale, Dollars);
		// T12 : la carrière après l'XP (le niveau a pu monter), puis tout est enregistré
		if (UHotPointCarriere* Carriere = L ? UHotPointCarriere::De(J) : nullptr)
		{
			// T26 : pas sorti avant la fin : la notoriété pas encaissée est perdue
			if (F.Camp == EHotPointEquipe::Bandit) { Carriere->ServeurPerdreEnJeu(false); }
			// T23 : le plan jugé pendant la partie (voleur seulement)
			const UHotPointPlanPartie* Plans = F.Camp == EHotPointEquipe::Bandit ? UHotPointPlanPartie::Get(this) : nullptr;
			Carriere->ServeurFinDePartie(F, *L, Plans ? Plans->GetPlan(J) : NAME_None, Plans ? Plans->Verdict(J) : -1);
			Salon->ServeurSauver();
		}
		Ecrits.Add(J);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Profil : fin de partie écrite pour %d joueur(s)"), Ecrits.Num());
}

void UHotPointProfilPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		// une partie neuve : l'XP de carrière est relue (elle a monté), chacun peut être écrit de nouveau
		XpDonnee.Reset();
		Ecrits.Reset();
		ProchainTour = -1.f;
		if (const UHotPointPartie* P = UHotPointPartie::Get(this); P && EstServeur())
		{
			for (APlayerState* J : P->GetJoueurs())
			{
				if (UHotPointPlanque* Planque = UHotPointPlanque::De(J)) { Planque->ServeurDebutPartie(); }
				if (UHotPointCarriere* Carriere = UHotPointCarriere::De(J))
				{
					Carriere->ServeurDebutPartie();
				}
			}
		}
	}
}
