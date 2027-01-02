#include "Partie/HotPointViesPartie.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReanimation.h"
#include "Police/HotPointForces.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointPrison.h"

namespace
{
	TAutoConsoleVariable<int32> CVarViesVoleurEssai(TEXT("HotPoint.Vies.VoleurEssai"), 0,
		TEXT("Essais réseau seulement (serveur) : vies du voleur imposées (0 = Partie.csv, vies_voleur) ; les essais d'avant le 10/12 (perte, menottes, agonie) voient un retour"));

	const TCHAR* ViesNomCause(EHotPointCauseVie C)
	{
		switch (C)
		{
		case EHotPointCauseVie::Agonie: return TEXT("agonie");
		case EHotPointCauseVie::Abandon: return TEXT("abandon");
		case EHotPointCauseVie::Decor: return TEXT("décor");
		case EHotPointCauseVie::ArrestationConfirmee: return TEXT("arrestation confirmée");
		case EHotPointCauseVie::SeRendre: return TEXT("s'est rendu");
		case EHotPointCauseVie::DecorPresForce: return TEXT("décor près d'une force (arrestation)");
		case EHotPointCauseVie::DeconnexionTenue: return TEXT("déconnexion tenue (arrestation)");
		}
		return TEXT("?");
	}

	APlayerState* ViesEtatDe(AActor* Acteur)
	{
		if (APlayerState* PS = Cast<APlayerState>(Acteur))
		{
			return PS;
		}
		const APawn* Pion = Cast<APawn>(Acteur);
		return Pion ? Pion->GetPlayerState() : nullptr;
	}
}

UHotPointViesPartie* UHotPointViesPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointViesPartie>() : nullptr;
}

bool UHotPointViesPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointViesPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>();
	if (P)
	{
		HInscrit = P->OnJoueurInscrit.AddUObject(this, &UHotPointViesPartie::SurInscrit);
		HParti = P->OnJoueurParti.AddUObject(this, &UHotPointViesPartie::SurParti);
		HCamp = P->OnCampDefini.AddUObject(this, &UHotPointViesPartie::SurCamp);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointViesPartie::SurMoment);
		HAvance = P->OnAvance.AddUObject(this, &UHotPointViesPartie::SurAvance);
	}
	if (UHotPointDeconnexionPartie* D = Collection.InitializeDependency<UHotPointDeconnexionPartie>())
	{
		HAbsent = D->OnAbsent.AddUObject(this, &UHotPointViesPartie::SurAbsent);
		HRevenu = D->OnRevenu.AddUObject(this, &UHotPointViesPartie::SurRevenu);
		HAbsentTenu = D->OnAbsentTenu.AddUObject(this, &UHotPointViesPartie::SurAbsentTenu);
		HAbsenceFinie = D->OnAbsenceFinie.AddUObject(this, &UHotPointViesPartie::SurAbsenceFinie);
	}
}

void UHotPointViesPartie::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnJoueurInscrit.Remove(HInscrit);
		P->OnJoueurParti.Remove(HParti);
		P->OnCampDefini.Remove(HCamp);
		P->OnMoment.Remove(HMoment);
		P->OnAvance.Remove(HAvance);
	}
	if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
	{
		D->OnAbsent.Remove(HAbsent);
		D->OnRevenu.Remove(HRevenu);
		D->OnAbsentTenu.Remove(HAbsentTenu);
		D->OnAbsenceFinie.Remove(HAbsenceFinie);
	}
	if (UWorld* Monde = GetWorld())
	{
		if (UHotPointPrison* Prison = Monde->GetSubsystem<UHotPointPrison>())
		{
			Prison->OnArrestationConfirmee.Remove(HPrison);
		}
		if (UHotPointForces* Forces = Monde->GetSubsystem<UHotPointForces>())
		{
			Forces->OnArreteParMilitaires.Remove(HMilitaires);
		}
	}
	Super::Deinitialize();
}

