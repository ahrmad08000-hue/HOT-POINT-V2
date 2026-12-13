// Essais réseau de la tâche T06a, lot 2 (fiche TASKS/T06a-lieux-fouille-butin.md, « Plan détaillé du lot 2 », tâche 6 : E10).
// Carte /Game/Maps/L_Quartier_Proto, mode de jeu du prototype (remis après, sans enregistrer) ; invité à 50 ms par sens et 1 % de pertes
// (comme T05a, T05b, T08a, TP1) ; aides recopiées de HotPointT05bTest.cpp l.1474-1518 et HotPointTP1ReseauTest.cpp l.635-678.
//   HotPoint.T06a.Reseau       : hôte + invité : l'invité reçoit lieux, murs et points ; il crochète (6 s au serveur) puis force (2 s,
//                                alarme) ; l'hôte voit l'occupant et l'état ; l'invité aussi ; aucun écart d'état à la fin
//   HotPoint.T06a.ServeurDedie : les mêmes étapes avec un serveur dédié dans le même programme (PIE_Client)
//   HotPoint.T06a.Tricheur     : demande à 10 m, en policier, 10 demandes de suite, fin demandée avant le temps : aucun effet en trop
//   HotPoint.T06a.Rattrapage   : l'invité loin (hors de portée réseau des points) pendant une fouille et une alarme : le lieu (toujours
//                                envoyé) sonne chez lui ; il s'approche : les points arrivent avec leur état juste
//   HotPoint.T06a.Charge15     : 15 joueurs (hôte, invité, 3 bandits et 10 policiers posés), 100 points : un point endormi n'a aucun
//                                canal ouvert pendant 60 s (0 octet) ; contrôles des lieux ≤ 0,17 ms par image à 60 images par seconde

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/ActorChannel.h"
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
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesLieux.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "UObject/UnrealType.h"

namespace HotPointT06aReseau
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 90.0;
	/** Le serveur chronomètre seul : deux images de marge (l'arrivée de la demande, la fin vue) */
	static constexpr double ToleranceS = 2.5 / ImagesParSeconde;
	/** Le temps qu'un changement arrive chez l'invité (50 ms par sens, pertes, réveil d'un acteur endormi) */
	static constexpr double DelaiReseauS = 1.0;
	static constexpr double BudgetMsParImage = 0.17;

	static const FName Superette(TEXT("SUPERETTE_QUARTIER"));
	static const FName Armurerie(TEXT("ARMURERIE_QUARTIER"));
	static const FName Caisse(TEXT("CAISSE"));
	static const FName Coffre(TEXT("COFFRE"));
	static const FName Reserve(TEXT("RESERVE"));

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T06a réseau %s"), *Texte);
	}
}

/** Appelle une demande serveur du personnage (ServeurDebutInteraction / ServeurFinInteraction) par son nom, comme la touche E :
 *  au serveur elle s'exécute tout de suite, chez un invité elle part par le réseau (les fonctions sont protégées) */
static void HotPointT06aReseauAppeler(AHotPointPersonnage* Pion, const TCHAR* Fonction, AActor* Cible = nullptr, bool bForcer = false, double Temps = 0.0)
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
	if (FBoolProperty* ProprieteForcer = CastField<FBoolProperty>(Appel->FindPropertyByName(TEXT("bForcer"))))
	{
		ProprieteForcer->SetPropertyValue_InContainer(Parametres.GetData(), bForcer);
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

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauTempsReel);
bool FHotPointT06aReseauTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT06aReseau::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauTempsLibre);
bool FHotPointT06aReseauTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT06aReseauRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT06aReseauRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

// ============================================================================================================
// Le banc réseau
// ============================================================================================================

