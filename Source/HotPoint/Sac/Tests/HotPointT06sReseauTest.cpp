// Essais réseau de la sous-session S6 « sacs » (fiche TASKS/T06s-argent-sac-rangement.md, « Mise d'accord du 11/11 », partie « Essais »).
// Carte /Game/Maps/L_Quartier_Proto, mode de jeu du prototype (remis après, sans enregistrer) ; invité à 50 ms par sens et 1 % de pertes,
// comme les bancs T05a, T05b, T06a, T08a et TP1 (aides recopiées de Crime/Lieux/Tests/HotPointT06aReseauTest.cpp l.70-560).
//   HotPoint.T06s.Reseau       : hôte + invité : sacs posés sur les deux, kit de départ ; butin visible au-delà de 200 $ (recherché,
//                                taille vue de tous, détail chez le propriétaire seul) ; charge → vitesses chez le serveur et chez l'invité ;
//                                G (poser), E 1 s (ramasser, un seul gagnant), G maintenu (lancer : vol, atterrissage), l'allié ramasse ; sac à
//                                main en douce, en douce devant un témoin, arraché ; mis à terre (tout tombe, abîmé) ; saisi par un
//                                policier (scellés) ; 5 min écoulées (scellés) ; menotté (tout tombe, la poche sûre reste)
//   HotPoint.T06s.ServeurDedie : les gestes de l'invité avec un serveur dédié dans le même programme (PIE_Client)
//   HotPoint.T06s.Tricheur     : 10 demandes G en une image → un seul sac ; ramasser à 10 m → rien ; contenu écrit chez soi → rien
//                                au serveur ; un policier ne ramasse pas (il saisit) ; un policier ne vole pas un sac à main
//   HotPoint.T06s.Rattrapage   : l'invité loin pendant qu'un sac est posé et qu'un sac à main est arraché : en s'approchant, il les
//                                reçoit dans leur état juste ; il voit la bonne taille du sac de l'hôte
//   HotPoint.T06s.Cycle        : délai et un seul sac posé ; très lourd sans saut ; extraction ; fin de partie ; départ et poche sûre ;
//                                hors du monde ; statut qui retombe ; civil qui disparaît ; contenant plein ; kit du policier
//   HotPoint.T06s.Charge15     : 15 personnages avec un sac de butin visible et 10 sacs au sol : octets reçus par l'invité au repos,
//                                coût des sacs par image au serveur, dans le budget

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointTableJoueur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointForces.h"
#include "Police/HotPointPolice.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointMouvement.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointPrison.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAMain.h"
#include "Sac/HotPointSacAuSol.h"
#include "Sac/HotPointSacs.h"
#include "Sac/HotPointSacTables.h"
#include "Weapons/HotPointArmeAuSol.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT06sReseau
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 90.0;
	/** Le temps qu'un changement arrive chez l'invité (50 ms par sens, pertes) */
	static constexpr double DelaiReseauS = 1.5;
	/** La dalle du quartier gris, entre la supérette (x = 120 m) et l'armurerie (x = 320 m), à 32 m de leur rangée (y = 22 m) */
	static const FVector Base(22000.f, -1000.f, 2.f);
	/** Budgets de la charge à 15 : octets EN PLUS reçus par l'invité au repos à cause des sacs (personne ne bouge : un sac posé ou porté
	 *  qui ne change pas ne doit rien envoyer), coût des sacs au serveur par image */
	static constexpr double BudgetOctetsParSeconde = 300.0;
	static constexpr double BudgetMsParImage = 0.10;

	/** L'arrestation confirmée, comme Prison la fait : depuis le contrat de S5 du 11/11, la saisie (SaisirALaConfirmation → SaisirButin) puis
	 *  le signal à trois paramètres ; avant, le signal seul (le sac saisissait sur OnArrestationConfirmee) */
	/** Comme Forces (S10) : arrêté par les militaires, avec la signature qui existe à la compilation (2 ou 3 paramètres) */
	template <typename TForces>
	static void DiffuserMilitaires(TForces& Forces, APlayerState* Etat, APawn* Joueur, APawn* Militaire)
	{
		if constexpr (requires (TForces& F, APlayerState* EtatJ, APawn* Pion) { F.OnArreteParMilitaires.Broadcast(EtatJ, Pion, Pion); })
		{
			Forces.OnArreteParMilitaires.Broadcast(Etat, Joueur, Militaire);
		}
		else
		{
			Forces.OnArreteParMilitaires.Broadcast(Joueur, Militaire);
		}
	}

	template <typename TPrison>
	static void ConfirmerArrestation(TPrison& Prison, AActor* Bandit, const TArray<AActor*>& Policiers)
	{
		if constexpr (requires (TPrison& P, AActor* B) { P.SaisirALaConfirmation(B); })
		{
			const int32 Valeur = Prison.SaisirALaConfirmation(Bandit);
			Prison.SignalerArrestationConfirmee(Bandit, Policiers, Valeur);
		}
		else
		{
			Prison.SignalerArrestationConfirmee(Bandit, Policiers);
		}
	}

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T06s réseau %s"), *Texte);
	}
}

/** Appelle une demande serveur du personnage par son nom, comme la touche E (fonctions protégées ; recopié de T06a) */
static void HotPointT06sAppeler(AHotPointPersonnage* Pion, const TCHAR* Fonction, AActor* Cible = nullptr, double Temps = 0.0)
{
	UFunction* Appel = Pion ? Pion->FindFunction(FName(Fonction)) : nullptr;
	if (!Appel)
	{
		return;
	}
	if (Appel->ParmsSize == 0)
	{
		Pion->ProcessEvent(Appel, nullptr);
		return;
	}
	TArray<uint8> Parametres;
	Parametres.SetNumZeroed(Appel->ParmsSize);
	for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		It->InitializeValue_InContainer(Parametres.GetData());
	}
	if (FObjectPropertyBase* ProprieteCible = CastField<FObjectPropertyBase>(Appel->FindPropertyByName(TEXT("Cible"))))
	{
		ProprieteCible->SetObjectPropertyValue_InContainer(Parametres.GetData(), Cible);
	}
	if (FDoubleProperty* ProprieteTemps = CastField<FDoubleProperty>(Appel->FindPropertyByName(TEXT("TempsVue"))))
	{
		ProprieteTemps->SetPropertyValue_InContainer(Parametres.GetData(), Temps);
	}
	Pion->ProcessEvent(Appel, Parametres.GetData());
	for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		It->DestroyValue_InContainer(Parametres.GetData());
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06sTempsReel);
bool FHotPointT06sTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT06sReseau::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06sTempsLibre);
bool FHotPointT06sTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT06sRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT06sRemettreMode::Update()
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

class FHotPointT06sEssai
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
	double T0 = -1.0;
	int32 CrimesAvant = 0;
	int32 ScellesAvant = 0;
	int32 Valeur = 0;
	FVector Point = FVector::ZeroVector;
	TWeakObjectPtr<AHotPointSacAuSol> SolS;
	TWeakObjectPtr<AHotPointSacAMain> MainS;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> Poses;
	TArray<TWeakObjectPtr<AActor>> Civils;
	double Mesure = 0.0;
	int64 OctetsDebut = 0;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C() const { return MondeC.Get(); }
	UHotPointSac* Sac(const AActor* Pion) const { return UHotPointSac::De(Pion); }
	UHotPointSacs* Sacs() const { return UHotPointSacs::Get(S()); }

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointT06sReseau::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	double TempsServeur() const
	{
		const AGameStateBase* Etat = S() ? S()->GetGameState() : nullptr;
		return Etat ? Etat->GetServerWorldTimeSeconds() : 0.0;
	}

	/** La copie chez l'invité d'un acteur du serveur : même classe, près du même endroit */
	template <typename T>
	T* CopieC(const T* Serveur, double Tolerance = 40.0) const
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

	/** Le personnage de l'hôte vu chez l'invité */
	AHotPointPersonnage* HoteC() const
	{
		return Hote.IsValid() ? CopieC(Hote.Get(), 80.0) : nullptr;
	}

	template <typename T>
	int32 Compter(UWorld* Monde) const
	{
		int32 N = 0;
		if (Monde)
		{
			for (TActorIterator<T> It(Monde); It; ++It)
			{
				++N;
			}
		}
		return N;
	}

	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, const FVector& Regarde) const
	{
		if (!Pion)
		{
			return;
		}
		const FRotator Lacet(0.f, (Regarde - SolCm).GetSafeNormal2D().Rotation().Yaw, 0.f);
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f), Lacet, false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(Lacet);
		}
	}

	/** Un personnage posé par le serveur (camp donné ; sans camp : un « civil » d'essai, étiqueté HotPoint.Civil) */
	AHotPointPersonnage* Poser(const FVector& SolCm, float LacetDeg, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* Nouveau = S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(),
			FTransform(FRotator(0.f, LacetDeg, 0.f), SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f)), Param);
		if (Nouveau)
		{
			if (Equipe == EHotPointEquipe::Aucune)
			{
				Nouveau->Tags.Add(TEXT("HotPoint.Civil"));
				Civils.Add(Nouveau);
			}
			else
			{
				AHotPointEtatJoueur* NouvelEtat = S()->SpawnActor<AHotPointEtatJoueur>();
				Nouveau->SetPlayerState(NouvelEtat);
				NouvelEtat->ServeurDefinirEquipe(Equipe);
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

	/** Un sac vidé de son butin, avec seulement le kit (repart propre pour une étape) */
	void Kit(AHotPointPersonnage* Pion) const
	{
		if (UHotPointSac* SacPion = Sac(Pion))
		{
			SacPion->ServeurChargerEquipement({ TEXT("CROCHETS_1"), TEXT("PANSEMENT"), TEXT("PANSEMENT") }, NAME_None);
		}
	}

	/** Le sac au sol du serveur le plus proche d'un point (nul si aucun dans `Rayon`) */
	AHotPointSacAuSol* SolPres(const FVector& Ou, double Rayon = 300.0) const
	{
		AHotPointSacAuSol* Meilleur = nullptr;
		double MeilleureDistance = Rayon;
		for (TActorIterator<AHotPointSacAuSol> It(S()); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Ou);
			if (It->GetFin() == 0 && D < MeilleureDistance)
			{
				Meilleur = *It;
				MeilleureDistance = D;
			}
		}
		return Meilleur;
	}

	int32 CrimesActe(FName Acte, const AActor* Auteur) const
	{
		int32 N = 0;
		for (int32 I = CrimesAvant; I < Crimes.Num(); ++I)
		{
			N += (Crimes[I].Acte == Acte && Crimes[I].Auteur == Auteur) ? 1 : 0;
		}
		return N;
	}

	void DebutEtapeCommune()
	{
		Compte = 0;
		T0 = -1.0;
		Valeur = 0;
		// SolS et MainS restent d'une étape à l'autre (le sac posé à une étape est ramassé à la suivante)
		CrimesAvant = Crimes.Num();
		ScellesAvant = Sacs() ? Sacs()->GetScelles().Num() : 0;
	}
};

