// Tests automatiques de la tâche T03 : les fondations (fiche, étape 3).
//   HotPoint.T03.Tables      : chaque CSV se lit, ses colonnes sont celles de sa structure, chaque chiffre de GAME_DESIGN.md y est
//   HotPoint.T03.Livrees     : les tables livrées (DT_*) sont identiques aux CSV
//   HotPoint.T03.Coherence   : les tables sont cohérentes entre elles et avec les temps du document
//   HotPoint.T03.Evenements  : le canal d'événements de Core
// Les CIBLES de ces tests sont les chiffres de GAME_DESIGN.md (écrits ici, en dur, exprès : c'est le document qu'on vérifie).
// Aucun test réseau (interdit avant T09).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/DataTable.h"
#include "Misc/FileHelper.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "GameFramework/Actor.h"
#include "HotPoint.h"
#include "Core/HotPointEvenements.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTableVehicules.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointTablesLieux.h"

namespace HotPointT03
{
	static constexpr float Tol = 1e-3f;

	static bool Egal(float A, float B, float Tolerance = Tol)
	{
		return FMath::IsNearlyEqual(A, B, Tolerance);
	}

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

	/** Les champs d'une structure de ligne, par nom */
	static TSet<FString> ChampsDeLaStructure(const UScriptStruct* Structure)
	{
		TSet<FString> Champs;
		for (TFieldIterator<FProperty> It(Structure, EFieldIterationFlags::None); It; ++It)
		{
			Champs.Add(It->GetName());
		}
		return Champs;
	}
}

