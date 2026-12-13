// Essais de la sous-session S8 « armes-tir » (fiche TASKS/T05c-armes-tir.md, partie 6 « Essais »).
//   HotPoint.T05c.Tables       : chaque arme d'Armes.csv a ses lignes de tir et d'affichage ; règles des chiffres ; chaque chemin d'asset se
//                                charge (modèle, pièces, animations, sons, effets) ; les tables livrées sont égales aux CSV
//   HotPoint.T05c.Inventaire   : kit de départ ; 1 et 2 chez l'invité ; sortie chronométrée ; 3e arme = celle en main tombe ; ramasser ;
//                                même arme = balles en réserve ; un policier saisit (scellés) ; trop loin = rien ; butin de fouille
//   HotPoint.T05c.Tir          : chaque arme à feu : dégâts, chute avec la distance, plombs du fusil à pompe, rafale comptée une fois,
//                                précision en visée, munitions lourdes, vitesse du porteur de la mitrailleuse
//   HotPoint.T05c.Reseau       : invité à 50 ms par sens et 1 % de pertes : il tient la gâchette de la mitraillette sur une cible :
//                                aucun tir honnête refusé, touchés au serveur, chargeur prédit = chargeur du serveur, effets chez
//                                l'hôte, marqueurs chez l'invité, rechargement ; l'hôte voit l'arme en main de l'invité
//   HotPoint.T05c.ServeurDedie : la même chose avec un serveur dédié (rien d'affiché au serveur)
//   HotPoint.T05c.Tricheur     : 30 tirs en une image → 1 ; instants inventés → bornés ; arme non portée ; œil à 20 m ; chargeur écrit
//                                chez soi ; ramasser à 10 m ; tirer en rechargeant
//   HotPoint.T05c.Arrivee      : l'invité loin (hors de portée réseau) pendant que l'hôte change d'armes : en revenant, il voit tout juste
//   HotPoint.T05c.Charge14     : 14 tireurs à la mitraillette pendant 5 s : coût du tir au serveur par image et octets reçus par l'invité
//   HotPoint.T05c.MotifRecul   : motif de recul du fusil d'assaut (pack TPS) : le même à chaque rafale, monte, droite puis gauche, moins en visée
//   HotPoint.T05c.Grenades     : le joueur ne porte qu'un fumigène ; frag d'un militaire IA (dégâts, rien derrière un mur) ; choc (étourdi : tir refusé,
//                                vu chez l'invité) ; fumigène lancé par l'invité : nuage chez tous qui coupe la vue, 2e refusé
// Banc réseau recopié de Sac/Tests/HotPointT06sReseauTest.cpp (S6) : carte /Game/Maps/L_Quartier_Proto, mode de jeu remis après.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "AssetToolsModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Factories/DataTableFactory.h"
#include "FileHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "NiagaraSystem.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Sound/SoundBase.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Weapons/HotPointGrenades.h"
#include "Police/HotPointPolice.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSacs.h"
#include "Weapons/HotPointAnimArmes.h"
#include "Weapons/HotPointArmeAuSol.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Equipement/HotPointArmure.h"
#include "Prison/HotPointPrison.h"
#include "Weapons/HotPointArmesVisuel.h"
#include "Weapons/HotPointCibleBalleEssai.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT05c
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 60.0;
	/** Le temps qu'un changement arrive chez l'invité (50 ms par sens, pertes) */
	static constexpr double DelaiReseauS = 1.0;
	/** La dalle du quartier gris (comme S6) */
	static const FVector Base(22000.f, -1000.f, 2.f);
	/** Budgets de la charge à 14 : coût du tir au serveur par image [ms] ; octets reçus par l'invité pendant le feu [octets/s] */
	static constexpr double BudgetMsParImage = 1.0;
	static constexpr double BudgetOctetsParSeconde = 60000.0;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T05c %s"), *Texte);
	}

	/** Appelle une fonction (demande au serveur) par son nom en remplissant ses paramètres (fonctions protégées : comme un client tricheur) */
	static void Appeler(UObject* Cible, const TCHAR* Fonction, TFunctionRef<void(UFunction*, uint8*)> Remplir)
	{
		UFunction* Appel = Cible ? Cible->FindFunction(FName(Fonction)) : nullptr;
		if (!Appel)
		{
			return;
		}
		TArray<uint8> Parametres;
		Parametres.SetNumZeroed(FMath::Max<int32>(1, Appel->ParmsSize));
		for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Parametres.GetData());
		}
		Remplir(Appel, Parametres.GetData());
		Cible->ProcessEvent(Appel, Parametres.GetData());
		for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Parametres.GetData());
		}
	}

	template <typename T>
	static T* Valeur(UFunction* Fonction, uint8* Parametres, const TCHAR* Nom)
	{
		FProperty* P = Fonction->FindPropertyByName(FName(Nom));
		return P ? P->ContainerPtrToValuePtr<T>(Parametres) : nullptr;
	}

	/** Un client tricheur envoie un tir tel qu'il le veut */
	static void TirTricheur(UHotPointArmes* Armes, const FVector& Oeil, const FVector& Direction, double TempsVue, uint16 Numero)
	{
		Appeler(Armes, TEXT("ServeurDemandeTirer"), [&](UFunction* F, uint8* P)
		{
			*Valeur<FVector_NetQuantize>(F, P, TEXT("Oeil")) = Oeil;
			*Valeur<FVector_NetQuantizeNormal>(F, P, TEXT("Direction")) = Direction;
			*Valeur<double>(F, P, TEXT("TempsVue")) = TempsVue;
			*Valeur<uint16>(F, P, TEXT("Numero")) = Numero;
		});
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05cTempsReel);
bool FHotPointT05cTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT05c::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT05cTempsLibre);
bool FHotPointT05cTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT05cRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT05cRemettreMode::Update()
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

class FHotPointT05cEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeC;
	TWeakObjectPtr<AHotPointPersonnage> Hote;    // nul avec un serveur dédié
	TWeakObjectPtr<AHotPointPersonnage> InviteS;
	TWeakObjectPtr<AHotPointPersonnage> InviteC;
	FHotPointLigneJoueur Ligne;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TArray<FHotPointCrime> Crimes;

	// l'étape en cours
	int32 Compte = 0;
	int32 CrimesAvant = 0;
	double T0 = -1.0;
	double Mesure = 0.0;
	int64 OctetsDebut = 0;
	int32 Images = 0;
	TWeakObjectPtr<AHotPointPersonnage> Cible;
	TWeakObjectPtr<AHotPointArmeAuSol> AuSol;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> Poses;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C() const { return MondeC.Get(); }
	static UHotPointArmes* A(const AActor* Pion) { return UHotPointArmes::De(Pion); }

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointT05c::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	double Heure() const { return S() ? S()->GetTimeSeconds() : 0.0; }

	/** La copie chez l'invité d'un acteur du serveur : même classe, près du même endroit */
	template <typename T>
	T* CopieC(const T* Serveur, double Tolerance = 80.0) const
	{
		if (!Serveur || !C())
		{
			return nullptr;
		}
		T* Meilleur = nullptr;
		double MeilleureDistance = Tolerance;
		for (TActorIterator<T> It(C()); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Serveur->GetActorLocation());
			if (D < MeilleureDistance)
			{
				Meilleur = *It;
				MeilleureDistance = D;
			}
		}
		return Meilleur;
	}

	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, const FVector& Regarde) const
	{
		if (!Pion)
		{
			return;
		}
		const FRotator Visee = (Regarde - (SolCm + FVector(0.f, 0.f, Ligne.hauteur_yeux_cm))).Rotation();
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f), FRotator(0.f, Visee.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(Visee);
		}
	}

	/** Un personnage posé par le serveur (bandit), tenu par un contrôleur d'IA si demandé (munitions illimitées : un policier IA) */
	AHotPointPersonnage* Poser(const FVector& SolCm, float LacetDeg, bool bIA)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* Nouveau = S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(),
			FTransform(FRotator(0.f, LacetDeg, 0.f), SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f)), Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = S()->SpawnActor<AHotPointEtatJoueur>();
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			if (bIA)
			{
				if (AAIController* IA = S()->SpawnActor<AAIController>())
				{
					IA->Possess(Nouveau);
				}
			}
			Poses.Add(Nouveau);
		}
		return Nouveau;
	}

	void Camp(AHotPointPersonnage* Pion, EHotPointEquipe Equipe) const
	{
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Pion))
		{
			E->ServeurDefinirEquipe(Equipe);
			E->ServeurDefinirChaleur(0.f);
			E->ServeurDefinirRecherche(false);
		}
	}

	/** Tir du serveur (hôte ou posé) vers un point, maintenant */
	bool TirerVers(AHotPointPersonnage* Tireur, const FVector& Point) const
	{
		FVector Oeil;
		FRotator Regard;
		Tireur->GetActorEyesViewPoint(Oeil, Regard);
		return A(Tireur)->ServeurTirer(Oeil, (Point - Oeil).GetSafeNormal(), S()->GetTimeSeconds());
	}

	int32 Actes(FName Acte, const AActor* Auteur) const
	{
		int32 N = 0;
		for (int32 I = CrimesAvant; I < Crimes.Num(); ++I)
		{
			N += (Crimes[I].Type == EHotPointTypeCrime::Tir && Crimes[I].Acte == Acte && Crimes[I].Auteur == Auteur) ? 1 : 0;
		}
		return N;
	}

	int64 OctetsRecusInvite() const
	{
		const UNetDriver* Pilote = C() ? C()->GetNetDriver() : nullptr;
		const UNetConnection* Lien = Pilote ? Pilote->ServerConnection.Get() : nullptr;
		return Lien ? Lien->InTotalBytes : 0;
	}

	void Remettre(AHotPointPersonnage* Pion) const
	{
		if (UHotPointArmes* Armes = A(Pion))
		{
			Armes->ServeurKitDepart();
		}
		if (UHotPointSante* Sante = Pion ? Pion->GetComposantSante() : nullptr)
		{
			Sante->ServeurRemettreDebout(Sante->GetSanteMax(), nullptr, false);
		}
	}

	void DebutEtapeCommune()
	{
		Compte = 0;
		T0 = -1.0;
		Images = 0;
		CrimesAvant = Crimes.Num();
	}
};

struct FHotPointT05cEtape
{
	FString Nom;
	TFunction<void(FHotPointT05cEssai&)> Debut;
	TFunction<bool(FHotPointT05cEssai&)> Boucle;
};

class FHotPointT05cCommande : public IAutomationLatentCommand
{
public:
	FHotPointT05cCommande(FAutomationTestBase* InTest, bool bInDedie, TFunction<void(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire)), bDedie(bInDedie)
	{
		Essai.Test = InTest;
	}

