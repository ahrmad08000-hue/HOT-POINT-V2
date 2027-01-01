// Essais réseau de la sous-session S13 (commerces, distributeurs, banque). Carte /Game/Maps/L_Quartier_Proto (la supérette grise
// SUPERETTE_QUARTIER y devient un commerce ouvert ; un distributeur et la banque BANQUE_1 y sont posés pour l'essai), mode de jeu du
// prototype (remis après, sans enregistrer) ; invité à 50 ms par sens et 1 % de pertes (banc recopié de Sac/Tests/HotPointT06sReseauTest.cpp,
// lui-même repris de T06a).
//   HotPoint.S13.Reseau       : hôte + invité. Commerce posé, employé à son poste chez les deux ; l'invité achète (E) : aliment dans
//                               son sac, argent débité, stock vu baisser ; un client PNJ au comptoir (S11) : le caissier encaisse, vu
//                               de l'invité, puis revient ; il vole à l'étalage sous les yeux du caissier (VOL_ETALAGE
//                               ou frappe) ; l'hôte menace le caissier (pistolet pointé à 4 m) : mains levées vues de l'invité, pas
//                               d'alarme, 6 s : MENACE_EMPLOYE_CLE et coffre vidé ; arme baissée : bouton 3 s plus tard ; l'hôte
//                               braque (E 20 s, un tir d'intimidation) : caisse remise, BRAQUAGE_GERANT une seule fois ; distributeur
//                               forcé par l'invité (alarme de la grappe vue, 55-160 $, vide ; 2e de la grappe : pas de 2e alarme ;
//                               recharge) ; retrait à la carte avec code connu ; banque : tiroir, code, temporisation, ouverture,
//                               alarme de nuit 1 s après (durées courtes) ; perceuse posée (alarme sonore vue), arrêtée par un
//                               policier, relancée, porte ouverte vue de l'invité ; vigile qui riposte à une arme sortie dans le hall
//   HotPoint.S13.ServeurDedie : les gestes de l'invité avec un serveur dédié (achat, menace, distributeur, perceuse)
//   HotPoint.S13.Tricheur     : braquer à 10 m, braquer en policier, acheter commerce fermé, forcer un distributeur vidé, entrer le
//                               code sans le connaître, arrêter la perceuse en bandit : tout est refusé par le serveur
//   HotPoint.S13.Rattrapage   : l'invité loin (hors de portée réseau) pendant que le caissier est tué et qu'un distributeur sonne :
//                               en revenant, il voit le commerce fermé pour deuil, le corps, l'alarme pour le temps restant
//   HotPoint.S13.Charge14     : 14 personnages dans et autour de la supérette et de la banque : coût du contrôle du commerce et de la
//                               banque par image au serveur, octets reçus par l'invité au repos

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/SkeletalMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "EngineUtils.h"
#include "PNJ/HotPointFoule.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesLieux.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Sac/HotPointSac.h"
#include "Ville/Banque/HotPointBanque.h"
#include "Ville/Banque/HotPointFaisceau.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointCommerces.h"
#include "Ville/Commerces/HotPointEmploye.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"
#include "Ville/Distributeurs/HotPointDistributeur.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"
#include "Weapons/HotPointArmes.h"
#include "Weapons/HotPointSante.h"

namespace HotPointS13Reseau
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static const FName Superette = TEXT("SUPERETTE_QUARTIER");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 90.0;
	static constexpr double DelaiReseauS = 1.5;
	/** La dalle du quartier gris, entre la supérette et l'armurerie (banc T06s) ; la banque d'essai plus loin, sur la dalle */
	static const FVector Base(22000.f, -1000.f, 2.f);
	static const FVector PlaceBanque(26000.f, 9000.f, 0.f);
	/** Budgets de la charge à 14 : coût d'un contrôle du commerce et de la banque au serveur, octets reçus au repos */
	static constexpr double BudgetMsCommerce = 0.15;
	static constexpr double BudgetMsBanque = 0.30;
	static constexpr double BudgetOctetsParSeconde = 400.0;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("S13 réseau %s"), *Texte);
	}
}

/** Appelle une demande serveur du personnage par son nom, comme la touche E (fonctions protégées ; recopié de T06s, avec Maj) */
static void HotPointS13Appeler(AHotPointPersonnage* Pion, const TCHAR* Fonction, AActor* Cible = nullptr, bool bForcer = false, double Temps = 0.0)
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

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointS13TempsReel);
bool FHotPointS13TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointS13Reseau::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointS13TempsLibre);
bool FHotPointS13TempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointS13RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointS13RemettreMode::Update()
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

class FHotPointS13Essai
{
public:
	FAutomationTestBase* Test = nullptr;
	TWeakObjectPtr<UWorld> MondeS;
	TWeakObjectPtr<UWorld> MondeC;
	TWeakObjectPtr<AHotPointPersonnage> Hote;    // nul avec un serveur dédié
	TWeakObjectPtr<AHotPointPersonnage> InviteS;
	TWeakObjectPtr<AHotPointPersonnage> InviteC;
	FHotPointLigneJoueur Ligne;
	bool bDedie = false;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TArray<FHotPointCrime> Crimes;

	// l'étape en cours
	int32 Compte = 0;
	double T0 = -1.0;
	int32 CrimesAvant = 0;
	int32 Valeur = 0;
	int32 Valeur2 = 0;
	double Mesure = 0.0;
	int64 OctetsDebut = 0;
	TWeakObjectPtr<AHotPointDistributeur> Distrib1;
	TWeakObjectPtr<AHotPointDistributeur> Distrib2;
	TWeakObjectPtr<AHotPointBanque> Banque;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> Poses;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C() const { return MondeC.Get(); }
	/** Le bandit qui agit au serveur : l'hôte, sinon l'invité (serveur dédié) */
	AHotPointPersonnage* Acteur() const { return Hote.IsValid() ? Hote.Get() : InviteS.Get(); }

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointS13Reseau::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	double TempsServeur() const
	{
		return HotPointVille::TempsServeur(S());
	}

	AHotPointLieu* LieuS(FName Nom) const
	{
		const UHotPointLieux* Lieux = UHotPointLieux::Get(S());
		if (!Lieux)
		{
			return nullptr;
		}
		for (AHotPointLieu* L : Lieux->GetLieux())
		{
			if (L && L->GetNomLieu() == Nom)
			{
				return L;
			}
		}
		return nullptr;
	}

	AHotPointCommerce* CommerceS(FName NomLieu = HotPointS13Reseau::Superette) const
	{
		const UHotPointCommerces* Commerces = UHotPointCommerces::Get(S());
		return Commerces ? Commerces->CommerceDe(LieuS(NomLieu)) : nullptr;
	}

	/** La copie chez l'invité du commerce d'un lieu */
	AHotPointCommerce* CommerceC(FName NomLieu = HotPointS13Reseau::Superette) const
	{
		for (TActorIterator<AHotPointCommerce> It(C()); It; ++It)
		{
			if (It->GetLieu() && It->GetLieu()->GetNomLieu() == NomLieu && It->GetTypeCommerce() != TEXT("GUICHETIER"))
			{
				return *It;
			}
		}
		return nullptr;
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

	/** Pose le personnage au sol à un endroit, regard vers un point (contrôleur du serveur, et celui de l'invité s'il s'agit de lui) */
	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, const FVector& Regarde) const
	{
		if (!Pion)
		{
			return;
		}
		const FVector Oeil = SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm * 2.f - 15.f);
		const FRotator Regard = (Regarde - Oeil).Rotation();
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f), FRotator(0.f, Regard.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(Regard);
		}
		if (Pion == InviteS.Get())
		{
			if (AHotPointPersonnage* PionC = InviteC.Get())
			{
				PionC->SetActorLocationAndRotation(Pion->GetActorLocation(), Pion->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
				if (AController* ControleurC = PionC->GetController())
				{
					ControleurC->SetControlRotation(Regard);
				}
			}
		}
	}

	/** Le regard seul (contrôleurs du serveur et de l'invité) */
	void Viser(AHotPointPersonnage* Pion, const FVector& Point) const
	{
		if (!Pion)
		{
			return;
		}
		FVector Oeil;
		FVector Dir;
		HotPointVille::Regard(Pion, Oeil, Dir);
		const FRotator Regard = (Point - Oeil).Rotation();
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(Regard);
		}
		if (Pion == InviteS.Get() && InviteC.IsValid() && InviteC->GetController())
		{
			InviteC->GetController()->SetControlRotation(Regard);
		}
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

	void Arme(AHotPointPersonnage* Pion, FName Nom) const
	{
		if (UHotPointArmes* Armes = Pion ? Pion->GetArmes() : nullptr)
		{
			Armes->ServeurChoisirArme(Nom);
		}
	}

	/** Remet un personnage en état : santé pleine, debout, sac vidé (kit seulement) */
	void Remettre(AHotPointPersonnage* Pion) const
	{
		if (!Pion)
		{
			return;
		}
		if (UHotPointSante* Sante = Pion->GetComposantSante())
		{
			Sante->ServeurRemettreDebout(Sante->GetSanteMax(), nullptr, false);
		}
		if (UHotPointSac* Sac = UHotPointSac::De(Pion))
		{
			Sac->ServeurChargerEquipement({ TEXT("PANSEMENT") }, NAME_None);
		}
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

	int32 CrimesActe(FName Acte, const AActor* Auteur = nullptr) const
	{
		int32 N = 0;
		for (int32 I = CrimesAvant; I < Crimes.Num(); ++I)
		{
			N += (Crimes[I].Acte == Acte && (!Auteur || Crimes[I].Auteur == Auteur)) ? 1 : 0;
		}
		return N;
	}

	int32 CrimesType(EHotPointTypeCrime Type, const AActor* Auteur = nullptr) const
	{
		int32 N = 0;
		for (int32 I = CrimesAvant; I < Crimes.Num(); ++I)
		{
			N += (Crimes[I].Type == Type && (!Auteur || Crimes[I].Auteur == Auteur)) ? 1 : 0;
		}
		return N;
	}

	AHotPointObjectif* Objectif(AHotPointLieu* Lieu, FName Type) const
	{
		for (AHotPointObjectif* O : Lieu ? Lieu->GetObjectifs() : TArray<TObjectPtr<AHotPointObjectif>>())
		{
			if (O && O->GetTypeObjectif() == Type)
			{
				return O;
			}
		}
		return nullptr;
	}

	void DebutEtapeCommune()
	{
		Compte = 0;
		T0 = -1.0;
		Valeur = 0;
		Valeur2 = 0;
		Mesure = 0.0;
		CrimesAvant = Crimes.Num();
	}
};

struct FHotPointS13Etape
{
	FString Nom;
	TFunction<void(FHotPointS13Essai&)> Debut;
	TFunction<bool(FHotPointS13Essai&)> Boucle;
};

