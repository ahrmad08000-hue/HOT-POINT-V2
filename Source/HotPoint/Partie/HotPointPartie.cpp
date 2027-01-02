#include "Partie/HotPointPartie.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "Salon/HotPointLobby.h"
#include "TimerManager.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReanimation.h"
#include "Police/HotPointForces.h"

namespace
{
	UHotPointPartie* PartieDuMonde(UWorld* Monde)
	{
		return Monde ? Monde->GetSubsystem<UHotPointPartie>() : nullptr;
	}

	/** HotPoint.Partie.Demarrer : la partie commence (mise en place, puis 0:00), sur le serveur */
	FAutoConsoleCommandWithWorldAndArgs PartieCommandeDemarrer(
		TEXT("HotPoint.Partie.Demarrer"),
		TEXT("Démarre la partie sur le serveur (mise en place de 20 s, puis 0:00)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Monde)
		{
			if (UHotPointPartie* P = PartieDuMonde(Monde))
			{
				P->ServeurDemarrer();
			}
		}));

	/** HotPoint.Partie.AllerA 19:50 : la partie saute à cette heure (essai du créateur ; remplace HotPoint.Forces.AllerA) */
	FAutoConsoleCommandWithWorldAndArgs PartieCommandeAllerA(
		TEXT("HotPoint.Partie.AllerA"),
		TEXT("Met la partie à cette heure (mm:ss ou secondes), sur le serveur : 08:00 gros coups, 20:00 bonus, 56:00 dernière chance, 59:00 fin"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arguments, UWorld* Monde)
		{
			float Heure = 0.f;
			UHotPointPartie* P = PartieDuMonde(Monde);
			if (P && Arguments.Num() > 0 && HotPointPartie::LireHeure(Arguments[0], Heure))
			{
				P->ServeurAllerA(Heure);
			}
		}));

	/** HotPoint.Partie.Vitesse 30 : l'horloge va 30 fois plus vite (essais ; 1 = temps réel) */
	FAutoConsoleCommandWithWorldAndArgs PartieCommandeVitesse(
		TEXT("HotPoint.Partie.Vitesse"),
		TEXT("Vitesse de l'horloge de la partie (1 = temps réel), sur le serveur"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arguments, UWorld* Monde)
		{
			if (UHotPointPartie* P = PartieDuMonde(Monde); P && Arguments.Num() > 0)
			{
				P->ServeurDefinirVitesse(FCString::Atof(*Arguments[0]));
			}
		}));

	/** HotPoint.Partie.ValiderRetour : chez le joueur, appuie sur « Valider » de l'écran de retour (01.4 bis ; essais réseau).
	 *  Envoyé au tic suivant : lancée par un script Python, la commande tourne sous FEditorScriptExecutionGuard, où le moteur joue tout appel
	 *  « Server » en local (GAllowActorScriptExecutionInEditor, Engine/Private/Actor.cpp, GetFunctionCallspace) */
	FAutoConsoleCommandWithWorldAndArgs PartieCommandeValiderRetour(
		TEXT("HotPoint.Partie.ValiderRetour"),
		TEXT("Chez le joueur : « Valider » sur l'écran de retour (le serveur décide)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Monde)
		{
			TWeakObjectPtr<UWorld> MondeFaible(Monde);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([MondeFaible](float)
			{
				const UHotPointPartie* P = PartieDuMonde(MondeFaible.Get());
				if (AHotPointPartieJoueur* Canal = P ? P->GetCanal(nullptr) : nullptr)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("RETOUR VALIDER : demande envoyee (ecran %s)"), Canal->GetRetour().bEcran ? TEXT("ouvert") : TEXT("ferme"));
					Canal->ServerValiderRetour();
				}
				else
				{
					UE_LOG(LogHotPoint, Warning, TEXT("RETOUR VALIDER : pas de canal de partie"));
				}
				return false;
			}));
		}));

	/** HotPoint.Partie.Etat : écrit le moment, l'heure et les joueurs dans le journal */
	FAutoConsoleCommandWithWorldAndArgs PartieCommandeEtat(
		TEXT("HotPoint.Partie.Etat"),
		TEXT("Écrit le moment et l'heure de la partie dans le journal"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Monde)
		{
			if (const UHotPointPartie* P = PartieDuMonde(Monde))
			{
				UE_LOG(LogHotPoint, Display, TEXT("Partie : %s à %s (vitesse %.1f), %d joueurs inscrits"),
					*HotPointPartie::NomMoment(P->GetMoment()).ToString(), *HotPointPartie::EcrireHeure(P->GetHeurePartieS()),
					P->GetVitesse(), P->GetJoueurs().Num());
			}
		}));
}

