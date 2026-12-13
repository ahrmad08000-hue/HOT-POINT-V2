// L'état-major des forces IA : voir HotPointForces.h

#include "Police/HotPointForces.h"
#include "Police/HotPointMilitaireIA.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Police/HotPointAllure.h"
#include "Core/HotPointEtatJoueur.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Data/HotPointTableJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
#include "HotPoint.h"
#include "Algo/Reverse.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Net/UnrealNetwork.h"
#include "Stats/Stats.h"

namespace
{
	/** 0 : jamais ; 1 : oui, sauf pendant les essais automatiques des autres tâches (ils ne s'y attendent pas) ; 2 : toujours */
	TAutoConsoleVariable<int32> CVarForcesEtatMajor(
		TEXT("HotPoint.Forces"),
		1,
		TEXT("État-major des forces IA (SWAT, assaut 40:00, militaires 44:00) : 0 jamais, 1 oui sauf pendant les essais automatiques, 2 toujours"));

	bool ForcesEtatMajorPermises()
	{
		const int32 Valeur = CVarForcesEtatMajor.GetValueOnGameThread();
		return Valeur >= 2 || (Valeur == 1 && !GIsAutomationTesting);
	}

	/** HotPoint.Forces.AllerA 40:00 (ou 2400) : la partie passe à cette heure (serveur) ; pour l'essai du créateur */
	FAutoConsoleCommandWithWorldAndArgs CommandeForcesAllerA(
		TEXT("HotPoint.Forces.AllerA"),
		TEXT("Met la partie à cette heure (mm:ss ou secondes), sur le serveur : 35:00 alerte, 40:00 assaut des SWAT, 44:00 militaires, 45:00 fin"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arguments, UWorld* Monde)
		{
			UHotPointForces* Forces = UHotPointForces::Get(Monde);
			if (!Forces || Arguments.Num() == 0)
			{
				return;
			}
			FString Minutes;
			FString Secondes;
			float Heure = 0.f;
			if (Arguments[0].Split(TEXT(":"), &Minutes, &Secondes))
			{
				Heure = FCString::Atof(*Minutes) * 60.f + FCString::Atof(*Secondes);
			}
			else
			{
				Heure = FCString::Atof(*Arguments[0]);
			}
			Forces->ServeurCaler(Heure);
		}));

	const TCHAR* ForcesNomPhase(EHotPointPhaseForces Phase)
	{
		switch (Phase)
		{
		case EHotPointPhaseForces::Normale: return TEXT("normale");
		case EHotPointPhaseForces::Alerte: return TEXT("alerte (assaut annoncé)");
		case EHotPointPhaseForces::Assaut: return TEXT("assaut des SWAT");
		case EHotPointPhaseForces::Bouclage: return TEXT("bouclage par les militaires");
		case EHotPointPhaseForces::Fin: return TEXT("fin de la partie");
		default: return TEXT("?");
		}
	}
}

// ============================================================================================================
// L'état répliqué
// ============================================================================================================

AHotPointForcesEtat::AHotPointForcesEtat()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
}

float AHotPointForcesEtat::GetHeurePartieS() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return HeurePartieReferenceS;
	}
	const AGameStateBase* EtatJeu = Monde->GetGameState();
	const double Maintenant = EtatJeu ? EtatJeu->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
	return HeurePartieReferenceS + static_cast<float>(Maintenant - HeureServeurReferenceS);
}

void AHotPointForcesEtat::ServeurDefinir(EHotPointPhaseForces NouvellePhase, float HeurePartieS)
{
	if (!HasAuthority())
	{
		return;
	}
	Phase = NouvellePhase;
	HeurePartieReferenceS = HeurePartieS;
	const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	HeureServeurReferenceS = EtatJeu ? EtatJeu->GetServerWorldTimeSeconds() : (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0);
	ForceNetUpdate();
}

bool AHotPointForcesEtat::EstArrete(const APlayerState* EtatJoueur) const
{
	return EtatJoueur && Arretes.Contains(EtatJoueur);
}

