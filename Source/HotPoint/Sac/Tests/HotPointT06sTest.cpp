// Essais de la sous-session S6 « sacs » sans monde (fiche TASKS/T06s-argent-sac-rangement.md, « Mise d'accord du 11/11 », partie « Essais »).
//   HotPoint.T06s.Tables  : Data/Sac.csv et Data/SacObjets.csv portent les décisions de la fiche (D-S6-1 à D-S6-9, Q10, Q12 B) ; chaque
//                           objet porté des civils (Data/PNJ/Civils.csv) a sa ligne ; les kits et les « donne » visent des lignes connues
//   HotPoint.T06s.Contenu : le contenu d'un sac : argent sans plafond, 6 emplacements, piles, butin et équipement, tailles et paliers
//                           aux seuils exacts, poser (butin seul), lâcher (poche sûre gardée ou non), verser avec un reste
//   HotPoint.T06s.Livrees : les tables livrées DT_Sac et DT_SacObjets ont les mêmes lignes que les CSV (jeu livré)
//   Atelier.CreerTablesSac : crée ou remplit DT_Sac et DT_SacObjets d'après les CSV (outil, lancé au tour d'Unreal)
// Les CIBLES sont les chiffres de la fiche, écrits ici exprès : c'est la fiche qu'on vérifie.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetToolsModule.h"
#include "Engine/DataTable.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Factories/DataTableFactory.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sac/HotPointSacContenu.h"
#include "Sac/HotPointSacModeles.h"
#include "Sac/HotPointSacTables.h"
#include "Data/HotPointTableCsv.h"

namespace HotPointT06s
{
	static bool Egal(float A, float B)
	{
		return FMath::IsNearlyEqual(A, B, 1e-3f);
	}