UHotPointPartie* UHotPointPartie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointPartie>() : nullptr;
}

bool UHotPointPartie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && HotPointPartieDonnees::ReglesActives(); // interrupteur général (Partie.csv)
}

void UHotPointPartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	HArrivee = FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &UHotPointPartie::SurArrivee);
	HDepart = FGameModeEvents::OnGameModeLogoutEvent().AddUObject(this, &UHotPointPartie::SurDepart);
}

void UHotPointPartie::Deinitialize()
{
	FGameModeEvents::OnGameModePostLoginEvent().Remove(HArrivee);
	FGameModeEvents::OnGameModeLogoutEvent().Remove(HDepart);
	Super::Deinitialize();
}

TStatId UHotPointPartie::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointPartie, STATGROUP_Tickables);
}

bool UHotPointPartie::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointPartie::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	FActorSpawnParameters P;
	P.Name = MakeUniqueObjectName(&Monde, AHotPointPartieEtat::StaticClass(), TEXT("HotPointPartieEtat"));
	P.ObjectFlags |= RF_Transient;
	Etat = Monde.SpawnActor<AHotPointPartieEtat>(P);
	PublierEtat();

	// TL3 : avec le lobby, personne n'entre dans la partie sans avoir lancé ; c'est lui qui inscrit et qui démarre
	if (UHotPointLobby::Actif(&Monde))
	{
		UE_LOG(LogHotPoint, Display, TEXT("Partie : en attente du lobby"));
		return;
	}

	// les joueurs déjà là (le joueur local d'une partie solo arrive avant le départ du monde)
	for (FConstPlayerControllerIterator It = Monde.GetPlayerControllerIterator(); It; ++It)
	{
		ServeurInscrire(It->Get());
	}

	// départ tout seul sur les cartes de la table (la ville) ; ailleurs (essais des autres tâches, salon) : rien ne bouge
	const FString Carte = UWorld::RemovePIEPrefix(Monde.GetMapName());
	TArray<FString> Cartes;
	HotPointPartieDonnees::ReglageTexte(TEXT("cartes_auto")).ParseIntoArray(Cartes, TEXT("|"));
	for (const FString& C : Cartes)
	{
		if (C.TrimStartAndEnd().Equals(Carte, ESearchCase::IgnoreCase))
		{
			// T01 étape 4 (01.12) : sur un serveur dédié, personne n'est là au départ du monde : la mise en place de 20 s attend le
			// premier joueur (elle sert aussi à laisser charger les autres), sinon elle passait avant toute arrivée
			if (Joueurs.Num() > 0)
			{
				ServeurDemarrer();
			}
			else
			{
				bDepartAuPremier = true;
				UE_LOG(LogHotPoint, Display, TEXT("Partie : départ à l'arrivée du premier joueur"));
			}
			break;
		}
	}
}

void UHotPointPartie::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (EstServeur())
	{
		DeciderRenforts(); // le camp vient souvent de l'état du joueur (pont du pack), sans appel à ServeurDefinirCamp
	}
	if (EstServeur() && bEnMarche)
	{
		ServeurAvancer(DeltaTime);
	}
}

// ---- L'horloge -----------------------------------------------------------------------------------------------

EHotPointMomentPartie UHotPointPartie::GetMoment() const
{
	if (EstServeur())
	{
		return Moment;
	}
	const AHotPointPartieEtat* E = GetEtat();
	return E ? E->GetMoment() : EHotPointMomentPartie::Attente;
}

float UHotPointPartie::GetHeurePartieS() const
{
	if (EstServeur())
	{
		return static_cast<float>(HeureS);
	}
	const AHotPointPartieEtat* E = GetEtat();
	return E ? E->GetHeurePartieS() : 0.f;
}

FHotPointCompteurCamps UHotPointPartie::GetCompteur() const
{
	const AHotPointPartieEtat* E = GetEtat();
	return E ? E->GetCompteur() : FHotPointCompteurCamps();
}

bool UHotPointPartie::EstGele() const
{
	const EHotPointMomentPartie M = GetMoment();
	return M == EHotPointMomentPartie::MiseEnPlace || M == EHotPointMomentPartie::Bilan || M == EHotPointMomentPartie::Fermee;
}

