#include "Pieges/HotPointPiege.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartie.h"
#include "Piste/HotPointPiste.h"
#include "UI/HotPointTextes.h"

// ============================================================================================================
// Les tables
// ============================================================================================================

namespace HotPointPiegesDonnees
{
	namespace
	{
		struct FTables
		{
			bool bLues = false;
			TArray<FDispositif> Dispositifs;
			TMap<FString, float> Reglages;
			TArray<FString> Erreurs;
		};
		FTables& T()
		{
			static FTables Tables;
			return Tables;
		}
		void Lire()
		{
			FTables& Ta = T();
			Ta = FTables();
			Ta.bLues = true;
			TArray<TMap<FString, FString>> L;
			if (!HotPointUI::LireCsv(TEXT("Data/Dispositifs.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Dispositifs.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (Nom.IsEmpty())
				{
					continue;
				}
				FDispositif D;
				D.Nom = FName(*Nom);
				D.NiveauMin = FMath::RoundToInt(HotPointUI::Nombre(R, TEXT("niveau_min"), 1.f));
				D.VueM = HotPointUI::Nombre(R, TEXT("vue_m"), 6.f);
				D.CouperS = HotPointUI::Nombre(R, TEXT("couper_s"));
				D.CoupureS = HotPointUI::Nombre(R, TEXT("coupure_s"));
				D.Alerte = FName(*HotPointUI::Chaine(R, TEXT("alerte")).TrimStartAndEnd().ToUpper());
				D.DelaiS = HotPointUI::Nombre(R, TEXT("delai_s"));
				D.RevientS = HotPointUI::Nombre(R, TEXT("revient_s"));
				Ta.Dispositifs.Add(D);
			}
			L.Reset();
			if (!HotPointUI::LireCsv(TEXT("Data/Pieges.csv"), L))
			{
				Ta.Erreurs.Add(TEXT("Data/Pieges.csv introuvable"));
			}
			for (const TMap<FString, FString>& R : L)
			{
				const FString Nom = HotPointUI::Chaine(R, TEXT("Name")).TrimStartAndEnd();
				if (!Nom.IsEmpty())
				{
					Ta.Reglages.Add(Nom, HotPointUI::Nombre(R, TEXT("valeur")));
				}
			}
			for (const FString& E : Ta.Erreurs)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Pièges : %s"), *E);
			}
		}
		FTables& Lues()
		{
			if (!T().bLues)
			{
				Lire();
			}
			return T();
		}
	}

	const FDispositif* Dispositif(FName Nom)
	{
		return Lues().Dispositifs.FindByPredicate([Nom](const FDispositif& D) { return D.Nom == Nom; });
	}

	float Reglage(const TCHAR* Nom, float ParDefaut)
	{
		const float* V = Lues().Reglages.Find(Nom);
		return V ? *V : ParDefaut;
	}

	void Recharger()
	{
		Lire();
	}

	bool Verifier(TArray<FString>& Erreurs)
	{
		const FTables& Ta = Lues();
		Erreurs.Append(Ta.Erreurs);
		static const TSet<FName> Genres = { TEXT("SONORE"), TEXT("CAMERA"), TEXT("MUETTE"), TEXT("AUCUNE"), TEXT("TRACEUR") };
		for (const FDispositif& D : Ta.Dispositifs)
		{
			if (!Genres.Contains(D.Alerte))
			{
				Erreurs.Add(FString::Printf(TEXT("Dispositifs.csv : %s, alerte « %s » inconnue"), *D.Nom.ToString(), *D.Alerte.ToString()));
			}
			if (D.NiveauMin < 1 || D.NiveauMin > 3)
			{
				Erreurs.Add(FString::Printf(TEXT("Dispositifs.csv : %s, niveau %d hors de 1 à 3"), *D.Nom.ToString(), D.NiveauMin));
			}
		}
		if (Ta.Dispositifs.Num() == 0)
		{
			Erreurs.Add(TEXT("Dispositifs.csv : aucun piège"));
		}
		return Erreurs.Num() == 0;
	}
}

// ============================================================================================================
// Le piège
// ============================================================================================================

AHotPointPiege::AHotPointPiege()
{
	bReplicates = true;
	SetNetUpdateFrequency(4.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	const float Sommeil = 150.f * 100.f;
	SetNetCullDistanceSquared(Sommeil * Sommeil);
}

void AHotPointPiege::BeginPlay()
{
	Super::BeginPlay();
	const float Sommeil = HotPointPiegesDonnees::Reglage(TEXT("sommeil_m"), 150.f) * 100.f;
	SetNetCullDistanceSquared(Sommeil * Sommeil);
	if (HasAuthority())
	{
		if (UHotPointPieges* S = UHotPointPieges::Get(this))
		{
			S->Inscrire(this);
		}
		if (!HotPointPiegesDonnees::Dispositif(Dispositif))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Pièges : %s, dispositif « %s » absent de Data/Dispositifs.csv"), *GetName(), *Dispositif.ToString());
		}
	}
}

void AHotPointPiege::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointPieges* S = UHotPointPieges::Get(this))
	{
		S->Retirer(this);
	}
	Super::EndPlay(Raison);
}

