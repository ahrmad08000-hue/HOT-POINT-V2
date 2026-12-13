#include "Partie/HotPointReanimation.h"

#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Piste/HotPointPiste.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSac.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointSante.h"

namespace
{
	struct FTablesReanimation
	{
		bool bLues = false;
		TMap<FString, float> Reglages;
		struct FLieu
		{
			FName Nom;
			FVector Position;
			/** NORD, OUEST, EST (Développement 3) : un médecin tiré par secteur */
			FString Secteur;
		};
		TArray<FLieu> Lieux;
	};

	FTablesReanimation& TablesReanimation()
	{
		static FTablesReanimation T;
		if (!T.bLues)
		{
			T.bLues = true;
			TArray<TMap<FString, FString>> Lignes;
			if (!HotPointUI::LireCsv(TEXT("Data/Reanimation.csv"), Lignes))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Réanimation : Data/Reanimation.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					T.Reglages.Add(Nom, HotPointUI::Nombre(L, TEXT("valeur"), 0.f));
				}
			}
			Lignes.Reset();
			// les 8 arrière-boutiques et garages de la Ville Neuve (Développement 3, Tools/ville_neuve/medecins.py, fiche 08 (v))
			if (!HotPointUI::LireCsv(TEXT("Data/VilleNeuve/Medecins_VilleNeuve.csv"), Lignes))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Réanimation : Data/VilleNeuve/Medecins_VilleNeuve.csv introuvable"));
			}
			for (const TMap<FString, FString>& L : Lignes)
			{
				const FString Nom = HotPointUI::Chaine(L, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					// mètres de la carte -> centimètres du monde
					T.Lieux.Add({ FName(*Nom), FVector(HotPointUI::Nombre(L, TEXT("x_m")), HotPointUI::Nombre(L, TEXT("y_m")), HotPointUI::Nombre(L, TEXT("z_m"))) * 100.f,
						HotPointUI::Chaine(L, TEXT("secteur")).TrimStartAndEnd() });
				}
			}
		}
		return T;
	}

	APawn* PionDe(const APlayerState* PS)
	{
		return PS ? PS->GetPawn() : nullptr;
	}
}

float HotPointReanimation::Reglage(const TCHAR* Nom, float ParDefaut)
{
	const float* V = TablesReanimation().Reglages.Find(Nom);
	if (!V)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Réanimation : réglage %s absent de Data/Reanimation.csv, %g pris"), Nom, ParDefaut);
		return ParDefaut;
	}
	return *V;
}

UHotPointReanimation* UHotPointReanimation::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointReanimation>() : nullptr;
}

bool UHotPointReanimation::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives();
}

void UHotPointReanimation::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hasard.GenerateNewSeed();
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HMoment = P->OnMoment.AddUObject(this, &UHotPointReanimation::SurMoment);
		HAvance = P->OnAvance.AddUObject(this, &UHotPointReanimation::SurAvance);
		HCamp = P->OnCampDefini.AddLambda([this](APlayerState*) { Publier(); });
	}
	if (UHotPointViesPartie* V = Collection.InitializeDependency<UHotPointViesPartie>())
	{
		HEtat = V->OnEtatChange.AddUObject(this, &UHotPointReanimation::SurEtat);
	}
}

void UHotPointReanimation::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnMoment.Remove(HMoment);
		P->OnAvance.Remove(HAvance);
		P->OnCampDefini.Remove(HCamp);
	}
	if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
	{
		V->OnEtatChange.Remove(HEtat);
	}
	Super::Deinitialize();
}

bool UHotPointReanimation::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

// ---- Mise en place ---------------------------------------------------------------------------------------------