TArray<FHotPointRecherche> UHotPointPartie::GetRecherches() const
{
	const AHotPointPartieEtat* E = GetEtat();
	return E ? E->GetRecherches() : TArray<FHotPointRecherche>();
}

AHotPointPartieEtat* UHotPointPartie::GetEtat() const
{
	if (AHotPointPartieEtat* E = Etat.Get())
	{
		return E;
	}
	// chez un client, avant l'appel d'EtatArrive (BeginPlay de l'acteur reçu)
	if (UWorld* Monde = GetWorld())
	{
		for (TActorIterator<AHotPointPartieEtat> It(Monde); It; ++It)
		{
			const_cast<UHotPointPartie*>(this)->Etat = *It;
			return *It;
		}
	}
	return nullptr;
}

bool UHotPointPartie::ServeurDemarrer()
{
	if (!GIsAutomationTesting && GetWorld() && GetWorld()->WorldType == EWorldType::Game && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		return false; // Le monde local est réservé au QG.
	}
	if (!EstServeur() || (Moment != EHotPointMomentPartie::Attente && Moment != EHotPointMomentPartie::Fermee))
	{
		return false;
	}
	const double Debut = HotPointPartieDonnees::Debut(EHotPointMomentPartie::MiseEnPlace);
	AnnoncesFaites.Reset();
	DerniereFois.Reset();
	FinTotA = -1.0;
	HeureFinS = -1.f;
	Moment = EHotPointMomentPartie::Attente;
	bEnMarche = true;
	UE_LOG(LogHotPoint, Display, TEXT("Partie : départ (mise en place à %s), %d joueurs inscrits"), *HotPointPartie::EcrireHeure(Debut), Joueurs.Num());
	HeureS = Debut;
	Traiter(Debut - 1e-3, Debut, false);
	PublierEtat();
	return true;
}

bool UHotPointPartie::ServeurAllerA(float HeurePartieS)
{
	if (!EstServeur())
	{
		return false;
	}
	if (Moment == EHotPointMomentPartie::Attente || Moment == EHotPointMomentPartie::Fermee)
	{
		if (!ServeurDemarrer()) { return false; }
	}
	const double Avant = HeureS;
	const double Apres = FMath::Max<double>(HeurePartieS, HotPointPartieDonnees::Debut(EHotPointMomentPartie::MiseEnPlace));
	UE_LOG(LogHotPoint, Display, TEXT("Partie : la partie passe de %s à %s"), *HotPointPartie::EcrireHeure(Avant), *HotPointPartie::EcrireHeure(Apres));
	if (Apres >= Avant)
	{
		Traiter(Avant, Apres, true);
		OnAvance.Broadcast(static_cast<float>(Avant), static_cast<float>(HeureS));
	}
	else
	{
		// en arrière : les annonces d'après redeviennent à dire, le moment est celui de la nouvelle heure
		HeureS = Apres;
		for (const HotPointPartieDonnees::FLigneAnnonce& A : HotPointPartieDonnees::Annonces())
		{
			if (A.bALHeure && A.Instant() > Apres)
			{
				AnnoncesFaites.Remove(A.Cle);
			}
		}
		bEnMarche = true;
		HeureFinS = -1.f;
		FinTotA = -1.0;
		ChangerMoment(HotPointPartieDonnees::MomentA(Apres));
	}
	CalerForces();
	PublierEtat();
	return true;
}

bool UHotPointPartie::ServeurDefinirVitesse(float NouvelleVitesse)
{
	if (!EstServeur() || !(NouvelleVitesse > 0.f))
	{
		return false;
	}
	Vitesse = FMath::Clamp(NouvelleVitesse, 0.01f, 1000.f);
	PublierEtat();
	return true;
}

bool UHotPointPartie::ServeurFinirTot(float DelaiS)
{
	if (!EstServeur() || !EstJouee())
	{
		return false;
	}
	const double A = HeureS + FMath::Max(0.f, DelaiS);
	// La dernière arrestation peut arriver pendant les toutes dernières secondes.
	// Ne jamais reprogrammer un bilan au-delà de la fin normale.
	if (A >= HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan)) return false;
	FinTotA = FinTotA < 0.0 ? A : FMath::Min(FinTotA, A);
	UE_LOG(LogHotPoint, Display, TEXT("Partie : fin plus tôt à %s"), *HotPointPartie::EcrireHeure(FinTotA));
	return true;
}