// ============================================================================================================
// 1. Les CSV : lecture, colonnes, chiffres de GAME_DESIGN.md
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT03TablesTest, "HotPoint.T03.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT03TablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT03;
	using namespace HotPointTablesJeu;

	// ---- lecture, colonnes, nombre de lignes ----
	// T05a : la 7e table, Sante (une ligne), est vérifiée ici avec les autres ; T07a : la 8e, Police (une ligne) ; T05b : la 9e, Tir (une ligne)
	// T06a : Butin par type de point (19 lignes au lieu de 14, mêmes totaux par lieu) ; Lieux (le quartier : 3 lieux, 2 planques, 1 extraction), TypesLieux, Fouille
	// DA2 (28/12) : + 108 échoppes des Halles (Lieux), leurs 2 types et leurs 2 lignes de butin
	// DA5 (29/12) : la grande boulangerie absorbe deux voisines : 106 échoppes
	const TMap<FString, int32> LignesAttendues = { { TEXT("Lieux"), 134 }, { TEXT("TypesLieux"), 20 }, { TEXT("Fouille"), 1 }, { TEXT("Armes"), 8 }, { TEXT("Munitions"), 2 }, { TEXT("Butin"), 61 }, { TEXT("Chaleur"), 4 }, { TEXT("ChaleurActes"), 27 }, { TEXT("Oubli"), 1 }, { TEXT("Sante"), 1 }, { TEXT("Police"), 1 }, { TEXT("Tir"), 1 } };
	for (const FDescription& Description : Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		const FString Nom = Description.Nom;
		if (!TestTrue(FString::Printf(TEXT("%s : nombre de lignes attendu connu de ce test"), *Nom), LignesAttendues.Contains(Nom)))
		{
			continue;
		}

		FString Texte;
		if (!TestTrue(FString::Printf(TEXT("%s : %s se lit"), *Nom, *Csv.CheminCsv()), FFileHelper::LoadFileToString(Texte, *Csv.CheminCsv())))
		{
			continue;
		}

		TStrongObjectPtr<UDataTable> Essai(NewObject<UDataTable>(GetTransientPackage()));
		Essai->RowStruct = Description.Structure();
		const TArray<FString> Problemes = Essai->CreateTableFromCSVString(Texte);
		TestEqual(FString::Printf(TEXT("%s : aucun problème de lecture (%s)"), *Nom, *FString::Join(Problemes, TEXT(" ; "))), Problemes.Num(), 0);
		TestEqual(FString::Printf(TEXT("%s : nombre de lignes"), *Nom), Essai->GetRowNames().Num(), LignesAttendues[Nom]);

		// chaque colonne est un champ de la structure et chaque champ une colonne : rien n'est ignoré en silence
		const TSet<FString> Champs = ChampsDeLaStructure(Description.Structure());
		TSet<FString> Colonnes;
		for (const FString& Colonne : ColonnesDuCsv(Texte))
		{
			Colonnes.Add(Colonne);
		}
		TestTrue(FString::Printf(TEXT("%s : les colonnes du CSV sont exactement les champs de la structure"), *Nom), Colonnes.Num() == Champs.Num() && Colonnes.Includes(Champs));
	}

	// ---- Armes (GAME_DESIGN §6) ----
	{
		FHotPointLigneArme Couteau, Pistolet, Mitraillette, Mitrailleuse;
		const bool bToutes = TrouverArme(NomCouteau(), Couteau) && TrouverArme(NomPistolet(), Pistolet) && TrouverArme(NomMitraillette(), Mitraillette) && TrouverArme(NomMitrailleuse(), Mitrailleuse);
		if (TestTrue(TEXT("Les 4 armes existent"), bToutes))
		{
			TestTrue(TEXT("Couteau : 25 dégâts, 1 coup/s, portée 1,5 m, silencieux, sans chargeur"), Egal(Couteau.degats, 25.f) && Egal(Couteau.cadence_par_s, 1.f) && Egal(Couteau.portee_m, 1.5f) && Couteau.silencieux && Couteau.chargeur == 0);
			TestTrue(TEXT("Pistolet : 34 dégâts (12 tenu par une IA), 3,33 tirs/s, chargeur 12, portée 40 m, rechargement 1,5 s"), Egal(Pistolet.degats, 34.f) && Egal(Pistolet.degats_ia, 12.f) && Egal(Pistolet.cadence_par_s, 3.33f) && Pistolet.chargeur == 12 && Egal(Pistolet.portee_m, 40.f) && Egal(Pistolet.rechargement_s, 1.5f));
			TestTrue(TEXT("Mitraillette : 20 dégâts (7 pour une IA), 10 tirs/s, chargeur 30, portée 25 m, dégâts en baisse après 15 m"), Egal(Mitraillette.degats, 20.f) && Egal(Mitraillette.degats_ia, 7.f) && Egal(Mitraillette.cadence_par_s, 10.f) && Mitraillette.chargeur == 30 && Egal(Mitraillette.portee_m, 25.f) && Egal(Mitraillette.degats_baisse_apres_m, 15.f) && Mitraillette.degats_baisse_pct > 0.f);
			TestTrue(TEXT("Mitrailleuse : 22 dégâts (9 pour une IA), 12 tirs/s, bande de 100, portée 50 m, porteur −30 % de vitesse"), Egal(Mitrailleuse.degats, 22.f) && Egal(Mitrailleuse.degats_ia, 9.f) && Egal(Mitrailleuse.cadence_par_s, 12.f) && Mitrailleuse.chargeur == 100 && Egal(Mitrailleuse.portee_m, 50.f) && Egal(Mitrailleuse.vitesse_porteur_pct, 70.f));
			TestTrue(TEXT("Seule la mitrailleuse ralentit son porteur"), Egal(Couteau.vitesse_porteur_pct, 100.f) && Egal(Pistolet.vitesse_porteur_pct, 100.f) && Egal(Mitraillette.vitesse_porteur_pct, 100.f));
			TestTrue(TEXT("Seul le couteau est silencieux"), !Pistolet.silencieux && !Mitraillette.silencieux && !Mitrailleuse.silencieux);
			TestTrue(TEXT("Balles contre les véhicules : pistolet 0,5 %, mitraillette 0,3 %, mitrailleuse 0,5 %"), Egal(Pistolet.degats_vehicule_pct, 0.5f) && Egal(Mitraillette.degats_vehicule_pct, 0.3f) && Egal(Mitrailleuse.degats_vehicule_pct, 0.5f));
			TestTrue(TEXT("Rafale : séparée par moins de 1 s (mitraillette et mitrailleuse)"), Egal(Mitraillette.rafale_pause_s, 1.f) && Egal(Mitrailleuse.rafale_pause_s, 1.f));
			TestTrue(TEXT("Calibres : pistolet et mitraillette LEGER (un seul stock), mitrailleuse LOURD"), Pistolet.calibre == TEXT("LEGER") && Mitraillette.calibre == TEXT("LEGER") && Mitrailleuse.calibre == TEXT("LOURD"));
		}
	}

	// ---- Munitions ----
	{
		FHotPointLigneMunitions Leger, Lourd;
		if (TestTrue(TEXT("Les 2 calibres existent"), TrouverMunitions(TEXT("LEGER"), Leger) && TrouverMunitions(TEXT("LOURD"), Lourd)))
		{
			TestTrue(TEXT("Calibre léger : 36 au départ, 36 à la réapparition, plafond 90"), Leger.depart == 36 && Leger.reapparition == 36 && Leger.plafond == 90);
			TestEqual(TEXT("Calibre lourd : plafond 200"), Lourd.plafond, 200);
		}
	}

	// ---- Butin (GAME_DESIGN §6 : boîtes de munitions ; armes par lieu) ----
	{
		auto Cherche = [](FName Lieu, FName Objet, FHotPointLigneButin& Sortie)
		{
			for (const FHotPointLigneButin& L : ButinDuLieu(Lieu))
			{
				if (L.objet == Objet)
				{
					Sortie = L;
					return true;
				}
			}
			return false;
		};
		FHotPointLigneButin L;
		TestTrue(TEXT("Boîte de munitions de la maison : +12 léger"), Cherche(TEXT("MAISON"), TEXT("LEGER"), L) && L.quantite_min == 12 && L.quantite_max == 12);
		TestTrue(TEXT("Boîte de munitions de la supérette : +12 léger"), Cherche(TEXT("SUPERETTE"), TEXT("LEGER"), L) && L.quantite_min == 12 && L.quantite_max == 12);
		TestTrue(TEXT("Boîte de l'armurerie : +36 léger"), Cherche(TEXT("ARMURERIE"), TEXT("LEGER"), L) && L.quantite_min == 36 && L.quantite_max == 36);
		TestTrue(TEXT("Boîte de l'armurerie : +50 lourd"), Cherche(TEXT("ARMURERIE"), TEXT("LOURD"), L) && L.quantite_min == 50 && L.quantite_max == 50);
		TestTrue(TEXT("Le couteau se trouve partout (3 lieux)"), Cherche(TEXT("MAISON"), TEXT("COUTEAU"), L) && Cherche(TEXT("SUPERETTE"), TEXT("COUTEAU"), L) && Cherche(TEXT("ARMURERIE"), TEXT("COUTEAU"), L));
		TestTrue(TEXT("Le pistolet : maisons seulement (pas dans la supérette ni l'armurerie)"), Cherche(TEXT("MAISON"), TEXT("PISTOLET"), L) && !Cherche(TEXT("SUPERETTE"), TEXT("PISTOLET"), L) && !Cherche(TEXT("ARMURERIE"), TEXT("PISTOLET"), L));
		FHotPointLigneButin Sup, Arm;
		TestTrue(TEXT("La mitraillette : supérette et armurerie, assez rare (moins de 40 %)"), Cherche(TEXT("SUPERETTE"), TEXT("MITRAILLETTE"), Sup) && Cherche(TEXT("ARMURERIE"), TEXT("MITRAILLETTE"), Arm) && Sup.chance_pct < 40.f && Arm.chance_pct < 40.f && !Cherche(TEXT("MAISON"), TEXT("MITRAILLETTE"), L));
		TestTrue(TEXT("La mitrailleuse : armurerie seulement, très rare (15 % ou moins)"), Cherche(TEXT("ARMURERIE"), TEXT("MITRAILLEUSE"), L) && L.chance_pct <= 15.f && !Cherche(TEXT("SUPERETTE"), TEXT("MITRAILLEUSE"), L) && !Cherche(TEXT("MAISON"), TEXT("MITRAILLEUSE"), L));
	}

	// ---- Chaleur (GAME_DESIGN §5) ----
	{
		const TArray<FHotPointLignePalierChaleur> Paliers = HotPointTablesJeu::Paliers();
		if (TestEqual(TEXT("4 paliers de chaleur"), Paliers.Num(), 4))
		{
			const int32 Min[4] = { 1, 26, 51, 76 };
			const int32 Max[4] = { 25, 50, 75, 100 };
			const float Rayon[3] = { 300.f, 150.f, 50.f };
			const float Periode[4] = { 60.f, 30.f, 10.f, 5.f };
			for (int32 I = 0; I < 4; ++I)
			{
				TestTrue(FString::Printf(TEXT("Palier %d : de %d à %d, toutes les %.0f s"), I + 1, Min[I], Max[I], Periode[I]), Paliers[I].palier == I + 1 && Paliers[I].chaleur_min == Min[I] && Paliers[I].chaleur_max == Max[I] && Egal(Paliers[I].zone_periode_s, Periode[I]));
			}
			TestTrue(TEXT("Zones de recherche : 300, 150 et 50 m aux paliers 1 à 3"), Egal(Paliers[0].zone_rayon_m, Rayon[0]) && Egal(Paliers[1].zone_rayon_m, Rayon[1]) && Egal(Paliers[2].zone_rayon_m, Rayon[2]));
			TestTrue(TEXT("Palier 4 : position presque exacte (rayon de 15 m ou moins)"), Paliers[3].zone_rayon_m > 0.f && Paliers[3].zone_rayon_m <= 15.f);
		}

		FHotPointLigneActeChaleur Acte;
		TestTrue(TEXT("Couteau : +1 par coup touché"), TrouverActeChaleur(TEXT("COUP_COUTEAU"), Acte) && Egal(Acte.points, 1.f));
		TestTrue(TEXT("Pistolet : +2 par tir"), TrouverActeChaleur(TEXT("TIR_PISTOLET"), Acte) && Egal(Acte.points, 2.f));
		TestTrue(TEXT("Mitraillette : +4 par rafale"), TrouverActeChaleur(TEXT("RAFALE_MITRAILLETTE"), Acte) && Egal(Acte.points, 4.f));
		TestTrue(TEXT("Mitrailleuse : +10 par rafale"), TrouverActeChaleur(TEXT("RAFALE_MITRAILLEUSE"), Acte) && Egal(Acte.points, 10.f));
		TestTrue(TEXT("Cambriolage, taille du butin et vol de voiture ont des points"), TrouverActeChaleur(TEXT("CAMBRIOLAGE"), Acte) && Acte.points > 0.f && TrouverActeChaleur(TEXT("BUTIN_PAR_100_PIECES"), Acte) && Acte.points > 0.f && TrouverActeChaleur(TEXT("VOL_VOITURE"), Acte) && Acte.points > 0.f);
	}

	// ---- « Se faire oublier » (GAME_DESIGN §5) ----
	{
		FHotPointLigneOubli Oubli;
		if (TestTrue(TEXT("La ligne OUBLI existe"), TrouverOubli(Oubli)))
		{
			TestTrue(TEXT("Oubli : 60 s par palier, ×2 en planque, ×0,5 avec du butin"), Egal(Oubli.duree_palier_s, 60.f) && Egal(Oubli.multiplicateur_planque, 2.f) && Egal(Oubli.multiplicateur_butin, 0.5f));
			TestTrue(TEXT("Oubli : +1/3 de barre en changeant de voiture ou de tenue"), Egal(Oubli.bonus_voiture, 1.f / 3.f, 1e-3f) && Egal(Oubli.bonus_tenue, 1.f / 3.f, 1e-3f));
			TestTrue(TEXT("Oubli : vu plus de 3 s = retour à zéro ; palier 4 : planque seulement"), Egal(Oubli.vu_remise_a_zero_s, 3.f) && Oubli.palier_planque_seulement == 4);
		}
	}

	// ---- Véhicules et joueur (déjà là ou ajoutés par T03) ----
	{
		for (const TCHAR* Nom : { TEXT("POLICE"), TEXT("CIVILE_SPORT"), TEXT("CIVILE_LOURDE") })
		{
			FHotPointLigneVehicule Voiture;
			TestTrue(FString::Printf(TEXT("%s : points de vie (vie_max) dans Vehicules.csv"), Nom), HotPointTableVehicules::TrouverLigne(Nom, Voiture) && Voiture.vie_max > 0.f);
		}
		FHotPointLigneJoueur Joueur;
		if (TestTrue(TEXT("La ligne JOUEUR existe"), HotPointTableJoueur::Trouver(Joueur)))
		{
			TestTrue(TEXT("Santé 100 ; −10 en sautant d'une voiture (au-dessus de 20 km/h) ; vol de voiture 2 s"), Egal(Joueur.sante_max, 100.f) && Egal(Joueur.sante_perdue_saut, 10.f) && Egal(Joueur.vitesse_sortie_normale_kmh, 20.f) && Egal(Joueur.duree_vol_voiture_s, 2.f));
		}
	}
	return true;
}