void UHotPointReanimation::Tirer()
{
	Medecins.Reset();
	EnCours.Reset();
	Faites.Reset();
	SantesRetour.Reset();
	bFinie = false;
	TArray<FTablesReanimation::FLieu> Lieux = TablesReanimation().Lieux;
	const int32 Nombre = FMath::Min(Lieux.Num(), FMath::Max(0, FMath::RoundToInt(HotPointReanimation::Reglage(TEXT("medecins"), 3.f))));
	// un par secteur d'abord (mesure de Développement 3 : pire trajet d'une rue au médecin le plus proche 1 180 m, au lieu de 1 478 m
	// au hasard pur), puis au hasard parmi le reste si la table demande plus de médecins que de secteurs
	TSet<FString> SecteursPris;
	for (int32 I = 0; I < Nombre; ++I)
	{
		TArray<int32> Possibles;
		for (int32 K = 0; K < Lieux.Num(); ++K)
		{
			if (Lieux[K].Secteur.IsEmpty() || !SecteursPris.Contains(Lieux[K].Secteur))
			{
				Possibles.Add(K);
			}
		}
		const int32 J = Possibles.Num() > 0 ? Possibles[Hasard.RandRange(0, Possibles.Num() - 1)] : Hasard.RandRange(0, Lieux.Num() - 1);
		SecteursPris.Add(Lieux[J].Secteur);
		FMedecin& M = Medecins.AddDefaulted_GetRef();
		M.Nom = Lieux[J].Nom;
		M.Position = Lieux[J].Position;
		Lieux.RemoveAtSwap(J);
	}
	FString Noms;
	for (const FMedecin& M : Medecins)
	{
		Noms += M.Nom.ToString() + TEXT(" ");
	}
	UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %d médecins ouverts : %s"), Medecins.Num(), *Noms);
	Publier();
}

void UHotPointReanimation::ServeurPlacerMedecin(int32 Index, const FVector& Position)
{
	if (!EstServeur())
	{
		return;
	}
	while (!Medecins.IsValidIndex(Index))
	{
		FMedecin& M = Medecins.AddDefaulted_GetRef();
		M.Nom = FName(*FString::Printf(TEXT("MEDECIN_ESSAI_%d"), Medecins.Num()));
	}
	Medecins[Index].Position = Position;
	Medecins[Index].FermeJusquA = -1.f;
	Publier();
}

// ---- Lecture ---------------------------------------------------------------------------------------------------

bool UHotPointReanimation::EstPossible(const APlayerState* Mort) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V || bFinie || Medecins.Num() == 0 || P->GetHeurePartieS() >= HotPointReanimation::Reglage(TEXT("fin_s"), 2400.f))
	{
		return false;
	}
	for (APlayerState* J : P->GetJoueurs())
	{
		if (J != Mort && P->GetCamp(J) == EHotPointEquipe::Bandit && V->EstEnJeu(J))
		{
			return true;
		}
	}
	return false;
}

int32 UHotPointReanimation::GetPrix(const APlayerState* Mort) const
{
	const int32* N = Faites.Find(const_cast<APlayerState*>(Mort));
	const double Prix = HotPointReanimation::Reglage(TEXT("prix_depart"), 750.f)
		* FMath::Pow(static_cast<double>(HotPointReanimation::Reglage(TEXT("multiplicateur"), 2.f)), N ? *N : 0);
	return static_cast<int32>(FMath::Min(Prix, 1.0e9));
}

bool UHotPointReanimation::EstEnCours(const APlayerState* Payeur) const
{
	return EnCours.ContainsByPredicate([Payeur](const FEnCours& E) { return E.Payeur.Get() == Payeur; });
}

float UHotPointReanimation::ServeurPrendreSanteRetour(const APlayerState* Joueur)
{
	float S = 0.f;
	SantesRetour.RemoveAndCopyValue(const_cast<APlayerState*>(Joueur), S);
	return S;
}

int32 UHotPointReanimation::MedecinProche(const APawn* Pion, bool bLibre, float HeureS) const
{
	if (!Pion)
	{
		return INDEX_NONE;
	}
	const float Portee = HotPointReanimation::Reglage(TEXT("distance_m"), 3.f) * 100.f;
	const FVector Ici = Pion->GetActorLocation();
	for (int32 I = 0; I < Medecins.Num(); ++I)
	{
		const FMedecin& M = Medecins[I];
		// à plat (la hauteur du point est le sol, le personnage est à mi-hauteur) ; un étage de différence ne compte pas
		if (FVector::Dist2D(Ici, M.Position) > Portee || FMath::Abs(Ici.Z - M.Position.Z) > 300.f)
		{
			continue;
		}
		if (bLibre && (HeureS < M.FermeJusquA || EnCours.ContainsByPredicate([I](const FEnCours& E) { return E.Medecin == I; })))
		{
			continue;
		}
		return I;
	}
	return INDEX_NONE;
}

// ---- Commencer, tenir, couper, réussir ------------------------------------------------------------------------

