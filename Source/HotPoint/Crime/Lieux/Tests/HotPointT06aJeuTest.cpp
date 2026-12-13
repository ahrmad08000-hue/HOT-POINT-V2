// Essais en partie solo de la tâche T06a, lot 2 (fiche TASKS/T06a-lieux-fouille-butin.md, « Plan détaillé du lot 2 », tâches 3 à 5).
// Carte /Game/Maps/L_Quartier_Proto avec le mode de jeu du prototype (remis après, sans enregistrer), temps réel à 60 images par seconde.
//   HotPoint.T06a.Pose      : les lieux de Lieux.csv posés par le serveur, 3 + 3 + 4 points à leurs repères, 6 blocs par lieu gris ;
//                             la navigation entre par l'ouverture jusqu'au fond, jamais à travers un mur ; la carte n'est pas salie
//   HotPoint.T06a.Crocheter : 6 s pile (rien à 5,9 s), 8 s à l'armurerie ; relâcher à 5 s = rien ; aucune alarme ; CAMBRIOLAGE_DISCRET
//                             au premier butin seulement ; un policier : aucun message
//   HotPoint.T06a.Forcer    : 2 s ; alarme et Alarme / CAMBRIOLAGE dès le début ; Maj + E en courant = crochetage
//   HotPoint.T06a.Occupe    : un 2e bandit refusé ; deux demandes dans la même image : une seule ; le premier détruit : point libre
//   HotPoint.T06a.Alarme    : un seul état « alarme » pour 3 forçages ; fin à la durée ; une par visite ; nouvelle visite ; alarme
//                             venue d'ailleurs (muette si la colonne le dit, puis un forçage fait sonner)
//   HotPoint.T06a.Recharge  : la 1re fouille lance la recharge, la 2e non ; vide 1 s avant, plein à la fin ; fouille à cheval : point plein
//   HotPoint.T06a.Reste     : une remise qui refuse les objets : pièces remises, objets restés, point entamé, fini par un 2e bandit
//   HotPoint.T06a.Rappels   : crimes au centre du lieu ; disponible_si (OUVERT fermé : aucun message ; FERME : disponible)
//   HotPoint.T06a.VuPolice  : policier à 10 m face au crocheteur : alarme au temps de repérage ; à 30 m aussi ; dos tourné, derrière un mur : jamais
//   HotPoint.T06a.Planque   : entrer → OnPlanque vrai une fois ; sortir → faux ; un policier : rien ; un joueur détruit dedans → faux
//   HotPoint.T06a.Mesures   : une fouille finie et une coupée : 2 lignes de 16 colonnes, en-tête dans l'ordre de la fiche (E15)
// Les CIBLES viennent des tables et de la fiche ; seules les tolérances sont des constantes ici. Les lieux d'essai sont des copies des
// lignes du quartier, posées ailleurs avec des durées courtes (PoserPourTest), pour ne pas attendre 10 minutes de recharge.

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
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTablesLieux.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "UObject/UnrealType.h"

namespace HotPointT06aJeu
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 45.0;
	/** Une image et demie : la fin d'une action est vue à l'image qui suit */
	static constexpr double ToleranceS = 1.5 / ImagesParSeconde;
	/** Le contrôle de la vue tourne toutes les test_positions_s : la jauge peut finir jusqu'à un contrôle plus tard */
	static constexpr double ToleranceControleS = 0.6;

	static const FName Superette(TEXT("SUPERETTE_QUARTIER"));
	static const FName Maison(TEXT("MAISON_QUARTIER"));
	static const FName Armurerie(TEXT("ARMURERIE_QUARTIER"));
	static const FName Planque1(TEXT("PLANQUE_QUARTIER_1"));
	static const FName Caisse(TEXT("CAISSE"));
	static const FName Coffre(TEXT("COFFRE"));
	static const FName Reserve(TEXT("RESERVE"));
	static const FName ActeCambriolage(TEXT("CAMBRIOLAGE"));
	static const FName ActeDiscret(TEXT("CAMBRIOLAGE_DISCRET"));
	static const FName Pieces(TEXT("PIECES"));

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T06a %s"), *Texte);
	}

	/** Une copie d'une ligne du quartier, posée ailleurs (centre du sol en cm, lacet), modifiée par Changer */
	static bool PoseEssai(FName Nom, const FVector& CentreCm, float LacetDeg, TFunctionRef<void(FHotPointLigneLieu&)> Changer, HotPointLieuxGeometrie::FHotPointLieuPose& PoseOut)
	{
		FHotPointLigneLieu Ligne;
		if (!HotPointTablesLieux::TrouverLieu(Nom, Ligne))
		{
			return false;
		}
		Ligne.x_m = CentreCm.X / 100.f;
		Ligne.y_m = CentreCm.Y / 100.f;
		Ligne.z_m = CentreCm.Z / 100.f;
		Ligne.lacet_deg = LacetDeg;
		Changer(Ligne);
		FString Raison;
		return HotPointLieuxGeometrie::PoserLigne(Nom, Ligne, PoseOut, Raison);
	}
}

/** Appelle une demande serveur du personnage (ServeurDebutInteraction / ServeurFinInteraction) par son nom, comme la touche E :
 *  au serveur elle s'exécute tout de suite, chez un invité elle part par le réseau (les fonctions sont protégées) */
static void HotPointT06aJeuAppeler(AHotPointPersonnage* Pion, const TCHAR* Fonction, AActor* Cible = nullptr, bool bForcer = false, double Temps = 0.0)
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

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06aTempsReel);
bool FHotPointT06aTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointT06aJeu::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT06aTempsLibre);
bool FHotPointT06aTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

/** Remet le mode de jeu de la carte et vérifie qu'elle n'a pas été salie par la partie (E1 : rien n'est enregistré dans la carte) */
DEFINE_LATENT_AUTOMATION_COMMAND_FOUR_PARAMETER(FHotPointT06aRemettreCarte, FAutomationTestBase*, Test, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant, bool, bSalieAvant);
bool FHotPointT06aRemettreCarte::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
		const bool bSalie = Reglages->GetOutermost()->IsDirty();
		Test->TestFalse(TEXT("La carte de l'éditeur n'est pas salie par les lieux posés"), bSalie && !bSalieAvant);
	}
	return true;
}

// ============================================================================================================
// Le banc : l'état d'un essai, ses étapes, la commande qui les déroule
// ============================================================================================================

class FHotPointT06aEssai
{
public:
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	FHotPointLigneJoueur Ligne;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;

	// ce que le serveur a diffusé pendant l'essai
	TArray<FHotPointCrime> Crimes;
	TArray<TPair<TWeakObjectPtr<AActor>, bool>> Planques;

	// l'étape en cours
	TWeakObjectPtr<AHotPointLieu> Lieu;
	TWeakObjectPtr<AHotPointObjectif> Obj;
	TWeakObjectPtr<AHotPointObjectif> Obj2;
	TWeakObjectPtr<AHotPointPersonnage> Autre;
	TWeakObjectPtr<AHotPointPersonnage> Policier;
	double T0 = -1.0;
	double TFin = -1.0;
	double Repere = -1.0;
	int32 CrimesAvant = 0;
	int32 PlanquesAvant = 0;
	int32 Compte = 0;
	bool bVu = false;
	TArray<TArray<FHotPointObjetTire>> Remis;

	AHotPointPersonnage* P() const { return Perso.Get(); }
	UHotPointLieux* Lieux() const { return UHotPointLieux::Get(Monde); }

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointT06aJeu::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	/** Le premier lieu posé de ce nom (les lieux de la carte, avant les copies d'essai) */
	AHotPointLieu* LieuNomme(FName Nom) const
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

	static AHotPointObjectif* PointDe(const AHotPointLieu* L, FName Type, int32 Rang = 0)
	{
		if (L)
		{
			for (AHotPointObjectif* Candidat : L->GetObjectifs())
			{
				if (Candidat && Candidat->GetTypeObjectif() == Type && Rang-- == 0)
				{
					return Candidat;
				}
			}
		}
		return nullptr;
	}

	/** Le dernier lieu posé (le lieu d'essai de l'étape), nul s'il n'y en a pas */
	AHotPointLieu* DernierLieu() const
	{
		const UHotPointLieux* L = Lieux();
		return (L && L->GetLieux().Num() > 0) ? L->GetLieux().Last().Get() : nullptr;
	}

	/** Pose un lieu d'essai (copie d'une ligne du quartier) avec des durées et des réglages courts */
	AHotPointLieu* PoserCopie(FName Nom, const FVector& CentreCm, float LacetDeg, TFunctionRef<void(FHotPointLigneLieu&)> Changer, float AlarmeS)
	{
		HotPointLieuxGeometrie::FHotPointLieuPose Pose;
		UHotPointLieux* L = Lieux();
		if (!L || !HotPointT06aJeu::PoseEssai(Nom, CentreCm, LacetDeg, Changer, Pose))
		{
			Test->AddError(FString::Printf(TEXT("Lieu d'essai %s non posé"), *Nom.ToString()));
			return nullptr;
		}
		AHotPointLieu* Nouveau = L->PoserPourTest(Pose);
		if (Nouveau)
		{
			FHotPointLigneFouille Reglages;
			HotPointTablesLieux::TrouverReglages(Reglages);
			Reglages.alarme_duree_s = AlarmeS;
			Nouveau->SetReglagesPourTest(Reglages);
		}
		return Nouveau;
	}