void UHotPointViesPartie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	// ponts vers les événements existants, en attendant les entrées du lot 02 (réglables dans Partie.csv)
	if (HotPointPartieDonnees::Reglage(TEXT("ecouter_prison"), 1.f) > 0.5f)
	{
		if (UHotPointPrison* Prison = Monde.GetSubsystem<UHotPointPrison>())
		{
			HPrison = Prison->OnArrestationConfirmee.AddUObject(this, &UHotPointViesPartie::SurPrisonConfirmee);
		}
	}
	if (HotPointPartieDonnees::Reglage(TEXT("ecouter_bouclage"), 1.f) > 0.5f)
	{
		if (UHotPointForces* Forces = Monde.GetSubsystem<UHotPointForces>())
		{
			HMilitaires = Forces->OnArreteParMilitaires.AddUObject(this, &UHotPointViesPartie::SurArreteParMilitaires);
		}
	}
}

bool UHotPointViesPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

UHotPointViesPartie::FVie* UHotPointViesPartie::Trouver(const APlayerState* Joueur)
{
	return Joueur ? Vies.FindByPredicate([Joueur](const FVie& V) { return V.Joueur.Get() == Joueur; }) : nullptr;
}

const UHotPointViesPartie::FVie* UHotPointViesPartie::Trouver(const APlayerState* Joueur) const
{
	return Joueur ? Vies.FindByPredicate([Joueur](const FVie& V) { return V.Joueur.Get() == Joueur; }) : nullptr;
}

// ---- Entrées --------------------------------------------------------------------------------------------------

bool UHotPointViesPartie::ServeurSignalerMort(APlayerState* Joueur, EHotPointCauseVie Cause, AActor* Auteur)
{
	if (HotPointPartie::EstArrestation(Cause))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Vies : mort refusée, la cause « %s » est une arrestation"), ViesNomCause(Cause));
		return false;
	}
	TArray<AActor*> Auteurs;
	if (Auteur)
	{
		Auteurs.Add(Auteur);
	}
	return PerdreVie(Joueur, Cause, Auteurs);
}

bool UHotPointViesPartie::ServeurSignalerArrestationConfirmee(APlayerState* Voleur, const TArray<AActor*>& Forces, EHotPointCauseVie Cause)
{
	if (!HotPointPartie::EstArrestation(Cause))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Vies : arrestation refusée, la cause « %s » est une mort"), ViesNomCause(Cause));
		return false;
	}
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || P->GetCamp(Voleur) != EHotPointEquipe::Bandit)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Vies : arrestation refusée, %s n'est pas un voleur"), Voleur ? *Voleur->GetPlayerName() : TEXT("(personne)"));
		return false;
	}
	return PerdreVie(Voleur, Cause, Forces);
}

bool UHotPointViesPartie::ServeurRetourEnJeu(APlayerState* Joueur)
{
	FVie* V = EstServeur() ? Trouver(Joueur) : nullptr;
	if (!V || V->Etat != EHotPointEtatVie::AttenteRetour)
	{
		return false;
	}
	ChangerEtat(*V, EHotPointEtatVie::EnJeu);
	Publier();
	return true;
}

bool UHotPointViesPartie::ServeurReanimer(APlayerState* Voleur)
{
	FVie* V = EstServeur() ? Trouver(Voleur) : nullptr;
	if (!V || V->Etat != EHotPointEtatVie::AttenteReanimation)
	{
		return false;
	}
	V->Vies = FMath::Max(V->Vies, 1);
	ChangerEtat(*V, EHotPointEtatVie::AttenteRetour);
	Publier();
	return true;
}

void UHotPointViesPartie::ServeurEliminerAttentes(const TCHAR* Raison)
{
	if (!EstServeur())
	{
		return;
	}
	UHotPointPartie* P = UHotPointPartie::Get(this);
	TArray<APlayerState*> Elimines;
	for (FVie& V : Vies)
	{
		if (V.Etat == EHotPointEtatVie::AttenteReanimation && V.Joueur.IsValid())
		{
			Elimines.Add(V.Joueur.Get());
		}
	}
	for (APlayerState* J : Elimines)
	{
		if (FVie* V = Trouver(J))
		{
			UE_LOG(LogHotPoint, Display, TEXT("Vies : %s éliminé, plus de réanimation (%s)"), *J->GetPlayerName(), Raison);
			ChangerEtat(*V, EHotPointEtatVie::Elimine);
			if (P)
			{
				P->ServeurAnnoncer(TEXT("ELIMINE"), J);
			}
			OnElimine.Broadcast(J);
		}
	}
	if (Elimines.Num() > 0)
	{
		Publier();
	}
}