class FHotPointS13Commande : public IAutomationLatentCommand
{
public:
	FHotPointS13Commande(FAutomationTestBase* InTest, bool bInDedie, TFunction<void(FHotPointS13Essai&, TArray<FHotPointS13Etape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire)), bDedie(bInDedie)
	{
		Essai.Test = InTest;
		Essai.bDedie = bInDedie;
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
				FHotPointS13Essai* Cible = &Essai;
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
		FHotPointS13Etape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointS13Reseau::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointS13Reseau::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointS13Commande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
		}
		if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(Essai.S()))
		{
			Horloge->ForcerHeurePourTest(-1.f);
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
	FHotPointS13Essai Essai;
	TFunction<void(FHotPointS13Essai&, TArray<FHotPointS13Etape>&)> Construire;
	TArray<FHotPointS13Etape> Etapes;
	bool bDedie = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointS13Demarrer(FAutomationTestBase* Test, bool bDedie, TFunction<void(FHotPointS13Essai&, TArray<FHotPointS13Etape>&)> Construire,
	const TCHAR* Carte = HotPointS13Reseau::Carte)
{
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

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS13TempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS13Commande(Test, bDedie, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS13TempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointS13RemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Les étapes
// ============================================================================================================

/** Le commerce de la supérette grise est posé, son caissier à son poste, chez le serveur et chez l'invité */
static FHotPointS13Etape S13Prets()
{
	return { TEXT("commerce posé, caissier à son poste chez les deux"), [](FHotPointS13Essai& E)
	{
		E.Remettre(E.InviteS.Get());
		E.Remettre(E.Hote.Get());
		E.Arme(E.InviteS.Get(), TEXT("COUTEAU"));
		E.Arme(E.Hote.Get(), TEXT("COUTEAU"));
		E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base, HotPointS13Reseau::Base + FVector(100.f, 0.f, 0.f));
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointCommerce* CC = E.CommerceC();
		const bool bPret = CS && CS->EstOuvert() && CS->GetEmploye() && CS->GetEmploye()->GetEtat() == EHotPointEtatEmploye::AuPoste
			&& CC && CC->EstOuvert() && CC->GetEmploye() && CC->GetEmploye()->GetEtat() == EHotPointEtatEmploye::AuPoste && CS->GetArticles().Num() > 0;
		if (!bPret && E.Depuis < 20.0)
		{
			return false;
		}
		E.Verifier(bPret, TEXT("le commerce de la supérette est ouvert, le caissier à son poste chez le serveur et chez l'invité, avec des présentoirs"));
		return true;
	} };
}

/** A1 : l'invité achète (E sur un présentoir) : l'aliment dans son sac, l'argent débité, le stock baisse chez lui aussi */
static FHotPointS13Etape S13Achat()
{
	return { TEXT("achat de l'invité"), [](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointArticle* Article = CS ? CS->GetArticles()[0] : nullptr;
		UHotPointSac* Sac = UHotPointSac::De(E.InviteS.Get());
		if (!Article || !Sac)
		{
			E.Test->AddError(TEXT("achat : présentoir ou sac absent"));
			return;
		}
		Sac->AjouterArgent(20, false);
		E.Valeur = Sac->GetArgent();
		E.Valeur2 = Article->GetStock();
		const FVector Devant = Article->GetActorLocation() + Article->GetActorForwardVector() * -90.f;
		E.Placer(E.InviteS.Get(), FVector(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z), Article->GetActorLocation());
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointArticle* Article = CS->GetArticles()[0];
		if (E.Compte == 0 && E.Depuis > 0.5)
		{
			// la demande part de la machine de l'invité, avec SA copie du présentoir (le serveur la retrouve)
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(Article), false, E.TempsServeur());
			++E.Compte;
			E.T0 = E.Maintenant;
		}
		if (E.T0 < 0.0 || E.Maintenant - E.T0 < HotPointS13Reseau::DelaiReseauS)
		{
			return false;
		}
		UHotPointSac* Sac = UHotPointSac::De(E.InviteS.Get());
		FHotPointLigneNourriture Aliment;
		HotPointVilleTables::TrouverNourriture(Article->GetAliment(), Aliment);
		const FName Objet = Aliment.taille == TEXT("MOYEN") ? FName(TEXT("NOURRITURE_MOYEN")) : FName(TEXT("NOURRITURE_PETIT"));
		E.Verifier(Sac->GetContenu().Combien(Objet) >= 1, FString::Printf(TEXT("serveur : %s dans le sac de l'invité"), *Objet.ToString()));
		E.Verifier(Sac->GetArgent() == E.Valeur - Aliment.prix, FString::Printf(TEXT("serveur : %d $ débités"), Aliment.prix));
		AHotPointArticle* ArticleC = E.CopieC(Article);
		E.Verifier(Article->GetStock() == E.Valeur2 - 1 && ArticleC && ArticleC->GetStock() == E.Valeur2 - 1, TEXT("le stock du présentoir baisse chez les deux"));
		const UHotPointSac* SacC = UHotPointSac::De(E.InviteC.Get());
		E.Verifier(SacC && SacC->GetContenu().Combien(Objet) >= 1, TEXT("invité : l'aliment apparaît dans son sac"));
		E.Verifier(E.CrimesType(EHotPointTypeCrime::ButinPorte, E.InviteS.Get()) == 0, TEXT("acheter n'est pas un délit"));
		return true;
	} };
}

/** S11 : un client PNJ au comptoir (UHotPointFoule::OnClientAuComptoir) : le caissier encaisse, vu de l'invité, puis revient à son poste */
static FHotPointS13Etape S13Client()
{
	return { TEXT("client PNJ au comptoir"), [](FHotPointS13Essai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base, HotPointS13Reseau::Base + FVector(100.f, 0.f, 0.f));
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointEmploye* Employe = CS ? CS->GetEmploye() : nullptr;
		if (!Employe || !CS->GetLieu())
		{
			E.Test->AddError(TEXT("client : commerce ou employé absent"));
			return true;
		}
		// le caissier a fini d'encaisser l'achat d'avant ; le « client » de l'essai : l'invité (la foule de S11 envoie un AHotPointCivil)
		if (E.Compte == 0 && E.Depuis > 2.5)
		{
			E.Verifier(Employe->GetEtat() == EHotPointEtatEmploye::AuPoste, TEXT("le caissier est à son poste"));
			UHotPointCommerces::Get(E.S())->ClientAuComptoir(E.InviteS.Get(), CS->GetLieu()->GetNomLieu(), 8.f);
			UHotPointCommerces::Get(E.S())->ClientAuComptoir(E.InviteS.Get(), TEXT("LIEU_QUI_N_EXISTE_PAS"), 8.f);
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > 1.5 + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			E.Verifier(Employe->GetEtat() == EHotPointEtatEmploye::Encaisse, TEXT("serveur : le caissier encaisse le client (1,5 s après son arrivée)"));
			const AHotPointEmploye* EmployeC = E.CopieC(Employe, 80.0);
			E.Verifier(EmployeC && EmployeC->GetEtat() == EHotPointEtatEmploye::Encaisse, TEXT("invité : le caissier encaisse"));
			++E.Compte;
		}
		// 8 s de client : 4 s d'encaissement, puis retour au poste
		if (E.Compte == 2 && E.Maintenant - E.T0 > 1.5 + 4.0 + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			E.Verifier(Employe->GetEtat() == EHotPointEtatEmploye::AuPoste, TEXT("le client servi, le caissier revient à son poste"));
			return true;
		}
		return false;
	} };
}

/** A3 : l'invité vole à l'étalage sous les yeux du caissier : remarqué (VOL_ETALAGE) ou frappé (49 %) */
static FHotPointS13Etape S13Etalage()
{
	return { TEXT("vol à l'étalage vu"), [](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointArticle* Article = CS->GetArticles().Last();
		E.Valeur2 = Article->GetStock();
		E.Valeur = CS->GetNbFrappes();
		const FVector Devant = Article->GetActorLocation() + Article->GetActorForwardVector() * -90.f;
		E.Placer(E.InviteS.Get(), FVector(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z), Article->GetActorLocation());
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointArticle* Article = CS->GetArticles().Last();
		if (E.Compte == 0 && E.Depuis > 0.5)
		{
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(Article), true, E.TempsServeur());
			++E.Compte;
			E.T0 = E.Maintenant;
		}
		if (E.T0 < 0.0 || E.Maintenant - E.T0 < 1.0 + HotPointS13Reseau::DelaiReseauS + 1.0)
		{
			return false;
		}
		const bool bFrappe = CS->GetNbFrappes() > E.Valeur;
		const bool bRemarque = E.CrimesActe(TEXT("VOL_ETALAGE"), E.InviteS.Get()) == 1;
		const bool bPris = Article->GetStock() == E.Valeur2 - 1;
		const bool bVu = CS->GetEmploye()->Voit(E.InviteS->GetActorLocation() + FVector(0.f, 0.f, 40.f), CS->GetLigne().vue_cone_deg, CS->GetLigne().vue_portee_m, E.InviteS.Get());
		E.Verifier(!bVu || bFrappe || (bPris && bRemarque), FString::Printf(TEXT("vol vu : %s"), bFrappe ? TEXT("le caissier frappe, la prise est coupée") : TEXT("pris et remarqué (VOL_ETALAGE)"))) ;
		E.Verifier(bVu || !bRemarque || CS->GetCamera(), TEXT("un vol que personne n'a vu n'est pas remarqué"));
		return true;
	} };
}

/** A9 : l'hôte (ou l'invité, serveur dédié) menace le caissier, pistolet pointé à 4 m : mains levées vues de l'invité ; 6 s : la recette ;
 *  arme baissée : le bouton 3 s plus tard */
static FHotPointS13Etape S13Menace()
{
	return { TEXT("menace du caissier, recette, puis bouton"), [](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointPersonnage* Bandit = E.Acteur();
		E.Remettre(Bandit);
		// l'autre joueur s'écarte (il ne doit pas couper la vue entre le bandit et le caissier)
		if (E.InviteS.Get() != Bandit)
		{
			E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base, HotPointS13Reseau::Base + FVector(100.f, 0.f, 0.f));
		}
		const FVector Employe = CS->GetEmploye()->GetActorLocation();
		// une place dans le commerce d'où le caissier voit le bandit (la supérette grise de la carte d'essai a un décor au comptoir)
		FVector Devant = Employe + CS->GetEmploye()->GetActorForwardVector() * 250.f;
		bool bTrouve = false;
		for (const float Distance : { 250.f, 350.f, 450.f })
		{
			for (const float Angle : { 0.f, 30.f, -30.f, 50.f, -50.f })
			{
				const FVector Dir = CS->GetEmploye()->GetActorForwardVector().RotateAngleAxis(Angle, FVector::UpVector);
				const FVector Sol(Employe.X + Dir.X * Distance, Employe.Y + Dir.Y * Distance, HotPointS13Reseau::Base.Z);
				const FVector Point = Sol + FVector(0.f, 0.f, 130.f);
				if (!bTrouve && HotPointLieuxGeometrie::EstDansPose(CS->GetLieu()->GetPose(), Point)
					&& HotPointVille::LigneDeVue(E.S(), CS->GetEmploye()->Oeil(), Point, { CS->GetEmploye() })
					&& HotPointVille::LigneDeVue(E.S(), Point + FVector(0.f, 0.f, 30.f), Employe + FVector(0.f, 0.f, 40.f), { CS->GetEmploye() }))
				{
					Devant = Sol;
					bTrouve = true;
				}
			}
		}
		HotPointS13Reseau::Ecrire(FString::Printf(TEXT("menace : place %s"), bTrouve ? TEXT("dégagée trouvée") : TEXT("par défaut")));
		if (!bTrouve)
		{
			// la carte d'essai L_Quartier_Proto a un décor au comptoir de la supérette grise qui coupe toute vue du caissier (vu aux 2 tours,
			// 15 places essayées) : l'essai l'écarte de la vue, sur le serveur et pour cette carte seulement ; la ville neuve n'a pas ce décor
			const FVector Cible(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z + 130.f);
			for (int32 Essai = 0; Essai < 3; ++Essai)
			{
				FHitResult Touche;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(S13Decor), false);
				Q.AddIgnoredActor(CS->GetEmploye());
				if (!E.S()->LineTraceSingleByChannel(Touche, CS->GetEmploye()->Oeil(), Cible, ECC_Visibility, Q) || !Touche.GetComponent() || Cast<APawn>(Touche.GetActor()))
				{
					break;
				}
				Touche.GetComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				HotPointS13Reseau::Ecrire(FString::Printf(TEXT("menace : décor de la carte d'essai écarté de la vue (serveur) : %s"), *GetNameSafe(Touche.GetActor())));
			}
		}
		E.Placer(Bandit, FVector(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z), Employe + FVector(0.f, 0.f, 40.f));
		E.Arme(Bandit, TEXT("PISTOLET"));
		CS->SetGrainePourTest(4242);
		E.Verifier(CS->GetLieu() && HotPointLieuxGeometrie::EstDansPose(CS->GetLieu()->GetPose(), Bandit->GetActorLocation()), TEXT("le bandit est dans le commerce"));
		E.Valeur = CS->GetNbBoutons();
		E.Valeur2 = CS->GetNbRipostes();
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointPersonnage* Bandit = E.Acteur();
		E.Viser(Bandit, CS->GetEmploye()->GetActorLocation() + FVector(0.f, 0.f, 40.f));
		if (CS->GetNbRipostes() > E.Valeur2)
		{
			// la riposte tirée (10 %) : le caissier se défend ; l'essai le note et s'arrête là (la suite demande une menace tenue)
			E.Verifier(true, TEXT("riposte du caissier au début de la menace (tirage)"));
			E.Arme(Bandit, TEXT("COUTEAU"));
			return E.Depuis > 3.0;
		}
		if (E.Compte == 0 && E.Depuis > 2.0)
		{
			AHotPointCommerce* CC = E.CommerceC();
			{
				// ce qui coupe la vue, s'il y a quelque chose (diagnostic)
				FHitResult Touche;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(S13Diag), false);
				Q.AddIgnoredActor(CS->GetEmploye());
				Q.AddIgnoredActor(Bandit);
				const bool bBloque = E.S()->LineTraceSingleByChannel(Touche, CS->GetEmploye()->Oeil(), Bandit->GetActorLocation() + FVector(0.f, 0.f, 40.f), ECC_Visibility, Q);
				HotPointS13Reseau::Ecrire(FString::Printf(TEXT("vue caissier → bandit : %s %s (%s) ; caissier %s, bandit %s"), bBloque ? TEXT("coupée par") : TEXT("libre"),
					bBloque ? *GetNameSafe(Touche.GetActor()) : TEXT(""), bBloque ? *GetNameSafe(Touche.GetComponent()) : TEXT(""),
					*CS->GetEmploye()->Oeil().ToString(), *Bandit->GetActorLocation().ToString()));
			}
			E.Verifier(CS->GetEmploye()->Voit(Bandit->GetActorLocation() + FVector(0.f, 0.f, 40.f), 120.f, 15.f, Bandit), TEXT("le caissier voit le bandit"));
			E.Verifier(HotPointVille::ArmeAFeuEnMain(Bandit), TEXT("le bandit a le pistolet en main"));
			E.Verifier(CS->GetMenacePar() == Bandit, TEXT("serveur : le caissier est tenu en joue"));
			E.Verifier(CC && CC->GetEmploye() && CC->GetEmploye()->GetEtat() == EHotPointEtatEmploye::MainsLevees, TEXT("invité : il voit le caissier mains levées"));
			E.Verifier(!E.LieuS(HotPointS13Reseau::Superette)->AlarmeSonne(), TEXT("tenu en joue : pas d'alarme"));
			E.Verifier(E.CrimesActe(TEXT("BRAQUAGE_GERANT"), Bandit) == 1, TEXT("BRAQUAGE_GERANT au début de la menace"));
			++E.Compte;
		}
		if (E.Compte == 1 && E.Depuis > 7.0)
		{
			E.Verifier(E.CrimesActe(TEXT("MENACE_EMPLOYE_CLE"), Bandit) == 1, TEXT("6 s : MENACE_EMPLOYE_CLE"));
			AHotPointObjectif* Coffre = E.Objectif(E.LieuS(HotPointS13Reseau::Superette), CS->GetLigne().menace_ouvre);
			E.Verifier(Coffre && Coffre->GetEtat() != EHotPointEtatObjectif::Plein, TEXT("le coffre est vidé dans le sac du bandit"));
			E.Verifier(UHotPointSac::De(Bandit)->GetArgent() > 0, TEXT("la recette est dans le sac"));
			// arme baissée : relâché
			E.Arme(Bandit, TEXT("COUTEAU"));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 2 && E.Maintenant - E.T0 > CS->GetLigne().menace_alarme_s + 1.5)
		{
			E.Verifier(CS->GetNbBoutons() == E.Valeur + 1 && CS->BoutonDeLaVisite(), TEXT("relâché : il appuie sur le bouton 3 s plus tard (une fois)"));
			E.Verifier(E.LieuS(HotPointS13Reseau::Superette)->AlarmeSonne(), TEXT("l'alarme du lieu part (fouille, E5)"));
			return true;
		}
		return false;
	} };
}

