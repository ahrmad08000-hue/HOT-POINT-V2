// Essais automatiques de la tâche T02p : la conduite de poursuite (conduite neuve écrite par nous) et les IA d'essai.
//   HotPoint.T02p.Tables : les deux tableaux de réglages, Data/ConduitePoursuite.csv (ligne DEFAUT) et Data/PiloteIA.csv (lignes
//                          POLICE et BANDIT) : chacun se lit sans problème, ses colonnes sont exactement les champs de sa structure,
//                          en minuscules, des nombres seulement ; les chiffres de GAME_DESIGN.md §16 (turbo : vide en 5 s, plein
//                          en 10 s) y sont.
//   HotPoint.T02p.Logique.* : le calcul de la conduite (FHotPointConduitePoursuite), sans monde, avec la ligne DEFAUT : le volant
//                          (Volant), le turbo (Turbo), la poussée (Poussee), la rotation visée (Rotation), un pas complet (Pas) ;
//                          chaque seuil suit le chiffre du CSV qu'il vérifie (la fiche donne la valeur DEFAUT entre parenthèses) ;
//                          et les pédales du pilote commun (Pedales, FHotPointSuiviChemin, ligne POLICE) : sur une ligne droite, près
//                          de la vitesse visée, les 5 km/h d'hystérésis tiennent aussi quand le chemin est refait à chaque image
//                          (comme le « droit sur » des IA), et Reinitialiser remet le gaz.
//   HotPoint.T02p.Plat.30 / .60 / .144 : la conduite neuve dans la voiture (AHotPointVoiture), sur un sol plat de 2 km créé par l'essai
//                          (comme HotPoint.T02z.Plat), le jeu à 30, 60 ou 144 images par seconde (la physique reste à 60 pas par
//                          seconde) : posée en mode poursuite sur ses 4 roues, la caisse à 55 cm, personne au volant ; le joueur monte
//                          (caméra 20/20) ; à 150 km/h tout droit, bascule vers la conduite du pack puis retour (F7) : ni saut, ni
//                          roulis, la vitesse gardée. Puis les « Chiffres visés » de la fiche (tâche 4) : 0-100, pointe, turbo, 0-100 turbo (T02u),
//                          virage à 60, gaz et volant à 120, frein à main à 70, touche R en glissade (gaz et turbo tenus : dès la
//                          première photo du pas à la nouvelle place, turbo plein et roues droites ; relancée tout
//                          droit sans touche, sans glisse ; aucun bond), bordure à 150, saut, toit, choc de côté, garée en pente ; enfin
//                          « mêmes chiffres » : le 0-100 et la glisse de « gaz-volant 120 » comparés à ceux des autres cadences (même
//                          compilation, même CSV : Saved/Claude/T02p/plat_chiffres_<cadence>.txt).
//   HotPoint.T02p.Rues : la grille des rues de L_Ville (FHotPointRuesVille, HotPointRuesVille.inl écrit par
//                          Tools/poursuite/grille_rues.py), sans monde : le départ du tour est roulable, le centre d'un immeuble ne
//                          l'est pas ; un chemin du départ du tour à la grande rue existe, ne passe que par des cases roulables, fait
//                          moins de 1,6 fois la distance à vol d'oiseau et se calcule en moins de 20 ms ; un point du trottoir
//                          s'accroche à la chaussée à 12 m au plus ; les cases au hasard sont de la chaussée dégagée, atteignable.
//   HotPoint.T02p.Ville.30 / .60 / .144 : sur L_Ville, le tour d'essai posé (UHotPointTourEssai, comme HotPoint.T02z.Ville) ; la voiture
//                          du tour en mode poursuite, le joueur au volant, conduite par le pilote qui suit un chemin (FHotPointSuiviChemin,
//                          ligne POLICE de Data/PiloteIA.csv) sur le fil du tour : le tour fini, les 4 roues au sol au moins 90 % des
//                          images, l'écart au tracé 8 m au plus, la retombée du tremplin à moins de 15° ; puis la touche R (au départ,
//                          sur ses roues). Trace du tour : Saved/Claude/T02p/ville_trace_<cadence>.csv.
//   HotPoint.T02p.Poursuite.Rattrape / .Fuite / .Coincee : sur L_Ville, les IA d'essai (UHotPointPoursuiteEssai, FHotPointPiloteIA) :
//                          Rattrape : le joueur suit le fil du tour à 90 km/h au plus, 2 polices IA posées 80 m derrière : en 60 s au
//                          plus, une police à moins de 15 m et au moins un choc police → voiture du joueur ; Fuite : un bandit IA et une
//                          police IA (posés par les fonctions des touches B et F8), 45 s : jamais plus de 4 s sous 3 km/h, vitesse
//                          moyenne d'au moins 50 km/h, au plus 5 chocs contre le décor au-dessus de 30 km/h ; Coincee (point de
//                          vigilance 4) : une police IA posée nez contre un mur à 2 m : en 6 s au plus, à plus de 8 m du mur, aucune
//                          remise tant que le joueur est à moins de 60 m et la voit (au moins 90 % des images) ; puis enfermée par 4
//                          murets de l'essai plus longtemps que bloque_teleport_s : sous les yeux du joueur, remises refusées, aucune
//                          remise ; le joueur posé loin (plus de 60 m), une seule remise, en 3 s au plus. Traces :
//                          Saved/Claude/T02p/poursuite_<essai>.csv (Coincée : aussi poursuite_coincee_enfermee.csv).
//   HotPoint.T02p.Choc : sur L_Ville, deux voitures face à face, décalées, à 50 km/h l'une dans l'autre : un seul OnChoc par voiture
//                          dans les 0,25 s, vitesse relative de 45 à 55 km/h ; puis moteur cassé + gaz : aucune accélération, le volant
//                          tourne encore ; réparé, elle repart.
//   HotPoint.T02p.Reseau : hôte + invité dans un seul programme (retard 50 ms par sens, 1 % de pertes, comme HotPoint.T02z.Reseau
//                          mais avec la conduite de départ normale : la neuve), sur un sol plat de 2 km créé par l'essai ; l'invité monte
//                          et conduit : « mode répliqué » (point de vigilance 5 : il voit la conduite neuve ; F7 et F8 enfoncées chez lui
//                          ne changent rien, ni sur le serveur ni chez lui, ses outils d'essai restent inertes) ; « vitesse » (plein gaz
//                          + turbo jusqu'à 180 km/h ou 25 s) ; « slalom » (volant alterné toutes les 1 s pendant 6 s à 100 km/h) ;
//                          « arrêt » (sa voiture à moins de 30 cm et 3° de celle du serveur) ; enfin sa voiture suit le mode du serveur
//                          (pack, puis neuve). Toute la partie : aucune téléportation chez l'invité (saut d'une image sous max(300 cm,
//                          2 × vitesse × durée de l'image)), le tableau reçu (turbo identique des deux côtés à 2 % près, régime au-dessus
//                          de 2 000) ; le serveur décide : chaque fois que le serveur calcule un régime au-dessus de 2 000, la copie de
//                          l'invité a fait son pas (ressorts : roues au sol) sans jamais calculer la conduite (régime, charge et rapport
//                          gardent leur valeur de départ). Trace : Saved/Claude/T02p/reseau_trace.csv.
// Tous les noms de ce fichier commencent par HotPointT02p / FHotPointT02p : la compilation « unity » mélange les fichiers d'essai.
// Aucun essai n'écrit de .uasset, de .umap ni de CSV de Data/ ; les mesures vont dans Saved/Claude/T02p/.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointFoule.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "HotPoint.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Poursuite/HotPointPiloteIA.h"
#include "Vehicles/Poursuite/HotPointPoursuiteEssai.h"
#include "Vehicles/Poursuite/HotPointRuesVille.h"
#include "Vehicles/Poursuite/HotPointSuiviChemin.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"
#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"
#include "Vehicles/Voiture/HotPointProfilPoursuite.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "DVKVehicleComponent.h"
#include "DVKVehicleDataAsset.h"

namespace HotPointT02p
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

	/** Une mesure : au journal (ligne « T02p … », reprise par Tools/lancer_tests.ps1 -Motif) et dans le rapport de l'essai */
	static void Ecrire(FAutomationTestBase& Essai, const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p %s"), *Texte);
		Essai.AddInfo(Texte);
	}

	/** Les pas des essais Logique : le jeu à 30, 60 et 144 images par seconde (la référence est 1/60) */
	static const float PasLogique[3] = { 1.f / 30.f, 1.f / 60.f, 1.f / 144.f };
	static const int32 ImagesLogique[3] = { 30, 60, 144 };

	/** La ligne DEFAUT de Data/ConduitePoursuite.csv : les essais Logique en suivent les chiffres */
	static bool ReglagesDefaut(FAutomationTestBase& Essai, FHotPointLigneConduitePoursuite& L)
	{
		return Essai.TestTrue(TEXT("La ligne DEFAUT de Data/ConduitePoursuite.csv se lit"), HotPointTableConduitePoursuite::Trouver(L));
	}

	/**
	 * Le volant part de Depart, la touche demande Cible, à la vitesse Kmh, par pas de Dt : l'instant où il passe Seuil [s] ; -1 s'il ne
	 * le passe pas en 2 s. Dans le pas où il le passe, l'instant exact est cherché par dichotomie sur la durée du pas (le volant peut
	 * s'arrêter sur la touche au milieu d'un pas : une interpolation en ligne droite serait fausse) ; les pas d'avant sont ceux de Dt,
	 * si bien qu'une loi qui dépendrait de la durée du pas donnerait des temps différents à 30, 60 et 144 images par seconde.
	 */
	static float TempsVolant(float Depart, float Cible, float Kmh, float Dt, float Seuil, const FHotPointLigneConduitePoursuite& L)
	{
		const bool bMonte = Seuil > Depart;
		auto Passe = [bMonte, Seuil](float Valeur) { return bMonte ? Valeur >= Seuil : Valeur <= Seuil; };
		float Volant = Depart;
		for (int32 Pas = 0; Pas * Dt < 2.f; ++Pas)
		{
			const float Avant = Volant;
			Volant = HotPointPoursuiteCalcul::VolantSuivant(Volant, Cible, Kmh, Dt, L);
			if (Passe(Volant))
			{
				float Bas = 0.f, Haut = Dt;
				for (int32 Coupe = 0; Coupe < 30; ++Coupe)
				{
					const float Milieu = 0.5f * (Bas + Haut);
					(Passe(HotPointPoursuiteCalcul::VolantSuivant(Avant, Cible, Kmh, Milieu, L)) ? Haut : Bas) = Milieu;
				}
				return static_cast<float>(Pas) * Dt + Haut;
			}
		}
		return -1.f;
	}

	/** Le volant après Duree secondes (Depart, touche Cible, vitesse Kmh) */
	static float VolantApres(float Depart, float Cible, float Kmh, float Dt, float Duree, const FHotPointLigneConduitePoursuite& L)
	{
		float Volant = Depart;
		for (int32 Pas = 0; Pas * Dt < Duree; ++Pas)
		{
			Volant = HotPointPoursuiteCalcul::VolantSuivant(Volant, Cible, Kmh, Dt, L);
		}
		return Volant;
	}

	/**
	 * Une voiture posée sur un sol plat, immobile, ses 4 sondes touchées à DistanceCm de leur attache ; le corps est celui que la
	 * voiture donnera au pas (centre de masse abaissé de centre_masse_bas_cm, inertie d'une boîte pleine aux dimensions du CSV).
	 */
	static FHotPointCorpsPoursuite CorpsPose(const FHotPointConduitePoursuite& Conduite, const FHotPointLigneConduitePoursuite& L, float DistanceCm, FHotPointSolRoue (&Sols)[4])
	{
		// le sol en z = 0 : l'attache de chaque roue est à DistanceCm + rayon de la sphère au-dessus du point touché
		const double HauteurCm = DistanceCm + Conduite.RayonSondeCm() - Conduite.AttacheLocale(0).Z;
		FHotPointCorpsPoursuite Corps;
		Corps.Transform = FTransform(FVector(0.0, 0.0, HauteurCm));
		Corps.MasseKg = L.masse_kg;
		Corps.CentreMasseMonde = Corps.Transform.GetLocation() - FVector(0.0, 0.0, L.centre_masse_bas_cm);
		const double A = 2.0 * L.demi_longueur_cm, B = 2.0 * L.demi_largeur_cm, C = 2.0 * L.demi_hauteur_cm;
		Corps.InertieLocaleKgCm2 = FVector(B * B + C * C, A * A + C * C, A * A + B * B) * (L.masse_kg * L.echelle_inertie / 12.0);
		for (int32 Roue = 0; Roue < 4; ++Roue)
		{
			Sols[Roue].bTouche = true;
			Sols[Roue].DistanceCm = DistanceCm;
			Sols[Roue].NormaleMonde = FVector::UpVector;
			Sols[Roue].PointMonde = Corps.Transform.TransformPosition(Conduite.AttacheLocale(Roue)) - FVector(0.0, 0.0, DistanceCm + Conduite.RayonSondeCm());
		}
		return Corps;
	}
}

// ============================================================================================================
// Tâche 1 : les réglages (Data/ConduitePoursuite.csv, Data/PiloteIA.csv)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pTablesTest, "HotPoint.T02p.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;

	// ---- la conduite : une ligne, DEFAUT ----
	FHotPointLigneConduitePoursuite L;
	if (TestTrue(TEXT("DEFAUT existe"), HotPointTableConduitePoursuite::Trouver(L)))
	{
		TestEqual(TEXT("masse_kg = 1300"), L.masse_kg, 1300.f);
		TestEqual(TEXT("Turbo : jauge vide en 5 s (GAME_DESIGN §16)"), L.turbo_vidage_s, 5.f);
		TestEqual(TEXT("Turbo : jauge pleine en 10 s (GAME_DESIGN §16)"), L.turbo_recharge_s, 10.f);
	}
	TestEqual(TEXT("La ligne de la conduite s'appelle DEFAUT"), HotPointTableConduitePoursuite::NomLigne(), FName(TEXT("DEFAUT")));
	// 29/11 : la conduite d'avant la reprise (F12 au volant), copie du 20/20 du 13/11 : 240 km/h, drift sans borne
	FHotPointLigneConduitePoursuite Avant;
	if (TestTrue(TEXT("AVANT_2911 existe"), HotPointTableConduitePoursuite::Trouver(HotPointTableConduitePoursuite::NomLigneAvant(), Avant)))
	{
		TestEqual(TEXT("AVANT_2911 : 240 km/h"), Avant.vitesse_max_kmh, 240.f);
		TestTrue(TEXT("AVANT_2911 : même masse que DEFAUT"), Avant.masse_kg == L.masse_kg);
	}

	// ---- les IA d'essai : POLICE et BANDIT ----
	FHotPointLignePiloteIA Police, Bandit;
	TestTrue(TEXT("POLICE existe dans PiloteIA"), HotPointTablePiloteIA::Trouver(TEXT("POLICE"), Police));
	if (TestTrue(TEXT("BANDIT existe dans PiloteIA"), HotPointTablePiloteIA::Trouver(TEXT("BANDIT"), Bandit)))
	{
		TestEqual(TEXT("Le bandit ne percute jamais (distance_percuter_m = 0)"), Bandit.distance_percuter_m, 0.f);
	}

	// ---- chaque CSV : lecture sans problème, colonnes = champs ----
	VerifierCsv(*this, TEXT("ConduitePoursuite"), HotPointTableConduitePoursuite::CheminCsv(), FHotPointLigneConduitePoursuite::StaticStruct());
	VerifierCsv(*this, TEXT("PiloteIA"), HotPointTablePiloteIA::CheminCsv(), FHotPointLignePiloteIA::StaticStruct());

	return true;
}