bool UHotPointReanimation::ServeurCommencer(APlayerState* Payeur, APlayerState* Mort)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!EstServeur() || !P || !V || !Payeur)
	{
		return false;
	}
	auto Refus = [Payeur](const TCHAR* Raison)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %s refusée, %s"), *Payeur->GetPlayerName(), Raison);
		return false;
	};
	if (EstEnCours(Payeur))
	{
		return Refus(TEXT("déjà en cours"));
	}
	const float Heure = P->GetHeurePartieS();
	if (!P->EstJouee() || bFinie || Heure >= HotPointReanimation::Reglage(TEXT("fin_s"), 2400.f))
	{
		return Refus(TEXT("plus de réanimation (partie pas jouée ou après 40:00)"));
	}
	if (P->GetCamp(Payeur) != EHotPointEquipe::Bandit || V->GetEtat(Payeur) != EHotPointEtatVie::EnJeu)
	{
		return Refus(TEXT("le payeur n'est pas un voleur en jeu"));
	}
	if (!Mort || P->GetCamp(Mort) != EHotPointEquipe::Bandit || V->GetEtat(Mort) != EHotPointEtatVie::AttenteReanimation)
	{
		return Refus(TEXT("ce joueur n'attend pas de réanimation"));
	}
	if (EnCours.ContainsByPredicate([Mort](const FEnCours& E) { return E.Mort.Get() == Mort; }))
	{
		return Refus(TEXT("quelqu'un le réanime déjà"));
	}
	APawn* Pion = PionDe(Payeur);
	const ACharacter* APied = Cast<ACharacter>(Pion);
	const UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!APied || !Sante)
	{
		return Refus(TEXT("pas à pied"));
	}
	// (EstEnModeAgonie dit seulement que la règle de l'agonie s'applique à ce personnage : à terre = santé nulle, mort = EstMort)
	if (Sante->GetSante() <= 0.f || Sante->EstMort())
	{
		return Refus(TEXT("à terre"));
	}
	if (const UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->GetEtat() != EHotPointEtatArrestation::Libre)
	{
		return Refus(TEXT("menotté"));
	}
	int32 Medecin = MedecinProche(Pion, true, Heure);
	if (Medecin == INDEX_NONE)
	{
		return Refus(MedecinProche(Pion, false, Heure) == INDEX_NONE ? TEXT("aucun médecin à portée") : TEXT("médecin fermé ou occupé"));
	}
	const int32 Prix = GetPrix(Mort);
	const UHotPointSac* Sac = UHotPointSac::De(Pion);
	if (!Sac || Sac->GetArgent() < Prix)
	{
		return Refus(*FString::Printf(TEXT("pas assez d'argent (%d $ portés, %d $ demandés)"), Sac ? Sac->GetArgent() : 0, Prix));
	}
	FEnCours& E = EnCours.AddDefaulted_GetRef();
	E.Payeur = Payeur;
	E.Mort = Mort;
	E.Medecin = Medecin;
	E.DebutA = Heure;
	E.FinA = Heure + HotPointReanimation::Reglage(TEXT("duree_s"), 15.f);
	E.SanteDebut = Sante->GetSante();
	UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %s commence à réanimer %s chez %s (%d $, %.0f s)"), *Payeur->GetPlayerName(), *Mort->GetPlayerName(),
		*Medecins[Medecin].Nom.ToString(), Prix, E.FinA - E.DebutA);
	// la police reçoit la position du médecin dès le début (lieu exact, sans délai du central : Signalements.csv)
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this))
	{
		FHotPointSignalement S;
		S.Source = TEXT("MEDECIN_CLANDESTIN");
		S.Suspect = Payeur;
		S.Position = Medecins[Medecin].Position;
		S.Lieu = Medecins[Medecin].Nom;
		S.Description = TEXT("Médecin clandestin");
		Piste->ServeurSignaler(S);
	}
	Publier();
	return true;
}

void UHotPointReanimation::ServeurArreter(APlayerState* Payeur, const TCHAR* Raison)
{
	const int32 I = EnCours.IndexOfByPredicate([Payeur](const FEnCours& E) { return E.Payeur.Get() == Payeur; });
	if (I != INDEX_NONE)
	{
		Couper(I, Raison);
	}
}

