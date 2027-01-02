#include "Partie/HotPointCompteurPartie.h"
#include "Core/HotPointEtatJoueur.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Core/HotPointEvenements.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointViesPartie.h"
#include "Prison/HotPointPrison.h"
#include "Police/HotPointPolice.h"

namespace
{
	APlayerState* CompteurEtatDe(AActor* Acteur)
	{
		if (APlayerState* PS = Cast<APlayerState>(Acteur))
		{
			return PS;
		}
		const APawn* Pion = Cast<APawn>(Acteur);
		return Pion ? Pion->GetPlayerState() : nullptr;
	}

	int32 CompteurEntier(const TCHAR* Nom, float ParDefaut)
	{
		return FMath::RoundToInt(HotPointPartieDonnees::Reglage(Nom, ParDefaut));
	}
}

UHotPointCompteurPartie* UHotPointCompteurPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointCompteurPartie>() : nullptr;
}

bool UHotPointCompteurPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointCompteurPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>();
	if (P)
	{
		HMoment = P->OnMoment.AddUObject(this, &UHotPointCompteurPartie::SurMoment);
		HAvance = P->OnAvance.AddUObject(this, &UHotPointCompteurPartie::SurAvance);
		HInscrit = P->OnJoueurInscrit.AddLambda([this](APlayerState*) { Recompter(); });
		HParti = P->OnJoueurParti.AddLambda([this](APlayerState*) { Recompter(); VerifierFinTot(); });
		HCamp = P->OnCampDefini.AddLambda([this](APlayerState*) { Recompter(); });
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		HAbsent = D->OnAbsent.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FCompte C;
			if (Comptes.RemoveAndCopyValue(J, C))
			{
				ComptesAbsents.Add(A.Identite, C);
			}
			ATerre.Remove(J);
			Recompter();
		});
		HRevenu = D->OnRevenu.AddLambda([this](APlayerState* J, const FHotPointAbsence& A)
		{
			FCompte C;
			if (ComptesAbsents.RemoveAndCopyValue(A.Identite, C))
			{
				Comptes.Add(J, C);
			}
			Recompter();
		});
		// fin d'une absence : sa place est libérée, la fin plus tôt est revue (le dernier voleur n'est pas revenu)
		HAbsenceFinie = D->OnAbsenceFinie.AddLambda([this](const FHotPointAbsence& A, bool)
		{
			ComptesAbsents.Remove(A.Identite);
			Recompter();
			VerifierFinTot();
		});
	}
	if (V)
	{
		HVie = V->OnViePerdue.AddUObject(this, &UHotPointCompteurPartie::SurViePerdue);
		HPlace = V->OnPlaceRendueIA.AddLambda([this](APlayerState*, EHotPointRemplacant) { Recompter(); });
		HEtatVie = V->OnEtatChange.AddLambda([this](APlayerState* J, EHotPointEtatVie, EHotPointEtatVie)
		{
			ATerre.Remove(J); // mort, éliminé, parti : plus à terre
			Recompter();
			VerifierFinTot();
		});
	}
}

void UHotPointCompteurPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
		P->OnAvance.Remove(HAvance);
		P->OnJoueurInscrit.Remove(HInscrit);
		P->OnJoueurParti.Remove(HParti);
		P->OnCampDefini.Remove(HCamp);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnViePerdue.Remove(HVie);
		V->OnEtatChange.Remove(HEtatVie);
		V->OnPlaceRendueIA.Remove(HPlace);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
		D->OnRevenu.Remove(HRevenu);
		D->OnAbsenceFinie.Remove(HAbsenceFinie);
	}
	if (UWorld* Monde = GetWorld())
	{
		if (UHotPointEvenements* E = Monde->GetSubsystem<UHotPointEvenements>())
		{
			E->OnMisATerre.Remove(HATerre);
			E->OnReleve.Remove(HReleve);
		}
		if (UHotPointPrison* Prison = Monde->GetSubsystem<UHotPointPrison>())
		{
			Prison->OnArrestationConfirmee.Remove(HPrison);
		}
	}
	Super::Deinitialize();
}