// ============================================================================================================
// Tâche 2 : le calcul de la conduite (FHotPointConduitePoursuite), sans monde
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiqueVolantTest, "HotPoint.T02p.Logique.Volant", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiqueVolantTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}

	// les temps à 60 images par seconde : la référence des autres
	float Reference[4] = { 0.f, 0.f, 0.f, 0.f };
	for (int32 Variante : { 1, 0, 2 })
	{
		const float Dt = PasLogique[Variante];
		const FString Nom = FString::Printf(TEXT("Volant à %d i/s"), ImagesLogique[Variante]);
		// de 0 à fond à 20 km/h (DEFAUT : 0,99 en 0,13 s au plus) ; d'un côté à l'autre (0,15 s) ; touche lâchée, retour à 0 (0,11 s) ;
		// à 200 km/h, de 0 à fond (0,20 s ± 0,02)
		const float Temps[4] = {
			TempsVolant(0.f, 1.f, 20.f, Dt, 0.99f, L),
			TempsVolant(-1.f, 1.f, 20.f, Dt, 0.99f, L),
			TempsVolant(1.f, 0.f, 20.f, Dt, 0.01f, L),
			TempsVolant(0.f, 1.f, 200.f, Dt, 0.99f, L)
		};
		Ecrire(*this, FString::Printf(TEXT("Logique : %s : à fond %.3f s ; inversion %.3f s ; retour %.3f s ; à fond à 200 km/h %.3f s"), *Nom, Temps[0], Temps[1], Temps[2], Temps[3]));
		TestTrue(FString::Printf(TEXT("%s : de 0 à 0,99 à 20 km/h en %.3f s (au plus %.2f s)"), *Nom, Temps[0], L.volant_entree_lent_s + 0.01f), Temps[0] >= 0.f && Temps[0] <= L.volant_entree_lent_s + 0.01f);
		TestTrue(FString::Printf(TEXT("%s : de -1 à 0,99 en %.3f s (au plus %.2f s)"), *Nom, Temps[1], L.volant_inversion_s + 0.01f), Temps[1] >= 0.f && Temps[1] <= L.volant_inversion_s + 0.01f);
		TestTrue(FString::Printf(TEXT("%s : retour de 1 à 0,01 en %.3f s (au plus %.2f s)"), *Nom, Temps[2], L.volant_retour_s + 0.01f), Temps[2] >= 0.f && Temps[2] <= L.volant_retour_s + 0.01f);
		TestTrue(FString::Printf(TEXT("%s : de 0 à 0,99 à 200 km/h en %.3f s (%.2f s ± 0,02)"), *Nom, Temps[3], L.volant_entree_rapide_s), FMath::Abs(Temps[3] - L.volant_entree_rapide_s) <= 0.02f);
		if (Variante == 1)
		{
			FMemory::Memcpy(Reference, Temps, sizeof(Reference));
		}
		else
		{
			for (int32 Mesure = 0; Mesure < 4; ++Mesure)
			{
				TestTrue(FString::Printf(TEXT("%s : mesure %d à un pas près de celle à 60 i/s (%.3f s contre %.3f s)"), *Nom, Mesure, Temps[Mesure], Reference[Mesure]), FMath::Abs(Temps[Mesure] - Reference[Mesure]) <= Dt);
			}
		}
		// le volant arrive où la touche le demande, sans le dépasser
		TestEqual(FString::Printf(TEXT("%s : à fond après 1 s"), *Nom), VolantApres(-1.f, 1.f, 20.f, Dt, 1.f, L), 1.f);
		TestEqual(FString::Printf(TEXT("%s : au milieu après 1 s"), *Nom), VolantApres(1.f, 0.f, 120.f, Dt, 1.f, L), 0.f);
		TestEqual(FString::Printf(TEXT("%s : à mi-course après 1 s (touche à 0,5)"), *Nom), VolantApres(-1.f, 0.5f, 120.f, Dt, 1.f, L), 0.5f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiqueTurboTest, "HotPoint.T02p.Logique.Turbo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiqueTurboTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}

	for (int32 Variante = 0; Variante < 3; ++Variante)
	{
		const float Dt = PasLogique[Variante];
		// actif depuis plein : vide (0) après turbo_vidage_s (DEFAUT : 5 s ± 0,05)
		float Turbo = 1.f;
		int32 Pas = 0;
		while (Turbo > 0.f && Pas * Dt < 60.f)
		{
			Turbo = HotPointPoursuiteCalcul::TurboSuivant(Turbo, true, Dt, L);
			++Pas;
		}
		const float Vidage = Pas * Dt;
		// inactif depuis vide : plein (1) après turbo_recharge_s (DEFAUT : 10 s ± 0,05)
		Turbo = 0.f;
		Pas = 0;
		while (Turbo < 1.f && Pas * Dt < 60.f)
		{
			Turbo = HotPointPoursuiteCalcul::TurboSuivant(Turbo, false, Dt, L);
			++Pas;
		}
		const float Recharge = Pas * Dt;
		Ecrire(*this, FString::Printf(TEXT("Logique : turbo à %d i/s : vide en %.3f s, plein en %.3f s"), ImagesLogique[Variante], Vidage, Recharge));
		TestTrue(FString::Printf(TEXT("Turbo à %d i/s : vide en %.3f s (%.1f s ± 0,05)"), ImagesLogique[Variante], Vidage, L.turbo_vidage_s), FMath::Abs(Vidage - L.turbo_vidage_s) <= 0.05f);
		TestTrue(FString::Printf(TEXT("Turbo à %d i/s : plein en %.3f s (%.1f s ± 0,05)"), ImagesLogique[Variante], Recharge, L.turbo_recharge_s), FMath::Abs(Recharge - L.turbo_recharge_s) <= 0.05f);
	}

	// jamais hors de [0, 1], quoi qu'on lui donne
	bool bDansLesBornes = true;
	for (const float Depart : { -0.5f, 0.f, 0.3f, 1.f, 1.5f })
	{
		for (const float Dt : { 0.f, 0.001f, 1.f / 60.f, 3.f, 100.f })
		{
			for (const bool bActif : { false, true })
			{
				const float Suivant = HotPointPoursuiteCalcul::TurboSuivant(Depart, bActif, Dt, L);
				bDansLesBornes &= Suivant >= 0.f && Suivant <= 1.f;
			}
		}
	}
	TestTrue(TEXT("TurboSuivant reste dans [0, 1]"), bDansLesBornes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiquePousseeTest, "HotPoint.T02p.Logique.Poussee", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiquePousseeTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	using namespace HotPointPoursuiteCalcul;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}
	const float Poids = L.masse_kg * 9.81f;
	const float VMax = L.vitesse_max_kmh / 3.6f;
	// T02u : le turbo double la poussée (turbo_bonus_pct) et garde sa propre pointe (turbo_pointe_pct)
	const float Bonus = 1.f + L.turbo_bonus_pct / 100.f;
	const float VMaxTurbo = VMax * (1.f + L.turbo_pointe_pct / 100.f);

	// au départ : acceleration_depart_g (DEFAUT : 0,85 × 1300 × 9,81 N ± 1 % ; la fiche disait 0,95, réglé à la tâche 4)
	const float Depart = PousseeN(0.f, 1.f, false, L);
	TestTrue(FString::Printf(TEXT("Poussée au départ %.0f N (%.0f N ± 1 %%)"), Depart, L.acceleration_depart_g * Poids), FMath::Abs(Depart - L.acceleration_depart_g * Poids) <= 0.01f * L.acceleration_depart_g * Poids);
	TestEqual(TEXT("Gaz lâché : aucune poussée"), PousseeN(0.f, 0.f, false, L), 0.f);
	TestTrue(TEXT("Demi-gaz : demi-poussée"), FMath::IsNearlyEqual(PousseeN(10.f, 0.5f, false, L), 0.5f * PousseeN(10.f, 1.f, false, L), 1.f));

	// au-delà du point où la puissance limite (puissance / poussée du départ) : décroissante jusqu'à la pointe
	const float VPuissance = L.puissance_kw * 1000.f / (L.acceleration_depart_g * Poids);
	bool bDecroissante = true;
	float Avant = PousseeN(VPuissance * 1.01f, 1.f, false, L);
	for (float V = VPuissance * 1.01f + 0.25f; V < VMax; V += 0.25f)
	{
		const float Poussee = PousseeN(V, 1.f, false, L);
		bDecroissante &= Poussee < Avant;
		Avant = Poussee;
	}
	TestTrue(FString::Printf(TEXT("Poussée décroissante de %.0f km/h (la puissance limite) à %.0f km/h"), VPuissance * 3.6f, L.vitesse_max_kmh), bDecroissante);

	// nulle à la vitesse de pointe et au-delà, pas avant
	TestTrue(FString::Printf(TEXT("Poussée encore là à 98 %% de la pointe (%.0f N)"), PousseeN(VMax * 0.98f, 1.f, false, L)), PousseeN(VMax * 0.98f, 1.f, false, L) > 0.f);
	TestTrue(FString::Printf(TEXT("Poussée nulle à %.0f km/h"), L.vitesse_max_kmh), PousseeN(VMax, 1.f, false, L) <= 1e-3f);
	TestTrue(TEXT("Poussée nulle au-delà de la pointe"), PousseeN(VMax + 10.f, 1.f, false, L) <= 1e-3f && PousseeN(VMax * 2.f, 1.f, false, L) <= 1e-3f);

	// turbo : ×2,2 à toutes les vitesses (DEFAUT, T02u), nulle à la pointe (29/11 : la même que sans turbo)
	const float DepartTurbo = PousseeN(0.f, 1.f, true, L);
	TestTrue(FString::Printf(TEXT("Turbo au départ : %.0f N = ×%.2f (± 1 %%)"), DepartTurbo, Bonus), FMath::Abs(DepartTurbo - Bonus * Depart) <= 0.01f * Bonus * Depart);
	// T02u : la poussée du turbo au départ passe sous son plafond d'adhérence en long (sinon le doublement ne se sent pas en ville)
	TestTrue(FString::Printf(TEXT("Turbo au départ : %.2f g sous turbo_adherence_long_g %.2f g"), DepartTurbo / Poids, L.turbo_adherence_long_g),
		DepartTurbo <= L.turbo_adherence_long_g * Poids);
	// 29/11 (conduite rouverte) : le turbo pousse plus fort mais sous le même plafond (turbo_pointe_pct 0 : on ne sème plus la police au turbo)
	TestTrue(FString::Printf(TEXT("Turbo : pointe %.0f km/h, au plus celle sans turbo %.0f km/h (29/11)"), VMaxTurbo * 3.6f, L.vitesse_max_kmh), VMaxTurbo <= VMax + 1e-3f);
	const float Lance = PousseeN(30.f, 1.f, false, L);
	const float LanceTurbo = PousseeN(30.f, 1.f, true, L);
	TestTrue(FString::Printf(TEXT("Turbo à 108 km/h : %.0f N contre %.0f N = ×%.2f (± 1 %%)"), LanceTurbo, Lance, Bonus), FMath::Abs(LanceTurbo - Bonus * Lance) <= 0.01f * Bonus * Lance);
	TestTrue(FString::Printf(TEXT("Turbo : poussée encore là à %.0f km/h"), VMaxTurbo * 3.6f - 1.f), PousseeN(VMaxTurbo - 1.f / 3.6f, 1.f, true, L) > 0.f);
	TestTrue(FString::Printf(TEXT("Turbo : poussée nulle à %.0f km/h et au-delà"), VMaxTurbo * 3.6f), PousseeN(VMaxTurbo, 1.f, true, L) <= 1e-3f && PousseeN(VMaxTurbo + 5.f, 1.f, true, L) <= 1e-3f);

	Ecrire(*this, FString::Printf(TEXT("Logique : poussée au départ %.0f N (turbo %.0f N) ; à 100 km/h %.0f N ; à 200 km/h %.0f N ; la puissance limite dès %.0f km/h"),
		Depart, DepartTurbo, PousseeN(100.f / 3.6f, 1.f, false, L), PousseeN(200.f / 3.6f, 1.f, false, L), VPuissance * 3.6f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiqueRotationTest, "HotPoint.T02p.Logique.Rotation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiqueRotationTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	using namespace HotPointPoursuiteCalcul;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}

	// l'adhérence latérale : constante sous 50 km/h et au-delà de 200 km/h, en ligne droite entre les deux
	TestEqual(TEXT("Adhérence latérale à 20 km/h"), AdherenceLateraleG(20.f, L), L.adherence_lat_g_50);
	TestEqual(TEXT("Adhérence latérale à 50 km/h"), AdherenceLateraleG(50.f, L), L.adherence_lat_g_50);
	TestTrue(TEXT("Adhérence latérale à 125 km/h : au milieu"), FMath::IsNearlyEqual(AdherenceLateraleG(125.f, L), 0.5f * (L.adherence_lat_g_50 + L.adherence_lat_g_200), 1e-4f));
	TestEqual(TEXT("Adhérence latérale à 200 km/h"), AdherenceLateraleG(200.f, L), L.adherence_lat_g_200);
	TestEqual(TEXT("Adhérence latérale à 300 km/h"), AdherenceLateraleG(300.f, L), L.adherence_lat_g_200);

	// volant à fond, de 5 à 80 m/s : jamais plus de rotation que l'adhérence ne le permet (rotation × vitesse ≤ adhérence)
	bool bPlafonnee = true, bADroite = true, bSymetrique = true;
	float PirePart = 0.f;
	for (float V = 5.f; V <= 80.f; V += 0.5f)
	{
		const float Rotation = RotationViseeRadS(1.f, V, false, L);
		const float Permise = AdherenceLateraleG(V * 3.6f, L) * 9.81f;
		bPlafonnee &= Rotation * V <= Permise + 0.01f;
		bADroite &= Rotation > 0.f;
		bSymetrique &= FMath::IsNearlyEqual(RotationViseeRadS(-1.f, V, false, L), -Rotation, 1e-5f);
		PirePart = FMath::Max(PirePart, Rotation * V / Permise);
	}
	TestTrue(FString::Printf(TEXT("Rotation × vitesse ≤ adhérence latérale de 5 à 80 m/s (au plus %.3f de l'adhérence)"), PirePart), bPlafonnee);
	TestTrue(TEXT("Volant à droite : rotation vers la droite"), bADroite);
	TestTrue(TEXT("Volant à gauche : la même rotation vers la gauche"), bSymetrique);
	TestEqual(TEXT("Volant au milieu : aucune rotation"), RotationViseeRadS(0.f, 20.f, false, L), 0.f);
	TestEqual(TEXT("À l'arrêt : aucune rotation"), RotationViseeRadS(1.f, 0.f, false, L), 0.f);

	// marche arrière : signe inversé
	bool bInversee = true;
	for (float V = 0.5f; V <= 12.f; V += 0.5f)
	{
		bInversee &= RotationViseeRadS(1.f, -V, false, L) < 0.f && FMath::IsNearlyEqual(RotationViseeRadS(1.f, -V, false, L), -RotationViseeRadS(1.f, V, false, L), 1e-5f);
	}
	TestTrue(TEXT("Marche arrière : rotation de signe inversé"), bInversee);

	// frein à main : au moins frein_main_lacet_deg_s dès 10 m/s (DEFAUT : 110°/s)
	bool bFreinMain = true;
	float PireFreinMain = 1000.f;
	for (float V = 10.f; V <= 80.f; V += 0.5f)
	{
		const float Rotation = FMath::RadiansToDegrees(RotationViseeRadS(1.f, V, true, L));
		bFreinMain &= Rotation >= L.frein_main_lacet_deg_s - 0.01f;
		PireFreinMain = FMath::Min(PireFreinMain, Rotation);
	}
	TestTrue(FString::Printf(TEXT("Frein à main : au moins %.0f°/s dès 10 m/s (au moins %.1f°/s mesuré)"), L.frein_main_lacet_deg_s, PireFreinMain), bFreinMain);

	// T02u, l'entrée progressive : à mi-frein à main, la rotation permise est entre les deux plafonds ; 0 et 1 donnent ceux d'avant T02u
	const float SansFm = RotationViseeRadS(1.f, 20.f, 0.f, L), AvecFm = RotationViseeRadS(1.f, 20.f, 1.f, L), MiFm = RotationViseeRadS(1.f, 20.f, 0.5f, L);
	TestTrue(FString::Printf(TEXT("Frein à main à moitié : %.0f°/s entre %.0f et %.0f°/s"), FMath::RadiansToDegrees(MiFm), FMath::RadiansToDegrees(SansFm), FMath::RadiansToDegrees(AvecFm)),
		MiFm > SansFm && MiFm < AvecFm);
	TestTrue(TEXT("Frein à main entier : la rotation d'avant T02u"), FMath::IsNearlyEqual(AvecFm, RotationViseeRadS(1.f, 20.f, true, L)));
	TestTrue(TEXT("Frein à main bornée hors de [0, 1]"), RotationViseeRadS(1.f, 20.f, 2.f, L) == AvecFm && RotationViseeRadS(1.f, 20.f, -1.f, L) == SansFm);

	Ecrire(*this, FString::Printf(TEXT("Logique : rotation visée volant à fond : %.0f°/s à 30 km/h, %.0f°/s à 60 km/h (rayon %.1f m), %.0f°/s à 120 km/h, %.0f°/s à 200 km/h ; au plus %.3f de l'adhérence ; frein à main au moins %.0f°/s"),
		FMath::RadiansToDegrees(RotationViseeRadS(1.f, 30.f / 3.6f, false, L)), FMath::RadiansToDegrees(RotationViseeRadS(1.f, 60.f / 3.6f, false, L)),
		(60.f / 3.6f) / FMath::Max(RotationViseeRadS(1.f, 60.f / 3.6f, false, L), 1e-3f), FMath::RadiansToDegrees(RotationViseeRadS(1.f, 120.f / 3.6f, false, L)),
		FMath::RadiansToDegrees(RotationViseeRadS(1.f, 200.f / 3.6f, false, L)), PirePart, PireFreinMain));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pRelanceTest, "HotPoint.T02p.Logique.Relance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pRelanceTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L)) return false;
	for (const int32 Hz : { 30, 60, 120 })
	{
		FHotPointConduitePoursuite C;
		C.Configurer(L);
		C.Reinitialiser();
		FHotPointSolRoue Sols[4];
		FHotPointCorpsPoursuite Corps = CorpsPose(C, L, 21.f, Sols);
		FHotPointEntreesVoiture T;
		T.Gaz = 1.f;
		auto Avancer = [&](float Kmh, int32 Nombre)
		{
			Corps.VitesseCmS = FVector(Kmh / 0.036, 0., 0.);
			double X = 0.;
			for (int32 I = 0; I < Nombre; ++I) X = C.Pas(Corps, T, Sols, 1.f / Hz, false).Force.X;
			return X;
		};
		const double Normal = Avancer(80.f, Hz);
		T.bNitro = true;
		const double Debut = Avancer(80.f, 1);
		const double Plein = Avancer(80.f, Hz / 4);
		TestTrue(TEXT("Montée de la poussée au déclenchement"), Normal < Debut && Debut < Plein && Plein > Normal * 1.8);
		const float Avant = C.Mesures().Turbo01;
		Avancer(L.vitesse_max_kmh, 1);
		TestTrue(TEXT("À la pointe, le réservoir ne se vide plus"), !C.Mesures().bTurbo && C.Mesures().Turbo01 >= Avant);
		Avancer(L.vitesse_max_kmh * 0.97f, 3);
		TestFalse(TEXT("Pas de pompage près de la pointe"), C.Mesures().bTurbo);
		Avancer(80.f, 1);
		TestTrue(TEXT("Relance après ralentissement"), C.Mesures().bTurbo);
		T.Frein = 1.f;
		Avancer(80.f, 1);
		TestFalse(TEXT("Le frein coupe le turbo"), C.Mesures().bTurbo);
		T.Frein = 0.f;
		T.Gaz = 0.f;
		Avancer(80.f, 1);
		TestFalse(TEXT("Lever le pied coupe sans retard"), C.Mesures().bTurbo);
		T.Gaz = 1.f;
		Avancer(80.f, Hz * 8);
		TestTrue(TEXT("La touche tenue après épuisement laisse recharger"), !C.Mesures().bTurbo && C.Mesures().Turbo01 > 0.25f);
		T.bNitro = false;
		Avancer(80.f, 1);
		T.bNitro = true;
		Avancer(80.f, 1);
		TestTrue(TEXT("Un nouvel appui utilise la recharge"), C.Mesures().bTurbo);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiquePasTest, "HotPoint.T02p.Logique.Pas", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiquePasTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}
	const float Dt = 1.f / 60.f;
	const float Poids = L.masse_kg * 9.81f;
	// la sonde au repos : le poids partagé sur les 4 ressorts (DEFAUT : 32 cm - 1300 × 9,81 / (4 × 29 000) m ≈ 21 cm)
	const float ReposCm = L.longueur_ressort_cm - 100.f * Poids / (4.f * L.raideur_n_m);
	TestTrue(FString::Printf(TEXT("La sonde au repos est à %.1f cm de son attache (la fiche : 21 cm)"), ReposCm), FMath::Abs(ReposCm - 21.f) < 0.5f);

	// ---- immobile sur ses 4 roues, personne au volant : les ressorts portent le poids, aucune poussée ----
	{
		FHotPointConduitePoursuite Conduite;
		Conduite.Configurer(L);
		Conduite.Reinitialiser();
		FHotPointSolRoue Sols[4];
		const FHotPointCorpsPoursuite Corps = CorpsPose(Conduite, L, 21.f, Sols);
		const FHotPointCommandePoursuite Commande = Conduite.Pas(Corps, FHotPointEntreesVoiture(), Sols, Dt, false);
		const float VerticaleN = static_cast<float>(Commande.Force.Z) / 100.f;
		const float HorizontaleN = static_cast<float>(Commande.Force.Size2D()) / 100.f;
		Ecrire(*this, FString::Printf(TEXT("Logique : posée à 21 cm : force verticale %.0f N (poids %.0f N), horizontale %.3f N, couple %.3f N·m, %d roues au sol"),
			VerticaleN, Poids, HorizontaleN, Commande.Couple.Size() / 10000.0, Conduite.Mesures().RouesAuSol));
		TestTrue(FString::Printf(TEXT("Posée : force verticale %.0f N = le poids %.0f N ± 5 %%"), VerticaleN, Poids), FMath::Abs(VerticaleN - Poids) <= 0.05f * Poids);
		TestTrue(FString::Printf(TEXT("Posée, aucune touche : aucune poussée (force horizontale %.3f N)"), HorizontaleN), HorizontaleN < 1.f);
		TestEqual(TEXT("Posée : 4 roues au sol"), Conduite.Mesures().RouesAuSol, 4);
		// les attaches à la hauteur du centre de masse : posée au repos, la boîte reste à 55 cm du sol (caméra 20/20)
		const float CentreBoiteCm = static_cast<float>(Corps.Transform.GetLocation().Z);
		TestTrue(FString::Printf(TEXT("Posée : centre de la boîte à %.1f cm du sol (55 ± 3 cm)"), CentreBoiteCm), FMath::Abs(CentreBoiteCm - 55.f) <= 3.f);
		TestEqual(TEXT("Posée : aucune charge"), Conduite.Mesures().Charge01, 0.f);
		TestFalse(TEXT("Posée : pas de remise sur les roues"), Commande.bRemettreSurRoues);
	}

	// ---- les mêmes entrées sur une copie de joueur (ressorts seuls) : aucune force horizontale ----
	{
		FHotPointConduitePoursuite Conduite;
		Conduite.Configurer(L);
		Conduite.Reinitialiser();
		FHotPointSolRoue Sols[4];
		const FHotPointCorpsPoursuite Corps = CorpsPose(Conduite, L, 21.f, Sols);
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = 1.f;
		Touches.Volant = 1.f;
		FHotPointCommandePoursuite Commande;
		for (int32 Pas = 0; Pas < 30; ++Pas)
		{
			Commande = Conduite.Pas(Corps, Touches, Sols, Dt, true);
		}
		const float VerticaleN = static_cast<float>(Commande.Force.Z) / 100.f;
		TestTrue(FString::Printf(TEXT("Ressorts seuls, gaz et volant : aucune force horizontale (%.4f N)"), Commande.Force.Size2D() / 100.0), Commande.Force.Size2D() <= 1e-3);
		TestTrue(FString::Printf(TEXT("Ressorts seuls : force verticale %.0f N = le poids ± 5 %%"), VerticaleN), FMath::Abs(VerticaleN - Poids) <= 0.05f * Poids);
	}

	// ---- moteur cassé, gaz et turbo à fond : aucune poussée ; le volant tourne encore ----
	{
		FHotPointConduitePoursuite Conduite;
		Conduite.Configurer(L);
		Conduite.Reinitialiser();
		Conduite.DefinirMoteurCasse(true);
		FHotPointSolRoue Sols[4];
		const FHotPointCorpsPoursuite Corps = CorpsPose(Conduite, L, 21.f, Sols);
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = 1.f;
		Touches.bNitro = true;
		Touches.Volant = 1.f;
		float PireN = 0.f;
		bool bTurbo = false;
		for (int32 Pas = 0; Pas < 60; ++Pas)
		{
			const FHotPointCommandePoursuite Commande = Conduite.Pas(Corps, Touches, Sols, Dt, false);
			PireN = FMath::Max(PireN, static_cast<float>(Commande.Force.Size2D()) / 100.f);
			bTurbo |= Conduite.Mesures().bTurbo;
		}
		TestTrue(FString::Printf(TEXT("Moteur cassé + gaz : aucune poussée pendant 1 s (force horizontale au plus %.3f N)"), PireN), PireN < 1.f);
		TestFalse(TEXT("Moteur cassé + Maj : pas de turbo"), bTurbo);
		TestEqual(TEXT("Moteur cassé : aucune charge"), Conduite.Mesures().Charge01, 0.f);
		TestTrue(FString::Printf(TEXT("Moteur cassé : le volant tourne encore (roues braquées de %.1f°)"), Conduite.Mesures().BraquageDeg), Conduite.Mesures().BraquageDeg > 1.f);
	}

	// ---- moteur vivant, gaz à fond : la poussée est là (le témoin des deux essais d'au-dessus) ----
	{
		FHotPointConduitePoursuite Conduite;
		Conduite.Configurer(L);
		Conduite.Reinitialiser();
		FHotPointSolRoue Sols[4];
		const FHotPointCorpsPoursuite Corps = CorpsPose(Conduite, L, 21.f, Sols);
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = 1.f;
		FHotPointCommandePoursuite Commande;
		for (int32 Pas = 0; Pas < 30; ++Pas)
		{
			Commande = Conduite.Pas(Corps, Touches, Sols, Dt, false);
		}
		const float AvantN = static_cast<float>(FVector::DotProduct(Commande.Force, Corps.Transform.GetUnitAxis(EAxis::X))) / 100.f;
		Ecrire(*this, FString::Printf(TEXT("Logique : gaz à fond, à l'arrêt : poussée %.0f N (attendu %.0f N)"), AvantN, L.acceleration_depart_g * Poids));
		TestTrue(FString::Printf(TEXT("Moteur vivant + gaz : poussée %.0f N vers l'avant (au moins 90 %% de %.0f N)"), AvantN, L.acceleration_depart_g * Poids), AvantN >= 0.9f * L.acceleration_depart_g * Poids);
		TestTrue(FString::Printf(TEXT("Moteur vivant + gaz : charge %.2f"), Conduite.Mesures().Charge01), Conduite.Mesures().Charge01 > 0.99f);
	}
	return true;
}

// ============================================================================================================
// Tâche 6 : les pédales du pilote commun (FHotPointSuiviChemin), sans monde
// ============================================================================================================

// S17 (13/11) : le drift (loi pure et état du pas, sans monde)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiqueDriftTest, "HotPoint.T02p.Logique.Drift", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiqueDriftTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	using namespace HotPointPoursuiteCalcul;
	FHotPointLigneConduitePoursuite L;
	if (!ReglagesDefaut(*this, L))
	{
		return true;
	}
	// l'angle visé : neutre au milieu, max à fond dans le virage, 0 à fond à l'opposé, monotone
	TestEqual(TEXT("Angle visé volant au milieu"), AngleDriftViseDeg(0.f, L), L.drift_angle_neutre_deg);
	TestEqual(TEXT("Angle visé volant à fond dans le virage"), AngleDriftViseDeg(1.f, L), L.drift_angle_max_deg);
	TestEqual(TEXT("Angle visé volant à fond à l'opposé"), AngleDriftViseDeg(-1.f, L), 0.f);
	TestTrue(TEXT("Angle visé : il grandit avec le volant dans le virage"), AngleDriftViseDeg(-0.5f, L) < AngleDriftViseDeg(0.f, L) && AngleDriftViseDeg(0.f, L) < AngleDriftViseDeg(0.5f, L));
	TestTrue(TEXT("Angles du CSV : 15 à 35° au milieu, au plus 50° à fond (Forza Horizon : 30 à 35° idéal, 40° au plus)"),
		L.drift_angle_neutre_deg >= 15.f && L.drift_angle_neutre_deg <= 35.f && L.drift_angle_max_deg >= L.drift_angle_neutre_deg && L.drift_angle_max_deg <= 50.f);

	// l'état du pas : une voiture qui glisse de 25° à 80 km/h (le corps est tenu fixe : seul l'état de la conduite avance)
	const float Dt = 1.f / 60.f;
	FHotPointConduitePoursuite Conduite;
	Conduite.Configurer(L);
	Conduite.Reinitialiser();
	FHotPointSolRoue Sols[4];
	FHotPointCorpsPoursuite Corps = CorpsPose(Conduite, L, 21.f, Sols);
	const double V = 80.0 / 0.036;
	const FVector ToutDroit(V, 0.0, 0.0);
	// virage à droite : la vitesse part à gauche du nez (glisse négative)
	const FVector EnGlisse(V * FMath::Cos(FMath::DegreesToRadians(25.0)), -V * FMath::Sin(FMath::DegreesToRadians(25.0)), 0.0);
	auto Avancer = [&](const FVector& Vitesse, float Gaz, float Volant, bool bFreinMain, bool bTurbo, float Duree)
	{
		Corps.VitesseCmS = Vitesse;
		FHotPointEntreesVoiture T;
		T.Gaz = Gaz;
		T.Volant = Volant;
		T.bFreinMain = bFreinMain;
		T.bNitro = bTurbo;
		for (int32 Pas = 0; Pas * Dt < Duree; ++Pas)
		{
			Conduite.Pas(Corps, T, Sols, Dt, false);
		}
	};
	// la réserve de turbo vidée à moitié, tout droit
	Avancer(ToutDroit, 1.f, 0.f, false, true, 0.5f * L.turbo_vidage_s);
	const float Vide = Conduite.Mesures().Turbo01;
	// 1 s sans drift : la recharge normale
	Avancer(ToutDroit, 1.f, 0.f, false, false, 1.f);
	const float RechargeNormale = Conduite.Mesures().Turbo01 - Vide;
	TestFalse(TEXT("Tout droit, gaz : pas de drift"), Conduite.Mesures().bDrift);
	// en glisse sans Espace : jamais de drift (aucune glisse non demandée)
	Avancer(EnGlisse, 1.f, 1.f, false, false, 0.2f);
	TestFalse(TEXT("En glisse, gaz, sans Espace : le drift n'est pas pris"), Conduite.Mesures().bDrift);
	// Espace + gaz + volant : pris
	Avancer(EnGlisse, 1.f, 1.f, true, false, 0.3f);
	TestTrue(TEXT("En glisse, Espace et gaz : le drift est pris"), Conduite.Mesures().bDrift);
	// Espace lâché, gaz tenu : tenu, et la réserve remonte plus vite
	const int32 PrimeAvant = Conduite.Mesures().GainDerivePct;
	const float Avant = Conduite.Mesures().Turbo01;
	Avancer(EnGlisse, 1.f, 0.f, false, false, 1.f);
	const float RechargeDrift = Conduite.Mesures().Turbo01 - Avant;
	TestTrue(TEXT("Espace lâché, gaz tenu : le drift tient"), Conduite.Mesures().bDrift);
	TestTrue(TEXT("Drift tenu, volant au milieu : l'angle visé est le neutre"), FMath::IsNearlyEqual(Conduite.Mesures().DriftAngleViseDeg, L.drift_angle_neutre_deg, 0.5f));
	Ecrire(*this, FString::Printf(TEXT("Logique : drift : recharge du turbo en 1 s : %.3f tout droit, %.3f en drift (CSV : + %.2f par s)"), RechargeNormale, RechargeDrift, L.turbo_recharge_drift_par_s));
	TestTrue(TEXT("Le drift recharge le turbo de turbo_recharge_drift_par_s en plus"), FMath::IsNearlyEqual(RechargeDrift - RechargeNormale, L.turbo_recharge_drift_par_s, 0.01f));
	TestTrue(TEXT("Le compteur exclut la recharge de base"), PrimeAvant > 0 &&
		FMath::Abs((Conduite.Mesures().GainDerivePct - PrimeAvant) - 100.f * (RechargeDrift - RechargeNormale)) < 1.f);
	// 29/11 (drift 15/20 : « il sort trop vite ») : gaz lâché 0,3 s, le drift tient et son angle visé baisse de drift_leve_deg_s ; gaz
	// repris, il revient (drift_reprise_deg_s). Avec drift_leve_deg_s = 0 (la ligne d'avant), le gaz lâché finit le drift
	Avancer(EnGlisse, 0.f, 0.f, false, false, 0.3f);
	if (L.drift_leve_deg_s > 0.f)
	{
		const float Baisse = L.drift_angle_neutre_deg - Conduite.Mesures().DriftAngleViseDeg;
		TestTrue(TEXT("Gaz lâché 0,3 s : le drift tient"), Conduite.Mesures().bDrift);
		TestTrue(FString::Printf(TEXT("Gaz lâché 0,3 s : l'angle visé baisse de %.1f ° (%.1f ± 1)"), Baisse, 0.3f * L.drift_leve_deg_s),
			FMath::IsNearlyEqual(Baisse, 0.3f * L.drift_leve_deg_s, 1.f));
		Avancer(EnGlisse, 1.f, 0.f, false, false, 0.3f);
		TestTrue(TEXT("Gaz repris : l'angle visé revient au neutre"), Conduite.Mesures().bDrift && FMath::IsNearlyEqual(Conduite.Mesures().DriftAngleViseDeg, L.drift_angle_neutre_deg, 0.5f));
	}
	else
	{
		TestFalse(TEXT("Gaz lâché : le drift est fini"), Conduite.Mesures().bDrift);
	}
	// repris, puis sous la vitesse minimale : fini
	Avancer(EnGlisse, 1.f, 1.f, true, false, 0.3f);
	Avancer(EnGlisse * (0.8 * L.drift_vitesse_min_kmh / 80.0), 1.f, 0.f, false, false, 0.2f);
	TestFalse(TEXT("Sous drift_vitesse_min_kmh : le drift est fini"), Conduite.Mesures().bDrift);
	TestEqual(TEXT("Fin de dérive, fin du bonus affiché"), int32(Conduite.Mesures().GainDerivePct), 0);
	Conduite.Reinitialiser();
	Avancer(EnGlisse, 1.f, 1.f, true, false, .5f);
	TestTrue(TEXT("Jauge pleine, aucune prime fictive"), Conduite.Mesures().bDrift && Conduite.Mesures().GainDerivePct == 0);
	Avancer(ToutDroit, 1.f, 0.f, false, true, .5f * L.turbo_vidage_s);
	FHotPointEntreesVoiture FreinLeger;
	FreinLeger.Gaz = 1.f;
	FreinLeger.Frein = .05f;
	FreinLeger.bNitro = true;
	TestTrue(TEXT("Relance active avant de toucher le frein"), Conduite.Mesures().bTurbo);
	Conduite.Pas(Corps, FreinLeger, Sols, Dt, false);
	TestTrue(TEXT("Même un léger frein interrompt la poussée et le turbo au premier pas"),
		!Conduite.Mesures().bTurbo && Conduite.Mesures().PousseeN == 0.f && Conduite.Mesures().FreinN > 0.f);
	const float AvantRebond = Conduite.Mesures().Turbo01;
	for (int32 I = 1; I < 4; ++I) Sols[I].bTouche = false;
	Avancer(EnGlisse, 1.f, 1.f, true, false, 1.f);
	TestTrue(TEXT("Une seule roue ne rapporte aucun bonus"), Conduite.Mesures().GainDerivePct == 0 &&
		FMath::IsNearlyEqual(Conduite.Mesures().Turbo01 - AvantRebond, RechargeNormale, .001f));
	Sols[1].bTouche = true;
	Sols[1].DistanceCm = L.longueur_ressort_cm;
	const float AvantContact = Conduite.Mesures().Turbo01;
	Avancer(EnGlisse, 1.f, 1.f, true, false, .5f);
	TestTrue(TEXT("Un second contact sans appui ne rapporte aucun bonus"),
		Conduite.Mesures().RouesAuSol == 2 && Conduite.Mesures().ChargeRoueN[1] == 0.f &&
		Conduite.Mesures().GainDerivePct == 0 && FMath::IsNearlyEqual(Conduite.Mesures().Turbo01 - AvantContact, .5f * RechargeNormale, .001f));
	TestTrue(TEXT("Le conducteur simule ses roues avant"), Conduite.Mesures().bBraquageSimule);
	Conduite.Pas(Corps, FreinLeger, Sols, Dt, true);
	TestFalse(TEXT("Une copie sans commande estime le braquage"), Conduite.Mesures().bBraquageSimule);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pLogiquePedalesTest, "HotPoint.T02p.Logique.Pedales", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pLogiquePedalesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02p;
	FHotPointLigneConduitePoursuite L;
	FHotPointLignePiloteIA Pilote;
	if (!ReglagesDefaut(*this, L) || !TestTrue(TEXT("La ligne POLICE de Data/PiloteIA.csv se lit"), HotPointTablePiloteIA::Trouver(TEXT("POLICE"), Pilote)))
	{
		return true;
	}

	// une ligne droite vers +X, la voiture à son début, le nez dans l'axe : aucun virage, la vitesse visée est VitesseMaxKmh (100 km/h).
	// Le chemin de 3 points du « droit sur » des IA (FHotPointPiloteIA::ConduireVers) : la voiture, le point visé, puis au-delà
	const FVector2D Ici(0.0, 0.0);
	const FVector2D Nez(1.0, 0.0);
	const float ViseeKmh = 100.f;
	const TArray<FVector2D> Chemin = { Ici, Ici + FVector2D(60.0, 0.0), Ici + FVector2D(60.0 + Pilote.anticipation_max_m, 0.0) };
	auto Lettre = [](const FHotPointEntreesVoiture& Touches) { return Touches.Frein > 0.f ? TEXT('F') : (Touches.Gaz > 0.f ? TEXT('G') : TEXT('L')); };

	// les vitesses de la voiture, image après image, et la pédale attendue (G gaz, L ni l'un ni l'autre, F frein) avec l'hystérésis de
	// 5 km/h de la fiche (tâche 6) : gaz jusqu'à 100, frein au-delà de 105 jusqu'à 100, le gaz revient sous 95. Chaque vitesse est à
	// 1 km/h au moins d'un seuil
	const float Vitesses[] = { 90.f, 102.f, 97.f, 103.f, 96.f, 94.f, 98.f, 103.f, 107.f, 103.f, 101.f, 99.f, 104.f, 96.f, 108.f, 99.f, 93.f };
	const FString Attendu = TEXT("GLLLLGGLFFFLLLFLG");

	// A : le chemin refait à chaque image (comme le « droit sur » des IA) ; B : le chemin posé une fois (comme le tour d'essai)
	FHotPointSuiviChemin A;
	FHotPointSuiviChemin B;
	B.DefinirChemin(Chemin, false);
	FString SuiteA;
	FString SuiteB;
	float ViseeLue = 0.f;
	for (const float Kmh : Vitesses)
	{
		A.DefinirChemin(Chemin, false);
		SuiteA.AppendChar(Lettre(A.Conduire(Ici, Nez, Kmh / 3.6f, Pilote, L, ViseeKmh)));
		SuiteB.AppendChar(Lettre(B.Conduire(Ici, Nez, Kmh / 3.6f, Pilote, L, ViseeKmh)));
		ViseeLue = A.VitesseViseeKmh();
	}
	TestTrue(FString::Printf(TEXT("Pédales : sur la ligne droite, la vitesse visée est %.3f km/h (%.0f ± 0,01)"), ViseeLue, ViseeKmh), FMath::Abs(ViseeLue - ViseeKmh) <= 0.01f);
	TestEqual(TEXT("Pédales : chemin refait à chaque image, l'hystérésis de 5 km/h tient"), SuiteA, Attendu);
	TestEqual(TEXT("Pédales : chemin posé une fois, l'hystérésis de 5 km/h tient"), SuiteB, Attendu);

	// au-dessus de la vitesse visée (101 : ni gaz ni frein), puis un va-et-vient de 98 à 102 km/h pendant 60 images, le chemin refait à
	// chaque image : aucun gaz, aucun frein, la pédale ne change jamais (sans l'hystérésis, elle passerait au gaz une image sur deux)
	A.DefinirChemin(Chemin, false);
	const TCHAR AvantVaEtVient = Lettre(A.Conduire(Ici, Nez, 101.f / 3.6f, Pilote, L, ViseeKmh));
	int32 Changements = 0;
	TCHAR Precedente = AvantVaEtVient;
	for (int32 Image = 0; Image < 60; ++Image)
	{
		A.DefinirChemin(Chemin, false);
		const TCHAR Pedale = Lettre(A.Conduire(Ici, Nez, (Image % 2 == 0 ? 98.f : 102.f) / 3.6f, Pilote, L, ViseeKmh));
		Changements += Pedale != Precedente ? 1 : 0;
		Precedente = Pedale;
	}
	TestTrue(FString::Printf(TEXT("Pédales : à 101 km/h, ni gaz ni frein (%c)"), AvantVaEtVient), AvantVaEtVient == TEXT('L'));
	TestEqual(TEXT("Pédales : va-et-vient de 98 à 102 km/h pendant 60 images, la pédale ne change pas"), Changements, 0);
	TestTrue(FString::Printf(TEXT("Pédales : après le va-et-vient, ni gaz ni frein (%c)"), Precedente), Precedente == TEXT('L'));

	// Reinitialiser (IA démarrée, voiture reposée) : au gaz sous la vitesse visée ; sans lui, à 97 km/h, la pédale reste lâchée
	A.DefinirChemin(Chemin, false);
	const TCHAR SansReinitialiser = Lettre(A.Conduire(Ici, Nez, 97.f / 3.6f, Pilote, L, ViseeKmh));
	A.Reinitialiser();
	A.DefinirChemin(Chemin, false);
	const TCHAR ApresReinitialiser = Lettre(A.Conduire(Ici, Nez, 97.f / 3.6f, Pilote, L, ViseeKmh));
	TestTrue(FString::Printf(TEXT("Pédales : à 97 km/h depuis « ni gaz ni frein », la pédale reste lâchée (%c)"), SansReinitialiser), SansReinitialiser == TEXT('L'));
	TestTrue(FString::Printf(TEXT("Pédales : Reinitialiser, puis 97 km/h : gaz (%c)"), ApresReinitialiser), ApresReinitialiser == TEXT('G'));

	Ecrire(*this, FString::Printf(TEXT("Logique : pédales (visée %.3f km/h) : chemin refait à chaque image %s, posé une fois %s (attendu %s) ; va-et-vient 98/102 km/h : %d changement(s) ; 97 km/h %c, après Reinitialiser %c"),
		ViseeLue, *SuiteA, *SuiteB, *Attendu, Changements, SansReinitialiser, ApresReinitialiser));
	return true;
}

// ============================================================================================================
// Tâche 3 : la conduite neuve dans la voiture, dans une partie (un déroulé d'étapes, comme les essais de T02z)
// ============================================================================================================

namespace HotPointT02pMonde
{
	/**
	 * S17 (13/11) : la foule coupée dans le monde de l'essai. Les civils (UHotPointFoule) apparaissent autour du joueur dans tout monde de
	 * jeu, même sur le sol plat de l'essai : la voiture en percutait un de temps en temps (HotPointCivil à 36 km/h, vu par l'écoute des
	 * chocs : rotation de 3 300 °/s², 77 % de la vitesse perdus), d'où des mesures fausses une fois sur dix. Les essais de conduite
	 * mesurent la voiture seule : plus de passants automatiques, ceux déjà là retirés.
	 */
	static void CouperFoule(UWorld* Monde)
	{
		if (UHotPointFoule* Foule = UHotPointFoule::Get(Monde))
		{
			Foule->DefinirAuto(false);
			for (AHotPointCivil* Civil : Foule->Civils())
			{
				Foule->Retirer(Civil);
			}
		}
	}

	/** Durée la plus longue d'une étape d'essai [s de jeu] */
	constexpr double DureeMaxEtapeS = 40.0;

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T02p %s"), *Texte);
	}

	static FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/T02p");
	}

	/** Le temps de jeu fixe de l'essai (images par seconde ; la physique reste à 60 pas par seconde), puis le temps libre */
	static void TempsFixe(double ImagesParSeconde)
	{
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / ImagesParSeconde);
		if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			MaxFps->Set(0);
		}
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointT02pTempsLibre);
bool FHotPointT02pTempsLibre::Update()
{
	FApp::SetUseFixedTimeStep(false);
	return true;
}

/** Un essai en cours dans une partie (solo) */
struct FHotPointT02pEssai
{
	FAutomationTestBase* Test = nullptr;
	UWorld* Monde = nullptr;
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AHotPointPersonnage> Perso;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	/** Une 2e voiture posée par une étape (choc de côté, garée en pente) ; retirée à la fin de l'étape ou de l'essai */
	TWeakObjectPtr<AHotPointVoiture> Autre;
	FString Nom;
	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	TMap<FString, double> Mesures;
	TArray<FString> Bilan;

	AHotPointVoiture* V() const { return Voiture.Get(); }
	AHotPointPersonnage* P() const { return Perso.Get(); }
	APlayerController* C() const { return Controleur.Get(); }

	double& M(const TCHAR* Cle) { return Mesures.FindOrAdd(Cle); }

	void Ecrire(const FString& Texte)
	{
		HotPointT02pMonde::Ecrire(FString::Printf(TEXT("%s : %s"), *Nom, *Texte));
		Bilan.Add(Texte);
	}

	bool Verifier(bool bCondition, const FString& Message) const
	{
		Test->TestTrue(FString::Printf(TEXT("%s : %s"), *Nom, *Message), bCondition);
		return bCondition;
	}

	void Commander(float Gaz, float Frein, float Volant, bool bFreinMain, bool bTurbo = false)
	{
		FHotPointEntreesVoiture E;
		E.Gaz = Gaz;
		E.Frein = Frein;
		E.Volant = Volant;
		E.bFreinMain = bFreinMain;
		E.bNitro = bTurbo;
		if (V())
		{
			V()->DefinirEntrees(E);
		}
	}

