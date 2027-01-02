// Le lobby : voir HotPointLobby.h

#include "Salon/HotPointLobby.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Partie/HotPointPresencePartie.h"
#include "Planque/HotPointPlanque.h"

#include "Carriere/HotPointCarriere.h"
#include "Containers/Ticker.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "UI/HotPointLanceur.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"
#include "Salon/HotPointBoutique.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointArmesMains.h"

namespace HotPointLobbyPrive
{
	// Essai à 2 joueurs (Tools/joueur/essai_lobby.ps1) : le serveur joue lui-même ce que deux sondes ne peuvent pas faire
	TAutoConsoleVariable<int32> CVarArmesOuvertes(TEXT("HotPoint.Lobby.ArmesOuvertes"), 0,
		TEXT("T11 : 1 = toutes les armes du camp sont prêtées au lobby, sans achat ni niveau (essai du créateur) ; 0 = il faut les acheter"));
	TAutoConsoleVariable<int32> CVarEssai(TEXT("HotPoint.Lobby.Essai"), 0,
		TEXT("Essai du lobby (serveur) : 1 = argent et niveau 12 à l'arrivée ; 25 s après le départ, le 1er voleur sort par l'extraction ; 45 s : fin de partie"));

	TOptional<bool> Force;

	bool CarteDeLaPartie(const UWorld* Monde)
	{
		TArray<FString> Cartes;
		HotPointPartieDonnees::ReglageTexte(TEXT("cartes_auto")).ParseIntoArray(Cartes, TEXT("|"));
		const FString Ici = UWorld::RemovePIEPrefix(Monde->GetMapName());
		return Cartes.ContainsByPredicate([&Ici](const FString& C) { return C.TrimStartAndEnd().Equals(Ici, ESearchCase::IgnoreCase); });
	}

	int32 NiveauPolice()
	{
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(TEXT("Data/Progression.csv"), Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			if (HotPointUI::Chaine(L, TEXT("Name")) == TEXT("niveau_deblocage_police"))
			{
				return FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("valeur"), 12.f));
			}
		}
		return 12;
	}
}

// ============================================================================================================
// Les acteurs répliqués
// ============================================================================================================

AHotPointLobbyEtat::AHotPointLobbyEtat()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(4.f);
}

void AHotPointLobbyEtat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointLobbyEtat, Membres);
	DOREPLIFETIME(AHotPointLobbyEtat, DepartA);
	DOREPLIFETIME(AHotPointLobbyEtat, bEntreeOuverte);
}

AHotPointLobbyJoueur::AHotPointLobbyJoueur()
{
	bReplicates = true;
	bAlwaysRelevant = false;
	bOnlyRelevantToOwner = true;
	SetNetUpdateFrequency(10.f);
}

void AHotPointLobbyJoueur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointLobbyJoueur, EtatJoueur);
	DOREPLIFETIME(AHotPointLobbyJoueur, bAuLobby);
	DOREPLIFETIME(AHotPointLobbyJoueur, bPeutRevenir);
	DOREPLIFETIME(AHotPointLobbyJoueur, Message);
	DOREPLIFETIME(AHotPointLobbyJoueur, bMessageBon);
	DOREPLIFETIME(AHotPointLobbyJoueur, NumeroMessage);
	DOREPLIFETIME(AHotPointLobbyJoueur, InvitePar);
	DOREPLIFETIME(AHotPointLobbyJoueur, Bilan);
}

AHotPointLobbyJoueur* AHotPointLobbyJoueur::Local(const UWorld* Monde)
{
	const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return nullptr;
	}
	for (TActorIterator<AHotPointLobbyJoueur> It(Monde); It; ++It)
	{
		if (It->GetOwner() == PC)
		{
			return *It;
		}
	}
	return nullptr;
}

void AHotPointLobbyJoueur::ClientRetourQG_Implementation()
{
	if (UHotPointLanceur* L = UHotPointLanceur::De(GetWorld())) { L->RetourApresElimination(); }
}

void AHotPointLobbyJoueur::ServerEntrer_Implementation(bool bPolice, const FHotPointApparence& Apparence, const FHotPointChoixSalon& Equipement)
{
	const double T = FPlatformTime::Seconds();
	if (T - FenetreDemandesS > 1.0) { FenetreDemandesS = T; DemandesDansFenetre = 0; }
	if (++DemandesDansFenetre > 20 || !bAuLobby || !EtatJoueur || GetNetMode() != NM_DedicatedServer) { return; }
	UHotPointLobby* L = UHotPointLobby::Get(this);
	UHotPointApparenceEtat* Corps = UHotPointApparenceEtat::De(EtatJoueur);
	UHotPointSalon* S = UHotPointSalon::De(EtatJoueur);
	const UHotPointPresencePartie* Presence = UHotPointPresencePartie::Get(this);
	if (!L || !Corps || !S || !Presence) { return; }
	FString Motif;
	const EHotPointEquipe Camp = bPolice ? EHotPointEquipe::Police : EHotPointEquipe::Bandit;
	if (Presence->PeutArriver(Camp, &Motif)
		&& L->ServeurDemander(EtatJoueur, EHotPointDemandeLobby::Camp, NAME_None, bPolice ? 2 : 1, nullptr).IsEmpty()
		&& Corps->ServeurAppliquer(Apparence, Motif) && S->ServeurChoisir(Equipement, &Motif))
	{
		L->ServeurDemander(EtatJoueur, EHotPointDemandeLobby::Pret, NAME_None, 1, nullptr);
	}
	else if (!Motif.IsEmpty())
	{
		Message = Motif;
		bMessageBon = false;
		++NumeroMessage;
		ForceNetUpdate();
	}
}

