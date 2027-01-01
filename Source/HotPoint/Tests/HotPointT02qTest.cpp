// Essais automatiques de la tâche T02q : les effets et les caméras du pack PACK_CONDUITE, refaits par notre code.
//   HotPoint.T02q.Tables : les deux tableaux de réglages, Data/CamerasVoitures.csv (une ligne par voiture du plugin de conduite, plus
//                          DEFAUT, fabriqué par Tools/effets/cameras_pack.py) et Data/Effets.csv (ligne DEFAUT) : chacun se lit sans
//                          problème, ses colonnes sont exactement les champs de sa structure, en minuscules, des nombres seulement ;
//                          les valeurs par défaut de chaque structure sont celles de sa ligne DEFAUT ; caméras : DEFAUT en premier, faite
//                          des défauts de base du pack (bras 450 cm, pivot (0, 0, 115), tangage -7°, yeux (0, 30, 100), support avant
//                          (140, 0, 90)) ; 56 voitures du plugin trouvées par leur nom exact et 6 par emprunt (Cotes_*, les Akina_*
//                          d'avant T02s ; GT86 <- car_052, car_035_Skorpion <- car_035 ; noms du PluginPackage depuis T02s,
//                          Tools/dvk/noms_voitures.csv), aucune autre ligne ; Thunderbolt_T40 (la voiture de
//                          départ) = sa ligne du pack, avec les champs que seule sa Config donne (tangage du bras, inclinaisons) ; une
//                          voiture aux cellules vides (car_001) prend les défauts de base ; une voiture absente prend DEFAUT sans rien
//                          écrire au journal ; effets : les chiffres de la fiche (« Ce que le pack donne », « Hypothèses »).
//   HotPoint.T02q.Logique.Cameras : le calcul des caméras du pack (HotPointCameraPackCalcul), sans monde : la touche C (11 vues, l'ordre
//                          de la fiche, retour à la 20/20) ; la 20/20 n'est pas calculée ; Thunderbolt_T40 à l'arrêt = sa ligne (places
//                          calculées à la main) et DEFAUT = ses champs ; chaque vue à l'arrêt, voiture posée n'importe où, à 0,05 cm
//                          de sa place (champ 90°, GoPro 140°) ; bras allongé de 0 / 37,5 ± 2 / 75 ± 1 cm à 0 / 150 / 300 km/h ; retard
//                          du bras (jamais plus de 60 cm) ; un changement de vue ou de voiture ne traîne pas ; inclinaison bornée des
//                          supports à 30, 60 et 144 i/s (et en virage) ; secousses bornées, jamais en poursuite fixe, en fondu à
//                          l'entrée ; saut et atterrissage (champ × 1,1, bras × 1,15, -80 cm…) ; turbo ; aucune durée d'image ne casse ;
//                          coupure (bCoupure) à la première image d'une vue seulement [3.1] ; œil de poisson de la GoPro 3,63 / 1,0 [3.4] ;
//                          téléportation vue (5 m, 90° sur place), jamais pour un vrai mouvement à 30, 60 et 144 i/s [3.5] ; relecture,
//                          tâche 6 : l'inclinaison 2 × support_lissage_s après un pas d'accélération, la même à 30, 60 et 144 i/s.
//   HotPoint.T02q.Logique.Effets : le calcul des effets (HotPointEffetsCalcul), sans monde : fumée allumée au-dessus de 0,5 de glissement
//                          lissé (mêmes temps à 30, 60 et 144 i/s), taille ; traces : un morceau tous les 31,6 ± 1 cm, début et fin,
//                          coupure à la téléportation, tampon de 1 000 morceaux au plus, coins de la bande ; étincelles (15 / 40 km/h,
//                          fenêtre 0,1 s) ; turbo (0,2 → 1 en 0,2 s, 0 en 0,6 s) et feux arrière ; gyrophares à 540 ± 5°/s, halos
//                          0,25 s / 2,0 s ; flash 1,00 / 0,65 / 0,00 à 20 / 50 / 80 m (± 0,02) ; couleurs ; relecture, tâche 6 : une voiture
//                          qui tourne sur elle-même à 360°/s : traces jamais coupées, autant de morceaux à 30, 60 et 144 i/s (VitessePointCmS).
//   HotPoint.T02q.Vues : les caméras du pack dans le jeu (UHotPointCameraPack), le jeu à 60 images par seconde, sur un sol plat (le tour en lieu libre ; L_Ville retirée le 06/12) avec le
//                          tour d'essai (comme HotPoint.T02p.Ville) : le joueur monte dans la voiture du tour, arrêtée ; le tour a posé
//                          le modificateur des caméras du pack pour lui, en vue 20/20, sans rien changer à la vue ; 11 appuis sur la
//                          vraie touche C (clavier simulé) : chaque vue du pack, dans l'ordre de la fiche, mesurée à l'arrêt contre la
//                          ligne de Data/CamerasVoitures.csv de la voiture (place à ± 2 cm, tangage, champ 90° ou 140°, flou de
//                          mouvement du pack) ; le 11e revient exactement à la 20/20 du départ (place, tangage, champ ; plus de flou du
//                          pack) ; un mur posé par l'essai derrière la voiture : les vues poursuite, poursuite fixe et éloignée s'arrêtent
//                          devant lui (point de vigilance 3), puis la vue revient à sa place quand il est retiré ; une autre voiture du
//                          pack choisie (Tab) puis l'autre conduite (F7) dans une vue du pack : dès l'image suivante, la vue est à la
//                          place de la nouvelle ligne de caméra (point de vigilance 2) ; la 20/20 du départ a ses chiffres de la fiche avec le
//                          modificateur du pack dans la chaîne (relecture, tâche 6) ; remarques de la relecture : une coupure de caméra à
//                          l'image de chaque changement de vue (C, Tab, F7, R) et pas aux suivantes [3.1] ; les lignes relues au plus une fois
//                          par seconde, une lecture ratée reprise [3.2] ; le turbo du serveur (Tableau.bTurbo, sans touche ici) monte et
//                          retombe dans la caméra [3.3] ; téléportation (cap tourné de 90°) puis vraie touche R : le bras au cap de la voiture
//                          dès l'image suivante [3.5] ; GoPro : la vraie M_OeilPoisson (tâche 5), puis comptée comme absente par l'essai :
//                          aucun plantage, un seul avertissement de plus (point de vigilance 4, relecture tâche 6), puis une matière d'essai
//                          mélangée avec le poids 1, Densite 3,63, Rayon 1,0, rien dans les autres vues [3.4] ; enfin deux appuis sur la vraie
//                          touche H (tâche 4) : effets du monde à l'arrêt, puis en marche. Bilan : Saved/Claude/T02q/vues.txt.
//   HotPoint.T02q.Effets : les effets dans le jeu (UHotPointEffetsVoiture, UHotPointTracesPneus, UHotPointFlashPolice), seul, à 60 images
//                          par seconde, sur un sol plat créé par l'essai, avec l'outil d'essai demandé (police IA d'essai) : le joueur au
//                          volant ; une voiture de police posée. Assets (chargés au début de la partie) : aucun plantage, un avertissement
//                          par asset absent (point de vigilance 4 ; les absents forcés : HotPoint.T02q.SansAssets) ; la 20/20 de la fiche avec
//                          le modificateur du flash dans la chaîne ; glissade : fumée allumée au-dessus de fumee_seuil, éteinte après, traces d'un
//                          morceau tous les 31,6 ± 1 cm, au sol, sections du maillage renvoyées seulement quand elles changent ; R en
//                          glissade : fumée arrêtée dès l'image suivante, aucune trace entre les deux places (point de vigilance 5) ; turbo :
//                          Tableau.bTurbo, effet plein en 0,2 s, retombé en 0,6 s, feux arrière, flamme ; gyrophares de la police à 540 ±
//                          5°/s, sans ombre, halos 0,25 s / 2,0 s ; flash 1,00 / 0,65 / 0,00 à 20 / 50 / 80 m (± 0,02), rien à 85 m, la caméra
//                          20/20 immobile ; choc dans un mur : le multicast du serveur fait une grosse gerbe au point touché, seuils 15 /
//                          40 km/h et fenêtre de 0,1 s ; H : plus aucun effet, puis de nouveau ; rien de recréé, tampon borné à 1 000
//                          morceaux (point de vigilance 6), coût. Remarques de la relecture de la tâche 4 : halos au diamètre de
//                          Data/Effets.csv selon la distance à la caméra, à 10 et 60 m [4.1] ; glissade puis saut : roue en l'air, la fumée
//                          suit la roue, aucune trace [4.2] ; le joueur au volant d'une voiture de police : ni gyrophare ni flash, puis
//                          redevenue civile : le flash revient [4.3] [4.7] ; l'outil coupé : plus de modificateur du flash [4.3] ; conduite du
//                          pack : règle de Tableau.bTurbo (gaz et nitro, gaz à 0,05 : règle du PluginPackage depuis T02s, sans nitro) et GetContactRoue (roue posée du plugin,
//                          son rayon) en glissade [4.4] ; R à 60 km/h en glissade : des morceaux à la nouvelle place, aucun entre les deux,
//                          aucun plus long qu'un pas ; sortie en glissade et retour d'un conducteur : coupures, fumée arrêtée [4.5] ; comptes
//                          logiques (composants demandés, projecteurs, halos) [4.6]. Relecture, tâche 6 : avec rendu (lancer_tests -Editeur),
//                          l'état du moteur lui-même : chaque Niagara de fumée en marche (état demandé Active) exactement quand sa fumée est
//                          allumée, au bas de sa roue, User.Taille = TailleFumee ; la flamme en marche exactement tant que l'effet du turbo est
//                          au-dessus de 0, User.Force = l'effet, à l'arrière et tournée vers l'arrière ; le glissement lissé recalculé d'après
//                          Tableau.Crissement / 255 et la force du dernier morceau ; la police posée sans fumée, trace ni turbo ; le maillage des
//                          traces sur M_TracePneu (ou le matériau du moteur) ; le flash par M_FlashPolice (ou la teinte de l'image) ; des
//                          morceaux après la sortie en glissade ; le coût remis à zéro après « préparés » (le chargement et les mises en place
//                          à part) : moins de 1 ms en moyenne et à chaque image. Bilan : Saved/Claude/T02q/effets.txt.
//   HotPoint.T02q.SansAssets : point de vigilance 4 (relecture, tâche 6) : l'essai des effets, court (monter, préparés, arrêt, glissade,
//                          flash 20 m, choc, bilan), les 5 assets comptés comme absents (UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai) :
//                          5 avertissements, aucun plantage, aucun composant Niagara demandé, traces sur le matériau du moteur, flash par la
//                          teinte de l'image (SceneColorTint), choc sans gerbe Niagara. Bilan : Saved/Claude/T02q/sans_assets.txt.
//   HotPoint.T02q.Reseau : hôte + invité dans un seul programme (50 ms par sens, 1 % de pertes), 15 voitures (l'hôte au volant d'une voiture
//                          civile, l'invité au volant d'une voiture de police arrêtée, 13 autres qui tournent en rond dont 10 polices IA) :
//                          chez l'invité, la copie de la voiture de l'hôte montre l'effet et la flamme du turbo, la fumée (frein à main tout
//                          droit depuis 140 km/h), les traces et les étincelles d'un choc (état répliqué et MulticastChoc seulement) ;
//                          gyrophares sur les 10 polices IA seulement, des deux côtés (pas sur la voiture de police de l'invité) [4.7] ;
//                          l'hôte pas ébloui par elle, modificateur du flash pour l'hôte et pas pour l'invité [4.3] ; les 13 autres
//                          lancées à 100 km/h, frein à main tout droit : le tampon de chaque machine en fait le tour sans jamais dépasser trace_morceaux, rien de
//                          créé par voiture après la première seconde (composants Niagara créés et demandés, projecteurs, halos) [4.6] ;
//                          coût des effets des 15 voitures sous 1 ms par image des deux côtés. Relecture, tâche 6 : flamme et fumée de la copie
//                          en marche pour le moteur chez l'invité (avec rendu) ; la voiture de l'invité arrêtée ne montre rien pendant le turbo
//                          et la glissade de l'hôte ; R de l'hôte vu chez l'invité (point de vigilance 5) : trace de la copie coupée, fumée
//                          éteinte, aucun morceau entre les deux places ; coût au 99e centile sous 1 ms ; la voiture de l'invité redevenue civile
//                          près d'une police IA : flash chez lui seulement (rien pour son contrôleur ni sa voiture chez l'hôte).
//                          Bilan : Saved/Claude/T02q/reseau.txt.
// Tous les noms de ce fichier commencent par HotPointT02q / FHotPointT02q : la compilation « unity » mélange les fichiers d'essai.
// Aucun essai n'écrit de .uasset, de .umap ni de CSV de Data/ ; les mesures vont dans Saved/Claude/T02q/.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "NiagaraComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "ProceduralMeshComponent.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tickable.h"
#include "UObject/PropertyPortFlags.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "HotPoint.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Effets/HotPointCameraPack.h"
#include "Vehicles/Effets/HotPointCameraPackCalcul.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/Effets/HotPointFlashPolice.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "Vehicles/Effets/HotPointTracesPneus.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"

namespace HotPointT02q
{
	/** Les colonnes (sauf la première, le nom de la ligne) de la première ligne d'un CSV */
	static TArray<FString> ColonnesDuCsv(const FString& Texte)
	{
		TArray<FString> Lignes;
		Texte.ParseIntoArrayLines(Lignes, true);
		TArray<FString> Colonnes;
		if (Lignes.Num() > 0)
		{
			Lignes[0].ParseIntoArray(Colonnes, TEXT(","), false);
			if (Colonnes.Num() > 0)
			{
				Colonnes.RemoveAt(0);
			}
		}
		return Colonnes;
	}

	/** Les champs d'une structure de ligne, par nom (ceux de FTableRowBase exclus : elle n'en a pas) */
	static TSet<FString> ChampsDeLaStructure(const UScriptStruct* Structure)
	{
		TSet<FString> Champs;
		for (TFieldIterator<FProperty> It(Structure, EFieldIterationFlags::None); It; ++It)
		{
			Champs.Add(It->GetName());
		}
		return Champs;
	}

	/**
	 * Relit un CSV comme le fait l'éditeur (CreateTableFromCSVString) et vérifie : aucun problème de lecture, les colonnes sont
	 * exactement les champs de la structure (rien d'ignoré en silence), en minuscules, et aucun texte entre guillemets.
	 */
	static void VerifierCsv(FAutomationTestBase& Essai, const TCHAR* Nom, const FString& CheminCsv, UScriptStruct* Structure)
	{
		FString Texte;
		if (!Essai.TestTrue(FString::Printf(TEXT("%s : %s se lit"), Nom, *CheminCsv), FFileHelper::LoadFileToString(Texte, *CheminCsv)))
		{
			return;
		}

		TStrongObjectPtr<UDataTable> Table(NewObject<UDataTable>(GetTransientPackage()));
		Table->RowStruct = Structure;
		const TArray<FString> Problemes = Table->CreateTableFromCSVString(Texte);
		Essai.TestEqual(FString::Printf(TEXT("%s : aucun problème de lecture (%s)"), Nom, *FString::Join(Problemes, TEXT(" ; "))), Problemes.Num(), 0);

		const TSet<FString> Champs = ChampsDeLaStructure(Structure);
		TSet<FString> Colonnes;
		bool bMinuscules = true;
		for (const FString& Colonne : ColonnesDuCsv(Texte))
		{
			Colonnes.Add(Colonne);
			bMinuscules &= Colonne.Equals(Colonne.ToLower(), ESearchCase::CaseSensitive);
		}
		Essai.TestTrue(FString::Printf(TEXT("%s : les colonnes du CSV sont exactement les champs de la structure (%d colonnes, %d champs)"), Nom, Colonnes.Num(), Champs.Num()), Colonnes.Num() == Champs.Num() && Colonnes.Includes(Champs));
		Essai.TestTrue(FString::Printf(TEXT("%s : colonnes en minuscules"), Nom), bMinuscules);
		Essai.TestFalse(FString::Printf(TEXT("%s : des nombres seulement, aucun texte entre guillemets"), Nom), Texte.Contains(TEXT("\"")));
	}

	/**
	 * Les champs dont la valeur par défaut (structure construite par le code) n'est pas celle de la ligne lue dans le CSV : les réels à
	 * 0,0001 près, les autres exactement. Vide : les valeurs par défaut du code sont bien celles de la ligne DEFAUT.
	 */
	template <typename TLigne>
	static TArray<FString> DefautsDifferents(const TLigne& Lue)
	{
		const TLigne Defaut;
		TArray<FString> Differents;
		for (TFieldIterator<FProperty> It(TLigne::StaticStruct(), EFieldIterationFlags::None); It; ++It)
		{
			bool bEgal;
			if (const FFloatProperty* Reel = CastField<FFloatProperty>(*It))
			{
				bEgal = FMath::IsNearlyEqual(Reel->GetPropertyValue_InContainer(&Defaut), Reel->GetPropertyValue_InContainer(&Lue), 1.e-4f);
			}
			else
			{
				bEgal = It->Identical_InContainer(&Defaut, &Lue);
			}
			if (!bEgal)
			{
				Differents.Add(It->GetName());
			}
		}
		return Differents;
	}

	/** Deux lignes de caméra identiques, champ pour champ */
	static bool CamerasEgales(const FHotPointLigneCameraVoiture& A, const FHotPointLigneCameraVoiture& B)
	{
		return FHotPointLigneCameraVoiture::StaticStruct()->CompareScriptStruct(&A, &B, PPF_None);
	}

	/** Une mesure : au journal (ligne « T02q … », reprise par Tools/lancer_tests.ps1 -Motif) et dans le rapport de l'essai */
	static void Ecrire(FAutomationTestBase& Essai, const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02q %s"), *Texte);
		Essai.AddInfo(Texte);
	}

	/** Les voitures du plugin sans ligne à leur nom dans le pack, qui empruntent celle d'une autre (fiche T02q, choix 4) */
	static const TCHAR* const VoituresEmpruntees[] = {
		TEXT("Cotes_Legend"), TEXT("Cotes_Phantom_Coupe"), TEXT("Cotes_Phantom_Coupe_Z"), TEXT("Cotes_Phantom_Hachi"),
		TEXT("GT86"), TEXT("car_035_Skorpion")
	};

	/** Écart permis sur une position ou un angle relu du CSV (3 décimales écrites par l'outil) [cm ou degrés] */
	static constexpr float Tolerance = 0.01f;
}

// ============================================================================================================
// Tâche 1 : les réglages (Data/CamerasVoitures.csv, Data/Effets.csv)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qTablesTest, "HotPoint.T02q.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02q;
	const FName Defaut = HotPointTableCamerasVoitures::LigneDefaut();

	// ---- chaque CSV : lecture sans problème, colonnes = champs, nombres seulement ----
	VerifierCsv(*this, TEXT("CamerasVoitures"), HotPointTableCamerasVoitures::CheminCsv(), FHotPointLigneCameraVoiture::StaticStruct());
	VerifierCsv(*this, TEXT("Effets"), HotPointTableEffets::CheminCsv(), FHotPointLigneEffets::StaticStruct());

	// ---- les effets : une ligne, DEFAUT, avec les chiffres de la fiche ----
	FHotPointLigneEffets E;
	TestEqual(TEXT("La ligne des effets s'appelle DEFAUT"), HotPointTableEffets::NomLigne(), FName(TEXT("DEFAUT")));
	if (TestTrue(TEXT("Effets : DEFAUT existe"), HotPointTableEffets::Trouver(E)))
	{
		TestEqual(TEXT("Effets : valeurs par défaut du code = ligne DEFAUT (champs différents : aucun)"), FString::Join(DefautsDifferents(E), TEXT(", ")), FString());
		TestEqual(TEXT("Champ des vues du pack 90°"), E.champ_deg, 90.f);
		TestEqual(TEXT("Champ GoPro 140°"), E.champ_gopro_deg, 140.f);
		TestEqual(TEXT("Retard du bras : 30 par s"), E.bras_retard_par_s, 30.f);
		TestEqual(TEXT("Retard du bras : rotation 6 par s"), E.bras_retard_rotation_par_s, 6.f);
		TestEqual(TEXT("Retard du bras : 60 cm au plus"), E.bras_retard_max_cm, 60.f);
		TestEqual(TEXT("Bras allongé de 75 cm à 300 km/h"), E.bras_allonge_cm, 75.f);
		TestEqual(TEXT("… à 300 km/h"), E.bras_allonge_kmh, 300.f);
		TestEqual(TEXT("Tangage des supports borné à 2°"), E.support_tangage_max_deg, 2.f);
		TestEqual(TEXT("Roulis des supports borné à 1,5°"), E.support_roulis_max_deg, 1.5f);
		TestEqual(TEXT("Secousse : force 0,5…"), E.secousse_pleine_force, 0.5f);
		TestEqual(TEXT("Secousse : … à 150 km/h"), E.secousse_pleine_kmh, 150.f);
		TestEqual(TEXT("Saut : champ × 1,1"), E.saut_champ_facteur, 1.1f);
		TestEqual(TEXT("Atterrissage : -80 cm"), E.atterrissage_hauteur_cm, -80.f);
		TestEqual(TEXT("Turbo : secousse × 1,5"), E.turbo_secousse_facteur, 1.5f);
		TestEqual(TEXT("Flou : quantité 0,2"), E.flou_quantite, 0.2f);
		TestEqual(TEXT("Flou : au plus 2 %"), E.flou_max_pct, 2.f);
		// S17 (13/11, 2e essai du créateur : « un vrai drift », avec sa fumée) : la fumée du pack (seuil 0,5, montée 0,5 par seconde) mettait
		// plus d'une seconde à s'allumer, donc après la fin d'un drift de virage ; elle est prompte : seuil 0,25, montée 2,5 par seconde
		TestEqual(TEXT("Fumée allumée au-dessus de 0,25 de glissement (S17 : fumée prompte pour le drift ; le pack : 0,5)"), E.fumee_seuil, 0.25f);
		TestEqual(TEXT("Fumée : montée 2,5 par seconde (S17 ; le pack : 0,5)"), E.fumee_montee_par_s, 2.5f);
		// S17 (13/11, demande du chef : « flou lisible, pas baveux ») : le flou de mouvement en conduite et pendant le turbo
		TestEqual(TEXT("Flou de conduite 0,15 (le moteur seul : 0,5)"), E.conduite_flou, 0.15f);
		TestEqual(TEXT("Flou du turbo 0,4"), E.turbo_flou, 0.4f);
		TestEqual(TEXT("Fumée gris clair 0,8 (Hypothèses) : rouge"), E.fumee_couleur_r, 0.8f, 1.e-4f);
		TestEqual(TEXT("Fumée gris clair 0,8 (Hypothèses) : vert"), E.fumee_couleur_v, 0.8f, 1.e-4f);
		TestEqual(TEXT("Fumée gris clair 0,8 (Hypothèses) : bleu"), E.fumee_couleur_b, 0.8f, 1.e-4f);
		TestEqual(TEXT("Traces : un morceau tous les 31,6 cm"), E.trace_pas_cm, 31.6f);
		TestEqual(TEXT("Traces : 1 000 morceaux"), E.trace_morceaux, 1000);
		TestEqual(TEXT("Traces : force = glissement - 0,3"), E.trace_retrait, 0.3f);
		TestEqual(TEXT("Étincelles : petites au-delà de 15 km/h (Hypothèses)"), E.etincelles_petites_kmh, 15.f);
		TestEqual(TEXT("Étincelles : grosses au-delà de 40 km/h (Hypothèses)"), E.etincelles_grosses_kmh, 40.f);
		TestEqual(TEXT("Gyrophares : 540°/s"), E.gyrophare_vitesse_deg_s, 540.f);
		TestEqual(TEXT("Gyrophares : cône intérieur 10°"), E.gyrophare_cone_interieur_deg, 10.f);
		TestEqual(TEXT("Gyrophares : cône extérieur 42°"), E.gyrophare_cone_exterieur_deg, 42.f);
		TestTrue(TEXT("Gyrophares : bleu #3A7BFF (STYLE.md)"), FLinearColor(E.gyrophare_couleur_r, E.gyrophare_couleur_v, E.gyrophare_couleur_b).ToFColor(false) == FColor(0x3A, 0x7B, 0xFF));
		TestEqual(TEXT("Halos : 0,25 s allumés"), E.halo_allume_s, 0.25f);
		TestEqual(TEXT("Halos : 2,0 s éteints"), E.halo_eteint_s, 2.f);
		TestEqual(TEXT("Flash : plein jusqu'à 20 m"), E.flash_plein_m, 20.f);
		TestEqual(TEXT("Flash : rien au-delà de 80 m"), E.flash_nul_m, 80.f);
	}

	// ---- les caméras : DEFAUT en premier, faite des défauts de base du pack ----
	const TArray<FName> Lignes = HotPointTableCamerasVoitures::NomsLignes();
	TestTrue(TEXT("Caméras : DEFAUT est la première ligne"), Lignes.Num() > 0 && Lignes[0] == Defaut);
	FHotPointLigneCameraVoiture D;
	FName Utilisee;
	if (TestTrue(TEXT("Caméras : DEFAUT existe"), HotPointTableCamerasVoitures::Trouver(Defaut, D, &Utilisee)))
	{
		TestEqual(TEXT("Caméras : valeurs par défaut du code = ligne DEFAUT (champs différents : aucun)"), FString::Join(DefautsDifferents(D), TEXT(", ")), FString());
		TestEqual(TEXT("DEFAUT : bras 450 cm (base)"), D.bras_poursuite_cm, 450.f);
		TestEqual(TEXT("DEFAUT : pivot du bras x 0 (base)"), D.bras_x_cm, 0.f);
		TestEqual(TEXT("DEFAUT : pivot du bras z 115 (base)"), D.bras_z_cm, 115.f);
		TestEqual(TEXT("DEFAUT : tangage du bras -7° (base)"), D.bras_tangage_deg, -7.f);
		TestEqual(TEXT("DEFAUT : yeux x 0 (base)"), D.yeux_x_cm, 0.f);
		TestEqual(TEXT("DEFAUT : yeux y 30 (base)"), D.yeux_y_cm, 30.f);
		TestEqual(TEXT("DEFAUT : yeux z 100 (base)"), D.yeux_z_cm, 100.f);
		TestEqual(TEXT("DEFAUT : support avant x 140 (base)"), D.capot_x_cm, 140.f);
		TestEqual(TEXT("DEFAUT : support avant z 90 (base)"), D.capot_z_cm, 90.f);
	}

	// ---- les voitures du plugin : 56 par leur nom exact, 6 par emprunt, aucune autre ligne ----
	const TArray<FHotPointVoitureDVKInfo> Voitures = HotPointVoitureDVK::ListerVoitures();
	// 13/11 au soir : 87 (80 jusqu'au 13/11 matin ; 7 voitures ajoutées dans la journée par la session des voitures)
	TestEqual(TEXT("Le plugin sait construire 87 voitures"), Voitures.Num(), 87);
	TSet<FName> DuPlugin;
	int32 Exactes = 0, Empruntees = 0;
	for (const FHotPointVoitureDVKInfo& Voiture : Voitures)
	{
		DuPlugin.Add(Voiture.Ligne);
		if (!Lignes.Contains(Voiture.Ligne))
		{
			continue;
		}
		bool bEmpruntee = false;
		for (const TCHAR* Nom : VoituresEmpruntees)
		{
			bEmpruntee |= Voiture.Ligne == FName(Nom);
		}
		++(bEmpruntee ? Empruntees : Exactes);
	}
	TestEqual(TEXT("56 voitures du plugin trouvées par leur nom exact"), Exactes, 56);
	TestEqual(TEXT("6 voitures du plugin trouvées par emprunt"), Empruntees, 6);
	for (const FName& Ligne : Lignes)
	{
		TestTrue(FString::Printf(TEXT("La ligne %s est DEFAUT ou une voiture du plugin"), *Ligne.ToString()), Ligne == Defaut || DuPlugin.Contains(Ligne));
	}

	// ---- les emprunts : la ligne de la voiture prêteuse ----
	FHotPointLigneCameraVoiture A, B;
	if (HotPointTableCamerasVoitures::Trouver(TEXT("GT86"), A) && HotPointTableCamerasVoitures::Trouver(TEXT("car_052"), B))
	{
		TestTrue(TEXT("GT86 = la ligne de car_052"), CamerasEgales(A, B));
	}
	if (HotPointTableCamerasVoitures::Trouver(TEXT("car_035_Skorpion"), A) && HotPointTableCamerasVoitures::Trouver(TEXT("car_035"), B))
	{
		TestTrue(TEXT("car_035_Skorpion = la ligne de car_035"), CamerasEgales(A, B));
	}
	if (TestTrue(TEXT("Cotes_Phantom_Coupe a sa ligne"), HotPointTableCamerasVoitures::Trouver(TEXT("Cotes_Phantom_Coupe"), A, &Utilisee) && Utilisee == FName(TEXT("Cotes_Phantom_Coupe"))))
	{
		// la ligne Cotes_Phantom_Coupe du pack : yeux (-18 ; 29,2 ; 109), bras 420 / 550 / 252
		TestEqual(TEXT("Cotes_Phantom_Coupe : yeux x -18 (Cotes_Phantom_Coupe)"), A.yeux_x_cm, -18.f, Tolerance);
		TestEqual(TEXT("Cotes_Phantom_Coupe : yeux y 29,2"), A.yeux_y_cm, 29.2f, Tolerance);
		TestEqual(TEXT("Cotes_Phantom_Coupe : yeux z 109"), A.yeux_z_cm, 109.f, Tolerance);
		TestEqual(TEXT("Cotes_Phantom_Coupe : bras fixe 420"), A.bras_fixe_cm, 420.f, Tolerance);
		TestEqual(TEXT("Cotes_Phantom_Coupe : bras éloigné 550"), A.bras_eloigne_cm, 550.f, Tolerance);
		TestEqual(TEXT("Cotes_Phantom_Coupe : bras GoPro 252"), A.bras_gopro_cm, 252.f, Tolerance);
	}

	// ---- Thunderbolt_T40, la voiture de départ : sa ligne du pack ----
	FHotPointLigneCameraVoiture T;
	if (TestTrue(TEXT("Thunderbolt_T40 a sa ligne"), HotPointTableCamerasVoitures::Trouver(TEXT("Thunderbolt_T40"), T, &Utilisee) && Utilisee == FName(TEXT("Thunderbolt_T40"))))
	{
		// cameras_par_voiture.csv
		TestEqual(TEXT("T40 : yeux x -20"), T.yeux_x_cm, -20.f, Tolerance);
		TestEqual(TEXT("T40 : yeux y 22"), T.yeux_y_cm, 22.f, Tolerance);
		TestEqual(TEXT("T40 : yeux z 95"), T.yeux_z_cm, 95.f, Tolerance);
		TestEqual(TEXT("T40 : tangage des yeux -4°"), T.yeux_tangage_deg, -4.f, Tolerance);
		TestEqual(TEXT("T40 : tableau de bord 25"), T.yeux_tableau_avance_cm, 25.f, Tolerance);
		TestEqual(TEXT("T40 : pivot du bras x 1"), T.bras_x_cm, 1.f, Tolerance);
		TestEqual(TEXT("T40 : pivot du bras z 125"), T.bras_z_cm, 125.f, Tolerance);
		TestEqual(TEXT("T40 : bras fixe 435"), T.bras_fixe_cm, 435.f, Tolerance);
		TestEqual(TEXT("T40 : bras éloigné 510"), T.bras_eloigne_cm, 510.f, Tolerance);
		TestEqual(TEXT("T40 : bras GoPro 270"), T.bras_gopro_cm, 270.f, Tolerance);
		TestEqual(TEXT("T40 : hauteur GoPro -8"), T.bras_gopro_hauteur_cm, -8.f, Tolerance);
		TestEqual(TEXT("T40 : hauteur éloignée 6"), T.bras_eloigne_hauteur_cm, 6.f, Tolerance);
		TestEqual(TEXT("T40 : capot x 105"), T.capot_x_cm, 105.f, Tolerance);
		TestEqual(TEXT("T40 : capot z 110"), T.capot_z_cm, 110.f, Tolerance);
		TestEqual(TEXT("T40 : toit x -150"), T.toit_x_cm, -150.f, Tolerance);
		TestEqual(TEXT("T40 : toit z 30"), T.toit_z_cm, 30.f, Tolerance);
		TestEqual(TEXT("T40 : bas de caisse x -115 (vecteur découpé)"), T.bas_caisse_x_cm, -115.f, Tolerance);
		TestEqual(TEXT("T40 : bas de caisse y 120"), T.bas_caisse_y_cm, 120.f, Tolerance);
		TestEqual(TEXT("T40 : bas de caisse z -40"), T.bas_caisse_z_cm, -40.f, Tolerance);
		// Thunderbolt_T40A_Config.json seulement (champs oubliés par le CSV du pack)
		TestEqual(TEXT("T40 : tangage du bras -4° (Config)"), T.bras_tangage_deg, -4.f, Tolerance);
		TestEqual(TEXT("T40 : inclinaison fixe 1° (Config)"), T.bras_fixe_inclinaison_deg, 1.f, Tolerance);
		TestEqual(TEXT("T40 : inclinaison éloignée -4° (Config)"), T.bras_eloigne_inclinaison_deg, -4.f, Tolerance);
		TestEqual(TEXT("T40 : inclinaison GoPro -6° (Config)"), T.bras_gopro_inclinaison_deg, -6.f, Tolerance);
		// cellules vides : défaut de base (bras de la vue poursuite) et valeur la plus fréquente (pare-chocs)
		TestEqual(TEXT("T40 : bras poursuite 450 (vide : base)"), T.bras_poursuite_cm, 450.f, Tolerance);
		TestEqual(TEXT("T40 : pare-chocs = DEFAUT (vide : le plus fréquent du pack)"), T.pare_chocs_x_cm * 10000.f + T.pare_chocs_y_cm * 100.f + T.pare_chocs_z_cm, D.pare_chocs_x_cm * 10000.f + D.pare_chocs_y_cm * 100.f + D.pare_chocs_z_cm, Tolerance);
	}

	// ---- une voiture aux cellules vides (car_001 : pivot du bras, bras fixe et capot non écrits) ----
	if (TestTrue(TEXT("car_001 a sa ligne"), HotPointTableCamerasVoitures::Trouver(TEXT("car_001"), A, &Utilisee) && Utilisee == FName(TEXT("car_001"))))
	{
		TestEqual(TEXT("car_001 : yeux x -26,778 (pack)"), A.yeux_x_cm, -26.778f, Tolerance);
		TestEqual(TEXT("car_001 : yeux z 111,383 (pack)"), A.yeux_z_cm, 111.383f, Tolerance);
		TestEqual(TEXT("car_001 : toit x -140 (pack)"), A.toit_x_cm, -140.f, Tolerance);
		TestEqual(TEXT("car_001 : pivot du bras x 0 (vide : base)"), A.bras_x_cm, 0.f, Tolerance);
		TestEqual(TEXT("car_001 : pivot du bras z 115 (vide : base)"), A.bras_z_cm, 115.f, Tolerance);
		TestEqual(TEXT("car_001 : capot x 140 (vide : base)"), A.capot_x_cm, 140.f, Tolerance);
		TestEqual(TEXT("car_001 : capot z 90 (vide : base)"), A.capot_z_cm, 90.f, Tolerance);
		TestEqual(TEXT("car_001 : bras fixe = DEFAUT (vide : le plus fréquent du pack)"), A.bras_fixe_cm, D.bras_fixe_cm, Tolerance);
	}

	// ---- une voiture absente du fichier : DEFAUT, sans rien au journal (une erreur ferait échouer l'essai) ----
	if (TestTrue(TEXT("car_058 (sans ligne dans le pack) : une ligne est rendue"), HotPointTableCamerasVoitures::Trouver(TEXT("car_058"), A, &Utilisee)))
	{
		TestEqual(TEXT("car_058 : la ligne DEFAUT a servi"), Utilisee, Defaut);
		TestTrue(TEXT("car_058 : = DEFAUT"), CamerasEgales(A, D));
	}
	TestTrue(TEXT("Aucun nom : DEFAUT"), HotPointTableCamerasVoitures::Trouver(NAME_None, A, &Utilisee) && Utilisee == Defaut);

	Ecrire(*this, FString::Printf(TEXT("Tables : CamerasVoitures %d lignes (DEFAUT, %d voitures du plugin par leur nom exact, %d par emprunt), %d colonnes ; Effets %d colonnes"),
		Lignes.Num(), Exactes, Empruntees, ChampsDeLaStructure(FHotPointLigneCameraVoiture::StaticStruct()).Num(), ChampsDeLaStructure(FHotPointLigneEffets::StaticStruct()).Num()));
	return true;
}

// ============================================================================================================
// Tâche 2 : les calculs purs (caméras et effets du pack), sans monde
// ============================================================================================================

namespace HotPointT02q
{
	/** Les pas des essais Logique : le jeu à 30, 60 et 144 images par seconde */
	static const float PasLogique[3] = { 1.f / 30.f, 1.f / 60.f, 1.f / 144.f };
	static const int32 ImagesLogique[3] = { 30, 60, 144 };

	/** Une image à 60 i/s, le pas des essais de caméra qui ne dépendent pas de la cadence [s] */
	static constexpr float Pas60 = 1.f / 60.f;

	/** km/h vers cm/s */
	static constexpr float CmSParKmh = 1.f / 0.036f;

	/** Les lignes des essais Logique : DEFAUT de Data/Effets.csv, Thunderbolt_T40 (la voiture de départ) et DEFAUT de Data/CamerasVoitures.csv */
	static bool ReglagesLogique(FAutomationTestBase& Essai, FHotPointLigneEffets& E, FHotPointLigneCameraVoiture& T40, FHotPointLigneCameraVoiture& Defaut)
	{
		FName Utilisee;
		const bool bEffets = Essai.TestTrue(TEXT("La ligne DEFAUT de Data/Effets.csv se lit"), HotPointTableEffets::Trouver(E));
		const bool bT40 = Essai.TestTrue(TEXT("La ligne Thunderbolt_T40 de Data/CamerasVoitures.csv se lit"),
			HotPointTableCamerasVoitures::Trouver(TEXT("Thunderbolt_T40"), T40, &Utilisee) && Utilisee == FName(TEXT("Thunderbolt_T40")));
		const bool bDefaut = Essai.TestTrue(TEXT("La ligne DEFAUT de Data/CamerasVoitures.csv se lit"),
			HotPointTableCamerasVoitures::Trouver(HotPointTableCamerasVoitures::LigneDefaut(), Defaut));
		return bEffets && bT40 && bDefaut;
	}

	/** Les vues du pack (sans la 20/20), dans l'ordre de la touche C (fiche T02q, choix 2) */
	static const EHotPointVueCamera VuesDuPack[] = {
		EHotPointVueCamera::Poursuite, EHotPointVueCamera::PoursuiteFixe, EHotPointVueCamera::Eloignee, EHotPointVueCamera::GoPro,
		EHotPointVueCamera::BasDeCaisse, EHotPointVueCamera::PareChocs, EHotPointVueCamera::Capot, EHotPointVueCamera::Toit,
		EHotPointVueCamera::TableauDeBord, EHotPointVueCamera::Yeux
	};

	/** Une vue à l'arrêt attendue, dans le repère de la voiture : place [cm] et tangage [degrés] */
	struct FHotPointT02qVueAttendue
	{
		EHotPointVueCamera Vue;
		FVector Place;
		float TangageDeg;
	};

	/**
	 * Thunderbolt_T40 à l'arrêt, calculé à la main depuis sa ligne de Data/CamerasVoitures.csv : pivot du bras (1 ; 0 ; 125), tangage du
	 * bras -4° (cos 4° = 0,9975641, sin 4° = 0,0697565), bras 450 / 435 / 510 / 270 cm, hauteurs au bout du bras 0 / 0 / 6 / -8 cm le long
	 * du haut du bras, inclinaisons 0 / 1 / -4 / -6° ; capot (105 ; 0 ; 110) ; toit -150 / 30 ; pare-chocs (60 ; 0 ; -30) ; bas de caisse
	 * (-115 ; 120 ; -40) ; yeux (-20 ; 22 ; 95), tangage -4°, tableau de bord +25 / +1
	 */
	static const FHotPointT02qVueAttendue AttenduT40[] = {
		{ EHotPointVueCamera::Poursuite, FVector(-447.904, 0.0, 156.390), -4.f },
		{ EHotPointVueCamera::PoursuiteFixe, FVector(-432.940, 0.0, 155.344), -3.f },
		{ EHotPointVueCamera::Eloignee, FVector(-507.339, 0.0, 166.561), -8.f },
		{ EHotPointVueCamera::GoPro, FVector(-268.900, 0.0, 135.854), -10.f },
		{ EHotPointVueCamera::BasDeCaisse, FVector(-10.0, 120.0, 70.0), 0.f },
		{ EHotPointVueCamera::PareChocs, FVector(165.0, 0.0, 80.0), 0.f },
		{ EHotPointVueCamera::Capot, FVector(105.0, 0.0, 110.0), 0.f },
		{ EHotPointVueCamera::Toit, FVector(-45.0, 0.0, 140.0), 0.f },
		{ EHotPointVueCamera::TableauDeBord, FVector(5.0, 22.0, 96.0), -4.f },
		{ EHotPointVueCamera::Yeux, FVector(-20.0, 22.0, 95.0), -4.f }
	};

	/** Place au bout du bras d'une ligne : pivot + vers l'arrière le long du bras (Longueur) + le long du haut du bras (Hauteur), écrite ici à la main */
	static FVector PlaceBras(const FHotPointLigneCameraVoiture& C, float Longueur, float Hauteur)
	{
		const double P = FMath::DegreesToRadians(static_cast<double>(C.bras_tangage_deg));
		const FVector Arriere(-FMath::Cos(P), 0.0, -FMath::Sin(P));
		const FVector Haut(-FMath::Sin(P), 0.0, FMath::Cos(P));
		return FVector(C.bras_x_cm, 0.f, C.bras_z_cm) + Arriere * Longueur + Haut * Hauteur;
	}

	/** La place à l'arrêt attendue d'une vue, écrite ici depuis les champs de la ligne (sans passer par le calcul essayé) */
	static FVector PlaceAttendue(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C)
	{
		const FVector Capot(C.capot_x_cm, 0.f, C.capot_z_cm);
		const FVector Yeux(C.yeux_x_cm, C.yeux_y_cm, C.yeux_z_cm);
		switch (Vue)
		{
		case EHotPointVueCamera::Poursuite: return PlaceBras(C, C.bras_poursuite_cm, 0.f);
		case EHotPointVueCamera::PoursuiteFixe: return PlaceBras(C, C.bras_fixe_cm, C.bras_fixe_hauteur_cm);
		case EHotPointVueCamera::Eloignee: return PlaceBras(C, C.bras_eloigne_cm, C.bras_eloigne_hauteur_cm);
		case EHotPointVueCamera::GoPro: return PlaceBras(C, C.bras_gopro_cm, C.bras_gopro_hauteur_cm);
		case EHotPointVueCamera::BasDeCaisse: return Capot + FVector(C.bas_caisse_x_cm, C.bas_caisse_y_cm, C.bas_caisse_z_cm);
		case EHotPointVueCamera::PareChocs: return Capot + FVector(C.pare_chocs_x_cm, C.pare_chocs_y_cm, C.pare_chocs_z_cm);
		case EHotPointVueCamera::Capot: return Capot;
		case EHotPointVueCamera::Toit: return Capot + FVector(C.toit_x_cm, 0.f, C.toit_z_cm);
		case EHotPointVueCamera::TableauDeBord: return Yeux + FVector(C.yeux_tableau_avance_cm, 0.f, C.yeux_tableau_hauteur_cm);
		case EHotPointVueCamera::Yeux: return Yeux;
		default: return FVector::ZeroVector;
		}
	}

	/** Le tangage à l'arrêt attendu d'une vue [degrés], écrit ici depuis les champs de la ligne */
	static float TangageAttendu(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C)
	{
		switch (Vue)
		{
		case EHotPointVueCamera::Poursuite: return C.bras_tangage_deg;
		case EHotPointVueCamera::PoursuiteFixe: return C.bras_tangage_deg + C.bras_fixe_inclinaison_deg;
		case EHotPointVueCamera::Eloignee: return C.bras_tangage_deg + C.bras_eloigne_inclinaison_deg;
		case EHotPointVueCamera::GoPro: return C.bras_tangage_deg + C.bras_gopro_inclinaison_deg;
		case EHotPointVueCamera::Yeux:
		case EHotPointVueCamera::TableauDeBord: return C.yeux_tangage_deg;
		default: return C.capot_tangage_deg;
		}
	}

	/** Une image de la vue Vue */
	static FHotPointVueCalculee Image(EHotPointVueCamera Vue, const FHotPointEtatVoitureCamera& Etat, const FHotPointLigneCameraVoiture& C, const FHotPointLigneEffets& E,
		float Dt, FHotPointCameraPackLisse& Lisse)
	{
		FHotPointVueCalculee Sortie;
		HotPointCameraPackCalcul::CalculerVue(Vue, Etat, C, E, Dt, Lisse, Sortie);
		return Sortie;
	}

	/** Une voiture arrêtée, posée en Lieu avec l'orientation Rotation */
	static FHotPointEtatVoitureCamera VoitureArretee(const FRotator& Rotation, const FVector& Lieu)
	{
		FHotPointEtatVoitureCamera Etat;
		Etat.Repere = FTransform(Rotation, Lieu);
		return Etat;
	}

	/** La voiture avance d'une image à sa vitesse */
	static void Deplacer(FHotPointEtatVoitureCamera& Etat, float Dt)
	{
		Etat.Repere.AddToTranslation(Etat.VitesseMonde * Dt);
	}

	/** Un point du monde dans le repère de la voiture [cm] */
	static FVector Locale(const FHotPointEtatVoitureCamera& Etat, const FVector& Lieu)
	{
		return Etat.Repere.InverseTransformPositionNoScale(Lieu);
	}

	/** Une orientation du monde dans le repère de la voiture */
	static FRotator RotationLocale(const FHotPointEtatVoitureCamera& Etat, const FRotator& Rotation)
	{
		return (Etat.Repere.GetRotation().Inverse() * FQuat(Rotation)).Rotator();
	}

	/** Le plus grand écart d'angle entre deux orientations, axe par axe [degrés] */
	static double EcartAngle(const FRotator& A, const FRotator& B)
	{
		return FMath::Max3(FMath::Abs(FMath::FindDeltaAngleDegrees(A.Pitch, B.Pitch)), FMath::Abs(FMath::FindDeltaAngleDegrees(A.Yaw, B.Yaw)),
			FMath::Abs(FMath::FindDeltaAngleDegrees(A.Roll, B.Roll)));
	}

	/** Le plus grand écart entre deux vecteurs, axe par axe */
	static double EcartAxes(const FVector& A, const FVector& B)
	{
		const FVector D = (A - B).GetAbs();
		return D.GetMax();
	}

	/** Le point de vue n'a rien d'infini ni de NaN */
	static bool PointDeVueSain(const FHotPointVueCalculee& Vue)
	{
		return !Vue.Lieu.ContainsNaN() && !Vue.Rotation.ContainsNaN() && !Vue.OrigineSonde.ContainsNaN() && FMath::IsFinite(Vue.ChampDeg)
			&& FMath::Abs(Vue.Lieu.X) < 1.e9 && FMath::Abs(Vue.Lieu.Y) < 1.e9 && FMath::Abs(Vue.Lieu.Z) < 1.e9;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qLogiqueCamerasTest, "HotPoint.T02q.Logique.Cameras", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qLogiqueCamerasTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02q;
	using namespace HotPointCameraPackCalcul;
	FHotPointLigneEffets E;
	FHotPointLigneCameraVoiture T40, Defaut;
	if (!ReglagesLogique(*this, E, T40, Defaut))
	{
		return true;
	}

	// ---- la touche C : les 10 vues du pack dans l'ordre de la fiche, puis la 20/20 au 11e appui ----
	{
		TestEqual(TEXT("11 vues, la 20/20 comprise"), NombreVues, 11);
		EHotPointVueCamera Vue = EHotPointVueCamera::VingtSurVingt;
		bool bOrdre = true;
		TSet<FString> Noms;
		Noms.Add(FString(NomVue(Vue)));
		for (int32 Appui = 0; Appui < static_cast<int32>(UE_ARRAY_COUNT(VuesDuPack)); ++Appui)
		{
			Vue = VueSuivante(Vue);
			bOrdre &= Vue == VuesDuPack[Appui];
			Noms.Add(FString(NomVue(Vue)));
		}
		TestTrue(TEXT("C : 20/20 → poursuite → poursuite fixe → éloignée → GoPro → bas de caisse → pare-chocs → capot → toit → tableau de bord → yeux"), bOrdre);
		TestTrue(TEXT("C : le 11e appui revient à la 20/20"), VueSuivante(Vue) == EHotPointVueCamera::VingtSurVingt);
		TestEqual(TEXT("11 noms différents pour l'écran"), Noms.Num(), 11);
		TestTrue(TEXT("Vues du bras : poursuite, poursuite fixe, éloignée, GoPro seulement"), EstVueDuBras(EHotPointVueCamera::Poursuite) && EstVueDuBras(EHotPointVueCamera::PoursuiteFixe)
			&& EstVueDuBras(EHotPointVueCamera::Eloignee) && EstVueDuBras(EHotPointVueCamera::GoPro) && !EstVueDuBras(EHotPointVueCamera::Capot)
			&& !EstVueDuBras(EHotPointVueCamera::Yeux) && !EstVueDuBras(EHotPointVueCamera::VingtSurVingt));
	}

	// ---- la 20/20 n'est pas calculée ici, et rien ne traîne après elle ----
	{
		FHotPointCameraPackLisse Lisse;
		const FHotPointEtatVoitureCamera Etat;
		Image(EHotPointVueCamera::Capot, Etat, T40, E, Pas60, Lisse);
		FHotPointVueCalculee Sortie;
		Sortie.ChampDeg = -1.f;
		TestFalse(TEXT("20/20 : CalculerVue ne calcule rien (la caméra 20/20 garde la vue)"), CalculerVue(EHotPointVueCamera::VingtSurVingt, Etat, T40, E, Pas60, Lisse, Sortie));
		TestTrue(TEXT("20/20 : le point de vue n'est pas touché"), Sortie.ChampDeg == -1.f);
		TestFalse(TEXT("20/20 : l'état lissé est remis à zéro (aucune secousse ni retard qui traîne)"), Lisse.bInitialise);
		TestTrue(TEXT("20/20 : aucune place du pack"), PlaceAuReposLocale(EHotPointVueCamera::VingtSurVingt, T40).IsZero());
	}

	// ---- Thunderbolt_T40 à l'arrêt : sa ligne, calculée à la main ----
	for (const FHotPointT02qVueAttendue& Attendu : AttenduT40)
	{
		const FVector Place = PlaceAuReposLocale(Attendu.Vue, T40);
		const FRotator Rotation = RotationAuReposLocale(Attendu.Vue, T40);
		TestTrue(FString::Printf(TEXT("T40, %s : place à l'arrêt (%.3f ; %.3f ; %.3f) cm, attendu (%.3f ; %.3f ; %.3f) ± 0,01"), NomVue(Attendu.Vue), Place.X, Place.Y, Place.Z,
			Attendu.Place.X, Attendu.Place.Y, Attendu.Place.Z), FVector::Dist(Place, Attendu.Place) <= 0.01);
		TestTrue(FString::Printf(TEXT("T40, %s : orientation (%.3f ; %.3f ; %.3f)°, attendu tangage %.1f°, ni lacet ni roulis"), NomVue(Attendu.Vue), Rotation.Pitch, Rotation.Yaw, Rotation.Roll,
			Attendu.TangageDeg), FMath::Abs(Rotation.Pitch - Attendu.TangageDeg) <= 0.001 && FMath::Abs(Rotation.Yaw) <= 0.001 && FMath::Abs(Rotation.Roll) <= 0.001);
		const float ChampAttendu = Attendu.Vue == EHotPointVueCamera::GoPro ? 140.f : 90.f;
		TestTrue(FString::Printf(TEXT("%s : champ %.1f°, attendu %.0f° (fiche)"), NomVue(Attendu.Vue), ChampDeg(Attendu.Vue, E), ChampAttendu), FMath::Abs(ChampDeg(Attendu.Vue, E) - ChampAttendu) <= 0.001f);
	}

	// ---- DEFAUT : chaque vue = les champs de sa ligne ----
	for (const EHotPointVueCamera Vue : VuesDuPack)
	{
		const FVector Place = PlaceAuReposLocale(Vue, Defaut);
		const FVector Attendue = PlaceAttendue(Vue, Defaut);
		TestTrue(FString::Printf(TEXT("DEFAUT, %s : place (%.2f ; %.2f ; %.2f), attendu (%.2f ; %.2f ; %.2f)"), NomVue(Vue), Place.X, Place.Y, Place.Z, Attendue.X, Attendue.Y, Attendue.Z),
			FVector::Dist(Place, Attendue) <= 0.01);
		TestTrue(FString::Printf(TEXT("DEFAUT, %s : tangage %.2f°, attendu %.2f°"), NomVue(Vue), RotationAuReposLocale(Vue, Defaut).Pitch, TangageAttendu(Vue, Defaut)),
			FMath::Abs(RotationAuReposLocale(Vue, Defaut).Pitch - TangageAttendu(Vue, Defaut)) <= 0.001);
	}

	// ---- chaque vue à l'arrêt, voiture posée à trois endroits (dont penchée de 5°) : la place de sa ligne, le champ du pack ----
	{
		const FHotPointEtatVoitureCamera Poses[] = {
			VoitureArretee(FRotator::ZeroRotator, FVector::ZeroVector),
			VoitureArretee(FRotator(0.f, 37.f, 0.f), FVector(1000.f, -500.f, 30.f)),
			VoitureArretee(FRotator(5.f, -120.f, 0.f), FVector(-2000.f, 300.f, 450.f))
		};
		const FHotPointLigneCameraVoiture* LignesEssayees[] = { &T40, &Defaut };
		double PirePlace = 0.0, PireAngle = 0.0, PireRalenti = 0.0, PireChamp = 0.0, PireSonde = 0.0;
		bool bRalentiVu = false;
		for (const FHotPointLigneCameraVoiture* Ligne : LignesEssayees)
		{
			for (const FHotPointEtatVoitureCamera& Pose : Poses)
			{
				for (const EHotPointVueCamera Vue : VuesDuPack)
				{
					FHotPointCameraPackLisse Lisse;
					const FVector Attendue = PlaceAttendue(Vue, *Ligne);
					const FRotator RotationAttendue(TangageAttendu(Vue, *Ligne), 0.f, 0.f);
					const FVector SondeAttendue = EstVueDuBras(Vue) ? FVector(Ligne->bras_x_cm, 0.f, Ligne->bras_z_cm) : FVector(0.0, 0.0, Attendue.Z);
					double EcartRotation = 0.0;
					for (int32 Numero = 0; Numero < 90; ++Numero)
					{
						const FHotPointVueCalculee Sortie = Image(Vue, Pose, *Ligne, E, Pas60, Lisse);
						PirePlace = FMath::Max(PirePlace, FVector::Dist(Locale(Pose, Sortie.Lieu), Attendue));
						EcartRotation = FMath::Max(EcartRotation, EcartAngle(RotationLocale(Pose, Sortie.Rotation), RotationAttendue));
						PireChamp = FMath::Max(PireChamp, static_cast<double>(FMath::Abs(Sortie.ChampDeg - ChampDeg(Vue, E))));
						PireSonde = FMath::Max(PireSonde, FVector::Dist(Locale(Pose, Sortie.OrigineSonde), SondeAttendue));
					}
					if (ForceRalenti(Vue, 0.f, E) > 0.f)
					{
						PireRalenti = FMath::Max(PireRalenti, EcartRotation);
						bRalentiVu |= EcartRotation > 0.01;
					}
					else
					{
						PireAngle = FMath::Max(PireAngle, EcartRotation);
					}
				}
			}
		}
		Ecrire(*this, FString::Printf(TEXT("Logique : vues à l'arrêt (T40 et DEFAUT, 3 poses, 1,5 s) : place à %.4f cm au pire, orientation %.4f° (ralenti : %.3f°), champ %.4f°, sonde %.4f cm"),
			PirePlace, PireAngle, PireRalenti, PireChamp, PireSonde));
		TestTrue(FString::Printf(TEXT("Chaque vue à l'arrêt : la place de sa ligne à %.4f cm (au plus 0,05)"), PirePlace), PirePlace <= 0.05);
		TestTrue(FString::Printf(TEXT("Chaque vue à l'arrêt sans secousse du ralenti : l'orientation de sa ligne à %.4f° (au plus 0,01)"), PireAngle), PireAngle <= 0.01);
		TestTrue(FString::Printf(TEXT("Poursuite et éloignée à l'arrêt : secousse du ralenti de %.3f° au plus par axe (au plus %.2f°)"), PireRalenti, E.secousse_ralenti_rotation_deg),
			PireRalenti <= E.secousse_ralenti_rotation_deg + 0.01f);
		TestTrue(TEXT("Poursuite et éloignée à l'arrêt : la secousse du ralenti se voit"), bRalentiVu);
		TestTrue(FString::Printf(TEXT("Champ du pack (90°, GoPro 140°) à %.4f° près"), PireChamp), PireChamp <= 0.001);
		TestTrue(FString::Printf(TEXT("Origine de la sonde anti-mur (pivot du bras, ou axe de la voiture à la hauteur de la caméra) à %.4f cm"), PireSonde), PireSonde <= 0.05);
	}

	// ---- vue poursuite : le bras s'allonge avec la vitesse (courbe en S) ----
	{
		const float A0 = AllongementBrasCm(0.f, E);
		const float A150 = AllongementBrasCm(150.f, E);
		const float A300 = AllongementBrasCm(300.f, E);
		Ecrire(*this, FString::Printf(TEXT("Logique : bras de poursuite allongé de %.3f / %.3f / %.3f cm à 0 / 150 / 300 km/h"), A0, A150, A300));
		TestTrue(FString::Printf(TEXT("Bras : + %.3f cm à 0 km/h (0)"), A0), FMath::Abs(A0) <= 0.001f);
		TestTrue(FString::Printf(TEXT("Bras : + %.3f cm à 150 km/h (37,5 ± 2)"), A150), FMath::Abs(A150 - 37.5f) <= 2.f);
		TestTrue(FString::Printf(TEXT("Bras : + %.3f cm à 300 km/h (75 ± 1)"), A300), FMath::Abs(A300 - 75.f) <= 1.f);
		// point [2.3] : une courbe en S, pas une ligne droite : à 75 km/h (le quart), Hermite avec les pentes du pack, écrit ici à la main
		// (bases h10, h01, h11 au quart : 0,140625 ; 0,15625 ; -0,046875) : environ 12,02 cm ; une ligne droite donnerait 18,75
		{
			const double Quart = 75.0 / E.bras_allonge_kmh;
			const double H10 = Quart * Quart * Quart - 2.0 * Quart * Quart + Quart;
			const double H01 = -2.0 * Quart * Quart * Quart + 3.0 * Quart * Quart;
			const double H11 = Quart * Quart * Quart - Quart * Quart;
			const double A75Attendu = H10 * E.bras_allonge_tangente_debut * E.bras_allonge_kmh + H01 * E.bras_allonge_cm + H11 * E.bras_allonge_tangente_fin * E.bras_allonge_kmh;
			const double Ligne75 = Quart * E.bras_allonge_cm;
			const float A75 = AllongementBrasCm(75.f, E);
			Ecrire(*this, FString::Printf(TEXT("Logique : bras à 75 km/h : + %.3f cm (Hermite du pack %.3f ; une ligne droite %.2f)"), A75, A75Attendu, Ligne75));
			TestTrue(FString::Printf(TEXT("Bras : + %.3f cm à 75 km/h (courbe en S du pack : %.2f ± 0,5 ; une ligne droite : %.2f)"), A75, A75Attendu, Ligne75),
				FMath::Abs(A75 - A75Attendu) <= 0.5 && FMath::Abs(A75Attendu - 12.02) <= 0.05 && FMath::Abs(A75 - Ligne75) > 2.0);
		}
		TestTrue(TEXT("Bras : plein au-delà de 300 km/h"), FMath::Abs(AllongementBrasCm(450.f, E) - A300) <= 0.001f);
		TestTrue(TEXT("Bras : le même en marche arrière"), FMath::Abs(AllongementBrasCm(-150.f, E) - A150) <= 0.001f);
		bool bMonte = true;
		for (int32 Kmh = 0; Kmh < 300; ++Kmh)
		{
			bMonte &= AllongementBrasCm(static_cast<float>(Kmh + 1), E) >= AllongementBrasCm(static_cast<float>(Kmh), E) - 1.e-4f;
		}
		TestTrue(TEXT("Bras : l'allongement ne fait que monter de 0 à 300 km/h"), bMonte);

		// à 150 km/h : le pivot suit en retard (au plus bras_retard_max_cm), le bras a sa longueur allongée
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		Etat.VitesseMonde = FVector(150.f * CmSParKmh, 0.f, 0.f);
		double PireRetard = 0.0, DernierRetard = 0.0, PireLongueur = 0.0;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			if (Numero > 0)
			{
				Deplacer(Etat, Pas60);
			}
			const FHotPointVueCalculee Sortie = Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse);
			const FVector PivotVrai = Etat.Repere.TransformPositionNoScale(FVector(T40.bras_x_cm, 0.f, T40.bras_z_cm));
			DernierRetard = FVector::Dist(Sortie.OrigineSonde, PivotVrai);
			PireRetard = FMath::Max(PireRetard, DernierRetard);
			if (Numero >= 60)
			{
				PireLongueur = FMath::Max(PireLongueur, FMath::Abs(FVector::Dist(Sortie.Lieu, Sortie.OrigineSonde) - (T40.bras_poursuite_cm + A150)));
			}
		}
		Ecrire(*this, FString::Printf(TEXT("Logique : poursuite à 150 km/h : pivot en retard de %.2f cm (au pire %.2f), bras de %.2f cm à %.3f cm près"), DernierRetard, PireRetard,
			T40.bras_poursuite_cm + A150, PireLongueur));
		TestTrue(FString::Printf(TEXT("Poursuite à 150 km/h : le pivot jamais plus de %.0f cm en retard (%.2f)"), E.bras_retard_max_cm, PireRetard), PireRetard <= E.bras_retard_max_cm + 0.01f);
		TestTrue(FString::Printf(TEXT("Poursuite à 150 km/h : retard plein (%.2f cm, borné à %.0f)"), DernierRetard, E.bras_retard_max_cm), DernierRetard >= E.bras_retard_max_cm - 0.5f);
		TestTrue(FString::Printf(TEXT("Poursuite à 150 km/h : bras de %.1f + %.1f cm, à %.3f cm près (secousses comprises, au plus 0,3)"), T40.bras_poursuite_cm, A150, PireLongueur), PireLongueur <= 0.3);
	}

	// ---- retard du bras : la voiture replacée d'un coup (1 m) puis tournée d'un coup (90°) ----
	{
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		auto PivotVrai = [&Etat, &T40]() { return Etat.Repere.TransformPositionNoScale(FVector(T40.bras_x_cm, 0.f, T40.bras_z_cm)); };
		for (int32 Numero = 0; Numero < 60; ++Numero)
		{
			Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse);
		}
		Etat.Repere.AddToTranslation(FVector(100.f, 0.f, 0.f));
		const double RetardDebut = FVector::Dist(Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).OrigineSonde, PivotVrai());
		double RetardFin = 0.0;
		for (int32 Numero = 0; Numero < 60; ++Numero)
		{
			RetardFin = FVector::Dist(Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).OrigineSonde, PivotVrai());
		}
		TestTrue(FString::Printf(TEXT("Retard : 1 m d'un coup, le pivot reste en retard de %.2f cm (plus de 30, au plus %.0f)"), RetardDebut, E.bras_retard_max_cm),
			RetardDebut > 30.0 && RetardDebut <= E.bras_retard_max_cm + 0.01f);
		TestTrue(FString::Printf(TEXT("Retard : rattrapé après 1 s (%.3f cm, au plus 0,1)"), RetardFin), RetardFin <= 0.1);

		Etat.Repere.SetRotation(FQuat(FRotator(0.f, 90.f, 0.f)));
		const double LacetDebut = RotationLocale(Etat, Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).Rotation).Yaw;
		double LacetFin = 0.0;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			LacetFin = RotationLocale(Etat, Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).Rotation).Yaw;
		}
		TestTrue(FString::Printf(TEXT("Retard : la voiture tournée de 90° d'un coup, le bras encore à %.1f° derrière (plus de 45)"), LacetDebut), FMath::Abs(LacetDebut) > 45.0);
		TestTrue(FString::Printf(TEXT("Retard : le bras derrière la voiture après 2 s (%.3f°, au plus 0,7 avec la secousse du ralenti)"), LacetFin), FMath::Abs(LacetFin) <= 0.7);

		// poursuite fixe : rigide, aucun retard
		FHotPointCameraPackLisse LisseFixe;
		FHotPointEtatVoitureCamera EtatFixe;
		for (int32 Numero = 0; Numero < 30; ++Numero)
		{
			Image(EHotPointVueCamera::PoursuiteFixe, EtatFixe, T40, E, Pas60, LisseFixe);
		}
		EtatFixe.Repere = FTransform(FRotator(0.f, 90.f, 0.f), FVector(100.f, 0.f, 0.f));
		const FHotPointVueCalculee Fixe = Image(EHotPointVueCamera::PoursuiteFixe, EtatFixe, T40, E, Pas60, LisseFixe);
		TestTrue(FString::Printf(TEXT("Poursuite fixe : rigide, à sa place dès l'image qui suit le coup (%.4f cm)"), FVector::Dist(Locale(EtatFixe, Fixe.Lieu), PlaceAttendue(EHotPointVueCamera::PoursuiteFixe, T40))),
			FVector::Dist(Locale(EtatFixe, Fixe.Lieu), PlaceAttendue(EHotPointVueCamera::PoursuiteFixe, T40)) <= 0.05);
	}

	// ---- point [2.1] : retard du bras à vitesse constante, le même à 30, 60 et 144 i/s : le pivot à v / bras_retard_par_s derrière (au
	// plus bras_retard_max_cm) ; en virage sur place à lacet constant, le bras à lacet / bras_retard_rotation_par_s derrière ----
	{
		for (const float Kmh : { 30.f, 60.f, 150.f })
		{
			const double Vitesse = Kmh * CmSParKmh;
			const double Attendu = FMath::Min(Vitesse / E.bras_retard_par_s, static_cast<double>(E.bras_retard_max_cm));
			double Retards[3] = { 0.0, 0.0, 0.0 };
			for (int32 Variante = 0; Variante < 3; ++Variante)
			{
				const float Dt = PasLogique[Variante];
				FHotPointCameraPackLisse Lisse;
				FHotPointEtatVoitureCamera Etat;
				Etat.VitesseMonde = FVector(Vitesse, 0.0, 0.0);
				FHotPointVueCalculee Sortie;
				for (int32 Numero = 0; Numero <= 2 * ImagesLogique[Variante]; ++Numero)
				{
					if (Numero > 0)
					{
						Deplacer(Etat, Dt);
					}
					Sortie = Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Dt, Lisse);
				}
				Retards[Variante] = FVector::Dist(Sortie.OrigineSonde, Etat.Repere.TransformPositionNoScale(FVector(T40.bras_x_cm, 0.f, T40.bras_z_cm)));
			}
			const double Ecart = FMath::Max3(Retards[0], Retards[1], Retards[2]) - FMath::Min3(Retards[0], Retards[1], Retards[2]);
			const double LoinAttendu = FMath::Max3(FMath::Abs(Retards[0] - Attendu), FMath::Abs(Retards[1] - Attendu), FMath::Abs(Retards[2] - Attendu));
			Ecrire(*this, FString::Printf(TEXT("Logique : poursuite à %.0f km/h tenus 2 s : pivot en retard de %.3f / %.3f / %.3f cm à 30 / 60 / 144 i/s (attendu %.3f)"), Kmh,
				Retards[0], Retards[1], Retards[2], Attendu));
			TestTrue(FString::Printf(TEXT("Retard à %.0f km/h : le même à 30, 60 et 144 i/s (%.3f / %.3f / %.3f cm, écart %.3f, au plus 0,5)"), Kmh, Retards[0], Retards[1], Retards[2], Ecart),
				Ecart <= 0.5);
			TestTrue(FString::Printf(TEXT("Retard à %.0f km/h : v / bras_retard_par_s = %.2f cm (au plus %.0f), à %.3f cm au pire (au plus 0,5)"), Kmh, Attendu, E.bras_retard_max_cm, LoinAttendu),
				LoinAttendu <= 0.5);
		}

		const float LacetDegS = 30.f;
		const double LacetAttendu = LacetDegS / E.bras_retard_rotation_par_s;
		double RetardsLacet[3] = { 0.0, 0.0, 0.0 };
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			FHotPointCameraPackLisse Lisse;
			FHotPointEtatVoitureCamera Etat;
			const int32 Images = 3 * ImagesLogique[Variante];
			for (int32 Numero = 0; Numero <= Images; ++Numero)
			{
				Etat.Repere.SetRotation(FQuat(FRotator(0.f, LacetDegS * Numero * Dt, 0.f)));
				Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Dt, Lisse);
			}
			RetardsLacet[Variante] = FMath::FindDeltaAngleDegrees(Lisse.RotationBras.Rotator().Yaw, Etat.Repere.GetRotation().Rotator().Yaw);
		}
		const double EcartLacet = FMath::Max3(RetardsLacet[0], RetardsLacet[1], RetardsLacet[2]) - FMath::Min3(RetardsLacet[0], RetardsLacet[1], RetardsLacet[2]);
		const double LoinLacet = FMath::Max3(FMath::Abs(RetardsLacet[0] - LacetAttendu), FMath::Abs(RetardsLacet[1] - LacetAttendu), FMath::Abs(RetardsLacet[2] - LacetAttendu));
		Ecrire(*this, FString::Printf(TEXT("Logique : virage sur place à %.0f°/s tenu 3 s : bras en retard de %.4f / %.4f / %.4f° à 30 / 60 / 144 i/s (attendu %.4f)"), LacetDegS,
			RetardsLacet[0], RetardsLacet[1], RetardsLacet[2], LacetAttendu));
		TestTrue(FString::Printf(TEXT("Retard de rotation à %.0f°/s : le même à 30, 60 et 144 i/s (écart %.4f°, au plus 0,05) et lacet / bras_retard_rotation_par_s = %.3f° (à %.4f°, au plus 0,05)"),
			LacetDegS, EcartLacet, LacetAttendu, LoinLacet), EcartLacet <= 0.05 && LoinLacet <= 0.05);
	}

	// ---- un changement de vue, ou de voiture (Reinitialiser), ne traîne pas : la nouvelle vue est tout de suite à sa place ----
	{
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		Etat.VitesseMonde = FVector(150.f * CmSParKmh, 0.f, 0.f);
		for (int32 Numero = 0; Numero < 60; ++Numero)
		{
			Deplacer(Etat, Pas60);
			Image(EHotPointVueCamera::Capot, Etat, T40, E, Pas60, Lisse);
		}
		Deplacer(Etat, Pas60);
		const FHotPointVueCalculee Poursuite = Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse);
		const double Ecart = FVector::Dist(Poursuite.OrigineSonde, Etat.Repere.TransformPositionNoScale(FVector(T40.bras_x_cm, 0.f, T40.bras_z_cm)));
		TestTrue(FString::Printf(TEXT("Capot → poursuite à 150 km/h : le pivot tout de suite à sa place (%.4f cm)"), Ecart), Ecart <= 0.01);

		const FHotPointEtatVoitureCamera Arretee;
		FHotPointCameraPackLisse LisseVoiture;
		for (int32 Numero = 0; Numero < 60; ++Numero)
		{
			Image(EHotPointVueCamera::Poursuite, Arretee, T40, E, Pas60, LisseVoiture);
		}
		LisseVoiture.Reinitialiser();
		const FHotPointVueCalculee Nouvelle = Image(EHotPointVueCamera::Poursuite, Arretee, Defaut, E, Pas60, LisseVoiture);
		const double EcartVoiture = FVector::Dist(Locale(Arretee, Nouvelle.Lieu), PlaceAttendue(EHotPointVueCamera::Poursuite, Defaut));
		TestTrue(FString::Printf(TEXT("Autre voiture (Reinitialiser) : sa ligne dès la première image (%.4f cm)"), EcartVoiture), EcartVoiture <= 0.05);
	}

	// ---- point [3.1] : la vue saute (première image, autre vue, état remis à zéro) : bCoupure à cette image seulement ----
	{
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		Etat.VitesseMonde = FVector(100.f * CmSParKmh, 0.f, 0.f);
		bool bPremiere = Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).bCoupure;
		bool bEnSuite = false;
		for (int32 Numero = 0; Numero < 30; ++Numero)
		{
			Deplacer(Etat, Pas60);
			bEnSuite |= Image(EHotPointVueCamera::Poursuite, Etat, T40, E, Pas60, Lisse).bCoupure;
		}
		Deplacer(Etat, Pas60);
		const bool bAutreVue = Image(EHotPointVueCamera::Capot, Etat, T40, E, Pas60, Lisse).bCoupure;
		Deplacer(Etat, Pas60);
		const bool bApresAutreVue = Image(EHotPointVueCamera::Capot, Etat, T40, E, Pas60, Lisse).bCoupure;
		Lisse.Reinitialiser();
		Deplacer(Etat, Pas60);
		const bool bRemise = Image(EHotPointVueCamera::Capot, Etat, T40, E, Pas60, Lisse).bCoupure;
		TestTrue(FString::Printf(TEXT("Coupure [3.1] : première image %s, 30 images suivantes %s, autre vue %s puis %s, état remis à zéro %s (attendu oui, non, oui, non, oui)"),
			bPremiere ? TEXT("oui") : TEXT("non"), bEnSuite ? TEXT("oui") : TEXT("non"), bAutreVue ? TEXT("oui") : TEXT("non"), bApresAutreVue ? TEXT("oui") : TEXT("non"),
			bRemise ? TEXT("oui") : TEXT("non")), bPremiere && !bEnSuite && bAutreVue && !bApresAutreVue && bRemise);
	}

	// ---- point [3.4] : GoPro : densité et rayon de l'œil de poisson (le pack : 3,63 et 1,0) pour notre M_OeilPoisson ; rien ailleurs ----
	{
		bool bAilleurs = true;
		float Densite = 0.f, Rayon = 0.f;
		for (const EHotPointVueCamera Vue : VuesDuPack)
		{
			FHotPointCameraPackLisse Lisse;
			const FHotPointVueCalculee Sortie = Image(Vue, FHotPointEtatVoitureCamera(), T40, E, Pas60, Lisse);
			if (Vue == EHotPointVueCamera::GoPro)
			{
				Densite = Sortie.OeilPoissonDensite;
				Rayon = Sortie.OeilPoissonRayon;
			}
			else
			{
				bAilleurs &= Sortie.OeilPoissonDensite == 0.f && Sortie.OeilPoissonRayon == 0.f;
			}
		}
		TestTrue(FString::Printf(TEXT("Œil de poisson [3.4] : GoPro densité %.2f (3,63), rayon %.2f (1,0) ; Data/Effets.csv %.2f / %.2f"), Densite, Rayon, E.gopro_oeil_poisson_densite,
			E.gopro_oeil_poisson_rayon), FMath::Abs(Densite - 3.63f) <= 1.e-4f && FMath::Abs(Rayon - 1.f) <= 1.e-4f && Densite == E.gopro_oeil_poisson_densite && Rayon == E.gopro_oeil_poisson_rayon);
		TestTrue(TEXT("Œil de poisson [3.4] : aucun dans les autres vues"), bAilleurs);
	}

	// ---- point [3.5] : une téléportation vue (R, saut que le mouvement ne permet pas), à 30, 60 et 144 i/s ; un vrai mouvement n'en est
	// jamais une (300 km/h en virage à 90°/s, tête-à-queue sur place à 720°/s) ----
	{
		bool bFaux = false;
		FString PremierFaux;
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			// 300 km/h en virage à 90°/s, 2 s
			FTransform Avant(FRotator::ZeroRotator, FVector(0.f, 0.f, 0.f));
			const float Vitesse = 300.f * CmSParKmh;
			for (int32 Numero = 1; Numero <= 2 * ImagesLogique[Variante] && !bFaux; ++Numero)
			{
				const FRotator Cap(0.f, 90.f * Numero * Dt, 0.f);
				const FTransform Apres(Cap, Avant.GetLocation() + Cap.Vector() * Vitesse * Dt);
				if (HotPointCameraPackCalcul::EstTeleportee(Avant, Apres, Vitesse, 90.f, Dt))
				{
					bFaux = true;
					PremierFaux = FString::Printf(TEXT("virage à 300 km/h, %d i/s, image %d"), ImagesLogique[Variante], Numero);
				}
				Avant = Apres;
			}
			// tête-à-queue sur place à 720°/s, 1 s
			for (int32 Numero = 1; Numero <= ImagesLogique[Variante] && !bFaux; ++Numero)
			{
				const FTransform Un(FRotator(0.f, 720.f * (Numero - 1) * Dt, 0.f), FVector::ZeroVector);
				const FTransform Deux(FRotator(0.f, 720.f * Numero * Dt, 0.f), FVector::ZeroVector);
				if (HotPointCameraPackCalcul::EstTeleportee(Un, Deux, 0.f, 720.f, Dt))
				{
					bFaux = true;
					PremierFaux = FString::Printf(TEXT("tête-à-queue à 720°/s, %d i/s, image %d"), ImagesLogique[Variante], Numero);
				}
			}
		}
		TestFalse(FString::Printf(TEXT("Téléportation [3.5] : un vrai mouvement n'en est jamais une (%s)"), PremierFaux.IsEmpty() ? TEXT("aucune vue") : *PremierFaux), bFaux);

		const FTransform Arretee(FRotator(0.f, 30.f, 0.f), FVector(500.f, 200.f, 0.f));
		const FTransform Loin(FRotator(0.f, 30.f, 0.f), FVector(1000.f, 200.f, 0.f));
		const FTransform Pres(FRotator(0.f, 30.f, 0.f), FVector(600.f, 200.f, 0.f));
		const FTransform Tournee(FRotator(0.f, 120.f, 0.f), FVector(500.f, 200.f, 0.f));
		const FTransform PeuTournee(FRotator(0.f, 50.f, 0.f), FVector(500.f, 200.f, 0.f));
		bool bLoin = true, bTournee = true, bPres = false, bPeuTournee = false;
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			bLoin &= HotPointCameraPackCalcul::EstTeleportee(Arretee, Loin, 0.f, 0.f, Dt);
			bTournee &= HotPointCameraPackCalcul::EstTeleportee(Arretee, Tournee, 0.f, 0.f, Dt);
			bPres |= HotPointCameraPackCalcul::EstTeleportee(Arretee, Pres, 0.f, 0.f, Dt);
			bPeuTournee |= HotPointCameraPackCalcul::EstTeleportee(Arretee, PeuTournee, 0.f, 0.f, Dt);
		}
		TestTrue(FString::Printf(TEXT("Téléportation [3.5] : arrêtée, 5 m d'un coup %s, cap tourné de 90° sur place %s ; 1 m %s, 20° %s (attendu oui, oui, non, non)"),
			bLoin ? TEXT("oui") : TEXT("non"), bTournee ? TEXT("oui") : TEXT("non"), bPres ? TEXT("oui") : TEXT("non"), bPeuTournee ? TEXT("oui") : TEXT("non")),
			bLoin && bTournee && !bPres && !bPeuTournee);
	}

	// ---- inclinaison avec l'accélération, à 30, 60 et 144 i/s : supports bornés, GoPro en roulis, capot et tableau de bord immobiles ----
	{
		const EHotPointVueCamera VuesPenchees[] = {
			EHotPointVueCamera::Yeux, EHotPointVueCamera::Toit, EHotPointVueCamera::PareChocs, EHotPointVueCamera::BasDeCaisse,
			EHotPointVueCamera::Capot, EHotPointVueCamera::TableauDeBord, EHotPointVueCamera::GoPro
		};
		// accélérations [m/s²] dans le repère de la voiture : en avant, en freinant, très fort (bornes), sur le côté (faible, très fort)
		const FVector Accelerations[] = { FVector(5.f, 0.f, 0.f), FVector(-5.f, 0.f, 0.f), FVector(50.f, 0.f, 0.f), FVector(0.f, 2.f, 0.f), FVector(0.f, 30.f, 0.f) };
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			double Pire = 0.0;
			FString PireCas;
			for (const EHotPointVueCamera Vue : VuesPenchees)
			{
				for (const FVector& Acceleration : Accelerations)
				{
					// attendu, écrit ici depuis Data/Effets.csv : supports (tangage +, roulis vers l'extérieur), GoPro (roulis seul), les autres rien
					double TangageAttenduDeg = 0.0, RoulisAttenduDeg = 0.0;
					if (Vue == EHotPointVueCamera::Yeux || Vue == EHotPointVueCamera::Toit || Vue == EHotPointVueCamera::PareChocs || Vue == EHotPointVueCamera::BasDeCaisse)
					{
						TangageAttenduDeg = FMath::Clamp(Acceleration.X * E.support_tangage_deg_par_m_s2, -E.support_tangage_max_deg, E.support_tangage_max_deg);
						RoulisAttenduDeg = -FMath::Clamp(Acceleration.Y * E.support_roulis_deg_par_m_s2, -E.support_roulis_max_deg, E.support_roulis_max_deg);
					}
					else if (Vue == EHotPointVueCamera::GoPro)
					{
						RoulisAttenduDeg = -FMath::Clamp(Acceleration.Y * E.gopro_roulis_deg_par_m_s2, -E.gopro_roulis_max_deg, E.gopro_roulis_max_deg);
					}
					FHotPointCameraPackLisse Lisse;
					FHotPointEtatVoitureCamera Etat;
					FHotPointVueCalculee Sortie;
					const int32 Images = FMath::RoundToInt(1.f / Dt);
					for (int32 Numero = 0; Numero < Images; ++Numero)
					{
						Etat.VitesseMonde += Acceleration * 100.f * Dt;
						Deplacer(Etat, Dt);
						Sortie = Image(Vue, Etat, T40, E, Dt, Lisse);
					}
					const FRotator Relative = RotationLocale(Etat, Sortie.Rotation);
					const double Ecart = FMath::Max(FMath::Abs(FMath::FindDeltaAngleDegrees(TangageAttendu(Vue, T40) + TangageAttenduDeg, Relative.Pitch)),
						FMath::Abs(FMath::FindDeltaAngleDegrees(RoulisAttenduDeg, Relative.Roll)));
					if (Ecart > Pire)
					{
						Pire = Ecart;
						PireCas = FString::Printf(TEXT("%s, (%.0f ; %.0f) m/s² : tangage %.3f°, roulis %.3f°"), NomVue(Vue), Acceleration.X, Acceleration.Y, Relative.Pitch, Relative.Roll);
					}
				}
			}
			Ecrire(*this, FString::Printf(TEXT("Logique : inclinaison à %d i/s : pire écart %.4f° (%s)"), ImagesLogique[Variante], Pire, *PireCas));
			TestTrue(FString::Printf(TEXT("Inclinaison à %d i/s : à %.4f° de l'attendu au pire (%s ; au plus 0,06° avec les secousses)"), ImagesLogique[Variante], Pire, *PireCas), Pire <= 0.06);
		}

		// le lissage de l'inclinaison ne dépend pas de la cadence (relecture, tâche 6) : 2 × support_lissage_s après un pas d'accélération
		// (5 m/s² en avant, yeux), le tangage ajouté suit (1 - e^(-(t - Dt) / τ)) × clamp(a × k) à 10 % près (Dt : la première image ne
		// mesure pas encore l'accélération), à 30, 60 et 144 i/s ; après 1 s, il est réglé et ne le dirait plus
		{
			const FVector Pousse(5.f, 0.f, 0.f);
			const double Tau = E.support_lissage_s;
			const double Plein = FMath::Clamp(Pousse.X * E.support_tangage_deg_par_m_s2, -E.support_tangage_max_deg, E.support_tangage_max_deg);
			bool bTous = Tau > 0.0 && Plein > 0.0;
			FString Detail;
			for (int32 Variante = 0; Variante < 3; ++Variante)
			{
				const float Dt = PasLogique[Variante];
				const int32 Images = FMath::RoundToInt(2.0 * Tau / Dt);
				FHotPointCameraPackLisse Lisse;
				FHotPointEtatVoitureCamera Etat;
				FHotPointVueCalculee Sortie;
				for (int32 Numero = 0; Numero < Images; ++Numero)
				{
					Etat.VitesseMonde += Pousse * 100.f * Dt;
					Deplacer(Etat, Dt);
					Sortie = Image(EHotPointVueCamera::Yeux, Etat, T40, E, Dt, Lisse);
				}
				const double Temps = Images * Dt;
				const double Attendu = (1.0 - FMath::Exp(-(Temps - Dt) / Tau)) * Plein;
				const double Mesure = FMath::FindDeltaAngleDegrees(TangageAttendu(EHotPointVueCamera::Yeux, T40), RotationLocale(Etat, Sortie.Rotation).Pitch);
				bTous &= FMath::Abs(Mesure - Attendu) <= 0.1 * Plein;
				Detail += FString::Printf(TEXT("%s%d i/s : %.4f° à %.4f s (attendu %.4f°)"), Detail.IsEmpty() ? TEXT("") : TEXT(" ; "), ImagesLogique[Variante], Mesure, Temps, Attendu);
			}
			Ecrire(*this, FString::Printf(TEXT("Logique : inclinaison 2 × support_lissage_s après un pas d'accélération (%.0f m/s², plein %.2f°) : %s"), Pousse.X, Plein, *Detail));
			TestTrue(FString::Printf(TEXT("Inclinaison : le lissage est le même à 30, 60 et 144 i/s (à 2 × %.2f s, à 10 %% près de (1 - e^(-(t - Dt) / τ)) × %.2f° : %s)"), Tau, Plein, *Detail), bTous);
		}

		// en virage à vitesse constante (36 km/h, rayon 50 m vers la droite : 2 m/s² vers l'intérieur), les yeux penchent vers l'extérieur
		const float Vitesse = 1000.f;
		const float Rayon = 5000.f;
		const float LacetDegS = FMath::RadiansToDegrees(Vitesse / Rayon);
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		FHotPointVueCalculee Sortie;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			const FRotator Cap(0.f, LacetDegS * Numero * Pas60, 0.f);
			Etat.Repere.SetRotation(FQuat(Cap));
			Etat.VitesseMonde = Cap.Vector() * Vitesse;
			Deplacer(Etat, Pas60);
			Sortie = Image(EHotPointVueCamera::Yeux, Etat, T40, E, Pas60, Lisse);
		}
		const FRotator Relative = RotationLocale(Etat, Sortie.Rotation);
		const double RoulisVirage = -FMath::Clamp((Vitesse / 100.f) * (Vitesse / 100.f) / (Rayon / 100.f) * E.support_roulis_deg_par_m_s2, -E.support_roulis_max_deg, E.support_roulis_max_deg);
		Ecrire(*this, FString::Printf(TEXT("Logique : virage à droite (2 m/s²) : yeux en roulis %.3f° (attendu %.3f), tangage %.3f°"), Relative.Roll, RoulisVirage, Relative.Pitch));
		TestTrue(FString::Printf(TEXT("Virage à droite à 36 km/h : les yeux penchent vers l'extérieur (roulis %.3f°, attendu %.3f ± 0,03)"), Relative.Roll, RoulisVirage),
			FMath::Abs(FMath::FindDeltaAngleDegrees(RoulisVirage, Relative.Roll)) <= 0.03);
		TestTrue(FString::Printf(TEXT("Virage à vitesse constante : aucun tangage ajouté (%.3f°, attendu %.1f ± 0,03)"), Relative.Pitch, T40.yeux_tangage_deg),
			FMath::Abs(FMath::FindDeltaAngleDegrees(static_cast<double>(T40.yeux_tangage_deg), Relative.Pitch)) <= 0.03);
	}

	// ---- secousses : force selon la vitesse, par vue, turbo, atterrissage ; jamais en poursuite fixe ni en 20/20 ----
	{
		struct FCasForce
		{
			EHotPointVueCamera Vue;
			float Kmh;
			float Turbo;
			float Atterrissage;
			float Attendue;
		};
		const FCasForce Cas[] = {
			{ EHotPointVueCamera::Poursuite, 0.f, 0.f, 1.f, 0.f },
			{ EHotPointVueCamera::Poursuite, 75.f, 0.f, 1.f, 0.25f },
			// point [2.3] : courbe en S (3x² - 2x³, écrite ici à la main) au quart et aux trois quarts ; une ligne droite donnerait 0,125 et 0,375
			{ EHotPointVueCamera::Poursuite, 37.5f, 0.f, 1.f, 0.078125f },
			{ EHotPointVueCamera::Poursuite, 112.5f, 0.f, 1.f, 0.421875f },
			{ EHotPointVueCamera::Poursuite, 150.f, 0.f, 1.f, 0.5f },
			{ EHotPointVueCamera::Poursuite, 300.f, 0.f, 1.f, 0.5f },
			{ EHotPointVueCamera::Capot, -150.f, 0.f, 1.f, 0.5f },
			{ EHotPointVueCamera::Poursuite, 150.f, 1.f, 1.f, 0.75f },
			{ EHotPointVueCamera::Poursuite, 150.f, 0.5f, 1.f, 0.625f },
			{ EHotPointVueCamera::Eloignee, 150.f, 0.f, 10.f, 5.f },
			{ EHotPointVueCamera::Toit, 150.f, 0.f, 1.f, 0.25f },
			{ EHotPointVueCamera::PoursuiteFixe, 150.f, 1.f, 10.f, 0.f },
			{ EHotPointVueCamera::VingtSurVingt, 150.f, 1.f, 10.f, 0.f }
		};
		for (const FCasForce& Un : Cas)
		{
			const float Force = ForceSecousse(Un.Vue, Un.Kmh, Un.Turbo, Un.Atterrissage, E);
			TestTrue(FString::Printf(TEXT("Secousse : %s à %.0f km/h, turbo %.1f, atterrissage × %.0f : force %.4f (attendu %.3f)"), NomVue(Un.Vue), Un.Kmh, Un.Turbo, Un.Atterrissage, Force, Un.Attendue),
				FMath::Abs(Force - Un.Attendue) <= 0.001f);
		}
		TestTrue(TEXT("Ralenti : plein à l'arrêt en poursuite"), FMath::Abs(ForceRalenti(EHotPointVueCamera::Poursuite, 0.f, E) - 1.f) <= 0.001f);
		TestTrue(TEXT("Ralenti : moitié à 2,5 km/h"), FMath::Abs(ForceRalenti(EHotPointVueCamera::Eloignee, 2.5f, E) - 0.5f) <= 0.001f);
		TestTrue(TEXT("Ralenti : rien à 5 km/h"), ForceRalenti(EHotPointVueCamera::Poursuite, 5.f, E) <= 0.001f);
		TestTrue(TEXT("Ralenti : poursuite et éloignée seulement (rien en capot, GoPro, poursuite fixe)"), ForceRalenti(EHotPointVueCamera::Capot, 0.f, E) == 0.f
			&& ForceRalenti(EHotPointVueCamera::GoPro, 0.f, E) == 0.f && ForceRalenti(EHotPointVueCamera::PoursuiteFixe, 0.f, E) == 0.f);

		// à 150 km/h : la secousse de chaque vue embarquée reste dans ses bornes, se voit, et commence en fondu (rien à la première image)
		const EHotPointVueCamera VuesSecouees[] = {
			EHotPointVueCamera::Capot, EHotPointVueCamera::PareChocs, EHotPointVueCamera::BasDeCaisse, EHotPointVueCamera::Toit,
			EHotPointVueCamera::Yeux, EHotPointVueCamera::TableauDeBord
		};
		for (const EHotPointVueCamera Vue : VuesSecouees)
		{
			// l'amplitude de place de la vue (pare-chocs, bas de caisse, capot : la leur, à la place de celle de base)
			const float AmplitudeVueCm = Vue == EHotPointVueCamera::PareChocs ? E.secousse_pare_chocs_amplitude
				: Vue == EHotPointVueCamera::BasDeCaisse ? E.secousse_bas_caisse_amplitude : Vue == EHotPointVueCamera::Capot ? E.secousse_capot_amplitude : E.secousse_position_cm;
			const float Force = ForceSecousse(Vue, 150.f, 0.f, 1.f, E);
			const double BornePlace = AmplitudeVueCm * Force;
			const double BorneAngle = E.secousse_rotation_deg * Force;
			const FVector Repos = PlaceAttendue(Vue, T40);
			const FQuat RotationRepos(FRotator(TangageAttendu(Vue, T40), 0.f, 0.f));
			FHotPointCameraPackLisse Lisse;
			FHotPointEtatVoitureCamera Etat;
			Etat.VitesseMonde = FVector(150.f * CmSParKmh, 0.f, 0.f);
			double PremiereImage = 0.0, PirePlace = 0.0, PireAngle = 0.0;
			for (int32 Numero = 0; Numero < 120; ++Numero)
			{
				if (Numero > 0)
				{
					Deplacer(Etat, Pas60);
				}
				const FHotPointVueCalculee Sortie = Image(Vue, Etat, T40, E, Pas60, Lisse);
				// l'écart de place dans le repère de la caméra (la secousse y est appliquée), et l'écart d'orientation
				const double Place = EcartAxes(RotationRepos.UnrotateVector(Locale(Etat, Sortie.Lieu) - Repos), FVector::ZeroVector);
				const double Angle = EcartAngle(RotationLocale(Etat, Sortie.Rotation), RotationRepos.Rotator());
				if (Numero == 0)
				{
					PremiereImage = FMath::Max(Place, Angle);
				}
				PirePlace = FMath::Max(PirePlace, Place);
				PireAngle = FMath::Max(PireAngle, Angle);
			}
			Ecrire(*this, FString::Printf(TEXT("Logique : secousse à 150 km/h, %s : place %.4f cm (borne %.4f), orientation %.5f° (borne %.5f)"), NomVue(Vue), PirePlace, BornePlace, PireAngle, BorneAngle));
			TestTrue(FString::Printf(TEXT("Secousse, %s : première image sans secousse (fondu ; %.5f)"), NomVue(Vue), PremiereImage), PremiereImage <= 0.001);
			TestTrue(FString::Printf(TEXT("Secousse, %s : place à %.4f cm au plus par axe (borne %.4f)"), NomVue(Vue), PirePlace, BornePlace), PirePlace <= BornePlace + 0.001);
			TestTrue(FString::Printf(TEXT("Secousse, %s : orientation à %.5f° au plus par axe (borne %.5f)"), NomVue(Vue), PireAngle, BorneAngle), PireAngle <= BorneAngle + 0.0005);
			TestTrue(FString::Printf(TEXT("Secousse, %s : elle se voit (%.4f cm, plus de 5 %% de la borne)"), NomVue(Vue), PirePlace), PirePlace > 0.05 * BornePlace);
		}

		// point [2.2] : les chiffres de place d'une vue REMPLACENT ceux de base (le pack : « les multiplicateurs de position sont remplacés
		// par ceux de la vue ») : pare-chocs 2 cm à 10 par s, bas de caisse 0,75 cm à 5 par s, capot 0,33 cm à 10 par s ; le toit garde ceux de
		// base, sa force × 0,5. Mesuré à 150 km/h, une image par milliseconde, de 1 à 5 s : la fréquence par les passages par zéro de la
		// secousse en X (bruit de Perlin à F par s : un passage à chaque nœud, plus un entre deux nœuds de même pente, donc de F à 2F par
		// seconde) ; l'amplitude par rapport à la poursuite (même fréquence, même temps : mêmes tirages du bruit, rapport exact)
		{
			const float DtFin = 0.001f;
			const int32 ImagesFin = 5000;
			const int32 DebutMesure = 1000;
			const double DureeMesure = (ImagesFin - DebutMesure) * static_cast<double>(DtFin);
			const double LongueurPoursuite = T40.bras_poursuite_cm + AllongementBrasCm(150.f, E);
			auto Mesurer = [&](EHotPointVueCamera Vue, double& RmsOut, double& PassagesParSOut)
			{
				FHotPointCameraPackLisse Lisse;
				FHotPointEtatVoitureCamera Etat;
				Etat.VitesseMonde = FVector(150.f * CmSParKmh, 0.f, 0.f);
				const FQuat RotationRepos(FRotator(TangageAttendu(Vue, T40), 0.f, 0.f));
				const FVector Repos = PlaceAttendue(Vue, T40);
				double SommeCarres = 0.0;
				double XAvant = 0.0;
				int32 Mesures = 0, Passages = 0;
				for (int32 Numero = 0; Numero <= ImagesFin; ++Numero)
				{
					if (Numero > 0)
					{
						Deplacer(Etat, DtFin);
					}
					const FHotPointVueCalculee Sortie = Image(Vue, Etat, T40, E, DtFin, Lisse);
					// la secousse dans le repère de la caméra : poursuite, autour du bout du bras accroché au pivot affiché (le retard y est déjà) ;
					// vues embarquées, autour de leur place
					const FVector Secousse = Vue == EHotPointVueCamera::Poursuite
						? RotationRepos.UnrotateVector(Sortie.Lieu - (Sortie.OrigineSonde + RotationRepos.RotateVector(FVector(-LongueurPoursuite, 0.0, 0.0))))
						: RotationRepos.UnrotateVector(Locale(Etat, Sortie.Lieu) - Repos);
					if (Numero >= DebutMesure)
					{
						SommeCarres += Secousse.SizeSquared();
						++Mesures;
						Passages += Numero > DebutMesure && (Secousse.X > 0.0) != (XAvant > 0.0) ? 1 : 0;
					}
					XAvant = Secousse.X;
				}
				RmsOut = Mesures > 0 ? FMath::Sqrt(SommeCarres / Mesures) : 0.0;
				PassagesParSOut = Passages / DureeMesure;
			};

			double RmsPoursuite = 0.0, PassagesPoursuite = 0.0;
			Mesurer(EHotPointVueCamera::Poursuite, RmsPoursuite, PassagesPoursuite);
			const float FrequenceBase = E.secousse_position_frequence_hz;
			Ecrire(*this, FString::Printf(TEXT("Logique : secousse de place à 150 km/h, poursuite : %.4f cm (moyenne quadratique), %.1f passages par zéro par s (fréquence %.0f)"),
				RmsPoursuite, PassagesPoursuite, FrequenceBase));
			TestTrue(FString::Printf(TEXT("Secousse de place, poursuite : %.1f passages par zéro par s, entre 0,8 et 2,2 fois sa fréquence (%.0f par s)"), PassagesPoursuite, FrequenceBase),
				PassagesPoursuite >= 0.8 * FrequenceBase && PassagesPoursuite <= 2.2 * FrequenceBase && RmsPoursuite > 0.0);

			struct FCasSecoussePlace
			{
				EHotPointVueCamera Vue;
				float AmplitudeCm;
				float FrequenceHz;
				float FacteurForce;
			};
			const FCasSecoussePlace CasPlace[] = {
				{ EHotPointVueCamera::PareChocs, E.secousse_pare_chocs_amplitude, E.secousse_pare_chocs_frequence, 1.f },
				{ EHotPointVueCamera::BasDeCaisse, E.secousse_bas_caisse_amplitude, E.secousse_bas_caisse_frequence, 1.f },
				{ EHotPointVueCamera::Capot, E.secousse_capot_amplitude, E.secousse_capot_frequence, 1.f },
				{ EHotPointVueCamera::Toit, E.secousse_position_cm, E.secousse_position_frequence_hz, E.secousse_toit_facteur }
			};
			for (const FCasSecoussePlace& Un : CasPlace)
			{
				double Rms = 0.0, Passages = 0.0;
				Mesurer(Un.Vue, Rms, Passages);
				const double Rapport = RmsPoursuite > 0.0 ? Rms / RmsPoursuite : 0.0;
				const double RapportAttendu = Un.AmplitudeCm * Un.FacteurForce / E.secousse_position_cm;
				Ecrire(*this, FString::Printf(TEXT("Logique : secousse de place à 150 km/h, %s : %.4f cm, %.1f passages par zéro par s (fréquence %.0f) ; rapport à la poursuite %.4f (attendu %.4f)"),
					NomVue(Un.Vue), Rms, Passages, Un.FrequenceHz, Rapport, RapportAttendu));
				TestTrue(FString::Printf(TEXT("Secousse de place, %s : %.1f passages par zéro par s, entre 0,8 et 2,2 fois %.0f par s (sa fréquence, à la place de la base)"),
					NomVue(Un.Vue), Passages, Un.FrequenceHz), Passages >= 0.8 * Un.FrequenceHz && Passages <= 2.2 * Un.FrequenceHz);
				if (Un.FrequenceHz == FrequenceBase)
				{
					TestTrue(FString::Printf(TEXT("Secousse de place, %s : %.4f fois celle de la poursuite (attendu %.2f × %.2f / %.2f = %.4f, à 1 %%)"), NomVue(Un.Vue), Rapport,
						Un.AmplitudeCm, Un.FacteurForce, E.secousse_position_cm, RapportAttendu), FMath::Abs(Rapport - RapportAttendu) <= 0.01 * RapportAttendu);
				}
			}
		}

		// poursuite fixe à 150 km/h, turbo allumé : jamais de secousse
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		Etat.VitesseMonde = FVector(150.f * CmSParKmh, 0.f, 0.f);
		Etat.bTurbo = true;
		double PirePlace = 0.0, PireAngle = 0.0;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			Deplacer(Etat, Pas60);
			const FHotPointVueCalculee Sortie = Image(EHotPointVueCamera::PoursuiteFixe, Etat, T40, E, Pas60, Lisse);
			PirePlace = FMath::Max(PirePlace, FVector::Dist(Locale(Etat, Sortie.Lieu), PlaceAttendue(EHotPointVueCamera::PoursuiteFixe, T40)));
			PireAngle = FMath::Max(PireAngle, EcartAngle(RotationLocale(Etat, Sortie.Rotation), FRotator(TangageAttendu(EHotPointVueCamera::PoursuiteFixe, T40), 0.f, 0.f)));
		}
		TestTrue(FString::Printf(TEXT("Poursuite fixe à 150 km/h, turbo : jamais de secousse (place %.4f cm, orientation %.5f°)"), PirePlace, PireAngle), PirePlace <= 0.01 && PireAngle <= 0.001);
		TestTrue(FString::Printf(TEXT("Turbo tenu 2 s : effet plein (%.3f)"), Lisse.NiveauTurbo), FMath::Abs(Lisse.NiveauTurbo - 1.f) <= 0.001f);
		Etat.bTurbo = false;
		for (int32 Numero = 0; Numero < 42; ++Numero)
		{
			Deplacer(Etat, Pas60);
			Image(EHotPointVueCamera::PoursuiteFixe, Etat, T40, E, Pas60, Lisse);
		}
		TestTrue(FString::Printf(TEXT("Turbo lâché depuis 0,7 s : effet retombé (%.3f)"), Lisse.NiveauTurbo), Lisse.NiveauTurbo <= 0.001f);
	}

	// ---- saut et atterrissage : la courbe, à des instants exacts ----
	{
		const FHotPointEffetSaut Air = EffetSaut(1.f, 0.f, 0.f, E);
		TestTrue(FString::Printf(TEXT("En l'air : champ × %.3f (1,1), bras × %.3f (1,15), + %.2f cm (20), tangage %.2f° (-4)"), Air.FacteurChamp, Air.FacteurBras, Air.HauteurCm, Air.TangageDeg),
			FMath::Abs(Air.FacteurChamp - 1.1f) <= 0.001f && FMath::Abs(Air.FacteurBras - 1.15f) <= 0.001f && FMath::Abs(Air.HauteurCm - 20.f) <= 0.01f
			&& FMath::Abs(Air.TangageDeg + 4.f) <= 0.01f && Air.FacteurSecousse == 1.f);
		const FHotPointEffetSaut Moitie = EffetSaut(0.5f, 0.f, 0.f, E);
		TestTrue(TEXT("En l'air à moitié : la moitié de l'effet"), FMath::Abs(Moitie.FacteurChamp - 1.05f) <= 0.001f && FMath::Abs(Moitie.HauteurCm - 10.f) <= 0.01f);
		const FHotPointEffetSaut Touche = EffetSaut(0.f, 1.f, 0.f, E);
		TestTrue(TEXT("Atterrissage, instant 0 : les valeurs en l'air (pas de saut d'image)"), FMath::Abs(Touche.FacteurChamp - Air.FacteurChamp) <= 0.001f
			&& FMath::Abs(Touche.FacteurBras - Air.FacteurBras) <= 0.001f && FMath::Abs(Touche.HauteurCm - Air.HauteurCm) <= 0.01f && FMath::Abs(Touche.TangageDeg - Air.TangageDeg) <= 0.01f);
		const FHotPointEffetSaut Coup = EffetSaut(0.f, 1.f, E.atterrissage_coup_s, E);
		TestTrue(FString::Printf(TEXT("Atterrissage, %.1f s : champ × %.3f (0,95), bras × %.3f (0,8), %.2f cm (-80), tangage %.2f° (0)"), E.atterrissage_coup_s, Coup.FacteurChamp, Coup.FacteurBras,
			Coup.HauteurCm, Coup.TangageDeg), FMath::Abs(Coup.FacteurChamp - 0.95f) <= 0.001f && FMath::Abs(Coup.FacteurBras - 0.8f) <= 0.001f
			&& FMath::Abs(Coup.HauteurCm + 80.f) <= 0.01f && FMath::Abs(Coup.TangageDeg) <= 0.01f);
		TestTrue(FString::Printf(TEXT("Atterrissage, %.1f s : secousses fortes (× %.2f, plus de 5)"), E.atterrissage_coup_s, Coup.FacteurSecousse), Coup.FacteurSecousse > 5.f && Coup.FacteurSecousse <= E.atterrissage_secousse_facteur);
		const FHotPointEffetSaut Tenue = EffetSaut(0.f, 1.f, 0.3f, E);
		TestTrue(FString::Printf(TEXT("Atterrissage, 0,3 s : hauteur tenue (%.2f cm, -80)"), Tenue.HauteurCm), FMath::Abs(Tenue.HauteurCm + 80.f) <= 0.01f);
		const FHotPointEffetSaut Retour = EffetSaut(0.f, 1.f, E.atterrissage_retour_s, E);
		TestTrue(FString::Printf(TEXT("Atterrissage, %.1f s : champ et bras revenus (× %.3f, × %.3f), secousses normales (× %.3f)"), E.atterrissage_retour_s, Retour.FacteurChamp, Retour.FacteurBras,
			Retour.FacteurSecousse), FMath::Abs(Retour.FacteurChamp - 1.f) <= 0.001f && FMath::Abs(Retour.FacteurBras - 1.f) <= 0.001f && FMath::Abs(Retour.FacteurSecousse - 1.f) <= 0.001f);
		const FHotPointEffetSaut Rebond = EffetSaut(0.f, 1.f, E.atterrissage_rebond_s, E);
		TestTrue(FString::Printf(TEXT("Atterrissage, %.1f s : rebond à %.2f cm (2,5)"), E.atterrissage_rebond_s, Rebond.HauteurCm), FMath::Abs(Rebond.HauteurCm - 2.5f) <= 0.01f);
		const FHotPointEffetSaut Fini = EffetSaut(0.f, 1.f, E.atterrissage_hauteur_retour_s, E);
		TestTrue(FString::Printf(TEXT("Atterrissage, %.1f s : tout est revenu (hauteur %.3f cm)"), E.atterrissage_hauteur_retour_s, Fini.HauteurCm), FMath::Abs(Fini.HauteurCm) <= 0.001f
			&& FMath::Abs(Fini.FacteurChamp - 1.f) <= 0.001f && FMath::Abs(Fini.FacteurBras - 1.f) <= 0.001f);
		const FHotPointEffetSaut Faible = EffetSaut(0.f, 0.5f, E.atterrissage_coup_s, E);
		TestTrue(FString::Printf(TEXT("Atterrissage d'un saut à moitié : moitié du coup (%.2f cm, champ × %.4f)"), Faible.HauteurCm, Faible.FacteurChamp),
			FMath::Abs(Faible.HauteurCm + 40.f) <= 0.01f && FMath::Abs(Faible.FacteurChamp - 0.975f) <= 0.001f);
		const FHotPointEffetSaut Rien = EffetSaut(0.f, 0.f, 0.1f, E);
		TestTrue(TEXT("Sans saut : aucun effet"), Rien.FacteurChamp == 1.f && Rien.FacteurBras == 1.f && Rien.HauteurCm == 0.f && Rien.TangageDeg == 0.f && Rien.FacteurSecousse == 1.f);

		// l'état du saut : rien avant saut_debut_s en l'air, plein après saut_plein_s ; un petit saut ne coupe pas un atterrissage en cours
		FHotPointCameraPackLisse Lisse;
		for (int32 Numero = 0; Numero < 30; ++Numero)
		{
			AvancerSaut(Lisse, true, Pas60, E);
		}
		TestTrue(FString::Printf(TEXT("0,5 s en l'air : aucun effet (%.3f)"), Lisse.EffetEnLAir), Lisse.EffetEnLAir == 0.f);
		for (int32 Numero = 0; Numero < 90; ++Numero)
		{
			AvancerSaut(Lisse, true, Pas60, E);
		}
		TestTrue(FString::Printf(TEXT("2 s en l'air : effet plein (%.3f)"), Lisse.EffetEnLAir), FMath::Abs(Lisse.EffetEnLAir - 1.f) <= 0.001f);
		AvancerSaut(Lisse, false, Pas60, E);
		TestTrue(TEXT("Atterrissage : force 1 gardée, temps à 0"), FMath::Abs(Lisse.ForceAtterrissage - 1.f) <= 0.001f && Lisse.TempsDepuisAtterrissage == 0.f && Lisse.EffetEnLAir == 0.f);
		for (int32 Numero = 0; Numero < 6; ++Numero)
		{
			AvancerSaut(Lisse, Numero < 3, Pas60, E);
		}
		TestTrue(FString::Printf(TEXT("Petit saut de 0,05 s pendant l'atterrissage : l'atterrissage continue (force %.2f, %.3f s)"), Lisse.ForceAtterrissage, Lisse.TempsDepuisAtterrissage),
			FMath::Abs(Lisse.ForceAtterrissage - 1.f) <= 0.001f && FMath::Abs(Lisse.TempsDepuisAtterrissage - 6.f * Pas60) <= 0.001f);
	}

	// ---- saut et atterrissage dans la vue GoPro (sans secousse du ralenti) ; la poursuite fixe n'en a pas ----
	{
		FHotPointCameraPackLisse Lisse;
		FHotPointEtatVoitureCamera Etat;
		for (int32 Numero = 0; Numero < 60; ++Numero)
		{
			Image(EHotPointVueCamera::GoPro, Etat, T40, E, Pas60, Lisse);
		}
		Etat.bEnLAir = true;
		FHotPointVueCalculee Sortie;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			Sortie = Image(EHotPointVueCamera::GoPro, Etat, T40, E, Pas60, Lisse);
		}
		const FVector PlaceAir = PlaceBras(T40, T40.bras_gopro_cm * E.saut_bras_facteur, T40.bras_gopro_hauteur_cm + E.saut_hauteur_cm);
		const double EcartAir = FVector::Dist(Locale(Etat, Sortie.Lieu), PlaceAir);
		const double TangageAir = RotationLocale(Etat, Sortie.Rotation).Pitch;
		Ecrire(*this, FString::Printf(TEXT("Logique : GoPro après 2 s en l'air : champ %.2f°, place à %.4f cm de l'attendue, tangage %.2f°"), Sortie.ChampDeg, EcartAir, TangageAir));
		TestTrue(FString::Printf(TEXT("GoPro, 2 s en l'air : champ %.2f° (140 × 1,1 = 154)"), Sortie.ChampDeg), FMath::Abs(Sortie.ChampDeg - E.champ_gopro_deg * E.saut_champ_facteur) <= 0.01f);
		TestTrue(FString::Printf(TEXT("GoPro, 2 s en l'air : bras × 1,15 et + 20 cm (%.4f cm de l'attendue)"), EcartAir), EcartAir <= 0.05);
		TestTrue(FString::Printf(TEXT("GoPro, 2 s en l'air : tangage %.2f° (-10 - 4)"), TangageAir), FMath::Abs(TangageAir - (TangageAttendu(EHotPointVueCamera::GoPro, T40) + E.saut_tangage_deg)) <= 0.01);

		Etat.bEnLAir = false;
		for (int32 Numero = 0; Numero < 7; ++Numero)
		{
			Sortie = Image(EHotPointVueCamera::GoPro, Etat, T40, E, Pas60, Lisse);
		}
		const FVector PlaceCoup = PlaceBras(T40, T40.bras_gopro_cm * E.atterrissage_bras_facteur, T40.bras_gopro_hauteur_cm + E.atterrissage_hauteur_cm);
		const double EcartCoup = FVector::Dist(Locale(Etat, Sortie.Lieu), PlaceCoup);
		Ecrire(*this, FString::Printf(TEXT("Logique : GoPro 0,1 s après l'atterrissage : champ %.2f°, place à %.4f cm de l'attendue"), Sortie.ChampDeg, EcartCoup));
		TestTrue(FString::Printf(TEXT("GoPro, 0,1 s après l'atterrissage : champ %.2f° (140 × 0,95 = 133)"), Sortie.ChampDeg), FMath::Abs(Sortie.ChampDeg - E.champ_gopro_deg * E.atterrissage_champ_facteur) <= 0.05f);
		TestTrue(FString::Printf(TEXT("GoPro, 0,1 s après l'atterrissage : bras × 0,8 et - 80 cm (%.4f cm de l'attendue)"), EcartCoup), EcartCoup <= 0.1);
		for (int32 Numero = 0; Numero < 180; ++Numero)
		{
			Sortie = Image(EHotPointVueCamera::GoPro, Etat, T40, E, Pas60, Lisse);
		}
		const double EcartFin = FVector::Dist(Locale(Etat, Sortie.Lieu), PlaceAttendue(EHotPointVueCamera::GoPro, T40));
		TestTrue(FString::Printf(TEXT("GoPro, 3 s après l'atterrissage : revenue à sa place (%.4f cm) et à son champ (%.2f°)"), EcartFin, Sortie.ChampDeg),
			EcartFin <= 0.05 && FMath::Abs(Sortie.ChampDeg - E.champ_gopro_deg) <= 0.01f);

		FHotPointCameraPackLisse LisseFixe;
		FHotPointEtatVoitureCamera EtatFixe;
		EtatFixe.bEnLAir = true;
		for (int32 Numero = 0; Numero < 120; ++Numero)
		{
			Sortie = Image(EHotPointVueCamera::PoursuiteFixe, EtatFixe, T40, E, Pas60, LisseFixe);
		}
		TestTrue(TEXT("Poursuite fixe, 2 s en l'air : ni saut ni champ changé"), FVector::Dist(Locale(EtatFixe, Sortie.Lieu), PlaceAttendue(EHotPointVueCamera::PoursuiteFixe, T40)) <= 0.05
			&& FMath::Abs(Sortie.ChampDeg - E.champ_deg) <= 0.001f);
	}

	// ---- aucune durée d'image ne casse le calcul (0, négative, très longue) ----
	{
		bool bSain = true;
		for (const EHotPointVueCamera Vue : VuesDuPack)
		{
			FHotPointCameraPackLisse Lisse;
			FHotPointEtatVoitureCamera Etat;
			Etat.VitesseMonde = FVector(3000.f, -500.f, 100.f);
			Etat.bTurbo = true;
			for (const float Dt : { 0.f, Pas60, -1.f, 0.f, 1.f, 10.f, Pas60 })
			{
				Etat.bEnLAir = !Etat.bEnLAir;
				Deplacer(Etat, FMath::Max(Dt, 0.f));
				bSain &= PointDeVueSain(Image(Vue, Etat, T40, E, Dt, Lisse));
			}
		}
		TestTrue(TEXT("Durées d'image 0, négative, 1 s, 10 s : aucun point de vue NaN ou infini"), bSain);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qLogiqueEffetsTest, "HotPoint.T02q.Logique.Effets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qLogiqueEffetsTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02q;
	using namespace HotPointEffetsCalcul;
	FHotPointLigneEffets E;
	FHotPointLigneCameraVoiture T40, Defaut;
	if (!ReglagesLogique(*this, E, T40, Defaut))
	{
		return true;
	}

	// ---- fumée : allumée au-dessus de fumee_seuil de glissement lissé, éteinte en dessous ; mêmes temps à 30, 60 et 144 i/s ----
	{
		// S17 (13/11) : autour de fumee_seuil du CSV (0,25 : fumée prompte pour le drift), plus autour du 0,5 du pack
		TestFalse(FString::Printf(TEXT("Fumée éteinte à %.2f de glissement lissé (juste sous le seuil)"), E.fumee_seuil - 0.01f), FumeeAllumee(E.fumee_seuil - 0.01f, E));
		TestFalse(FString::Printf(TEXT("Fumée éteinte à %.2f (au-dessus du seuil seulement)"), E.fumee_seuil), FumeeAllumee(E.fumee_seuil, E));
		TestTrue(FString::Printf(TEXT("Fumée allumée à %.2f"), E.fumee_seuil + 0.01f), FumeeAllumee(E.fumee_seuil + 0.01f, E));
		// glissement plein depuis 0 : allumée quand le lissé passe le seuil, en ln(1 / (1 - seuil)) / fumee_montee_par_s ; glissement nul
		// ensuite : éteinte en ln(lissé / seuil) / fumee_descente_par_s
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			float Lisse = 0.f;
			float Allumage = -1.f;
			bool bAllumeeTot = false;
			for (int32 Numero = 1; Numero * Dt <= 10.f; ++Numero)
			{
				Lisse = AvancerGlissementLisse(Lisse, 1.f, true, 0.f, Dt, E);
				if (Allumage < 0.f && FumeeAllumee(Lisse, E))
				{
					Allumage = Numero * Dt;
				}
			}
			const float AllumageAttendu = FMath::Loge(1.f / (1.f - E.fumee_seuil)) / E.fumee_montee_par_s;
			const float Plein = Lisse;
			float Extinction = -1.f;
			for (int32 Numero = 1; Numero * Dt <= 10.f; ++Numero)
			{
				Lisse = AvancerGlissementLisse(Lisse, 0.f, true, 0.f, Dt, E);
				if (Extinction < 0.f && !FumeeAllumee(Lisse, E))
				{
					Extinction = Numero * Dt;
				}
			}
			const float ExtinctionAttendue = FMath::Loge(Plein / E.fumee_seuil) / E.fumee_descente_par_s;
			Ecrire(*this, FString::Printf(TEXT("Logique : fumée à %d i/s : allumée après %.3f s (attendu %.3f), éteinte %.3f s après la fin du glissement (attendu %.3f)"), ImagesLogique[Variante],
				Allumage, AllumageAttendu, Extinction, ExtinctionAttendue));
			TestTrue(FString::Printf(TEXT("Fumée à %d i/s : allumée après %.3f s (%.3f s à un pas près)"), ImagesLogique[Variante], Allumage, AllumageAttendu), FMath::Abs(Allumage - AllumageAttendu) <= Dt + 0.001f);
			TestTrue(FString::Printf(TEXT("Fumée à %d i/s : éteinte après %.3f s (%.3f s à un pas près)"), ImagesLogique[Variante], Extinction, ExtinctionAttendue), FMath::Abs(Extinction - ExtinctionAttendue) <= Dt + 0.001f);
			bAllumeeTot = Allumage >= 0.f && Allumage < AllumageAttendu - Dt - 0.001f;
			TestFalse(FString::Printf(TEXT("Fumée à %d i/s : pas allumée avant le seuil"), ImagesLogique[Variante]), bAllumeeTot);
		}
		// un glissement sous le seuil n'allume jamais la fumée
		float Lisse = 0.f;
		bool bJamais = true;
		for (int32 Numero = 0; Numero < 600; ++Numero)
		{
			Lisse = AvancerGlissementLisse(Lisse, E.fumee_seuil - 0.05f, true, 0.f, Pas60, E);
			bJamais &= !FumeeAllumee(Lisse, E);
		}
		TestTrue(FString::Printf(TEXT("Glissement %.2f (sous le seuil) tenu 10 s : jamais de fumée (lissé %.3f)"), E.fumee_seuil - 0.05f, Lisse), bJamais && Lisse <= E.fumee_seuil - 0.05f + 0.001f);
		// roue en l'air : le lissé retombe à fumee_air_baisse_par_s
		float EnLAir = 0.9f;
		for (int32 Numero = 0; Numero < 30; ++Numero)
		{
			EnLAir = AvancerGlissementLisse(EnLAir, 1.f, false, 0.f, Pas60, E);
		}
		const float EnLAirAttendu = 0.9f * FMath::Exp(-E.fumee_air_baisse_par_s * 0.5f);
		TestTrue(FString::Printf(TEXT("En l'air 0,5 s : le lissé retombe de 0,9 à %.4f (attendu %.4f)"), EnLAir, EnLAirAttendu), FMath::Abs(EnLAir - EnLAirAttendu) <= 0.002f);
		// toujours dans [0, 1]
		bool bBornes = true;
		for (const float Depart : { -1.f, 0.f, 0.6f, 2.f })
		{
			for (const float Glissement : { -3.f, 0.f, 0.7f, 5.f })
			{
				for (const float Dt : { -1.f, 0.f, Pas60, 100.f })
				{
					for (const bool bAuSol : { false, true })
					{
						for (const float Rotation : { -500.f, 0.f, 80.f })
						{
							const float Suivant = AvancerGlissementLisse(Depart, Glissement, bAuSol, Rotation, Dt, E);
							bBornes &= Suivant >= 0.f && Suivant <= 1.f;
						}
					}
				}
			}
		}
		TestTrue(TEXT("Le glissement lissé reste dans [0, 1]"), bBornes);

		// point [2.4] : la montée gagne la part de rotation de la roue (le pack : 0,5 + min(|ω| × 0,02 ; 1)) ; glissement plein depuis 0 :
		// allumée en ln(1 / (1 - seuil)) / (fumee_montee_par_s + min(|ω| × fumee_rotation_facteur ; 1)) : 1,39 s roue arrêtée, 0,46 s dès
		// 50 rad/s (1 - exp(-1,5 t) = 0,5) ; la descente et la roue en l'air n'en dépendent pas ; à 30, 60 et 144 i/s
		{
			auto AllumageAttenduS = [&E](float Rotation)
			{
				const float Part = FMath::Min(FMath::Abs(Rotation) * E.fumee_rotation_facteur, 1.f);
				return FMath::Loge(1.f / (1.f - E.fumee_seuil)) / (E.fumee_montee_par_s + Part);
			};
			// S17 (13/11) : fumée prompte (seuil 0,25, montée 2,5) : ln(1 / 0,75) / 2,5 = 0,115 s roue arrêtée, / 3,5 = 0,082 s dès 50 rad/s
			// (le pack : 1,39 s et 0,46 s, la fumée arrivait après la fin d'un drift de virage)
			TestTrue(FString::Printf(TEXT("Fumée, roue arrêtée : allumée après %.3f s de glissement plein (S17 : 0,115 s ; le pack : 1,39 s)"), AllumageAttenduS(0.f)), FMath::Abs(AllumageAttenduS(0.f) - 0.115f) <= 0.005f);
			TestTrue(FString::Printf(TEXT("Fumée, roue à 50 rad/s : allumée après %.3f s de glissement plein (S17 : 0,082 s ; le pack : 0,46 s)"), AllumageAttenduS(50.f)), FMath::Abs(AllumageAttenduS(50.f) - 0.082f) <= 0.005f);
			for (const float Rotation : { 0.f, 25.f, 50.f, 120.f, -60.f })
			{
				const float Attendu = AllumageAttenduS(Rotation);
				for (int32 Variante = 0; Variante < 3; ++Variante)
				{
					const float Dt = PasLogique[Variante];
					float LisseRoue = 0.f;
					float Allumage = -1.f;
					for (int32 Numero = 1; Numero * Dt <= 10.f; ++Numero)
					{
						LisseRoue = AvancerGlissementLisse(LisseRoue, 1.f, true, Rotation, Dt, E);
						if (Allumage < 0.f && FumeeAllumee(LisseRoue, E))
						{
							Allumage = Numero * Dt;
						}
					}
					const float Plein = LisseRoue;
					float Extinction = -1.f;
					for (int32 Numero = 1; Numero * Dt <= 10.f; ++Numero)
					{
						LisseRoue = AvancerGlissementLisse(LisseRoue, 0.f, true, Rotation, Dt, E);
						if (Extinction < 0.f && !FumeeAllumee(LisseRoue, E))
						{
							Extinction = Numero * Dt;
						}
					}
					const float ExtinctionAttendue = FMath::Loge(Plein / E.fumee_seuil) / E.fumee_descente_par_s;
					Ecrire(*this, FString::Printf(TEXT("Logique : fumée, roue à %.0f rad/s, %d i/s : allumée après %.3f s (attendu %.3f), éteinte %.3f s après (attendu %.3f)"), Rotation,
						ImagesLogique[Variante], Allumage, Attendu, Extinction, ExtinctionAttendue));
					TestTrue(FString::Printf(TEXT("Fumée, roue à %.0f rad/s, %d i/s : allumée après %.3f s (%.3f s à un pas près)"), Rotation, ImagesLogique[Variante], Allumage, Attendu),
						Allumage >= 0.f && FMath::Abs(Allumage - Attendu) <= Dt + 0.001f);
					TestTrue(FString::Printf(TEXT("Fumée, roue à %.0f rad/s, %d i/s : éteinte après %.3f s (%.3f s à un pas près : la rotation ne change pas la descente)"), Rotation,
						ImagesLogique[Variante], Extinction, ExtinctionAttendue), Extinction >= 0.f && FMath::Abs(Extinction - ExtinctionAttendue) <= Dt + 0.001f);
				}
			}
			float EnLAirTournant = 0.9f;
			for (int32 Numero = 0; Numero < 30; ++Numero)
			{
				EnLAirTournant = AvancerGlissementLisse(EnLAirTournant, 1.f, false, 80.f, Pas60, E);
			}
			TestTrue(FString::Printf(TEXT("En l'air 0,5 s, roue à 80 rad/s : le lissé retombe comme roue arrêtée (%.4f, attendu %.4f)"), EnLAirTournant, EnLAirAttendu),
				FMath::Abs(EnLAirTournant - EnLAirAttendu) <= 0.002f);
		}
		// taille selon la vitesse
		TestTrue(TEXT("Taille de la fumée : 0 à l'arrêt"), TailleFumee(0.f, E) == 0.f);
		TestTrue(FString::Printf(TEXT("Taille de la fumée : %.3f à 10 m/s (0,3)"), TailleFumee(10.f, E)), FMath::Abs(TailleFumee(10.f, E) - 0.3f) <= 0.001f);
		TestTrue(FString::Printf(TEXT("Taille de la fumée : %.3f à 100 m/s (au plus 2)"), TailleFumee(100.f, E)), FMath::Abs(TailleFumee(100.f, E) - 2.f) <= 0.001f);
		TestTrue(TEXT("Taille de la fumée : la même en marche arrière"), FMath::Abs(TailleFumee(-10.f, E) - 0.3f) <= 0.001f);
		const FLinearColor Fumee = CouleurFumee(E);
		TestTrue(FString::Printf(TEXT("Fumée gris clair : (%.4f ; %.4f ; %.4f) linéaire (0,8 sRGB = 0,6038)"), Fumee.R, Fumee.G, Fumee.B),
			FMath::Abs(Fumee.R - 0.6038f) <= 0.003f && Fumee.R == Fumee.G && Fumee.G == Fumee.B);
	}

	// ---- traces : force, début et fin, un morceau tous les trace_pas_cm (± 1 cm), à 30, 60 et 144 i/s et de 30 à 300 km/h ----
	{
		TestTrue(TEXT("Force de la trace : glissement 1 → 0,7"), FMath::Abs(ForceTrace(1.f, E) - 0.7f) <= 0.001f);
		TestTrue(TEXT("Force de la trace : glissement 0,5 → 0,2"), FMath::Abs(ForceTrace(0.5f, E) - 0.2f) <= 0.001f);
		TestTrue(TEXT("Force de la trace : glissement 0,3 ou moins → 0"), ForceTrace(0.3f, E) == 0.f && ForceTrace(0.1f, E) == 0.f);

		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			for (const float Kmh : { 30.f, 300.f })
			{
				const float Vitesse = Kmh * CmSParKmh;
				FHotPointTraceRoue Roue;
				TArray<FHotPointMorceauTrace> Morceaux;
				FVector Point = FVector::ZeroVector;
				const int32 Images = FMath::CeilToInt(2000.f / (Vitesse * Dt));
				for (int32 Numero = 0; Numero < Images; ++Numero)
				{
					AvancerTrace(Roue, Point, FVector::UpVector, 1.f, true, Vitesse, Dt, E, Morceaux);
					Point.X += Vitesse * Dt;
				}
				const double Parcouru = Point.X - Vitesse * Dt;
				double PireLongueur = 0.0;
				bool bBoutABout = Morceaux.Num() > 0 && Morceaux[0].Debut.IsNearlyZero(0.001);
				for (int32 Indice = 0; Indice < Morceaux.Num(); ++Indice)
				{
					PireLongueur = FMath::Max(PireLongueur, FMath::Abs(FVector::Dist(Morceaux[Indice].Debut, Morceaux[Indice].Fin) - E.trace_pas_cm));
					if (Indice > 0)
					{
						bBoutABout &= FVector::Dist(Morceaux[Indice - 1].Fin, Morceaux[Indice].Debut) <= 0.001;
					}
				}
				const int32 Attendus = FMath::FloorToInt(static_cast<float>(Parcouru) / E.trace_pas_cm);
				Ecrire(*this, FString::Printf(TEXT("Logique : traces à %d i/s, %.0f km/h : %d morceaux sur %.1f cm (attendu %d), longueur à %.4f cm de %.1f"), ImagesLogique[Variante], Kmh, Morceaux.Num(),
					Parcouru, Attendus, PireLongueur, E.trace_pas_cm));
				TestTrue(FString::Printf(TEXT("Traces à %d i/s, %.0f km/h : un morceau tous les %.1f cm (au pire à %.4f cm ; ± 1)"), ImagesLogique[Variante], Kmh, E.trace_pas_cm, PireLongueur), PireLongueur <= 1.0);
				TestTrue(FString::Printf(TEXT("Traces à %d i/s, %.0f km/h : %d morceaux sur %.0f cm (attendu %d ± 1)"), ImagesLogique[Variante], Kmh, Morceaux.Num(), Parcouru, Attendus), FMath::Abs(Morceaux.Num() - Attendus) <= 1);
				TestTrue(FString::Printf(TEXT("Traces à %d i/s, %.0f km/h : morceaux bout à bout depuis la première place"), ImagesLogique[Variante], Kmh), bBoutABout);
				TestTrue(FString::Printf(TEXT("Traces à %d i/s, %.0f km/h : force du glissement plein (%.2f)"), ImagesLogique[Variante], Kmh, Morceaux.Num() > 0 ? Morceaux.Last().ForceFin : -1.f),
					Morceaux.Num() > 0 && FMath::Abs(Morceaux.Last().ForceFin - ForceTrace(1.f, E)) <= 0.001f);
			}
		}

		// début au-delà de trace_debut, suite tant que la force reste au-dessus de 0, fin à 0 ou en quittant le sol
		{
			const float Vitesse = 30.f * CmSParKmh;
			FHotPointTraceRoue Roue;
			TArray<FHotPointMorceauTrace> Morceaux;
			FVector Point = FVector::ZeroVector;
			auto Rouler = [&](float Glissement, bool bAuSol, int32 Images)
			{
				for (int32 Numero = 0; Numero < Images; ++Numero)
				{
					AvancerTrace(Roue, Point, FVector::UpVector, Glissement, bAuSol, Vitesse, Pas60, E, Morceaux);
					Point.X += Vitesse * Pas60;
				}
			};
			Rouler(E.trace_retrait + E.trace_debut * 0.8f, true, 60);
			TestTrue(FString::Printf(TEXT("Force %.3f (sous %.2f) : la trace ne commence pas"), E.trace_debut * 0.8f, E.trace_debut), !Roue.bEnCours && Morceaux.Num() == 0);
			Rouler(E.trace_retrait + E.trace_debut * 1.2f, true, 60);
			const int32 ApresDebut = Morceaux.Num();
			TestTrue(FString::Printf(TEXT("Force %.3f : la trace commence (%d morceaux en 1 s)"), E.trace_debut * 1.2f, ApresDebut), Roue.bEnCours && ApresDebut > 0);
			Rouler(E.trace_retrait + E.trace_debut * 0.4f, true, 60);
			TestTrue(TEXT("Force retombée sous trace_debut mais au-dessus de 0 : la trace continue"), Roue.bEnCours && Morceaux.Num() > ApresDebut);
			Rouler(E.trace_retrait, true, 1);
			TestFalse(TEXT("Force 0 : la trace s'arrête"), Roue.bEnCours);
			Rouler(1.f, true, 30);
			TestTrue(TEXT("Glissement plein : la trace reprend"), Roue.bEnCours);
			Rouler(1.f, false, 1);
			TestFalse(TEXT("Roue en l'air : la trace s'arrête"), Roue.bEnCours);
		}

		// téléportation (R) : aucun morceau entre l'ancienne et la nouvelle place ; Couper() aussi
		{
			const float Vitesse = 30.f * CmSParKmh;
			FHotPointTraceRoue Roue;
			TArray<FHotPointMorceauTrace> Morceaux;
			FVector Point = FVector::ZeroVector;
			for (int32 Numero = 0; Numero < 60; ++Numero)
			{
				AvancerTrace(Roue, Point, FVector::UpVector, 1.f, true, Vitesse, Pas60, E, Morceaux);
				Point.X += Vitesse * Pas60;
			}
			const double FinAvant = Point.X;
			Point = FVector(10000.f, 0.f, 0.f);
			for (int32 Numero = 0; Numero < 60; ++Numero)
			{
				AvancerTrace(Roue, Point, FVector::UpVector, 1.f, true, Vitesse, Pas60, E, Morceaux);
				Point.X += Vitesse * Pas60;
			}
			bool bRienEntre = true;
			int32 Apres = 0;
			for (const FHotPointMorceauTrace& Morceau : Morceaux)
			{
				const bool bAvant = Morceau.Fin.X <= FinAvant + 0.001;
				const bool bApres = Morceau.Debut.X >= 10000.0 - 0.001;
				bRienEntre &= bAvant || bApres;
				Apres += bApres ? 1 : 0;
			}
			TestTrue(TEXT("Téléportation : aucun morceau entre l'ancienne et la nouvelle place"), bRienEntre);
			TestTrue(FString::Printf(TEXT("Téléportation : la trace reprend à la nouvelle place (%d morceaux)"), Apres), Apres > 0);

			Roue.Couper();
			const int32 AvantCoupe = Morceaux.Num();
			AvancerTrace(Roue, Point + FVector(20.f, 0.f, 0.f), FVector::UpVector, 1.f, true, Vitesse, Pas60, E, Morceaux);
			AvancerTrace(Roue, Point + FVector(25.f, 0.f, 0.f), FVector::UpVector, 1.f, true, Vitesse, Pas60, E, Morceaux);
			TestEqual(TEXT("Couper() : aucun morceau depuis l'ancienne place"), Morceaux.Num(), AvantCoupe);
		}

		// une voiture qui tourne sur elle-même à 360°/s, glissement plein (relecture, tâche 6) : le bas d'une roue à 157 cm du centre va à
		// ω × r ≈ 986 cm/s alors que le centre ne bouge pas ; avec la vitesse du point de la roue (VitessePointCmS, ce que le composant
		// d'effets donne à la trace), elle n'est jamais coupée et pose le même nombre de morceaux à 30, 60 et 144 i/s (à 3 près : ce sont des
		// cordes d'un cercle), autant que l'arc parcouru à 10 % près ; avec la vitesse du centre (0), la trace était coupée à chaque image à
		// 30 i/s (une corde de 32,8 cm, plus d'un pas) et ne posait rien
		{
			const double RayonCm = 157.0;
			const double RotationRadS = 2.0 * UE_DOUBLE_PI;
			const double DureeS = 2.0;
			const double Arc = RotationRadS * RayonCm * DureeS / E.trace_pas_cm;
			int32 Moins = TNumericLimits<int32>::Max();
			int32 Plus = 0;
			int32 Reprises = 0;
			bool bArc = true;
			FString Detail;
			for (int32 Variante = 0; Variante < 3; ++Variante)
			{
				const float Dt = PasLogique[Variante];
				const int32 Images = FMath::RoundToInt(DureeS / Dt);
				FHotPointTraceRoue Roue;
				TArray<FHotPointMorceauTrace> Morceaux;
				int32 ReprisesIci = 0;
				for (int32 Numero = 0; Numero < Images; ++Numero)
				{
					const double Angle = RotationRadS * Numero * Dt;
					const FVector Bras(RayonCm * FMath::Cos(Angle), RayonCm * FMath::Sin(Angle), 0.0);
					const float Vitesse = VitessePointCmS(FVector::ZeroVector, FVector(0.0, 0.0, RotationRadS), Bras);
					const bool bEnCoursAvant = Roue.bEnCours;
					const int32 Avant = Morceaux.Num();
					AvancerTrace(Roue, Bras, FVector::UpVector, 1.f, true, Vitesse, Dt, E, Morceaux);
					// une coupure : la trace repart de la place de la roue, sans morceau
					ReprisesIci += bEnCoursAvant && Morceaux.Num() == Avant && Roue.DernierPoint.Equals(Bras, 1.e-6) ? 1 : 0;
				}
				Moins = FMath::Min(Moins, Morceaux.Num());
				Plus = FMath::Max(Plus, Morceaux.Num());
				Reprises += ReprisesIci;
				bArc &= FMath::Abs(Morceaux.Num() - Arc) <= 0.1 * Arc;
				Detail += FString::Printf(TEXT("%s%d i/s : %d morceaux, %d coupure(s)"), Detail.IsEmpty() ? TEXT("") : TEXT(" ; "), ImagesLogique[Variante], Morceaux.Num(), ReprisesIci);
			}
			const float VitessePoint = VitessePointCmS(FVector(100.f, 0.f, 0.f), FVector(0.0, 0.0, RotationRadS), FVector(0.0, RayonCm, 0.0));
			Ecrire(*this, FString::Printf(TEXT("Logique : traces d'une voiture qui tourne sur elle-même à 360°/s, roue à %.0f cm du centre (%.0f cm/s) : %s ; arc %.1f pas"), RayonCm,
				RotationRadS * RayonCm, *Detail, Arc));
			TestTrue(FString::Printf(TEXT("Traces, voiture qui tourne sur elle-même : jamais coupées, autant de morceaux à 30, 60 et 144 i/s (à 3 près) et que l'arc (%.1f pas, à 10 %%) : %s"), Arc, *Detail),
				Reprises == 0 && Plus - Moins <= 3 && bArc && Moins > 0);
			TestTrue(FString::Printf(TEXT("VitessePointCmS : centre à 100 cm/s vers +X, rotation de 2π rad/s, bras de %.0f cm vers +Y : |100 - 2π × %.0f| = %.1f cm/s (%.1f)"), RayonCm, RayonCm,
				FMath::Abs(100.0 - RotationRadS * RayonCm), VitessePoint), FMath::IsNearlyEqual(static_cast<double>(VitessePoint), FMath::Abs(100.0 - RotationRadS * RayonCm), 0.01));
		}

		// le tampon partagé : au plus trace_morceaux morceaux, les plus vieux réécrits
		{
			FHotPointTamponTraces Tampon(E.trace_morceaux);
			int32 DerniereCase = -1;
			for (int32 Numero = 0; Numero < 2500; ++Numero)
			{
				FHotPointMorceauTrace Morceau;
				Morceau.Debut = FVector(static_cast<double>(Numero), 0.0, 0.0);
				DerniereCase = Tampon.Ajouter(Morceau);
			}
			TestEqual(TEXT("Tampon : capacité trace_morceaux (1 000)"), Tampon.Capacite(), 1000);
			TestEqual(TEXT("Tampon : 2 500 morceaux posés, 1 000 gardés"), Tampon.Num(), 1000);
			TestEqual(TEXT("Tampon : le 2 500e morceau dans la case 499"), DerniereCase, 2499 % 1000);
			TestEqual(TEXT("Tampon : la prochaine case est celle du plus vieux (500)"), Tampon.ProchaineCase(), 500);
			TestTrue(TEXT("Tampon : case 499 = le dernier posé, case 500 = le plus vieux gardé (n° 1 500)"),
				FMath::IsNearlyEqual(Tampon.Morceau(499).Debut.X, 2499.0) && FMath::IsNearlyEqual(Tampon.Morceau(500).Debut.X, 1500.0));
			FHotPointTamponTraces Vide(0);
			TestTrue(TEXT("Tampon sans case : rien n'est gardé"), Vide.Ajouter(FHotPointMorceauTrace()) == -1 && Vide.Num() == 0);
		}

		// les coins d'un morceau : bande de 2 × trace_demi_largeur_cm, trace_hauteur_cm au-dessus du sol
		{
			FHotPointMorceauTrace Morceau;
			Morceau.Debut = FVector::ZeroVector;
			Morceau.Fin = FVector(E.trace_pas_cm, 0.f, 0.f);
			FVector Coins[4];
			CoinsMorceau(Morceau, E, Coins);
			const float L = E.trace_demi_largeur_cm;
			const float H = E.trace_hauteur_cm;
			TestEqual(TEXT("Coin 0 : début, à gauche"), Coins[0], FVector(0.f, -L, H), 0.001f);
			TestEqual(TEXT("Coin 1 : début, à droite"), Coins[1], FVector(0.f, L, H), 0.001f);
			TestEqual(TEXT("Coin 2 : fin, à droite"), Coins[2], FVector(E.trace_pas_cm, L, H), 0.001f);
			TestEqual(TEXT("Coin 3 : fin, à gauche"), Coins[3], FVector(E.trace_pas_cm, -L, H), 0.001f);
			TestTrue(FString::Printf(TEXT("Largeur de la trace %.1f cm (26)"), FVector::Dist(Coins[0], Coins[1])), FMath::IsNearlyEqual(FVector::Dist(Coins[0], Coins[1]), 26.0, 0.001));
			const FLinearColor Trace = CouleurTrace(E);
			TestTrue(TEXT("Trace presque noire"), Trace.R < 0.01f && Trace.R == Trace.G && Trace.G == Trace.B);
		}
	}

	// ---- étincelles : seuils des Hypothèses (15 / 40 km/h), fenêtre de 0,1 s ----
	{
		TestTrue(TEXT("Choc à 10 km/h : aucune étincelle"), Etincelles(10.f, E) == EHotPointEtincelles::Aucune);
		TestTrue(TEXT("Choc à 15 km/h : aucune (au-delà seulement)"), Etincelles(15.f, E) == EHotPointEtincelles::Aucune);
		TestTrue(TEXT("Choc à 16 km/h : petites étincelles"), Etincelles(16.f, E) == EHotPointEtincelles::Petites);
		TestTrue(TEXT("Choc à 40 km/h : petites"), Etincelles(40.f, E) == EHotPointEtincelles::Petites);
		TestTrue(TEXT("Choc à 41 km/h : grosses étincelles"), Etincelles(41.f, E) == EHotPointEtincelles::Grosses);
		TestTrue(TEXT("Choc à -60 km/h : grosses"), Etincelles(-60.f, E) == EHotPointEtincelles::Grosses);
		TestFalse(TEXT("Deux gerbes à 0,05 s : la seconde refusée"), EtincellesPermises(0.05f, E));
		TestTrue(TEXT("Deux gerbes à 0,1 s : permise"), EtincellesPermises(0.1f, E));
	}

	// ---- turbo : l'effet part de 0,2, plein en 0,2 s, retombé en 0,6 s ; feux arrière 15 puis 1 en 0,25 s ----
	{
		TestTrue(FString::Printf(TEXT("Turbo allumé : l'effet part de %.2f"), AvancerNiveauTurbo(0.f, true, 0.f, E)), FMath::Abs(AvancerNiveauTurbo(0.f, true, 0.f, E) - E.turbo_effet_depart) <= 0.001f);
		for (int32 Variante = 0; Variante < 3; ++Variante)
		{
			const float Dt = PasLogique[Variante];
			float Niveau = 0.f;
			int32 Images = 0;
			while (Niveau < 1.f && Images * Dt < 5.f)
			{
				Niveau = AvancerNiveauTurbo(Niveau, true, Dt, E);
				++Images;
			}
			const float Montee = Images * Dt;
			Images = 0;
			while (Niveau > 0.f && Images * Dt < 5.f)
			{
				Niveau = AvancerNiveauTurbo(Niveau, false, Dt, E);
				++Images;
			}
			const float Retombee = Images * Dt;
			Ecrire(*this, FString::Printf(TEXT("Logique : turbo à %d i/s : plein en %.3f s, retombé en %.3f s"), ImagesLogique[Variante], Montee, Retombee));
			TestTrue(FString::Printf(TEXT("Turbo à %d i/s : plein en %.3f s (%.1f s à un pas près)"), ImagesLogique[Variante], Montee, E.turbo_montee_s), FMath::Abs(Montee - E.turbo_montee_s) <= Dt + 0.001f);
			TestTrue(FString::Printf(TEXT("Turbo à %d i/s : retombé en %.3f s (%.1f s à un pas près)"), ImagesLogique[Variante], Retombee, E.turbo_retombee_s), FMath::Abs(Retombee - E.turbo_retombee_s) <= Dt + 0.001f);
		}
		float Feux = E.feux_intensite;
		Feux = AvancerFeuxArriere(Feux, true, Pas60, E);
		TestTrue(FString::Printf(TEXT("Turbo : feux arrière à %.1f (15)"), Feux), FMath::Abs(Feux - 15.f) <= 0.001f);
		float Feux125 = Feux;
		for (int32 Numero = 0; Numero < 15; ++Numero)
		{
			Feux = AvancerFeuxArriere(Feux, false, Pas60, E);
			if (Numero == 6)
			{
				Feux125 = Feux;
			}
		}
		TestTrue(FString::Printf(TEXT("Turbo lâché depuis 0,117 s : feux à %.2f (entre 1 et 15, vers 8)"), Feux125), Feux125 > 7.f && Feux125 < 9.5f);
		TestTrue(FString::Printf(TEXT("Turbo lâché depuis 0,25 s : feux revenus à %.2f (1)"), Feux), FMath::Abs(Feux - E.feux_intensite) <= 0.01f);
	}

	// ---- police : gyrophares à 540 ± 5°/s, halos 0,25 s allumés / 2,0 s éteints ----
	{
		double PireVitesse = 0.0;
		bool bDansLeTour = true;
		for (int32 Numero = 1; Numero <= 240; ++Numero)
		{
			const double Avant = AngleGyrophareDeg((Numero - 1) * Pas60, E);
			const double Apres = AngleGyrophareDeg(Numero * Pas60, E);
			bDansLeTour &= Apres >= 0.0 && Apres < 360.0;
			PireVitesse = FMath::Max(PireVitesse, FMath::Abs(FMath::FindDeltaAngleDegrees(Avant, Apres) / Pas60 - 540.0));
		}
		TestTrue(FString::Printf(TEXT("Gyrophares : 540°/s à %.3f°/s près (± 5)"), PireVitesse), PireVitesse <= 5.0);
		TestTrue(TEXT("Gyrophares : angle entre 0 et 360°"), bDansLeTour);
		TestTrue(FString::Printf(TEXT("Gyrophares : demi-tour en 1/3 s (%.2f°)"), AngleGyrophareDeg(1.0 / 3.0, E)), FMath::Abs(AngleGyrophareDeg(1.0 / 3.0, E) - 180.f) <= 0.01f);

		TestTrue(TEXT("Halo allumé à 0,1 s"), HaloAllume(0.1, 0.f, E));
		TestTrue(TEXT("Halo allumé à 0,24 s"), HaloAllume(0.24, 0.f, E));
		TestFalse(TEXT("Halo éteint à 0,26 s"), HaloAllume(0.26, 0.f, E));
		TestFalse(TEXT("Halo éteint à 2,2 s"), HaloAllume(2.2, 0.f, E));
		TestTrue(TEXT("Halo rallumé à 2,26 s (cycle de 2,25 s)"), HaloAllume(2.26, 0.f, E));
		TestFalse(TEXT("Halo décalé de 0,1 s : éteint à 0,2 s"), HaloAllume(0.2, 0.1f, E));
		int32 Allume = 0, Mesures = 0;
		for (double Temps = 0.0; Temps < 9.0; Temps += 0.001)
		{
			Allume += HaloAllume(Temps, 0.f, E) ? 1 : 0;
			++Mesures;
		}
		const double Part = static_cast<double>(Allume) / Mesures;
		TestTrue(FString::Printf(TEXT("Halos : allumés %.4f du temps (0,25 / 2,25 = 0,1111)"), Part), FMath::Abs(Part - E.halo_allume_s / (E.halo_allume_s + E.halo_eteint_s)) <= 0.002);
		const FColor Gyrophare = CouleurGyrophare(E).ToFColor(true);
		TestTrue(FString::Printf(TEXT("Gyrophares bleus #%02X%02X%02X (#3A7BFF à 1 près)"), Gyrophare.R, Gyrophare.G, Gyrophare.B),
			FMath::Abs(Gyrophare.R - 0x3A) <= 1 && FMath::Abs(Gyrophare.G - 0x7B) <= 1 && FMath::Abs(Gyrophare.B - 0xFF) <= 1);
	}

	// ---- flash : 1,00 / 0,65 / 0,00 à 20 / 50 / 80 m (± 0,02) ----
	{
		const float F20 = ForceFlash(2000.f, E);
		const float F50 = ForceFlash(5000.f, E);
		const float F80 = ForceFlash(8000.f, E);
		Ecrire(*this, FString::Printf(TEXT("Logique : flash %.3f / %.3f / %.3f à 20 / 50 / 80 m"), F20, F50, F80));
		TestTrue(FString::Printf(TEXT("Flash à 20 m : %.3f (1,00 ± 0,02)"), F20), FMath::Abs(F20 - 1.f) <= 0.02f);
		TestTrue(FString::Printf(TEXT("Flash à 50 m : %.3f (0,65 ± 0,02)"), F50), FMath::Abs(F50 - 0.65f) <= 0.02f);
		TestTrue(FString::Printf(TEXT("Flash à 80 m : %.3f (0,00 ± 0,02)"), F80), FMath::Abs(F80) <= 0.02f);
		TestTrue(FString::Printf(TEXT("Flash à 30 m : %.3f (0,92 dans le pack)"), ForceFlash(3000.f, E)), FMath::Abs(ForceFlash(3000.f, E) - 0.92f) <= 0.01f);
		TestTrue(TEXT("Flash plein tout près (5 m), rien loin (100 m)"), ForceFlash(500.f, E) == 1.f && ForceFlash(10000.f, E) == 0.f);
		bool bDescend = true;
		for (int32 Metres = 0; Metres < 100; ++Metres)
		{
			bDescend &= ForceFlash((Metres + 1) * 100.f, E) <= ForceFlash(Metres * 100.f, E);
		}
		TestTrue(TEXT("Flash : ne fait que baisser avec la distance"), bDescend);
	}
	return true;
}

// ============================================================================================================
// Tâche 3 : les caméras du pack dans le jeu (UHotPointCameraPack, posé par le tour d'essai ; touche C), sur un sol plat
// ============================================================================================================

namespace HotPointT02qVues
{
	/** 06/12 : l'ancienne ville (L_Ville) retirée : un sol plat créé par l'essai (celui de HotPoint.T02q.Effets), le tour d'essai
	 *  posé en lieu libre au départ des effets (x, y, z [cm], lacet [degrés]) */
	static const TCHAR* const LieuTour = TEXT("-90000,0,0,0");

	// ---- Les seuils de la fiche (« Chiffres visés », tâche 3, points de vigilance 1 à 3) ----

	/** Chaque vue du pack à l'arrêt : sa place à ± 2 cm de sa ligne de Data/CamerasVoitures.csv [cm] ; son champ à 0,01° près */
	constexpr double PlaceToleranceCm = 2.0;
	constexpr double ChampToleranceDeg = 0.01;
	/**
	 * Son orientation dans le repère de la voiture, au tangage de sa ligne, ni lacet ni roulis : à 0,1° près, plus la secousse du ralenti des
	 * vues poursuite et éloignée (secousse_ralenti_rotation_deg par axe au plus) et, pour les vues du bras, le roulis de la voiture arrêtée
	 * (le bras garde l'horizon droit) [degrés]
	 */
	constexpr double OrientationToleranceDeg = 0.1;
	/** Le flou de mouvement du pack : les chiffres de Data/Effets.csv à 0,0001 près */
	constexpr float FlouTolerance = 1.e-4f;
	/** Retour à la 20/20 (point de vigilance 1) : la même vue qu'au départ, place [cm], tangage et champ [degrés] */
	constexpr double RetourPlaceCm = 0.5, RetourAngleDeg = 0.05;
	/** La voiture arrêtée : sous 0,5 km/h et ses 4 roues au sol pendant 1 s, 15 s au plus après être monté [km/h, s] */
	constexpr double ArretKmh = 0.5, ArretTenuS = 1.0, ArretDelaiS = 15.0;
	/** La touche C tenue 0,1 s ; la vue change dans les 0,5 s ; la mesure 3 images après le changement (le temps que la vue soit posée) */
	constexpr double ToucheTenueS = 0.1, ToucheDelaiS = 0.5;
	constexpr int32 ImagesAvantMesure = 3;
	/**
	 * Le mur (point de vigilance 3) : sa face à mi-chemin entre l'arrière de la voiture et la caméra poursuite (au moins 50 cm derrière
	 * l'arrière), 40 cm d'épaisseur, 10 m de large, 6 m de haut dont 50 cm sous la route ; la caméra arrêtée devant sa face, à 40 cm au plus
	 * (la sonde fait 12 cm de rayon) [cm]
	 */
	constexpr double MurEcartMinCm = 50.0, MurEpaisseurCm = 40.0, MurLargeurCm = 1000.0, MurHauteurCm = 600.0, MurEnterreCm = 50.0, MurPlusLoinCm = 40.0;
	/** Tab (point de vigilance 2) : une autre voiture du pack, avec sa propre ligne, dont la vue éloignée est à plus de 10 cm de celle du départ [cm] */
	constexpr double AutreVoitureEcartMinCm = 10.0;
	/** F7 : la voiture reposée observée jusqu'à l'arrêt (sous ArretKmh pendant 0,5 s), 3 s au plus [s] */
	constexpr double F7TenuS = 0.5, F7DelaiS = 3.0;
	/** Durée la plus longue d'une étape [s de jeu] ; temps réel : la partie prête en 600 s au plus (chargement de la carte) */
	constexpr double EtapeMaxS = 30.0, PreteDelaiS = 600.0;
	/**
	 * Point [3.2] : les lignes relues au plus une fois par seconde : observées 2,5 s (2 ou 3 lectures, jamais une par image) ; lecture ratée
	 * observée 1,6 s (reprise au moins une fois, au plus 3 lectures), puis lue de nouveau dans les 1,2 s une fois le fichier lisible [s]
	 */
	constexpr double RelectureObserveeS = 2.5, RateeObserveeS = 1.6, RepriseDelaiS = 1.2;
	constexpr int32 RelecturesMin = 2, RelecturesMax = 3;
	/** Point [3.3] : le turbo du serveur observé après turbo_montee_s + 0,1 s (effet plein à 0,99 près), puis lâché turbo_retombee_s + 0,1 s [s] */
	constexpr double TurboMargeS = 0.1;
	constexpr float TurboPlein = 0.99f, TurboRetombe = 0.01f;
	/** Point [3.5] : cap de la voiture tourné de 90° ; le bras à son cap à 1° près et son pivot à 1 cm près dès l'image suivante [degrés, cm] */
	constexpr double CapTourneDeg = 90.0, CapVuMinDeg = 80.0;
	constexpr double BrasRecaleDeg = 1.0, BrasRecaleCm = 1.0;
	/** Point [3.4] : la matière qui tient lieu de M_OeilPoisson pour l'essai (une matière du moteur, pas de post-traitement : le rendu l'ignore) */
	static const TCHAR* const MatiereEssaiOeil = TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent");

	/** Le temps de jeu fixe de l'essai (images par seconde ; la physique reste à 60 pas par seconde), comme les essais de T02p */
	static void TempsFixe(double ImagesParSeconde)
	{
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / ImagesParSeconde);
		if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			MaxFps->Set(0);
		}
	}

	static FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/T02q");
	}

	/** Le repère de la voiture, comme le modificateur le prend : origine au sol sous son centre, axes de la voiture, sans échelle */
	static FTransform Repere(const AHotPointVoiture* V)
	{
		return FTransform(V->GetActorQuat(), V->GetActorTransform().TransformPositionNoScale(V->GetSolSousCentreLocal()));
	}

	/** La voiture du pack d'une voiture : sa ligne dans les tableaux du plugin (NomVoiture ; vide : celle du départ) */
	static FName VoitureDuPack(const AHotPointVoiture* V)
	{
		return V->GetNomVoiture().IsEmpty() ? HotPointVoitureDVK::VoitureDepart() : FName(*V->GetNomVoiture());
	}

	/**
	 * La 20/20 notée, voiture arrêtée, avec ses chiffres de la fiche (« Chiffres visés » ; les seuils de T02z.Plat.60 et T02p.Plat.60) :
	 * 525 ± 15 cm derrière l'arrière, 205 ± 15 cm au-dessus du sol sous le centre, moins de 15 cm de côté, champ ChampArretDeg et tangage
	 * -PlongeeDeg à 1° près. Relecture, tâche 6 : vérifiée aussi quand les modificateurs du pack (130) et du flash (131) sont dans la chaîne
	 * de la caméra (le lanceur du créateur, -HotPointParcours) ; Detail : les mesures
	 */
	constexpr double VingtReculCm = 525.0, VingtHauteurCm = 205.0, VingtToleranceCm = 15.0, VingtToleranceDeg = 1.0;
	static bool EstLaVingtSurVingt(const AHotPointVoiture* V, const FMinimalViewInfo& Vue, FString& Detail)
	{
		const FVector Local = Repere(V).InverseTransformPositionNoScale(Vue.Location);
		const double Recul = -Local.X - V->GetDemiLongueurCm();
		Detail = FString::Printf(TEXT("%.1f cm derrière l'arrière, %.1f cm au-dessus du sol, %.1f cm de côté, tangage %.2f°, champ %.2f°"), Recul, Local.Z, Local.Y, Vue.Rotation.Pitch, Vue.FOV);
		return FMath::Abs(Recul - VingtReculCm) < VingtToleranceCm && FMath::Abs(Local.Z - VingtHauteurCm) < VingtToleranceCm && FMath::Abs(Local.Y) < VingtToleranceCm
			&& FMath::Abs(Vue.FOV - HotPointCameraVoitureCalcul::ChampArretDeg) < VingtToleranceDeg && FMath::Abs(Vue.Rotation.Pitch + HotPointCameraVoitureCalcul::PlongeeDeg) < VingtToleranceDeg;
	}
}

/**
 * Point [3.3] : le turbo décidé par le serveur, sans touche de turbo sur cette machine. À chaque image, après la voiture (qui remplit son
 * Tableau dans son Tick) et avant la caméra (les objets du monde passent juste avant UpdateCameraManager, LevelTick.cpp), Tableau.bTurbo est
 * mis à vrai, comme la réplication du tableau du serveur le ferait chez un invité.
 */
class FHotPointT02qTurboServeur : public FTickableGameObject
{
public:
	FHotPointT02qTurboServeur(UWorld* InMonde, AHotPointVoiture* InVoiture) : Monde(InMonde), Voiture(InVoiture) {}

	virtual void Tick(float DeltaTime) override
	{
		if (AHotPointVoiture* V = Voiture.Get())
		{
			const_cast<FHotPointTableauVoiture&>(V->GetTableau()).bTurbo = true;
			++Images;
		}
	}
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(FHotPointT02qTurboServeur, STATGROUP_Tickables); }
	virtual UWorld* GetTickableGameObjectWorld() const override { return Monde.Get(); }
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Always; }

	/** Images où le turbo du serveur a été posé */
	int32 Images = 0;

private:
	TWeakObjectPtr<UWorld> Monde;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
};

/** L'essai des vues en cours (solo) : ce que les étapes partagent */
struct FHotPointT02qVuesEssai
{
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	TWeakObjectPtr<AStaticMeshActor> Mur;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	/** Images depuis le début de l'étape (0 : l'image où elle commence) */
	int32 Images = 0;
	TMap<FString, double> Mesures;
	TArray<FString> Bilan;

	/** Les réglages lus par l'essai lui-même : Data/Effets.csv, la ligne de caméra de la voiture du départ et son nom */
	FHotPointLigneEffets E;
	FHotPointLigneCameraVoiture C;
	FName Ligne;
	/** Tab : l'autre voiture du pack choisie, sa ligne de caméra */
	FName AutreLigne;
	FHotPointLigneCameraVoiture AutreC;
	/** La 20/20 du départ : place dans le repère de la voiture [cm], tangage et champ [degrés] */
	FVector Depart2020 = FVector::ZeroVector;
	double Depart2020Tangage = 0.0;
	double Depart2020Champ = 0.0;
	/** La face du mur, dans le repère de la voiture [cm] */
	double FaceMurX = 0.0;
	/** Point [3.3] : le turbo du serveur posé à chaque image (nul : la voiture remplit son tableau seule) */
	TUniquePtr<FHotPointT02qTurboServeur> TurboServeur;
	/** Point [3.4] : l'instance de l'œil de poisson vue en GoPro (elle doit rester la même) */
	TWeakObjectPtr<UMaterialInstanceDynamic> InstanceOeil;

	AHotPointVoiture* V() const { return Voiture.Get(); }
	APlayerController* Ctrl() const { return Controleur.Get(); }
	UHotPointCameraPack* Pack() const { return UHotPointCameraPack::Trouver(Ctrl()); }
	double& M(const TCHAR* Cle) { return Mesures.FindOrAdd(Cle); }

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02q vues : %s"), *Texte);
		Bilan.Add(Texte);
	}

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(FString::Printf(TEXT("vues : %s"), *Message), bCondition);
		return bCondition;
	}

	/** Le point de vue posé à la dernière image (celui que l'écran montre) */
	const FMinimalViewInfo& Pov() const { return Ctrl()->PlayerCameraManager->GetCameraCacheView(); }

	/** La place du point de vue dans le repère de la voiture [cm] */
	FVector PlaceLocale() const { return HotPointT02qVues::Repere(V()).InverseTransformPositionNoScale(Pov().Location); }

	/** L'orientation du point de vue dans le repère de la voiture */
	FRotator RotationLocale() const { return (HotPointT02qVues::Repere(V()).GetRotation().Inverse() * FQuat(Pov().Rotation)).Rotator(); }

	/** Le flou de mouvement du pack dans les mélanges de post-traitement de la caméra (dernière image) : vrai s'il y est, ses chiffres.
	 *  Le pack pose la quantité ET le plafond (HotPointCameraPack.cpp) ; le flou de conduite de S17 (13/11, conduite_flou de Data/Effets.csv,
	 *  quantité seule, toutes vues) n'est pas celui du pack : FlouDeConduite */
	bool FlouDuPack(float& Quantite, float& Max) const
	{
		const TArray<FPostProcessSettings>* Reglages = nullptr;
		const TArray<float>* Poids = nullptr;
		Ctrl()->PlayerCameraManager->GetCachedPostProcessBlends(Reglages, Poids);
		for (int32 Index = 0; Reglages && Poids && Index < Reglages->Num() && Index < Poids->Num(); ++Index)
		{
			const FPostProcessSettings& R = (*Reglages)[Index];
			if (R.bOverride_MotionBlurAmount && R.bOverride_MotionBlurMax && (*Poids)[Index] > 0.f)
			{
				Quantite = R.MotionBlurAmount;
				Max = R.MotionBlurMax;
				return true;
			}
		}
		return false;
	}

	/** Le flou de conduite de S17 (quantité seule, sans plafond) dans les mélanges de la dernière image : vrai s'il y est, sa quantité */
	bool FlouDeConduite(float& Quantite) const
	{
		const TArray<FPostProcessSettings>* Reglages = nullptr;
		const TArray<float>* Poids = nullptr;
		Ctrl()->PlayerCameraManager->GetCachedPostProcessBlends(Reglages, Poids);
		for (int32 Index = 0; Reglages && Poids && Index < Reglages->Num() && Index < Poids->Num(); ++Index)
		{
			const FPostProcessSettings& R = (*Reglages)[Index];
			if (R.bOverride_MotionBlurAmount && !R.bOverride_MotionBlurMax && (*Poids)[Index] > 0.f)
			{
				Quantite = R.MotionBlurAmount;
				return true;
			}
		}
		return false;
	}

	/**
	 * Point [3.4] : les matières mélangées au post-traitement par les modificateurs de la caméra (dernière image) : combien, la première
	 * et son poids (poids du mélange × poids de la matière)
	 */
	int32 MatieresDuPostTraitement(UObject*& Premiere, float& Poids) const
	{
		const TArray<FPostProcessSettings>* Reglages = nullptr;
		const TArray<float>* PoidsMelange = nullptr;
		Ctrl()->PlayerCameraManager->GetCachedPostProcessBlends(Reglages, PoidsMelange);
		int32 Nombre = 0;
		Premiere = nullptr;
		Poids = 0.f;
		for (int32 Index = 0; Reglages && PoidsMelange && Index < Reglages->Num() && Index < PoidsMelange->Num(); ++Index)
		{
			for (const FWeightedBlendable& Matiere : (*Reglages)[Index].WeightedBlendables.Array)
			{
				if (Matiere.Object && Matiere.Weight > 0.f && (*PoidsMelange)[Index] > 0.f)
				{
					if (Nombre == 0)
					{
						Premiere = Matiere.Object;
						Poids = Matiere.Weight * (*PoidsMelange)[Index];
					}
					++Nombre;
				}
			}
		}
		return Nombre;
	}

	/** Notre matière d'œil de poisson existe sur le disque (faite à la tâche 5) */
	static bool OeilPoissonSurLeDisque()
	{
		return FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(UHotPointCameraPack::CheminOeilPoisson())));
	}

	/**
	 * Point [3.4] : l'œil de poisson dans la vue Vue : GoPro, la matière (si elle existe, et si l'essai ne la fait pas compter comme absente :
	 * bAbsenteForcee, point de vigilance 4) mélangée avec le poids 1 ; les autres vues, rien
	 */
	void VerifierOeilPoisson(EHotPointVueCamera Vue, const FString& Etiquette, bool bAbsenteForcee = false)
	{
		const UHotPointCameraPack* P = Pack();
		UObject* Matiere = nullptr;
		float Poids = 0.f;
		const int32 Nombre = MatieresDuPostTraitement(Matiere, Poids);
		const TCHAR* Nom = HotPointCameraPackCalcul::NomVue(Vue);
		if (Vue != EHotPointVueCamera::GoPro)
		{
			Verifier(Nombre == 0 && P && !P->OeilPoissonDemande(), FString::Printf(TEXT("%s : %s : aucun œil de poisson ni autre matière au post-traitement (%d)"), *Etiquette, Nom, Nombre));
			return;
		}
		if (OeilPoissonSurLeDisque() && !bAbsenteForcee)
		{
			Verifier(Nombre == 1 && P && P->OeilPoissonDemande() && Matiere == P->GetOeilPoisson() && FMath::Abs(Poids - 1.f) <= HotPointT02qVues::FlouTolerance,
				FString::Printf(TEXT("%s : GoPro : M_OeilPoisson mélangée au post-traitement, poids %.2f (1)"), *Etiquette, Poids));
			return;
		}
		// absente (du disque, ou comptée comme absente par l'essai) : un avertissement par recherche (l'essai compte le sien)
		Ecrire(FString::Printf(TEXT("%s : GoPro : M_OeilPoisson absente%s (%s) : %d avertissement(s) en tout, %d matière(s) au post-traitement"), *Etiquette,
			bAbsenteForcee ? TEXT(" (forcée par l'essai)") : TEXT(""), UHotPointCameraPack::CheminOeilPoisson(), P ? P->GetAvertissementsOeilPoisson() : -1, Nombre));
		Verifier(Nombre == 0 && P && !P->OeilPoissonDemande() && P->EstEnService() && P->GetAvertissementsOeilPoisson() >= 1,
			FString::Printf(TEXT("%s : GoPro sans M_OeilPoisson : aucun plantage, aucune matière, un avertissement (%d en tout)"), *Etiquette, P ? P->GetAvertissementsOeilPoisson() : -1));
	}

	/**
	 * Point [3.5] : le bras du pack recalé sur la voiture à cette image (vue du bras) : son orientation au cap de la voiture à 1° près, son
	 * pivot sur celui de la voiture à 1 cm près ; écrit le cap de la voiture et celui du bras
	 */
	void VerifierBrasRecale(const FString& Etiquette)
	{
		const UHotPointCameraPack* P = Pack();
		if (!Verifier(P && P->EstEnService() && HotPointCameraPackCalcul::EstVueDuBras(P->GetVue()), FString::Printf(TEXT("%s : une vue du bras du pack en service"), *Etiquette)))
		{
			return;
		}
		const FHotPointLigneCameraVoiture& L = P->GetReglagesCamera();
		const double CapVoiture = V()->GetActorRotation().Yaw;
		const double CapBras = P->GetLisse().RotationBras.Rotator().Yaw;
		const double EcartCap = FMath::Abs(FMath::FindDeltaAngleDegrees(CapBras, CapVoiture));
		const double EcartPivot = FVector::Dist(P->GetLisse().PivotAffiche, HotPointT02qVues::Repere(V()).TransformPositionNoScale(FVector(L.bras_x_cm, 0.f, L.bras_z_cm)));
		Ecrire(FString::Printf(TEXT("%s : cap de la voiture %.2f°, du bras %.2f° (écart %.3f°), pivot à %.3f cm ; coupure de caméra %s, recalages %d"), *Etiquette, CapVoiture, CapBras, EcartCap,
			EcartPivot, P->CoupureDemandee() ? TEXT("oui") : TEXT("non"), P->GetRecalages()));
		Verifier(EcartCap <= HotPointT02qVues::BrasRecaleDeg && EcartPivot <= HotPointT02qVues::BrasRecaleCm,
			FString::Printf(TEXT("%s : le bras au cap de la voiture dès l'image suivante (%.3f°, au plus %.0f° ; pivot %.3f cm, au plus %.0f cm)"), *Etiquette, EcartCap,
				HotPointT02qVues::BrasRecaleDeg, EcartPivot, HotPointT02qVues::BrasRecaleCm));
		Verifier(P->CoupureDemandee(), FString::Printf(TEXT("%s : coupure de caméra à cette image (point [3.1])"), *Etiquette));
	}

	/** Une touche enfoncée ou relâchée chez ce joueur, comme son clavier (son contrôleur la prend à sa prochaine image) */
	void Appuyer(const FKey& Touche, bool bEnfoncee) const
	{
		if (APlayerController* Joueur = Ctrl())
		{
			Joueur->InputKey(FInputKeyEventArgs::CreateSimulated(Touche, bEnfoncee ? IE_Pressed : IE_Released, bEnfoncee ? 1.f : 0.f));
		}
	}

	/** Une vue du pack mesurée à l'arrêt contre une ligne de caméra (Etiquette : le moment, dans les messages) */
	void VerifierVue(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& L, const FString& Etiquette)
	{
		using namespace HotPointT02qVues;
		const UHotPointCameraPack* P = Pack();
		const FMinimalViewInfo& Point = Pov();
		const FVector Ici = PlaceLocale();
		const FRotator Tourne = RotationLocale();
		const FVector Attendue = HotPointT02q::PlaceAttendue(Vue, L);
		const double TangageVise = HotPointT02q::TangageAttendu(Vue, L);
		const double ChampVise = Vue == EHotPointVueCamera::GoPro ? 140.0 : 90.0;
		const bool bBras = HotPointCameraPackCalcul::EstVueDuBras(Vue);
		const bool bRalenti = Vue == EHotPointVueCamera::Poursuite || Vue == EHotPointVueCamera::Eloignee;
		const double ToleranceAngle = OrientationToleranceDeg + (bRalenti ? E.secousse_ralenti_rotation_deg : 0.0) + (bBras ? FMath::Abs(V()->GetActorRotation().Roll) : 0.0);
		float Quantite = -1.f;
		float Max = -1.f;
		const bool bFlou = FlouDuPack(Quantite, Max);
		const double Ecart = FVector::Dist(Ici, Attendue);
		const double EcartTangage = FMath::Abs(FMath::FindDeltaAngleDegrees(Tourne.Pitch, TangageVise));
		const TCHAR* Nom = HotPointCameraPackCalcul::NomVue(Vue);
		Ecrire(FString::Printf(TEXT("%s : %s : place (%.2f ; %.2f ; %.2f) cm, attendue (%.2f ; %.2f ; %.2f) (écart %.2f cm) ; tangage %.2f° (attendu %.2f°), lacet %.2f°, roulis %.2f° ; champ %.2f° ; flou %.2f / %.1f %% ; mur %s"),
			*Etiquette, Nom, Ici.X, Ici.Y, Ici.Z, Attendue.X, Attendue.Y, Attendue.Z, Ecart, Tourne.Pitch, TangageVise, Tourne.Yaw, Tourne.Roll, Point.FOV, Quantite, Max,
			P && P->MurTouche() ? TEXT("touché") : TEXT("aucun")));
		Verifier(P && P->EstEnService() && P->GetVue() == Vue, FString::Printf(TEXT("%s : la vue « %s » du pack est en service"), *Etiquette, Nom));
		Verifier(P && !P->MurTouche(), FString::Printf(TEXT("%s : %s : aucun obstacle (la sonde n'a rien raccourci)"), *Etiquette, Nom));
		Verifier(Ecart <= PlaceToleranceCm, FString::Printf(TEXT("%s : %s à sa place de la ligne de caméra (écart %.2f cm, ± %.0f cm)"), *Etiquette, Nom, Ecart, PlaceToleranceCm));
		Verifier(EcartTangage <= ToleranceAngle && FMath::Abs(Tourne.Yaw) <= ToleranceAngle && (bBras || FMath::Abs(Tourne.Roll) <= ToleranceAngle),
			FString::Printf(TEXT("%s : %s : tangage %.2f° (attendu %.2f°), lacet %.2f°, roulis %.2f° (± %.2f°)"), *Etiquette, Nom, Tourne.Pitch, TangageVise, Tourne.Yaw, Tourne.Roll, ToleranceAngle));
		Verifier(FMath::Abs(Point.FOV - ChampVise) <= ChampToleranceDeg, FString::Printf(TEXT("%s : %s : champ %.3f° (%.0f°)"), *Etiquette, Nom, Point.FOV, ChampVise));
		Verifier(bFlou && FMath::Abs(Quantite - E.flou_quantite) <= FlouTolerance && FMath::Abs(Max - E.flou_max_pct) <= FlouTolerance,
			FString::Printf(TEXT("%s : %s : le flou de mouvement du pack (%.2f / %.1f %% ; Data/Effets.csv : %.2f / %.1f %%)"), *Etiquette, Nom, Quantite, Max, E.flou_quantite, E.flou_max_pct));
		VerifierOeilPoisson(Vue, Etiquette);
	}

	/** Une vue du bras derrière le mur de l'essai : arrêtée devant sa face par la sonde */
	void VerifierMur(EHotPointVueCamera Vue)
	{
		using namespace HotPointT02qVues;
		const UHotPointCameraPack* P = Pack();
		const double X = PlaceLocale().X;
		const double XSansMur = P ? Repere(V()).InverseTransformPositionNoScale(P->GetDerniereVue().Lieu).X : 0.0;
		const TCHAR* Nom = HotPointCameraPackCalcul::NomVue(Vue);
		Ecrire(FString::Printf(TEXT("mur : %s : caméra à X = %.1f cm (face du mur à %.1f cm ; sans le mur : %.1f cm), sonde %s"), Nom, X, FaceMurX, XSansMur,
			P && P->MurTouche() ? TEXT("arrêtée") : TEXT("libre")));
		Verifier(P && P->EstEnService() && P->GetVue() == Vue && P->MurTouche(), FString::Printf(TEXT("mur : %s : la sonde a arrêté la caméra"), Nom));
		Verifier(X >= FaceMurX && X <= FaceMurX + MurPlusLoinCm,
			FString::Printf(TEXT("mur : %s : la caméra devant le mur, pas au travers (X %.1f cm, face %.1f cm, à %.0f cm au plus)"), Nom, X, FaceMurX, MurPlusLoinCm));
		Verifier(XSansMur < FaceMurX, FString::Printf(TEXT("mur : %s : sans la sonde, elle serait derrière le mur (X %.1f cm)"), Nom, XSansMur));
	}
};

struct FHotPointT02qVuesEtape
{
	FString Nom;
	TFunction<void(FHotPointT02qVuesEssai&)> Debut;
	TFunction<bool(FHotPointT02qVuesEssai&)> Boucle;
};

namespace HotPointT02qVues
{
	/**
	 * Un appui sur la vraie touche C (clavier simulé, pris par le tour d'essai) : tenue 0,1 s ; la vue doit changer pour la suivante dans
	 * les 0,5 s ; Mesure, 3 images après le changement
	 */
	static void AjouterAppuiC(TArray<FHotPointT02qVuesEtape>& Etapes, const FString& Nom, TFunction<void(FHotPointT02qVuesEssai&)> Mesure)
	{
		Etapes.Add({ Nom,
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("vue_avant")) = P ? static_cast<double>(P->GetVue()) : -1.0;
				E.M(TEXT("relachee")) = 0.0;
				E.M(TEXT("image_change")) = -1.0;
				E.M(TEXT("coupures_avant")) = P ? P->GetCoupures() : 0;
				E.M(TEXT("coupures_en_trop")) = 0.0;
				E.Appuyer(EKeys::C, true);
			},
			[Nom, Mesure](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				if (E.M(TEXT("relachee")) == 0.0 && E.Depuis >= ToucheTenueS)
				{
					E.Appuyer(EKeys::C, false);
					E.M(TEXT("relachee")) = 1.0;
				}
				// point [3.1] : après l'image du changement, plus aucune coupure de caméra
				if (E.M(TEXT("image_change")) >= 0.0 && P && P->CoupureDemandee())
				{
					E.M(TEXT("coupures_en_trop")) += 1.0;
				}
				if (E.M(TEXT("image_change")) < 0.0 && P && static_cast<double>(P->GetVue()) != E.M(TEXT("vue_avant")))
				{
					E.M(TEXT("image_change")) = E.Images;
					const EHotPointVueCamera Avant = static_cast<EHotPointVueCamera>(FMath::RoundToInt(E.M(TEXT("vue_avant"))));
					E.Verifier(P->GetVue() == HotPointCameraPackCalcul::VueSuivante(Avant),
						FString::Printf(TEXT("%s : C passe de « %s » à la vue suivante (« %s »)"), *Nom, HotPointCameraPackCalcul::NomVue(Avant), P->GetNomVue()));
					// point [3.1] : l'image où la vue change est une coupure de caméra (une seule)
					E.Verifier(P->CoupureDemandee() && P->GetCoupures() == E.M(TEXT("coupures_avant")) + 1,
						FString::Printf(TEXT("%s : coupure de caméra à l'image du changement (%s ; %lld coupure(s) de plus)"), *Nom, P->CoupureDemandee() ? TEXT("demandée") : TEXT("ABSENTE"),
							P->GetCoupures() - FMath::RoundToInt(E.M(TEXT("coupures_avant")))));
				}
				if (E.M(TEXT("image_change")) < 0.0)
				{
					if (E.Depuis > ToucheTenueS + ToucheDelaiS)
					{
						E.Verifier(false, FString::Printf(TEXT("%s : la touche C a changé de vue dans les %.1f s (modificateur du pack %s)"), *Nom, ToucheTenueS + ToucheDelaiS,
							P ? TEXT("posé") : TEXT("ABSENT")));
						E.Appuyer(EKeys::C, false);
						return true;
					}
					return false;
				}
				if (E.M(TEXT("relachee")) == 0.0 || E.Images - E.M(TEXT("image_change")) < ImagesAvantMesure)
				{
					return false;
				}
				E.Verifier(E.M(TEXT("coupures_en_trop")) == 0.0 && P && P->GetCoupures() == E.M(TEXT("coupures_avant")) + 1,
					FString::Printf(TEXT("%s : aucune coupure de caméra aux %lld images suivantes (%.0f)"), *Nom, FMath::RoundToInt(E.Images - E.M(TEXT("image_change"))),
						E.M(TEXT("coupures_en_trop"))));
				Mesure(E);
				return true;
			} });
	}

	/** La voiture arrêtée : sous ArretKmh et ses 4 roues au sol pendant TenuS (DelaiS au plus) ; vrai quand l'étape est finie */
	static bool Arretee(FHotPointT02qVuesEssai& E, double TenuS, double DelaiS, const TCHAR* Quoi)
	{
		const AHotPointVoiture* V = E.V();
		const double Kmh = V->GetVelocity().Size() * 0.036;
		if (Kmh < ArretKmh && V->GetRouesAuSol() == 4)
		{
			if (E.M(TEXT("calme_depuis")) < 0.0)
			{
				E.M(TEXT("calme_depuis")) = E.Depuis;
			}
			if (E.Depuis - E.M(TEXT("calme_depuis")) >= TenuS)
			{
				E.Ecrire(FString::Printf(TEXT("%s : arrêtée après %.1f s (%.2f km/h, %d roues au sol)"), Quoi, E.Depuis, Kmh, V->GetRouesAuSol()));
				return true;
			}
		}
		else
		{
			E.M(TEXT("calme_depuis")) = -1.0;
		}
		if (E.Depuis > DelaiS)
		{
			E.Verifier(false, FString::Printf(TEXT("%s : la voiture s'arrête sur ses 4 roues en %.0f s (%.2f km/h, %d roues au sol)"), Quoi, DelaiS, Kmh, V->GetRouesAuSol()));
			return true;
		}
		return false;
	}

	static void Construire(TArray<FHotPointT02qVuesEtape>& Etapes)
	{
		Etapes.Add({ TEXT("monter"),
			[](FHotPointT02qVuesEssai& E) { E.Verifier(E.Perso.IsValid() && E.Perso->MonterDans(E.V()), TEXT("monter : le joueur monte dans la voiture du tour (E)")); },
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				E.Verifier(E.Ctrl()->GetPawn() == E.V(), TEXT("monter : le joueur conduit"));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt"), [](FHotPointT02qVuesEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qVuesEssai& E) { return Arretee(E, ArretTenuS, ArretDelaiS, TEXT("arrêt")); } });

		// la 20/20 du départ, et les réglages que l'essai lit lui-même
		Etapes.Add({ TEXT("20/20 du départ"), nullptr, [](FHotPointT02qVuesEssai& E)
		{
			FName Utilisee;
			E.Verifier(HotPointTableEffets::Trouver(E.E), TEXT("départ : la ligne DEFAUT de Data/Effets.csv se lit"));
			E.Verifier(HotPointTableCamerasVoitures::Trouver(VoitureDuPack(E.V()), E.C, &Utilisee), TEXT("départ : Data/CamerasVoitures.csv se lit"));
			E.Ligne = Utilisee;
			const UHotPointCameraPack* P = E.Pack();
			const UHotPointCameraVoiture* VingtSurVingt = Cast<UHotPointCameraVoiture>(E.Ctrl()->PlayerCameraManager->FindCameraModifierByClass(UHotPointCameraVoiture::StaticClass()));
			const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
			float Quantite = -1.f;
			float Max = -1.f;
			E.Depart2020 = E.PlaceLocale();
			E.Depart2020Tangage = E.Pov().Rotation.Pitch;
			E.Depart2020Champ = E.Pov().FOV;
			E.Ecrire(FString::Printf(TEXT("départ : voiture %s, ligne de caméra %s ; 20/20 : %.1f cm derrière l'arrière, %.1f cm au-dessus du sol, %.1f cm de côté, tangage %.2f°, champ %.2f°"),
				*VoitureDuPack(E.V()).ToString(), *E.Ligne.ToString(), -E.Depart2020.X - E.V()->GetDemiLongueurCm(), E.Depart2020.Z, E.Depart2020.Y, E.Depart2020Tangage, E.Depart2020Champ));
			E.Verifier(Tour && P && Tour->GetCameraPack() == P, TEXT("départ : le tour d'essai a posé le modificateur des caméras du pack pour le joueur"));
			E.Verifier(P && P->GetVue() == EHotPointVueCamera::VingtSurVingt && !P->EstEnService(), TEXT("départ : en vue 20/20, le modificateur du pack ne fait rien"));
			E.Verifier(VingtSurVingt && VingtSurVingt->EstEnService(), TEXT("départ : la caméra 20/20 est en service"));
			E.Verifier(!E.FlouDuPack(Quantite, Max), TEXT("départ : aucun flou de mouvement du pack en vue 20/20"));
			{
				// S17 (13/11) : à l'arrêt, hors turbo, le seul flou posé est celui de conduite, à conduite_flou (le moteur seul : 0,5, « baveux »)
				float Conduite = -1.f;
				const bool bConduite = E.FlouDeConduite(Conduite);
				E.Ecrire(FString::Printf(TEXT("départ : flou de conduite %s : %.2f (conduite_flou %.2f)"), bConduite ? TEXT("posé") : TEXT("absent"), Conduite, E.E.conduite_flou));
				E.Verifier(bConduite && FMath::IsNearlyEqual(Conduite, E.E.conduite_flou, 0.001f), TEXT("départ : le flou de conduite est posé à conduite_flou de Data/Effets.csv"));
			}
			// relecture, tâche 6 : la 20/20 a ses chiffres de la fiche alors que le modificateur du pack est dans la chaîne (pas seulement « la même
			// qu'au départ »)
			FString Mesures;
			const bool bVingt = EstLaVingtSurVingt(E.V(), E.Pov(), Mesures);
			E.Verifier(bVingt,
				FString::Printf(TEXT("départ : la 20/20 de la fiche avec le modificateur du pack dans la chaîne (525 ± 15 cm derrière, 205 ± 15 cm de haut, champ 72 ± 1°, tangage -4 ± 1° : %s)"), *Mesures));
			return true;
		} });

		// 11 appuis sur C : les 10 vues du pack dans l'ordre de la fiche, chacune à l'arrêt contre la ligne de la voiture ; puis la 20/20
		for (int32 Appui = 0; Appui < HotPointCameraPackCalcul::NombreVues; ++Appui)
		{
			const FString Nom = FString::Printf(TEXT("C n° %d"), Appui + 1);
			if (Appui < static_cast<int32>(UE_ARRAY_COUNT(HotPointT02q::VuesDuPack)))
			{
				const EHotPointVueCamera Vue = HotPointT02q::VuesDuPack[Appui];
				AjouterAppuiC(Etapes, Nom, [Nom, Vue](FHotPointT02qVuesEssai& E)
				{
					const UHotPointCameraPack* P = E.Pack();
					E.Verifier(P && P->GetLigneCamera() == E.Ligne, FString::Printf(TEXT("%s : la ligne de caméra de la voiture (%s ; en service : %s)"), *Nom, *E.Ligne.ToString(),
						P ? *P->GetLigneCamera().ToString() : TEXT("?")));
					E.VerifierVue(Vue, E.C, Nom);
				});
				continue;
			}
			AjouterAppuiC(Etapes, Nom, [Nom](FHotPointT02qVuesEssai& E)
			{
				// le 11e appui : exactement la 20/20 du départ, plus rien du pack (point de vigilance 1)
				const UHotPointCameraPack* P = E.Pack();
				const FVector Ici = E.PlaceLocale();
				const double Tangage = E.Pov().Rotation.Pitch;
				const double Champ = E.Pov().FOV;
				const double Ecart = FVector::Dist(Ici, E.Depart2020);
				float Quantite = -1.f;
				float Max = -1.f;
				E.Ecrire(FString::Printf(TEXT("%s : retour à la 20/20 : écart de place %.3f cm, tangage %.3f° (départ %.3f°), champ %.3f° (départ %.3f°)"), *Nom, Ecart, Tangage,
					E.Depart2020Tangage, Champ, E.Depart2020Champ));
				E.Verifier(P && P->GetVue() == EHotPointVueCamera::VingtSurVingt && !P->EstEnService(), FString::Printf(TEXT("%s : retour à la vue 20/20, le modificateur du pack ne fait plus rien"), *Nom));
				E.Verifier(Ecart <= RetourPlaceCm && FMath::Abs(FMath::FindDeltaAngleDegrees(Tangage, E.Depart2020Tangage)) <= RetourAngleDeg
					&& FMath::Abs(Champ - E.Depart2020Champ) <= RetourAngleDeg,
					FString::Printf(TEXT("%s : exactement la 20/20 du départ (place à %.1f cm, tangage et champ à %.2f° près)"), *Nom, RetourPlaceCm, RetourAngleDeg));
				E.Verifier(!E.FlouDuPack(Quantite, Max), FString::Printf(TEXT("%s : plus de flou de mouvement du pack"), *Nom));
			});
		}

		// le mur (point de vigilance 3) : posé derrière la voiture, entre elle et la caméra poursuite
		AjouterAppuiC(Etapes, TEXT("mur : C vers poursuite"), [](FHotPointT02qVuesEssai& E)
		{
			E.VerifierVue(EHotPointVueCamera::Poursuite, E.C, TEXT("mur : avant le mur"));
			const double Arriere = -E.V()->GetDemiLongueurCm();
			E.FaceMurX = 0.5 * (Arriere + E.PlaceLocale().X);
			if (!E.Verifier(E.FaceMurX <= Arriere - MurEcartMinCm, FString::Printf(TEXT("mur : de la place entre l'arrière (%.0f cm) et la caméra poursuite (face à %.0f cm)"), Arriere, E.FaceMurX)))
			{
				return;
			}
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			const FVector Centre = Repere(E.V()).TransformPositionNoScale(FVector(E.FaceMurX - 0.5 * MurEpaisseurCm, 0.0, 0.5 * MurHauteurCm - MurEnterreCm));
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AStaticMeshActor* Mur = E.Monde->SpawnActor<AStaticMeshActor>(Centre, FRotator(0.0, E.V()->GetActorRotation().Yaw, 0.0), Param);
			if (!E.Verifier(Mur && Cube, TEXT("mur : posé (cube de base)")))
			{
				return;
			}
			Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Mur->SetActorScale3D(FVector(MurEpaisseurCm, MurLargeurCm, MurHauteurCm) / 100.0);
			Mur->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			E.Mur = Mur;
		});
		Etapes.Add({ TEXT("mur : poursuite"), nullptr, [](FHotPointT02qVuesEssai& E)
		{
			if (E.Images < ImagesAvantMesure)
			{
				return false;
			}
			E.VerifierMur(EHotPointVueCamera::Poursuite);
			return true;
		} });
		AjouterAppuiC(Etapes, TEXT("mur : C vers poursuite fixe"), [](FHotPointT02qVuesEssai& E) { E.VerifierMur(EHotPointVueCamera::PoursuiteFixe); });
		AjouterAppuiC(Etapes, TEXT("mur : C vers éloignée"), [](FHotPointT02qVuesEssai& E) { E.VerifierMur(EHotPointVueCamera::Eloignee); });
		Etapes.Add({ TEXT("mur retiré"),
			[](FHotPointT02qVuesEssai& E)
			{
				if (AStaticMeshActor* Mur = E.Mur.Get())
				{
					Mur->Destroy();
				}
				E.Mur.Reset();
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < ImagesAvantMesure)
				{
					return false;
				}
				E.VerifierVue(EHotPointVueCamera::Eloignee, E.C, TEXT("mur retiré"));
				return true;
			} });

		// Tab (point de vigilance 2) : une autre voiture du pack, dans la vue éloignée ; dès l'image suivante, la vue de sa ligne
		Etapes.Add({ TEXT("Tab"),
			[](FHotPointT02qVuesEssai& E)
			{
				const FVector Avant = HotPointT02q::PlaceAttendue(EHotPointVueCamera::Eloignee, E.C);
				for (const FHotPointVoitureDVKInfo& Info : HotPointVoitureDVK::ListerVoitures())
				{
					FHotPointLigneCameraVoiture Autre;
					FName Utilisee;
					if (Info.Ligne != E.Ligne && HotPointTableCamerasVoitures::Trouver(Info.Ligne, Autre, &Utilisee) && Utilisee == Info.Ligne
						&& FVector::Dist(HotPointT02q::PlaceAttendue(EHotPointVueCamera::Eloignee, Autre), Avant) > AutreVoitureEcartMinCm)
					{
						E.AutreLigne = Info.Ligne;
						E.AutreC = Autre;
						break;
					}
				}
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("remises")) = P ? P->GetRemisesAZero() : 0;
				E.Verifier(!E.AutreLigne.IsNone() && E.V()->ChoisirVoiture(E.AutreLigne.ToString()),
					FString::Printf(TEXT("Tab : une autre voiture du pack, avec sa ligne de caméra (%s), est choisie"), *E.AutreLigne.ToString()));
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				const UHotPointCameraPack* P = E.Pack();
				E.Verifier(P && P->GetLigneCamera() == E.AutreLigne && P->GetRemisesAZero() > E.M(TEXT("remises")),
					FString::Printf(TEXT("Tab : dès l'image suivante, la ligne de caméra de la nouvelle voiture (%s ; en service : %s)"), *E.AutreLigne.ToString(),
						P ? *P->GetLigneCamera().ToString() : TEXT("?")));
				E.Verifier(P && P->CoupureDemandee(), TEXT("Tab : coupure de caméra à l'image du changement de voiture (point [3.1])"));
				E.VerifierVue(EHotPointVueCamera::Eloignee, E.AutreC, TEXT("Tab, image suivante"));
				return true;
			} });

		// F7 (point de vigilance 2) : l'autre conduite dans la vue éloignée ; dès l'image suivante la vue à sa place, puis la voiture reposée
		Etapes.Add({ TEXT("F7"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("remises")) = P ? P->GetRemisesAZero() : 0;
				E.M(TEXT("calme_depuis")) = -1.0;
				E.M(TEXT("premiere")) = 0.0;
				E.V()->DefinirModeConduite(EHotPointModeConduite::Pack);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				if (E.M(TEXT("premiere")) == 0.0)
				{
					E.M(TEXT("premiere")) = 1.0;
					const UHotPointCameraPack* P = E.Pack();
					E.Verifier(E.V()->GetModeConduite() == EHotPointModeConduite::Pack && P && P->GetRemisesAZero() > E.M(TEXT("remises")),
						TEXT("F7 : la conduite du pack ; dès l'image suivante, la vue repart de zéro"));
					E.Verifier(P && P->CoupureDemandee(), TEXT("F7 : coupure de caméra à l'image du changement de conduite (point [3.1])"));
					E.VerifierVue(EHotPointVueCamera::Eloignee, E.AutreC, TEXT("F7, image suivante"));
				}
				if (!Arretee(E, F7TenuS, F7DelaiS, TEXT("F7")))
				{
					return false;
				}
				E.VerifierVue(EHotPointVueCamera::Eloignee, E.AutreC, TEXT("F7, voiture reposée"));
				return true;
			} });

		// point [3.2] : dans une vue du pack, les lignes relues au plus une fois par seconde (un CSV changé pendant le jeu est pris), jamais à
		// chaque image
		Etapes.Add({ TEXT("relecture des lignes"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("lectures")) = P ? P->GetLectures() : 0;
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Depuis < RelectureObserveeS)
				{
					return false;
				}
				const UHotPointCameraPack* P = E.Pack();
				const int32 Lectures = P ? P->GetLectures() - FMath::RoundToInt(E.M(TEXT("lectures"))) : -1;
				E.Ecrire(FString::Printf(TEXT("relecture : %d lecture(s) des lignes en %.2f s (%d images) dans la vue %s"), Lectures, E.Depuis, E.Images, P ? P->GetNomVue() : TEXT("?")));
				E.Verifier(P && P->EstEnService() && Lectures >= RelecturesMin && Lectures <= RelecturesMax,
					FString::Printf(TEXT("relecture [3.2] : les lignes relues au plus une fois par seconde : %d lecture(s) en %.1f s (%d à %d ; %d images)"), Lectures, E.Depuis,
						RelecturesMin, RelecturesMax, E.Images));
				return true;
			} });

		// point [3.3] : le turbo des secousses vient du serveur (Tableau.bTurbo), sans touche de turbo ici : l'effet du turbo monte, puis retombe
		Etapes.Add({ TEXT("turbo du serveur"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("turbo_avant")) = P ? P->GetLisse().NiveauTurbo : -1.0;
				E.TurboServeur = MakeUnique<FHotPointT02qTurboServeur>(E.Monde, E.V());
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Depuis < E.E.turbo_montee_s + TurboMargeS)
				{
					return false;
				}
				const UHotPointCameraPack* P = E.Pack();
				const float Niveau = P ? P->GetLisse().NiveauTurbo : -1.f;
				const bool bNitroIci = E.V()->GetEntrees().bNitro;
				const int32 Images = E.TurboServeur ? E.TurboServeur->Images : 0;
				E.Ecrire(FString::Printf(TEXT("turbo du serveur : Tableau.bTurbo posé %d images, touche de turbo ici %s : effet du turbo de la caméra %.3f (avant %.3f)"), Images,
					bNitroIci ? TEXT("enfoncée") : TEXT("lâchée"), Niveau, E.M(TEXT("turbo_avant"))));
				E.Verifier(!bNitroIci && Images > 0 && E.V()->GetTableau().bTurbo, TEXT("turbo [3.3] : Tableau.bTurbo vrai, aucune touche de turbo sur cette machine"));
				E.Verifier(P && P->EstEnService() && E.M(TEXT("turbo_avant")) <= TurboRetombe && Niveau >= TurboPlein,
					FString::Printf(TEXT("turbo [3.3] : l'effet du turbo de la caméra suit Tableau.bTurbo : %.3f → %.3f en %.2f s (au moins %.2f)"), E.M(TEXT("turbo_avant")), Niveau, E.Depuis,
						TurboPlein));
				E.TurboServeur.Reset();
				return true;
			} });
		Etapes.Add({ TEXT("turbo du serveur coupé"), nullptr, [](FHotPointT02qVuesEssai& E)
		{
			if (E.Depuis < E.E.turbo_retombee_s + TurboMargeS)
			{
				return false;
			}
			const UHotPointCameraPack* P = E.Pack();
			const float Niveau = P ? P->GetLisse().NiveauTurbo : -1.f;
			E.Ecrire(FString::Printf(TEXT("turbo du serveur coupé : effet du turbo de la caméra %.3f après %.2f s"), Niveau, E.Depuis));
			E.Verifier(!E.V()->GetTableau().bTurbo && Niveau >= 0.f && Niveau <= TurboRetombe,
				FString::Printf(TEXT("turbo [3.3] : Tableau.bTurbo faux, l'effet retombe (%.3f, au plus %.2f)"), Niveau, TurboRetombe));
			return true;
		} });

		// point [3.5] : une téléportation (ici par l'essai : cap tourné de 90° sur place) dans une vue du bras : le bras recalé dès l'image
		// suivante, puis la voiture arrêtée
		Etapes.Add({ TEXT("téléportation : cap tourné de 90°"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("recalages")) = P ? P->GetRecalages() : 0;
				E.M(TEXT("premiere")) = 0.0;
				E.M(TEXT("calme_depuis")) = -1.0;
				E.M(TEXT("cap_avant")) = E.V()->GetActorRotation().Yaw;
				E.V()->Teleporter(FTransform(FRotator(0.0, E.V()->GetActorRotation().Yaw + CapTourneDeg, 0.0), E.V()->GetActorLocation()), 0.f);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				if (E.M(TEXT("premiere")) == 0.0)
				{
					E.M(TEXT("premiere")) = 1.0;
					const UHotPointCameraPack* P = E.Pack();
					const double Tourne = FMath::Abs(FMath::FindDeltaAngleDegrees(E.V()->GetActorRotation().Yaw, E.M(TEXT("cap_avant"))));
					E.Verifier(Tourne >= CapVuMinDeg, FString::Printf(TEXT("téléportation : la voiture tournée de %.1f° (%.0f)"), Tourne, CapTourneDeg));
					E.Verifier(P && P->GetRecalages() > E.M(TEXT("recalages")), TEXT("téléportation [3.5] : vue par la caméra du pack (la vue repart de zéro)"));
					E.VerifierBrasRecale(TEXT("téléportation [3.5]"));
				}
				return Arretee(E, ArretTenuS, ArretDelaiS, TEXT("téléportation"));
			} });

		// point [3.5] : la vraie touche R (le tour reprend la place et le cap du départ, à 90° de là) : le bras recalé dès l'image suivante
		Etapes.Add({ TEXT("R : retour au départ"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("retours")) = Tour ? Tour->GetRetours() : 0;
				E.M(TEXT("recalages")) = P ? P->GetRecalages() : 0;
				E.M(TEXT("cap_avant")) = E.V()->GetActorRotation().Yaw;
				E.M(TEXT("relachee")) = 0.0;
				E.M(TEXT("premiere")) = 0.0;
				E.M(TEXT("calme_depuis")) = -1.0;
				E.Appuyer(EKeys::R, true);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointTourEssai* Tour = E.Monde->GetSubsystem<UHotPointTourEssai>();
				if (E.M(TEXT("relachee")) == 0.0 && E.Depuis >= ToucheTenueS)
				{
					E.Appuyer(EKeys::R, false);
					E.M(TEXT("relachee")) = 1.0;
				}
				if (E.M(TEXT("premiere")) == 0.0)
				{
					if (!Tour || Tour->GetRetours() <= E.M(TEXT("retours")))
					{
						if (E.Depuis > ToucheTenueS + ToucheDelaiS)
						{
							E.Verifier(false, TEXT("R : le tour a remis la voiture au départ"));
							E.Appuyer(EKeys::R, false);
							return true;
						}
						return false;
					}
					E.M(TEXT("premiere")) = 1.0;
					const UHotPointCameraPack* P = E.Pack();
					const double Tourne = FMath::Abs(FMath::FindDeltaAngleDegrees(E.V()->GetActorRotation().Yaw, E.M(TEXT("cap_avant"))));
					E.Verifier(Tourne >= CapVuMinDeg, FString::Printf(TEXT("R : le cap du départ, à %.1f° du cap d'avant (%.0f)"), Tourne, CapTourneDeg));
					E.Verifier(P && P->GetRecalages() > E.M(TEXT("recalages")), TEXT("R [3.5] : la vue du pack repart de zéro"));
					E.VerifierBrasRecale(TEXT("R [3.5]"));
				}
				// la touche relâchée et quelques images passées (en conduite du pack, la voiture reposée peut avancer au pas : le rapport remis par
				// Teleporter ; rien à voir avec la caméra)
				if (E.M(TEXT("relachee")) == 0.0 || E.Images < ImagesAvantMesure)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("R : %.2f km/h, %d images après l'appui"), E.V()->GetVelocity().Size() * 0.036, E.Images));
				return true;
			} });

		// point [3.4] : la vue GoPro : la vraie M_OeilPoisson (tâche 5) ; puis comptée comme absente par l'essai (point de vigilance 4,
		// relecture tâche 6) : aucun plantage, un seul avertissement de plus, aucune matière ; puis une matière d'essai qui en tient lieu :
		// mélangée au post-traitement avec le poids 1, « Densite » 3,63 et « Rayon » 1,0
		Etapes.Add({ TEXT("GoPro : œil de poisson"),
			[](FHotPointT02qVuesEssai& E)
			{
				E.M(TEXT("absente")) = 0.0;
				E.M(TEXT("forcee")) = 0.0;
				E.Pack()->DefinirVue(EHotPointVueCamera::GoPro);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				const UHotPointCameraPack* P = E.Pack();
				if (E.M(TEXT("absente")) == 0.0)
				{
					// la vraie matière (sur le disque depuis la tâche 5) ; puis comptée comme absente par l'essai (point de vigilance 4)
					E.VerifierOeilPoisson(EHotPointVueCamera::GoPro, TEXT("GoPro, la vraie matière"));
					E.M(TEXT("avertissements")) = P ? P->GetAvertissementsOeilPoisson() : 0;
					UHotPointCameraPack::ForcerOeilPoissonAbsentPourEssai(true);
					E.M(TEXT("absente")) = E.Images;
					return false;
				}
				if (E.M(TEXT("forcee")) == 0.0)
				{
					if (E.Images < E.M(TEXT("absente")) + 1)
					{
						return false;
					}
					// point de vigilance 4 : M_OeilPoisson absente : aucun plantage, un avertissement de plus (un seul), la GoPro sans matière ;
					// puis une matière d'essai qui en tient lieu
					E.VerifierOeilPoisson(EHotPointVueCamera::GoPro, TEXT("GoPro, M_OeilPoisson absente"), true);
					const int32 Nouveaux = P ? P->GetAvertissementsOeilPoisson() - FMath::RoundToInt(E.M(TEXT("avertissements"))) : -1;
					E.Ecrire(FString::Printf(TEXT("GoPro, M_OeilPoisson absente (point de vigilance 4, forcée par l'essai) : %d avertissement(s) de plus, vue %s, instance %s"), Nouveaux,
						P && P->EstEnService() ? TEXT("en service") : TEXT("ARRÊTÉE"), P && P->GetOeilPoisson() ? TEXT("gardée (pas mélangée)") : TEXT("aucune")));
					E.Verifier(Nouveaux == 1, FString::Printf(TEXT("GoPro, M_OeilPoisson absente : un seul avertissement de plus (%d)"), Nouveaux));
					UHotPointCameraPack::ForcerOeilPoissonAbsentPourEssai(false);
					UMaterialInterface* Essai = LoadObject<UMaterialInterface>(nullptr, MatiereEssaiOeil);
					E.Verifier(Essai != nullptr, TEXT("GoPro : la matière d'essai du moteur se charge"));
					UHotPointCameraPack::ForcerOeilPoissonPourEssai(Essai);
					E.M(TEXT("forcee")) = E.Images;
					return false;
				}
				if (E.Images < E.M(TEXT("forcee")) + 1)
				{
					return false;
				}
				UObject* Matiere = nullptr;
				float Poids = 0.f;
				const int32 Nombre = E.MatieresDuPostTraitement(Matiere, Poids);
				const UMaterialInstanceDynamic* Oeil = P ? P->GetOeilPoisson() : nullptr;
				float Densite = -1.f, Rayon = -1.f;
				for (const FScalarParameterValue& Valeur : Oeil ? Oeil->ScalarParameterValues : TArray<FScalarParameterValue>())
				{
					Densite = Valeur.ParameterInfo.Name == FName(TEXT("Densite")) ? Valeur.ParameterValue : Densite;
					Rayon = Valeur.ParameterInfo.Name == FName(TEXT("Rayon")) ? Valeur.ParameterValue : Rayon;
				}
				E.Ecrire(FString::Printf(TEXT("GoPro, matière d'essai : %d matière(s) au post-traitement, poids %.2f, instance de %s ; Densite %.2f, Rayon %.2f"), Nombre, Poids,
					Oeil && Oeil->Parent ? *Oeil->Parent->GetName() : TEXT("?"), Densite, Rayon));
				E.Verifier(P && P->OeilPoissonDemande() && Nombre == 1 && Oeil && Matiere == Oeil && FMath::Abs(Poids - 1.f) <= FlouTolerance
					&& Oeil->Parent == LoadObject<UMaterialInterface>(nullptr, MatiereEssaiOeil),
					FString::Printf(TEXT("œil de poisson [3.4] : en GoPro, une instance de la matière mélangée au post-traitement de la caméra avec le poids 1 (%d, %.2f)"), Nombre, Poids));
				E.Verifier(FMath::Abs(Densite - E.E.gopro_oeil_poisson_densite) <= FlouTolerance && FMath::Abs(Densite - 3.63f) <= FlouTolerance
					&& FMath::Abs(Rayon - E.E.gopro_oeil_poisson_rayon) <= FlouTolerance && FMath::Abs(Rayon - 1.f) <= FlouTolerance,
					FString::Printf(TEXT("œil de poisson [3.4] : « Densite » %.3f (3,63), « Rayon » %.3f (1,0)"), Densite, Rayon));
				return true;
			} });
		Etapes.Add({ TEXT("GoPro → éloignée : plus d'œil de poisson"),
			[](FHotPointT02qVuesEssai& E)
			{
				E.InstanceOeil = E.Pack()->GetOeilPoisson();
				E.Pack()->DefinirVue(EHotPointVueCamera::Eloignee);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				E.VerifierOeilPoisson(EHotPointVueCamera::Eloignee, TEXT("GoPro → éloignée"));
				E.Verifier(E.Pack()->GetOeilPoisson() != nullptr && E.Pack()->GetOeilPoisson() == E.InstanceOeil.Get(),
					TEXT("œil de poisson [3.4] : l'instance est gardée (créée une fois)"));
				UHotPointCameraPack::ForcerOeilPoissonPourEssai(nullptr);
				return true;
			} });

		// point [3.2] : une lecture ratée (CSV illisible, forcé par l'essai) au changement de conduite (F7) : la 20/20 reste ; reprise au plus
		// une fois par seconde ; puis le fichier lisible : la vue du pack revient
		Etapes.Add({ TEXT("lecture ratée"),
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				E.M(TEXT("lectures")) = P ? P->GetLectures() : 0;
				E.M(TEXT("premiere")) = 0.0;
				UHotPointCameraPack::ForcerLectureRateePourEssai(true);
				E.V()->DefinirModeConduite(EHotPointModeConduite::Poursuite);
			},
			[](FHotPointT02qVuesEssai& E)
			{
				if (E.Images < 1)
				{
					return false;
				}
				const UHotPointCameraPack* P = E.Pack();
				if (E.M(TEXT("premiere")) == 0.0)
				{
					E.M(TEXT("premiere")) = 1.0;
					E.Verifier(P && !P->EstEnService() && P->GetLectures() > E.M(TEXT("lectures")) && P->CoupureDemandee(),
						TEXT("lecture ratée [3.2] : au changement de conduite, la lecture échoue, la 20/20 reste (coupure de caméra)"));
				}
				if (E.Depuis < RateeObserveeS)
				{
					return false;
				}
				const int32 Lectures = P ? P->GetLectures() - FMath::RoundToInt(E.M(TEXT("lectures"))) : -1;
				E.Ecrire(FString::Printf(TEXT("lecture ratée : %d lecture(s) en %.2f s (%d images), vue du pack %s"), Lectures, E.Depuis, E.Images,
					P && P->EstEnService() ? TEXT("en service") : TEXT("arrêtée (20/20)")));
				E.Verifier(P && !P->EstEnService() && Lectures >= RelecturesMin && Lectures <= RelecturesMax,
					FString::Printf(TEXT("lecture ratée [3.2] : reprise au plus une fois par seconde (%d lecture(s) en %.1f s ; %d à %d)"), Lectures, E.Depuis, RelecturesMin, RelecturesMax));
				return true;
			} });
		Etapes.Add({ TEXT("lecture reprise"),
			[](FHotPointT02qVuesEssai& E) { UHotPointCameraPack::ForcerLectureRateePourEssai(false); },
			[](FHotPointT02qVuesEssai& E)
			{
				const UHotPointCameraPack* P = E.Pack();
				const bool bRevenue = P && P->EstEnService();
				if (!bRevenue && E.Depuis <= RepriseDelaiS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("lecture reprise : vue du pack %s après %.2f s, ligne %s"), bRevenue ? TEXT("revenue") : TEXT("ABSENTE"), E.Depuis,
					P ? *P->GetLigneCamera().ToString() : TEXT("?")));
				E.Verifier(bRevenue && P->GetLigneCamera() == E.AutreLigne,
					FString::Printf(TEXT("lecture reprise [3.2] : le fichier lisible, la vue du pack revient dans les %.1f s (%.2f s ; ligne %s)"), RepriseDelaiS, E.Depuis,
						P ? *P->GetLigneCamera().ToString() : TEXT("?")));
				return true;
			} });

		// la touche H du tour (T02q, tâche 4) : les effets du monde à l'arrêt, puis de nouveau en marche (vraie touche, tenue 0,1 s)
		for (int32 Appui = 0; Appui < 2; ++Appui)
		{
			const bool bVisee = Appui == 1;
			const FString Nom = FString::Printf(TEXT("H n° %d"), Appui + 1);
			Etapes.Add({ Nom,
				[](FHotPointT02qVuesEssai& E)
				{
					E.M(TEXT("relachee")) = 0.0;
					E.Appuyer(EKeys::H, true);
				},
				[Nom, bVisee](FHotPointT02qVuesEssai& E)
				{
					if (E.M(TEXT("relachee")) == 0.0 && E.Depuis >= ToucheTenueS)
					{
						E.Appuyer(EKeys::H, false);
						E.M(TEXT("relachee")) = 1.0;
					}
					const UHotPointTracesPneus* Effets = UHotPointTracesPneus::Get(E.Monde);
					const bool bEnService = Effets && Effets->EffetsEnService();
					if (E.M(TEXT("relachee")) == 0.0 || (bEnService != bVisee && E.Depuis <= ToucheTenueS + ToucheDelaiS))
					{
						return false;
					}
					E.Ecrire(FString::Printf(TEXT("%s : effets du monde %s"), *Nom, bEnService ? TEXT("en marche") : TEXT("à l'arrêt")));
					E.Verifier(Effets && bEnService == bVisee, FString::Printf(TEXT("%s : la touche H met les effets %s"), *Nom, bVisee ? TEXT("en marche") : TEXT("à l'arrêt")));
					return true;
				} });
		}
	}
}

/** Le déroulé de l'essai des vues : les étapes l'une après l'autre, une fois la voiture et le joueur posés par le tour */
class FHotPointT02qVuesCommande : public IAutomationLatentCommand
{
public:
	explicit FHotPointT02qVuesCommande(FAutomationTestBase* InTest)
	{
		Essai.Test = InTest;
	}

	virtual bool Update() override
	{
		using namespace HotPointT02qVues;
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			return Attendre(TEXT("aucune partie lancée"));
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		if (!bPret)
		{
			// le tour pose la voiture au départ et le joueur à côté, à pied
			APlayerController* Controleur = Monde->GetFirstPlayerController();
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
			const UHotPointTourEssai* Tour = Monde->GetSubsystem<UHotPointTourEssai>();
			if (!Perso || !Tour || !Tour->GetVoiture() || Essai.Maintenant < 3.0)
			{
				return Attendre(TEXT("le tour d'essai n'a pas posé la voiture et le joueur"));
			}
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			Essai.Voiture = Tour->GetVoiture();
			bPret = true;
			Construire(Etapes);
		}
		if (Index >= Etapes.Num())
		{
			Finir();
			return true;
		}
		FHotPointT02qVuesEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			Essai.Images = 0;
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}
		else
		{
			++Essai.Images;
		}
		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > EtapeMaxS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("vues : étape « %s » trop longue (> %.0f s)"), *Etape.Nom, EtapeMaxS));
			Finir();
			return true;
		}
		if (!Essai.V() || !Essai.Ctrl() || !Essai.Ctrl()->PlayerCameraManager)
		{
			Essai.Test->AddError(FString::Printf(TEXT("vues : la voiture ou le joueur a disparu pendant l'étape « %s »"), *Etape.Nom));
			Finir();
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			++Index;
			bDebute = false;
		}
		return false;
	}

private:
	bool Attendre(const TCHAR* Quoi)
	{
		if (FPlatformTime::Seconds() - DebutReel > HotPointT02qVues::PreteDelaiS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("vues : %s (après %.0f s)"), Quoi, HotPointT02qVues::PreteDelaiS));
			return true;
		}
		return false;
	}

	void Finir()
	{
		const FString Dossier = HotPointT02qVues::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Essai.Bilan, *(Dossier / TEXT("vues.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Essai.Appuyer(EKeys::C, false);
		Essai.Appuyer(EKeys::H, false);
		Essai.Appuyer(EKeys::R, false);
		Essai.TurboServeur.Reset();
		UHotPointCameraPack::ForcerLectureRateePourEssai(false);
		UHotPointCameraPack::ForcerOeilPoissonPourEssai(nullptr);
		UHotPointCameraPack::ForcerOeilPoissonAbsentPourEssai(false);
		if (AStaticMeshActor* Mur = Essai.Mur.Get())
		{
			Mur->Destroy();
		}
		if (APlayerController* C = Essai.Ctrl())
		{
			C->UnPossess();
		}
	}

	FHotPointT02qVuesEssai Essai;
	TArray<FHotPointT02qVuesEtape> Etapes;
	int32 Index = 0;
	bool bPret = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02qTempsLibre);
bool FHotPointT02qTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	return true;
}

/** Après l'essai : le mode de jeu de la carte remis, le tour et la conduite de départ rendus à leur choix normal */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT02qRemettreCarte, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT02qRemettreCarte::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	UHotPointTourEssai::ForcerPourEssai(false);
	UHotPointTourEssai::ForcerLieuPourEssai(FString());
	AHotPointVoiture::ForcerModePourEssai(false);
	UHotPointCameraPack::ForcerLectureRateePourEssai(false);
	UHotPointCameraPack::ForcerOeilPoissonPourEssai(nullptr);
	UHotPointCameraPack::ForcerOeilPoissonAbsentPourEssai(false);
	UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai(false);
	return true;
}

/** Ouvre la carte dans l'éditeur et y met le mode de jeu du prototype pendant l'essai (remis après, rien n'est enregistré) */
static AWorldSettings* HotPointT02qOuvrir(FAutomationTestBase* Test, const TCHAR* Carte, TSubclassOf<AGameModeBase>& ModeAvant)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de %s dans l'éditeur"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
	{
		return nullptr;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), Reglages))
	{
		return nullptr;
	}
	ModeAvant = Reglages->DefaultGameMode;
	Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	return Reglages;
}

namespace HotPointT02qEffets
{
	static bool CreerMonde(FAutomationTestBase* Test, bool bReseau);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qVuesTest, "HotPoint.T02q.Vues", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qVuesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02qVues;
	// le tour d'essai posé en lieu libre sur un sol plat créé par l'essai (il pose le modificateur des caméras du pack et prend la
	// touche C), la conduite neuve au départ de sa voiture ; rendus par FHotPointT02qRemettreCarte (carte jamais enregistrée)
	TSubclassOf<AGameModeBase> ModeAvant;
	UHotPointTourEssai::ForcerPourEssai(true);
	UHotPointTourEssai::ForcerLieuPourEssai(LieuTour);
	AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Poursuite);
	AWorldSettings* Reglages = nullptr;
	if (HotPointT02qEffets::CreerMonde(this, false))
	{
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		ModeAvant = Reglages ? Reglages->DefaultGameMode : TSubclassOf<AGameModeBase>();
	}
	if (!Reglages)
	{
		UHotPointTourEssai::ForcerPourEssai(false);
		UHotPointTourEssai::ForcerLieuPourEssai(FString());
		AHotPointVoiture::ForcerModePourEssai(false);
		return false;
	}
	// le jeu à 60 images par seconde (fiche T02q, tâche 3)
	TempsFixe(60.0);
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qVuesCommande(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qRemettreCarte(Reglages, ModeAvant));
	return true;
}

// ============================================================================================================
// Tâche 4 : les effets dans le jeu (UHotPointEffetsVoiture, UHotPointTracesPneus, UHotPointFlashPolice, Tableau.bTurbo, MulticastChoc)
// ============================================================================================================

namespace HotPointT02qEffets
{
	// ---- Le monde des essais (créé par l'essai, jamais enregistré) : un sol plat de 2 km, centré sur l'origine, son dessus à Z = 0 ----

	/** Le départ de la voiture du joueur (elle roule vers +X) ; la voiture de police, loin des étapes de conduite avant d'être approchée [cm] */
	const FVector Depart(-90000.f, 0.f, 100.f);
	const FVector PoliceAuLoin(-90000.f, -30000.f, 100.f);
	/** R : la nouvelle place, 180 m plus loin sur le côté [cm] */
	const FVector PlaceR(-80000.f, 15000.f, 100.f);
	/** Le mur du choc : sa face à X = ChocMurX, sur la voie Y = ChocVoieY ; la voiture lancée à ChocKmh, ChocElanCm devant lui [cm] */
	constexpr double ChocMurX = -60000.0, ChocVoieY = 25000.0;
	constexpr double MurEpaisseurCm = 40.0, MurLargeurCm = 2000.0, MurHauteurCm = 300.0, ChocElanCm = 3000.0;
	constexpr float ChocKmh = 60.f;

	// ---- Les seuils de la fiche (« Chiffres visés », tâche 4, points de vigilance 4 à 6) ----

	/** Glissade : lancée à 70 km/h, puis frein à main, volant et gaz à fond jusqu'à 0,5 s de fumée (4 s au plus), puis plus rien */
	constexpr double GlissadeKmh = 70.0, GlissadeMaxS = 4.0, GlissadeFumeeS = 0.5;
	/** Traces : chaque morceau long de trace_pas_cm à 1 cm près, posé près du sol (son début à 10 cm au plus du dessus du sol, Z = 0) */
	constexpr double PasToleranceCm = 1.0, TraceSolMaxCm = 10.0;
	/** Fumée éteinte au plus tard 1,5 s après que le crissement est retombé à 0 (de 1 à 0,5 à fumee_descente_par_s = 1 : 0,69 s) */
	constexpr double FumeeEteinteDelaiS = 1.5;
	/** Le maillage des traces : en moyenne au plus 2 sections renvoyées par image pendant la glissade (pas les 10 à chaque image) */
	constexpr double SectionsParImageMax = 2.0;
	/** R en glissade (0,2 s de fumée) : la voiture reposée à PlaceR, lancée à RKmh (au moins RKmhMin à l'image suivante : remarque [4.5]),
	 *  elle glisse encore là-bas (frein à main, volant et gaz à fond) ; fumée éteinte dès l'image suivante ; des morceaux posés à la
	 *  nouvelle place, aucun « entre les deux places » (à moins de RSegmentCm du segment de l'ancienne place à PlaceR, à plus de RLoinCm
	 *  de PlaceR), aucun plus long que trace_pas_cm + PasToleranceCm, observé RObservationS */
	constexpr double RFumeeS = 0.2, RLoinCm = 500.0, RObservationS = 1.0, RKmhMin = 50.0, RSegmentCm = 100.0;
	constexpr float RKmh = 60.f;
	/** [4.2] Glissade en l'air : AirFumeeS de fumée, puis la voiture lancée vers le haut à AirSautCmS (un tremplin) ; roue en l'air et fumée
	 *  encore allumée : sa place = le bas de la roue à l'écran (à AirToleranceCm près, dans le repère de la voiture) ; fin : les 4 roues au
	 *  sol depuis AirSolS, AirMaxS au plus */
	constexpr double AirFumeeS = 0.5, AirSautCmS = 600.0, AirToleranceCm = 0.5, AirSolS = 0.3, AirMaxS = 4.0;
	/** [4.5] Sortie en glissade : SortieFumeeS de fumée, puis le joueur descend ; la voiture laissée glisser SortieGlisseS, puis arrêtée, il
	 *  remonte (un autre conducteur) ; continuation : le début d'un morceau posé après la coupure sur la fin d'un des SortieAvantMorceaux
	 *  d'avant, à SortieContinuationCm près */
	constexpr double SortieFumeeS = 0.3, SortieContinuationCm = 0.01, SortieGlisseS = 1.0;
	constexpr int32 SortieAvantMorceaux = 64;
	/** [4.1] Halos : diamètre à HaloDiametreToleranceCm près de l'attendu (distance de la caméra) ; la police posée aussi à HaloLoinCm,
	 *  un passage allumé attendu en HaloLoinMaxS au plus */
	constexpr double HaloDiametreToleranceCm = 0.05, HaloLoinCm = 6000.0, HaloLoinMaxS = 3.0;
	/** [4.3] [4.7] Le joueur au volant d'une voiture de police, la police IA à FlashPoliceCm : ni gyrophare ni flash pour lui ; l'outil
	 *  coupé : plus de modificateur du flash après OutilImages images */
	constexpr double FlashPoliceCm = 2000.0;
	constexpr int32 OutilImages = 3;
	/** [4.4] Conduite du pack, turbo : gaz et nitro PackTurboS ; nitro et gaz à PackPedalePetite PackPetiteS (T02s : la nitro du
	 *  PluginPackage du 01/11 pousse dès que la pédale dépasse 0, sa force multipliée par la pédale, avec au moins 10 % de réserve) ; gaz
	 *  sans nitro PackLacheS ; Tableau.bTurbo lu à partir de la 2e image de chaque phase */
	constexpr double PackTurboS = 1.0, PackPetiteS = 0.5, PackLacheS = 0.5;
	constexpr float PackPedalePetite = 0.05f;
	/** [4.4] Conduite du pack, glissade : le point de contact = le bas de la roue à l'écran (rayon de la roue du plugin) à PackPointToleranceCm
	 *  près, posé sur le sol (Z = 0) à TraceSolMaxCm près */
	constexpr double PackPointToleranceCm = 0.01;
	/** Turbo : tenu 1 s puis lâché 1 s : l'effet plein (au moins 0,999) en turbo_montee_s, à 0 en turbo_retombee_s, à 2 images près */
	// Le démarrage à froid peut prendre 0,83 s avant la poussée. Mesurer ensuite les 0,20 s sans couper la commande.
	constexpr double TurboTenuS = 2.0, TurboLacheS = 1.0, TurboPlein = 0.999;
	constexpr int32 ImagesTolerance = 2;
	/** Gyrophares : la police posée 10 m devant, posée 0,5 s ; mesurés 1 s (vitesse à 5°/s près) ; halos mesurés 5 s (deux cycles,
	 *  durées à 1,5 image près) */
	constexpr double PoliceProcheCm = 1000.0, PoliceRepos = 0.5, GyroMesureS = 1.0, GyroToleranceDegS = 5.0, HaloMesureS = 5.0, HaloToleranceImages = 1.5;
	/** Flash : la police à 20, 50, 80 et 85 m devant : 1,00 / 0,65 / 0,00 / 0,00 (± 0,02), 0,5 s après chaque pose ; au-delà de 80 m, aucun
	 *  mélange de post-traitement */
	constexpr double FlashDistancesM[] = { 20.0, 50.0, 80.0, 85.0 };
	constexpr double FlashVises[] = { 1.00, 0.65, 0.00, 0.00 };
	constexpr double FlashTolerance = 0.02, FlashAttenteS = 0.5;
	/** Le flash ne touche pas la caméra : la vue 20/20 à la même place (0,5 cm près) et au même champ (0,05° près) à chaque distance */
	constexpr double PovToleranceCm = 0.5, PovToleranceDeg = 0.05;
	/** Choc : le premier coup en 6 s au plus ; ses étincelles au point touché (à 60 cm près de la face du mur) */
	constexpr double ChocDelaiS = 6.0, ChocPointToleranceCm = 60.0;
	/** Chocs envoyés à la main au composant d'effets (comme le multicast) : sous le seuil, entre les deux, au-dessus ; attente entre deux
	 *  (plus que la fenêtre de 0,1 s) */
	constexpr float ChocFaibleKmh = 10.f, ChocMoyenKmh = 20.f, ChocFortKmh = 50.f;
	constexpr double ChocAttenteS = 0.15;
	/** H : effets à l'arrêt pendant une glissade avec turbo, la police 30 m derrière (flash) ; remis en marche : gyrophares revus en 2 images */
	constexpr double HPoliceDerriereCm = 3000.0;
	constexpr int32 HRetourImages = 2;
	/** Arrêt : sous 0,5 km/h pendant 0,5 s, 15 s au plus ; le frein lâché sous 3 km/h (tenu à l'arrêt, il passerait la marche arrière),
	 *  le frein à main alors tiré */
	constexpr double ArretKmh = 0.5, ArretTenuS = 0.5, ArretDelaiS = 15.0, FreinLacheKmh = 3.0;
	/** Coût des effets de toutes les voitures : moins de 1 ms par image (fiche, « Chiffres visés ») ; le centile noté (relecture, tâche 6) */
	constexpr double CoutMaxMs = 1.0, CoutCentile = 0.99;
	/** Durée la plus longue d'une étape [s de jeu] ; temps réel : la partie prête en 600 s au plus */
	constexpr double EtapeMaxS = 30.0, PreteDelaiS = 600.0;

	/** Une boîte du décor de l'essai (cube de base de 100 cm, mis à l'échelle), qui bloque tout */
	static AStaticMeshActor* PoserBoite(UWorld* Monde, UStaticMesh* Cube, const FTransform& Place)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Boite = Monde->SpawnActor<AStaticMeshActor>(Place.GetLocation(), Place.Rotator(), Param);
		if (Boite)
		{
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Boite->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Boite->SetActorScale3D(Place.GetScale3D());
			Boite->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return Boite;
	}

	/**
	 * Le sol plat de 2 km, le mur du choc, le mode de jeu du prototype et les départs des joueurs : à côté du départ (seul), ou 150 m en
	 * l'air (réseau : comme HotPoint.T02p.Reseau, un personnage posé sur ce sol non enregistré ne se nomme pas sur le réseau)
	 */
	static bool CreerMonde(FAutomationTestBase* Test, bool bReseau)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte de test"), Monde))
		{
			return false;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Test->TestNotNull(TEXT("Cube de base"), Cube))
		{
			return false;
		}
		AStaticMeshActor* Sol = PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, -50.f), FVector(2000.f, 2000.f, 1.f)));
		AStaticMeshActor* Mur = PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(ChocMurX + 0.5 * MurEpaisseurCm, ChocVoieY, 0.5 * MurHauteurCm),
			FVector(MurEpaisseurCm, MurLargeurCm, MurHauteurCm) / 100.0));
		if (!Test->TestNotNull(TEXT("Sol"), Sol) || !Test->TestNotNull(TEXT("Mur du choc"), Mur))
		{
			return false;
		}
		if (bReseau)
		{
			Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, -800.f, 15000.f), FRotator::ZeroRotator);
			Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, 800.f, 15000.f), FRotator::ZeroRotator);
		}
		else
		{
			Monde->SpawnActor<APlayerStart>(Depart + FVector(0.f, -800.f, 20.f), FRotator::ZeroRotator);
		}
		return true;
	}

	/** Une voiture du jeu posée par l'essai (serveur), de ce type (ligne de Data/Vehicules.csv), libre */
	static AHotPointVoiture* PoserVoiture(UWorld* Monde, const FVector& Place, const TCHAR* Type)
	{
		AHotPointVoiture* Voiture = Monde->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, Place), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Voiture)
		{
			return nullptr;
		}
		Voiture->TypeVoiture = Type;
		Voiture->bGaree = false;
		Voiture->FinishSpawning(FTransform(FRotator::ZeroRotator, Place));
		return Voiture;
	}

	/** Les assets d'effets présents dans le projet (comme les cherche UHotPointTracesPneus) */
	static int32 AssetsPresents(FString& Liste)
	{
		int32 Presents = 0;
		for (const TCHAR* Chemin : HotPointAssetsEffets::Tous())
		{
			const bool bPresent = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Chemin)));
			Presents += bPresent ? 1 : 0;
			Liste += FString::Printf(TEXT("%s%s %s"), Liste.IsEmpty() ? TEXT("") : TEXT(", "), *FPackageName::ObjectPathToObjectName(FString(Chemin)), bPresent ? TEXT("présent") : TEXT("ABSENT"));
		}
		return Presents;
	}

	/** Les composants Niagara gardés qu'un composant d'effets doit demander au moteur (4 fumées, 1 flamme) d'après les assets du monde */
	static int32 ComposantsDemandesAttendus(const UHotPointTracesPneus* Tr)
	{
		return Tr ? (Tr->GetFumee() ? UHotPointEffetsVoiture::NombreRoues : 0) + (Tr->GetFlamme() ? 1 : 0) : 0;
	}

	/** Ceux que le moteur crée : aucun sur une machine sans rendu (NullRHI : CreateNiagaraSystem, NiagaraFunctionLibrary.cpp) [4.6] */
	static int32 ComposantsAttendus(const UHotPointTracesPneus* Tr)
	{
		return FApp::CanEverRender() ? ComposantsDemandesAttendus(Tr) : 0;
	}

	/** La roue à l'écran Index de la voiture (son composant « Roue0 » à « Roue3 ») */
	static const UStaticMeshComponent* RoueEcran(const AHotPointVoiture* Car, int32 Index)
	{
		if (!Car)
		{
			return nullptr;
		}
		const FName Nom(*FString::Printf(TEXT("Roue%d"), Index));
		TInlineComponentArray<UStaticMeshComponent*> Morceaux(Car);
		for (const UStaticMeshComponent* Morceau : Morceaux)
		{
			if (Morceau && Morceau->GetFName() == Nom)
			{
				return Morceau;
			}
		}
		return nullptr;
	}

	/** Le rayon de la roue Index de la conduite en service [cm] : la conduite neuve (Data/ConduitePoursuite.csv), ou la roue du plugin */
	static double RayonRoue(const AHotPointVoiture* Car, int32 Index)
	{
		if (!Car)
		{
			return 0.0;
		}
		if (Car->GetModeConduite() == EHotPointModeConduite::Poursuite)
		{
			return Car->GetConduitePoursuite().GetReglages().rayon_roue_cm;
		}
		const UDVKVehicleDataAsset* Donnees = Car->GetConduite() ? Car->GetConduite()->VehicleData.Get() : nullptr;
		return Donnees ? Donnees->GetWheel(Index).RadiusCm : 0.0;
	}

	/** [4.1] Le diamètre attendu d'un halo, écrit ici à la main : halo_quad_cm × (halo_taille_min + (halo_taille_max - halo_taille_min) ×
	 *  min(distance à la caméra / halo_taille_max_distance_cm, 1)) [cm] */
	static double DiametreHaloAttendu(double DistanceCm, const FHotPointLigneEffets& L)
	{
		const double Part = FMath::Clamp(DistanceCm / L.halo_taille_max_distance_cm, 0.0, 1.0);
		return L.halo_quad_cm * (L.halo_taille_min + (L.halo_taille_max - L.halo_taille_min) * Part);
	}

	/** Les morceaux posés dans le tampon depuis que GetMorceauxAjoutes valait Avant (au plus tout le tampon), du plus récent au plus vieux */
	static TArray<FHotPointMorceauTrace> MorceauxDepuis(const UHotPointTracesPneus* T, int32 Avant)
	{
		TArray<FHotPointMorceauTrace> Morceaux;
		if (!T || T->GetTampon().Capacite() <= 0)
		{
			return Morceaux;
		}
		const int32 Nombre = FMath::Min(T->GetMorceauxAjoutes() - Avant, T->GetTampon().Num());
		for (int32 K = 0; K < Nombre; ++K)
		{
			Morceaux.Add(T->GetTampon().Morceau((T->GetTampon().ProchaineCase() - 1 - K + T->GetTampon().Capacite()) % T->GetTampon().Capacite()));
		}
		return Morceaux;
	}

	/**
	 * Le flash de police dans les mélanges de post-traitement de la caméra (dernière image) : le matériau ou la teinte de repli ; bTeinte :
	 * par la teinte de l'image (SceneColorTint : sans M_FlashPolice), bMatiere : par une matière mélangée
	 */
	static bool FlashDansLaCamera(const APlayerController* Ctrl, bool* bTeinte = nullptr, bool* bMatiere = nullptr)
	{
		const TArray<FPostProcessSettings>* Reglages = nullptr;
		const TArray<float>* Poids = nullptr;
		bool bTeinteVue = false;
		bool bMatiereVue = false;
		if (Ctrl && Ctrl->PlayerCameraManager)
		{
			Ctrl->PlayerCameraManager->GetCachedPostProcessBlends(Reglages, Poids);
			for (int32 Index = 0; Reglages && Poids && Index < Reglages->Num() && Index < Poids->Num(); ++Index)
			{
				const FPostProcessSettings& R = (*Reglages)[Index];
				bTeinteVue |= (*Poids)[Index] > 0.f && R.bOverride_SceneColorTint;
				bMatiereVue |= (*Poids)[Index] > 0.f && R.WeightedBlendables.Array.Num() > 0;
			}
		}
		if (bTeinte)
		{
			*bTeinte = bTeinteVue;
		}
		if (bMatiere)
		{
			*bMatiere = bMatiereVue;
		}
		return bTeinteVue || bMatiereVue;
	}

	/** Le paramètre de taille de NS_FumeePneu et de force de NS_FlammeTurbo, comme le composant d'effets les pose (relecture, tâche 6) */
	static const FName ParamTailleNiagara(TEXT("User.Taille"));
	static const FName ParamForceNiagara(TEXT("User.Force"));
	/** Relecture, tâche 6 : écarts permis entre ce que le moteur a reçu et ce qui est attendu : place du composant de fumée dans le repère de
	 *  la voiture [cm] ; User.Taille (la vitesse change d'un pas de physique entre l'image du composant et la lecture de l'essai) ; le
	 *  glissement lissé recalculé et la force du dernier morceau ; la flamme tournée vers l'arrière de la voiture (produit scalaire) */
	constexpr double NiagaraPlaceToleranceCm = 0.05, NiagaraTailleTolerance = 0.02, RecalculTolerance = 1.e-4, FlammeArriereMax = -0.999;

	/** Le Niagara de cet effet est en marche pour le moteur : l'état demandé à son système est Active (pas notre drapeau à nous) */
	static bool NiagaraEnMarche(const UNiagaraComponent* Composant)
	{
		return Composant && Composant->GetRequestedExecutionState() == ENiagaraExecutionState::Active;
	}

	/** Relecture, tâche 6 : le matériau du maillage des traces est une instance de M_TracePneu, ou du matériau du moteur sans elle */
	static bool MatiereDesTraces(const UHotPointTracesPneus* T, FString& Nom)
	{
		const UMaterialInstanceDynamic* Instance = T && T->GetMaillage() ? Cast<UMaterialInstanceDynamic>(T->GetMaillage()->GetMaterial(0)) : nullptr;
		const UMaterialInterface* Vise = T ? (T->GetMatiereTrace() ? T->GetMatiereTrace() : T->GetMatiereMoteur()) : nullptr;
		Nom = Instance && Instance->Parent ? Instance->Parent->GetName() : TEXT("AUCUN");
		return Instance && Vise && Instance->Parent == Vise && T->TracesAvecMatiere() == (T->GetMatiereTrace() != nullptr);
	}
}

namespace HotPointT02qRotation
{
	/**
	 * Point [2.4] : la rotation donnée à la fumée doit suivre une roue qui roule (conduite neuve, sur l'hôte comme sur une copie) à
	 * ToleranceRadS près, ou à TolerancePart de la rotation attendue (la mesure de l'essai est prise après l'image du composant, la voiture
	 * a pu bouger d'un pas de physique entre les deux) ; ToleranceReseauRadS, TolerancePartReseau : chez l'invité (copie corrigée par le
	 * serveur) ; au-dessus de VitesseMinKmh
	 */
	constexpr double ToleranceRadS = 1.0, TolerancePart = 0.03, ToleranceReseauRadS = 2.0, TolerancePartReseau = 0.05, VitesseMinKmh = 20.0;
	/** Conduite du pack : la voiture posée PackPoseS, gaz à fond jusqu'à PackKmh (PackElanMaxS au plus), puis frein à main PackFreinMainS ;
	 *  la roue du plugin doit tourner à plus de PackRotationMinRadS (à 50 km/h, une roue de 33 cm tourne à 42 rad/s) */
	constexpr double PackPoseS = 0.5, PackKmh = 50.0, PackElanMaxS = 10.0, PackFreinMainS = 1.0, PackRotationMinRadS = 20.0;

	/**
	 * La vitesse de rotation qu'une roue au sol a quand elle roule (conduite neuve : ses roues n'ont pas de rotation à elles), écrite ici à
	 * la main : la vitesse du corps au centre de la roue (point de contact + rayon le long de la normale), le long de l'avant de la voiture,
	 * divisée par rayon_roue_cm [rad/s] ; faux si la roue est en l'air
	 */
	static bool RotationRouleeAttendue(const AHotPointVoiture* Car, int32 Roue, double& RotationOut)
	{
		FVector Point, Normale;
		if (!Car || !Car->GetCorps() || !Car->GetContactRoue(Roue, Point, Normale))
		{
			return false;
		}
		const double Rayon = Car->GetConduitePoursuite().GetReglages().rayon_roue_cm;
		if (Rayon <= 0.0)
		{
			return false;
		}
		const FVector Centre = Point + Normale * Rayon;
		RotationOut = FVector::DotProduct(Car->GetCorps()->GetPhysicsLinearVelocityAtPoint(Centre), Car->GetActorForwardVector()) / Rayon;
		return true;
	}
}

/** L'essai des effets en cours (seul) : ce que les étapes partagent */
struct FHotPointT02qEffetsEssai
{
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	TWeakObjectPtr<AHotPointVoiture> Police;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	/** Images depuis le début de l'étape (0 : l'image où elle commence) */
	int32 Images = 0;
	TMap<FString, double> Mesures;
	/** Une suite de temps notés par une étape (passages des halos) */
	TArray<double> Serie;
	TArray<FString> Bilan;
	/** La ligne DEFAUT de Data/Effets.csv, lue par l'essai lui-même */
	FHotPointLigneEffets L;
	/** Les chocs diffusés par le serveur pour la voiture du joueur (OnChoc) : vitesse de rapprochement [km/h], point touché */
	TArray<TPair<float, FVector>> Chocs;
	FDelegateHandle AbonnementChoc;
	/** La vue de la caméra à la première distance du flash : place dans le repère de la voiture [cm], champ [degrés] */
	FVector PovFlash = FVector::ZeroVector;
	double ChampFlash = 0.0;

	AHotPointVoiture* V() const { return Voiture.Get(); }
	AHotPointVoiture* P() const { return Police.Get(); }
	APlayerController* Ctrl() const { return Controleur.Get(); }
	UHotPointEffetsVoiture* Fx() const { return V() ? V()->GetEffets() : nullptr; }
	UHotPointEffetsVoiture* FxP() const { return P() ? P()->GetEffets() : nullptr; }
	UHotPointTracesPneus* Tr() const { return UHotPointTracesPneus::Get(Monde); }
	double& M(const TCHAR* Cle) { return Mesures.FindOrAdd(Cle); }
	double Kmh() const { return V() ? V()->GetVelocity().Size() * 0.036 : 0.0; }

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02q effets : %s"), *Texte);
		Bilan.Add(Texte);
	}

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(FString::Printf(TEXT("effets : %s"), *Message), bCondition);
		return bCondition;
	}

	void Commander(float Gaz, float Frein, float Volant, bool bFreinMain, bool bTurbo = false) const
	{
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = Gaz;
		Touches.Frein = Frein;
		Touches.Volant = Volant;
		Touches.bFreinMain = bFreinMain;
		Touches.bNitro = bTurbo;
		if (AHotPointVoiture* Car = V())
		{
			Car->DefinirEntrees(Touches);
		}
	}

	/** Freine sans jamais passer la marche arrière : le frein au-dessus de FreinLacheKmh en avançant ; bFreinMain : le frein à main tiré
	 *  sous FreinLacheKmh (il fait crisser les pneus en roulant : pas pendant une mesure de la fumée) */
	void Freiner(bool bFreinMain = true) const
	{
		const double Avant = V() ? V()->GetVitesseKmh() : 0.0;
		Commander(0.f, Avant > HotPointT02qEffets::FreinLacheKmh ? 1.f : 0.f, 0.f, bFreinMain && FMath::Abs(Avant) <= HotPointT02qEffets::FreinLacheKmh);
	}

	/** Une roue de la voiture du joueur fume (effets du calcul) */
	bool UneFumee() const
	{
		const UHotPointEffetsVoiture* F = Fx();
		for (int32 Roue = 0; F && Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			if (F->FumeeAllumee(Roue))
			{
				return true;
			}
		}
		return false;
	}

	/** Relecture, tâche 6 : le glissement lissé de chaque roue, le crissement et les morceaux ajoutés lus à l'image d'avant (SuivreFumee) */
	float LissePrecedent[UHotPointEffetsVoiture::NombreRoues] = { 0.f, 0.f, 0.f, 0.f };
	uint8 CrissPrecedent = 0;
	bool bLisseConnu = false;
	int32 AjoutesPrecedent = 0;
	/** Les mises à jour du composant d'effets de la voiture à l'image d'avant (on ne compare que d'une mise à jour à la suivante) */
	int32 MisesAJourPrecedentes = 0;

	/** Le début d'une étape qui suit la fumée : rien de l'image d'avant (SuivreFumee), la police au repos comptée de nouveau */
	void DebuterSuivi()
	{
		bLisseConnu = false;
		AjoutesPrecedent = Tr() ? Tr()->GetMorceauxAjoutes() : 0;
		MisesAJourPrecedentes = Fx() ? Fx()->GetMisesAJour() : 0;
		M(TEXT("suivi_sans_une_mise_a_jour")) = 0.0;
		M(TEXT("police_morceaux_debut")) = -1.0;
		M(TEXT("police_ecarts")) = 0.0;
		M(TEXT("police_mesures")) = 0.0;
	}

	/**
	 * À chaque image d'une glissade :
	 *   - la fumée suit exactement son seuil (glissement lissé > fumee_seuil) ;
	 *   - relecture, tâche 6 (le fil du glissement du serveur aux effets, et son unité) : quand le crissement n'a pas changé depuis l'image
	 *     d'avant et que le composant a été mis à jour une fois exactement depuis (l'éditeur avec rendu peut lancer l'essai deux fois entre
	 *     deux images du monde), le glissement lissé de chaque roue = AvancerGlissementLisse(celui de l'image d'avant, effort TC4, roue au
	 *     sol, sa rotation, durée de l'image) à RecalculTolerance près, et le dernier morceau posé (le dernier d'une roue à cette image) a la
	 *     force ForceTrace(effort TC4 par roue) ;
	 *   - quand le moteur dessine (composants Niagara créés) : l'état demandé au système Niagara de chaque roue est Active exactement quand
	 *     sa fumée est allumée (l'état du moteur, pas notre drapeau) ; allumée, le composant au bas de sa roue (repère de la voiture) et
	 *     User.Taille = TailleFumee(|v| / 100) ;
	 *   - la police posée ne montre rien (SuivrePoliceAuRepos).
	 * Les écarts sont comptés dans les mesures.
	 */
	void SuivreFumee()
	{
		using namespace HotPointT02qEffets;
		const UHotPointEffetsVoiture* F = Fx();
		const UHotPointTracesPneus* T = Tr();
		if (!F || !V() || !Monde)
		{
			return;
		}
		const uint8 Criss = V()->GetTableau().Crissement;
		// TC4 : le transfert de masse renforce la fumée et les traces du côté chargé.
		const auto Effort = [this, Criss](int32 Roue)
		{
			return FMath::Clamp(Criss / 255.f * FMath::Sqrt(V()->ChargePneuTC4(Roue)), 0.f, 1.f);
		};
		const int32 MisesAJour = F->GetMisesAJour();
		const bool bUneMiseAJour = MisesAJour - MisesAJourPrecedentes == 1;
		const bool bStable = bLisseConnu && Criss == CrissPrecedent && bUneMiseAJour;
		M(TEXT("suivi_sans_une_mise_a_jour")) += bLisseConnu && !bUneMiseAJour ? 1.0 : 0.0;
		MisesAJourPrecedentes = MisesAJour;
		const float Dt = static_cast<float>(Monde->GetDeltaSeconds());
		const FTransform Corps = V()->GetActorTransform();
		const float TailleVisee = HotPointEffetsCalcul::TailleFumee(static_cast<float>(V()->GetVelocity().Size()) / 100.f, L);
		for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			const float Lisse = F->GetGlissementLisse(Roue);
			const bool bAttendue = Lisse > L.fumee_seuil;
			M(TEXT("ecarts_seuil")) += F->FumeeAllumee(Roue) != bAttendue ? 1.0 : 0.0;
			M(TEXT("lisse_max")) = FMath::Max(M(TEXT("lisse_max")), static_cast<double>(Lisse));
			if (bStable)
			{
				const float Recalcul = HotPointEffetsCalcul::AvancerGlissementLisse(LissePrecedent[Roue], Effort(Roue), F->RoueAuSol(Roue), F->GetRotationRoue(Roue), Dt, L);
				M(TEXT("lisse_ecart")) = FMath::Max(M(TEXT("lisse_ecart")), static_cast<double>(FMath::Abs(Lisse - Recalcul)));
				M(TEXT("lisse_comparaisons")) += 1.0;
			}
			LissePrecedent[Roue] = Lisse;
			if (const UNiagaraComponent* Fumee = F->GetFumee(Roue))
			{
				const bool bActif = NiagaraEnMarche(Fumee);
				M(TEXT("niagara_mesures")) += 1.0;
				M(TEXT("ecarts_niagara")) += bActif != F->FumeeAllumee(Roue) ? 1.0 : 0.0;
				if (F->FumeeAllumee(Roue))
				{
					M(TEXT("niagara_allumes")) += bActif ? 1.0 : 0.0;
					const FVector Locale = Corps.InverseTransformPositionNoScale(Fumee->GetComponentLocation());
					M(TEXT("niagara_place_ecart")) = FMath::Max(M(TEXT("niagara_place_ecart")), FVector::Dist(Locale, F->GetPlaceFumeeLocale(Roue)));
					bool bValide = false;
					const float Taille = Fumee->GetVariableFloat(ParamTailleNiagara, bValide);
					M(TEXT("niagara_taille_ecart")) = FMath::Max(M(TEXT("niagara_taille_ecart")), bValide ? static_cast<double>(FMath::Abs(Taille - TailleVisee)) : 99.0);
					M(TEXT("niagara_taille")) = Taille;
					M(TEXT("taille_visee")) = TailleVisee;
				}
			}
		}
		// le dernier morceau posé à cette image : la force du crissement de cette image
		const int32 Capacite = T ? T->GetTampon().Capacite() : 0;
		if (Capacite > 0)
		{
			const int32 Ajoutes = T->GetMorceauxAjoutes();
			if (bStable && Ajoutes > AjoutesPrecedent && T->GetTampon().Num() > 0)
			{
				const FHotPointMorceauTrace& Dernier = T->GetTampon().Morceau((T->GetTampon().ProchaineCase() - 1 + Capacite) % Capacite);
				// Le dernier segment se termine à moins d'un pas du point de contact de sa roue.
				int32 DerniereRoue = 0;
				for (int32 R = 1; R < UHotPointEffetsVoiture::NombreRoues; ++R)
				{
					if (FVector::DistSquared(Dernier.Fin, F->GetPlaceFumee(R)) < FVector::DistSquared(Dernier.Fin, F->GetPlaceFumee(DerniereRoue)))
						DerniereRoue = R;
				}
				M(TEXT("force_ecart")) = FMath::Max(M(TEXT("force_ecart")), static_cast<double>(FMath::Abs(Dernier.ForceFin - HotPointEffetsCalcul::ForceTrace(Effort(DerniereRoue), L))));
				M(TEXT("force_comparaisons")) += 1.0;
			}
			AjoutesPrecedent = Ajoutes;
		}
		CrissPrecedent = Criss;
		bLisseConnu = true;
		SuivrePoliceAuRepos();
	}

	/**
	 * Relecture, tâche 6 (un effet sur la mauvaise voiture) : pendant que le joueur glisse ou pousse le turbo, la voiture de police posée
	 * (arrêtée) ne montre rien : ni fumée, ni nouveau morceau de trace, ni turbo ; écarts comptés dans les mesures
	 */
	void SuivrePoliceAuRepos()
	{
		const UHotPointEffetsVoiture* FP = FxP();
		if (!FP)
		{
			return;
		}
		if (M(TEXT("police_morceaux_debut")) < 0.0)
		{
			M(TEXT("police_morceaux_debut")) = FP->GetMorceauxPoses();
		}
		bool bFumee = false;
		for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			bFumee |= FP->FumeeAllumee(Roue);
		}
		M(TEXT("police_ecarts")) += bFumee || FP->GetMorceauxPoses() != M(TEXT("police_morceaux_debut")) || FP->GetNiveauTurbo() > 0.f ? 1.0 : 0.0;
		M(TEXT("police_mesures")) += 1.0;
	}

	/** Point [2.4] : la rotation donnée à la fumée de chaque roue au sol comparée à celle d'une roue qui roule (mesures : écart le plus grand,
	 *  rotation attendue la plus grande, mesures hors tolérance, nombre de mesures) */
	void SuivreRotation()
	{
		using namespace HotPointT02qRotation;
		const UHotPointEffetsVoiture* F = Fx();
		for (int32 Roue = 0; F && Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			double Attendue = 0.0;
			if (!RotationRouleeAttendue(V(), Roue, Attendue))
			{
				continue;
			}
			const double Ecart = FMath::Abs(F->GetRotationRoue(Roue) - Attendue);
			M(TEXT("rotation_ecart")) = FMath::Max(M(TEXT("rotation_ecart")), Ecart);
			M(TEXT("rotation_attendue")) = FMath::Max(M(TEXT("rotation_attendue")), FMath::Abs(Attendue));
			M(TEXT("rotation_hors")) += Ecart > FMath::Max(ToleranceRadS, TolerancePart * FMath::Abs(Attendue)) ? 1.0 : 0.0;
			M(TEXT("rotation_mesures")) += 1.0;
		}
	}

	/** Tous les morceaux du tampon : longueur la plus éloignée de trace_pas_cm, début le plus haut ou le plus bas par rapport au sol */
	void MesurerTampon(double& PirePasCm, double& PireSolCm) const
	{
		PirePasCm = 0.0;
		PireSolCm = 0.0;
		const UHotPointTracesPneus* T = Tr();
		for (int32 Case = 0; T && Case < T->GetTampon().Num(); ++Case)
		{
			const FHotPointMorceauTrace& Morceau = T->GetTampon().Morceau(Case);
			PirePasCm = FMath::Max(PirePasCm, FMath::Abs(FVector::Dist(Morceau.Debut, Morceau.Fin) - L.trace_pas_cm));
			PireSolCm = FMath::Max(PireSolCm, FMath::Abs(Morceau.Debut.Z));
		}
	}

	/** La voiture arrêtée : sous ArretKmh pendant TenuS (DelaiS au plus) ; vrai quand l'étape est finie */
	bool Arretee(double TenuS, double DelaiS, const TCHAR* Quoi)
	{
		using namespace HotPointT02qEffets;
		if (Kmh() < ArretKmh)
		{
			if (M(TEXT("calme_depuis")) < 0.0)
			{
				M(TEXT("calme_depuis")) = Depuis;
			}
			if (Depuis - M(TEXT("calme_depuis")) >= TenuS)
			{
				return true;
			}
		}
		else
		{
			M(TEXT("calme_depuis")) = -1.0;
		}
		if (Depuis > DelaiS)
		{
			Verifier(false, FString::Printf(TEXT("%s : la voiture s'arrête en %.0f s (%.2f km/h)"), Quoi, DelaiS, Kmh()));
			return true;
		}
		return false;
	}

	/** La police posée devant la voiture du joueur, à DistanceCm, au même cap, à la même hauteur (arrêtée) */
	void PoserPoliceDevant(double DistanceCm) const
	{
		AHotPointVoiture* Car = V();
		AHotPointVoiture* Pol = P();
		if (Car && Pol)
		{
			const FRotator Cap(0.0, Car->GetActorRotation().Yaw, 0.0);
			Pol->Teleporter(FTransform(Cap, Car->GetActorLocation() + Cap.Vector() * DistanceCm), 0.f);
		}
	}

	/** La place de la caméra dans le repère de la voiture du joueur [cm] */
	FVector PovLocal() const
	{
		return HotPointT02qVues::Repere(V()).InverseTransformPositionNoScale(Ctrl()->PlayerCameraManager->GetCameraCacheView().Location);
	}

	/** [4.2] La dernière place de la fumée de chaque roue quand elle touchait le sol (dans le monde) */
	FVector SolFumee[UHotPointEffetsVoiture::NombreRoues];

	/**
	 * [4.1] Les halos de la police, s'ils sont allumés : l'écart le plus grand entre leur diamètre (sphère de 100 cm à leur échelle) et
	 * celui attendu à leur distance de la caméra du joueur, leur diamètre moyen et leur distance moyenne ; faux s'ils sont éteints
	 */
	bool MesurerHalos(double& EcartCm, double& DiametreCm, double& DistanceCm) const
	{
		const UHotPointEffetsVoiture* FP = FxP();
		if (!FP || !FP->HalosAllumes() || FP->NombreHalosPoses() == 0)
		{
			return false;
		}
		const FVector Camera = Ctrl()->PlayerCameraManager->GetCameraCacheView().Location;
		EcartCm = 0.0;
		DiametreCm = 0.0;
		DistanceCm = 0.0;
		int32 Nombre = 0;
		for (int32 Index = 0; Index < FP->NombreHalosPoses(); ++Index)
		{
			if (const UStaticMeshComponent* Halo = FP->GetHalo(Index))
			{
				const double Distance = FVector::Dist(Halo->GetComponentLocation(), Camera);
				const double Diametre = Halo->GetComponentScale().X * 100.0;
				EcartCm = FMath::Max(EcartCm, FMath::Abs(Diametre - HotPointT02qEffets::DiametreHaloAttendu(Distance, L)));
				DiametreCm += Diametre;
				DistanceCm += Distance;
				++Nombre;
			}
		}
		DiametreCm /= FMath::Max(Nombre, 1);
		DistanceCm /= FMath::Max(Nombre, 1);
		return Nombre > 0;
	}
};

struct FHotPointT02qEffetsEtape
{
	FString Nom;
	TFunction<void(FHotPointT02qEffetsEssai&)> Debut;
	TFunction<bool(FHotPointT02qEffetsEssai&)> Boucle;
};

namespace HotPointT02qEffets
{
	/** Glissade de la voiture du joueur : lancée à GlissadeKmh, puis frein à main, volant et gaz à fond ; vrai quand la fumée a tenu FumeeS
	 *  (ou GlissadeMaxS passées) ; Phase : la clé de l'étape */
	static bool Glisser(FHotPointT02qEffetsEssai& E, double FumeeS, bool bTurbo = false)
	{
		if (E.M(TEXT("glisse_phase")) == 0.0)
		{
			E.Commander(E.Kmh() < GlissadeKmh ? 1.f : 0.f, 0.f, 0.f, false, bTurbo);
			if (E.Kmh() >= GlissadeKmh)
			{
				E.M(TEXT("glisse_phase")) = 1.0;
				E.M(TEXT("glisse_debut")) = E.Depuis;
				E.M(TEXT("fumee_depuis")) = -1.0;
			}
			return false;
		}
		E.Commander(1.f, 0.f, 1.f, true, bTurbo);
		if (E.UneFumee())
		{
			if (E.M(TEXT("fumee_depuis")) < 0.0)
			{
				E.M(TEXT("fumee_depuis")) = E.Depuis;
			}
		}
		else
		{
			E.M(TEXT("fumee_depuis")) = -1.0;
		}
		const bool bFumeeTenue = E.M(TEXT("fumee_depuis")) >= 0.0 && E.Depuis - E.M(TEXT("fumee_depuis")) >= FumeeS;
		return bFumeeTenue || E.Depuis - E.M(TEXT("glisse_debut")) >= GlissadeMaxS;
	}

	static void Construire(TArray<FHotPointT02qEffetsEtape>& Etapes, bool bSansAssets)
	{
		Etapes.Add({ TEXT("monter"),
			[](FHotPointT02qEffetsEssai& E) { E.Verifier(E.Perso.IsValid() && E.Perso->MonterDans(E.V()), TEXT("monter : le joueur monte dans sa voiture (E)")); },
			[](FHotPointT02qEffetsEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				E.Verifier(E.Ctrl()->GetPawn() == E.V(), TEXT("monter : le joueur conduit"));
				return true;
			} });

		// les composants d'effets, les assets (point de vigilance 4 : absents, aucun plantage, un avertissement par asset)
		Etapes.Add({ TEXT("préparés"), nullptr, [](FHotPointT02qEffetsEssai& E)
		{
			if (E.Images < 3)
			{
				return false;
			}
			const UHotPointTracesPneus* T = E.Tr();
			const UHotPointEffetsVoiture* F = E.Fx();
			const UHotPointEffetsVoiture* FP = E.FxP();
			FString Liste;
			const int32 Presents = AssetsPresents(Liste);
			E.Verifier(HotPointTableEffets::Trouver(E.L), TEXT("préparés : la ligne DEFAUT de Data/Effets.csv se lit"));
			E.Ecrire(FString::Printf(TEXT("préparés : assets %s ; monde : %d absent(s), %d avertissement(s) ; composants Niagara gardés : %d (joueur), %d (police) ; machine %s"), *Liste,
				T ? T->GetAssetsManquants() : -1, T ? T->GetAvertissementsAssets() : -1, F ? F->GetComposantsCrees() : -1, FP ? FP->GetComposantsCrees() : -1,
				FApp::CanEverRender() ? TEXT("qui dessine") : TEXT("sans rendu (NullRHI)")));
			E.Verifier(F && F->EstPret() && FP && FP->EstPret(), TEXT("préparés : chaque voiture a son composant d'effets, ses réglages lus"));
			E.Verifier(T && T->EstPrepare() && T->GetTampon().Capacite() == E.L.trace_morceaux,
				FString::Printf(TEXT("préparés : le monde a son tampon de %d morceaux (trace_morceaux)"), E.L.trace_morceaux));
			// les assets comptés comme absents par l'essai (HotPoint.T02q.SansAssets, point de vigilance 4) : les 5
			const bool bForces = UHotPointTracesPneus::AssetsAbsentsForces();
			const int32 Manquants = bForces ? HotPointAssetsEffets::Tous().Num() : HotPointAssetsEffets::Tous().Num() - Presents;
			E.Verifier(T && T->GetAssetsManquants() == Manquants && T->GetAvertissementsAssets() == Manquants,
				FString::Printf(TEXT("préparés : %d asset(s) absent(s)%s, un avertissement chacun pour tout le monde (2 voitures : %d avertissement(s)), aucun plantage"), Manquants,
					bForces ? TEXT(" (forcés par l'essai)") : TEXT(""), T ? T->GetAvertissementsAssets() : -1));
			E.Verifier(T && T->AssetsCharges() && (bForces || Presents < HotPointAssetsEffets::Tous().Num() || (T->GetFumee() && T->GetEtincelles() && T->GetFlamme() && T->GetMatiereTrace() && T->GetMatiereFlash())),
				TEXT("préparés : les assets du disque chargés (au début de la partie)"));
			E.Verifier(T && (!bForces || (!T->GetFumee() && !T->GetEtincelles() && !T->GetFlamme() && !T->GetMatiereTrace() && !T->GetMatiereFlash() && T->GetMatiereMoteur())),
				TEXT("préparés : absents, aucun asset d'effets chargé, le matériau de repli du moteur là"));
			E.Verifier(F && FP && F->GetComposantsCrees() == ComposantsAttendus(T) && FP->GetComposantsCrees() == ComposantsAttendus(T),
				FString::Printf(TEXT("préparés : %d composant(s) Niagara gardé(s) créé(s) par voiture (4 fumées avec NS_FumeePneu, 1 flamme avec NS_FlammeTurbo ; aucun sans rendu)"), ComposantsAttendus(T)));
			E.Verifier(F && FP && F->GetComposantsDemandes() == ComposantsDemandesAttendus(T) && FP->GetComposantsDemandes() == ComposantsDemandesAttendus(T),
				FString::Printf(TEXT("préparés : %d composant(s) Niagara gardé(s) demandé(s) par voiture (compte logique, avec ou sans rendu)"), ComposantsDemandesAttendus(T)));
			if (!FApp::CanEverRender())
			{
				E.Ecrire(TEXT("préparés : machine sans rendu (NullRHI) : le moteur ne crée aucun composant Niagara ; les composants eux-mêmes se vérifient avec lancer_tests -Editeur (tâche de l'éditeur), ici les comptes logiques"));
			}
			E.Verifier(UHotPointFlashPolice::Trouver(E.Ctrl()) != nullptr, TEXT("préparés : le modificateur du flash est posé pour le joueur (voiture civile, outil d'essai demandé)"));
			E.Verifier(F && !F->PoliceEnService() && F->NombreLumieres() == 0, TEXT("préparés : la voiture du joueur (pas de police) n'a pas de gyrophare"));
			E.Verifier(E.P()->GetTableau().bPiloteAuto && FP && FP->PoliceEnService() && FP->NombreLumieres() == 2 * UHotPointEffetsVoiture::NombreGyrophares,
				TEXT("préparés : la police, conduite par le pilote automatique de l'essai (Tableau.bPiloteAuto), est une police IA d'essai : ses gyrophares sont posés"));
			E.M(TEXT("composants")) = F ? F->GetComposantsCrees() : 0;
			E.M(TEXT("composants_police")) = FP ? FP->GetComposantsCrees() : 0;
			E.M(TEXT("demandes")) = F ? F->GetComposantsDemandes() : 0;
			E.M(TEXT("demandes_police")) = FP ? FP->GetComposantsDemandes() : 0;
			E.M(TEXT("lumieres_police")) = FP ? FP->NombreLumieres() : 0;
			E.M(TEXT("halos_police")) = FP ? FP->NombreHalosPoses() : 0;
			// relecture, tâche 6 : la 20/20 a ses chiffres de la fiche alors que le modificateur du flash est dans la chaîne de la caméra
			FString Mesures;
			const bool bVingt = HotPointT02qVues::EstLaVingtSurVingt(E.V(), E.Ctrl()->PlayerCameraManager->GetCameraCacheView(), Mesures);
			E.Verifier(bVingt,
				FString::Printf(TEXT("préparés : la 20/20 de la fiche avec le modificateur du flash dans la chaîne (525 ± 15 cm derrière, 205 ± 15 cm de haut, champ 72 ± 1°, tangage -4 ± 1° : %s)"), *Mesures));
			// le coût des images de jeu mesuré à partir d'ici (les mises en place faites une fois sont comptées à part : GetCoutPreparationMs)
			if (UHotPointTracesPneus* Monde = E.Tr())
			{
				E.Ecrire(FString::Printf(TEXT("préparés : mises en place faites une fois : %.2f ms en tout, dont le chargement des assets %.2f ms (au début de la partie) ; images jusqu'ici : %.4f ms au plus (%d) ; coût des images remis à zéro"),
					Monde->GetCoutPreparationMs(), Monde->GetCoutChargementMs(), Monde->GetCoutMaxMs(), Monde->GetImagesMesurees()));
				// relecture, tâche 6 : sans rendu, même les premières images des voitures (leur mise en place est comptée à part) restent sous 1 ms :
				// le chargement des assets n'est plus dans une image de jeu
				if (!FApp::CanEverRender())
				{
					E.Verifier(Monde->GetImagesMesurees() > 0 && Monde->GetCoutMaxMs() < CoutMaxMs,
						FString::Printf(TEXT("préparés : sans rendu, aucune image de jeu au-dessus de %.0f ms depuis le début de la partie (%.4f ms au plus : les assets chargés hors des images)"), CoutMaxMs,
							Monde->GetCoutMaxMs()));
				}
				Monde->ReinitialiserCout();
			}
			return true;
		} });

		Etapes.Add({ TEXT("arrêt"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt")); } });

		// glissade : la fumée au-dessus de fumee_seuil, éteinte après ; traces d'un morceau tous les trace_pas_cm
		Etapes.Add({ TEXT("glissade"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("ecarts_seuil")) = 0.0;
				E.M(TEXT("ecarts_niagara")) = 0.0;
				E.M(TEXT("niagara_mesures")) = 0.0;
				E.M(TEXT("niagara_allumes")) = 0.0;
				E.M(TEXT("niagara_place_ecart")) = 0.0;
				E.M(TEXT("niagara_taille_ecart")) = 0.0;
				E.M(TEXT("niagara_taille")) = -1.0;
				E.M(TEXT("taille_visee")) = -1.0;
				E.M(TEXT("lisse_ecart")) = 0.0;
				E.M(TEXT("lisse_comparaisons")) = 0.0;
				E.M(TEXT("force_ecart")) = 0.0;
				E.M(TEXT("force_comparaisons")) = 0.0;
				E.DebuterSuivi();
				E.M(TEXT("lisse_max")) = 0.0;
				E.M(TEXT("criss_max")) = 0.0;
				E.M(TEXT("criss_zero")) = -1.0;
				E.M(TEXT("fumee_off")) = -1.0;
				E.M(TEXT("calme_depuis")) = -1.0;
				E.M(TEXT("morceaux_avant")) = E.Fx() ? E.Fx()->GetMorceauxPoses() : 0;
				E.M(TEXT("sections_avant")) = E.Tr() ? E.Tr()->GetSectionsRenvoyees() : 0;
				E.M(TEXT("images_glisse")) = 0.0;
				E.M(TEXT("rotation_ecart")) = 0.0;
				E.M(TEXT("rotation_attendue")) = 0.0;
				E.M(TEXT("rotation_hors")) = 0.0;
				E.M(TEXT("rotation_mesures")) = 0.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				E.SuivreFumee();
				const double Criss = E.V()->GetTableau().Crissement / 255.0;
				E.M(TEXT("criss_max")) = FMath::Max(E.M(TEXT("criss_max")), Criss);
				if (E.M(TEXT("phase")) == 0.0)
				{
					// point [2.4] : pendant l'élan (gaz seul, tout droit), la rotation donnée à la fumée = celle d'une roue qui roule
					if (E.M(TEXT("glisse_phase")) == 0.0 && E.Kmh() > HotPointT02qRotation::VitesseMinKmh)
					{
						E.SuivreRotation();
					}
					E.M(TEXT("images_glisse")) += E.M(TEXT("glisse_phase")) > 0.0 ? 1.0 : 0.0;
					if (Glisser(E, GlissadeFumeeS))
					{
						E.M(TEXT("phase")) = 1.0;
						E.M(TEXT("fin_glisse")) = E.Depuis;
						E.M(TEXT("fumee_tenue")) = E.M(TEXT("fumee_depuis")) >= 0.0 ? E.Depuis - E.M(TEXT("fumee_depuis")) : 0.0;
						E.M(TEXT("sections_glisse")) = (E.Tr() ? E.Tr()->GetSectionsRenvoyees() : 0) - E.M(TEXT("sections_avant"));
					}
					return false;
				}
				// le frein seul (le frein à main ferait crisser) : le crissement retombe, la fumée doit s'éteindre ; puis la voiture s'arrête
				E.Freiner(E.M(TEXT("fumee_off")) >= 0.0);
				if (Criss <= 0.0)
				{
					if (E.M(TEXT("criss_zero")) < 0.0)
					{
						E.M(TEXT("criss_zero")) = E.Depuis;
					}
				}
				else
				{
					E.M(TEXT("criss_zero")) = -1.0;
				}
				if (E.M(TEXT("criss_zero")) >= 0.0 && !E.UneFumee() && E.M(TEXT("fumee_off")) < 0.0)
				{
					E.M(TEXT("fumee_off")) = E.Depuis - E.M(TEXT("criss_zero"));
				}
				if (E.UneFumee())
				{
					E.M(TEXT("fumee_off")) = -1.0;
				}
				if (!E.Arretee(ArretTenuS, ArretDelaiS + E.M(TEXT("fin_glisse")), TEXT("glissade")))
				{
					return false;
				}
				double PirePas = 0.0;
				double PireSol = 0.0;
				E.MesurerTampon(PirePas, PireSol);
				const UHotPointTracesPneus* T = E.Tr();
				const int32 Poses = (E.Fx() ? E.Fx()->GetMorceauxPoses() : 0) - static_cast<int32>(E.M(TEXT("morceaux_avant")));
				const double SectionsParImage = E.M(TEXT("images_glisse")) > 0.0 ? E.M(TEXT("sections_glisse")) / E.M(TEXT("images_glisse")) : 0.0;
				E.Ecrire(FString::Printf(TEXT("glissade : crissement au plus %.2f ; glissement lissé au plus %.3f ; fumée tenue %.2f s ; éteinte %.2f s après le crissement retombé à 0 ; écarts au seuil %.0f, au Niagara %.0f ; %d morceau(x) de trace posés, %d dans le tampon (%d au plus) ; morceaux à %.3f cm de trace_pas_cm (%.1f cm) au pire, début à %.2f cm du sol ; %.2f section(s) renvoyée(s) par image ; maillage %s"),
					E.M(TEXT("criss_max")), E.M(TEXT("lisse_max")), E.M(TEXT("fumee_tenue")), E.M(TEXT("fumee_off")), E.M(TEXT("ecarts_seuil")), E.M(TEXT("ecarts_niagara")), Poses,
					T ? T->GetTampon().Num() : -1, T ? T->GetTampon().Capacite() : -1, PirePas, E.L.trace_pas_cm, PireSol, SectionsParImage,
					T && T->GetMaillage() ? (T->TracesAvecMatiere() ? TEXT("posé (M_TracePneu)") : TEXT("posé (matériau du moteur, repli)")) : TEXT("ABSENT")));
				E.Ecrire(FString::Printf(TEXT("glissade (point [2.4]) : élan tout droit, rotation donnée à la fumée à %.3f rad/s au pire d'une roue qui roule (au plus %.0f rad/s attendus), %.0f mesure(s) hors tolérance sur %.0f"),
					E.M(TEXT("rotation_ecart")), E.M(TEXT("rotation_attendue")), E.M(TEXT("rotation_hors")), E.M(TEXT("rotation_mesures"))));
				E.Verifier(E.M(TEXT("rotation_mesures")) > 0.0 && E.M(TEXT("rotation_hors")) == 0.0 && E.M(TEXT("rotation_attendue")) * E.L.fumee_rotation_facteur >= 1.0,
					FString::Printf(TEXT("glissade : la rotation de chaque roue donnée à la fumée = celle d'une roue qui roule (à %.0f rad/s ou %.0f %% près ; à %.0f km/h : plus de %.0f rad/s, part de rotation pleine)"),
						HotPointT02qRotation::ToleranceRadS, HotPointT02qRotation::TolerancePart * 100.0, GlissadeKmh, 1.0 / E.L.fumee_rotation_facteur));
				E.Verifier(E.M(TEXT("fumee_tenue")) >= GlissadeFumeeS, FString::Printf(TEXT("glissade : la fumée s'allume (glissement lissé au-dessus de %.1f) et tient %.1f s"), E.L.fumee_seuil, GlissadeFumeeS));
				E.Verifier(E.M(TEXT("ecarts_seuil")) == 0.0, TEXT("glissade : à chaque image, fumée allumée exactement quand le glissement lissé dépasse fumee_seuil"));
				// relecture, tâche 6 : le fil du glissement du serveur aux effets (son unité) ; la police posée ne montre rien
				FString Matiere;
				const bool bMatiere = MatiereDesTraces(T, Matiere);
				E.Ecrire(FString::Printf(TEXT("glissade (relecture, tâche 6) : glissement lissé recalculé (AvancerGlissementLisse, effort TC4) à %.6f au pire sur %.0f mesure(s) ; force du dernier morceau à %.6f de ForceTrace(effort TC4) sur %.0f ; police posée : %.0f écart(s) sur %.0f image(s) (fumée, traces, turbo) ; maillage des traces : instance de %s ; %.0f lecture(s) de l'essai sans exactement une mise à jour du composant depuis la précédente (pas comparées)"),
					E.M(TEXT("lisse_ecart")), E.M(TEXT("lisse_comparaisons")), E.M(TEXT("force_ecart")), E.M(TEXT("force_comparaisons")), E.M(TEXT("police_ecarts")), E.M(TEXT("police_mesures")), *Matiere,
					E.M(TEXT("suivi_sans_une_mise_a_jour"))));
				E.Verifier(E.M(TEXT("lisse_comparaisons")) > 0.0 && E.M(TEXT("lisse_ecart")) <= RecalculTolerance,
					FString::Printf(TEXT("glissade : le glissement lissé de chaque roue suit la charge TC4 et le crissement (recalculé à %.0e près)"), RecalculTolerance));
				E.Verifier(E.M(TEXT("force_comparaisons")) > 0.0 && E.M(TEXT("force_ecart")) <= RecalculTolerance,
					FString::Printf(TEXT("glissade : chaque nouveau dernier morceau a la force ForceTrace(effort TC4 par roue) (à %.0e près)"), RecalculTolerance));
				E.Verifier(E.M(TEXT("police_mesures")) > 0.0 && E.M(TEXT("police_ecarts")) == 0.0, TEXT("glissade : la voiture de police posée n'a ni fumée, ni nouvelle trace, ni turbo"));
				E.Verifier(bMatiere, FString::Printf(TEXT("glissade : le maillage des traces dessine avec M_TracePneu, ou sans elle avec le matériau du moteur (%s)"), *Matiere));
				// le Niagara de chaque roue : l'état du moteur (relecture, tâche 6 ; seulement quand le moteur dessine : lancer_tests -Editeur)
				if (FApp::CanEverRender() && T && T->GetFumee())
				{
					E.Ecrire(FString::Printf(TEXT("glissade (Niagara, état du moteur) : %.0f mesure(s), %.0f écart(s) entre « Active » demandé et la fumée allumée, %.0f mesure(s) allumée(s) en marche ; place du composant à %.4f cm au pire du bas de sa roue (repère de la voiture) ; User.Taille à %.4f au pire de TailleFumee (dernière : %.4f, visée %.4f)"),
						E.M(TEXT("niagara_mesures")), E.M(TEXT("ecarts_niagara")), E.M(TEXT("niagara_allumes")), E.M(TEXT("niagara_place_ecart")), E.M(TEXT("niagara_taille_ecart")),
						E.M(TEXT("niagara_taille")), E.M(TEXT("taille_visee"))));
					E.Verifier(E.M(TEXT("niagara_mesures")) > 0.0 && E.M(TEXT("ecarts_niagara")) == 0.0 && E.M(TEXT("niagara_allumes")) > 0.0,
						TEXT("glissade : le système Niagara de chaque roue est en marche pour le moteur (état demandé Active) exactement quand sa fumée est allumée"));
					E.Verifier(E.M(TEXT("niagara_place_ecart")) <= NiagaraPlaceToleranceCm,
						FString::Printf(TEXT("glissade : le composant Niagara de la fumée au bas de sa roue (à %.2f cm près)"), NiagaraPlaceToleranceCm));
					E.Verifier(E.M(TEXT("niagara_taille_ecart")) <= NiagaraTailleTolerance,
						FString::Printf(TEXT("glissade : User.Taille reçu par le Niagara = TailleFumee(|v| en m/s) à %.2f près"), NiagaraTailleTolerance));
				}
				else
				{
					E.Ecrire(TEXT("glissade : composants Niagara non créés (machine sans rendu ou sans NS_FumeePneu) : leur état se vérifie avec lancer_tests -Editeur"));
				}
				E.Verifier(E.M(TEXT("fumee_off")) >= 0.0 && E.M(TEXT("fumee_off")) <= FumeeEteinteDelaiS,
					FString::Printf(TEXT("glissade : fumée éteinte %.1f s au plus après le crissement retombé à 0"), FumeeEteinteDelaiS));
				E.Verifier(Poses > 0 && T && T->GetTampon().Num() > 0, TEXT("glissade : des traces sont posées dans le tampon du monde"));
				E.Verifier(PirePas <= PasToleranceCm, FString::Printf(TEXT("glissade : un morceau de trace tous les %.1f ± %.0f cm"), E.L.trace_pas_cm, PasToleranceCm));
				E.Verifier(PireSol <= TraceSolMaxCm, FString::Printf(TEXT("glissade : les traces posées au sol (%.0f cm au plus)"), TraceSolMaxCm));
				E.Verifier(T && T->GetMaillage() && T->GetMaillage()->GetNumSections() == FMath::DivideAndRoundUp(E.L.trace_morceaux, 100),
					TEXT("glissade : le maillage des traces est posé, une section par 100 morceaux"));
				E.Verifier(SectionsParImage <= SectionsParImageMax, FString::Printf(TEXT("glissade : au plus %.0f sections renvoyées par image en moyenne (seulement celles qui changent)"), SectionsParImageMax));
				return true;
			} });

		// R en glissade (point de vigilance 5, remarque [4.5]) : reposée loin d'ici à RKmh, elle glisse encore à sa nouvelle place ; rien
		// entre les deux places, aucun morceau plus long que trace_pas_cm + 1 cm, la fumée s'arrête
		Etapes.Add({ TEXT("R en glissade"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("calme_depuis")) = -1.0;
				E.M(TEXT("r_kmh_apres")) = -1.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointTracesPneus* T = E.Tr();
				const UHotPointEffetsVoiture* F = E.Fx();
				if (E.M(TEXT("phase")) == 0.0)
				{
					if (!Glisser(E, RFumeeS))
					{
						return false;
					}
					// R : la voiture reposée loin d'ici (AHotPointVoiture::Teleporter, comme la touche R du tour), lancée à RKmh ; elle continue de
					// glisser là-bas (frein à main, volant et gaz à fond)
					E.M(TEXT("fumee_avant")) = E.UneFumee() ? 1.0 : 0.0;
					E.M(TEXT("ajoutes_avant")) = T ? T->GetMorceauxAjoutes() : 0;
					E.M(TEXT("coupures_avant")) = F ? F->GetCoupures() : 0;
					E.M(TEXT("ancienne_x")) = E.V()->GetActorLocation().X;
					E.M(TEXT("ancienne_y")) = E.V()->GetActorLocation().Y;
					E.M(TEXT("r_kmh_avant")) = E.Kmh();
					E.V()->Teleporter(FTransform(FRotator::ZeroRotator, PlaceR), RKmh / 0.036f);
					E.Commander(1.f, 0.f, 1.f, true);
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("r_temps")) = E.Depuis;
					E.M(TEXT("r_image")) = E.Images;
					return false;
				}
				E.Commander(1.f, 0.f, 1.f, true);
				if (E.Images == static_cast<int32>(E.M(TEXT("r_image"))) + 1)
				{
					E.M(TEXT("fumee_apres")) = E.UneFumee() ? 1.0 : 0.0;
					E.M(TEXT("r_kmh_apres")) = E.Kmh();
				}
				if (E.Depuis - E.M(TEXT("r_temps")) < RObservationS)
				{
					return false;
				}
				// les morceaux posés après R : aucun entre les deux places (près du segment de l'ancienne place à la nouvelle, loin de la nouvelle),
				// aucun plus long qu'un pas
				const FVector Ancienne(E.M(TEXT("ancienne_x")), E.M(TEXT("ancienne_y")), 0.0);
				const FVector Nouvelle(PlaceR.X, PlaceR.Y, 0.0);
				const TArray<FHotPointMorceauTrace> Apres = MorceauxDepuis(T, static_cast<int32>(E.M(TEXT("ajoutes_avant"))));
				int32 Entre = 0;
				int32 Longs = 0;
				double PlusLong = 0.0;
				for (const FHotPointMorceauTrace& Morceau : Apres)
				{
					const double Longueur = FVector::Dist(Morceau.Debut, Morceau.Fin);
					PlusLong = FMath::Max(PlusLong, Longueur);
					Longs += Longueur > E.L.trace_pas_cm + PasToleranceCm ? 1 : 0;
					const FVector Milieu(0.5 * (Morceau.Debut.X + Morceau.Fin.X), 0.5 * (Morceau.Debut.Y + Morceau.Fin.Y), 0.0);
					Entre += FMath::PointDistToSegment(Milieu, Ancienne, Nouvelle) <= RSegmentCm && FVector::Dist(Milieu, Nouvelle) > RLoinCm ? 1 : 0;
				}
				double PirePas = 0.0;
				double PireSol = 0.0;
				E.MesurerTampon(PirePas, PireSol);
				E.Ecrire(FString::Printf(TEXT("R en glissade (remarque [4.5]) : fumée %s avant R, %.1f km/h ; R de (%.0f ; %.0f) à (%.0f ; %.0f), lancée à %.0f km/h (%.1f km/h à l'image suivante) ; fumée %s à l'image suivante ; coupures %d ; %d morceau(x) posé(s) en %.1f s après R, dont %d entre les deux places (à %.0f m du segment, à plus de %.0f m de la nouvelle place), %d plus long(s) que %.1f cm (le plus long : %.3f cm) ; morceaux du tampon à %.3f cm de trace_pas_cm au pire"),
					E.M(TEXT("fumee_avant")) > 0.0 ? TEXT("allumée") : TEXT("ÉTEINTE"), E.M(TEXT("r_kmh_avant")), Ancienne.X, Ancienne.Y, PlaceR.X, PlaceR.Y, RKmh, E.M(TEXT("r_kmh_apres")),
					E.M(TEXT("fumee_apres")) > 0.0 ? TEXT("ENCORE ALLUMÉE") : TEXT("éteinte"), F ? F->GetCoupures() - static_cast<int32>(E.M(TEXT("coupures_avant"))) : -1, Apres.Num(), RObservationS, Entre,
					RSegmentCm / 100.0, RLoinCm / 100.0, Longs, E.L.trace_pas_cm + PasToleranceCm, PlusLong, PirePas));
				E.Verifier(E.M(TEXT("fumee_avant")) > 0.0, TEXT("R en glissade : la voiture fumait au moment de R"));
				E.Verifier(E.M(TEXT("r_kmh_apres")) >= RKmhMin, FString::Printf(TEXT("R en glissade : R à plus de %.0f km/h, la voiture lancée à sa nouvelle place"), RKmhMin));
				E.Verifier(E.M(TEXT("fumee_apres")) == 0.0, TEXT("R en glissade : la fumée s'arrête dès l'image suivante"));
				E.Verifier(F && F->GetCoupures() > E.M(TEXT("coupures_avant")), TEXT("R en glissade : les traces de la voiture sont coupées"));
				E.Verifier(Apres.Num() > 0, TEXT("R en glissade : la voiture glisse encore après R, des morceaux sont posés à sa nouvelle place (l'essai voit donc ce qui suit R)"));
				E.Verifier(Entre == 0 && Longs == 0 && PirePas <= PasToleranceCm,
					FString::Printf(TEXT("R en glissade : aucune trace entre l'ancienne et la nouvelle place, aucun morceau plus long que trace_pas_cm + %.0f cm"), PasToleranceCm));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt après R"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt après R")); } });

		// remarque [4.2] : glissade puis saut ; roue en l'air, la fumée qui retombe suit la roue (sa place : le bas de la roue à l'écran), pas
		// le dernier point au sol ; aucune trace posée pendant que les 4 roues sont en l'air
		Etapes.Add({ TEXT("glissade en l'air"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("air_vu")) = 0.0;
				E.M(TEXT("air_fumee")) = 0.0;
				E.M(TEXT("air_ecart")) = 0.0;
				E.M(TEXT("air_ecart_sol")) = 0.0;
				E.M(TEXT("air_images")) = 0.0;
				E.M(TEXT("air_morceaux")) = 0.0;
				E.M(TEXT("air_sol_depuis")) = -1.0;
				for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
				{
					E.SolFumee[Roue] = E.Fx() ? E.Fx()->GetPlaceFumee(Roue) : FVector::ZeroVector;
				}
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointEffetsVoiture* F = E.Fx();
				if (!F)
				{
					E.Verifier(false, TEXT("glissade en l'air : le composant d'effets a disparu"));
					return true;
				}
				if (E.M(TEXT("phase")) == 0.0)
				{
					for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
					{
						E.SolFumee[Roue] = F->RoueAuSol(Roue) ? F->GetPlaceFumee(Roue) : E.SolFumee[Roue];
					}
					if (!Glisser(E, AirFumeeS))
					{
						return false;
					}
					// le saut : la vitesse de la voiture, plus AirSautCmS vers le haut (comme un tremplin)
					E.M(TEXT("air_fumee_avant")) = E.UneFumee() ? 1.0 : 0.0;
					E.M(TEXT("air_kmh")) = E.Kmh();
					E.V()->GetCorps()->SetPhysicsLinearVelocity(E.V()->GetVelocity() + FVector(0.0, 0.0, AirSautCmS));
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("air_debut")) = E.Depuis;
					E.M(TEXT("air_morceaux_prec")) = F->GetMorceauxPoses();
					return false;
				}
				E.Commander(0.f, 0.f, 0.f, false);
				int32 EnLAir = 0;
				for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
				{
					if (F->RoueAuSol(Roue))
					{
						E.SolFumee[Roue] = F->GetPlaceFumee(Roue);
						continue;
					}
					++EnLAir;
					const UStaticMeshComponent* RoueVue = RoueEcran(E.V(), Roue);
					if (F->FumeeAllumee(Roue) && RoueVue)
					{
						// attendue : le bas de la roue à l'écran (un rayon sous son centre, selon le haut de la voiture), dans le repère de la voiture
						const FVector Attendue = E.V()->GetActorTransform().InverseTransformPositionNoScale(RoueVue->GetComponentLocation()) - FVector(0.0, 0.0, RayonRoue(E.V(), Roue));
						E.M(TEXT("air_ecart")) = FMath::Max(E.M(TEXT("air_ecart")), FVector::Dist(F->GetPlaceFumeeLocale(Roue), Attendue));
						E.M(TEXT("air_ecart_sol")) = FMath::Max(E.M(TEXT("air_ecart_sol")), FVector::Dist(F->GetPlaceFumee(Roue), E.SolFumee[Roue]));
						E.M(TEXT("air_fumee")) += 1.0;
					}
				}
				const int32 Poses = F->GetMorceauxPoses();
				if (EnLAir == UHotPointEffetsVoiture::NombreRoues)
				{
					E.M(TEXT("air_vu")) = 1.0;
					E.M(TEXT("air_images")) += 1.0;
					E.M(TEXT("air_morceaux")) += Poses - E.M(TEXT("air_morceaux_prec"));
				}
				E.M(TEXT("air_morceaux_prec")) = Poses;
				// fin : de retour au sol (les 4 roues) depuis AirSolS après le saut, ou AirMaxS
				if (E.M(TEXT("air_vu")) > 0.0 && EnLAir == 0)
				{
					if (E.M(TEXT("air_sol_depuis")) < 0.0)
					{
						E.M(TEXT("air_sol_depuis")) = E.Depuis;
					}
				}
				else
				{
					E.M(TEXT("air_sol_depuis")) = -1.0;
				}
				const bool bRetombee = E.M(TEXT("air_sol_depuis")) >= 0.0 && E.Depuis - E.M(TEXT("air_sol_depuis")) >= AirSolS;
				if (!bRetombee && E.Depuis - E.M(TEXT("air_debut")) < AirMaxS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("glissade en l'air (remarque [4.2]) : fumée %s au saut, %.1f km/h, lancée à %.0f cm/s vers le haut ; 4 roues en l'air %.0f image(s) ; roue en l'air et fumée allumée : %.0f mesure(s), place de la fumée à %.3f cm au pire du bas de la roue à l'écran, jusqu'à %.1f cm du dernier point au sol ; %.0f morceau(x) de trace posé(s) les 4 roues en l'air"),
					E.M(TEXT("air_fumee_avant")) > 0.0 ? TEXT("allumée") : TEXT("ÉTEINTE"), E.M(TEXT("air_kmh")), AirSautCmS, E.M(TEXT("air_images")), E.M(TEXT("air_fumee")), E.M(TEXT("air_ecart")),
					E.M(TEXT("air_ecart_sol")), E.M(TEXT("air_morceaux"))));
				E.Verifier(E.M(TEXT("air_fumee_avant")) > 0.0 && E.M(TEXT("air_vu")) > 0.0, TEXT("glissade en l'air : la voiture fumait et a quitté le sol (4 roues en l'air)"));
				E.Verifier(E.M(TEXT("air_fumee")) > 0.0, TEXT("glissade en l'air : la fumée retombe encore quand la roue est en l'air (le cas de la remarque [4.2])"));
				E.Verifier(E.M(TEXT("air_ecart")) <= AirToleranceCm,
					FString::Printf(TEXT("glissade en l'air : roue en l'air, la fumée suit la roue (le bas de la roue à l'écran, à %.1f cm près), pas le dernier point au sol"), AirToleranceCm));
				E.Verifier(E.M(TEXT("air_morceaux")) == 0.0, TEXT("glissade en l'air : la trace s'arrête, aucun morceau posé les 4 roues en l'air"));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt après le saut"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt après le saut")); } });

		// remarque [4.5] (point de vigilance 5) : le joueur descend pendant une glissade : les traces coupées, la fumée arrêtée dès l'image
		// suivante, aucun morceau ne continue la trace d'avant ; puis il remonte (un autre conducteur) : coupées encore
		Etapes.Add({ TEXT("sortie en glissade"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("calme_depuis")) = -1.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointEffetsVoiture* F = E.Fx();
				const UHotPointTracesPneus* T = E.Tr();
				if (!F || !E.Perso.IsValid())
				{
					E.Verifier(false, TEXT("sortie en glissade : le composant d'effets ou le joueur a disparu"));
					return true;
				}
				if (E.M(TEXT("phase")) == 0.0)
				{
					if (!Glisser(E, SortieFumeeS))
					{
						return false;
					}
					// le joueur descend (E au volant) ; l'essai ne touche plus aux touches de la voiture jusqu'au contrôle de l'image suivante
					E.M(TEXT("sortie_fumee_avant")) = E.UneFumee() ? 1.0 : 0.0;
					E.M(TEXT("sortie_kmh")) = E.Kmh();
					E.M(TEXT("sortie_coupures")) = F->GetCoupures();
					E.M(TEXT("sortie_ajoutes")) = T ? T->GetMorceauxAjoutes() : 0;
					E.Perso->QuitterVoiture();
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("sortie_image")) = E.Images;
					return false;
				}
				if (E.M(TEXT("phase")) == 1.0)
				{
					if (E.Images < static_cast<int32>(E.M(TEXT("sortie_image"))) + 1)
					{
						return false;
					}
					E.M(TEXT("sortie_fumee_apres")) = E.UneFumee() ? 1.0 : 0.0;
					E.M(TEXT("sortie_coupures_apres")) = F->GetCoupures();
					E.M(TEXT("sortie_conducteur")) = E.V()->GetConducteur() != nullptr ? 1.0 : 0.0;
					E.M(TEXT("phase")) = 2.0;
					E.M(TEXT("sortie_t")) = E.Depuis;
					return false;
				}
				if (E.M(TEXT("phase")) == 2.0)
				{
					// la voiture laissée glisser SortieGlisseS (des traces peuvent repartir), puis arrêtée par le pilote automatique de l'essai (ce
					// n'est pas un conducteur) ; le joueur debout (pas à terre) ; alors il remonte
					if (E.Depuis - E.M(TEXT("sortie_t")) < SortieGlisseS)
					{
						return false;
					}
					E.Freiner();
					if (!E.Arretee(ArretTenuS, ArretDelaiS + E.M(TEXT("sortie_t")), TEXT("sortie en glissade")))
					{
						return false;
					}
					if (E.Perso->EstATerre())
					{
						E.Verifier(false, TEXT("sortie en glissade : le joueur, descendu en glissade, n'est pas à terre"));
						return true;
					}
					// aucun morceau posé depuis la sortie ne commence là où finit un morceau d'avant (la trace d'avant ne continue pas)
					const int32 AjoutesSortie = static_cast<int32>(E.M(TEXT("sortie_ajoutes")));
					const TArray<FHotPointMorceauTrace> Recents = MorceauxDepuis(T, AjoutesSortie - SortieAvantMorceaux);
					const int32 Apres = FMath::Clamp((T ? T->GetMorceauxAjoutes() : 0) - AjoutesSortie, 0, Recents.Num());
					int32 Continuations = 0;
					for (int32 A = 0; A < Apres; ++A)
					{
						for (int32 B = Apres; B < Recents.Num(); ++B)
						{
							Continuations += FVector::Dist(Recents[A].Debut, Recents[B].Fin) <= SortieContinuationCm ? 1 : 0;
						}
					}
					E.M(TEXT("sortie_apres")) = Apres;
					E.M(TEXT("sortie_continuations")) = Continuations;
					E.M(TEXT("retour_coupures")) = F->GetCoupures();
					E.Verifier(E.Perso->MonterDans(E.V()), TEXT("sortie en glissade : le joueur remonte dans sa voiture"));
					E.M(TEXT("phase")) = 3.0;
					E.M(TEXT("retour_image")) = E.Images;
					return false;
				}
				if (E.Images < static_cast<int32>(E.M(TEXT("retour_image"))) + 1)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("sortie en glissade (remarque [4.5]) : fumée %s, %.1f km/h quand le joueur descend ; image suivante : conducteur %s, coupures +%d, fumée %s ; %d morceau(x) posé(s) ensuite, %d continuant la trace d'avant ; il remonte : coupures +%d, il conduit %s"),
					E.M(TEXT("sortie_fumee_avant")) > 0.0 ? TEXT("allumée") : TEXT("ÉTEINTE"), E.M(TEXT("sortie_kmh")), E.M(TEXT("sortie_conducteur")) > 0.0 ? TEXT("ENCORE LÀ") : TEXT("parti"),
					static_cast<int32>(E.M(TEXT("sortie_coupures_apres")) - E.M(TEXT("sortie_coupures"))), E.M(TEXT("sortie_fumee_apres")) > 0.0 ? TEXT("ENCORE ALLUMÉE") : TEXT("éteinte"),
					static_cast<int32>(E.M(TEXT("sortie_apres"))), static_cast<int32>(E.M(TEXT("sortie_continuations"))), F->GetCoupures() - static_cast<int32>(E.M(TEXT("retour_coupures"))),
					E.Ctrl()->GetPawn() == E.V() ? TEXT("de nouveau") : TEXT("PAS")));
				E.Verifier(E.M(TEXT("sortie_fumee_avant")) > 0.0 && E.M(TEXT("sortie_conducteur")) == 0.0, TEXT("sortie en glissade : la voiture fumait quand le joueur est descendu"));
				E.Verifier(E.M(TEXT("sortie_coupures_apres")) > E.M(TEXT("sortie_coupures")), TEXT("sortie en glissade : le conducteur parti, les traces sont coupées"));
				E.Verifier(E.M(TEXT("sortie_fumee_apres")) == 0.0, TEXT("sortie en glissade : le conducteur parti, la fumée s'arrête dès l'image suivante"));
				// S17 (12/11) : la voiture laissée sans conducteur se redresse maintenant toute seule (contre-braquage automatique, sortie de
				// glisse nette) : elle peut ne plus poser de trace après la sortie ; ce qui compte reste qu'aucune trace ne relie l'avant à l'après
				E.Verifier(E.M(TEXT("sortie_continuations")) == 0.0,
					TEXT("sortie en glissade : aucun morceau posé après la sortie ne relie la trace d'avant à la nouvelle"));
				E.Verifier(F->GetCoupures() > E.M(TEXT("retour_coupures")) && E.Ctrl()->GetPawn() == E.V(), TEXT("sortie en glissade : un conducteur remonte, les traces sont coupées encore"));
				return true;
			} });

		// turbo : l'effet et la flamme d'après Tableau.bTurbo (serveur)
		Etapes.Add({ TEXT("turbo"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("turbo_vrai")) = -1.0;
				E.M(TEXT("turbo_plein")) = -1.0;
				E.M(TEXT("lache")) = -1.0;
				E.M(TEXT("turbo_faux")) = -1.0;
				E.M(TEXT("turbo_zero")) = -1.0;
				E.M(TEXT("feux_turbo")) = 0.0;
				E.M(TEXT("feux_retour")) = -1.0;
				E.M(TEXT("flamme_ecarts")) = 0.0;
				E.M(TEXT("flamme_mesures")) = 0.0;
				E.M(TEXT("flamme_en_marche")) = 0.0;
				E.M(TEXT("flamme_force_ecart")) = 0.0;
				E.M(TEXT("flamme_place_ecarts")) = 0.0;
				E.M(TEXT("flamme_x")) = 0.0;
				E.M(TEXT("flamme_arriere")) = 0.0;
				E.DebuterSuivi();
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointEffetsVoiture* F = E.Fx();
				const bool bLache = E.Depuis >= TurboTenuS;
				E.Commander(1.f, 0.f, 0.f, false, !bLache);
				const bool bTurbo = E.V()->GetTableau().bTurbo;
				const double Niveau = F ? F->GetNiveauTurbo() : 0.0;
				if (!bLache)
				{
					if (bTurbo && E.M(TEXT("turbo_vrai")) < 0.0)
					{
						E.M(TEXT("turbo_vrai")) = E.Depuis;
					}
					if (Niveau >= TurboPlein && E.M(TEXT("turbo_plein")) < 0.0)
					{
						E.M(TEXT("turbo_plein")) = E.Depuis;
					}
					if (bTurbo)
					{
						E.M(TEXT("feux_turbo")) = F ? F->GetFeuxArriere() : 0.0;
					}
				}
				else
				{
					if (E.M(TEXT("lache")) < 0.0)
					{
						E.M(TEXT("lache")) = E.Depuis;
					}
					if (!bTurbo && E.M(TEXT("turbo_faux")) < 0.0)
					{
						E.M(TEXT("turbo_faux")) = E.Depuis;
					}
					if (E.M(TEXT("turbo_faux")) >= 0.0 && Niveau <= 0.0 && E.M(TEXT("turbo_zero")) < 0.0)
					{
						E.M(TEXT("turbo_zero")) = E.Depuis;
					}
					if (E.M(TEXT("turbo_faux")) >= 0.0 && F && FMath::IsNearlyEqual(F->GetFeuxArriere(), E.L.feux_intensite, 1.e-3f) && E.M(TEXT("feux_retour")) < 0.0)
					{
						E.M(TEXT("feux_retour")) = E.Depuis;
					}
				}
				// relecture, tâche 6 : la flamme pour le moteur (l'état demandé à son système Niagara, pas notre drapeau) : en marche exactement
				// tant que l'effet est au-dessus de 0 ; User.Force = l'effet ; à l'arrière de la boîte (X < 0), tournée vers l'arrière de la voiture
				if (const UNiagaraComponent* Flamme = F ? F->GetFlamme() : nullptr)
				{
					const bool bEnMarche = NiagaraEnMarche(Flamme);
					E.M(TEXT("flamme_mesures")) += 1.0;
					E.M(TEXT("flamme_ecarts")) += bEnMarche != (Niveau > 0.0) ? 1.0 : 0.0;
					if (Niveau > 0.0)
					{
						bool bValide = false;
						const float Force = Flamme->GetVariableFloat(ParamForceNiagara, bValide);
						const double Arriere = FVector::DotProduct(Flamme->GetForwardVector(), E.V()->GetActorForwardVector());
						E.M(TEXT("flamme_en_marche")) += bEnMarche ? 1.0 : 0.0;
						E.M(TEXT("flamme_force_ecart")) = FMath::Max(E.M(TEXT("flamme_force_ecart")), bValide ? FMath::Abs(Force - Niveau) : 99.0);
						E.M(TEXT("flamme_place_ecarts")) += Flamme->GetRelativeLocation().X >= 0.0 || Arriere > FlammeArriereMax ? 1.0 : 0.0;
						E.M(TEXT("flamme_x")) = Flamme->GetRelativeLocation().X;
						E.M(TEXT("flamme_arriere")) = Arriere;
					}
				}
				E.SuivrePoliceAuRepos();
				if (E.Depuis < TurboTenuS + TurboLacheS)
				{
					return false;
				}
				const double Image = 1.0 / 60.0;
				const double Montee = E.M(TEXT("turbo_plein")) - E.M(TEXT("turbo_vrai"));
				const double Retombee = E.M(TEXT("turbo_zero")) - E.M(TEXT("turbo_faux"));
				const double RetourFeux = E.M(TEXT("feux_retour")) - E.M(TEXT("turbo_faux"));
				E.Ecrire(FString::Printf(TEXT("turbo : Tableau.bTurbo vrai %.3f s après la touche ; effet plein %.3f s après (turbo_montee_s %.2f) ; lâché : bTurbo faux %.3f s après, effet à 0 %.3f s après (turbo_retombee_s %.2f) ; feux arrière %.1f pendant (%.1f), revenus à %.1f en %.3f s (%.2f) ; flamme : %s, %.0f écart(s)"),
					E.M(TEXT("turbo_vrai")), Montee, E.L.turbo_montee_s, E.M(TEXT("turbo_faux")) - E.M(TEXT("lache")), Retombee, E.L.turbo_retombee_s, E.M(TEXT("feux_turbo")), E.L.turbo_feux_intensite,
					E.L.feux_intensite, RetourFeux, E.L.turbo_feux_arret_s, F && F->GetFlamme() ? TEXT("composant gardé") : TEXT("sans NS_FlammeTurbo"), E.M(TEXT("flamme_ecarts"))));
				E.Verifier(E.M(TEXT("turbo_vrai")) >= 0.0, TEXT("turbo : le serveur dit que le turbo pousse (Tableau.bTurbo)"));
				E.Verifier(E.M(TEXT("turbo_plein")) >= 0.0 && FMath::Abs(Montee - E.L.turbo_montee_s) <= ImagesTolerance * Image,
					FString::Printf(TEXT("turbo : effet plein en %.2f s (à %d images près)"), E.L.turbo_montee_s, ImagesTolerance));
				E.Verifier(E.M(TEXT("turbo_zero")) >= 0.0 && FMath::Abs(Retombee - E.L.turbo_retombee_s) <= ImagesTolerance * Image,
					FString::Printf(TEXT("turbo : lâché, l'effet retombe à 0 en %.2f s (à %d images près)"), E.L.turbo_retombee_s, ImagesTolerance));
				E.Verifier(FMath::IsNearlyEqual(E.M(TEXT("feux_turbo")), static_cast<double>(E.L.turbo_feux_intensite), 1.e-3)
					&& E.M(TEXT("feux_retour")) >= 0.0 && RetourFeux <= E.L.turbo_feux_arret_s + ImagesTolerance * Image,
					FString::Printf(TEXT("turbo : feux arrière à %.0f pendant le turbo, revenus à %.0f en %.2f s"), E.L.turbo_feux_intensite, E.L.feux_intensite, E.L.turbo_feux_arret_s));
				E.Verifier(E.M(TEXT("police_mesures")) > 0.0 && E.M(TEXT("police_ecarts")) == 0.0, TEXT("turbo : la voiture de police posée n'a ni turbo, ni fumée, ni nouvelle trace"));
				if (FApp::CanEverRender() && E.Tr() && E.Tr()->GetFlamme())
				{
					E.Ecrire(FString::Printf(TEXT("turbo (flamme, état du moteur ; relecture, tâche 6) : %.0f mesure(s), %.0f écart(s) entre « Active » demandé et l'effet au-dessus de 0, %.0f mesure(s) en marche ; User.Force à %.6f au pire de l'effet ; place : X %.1f cm, vers l'arrière %.4f (produit scalaire avec l'avant de la voiture), %.0f écart(s)"),
						E.M(TEXT("flamme_mesures")), E.M(TEXT("flamme_ecarts")), E.M(TEXT("flamme_en_marche")), E.M(TEXT("flamme_force_ecart")), E.M(TEXT("flamme_x")), E.M(TEXT("flamme_arriere")),
						E.M(TEXT("flamme_place_ecarts"))));
					E.Verifier(E.M(TEXT("flamme_mesures")) > 0.0 && E.M(TEXT("flamme_ecarts")) == 0.0 && E.M(TEXT("flamme_en_marche")) > 0.0,
						TEXT("turbo : le système Niagara de la flamme est en marche pour le moteur (état demandé Active) exactement tant que l'effet est au-dessus de 0"));
					E.Verifier(E.M(TEXT("flamme_force_ecart")) <= RecalculTolerance, TEXT("turbo : User.Force reçu par le Niagara = l'effet du turbo"));
					E.Verifier(E.M(TEXT("flamme_place_ecarts")) == 0.0, TEXT("turbo : la flamme à l'arrière de la boîte (X < 0), tournée vers l'arrière de la voiture"));
				}
				else
				{
					E.Ecrire(TEXT("turbo : composant Niagara de la flamme non créé (machine sans rendu ou sans NS_FlammeTurbo) : son état se vérifie avec lancer_tests -Editeur"));
				}
				return true;
			} });

		Etapes.Add({ TEXT("arrêt après turbo"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt après turbo")); } });

		// police IA d'essai : gyrophares à gyrophare_vitesse_deg_s, halos allumés halo_allume_s, éteints halo_eteint_s
		Etapes.Add({ TEXT("gyrophares"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.PoserPoliceDevant(PoliceProcheCm);
				E.M(TEXT("angle_total")) = 0.0;
				E.M(TEXT("angle_prec")) = -1.0;
				E.M(TEXT("angle_debut_t")) = -1.0;
				E.M(TEXT("angle_fin_t")) = -1.0;
				E.M(TEXT("ecart_lumiere")) = 0.0;
				E.M(TEXT("halo_prec")) = -1.0;
				E.M(TEXT("halo_ecarts")) = 0.0;
				E.M(TEXT("halo_taille_ecart")) = 0.0;
				E.M(TEXT("halo_taille_mesures")) = 0.0;
				E.M(TEXT("halo_diametre_proche")) = 0.0;
				E.M(TEXT("halo_distance_proche")) = 0.0;
				E.Serie.Reset();
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, true);
				const UHotPointEffetsVoiture* FP = E.FxP();
				if (E.Depuis < PoliceRepos || !FP)
				{
					return false;
				}
				const double T = E.Maintenant;
				// la vitesse des gyrophares sur GyroMesureS : l'angle déroulé image par image
				if (E.Depuis < PoliceRepos + GyroMesureS)
				{
					const double Angle = FP->GetAngleGyrophareDeg();
					if (E.M(TEXT("angle_prec")) >= 0.0)
					{
						E.M(TEXT("angle_total")) += FMath::FindDeltaAngleDegrees(E.M(TEXT("angle_prec")), Angle);
						E.M(TEXT("angle_fin_t")) = T;
					}
					else
					{
						E.M(TEXT("angle_debut_t")) = T;
					}
					E.M(TEXT("angle_prec")) = Angle;
					// chaque projecteur tourné comme les gyrophares (les pairs vers l'angle, les impairs à l'opposé)
					for (int32 Index = 0; Index < FP->NombreLumieres(); ++Index)
					{
						if (const USpotLightComponent* Lumiere = FP->GetLumiere(Index))
						{
							const double Vise = Angle + (Index % 2 == 0 ? 0.0 : 180.0);
							E.M(TEXT("ecart_lumiere")) = FMath::Max(E.M(TEXT("ecart_lumiere")), FMath::Abs(FMath::FindDeltaAngleDegrees(Lumiere->GetRelativeRotation().Yaw, Vise)));
						}
					}
				}
				// les halos : les passages allumé / éteint
				const double Halo = FP->HalosAllumes() ? 1.0 : 0.0;
				if (E.M(TEXT("halo_prec")) >= 0.0 && Halo != E.M(TEXT("halo_prec")))
				{
					E.Serie.Add(Halo > 0.0 ? T : -T);
				}
				E.M(TEXT("halo_prec")) = Halo;
				for (int32 Index = 0; Index < FP->NombreHalosPoses(); ++Index)
				{
					E.M(TEXT("halo_ecarts")) += FP->GetHalo(Index) && FP->GetHalo(Index)->IsVisible() != FP->HalosAllumes() ? 1.0 : 0.0;
				}
				// remarque [4.1] : le diamètre des halos allumés, d'après Data/Effets.csv et leur distance à la caméra
				double TailleEcart = 0.0;
				double Diametre = 0.0;
				double DistanceCamera = 0.0;
				if (E.MesurerHalos(TailleEcart, Diametre, DistanceCamera))
				{
					E.M(TEXT("halo_taille_ecart")) = FMath::Max(E.M(TEXT("halo_taille_ecart")), TailleEcart);
					E.M(TEXT("halo_taille_mesures")) += 1.0;
					E.M(TEXT("halo_diametre_proche")) = Diametre;
					E.M(TEXT("halo_distance_proche")) = DistanceCamera;
				}
				if (E.Depuis < PoliceRepos + HaloMesureS)
				{
					return false;
				}
				// durées complètes : allumé (d'un passage à allumé au suivant à éteint), éteint (l'inverse)
				double AllumeMin = 1.e9, AllumeMax = -1.0, EteintMin = 1.e9, EteintMax = -1.0;
				for (int32 K = 1; K < E.Serie.Num(); ++K)
				{
					const double Duree = FMath::Abs(E.Serie[K]) - FMath::Abs(E.Serie[K - 1]);
					if (E.Serie[K - 1] > 0.0)
					{
						AllumeMin = FMath::Min(AllumeMin, Duree);
						AllumeMax = FMath::Max(AllumeMax, Duree);
					}
					else
					{
						EteintMin = FMath::Min(EteintMin, Duree);
						EteintMax = FMath::Max(EteintMax, Duree);
					}
				}
				const double Vitesse = E.M(TEXT("angle_fin_t")) > E.M(TEXT("angle_debut_t")) ? E.M(TEXT("angle_total")) / (E.M(TEXT("angle_fin_t")) - E.M(TEXT("angle_debut_t"))) : 0.0;
				const double Image = 1.0 / 60.0;
				// les réglages des projecteurs
				int32 Conformes = 0;
				const FColor Couleur = HotPointEffetsCalcul::CouleurGyrophare(E.L).ToFColor(true);
				for (int32 Index = 0; Index < FP->NombreLumieres(); ++Index)
				{
					const USpotLightComponent* Lumiere = FP->GetLumiere(Index);
					const bool bConforme = Lumiere && Lumiere->IsVisible() && !Lumiere->CastShadows && !Lumiere->bAffectTranslucentLighting
						&& Lumiere->IndirectLightingIntensity == 0.f && Lumiere->VolumetricScatteringIntensity == 0.f
						&& FMath::IsNearlyEqual(Lumiere->MaxDrawDistance, E.L.lumiere_distance_max_cm) && FMath::IsNearlyEqual(Lumiere->Intensity, E.L.gyrophare_intensite)
						&& FMath::IsNearlyEqual(Lumiere->AttenuationRadius, E.L.gyrophare_portee_cm) && FMath::IsNearlyEqual(Lumiere->InnerConeAngle, E.L.gyrophare_cone_interieur_deg)
						&& FMath::IsNearlyEqual(Lumiere->OuterConeAngle, E.L.gyrophare_cone_exterieur_deg)
						&& FMath::Abs(Lumiere->LightColor.R - Couleur.R) <= 1 && FMath::Abs(Lumiere->LightColor.G - Couleur.G) <= 1 && FMath::Abs(Lumiere->LightColor.B - Couleur.B) <= 1;
					Conformes += bConforme ? 1 : 0;
				}
				E.Ecrire(FString::Printf(TEXT("gyrophares : %d projecteurs (%d conformes : sans ombre, portée %.0f cm, cônes %.0f° / %.0f°, intensité %.0f, couleur #%02X%02X%02X, coupés à %.0f m) ; %.1f °/s mesurés sur %.2f s (visé %.0f) ; projecteurs tournés à %.3f° près ; halos : %d posés, allumés %.3f à %.3f s (visé %.2f), éteints %.3f à %.3f s (visé %.2f), %d passages, %.0f écart(s) de visibilité"),
					FP->NombreLumieres(), Conformes, E.L.gyrophare_portee_cm, E.L.gyrophare_cone_interieur_deg, E.L.gyrophare_cone_exterieur_deg, E.L.gyrophare_intensite, Couleur.R, Couleur.G, Couleur.B,
					E.L.lumiere_distance_max_cm / 100.0, Vitesse, E.M(TEXT("angle_fin_t")) - E.M(TEXT("angle_debut_t")), E.L.gyrophare_vitesse_deg_s, E.M(TEXT("ecart_lumiere")), FP->NombreHalosPoses(),
					AllumeMin, AllumeMax, E.L.halo_allume_s, EteintMin, EteintMax, E.L.halo_eteint_s, E.Serie.Num(), E.M(TEXT("halo_ecarts"))));
				E.Verifier(FP->PoliceEnService() && FP->NombreLumieres() == 2 * UHotPointEffetsVoiture::NombreGyrophares && Conformes == FP->NombreLumieres(),
					TEXT("gyrophares : la police IA d'essai a ses 2 gyrophares (2 projecteurs chacun), sans ombre, réglés par Data/Effets.csv"));
				E.Verifier(FMath::Abs(Vitesse - E.L.gyrophare_vitesse_deg_s) <= GyroToleranceDegS, FString::Printf(TEXT("gyrophares : %.0f ± %.0f °/s"), E.L.gyrophare_vitesse_deg_s, GyroToleranceDegS));
				E.Verifier(E.M(TEXT("ecart_lumiere")) <= 0.01, TEXT("gyrophares : les projecteurs tournent avec eux, dos à dos"));
				E.Verifier(FP->NombreHalosPoses() == UHotPointEffetsVoiture::NombreHalos && E.M(TEXT("halo_ecarts")) == 0.0, TEXT("halos : posés, visibles exactement quand ils sont allumés"));
				E.Verifier(AllumeMax > 0.0 && FMath::Abs(AllumeMin - E.L.halo_allume_s) <= HaloToleranceImages * Image && FMath::Abs(AllumeMax - E.L.halo_allume_s) <= HaloToleranceImages * Image,
					FString::Printf(TEXT("halos : allumés %.2f s (à %.1f image près)"), E.L.halo_allume_s, HaloToleranceImages));
				E.Verifier(EteintMax > 0.0 && FMath::Abs(EteintMin - E.L.halo_eteint_s) <= HaloToleranceImages * Image && FMath::Abs(EteintMax - E.L.halo_eteint_s) <= HaloToleranceImages * Image,
					FString::Printf(TEXT("halos : éteints %.2f s (à %.1f image près)"), E.L.halo_eteint_s, HaloToleranceImages));
				E.Ecrire(FString::Printf(TEXT("halos (remarque [4.1]) : %.0f mesure(s) allumés ; à %.1f m de la caméra, diamètre %.3f cm (attendu %.3f : halo_quad_cm %.0f × taille %.2f à %.2f selon la distance, %.0f m pour la plus grande), écart au pire %.4f cm"),
					E.M(TEXT("halo_taille_mesures")), E.M(TEXT("halo_distance_proche")) / 100.0, E.M(TEXT("halo_diametre_proche")), DiametreHaloAttendu(E.M(TEXT("halo_distance_proche")), E.L),
					E.L.halo_quad_cm, E.L.halo_taille_min, E.L.halo_taille_max, E.L.halo_taille_max_distance_cm / 100.0, E.M(TEXT("halo_taille_ecart"))));
				E.Verifier(E.M(TEXT("halo_taille_mesures")) > 0.0 && E.M(TEXT("halo_taille_ecart")) <= HaloDiametreToleranceCm,
					FString::Printf(TEXT("halos : diamètre d'après Data/Effets.csv (halo_quad_cm, halo_taille_min, halo_taille_max, halo_taille_max_distance_cm) et la distance à la caméra, à %.2f cm près"), HaloDiametreToleranceCm));
				return true;
			} });

		// remarque [4.1] : la police plus loin, ses halos plus gros (la taille suit la distance à la caméra)
		Etapes.Add({ TEXT("halos au loin"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.PoserPoliceDevant(HaloLoinCm);
				E.M(TEXT("halo_loin_ecart")) = -1.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, true);
				double TailleEcart = 0.0;
				double Diametre = 0.0;
				double DistanceCamera = 0.0;
				const bool bMesure = E.Depuis >= PoliceRepos && E.MesurerHalos(TailleEcart, Diametre, DistanceCamera);
				if (!bMesure && E.Depuis < PoliceRepos + HaloLoinMaxS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("halos au loin (remarque [4.1]) : %s ; à %.1f m de la caméra, diamètre %.3f cm (attendu %.3f ; à %.1f m : %.3f cm), écart %.4f cm"),
					bMesure ? TEXT("allumés") : TEXT("JAMAIS ALLUMÉS"), DistanceCamera / 100.0, Diametre, DiametreHaloAttendu(DistanceCamera, E.L), E.M(TEXT("halo_distance_proche")) / 100.0,
					E.M(TEXT("halo_diametre_proche")), TailleEcart));
				E.Verifier(bMesure && TailleEcart <= HaloDiametreToleranceCm && Diametre > E.M(TEXT("halo_diametre_proche")),
					FString::Printf(TEXT("halos au loin : à %.0f m, diamètre d'après la distance à %.2f cm près, plus gros qu'à %.0f m"), HaloLoinCm / 100.0, HaloDiametreToleranceCm, PoliceProcheCm / 100.0));
				return true;
			} });

		// le flash à l'écran du joueur : 1,00 / 0,65 / 0,00 / 0,00 à 20 / 50 / 80 / 85 m ; la caméra ne bouge pas
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(FlashDistancesM)); ++Index)
		{
			const double DistanceM = FlashDistancesM[Index];
			const double Vise = FlashVises[Index];
			Etapes.Add({ FString::Printf(TEXT("flash %.0f m"), DistanceM),
				[DistanceM](FHotPointT02qEffetsEssai& E) { E.PoserPoliceDevant(DistanceM * 100.0); },
				[Index, DistanceM, Vise](FHotPointT02qEffetsEssai& E)
				{
					E.Commander(0.f, 0.f, 0.f, true);
					if (E.Depuis < FlashAttenteS)
					{
						return false;
					}
					const UHotPointEffetsVoiture* F = E.Fx();
					const UHotPointFlashPolice* Flash = UHotPointFlashPolice::Trouver(E.Ctrl());
					const double Distance = F ? F->GetDistancePoliceCm() : -1.0;
					const double Force = F ? F->GetForceFlash() : -1.0;
					bool bTeinte = false;
					bool bMatiereVue = false;
					const bool bCamera = FlashDansLaCamera(E.Ctrl(), &bTeinte, &bMatiereVue);
					const FVector Pov = E.PovLocal();
					const double Champ = E.Ctrl()->PlayerCameraManager->GetCameraCacheView().FOV;
					if (Index == 0)
					{
						E.PovFlash = Pov;
						E.ChampFlash = Champ;
					}
					E.Ecrire(FString::Printf(TEXT("flash %.0f m : police à %.2f m, force %.4f (visée %.2f ; calcul %.4f) ; modificateur : force %.4f, %s (%s) ; dans la caméra : %s ; caméra à %.3f cm et %.3f° de la vue de 20 m"),
						DistanceM, Distance / 100.0, Force, Vise, HotPointEffetsCalcul::ForceFlash(Distance, E.L), Flash ? Flash->GetForce() : -1.f,
						Flash && Flash->EstApplique() ? TEXT("appliqué") : TEXT("rien"), Flash && Flash->AvecMatiere() ? TEXT("M_FlashPolice") : TEXT("teinte de repli"),
						bCamera ? TEXT("oui") : TEXT("non"), FVector::Dist(Pov, E.PovFlash), FMath::Abs(Champ - E.ChampFlash)));
					E.Verifier(FMath::Abs(Distance / 100.0 - DistanceM) <= 0.5, FString::Printf(TEXT("flash %.0f m : la police est à %.0f m (± 0,5 m)"), DistanceM, DistanceM));
					E.Verifier(FMath::Abs(Force - Vise) <= FlashTolerance, FString::Printf(TEXT("flash %.0f m : force %.2f ± %.2f"), DistanceM, Vise, FlashTolerance));
					E.Verifier(Flash && FMath::IsNearlyEqual(static_cast<double>(Flash->GetForce()), Force, 1.e-4), FString::Printf(TEXT("flash %.0f m : le modificateur du joueur applique cette force"), DistanceM));
					if (Vise > 0.0)
					{
						E.Verifier(Flash && Flash->EstApplique() && bCamera, FString::Printf(TEXT("flash %.0f m : le flash est dans les mélanges de la caméra du joueur"), DistanceM));
						// point de vigilance 4 (relecture, tâche 6) : M_FlashPolice mélangée ; sans elle (HotPoint.T02q.SansAssets), la teinte de l'image
						const bool bAvecMatiere = E.Tr() && E.Tr()->GetMatiereFlash();
						E.Verifier(Flash && Flash->AvecMatiere() == bAvecMatiere && (bAvecMatiere ? bMatiereVue : (bTeinte && !bMatiereVue)),
							FString::Printf(TEXT("flash %.0f m : %s"), DistanceM, bAvecMatiere ? TEXT("M_FlashPolice mélangée au post-traitement") : TEXT("sans M_FlashPolice, la teinte de l'image (SceneColorTint), aucune matière")));
					}
					if (Index == 0)
					{
						// relecture, tâche 6 : le flash appliqué, la 20/20 garde ses chiffres de la fiche
						FString Mesures;
						const bool bVingt = HotPointT02qVues::EstLaVingtSurVingt(E.V(), E.Ctrl()->PlayerCameraManager->GetCameraCacheView(), Mesures);
						E.Verifier(bVingt,
							FString::Printf(TEXT("flash %.0f m : la 20/20 de la fiche, le flash appliqué (%s)"), DistanceM, *Mesures));
					}
					else if (DistanceM > FlashDistancesM[2])
					{
						E.Verifier(Flash && !Flash->EstApplique() && !bCamera, FString::Printf(TEXT("flash %.0f m : au-delà de %.0f m, aucun mélange"), DistanceM, E.L.flash_nul_m));
					}
					E.Verifier(FVector::Dist(Pov, E.PovFlash) <= PovToleranceCm && FMath::Abs(Champ - E.ChampFlash) <= PovToleranceDeg,
						FString::Printf(TEXT("flash %.0f m : la caméra n'a pas bougé (vue 20/20)"), DistanceM));
					return true;
				} });
		}

		// remarques [4.3] et [4.7] : le joueur au volant d'une voiture de police (son type changé), la police IA à 20 m : il n'est pas ébloui
		// par ses collègues, et sa voiture (conduite par un joueur) n'a ni gyrophare ni halo ; redevenue civile, le flash revient
		Etapes.Add({ TEXT("flash, conducteur de police"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.PoserPoliceDevant(FlashPoliceCm);
				E.V()->TypeVoiture = TEXT("POLICE");
				E.M(TEXT("phase")) = 0.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, true);
				const UHotPointEffetsVoiture* F = E.Fx();
				const UHotPointEffetsVoiture* FP = E.FxP();
				const UHotPointFlashPolice* Flash = UHotPointFlashPolice::Trouver(E.Ctrl());
				if (E.M(TEXT("phase")) == 0.0)
				{
					if (E.Depuis < FlashAttenteS)
					{
						return false;
					}
					int32 LumieresVues = 0;
					for (int32 Index = 0; F && Index < F->NombreLumieres(); ++Index)
					{
						LumieresVues += F->GetLumiere(Index) && F->GetLumiere(Index)->IsVisible() ? 1 : 0;
					}
					const bool bCamera = FlashDansLaCamera(E.Ctrl());
					E.Ecrire(FString::Printf(TEXT("flash, conducteur de police (remarques [4.3], [4.7]) : le joueur dans une voiture de police, la police IA à %.1f m : sa voiture : gyrophares %s, %d projecteur(s) posé(s), %d visible(s), %d halo(s) posé(s) ; flash : force %.4f, modificateur %s, dans la caméra : %s ; la police IA : gyrophares %s"),
						FVector::Dist(E.V()->GetActorLocation(), E.P()->GetActorLocation()) / 100.0, F && F->PoliceEnService() ? TEXT("EN SERVICE") : TEXT("aucun"), F ? F->NombreLumieres() : -1, LumieresVues, F ? F->NombreHalosPoses() : -1,
						F ? F->GetForceFlash() : -1.f, Flash && Flash->EstApplique() ? TEXT("APPLIQUÉ") : TEXT("rien"), bCamera ? TEXT("OUI") : TEXT("non"), FP && FP->PoliceEnService() ? TEXT("en service") : TEXT("ÉTEINTS")));
					E.Verifier(E.V()->EstPolice() && FP && FP->PoliceEnService(), TEXT("flash, conducteur de police : le joueur conduit une voiture de police, la police IA a ses gyrophares"));
					E.Verifier(F && !F->PoliceEnService() && F->NombreLumieres() == 0 && F->NombreHalosPoses() == 0,
						TEXT("flash, conducteur de police : une voiture de police conduite par un joueur n'a ni gyrophare ni halo (police IA d'essai seulement)"));
					E.Verifier(F && F->GetForceFlash() == 0.f && !(Flash && Flash->EstApplique()) && !bCamera, TEXT("flash, conducteur de police : un policier n'est pas ébloui par ses collègues"));
					// redevenue civile
					E.V()->TypeVoiture = TEXT("CIVILE_SPORT");
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("civile_t")) = E.Depuis;
					return false;
				}
				if (E.Depuis - E.M(TEXT("civile_t")) < FlashAttenteS)
				{
					return false;
				}
				const double Vise = HotPointEffetsCalcul::ForceFlash(F ? F->GetDistancePoliceCm() : -1.f, E.L);
				E.Ecrire(FString::Printf(TEXT("flash, conducteur de police : redevenue civile : force %.4f (calcul %.4f), modificateur %s"), F ? F->GetForceFlash() : -1.f, Vise,
					Flash && Flash->EstApplique() ? TEXT("appliqué") : TEXT("RIEN")));
				E.Verifier(F && !E.V()->EstPolice() && F->GetForceFlash() > 0.f && FMath::Abs(F->GetForceFlash() - Vise) <= FlashTolerance && Flash && Flash->EstApplique(),
					TEXT("flash, conducteur de police : redevenue civile, le joueur est de nouveau ébloui par la police IA"));
				return true;
			} });

		// le choc : les étincelles du multicast du serveur au point touché ; seuils et fenêtre (envoyés à la main au composant de la police)
		Etapes.Add({ TEXT("choc"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.PoserPoliceDevant(-5000.0);
				const double DemiLongueur = E.V()->GetDemiLongueurCm();
				E.V()->Teleporter(FTransform(FRotator::ZeroRotator, FVector(ChocMurX - ChocElanCm - DemiLongueur, ChocVoieY, Depart.Z)), ChocKmh / 0.036f);
				E.Chocs.Reset();
				const UHotPointEffetsVoiture* F = E.Fx();
				E.M(TEXT("chocs_avant")) = F ? F->GetChocsRecus() : 0;
				E.M(TEXT("grosses_avant")) = F ? F->GetGerbesGrosses() : 0;
				E.M(TEXT("posees_avant")) = F ? F->GetGerbesPosees() : 0;
				E.M(TEXT("phase")) = 0.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				UHotPointEffetsVoiture* F = E.Fx();
				UHotPointEffetsVoiture* FP = E.FxP();
				if (!F || !FP)
				{
					E.Verifier(false, TEXT("choc : les composants d'effets ont disparu"));
					return true;
				}
				if (E.M(TEXT("phase")) == 0.0)
				{
					E.Commander(E.Kmh() < ChocKmh ? 1.f : 0.f, 0.f, 0.f, false);
					if (E.Chocs.Num() == 0 || F->GetChocsRecus() <= E.M(TEXT("chocs_avant")))
					{
						if (E.Depuis > ChocDelaiS)
						{
							E.Verifier(false, FString::Printf(TEXT("choc : la voiture touche le mur en %.0f s (chocs du serveur : %d, reçus : %d)"), ChocDelaiS, E.Chocs.Num(), F->GetChocsRecus()));
							return true;
						}
						return false;
					}
					const float VitesseChoc = E.Chocs[0].Key;
					E.Ecrire(FString::Printf(TEXT("choc : le serveur diffuse un choc à %.1f km/h en (%.0f ; %.0f ; %.0f) ; le composant d'effets en reçoit %d ; gerbe %s en (%.0f ; %.0f ; %.0f) ; gerbes posées (Niagara) : %d"),
						VitesseChoc, E.Chocs[0].Value.X, E.Chocs[0].Value.Y, E.Chocs[0].Value.Z, F->GetChocsRecus() - static_cast<int32>(E.M(TEXT("chocs_avant"))),
						F->GetDerniereGerbe() == EHotPointEtincelles::Grosses ? TEXT("grosse") : (F->GetDerniereGerbe() == EHotPointEtincelles::Petites ? TEXT("petite") : TEXT("AUCUNE")),
						F->GetDernierChoc().X, F->GetDernierChoc().Y, F->GetDernierChoc().Z, F->GetGerbesPosees() - static_cast<int32>(E.M(TEXT("posees_avant")))));
					E.Verifier(VitesseChoc > E.L.etincelles_grosses_kmh, FString::Printf(TEXT("choc : le serveur mesure un choc de plus de %.0f km/h"), E.L.etincelles_grosses_kmh));
					E.Verifier(F->GetGerbesGrosses() > E.M(TEXT("grosses_avant")), TEXT("choc : le multicast du serveur fait une grosse gerbe d'étincelles"));
					E.Verifier(FMath::Abs(F->GetDernierChoc().X - ChocMurX) <= ChocPointToleranceCm, FString::Printf(TEXT("choc : les étincelles au point touché (face du mur à %.0f cm près)"), ChocPointToleranceCm));
					if (FApp::CanEverRender() && E.Tr() && E.Tr()->GetEtincelles())
					{
						E.Verifier(F->GetGerbesPosees() > E.M(TEXT("posees_avant")), TEXT("choc : la gerbe NS_Etincelles est posée"));
					}
					else if (E.Tr() && !E.Tr()->GetEtincelles())
					{
						// point de vigilance 4 : sans NS_Etincelles, la gerbe est décidée mais aucun Niagara n'est demandé (aucun plantage)
						E.Verifier(F->GetGerbesPosees() == E.M(TEXT("posees_avant")), TEXT("choc : sans NS_Etincelles, aucune gerbe Niagara posée, aucun plantage"));
					}
					// les seuils et la fenêtre, comme si le serveur envoyait ces chocs à la police
					E.M(TEXT("petites_p")) = FP->GetGerbesPetites();
					E.M(TEXT("grosses_p")) = FP->GetGerbesGrosses();
					FP->Choc(E.P()->GetActorLocation(), FVector::UpVector, ChocFaibleKmh);
					E.M(TEXT("faible_ok")) = FP->GetGerbesPetites() == E.M(TEXT("petites_p")) && FP->GetGerbesGrosses() == E.M(TEXT("grosses_p")) ? 1.0 : 0.0;
					FP->Choc(E.P()->GetActorLocation(), FVector::UpVector, ChocMoyenKmh);
					E.M(TEXT("moyen_ok")) = FP->GetGerbesPetites() == E.M(TEXT("petites_p")) + 1 && FP->GetDerniereGerbe() == EHotPointEtincelles::Petites ? 1.0 : 0.0;
					FP->Choc(E.P()->GetActorLocation(), FVector::UpVector, ChocFortKmh);
					E.M(TEXT("fenetre_ok")) = FP->GetGerbesGrosses() == E.M(TEXT("grosses_p")) ? 1.0 : 0.0;
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("t_seuils")) = E.Depuis;
					return false;
				}
				E.Freiner();
				if (E.M(TEXT("phase")) == 1.0)
				{
					if (E.Depuis - E.M(TEXT("t_seuils")) < ChocAttenteS)
					{
						return false;
					}
					FP->Choc(E.P()->GetActorLocation(), FVector::UpVector, ChocFortKmh);
					const bool bApres = FP->GetGerbesGrosses() == E.M(TEXT("grosses_p")) + 1 && FP->GetDerniereGerbe() == EHotPointEtincelles::Grosses;
					E.Ecrire(FString::Printf(TEXT("choc : à la main : %.0f km/h : %s ; %.0f km/h : %s ; %.0f km/h dans la fenêtre : %s ; %.0f km/h %.2f s après : %s"),
						ChocFaibleKmh, E.M(TEXT("faible_ok")) > 0.0 ? TEXT("rien") : TEXT("UNE GERBE"), ChocMoyenKmh, E.M(TEXT("moyen_ok")) > 0.0 ? TEXT("petite gerbe") : TEXT("PAS DE PETITE GERBE"),
						ChocFortKmh, E.M(TEXT("fenetre_ok")) > 0.0 ? TEXT("refusée") : TEXT("ACCEPTÉE"), ChocFortKmh, ChocAttenteS, bApres ? TEXT("grosse gerbe") : TEXT("PAS DE GROSSE GERBE")));
					E.Verifier(E.M(TEXT("faible_ok")) > 0.0, FString::Printf(TEXT("choc : sous %.0f km/h, pas d'étincelles"), E.L.etincelles_petites_kmh));
					E.Verifier(E.M(TEXT("moyen_ok")) > 0.0, FString::Printf(TEXT("choc : entre %.0f et %.0f km/h, une petite gerbe"), E.L.etincelles_petites_kmh, E.L.etincelles_grosses_kmh));
					E.Verifier(E.M(TEXT("fenetre_ok")) > 0.0, FString::Printf(TEXT("choc : au plus une gerbe par %.1f s"), E.L.etincelles_fenetre_s));
					E.Verifier(bApres, FString::Printf(TEXT("choc : au-delà de %.0f km/h, une grosse gerbe (fenêtre passée)"), E.L.etincelles_grosses_kmh));
					E.M(TEXT("phase")) = 2.0;
					E.M(TEXT("calme_depuis")) = -1.0;
					return false;
				}
				return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("choc"));
			} });

		// H : tous les effets à l'arrêt pendant une glissade avec turbo, la police devant ; puis remis en marche
		Etapes.Add({ TEXT("H"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.V()->Teleporter(FTransform(FRotator::ZeroRotator, Depart), 0.f);
				E.PoserPoliceDevant(-HPoliceDerriereCm);
				if (UHotPointTracesPneus* T = E.Tr())
				{
					T->DefinirEffetsEnService(false);
				}
				E.M(TEXT("ajoutes_avant")) = E.Tr() ? E.Tr()->GetMorceauxAjoutes() : 0;
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("allume")) = 0.0;
				E.M(TEXT("criss_max")) = 0.0;
				E.M(TEXT("turbo_vu")) = 0.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointEffetsVoiture* F = E.Fx();
				UHotPointEffetsVoiture* FP = E.FxP();
				const UHotPointTracesPneus* T = E.Tr();
				const UHotPointFlashPolice* Flash = UHotPointFlashPolice::Trouver(E.Ctrl());
				if (E.M(TEXT("phase")) == 0.0)
				{
					const bool bFini = E.Depuis > 0.5 && Glisser(E, 1.e9, true);
					E.M(TEXT("criss_max")) = FMath::Max(E.M(TEXT("criss_max")), E.V()->GetTableau().Crissement / 255.0);
					E.M(TEXT("turbo_vu")) += E.V()->GetTableau().bTurbo ? 1.0 : 0.0;
					// S17 (12/11) : la flamme du turbo fait partie du boost, elle reste quand H coupe les effets du pack (turbo_flamme_toujours)
					const bool bFlammeComptee = E.L.turbo_flamme_toujours <= 0.5f;
					// S17 (13/11) : la fumée et les traces du drift restent aussi (glisse_effets_toujours)
					const bool bGlisseComptee = E.L.glisse_effets_toujours <= 0.5f;
					bool bAllume = (bGlisseComptee && E.UneFumee()) || !F || (bFlammeComptee && (F->GetNiveauTurbo() > 0.f || F->FlammeEmise())) || F->GetForceFlash() > 0.f || (Flash && Flash->EstApplique());
					for (int32 Index = 0; FP && Index < FP->NombreLumieres(); ++Index)
					{
						bAllume |= FP->GetLumiere(Index) && FP->GetLumiere(Index)->IsVisible();
					}
					for (int32 Index = 0; FP && Index < FP->NombreHalosPoses(); ++Index)
					{
						bAllume |= FP->GetHalo(Index) && FP->GetHalo(Index)->IsVisible();
					}
					bAllume |= bGlisseComptee && T && T->GetMaillage() && T->GetMaillage()->IsVisible();
					bAllume |= FP && FP->PoliceEnService();
					// à partir de la 2e image (les composants d'effets ont vu H à leur mise à jour suivante)
					E.M(TEXT("allume")) += bAllume && E.Images >= HRetourImages ? 1.0 : 0.0;
					if (!bFini && E.Depuis < 0.5 + 2.0 * GlissadeMaxS)
					{
						return false;
					}
					// un choc pendant que les effets sont à l'arrêt : rien
					const int32 Petites = FP ? FP->GetGerbesPetites() : 0;
					const int32 Grosses = FP ? FP->GetGerbesGrosses() : 0;
					if (FP)
					{
						FP->Choc(E.P()->GetActorLocation(), FVector::UpVector, ChocFortKmh);
					}
					const bool bSansGerbe = FP && FP->GetGerbesPetites() == Petites && FP->GetGerbesGrosses() == Grosses;
					const int32 Ajoutes = (T ? T->GetMorceauxAjoutes() : 0) - static_cast<int32>(E.M(TEXT("ajoutes_avant")));
					E.Ecrire(FString::Printf(TEXT("H : effets à l'arrêt pendant une glissade avec turbo (crissement au plus %.2f, turbo vu %.0f image(s)) : %.0f image(s) avec un effet visible ; %d morceau(x) de trace ajouté(s) ; choc : %s"),
						E.M(TEXT("criss_max")), E.M(TEXT("turbo_vu")), E.M(TEXT("allume")), Ajoutes, bSansGerbe ? TEXT("aucune gerbe") : TEXT("UNE GERBE")));
					E.Verifier(E.M(TEXT("criss_max")) > E.L.fumee_seuil && E.M(TEXT("turbo_vu")) > 0.0, TEXT("H : la voiture glisse et le turbo pousse (de quoi faire des effets)"));
					E.Verifier(E.M(TEXT("allume")) == 0.0, TEXT("H : à l'arrêt, ni fumée, ni flamme, ni gyrophare, ni halo, ni flash, traces cachées"));
					E.Verifier(Ajoutes == 0 || E.L.glisse_effets_toujours > 0.5f, TEXT("H : à l'arrêt, aucune trace posée (sauf glisse_effets_toujours)"));
					E.Verifier(bSansGerbe, TEXT("H : à l'arrêt, aucune étincelle"));
					if (UHotPointTracesPneus* Monde = E.Tr())
					{
						Monde->DefinirEffetsEnService(true);
					}
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("image_remise")) = E.Images;
					return false;
				}
				E.Freiner();
				if (E.Images < static_cast<int32>(E.M(TEXT("image_remise"))) + HRetourImages)
				{
					return false;
				}
				bool bLumieres = FP && FP->PoliceEnService() && FP->NombreLumieres() > 0;
				for (int32 Index = 0; FP && Index < FP->NombreLumieres(); ++Index)
				{
					bLumieres &= FP->GetLumiere(Index) && FP->GetLumiere(Index)->IsVisible();
				}
				const bool bTraces = !T || !T->GetMaillage() || T->GetMaillage()->IsVisible();
				E.Ecrire(FString::Printf(TEXT("H : remis en marche : gyrophares %s, traces %s, %d image(s) après"), bLumieres ? TEXT("revus") : TEXT("PAS REVUS"), bTraces ? TEXT("revues") : TEXT("CACHÉES"), HRetourImages));
				E.Verifier(bLumieres && bTraces, FString::Printf(TEXT("H : remis en marche, gyrophares et traces revus en %d images"), HRetourImages));
				return true;
			} });

		// le bilan : rien de recréé (point de vigilance 6), le tampon borné, le coût
		Etapes.Add({ TEXT("bilan"), nullptr, [](FHotPointT02qEffetsEssai& E)
		{
			const UHotPointEffetsVoiture* F = E.Fx();
			const UHotPointEffetsVoiture* FP = E.FxP();
			const UHotPointTracesPneus* T = E.Tr();
			E.Ecrire(FString::Printf(TEXT("bilan : composants Niagara gardés : %d puis %d (joueur), %d puis %d (police) ; tampon %d / %d morceaux (%d ajoutés en tout) ; %d section(s) renvoyée(s) ; coût des effets (2 voitures, depuis « préparés ») : %.4f ms par image en moyenne, %.4f ms au 99e centile, %.4f ms au plus, sur %d images ; mises en place faites une fois (à part) : %.2f ms, dont le chargement des assets %.2f ms"),
				static_cast<int32>(E.M(TEXT("composants"))), F ? F->GetComposantsCrees() : -1, static_cast<int32>(E.M(TEXT("composants_police"))), FP ? FP->GetComposantsCrees() : -1,
				T ? T->GetTampon().Num() : -1, T ? T->GetTampon().Capacite() : -1, T ? T->GetMorceauxAjoutes() : -1, T ? T->GetSectionsRenvoyees() : -1, T ? T->GetCoutMoyenMs() : -1.0,
				T ? T->GetCoutCentileMs(CoutCentile) : -1.0, T ? T->GetCoutMaxMs() : -1.0, T ? T->GetImagesMesurees() : -1, T ? T->GetCoutPreparationMs() : -1.0, T ? T->GetCoutChargementMs() : -1.0));
			E.Verifier(F && FP && F->GetComposantsCrees() == E.M(TEXT("composants")) && FP->GetComposantsCrees() == E.M(TEXT("composants_police")),
				TEXT("bilan : les composants Niagara gardés ne sont jamais recréés"));
			// point de vigilance 6 [4.6] : les comptes logiques (avec ou sans rendu) : demandes au moteur, projecteurs et halos posés une fois
			E.Ecrire(FString::Printf(TEXT("bilan (remarque [4.6]) : composants Niagara demandés %d puis %d (joueur), %d puis %d (police) ; projecteurs de la police %d puis %d, halos %d puis %d ; voiture du joueur : %d projecteur(s), %d halo(s)"),
				static_cast<int32>(E.M(TEXT("demandes"))), F ? F->GetComposantsDemandes() : -1, static_cast<int32>(E.M(TEXT("demandes_police"))), FP ? FP->GetComposantsDemandes() : -1,
				static_cast<int32>(E.M(TEXT("lumieres_police"))), FP ? FP->NombreLumieres() : -1, static_cast<int32>(E.M(TEXT("halos_police"))), FP ? FP->NombreHalosPoses() : -1,
				F ? F->NombreLumieres() : -1, F ? F->NombreHalosPoses() : -1));
			E.Verifier(F && FP && F->GetComposantsDemandes() == E.M(TEXT("demandes")) && FP->GetComposantsDemandes() == E.M(TEXT("demandes_police"))
				&& FP->NombreLumieres() == E.M(TEXT("lumieres_police")) && FP->NombreHalosPoses() == E.M(TEXT("halos_police")) && F->NombreLumieres() == 0 && F->NombreHalosPoses() == 0,
				TEXT("bilan : rien de recréé (composants Niagara demandés, projecteurs et halos posés une fois ; aucun sur la voiture du joueur)"));
			E.Verifier(T && T->GetTampon().Num() <= T->GetTampon().Capacite() && T->GetTampon().Capacite() == E.L.trace_morceaux,
				FString::Printf(TEXT("bilan : le tampon des traces reste à %d morceaux au plus"), E.L.trace_morceaux));
			E.Verifier(T && T->GetImagesMesurees() > 0 && T->GetCoutMoyenMs() < CoutMaxMs, FString::Printf(TEXT("bilan : les effets coûtent moins de %.0f ms par image en moyenne"), CoutMaxMs));
			// relecture, tâche 6 : image par image depuis « préparés » (le chargement des assets et les mises en place faites une fois sont hors
			// des images de jeu) : au 99e centile ; sans rendu (Niagara ne se met jamais en marche), aussi la plus chère. Avec rendu, une image
			// isolée a coûté 3,3 ms (le 99e centile : 0,13 ms) : la plus chère est notée ; question au QG (la fiche dit « 1 ms par image » :
			// en moyenne ou à chaque image ?)
			E.Verifier(T && T->GetImagesMesurees() > 0 && T->GetCoutCentileMs(CoutCentile) < CoutMaxMs,
				FString::Printf(TEXT("bilan : les effets coûtent moins de %.0f ms par image au 99e centile depuis « préparés » (%.4f ms ; au plus %.4f ms)"), CoutMaxMs,
					T ? T->GetCoutCentileMs(CoutCentile) : -1.0, T ? T->GetCoutMaxMs() : -1.0));
			if (!FApp::CanEverRender())
			{
				E.Verifier(T && T->GetImagesMesurees() > 0 && T->GetCoutMaxMs() < CoutMaxMs,
					FString::Printf(TEXT("bilan : sans rendu, les effets coûtent moins de %.0f ms à chaque image depuis « préparés » (%.4f ms au plus : le chargement des assets n'y est plus)"), CoutMaxMs,
						T ? T->GetCoutMaxMs() : -1.0));
			}
			return true;
		} });

		// point [2.4], après le bilan (la conduite change) : conduite du pack, sur la machine qui fait le pas complet du plugin (ici le jeu
		// seul, qui a l'autorité) : la rotation donnée à la fumée est celle de la roue du plugin ; gaz à fond jusqu'à PackKmh, puis frein à
		// main (la roue du plugin peut alors tourner bien moins vite qu'une roue qui roule : écart noté)
		Etapes.Add({ TEXT("rotation, conduite du pack"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.V()->Teleporter(FTransform(FRotator::ZeroRotator, Depart), 0.f);
				E.V()->DefinirModeConduite(EHotPointModeConduite::Pack);
				E.M(TEXT("pack_phase")) = 0.0;
				E.M(TEXT("pack_debut")) = 0.0;
				E.M(TEXT("pack_mesures")) = 0.0;
				E.M(TEXT("pack_hors")) = 0.0;
				E.M(TEXT("pack_ecart")) = 0.0;
				E.M(TEXT("pack_rotation_max")) = 0.0;
				E.M(TEXT("pack_patinage_max")) = 0.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				using namespace HotPointT02qRotation;
				const UHotPointEffetsVoiture* F = E.Fx();
				const UDVKVehicleComponent* Plugin = E.V()->GetConduite();
				const UDVKVehicleDataAsset* Donnees = Plugin ? Plugin->VehicleData.Get() : nullptr;
				if (E.Depuis < PackPoseS)
				{
					E.Commander(0.f, 0.f, 0.f, false);
					return false;
				}
				if (E.M(TEXT("pack_phase")) == 0.0)
				{
					E.Commander(1.f, 0.f, 0.f, false);
					if (E.Kmh() >= PackKmh || E.Depuis >= PackPoseS + PackElanMaxS)
					{
						E.M(TEXT("pack_phase")) = 1.0;
						E.M(TEXT("pack_debut")) = E.Depuis;
					}
				}
				else
				{
					E.Commander(0.f, 0.f, 0.f, true);
				}
				for (int32 Roue = 0; F && Donnees && Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
				{
					// la roue du plugin à la mesure d'avant : le composant a lu la roue à l'image de la voiture, avant le pas de physique qui a
					// suivi ; l'essai lit après lui (au frein à main, la roue qui se bloque perd plusieurs rad/s en un pas)
					const FDVKWheelState Etat = Plugin->GetWheelState(Roue);
					const FString CleAvant = FString::Printf(TEXT("pack_avant_%d"), Roue);
					const double Avant = E.M(*CleAvant);
					E.M(*CleAvant) = Etat.AngularVelocity;
					if (!Etat.bGrounded || E.Kmh() <= VitesseMinKmh)
					{
						continue;
					}
					const double Ecart = FMath::Min(FMath::Abs(F->GetRotationRoue(Roue) - Etat.AngularVelocity), FMath::Abs(F->GetRotationRoue(Roue) - Avant));
					E.M(TEXT("pack_ecart")) = FMath::Max(E.M(TEXT("pack_ecart")), Ecart);
					E.M(TEXT("pack_hors")) += Ecart > FMath::Max(ToleranceRadS, TolerancePart * FMath::Abs(Etat.AngularVelocity)) ? 1.0 : 0.0;
					E.M(TEXT("pack_mesures")) += 1.0;
					E.M(TEXT("pack_rotation_max")) = FMath::Max(E.M(TEXT("pack_rotation_max")), static_cast<double>(FMath::Abs(F->GetRotationRoue(Roue))));
					// l'écart entre la roue du plugin et une roue qui roule (de son rayon) : ce qui distingue les deux
					FVector Point, Normale;
					const double Rayon = Donnees->GetWheel(Roue).RadiusCm;
					if (Rayon > 0.0 && E.V()->GetContactRoue(Roue, Point, Normale))
					{
						const double Roulee = FVector::DotProduct(E.V()->GetCorps()->GetPhysicsLinearVelocityAtPoint(Point + Normale * Rayon), E.V()->GetActorForwardVector()) / Rayon;
						E.M(TEXT("pack_patinage_max")) = FMath::Max(E.M(TEXT("pack_patinage_max")), FMath::Abs(Etat.AngularVelocity - Roulee));
					}
				}
				if (E.M(TEXT("pack_phase")) == 0.0 || E.Depuis - E.M(TEXT("pack_debut")) < PackFreinMainS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("rotation, conduite du pack (point [2.4]) : conduite %s, %.0f km/h à la fin ; rotation donnée à la fumée à %.3f rad/s au pire de la roue du plugin (lue à l'image ou à la précédente ; %.0f hors tolérance sur %.0f mesures), au plus %.1f rad/s ; la roue du plugin s'écarte d'une roue qui roule de %.1f rad/s au plus"),
					E.V()->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("NEUVE"), E.Kmh(), E.M(TEXT("pack_ecart")), E.M(TEXT("pack_hors")), E.M(TEXT("pack_mesures")),
					E.M(TEXT("pack_rotation_max")), E.M(TEXT("pack_patinage_max"))));
				E.Verifier(E.V()->GetModeConduite() == EHotPointModeConduite::Pack && Donnees, TEXT("rotation, conduite du pack : la voiture roule avec le plugin"));
				E.Verifier(E.M(TEXT("pack_mesures")) > 0.0 && E.M(TEXT("pack_hors")) == 0.0 && E.M(TEXT("pack_rotation_max")) >= PackRotationMinRadS,
					FString::Printf(TEXT("rotation, conduite du pack : la rotation donnée à la fumée = celle de la roue du plugin (à %.0f rad/s ou %.0f %% près), plus de %.0f rad/s"),
						ToleranceRadS, TolerancePart * 100.0, PackRotationMinRadS));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt, conduite du pack"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt, conduite du pack")); } });

		// remarque [4.4] : conduite du pack, la règle de Tableau.bTurbo (celle de la nitro du plugin) : gaz et nitro : le turbo pousse, l'effet
		// monte au plein en turbo_montee_s ; nitro et gaz à 0,05 : le turbo pousse tant que la réserve est d'au moins 10 % (règle du
		// PluginPackage du 01/11, T02s ; avant : rien sous 0,1 de pédale) ; gaz sans nitro : rien
		Etapes.Add({ TEXT("turbo, conduite du pack"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("tp_vrai")) = -1.0;
				E.M(TEXT("tp_plein")) = -1.0;
				E.M(TEXT("tp_nitro")) = E.V()->GetTableau().Nitro;
				E.M(TEXT("tp_b_image")) = -1.0;
				E.M(TEXT("tp_c_image")) = -1.0;
				E.M(TEXT("tp_vrai_petite")) = 0.0;
				E.M(TEXT("tp_ecart_petite")) = 0.0;
				E.M(TEXT("tp_images_petite")) = 0.0;
				E.M(TEXT("tp_vrai_lache")) = 0.0;
				E.M(TEXT("tp_images_lache")) = 0.0;
				E.M(TEXT("tp_pedale_petite")) = -1.0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UHotPointEffetsVoiture* F = E.Fx();
				const bool bTurbo = E.V()->GetTableau().bTurbo;
				const double Niveau = F ? F->GetNiveauTurbo() : 0.0;
				if (E.Depuis < PackTurboS)
				{
					E.Commander(1.f, 0.f, 0.f, false, true);
					if (bTurbo && E.M(TEXT("tp_vrai")) < 0.0)
					{
						E.M(TEXT("tp_vrai")) = E.Depuis;
					}
					if (Niveau >= TurboPlein && E.M(TEXT("tp_plein")) < 0.0)
					{
						E.M(TEXT("tp_plein")) = E.Depuis;
					}
					return false;
				}
				if (E.Depuis < PackTurboS + PackPetiteS)
				{
					E.Commander(PackPedalePetite, 0.f, 0.f, false, true);
					if (E.M(TEXT("tp_b_image")) < 0.0)
					{
						E.M(TEXT("tp_b_image")) = E.Images;
					}
					else if (E.Images >= E.M(TEXT("tp_b_image")) + 2)
					{
						// T02s : bTurbo et la réserve (Tableau.Nitro, en %) sont calculés ensemble par le serveur ; à 10 % tout juste,
						// l'arrondi ne dit pas de quel côté du seuil est la réserve : image laissée de côté
						const uint8 Reserve = E.V()->GetTableau().Nitro;
						if (Reserve != 10)
						{
							E.M(TEXT("tp_vrai_petite")) += bTurbo ? 1.0 : 0.0;
							E.M(TEXT("tp_ecart_petite")) += (bTurbo != (Reserve > 10)) ? 1.0 : 0.0;
							E.M(TEXT("tp_images_petite")) += 1.0;
						}
						E.M(TEXT("tp_pedale_petite")) = E.V()->GetTableau().Charge / 255.0;
					}
					return false;
				}
				if (E.Depuis < PackTurboS + PackPetiteS + PackLacheS)
				{
					E.Commander(1.f, 0.f, 0.f, false, false);
					if (E.M(TEXT("tp_c_image")) < 0.0)
					{
						E.M(TEXT("tp_c_image")) = E.Images;
					}
					else if (E.Images >= E.M(TEXT("tp_c_image")) + 2)
					{
						E.M(TEXT("tp_vrai_lache")) += bTurbo ? 1.0 : 0.0;
						E.M(TEXT("tp_images_lache")) += 1.0;
					}
					return false;
				}
				const double Image = 1.0 / 60.0;
				const double Montee = E.M(TEXT("tp_plein")) - E.M(TEXT("tp_vrai"));
				E.Ecrire(FString::Printf(TEXT("turbo, conduite du pack (remarque [4.4]) : conduite %s, nitro %.0f %% au départ ; gaz et nitro : Tableau.bTurbo vrai %.3f s après, effet plein %.3f s après (turbo_montee_s %.2f) ; nitro et gaz à %.2f (charge lue %.2f ; règle du PluginPackage : pédale au-dessus de 0, réserve d'au moins 10 %%) : bTurbo vrai %.0f image(s) sur %.0f, %.0f écart(s) à la règle ; gaz sans nitro : bTurbo vrai %.0f image(s) sur %.0f ; %.0f km/h à la fin"),
					E.V()->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("NEUVE"), E.M(TEXT("tp_nitro")), E.M(TEXT("tp_vrai")), Montee, E.L.turbo_montee_s, PackPedalePetite,
					E.M(TEXT("tp_pedale_petite")), E.M(TEXT("tp_vrai_petite")), E.M(TEXT("tp_images_petite")), E.M(TEXT("tp_ecart_petite")), E.M(TEXT("tp_vrai_lache")), E.M(TEXT("tp_images_lache")), E.Kmh()));
				E.Verifier(E.V()->GetModeConduite() == EHotPointModeConduite::Pack && E.M(TEXT("tp_nitro")) > 0.0, TEXT("turbo, conduite du pack : la voiture roule avec le plugin, de la nitro en réserve"));
				E.Verifier(E.M(TEXT("tp_vrai")) >= 0.0 && E.M(TEXT("tp_plein")) >= 0.0 && FMath::Abs(Montee - E.L.turbo_montee_s) <= ImagesTolerance * Image,
					FString::Printf(TEXT("turbo, conduite du pack : gaz et nitro, Tableau.bTurbo vrai et l'effet plein en %.2f s (à %d images près)"), E.L.turbo_montee_s, ImagesTolerance));
				E.Verifier(E.M(TEXT("tp_images_petite")) > 0.0 && E.M(TEXT("tp_ecart_petite")) == 0.0,
					TEXT("turbo, conduite du pack : nitro et gaz à 0,05 : Tableau.bTurbo suit la règle de la nitro du PluginPackage (touche, réserve d'au moins 10 %, pédale au-dessus de 0)"));
				E.Verifier(E.M(TEXT("tp_images_lache")) > 0.0 && E.M(TEXT("tp_vrai_lache")) == 0.0, TEXT("turbo, conduite du pack : gaz sans la touche de nitro : pas de turbo"));
				return true;
			} });

		Etapes.Add({ TEXT("arrêt après turbo, conduite du pack"), [](FHotPointT02qEffetsEssai& E) { E.M(TEXT("calme_depuis")) = -1.0; },
			[](FHotPointT02qEffetsEssai& E) { E.Freiner(); return E.Arretee(ArretTenuS, ArretDelaiS, TEXT("arrêt après turbo, conduite du pack")); } });

		// remarque [4.4] : conduite du pack, glissade : GetContactRoue (roue posée du plugin, rayon de sa roue) : vrai exactement quand la roue
		// du plugin est posée, le point au bas de la roue à l'écran, sur le sol ; des traces posées, d'un pas chacune
		Etapes.Add({ TEXT("glissade, conduite du pack"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("glisse_phase")) = 0.0;
				E.M(TEXT("pk_contacts")) = 0.0;
				E.M(TEXT("pk_desaccords")) = 0.0;
				E.M(TEXT("pk_ecart_point")) = 0.0;
				E.M(TEXT("pk_ecart_sol")) = 0.0;
				E.M(TEXT("pk_criss_max")) = 0.0;
				E.M(TEXT("pk_morceaux_avant")) = E.Fx() ? E.Fx()->GetMorceauxPoses() : 0;
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				const UDVKVehicleComponent* Plugin = E.V()->GetConduite();
				const UDVKVehicleDataAsset* Donnees = Plugin ? Plugin->VehicleData.Get() : nullptr;
				const bool bFini = Glisser(E, 1.e9);
				E.M(TEXT("pk_criss_max")) = FMath::Max(E.M(TEXT("pk_criss_max")), E.V()->GetTableau().Crissement / 255.0);
				for (int32 Roue = 0; Plugin && Donnees && Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
				{
					FVector Point = FVector::ZeroVector;
					FVector Normale = FVector::ZeroVector;
					const bool bContact = E.V()->GetContactRoue(Roue, Point, Normale);
					E.M(TEXT("pk_desaccords")) += bContact != Plugin->GetWheelState(Roue).bGrounded ? 1.0 : 0.0;
					if (const UStaticMeshComponent* RoueVue = RoueEcran(E.V(), Roue))
					{
						const FVector Attendu = RoueVue->GetComponentLocation() - E.V()->GetActorUpVector() * Donnees->GetWheel(Roue).RadiusCm;
						E.M(TEXT("pk_ecart_point")) = FMath::Max(E.M(TEXT("pk_ecart_point")), FVector::Dist(Point, Attendu));
					}
					if (bContact)
					{
						E.M(TEXT("pk_contacts")) += 1.0;
						E.M(TEXT("pk_ecart_sol")) = FMath::Max(E.M(TEXT("pk_ecart_sol")), FMath::Abs(Point.Z));
					}
				}
				if (!bFini)
				{
					return false;
				}
				double PirePas = 0.0;
				double PireSol = 0.0;
				E.MesurerTampon(PirePas, PireSol);
				const int32 Poses = (E.Fx() ? E.Fx()->GetMorceauxPoses() : 0) - static_cast<int32>(E.M(TEXT("pk_morceaux_avant")));
				E.Ecrire(FString::Printf(TEXT("glissade, conduite du pack (remarque [4.4]) : conduite %s, crissement au plus %.2f ; GetContactRoue : %.0f contact(s), %.0f désaccord(s) avec la roue posée du plugin, point à %.4f cm au pire du bas de la roue à l'écran (rayon du plugin), à %.2f cm au pire du sol ; %d morceau(x) de trace posé(s), morceaux à %.3f cm de trace_pas_cm au pire, début à %.2f cm du sol"),
					E.V()->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("du pack") : TEXT("NEUVE"), E.M(TEXT("pk_criss_max")), E.M(TEXT("pk_contacts")), E.M(TEXT("pk_desaccords")),
					E.M(TEXT("pk_ecart_point")), E.M(TEXT("pk_ecart_sol")), Poses, PirePas, PireSol));
				E.Verifier(E.V()->GetModeConduite() == EHotPointModeConduite::Pack && Donnees, TEXT("glissade, conduite du pack : la voiture roule avec le plugin"));
				E.Verifier(E.M(TEXT("pk_contacts")) > 0.0 && E.M(TEXT("pk_desaccords")) == 0.0, TEXT("glissade, conduite du pack : GetContactRoue vrai exactement quand la roue du plugin est posée"));
				E.Verifier(E.M(TEXT("pk_ecart_point")) <= PackPointToleranceCm && E.M(TEXT("pk_ecart_sol")) <= TraceSolMaxCm,
					FString::Printf(TEXT("glissade, conduite du pack : le point de contact au bas de la roue à l'écran (rayon de la roue du plugin), sur le sol (%.0f cm au plus)"), TraceSolMaxCm));
				E.Verifier(Poses > 0 && PirePas <= PasToleranceCm && PireSol <= TraceSolMaxCm,
					FString::Printf(TEXT("glissade, conduite du pack : des traces posées, un morceau tous les %.1f ± %.0f cm, au sol"), E.L.trace_pas_cm, PasToleranceCm));
				return true;
			} });

		// remarque [4.3] (la dernière étape : elle coupe l'outil d'essai) : sans l'outil d'essai, le modificateur du flash n'est jamais posé (rien
		// dans le jeu livré), même près de la police ; ni gyrophare
		Etapes.Add({ TEXT("outil coupé"),
			[](FHotPointT02qEffetsEssai& E)
			{
				E.M(TEXT("outil_flash_avant")) = UHotPointFlashPolice::Trouver(E.Ctrl()) != nullptr ? 1.0 : 0.0;
				UHotPointTourEssai::ForcerPourEssai(false);
				if (UHotPointFlashPolice* Flash = UHotPointFlashPolice::Trouver(E.Ctrl()))
				{
					E.Ctrl()->PlayerCameraManager->RemoveCameraModifier(Flash);
				}
				E.PoserPoliceDevant(FlashPoliceCm);
			},
			[](FHotPointT02qEffetsEssai& E)
			{
				E.Freiner();
				if (E.Images < OutilImages)
				{
					return false;
				}
				const UHotPointEffetsVoiture* F = E.Fx();
				const UHotPointEffetsVoiture* FP = E.FxP();
				const bool bModificateur = UHotPointFlashPolice::Trouver(E.Ctrl()) != nullptr;
				E.Ecrire(FString::Printf(TEXT("outil coupé (remarque [4.3]) : modificateur du flash %s avant, retiré ; %d images après, sans l'outil d'essai : modificateur %s, force du flash %.4f, gyrophares de la police %s"),
					E.M(TEXT("outil_flash_avant")) > 0.0 ? TEXT("posé") : TEXT("ABSENT"), OutilImages, bModificateur ? TEXT("REPOSÉ") : TEXT("absent"), F ? F->GetForceFlash() : -1.f,
					FP && FP->PoliceEnService() ? TEXT("EN SERVICE") : TEXT("éteints")));
				E.Verifier(E.M(TEXT("outil_flash_avant")) > 0.0 && !bModificateur, TEXT("outil coupé : sans l'outil d'essai, le modificateur du flash n'est pas posé (rien dans le jeu livré)"));
				E.Verifier(F && F->GetForceFlash() == 0.f && FP && !FP->PoliceEnService(), TEXT("outil coupé : ni flash ni gyrophare sans l'outil d'essai"));
				UHotPointTourEssai::ForcerPourEssai(true);
				return true;
			} });

		// HotPoint.T02q.SansAssets (point de vigilance 4, relecture tâche 6) : les assets comptés comme absents, une partie courte des étapes
		// (leurs vérifications suivent les assets du monde : replis, aucun Niagara, aucun plantage)
		if (bSansAssets)
		{
			static const TCHAR* const Gardees[] = { TEXT("monter"), TEXT("préparés"), TEXT("arrêt"), TEXT("glissade"), TEXT("flash 20 m"), TEXT("choc"), TEXT("bilan") };
			Etapes.RemoveAll([](const FHotPointT02qEffetsEtape& Etape)
			{
				for (const TCHAR* Nom : Gardees)
				{
					if (Etape.Nom == Nom)
					{
						return false;
					}
				}
				return true;
			});
		}
	}
}

/** Le déroulé de l'essai des effets : les deux voitures posées, le joueur à pied, puis les étapes l'une après l'autre */
class FHotPointT02qEffetsCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02qEffetsCommande(FAutomationTestBase* InTest, bool bInSansAssets) : bSansAssets(bInSansAssets)
	{
		Essai.Test = InTest;
	}

	virtual bool Update() override
	{
		using namespace HotPointT02qEffets;
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			return Attendre(TEXT("aucune partie lancée"));
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		if (!bPret)
		{
			APlayerController* Controleur = Monde->GetFirstPlayerController();
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
			if (!Perso || ++ImagesAttente < 30)
			{
				return Attendre(TEXT("le joueur n'est pas apparu à pied"));
			}
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			Essai.Voiture = PoserVoiture(Monde, Depart, TEXT("CIVILE_SPORT"));
			Essai.Police = PoserVoiture(Monde, PoliceAuLoin, TEXT("POLICE"));
			if (!Essai.V() || !Essai.P())
			{
				Essai.Test->AddError(TEXT("effets : voitures non posées"));
				return true;
			}
			// la police conduite par le pilote automatique de l'essai (comme UHotPointPoursuiteEssai::PoserIA), arrêtée, frein à main : une
			// police IA d'essai (remarque [4.7])
			FHotPointEntreesVoiture Arret;
			Arret.bFreinMain = true;
			Essai.P()->DefinirEntrees(Arret);
			// les chocs que le serveur diffuse pour la voiture du joueur (OnChoc)
			FHotPointT02qEffetsEssai* Partage = &Essai;
			Essai.AbonnementChoc = Essai.V()->OnChoc.AddLambda([Partage](AHotPointVoiture*, AActor*, float VitesseKmh, FVector Point, FVector)
			{
				Partage->Chocs.Add(TPair<float, FVector>(VitesseKmh, Point));
			});
			bPret = true;
			Construire(Etapes, bSansAssets);
		}
		if (Index >= Etapes.Num())
		{
			Finir();
			return true;
		}
		FHotPointT02qEffetsEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			Essai.Images = 0;
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}
		else
		{
			++Essai.Images;
		}
		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > EtapeMaxS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("effets : étape « %s » trop longue (> %.0f s)"), *Etape.Nom, EtapeMaxS));
			Finir();
			return true;
		}
		if (!Essai.V() || !Essai.P() || !Essai.Ctrl() || !Essai.Ctrl()->PlayerCameraManager)
		{
			Essai.Test->AddError(FString::Printf(TEXT("effets : une voiture ou le joueur a disparu pendant l'étape « %s »"), *Etape.Nom));
			Finir();
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Essai))
		{
			++Index;
			bDebute = false;
		}
		return false;
	}

private:
	bool Attendre(const TCHAR* Quoi)
	{
		if (FPlatformTime::Seconds() - DebutReel > HotPointT02qEffets::PreteDelaiS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("effets : %s (après %.0f s)"), Quoi, HotPointT02qEffets::PreteDelaiS));
			return true;
		}
		return false;
	}

	void Finir()
	{
		const FString Dossier = HotPointT02qVues::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Essai.Bilan, *(Dossier / (bSansAssets ? TEXT("sans_assets.txt") : TEXT("effets.txt"))), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		if (UHotPointTracesPneus* T = Essai.Tr())
		{
			T->DefinirEffetsEnService(true);
		}
		if (AHotPointVoiture* Car = Essai.V())
		{
			Car->OnChoc.Remove(Essai.AbonnementChoc);
		}
		if (AHotPointVoiture* Pol = Essai.P())
		{
			Pol->Destroy();
		}
		if (APlayerController* C = Essai.Ctrl())
		{
			C->UnPossess();
		}
	}

	FHotPointT02qEffetsEssai Essai;
	TArray<FHotPointT02qEffetsEtape> Etapes;
	/** HotPoint.T02q.SansAssets : les assets comptés comme absents, une partie courte des étapes */
	bool bSansAssets = false;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPret = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qEffetsTest, "HotPoint.T02q.Effets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/** Lance l'essai des effets seul (bSansAssets : les assets comptés comme absents, une partie courte des étapes) */
static bool HotPointT02qLancerEffets(FAutomationTestBase* Test, bool bSansAssets)
{
	// l'outil d'essai demandé (les gyrophares et le flash de la police IA d'essai), la conduite neuve au départ ; les assets comptés comme
	// absents ou non (avant le début de la partie, où ils sont cherchés) ; rendus par FHotPointT02qRemettreCarte
	UHotPointTourEssai::ForcerPourEssai(true);
	AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Poursuite);
	UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai(bSansAssets);
	if (!HotPointT02qEffets::CreerMonde(Test, false))
	{
		UHotPointTourEssai::ForcerPourEssai(false);
		AHotPointVoiture::ForcerModePourEssai(false);
		UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai(false);
		return false;
	}
	// le jeu à 60 images par seconde (la physique reste à 60 pas par seconde)
	HotPointT02qVues::TempsFixe(60.0);
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qEffetsCommande(Test, bSansAssets));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qRemettreCarte(TWeakObjectPtr<AWorldSettings>(), TSubclassOf<AGameModeBase>()));
	return true;
}

bool FHotPointT02qEffetsTest::RunTest(const FString& Parameters)
{
	return HotPointT02qLancerEffets(this, false);
}

// Point de vigilance 4 (relecture, tâche 6) : depuis la tâche 5, les 7 assets sont sur le disque ; ici ils comptent comme absents
// (UHotPointTracesPneus::ForcerAssetsAbsentsPourEssai) : 5 avertissements, aucun plantage, aucun composant Niagara demandé, les traces avec le
// matériau du moteur, le flash par la teinte de l'image, le choc sans gerbe Niagara
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qSansAssetsTest, "HotPoint.T02q.SansAssets", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qSansAssetsTest::RunTest(const FString& Parameters)
{
	return HotPointT02qLancerEffets(this, true);
}

// ============================================================================================================
// Tâche 4 : le banc réseau des effets (hôte + invité dans un seul programme)
// ============================================================================================================

namespace HotPointT02qReseau
{
	/** Retard chez l'invité dans chaque sens [ms] et pertes [%], comme les autres bancs réseau (T02p, T02z) */
	constexpr int32 RetardParSensMs = 50;
	constexpr int32 PertesPct = 1;
	/** L'invité au volant d'une voiture de police arrêtée, 30 m sur le côté du départ (il regarde la voiture de l'hôte) [cm] ; conduite par
	 *  un joueur : ni gyrophare ni flash pour l'hôte (remarques [4.7], [4.3]), pas de modificateur du flash pour lui */
	const FVector PlaceInvite(-90000.f, 3000.f, 100.f);
	/** Les 13 autres voitures (15 en tout, comme une partie pleine) : 10 polices et 3 civiles, en ligne sur la voie Y = -10 000, tous les
	 *  40 m ; elles tournent en rond, frein à main, volant et gaz à fond [cm] */
	constexpr int32 Autres = 13, AutresPolice = 10;
	constexpr double AutresY = -10000.0, AutresX0 = -88000.0, AutresEcartCm = 4000.0;
	/** Turbo : l'hôte tient gaz + turbo 1,5 s : l'invité voit Tableau.bTurbo et l'effet plein */
	constexpr double TurboS = 1.5, TurboPlein = 0.999;
	/**
	 * Glissade : gaz et turbo jusqu'à 140 km/h (20 s au plus), puis frein à main tout droit, 4 s au plus (les pneus crissent à fond tant que
	 * la voiture roule au-dessus du premier rapport virtuel, 40 km/h : environ 4,7 s depuis 140 km/h ; la fumée s'allume après environ 0,46 s
	 * de crissement plein, roues qui tournent vite, 1,39 s roues arrêtées) : l'invité voit la fumée et les traces de la voiture de l'hôte
	 */
	constexpr double GlissadeKmh = 140.0, GlissadeElanMaxS = 20.0, GlissadeMaxS = 4.0;
	/** Choc : l'hôte lancé à 60 km/h, 30 m devant le mur ; jusqu'à 3 essais de 6 s (le multicast est sans garantie, 1 % de pertes) */
	constexpr float ChocKmh = 60.f;
	constexpr double ChocEssaiS = 6.0;
	constexpr int32 ChocEssais = 3;
	/** Coût : mesuré 3 s, 15 voitures avec leurs effets : moins de 1 ms par image, chez l'invité et chez l'hôte */
	constexpr double CoutMesureS = 3.0, CoutMaxMs = 1.0;
	/** Relecture, tâche 6 : le coût par image au 99e centile (après 15 s de partie : chaud) sous CoutMaxMs ; le plus grand est noté */
	constexpr double CoutCentile = 0.99;
	/**
	 * Point de vigilance 5 chez l'invité (relecture, tâche 6) : la copie de la voiture de l'hôte reposée par R (LancerChoc) : sa trace coupée
	 * au plus SautImagesMax images après qu'elle est vue à sa nouvelle place (plus loin que SautVuCm de l'ancienne, plus près de la nouvelle),
	 * la fumée éteinte à l'image de la coupure ; SautControleImages images après, aucun morceau posé depuis R sur le segment entre les deux
	 * places (à moins de HotPointT02qEffets::RSegmentCm, à plus de HotPointT02qEffets::RLoinCm des deux places)
	 */
	constexpr double SautVuCm = 300.0;
	constexpr int32 SautImagesMax = 3, SautControleImages = 2;
	/**
	 * Relecture, tâche 6 (le flash pour le joueur de cette machine seulement) : la voiture de l'invité redevenue civile (TypeVoiture,
	 * répliqué), une police IA (une des 13) posée FlashInviteCm devant elle, arrêtée ; mesuré FlashInviteS après : chez l'invité, son
	 * modificateur du flash applique ForceFlash(distance) à FlashTolerance près ; chez l'hôte, le contrôleur de l'invité n'en a pas et sa
	 * voiture ne calcule aucun flash
	 */
	constexpr double FlashInviteCm = 2000.0, FlashInviteS = 1.5, FlashTolerance = 0.02;
	/** Temps réel : la partie à deux prête en 180 s au plus, les copies trouvées en 15 s, l'essai fini en 120 s */
	constexpr double PreteDelaiS = 180.0, CopiesDelaiS = 15.0, EssaiDelaiS = 120.0;
	/**
	 * Point de vigilance 6 (remarque [4.6]) : les 13 autres, touches lâchées TamponPrepS (leur volant revient droit), puis reposées sur leur
	 * ligne, lancées à TamponKmh sur le côté (+Y), frein à main tout droit TamponS (les pneus crissent à fond au-dessus du premier rapport
	 * virtuel) : des milliers de morceaux de trace, le tampon de chaque machine en fait le tour ; les comptes de chaque voiture pris
	 * CompteursApresS après le début du turbo (plus d'une seconde après que les 15 copies sont là), comparés à la fin
	 */
	constexpr float TamponKmh = 100.f;
	constexpr double TamponPrepS = 0.3, TamponS = 2.5, CompteursApresS = 1.0;

	enum class EPhase : uint8
	{
		Copies,
		Turbo,
		Glissade,
		Choc,
		Tampon,
		Cout,
		FlashInvite,
		Fin
	};

	/** [4.6] Ce que le composant d'effets d'une voiture a créé, sur une machine : composants Niagara créés et demandés, projecteurs, halos */
	struct FCompteurs
	{
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		bool bHote = false;
		int32 Crees = 0;
		int32 Demandes = 0;
		int32 Lumieres = 0;
		int32 Halos = 0;

		static FCompteurs De(AHotPointVoiture* Car, bool bDeLHote)
		{
			FCompteurs C;
			C.Voiture = Car;
			C.bHote = bDeLHote;
			const UHotPointEffetsVoiture* Fx = Car ? Car->GetEffets() : nullptr;
			C.Crees = Fx ? Fx->GetComposantsCrees() : -1;
			C.Demandes = Fx ? Fx->GetComposantsDemandes() : -1;
			C.Lumieres = Fx ? Fx->NombreLumieres() : -1;
			C.Halos = Fx ? Fx->NombreHalosPoses() : -1;
			return C;
		}

		bool Pareil(const FCompteurs& Autre) const
		{
			return Crees == Autre.Crees && Demandes == Autre.Demandes && Lumieres == Autre.Lumieres && Halos == Autre.Halos;
		}
	};
}

/**
 * Hôte + invité : l'hôte conduit une voiture (pilote automatique sur le serveur), l'invité est au volant d'une autre, arrêtée, à côté ;
 * 13 autres voitures tournent en rond. Chez l'invité, la copie de la voiture de l'hôte doit montrer la flamme du turbo, la fumée, les traces
 * et les étincelles, d'après l'état répliqué seulement (Tableau, vitesse, MulticastChoc). Puis le coût des effets des 15 voitures.
 */
class FHotPointT02qReseauCommande : public IAutomationLatentCommand
{
public:
	explicit FHotPointT02qReseauCommande(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointT02qReseau;
		const double Horloge = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Horloge - DebutReel > PreteDelaiS)
			{
				return Echouer(FString::Printf(TEXT("la partie à deux n'est pas prête après %.0f s"), PreteDelaiS));
			}
			Preparer();
			return bEchec;
		}
		AHotPointVoiture* VH = VoitureH.Get();
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		if (!VH || !MH || !MI)
		{
			return Echouer(TEXT("la voiture de l'hôte ou une des deux parties a disparu"));
		}
		if (Horloge - DebutEssai > EssaiDelaiS)
		{
			return Echouer(FString::Printf(TEXT("essai pas fini après %.0f s (étape %d)"), EssaiDelaiS, static_cast<int32>(Phase)));
		}
		const double Maintenant = MH->GetTimeSeconds();
		const double T = Maintenant - DebutPhase;
		// point de vigilance 6 [4.6] : à chaque image, le tampon des traces de chaque machine (au plus trace_morceaux, sa capacité)
		SuivreTampon(UHotPointTracesPneus::Get(MH), TamponMaxH);
		SuivreTampon(UHotPointTracesPneus::Get(MI), TamponMaxI);
		// [4.3] [4.7] : l'hôte (voiture civile) à 30 m de la voiture de police de l'invité (un joueur) : pas de flash (aucune police IA à moins
		// de 80 m pendant les copies et le turbo)
		if (Phase == EPhase::Copies || Phase == EPhase::Turbo)
		{
			const UHotPointEffetsVoiture* FH = VH->GetEffets();
			FlashMaxH = FMath::Max(FlashMaxH, FH ? static_cast<double>(FH->GetForceFlash()) : 0.0);
			if (const AHotPointVoiture* Invite = VoitureInviteH.Get())
			{
				DistanceInviteMinH = FMath::Min(DistanceInviteMinH, FVector::Dist(Invite->GetActorLocation(), VH->GetActorLocation()));
			}
		}
		// les 13 autres voitures tournent en rond (serveur) ; pendant le tampon [4.6] : touches lâchées, puis frein à main tout droit
		for (const TWeakObjectPtr<AHotPointVoiture>& Autre : AutresH)
		{
			if (AHotPointVoiture* A = Autre.Get())
			{
				FHotPointEntreesVoiture Rond;
				if (Phase == EPhase::FlashInvite && A == PoliceFlash.Get())
				{
					// la police IA posée devant la voiture de l'invité : arrêtée
					Rond.bFreinMain = true;
				}
				else if (Phase != EPhase::Tampon)
				{
					Rond.Gaz = 1.f;
					Rond.Volant = 1.f;
					Rond.bFreinMain = true;
				}
				else
				{
					Rond.bFreinMain = bTamponLance;
				}
				A->DefinirEntrees(Rond);
			}
		}
		FHotPointEntreesVoiture Touches;
		AHotPointVoiture* VI = CopieH.Get();
		const UHotPointEffetsVoiture* FI = VI ? VI->GetEffets() : nullptr;
		// relecture, tâche 6 (un effet sur la mauvaise voiture) : pendant le turbo et la glissade de l'hôte, la voiture de l'invité (arrêtée,
		// chez lui) ne montre ni fumée, ni nouvelle trace, ni turbo
		if (Phase == EPhase::Turbo || Phase == EPhase::Glissade)
		{
			SuivreVoitureInvite();
		}
		switch (Phase)
		{
		case EPhase::Copies:
		{
			// chez l'invité : la copie de la voiture de l'hôte (la plus proche de sa place), sa propre voiture (contrôlée chez lui)
			double Meilleure = 1.e12;
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				const double Distance = FVector::Dist(It->GetActorLocation(), VH->GetActorLocation());
				if (!It->IsLocallyControlled() && Distance < Meilleure)
				{
					Meilleure = Distance;
					CopieH = *It;
				}
				if (It->IsLocallyControlled())
				{
					VoitureInvite = *It;
				}
			}
			int32 CopiesI = 0;
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				++CopiesI;
			}
			if (CopieH.IsValid() && Meilleure < 300.0 && VoitureInvite.IsValid() && CopiesI == Autres + 2 && T > 1.0)
			{
				Ecrire(FString::Printf(TEXT("copies : chez l'invité, %d voitures ; la copie de la voiture de l'hôte à %.1f cm de l'original ; l'invité au volant de la sienne"), CopiesI, Meilleure));
				Passer(EPhase::Turbo, Maintenant);
			}
			else if (Horloge - DebutEssai > CopiesDelaiS)
			{
				return Echouer(FString::Printf(TEXT("copies : chez l'invité, %d voitures sur %d, copie de l'hôte %s, sa voiture %s, après %.0f s"), CopiesI, Autres + 2,
					CopieH.IsValid() ? TEXT("trouvée") : TEXT("ABSENTE"), VoitureInvite.IsValid() ? TEXT("au volant") : TEXT("PAS AU VOLANT"), CopiesDelaiS));
			}
			break;
		}
		case EPhase::Turbo:
			Touches.Gaz = 1.f;
			Touches.bNitro = true;
			// [4.6] : les comptes de chaque voiture, sur les deux machines, une seconde après que les 15 copies sont là
			if (!bCompteursPris && T >= CompteursApresS)
			{
				PrendreCompteurs(MH, MI);
			}
			bTurboVuI |= VI && VI->GetTableau().bTurbo;
			NiveauTurboMaxI = FMath::Max(NiveauTurboMaxI, FI ? static_cast<double>(FI->GetNiveauTurbo()) : 0.0);
			// relecture, tâche 6 : la flamme pour le moteur chez l'invité (l'état demandé au système Niagara de la copie, pas notre drapeau)
			FlammeVueI |= FI && HotPointT02qEffets::NiagaraEnMarche(FI->GetFlamme());
			if (T >= TurboS)
			{
				Ecrire(FString::Printf(TEXT("turbo : chez l'invité, Tableau.bTurbo de la voiture de l'hôte %s, effet au plus %.3f, flamme %s"), bTurboVuI ? TEXT("vu") : TEXT("JAMAIS VU"),
					NiveauTurboMaxI, FlammeVueI ? TEXT("allumée") : (FI && FI->GetFlamme() ? TEXT("JAMAIS ALLUMÉE") : TEXT("sans NS_FlammeTurbo"))));
				Passer(EPhase::Glissade, Maintenant);
				MorceauxAvantI = FI ? FI->GetMorceauxPoses() : 0;
			}
			break;
		case EPhase::Glissade:
		{
			if (!bGlisse)
			{
				Touches.Gaz = 1.f;
				Touches.bNitro = true;
				bGlisse = VH->GetVitesseKmh() >= GlissadeKmh;
				DebutGlisse = T;
			}
			else
			{
				Touches.bFreinMain = true;
			}
			if (FI && bGlisse)
			{
				bool bAuSol = false;
				for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
				{
					LisseMaxI = FMath::Max(LisseMaxI, static_cast<double>(FI->GetGlissementLisse(Roue)));
					FVector Point, Normale;
					bAuSol |= VI->GetContactRoue(Roue, Point, Normale);
					// point [2.4] : chez l'invité, la rotation donnée à la fumée de la copie suit une roue qui roule (mouvement du corps répliqué)
					double Attendue = 0.0;
					if (VI->GetVitesseKmh() > HotPointT02qRotation::VitesseMinKmh && HotPointT02qRotation::RotationRouleeAttendue(VI, Roue, Attendue))
					{
						const double Ecart = FMath::Abs(FI->GetRotationRoue(Roue) - Attendue);
						RotationEcartMaxI = FMath::Max(RotationEcartMaxI, Ecart);
						RotationHorsI += Ecart > FMath::Max(HotPointT02qRotation::ToleranceReseauRadS, HotPointT02qRotation::TolerancePartReseau * FMath::Abs(Attendue)) ? 1 : 0;
						++RotationMesuresI;
					}
					RotationMaxI = FMath::Max(RotationMaxI, static_cast<double>(FMath::Abs(FI->GetRotationRoue(Roue))));
				}
				++ImagesGlisseI;
				ImagesAuSolI += bAuSol ? 1 : 0;
				// diagnostic : la vitesse vue par le composant (GetVelocity), celle du corps, le pas d'une image chez l'invité
				VitesseActeurMaxI = FMath::Max(VitesseActeurMaxI, VI->GetVelocity().Size());
				VitesseCorpsMaxI = FMath::Max(VitesseCorpsMaxI, VI->GetCorps() ? VI->GetCorps()->GetPhysicsLinearVelocity().Size() : 0.0);
				if (bPlaceI)
				{
					PasMaxI = FMath::Max(PasMaxI, FVector::Dist(VI->GetActorLocation(), PlaceI));
				}
				PlaceI = VI->GetActorLocation();
				bPlaceI = true;
				DeltaMaxI = FMath::Max(DeltaMaxI, static_cast<double>(MI->GetDeltaSeconds()));
				ImagesCrissI += VI->GetTableau().Crissement > 127 ? 1 : 0;
				CoupuresGlisseI = FI->GetCoupures() - CoupuresAvantI;
			}
			else if (FI)
			{
				CoupuresAvantI = FI->GetCoupures();
			}
			for (int32 Roue = 0; FI && Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
			{
				FumeeVueI |= FI->FumeeAllumee(Roue);
				// relecture, tâche 6 : la fumée pour le moteur chez l'invité (Niagara de la roue de la copie en marche)
				FumeeNiagaraVueI |= HotPointT02qEffets::NiagaraEnMarche(FI->GetFumee(Roue));
			}
			CrissementMaxI = FMath::Max(CrissementMaxI, VI ? VI->GetTableau().Crissement / 255.0 : 0.0);
			const int32 MorceauxI = FI ? FI->GetMorceauxPoses() - MorceauxAvantI : 0;
			if ((bGlisse && FumeeVueI && MorceauxI > 0 && T - DebutGlisse > 0.5) || (bGlisse && T - DebutGlisse > GlissadeMaxS) || T > GlissadeElanMaxS + GlissadeMaxS)
			{
				const UHotPointTracesPneus* TrI = UHotPointTracesPneus::Get(MI);
				Ecrire(FString::Printf(TEXT("glissade : %.0f km/h atteints (gaz et turbo de l'hôte), frein à main tout droit %.2f s ; chez l'invité, crissement de la voiture de l'hôte au plus %.2f (au-dessus de 0,5 : %d images sur %d), une roue au sol %d images, %d coupure(s), glissement lissé au plus %.3f, fumée %s, %d morceau(x) de trace posé(s) par sa copie (tampon de l'invité : %d)"),
					GlissadeKmh, bGlisse ? T - DebutGlisse : 0.0, CrissementMaxI, ImagesCrissI, ImagesGlisseI, ImagesAuSolI, CoupuresGlisseI, LisseMaxI, FumeeVueI ? TEXT("allumée") : TEXT("JAMAIS ALLUMÉE"),
					MorceauxI, TrI ? TrI->GetTampon().Num() : -1));
				Ecrire(FString::Printf(TEXT("glissade (diagnostic, chez l'invité) : GetVelocity au plus %.0f cm/s, vitesse du corps au plus %.0f cm/s, pas d'une image au plus %.0f cm, image la plus longue %.3f s"),
					VitesseActeurMaxI, VitesseCorpsMaxI, PasMaxI, DeltaMaxI));
				Ecrire(FString::Printf(TEXT("glissade (point [2.4], chez l'invité) : rotation des roues de la copie donnée à la fumée au plus %.1f rad/s, à %.3f rad/s au pire d'une roue qui roule, %d mesure(s) hors tolérance sur %d"),
					RotationMaxI, RotationEcartMaxI, RotationHorsI, RotationMesuresI));
				MorceauxVusI = MorceauxI;
				Passer(EPhase::Choc, Maintenant);
				EssaiChoc = 0;
				// point de vigilance 5 chez l'invité : ce que montre la copie juste avant R
				NoterAvantSaut(VI, FI, TrI, VH);
				LancerChoc(VH);
			}
			break;
		}
		case EPhase::Choc:
		{
			Touches.Gaz = VH->GetVitesseKmh() < ChocKmh ? 1.f : 0.f;
			SuivreSaut(VI, FI, UHotPointTracesPneus::Get(MI));
			const int32 Gerbes = FI ? FI->GetGerbesPetites() + FI->GetGerbesGrosses() : 0;
			if (FI && Gerbes > 0)
			{
				Ecrire(FString::Printf(TEXT("choc : essai %d : chez l'invité, %d choc(s) reçu(s) du serveur pour la voiture de l'hôte, %d gerbe(s) (dernière %s) en (%.0f ; %.0f ; %.0f)"),
					EssaiChoc + 1, FI->GetChocsRecus(), Gerbes, FI->GetDerniereGerbe() == EHotPointEtincelles::Grosses ? TEXT("grosse") : TEXT("petite"),
					FI->GetDernierChoc().X, FI->GetDernierChoc().Y, FI->GetDernierChoc().Z));
				bEtincellesI = true;
				EntrerTampon(Maintenant, MH, MI);
				break;
			}
			if (T >= ChocEssaiS)
			{
				if (++EssaiChoc >= ChocEssais)
				{
					Ecrire(FString::Printf(TEXT("choc : après %d essais, chez l'invité : %d choc(s) reçu(s), AUCUNE gerbe"), ChocEssais, FI ? FI->GetChocsRecus() : -1));
					EntrerTampon(Maintenant, MH, MI);
					break;
				}
				DebutPhase = Maintenant;
				LancerChoc(VH);
			}
			break;
		}
		case EPhase::Tampon:
		{
			// [4.6] : les 13 autres, touches lâchées TamponPrepS, puis lancées à TamponKmh, frein à main tout droit ; la voiture de l'hôte arrêtée
			// devant le mur
			Touches.Frein = 1.f;
			if (!bTamponLance)
			{
				if (T >= TamponPrepS)
				{
					LancerTampon();
				}
				break;
			}
			for (const TWeakObjectPtr<AHotPointVoiture>& Autre : AutresH)
			{
				if (const AHotPointVoiture* A = Autre.Get())
				{
					// diagnostic : leur crissement, leur vitesse, leurs roues au sol, leur conduite (chez l'hôte)
					TamponCrissMax = FMath::Max(TamponCrissMax, A->GetTableau().Crissement / 255.0);
					TamponKmhMax = FMath::Max(TamponKmhMax, static_cast<double>(A->GetVitesseSolKmh()));
					TamponRouesMin = FMath::Min(TamponRouesMin, A->GetRouesAuSol());
					TamponValides += A->EstVoitureValide() ? 1 : 0;
					TamponMesures += 1;
				}
			}
			if (T < TamponPrepS + TamponS)
			{
				break;
			}
			Ecrire(FString::Printf(TEXT("tampon (diagnostic, chez l'hôte) : les 13 autres : crissement au plus %.2f, %.0f km/h au plus, %d roue(s) au sol au moins, conduite valide %d fois sur %d"),
				TamponCrissMax, TamponKmhMax, TamponRouesMin, TamponValides, TamponMesures));
			const UHotPointTracesPneus* TrH = UHotPointTracesPneus::Get(MH);
			const UHotPointTracesPneus* TrI = UHotPointTracesPneus::Get(MI);
			Ecrire(FString::Printf(TEXT("tampon (point de vigilance 6, remarque [4.6]) : les 13 autres lancées à %.0f km/h, frein à main tout droit %.1f s : morceaux ajoutés %d chez l'invité, %d chez l'hôte (depuis le début : %d, %d) ; tampons %d / %d (invité), %d / %d (hôte), au plus %d et %d à chaque image ; trace_morceaux %d"),
				TamponKmh, TamponS, (TrI ? TrI->GetMorceauxAjoutes() : 0) - AjoutesTamponI, (TrH ? TrH->GetMorceauxAjoutes() : 0) - AjoutesTamponH, TrI ? TrI->GetMorceauxAjoutes() : -1,
				TrH ? TrH->GetMorceauxAjoutes() : -1, TrI ? TrI->GetTampon().Num() : -1, TrI ? TrI->GetTampon().Capacite() : -1, TrH ? TrH->GetTampon().Num() : -1, TrH ? TrH->GetTampon().Capacite() : -1,
				TamponMaxI, TamponMaxH, L.trace_morceaux));
			Passer(EPhase::Cout, Maintenant);
			break;
		}
		case EPhase::Cout:
		{
			// la voiture de l'hôte arrêtée devant le mur ; les 13 autres tournent toujours ; les compteurs de coût remis à zéro au début
			Touches.Frein = 1.f;
			UHotPointTracesPneus* TrH = UHotPointTracesPneus::Get(MH);
			UHotPointTracesPneus* TrI = UHotPointTracesPneus::Get(MI);
			if (!bCoutDebute)
			{
				bCoutDebute = true;
				if (TrH)
				{
					TrH->ReinitialiserCout();
				}
				if (TrI)
				{
					TrI->ReinitialiserCout();
				}
			}
			if (T < CoutMesureS)
			{
				break;
			}
			int32 GyrophareI = 0;
			int32 EffetsI = 0;
			int32 VoituresI = 0;
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				++VoituresI;
				EffetsI += It->GetEffets() && It->GetEffets()->EstPret() ? 1 : 0;
				GyrophareI += It->GetEffets() && It->GetEffets()->PoliceEnService() ? 1 : 0;
			}
			// [4.7] : chez l'hôte aussi, les 10 polices IA seulement ; la voiture de police de l'invité (conduite par un joueur) sans, des deux côtés
			for (TActorIterator<AHotPointVoiture> It(MH); It; ++It)
			{
				GyrophareVusH += It->GetEffets() && It->GetEffets()->PoliceEnService() ? 1 : 0;
			}
			const AHotPointVoiture* InviteI = VoitureInvite.Get();
			const AHotPointVoiture* InviteH = VoitureInviteH.Get();
			bInvitePoliceI = InviteI && InviteI->EstPolice();
			bInviteGyrophareI = InviteI && InviteI->GetEffets() && (InviteI->GetEffets()->PoliceEnService() || InviteI->GetEffets()->NombreLumieres() > 0);
			bInviteGyrophareH = InviteH && InviteH->GetEffets() && (InviteH->GetEffets()->PoliceEnService() || InviteH->GetEffets()->NombreLumieres() > 0);
			// [4.3] : le modificateur du flash : posé pour l'hôte (voiture civile), jamais pour l'invité (voiture de police)
			bFlashH = UHotPointFlashPolice::Trouver(ControleurLocal(MH)) != nullptr;
			bFlashI = UHotPointFlashPolice::Trouver(ControleurLocal(MI)) != nullptr;
			Ecrire(FString::Printf(TEXT("police (remarques [4.7], [4.3]) : polices IA aux gyrophares : %d chez l'invité, %d chez l'hôte ; la voiture de l'invité : %s, gyrophares %s chez lui, %s chez l'hôte ; flash : l'hôte au plus %.3f (à %.1f m au plus près de la voiture de police de l'invité), modificateur du flash %s pour l'hôte, %s pour l'invité"),
				GyrophareI, GyrophareVusH, bInvitePoliceI ? TEXT("police") : TEXT("PAS POLICE"), bInviteGyrophareI ? TEXT("POSÉS") : TEXT("aucun"), bInviteGyrophareH ? TEXT("POSÉS") : TEXT("aucun"),
				FlashMaxH, DistanceInviteMinH / 100.0, bFlashH ? TEXT("posé") : TEXT("ABSENT"), bFlashI ? TEXT("POSÉ") : TEXT("absent")));
			CoutMoyenI = TrI ? TrI->GetCoutMoyenMs() : -1.0;
			CoutMoyenH = TrH ? TrH->GetCoutMoyenMs() : -1.0;
			CoutCentileI = TrI ? TrI->GetCoutCentileMs(CoutCentile) : -1.0;
			CoutCentileH = TrH ? TrH->GetCoutCentileMs(CoutCentile) : -1.0;
			CoutPlusI = TrI ? TrI->GetCoutMaxMs() : -1.0;
			CoutPlusH = TrH ? TrH->GetCoutMaxMs() : -1.0;
			Ecrire(FString::Printf(TEXT("coût : chez l'invité, %d voitures, %d avec leurs effets, %d polices aux gyrophares ; effets : %.4f ms par image en moyenne, %.4f ms au 99e centile, %.4f ms au plus (%d images) ; chez l'hôte : %.4f ms, %.4f ms au 99e centile, %.4f ms au plus (%d images) ; tampons : %d (invité), %d (hôte) ; mises en place faites une fois (à part) : %.2f ms chez l'invité (assets %.2f ms), %.2f ms chez l'hôte (assets %.2f ms)"),
				VoituresI, EffetsI, GyrophareI, CoutMoyenI, CoutCentileI, CoutPlusI, TrI ? TrI->GetImagesMesurees() : -1, CoutMoyenH, CoutCentileH, CoutPlusH,
				TrH ? TrH->GetImagesMesurees() : -1, TrI ? TrI->GetTampon().Num() : -1, TrH ? TrH->GetTampon().Num() : -1, TrI ? TrI->GetCoutPreparationMs() : -1.0,
				TrI ? TrI->GetCoutChargementMs() : -1.0, TrH ? TrH->GetCoutPreparationMs() : -1.0, TrH ? TrH->GetCoutChargementMs() : -1.0));
			VoituresVuesI = VoituresI;
			EffetsVusI = EffetsI;
			GyrophareVusI = GyrophareI;
			ImagesCoutI = TrI ? TrI->GetImagesMesurees() : 0;
			ImagesCoutH = TrH ? TrH->GetImagesMesurees() : 0;
			Passer(EPhase::FlashInvite, Maintenant);
			LancerFlashInvite();
			break;
		}
		case EPhase::FlashInvite:
		{
			// relecture, tâche 6 : la voiture de l'invité civile, une police IA à 20 m devant elle : le flash chez l'invité seulement
			Touches.Frein = 1.f;
			if (T < FlashInviteS)
			{
				break;
			}
			MesurerFlashInvite(MH, MI);
			Passer(EPhase::Fin, Maintenant);
			break;
		}
		default:
			break;
		}
		VH->DefinirEntrees(Touches);
		if (Phase == EPhase::Fin)
		{
			Conclure();
			return true;
		}
		return false;
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(FString::Printf(TEXT("Réseau effets : %s"), *Message));
		bEchec = true;
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02q réseau : %s"), *Texte);
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Passer(HotPointT02qReseau::EPhase Suivante, double Maintenant)
	{
		Phase = Suivante;
		DebutPhase = Maintenant;
	}

	/** L'hôte reposé 30 m devant le mur du choc, lancé à 60 km/h vers lui */
	void LancerChoc(AHotPointVoiture* VH) const
	{
		using namespace HotPointT02qEffets;
		VH->Teleporter(FTransform(FRotator::ZeroRotator, FVector(ChocMurX - ChocElanCm - VH->GetDemiLongueurCm(), ChocVoieY, Depart.Z)), HotPointT02qReseau::ChocKmh / 0.036f);
	}

	/** Le contrôleur du joueur de cette machine dans cette partie */
	static APlayerController* ControleurLocal(UWorld* Monde)
	{
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			if (APlayerController* PC = It->Get(); PC && PC->IsLocalController())
			{
				return PC;
			}
		}
		return nullptr;
	}

	/** [4.6] Le tampon des traces d'une machine à cette image : le plus grand nombre de morceaux vu ; capacité = trace_morceaux, jamais dépassée */
	void SuivreTampon(const UHotPointTracesPneus* Tr, int32& MaxVu)
	{
		if (!Tr || !Tr->EstPrepare())
		{
			return;
		}
		MaxVu = FMath::Max(MaxVu, Tr->GetTampon().Num());
		bTamponBorne &= Tr->GetTampon().Capacite() == L.trace_morceaux && Tr->GetTampon().Num() <= Tr->GetTampon().Capacite();
	}

	/** [4.6] Les comptes du composant d'effets de chaque voiture des deux machines */
	void PrendreCompteurs(UWorld* MH, UWorld* MI)
	{
		bCompteursPris = true;
		Compteurs.Reset();
		for (TActorIterator<AHotPointVoiture> It(MH); It; ++It)
		{
			Compteurs.Add(HotPointT02qReseau::FCompteurs::De(*It, true));
		}
		for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
		{
			Compteurs.Add(HotPointT02qReseau::FCompteurs::De(*It, false));
		}
	}

	/** [4.6] Le tampon commence : les 13 autres lâchent leurs touches (leur volant revient droit) ; les morceaux déjà ajoutés notés */
	void EntrerTampon(double Maintenant, UWorld* MH, UWorld* MI)
	{
		using namespace HotPointT02qReseau;
		Passer(EPhase::Tampon, Maintenant);
		const UHotPointTracesPneus* TrH = UHotPointTracesPneus::Get(MH);
		const UHotPointTracesPneus* TrI = UHotPointTracesPneus::Get(MI);
		AjoutesTamponH = TrH ? TrH->GetMorceauxAjoutes() : 0;
		AjoutesTamponI = TrI ? TrI->GetMorceauxAjoutes() : 0;
		bTamponLance = false;
	}

	/** [4.6] Les 13 autres reposées sur leur ligne, lancées à TamponKmh sur le côté (+Y) ; ensuite frein à main tout droit */
	void LancerTampon()
	{
		using namespace HotPointT02qReseau;
		bTamponLance = true;
		for (int32 K = 0; K < AutresH.Num(); ++K)
		{
			if (AHotPointVoiture* A = AutresH[K].Get())
			{
				A->Teleporter(FTransform(FRotator(0.0, 90.0, 0.0), FVector(AutresX0 + K * AutresEcartCm, AutresY, HotPointT02qEffets::Depart.Z)), TamponKmh / 0.036f);
			}
		}
	}

	/** Relecture, tâche 6 : la voiture de l'invité, arrêtée, chez lui : ni fumée, ni nouveau morceau de trace, ni turbo (écarts comptés) */
	void SuivreVoitureInvite()
	{
		const AHotPointVoiture* MaVoiture = VoitureInvite.Get();
		const UHotPointEffetsVoiture* FMa = MaVoiture ? MaVoiture->GetEffets() : nullptr;
		if (!FMa)
		{
			return;
		}
		if (InviteMorceauxDebut < 0)
		{
			InviteMorceauxDebut = FMa->GetMorceauxPoses();
		}
		bool bFumee = false;
		for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			bFumee |= FMa->FumeeAllumee(Roue);
		}
		InviteEcarts += bFumee || FMa->GetMorceauxPoses() != InviteMorceauxDebut || FMa->GetNiveauTurbo() > 0.f ? 1 : 0;
		++InviteMesures;
	}

	/** Point de vigilance 5 chez l'invité : juste avant R (LancerChoc), la copie de la voiture de l'hôte : sa place, ses coupures, sa fumée, le tampon */
	void NoterAvantSaut(const AHotPointVoiture* VI, const UHotPointEffetsVoiture* FI, const UHotPointTracesPneus* TrI, const AHotPointVoiture* VH)
	{
		using namespace HotPointT02qEffets;
		bSautSuivi = VI && FI && TrI && VH;
		if (!bSautSuivi)
		{
			return;
		}
		SautAncienne = VI->GetActorLocation();
		SautNouvelle = FVector(ChocMurX - ChocElanCm - VH->GetDemiLongueurCm(), ChocVoieY, Depart.Z);
		SautCoupuresAvant = FI->GetCoupures();
		SautAjoutesAvant = TrI->GetMorceauxAjoutes();
		bSautFumeeAvant = false;
		for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
		{
			bSautFumeeAvant |= FI->FumeeAllumee(Roue);
		}
	}

	/**
	 * Point de vigilance 5 chez l'invité (relecture, tâche 6) : la copie de l'hôte reposée loin (R, sans touche R chez l'invité : seule la
	 * détection du saut de UHotPointEffetsVoiture coupe) : l'image où elle est vue à sa nouvelle place, celle où sa trace est coupée (et sa
	 * fumée alors), puis les morceaux posés depuis R sur le segment entre les deux places
	 */
	void SuivreSaut(const AHotPointVoiture* VI, const UHotPointEffetsVoiture* FI, const UHotPointTracesPneus* TrI)
	{
		using namespace HotPointT02qReseau;
		if (!bSautSuivi || bSautControle || !VI || !FI || !TrI)
		{
			return;
		}
		const FVector Ici = VI->GetActorLocation();
		if (SautImageVue < 0 && FVector::Dist(Ici, SautAncienne) > SautVuCm && FVector::Dist(Ici, SautNouvelle) < FVector::Dist(Ici, SautAncienne))
		{
			SautImageVue = SautImages;
		}
		if (SautImageCoupure < 0 && FI->GetCoupures() > SautCoupuresAvant)
		{
			SautImageCoupure = SautImages;
			for (int32 Roue = 0; Roue < UHotPointEffetsVoiture::NombreRoues; ++Roue)
			{
				bSautFumeeALaCoupure |= FI->FumeeAllumee(Roue);
			}
		}
		if (SautImageVue >= 0 && SautImageCoupure >= 0 && SautImages >= FMath::Max(SautImageVue, SautImageCoupure) + SautControleImages)
		{
			const TArray<FHotPointMorceauTrace> Apres = HotPointT02qEffets::MorceauxDepuis(TrI, SautAjoutesAvant);
			const FVector Ancienne(SautAncienne.X, SautAncienne.Y, 0.0);
			const FVector Nouvelle(SautNouvelle.X, SautNouvelle.Y, 0.0);
			SautApres = TrI->GetMorceauxAjoutes() - SautAjoutesAvant;
			SautLus = Apres.Num();
			SautEntre = 0;
			for (const FHotPointMorceauTrace& Morceau : Apres)
			{
				const FVector Milieu(0.5 * (Morceau.Debut.X + Morceau.Fin.X), 0.5 * (Morceau.Debut.Y + Morceau.Fin.Y), 0.0);
				SautEntre += FMath::PointDistToSegment(Milieu, Ancienne, Nouvelle) <= HotPointT02qEffets::RSegmentCm && FVector::Dist(Milieu, Ancienne) > HotPointT02qEffets::RLoinCm
					&& FVector::Dist(Milieu, Nouvelle) > HotPointT02qEffets::RLoinCm ? 1 : 0;
			}
			bSautControle = true;
		}
		++SautImages;
	}

	/** Relecture, tâche 6 : la voiture de l'invité redevenue civile (serveur, répliqué), une police IA posée FlashInviteCm devant elle */
	void LancerFlashInvite()
	{
		using namespace HotPointT02qReseau;
		AHotPointVoiture* InviteH = VoitureInviteH.Get();
		AHotPointVoiture* Police = nullptr;
		for (const TWeakObjectPtr<AHotPointVoiture>& Autre : AutresH)
		{
			if (AHotPointVoiture* A = Autre.Get(); A && A->EstPolice())
			{
				Police = A;
				break;
			}
		}
		PoliceFlash = Police;
		bFlashInviteLance = InviteH && Police;
		if (!bFlashInviteLance)
		{
			return;
		}
		InviteH->TypeVoiture = TEXT("CIVILE_SPORT");
		const FRotator Cap(0.0, InviteH->GetActorRotation().Yaw, 0.0);
		Police->Teleporter(FTransform(Cap, InviteH->GetActorLocation() + Cap.Vector() * FlashInviteCm), 0.f);
	}

	/**
	 * Relecture, tâche 6 : chez l'invité, son modificateur du flash applique la force de la police IA la plus proche ; chez l'hôte, le
	 * contrôleur de l'invité (sur le serveur) n'a pas de modificateur du flash, et la voiture de l'invité n'y calcule aucun flash
	 */
	void MesurerFlashInvite(UWorld* MH, UWorld* MI)
	{
		const AHotPointVoiture* MaVoiture = VoitureInvite.Get();
		const UHotPointEffetsVoiture* FMa = MaVoiture ? MaVoiture->GetEffets() : nullptr;
		const UHotPointFlashPolice* FlashI = UHotPointFlashPolice::Trouver(ControleurLocal(MI));
		FlashDistanceI = FMa ? FMa->GetDistancePoliceCm() : -1.0;
		FlashForceI = FlashI ? FlashI->GetForce() : -1.0;
		FlashViseeI = FMa ? HotPointEffetsCalcul::ForceFlash(FMa->GetDistancePoliceCm(), L) : -1.0;
		bFlashAppliqueI = FlashI && FlashI->EstApplique();
		bInviteCivileI = MaVoiture && !MaVoiture->EstPolice();
		const APlayerController* ControleurInviteH = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APlayerController* PC = It->Get(); PC && !PC->IsLocalController())
			{
				ControleurInviteH = PC;
			}
		}
		bControleurInviteH = ControleurInviteH != nullptr;
		bFlashControleurInviteH = UHotPointFlashPolice::Trouver(ControleurInviteH) != nullptr;
		const AHotPointVoiture* InviteH = VoitureInviteH.Get();
		FlashForceInviteH = InviteH && InviteH->GetEffets() ? InviteH->GetEffets()->GetForceFlash() : -1.0;
		bFlashInviteMesure = true;
		Ecrire(FString::Printf(TEXT("flash pour le joueur de cette machine (relecture, tâche 6) : la voiture de l'invité %s chez lui, police IA à %.2f m : son modificateur du flash %s, force %.4f (ForceFlash : %.4f), %s ; chez l'hôte : contrôleur de l'invité %s (gestionnaire de caméra %s), modificateur du flash %s, force du flash de la voiture de l'invité %.4f"),
			bInviteCivileI ? TEXT("civile") : TEXT("ENCORE POLICE"), FlashDistanceI / 100.0, FlashI ? TEXT("posé") : TEXT("ABSENT"), FlashForceI, FlashViseeI,
			bFlashAppliqueI ? TEXT("appliqué") : TEXT("RIEN"), bControleurInviteH ? TEXT("trouvé") : TEXT("ABSENT"), ControleurInviteH && ControleurInviteH->PlayerCameraManager ? TEXT("présent") : TEXT("absent"),
			bFlashControleurInviteH ? TEXT("POSÉ") : TEXT("absent"), FlashForceInviteH));
	}

	/** Les deux parties ; sur le serveur : la voiture de l'hôte (il y monte), celle de l'invité (il y monte), les 13 autres */
	void Preparer()
	{
		using namespace HotPointT02qReseau;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer)
			{
				MondeH = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MH = MondeH.Get();
		if (!MH || !MondeI.IsValid())
		{
			return;
		}
		AHotPointPersonnage* Hote = nullptr;
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			AHotPointPersonnage* Perso = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			if (!Perso)
			{
				continue;
			}
			if (PC->IsLocalController())
			{
				Hote = Perso;
			}
			else
			{
				Invite = Perso;
			}
		}
		if (!Hote || !Invite || MH->GetTimeSeconds() < 3.0)
		{
			return;
		}
		if (!HotPointTableEffets::Trouver(L))
		{
			Echouer(FString::Printf(TEXT("%s illisible"), *HotPointTableEffets::CheminCsv()));
			return;
		}
		AHotPointVoiture* VH = HotPointT02qEffets::PoserVoiture(MH, HotPointT02qEffets::Depart, TEXT("CIVILE_SPORT"));
		// l'invité au volant d'une voiture de police : conduite par un joueur, ni gyrophare ni flash (remarques [4.7], [4.3])
		AHotPointVoiture* VInv = HotPointT02qEffets::PoserVoiture(MH, PlaceInvite, TEXT("POLICE"));
		if (!VH || !VInv)
		{
			Echouer(TEXT("voitures non posées sur le serveur"));
			return;
		}
		VoitureInviteH = VInv;
		Hote->SetActorLocation(HotPointT02qEffets::Depart - FVector(0.f, 300.f, 0.f));
		Invite->SetActorLocation(PlaceInvite - FVector(0.f, 300.f, 0.f));
		if (!Hote->MonterDans(VH) || !Invite->MonterDans(VInv))
		{
			Echouer(TEXT("l'hôte ou l'invité ne monte pas dans sa voiture (serveur)"));
			return;
		}
		for (int32 K = 0; K < Autres; ++K)
		{
			const FVector Place(AutresX0 + K * AutresEcartCm, AutresY, HotPointT02qEffets::Depart.Z);
			AutresH.Add(HotPointT02qEffets::PoserVoiture(MH, Place, K < AutresPolice ? TEXT("POLICE") : TEXT("CIVILE_SPORT")));
		}
		VoitureH = VH;
		bPret = true;
		DebutEssai = FPlatformTime::Seconds();
		DebutPhase = MH->GetTimeSeconds();
		Ecrire(FString::Printf(TEXT("préparé : l'hôte au volant d'une voiture civile en %s, l'invité au volant d'une voiture de police en %s, %d autres voitures (%d polices IA) ; 15 voitures en tout"),
			*HotPointT02qEffets::Depart.ToCompactString(), *PlaceInvite.ToCompactString(), Autres, AutresPolice));
	}

	void Conclure()
	{
		using namespace HotPointT02qReseau;
		const AHotPointVoiture* VI = CopieH.Get();
		const UHotPointEffetsVoiture* FI = VI ? VI->GetEffets() : nullptr;
		Test->TestTrue(TEXT("Réseau effets : la copie de la voiture de l'hôte a son composant d'effets chez l'invité"), FI && FI->EstPret());
		Test->TestTrue(TEXT("Réseau effets : turbo : l'invité reçoit Tableau.bTurbo de la voiture de l'hôte et son effet monte au plein"), bTurboVuI && NiveauTurboMaxI >= TurboPlein);
		if (FI && FI->GetFlamme())
		{
			Test->TestTrue(TEXT("Réseau effets : turbo : la flamme de la voiture de l'hôte s'allume chez l'invité"), FlammeVueI);
		}
		Test->TestTrue(TEXT("Réseau effets : glissade : l'invité voit la fumée de la voiture de l'hôte"), FumeeVueI);
		if (FI && FI->GetFumee(0))
		{
			Test->TestTrue(TEXT("Réseau effets : glissade : chez l'invité, le Niagara de la fumée de la copie est en marche pour le moteur (état demandé Active)"), FumeeNiagaraVueI);
		}
		// relecture, tâche 6 : un effet sur la mauvaise voiture
		Ecrire(FString::Printf(TEXT("voiture de l'invité (arrêtée, chez lui) pendant le turbo et la glissade de l'hôte : %d écart(s) sur %d image(s) (fumée, nouvelle trace, turbo)"), InviteEcarts, InviteMesures));
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : la voiture de l'invité, arrêtée, n'a ni fumée, ni nouvelle trace, ni turbo pendant ceux de l'hôte (%d écart(s) sur %d)"), InviteEcarts, InviteMesures),
			InviteMesures > 0 && InviteEcarts == 0);
		// point de vigilance 5 chez l'invité (relecture, tâche 6)
		Ecrire(FString::Printf(TEXT("R chez l'invité (point de vigilance 5) : la copie de l'hôte de (%.0f ; %.0f) à (%.0f ; %.0f), fumée %s avant ; vue à sa nouvelle place à l'image %d, trace coupée à l'image %d, fumée %s alors ; %d morceau(x) posé(s) depuis R (%d lus), dont %d entre les deux places"),
			SautAncienne.X, SautAncienne.Y, SautNouvelle.X, SautNouvelle.Y, bSautFumeeAvant ? TEXT("allumée") : TEXT("éteinte"), SautImageVue, SautImageCoupure,
			bSautFumeeALaCoupure ? TEXT("ENCORE ALLUMÉE") : TEXT("éteinte"), SautApres, SautLus, SautEntre));
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : R chez l'invité : la trace de la copie coupée au plus %d images après qu'elle est vue à sa nouvelle place (vue %d, coupée %d)"), SautImagesMax, SautImageVue, SautImageCoupure),
			bSautControle && SautImageVue >= 0 && SautImageCoupure >= 0 && FMath::Abs(SautImageCoupure - SautImageVue) <= SautImagesMax);
		Test->TestTrue(TEXT("Réseau effets : R chez l'invité : la fumée de la copie éteinte à l'image de la coupure"), bSautControle && !bSautFumeeALaCoupure);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : R chez l'invité : aucun morceau entre l'ancienne et la nouvelle place (%d ; %d lus sur %d)"), SautEntre, SautLus, SautApres),
			bSautControle && SautEntre == 0 && SautLus == SautApres);
		Test->TestTrue(TEXT("Réseau effets : glissade : l'invité pose les traces de la voiture de l'hôte"), MorceauxVusI > 0);
		const float FacteurRotation = FI ? FI->GetReglages().fumee_rotation_facteur : 0.f;
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : glissade : chez l'invité, la rotation des roues de la copie donnée à la fumée suit une roue qui roule (à %.0f rad/s ou %.0f %% près : %d hors sur %d mesures) et passe %.0f rad/s, part de rotation pleine (%.1f)"),
			HotPointT02qRotation::ToleranceReseauRadS, HotPointT02qRotation::TolerancePartReseau * 100.0, RotationHorsI, RotationMesuresI, FacteurRotation > 0.f ? 1.0 / FacteurRotation : 0.0, RotationMaxI),
			RotationMesuresI > 0 && RotationHorsI == 0 && RotationMaxI * FacteurRotation >= 1.0);
		Test->TestTrue(TEXT("Réseau effets : choc : l'invité reçoit le choc du serveur (MulticastChoc) et fait les étincelles"), bEtincellesI);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : coût : %d voitures chez l'invité, toutes avec leurs effets, %d polices IA aux gyrophares"), Autres + 2, AutresPolice),
			VoituresVuesI == Autres + 2 && EffetsVusI == Autres + 2 && GyrophareVusI == AutresPolice);
		// remarque [4.7] : gyrophares sur les polices IA d'essai seulement, sur les deux machines ; la voiture de police de l'invité (un joueur) sans
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.7] gyrophares sur les %d polices IA seulement (invité %d, hôte %d) ; la voiture de police de l'invité, conduite par un joueur, n'en a ni chez lui ni chez l'hôte"),
			AutresPolice, GyrophareVusI, GyrophareVusH), GyrophareVusI == AutresPolice && GyrophareVusH == AutresPolice && bInvitePoliceI && !bInviteGyrophareI && !bInviteGyrophareH);
		// remarque [4.3] : le flash : pas de la voiture de police d'un joueur ; le modificateur seulement pour un joueur qui n'est pas dans une
		// voiture de police (l'outil d'essai demandé)
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.3] l'hôte n'est pas ébloui par la voiture de police de l'invité (un joueur, à %.0f m au plus près ; force au plus %.3f)"), DistanceInviteMinH / 100.0, FlashMaxH),
			FlashMaxH == 0.0 && DistanceInviteMinH < L.flash_nul_m * 100.0);
		Test->TestTrue(TEXT("Réseau effets : [4.3] modificateur du flash posé pour l'hôte (voiture civile), jamais pour l'invité (voiture de police)"), bFlashH && !bFlashI);
		// remarque [4.6] (point de vigilance 6, 15 voitures) : le tampon des traces de chaque machine, jamais plus de trace_morceaux, alors
		// qu'il en a fait le tour ; ce que chaque composant d'effets a créé, le même après la première seconde et à la fin
		const UHotPointTracesPneus* TrH = MondeH.IsValid() ? UHotPointTracesPneus::Get(MondeH.Get()) : nullptr;
		const UHotPointTracesPneus* TrI = MondeI.IsValid() ? UHotPointTracesPneus::Get(MondeI.Get()) : nullptr;
		const int32 AjoutesH = TrH ? TrH->GetMorceauxAjoutes() : 0;
		const int32 AjoutesI = TrI ? TrI->GetMorceauxAjoutes() : 0;
		int32 Suivies = 0;
		int32 Changees = 0;
		int32 CreesFaux = 0;
		int32 DemandesFaux = 0;
		int32 PoliceH = 0;
		int32 PoliceI = 0;
		int32 LumieresAilleurs = 0;
		for (const HotPointT02qReseau::FCompteurs& Debut : Compteurs)
		{
			AHotPointVoiture* Car = Debut.Voiture.Get();
			if (!Car)
			{
				continue;
			}
			++Suivies;
			const HotPointT02qReseau::FCompteurs Fin = HotPointT02qReseau::FCompteurs::De(Car, Debut.bHote);
			Changees += Fin.Pareil(Debut) ? 0 : 1;
			const UHotPointTracesPneus* Tr = Debut.bHote ? TrH : TrI;
			CreesFaux += Fin.Crees == HotPointT02qEffets::ComposantsAttendus(Tr) ? 0 : 1;
			DemandesFaux += Fin.Demandes == HotPointT02qEffets::ComposantsDemandesAttendus(Tr) ? 0 : 1;
			const bool bPoliceIA = Fin.Lumieres == 2 * UHotPointEffetsVoiture::NombreGyrophares && Fin.Halos == UHotPointEffetsVoiture::NombreHalos;
			PoliceH += bPoliceIA && Debut.bHote ? 1 : 0;
			PoliceI += bPoliceIA && !Debut.bHote ? 1 : 0;
			LumieresAilleurs += !bPoliceIA && (Fin.Lumieres != 0 || Fin.Halos != 0) ? 1 : 0;
		}
		Ecrire(FString::Printf(TEXT("tampon et composants (point de vigilance 6, remarque [4.6]) : tampon au plus %d chez l'invité, %d chez l'hôte (capacité %d = trace_morceaux : %s), %d et %d morceaux ajoutés en tout ; %d voitures suivies sur les deux machines (comptes pris %.0f s après le début du turbo), %d changée(s) depuis ; composants Niagara créés : %d écart(s) à l'attendu (%d par voiture), demandés : %d écart(s) (%d par voiture) ; projecteurs et halos posés une fois : %d polices IA chez l'hôte, %d chez l'invité, %d autre(s) voiture(s) avec des lumières"),
			TamponMaxI, TamponMaxH, L.trace_morceaux, bTamponBorne ? TEXT("oui") : TEXT("NON"), AjoutesI, AjoutesH, Suivies, CompteursApresS, Changees, CreesFaux, HotPointT02qEffets::ComposantsAttendus(TrI),
			DemandesFaux, HotPointT02qEffets::ComposantsDemandesAttendus(TrI), PoliceH, PoliceI, LumieresAilleurs));
		if (!FApp::CanEverRender())
		{
			Ecrire(TEXT("composants Niagara : machine sans rendu (NullRHI) : le moteur n'en crée aucun ; ici les comptes logiques (demandés, projecteurs, halos) ; les composants Niagara eux-mêmes se vérifient avec lancer_tests -Editeur, après les assets de la tâche 5 (tâche de l'éditeur)"));
		}
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.6] le tampon des traces ne dépasse jamais trace_morceaux (%d) : au plus %d chez l'invité, %d chez l'hôte, à chaque image"), L.trace_morceaux, TamponMaxI, TamponMaxH),
			bTamponBorne && TamponMaxI <= L.trace_morceaux && TamponMaxH <= L.trace_morceaux && TrH && TrI);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.6] le tampon de chaque machine en a fait le tour (plus de %d morceaux ajoutés : %d invité, %d hôte)"), L.trace_morceaux, AjoutesI, AjoutesH),
			AjoutesI > L.trace_morceaux && AjoutesH > L.trace_morceaux);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.6] les %d voitures, sur les deux machines : rien de créé après la première seconde (composants Niagara créés et demandés, projecteurs, halos)"), 2 * (Autres + 2)),
			bCompteursPris && Suivies == 2 * (Autres + 2) && Changees == 0);
		Test->TestTrue(TEXT("Réseau effets : [4.6] composants Niagara gardés par voiture : créés = attendus (aucun sans rendu), demandés = attendus"), CreesFaux == 0 && DemandesFaux == 0);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : [4.6] projecteurs et halos posés une fois sur les %d polices IA de chaque machine, sur aucune autre voiture"), AutresPolice),
			PoliceH == AutresPolice && PoliceI == AutresPolice && LumieresAilleurs == 0);
		// le bilan, avec les lignes de la conclusion
		const FString Dossier = HotPointT02qVues::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Bilan, *(Dossier / TEXT("reseau.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : coût : les effets des 15 voitures à moins de %.0f ms par image en moyenne chez l'invité (%.4f ms) et chez l'hôte (%.4f ms)"), CoutMaxMs, CoutMoyenI, CoutMoyenH),
			ImagesCoutI > 0 && ImagesCoutH > 0 && CoutMoyenI >= 0.0 && CoutMoyenI < CoutMaxMs && CoutMoyenH >= 0.0 && CoutMoyenH < CoutMaxMs);
		// relecture, tâche 6 : aussi image par image, au 99e centile (après 15 s de partie) ; le plus grand est noté (question au QG : la fiche
		// dit « 1 ms par image » : en moyenne ou à chaque image ?)
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : coût : au 99e centile, moins de %.0f ms par image chez l'invité (%.4f ms ; au plus %.4f) et chez l'hôte (%.4f ms ; au plus %.4f)"), CoutMaxMs,
			CoutCentileI, CoutPlusI, CoutCentileH, CoutPlusH), CoutCentileI >= 0.0 && CoutCentileI < CoutMaxMs && CoutCentileH >= 0.0 && CoutCentileH < CoutMaxMs);
		// relecture, tâche 6 : le flash pour le joueur de cette machine seulement
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : flash : la voiture de l'invité redevenue civile, une police IA à %.0f m : chez l'invité, son modificateur du flash applique ForceFlash(distance) (%.4f ; %.4f) à %.2f près"),
			FlashInviteCm / 100.0, FlashForceI, FlashViseeI, FlashTolerance),
			bFlashInviteLance && bFlashInviteMesure && bInviteCivileI && bFlashAppliqueI && FlashForceI > 0.0 && FMath::Abs(FlashForceI - FlashViseeI) <= FlashTolerance
			&& FMath::Abs(FlashDistanceI - FlashInviteCm) <= 300.0);
		Test->TestTrue(FString::Printf(TEXT("Réseau effets : flash : chez l'hôte, le contrôleur de l'invité n'a pas de modificateur du flash, la voiture de l'invité ne calcule aucun flash (%.4f)"), FlashForceInviteH),
			bFlashInviteMesure && bControleurInviteH && !bFlashControleurInviteH && FlashForceInviteH == 0.0);
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureH;
	TWeakObjectPtr<AHotPointVoiture> CopieH;
	TWeakObjectPtr<AHotPointVoiture> VoitureInvite;
	TArray<TWeakObjectPtr<AHotPointVoiture>> AutresH;
	bool bPret = false;
	bool bEchec = false;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEssai = 0.0;
	double DebutPhase = 0.0;
	HotPointT02qReseau::EPhase Phase = HotPointT02qReseau::EPhase::Copies;
	bool bTurboVuI = false;
	double NiveauTurboMaxI = 0.0;
	bool FlammeVueI = false;
	bool bGlisse = false;
	double DebutGlisse = 0.0;
	bool FumeeVueI = false;
	double CrissementMaxI = 0.0;
	double LisseMaxI = 0.0;
	double RotationMaxI = 0.0;
	double RotationEcartMaxI = 0.0;
	int32 RotationHorsI = 0;
	int32 RotationMesuresI = 0;
	int32 ImagesGlisseI = 0;
	int32 ImagesAuSolI = 0;
	int32 ImagesCrissI = 0;
	int32 CoupuresAvantI = 0;
	int32 CoupuresGlisseI = 0;
	double VitesseActeurMaxI = 0.0;
	double VitesseCorpsMaxI = 0.0;
	double PasMaxI = 0.0;
	double DeltaMaxI = 0.0;
	FVector PlaceI = FVector::ZeroVector;
	bool bPlaceI = false;
	int32 MorceauxAvantI = 0;
	int32 MorceauxVusI = 0;
	int32 EssaiChoc = 0;
	bool bEtincellesI = false;
	bool bCoutDebute = false;
	double CoutMoyenI = -1.0;
	double CoutMoyenH = -1.0;
	int32 ImagesCoutI = 0;
	int32 ImagesCoutH = 0;
	int32 VoituresVuesI = 0;
	int32 EffetsVusI = 0;
	int32 GyrophareVusI = 0;
	TArray<FString> Bilan;
	/** La ligne DEFAUT de Data/Effets.csv, lue par l'essai */
	FHotPointLigneEffets L;
	/** [4.7] [4.3] La voiture de police de l'invité (chez l'hôte) ; gyrophares chez l'hôte ; ce que montre la voiture de l'invité ; flash */
	TWeakObjectPtr<AHotPointVoiture> VoitureInviteH;
	int32 GyrophareVusH = 0;
	bool bInvitePoliceI = false;
	bool bInviteGyrophareI = false;
	bool bInviteGyrophareH = false;
	double FlashMaxH = 0.0;
	double DistanceInviteMinH = 1.e12;
	bool bFlashH = false;
	bool bFlashI = false;
	/** [4.6] Tampons : le plus grand vu à chaque image, borné ; morceaux ajoutés au début de la glissade des 13 ; comptes des voitures */
	int32 TamponMaxH = 0;
	int32 TamponMaxI = 0;
	bool bTamponBorne = true;
	int32 AjoutesTamponH = 0;
	int32 AjoutesTamponI = 0;
	bool bTamponLance = false;
	bool bCompteursPris = false;
	TArray<HotPointT02qReseau::FCompteurs> Compteurs;
	/** Relecture, tâche 6 : la fumée de la copie en marche pour le moteur chez l'invité ; la voiture de l'invité arrêtée suivie (turbo, glissade) */
	bool FumeeNiagaraVueI = false;
	int32 InviteMorceauxDebut = -1;
	int32 InviteEcarts = 0;
	int32 InviteMesures = 0;
	/** Point de vigilance 5 chez l'invité (relecture, tâche 6) : la copie de l'hôte reposée par R */
	bool bSautSuivi = false;
	bool bSautControle = false;
	FVector SautAncienne = FVector::ZeroVector;
	FVector SautNouvelle = FVector::ZeroVector;
	int32 SautCoupuresAvant = 0;
	int32 SautAjoutesAvant = 0;
	bool bSautFumeeAvant = false;
	int32 SautImages = 0;
	int32 SautImageVue = -1;
	int32 SautImageCoupure = -1;
	bool bSautFumeeALaCoupure = false;
	int32 SautEntre = -1;
	int32 SautApres = 0;
	int32 SautLus = 0;
	/** Relecture, tâche 6 : coût au 99e centile et le plus grand */
	double CoutCentileI = -1.0;
	double CoutCentileH = -1.0;
	double CoutPlusI = -1.0;
	double CoutPlusH = -1.0;
	/** Relecture, tâche 6 : le flash pour le joueur de cette machine seulement (voiture de l'invité civile, une police IA devant elle) */
	TWeakObjectPtr<AHotPointVoiture> PoliceFlash;
	bool bFlashInviteLance = false;
	bool bFlashInviteMesure = false;
	bool bInviteCivileI = false;
	bool bFlashAppliqueI = false;
	double FlashDistanceI = -1.0;
	double FlashForceI = -1.0;
	double FlashViseeI = -1.0;
	bool bControleurInviteH = false;
	bool bFlashControleurInviteH = true;
	double FlashForceInviteH = -1.0;
	/** Diagnostic de la glissade des 13 (chez l'hôte) */
	double TamponCrissMax = 0.0;
	double TamponKmhMax = 0.0;
	int32 TamponRouesMin = 4;
	int32 TamponValides = 0;
	int32 TamponMesures = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02qReseauTest, "HotPoint.T02q.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02qReseauTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02qReseau;
	// la conduite neuve au départ ; l'outil d'essai demandé dans les deux parties (les gyrophares de la police IA d'essai) ; rendus par
	// FHotPointT02qRemettreCarte
	AHotPointVoiture::ForcerModePourEssai(true, EHotPointModeConduite::Poursuite);
	UHotPointTourEssai::ForcerPourEssai(true);
	if (!HotPointT02qEffets::CreerMonde(this, true))
	{
		AHotPointVoiture::ForcerModePourEssai(false);
		UHotPointTourEssai::ForcerPourEssai(false);
		return false;
	}
	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité (comme HotPoint.T02p.Reseau)
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = RetardParSensMs;
	Emulation.OutPackets.MaxLatency = RetardParSensMs;
	Emulation.OutPackets.PacketLossPercentage = PertesPct;
	Emulation.InPackets.MinLatency = RetardParSensMs;
	Emulation.InPackets.MaxLatency = RetardParSensMs;
	Emulation.InPackets.PacketLossPercentage = PertesPct;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	// le temps réel (l'émulation du réseau compte en temps réel)
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qReseauCommande(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02qRemettreCarte(TWeakObjectPtr<AWorldSettings>(), TSubclassOf<AGameModeBase>()));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
