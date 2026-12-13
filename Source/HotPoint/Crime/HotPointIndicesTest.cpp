// Essais automatiques de la scène de crime (T04c ; fiche TASKS/T04c-scene-de-crime.md, étape 9).
//   HotPoint.T04c.Tables        : les quatre CSV se lisent ; chaque ligne d'Indices_Assets.csv se charge ; TOUT maillage et toute matière du
//                                 pack Content/Crime_Scenes y figure ; chaque famille demandée par le code existe ; armes et dessins cohérents
//   HotPoint.T04c.Scene         : monde de jeu créé par l'essai, temps joué à la main : douilles (tas, police, plafond, tas plein), relever
//                                 (rapport, carnet, preuve, une fois par tireur et par scène), ramasser, tricheurs refusés (de loin, mauvais camp),
//                                 personne à terre (silhouette quand elle part), ruban cassé (pas par la police, la police l'apprend), mort
//                                 (attend le passage de la police, scène sécurisée, drap, housse, craie), durées, remise à zéro, dessins
//   HotPoint.T04c.Charge        : 14 tireurs, 10 tirs par seconde pendant 60 s : plafonds tenus, temps de calcul du serveur mesuré ;
//                                 le pire cas dessiné (96 tas relevés, 24 rubans) : composants comptés
//   HotPoint.T04c.Reseau        : hôte + 1 invité (retard 50 ms par sens, 1 % de pertes) : ce que voit chaque client ; tricheur refusé (sa
//                                 demande « E » de trop loin) ; vraie touche E du bandit (ramasser) et du policier (relever) ; carnet réservé
//                                 au bon joueur ; ruban sur les poteaux du serveur ; arrivée à portée (= arrivée en cours de partie) ; charge
//   HotPoint.T04c.ReseauDedie   : la même chose sur un serveur dédié avec 2 clients (policier et bandit)
//   Atelier.CreerTablesIndices  : fabrique les 4 tables livrées (/Game/Indices/Donnees) d'après les CSV (Unreal fermé)
// Les CIBLES viennent des CSV (Indices.csv) et de GAME_DESIGN.md / T04b ; seules les tolérances sont des constantes.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Factories/DataTableFactory.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesActeurs.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Crime/HotPointIndicesDonnees.h"
#include "Data/HotPointTableCsv.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"

namespace HotPointT04c
{
	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T04c %s"), *Texte);
	}

	/** Les familles que le code demande (HotPointIndicesActeurs.cpp et HotPointIndices.cpp) : chacune doit exister dans Indices_Assets.csv */
	static const TCHAR* FamillesDuCode[] = {
		TEXT("PLAQUETTE_CLASSIQUE"), TEXT("PLAQUETTE_CONE"), TEXT("PLAQUETTE_DAMIER"), TEXT("PLAQUETTE_LETTRE"), TEXT("BOUSSOLE"),
		TEXT("FLECHE_PREUVE"), TEXT("ETIQUETTE"), TEXT("REGLE"), TEXT("CONE_PREUVE"), TEXT("CONE_ROUTE"), TEXT("BOITE"), TEXT("BOITE_COUVERCLE"),
		TEXT("BOITE_OUVERTE"), TEXT("SACHET_PLAT"), TEXT("SACHET_FERME"), TEXT("SACHET_OUVERT"), TEXT("HOUSSE"), TEXT("HOUSSE_VIDE"),
		TEXT("HOUSSE_PLIEE"), TEXT("CORPS_DRAP"), TEXT("POTEAU"), TEXT("RUBAN_1"), TEXT("RUBAN_2"), TEXT("RUBAN_3"), TEXT("RUBAN_4"),
		TEXT("RUBAN_5"), TEXT("RUBAN_6"), TEXT("RUBAN_NOEUD"), TEXT("BARRIERE"), TEXT("CRAIE_SILHOUETTE"), TEXT("CRAIE_SILHOUETTE_DOUBLE"),
		TEXT("CRAIE_PARTIELLE"), TEXT("CRAIE_PAS"), TEXT("CRAIE_MAINS"), TEXT("CRAIE_CHIFFRE"), TEXT("CRAIE_LETTRE"), TEXT("CRAIE_CERCLE"),
		TEXT("CRAIE_FLECHE") };

	/** Un monde de jeu sans écran : sol plat de 400 m, les sous-systèmes du jeu (canal, crimes, chaleur, police, indices) */
	class FMonde
	{
	public:
		UWorld* Monde = nullptr;

		FMonde()
		{
			Monde = UWorld::CreateWorld(EWorldType::Game, false, TEXT("T04cMonde"));
			FWorldContext& Contexte = GEngine->CreateNewWorldContext(EWorldType::Game);
			Contexte.SetCurrentWorld(Monde);
			Monde->InitializeActorsForPlay(FURL());
			Monde->BeginPlay();
			// sans mode de jeu, le monde ne « commence » pas : on le fait comme le mode de jeu (les acteurs posés ensuite reçoivent BeginPlay)
			if (!Monde->HasBegunPlay())
			{
				Monde->GetWorldSettings()->NotifyBeginPlay();
			}
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
			if (Sol && Cube)
			{
				Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Sol->SetActorScale3D(FVector(400.f, 400.f, 1.f));
				Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			}
		}

		~FMonde()
		{
			if (Monde)
			{
				GEngine->DestroyWorldContext(Monde);
				Monde->DestroyWorld(false);
			}
		}

		UHotPointIndices* Indices() const { return UHotPointIndices::Get(Monde); }
		UHotPointEvenements* Canal() const { return UHotPointEvenements::Get(Monde); }

		/** Un joueur : contrôleur, état (camp), pion posé debout à `Lieu` (centre du pion à 90 cm du sol) */
		APawn* Joueur(EHotPointEquipe Equipe, const FVector& Lieu, const FString& Nom, APlayerController** SortiePC = nullptr)
		{
			APlayerController* PC = Monde->SpawnActor<APlayerController>();
			FActorSpawnParameters P;
			P.Owner = PC;
			AHotPointEtatJoueur* Etat = Monde->SpawnActor<AHotPointEtatJoueur>(AHotPointEtatJoueur::StaticClass(), FTransform::Identity, P);
			Etat->SetPlayerName(Nom);
			Etat->ServeurDefinirEquipe(Equipe);
			PC->SetPlayerState(Etat);
			APawn* Pion = Monde->SpawnActor<APawn>(APawn::StaticClass(), FTransform(Lieu + FVector(0.f, 0.f, 90.f)));
			USceneComponent* Racine = NewObject<USceneComponent>(Pion);
			Pion->SetRootComponent(Racine);
			Racine->RegisterComponent();
			Pion->SetActorLocation(Lieu + FVector(0.f, 0.f, 90.f));
			PC->Possess(Pion); // comme en partie : le contrôleur du joueur possède son personnage
			Pion->SetPlayerState(Etat);
			if (SortiePC)
			{
				*SortiePC = PC;
			}
			return Pion;
		}

		void Tir(APawn* Tireur, AActor* Victime = nullptr)
		{
			FHotPointCrime C;
			C.Type = EHotPointTypeCrime::Tir;
			C.Auteur = Tireur;
			C.Victime = Victime;
			C.Lieu = Tireur->GetActorLocation();
			C.Acte = TEXT("TIR_PISTOLET");
			Canal()->DiffuserCrime(C);
		}

		void Passer(float Secondes, float Pas = 0.1f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				Indices()->Avancer(FMath::Min(Pas, Secondes - T));
			}
		}
	};

	static bool CheminsContiennent(const AHotPointIndicesVisuel* A, const TCHAR* Morceau)
	{
		for (const FString& C : A->CheminsDessines())
		{
			if (C.Contains(Morceau))
			{
				return true;
			}
		}
		return false;
	}

	static bool CarnetContient(const APlayerController* PC, const TCHAR* Morceau)
	{
		const AHotPointIndicesCarnet* Carnet = AHotPointIndicesCarnet::De(PC);
		if (!Carnet)
		{
			return false;
		}
		for (const FHotPointLigneCarnet& L : Carnet->GetLignes())
		{
			if (L.Texte.Contains(Morceau))
			{
				return true;
			}
		}
		return false;
	}
}