void AHotPointLobbyJoueur::ServerDemander_Implementation(EHotPointDemandeLobby Quoi, FName Article, int32 Nombre, APlayerState* Joueur)
{
	const double T = FPlatformTime::Seconds();
	if (T - FenetreDemandesS > 1.0) { FenetreDemandesS = T; DemandesDansFenetre = 0; }
	if (++DemandesDansFenetre > 20) { return; }
	if (UHotPointLobby* L = UHotPointLobby::Get(this))
	{
		L->ServeurDemander(EtatJoueur, Quoi, Article, Nombre, Joueur);
	}
}

// ============================================================================================================
// Le service
// ============================================================================================================

UHotPointLobby* UHotPointLobby::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointLobby>() : nullptr;
}

bool UHotPointLobby::Actif(const UWorld* Monde)
{
	if (!Monde || !Monde->IsGameWorld() || Monde->GetNetMode() == NM_Client)
	{
		return false;
	}
	if (HotPointLobbyPrive::Force.IsSet())
	{
		return HotPointLobbyPrive::Force.GetValue();
	}
	static const bool bVoulu = !FParse::Param(FCommandLine::Get(), TEXT("SansLobby")) && !GIsAutomationTesting
		&& (FParse::Param(FCommandLine::Get(), TEXT("Lobby")) || IsRunningDedicatedServer() || UHotPointLanceur::TitreVoulu());
	return bVoulu && HotPointPartieDonnees::ReglesActives() && HotPointLobbyPrive::CarteDeLaPartie(Monde);
}

void UHotPointLobby::ForcerActif(TOptional<bool> Valeur)
{
	HotPointLobbyPrive::Force = Valeur;
}

bool UHotPointLobby::Retient(const AController* Qui)
{
	const APlayerController* PC = Cast<APlayerController>(Qui);
	const UWorld* Monde = PC ? PC->GetWorld() : nullptr;
	if (!PC || !PC->PlayerState || !Actif(Monde))
	{
		return false;
	}
	const UHotPointLobby* L = Get(PC);
	const FHotPointLobbyRegles::FMembre* M = L ? L->Regles.Membre(PC->PlayerState->GetPlayerId()) : nullptr;
	return !M || !M->bEnVille;
}

bool UHotPointLobby::ArmeTenable(FName Objet)
{
	// T11 : une arme se vend et s'équipe dès que le joueur neuf sait la tenir (sa ligne dans Data/Armes_Mains.csv)
	return HotPointArmesMains::Trouver(Objet) != nullptr;
}

void UHotPointLobby::EssaiCanal(APlayerState* Qui, bool bOuvrir)
{
	if (!GIsAutomationTesting || !Qui || !Qui->HasAuthority()) { return; }
	const int32 Id = Qui->GetPlayerId();
	if (bOuvrir && !Etat)
	{
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		Etat = GetWorld()->SpawnActor<AHotPointLobbyEtat>(P);
		P.Owner = Controleur(Qui);
		AHotPointLobbyJoueur* Canal = GetWorld()->SpawnActor<AHotPointLobbyJoueur>(P);
		Canal->EtatJoueur = Qui;
		Joueurs.Add(Id, Qui);
		Canaux.Add(Id, Canal);
	}
	else if (!bOuvrir && Etat)
	{
		if (AHotPointLobbyJoueur* Canal = Canaux.FindRef(Id).Get()) { Canal->Destroy(); }
		Canaux.Remove(Id);
		Joueurs.Remove(Id);
		Etat->Destroy();
		Etat = nullptr;
	}
}

bool UHotPointLobby::EstPretee(const FHotPointArticle& Article)
{
	return HotPointLobbyPrive::CVarArmesOuvertes.GetValueOnGameThread() != 0 && Article.Categorie == EHotPointCategorieArticle::Arme && !Article.bKit && ArmeTenable(Article.Objet);
}

bool UHotPointLobby::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

TStatId UHotPointLobby::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointLobby, STATGROUP_Tickables);
}

void UHotPointLobby::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!Actif(&Monde))
	{
		return;
	}
	Regles.NiveauPolice = HotPointLobbyPrive::NiveauPolice();
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	Etat = Monde.SpawnActor<AHotPointLobbyEtat>(P);
	if (UHotPointPartie* Partie = UHotPointPartie::Get(&Monde))
	{
		HMoment = Partie->OnMoment.AddUObject(this, &UHotPointLobby::SurMoment);
	}
	if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(&Monde))
	{
		HFeuilles = X->OnFeuilles.AddUObject(this, &UHotPointLobby::SurFeuilles);
	}
	if (UHotPointExtractionPartie* E = UHotPointExtractionPartie::Get(&Monde))
	{
		HParti = E->OnParti.AddUObject(this, &UHotPointLobby::SurParti);
		// l'équipe du lobby devient le groupe de la ville (entrée commune, clés, extraction)
		UHotPointExtractionPartie::Crochets().Groupe = [](const APlayerState* J) -> int32
		{
			const UHotPointLobby* L = UHotPointLobby::Get(J);
			const int32 N = L ? L->EquipeDe(J) : 0;
			return N > 0 ? N : (J ? -FMath::Abs(static_cast<int32>(J->GetUniqueID())) : 0);
		};
	}
	UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : ouvert (la partie attend un lancement)"));
}

void UHotPointLobby::Deinitialize()
{
	if (Etat)
	{
		UHotPointExtractionPartie::Crochets().Groupe = nullptr;
	}
	if (UHotPointPartie* Partie = UHotPointPartie::Get(this)) { Partie->OnMoment.Remove(HMoment); }
	if (UHotPointProgressionPartie* X = UHotPointProgressionPartie::Get(this)) { X->OnFeuilles.Remove(HFeuilles); }
	if (UHotPointExtractionPartie* E = UHotPointExtractionPartie::Get(this)) { E->OnParti.Remove(HParti); }
	Super::Deinitialize();
}