	virtual bool Update() override
	{
		Essai.Maintenant = FPlatformTime::Seconds();
		if (!bPrepare)
		{
			if (Essai.Maintenant - DebutReel > 120.0)
			{
				Essai.Test->AddError(TEXT("La partie en réseau n'est pas prête après 120 s"));
				return true;
			}
			if (!Trouver() || ++ImagesAttente < 60)
			{
				return false;
			}
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne))
			{
				Essai.Test->AddError(TEXT("Ligne JOUEUR introuvable"));
				return true;
			}
			Essai.Camp(Essai.InviteS.Get(), EHotPointEquipe::Bandit);
			Essai.Camp(Essai.Hote.Get(), EHotPointEquipe::Bandit);
			if (UHotPointPolice* Central = UHotPointPolice::Get(Essai.S()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Essai.S()))
			{
				Canal_ = Canal;
				FHotPointT05cEssai* Cible = &Essai;
				HCrime = Canal->OnCrime.AddLambda([Cible](const FHotPointCrime& Crime) { Cible->Crimes.Add(Crime); });
			}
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
		FHotPointT05cEtape& Etape = Etapes[Index];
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
		++Essai.Images;
		if (Essai.Depuis > HotPointT05c::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointT05c::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointT05cCommande() override
	{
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

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HCrime;
	FHotPointT05cEssai Essai;
	TFunction<void(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>&)> Construire;
	TArray<FHotPointT05cEtape> Etapes;
	bool bDedie = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT05cDemarrer(FAutomationTestBase* Test, bool bDedie, TFunction<void(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>&)> Construire,
	const TCHAR* ModeDeJeu = nullptr)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), HotPointT05c::Carte), FEditorFileUtils::LoadMap(HotPointT05c::Carte, false, false)))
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
	if (ModeDeJeu)
	{
		// PlayInEditorDataTypes.h l.191 : le mode de jeu de cette partie seulement 
		Parametres.GameModeOverride = LoadClass<AGameModeBase>(nullptr, ModeDeJeu);
		Test->TestNotNull(FString::Printf(TEXT("mode de jeu %s"), ModeDeJeu), Parametres.GameModeOverride.Get());
	}

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05cTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05cCommande(Test, bDedie, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05cTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT05cRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

/** Étape commune : l'invité (et l'hôte) sur la dalle, kit de départ reçu chez l'invité */
static FHotPointT05cEtape HotPointT05cPrets()
{
	return { TEXT("kit de départ"), [](FHotPointT05cEssai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointT05c::Base, HotPointT05c::Base + FVector(1000.f, 0.f, 150.f));
		if (E.Hote.IsValid())
		{
			E.Placer(E.Hote.Get(), HotPointT05c::Base + FVector(0.f, 600.f, 0.f), HotPointT05c::Base + FVector(1000.f, 600.f, 150.f));
		}
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		E.Verifier(AS && AS->GetEmplacement(0) == TEXT("COUTEAU") && AS->GetEmplacement(1) == TEXT("PISTOLET") && AS->GetArme() == TEXT("COUTEAU"),
			TEXT("serveur : deux emplacements, couteau en main, pistolet rangé (GAME_DESIGN §6)"));
		E.Verifier(AS && AS->GetChargeur() == 12 && AS->GetReserve() == 24 && AS->GetReserveLourde() == 0, TEXT("serveur : 12 dans le pistolet, 24 légères, 0 lourde"));
		E.Verifier(AC && AC->GetEmplacement(1) == TEXT("PISTOLET") && AC->GetChargeur() == 12 && AC->GetReserve() == 24, TEXT("invité : il reçoit ses armes et ses munitions"));
		return true;
	} };
}

// ============================================================================================================
// 1. Tables
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cTablesTest, "HotPoint.T05c.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT05cTablesTest::RunTest(const FString& Parameters)
{
	const auto Charge = [this](const FString& Chemins, UClass* Classe, const FString& Quoi)
	{
		TArray<FString> Morceaux;
		Chemins.ParseIntoArray(Morceaux, TEXT("|"), true);
		for (FString M : Morceaux)
		{
			M = M.TrimStartAndEnd();
			FString Chemin = M;
			M.Split(TEXT("@"), &Chemin, nullptr);
			UObject* Objet = LoadObject<UObject>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
			TestTrue(FString::Printf(TEXT("%s : %s se charge (%s)"), *Quoi, *Chemin, *Classe->GetName()), Objet && Objet->IsA(Classe));
		}
	};
	for (const FName Nom : HotPointTablesJeu::NomsArmes())
	{
		const FString N = Nom.ToString();
		FHotPointLigneArme L;
		FHotPointLigneArmeTir T;
		FHotPointLigneArmeVisuel V;
		HotPointTablesJeu::TrouverArme(Nom, L);
		if (!TestTrue(FString::Printf(TEXT("%s : une ligne dans Armes_Tir.csv et dans Armes_Visuels.csv"), *N), HotPointArmesDonnees::TrouverTir(Nom, T) && HotPointArmesDonnees::TrouverVisuel(Nom, V)))
		{
			continue;
		}
		const bool bFeu = L.chargeur > 0;
		TestTrue(FString::Printf(TEXT("%s : famille %s (COUTEAU sans chargeur, PISTOLET ou FUSIL avec)"), *N, *V.famille.ToString()),
			bFeu ? (V.famille == TEXT("PISTOLET") || V.famille == TEXT("FUSIL")) : V.famille == TEXT("COUTEAU"));
		TestTrue(FString::Printf(TEXT("%s : mode %s connu"), *N, *T.mode.ToString()), T.mode == TEXT("COUP") || T.mode == TEXT("AUTO") || T.mode == TEXT("POMPE") || T.mode == TEXT("VERROU"));
		TestTrue(FString::Printf(TEXT("%s : nom affiché inventé, sortie entre 0,1 et 1,5 s, 1 à 20 plombs"), *N), !V.nom_affiche.IsEmpty() && T.sortie_s >= 0.1f && T.sortie_s <= 1.5f && T.plombs >= 1 && T.plombs <= 20);
		if (bFeu)
		{
			TestTrue(FString::Printf(TEXT("%s : plus précis en visée qu'à la hanche ; plafond de dispersion au-dessus de l'ouverture d'un tir"), *N),
				T.dispersion_visee_deg <= T.dispersion_hanche_deg && T.dispersion_max_deg >= T.dispersion_par_tir_deg && T.dispersion_retour_deg_s > 0.f);
			TestTrue(FString::Printf(TEXT("%s : visée plus serrée que la vue normale (%.0f°), recul et retour positifs"), *N, T.visee_fov_deg), T.visee_fov_deg < 90.f && T.recul_retour_s > 0.f);
			// le motif de recul (pack TPS/FPS, 13/11) : chaque valeur lisible et bornée, une source, un délai de retour
			{
				TArray<FString> Valeurs;
				T.recul_motif_v.ParseIntoArray(Valeurs, TEXT("|"), true);
				bool bBornes = Valeurs.Num() > 0;
				for (const FString& X : Valeurs) { bBornes &= X.IsNumeric() && FCString::Atof(*X) >= 0.5f && FCString::Atof(*X) <= 1.5f; }
				TArray<FString> ValeursH;
				T.recul_motif_h.ParseIntoArray(ValeursH, TEXT("|"), true);
				bBornes &= ValeursH.Num() > 0;
				for (const FString& X : ValeursH) { bBornes &= X.IsNumeric() && FMath::Abs(FCString::Atof(*X)) <= 1.5f; }
				TestTrue(FString::Printf(TEXT("%s : motif de recul lisible (montée 0,5 à 1,5, côté -1,5 à 1,5), source %s, délai %.2f s, hasard %.0f %%"), *N, *T.recul_source, T.recul_retour_delai_s, T.recul_aleatoire_pct),
					bBornes && !T.recul_source.IsEmpty() && T.recul_retour_delai_s > 0.f && T.recul_retour_delai_s < 1.f && T.recul_aleatoire_pct >= 0.f && T.recul_aleatoire_pct <= 100.f);
			}
			Charge(V.maillage, UObject::StaticClass(), N);
			Charge(V.pieces, UStaticMesh::StaticClass(), N + TEXT(" (pièces)"));
			Charge(V.anim_pose, UAnimSequenceBase::StaticClass(), N);
			Charge(V.anim_visee, UBlendSpace::StaticClass(), N);
			Charge(V.anim_tir + TEXT("|") + V.anim_recharge + TEXT("|") + V.anim_sortie, UAnimSequenceBase::StaticClass(), N);
			Charge(V.son_tir + TEXT("|") + V.son_queue + TEXT("|") + V.son_recharge + TEXT("|") + V.son_recharge_fin + TEXT("|") + V.son_sortie + TEXT("|") + V.son_vide, USoundBase::StaticClass(), N);
			Charge(V.eclair + TEXT("|") + V.traceur, UNiagaraSystem::StaticClass(), N);
			UObject* Modele = LoadObject<UObject>(nullptr, *V.maillage, nullptr, LOAD_NoWarn | LOAD_Quiet);
			TestTrue(FString::Printf(TEXT("%s : le modèle est une carcasse animable (os Grip pour la main)"), *N),
				Cast<USkeletalMesh>(Modele) && Cast<USkeletalMesh>(Modele)->GetRefSkeleton().FindBoneIndex(TEXT("Grip")) != INDEX_NONE);
		}
		else
		{
			Charge(V.maillage, UStaticMesh::StaticClass(), N);
		}
		Charge(V.maillage_etui, UObject::StaticClass(), N + TEXT(" (étui)"));
	}
	FHotPointLigneArmesReglages R;
	if (TestTrue(TEXT("Armes_Reglages.csv : ligne REGLAGES"), HotPointArmesDonnees::TableReglages().TrouverLigne(TEXT("REGLAGES"), &R)))
	{
		Charge(R.impact_beton + TEXT("|") + R.impact_metal + TEXT("|") + R.impact_bois + TEXT("|") + R.impact_verre, UNiagaraSystem::StaticClass(), TEXT("impacts"));
		Charge(R.son_impact_beton + TEXT("|") + R.son_impact_metal + TEXT("|") + R.son_impact_verre + TEXT("|") + R.son_impact_corps + TEXT("|") + R.son_douille + TEXT("|") + R.son_sifflement
			+ TEXT("|") + R.son_touche + TEXT("|") + R.son_touche_a_terre + TEXT("|") + R.son_couteau_air + TEXT("|") + R.son_couteau_touche, USoundBase::StaticClass(), TEXT("sons communs"));
		Charge(R.anim_couteau_coups, UAnimSequenceBase::StaticClass(), TEXT("couteau"));
		TestTrue(TEXT("Arme au sol : portée de ramassage 1 à 4 m, 1 à 10 min avant les scellés"), R.ramasser_portee_cm >= 100.f && R.ramasser_portee_cm <= 400.f && R.au_sol_duree_s >= 60.f && R.au_sol_duree_s <= 600.f);
		TestTrue(TEXT("Visée : souris plus lente en visée, encore plus à la lunette (entre 0,1 et 1)"), R.visee_sensibilite > 0.1f && R.visee_sensibilite <= 1.f && R.lunette_sensibilite > 0.05f && R.lunette_sensibilite <= R.visee_sensibilite);
	}
	FHotPointLigneTir Tir;
	if (TestTrue(TEXT("Tir.csv : ligne TIR"), HotPointTablesJeu::TrouverTir(Tir)))
	{
		TestTrue(TEXT("Bornes qu'un joueur honnête n'atteint pas : œil 3 m au plus loin du serveur, rembobinage 0,5 s (fiche T05c, A4)"), Tir.oeil_tolerance_cm >= 200.f && Tir.rembobinage_max_s >= 0.3f && Tir.rembobinage_max_s <= Tir.historique_s);
	}

	// les tables livrées sont égales aux CSV (les 3 tables d'S8, et Armes et Tir de T03/T05b)
	struct FTable { FHotPointTableCsv* Csv; UScriptStruct* Structure; };
	for (const FTable& T : { FTable{ &HotPointArmesDonnees::TableTir(), HotPointArmesDonnees::StructureTir() }, FTable{ &HotPointArmesDonnees::TableVisuels(), HotPointArmesDonnees::StructureVisuels() },
		FTable{ &HotPointArmesDonnees::TableReglages(), HotPointArmesDonnees::StructureReglages() }, FTable{ &HotPointTablesJeu::Armes(), FHotPointLigneArme::StaticStruct() }, FTable{ &HotPointTablesJeu::Tir(), FHotPointLigneTir::StaticStruct() }, FTable{ &HotPointGrenadesDonnees::Table(), HotPointGrenadesDonnees::Structure() } })
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T.Csv->CheminTable(), nullptr, LOAD_NoWarn);
		const UDataTable* Lue = T.Csv->Charger();
		if (!TestNotNull(FString::Printf(TEXT("Table livrée %s"), T.Csv->CheminTable()), Livree) || !TestNotNull(TEXT("CSV lu"), Lue))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s : mêmes lignes que %s"), T.Csv->CheminTable(), *T.Csv->CheminCsv()), Livree->GetRowNames() == Lue->GetRowNames());
		for (const FName Rangee : Lue->GetRowNames())
		{
			const uint8* RA = Livree->FindRowUnchecked(Rangee);
			const uint8* RB = Lue->FindRowUnchecked(Rangee);
			TestTrue(FString::Printf(TEXT("%s, %s : mêmes valeurs"), T.Csv->CheminTable(), *Rangee.ToString()), RA && RB && T.Structure->CompareScriptStruct(RA, RB, PPF_None));
		}
	}
	return true;
}

