// Essais sans partie de la sous-session S11 « animations-civils » (fiche TASKS/TM2-circulation-pietons.md, partie S11) :
//   HotPoint.TM2.Tables    : Gestes.csv, Foule.csv, Civils.csv lus ; chaque animation existe sur le squelette de Manny ; chaque civil
//                            a son maillage ; chaque groupe nommé par le code existe ; les boucles de marche et de fuite avancent
//                            (vitesse propre ≥ 40 cm/s, sinon le repli du code est vérifié) ; la table livrée = le CSV
//   HotPoint.TM2.Suites    : la suite des gestes d'un groupe ne dépend que de la graine et du temps (toutes les machines, un joueur
//                            qui arrive en cours de partie) ; DEBUT d'abord ; FIN seulement en sortant ; aucun trou sur 5 minutes
//   HotPoint.TM2.Trottoirs : le plan des routes donne des lignes de trottoir (pas sur la voie rapide), à la bonne distance de l'axe,
//                            reliées aux coins de rue
//   Atelier.CreerTablesPnj : crée ou remplit DT_PnjGestes, DT_PnjFoule, DT_PnjCivils d'après les CSV (outil, au tour d'Unreal)

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetToolsModule.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/DataTableFactory.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Data/HotPointTableCsv.h"
#include "PNJ/HotPointCivil.h"
#include "PNJ/HotPointCivilGestes.h"
#include "PNJ/HotPointFoule.h"
#include "PNJ/HotPointPnjTables.h"

namespace HotPointTM2Essais
{
	/** Les groupes que le code nomme (HotPointCivilIA.cpp, HotPointFoule.cpp, HotPointCivil.cpp) */
	static const TCHAR* GroupesDuCode[] = {
		TEXT("MARCHE_DETENDUE"), TEXT("FUITE_PANIQUE"), TEXT("TELEPHONE"), TEXT("PAUSE"), TEXT("FLANER"), TEXT("LACETS"), TEXT("ATTENTE"),
		TEXT("PHOTO"), TEXT("BANC"), TEXT("PARLER"), TEXT("MAINS_LEVEES"), TEXT("DONNER"), TEXT("CACHE"), TEXT("COUCHE"), TEXT("APPEL"),
		TEXT("BOUSCULE_F"), TEXT("BOUSCULE_B"), TEXT("BOUSCULE_L"), TEXT("BOUSCULE_R"), TEXT("ECART_G_LOIN"), TEXT("ECART_D_LOIN"),
		TEXT("POSTE"), TEXT("ENCAISSER"), TEXT("SERVIR"), TEXT("ACCUEIL"), TEXT("CLIENT"), TEXT("MAINS_LEVEES_SUITE"), TEXT("CURIEUX"),
		TEXT("RIPOSTE_FRAPPE"), TEXT("RIPOSTE_TIR"), TEXT("DISTRIBUTEUR"), TEXT("FUITE_ACCROUPI"), TEXT("VITRINE"), TEXT("ECART_G"), TEXT("ECART_D"),
		TEXT("ECART_AR") };
	/** Bornes des vitesses propres des boucles (cm/s) : marche humaine 0,6 à 2,5 m/s, jogging 1,8 à 4,2, course 2 à 7,5 (Bohannon 1997 ; sprint) */
	static float VitesseMin(FName Groupe)
	{
		const FString G = Groupe.ToString();
		return G == TEXT("JOGGING") ? 180.f : (G == TEXT("FUITE_ACCROUPI") ? 50.f : (G.StartsWith(TEXT("FUITE")) ? 200.f : 60.f));
	}
	static float VitesseMax(FName Groupe)
	{
		const FString G = Groupe.ToString();
		return G == TEXT("JOGGING") ? 420.f : (G == TEXT("FUITE_ACCROUPI") ? 350.f : (G.StartsWith(TEXT("FUITE")) ? 750.f : 250.f));
	}
	static const TCHAR* SqueletteManny = TEXT("/Game/Characters/Mannequins/Meshes/SK_Mannequin.SK_Mannequin");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2TablesTest, "HotPoint.TM2.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTM2TablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM2Essais;
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	TestTrue(TEXT("Foule.csv : 8 par joueur, 60 au plus, menace 8 m / 6 s / 3 s (GAME_DESIGN §4)"),
		F.par_joueur == 8 && F.plafond == 60 && FMath::IsNearlyEqual(F.menace_m, 8.f) && FMath::IsNearlyEqual(F.menace_s, 6.f) && FMath::IsNearlyEqual(F.apres_menace_s, 3.f));
	TestTrue(TEXT("Foule.csv : les parts des réactions font 100 %"), FMath::IsNearlyEqual(F.part_fuite + F.part_cache + F.part_couche + F.part_appel + F.part_curieux, 1.f, 0.001f));
	TestTrue(TEXT("Foule.csv : marche jeune > adulte > âgé (Bohannon 1997), fuite plus rapide que la marche"),
		F.marche_jeune_cms > F.marche_adulte_cms && F.marche_adulte_cms > F.marche_age_cms && F.fuite_age_cms > F.marche_jeune_cms);