	/** La voiture dans son propre repère : la position d'un point du monde */
	FVector DansVoiture(const FVector& Point) const
	{
		return V() ? V()->GetActorTransform().InverseTransformPositionNoScale(Point) : FVector::ZeroVector;
	}
};

struct FHotPointT02pEtape
{
	FString Nom;
	TFunction<void(FHotPointT02pEssai&)> Debut;
	TFunction<bool(FHotPointT02pEssai&)> Boucle;
	/** Durée la plus longue de l'étape [s de jeu] (le tour de la ville : plus long que les autres) */
	double DureeMaxS = HotPointT02pMonde::DureeMaxEtapeS;
};

class FHotPointT02pCommande : public IAutomationLatentCommand
{
public:
	FHotPointT02pCommande(FAutomationTestBase* InTest, const FString& InNom, TFunction<bool(FHotPointT02pEssai&)> InPreparer,
		TFunction<void(TArray<FHotPointT02pEtape>&)> InConstruire)
		: Preparer(MoveTemp(InPreparer)), Construire(MoveTemp(InConstruire))
	{
		Essai.Test = InTest;
		Essai.Nom = InNom;
	}

	virtual bool Update() override
	{
		UWorld* Monde = AutomationCommon::GetAnyGameWorld();
		if (!Monde)
		{
			return Attendre(TEXT("aucune partie lancée"), 300.0);
		}
		Essai.Monde = Monde;
		Essai.Maintenant = Monde->GetTimeSeconds();
		if (!bPret)
		{
			// le joueur est apparu, à pied ; puis la préparation propre à l'essai (poser la voiture…)
			APlayerController* Controleur = Monde->GetFirstPlayerController();
			AHotPointPersonnage* Perso = Controleur ? Cast<AHotPointPersonnage>(Controleur->GetPawn()) : nullptr;
			if (!Perso || ++ImagesAttente < 30)
			{
				return Attendre(TEXT("le joueur n'est pas apparu à pied"), 600.0);
			}
			Essai.Controleur = Controleur;
			Essai.Perso = Perso;
			if (!Preparer(Essai))
			{
				return Attendre(TEXT("la préparation de l'essai ne finit pas"), 900.0);
			}
			bPret = true;
			Construire(Etapes);
		}
		if (Index >= Etapes.Num())
		{
			Finir();
			return true;
		}
		FHotPointT02pEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Essai.DebutEtape = Essai.Maintenant;
			Essai.Depuis = 0.0;
			if (Etape.Debut)
			{
				Etape.Debut(Essai);
			}
		}
		Essai.Depuis = Essai.Maintenant - Essai.DebutEtape;
		if (Essai.Depuis > Etape.DureeMaxS)
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : étape « %s » trop longue (> %.0f s)"), *Essai.Nom, *Etape.Nom, Etape.DureeMaxS));
			Finir();
			return true;
		}
		if (!Essai.V())
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : la voiture a disparu pendant l'étape « %s »"), *Essai.Nom, *Etape.Nom));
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
	bool Attendre(const TCHAR* Quoi, double Delai)
	{
		if (FPlatformTime::Seconds() - DebutReel > Delai)
		{
			Essai.Test->AddError(FString::Printf(TEXT("%s : %s (après %.0f s)"), *Essai.Nom, Quoi, Delai));
			return true;
		}
		return false;
	}

	void Finir()
	{
		const FString Dossier = HotPointT02pMonde::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Essai.Bilan, *(Dossier / FString::Printf(TEXT("%s.txt"), *Essai.Nom.Replace(TEXT(" "), TEXT("_")))),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		if (AHotPointVoiture* Autre = Essai.Autre.Get())
		{
			Autre->Destroy();
		}
		if (APlayerController* C = Essai.C())
		{
			C->UnPossess();
		}
	}

	FHotPointT02pEssai Essai;
	TFunction<bool(FHotPointT02pEssai&)> Preparer;
	TFunction<void(TArray<FHotPointT02pEtape>&)> Construire;
	TArray<FHotPointT02pEtape> Etapes;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPret = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

namespace HotPointT02pPlat
{
	/** Le départ de la voiture [cm] : le sol fait 2 km de côté, centré sur l'origine ; la voiture roule vers +X */
	const FVector Depart(-90000.f, 0.f, 100.f);
	/** La bascule (F7) : tout droit à 150 km/h ; chaque conduite est tenue 1,5 s après sa bascule [km/h, s] */
	constexpr float BasculeKmh = 120.f;   // 29/11 : 150 → 120 (la pointe est à 150 km/h, plus atteinte en ligne droite courte)
	constexpr double BasculeDureeS = 1.5;

	// ---- Les chiffres visés (fiche T02p, « Chiffres visés » et tâche 4 ; Data/ConduitePoursuite.csv est réglé pour les atteindre) ----

	/** 0 à 100 km/h [s] ; vitesse de pointe [km/h], atteinte dans ce délai depuis l'arrêt [s] */
	constexpr double CentToleranceS = 0.4;
	constexpr double PointeToleranceKmh = 5.0, PointeDelaiS = 25.0;
	/** Turbo : lancée à 40 km/h (2e virtuelle), 3 s avec et sans : au moins 8 km/h de plus ; la jauge baisse seulement pendant qu'il
	 *  pousse (vide en turbo_vidage_s, ± 3 %) et il ne se coupe qu'à la vitesse de pointe (20/12, relu le 24/12) ; il marche dès la
	 *  1re virtuelle (lancée à 15 km/h, 0,5 s) */
	constexpr double TurboDepartKmh = 40.0, TurboDureeS = 3.0, TurboGainMinKmh = 8.0, TurboActifMinS = 1.5, TurboJaugeTolerance = 0.03;
	constexpr double TurboPremierKmh = 15.0, TurboPremierDureeS = 0.5;
	/** T02u, le turbo doublé : 0 à 100 km/h, accélérateur et Maj depuis l'arrêt [s] au plus (calcul de l'étude du 03/11 avec la formule du
	 *  code : 1,53 s avec turbo_adherence_long_g 2,0 ; 2,07 s si le plafond restait à 1,4 g ; 2,15 s avec l'ancien turbo à +60 %) */
	constexpr double CentTurboMaxS = 1.8;
	/** Virage à 60 km/h, volant à fond : rayon [m] */
	constexpr double VirageKmh = 60.0, VirageRayonMaxM = 25.0;
	/** S17 (12/11), virages arcade (« elle doit pivoter pour prendre les virages vite ») : lancée à 60, 80, 100 et 150 km/h, la vitesse tenue
	 *  à l'accélérateur, volant à fond à droite 2,5 s. Rayon tenu (rotation mesurée de ArcadeMesureDebutS à ArcadeMesureFinS après le coup de
	 *  volant) au plus ArcadeRayonMaxM (repères : Rocket League, table RLBot : 6,5 m à 51 km/h, 11,4 m à 83 km/h ; GTA Online ≈ 2 g ; Forza
	 *  Horizon 4 mesuré : 63 m à 110 km/h ; nous avant S17 : 21 / 56 / 118 m) ; cap tourné de 90° (le coin d'une rue) en ArcadeT90MaxS au plus
	 *  à 80 km/h ; sans perdre le contrôle : glisse au plus ArcadeGlisseMaxDeg, cap qui tourne toujours dans le même sens, vitesse au moins
	 *  ArcadeVitesseGardeeMin de la vitesse de départ */
	constexpr double ArcadeMesureDebutS = 0.8, ArcadeMesureFinS = 1.8, ArcadeDureeS = 2.5, ArcadeGlisseMaxDeg = 10.0, ArcadeVitesseGardeeMin = 0.85;
	constexpr double ArcadeRueKmh = 80.0, ArcadeT90MaxS = 1.6;
	/** Rayon visé au plus [m] à cette vitesse [km/h] (aucun pour la vitesse du coin de rue : son chiffre est le temps de 90°) */
	static double ArcadeRayonMaxM(double Kmh)
	{
		return Kmh <= 60.0 ? 12.0 : Kmh <= 80.0 ? 25.0 : Kmh <= 100.0 ? 35.0 : 85.0;
	}
	/** Gaz et volant à fond 3 s depuis 120 km/h : glisse au plus 15°, au moins 90 km/h à la fin */
	constexpr double GazVolantKmh = 120.0, GazVolantDureeS = 3.0, GazVolantGlisseMaxDeg = 15.0, GazVolantFinMinKmh = 90.0;
	/** Le cap qui tourne « toujours dans le même sens » : d'une image à l'autre, il ne recule jamais de plus que ce bruit [degrés] */
	constexpr double CapBruitDeg = 0.05;
	/** T02u, l'entrée en glisse progressive : depuis 80 km/h, gaz, frein à main et volant à fond 1,5 s. 20° de glisse atteints entre
	 *  EntreeT20MinS et EntreeT20MaxS (la conduite du pack, jugée plus fluide par le créateur : 0,6 s ; avant T02u : 0,3 s) ; le plus fort
	 *  à-coup de rotation (variation du lacet sur EntreeFenetreS, comme les enregistrements du créateur à 10 mesures par seconde : 450 à
	 *  550 °/s² avant T02u, 120 à 250 avec le pack) au plus EntreeACoupPartMax de celui de l'entrée d'avant (mesurée juste après, F6) ;
	 *  vitesse gardée au bout de 1,5 s au moins EntreeVitesseGardeeMin (avant T02u, sans gaz : 70 → 19 km/h) */
	/* 29/11 (drift 15/20, « il ne répond pas assez ») : plancher 0,4 → 0,35 s ; l'à-coup, lui, reste borné (EntreeVirageACoupMax) */
	constexpr double EntreeKmh = 80.0, EntreeDureeS = 1.5, /* 20/12 : frein à main en 0,45 s au lieu de 0,66 (0,33 s mesuré à 144 i/s) */ EntreeT20MinS = 0.30, EntreeT20MaxS = 0.9, EntreeACoupPartMax = 0.75;
	constexpr double EntreeVitesseGardeeMin = 0.85, EntreeGlisseDeg = 20.0, EntreeFenetreS = 0.1;
	/** La fenêtre de l'à-coup comptée en pas de physique (6 pas de 1/60 s = EntreeFenetreS : la même à toutes les cadences d'images) */
	constexpr int32 EntreeFenetrePas = 6;
	constexpr double EntreePasS = 1.0 / 60.0;
	/** T02u, l'entrée comme le créateur conduit (étude du 03/11 : 77 appuis dans ses enregistrements, médiane 0,4 s, déjà en virage 88 fois
	 *  sur 100) : lancée, Z et volant à fond EntreeVirageAvantS, puis Espace. Tenu 1,5 s à 50, 80, 120 et 160 km/h : 20° de glisse entre
	 *  EntreeT20MinS et EntreeVirageT20MaxS, à-coup sur 0,1 s au plus EntreeVirageACoupMax (Forza Horizon 4 au frein à main : 206 ; le pack :
	 *  120 à 256 ; avant T02u : 450 à 550), vitesse gardée au moins EntreeVitesseGardeeMin (EntreeVirageGardee50Min à 50 km/h ; choix du
	 *  créateur « garder l'élan », Forza Horizon 4 en garde 63 à 65 %). Coups brefs à CoupBrefKmh : 0,3 s → au moins 20° de glisse, 0,4 s →
	 *  au moins 30° (sa glisse habituelle avec l'entrée d'avant : 35°). Tenu GlisseLongueS à 80 et 120 km/h : au moins GlisseLongueGardeeMin */
	constexpr double EntreeVirageAvantS = 0.5, EntreeVirageT20MaxS = 0.65, EntreeVirageACoupMax = 250.0, EntreeVirageGardee50Min = 0.80;
	constexpr double CoupBrefKmh = 100.0, CoupBref1S = 0.3, CoupBref1GlisseMin = 20.0, CoupBref2S = 0.4, CoupBref2GlisseMin = 30.0, CoupBrefObservationS = 1.5;
	/** S17 (12/11, « le dérapage fait trop déraper ») : glisse_max_deg peut baisser ; les coups brefs demandent la même part de la glisse
	 *  tenue qu'avec 35° (20 / 35 et 30 / 35, arrondies) */
	constexpr double CoupBref1PartGlisse = 0.55, CoupBref2PartGlisse = 0.8;
	constexpr double GlisseLongueS = 3.0, GlisseLongueGardeeMin = 0.70;
	/** S17 (12/11), le dérapage borné (« le dérapage fait trop déraper la voiture ») : à DerapageKmh, déjà en virage, Espace DerapageAppuiS
	 *  (Z et volant gardés), observé DerapageObservationS : glisse au plus DerapageGlisseMaxDeg ; Espace lâché, glisse sous RedresseGlisseDeg
	 *  pour de bon en DerapageSortieMaxS au plus (sortie nette) */
	/* 29/11 (drift 15/20 : « il sort trop vite ») : gaz lâché, l'angle baisse peu à peu (drift_leve_deg_s 30°/s) : sortie 0,6 → 1,3 s au plus */
	constexpr double DerapageKmh = 80.0, DerapageAppuiS = 1.0, DerapageObservationS = 2.5, DerapageGlisseMaxDeg = 48.0, DerapageSortieMaxS = 1.3;
	/** S17 (13/11), le vrai drift (« le dérapage doit ressembler à un vrai drift ») : à DriftKmh, déjà en virage, Espace DriftAppuiS, puis
	 *  Espace lâché, gaz tenu DriftTenueS : volant au milieu, l'angle moyen de la dernière seconde entre DriftAngleMinDeg et DriftAngleMaxDeg
	 *  et au moins DriftVitesseGardeeMin de la vitesse ; volant gardé dans le virage : au moins DriftBraqueMinDeg ; puis volant à l'opposé :
	 *  sous DerapageSortieGlisseDeg en DriftContreMaxS au plus, sans repartir de l'autre côté (au plus DriftRetourMaxDeg) ; à-coup au plus
	 *  DriftACoupMax tout du long */
	constexpr double DriftKmh = 80.0, DriftAppuiS = 0.5, DriftTenueS = 3.0, DriftAngleMinDeg = 18.0, DriftAngleMaxDeg = 36.0, DriftVitesseGardeeMin = 0.75;
	/** 29/11 : les vitesses des essais du drift [km/h] (cible du chef : le dérapage marche de 40 à 100 km/h) */
	constexpr double DriftVitessesKmh[] = { 40.0, 60.0, 80.0, 100.0 };
	/** 29/11, le drift au clavier (essai du créateur : 15/20, « sort trop vite, ne répond pas assez ») : gaz lâché DriftTapoteS au milieu
	 *  du drift : la glisse ne descend pas sous DriftTapoteMinDeg et le drift continue ; contre-braquage DriftContreBrefS : le drift
	 *  continue ; volant dans le virage : +6° de glisse en DriftReponseMaxS au plus */
	constexpr double DriftTapoteS = 0.3, DriftTapoteMinDeg = 15.0, DriftContreBrefS = 0.25, DriftReponseMaxS = 0.35;
	constexpr double DriftBraqueMinDeg = 30.0, DriftContreMaxS = 0.9, DriftRetourMaxDeg = 10.0, DriftACoupMax = 300.0;
	/** S17 (13/11), un passant percuté ne doit pas arrêter la voiture comme un mur (le 13/11 à 00 h 20, un civil percuté à 36 km/h faisait
	 *  perdre 77 % de la vitesse et donnait 3 300 °/s² de rotation ; S11 a rendu sa capsule transparente aux voitures à 01 h 08) : un civil
	 *  posé CivilDevantCm devant, la voiture tenue tout droit à CivilKmh : CivilObservationS après l'avoir croisé, au moins
	 *  CivilVitesseGardeeMin de la vitesse, lacet au plus CivilLacetMaxDegS, écart de côté au plus CivilEcartMaxCm */
	constexpr double CivilKmh = 60.0, CivilDevantCm = 3000.0, CivilObservationS = 1.0, CivilVitesseGardeeMin = 0.85, CivilLacetMaxDegS = 40.0, CivilEcartMaxCm = 60.0;
	/** S17 : la sortie compte jusqu'au retour d'une glisse de virage normal (volant toujours à fond : un virage serré à 2,8 g garde 5 à 7°,
	 *  la conduite tolère sortie_glisse_seuil_deg = 8° sans contre-braquer) ; Forza Horizon 6 : 30 à 35° de glisse idéale, 40° au plus */
	constexpr double DerapageSortieGlisseDeg = 10.0;
	/** Frein à main à 70 km/h : 80° de cap en 1,5 s au plus, glisse au plus 50° ; lâché (gaz seul) : glisse sous 5° en 1,2 s au plus */
	constexpr double FreinMainKmh = 70.0, FreinMainCapDeg = 80.0, FreinMainDelaiS = 1.5, FreinMainGlisseMaxDeg = 50.0;
	constexpr double RedresseGlisseDeg = 5.0, RedresseDelaiS = 1.2, RedresseObservationS = 1.5;
	/** Touche R au milieu d'un frein à main (0,5 s après l'avoir tiré, gaz et turbo tenus : au moins 5 % de la jauge vidée, roues braquées
	 *  au-delà de 1°) : la première photo du pas à la nouvelle place (la voiture arrêtée par R, sous 1 km/h, dans les 0,1 s) a l'état remis
	 *  à zéro (turbo plein, braquage sous 1° ; la touche de frein à main lâchée n'est qu'une condition) ; relancée aussitôt tout droit à 70 km/h sans touche : glisse sous 1°
	 *  pendant 1 s (en roulant encore à la moitié de 70 km/h au moins : la glisse se mesure) ; mouvement vertical sous 3 cm tout du long */
	/* S17 (13/11) : 0,5 → 0,7 s, l'entrée en glisse est plus progressive (frein_main_entree_s 0,35 → 0,66) */ constexpr double GlissadeAvantRS = 0.7, GlissadeGlisseMinDeg = 10.0, GlissadeApresRS = 1.0, GlissadeGlisseMaxDeg = 1.0, GlissadeVerticalMaxCm = 3.0;
	constexpr double GlissadeTurboVideMin = 0.05, GlissadeArretKmh = 1.0, GlissadePhotoMaxS = 0.1, GlissadeBraquageMaxDeg = 1.0, GlissadeRoulePart = 0.5;
	/** Bordure : une marche de 15 cm, 40 m en travers de la voie, 50 m de long, prise à 150 km/h (élan : 2 s) : 4 roues au sol de
	 *  nouveau en 0,5 s au plus, roulis et tangage sous 25° (observés 1 s, la voiture encore sur la marche) */
	constexpr double BordureKmh = 140.0 /* 29/11 : 150 → 140 */, BordureHauteurCm = 15.0, BordureLargeurCm = 4000.0, BordureLongueurCm = 5000.0, BordureElanCm = 8300.0;
	constexpr double BordureReposeS = 0.5, BordureAssietteMaxDeg = 25.0, BordureObservationS = 1.0;
	/** Saut : lâchée 2 m plus haut que posée, nez levé de 20° : roues en bas (haut · Z > 0,9) et 4 roues au sol en 1,5 s au plus */
	constexpr double SautHauteurCm = 200.0, SautTangageDeg = 20.0, SautDelaiS = 1.5, SautHautMin = 0.9;
	/** Toit : posée sur le toit, remise sur ses roues (4 roues au sol, haut · Z > 0,9) entre 2,0 et 2,6 s */
	constexpr double ToitMinS = 2.0, ToitMaxS = 2.6;
	/** Choc de côté : une 2e voiture lancée à 50 km/h dans la portière arrière droite (son axe à 60 cm derrière le centre), partie à
	 *  6,5 m : cap changé de 45° au plus, rotation sous 10°/s en 1,5 s au plus (observée 3 s) */
	constexpr double ChocKmh = 50.0, ChocPortiereXCm = -60.0, ChocEcartCm = 650.0, ChocCapMaxDeg = 45.0, ChocLacetDegS = 10.0, ChocDelaiS = 1.5, ChocObservationS = 3.0;
	/** Garée en pente : une dalle inclinée de 8°, la voiture en travers à 45° de la pente, personne au volant : posée 2 s, puis 10 s :
	 *  déplacement sous 5 cm ; elle ne tremble pas (vitesse sous 5 cm/s, rotation sous 1°/s) */
	constexpr double PenteDeg = 8.0, PenteCapDeg = 45.0, PenteAttenteS = 2.0, PenteDureeS = 10.0, PenteDeplacementMaxCm = 5.0, PenteVitesseMaxCmS = 5.0, PenteRotationMaxDegS = 1.0;
	/** Mêmes chiffres à 30, 60 et 144 images par seconde : écarts sous 2 % */
	constexpr double MemesChiffresPart = 0.02;

	// ---- Les places des étapes [cm] (la voie principale : Y = 0, vers +X) ----

	/** La marche de l'étape « bordure » : sur la voie Y = 30 000, son bord à X = -40 000 */
	constexpr double VoieBordureY = 30000.0, BordureDebutX = -40000.0;
	/** Le choc de côté : la voiture touchée, à l'arrêt */
	constexpr double ChocX = -70000.0, ChocY = 0.0;
	/** La dalle de la pente : 40 m de côté, 1 m d'épaisseur, en l'air (son bord le plus bas à 2,7 m), loin des voies */
	const FVector PenteCentre(-50000.0, -30000.0, 600.0);
	constexpr double PenteCoteCm = 4000.0, PenteEpaisseurCm = 100.0;

	/** La vitesse visée tenue à l'accélérateur seul */
	static float GazPour(const AHotPointVoiture* V, double Kmh)
	{
		return V && V->GetVitesseKmh() < Kmh ? 1.f : 0.f;
	}

	/** Le centre de la boîte au-dessus du sol quand elle est posée [cm] (55 cm : caméra 20/20) */
	static double Hauteur(const AHotPointVoiture* V)
	{
		return -V->GetSolSousCentreLocal().Z;
	}

	/** Haut de la voiture · haut du monde (1 : à plat sur ses roues ; -1 : sur le toit) */
	static double HautZ(const AHotPointVoiture* V)
	{
		return V->GetActorUpVector().Z;
	}

	/** Le cap a tourné de tant depuis Cap0 [degrés, positif vers la droite] */
	static double Tourne(const AHotPointVoiture* V, double Cap0)
	{
		return FMath::FindDeltaAngleDegrees(Cap0, V->GetActorRotation().Yaw);
	}

	/** La voiture ramenée à plat à (X, Y), le nez vers +X, lancée à Kmh : la conduite neuve repart de zéro (Teleporter : volant, gaz,
	 *  frein à main, minuteries ; turbo plein), comme après la touche R */
	static void Relancer(FHotPointT02pEssai& E, double Kmh, double X = Depart.X, double Y = Depart.Y)
	{
		E.V()->Teleporter(FTransform(FRotator::ZeroRotator, FVector(X, Y, Hauteur(E.V()))), static_cast<float>(Kmh / 0.036));
	}

	/** La dalle de la pente (cube de base de 100 cm, mis à l'échelle) */
	static FTransform PenteTransform()
	{
		return FTransform(FRotator(PenteDeg, 0.0, 0.0), PenteCentre, FVector(PenteCoteCm, PenteCoteCm, PenteEpaisseurCm) / 100.0);
	}