void AHotPointPiege::Definir(EHotPointEtatPiege NouvelEtat, float Fin)
{
	Etat = NouvelEtat;
	FinEtatA = Fin;
	ForceNetUpdate();
}

bool AHotPointPiege::ServeurDeclencher(APlayerState* Voleur, bool bForce, const FString& Description)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(Dispositif);
	if (!HasAuthority() || !P || !D || !P->EstJouee() || Etat != EHotPointEtatPiege::Actif)
	{
		return false;
	}
	if (P->GetCamp(Voleur) != EHotPointEquipe::Bandit)
	{
		return false; // une force de l'ordre ne déclenche rien (N1) ; un joueur sans camp non plus
	}
	Declencheur = Voleur;
	DescriptionEnCours = Description;
	const bool bMuette = D->Alerte == FName(TEXT("MUETTE"));
	const float Delai = (bForce && bMuette) ? HotPointPiegesDonnees::Reglage(TEXT("forcer_delai_s"), 0.f) : D->DelaiS;
	UE_LOG(LogHotPoint, Display, TEXT("Pièges : %s (%s, %s) déclenché par %s : alerte dans %.0f s"), *Dispositif.ToString(), *Lieu.ToString(),
		bMuette ? TEXT("muette") : TEXT("sonore"), *Voleur->GetPlayerName(), Delai);
	if (Delai <= 0.f)
	{
		if (UHotPointPieges* S = UHotPointPieges::Get(this))
		{
			S->Alerter(*this, P->GetHeurePartieS());
		}
	}
	else
	{
		Definir(EHotPointEtatPiege::Alerte, P->GetHeurePartieS() + Delai);
	}
	return true;
}

bool AHotPointPiege::ServeurCouper(APlayerState* Auteur, float DureeS)
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(Dispositif);
	if (!HasAuthority() || !P || !D || Etat == EHotPointEtatPiege::Declenche)
	{
		return false; // l'alerte déjà partie ne se rattrape pas
	}
	const float Duree = DureeS >= 0.f ? DureeS : D->CoupureS;
	if (Duree <= 0.f)
	{
		return false; // ce piège ne se coupe pas (vitrine, porte à code : on le contourne)
	}
	Definir(EHotPointEtatPiege::Coupe, P->GetHeurePartieS() + Duree);
	Declencheur.Reset();
	return true;
}

bool AHotPointPiege::ServeurAnnulerAlerte()
{
	if (!HasAuthority() || Etat != EHotPointEtatPiege::Alerte)
	{
		return false;
	}
	Definir(EHotPointEtatPiege::Actif, 0.f);
	Declencheur.Reset();
	return true;
}

void AHotPointPiege::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AHotPointPiege, Dispositif, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AHotPointPiege, Lieu, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(AHotPointPiege, NomLieu, COND_InitialOnly);
	DOREPLIFETIME(AHotPointPiege, Etat);
	DOREPLIFETIME(AHotPointPiege, FinEtatA);
	DOREPLIFETIME(AHotPointPiege, bVoyantRouge);
}

// ============================================================================================================
// Le service : délais et alerte du lieu exact
// ============================================================================================================

UHotPointPieges* UHotPointPieges::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPieges>() : nullptr;
}

bool UHotPointPieges::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointPieges::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UHotPointPartie* P = Collection.InitializeDependency<UHotPointPartie>())
	{
		HAvance = P->OnAvance.AddUObject(this, &UHotPointPieges::SurAvance);
		HMoment = P->OnMoment.AddUObject(this, &UHotPointPieges::SurMoment);
	}
	Collection.InitializeDependency<UHotPointPiste>();
}

void UHotPointPieges::Deinitialize()
{
	if (UHotPointPartie* P = UHotPointPartie::Get(this))
	{
		P->OnAvance.Remove(HAvance);
		P->OnMoment.Remove(HMoment);
	}
	Super::Deinitialize();
}

void UHotPointPieges::Inscrire(AHotPointPiege* Piege)
{
	Pieges.AddUnique(Piege);
}

void UHotPointPieges::Retirer(AHotPointPiege* Piege)
{
	Pieges.Remove(Piege);
}

bool UHotPointPieges::AlerteDonnee(FName Lieu) const
{
	const UHotPointPartie* P = UHotPointPartie::Get(this);
	const float* D = DerniereAlerte.Find(Lieu);
	return P && D && P->GetHeurePartieS() - *D < HotPointPiegesDonnees::Reglage(TEXT("visite_s"), 600.f);
}