void AHotPointForcesEtat::OnRep_Phase()
{
	if (UHotPointForces* Forces = UHotPointForces::Get(this))
	{
		Forces->DiffuserPhaseClient(Phase);
	}
}

void AHotPointForcesEtat::ServeurAjouterArrete(APlayerState* EtatJoueur)
{
	if (HasAuthority() && EtatJoueur)
	{
		Arretes.AddUnique(EtatJoueur);
		ForceNetUpdate();
	}
}

void AHotPointForcesEtat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointForcesEtat, Phase);
	DOREPLIFETIME(AHotPointForcesEtat, HeurePartieReferenceS);
	DOREPLIFETIME(AHotPointForcesEtat, HeureServeurReferenceS);
	DOREPLIFETIME(AHotPointForcesEtat, Arretes);
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointForces* UHotPointForces::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointForces>() : nullptr;
}

bool UHotPointForces::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointForces::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UHotPointPolice>();
}

TStatId UHotPointForces::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointForces, STATGROUP_Tickables);
}

bool UHotPointForces::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointForces::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	// les machines qui dessinent : toutes les pièces des tenues (et le corps, les cheveux, les barbes de TP1) en arrière-plan, pour
	// qu'un agent qui apparaît ne charge rien d'un coup (comme le préchargement des sons de S7) ; aussi pendant les essais des autres
	// tâches : leurs policiers IA (T07a) s'habillent aussi (essayé le 11/11 sans : T07a.Arrivee rouge, et la rafale de T05c inchangée)
	if (Monde.GetNetMode() != NM_DedicatedServer)
	{
		TArray<FSoftObjectPath> Chemins;
		for (const FHotPointLignePieceForce& Piece : HotPointForcesDonnees::ToutesLesPieces())
		{
			for (const FString* Chemin : { &Piece.maillage, &Piece.matiere })
			{
				if (!Chemin->IsEmpty())
				{
					Chemins.AddUnique(FSoftObjectPath(*Chemin));
				}
			}
		}
		for (const FHotPointLignePiece& Piece : HotPointPersonnages::ToutesLesPieces())
		{
			if (!Piece.maillage.IsEmpty())
			{
				Chemins.AddUnique(FSoftObjectPath(Piece.maillage));
			}
		}
		if (Chemins.Num() > 0)
		{
			Prechargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(Chemins, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority);
		}
	}
	if (Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	RechargerTables();
	DebutMondeS = Monde.GetTimeSeconds();
	FActorSpawnParameters Parametres;
	Parametres.ObjectFlags |= RF_Transient;
	Parametres.Name = TEXT("HotPointForcesEtat");
	Parametres.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
	Etat = Monde.SpawnActor<AHotPointForcesEtat>(Parametres);
	if (AHotPointForcesEtat* E = Etat.Get())
	{
		E->ServeurDefinir(EHotPointPhaseForces::Normale, 0.f);
	}
}

void UHotPointForces::RechargerTables()
{
	Lignes.Reset();
	for (const EHotPointForce Force : { EHotPointForce::Police, EHotPointForce::Swat, EHotPointForce::Militaire })
	{
		FHotPointLigneForce Ligne;
		if (HotPointForcesDonnees::TrouverForce(Force, Ligne))
		{
			Lignes.Add(Force, Ligne);
		}
		else
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Forces : ligne %s introuvable dans Data/PoliceForces.csv"), *HotPointForcesDonnees::NomForce(Force).ToString());
		}
	}
	bTablesChargees = true;
}

bool UHotPointForces::PrechargementFini() const
{
	return !Prechargement.IsValid() || Prechargement->HasLoadCompleted();
}

const FHotPointLigneForce& UHotPointForces::GetLigne(EHotPointForce Force) const
{
	static const FHotPointLigneForce Vide;
	const FHotPointLigneForce* Ligne = Lignes.Find(Force);
	return Ligne ? *Ligne : Vide;
}

// ---- L'horloge ----

AHotPointForcesEtat* UHotPointForces::GetEtat() const
{
	if (!Etat.IsValid() && GetWorld())
	{
		// chez un client : l'acteur répliqué, retrouvé une fois puis retenu (l'interface peut lire la phase à chaque image)
		for (TActorIterator<AHotPointForcesEtat> It(GetWorld()); It; ++It)
		{
			Etat = *It;
			break;
		}
	}
	return Etat.Get();
}