class FHotPointT06aReseauEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeC;
	TWeakObjectPtr<AHotPointPersonnage> Hote;    // l'hôte (nul avec un serveur dédié)
	TWeakObjectPtr<AHotPointPersonnage> InviteS; // l'invité, chez le serveur
	TWeakObjectPtr<AHotPointPersonnage> InviteC; // l'invité, chez lui
	FHotPointLigneJoueur Ligne;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TArray<FHotPointCrime> Crimes;

	// l'étape en cours
	TWeakObjectPtr<AHotPointObjectif> ObjS;
	TWeakObjectPtr<AHotPointObjectif> ObjC;
	double T0 = -1.0;
	double TFin = -1.0;
	int32 Compte = 0;
	int32 CrimesAvant = 0;
	bool bVu = false;
	TArray<TWeakObjectPtr<AHotPointObjectif>> Suivis;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> Poses;
	double PireMsParImage = 0.0;
	int32 CanauxOuverts = 0;
	int32 Echantillons = 0;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C() const { return MondeC.Get(); }
	UHotPointLieux* Lieux() const { return UHotPointLieux::Get(S()); }

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointT06aReseau::Ecrire(TEXT("vu : ") + Quoi);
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

	AHotPointLieu* LieuS(FName Nom) const
	{
		if (const UHotPointLieux* L = Lieux())
		{
			for (AHotPointLieu* Candidat : L->GetLieux())
			{
				if (Candidat && Candidat->GetNomLieu() == Nom)
				{
					return Candidat;
				}
			}
		}
		return nullptr;
	}

	static AHotPointObjectif* PointDe(const AHotPointLieu* L, FName Type)
	{
		if (L)
		{
			for (AHotPointObjectif* Candidat : L->GetObjectifs())
			{
				if (Candidat && Candidat->GetTypeObjectif() == Type)
				{
					return Candidat;
				}
			}
		}
		return nullptr;
	}

	/** La copie chez l'invité d'un acteur du serveur : même classe, au même endroit */
	template <typename T>
	T* CopieC(const T* Serveur) const
	{
		if (!Serveur || !C())
		{
			return nullptr;
		}
		for (TActorIterator<T> It(C()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), Serveur->GetActorLocation()) < 5.0)
			{
				return *It;
			}
		}
		return nullptr;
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

	/** Serveur : met un pion devant un point, du côté du milieu du lieu */
	void Devant(AHotPointPersonnage* Pion, const AHotPointObjectif* Point, float DistanceCm = 110.f) const
	{
		if (!Pion || !Point || !Point->GetLieu())
		{
			return;
		}
		const FVector Centre = Point->GetLieu()->GetPose().Repere.GetLocation();
		FVector Sol = Point->GetActorLocation();
		Sol.Z = Centre.Z + 2.f;
		FVector Vers = (Centre - Sol).GetSafeNormal2D();
		if (Vers.IsNearlyZero())
		{
			Vers = -Point->GetActorForwardVector().GetSafeNormal2D();
		}
		Placer(Pion, Sol + Vers * DistanceCm, Sol);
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
	}

	AHotPointPersonnage* Poser(const FVector& SolCm, float LacetDeg, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* Nouveau = S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(),
			FTransform(FRotator(0.f, LacetDeg, 0.f), SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f)), Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = S()->SpawnActor<AHotPointEtatJoueur>();
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(Equipe);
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

	/** L'invité appuie sur E (ou Maj + E) chez lui : la demande part au serveur par le réseau */
	void InviteDemande(const AHotPointObjectif* PointS, bool bForcer) const
	{
		AHotPointObjectif* PointC = CopieC(PointS);
		if (InviteC.IsValid() && PointC)
		{
			HotPointT06aReseauAppeler(InviteC.Get(), TEXT("ServeurDebutInteraction"), PointC, bForcer, C()->GetTimeSeconds());
		}
		else
		{
			Test->AddError(TEXT("L'invité ne trouve pas sa copie du point"));
		}
	}

	int32 NombreCrimes(EHotPointTypeCrime Type, const AActor* Auteur, int32 DepuisIndex) const
	{
		int32 N = 0;
		for (int32 I = DepuisIndex; I < Crimes.Num(); ++I)
		{
			N += (Crimes[I].Type == Type && Crimes[I].Auteur == Auteur) ? 1 : 0;
		}
		return N;
	}

	void DebutEtapeCommune()
	{
		ObjS.Reset();
		ObjC.Reset();
		T0 = -1.0;
		TFin = -1.0;
		Compte = 0;
		bVu = false;
		CrimesAvant = Crimes.Num();
	}
};

struct FHotPointT06aReseauEtape
{
	FString Nom;
	TFunction<void(FHotPointT06aReseauEssai&)> Debut;
	TFunction<bool(FHotPointT06aReseauEssai&)> Boucle;
};