struct FHotPointT06sEtape
{
	FString Nom;
	TFunction<void(FHotPointT06sEssai&)> Debut;
	TFunction<bool(FHotPointT06sEssai&)> Boucle;
};

class FHotPointT06sCommande : public IAutomationLatentCommand
{
public:
	FHotPointT06sCommande(FAutomationTestBase* InTest, bool bInDedie, TFunction<void(FHotPointT06sEssai&, TArray<FHotPointT06sEtape>&)> InConstruire)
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
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !Essai.Sacs())
			{
				Essai.Test->AddError(TEXT("Ligne JOUEUR introuvable ou sous-système des sacs absent sur le serveur"));
				return true;
			}
			Essai.Camp(Essai.InviteS.Get(), EHotPointEquipe::Bandit);
			Essai.Camp(Essai.Hote.Get(), EHotPointEquipe::Bandit);
			if (UHotPointPolice* Central = UHotPointPolice::Get(Essai.S()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			Essai.Sacs()->SetCheminMesuresPourTest(FPaths::ProjectSavedDir() / TEXT("Claude/S6/sacs_banc_reseau.csv"));
			if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Essai.S()))
			{
				Canal_ = Canal;
				FHotPointT06sEssai* Cible = &Essai;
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
		FHotPointT06sEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT06sReseau::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointT06sReseau::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointT06sCommande() override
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
	FHotPointT06sEssai Essai;
	TFunction<void(FHotPointT06sEssai&, TArray<FHotPointT06sEtape>&)> Construire;
	TArray<FHotPointT06sEtape> Etapes;
	bool bDedie = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT06sDemarrer(FAutomationTestBase* Test, bool bDedie, TFunction<void(FHotPointT06sEssai&, TArray<FHotPointT06sEtape>&)> Construire)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), HotPointT06sReseau::Carte), FEditorFileUtils::LoadMap(HotPointT06sReseau::Carte, false, false)))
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06sTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06sCommande(Test, bDedie, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06sTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06sRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Étapes communes
// ============================================================================================================

/** Les sacs sont posés sur les personnages, chez le serveur et chez l'invité, avec le kit de départ */
static FHotPointT06sEtape HotPointT06sPrets()
{
	return {TEXT("sacs posés, kit de départ"), [](FHotPointT06sEssai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointT06sReseau::Base, HotPointT06sReseau::Base + FVector(100.f, 0.f, 0.f));
		if (E.Hote.IsValid())
		{
			E.Placer(E.Hote.Get(), HotPointT06sReseau::Base + FVector(0.f, 400.f, 0.f), HotPointT06sReseau::Base + FVector(100.f, 400.f, 0.f));
		}
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		const bool bHotePret = !E.Hote.IsValid() || E.HoteC() != nullptr;
		if ((!SacC || SacC->GetContenu().Combien(TEXT("PANSEMENT")) < 2 || !bHotePret || E.Depuis < HotPointT06sReseau::DelaiReseauS) && E.Depuis < 10.0)
		{
			return false;
		}
		E.Verifier(SacS && SacC, TEXT("l'invité a son sac chez le serveur et chez lui (composant posé par le serveur, répliqué)"));
		E.Verifier(SacS && SacS->GetContenu().Combien(TEXT("CROCHETS_1")) == 1 && SacS->GetContenu().Combien(TEXT("PANSEMENT")) == 2 && SacS->GetTailleButin() == 0,
			TEXT("serveur : kit du voleur (crochets 1, 2 pansements), aucun butin visible"));
		E.Verifier(SacC && SacC->GetContenu().Combien(TEXT("PANSEMENT")) == 2, TEXT("invité : il reçoit le détail de son propre sac"));
		E.Verifier(E.S()->GetNetMode() != NM_DedicatedServer || (SacS && SacS->GetMeshDos() == nullptr), TEXT("serveur dédié : aucun sac affiché"));
		E.Verifier(SacC && SacC->GetMeshDos() && SacC->GetMeshDos()->GetSkinnedAsset() && SacC->GetMeshDos()->bOwnerNoSee,
			TEXT("invité : le sac à dos du pack est sur son personnage, caché à lui-même (première personne)"));
		if (E.Hote.IsValid())
		{
			UHotPointSac* SacHoteC = E.Sac(E.HoteC());
			E.Verifier(SacHoteC && SacHoteC->GetMeshDos() && SacHoteC->GetMeshDos()->IsVisible() && SacHoteC->GetContenu().EstVide(),
				TEXT("invité : il voit le sac à dos de l'hôte, sans en recevoir le contenu"));
		}
		return true;
	}};
}

// ============================================================================================================
// HotPoint.T06s.Reseau
// ============================================================================================================