	/** Pose un personnage sans joueur, avec son état de joueur (camp) */
	AHotPointPersonnage* Poser(const FVector& Position, float LacetDeg, EHotPointEquipe Equipe)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointPersonnage* Nouveau = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(),
			FTransform(FRotator(0.f, LacetDeg, 0.f), Position + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f)), Param);
		if (Nouveau)
		{
			AHotPointEtatJoueur* NouvelEtat = Monde->SpawnActor<AHotPointEtatJoueur>();
			Nouveau->SetPlayerState(NouvelEtat);
			NouvelEtat->ServeurDefinirEquipe(Equipe);
		}
		return Nouveau;
	}

	void Camp(AHotPointPersonnage* Pion, EHotPointEquipe Equipe) const
	{
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Pion))
		{
			E->ServeurDefinirEquipe(Equipe);
			// pas de chaleur entre deux étapes : aucune police IA ne vient déranger le banc
			E->ServeurDefinirChaleur(0.f);
			E->ServeurDefinirRecherche(false);
		}
	}

	/** Met un pion à une position au sol (cm), tourné vers un point */
	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, const FVector& Regarde) const
	{
		if (!Pion)
		{
			return;
		}
		const FRotator Lacet(0.f, (Regarde - SolCm).GetSafeNormal2D().Rotation().Yaw, 0.f);
		Pion->CesserEntreesTest();
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f), Lacet, false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		if (AController* Controleur = Pion->GetController())
		{
			Controleur->SetControlRotation(Lacet);
		}
	}

	/** Devant un point, à DistanceCm de son centre, du côté du milieu du lieu (là où l'on peut se tenir), décalé de CoteCm */
	void Devant(AHotPointPersonnage* Pion, const AHotPointObjectif* Point, float DistanceCm = 110.f, float CoteCm = 0.f) const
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
		const FVector Cote = FVector::CrossProduct(FVector::UpVector, Vers);
		Placer(Pion, Sol + Vers * DistanceCm + Cote * CoteCm, Sol);
	}

	/** Un point du lieu en coordonnées du lieu (m) → monde (cm), au sol */
	static FVector DansLieu(const AHotPointLieu* L, float XM, float YM)
	{
		return L ? L->GetPose().Repere.TransformPosition(FVector(XM * 100.f, YM * 100.f, 2.f)) : FVector::ZeroVector;
	}

	int32 NombreCrimes(EHotPointTypeCrime Type, const AActor* Auteur = nullptr, int32 Depuis_ = 0) const
	{
		int32 N = 0;
		for (int32 I = Depuis_; I < Crimes.Num(); ++I)
		{
			if (Crimes[I].Type == Type && (!Auteur || Crimes[I].Auteur == Auteur))
			{
				++N;
			}
		}
		return N;
	}

	const FHotPointCrime* DernierCrime(EHotPointTypeCrime Type) const
	{
		for (int32 I = Crimes.Num() - 1; I >= 0; --I)
		{
			if (Crimes[I].Type == Type)
			{
				return &Crimes[I];
			}
		}
		return nullptr;
	}

	/** Demande serveur d'une fouille (comme la touche E : la demande du personnage, vérifiée par lui) */
	void Demander(AHotPointPersonnage* Pion, AHotPointObjectif* Point, bool bForcer) const
	{
		if (Pion && Point)
		{
			HotPointT06aJeuAppeler(Pion, TEXT("ServeurDebutInteraction"), Point, bForcer, Monde->GetTimeSeconds());
		}
	}

	void Relacher(AHotPointPersonnage* Pion) const
	{
		if (Pion)
		{
			HotPointT06aJeuAppeler(Pion, TEXT("ServeurFinInteraction"));
		}
	}

	void DebutEtapeCommune()
	{
		Lieu.Reset();
		Obj.Reset();
		Obj2.Reset();
		T0 = -1.0;
		TFin = -1.0;
		Repere = -1.0;
		CrimesAvant = Crimes.Num();
		PlanquesAvant = Planques.Num();
		Compte = 0;
		bVu = false;
	}
};

struct FHotPointT06aEtape
{
	FString Nom;
	TFunction<void(FHotPointT06aEssai&)> Debut;
	TFunction<bool(FHotPointT06aEssai&)> Boucle;
};

class FHotPointT06aCommande : public IAutomationLatentCommand
{
public:
	FHotPointT06aCommande(FAutomationTestBase* InTest, TFunction<void(FHotPointT06aEssai&, TArray<FHotPointT06aEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
	}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			if (FPlatformTime::Seconds() - DebutReel > 120.0)
			{
				Essai.Test->AddError(TEXT("Aucune partie lancée"));
				return true;
			}
			return false;
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		APlayerController* Controleur = Monde->GetFirstPlayerController();
		Essai.Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;

		if (!bPrepare)
		{
			if (!Essai.P())
			{
				if (FPlatformTime::Seconds() - DebutReel > 120.0)
				{
					Essai.Test->AddError(TEXT("Le joueur n'est pas apparu à pied (mode de jeu, contrôleur ?)"));
					return true;
				}
				return false;
			}
			if (++ImagesAttente < 30)
			{
				return false;
			}
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Essai.Ligne) || !Essai.Lieux())
			{
				Essai.Test->AddError(TEXT("Ligne JOUEUR introuvable ou sous-système des lieux absent"));
				return true;
			}
			Essai.Camp(Essai.P(), EHotPointEquipe::Bandit);
			// aucun policier IA pendant le banc (le cambriolage rend recherché) ; les mesures du banc à part de Saved/Mesures
			if (UHotPointPolice* Central = UHotPointPolice::Get(Monde))
			{
				Central->DefinirPlacesPourTest(0);
			}
			Essai.Lieux()->SetCheminMesuresPourTest(FPaths::ProjectSavedDir() / TEXT("Claude/T06a/fouilles_banc.csv"));
			Abonner(Monde);
			Construire(Essai, Etapes);
		}

		if (Index >= Etapes.Num())
		{
			return true;
		}
		FHotPointT06aEtape& Etape = Etapes[Index];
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
		if (Essai.Depuis > HotPointT06aJeu::DureeMaxEtapeS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue (> %.0f s)"), *Etape.Nom, HotPointT06aJeu::DureeMaxEtapeS));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			HotPointT06aJeu::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Essai.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointT06aCommande() override
	{
		if (UHotPointEvenements* Canal = Canal_.Get())
		{
			Canal->OnCrime.Remove(HCrime);
			Canal->OnPlanque.Remove(HPlanque);
		}
	}

private:
	void Abonner(UWorld* Monde)
	{
		FHotPointT06aEssai* Cible = &Essai;
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(Monde))
		{
			Canal_ = Canal;
			HCrime = Canal->OnCrime.AddLambda([Cible](const FHotPointCrime& Crime) { Cible->Crimes.Add(Crime); });
			HPlanque = Canal->OnPlanque.AddLambda([Cible](AActor* Joueur, bool bDedans) { Cible->Planques.Emplace(Joueur, bDedans); });
		}
	}

	TWeakObjectPtr<UHotPointEvenements> Canal_;
	FDelegateHandle HCrime;
	FDelegateHandle HPlanque;
	FHotPointT06aEssai Essai;
	TFunction<void(FHotPointT06aEssai&, TArray<FHotPointT06aEtape>&)> Construire;
	TArray<FHotPointT06aEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointT06aLancer(FAutomationTestBase* Test, TFunction<void(FHotPointT06aEssai&, TArray<FHotPointT06aEtape>&)> Construire)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), HotPointT06aJeu::Carte), FEditorFileUtils::LoadMap(HotPointT06aJeu::Carte, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const bool bSalieAvant = ReglagesCarte->GetOutermost()->IsDirty();
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_Standalone);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(1);
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aCommande(Test, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT06aRemettreCarte(Test, ReglagesCarte, ModeAvant, bSalieAvant));
	return true;
}

// Une fouille menée jusqu'au bout : l'étape attend que l'état du point change, et note l'instant
static bool HotPointT06aAttendreFin(FHotPointT06aEssai& E, double MaxS)
{
	const AHotPointObjectif* Point = E.Obj.Get();
	if (!Point)
	{
		E.Test->AddError(TEXT("Point de fouille perdu"));
		return true;
	}
	if (E.TFin < 0.0 && Point->GetOccupant() == nullptr)
	{
		E.TFin = E.Maintenant;
		return true;
	}
	if (E.Depuis > MaxS)
	{
		E.Test->AddError(FString::Printf(TEXT("La fouille de %s n'a pas fini en %.0f s"), *Point->GetTypeObjectif().ToString(), MaxS));
		return true;
	}
	return false;
}