	// ---- les gestes ----
	const USkeleton* Manny = LoadObject<USkeleton>(nullptr, SqueletteManny);
	TestNotNull(TEXT("Squelette de Manny"), Manny);
	const TMap<FName, FHotPointGroupeGestes>& Groupes = HotPointPnjTables::Groupes();
	TestTrue(FString::Printf(TEXT("Gestes.csv : %d groupes lus"), Groupes.Num()), Groupes.Num() >= 30);
	int32 Lignes = 0;
	TSet<FString> Animations;
	for (const TPair<FName, FHotPointGroupeGestes>& G : Groupes)
	{
		for (const TArray<FHotPointGestePnj>* Partie : { &G.Value.Debut, &G.Value.Boucle, &G.Value.Fin })
		{
			for (const FHotPointGestePnj& L : *Partie)
			{
				++Lignes;
				Animations.Add(L.Chemin);
				const UAnimSequenceBase* A = HotPointPnjTables::Animation(L.Chemin);
				if (TestNotNull(FString::Printf(TEXT("%s : %s"), *L.Nom.ToString(), *L.Chemin), A))
				{
					TestTrue(FString::Printf(TEXT("%s : sur le squelette de Manny"), *L.Nom.ToString()), A->GetSkeleton() == Manny);
					TestTrue(FString::Printf(TEXT("%s : durée > 0,2 s"), *L.Nom.ToString()), A->GetPlayLength() > 0.2f);
				}
			}
		}
	}
	AddInfo(FString::Printf(TEXT("Gestes.csv : %d lignes, %d animations différentes"), Lignes, Animations.Num()));
	for (const TCHAR* Nom : GroupesDuCode)
	{
		TestNotNull(FString::Printf(TEXT("Groupe nommé par le code : %s"), Nom), HotPointPnjTables::Groupe(FName(Nom)));
	}
	// contre l'effet clone : 3 variantes au moins pour la fuite, l'attente, la cachette, les mains levées et la discussion
	for (const TCHAR* Nom : { TEXT("FUITE_PANIQUE"), TEXT("PAUSE"), TEXT("CACHE"), TEXT("PARLER"), TEXT("ATTENTE") })
	{
		const FHotPointGroupeGestes* G = HotPointPnjTables::Groupe(FName(Nom));
		TestTrue(FString::Printf(TEXT("%s : 3 variantes au moins"), Nom), G && G->Boucle.Num() >= 3);
	}