AHotPointLobbyEtat* UHotPointLobby::GetEtat() const
{
	if (Etat)
	{
		return Etat;
	}
	for (TActorIterator<AHotPointLobbyEtat> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

AHotPointLobbyJoueur* UHotPointLobby::GetCanal(const APlayerState* Qui) const
{
	const TWeakObjectPtr<AHotPointLobbyJoueur>* C = Qui ? Canaux.Find(Qui->GetPlayerId()) : nullptr;
	return C ? C->Get() : nullptr;
}

int32 UHotPointLobby::EquipeDe(const APlayerState* Qui) const
{
	const FHotPointLobbyRegles::FMembre* M = Qui ? Regles.Membre(Qui->GetPlayerId()) : nullptr;
	return M ? M->Equipe : 0;
}

APlayerState* UHotPointLobby::Joueur(int32 Id) const
{
	const TWeakObjectPtr<APlayerState>* J = Joueurs.Find(Id);
	return J ? J->Get() : nullptr;
}

APlayerController* UHotPointLobby::Controleur(const APlayerState* Qui) const
{
	return Qui ? Cast<APlayerController>(Qui->GetOwner()) : nullptr;
}

void UHotPointLobby::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Etat)
	{
		return; // éteint, ou chez un client
	}
	Attente += DeltaTime;
	if (Attente < 0.2f)
	{
		return;
	}
	const float Dt = Attente;
	Attente = 0.f;
	Suivre();
	Compter(Dt);
	if (HotPointLobbyPrive::CVarEssai.GetValueOnGameThread() == 1)
	{
		Essayer(Dt);
	}
	if (BilansA >= 0.0 && GetWorld()->GetTimeSeconds() >= BilansA)
	{
		BilansA = -1.0;
		FaireBilans();
	}
	Publier();
}

/** Arrivées, départs, fin de partie de chacun */
void UHotPointLobby::Suivre()
{
	UWorld* Monde = GetWorld();
	const AGameStateBase* Jeu = Monde->GetGameState();
	UHotPointSalons* Salons = UHotPointSalons::Get(this);
	UHotPointPartie* Partie = UHotPointPartie::Get(this);
	UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	if (!Jeu || !Salons || !Partie)
	{
		return;
	}
	TSet<int32> Presents;
	const TArray<TObjectPtr<APlayerState>> Liste = Jeu->PlayerArray; // copie : RestartPlayer peut la changer
	for (APlayerState* PS : Liste)
	{
		APlayerController* PC = Controleur(PS);
		if (!PS || PS->IsABot() || PS->IsInactive() || !PC)
		{
			continue;
		}
		const int32 Id = PS->GetPlayerId();
		Presents.Add(Id);
		if (FHotPointLobbyRegles::FMembre* Deja = Regles.Membre(Id))
		{
			// son niveau a pu monter depuis son arrivée : la police s'ouvre sans quitter le lobby
			if (const UHotPointSalon* Sien = UHotPointSalon::De(PS)) { Deja->NiveauVoleur = FMath::Max(Deja->NiveauVoleur, Sien->GetNiveau(false)); }
			continue;
		}
		UHotPointSalon* Salon = Salons->Assurer(PS);
		if (!Salon)
		{
			continue;
		}
		const FString Cle = UHotPointDeconnexionPartie::Identite(PS);
		UGameInstance* Instance = Monde->GetGameInstance();
		UHotPointLobbyMemoire* Memoire = Instance ? Instance->GetSubsystem<UHotPointLobbyMemoire>() : nullptr;
		const UHotPointLobbyMemoire::FSouvenir* S = Memoire ? Memoire->Souvenirs.Find(Cle) : nullptr;
		// T22 : une Légende repartie du niveau 1 garde sa carrière de policier ouverte
		const UHotPointCarriere* Carriere = UHotPointCarriere::De(PS);
		const int32 Ouvre = Carriere && Carriere->PoliceGardee() ? FMath::Max(Salon->GetNiveau(false), Regles.NiveauPolice) : Salon->GetNiveau(false);
		Regles.Arriver(Id, Cle, Ouvre, S ? &S->Groupe : nullptr);
		Joueurs.Add(Id, PS);
		FActorSpawnParameters P;
		P.Owner = PC;
		P.ObjectFlags |= RF_Transient;
		AHotPointLobbyJoueur* Canal = Monde->SpawnActor<AHotPointLobbyJoueur>(P);
		Canal->EtatJoueur = PS;
		Canal->Bilan = S ? S->Bilan : FHotPointBilanLobby();
		Canaux.Add(Id, Canal);
		AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(PS);
		// un absent revenu à temps (120 s) : sa place l'attend en ville, il n'a rien à refaire
		const UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this);
		if (D && D->TrouverAbsent(Cle) && Partie->EstJouee())
		{
			Regles.Membre(Id)->bEnVille = true;
			Canal->bAuLobby = false;
			Partie->ServeurInscrire(PC);
			if (E)
			{
				E->ServeurDefinirEquipe(Partie->GetCamp(PS));
			}
			if (AGameModeBase* Mode = Monde->GetAuthGameMode())
			{
				Mode->RestartPlayer(PC);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : %s revient directement en ville"), *PS->GetPlayerName());
			continue;
		}
		if (HotPointLobbyPrive::CVarEssai.GetValueOnGameThread() == 1 && !S)
		{
			Salon->ServeurProfilNeuf();
			Salon->ServeurDefinirNiveau(false, 12);
			Salon->ServeurDefinirNiveau(true, 10);
			Salon->ServeurDonnerArgent(5000, 5000);
			Regles.Membre(Id)->NiveauVoleur = 12;
		}
		if (E)
		{
			E->ServeurDefinirEquipe(Regles.GroupeDe(Id)->Camp);
		}
		Salon->ServeurAlignerCamp();
		Salon->ServeurReprendreDernier();
		UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : %s arrive (%s, niveau %d, %d $ sales, %d $ propres)"), *PS->GetPlayerName(),
			Salon->EstPolicier() ? TEXT("police") : TEXT("voleur"), Salon->GetNiveau(Salon->EstPolicier()), Salon->GetArgentSale(), Salon->GetArgentPropre());
	}
	TArray<int32> Tous;
	for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
	{
		Tous.Add(M.Id);
	}
	for (const int32 Id : Tous)
	{
		AHotPointLobbyJoueur* C = Canaux.FindRef(Id).Get();
		if (!Presents.Contains(Id))
		{
			if (C)
			{
				C->Destroy();
			}
			Canaux.Remove(Id);
			Joueurs.Remove(Id);
			RetourA.Remove(Id);
			Regles.Partir(Id);
			continue;
		}
		// en ville : sa partie est-elle finie ?
		APlayerState* PS = Joueur(Id);
		const FHotPointLobbyRegles::FMembre* M = Regles.Membre(Id);
		if (M->bEnVille && PS && C && Vies)
		{
			const EHotPointEtatVie Vie = Vies->GetEtat(PS);
			const bool bFini = Partie->GetMoment() == EHotPointMomentPartie::Bilan || (Partie->EstJouee()
				&& (Vie == EHotPointEtatVie::Elimine || Vie == EHotPointEtatVie::Parti || Vie == EHotPointEtatVie::HorsPartie
					|| Vie == EHotPointEtatVie::AttenteReanimation));
			if (C->bPeutRevenir != bFini)
			{
				C->bPeutRevenir = bFini;
				C->ForceNetUpdate();
			}
			if (Partie->EstJouee() && Vie == EHotPointEtatVie::Elimine && Partie->GetCamp(PS) == EHotPointEquipe::Bandit)
			{
				Elimines.Add(UHotPointDeconnexionPartie::Identite(PS));
				Revenir(PS);
				if (Monde->GetNetMode() == NM_DedicatedServer) { C->ClientRetourQG(); }
				continue;
			}
			const double* Auto = RetourA.Find(Id);
			if (Auto && Monde->GetTimeSeconds() >= *Auto)
			{
				Revenir(PS);
			}
		}
	}
}