/** A6 : braquer le caissier (E 20 s, arme en main), un tir d'intimidation : la caisse remise, un seul BRAQUAGE_GERANT */
static FHotPointS13Etape S13Braquage(FName Nom = HotPointS13Reseau::Superette)
{
	return { TEXT("braquage du caissier"), [Nom](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS(Nom);
		AHotPointPersonnage* Bandit = E.Acteur();
		if (!CS || !CS->GetEmploye() || !Bandit || !UHotPointSac::De(Bandit)) { E.Compte = -1; return; }
		const FVector Employe = CS->GetEmploye()->GetActorLocation();
		const FVector Devant = Employe + CS->GetEmploye()->GetActorForwardVector() * 150.f;
		// le Fournil : la place du client devant le comptoir (fournil.py, CLIENTS)
		const FVector Pied = Nom == HotPointS13Reseau::Superette ? FVector(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z)
			: CS->GetLieu()->GetPose().Repere.TransformPosition(Nom == TEXT("HALLES_B042") ? FVector(152., -46., 0.) : FVector(-500., 0., 0.));
		// Parcours de remise reproductible. La graine par défaut du Fournil déclenche
		// une riposte immédiate. Seule cette partie de test fixe le tirage.
		if (Nom == TEXT("HALLES_B042")) CS->SetGrainePourTest(17);
		E.Placer(Bandit, Pied, Employe + FVector(0.f, 0.f, 40.f));
		E.Arme(Bandit, TEXT("PISTOLET"));
		E.Valeur = UHotPointSac::De(Bandit)->GetArgent();
		E.Valeur2 = CS->GetNbRipostes();
	},
	[Nom](FHotPointS13Essai& E)
	{
		AHotPointCommerce* CS = E.CommerceS(Nom);
		AHotPointPersonnage* Bandit = E.Acteur();
		if (E.Compte < 0 || !CS || !CS->GetEmploye() || !Bandit || !UHotPointSac::De(Bandit))
		{
			E.Test->AddError(TEXT("Commerce, joueur, sac ou vendeur absent pendant le braquage"));
			return true;
		}
		E.Viser(Bandit, CS->GetEmploye()->GetActorLocation() + FVector(0.f, 0.f, 40.f));
		if (E.Compte == 0 && E.Depuis > 0.5)
		{
			AHotPointPersonnage* Demandeur = E.bDedie ? E.InviteC.Get() : Bandit;
			HotPointS13Appeler(Demandeur, TEXT("ServeurDebutInteraction"), E.bDedie ? E.CopieC(CS->GetEmploye()) : static_cast<AActor*>(CS->GetEmploye()), false, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (CS->GetNbRipostes() > E.Valeur2)
		{
			E.Verifier(Nom == HotPointS13Reseau::Superette, TEXT("riposte au début du braquage (tirage) : rien n'est remis"));
			HotPointS13Appeler(E.bDedie ? E.InviteC.Get() : Bandit, TEXT("ServeurFinInteraction"));
			E.Arme(Bandit, TEXT("COUTEAU"));
			return E.Maintenant - E.T0 > 3.0;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > 3.0)
		{
			E.Verifier(CS->GetBraqueur() == Bandit, TEXT("serveur : le braquage est en cours"));
			const AHotPointCommerce* CC = E.CommerceC(Nom);
			E.Verifier(CC && CC->GetEmploye() && CC->GetEmploye()->GetEtat() == EHotPointEtatEmploye::Remplit, TEXT("invité : le caissier remplit le sac"));
			// un tir qui ne touche personne : le temps restant divisé par deux (A6, intimidation)
			E.Mesure = CS->GetFinBraquageS();
			HotPointVille::DiffuserCrime(E.S(), EHotPointTypeCrime::Tir, Bandit, nullptr, Bandit->GetActorLocation(), TEXT("TIR_PISTOLET"));
			E.Verifier(CS->GetFinBraquageS() < E.Mesure - 3.0, TEXT("intimidation : le remplissage raccourcit"));
			++E.Compte;
		}
		if (E.Compte == 2 && !CS->GetBraqueur())
		{
			E.Verifier(UHotPointSac::De(Bandit)->GetArgent() > E.Valeur, TEXT("la caisse est remise dans le sac du braqueur"));
			E.Verifier(E.CrimesActe(TEXT("BRAQUAGE_GERANT"), Bandit) <= ((E.bDedie || Nom != HotPointS13Reseau::Superette) ? 1 : 0), TEXT("un seul BRAQUAGE_GERANT par bandit et par visite (menace et braquage compris)"));
			E.Verifier(E.CrimesActe(TEXT("BRAQUAGE_GERANT_REUSSI"), Bandit) >= 1, TEXT("BRAQUAGE_GERANT_REUSSI (le butin compte)"));
			E.Arme(Bandit, TEXT("COUTEAU"));
			HotPointS13Appeler(E.bDedie ? E.InviteC.Get() : Bandit, TEXT("ServeurFinInteraction"));
			return true;
		}
		return false;
	} };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA7Clients, "HotPoint.DA7.ClientsFournil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDA7Clients::RunTest(const FString&)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai&, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add({ TEXT("Clients du Fournil hors champ, puis vus chez l'invité"), [](FHotPointS13Essai& E)
		{
			if (auto* Heure = UHotPointHorloge::Get(E.S())) Heure->ForcerHeurePourTest(14.f);
			for (auto* P : { E.Hote.Get(), E.InviteS.Get() }) E.Remettre(P);
		}, [](FHotPointS13Essai& E)
		{
			const FName Nom(TEXT("HALLES_B042"));
			auto* Foule = UHotPointFoule::Get(E.S());
			const auto* Lieu = E.LieuS(Nom);
			const auto* Commerce = E.CommerceS(Nom);
			if (!Lieu || !Foule || !Commerce || !Foule->NombreComptoirs())
			{
				if (E.Depuis < 15.) return false;
				E.Verifier(false, TEXT("Fournil et comptoirs chargés"));
				return true;
			}
			auto Clients = [Nom](UWorld* Monde)
			{
				TArray<FName> Types;
				for (TActorIterator<AHotPointCivil> It(Monde); It; ++It)
				{
					if (It->GetLieu() == Nom && It->GetRole() == EHotPointRoleCivil::Client)
						Types.Add(It->GetTypeCivil());
				}
				Types.Sort(FNameLexicalLess());
				return Types;
			};
			if (!E.Compte)
			{
				const FTransform Lot = Lieu->GetPose().Repere;
				const FVector Caisse = Lot.TransformPosition(FVector(226., -93., 105.));
				E.Placer(E.Hote.Get(), Lot.TransformPosition(FVector(152., -46., 0.)), Caisse);
				E.Placer(E.InviteS.Get(), Lot.TransformPosition(FVector(226., 25., 0.)), Caisse);
				// Le vendeur est chargé par proximité, puis l'ouverture est contrôlée par le commerce.
				E.Compte = 1;
				return false;
			}
			if (E.Compte == 1)
			{
				if (!Commerce->EstOuvert() || !Commerce->GetEmploye())
				{
					if (E.Depuis < 20.) return false;
					E.Verifier(false, TEXT("Vendeur présent et Fournil ouvert à 14 h"));
					return true;
				}
				E.Verifier(Foule->AvancerClientsPourEssai(Nom) == 2, TEXT("Deux places du vrai comptoir, sans doublon"));
				E.Compte = 2;
				E.T0 = E.Maintenant;
				return false;
			}
			if (E.Compte == 2)
			{
				if (E.Maintenant - E.T0 < 3.) return false;
				E.Verifier(Clients(E.S()).IsEmpty(), TEXT("Aucun client ne surgit près des joueurs"));
				const FVector Rue(-13380., 330., 14.);
				E.Placer(E.Hote.Get(), Rue, Rue + FVector(1000., 0., 165.));
				E.Placer(E.InviteS.Get(), Rue + FVector(0., 180., 0.), Rue + FVector(1000., 180., 165.));
				E.Compte = 3;
				E.T0 = E.Maintenant;
				return false;
			}
			const auto Serveur = Clients(E.S());
			const auto Invite = Clients(E.C());
			const bool bVus = Serveur.Num() == 2 && !Serveur.Contains(NAME_None) && Serveur == Invite;
			if (!bVus && E.Maintenant - E.T0 < 12.) return false;
			E.Verifier(bVus, FString::Printf(TEXT("Même paire de clients au Fournil, serveur %d, invité %d"), Serveur.Num(), Invite.Num()));
			return true;
		} });
	}, TEXT("/Game/VilleNeuve/L_VilleNeuve"));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA7Reseau, "HotPoint.DA7.BraquageFournil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDA7Reseau::RunTest(const FString&)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai&, TArray<FHotPointS13Etape>& Etapes)
	{
		const FName Nom(TEXT("HALLES_B042"));
		Etapes.Add({ TEXT("Fournil des Halles, hôte et invité au comptoir"), [](FHotPointS13Essai& E)
		{
			if (auto* Heure = UHotPointHorloge::Get(E.S())) Heure->ForcerHeurePourTest(14.f);
			for (auto* P : { E.Hote.Get(), E.InviteS.Get() })
			{
				E.Remettre(P);
				E.Arme(P, TEXT("COUTEAU"));
			}
		}, [Nom](FHotPointS13Essai& E)
		{
			const auto* Lieu = E.LieuS(Nom);
			if (Lieu && !E.Compte)
			{
				const FTransform Lot = Lieu->GetPose().Repere;
				const FVector Caisse = Lot.TransformPosition(FVector(226., -93., 105.));
				E.Placer(E.Hote.Get(), Lot.TransformPosition(FVector(152., -46., 0.)), Caisse);
				E.Placer(E.InviteS.Get(), Lot.TransformPosition(FVector(226., 25., 0.)), Caisse);
				E.Compte = 1;
			}
			const auto* S = E.CommerceS(Nom);
			const auto* C = E.CommerceC(Nom);
			const bool bPret = E.Depuis > 3. && S && C && S->EstOuvert() && C->EstOuvert()
				&& S->GetEmploye() && C->GetEmploye() && E.Hote.IsValid() && E.InviteC.IsValid()
				&& E.Hote->GetDistanceTo(S->GetEmploye()) < 400.f && E.InviteC->GetDistanceTo(C->GetEmploye()) < 500.f;
			if (!bPret && E.Depuis < 25.) return false;
			E.Verifier(bPret, TEXT("HALLES_B042 ouvert, deux joueurs près du vendeur répliqué"));
			if (bPret)
			{
				const USkeletalMesh* Tablier = S->GetEmploye()->GetMesh()->GetSkeletalMeshAsset();
				E.Verifier(Tablier && Tablier->GetName() == TEXT("SKM_Civil_14")
					&& Tablier == C->GetEmploye()->GetMesh()->GetSkeletalMeshAsset(),
					TEXT("Vendeur en tablier identique chez les deux joueurs"));
			}
			return true;
		} });
		Etapes.Add(S13Braquage(Nom));
	}, TEXT("/Game/VilleNeuve/L_VilleNeuve"));
}