	/** Une 2e voiture, sans conducteur (E.Autre) */
	static AHotPointVoiture* PoserAutre(FHotPointT02pEssai& E, const FTransform& Place)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Autre = E.Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Place, Param);
		E.Autre = Autre;
		return Autre;
	}

	/** Retire la 2e voiture de l'étape */
	static void RetirerAutre(FHotPointT02pEssai& E)
	{
		if (AHotPointVoiture* Autre = E.Autre.Get())
		{
			Autre->Destroy();
		}
		E.Autre.Reset();
	}

	/**
	 * La compilation et les réglages de la série : le CRC du CSV de la conduite et la date du module HotPoint. Les chiffres de deux
	 * cadences ne se comparent que s'ils ont la même (une mesure d'une compilation ou d'un réglage d'avant ne compte pas).
	 */
	static FString Signature()
	{
		FString Csv;
		FFileHelper::LoadFileToString(Csv, *HotPointTableConduitePoursuite::CheminCsv());
		const FString Module = FModuleManager::Get().GetModuleFilename(TEXT("HotPoint"));
		return FString::Printf(TEXT("%08x %s"), FCrc::StrCrc32(*Csv), *IFileManager::Get().GetTimeStamp(*Module).ToString());
	}

	/** Le fichier des chiffres d'une cadence (étape « mêmes chiffres ») */
	static FString FichierChiffres(int32 Cadence)
	{
		return HotPointT02pMonde::Dossier() / FString::Printf(TEXT("plat_chiffres_%d.txt"), Cadence);
	}

	static void Construire(TArray<FHotPointT02pEtape>& Etapes)
	{
		Etapes.Add({ TEXT("posée"), nullptr, [](FHotPointT02pEssai& E)
		{
			if (E.Depuis < 2.0)
			{
				return false;
			}
			AHotPointVoiture* V = E.V();
			const FVector Ici = V->GetActorLocation();
			const FRotator Assiette = V->GetActorRotation();
			const double Hauteur = -V->GetSolSousCentreLocal().Z;
			FHotPointLigneConduitePoursuite L;
			const bool bLigne = HotPointTableConduitePoursuite::Trouver(L);
			E.Ecrire(FString::Printf(TEXT("posée : mode %s, centre de la boîte à %.1f cm du sol, %d roues au sol, assiette %.2f / %.2f °, %.2f km/h, masse %.0f kg, boîte %s cm"),
				V->GetModeConduite() == EHotPointModeConduite::Poursuite ? TEXT("poursuite") : TEXT("pack"), Ici.Z, V->GetRouesAuSol(), Assiette.Pitch, Assiette.Roll,
				V->GetVitesseSolKmh(), V->GetCorps()->GetMass(), *V->DemiBoiteCm.ToCompactString()));
			E.Verifier(V->GetModeConduite() == EHotPointModeConduite::Poursuite, TEXT("posée : la conduite neuve (mode poursuite) au départ"));
			E.Verifier(V->GetRouesAuSol() == 4, TEXT("posée : les 4 roues au sol"));
			E.Verifier(FMath::Abs(Ici.Z - Hauteur) <= 3.0, FString::Printf(TEXT("posée : la caisse à %.1f cm (%.0f ± 3 cm)"), Ici.Z, Hauteur));
			E.Verifier(FMath::Abs(Assiette.Pitch) < 1.0 && FMath::Abs(Assiette.Roll) < 1.0, TEXT("posée : à plat"));
			E.Verifier(V->GetVitesseSolKmh() < 0.5f, TEXT("posée : immobile"));
			E.Verifier(V->GetController() == nullptr, TEXT("posée : personne au volant"));
			if (E.Verifier(bLigne, TEXT("posée : la ligne DEFAUT de Data/ConduitePoursuite.csv se lit")))
			{
				// TC3 (27/12) : chaque voiture a la masse de sa fiche ; celle du CSV pour une voiture sans fiche
				const auto* Fiche = FHotPointProfilPoursuite::Catalogue().Find(FName(*V->GetInfoVoiture().Nom.Replace(TEXT(" "), TEXT("_"))));
				const float MasseKg = Fiche ? Fiche->Kg : L.masse_kg;
				E.Verifier(FMath::Abs(V->GetCorps()->GetMass() - MasseKg) < 1.f, FString::Printf(TEXT("posée : la masse de sa fiche (%.0f kg)"), MasseKg));
				E.Verifier(V->DemiBoiteCm.Equals(FVector(L.demi_longueur_cm, L.demi_largeur_cm, L.demi_hauteur_cm), 0.1), TEXT("posée : la boîte du CSV"));
			}
			return true;
		} });

		// S17 (13/11) : tout choc reçu par la voiture pendant l'essai est écrit au journal (diagnostic : des à-coups de rotation impossibles
		// pour la conduite seule ont été vus, rarement, pendant des étapes de glisse)
		Etapes.Add({ TEXT("écoute des chocs"), nullptr, [](FHotPointT02pEssai& E)
			{
				if (AHotPointVoiture* V = E.V())
				{
					V->OnChoc.AddLambda([](AHotPointVoiture* Voiture, AActor* Autre, float Kmh, FVector Point, FVector Normale)
						{
							UE_LOG(LogHotPoint, Display, TEXT("T02p plat CHOC : %s contre %s (%s) à %.1f km/h, en %s (voiture en %s), normale %s"), *GetNameSafe(Voiture), *GetNameSafe(Autre),
								Autre ? *Autre->GetClass()->GetName() : TEXT("?"), Kmh, *Point.ToCompactString(), Voiture ? *Voiture->GetActorLocation().ToCompactString() : TEXT("?"), *Normale.ToCompactString());
						});
				}
				return true;
			} });
		Etapes.Add({ TEXT("monter"),
			[](FHotPointT02pEssai& E)
			{
				E.P()->SetActorLocation(E.V()->GetActorLocation() - E.V()->GetActorRightVector() * 300.f + FVector(0.f, 0.f, 20.f));
				E.Verifier(E.P()->MonterDans(E.V()), TEXT("monter : le joueur monte (E)"));
			},
			[](FHotPointT02pEssai& E)
			{
				if (E.Depuis < 1.0)
				{
					return false;
				}
				E.Verifier(E.C()->GetPawn() == E.V() && E.V()->GetConducteur() == E.P(), TEXT("monter : le joueur conduit"));
				// la caméra 20/20 : 5,25 m derrière l'arrière, 2,05 m au-dessus du sol sous la voiture (comme HotPoint.T02z.Plat)
				const UHotPointCameraVoiture* Camera = E.C()->PlayerCameraManager ? Cast<UHotPointCameraVoiture>(
					E.C()->PlayerCameraManager->FindCameraModifierByClass(UHotPointCameraVoiture::StaticClass())) : nullptr;
				const FMinimalViewInfo& Vue = E.C()->PlayerCameraManager->GetCameraCacheView();
				const FVector Local = E.DansVoiture(Vue.Location);
				const float Recul = static_cast<float>(-Local.X - E.V()->GetDemiLongueurCm());
				const float Hauteur = static_cast<float>(Local.Z - E.V()->GetSolSousCentreLocal().Z);
				E.Ecrire(FString::Printf(TEXT("caméra : %.0f cm derrière l'arrière, %.0f cm au-dessus du sol, %.0f cm de côté, regard %.1f °, champ %.1f °"),
					Recul, Hauteur, Local.Y, Vue.Rotation.Pitch, Vue.FOV));
				E.Verifier(Camera && Camera->EstEnService(), TEXT("caméra : la caméra de la voiture est en service"));
				E.Verifier(FMath::Abs(Recul - 525.f) <= 15.f && FMath::Abs(Hauteur - 205.f) <= 15.f,
					TEXT("caméra : la place notée 20/20 (5,25 m derrière ± 15 cm, 2,05 m de haut ± 15 cm)"));
				return true;
			} });

		Etapes.Add({ TEXT("bascule"),
			[](FHotPointT02pEssai& E)
			{
				E.M(TEXT("phase")) = 0.0;
				E.M(TEXT("z")) = E.V()->GetActorLocation().Z;
				E.Commander(1.f, 0.f, 0.f, false);
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const float Kmh = V->GetVitesseKmh();
				const FVector Ici = V->GetActorLocation();
				const FRotator Assiette = V->GetActorRotation();
				const double Phase = E.M(TEXT("phase"));
				// depuis la première bascule : le plus grand saut d'une image à l'autre (en hauteur : le sol est plat), l'écart à la hauteur
				// de la caisse, le roulis, le tangage, l'écart à la vitesse de la dernière bascule
				if (Phase >= 1.0)
				{
					E.M(TEXT("saut")) = FMath::Max(E.M(TEXT("saut")), FMath::Abs(Ici.Z - E.M(TEXT("z"))));
					E.M(TEXT("hauteur")) = FMath::Max(E.M(TEXT("hauteur")), FMath::Abs(Ici.Z + V->GetSolSousCentreLocal().Z));
					E.M(TEXT("roulis")) = FMath::Max(E.M(TEXT("roulis")), FMath::Abs(Assiette.Roll));
					E.M(TEXT("tangage")) = FMath::Max(E.M(TEXT("tangage")), FMath::Abs(Assiette.Pitch));
					E.M(TEXT("ecart")) = FMath::Max(E.M(TEXT("ecart")), FMath::Abs(Kmh - E.M(TEXT("v_bascule"))));
				}
				E.M(TEXT("z")) = Ici.Z;
				if (Phase < 1.0)
				{
					// tout droit jusqu'à 150 km/h avec la conduite neuve, puis F7 : la conduite du pack
					E.Commander(1.f, 0.f, 0.f, false);
					if (Kmh < BasculeKmh)
					{
						return false;
					}
					E.M(TEXT("phase")) = 1.0;
					E.M(TEXT("t0")) = E.Depuis;
					E.M(TEXT("v_bascule")) = Kmh;
					E.Ecrire(FString::Printf(TEXT("bascule : %.0f km/h atteints en %.1f s avec la conduite neuve ; F7 : conduite du pack"), Kmh, E.Depuis));
					V->DefinirModeConduite(EHotPointModeConduite::Pack);
					return false;
				}
				// la vitesse de la bascule tenue à l'accélérateur seul, tout droit
				E.Commander(GazPour(V, E.M(TEXT("v_bascule"))), 0.f, 0.f, false);
				if (E.Depuis - E.M(TEXT("t0")) < BasculeDureeS)
				{
					return false;
				}
				if (Phase < 2.0)
				{
					// la conduite du pack en service, avec sa masse ; puis F7 : retour à la conduite neuve
					const UDVKVehicleComponent* Pack = V->GetConduite();
					const float MassePack = Pack && Pack->VehicleData ? Pack->VehicleData->MassKg : -1.f;
					E.Ecrire(FString::Printf(TEXT("bascule : %.1f s après F7 : mode %s, %.0f km/h, masse %.0f kg (pack : %.0f kg), boîte %s cm ; F7 : conduite neuve"),
						BasculeDureeS, V->GetModeConduite() == EHotPointModeConduite::Pack ? TEXT("pack") : TEXT("poursuite"), Kmh, V->GetCorps()->GetMass(), MassePack,
						*V->DemiBoiteCm.ToCompactString()));
					E.Verifier(V->GetModeConduite() == EHotPointModeConduite::Pack, TEXT("bascule : F7 met la conduite du pack"));
					E.Verifier(FMath::Abs(V->GetCorps()->GetMass() - MassePack) < 1.f, TEXT("bascule : la masse de la voiture du pack"));
					E.M(TEXT("phase")) = 2.0;
					E.M(TEXT("t0")) = E.Depuis;
					E.M(TEXT("v_bascule")) = Kmh;
					V->DefinirModeConduite(EHotPointModeConduite::Poursuite);
					return false;
				}
				const FHotPointLigneConduitePoursuite& R = V->GetConduitePoursuite().GetReglages();
				E.Ecrire(FString::Printf(TEXT("bascule : %.1f s après le retour : mode %s, %.0f km/h, masse %.0f kg (CSV : %.0f kg), %d roues au sol ; pendant les deux bascules : plus grand saut d'une image à l'autre %.1f cm, caisse à %.1f cm au plus de sa hauteur, roulis au plus %.2f °, tangage au plus %.2f °, vitesse à %.1f km/h au plus de celle de la bascule"),
					BasculeDureeS, V->GetModeConduite() == EHotPointModeConduite::Poursuite ? TEXT("poursuite") : TEXT("pack"), Kmh, V->GetCorps()->GetMass(), R.masse_kg,
					V->GetRouesAuSol(), E.M(TEXT("saut")), E.M(TEXT("hauteur")), E.M(TEXT("roulis")), E.M(TEXT("tangage")), E.M(TEXT("ecart"))));
				E.Verifier(V->GetModeConduite() == EHotPointModeConduite::Poursuite, TEXT("bascule : F7 remet la conduite neuve"));
				E.Verifier(FMath::Abs(V->GetCorps()->GetMass() - R.masse_kg) < 1.f, TEXT("bascule : la masse de la conduite neuve revient"));
				E.Verifier(E.M(TEXT("saut")) < 30.0, FString::Printf(TEXT("bascule : aucun saut de plus de 30 cm d'une image à l'autre (%.1f cm)"), E.M(TEXT("saut"))));
				E.Verifier(E.M(TEXT("roulis")) < 10.0, FString::Printf(TEXT("bascule : roulis sous 10° (%.2f °)"), E.M(TEXT("roulis"))));
				E.Verifier(E.M(TEXT("ecart")) <= 15.0, FString::Printf(TEXT("bascule : la vitesse gardée à ± 15 km/h (%.1f km/h)"), E.M(TEXT("ecart"))));
				E.Verifier(V->GetRouesAuSol() == 4, TEXT("bascule : sur ses 4 roues à la fin"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		// ---- Tâche 4 : les chiffres visés. Chaque étape ramène la voiture à sa place (Teleporter) : elles ne dépendent pas l'une de l'autre ----

		Etapes.Add({ TEXT("0-100"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, 0.0);
				E.M(TEXT("cent_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Kmh = V->GetVitesseKmh();
				if (E.M(TEXT("cent_phase")) < 1.0)
				{
					// posée à l'arrêt 1 s (ressorts calmes), puis l'accélérateur à fond
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 0.f, false);
					E.M(TEXT("cent_phase")) = 1.0;
					E.M(TEXT("gaz0")) = E.Maintenant;
					E.M(TEXT("cent_v")) = Kmh;
					E.M(TEXT("cent_t")) = E.Maintenant;
					return false;
				}
				if (Kmh < 100.0)
				{
					E.M(TEXT("cent_v")) = Kmh;
					E.M(TEXT("cent_t")) = E.Maintenant;
					if (E.Maintenant - E.M(TEXT("gaz0")) > 10.0)
					{
						E.Verifier(false, FString::Printf(TEXT("0-100 : 100 km/h pas atteints en 10 s (%.0f km/h)"), Kmh));
						return true;
					}
					return false;
				}
				// l'instant du passage à 100 km/h, entre les deux dernières images (pour que la cadence ne compte pas)
				const double Avant = E.M(TEXT("cent_v"));
				const double Passage = E.M(TEXT("cent_t")) + (E.Maintenant - E.M(TEXT("cent_t"))) * (100.0 - Avant) / FMath::Max(Kmh - Avant, 1e-3);
				E.M(TEXT("cent")) = Passage - E.M(TEXT("gaz0"));
				const auto* Fiche = FHotPointProfilPoursuite::Catalogue().Find(FName(*V->GetInfoVoiture().Nom.Replace(TEXT(" "), TEXT("_"))));
				const double CentViseS = Fiche ? Fiche->Secondes : 3.5;
				E.Ecrire(FString::Printf(TEXT("0-100 : 100 km/h en %.3f s (visé %.1f ± %.1f s), rapport virtuel %d, %.0f tr/min"), E.M(TEXT("cent")), CentViseS, CentToleranceS,
					V->GetRapport(), V->GetRegime()));
				E.Verifier(FMath::Abs(E.M(TEXT("cent")) - CentViseS) <= CentToleranceS, FString::Printf(TEXT("0-100 en %.2f s (%.1f ± %.1f s)"), E.M(TEXT("cent")), CentViseS, CentToleranceS));
				return true;
			} });

		Etapes.Add({ TEXT("pointe"),
			[](FHotPointT02pEssai& E)
			{
				E.M(TEXT("pointe_max")) = 0.0;
				E.M(TEXT("pointe_t")) = -1.0;
			},
			[](FHotPointT02pEssai& E)
			{
				// la suite du 0-100 : l'accélérateur à fond, PointeDelaiS depuis l'arrêt
				AHotPointVoiture* V = E.V();
				E.Commander(1.f, 0.f, 0.f, false);
				const double Kmh = V->GetVitesseKmh();
				const double T = E.Maintenant - E.M(TEXT("gaz0"));
				E.M(TEXT("pointe_max")) = FMath::Max(E.M(TEXT("pointe_max")), Kmh);
				const double PointeKmh = V->GetInfoVoiture().VitesseKmh;
				if (E.M(TEXT("pointe_t")) < 0.0 && Kmh >= PointeKmh - PointeToleranceKmh)
				{
					E.M(TEXT("pointe_t")) = T;
				}
				if (T < PointeDelaiS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("pointe : %.1f km/h au plus en %.0f s depuis l'arrêt (visé %.0f ± %.0f), %.0f km/h atteints en %.1f s ; rapport virtuel %d, %.0f tr/min"),
					E.M(TEXT("pointe_max")), PointeDelaiS, PointeKmh, PointeToleranceKmh, PointeKmh - PointeToleranceKmh, E.M(TEXT("pointe_t")), V->GetRapport(), V->GetRegime()));
				E.Verifier(FMath::Abs(E.M(TEXT("pointe_max")) - PointeKmh) <= PointeToleranceKmh,
					FString::Printf(TEXT("pointe : %.1f km/h en %.0f s au plus (%.0f ± %.0f km/h)"), E.M(TEXT("pointe_max")), PointeDelaiS, PointeKmh, PointeToleranceKmh));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("turbo"),
			[](FHotPointT02pEssai& E)
			{
				// d'abord en 1re virtuelle : lancée à 15 km/h, accélérateur et Maj
				E.Commander(1.f, 0.f, 0.f, false, true);
				Relancer(E, TurboPremierKmh);
				E.M(TEXT("turbo_phase")) = 0.0;
				E.M(TEXT("turbo_t0")) = E.Maintenant;
				E.M(TEXT("turbo_1re")) = 0.0;
				E.M(TEXT("turbo_rapport")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const FHotPointMesuresPoursuite& Mesures = V->GetConduitePoursuite().Mesures();
				const double T = E.Maintenant - E.M(TEXT("turbo_t0"));
				const double Phase = E.M(TEXT("turbo_phase"));
				if (Phase < 1.0)
				{
					if (T > 0.1 && Mesures.bTurbo && Mesures.Rapport == 1)
					{
						E.M(TEXT("turbo_1re")) = 1.0;
					}
					if (T < TurboPremierDureeS)
					{
						return false;
					}
					E.Verifier(E.M(TEXT("turbo_1re")) > 0.5, TEXT("turbo : allumé dès la 1re virtuelle (lancée à 15 km/h, accélérateur et Maj)"));
					// sans turbo, depuis 40 km/h, TurboDureeS à fond
					E.Commander(1.f, 0.f, 0.f, false, false);
					Relancer(E, TurboDepartKmh);
					E.M(TEXT("turbo_phase")) = 1.0;
					E.M(TEXT("turbo_t0")) = E.Maintenant;
					return false;
				}
				if (Phase < 2.0)
				{
					if (T > 0.1 && E.M(TEXT("turbo_rapport")) == 0.0)
					{
						E.M(TEXT("turbo_rapport")) = Mesures.Rapport;
					}
					if (T < TurboDureeS)
					{
						return false;
					}
					E.M(TEXT("turbo_sans")) = V->GetVitesseKmh();
					// la même course avec le turbo (Maj), jauge pleine au départ (Teleporter)
					E.Commander(1.f, 0.f, 0.f, false, true);
					Relancer(E, TurboDepartKmh);
					E.M(TEXT("turbo_phase")) = 2.0;
					E.M(TEXT("turbo_t0")) = E.Maintenant;
					E.M(TEXT("turbo_jauge0")) = 0.0;
					E.M(TEXT("turbo_jauge_min")) = 1.0;
					E.M(TEXT("turbo_actif_s")) = 0.0;
					E.M(TEXT("turbo_avant_t")) = E.Maintenant;
					E.M(TEXT("turbo_coupe_kmh")) = 0.0;
					return false;
				}
				// le temps où il pousse vraiment, la jauge la plus basse, et la vitesse où il se coupe la première fois
				if (Mesures.bTurbo)
				{
					E.M(TEXT("turbo_actif_s")) += E.Maintenant - E.M(TEXT("turbo_avant_t"));
				}
				else if (E.M(TEXT("turbo_actif_s")) > 0.0 && E.M(TEXT("turbo_coupe_kmh")) == 0.0)
				{
					E.M(TEXT("turbo_coupe_kmh")) = V->GetVitesseKmh();
				}
				E.M(TEXT("turbo_avant_t")) = E.Maintenant;
				if (T > 0.25)
				{
					E.M(TEXT("turbo_jauge_min")) = FMath::Min(E.M(TEXT("turbo_jauge_min")), static_cast<double>(V->GetTurbo01()));
				}
				if (T > 0.05 && T < 0.25)
				{
					E.M(TEXT("turbo_jauge0")) = FMath::Max(E.M(TEXT("turbo_jauge0")), static_cast<double>(V->GetTurbo01()));
				}
				if (T < TurboDureeS)
				{
					return false;
				}
				const double Avec = V->GetVitesseKmh();
				const double Sans = E.M(TEXT("turbo_sans"));
				const double Jauge = E.M(TEXT("turbo_jauge_min"));
				const double ActifS = E.M(TEXT("turbo_actif_s"));
				const double CoupeKmh = E.M(TEXT("turbo_coupe_kmh"));
				const double PointeKmh = V->GetInfoVoiture().VitesseKmh;
				const double TurboJaugeFin = 1.0 - ActifS / 5.0;     // GAME_DESIGN §16 : jauge vide en 5 s
				E.Ecrire(FString::Printf(TEXT("turbo : depuis %.0f km/h (rapport virtuel %.0f), %.0f s à fond : %.1f km/h avec le turbo, %.1f km/h sans (+%.1f km/h, visé au moins +%.0f) ; jauge %.0f %% au départ, %.1f %% après %.0f s (visé %.0f ± %.0f %%)"),
					TurboDepartKmh, E.M(TEXT("turbo_rapport")), TurboDureeS, Avec, Sans, Avec - Sans, TurboGainMinKmh, 100.0 * E.M(TEXT("turbo_jauge0")), 100.0 * Jauge, TurboDureeS,
					100.0 * TurboJaugeFin, 100.0 * TurboJaugeTolerance));
				E.Verifier(E.M(TEXT("turbo_rapport")) == 2.0, FString::Printf(TEXT("turbo : à 40 km/h, la 2e virtuelle (%.0f)"), E.M(TEXT("turbo_rapport"))));
				E.Verifier(Avec - Sans >= TurboGainMinKmh, FString::Printf(TEXT("turbo : 3 s de turbo donnent %.1f km/h de plus (au moins %.0f)"), Avec - Sans, TurboGainMinKmh));
				E.Verifier(ActifS >= TurboActifMinS && (CoupeKmh == 0.0 || CoupeKmh >= 0.95 * PointeKmh),
					FString::Printf(TEXT("turbo : pousse %.2f s (au moins %.1f), coupé à %.0f km/h (jamais avant %.0f)"), ActifS, TurboActifMinS, CoupeKmh, 0.95 * PointeKmh));
				E.Verifier(E.M(TEXT("turbo_jauge0")) >= 0.97 && FMath::Abs(Jauge - TurboJaugeFin) <= TurboJaugeTolerance,
					FString::Printf(TEXT("turbo : jauge de %.0f %% à %.1f %% en 3 s (100 → %.0f ± %.0f %%)"), 100.0 * E.M(TEXT("turbo_jauge0")), 100.0 * Jauge, 100.0 * TurboJaugeFin, 100.0 * TurboJaugeTolerance));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		// T02u : le turbo doublé se sent dès le départ (le plafond d'adhérence en long relevé tant qu'il pousse)
		Etapes.Add({ TEXT("0-100 turbo"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, 0.0);
				E.M(TEXT("centt_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Kmh = V->GetVitesseKmh();
				if (E.M(TEXT("centt_phase")) < 1.0)
				{
					// posée à l'arrêt 1 s (ressorts calmes, jauge pleine), puis l'accélérateur et Maj
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 0.f, false, true);
					E.M(TEXT("centt_phase")) = 1.0;
					E.M(TEXT("centt_gaz0")) = E.Maintenant;
					E.M(TEXT("centt_v")) = Kmh;
					E.M(TEXT("centt_t")) = E.Maintenant;
					return false;
				}
				if (Kmh < 100.0)
				{
					E.M(TEXT("centt_v")) = Kmh;
					E.M(TEXT("centt_t")) = E.Maintenant;
					if (E.Maintenant - E.M(TEXT("centt_gaz0")) > 5.0)
					{
						E.Verifier(false, FString::Printf(TEXT("0-100 turbo : 100 km/h pas atteints en 5 s (%.0f km/h)"), Kmh));
						E.Commander(0.f, 1.f, 0.f, false);
						return true;
					}
					return false;
				}
				// l'instant du passage à 100 km/h, entre les deux dernières images (pour que la cadence ne compte pas)
				const double Avant = E.M(TEXT("centt_v"));
				const double Passage = E.M(TEXT("centt_t")) + (E.Maintenant - E.M(TEXT("centt_t"))) * (100.0 - Avant) / FMath::Max(Kmh - Avant, 1e-3);
				const double Cent = Passage - E.M(TEXT("centt_gaz0"));
				E.Ecrire(FString::Printf(TEXT("0-100 turbo : 100 km/h en %.3f s avec Maj (visé %.1f s au plus ; sans turbo %.3f s)"), Cent, CentTurboMaxS, E.M(TEXT("cent"))));
				E.Verifier(Cent <= CentTurboMaxS, FString::Printf(TEXT("0-100 turbo en %.2f s (%.1f s au plus)"), Cent, CentTurboMaxS));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("virage 60"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, VirageKmh);
				E.M(TEXT("virage_glisse")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				// 1 s tout droit à 60 km/h, puis le volant à fond à droite, la vitesse tenue à l'accélérateur ; la rotation mesurée sur 2 s,
				// après 1 s de virage
				AHotPointVoiture* V = E.V();
				E.Commander(GazPour(V, VirageKmh), 0.f, E.Depuis >= 1.0 ? 1.f : 0.f, false);
				if (E.Depuis < 2.0)
				{
					E.M(TEXT("virage_cap")) = V->GetActorRotation().Yaw;
					return false;
				}
				E.M(TEXT("virage_glisse")) = FMath::Max(E.M(TEXT("virage_glisse")), static_cast<double>(FMath::Abs(V->GetGlisseDeg())));
				// S17 : mesurée sur 1 s (à 2,8 g, la voiture tourne de plus de 180° en 2 s : l'écart d'angle se repliait)
				if (E.Depuis < 3.0)
				{
					return false;
				}
				const double RotationDegS = Tourne(V, E.M(TEXT("virage_cap"))) / 1.0;
				const double RayonM = V->GetVitesseSolKmh() / 3.6 / FMath::Max(FMath::DegreesToRadians(FMath::Abs(RotationDegS)), 0.01);
				E.Ecrire(FString::Printf(TEXT("virage 60 : volant à fond à %.0f km/h : %.1f °/s, rayon %.1f m (visé au plus %.0f m), glisse au plus %.1f °, roulis %.1f °, %d roues au sol"),
					V->GetVitesseSolKmh(), RotationDegS, RayonM, VirageRayonMaxM, E.M(TEXT("virage_glisse")), V->GetActorRotation().Roll, V->GetRouesAuSol()));
				E.Verifier(RotationDegS > 0.0 && RayonM <= VirageRayonMaxM, FString::Printf(TEXT("virage 60 : rayon %.1f m (au plus %.0f m), vers la droite"), RayonM, VirageRayonMaxM));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		// S17 (12/11) : les virages arcade, à 60, 80, 100 et 150 km/h (chiffres : ArcadeRayonMaxM, ArcadeT90MaxS)
		for (const double Kmh : { 60.0, 80.0, 100.0, 140.0 })   // 29/11 : 150 → 140 (sous la nouvelle pointe)
		{
			FHotPointT02pEtape Arcade;
			Arcade.Nom = FString::Printf(TEXT("virage arcade %.0f"), Kmh);
			Arcade.Debut = [Kmh](FHotPointT02pEssai& E)
			{
				E.V()->DefinirEntreeGlisseAncienne(false);
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, Kmh);
				E.M(TEXT("va_tourne")) = 0.0;
				E.M(TEXT("va_recul")) = 0.0;
				E.M(TEXT("va_glisse")) = 0.0;
				E.M(TEXT("va_lacet")) = 0.0;
				E.M(TEXT("va_t90")) = -1.0;
				E.M(TEXT("va_a")) = -1.0;
				E.M(TEXT("va_rot")) = 0.0;
			};
			Arcade.Boucle = [Kmh](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Cap = V->GetActorRotation().Yaw;
				if (E.Depuis < 1.0)
				{
					// 1 s tout droit à Kmh
					E.Commander(GazPour(V, Kmh), 0.f, 0.f, false);
					E.M(TEXT("va_prec")) = Cap;
					E.M(TEXT("va_v0")) = V->GetVitesseSolKmh();
					return false;
				}
				// le volant à fond à droite, la vitesse tenue à l'accélérateur
				E.Commander(GazPour(V, Kmh), 0.f, 1.f, false);
				const double T = E.Depuis - 1.0;
				const double Pas = FMath::FindDeltaAngleDegrees(E.M(TEXT("va_prec")), Cap);
				E.M(TEXT("va_prec")) = Cap;
				E.M(TEXT("va_tourne")) += Pas;
				E.M(TEXT("va_recul")) = FMath::Min(E.M(TEXT("va_recul")), Pas);
				E.M(TEXT("va_glisse")) = FMath::Max(E.M(TEXT("va_glisse")), static_cast<double>(FMath::Abs(V->GetGlisseDeg())));
				E.M(TEXT("va_lacet")) = FMath::Max(E.M(TEXT("va_lacet")), static_cast<double>(FMath::Abs(V->GetLacetDegS())));
				if (E.M(TEXT("va_t90")) < 0.0 && E.M(TEXT("va_tourne")) >= 90.0)
				{
					E.M(TEXT("va_t90")) = T;
				}
				if (T >= ArcadeMesureDebutS && E.M(TEXT("va_a")) < 0.0)
				{
					E.M(TEXT("va_a")) = E.M(TEXT("va_tourne"));
					E.M(TEXT("va_ta")) = T;
					E.M(TEXT("va_va")) = V->GetVitesseSolKmh();
				}
				if (T >= ArcadeMesureFinS && E.M(TEXT("va_rot")) == 0.0)
				{
					E.M(TEXT("va_rot")) = (E.M(TEXT("va_tourne")) - E.M(TEXT("va_a"))) / FMath::Max(T - E.M(TEXT("va_ta")), 1e-3);
					E.M(TEXT("va_vm")) = 0.5 * (E.M(TEXT("va_va")) + V->GetVitesseSolKmh());
				}
				if (T < ArcadeDureeS)
				{
					return false;
				}
				const double Rot = E.M(TEXT("va_rot"));
				const double RayonM = E.M(TEXT("va_vm")) / 3.6 / FMath::Max(FMath::DegreesToRadians(FMath::Abs(Rot)), 0.01);
				const double Gardee = V->GetVitesseSolKmh() / FMath::Max(E.M(TEXT("va_v0")), 1.0);
				const double RayonMax = ArcadeRayonMaxM(Kmh);
				const double AccelG = FMath::Square(E.M(TEXT("va_vm")) / 3.6) / FMath::Max(RayonM, 0.1) / 9.81;
				E.Ecrire(FString::Printf(TEXT("virage arcade %.0f : volant à fond à %.0f km/h : %.1f °/s tenus, rayon %.1f m (visé au plus %.0f m), %.2f g ; 90 ° de cap en %.2f s ; lacet au plus %.0f °/s ; glisse au plus %.1f ° (au plus %.0f) ; %.0f %% de la vitesse gardés ; recul du cap au plus %.3f °"),
					Kmh, E.M(TEXT("va_vm")), Rot, RayonM, RayonMax, AccelG, E.M(TEXT("va_t90")), E.M(TEXT("va_lacet")), E.M(TEXT("va_glisse")), ArcadeGlisseMaxDeg, 100.0 * Gardee, -E.M(TEXT("va_recul"))));
				E.Verifier(Rot > 0.0 && RayonM <= RayonMax, FString::Printf(TEXT("virage arcade %.0f : rayon %.1f m (au plus %.0f m), vers la droite"), Kmh, RayonM, RayonMax));
				if (Kmh == ArcadeRueKmh)
				{
					E.Verifier(E.M(TEXT("va_t90")) >= 0.0 && E.M(TEXT("va_t90")) <= ArcadeT90MaxS, FString::Printf(TEXT("virage arcade %.0f : 90 ° de cap en %.2f s (au plus %.1f s)"), Kmh, E.M(TEXT("va_t90")), ArcadeT90MaxS));
				}
				E.Verifier(E.M(TEXT("va_glisse")) <= ArcadeGlisseMaxDeg, FString::Printf(TEXT("virage arcade %.0f : glisse au plus %.1f ° (%.0f au plus) : pas de dérapage non demandé"), Kmh, E.M(TEXT("va_glisse")), ArcadeGlisseMaxDeg));
				E.Verifier(E.M(TEXT("va_recul")) >= -CapBruitDeg, FString::Printf(TEXT("virage arcade %.0f : le cap tourne toujours dans le même sens (aucun tête-à-queue)"), Kmh));
				E.Verifier(Gardee >= ArcadeVitesseGardeeMin, FString::Printf(TEXT("virage arcade %.0f : %.0f %% de la vitesse gardés (au moins %.0f %%)"), Kmh, 100.0 * Gardee, 100.0 * ArcadeVitesseGardeeMin));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			};
			Etapes.Add(Arcade);
		}

		Etapes.Add({ TEXT("gaz-volant 120"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, GazVolantKmh);
				E.M(TEXT("gv_glisse")) = 0.0;
				E.M(TEXT("gv_recul")) = 0.0;
				E.M(TEXT("gv_tourne")) = 0.0;
				E.M(TEXT("gv_roues")) = 4.0;
			},
			[](FHotPointT02pEssai& E)
			{
				// 1 s tout droit à 120 km/h, puis accélérateur et volant à fond (à droite) pendant 3 s
				AHotPointVoiture* V = E.V();
				const double Cap = V->GetActorRotation().Yaw;
				if (E.Depuis < 1.0)
				{
					E.Commander(GazPour(V, GazVolantKmh), 0.f, 0.f, false);
					E.M(TEXT("gv_prec")) = Cap;
					E.M(TEXT("gv_cap0")) = Cap;
					E.M(TEXT("gv_v0")) = V->GetVitesseKmh();
					return false;
				}
				E.Commander(1.f, 0.f, 1.f, false);
				E.M(TEXT("gv_glisse")) = FMath::Max(E.M(TEXT("gv_glisse")), static_cast<double>(FMath::Abs(V->GetGlisseDeg())));
				E.M(TEXT("gv_recul")) = FMath::Min(E.M(TEXT("gv_recul")), FMath::FindDeltaAngleDegrees(E.M(TEXT("gv_prec")), Cap));
				E.M(TEXT("gv_roues")) = FMath::Min(E.M(TEXT("gv_roues")), static_cast<double>(V->GetRouesAuSol()));
				E.M(TEXT("gv_tourne")) = E.M(TEXT("gv_tourne")) + FMath::FindDeltaAngleDegrees(E.M(TEXT("gv_prec")), Cap);
				E.M(TEXT("gv_prec")) = Cap;
				if (E.Depuis < 1.0 + GazVolantDureeS)
				{
					return false;
				}
				const double Kmh = V->GetVitesseKmh();
				E.M(TEXT("glisse120")) = E.M(TEXT("gv_glisse"));
				E.Ecrire(FString::Printf(TEXT("gaz-volant 120 : depuis %.1f km/h, 3 s accélérateur et volant à fond : glisse au plus %.2f ° (visé au plus %.0f), le cap a tourné de %.0f °, recul du cap d'une image à l'autre au plus %.3f °, %.0f km/h à la fin (visé au moins %.0f), roues au sol au moins %.0f"),
					E.M(TEXT("gv_v0")), E.M(TEXT("gv_glisse")), GazVolantGlisseMaxDeg, E.M(TEXT("gv_tourne")), -E.M(TEXT("gv_recul")), Kmh, GazVolantFinMinKmh, E.M(TEXT("gv_roues"))));
				E.Verifier(E.M(TEXT("gv_glisse")) <= GazVolantGlisseMaxDeg, FString::Printf(TEXT("gaz-volant 120 : glisse au plus %.1f ° (%.0f au plus)"), E.M(TEXT("gv_glisse")), GazVolantGlisseMaxDeg));
				E.Verifier(E.M(TEXT("gv_recul")) >= -CapBruitDeg && E.M(TEXT("gv_tourne")) > 0.0, TEXT("gaz-volant 120 : le cap tourne toujours dans le même sens (aucun tête-à-queue)"));
				E.Verifier(Kmh >= GazVolantFinMinKmh, FString::Printf(TEXT("gaz-volant 120 : %.0f km/h à la fin (au moins %.0f)"), Kmh, GazVolantFinMinKmh));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("frein à main 70"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, FreinMainKmh);
				E.M(TEXT("fm_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Glisse = FMath::Abs(V->GetGlisseDeg());
				const double Phase = E.M(TEXT("fm_phase"));
				if (Phase < 1.0)
				{
					// 1 s tout droit à 70 km/h, puis frein à main et volant à fond à droite, sans accélérateur
					E.Commander(GazPour(V, FreinMainKmh), 0.f, 0.f, false);
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.Commander(0.f, 0.f, 1.f, true);
					E.M(TEXT("fm_phase")) = 1.0;
					E.M(TEXT("fm_t0")) = E.Maintenant;
					E.M(TEXT("fm_cap0")) = V->GetActorRotation().Yaw;
					E.M(TEXT("fm_v0")) = V->GetVitesseKmh();
					E.M(TEXT("fm_glisse")) = 0.0;
					E.M(TEXT("fm_t80")) = -1.0;
					return false;
				}
				if (Phase < 2.0)
				{
					// jusqu'à 80° de cap (le conducteur lâche alors), au plus FreinMainDelaiS
					E.Commander(0.f, 0.f, 1.f, true);
					const double T = E.Maintenant - E.M(TEXT("fm_t0"));
					const double Tourne80 = Tourne(V, E.M(TEXT("fm_cap0")));
					E.M(TEXT("fm_glisse")) = FMath::Max(E.M(TEXT("fm_glisse")), Glisse);
					if (Tourne80 >= FreinMainCapDeg)
					{
						E.M(TEXT("fm_t80")) = T;
					}
					else if (T < FreinMainDelaiS)
					{
						return false;
					}
					// lâché : accélérateur seul, volant au milieu
					E.Commander(1.f, 0.f, 0.f, false);
					E.M(TEXT("fm_phase")) = 2.0;
					E.M(TEXT("fm_tl")) = E.Maintenant;
					E.M(TEXT("fm_tourne")) = Tourne80;
					E.M(TEXT("fm_vl")) = V->GetVitesseSolKmh();
					E.M(TEXT("fm_dernier")) = 0.0;
					return false;
				}
				E.Commander(1.f, 0.f, 0.f, false);
				const double T = E.Maintenant - E.M(TEXT("fm_tl"));
				if (Glisse >= RedresseGlisseDeg)
				{
					E.M(TEXT("fm_dernier")) = T;
				}
				if (T < RedresseObservationS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("frein à main 70 : depuis %.0f km/h : %.0f ° de cap en %.2f s (visé %.0f ° en %.1f s au plus), glisse au plus %.1f ° (visé au plus %.0f), %.0f km/h au lâcher ; accélérateur seul : glisse sous %.0f ° pour de bon %.2f s après (visé au plus %.1f s), %.1f ° et %.0f km/h %.1f s après"),
					E.M(TEXT("fm_v0")), E.M(TEXT("fm_tourne")), E.M(TEXT("fm_t80")) >= 0.0 ? E.M(TEXT("fm_t80")) : FreinMainDelaiS, FreinMainCapDeg, FreinMainDelaiS, E.M(TEXT("fm_glisse")),
					FreinMainGlisseMaxDeg, E.M(TEXT("fm_vl")), RedresseGlisseDeg, E.M(TEXT("fm_dernier")), RedresseDelaiS, V->GetGlisseDeg(), V->GetVitesseSolKmh(), RedresseObservationS));
				E.Verifier(E.M(TEXT("fm_t80")) >= 0.0, FString::Printf(TEXT("frein à main 70 : %.0f ° de cap en %.1f s (au moins %.0f °)"), E.M(TEXT("fm_tourne")), FreinMainDelaiS, FreinMainCapDeg));
				E.Verifier(E.M(TEXT("fm_glisse")) <= FreinMainGlisseMaxDeg, FString::Printf(TEXT("frein à main 70 : glisse au plus %.1f ° (%.0f au plus)"), E.M(TEXT("fm_glisse")), FreinMainGlisseMaxDeg));
				E.Verifier(E.M(TEXT("fm_dernier")) <= RedresseDelaiS, FString::Printf(TEXT("frein à main 70 : redressée (glisse sous %.0f °) %.2f s après le lâcher (au plus %.1f s)"), RedresseGlisseDeg, E.M(TEXT("fm_dernier")), RedresseDelaiS));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		// T02u : l'entrée en glisse progressive, puis celle d'avant (F6) dans les mêmes conditions, pour les comparer
		Etapes.Add({ TEXT("entrée en glisse"),
			[](FHotPointT02pEssai& E)
			{
				E.V()->DefinirEntreeGlisseAncienne(false);
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, EntreeKmh);
				E.M(TEXT("eg_phase")) = 0.0;
				E.M(TEXT("eg_passe")) = 0.0;
				E.M(TEXT("eg_depart")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const FHotPointMesuresPoursuite& Mesures = V->GetConduitePoursuite().Mesures();
				const double Passe = E.M(TEXT("eg_passe"));
				const FString Nom = Passe < 0.5 ? TEXT("progressive") : TEXT("d'avant");
				if (E.M(TEXT("eg_phase")) < 1.0)
				{
					// 1 s tout droit à 80 km/h, puis gaz, frein à main et volant à fond à droite
					E.Commander(GazPour(V, EntreeKmh), 0.f, 0.f, false);
					if (E.Depuis - E.M(TEXT("eg_depart")) < 1.0)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 1.f, true);
					E.M(TEXT("eg_phase")) = 1.0;
					E.M(TEXT("eg_t0")) = E.Maintenant;
					E.M(TEXT("eg_v0")) = V->GetVitesseSolKmh();
					E.M(TEXT("eg_t20")) = -1.0;
					E.M(TEXT("eg_acoup")) = 0.0;
					E.M(TEXT("eg_lacet")) = Mesures.LacetDegS;
					E.M(TEXT("eg_tlacet")) = Mesures.NombrePas;
					return false;
				}
				E.Commander(1.f, 0.f, 1.f, true);
				const double T = E.Maintenant - E.M(TEXT("eg_t0"));
				if (E.M(TEXT("eg_t20")) < 0.0 && FMath::Abs(V->GetGlisseDeg()) >= EntreeGlisseDeg)
				{
					E.M(TEXT("eg_t20")) = T;
				}
				// l'à-coup : la variation du lacet sur un dixième de seconde (comme les enregistrements du créateur et ceux de la conduite du
				// pack, à 10 mesures par seconde ; un pas de physique seul mesure aussi la vivacité du volant, gardée exprès)
				if (Mesures.NombrePas - E.M(TEXT("eg_tlacet")) >= EntreeFenetrePas)
				{
					const double Duree = (Mesures.NombrePas - E.M(TEXT("eg_tlacet"))) * EntreePasS;
					E.M(TEXT("eg_acoup")) = FMath::Max(E.M(TEXT("eg_acoup")), FMath::Abs(Mesures.LacetDegS - E.M(TEXT("eg_lacet"))) / Duree);
					E.M(TEXT("eg_lacet")) = Mesures.LacetDegS;
					E.M(TEXT("eg_tlacet")) = Mesures.NombrePas;
				}
				if (T < EntreeDureeS)
				{
					return false;
				}
				const double Gardee = V->GetVitesseSolKmh() / FMath::Max(E.M(TEXT("eg_v0")), 1.0);
				E.Ecrire(FString::Printf(TEXT("entrée en glisse %s : depuis %.0f km/h, gaz, frein à main et volant à fond : 20 ° de glisse en %.2f s, à-coup de rotation au plus %.0f °/s², %.0f km/h après %.1f s (%.0f %% gardés), glisse %.1f °"),
					*Nom, E.M(TEXT("eg_v0")), E.M(TEXT("eg_t20")), E.M(TEXT("eg_acoup")), V->GetVitesseSolKmh(), EntreeDureeS, 100.0 * Gardee, V->GetGlisseDeg()));
				if (Passe < 0.5)
				{
					E.M(TEXT("eg_t20_neuve")) = E.M(TEXT("eg_t20"));
					E.M(TEXT("eg_acoup_neuve")) = E.M(TEXT("eg_acoup"));
					// depuis la ligne droite, le premier coup de volant fait déjà ≈ 250 °/s² à 80 km/h (vivacité gardée exprès) : seule la
					// comparaison avec l'entrée d'avant compte ici ; le plafond fixe est vérifié en virage (étapes « entrée en virage »)
					E.Verifier(E.M(TEXT("eg_t20")) >= EntreeT20MinS && E.M(TEXT("eg_t20")) <= EntreeT20MaxS,
						FString::Printf(TEXT("entrée en glisse progressive : 20 ° en %.2f s (entre %.1f et %.1f s)"), E.M(TEXT("eg_t20")), EntreeT20MinS, EntreeT20MaxS));
					E.Verifier(Gardee >= EntreeVitesseGardeeMin, FString::Printf(TEXT("entrée en glisse progressive : %.0f %% de la vitesse gardés en %.1f s (au moins %.0f %%)"), 100.0 * Gardee, EntreeDureeS, 100.0 * EntreeVitesseGardeeMin));
					// la même chose avec l'entrée d'avant (F6)
					V->DefinirEntreeGlisseAncienne(true);
					E.Commander(0.f, 0.f, 0.f, false);
					Relancer(E, EntreeKmh);
					E.M(TEXT("eg_passe")) = 1.0;
					E.M(TEXT("eg_phase")) = 0.0;
					E.M(TEXT("eg_depart")) = E.Depuis;
					return false;
				}
				E.Verifier(E.M(TEXT("eg_acoup_neuve")) <= EntreeACoupPartMax * E.M(TEXT("eg_acoup")),
					FString::Printf(TEXT("entrée en glisse : à-coup progressive %.0f °/s² au plus %.0f %% de celui d'avant (%.0f °/s²)"), E.M(TEXT("eg_acoup_neuve")), 100.0 * EntreeACoupPartMax, E.M(TEXT("eg_acoup"))));
				V->DefinirEntreeGlisseAncienne(false);
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		// T02u : l'entrée en glisse comme le créateur conduit : lancée à Kmh, déjà en virage (Z et volant à fond EntreeVirageAvantS), puis
		// Espace tenu AppuiS (Z et volant gardés) ; mesures sur DureeS depuis l'appui, passées à Verifier (t20, à-coup sur 0,1 s, glisse la
		// plus forte, vitesse gardée)
		auto EtapeVirage = [](const FString& NomEtape, double Kmh, double AppuiS, double DureeS,
			TFunction<void(FHotPointT02pEssai&, const FString&, double, double, double, double)> Verifier, float GazApres = 1.f, float VolantApres = 1.f,
			TFunction<void(double, float&, float&)> Programme = nullptr) -> FHotPointT02pEtape
		{
			FHotPointT02pEtape Etape;
			Etape.Nom = NomEtape;
			Etape.Debut = [Kmh](FHotPointT02pEssai& E)
			{
				E.V()->DefinirEntreeGlisseAncienne(false);
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, Kmh);
				E.M(TEXT("ev_phase")) = 0.0;
			};
			Etape.Boucle = [NomEtape, Kmh, AppuiS, DureeS, Verifier, GazApres, VolantApres, Programme](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const FHotPointMesuresPoursuite& Mesures = V->GetConduitePoursuite().Mesures();
				const double Phase = E.M(TEXT("ev_phase"));
				if (Phase < 1.0)
				{
					// 1 s tout droit à Kmh, puis Z et volant à fond à droite : la voiture tourne déjà
					E.Commander(GazPour(V, Kmh), 0.f, 0.f, false);
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 1.f, false);
					E.M(TEXT("ev_phase")) = 1.0;
					E.M(TEXT("ev_tv")) = E.Maintenant;
					return false;
				}
				if (Phase < 2.0)
				{
					E.Commander(1.f, 0.f, 1.f, false);
					if (E.Maintenant - E.M(TEXT("ev_tv")) < EntreeVirageAvantS)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 1.f, true);
					E.M(TEXT("ev_phase")) = 2.0;
					E.M(TEXT("ev_t0")) = E.Maintenant;
					E.M(TEXT("ev_v0")) = V->GetVitesseSolKmh();
					E.M(TEXT("ev_t20")) = -1.0;
					E.M(TEXT("ev_acoup")) = 0.0;
					E.M(TEXT("ev_glisse")) = 0.0;
					E.M(TEXT("ev_sortie")) = 0.0;
					E.M(TEXT("ev_fin_somme")) = 0.0;
					E.M(TEXT("ev_fin_nombre")) = 0.0;
					E.M(TEXT("ev_min_apres")) = 1000.0;
					E.M(TEXT("ev_g_bascule")) = -1.0;
					E.M(TEXT("ev_t_rep")) = -1.0;
					E.M(TEXT("ev_drift_perdu")) = 0.0;
					E.M(TEXT("ev_lacet")) = Mesures.LacetDegS;
					E.M(TEXT("ev_tlacet")) = Mesures.NombrePas;
					return false;
				}
				const double T = E.Maintenant - E.M(TEXT("ev_t0"));
				// S17 : après le lâcher d'Espace, le gaz et le volant de l'étape (le gaz tient le drift, le volant règle l'angle)
				// 29/11 (« il sort trop vite du drift, il ne répond pas assez aux touches ») : un programme de touches au clavier après le lâcher
				float GazP = GazApres, VolantP = VolantApres;
				if (Programme && T >= AppuiS)
				{
					Programme(T - AppuiS, GazP, VolantP);
				}
				E.Commander(T < AppuiS ? 1.f : GazP, 0.f, T < AppuiS ? 1.f : VolantP, T < AppuiS);
				const double Glisse = FMath::Abs(V->GetGlisseDeg());
				// 29/11 : la glisse la plus basse une fois le drift posé (0,5 s après le lâcher), le drift perdu en route, et la réponse au
				// volant : 1 s après le lâcher, le temps que la glisse gagne 6° (étape « réponse »)
				if (T >= AppuiS + 0.5)
				{
					E.M(TEXT("ev_min_apres")) = FMath::Min(E.M(TEXT("ev_min_apres")), Glisse);
					E.M(TEXT("ev_drift_perdu")) = FMath::Max(E.M(TEXT("ev_drift_perdu")), Mesures.bDrift ? 0.0 : 1.0);
				}
				if (T >= AppuiS + 1.0 && E.M(TEXT("ev_g_bascule")) < 0.0)
				{
					E.M(TEXT("ev_g_bascule")) = Glisse;
				}
				if (E.M(TEXT("ev_g_bascule")) >= 0.0 && E.M(TEXT("ev_t_rep")) < 0.0 && Glisse >= E.M(TEXT("ev_g_bascule")) + 6.0)
				{
					E.M(TEXT("ev_t_rep")) = T - (AppuiS + 1.0);
				}
				// la glisse moyenne de la dernière seconde, le drift à la fin
				if (T >= DureeS - 1.0)
				{
					E.M(TEXT("ev_fin_somme")) += Glisse;
					E.M(TEXT("ev_fin_nombre")) += 1.0;
				}
				E.M(TEXT("ev_drift")) = Mesures.bDrift ? 1.0 : 0.0;
				if (E.M(TEXT("ev_t20")) < 0.0 && Glisse >= EntreeGlisseDeg)
				{
					E.M(TEXT("ev_t20")) = T;
				}
				E.M(TEXT("ev_glisse")) = FMath::Max(E.M(TEXT("ev_glisse")), Glisse);
				// S17 : la sortie, Espace lâché : le dernier instant où la glisse était encore au-dessus de RedresseGlisseDeg
				if (T >= AppuiS && Glisse >= DerapageSortieGlisseDeg)
				{
					E.M(TEXT("ev_sortie")) = T - AppuiS;
				}
				if (Mesures.NombrePas - E.M(TEXT("ev_tlacet")) >= EntreeFenetrePas)
				{
					const double Duree = (Mesures.NombrePas - E.M(TEXT("ev_tlacet"))) * EntreePasS;
					E.M(TEXT("ev_acoup")) = FMath::Max(E.M(TEXT("ev_acoup")), FMath::Abs(Mesures.LacetDegS - E.M(TEXT("ev_lacet"))) / Duree);
					E.M(TEXT("ev_lacet")) = Mesures.LacetDegS;
					E.M(TEXT("ev_tlacet")) = Mesures.NombrePas;
				}
				if (T < DureeS)
				{
					return false;
				}
				const double Gardee = V->GetVitesseSolKmh() / FMath::Max(E.M(TEXT("ev_v0")), 1.0);
				E.Ecrire(FString::Printf(TEXT("%s : depuis %.0f km/h en virage, Espace %.1f s : 20 ° de glisse en %.2f s, à-coup au plus %.0f °/s² (sur 0,1 s), glisse au plus %.1f °, %.0f %% de la vitesse gardés en %.1f s ; Espace lâché (gaz %.0f, volant %.0f) : glisse sous %.0f ° pour de bon %.2f s après ; dernière seconde : %.1f ° de glisse en moyenne, drift %s"),
					*NomEtape, E.M(TEXT("ev_v0")), AppuiS, E.M(TEXT("ev_t20")), E.M(TEXT("ev_acoup")), E.M(TEXT("ev_glisse")), 100.0 * Gardee, DureeS, GazApres, VolantApres, DerapageSortieGlisseDeg,
					AppuiS < DureeS ? E.M(TEXT("ev_sortie")) : -1.0, E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0), E.M(TEXT("ev_drift")) > 0.0 ? TEXT("tenu") : TEXT("fini")));
				Verifier(E, NomEtape, E.M(TEXT("ev_t20")), E.M(TEXT("ev_acoup")), E.M(TEXT("ev_glisse")), Gardee);
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			};
			return Etape;
		};
		for (const double Kmh : { 50.0, 80.0, 120.0, 140.0 })   // 29/11 : 160 → 140 (sous la nouvelle pointe)
		{
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("entrée en virage %.0f"), Kmh), Kmh, EntreeDureeS, EntreeDureeS,
				[Kmh](FHotPointT02pEssai& E, const FString& Nom, double T20, double ACoup, double GlisseMax, double Gardee)
				{
					const double GardeeMin = Kmh < 60.0 ? EntreeVirageGardee50Min : EntreeVitesseGardeeMin;
					E.Verifier(T20 >= EntreeT20MinS && T20 <= EntreeVirageT20MaxS, FString::Printf(TEXT("%s : 20 ° en %.2f s (entre %.2f et %.2f s)"), *Nom, T20, EntreeT20MinS, EntreeVirageT20MaxS));
					E.Verifier(ACoup <= EntreeVirageACoupMax, FString::Printf(TEXT("%s : à-coup %.0f °/s² (au plus %.0f)"), *Nom, ACoup, EntreeVirageACoupMax));
					E.Verifier(Gardee >= GardeeMin, FString::Printf(TEXT("%s : %.0f %% de la vitesse gardés (au moins %.0f %%)"), *Nom, 100.0 * Gardee, 100.0 * GardeeMin));
				}));
		}
		Etapes.Add(EtapeVirage(TEXT("coup bref 0,3 s"), CoupBrefKmh, CoupBref1S, CoupBrefObservationS,
			[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
			{
				const double Min1 = FMath::Min(CoupBref1GlisseMin, CoupBref1PartGlisse * E.V()->GetConduitePoursuite().GetReglages().glisse_max_deg);
				E.Verifier(GlisseMax >= Min1, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au moins %.1f)"), *Nom, GlisseMax, Min1));
			}));
		Etapes.Add(EtapeVirage(TEXT("coup bref 0,4 s"), CoupBrefKmh, CoupBref2S, CoupBrefObservationS,
			[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
			{
				const double Min2 = FMath::Min(CoupBref2GlisseMin, CoupBref2PartGlisse * E.V()->GetConduitePoursuite().GetReglages().glisse_max_deg);
				E.Verifier(GlisseMax >= Min2, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au moins %.1f)"), *Nom, GlisseMax, Min2));
			}));
		// S17 : le dérapage borné (angle et sortie)
		// S17 (13/11) : la sortie nette se fait gaz lâché (gaz tenu, le drift continue : étapes « drift »)
		Etapes.Add(EtapeVirage(FString::Printf(TEXT("dérapage borné %.0f"), DerapageKmh), DerapageKmh, DerapageAppuiS, DerapageObservationS,
			[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
			{
				E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
				E.Verifier(E.M(TEXT("ev_sortie")) <= DerapageSortieMaxS, FString::Printf(TEXT("%s : gaz lâché, sortie de glisse en %.2f s (au plus %.1f s)"), *Nom, E.M(TEXT("ev_sortie")), DerapageSortieMaxS));
				E.Verifier(E.M(TEXT("ev_drift")) == 0.0, FString::Printf(TEXT("%s : gaz lâché, le drift est fini"), *Nom));
			}, 0.f, 1.f));
		// 29/11 (conduite rouverte : « le dérapage doit marcher entre 40 et 100 km/h ») : les trois essais du drift à 40, 60, 80 et 100 km/h
		for (const double Kmh : DriftVitessesKmh)
		{
			// le drift tenu au gaz, volant au milieu
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift tenu %.0f"), Kmh), Kmh, DriftAppuiS, DriftAppuiS + DriftTenueS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double ACoup, double GlisseMax, double Gardee)
				{
					const double Angle = E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0);
					E.Verifier(E.M(TEXT("ev_drift")) > 0.0, FString::Printf(TEXT("%s : Espace lâché, gaz tenu %.0f s : le drift tient"), *Nom, DriftTenueS));
					// 29/11 : aucun tête-à-queue à vitesse moyenne
					E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f : pas de tête-à-queue)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
					E.Verifier(Angle >= DriftAngleMinDeg && Angle <= DriftAngleMaxDeg, FString::Printf(TEXT("%s : volant au milieu, angle tenu %.1f ° (entre %.0f et %.0f)"), *Nom, Angle, DriftAngleMinDeg, DriftAngleMaxDeg));
					E.Verifier(Gardee >= DriftVitesseGardeeMin, FString::Printf(TEXT("%s : %.0f %% de la vitesse gardés (au moins %.0f %%)"), *Nom, 100.0 * Gardee, 100.0 * DriftVitesseGardeeMin));
					E.Verifier(ACoup <= DriftACoupMax, FString::Printf(TEXT("%s : à-coup %.0f °/s² (au plus %.0f)"), *Nom, ACoup, DriftACoupMax));
				}, 1.f, 0.f));
			// volant gardé dans le virage : plus d'angle
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift braqué %.0f"), Kmh), Kmh, DriftAppuiS, DriftAppuiS + DriftTenueS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double ACoup, double GlisseMax, double)
				{
					const double Angle = E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0);
					E.Verifier(E.M(TEXT("ev_drift")) > 0.0 && Angle >= DriftBraqueMinDeg, FString::Printf(TEXT("%s : volant dans le virage, angle tenu %.1f ° (au moins %.0f), drift tenu"), *Nom, Angle, DriftBraqueMinDeg));
					E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
					E.Verifier(ACoup <= DriftACoupMax, FString::Printf(TEXT("%s : à-coup %.0f °/s² (au plus %.0f)"), *Nom, ACoup, DriftACoupMax));
				}, 1.f, 1.f));
			// contre-braquage : le drift se referme, sans repartir de l'autre côté
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift contre-braqué %.0f"), Kmh), Kmh, DerapageAppuiS, DerapageObservationS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double, double, double)
				{
					const double Angle = E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0);
					E.Verifier(E.M(TEXT("ev_sortie")) <= DriftContreMaxS, FString::Printf(TEXT("%s : volant à l'opposé, glisse sous %.0f ° en %.2f s (au plus %.1f s)"), *Nom, DerapageSortieGlisseDeg, E.M(TEXT("ev_sortie")), DriftContreMaxS));
					E.Verifier(E.M(TEXT("ev_drift")) == 0.0 && Angle <= DriftRetourMaxDeg, FString::Printf(TEXT("%s : le drift est fini, il ne repart pas de l'autre côté (%.1f ° en moyenne à la fin, au plus %.0f)"), *Nom, Angle, DriftRetourMaxDeg));
				}, 1.f, -1.f));
		}
		// 29/11, essai du créateur (drift 15/20 : « il sort trop vite du drift, il ne répond pas assez aux touches ») : ce que fait un joueur
		// au clavier pendant un drift (touches tout ou rien, accélérateur tapoté : guides clavier de Forza Horizon ; DirtFish : moins de gaz,
		// moins d'angle, progressivement). Le drift doit survivre à un gaz lâché bref et à un contre-braquage bref, et l'angle répondre vite
		for (const double Kmh : { 60.0, 80.0 })
		{
			// gaz lâché 0,3 s au milieu du drift, puis repris
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift gaz tapoté %.0f"), Kmh), Kmh, DriftAppuiS, DriftAppuiS + DriftTenueS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
				{
					const double Angle = E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0);
					E.Ecrire(FString::Printf(TEXT("%s : glisse la plus basse %.1f °, drift perdu en route %s, angle de la dernière seconde %.1f °"), *Nom, E.M(TEXT("ev_min_apres")),
						E.M(TEXT("ev_drift_perdu")) > 0.0 ? TEXT("OUI") : TEXT("non"), Angle));
					E.Verifier(E.M(TEXT("ev_drift_perdu")) == 0.0 && E.M(TEXT("ev_drift")) > 0.0, FString::Printf(TEXT("%s : le drift survit à 0,3 s de gaz lâché"), *Nom));
					E.Verifier(E.M(TEXT("ev_min_apres")) >= DriftTapoteMinDeg, FString::Printf(TEXT("%s : glisse au plus bas %.1f ° (au moins %.0f)"), *Nom, E.M(TEXT("ev_min_apres")), DriftTapoteMinDeg));
					E.Verifier(Angle >= DriftAngleMinDeg, FString::Printf(TEXT("%s : gaz repris, angle revenu à %.1f ° (au moins %.0f)"), *Nom, Angle, DriftAngleMinDeg));
					E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
				}, 1.f, 0.f, [](double T, float& Gaz, float& Volant) { Gaz = (T >= 1.0 && T < 1.0 + DriftTapoteS) ? 0.f : 1.f; Volant = 0.f; }));
			// contre-braquage bref (0,25 s) au milieu du drift, gaz tenu, puis volant au milieu
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift contre bref %.0f"), Kmh), Kmh, DriftAppuiS, DriftAppuiS + DriftTenueS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
				{
					const double Angle = E.M(TEXT("ev_fin_somme")) / FMath::Max(E.M(TEXT("ev_fin_nombre")), 1.0);
					E.Ecrire(FString::Printf(TEXT("%s : glisse la plus basse %.1f °, drift perdu en route %s, angle de la dernière seconde %.1f °"), *Nom, E.M(TEXT("ev_min_apres")),
						E.M(TEXT("ev_drift_perdu")) > 0.0 ? TEXT("OUI") : TEXT("non"), Angle));
					E.Verifier(E.M(TEXT("ev_drift_perdu")) == 0.0 && E.M(TEXT("ev_drift")) > 0.0, FString::Printf(TEXT("%s : le drift survit à 0,25 s de contre-braquage"), *Nom));
					E.Verifier(Angle >= DriftAngleMinDeg, FString::Printf(TEXT("%s : volant au milieu, angle revenu à %.1f ° (au moins %.0f)"), *Nom, Angle, DriftAngleMinDeg));
					E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
				}, 1.f, 0.f, [](double T, float& Gaz, float& Volant) { Gaz = 1.f; Volant = (T >= 1.0 && T < 1.0 + DriftContreBrefS) ? -1.f : 0.f; }));
			// réponse : volant au milieu 1 s, puis dans le virage : la glisse gagne 6° en DriftReponseMaxS au plus
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("drift réponse %.0f"), Kmh), Kmh, DriftAppuiS, DriftAppuiS + 2.5,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double, double GlisseMax, double)
				{
					E.Ecrire(FString::Printf(TEXT("%s : volant dans le virage depuis %.1f ° de glisse : +6 ° en %.2f s"), *Nom, E.M(TEXT("ev_g_bascule")), E.M(TEXT("ev_t_rep"))));
					E.Verifier(E.M(TEXT("ev_t_rep")) >= 0.0 && E.M(TEXT("ev_t_rep")) <= DriftReponseMaxS, FString::Printf(TEXT("%s : +6 ° de glisse en %.2f s (au plus %.2f s)"), *Nom, E.M(TEXT("ev_t_rep")), DriftReponseMaxS));
					E.Verifier(GlisseMax <= DerapageGlisseMaxDeg, FString::Printf(TEXT("%s : glisse au plus %.1f ° (au plus %.0f)"), *Nom, GlisseMax, DerapageGlisseMaxDeg));
				}, 1.f, 0.f, [](double T, float& Gaz, float& Volant) { Gaz = 1.f; Volant = T >= 1.0 ? 1.f : 0.f; }));
		}
		for (const double Kmh : { 80.0, 120.0 })
		{
			Etapes.Add(EtapeVirage(FString::Printf(TEXT("glisse longue %.0f"), Kmh), Kmh, GlisseLongueS, GlisseLongueS,
				[](FHotPointT02pEssai& E, const FString& Nom, double, double, double, double Gardee)
				{
					E.Verifier(Gardee >= GlisseLongueGardeeMin, FString::Printf(TEXT("%s : %.0f %% de la vitesse gardés en 3 s (au moins %.0f %%)"), *Nom, 100.0 * Gardee, 100.0 * GlisseLongueGardeeMin));
				}));
		}

		// S17 (13/11) : un civil percuté (mesure demandée par la session chef après la correction de S11)
		Etapes.Add({ TEXT("civil percuté"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, CivilKmh);
				E.M(TEXT("civ_pose")) = 0.0;
				E.M(TEXT("civ_lacet")) = 0.0;
				E.M(TEXT("civ_ecart")) = 0.0;
				E.M(TEXT("civ_tc")) = -1.0;
				E.M(TEXT("civ_vmin")) = 1.0e9;
				if (UHotPointFoule* Foule = UHotPointFoule::Get(E.Monde))
				{
					// les pieds au sol (z = 0), en plein sur la voie de la voiture, tourné vers elle
					const AHotPointCivil* Civil = Foule->FaireApparaitre(TEXT("CIVIL_01"), EHotPointRoleCivil::Passant, FVector(Depart.X + CivilDevantCm, Depart.Y, 0.0), 180.f);
					E.M(TEXT("civ_pose")) = Civil ? 1.0 : 0.0;
				}
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				E.Commander(GazPour(V, CivilKmh), 0.f, 0.f, false);
				const double X = V->GetActorLocation().X - Depart.X;
				if (X < CivilDevantCm - 600.0)
				{
					E.M(TEXT("civ_v0")) = V->GetVitesseSolKmh();
					return false;
				}
				// depuis 6 m avant le civil : le lacet le plus fort, la vitesse la plus basse, l'écart de côté
				E.M(TEXT("civ_lacet")) = FMath::Max(E.M(TEXT("civ_lacet")), static_cast<double>(FMath::Abs(V->GetLacetDegS())));
				E.M(TEXT("civ_vmin")) = FMath::Min(E.M(TEXT("civ_vmin")), static_cast<double>(V->GetVitesseSolKmh()));
				E.M(TEXT("civ_ecart")) = FMath::Max(E.M(TEXT("civ_ecart")), FMath::Abs(V->GetActorLocation().Y - Depart.Y));
				if (E.M(TEXT("civ_tc")) < 0.0 && X >= CivilDevantCm + 300.0)
				{
					E.M(TEXT("civ_tc")) = E.Maintenant;
				}
				if ((E.M(TEXT("civ_tc")) < 0.0 || E.Maintenant - E.M(TEXT("civ_tc")) < CivilObservationS) && E.Depuis < 8.0)
				{
					return false;
				}
				int32 Restants = 0;
				if (UHotPointFoule* Foule = UHotPointFoule::Get(E.Monde))
				{
					Restants = Foule->Civils().Num();
					for (AHotPointCivil* Civil : Foule->Civils())
					{
						Foule->Retirer(Civil);
					}
				}
				const double V0 = FMath::Max(E.M(TEXT("civ_v0")), 1.0);
				E.Ecrire(FString::Printf(TEXT("civil percuté : un civil %s %.0f m devant, voiture tout droit à %.0f km/h : vitesse la plus basse %.0f km/h (%.0f %%), lacet au plus %.0f °/s, écart de côté au plus %.0f cm ; la voiture l'a %s ; %d civil(s) encore là après"),
					E.M(TEXT("civ_pose")) > 0.0 ? TEXT("posé") : TEXT("NON POSÉ"), CivilDevantCm / 100.0, V0, E.M(TEXT("civ_vmin")), 100.0 * E.M(TEXT("civ_vmin")) / V0, E.M(TEXT("civ_lacet")), E.M(TEXT("civ_ecart")),
					E.M(TEXT("civ_tc")) >= 0.0 ? TEXT("dépassé") : TEXT("PAS DÉPASSÉ en 8 s"), Restants));
				E.Verifier(E.M(TEXT("civ_pose")) > 0.0, TEXT("civil percuté : le civil est posé devant la voiture"));
				E.Verifier(E.M(TEXT("civ_tc")) >= 0.0 && E.M(TEXT("civ_vmin")) >= CivilVitesseGardeeMin * V0,
					FString::Printf(TEXT("civil percuté : la voiture garde %.0f %% de sa vitesse (au moins %.0f %%) : un passant n'est pas un mur"), 100.0 * E.M(TEXT("civ_vmin")) / V0, 100.0 * CivilVitesseGardeeMin));
				E.Verifier(E.M(TEXT("civ_lacet")) <= CivilLacetMaxDegS && E.M(TEXT("civ_ecart")) <= CivilEcartMaxCm,
					FString::Printf(TEXT("civil percuté : la voiture ne pivote pas (lacet %.0f °/s, au plus %.0f ; écart %.0f cm, au plus %.0f)"), E.M(TEXT("civ_lacet")), CivilLacetMaxDegS, E.M(TEXT("civ_ecart")), CivilEcartMaxCm));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("R en glissade"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, FreinMainKmh);
				E.M(TEXT("rg_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				// point de vigilance 3 : 1 s tout droit à 70 km/h ; frein à main et volant à fond, gaz et turbo tenus (la jauge se vide) ; au
				// milieu de la glissade, la touche R (Teleporter, à l'arrêt). Dès la première photo du pas à la nouvelle place : l'état de la
				// conduite remis à zéro. Puis relancée tout droit à 70 km/h, sans touche, par la vitesse du corps seulement (pas de nouvelle
				// remise à zéro : c'est celle de R qui est vérifiée ; à l'arrêt, la glisse vaut 0 par définition, en roulant elle se mesure) :
				// 1 s sans glisse. Et aucun bond tout du long
				AHotPointVoiture* V = E.V();
				const FHotPointMesuresPoursuite& M = V->GetConduitePoursuite().Mesures();
				const double Phase = E.M(TEXT("rg_phase"));
				if (Phase < 1.0)
				{
					E.Commander(GazPour(V, FreinMainKmh), 0.f, 0.f, false);
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.Commander(1.f, 0.f, 1.f, true, true);
					E.M(TEXT("rg_phase")) = 1.0;
					E.M(TEXT("rg_t0")) = E.Maintenant;
					return false;
				}
				if (Phase < 2.0)
				{
					E.Commander(1.f, 0.f, 1.f, true, true);
					if (E.Maintenant - E.M(TEXT("rg_t0")) < GlissadeAvantRS)
					{
						return false;
					}
					// la glissade au moment de R : sa glisse, sa vitesse, et ce que R doit remettre à zéro
					E.M(TEXT("rg_glisse_avant")) = FMath::Abs(V->GetGlisseDeg());
					E.M(TEXT("rg_v_avant")) = V->GetVitesseSolKmh();
					E.M(TEXT("rg_turbo_avant")) = M.Turbo01;
					E.M(TEXT("rg_fm_avant")) = M.bFreinMain ? 1.0 : 0.0;
					E.M(TEXT("rg_braquage_avant")) = FMath::Abs(M.BraquageDeg);
					E.Commander(0.f, 0.f, 0.f, false);
					Relancer(E, 0.0);
					E.M(TEXT("rg_phase")) = 2.0;
					E.M(TEXT("rg_tr")) = E.Maintenant;
					E.M(TEXT("rg_z")) = V->GetActorLocation().Z;
					E.M(TEXT("rg_vertical")) = 0.0;
					E.M(TEXT("rg_images")) = 0.0;
					return false;
				}
				E.M(TEXT("rg_vertical")) = FMath::Max(E.M(TEXT("rg_vertical")), FMath::Abs(V->GetActorLocation().Z - E.M(TEXT("rg_z"))));
				if (Phase < 3.0)
				{
					// les premières images après R : tant que la photo vient d'un pas d'avant la nouvelle place, elle montre encore la glissade ;
					// la première photo d'un pas à la nouvelle place montre la voiture arrêtée par R
					const double T = E.Maintenant - E.M(TEXT("rg_tr"));
					E.M(TEXT("rg_images")) += 1.0;
					if (M.VitesseSolKmh >= GlissadeArretKmh && T < GlissadePhotoMaxS)
					{
						return false;
					}
					E.M(TEXT("rg_photo_t")) = T;
					E.M(TEXT("rg_photo_kmh")) = M.VitesseSolKmh;
					E.M(TEXT("rg_turbo_apres")) = M.Turbo01;
					E.M(TEXT("rg_fm_apres")) = M.bFreinMain ? 1.0 : 0.0;
					E.M(TEXT("rg_braquage_apres")) = FMath::Abs(M.BraquageDeg);
					// relancée tout droit, sans touche : la vitesse du corps seulement
					V->GetCorps()->SetPhysicsLinearVelocity(V->GetActorForwardVector() * (FreinMainKmh / 0.036));
					E.M(TEXT("rg_phase")) = 3.0;
					E.M(TEXT("rg_tl")) = E.Maintenant;
					E.M(TEXT("rg_glisse_apres")) = 0.0;
					return false;
				}
				E.M(TEXT("rg_glisse_apres")) = FMath::Max(E.M(TEXT("rg_glisse_apres")), static_cast<double>(FMath::Abs(V->GetGlisseDeg())));
				if (E.Maintenant - E.M(TEXT("rg_tl")) < GlissadeApresRS)
				{
					return false;
				}
				// la valeur de remise à zéro du turbo (plein) : celle d'une mesure neuve (Reinitialiser)
				const double TurboRemis = FHotPointMesuresPoursuite().Turbo01;
				const double Roule = V->GetVitesseSolKmh();
				E.Ecrire(FString::Printf(TEXT("R en glissade : touche R à %.0f km/h, glisse %.1f °, frein à main %s, braquage %.1f °, turbo %.1f %% ; première photo à la nouvelle place %.3f s (%lld image(s)) après R, à %.2f km/h : turbo %.1f %% (plein : %.0f %%), frein à main %s, braquage %.2f ° (visé sous %.0f) ; relancée à %.0f km/h sans touche : glisse au plus %.2f ° en %.1f s (visé sous %.0f), %.1f km/h à la fin ; plus grand mouvement vertical %.2f cm (visé sous %.0f)"),
					E.M(TEXT("rg_v_avant")), E.M(TEXT("rg_glisse_avant")), E.M(TEXT("rg_fm_avant")) > 0.0 ? TEXT("tiré") : TEXT("LÂCHÉ"), E.M(TEXT("rg_braquage_avant")), 100.0 * E.M(TEXT("rg_turbo_avant")),
					E.M(TEXT("rg_photo_t")), FMath::RoundToInt(E.M(TEXT("rg_images"))), E.M(TEXT("rg_photo_kmh")), 100.0 * E.M(TEXT("rg_turbo_apres")), 100.0 * TurboRemis,
					E.M(TEXT("rg_fm_apres")) > 0.0 ? TEXT("TIRÉ") : TEXT("lâché"), E.M(TEXT("rg_braquage_apres")), GlissadeBraquageMaxDeg, FreinMainKmh, E.M(TEXT("rg_glisse_apres")), GlissadeApresRS,
					GlissadeGlisseMaxDeg, Roule, E.M(TEXT("rg_vertical")), GlissadeVerticalMaxCm));
				E.Verifier(E.M(TEXT("rg_glisse_avant")) >= GlissadeGlisseMinDeg, FString::Printf(TEXT("R en glissade : la voiture glissait au moment de R (%.1f °)"), E.M(TEXT("rg_glisse_avant"))));
				E.Verifier(E.M(TEXT("rg_fm_avant")) > 0.0 && E.M(TEXT("rg_braquage_avant")) > GlissadeBraquageMaxDeg && E.M(TEXT("rg_turbo_avant")) <= TurboRemis - GlissadeTurboVideMin,
					FString::Printf(TEXT("R en glissade : au moment de R, frein à main tiré, roues braquées (%.1f °, plus de %.0f), turbo entamé (%.1f %%, %.0f %% vidés au moins)"),
						E.M(TEXT("rg_braquage_avant")), GlissadeBraquageMaxDeg, 100.0 * E.M(TEXT("rg_turbo_avant")), 100.0 * GlissadeTurboVideMin));
				E.Verifier(E.M(TEXT("rg_photo_kmh")) < GlissadeArretKmh, FString::Printf(TEXT("R en glissade : la photo du pas montre la voiture arrêtée par R en %.1f s au plus (%.2f km/h après %.3f s)"),
					GlissadePhotoMaxS, E.M(TEXT("rg_photo_kmh")), E.M(TEXT("rg_photo_t"))));
				E.Verifier(FMath::IsNearlyEqual(E.M(TEXT("rg_turbo_apres")), TurboRemis, 1.0e-3), FString::Printf(TEXT("R en glissade : turbo remis à %.0f %% dès la première photo (%.2f %%)"),
					100.0 * TurboRemis, 100.0 * E.M(TEXT("rg_turbo_apres"))));
				// condition seulement : le frein à main de la photo suit la touche du pas, lâchée avant R ; ce sont le turbo et le braquage
				// qui prouvent la remise à zéro
				E.Verifier(E.M(TEXT("rg_fm_apres")) == 0.0, TEXT("R en glissade : touche de frein à main lâchée à la première photo (condition)"));
				E.Verifier(E.M(TEXT("rg_braquage_apres")) < GlissadeBraquageMaxDeg, FString::Printf(TEXT("R en glissade : roues droites dès la première photo (braquage %.2f °, sous %.0f °)"),
					E.M(TEXT("rg_braquage_apres")), GlissadeBraquageMaxDeg));
				E.Verifier(E.M(TEXT("rg_glisse_apres")) < GlissadeGlisseMaxDeg && Roule >= GlissadeRoulePart * FreinMainKmh,
					FString::Printf(TEXT("R en glissade : relancée tout droit sans touche, glisse au plus %.2f ° en %.1f s (sous %.0f °), en roulant (%.1f km/h, au moins %.0f)"),
						E.M(TEXT("rg_glisse_apres")), GlissadeApresRS, GlissadeGlisseMaxDeg, Roule, GlissadeRoulePart * FreinMainKmh));
				E.Verifier(E.M(TEXT("rg_vertical")) < GlissadeVerticalMaxCm, FString::Printf(TEXT("R en glissade : aucun bond (mouvement vertical %.2f cm, sous %.0f cm)"), E.M(TEXT("rg_vertical")), GlissadeVerticalMaxCm));
				return true;
			} });

		Etapes.Add({ TEXT("bordure"),
			[](FHotPointT02pEssai& E)
			{
				E.Commander(1.f, 0.f, 0.f, false);
				Relancer(E, BordureKmh, BordureDebutX - BordureElanCm, VoieBordureY);
				E.M(TEXT("b_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				// la vitesse tenue à l'accélérateur, tout droit ; l'instant où la sphère de sonde des roues avant atteint le bord de la marche
				AHotPointVoiture* V = E.V();
				E.Commander(GazPour(V, BordureKmh), 0.f, 0.f, false);
				const FHotPointLigneConduitePoursuite& R = V->GetConduitePoursuite().GetReglages();
				const FRotator Assiette = V->GetActorRotation();
				if (E.M(TEXT("b_phase")) < 1.0)
				{
					if (V->GetActorLocation().X + R.demi_empattement_cm + R.rayon_sonde_cm < BordureDebutX)
					{
						if (E.Depuis > 6.0)
						{
							E.Verifier(false, TEXT("bordure : la marche n'est pas atteinte en 6 s"));
							return true;
						}
						return false;
					}
					E.M(TEXT("b_phase")) = 1.0;
					E.M(TEXT("b_t0")) = E.Maintenant;
					E.M(TEXT("b_v")) = V->GetVitesseKmh();
					E.M(TEXT("b_dernier")) = 0.0;
					E.M(TEXT("b_roues")) = 4.0;
					E.M(TEXT("b_images")) = 0.0;
					E.M(TEXT("b_roulis")) = 0.0;
					E.M(TEXT("b_tangage")) = 0.0;
				}
				const double T = E.Maintenant - E.M(TEXT("b_t0"));
				const int32 Roues = V->GetRouesAuSol();
				if (Roues < 4)
				{
					E.M(TEXT("b_dernier")) = T;
					E.M(TEXT("b_images")) += 1.0;
				}
				E.M(TEXT("b_roues")) = FMath::Min(E.M(TEXT("b_roues")), static_cast<double>(Roues));
				E.M(TEXT("b_roulis")) = FMath::Max(E.M(TEXT("b_roulis")), static_cast<double>(FMath::Abs(Assiette.Roll)));
				E.M(TEXT("b_tangage")) = FMath::Max(E.M(TEXT("b_tangage")), static_cast<double>(FMath::Abs(Assiette.Pitch)));
				if (T < BordureObservationS)
				{
					return false;
				}
				const double SurMarche = V->GetActorLocation().Z - Hauteur(V) - BordureHauteurCm;
				E.Ecrire(FString::Printf(TEXT("bordure : marche de %.0f cm prise à %.0f km/h : 4 roues au sol de nouveau %.2f s après (visé au plus %.1f s ; %.0f images à moins de 4 roues, au moins %.0f roues), roulis au plus %.1f °, tangage au plus %.1f ° (visés sous %.0f) ; %.1f s après : caisse à %.1f cm de sa hauteur sur la marche, %.0f km/h"),
					BordureHauteurCm, E.M(TEXT("b_v")), E.M(TEXT("b_dernier")), BordureReposeS, E.M(TEXT("b_images")), E.M(TEXT("b_roues")), E.M(TEXT("b_roulis")), E.M(TEXT("b_tangage")), BordureAssietteMaxDeg,
					BordureObservationS, SurMarche, V->GetVitesseKmh()));
				E.Verifier(E.M(TEXT("b_dernier")) <= BordureReposeS, FString::Printf(TEXT("bordure : 4 roues au sol de nouveau en %.2f s (au plus %.1f s)"), E.M(TEXT("b_dernier")), BordureReposeS));
				E.Verifier(E.M(TEXT("b_roulis")) < BordureAssietteMaxDeg && E.M(TEXT("b_tangage")) < BordureAssietteMaxDeg,
					FString::Printf(TEXT("bordure : roulis %.1f ° et tangage %.1f ° sous %.0f ° (pas de tonneau)"), E.M(TEXT("b_roulis")), E.M(TEXT("b_tangage")), BordureAssietteMaxDeg));
				E.Verifier(FMath::Abs(SurMarche) < 5.0 && V->GetRouesAuSol() == 4, TEXT("bordure : sur la marche, sur ses 4 roues"));
				E.Commander(0.f, 1.f, 0.f, false);
				return true;
			} });

		Etapes.Add({ TEXT("saut"),
			[](FHotPointT02pEssai& E)
			{
				// lâchée 2 m plus haut que posée, le nez levé de 20°, sans vitesse
				E.Commander(0.f, 0.f, 0.f, false);
				E.V()->Teleporter(FTransform(FRotator(SautTangageDeg, 0.0, 0.0), FVector(Depart.X, Depart.Y, Hauteur(E.V()) + SautHauteurCm)), 0.f);
				E.M(TEXT("saut_pose")) = -1.0;
				E.M(TEXT("saut_air")) = 0.0;
				E.M(TEXT("saut_haut")) = 1.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Haut = HautZ(V);
				if (E.M(TEXT("saut_pose")) < 0.0)
				{
					// d'abord en l'air (la photo du pas d'avant la téléportation ne compte pas), puis posée roues en bas
					if (V->GetRouesAuSol() == 0)
					{
						E.M(TEXT("saut_air")) = 1.0;
					}
					if (E.M(TEXT("saut_air")) > 0.5 && V->GetRouesAuSol() == 4 && Haut > SautHautMin)
					{
						E.M(TEXT("saut_pose")) = E.Depuis;
					}
					else if (E.Depuis > 4.0)
					{
						E.Verifier(false, FString::Printf(TEXT("saut : pas retombée sur ses 4 roues en 4 s (haut · Z %.2f, %d roues)"), Haut, V->GetRouesAuSol()));
						return true;
					}
					return false;
				}
				// encore 1 s : elle reste sur ses roues
				E.M(TEXT("saut_haut")) = FMath::Min(E.M(TEXT("saut_haut")), Haut);
				if (E.Depuis < E.M(TEXT("saut_pose")) + 1.0)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("saut : lâchée à %.0f cm, nez levé de %.0f ° : sur ses 4 roues, haut · Z > %.1f, en %.2f s (visé au plus %.1f s) ; haut · Z au moins %.3f la seconde d'après"),
					SautHauteurCm, SautTangageDeg, SautHautMin, E.M(TEXT("saut_pose")), SautDelaiS, E.M(TEXT("saut_haut"))));
				E.Verifier(E.M(TEXT("saut_pose")) <= SautDelaiS, FString::Printf(TEXT("saut : retombée roues en bas en %.2f s (au plus %.1f s)"), E.M(TEXT("saut_pose")), SautDelaiS));
				E.Verifier(E.M(TEXT("saut_haut")) > SautHautMin, TEXT("saut : elle reste sur ses roues après"));
				return true;
			} });

		Etapes.Add({ TEXT("toit"),
			[](FHotPointT02pEssai& E)
			{
				// posée sur le toit, juste au-dessus du sol, sans vitesse ; personne ne touche à rien
				E.Commander(0.f, 0.f, 0.f, false);
				const double DemiHauteur = E.V()->DemiBoiteCm.Z;
				E.V()->Teleporter(FTransform(FRotator(0.0, 0.0, 180.0), FVector(Depart.X, Depart.Y, DemiHauteur + 6.0)), 0.f);
				E.M(TEXT("toit_remise")) = -1.0;
				E.M(TEXT("toit_roues")) = -1.0;
				E.M(TEXT("toit_avant")) = -1.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				const double Haut = HautZ(V);
				if (E.M(TEXT("toit_remise")) < 0.0)
				{
					if (Haut > SautHautMin)
					{
						E.M(TEXT("toit_remise")) = E.Depuis;
					}
					else
					{
						// sur le toit jusqu'à la remise : le haut de la voiture le plus haut
						E.M(TEXT("toit_avant")) = FMath::Max(E.M(TEXT("toit_avant")), Haut);
					}
				}
				if (E.M(TEXT("toit_roues")) < 0.0)
				{
					if (E.M(TEXT("toit_remise")) >= 0.0 && V->GetRouesAuSol() == 4 && Haut > SautHautMin)
					{
						E.M(TEXT("toit_roues")) = E.Depuis;
					}
					else if (E.Depuis > 5.0)
					{
						E.Verifier(false, FString::Printf(TEXT("toit : pas remise sur ses roues en 5 s (haut · Z %.2f)"), Haut));
						return true;
					}
					return false;
				}
				if (E.Depuis < E.M(TEXT("toit_roues")) + 0.5)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("toit : posée sur le toit (haut · Z au plus %.2f avant la remise) ; remise à plat %.2f s après, sur ses 4 roues %.2f s après (visé entre %.1f et %.1f s) ; 0,5 s plus tard : haut · Z %.3f, %d roues"),
					E.M(TEXT("toit_avant")), E.M(TEXT("toit_remise")), E.M(TEXT("toit_roues")), ToitMinS, ToitMaxS, Haut, V->GetRouesAuSol()));
				E.Verifier(E.M(TEXT("toit_roues")) >= ToitMinS && E.M(TEXT("toit_roues")) <= ToitMaxS,
					FString::Printf(TEXT("toit : remise sur ses roues en %.2f s (entre %.1f et %.1f s)"), E.M(TEXT("toit_roues")), ToitMinS, ToitMaxS));
				E.Verifier(Haut > SautHautMin && V->GetRouesAuSol() == 4, TEXT("toit : elle reste sur ses roues après"));
				return true;
			} });

		Etapes.Add({ TEXT("choc côté"),
			[](FHotPointT02pEssai& E)
			{
				// la voiture du joueur à l'arrêt, personne ne touche à rien ; une 2e voiture à 6,5 m sur sa droite, le nez vers sa portière
				E.Commander(0.f, 0.f, 0.f, false);
				Relancer(E, 0.0, ChocX, ChocY);
				PoserAutre(E, FTransform(FRotator(0.0, -90.0, 0.0), FVector(ChocX + ChocPortiereXCm, ChocY + ChocEcartCm, Hauteur(E.V()))));
				E.M(TEXT("choc_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* V = E.V();
				AHotPointVoiture* Autre = E.Autre.Get();
				if (!E.Verifier(Autre != nullptr, TEXT("choc côté : la 2e voiture est posée")))
				{
					return true;
				}
				FHotPointEntreesVoiture Touches;
				const double Phase = E.M(TEXT("choc_phase"));
				if (Phase < 1.0)
				{
					// 1 s pour que les deux soient posées, puis la 2e est lancée à 50 km/h (accélérateur tenu jusqu'au choc)
					if (E.Depuis < 1.0)
					{
						return false;
					}
					Touches.Gaz = 1.f;
					Autre->DefinirEntrees(Touches);
					Autre->Teleporter(FTransform(FRotator(0.0, -90.0, 0.0), Autre->GetActorLocation()), static_cast<float>(ChocKmh / 0.036));
					E.M(TEXT("choc_phase")) = 1.0;
					E.M(TEXT("choc_tl")) = E.Maintenant;
					E.M(TEXT("choc_cap0")) = V->GetActorRotation().Yaw;
					E.M(TEXT("choc_vautre")) = 0.0;
					return false;
				}
				if (Phase < 2.0)
				{
					// la vitesse de la 2e voiture au choc : la plus grande avant (à l'image du choc, elle a déjà donné sa vitesse)
					Touches.Gaz = GazPour(Autre, ChocKmh);
					Autre->DefinirEntrees(Touches);
					E.M(TEXT("choc_vautre")) = FMath::Max(E.M(TEXT("choc_vautre")), static_cast<double>(Autre->GetVitesseKmh()));
					if (V->GetVitesseSolKmh() < 2.f && FMath::Abs(V->GetLacetDegS()) < 2.f)
					{
						if (E.Maintenant - E.M(TEXT("choc_tl")) > 2.0)
						{
							E.Verifier(false, TEXT("choc côté : la 2e voiture n'a pas touché en 2 s"));
							return true;
						}
						return false;
					}
					E.M(TEXT("choc_phase")) = 2.0;
					E.M(TEXT("choc_tc")) = E.Maintenant;
					E.M(TEXT("choc_cap")) = 0.0;
					E.M(TEXT("choc_lacet")) = 0.0;
					E.M(TEXT("choc_dernier")) = 0.0;
					E.M(TEXT("choc_vmax")) = 0.0;
				}
				// après le choc : la 2e voiture freine ; la voiture touchée, personne au volant, garde-t-elle son cap ?
				Touches.Frein = 1.f;
				Autre->DefinirEntrees(Touches);
				const double T = E.Maintenant - E.M(TEXT("choc_tc"));
				const double Lacet = FMath::Abs(V->GetLacetDegS());
				E.M(TEXT("choc_cap")) = FMath::Max(E.M(TEXT("choc_cap")), FMath::Abs(Tourne(V, E.M(TEXT("choc_cap0")))));
				E.M(TEXT("choc_lacet")) = FMath::Max(E.M(TEXT("choc_lacet")), Lacet);
				E.M(TEXT("choc_vmax")) = FMath::Max(E.M(TEXT("choc_vmax")), static_cast<double>(V->GetVitesseSolKmh()));
				if (Lacet >= ChocLacetDegS)
				{
					E.M(TEXT("choc_dernier")) = T;
				}
				if (T < ChocObservationS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("choc côté : 2e voiture à %.0f km/h dans la portière (%.0f cm derrière le centre) : poussée à %.1f km/h au plus, rotation au plus %.0f °/s, cap changé de %.1f ° au plus (visé au plus %.0f), rotation sous %.0f °/s pour de bon %.2f s après le choc (visé au plus %.1f s) ; à la fin : cap changé de %.1f °, %.1f km/h, %d roues au sol"),
					E.M(TEXT("choc_vautre")), -ChocPortiereXCm, E.M(TEXT("choc_vmax")), E.M(TEXT("choc_lacet")), E.M(TEXT("choc_cap")), ChocCapMaxDeg, ChocLacetDegS, E.M(TEXT("choc_dernier")), ChocDelaiS,
					Tourne(V, E.M(TEXT("choc_cap0"))), V->GetVitesseSolKmh(), V->GetRouesAuSol()));
				E.Verifier(E.M(TEXT("choc_vautre")) >= ChocKmh - 5.0, FString::Printf(TEXT("choc côté : la 2e voiture touche à %.0f km/h (%.0f visés)"), E.M(TEXT("choc_vautre")), ChocKmh));
				E.Verifier(E.M(TEXT("choc_cap")) <= ChocCapMaxDeg, FString::Printf(TEXT("choc côté : cap changé de %.1f ° au plus (%.0f au plus)"), E.M(TEXT("choc_cap")), ChocCapMaxDeg));
				E.Verifier(E.M(TEXT("choc_dernier")) <= ChocDelaiS, FString::Printf(TEXT("choc côté : rotation sous %.0f °/s en %.2f s (au plus %.1f s)"), ChocLacetDegS, E.M(TEXT("choc_dernier")), ChocDelaiS));
				RetirerAutre(E);
				return true;
			} });

		Etapes.Add({ TEXT("garée en pente"),
			[](FHotPointT02pEssai& E)
			{
				// point de vigilance 2 : une voiture posée sur la dalle inclinée, en travers de la pente, que personne ne conduit
				const FTransform Pente = PenteTransform();
				const FQuat Rotation = Pente.GetRotation() * FQuat(FVector::UpVector, FMath::DegreesToRadians(PenteCapDeg));
				const FVector Dessus = Pente.GetLocation() + Pente.GetRotation().RotateVector(FVector(0.0, 0.0, 0.5 * PenteEpaisseurCm));
				PoserAutre(E, FTransform(Rotation, Dessus + Pente.GetRotation().RotateVector(FVector(0.0, 0.0, Hauteur(E.V()) + 1.0))));
				E.M(TEXT("pente_phase")) = 0.0;
			},
			[](FHotPointT02pEssai& E)
			{
				AHotPointVoiture* Autre = E.Autre.Get();
				if (!E.Verifier(Autre != nullptr, TEXT("garée en pente : la voiture est posée")))
				{
					return true;
				}
				const FVector Ici = Autre->GetActorLocation();
				if (E.M(TEXT("pente_phase")) < 1.0)
				{
					if (E.Depuis < PenteAttenteS)
					{
						return false;
					}
					E.M(TEXT("pente_phase")) = 1.0;
					E.M(TEXT("pente_x")) = Ici.X;
					E.M(TEXT("pente_y")) = Ici.Y;
					E.M(TEXT("pente_z")) = Ici.Z;
					E.M(TEXT("pente_depl")) = 0.0;
					E.M(TEXT("pente_v")) = 0.0;
					E.M(TEXT("pente_w")) = 0.0;
					E.M(TEXT("pente_roues")) = 4.0;
					return false;
				}
				const double Deplacement = FVector::Dist(Ici, FVector(E.M(TEXT("pente_x")), E.M(TEXT("pente_y")), E.M(TEXT("pente_z"))));
				E.M(TEXT("pente_depl")) = FMath::Max(E.M(TEXT("pente_depl")), Deplacement);
				E.M(TEXT("pente_v")) = FMath::Max(E.M(TEXT("pente_v")), Autre->GetCorps()->GetPhysicsLinearVelocity().Size());
				E.M(TEXT("pente_w")) = FMath::Max(E.M(TEXT("pente_w")), Autre->GetCorps()->GetPhysicsAngularVelocityInDegrees().Size());
				E.M(TEXT("pente_roues")) = FMath::Min(E.M(TEXT("pente_roues")), static_cast<double>(Autre->GetRouesAuSol()));
				if (E.Depuis < PenteAttenteS + PenteDureeS)
				{
					return false;
				}
				E.Ecrire(FString::Printf(TEXT("garée en pente : sol incliné de %.0f °, en travers à %.0f °, mode %s, personne au volant : en %.0f s, déplacement au plus %.2f cm (visé sous %.0f), vitesse au plus %.2f cm/s, rotation au plus %.3f °/s, roues au sol au moins %.0f"),
					PenteDeg, PenteCapDeg, Autre->GetModeConduite() == EHotPointModeConduite::Poursuite ? TEXT("poursuite") : TEXT("pack"), PenteDureeS, E.M(TEXT("pente_depl")),
					PenteDeplacementMaxCm, E.M(TEXT("pente_v")), E.M(TEXT("pente_w")), E.M(TEXT("pente_roues"))));
				E.Verifier(Autre->GetModeConduite() == EHotPointModeConduite::Poursuite && Autre->GetController() == nullptr, TEXT("garée en pente : conduite neuve, personne au volant"));
				E.Verifier(E.M(TEXT("pente_roues")) >= 4.0, TEXT("garée en pente : sur ses 4 roues"));
				E.Verifier(E.M(TEXT("pente_depl")) < PenteDeplacementMaxCm, FString::Printf(TEXT("garée en pente : elle ne descend pas (%.2f cm en %.0f s, sous %.0f cm)"), E.M(TEXT("pente_depl")), PenteDureeS, PenteDeplacementMaxCm));
				E.Verifier(E.M(TEXT("pente_v")) < PenteVitesseMaxCmS && E.M(TEXT("pente_w")) < PenteRotationMaxDegS,
					FString::Printf(TEXT("garée en pente : elle ne tremble pas (vitesse %.2f cm/s, rotation %.3f °/s)"), E.M(TEXT("pente_v")), E.M(TEXT("pente_w"))));
				RetirerAutre(E);
				return true;
			} });

		Etapes.Add({ TEXT("mêmes chiffres"), nullptr, [](FHotPointT02pEssai& E)
		{
			// les chiffres de cette cadence, écrits pour les autres ; comparés à ceux des autres cadences de la même compilation et du même CSV
			const int32 Cadence = FMath::RoundToInt(E.M(TEXT("cadence")));
			const FString Sig = Signature();
			const double Cent = E.M(TEXT("cent"));
			const double Glisse = E.M(TEXT("glisse120"));
			FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*HotPointT02pMonde::Dossier());
			const TArray<FString> Lignes = { TEXT("signature=") + Sig, FString::Printf(TEXT("cent=%.4f"), Cent), FString::Printf(TEXT("glisse120=%.4f"), Glisse) };
			FFileHelper::SaveStringArrayToFile(Lignes, *FichierChiffres(Cadence), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			int32 Comparees = 0;
			for (const int32 Autre : { 30, 60, 144 })
			{
				TArray<FString> Lues;
				if (Autre == Cadence || !FFileHelper::LoadFileToStringArray(Lues, *FichierChiffres(Autre)))
				{
					continue;
				}
				FString SigLue;
				double CentLu = -1.0, GlisseLue = -1.0;
				for (const FString& Ligne : Lues)
				{
					FString Cle, Valeur;
					if (Ligne.Split(TEXT("="), &Cle, &Valeur))
					{
						if (Cle == TEXT("signature"))
						{
							SigLue = Valeur;
						}
						else if (Cle == TEXT("cent"))
						{
							CentLu = FCString::Atod(*Valeur);
						}
						else if (Cle == TEXT("glisse120"))
						{
							GlisseLue = FCString::Atod(*Valeur);
						}
					}
				}
				if (SigLue != Sig || CentLu <= 0.0 || GlisseLue <= 0.0)
				{
					E.Ecrire(FString::Printf(TEXT("mêmes chiffres : %d i/s : pas de mesure de cette compilation et de ce CSV (pas comparée)"), Autre));
					continue;
				}
				++Comparees;
				const double EcartCent = FMath::Abs(Cent - CentLu) / FMath::Max(0.5 * (Cent + CentLu), 1e-6);
				const double EcartGlisse = FMath::Abs(Glisse - GlisseLue) / FMath::Max(0.5 * (Glisse + GlisseLue), 1e-6);
				E.Ecrire(FString::Printf(TEXT("mêmes chiffres : %d i/s contre %d i/s : 0-100 %.3f s contre %.3f s (écart %.2f %%), glisse de gaz-volant 120 %.3f ° contre %.3f ° (écart %.2f %%) ; visé sous %.0f %%"),
					Cadence, Autre, Cent, CentLu, 100.0 * EcartCent, Glisse, GlisseLue, 100.0 * EcartGlisse, 100.0 * MemesChiffresPart));
				E.Verifier(EcartCent <= MemesChiffresPart, FString::Printf(TEXT("mêmes chiffres : 0-100 à %d et %d i/s à %.2f %% (sous %.0f %%)"), Cadence, Autre, 100.0 * EcartCent, 100.0 * MemesChiffresPart));
				E.Verifier(EcartGlisse <= MemesChiffresPart, FString::Printf(TEXT("mêmes chiffres : glisse de gaz-volant 120 à %d et %d i/s à %.2f %% (sous %.0f %%)"), Cadence, Autre, 100.0 * EcartGlisse, 100.0 * MemesChiffresPart));
			}
			E.Ecrire(FString::Printf(TEXT("mêmes chiffres : %d i/s : 0-100 %.3f s, glisse de gaz-volant 120 %.3f ° ; comparés à %d autre(s) cadence(s) de la même compilation et du même CSV%s"),
				Cadence, Cent, Glisse, Comparees, Comparees == 0 ? TEXT(" (les autres cadences les compareront)") : TEXT("")));
			return true;
		} });
	}

	/** Une boîte du décor de l'essai (cube de base de 100 cm, mis à l'échelle), qui bloque tout (les sondes des roues aussi) */
	static AStaticMeshActor* PoserBoite(UWorld* Monde, UStaticMesh* Cube, const FTransform& Place)
	{
		AStaticMeshActor* Boite = Monde->SpawnActor<AStaticMeshActor>(Place.GetLocation(), Place.Rotator());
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
	 * Le sol plat de 2 km, un départ de joueur, le mode de jeu du prototype (le joueur apparaît à pied) ; pour la tâche 4, sur le côté :
	 * la marche de l'étape « bordure » et la dalle inclinée de l'étape « garée en pente »
	 */
	static bool CreerMonde(FAutomationTestBase* Test)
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
		const FVector TailleMarche(BordureLongueurCm, BordureLargeurCm, BordureHauteurCm);
		AStaticMeshActor* Marche = PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(BordureDebutX + 0.5 * BordureLongueurCm, VoieBordureY, 0.5 * BordureHauteurCm),
			TailleMarche / 100.0));
		AStaticMeshActor* Pente = PoserBoite(Monde, Cube, PenteTransform());
		if (!Test->TestNotNull(TEXT("Sol"), Sol) || !Test->TestNotNull(TEXT("Marche (bordure)"), Marche) || !Test->TestNotNull(TEXT("Dalle (pente)"), Pente))
		{
			return false;
		}
		Monde->SpawnActor<APlayerStart>(Depart + FVector(0.f, -800.f, 20.f), FRotator::ZeroRotator);
		return true;
	}
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FHotPointT02pPlatTest, "HotPoint.T02p.Plat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
void FHotPointT02pPlatTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
	// le jeu à 30, 60 et 144 images par seconde (la physique reste à 60 pas par seconde) : les mêmes chiffres
	for (const TCHAR* Cadence : { TEXT("30"), TEXT("60"), TEXT("144") })
	{
		OutBeautifiedNames.Add(Cadence);
		OutTestCommands.Add(Cadence);
	}
}

