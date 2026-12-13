#include "Partie/HotPointPasseurExtraction.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"

namespace
{
	TOptional<bool>& PasseurForce()
	{
		static TOptional<bool> Force;
		return Force;
	}

	float PasseurReglage(const TCHAR* Nom, float ParDefaut)
	{
		return HotPointPartieDonnees::ReglageExtraction(Nom, ParDefaut);
	}
}

UHotPointPasseurExtraction* UHotPointPasseurExtraction::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPasseurExtraction>() : nullptr;
}

void UHotPointPasseurExtraction::ForcerActive(TOptional<bool> Valeur)
{
	PasseurForce() = Valeur;
}

bool UHotPointPasseurExtraction::EstActive()
{
	if (PasseurForce().IsSet())
	{
		return PasseurForce().GetValue();
	}
	return HotPointPartieDonnees::ReglageExtractionTexte(TEXT("facon")).TrimStartAndEnd().Equals(TEXT("B"), ESearchCase::IgnoreCase);
}

bool UHotPointPasseurExtraction::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointPasseurExtraction::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hasard.GenerateNewSeed();
	Collection.InitializeDependency<UHotPointViesPartie>();
	Collection.InitializeDependency<UHotPointCompteurPartie>();
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointPasseurExtraction::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointPasseurExtraction::SurMoment);
	}
	if (UHotPointExtractionPartie* X = Collection.InitializeDependency<UHotPointExtractionPartie>())
	{
		// la commission du passeur, prise sur les dollars déposés (jamais l'équipement) ; rien si la façon B n'est pas choisie
		X->Prelevement = [](const APlayerState*, int32 Dollars, float Heure)
		{
			return UHotPointPasseurExtraction::EstActive() ? Dollars * CommissionPct(Heure) / 100 : 0;
		};
		// un membre du groupe a déposé pendant la venue du passeur : il ne repart pas à vide
		HDepose = X->OnDepose.AddLambda([this](APlayerState* J, int32 Point, int32)
		{
			const UHotPointExtractionPartie* Ex = UHotPointExtractionPartie::Get(this);
			const int32 Groupe = Ex ? Ex->GroupeDe(J) : 0;
			for (FHotPointAppelPasseur& A : Appels)
			{
				if (A.Groupe == Groupe && A.Point == Point && A.bArrive)
				{
					A.bServi = true;
				}
			}
		});
	}
}

void UHotPointPasseurExtraction::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	if (UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this))
	{
		X->OnDepose.Remove(HDepose);
		X->Prelevement = nullptr;
	}
	Super::Deinitialize();
}

bool UHotPointPasseurExtraction::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

int32 UHotPointPasseurExtraction::CommissionPct(float HeureS)
{
	if (HeureS < PasseurReglage(TEXT("b_commission_borne_1_s"), 900.f))
	{
		return FMath::RoundToInt(PasseurReglage(TEXT("b_commission_1_pct"), 20.f));
	}
	if (HeureS < PasseurReglage(TEXT("b_commission_borne_2_s"), 1800.f))
	{
		return FMath::RoundToInt(PasseurReglage(TEXT("b_commission_2_pct"), 10.f));
	}
	return FMath::RoundToInt(PasseurReglage(TEXT("b_commission_3_pct"), 0.f));
}

const FHotPointAppelPasseur* UHotPointPasseurExtraction::GetAppel(int32 Groupe) const
{
	return Appels.FindByPredicate([Groupe](const FHotPointAppelPasseur& A) { return A.Groupe == Groupe; });
}