void UHotPointCompteurPartie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	if (UHotPointEvenements* E = Monde.GetSubsystem<UHotPointEvenements>())
	{
		HATerre = E->OnMisATerre.AddUObject(this, &UHotPointCompteurPartie::SurMisATerre);
		HReleve = E->OnReleve.AddUObject(this, &UHotPointCompteurPartie::SurReleve);
	}
	if (HotPointPartieDonnees::Reglage(TEXT("ecouter_prison"), 1.f) > 0.5f)
	{
		if (UHotPointPrison* Prison = Monde.GetSubsystem<UHotPointPrison>())
		{
			HPrison = Prison->OnArrestationConfirmee.AddUObject(this, &UHotPointCompteurPartie::SurPrisonConfirmee);
		}
	}
	Remettre();
}

bool UHotPointCompteurPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

UHotPointCompteurPartie::FCompte& UHotPointCompteurPartie::Compte(APlayerState* Joueur)
{
	return Comptes.FindOrAdd(Joueur);
}

// ---- Entrées --------------------------------------------------------------------------------------------------

bool UHotPointCompteurPartie::ServeurAjouterExtraction(APlayerState* Voleur, int32 Dollars)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!EstServeur() || !P || !P->EstJouee() || Dollars < 0 || P->GetCamp(Voleur) != EHotPointEquipe::Bandit)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Compteur : extraction refusée (%d $)"), Dollars);
		return false;
	}
	FCompte& C = Compte(Voleur);
	C.Dollars += Dollars;
	++C.Extractions;
	Compteur.DollarsVoleurs += Dollars;
	UE_LOG(LogHotPoint, Display, TEXT("Compteur : %s extrait %d $ (voleurs %d $)"), *Voleur->GetPlayerName(), Dollars, Compteur.DollarsVoleurs);
	Recompter();
	OnExtraction.Broadcast(Voleur, Dollars);
	return true;
}

int32 UHotPointCompteurPartie::ServeurSignalerSaisie(EHotPointSaisie Source, int32 ValeurButin, APlayerState* Policier)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const bool bMoment = P && (P->EstJouee() || (Source == EHotPointSaisie::FinDePartie && P->GetMoment() == EHotPointMomentPartie::Bilan && !bBilan));
	if (!EstServeur() || !bMoment || ValeurButin < 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Compteur : saisie refusée (%d $)"), ValeurButin);
		return -1;
	}
	float Part = 100.f;
	switch (Source)
	{
	case EHotPointSaisie::Arrestation: Part = HotPointPartieDonnees::Reglage(TEXT("saisie_arrestation_pct"), 100.f); break;
	case EHotPointSaisie::SacMort: Part = HotPointPartieDonnees::Reglage(TEXT("sac_mort_saisi_police_pct"), 50.f); break;
	default: break;
	}
	const int32 Dollars = FMath::RoundToInt(ValeurButin * FMath::Clamp(Part, 0.f, 100.f) / 100.f);
	Compteur.DollarsPolice += Dollars;
	if (Policier && P->GetCamp(Policier) == EHotPointEquipe::Police)
	{
		Compte(Policier).Dollars += Dollars;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Compteur : saisie de %d $ sur %d (police %d $)"), Dollars, ValeurButin, Compteur.DollarsPolice);
	Recompter();
	OnSaisie.Broadcast(Policier && P->GetCamp(Policier) == EHotPointEquipe::Police ? Policier : nullptr, Dollars);
	return Dollars;
}

void UHotPointCompteurPartie::ServeurDefinirForcesIA(int32 PlacesTenues, int32 Debout)
{
	if (!EstServeur())
	{
		return;
	}
	bIAFournie = true;
	IAPlaces = FMath::Max(0, PlacesTenues);
	IADebout = FMath::Clamp(Debout, 0, IAPlaces);
	Recompter();
}

// ---- Abonnements ----------------------------------------------------------------------------------------------

void UHotPointCompteurPartie::SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs)
{
	if (!HotPointPartie::EstArrestation(Cause))
	{
		return;
	}
	// arrestation confirmée (joueur ou IA, mort du décor près d'une force comprise, L8) : +500 $
	++Arrestations;
	Compteur.DollarsPolice += CompteurEntier(TEXT("arrestation_dollars"), 500.f);
	if (Joueur)
	{
		++Compte(Joueur).Arrestations;
	}
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	TSet<APlayerState*> Vus;
	for (AActor* A : Auteurs)
	{
		APlayerState* PS = CompteurEtatDe(A);
		if (PS && !Vus.Contains(PS) && P && P->GetCamp(PS) == EHotPointEquipe::Police)
		{
			if (AHotPointEtatJoueur* Agent = Cast<AHotPointEtatJoueur>(PS))
			{
				if (Agent->EstCivil()) { continue; }
				Agent->ServeurCrediterArrestation();
			}
			Vus.Add(PS);
			++Compte(PS).Arrestations;
		}
	}
	Recompter();
}

void UHotPointCompteurPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (!EstServeur())
	{
		return;
	}
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		Remettre();
	}
	else if (Nouveau == EHotPointMomentPartie::Bilan)
	{
		FaireBilan();
	}
}

void UHotPointCompteurPartie::SurAvance(float Avant, float Apres)
{
	// Une patrouille peut arriver ou repartir sans événement de vie d'un joueur.
	if (!bIAFournie && FMath::FloorToInt(Avant * 4.f) != FMath::FloorToInt(Apres * 4.f))
	{
		Recompter();
	}
	const float Seuil = HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f);
	if (Avant < Seuil && Apres >= Seuil)
	{
		VerifierFinTot();
	}
}

void UHotPointCompteurPartie::SurMisATerre(AActor* Victime, AActor* Auteur)
{
	if (APlayerState* PS = CompteurEtatDe(Victime))
	{
		ATerre.Add(PS);
		Recompter();
	}
}

void UHotPointCompteurPartie::SurReleve(AActor* Victime, AActor* Sauveur)
{
	if (APlayerState* PS = CompteurEtatDe(Victime))
	{
		ATerre.Remove(PS);
		Recompter();
	}
}

void UHotPointCompteurPartie::SurPrisonConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie)
{
	// l'ancienne prison a déjà pris sa part : montant direct ; la vie et les 500 $ passent par les vies (UHotPointViesPartie)
	APlayerState* Premier = nullptr;
	for (AActor* A : Policiers)
	{
		if ((Premier = CompteurEtatDe(A)) != nullptr)
		{
			break;
		}
	}
	ServeurSignalerSaisie(EHotPointSaisie::Direct, FMath::Max(0, ValeurSaisie), Premier);
}

// ---- Calculs --------------------------------------------------------------------------------------------------

void UHotPointCompteurPartie::Remettre()
{
	Compteur = FHotPointCompteurCamps();
	Bilan = FHotPointBilanPartie();
	bBilan = false;
	bFinTotDemandee = false;
	Arrestations = 0;
	VoleursVus = 0;
	Comptes.Reset();
	ATerre.Reset();
	Recompter();
}

void UHotPointCompteurPartie::Recompter()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V)
	{
		return;
	}
	const int32 PlacesVoleurs = CompteurEntier(TEXT("places_voleurs"), 10.f);
	const int32 PlacesForces = CompteurEntier(TEXT("places_forces"), 5.f);
	int32 JoueursDebout = 0;
	int32 PlacesJoueurs = 0;
	int32 Voleurs = 0;
	for (APlayerState* J : P->GetJoueurs())
	{
		const EHotPointEquipe Camp = P->GetCamp(J);
		if (Camp == EHotPointEquipe::Bandit)
		{
			++Voleurs;
		}
		if (Camp != EHotPointEquipe::Police)
		{
			continue;
		}
		const EHotPointEtatVie E = V->GetEtat(J);
		if (E == EHotPointEtatVie::EnJeu || E == EHotPointEtatVie::AttenteRetour)
		{
			++PlacesJoueurs;
		}
		const auto* Agent = Cast<AHotPointEtatJoueur>(J);
		if (E == EHotPointEtatVie::EnJeu && !ATerre.Contains(J) && !(Agent && Agent->EstCivil()))
		{
			++JoueursDebout;
		}
	}
	VoleursVus = FMath::Max(VoleursVus, Voleurs);
	// Les postes de garde occupent une place. Les renforts hors quota n'en prennent pas.
	const int32 Libres = FMath::Max(0, PlacesForces - PlacesJoueurs - V->NbPlacesVacantes());
	const UHotPointPolice* Police = !bIAFournie && Libres > 0 ? UHotPointPolice::Get(this) : nullptr;
	const int32 IA = FMath::Min(Libres, bIAFournie ? IADebout : (Police ? Police->NbAgentsDebout() : 0));
	Compteur.VoleursPlaces = static_cast<uint8>(FMath::Clamp(PlacesVoleurs, 0, 255));
	Compteur.VoleursEnJeu = static_cast<uint8>(FMath::Clamp(V->NbEnJeu(EHotPointEquipe::Bandit), 0, 255));
	Compteur.PolicePlaces = static_cast<uint8>(FMath::Clamp(PlacesForces, 0, 255));
	Compteur.PoliceDebout = static_cast<uint8>(FMath::Clamp(JoueursDebout + IA, 0, PlacesForces));
	if (AHotPointPartieEtat* Etat = P->GetEtat())
	{
		Etat->ServeurDefinirCompteur(Compteur);
	}
}