bool FHotPointT02pPlatTest::RunTest(const FString& Parameters)
{
	// la conduite de départ normale (mode_pack_au_depart du CSV : la conduite neuve), même si un essai T02z interrompu a laissé le pack forcé
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!HotPointT02pPlat::CreerMonde(this))
	{
		return false;
	}
	const int32 Cadence = FCString::Atoi(*Parameters);
	HotPointT02pMonde::TempsFixe(Cadence);
	auto Preparer = [Cadence](FHotPointT02pEssai& E)
	{
		HotPointT02pMonde::CouperFoule(E.Monde);
		E.M(TEXT("cadence")) = Cadence;
		if (!E.V())
		{
			FActorSpawnParameters Param;
			Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			E.Voiture = E.Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, HotPointT02pPlat::Depart), Param);
			if (E.V())
			{
				E.V()->bGaree = false;
			}
		}
		return E.V() != nullptr;
	};
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pCommande(this, FString::Printf(TEXT("plat %s images par seconde"), *Parameters), Preparer, &HotPointT02pPlat::Construire));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pTempsLibre());
	return true;
}

// ============================================================================================================
// Tâche 5 : la grille des rues de L_Ville (FHotPointRuesVille), sans monde
// ============================================================================================================

namespace HotPointT02pRues
{
	/** Le départ du tour de la ville (HotPointTourVille.inl) et la grande rue [m] */
	static const FVector2D DepartTour(18.0, -298.69);
	static const FVector2D GrandeRue(259.0, 0.0);
	/** Le centre d'un immeuble : une case '0' de HotPointRuesVille.inl, à 42 m de toute case roulable (Tools/poursuite/grille_rues.py) */
	static const FVector2D Immeuble(-209.5, -167.5);
	/** Sur le trottoir de l'avenue du départ (sa chaussée va de x = 11 à x = 25 m) */
	static const FVector2D Trottoir(29.0, -298.69);
	/** Les seuils de la fiche : chemin calculé en moins de 20 ms, moins de 1,6 fois la distance à vol d'oiseau ; accroche à 12 m au plus */
	constexpr double DureeMaxMs = 20.0;
	constexpr double DetourMax = 1.6;
	constexpr double AccrocheMaxM = 12.0;
	/** Un point du chemin tous les 5 m au plus ; chaque segment est parcouru tous les 25 cm pour vérifier ses cases */
	constexpr double EcartPointsMaxM = 5.0;
	constexpr double PasVerificationM = 0.25;