void UHotPointPartie::ServeurAvancer(float DeltaS)
{
	if (!EstServeur() || !bEnMarche || DeltaS <= 0.f)
	{
		return;
	}
	DeciderRenforts();
	const double Avant = HeureS;
	Traiter(Avant, Avant + static_cast<double>(DeltaS) * Vitesse, false);
	OnAvance.Broadcast(static_cast<float>(Avant), static_cast<float>(HeureS));
}

void UHotPointPartie::Traiter(double Avant, double Apres, bool bSaut)
{
	// fin plus tôt : on s'arrête à l'heure prévue, puis le bilan commence (le chrono saute à 59:00, l'heure réelle est gardée)
	if (FinTotA >= 0.0 && Apres >= FinTotA && EstJouee())
	{
		const double Fin = FinTotA;
		FinTotA = -1.0;
		Traiter(Avant, Fin, bSaut);
		HeureFinS = static_cast<float>(Fin);
		const double Bilan = HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan);
		for (const HotPointPartieDonnees::FLigneAnnonce& A : HotPointPartieDonnees::Annonces())
		{
			if (A.bALHeure && A.Instant() < Bilan)
			{
				AnnoncesFaites.Add(A.Cle); // ce qui reste avant 59:00 n'arrivera pas : ne pas l'annoncer
			}
		}
		// droit au bilan, sans passer par les moments qui restaient (pas de convoi ni de bouclage annoncés aux systèmes)
		HeureS = Bilan;
		ChangerMoment(EHotPointMomentPartie::Bilan);
		Traiter(Bilan - 1e-3, Bilan, false);
		PublierEtat();
		return;
	}

	HeureS = Apres;

	// les moments franchis, dans l'ordre (un saut de 0:00 à 56:00 dit GROS_COUPS, SWAT, CONVOI puis ARMEE aux systèmes)
	const EHotPointMomentPartie Cible = HotPointPartieDonnees::MomentA(static_cast<float>(Apres));
	while (Moment < Cible)
	{
		const EHotPointMomentPartie Suivant = static_cast<EHotPointMomentPartie>(static_cast<uint8>(Moment) + 1);
		if (Suivant == EHotPointMomentPartie::Bilan && HeureFinS < 0.f)
		{
			HeureFinS = static_cast<float>(HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan)); // lue par le bilan
		}
		ChangerMoment(Suivant);
		if (Moment == EHotPointMomentPartie::Police)
		{
			CalerForces();
		}
	}

	// les annonces à l'heure entre Avant (exclu) et Apres (compris) ; après un saut, seulement les dernières secondes
	const float Rattrapage = HotPointPartieDonnees::Reglage(TEXT("annonce_rattrapage_s"), 5.f);
	TArray<const HotPointPartieDonnees::FLigneAnnonce*> ADire;
	for (const HotPointPartieDonnees::FLigneAnnonce& A : HotPointPartieDonnees::Annonces())
	{
		if (!A.bALHeure || AnnoncesFaites.Contains(A.Cle))
		{
			continue;
		}
		const double T = A.Instant();
		if (T > Avant && T <= Apres + 1e-4)
		{
			AnnoncesFaites.Add(A.Cle);
			if (!bSaut || T >= Apres - Rattrapage)
			{
				ADire.Add(&A);
			}
		}
	}
	ADire.StableSort([](const HotPointPartieDonnees::FLigneAnnonce& X, const HotPointPartieDonnees::FLigneAnnonce& Y) { return X.Instant() < Y.Instant(); });
	for (const HotPointPartieDonnees::FLigneAnnonce* A : ADire)
	{
		FHotPointAnnonce Annonce;
		Annonce.Cle = A->Cle;
		Annonce.Texte = A->Texte;
		Annonce.BandeauS = A->BandeauS;
		Annonce.Voix = A->Voix;
		Annonce.HeurePartieS = static_cast<float>(A->Instant());
		Annonce.Destinataires = A->Destinataires;
		Dire(Annonce, A->Destinataires, nullptr);
	}

	if (Moment == EHotPointMomentPartie::Fermee && bEnMarche)
	{
		bEnMarche = false;
		UE_LOG(LogHotPoint, Display, TEXT("Partie : fermée"));
		PublierEtat();
		// T01 étape 4 (01.16) : serveur remis à neuf : la carte est rechargée pour une nouvelle partie ; ceux qui restent la rejouent
		// (résultats déjà écrits par UHotPointResultatsPartie à la fermeture). Un peu après, pour laisser partir les derniers envois.
		const float ApresS = HotPointPartieDonnees::Reglage(TEXT("nouvelle_partie_s"), 2.f);
		if (UWorld* Monde = GetWorld(); Monde && HotPointPartieDonnees::Reglage(TEXT("nouvelle_partie_auto"), 1.f) > 0.f)
		{
			FTimerHandle H;
			Monde->GetTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this]() { ServeurNouvellePartie(); }), FMath::Max(0.1f, ApresS), false);
		}
	}
}