// ============================================================================================================
// 2. Les tables livrées (celles du jeu livré) sont identiques aux CSV
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT03LivreesTest, "HotPoint.T03.Livrees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT03LivreesTest::RunTest(const FString& Parameters)
{
	for (const HotPointTablesJeu::FDescription& Description : HotPointTablesJeu::Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		const FString Nom = Description.Nom;
		const UDataTable* Source = Csv.Charger();
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, Csv.CheminTable());
		if (!TestNotNull(FString::Printf(TEXT("%s : la table livrée existe (%s ; lancer Atelier.CreerTablesJeu)"), *Nom, Csv.CheminTable()), Livree) || !TestNotNull(FString::Printf(TEXT("%s : le CSV se lit"), *Nom), Source))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s : même structure"), *Nom), Livree->GetRowStruct(), Source->GetRowStruct());
		TestEqual(FString::Printf(TEXT("%s : même nombre de lignes"), *Nom), Livree->GetRowNames().Num(), Source->GetRowNames().Num());
		int32 Differentes = 0;
		for (const FName RowName : Source->GetRowNames())
		{
			const uint8* A = Source->FindRowUnchecked(RowName);
			const uint8* B = Livree->FindRowUnchecked(RowName);
			if (!B || !Source->GetRowStruct()->CompareScriptStruct(A, B, PPF_None))
			{
				++Differentes;
				AddError(FString::Printf(TEXT("%s : la ligne %s de la table livrée diffère du CSV (lancer Atelier.CreerTablesJeu)"), *Nom, *RowName.ToString()));
			}
		}
		TestEqual(FString::Printf(TEXT("%s : toutes les lignes livrées sont identiques au CSV"), *Nom), Differentes, 0);
	}
	return true;
}