bool UHotPointViesPartie::ServeurSignalerParti(APlayerState* Voleur)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	FVie* V = EstServeur() ? Trouver(Voleur) : nullptr;
	if (!V || !P || P->GetCamp(Voleur) != EHotPointEquipe::Bandit || V->Etat != EHotPointEtatVie::EnJeu)
	{
		return false;
	}
	ChangerEtat(*V, EHotPointEtatVie::Parti);
	Publier();
	return true;
}

bool UHotPointViesPartie::ServeurSignalerHorsPartie(APlayerState* Joueur)
{
	FVie* V = EstServeur() ? Trouver(Joueur) : nullptr;
	if (!V || V->Etat == EHotPointEtatVie::HorsPartie || V->Etat == EHotPointEtatVie::Elimine || V->Etat == EHotPointEtatVie::Parti)
	{
		return false;
	}
	ChangerEtat(*V, EHotPointEtatVie::HorsPartie);
	Publier();
	return true;
}

bool UHotPointViesPartie::PerdreVie(APlayerState* Joueur, EHotPointCauseVie Cause, const TArray<AActor*>& Auteurs)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	FVie* V = EstServeur() ? Trouver(Joueur) : nullptr;
	if (!P || !V)
	{
		return false;
	}
	if (!P->EstJouee())
	{
		UE_LOG(LogHotPoint, Display, TEXT("Vies : %s (%s) refusée, la partie n'est pas jouée"), *Joueur->GetPlayerName(), ViesNomCause(Cause));
		return false;
	}
	if (V->Etat != EHotPointEtatVie::EnJeu || V->Vies <= 0)
	{
		// une seule vie par incident : déjà en attente de réapparition, éliminé, parti ou hors partie
		UE_LOG(LogHotPoint, Display, TEXT("Vies : %s (%s) refusée, il n'est pas en jeu"), *Joueur->GetPlayerName(), ViesNomCause(Cause));
		return false;
	}
	// T133 : en cellule, l'arrestation compte (prime, piste, dossier, expérience) mais ne coûte pas la vie : la cellule le rend au jeu
	const APawn* Pion = Joueur->GetPawn();
	const UHotPointArrestation* Arr = Pion ? Pion->FindComponentByClass<UHotPointArrestation>() : nullptr;
	if (HotPointPartie::EstArrestation(Cause) && Arr && Arr->EstEnCellule())
	{
		UE_LOG(LogHotPoint, Display, TEXT("Vies : %s en cellule (%s), %d vie(s) gardée(s)"), *Joueur->GetPlayerName(), ViesNomCause(Cause), V->Vies);
		OnViePerdue.Broadcast(Joueur, Cause, V->Vies, Auteurs);
		Publier();
		return true;
	}
	// Les policiers gardent leur place et reviennent après le délai du commissariat.
	const bool bServiceContinu = P->GetCamp(Joueur) == EHotPointEquipe::Police;
	if (!bServiceContinu) { --V->Vies; }
	++V->Perdues;
	const int32 Restantes = V->Vies;
	UE_LOG(LogHotPoint, Display, TEXT("Vies : %s perd une vie (%s), %d restantes"), *Joueur->GetPlayerName(), ViesNomCause(Cause), Restantes);
	OnViePerdue.Broadcast(Joueur, Cause, Restantes, Auteurs);
	const UHotPointReanimation* Reanimation = UHotPointReanimation::Get(this);
	if (Restantes <= 0 && HotPointPartie::EstArrestation(Cause) && P->GetCamp(Joueur) == EHotPointEquipe::Bandit && Reanimation && Reanimation->EstPossible(Joueur))
	{
		// §9 bis : le voleur n'a pas de vies ; il regarde ses alliés et attend qu'un voleur paie sa réanimation chez un médecin
		UE_LOG(LogHotPoint, Display, TEXT("Vies : %s attend une réanimation"), *Joueur->GetPlayerName());
		ChangerEtat(*V, EHotPointEtatVie::AttenteReanimation);
	}
	else if (Restantes <= 0)
	{
		if (P->GetCamp(Joueur) == EHotPointEquipe::Police)
		{
			PrevoirRemplacement(Joueur); // avant le changement d'état : ceux qui recomptent voient déjà la place vide
		}
		ChangerEtat(*V, EHotPointEtatVie::Elimine);
		P->ServeurAnnoncer(TEXT("ELIMINE"), Joueur);
		OnElimine.Broadcast(Joueur);
	}
	else
	{
		ChangerEtat(*V, EHotPointEtatVie::AttenteRetour);
		if (!bServiceContinu && Restantes == FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("derniere_vie_restantes"), 1.f)))
		{
			P->ServeurAnnoncer(TEXT("DERNIERE_VIE"), Joueur);
		}
	}
	Publier();
	return true;
}