/** Le compte à rebours du départ, et la fin anticipée quand il n'y a plus personne en ville */
void UHotPointLobby::Compter(float DeltaS)
{
	UHotPointPartie* Partie = UHotPointPartie::Get(this);
	if (!Partie)
	{
		return;
	}
	const EHotPointMomentPartie Moment = Partie->GetMoment();
	const bool bAttente = Moment == EHotPointMomentPartie::Attente || (Moment == EHotPointMomentPartie::Fermee && GetWorld()->WorldType != EWorldType::Game);
	const bool bEnCours = Moment == EHotPointMomentPartie::MiseEnPlace || Partie->EstJouee();
	const int32 EnVille = Regles.NbEnVille(EHotPointEquipe::Bandit) + Regles.NbEnVille(EHotPointEquipe::Police);
	const bool bOuverte = bAttente || (bEnCours && EnVille > 0 && Partie->GetHeurePartieS() < HotPointPartieDonnees::Reglage(TEXT("arrivee_fin_s"), 2940.f));
	Etat->bEntreeOuverte = bOuverte;

	// plus personne en ville, aucune place gardée : la partie finit, une autre s'ouvre (un joueur seul n'attend pas 30 min)
	const UHotPointDeconnexionPartie* D = UHotPointDeconnexionPartie::Get(this);
	const bool bAbsents = D && (D->NbAbsents(EHotPointEquipe::Bandit) + D->NbAbsents(EHotPointEquipe::Police)) > 0;
	if (bQuelquunEstParti && EnVille == 0 && !bAbsents)
	{
		if (Partie->EstJouee())
		{
			Partie->ServeurFinirTot(0.f);
		}
		else if (Moment == EHotPointMomentPartie::Bilan && BilansA < 0.0)
		{
			Partie->ServeurAllerA(HotPointPartieDonnees::Debut(EHotPointMomentPartie::Fermee));
			return;
		}
	}

	const int32 Prets = Regles.NbPrets();
	if (Prets == 0 || !bOuverte)
	{
		CompteS = -1.f;
		Etat->DepartA = 0.0;
		return;
	}
	const bool bTous = Prets >= Regles.NbAuLobby();
	const float Limite = bEnCours ? 0.f
		: (bTous ? HotPointBoutique::Reglage(TEXT("lobby_tous_prets_s"), 5.f) : HotPointBoutique::Reglage(TEXT("lobby_attente_s"), 60.f));
	const bool bNouveau = CompteS < 0.f || CompteS - DeltaS > Limite;
	CompteS = bNouveau ? Limite : CompteS - DeltaS;
	if (bNouveau)
	{
		// une seule heure de départ envoyée : chaque machine fait le compte à rebours elle-même
		Etat->DepartA = GetWorld()->GetGameState()->GetServerWorldTimeSeconds() + Limite;
		Etat->ForceNetUpdate();
	}
	if (CompteS <= 0.f)
	{
		CompteS = -1.f;
		Etat->DepartA = 0.0;
		Partir();
	}
}