// ============================================================================================================
// 1. Les tables et le pack entier
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cTablesTest, "HotPoint.T04c.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04cTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04c;
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	TestTrue(TEXT("Indices.csv : douilles 10 min et lecture 2 s / ramassage 1 s / scène 20 m (T04b S24)"),
		FMath::IsNearlyEqual(R.douille_duree_s, 600.f) && FMath::IsNearlyEqual(R.lecture_police_s, 2.f) && FMath::IsNearlyEqual(R.effacer_bandit_s, 1.f)
		&& FMath::IsNearlyEqual(R.scene_rayon_cm, 2000.f));
	TestTrue(TEXT("Indices.csv : passage de la police 6 s à 12 m, ruban 4 à 12 m, plafonds 96 tas / 24 scènes"),
		FMath::IsNearlyEqual(R.traitement_ia_s, 6.f) && FMath::IsNearlyEqual(R.traitement_ia_rayon_cm, 1200.f) && R.max_tas == 96 && R.max_scenes == 24);

	// chaque ligne d'assets se charge
	const TArray<FHotPointLigneIndiceAsset> Assets = HotPointIndicesDonnees::TousLesAssets();
	TestTrue(FString::Printf(TEXT("Indices_Assets.csv : %d lignes (au moins 380)"), Assets.Num()), Assets.Num() >= 380);
	TSet<FString> Cites;
	int32 Manquants = 0;
	for (const FHotPointLigneIndiceAsset& A : Assets)
	{
		UObject* Objet = FSoftObjectPath(A.chemin).TryLoad();
		if (!Objet)
		{
			AddError(FString::Printf(TEXT("Introuvable : %s (famille %s)"), *A.chemin, *A.famille.ToString()));
			++Manquants;
		}
		Cites.Add(FSoftObjectPath(A.chemin).GetLongPackageName());
		if (!A.matiere.IsEmpty())
		{
			TestNotNull(FString::Printf(TEXT("Matière %s"), *A.matiere), HotPointIndicesDonnees::Matiere(A.matiere));
			Cites.Add(FSoftObjectPath(A.matiere).GetLongPackageName());
		}
	}
	TestEqual(TEXT("Toutes les lignes d'assets se chargent"), Manquants, 0);

	// TOUT le pack est utilisé : chaque maillage, chaque instance de matière, chaque matière mère et chaque carte du pack est cité
	IAssetRegistry& Registre = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registre.SearchAllAssets(true);
	TArray<FAssetData> DuPack;
	Registre.GetAssetsByPath(TEXT("/Game/Crime_Scenes"), DuPack, true);
	int32 NonCites = 0;
	int32 Compte = 0;
	for (const FAssetData& D : DuPack)
	{
		const FString Classe = D.AssetClassPath.GetAssetName().ToString();
		if (Classe == TEXT("Texture2D"))
		{
			continue; // les 236 textures passent par les matières du pack
		}
		++Compte;
		if (!Cites.Contains(D.PackageName.ToString()))
		{
			// une instance de matière d'un maillage cité est utilisée par ce maillage
			bool bParMaillage = false;
			if (Classe == TEXT("MaterialInstanceConstant"))
			{
				TArray<FName> QuiLUtilise;
				Registre.GetReferencers(D.PackageName, QuiLUtilise);
				for (const FName& Q : QuiLUtilise)
				{
					bParMaillage |= Cites.Contains(Q.ToString());
				}
			}
			if (!bParMaillage)
			{
				AddError(FString::Printf(TEXT("Asset du pack non utilisé : %s (%s)"), *D.PackageName.ToString(), *Classe));
				++NonCites;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("Pack Crime_Scenes : %d assets (hors textures), tous utilisés"), Compte), Compte > 300 && NonCites == 0);

	// les familles du code existent ; les armes pointent vers des douilles couchées ; les dessins vers des décalques existants
	for (const TCHAR* F : FamillesDuCode)
	{
		TestTrue(FString::Printf(TEXT("Famille %s présente"), F), !HotPointIndicesDonnees::Famille(F).IsEmpty());
	}
	for (const TCHAR* Arme : { TEXT("PISTOLET"), TEXT("MITRAILLETTE"), TEXT("MITRAILLEUSE"), TEXT("FUSIL_ASSAUT"), TEXT("FUSIL_POMPE"), TEXT("PISTOLET_LOURD"), TEXT("FUSIL_PRECISION"), TEXT("INCONNUE") })
	{
		FHotPointLigneIndiceArme L;
		TestTrue(FString::Printf(TEXT("Arme %s : une ligne (ou DEFAUT)"), Arme), HotPointIndicesDonnees::TrouverArme(Arme, L));
		TestTrue(FString::Printf(TEXT("Arme %s : douilles couchées dans %s"), Arme, *L.douille.ToString()), !HotPointIndicesDonnees::Variantes(L.douille, TEXT("COUCHEE")).IsEmpty());
	}
	FHotPointLigneIndiceArme Mitrailleuse;
	HotPointIndicesDonnees::TrouverArme(TEXT("MITRAILLEUSE"), Mitrailleuse);
	TestEqual(TEXT("Mitrailleuse : calibre 7,62 mm"), Mitrailleuse.calibre, FString(TEXT("7,62 mm")));
	TestEqual(TEXT("Un tir sans arme à feu en main : l'arme retrouvée par l'acte (TIR_PISTOLET → PISTOLET)"), HotPointIndicesDonnees::ArmeParActe(TEXT("TIR_PISTOLET")), FName(TEXT("PISTOLET")));
	TestEqual(TEXT("RAFALE_MITRAILLEUSE → MITRAILLEUSE"), HotPointIndicesDonnees::ArmeParActe(TEXT("RAFALE_MITRAILLEUSE")), FName(TEXT("MITRAILLEUSE")));
	int32 LignesDessins = 0;
	for (const FName& Nom : HotPointIndicesDonnees::NomsDessins())
	{
		for (const FHotPointLigneIndiceDessin& L : HotPointIndicesDonnees::Dessin(Nom))
		{
			FHotPointLigneIndiceAsset A;
			TestTrue(FString::Printf(TEXT("Dessin %s : %s %d existe"), *Nom.ToString(), *L.famille.ToString(), L.ordre), HotPointIndicesDonnees::TrouverRang(L.famille, L.ordre, A));
			++LignesDessins;
		}
	}
	TestTrue(TEXT("Indices_Dessins.csv : 4 dessins au moins"), HotPointIndicesDonnees::NomsDessins().Num() >= 4 && LignesDessins > 30);

	// les tables livrées, si elles existent, sont identiques aux CSV
	for (const HotPointIndicesDonnees::FTableLivree& T : HotPointIndicesDonnees::TablesLivrees())
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T.Asset);
		if (!Livree)
		{
			AddError(FString::Printf(TEXT("%s absente : le jeu livré n'aurait aucune donnée (lancer Atelier.CreerTablesIndices)"), T.Asset));
			continue;
		}
		FHotPointTableCsv Csv(T.Asset, T.Csv, T.Structure);
		TestEqual(FString::Printf(TEXT("%s : même nombre de lignes que %s"), T.Asset, T.Csv), Livree->GetRowNames().Num(), Csv.NomsLignes().Num());
	}
	return true;
}