void UHotPointPartie::ServeurNouvellePartie()
{
	UWorld* Monde = GetWorld();
	if (!EstServeur() || !Monde || bNouvellePartieDemandee)
	{
		return;
	}
	// jamais dans l'éditeur (PIE) ni dans les essais automatiques : un rechargement y casserait la session ; dans le jeu seulement
	if (Monde->WorldType != EWorldType::Game || Monde->GetNetMode() != NM_DedicatedServer)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Partie : nouvelle partie non lancée (monde %d, pas un jeu)"), static_cast<int32>(Monde->WorldType));
		return;
	}
	bNouvellePartieDemandee = true;
	FString Url = Monde->GetOutermost()->GetName();
	UE_LOG(LogHotPoint, Display, TEXT("Partie : nouvelle partie : la carte %s est rechargée"), *Url);
	Monde->ServerTravel(Url);
}

void UHotPointPartie::ChangerMoment(EHotPointMomentPartie Nouveau)
{
	if (Nouveau == Moment)
	{
		return;
	}
	const EHotPointMomentPartie Ancien = Moment;
	Moment = Nouveau;
	UE_LOG(LogHotPoint, Display, TEXT("Partie : %s à %s"), *HotPointPartie::NomMoment(Nouveau).ToString(), *HotPointPartie::EcrireHeure(HeureS));
	PublierEtat();
	OnMoment.Broadcast(Ancien, Nouveau);
}

void UHotPointPartie::PublierEtat()
{
	if (AHotPointPartieEtat* E = Etat.Get(); E && EstServeur())
	{
		E->Vitesse = Vitesse;
		E->ServeurDefinir(Moment, static_cast<float>(HeureS), bEnMarche);
	}
}

void UHotPointPartie::CalerForces()
{
	if (HeureS < 0.0 || HotPointPartieDonnees::Reglage(TEXT("caler_forces"), 1.f) < 0.5f || !EstJouee())
	{
		return;
	}
	if (UHotPointForces* Forces = UHotPointForces::Get(this))
	{
		Forces->ServeurCaler(static_cast<float>(HeureS));
	}
}

void UHotPointPartie::ClientMomentRecu(EHotPointMomentPartie NouveauMoment)
{
	if (EstServeur() || NouveauMoment == MomentClient)
	{
		return;
	}
	const EHotPointMomentPartie Ancien = MomentClient;
	MomentClient = NouveauMoment;
	OnMoment.Broadcast(Ancien, NouveauMoment);
}

void UHotPointPartie::EtatArrive(AHotPointPartieEtat* NouvelEtat)
{
	Etat = NouvelEtat;
	if (!EstServeur() && NouvelEtat)
	{
		ClientMomentRecu(NouvelEtat->GetMoment());
	}
}

void UHotPointPartie::CanalArrive(AHotPointPartieJoueur* Canal)
{
	if (!EstServeur() && Canal)
	{
		CanalLocal = Canal;
	}
}

// ---- Les annonces --------------------------------------------------------------------------------------------

bool UHotPointPartie::ServeurAnnoncer(FName Cle, APlayerState* Joueur, const FString& Argument)
{
	if (!EstServeur())
	{
		return false;
	}
	const HotPointPartieDonnees::FLigneAnnonce* L = HotPointPartieDonnees::Annonce(Cle);
	if (!L || (L->Destinataires == EHotPointDestinataires::Joueur && !Joueur))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Partie : annonce %s refusée (%s)"), *Cle.ToString(), L ? TEXT("aucun joueur") : TEXT("absente de Annonces.csv"));
		return false;
	}
	if (L->IntervalleMinS > 0.f)
	{
		if (const double* D = DerniereFois.Find(Cle); D && HeureS - *D < L->IntervalleMinS)
		{
			UE_LOG(LogHotPoint, Display, TEXT("Partie : annonce %s déjà dite il y a %.0f s, pas redite"), *Cle.ToString(), HeureS - *D);
			return false;
		}
		DerniereFois.Add(Cle, HeureS);
	}
	FHotPointAnnonce Annonce;
	Annonce.Cle = L->Cle;
	Annonce.Texte = L->Texte.Replace(TEXT("{0}"), *Argument);
	Annonce.BandeauS = L->BandeauS;
	Annonce.Voix = L->Voix;
	Annonce.HeurePartieS = static_cast<float>(HeureS);
	Annonce.Destinataires = L->Destinataires;
	Dire(Annonce, L->Destinataires, Joueur);
	return true;
}