/** D3 à D6, D5 : l'invité force un distributeur (Maj + E 5 s) : alarme de la grappe vue chez lui, 55 à 160 $, vidé ; le 2e de la
 *  grappe forcé ne refait pas d'alarme ; la recharge remplit */
static FHotPointS13Etape S13Distributeur()
{
	return { TEXT("distributeur forcé"), [](FHotPointS13Essai& E)
	{
		UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
		const FVector Ici = HotPointS13Reseau::Base + FVector(0.f, -900.f, 0.f);
		if (!E.Distrib1.IsValid())
		{
			// face à +X ; le second à 3 m, même grappe
			E.Distrib1 = S->Poser(TEXT("DISTRIBUTEUR_ESSAI_1"), TEXT("GRAPPE_ESSAI"), TEXT("SUPERETTE_ESSAI"), FTransform(FRotator(0.f, 0.f, 0.f), Ici), TEXT("Essai"));
			E.Distrib2 = S->Poser(TEXT("DISTRIBUTEUR_ESSAI_2"), TEXT("GRAPPE_ESSAI"), TEXT("SUPERETTE_ESSAI"), FTransform(FRotator(0.f, 0.f, 0.f), Ici + FVector(0.f, 300.f, 0.f)), TEXT("Essai"));
		}
		E.Remettre(E.InviteS.Get());
		E.Valeur2 = S->GetNbAlarmes();
		E.Placer(E.InviteS.Get(), Ici + FVector(140.f, 0.f, 0.f), Ici + FVector(0.f, 0.f, 110.f));
	},
	[](FHotPointS13Essai& E)
	{
		UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
		AHotPointDistributeur* D1 = E.Distrib1.Get();
		AHotPointDistributeur* D2 = E.Distrib2.Get();
		if (!D1 || !D2)
		{
			E.Test->AddError(TEXT("distributeurs d'essai non posés"));
			return true;
		}
		if (E.Compte == 0 && E.Depuis > 1.0)
		{
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(D1), true, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			E.Verifier(S->GetNbAlarmes() == E.Valeur2 + 1 && E.CrimesActe(TEXT("CAMBRIOLAGE"), E.InviteS.Get()) >= 1, TEXT("l'alarme part dès le début du forçage (D6)"));
			const AHotPointDistributeur* D1C = E.CopieC(D1);
			const AHotPointDistributeur* D2C = E.CopieC(D2);
			E.Verifier(D1C && D1C->AlarmeSonne() && D2C && D2C->AlarmeSonne(), TEXT("invité : toute la grappe sonne"));
			++E.Compte;
		}
		if (E.Compte == 2 && E.Maintenant - E.T0 > S->GetRegles().forcer_s + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			const int32 Argent = UHotPointSac::De(E.InviteS.Get())->GetArgent();
			E.Verifier(Argent >= S->GetRegles().butin_min && Argent <= S->GetRegles().butin_max, FString::Printf(TEXT("butin du forçage : %d $ (55 à 160)"), Argent));
			E.Verifier(D1->EstVide() && E.CopieC(D1) && E.CopieC(D1)->EstVide(), TEXT("vidé, vu chez les deux"));
			E.Verifier(S->GrappeEnRecharge(D1->GetGrappe()), TEXT("la grappe est en recharge (D5)"));
			// le 2e de la grappe
			E.Placer(E.InviteS.Get(), D2->GetActorLocation() + FVector(140.f, 0.f, 0.f), D2->GetActorLocation() + FVector(0.f, 0.f, 110.f));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 3 && E.Maintenant - E.T0 > 1.0)
		{
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(D2), true, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 4 && E.Maintenant - E.T0 > S->GetRegles().forcer_s + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			E.Verifier(S->GetNbAlarmes() == E.Valeur2 + 1, TEXT("le 2e distributeur de la grappe : pas de 2e alarme (une par visite)"));
			E.Verifier(D2->EstVide(), TEXT("le 2e est vidé aussi"));
			S->FinirRechargePourTest(D1->GetGrappe());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 5 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS)
		{
			E.Verifier(!D1->EstVide() && E.CopieC(D1) && !E.CopieC(D1)->EstVide(), TEXT("fin de la recharge : rempli, vu chez l'invité"));
			return true;
		}
		return false;
	} };
}

/** D8, D9 : retrait à la carte volée, code connu : 20 à 80 $, la carte consommée */
static FHotPointS13Etape S13Carte()
{
	return { TEXT("retrait à la carte volée"), [](FHotPointS13Essai& E)
	{
		UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
		E.Remettre(E.InviteS.Get());
		UHotPointSac::De(E.InviteS.Get())->RecevoirObjet(TEXT("CARTE_BANCAIRE"), 1);
		S->ServeurApprendreCode(E.InviteS.Get());
		AHotPointDistributeur* D1 = E.Distrib1.Get();
		E.Placer(E.InviteS.Get(), D1->GetActorLocation() + FVector(140.f, 0.f, 0.f), D1->GetActorLocation() + FVector(0.f, 0.f, 110.f));
	},
	[](FHotPointS13Essai& E)
	{
		UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
		if (E.Compte == 0 && E.Depuis > 1.0)
		{
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.Distrib1.Get()), false, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > S->GetRegles().retrait_s + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			UHotPointSac* Sac = UHotPointSac::De(E.InviteS.Get());
			E.Verifier(Sac->GetArgent() >= S->GetRegles().retrait_carte_min && Sac->GetArgent() <= S->GetRegles().retrait_carte_max,
				FString::Printf(TEXT("retrait : %d $ (20 à 80)"), Sac->GetArgent()));
			E.Verifier(Sac->GetContenu().Combien(TEXT("CARTE_BANCAIRE")) == 0, TEXT("la carte est consommée (un seul retrait)"));
			E.Verifier(S->CodesConnus(E.InviteS.Get()) == 0, TEXT("le code connu a servi"));
			return true;
		}
		return false;
	} };
}

/** La banque d'essai : BANQUE_1 posée sur la dalle (repères et plan de la vraie), durées courtes */
static AHotPointBanque* S13PoserBanque(FHotPointS13Essai& E)
{
	if (E.Banque.IsValid())
	{
		return E.Banque.Get();
	}
	FHotPointLigneLieu Ligne;
	Ligne.type = TEXT("BANQUE");
	// les objectifs de BANQUE_1 (Lieux.csv : le type BANQUE n'en a pas) : 2 caisses de guichet, 6 coffres individuels
	Ligne.objectifs = TEXT("CAISSE;CAISSE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE;COFFRE");
	Ligne.carte = TEXT("L_Quartier_Proto");
	Ligne.x_m = HotPointS13Reseau::PlaceBanque.X / 100.f;
	Ligne.y_m = HotPointS13Reseau::PlaceBanque.Y / 100.f;
	Ligne.z_m = 0.f;
	Ligne.lacet_deg = 0.f;
	Ligne.longueur_m = 45.f;
	Ligne.largeur_m = 42.f;
	Ligne.alarme = 1;
	Ligne.alarme_bouton_muette = 1;
	Ligne.disponible_si = TEXT("CAISSE:OUVERT;COFFRE:TOUJOURS");
	HotPointLieuxGeometrie::FHotPointLieuPose Pose;
	FString Raison;
	if (!HotPointLieuxGeometrie::PoserLigne(TEXT("BANQUE_1"), Ligne, Pose, Raison))
	{
		E.Test->AddError(TEXT("banque d'essai : ") + Raison);
		return nullptr;
	}
	AHotPointLieu* Lieu = UHotPointLieux::Get(E.S())->PoserPourTest(Pose);
	AHotPointBanque* Banque = UHotPointCommerces::Get(E.S())->PoserBanque(Lieu);
	if (Banque)
	{
		FHotPointLigneBanque Courte = Banque->GetLigne();
		Courte.perceuse_pose_s = 1.f;
		Courte.perceuse_s = 4.f;
		Courte.perceuse_arret_s = 1.f;
		Courte.perceuse_relance_s = 1.f;
		Courte.code_entrer_s = 1.f;
		Courte.temporisation_s = 2.f;
		Courte.bureau_crocheter_s = 1.f;
		Courte.alarme_ouverture_nuit_s = 1.f;
		Banque->ReglerPourTest(Courte);
		E.Banque = Banque;
	}
	return Banque;
}

