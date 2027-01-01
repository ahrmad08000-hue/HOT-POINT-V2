// Essais en partie de la sous-session S11 « animations-civils » (fiche TASKS/TM2-circulation-pietons.md, partie S11).
// Carte /Game/Maps/L_Quartier_Proto (sauf .Ville), mode de jeu du prototype (remis après) ; invité à 50 ms par sens et 1 % de pertes,
// comme les bancs T05a, T06a, T06s, T08a (aides reprises de Sac/Tests/HotPointT06sReseauTest.cpp l.60-530).
// Sans écran, rien n'est dessiné : les gestes sont forcés (UHotPointCivilGestes::bJouerHorsVuePourEssais).
//   HotPoint.TM2.Reseau       : civils posés vus chez l'invité (type, corps, étiquette, pas de cerveau chez lui) ; activité : même geste
//                               au même instant chez tous ; marche cadencée sur la vitesse ; coup de feu entendu ; menace d'un
//                               bandit (mains levées, il donne à 6 s, fuit 3 s après l'arme baissée) ; menace d'un policier (jamais
//                               donner) ; touché (à terre, relevé, fuite) ; tué (poupée de chiffon chez tous) ; vol arraché (la
//                               victime fuit) ; vol en douce (personne ne bouge) ; bousculé ; pas de côté devant une voiture ;
//                               client au comptoir (S13 prévenu) ; serveur de terrasse qui salue
//   HotPoint.TM2.ServeurDedie : mêmes gestes avec un serveur dédié ; le serveur ne joue aucun geste (il lit seulement leur durée, une fois)
//   HotPoint.TM2.Tricheur     : aucune demande serveur sur les classes des civils ; ce que l'invité écrit chez lui ne compte pas ;
//                               couteau ou arme à 12 m : pas de mains levées
//   HotPoint.TM2.Rattrapage   : l'invité loin (hors de portée réseau) pendant qu'un civil commence un geste : en s'approchant, il le
//                               reçoit et le joue au bon endroit de la suite (comme un joueur qui arrive en cours de partie)
//   HotPoint.TM2.Charge14     : 14 joueurs (l'invité, l'hôte, 12 simulés) : la foule se remplit sans dépasser 60 ; coût au serveur par
//                               image et octets reçus par l'invité, dans le budget
//   HotPoint.TM2.Ville        : la ville neuve : trottoirs, bancs et abribus chargés ; des civils apparaissent autour du joueur, sur
//                               les trottoirs, hors de sa vue ; coût par image

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilGestes.h"
#include "PNJ/HotPointCivilIA.h"
#include "PNJ/HotPointFoule.h"
#include "PNJ/HotPointPnjTables.h"
#include "Police/HotPointPolice.h"
#include "Prison/HotPointBlessure.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"
#include "Components/CapsuleComponent.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointHorloge.h"
#include "Sac/HotPointSac.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Distributeurs/HotPointDistributeur.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"

namespace HotPointTM2Reseau
{
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	static const TCHAR* CarteVille = TEXT("/Game/VilleNeuve/L_VilleNeuve");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 90.0;
	/** Le temps qu'un changement arrive chez l'invité (50 ms par sens, pertes) */
	static constexpr double DelaiReseauS = 1.5;
	/** La dalle du quartier gris (même place que le banc T06s) */
	static const FVector Base(22000.f, -1000.f, 2.f);
	/** Le comptoir d'essai : 15 m derrière l'invité (plus de 12 m : un client n'apparaît pas sous le nez d'un joueur) */
	static const FVector Comptoir(-1500.f, 0.f, 0.f);
	/** Budgets (fiche, S11) : coût des civils au serveur par image ; octets en plus reçus par un client à cause des civils */
	static constexpr double BudgetMsParImage = 1.5;
	static constexpr double BudgetOctetsParSeconde = 10000.0;
	/** Temps d'image en plus avec la foule complète (60 civils, 14 joueurs), les trois mondes de l'essai compris [ms] */
	static constexpr double BudgetImageMs = 8.0;
	/** Écart toléré entre la position d'un geste chez l'invité et celle que donne l'heure du serveur [s] */
	static constexpr double ToleranceSynchroS = 0.4;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("TM2 réseau %s"), *Texte);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsReel);
bool FHotPointTM2TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointTM2Reseau::ImagesParSeconde);
	}
	UHotPointCivilGestes::bJouerHorsVuePourEssais = true;
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsLibre);
bool FHotPointTM2TempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	UHotPointCivilGestes::bJouerHorsVuePourEssais = false;
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTM2RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTM2RemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

// ============================================================================================================
// Le banc
// ============================================================================================================

class FHotPointTM2Essai
{
public:
	FAutomationTestBase* Test = nullptr;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeC;
	TWeakObjectPtr<AHotPointPersonnage> Hote;    // nul avec un serveur dédié
	TWeakObjectPtr<AHotPointPersonnage> InviteS;
	TWeakObjectPtr<AHotPointPersonnage> InviteC;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	bool bVille = false;

	// l'étape en cours
	TArray<TWeakObjectPtr<AHotPointCivil>> Civils;
	TArray<TWeakObjectPtr<APawn>> Fictifs;
	TWeakObjectPtr<ADefaultPawn> Voiture;
	int32 Cedes = 0;
	int32 Tues = 0;
	int32 Clients = 0;
	TWeakObjectPtr<AActor> DernierCede;
	double T0 = -1.0;
	int32 Compte = 0;
	double CoutDebut = 0.0;
	uint64 ImagesDebut = 0;
	int64 OctetsDebut = 0;
	double OctetsRepos = 0.0;
	/** Temps d'une image au repos (sans civil) [ms], et à la mesure : le début de la mesure (temps réel, coût chez l'invité) */
	double ImageRepos = 0.0;
	double ReelDebut = 0.0;
	double CoutClientDebut = 0.0;
	// appels aboutis et crimes vus sur le canal (chaleur, piste)
	int32 Appels = 0;
	FName DerniereSource;
	TArray<FName> Actes;
	int32 TirsCivils = 0;
	float SanteDebut = 0.f;
	int32 CodesDebut = 0;
	TWeakObjectPtr<AActor> Machine;
	bool bFait = false;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C() const { return MondeC.Get(); }
	UHotPointFoule* Foule() const { return UHotPointFoule::Get(S()); }
	/** Combien de codes de carte l'invité connaît (T06d D8) */
	int32 Codes() const
	{
		const UHotPointDistributeurs* D = UHotPointDistributeurs::Get(S());
		return D && InviteS.IsValid() ? D->CodesConnus(InviteS.Get()) : 0;
	}
	int32 NombreActes(FName Acte) const
	{
		int32 N = 0;
		for (const FName& A : Actes)
		{
			N += A == Acte ? 1 : 0;
		}
		return N;
	}
	/** Le sol sous l'invité (où Poser compte ses décalages) */
	FVector Sol() const { return InviteS.IsValid() ? InviteS->GetActorLocation() - FVector(0.f, 0.f, 90.f) : HotPointTM2Reseau::Base; }
	void Attendre(AHotPointCivil* Civil) const
	{
		if (AHotPointCivilIA* Cerveau = Civil ? Cast<AHotPointCivilIA>(Civil->GetController()) : nullptr)
		{
			Cerveau->CommencerActivite(TEXT("ATTENTE"), 120.f);
		}
	}

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointTM2Reseau::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	/** La copie chez l'invité d'un civil du serveur (même type, au plus près) */
	AHotPointCivil* CopieC(const AHotPointCivil* Serveur, double Tolerance = 150.0) const
	{
		if (!Serveur || !C())
		{
			return nullptr;
		}
		AHotPointCivil* Meilleur = nullptr;
		double MeilleureDistance = Tolerance;
		for (TActorIterator<AHotPointCivil> It(C()); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Serveur->GetActorLocation());
			if (D < MeilleureDistance && It->GetTypeCivil() == Serveur->GetTypeCivil())
			{
				Meilleur = *It;
				MeilleureDistance = D;
			}
		}
		return Meilleur;
	}

	AHotPointCivilIA* IA(const AHotPointCivil* Civil) const
	{
		return Civil ? Cast<AHotPointCivilIA>(Civil->GetController()) : nullptr;
	}

	AHotPointCivil* Poser(FName Type, const FVector& Decalage, float LacetDeg, EHotPointRoleCivil Role = EHotPointRoleCivil::Passant)
	{
		const FVector Pied = (InviteS.IsValid() ? InviteS->GetActorLocation() - FVector(0.f, 0.f, 90.f) : HotPointTM2Reseau::Base) + Decalage;
		AHotPointCivil* Nouveau = Foule() ? Foule()->FaireApparaitre(Type, Role, Pied, LacetDeg) : nullptr;
		if (Nouveau)
		{
			Civils.Add(Nouveau);
		}
		return Nouveau;
	}

	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, float LacetDeg) const
	{
		if (!Pion)
		{
			return;
		}
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, 95.f), FRotator(0.f, LacetDeg, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(FRotator(0.f, LacetDeg, 0.f));
		}
	}

	/** L'invité vise un point (chez lui et au serveur : la visée du serveur vient de ses envois) */
	void Viser(const FVector& Point) const
	{
		for (AHotPointPersonnage* Pion : { InviteS.Get(), InviteC.Get() })
		{
			if (Pion && Pion->GetController())
			{
				Pion->GetController()->SetControlRotation((Point - Pion->GetPawnViewLocation()).Rotation());
			}
		}
	}

	void Camp(AHotPointPersonnage* Pion, EHotPointEquipe Equipe) const
	{
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Pion))
		{
			E->ServeurDefinirEquipe(Equipe);
		}
	}

	void ToutRetirer()
	{
		if (UHotPointFoule* F = Foule())
		{
			for (AHotPointCivil* Civil : F->Civils())
			{
				F->Retirer(Civil);
			}
		}
		Civils.Reset();
		if (Voiture.IsValid())
		{
			Voiture->Destroy();
		}
	}

	double HeureServeur() const
	{
		const AGameStateBase* Etat = S() ? S()->GetGameState() : nullptr;
		return Etat ? Etat->GetServerWorldTimeSeconds() : 0.0;
	}

	int64 OctetsRecus() const
	{
		UNetDriver* Pilote = C() ? C()->GetNetDriver() : nullptr;
		return (Pilote && Pilote->ServerConnection) ? Pilote->ServerConnection->InTotalBytes : 0;
	}

	/** Le geste joué chez l'invité par la copie d'un civil (ligne de Gestes.csv) */
	FString GesteC(const AHotPointCivil* Serveur) const
	{
		const AHotPointCivil* Copie = CopieC(Serveur);
		const UHotPointCivilGestes* G = Copie ? Copie->GetGestes() : nullptr;
		return G ? G->GetGesteJoue().ToString() : FString(TEXT("(aucun)"));
	}

	void DebutEtapeCommune()
	{
		T0 = -1.0;
		Compte = 0;
		bFait = false;
	}
};

struct FHotPointTM2Etape
{
	FString Nom;
	TFunction<void(FHotPointTM2Essai&)> Debut;
	TFunction<bool(FHotPointTM2Essai&)> Boucle;
};

class FHotPointTM2Commande : public IAutomationLatentCommand
{
public:
	FHotPointTM2Commande(FAutomationTestBase* InTest, bool bInDedie, bool bInVille, TFunction<void(FHotPointTM2Essai&, TArray<FHotPointTM2Etape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire)), bDedie(bInDedie)
	{
		Essai.Test = InTest;
		Essai.bVille = bInVille;
	}