static void HotPointT06sConstruireReseau(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("butin de 770 $ : visible, recherché, détail chez le propriétaire seul"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->AjouterArgent(650, true);
		SacS->RecevoirObjet(TEXT("MONTRE"), 1, 120);
		E.Sac(E.Hote.Get())->AjouterArgent(150, false);
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		UHotPointSac* SacHoteC = E.Sac(E.HoteC());
		if (E.Depuis < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(SacS->GetValeurButin() == 770 && SacS->GetTailleButin() == 2, FString::Printf(TEXT("serveur : 770 $ de butin, taille 2 (%d, %d)"), SacS->GetValeurButin(), SacS->GetTailleButin()));
		E.Verifier(SacC && SacC->GetArgent() == 650 && SacC->GetContenu().Combien(TEXT("MONTRE")) == 1 && SacC->GetTailleButin() == 2, TEXT("invité : il voit ses 650 $ et sa montre"));
		E.Verifier(SacHoteC && SacHoteC->GetArgent() == 0 && SacHoteC->GetTailleButin() == 0, TEXT("invité : il ne reçoit pas l'argent de l'hôte (150 $ : rien ne se voit)"));
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.InviteS.Get());
		E.Verifier(Etat && Etat->EstRecherche(), TEXT("serveur : le sac de butin visible rend recherché (GD §8)"));
		bool bCrime = false;
		for (int32 I = E.CrimesAvant; I < E.Crimes.Num(); ++I)
		{
			bCrime |= E.Crimes[I].Type == EHotPointTypeCrime::ObjetIllegalSorti && E.Crimes[I].Auteur == E.InviteS.Get();
		}
		E.Verifier(bCrime, TEXT("serveur : un crime « objet illégal » (le sac), comme une arme sortie"));
		UHotPointSac* SacInviteChezHote = SacS; // l'hôte affiche le monde du serveur
		E.Verifier(SacInviteChezHote->GetMeshButin() && SacInviteChezHote->GetMeshButin()->IsVisible() && !SacInviteChezHote->GetMeshDos()->IsVisible(),
			TEXT("hôte : il voit le sac de sport sur le dos de l'invité, à la place du sac à dos"));
		return true;
	}});

	Etapes.Add({TEXT("charge : lourd puis très lourd, vitesses chez le serveur et chez l'invité"), [](FHotPointT06sEssai& E)
	{
		E.Sac(E.InviteS.Get())->RecevoirObjet(TEXT("LINGOT"), 2, 500);
	}, [](FHotPointT06sEssai& E)
	{
		const FHotPointLigneSac& R = HotPointSacTables::Reglages();
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			const UHotPointMouvement* MS = E.InviteS->GetMouvement();
			const UHotPointMouvement* MC = E.InviteC->GetMouvement();
			E.Verifier(SacS->GetPalierCharge() == 2 && SacC->GetPalierCharge() == 2, TEXT("2 lingots et 650 $ : palier lourd, chez les deux"));
			E.Verifier(MS && MC && FMath::IsNearlyEqual(MS->MaxWalkSpeed, E.Ligne.vitesse_marche_cm_s * R.marche_lourd, 0.5f) && FMath::IsNearlyEqual(MC->MaxWalkSpeed, MS->MaxWalkSpeed, 0.5f),
				FString::Printf(TEXT("marche × %.2f chez le serveur et chez l'invité (%.0f, %.0f cm/s)"), R.marche_lourd, MS ? MS->MaxWalkSpeed : -1.f, MC ? MC->MaxWalkSpeed : -1.f));
			E.Verifier(MS && MC && FMath::IsNearlyEqual(MS->GetVitesseCourse(), E.Ligne.vitesse_course_cm_s * R.course_lourd, 0.5f) && FMath::IsNearlyEqual(MC->GetVitesseCourse(), MS->GetVitesseCourse(), 0.5f),
				TEXT("course × 0,75 chez les deux (même calcul : la prédiction reste juste)"));
			E.Sac(E.InviteS.Get())->RecevoirObjet(TEXT("LINGOT"), 1, 500);
			E.Sac(E.InviteS.Get())->AjouterArgent(3000, true);
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		const UHotPointArrestation* AS = E.InviteS->GetArrestation();
		const UHotPointArrestation* AC = E.InviteC->GetArrestation();
		E.Verifier(SacS->GetPalierCharge() == 3 && SacC->GetPalierCharge() == 3, TEXT("3 lingots et 3 650 $ : très lourd"));
		E.Verifier(AS && AC && AS->PorteObjetLourd() && AC->PorteObjetLourd() && FMath::IsNearlyEqual(AC->GetFacteurVitesse(), R.marche_tres_lourd, 0.01f),
			TEXT("très lourd : ni course ni saut, marche × 0,8, chez le serveur et chez l'invité"));
		return true;
	}});

	Etapes.Add({TEXT("G court (invité) : le butin est posé, l'équipement reste, les vitesses reviennent"), [](FHotPointT06sEssai& E)
	{
		E.Sac(E.InviteC.Get())->DemanderPoser();
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolPres(E.InviteS->GetActorLocation(), 250.0);
		if (!Sol || E.Depuis < DelaiReseauS)
		{
			if (E.Depuis > 5.0)
			{
				E.Test->AddError(TEXT("Aucun sac posé au serveur 5 s après G"));
				return true;
			}
			return false;
		}
		E.SolS = Sol;
		AHotPointSacAuSol* SolC = E.CopieC(Sol);
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		E.Verifier(Sol->GetContenu().Argent == 3650 && Sol->GetContenu().Combien(TEXT("LINGOT")) == 3 && Sol->GetContenu().Combien(TEXT("MONTRE")) == 1 && Sol->GetModele() == EHotPointModeleSac::SacSport02 && !Sol->EstOuvert(),
			TEXT("serveur : le sac posé a 3 650 $, 3 lingots et la montre ; grand sac de sport fermé"));
		E.Verifier(SolC && SolC->GetValeurAffichee() == Sol->GetValeurAffichee() && SolC->GetModele() == Sol->GetModele() && SolC->GetContenu().EstVide(),
			FString::Printf(TEXT("invité : il voit le sac, sa valeur arrondie (%d $), sans recevoir le contenu"), Sol->GetValeurAffichee()));
		E.Verifier(SacS->GetArgent() == 0 && SacS->GetContenu().Combien(TEXT("PANSEMENT")) == 2 && SacS->GetTailleButin() == 0 && SacC->GetTailleButin() == 0,
			TEXT("l'équipement reste dans le sac à dos (D-S6-5) ; plus de butin visible"));
		const UHotPointMouvement* MC = E.InviteC->GetMouvement();
		E.Verifier(MC && FMath::IsNearlyEqual(MC->MaxWalkSpeed, E.Ligne.vitesse_marche_cm_s, 0.5f) && FMath::IsNearlyEqual(MC->GetVitesseCourse(), E.Ligne.vitesse_course_cm_s, 0.5f)
			&& !E.InviteC->GetArrestation()->PorteObjetLourd(), TEXT("invité : marche et course rendues, il peut courir et sauter"));
		const AHotPointPersonnage* HoteC = E.HoteC();
		FHotPointInfoInteraction Info = SolC ? SolC->DonnerInfoInteraction(E.InviteC.Get()) : FHotPointInfoInteraction();
		E.Verifier(Info.bDisponible && FMath::IsNearlyEqual(Info.DureeMaintienS, 1.f) && Info.Message.ToString().Contains(TEXT("Ramasser")),
			FString::Printf(TEXT("invité : « %s » (E maintenu 1 s)"), *Info.Message.ToString()));
		(void)HoteC;
		return true;
	}});

	Etapes.Add({TEXT("E 1 s : l'hôte ramasse ; l'invité, arrivé 0,1 s après, est refusé (un seul gagnant)"), [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolS.Get();
		const FVector Ici = Sol->GetActorLocation() - FVector(0.f, 0.f, Sol->GetActorLocation().Z) + FVector(0.f, 0.f, 2.f);
		E.Placer(E.Hote.Get(), Ici + FVector(-90.f, 0.f, 0.f), Ici);
		E.Placer(E.InviteS.Get(), Ici + FVector(90.f, 0.f, 0.f), Ici);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			HotPointT06sAppeler(E.Hote.Get(), TEXT("ServeurDebutInteraction"), Sol, E.S()->GetTimeSeconds());
			E.T0 = E.TempsServeur();
			E.Verifier(Sol && Sol->GetOccupant() == E.Hote.Get(), TEXT("serveur : l'hôte tient le sac"));
			E.Compte = 1;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.TempsServeur() - E.T0 < 0.1)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(Sol), E.C()->GetTimeSeconds());
			E.Compte = 2;
			return false;
		}
		if (E.Compte == 2)
		{
			if (Sol && Sol->GetFin() == 0)
			{
				if (E.TempsServeur() - E.T0 > 3.0)
				{
					E.Test->AddError(TEXT("Le sac n'est pas ramassé 3 s après E"));
					return true;
				}
				return false;
			}
			const double Duree = E.TempsServeur() - E.T0;
			UHotPointSac* SacHote = E.Sac(E.Hote.Get());
			E.Verifier(Duree >= 0.95 && Duree < 1.3, FString::Printf(TEXT("ramassé en %.2f s (E maintenu 1 s)"), Duree));
			E.Verifier(SacHote->GetArgent() == 3650 + 150 && SacHote->GetContenu().Combien(TEXT("LINGOT")) == 3 && SacHote->GetContenu().Combien(TEXT("MONTRE")) == 1,
				TEXT("l'hôte a tout : 3 650 $ de plus, 3 lingots et la montre (ses 4 emplacements libres)"));
			E.Verifier(E.Sac(E.InviteS.Get())->GetArgent() == 0, TEXT("l'invité, arrivé second, n'a rien eu"));
			E.Compte = 3;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.SolS.IsValid() == false || E.SolS->GetFin() == 1, TEXT("serveur : le sac ramassé a disparu"));
		int32 RestesC = 0;
		for (TActorIterator<AHotPointSacAuSol> It(E.C()); It; ++It)
		{
			RestesC += (It->GetFin() == 0) ? 1 : 0;
		}
		E.Verifier(RestesC == 0, TEXT("invité : le sac a disparu chez lui aussi"));
		return true;
	}});

	Etapes.Add({TEXT("G maintenu (hôte) : il lance son butin vers l'invité ; le sac vole, atterrit, l'invité le voit au même endroit"), [](FHotPointT06sEssai& E)
	{
		E.Point = E.Hote->GetActorLocation();
		E.Sac(E.Hote.Get())->DemanderPoser(true);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			AHotPointSacAuSol* Sol = E.SolPres(E.Point, 600.0);
			if (!Sol)
			{
				return E.Depuis > 3.0 ? (E.Test->AddError(TEXT("Aucun sac lancé")), true) : false;
			}
			E.SolS = Sol;
			E.Verifier(Sol->EstEnVol(), TEXT("serveur : le sac vole"));
			E.Compte = 1;
			return false;
		}
		AHotPointSacAuSol* Sol = E.SolS.Get();
		if (!Sol || Sol->EstEnVol())
		{
			return E.Depuis > 10.0 ? (E.Test->AddError(TEXT("Le sac lancé vole encore après 10 s")), true) : false;
		}
		if (E.Compte == 1)
		{
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		const double Distance = FVector::Dist2D(Sol->GetActorLocation(), E.Point);
		E.Verifier(Distance > 60.0 && Distance < 1000.0, FString::Printf(TEXT("atterri à %.0f cm de l'hôte (très lourd : lancer × 0,35)"), Distance));
		AHotPointSacAuSol* SolC = E.CopieC(Sol, 60.0);
		E.Verifier(SolC && !SolC->EstEnVol(), TEXT("invité : le sac est posé au même endroit chez lui (à 60 cm près)"));
		E.Verifier(E.Sac(E.Hote.Get())->GetArgent() == 0 && E.Sac(E.Hote.Get())->GetContenu().Combien(TEXT("PANSEMENT")) == 2, TEXT("l'hôte garde son kit"));
		return true;
	}});

	Etapes.Add({TEXT("E 1 s (invité, par le réseau) : l'allié ramasse le sac lancé"), [](FHotPointT06sEssai& E)
	{
		const FVector Ici = E.SolS->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
		E.Placer(E.InviteS.Get(), Ici + FVector(-90.f, 0.f, 0.f), Ici);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(Sol, 60.0), E.C()->GetTimeSeconds());
			E.Compte = 1;
			return false;
		}
		if (Sol && Sol->GetFin() == 0)
		{
			return E.Depuis > 6.0 ? (E.Test->AddError(TEXT("L'invité n'a pas ramassé le sac en 5 s")), true) : false;
		}
		if (E.Compte == 1)
		{
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		E.Verifier(SacC->GetArgent() == 3800 && SacC->GetContenu().Combien(TEXT("LINGOT")) == 3 && SacC->GetTailleButin() == 4,
			FString::Printf(TEXT("invité : 3 800 $, 3 lingots, la montre ; sac de taille 4 (%d $)"), SacC->GetArgent()));
		return true;
	}});

	Etapes.Add({TEXT("sac à main en douce, de dos, sans témoin : VOL_CIVIL_DISCRET, le sac reste au civil"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		const FVector Civil = HotPointT06sReseau::Base + FVector(1500.f, 0.f, 0.f);
		AHotPointPersonnage* A = E.Poser(Civil, 0.f, EHotPointEquipe::Aucune);
		E.MainS = AHotPointSacAMain::Equiper(A, A->GetMesh());
		E.Valeur = E.MainS.IsValid() ? E.MainS->GetArgent() : -1;
		E.Placer(E.InviteS.Get(), Civil + FVector(-120.f, 0.f, 0.f), Civil);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAMain* Main = E.MainS.Get();
		if (!Main)
		{
			E.Test->AddError(TEXT("Aucun sac à main posé"));
			return true;
		}
		AHotPointSacAMain* MainC = nullptr;
		for (TActorIterator<AHotPointSacAMain> It(E.C()); It; ++It)
		{
			MainC = (FVector::Dist(It->GetActorLocation(), Main->GetActorLocation()) < 60.0) ? *It : MainC;
		}
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS || !MainC)
			{
				return E.Depuis > 6.0 ? (E.Test->AddError(TEXT("L'invité ne reçoit pas le sac à main")), true) : false;
			}
			const FHotPointInfoInteraction Info = MainC->DonnerInfoInteraction(E.InviteC.Get());
			E.Verifier(Info.bDisponible && FMath::IsNearlyEqual(Info.DureeMaintienS, 1.5f) && Info.Message.ToString().Contains(TEXT("douce")),
				FString::Printf(TEXT("invité, dans le dos : « %s » (1,5 s)"), *Info.Message.ToString()));
			E.Verifier(MainC->GetPorteur() != nullptr && MainC->GetAttachParentActor() != nullptr, TEXT("invité : le sac à main est accroché au civil"));
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), MainC, E.C()->GetTimeSeconds());
			E.T0 = E.TempsServeur();
			E.Compte = 1;
			return false;
		}
		if (E.Compte == 1)
		{
			if (Main->GetEtat() == EHotPointEtatSacAMain::Porte)
			{
				return E.TempsServeur() - E.T0 > 4.0 ? (E.Test->AddError(TEXT("Le vol en douce n'a pas abouti en 4 s")), true) : false;
			}
			const double Duree = E.TempsServeur() - E.T0;
			E.Verifier(Duree > 1.4 && Duree < 1.9, FString::Printf(TEXT("volé en %.2f s (1,5 s ; E envoyé par le réseau)"), Duree));
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(Main->GetEtat() == EHotPointEtatSacAMain::Vide && MainC && MainC->GetEtat() == EHotPointEtatSacAMain::Vide && Main->GetPorteur() != nullptr,
			TEXT("le sac reste au civil, vidé, chez les deux"));
		E.Verifier(E.CrimesActe(TEXT("VOL_CIVIL_DISCRET"), E.InviteS.Get()) == 1 && E.CrimesActe(TEXT("VOL_CIVIL_REMARQUE"), E.InviteS.Get()) == 0,
			TEXT("crime VOL_CIVIL_DISCRET (personne n'a rien vu)"));
		E.Verifier(E.Sac(E.InviteC.Get())->GetArgent() == E.Valeur, FString::Printf(TEXT("invité : %d $ du sac à main"), E.Valeur));
		return true;
	}});

	Etapes.Add({TEXT("en douce devant un témoin : VOL_CIVIL_REMARQUE"), [](FHotPointT06sEssai& E)
	{
		const FVector Civil = HotPointT06sReseau::Base + FVector(3000.f, 0.f, 0.f);
		AHotPointPersonnage* B = E.Poser(Civil, 0.f, EHotPointEquipe::Aucune);
		E.MainS = AHotPointSacAMain::Equiper(B, B->GetMesh());
		E.Placer(E.InviteS.Get(), Civil + FVector(-120.f, 0.f, 0.f), Civil);
		// le témoin, à 6 m, regarde le voleur
		const FVector Voleur = Civil + FVector(-120.f, 0.f, 0.f);
		E.Poser(Voleur + FVector(0.f, 600.f, 0.f), -90.f, EHotPointEquipe::Aucune);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAMain* Main = E.MainS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteS.Get(), TEXT("ServeurDebutInteraction"), Main, E.S()->GetTimeSeconds());
			E.Compte = 1;
			return false;
		}
		if (Main && Main->GetEtat() == EHotPointEtatSacAMain::Porte)
		{
			return E.Depuis > 8.0 ? (E.Test->AddError(TEXT("Le vol devant témoin n'a pas abouti")), true) : false;
		}
		E.Verifier(E.CrimesActe(TEXT("VOL_CIVIL_REMARQUE"), E.InviteS.Get()) == 1, TEXT("crime VOL_CIVIL_REMARQUE (le témoin a vu)"));
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.InviteS.Get());
		E.Verifier(Etat && Etat->EstRecherche(), TEXT("remarqué : recherché (ChaleurActes.csv, rend_recherche)"));
		return true;
	}});

	Etapes.Add({TEXT("arraché de face : VOL_CIVIL_ARRACHE, le sac jeté vide aux pieds du voleur"), [](FHotPointT06sEssai& E)
	{
		const FVector Civil = HotPointT06sReseau::Base + FVector(4500.f, 0.f, 0.f);
		AHotPointPersonnage* D = E.Poser(Civil, 0.f, EHotPointEquipe::Aucune);
		E.MainS = AHotPointSacAMain::Equiper(D, D->GetMesh());
		E.Placer(E.InviteS.Get(), Civil + FVector(120.f, 0.f, 0.f), Civil);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAMain* Main = E.MainS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			AHotPointSacAMain* MainC = E.CopieC(Main, 60.0);
			const FHotPointInfoInteraction Info = MainC ? MainC->DonnerInfoInteraction(E.InviteC.Get()) : FHotPointInfoInteraction();
			E.Verifier(Info.bDisponible && Info.DureeMaintienS <= 0.f && Info.Message.ToString().Contains(TEXT("Arracher")), FString::Printf(TEXT("invité, de face : « %s » (d'un coup)"), *Info.Message.ToString()));
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), MainC, E.C()->GetTimeSeconds());
			E.Compte = 1;
			return false;
		}
		if (Main && Main->GetEtat() == EHotPointEtatSacAMain::Porte)
		{
			return E.Depuis > 6.0 ? (E.Test->AddError(TEXT("L'arrachage n'a pas abouti")), true) : false;
		}
		if (E.Compte == 1)
		{
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		AHotPointSacAMain* MainC = E.CopieC(Main, 60.0);
		E.Verifier(E.CrimesActe(TEXT("VOL_CIVIL_ARRACHE"), E.InviteS.Get()) == 1, TEXT("crime VOL_CIVIL_ARRACHE"));
		E.Verifier(Main->GetEtat() == EHotPointEtatSacAMain::Jete && Main->GetPorteur() == nullptr && FVector::Dist2D(Main->GetActorLocation(), E.InviteS->GetActorLocation()) < 150.0,
			TEXT("serveur : jeté, vide, aux pieds du voleur"));
		E.Verifier(MainC && MainC->GetEtat() == EHotPointEtatSacAMain::Jete && MainC->GetAttachParentActor() == nullptr, TEXT("invité : il le voit au sol, décroché du civil"));
		return true;
	}});

	Etapes.Add({TEXT("mis à terre : il garde son sac (règle du créateur, 11/11)"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->AjouterArgent(900, true);
		E.Placer(E.InviteS.Get(), HotPointT06sReseau::Base + FVector(0.f, -800.f, 0.f), HotPointT06sReseau::Base + FVector(100.f, -800.f, 0.f));
		E.Valeur = SacS->GetValeurButin();
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.InviteS->GetComposantSante()->RecevoirDegats(1000.f, nullptr);
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		E.Verifier(E.InviteS->EstATerre(), TEXT("l'invité est à terre"));
		E.Verifier(E.SolPres(E.InviteS->GetActorLocation(), 300.0) == nullptr && E.Sac(E.InviteS.Get())->GetValeurButin() == E.Valeur,
			FString::Printf(TEXT("à terre, il garde son sac (%d $ de butin) : rien ne tombe"), E.Valeur));
		E.Verifier(SacC && SacC->GetValeurButin() == E.Valeur && SacC->GetTailleButin() > 0, TEXT("invité : son sac est toujours sur lui"));
		return true;
	}});

	Etapes.Add({TEXT("menotté : il garde son sac, un voleur le lui prend ; arrestation confirmée : tout saisi, poche sûre gardée, rien au sol"), [](FHotPointT06sEssai& E)
	{
		E.Camp(E.Hote.Get(), EHotPointEquipe::Police);
		// relevé par un allié voleur (UHotPointSante::PeutEtreRelevePar : même camp)
		AHotPointPersonnage* Allie = E.Poser(E.InviteS->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 150.f, 2.f), 0.f, EHotPointEquipe::Bandit);
		E.Civils.Add(Allie); // suivi seulement
		E.Verifier(E.InviteS->GetComposantSante()->ServeurRelever(Allie), TEXT("l'invité est relevé par un allié"));
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->ServeurChargerEquipement({ TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
		SacS->AjouterArgent(300, true);
		if (AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.InviteS.Get()))
		{
			Etat->ServeurDefinirRecherche(true);
		}
		E.Placer(E.InviteS.Get(), HotPointT06sReseau::Base + FVector(0.f, 1500.f, 0.f), HotPointT06sReseau::Base + FVector(100.f, 1500.f, 0.f));
		E.Placer(E.Hote.Get(), HotPointT06sReseau::Base + FVector(-100.f, 1500.f, 0.f), HotPointT06sReseau::Base + FVector(0.f, 1500.f, 0.f));
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointArrestation* Arrestation = E.InviteS->GetArrestation();
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const bool bPlaque = Arrestation->ServeurPlaquer(E.Hote.Get(), E.TempsServeur());
			const bool bMenotte = bPlaque && Arrestation->ServeurMenotter(E.Hote.Get());
			E.Verifier(bPlaque && bMenotte, TEXT("l'hôte policier plaque puis menotte l'invité (règles de Prison)"));
			E.Compte = 1;
			E.T0 = E.Depuis;
			return !bMenotte;
		}
		if (E.Compte == 1)
		{
			if (E.Depuis - E.T0 < DelaiReseauS)
			{
				return false;
			}
			E.Verifier(E.SolPres(E.InviteS->GetActorLocation(), 300.0) == nullptr && SacS->GetArgent() == 300 && SacS->PeutEtrePris(),
				TEXT("menotté : il garde son sac (300 $), rien ne tombe (GD §1, §9)"));
			E.Verifier(!SacS->ServeurPrendre(E.Hote.Get()) && SacS->GetArgent() == 300, TEXT("un policier ne le lui prend pas (la police saisit à la confirmation)"));
			AHotPointPersonnage* Allie = Cast<AHotPointPersonnage>(E.Civils.Last().Get());
			const int32 ArgentAllie = E.Sac(Allie)->GetArgent();
			E.Verifier(SacS->ServeurPrendre(Allie) && E.Sac(Allie)->GetArgent() == ArgentAllie + 300 && SacS->GetArgent() == 0,
				TEXT("un voleur lui prend son butin (300 $)"));
			E.Verifier(SacS->GetContenu().Combien(TEXT("PANSEMENT")) == 1 && SacS->GetContenu().PocheSure.Objet == TEXT("CARTE_BANCAIRE"),
				TEXT("son équipement et sa poche sûre restent sur lui"));
			// puis il porte de nouveau du butin, et il succombe : l'arrestation est confirmée
			SacS->AjouterArgent(1000, true);
			SacS->RecevoirObjet(TEXT("CARTOUCHES"), 10, 9);
			E.ScellesAvant = E.Sacs()->GetScelles().Num();
			if (UHotPointPrison* Prison = UHotPointPrison::Get(E.S()))
			{
				TArray<AActor*> Policiers = { E.Hote.Get() };
				HotPointT06sReseau::ConfirmerArrestation(*Prison, E.InviteS.Get(), Policiers);
			}
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 0.3)
		{
			return false;
		}
		const TArray<FHotPointScelle>& Scelles = E.Sacs()->GetScelles();
		E.Verifier(Scelles.Num() == E.ScellesAvant + 1 && Scelles.Last().Raison == TEXT("ARRESTATION") && Scelles.Last().Argent == 1000 && Scelles.Last().Valeur == 1000 + 10 * 9,
			FString::Printf(TEXT("arrestation confirmée : tout saisi (1 000 $ et 10 cartouches : %d $)"), Scelles.Num() > 0 ? Scelles.Last().Valeur : -1));
		E.Verifier(E.SolPres(E.InviteS->GetActorLocation(), 300.0) == nullptr && SacS->GetContenu().EstVide(), TEXT("rien ne tombe au sol ; son sac est vide"));
		const APawn* Pion = E.InviteS.Get();
		const FHotPointContenuSac Garde = E.Sacs()->ReprendrePourJoueur(Pion->GetPlayerState());
		E.Verifier(Garde.Argent == 0 && Garde.Combien(TEXT("CARTOUCHES")) == 0 && Garde.PocheSure.Objet == TEXT("CARTE_BANCAIRE"),
			TEXT("il ne garde que sa poche sûre, pour son personnage suivant"));
		return true;
	}});

	Etapes.Add({TEXT("tué : son sac se détache et reste où il est mort 4 min, abîmé"), [](FHotPointT06sEssai& E)
	{
		E.Sac(E.InviteS.Get())->AjouterArgent(700, true);
		E.Valeur = E.Sac(E.InviteS.Get())->GetValeurButin();
		E.Point = E.InviteS->GetActorLocation();
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			UHotPointBlessure* Blessure = E.InviteS->FindComponentByClass<UHotPointBlessure>();
			if (!Blessure)
			{
				E.Test->AddError(TEXT("Pas de composant de blessure (Prison) sur le personnage"));
				return true;
			}
			Blessure->ServeurMourir();
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		AHotPointSacAuSol* Sol = E.SolPres(E.Point, 300.0);
		E.SolS = Sol;
		E.Verifier(Sol && Sol->GetContenu().ValeurButin() == E.Valeur && Sol->EstAbime() && FMath::IsNearlyEqual(Sol->GetFinS() - E.TempsServeur(), 240.0, 5.0),
			FString::Printf(TEXT("tué : le sac (%d $) reste au sol, abîmé, 240 s (4 min)"), E.Valeur));
		AHotPointSacAuSol* SolC = E.CopieC(Sol);
		E.Verifier(SolC && SolC->EstAbime(), TEXT("invité : il voit le sac tombé, abîmé"));
		E.Verifier(E.Sac(E.InviteS.Get())->GetValeurButin() == 0, TEXT("le mort ne porte plus de butin"));
		return true;
	}});

	Etapes.Add({TEXT("un policier saisit le sac (E 1 s) : scellés"), [](FHotPointT06sEssai& E)
	{
		E.Camp(E.Hote.Get(), EHotPointEquipe::Police);
		const FVector Ici = E.SolS->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
		E.Placer(E.Hote.Get(), Ici + FVector(0.f, -100.f, 0.f), Ici);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			const FHotPointInfoInteraction Info = Sol->DonnerInfoInteraction(E.Hote.Get());
			E.Verifier(Info.Message.ToString().Contains(TEXT("Saisir")), FString::Printf(TEXT("policier : « %s »"), *Info.Message.ToString()));
			E.Valeur = Sol->GetContenu().ValeurButin();
			HotPointT06sAppeler(E.Hote.Get(), TEXT("ServeurDebutInteraction"), Sol, E.S()->GetTimeSeconds());
			E.Compte = 1;
			return false;
		}
		if (Sol && Sol->GetFin() == 0)
		{
			return E.Depuis > 5.0 ? (E.Test->AddError(TEXT("Le policier n'a pas saisi le sac")), true) : false;
		}
		const TArray<FHotPointScelle>& Scelles = E.Sacs()->GetScelles();
		E.Verifier(Scelles.Num() == E.ScellesAvant + 1 && Scelles.Last().Raison == TEXT("SAISI") && Scelles.Last().Valeur == E.Valeur,
			FString::Printf(TEXT("registre des scellés : SAISI, %d $"), E.Valeur));
		E.Verifier(E.Sac(E.Hote.Get())->GetArgent() == 0, TEXT("le policier n'a rien pris pour lui"));
		return true;
	}});

	Etapes.Add({TEXT("5 min au sol : scellés et nuage, chez les deux"), [](FHotPointT06sEssai& E)
	{
		FHotPointContenuSac Contenu;
		Contenu.AjouterArgent(100, false);
		E.SolS = AHotPointSacAuSol::Poser(E.S(), HotPointT06sReseau::Base + FVector(200.f, 600.f, 30.f), 0.f, MoveTemp(Contenu), false);
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolS.Get();
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			E.Verifier(Sol && FMath::IsNearlyEqual(Sol->GetFinS() - E.TempsServeur(), 300.0, 3.0), TEXT("le sac posé part aux scellés dans 300 s"));
			Sol->ServeurDefinirFin(E.TempsServeur() + 0.3);
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 0.3 + DelaiReseauS)
		{
			return false;
		}
		const TArray<FHotPointScelle>& Scelles = E.Sacs()->GetScelles();
		E.Verifier(Scelles.Num() == E.ScellesAvant + 1 && Scelles.Last().Raison == TEXT("DELAI") && Scelles.Last().Valeur == 100, TEXT("registre des scellés : DELAI, 100 $"));
		int32 VusC = 0;
		for (TActorIterator<AHotPointSacAuSol> It(E.C()); It; ++It)
		{
			VusC += It->GetFin() == 0 ? 1 : 0;
		}
		E.Verifier(VusC == 0, TEXT("invité : le sac a disparu"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sReseauTest, "HotPoint.T06s.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, false, &HotPointT06sConstruireReseau);
}

// ============================================================================================================
// HotPoint.T06s.ServeurDedie
// ============================================================================================================

static void HotPointT06sConstruireDedie(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("serveur dédié : butin, palier, G maintenu (lancer), l'invité reprend son sac"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->AjouterArgent(5000, true);
		SacS->RecevoirObjet(TEXT("MONTRE"), 1, 150);
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			E.Verifier(SacC->GetArgent() == 5000 && SacC->GetTailleButin() == 4 && SacC->GetPalierCharge() == 1, TEXT("invité : 5 000 $ et une montre, taille 4, palier moyen"));
			E.Verifier(FMath::IsNearlyEqual(E.InviteC->GetMouvement()->GetVitesseCourse(), E.Ligne.vitesse_course_cm_s * HotPointSacTables::Reglages().course_moyen, 0.5f),
				TEXT("invité : course × 0,88 chez lui (même palier que le serveur dédié)"));
			SacC->DemanderPoser(true);
			E.Point = E.InviteS->GetActorLocation();
			E.Compte = 1;
			return false;
		}
		if (E.Compte == 1)
		{
			AHotPointSacAuSol* Sol = E.SolPres(E.Point, 1500.0);
			if (!Sol || Sol->EstEnVol())
			{
				return E.Depuis > 12.0 ? (E.Test->AddError(TEXT("Pas de sac lancé posé au serveur dédié")), true) : false;
			}
			E.SolS = Sol;
			const double Distance = FVector::Dist2D(Sol->GetActorLocation(), E.Point);
			E.Verifier(Distance > 150.0 && Distance < 1200.0, FString::Printf(TEXT("lancé au palier moyen : atterri à %.0f cm"), Distance));
			const FVector Ici = Sol->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
			E.Placer(E.InviteS.Get(), Ici + FVector(-90.f, 0.f, 0.f), Ici);
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Compte == 2)
		{
			if (E.Depuis - E.T0 < DelaiReseauS)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.SolS.Get(), 60.0), E.C()->GetTimeSeconds());
			E.Compte = 3;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 1.0 + DelaiReseauS)
		{
			return false;
		}
		E.Verifier(SacC->GetArgent() == 5000 && SacC->GetContenu().Combien(TEXT("MONTRE")) == 1, TEXT("invité : il a repris son butin"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sDedieTest, "HotPoint.T06s.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sDedieTest::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, true, &HotPointT06sConstruireDedie);
}

// ============================================================================================================
// HotPoint.T06s.Tricheur
// ============================================================================================================

static void HotPointT06sConstruireTricheur(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("10 demandes G dans la même image : un seul sac"), [](FHotPointT06sEssai& E)
	{
		E.Sac(E.InviteS.Get())->AjouterArgent(400, true);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			for (int32 I = 0; I < 10; ++I)
			{
				E.Sac(E.InviteC.Get())->DemanderPoser(I % 2 == 0);
			}
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 2.0)
		{
			return false;
		}
		const int32 Poses = E.Compter<AHotPointSacAuSol>(E.S());
		E.Verifier(Poses == 1, FString::Printf(TEXT("%d sac(s) au serveur après 10 demandes"), Poses));
		for (TActorIterator<AHotPointSacAuSol> It(E.S()); It; ++It)
		{
			E.SolS = *It;
		}
		return true;
	}});

	Etapes.Add({TEXT("ramasser à 10 m : refusé"), [](FHotPointT06sEssai& E)
	{
		const FVector Ici = E.SolS->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
		E.Placer(E.InviteS.Get(), Ici + FVector(-1000.f, 0.f, 0.f), Ici);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.SolS.Get(), 60.0), E.C()->GetTimeSeconds());
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 2.5)
		{
			return false;
		}
		E.Verifier(E.SolS.IsValid() && E.SolS->GetFin() == 0 && E.Sac(E.InviteS.Get())->GetArgent() == 0, TEXT("le sac est toujours au sol, l'invité n'a rien"));
		return true;
	}});

	Etapes.Add({TEXT("contenu écrit chez l'invité : rien au serveur"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		if (FStructProperty* Propriete = CastField<FStructProperty>(UHotPointSac::StaticClass()->FindPropertyByName(TEXT("Contenu"))))
		{
			FHotPointContenuSac* Copie = Propriete->ContainerPtrToValuePtr<FHotPointContenuSac>(SacC);
			Copie->Argent = 99999;
		}
		SacC->ServeurDefinirContenu(FHotPointContenuSac()); // un client ne peut rien définir
		SacC->DemanderPoser();                               // il « pose » son faux argent
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < 2.0)
		{
			return false;
		}
		E.Verifier(E.Sac(E.InviteS.Get())->GetArgent() == 0 && E.Compter<AHotPointSacAuSol>(E.S()) == 1, TEXT("serveur : 0 $ chez l'invité, aucun nouveau sac"));
		return true;
	}});

	Etapes.Add({TEXT("un policier ne ramasse jamais : il saisit"), [](FHotPointT06sEssai& E)
	{
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
		const FVector Ici = E.SolS->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
		E.Placer(E.InviteS.Get(), Ici + FVector(-90.f, 0.f, 0.f), Ici);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.SolS.Get(), 60.0), E.C()->GetTimeSeconds());
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.SolS.IsValid() && E.SolS->GetFin() == 0)
		{
			return E.Depuis - E.T0 > 4.0 ? (E.Test->AddError(TEXT("Le policier n'a pas saisi")), true) : false;
		}
		E.Verifier(E.Sac(E.InviteS.Get())->GetArgent() == 0 && E.Sacs()->GetScelles().Num() == E.ScellesAvant + 1, TEXT("saisi : aux scellés, rien pour le policier"));
		E.Verifier(!E.Sac(E.InviteS.Get())->AjouterArgent(100, true) && E.Sac(E.InviteS.Get())->RecevoirObjet(TEXT("MONTRE")) == 1, TEXT("un policier ne reçoit pas de butin"));
		return true;
	}});

	Etapes.Add({TEXT("un policier ne vole pas un sac à main"), [](FHotPointT06sEssai& E)
	{
		const FVector Civil = HotPointT06sReseau::Base + FVector(1500.f, 0.f, 0.f);
		AHotPointPersonnage* A = E.Poser(Civil, 0.f, EHotPointEquipe::Aucune);
		E.MainS = AHotPointSacAMain::Equiper(A, A->GetMesh());
		E.Placer(E.InviteS.Get(), Civil + FVector(120.f, 0.f, 0.f), Civil);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < DelaiReseauS)
			{
				return false;
			}
			HotPointT06sAppeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.MainS.Get(), 60.0), E.C()->GetTimeSeconds());
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 2.0)
		{
			return false;
		}
		E.Verifier(E.MainS.IsValid() && E.MainS->GetEtat() == EHotPointEtatSacAMain::Porte && E.CrimesActe(TEXT("VOL_CIVIL_ARRACHE"), E.InviteS.Get()) == 0, TEXT("le sac à main reste au civil"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sTricheurTest, "HotPoint.T06s.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sTricheurTest::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, false, &HotPointT06sConstruireTricheur);
}

// ============================================================================================================
// HotPoint.T06s.Rattrapage
// ============================================================================================================

static void HotPointT06sConstruireRattrapage(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("l'invité loin : un sac posé, un sac à main arraché, l'hôte chargé"), [](FHotPointT06sEssai& E)
	{
		E.Placer(E.InviteS.Get(), FVector(-18000.f, 0.f, 2.f), FVector(-17900.f, 0.f, 2.f));
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			UHotPointSac* SacHote = E.Sac(E.Hote.Get());
			SacHote->AjouterArgent(800, true);
			E.Verifier(SacHote->ServeurPoser() != nullptr, TEXT("l'hôte pose 800 $"));
			SacHote->AjouterArgent(2000, true);
			AHotPointPersonnage* A = E.Poser(E.Hote->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(400.f, 0.f, 2.f), 180.f, EHotPointEquipe::Aucune);
			E.MainS = AHotPointSacAMain::Equiper(A, A->GetMesh());
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.Depuis - E.T0 < 1.0)
			{
				return false;
			}
			// l'hôte arrache le sac à main, de face
			const FVector Civil = E.MainS->GetPorteur()->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 2.f);
			E.Placer(E.Hote.Get(), Civil + FVector(-120.f, 0.f, 0.f), Civil);
			HotPointT06sAppeler(E.Hote.Get(), TEXT("ServeurDebutInteraction"), E.MainS.Get(), E.S()->GetTimeSeconds());
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 2.0)
		{
			return false;
		}
		E.Verifier(E.MainS->GetEtat() == EHotPointEtatSacAMain::Jete, TEXT("serveur : sac à main arraché, jeté"));
		// d'autres civils (S11) portent leur sac à main dans le monde : on cherche celui qui vient d'être arraché, à son emplacement
		int32 ProchesChezInvite = 0;
		for (TActorIterator<AHotPointSacAMain> It(E.C()); It; ++It)
		{
			ProchesChezInvite += FVector::Dist2D(It->GetActorLocation(), E.MainS->GetActorLocation()) < 3000.0 ? 1 : 0;
		}
		E.Verifier(E.Compter<AHotPointSacAuSol>(E.C()) == 0 && ProchesChezInvite == 0, FString::Printf(TEXT("invité loin : il n'a reçu ni le sac ni le sac à main arraché (hors de portée réseau) : sacs au sol %d, sacs à main près du lieu %d"), E.Compter<AHotPointSacAuSol>(E.C()), ProchesChezInvite));
		return true;
	}});

	Etapes.Add({TEXT("l'invité s'approche : tout arrive dans son état"), [](FHotPointT06sEssai& E)
	{
		E.Placer(E.InviteS.Get(), E.Hote->GetActorLocation() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 500.f, 2.f), E.Hote->GetActorLocation());
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* SolS = nullptr;
		for (TActorIterator<AHotPointSacAuSol> It(E.S()); It; ++It)
		{
			SolS = *It;
		}
		AHotPointSacAuSol* SolC = E.CopieC(SolS, 60.0);
		AHotPointSacAMain* MainC = E.CopieC(E.MainS.Get(), 80.0);
		if ((!SolC || !MainC) && E.Depuis < 10.0)
		{
			return false;
		}
		E.Verifier(SolC && SolC->GetTaille() == 2 && SolC->GetValeurAffichee() == 800 && SolC->GetModele() == EHotPointModeleSac::SacSport01,
			TEXT("le sac posé arrive : taille 2, ≈ 800 $, petit sac de sport"));
		E.Verifier(MainC && MainC->GetEtat() == EHotPointEtatSacAMain::Jete, TEXT("le sac à main arrive jeté au sol"));
		UHotPointSac* SacHoteC = E.Sac(E.HoteC());
		E.Verifier(SacHoteC && SacHoteC->GetTailleButin() == 3 && SacHoteC->GetMeshButin() && SacHoteC->GetMeshButin()->IsVisible(),
			TEXT("il voit le sac de butin de l'hôte (2 000 $ et le sac à main : taille 3)"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sRattrapageTest, "HotPoint.T06s.Rattrapage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sRattrapageTest::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, false, &HotPointT06sConstruireRattrapage);
}

// ============================================================================================================
// HotPoint.T06s.Charge15
// ============================================================================================================

static void HotPointT06sConstruireCharge15(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("15 personnages, sans butin : octets reçus par l'invité au repos (référence)"), [](FHotPointT06sEssai& E)
	{
		for (int32 I = 0; I < 13; ++I)
		{
			E.Poser(HotPointT06sReseau::Base + FVector(300.f * static_cast<float>(I % 5), 800.f + 300.f * static_cast<float>(I / 5), 0.f), 0.f,
				I < 6 ? EHotPointEquipe::Bandit : EHotPointEquipe::Police);
		}
	}, [](FHotPointT06sEssai& E)
	{
		UNetDriver* Pilote = E.C()->GetNetDriver();
		const int64 Octets = (Pilote && Pilote->ServerConnection) ? Pilote->ServerConnection->InTotalBytes : 0;
		if (E.Compte == 0)
		{
			if (E.Depuis < 4.0)
			{
				return false;
			}
			E.OctetsDebut = Octets;
			E.T0 = E.Depuis;
			E.Compte = 1;
			return false;
		}
		if (E.Depuis - E.T0 < 10.0)
		{
			return false;
		}
		E.Mesure = static_cast<double>(Octets - E.OctetsDebut) / (E.Depuis - E.T0);
		HotPointT06sReseau::Ecrire(FString::Printf(TEXT("référence : %.0f octets/s reçus par l'invité au repos, 15 personnages sans butin"), E.Mesure));
		return true;
	}});

	Etapes.Add({TEXT("les mêmes chargés (butin visible) et 10 sacs au sol : octets en plus au repos, coût des sacs au serveur"), [](FHotPointT06sEssai& E)
	{
		E.Valeur = static_cast<int32>(E.Mesure); // la référence
		for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
		{
			if (UHotPointSac* Sac = E.Sac(*It))
			{
				Sac->AjouterArgent(3000, true);
				Sac->RecevoirObjet(TEXT("MONTRE"), 1, 150);
			}
		}
		for (int32 I = 0; I < 10; ++I)
		{
			FHotPointContenuSac Contenu;
			Contenu.AjouterArgent(500 + 100 * I, true);
			AHotPointSacAuSol::Poser(E.S(), HotPointT06sReseau::Base + FVector(-400.f - 150.f * static_cast<float>(I), 0.f, 30.f), 0.f, MoveTemp(Contenu), false);
		}
		E.Mesure = 0.0;
	}, [](FHotPointT06sEssai& E)
	{
		UNetDriver* Pilote = E.C()->GetNetDriver();
		const int64 Octets = (Pilote && Pilote->ServerConnection) ? Pilote->ServerConnection->InTotalBytes : 0;
		if (E.Compte == 0)
		{
			if (E.Depuis < 4.0)
			{
				return false;
			}
			int32 Sacs = 0;
			for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
			{
				Sacs += E.Sac(*It) ? 1 : 0;
			}
			E.Verifier(Sacs >= 15, FString::Printf(TEXT("%d personnages avec un sac au serveur"), Sacs));
			E.Verifier(E.Compter<AHotPointSacAuSol>(E.C()) == 10, FString::Printf(TEXT("l'invité a les 10 sacs au sol (%d)"), E.Compter<AHotPointSacAuSol>(E.C())));
			E.OctetsDebut = Octets;
			E.T0 = E.Depuis;
			E.Compte = 1;
			return false;
		}
		// le coût de toutes les images des sacs (personnages et sols) au serveur, mesuré une fois par seconde sur 60 images
		if (static_cast<int32>(E.Depuis - E.T0) > E.Compte - 1)
		{
			++E.Compte;
			TArray<UHotPointSac*> Portes;
			for (TActorIterator<AHotPointPersonnage> It(E.S()); It; ++It)
			{
				if (UHotPointSac* Sac = E.Sac(*It))
				{
					Portes.Add(Sac);
				}
			}
			TArray<AHotPointSacAuSol*> Sols;
			for (TActorIterator<AHotPointSacAuSol> It(E.S()); It; ++It)
			{
				Sols.Add(*It);
			}
			const double Debut = FPlatformTime::Seconds();
			for (int32 Image = 0; Image < 60; ++Image)
			{
				for (UHotPointSac* Sac : Portes)
				{
					Sac->TickComponent(1.f / 60.f, LEVELTICK_All, nullptr);
				}
				if (Image % 15 == 0) // les sacs au sol pensent 4 fois par seconde
				{
					for (AHotPointSacAuSol* Sol : Sols)
					{
						Sol->Tick(0.25f);
					}
				}
			}
			E.Mesure = FMath::Max(E.Mesure, (FPlatformTime::Seconds() - Debut) * 1000.0 / 60.0);
		}
		if (E.Depuis - E.T0 < 10.0)
		{
			return false;
		}
		const double ParSeconde = static_cast<double>(Octets - E.OctetsDebut) / (E.Depuis - E.T0);
		const double EnPlus = ParSeconde - static_cast<double>(E.Valeur);
		E.Verifier(EnPlus < BudgetOctetsParSeconde, FString::Printf(TEXT("invité au repos : %.0f octets/s avec les sacs, %d sans : %.0f en plus (budget %.0f)"), ParSeconde, E.Valeur, EnPlus, BudgetOctetsParSeconde));
		E.Verifier(E.Mesure < BudgetMsParImage, FString::Printf(TEXT("serveur : %.4f ms par image pour 15 sacs portés et 10 au sol (budget %.2f ms)"), E.Mesure, BudgetMsParImage));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sCharge15Test, "HotPoint.T06s.Charge15", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sCharge15Test::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, false, &HotPointT06sConstruireCharge15);
}

// ============================================================================================================
// HotPoint.T06s.Cycle (ce que la revue « rien ne manque » du 11/11 a trouvé sans essai)
// ============================================================================================================

static void HotPointT06sConstruireCycle(FHotPointT06sEssai& Essai, TArray<FHotPointT06sEtape>& Etapes)
{
	using namespace HotPointT06sReseau;
	Etapes.Add(HotPointT06sPrets());

	Etapes.Add({TEXT("G : 0,5 s entre deux demandes ; un seul sac posé par joueur"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->AjouterArgent(300, true);
		E.SolS = SacS->ServeurPoser();
		SacS->AjouterArgent(300, true);
		E.Verifier(E.SolS.IsValid() && SacS->ServeurPoser() == nullptr, TEXT("le 1er G pose ; un 2e G dans la même image est refusé (0,5 s)"));
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < 0.7)
		{
			return false;
		}
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		E.Verifier(SacS->ServeurPoser() == nullptr && SacS->GetArgent() == 300, TEXT("0,7 s après : refusé, son premier sac est encore au sol (GD §1, un sac au plus)"));
		E.SolS->ServeurAuxScelles(TEXT("DELAI"));
		AHotPointSacAuSol* Deuxieme = SacS->ServeurPoser();
		E.Verifier(Deuxieme != nullptr, TEXT("le premier parti : il peut poser le second"));
		if (Deuxieme)
		{
			Deuxieme->ServeurAuxScelles(TEXT("DELAI"));
		}
		return true;
	}});

	Etapes.Add({TEXT("très lourd : ni saut ni course, chez le serveur et chez l'invité"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		E.Sac(E.InviteS.Get())->RecevoirObjet(TEXT("LINGOT"), 4, 500);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.Sac(E.InviteC.Get())->GetPalierCharge() == 3 && !E.InviteS->GetCharacterMovement()->CanAttemptJump() && !E.InviteC->GetCharacterMovement()->CanAttemptJump(),
			TEXT("4 lingots : très lourd, le saut refusé chez les deux"));
		E.Kit(E.InviteS.Get());
		return true;
	}});

	Etapes.Add({TEXT("extraction : le butin sort (+25 % en temps bonus, part chaude), l'équipement reste"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->AjouterArgent(1000, true);
		SacS->RecevoirObjet(TEXT("MONTRE"), 1, 200);
		int32 Chaude = -1;
		const int32 Valeur = SacS->ServeurExtraire(true, &Chaude);
		E.Verifier(Valeur == 1500 && Chaude == 1000, FString::Printf(TEXT("1 200 $ extraits en temps bonus : %d $ (1 500 attendus), dont 1 000 chauds (%d)"), Valeur, Chaude));
		E.Verifier(SacS->GetArgent() == 0 && SacS->GetContenu().Combien(TEXT("MONTRE")) == 0 && SacS->GetContenu().Combien(TEXT("PANSEMENT")) == 2,
			TEXT("le sac garde son équipement (extraire avec son équipement, c'est le garder)"));
	}, nullptr});

	Etapes.Add({TEXT("fin de partie : tout est perdu sauf la poche sûre ; la poche sûre refuse le butin"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		SacS->ServeurChargerEquipement({ TEXT("PANSEMENT") }, TEXT("LINGOT"));
		E.Verifier(SacS->GetContenu().PocheSure.EstVide(), TEXT("un lingot ne va pas dans la poche sûre (du butin)"));
		SacS->ServeurChargerEquipement({ TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
		SacS->AjouterArgent(500, true);
		const int32 Perdu = SacS->ServeurFinDePartie();
		E.Verifier(Perdu == 500 && SacS->GetArgent() == 0 && SacS->GetContenu().Cases.Num() == 0 && SacS->GetContenu().PocheSure.Objet == TEXT("CARTE_BANCAIRE"),
			TEXT("45:00 : 500 $ et le pansement perdus, le badge de la poche sûre gardé"));
	}, nullptr});

	Etapes.Add({TEXT("départ : le personnage disparaît, son sac tombe, sa poche sûre suit le joueur"), [](FHotPointT06sEssai& E)
	{
		AHotPointPersonnage* X = E.Poser(HotPointT06sReseau::Base + FVector(600.f, 1200.f, 0.f), 0.f, EHotPointEquipe::Bandit);
		E.Civils.Add(X); // suivi seulement
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			AHotPointPersonnage* X = Cast<AHotPointPersonnage>(E.Civils.Last().Get());
			UHotPointSac* SacX = E.Sac(X);
			SacX->ServeurChargerEquipement({ TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
			SacX->AjouterArgent(600, true);
			E.Point = X->GetActorLocation();
			E.Civils.Add(X->GetPlayerState());
			X->Destroy();
			E.Compte = 1;
			return false;
		}
		APlayerState* Etat = Cast<APlayerState>(E.Civils.Last().Get());
		if (E.Compte == 1)
		{
			AHotPointSacAuSol* Sol = E.SolPres(E.Point, 200.0);
			E.Verifier(Sol && Sol->GetContenu().Argent == 600 && Sol->GetContenu().Combien(TEXT("PANSEMENT")) == 1 && Sol->GetContenu().PocheSure.EstVide(),
				TEXT("parti : 600 $ et le pansement tombent là où il était (L3) ; pas la poche sûre"));
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AHotPointPersonnage* Y = E.S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(E.Point + FVector(300.f, 0.f, 0.f)), Param);
			if (Y)
			{
				Y->SetPlayerState(Etat);
			}
			E.Civils.Add(Y);
			E.Compte = 2;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 0.5)
		{
			return false;
		}
		AHotPointPersonnage* Y = Cast<AHotPointPersonnage>(E.Civils.Last().Get());
		E.Verifier(Y && E.Sac(Y) && E.Sac(Y)->GetContenu().PocheSure.Objet == TEXT("CARTE_BANCAIRE"), TEXT("son personnage suivant retrouve le badge de sa poche sûre (GD §7.3)"));
		return true;
	}});

	Etapes.Add({TEXT("arrestation confirmée : tout saisi, rien au sol ; son personnage suivant ne retrouve que sa poche sûre"), [](FHotPointT06sEssai& E)
	{
		AHotPointPersonnage* X = E.Poser(HotPointT06sReseau::Base + FVector(600.f, -1200.f, 0.f), 0.f, EHotPointEquipe::Bandit);
		E.Civils.Add(X); // suivi seulement
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 0.5)
			{
				return false;
			}
			AHotPointPersonnage* X = Cast<AHotPointPersonnage>(E.Civils.Last().Get());
			UHotPointSac* SacX = E.Sac(X);
			SacX->ServeurChargerEquipement({ TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
			SacX->AjouterArgent(2000, true);
			E.Point = X->GetActorLocation();
			E.ScellesAvant = E.Sacs()->GetScelles().Num();
			if (UHotPointPrison* Prison = UHotPointPrison::Get(E.S()))
			{
				TArray<AActor*> Policiers;
				HotPointT06sReseau::ConfirmerArrestation(*Prison, X, Policiers);
			}
			E.Verifier(SacX->GetContenu().EstVide() && E.SolPres(E.Point, 300.0) == nullptr && E.Sacs()->GetScelles().Num() == E.ScellesAvant + 1
				&& E.Sacs()->GetScelles().Last().Argent == 2000, TEXT("arrestation confirmée : 2 000 $ et le pansement saisis, rien au sol, son sac vide"));
			E.Civils.Add(X->GetPlayerState());
			X->Destroy();
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AHotPointPersonnage* Y = E.S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(E.Point + FVector(300.f, 0.f, 0.f)), Param);
			if (Y)
			{
				Y->SetPlayerState(Cast<APlayerState>(E.Civils.Last().Get()));
				// comme Prison au retour au QG (TransferAuQG) : son kit n'est pas encore donné, le kit reprendra ce qu'il a gardé
				if (UHotPointSac* SacY = E.Sac(Y))
				{
					SacY->ServeurReprendreGarde();
				}
			}
			E.Civils.Add(Y);
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < 0.5)
		{
			return false;
		}
		AHotPointPersonnage* Y = Cast<AHotPointPersonnage>(E.Civils.Last().Get());
		const UHotPointSac* SacY = Y ? E.Sac(Y) : nullptr;
		E.Verifier(SacY && SacY->GetArgent() == 0 && SacY->GetContenu().PocheSure.Objet == TEXT("CARTE_BANCAIRE") && SacY->GetContenu().Combien(TEXT("CROCHETS_1")) == 1,
			TEXT("au QG, son personnage suivant a son kit et le badge de sa poche sûre, aucun argent"));
		E.Verifier(E.SolPres(E.Point, 300.0) == nullptr, TEXT("le corps disparu n'a rien laissé au sol"));
		return true;
	}});

	Etapes.Add({TEXT("tombé hors du monde : scellés tout de suite"), [](FHotPointT06sEssai& E)
	{
		const AWorldSettings* Reglages = E.S()->GetWorldSettings();
		FHotPointContenuSac Contenu;
		Contenu.AjouterArgent(100, true);
		E.SolS = AHotPointSacAuSol::Poser(E.S(), FVector(HotPointT06sReseau::Base.X, HotPointT06sReseau::Base.Y, Reglages->KillZ + 100.f), 0.f, MoveTemp(Contenu), false);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < 1.0)
		{
			return false;
		}
		const TArray<FHotPointScelle>& Scelles = E.Sacs()->GetScelles();
		E.Verifier(Scelles.Num() == E.ScellesAvant + 1 && Scelles.Last().Raison == TEXT("EAU") && Scelles.Last().Valeur == 100, TEXT("registre des scellés : EAU (hors du monde), 100 $"));
		return true;
	}});

	Etapes.Add({TEXT("le statut tombe, le sac se voit toujours : recherché de nouveau"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		E.Sac(E.InviteS.Get())->AjouterArgent(500, true);
		AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.InviteS.Get());
		Etat->ServeurDefinirRecherche(false);
		UHotPointEvenements::Get(E.S())->DiffuserStatutRechercheChange(E.InviteS.Get(), false);
	}, [](FHotPointT06sEssai& E)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(E.InviteS.Get());
		E.Verifier(Etat && Etat->EstRecherche(), TEXT("500 $ visibles sur le dos : de nouveau recherché (GD §8)"));
		return true;
	}});

	Etapes.Add({TEXT("le civil disparaît avec son sac à main : le sac disparaît aussi"), [](FHotPointT06sEssai& E)
	{
		AHotPointPersonnage* Civil = E.Poser(HotPointT06sReseau::Base + FVector(1500.f, 1500.f, 0.f), 0.f, EHotPointEquipe::Aucune);
		E.MainS = AHotPointSacAMain::Equiper(Civil, Civil->GetMesh());
		Civil->Destroy();
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < 0.2)
		{
			return false;
		}
		E.Verifier(!E.MainS.IsValid() || E.MainS->IsActorBeingDestroyed(), TEXT("aucun sac à main orphelin"));
		return true;
	}});

	Etapes.Add({TEXT("sac plein : ce que donne une sacoche à outils tombe à ses pieds"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		for (int32 I = 0; I < 4; ++I)
		{
			SacS->RecevoirObjet(TEXT("MONTRE"), 1, 100 + I);
		}
		E.Point = E.InviteS->GetActorLocation();
		SacS->RecevoirObjet(TEXT("SACOCHE_OUTILS"));
	}, [](FHotPointT06sEssai& E)
	{
		AHotPointSacAuSol* Sol = E.SolPres(E.Point, 200.0);
		E.Verifier(Sol && Sol->GetContenu().Combien(TEXT("PIED_DE_BICHE")) == 1 && Sol->GetModele() != EHotPointModeleSac::SacSport01,
			TEXT("le pied-de-biche, sans place, tombe dans un petit sac à ses pieds (rien n'est détruit)"));
		if (Sol)
		{
			Sol->ServeurAuxScelles(TEXT("DELAI"));
		}
		return true;
	}});

	Etapes.Add({TEXT("doses de relevage : rangées dans le sac, comptées et utilisées par Prison"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		E.Sac(E.InviteS.Get())->RecevoirObjet(TEXT("DOSE_RELEVAGE"), 2);
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointPrison* Prison = UHotPointPrison::Get(E.S());
		if (!Prison)
		{
			E.Test->AddError(TEXT("Pas de sous-système Prison"));
			return true;
		}
		if (E.Compte == 0)
		{
			E.Verifier(Prison->CompterDoses && Prison->CompterDoses(E.InviteS.Get()) == 2 && Prison->ADose(E.InviteS.Get()), TEXT("Prison compte 2 doses dans le sac"));
			E.Verifier(Prison->UtiliserDose(E.InviteS.Get()) && E.Sac(E.InviteS.Get())->GetContenu().Combien(TEXT("DOSE_RELEVAGE")) == 1, TEXT("une dose utilisée : il en reste 1"));
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.Sac(E.InviteC.Get())->GetContenu().Combien(TEXT("DOSE_RELEVAGE")) == 1, TEXT("invité : il voit 1 dose dans son sac"));
		return true;
	}});

	Etapes.Add({TEXT("fouille : l'arme et les munitions trouvées vont aux armes du voleur (S8), l'argent au sac"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
	}, [](FHotPointT06sEssai& E)
	{
		UHotPointLieux* Lieux = UHotPointLieux::Get(E.S());
		UHotPointArmes* AS = UHotPointArmes::De(E.InviteS.Get());
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		if (!Lieux || !AS || !SacS)
		{
			E.Test->AddError(TEXT("Pas de fouille, d'armes ou de sac sur l'invité"));
			return true;
		}
		if (E.Compte == 0)
		{
			const int32 Lourde = AS->GetReserveLourde();
			const int32 Argent = SacS->GetArgent();
			int32 SolsAvant = 0;
			for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It)
			{
				++SolsAvant;
			}
			// ce que la fouille d'une armurerie peut donner (Butin.csv) : un fusil de précision, 50 balles lourdes, et de l'argent
			TArray<FHotPointObjetTire> Objets;
			Objets.Add({ TEXT("ARME"), TEXT("FUSIL_PRECISION"), 1, true });
			Objets.Add({ TEXT("MUNITIONS"), TEXT("LOURD"), 50, true });
			Objets.Add({ TEXT("PIECES"), NAME_None, 120, true });
			TArray<FHotPointObjetTire> Reste;
			Lieux->Remettre(E.InviteS.Get(), Objets, Reste);
			int32 SolsApres = 0;
			for (TActorIterator<AHotPointArmeAuSol> It(E.S()); It; ++It)
			{
				++SolsApres;
			}
			E.Verifier(Reste.Num() == 0, FString::Printf(TEXT("tout est pris : rien ne reste dans le point (%d)"), Reste.Num()));
			E.Verifier(AS->Porte(TEXT("FUSIL_PRECISION")) || SolsApres == SolsAvant + 1,
				TEXT("le fusil de précision : dans un emplacement libre, ou posé à ses pieds (deux armes déjà portées, E pour le prendre)"));
			E.Verifier(AS->GetReserveLourde() >= Lourde + 50, FString::Printf(TEXT("réserve lourde : %d → %d (+50 et le chargeur du fusil)"), Lourde, AS->GetReserveLourde()));
			E.Verifier(SacS->GetArgent() == Argent + 120, TEXT("les 120 $ vont dans le sac"));
			E.Valeur = AS->GetReserveLourde();
			E.Compte = 1;
			E.T0 = E.Depuis;
			return false;
		}
		if (E.Depuis - E.T0 < DelaiReseauS)
		{
			return false;
		}
		const UHotPointArmes* AC = UHotPointArmes::De(E.InviteC.Get());
		E.Verifier(AC && AC->GetReserveLourde() == E.Valeur, TEXT("invité : il voit sa réserve lourde à jour"));
		return true;
	}});

	Etapes.Add({TEXT("payer (commerces) : l'argent froid d'abord, puis le chaud ; refusé sans rien prendre s'il manque"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		FHotPointContenuSac Contenu = SacS->GetContenu();
		Contenu.Argent = 100;
		Contenu.ArgentChaud = 60;
		SacS->ServeurDefinirContenu(Contenu);
		E.Verifier(SacS->ServeurPayer(50) && SacS->GetArgent() == 50 && SacS->GetContenu().ArgentChaud == 50, TEXT("50 $ payés : les 40 froids, puis 10 chauds (reste 50 $, tous chauds)"));
		E.Verifier(!SacS->ServeurPayer(60) && SacS->GetArgent() == 50 && SacS->GetContenu().ArgentChaud == 50, TEXT("60 $ demandés, 50 $ portés : refusé, rien pris"));
		E.Verifier(SacS->ServeurPayer(0) && SacS->GetArgent() == 50, TEXT("0 $ : rien à payer"));
	}, nullptr});

	Etapes.Add({TEXT("arrêté par les militaires (Forces) : butin et équipement saisis, poche sûre gardée, rien au sol"), [](FHotPointT06sEssai& E)
	{
		UHotPointSac* SacS = E.Sac(E.InviteS.Get());
		UHotPointForces* Forces = UHotPointForces::Get(E.S());
		if (!Forces)
		{
			E.Test->AddError(TEXT("Pas de sous-système Forces"));
			return;
		}
		SacS->ServeurChargerEquipement({ TEXT("PANSEMENT"), TEXT("CROCHETS_1") }, TEXT("CARTE_BANCAIRE"));
		SacS->AjouterArgent(800, true);
		SacS->RecevoirObjet(TEXT("MONTRE"), 1, 150);
		E.Point = E.InviteS->GetActorLocation();
		HotPointT06sReseau::DiffuserMilitaires(*Forces, E.InviteS->GetPlayerState(), E.InviteS.Get(), E.Hote.Get());
		E.Verifier(SacS->GetArgent() == 0 && SacS->GetContenu().Cases.Num() == 0 && SacS->GetContenu().PocheSure.Objet == TEXT("CARTE_BANCAIRE"),
			TEXT("800 $, la montre, le pansement et les crochets saisis ; le badge de la poche sûre gardé"));
		const TArray<FHotPointScelle>& Scelles = E.Sacs()->GetScelles();
		E.Verifier(Scelles.Num() == E.ScellesAvant + 1 && Scelles.Last().Raison == TEXT("MILITAIRES") && Scelles.Last().Valeur == 950,
			FString::Printf(TEXT("aux scellés « MILITAIRES » : 950 $ de butin (%d)"), Scelles.Num() > 0 ? Scelles.Last().Valeur : -1));
		E.Verifier(E.SolPres(E.Point, 400.0) == nullptr, TEXT("rien ne tombe au sol"));
	}, nullptr});

	Etapes.Add({TEXT("rangé policier après l'apparition : il reçoit le kit de la police"), [](FHotPointT06sEssai& E)
	{
		E.Kit(E.InviteS.Get());
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
	}, [](FHotPointT06sEssai& E)
	{
		if (E.Depuis < DelaiReseauS)
		{
			return false;
		}
		const UHotPointSac* SacC = E.Sac(E.InviteC.Get());
		E.Verifier(SacC && SacC->GetContenu().Combien(TEXT("PANSEMENT")) == 3 && SacC->GetContenu().Combien(TEXT("CROCHETS_1")) == 0 && SacC->EstPolicier(),
			TEXT("invité policier : 3 pansements, plus de crochets (kit de son camp)"));
		E.Verifier(SacC && SacC->GetMeshDos() && SacC->GetMeshDos()->GetSkinnedAsset() && SacC->GetMeshDos()->GetSkinnedAsset()->GetName() == TEXT("SK_Backpack02"),
			TEXT("son sac à dos est celui de la police (SK_Backpack02)"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sCycleTest, "HotPoint.T06s.Cycle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06sCycleTest::RunTest(const FString& Parameters)
{
	return HotPointT06sDemarrer(this, false, &HotPointT06sConstruireCycle);
}

#endif