class FHotPointT06aReseauCommande : public IAutomationLatentCommand
{
public:
	FHotPointT06aReseauCommande(FAutomationTestBase* InTest, bool bInDedie, TFunction<void(FHotPointT06aReseauEssai&, TArray<FHotPointT06aReseauEtape>&)> InConstruire)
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
			if (!Trouver())
			{
				return false;
			}
			if (++ImagesAttente < 60)
			{
				return false;
			}
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !Essai.Lieux())
			{
				Essai.Test->AddError(TEXT("Ligne JOUEUR introuvable ou sous-système des lieux absent sur le serveur"));
				return true;
			}
			Essai.Camp(Essai.InviteS.Get(), EHotPointEquipe::Bandit);
			Essai.Camp(Essai.Hote.Get(), EHotPointEquipe::Bandit);
			if (UHotPointPolice* Central = UHotPointPolice::Get(Essai.S()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			Essai.Lieux()->SetCheminMesuresPourTest(FPaths::ProjectSavedDir() / TEXT("Claude/T06a/fouilles_banc_reseau.csv"));
			if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Essai.S()))
			{
				Canal_ = Canal;
				FHotPointT06aReseauEssai* Cible = &Essai;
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
		FHotPointT06aReseauEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT06aReseau::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointT06aReseau::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointT06aReseauCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
		}
	}

private:
	/** Le serveur, l'invité et leurs pions (comme HotPointT05bTest.cpp l.1035-1075) */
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
			AHotPointPersonnage* Pion = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			if (Pion)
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
	FHotPointT06aReseauEssai Essai;
	TFunction<void(FHotPointT06aReseauEssai&, TArray<FHotPointT06aReseauEtape>&)> Construire;
	TArray<FHotPointT06aReseauEtape> Etapes;
	bool bDedie = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT06aLancerReseau(FAutomationTestBase* Test, bool bDedie, TFunction<void(FHotPointT06aReseauEssai&, TArray<FHotPointT06aReseauEtape>&)> Construire)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), HotPointT06aReseau::Carte), FEditorFileUtils::LoadMap(HotPointT06aReseau::Carte, false, false)))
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

	// hôte + 1 invité, ou serveur dédié + 1 invité, dans le même programme ; émulation chez l'invité : 50 ms par sens, 1 % de pertes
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauCommande(Test, bDedie, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aReseauRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Étapes communes
// ============================================================================================================

/** L'invité a tous les lieux, avec leurs murs, et tous les points */
static FHotPointT06aReseauEtape HotPointT06aReseauRecu()
{
	return {TEXT("l'invité reçoit les lieux et les points"), nullptr, [](FHotPointT06aReseauEssai& E)
	{
		const int32 LieuxS = E.Compter<AHotPointLieu>(E.S());
		const int32 PointsS = E.Compter<AHotPointObjectif>(E.S());
		if (E.Compter<AHotPointLieu>(E.C()) < LieuxS && E.Depuis < 10.0)
		{
			return false;
		}
		E.Verifier(LieuxS >= 6 && E.Compter<AHotPointLieu>(E.C()) == LieuxS, FString::Printf(TEXT("lieux : %d au serveur, %d chez l'invité"), LieuxS, E.Compter<AHotPointLieu>(E.C())));
		// les points suivent la portée réseau (distance) : ceux qui sont à portée de l'invité doivent être chez lui
		int32 APortee = 0;
		int32 Recus = 0;
		for (TActorIterator<AHotPointObjectif> It(E.S()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), E.InviteS->GetActorLocation()) < It->GetNetCullDistanceSquared() * 0.8)
			{
				++APortee;
				Recus += E.CopieC(*It) ? 1 : 0;
			}
		}
		E.Verifier(APortee > 0 && Recus == APortee, FString::Printf(TEXT("points à portée de l'invité : %d, reçus : %d (%d au serveur)"), APortee, Recus, PointsS));
		for (const AHotPointLieu* L : E.Lieux()->GetLieux())
		{
			const AHotPointLieu* Copie = E.CopieC(L);
			E.Verifier(Copie && !Copie->HasAuthority() && Copie->EstPoseConnue() && Copie->GetNomLieu() == L->GetNomLieu() && Copie->GetNombreMurs() == L->GetNombreMurs(),
				FString::Printf(TEXT("%s : reçu, reconnu dans les tables, %d blocs refaits chez l'invité"), *L->GetNomLieu().ToString(), L->GetNombreMurs()));
		}
		return true;
	}};
}