// ============================================================================================================
// 3. Cohérence des tables entre elles et avec les temps du document
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT03CoherenceTest, "HotPoint.T03.Coherence", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT03CoherenceTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTablesJeu;

	// ---- temps pour mettre à terre, 100 de santé. Joueur : GDD maître §9, compté du 1er au dernier tir. IA : GAME_DESIGN §6 ----
	{
		const struct { FName Arme; float Joueur; float Ia; } Cas[] = { { NomPistolet(), 0.6f, 3.f }, { NomMitraillette(), 0.4f, 1.5f }, { NomMitrailleuse(), 0.33f, 1.f } };
		for (const auto& C : Cas)
		{
			FHotPointLigneArme Arme;
			if (TrouverArme(C.Arme, Arme))
			{
				const float Temps = (FMath::CeilToFloat(100.f / Arme.degats) - 1.f) / Arme.cadence_par_s;
				const float TempsIa = FMath::CeilToFloat(100.f / Arme.degats_ia) / Arme.cadence_par_s;
				TestTrue(FString::Printf(TEXT("%s : un joueur abat en %.2f s (GDD maître : %.2f s, ± 15 %%)"), *C.Arme.ToString(), Temps, C.Joueur), FMath::Abs(Temps - C.Joueur) <= C.Joueur * 0.15f);
				TestTrue(FString::Printf(TEXT("%s : une IA abat en %.2f s (GAME_DESIGN : environ %.1f s, ± 15 %%)"), *C.Arme.ToString(), TempsIa, C.Ia), FMath::Abs(TempsIa - C.Ia) <= C.Ia * 0.15f);
			}
			else
			{
				AddError(FString::Printf(TEXT("Arme absente : %s"), *C.Arme.ToString()));
			}
		}
	}

	// ---- paliers de chaleur : sans trou de 1 à 100, zones qui rétrécissent, mises à jour qui s'accélèrent ----
	{
		const TArray<FHotPointLignePalierChaleur> Paliers = HotPointTablesJeu::Paliers();
		bool bSansTrou = Paliers.Num() > 0 && Paliers[0].chaleur_min == 1 && Paliers.Last().chaleur_max == 100;
		bool bOrdre = true;
		for (int32 I = 0; I < Paliers.Num(); ++I)
		{
			bSansTrou &= Paliers[I].chaleur_min <= Paliers[I].chaleur_max;
			if (I > 0)
			{
				bSansTrou &= Paliers[I].chaleur_min == Paliers[I - 1].chaleur_max + 1;
				bOrdre &= Paliers[I].zone_rayon_m < Paliers[I - 1].zone_rayon_m && Paliers[I].zone_periode_s < Paliers[I - 1].zone_periode_s;
			}
		}
		TestTrue(TEXT("Les paliers se suivent sans trou ni recouvrement, de 1 à 100"), bSansTrou);
		TestTrue(TEXT("Plus la chaleur monte, plus la zone est petite et mise à jour souvent"), bOrdre);

		// le palier d'une chaleur de 0 à 100 (la valeur réelle est arrondie vers le haut)
		const struct { float Chaleur; int32 Palier; } Cas[] = { { 0.5f, 1 }, { 1.f, 1 }, { 25.f, 1 }, { 25.01f, 2 }, { 26.f, 2 }, { 50.f, 2 }, { 51.f, 3 }, { 75.f, 3 }, { 76.f, 4 }, { 100.f, 4 }, { 140.f, 4 } };
		for (const auto& C : Cas)
		{
			FHotPointLignePalierChaleur Palier;
			TestTrue(FString::Printf(TEXT("Chaleur %.2f : palier %d"), C.Chaleur, C.Palier), TrouverPalier(C.Chaleur, Palier) && Palier.palier == C.Palier);
		}
		FHotPointLignePalierChaleur Aucun;
		TestFalse(TEXT("Chaleur 0 : pas de palier"), TrouverPalier(0.f, Aucun));
	}

	// ---- armes : chaque acte de chaleur, chaque calibre existe ; la perte de dégâts reste dans la portée ----
	{
		const TArray<FName> Actes = NomsActesChaleur();
		for (const FName NomArme : NomsArmes())
		{
			FHotPointLigneArme Arme;
			TrouverArme(NomArme, Arme);
			const FString Nom = NomArme.ToString();
			TestTrue(FString::Printf(TEXT("%s : son acte de chaleur %s existe dans ChaleurActes.csv"), *Nom, *Arme.acte_chaleur.ToString()), Actes.Contains(Arme.acte_chaleur));
			if (Arme.calibre == TEXT("AUCUN"))
			{
				TestEqual(FString::Printf(TEXT("%s : sans calibre, pas de chargeur"), *Nom), Arme.chargeur, 0);
			}
			else
			{
				FHotPointLigneMunitions Munitions;
				TestTrue(FString::Printf(TEXT("%s : son calibre %s existe dans Munitions.csv"), *Nom, *Arme.calibre.ToString()), TrouverMunitions(Arme.calibre, Munitions));
				TestTrue(FString::Printf(TEXT("%s : un chargeur (%d) et un rechargement"), *Nom, Arme.chargeur), Arme.chargeur > 0 && Arme.rechargement_s > 0.f);
			}
			TestTrue(FString::Printf(TEXT("%s : dégâts, cadence et portée positifs"), *Nom), Arme.degats > 0.f && Arme.cadence_par_s > 0.f && Arme.portee_m > 0.f);
			TestTrue(FString::Printf(TEXT("%s : la baisse de dégâts commence avant la portée maximale et ne dépasse pas 100 %%"), *Nom),
				Arme.degats_baisse_pct >= 0.f && Arme.degats_baisse_pct <= 100.f && (Arme.degats_baisse_pct == 0.f || (Arme.degats_baisse_apres_m > 0.f && Arme.degats_baisse_apres_m < Arme.portee_m)));
		}
	}

	// ---- munitions ----
	for (const FName Calibre : { FName(TEXT("LEGER")), FName(TEXT("LOURD")) })
	{
		FHotPointLigneMunitions Munitions;
		if (TrouverMunitions(Calibre, Munitions))
		{
			TestTrue(FString::Printf(TEXT("%s : le départ et la réapparition ne dépassent pas le plafond"), *Calibre.ToString()), Munitions.depart >= 0 && Munitions.depart <= Munitions.plafond && Munitions.reapparition >= 0 && Munitions.reapparition <= Munitions.plafond);
		}
	}

	// ---- butin : chaque ligne est bien formée et cite quelque chose qui existe ----
	{
		// T06a : les types de lieux sont ceux de Data/TypesLieux.csv ; seuls ceux qui ont des objectifs doivent avoir du butin
		const TArray<FName> Types = HotPointTablesLieux::NomsTypesLieux();
		TArray<FName> Lieux;
		for (const FName Type : Types)
		{
			FHotPointLigneTypeLieu Ligne;
			if (HotPointTablesLieux::TrouverTypeLieu(Type, Ligne) && HotPointTablesLieux::Liste(Ligne.objectifs).Num() > 0)
			{
				Lieux.Add(Type);
			}
		}
		TestTrue(TEXT("Les 3 lieux du prototype ont des objectifs (SUPERETTE, MAISON, ARMURERIE)"), Lieux.Contains(TEXT("SUPERETTE")) && Lieux.Contains(TEXT("MAISON")) && Lieux.Contains(TEXT("ARMURERIE")));
		for (const FHotPointLigneButin& Ligne : TousLesButins())
		{
			const FString Nom = FString::Printf(TEXT("%s/%s"), *Ligne.lieu.ToString(), *Ligne.objet.ToString());
			TestTrue(FString::Printf(TEXT("%s : un type de lieu de TypesLieux.csv"), *Nom), Types.Contains(Ligne.lieu));
			TestTrue(FString::Printf(TEXT("%s : chance entre 0 et 100, quantités dans l'ordre"), *Nom), Ligne.chance_pct >= 0.f && Ligne.chance_pct <= 100.f && Ligne.quantite_min >= 1 && Ligne.quantite_min <= Ligne.quantite_max);
			if (Ligne.categorie == TEXT("PIECES"))
			{
				TestTrue(FString::Printf(TEXT("%s : des pièces"), *Nom), Ligne.objet == TEXT("PIECES"));
			}
			else if (Ligne.categorie == TEXT("MUNITIONS"))
			{
				FHotPointLigneMunitions Munitions;
				TestTrue(FString::Printf(TEXT("%s : un calibre qui existe"), *Nom), TrouverMunitions(Ligne.objet, Munitions));
			}
			else if (Ligne.categorie == TEXT("ARME"))
			{
				FHotPointLigneArme Arme;
				TestTrue(FString::Printf(TEXT("%s : une arme qui existe (1 seule)"), *Nom), TrouverArme(Ligne.objet, Arme) && Ligne.quantite_min == 1 && Ligne.quantite_max == 1);
			}
			else if (Ligne.categorie == TEXT("OBJET"))
			{
				// T06a : un objet du sac (Data/Sac.csv de la session argent-sac : badge, cartouches...)
				TestTrue(FString::Printf(TEXT("%s : un objet nommé"), *Nom), !Ligne.objet.IsNone());
			}
			else
			{
				AddError(FString::Printf(TEXT("%s : catégorie inconnue %s"), *Nom, *Ligne.categorie.ToString()));
			}
		}
		for (const FName Lieu : Lieux)
		{
			bool bPieces = false;
			for (const FHotPointLigneButin& Ligne : ButinDuLieu(Lieu))
			{
				bPieces |= Ligne.categorie == TEXT("PIECES") && FMath::IsNearlyEqual(Ligne.chance_pct, 100.f);
			}
			TestTrue(FString::Printf(TEXT("%s : on y trouve toujours des pièces"), *Lieu.ToString()), bPieces);
		}
	}

	// ---- « Se faire oublier » ----
	{
		FHotPointLigneOubli Oubli;
		if (TrouverOubli(Oubli))
		{
			TestTrue(TEXT("Oubli : la planque accélère, le butin ralentit ; les bonus sont des parts de barre (0 à 1)"),
				Oubli.multiplicateur_planque > 1.f && Oubli.multiplicateur_butin > 0.f && Oubli.multiplicateur_butin < 1.f && Oubli.bonus_voiture > 0.f && Oubli.bonus_voiture <= 1.f && Oubli.bonus_tenue > 0.f && Oubli.bonus_tenue <= 1.f);
			TestTrue(TEXT("Oubli : le palier « planque seulement » existe parmi les paliers"), Oubli.palier_planque_seulement >= 1 && Oubli.palier_planque_seulement <= HotPointTablesJeu::Paliers().Num());
		}
	}
	return true;
}