// ============================================================================================================
// 2. La scène, jouée à la main
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cSceneTest, "HotPoint.T04c.Scene", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04cSceneTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04c;
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	FMonde M;
	UHotPointIndices* I = M.Indices();
	if (!TestNotNull(TEXT("Sous-système des indices"), I) || !TestNotNull(TEXT("Canal"), M.Canal()))
	{
		return false;
	}
	APlayerController* PCBandit = nullptr;
	APlayerController* PCPolice = nullptr;
	APawn* Bandit = M.Joueur(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 0.f), TEXT("Renard"), &PCBandit);
	APawn* Policier = M.Joueur(EHotPointEquipe::Police, FVector(0.f, 150.f, 0.f), TEXT("Agent"), &PCPolice);
	APawn* Policier2 = M.Joueur(EHotPointEquipe::Police, FVector(5000.f, 0.f, 0.f), TEXT("Agent2"));
	int32 Couverts = 0;
	I->OnCorpsCouvert.AddLambda([&](AActor*) { ++Couverts; });

	// --- des tirs : un tas par tireur et par endroit, la douille au sol, à droite du tireur ---
	for (int32 k = 0; k < 6; ++k)
	{
		M.Tir(Bandit, Policier);
	}
	TArray<AHotPointIndicesTas*> Tas = I->GetTas();
	if (!TestEqual(TEXT("6 tirs au même endroit : un seul tas"), Tas.Num(), 1))
	{
		return false;
	}
	AHotPointIndicesTas* T1 = Tas[0];
	TestEqual(TEXT("Le tas compte 6 douilles"), static_cast<int32>(T1->Nombre), 6);
	TestTrue(TEXT("Tir de pistolet (acte TIR_PISTOLET) : famille DOUILLE_9MM"), T1->Famille == TEXT("DOUILLE_9MM"));
	TestTrue(TEXT("Le tas est posé sur le sol (Z ≈ 0)"), FMath::Abs(T1->GetActorLocation().Z) < 5.f);
	TestEqual(TEXT("On voit 6 douilles"), T1->NbDouillesDessinees(), 6);
	TestTrue(TEXT("Le tireur touchait quelqu'un : flèche de trajectoire"), T1->bTrajectoire);
	TestTrue(TEXT("Le tireur est devenu recherché (Crime)"), AHotPointEtatJoueur::De(Bandit)->EstRecherche());

	Bandit->SetActorLocation(FVector(800.f, 0.f, 90.f));
	M.Tir(Bandit);
	TestEqual(TEXT("Un tir 8 m plus loin : un deuxième tas"), I->GetTas().Num(), 2);
	Policier2->SetActorLocation(FVector(1200.f, 600.f, 90.f));
	M.Tir(Policier2);
	AHotPointIndicesTas* TPolice = nullptr;
	for (AHotPointIndicesTas* T : I->GetTas())
	{
		if (T->Tireur.Get() == Policier2)
		{
			TPolice = T;
		}
	}
	TestTrue(TEXT("Douilles de la police : décor, rien à relever"), TPolice && !TPolice->bLisible);

	// --- tricheurs : de loin, mauvais camp, douilles de la police ---
	TestFalse(TEXT("Un policier à 50 m ne relève pas (portée revérifiée par le serveur)"), I->ServeurAgirSurTas(T1, Policier2));
	TestFalse(TEXT("Un bandit ne peut pas « relever »"), I->Relever(T1, Bandit, false));
	TestFalse(TEXT("Les douilles de la police ne se relèvent pas"), TPolice && I->Relever(TPolice, Policier, false));
	TestEqual(TEXT("Le tas est resté au sol"), T1->Etat, EHotPointEtatTas::AuSol);

	// --- le bandit tire encore au même endroit puis s'éloigne : la direction de fuite (premières secondes) ---
	Bandit->SetActorLocation(FVector(0.f, 0.f, 90.f));
	M.Tir(Bandit, Policier);
	for (int32 k = 1; k <= 6; ++k)
	{
		Bandit->SetActorLocation(FVector(-60.f * k, 0.f, 90.f));
		M.Passer(0.25f);
	}

	// --- un policier relève (E) : numéro 1, rapport, carnets, preuve, scène traitée ---
	if (!TestTrue(TEXT("Le policier tout près relève le tas (E)"), I->ServeurAgirSurTas(T1, Policier)))
	{
		return false;
	}
	TestEqual(TEXT("Relevé"), T1->Etat, EHotPointEtatTas::Releve);
	TestEqual(TEXT("Plaquette n°1"), static_cast<int32>(T1->Numero), 1);
	TestTrue(TEXT("Direction de fuite notée depuis la place du tireur (vers -X, à moins de 10°)"), T1->bFuite && FMath::Abs(FMath::FindDeltaAngleDegrees(T1->FuiteLacetDeg, 180.f)) < 10.f);
	TestTrue(TEXT("Relevé : plaquette, sachet, règle, étiquettes dessinés"), CheminsContiennent(T1, TEXT("SM_Sign_")) && CheminsContiennent(T1, TEXT("SM_Evidence_Package_"))
		&& CheminsContiennent(T1, TEXT("SM_Ruler_")) && CheminsContiennent(T1, TEXT("SM_Mark_")));
	TestTrue(TEXT("Relevé : craie (ronds, numéro, pas, flèche)"), CheminsContiennent(T1, TEXT("M_Chalk_Number_1")) && CheminsContiennent(T1, TEXT("M_Chalk_Shape_"))
		&& CheminsContiennent(T1, TEXT("M_Chalk_4")));
	TestEqual(TEXT("Plus aucune douille au sol"), T1->NbDouillesDessinees(), 0);
	const int32 RapportsApresT1 = I->GetRapports().Num();
	if (TestTrue(TEXT("Un rapport DOUILLES"), RapportsApresT1 > 0 && I->GetRapports().Last().Genre == TEXT("DOUILLES")))
	{
		const FHotPointRapportIndice& Rp = I->GetRapports().Last();
		TestTrue(TEXT("Rapport : tireur recherché nommé, 7 douilles, calibre lu, lecteur humain"), Rp.bSuspectRecherche && Rp.NomSuspect == TEXT("Renard") && Rp.Nombre == 7
			&& Rp.Calibre == TEXT("9 mm") && Rp.Lecteur.Get() == Policier && !Rp.bLecteurIA);
	}
	TestTrue(TEXT("Carnet du policier : [Indice n°1] ... Renard"), CarnetContient(PCPolice, TEXT("[Indice n°1]")) && CarnetContient(PCPolice, TEXT("Renard")));
	TestTrue(TEXT("Carnet du bandit : ses douilles relevées, sans détail de police"), CarnetContient(PCBandit, TEXT("Tes douilles ont été relevées")) && !CarnetContient(PCBandit, TEXT("[Indice")));
	TestEqual(TEXT("Une preuve contre le bandit"), I->NbPreuves(Bandit), 1);
	TestTrue(TEXT("Scène traitée par le policier humain"), I->SceneTraitee(T1->Scene));
	TestFalse(TEXT("Le relever deux fois : refusé"), I->ServeurAgirSurTas(T1, Policier));

	// --- le second tas du même tireur dans la même scène : marqué n°2, une preuve de plus, mais pas de nouveau rapport (T04b S24) ---
	{
		AHotPointIndicesTas* T2 = nullptr;
		for (AHotPointIndicesTas* T : I->GetTas())
		{
			if (T != T1 && T->bLisible && T->Etat == EHotPointEtatTas::AuSol)
			{
				T2 = T;
			}
		}
		Policier->SetActorLocation(T2 ? T2->GetActorLocation() + FVector(0.f, 100.f, 90.f) : FVector::ZeroVector);
		TestTrue(TEXT("Second tas relevé"), T2 && I->ServeurAgirSurTas(T2, Policier));
		TestTrue(TEXT("Second tas : plaquette n°2 (même scène)"), T2 && T2->Numero == 2);
		TestEqual(TEXT("Même tireur, même scène : pas de second rapport ni de seconde ligne"), I->GetRapports().Num(), RapportsApresT1);
		TestEqual(TEXT("Deux preuves contre le bandit"), I->NbPreuves(Bandit), 2);
	}

	// --- le bandit ramasse un tas : la trace s'efface ; un policier ne peut pas « ramasser » ---
	Bandit->SetActorLocation(FVector(3000.f, 0.f, 90.f));
	M.Tir(Bandit);
	AHotPointIndicesTas* T3 = nullptr;
	for (AHotPointIndicesTas* T : I->GetTas())
	{
		if (T->Tireur.Get() == Bandit && T->Etat == EHotPointEtatTas::AuSol)
		{
			T3 = T;
		}
	}
	TestFalse(TEXT("Un policier ne ramasse pas (Effacer refusé)"), T3 && I->Effacer(T3, Policier));
	TestTrue(TEXT("Le bandit ramasse son tas (E)"), T3 && I->ServeurAgirSurTas(T3, Bandit));
	TestTrue(TEXT("Ramassé : il disparaît"), T3 && T3->Etat == EHotPointEtatTas::Ramasse && !I->GetTas().Contains(T3));

	// --- une personne à terre : marque en attente ; scène traitée → ruban ; silhouette quand elle part ---
	APawn* Victime = M.Joueur(EHotPointEquipe::Bandit, FVector(10000.f, 0.f, 0.f), TEXT("Loup"));
	M.Canal()->DiffuserMisATerre(Victime, Policier);
	TArray<AHotPointIndicesMarque*> Marques = I->GetMarques();
	AHotPointIndicesMarque* Chute = Marques.Num() > 0 ? Marques.Last() : nullptr;
	if (!TestNotNull(TEXT("Mis à terre : une marque"), Chute))
	{
		return false;
	}
	TestEqual(TEXT("Rien ne se voit avant la police"), Chute->Etat, EHotPointEtatMarque::Attente);
	TestEqual(TEXT("Lettre A"), static_cast<int32>(Chute->Lettre), 1);
	M.Tir(Victime);
	AHotPointIndicesTas* T4 = I->GetTas().Last();
	Policier->SetActorLocation(T4->GetActorLocation() + FVector(0.f, 80.f, 90.f));
	TestTrue(TEXT("Relevé dans la scène de la chute"), I->ServeurAgirSurTas(T4, Policier));
	TArray<AHotPointIndicesPerimetre*> Perims = I->GetPerimetres();
	AHotPointIndicesPerimetre* Perim = Perims.Num() > 0 ? Perims.Last() : nullptr;
	if (!TestNotNull(TEXT("Scène grave traitée : le ruban est posé"), Perim))
	{
		return false;
	}
	TestTrue(TEXT("Ruban : rayon entre 4 et 12 m, 6 à 24 poteaux envoyés par le serveur"), Perim->RayonCm >= R.perimetre_rayon_min_cm && Perim->RayonCm <= R.perimetre_rayon_max_cm
		&& Perim->Poteaux.Num() >= 6 && Perim->Poteaux.Num() <= 24);
	for (const TCHAR* Piece : { TEXT("SM_Column"), TEXT("SM_Police_Line_"), TEXT("SM_Wooden_Police_Barrier"), TEXT("SM_Traffic_Signal_Cone"), TEXT("SM_Sign_north"), TEXT("SM_Evidence_Box_Open_") })
	{
		TestTrue(FString::Printf(TEXT("Ruban dessiné : %s"), Piece), CheminsContiennent(Perim, Piece));
	}
	if (!CheminsContiennent(Perim, TEXT("SM_Sign_north")) || !CheminsContiennent(Perim, TEXT("SM_Evidence_Box_Open_")))
	{
		AddInfo(FString::Printf(TEXT("Ruban %s : %d composants : %s"), *Perim->GetName(), Perim->NbComposantsDessines(), *FString::Join(Perim->CheminsDessines(), TEXT(" | "))));
	}
	M.Passer(1.f);
	TestEqual(TEXT("La personne est encore là : pas de craie"), Chute->Etat, EHotPointEtatMarque::Attente);
	Victime->SetActorLocation(Victime->GetActorLocation() + FVector(250.f, 0.f, 0.f)); // partie, mais encore dans le ruban
	M.Passer(0.5f);
	TestEqual(TEXT("Partie : la silhouette à la craie apparaît"), Chute->Etat, EHotPointEtatMarque::Craie);
	TestTrue(TEXT("Craie : silhouette et lettre"), CheminsContiennent(Chute, TEXT("M_Chalk_")) && CheminsContiennent(Chute, TEXT("SM_Sign_Alphabet_A")));

	// --- le ruban : un bandit qui le traverse le casse ; un policier non ; la police l'apprend ---
	const FVector Centre = Perim->GetActorLocation();
	APawn* Passant = M.Joueur(EHotPointEquipe::Bandit, Centre, TEXT("Passant"));
	Policier->SetActorLocation(Centre + FVector(0.f, 0.f, 90.f));
	M.Passer(0.5f);
	Policier->SetActorLocation(Centre + FVector(Perim->RayonCm + 300.f, 0.f, 90.f));
	M.Passer(0.5f);
	TestEqual(TEXT("Un policier passe sous le ruban sans le casser"), Perim->Cassees, 0);
	Passant->SetActorLocation(Centre + FVector(0.f, Perim->RayonCm + 1500.f, 90.f));
	M.Passer(0.5f);
	TestTrue(TEXT("Un bandit qui traverse casse une travée"), Perim->Cassees != 0);
	TestTrue(TEXT("Travée cassée : bouts de ruban au sol"), CheminsContiennent(Perim, TEXT("_lying")));
	TestTrue(TEXT("Carnet du policier : [Scène] Ruban franchi"), CarnetContient(PCPolice, TEXT("Ruban franchi")));

	// --- un mort signalé après le passage de la police : il attend le passage suivant ; une scène pas sécurisée attend aussi ---
	AHotPointIndicesMarque* Mort = I->SignalerMort(nullptr, Passant, Centre + FVector(150.f, 150.f, 0.f), 30.f, TEXT("commerçant"));
	if (!TestNotNull(TEXT("Mort signalé : une marque"), Mort))
	{
		return false;
	}
	M.Passer(1.f);
	TestEqual(TEXT("Arrivé après le passage de la police : rien encore"), Mort->Etat, EHotPointEtatMarque::Attente);
	Policier->SetActorLocation(Centre + FVector(0.f, 0.f, 90.f));
	M.Passer(R.traitement_ia_s + 1.f, 0.25f);
	TestEqual(TEXT("Un bandit debout dans la scène (la victime partie à 2,5 m) : pas de traitement"), Mort->Etat, EHotPointEtatMarque::Attente);
	Victime->SetActorLocation(Centre + FVector(4000.f, 0.f, 90.f));
	M.Passer(R.traitement_ia_s + 1.f, 0.25f);
	TestEqual(TEXT("Scène sécurisée, policier resté 6 s : le corps est couvert d'un drap"), Mort->Etat, EHotPointEtatMarque::Drap);
	TestTrue(TEXT("« Corps couvert » diffusé (le système du corps le cache)"), Couverts == 1);
	TestTrue(TEXT("Drap : corps sous drap et housse vide dessinés"), CheminsContiennent(Mort, TEXT("SM_Corpse_in_Clothes_")) && CheminsContiennent(Mort, TEXT("SM_Bodybag_")));
	TestTrue(TEXT("Carnet du policier : [Scène] Corps (commerçant)"), CarnetContient(PCPolice, TEXT("Corps (commerçant)")));
	if (TestTrue(TEXT("Rapport MORT"), I->GetRapports().Num() > 0 && I->GetRapports().Last().Genre == TEXT("MORT")))
	{
		const FHotPointRapportIndice& Rp = I->GetRapports().Last();
		TestTrue(TEXT("Rapport MORT : l'auteur est le suspect, le rôle est celui de la victime"), Rp.Suspect.Get() == Passant && Rp.RoleVictime == TEXT("commerçant"));
	}
	M.Passer(R.housse_apres_s + 1.f, 0.5f);
	TestEqual(TEXT("Housse après 60 s"), Mort->Etat, EHotPointEtatMarque::Housse);
	M.Passer(R.housse_emportee_s + 1.f, 0.5f);
	TestEqual(TEXT("Emporté : la craie reste"), Mort->Etat, EHotPointEtatMarque::Craie);

	// --- les durées : tout part ---
	M.Passer(R.douille_duree_s + R.marquage_duree_s + 10.f, 2.f);
	TestEqual(TEXT("Après 15 min : plus aucun tas"), I->GetTas().Num(), 0);
	TestEqual(TEXT("Plus aucune marque"), I->GetMarques().Num(), 0);
	TestEqual(TEXT("Plus aucun ruban"), I->GetPerimetres().Num(), 0);
	TestEqual(TEXT("Plus aucune scène"), I->NbScenes(), 0);
	TestEqual(TEXT("Les preuves restent (rangées par joueur)"), I->NbPreuves(Bandit), 2);

	// --- plafond et remise à zéro ---
	for (int32 k = 0; k < R.max_tas + 20; ++k)
	{
		Bandit->SetActorLocation(FVector(-15000.f + (k % 30) * 900.f, -15000.f + (k / 30) * 900.f, 90.f));
		M.Tir(Bandit);
	}
	TestTrue(FString::Printf(TEXT("Plafond : %d tas au plus"), R.max_tas), I->GetTas().Num() <= R.max_tas);
	TestTrue(FString::Printf(TEXT("Plafond : %d scènes au plus"), R.max_scenes), I->NbScenes() <= R.max_scenes);
	I->ToutEffacer();
	TestEqual(TEXT("Remise à zéro : plus rien"), I->GetTas().Num() + I->GetMarques().Num() + I->GetPerimetres().Num() + I->NbScenes(), 0);

	// --- un tas plein (40) : la douille suivante ouvre un tas de plus (une douille à chaque tir) ---
	Bandit->SetActorLocation(FVector(0.f, -3000.f, 90.f));
	for (int32 k = 0; k < R.tas_max_douilles + 1; ++k)
	{
		M.Tir(Bandit);
	}
	int32 Total = 0;
	for (AHotPointIndicesTas* T : I->GetTas())
	{
		Total += T->Nombre;
	}
	TestTrue(FString::Printf(TEXT("%d tirs : %d douilles en 2 tas"), R.tas_max_douilles + 1, R.tas_max_douilles + 1), I->GetTas().Num() == 2 && Total == R.tas_max_douilles + 1);
	I->ToutEffacer();

	// --- les dessins à la craie de la carte ---
	for (const FName& Nom : HotPointIndicesDonnees::NomsDessins())
	{
		AHotPointIndicesDessin* D = M.Monde->SpawnActorDeferred<AHotPointIndicesDessin>(AHotPointIndicesDessin::StaticClass(), FTransform::Identity);
		D->NomDessin = Nom;
		D->FinishSpawning(FTransform::Identity);
		TestEqual(FString::Printf(TEXT("Dessin %s : un décalque par ligne"), *Nom.ToString()), D->NbComposantsDessines(), HotPointIndicesDonnees::Dessin(Nom).Num());
	}
	return true;
}