/** L'outil : crée ou remplit les tables livrées d'S8 (et met à jour DT_Armes et DT_Tir d'après leurs CSV) */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cMotifReculTest, "HotPoint.T05c.MotifRecul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cMotifReculTest::RunTest(const FString& Parameters)
{
	// le motif du fusil d'assaut (pack TPS : à droite la 1re seconde, puis à gauche), sans hasard : le même à chaque rafale (il s'apprend)
	FHotPointLigneArmeTir T;
	FHotPointLigneArme L;
	if (!TestTrue(TEXT("FUSIL_ASSAUT dans Armes_Tir.csv et Armes.csv"), HotPointArmesDonnees::TrouverTir(TEXT("FUSIL_ASSAUT"), T) && HotPointTablesJeu::TrouverArme(TEXT("FUSIL_ASSAUT"), L)))
	{
		return false;
	}
	T.recul_aleatoire_pct = 0.f;
	const double Intervalle = 1.0 / L.cadence_par_s;
	TArray<FRotator> Rafale1;
	TArray<FRotator> Rafale2;
	FHotPointMotifRecul Motif;
	double Instant = 100.0;
	for (int32 I = 0; I < 20; ++I, Instant += Intervalle) { Rafale1.Add(Motif.Tirer(T, L.cadence_par_s, Instant, 0.f, I)); }
	TestEqual(TEXT("après 4 s sans tirer, le motif repart du 1er tir"), Motif.Rang(T, L.cadence_par_s, Instant + 4.0), 0);
	Instant += 4.0;
	for (int32 I = 0; I < 20; ++I, Instant += Intervalle) { Rafale2.Add(Motif.Tirer(T, L.cadence_par_s, Instant, 0.f, 1000 + I)); }
	bool bMeme = true;
	float Cote = 0.f;
	float CoteMax = 0.f;
	float Montee = 0.f;
	for (int32 I = 0; I < 20; ++I)
	{
		bMeme &= Rafale1[I].Equals(Rafale2[I], 0.001f);
		Montee += Rafale1[I].Pitch;
		Cote += Rafale1[I].Yaw;
		CoteMax = FMath::Max(CoteMax, Cote);
	}
	HotPointT05c::Ecrire(FString::Printf(TEXT("motif du fusil d'assaut sur 20 tirs : montée %.2f°, côté au plus %.2f° à droite puis %.2f° à la fin"), Montee, CoteMax, Cote));
	TestTrue(TEXT("même suite de coups à chaque rafale (sans hasard)"), bMeme);
	TestTrue(TEXT("la visée monte à chaque tir"), Rafale1[0].Pitch > 0.f && Rafale1[19].Pitch > 0.f);
	TestTrue(TEXT("elle part d'abord à droite, puis revient vers la gauche"), Rafale1[0].Yaw > 0.f && Rafale1[19].Yaw < 0.f && Cote < CoteMax);
	TestTrue(TEXT("en visée, moins de recul (recul_visee_pct)"), FHotPointMotifRecul().Tirer(T, L.cadence_par_s, 0.0, 1.f, 1).Pitch < Rafale1[0].Pitch);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cOutilTables, "Atelier.CreerTablesArmes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointT05cOutilTables::RunTest(const FString& Parameters)
{
	struct FTable { FHotPointTableCsv* Csv; UScriptStruct* Structure; };
	for (const FTable& T : { FTable{ &HotPointArmesDonnees::TableTir(), HotPointArmesDonnees::StructureTir() }, FTable{ &HotPointArmesDonnees::TableVisuels(), HotPointArmesDonnees::StructureVisuels() },
		FTable{ &HotPointArmesDonnees::TableReglages(), HotPointArmesDonnees::StructureReglages() }, FTable{ &HotPointTablesJeu::Armes(), FHotPointLigneArme::StaticStruct() }, FTable{ &HotPointTablesJeu::Tir(), FHotPointLigneTir::StaticStruct() }, FTable{ &HotPointGrenadesDonnees::Table(), HotPointGrenadesDonnees::Structure() } })
	{
		const FString Chemin = T.Csv->CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin, nullptr, LOAD_NoWarn);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = T.Structure;
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			continue;
		}
		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée"), *NomAsset, *T.Csv->CheminCsv()), T.Csv->MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
		}
		AddInfo(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return true;
}

// ============================================================================================================
// 2. Inventaire
// ============================================================================================================