void UHotPointViesPartie::ChangerEtat(FVie& V, EHotPointEtatVie Nouveau)
{
	if (V.Etat == Nouveau)
	{
		return;
	}
	const EHotPointEtatVie Ancien = V.Etat;
	V.Etat = Nouveau;
	OnEtatChange.Broadcast(V.Joueur.Get(), Ancien, Nouveau);
}

void UHotPointViesPartie::PrevoirRemplacement(APlayerState* Policier)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	FRemplacement& R = Remplacements.AddDefaulted_GetRef();
	R.Joueur = Policier;
	R.A = (P ? P->GetHeurePartieS() : 0.f) + HotPointPartieDonnees::Reglage(TEXT("remplacement_joueur_s"), 90.f);
}

// ---- Abonnements ----------------------------------------------------------------------------------------------

void UHotPointViesPartie::SurInscrit(APlayerState* Joueur)
{
	if (!EstServeur() || Trouver(Joueur))
	{
		return;
	}
	FVie& V = Vies.AddDefaulted_GetRef();
	V.Joueur = Joueur;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	V.Vies = ViesDeDepart(P ? P->GetCamp(Joueur) : EHotPointEquipe::Aucune);
	Publier();
}

int32 UHotPointViesPartie::ViesDeDepart(EHotPointEquipe Camp)
{
	switch (Camp)
	{
	case EHotPointEquipe::Bandit:
		return CVarViesVoleurEssai.GetValueOnAnyThread() > 0 ? CVarViesVoleurEssai.GetValueOnAnyThread()
			: FMath::Max(1, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("vies_voleur"), 1.f)));
	case EHotPointEquipe::Police: return FMath::Max(1, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("vies_police"), 1.f)));
	default: return FMath::Max(1, FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("vies"), 4.f)));
	}
}

void UHotPointViesPartie::SurCamp(APlayerState* Joueur)
{
	// §9 bis : les vies dépendent du camp ; un joueur qui n'a encore rien perdu prend celles de son (nouveau) camp
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	FVie* V = EstServeur() ? Trouver(Joueur) : nullptr;
	if (V && P && V->Perdues == 0 && (V->Etat == EHotPointEtatVie::EnJeu || V->Etat == EHotPointEtatVie::AttenteRetour))
	{
		V->Vies = ViesDeDepart(P->GetCamp(Joueur));
	}
	Publier();
}

void UHotPointViesPartie::SurParti(APlayerState* Joueur)
{
	FVie* V = Trouver(Joueur);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!V || !P)
	{
		return;
	}
	const bool bComptait = V->Etat == EHotPointEtatVie::EnJeu || V->Etat == EHotPointEtatVie::AttenteRetour || V->Etat == EHotPointEtatVie::AttenteReanimation;
	// un policier joueur qui part rend sa place (la place gardée 120 s de L10 sera la chose n° 14 du lot 01)
	if (bComptait && P->EstJouee() && P->GetCamp(Joueur) == EHotPointEquipe::Police)
	{
		PrevoirRemplacement(Joueur);
	}
	ChangerEtat(*V, EHotPointEtatVie::HorsPartie);
	Publier();
}

// ---- Déconnexion et retour (L10, B11) ------------------------------------------------------------------------