	virtual bool Update() override
	{
		Essai.Maintenant = FPlatformTime::Seconds();
		if (!bPrepare)
		{
			if (Essai.Maintenant - DebutReel > 180.0)
			{
				Essai.Test->AddError(TEXT("La partie en réseau n'est pas prête après 180 s"));
				return true;
			}
			if (!Trouver() || ++ImagesAttente < 60)
			{
				return false;
			}
			bPrepare = true;
			UHotPointFoule* Foule = Essai.Foule();
			if (!Foule)
			{
				Essai.Test->AddError(TEXT("Sous-système de la foule absent sur le serveur"));
				return true;
			}
			Foule->DefinirAuto(Essai.bVille);
			Essai.ToutRetirer();
			if (UHotPointPolice* Central = UHotPointPolice::Get(Essai.S()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			FHotPointTM2Essai* Cible = &Essai;
			HCede = Foule->OnCivilCede.AddLambda([Cible](AHotPointCivil*, AActor* Bandit) { ++Cible->Cedes; Cible->DernierCede = Bandit; });
			HTue = Foule->OnCivilTue.AddLambda([Cible](AHotPointCivil*, AActor*) { ++Cible->Tues; });
			HClient = Foule->OnClientAuComptoir.AddLambda([Cible](AHotPointCivil*, FName, float) { ++Cible->Clients; });
			HAppel = Foule->OnTemoinAppel.AddLambda([Cible](AHotPointCivil*, AActor*, const FVector&, FName Source) { ++Cible->Appels; Cible->DerniereSource = Source; });
			if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Essai.S()))
			{
				HCrime = Canal->OnCrime.AddLambda([Cible](const FHotPointCrime& Crime)
				{
					Cible->Actes.Add(Crime.Acte);
					Cible->TirsCivils += Crime.Type == EHotPointTypeCrime::Tir && Cast<AHotPointCivil>(Crime.Auteur) ? 1 : 0;
				});
				Canal_ = Canal;
			}
			Foule_ = Foule;
			Construire(Essai, Etapes);
		}
		if (!Essai.S() || !Essai.C() || !Essai.InviteS.IsValid())
		{
			Essai.Test->AddError(TEXT("Une des parties a disparu"));
			return true;
		}
		if (Index >= Etapes.Num())
		{
			return true;
		}
		FHotPointTM2Etape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			Essai.DebutEtapeCommune();
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}
		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > HotPointTM2Reseau::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointTM2Reseau::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointTM2Commande() override
	{
		if (UHotPointFoule* Foule = Foule_.Get())
		{
			Foule->OnCivilCede.Remove(HCede);
			Foule->OnCivilTue.Remove(HTue);
			Foule->OnClientAuComptoir.Remove(HClient);
			Foule->OnTemoinAppel.Remove(HAppel);
		}
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
		}
	}