/** B11, B13 : la nuit, le tiroir du directeur (le code), le code entré, la temporisation, la porte ouverte ; l'alarme silencieuse après */
static FHotPointS13Etape S13BanqueCode()
{
	return { TEXT("banque : tiroir, code, temporisation"), [](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = S13PoserBanque(E);
		if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(E.S()))
		{
			Horloge->ForcerHeurePourTest(2.f);
		}
		if (B)
		{
			// la nuit, sans être vu : les caméras coupées au coffret (B9, B13)
			B->ServeurCouperCameras();
		}
		AHotPointPersonnage* Bandit = E.Acteur();
		E.Remettre(Bandit);
		E.Arme(Bandit, TEXT("COUTEAU"));
		if (B && B->GetTiroir())
		{
			const FVector Tiroir = B->GetTiroir()->GetActorLocation();
			E.Placer(Bandit, Tiroir + B->GetActorForwardVector() * 110.f - FVector(0.f, 0.f, Tiroir.Z), Tiroir);
		}
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = E.Banque.Get();
		AHotPointPersonnage* Bandit = E.Acteur();
		if (!B || !B->GetPorte() || !B->GetTiroir())
		{
			E.Test->AddError(TEXT("banque d'essai incomplète"));
			return true;
		}
		B->ControlerMaintenantPourTest();
		AHotPointPersonnage* Demandeur = E.bDedie ? E.InviteC.Get() : Bandit;
		auto Cible = [&E](AActor* Serveur) -> AActor* { return E.bDedie ? static_cast<AActor*>(E.CopieC(Serveur, 60.0)) : Serveur; };
		if (E.Compte == 0 && E.Depuis > 1.5)
		{
			E.Verifier(!B->EstOuverte(), TEXT("2 h : la banque est fermée"));
			E.Viser(Bandit, B->GetTiroir()->GetActorLocation());
			HotPointS13Appeler(Demandeur, TEXT("ServeurDebutInteraction"), Cible(B->GetTiroir()), false, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > 1.0 + HotPointS13Reseau::DelaiReseauS + 0.5)
		{
			E.Verifier(B->ConnaitLeCode(Bandit), TEXT("le tiroir crocheté : le code du coffre est connu (B11)"));
			HotPointS13Appeler(Demandeur, TEXT("ServeurFinInteraction"));
			const FVector Porte = B->GetPorte()->GetActorLocation();
			E.Placer(Bandit, Porte + B->GetPorte()->GetActorForwardVector() * 120.f, Porte + FVector(0.f, 0.f, 120.f));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 2 && E.Maintenant - E.T0 > 1.0)
		{
			E.Viser(Bandit, B->GetPorte()->GetActorLocation() + FVector(0.f, 0.f, 120.f));
			E.Valeur = B->GetNbAlarmes();
			HotPointS13Appeler(Demandeur, TEXT("ServeurDebutInteraction"), Cible(B->GetPorte()), false, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 3 && E.Maintenant - E.T0 > 1.0 + HotPointS13Reseau::DelaiReseauS)
		{
			E.Verifier(B->GetPorte()->GetEtat() == EHotPointEtatPorteCoffres::Temporisation, TEXT("le code entré : temporisation (B13)"));
			E.Verifier(B->GetNbAlarmes() == E.Valeur, TEXT("pas d'alarme pendant la temporisation"));
			const auto Info = B->GetPorte()->DonnerInfoInteraction(Bandit);
			E.Verifier(!Info.bDisponible && Info.Message.ToString().Contains(TEXT("Ouverture dans")), TEXT("temporisation visible sans seconde action possible"));
			HotPointS13Appeler(Demandeur, TEXT("ServeurFinInteraction"));
			++E.Compte;
		}
		if (E.Compte == 4 && B->GetPorte()->EstOuverte())
		{
			E.Verifier(!B->ConnaitLeCode(Bandit), TEXT("le code est oublié à l'ouverture"));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		// l'invité : on attend la porte ouverte jusqu'à 3 s de plus que le délai du réseau (pertes de 1 %)
		const AHotPointPorteCoffres* PorteVue = E.Compte == 5 ? E.CopieC(B->GetPorte(), 60.0) : nullptr;
		if (E.Compte == 5 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 0.5
			&& ((PorteVue && PorteVue->EstOuverte()) || E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 3.5))
		{
			const AHotPointPorteCoffres* PorteC = PorteVue;
			HotPointS13Reseau::Ecrire(FString::Printf(TEXT("porte (code) : serveur état %d ; invité %s, état %d, après %.1f s"),
				static_cast<int32>(B->GetPorte()->GetEtat()), PorteC ? TEXT("trouvée") : TEXT("absente"),
				PorteC ? static_cast<int32>(PorteC->GetEtat()) : -1, E.Maintenant - E.T0));
			E.Verifier(PorteC && PorteC->EstOuverte(), TEXT("invité : la porte de la salle des coffres s'ouvre"));
			E.Verifier(B->GetNbAlarmes() == E.Valeur + 1 && !B->AlarmeSonore(), TEXT("de nuit, l'alarme silencieuse part après l'ouverture, quoi qu'il arrive"));
			E.Verifier(E.Objectif(B->GetLieu(), TEXT("COFFRE")) != nullptr, TEXT("les coffres individuels de la fouille sont là"));
			B->GetPorte()->ServeurFermer();
			if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(E.S()))
			{
				Horloge->ForcerHeurePourTest(11.f);
			}
			return true;
		}
		return false;
	} };
}

/** B12 : la perceuse posée (alarme sonore vue), arrêtée par un policier, relancée ; la porte s'ouvre */
static FHotPointS13Etape S13BanquePerceuse()
{
	return { TEXT("banque : perceuse, arrêt, relance"), [](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = S13PoserBanque(E);
		AHotPointPersonnage* Bandit = E.Acteur();
		if (B)
		{
			const FVector Porte = B->GetPorte()->GetActorLocation();
			E.Placer(Bandit, Porte + B->GetPorte()->GetActorForwardVector() * 120.f, Porte + FVector(0.f, 0.f, 120.f));
		}
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = E.Banque.Get();
		AHotPointPersonnage* Bandit = E.Acteur();
		AHotPointPersonnage* Demandeur = E.bDedie ? E.InviteC.Get() : Bandit;
		AActor* PorteCible = E.bDedie ? static_cast<AActor*>(E.CopieC(B->GetPorte(), 60.0)) : static_cast<AActor*>(B->GetPorte());
		E.Viser(Bandit, B->GetPorte()->GetActorLocation() + FVector(0.f, 0.f, 120.f));
		if (E.Compte == 0 && E.Depuis > 1.0)
		{
			HotPointS13Appeler(Demandeur, TEXT("ServeurDebutInteraction"), PorteCible, true, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > 1.0 + HotPointS13Reseau::DelaiReseauS)
		{
			HotPointS13Appeler(Demandeur, TEXT("ServeurFinInteraction"));
			E.Verifier(B->GetPorte()->GetEtat() == EHotPointEtatPorteCoffres::Perceuse, TEXT("la perceuse tourne (B12)"));
			const AHotPointBanque* BC = E.CopieC(B, 100.0);
			E.Verifier(BC && BC->AlarmeSonore(), TEXT("invité : l'alarme sonore de la banque"));
			// un policier l'arrête (dans un essai à deux, l'autre joueur devient policier)
			if (!E.bDedie)
			{
				E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
				const FVector Porte = B->GetPorte()->GetActorLocation();
				E.Placer(E.InviteS.Get(), Porte + B->GetPorte()->GetActorForwardVector() * 120.f + FVector(0.f, 80.f, 0.f), Porte + FVector(0.f, 0.f, 120.f));
			}
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 2 && !E.bDedie && E.Maintenant - E.T0 > 0.8)
		{
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(B->GetPorte(), 60.0), false, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 3 && E.Maintenant - E.T0 > 1.0 + HotPointS13Reseau::DelaiReseauS)
		{
			const AHotPointPorteCoffres* PorteC = E.CopieC(B->GetPorte(), 60.0);
			E.Verifier(B->GetPorte()->PerceuseArretee() && PorteC && PorteC->PerceuseArretee(), TEXT("un policier arrête la perceuse, vu chez l'invité"));
			E.Mesure = B->GetPorte()->AvanceePerceuseS();
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurFinInteraction"));
			E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
			HotPointS13Appeler(Bandit, TEXT("ServeurDebutInteraction"), B->GetPorte(), true, E.TempsServeur());
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if ((E.Compte == 4 || (E.bDedie && E.Compte == 2)) && B->GetPorte()->EstOuverte())
		{
			E.T0 = E.Maintenant;
			E.Compte = 10;
		}
		if (E.Compte == 10 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS)
		{
			const AHotPointPorteCoffres* PorteC = E.CopieC(B->GetPorte(), 60.0);
			HotPointS13Reseau::Ecrire(FString::Printf(TEXT("porte chez l'invité : %s, état %d"), PorteC ? TEXT("trouvée") : TEXT("absente"), PorteC ? static_cast<int32>(PorteC->GetEtat()) : -1));
			E.Verifier(PorteC && PorteC->EstOuverte(), TEXT("perçage fini : la porte ouverte, vue chez l'invité"));
			HotPointS13Appeler(Bandit, TEXT("ServeurFinInteraction"));
			return true;
		}
		return false;
	} };
}

/** B8 : une arme sortie dans le hall, devant un vigile : il dégaine et tire */
static FHotPointS13Etape S13Vigile()
{
	return { TEXT("banque : vigile qui riposte"), [](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = S13PoserBanque(E);
		AHotPointPersonnage* Bandit = E.Acteur();
		E.Remettre(Bandit);
		if (B && B->GetVigiles().Num() > 0)
		{
			const AHotPointEmploye* V = B->GetVigiles()[0];
			const FVector Devant = V->GetActorLocation() + V->GetActorForwardVector() * 600.f;
			E.Placer(Bandit, FVector(Devant.X, Devant.Y, HotPointS13Reseau::PlaceBanque.Z + 2.f), V->GetActorLocation());
			E.Arme(Bandit, TEXT("PISTOLET"));
		}
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = E.Banque.Get();
		if (!B || B->GetVigiles().Num() == 0)
		{
			E.Test->AddError(TEXT("aucun vigile dans la banque d'essai"));
			return true;
		}
		B->ControlerMaintenantPourTest();
		// vu dès qu'il riposte (2e tour : avec les armes de S8, le bandit touché tombe vite et le vigile cesse de viser avant 2,5 s)
		const AHotPointEmploye* V = B->GetVigiles()[0];
		const AHotPointEmploye* VC = E.CopieC(V, 60.0);
		const bool bVu = V->GetEtat() == EHotPointEtatEmploye::Riposte && VC && VC->GetEtat() == EHotPointEtatEmploye::Riposte;
		if (!bVu && E.Depuis < 4.0)
		{
			return false;
		}
		if (!bVu)
		{
			HotPointS13Reseau::Ecrire(FString::Printf(TEXT("vigile : serveur état %d ; invité %s, état %d"), static_cast<int32>(V->GetEtat()), VC ? TEXT("trouvé") : TEXT("absent"), VC ? static_cast<int32>(VC->GetEtat()) : -1));
		}
		E.Verifier(bVu, TEXT("le vigile dégaine et vise le bandit armé, vu chez l'invité"));
		E.Arme(E.Acteur(), TEXT("COUTEAU"));
		E.Remettre(E.Acteur());
		return true;
	} };
}

/** S9, A7 : le caissier tué : GERANT_TUE, commerce fermé pour deuil, corps vu de l'invité */
static FHotPointS13Etape S13Tue()
{
	return { TEXT("caissier tué"), [](FHotPointS13Essai& E)
	{
		E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base, HotPointS13Reseau::Base + FVector(100.f, 0.f, 0.f));
		AHotPointCommerce* CS = E.CommerceS();
		if (CS && CS->GetEmploye())
		{
			CS->GetEmploye()->GetSante()->RecevoirDegats(1000.f, E.InviteS.Get());
		}
	},
	[](FHotPointS13Essai& E)
	{
		if (E.Depuis < HotPointS13Reseau::DelaiReseauS + 2.5)
		{
			return false;
		}
		AHotPointCommerce* CS = E.CommerceS();
		AHotPointCommerce* CC = E.CommerceC();
		E.Verifier(E.CrimesActe(TEXT("GERANT_TUE"), E.InviteS.Get()) == 1, TEXT("GERANT_TUE (20, violence)"));
		E.Verifier(CS->GetEtat() == EHotPointEtatCommerce::FermeDeuil && CC && CC->GetEtat() == EHotPointEtatCommerce::FermeDeuil, TEXT("fermé pour deuil, vu chez l'invité"));
		E.Verifier(CC && CC->GetEmploye() && CC->GetEmploye()->GetEtat() == EHotPointEtatEmploye::Mort, TEXT("invité : le corps"));
		return true;
	} };
}

// ============================================================================================================
// Les essais
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13ReseauTest, "HotPoint.S13.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13ReseauTest::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add(S13Achat());
		Etapes.Add(S13Client());
		Etapes.Add(S13Etalage());
		Etapes.Add(S13Menace());
		Etapes.Add(S13Braquage());
		Etapes.Add(S13Distributeur());
		Etapes.Add(S13Carte());
		Etapes.Add(S13BanqueCode());
		Etapes.Add(S13BanquePerceuse());
		Etapes.Add(S13Vigile());
		Etapes.Add(S13Tue());
	});
}

/**
 * TG1F : la cathédrale posée la nuit sur la dalle (ses vrais repères). Deux vigiles restent ; l'invité voit les faisceaux à la hauteur du
 * serveur ; coupés au coffret, on les traverse sans alarme ; rétablis, le premier corps qui les coupe donne l'alarme silencieuse, une fois.
 */