	static double Longueur(const TArray<FVector2D>& Points)
	{
		double Total = 0.0;
		for (int32 K = 1; K < Points.Num(); ++K)
		{
			Total += FVector2D::Distance(Points[K - 1], Points[K]);
		}
		return Total;
	}

	static double EcartPointsMax(const TArray<FVector2D>& Points)
	{
		double Pire = 0.0;
		for (int32 K = 1; K < Points.Num(); ++K)
		{
			Pire = FMath::Max(Pire, FVector2D::Distance(Points[K - 1], Points[K]));
		}
		return Pire;
	}

	/** Le nombre de points pris sur les segments du chemin (tous les PasVerificationM) hors des cases roulables ; le premier dans OutPoint */
	static int32 PointsInterdits(const FHotPointRuesVille& Ville, const TArray<FVector2D>& Points, FVector2D& OutPoint)
	{
		int32 Interdits = 0;
		for (int32 K = 1; K < Points.Num(); ++K)
		{
			const double LongueurM = FVector2D::Distance(Points[K - 1], Points[K]);
			const int32 N = FMath::Max(1, FMath::CeilToInt32(LongueurM / PasVerificationM));
			for (int32 Pas = 0; Pas <= N; ++Pas)
			{
				const FVector2D P = FMath::Lerp(Points[K - 1], Points[K], static_cast<double>(Pas) / N);
				if (!Ville.EstRoulable(P))
				{
					OutPoint = Interdits == 0 ? P : OutPoint;
					++Interdits;
				}
			}
		}
		return Interdits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pRuesTest, "HotPoint.T02p.Rues", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT02pRuesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT02pRues;
	const double DebutGrille = FPlatformTime::Seconds();
	const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
	const double GrilleMs = (FPlatformTime::Seconds() - DebutGrille) * 1000.0;

	// ---- les cases ----
	TestTrue(FString::Printf(TEXT("Le départ du tour (%.2f, %.2f) est roulable (dégagement %.0f m)"), DepartTour.X, DepartTour.Y, Ville.DegagementM(DepartTour)), Ville.EstRoulable(DepartTour));
	TestTrue(TEXT("Le départ du tour est sur la chaussée"), Ville.EstChaussee(DepartTour));
	TestFalse(FString::Printf(TEXT("Le centre d'un immeuble (%.1f, %.1f) n'est pas roulable"), Immeuble.X, Immeuble.Y), Ville.EstRoulable(Immeuble));
	TestEqual(TEXT("Le centre d'un immeuble : dégagement 0"), Ville.DegagementM(Immeuble), 0.f);
	TestFalse(FString::Printf(TEXT("Le trottoir (%.2f, %.2f) n'est pas roulable"), Trottoir.X, Trottoir.Y), Ville.EstRoulable(Trottoir));

	// ---- accrocher : un point du trottoir va sur la chaussée ; un point roulable reste où il est ----
	FVector2D Accroche = FVector2D::ZeroVector;
	if (TestTrue(TEXT("Un point du trottoir s'accroche"), Ville.Accrocher(Trottoir, Accroche)))
	{
		const double DistanceM = FVector2D::Distance(Trottoir, Accroche);
		HotPointT02p::Ecrire(*this, FString::Printf(TEXT("Rues : trottoir (%.2f, %.2f) accroché en (%.2f, %.2f), à %.1f m, dégagement %.0f m"), Trottoir.X, Trottoir.Y, Accroche.X, Accroche.Y, DistanceM, Ville.DegagementM(Accroche)));
		TestTrue(FString::Printf(TEXT("Le trottoir s'accroche sur la chaussée (%.2f, %.2f)"), Accroche.X, Accroche.Y), Ville.EstChaussee(Accroche));
		TestTrue(FString::Printf(TEXT("Le trottoir s'accroche à %.1f m (12 m au plus)"), DistanceM), DistanceM <= AccrocheMaxM);
	}
	FVector2D Meme = FVector2D::ZeroVector;
	TestTrue(TEXT("Le départ du tour, roulable, s'accroche sur lui-même"), Ville.Accrocher(DepartTour, Meme) && Meme.Equals(DepartTour, 1e-6));

	// ---- le chemin du départ du tour à la grande rue ----
	TArray<FVector2D> Chemin;
	const double Debut = FPlatformTime::Seconds();
	const bool bChemin = Ville.Chemin(DepartTour, GrandeRue, Chemin);
	const double DureeMs = (FPlatformTime::Seconds() - Debut) * 1000.0;
	const double VolOiseauM = FVector2D::Distance(DepartTour, GrandeRue);
	const double LongueurM = Longueur(Chemin);
	FVector2D Fautif = FVector2D::ZeroVector;
	const int32 Interdits = PointsInterdits(Ville, Chemin, Fautif);
	HotPointT02p::Ecrire(*this, FString::Printf(TEXT("Rues : grille prête en %.1f ms ; chemin départ du tour → grande rue : %d points, %.0f m (vol d'oiseau %.0f m, ×%.2f), calculé en %.2f ms, écart entre points %.2f m au plus, %d point(s) hors des cases roulables"),
		GrilleMs, Chemin.Num(), LongueurM, VolOiseauM, VolOiseauM > 0.0 ? LongueurM / VolOiseauM : 0.0, DureeMs, EcartPointsMax(Chemin), Interdits));
	if (TestTrue(TEXT("Un chemin du départ du tour à la grande rue existe"), bChemin && Chemin.Num() >= 2))
	{
		TestTrue(FString::Printf(TEXT("Le chemin part du départ du tour (%.2f, %.2f)"), Chemin[0].X, Chemin[0].Y), Chemin[0].Equals(DepartTour, 1e-6));
		TestTrue(FString::Printf(TEXT("Le chemin arrive à la grande rue (%.2f, %.2f)"), Chemin.Last().X, Chemin.Last().Y), Chemin.Last().Equals(GrandeRue, 1e-6));
		TestEqual(FString::Printf(TEXT("Le chemin ne passe que par des cases roulables (premier point interdit : %.2f, %.2f)"), Fautif.X, Fautif.Y), Interdits, 0);
		TestTrue(FString::Printf(TEXT("Le chemin fait %.0f m, moins de 1,6 fois la distance à vol d'oiseau (%.0f m)"), LongueurM, VolOiseauM), LongueurM < DetourMax * VolOiseauM);
		TestTrue(FString::Printf(TEXT("Le chemin se calcule en %.2f ms (moins de 20 ms)"), DureeMs), DureeMs < DureeMaxMs);
		TestTrue(FString::Printf(TEXT("Un point tous les 5 m au plus (écart le plus grand %.2f m)"), EcartPointsMax(Chemin)), EcartPointsMax(Chemin) <= EcartPointsMaxM + 1e-3);

		TArray<FString> Lignes;
		Lignes.Add(TEXT("x_m,y_m"));
		for (const FVector2D& P : Chemin)
		{
			Lignes.Add(FString::Printf(TEXT("%.2f,%.2f"), P.X, P.Y));
		}
		FFileHelper::SaveStringArrayToFile(Lignes, *(HotPointT02pMonde::Dossier() / TEXT("rues_chemin.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	// ---- pas de chemin vers un immeuble entouré d'immeubles (rien de roulable à 12 m) ----
	TArray<FVector2D> Aucun;
	TestFalse(TEXT("Aucun chemin vers le centre d'un immeuble"), Ville.Chemin(DepartTour, Immeuble, Aucun));
	TestEqual(TEXT("Sans chemin, la liste est vide"), Aucun.Num(), 0);

	// ---- les cases au hasard (buts du bandit qui fuit) : chaussée dégagée de 3 m, la même pour une même graine, atteignable ----
	int32 Bonnes = 0;
	for (int32 Graine = 1; Graine <= 20; ++Graine)
	{
		const FVector2D P = Ville.CaseAuHasard(Graine);
		Bonnes += (Ville.EstChaussee(P) && Ville.DegagementM(P) >= 3.f && P.Equals(Ville.CaseAuHasard(Graine), 0.0)) ? 1 : 0;
	}
	TestEqual(TEXT("20 cases au hasard : chaussée, dégagement 3 m ou plus, la même pour une même graine"), Bonnes, 20);
	TestFalse(TEXT("Deux graines différentes donnent deux cases différentes"), Ville.CaseAuHasard(1).Equals(Ville.CaseAuHasard(2), 0.0));
	TArray<FVector2D> VersHasard;
	const FVector2D Hasard = Ville.CaseAuHasard(7);
	TestTrue(FString::Printf(TEXT("Un chemin mène du départ du tour à la case au hasard (%.1f, %.1f)"), Hasard.X, Hasard.Y), Ville.Chemin(DepartTour, Hasard, VersHasard));
	return true;
}

/** Après l'essai : le mode de jeu de la carte remis, le tour et la conduite de départ rendus à leur choix normal */
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointT02pRemettreCarte, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointT02pRemettreCarte::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	UHotPointTourEssai::ForcerPourEssai(false);
	UHotPointTourEssai::ForcerLieuPourEssai(FString());
	AHotPointVoiture::ForcerModePourEssai(false);
	return true;
}

/** Ouvre la carte dans l'éditeur et y met le mode de jeu du prototype pendant l'essai (remis après, rien n'est enregistré) */
static AWorldSettings* HotPointT02pOuvrir(FAutomationTestBase* Test, const TCHAR* Carte, TSubclassOf<AGameModeBase>& ModeAvant)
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

// (Tâches 6 et 7 : le tour, les IA d'essai et le choc sur l'ancienne ville L_Ville, retirés le 06/12 avec elle)

// ============================================================================================================
// Tâche 8 : le banc réseau de la conduite neuve (hôte + invité dans un seul programme)
// ============================================================================================================

namespace HotPointT02pReseau
{
	/** Retard chez l'invité dans chaque sens [ms] et pertes [%], comme les autres bancs réseau (T02, T05a, T05b, T02z) */
	constexpr int32 RetardParSensMs = 50;
	constexpr int32 PertesPct = 1;
	/**
	 * Le départ de la voiture [cm] : un sol plat de 2 km créé par l'essai (comme HotPoint.T02p.Plat), la voiture roule vers +X. La rue de
	 * L_Quartier_Proto (celle de HotPoint.T02z.Reseau : 500 m, 350 m libres devant sa première place libre) est trop courte pour
	 * vitesse + slalom + arrêt (environ 460 m).
	 */
	const FVector Depart(-90000.f, 0.f, 100.f);
	/** Les départs des joueurs, au-dessus du départ de la voiture [cm] (voir CreerMonde) */
	constexpr float HauteurDepartsCm = 15000.f;

	// ---- Les seuils de la fiche (tâche 8) ----

	/** Mode répliqué (point de vigilance 5) : F7 et F8 tenues 0,5 s chez l'invité, puis 1 s pour qu'un effet aille au serveur et revienne */
	constexpr double ToucheTenueS = 0.5, ToucheEffetS = 1.0;
	/** Vitesse : plein gaz + turbo jusqu'à 140 km/h (vus par l'invité) ou 25 s (29/11 : 180 → 140, la pointe est à 150 km/h) */
	constexpr double VitesseKmh = 140.0, VitesseDelaiS = 25.0;
	/** Slalom : freinée jusqu'à 100 km/h (10 s au plus), puis volant alterné (à fond) toutes les 1 s pendant 6 s, 100 km/h tenus à
	 *  l'accélérateur ; la voiture du serveur tourne des deux côtés (lacet au-delà de 10°/s) */
	constexpr double SlalomKmh = 100.0, RalentirDelaiS = 10.0, SlalomPeriodeS = 1.0, SlalomDureeS = 6.0, SlalomLacetMinDegS = 10.0;
	/** Arrêt : frein jusqu'à 10 km/h vus par l'invité (tenu plus bas, avec le retard du réseau, il passerait la marche arrière), puis
	 *  plus rien ; à l'arrêt (sous 1 km/h des deux côtés) depuis 2 s, ou 20 s au plus : la voiture de l'invité à moins de 30 cm et 3° de
	 *  celle du serveur */
	constexpr double ArretLacherKmh = 10.0, ArretKmh = 1.0, ArretAttenteS = 2.0, ArretDelaiS = 20.0, ArretEcartMaxCm = 30.0, ArretCapMaxDeg = 3.0;
	/** Suit le mode : le serveur passe à la conduite du pack puis revient à la neuve ; chaque bascule arrive chez l'invité en 2 s au plus ;
	 *  la voiture observée 1 s de plus */
	constexpr double SuivreDelaiS = 2.0, SuivreObservationS = 1.0;
	/** Une image où la voiture de l'invité saute de plus que max(300 cm, 2 × vitesse × durée de l'image) est une téléportation ; mesuré
	 *  dès 0,5 s après qu'il est au volant */
	constexpr double SautMinCm = 300.0, SautFacteur = 2.0, SautDepuisS = 0.5;
	/** Tableau reçu (de la vitesse à l'arrêt) : le turbo vu par l'invité identique à celui du serveur à 2 % près, au retard du réseau près
	 *  (une valeur du serveur d'au plus 0,25 s plus tôt : 50 ms de retard, plus l'envoi), et le plus bas des deux côtés à 2 % près, vidé
	 *  sur le serveur (sous 90 %) ; régime reçu au-dessus de 2 000 */
	constexpr int32 TurboEcartMaxPct = 2, TurboUtiliseSousPct = 90, RegimeMin = 2000;
	constexpr double TurboRetardMaxS = 0.25;
	/**
	 * T02t : la voiture « bouge » à ReponseKmh [km/h] ; « tourne de l'autre côté » au-delà de VirageLacetDegS [°/s] ; avec la prédiction :
	 * réponse au gaz au plus ReponseGazMaxS, au volant au plus ReponsePrediteMaxS [s], et avant le serveur (sans : un aller-retour du
	 * réseau après lui) ; au moins TrouvesMinPart des états du
	 * serveur comparés au même pas ; écart moyen au même pas sous EcartMoyenMaxCm [cm]
	 */
	constexpr double ReponseKmh = 5.0, VirageLacetDegS = 5.0, ReponseGazMaxS = 0.35, ReponsePrediteMaxS = 0.25, TrouvesMinPart = 0.8, EcartMoyenMaxCm = 30.0;
	/** Temps réel : la partie à deux prête en 180 s au plus, l'invité au volant 15 s après, l'essai fini 120 s après ; trace : 20 lignes par s */
	constexpr double PreteDelaiS = 180.0, VolantDelaiS = 15.0, EssaiDelaiS = 120.0, TraceParS = 20.0;

	/** Les étapes, dans l'ordre */
	enum class EPhase : uint8
	{
		Mode,
		Vitesse,
		Ralentir,
		Slalom,
		Arret,
		Suivre,
		Fin
	};

	static const TCHAR* NomPhase(EPhase Phase)
	{
		switch (Phase)
		{
		case EPhase::Mode: return TEXT("mode");
		case EPhase::Vitesse: return TEXT("vitesse");
		case EPhase::Ralentir: return TEXT("ralentir");
		case EPhase::Slalom: return TEXT("slalom");
		case EPhase::Arret: return TEXT("arret");
		case EPhase::Suivre: return TEXT("suivre");
		default: return TEXT("fin");
		}
	}

	static const TCHAR* NomMode(const AHotPointVoiture* V)
	{
		return V->GetModeConduite() == EHotPointModeConduite::Poursuite ? TEXT("neuve") : TEXT("pack");
	}

	/** Le sol plat de 2 km (celui de HotPoint.T02p.Plat, sans sa marche ni sa dalle), deux départs de joueurs, le mode de jeu du prototype */
	static bool CreerMonde(FAutomationTestBase* Test)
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
		AStaticMeshActor* Sol = HotPointT02pPlat::PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, -50.f), FVector(2000.f, 2000.f, 1.f)));
		if (!Test->TestNotNull(TEXT("Sol"), Sol))
		{
			return false;
		}
		// l'hôte et l'invité apparaissent à pied, derrière le départ, de part et d'autre de la voie, 150 m en l'air : cette carte n'est
		// pas enregistrée, son sol ne peut pas être nommé sur le réseau (FNetGUIDCache::SupportsObject : niveau de /Temp « NOT
		// Supported ») ; un personnage posé dessus le recevrait du serveur dans ses corrections (LogPackageName: Error). En l'air, il n'a
		// pas de sol : l'invité monte dans la voiture (3 s) bien avant de toucher le sol (environ 6 s) ; la voiture, elle, n'envoie pas
		// son sol
		Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, -800.f, HauteurDepartsCm), FRotator::ZeroRotator);
		Monde->SpawnActor<APlayerStart>(Depart + FVector(-1500.f, 800.f, HauteurDepartsCm), FRotator::ZeroRotator);
		return true;
	}

	/** Les voitures de cette partie */
	static int32 NombreVoitures(UWorld* Monde)
	{
		int32 Nombre = 0;
		for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
		{
			++Nombre;
		}
		return Nombre;
	}

	/** Une touche enfoncée ou relâchée chez ce joueur, comme son clavier (son contrôleur la prend à sa prochaine image) */
	static void Appuyer(APlayerController* Controleur, const FKey& Touche, bool bEnfoncee)
	{
		if (Controleur)
		{
			Controleur->InputKey(FInputKeyEventArgs::CreateSimulated(Touche, bEnfoncee ? IE_Pressed : IE_Released, bEnfoncee ? 1.f : 0.f));
		}
	}
}