/** L'invité fouille un point jusqu'au bout ; le serveur chronomètre ; l'hôte et l'invité voient l'occupant et l'état */
static FHotPointT06aReseauEtape HotPointT06aReseauFouille(const FString& Nom, FName NomLieu, FName Type, bool bForcer)
{
	return {Nom,
		[NomLieu, Type](FHotPointT06aReseauEssai& E)
		{
			E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(NomLieu), Type);
			E.Devant(E.InviteS.Get(), E.ObjS.Get());
		},
		[bForcer](FHotPointT06aReseauEssai& E)
		{
			AHotPointObjectif* PointS = E.ObjS.Get();
			if (!PointS)
			{
				E.Test->AddError(TEXT("Point perdu"));
				return true;
			}
			// l'invité a le temps d'être replacé chez lui, puis il demande
			if (E.Compte == 0)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				// l'invité, replacé par le serveur (debout sur le sol du lieu), est au même endroit chez lui
				const double Ecart = (E.InviteC.IsValid() && E.InviteS.IsValid()) ? FVector::Dist(E.InviteC->GetActorLocation(), E.InviteS->GetActorLocation()) : -1.0;
				E.Verifier(Ecart >= 0.0 && Ecart < 50.0, FString::Printf(TEXT("invité replacé : %.0f cm d'écart avec le serveur"), Ecart));
				E.InviteDemande(PointS, bForcer);
				E.Compte = 1;
				return false;
			}
			if (E.Compte == 1)
			{
				if (PointS->GetOccupant() == nullptr)
				{
					if (E.Depuis > 3.0)
					{
						E.Test->AddError(TEXT("La demande de l'invité n'est pas arrivée au serveur"));
						return true;
					}
					return false;
				}
				E.T0 = E.TempsServeur();
				E.Verifier(PointS->GetOccupant() == E.InviteS.Get() && PointS->EstForceEnCours() == bForcer, bForcer ? TEXT("serveur : l'invité force le point") : TEXT("serveur : l'invité crochète le point"));
				if (bForcer)
				{
					E.Verifier(PointS->GetLieu() && PointS->GetLieu()->AlarmeSonne(), TEXT("serveur : l'alarme sonne dès le début"));
				}
				E.Compte = 2;
				return false;
			}
			const AHotPointObjectif* PointC = E.CopieC(PointS);
			if (E.Compte == 2)
			{
				// pendant la fouille : l'invité voit qu'il tient le point (et l'alarme)
				if (!E.bVu && PointC && PointC->GetOccupant() == E.InviteC.Get())
				{
					E.bVu = true;
					const AHotPointLieu* LieuC = E.CopieC(PointS->GetLieu());
					E.Verifier(!bForcer || (LieuC && LieuC->AlarmeSonne()), TEXT("invité : il tient le point (et entend l'alarme s'il force)"));
				}
				if (PointS->GetOccupant() != nullptr)
				{
					return false;
				}
				E.TFin = E.TempsServeur();
				const float Duree = PointS->GetLieu() ? PointS->GetLieu()->DureeFouille(bForcer) : 0.f;
				E.Verifier(E.TFin - E.T0 >= Duree - HotPointT06aReseau::ToleranceS && E.TFin - E.T0 <= Duree + HotPointT06aReseau::ToleranceS,
					FString::Printf(TEXT("serveur : fini en %.3f s (table : %.1f s)"), E.TFin - E.T0, Duree));
				E.Verifier(E.bVu, TEXT("invité : il a vu qu'il tenait le point"));
				E.Verifier(PointS->GetEtat() != EHotPointEtatObjectif::Plein, TEXT("serveur (vu par l'hôte) : le point n'est plus plein"));
				E.Compte = 3;
				E.T0 = E.Maintenant;
				return false;
			}
			// l'état arrive chez l'invité
			if (PointC && PointC->GetEtat() == PointS->GetEtat() && PointC->GetOccupant() == nullptr)
			{
				E.Verifier(true, TEXT("invité : même état que le serveur"));
				return true;
			}
			if (E.Maintenant - E.T0 > HotPointT06aReseau::DelaiReseauS)
			{
				E.Test->AddError(TEXT("L'état du point n'est pas arrivé chez l'invité"));
				return true;
			}
			return false;
		}};
}