void UHotPointForces::DiffuserPhaseClient(EHotPointPhaseForces NouvellePhase)
{
	if (!EstServeur())
	{
		OnPhase.Broadcast(NouvellePhase);
	}
}

float UHotPointForces::GetHeurePartieS() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.f;
	}
	if (Monde->GetNetMode() == NM_Client)
	{
		const AHotPointForcesEtat* E = GetEtat();
		return E ? E->GetHeurePartieS() : 0.f;
	}
	return static_cast<float>(Monde->GetTimeSeconds() - DebutMondeS) + DecalageS;
}

void UHotPointForces::ServeurCaler(float HeurePartieS)
{
	const UWorld* Monde = GetWorld();
	if (!Monde || !EstServeur())
	{
		return;
	}
	DecalageS = HeurePartieS - static_cast<float>(Monde->GetTimeSeconds() - DebutMondeS);
	UE_LOG(LogHotPoint, Display, TEXT("Forces : la partie passe à %02d:%02d"), FMath::FloorToInt(HeurePartieS / 60.f), FMath::FloorToInt(FMath::Fmod(HeurePartieS, 60.f)));
	if (AHotPointForcesEtat* E = Etat.Get())
	{
		E->ServeurDefinir(Phase, HeurePartieS);
	}
	MettreAJourPhase();
}

EHotPointPhaseForces UHotPointForces::GetPhase() const
{
	if (EstServeur())
	{
		return Phase;
	}
	const AHotPointForcesEtat* E = GetEtat();
	return E ? E->GetPhase() : EHotPointPhaseForces::Normale;
}

void UHotPointForces::MettreAJourPhase()
{
	const float Heure = GetHeurePartieS();
	const FHotPointLigneForce& S = GetLigne(EHotPointForce::Swat);
	const FHotPointLigneForce& M = GetLigne(EHotPointForce::Militaire);
	EHotPointPhaseForces Nouvelle = EHotPointPhaseForces::Normale;
	if (S.entree_partie_s > 0.f && Heure >= S.entree_partie_s - S.annonce_s)
	{
		Nouvelle = EHotPointPhaseForces::Alerte;
	}
	if (S.entree_partie_s > 0.f && Heure >= S.entree_partie_s)
	{
		Nouvelle = EHotPointPhaseForces::Assaut;
	}
	if (M.entree_partie_s > 0.f && Heure >= M.entree_partie_s)
	{
		Nouvelle = EHotPointPhaseForces::Bouclage;
	}
	if (M.fin_partie_s > 0.f && Heure >= M.fin_partie_s)
	{
		Nouvelle = EHotPointPhaseForces::Fin;
	}
	if (Nouvelle != Phase)
	{
		PasserA(Nouvelle);
	}
}

void UHotPointForces::PasserA(EHotPointPhaseForces Nouvelle)
{
	const EHotPointPhaseForces Ancienne = Phase;
	Phase = Nouvelle;
	const float Heure = GetHeurePartieS();
	if (AHotPointForcesEtat* E = Etat.Get())
	{
		E->ServeurDefinir(Phase, Heure);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Forces : %02d:%02d, %s (avant : %s)"), FMath::FloorToInt(Heure / 60.f), FMath::FloorToInt(FMath::Fmod(Heure, 60.f)), ForcesNomPhase(Nouvelle), ForcesNomPhase(Ancienne));
	if (Nouvelle == EHotPointPhaseForces::Assaut || Nouvelle == EHotPointPhaseForces::Bouclage)
	{
		// la première vague part tout de suite (Payday 2 : l'assaut arrive en force)
		bVagueComplete = false;
		DepuisVagueS = 0.f;
		DepuisSwatS = 1.0e6f;
		DepuisRatissageS = 1.0e6f;
	}
	OnPhase.Broadcast(Nouvelle);
	if (Nouvelle == EHotPointPhaseForces::Fin)
	{
		// 45:00 : tout joueur encore libre est arrêté, son butin et son équipement emportés sont perdus (GAME_DESIGN §1) ; aussi
		// celui qui n'a plus de personnage (il a succombé, il attend) : par les états des joueurs humains
		TArray<APlayerState*> Humains;
		if (const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr)
		{
			for (APlayerState* PS : EtatJeu->PlayerArray)
			{
				if (PS && !PS->IsABot() && !PS->IsOnlyASpectator())
				{
					Humains.Add(PS);
				}
			}
		}
		for (APlayerState* PS : Humains)
		{
			ServeurArreterEtat(PS, nullptr);
		}
	}
}

// ---- Les joueurs ----

TArray<APawn*> UHotPointForces::JoueursLibres(bool bBanditsSeulement) const
{
	TArray<APawn*> Resultat;
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return Resultat;
	}
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pion = PC ? PC->GetPawn() : nullptr;
		const AHotPointEtatJoueur* EtatJoueur = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
		if (!Pion || !EtatJoueur || EstArreteParMilitaires(Pion))
		{
			continue;
		}
		if (bBanditsSeulement && EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
		{
			continue;
		}
		Resultat.Add(Pion);
	}
	return Resultat;
}