bool UHotPointPasseurExtraction::Refuser(FString* Raison, const TCHAR* Pourquoi) const
{
	if (Raison)
	{
		*Raison = Pourquoi;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Passeur : appel refusé (%s)"), Pourquoi);
	return false;
}

TArray<APlayerState*> UHotPointPasseurExtraction::MembresDuGroupe(int32 Groupe) const
{
	TArray<APlayerState*> Membres;
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (P && X)
	{
		for (APlayerState* J : P->GetJoueurs())
		{
			if (J && P->GetCamp(J) == EHotPointEquipe::Bandit && X->GroupeDe(J) == Groupe)
			{
				Membres.Add(J);
			}
		}
	}
	return Membres;
}

bool UHotPointPasseurExtraction::ServeurAppeler(APlayerState* Voleur, FString* Raison)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UHotPointViesPartie* V = UHotPointViesPartie::Get(this);
	const UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this);
	UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (!EstServeur() || !P || !V || !X || !Voleur)
	{
		return Refuser(Raison, TEXT("services absents"));
	}
	if (!EstActive())
	{
		return Refuser(Raison, TEXT("la façon B n'est pas choisie"));
	}
	const float Heure = P->GetHeurePartieS();
	if (!P->EstJouee() || Heure > PasseurReglage(TEXT("b_dernier_appel_s"), 2640.f) + KINDA_SMALL_NUMBER)
	{
		return Refuser(Raison, TEXT("plus d'appel (partie pas jouée, ou après 44:00)"));
	}
	if (P->GetCamp(Voleur) != EHotPointEquipe::Bandit || V->GetEtat(Voleur) != EHotPointEtatVie::EnJeu)
	{
		return Refuser(Raison, TEXT("pas un voleur en jeu"));
	}
	const TFunction<bool(const APlayerState*)>& Tenu = UHotPointDeconnexionPartie::FournisseurTenu();
	if ((K && K->EstATerre(Voleur)) || (Tenu && Tenu(Voleur)))
	{
		return Refuser(Raison, TEXT("à terre, plaqué ou menotté"));
	}
	const int32 Groupe = X->GroupeDe(Voleur);
	if (GetAppel(Groupe))
	{
		return Refuser(Raison, TEXT("un appel est déjà en cours pour son groupe"));
	}
	if (const float* Des = RappelDes.Find(Groupe); Des && Heure + KINDA_SMALL_NUMBER < *Des)
	{
		return Refuser(Raison, TEXT("le passeur vient de repartir à vide : rappel plus tard"));
	}
	const TOptional<FVector> Ici = X->PositionDe(Voleur);
	const TArray<FHotPointPointExtraction>& Points = X->GetPoints();
	if (!Ici.IsSet() || Points.Num() == 0)
	{
		return Refuser(Raison, TEXT("aucun point, ou position inconnue"));
	}
	// le rendez-vous : le plus proche de lui, loin de toute force de l'ordre, pas à l'autre bout (sinon le plus proche)
	const TArray<FHotPointForceExtraction> Forces = X->ForcesActuelles();
	const double Loin = PasseurReglage(TEXT("b_rdv_loin_forces_m"), 150.f) * 100.0;
	const double Max = PasseurReglage(TEXT("b_rdv_max_m"), 600.f) * 100.0;
	int32 Choix = INDEX_NONE;
	int32 PlusProche = INDEX_NONE;
	double DistanceChoix = TNumericLimits<double>::Max();
	double DistanceProche = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const double D = FVector::Dist2D(Ici.GetValue(), Points[I].Centre);
		if (D < DistanceProche)
		{
			DistanceProche = D;
			PlusProche = I;
		}
		const bool bLoinDesForces = !Forces.ContainsByPredicate([&Points, I, Loin](const FHotPointForceExtraction& F) { return FVector::Dist2D(F.Oeil, Points[I].Centre) <= Loin; });
		if (bLoinDesForces && D <= Max && D < DistanceChoix)
		{
			DistanceChoix = D;
			Choix = I;
		}
	}
	if (Choix == INDEX_NONE)
	{
		Choix = PlusProche;
	}
	FHotPointAppelPasseur& A = Appels.AddDefaulted_GetRef();
	A.Groupe = Groupe;
	A.Point = Choix;
	A.Appelant = Voleur;
	A.AppelAS = Heure;
	const bool bConvoi = Heure + KINDA_SMALL_NUMBER >= PasseurReglage(TEXT("bonus_convoi_s"), 2400.f);
	A.ArriveeAS = Heure + PasseurReglage(bConvoi ? TEXT("b_passeur_arrivee_convoi_s") : TEXT("b_passeur_arrivee_s"), bConvoi ? 30.f : 60.f);
	A.RepartAS = A.ArriveeAS + PasseurReglage(TEXT("b_passeur_attente_max_s"), 60.f);
	// la police : une zone autour du rendez-vous, pas le point exact
	const float RayonM = PasseurReglage(TEXT("b_zone_precision_m"), 250.f);
	const FVector2D Decalage = FVector2D(Hasard.FRandRange(-1.f, 1.f), Hasard.FRandRange(-1.f, 1.f)).GetSafeNormal() * Hasard.FRandRange(0.f, RayonM * 50.f);
	const FVector CentreZone = Points[Choix].Centre + FVector(Decalage.X, Decalage.Y, 0.0);
	UE_LOG(LogHotPoint, Display, TEXT("Passeur : %s appelle, rendez-vous %s, arrivée dans %.0f s"), *Voleur->GetPlayerName(), *Points[Choix].Nom.ToString(), A.ArriveeAS - Heure);
	const FString NomPoint = Points[Choix].Nom.ToString();
	P->ServeurAnnoncer(TEXT("APPEL_EXTRACTION"));
	P->ServeurAnnoncerA(TEXT("PASSEUR_EN_ROUTE"), MembresDuGroupe(Groupe), NomPoint);
	OnAppel.Broadcast(Voleur, Choix, CentreZone, RayonM);
	return true;
}