void UHotPointViesPartie::SurAbsent(APlayerState* Joueur, const FHotPointAbsence& A)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	FVie* V = Trouver(Joueur);
	if (!V || !P)
	{
		return;
	}
	FVieAbsente X;
	X.Vies = V->Vies;
	X.Perdues = V->Perdues;
	Absents.Add(A.Identite, X);
	// un policier absent : l'IA prend sa place au bout de remplacement_joueur_s, comme à un départ ; annulé s'il revient avant
	if (A.Camp == EHotPointEquipe::Police && P->EstJouee())
	{
		PrevoirRemplacement(Joueur);
		Remplacements.Last().Identite = A.Identite;
	}
	ChangerEtat(*V, EHotPointEtatVie::HorsPartie); // plus en jeu : spectateurs, compteur, fin plus tôt le voient
	Vies.RemoveAll([Joueur](const FVie& X2) { return X2.Joueur.Get() == Joueur; });
	Publier();
}

void UHotPointViesPartie::SurRevenu(APlayerState* Joueur, const FHotPointAbsence& A)
{
	FVieAbsente X;
	if (!Joueur || !Absents.RemoveAndCopyValue(A.Identite, X))
	{
		return;
	}
	Remplacements.RemoveAll([&A](const FRemplacement& R) { return R.Identite == A.Identite; }); // revenu avant : l'IA ne vient pas
	FVie* V = Trouver(Joueur);
	if (!V)
	{
		V = &Vies.AddDefaulted_GetRef();
		V->Joueur = Joueur;
	}
	V->Vies = X.Vies;
	V->Perdues = X.Perdues;
	V->Etat = EHotPointEtatVie::HorsPartie;
	UE_LOG(LogHotPoint, Display, TEXT("Vies : %s revient avec %d vies, réapparition sans écran"), *Joueur->GetPlayerName(), X.Vies);
	ChangerEtat(*V, EHotPointEtatVie::AttenteRetour);
	Publier();
	// la règle normale (B12 : point au hasard ou commissariat), sans vie perdue ni écran de retour
	if (UHotPointReapparitionPartie* R = UHotPointReapparitionPartie::Get(this))
	{
		R->ServeurReapparaitreSansEcran(Joueur);
	}
}

void UHotPointViesPartie::SurAbsentTenu(const FHotPointAbsence& A)
{
	FVieAbsente* X = Absents.Find(A.Identite);
	if (!X || X->Vies <= 0)
	{
		return;
	}
	--X->Vies;
	++X->Perdues;
	UE_LOG(LogHotPoint, Display, TEXT("Vies : %s, absent, perd une vie (arrestation confirmée), %d restantes"), *A.Nom, X->Vies);
	if (X->Vies <= 0)
	{
		if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
		{
			D->ServeurFinirAbsence(A.Identite, true); // plus de vie : sa partie est finie
		}
	}
}

void UHotPointViesPartie::SurAbsenceFinie(const FHotPointAbsence& A, bool /*bElimine*/)
{
	Absents.Remove(A.Identite);
}

void UHotPointViesPartie::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	// une partie neuve : toutes les vies reviennent
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace && EstServeur())
	{
		const UHotPointPartie* P = UHotPointPartie::Get(this);
		for (FVie& V : Vies)
		{
			V.Vies = ViesDeDepart(P ? P->GetCamp(V.Joueur.Get()) : EHotPointEquipe::Aucune);
			V.Perdues = 0;
			if (V.Etat != EHotPointEtatVie::HorsPartie)
			{
				ChangerEtat(V, EHotPointEtatVie::EnJeu);
			}
		}
		Remplacements.Reset();
		Publier();
	}
}