bool UHotPointForces::EstArreteParMilitaires(const AActor* Joueur) const
{
	// l'état du joueur : celui du personnage, de sa voiture, ou de son contrôleur (un personnage assis en voiture n'en a pas lui-même)
	const APlayerState* EtatJoueur = Cast<APlayerState>(Joueur);
	if (!EtatJoueur)
	{
		EtatJoueur = AHotPointEtatJoueur::De(Joueur);
	}
	const AHotPointForcesEtat* E = GetEtat();
	return E && E->EstArrete(EtatJoueur);
}

bool UHotPointForces::EstCibleDesMilitaires(const APawn* Pion) const
{
	if (!Pion || !Pion->IsPlayerControlled() || EstArreteParMilitaires(Pion))
	{
		return false;
	}
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Pion);
	if (!EtatJoueur)
	{
		return false;
	}
	const FHotPointLigneForce& M = GetLigne(EHotPointForce::Militaire);
	return EtatJoueur->GetEquipe() != EHotPointEquipe::Police || M.arrete_police != 0;
}

namespace
{
	/** Le personnage et la voiture d'un joueur : au volant, c'est la voiture que son contrôleur possède */
	void ForcesResoudre(APawn* Pion, AHotPointPersonnage*& PersoOut, AHotPointVoiture*& VoitureOut)
	{
		VoitureOut = Cast<AHotPointVoiture>(Pion);
		PersoOut = VoitureOut ? VoitureOut->GetConducteur() : Cast<AHotPointPersonnage>(Pion);
		if (!VoitureOut && PersoOut)
		{
			VoitureOut = PersoOut->GetVoiture();
		}
	}
}

bool UHotPointForces::PeutEtreArreteMaintenant(const APawn* Pion) const
{
	AHotPointPersonnage* Perso = nullptr;
	AHotPointVoiture* Voiture = nullptr;
	ForcesResoudre(const_cast<APawn*>(Pion), Perso, Voiture);
	if (Voiture)
	{
		// une voiture à l'arrêt (moins de 5 km/h, la règle de la voiture saisie, GAME_DESIGN §10) : on l'en sort ; une voiture qui roule échappe
		return Voiture->GetVelocity().Size() < 5.f / 3.6f * 100.f;
	}
	return Pion != nullptr;
}

bool UHotPointForces::ServeurArreterParMilitaires(APawn* Joueur, APawn* Militaire)
{
	return ServeurArreterEtat(AHotPointEtatJoueur::De(Joueur), Militaire);
}