static void HotPointT05cConstruireInventaire(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());

	Etapes.Add({ TEXT("touche 2 chez l'invité, sortie chronométrée"), [](FHotPointT05cEssai& E)
	{
		E.A(E.InviteC.Get())->ChoisirEmplacement(1);
	}, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		if (AS->GetArme() != TEXT("PISTOLET") && E.Depuis < 3.0)
		{
			return false;
		}
		if (E.T0 < 0.0)
		{
			E.T0 = E.Heure();
			E.Verifier(AS->GetArme() == TEXT("PISTOLET"), TEXT("serveur : la touche 2 de l'invité sort le pistolet"));
			E.Verifier(!E.TirerVers(E.InviteS.Get(), E.InviteS->GetActorLocation() + E.InviteS->GetActorForwardVector() * 1000.f), TEXT("tout de suite après la sortie : tir refusé (0,35 s de sortie)"));
			return false;
		}
		if (E.Heure() - E.T0 < 0.5)
		{
			return false;
		}
		E.Verifier(E.TirerVers(E.InviteS.Get(), E.InviteS->GetActorLocation() + E.InviteS->GetActorForwardVector() * 1000.f) && AS->GetChargeur() == 11, TEXT("après la sortie : le tir part (11 balles)"));
		return true;
	} });

	Etapes.Add({ TEXT("une 3e arme remplace celle en main, qui tombe"), [](FHotPointT05cEssai& E)
	{
		E.Verifier(E.A(E.InviteS.Get())->ServeurDonnerArme(TEXT("FUSIL_ASSAUT")), TEXT("serveur : le fusil d'assaut est donné"));
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		E.Verifier(AS->GetArme() == TEXT("FUSIL_ASSAUT") && AS->GetEmplacement(1) == TEXT("FUSIL_ASSAUT") && AS->GetEmplacement(0) == TEXT("COUTEAU") && AS->GetChargeur() == 30,
			TEXT("serveur : le fusil remplace le pistolet en main (emplacement 2), chargeur de 30"));
		AHotPointArmeAuSol* Sol = nullptr;
		for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It)
		{
			Sol = It->GetArme() == TEXT("PISTOLET") ? *It : Sol;
		}
		E.AuSol = Sol;
		E.Verifier(Sol && Sol->GetChargeur() == 11 && FVector::Dist2D(Sol->GetActorLocation(), E.InviteS->GetActorLocation()) < 200.f, TEXT("le pistolet tombe à ses pieds avec ses 11 balles"));
		E.Verifier(E.CopieC(Sol, 60.0) != nullptr, TEXT("invité : il voit le pistolet au sol"));
		E.Verifier(E.A(E.InviteC.Get())->GetEmplacement(1) == TEXT("FUSIL_ASSAUT"), TEXT("invité : son emplacement 2 est le fusil"));
		const FHotPointInfoInteraction Info = Sol ? Sol->DonnerInfoInteraction(E.Hote.Get() ? E.Hote.Get() : E.InviteS.Get()) : FHotPointInfoInteraction();
		E.Verifier(Info.bDisponible && Info.Message.ToString().Contains(TEXT("Furet 9")), FString::Printf(TEXT("E sur l'arme au sol : « %s »"), *Info.Message.ToString()));
		return true;
	} });

	Etapes.Add({ TEXT("ramasser : l'arme en main tombe à son tour"), nullptr, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		E.Verifier(E.AuSol.IsValid() && AS->ServeurRamasser(E.AuSol.Get()), TEXT("l'invité ramasse le pistolet"));
		E.Verifier(AS->GetArme() == TEXT("PISTOLET") && AS->GetChargeur() == 11 && AS->GetEmplacement(1) == TEXT("PISTOLET"), TEXT("le pistolet en main, avec ses 11 balles"));
		int32 Fusils = 0;
		for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It)
		{
			Fusils += It->GetArme() == TEXT("FUSIL_ASSAUT") ? 1 : 0;
			E.AuSol = It->GetArme() == TEXT("FUSIL_ASSAUT") ? *It : E.AuSol.Get();
		}
		E.Verifier(Fusils == 1, TEXT("le fusil tombe au sol à sa place"));
		return true;
	} });

	Etapes.Add({ TEXT("même arme, trop loin, saisie par la police"), nullptr, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		// la même arme : ses balles vont dans la réserve
		const int32 Reserve = AS->GetReserve();
		AHotPointArmeAuSol* Pareil = AHotPointArmeAuSol::Poser(E.S(), TEXT("PISTOLET"), 12, E.InviteS->GetActorLocation(), 0.f, nullptr);
		E.Verifier(AS->ServeurRamasser(Pareil) && AS->GetReserve() == Reserve + 12 && AS->GetEmplacement(0) == TEXT("COUTEAU"), TEXT("un pistolet de plus : 12 balles en réserve, rien ne tombe"));
		// trop loin
		AHotPointArmeAuSol* Loin = AHotPointArmeAuSol::Poser(E.S(), TEXT("FUSIL_POMPE"), 6, E.InviteS->GetActorLocation() + FVector(1000.f, 0.f, 0.f), 0.f, nullptr);
		E.Verifier(!AS->ServeurRamasser(Loin) && Loin->EstDisponible(), TEXT("une arme à 10 m : rien"));
		// un policier saisit
		AHotPointPersonnage* Policier = E.Hote.IsValid() ? E.Hote.Get() : E.Poser(HotPointT05c::Base + FVector(0.f, 300.f, 0.f), 0.f, false);
		E.Camp(Policier, EHotPointEquipe::Police);
		UHotPointSacs* Sacs = UHotPointSacs::Get(E.S());
		const int32 Scelles = Sacs ? Sacs->GetScelles().Num() : 0;
		const FHotPointInfoInteraction Info = Loin->DonnerInfoInteraction(Policier);
		E.Placer(Policier, Loin->GetActorLocation() + FVector(-100.f, 0.f, 0.f), Loin->GetActorLocation());
		E.Verifier(E.A(Policier)->ServeurRamasser(Loin) && !IsValid(Loin) && E.A(Policier)->GetEmplacement(1) == TEXT("PISTOLET"), TEXT("le policier saisit le fusil à pompe : il disparaît, le policier ne le porte pas"));
		E.Verifier(Info.Message.ToString().Contains(TEXT("Saisir")), FString::Printf(TEXT("le policier lit « %s »"), *Info.Message.ToString()));
		E.Verifier(!Sacs || Sacs->GetScelles().Num() == Scelles + 1, TEXT("l'arme part aux scellés"));
		E.Camp(Policier, EHotPointEquipe::Bandit);
		return true;
	} });

	Etapes.Add({ TEXT("butin de fouille"), nullptr, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		const int32 Lourde = AS->GetReserveLourde();
		E.Verifier(UHotPointArmes::ServeurRecevoirButin(E.InviteS.Get(), TEXT("MUNITIONS"), TEXT("LOURD"), 50) == 0 && AS->GetReserveLourde() == Lourde + 50, TEXT("boîte de munitions lourdes : +50"));
		const int32 SolsAvant = [&E]() { int32 N = 0; for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It) { ++N; } return N; }();
		E.Verifier(UHotPointArmes::ServeurRecevoirButin(E.InviteS.Get(), TEXT("ARME"), TEXT("FUSIL_PRECISION"), 1) == 0, TEXT("un fusil de précision trouvé"));
		int32 SolsApres = 0;
		for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It)
		{
			++SolsApres;
		}
		E.Verifier(SolsApres == SolsAvant + 1 && AS->GetArme() == TEXT("PISTOLET"), TEXT("deux armes déjà portées : il est posé à ses pieds (il choisit de le prendre)"));
		E.Verifier(AS->GetReserveLourde() == Lourde + 50 + 5, TEXT("avec un chargeur de réserve (5 balles lourdes)"));
		return true;
	} });

	Etapes.Add({ TEXT("arrestation confirmée : armes et gilet perdus, rien ne suit au QG"), nullptr, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		AHotPointArmeAuSol* Fusil = AHotPointArmeAuSol::Poser(E.S(), TEXT("FUSIL_ASSAUT"), 30, E.InviteS->GetActorLocation(), 0.f, nullptr);
		E.Verifier(AS->ServeurRamasser(Fusil) && AS->GetEmplacement(1) == TEXT("FUSIL_ASSAUT"), TEXT("avant : il porte un fusil trouvé"));
		UHotPointArmures* Armures = E.S()->GetSubsystem<UHotPointArmures>();
		UHotPointArmure* Gilet = Armures ? Armures->Assurer(E.InviteS.Get()) : nullptr;
		E.Verifier(Gilet && Gilet->ServeurEquiperGilet(TEXT("GILET_CIVIL_2")), TEXT("avant : il porte un gilet acheté"));
		AHotPointPersonnage* Nouveau = E.Poser(HotPointT05c::Base + FVector(0.f, -600.f, 0.f), 0.f, false);
		// tous les transferts que la prison appelle au retour au QG
		if (UHotPointPrison* Prison = UHotPointPrison::Get(E.S()))
		{
			for (const TFunction<void(AActor*, AActor*)>& Transfert : Prison->TransferAuQG)
			{
				if (Transfert)
				{
					Transfert(E.InviteS.Get(), Nouveau);
				}
			}
		}
		const UHotPointArmes* AN = E.A(Nouveau);
		E.Verifier(AN && AN->GetEmplacement(0) != TEXT("FUSIL_ASSAUT") && AN->GetEmplacement(1) != TEXT("FUSIL_ASSAUT"), TEXT("après : le fusil ne le suit pas (kit de base)"));
		const UHotPointArmure* ApresGilet = UHotPointArmure::De(Nouveau);
		E.Verifier(!ApresGilet || ApresGilet->GetGilet().IsNone(), TEXT("après : le gilet ne le suit pas"));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cInventaireTest, "HotPoint.T05c.Inventaire", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cInventaireTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireInventaire);
}

// ============================================================================================================
// 3. Le tir de chaque arme (serveur)
// ============================================================================================================

/** Une arme : le tireur (hôte) la reçoit et la sort, la cible est posée à `DistanceM`, `NbTirs` tirs au centre ; on lit les dégâts */
static FHotPointT05cEtape HotPointT05cArme(FName Arme, float DistanceM, int32 NbTirs, bool bVisee, TFunction<void(FHotPointT05cEssai&, float, int32)> Controle)
{
	return { FString::Printf(TEXT("%s à %.0f m"), *Arme.ToString(), DistanceM), [Arme, DistanceM, bVisee](FHotPointT05cEssai& E)
	{
		AHotPointPersonnage* Tireur = E.Hote.Get();
		E.Remettre(Tireur);
		// une ligne de tir dégagée sur la dalle (le décor de la carte d'essai peut couper une ligne au-delà de 25 m) : on décale en Y
		FVector Depart = HotPointT05c::Base;
		for (int32 Essai = 0; Essai < 8; ++Essai)
		{
			const FVector D = HotPointT05c::Base + FVector(0.f, (Essai % 2 == 0 ? 1.f : -1.f) * 400.f * ((Essai + 1) / 2), 0.f);
			FHitResult Obstacle;
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(T05cLigneDeTir), false);
			for (TActorIterator<ACharacter> It(E.S()); It; ++It)
			{
				Requete.AddIgnoredActor(*It);
			}
			const FVector Hauteur(0.f, 0.f, 150.f);
			if (!E.S()->LineTraceSingleByChannel(Obstacle, D + Hauteur, D + FVector(DistanceM * 100.f + 100.f, 0.f, 0.f) + Hauteur, ECC_Visibility, Requete))
			{
				Depart = D;
				break;
			}
		}
		E.Placer(Tireur, Depart, Depart + FVector(1000.f, 0.f, 150.f));
		UHotPointArmes* AT = E.A(Tireur);
		AT->ServeurAjouterMunitions(TEXT("LOURD"), 200);
		AT->ServeurDonnerArme(Arme);
		AT->ServeurViser(bVisee);
		if (!E.Cible.IsValid())
		{
			E.Cible = E.Poser(Depart + FVector(DistanceM * 100.f, 0.f, 0.f), 180.f, false);
		}
		E.Remettre(E.Cible.Get());
		E.Placer(E.Cible.Get(), Depart + FVector(DistanceM * 100.f, 0.f, 0.f), Depart);
	}, [Arme, NbTirs, Controle](FHotPointT05cEssai& E)
	{
		AHotPointPersonnage* Tireur = E.Hote.Get();
		UHotPointArmes* AT = E.A(Tireur);
		FHotPointLigneArme L;
		HotPointTablesJeu::TrouverArme(Arme, L);
		if (E.Depuis < 1.0)
		{
			return false; // sortie de l'arme
		}
		if (E.T0 < 0.0)
		{
			E.T0 = E.Heure();
			E.Mesure = E.Cible->GetSante();
		}
		// un tir à la cadence de l'arme (marge 10 %), visé au centre de la cible
		const double Intervalle = 1.1 / FMath::Max(0.1f, L.cadence_par_s);
		if (E.Compte < NbTirs && E.Heure() - E.T0 >= E.Compte * Intervalle)
		{
			E.Verifier(E.TirerVers(Tireur, E.Cible->GetActorLocation() + FVector(0.f, 0.f, 30.f)), FString::Printf(TEXT("%s : tir %d parti"), *Arme.ToString(), E.Compte + 1));
			++E.Compte;
			return false;
		}
		if (E.Compte < NbTirs)
		{
			return false;
		}
		const float Perte = E.Mesure - (E.Cible->EstATerre() ? 0.f : E.Cible->GetSante());
		Controle(E, Perte, AT->GetNbPlombsTouches());
		return true;
	} };
}