void UHotPointPieges::Alerter(AHotPointPiege& Piege, float Heure)
{
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(Piege.Dispositif);
	const FName Genre = D ? D->Alerte : FName(TEXT("SONORE"));
	const float Visite = HotPointPiegesDonnees::Reglage(TEXT("visite_s"), 600.f);
	Piege.Definir(EHotPointEtatPiege::Declenche, Heure + Visite);
	if (Genre == FName(TEXT("AUCUNE")) || Genre == FName(TEXT("TRACEUR")))
	{
		return; // la grille descend, le coffre compte, la balise bipe : pas d'alerte de lieu (le traceur est une source de la piste à part)
	}
	FHotPointAlerteLieu A;
	A.Lieu = Piege.Lieu;
	A.NomLieu = Piege.NomLieu.IsEmpty() ? Piege.Lieu.ToString() : Piege.NomLieu;
	A.Dispositif = Piege.Dispositif;
	A.Position = Piege.GetActorLocation();
	A.Voleur = Piege.Declencheur.Get();
	A.bMuette = Genre == FName(TEXT("MUETTE"));
	A.Description = Piege.DescriptionEnCours;
	A.HeureS = Heure;
	if (A.bMuette)
	{
		Piege.bVoyantRouge = true; // le seul signe chez le voleur : le voyant du boîtier, s'il le regarde
	}
	ServeurAlerterLieu(A);
}

bool UHotPointPieges::ServeurAlerterLieu(const FHotPointAlerteLieu& Alerte)
{
	UHotPointPartie* P = UHotPointPartie::Get(this);
	const UWorld* Monde = GetWorld();
	if (!P || !Monde || Monde->GetNetMode() == NM_Client || !P->EstJouee())
	{
		return false;
	}
	if (AlerteDonnee(Alerte.Lieu))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Pièges : %s a déjà donné l'alerte pendant cette visite"), *Alerte.Lieu.ToString());
		return false;
	}
	DerniereAlerte.Add(Alerte.Lieu, P->GetHeurePartieS());
	// 1. la piste : lieu exact, sans délai du central, à tous les paliers (L21)
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this); Piste && Alerte.Voleur)
	{
		FHotPointSignalement S;
		S.Source = Alerte.bMuette ? FName(TEXT("ALARME_SILENCIEUSE")) : FName(TEXT("PIEGE_LIEU"));
		S.Suspect = Alerte.Voleur;
		S.Position = Alerte.Position;
		S.Lieu = Alerte.Lieu;
		S.Description = Alerte.Description;
		Piste->ServeurSignaler(S);
	}
	// 2. le bandeau, au même instant : toute la police, et le voleur sauf si l'alerte est muette
	TArray<APlayerState*> Vers;
	for (APlayerState* J : P->GetJoueurs())
	{
		if (P->GetCamp(J) == EHotPointEquipe::Police || (!Alerte.bMuette && J == Alerte.Voleur))
		{
			Vers.Add(J);
		}
	}
	P->ServeurAnnoncerA(TEXT("ALERTE_LIEU"), Vers, Alerte.NomLieu);
	UE_LOG(LogHotPoint, Display, TEXT("Pièges : alerte au lieu exact %s (%s)%s"), *Alerte.NomLieu, *Alerte.Dispositif.ToString(), Alerte.bMuette ? TEXT(", muette") : TEXT(""));
	OnAlerteLieu.Broadcast(Alerte);
	return true;
}

void UHotPointPieges::SurAvance(float Avant, float Apres)
{
	for (int32 I = Pieges.Num() - 1; I >= 0; --I)
	{
		AHotPointPiege* Pi = Pieges[I].Get();
		if (!Pi)
		{
			Pieges.RemoveAt(I);
			continue;
		}
		if (Pi->Etat == EHotPointEtatPiege::Alerte && Apres + KINDA_SMALL_NUMBER >= Pi->FinEtatA)
		{
			Alerter(*Pi, Pi->FinEtatA);
		}
		else if ((Pi->Etat == EHotPointEtatPiege::Coupe || Pi->Etat == EHotPointEtatPiege::Declenche) && Apres + KINDA_SMALL_NUMBER >= Pi->FinEtatA)
		{
			Pi->bVoyantRouge = false;
			Pi->Definir(EHotPointEtatPiege::Actif, 0.f); // le piège revient (fin de coupure, ou visite suivante)
		}
	}
}

void UHotPointPieges::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		DerniereAlerte.Reset();
		for (const TWeakObjectPtr<AHotPointPiege>& W : Pieges)
		{
			if (AHotPointPiege* Pi = W.Get())
			{
				Pi->bVoyantRouge = false;
				Pi->Definir(EHotPointEtatPiege::Actif, 0.f);
			}
		}
	}
}