// ============================================================================================================
// 4. Le canal d'événements de Core
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT03EvenementsTest, "HotPoint.T03.Evenements", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT03EvenementsTest::RunTest(const FString& Parameters)
{
	// seul le serveur (ou le jeu solo) diffuse
	TestTrue(TEXT("Un jeu solo diffuse"), UHotPointEvenements::DiffuseDans(NM_Standalone));
	TestTrue(TEXT("Un serveur dédié diffuse"), UHotPointEvenements::DiffuseDans(NM_DedicatedServer));
	TestTrue(TEXT("Le joueur qui héberge diffuse"), UHotPointEvenements::DiffuseDans(NM_ListenServer));
	TestFalse(TEXT("Un client ne diffuse jamais"), UHotPointEvenements::DiffuseDans(NM_Client));

	// le canal lui-même, hors d'un monde (sans réseau : il diffuse)
	TStrongObjectPtr<UHotPointEvenements> Canal(NewObject<UHotPointEvenements>(GetTransientPackage()));
	AActor* A = NewObject<AActor>(GetTransientPackage());
	AActor* B = NewObject<AActor>(GetTransientPackage());
	if (!TestNotNull(TEXT("Le canal existe"), Canal.Get()) || !TestNotNull(TEXT("Un acteur d'essai"), A) || !TestNotNull(TEXT("Un deuxième acteur d'essai"), B))
	{
		return false;
	}

	struct FRecu
	{
		int32 Nombre = 0;
		AActor* Premier = nullptr;
		AActor* Second = nullptr;
		bool bDrapeau = false;
		float X = 0.f;
		float Y = 0.f;
		FName Nom;
		FHotPointCrime Crime;
	};
	FRecu Crime, Illegal, Chaleur, Statut, ATerre, Releve, Monte, Descendu, Volee, Saisie, Arrestation, Liberation, Trahison;

	Canal->OnCrime.AddLambda([&Crime](const FHotPointCrime& C) { ++Crime.Nombre; Crime.Crime = C; });
	Canal->OnObjetIllegalSorti.AddLambda([&Illegal](AActor* J, FName Objet) { ++Illegal.Nombre; Illegal.Premier = J; Illegal.Nom = Objet; });
	Canal->OnChaleurChangee.AddLambda([&Chaleur](AActor* J, float Ancienne, float Nouvelle) { ++Chaleur.Nombre; Chaleur.Premier = J; Chaleur.X = Ancienne; Chaleur.Y = Nouvelle; });
	Canal->OnStatutRechercheChange.AddLambda([&Statut](AActor* J, bool b) { ++Statut.Nombre; Statut.Premier = J; Statut.bDrapeau = b; });
	Canal->OnMisATerre.AddLambda([&ATerre](AActor* V, AActor* Auteur) { ++ATerre.Nombre; ATerre.Premier = V; ATerre.Second = Auteur; });
	Canal->OnReleve.AddLambda([&Releve](AActor* V, AActor* S) { ++Releve.Nombre; Releve.Premier = V; Releve.Second = S; });
	Canal->OnMonte.AddLambda([&Monte](AActor* J, AActor* V) { ++Monte.Nombre; Monte.Premier = J; Monte.Second = V; });
	Canal->OnDescendu.AddLambda([&Descendu](AActor* J, AActor* V, bool bSaut) { ++Descendu.Nombre; Descendu.Premier = J; Descendu.Second = V; Descendu.bDrapeau = bSaut; });
	Canal->OnVoitureVolee.AddLambda([&Volee](AActor* V, AActor* Voleur) { ++Volee.Nombre; Volee.Premier = V; Volee.Second = Voleur; });
	Canal->OnVoitureSaisie.AddLambda([&Saisie](AActor* V, AActor* C) { ++Saisie.Nombre; Saisie.Premier = V; Saisie.Second = C; });
	Canal->OnArrestation.AddLambda([&Arrestation](AActor* P, AActor* Bandit) { ++Arrestation.Nombre; Arrestation.Premier = P; Arrestation.Second = Bandit; });
	Canal->OnLiberation.AddLambda([&Liberation](AActor* J) { ++Liberation.Nombre; Liberation.Premier = J; });
	Canal->OnTrahison.AddLambda([&Trahison](AActor* T, AActor* V) { ++Trahison.Nombre; Trahison.Premier = T; Trahison.Second = V; });

	// un second abonné au même événement : tous les abonnés reçoivent
	int32 SecondAbonne = 0;
	Canal->OnMonte.AddLambda([&SecondAbonne](AActor*, AActor*) { ++SecondAbonne; });

	FHotPointCrime Description;
	Description.Type = EHotPointTypeCrime::VolVoiture;
	Description.Auteur = A;
	Description.Victime = B;
	Description.Lieu = FVector(100.0, 200.0, 300.0);
	Description.ValeurButin = 450.f;

	Canal->DiffuserCrime(Description);
	Canal->DiffuserObjetIllegalSorti(A, TEXT("PISTOLET"));
	Canal->DiffuserChaleurChangee(A, 10.f, 35.f);
	Canal->DiffuserStatutRechercheChange(A, true);
	Canal->DiffuserMisATerre(A, B);
	Canal->DiffuserReleve(A, B);
	Canal->DiffuserMonte(A, B);
	Canal->DiffuserDescendu(A, B, true);
	Canal->DiffuserVoitureVolee(B, A);
	Canal->DiffuserVoitureSaisie(B, A);
	Canal->DiffuserArrestation(A, B);
	Canal->DiffuserLiberation(A);
	Canal->DiffuserTrahison(A, B);

	TestTrue(TEXT("Crime commis : reçu une fois, avec son type, son auteur, sa victime, son lieu et son butin"),
		Crime.Nombre == 1 && Crime.Crime.Type == EHotPointTypeCrime::VolVoiture && Crime.Crime.Auteur == A && Crime.Crime.Victime == B && Crime.Crime.Lieu.Equals(FVector(100.0, 200.0, 300.0)) && FMath::IsNearlyEqual(Crime.Crime.ValeurButin, 450.f));
	TestTrue(TEXT("Objet illégal sorti : le joueur et l'objet"), Illegal.Nombre == 1 && Illegal.Premier == A && Illegal.Nom == TEXT("PISTOLET"));
	TestTrue(TEXT("Chaleur changée : le joueur, l'ancienne (10) et la nouvelle (35) valeur"), Chaleur.Nombre == 1 && Chaleur.Premier == A && FMath::IsNearlyEqual(Chaleur.X, 10.f) && FMath::IsNearlyEqual(Chaleur.Y, 35.f));
	TestTrue(TEXT("Statut recherché changé : le joueur est recherché"), Statut.Nombre == 1 && Statut.Premier == A && Statut.bDrapeau);
	TestTrue(TEXT("Mis à terre : la victime et l'auteur"), ATerre.Nombre == 1 && ATerre.Premier == A && ATerre.Second == B);
	TestTrue(TEXT("Relevé : la victime et le sauveur"), Releve.Nombre == 1 && Releve.Premier == A && Releve.Second == B);
	TestTrue(TEXT("Monté : le joueur et la voiture, chez les deux abonnés"), Monte.Nombre == 1 && SecondAbonne == 1 && Monte.Premier == A && Monte.Second == B);
	TestTrue(TEXT("Descendu : le joueur, la voiture et « a sauté »"), Descendu.Nombre == 1 && Descendu.Premier == A && Descendu.Second == B && Descendu.bDrapeau);
	TestTrue(TEXT("Voiture volée : la voiture et le voleur"), Volee.Nombre == 1 && Volee.Premier == B && Volee.Second == A);
	TestTrue(TEXT("Voiture saisie : la voiture et son conducteur"), Saisie.Nombre == 1 && Saisie.Premier == B && Saisie.Second == A);
	TestTrue(TEXT("Arrestation : le policier et le bandit"), Arrestation.Nombre == 1 && Arrestation.Premier == A && Arrestation.Second == B);
	TestTrue(TEXT("Libération : le joueur"), Liberation.Nombre == 1 && Liberation.Premier == A);
	TestTrue(TEXT("Trahison : le traître et sa victime"), Trahison.Nombre == 1 && Trahison.Premier == A && Trahison.Second == B);

	// un abonné qui se désabonne ne reçoit plus rien
	Canal->OnLiberation.Clear();
	Canal->DiffuserLiberation(B);
	TestEqual(TEXT("Après désabonnement, plus de réception"), Liberation.Nombre, 1);

	// sans monde : Get ne plante pas et renvoie nul
	TestNull(TEXT("Pas de monde, pas de canal"), UHotPointEvenements::Get(nullptr));
	return true;
}

#endif