// ============================================================================================================
// 3. La charge : 14 tireurs, puis le pire cas dessiné (96 tas relevés, 24 rubans)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cChargeTest, "HotPoint.T04c.Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04cChargeTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT04c;
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	FMonde M;
	UHotPointIndices* I = M.Indices();
	if (!TestNotNull(TEXT("Sous-système des indices"), I))
	{
		return false;
	}
	// 7 voleurs et 7 policiers qui tirent à 10 coups par seconde (la mitraillette) en se déplaçant, pendant 60 s
	TArray<APawn*> Tireurs;
	for (int32 k = 0; k < 14; ++k)
	{
		Tireurs.Add(M.Joueur(k < 7 ? EHotPointEquipe::Bandit : EHotPointEquipe::Police, FVector(k * 2500.f, 0.f, 0.f), FString::Printf(TEXT("J%d"), k)));
	}
	double Pire = 0.0;
	double Total = 0.0;
	double TotalTirs = 0.0;
	int32 Pas = 0;
	for (int32 Image = 0; Image < 600; ++Image) // 60 s à 10 pas par seconde
	{
		const double DebutTirs = FPlatformTime::Seconds();
		for (int32 k = 0; k < Tireurs.Num(); ++k)
		{
			Tireurs[k]->SetActorLocation(FVector(k * 2500.f + Image * 30.f, (Image % 40) * 40.f, 90.f));
			M.Tir(Tireurs[k]);
		}
		TotalTirs += FPlatformTime::Seconds() - DebutTirs;
		const double Debut = FPlatformTime::Seconds();
		I->Avancer(0.1f);
		const double Duree = FPlatformTime::Seconds() - Debut;
		Pire = FMath::Max(Pire, Duree);
		Total += Duree;
		++Pas;
	}
	Ecrire(FString::Printf(TEXT("charge : %d tas, %d scènes ; Avancer moyen %.3f ms (pire %.3f ms) ; 14 tirs (pose et dessin) %.3f ms par image"),
		I->GetTas().Num(), I->NbScenes(), Total / Pas * 1000.0, Pire * 1000.0, TotalTirs / Pas * 1000.0));
	TestTrue(FString::Printf(TEXT("Plafond tenu : %d tas au plus"), R.max_tas), I->GetTas().Num() <= R.max_tas);
	TestTrue(FString::Printf(TEXT("Plafond tenu : %d scènes au plus"), R.max_scenes), I->NbScenes() <= R.max_scenes);
	TestTrue(TEXT("Calcul du serveur : moins de 2 ms en moyenne par image"), Total / Pas < 0.002);
	I->ToutEffacer();

	// le pire cas à dessiner chez un client : 24 scènes graves (4 tas de 12 douilles chacune = 96 tas), toutes relevées, 24 rubans
	APawn* Agent = M.Joueur(EHotPointEquipe::Police, FVector::ZeroVector, TEXT("Agent"));
	APawn* Tireur = M.Joueur(EHotPointEquipe::Bandit, FVector::ZeroVector, TEXT("Tireur"));
	const double DebutPire = FPlatformTime::Seconds();
	for (int32 s = 0; s < 24; ++s)
	{
		const FVector Coin(-15000.f + (s % 6) * 2500.f, -15000.f + (s / 6) * 2500.f, 0.f);
		for (int32 t = 0; t < 4; ++t)
		{
			Tireur->SetActorLocation(Coin + FVector(t * 350.f, 0.f, 90.f));
			for (int32 k = 0; k < 12; ++k)
			{
				M.Tir(Tireur);
			}
		}
	}
	for (AHotPointIndicesTas* T : I->GetTas())
	{
		I->Relever(T, Agent, false);
	}
	const double DureePire = FPlatformTime::Seconds() - DebutPire;
	int32 Composants = 0;
	for (TActorIterator<AHotPointIndicesVisuel> It(M.Monde); It; ++It)
	{
		Composants += It->NbComposantsDessines();
	}
	Ecrire(FString::Printf(TEXT("pire cas : %d tas relevés, %d rubans, %d composants dessinés, posés en %.0f ms"), I->GetTas().Num(), I->GetPerimetres().Num(), Composants, DureePire * 1000.0));
	TestTrue(TEXT("Pire cas : 96 tas relevés et 24 rubans"), I->GetTas().Num() == 96 && I->GetPerimetres().Num() == 24);
	TestTrue(TEXT("Pire cas : moins de 8 000 composants dessinés (garde-fou ; les images/s sont mesurées par HotPoint.T04c.Photos)"), Composants < 8000);
	return true;
}