bool UHotPointReanimation::PeutTenir(const FEnCours& E, FString& Raison) const
{
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const APlayerState* Payeur = E.Payeur.Get();
	const APlayerState* Mort = E.Mort.Get();
	APawn* Pion = PionDe(Payeur);
	const UHotPointSante* Sante = Pion ? Pion->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!V || !Payeur || !Mort || V->GetEtat(Payeur) != EHotPointEtatVie::EnJeu || V->GetEtat(Mort) != EHotPointEtatVie::AttenteReanimation)
	{
		Raison = TEXT("payeur ou mort plus là");
		return false;
	}
	if (!Cast<ACharacter>(Pion) || !Sante || Sante->GetSante() <= 0.f || Sante->EstMort())
	{
		Raison = TEXT("payeur à terre ou plus à pied");
		return false;
	}
	if (Sante->GetSante() < E.SanteDebut - KINDA_SMALL_NUMBER)
	{
		Raison = TEXT("payeur touché");
		return false;
	}
	if (const UHotPointArrestation* Arr = Pion->FindComponentByClass<UHotPointArrestation>(); Arr && Arr->GetEtat() != EHotPointEtatArrestation::Libre)
	{
		Raison = TEXT("payeur menotté");
		return false;
	}
	const float Portee = HotPointReanimation::Reglage(TEXT("distance_m"), 3.f) * 100.f;
	if (!Medecins.IsValidIndex(E.Medecin) || FVector::Dist2D(Pion->GetActorLocation(), Medecins[E.Medecin].Position) > Portee)
	{
		Raison = TEXT("payeur trop loin du médecin");
		return false;
	}
	return true;
}

void UHotPointReanimation::Couper(int32 Index, const TCHAR* Raison)
{
	const FEnCours E = EnCours[Index];
	EnCours.RemoveAt(Index);
	UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %s coupée (%s), rien payé"), E.Payeur.IsValid() ? *E.Payeur->GetPlayerName() : TEXT("(parti)"), Raison);
	Publier();
}

void UHotPointReanimation::Reussir(int32 Index)
{
	const FEnCours E = EnCours[Index];
	EnCours.RemoveAt(Index);
	APlayerState* Payeur = E.Payeur.Get();
	APlayerState* Mort = E.Mort.Get();
	UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	UHotPointSac* Sac = UHotPointSac::De(PionDe(Payeur));
	const int32 Prix = GetPrix(Mort);
	// payé à la fin seulement (fiche 02.30) : une coupure ne coûte rien
	if (!P || !V || !Payeur || !Mort || !Sac || !Sac->ServeurPayer(Prix))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %s ne peut plus payer %d $, rien fait"), Payeur ? *Payeur->GetPlayerName() : TEXT("(parti)"), Prix);
		Publier();
		return;
	}
	Faites.FindOrAdd(Mort) += 1;
	FMedecin& M = Medecins[E.Medecin];
	M.FermeJusquA = P->GetHeurePartieS() + HotPointReanimation::Reglage(TEXT("fermeture_s"), 180.f);
	SantesRetour.Add(Mort, HotPointReanimation::Reglage(TEXT("sante"), 50.f));
	UE_LOG(LogHotPoint, Display, TEXT("Réanimation : %s réanime %s chez %s pour %d $ ; prochain prix %d $ ; lieu fermé jusqu'à %s"),
		*Payeur->GetPlayerName(), *Mort->GetPlayerName(), *M.Nom.ToString(), Prix, GetPrix(Mort), *HotPointPartie::EcrireHeure(M.FermeJusquA));
	V->ServeurReanimer(Mort);
	// chaleur à 0 et recherche effacée (GD §9 bis)
	if (AHotPointEtatJoueur* EtatMort = Cast<AHotPointEtatJoueur>(Mort))
	{
		EtatMort->ServeurDefinirChaleur(0.f);
	}
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this))
	{
		Piste->ServeurEffacer(Mort);
	}
	// il revient sur place, à côté du médecin (le personnage lit sa santé de retour par ServeurPrendreSanteRetour)
	if (UHotPointReapparitionPartie* R = UHotPointReapparitionPartie::Get(this))
	{
		const APawn* PionPayeur = PionDe(Payeur);
		const FRotator Regard = PionPayeur ? FRotator(0.f, PionPayeur->GetActorRotation().Yaw + 180.f, 0.f) : FRotator::ZeroRotator;
		const FVector Ici = PionPayeur ? PionPayeur->GetActorLocation() + PionPayeur->GetActorForwardVector() * 120.f : M.Position + FVector(0.f, 0.f, 100.f);
		R->ServeurReapparaitreIci(Mort, FTransform(Regard, Ici));
	}
	SantesRetour.Remove(Mort); // lu ou non : une seule fois
	OnReanime.Broadcast(Payeur, Mort, Prix);
	Publier();
}