void UHotPointLobby::Partir()
{
	UHotPointPartie* Partie = UHotPointPartie::Get(this);
	AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
	if (!Partie || !Mode)
	{
		return;
	}
	const UHotPointDeconnexionPartie* Absents = UHotPointDeconnexionPartie::Get(this);
	const auto Capacite = [Absents](EHotPointEquipe Camp, const TCHAR* Cle, float Defaut)
	{
		const int32 Reservees = Absents ? Absents->NbAbsents(Camp) : 0;
		return FMath::Max(0, FMath::RoundToInt(HotPointPartieDonnees::Reglage(Cle, Defaut)) - Reservees);
	};
	const TArray<int32> Partis = Regles.FairePartir(Capacite(EHotPointEquipe::Bandit, TEXT("places_voleurs"), 10.f),
		Capacite(EHotPointEquipe::Police, TEXT("places_forces"), 5.f));
	if (Partis.Num() == 0)
	{
		return;
	}
	bQuelquunEstParti = true;
	// 1. inscrits et rangés dans leur camp : le départ de la partie donne leurs vies à tous
	for (const int32 Id : Partis)
	{
		APlayerState* PS = Joueur(Id);
		APlayerController* PC = Controleur(PS);
		UHotPointSalon* Salon = UHotPointSalon::De(PS);
		const EHotPointEquipe Camp = Regles.GroupeDe(Id)->Camp;
		Sortis.Remove(Id);
		RetourA.Remove(Id);
		if (AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(PS))
		{
			E->ServeurDefinirEquipe(Camp);
		}
		if (Salon && !Salon->ServeurLancer())
		{
			Salon->ServeurChoisir(FHotPointChoixSalon()); // ce qui n'est plus possédé ne bloque pas le départ
			Salon->ServeurLancer();
		}
		Partie->ServeurInscrire(PC);
		Partie->ServeurDefinirCamp(PS, Camp);
		UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : %s part en ville, equipe %d, %s"), *PS->GetPlayerName(), EquipeDe(PS),
			Camp == EHotPointEquipe::Police ? TEXT("police") : TEXT("voleur"));
	}
	if (Partie->GetMoment() == EHotPointMomentPartie::Attente || Partie->GetMoment() == EHotPointMomentPartie::Fermee)
	{
		Partie->ServeurDemarrer();
	}
	// 2. leur personnage naît : il reçoit son équipement et sa voiture (UHotPointSalons)
	for (const int32 Id : Partis)
	{
		APlayerState* PS = Joueur(Id);
		if (AHotPointLobbyJoueur* C = GetCanal(PS))
		{
			C->bAuLobby = false;
			C->bPeutRevenir = false;
			C->InvitePar.Reset();
			C->Bilan = FHotPointBilanLobby();
			C->ForceNetUpdate();
		}
		if (APlayerController* PC = Controleur(PS); PC && !PC->GetPawn())
		{
			Mode->RestartPlayer(PC);
		}
	}
}

void UHotPointLobby::Revenir(APlayerState* PS)
{
	UHotPointPartie* Partie = UHotPointPartie::Get(this);
	UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	const int32 Id = PS ? PS->GetPlayerId() : 0;
	const FHotPointLobbyRegles::FMembre* M = Regles.Membre(Id);
	if (!M || !M->bEnVille || !Partie)
	{
		return;
	}
	UHotPointSalon* Salon = UHotPointSalon::De(PS);
	APlayerController* PC = Controleur(PS);
	APawn* Pion = PC ? PC->GetPawn() : nullptr;
	if (Vies && Partie->EstJouee() && Vies->GetEtat(PS) == EHotPointEtatVie::AttenteReanimation)
	{
		Vies->ServeurSignalerHorsPartie(PS); // il renonce à être réanimé
	}
	if (Salon)
	{
		Salon->ServeurPerdreEquipement(Pion); // sans effet s'il est sorti par l'extraction (déjà rendu)
	}
	Regles.Revenir(Id, Partie->GetMoment() != EHotPointMomentPartie::Attente);
	RetourA.Remove(Id);
	if (Pion)
	{
		PC->UnPossess();
		Pion->Destroy();
	}
	if (AHotPointLobbyJoueur* C = GetCanal(PS))
	{
		C->bAuLobby = true;
		C->bPeutRevenir = false;
		C->ForceNetUpdate();
	}
	if (Salon)
	{
		Salon->ServeurReprendreDernier();
	}
	UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : %s revient au lobby"), *PS->GetPlayerName());
}

void UHotPointLobby::SurParti(APlayerState* Voleur, int32 Point)
{
	const int32 Id = Voleur ? Voleur->GetPlayerId() : 0;
	if (!Regles.Membre(Id))
	{
		return;
	}
	Sortis.Add(Id);
	if (UHotPointSalon* Salon = UHotPointSalon::De(Voleur))
	{
		Salon->ServeurRendreEquipement(Voleur->GetPawn());
	}
	RetourA.Add(Id, GetWorld()->GetTimeSeconds() + HotPointBoutique::Reglage(TEXT("lobby_retour_auto_s"), 8.f));
}

void UHotPointLobby::SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau)
{
	if (Nouveau == EHotPointMomentPartie::MiseEnPlace)
	{
		Elimines.Reset();
		XpRecue.Reset();
		Sortis.Reset();
	}
	else if (Nouveau == EHotPointMomentPartie::Bilan)
	{
		// les feuilles d'XP et le compteur finissent leur travail au même moment : les bilans du lobby juste après
		BilansA = GetWorld()->GetTimeSeconds() + 1.0;
	}
	else if (Nouveau == EHotPointMomentPartie::Fermee)
	{
		if (BilansA >= 0.0)
		{
			BilansA = -1.0;
			FaireBilans();
		}
		TArray<int32> EnVille;
		for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
		{
			if (M.bEnVille) { EnVille.Add(M.Id); }
		}
		for (const int32 Id : EnVille)
		{
			Revenir(Joueur(Id));
		}
		for (FHotPointLobbyRegles::FMembre& M : Regles.Membres)
		{
			M.bAttendFin = false;
			Retenir(M.Id);
		}
		bQuelquunEstParti = false;
	}
}

void UHotPointLobby::SurFeuilles(const TArray<FHotPointXpPartie>& Feuilles)
{
	for (const FHotPointXpPartie& F : Feuilles)
	{
		if (F.Joueur)
		{
			XpRecue.Add(F.Joueur->GetPlayerId(), FIntVector(F.XpTotale, F.NiveauAvant, F.NiveauApres));
		}
	}
}