void UHotPointViesPartie::SurAvance(float Avant, float Apres)
{
	if (Remplacements.Num() == 0)
	{
		return;
	}
	UHotPointPartie* P = UHotPointPartie::Get(this);
	for (int32 I = 0; I < Remplacements.Num();)
	{
		if (Apres + KINDA_SMALL_NUMBER < Remplacements[I].A)
		{
			++I;
			continue;
		}
		const FRemplacement R = Remplacements[I];
		Remplacements.RemoveAt(I);
		const EHotPointMomentPartie M = HotPointPartieDonnees::MomentA(Apres);
		const EHotPointRemplacant Qui = M >= EHotPointMomentPartie::Armee ? EHotPointRemplacant::Militaire
			: (M >= EHotPointMomentPartie::Swat ? EHotPointRemplacant::Swat : EHotPointRemplacant::Novice);
		UE_LOG(LogHotPoint, Display, TEXT("Vies : la place de %s passe à l'IA (%s)"),
			R.Joueur.IsValid() ? *R.Joueur->GetPlayerName() : TEXT("(parti)"),
			Qui == EHotPointRemplacant::Novice ? TEXT("novice") : (Qui == EHotPointRemplacant::Swat ? TEXT("SWAT") : TEXT("militaire")));
		OnPlaceRendueIA.Broadcast(R.Joueur.Get(), Qui);
		if (!R.Identite.IsEmpty())
		{
			if (UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this))
			{
				D->ServeurMarquerPlaceIA(R.Identite); // policier absent : l'IA tient sa place, elle la lui rendra s'il revient
			}
		}
		if (Qui == EHotPointRemplacant::Novice && P)
		{
			P->ServeurAnnoncer(TEXT("NOVICES")); // au plus une fois par minute (intervalle_min_s d'Annonces.csv)
		}
	}
}

void UHotPointViesPartie::SurPrisonConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie)
{
	if (APlayerState* PS = ViesEtatDe(Bandit))
	{
		ServeurSignalerArrestationConfirmee(PS, Policiers, EHotPointCauseVie::ArrestationConfirmee);
	}
}

void UHotPointViesPartie::SurArreteParMilitaires(APlayerState* Etat, APawn* Joueur, APawn* Militaire)
{
	APlayerState* PS = Etat ? Etat : ViesEtatDe(Joueur);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	// bouclage : les voleurs seulement (L15) ; sans vie perdue, la partie est finie pour lui
	if (PS && P && P->GetCamp(PS) == EHotPointEquipe::Bandit)
	{
		ServeurSignalerHorsPartie(PS);
	}
}

// ---- Lecture et envoi -----------------------------------------------------------------------------------------

int32 UHotPointViesPartie::GetVies(const APlayerState* Joueur) const
{
	const FVie* V = Trouver(Joueur);
	return V ? V->Vies : 0;
}

EHotPointEtatVie UHotPointViesPartie::GetEtat(const APlayerState* Joueur) const
{
	const FVie* V = Trouver(Joueur);
	return V ? V->Etat : EHotPointEtatVie::HorsPartie;
}

bool UHotPointViesPartie::EstEnJeu(const APlayerState* Joueur) const
{
	const FVie* V = Trouver(Joueur);
	return V && V->Vies > 0 && (V->Etat == EHotPointEtatVie::EnJeu || V->Etat == EHotPointEtatVie::AttenteRetour);
}

int32 UHotPointViesPartie::NbEnJeu(EHotPointEquipe Camp) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	int32 N = 0;
	for (const FVie& V : Vies)
	{
		const APlayerState* PS = V.Joueur.Get();
		N += (PS && P && P->GetCamp(PS) == Camp && EstEnJeu(PS)) ? 1 : 0;
	}
	return N;
}

int32 UHotPointViesPartie::GetViesPerdues(const APlayerState* Joueur) const
{
	const FVie* V = Trouver(Joueur);
	return V ? V->Perdues : 0;
}

void UHotPointViesPartie::Publier()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!P || !EstServeur())
	{
		return;
	}
	for (const FVie& V : Vies)
	{
		APlayerState* PS = V.Joueur.Get();
		AHotPointPartieJoueur* Canal = PS ? P->GetCanal(PS) : nullptr;
		if (!Canal)
		{
			continue;
		}
		const EHotPointEquipe Camp = P->GetCamp(PS);
		TArray<FHotPointVieJoueur> Equipe;
		for (const FVie& Autre : Vies)
		{
			APlayerState* A = Autre.Joueur.Get();
			if (A && (A == PS || (Camp != EHotPointEquipe::Aucune && P->GetCamp(A) == Camp)))
			{
				FHotPointVieJoueur& L = Equipe.AddDefaulted_GetRef();
				L.Joueur = A;
				L.Vies = static_cast<uint8>(FMath::Clamp(Autre.Vies, 0, 255));
				L.Etat = Autre.Etat;
			}
		}
		Canal->ServeurDefinirVies(static_cast<uint8>(FMath::Clamp(V.Vies, 0, 255)), V.Etat, Equipe);
	}
}