// ============================================================================================================
// HotPoint.T06a.Pose (tâche 3 : E1, E10, E13)
// ============================================================================================================

static void HotPointT06aConstruirePose(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	Etapes.Add({TEXT("lieux, points et murs"), nullptr, [](FHotPointT06aEssai& E)
	{
		const TArray<HotPointLieuxGeometrie::FHotPointLieuPose> Attendus = HotPointLieuxGeometrie::LieuxDeLaCarte(E.Monde->GetMapName());
		const TArray<TObjectPtr<AHotPointLieu>>& Poses = E.Lieux()->GetLieux();
		E.Verifier(Attendus.Num() >= 6 && Poses.Num() == Attendus.Num(), FString::Printf(TEXT("%d lieux posés pour %d lignes de la carte (au moins 6)"), Poses.Num(), Attendus.Num()));

		int32 Actuels = 0;
		for (TActorIterator<AHotPointLieu> It(E.Monde); It; ++It)
		{
			++Actuels;
		}
		E.Verifier(Actuels == Poses.Num(), TEXT("aucun lieu en double (pose une seule fois)"));

		for (const AHotPointLieu* L : Poses)
		{
			if (!L)
			{
				continue;
			}
			const FString Nom = L->GetNomLieu().ToString();
			const TArray<FName> Types = HotPointTablesLieux::Objectifs(L->GetPose().Ligne);
			E.Verifier(L->GetObjectifs().Num() == Types.Num(), FString::Printf(TEXT("%s : %d points pour %d objectifs du type"), *Nom, L->GetObjectifs().Num(), Types.Num()));
			E.Verifier(L->GetNombreMurs() == (Types.Num() > 0 ? 6 : 0), FString::Printf(TEXT("%s : %d blocs (sol, fond, 2 côtés, 2 morceaux de façade)"), *Nom, L->GetNombreMurs()));

			const TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(L->GetNomLieu());
			for (const AHotPointObjectif* Point : L->GetObjectifs())
			{
				double Meilleure = TNumericLimits<double>::Max();
				for (const HotPointLieuxGeometrie::FHotPointRepere& R : Reperes)
				{
					if (HotPointLieuxGeometrie::TypeDuRepere(R.Nom) == Point->GetTypeObjectif())
					{
						Meilleure = FMath::Min(Meilleure, FVector::Dist2D(L->GetPose().Repere.TransformPosition(R.PositionCm), Point->GetActorLocation()));
					}
				}
				E.Verifier(Types.Contains(Point->GetTypeObjectif()) && Meilleure < 2.0,
					FString::Printf(TEXT("%s : point %s à son repère (%.1f cm)"), *Nom, *Point->GetTypeObjectif().ToString(), Meilleure));
				E.Verifier(Point->HasAuthority() && Point->GetEtat() == EHotPointEtatObjectif::Plein && Point->GetLieu() == L, TEXT("point plein, du serveur, rattaché à son lieu"));
			}
		}
		// chaque boîte de point tient dans le lieu, entre ses murs (repère mal tourné : la boîte entre dans le mur)
		FHotPointLigneFouille Reglages;
		HotPointTablesLieux::TrouverReglages(Reglages);
		const FVector DemiBoite(Reglages.objectif_longueur_m * 50.f, Reglages.objectif_largeur_m * 50.f, 0.f);
		for (const AHotPointLieu* L : Poses)
		{
			if (!L || L->GetNombreMurs() == 0)
			{
				continue;
			}
			const float LibreX = L->GetPose().TailleCm.X * 0.5f - Reglages.mur_epaisseur_m * 100.f + 1.f;
			const float LibreY = L->GetPose().TailleCm.Y * 0.5f - Reglages.mur_epaisseur_m * 100.f + 1.f;
			for (const AHotPointObjectif* Point : L->GetObjectifs())
			{
				bool bDedans = true;
				for (const float SX : {-1.f, 1.f})
				{
					for (const float SY : {-1.f, 1.f})
					{
						const FVector Coin = Point->GetActorTransform().TransformPosition(FVector(SX * DemiBoite.X, SY * DemiBoite.Y, 0.f));
						const FVector Local = L->GetPose().Repere.InverseTransformPosition(Coin);
						bDedans &= FMath::Abs(Local.X) <= LibreX && FMath::Abs(Local.Y) <= LibreY;
					}
				}
				E.Verifier(bDedans, FString::Printf(TEXT("%s : la boîte du point %s tient entre les murs"), *L->GetNomLieu().ToString(), *Point->GetTypeObjectif().ToString()));
			}
		}
		const auto Compter = [&E](FName Nom) { const AHotPointLieu* L = E.LieuNomme(Nom); return L ? L->GetObjectifs().Num() : -1; };
		E.Verifier(Compter(HotPointT06aJeu::Superette) == 3 && Compter(HotPointT06aJeu::Maison) == 3 && Compter(HotPointT06aJeu::Armurerie) == 4, TEXT("3 + 3 + 4 points (supérette, maison, armurerie)"));
		return true;
	}});

	Etapes.Add({TEXT("navigation par l'ouverture"), nullptr, [](FHotPointT06aEssai& E)
	{
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(E.Monde);
		if (!Navigation)
		{
			E.Test->AddError(TEXT("Pas de navigation dans la partie"));
			return true;
		}
		if (Navigation->IsNavigationBuildInProgress() || E.Depuis < 1.0)
		{
			return false;
		}
		for (const AHotPointLieu* L : E.Lieux()->GetLieux())
		{
			if (!L || L->GetObjectifs().IsEmpty())
			{
				continue;
			}
			const float DemiLongueurM = L->GetPose().TailleCm.X / 200.f;
			const float DemiLargeurM = L->GetPose().TailleCm.Y / 200.f;
			// le fond : à 0,8 m du mur du fond, à la place la plus éloignée des points (le maillage s'écarte des boîtes)
			float MeilleurY = 0.f;
			float MeilleurEcart = -1.f;
			for (const float Y : {0.f, DemiLargeurM * 0.4f, -DemiLargeurM * 0.4f, DemiLargeurM * 0.2f, -DemiLargeurM * 0.2f})
			{
				const FVector Candidat = FHotPointT06aEssai::DansLieu(L, -DemiLongueurM + 0.8f, Y);
				float Ecart = TNumericLimits<float>::Max();
				for (const AHotPointObjectif* Point : L->GetObjectifs())
				{
					Ecart = FMath::Min(Ecart, static_cast<float>(FVector::Dist2D(Candidat, Point->GetActorLocation())));
				}
				if (Ecart > MeilleurEcart)
				{
					MeilleurEcart = Ecart;
					MeilleurY = Y;
				}
			}
			const FVector Fond = FHotPointT06aEssai::DansLieu(L, -DemiLongueurM + 0.8f, MeilleurY) + FVector(0.f, 0.f, 50.f);
			const FVector Rue = FHotPointT06aEssai::DansLieu(L, DemiLongueurM + 4.f, 0.f) + FVector(0.f, 0.f, 50.f);
			const FVector Derriere = FHotPointT06aEssai::DansLieu(L, -DemiLongueurM - 3.f, MeilleurY) + FVector(0.f, 0.f, 50.f);
			const FString Nom = L->GetNomLieu().ToString();

			const UNavigationPath* Entree = UNavigationSystemV1::FindPathToLocationSynchronously(E.Monde, Rue, Fond);
			E.Verifier(Entree && Entree->IsValid() && !Entree->IsPartial(), FString::Printf(TEXT("%s : un chemin de la rue jusqu'au fond"), *Nom));
			const UNavigationPath* Mur = UNavigationSystemV1::FindPathToLocationSynchronously(E.Monde, Derriere, Fond);
			const double Longueur = (Mur && Mur->IsValid()) ? Mur->GetPathLength() : 0.0;
			// à travers le mur : environ 4 m ; par l'ouverture : au moins la longueur du lieu
			E.Verifier(!Mur || !Mur->IsValid() || Mur->IsPartial() || Longueur >= L->GetPose().TailleCm.X,
				FString::Printf(TEXT("%s : de derrière, aucun chemin à travers le mur (%.1f m)"), *Nom, Longueur / 100.0));
		}
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aPoseTest, "HotPoint.T06a.Pose", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aPoseTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruirePose);
}

// ============================================================================================================
// HotPoint.T06a.Crocheter (E3, E7 serveur, E8)
// ============================================================================================================

/** Une étape : crocheter un point d'un lieu de la carte jusqu'au bout ; vérifie la durée et ce qui ne doit pas arriver avant */
static FHotPointT06aEtape HotPointT06aCrochetage(const FString& Nom, FName NomLieu, FName Type, TFunction<void(FHotPointT06aEssai&)> Apres)
{
	return {Nom,
		[NomLieu, Type](FHotPointT06aEssai& E)
		{
			E.Lieu = E.LieuNomme(NomLieu);
			E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Type);
			E.Devant(E.P(), E.Obj.Get());
			E.Demander(E.P(), E.Obj.Get(), false);
			E.T0 = E.Maintenant;
			E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == E.P() && !E.Obj->EstForceEnCours(), FString::Printf(TEXT("%s/%s tenu par le bandit, crocheté"), *NomLieu.ToString(), *Type.ToString()));
		},
		[Apres](FHotPointT06aEssai& E)
		{
			const float Duree = E.Lieu.IsValid() ? E.Lieu->DureeFouille(false) : 0.f;
			if (E.Obj.IsValid() && !E.bVu && E.Depuis >= Duree - 0.1)
			{
				E.bVu = true;
				E.Verifier(E.Obj->GetEtat() == EHotPointEtatObjectif::Plein && E.Obj->GetOccupant() == E.P(), FString::Printf(TEXT("rien à %.1f s"), Duree - 0.1));
			}
			if (!HotPointT06aAttendreFin(E, Duree + 3.0))
			{
				return false;
			}
			const double Mesure = E.TFin - E.T0;
			E.Verifier(Mesure >= Duree - HotPointT06aJeu::ToleranceS && Mesure <= Duree + HotPointT06aJeu::ToleranceS * 2.0,
				FString::Printf(TEXT("fini en %.3f s (table : %.1f s)"), Mesure, Duree));
			E.Verifier(E.Obj.IsValid() && E.Obj->GetEtat() != EHotPointEtatObjectif::Plein, TEXT("le point n'est plus plein"));
			E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme, nullptr, E.CrimesAvant) == 0 && E.Lieu.IsValid() && !E.Lieu->AlarmeSonne(), TEXT("aucune alarme en crochetant (petit lieu)"));
			Apres(E);
			return true;
		}};
}