/** Aucun écart entre le serveur et l'invité, pour tous les lieux et tous les points reçus */
static FHotPointT06aReseauEtape HotPointT06aReseauSansEcart()
{
	return {TEXT("aucun écart d'état"), nullptr, [](FHotPointT06aReseauEssai& E)
	{
		if (E.Depuis < HotPointT06aReseau::DelaiReseauS)
		{
			return false;
		}
		int32 Ecarts = 0;
		for (const AHotPointLieu* L : E.Lieux()->GetLieux())
		{
			const AHotPointLieu* LC = E.CopieC(L);
			Ecarts += (!LC || LC->AlarmeSonne() != L->AlarmeSonne() || LC->EstAlarmeMuette() != L->EstAlarmeMuette() || LC->EstEnVisite() != L->EstEnVisite()
				|| LC->GetRechargeFinS() != L->GetRechargeFinS()) ? 1 : 0;
			for (const AHotPointObjectif* P : L->GetObjectifs())
			{
				const AHotPointObjectif* PC = E.CopieC(P);
				Ecarts += (PC && (PC->GetEtat() != P->GetEtat() || (PC->GetOccupant() == nullptr) != (P->GetOccupant() == nullptr))) ? 1 : 0;
			}
		}
		E.Verifier(Ecarts == 0, FString::Printf(TEXT("%d écart(s) entre le serveur et l'invité"), Ecarts));
		return true;
	}};
}

static void HotPointT06aConstruireReseau(FHotPointT06aReseauEssai& Essai, TArray<FHotPointT06aReseauEtape>& Etapes)
{
	Etapes.Add(HotPointT06aReseauRecu());
	Etapes.Add(HotPointT06aReseauFouille(TEXT("l'invité crochète la caisse"), HotPointT06aReseau::Superette, HotPointT06aReseau::Caisse, false));
	Etapes.Add(HotPointT06aReseauFouille(TEXT("l'invité force le coffre"), HotPointT06aReseau::Superette, HotPointT06aReseau::Coffre, true));
	Etapes.Add(HotPointT06aReseauSansEcart());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aReseauTest, "HotPoint.T06a.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aReseauTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancerReseau(this, false, &HotPointT06aConstruireReseau);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aServeurDedieTest, "HotPoint.T06a.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancerReseau(this, true, &HotPointT06aConstruireReseau);
}

// ============================================================================================================
// HotPoint.T06a.Tricheur (Review Focus 4)
// ============================================================================================================

/** Une demande de l'invité qui ne doit rien faire : Preparer la met en place (serveur), puis l'invité demande, puis rien après 1 s */
static FHotPointT06aReseauEtape HotPointT06aDemandeRefusee(const FString& Nom, TFunction<void(FHotPointT06aReseauEssai&)> Preparer, TFunction<void(FHotPointT06aReseauEssai&)> Remettre)
{
	return {Nom, Preparer, [Nom, Remettre](FHotPointT06aReseauEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.InviteDemande(E.ObjS.Get(), false);
			E.Compte = 1;
			E.T0 = E.Maintenant;
			return false;
		}
		if (E.Maintenant - E.T0 < HotPointT06aReseau::DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.ObjS.IsValid() && E.ObjS->GetOccupant() == nullptr && E.ObjS->GetEtat() == EHotPointEtatObjectif::Plein, Nom + TEXT(" : refusé, point libre et plein"));
		Remettre(E);
		return true;
	}};
}