/**
 * Hôte + invité : la voiture posée sur le serveur, l'invité y monte et la conduit (ses touches partent au serveur, qui décide) ; une
 * étape après l'autre (HotPointT02pReseau::EPhase), mesuré à chaque image chez l'invité (sauts) et des deux côtés (tableau de bord)
 */
class FHotPointT02pReseau : public IAutomationLatentCommand
{
public:
	FHotPointT02pReseau(FAutomationTestBase* InTest, bool bInPredite) : Test(InTest), bPredite(bInPredite) {}

	virtual bool Update() override
	{
		using namespace HotPointT02pReseau;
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
			return Echouer(TEXT("la voiture ou une des deux parties a disparu"));
		}
		if (Horloge - DebutEssai > EssaiDelaiS)
		{
			return Echouer(FString::Printf(TEXT("essai pas fini après %.0f s (étape « %s »)"), EssaiDelaiS, NomPhase(Phase)));
		}
		const double Maintenant = MH->GetTimeSeconds();
		// la copie de l'invité : la même voiture, répliquée, celle qu'il conduit
		if (!VoitureI.IsValid())
		{
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					VoitureI = *It;
				}
			}
			if (!VoitureI.IsValid())
			{
				return Horloge - DebutEssai > VolantDelaiS ? Echouer(FString::Printf(TEXT("l'invité ne conduit pas la voiture après %.0f s"), VolantDelaiS)) : false;
			}
			Trouvee = Maintenant;
			Passer(EPhase::Mode, Maintenant);
			Ecrire(TEXT("l'invité est au volant de sa copie de la voiture"));
		}
		AHotPointVoiture* VI = VoitureI.Get();
		// le contrôleur de l'invité (sa partie n'a que lui) ; celui que lisent les outils d'essai du serveur (son premier joueur local)
		APlayerController* ControleurI = MI->GetFirstPlayerController();
		APlayerController* ControleurH = MH->GetFirstPlayerController();
		const double T = Maintenant - DebutPhase;
		FHotPointEntreesVoiture Touches;
		switch (Phase)
		{
		case EPhase::Mode:
		{
			// l'invité voit la conduite du serveur ; il enfonce F7 (conduite) et F8 (police IA) chez lui : rien ne doit se passer
			if (!bModeDebute)
			{
				bModeDebute = true;
				bModeDepart = VI->GetModeConduite() == EHotPointModeConduite::Poursuite && VH->GetModeConduite() == EHotPointModeConduite::Poursuite;
				VoituresH = NombreVoitures(MH);
				VoituresI = NombreVoitures(MI);
				Ecrire(FString::Printf(TEXT("mode répliqué : conduite %s sur le serveur, %s vue par l'invité ; %d voiture(s) sur le serveur, %d chez l'invité ; l'invité enfonce F7 et F8 (%.1f s)"),
					NomMode(VH), NomMode(VI), VoituresH, VoituresI, ToucheTenueS));
				Appuyer(ControleurI, EKeys::F7, true);
				Appuyer(ControleurI, EKeys::F8, true);
			}
			if (T < ToucheTenueS)
			{
				bTouchesInvite |= ControleurI && ControleurI->IsInputKeyDown(EKeys::F7) && ControleurI->IsInputKeyDown(EKeys::F8);
			}
			else if (!bRelachees)
			{
				bRelachees = true;
				Appuyer(ControleurI, EKeys::F7, false);
				Appuyer(ControleurI, EKeys::F8, false);
			}
			bTouchesServeur |= ControleurH && (ControleurH->IsInputKeyDown(EKeys::F7) || ControleurH->IsInputKeyDown(EKeys::F8));
			if (T >= ToucheTenueS + ToucheEffetS)
			{
				VerifierMode(VH, VI, MH, MI);
				Passer(EPhase::Vitesse, Maintenant);
			}
			break;
		}
		case EPhase::Vitesse:
			// plein gaz + turbo (Maj de l'invité) jusqu'à VitesseKmh, vus sur son écran
			Touches.Gaz = 1.f;
			Touches.bNitro = true;
			// T02t : le temps entre l'appui (début de l'étape, la voiture arrêtée) et la voiture qui bouge, sur l'écran de l'invité et sur le serveur
			if (TempsReponseI < 0.0 && VI->GetVitesseKmh() >= ReponseKmh)
			{
				TempsReponseI = T;
			}
			if (TempsReponseH < 0.0 && VH->GetVitesseKmh() >= ReponseKmh)
			{
				TempsReponseH = T;
			}
			bPrediteVue |= VI->EstPredite();
			if (TempsVitesseH < 0.0 && VH->GetVitesseKmh() >= VitesseKmh)
			{
				TempsVitesseH = T;
			}
			// T02t : l'invité qui prédit sa voiture y arrive avant le serveur : l'étape attend les deux
			if (TempsVitesseI < 0.0 && VI->GetVitesseKmh() >= VitesseKmh)
			{
				TempsVitesseI = T;
			}
			if ((TempsVitesseI >= 0.0 && TempsVitesseH >= 0.0) || T >= VitesseDelaiS)
			{
				Ecrire(FString::Printf(TEXT("vitesse : %.0f km/h sur le serveur en %.2f s (gaz + turbo de l'invité), vus par l'invité en %.2f s ; turbo au plus bas : %d %% sur le serveur, %d %% vu par l'invité"),
					VitesseKmh, TempsVitesseH, TempsVitesseI, TurboMinH, TurboMinI));
				Ecrire(FString::Printf(TEXT("réponse au gaz (%.0f km/h atteints après l'appui) : %.3f s sur l'écran de l'invité, %.3f s sur le serveur ; prédiction %s"),
					ReponseKmh, TempsReponseI, TempsReponseH, bPrediteVue ? TEXT("en service chez l'invité") : TEXT("absente")));
				Passer(EPhase::Ralentir, Maintenant);
			}
			break;
		case EPhase::Ralentir:
			Touches.Frein = 1.f;
			if (VI->GetVitesseKmh() <= SlalomKmh || T >= RalentirDelaiS)
			{
				Ecrire(FString::Printf(TEXT("slalom : freinée de %.0f à %.0f km/h (vus par l'invité) en %.2f s"), VMaxI, VI->GetVitesseKmh(), T));
				Passer(EPhase::Slalom, Maintenant);
			}
			break;
		case EPhase::Slalom:
			// volant à fond, d'un côté puis de l'autre toutes les 1 s ; 100 km/h tenus à l'accélérateur
			Touches.Volant = static_cast<int32>(T / SlalomPeriodeS) % 2 == 0 ? 1.f : -1.f;
			Touches.Gaz = VI->GetVitesseKmh() < SlalomKmh ? 1.f : 0.f;
			// T02t : au premier changement de côté (à SlalomPeriodeS), le temps jusqu'à ce que la voiture tourne de l'autre côté
			if (T >= SlalomPeriodeS)
			{
				if (TempsVirageI < 0.0 && VI->GetLacetDegS() < -VirageLacetDegS)
				{
					TempsVirageI = T - SlalomPeriodeS;
				}
				if (TempsVirageH < 0.0 && VH->GetLacetDegS() < -VirageLacetDegS)
				{
					TempsVirageH = T - SlalomPeriodeS;
				}
			}
			LacetMaxH = FMath::Max(LacetMaxH, static_cast<double>(VH->GetLacetDegS()));
			LacetMinH = FMath::Min(LacetMinH, static_cast<double>(VH->GetLacetDegS()));
			SlalomKmhMinH = FMath::Min(SlalomKmhMinH, static_cast<double>(VH->GetVitesseKmh()));
			SlalomKmhMaxH = FMath::Max(SlalomKmhMaxH, static_cast<double>(VH->GetVitesseKmh()));
			if (T >= SlalomDureeS)
			{
				Ecrire(FString::Printf(TEXT("slalom : %.0f s, volant alterné toutes les %.0f s ; serveur de %.0f à %.0f km/h, lacet de %.1f à %.1f °/s"),
					SlalomDureeS, SlalomPeriodeS, SlalomKmhMinH, SlalomKmhMaxH, LacetMinH, LacetMaxH));
				Ecrire(FString::Printf(TEXT("réponse au volant (premier changement de côté, lacet au-delà de %.0f °/s de l'autre côté) : %.3f s sur l'écran de l'invité, %.3f s sur le serveur"),
					VirageLacetDegS, TempsVirageI, TempsVirageH));
				Passer(EPhase::Arret, Maintenant);
			}
			break;
		case EPhase::Arret:
		{
			// frein jusqu'à 10 km/h, puis plus rien (la voiture finit seule et se tient à l'arrêt) ; à l'arrêt depuis 2 s : la mesure
			bLache |= VI->GetVitesseKmh() <= ArretLacherKmh;
			Touches.Frein = bLache ? 0.f : 1.f;
			const bool bArretee = bLache && FMath::Abs(VI->GetVitesseKmh()) < ArretKmh && FMath::Abs(VH->GetVitesseKmh()) < ArretKmh;
			DebutArret = bArretee ? (DebutArret < 0.0 ? T : DebutArret) : -1.0;
			if ((DebutArret >= 0.0 && T - DebutArret >= ArretAttenteS) || T >= ArretDelaiS)
			{
				bArretMesure = DebutArret >= 0.0;
				EcartArretCm = FVector::Dist(VH->GetActorLocation(), VI->GetActorLocation());
				CapArretDeg = FMath::Abs(FMath::FindDeltaAngleDegrees(VH->GetActorRotation().Yaw, VI->GetActorRotation().Yaw));
				const double Distance = FVector::Dist2D(VH->GetActorLocation(), Depart) / 100.0;
				Ecrire(FString::Printf(TEXT("arrêt : %s après %.1f s ; le serveur a roulé %.0f m ; l'invité voit sa voiture à %.1f cm et %.2f ° de celle du serveur"),
					bArretMesure ? TEXT("à l'arrêt") : TEXT("PAS à l'arrêt"), T, Distance, EcartArretCm, CapArretDeg));
				Passer(EPhase::Suivre, Maintenant);
			}
			break;
		}
		case EPhase::Suivre:
			// le serveur change de conduite (comme F7 chez l'hôte) : pack, puis neuve ; la copie de l'invité suit chaque fois
			if (EtapeSuivre == 0)
			{
				VH->DefinirModeConduite(EHotPointModeConduite::Pack);
				EtapeSuivre = 1;
				DebutBascule = T;
			}
			else if (EtapeSuivre == 1)
			{
				const bool bSuivi = VI->GetModeConduite() == EHotPointModeConduite::Pack;
				if (bSuivi || T - DebutBascule > SuivreDelaiS)
				{
					TempsPack = bSuivi ? T - DebutBascule : -1.0;
					VH->DefinirModeConduite(EHotPointModeConduite::Poursuite);
					EtapeSuivre = 2;
					DebutBascule = T;
				}
			}
			else if (EtapeSuivre == 2)
			{
				const bool bSuivi = VI->GetModeConduite() == EHotPointModeConduite::Poursuite;
				if (bSuivi || T - DebutBascule > SuivreDelaiS)
				{
					TempsNeuve = bSuivi ? T - DebutBascule : -1.0;
					// 29/11 : F12 chez l'invité (la conduite d'avant, pour comparer) : demandée au serveur, qui décide, puis copiée
					PointeInitiale = VH->GetInfoVoiture().VitesseKmh;
					VI->ToucheConduiteAvant();
					EtapeSuivre = 3;
					DebutBascule = T;
				}
			}
			else if (EtapeSuivre == 3)
			{
				const bool bSuivi = VH->GetConduiteAvant() && VI->GetConduiteAvant();
				if (bSuivi || T - DebutBascule > SuivreDelaiS)
				{
					TempsF12Avant = bSuivi ? T - DebutBascule : -1.0;
					PointeF12AvantH = VH->GetInfoVoiture().VitesseKmh;
					PointeF12AvantI = VI->GetInfoVoiture().VitesseKmh;
					VI->ToucheConduiteAvant();
					EtapeSuivre = 4;
					DebutBascule = T;
				}
			}
			else if (EtapeSuivre == 4)
			{
				const bool bSuivi = !VH->GetConduiteAvant() && !VI->GetConduiteAvant();
				if (bSuivi || T - DebutBascule > SuivreDelaiS)
				{
					TempsF12Retour = bSuivi ? T - DebutBascule : -1.0;
					EtapeSuivre = 5;
					DebutBascule = T;
				}
			}
			else if (T - DebutBascule >= SuivreObservationS)
			{
				Ecrire(FString::Printf(TEXT("suit le mode : le serveur passe au pack, l'invité le voit après %.2f s ; retour à la neuve, vu après %.2f s ; conduite %s sur le serveur, %s chez l'invité"),
					TempsPack, TempsNeuve, NomMode(VH), NomMode(VI)));
				Ecrire(FString::Printf(TEXT("F12 de l'invité : conduite d'avant sur le serveur et chez l'invité après %.2f s (pointe %.0f / %.0f km/h) ; retour à la nouvelle après %.2f s (pointe %.0f / %.0f km/h)"),
					TempsF12Avant, PointeF12AvantH, PointeF12AvantI, TempsF12Retour, VH->GetInfoVoiture().VitesseKmh, VI->GetInfoVoiture().VitesseKmh));
				Passer(EPhase::Fin, Maintenant);
			}
			break;
		default:
			break;
		}
		VI->DefinirEntrees(Touches);
		Mesurer(VH, VI, MI, Touches, Maintenant);
		if (Phase == EPhase::Fin)
		{
			Conclure(VH, VI);
			return true;
		}
		return false;
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(FString::Printf(TEXT("Réseau : %s"), *Message));
		bEchec = true;
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		HotPointT02pMonde::Ecrire(FString::Printf(TEXT("réseau : %s"), *Texte));
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Passer(HotPointT02pReseau::EPhase Suivante, double Maintenant)
	{
		Phase = Suivante;
		DebutPhase = Maintenant;
	}

	/** Les deux parties (serveur d'écoute, invité) ; la voiture posée sur le serveur, l'invité (son personnage sur le serveur) y monte */
	void Preparer()
	{
		using namespace HotPointT02pReseau;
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
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController())
			{
				Invite = Cast<AHotPointPersonnage>(PC->GetPawn());
			}
		}
		if (!Invite || MH->GetTimeSeconds() < 3.0)
		{
			return;
		}
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Voiture = MH->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, Depart), Param);
		if (!Voiture)
		{
			Echouer(TEXT("voiture non posée sur le serveur"));
			return;
		}
		Voiture->bGaree = false;
		Invite->SetActorLocation(Depart - FVector(0.f, 300.f, 0.f));
		if (!Invite->MonterDans(Voiture))
		{
			Echouer(TEXT("l'invité ne monte pas dans la voiture (serveur)"));
			return;
		}
		VoitureH = Voiture;
		bPret = true;
		DebutEssai = FPlatformTime::Seconds();
		Ecrire(FString::Printf(TEXT("voiture posée sur le serveur en %s (conduite %s), l'invité y monte"), *Depart.ToCompactString(), NomMode(Voiture)));
	}

	/** Mode répliqué (point de vigilance 5), après F7 et F8 chez l'invité et le temps d'un aller-retour */
	void VerifierMode(const AHotPointVoiture* VH, const AHotPointVoiture* VI, UWorld* MH, UWorld* MI)
	{
		using namespace HotPointT02pReseau;
		// les outils d'essai sont créés chez l'invité aussi (forcés pour l'essai, comme -HotPointParcours) : ils doivent y rester inertes
		const UHotPointPoursuiteEssai* PoursuiteI = MI->GetSubsystem<UHotPointPoursuiteEssai>();
		const UHotPointTourEssai* TourI = MI->GetSubsystem<UHotPointTourEssai>();
		const bool bOutilsInertes = (!PoursuiteI || !PoursuiteI->EstActif()) && (!TourI || !TourI->GetVoiture());
		const int32 ApresH = NombreVoitures(MH);
		const int32 ApresI = NombreVoitures(MI);
		const bool bServeurIntact = VH->GetModeConduite() == EHotPointModeConduite::Poursuite && ApresH == VoituresH && !bTouchesServeur;
		const bool bInviteIntact = VI->GetModeConduite() == EHotPointModeConduite::Poursuite && ApresI == VoituresI && bOutilsInertes;
		Ecrire(FString::Printf(TEXT("mode répliqué : F7 et F8 %s chez l'invité ; le contrôleur que lisent les outils du serveur : %s ; %.1f s après : conduite %s sur le serveur, %s chez l'invité ; %d voiture(s) sur le serveur, %d chez l'invité ; outils d'essai chez l'invité : poursuites %s, tour %s"),
			bTouchesInvite ? TEXT("enfoncées") : TEXT("PAS enfoncées"), bTouchesServeur ? TEXT("F7 OU F8 ENFONCÉE") : TEXT("ni F7 ni F8"), ToucheEffetS, NomMode(VH), NomMode(VI), ApresH, ApresI,
			PoursuiteI ? (PoursuiteI->EstActif() ? TEXT("EN SERVICE") : TEXT("présent, inactif")) : TEXT("absent"),
			TourI ? (TourI->GetVoiture() ? TEXT("AVEC SA VOITURE") : TEXT("présent, sans voiture")) : TEXT("absent")));
		Test->TestTrue(TEXT("Réseau : mode répliqué : l'invité voit la conduite neuve, celle du serveur (GetModeConduite() == Poursuite)"), bModeDepart);
		Test->TestTrue(TEXT("Réseau : mode répliqué : F7 et F8 sont bien enfoncées chez l'invité (son contrôleur)"), bTouchesInvite);
		Test->TestTrue(TEXT("Réseau : mode répliqué : F7 et F8 de l'invité ne changent rien sur le serveur (conduite neuve, aucune voiture posée, touches absentes du contrôleur que lisent ses outils)"), bServeurIntact);
		Test->TestTrue(TEXT("Réseau : mode répliqué : ni chez l'invité (sa copie en conduite neuve, aucune voiture posée, ses outils d'essai inertes)"), bInviteIntact);
	}

	/** À chaque image : les sauts de la voiture de l'invité, les vitesses, le tableau de bord reçu, la trace */
	void Mesurer(const AHotPointVoiture* VH, const AHotPointVoiture* VI, const UWorld* MI, const FHotPointEntreesVoiture& Touches, double Maintenant)
	{
		using namespace HotPointT02pReseau;
		const FVector IciI = VI->GetActorLocation();
		const double VitesseI = VI->GetCorps() ? VI->GetCorps()->GetPhysicsLinearVelocity().Size() : 0.0;
		double Saut = 0.0;
		double Seuil = SautMinCm;
		if (bPrecedent && Maintenant - Trouvee > SautDepuisS)
		{
			// le seuil suit la vitesse : à 180 km/h, une image longue (le programme ralentit) fait un grand pas sans être une téléportation
			Saut = FVector::Dist(IciI, PrecedentI);
			Seuil = FMath::Max(SautMinCm, SautFacteur * FMath::Max(VitesseI, VitessePrecedenteI) * MI->GetDeltaSeconds());
			if (Saut > SautMax)
			{
				SautMax = Saut;
				SautMaxSeuil = Seuil;
			}
			RapportSautMax = FMath::Max(RapportSautMax, Saut / Seuil);
			if (Saut > Seuil)
			{
				++Teleportations;
				Ecrire(FString::Printf(TEXT("TÉLÉPORTATION à %.2f s (étape « %s ») : %.0f cm en une image (seuil %.0f cm)"), Maintenant - Trouvee, NomPhase(Phase), Saut, Seuil));
			}
		}
		PrecedentI = IciI;
		VitessePrecedenteI = VitesseI;
		bPrecedent = true;
		VMaxH = FMath::Max(VMaxH, static_cast<double>(VH->GetVitesseKmh()));
		VMaxI = FMath::Max(VMaxI, static_cast<double>(VI->GetVitesseKmh()));
		RegimeMaxI = FMath::Max(RegimeMaxI, static_cast<int32>(VI->GetTableau().Regime));
		// le turbo du tableau de bord (le serveur le calcule ; l'invité le reçoit), de la vitesse à l'arrêt (la bascule de la fin montre
		// la nitro du pack) : comparé à la valeur du serveur la plus proche des 0,25 s passées (l'invité la reçoit avec le retard du
		// réseau) ; l'écart à la même image (retard compris), pour information
		const int32 TurboH = VH->GetTableau().Nitro;
		const int32 TurboI = VI->GetTableau().Nitro;
		using EP = EPhase;
		if (Phase == EP::Vitesse || Phase == EP::Ralentir || Phase == EP::Slalom || Phase == EP::Arret)
		{
			TurboMinH = FMath::Min(TurboMinH, TurboH);
			TurboMinI = FMath::Min(TurboMinI, TurboI);
			TurbosH.Add(TPair<double, int32>(Maintenant, TurboH));
			while (TurbosH.Num() > 1 && TurbosH[0].Key < Maintenant - TurboRetardMaxS)
			{
				TurbosH.RemoveAt(0);
			}
			int32 EcartRetard = FMath::Abs(TurboI - TurboH);
			for (const TPair<double, int32>& Passe : TurbosH)
			{
				EcartRetard = FMath::Min(EcartRetard, FMath::Abs(TurboI - Passe.Value));
			}
			EcartTurboRetard = FMath::Max(EcartTurboRetard, EcartRetard);
			EcartTurboImage = FMath::Max(EcartTurboImage, FMath::Abs(TurboI - TurboH));
		}
		if (Phase == EP::Vitesse || Phase == EP::Ralentir || Phase == EP::Slalom)
		{
			EcartRoulantMax = FMath::Max(EcartRoulantMax, FVector::Dist(VH->GetActorLocation(), IciI));
		}
		// le serveur décide (les deux en conduite neuve) : la photo du dernier pas de chaque côté. La copie de l'invité fait son pas avec
		// bSuspensionSeule (FHotPointConduitePoursuite::Pas) : ses ressorts (roues au sol) et ses vitesses sont mesurés, la suite du pas
		// (volant, gaz, régime, rapport) n'est jamais calculée, ses mesures gardent leur valeur de départ (régime 0, charge 0, rapport 1)
		if ((Phase == EP::Vitesse || Phase == EP::Ralentir || Phase == EP::Slalom) && VH->GetModeConduite() == EHotPointModeConduite::Poursuite
			&& VI->GetModeConduite() == EHotPointModeConduite::Poursuite)
		{
			const FHotPointMesuresPoursuite& PhotoH = VH->GetConduitePoursuite().Mesures();
			const FHotPointMesuresPoursuite& PhotoI = VI->GetConduitePoursuite().Mesures();
			RegimePhotoMaxH = FMath::Max(RegimePhotoMaxH, PhotoH.Regime);
			RegimePhotoMaxI = FMath::Max(RegimePhotoMaxI, PhotoI.Regime);
			RapportPhotoMaxH = FMath::Max(RapportPhotoMaxH, PhotoH.Rapport);
			VitessePhotoMaxI = FMath::Max(VitessePhotoMaxI, PhotoI.VitesseSolKmh);
			if (PhotoH.Regime > RegimeMin)
			{
				++ImagesRegimeH;
				ImagesRessortsI += PhotoI.RouesAuSol > 0 ? 1 : 0;
				ImagesConduiteI += PhotoI.Regime != 0.f || PhotoI.Charge01 != 0.f || PhotoI.Rapport != FHotPointMesuresPoursuite().Rapport ? 1 : 0;
			}
		}
		if (Maintenant >= ProchaineTrace)
		{
			ProchaineTrace = Maintenant + 1.0 / TraceParS;
			const FVector IciH = VH->GetActorLocation();
			Trace.Add(FString::Printf(TEXT("%.3f,%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f,%d,%d,%d,%.2f,%.2f,%.2f,%d,%s,%s,%.1f,%.1f"),
				Maintenant - Trouvee, NomPhase(Phase), IciH.X, IciI.X, IciH.Y, IciI.Y, IciH.Z, IciI.Z, VH->GetActorRotation().Yaw, VI->GetActorRotation().Yaw,
				VH->GetVitesseKmh(), VI->GetVitesseKmh(), VH->GetLacetDegS(), TurboH, TurboI, static_cast<int32>(VI->GetTableau().Regime),
				Touches.Gaz, Touches.Frein, Touches.Volant, Touches.bNitro ? 1 : 0, NomMode(VH), NomMode(VI), Saut, Seuil));
		}
	}

	/** La fin : le bilan, la trace, les vérifications de toute la partie */
	void Conclure(const AHotPointVoiture* VH, const AHotPointVoiture* VI)
	{
		using namespace HotPointT02pReseau;
		Ecrire(FString::Printf(TEXT("toute la partie : au plus %.0f km/h sur le serveur (l'invité a vu %.0f km/h) ; en roulant, l'invité voit sa voiture au plus à %.0f cm de celle du serveur (retard du réseau) ; plus grand saut d'une image chez l'invité %.0f cm (seuil %.0f cm), plus grand saut / seuil %.2f, %d téléportation(s)"),
			VMaxH, VMaxI, EcartRoulantMax, SautMax, SautMaxSeuil, RapportSautMax, Teleportations));
		Ecrire(FString::Printf(TEXT("tableau reçu : régime au plus %d tr/min chez l'invité ; turbo au plus bas %d %% sur le serveur, %d %% vu par l'invité ; turbo de l'invité et du serveur (de %.2f s plus tôt au plus) : écart au plus %d %% (à la même image, retard compris : %d %%)"),
			RegimeMaxI, TurboMinH, TurboMinI, TurboRetardMaxS, EcartTurboRetard, EcartTurboImage));
		const FHotPointMesuresRecalage Recalages = VI->GetMesuresRecalage();
		Ecrire(FString::Printf(TEXT("recalages de l'invité sur le serveur : %d états reçus, %d trouvés dans son historique, %d corrigés ; écart au même pas : au plus %.1f cm et %.2f°, en moyenne %.2f cm"),
			Recalages.Recus, Recalages.Trouves, Recalages.Appliques, Recalages.PlaceMaxCm, Recalages.AngleMaxDeg, Recalages.Trouves > 0 ? Recalages.SommePlaceCm / Recalages.Trouves : 0.0));
		Ecrire(FString::Printf(TEXT("le serveur décide (photo du dernier pas, de la vitesse au slalom) : régime calculé au plus %.0f tr/min et rapport %d sur le serveur, %.0f tr/min sur la copie de l'invité (qui mesure pourtant sa vitesse : %.0f km/h au plus) ; %d image(s) où le serveur passe %d tr/min : la copie de l'invité a fait son pas (ressorts, roues au sol) à %d, calculé la conduite (régime, charge ou rapport) à %d"),
			RegimePhotoMaxH, RapportPhotoMaxH, RegimePhotoMaxI, VitessePhotoMaxI, ImagesRegimeH, RegimeMin, ImagesRessortsI, ImagesConduiteI));
		const FString Dossier = HotPointT02pMonde::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		Trace.Insert(TEXT("t_s,etape,x_serveur_cm,x_invite_cm,y_serveur_cm,y_invite_cm,z_serveur_cm,z_invite_cm,cap_serveur_deg,cap_invite_deg,kmh_serveur,kmh_invite,lacet_serveur_deg_s,turbo_serveur_pct,turbo_invite_pct,regime_invite,gaz,frein,volant,turbo,conduite_serveur,conduite_invite,saut_cm,seuil_cm"), 0);
		FFileHelper::SaveStringArrayToFile(Trace, *(Dossier / TEXT("reseau_trace.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		FFileHelper::SaveStringArrayToFile(Bilan, *(Dossier / TEXT("reseau.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

		Test->TestTrue(FString::Printf(TEXT("Réseau : vitesse : les touches de l'invité (gaz + turbo) mènent la voiture du serveur à %.0f km/h en moins de %.0f s"), VitesseKmh, VitesseDelaiS),
			TempsVitesseH >= 0.0 && TempsVitesseH < VitesseDelaiS);
		Test->TestTrue(FString::Printf(TEXT("Réseau : slalom : la voiture du serveur tourne des deux côtés (lacet au-delà de %.0f °/s)"), SlalomLacetMinDegS),
			LacetMaxH > SlalomLacetMinDegS && LacetMinH < -SlalomLacetMinDegS);
		Test->TestTrue(FString::Printf(TEXT("Réseau : arrêt : à l'arrêt, l'invité voit sa voiture où le serveur la met (moins de %.0f cm, %.0f°)"), ArretEcartMaxCm, ArretCapMaxDeg),
			bArretMesure && EcartArretCm < ArretEcartMaxCm && CapArretDeg < ArretCapMaxDeg);
		Test->TestTrue(TEXT("Réseau : aucune téléportation chez l'invité (saut d'une image sous max(300 cm, 2 × vitesse × durée de l'image))"), Teleportations == 0);
		if (!bPredite)
		{
			Test->TestTrue(FString::Printf(TEXT("Réseau : le serveur décide : à chaque image où le serveur calcule un régime au-dessus de %d tr/min (%d images), la copie de l'invité fait son pas (ses ressorts, roues au sol : %d images) mais jamais la conduite (régime, charge, rapport : %d images)"),
				RegimeMin, ImagesRegimeH, ImagesRessortsI, ImagesConduiteI), ImagesRegimeH > 0 && ImagesRessortsI == ImagesRegimeH && ImagesConduiteI == 0);
			Test->TestTrue(TEXT("Réseau (sans prédiction) : l'invité suit l'état du serveur (aucun recalage)"), !bPrediteVue && Recalages.Recus == 0);
		}
		else
		{
			// T02t : l'invité calcule sa propre voiture (pas complet, ses touches datées), le serveur garde le dernier mot (recalages)
			Test->TestTrue(FString::Printf(TEXT("Réseau (prédiction) : l'invité calcule sa voiture chez lui (la conduite à %d images sur %d) et elle répond au gaz sur son écran avant le serveur (%.3f s contre %.3f s, au plus %.2f s : la voiture elle-même met environ 0,25 s à atteindre 5 km/h)"),
				ImagesConduiteI, ImagesRegimeH, TempsReponseI, TempsReponseH, ReponseGazMaxS),
				bPrediteVue && ImagesConduiteI > 0 && TempsReponseI >= 0.0 && TempsReponseI < TempsReponseH && TempsReponseI <= ReponseGazMaxS);
			Test->TestTrue(FString::Printf(TEXT("Réseau (prédiction) : et au volant (%.3f s contre %.3f s, au plus %.2f s)"), TempsVirageI, TempsVirageH, ReponsePrediteMaxS),
				TempsVirageI >= 0.0 && TempsVirageI < TempsVirageH && TempsVirageI <= ReponsePrediteMaxS);
			Test->TestTrue(FString::Printf(TEXT("Réseau (prédiction) : les états du serveur sont comparés au même pas (au moins %.0f %% trouvés dans l'historique)"), TrouvesMinPart * 100.0),
				Recalages.Recus > 0 && Recalages.Trouves >= TrouvesMinPart * Recalages.Recus);
			Test->TestTrue(FString::Printf(TEXT("Réseau (prédiction) : l'invité et le serveur calculent la même voiture (écart au même pas en moyenne sous %.0f cm)"), EcartMoyenMaxCm),
				Recalages.Trouves > 0 && Recalages.SommePlaceCm / Recalages.Trouves < EcartMoyenMaxCm);
		}
		Test->TestTrue(FString::Printf(TEXT("Réseau : tableau reçu : régime au-dessus de %d tr/min chez l'invité"), RegimeMin), RegimeMaxI > RegimeMin);
		Test->TestTrue(FString::Printf(TEXT("Réseau : tableau reçu : le turbo de l'invité passe par le serveur, qui le vide (sous %d %%), et l'invité voit le même (à %d %% près, au retard du réseau près ; le plus bas aussi)"), TurboUtiliseSousPct, TurboEcartMaxPct),
			TurboMinH < TurboUtiliseSousPct && EcartTurboRetard <= TurboEcartMaxPct && FMath::Abs(TurboMinI - TurboMinH) <= TurboEcartMaxPct);
		Test->TestTrue(FString::Printf(TEXT("Réseau : sa voiture suit le mode du serveur (pack puis neuve, chaque bascule chez l'invité en %.0f s au plus)"), SuivreDelaiS),
			TempsPack >= 0.0 && TempsPack <= SuivreDelaiS && TempsNeuve >= 0.0 && TempsNeuve <= SuivreDelaiS && VI->GetModeConduite() == EHotPointModeConduite::Poursuite);
		// 29/11 : F12 de l'invité passe par le serveur et revient chez lui, avec la ligne de réglages qui va (240 km/h d'avant, 150 nouvelle)
		Test->TestTrue(FString::Printf(TEXT("Réseau : F12 de l'invité : conduite d'avant décidée par le serveur et copiée chez l'invité en %.0f s au plus (240 km/h des deux côtés)"), SuivreDelaiS),
			TempsF12Avant >= 0.0 && TempsF12Avant <= SuivreDelaiS && FMath::IsNearlyEqual(PointeF12AvantH, 240.f) && FMath::IsNearlyEqual(PointeF12AvantI, 240.f));
		Test->TestTrue(FString::Printf(TEXT("Réseau : F12 encore : retour à la nouvelle conduite des deux côtés (pointe de la fiche)")),
			TempsF12Retour >= 0.0 && TempsF12Retour <= SuivreDelaiS && FMath::IsNearlyEqual(VH->GetInfoVoiture().VitesseKmh, PointeInitiale) && FMath::IsNearlyEqual(VI->GetInfoVoiture().VitesseKmh, PointeInitiale));
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureH;
	TWeakObjectPtr<AHotPointVoiture> VoitureI;
	bool bPret = false;
	bool bEchec = false;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEssai = 0.0;
	/** Le temps du jeu du serveur [s] : l'invité trouvé au volant, le début de l'étape en cours */
	double Trouvee = 0.0;
	double DebutPhase = 0.0;
	HotPointT02pReseau::EPhase Phase = HotPointT02pReseau::EPhase::Mode;
	// mode répliqué
	bool bModeDebute = false;
	bool bModeDepart = false;
	/** 29/11 : F12 de l'invité (conduite d'avant puis retour) : délais [s] et pointe vue des deux côtés [km/h] */
	double TempsF12Avant = -1.0;
	float PointeInitiale = 0.f;
	double TempsF12Retour = -1.0;
	float PointeF12AvantH = 0.f;
	float PointeF12AvantI = 0.f;
	bool bTouchesInvite = false;
	bool bTouchesServeur = false;
	bool bRelachees = false;
	int32 VoituresH = 0;
	int32 VoituresI = 0;
	// vitesse, slalom, arrêt, suit le mode
	double TempsVitesseH = -1.0;
	double TempsVitesseI = -1.0;
	// T02t : prédiction voulue pour cet essai, vue chez l'invité ; réponses au gaz et au volant
	bool bPredite = false;
	bool bPrediteVue = false;
	double TempsReponseI = -1.0;
	double TempsReponseH = -1.0;
	double TempsVirageI = -1.0;
	double TempsVirageH = -1.0;
	double LacetMaxH = 0.0;
	double LacetMinH = 0.0;
	double SlalomKmhMinH = 1000.0;
	double SlalomKmhMaxH = 0.0;
	bool bLache = false;
	double DebutArret = -1.0;
	bool bArretMesure = false;
	double EcartArretCm = 0.0;
	double CapArretDeg = 0.0;
	int32 EtapeSuivre = 0;
	double DebutBascule = 0.0;
	double TempsPack = -1.0;
	double TempsNeuve = -1.0;
	// toute la partie
	FVector PrecedentI = FVector::ZeroVector;
	double VitessePrecedenteI = 0.0;
	bool bPrecedent = false;
	double SautMax = 0.0;
	double SautMaxSeuil = 0.0;
	double RapportSautMax = 0.0;
	int32 Teleportations = 0;
	double VMaxH = 0.0;
	double VMaxI = 0.0;
	double EcartRoulantMax = 0.0;
	int32 RegimeMaxI = 0;
	int32 TurboMinH = 100;
	int32 TurboMinI = 100;
	/** Le turbo du serveur des dernières 0,25 s (temps du jeu du serveur, %) ; les écarts avec celui de l'invité */
	TArray<TPair<double, int32>> TurbosH;
	int32 EcartTurboRetard = 0;
	int32 EcartTurboImage = 0;
	/** Le serveur décide : les images où le serveur calcule un régime au-dessus de RegimeMin ; parmi elles, celles où la copie de l'invité a
	 *  fait son pas (ses ressorts : roues au sol) et celles où elle a calculé la conduite ; les plus hauts régimes et rapport calculés, la
	 *  plus grande vitesse mesurée par la copie */
	int32 ImagesRegimeH = 0;
	int32 ImagesRessortsI = 0;
	int32 ImagesConduiteI = 0;
	float RegimePhotoMaxH = 0.f;
	float RegimePhotoMaxI = 0.f;
	int32 RapportPhotoMaxH = 0;
	float VitessePhotoMaxI = 0.f;
	double ProchaineTrace = 0.0;
	TArray<FString> Trace;
	TArray<FString> Bilan;
};

/** T02t : l'interrupteur hp.Voiture.Prediction posé pour un essai, rendu (1, le défaut) à la fin */
class FHotPointT02pPrediction : public IAutomationLatentCommand
{
public:
	explicit FHotPointT02pPrediction(int32 InValeur) : Valeur(InValeur) {}
	virtual bool Update() override
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("hp.Voiture.Prediction")))
		{
			Variable->Set(Valeur, ECVF_SetByCode);
		}
		return true;
	}

private:
	int32 Valeur;
};