void UHotPointLobby::FaireBilans()
{
	const UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this);
	for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
	{
		APlayerState* PS = Joueur(M.Id);
		UHotPointSalon* Salon = UHotPointSalon::De(PS);
		AHotPointLobbyJoueur* C = GetCanal(PS);
		if (!Salon || !C || M.Equipe == 0)
		{
			continue;
		}
		Salon->ServeurPerdreEquipement(PS->GetPawn());
		FHotPointBilanLobby B;
		B.Numero = FMath::RandRange(1, MAX_int32 - 1);
		B.Issue = Salon->EstPolicier() ? EHotPointIssueLobby::Service : (Sortis.Contains(M.Id) ? EHotPointIssueLobby::Sorti : EHotPointIssueLobby::Perdu);
		if (const FIntVector* X = XpRecue.Find(M.Id))
		{
			B.Xp = X->X;
			B.NiveauAvant = X->Y;
			B.NiveauApres = X->Z;
		}
		if (K)
		{
			if (const FHotPointLigneBilan* L = K->GetBilan().Lignes.FindByPredicate([PS](const FHotPointLigneBilan& A) { return A.Joueur == PS; }))
			{
				B.Dollars = FMath::Max(L->DollarsGagnes, L->Dollars);
			}
		}
		if (const UHotPointPlanque* Planque = UHotPointPlanque::De(PS))
		{
			// T15 : ce qui est vraiment arrivé dans sa poche, et ce que la partie a changé chez lui
			B.Nouvelles = Planque->GetNouvelles();
		}
		if (XpRecue.Contains(M.Id))
		{
			B.Dollars = Salon->GetGainNet();
			B.Facture = Salon->GetFacture();
		}
		B.Rendus = Salon->GetRendus();
		B.Perdus = Salon->GetPerdus();
		C->Bilan = B;
		C->ForceNetUpdate();
		UE_LOG(LogHotPoint, Warning, TEXT("LOBBY BILAN : %s : issue %d, +%d $, +%d XP, niveau %d -> %d, %d article(s) rendus, %d perdus"), *PS->GetPlayerName(),
			static_cast<int32>(B.Issue), B.Dollars, B.Xp, B.NiveauAvant, B.NiveauApres, B.Rendus.Num(), B.Perdus.Num());
		Retenir(M.Id);
	}
}

void UHotPointLobby::Retenir(int32 Id)
{
	UGameInstance* Instance = GetWorld()->GetGameInstance();
	UHotPointLobbyMemoire* Memoire = Instance ? Instance->GetSubsystem<UHotPointLobbyMemoire>() : nullptr;
	const FHotPointLobbyRegles::FMembre* M = Regles.Membre(Id);
	const FHotPointLobbyRegles::FGroupe* G = Regles.GroupeDe(Id);
	if (Memoire && M && G)
	{
		UHotPointLobbyMemoire::FSouvenir& S = Memoire->Souvenirs.FindOrAdd(M->Cle);
		S.Groupe = *G;
		if (const AHotPointLobbyJoueur* C = Canaux.FindRef(Id).Get())
		{
			S.Bilan = C->Bilan;
		}
	}
}