static void HotPointT06aConstruireTricheur(FHotPointT06aReseauEssai& Essai, TArray<FHotPointT06aReseauEtape>& Etapes)
{
	using namespace HotPointT06aReseau;
	Etapes.Add(HotPointT06aReseauRecu());

	Etapes.Add(HotPointT06aDemandeRefusee(TEXT("demande à 10 m"), [](FHotPointT06aReseauEssai& E)
	{
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Caisse);
		E.Devant(E.InviteS.Get(), E.ObjS.Get(), 1000.f);
	}, [](FHotPointT06aReseauEssai&) {}));

	Etapes.Add(HotPointT06aDemandeRefusee(TEXT("demande d'un policier"), [](FHotPointT06aReseauEssai& E)
	{
		E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Caisse);
		E.Devant(E.InviteS.Get(), E.ObjS.Get());
	}, [](FHotPointT06aReseauEssai& E) { E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit); }));

	Etapes.Add({TEXT("10 demandes de suite : une seule fouille"), [](FHotPointT06aReseauEssai& E)
	{
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Caisse);
		E.Devant(E.InviteS.Get(), E.ObjS.Get());
	}, [](FHotPointT06aReseauEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			for (int32 I = 0; I < 10; ++I)
			{
				E.InviteDemande(E.ObjS.Get(), false);
			}
			E.Compte = 1;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.ObjS.IsValid() && E.ObjS->GetOccupant() == nullptr && E.ObjS->GetEtat() == EHotPointEtatObjectif::Plein)
			{
				return E.Depuis > 4.0 ? (E.Test->AddError(TEXT("La fouille n'a pas commencé")), true) : false;
			}
			E.Compte = 2;
			return false;
		}
		if (E.ObjS.IsValid() && E.ObjS->GetOccupant() != nullptr)
		{
			return false;
		}
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::ButinPorte, E.InviteS.Get(), E.CrimesAvant) == 1, TEXT("10 demandes : un seul butin"));
		return true;
	}});

	Etapes.Add({TEXT("fin demandée avant le temps"), [](FHotPointT06aReseauEssai& E)
	{
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Coffre);
		E.Devant(E.InviteS.Get(), E.ObjS.Get());
	}, [](FHotPointT06aReseauEssai& E)
	{
		if (E.Compte == 0)
		{
			if (E.Depuis < 1.0)
			{
				return false;
			}
			E.InviteDemande(E.ObjS.Get(), false);
			E.Compte = 1;
			E.T0 = E.Maintenant;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.Maintenant - E.T0 < 2.0)
			{
				return false;
			}
			E.Verifier(E.ObjS.IsValid() && E.ObjS->GetOccupant() == E.InviteS.Get(), TEXT("fouille en cours"));
			HotPointT06aReseauAppeler(E.InviteC.Get(), TEXT("ServeurFinInteraction"));
			E.Compte = 2;
			E.T0 = E.Maintenant;
			return false;
		}
		if (E.Maintenant - E.T0 < HotPointT06aReseau::DelaiReseauS)
		{
			return false;
		}
		E.Verifier(E.ObjS.IsValid() && E.ObjS->GetOccupant() == nullptr && E.ObjS->GetEtat() == EHotPointEtatObjectif::Plein, TEXT("fin avant le temps : rien, point libre"));
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::ButinPorte, E.InviteS.Get(), E.CrimesAvant) == 0, TEXT("fin avant le temps : aucun butin"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aTricheurTest, "HotPoint.T06a.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aTricheurTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancerReseau(this, false, &HotPointT06aConstruireTricheur);
}

// ============================================================================================================
// HotPoint.T06a.Rattrapage (E10 : un joueur qui arrive voit les états justes)
// ============================================================================================================

static void HotPointT06aConstruireRattrapage(FHotPointT06aReseauEssai& Essai, TArray<FHotPointT06aReseauEtape>& Etapes)
{
	using namespace HotPointT06aReseau;
	Etapes.Add({TEXT("l'invité s'éloigne de l'armurerie"), [](FHotPointT06aReseauEssai& E)
	{
		const AHotPointLieu* L = E.LieuS(Armurerie);
		const FVector Loin = L ? L->GetPose().Repere.GetLocation() - FVector(30000.f, 0.f, 0.f) : FVector::ZeroVector;
		E.Placer(E.InviteS.Get(), FVector(Loin.X, 0.f, 2.f), FVector(Loin.X + 100.f, 0.f, 2.f));
	}, [](FHotPointT06aReseauEssai& E)
	{
		if (E.Depuis < 3.0)
		{
			return false;
		}
		const AHotPointObjectif* PointS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Reserve);
		HotPointT06aReseau::Ecrire(E.CopieC(PointS) ? TEXT("les points de l'armurerie restent chez l'invité éloigné")
			: TEXT("les points de l'armurerie sont sortis de la portée réseau de l'invité"));
		return true;
	}});

	Etapes.Add({TEXT("l'hôte fouille et force pendant ce temps"), [](FHotPointT06aReseauEssai& E)
	{
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Caisse);
		E.Devant(E.Hote.Get(), E.ObjS.Get());
		if (E.Hote.IsValid())
		{
			HotPointT06aReseauAppeler(E.Hote.Get(), TEXT("ServeurDebutInteraction"), E.ObjS.Get(), true, E.S()->GetTimeSeconds());
		}
	}, [](FHotPointT06aReseauEssai& E)
	{
		if (E.ObjS.IsValid() && E.ObjS->GetOccupant() != nullptr)
		{
			return false;
		}
		const AHotPointLieu* L = E.LieuS(Armurerie);
		E.Verifier(L && L->AlarmeSonne() && E.ObjS.IsValid() && E.ObjS->GetEtat() != EHotPointEtatObjectif::Plein, TEXT("serveur : caisse forcée, alarme"));
		return true;
	}});

	Etapes.Add({TEXT("le lieu sonne chez l'invité éloigné"), nullptr, [](FHotPointT06aReseauEssai& E)
	{
		const AHotPointLieu* LC = E.CopieC(E.LieuS(Armurerie));
		if (!(LC && LC->AlarmeSonne()) && E.Depuis < DelaiReseauS)
		{
			return false;
		}
		E.Verifier(LC && LC->AlarmeSonne() && LC->EstEnVisite(), TEXT("invité éloigné : le lieu (toujours envoyé) sonne et est en visite"));
		return true;
	}});

	Etapes.Add({TEXT("l'invité s'approche : les points arrivent justes"), [](FHotPointT06aReseauEssai& E)
	{
		E.ObjS = FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Caisse);
		E.Devant(E.InviteS.Get(), FHotPointT06aReseauEssai::PointDe(E.LieuS(Armurerie), Coffre));
	}, [](FHotPointT06aReseauEssai& E)
	{
		const AHotPointObjectif* PointC = E.CopieC(E.ObjS.Get());
		if ((!PointC || PointC->GetEtat() != E.ObjS->GetEtat()) && E.Depuis < 5.0)
		{
			return false;
		}
		E.Verifier(PointC && E.ObjS.IsValid() && PointC->GetEtat() == E.ObjS->GetEtat() && PointC->GetEtat() != EHotPointEtatObjectif::Plein,
			TEXT("invité arrivé : la caisse vidée est vue vidée"));
		return true;
	}});
	Etapes.Add(HotPointT06aReseauSansEcart());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aRattrapageTest, "HotPoint.T06a.Rattrapage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aRattrapageTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancerReseau(this, false, &HotPointT06aConstruireRattrapage);
}