static bool LancerReseauT02p(FAutomationTestBase* Test, bool bPredite)
{
	using namespace HotPointT02pReseau;
	// la conduite de départ normale (mode_pack_au_depart du CSV : la neuve) : pas de ForcerModePourEssai(true), contrairement à
	// HotPoint.T02z.Reseau ; le choix forcé qu'un essai interrompu aurait laissé est rendu
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!CreerMonde(Test))
	{
		return false;
	}
	// les outils d'essai (tour, poursuites) créés dans les deux parties, comme -HotPointParcours sur les deux machines : hors de L_Ville,
	// ceux du serveur ne se posent pas (le tour l'écrit au journal) ; ceux de l'invité doivent rester inertes. Rendu par
	// FHotPointT02pRemettreCarte
	UHotPointTourEssai::ForcerPourEssai(true);

	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité (comme HotPoint.T02z.Reseau)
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
	// le temps réel (l'émulation du réseau compte en temps réel), même après un essai au temps fixe
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pPrediction(bPredite ? 1 : 0));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pReseau(Test, bPredite));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pPrediction(1));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointT02pRemettreCarte(TWeakObjectPtr<AWorldSettings>(), TSubclassOf<AGameModeBase>()));
	return true;
}

/** Sans prédiction (avant T02t ; hp.Voiture.Prediction 0, toujours possible) : l'invité suit l'état du serveur */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02pReseauTest, "HotPoint.T02p.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02pReseauTest::RunTest(const FString& Parameters)
{
	return LancerReseauT02p(this, false);
}

/** T02t : avec la prédiction (le défaut) : l'invité calcule sa voiture chez lui, recalée sur le serveur */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tReseauTest, "HotPoint.T02t.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tReseauTest::RunTest(const FString& Parameters)
{
	return LancerReseauT02p(this, true);
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