bool UHotPointPartie::ServeurAnnoncerA(FName Cle, const TArray<APlayerState*>& Liste, const FString& Argument)
{
	const HotPointPartieDonnees::FLigneAnnonce* L = EstServeur() ? HotPointPartieDonnees::Annonce(Cle) : nullptr;
	if (!L || L->Destinataires != EHotPointDestinataires::Joueur)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Partie : annonce %s refusée (absente, ou pas une annonce à des joueurs choisis)"), *Cle.ToString());
		return false;
	}
	FHotPointAnnonce Annonce;
	Annonce.Cle = L->Cle;
	Annonce.Texte = L->Texte.Replace(TEXT("{0}"), *Argument);
	Annonce.BandeauS = L->BandeauS;
	Annonce.Voix = L->Voix;
	Annonce.HeurePartieS = static_cast<float>(HeureS);
	Annonce.Destinataires = EHotPointDestinataires::Joueur;
	Dire(Annonce, EHotPointDestinataires::Joueur, nullptr, &Liste);
	return true;
}

void UHotPointPartie::Dire(const FHotPointAnnonce& Annonce, EHotPointDestinataires Destinataires, APlayerState* Joueur, const TArray<APlayerState*>* Liste)
{
	TArray<APlayerState*> Vers;
	for (const FJoueur& J : Joueurs)
	{
		APlayerState* PS = J.Etat.Get();
		if (!PS)
		{
			continue;
		}
		const EHotPointEquipe Camp = GetCamp(PS);
		const bool bPour =
			Destinataires == EHotPointDestinataires::Tous ||
			(Destinataires == EHotPointDestinataires::Voleurs && Camp == EHotPointEquipe::Bandit) ||
			(Destinataires == EHotPointDestinataires::Police && Camp == EHotPointEquipe::Police) ||
			(Destinataires == EHotPointDestinataires::Joueur && (Liste ? Liste->Contains(PS) : PS == Joueur));
		if (bPour)
		{
			Vers.Add(PS);
			if (AHotPointPartieJoueur* Canal = J.Canal.Get())
			{
				Canal->ServeurDire(Annonce);
			}
		}
	}
	FAnnonceDite& D = AnnoncesDites.AddDefaulted_GetRef();
	D.Cle = Annonce.Cle;
	D.HeureS = Annonce.HeurePartieS;
	for (APlayerState* PS : Vers)
	{
		D.Destinataires.Add(PS);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Partie : annonce %s (« %s ») à %d joueurs"), *Annonce.Cle.ToString(), *Annonce.Texte, Vers.Num());
	OnAnnonceServeur.Broadcast(Annonce, Vers);
}

// ---- Les joueurs ---------------------------------------------------------------------------------------------

UHotPointPartie::FJoueur* UHotPointPartie::Trouver(const APlayerState* Joueur)
{
	return Joueur ? Joueurs.FindByPredicate([Joueur](const FJoueur& J) { return J.Etat.Get() == Joueur; }) : nullptr;
}

const UHotPointPartie::FJoueur* UHotPointPartie::Trouver(const APlayerState* Joueur) const
{
	return Joueur ? Joueurs.FindByPredicate([Joueur](const FJoueur& J) { return J.Etat.Get() == Joueur; }) : nullptr;
}

void UHotPointPartie::SurArrivee(AGameModeBase* Mode, APlayerController* Controleur)
{
	if (Mode && Mode->GetWorld() == GetWorld() && !UHotPointLobby::Actif(GetWorld()))
	{
		ServeurInscrire(Controleur);
	}
}

void UHotPointPartie::SurDepart(AGameModeBase* Mode, AController* Sortant)
{
	if (Mode && Mode->GetWorld() == GetWorld())
	{
		ServeurDepart(Sortant);
	}
}

void UHotPointPartie::ServeurDepart(AController* Sortant)
{
	const int32 I = (EstServeur() && Sortant) ? Joueurs.IndexOfByPredicate([Sortant](const FJoueur& J) { return J.Controleur.Get() == Sortant; }) : INDEX_NONE;
	if (I == INDEX_NONE)
	{
		return;
	}
	APlayerState* PS = Joueurs[I].Etat.Get();
	// sa place gardée 120 s (L10, B11) : décidé avant de le retirer (son camp et ses vies sont encore là)
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this);
	const bool bAbsent = D && PS && D->ServeurGarderPlace(PS, GetCamp(PS));
	const int32 J = Joueurs.IndexOfByPredicate([Sortant](const FJoueur& X) { return X.Controleur.Get() == Sortant; });
	if (J != INDEX_NONE)
	{
		if (AHotPointPartieJoueur* Canal = Joueurs[J].Canal.Get())
		{
			Canal->Destroy();
		}
		Joueurs.RemoveAt(J);
	}
	if (!bAbsent)
	{
		OnJoueurParti.Broadcast(PS);
	}
}