// ============================================================================================================
// HotPoint.T06a.Charge15 (E10 : 15 joueurs, 100 points)
// ============================================================================================================

static void HotPointT06aConstruireCharge15(FHotPointT06aReseauEssai& Essai, TArray<FHotPointT06aReseauEtape>& Etapes)
{
	using namespace HotPointT06aReseau;
	Etapes.Add(HotPointT06aReseauRecu());

	Etapes.Add({TEXT("15 joueurs et 100 points"), [](FHotPointT06aReseauEssai& E)
	{
		// 30 copies de la supérette au nord de la dalle (crochetage de 120 s) : 90 points + les 10 du quartier
		TArray<AHotPointLieu*> Copies;
		for (int32 I = 0; I < 30; ++I)
		{
			HotPointLieuxGeometrie::FHotPointLieuPose Pose;
			FHotPointLigneLieu Ligne;
			FString Raison;
			if (!HotPointTablesLieux::TrouverLieu(Superette, Ligne))
			{
				break;
			}
			Ligne.x_m = 180.f + 15.f * static_cast<float>(I % 10);
			Ligne.y_m = 80.f + 15.f * static_cast<float>(I / 10);
			Ligne.lacet_deg = 0.f;
			Ligne.fouille_discrete_s = 120.f;
			if (HotPointLieuxGeometrie::PoserLigne(Superette, Ligne, Pose, Raison))
			{
				if (AHotPointLieu* Copie = E.Lieux()->PoserPourTest(Pose))
				{
					Copies.Add(Copie);
				}
			}
		}
		E.Verifier(E.Compter<AHotPointObjectif>(E.S()) >= 100, FString::Printf(TEXT("%d points au serveur"), E.Compter<AHotPointObjectif>(E.S())));
		// l'invité au milieu (toutes les copies à moins de 150 m) ; 5 bandits qui crochètent, 10 policiers à 20 m qui regardent
		E.Placer(E.InviteS.Get(), FVector(25000.f, 0.f, 2.f), FVector(25000.f, 10000.f, 2.f));
		TArray<AHotPointPersonnage*> Bandits;
		Bandits.Add(E.Hote.Get());
		for (int32 I = 0; I < 3; ++I)
		{
			Bandits.Add(E.Poser(FVector::ZeroVector, 0.f, EHotPointEquipe::Bandit));
		}
		for (int32 I = 0; I < Bandits.Num() && I < Copies.Num(); ++I)
		{
			AHotPointObjectif* Point = FHotPointT06aReseauEssai::PointDe(Copies[I], Caisse);
			E.Devant(Bandits[I], Point);
			if (Bandits[I] && Point)
			{
				HotPointT06aReseauAppeler(Bandits[I], TEXT("ServeurDebutInteraction"), Point, false, E.S()->GetTimeSeconds());
			}
		}
		for (int32 I = 0; I < 10; ++I)
		{
			E.Poser(FVector(18000.f + 1500.f * static_cast<float>(I), 6000.f, 2.f), 90.f, EHotPointEquipe::Police);
		}
		int32 Joueurs = 0;
		if (const AGameStateBase* Etat = E.S()->GetGameState())
		{
			// les joueurs (pas les policiers IA que la police pourrait poser)
			for (const APlayerState* Joueur : Etat->PlayerArray)
			{
				Joueurs += (Joueur && !Joueur->IsABot()) ? 1 : 0;
			}
		}
		E.Verifier(Joueurs == 15, FString::Printf(TEXT("%d joueurs au serveur (15 visés)"), Joueurs));
		// les points suivis : ceux que personne ne fouille
		for (TActorIterator<AHotPointObjectif> It(E.S()); It; ++It)
		{
			if (It->GetOccupant() == nullptr)
			{
				E.Suivis.Add(*It);
			}
		}
	}, [](FHotPointT06aReseauEssai& E) { return E.Depuis >= 3.0; }});

	Etapes.Add({TEXT("60 s : points endormis, contrôles dans le budget"), nullptr, [](FHotPointT06aReseauEssai& E)
	{
		UNetDriver* Pilote = E.S()->GetNetDriver();
		UNetConnection* Connexion = (Pilote && Pilote->ClientConnections.Num() > 0) ? Pilote->ClientConnections[0].Get() : nullptr;
		if (!Connexion)
		{
			E.Test->AddError(TEXT("Pas de connexion de l'invité au serveur"));
			return true;
		}
		const int32 Seconde = static_cast<int32>(E.Depuis);
		if (Seconde > E.Echantillons)
		{
			E.Echantillons = Seconde;
			// 0 octet : un point endormi n'a plus de canal (il se rouvre au réveil, FlushNetDormancy)
			if (!Pilote->IsUsingIrisReplication())
			{
				for (const TWeakObjectPtr<AHotPointObjectif>& Point : E.Suivis)
				{
					if (Point.IsValid() && Point->GetOccupant() == nullptr && Connexion->FindActorChannelRef(Point.Get()) != nullptr)
					{
						++E.CanauxOuverts;
					}
				}
			}
			// le coût d'un contrôle de tous les lieux, ramené à l'image (un contrôle toutes les test_positions_s)
			FHotPointLigneFouille Reglages;
			HotPointTablesLieux::TrouverReglages(Reglages);
			const double Debut = FPlatformTime::Seconds();
			for (AHotPointLieu* L : E.Lieux()->GetLieux())
			{
				if (L)
				{
					L->ControlerMaintenantPourTest();
				}
			}
			const double Ms = (FPlatformTime::Seconds() - Debut) * 1000.0 / FMath::Max(1.0, static_cast<double>(Reglages.test_positions_s) * ImagesParSeconde);
			E.PireMsParImage = FMath::Max(E.PireMsParImage, Ms);
		}
		if (E.Depuis < 60.0)
		{
			return false;
		}
		E.Verifier(E.CanauxOuverts == 0, FString::Printf(TEXT("%d points suivis : %d canal(aux) ouvert(s) en 60 échantillons"), E.Suivis.Num(), E.CanauxOuverts));
		E.Verifier(E.PireMsParImage <= BudgetMsParImage, FString::Printf(TEXT("contrôles des lieux : %.4f ms par image au pire (budget %.2f ms)"), E.PireMsParImage, BudgetMsParImage));
		int32 Recus = 0;
		for (const TWeakObjectPtr<AHotPointObjectif>& Point : E.Suivis)
		{
			Recus += E.CopieC(Point.Get()) ? 1 : 0;
		}
		E.Verifier(Recus == E.Suivis.Num(), FString::Printf(TEXT("l'invité a les %d points endormis (%d)"), E.Suivis.Num(), Recus));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aCharge15Test, "HotPoint.T06a.Charge15", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aCharge15Test::RunTest(const FString& Parameters)
{
	return HotPointT06aLancerReseau(this, false, &HotPointT06aConstruireCharge15);
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