bool UHotPointForces::ServeurArreterEtat(APlayerState* EtatJoueur, APawn* Militaire)
{
	AHotPointForcesEtat* E = GetEtat();
	if (!EstServeur() || !E || !EtatJoueur || E->EstArrete(EtatJoueur))
	{
		return false;
	}
	E->ServeurAjouterArrete(EtatJoueur);
	APlayerController* PC = Cast<APlayerController>(EtatJoueur->GetOwner());
	APawn* Joueur = PC ? PC->GetPawn() : nullptr;
	if (!Joueur)
	{
		Joueur = EtatJoueur->GetPawn();
	}
	if (!Joueur)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Forces : %s (sans personnage) arrêté par la fin de la partie"), *EtatJoueur->GetPlayerName());
		OnArreteParMilitaires.Broadcast(EtatJoueur, nullptr, Militaire);
		return true;
	}

	// hors de la partie : plus de dégât, plus de déplacement (ni à pied, ni en voiture) ; il peut encore regarder autour de lui
	AHotPointPersonnage* Perso = nullptr;
	AHotPointVoiture* Voiture = nullptr;
	ForcesResoudre(Joueur, Perso, Voiture);
	if (Voiture)
	{
		Voiture->DefinirMoteurCasse(true);
	}
	if (Perso)
	{
		if (UHotPointSante* Sante = Perso->GetComposantSante())
		{
			Sante->ServeurDefinirIntouchable(true);
		}
		if (!Voiture)
		{
			if (UCharacterMovementComponent* Mouvement = Perso->GetCharacterMovement())
			{
				Mouvement->StopMovementImmediately();
				Mouvement->DisableMovement();
			}
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("Forces : %s arrêté par %s : hors de la partie"), *Joueur->GetName(), Militaire ? *Militaire->GetName() : TEXT("la fin de la partie"));
	// les abonnés (sacs, arrestation) reçoivent le personnage encore tenu par le joueur
	OnArreteParMilitaires.Broadcast(EtatJoueur, Joueur, Militaire);
	// hors de la partie : le joueur lâche son personnage (qui reste là, immobile) et passe spectateur, à l'endroit où il était : il ne
	// marche, ne tire, ne frappe ni n'agit plus (comme le joueur « MIA » de Tarkov qui regarde la fin) ; même règle que le mode de jeu
	// pour un joueur qui doit regarder (AGameModeBase : StartSpectatingOnly, puis ClientGotoState)
	if (PC)
	{
		PC->UnPossess();
		PC->StartSpectatingOnly();
		PC->ClientGotoState(NAME_Spectating);
	}
	return true;
}

// ---- Les agents ----

TArray<AHotPointPolicierIA*> UHotPointForces::GetSwat() const
{
	TArray<AHotPointPolicierIA*> Liste;
	for (const TWeakObjectPtr<AHotPointPolicierIA>& P : Swat)
	{
		if (AHotPointPolicierIA* Agent = P.Get())
		{
			Liste.Add(Agent);
		}
	}
	return Liste;
}

TArray<AHotPointMilitaireIA*> UHotPointForces::GetMilitaires() const
{
	TArray<AHotPointMilitaireIA*> Liste;
	for (const TWeakObjectPtr<AHotPointMilitaireIA>& P : Militaires)
	{
		if (AHotPointMilitaireIA* Agent = P.Get())
		{
			Liste.Add(Agent);
		}
	}
	return Liste;
}

int32 UHotPointForces::SwatVoulus() const
{
	const FHotPointLigneForce& S = GetLigne(EHotPointForce::Swat);
	if (Phase == EHotPointPhaseForces::Assaut || Phase == EHotPointPhaseForces::Bouclage)
	{
		return S.par_joueur * JoueursLibres(true).Num();
	}
	if (Phase == EHotPointPhaseForces::Fin)
	{
		return 0;
	}
	// hors assaut : selon le palier de chaque recherché (GAME_DESIGN §3)
	int32 Voulus = 0;
	const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!EtatJeu)
	{
		return 0;
	}
	for (const APlayerState* PS : EtatJeu->PlayerArray)
	{
		const AHotPointEtatJoueur* EtatJoueur = Cast<AHotPointEtatJoueur>(PS);
		if (!EtatJoueur || !EtatJoueur->EstRecherche() || EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
		{
			continue;
		}
		const int32 Palier = EtatJoueur->GetPalier();
		Voulus += Palier >= 4 ? S.par_recherche_palier_4 : (Palier == 3 ? S.par_recherche_palier_3 : 0);
	}
	return Voulus;
}