static FHotPointS13Etape S13Cathedrale()
{
	return { TEXT("cathédrale : vigiles de nuit, faisceaux vus, coupés, touchés"), [](FHotPointS13Essai& E)
	{
		if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(E.S())) { Horloge->ForcerHeurePourTest(2.f); }
		FHotPointLigneLieu Ligne;
		HotPointTablesLieux::TrouverLieu(TEXT("CATHEDRALE_1"), Ligne);
		Ligne.carte = TEXT("L_Quartier_Proto");
		Ligne.x_m = HotPointS13Reseau::PlaceBanque.X / 100.f;
		Ligne.y_m = HotPointS13Reseau::PlaceBanque.Y / 100.f;
		Ligne.z_m = 0.f;
		Ligne.lacet_deg = 0.f;
		HotPointLieuxGeometrie::FHotPointLieuPose Pose;
		FString Raison;
		if (HotPointLieuxGeometrie::PoserLigne(TEXT("CATHEDRALE_1"), Ligne, Pose, Raison))
		{
			E.Banque = UHotPointCommerces::Get(E.S())->PoserBanque(UHotPointLieux::Get(E.S())->PoserPourTest(Pose));
		}
		E.Remettre(E.Hote.Get());
		E.Arme(E.Hote.Get(), TEXT("COUTEAU"));
	},
	[](FHotPointS13Essai& E)
	{
		AHotPointBanque* B = E.Banque.Get();
		if (!B || B->GetFaisceaux().Num() != 3 || !B->GetCoffret())
		{
			E.Test->AddError(TEXT("cathédrale d'essai incomplète"));
			return true;
		}
		AHotPointFaisceau* F = B->GetFaisceaux()[1];
		AHotPointPersonnage* Bandit = E.Hote.Get();
		const FVector Pied = F->GetActorLocation();
		if (E.Compte == 0 && E.Depuis > 2.0)
		{
			int32 Presents = 0;
			for (const AHotPointEmploye* V : B->GetVigiles()) { Presents += V && V->EstPresent() ? 1 : 0; }
			E.Verifier(B->GetVigiles().Num() == 6 && Presents == 2, FString::Printf(TEXT("2 h : 2 vigiles sur 6 restent (%d)"), Presents));
			E.Verifier(B->GetCameras().Num() == 5, TEXT("cinq caméras"));
			const AHotPointEmploye* VC = E.CopieC(B->GetVigiles()[0].Get(), 60.0);
			const float Ecart = VC ? FMath::Abs(FRotator::NormalizeAxis(VC->GetActorRotation().Yaw - B->GetVigiles()[0]->GetActorRotation().Yaw)) : 999.f;
			E.Verifier(B->GetVigiles()[0]->IsActorTickEnabled() && VC && VC->IsActorTickEnabled() && Ecart < 40.f, FString::Printf(TEXT("le vigile de nuit se retourne, pareil chez l'invité (écart %.0f degrés)"), Ecart));
			// la suite juge les seuls faisceaux : plus personne pour voir
			for (AHotPointEmploye* V : B->GetVigiles()) { if (V) { V->Destroy(); } }
			// policier : un voleur filmé ici donnerait l'alarme avant le faisceau (une seule par visite)
			E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
			E.Placer(E.InviteS.Get(), Pied + FVector(500.f, 0.f, 0.f), Pied + FVector(0.f, 0.f, 100.f));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 1 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 2.0)
		{
			const AHotPointFaisceau* FC = E.CopieC(F, 60.0);
			E.Verifier(FC != nullptr, TEXT("invité : il voit le faisceau"));
			if (FC)
			{
				const auto Rayon = [](const AHotPointFaisceau* A) { TArray<UStaticMeshComponent*> C; A->GetComponents(C); return C.Num() > 0 ? C[0]->GetRelativeLocation().Z : -1.0; };
				E.Verifier(FMath::Abs(Rayon(FC) - Rayon(F)) < 25.0, FString::Printf(TEXT("invité : le rayon est à la hauteur du serveur (%.0f et %.0f cm)"), Rayon(FC), Rayon(F)));
			}
			B->ServeurCouperCameras();
			E.Verifier(B->GetNbAlarmes() == 0, TEXT("aucune alarme avant de commencer"));
			E.Valeur = B->GetNbAlarmes();
			E.Placer(Bandit, Pied, Pied + FVector(-300.f, 0.f, 100.f));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 2 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 1.5)
		{
			const AHotPointFaisceau* FC = E.CopieC(F, 60.0);
			E.Verifier(FC && FC->GetEtat() == EHotPointEtatPiege::Coupe, TEXT("invité : le faisceau coupé au coffret s'éteint"));
			E.Verifier(B->GetNbAlarmes() == E.Valeur, TEXT("coupé, on le traverse sans alarme"));
			E.Placer(Bandit, Pied + FVector(300.f, 0.f, 0.f), Pied);
			E.Placer(E.InviteS.Get(), Pied, Pied + FVector(-300.f, 0.f, 100.f));
			F->RetablirPourTest();
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 3 && E.Maintenant - E.T0 > 1.5)
		{
			E.Verifier(B->GetNbAlarmes() == E.Valeur, TEXT("un policier debout dans le rayon, un voleur à trois mètres : rien"));
			E.Placer(E.InviteS.Get(), Pied + FVector(500.f, 0.f, 0.f), Pied);
			E.Placer(Bandit, Pied, Pied + FVector(-300.f, 0.f, 100.f));
			E.T0 = E.Maintenant;
			++E.Compte;
		}
		if (E.Compte == 4 && E.Maintenant - E.T0 > 1.5)
		{
			E.Verifier(B->GetNbAlarmes() == E.Valeur + 1 && !B->AlarmeSonore(), TEXT("debout dans le rayon : l'alarme silencieuse part, une seule fois"));
			return true;
		}
		return false;
	} };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTG1FReseauTest, "HotPoint.TG1F.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTG1FReseauTest::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add(S13Cathedrale());
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13DedieTest, "HotPoint.S13.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13DedieTest::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, true, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add(S13Achat());
		Etapes.Add(S13Braquage());
		Etapes.Add(S13Distributeur());
		Etapes.Add(S13BanqueCode());
		Etapes.Add(S13BanquePerceuse());
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13TricheurTest, "HotPoint.S13.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13TricheurTest::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add({ TEXT("demandes refusées"), [](FHotPointS13Essai& E)
		{
			AHotPointCommerce* CS = E.CommerceS();
			E.Arme(E.InviteS.Get(), TEXT("PISTOLET"));
			// braquer à 10 m
			const FVector Employe = CS->GetEmploye()->GetActorLocation();
			const FVector Loin = Employe + CS->GetEmploye()->GetActorForwardVector() * 1000.f;
			E.Placer(E.InviteS.Get(), FVector(Loin.X, Loin.Y, HotPointS13Reseau::Base.Z), Employe);
		},
		[](FHotPointS13Essai& E)
		{
			AHotPointCommerce* CS = E.CommerceS();
			if (E.Compte == 0 && E.Depuis > 0.5)
			{
				HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(CS->GetEmploye()), false, E.TempsServeur());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 1 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS)
			{
				E.Verifier(!CS->GetBraqueur(), TEXT("braquer à 10 m : refusé"));
				// en policier, à portée
				E.Camp(E.InviteS.Get(), EHotPointEquipe::Police);
				const FVector Employe = CS->GetEmploye()->GetActorLocation();
				const FVector Pres = Employe + CS->GetEmploye()->GetActorForwardVector() * 150.f;
				E.Placer(E.InviteS.Get(), FVector(Pres.X, Pres.Y, HotPointS13Reseau::Base.Z), Employe);
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 2 && E.Maintenant - E.T0 > 0.8)
			{
				HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(CS->GetEmploye()), false, E.TempsServeur());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 3 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS)
			{
				E.Verifier(!CS->GetBraqueur(), TEXT("un policier ne braque pas : refusé"));
				E.Verifier(CS->GetMenacePar() == nullptr, TEXT("un policier ne menace pas"));
				E.Camp(E.InviteS.Get(), EHotPointEquipe::Bandit);
				E.Arme(E.InviteS.Get(), TEXT("COUTEAU"));
				// le sac écrit chez soi ne change rien au serveur : l'argent du serveur seul compte (achat sans argent : refusé)
				E.Remettre(E.InviteS.Get());
				AHotPointArticle* Article = CS->GetArticles()[0];
				E.Valeur2 = Article->GetStock();
				const FVector Devant = Article->GetActorLocation() + Article->GetActorForwardVector() * -90.f;
				E.Placer(E.InviteS.Get(), FVector(Devant.X, Devant.Y, HotPointS13Reseau::Base.Z), Article->GetActorLocation());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 4 && E.Maintenant - E.T0 > 0.8)
			{
				HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(CS->GetArticles()[0].Get()), false, E.TempsServeur());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 5 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS)
			{
				E.Verifier(CS->GetArticles()[0]->GetStock() == E.Valeur2, TEXT("acheter sans argent : refusé, rien pris"));
				return true;
			}
			return false;
		} });
		Etapes.Add(S13Distributeur());
		Etapes.Add({ TEXT("distributeur vidé, code inconnu, perceuse en bandit"), [](FHotPointS13Essai& E)
		{
			UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
			AHotPointDistributeur* D1 = E.Distrib1.Get();
			// vidé à nouveau (forcé par le serveur) : un 2e forçage du même ne paie pas
			S->ServeurFinForcage(D1, E.InviteS.Get());
			E.Valeur = UHotPointSac::De(E.InviteS.Get())->GetArgent();
			E.Placer(E.InviteS.Get(), D1->GetActorLocation() + FVector(140.f, 0.f, 0.f), D1->GetActorLocation() + FVector(0.f, 0.f, 110.f));
		},
		[](FHotPointS13Essai& E)
		{
			UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
			if (E.Compte == 0 && E.Depuis > 0.8)
			{
				HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(E.Distrib1.Get()), true, E.TempsServeur());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 1 && E.Maintenant - E.T0 > S->GetRegles().forcer_s + HotPointS13Reseau::DelaiReseauS + 0.5)
			{
				E.Verifier(UHotPointSac::De(E.InviteS.Get())->GetArgent() == E.Valeur, TEXT("forcer un distributeur vidé : rien"));
				HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurFinInteraction"));
				return true;
			}
			return false;
		} });
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13RattrapageTest, "HotPoint.S13.Rattrapage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13RattrapageTest::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add({ TEXT("loin pendant les faits, puis de retour"), [](FHotPointS13Essai& E)
		{
			// l'invité part à 400 m (hors de portée réseau des commerces : 150 m)
			E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base + FVector(0.f, 40000.f, 0.f), HotPointS13Reseau::Base);
		},
		[](FHotPointS13Essai& E)
		{
			AHotPointCommerce* CS = E.CommerceS();
			if (E.Compte == 0 && E.Depuis > 2.0)
			{
				// le caissier tué pendant qu'il est loin ; un distributeur de la supérette forcé (alarme de 3 min)
				CS->GetEmploye()->GetSante()->RecevoirDegats(1000.f, E.Hote.Get());
				UHotPointDistributeurs* S = UHotPointDistributeurs::Get(E.S());
				E.Distrib1 = S->Poser(TEXT("DISTRIBUTEUR_RATTRAPAGE"), TEXT("GRAPPE_RATTRAPAGE"), TEXT("SUPERETTE_ESSAI"),
					FTransform(FRotator::ZeroRotator, HotPointS13Reseau::Base + FVector(0.f, -900.f, 0.f)), TEXT("Essai"));
				S->ServeurDebutForcage(E.Distrib1.Get(), E.Hote.Get());
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 1 && E.Maintenant - E.T0 > 3.0)
			{
				E.Placer(E.InviteS.Get(), HotPointS13Reseau::Base, HotPointS13Reseau::Base + FVector(100.f, 0.f, 0.f));
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 2 && E.Maintenant - E.T0 > HotPointS13Reseau::DelaiReseauS + 2.0)
			{
				AHotPointCommerce* CC = E.CommerceC();
				E.Verifier(CC && CC->GetEtat() == EHotPointEtatCommerce::FermeDeuil, TEXT("de retour : le commerce est fermé pour deuil"));
				E.Verifier(CC && CC->GetEmploye() && CC->GetEmploye()->GetEtat() == EHotPointEtatEmploye::Mort, TEXT("de retour : le corps du caissier"));
				const AHotPointDistributeur* DC = E.CopieC(E.Distrib1.Get());
				E.Verifier(DC && DC->AlarmeSonne(), TEXT("de retour : l'alarme du distributeur sonne pour le temps qui reste"));
				return true;
			}
			return false;
		} });
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13Charge14Test, "HotPoint.S13.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13Charge14Test::RunTest(const FString& Parametres)
{
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13Prets());
		Etapes.Add({ TEXT("14 personnages : coût et octets"), [](FHotPointS13Essai& E)
		{
			S13PoserBanque(E);
			// 12 de plus : 6 dans la supérette, 6 dans la banque (14 avec l'hôte et l'invité), armes à feu sorties
			const FVector Commerce = E.CommerceS()->GetEmploye()->GetActorLocation();
			for (int32 I = 0; I < 6; ++I)
			{
				AHotPointPersonnage* P = E.Poser(FVector(Commerce.X + 150.f + I * 60.f, Commerce.Y - 200.f, HotPointS13Reseau::Base.Z), 0.f, EHotPointEquipe::Bandit);
				E.Arme(P, TEXT("PISTOLET"));
				AHotPointPersonnage* Q = E.Poser(HotPointS13Reseau::PlaceBanque + FVector(1500.f, -500.f + I * 150.f, 2.f), 180.f, EHotPointEquipe::Bandit);
				E.Arme(Q, TEXT("COUTEAU"));
			}
		},
		[](FHotPointS13Essai& E)
		{
			if (E.Depuis < 3.0)
			{
				return false;
			}
			UNetDriver* Pilote = E.C()->GetNetDriver();
			UNetConnection* Connexion = Pilote ? Pilote->ServerConnection : nullptr;
			if (E.Compte == 0)
			{
				// le coût au serveur : 200 contrôles de chacun
				AHotPointCommerce* CS = E.CommerceS();
				double Debut = FPlatformTime::Seconds();
				for (int32 I = 0; I < 200; ++I)
				{
					CS->ControlerMaintenantPourTest();
				}
				const double MsCommerce = (FPlatformTime::Seconds() - Debut) * 1000.0 / 200.0;
				Debut = FPlatformTime::Seconds();
				for (int32 I = 0; I < 200; ++I)
				{
					E.Banque->ControlerMaintenantPourTest();
				}
				const double MsBanque = (FPlatformTime::Seconds() - Debut) * 1000.0 / 200.0;
				E.Verifier(MsCommerce < HotPointS13Reseau::BudgetMsCommerce, FString::Printf(TEXT("un contrôle du commerce avec 14 personnages : %.3f ms (budget %.2f)"), MsCommerce, HotPointS13Reseau::BudgetMsCommerce));
				E.Verifier(MsBanque < HotPointS13Reseau::BudgetMsBanque, FString::Printf(TEXT("un contrôle de la banque avec 14 personnages : %.3f ms (budget %.2f)"), MsBanque, HotPointS13Reseau::BudgetMsBanque));
				E.OctetsDebut = Connexion ? Connexion->InTotalBytes : 0;
				E.T0 = E.Maintenant;
				++E.Compte;
			}
			if (E.Compte == 1 && E.Maintenant - E.T0 > 10.0)
			{
				// au repos (personne ne bouge, le commerce endormi) : ce que l'invité reçoit, personnages compris
				const double Octets = Connexion ? static_cast<double>(Connexion->InTotalBytes - E.OctetsDebut) / (E.Maintenant - E.T0) : 0.0;
				HotPointS13Reseau::Ecrire(FString::Printf(TEXT("octets reçus par l'invité au repos : %.0f par seconde"), Octets));
				E.Verifier(Octets < HotPointS13Reseau::BudgetOctetsParSeconde * 14.0, FString::Printf(TEXT("au repos : %.0f octets par seconde reçus par l'invité (personnages compris)"), Octets));
				return true;
			}
			return false;
		} });
	});
}