static void HotPointT05cConstruireTir(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	Etapes.Add(HotPointT05cArme(TEXT("PISTOLET_LOURD"), 10.f, 2, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(FMath::IsNearlyEqual(Perte, 60.f, 0.5f), FString::Printf(TEXT("pistolet lourd en visée à 10 m : 2 × 30 = 60 (%.1f)"), Perte));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("FUSIL_POMPE"), 3.f, 1, false, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(Perte >= 6 * 7.f - 0.5f && Perte <= 8 * 7.f + 0.5f, FString::Printf(TEXT("fusil à pompe à 3 m : 6 à 8 plombs sur 8 touchent (%.0f dégâts)"), Perte));
		E.Verifier(E.Actes(TEXT("TIR_PISTOLET"), E.Hote.Get()) == 1, TEXT("un seul crime pour les 8 plombs"));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("FUSIL_POMPE"), 15.f, 1, false, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(Perte < 6 * 7.f, FString::Printf(TEXT("fusil à pompe à 15 m : moins de plombs et des dégâts en baisse (%.0f)"), Perte));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("MITRAILLETTE"), 10.f, 10, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(Perte >= 7 * 7.f, FString::Printf(TEXT("mitraillette en visée à 10 m : au moins 7 balles sur 10 (%.0f)"), Perte));
		E.Verifier(E.Actes(TEXT("RAFALE_MITRAILLETTE"), E.Hote.Get()) == 1, FString::Printf(TEXT("une rafale de 10 tirs = un seul acte de chaleur (%d)"), E.Actes(TEXT("RAFALE_MITRAILLETTE"), E.Hote.Get())));
		E.Verifier(E.A(E.Hote.Get())->GetChargeur() == 20 && E.A(E.Hote.Get())->GetReserve() > 0, TEXT("mitraillette : 20 balles légères restent dans le chargeur"));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("MITRAILLETTE"), 22.f, 4, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(Perte < 4 * 7.f && Perte > 0.f, FString::Printf(TEXT("mitraillette à 22 m : les dégâts baissent au-delà de 15 m (%.1f pour 4 tirs)"), Perte));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("FUSIL_ASSAUT"), 25.f, 6, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(Perte >= 50.f, FString::Printf(TEXT("fusil d'assaut en visée à 25 m : au moins 5 balles sur 6 (%.0f)"), Perte));
		E.Verifier(E.A(E.Hote.Get())->GetReserveLourde() > 0 && E.A(E.Hote.Get())->GetChargeur() == 24, TEXT("munitions lourdes : 24 dans le chargeur"));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("MITRAILLEUSE"), 15.f, 5, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		const UHotPointArrestation* Arr = E.Hote->GetArrestation();
		E.Verifier(Perte >= 4 * 9.f, FString::Printf(TEXT("mitrailleuse à 15 m : au moins 4 balles sur 5 (%.0f)"), Perte));
		E.Verifier(!Arr || FMath::IsNearlyEqual(Arr->GetFacteurVitesse(), 0.7f, 0.01f), FString::Printf(TEXT("le porteur de la mitrailleuse va à 70 %% (%.2f)"), Arr ? Arr->GetFacteurVitesse() : -1.f));
	}));
	Etapes.Add(HotPointT05cArme(TEXT("FUSIL_PRECISION"), 40.f, 2, true, [](FHotPointT05cEssai& E, float Perte, int32)
	{
		E.Verifier(E.Hote.IsValid() && (E.Cible->EstATerre() || FMath::IsNearlyEqual(Perte, 110.f, 1.f)), FString::Printf(TEXT("fusil de précision en visée à 40 m : 2 balles, la cible tombe (%.0f)"), Perte));
	}));

	// 3e personne (GAME_DESIGN §3, 12/11) : la caméra à l'épaule (2,5 m derrière, 60 cm à droite) choisit le point ; la balle part de la tête :
	// un mur devant la tête, hors du rayon de la caméra, l'arrête (pas de tir à travers un mur depuis l'épaule)
	Etapes.Add({ TEXT("3e personne : caméra à l'épaule, puis mur devant la tête"), [](FHotPointT05cEssai& E)
	{
		AHotPointPersonnage* Tireur = E.Hote.Get();
		E.Remettre(Tireur);
		FVector Depart = HotPointT05c::Base;
		for (int32 Essai = 0; Essai < 8; ++Essai)
		{
			const FVector D = HotPointT05c::Base + FVector(0.f, (Essai % 2 == 0 ? 1.f : -1.f) * 400.f * ((Essai + 1) / 2), 0.f);
			FHitResult Obstacle;
			FCollisionQueryParams Requete(SCENE_QUERY_STAT(T05cLigneEpaule), false);
			for (TActorIterator<ACharacter> It(E.S()); It; ++It)
			{
				Requete.AddIgnoredActor(*It);
			}
			if (!E.S()->LineTraceSingleByChannel(Obstacle, D + FVector(-300.f, 0.f, 150.f), D + FVector(1100.f, 0.f, 150.f), ECC_Visibility, Requete))
			{
				Depart = D;
				break;
			}
		}
		E.Placer(Tireur, Depart, Depart + FVector(1000.f, 0.f, 150.f));
		UHotPointArmes* AT = E.A(Tireur);
		AT->ServeurDonnerArme(TEXT("PISTOLET_LOURD"));
		AT->ServeurViser(true);
		// une cible neuve (celle de l'étape précédente est tombée sous le fusil de précision)
		if (E.Cible.IsValid())
		{
			E.Cible->Destroy();
		}
		E.Cible = E.Poser(Depart + FVector(1000.f, 0.f, 0.f), 180.f, false);
		E.Placer(E.Cible.Get(), Depart + FVector(1000.f, 0.f, 0.f), Depart);
		// les autres personnages (l'invité, posé près du tireur) loin du rayon de la caméra à l'épaule : il passe à leur place, à droite
		int32 Ecartes = 0;
		for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
		{
			if (*It != Tireur && *It != E.Cible.Get())
			{
				E.Placer(*It, Depart + FVector(0.f, -2500.f - 300.f * Ecartes++, 0.f), Depart);
			}
		}
	}, [](FHotPointT05cEssai& E)
	{
		static TWeakObjectPtr<AHotPointCibleBalleEssai> Mur;
		AHotPointPersonnage* Tireur = E.Hote.Get();
		UHotPointArmes* AT = E.A(Tireur);
		if (E.Depuis < 1.0)
		{
			return false; // sortie de l'arme
		}
		const FVector Tete = UHotPointArmes::PointDeTir(Tireur);
		const FVector Camera = Tete + FVector(-250.f, 60.f, 10.f);
		const FVector Vise = E.Cible->GetActorLocation() + FVector(0.f, 0.f, 30.f);
		const auto TirerDeLEpaule = [&]()
		{
			return AT->ServeurTirer(Camera, (Vise - Camera).GetSafeNormal(), E.S()->GetTimeSeconds());
		};
		if (E.T0 < 0.0)
		{
			E.Mesure = E.Cible->GetSante();
			const int32 Arretes = AT->GetNbPlombsArretesTete();
			const int32 TouchesAvant = AT->GetNbPlombsTouches();
			E.Verifier(TirerDeLEpaule(), TEXT("3e personne : tir parti de la caméra à l'épaule (2,6 m de la tête)"));
			const float Perte = E.Mesure - E.Cible->GetSante();
			const UHotPointSante* SanteCible = E.Cible->GetComposantSante();
			HotPointT05c::Ecrire(FString::Printf(TEXT("3e personne, ligne dégagée : cible à terre %d, intouchable %d, santé %.0f/%.0f, plombs touchés %d, perte %.1f, caméra à %.0f cm de la tête"),
				E.Cible->EstATerre() ? 1 : 0, SanteCible && SanteCible->EstIntouchable() ? 1 : 0, SanteCible ? SanteCible->GetSante() : -1.f, SanteCible ? SanteCible->GetSanteMax() : -1.f,
				AT->GetNbPlombsTouches() - TouchesAvant, Perte, FVector::Dist(Camera, Tete)));
			E.Verifier(FMath::IsNearlyEqual(Perte, 30.f, 0.5f) && AT->GetNbPlombsArretesTete() == Arretes, FString::Printf(TEXT("3e personne, ligne dégagée : la cible à 10 m perd 30 (%.1f)"), Perte));
			// le mur : un bloc de 20 × 40 × 40 cm, 60 cm devant la tête ; le rayon de la caméra passe 45 cm à sa droite
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Mur = E.S()->SpawnActor<AHotPointCibleBalleEssai>(Tete + FVector(60.f, 0.f, 0.f), FRotator::ZeroRotator, Param);
			if (Mur.IsValid() && Cube)
			{
				Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Mur->SetActorScale3D(FVector(0.2f, 0.4f, 0.4f));
				Mur->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			}
			E.Verifier(Mur.IsValid() && Cube, TEXT("mur posé devant la tête"));
			E.Mesure = E.Cible->GetSante();
			E.Compte = AT->GetNbPlombsArretesTete();
			E.T0 = E.Heure();
			return false;
		}
		if (E.Heure() - E.T0 < 1.0)
		{
			return false; // cadence du pistolet lourd
		}
		FHitResult Rayon;
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(T05cRayonCamera), false, Tireur);
		FHitResult DeLaTete;
		const bool bTeteBloquee = E.S()->LineTraceSingleByChannel(DeLaTete, Tete, Vise, ECC_Visibility, Requete);
		HotPointT05c::Ecrire(FString::Printf(TEXT("mur devant la tête : de la tête vers la cible, le premier obstacle est %s à %.0f cm ; mur à %s"),
			bTeteBloquee ? *GetNameSafe(DeLaTete.GetActor()) : TEXT("rien"), bTeteBloquee ? DeLaTete.Distance : 0.f, Mur.IsValid() ? *(Mur->GetActorLocation() - Tete).ToString() : TEXT("absent")));
		const bool bCameraVoit = !E.S()->LineTraceSingleByChannel(Rayon, Camera, Vise, ECC_Visibility, Requete) || Rayon.GetActor() == E.Cible.Get();
		E.Verifier(bCameraVoit, TEXT("la caméra à l'épaule voit toujours la cible (le mur n'est pas sur son rayon)"));
		E.Verifier(TirerDeLEpaule(), TEXT("3e personne : 2e tir parti"));
		const float Perte = E.Mesure - E.Cible->GetSante();
		HotPointT05c::Ecrire(FString::Printf(TEXT("mur devant la tête : perte de la cible %.1f, balles reçues par le mur %d, plombs arrêtés depuis la tête %d"),
			Perte, Mur.IsValid() ? Mur->NbBalles : -1, AT->GetNbPlombsArretesTete() - E.Compte));
		E.Verifier(Perte <= 0.f, TEXT("mur devant la tête : la cible n'est pas touchée (pas de tir à travers un mur depuis l'épaule)"));
		E.Verifier(Mur.IsValid() && Mur->NbBalles == 1 && AT->GetNbPlombsArretesTete() == E.Compte + 1, TEXT("la balle s'arrête dans le mur (il la reçoit)"));
		if (Mur.IsValid())
		{
			Mur->Destroy();
		}
		AT->ServeurViser(false);
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cTirTest, "HotPoint.T05c.Tir", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cTirTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireTir);
}