void UHotPointReanimation::SurAvance(float /*Avant*/, float Apres)
{
	if (!EstServeur())
	{
		return;
	}
	for (int32 I = EnCours.Num() - 1; I >= 0; --I)
	{
		FString Raison;
		if (!EnCours.IsValidIndex(I))
		{
			continue;
		}
		if (!PeutTenir(EnCours[I], Raison))
		{
			Couper(I, *Raison);
		}
		else if (Apres >= EnCours[I].FinA)
		{
			Reussir(I);
		}
	}
	if (!bFinie && Apres >= HotPointReanimation::Reglage(TEXT("fin_s"), 2400.f))
	{
		const UHotPointPartie* P = UHotPointPartie::Get(this);
		if (P && P->EstJouee())
		{
			bFinie = true;
			for (int32 I = EnCours.Num() - 1; I >= 0; --I)
			{
				Couper(I, TEXT("40:00"));
			}
			if (UHotPointViesPartie* V = UHotPointViesPartie::Get(this))
			{
				V->ServeurEliminerAttentes(TEXT("40:00, arrivée des militaires"));
			}
			Publier();
		}
	}
}

void UHotPointReanimation::SurMoment(EHotPointMomentPartie /*Ancien*/, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace && EstServeur())
	{
		Tirer();
	}
}

void UHotPointReanimation::SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau)
{
	if (!EstServeur())
	{
		return;
	}
	VerifierFin();
	Publier();
}

void UHotPointReanimation::VerifierFin()
{
	// « équipe entière morte sans réanimation possible » : plus aucun voleur en jeu pour payer -> ceux qui attendent sont éliminés
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	if (!V || !P || !P->EstJouee() || V->NbEnJeu(EHotPointEquipe::Bandit) > 0)
	{
		return;
	}
	bool bAttente = false;
	for (APlayerState* J : P->GetJoueurs())
	{
		bAttente |= V->GetEtat(J) == EHotPointEtatVie::AttenteReanimation;
	}
	if (bAttente)
	{
		if (UHotPointViesPartie* V2 = UHotPointViesPartie::Get(this))
		{
			V2->ServeurEliminerAttentes(TEXT("plus aucun voleur en jeu"));
		}
	}
}

// ---- Envoi aux voleurs -----------------------------------------------------------------------------------------

void UHotPointReanimation::Publier()
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	if (!P || !V || !EstServeur())
	{
		return;
	}
	FHotPointReanimationVue Commune;
	for (int32 I = 0; I < Medecins.Num(); ++I)
	{
		FHotPointMedecinVu& M = Commune.Medecins.AddDefaulted_GetRef();
		M.Nom = Medecins[I].Nom;
		M.Position = Medecins[I].Position;
		M.FermeJusquA = Medecins[I].FermeJusquA;
		M.bOccupe = EnCours.ContainsByPredicate([I](const FEnCours& E) { return E.Medecin == I; });
	}
	const TArray<APlayerState*> Joueurs = P->GetJoueurs();
	for (APlayerState* J : Joueurs)
	{
		if (P->GetCamp(J) == EHotPointEquipe::Bandit && V->GetEtat(J) == EHotPointEtatVie::AttenteReanimation)
		{
			FHotPointMortVu& Mo = Commune.Morts.AddDefaulted_GetRef();
			Mo.Joueur = J;
			Mo.Prix = GetPrix(J);
		}
	}
	Commune.bFinie = bFinie;
	for (APlayerState* J : Joueurs)
	{
		AHotPointPartieJoueur* Canal = P->GetCanal(J);
		if (!Canal)
		{
			continue;
		}
		if (P->GetCamp(J) != EHotPointEquipe::Bandit)
		{
			Canal->ServeurDefinirReanimation(FHotPointReanimationVue()); // jamais rien chez un policier
			continue;
		}
		FHotPointReanimationVue Vue = Commune;
		if (V->GetEtat(J) == EHotPointEtatVie::AttenteReanimation)
		{
			Vue.MonPrix = GetPrix(J);
			Vue.bOnMeReanime = EnCours.ContainsByPredicate([J](const FEnCours& E) { return E.Mort.Get() == J; });
		}
		if (const FEnCours* E = EnCours.FindByPredicate([J](const FEnCours& X) { return X.Payeur.Get() == J; }))
		{
			Vue.CibleEnCours = E->Mort.Get();
			Vue.DebutA = E->DebutA;
			Vue.FinA = E->FinA;
		}
		Canal->ServeurDefinirReanimation(Vue);
	}
}