// ============================================================================================================
// L'armurerie Gun_Shop de la ville neuve (13/11) : on entre par la porte, on vide le râtelier, on ressort ; vu pareil chez les deux
// ============================================================================================================

namespace HotPointS13Armurerie
{
	static const TCHAR* Carte = TEXT("/Game/VilleNeuve/L_VilleNeuve");
	static const FName Lieu = TEXT("ARMURERIE_1");
	static const TCHAR* ClasseBatiment = TEXT("/Game/Gun_Shop/Blueprints/BP_Building.BP_Building_C");
	/** Le bâtiment du pack est posé par la session carte au centre du lot décalé de -45 cm en x (note de S9, 13/11) */
	static const FVector BatimentLocal(-45.f, 0.f, 0.f);
	/** Dans le repère du lot (cm) : devant la porte métallique de la façade, juste derrière elle, l'allée devant le mur d'armes */
	static const FVector Dehors(1250.f, -400.f, 0.f);
	static const FVector Dedans(650.f, -250.f, 0.f);
	static const FVector Allee(-10.f, 180.f, 0.f);
	static const FVector MurArmes(-160.f, 470.f, 140.f);
	/** Juste derrière la porte (on passe droit : elle fait moins d'un mètre), et la place de l'hôte (hors de l'œil des photos) */
	static const FVector Seuil(820.f, -400.f, 0.f);
	static const FVector PlaceHote(350.f, -330.f, 0.f);
	/** L'œil des photos du mur d'armes : de l'autre côté de la boutique, vers le mur */
	static const FVector OeilMur(300.f, -150.f, 170.f);
	static const FVector VersMur(-100.f, 460.f, 150.f);

	static FString DossierPhotos()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/S13/preuves_armurerie");
	}

	/** Une photo de ce que voit une machine dans son propre monde : une capture de scène posée à l'œil donné */
	static UTextureRenderTarget2D* Photographier(UWorld* Monde, const FVector& Oeil, const FVector& Vers, TArray<TWeakObjectPtr<AActor>>& Appareils)
	{
		if (!Monde)
		{
			return nullptr;
		}
		FActorSpawnParameters Param;
		Param.ObjectFlags |= RF_Transient;
		AActor* Appareil = Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Oeil), Param);
		if (!Appareil)
		{
			return nullptr;
		}
		UTextureRenderTarget2D* Cible = NewObject<UTextureRenderTarget2D>(Appareil);
		Cible->RenderTargetFormat = RTF_RGBA8_SRGB;
		Cible->InitAutoFormat(1600, 900);
		Cible->UpdateResourceImmediate(true);
		USceneCaptureComponent2D* Capture = NewObject<USceneCaptureComponent2D>(Appareil);
		Appareil->SetRootComponent(Capture);
		Capture->FOVAngle = 85.f;
		Capture->CaptureSource = ESceneCaptureSource::SCS_FinalToneCurveHDR;
		Capture->TextureTarget = Cible;
		Capture->bCaptureEveryFrame = true;
		Capture->RegisterComponent();
		Capture->SetWorldLocationAndRotation(Oeil, (Vers - Oeil).Rotation());
		Appareils.Add(Appareil);
		return Cible;
	}

	static bool Enregistrer(UTextureRenderTarget2D* Cible, const FString& Nom)
	{
		FImage Image;
		// 5.9 : sans rendu (-NullRHI) la cible n'a pas de ressource et GetRenderTargetImage lit un pointeur nul
		// (Engine/Private/ImageUtils.cpp:455 puis :567). On saute la photo, comme le faisait la 5.8.
		if (!Cible || !Cible->GameThread_GetRenderTargetResource() || !FImageUtils::GetRenderTargetImage(Cible, Image))
		{
			return false;
		}
		const FString Chemin = DossierPhotos() / (Nom + TEXT(".png"));
		const bool bFait = FImageUtils::SaveImageByExtension(*Chemin, Image);
		HotPointS13Reseau::Ecrire(FString::Printf(TEXT("photo %s : %s"), *Chemin, bFait ? TEXT("écrite") : TEXT("ÉCHEC")));
		return bFait;
	}
}

/** L'état de l'essai de l'armurerie, en plus de FHotPointS13Essai */
struct FHotPointS13EtatArmurerie
{
	TWeakObjectPtr<AHotPointCommerce> CS;
	TWeakObjectPtr<AHotPointCommerce> CC;
	TWeakObjectPtr<AHotPointObjectif> RatelierS;
	FTransform RepereLot;
	int32 ObjetsSacAvant = 0;
	TArray<TWeakObjectPtr<AActor>> Appareils;
	TArray<TPair<FString, TWeakObjectPtr<UTextureRenderTarget2D>>> Photos;
};

static FHotPointS13EtatArmurerie& HotPointS13EtatArmurerie()
{
	static FHotPointS13EtatArmurerie Etat;
	return Etat;
}

/** Les objets du kit posés chez une machine (tous, ou ceux d'un contenu), vus seulement si demandé */
static int32 HotPointS13ArmurerieInstances(const AHotPointCommerce* C, bool bVisiblesSeulement, FName Contenu = NAME_None)
{
	if (!C)
	{
		return 0;
	}
	const HotPointDecor::FKit& Kit = C->GetKit();
	const TArray<TObjectPtr<UPrimitiveComponent>>* Liste = Contenu.IsNone() ? &Kit.Tous : Kit.Contenus.Find(Contenu);
	int32 N = 0;
	for (const TObjectPtr<UPrimitiveComponent>& P : Liste ? *Liste : TArray<TObjectPtr<UPrimitiveComponent>>())
	{
		const UPrimitiveComponent* Objet = P.Get();
		if (Objet && (!bVisiblesSeulement || Objet->IsVisible()))
		{
			N += 1;
		}
	}
	return N;
}

static int32 HotPointS13ObjetsSac(AHotPointPersonnage* Pion)
{
	const UHotPointSac* Sac = UHotPointSac::De(Pion);
	return Sac ? Sac->GetContenu().Cases.Num() + (Sac->GetContenu().Argent > 0 ? 1 : 0) + (Sac->GetContenu().ArgentChaud > 0 ? 1 : 0) : 0;
}

/** Avance le bandit de l'invité vers un point du lot par ses entrées (le vrai chemin réseau : l'invité bouge, le serveur corrige) */
static bool HotPointS13Marcher(FHotPointS13Essai& E, const FVector& PointLot, double DelaiS, const TCHAR* Quoi)
{
	const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
	AHotPointPersonnage* PC = E.InviteC.Get();
	AHotPointPersonnage* PS = E.InviteS.Get();
	if (!PC || !PS)
	{
		E.Verifier(false, TEXT("le bandit de l'invité existe"));
		return true;
	}
	const FVector But = A.RepereLot.TransformPosition(PointLot);
	const double Reste = FVector::Dist2D(PS->GetActorLocation(), But);
	if (Reste < 70.0)
	{
		E.Verifier(true, FString::Printf(TEXT("%s en %.1f s (serveur à %.0f cm du but)"), Quoi, E.Depuis, Reste));
		return true;
	}
	if (E.Depuis > DelaiS)
	{
		E.Verifier(false, FString::Printf(TEXT("%s : le bandit est resté à %.0f cm du but après %.0f s (bloqué ?)"), Quoi, Reste, DelaiS));
		return true;
	}
	const FVector Direction = (But - PC->GetActorLocation()).GetSafeNormal2D();
	PC->AddMovementInput(Direction, 1.f);
	if (AController* Controleur = PC->GetController())
	{
		Controleur->SetControlRotation(Direction.Rotation());
	}
	return false;
}

static void HotPointS13ArmurerieEnregistrerPhotos(FHotPointS13EtatArmurerie& A)
{
	int32 Faites = 0;
	for (const TPair<FString, TWeakObjectPtr<UTextureRenderTarget2D>>& P : A.Photos)
	{
		Faites += HotPointS13Armurerie::Enregistrer(P.Value.Get(), P.Key) ? 1 : 0;
	}
	for (const TWeakObjectPtr<AActor>& Appareil : A.Appareils)
	{
		if (Appareil.IsValid())
		{
			Appareil->Destroy();
		}
	}
	A.Appareils.Reset();
	A.Photos.Reset();
	HotPointS13Reseau::Ecrire(FString::Printf(TEXT("%d photo(s) écrite(s) (noires sans rendu : -NullRHI)"), Faites));
}

static FHotPointS13Etape S13ArmurerieMeublee()
{
	return { TEXT("armurerie Gun_Shop meublée pareil chez les deux (kit, points de fouille, coque)"), [](FHotPointS13Essai& E)
	{
		HotPointS13EtatArmurerie() = FHotPointS13EtatArmurerie();
		// la nuit : l'armurerie est fermée (9 h - 19 h), personne derrière le comptoir : un cambriolage
		for (UWorld* W : { E.S(), E.C() })
		{
			if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(W))
			{
				Horloge->ForcerHeurePourTest(2.f);
			}
		}
	},
	[](FHotPointS13Essai& E)
	{
		FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		AHotPointLieu* LieuS = E.LieuS(HotPointS13Armurerie::Lieu);
		// les deux joueurs devant l'armurerie : l'invité ne reçoit le lieu et son commerce que de près (distance de pertinence)
		if (LieuS && E.Compte == 0)
		{
			E.Compte = 1;
			const FTransform Lot = LieuS->GetPose().Repere;
			E.Placer(E.InviteS.Get(), Lot.TransformPosition(HotPointS13Armurerie::Dehors), Lot.GetLocation());
			E.Placer(E.Hote.Get(), Lot.TransformPosition(HotPointS13Armurerie::Dehors + FVector(0.f, 250.f, 0.f)), Lot.GetLocation());
		}
		const UHotPointCommerces* Commerces = UHotPointCommerces::Get(E.S());
		A.CS = Commerces && LieuS ? Commerces->CommerceDe(LieuS) : nullptr;
		A.CC = E.CommerceC(HotPointS13Armurerie::Lieu);
		const int32 NS = HotPointS13ArmurerieInstances(A.CS.Get(), false);
		const int32 NC = HotPointS13ArmurerieInstances(A.CC.Get(), false);
		int32 ObjectifsC = 0;
		for (TActorIterator<AHotPointObjectif> It(E.C()); It; ++It)
		{
			ObjectifsC += It->GetLieu() && It->GetLieu()->GetNomLieu() == HotPointS13Armurerie::Lieu ? 1 : 0;
		}
		const bool bPret = LieuS && A.CS.IsValid() && A.CC.IsValid() && NS > 0 && NC == NS && ObjectifsC >= 4;
		if (!bPret && E.Depuis < 40.0)
		{
			return false;
		}
		E.Verifier(bPret, FString::Printf(TEXT("ARMURERIE_1 : kit du pack posé, %d objets chez le serveur, %d chez l'invité ; %d points de fouille reçus par l'invité"), NS, NC, ObjectifsC));
		if (!LieuS)
		{
			return true;
		}
		A.RepereLot = LieuS->GetPose().Repere;
		for (AHotPointObjectif* O : LieuS->GetObjectifs())
		{
			if (O && O->GetTypeObjectif() == TEXT("RATELIER"))
			{
				A.RatelierS = O;
			}
		}
		E.Verifier(A.RatelierS.IsValid(), TEXT("le râtelier de la fouille existe au serveur"));
		// la coque est celle de la carte (coque d'armurerie de S19, posée par S9 le 13/11 au soir) : l'essai ne pose rien
		return true;
	} };
}