// ============================================================================================================
// 4 et 5. L'invité tient la gâchette (hôte d'écoute, puis serveur dédié)
// ============================================================================================================

static void HotPointT05cConstruireReseau(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	Etapes.Add({ TEXT("mitraillette donnée, cible posée"), [](FHotPointT05cEssai& E)
	{
		E.Cible = E.Poser(HotPointT05c::Base + FVector(1000.f, 0.f, 0.f), 180.f, false);
		E.Placer(E.InviteS.Get(), HotPointT05c::Base, E.Cible->GetActorLocation() + FVector(0.f, 0.f, 30.f));
		E.A(E.InviteS.Get())->ServeurDonnerArme(TEXT("MITRAILLETTE"));
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS + 0.5)
		{
			return false;
		}
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		E.Verifier(AC->GetArme() == TEXT("MITRAILLETTE") && AC->GetChargeurPredit() == 30, TEXT("invité : la mitraillette en main, 30 balles"));
		// l'hôte (s'il y en a un) voit la mitraillette dans la main de l'invité, et son corps tient l'arme
		if (E.Hote.IsValid())
		{
			AHotPointPersonnage* InviteChezHote = E.InviteS.Get();
			UHotPointArmesVisuel* V = E.A(InviteChezHote)->GetVisuel();
			USceneComponent* EnMain = V ? V->GetArmeEnMainTP() : nullptr;
			E.Verifier(EnMain && EnMain->GetAttachSocketName() == TEXT("HandGrip_R") && EnMain->GetAttachParent() == InviteChezHote->GetMesh(), TEXT("hôte : la mitraillette dans la main droite de l'invité (HandGrip_R)"));
			E.Verifier(Cast<UHotPointAnimArmes>(InviteChezHote->GetMesh()->GetAnimInstance()) != nullptr && V->GetCorpsSource() != nullptr, TEXT("hôte : le corps de l'invité tient l'arme (animation des armes, corps source caché)"));
			E.Verifier(V->GetArmeEtuiTP() != nullptr, TEXT("hôte : le couteau de l'invité est à son fourreau"));
		}
		else
		{
			E.Verifier(E.A(E.InviteS.Get())->GetVisuel() == nullptr, TEXT("serveur dédié : rien d'affiché"));
		}
		// chez l'invité : ses bras à la 1re personne, vus de lui seul
		UHotPointArmesVisuel* VC = AC->GetVisuel();
		E.Verifier(VC && VC->GetBrasFP() && VC->GetBrasFP()->bOnlyOwnerSee, TEXT("invité : ses bras et son arme à la 1re personne, vus de lui seul"));
		return true;
	} });

	Etapes.Add({ TEXT("gâchette tenue 1,2 s"), [](FHotPointT05cEssai& E)
	{
		E.Mesure = E.Cible->GetSante();
		E.Compte = E.A(E.InviteS.Get())->GetNbTirs();
		// le joueur vise lui-même la cible qu'il voit (la rotation du contrôleur n'est pas envoyée du serveur au client), une fois
		AHotPointPersonnage* CibleC = E.CopieC(E.Cible.Get(), 120.0);
		if (CibleC && E.InviteC->GetController())
		{
			FVector Oeil;
			FRotator Regard;
			E.InviteC->GetActorEyesViewPoint(Oeil, Regard);
			E.InviteC->GetController()->SetControlRotation((CibleC->GetActorLocation() + FVector(0.f, 0.f, 30.f) - Oeil).Rotation());
		}
		E.Verifier(CibleC != nullptr, TEXT("invité : il voit la cible"));
		E.A(E.InviteC.Get())->Gachette(true);
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < 1.2)
		{
			// la visée suit la cible (elle ne bouge pas)
			return false;
		}
		E.A(E.InviteC.Get())->Gachette(false);
		if (E.Depuis < 1.2 + HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		const int32 Tirs = AS->GetNbTirs() - E.Compte;
		const float Perte = E.Mesure - (E.Cible->EstATerre() ? 0.f : E.Cible->GetSante());
		HotPointT05c::Ecrire(FString::Printf(TEXT("rafale de l'invité : %d tirs au serveur, %d refusés, perte de la cible %.0f, chargeur serveur %d, prédit %d, effets chez lui %d, touches confirmées %d"),
			Tirs, AS->GetNbTirsRefuses(), Perte, AS->GetChargeur(), AC->GetChargeurPredit(), AC->GetVisuel() ? AC->GetVisuel()->GetNbEffetsTir() : -1, AC->GetNbTouchesConfirmees()));
		E.Verifier(Tirs >= 10 && Tirs <= 13, FString::Printf(TEXT("10 tirs/s pendant 1,2 s : %d tirs partis au serveur"), Tirs));
		E.Verifier(AS->GetNbTirsRefuses() == 0, FString::Printf(TEXT("aucun tir honnête refusé malgré le retard et les pertes (%d)"), AS->GetNbTirsRefuses()));
		E.Verifier(Perte >= 0.45f * Tirs * 7.f, FString::Printf(TEXT("à la hanche, sans compenser le recul : au moins 45 %% des balles touchent la cible à 10 m (%.0f)"), Perte));
		E.Verifier(AC->GetChargeurPredit() == AS->GetChargeur() && AC->GetChargeur() == AS->GetChargeur(), TEXT("le chargeur prédit chez l'invité est celui du serveur"));
		E.Verifier(AC->GetVisuel() && AC->GetVisuel()->GetNbEffetsTir() >= Tirs, TEXT("invité : chaque tir vu et entendu tout de suite (prédit)"));
		E.Verifier(AC->GetNbTouchesConfirmees() > 0, TEXT("invité : les touches confirmées par le serveur (marqueur)"));
		if (E.Hote.IsValid())
		{
			UHotPointArmesVisuel* VH = E.A(E.InviteS.Get())->GetVisuel();
			E.Verifier(VH && VH->GetNbEffetsTir() >= Tirs * 8 / 10, FString::Printf(TEXT("hôte : il voit les tirs de l'invité (%d effets, envoi non fiable)"), VH ? VH->GetNbEffetsTir() : -1));
		}
		return true;
	} });

	Etapes.Add({ TEXT("rechargement (R)"), [](FHotPointT05cEssai& E)
	{
		E.A(E.InviteC.Get())->Recharger();
	}, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		if (E.Depuis < 0.5)
		{
			return false;
		}
		if (E.T0 < 0.0)
		{
			E.T0 = E.Depuis;
			E.Verifier(AS->EstEnRechargement() && E.A(E.InviteC.Get())->EstEnRechargement(), TEXT("rechargement en cours au serveur et chez l'invité"));
			return false;
		}
		if (E.Depuis < 2.0 + HotPointT05c::DelaiReseauS + 0.5)
		{
			return false;
		}
		E.Verifier(!AS->EstEnRechargement() && AS->GetChargeur() == 30 && E.A(E.InviteC.Get())->GetChargeur() == 30, TEXT("après 2 s : 30 balles, chez l'invité aussi"));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cReseauTest, "HotPoint.T05c.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireReseau);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cServeurDedieTest, "HotPoint.T05c.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, true, HotPointT05cConstruireReseau);
}

// ============================================================================================================
// 6. Le client tricheur
// ============================================================================================================