int32 UHotPointForces::MilitairesVoulus() const
{
	if (Phase != EHotPointPhaseForces::Bouclage)
	{
		return 0;
	}
	return GetLigne(EHotPointForce::Militaire).par_joueur * JoueursLibres(false).Num();
}

AHotPointPolicierIA* UHotPointForces::FaireVenirSwat(const FVector& Centre, float RayonCm)
{
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	if (!Police)
	{
		return nullptr;
	}
	const FHotPointLigneForce& S = GetLigne(EHotPointForce::Swat);
	TArray<FVector> Bandits;
	for (const APawn* Pion : JoueursLibres(true))
	{
		Bandits.Add(Pion->GetActorLocation());
	}
	const FVector Pieds = Police->ChoisirLieu(Centre, S.apparition_min_m, S.apparition_max_m, S.apparition_loin_m, Bandits);
	const FVector Vers = Centre - Pieds;
	AHotPointPolicierIA* Agent = Police->CreerAgent(Pieds, Vers.IsNearlyZero() ? 0.f : static_cast<float>(Vers.Rotation().Yaw), EHotPointForce::Swat);
	if (Agent)
	{
		// hors des places de police, mais connu du central : jauge de repérage du voleur, scènes de crime (S4), retraits
		Police->InscrireHorsQuota(Agent);
		Agent->DefinirZone(Centre, RayonCm);
		Swat.Add(Agent);
		UE_LOG(LogHotPoint, Display, TEXT("Forces : SWAT '%s' arrivé à %.0f m de sa zone (%d / %d, %s)"), *Agent->GetName(), FVector::Dist2D(Pieds, Centre) / 100.f,
			NbSwat(), SwatVoulus(), ForcesNomPhase(Phase));
	}
	return Agent;
}

void UHotPointForces::RetirerSwat(int32 Nombre)
{
	// les derniers arrivés d'abord, et ceux qui ne voient personne avant ceux qui repèrent quelqu'un
	TArray<AHotPointPolicierIA*> Candidats = GetSwat();
	Algo::Reverse(Candidats);
	Candidats.StableSort([](const AHotPointPolicierIA& A, const AHotPointPolicierIA& B)
	{
		const bool bA = A.GetEtat() == EHotPointEtatPolicier::Reperage || A.GetEtat() == EHotPointEtatPolicier::Vu;
		const bool bB = B.GetEtat() == EHotPointEtatPolicier::Reperage || B.GetEtat() == EHotPointEtatPolicier::Vu;
		return !bA && bB;
	});
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	for (int32 I = 0; I < Nombre && I < Candidats.Num(); ++I)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Forces : SWAT '%s' repart (piste perdue)"), *Candidats[I]->GetName());
		Swat.Remove(Candidats[I]);
		if (Police)
		{
			Police->RetirerPolicier(Candidats[I]);
		}
		else
		{
			Candidats[I]->Retirer();
		}
	}
}