private:
	bool Trouver()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			const ENetMode Mode = W->GetNetMode();
			if (Mode == NM_ListenServer || Mode == NM_DedicatedServer)
			{
				Essai.MondeS = W;
			}
			else if (Mode == NM_Client)
			{
				Essai.MondeC = W;
			}
		}
		UWorld* MS = Essai.S();
		UWorld* MC = Essai.C();
		if (!MS || !MC)
		{
			return false;
		}
		for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (AHotPointPersonnage* Pion = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr)
			{
				(PC->IsLocalController() ? Essai.Hote : Essai.InviteS) = Pion;
			}
		}
		APlayerController* PCC = MC->GetFirstPlayerController();
		Essai.InviteC = PCC ? Cast<AHotPointPersonnage>(PCC->GetPawn()) : nullptr;
		return Essai.InviteS.IsValid() && Essai.InviteC.IsValid() && (bDedie || Essai.Hote.IsValid());
	}

	TWeakObjectPtr<UHotPointFoule> Foule_;
	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HAppel;
	FDelegateHandle HCrime;
	FDelegateHandle HCede;
	FDelegateHandle HTue;
	FDelegateHandle HClient;
	FHotPointTM2Essai Essai;
	TFunction<void(FHotPointTM2Essai&, TArray<FHotPointTM2Etape>&)> Construire;
	TArray<FHotPointTM2Etape> Etapes;
	bool bDedie = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointTM2Demarrer(FAutomationTestBase* Test, bool bDedie, bool bVille, TFunction<void(FHotPointTM2Essai&, TArray<FHotPointTM2Etape>&)> Construire)
{
	const TCHAR* Carte = bVille ? HotPointTM2Reseau::CarteVille : HotPointTM2Reseau::CarteQuartier;
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(bDedie ? 1 : 2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = 50;
	Emulation.OutPackets.MaxLatency = 50;
	Emulation.OutPackets.PacketLossPercentage = 1;
	Emulation.InPackets.MinLatency = 50;
	Emulation.InPackets.MaxLatency = 50;
	Emulation.InPackets.PacketLossPercentage = 1;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2Commande(Test, bDedie, bVille, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Étapes
// ============================================================================================================


/** L'invité au milieu de la dalle, l'hôte à 6 m ; aucun civil */
static FHotPointTM2Etape HotPointTM2Prets()
{
	return {TEXT("joueurs placés, aucun civil"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.Hote.Get(), HotPointTM2Reseau::Base + FVector(0.f, 600.f, 0.f), 0.f);
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
		E.Camp(E.Hote.Get(), EHotPointEquipe::Bandit);
	}, [](FHotPointTM2Essai& E)
	{
		return E.Depuis >= HotPointTM2Reseau::DelaiReseauS;
	}};
}

static FHotPointTM2Etape HotPointTM2Poses()
{
	return {TEXT("trois civils posés : vus chez l'invité, même type et même corps, sans cerveau chez lui"), [](FHotPointTM2Essai& E)
	{
		E.Poser(TEXT("CIVIL_01"), FVector(600.f, 0.f, 0.f), 180.f);
		E.Poser(TEXT("CIVIL_09"), FVector(600.f, 300.f, 0.f), 180.f);
		E.Poser(TEXT("CIVIL_17"), FVector(900.f, -300.f, 0.f), 180.f);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.Civils.Num() == 3, TEXT("serveur : 3 civils posés par la foule"));
		for (const TWeakObjectPtr<AHotPointCivil>& Faible : E.Civils)
		{
			const AHotPointCivil* S = Faible.Get();
			const AHotPointCivil* Copie = E.CopieC(S);
			if (!S)
			{
				continue;
			}
			const FString Nom = S->GetTypeCivil().ToString();
			E.Verifier(Copie != nullptr, FString::Printf(TEXT("%s : copie chez l'invité"), *Nom));
			E.Verifier(Copie && Copie->GetMesh()->GetSkeletalMeshAsset() == AHotPointCivil::MaillageDuType(S->GetTypeCivil()), FString::Printf(TEXT("%s : son corps chez l'invité"), *Nom));
			E.Verifier(Copie && Copie->ActorHasTag(AHotPointCivil::Etiquette), FString::Printf(TEXT("%s : étiqueté HotPoint.Civil (témoins du sac à main, S6)"), *Nom));
			E.Verifier(Copie && Copie->GetController() == nullptr && Cast<AHotPointCivilIA>(S->GetController()) != nullptr, FString::Printf(TEXT("%s : cerveau au serveur seulement"), *Nom));
		}
		return true;
	}};
}

static void HotPointTM2ConstruireReseau(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());
	Etapes.Add(HotPointTM2Poses());

	Etapes.Add({TEXT("activité : le même geste au même instant chez le serveur et chez l'invité"), [](FHotPointTM2Essai& E)
	{
		E.IA(E.Civils[0].Get())->CommencerActivite(TEXT("TELEPHONE"), 30.f);
		E.IA(E.Civils[1].Get())->CommencerActivite(TEXT("PAUSE"), 30.f);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS + 1.0)
		{
			return false;
		}
		for (int32 I = 0; I < 2; ++I)
		{
			const AHotPointCivil* S = E.Civils[I].Get();
			const AHotPointCivil* Copie = E.CopieC(S);
			const FHotPointGroupeGestes* G = S ? HotPointPnjTables::Groupe(S->GetGeste().Groupe) : nullptr;
			if (!S || !Copie || !G)
			{
				E.Verifier(false, TEXT("civil, copie et groupe présents"));
				continue;
			}
			FHotPointGestePnj Voulu;
			double Position = 0.0;
			UHotPointCivilGestes::Evaluer(*G, Copie->GetGeste().Graine, Copie->GetGraineCorps(), Copie->HeureServeur() - Copie->GetGeste().DebutS + UHotPointCivilGestes::AvanceS, false, Voulu, Position);
			E.Verifier(E.GesteC(S) == Voulu.Nom.ToString(), FString::Printf(TEXT("%s : l'invité joue %s (attendu %s)"), *S->GetTypeCivil().ToString(), *E.GesteC(S), *Voulu.Nom.ToString()));
			E.Verifier(S->GetGestes()->GetGesteJoue() == Voulu.Nom, FString::Printf(TEXT("%s : l'hôte joue le même geste (%s)"), *S->GetTypeCivil().ToString(), *S->GetGestes()->GetGesteJoue().ToString()));
		}
		return true;
	}});

	Etapes.Add({TEXT("marche : sa boucle de marche, cadencée sur sa vitesse, chez l'invité"), [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[2].Get();
		S->ServeurDefinirVitesse(S->GetVitesseMarche());
		E.IA(S)->MoveToLocation(S->GetActorLocation() + FVector(-1500.f, 0.f, 0.f), 50.f, false, false);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		const AHotPointCivil* S = E.Civils[2].Get();
		const AHotPointCivil* Copie = E.CopieC(S, 300.0);
		const UHotPointCivilGestes* G = Copie ? Copie->GetGestes() : nullptr;
		const float Vitesse = Copie ? Copie->GetVelocity().Size2D() : 0.f;
		float Propre = 0.f;
		if (G)
		{
			for (const TPair<FName, FHotPointGroupeGestes>& Groupe : HotPointPnjTables::Groupes())
			{
				for (const FHotPointGestePnj& L : Groupe.Value.Boucle)
				{
					if (L.Nom == G->GetGesteJoue())
					{
						Propre = HotPointPnjTables::VitessePropre(L, const_cast<UAnimSequenceBase*>(G->GetAnimationJouee()));
					}
				}
			}
		}
		E.Verifier(G && G->GetGesteJoue().ToString().StartsWith(TEXT("MARCHE")), FString::Printf(TEXT("invité : la civile marche (%s)"), G ? *G->GetGesteJoue().ToString() : TEXT("?")));
		E.Verifier(G && Propre > 0.f && FMath::Abs(G->GetCadenceJouee() - FMath::Clamp(Vitesse / Propre, 0.5f, 2.f)) < 0.25f,
			FString::Printf(TEXT("invité : cadence %.2f pour %.0f cm/s (boucle à %.0f cm/s)"), G ? G->GetCadenceJouee() : 0.f, Vitesse, Propre));
		return true;
	}});

	Etapes.Add({TEXT("coup de feu à 8 m : chacun réagit en moins de 1,5 s (fuite, cachette, couché, appel, curieux), vu chez l'invité"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		for (int32 I = 0; I < 6; ++I)
		{
			E.Poser(I % 2 ? TEXT("CIVIL_02") : TEXT("CIVIL_13"), FVector(800.f + 150.f * I, -400.f + 160.f * I, 0.f), 90.f * I);
		}
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS)
		{
			return false;
		}
		if (E.T0 < 0.0)
		{
			FHotPointCrime Tir;
			Tir.Type = EHotPointTypeCrime::Tir;
			Tir.Auteur = E.Hote.Get();
			Tir.Lieu = E.Hote->GetActorLocation();
			UHotPointEvenements::Get(E.S())->DiffuserCrime(Tir);
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 1.5 + HotPointTM2Reseau::DelaiReseauS)
		{
			return false;
		}
		TMap<FString, int32> Reactions;
		for (const TWeakObjectPtr<AHotPointCivil>& Faible : E.Civils)
		{
			const AHotPointCivilIA* IA = E.IA(Faible.Get());
			const AHotPointCivil* Copie = E.CopieC(Faible.Get(), 1500.0);
			E.Verifier(IA && IA->EstEnAlerte(), FString::Printf(TEXT("%s réagit au tir (%s)"), Faible.IsValid() ? *Faible->GetTypeCivil().ToString() : TEXT("?"), IA ? AHotPointCivilIA::NomMode(IA->GetMode()) : TEXT("?")));
			E.Verifier(Copie && Copie->GetEtat() != EHotPointEtatCivil::Marche, TEXT("… et l'invité le voit (état répliqué)"));
			if (IA)
			{
				++Reactions.FindOrAdd(AHotPointCivilIA::NomMode(IA->GetMode()));
			}
		}
		FString Liste;
		for (const TPair<FString, int32>& R : Reactions)
		{
			Liste += FString::Printf(TEXT("%s %d ; "), *R.Key, R.Value);
		}
		HotPointTM2Reseau::Ecrire(TEXT("réactions au tir : ") + Liste);
		return true;
	}});

	Etapes.Add({TEXT("menace d'un bandit : mains levées, il donne à 6 s, puis fuit 3 s après l'arme baissée"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Cedes = 0;
		E.Poser(TEXT("CIVIL_04"), FVector(500.f, 0.f, 0.f), 180.f);
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("PISTOLET"));
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (!S)
		{
			return true;
		}
		const FVector Poitrine = S->GetActorLocation() + FVector(0.f, 0.f, 30.f);
		if (E.Depuis < 9.5)
		{
			E.Viser(Poitrine);
		}
		if (E.Compte == 0 && E.Depuis > 2.5)
		{
			E.Verifier(S->GetEtat() == EHotPointEtatCivil::MainsLevees, FString::Printf(TEXT("serveur : mains levées (état %d)"), static_cast<int32>(S->GetEtat())));
			E.Verifier(E.GesteC(S).StartsWith(TEXT("MAINS_LEVEES")), FString::Printf(TEXT("invité : mains levées (%s)"), *E.GesteC(S)));
			E.Verifier(E.Cedes == 0, TEXT("… il ne donne pas encore"));
			E.Compte = 1;
		}
		if (E.Compte == 1 && E.Depuis > 8.0)
		{
			E.Verifier(E.Cedes == 1 && E.DernierCede.Get() == E.InviteS.Get(), FString::Printf(TEXT("6 s braqué : il cède au bandit (OnCivilCede ×%d)"), E.Cedes));
			E.Verifier(S->GetEtat() == EHotPointEtatCivil::Donner || S->GetEtat() == EHotPointEtatCivil::MainsLevees, TEXT("… il donne, puis garde les mains levées"));
			E.Compte = 2;
		}
		if (E.Compte == 2 && E.Depuis > 9.5)
		{
			E.Viser(Poitrine + FVector(0.f, 3000.f, 0.f));   // l'arme baissée (visée ailleurs)
		}
		if (E.Compte == 2 && E.Depuis > 17.0)
		{
			const AHotPointCivilIA* IA = E.IA(S);
			E.Verifier(IA && IA->GetMode() == EHotPointModeCivil::Fuite, FString::Printf(TEXT("arme baissée : il fuit (%s)"), IA ? AHotPointCivilIA::NomMode(IA->GetMode()) : TEXT("?")));
			E.Verifier(E.Cedes == 1, TEXT("… sans donner une seconde fois"));
			return true;
		}
		return false;
	}});

	Etapes.Add({TEXT("menace d'un policier : mains levées, il ne donne jamais"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Cedes = 0;
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
		E.Poser(TEXT("CIVIL_12"), FVector(500.f, 0.f, 0.f), 180.f);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (!S)
		{
			return true;
		}
		E.Viser(S->GetActorLocation() + FVector(0.f, 0.f, 30.f));
		if (E.Depuis < 8.5)
		{
			return false;
		}
		E.Verifier(S->GetEtat() == EHotPointEtatCivil::MainsLevees, TEXT("policier : mains levées"));
		E.Verifier(E.Cedes == 0, TEXT("policier : 8 s braqué, il ne donne rien"));
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
		E.Viser(S->GetActorLocation() + FVector(0.f, 3000.f, 0.f));
		return true;
	}});

	Etapes.Add({TEXT("touché : à terre chez tous, relevé 2 à 4 s plus tard, puis il fuit"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_08"), FVector(500.f, 0.f, 0.f), 180.f);
		E.T0 = -1.0;
		if (S)
		{
			S->TakeDamage(30.f, FDamageEvent(), E.InviteS->GetController(), E.InviteS.Get());
		}
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		const AHotPointCivil* Copie = E.CopieC(S, 400.0);
		if (!S)
		{
			return true;
		}
		if (E.Compte == 0 && E.Depuis > HotPointTM2Reseau::DelaiReseauS)
		{
			E.Verifier(S->GetBlessure()->EstATerre(), TEXT("serveur : à terre"));
			E.Verifier(Copie && Copie->GetBlessure()->EstATerre(), TEXT("invité : à terre (geste de S5)"));
			E.Verifier(FMath::IsNearlyEqual(S->GetVie(), 70.f), FString::Printf(TEXT("vie 100 - 30 = %.0f"), S->GetVie()));
			E.Compte = 1;
		}
		if (E.Compte == 1 && E.Depuis > 11.0)
		{
			const AHotPointCivilIA* IA = E.IA(S);
			E.Verifier(!S->GetBlessure()->EstATerre(), TEXT("relevé"));
			E.Verifier(IA && (IA->GetMode() == EHotPointModeCivil::Fuite || IA->GetMode() == EHotPointModeCivil::Appel), FString::Printf(TEXT("… il fuit puis appelle (%s)"), IA ? AHotPointCivilIA::NomMode(IA->GetMode()) : TEXT("?")));
			return true;
		}
		return false;
	}});

	Etapes.Add({TEXT("tué : mort chez tous (poupée de chiffon), un seul événement"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Tues = 0;
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_03"), FVector(500.f, 0.f, 0.f), 180.f);
		if (S)
		{
			S->TakeDamage(500.f, FDamageEvent(), E.InviteS->GetController(), E.InviteS.Get());
			S->TakeDamage(500.f, FDamageEvent(), E.InviteS->GetController(), E.InviteS.Get());
		}
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS + 0.5)
		{
			return false;
		}
		AHotPointCivil* S = E.Civils[0].Get();
		const AHotPointCivil* Copie = E.CopieC(S, 600.0);
		E.Verifier(S && S->EstMort() && S->GetBlessure()->EstMort(), TEXT("serveur : mort"));
		E.Verifier(Copie && Copie->EstMort() && Copie->GetBlessure()->EstMort(), TEXT("invité : mort (poupée de chiffon de S5)"));
		E.Verifier(E.Tues == 1, FString::Printf(TEXT("OnCivilTue une seule fois (%d)"), E.Tues));
		return true;
	}});

	Etapes.Add({TEXT("vol arraché : la victime fuit tout de suite ; vol en douce sans témoin : personne ne bouge"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		// une âgée à 3 m : elle ne sort jamais d'arme et le voleur est hors de portée de main (pas de riposte : l'essai porte sur la fuite)
		AHotPointCivil* Victime = E.Poser(TEXT("CIVIL_05"), FVector(300.f, 0.f, 0.f), 180.f);
		AHotPointCivil* Autre = E.Poser(TEXT("CIVIL_11"), FVector(300.f, 2500.f, 0.f), 180.f);
		AHotPointCivil* Discret = E.Poser(TEXT("CIVIL_17"), FVector(-300.f, -2800.f, 0.f), 0.f);
		E.IA(Victime)->CommencerActivite(TEXT("ATTENTE"), 60.f);
		E.IA(Autre)->CommencerActivite(TEXT("ATTENTE"), 60.f);
		E.IA(Discret)->CommencerActivite(TEXT("ATTENTE"), 60.f);
		FHotPointCrime Vol;
		Vol.Auteur = E.InviteS.Get();
		Vol.Victime = Victime;
		Vol.Lieu = Victime ? Victime->GetActorLocation() : HotPointTM2Reseau::Base;
		Vol.Acte = TEXT("VOL_CIVIL_ARRACHE");
		UHotPointEvenements::Get(E.S())->DiffuserCrime(Vol);
		FHotPointCrime Douce = Vol;
		Douce.Victime = Discret;
		Douce.Acte = TEXT("VOL_CIVIL_DISCRET");
		UHotPointEvenements::Get(E.S())->DiffuserCrime(Douce);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.0)
		{
			return false;
		}
		const AHotPointCivilIA* Victime = E.IA(E.Civils[0].Get());
		const AHotPointCivilIA* Loin = E.IA(E.Civils[1].Get());
		const AHotPointCivilIA* Discret = E.IA(E.Civils[2].Get());
		E.Verifier(Victime && Victime->EstEnAlerte(),
			FString::Printf(TEXT("la victime du vol arraché réagit : fuite, riposte ou cachette (%s)"), Victime ? AHotPointCivilIA::NomMode(Victime->GetMode()) : TEXT("?")));
		E.Verifier(Loin && !Loin->EstEnAlerte(), TEXT("un civil à 25 m ne réagit pas à un vol (portée 15 m)"));
		E.Verifier(Discret && !Discret->EstEnAlerte(), TEXT("vol en douce sans témoin : la victime ne s'aperçoit de rien (créateur, 07/11)"));
		return true;
	}});

	Etapes.Add({TEXT("bousculé par un joueur qui court : le geste dans le bon sens"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("COUTEAU")); // T60 : une arme à feu à la main le ferait fuir avant
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_13"), FVector(0.f, 600.f + 250.f, 0.f), 0.f);
		E.IA(S)->CommencerActivite(TEXT("TELEPHONE"), 60.f);
		E.Placer(E.Hote.Get(), S->GetActorLocation() - FVector(400.f, 0.f, 90.f), 0.f);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (!S || !E.Hote.IsValid())
		{
			return true;
		}
		if (E.Depuis < 0.8)
		{
			// l'hôte court droit sur lui (600 cm/s ; seuil : 350)
			E.Hote->LaunchCharacter(FVector(600.f, 0.f, 0.f), true, false);
			return false;
		}
		E.bFait |= S->GetGeste().Groupe == TEXT("BOUSCULE_B");
		E.Compte += S->GetGeste().Groupe.ToString().StartsWith(TEXT("BOUSCULE")) ? 1 : 0;
		if (E.Depuis < 2.0)
		{
			return false;
		}
		E.Verifier(E.bFait, FString::Printf(TEXT("bousculé de dos : BOUSCULE_B joué (%d images de bousculade)"), E.Compte));
		return true;
	}});

	Etapes.Add({TEXT("une voiture fonce : pas de côté"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("COUTEAU")); // T60 : une arme à feu à la main le ferait fuir avant
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_01"), FVector(1200.f, 0.f, 0.f), 90.f);
		E.IA(S)->CommencerActivite(TEXT("TELEPHONE"), 60.f);
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ADefaultPawn* V = E.S()->SpawnActor<ADefaultPawn>(ADefaultPawn::StaticClass(), S->GetActorLocation() - FVector(700.f, 50.f, 0.f), FRotator::ZeroRotator, P);
		if (V)
		{
			V->GetMovementComponent()->SetComponentTickEnabled(false);
			V->SetActorEnableCollision(false);
			E.Voiture = V;
			E.Foule()->AjouterJoueurFictifPourEssai(V);
		}
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		ADefaultPawn* V = E.Voiture.Get();
		if (!S || !V)
		{
			return true;
		}
		const FVector Vitesse(700.f, 0.f, 0.f);
		V->GetMovementComponent()->Velocity = Vitesse;
		V->SetActorLocation(V->GetActorLocation() + Vitesse * FApp::GetDeltaTime());
		const AHotPointCivilIA* IA = E.IA(S);
		E.bFait |= IA && (IA->GetMode() == EHotPointModeCivil::Ecart || IA->GetMode() == EHotPointModeCivil::Fuite);
		E.Compte += S->GetGeste().Groupe.ToString().StartsWith(TEXT("ECART")) ? 1 : 0;
		if (E.Depuis < 1.6)
		{
			return false;
		}
		E.Verifier(E.bFait, FString::Printf(TEXT("pas de côté (%d images) ou fuite devant la voiture"), E.Compte));
		E.Verifier(FVector::Dist2D(S->GetActorLocation(), V->GetActorLocation()) > 150.f || E.Compte > 0, TEXT("la voiture ne le traverse pas sans qu'il bouge"));
		V->Destroy();
		return true;
	}});

	Etapes.Add({TEXT("client au comptoir (S13 prévenu) et serveur de terrasse qui salue"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Clients = 0;
		// un comptoir d'essai à 15 m, derrière l'invité (hors de sa vue, sur la dalle), et un serveur posté à 3 m de lui,
		// sur le côté : l'invité tient encore le pistolet de l'étape de la menace, braqué devant lui (un serveur braqué lève les mains)
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Foule()->AjouterComptoirPourEssai(TEXT("ESSAI_COMPTOIR"), FTransform(FRotator(0.f, 0.f, 0.f), HotPointTM2Reseau::Base + HotPointTM2Reseau::Comptoir));
		E.Foule()->DefinirAuto(true);
		AHotPointCivil* Serveur = E.Poser(TEXT("CIVIL_14"), FVector(0.f, 300.f, 0.f), 270.f, EHotPointRoleCivil::Commerce);
		E.IA(Serveur)->DefinirPoste(Serveur->GetActorLocation() - FVector(0.f, 0.f, 92.f), 270.f, TEXT("SERVIR"));
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 6.0)
		{
			return false;
		}
		E.Foule()->DefinirAuto(false);
		const AHotPointCivil* Serveur = E.Civils[0].Get();
		E.Verifier(Serveur && (Serveur->GetGeste().Groupe == TEXT("ACCUEIL") || Serveur->GetGeste().Groupe == TEXT("SERVIR")), TEXT("serveur de terrasse posté (SERVIR, ACCUEIL)"));
		E.Verifier(Serveur && (E.GesteC(Serveur).StartsWith(TEXT("ACCUEIL")) || E.GesteC(Serveur).StartsWith(TEXT("SERVIR"))), FString::Printf(TEXT("invité : %s"), *E.GesteC(Serveur)));
		E.Verifier(E.Clients >= 1, FString::Printf(TEXT("un client est venu au comptoir (OnClientAuComptoir ×%d)"), E.Clients));
		bool bClient = false;
		FString Vus;
		for (const AHotPointCivil* C : E.Foule()->Civils())
		{
			if (C->GetRole() != EHotPointRoleCivil::Client)
			{
				continue;
			}
			const float Distance = FVector::Dist2D(C->GetActorLocation(), HotPointTM2Reseau::Base + HotPointTM2Reseau::Comptoir);
			bClient |= C->GetGeste().Groupe == TEXT("CLIENT") && Distance < 100.f;
			const AHotPointCivilIA* IA = E.IA(C);
			Vus += FString::Printf(TEXT(" %s à %.0f cm (hauteur %.0f, mode %s)"), *C->GetGeste().Groupe.ToString(), Distance,
				C->GetActorLocation().Z - HotPointTM2Reseau::Base.Z, IA ? AHotPointCivilIA::NomMode(IA->GetMode()) : TEXT("?"));
		}
		E.Verifier(bClient, FString::Printf(TEXT("… il joue CLIENT à sa place (clients :%s)"), Vus.IsEmpty() ? TEXT(" aucun") : *Vus));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2ReseauTest, "HotPoint.TM2.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2ReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireReseau);
}

// ============================================================================================================
// HotPoint.TM2.ServeurDedie
// ============================================================================================================

static void HotPointTM2ConstruireDedie(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());
	Etapes.Add(HotPointTM2Poses());
	Etapes.Add({TEXT("serveur dédié : il ne joue aucun geste ; l'invité, si"), [](FHotPointTM2Essai& E)
	{
		E.IA(E.Civils[0].Get())->CommencerActivite(TEXT("PARLER"), 30.f);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS + 1.0)
		{
			return false;
		}
		const AHotPointCivil* S = E.Civils[0].Get();
		E.Verifier(E.S()->GetNetMode() == NM_DedicatedServer, TEXT("serveur dédié"));
		E.Verifier(S && !S->GetGestes()->IsComponentTickEnabled() && S->GetGestes()->GetGesteJoue().IsNone(), TEXT("serveur dédié : composant des gestes coupé, rien joué"));
		E.Verifier(S && S->GetMesh()->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered, TEXT("serveur dédié : pose jamais calculée (rien n'est dessiné)"));
		E.Verifier(E.GesteC(S).StartsWith(TEXT("SALUT")) || E.GesteC(S).StartsWith(TEXT("PARLER")), FString::Printf(TEXT("invité : il parle (%s)"), *E.GesteC(S)));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2DedieTest, "HotPoint.TM2.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2DedieTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, true, false, &HotPointTM2ConstruireDedie);
}

// ============================================================================================================
// HotPoint.TM2.Tricheur
// ============================================================================================================

static void HotPointTM2ConstruireTricheur(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());
	Etapes.Add(HotPointTM2Poses());
	Etapes.Add({TEXT("aucune demande serveur sur les classes des civils ; ce que l'invité écrit chez lui ne compte pas"), [](FHotPointTM2Essai& E)
	{
		int32 Demandes = 0;
		for (UClass* Classe : { AHotPointCivil::StaticClass(), AHotPointCivilIA::StaticClass(), UHotPointCivilGestes::StaticClass() })
		{
			for (TFieldIterator<UFunction> It(Classe, EFieldIteratorFlags::ExcludeSuper); It; ++It)
			{
				Demandes += It->HasAnyFunctionFlags(FUNC_NetServer) ? 1 : 0;
			}
		}
		E.Verifier(Demandes == 0, FString::Printf(TEXT("%d demande(s) serveur déclarée(s) sur AHotPointCivil, son cerveau et ses gestes (0 attendu)"), Demandes));
		E.IA(E.Civils[0].Get())->CommencerActivite(TEXT("ATTENTE"), 60.f);
		AHotPointCivil* Copie = E.CopieC(E.Civils[0].Get());
		if (Copie)
		{
			// le tricheur écrit l'état chez lui, tente l'appel du serveur, déplace sa copie
			Copie->ServeurDefinirGeste(EHotPointEtatCivil::Fuite);
			if (FStructProperty* P = CastField<FStructProperty>(AHotPointCivil::StaticClass()->FindPropertyByName(TEXT("Geste"))))
			{
				P->ContainerPtrToValuePtr<FHotPointGesteCivil>(Copie)->Etat = EHotPointEtatCivil::Couche;
			}
			Copie->SetActorLocation(Copie->GetActorLocation() + FVector(3000.f, 0.f, 0.f));
		}
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < HotPointTM2Reseau::DelaiReseauS + 1.0)
		{
			return false;
		}
		const AHotPointCivil* S = E.Civils[0].Get();
		E.Verifier(S && S->GetEtat() == EHotPointEtatCivil::Activite && S->GetGeste().Groupe == TEXT("ATTENTE"), TEXT("serveur : l'état du civil n'a pas bougé (il attend)"));
		E.Verifier(S && FVector::Dist(S->GetActorLocation(), E.InviteS->GetActorLocation() + FVector(600.f, 0.f, 0.f)) < 300.f, TEXT("serveur : sa place n'a pas bougé"));
		return true;
	}});
	Etapes.Add({TEXT("couteau en main, ou arme à 12 m : pas de mains levées"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		// tous deux attendent sur place (en promenade, celui de 12 m entrerait dans les 8 m pendant l'essai)
		for (AHotPointCivil* Pose : { E.Poser(TEXT("CIVIL_01"), FVector(300.f, 0.f, 0.f), 180.f), E.Poser(TEXT("CIVIL_02"), FVector(0.f, 1200.f, 0.f), 270.f) })
		{
			if (AHotPointCivilIA* Cerveau = E.IA(Pose))
			{
				Cerveau->CommencerActivite(TEXT("ATTENTE"), 60.f);
			}
		}
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("COUTEAU"));
	}, [](FHotPointTM2Essai& E)
	{
		const AHotPointCivil* Pres = E.Civils[0].Get();
		const AHotPointCivil* Loin = E.Civils[1].Get();
		if (E.Depuis < 3.0)
		{
			E.Viser(Pres->GetActorLocation() + FVector(0.f, 0.f, 30.f));
			return false;
		}
		if (!E.bFait)
		{
			// une seule fois, avant de changer d'arme
			E.bFait = true;
			E.Verifier(Pres->GetEtat() != EHotPointEtatCivil::MainsLevees, TEXT("couteau braqué à 3 m : pas de mains levées (arme à feu seulement)"));
		}
		// la visée de l'invité arrive au serveur avec ses envois (50 ms de retard) : il vise d'abord le civil lointain,
		// et ne sort le pistolet qu'une demi-seconde plus tard (sinon le pistolet pointe encore 0,1 s sur celui de 3 m)
		E.Viser(Loin->GetActorLocation() + FVector(0.f, 0.f, 30.f));
		if (E.Depuis >= 3.5 && E.Compte == 0)
		{
			E.Compte = 1;
			E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("PISTOLET"));
		}
		if (E.Depuis < 7.5)
		{
			return false;
		}
		// T60 : à 12 m il a peur de l'arme (15 m), mais il n'est pas braqué : il ne donnera rien
		E.Verifier(E.IA(Loin) && E.IA(Loin)->GetMode() != EHotPointModeCivil::Menace, TEXT("pistolet braqué à 12 m : pas dévalisé (8 m au plus)"));
		E.Verifier(Pres->GetEtat() != EHotPointEtatCivil::MainsLevees, TEXT("le civil de 3 m, que le pistolet n'a jamais visé, garde les mains baissées"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2TricheurTest, "HotPoint.TM2.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2TricheurTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireTricheur);
}

// ============================================================================================================
// HotPoint.TM2.Rattrapage
// ============================================================================================================

static void HotPointTM2ConstruireRattrapage(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());
	Etapes.Add({TEXT("un civil commence à parler à 200 m (hors de portée réseau) ; amené près de l'invité, il est vu au bon endroit de sa suite"), [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_07"), FVector(20000.f, 0.f, 0.f), 0.f);
		E.IA(S)->CommencerActivite(TEXT("PARLER"), 80.f);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (!S)
		{
			return true;
		}
		if (E.Compte == 0 && E.Depuis > 4.0)
		{
			int32 Copies = 0;
			for (TActorIterator<AHotPointCivil> It(E.C()); It; ++It)
			{
				++Copies;
			}
			E.Verifier(Copies == 0, TEXT("à 200 m : l'invité ne le reçoit pas (portée 150 m)"));
			S->SetActorLocation(E.InviteS->GetActorLocation() + FVector(500.f, 0.f, 0.f));
			S->GetCharacterMovement()->StopMovementImmediately();
			E.Compte = 1;
			E.T0 = E.Depuis;
		}
		if (E.Compte == 1 && E.Depuis - E.T0 > HotPointTM2Reseau::DelaiReseauS + 1.0)
		{
			const AHotPointCivil* Copie = E.CopieC(S, 300.0);
			const FHotPointGroupeGestes* G = HotPointPnjTables::Groupe(TEXT("PARLER"));
			if (!Copie || !G)
			{
				E.Verifier(false, TEXT("copie reçue en s'approchant"));
				return true;
			}
			FHotPointGestePnj Voulu;
			double Position = 0.0;
			UHotPointCivilGestes::Evaluer(*G, Copie->GetGeste().Graine, Copie->GetGraineCorps(), Copie->HeureServeur() - Copie->GetGeste().DebutS + UHotPointCivilGestes::AvanceS, false, Voulu, Position);
			E.Verifier(Copie->GetGeste().Groupe == TEXT("PARLER") && FMath::IsNearlyEqual(Copie->GetGeste().DebutS, S->GetGeste().DebutS), TEXT("le paquet reçu est celui du serveur (même début)"));
			E.Verifier(Copie->GetGestes()->GetGesteJoue() == Voulu.Nom, FString::Printf(TEXT("l'invité joue %s, attendu %s (même endroit de la suite)"), *Copie->GetGestes()->GetGesteJoue().ToString(), *Voulu.Nom.ToString()));
			return true;
		}
		return false;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2RattrapageTest, "HotPoint.TM2.Rattrapage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2RattrapageTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireRattrapage);
}

// ============================================================================================================
// HotPoint.TM2.Charge14 et HotPoint.TM2.Ville
// ============================================================================================================

/** Mesure : temps de la foule et des cerveaux au serveur par image, octets reçus par l'invité */
static FHotPointTM2Etape HotPointTM2Mesure(const TCHAR* Nom, double DureeS, bool bAvecOctets)
{
	return {Nom, [](FHotPointTM2Essai& E)
	{
		E.CoutDebut = UHotPointFoule::CoutServeurS;
		E.CoutClientDebut = UHotPointCivilGestes::CoutClientS;
		E.ImagesDebut = GFrameCounter;
		E.ReelDebut = FPlatformTime::Seconds();
		E.OctetsDebut = E.OctetsRecus();
	}, [DureeS, bAvecOctets](FHotPointTM2Essai& E)
	{
		if (E.Depuis < DureeS)
		{
			return false;
		}
		const double Images = FMath::Max<double>(1.0, static_cast<double>(GFrameCounter - E.ImagesDebut));
		const double MsParImage = (UHotPointFoule::CoutServeurS - E.CoutDebut) * 1000.0 / Images;
		const double Octets = static_cast<double>(E.OctetsRecus() - E.OctetsDebut) / E.Depuis;
		const int32 Nombre = E.Foule()->NombrePassants();
		const double ImageMs = (FPlatformTime::Seconds() - E.ReelDebut) * 1000.0 / Images;
		const double ClientMs = (UHotPointCivilGestes::CoutClientS - E.CoutClientDebut) * 1000.0 / Images;
		HotPointTM2Reseau::Ecrire(FString::Printf(TEXT("MESURE : %d civils, %.3f ms par image au serveur (foule + cerveaux), invité %.0f octets/s (au repos %.0f) ; image entière %.2f ms (au repos %.2f, les trois mondes de l'essai) ; gestes chez l'invité %.3f ms par image"),
			Nombre, MsParImage, Octets, E.OctetsRepos, ImageMs, E.ImageRepos, ClientMs));
		E.Verifier(ClientMs <= HotPointTM2Reseau::BudgetMsParImage, FString::Printf(TEXT("invité : gestes des civils %.3f ms par image (budget %.1f)"), ClientMs, HotPointTM2Reseau::BudgetMsParImage));
		if (E.ImageRepos > 0.0)
		{
			// l'image entière (serveur, invité, mouvement des personnages compris) : la charge ne doit pas faire tomber sous 30 images/s
			E.Verifier(ImageMs - E.ImageRepos <= HotPointTM2Reseau::BudgetImageMs, FString::Printf(TEXT("image entière : +%.2f ms avec les civils (budget %.1f)"), ImageMs - E.ImageRepos, HotPointTM2Reseau::BudgetImageMs));
		}
		E.Verifier(MsParImage <= HotPointTM2Reseau::BudgetMsParImage, FString::Printf(TEXT("coût au serveur %.3f ms par image (budget %.1f)"), MsParImage, HotPointTM2Reseau::BudgetMsParImage));
		if (bAvecOctets)
		{
			E.Verifier(Octets - E.OctetsRepos <= HotPointTM2Reseau::BudgetOctetsParSeconde, FString::Printf(TEXT("invité : %.0f octets/s en plus à cause des civils (budget %.0f)"), Octets - E.OctetsRepos, HotPointTM2Reseau::BudgetOctetsParSeconde));
		}
		return true;
	}};
}

static void HotPointTM2ConstruireCharge14(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());
	Etapes.Add({TEXT("au repos, sans civil : octets reçus par l'invité (référence)"), [](FHotPointTM2Essai& E)
	{
		E.OctetsDebut = E.OctetsRecus();
		E.ImagesDebut = GFrameCounter;
		E.ReelDebut = FPlatformTime::Seconds();
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 5.0)
		{
			return false;
		}
		E.ImageRepos = (FPlatformTime::Seconds() - E.ReelDebut) * 1000.0 / FMath::Max<double>(1.0, static_cast<double>(GFrameCounter - E.ImagesDebut));
		E.OctetsRepos = static_cast<double>(E.OctetsRecus() - E.OctetsDebut) / E.Depuis;
		return true;
	}});
	Etapes.Add({TEXT("14 joueurs (12 simulés autour de la dalle) : la foule se remplit, 60 au plus"), [](FHotPointTM2Essai& E)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 I = 0; I < 12; ++I)
		{
			const FVector Ou = HotPointTM2Reseau::Base + FVector(-6000.f + 3000.f * (I % 4), -4500.f + 4500.f * (I / 4), 95.f);
			AHotPointPersonnage* Pion = E.S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(Ou), P);
			if (Pion)
			{
				// un repère immobile (pas de sol partout sous la grille) : il flotte à sa place
				Pion->GetCharacterMovement()->GravityScale = 0.f;
				Pion->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
				E.Fictifs.Add(Pion);
				E.Foule()->AjouterJoueurFictifPourEssai(Pion);
			}
		}
		E.Foule()->DefinirAuto(true);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 12.0)
		{
			return false;
		}
		const int32 Nombre = E.Foule()->NombrePassants();
		E.Verifier(Nombre <= HotPointPnjTables::Foule().plafond, FString::Printf(TEXT("%d civils : 60 au plus"), Nombre));
		// la dalle d'essai est à découvert et sans sol partout : les 14 joueurs voient presque tout, peu de places hors de vue
		// (14 à 20 civils en 12 s) ; en ville les immeubles cachent (essai HotPoint.TM2.Ville : 10 civils en 10 s pour un joueur)
		E.Verifier(Nombre >= 10, FString::Printf(TEXT("%d civils : la foule apparaît hors de vue même à découvert"), Nombre));
		int32 Seuls = 0;
		for (const TWeakObjectPtr<APawn>& J : E.Foule()->Joueurs())
		{
			int32 Autour = 0;
			for (const AHotPointCivil* C : E.Foule()->Civils())
			{
				Autour += J.IsValid() && FVector::Dist2D(C->GetActorLocation(), J->GetActorLocation()) < HotPointPnjTables::Foule().rayon_joueur_m * 100.f ? 1 : 0;
			}
			Seuls += Autour < 4 ? 1 : 0;
		}
		E.Verifier(Seuls == 0 || Nombre >= HotPointPnjTables::Foule().plafond, FString::Printf(TEXT("chaque joueur a au moins 4 civils autour de lui (%d sans)"), Seuls));
		// la mesure se fait à la population maximale du jeu : on complète jusqu'au plafond sur la dalle (où le sol existe)
		const int32 Plafond = HotPointPnjTables::Foule().plafond;
		for (int32 K = 0; E.Foule()->NombrePassants() < Plafond && K < 200; ++K)
		{
			const FVector Ou = HotPointTM2Reseau::Base + FVector(-2000.f + 400.f * (K % 11), -2000.f + 400.f * (K / 11), 0.f);
			E.Foule()->FaireApparaitre(FName(*FString::Printf(TEXT("CIVIL_%02d"), 1 + K % 13)), EHotPointRoleCivil::Passant, Ou, 37.f * K);
		}
		E.Verifier(E.Foule()->NombrePassants() >= Plafond, FString::Printf(TEXT("complétée à %d civils pour la mesure de charge"), E.Foule()->NombrePassants()));
		return true;
	}});
	Etapes.Add(HotPointTM2Mesure(TEXT("charge à 14 joueurs : coût au serveur et octets reçus par l'invité pendant 10 s"), 10.0, true));
	Etapes.Add({TEXT("rangement"), [](FHotPointTM2Essai& E)
	{
		E.Foule()->DefinirAuto(false);
		E.ToutRetirer();
		for (const TWeakObjectPtr<APawn>& F : E.Fictifs)
		{
			if (F.IsValid())
			{
				F->Destroy();
			}
		}
	}, nullptr});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2Charge14Test, "HotPoint.TM2.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2Charge14Test::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireCharge14);
}