	static FHotPointCaseSac Case(FName Objet, int32 Valeur, float Charge, int32 Pile, bool bButin)
	{
		FHotPointCaseSac C;
		C.Objet = Objet;
		C.ValeurUnitaire = Valeur;
		C.Charge = Charge;
		C.Pile = Pile;
		C.bButin = bButin;
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sTablesTest, "HotPoint.T06s.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06sTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT06s;
	HotPointSacTables::Oublier();
	FHotPointLigneSac R;
	if (!TestTrue(TEXT("Data/Sac.csv : ligne SAC"), HotPointSacTables::TableSac().TrouverLigne(TEXT("SAC"), &R)))
	{
		return false;
	}
	TestEqual(TEXT("6 emplacements (GD §4, 07/11)"), R.emplacements, 6);
	TestEqual(TEXT("Butin visible au-delà de 200 $ (Q12 B)"), R.butin_visible_min, 200);
	TestTrue(TEXT("Tailles 500, 1 500, 4 000 $ (QG, RC §1)"), R.taille_1_max == 500 && R.taille_2_max == 1500 && R.taille_3_max == 4000);
	TestTrue(TEXT("Charge : 1 par 1 000 $ ; paliers 3, 8, 15 (D-S6-1)"), Egal(R.charge_par_1000, 1.f) && Egal(R.charge_moyen, 3.f) && Egal(R.charge_lourd, 8.f) && Egal(R.charge_tres_lourd, 15.f));
	TestTrue(TEXT("Vitesses (D-S6-2) : moyen 100/88 %, lourd 92/75 %, très lourd 80 %"),
		Egal(R.marche_moyen, 1.f) && Egal(R.course_moyen, 0.88f) && Egal(R.marche_lourd, 0.92f) && Egal(R.course_lourd, 0.75f) && Egal(R.marche_tres_lourd, 0.8f));
	TestTrue(TEXT("Les vitesses baissent avec le palier, sans jamais monter au-dessus de 100 %"),
		R.marche_moyen <= 1.f && R.marche_lourd <= R.marche_moyen && R.marche_tres_lourd <= R.marche_lourd && R.course_moyen <= 1.f && R.course_lourd <= R.course_moyen && R.marche_tres_lourd > 0.f);
	TestTrue(TEXT("Lancer (D-S6-4) : 0,35 s, 700 + 250 cm/s, puis × 0,85, 0,6, 0,35"),
		Egal(R.lancer_maintien_s, 0.35f) && Egal(R.lancer_vitesse_cm_s, 700.f) && Egal(R.lancer_haut_cm_s, 250.f) && Egal(R.lancer_moyen, 0.85f) && Egal(R.lancer_lourd, 0.6f) && Egal(R.lancer_tres_lourd, 0.35f));
	TestTrue(TEXT("Ramasser 1 s (GD §4) ; 5 min au sol (Q10) ; 4 min pour le sac d'un tué ; arrêté : ne garde rien (créateur, 15/11)"),
		Egal(R.ramasser_s, 1.f) && Egal(R.au_sol_s, 300.f) && Egal(R.tue_au_sol_s, 240.f) && R.arrestation_garde_pct == 0);
	TestTrue(TEXT("Sac à main (D-S6-9) : 1,5 s en douce, témoin à 15 m, jeté 30 s"), Egal(R.sac_main_douce_s, 1.5f) && Egal(R.sac_main_temoin_m, 15.f) && Egal(R.sac_main_jete_s, 30.f));
	TestTrue(TEXT("Temps bonus : + 25 % (GD §1)"), Egal(R.extraction_bonus_pct, 25.f));
	TestTrue(TEXT("Échelles du sac de butin croissantes"), R.echelle_taille_1 > 0.f && R.echelle_taille_1 <= R.echelle_taille_2 && R.echelle_taille_2 <= R.echelle_taille_3 && R.echelle_taille_3 <= R.echelle_taille_4);
	TestTrue(TEXT("G : 0,5 s entre deux demandes (tricheur : une seule par demi-seconde)"), R.g_delai_s >= 0.2f);

	// ---- Le catalogue ----
	const TArray<FName> Noms = HotPointSacTables::NomsObjets();
	TestTrue(TEXT("Data/SacObjets.csv : au moins 30 lignes"), Noms.Num() >= 30);
	const TSet<FName> Categories = { TEXT("OBJET"), TEXT("CONTENANT"), TEXT("EQUIPEMENT"), TEXT("SOIN"), TEXT("NOURRITURE") };
	for (const FName Nom : Noms)
	{
		FHotPointLigneSacObjet L;
		if (!TestTrue(FString::Printf(TEXT("%s : ligne lisible"), *Nom.ToString()), HotPointSacTables::Objet(Nom, L)))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s : catégorie connue (%s)"), *Nom.ToString(), *L.categorie.ToString()), Categories.Contains(L.categorie));
		TestTrue(FString::Printf(TEXT("%s : 0 ≤ valeur_min ≤ valeur_max ; pile ≥ 1 ; charge ≥ 0"), *Nom.ToString()), L.valeur_min >= 0 && L.valeur_min <= L.valeur_max && L.pile >= 1 && L.charge >= 0.f);
		if (L.categorie == TEXT("EQUIPEMENT") || L.categorie == TEXT("SOIN") || L.categorie == TEXT("NOURRITURE"))
		{
			TestEqual(FString::Printf(TEXT("%s : de l'équipement, pas du butin (D-S6-5)"), *Nom.ToString()), L.butin, 0);
		}
		else
		{
			TestEqual(FString::Printf(TEXT("%s : du butin"), *Nom.ToString()), L.butin, 1);
		}
		if (!L.donne.IsNone())
		{
			FHotPointLigneSacObjet Donne;
			TestTrue(FString::Printf(TEXT("%s donne %s : une ligne connue, chance de 1 à 100 %%"), *Nom.ToString(), *L.donne.ToString()),
				HotPointSacTables::Objet(L.donne, Donne) && L.donne_pct > 0.f && L.donne_pct <= 100.f);
		}
		TestFalse(FString::Printf(TEXT("%s : source écrite"), *Nom.ToString()), L.source.IsEmpty());
	}
	FHotPointLigneSacObjet SacAMain, Lingot, Pansement;
	TestTrue(TEXT("Sac à main : 20 à 80 $ et un téléphone 1 fois sur 4 (D-S6-9)"), HotPointSacTables::Objet(TEXT("SAC_A_MAIN"), SacAMain)
		&& SacAMain.valeur_min == 20 && SacAMain.valeur_max == 80 && SacAMain.donne == TEXT("TELEPHONE") && Egal(SacAMain.donne_pct, 25.f));
	TestTrue(TEXT("Lingot : 500 $, charge 4 (D-S6-3 : 4 lingots = très lourd)"), HotPointSacTables::Objet(TEXT("LINGOT"), Lingot) && Lingot.valeur_min == 500 && Egal(Lingot.charge, 4.f) && 4.f * Lingot.charge >= R.charge_tres_lourd);
	TestTrue(TEXT("Pansements en pile de 5 (Relais-cachettes §2)"), HotPointSacTables::Objet(TEXT("PANSEMENT"), Pansement) && Pansement.pile == 5);

	// ---- Chaque objet porté des civils a sa ligne (sauf la poussette, Q4 A) ----
	FString Civils;
	if (TestTrue(TEXT("Data/PNJ/Civils.csv lisible"), FFileHelper::LoadFileToString(Civils, *(FPaths::ProjectDir() / TEXT("Data/PNJ/Civils.csv")))))
	{
		TArray<FString> Lignes;
		Civils.ParseIntoArrayLines(Lignes);
		int32 Colonne = INDEX_NONE;
		for (int32 I = 0; I < Lignes.Num(); ++I)
		{
			TArray<FString> Cellules;
			Lignes[I].ParseIntoArray(Cellules, TEXT(","), false);
			if (I == 0)
			{
				Colonne = Cellules.IndexOfByKey(TEXT("objets_portes"));
				continue;
			}
			if (!Cellules.IsValidIndex(Colonne))
			{
				continue;
			}
			TArray<FString> Objets;
			Cellules[Colonne].ParseIntoArray(Objets, TEXT("|"), true);
			for (const FString& Objet : Objets)
			{
				const FString Majuscules = Objet.TrimStartAndEnd().ToUpper();
				if (Majuscules.IsEmpty() || Majuscules == TEXT("POUSSETTE"))
				{
					continue;
				}
				FHotPointLigneSacObjet L;
				TestTrue(FString::Printf(TEXT("Civils.csv, %s : « %s » a sa ligne dans SacObjets.csv"), *Cellules[0], *Majuscules), HotPointSacTables::Objet(FName(*Majuscules), L));
			}
		}
	}

	// ---- Les kits de départ ne nomment que des objets connus ----
	for (const FString& Kit : { R.kit_voleur, R.kit_police })
	{
		TArray<FString> Morceaux;
		Kit.ParseIntoArray(Morceaux, TEXT(";"), true);
		TestTrue(FString::Printf(TEXT("Kit « %s » : au plus 6 objets différents"), *Kit), Morceaux.Num() > 0 && Morceaux.Num() <= R.emplacements);
		for (const FString& Morceau : Morceaux)
		{
			FString Nom, Nombre;
			Morceau.Split(TEXT(":"), &Nom, &Nombre);
			FHotPointLigneSacObjet L;
			TestTrue(FString::Printf(TEXT("Kit : %s connu, de l'équipement"), *Nom), HotPointSacTables::Objet(FName(*Nom), L) && L.butin == 0 && FCString::Atoi(*Nombre) > 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sContenuTest, "HotPoint.T06s.Contenu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06sContenuTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT06s;
	FHotPointLigneSac R; // les chiffres de la fiche (valeurs par défaut de la structure = Data/Sac.csv, vérifié par Tables)

	// ---- L'argent : sans plafond, hors des emplacements ----
	FHotPointContenuSac Sac;
	TestTrue(TEXT("Un sac neuf est vide"), Sac.EstVide() && !Sac.ContientButin() && Sac.EmplacementsLibres() == 6);
	Sac.AjouterArgent(20000, true);
	Sac.AjouterArgent(5000, false);
	TestTrue(TEXT("25 000 $ acceptés (sans plafond), 20 000 chauds, aucun emplacement pris"), Sac.Argent == 25000 && Sac.ArgentChaud == 20000 && Sac.EmplacementsLibres() == 6);
	Sac.AjouterArgent(MAX_int32, false);
	TestEqual(TEXT("L'argent s'arrête au plus grand entier (pas de débordement)"), Sac.Argent, MAX_int32);
	Sac.Vider();

	// ---- Les emplacements et les piles ----
	TestEqual(TEXT("7 pansements : 5 dans une case, 2 dans une autre"), Sac.AjouterCase(Case(TEXT("PANSEMENT"), 0, 0.1f, 5, false), 7), 0);
	TestTrue(TEXT("… donc 2 emplacements pris"), Sac.Cases.Num() == 2 && Sac.Combien(TEXT("PANSEMENT")) == 7);
	TestEqual(TEXT("3 pansements de plus : la 2e pile se remplit d'abord"), Sac.AjouterCase(Case(TEXT("PANSEMENT"), 0, 0.1f, 5, false), 3), 0);
	TestTrue(TEXT("… 10 pansements, toujours 2 emplacements"), Sac.Cases.Num() == 2 && Sac.Combien(TEXT("PANSEMENT")) == 10);
	for (int32 I = 0; I < 4; ++I)
	{
		Sac.AjouterCase(Case(TEXT("MONTRE"), 100 + I, 0.1f, 1, true), 1);
	}
	TestTrue(TEXT("4 montres : 6 emplacements pris"), Sac.Cases.Num() == 6 && Sac.EmplacementsLibres() == 0);
	TestEqual(TEXT("Une 5e montre ne tient pas (« Sac plein »)"), Sac.AjouterCase(Case(TEXT("MONTRE"), 120, 0.1f, 1, true), 1), 1);
	TestFalse(TEXT("PeutRecevoir : une montre, non"), Sac.PeutRecevoir(TEXT("MONTRE"), 1));
	TestFalse(TEXT("PeutRecevoir : un pansement, non (les piles sont pleines)"), Sac.PeutRecevoir(TEXT("PANSEMENT"), 5));
	TestEqual(TEXT("Butin = les 4 montres (100 + 101 + 102 + 103) ; les pansements ne comptent pas"), Sac.ValeurButin(), 406);
	TestTrue(TEXT("Il contient du butin"), Sac.ContientButin());

	// ---- Poser : le butin sort, l'équipement reste (D-S6-5) ----
	Sac.AjouterArgent(650, true);
	const FHotPointContenuSac Pose = Sac.SortirButin();
	TestTrue(TEXT("Posé : 650 $ et 4 montres sortent"), Pose.Argent == 650 && Pose.Cases.Num() == 4 && Pose.ValeurButin() == 1056);
	TestTrue(TEXT("Restent les 10 pansements, sans butin"), Sac.Argent == 0 && Sac.Cases.Num() == 2 && !Sac.ContientButin() && Sac.Combien(TEXT("PANSEMENT")) == 10);

	// ---- Pris à un menotté : le butin seul (GD §1, §9) ; à terre, tout le sac (Q9 A) ; la poche sûre reste sur le corps (GD §7.3) ----
	Sac.PocheSure = Case(TEXT("CARTE_BANCAIRE"), 0, 0.f, 1, false);
	Sac.PocheSure.Quantite = 1;
	Sac.AjouterArgent(300, true);
	FHotPointContenuSac Menotte = Sac;
	const FHotPointContenuSac TombeMenotte = Menotte.SortirButin();
	TestTrue(TEXT("Pris à un menotté : seuls les 300 $ partent ; les pansements et la poche sûre restent"),
		TombeMenotte.Argent == 300 && TombeMenotte.Cases.Num() == 0 && Menotte.Combien(TEXT("PANSEMENT")) == 10 && Menotte.PocheSure.Objet == TEXT("CARTE_BANCAIRE"));
	const FHotPointContenuSac TombeATerre = Sac.SortirTout(true);
	TestTrue(TEXT("À terre : tout le sac tombe (300 $ et les pansements), la poche sûre reste sur le corps"),
		TombeATerre.Argent == 300 && TombeATerre.Combien(TEXT("PANSEMENT")) == 10 && TombeATerre.PocheSure.EstVide() && Sac.PocheSure.Objet == TEXT("CARTE_BANCAIRE") && Sac.Cases.Num() == 0);
	TestTrue(TEXT("La poche sûre ne compte jamais comme butin"), !Sac.ContientButin() && Sac.ValeurButin() == 0);
	Sac.Vider();

	// ---- Arrestation confirmée (règle du créateur, 11/11) : 90 % du butin saisi, 10 % gardés, outils et soins saisis ----
	{
		FHotPointContenuSac Arrete;
		Arrete.AjouterArgent(1000, true);
		Arrete.AjouterCase(Case(TEXT("CARTOUCHES"), 9, 0.3f, 10, true), 10);
		Arrete.AjouterCase(Case(TEXT("MONTRE"), 120, 0.1f, 1, true), 1);
		Arrete.AjouterCase(Case(TEXT("PANSEMENT"), 0, 0.1f, 5, false), 2);
		Arrete.PocheSure = Case(TEXT("CARTE_BANCAIRE"), 0, 0.f, 1, false);
		Arrete.PocheSure.Quantite = 1;
		FHotPointContenuSac Garde;
		const FHotPointContenuSac Saisi = Arrete.SortirPourArrestation(10, Garde);
		TestTrue(TEXT("Arrêté : saisis 900 $, 9 cartouches, la montre (objet seul) et les pansements"),
			Saisi.Argent == 900 && Saisi.Combien(TEXT("CARTOUCHES")) == 9 && Saisi.Combien(TEXT("MONTRE")) == 1 && Saisi.Combien(TEXT("PANSEMENT")) == 2);
		TestTrue(TEXT("Arrêté : il garde 100 $, 1 cartouche et sa poche sûre"),
			Garde.Argent == 100 && Garde.Combien(TEXT("CARTOUCHES")) == 1 && Garde.Combien(TEXT("MONTRE")) == 0 && Garde.PocheSure.Objet == TEXT("CARTE_BANCAIRE"));
		TestTrue(TEXT("Arrêté : son sac est vide ; la part chaude suit (100 gardés)"), Arrete.EstVide() && Garde.ArgentChaud == 100 && Saisi.ArgentChaud == 900);
	}

	// ---- Verser (ramasser) : l'argent entre toujours, les objets selon la place ----
	FHotPointContenuSac Ramasseur;
	for (int32 I = 0; I < 5; ++I)
	{
		Ramasseur.AjouterCase(Case(*FString::Printf(TEXT("OUTIL_%d"), I), 0, 0.f, 1, false), 1);
	}
	FHotPointContenuSac AuSol = Pose;
	TestTrue(TEXT("Ramasser : quelque chose bouge"), Ramasseur.Verser(AuSol));
	TestTrue(TEXT("… les 650 $ entrent, une seule montre tient (1 emplacement libre)"), Ramasseur.Argent == 650 && Ramasseur.Cases.Num() == 6 && Ramasseur.Combien(TEXT("MONTRE")) == 1);
	TestTrue(TEXT("… 3 montres restent au sol, sans argent"), AuSol.Argent == 0 && AuSol.Cases.Num() == 3 && !AuSol.EstVide());
	TestTrue(TEXT("… l'argent garde sa part chaude"), Ramasseur.ArgentChaud == 650);

	// ---- Tailles du sac de butin (Q12 B ; QG) ----
	struct FTaille { int32 Valeur; int32 Attendue; };
	for (const FTaille& T : { FTaille{0, 0}, FTaille{199, 0}, FTaille{200, 0}, FTaille{201, 1}, FTaille{500, 1}, FTaille{501, 2}, FTaille{1500, 2}, FTaille{1501, 3}, FTaille{4000, 3}, FTaille{4001, 4}, FTaille{20000, 4} })
	{
		TestEqual(FString::Printf(TEXT("Taille du sac pour %d $"), T.Valeur), FHotPointContenuSac::Taille(T.Valeur, R), T.Attendue);
	}

	// ---- Paliers de charge (D-S6-1 à D-S6-3) ----
	struct FPalier { float Charge; int32 Attendu; const TCHAR* Quoi; };
	for (const FPalier& P : { FPalier{0.f, 0, TEXT("vide")}, FPalier{2.99f, 0, TEXT("2 990 $")}, FPalier{3.f, 1, TEXT("3 000 $")}, FPalier{7.99f, 1, TEXT("7 990 $")}, FPalier{8.f, 2, TEXT("2 lingots")}, FPalier{14.99f, 2, TEXT("14 990 $")}, FPalier{15.f, 3, TEXT("15 000 $")} })
	{
		TestEqual(FString::Printf(TEXT("Palier de charge : %s (%.2f)"), P.Quoi, P.Charge), FHotPointContenuSac::Palier(P.Charge, R), P.Attendu);
	}
	FHotPointContenuSac Banque;
	Banque.AjouterArgent(4200, true);
	TestEqual(TEXT("Une banque de nuit (4 200 $) : palier moyen"), FHotPointContenuSac::Palier(Banque.Charge(R), R), 1);
	FHotPointContenuSac Superette;
	Superette.AjouterArgent(300, true);
	TestEqual(TEXT("Une supérette (300 $) : léger"), FHotPointContenuSac::Palier(Superette.Charge(R), R), 0);
	FHotPointContenuSac Or;
	Or.AjouterCase(Case(TEXT("LINGOT"), 500, 4.f, 1, true), 4);
	TestEqual(TEXT("4 lingots : très lourd"), FHotPointContenuSac::Palier(Or.Charge(R), R), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sOutilTables, "Atelier.CreerTablesSac", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointT06sOutilTables::RunTest(const FString& Parameters)
{
	struct FTable { FHotPointTableCsv* Csv; UScriptStruct* Structure; };
	for (const FTable& T : { FTable{&HotPointSacTables::TableSac(), FHotPointLigneSac::StaticStruct()}, FTable{&HotPointSacTables::TableObjets(), FHotPointLigneSacObjet::StaticStruct()} })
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06sLivreesTest, "HotPoint.T06s.Livrees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06sLivreesTest::RunTest(const FString& Parameters)
{
	struct FTable { FHotPointTableCsv* Csv; UScriptStruct* Structure; };
	for (const FTable& T : { FTable{&HotPointSacTables::TableSac(), FHotPointLigneSac::StaticStruct()}, FTable{&HotPointSacTables::TableObjets(), FHotPointLigneSacObjet::StaticStruct()} })
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, T.Csv->CheminTable(), nullptr, LOAD_NoWarn);
		const UDataTable* Lue = T.Csv->Charger();
		if (!TestNotNull(FString::Printf(TEXT("Table livrée %s"), T.Csv->CheminTable()), Livree) || !TestNotNull(TEXT("CSV lu"), Lue))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("%s : mêmes lignes que %s"), T.Csv->CheminTable(), *T.Csv->CheminCsv()), Livree->GetRowNames() == Lue->GetRowNames());
		for (const FName Ligne : Lue->GetRowNames())
		{
			const uint8* A = Livree->FindRowUnchecked(Ligne);
			const uint8* B = Lue->FindRowUnchecked(Ligne);
			TestTrue(FString::Printf(TEXT("%s, %s : mêmes valeurs"), T.Csv->CheminTable(), *Ligne.ToString()), A && B && T.Structure->CompareScriptStruct(A, B, PPF_None));
		}
	}
	return true;
}

#endif