// ============================================================================================================
// 4. Le réseau : écoute (hôte + 1 invité) et serveur dédié (2 clients)
// ============================================================================================================

/** Temps réel à 60 images par seconde pendant la partie en réseau (comme T05a et TP1) ; libre ensuite */
DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT04cTempsReel);
bool FHotPointT04cTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT04cTempsLibre);
bool FHotPointT04cTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

namespace HotPointT04c
{
	static const TCHAR* CarteQuartier = TEXT("/Game/Maps/L_Quartier_Proto");
	static const FVector Lieu0(9000.f, 250.f, 0.f);

	/** Les paramètres de la demande « E » du personnage (même ordre que la fonction ServeurDebutInteraction) */
	struct FParamsDebutInteraction
	{
		AActor* Cible = nullptr;
		bool bForcer = false;
		double TempsVue = 0.0;
	};

	class FReseau : public IAutomationLatentCommand
	{
	public:
		FReseau(FAutomationTestBase* InTest, bool bInDedie) : Test(InTest), bDedie(bInDedie) {}

		virtual bool Update() override
		{
			const double Maintenant = FPlatformTime::Seconds();
			if (Maintenant - Debut > 300.0)
			{
				Test->AddError(TEXT("Essai réseau : plus de 300 s"));
				return true;
			}
			switch (Phase)
			{
			case 0: return Preparer(Maintenant);
			case 1: return Tirs(Maintenant);
			case 2: return Triche(Maintenant);
			case 3: return Ramasser(Maintenant);
			case 4: return Lecture(Maintenant);
			case 5: return Ruban(Maintenant);
			case 6: return Portee(Maintenant);
			case 7: return Charge(Maintenant);
			case 8: return Fin(Maintenant);
			default: return true;
			}
		}