void UHotPointPartie::ServeurInscrire(APlayerController* Controleur)
{
	UWorld* Monde = GetWorld();
	APlayerState* PS = Controleur ? Controleur->PlayerState.Get() : nullptr;
	if (!EstServeur() || !Monde || !PS || Trouver(PS))
	{
		return;
	}
	// un absent qui revient à temps (L10) : son camp d'abord, puis ses données (OnRevenu), puis l'inscription normale
	UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this);
	EHotPointEquipe CampRetour = EHotPointEquipe::Aucune;
	const bool bRetour = D && D->ServeurPreparerRetour(PS, CampRetour);
	FJoueur& J = Joueurs.AddDefaulted_GetRef();
	J.Etat = PS;
	J.Controleur = Controleur;
	if (bRetour)
	{
		J.Camp = CampRetour;
		J.bCampFixe = true;
	}
	FActorSpawnParameters P;
	P.Owner = Controleur;
	P.ObjectFlags |= RF_Transient;
	if (AHotPointPartieJoueur* Canal = Monde->SpawnActor<AHotPointPartieJoueur>(P))
	{
		Canal->EtatJoueur = PS;
		J.Canal = Canal;
	}
	UE_LOG(LogHotPoint, Display, TEXT("Partie : %s inscrit (%d joueurs)%s"), *PS->GetPlayerName(), Joueurs.Num(), bRetour ? TEXT(", revenu à temps") : TEXT(""));
	if (bRetour)
	{
		D->ServeurConfirmerRetour(PS);
	}
	OnJoueurInscrit.Broadcast(PS);
	if (bRetour)
	{
		OnCampDefini.Broadcast(PS);
	}
	if (bDepartAuPremier)
	{
		bDepartAuPremier = false;
		ServeurDemarrer();
	}
}

void UHotPointPartie::ServeurDefinirCamp(APlayerState* Joueur, EHotPointEquipe Camp)
{
	if (!EstServeur())
	{
		return;
	}
	if (FJoueur* J = Trouver(Joueur))
	{
		J->Camp = Camp;
		J->bCampFixe = true;
		if (AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Joueur); E && Camp == EHotPointEquipe::Police)
		{
			E->ServeurDebutService(EstJouee() ? GetHeurePartieS() : 0.f);
		}
		DeciderRenforts();
		OnCampDefini.Broadcast(Joueur);
	}
}

int32 UHotPointPartie::RenfortPct()
{
	return FMath::Max(0, FMath::RoundToInt(HotPointReanimation::Reglage(TEXT("renfort_pct"), 30.f)));
}

bool UHotPointPartie::EstRenfort(const APlayerState* Joueur) const
{
	const FJoueur* J = Trouver(Joueur);
	return J && J->bRenfortDecide && J->bRenfort;
}

EHotPointEquipe UHotPointPartie::GetCampRenfort() const
{
	int32 Voleurs = 0;
	int32 Policiers = 0;
	for (const FJoueur& J : Joueurs)
	{
		const EHotPointEquipe C = J.Etat.IsValid() ? GetCamp(J.Etat.Get()) : EHotPointEquipe::Aucune;
		Voleurs += C == EHotPointEquipe::Bandit ? 1 : 0;
		Policiers += C == EHotPointEquipe::Police ? 1 : 0;
	}
	return Voleurs < Policiers ? EHotPointEquipe::Bandit : (Policiers < Voleurs ? EHotPointEquipe::Police : EHotPointEquipe::Aucune);
}