void UHotPointCompteurPartie::VerifierFinTot()
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (HotPointPartieDonnees::Reglage(TEXT("fin_tot_s"), -1.f) < 0.f || !EstServeur() || !P || !V || bFinTotDemandee || !P->EstJouee() || VoleursVus == 0)
	{
		return;
	}
	if (P->GetHeurePartieS() + KINDA_SMALL_NUMBER < HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f))
	{
		return; // avant 15:00, d'autres voleurs peuvent encore arriver
	}
	// un voleur absent garde sa place 120 s (L10) : il peut revenir, la partie ne finit pas plus tôt pendant son absence
	const UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this);
	if (V->NbEnJeu(EHotPointEquipe::Bandit) + (D ? D->NbAbsents(EHotPointEquipe::Bandit) : 0) == 0)
	{
		bFinTotDemandee = P->ServeurFinirTot(HotPointPartieDonnees::Reglage(TEXT("fin_tot_s"), 30.f));
	}
}

void UHotPointCompteurPartie::FaireBilan()
{
	if (bBilan)
	{
		return;
	}
	OnAvantBilan.Broadcast(); // les restes de 30:00 (lot 05) arrivent ici
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V)
	{
		return;
	}
	Bilan = FHotPointBilanPartie();
	Bilan.DollarsVoleurs = Compteur.DollarsVoleurs;
	Bilan.DollarsPolice = Compteur.DollarsPolice;
	Bilan.ArrestationsConfirmees = Arrestations;
	Bilan.HeureFinS = P->GetHeureFinS() >= 0.f ? P->GetHeureFinS() : P->GetHeurePartieS();
	// En cas d’égalité les voleurs n’ont pas dépassé les saisies de la police (GDD 00, A bis).
	Bilan.Gagnant = Bilan.DollarsVoleurs > Bilan.DollarsPolice ? EHotPointEquipe::Bandit : EHotPointEquipe::Police;
	for (APlayerState* J : P->GetJoueurs())
	{
		FHotPointLigneBilan& L = Bilan.Lignes.AddDefaulted_GetRef();
		L.Joueur = J;
		L.Nom = J->GetPlayerName();
		L.Camp = P->GetCamp(J);
		L.EtatFinal = V->GetEtat(J);
		L.ViesPerdues = V->GetViesPerdues(J);
		if (const FCompte* C = Comptes.Find(J))
		{
			L.Dollars = C->Dollars;
			L.Arrestations = C->Arrestations;
			L.Extractions = C->Extractions;
		}
		// le camp gagnant, éliminés et partis compris ; pas qui a quitté la partie (B7)
		L.bGagnant = Bilan.Gagnant != EHotPointEquipe::Aucune && L.Camp == Bilan.Gagnant;
		// GD §9 bis : le renfort s'ajoute à SON argent et à son XP, jamais au score des camps (sinon il ferait gagner)
		L.bRenfort = P->EstRenfort(J);
		L.RenfortPct = L.bRenfort ? UHotPointPartie::RenfortPct() : 0;
		L.DollarsGagnes = FMath::RoundToInt(L.Dollars * (1.f + L.RenfortPct / 100.f));
	}
	bBilan = true;
	UE_LOG(LogHotPoint, Display, TEXT("Compteur : bilan : voleurs %d $, police %d $ (%d arrestations) : %s"), Bilan.DollarsVoleurs, Bilan.DollarsPolice,
		Bilan.ArrestationsConfirmees, Bilan.Gagnant == EHotPointEquipe::Bandit ? TEXT("les voleurs gagnent")
		: (Bilan.Gagnant == EHotPointEquipe::Police ? TEXT("la police gagne") : TEXT("égalité")));
	OnBilan.Broadcast(Bilan);
	// chacun reçoit les totaux, le gagnant et sa seule ligne
	for (const FHotPointLigneBilan& L : Bilan.Lignes)
	{
		if (AHotPointPartieJoueur* Canal = P->GetCanal(L.Joueur))
		{
			FHotPointBilanPartie Sien = Bilan;
			Sien.Lignes = { L };
			Canal->ServeurEnvoyerBilan(Sien);
		}
	}
}