	private:
		FAutomationTestBase* Test;
		bool bDedie;
		int32 Phase = 0;
		int32 Sous = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutPhase = FPlatformTime::Seconds();
		TWeakObjectPtr<UWorld> MS;
		TWeakObjectPtr<UWorld> MBandit;   // le monde du client bandit
		TWeakObjectPtr<UWorld> MPolice;   // le monde du client policier (nul pour l'hôte d'écoute : il est sur le serveur)
		TWeakObjectPtr<APlayerController> PCPolice, PCBandit;   // sur le serveur
		TWeakObjectPtr<APawn> SPolice, SBandit;                 // personnages sur le serveur
		TWeakObjectPtr<AHotPointIndicesTas> STas;
		TWeakObjectPtr<AHotPointIndicesTas> STas2;
		TArray<TWeakObjectPtr<APawn>> Figurants;
		FVector LieuLoin;
		FVector Cible;

		void Passer(int32 Nouvelle)
		{
			Phase = Nouvelle;
			Sous = 0;
			DebutPhase = FPlatformTime::Seconds();
		}

		void Etape(int32 Nouvelle, double Maintenant)
		{
			Sous = Nouvelle;
			DebutPhase = Maintenant;
		}

		bool Echouer(const FString& Message)
		{
			Test->AddError(Message);
			Phase = 99;
			return true;
		}

		bool Attendre(double Maintenant, double Max, const FString& Quoi)
		{
			if (Maintenant - DebutPhase > Max)
			{
				return Echouer(FString::Printf(TEXT("%s : pas obtenu après %.0f s"), *Quoi, Max));
			}
			return false;
		}

		UHotPointIndices* IS() const { return UHotPointIndices::Get(MS.Get()); }

		static AHotPointIndicesTas* TasPres(UWorld* Monde, const FVector& Lieu, float Rayon = 300.f, bool bAuSolSeulement = false)
		{
			for (TActorIterator<AHotPointIndicesTas> It(Monde); It; ++It)
			{
				if (FVector::Dist2D(It->GetActorLocation(), Lieu) < Rayon && !It->IsActorBeingDestroyed() && It->Etat != EHotPointEtatTas::Ramasse
					&& (!bAuSolSeulement || It->Etat == EHotPointEtatTas::AuSol))
				{
					return *It;
				}
			}
			return nullptr;
		}

		static bool CarnetDuMonde(UWorld* Monde, const TCHAR* Morceau)
		{
			for (TActorIterator<AHotPointIndicesCarnet> It(Monde); It; ++It)
			{
				for (const FHotPointLigneCarnet& L : It->GetLignes())
				{
					if (L.Texte.Contains(Morceau))
					{
						return true;
					}
				}
			}
			return false;
		}

		void Tir(APawn* Tireur)
		{
			FHotPointCrime C;
			C.Type = EHotPointTypeCrime::Tir;
			C.Auteur = Tireur;
			C.Lieu = Tireur->GetActorLocation();
			C.Acte = TEXT("TIR_PISTOLET");
			UHotPointEvenements::Get(MS.Get())->DiffuserCrime(C);
		}

		/** Le personnage local de ce monde regarde le point (sa rotation de contrôle, chez celui qui le contrôle) */
		static void Regarder(UWorld* Monde, const FVector& Point)
		{
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			if (Pion)
			{
				FVector Oeil;
				FRotator Rot;
				Pion->GetActorEyesViewPoint(Oeil, Rot);
				PC->SetControlRotation(FRotationMatrix::MakeFromX(Point - Oeil).Rotator());
			}
		}