static void HotPointTM2ConstruireVille(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add({TEXT("ville neuve : trottoirs, bancs, abribus et terrasses chargés"), nullptr, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.0)
		{
			return false;
		}
		UHotPointFoule* F = E.Foule();
		E.Verifier(F->GetVoies().Num() >= 20, FString::Printf(TEXT("%d lignes de trottoir"), F->GetVoies().Num()));
		E.Verifier(F->GetScenes().Num() >= 100, FString::Printf(TEXT("%d places de bancs et abribus"), F->GetScenes().Num()));
		E.Verifier(F->NombreTerrasses() >= 10, FString::Printf(TEXT("%d terrasses"), F->NombreTerrasses()));
		HotPointTM2Reseau::Ecrire(FString::Printf(TEXT("comptoirs à clients : %d"), F->NombreComptoirs()));
		return true;
	}});
	Etapes.Add({TEXT("des civils apparaissent autour du joueur, sur les trottoirs, hors de sa vue"), nullptr, [](FHotPointTM2Essai& E)
	{
		UHotPointFoule* F = E.Foule();
		// chaque nouveau civil, à sa première image : sur un trottoir (à moins de 3,5 m d'un point de ligne) et pas sous les yeux du joueur
		for (AHotPointCivil* C : F->Civils())
		{
			if (E.Civils.Contains(C))
			{
				continue;
			}
			E.Civils.Add(C);
			if (C->GetRole() != EHotPointRoleCivil::Passant)
			{
				continue;
			}
			float Proche = TNumericLimits<float>::Max();
			for (const FHotPointVoiePietons& V : F->GetVoies())
			{
				for (const FVector& P : V.Points)
				{
					Proche = FMath::Min(Proche, static_cast<float>(FVector::Dist2D(P, C->GetActorLocation())));
				}
			}
			E.Compte += Proche <= 350.f ? 0 : 1;
		}
		if (E.Depuis < 10.0)
		{
			return false;
		}
		int32 Autour = 0;
		for (const AHotPointCivil* C : F->Civils())
		{
			Autour += FVector::Dist2D(C->GetActorLocation(), E.InviteS->GetActorLocation()) < 12000.f ? 1 : 0;
		}
		E.Verifier(Autour >= 6, FString::Printf(TEXT("%d civils autour de l'invité dans 120 m"), Autour));
		E.Verifier(E.Compte == 0, FString::Printf(TEXT("tous apparus sur un trottoir (%d hors trottoir sur %d)"), E.Compte, E.Civils.Num()));
		return true;
	}});
	Etapes.Add(HotPointTM2Mesure(TEXT("ville neuve : coût au serveur pendant 10 s"), 10.0, false));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2VilleTest, "HotPoint.TM2.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2VilleTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, true, &HotPointTM2ConstruireVille);
}