static void HotPointT05cConstruireTricheur(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	Etapes.Add({ TEXT("pistolet sorti"), [](FHotPointT05cEssai& E)
	{
		E.Cible = E.Poser(HotPointT05c::Base + FVector(1000.f, 0.f, 0.f), 180.f, false);
		E.Placer(E.InviteS.Get(), HotPointT05c::Base, E.Cible->GetActorLocation() + FVector(0.f, 0.f, 30.f));
		E.A(E.InviteC.Get())->ChoisirEmplacement(1);
	}, [](FHotPointT05cEssai& E)
	{
		return E.Depuis >= HotPointT05c::DelaiReseauS + 0.5 && E.A(E.InviteS.Get())->GetArme() == TEXT("PISTOLET");
	} });

	Etapes.Add({ TEXT("30 tirs dans la même image"), [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		E.Compte = E.A(E.InviteS.Get())->GetNbTirs();
		FVector Oeil;
		FRotator Regard;
		E.InviteC->GetActorEyesViewPoint(Oeil, Regard);
		for (int32 I = 0; I < 30; ++I)
		{
			HotPointT05c::TirTricheur(AC, Oeil, Regard.Vector(), AC->TempsVueEstime(), static_cast<uint16>(1000 + I));
		}
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		const int32 Tirs = E.A(E.InviteS.Get())->GetNbTirs() - E.Compte;
		E.Verifier(Tirs == 1, FString::Printf(TEXT("30 tirs annoncés au même instant : %d part (cadence du serveur)"), Tirs));
		return true;
	} });

	Etapes.Add({ TEXT("instants inventés dans le passé"), [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		E.Compte = E.A(E.InviteS.Get())->GetNbTirs();
		FVector Oeil;
		FRotator Regard;
		E.InviteC->GetActorEyesViewPoint(Oeil, Regard);
		const double Maintenant = AC->TempsVueEstime();
		// 30 tirs « espacés de la cadence » depuis 3 s dans le passé : seuls ceux du dernier demi-seconde peuvent compter
		for (int32 I = 0; I < 30; ++I)
		{
			HotPointT05c::TirTricheur(AC, Oeil, Regard.Vector(), Maintenant - 3.0 + I * 0.1, static_cast<uint16>(2000 + I));
		}
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		const int32 Tirs = E.A(E.InviteS.Get())->GetNbTirs() - E.Compte;
		E.Verifier(Tirs <= 3, FString::Printf(TEXT("30 instants inventés : %d tir(s) au plus que le rembobinage permet (0,5 s × 3 tirs/s + 1)"), Tirs));
		return true;
	} });

	Etapes.Add({ TEXT("arme non portée, œil à 20 m, chargeur écrit chez soi"), [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AC = E.A(E.InviteC.Get());
		HotPointT05c::Appeler(AC, TEXT("ServeurDemandeChoisirArme"), [](UFunction* F, uint8* P) { *HotPointT05c::Valeur<FName>(F, P, TEXT("NouvelleArme")) = TEXT("FUSIL_PRECISION"); });
		// un œil inventé derrière la cible : le serveur prend le sien
		const FVector Derriere = E.Cible->GetActorLocation() + FVector(2000.f, 0.f, 50.f);
		E.Mesure = E.Cible->GetSante();
		HotPointT05c::TirTricheur(AC, Derriere, FVector(-1.f, 0.f, 0.f), AC->TempsVueEstime() + 1.0, 3000);
		// le chargeur écrit chez le client
		if (FIntProperty* P = CastField<FIntProperty>(UHotPointArmes::StaticClass()->FindPropertyByName(TEXT("Chargeur"))))
		{
			P->SetPropertyValue_InContainer(AC, 999);
		}
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		E.Verifier(AS->GetArme() == TEXT("PISTOLET") && !AS->Porte(TEXT("FUSIL_PRECISION")), TEXT("demander une arme non portée : refusé"));
		E.Verifier(E.Cible->GetSante() >= E.Mesure - 0.1f, TEXT("l'œil inventé est remplacé par celui du serveur (la balle part de ses vrais yeux)"));
		E.Verifier(AS->GetChargeur() < 999, FString::Printf(TEXT("le chargeur écrit chez le client n'a aucun effet au serveur (%d)"), AS->GetChargeur()));
		return true;
	} });

	Etapes.Add({ TEXT("ramasser à 10 m, tirer en rechargeant"), [](FHotPointT05cEssai& E)
	{
		AHotPointArmeAuSol* Loin = AHotPointArmeAuSol::Poser(E.S(), TEXT("FUSIL_ASSAUT"), 30, E.InviteS->GetActorLocation() + FVector(0.f, 1000.f, 0.f), 0.f, nullptr);
		E.AuSol = Loin;
		E.Verifier(!E.A(E.InviteS.Get())->ServeurRamasser(Loin), TEXT("ramasser une arme à 10 m : refusé"));
		E.Verifier(E.A(E.InviteS.Get())->ServeurRecharger(), TEXT("le rechargement commence"));
	}, [](FHotPointT05cEssai& E)
	{
		UHotPointArmes* AS = E.A(E.InviteS.Get());
		const int32 Tirs = AS->GetNbTirs();
		E.Verifier(!E.TirerVers(E.InviteS.Get(), E.Cible->GetActorLocation()) && AS->GetNbTirs() == Tirs, TEXT("tirer pendant le rechargement : refusé"));
		E.Verifier(E.AuSol.IsValid() && E.AuSol->EstDisponible(), TEXT("l'arme à 10 m est toujours au sol"));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cTricheurTest, "HotPoint.T05c.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cTricheurTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireTricheur);
}

// ============================================================================================================
// 7. L'arrivée (l'invité revient à portée)
// ============================================================================================================

static void HotPointT05cConstruireArrivee(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	Etapes.Add({ TEXT("l'invité s'éloigne, l'hôte change d'armes"), [](FHotPointT05cEssai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointT05c::Base + FVector(0.f, 40000.f, 0.f), HotPointT05c::Base);
		// le pistolet en main : la mitrailleuse le remplacera (la 3e arme remplace celle en main, GAME_DESIGN §6)
		E.A(E.Hote.Get())->ServeurChoisirArme(TEXT("PISTOLET"));
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < 2.0)
		{
			return false;
		}
		if (E.Compte == 0)
		{
			UHotPointArmes* AH = E.A(E.Hote.Get());
			AH->ServeurDonnerArme(TEXT("MITRAILLEUSE"));
			AH->ServeurChoisirArme(TEXT("COUTEAU"));
			E.Compte = 1;
			return false;
		}
		return E.Depuis >= 3.0;
	} });
	Etapes.Add({ TEXT("l'invité revient"), [](FHotPointT05cEssai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointT05c::Base, E.Hote->GetActorLocation());
	}, [](FHotPointT05cEssai& E)
	{
		AHotPointPersonnage* HoteC = E.CopieC(E.Hote.Get(), 200.0);
		UHotPointArmes* AHC = E.A(HoteC);
		if ((!AHC || AHC->GetEmplacement(1) != TEXT("MITRAILLEUSE")) && E.Depuis < 6.0)
		{
			return false;
		}
		if (E.Depuis < 1.0)
		{
			return false;
		}
		E.Verifier(AHC && AHC->GetEmplacement(1) == TEXT("MITRAILLEUSE") && AHC->GetArme() == TEXT("COUTEAU"), TEXT("invité revenu : l'hôte porte la mitrailleuse, couteau en main"));
		UHotPointArmesVisuel* V = AHC ? AHC->GetVisuel() : nullptr;
		USceneComponent* Dos = V ? V->GetArmeEtuiTP() : nullptr;
		E.Verifier(Dos && Dos->GetAttachSocketName() == TEXT("spine_05") && Dos->IsVisible(), TEXT("invité : il voit la mitrailleuse dans le dos de l'hôte"));
		E.Verifier(V && V->GetArmeEnMainTP() && V->GetArmeEnMainTP()->GetAttachSocketName() == TEXT("HandGrip_R"), TEXT("invité : il voit le couteau dans la main de l'hôte"));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cArriveeTest, "HotPoint.T05c.Arrivee", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cArriveeTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireArrivee);
}

// ============================================================================================================
// 8. Charge : 14 tireurs
// ============================================================================================================

static void HotPointT05cConstruireCharge(FHotPointT05cEssai&, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	Etapes.Add({ TEXT("14 tireurs posés, mitraillettes"), [](FHotPointT05cEssai& E)
	{
		// deux rangées de 7, face à face à 12 m, tenues par des contrôleurs d'IA (munitions illimitées), près de l'invité
		for (int32 I = 0; I < 14; ++I)
		{
			const bool bNord = I < 7;
			const FVector Ou = HotPointT05c::Base + FVector(300.f + (I % 7) * 250.f, bNord ? 600.f : -600.f, 0.f);
			AHotPointPersonnage* P = E.Poser(Ou, bNord ? -90.f : 90.f, true);
			E.A(P)->ServeurDonnerArme(TEXT("MITRAILLETTE"));
			// personne ne tombe pendant la mesure (les dégâts sont calculés, puis ignorés par la santé)
			P->GetComposantSante()->ServeurDefinirIntouchable(true);
		}
	}, [](FHotPointT05cEssai& E)
	{
		return E.Depuis >= 2.0;
	} });
	Etapes.Add({ TEXT("5 s de feu"), [](FHotPointT05cEssai& E)
	{
		E.OctetsDebut = E.OctetsRecusInvite();
		E.Mesure = 0.0;
		for (const TWeakObjectPtr<AHotPointPersonnage>& P : E.Poses)
		{
			E.Mesure -= P.IsValid() ? E.A(P.Get())->GetTempsServeurTirs() : 0.0;
		}
	}, [](FHotPointT05cEssai& E)
	{
		// chacun tire sur celui d'en face, à sa cadence (le serveur refuse ce qui va trop vite)
		for (int32 I = 0; I < E.Poses.Num(); ++I)
		{
			AHotPointPersonnage* P = E.Poses[I].Get();
			AHotPointPersonnage* Face = E.Poses[(I + 7) % 14].Get();
			if (P && Face && E.A(P))
			{
				E.TirerVers(P, Face->GetActorLocation());
			}
		}
		if (E.Depuis < 5.0)
		{
			return false;
		}
		double Secondes = 0.0;
		int32 Tirs = 0;
		for (const TWeakObjectPtr<AHotPointPersonnage>& P : E.Poses)
		{
			Secondes += P.IsValid() ? E.A(P.Get())->GetTempsServeurTirs() : 0.0;
			Tirs += P.IsValid() ? E.A(P.Get())->GetNbTirs() : 0;
		}
		Secondes += E.Mesure;
		const double MsParImage = Secondes * 1000.0 / FMath::Max(1, E.Images);
		const double OctetsParSeconde = static_cast<double>(E.OctetsRecusInvite() - E.OctetsDebut) / FMath::Max(0.1, E.Depuis);
		HotPointT05c::Ecrire(FString::Printf(TEXT("charge à 14 : %d tirs en 5 s, %.3f ms de tir par image au serveur, %.0f octets/s reçus par l'invité"), Tirs, MsParImage, OctetsParSeconde));
		E.Verifier(Tirs >= 14 * 40, FString::Printf(TEXT("14 mitraillettes en continu : %d tirs (au moins 14 × 40)"), Tirs));
		E.Verifier(MsParImage <= HotPointT05c::BudgetMsParImage, FString::Printf(TEXT("coût du tir au serveur : %.3f ms par image (budget %.1f)"), MsParImage, HotPointT05c::BudgetMsParImage));
		E.Verifier(OctetsParSeconde <= HotPointT05c::BudgetOctetsParSeconde, FString::Printf(TEXT("réseau : %.0f octets/s reçus par l'invité (budget %.0f)"), OctetsParSeconde, HotPointT05c::BudgetOctetsParSeconde));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cChargeTest, "HotPoint.T05c.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cChargeTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireCharge);
}

// ============================================================================================================
// 10. Grenades : le serveur décide (S8, 13/11)
// ============================================================================================================

static void HotPointT05cConstruireGrenades(FHotPointT05cEssai& E, TArray<FHotPointT05cEtape>& Etapes)
{
	Etapes.Add(HotPointT05cPrets());
	static TWeakObjectPtr<AHotPointPersonnage> Militaire;
	static TWeakObjectPtr<AHotPointCibleBalleEssai> Mur;
	TSharedRef<float> SanteAvant = MakeShared<float>(0.f);

	Etapes.Add({ TEXT("le joueur ne porte que le fumigène (1 au plus) ; frag et choc réservés à l'IA"), [](FHotPointT05cEssai& E)
	{
		UHotPointGrenades* G = UHotPointGrenades::De(E.InviteS.Get());
		if (!E.Test->TestNotNull(TEXT("composant de grenades posé par le serveur"), G))
		{
			return;
		}
		E.Verifier(G->ServeurDonner(TEXT("FRAG"), 2) == 0 && G->ServeurDonner(TEXT("CHOC"), 2) == 0, TEXT("frag et choc refusés à un joueur"));
		E.Verifier(G->ServeurDonner(TEXT("FUMEE"), 3) == 1, TEXT("fumigène : 1 au plus"));
		E.Verifier(!G->ServeurLancer(TEXT("FRAG"), FVector::ZeroVector, FVector::ForwardVector), TEXT("un joueur ne lance pas de frag"));
	}, [](FHotPointT05cEssai& E)
	{
		if (E.Depuis < HotPointT05c::DelaiReseauS)
		{
			return false;
		}
		const UHotPointGrenades* GC = UHotPointGrenades::De(E.InviteC.Get());
		E.Verifier(GC && GC->GetStock(TEXT("FUMEE")) == 1, TEXT("l'invité voit son fumigène (stock répliqué)"));
		return true;
	} });

	Etapes.Add({ TEXT("frag d'un militaire IA : l'invité à 3 m perd de la santé, vu chez lui"), [SanteAvant](FHotPointT05cEssai& E)
	{
		Militaire = E.Poser(HotPointT05c::Base + FVector(300.f, 0.f, 0.f), 180.f, true);
		AHotPointPersonnage* IS = E.InviteS.Get();
		E.Remettre(IS);
		*SanteAvant = IS->GetComposantSante()->GetSante();
		UHotPointGrenades* G = UHotPointGrenades::De(Militaire.Get());
		if (!G)
		{
			// posé à l'instant : son composant d'armes pose celui des grenades au BeginPlay
			E.Verifier(false, TEXT("le militaire a son composant de grenades"));
			return;
		}
		E.Verifier(G->ServeurDonner(TEXT("FRAG"), 2) == 2, TEXT("le militaire IA reçoit 2 frags"));
		FVector Oeil;
		FRotator Regard;
		Militaire->GetActorEyesViewPoint(Oeil, Regard);
		// lâchée à ses pieds : la mèche part, l'éclat touche tout ce qui est à moins de 6 m sans mur
		AHotPointGrenade* Grenade = G->ServeurLancer(TEXT("FRAG"), Oeil, FVector(0.f, 0.f, -1.f));
		E.Verifier(Grenade != nullptr, TEXT("le serveur crée la grenade"));
		// posée à 3 m de l'invité, aux pieds du militaire : le rebond ne décide pas de l'essai
		if (Grenade) { Grenade->PoserPourEssai(HotPointT05c::Base + FVector(300.f, 0.f, 10.f)); }
	}, [SanteAvant](FHotPointT05cEssai& E)
	{
		FHotPointLigneGrenade L;
		HotPointGrenadesDonnees::Trouver(TEXT("FRAG"), L);
		if (E.Depuis < L.meche_s + 1.0)
		{
			return false;
		}
		const float SS = E.InviteS->GetComposantSante()->GetSante();
		const float SC = E.InviteC->GetComposantSante()->GetSante();
		const UHotPointSante* SI = E.InviteS->GetComposantSante();
		HotPointT05c::Ecrire(FString::Printf(TEXT("frag à 3 m : santé de l'invité %.0f → %.0f (serveur), %.0f chez lui ; invité intouchable %d, à terre %d ; militaire à terre %d"), *SanteAvant, SS, SC,
			SI->EstIntouchable() ? 1 : 0, SI->EstATerre() ? 1 : 0, Militaire.IsValid() && Militaire->EstATerre() ? 1 : 0));
		E.Verifier(SS < *SanteAvant - 20.f, TEXT("l'invité perd de la santé (serveur)"));
		E.Verifier(FMath::IsNearlyEqual(SC, SS, 0.5f), TEXT("même santé chez lui"));
		return true;
	} });

	Etapes.Add({ TEXT("frag derrière un mur : rien ne passe"), [SanteAvant](FHotPointT05cEssai& E)
	{
		AHotPointPersonnage* IS = E.InviteS.Get();
		E.Remettre(IS);
		*SanteAvant = IS->GetComposantSante()->GetSante();
		if (!Militaire.IsValid())
		{
			return;
		}
		E.Remettre(Militaire.Get());
		// un mur de 4 m de haut et 4 m de large à mi-chemin
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Mur = E.S()->SpawnActor<AHotPointCibleBalleEssai>(HotPointT05c::Base + FVector(150.f, 0.f, 200.f), FRotator::ZeroRotator, Param);
		if (Mur.IsValid() && Cube)
		{
			Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Mur->SetActorScale3D(FVector(0.2f, 4.f, 4.f));
			Mur->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		}
		FVector Oeil;
		FRotator Regard;
		Militaire->GetActorEyesViewPoint(Oeil, Regard);
		AHotPointGrenade* Grenade = UHotPointGrenades::De(Militaire.Get())->ServeurLancer(TEXT("FRAG"), Oeil, FVector(0.f, 0.f, -1.f));
		E.Verifier(Grenade != nullptr, TEXT("2e frag lancée"));
		if (Grenade) { Grenade->PoserPourEssai(HotPointT05c::Base + FVector(300.f, 0.f, 10.f)); }
	}, [SanteAvant](FHotPointT05cEssai& E)
	{
		FHotPointLigneGrenade L;
		HotPointGrenadesDonnees::Trouver(TEXT("FRAG"), L);
		if (E.Depuis < L.meche_s + 1.0)
		{
			return false;
		}
		const float SS = E.InviteS->GetComposantSante()->GetSante();
		HotPointT05c::Ecrire(FString::Printf(TEXT("frag derrière un mur : santé de l'invité %.0f → %.0f"), *SanteAvant, SS));
		E.Verifier(FMath::IsNearlyEqual(SS, *SanteAvant, 0.5f), TEXT("le mur protège l'invité"));
		E.Verifier(UHotPointGrenades::De(Militaire.Get())->GetStock(TEXT("FRAG")) == 0, TEXT("le stock du militaire baisse (2 → 0)"));
		if (Mur.IsValid())
		{
			Mur->Destroy();
		}
		return true;
	} });

	Etapes.Add({ TEXT("choc du SWAT : l'invité étourdi ne tire plus, vu chez lui, puis se reprend"), [](FHotPointT05cEssai& E)
	{
		E.Remettre(E.InviteS.Get());
		E.A(E.InviteS.Get())->ServeurChoisirArme(TEXT("PISTOLET"));
		if (!Militaire.IsValid())
		{
			return;
		}
		// sa propre frag l'a mis à terre : on le relève (à terre, on ne lance rien)
		E.Remettre(Militaire.Get());
		UHotPointGrenades* G = UHotPointGrenades::De(Militaire.Get());
		G->ServeurDonner(TEXT("CHOC"), 1);
		FVector Oeil;
		FRotator Regard;
		Militaire->GetActorEyesViewPoint(Oeil, Regard);
		AHotPointGrenade* Grenade = G->ServeurLancer(TEXT("CHOC"), Oeil, FVector(0.f, 0.f, -1.f));
		E.Verifier(Grenade != nullptr, TEXT("grenade de choc lancée"));
		if (Grenade) { Grenade->PoserPourEssai(HotPointT05c::Base + FVector(300.f, 0.f, 10.f)); }
		E.Compte = 0;
	}, [](FHotPointT05cEssai& E)
	{
		FHotPointLigneGrenade L;
		HotPointGrenadesDonnees::Trouver(TEXT("CHOC"), L);
		AHotPointPersonnage* IS = E.InviteS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < L.meche_s + 0.6)
			{
				return false;
			}
			const UHotPointGrenades* GC = UHotPointGrenades::De(E.InviteC.Get());
			E.Verifier(UHotPointGrenades::EstEtourdi(IS), TEXT("étourdi sur le serveur"));
			E.Verifier(GC && GC->EstEtourdi(), TEXT("étourdi chez lui (répliqué)"));
			E.Verifier(!E.TirerVers(IS, HotPointT05c::Base + FVector(1000.f, 0.f, 150.f)), TEXT("étourdi : son tir est refusé par le serveur"));
			E.Compte = 1;
			return false;
		}
		if (E.Depuis < L.meche_s + L.etourdi_s + 1.0)
		{
			return false;
		}
		E.Verifier(!UHotPointGrenades::EstEtourdi(IS), TEXT("après l'étourdissement, il se reprend"));
		return true;
	} });

	Etapes.Add({ TEXT("le fumigène de l'invité (touche du joueur) : nuage vu de tous, il coupe la vue ; le 2e est refusé"), [](FHotPointT05cEssai& E)
	{
		// il regarde le sol 3 m devant lui
		if (APlayerController* PC = E.InviteC.IsValid() ? Cast<APlayerController>(E.InviteC->GetController()) : nullptr)
		{
			PC->SetControlRotation(FRotator(-35.f, 0.f, 0.f));
		}
		E.Compte = 0;
	}, [](FHotPointT05cEssai& E)
	{
		FHotPointLigneGrenade L;
		HotPointGrenadesDonnees::Trouver(TEXT("FUMEE"), L);
		UHotPointGrenades* GC = UHotPointGrenades::De(E.InviteC.Get());
		if (E.Compte == 0)
		{
			if (E.Depuis < 0.3 || !GC)
			{
				return E.Depuis > 5.0;
			}
			GC->Lancer(TEXT("FUMEE"));
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Compte == 1 && E.Depuis - E.T0 > 0.6)
		{
			GC->Lancer(TEXT("FUMEE"));
			E.Compte = 2;
		}
		if (E.Depuis - E.T0 < L.meche_s + 2.5)
		{
			return false;
		}
		const UHotPointGrenades* GS = UHotPointGrenades::De(E.InviteS.Get());
		int32 NuagesS = 0;
		int32 NuagesC = 0;
		FVector Centre = FVector::ZeroVector;
		for (TActorIterator<AHotPointFumee> It(E.S()); It; ++It) { ++NuagesS; Centre = It->GetActorLocation(); }
		for (TActorIterator<AHotPointFumee> It(E.C()); It; ++It) { ++NuagesC; }
		const bool bCoupe = UHotPointGrenades::FumeeEntre(E.S(), Centre + FVector(-800.f, 0.f, 100.f), Centre + FVector(800.f, 0.f, 100.f));
		const bool bLibre = !UHotPointGrenades::FumeeEntre(E.S(), Centre + FVector(-800.f, 2000.f, 100.f), Centre + FVector(800.f, 2000.f, 100.f));
		HotPointT05c::Ecrire(FString::Printf(TEXT("fumigène : %d lancer(s) au serveur, %d refus, nuage : %d au serveur, %d chez l'invité, vue coupée à travers %d, libre à 20 m %d"),
			GS ? GS->GetNbLancers() : -1, GS ? GS->GetNbRefus() : -1, NuagesS, NuagesC, bCoupe ? 1 : 0, bLibre ? 1 : 0));
		E.Verifier(GS && GS->GetNbLancers() == 1 && GS->GetStock(TEXT("FUMEE")) == 0, TEXT("un seul fumigène lancé ; le 2e refusé (stock vide)"));
		E.Verifier(NuagesS == 1 && NuagesC == 1, TEXT("le nuage existe au serveur et chez l'invité"));
		E.Verifier(bCoupe && bLibre, TEXT("le nuage coupe la vue qui le traverse, pas celle qui passe à côté"));
		return true;
	} });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT05cGrenadesTest, "HotPoint.T05c.Grenades", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT05cGrenadesTest::RunTest(const FString& Parameters)
{
	return HotPointT05cDemarrer(this, false, HotPointT05cConstruireGrenades);
}

#endif