		/** Pose un personnage (serveur) à 70 cm du point, tourné vers lui */
		static void PoserPres(APawn* Pion, const FVector& Point)
		{
			const FVector Place = Point + FVector(-70.f, 0.f, 100.f);
			Pion->SetActorLocationAndRotation(Place, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
		}

		bool Preparer(double Maintenant)
		{
			if (Maintenant - Debut > 120.0)
			{
				return Echouer(TEXT("La partie n'est pas prête après 120 s"));
			}
			TArray<UWorld*> Clients;
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* W = Contexte.World();
				if (Contexte.WorldType != EWorldType::PIE || !W)
				{
					continue;
				}
				if (W->GetNetMode() == NM_ListenServer || W->GetNetMode() == NM_DedicatedServer)
				{
					MS = W;
				}
				else if (W->GetNetMode() == NM_Client)
				{
					Clients.Add(W);
				}
			}
			if (!MS.IsValid() || Clients.Num() < (bDedie ? 2 : 1))
			{
				return false;
			}
			// sur le serveur : deux joueurs avec un personnage (écoute : l'hôte est le policier ; dédié : le premier client)
			TArray<APlayerController*> PCs;
			for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && It->Get()->GetPawn() && It->Get()->PlayerState)
				{
					PCs.Add(It->Get());
				}
			}
			if (PCs.Num() < 2)
			{
				return false;
			}
			if (!bDedie)
			{
				PCs.Sort([](const APlayerController& A, const APlayerController& B) { return A.IsLocalController() && !B.IsLocalController(); });
			}
			PCPolice = PCs[0];
			PCBandit = PCs[1];
			SPolice = PCs[0]->GetPawn();
			SBandit = PCs[1]->GetPawn();
			// chaque client : quel joueur est le sien
			for (UWorld* W : Clients)
			{
				APlayerController* Local = W->GetFirstPlayerController();
				if (!Local || !Local->PlayerState || !Local->GetPawn())
				{
					return false;
				}
				if (Local->PlayerState->GetPlayerId() == PCBandit->PlayerState->GetPlayerId())
				{
					MBandit = W;
				}
				else if (Local->PlayerState->GetPlayerId() == PCPolice->PlayerState->GetPlayerId())
				{
					MPolice = W;
				}
			}
			if (!MBandit.IsValid() || (bDedie && !MPolice.IsValid()))
			{
				return false;
			}
			AHotPointEtatJoueur::De(SPolice.Get())->ServeurDefinirEquipe(EHotPointEquipe::Police);
			AHotPointEtatJoueur::De(SBandit.Get())->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			SPolice->SetActorLocation(Lieu0 + FVector(-400.f, -400.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
			SBandit->SetActorLocation(Lieu0 + FVector(0.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
			Ecrire(FString::Printf(TEXT("réseau (%s) : partie prête après %.1f s"), bDedie ? TEXT("dédié") : TEXT("écoute"), Maintenant - Debut));
			Passer(1);
			return false;
		}

		/** Trois tirs du bandit (serveur) : chaque client voit le tas et ses 3 douilles ; rien n'est dessiné sur un serveur dédié */
		bool Tirs(double Maintenant)
		{
			if (Sous == 0)
			{
				if (Maintenant - DebutPhase < 1.5)
				{
					return false;
				}
				for (int32 k = 0; k < 3; ++k)
				{
					Tir(SBandit.Get());
				}
				STas = TasPres(MS.Get(), SBandit->GetActorLocation(), 300.f, true);
				if (!STas.IsValid())
				{
					return Echouer(TEXT("Aucun tas sur le serveur après 3 tirs"));
				}
				Etape(1, Maintenant);
				return false;
			}
			AHotPointIndicesTas* CB = TasPres(MBandit.Get(), STas->GetActorLocation(), 50.f);
			AHotPointIndicesTas* CP = MPolice.IsValid() ? TasPres(MPolice.Get(), STas->GetActorLocation(), 50.f) : nullptr;
			const bool bBandit = CB && CB->Nombre == 3 && CB->NbDouillesDessinees() == 3;
			const bool bPolice = !MPolice.IsValid() || (CP && CP->Nombre == 3 && CP->NbDouillesDessinees() == 3);
			if (!bBandit || !bPolice)
			{
				return Attendre(Maintenant, 10.0, TEXT("Le tas de 3 douilles chez chaque client"));
			}
			Test->TestTrue(TEXT("Réseau : chaque client voit le tas et ses 3 douilles"), true);
			if (bDedie)
			{
				Test->TestEqual(TEXT("Serveur dédié : rien de dessiné"), STas->NbComposantsDessines(), 0);
			}
			Passer(2);
			return false;
		}

		/** Le client bandit triche : il change le tas chez lui, appelle son sous-système, et envoie la demande « E » au serveur depuis 12 m */
		bool Triche(double Maintenant)
		{
			AHotPointIndicesTas* CB = TasPres(MBandit.Get(), STas->GetActorLocation(), 50.f);
			APawn* PionClient = MBandit->GetFirstPlayerController()->GetPawn();
			if (Sous == 0)
			{
				UHotPointIndices* IClient = UHotPointIndices::Get(MBandit.Get());
				Test->TestFalse(TEXT("Client : Effacer refusé (seul le serveur agit)"), IClient && CB && IClient->Effacer(CB, PionClient));
				Test->TestFalse(TEXT("Client : Relever refusé"), IClient && CB && IClient->Relever(CB, PionClient, false));
				// le bandit (serveur) est à 12 m du tas
				SBandit->SetActorLocation(STas->GetActorLocation() + FVector(0.f, 1200.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Etape(1, Maintenant);
				return false;
			}
			if (Sous == 1)
			{
				if (Maintenant - DebutPhase < 1.5)
				{
					return false;
				}
				// la demande « E » envoyée telle quelle au serveur (comme un client modifié), de trop loin
				if (UFunction* Demande = PionClient ? PionClient->FindFunction(TEXT("ServeurDebutInteraction")) : nullptr)
				{
					FParamsDebutInteraction P;
					P.Cible = CB;
					P.TempsVue = MBandit->GetTimeSeconds();
					PionClient->ProcessEvent(Demande, &P);
				}
				else
				{
					return Echouer(TEXT("Fonction ServeurDebutInteraction introuvable"));
				}
				Etape(2, Maintenant);
				return false;
			}
			if (Maintenant - DebutPhase < 2.5)
			{
				return false;
			}
			Test->TestTrue(TEXT("Serveur : la demande « E » envoyée de 12 m est refusée, le tas reste au sol"), STas.IsValid() && STas->Etat == EHotPointEtatTas::AuSol && STas->Nombre == 3);
			Passer(3);
			return false;
		}

		/** Le bandit ramasse un autre tas avec la vraie touche E (sur son écran : il regarde le tas et appuie) */
		bool Ramasser(double Maintenant)
		{
			if (Sous == 0)
			{
				SBandit->SetActorLocation(Lieu0 + FVector(500.f, 500.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Etape(1, Maintenant);
				return false;
			}
			if (Sous == 1)
			{
				if (Maintenant - DebutPhase < 1.0)
				{
					return false;
				}
				Tir(SBandit.Get());
				Tir(SBandit.Get());
				STas2 = TasPres(MS.Get(), SBandit->GetActorLocation(), 300.f, true);
				if (!STas2.IsValid())
				{
					return Echouer(TEXT("Pas de second tas"));
				}
				Cible = STas2->GetActorLocation();
				PoserPres(SBandit.Get(), Cible);
				Etape(2, Maintenant);
				return false;
			}
			APawn* PionClient = MBandit->GetFirstPlayerController()->GetPawn();
			if (Sous == 2)
			{
				AHotPointIndicesTas* C = TasPres(MBandit.Get(), Cible, 50.f);
				if (!C || FVector::Dist2D(PionClient->GetActorLocation(), Cible) > 120.f)
				{
					return Attendre(Maintenant, 10.0, TEXT("Le second tas et le bandit à côté, chez le client"));
				}
				Regarder(MBandit.Get(), Cible + FVector(0.f, 0.f, 15.f));
				Etape(3, Maintenant);
				return false;
			}
			if (Sous == 3)
			{
				if (Maintenant - DebutPhase < 0.6)
				{
					return false;
				}
				if (AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(PionClient))
				{
					Test->TestTrue(TEXT("Client bandit : la touche E vise le tas de douilles"), Cast<AHotPointIndicesTas>(Perso->TrouverCibleInteraction()) != nullptr);
					Perso->DebutInteraction();
				}
				Etape(4, Maintenant);
				return false;
			}
			if (STas2.IsValid() && STas2->Etat == EHotPointEtatTas::AuSol)
			{
				return Attendre(Maintenant, 6.0, TEXT("Le tas ramassé par la touche E du bandit"));
			}
			Test->TestTrue(TEXT("Réseau : le bandit ramasse ses douilles avec la touche E (1 s, chronométrée par le serveur)"), true);
			Passer(4);
			return false;
		}

		/** Le policier relève avec la vraie touche E : chaque client voit la plaquette n°1 ; carnets au bon joueur seulement */
		bool Lecture(double Maintenant)
		{
			UWorld* MondePolicier = MPolice.IsValid() ? MPolice.Get() : MS.Get();
			if (Sous == 0)
			{
				Cible = STas->GetActorLocation();
				PoserPres(SPolice.Get(), Cible);
				Etape(1, Maintenant);
				return false;
			}
			APawn* PionPolicier = MondePolicier->GetFirstPlayerController()->GetPawn();
			if (Sous == 1)
			{
				if (FVector::Dist2D(PionPolicier->GetActorLocation(), Cible) > 120.f)
				{
					return Attendre(Maintenant, 10.0, TEXT("Le policier à côté du tas, chez lui"));
				}
				Regarder(MondePolicier, Cible + FVector(0.f, 0.f, 15.f));
				Etape(2, Maintenant);
				return false;
			}
			if (Sous == 2)
			{
				if (Maintenant - DebutPhase < 0.6)
				{
					return false;
				}
				if (AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(PionPolicier))
				{
					Perso->DebutInteraction();
				}
				Etape(3, Maintenant);
				return false;
			}
			AHotPointIndicesTas* CB = TasPres(MBandit.Get(), Cible, 50.f);
			const bool bServeur = STas.IsValid() && STas->Etat == EHotPointEtatTas::Releve;
			const bool bVu = CB && CB->Etat == EHotPointEtatTas::Releve && CB->Numero == 1 && CB->NbComposantsDessines() > 5;
			const bool bCarnetBandit = CarnetDuMonde(MBandit.Get(), TEXT("Tes douilles ont été relevées"));
			const bool bCarnetPolice = CarnetDuMonde(MondePolicier, TEXT("[Indice n°1]"));
			if (!bServeur || !bVu || !bCarnetBandit || !bCarnetPolice)
			{
				return Attendre(Maintenant, 10.0, FString::Printf(TEXT("Relevé par E sur le serveur (%d), vu chez le bandit (%d), carnet du bandit (%d), carnet du policier (%d)"),
					bServeur, bVu, bCarnetBandit, bCarnetPolice));
			}
			Test->TestTrue(TEXT("Réseau : le policier relève avec la touche E (2 s) ; plaquette n°1 et craie chez le client ; carnets reçus"), true);
			Test->TestFalse(TEXT("Réseau : le carnet de la police n'arrive jamais chez le bandit"), CarnetDuMonde(MBandit.Get(), TEXT("[Indice")));
			Passer(5);
			return false;
		}

		/** Une scène grave (12 douilles de plus) relevée : ruban chez le client ; le bandit le traverse : la travée cassée se voit */
		bool Ruban(double Maintenant)
		{
			if (Sous == 0)
			{
				SBandit->SetActorLocation(Lieu0 + FVector(0.f, 200.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				for (int32 k = 0; k < 12; ++k)
				{
					Tir(SBandit.Get());
				}
				AHotPointIndicesTas* Grave = TasPres(MS.Get(), SBandit->GetActorLocation(), 300.f, true);
				if (!Grave || (!IS()->ServeurAgirSurTas(Grave, SPolice.Get()) && !IS()->Relever(Grave, SPolice.Get(), false)))
				{
					return Echouer(TEXT("Tas de la scène grave non relevé"));
				}
				if (IS()->GetPerimetres().IsEmpty())
				{
					return Echouer(TEXT("Pas de ruban sur le serveur après le relevé d'une scène grave"));
				}
				Etape(1, Maintenant);
				return false;
			}
			AHotPointIndicesPerimetre* SP = IS()->GetPerimetres().Last();
			TActorIterator<AHotPointIndicesPerimetre> ItC(MBandit.Get());
			AHotPointIndicesPerimetre* CP = ItC ? *ItC : nullptr;
			if (Sous == 1)
			{
				if (!CP || CP->NbComposantsDessines() <= CP->Poteaux.Num() || CP->Poteaux.Num() != SP->Poteaux.Num())
				{
					return Attendre(Maintenant, 10.0, TEXT("Le ruban dessiné chez le client, mêmes poteaux que le serveur"));
				}
				Test->TestTrue(TEXT("Réseau : le ruban se voit chez le client, sur les poteaux du serveur"), true);
				// le bandit (serveur) part au centre, puis loin dehors : il traverse
				SBandit->SetActorLocation(SP->GetActorLocation() + FVector(0.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Etape(2, Maintenant);
				return false;
			}
			if (Sous == 2)
			{
				if (Maintenant - DebutPhase < 0.6)
				{
					return false;
				}
				SBandit->SetActorLocation(SP->GetActorLocation() + FVector(SP->RayonCm + 400.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				Etape(3, Maintenant);
				return false;
			}
			if (!CP || CP->Cassees == 0 || SP->Cassees == 0)
			{
				return Attendre(Maintenant, 10.0, TEXT("La travée cassée chez le client"));
			}
			Test->TestTrue(TEXT("Réseau : travée cassée sur le serveur et chez le client"), CP->Cassees == SP->Cassees);
			Passer(6);
			return false;
		}

		/** Des douilles à 250 m (hors de portée réseau : 150 m) : le client ne les reçoit pas ; il s'approche : il les reçoit, dans leur état */
		bool Portee(double Maintenant)
		{
			if (Sous == 0)
			{
				LieuLoin = Lieu0 + FVector(25000.f, 0.f, 100.f);
				APawn* Loin = MS->SpawnActor<APawn>(APawn::StaticClass(), FTransform(LieuLoin));
				USceneComponent* Racine = NewObject<USceneComponent>(Loin);
				Loin->SetRootComponent(Racine);
				Racine->RegisterComponent();
				Loin->SetActorLocation(LieuLoin);
				Figurants.Add(Loin);
				Tir(Loin);
				Tir(Loin);
				Etape(1, Maintenant);
				return false;
			}
			if (Sous == 1)
			{
				if (Maintenant - DebutPhase < 2.0)
				{
					return false;
				}
				Test->TestNull(TEXT("Réseau : des douilles à 250 m ne sont pas envoyées au client"), TasPres(MBandit.Get(), LieuLoin, 500.f));
				SBandit->SetActorLocation(LieuLoin + FVector(-1500.f, 0.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				Etape(2, Maintenant);
				return false;
			}
			AHotPointIndicesTas* C = TasPres(MBandit.Get(), LieuLoin, 500.f);
			if (!C || C->Nombre != 2 || C->NbDouillesDessinees() != 2)
			{
				return Attendre(Maintenant, 12.0, TEXT("Les douilles reçues en arrivant à portée"));
			}
			Test->TestTrue(TEXT("Réseau : arrivé à portée, le client reçoit le tas dans son état (comme un joueur qui rejoint)"), true);
			Passer(7);
			return false;
		}

		/** 14 tireurs simulés sur le serveur pendant 3 s : le client reçoit tous les tas proches */
		bool Charge(double Maintenant)
		{
			if (Sous == 0)
			{
				for (int32 k = 0; k < 14; ++k)
				{
					const FVector L = LieuLoin + FVector(-1500.f + (k % 7) * 400.f, (k / 7) * 400.f - 200.f, 0.f);
					APawn* F = MS->SpawnActor<APawn>(APawn::StaticClass(), FTransform(L));
					USceneComponent* Racine = NewObject<USceneComponent>(F);
					F->SetRootComponent(Racine);
					Racine->RegisterComponent();
					F->SetActorLocation(L);
					Figurants.Add(F);
				}
				Etape(1, Maintenant);
				return false;
			}
			if (Sous == 1)
			{
				for (int32 k = 1; k < Figurants.Num(); ++k)
				{
					if (Figurants[k].IsValid())
					{
						Tir(Figurants[k].Get());
					}
				}
				if (Maintenant - DebutPhase >= 3.0)
				{
					Etape(2, Maintenant);
				}
				return false;
			}
			int32 Serveur = 0;
			int32 Client = 0;
			int32 Douilles = 0;
			for (TActorIterator<AHotPointIndicesTas> It(MS.Get()); It; ++It)
			{
				Serveur += FVector::Dist2D(It->GetActorLocation(), LieuLoin) < 5000.f ? 1 : 0;
			}
			for (TActorIterator<AHotPointIndicesTas> It(MBandit.Get()); It; ++It)
			{
				if (FVector::Dist2D(It->GetActorLocation(), LieuLoin) < 5000.f)
				{
					++Client;
					Douilles += It->Nombre;
				}
			}
			if (Client != Serveur)
			{
				return Attendre(Maintenant, 10.0, FString::Printf(TEXT("Charge : %d tas sur le serveur, %d chez le client"), Serveur, Client));
			}
			Ecrire(FString::Printf(TEXT("réseau : charge de 14 tireurs : %d tas (%d douilles), tous reçus"), Serveur, Douilles));
			Test->TestTrue(TEXT("Réseau : charge de 14 tireurs, tous les tas reçus, plafond tenu"), Serveur <= HotPointIndicesDonnees::Reglages().max_tas);
			Passer(8);
			return false;
		}

		/** Remise à zéro : plus rien chez le client (les dessins posés par la carte ne comptent pas) */
		bool Fin(double Maintenant)
		{
			if (Sous == 0)
			{
				IS()->ToutEffacer();
				Etape(1, Maintenant);
				return false;
			}
			int32 Restants = 0;
			for (TActorIterator<AHotPointIndicesVisuel> It(MBandit.Get()); It; ++It)
			{
				Restants += (It->IsActorBeingDestroyed() || It->IsA<AHotPointIndicesDessin>()) ? 0 : 1;
			}
			if (Restants > 0)
			{
				return Attendre(Maintenant, 10.0, FString::Printf(TEXT("Remise à zéro chez le client (%d restants)"), Restants));
			}
			Test->TestTrue(TEXT("Réseau : remise à zéro, plus rien chez le client"), true);
			Ecrire(FString::Printf(TEXT("réseau (%s) : vert en %.0f s"), bDedie ? TEXT("dédié") : TEXT("écoute"), Maintenant - Debut));
			return true;
		}
	};

	static void LancerReseau(FAutomationTestBase* Test, bool bDedie)
	{
		if (!Test->TestTrue(TEXT("Ouverture de la carte du quartier"), FEditorFileUtils::LoadMap(CarteQuartier, false, false)))
		{
			return;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Test->TestNotNull(TEXT("Réglages de la carte"), ReglagesCarte))
		{
			return;
		}
		ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(2);
		Reglages->bLaunchSeparateServer = false; // PIE_Client ouvre déjà un serveur dédié dans le même programme (comme TP1)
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
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointT04cTempsReel());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		ADD_LATENT_AUTOMATION_COMMAND(FReseau(Test, bDedie));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointT04cTempsLibre());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cReseauTest, "HotPoint.T04c.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04cReseauTest::RunTest(const FString& Parameters)
{
	HotPointT04c::LancerReseau(this, false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT04cReseauDedieTest, "HotPoint.T04c.ReseauDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT04cReseauDedieTest::RunTest(const FString& Parameters)
{
	HotPointT04c::LancerReseau(this, true);
	return true;
}

// ============================================================================================================
// Atelier : les tables livrées
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesIndices, "Atelier.CreerTablesIndices", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTablesIndices::RunTest(const FString& Parameters)
{
	for (const HotPointIndicesDonnees::FTableLivree& T : HotPointIndicesDonnees::TablesLivrees())
	{
		const FString Chemin = T.Asset;
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = T.Structure();
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			return false;
		}
		FHotPointTableCsv Csv(T.Asset, T.Csv, T.Structure);
		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée"), *NomAsset, T.Csv), Csv.MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			return false;
		}
		HotPointT04c::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return true;
}

#endif