// ============================================================================================================
// HotPoint.TM2.Violence : balles, voitures, chaleur, portefeuille et code, riposte, téléphone, appels, réactions, contagion
// ============================================================================================================

static FVector HotPointTM2Poitrine(const AActor* A)
{
	return A ? A->GetActorLocation() + FVector(0.f, 0.f, 30.f) : FVector::ZeroVector;
}

static void HotPointTM2ConstruireViolence(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());

	Etapes.Add({TEXT("une balle d'arme (S8, ServeurTirer) touche un civil : blessé, à terre"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Attendre(E.Poser(TEXT("CIVIL_03"), FVector(500.f, 0.f, 0.f), 180.f));
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("PISTOLET"));
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (E.Depuis < 1.0)
		{
			E.Viser(HotPointTM2Poitrine(S));
			return false;
		}
		if (E.Compte == 0)
		{
			E.Compte = 1;
			UHotPointArmes* Armes = E.InviteS->FindComponentByClass<UHotPointArmes>();
			const FVector Oeil = E.InviteS->GetPawnViewLocation();
			E.bFait = Armes && Armes->ServeurTirer(Oeil, (HotPointTM2Poitrine(S) - Oeil).GetSafeNormal(), E.S()->GetTimeSeconds(), 0);
		}
		if (E.Depuis < 2.5)
		{
			return false;
		}
		E.Verifier(E.bFait, TEXT("le tir de l'invité est parti (serveur)"));
		E.Verifier(S && (S->EstMort() || S->GetVie() < HotPointPnjTables::Foule().vie), FString::Printf(TEXT("la balle a touché le civil (vie %.0f)"), S ? S->GetVie() : -1.f));
		const AHotPointCivilIA* IA = E.IA(S);
		E.Verifier(S && (S->EstMort() || (IA && IA->GetMode() == EHotPointModeCivil::Touche) || (S->GetBlessure() && (S->GetBlessure()->EstATerre() || S->GetBlessure()->EstEnRelevement()))),
			TEXT("touché : à terre (ou mort)"));
		return true;
	}});

	Etapes.Add({TEXT("voitures : à 15 m/s le civil est tué, à 6 m/s renversé ; la voiture passe sans s'arrêter"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Actes.Reset();
		AHotPointCivil* A = E.Poser(TEXT("CIVIL_01"), FVector(1500.f, 0.f, 0.f), 90.f);
		AHotPointCivil* B = E.Poser(TEXT("CIVIL_02"), FVector(1500.f, 1500.f, 0.f), 90.f);
		// postés (un civil à son poste ne s'écarte pas) : l'essai porte sur le choc, pas sur l'esquive (essai « une voiture fonce »)
		for (AHotPointCivil* Cible : { A, B })
		{
			E.IA(Cible)->DefinirPoste(Cible->GetActorLocation() - FVector(0.f, 0.f, 92.f), 90.f, TEXT("ATTENTE"));
		}
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (AHotPointCivil* Cible : { A, B })
		{
			ADefaultPawn* V = E.S()->SpawnActor<ADefaultPawn>(ADefaultPawn::StaticClass(), Cible->GetActorLocation() - FVector(1200.f, 0.f, 0.f), FRotator::ZeroRotator, P);
			if (V)
			{
				V->GetMovementComponent()->SetComponentTickEnabled(false);
				V->SetActorEnableCollision(false);
				E.Fictifs.Add(V);
				E.Foule()->AjouterJoueurFictifPourEssai(V);
			}
		}
	}, [](FHotPointTM2Essai& E)
	{
		const float Vitesses[] = { 1500.f, 600.f };
		for (int32 I = 0; I < E.Fictifs.Num() && I < 2; ++I)
		{
			if (APawn* V = E.Fictifs[I].Get())
			{
				const FVector Vitesse(Vitesses[I], 0.f, 0.f);
				V->GetMovementComponent()->Velocity = Vitesse;
				V->SetActorLocation(V->GetActorLocation() + Vitesse * FApp::GetDeltaTime());
			}
		}
		if (E.Depuis < 2.6)
		{
			return false;
		}
		AHotPointCivil* A = E.Civils[0].Get();
		AHotPointCivil* B = E.Civils[1].Get();
		E.Verifier(A && A->EstMort(), TEXT("15 m/s : le civil est tué (poupée de chiffon)"));
		E.Verifier(B && !B->EstMort() && B->GetVie() < HotPointPnjTables::Foule().vie, FString::Printf(TEXT("6 m/s : renversé, blessé (vie %.0f)"), B ? B->GetVie() : -1.f));
		const APawn* V1 = E.Fictifs.Num() > 0 ? E.Fictifs[0].Get() : nullptr;
		E.Verifier(V1 && A && V1->GetActorLocation().X > A->GetActorLocation().X + 300.f, TEXT("la voiture est passée sans s'arrêter"));
		E.Verifier(A && A->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Vehicle) == ECR_Ignore
			&& A->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_PhysicsBody) == ECR_Ignore, TEXT("la capsule d'un civil ne bloque jamais une voiture (GAME_DESIGN §6)"));
		E.Verifier(E.NombreActes(TEXT("CIVIL_TUE")) == 1, FString::Printf(TEXT("chaleur : CIVIL_TUE une fois (%d)"), E.NombreActes(TEXT("CIVIL_TUE"))));
		for (const TWeakObjectPtr<APawn>& F : E.Fictifs)
		{
			if (F.IsValid())
			{
				F->Destroy();
			}
		}
		E.Fictifs.Reset();
		return true;
	}});

	Etapes.Add({TEXT("braqué : chaleur BRAQUAGE_CIVIL, il donne son portefeuille et dit son code, une seule fois ; mains levées sans les relever"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Actes.Reset();
		E.Cedes = 0;
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("PISTOLET"));
		E.Attendre(E.Poser(TEXT("CIVIL_01"), FVector(400.f, 0.f, 0.f), 180.f));
		E.CodesDebut = E.Codes();
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		E.Viser(HotPointTM2Poitrine(S));
		const bool bSuite = S && S->GetGeste().Groupe == TEXT("MAINS_LEVEES_SUITE");
		if (!bSuite && E.Depuis < 20.0)
		{
			return false;
		}
		E.Verifier(E.NombreActes(TEXT("BRAQUAGE_CIVIL")) == 1, FString::Printf(TEXT("chaleur : BRAQUAGE_CIVIL une fois (%d)"), E.NombreActes(TEXT("BRAQUAGE_CIVIL"))));
		E.Verifier(E.Cedes == 1, FString::Printf(TEXT("il cède (OnCivilCede ×%d)"), E.Cedes));
		E.Verifier(E.Codes() == E.CodesDebut + 1, FString::Printf(TEXT("il dit le code de sa carte (codes connus %d → %d)"), E.CodesDebut, E.Codes()));
		E.Verifier(S && !S->APortefeuille(), TEXT("son portefeuille est donné"));
		E.Verifier(S && !S->ServeurDonnerPortefeuille(E.InviteS.Get()), TEXT("il ne donne pas un second portefeuille"));
		E.Verifier(bSuite, TEXT("après avoir donné : mains levées sans les relever (MAINS_LEVEES_SUITE)"));
		E.Viser(E.InviteS->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
		return true;
	}});

	Etapes.Add({TEXT("un coup de feu rompt la menace : il fuit"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Attendre(E.Poser(TEXT("CIVIL_03"), FVector(400.f, 300.f, 0.f), 200.f));
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		if (E.Depuis < 2.0)
		{
			E.Viser(HotPointTM2Poitrine(S));
			return false;
		}
		if (E.Compte == 0)
		{
			E.Compte = 1;
			E.Verifier(E.IA(S) && E.IA(S)->GetMode() == EHotPointModeCivil::Menace, TEXT("braqué : mains levées"));
			HotPointVille::DiffuserCrime(E.S(), EHotPointTypeCrime::Tir, E.InviteS.Get(), nullptr, E.InviteS->GetActorLocation(), NAME_None);
		}
		if (E.Depuis < 3.5)
		{
			return false;
		}
		E.Verifier(E.IA(S) && E.IA(S)->GetMode() == EHotPointModeCivil::Fuite, FString::Printf(TEXT("le tir rompt la menace : il fuit (%s)"), E.IA(S) ? AHotPointCivilIA::NomMode(E.IA(S)->GetMode()) : TEXT("?")));
		E.Viser(E.InviteS->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
		return true;
	}});

	Etapes.Add({TEXT("riposte du volé : il frappe à portée de main ; un autre sort une arme et tire"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.TirsCivils = 0;
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		// l'invité tient le pistolet : il vise le ciel (un civil devant lui à moins de 8 m se croirait braqué)
		E.Viser(E.InviteS->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
		AHotPointCivil* A = E.Poser(TEXT("CIVIL_03"), FVector(110.f, 0.f, 0.f), 180.f);
		// de l'autre côté que l'hôte (posé à +6 m en y) : la ligne de tir est dégagée
		E.Poser(TEXT("CIVIL_08"), FVector(0.f, -700.f, 0.f), 90.f);
		E.SanteDebut = E.InviteS->GetSante();
		E.IA(A)->Riposter(E.InviteS.Get(), false);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* A = E.Civils[0].Get();
		AHotPointCivil* B = E.Civils[1].Get();
		if (E.Compte == 0 && E.Depuis >= 0.2)
		{
			E.Compte = 1;
			E.IA(B)->Riposter(E.InviteS.Get(), true);
		}
		// Isoler la frappe de la victime du vol avant le premier tir de l'autre civil.
		if (E.Depuis >= 0.4 && E.Depuis < 0.55 && !(E.Compte & 4))
		{
			E.Verifier(E.InviteS->GetSante() == E.SanteDebut, TEXT("T119 aucun dégât avant le contact de la riposte civile"));
			E.Compte |= 4;
		}
		if (E.Depuis >= 0.85 && E.Depuis < 1.15 && !(E.Compte & 8))
		{
			E.Verifier(E.InviteS->GetSante() < E.SanteDebut, TEXT("T119 le coup de poing atteint le joueur avant le tir"));
			E.Compte |= 8;
		}
		E.bFait |= E.GesteC(A).StartsWith(TEXT("RIPOSTE_FRAPPE"));
		if (const AHotPointCivil* CopieB = E.CopieC(B, 300.0))
		{
			TArray<USkeletalMeshComponent*> Morceaux;
			CopieB->GetComponents(Morceaux);
			for (const USkeletalMeshComponent* M : Morceaux)
			{
				E.Compte |= M && M->GetFName() == TEXT("PistoletRiposte") && M->IsVisible() ? 2 : 0;
			}
		}
		if (E.Depuis < 3.5)
		{
			return false;
		}
		E.Verifier(E.InviteS->GetSante() < E.SanteDebut, FString::Printf(TEXT("le coup du volé a porté (santé %.0f → %.0f)"), E.SanteDebut, E.InviteS->GetSante()));
		E.Verifier((E.Compte & 12) == 12, TEXT("T119 contrôle avant et après le contact"));
		E.Verifier(E.bFait, TEXT("invité : il voit le coup (RIPOSTE_FRAPPE)"));
		E.Verifier(E.TirsCivils >= 1, FString::Printf(TEXT("l'autre a tiré : %d coup(s) de feu entendus par la ville"), E.TirsCivils));
		E.Verifier((E.Compte & 2) != 0, TEXT("invité : le pistolet est dans sa main pendant la riposte"));
		E.Verifier(E.IA(A) && E.IA(A)->GetMode() == EHotPointModeCivil::Fuite, TEXT("après la riposte, il fuit (puis appellera)"));
		return true;
	}});

	Etapes.Add({TEXT("téléphone arraché pendant l'appel : appel coupé ; sans téléphone, pas d'appel"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Actes.Reset();
		E.Appels = 0;
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
		AHotPointCivil* A = E.Poser(TEXT("CIVIL_01"), FVector(150.f, 0.f, 0.f), 180.f);
		AHotPointCivil* B = E.Poser(TEXT("CIVIL_06"), FVector(0.f, 500.f, 0.f), 270.f);
		E.IA(A)->ReagirPourEssai(EHotPointModeCivil::Appel, E.Sol(), 4.f);
		E.IA(B)->ReagirPourEssai(EHotPointModeCivil::Appel, E.Sol(), 4.f);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* A = E.Civils[0].Get();
		AHotPointCivil* B = E.Civils[1].Get();
		if (E.Compte == 0 && E.Depuis >= 0.5)
		{
			E.Compte = 1;
			E.Verifier(A && A->GetEtat() == EHotPointEtatCivil::Appel, TEXT("il appelle la police"));
			E.Verifier(A && A->DonnerInfoInteraction(E.InviteS.Get()).bDisponible, TEXT("« E — Arracher le téléphone » proposé au bandit"));
			A->Interagir(E.InviteS.Get());
		}
		if (E.Depuis < 5.5)
		{
			return false;
		}
		E.Verifier(E.Appels == 0, FString::Printf(TEXT("appel coupé : aucun appel abouti (%d)"), E.Appels));
		E.Verifier(A && !A->PeutAppeler(), TEXT("il n'a plus de téléphone"));
		E.Verifier(E.NombreActes(TEXT("VOL_CIVIL_ARRACHE")) == 1, TEXT("chaleur : VOL_CIVIL_ARRACHE"));
		E.Verifier(B && E.IA(B) && E.IA(B)->GetMode() != EHotPointModeCivil::Appel && !B->PeutAppeler(), TEXT("sans téléphone (CIVIL_06), il n'appelle pas"));
		return true;
	}});

	Etapes.Add({TEXT("un appel abouti : la piste reçoit le témoin et sa source"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Appels = 0;
		AHotPointCivil* A = E.Poser(TEXT("CIVIL_02"), FVector(600.f, 0.f, 0.f), 180.f);
		E.IA(A)->ReagirPourEssai(EHotPointModeCivil::Appel, E.Sol(), 1.5f);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		E.Verifier(E.Appels == 1 && E.DerniereSource == TEXT("TEMOIN"), FString::Printf(TEXT("OnTemoinAppel ×%d, source %s"), E.Appels, *E.DerniereSource.ToString()));
		return true;
	}});

	Etapes.Add({TEXT("caché, couché : ils se relèvent et fuient ; le curieux filme, vu chez l'invité"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Poser(TEXT("CIVIL_01"), FVector(600.f, 0.f, 0.f), 180.f);
		E.Poser(TEXT("CIVIL_12"), FVector(600.f, 400.f, 0.f), 180.f);
		E.Poser(TEXT("CIVIL_13"), FVector(900.f, -400.f, 0.f), 180.f);
		E.IA(E.Civils[0].Get())->ReagirPourEssai(EHotPointModeCivil::Cache, E.Sol(), 1.f);
		E.IA(E.Civils[1].Get())->ReagirPourEssai(EHotPointModeCivil::Couche, E.Sol(), 1.f);
		E.IA(E.Civils[2].Get())->ReagirPourEssai(EHotPointModeCivil::Curieux, E.Sol(), 8.f);
	}, [](FHotPointTM2Essai& E)
	{
		for (int32 I = 0; I < 2; ++I)
		{
			const AHotPointCivilIA* IA = E.IA(E.Civils[I].Get());
			E.Compte |= IA && IA->GetMode() == EHotPointModeCivil::Fuite ? (1 << I) : 0;
		}
		E.Compte |= E.GesteC(E.Civils[2].Get()).StartsWith(TEXT("CURIEUX")) ? 4 : 0;
		E.Compte |= E.Civils[2].IsValid() && E.Civils[2]->GetEtat() == EHotPointEtatCivil::Curieux ? 8 : 0;
		if (E.Depuis < 14.0)
		{
			return false;
		}
		E.Verifier((E.Compte & 1) != 0, TEXT("caché : il se relève et fuit"));
		E.Verifier((E.Compte & 2) != 0, TEXT("couché : il se relève et fuit"));
		E.Verifier(E.IA(E.Civils[0].Get()) && E.IA(E.Civils[0].Get())->AppelPrevu(), TEXT("… puis il appellera (il a un téléphone)"));
		E.Verifier((E.Compte & 8) != 0, TEXT("le curieux : état Curieux (la piste le lit)"));
		E.Verifier((E.Compte & 4) != 0, TEXT("invité : le curieux filme (CURIEUX)"));
		return true;
	}});

	Etapes.Add({TEXT("contagion : la panique gagne une partie des voisins"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		AHotPointCivil* Source = E.Poser(TEXT("CIVIL_01"), FVector(1200.f, 0.f, 0.f), 0.f);
		E.Attendre(Source);
		for (int32 I = 0; I < 12; ++I)
		{
			const FVector Ici = FVector(1200.f, 0.f, 0.f) + FRotator(0.f, 30.f * I, 0.f).Vector() * (300.f + 40.f * (I % 3));
			AHotPointCivil* Temoin = E.Poser(I % 2 ? TEXT("CIVIL_02") : TEXT("CIVIL_12"), Ici, 30.f * I);
			E.Attendre(Temoin);
			if (AHotPointCivilIA* IA = E.IA(Temoin)) { IA->FixerGrainePourEssai(13 + I * 7919); }
		}
		E.Foule()->Contagion(Source, Source->GetActorLocation(), nullptr);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		int32 Fuient = 0;
		TSet<double> Departs;
		for (int32 I = 1; I < E.Civils.Num(); ++I)
		{
			const AHotPointCivilIA* IA = E.IA(E.Civils[I].Get());
			if (IA && IA->GetMode() == EHotPointModeCivil::Fuite)
			{
				++Fuient;
				Departs.Add(E.Civils[I]->GetGeste().DebutS);
			}
		}
		E.Verifier(Departs.Num() > 1, TEXT("Les témoins ne prennent pas tous la fuite à la même image"));
		E.Verifier(Fuient >= 1 && Fuient <= 11, FString::Printf(TEXT("%d voisins sur 12 suivent la panique (part 0,5 : jamais tous, jamais aucun)"), Fuient));
		return true;
	}});

	Etapes.Add({TEXT("témoins gardés : loin des joueurs, un témoin qui va appeler reste, un passant calme est retiré"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		AHotPointCivil* A = E.Poser(TEXT("CIVIL_01"), FVector(-20000.f, 0.f, 0.f), 0.f);
		E.Poser(TEXT("CIVIL_02"), FVector(-20000.f, 400.f, 0.f), 0.f);
		E.IA(A)->ReagirPourEssai(EHotPointModeCivil::Appel, E.Sol(), 60.f);
		E.Foule()->DefinirAuto(true);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 1.5)
		{
			return false;
		}
		E.Foule()->DefinirAuto(false);
		E.Verifier(E.Civils[0].IsValid(), TEXT("le témoin qui appelle n'est pas retiré"));
		E.Verifier(!E.Civils[1].IsValid(), TEXT("le passant calme, loin et hors de vue, est retiré"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2ViolenceTest, "HotPoint.TM2.Violence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2ViolenceTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireViolence);
}

// ============================================================================================================
// HotPoint.TM2.Vie : banc, rencontre, corps trouvé, distributeur, « À terre ! », alarme, nuit
// ============================================================================================================

static void HotPointTM2ConstruireVie(FHotPointTM2Essai& Essai, TArray<FHotPointTM2Etape>& Etapes)
{
	Etapes.Add(HotPointTM2Prets());

	Etapes.Add({TEXT("banc : il va s'asseoir, y reste, se lève et rend la place"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Foule()->AjouterScenePourEssai(E.Sol() + FVector(600.f, 0.f, 0.f), 180.f, TEXT("BANC"));
		AHotPointCivil* S = E.Poser(TEXT("CIVIL_09"), FVector(600.f, -500.f, 0.f), 0.f);
		E.bFait = E.IA(S)->ChercherScene();
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		AHotPointCivilIA* IA = E.IA(S);
		if (!S || !IA)
		{
			E.Verifier(false, TEXT("le civil du banc existe"));
			return true;
		}
		const FVector Place = E.Foule()->GetScenes().Last().Place;
		if (E.Compte == 0)
		{
			if (!(S->GetEtat() == EHotPointEtatCivil::Activite && S->GetGeste().Groupe == TEXT("BANC")) && E.Depuis < 15.0)
			{
				return false;
			}
			E.Verifier(E.bFait, TEXT("une place de banc réservée"));
			E.Verifier(S->GetGeste().Groupe == TEXT("BANC"), TEXT("assis sur le banc (BANC)"));
			E.Verifier(FVector::Dist2D(S->GetActorLocation(), Place) < 60.f, FString::Printf(TEXT("à sa place (%.0f cm)"), FVector::Dist2D(S->GetActorLocation(), Place)));
			E.Verifier(S->GetCharacterMovement()->MovementMode == MOVE_None, TEXT("immobile tant qu'il est assis"));
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.Depuis - E.T0 < 1.5)
			{
				return false;
			}
			E.Verifier(E.GesteC(S).StartsWith(TEXT("BANC")), FString::Printf(TEXT("invité : assis (%s)"), *E.GesteC(S)));
			IA->FinirModePourEssai();
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Compte == 2)
		{
			if (E.Depuis - E.T0 < 0.6)
			{
				return false;
			}
			E.Verifier(S->GetGeste().bFin && S->GetGeste().Groupe == TEXT("BANC"), TEXT("il se lève (FIN du banc)"));
			E.Compte = 3;
			return false;
		}
		if (IA->GetMode() != EHotPointModeCivil::Promenade && E.Depuis - E.T0 < 8.0)
		{
			return false;
		}
		E.Verifier(IA->GetMode() == EHotPointModeCivil::Promenade, TEXT("il repart"));
		E.Verifier(!E.Foule()->GetScenes().Last().Occupant.IsValid(), TEXT("la place est rendue"));
		return true;
	}});

	Etapes.Add({TEXT("rencontre : deux passants proches se saluent ensemble (même salut, même instant)"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Poser(TEXT("CIVIL_01"), FVector(700.f, 0.f, 0.f), 90.f);
		E.Poser(TEXT("CIVIL_05"), FVector(700.f, 110.f, 0.f), 270.f);
		// deux passants qui se croisent à 1,1 m (en promenade dès leur arrivée)
		E.Foule()->ForcerRencontresPourEssai();
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* A = E.Civils[0].Get();
		AHotPointCivil* B = E.Civils[1].Get();
		if (E.Depuis < 1.0)
		{
			return false;
		}
		E.Verifier(E.IA(A) && E.IA(B) && E.IA(A)->GetMode() == EHotPointModeCivil::Discussion && E.IA(B)->GetMode() == EHotPointModeCivil::Discussion, TEXT("ils s'arrêtent parler"));
		E.Verifier(A && B && A->GetGeste().Graine == B->GetGeste().Graine && FMath::IsNearlyEqual(A->GetGeste().DebutS, B->GetGeste().DebutS), TEXT("même graine, même instant"));
		E.Verifier(A && B && E.GesteC(A) == E.GesteC(B), FString::Printf(TEXT("invité : le même geste pour les deux (%s, %s)"), *E.GesteC(A), *E.GesteC(B)));
		return true;
	}});

	Etapes.Add({TEXT("corps trouvé : un passant qui voit un corps fuit et appellera (CORPS_TROUVE) ; chaleur CIVIL_TUE"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Actes.Reset();
		AHotPointCivil* M = E.Poser(TEXT("CIVIL_03"), FVector(800.f, 0.f, 0.f), 0.f);
		M->TakeDamage(500.f, FDamageEvent(), E.InviteS->GetController(), E.InviteS.Get());
		E.Attendre(E.Poser(TEXT("CIVIL_12"), FVector(800.f, -700.f, 0.f), 90.f));
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		const AHotPointCivilIA* IA = E.IA(E.Civils[1].Get());
		E.Verifier(IA && IA->GetMode() == EHotPointModeCivil::Fuite, TEXT("il a vu le corps : il fuit"));
		E.Verifier(IA && IA->AppelPrevu() && IA->GetSourceProchainAppel() == TEXT("CORPS_TROUVE"), TEXT("… puis il appellera : CORPS_TROUVE"));
		E.Verifier(E.NombreActes(TEXT("CIVIL_TUE")) == 1, TEXT("chaleur : CIVIL_TUE pour le tueur"));
		return true;
	}});

	Etapes.Add({TEXT("distributeur : un passant retire 10 s ; un bandit resté derrière lui voit le code ; il repart"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("COUTEAU"));
		E.Machine = UHotPointDistributeurs::Get(E.S())->Poser(TEXT("ESSAI_DAB_1"), TEXT("ESSAI_GRAPPE_1"), NAME_None,
			FTransform(FRotator(0.f, 180.f, 0.f), E.Sol() + FVector(900.f, 0.f, 0.f)), TEXT("Essai"));
		E.Poser(TEXT("CIVIL_01"), FVector(650.f, 250.f, 0.f), 0.f);
		E.CodesDebut = E.Codes();
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		AHotPointCivilIA* IA = E.IA(S);
		if (!S || !IA)
		{
			E.Verifier(false, TEXT("le civil existe"));
			return true;
		}
		if (E.Compte == 0)
		{
			if (IA->GetMode() != EHotPointModeCivil::Distributeur && E.Depuis < 10.0)
			{
				return false;
			}
			E.Verifier(IA->GetMode() == EHotPointModeCivil::Distributeur && S->GetGeste().Groupe == TEXT("DISTRIBUTEUR"), TEXT("il s'arrête retirer (DISTRIBUTEUR)"));
			// le bandit se poste derrière lui, hors de son champ (T06d D8 : 2 m, 120°)
			const FVector Derriere = S->GetActorLocation() - S->GetActorForwardVector() * 140.f - FVector(0.f, 0.f, 90.f);
			E.Placer(E.InviteS.Get(), Derriere, S->GetActorRotation().Yaw);
			E.Placer(E.InviteC.Get(), Derriere, S->GetActorRotation().Yaw);
			E.Compte = 1;
			return false;
		}
		E.bFait |= E.GesteC(S).StartsWith(TEXT("DISTRIBUTEUR"));
		if (IA->GetMode() == EHotPointModeCivil::Distributeur && E.Depuis < 25.0)
		{
			return false;
		}
		E.Verifier(E.bFait, TEXT("invité : le geste du retrait"));
		E.Verifier(S->VientDeRetirer(), TEXT("il a retiré (sa carte est dans son portefeuille)"));
		E.Verifier(E.Codes() == E.CodesDebut + 1, FString::Printf(TEXT("le bandit resté derrière lui a vu le code (%d → %d)"), E.CodesDebut, E.Codes()));
		E.Verifier(IA->GetMode() == EHotPointModeCivil::Promenade, TEXT("il repart"));
		return true;
	}});

	Etapes.Add({TEXT("distributeur : un bandit devant lui, il renonce"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Machine = UHotPointDistributeurs::Get(E.S())->Poser(TEXT("ESSAI_DAB_2"), TEXT("ESSAI_GRAPPE_2"), NAME_None,
			FTransform(FRotator(0.f, 180.f, 0.f), E.Sol() + FVector(900.f, 900.f, 0.f)), TEXT("Essai"));
		E.Poser(TEXT("CIVIL_04"), FVector(650.f, 1150.f, 0.f), 0.f);
	}, [](FHotPointTM2Essai& E)
	{
		AHotPointCivil* S = E.Civils[0].Get();
		AHotPointCivilIA* IA = E.IA(S);
		if (!S || !IA)
		{
			E.Verifier(false, TEXT("le civil existe"));
			return true;
		}
		if (E.Compte == 0)
		{
			if (IA->GetMode() != EHotPointModeCivil::Distributeur && E.Depuis < 10.0)
			{
				return false;
			}
			E.Verifier(IA->GetMode() == EHotPointModeCivil::Distributeur, TEXT("il commence à retirer"));
			const FVector Devant = S->GetActorLocation() + S->GetActorForwardVector() * 60.f + S->GetActorRightVector() * 60.f - FVector(0.f, 0.f, 90.f);
			E.Placer(E.InviteS.Get(), Devant, S->GetActorRotation().Yaw + 180.f);
			E.Placer(E.InviteC.Get(), Devant, S->GetActorRotation().Yaw + 180.f);
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 1.5)
		{
			return false;
		}
		E.Verifier(IA->GetMode() != EHotPointModeCivil::Distributeur && !S->VientDeRetirer(), TEXT("un bandit dans son champ : il renonce, sans retirer"));
		return true;
	}});

	Etapes.Add({TEXT("« À terre ! » : couchés tant que le bandit armé reste ; 10 s après son départ, ils se relèvent et fuient"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		E.InviteS->FindComponentByClass<UHotPointArmes>()->ServeurChoisirArme(TEXT("PISTOLET"));
		for (int32 I = 0; I < 4; ++I)
		{
			E.Attendre(E.Poser(I % 2 ? TEXT("CIVIL_02") : TEXT("CIVIL_05"), FVector(500.f + 150.f * I, -300.f + 200.f * I, 0.f), 180.f));
		}
		E.Compte = 0;
	}, [](FHotPointTM2Essai& E)
	{
		if (E.T0 < 0.0 && E.Depuis >= 0.3)
		{
			E.T0 = E.Depuis;
			E.Compte = E.Foule()->OrdreATerre(E.InviteS.Get());
		}
		if (E.Depuis < 4.0)
		{
			return false;
		}
		int32 Couches = 0;
		int32 Fuient = 0;
		for (const TWeakObjectPtr<AHotPointCivil>& C : E.Civils)
		{
			const AHotPointCivilIA* IA = E.IA(C.Get());
			Couches += IA && IA->GetMode() == EHotPointModeCivil::Couche ? 1 : 0;
			Fuient += IA && IA->GetMode() == EHotPointModeCivil::Fuite ? 1 : 0;
		}
		if (!E.bFait)
		{
			E.bFait = true;
			E.Verifier(E.Compte == 4, FString::Printf(TEXT("4 civils obéissent (%d)"), E.Compte));
			E.Verifier(Couches == 4, FString::Printf(TEXT("couchés tant qu'il est là (%d sur 4)"), Couches));
			E.Verifier(E.GesteC(E.Civils[0].Get()).StartsWith(TEXT("COUCHE")), TEXT("invité : couchés (COUCHE)"));
			// le bandit s'en va (40 m)
			E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base + FVector(-4000.f, 0.f, 0.f), 0.f);
			E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base + FVector(-4000.f, 0.f, 0.f), 0.f);
			return false;
		}
		if (Fuient < 4 && E.Depuis < 22.0)
		{
			return false;
		}
		E.Verifier(Fuient == 4, FString::Printf(TEXT("10 s après son départ, ils se relèvent et fuient (%d sur 4)"), Fuient));
		E.Placer(E.InviteS.Get(), HotPointTM2Reseau::Base, 0.f);
		E.Placer(E.InviteC.Get(), HotPointTM2Reseau::Base, 0.f);
		return true;
	}});

	Etapes.Add({TEXT("alarme d'un commerce : ceux qui sont à 25 m réagissent, pas ceux de plus loin"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
		E.Attendre(E.Poser(TEXT("CIVIL_05"), FVector(800.f, 0.f, 0.f), 0.f));
		E.Attendre(E.Poser(TEXT("CIVIL_11"), FVector(800.f, 4000.f, 0.f), 0.f));
		HotPointVille::DiffuserCrime(E.S(), EHotPointTypeCrime::Alarme, E.InviteS.Get(), nullptr, E.Sol() + FVector(1000.f, 0.f, 0.f), NAME_None);
	}, [](FHotPointTM2Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		E.Verifier(E.IA(E.Civils[0].Get()) && E.IA(E.Civils[0].Get())->EstEnAlerte(), TEXT("à 2 m de l'alarme : il réagit"));
		E.Verifier(E.IA(E.Civils[1].Get()) && !E.IA(E.Civils[1].Get())->EstEnAlerte(), TEXT("à 40 m : rien"));
		return true;
	}});

	Etapes.Add({TEXT("la nuit : moins de monde, terrasses fermées ; le jour : tout revient"), [](FHotPointTM2Essai& E)
	{
		E.ToutRetirer();
	}, [](FHotPointTM2Essai& E)
	{
		UHotPointHorloge* Horloge = UHotPointHorloge::Get(E.S());
		UHotPointFoule* Foule = E.Foule();
		if (!Horloge || !Foule)
		{
			E.Verifier(false, TEXT("horloge et foule"));
			return true;
		}
		const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
		Horloge->ForcerHeurePourTest(3.f);
		E.Verifier(Foule->EstNuit(), TEXT("3 h : la nuit"));
		E.Verifier(Foule->CibleParJoueur() == FMath::RoundToInt(F.par_joueur * F.densite_nuit) && Foule->Plafond() == FMath::RoundToInt(F.plafond * F.densite_nuit),
			FString::Printf(TEXT("la nuit : %d par joueur, %d au plus"), Foule->CibleParJoueur(), Foule->Plafond()));
		E.Verifier(!Foule->TerrassesOuvertes(), TEXT("la nuit : terrasses fermées"));
		Horloge->ForcerHeurePourTest(14.f);
		E.Verifier(!Foule->EstNuit() && Foule->TerrassesOuvertes() && Foule->CibleParJoueur() == F.par_joueur, TEXT("14 h : le jour, terrasses ouvertes"));
		Horloge->ForcerHeurePourTest(-1.f);
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2VieTest, "HotPoint.TM2.Vie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2VieTest::RunTest(const FString& Parameters)
{
	return HotPointTM2Demarrer(this, false, false, &HotPointTM2ConstruireVie);
}

// ============================================================================================================
// HotPoint.TM2.Solo : une partie seule (même code que l'hôte : le jeu solo décide et affiche)
// ============================================================================================================

class FHotPointTM2SoloCommande : public IAutomationLatentCommand
{
public:
	explicit FHotPointTM2SoloCommande(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (DebutReel < 0.0)
		{
			DebutReel = Maintenant;
		}
		UWorld* Monde = nullptr;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			if (Contexte.WorldType == EWorldType::PIE && Contexte.World() && Contexte.World()->GetNetMode() == NM_Standalone)
			{
				Monde = Contexte.World();
			}
		}
		if (!Monde || !Monde->HasBegunPlay())
		{
			if (Maintenant - DebutReel > 120.0)
			{
				Test->AddError(TEXT("La partie solo n'est pas prête après 120 s"));
				return true;
			}
			return false;
		}
		UHotPointFoule* Foule = UHotPointFoule::Get(Monde);
		APlayerController* PC = Monde->GetFirstPlayerController();
		APawn* Joueur = PC ? PC->GetPawn() : nullptr;
		if (!Foule || !Joueur)
		{
			return false;
		}
		if (Etape == 0)
		{
			Foule->DefinirAuto(false);
			Civil = Foule->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, Joueur->GetActorLocation() + FVector(600.f, 0.f, -90.f), 180.f);
			AHotPointCivilIA* IA = Civil.IsValid() ? Cast<AHotPointCivilIA>(Civil->GetController()) : nullptr;
			Test->TestNotNull(TEXT("solo : un civil posé, avec son cerveau"), IA);
			if (!IA)
			{
				return true;
			}
			IA->CommencerActivite(TEXT("TELEPHONE"), 60.f);
			T0 = Maintenant;
			Etape = 1;
			return false;
		}
		if (Etape == 1)
		{
			if (Maintenant - T0 < 2.0)
			{
				return false;
			}
			const UHotPointCivilGestes* G = Civil.IsValid() ? Civil->GetGestes() : nullptr;
			Test->TestTrue(FString::Printf(TEXT("solo : il joue son geste (%s)"), G ? *G->GetGesteJoue().ToString() : TEXT("?")), G && G->GetGesteJoue().ToString().StartsWith(TEXT("TELEPHONE")));
			FHotPointCrime Tir;
			Tir.Type = EHotPointTypeCrime::Tir;
			Tir.Auteur = Joueur;
			Tir.Lieu = Joueur->GetActorLocation();
			UHotPointEvenements::Get(Monde)->DiffuserCrime(Tir);
			T0 = Maintenant;
			Etape = 2;
			return false;
		}
		if (Maintenant - T0 < 2.0)
		{
			return false;
		}
		const AHotPointCivilIA* IA = Civil.IsValid() ? Cast<AHotPointCivilIA>(Civil->GetController()) : nullptr;
		Test->TestTrue(TEXT("solo : il réagit au coup de feu"), IA && IA->EstEnAlerte());
		HotPointTM2Reseau::Ecrire(TEXT("étape « solo : geste joué et réaction au tir » finie"));
		Foule->Retirer(Civil.Get());
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	TWeakObjectPtr<AHotPointCivil> Civil;
	double DebutReel = -1.0;
	double T0 = 0.0;
	int32 Etape = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2SoloTest, "HotPoint.TM2.Solo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM2SoloTest::RunTest(const FString& Parameters)
{
	if (!TestTrue(TEXT("Ouverture du quartier gris"), FEditorFileUtils::LoadMap(HotPointTM2Reseau::CarteQuartier, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_Standalone);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(1);
	Reglages->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2SoloCommande(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM2RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