static void HotPointT06aConstruireCrocheter(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	Etapes.Add({TEXT("message et durée annoncée"), [](FHotPointT06aEssai& E)
	{
		AHotPointObjectif* Point = FHotPointT06aEssai::PointDe(E.LieuNomme(Superette), Caisse);
		E.Devant(E.P(), Point);
		const FHotPointInfoInteraction Info = Point ? Point->DonnerInfoInteraction(E.P()) : FHotPointInfoInteraction();
		const FString Texte = Info.Message.ToString();
		E.Verifier(Info.bDisponible && Texte.Contains(TEXT("E — Crocheter (6 s)")) && Texte.Contains(TEXT("Maj + E — Forcer (2 s, alarme)")),
			FString::Printf(TEXT("message « %s »"), *Texte.Replace(TEXT("\n"), TEXT(" / "))));
		E.Verifier(FMath::IsNearlyEqual(Info.DureeMaintienS, 6.f), FString::Printf(TEXT("durée annoncée %.1f s"), Info.DureeMaintienS));
	}, nullptr});

	Etapes.Add(HotPointT06aCrochetage(TEXT("crocheter la caisse (6 s)"), Superette, Caisse, [](FHotPointT06aEssai& E)
	{
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::ButinPorte, E.P(), E.CrimesAvant) == 1 && Crime && Crime->Acte == ActeDiscret,
			TEXT("premier butin : crime ButinPorte avec CAMBRIOLAGE_DISCRET"));
		E.Verifier(Crime && Crime->ValeurButin >= 40.f && Crime->ValeurButin <= 120.f, FString::Printf(TEXT("pièces de la caisse : %.0f (40 à 120)"), Crime ? Crime->ValeurButin : -1.f));
		E.Verifier(E.Lieu.IsValid() && E.Lieu->EstEnVisite(), TEXT("la fouille finie ouvre la visite"));
	}));

	Etapes.Add(HotPointT06aCrochetage(TEXT("crocheter le coffre : chaleur de fouille déjà reçue"), Superette, Coffre, [](FHotPointT06aEssai& E)
	{
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::ButinPorte, E.P(), E.CrimesAvant) == 1 && Crime && Crime->Acte.IsNone(), TEXT("deuxième butin : sans acte de fouille"));
	}));

	Etapes.Add(HotPointT06aCrochetage(TEXT("armurerie : 8 s"), Armurerie, Caisse, [](FHotPointT06aEssai&) {}));

	Etapes.Add({TEXT("relâcher à 5 s"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.LieuNomme(Armurerie);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (E.Depuis < 5.0)
		{
			return false;
		}
		if (E.Compte++ == 0)
		{
			E.Relacher(E.P());
			return false;
		}
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == nullptr && E.Obj->GetEtat() == EHotPointEtatObjectif::Plein, TEXT("relâché : point libre et plein"));
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::ButinPorte, nullptr, E.CrimesAvant) == 0, TEXT("relâché : aucun butin"));
		return true;
	}});

	Etapes.Add({TEXT("un policier ne fouille pas"), [](FHotPointT06aEssai& E)
	{
		E.Camp(E.P(), EHotPointEquipe::Police);
		AHotPointObjectif* Point = FHotPointT06aEssai::PointDe(E.LieuNomme(Armurerie), Coffre);
		E.Devant(E.P(), Point);
		const FHotPointInfoInteraction Info = Point ? Point->DonnerInfoInteraction(E.P()) : FHotPointInfoInteraction();
		E.Verifier(Point && !Info.bDisponible && Info.Message.IsEmpty(), TEXT("policier : aucun message"));
		E.Demander(E.P(), Point, false);
		E.Verifier(Point && Point->GetOccupant() == nullptr, TEXT("policier : la demande ne fait rien"));
		E.Camp(E.P(), EHotPointEquipe::Bandit);
	}, nullptr});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aCrocheterTest, "HotPoint.T06a.Crocheter", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aCrocheterTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireCrocheter);
}

// ============================================================================================================
// HotPoint.T06a.Forcer (E4, E5)
// ============================================================================================================

static void HotPointT06aConstruireForcer(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	Etapes.Add({TEXT("forcer le coffre de la maison (2 s)"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.LieuNomme(Maison);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), true);
		E.T0 = E.Maintenant;
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == E.P() && E.Obj->EstForceEnCours(), TEXT("point tenu, forcé"));
		E.Verifier(E.Lieu.IsValid() && E.Lieu->AlarmeSonne() && !E.Lieu->EstAlarmeMuette(), TEXT("l'alarme sonne dès le début"));
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::Alarme);
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme, E.P(), E.CrimesAvant) == 1 && Crime && Crime->Acte == ActeCambriolage, TEXT("crime Alarme / CAMBRIOLAGE dès le début"));
		E.Verifier(Crime && E.Lieu.IsValid() && FVector::Dist(Crime->Lieu, E.Lieu->GetPose().Repere.GetLocation()) < 1.0, TEXT("le crime est au centre du lieu"));
	}, [](FHotPointT06aEssai& E)
	{
		if (!HotPointT06aAttendreFin(E, 6.0))
		{
			return false;
		}
		const float Duree = E.Lieu.IsValid() ? E.Lieu->DureeFouille(true) : 0.f;
		const double Mesure = E.TFin - E.T0;
		E.Verifier(FMath::IsNearlyEqual(Duree, 2.f) && Mesure >= Duree - ToleranceS && Mesure <= Duree + ToleranceS * 2.0, FString::Printf(TEXT("forcé en %.3f s (table : %.1f s)"), Mesure, Duree));
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(Crime && Crime->Acte.IsNone(), TEXT("butin d'un forçage : sans 2e acte (CAMBRIOLAGE déjà reçu)"));
		return true;
	}});

	Etapes.Add({TEXT("Maj + E en courant : crochetage"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.LieuNomme(Maison);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Devant(E.P(), E.Obj.Get());
		// plus vite que la marche au moment de la demande (Joueur.csv : vitesse_marche), puis immobile
		E.P()->GetCharacterMovement()->Velocity = FVector(E.Ligne.vitesse_course_cm_s, 0.f, 0.f);
		const int32 AlarmesAvant = E.NombreCrimes(EHotPointTypeCrime::Alarme);
		E.Demander(E.P(), E.Obj.Get(), true);
		E.P()->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == E.P() && !E.Obj->EstForceEnCours() && FMath::IsNearlyEqual(E.Obj->GetDureeMaintienS(), E.Lieu->DureeFouille(false)),
			TEXT("en courant, Maj + E crochète (durée de crochetage)"));
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme) == AlarmesAvant, TEXT("en courant : aucun crime d'alarme"));
		E.Relacher(E.P());
	}, nullptr});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aForcerTest, "HotPoint.T06a.Forcer", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aForcerTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireForcer);
}

// ============================================================================================================
// HotPoint.T06a.Occupe (E7, Q3 ; Review Focus 1 et 2)
// ============================================================================================================