void UHotPointPartie::DeciderRenforts()
{
	if (!EstServeur())
	{
		return;
	}
	// Dans l'ordre d'arrivée : on ne compte que les camps déjà décidés, comme à l'écran du choix (le 1er à 0 contre 0 n'a rien ;
	// le 2e qui va en face, 0 contre 1, l'a). Décidé une fois pour toute la partie : un rééquilibrage plus tard ne le retire pas.
	for (FJoueur& J : Joueurs)
	{
		APlayerState* PS = J.Etat.Get();
		if (!PS || J.bRenfortDecide)
		{
			continue;
		}
		const EHotPointEquipe Camp = GetCamp(PS);
		if (Camp != EHotPointEquipe::Bandit && Camp != EHotPointEquipe::Police)
		{
			continue;
		}
		// le « voleur » par défaut d'un joueur qui vient d'arriver n'est pas un choix (essai réseau « perte » : tous notés voleurs à l'arrivée)
		const AHotPointEtatJoueur* EJ = Cast<AHotPointEtatJoueur>(PS);
		if (!J.bCampFixe && !(EJ && EJ->EquipeChoisie()))
		{
			continue;
		}
		const FString Id = UHotPointDeconnexionPartie::Identite(PS);
		if (const bool* Deja = RenfortsDecides.Find(Id))
		{
			J.bRenfort = *Deja; // revenu à temps : il garde ce qui avait été décidé
		}
		else
		{
			int32 Siens = 0;
			int32 Autres = 0;
			for (const FJoueur& O : Joueurs)
			{
				if (&O == &J || !O.bRenfortDecide || !O.Etat.IsValid())
				{
					continue;
				}
				const EHotPointEquipe C = GetCamp(O.Etat.Get());
				Siens += C == Camp ? 1 : 0;
				Autres += (C == EHotPointEquipe::Bandit || C == EHotPointEquipe::Police) && C != Camp ? 1 : 0;
			}
			J.bRenfort = Siens < Autres && RenfortPct() > 0;
			RenfortsDecides.Add(Id, J.bRenfort);
			UE_LOG(LogHotPoint, Display, TEXT("Renfort : %s rejoint %s (%d contre %d humains)%s"), *PS->GetPlayerName(),
				Camp == EHotPointEquipe::Police ? TEXT("la police") : TEXT("les voleurs"), Siens, Autres,
				J.bRenfort ? *FString::Printf(TEXT(" : RENFORT, +%d %% d'XP et d'argent pour la partie"), RenfortPct()) : TEXT(""));
		}
		J.bRenfortDecide = true;
		if (AHotPointPartieJoueur* Canal = J.Canal.Get())
		{
			Canal->ServeurDefinirRenfort(J.bRenfort ? RenfortPct() : 0);
		}
	}
	if (AHotPointPartieEtat* E = GetEtat())
	{
		E->ServeurDefinirCampRenfort(GetCampRenfort());
	}
}

EHotPointEquipe UHotPointPartie::GetCamp(const APlayerState* Joueur) const
{
	if (const FJoueur* J = Trouver(Joueur); J && J->bCampFixe)
	{
		return J->Camp;
	}
	if (const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Joueur))
	{
		return E->GetEquipe();
	}
	return EHotPointEquipe::Aucune;
}

TArray<APlayerState*> UHotPointPartie::GetJoueurs() const
{
	TArray<APlayerState*> R;
	for (const FJoueur& J : Joueurs)
	{
		if (APlayerState* PS = J.Etat.Get())
		{
			R.Add(PS);
		}
	}
	return R;
}

AHotPointPartieJoueur* UHotPointPartie::GetCanal(const APlayerState* Joueur) const
{
	if (!EstServeur())
	{
		if (AHotPointPartieJoueur* C = CanalLocal.Get())
		{
			return C;
		}
		if (UWorld* Monde = GetWorld())
		{
			for (TActorIterator<AHotPointPartieJoueur> It(Monde); It; ++It)
			{
				return *It; // un client ne reçoit que le sien (bOnlyRelevantToOwner)
			}
		}
		return nullptr;
	}
	const FJoueur* J = Trouver(Joueur);
	return J ? J->Canal.Get() : nullptr;
}