void UHotPointForces::AvancerSwat(float DeltaS)
{
	const FHotPointLigneForce& S = GetLigne(EHotPointForce::Swat);
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	if (!Police)
	{
		return;
	}
	const bool bAssaut = Phase == EHotPointPhaseForces::Assaut || Phase == EHotPointPhaseForces::Bouclage;

	// les zones : celles des recherchés aux paliers 3 et 4 (données par la piste au central) ; pendant l'assaut, un ratissage autour de
	// chaque voleur (sa position à 100 m près, revue toutes les 30 s : le SWAT fouille le quartier, il ne voit pas à travers les murs)
	struct FZone { FVector Centre; float RayonCm; };
	TArray<FZone> Zones;
	if (bAssaut)
	{
		DepuisRatissageS += DeltaS;
		const bool bRevoir = DepuisRatissageS >= 30.f;
		if (bRevoir)
		{
			DepuisRatissageS = 0.f;
			Ratissage.Reset();
		}
		for (APawn* Pion : JoueursLibres(true))
		{
			FVector* Centre = Ratissage.Find(Pion);
			if (!Centre)
			{
				const FVector2D Ecart = FMath::RandPointInCircle(10000.f);
				Centre = &Ratissage.Add(Pion, Pion->GetActorLocation() + FVector(Ecart.X, Ecart.Y, 0.f));
			}
			Zones.Add({ *Centre, 15000.f });
		}
	}
	else
	{
		const AGameStateBase* EtatJeu = GetWorld() ? GetWorld()->GetGameState() : nullptr;
		if (EtatJeu)
		{
			for (const APlayerState* PS : EtatJeu->PlayerArray)
			{
				const AHotPointEtatJoueur* EtatJoueur = Cast<AHotPointEtatJoueur>(PS);
				FVector Centre;
				float Rayon = 0.f;
				if (EtatJoueur && EtatJoueur->EstRecherche() && EtatJoueur->GetPalier() >= 3 && EtatJoueur->GetEquipe() != EHotPointEquipe::Police
					&& Police->DerniereZone(EtatJoueur, Centre, Rayon))
				{
					Zones.Add({ Centre, Rayon });
				}
			}
		}
	}

	TArray<AHotPointPolicierIA*> Agents = GetSwat();
	if (Zones.Num() > 0)
	{
		for (int32 I = 0; I < Agents.Num(); ++I)
		{
			const FZone& Zone = Zones[I % Zones.Num()];
			Agents[I]->DefinirZone(Zone.Centre, Zone.RayonCm);
		}
	}

	const int32 Nb = Agents.Num();
	const int32 Plafond = bAssaut ? S.max_assaut : S.max;
	const int32 Voulus = FMath::Min(SwatVoulus(), Plafond);

	// les arrivées : un à la fois ; pendant l'assaut, par vagues (une vague complète, les pertes attendent la suivante)
	DepuisSwatS += DeltaS;
	DepuisVagueS += DeltaS;
	if (bAssaut && bVagueComplete && Nb < Voulus && DepuisVagueS >= S.renfort_s)
	{
		bVagueComplete = false;
		UE_LOG(LogHotPoint, Display, TEXT("Forces : nouvelle vague de SWAT (%d en place, %d voulus)"), Nb, Voulus);
	}
	const bool bPeutArriver = !bAssaut || !bVagueComplete;
	if (Nb < Voulus && Zones.Num() > 0 && bPeutArriver && DepuisSwatS >= S.apparition_intervalle_s)
	{
		const FZone Zone = Zones[ProchainJoueur++ % Zones.Num()];
		DepuisSwatS = 0.f; // même si l'apparition échoue : un nouvel essai au prochain intervalle, pas à chaque image
		if (FaireVenirSwat(Zone.Centre, Zone.RayonCm) && bAssaut && Nb + 1 >= Voulus)
		{
			bVagueComplete = true;
			DepuisVagueS = 0.f;
		}
	}

	// les départs : 90 s après la perte de la piste (ou la fin des voleurs à ratisser)
	if (Nb > Voulus)
	{
		ExcedentSwatS += DeltaS;
		if (ExcedentSwatS >= (RetraitSwatPourTestS >= 0.f ? RetraitSwatPourTestS : S.retrait_s))
		{
			RetirerSwat(Nb - Voulus);
			ExcedentSwatS = 0.f;
		}
	}
	else
	{
		ExcedentSwatS = 0.f;
	}
}