	// ---- les civils ----
	// une copie : la table peut être relue pendant la boucle (MaillageDuType → Civil → Civils)
	const TArray<TPair<FName, FHotPointLigneCivilPnj>> Civils = HotPointPnjTables::Civils();
	TestEqual(TEXT("Civils.csv : 17 civils"), Civils.Num(), 17);
	int32 Passants = 0;
	for (const TPair<FName, FHotPointLigneCivilPnj>& C : Civils)
	{
		const USkeletalMesh* M = AHotPointCivil::MaillageDuType(C.Key);
		if (TestNotNull(FString::Printf(TEXT("%s : maillage %s"), *C.Key.ToString(), *C.Value.maillage), M))
		{
			TestTrue(FString::Printf(TEXT("%s : squelette de Manny"), *C.Key.ToString()), M->GetSkeleton() == Manny);
		}
		TestTrue(FString::Printf(TEXT("%s : allure connue"), *C.Key.ToString()), C.Value.allure == TEXT("JEUNE") || C.Value.allure == TEXT("ADULTE") || C.Value.allure == TEXT("AGE"));
		for (const FName Locomotion : { C.Value.marche, C.Value.fuite })
		{
			FHotPointGestePnj L;
			if (!TestTrue(FString::Printf(TEXT("%s : groupe %s"), *C.Key.ToString(), *Locomotion.ToString()), UHotPointCivilGestes::LigneLocomotion(Locomotion, 0, L)))
			{
				continue;
			}
			const float Propre = HotPointPnjTables::VitessePropre(L, HotPointPnjTables::Animation(L.Chemin));
			// la vitesse de la boucle tient dans les bornes humaines : sinon la cadence se bloque (0,5 ou 2) et les pieds glissent
			TestTrue(FString::Printf(TEXT("%s : %s avance à une vitesse humaine (%.0f cm/s, %.0f à %.0f)"), *C.Key.ToString(), *L.Chemin, Propre,
				VitesseMin(Locomotion), VitesseMax(Locomotion)), Propre >= VitesseMin(Locomotion) && Propre <= VitesseMax(Locomotion));
			if (Propre < 40.f)
			{
				// le code se replie sur la marche détendue ou la fuite de panique : on vérifie que le repli avance, lui
				FHotPointGestePnj Repli;
				const FName NomRepli = Locomotion.ToString().StartsWith(TEXT("FUITE")) ? FName(TEXT("FUITE_PANIQUE")) : FName(TEXT("MARCHE_DETENDUE"));
				UHotPointCivilGestes::LigneLocomotion(NomRepli, 0, Repli);
				const float VRepli = HotPointPnjTables::VitessePropre(Repli, HotPointPnjTables::Animation(Repli.Chemin));
				AddInfo(FString::Printf(TEXT("%s : %s n'avance pas (%.0f cm/s) : repli %s (%.0f cm/s)"), *C.Key.ToString(), *L.Chemin, Propre, *Repli.Chemin, VRepli));
				TestTrue(FString::Printf(TEXT("%s : le repli de %s avance"), *C.Key.ToString(), *Locomotion.ToString()), VRepli >= 40.f);
			}
			else
			{
				AddInfo(FString::Printf(TEXT("%s : %s, vitesse propre %.0f cm/s"), *C.Key.ToString(), *L.Chemin, Propre));
			}
		}
		Passants += HotPointPnjTables::ARole(C.Value, TEXT("PASSANT")) && C.Value.poids_foule > 0.f ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("Au moins 12 types de passants dans la rue (%d)"), Passants), Passants >= 12);

	// ---- la table livrée = le CSV ----
	for (FHotPointTableCsv* T : { &HotPointPnjTables::TableGestes(), &HotPointPnjTables::TableFoule(), &HotPointPnjTables::TableCivils() })
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T->CheminTable(), nullptr, LOAD_NoWarn);
		const UDataTable* Lue = T->Charger();
		if (TestNotNull(FString::Printf(TEXT("Table livrée %s (Atelier.CreerTablesPnj)"), T->CheminTable()), Livree) && Lue)
		{
			TestEqual(FString::Printf(TEXT("%s : mêmes lignes que %s"), T->CheminTable(), *T->CheminCsv()), Livree->GetTableAsCSV(), Lue->GetTableAsCSV());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2SuitesTest, "HotPoint.TM2.Suites", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTM2SuitesTest::RunTest(const FString& Parameters)
{
	for (const TPair<FName, FHotPointGroupeGestes>& G : HotPointPnjTables::Groupes())
	{
		const FString Nom = G.Key.ToString();
		if (G.Value.Debut.Num() + G.Value.Boucle.Num() == 0)
		{
			continue;
		}
		int32 Trous = 0;
		int32 Differents = 0;
		FName Precedent;
		for (double T = 0.0; T < 300.0; T += 0.5)
		{
			FHotPointGestePnj A, B;
			double PA = 0.0, PB = 0.0;
			const bool bA = UHotPointCivilGestes::Evaluer(G.Value, 42, 17, T, false, A, PA);
			const bool bB = UHotPointCivilGestes::Evaluer(G.Value, 42, 17, T, false, B, PB);
			Trous += bA ? 0 : 1;
			if (bA && (A.Nom != B.Nom || !FMath::IsNearlyEqual(PA, PB)))
			{
				AddError(FString::Printf(TEXT("%s : deux machines ne jouent pas la même chose à %.1f s"), *Nom, T));
				break;
			}
			if (bA && A.Nom != Precedent)
			{
				++Differents;
				Precedent = A.Nom;
			}
		}
		TestEqual(FString::Printf(TEXT("%s : aucun trou sur 5 minutes"), *Nom), Trous, 0);
		if (G.Value.Debut.Num() > 0 && G.Value.Boucle.Num() > 0)
		{
			FHotPointGestePnj D;
			double P = 0.0;
			UHotPointCivilGestes::Evaluer(G.Value, 3, 200, 0.0, false, D, P);
			TestTrue(FString::Printf(TEXT("%s : commence par un DEBUT"), *Nom), G.Value.Debut.ContainsByPredicate([&D](const FHotPointGestePnj& X) { return X.Nom == D.Nom; }));
		}
		if (G.Value.Boucle.Num() >= 3)
		{
			TestTrue(FString::Printf(TEXT("%s : la suite varie (%d changements en 5 min)"), *Nom, Differents), Differents >= 3);
		}
		FHotPointGestePnj Fin;
		double PFin = 0.0;
		const bool bFin = UHotPointCivilGestes::Evaluer(G.Value, 9, 9, 0.1, true, Fin, PFin);
		TestEqual(FString::Printf(TEXT("%s : FIN jouée en sortant si et seulement si le groupe en a une"), *Nom), bFin, G.Value.Fin.Num() > 0);
	}
	// deux graines différentes ne donnent pas la même suite (deux civils côte à côte)
	if (const FHotPointGroupeGestes* Pause = HotPointPnjTables::Groupe(TEXT("PAUSE")))
	{
		int32 Egaux = 0;
		for (double T = 0.0; T < 120.0; T += 1.0)
		{
			FHotPointGestePnj A, B;
			double PA = 0.0, PB = 0.0;
			UHotPointCivilGestes::Evaluer(*Pause, 1, 50, T, false, A, PA);
			UHotPointCivilGestes::Evaluer(*Pause, 2, 120, T, false, B, PB);
			Egaux += A.Nom == B.Nom && FMath::Abs(PA - PB) < 0.2 ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("PAUSE : deux civils voisins ne sont pas synchronisés (%d instants identiques sur 120)"), Egaux), Egaux < 30);
	}
	TestTrue(TEXT("Cadence par corps entre 0,9 et 1,1"), FMath::IsNearlyEqual(UHotPointCivilGestes::VariationCadence(0), 0.9f) && FMath::IsNearlyEqual(UHotPointCivilGestes::VariationCadence(255), 1.1f));

	// la suite gardée (temps constant) donne exactement le même geste que le calcul depuis le début, sur 20 minutes d'activité
	for (const TCHAR* NomGroupe : { TEXT("PARLER"), TEXT("SERVIR"), TEXT("PAUSE") })
	{
		const FHotPointGroupeGestes* G = HotPointPnjTables::Groupe(NomGroupe);
		if (!TestNotNull(FString::Printf(TEXT("groupe %s"), NomGroupe), G))
		{
			continue;
		}
		FHotPointSuiteGestes Suite;
		int32 Ecarts = 0;
		for (double T = 0.0; T < 1200.0; T += 0.7)
		{
			FHotPointGestePnj A, B;
			double PA = 0.0, PB = 0.0;
			const bool bA = UHotPointCivilGestes::Evaluer(*G, 77, 31, T, false, A, PA);
			const bool bB = UHotPointCivilGestes::Evaluer(*G, 77, 31, T, false, B, PB, nullptr, &Suite, FName(NomGroupe));
			Ecarts += bA != bB || A.Nom != B.Nom || FMath::Abs(PA - PB) > 1e-3 ? 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("%s : la suite gardée = la suite recalculée (écarts sur 1 715 instants)"), NomGroupe), Ecarts, 0);
	}
	// un geste joué une fois (bousculé) : terminé après sa durée, jamais rejoué
	if (const FHotPointGroupeGestes* Bouscule = HotPointPnjTables::Groupe(TEXT("BOUSCULE_F")))
	{
		FHotPointGestePnj L;
		double P = 0.0;
		bool bTermine = true;
		UHotPointCivilGestes::Evaluer(*Bouscule, 3, 10, 0.1, false, L, P, &bTermine);
		TestFalse(TEXT("BOUSCULE_F : en cours au début"), bTermine);
		UHotPointCivilGestes::Evaluer(*Bouscule, 3, 10, 30.0, false, L, P, &bTermine);
		TestTrue(TEXT("BOUSCULE_F : terminé après sa durée (il n'est pas rejoué)"), bTermine);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2TrottoirsTest, "HotPoint.TM2.Trottoirs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTM2TrottoirsTest::RunTest(const FString& Parameters)
{
	// un plan d'essai : une avenue (36 m dont 24 de chaussée : trottoirs de 6 m) et une voie rapide (pas de trottoir)
	const FString Essai = TEXT("{\"carte\":\"ESSAI\",\"aretes\":[{\"troncon\":\"AV\",\"niveau\":\"SOL\",\"largeur\":36.0,\"chaussee\":24.0},")
		TEXT("{\"troncon\":\"AR\",\"niveau\":\"SOL\",\"largeur\":37.0,\"chaussee\":34.0},{\"troncon\":\"RUE\",\"niveau\":\"SOL\",\"largeur\":16.0,\"chaussee\":8.0}],")
		TEXT("\"troncons\":[{\"nom\":\"AV\",\"niveau\":\"SOL\",\"points\":[[0,0,0],[10,0,0],[20,0,0]]},")
		TEXT("{\"nom\":\"AR\",\"niveau\":\"SOL\",\"points\":[[0,100,0],[10,100,0]]},")
		TEXT("{\"nom\":\"RUE\",\"niveau\":\"SOL\",\"points\":[[34,-10,0],[34,-30,0]]}]}");
	const TArray<FHotPointVoiePietons> Voies = UHotPointFoule::LireTrottoirs(Essai);
	TestEqual(TEXT("Essai : 2 lignes pour l'avenue, 2 pour la rue, aucune pour la voie rapide"), Voies.Num(), 4);
	if (Voies.Num() >= 2)
	{
		// à 40 % du trottoir depuis la bordure : 12 m + 0,4 × 6 m = 14,4 m de l'axe
		TestTrue(TEXT("Avenue : ligne à 14,4 m de l'axe, de chaque côté"),
			FMath::IsNearlyEqual(FMath::Abs(Voies[0].Points[1].Y), 1440.0, 1.0) && FMath::IsNearlyEqual(FMath::Abs(Voies[1].Points[1].Y), 1440.0, 1.0)
			&& Voies[0].Points[1].Y * Voies[1].Points[1].Y < 0.0);
	}
	int32 Coins = 0;
	for (const FHotPointVoiePietons& V : Voies)
	{
		Coins += V.Suites[0].Num() + V.Suites[1].Num();
		TestTrue(TEXT("Au plus 2 suites par bout"), V.Suites[0].Num() <= 2 && V.Suites[1].Num() <= 2);
	}
	TestTrue(TEXT("Le bout de l'avenue et celui de la rue (à moins de 25 m) se continuent"), Coins > 0);

	// le vrai plan de la ville neuve
	FString Texte;
	if (TestTrue(TEXT("Data/VilleNeuve/Graphe_VilleNeuve.json lisible"), FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Graphe_VilleNeuve.json")))))
	{
		const TArray<FHotPointVoiePietons> Ville = UHotPointFoule::LireTrottoirs(Texte);
		int32 Points = 0;
		int32 SansSuite = 0;
		for (const FHotPointVoiePietons& V : Ville)
		{
			Points += V.Points.Num();
			SansSuite += (V.Suites[0].Num() == 0 ? 1 : 0) + (V.Suites[1].Num() == 0 ? 1 : 0);
		}
		AddInfo(FString::Printf(TEXT("Ville neuve : %d lignes de trottoir, %d points, %d bouts sans suite (demi-tour)"), Ville.Num(), Points, SansSuite));
		TestTrue(TEXT("Ville neuve : 20 lignes de trottoir au moins"), Ville.Num() >= 20);
		TestTrue(TEXT("Ville neuve : la plupart des bouts continuent (moins d'un quart de demi-tours)"), SansSuite * 4 < Ville.Num() * 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM2OutilTables, "Atelier.CreerTablesPnj", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointTM2OutilTables::RunTest(const FString& Parameters)
{
	// -TablePnj=DT_PnjFoule pour actualiser seulement le fichier verrouillé par cet atelier.
	FString Cible;
	const bool bFiltrer = FParse::Value(FCommandLine::Get(), TEXT("TablePnj="), Cible);
	bool bTrouvee = false;
	struct FTable { FHotPointTableCsv* Csv; UScriptStruct* Structure; };
	for (const FTable& T : { FTable{&HotPointPnjTables::TableGestes(), FHotPointLigneGestePnj::StaticStruct()},
		FTable{&HotPointPnjTables::TableFoule(), FHotPointLigneFoule::StaticStruct()},
		FTable{&HotPointPnjTables::TableCivils(), FHotPointLigneCivilPnj::StaticStruct()} })
	{
		const FString Chemin = T.Csv->CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		if (bFiltrer && NomAsset != Cible) continue;
		bTrouvee = true;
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
	return TestTrue(TEXT("Au moins une table PNJ sélectionnée"), bTrouvee);
}

#endif