static FHotPointS13Etape S13ArmurerieEntrer()
{
	return { TEXT("le bandit de l'invité entre par la porte de la façade"), [](FHotPointS13Essai& E)
	{
		const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		E.Remettre(E.InviteS.Get());
		E.Arme(E.InviteS.Get(), TEXT("COUTEAU"));
		E.Placer(E.InviteS.Get(), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dehors), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dedans));
		// l'hôte attend dans la boutique, côté entrée (il verra le râtelier se vider)
		E.Placer(E.Hote.Get(), A.RepereLot.TransformPosition(HotPointS13Armurerie::PlaceHote), A.RepereLot.TransformPosition(HotPointS13Armurerie::MurArmes));
		E.T0 = E.Maintenant;
	},
	[](FHotPointS13Essai& E)
	{
		// la ville se charge autour du bandit téléporté (cellules du monde) : 4 s, puis on le repose et il marche
		if (E.Compte == 0)
		{
			if (E.Maintenant - E.T0 < 4.0)
			{
				return false;
			}
			const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
			E.Compte = 1;
			E.Placer(E.InviteS.Get(), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dehors), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dedans));
			E.Placer(E.Hote.Get(), A.RepereLot.TransformPosition(HotPointS13Armurerie::PlaceHote), A.RepereLot.TransformPosition(HotPointS13Armurerie::MurArmes));
			E.DebutEtape = E.Maintenant;
			E.Depuis = 0.0;
			return false;
		}
		// d'abord droit jusqu'au seuil (la porte fait moins d'un mètre), puis dans la boutique
		if (E.Compte == 1)
		{
			if (!HotPointS13Marcher(E, HotPointS13Armurerie::Seuil, 10.0, TEXT("passé la porte de la façade")))
			{
				return false;
			}
			E.Compte = 2;
			E.DebutEtape = E.Maintenant;
			E.Depuis = 0.0;
			return false;
		}
		return HotPointS13Marcher(E, HotPointS13Armurerie::Dedans, 10.0, TEXT("entré dans l'armurerie par la porte"));
	} };
}

static FHotPointS13Etape S13ArmureriePhotos(const TCHAR* Quand)
{
	const FString Moment(Quand);
	return { FString::Printf(TEXT("photos %s le vol (vue du serveur, vue de l'invité)"), Quand), [Moment](FHotPointS13Essai& E)
	{
		FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		const FVector Oeil = A.RepereLot.TransformPosition(HotPointS13Armurerie::OeilMur);
		const FVector Vers = A.RepereLot.TransformPosition(HotPointS13Armurerie::VersMur);
		const FString Prefixe = Moment == TEXT("avant") ? TEXT("1") : TEXT("2");
		A.Photos.Emplace(Prefixe + TEXT("_") + Moment + TEXT("_vu_par_le_serveur"), HotPointS13Armurerie::Photographier(E.S(), Oeil, Vers, A.Appareils));
		A.Photos.Emplace(Prefixe + TEXT("_") + Moment + TEXT("_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), Oeil, Vers, A.Appareils));
		if (Moment == TEXT("avant"))
		{
			const FVector OeilEntree = A.RepereLot.TransformPosition(FVector(880.f, -380.f, 170.f));
			const FVector VersFond = A.RepereLot.TransformPosition(FVector(-600.f, 200.f, 110.f));
			A.Photos.Emplace(TEXT("0_entree_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), OeilEntree, VersFond, A.Appareils));
			const FVector OeilRue = A.RepereLot.TransformPosition(FVector(2200.f, -700.f, 300.f));
			A.Photos.Emplace(TEXT("0_rue_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), OeilRue, A.RepereLot.TransformPosition(FVector(900.f, 0.f, 250.f)), A.Appareils));
		}
	},
	[](FHotPointS13Essai& E)
	{
		if (E.Depuis < 2.5)
		{
			return false;
		}
		HotPointS13ArmurerieEnregistrerPhotos(HotPointS13EtatArmurerie());
		return true;
	} };
}

static FHotPointS13Etape S13ArmurerieVol()
{
	return { TEXT("le bandit de l'invité crochète le râtelier (demande au serveur)"), [](FHotPointS13Essai& E)
	{
		FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		const int32 VusS = HotPointS13ArmurerieInstances(A.CS.Get(), true, TEXT("RATELIER"));
		const int32 VusC = HotPointS13ArmurerieInstances(A.CC.Get(), true, TEXT("RATELIER"));
		E.Verifier(VusS > 0 && VusS == VusC, FString::Printf(TEXT("avant : %d pièces d'armes du mur vues chez le serveur, %d chez l'invité"), VusS, VusC));
		AHotPointObjectif* R = A.RatelierS.Get();
		if (!R)
		{
			return;
		}
		// devant la vitrine, côté allée, regard sur elle
		const FVector Devant = R->GetActorLocation() - R->GetActorForwardVector() * 110.f;
		E.Placer(E.InviteS.Get(), FVector(Devant.X, Devant.Y, A.RepereLot.GetLocation().Z), R->GetActorLocation());
		E.Viser(E.InviteS.Get(), R->GetActorLocation());
		A.ObjetsSacAvant = HotPointS13ObjetsSac(E.InviteS.Get());
		E.T0 = E.Maintenant;
	},
	[](FHotPointS13Essai& E)
	{
		const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		AHotPointObjectif* R = A.RatelierS.Get();
		if (!R)
		{
			E.Verifier(false, TEXT("le râtelier existe"));
			return true;
		}
		if (E.Compte == 0 && E.Maintenant - E.T0 > 0.6)
		{
			E.Compte = 1;
			HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurDebutInteraction"), E.CopieC(R), false, E.TempsServeur());
		}
		const float Duree = R->GetLieu() ? R->GetLieu()->DureeFouille(false) : 10.f;
		// la fouille a-t-elle commencé (le serveur a accepté la demande) ? noté une fois
		if (E.Compte == 1 && R->GetOccupant())
		{
			E.Compte = 2;
			HotPointS13Reseau::Ecrire(FString::Printf(TEXT("râtelier tenu par le bandit (demande acceptée) à %.1f s"), E.Depuis));
		}
		// temps du jeu et temps réel divergent quand la machine rame (à-coups de plusieurs secondes) : marge large
		if (R->GetEtat() == EHotPointEtatObjectif::Plein && E.Depuis < Duree * 4.0 + 20.0)
		{
			return false;
		}
		E.Verifier(R->GetEtat() != EHotPointEtatObjectif::Plein, FString::Printf(TEXT("râtelier fouillé par l'invité (%.1f s de crochetage dans la table ; %s)"), Duree,
			E.Compte >= 2 ? TEXT("demande acceptée") : TEXT("demande JAMAIS acceptée par le serveur")));
		HotPointS13Appeler(E.InviteC.Get(), TEXT("ServeurFinInteraction"));
		HotPointS13Reseau::Ecrire(FString::Printf(TEXT("sac du bandit : %d objet(s) avant, %d après (râtelier sans arme 42 %% des fois, T06a)"), A.ObjetsSacAvant, HotPointS13ObjetsSac(E.InviteS.Get())));
		return true;
	} };
}

static FHotPointS13Etape S13ArmurerieVide()
{
	return { TEXT("les armes du mur ont disparu chez les deux"), nullptr, [](FHotPointS13Essai& E)
	{
		const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		const int32 VusS = HotPointS13ArmurerieInstances(A.CS.Get(), true, TEXT("RATELIER"));
		const int32 VusC = HotPointS13ArmurerieInstances(A.CC.Get(), true, TEXT("RATELIER"));
		// la machine peut ramer (à-coups de plusieurs secondes) : jusqu'à 30 s pour que chaque machine montre l'état reçu
		if ((VusS > 0 || VusC > 0) && E.Depuis < 30.0)
		{
			return false;
		}
		E.Verifier(VusS == 0 && VusC == 0, FString::Printf(TEXT("après : %d pièces d'armes du mur vues chez le serveur, %d chez l'invité (0 attendu)"), VusS, VusC));
		E.Verifier(HotPointS13ArmurerieInstances(A.CC.Get(), true) >= 3, TEXT("le reste de la boutique est toujours là chez l'invité (meubles, objets, vitres)"));
		return true;
	} };
}

static FHotPointS13Etape S13ArmurerieSortir()
{
	return { TEXT("le bandit ressort par la porte"), [](FHotPointS13Essai& E)
	{
		const FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		E.Placer(E.InviteS.Get(), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dedans), A.RepereLot.TransformPosition(HotPointS13Armurerie::Dehors));
	},
	[](FHotPointS13Essai& E)
	{
		if (E.Depuis < 0.5)
		{
			return false;
		}
		if (E.Compte == 0)
		{
			if (!HotPointS13Marcher(E, HotPointS13Armurerie::Seuil, 10.0, TEXT("revenu au seuil")))
			{
				return false;
			}
			E.Compte = 1;
			E.DebutEtape = E.Maintenant;
			E.Depuis = 0.0;
			return false;
		}
		return HotPointS13Marcher(E, HotPointS13Armurerie::Dehors, 10.0, TEXT("ressorti dans la rue par la porte"));
	} };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13ArmurerieTest, "HotPoint.S13.Armurerie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13ArmurerieTest::RunTest(const FString& Parametres)
{
	IFileManager::Get().MakeDirectory(*HotPointS13Armurerie::DossierPhotos(), true);
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13ArmurerieMeublee());
		Etapes.Add(S13ArmurerieEntrer());
		Etapes.Add(S13ArmureriePhotos(TEXT("avant")));
		Etapes.Add(S13ArmurerieVol());
		Etapes.Add(S13ArmurerieVide());
		Etapes.Add(S13ArmureriePhotos(TEXT("apres")));
		Etapes.Add(S13ArmurerieSortir());
	}, HotPointS13Armurerie::Carte);
}

// ============================================================================================================
// La banque de la ville neuve dans la coque du pack ModularBank (13/11) : photos vues par l'invité (preuve à l'écran)
// ============================================================================================================

static FHotPointS13Etape S13BanquePhotos()
{
	return { TEXT("banque dans sa coque : photos vues par l'invité (hall, guichets, salle des coffres, rue)"), [](FHotPointS13Essai& E)
	{
		FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		A = FHotPointS13EtatArmurerie();
		AHotPointLieu* LieuS = E.LieuS(TEXT("BANQUE_1"));
		if (!LieuS)
		{
			E.Verifier(false, TEXT("BANQUE_1 posée au serveur"));
			return;
		}
		A.RepereLot = LieuS->GetPose().Repere;
		// de jour : la banque ouverte, ses employés en place
		for (UWorld* W : { E.S(), E.C() })
		{
			if (UHotPointHorloge* Horloge = UHotPointHorloge::Get(W))
			{
				Horloge->ForcerHeurePourTest(11.f);
			}
		}
		E.Placer(E.InviteS.Get(), A.RepereLot.TransformPosition(FVector(1500.f, -600.f, 0.f)), A.RepereLot.GetLocation());
		E.Placer(E.Hote.Get(), A.RepereLot.TransformPosition(FVector(2600.f, 900.f, 0.f)), A.RepereLot.GetLocation());
		E.T0 = E.Maintenant;
	},
	[](FHotPointS13Essai& E)
	{
		FHotPointS13EtatArmurerie& A = HotPointS13EtatArmurerie();
		// la ville et la banque se chargent autour des joueurs (cellules du monde, pertinence de l'invité)
		if (E.Compte == 0)
		{
			if (E.Maintenant - E.T0 < 12.0)
			{
				return false;
			}
			E.Compte = 1;
			const FTransform& L = A.RepereLot;
			A.Photos.Emplace(TEXT("banque_0_rue_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), L.TransformPosition(FVector(3600.f, -1400.f, 350.f)), L.TransformPosition(FVector(1500.f, 0.f, 400.f)), A.Appareils));
			A.Photos.Emplace(TEXT("banque_1_hall_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), L.TransformPosition(FVector(1650.f, -1200.f, 170.f)), L.TransformPosition(FVector(400.f, 300.f, 120.f)), A.Appareils));
			A.Photos.Emplace(TEXT("banque_2_guichets_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), L.TransformPosition(FVector(1100.f, 0.f, 170.f)), L.TransformPosition(FVector(400.f, 0.f, 110.f)), A.Appareils));
			A.Photos.Emplace(TEXT("banque_3_coffres_vu_par_l_invite"), HotPointS13Armurerie::Photographier(E.C(), L.TransformPosition(FVector(-800.f, 0.f, 170.f)), L.TransformPosition(FVector(-1600.f, 0.f, 110.f)), A.Appareils));
			A.Photos.Emplace(TEXT("banque_4_hall_vu_par_le_serveur"), HotPointS13Armurerie::Photographier(E.S(), L.TransformPosition(FVector(1650.f, -1200.f, 170.f)), L.TransformPosition(FVector(400.f, 300.f, 120.f)), A.Appareils));
			E.T0 = E.Maintenant;
			return false;
		}
		if (E.Maintenant - E.T0 < 3.0)
		{
			return false;
		}
		HotPointS13ArmurerieEnregistrerPhotos(A);
		return true;
	} };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13BanquePhotosTest, "HotPoint.S13.BanquePhotos", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13BanquePhotosTest::RunTest(const FString& Parametres)
{
	IFileManager::Get().MakeDirectory(*HotPointS13Armurerie::DossierPhotos(), true);
	return HotPointS13Demarrer(this, false, [](FHotPointS13Essai& E, TArray<FHotPointS13Etape>& Etapes)
	{
		Etapes.Add(S13BanquePhotos());
	}, HotPointS13Armurerie::Carte);
}


#endif