AHotPointMilitaireIA* UHotPointForces::ServeurFaireVenirMilitaire(APawn* Joueur)
{
	UWorld* Monde = GetWorld();
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	if (!Monde || !Police || !Joueur)
	{
		return nullptr;
	}
	const FHotPointLigneForce& M = GetLigne(EHotPointForce::Militaire);
	TArray<FVector> Joueurs;
	for (const APawn* Pion : JoueursLibres(false))
	{
		Joueurs.Add(Pion->GetActorLocation());
	}
	const FVector Centre = Joueur->GetActorLocation();
	const FVector Pieds = Police->ChoisirLieu(Centre, M.apparition_min_m, M.apparition_max_m, M.apparition_loin_m, Joueurs);
	const FVector Vers = Centre - Pieds;
	FHotPointLigneJoueur LigneJoueur;
	const float DemiHauteur = HotPointTableJoueur::Trouver(LigneJoueur) ? LigneJoueur.demi_hauteur_capsule_cm : 90.f;
	const FTransform Ou(FRotator(0.f, Vers.IsNearlyZero() ? 0.f : static_cast<float>(Vers.Rotation().Yaw), 0.f), Pieds + FVector(0.f, 0.f, DemiHauteur + 5.f));

	AHotPointPersonnage* Perso = Monde->SpawnActorDeferred<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Perso)
	{
		return nullptr;
	}
	Perso->AIControllerClass = AHotPointMilitaireIA::StaticClass();
	Perso->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	Perso->bUseControllerRotationYaw = false;
	Perso->GetCharacterMovement()->bOrientRotationToMovement = true;
	Perso->GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	Perso->FinishSpawning(Ou);
	AHotPointMilitaireIA* Agent = Cast<AHotPointMilitaireIA>(Perso->GetController());
	if (!Agent)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Forces : le militaire '%s' n'a pas reçu de contrôleur"), *Perso->GetName());
		Perso->Destroy();
		return nullptr;
	}
	Agent->DefinirLigne(M);
	Agent->DefinirCible(Joueur);
	Police->Habiller(Perso, EHotPointForce::Militaire);
	// armés (fusil d'assaut ou mitrailleuse, S8) mais ils ne tirent pas : ils arrêtent (GAME_DESIGN §1)
	UHotPointPolice::Equiper(Perso, Police->ArmePour(EHotPointForce::Militaire));
	Militaires.Add(Agent);
	UE_LOG(LogHotPoint, Display, TEXT("Forces : militaire '%s' arrivé à %.0f m de %s (%d / %d)"), *Agent->GetName(), FVector::Dist2D(Pieds, Centre) / 100.f,
		*Joueur->GetName(), NbMilitaires(), MilitairesVoulus());
	return Agent;
}

void UHotPointForces::AvancerMilitaires(float DeltaS)
{
	const FHotPointLigneForce& M = GetLigne(EHotPointForce::Militaire);
	const int32 Voulus = FMath::Min(MilitairesVoulus(), M.max);
	const int32 Nb = NbMilitaires();
	DepuisMilitaireS += DeltaS;
	if (Nb < Voulus && DepuisMilitaireS >= M.apparition_intervalle_s)
	{
		// les joueurs libres à tour de rôle : chacun reçoit les siens
		const TArray<APawn*> Joueurs = JoueursLibres(false);
		if (Joueurs.Num() > 0)
		{
			DepuisMilitaireS = 0.f; // même si l'apparition échoue
			ServeurFaireVenirMilitaire(Joueurs[ProchainJoueur++ % Joueurs.Num()]);
		}
	}
}

int32 UHotPointForces::NbPoursuivants(const APawn* Joueur) const
{
	int32 Nb = 0;
	for (const AHotPointMilitaireIA* M : GetMilitaires())
	{
		Nb += M->GetCible() == Joueur ? 1 : 0;
	}
	return Nb;
}

void UHotPointForces::RetirerTous()
{
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	for (AHotPointPolicierIA* Agent : GetSwat())
	{
		if (Police)
		{
			Police->RetirerPolicier(Agent);
		}
		else
		{
			Agent->Retirer();
		}
	}
	for (AHotPointMilitaireIA* Agent : GetMilitaires())
	{
		Agent->Retirer();
	}
	Swat.Reset();
	Militaires.Reset();
}

// ---- Le temps ----

void UHotPointForces::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (EstServeur() && ForcesEtatMajorPermises())
	{
		Avancer(DeltaTime);
	}
}

void UHotPointForces::Avancer(float DeltaS)
{
	if (!EstServeur())
	{
		return;
	}
	if (!bTablesChargees)
	{
		RechargerTables();
	}
	Swat.RemoveAll([](const TWeakObjectPtr<AHotPointPolicierIA>& P) { return !P.IsValid(); });
	Militaires.RemoveAll([](const TWeakObjectPtr<AHotPointMilitaireIA>& P) { return !P.IsValid(); });
	MettreAJourPhase();
	AvancerSwat(DeltaS);
	AvancerMilitaires(DeltaS);
}