void UHotPointPasseurExtraction::SurAvance(float Avant, float Apres)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	UHotPointExtractionPartie* X = UHotPointExtractionPartie::Get(this);
	if (!EstServeur() || !P || !X || Appels.Num() == 0)
	{
		return;
	}
	for (int32 I = 0; I < Appels.Num();)
	{
		FHotPointAppelPasseur& A = Appels[I];
		if (!A.bArrive && Apres + KINDA_SMALL_NUMBER >= A.ArriveeAS)
		{
			// il arrive : le point s'ouvre pour ce groupe seul, la police l'apprend exactement
			A.bArrive = true;
			X->ServeurOuvrir(A.Point, A.Groupe, A.RepartAS);
			const FString NomPoint = X->GetPoints().IsValidIndex(A.Point) ? X->GetPoints()[A.Point].Nom.ToString() : FString();
			UE_LOG(LogHotPoint, Display, TEXT("Passeur : arrivé à %s"), *NomPoint);
			P->ServeurAnnoncer(TEXT("PASSEUR_ARRIVE"), nullptr, NomPoint);
			OnPasseurArrive.Broadcast(A.Point, A.Groupe);
		}
		if (A.bArrive && Apres + KINDA_SMALL_NUMBER >= A.RepartAS)
		{
			// il repart, avec ou sans eux : un compteur pas fini est interrompu
			const FHotPointAppelPasseur Fini = A;
			Appels.RemoveAt(I);
			X->ServeurFermer(Fini.Point, Fini.Groupe, true);
			if (!Fini.bServi)
			{
				RappelDes.Add(Fini.Groupe, Apres + PasseurReglage(TEXT("b_rappel_s"), 120.f));
			}
			UE_LOG(LogHotPoint, Display, TEXT("Passeur : reparti%s"), Fini.bServi ? TEXT("") : TEXT(" à vide"));
			OnPasseurReparti.Broadcast(Fini.Point, Fini.Groupe, !Fini.bServi);
			continue;
		}
		++I;
	}
}

void UHotPointPasseurExtraction::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace || Nouveau == EHotPointMomentPartie::Bilan)
	{
		Appels.Reset();
		RappelDes.Reset();
	}
}