FString UHotPointLobby::ServeurDemander(APlayerState* Qui, EHotPointDemandeLobby Quoi, FName Article, int32 Nombre, APlayerState* Autre)
{
	const int32 Id = Qui ? Qui->GetPlayerId() : 0;
	const FHotPointLobbyRegles::FMembre* M = Regles.Membre(Id);
	AHotPointLobbyJoueur* Canal = GetCanal(Qui);
	UHotPointSalon* Salon = UHotPointSalon::De(Qui);
	if (!Etat || !M || !Canal || !Salon)
	{
		return TEXT("pas de lobby");
	}
	if (Quoi == EHotPointDemandeLobby::RetourLobby)
	{
		if (!M->bEnVille || !Canal->bPeutRevenir)
		{
			return TEXT("ta partie n'est pas finie");
		}
		Revenir(Qui);
		return FString();
	}
	if (M->bEnVille)
	{
		return TEXT("tu es en ville");
	}
	FString Refus, Dit;
	const FHotPointArticle* A = HotPointBoutique::Trouver(Article);
	const bool bPasTenue = A && A->Categorie == EHotPointCategorieArticle::Arme && !ArmeTenable(A->Objet);
	switch (Quoi)
	{
	case EHotPointDemandeLobby::Camp:
		Refus = Regles.DefinirCamp(Id, Nombre == 2 ? EHotPointEquipe::Police : EHotPointEquipe::Bandit);
		break;
	case EHotPointDemandeLobby::Taille: Refus = Regles.DefinirTaille(Id, Nombre); break;
	case EHotPointDemandeLobby::Completer: Refus = Regles.DefinirCompleter(Id, Nombre != 0); break;
	case EHotPointDemandeLobby::Inviter:
		Refus = Regles.Inviter(Id, Autre ? Autre->GetPlayerId() : 0);
		Dit = Refus.IsEmpty() ? FString::Printf(TEXT("invitation envoyée à %s"), *Autre->GetPlayerName()) : FString();
		break;
	case EHotPointDemandeLobby::Repondre: Refus = Regles.Repondre(Id, Nombre != 0); break;
	case EHotPointDemandeLobby::QuitterGroupe: Refus = Regles.QuitterGroupe(Id); break;
	case EHotPointDemandeLobby::Pret:
		if (!GIsAutomationTesting && Nombre != 0 && GetWorld()->GetNetMode() != NM_DedicatedServer && GetWorld()->WorldType == EWorldType::Game)
		{
			Refus = TEXT("Multijoueur uniquement. Aucun serveur en ligne.");
		}
		else if (Nombre != 0 && Elimines.Contains(UHotPointDeconnexionPartie::Identite(Qui)))
		{
			Refus = TEXT("Éliminé dans cette ville. Choisis une autre partie.");
		}
		else if (M->bAttendFin && Nombre != 0)
		{
			Refus = TEXT("ta partie se termine : la suivante s'ouvre juste après");
		}
		else if (Nombre != 0 && !Salon->ServeurChoisir(FHotPointChoixSalon(Salon->GetChoix()), &Dit))
		{
			Refus = Dit; // son choix ne tient plus (voiture abîmée…)
		}
		else
		{
			Refus = Regles.DefinirPret(Id, Nombre != 0);
			Dit = Nombre != 0 ? TEXT("prêt") : TEXT("plus prêt");
		}
		break;
	case EHotPointDemandeLobby::Acheter:
		if (bPasTenue) { Refus = TEXT("cette arme arrive bientôt : elle ne se vend pas encore"); }
		else if (!Salon->ServeurAcheter(Article, &Dit)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::Equiper:
		if (bPasTenue && Nombre > 0) { Refus = TEXT("cette arme arrive bientôt"); }
		else if (!Salon->ServeurEquiper(Article, FMath::Clamp(Nombre, -1, 1), &Dit)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::PocheSure:
		if (!Salon->ServeurDefinirPocheSure(Article, &Dit)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::RemettreEnEtat:
		if (!Salon->ServeurRemettreEnEtat(Article, &Dit)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::AcheterExpress:
		if (!A || A->Categorie != EHotPointCategorieArticle::Voiture) { Refus = TEXT("la livraison immédiate, c'est pour une voiture"); }
		else if (!Salon->ServeurAcheter(Article, &Dit, true)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::Monter:
	case EHotPointDemandeLobby::Demonter:
	{
		FString Arme, Mod;
		if (!Article.ToString().Split(TEXT("|"), &Arme, &Mod)) { Refus = TEXT("demande illisible"); }
		else if (!(Quoi == EHotPointDemandeLobby::Monter ? Salon->ServeurMonter(FName(*Arme), FName(*Mod), &Dit) : Salon->ServeurDemonter(FName(*Arme), FName(*Mod), &Dit))) { Refus = Dit; }
		break;
	}
	case EHotPointDemandeLobby::Revendre:
		if (!Salon->ServeurRevendre(Article, &Dit)) { Refus = Dit; }
		break;
	case EHotPointDemandeLobby::Assurer:
		if (!Salon->ServeurAssurer(Article, Nombre != 0, &Dit)) { Refus = Dit; }
		break;
	default:
		return TEXT("demande inconnue");
	}
	// changer d'équipement retire « prêt » : on ne part pas avec autre chose que ce qu'on voit
	if (Refus.IsEmpty() && (Quoi == EHotPointDemandeLobby::Equiper || Quoi == EHotPointDemandeLobby::PocheSure || Quoi == EHotPointDemandeLobby::Revendre))
	{
		Regles.DefinirPret(Id, false);
	}
	// le camp du groupe devient celui de chacun (leur équipement préparé change avec)
	if (Refus.IsEmpty() && (Quoi == EHotPointDemandeLobby::Camp || Quoi == EHotPointDemandeLobby::Repondre))
	{
		for (const int32 J : Regles.DuGroupe(Regles.Membre(Id)->Groupe))
		{
			if (AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(Joueur(J)); E && !Regles.Membre(J)->bEnVille)
			{
				E->ServeurDefinirEquipe(Regles.GroupeDe(J)->Camp);
				if (UHotPointSalon* S = UHotPointSalon::De(E))
				{
					S->ServeurAlignerCamp();
				}
			}
		}
	}
	Canal->Message = Refus.IsEmpty() ? Dit : Refus;
	Canal->bMessageBon = Refus.IsEmpty();
	++Canal->NumeroMessage;
	Canal->ForceNetUpdate();
	Qui->ForceNetUpdate(); // argent et réserve : l'état du joueur ne part sinon qu'une fois par seconde
	UE_LOG(LogHotPoint, Display, TEXT("LOBBY DEMANDE : %s : %d %s %d : %s"), *Qui->GetPlayerName(), static_cast<int32>(Quoi), *Article.ToString(), Nombre,
		Refus.IsEmpty() ? TEXT("fait") : *FString::Printf(TEXT("REFUSE (%s)"), *Refus));
	Publier();
	return Refus;
}

/** Le déroulé de l'essai à 2 joueurs (HotPoint.Lobby.Essai 1) */
void UHotPointLobby::Essayer(float DeltaS)
{
	UHotPointPartie* Partie = UHotPointPartie::Get(this);
	UHotPointViesPartie* Vies = UHotPointViesPartie::Get(this);
	if (!bQuelquunEstParti || !Partie || !Partie->EstJouee() || !Vies)
	{
		EssaiS = 0.f;
		return;
	}
	const float Avant = EssaiS;
	EssaiS += DeltaS;
	auto Passe = [&](float T) { return Avant < T && EssaiS >= T; };
	if (Passe(6.f) || Passe(24.f))
	{
		for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
		{
			const APlayerState* PS = Joueur(M.Id);
			const UHotPointSalon* Salon = UHotPointSalon::De(PS);
			const APawn* Pion = PS ? PS->GetPawn() : nullptr;
			if (M.bEnVille && Salon)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("LOBBY ESSAI : %s en ville, equipe %d : %s, pion %s, voiture %s a %.0f m"), *PS->GetPlayerName(), M.Equipe, *Salon->DecrireSurLui(Pion), *GetNameSafe(Pion),
					*Salon->GetChoix().Voiture.ToString(), Salon->DistanceVoiture(Pion));
			}
		}
	}
	if (Passe(25.f))
	{
		for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
		{
			APlayerState* PS = Joueur(M.Id);
			if (M.bEnVille && PS && Partie->GetCamp(PS) == EHotPointEquipe::Bandit && Vies->ServeurSignalerParti(PS))
			{
				if (UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(this)) { K->ServeurAjouterExtraction(PS, 2000); }
				UE_LOG(LogHotPoint, Warning, TEXT("LOBBY ESSAI : %s sort par l'extraction"), *PS->GetPlayerName());
				UHotPointExtractionPartie::Get(this)->OnParti.Broadcast(PS, 0);
				break;
			}
		}
	}
	if (Passe(45.f))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("LOBBY ESSAI : fin de partie"));
		Partie->ServeurFinirTot(0.f);
	}
}

void UHotPointLobby::Publier()
{
	TArray<FHotPointLobbyMembre> Liste;
	for (const FHotPointLobbyRegles::FMembre& M : Regles.Membres)
	{
		APlayerState* PS = Joueur(M.Id);
		const FHotPointLobbyRegles::FGroupe* G = Regles.Groupe(M.Groupe);
		const UHotPointSalon* Salon = UHotPointSalon::De(PS);
		if (!PS || !G)
		{
			continue;
		}
		FHotPointLobbyMembre& L = Liste.AddDefaulted_GetRef();
		L.Joueur = PS;
		L.Nom = PS->GetPlayerName();
		L.Camp = G->Camp;
		L.Groupe = G->Id;
		L.Taille = static_cast<uint8>(G->Taille);
		L.Niveau = Salon ? static_cast<uint8>(FMath::Clamp(Salon->GetNiveau(G->Camp == EHotPointEquipe::Police), 1, 255)) : 1;
		L.bCompleter = G->bCompleter;
		L.bChef = Regles.EstChef(M.Id);
		L.bPret = M.bPret;
		L.bEnVille = M.bEnVille;
		L.bAttendFin = M.bAttendFin;
		if (AHotPointLobbyJoueur* C = GetCanal(PS))
		{
			const FHotPointLobbyRegles::FInvitation* I = Regles.InvitationDe(M.Id);
			const APlayerState* De = I ? Joueur(I->De) : nullptr;
			const FString Nom = De ? De->GetPlayerName() : FString();
			if (C->InvitePar != Nom)
			{
				C->InvitePar = Nom;
				C->ForceNetUpdate();
			}
		}
	}
	if (Etat && !(Etat->Membres == Liste))
	{
		Etat->Membres = Liste;
		Etat->ForceNetUpdate();
	}
}

// ============================================================================================================
// Commande d'essai : HotPoint.Lobby.Demander <quoi> [article, nombre ou nom du joueur]
// ============================================================================================================

namespace
{
	FAutoConsoleCommandWithWorldAndArgs CmdLobby(TEXT("HotPoint.Lobby.Demander"),
		TEXT("Demande du joueur local au lobby : camp 1|2, taille 1-4, completer 0|1, inviter NOM, repondre 0|1, quitter, pret 0|1, acheter|express|revendre|assurer|prendre|poser|poche|reparer ARTICLE, retour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const FString Mot = Args.Num() > 0 ? Args[0].ToLower() : FString();
			const FString Suite = Args.Num() > 1 ? Args[1] : FString();
			static const TMap<FString, EHotPointDemandeLobby> Mots = {
				{ TEXT("camp"), EHotPointDemandeLobby::Camp }, { TEXT("taille"), EHotPointDemandeLobby::Taille }, { TEXT("completer"), EHotPointDemandeLobby::Completer },
				{ TEXT("inviter"), EHotPointDemandeLobby::Inviter }, { TEXT("repondre"), EHotPointDemandeLobby::Repondre }, { TEXT("quitter"), EHotPointDemandeLobby::QuitterGroupe },
				{ TEXT("pret"), EHotPointDemandeLobby::Pret }, { TEXT("acheter"), EHotPointDemandeLobby::Acheter }, { TEXT("prendre"), EHotPointDemandeLobby::Equiper },
				{ TEXT("poser"), EHotPointDemandeLobby::Equiper }, { TEXT("poche"), EHotPointDemandeLobby::PocheSure }, { TEXT("reparer"), EHotPointDemandeLobby::RemettreEnEtat },
				{ TEXT("express"), EHotPointDemandeLobby::AcheterExpress }, { TEXT("revendre"), EHotPointDemandeLobby::Revendre }, { TEXT("assurer"), EHotPointDemandeLobby::Assurer },
				{ TEXT("retour"), EHotPointDemandeLobby::RetourLobby } };
			const EHotPointDemandeLobby* Quoi = Mots.Find(Mot);
			if (!Quoi)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : demande inconnue « %s »"), *Mot);
				return;
			}
			const int32 Nombre = Mot == TEXT("prendre") || Mot == TEXT("assurer") ? 1 : (Mot == TEXT("poser") ? -1 : FCString::Atoi(*Suite));
			const EHotPointDemandeLobby Demande = *Quoi;
			TWeakObjectPtr<UWorld> Faible(Monde);
			// au tic suivant : une commande lancée par un script tourne sous une garde où le moteur joue tout appel serveur en local
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Faible, Demande, Suite, Nombre](float)
			{
				AHotPointLobbyJoueur* C = AHotPointLobbyJoueur::Local(Faible.Get());
				if (!C)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("LOBBY : pas de canal pour le joueur local"));
					return false;
				}
				APlayerState* Autre = nullptr;
				const UHotPointLobby* L = UHotPointLobby::Get(C);
				const AHotPointLobbyEtat* E = L ? L->GetEtat() : nullptr;
				if (E && Demande == EHotPointDemandeLobby::Inviter)
				{
					for (const FHotPointLobbyMembre& M : E->Membres)
					{
						// sans nom : le premier autre joueur
						if (M.Joueur && M.Joueur != C->EtatJoueur && (Suite.IsEmpty() || M.Nom == Suite)) { Autre = M.Joueur; break; }
					}
				}
				C->ServerDemander(Demande, FName(*Suite), Nombre, Autre);
				return false;
			}));
		}));
}