static void HotPointT06aConstruireOccupe(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	Etapes.Add({TEXT("un 2e bandit refusé"), [](FHotPointT06aEssai& E)
	{
		E.Obj = FHotPointT06aEssai::PointDe(E.LieuNomme(Superette), Reserve);
		E.Devant(E.P(), E.Obj.Get(), 110.f, -50.f);
		E.Autre = E.Poser(FVector::ZeroVector, 0.f, EHotPointEquipe::Bandit);
		E.Devant(E.Autre.Get(), E.Obj.Get(), 110.f, 50.f);
		E.Demander(E.P(), E.Obj.Get(), false);
		E.Demander(E.Autre.Get(), E.Obj.Get(), false);
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == E.P() && E.Autre.IsValid() && E.Autre->GetCibleMaintenue() == nullptr, TEXT("le premier tient le point, le 2e est refusé"));
		E.Verifier(E.Obj.IsValid() && !E.Obj->DonnerInfoInteraction(E.Autre.Get()).bDisponible, TEXT("le 2e ne voit aucun message"));
		E.Relacher(E.P());
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == nullptr, TEXT("relâché : point libre"));
	}, nullptr});

	Etapes.Add({TEXT("deux demandes dans la même image, puis le premier disparaît"), [](FHotPointT06aEssai& E)
	{
		E.Obj = FHotPointT06aEssai::PointDe(E.LieuNomme(Superette), Coffre);
		E.Devant(E.P(), E.Obj.Get(), 110.f, -50.f);
		E.Devant(E.Autre.Get(), E.Obj.Get(), 110.f, 50.f);
		E.Demander(E.Autre.Get(), E.Obj.Get(), false);
		E.Demander(E.P(), E.Obj.Get(), false);
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == E.Autre.Get() && E.P()->GetCibleMaintenue() == nullptr, TEXT("une seule demande acceptée"));
		if (E.Autre.IsValid())
		{
			E.Autre->Destroy();
		}
	}, [](FHotPointT06aEssai& E)
	{
		if (E.Compte++ < 2)
		{
			return false;
		}
		E.Verifier(E.Obj.IsValid() && E.Obj->GetOccupant() == nullptr && E.Obj->GetEtat() == EHotPointEtatObjectif::Plein, TEXT("bandit disparu : point libre et plein"));
		E.Verifier(E.Obj.IsValid() && E.Obj->DonnerInfoInteraction(E.P()).bDisponible, TEXT("un autre peut le prendre"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aOccupeTest, "HotPoint.T06a.Occupe", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aOccupeTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireOccupe);
}

// ============================================================================================================
// HotPoint.T06a.Alarme (E5, E9) — lieux d'essai : alarme de 3 s, recharge de 8 s
// ============================================================================================================

static void HotPointT06aConstruireAlarme(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	static constexpr float AlarmeS = 3.f;

	Etapes.Add({TEXT("trois forçages, un seul état d'alarme"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(Superette, FVector(15000.f, -5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.restock_s = 8.f; L.fouille_rapide_s = 4.f; }, AlarmeS);
		E.Autre = E.Poser(FVector::ZeroVector, 0.f, EHotPointEquipe::Bandit);
		AHotPointObjectif* PCaisse = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		AHotPointObjectif* PCoffre = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		AHotPointObjectif* PReserve = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Devant(E.P(), PCaisse);
		E.Demander(E.P(), PCaisse, true);
		E.Relacher(E.P());
		const double Debut = E.Lieu.IsValid() ? E.Lieu->GetAlarmeDepuisS() : -1.0;
		E.Verifier(E.Lieu.IsValid() && E.Lieu->AlarmeSonne() && E.Lieu->EstEnVisite(), TEXT("un forçage relâché tout de suite : l'alarme sonne et la recharge part"));
		E.Devant(E.Autre.Get(), PCoffre);
		E.Demander(E.Autre.Get(), PCoffre, true);
		E.Relacher(E.Autre.Get());
		E.Devant(E.P(), PReserve);
		E.Demander(E.P(), PReserve, true);
		E.Relacher(E.P());
		E.Verifier(E.Lieu.IsValid() && E.Lieu->GetAlarmeDepuisS() == Debut, TEXT("3 forçages : la même alarme"));
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme, E.P(), E.CrimesAvant) == 1 && E.NombreCrimes(EHotPointTypeCrime::Alarme, E.Autre.Get(), E.CrimesAvant) == 1,
			TEXT("un crime d'alarme par bandit (2), pas par forçage (3)"));
		E.Repere = Debut;
	}, [](FHotPointT06aEssai& E)
	{
		if (E.Lieu.IsValid() && E.Lieu->AlarmeSonne())
		{
			return false;
		}
		const AGameStateBase* Etat = E.Monde->GetGameState();
		const double Duree = (Etat ? Etat->GetServerWorldTimeSeconds() : E.Maintenant) - E.Repere;
		E.Verifier(Duree >= AlarmeS - ToleranceS && Duree <= AlarmeS + ToleranceS * 2.0, FString::Printf(TEXT("l'alarme s'arrête à %.2f s (réglage : %.0f s)"), Duree, AlarmeS));
		// une par visite : un nouveau forçage dans la même visite ne fait pas resonner
		AHotPointObjectif* PCaisse = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		E.Devant(E.P(), PCaisse);
		E.Demander(E.P(), PCaisse, true);
		E.Relacher(E.P());
		E.Verifier(E.Lieu.IsValid() && !E.Lieu->AlarmeSonne(), TEXT("une alarme par visite"));
		return true;
	}});

	Etapes.Add({TEXT("nouvelle visite, alarme venue d'ailleurs"), nullptr, [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.DernierLieu();
		if (!E.Lieu.IsValid() || E.Lieu->EstEnVisite())
		{
			return !E.Lieu.IsValid();
		}
		E.Verifier(E.Lieu.IsValid() && !E.Lieu->AlarmeSonne(), TEXT("fin de la recharge : nouvelle visite"));
		// un crime d'alarme d'un autre module, sans acte (bouton du gérant après un braquage) : le lieu sonne, rien n'est noté
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Alarme;
		Crime.Auteur = E.P();
		Crime.Lieu = E.Lieu->GetPose().Repere.GetLocation() + FVector(0.f, 0.f, 50.f);
		UHotPointEvenements::Get(E.Monde)->DiffuserCrime(Crime);
		E.Verifier(E.Lieu->AlarmeSonne() && !E.Lieu->EstAlarmeMuette() && E.Lieu->EstEnVisite(), TEXT("alarme venue d'ailleurs : elle sonne et ouvre la visite"));
		const int32 Avant = E.NombreCrimes(EHotPointTypeCrime::Alarme, E.P());
		AHotPointObjectif* PCoffre = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		E.Devant(E.P(), PCoffre);
		E.Demander(E.P(), PCoffre, true);
		E.Relacher(E.P());
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme, E.P()) == Avant + 1, TEXT("sans acte noté, un forçage ensuite donne CAMBRIOLAGE"));
		return true;
	}});

	Etapes.Add({TEXT("alarme muette (bouton de l'employé), puis forçage"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(Armurerie, FVector(15000.f, 5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.restock_s = 8.f; L.alarme_bouton_muette = 1; }, AlarmeS);
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Alarme;
		Crime.Auteur = E.Autre.Get();
		Crime.Acte = ActeCambriolage;
		Crime.Lieu = E.Lieu.IsValid() ? E.Lieu->GetPose().Repere.GetLocation() : FVector::ZeroVector;
		UHotPointEvenements::Get(E.Monde)->DiffuserCrime(Crime);
		E.Verifier(E.Lieu.IsValid() && E.Lieu->AlarmeSonne() && E.Lieu->EstAlarmeMuette() && E.Lieu->EstEnVisite(), TEXT("bouton : alarme muette, visite ouverte"));
		const int32 Avant = E.NombreCrimes(EHotPointTypeCrime::Alarme, E.Autre.Get());
		AHotPointObjectif* PCoffre = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		E.Devant(E.Autre.Get(), PCoffre);
		E.Demander(E.Autre.Get(), PCoffre, true);
		E.Relacher(E.Autre.Get());
		E.Verifier(E.Lieu.IsValid() && E.Lieu->AlarmeSonne() && !E.Lieu->EstAlarmeMuette(), TEXT("un forçage fait sonner l'alarme muette"));
		E.Verifier(E.NombreCrimes(EHotPointTypeCrime::Alarme, E.Autre.Get()) == Avant, TEXT("l'auteur du bouton (CAMBRIOLAGE) ne reçoit pas un 2e CAMBRIOLAGE"));
	}, nullptr});

	Etapes.Add({TEXT("alarme commencée tard : elle dure au-delà de la visite"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(Superette, FVector(4000.f, 5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L)
		{
			L.restock_s = 4.f;
			L.fouille_discrete_s = 1.f;
			L.fouille_rapide_s = 1.f;
		}, AlarmeS);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (!E.Lieu.IsValid())
		{
			E.Test->AddError(TEXT("Lieu d'essai perdu"));
			return true;
		}
		const AGameStateBase* Etat = E.Monde->GetGameState();
		const double Temps = Etat ? Etat->GetServerWorldTimeSeconds() : E.Maintenant;
		if (E.Compte == 0)
		{
			// la caisse crochetée ouvre la visite (4 s) ; 2,5 s plus tard, un forçage fait sonner 3 s : jusqu'après la fin de la visite
			if (!E.Lieu->EstEnVisite())
			{
				return false;
			}
			E.Compte = 1;
			E.Repere = Temps;
			return false;
		}
		if (E.Compte == 1)
		{
			if (Temps - E.Repere < 2.5)
			{
				return false;
			}
			AHotPointObjectif* PCoffre = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
			E.Devant(E.P(), PCoffre);
			E.Demander(E.P(), PCoffre, true);
			E.Relacher(E.P());
			E.Compte = 2;
			return false;
		}
		if (E.Compte == 2)
		{
			if (E.Lieu->EstEnVisite())
			{
				return false;
			}
			E.Verifier(E.Lieu->AlarmeSonne(), TEXT("fin de la visite : l'alarme commencée tard sonne encore (rien ne l'arrête)"));
			E.Compte = 3;
			return false;
		}
		if (E.Lieu->AlarmeSonne())
		{
			return false;
		}
		E.Verifier(true, FString::Printf(TEXT("l'alarme s'arrête ensuite d'elle-même (%.1f s après la fin de la visite)"), Temps - (E.Repere + 4.0)));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aAlarmeTest, "HotPoint.T06a.Alarme", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aAlarmeTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireAlarme);
}

// ============================================================================================================
// HotPoint.T06a.Recharge (E9 ; Review Focus 3) et HotPoint.T06a.Reste (E8, remise d'argent-sac)
// ============================================================================================================

/** Une remise qui refuse les objets (sac plein) et garde ce qu'elle a vu */
static void HotPointT06aRemiseSansObjets(FHotPointT06aEssai& E)
{
	FHotPointT06aEssai* Cible = &E;
	E.Lieux()->SetRemise([Cible](APawn*, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste)
	{
		Cible->Remis.Add(Objets);
		for (const FHotPointObjetTire& Objet : Objets)
		{
			if (Objet.Categorie != HotPointT06aJeu::Pieces)
			{
				Reste.Add(Objet);
			}
		}
	});
}

static void HotPointT06aConstruireRecharge(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	static constexpr float RechargeS = 6.f;
	static constexpr float CrochetS = 2.f;

	Etapes.Add({TEXT("la 1re fouille lance la recharge, la 2e non"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(Superette, FVector(15000.f, -5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.restock_s = RechargeS; L.fouille_discrete_s = CrochetS; }, 3.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (E.Compte == 0)
		{
			if (!HotPointT06aAttendreFin(E, CrochetS + 2.0))
			{
				return false;
			}
			E.Repere = E.Lieu.IsValid() ? E.Lieu->GetRechargeFinS() : -1.0;
			const AGameStateBase* Etat = E.Monde->GetGameState();
			const double Reste = E.Repere - (Etat ? Etat->GetServerWorldTimeSeconds() : E.Maintenant);
			E.Verifier(FMath::Abs(Reste - RechargeS) < 0.1, FString::Printf(TEXT("recharge lancée : fin dans %.2f s (ligne : %.0f s)"), Reste, RechargeS));
			E.Compte = 1;
			E.TFin = -1.0;
			E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
			E.Devant(E.P(), E.Obj.Get());
			E.Demander(E.P(), E.Obj.Get(), false);
			E.Depuis = 0.0;
			E.DebutEtape = E.Maintenant;
			return false;
		}
		if (!HotPointT06aAttendreFin(E, CrochetS + 2.0))
		{
			return false;
		}
		E.Verifier(E.Lieu.IsValid() && E.Lieu->GetRechargeFinS() == E.Repere, TEXT("la 2e fouille finie ne relance pas la recharge"));
		return true;
	}});

	Etapes.Add({TEXT("vide 1 s avant la fin, plein à la fin"), nullptr, [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.DernierLieu();
		AHotPointObjectif* PCaisse = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		const AGameStateBase* Etat = E.Monde->GetGameState();
		const double Temps = Etat ? Etat->GetServerWorldTimeSeconds() : E.Maintenant;
		const double Fin = E.Lieu.IsValid() ? E.Lieu->GetRechargeFinS() : -1.0;
		if (Fin >= 0.0 && Temps >= Fin - 1.0 && !E.bVu)
		{
			E.bVu = true;
			E.Verifier(PCaisse && PCaisse->GetEtat() == EHotPointEtatObjectif::Vide, TEXT("1 s avant la fin : encore vide"));
		}
		if (!E.Lieu.IsValid())
		{
			E.Test->AddError(TEXT("Lieu d'essai perdu"));
			return true;
		}
		if (E.Lieu->EstEnVisite())
		{
			return false;
		}
		bool bTousPleins = true;
		for (const AHotPointObjectif* Point : E.Lieu->GetObjectifs())
		{
			bTousPleins &= Point && Point->GetEtat() == EHotPointEtatObjectif::Plein;
		}
		E.Verifier(E.bVu && bTousPleins, TEXT("à la fin de la recharge, tout est plein"));
		return true;
	}});

	Etapes.Add({TEXT("fouille à cheval sur la fin : tirage sur le point plein"), [](FHotPointT06aEssai& E)
	{
		HotPointT06aRemiseSansObjets(E);
		// réserve de l'armurerie : des munitions à chaque fois (groupe MUNITIONS), donc un point entamé avec cette remise
		E.Lieu = E.PoserCopie(Armurerie, FVector(15000.f, 5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.restock_s = RechargeS; L.fouille_discrete_s = 4.f; }, 3.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		AHotPointObjectif* Point = E.Obj.Get();
		if (!Point || !E.Lieu.IsValid())
		{
			E.Test->AddError(TEXT("Lieu d'essai perdu"));
			return true;
		}
		if (E.Compte == 0)
		{
			// 1re fouille finie (t = 4 s, recharge jusqu'à t = 10 s) : entamé ; on recommence à t = 4 s, fin à t = 8 s : pas à cheval ;
			// on attend donc t = 7 s pour recommencer (fin à t = 11 s, après la recharge)
			if (Point->GetOccupant() != nullptr)
			{
				return false;
			}
			E.Verifier(Point->GetEtat() == EHotPointEtatObjectif::Entame && Point->GetReste().Num() > 0, TEXT("sac plein : point entamé, objets restés"));
			E.Compte = 1;
			E.Repere = E.Maintenant;
			return false;
		}
		if (E.Compte == 1)
		{
			if (E.Maintenant - E.Repere < 3.0)
			{
				return false;
			}
			E.Remis.Reset();
			E.Demander(E.P(), Point, false);
			E.Compte = 2;
			return false;
		}
		if (E.Compte == 2)
		{
			if (E.Lieu->EstEnVisite())
			{
				return false;
			}
			E.Verifier(Point->GetEtat() == EHotPointEtatObjectif::Plein && Point->GetReste().IsEmpty() && Point->GetOccupant() == E.P(), TEXT("la recharge finit pendant la fouille : point plein, fouille continue"));
			E.Compte = 3;
			return false;
		}
		if (Point->GetOccupant() != nullptr)
		{
			return false;
		}
		bool bPieces = false;
		for (const FHotPointObjetTire& Objet : E.Remis.IsEmpty() ? TArray<FHotPointObjetTire>() : E.Remis.Last())
		{
			bPieces |= Objet.Categorie == Pieces && Objet.Quantite > 0;
		}
		E.Verifier(E.Remis.Num() == 1 && bPieces, TEXT("tirage sur le point plein (des pièces, que le reste n'avait plus)"));
		E.Lieux()->SetRemise(nullptr);
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aRechargeTest, "HotPoint.T06a.Recharge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aRechargeTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireRecharge);
}

static void HotPointT06aConstruireReste(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	Etapes.Add({TEXT("sac plein : pièces remises, objets restés"), [](FHotPointT06aEssai& E)
	{
		HotPointT06aRemiseSansObjets(E);
		E.Lieu = E.PoserCopie(Armurerie, FVector(15000.f, 5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.fouille_discrete_s = 2.f; }, 3.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (!HotPointT06aAttendreFin(E, 5.0))
		{
			return false;
		}
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(Crime && Crime->Auteur == E.P() && Crime->ValeurButin >= 100.f && Crime->ValeurButin <= 160.f, FString::Printf(TEXT("pièces remises : %.0f (100 à 160)"), Crime ? Crime->ValeurButin : -1.f));
		E.Verifier(E.Obj.IsValid() && E.Obj->GetEtat() == EHotPointEtatObjectif::Entame && E.Obj->GetReste().Num() >= 1, TEXT("objets restés : point entamé"));
		return true;
	}});

	Etapes.Add({TEXT("un 2e bandit finit le point"), [](FHotPointT06aEssai& E)
	{
		E.Lieux()->SetRemise(nullptr);
		E.Lieu = E.DernierLieu();
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Autre = E.Poser(FVector::ZeroVector, 0.f, EHotPointEquipe::Bandit);
		E.Devant(E.Autre.Get(), E.Obj.Get());
		E.Demander(E.Autre.Get(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (!HotPointT06aAttendreFin(E, 5.0))
		{
			return false;
		}
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(E.Obj.IsValid() && E.Obj->GetEtat() == EHotPointEtatObjectif::Vide, TEXT("fini par le 2e : vide"));
		E.Verifier(Crime && Crime->Auteur == E.Autre.Get() && Crime->ValeurButin == 0.f && Crime->Acte == ActeDiscret, TEXT("le 2e emporte les objets (sans pièces), sa chaleur de fouille une fois"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aResteTest, "HotPoint.T06a.Reste", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aResteTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireReste);
}

// ============================================================================================================
// HotPoint.T06a.Rappels (E14 : crimes et disponibilité)
// ============================================================================================================

static void HotPointT06aConstruireRappels(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	using namespace HotPointT06aJeu;
	Etapes.Add({TEXT("crimes de début et de fin au centre du lieu"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(Superette, FVector(15000.f, -5000.f, 0.f), 30.f, [](FHotPointLigneLieu& L) { L.fouille_rapide_s = 1.f; }, 3.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), true);
	}, [](FHotPointT06aEssai& E)
	{
		if (!HotPointT06aAttendreFin(E, 4.0))
		{
			return false;
		}
		const FVector Centre = E.Lieu.IsValid() ? E.Lieu->GetPose().Repere.GetLocation() : FVector::ZeroVector;
		const FHotPointCrime* Debut = E.DernierCrime(EHotPointTypeCrime::Alarme);
		const FHotPointCrime* Fin = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(Debut && Fin && FVector::Dist(Debut->Lieu, Centre) < 1.0 && FVector::Dist(Fin->Lieu, Centre) < 1.0, TEXT("les deux crimes sont au centre du lieu"));
		E.Verifier(Debut && Fin && Debut->Auteur == E.P() && Fin->Auteur == E.P(), TEXT("leur auteur est le bandit"));
		return true;
	}});

	Etapes.Add({TEXT("disponible_si : OUVERT hors des heures, FERME, non cité"), [](FHotPointT06aEssai& E)
	{
		// deux heures égales : toujours fermé (convention de E14)
		E.Lieu = E.PoserCopie(Superette, FVector(15000.f, 5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L)
		{
			L.ouvert_de_h = TEXT("0");
			L.ouvert_a_h = TEXT("0");
			L.disponible_si = TEXT("CAISSE:OUVERT;COFFRE:FERME");
		}, 3.f);
		AHotPointObjectif* PCaisse = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Caisse);
		AHotPointObjectif* PCoffre = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Coffre);
		AHotPointObjectif* PReserve = FHotPointT06aEssai::PointDe(E.Lieu.Get(), Reserve);
		E.Verifier(E.Lieu.IsValid() && !E.Lieu->EstOuvertFouille(), TEXT("heures égales : fermé"));
		E.Devant(E.P(), PCaisse);
		E.Verifier(PCaisse && !PCaisse->DonnerInfoInteraction(E.P()).bDisponible, TEXT("CAISSE:OUVERT, lieu fermé : aucun message"));
		E.Demander(E.P(), PCaisse, false);
		E.Verifier(PCaisse && PCaisse->GetOccupant() == nullptr, TEXT("CAISSE:OUVERT, lieu fermé : la demande ne fait rien"));
		E.Devant(E.P(), PCoffre);
		E.Verifier(PCoffre && PCoffre->DonnerInfoInteraction(E.P()).bDisponible, TEXT("COFFRE:FERME, lieu fermé : disponible"));
		E.Devant(E.P(), PReserve);
		E.Verifier(PReserve && PReserve->DonnerInfoInteraction(E.P()).bDisponible, TEXT("RESERVE non citée : disponible"));
	}, nullptr});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aRappelsTest, "HotPoint.T06a.Rappels", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aRappelsTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireRappels);
}

// ============================================================================================================
// HotPoint.T06a.VuPolice (E6, Q6) — lieu d'essai de 60 m sur 10 m, crochetage de 30 s, recharge de 2 s
// ============================================================================================================

/** Un cas : un policier posé à (X, Y) m du lieu, tourné vers (ou loin de) le crocheteur ; bAttendu : l'alarme doit-elle partir */
static FHotPointT06aEtape HotPointT06aCasVue(const FString& Nom, float XM, float YM, bool bFace, bool bAttendu)
{
	return {Nom,
		[XM, YM, bFace](FHotPointT06aEssai& E)
		{
			E.Camp(E.P(), EHotPointEquipe::Bandit);
			E.Lieu = E.DernierLieu();
			E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), HotPointT06aJeu::Coffre);
			E.Devant(E.P(), E.Obj.Get());
			const FVector Bandit = E.P()->GetActorLocation() - FVector(0.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 5.f);
			const FVector Position = FHotPointT06aEssai::DansLieu(E.Lieu.Get(), XM, YM);
			E.Placer(E.Policier.Get(), Position, bFace ? Bandit : Position + (Position - Bandit));
			E.Demander(E.P(), E.Obj.Get(), false);
			E.T0 = E.Monde->GetGameState() ? E.Monde->GetGameState()->GetServerWorldTimeSeconds() : E.Maintenant;
		},
		[bAttendu](FHotPointT06aEssai& E)
		{
			FHotPointLignePolice LignePolice;
			HotPointTablesJeu::TrouverPolice(LignePolice);
			const float DistanceM = E.Policier.IsValid() ? static_cast<float>(FVector::Dist(E.Policier->GetActorLocation(), E.P()->GetActorLocation())) / 100.f : 0.f;
			const float Attendu = LignePolice.TempsReperageS(DistanceM);
			if (E.Lieu.IsValid() && E.Lieu->AlarmeSonne())
			{
				const double Temps = E.Lieu->GetAlarmeDepuisS() - E.T0;
				E.Verifier(bAttendu && Temps >= Attendu - HotPointT06aJeu::ToleranceControleS && Temps <= Attendu + HotPointT06aJeu::ToleranceControleS,
					FString::Printf(TEXT("vu à %.1f m : alarme après %.2f s (repérage : %.2f s)"), DistanceM, Temps, Attendu));
				const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::Alarme);
				E.Verifier(Crime && Crime->Auteur == E.P() && Crime->Acte == HotPointT06aJeu::ActeCambriolage, TEXT("vu : crime Alarme / CAMBRIOLAGE"));
			}
			else if (E.Depuis < LignePolice.reperage_loin_s + 1.5)
			{
				return false;
			}
			else
			{
				E.Verifier(!bAttendu, FString::Printf(TEXT("pas vu à %.1f m : aucune alarme en %.1f s"), DistanceM, E.Depuis));
			}
			E.Relacher(E.P());
			return true;
		}};
}

static FHotPointT06aEtape HotPointT06aAttendreVisite()
{
	return {TEXT("attendre la fin de la visite"), nullptr, [](FHotPointT06aEssai& E)
	{
		const AHotPointLieu* L = E.DernierLieu();
		return !L || !L->EstEnVisite();
	}};
}

static void HotPointT06aConstruireVuPolice(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	Etapes.Add({TEXT("lieu long et policier"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.PoserCopie(HotPointT06aJeu::Superette, FVector(25000.f, -4000.f, 0.f), 0.f, [](FHotPointLigneLieu& L)
		{
			L.longueur_m = 60.f;
			L.largeur_m = 10.f;
			L.fouille_discrete_s = 30.f;
			L.restock_s = 2.f;
		}, 1.f);
		E.Policier = E.Poser(FVector(0.f, 0.f, 0.f), 0.f, EHotPointEquipe::Police);
	}, nullptr});
	// le coffre est à (−4,5 ; 3,2) m du lieu ; le bandit à 1,1 m devant, vers le centre
	Etapes.Add(HotPointT06aCasVue(TEXT("policier à 10 m, face"), 6.2f, 3.2f, true, true));
	Etapes.Add(HotPointT06aAttendreVisite());
	Etapes.Add(HotPointT06aCasVue(TEXT("policier à 30 m, face"), 26.2f, 3.2f, true, true));
	Etapes.Add(HotPointT06aAttendreVisite());
	Etapes.Add(HotPointT06aCasVue(TEXT("policier à 10 m, dos tourné"), 6.2f, 3.2f, false, false));
	Etapes.Add(HotPointT06aCasVue(TEXT("policier derrière le mur de côté"), -3.6f, -6.f, true, false));

	Etapes.Add({TEXT("lieu sans alarme : vu, aucune alarme, CAMBRIOLAGE à la fin"), [](FHotPointT06aEssai& E)
	{
		E.Camp(E.P(), EHotPointEquipe::Bandit);
		E.Lieu = E.PoserCopie(HotPointT06aJeu::Superette, FVector(25000.f, 4000.f, 0.f), 0.f, [](FHotPointLigneLieu& L)
		{
			L.alarme = 0;
			L.fouille_discrete_s = 3.f;
		}, 1.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), HotPointT06aJeu::Coffre);
		E.Devant(E.P(), E.Obj.Get());
		const FVector Bandit = E.P()->GetActorLocation() - FVector(0.f, 0.f, E.Ligne.demi_hauteur_capsule_cm + 5.f);
		E.Placer(E.Policier.Get(), FHotPointT06aEssai::DansLieu(E.Lieu.Get(), 5.0f, 3.2f), Bandit);
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (!HotPointT06aAttendreFin(E, 6.0))
		{
			return false;
		}
		const FHotPointCrime* Crime = E.DernierCrime(EHotPointTypeCrime::ButinPorte);
		E.Verifier(E.Lieu.IsValid() && !E.Lieu->AlarmeSonne() && E.NombreCrimes(EHotPointTypeCrime::Alarme, nullptr, E.CrimesAvant) == 0, TEXT("lieu sans alarme vu : ni alarme ni crime d'alarme"));
		E.Verifier(Crime && Crime->Auteur == E.P() && Crime->Acte == HotPointT06aJeu::ActeCambriolage, TEXT("lieu sans alarme vu : le crime de fin porte CAMBRIOLAGE"));
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aVuPoliceTest, "HotPoint.T06a.VuPolice", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aVuPoliceTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireVuPolice);
}

// ============================================================================================================
// HotPoint.T06a.Planque (E12)
// ============================================================================================================

static FHotPointT06aEtape HotPointT06aPasPlanque(const FString& Nom, TFunction<void(FHotPointT06aEssai&)> Faire, TFunction<void(FHotPointT06aEssai&)> Verifier)
{
	return {Nom, Faire, [Verifier](FHotPointT06aEssai& E)
	{
		// deux contrôles au moins (test_positions_s = 0,5 s)
		if (E.Depuis < 1.2)
		{
			return false;
		}
		Verifier(E);
		return true;
	}};
}

static void HotPointT06aConstruirePlanque(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	const auto Centre = [](FHotPointT06aEssai& E) { return FHotPointT06aEssai::DansLieu(E.LieuNomme(HotPointT06aJeu::Planque1), 0.f, 0.f); };
	const auto Dehors = [](FHotPointT06aEssai& E) { return FHotPointT06aEssai::DansLieu(E.LieuNomme(HotPointT06aJeu::Planque1), 20.f, 0.f); };

	Etapes.Add(HotPointT06aPasPlanque(TEXT("entrer"), [Centre](FHotPointT06aEssai& E) { E.Placer(E.P(), Centre(E), Centre(E) + FVector(100.f, 0.f, 0.f)); },
		[](FHotPointT06aEssai& E)
		{
			const int32 N = E.Planques.Num() - E.PlanquesAvant;
			E.Verifier(N == 1 && E.Planques.Last().Value && E.Planques.Last().Key.Get() == E.P(), FString::Printf(TEXT("entrer : OnPlanque vrai une fois (%d)"), N));
		}));
	Etapes.Add(HotPointT06aPasPlanque(TEXT("sortir"), [Dehors](FHotPointT06aEssai& E) { E.Placer(E.P(), Dehors(E), Dehors(E) + FVector(100.f, 0.f, 0.f)); },
		[](FHotPointT06aEssai& E)
		{
			const int32 N = E.Planques.Num() - E.PlanquesAvant;
			E.Verifier(N == 1 && !E.Planques.Last().Value, FString::Printf(TEXT("sortir : OnPlanque faux une fois (%d)"), N));
		}));
	Etapes.Add(HotPointT06aPasPlanque(TEXT("un policier"), [Centre](FHotPointT06aEssai& E) { E.Camp(E.P(), EHotPointEquipe::Police); E.Placer(E.P(), Centre(E), Centre(E) + FVector(100.f, 0.f, 0.f)); },
		[Dehors](FHotPointT06aEssai& E)
		{
			E.Verifier(E.Planques.Num() == E.PlanquesAvant, TEXT("un policier : aucun événement"));
			E.Placer(E.P(), Dehors(E), Dehors(E) + FVector(100.f, 0.f, 0.f));
			E.Camp(E.P(), EHotPointEquipe::Bandit);
		}));
	Etapes.Add(HotPointT06aPasPlanque(TEXT("un joueur entre puis se déconnecte"), [Centre](FHotPointT06aEssai& E) { E.Autre = E.Poser(Centre(E), 0.f, EHotPointEquipe::Bandit); },
		[](FHotPointT06aEssai& E)
		{
			E.Verifier(E.Planques.Num() == E.PlanquesAvant + 1 && E.Planques.Last().Value, TEXT("le 2e joueur entre : vrai"));
			const int32 Avant = E.Planques.Num();
			if (AHotPointPersonnage* Pion = E.Autre.Get())
			{
				APlayerState* Etat = Pion->GetPlayerState();
				Pion->Destroy();
				if (Etat)
				{
					Etat->Destroy();
				}
			}
			E.Verifier(E.Planques.Num() == Avant + 1 && !E.Planques.Last().Value, TEXT("déconnexion dans la planque : faux"));
		}));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aPlanqueTest, "HotPoint.T06a.Planque", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aPlanqueTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruirePlanque);
}

// ============================================================================================================
// HotPoint.T06a.Mesures (E15)
// ============================================================================================================

static void HotPointT06aConstruireMesures(FHotPointT06aEssai& Essai, TArray<FHotPointT06aEtape>& Etapes)
{
	static const FString Chemin = FPaths::ProjectSavedDir() / TEXT("Claude/T06a/fouilles_essai.csv");
	Etapes.Add({TEXT("une fouille finie"), [](FHotPointT06aEssai& E)
	{
		IFileManager::Get().Delete(*Chemin, false, true, true);
		E.Lieux()->SetCheminMesuresPourTest(Chemin);
		E.Lieu = E.PoserCopie(HotPointT06aJeu::Superette, FVector(15000.f, -5000.f, 0.f), 0.f, [](FHotPointLigneLieu& L) { L.fouille_discrete_s = 1.f; }, 3.f);
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), HotPointT06aJeu::Caisse);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E) { return HotPointT06aAttendreFin(E, 4.0); }});

	Etapes.Add({TEXT("une fouille coupée, puis le fichier"), [](FHotPointT06aEssai& E)
	{
		E.Lieu = E.DernierLieu();
		E.Obj = FHotPointT06aEssai::PointDe(E.Lieu.Get(), HotPointT06aJeu::Coffre);
		E.Devant(E.P(), E.Obj.Get());
		E.Demander(E.P(), E.Obj.Get(), false);
	}, [](FHotPointT06aEssai& E)
	{
		if (E.Depuis < 0.5)
		{
			return false;
		}
		E.Relacher(E.P());
		TArray<FString> Lignes;
		FFileHelper::LoadFileToStringArray(Lignes, *Chemin);
		E.Verifier(Lignes.Num() == 3, FString::Printf(TEXT("en-tête et 2 lignes (%d)"), Lignes.Num()));
		E.Verifier(Lignes.Num() > 0 && Lignes[0] == TEXT("partie,temps_s,joueur,lieu,type_lieu,objectif,mode,duree_s,terminee,pieces,objets,alarme,vu,chaleur,palier,policiers_50m"),
			TEXT("colonnes dans l'ordre de la fiche"));
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			TArray<FString> Cases;
			Lignes[I].ParseIntoArray(Cases, TEXT(","), false);
			E.Verifier(Cases.Num() == 16, FString::Printf(TEXT("ligne %d : 16 colonnes (%d)"), I, Cases.Num()));
			if (Cases.Num() == 16)
			{
				const bool bFinie = I == 1;
				E.Verifier(Cases[3] == HotPointT06aJeu::Superette.ToString() && Cases[6] == TEXT("CROCHETE") && Cases[8] == (bFinie ? TEXT("1") : TEXT("0")),
					FString::Printf(TEXT("ligne %d : lieu, mode, terminée (%s)"), I, *Lignes[I]));
				E.Verifier(!bFinie || (FCString::Atoi(*Cases[9]) >= 40 && FCString::Atoi(*Cases[9]) <= 120), TEXT("pièces de la caisse dans la ligne"));
			}
		}
		return true;
	}});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aMesuresTest, "HotPoint.T06a.Mesures", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT06aMesuresTest::RunTest(const FString& Parameters)
{
	return HotPointT06aLancer(this, &HotPointT06aConstruireMesures);
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
