// Tests automatiques de la tâche T06a : lieux, points de fouille, butin (fiche TASKS/T06a-lieux-fouille-butin.md).
//   HotPoint.T06a.Tables : Lieux.csv, TypesLieux.csv, Fouille.csv et Butin.csv sont cohérents entre eux et portent les chiffres
//                          de l'étude (TASKS/JEU-fouille.md §4, R1 à R23). Les tables livrées sont vérifiées par HotPoint.T03.Livrees.
// Les CIBLES de ces tests sont les chiffres de la fiche et de GAME_DESIGN.md (écrits ici, en dur, exprès : c'est le document qu'on vérifie).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTablesLieux.h"
#include "Data/HotPointLieuxGeometrie.h"

namespace HotPointT06a
{
	static bool EgalT06a(float A, float B)
	{
		return FMath::IsNearlyEqual(A, B, 1e-3f);
	}

	/** Somme des fourchettes de pièces d'un type de lieu : chaque point tire les lignes de son type (MAISON : 2 réserves) */
	static void SommePiecesT06a(FName TypeLieu, int32& MinOut, int32& MaxOut)
	{
		MinOut = 0;
		MaxOut = 0;
		FHotPointLigneTypeLieu Type;
		if (!HotPointTablesLieux::TrouverTypeLieu(TypeLieu, Type))
		{
			return;
		}
		for (const FName Objectif : HotPointTablesLieux::Liste(Type.objectifs))
		{
			for (const FHotPointLigneButin& Ligne : HotPointTablesLieux::ButinDeLObjectif(TypeLieu, Objectif))
			{
				if (Ligne.categorie == TEXT("PIECES") && FMath::IsNearlyEqual(Ligne.chance_pct, 100.f) && Ligne.quand != TEXT("FERME"))
				{
					MinOut += Ligne.quantite_min;
					MaxOut += Ligne.quantite_max;
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT06aTablesTest, "HotPoint.T06a.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointT06aTablesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointT06a;
	using namespace HotPointTablesLieux;

	const TArray<FName> Types = NomsTypesLieux();

	// ---- Types de lieux : durées, recharges, hauteurs (R1, R2, R8, R12) ----
	{
		struct FAttendu { const TCHAR* Type; const TCHAR* Objectifs; float Hauteur; float Forcer; float Crocheter; float Recharge; };
		const FAttendu Attendus[] = {
			{ TEXT("SUPERETTE"), TEXT("CAISSE;COFFRE;RESERVE"), 4.6f, 2.f, 6.f, 600.f },
			{ TEXT("MAISON"), TEXT("COFFRE;RESERVE;RESERVE"), 6.f, 2.f, 6.f, 600.f },
			{ TEXT("ARMURERIE"), TEXT("CAISSE;COFFRE;RESERVE;RATELIER"), 4.6f, 2.f, 8.f, 600.f },
			{ TEXT("BIJOUTERIE"), TEXT("CAISSE;VITRINE;VITRINE;VITRINE;VITRINE;COFFRE"), 4.6f, 3.f, 10.f, 600.f },   // 13/11 : la bijouterie de S13
			{ TEXT("ENTREPOT"), TEXT(""), 11.f, 2.f, 8.f, 600.f },
			{ TEXT("BANQUE"), TEXT(""), 16.f, 3.f, 12.f, 900.f },
			{ TEXT("CATHEDRALE"), TEXT(""), 62.f, 4.f, 14.f, 3600.f },   // TG1F : ses objectifs sont sur sa ligne de Lieux.csv ; une fois par partie
			{ TEXT("BANQUE_INTERNATIONALE"), TEXT(""), 25.f, 4.f, 15.f, 1200.f },   // 13/11 : la ville basse, 6 niveaux au plus (consigne §18)
		};
		for (const FAttendu& A : Attendus)
		{
			FHotPointLigneTypeLieu Type;
			if (TestTrue(FString::Printf(TEXT("Type %s : présent"), A.Type), TrouverTypeLieu(A.Type, Type)))
			{
				TestTrue(FString::Printf(TEXT("Type %s : objectifs « %s », murs %.1f m, forcer %.0f s, crocheter %.0f s, recharge %.0f s"), A.Type, A.Objectifs, A.Hauteur, A.Forcer, A.Crocheter, A.Recharge),
					Liste(Type.objectifs) == Liste(A.Objectifs) && EgalT06a(Type.hauteur_m, A.Hauteur) && EgalT06a(Type.fouille_rapide_s, A.Forcer) && EgalT06a(Type.fouille_discrete_s, A.Crocheter) && EgalT06a(Type.restock_s, A.Recharge));
			}
		}
		for (const TCHAR* SansFouille : { TEXT("COMMISSARIAT"), TEXT("BOUTIQUE"), TEXT("PLANQUE"), TEXT("EXTRACTION") })
		{
			FHotPointLigneTypeLieu Type;
			TestTrue(FString::Printf(TEXT("Type %s : présent, sans objectif ni recharge"), SansFouille), TrouverTypeLieu(SansFouille, Type) && Liste(Type.objectifs).Num() == 0 && EgalT06a(Type.restock_s, 0.f) && Type.hauteur_m > 0.f);
		}
		FHotPointLigneTypeLieu Superette, Armurerie;
		TestTrue(TEXT("Braquage du gérant (E19) : la caisse, jamais le coffre (supérette, armurerie)"),
			TrouverTypeLieu(TEXT("SUPERETTE"), Superette) && Liste(Superette.braquage_ouvre) == TArray<FName>{ TEXT("CAISSE") }
			&& TrouverTypeLieu(TEXT("ARMURERIE"), Armurerie) && Liste(Armurerie.braquage_ouvre) == TArray<FName>{ TEXT("CAISSE") });
		for (const FName Nom : Types)
		{
			FHotPointLigneTypeLieu Type;
			TrouverTypeLieu(Nom, Type);
			const TArray<FName> ListeObjectifsT06a = Liste(Type.objectifs);
			for (const FName Ouvre : Liste(Type.braquage_ouvre))
			{
				TestTrue(FString::Printf(TEXT("Type %s : le gérant ne remet jamais un coffre (%s)"), *Nom.ToString(), *Ouvre.ToString()), !Ouvre.ToString().StartsWith(TEXT("COFFRE")));
			}
			TestTrue(FString::Printf(TEXT("Type %s : durées et hauteur positives ou nulles, niveau entre 0 et 99"), *Nom.ToString()),
				Type.hauteur_m > 0.f && Type.fouille_rapide_s >= 0.f && Type.fouille_discrete_s >= 0.f && Type.restock_s >= 0.f && Type.niveau_requis >= 0 && Type.niveau_requis < 100);
			if (ListeObjectifsT06a.Num() > 0)
			{
				TestTrue(FString::Printf(TEXT("Type %s : on y force et on y recharge"), *Nom.ToString()), Type.fouille_rapide_s > 0.f && Type.restock_s > 0.f);
			}
		}
	}

	// ---- Butin : chaque point de chaque type a son butin, toujours de l'argent sauf au râtelier (E2, R5, R19, R21) ----
	{
		for (const FName Nom : Types)
		{
			FHotPointLigneTypeLieu Type;
			TrouverTypeLieu(Nom, Type);
			for (const FName Objectif : Liste(Type.objectifs))
			{
				const TArray<FHotPointLigneButin> Lignes = ButinDeLObjectif(Nom, Objectif);
				TestTrue(FString::Printf(TEXT("%s/%s : au moins une ligne de butin"), *Nom.ToString(), *Objectif.ToString()), Lignes.Num() > 0);
				// 04.5 (Codex, 27/12) : la nuit, la recette de la supérette est au coffre : sa caisse ne paie qu'aux heures d'ouverture
				const bool bRecetteDeJour = Nom == TEXT("SUPERETTE") && Objectif == TEXT("CAISSE")
					&& ButinDeLObjectif(Nom, TEXT("COFFRE")).ContainsByPredicate([](const FHotPointLigneButin& L) { return L.categorie == TEXT("PIECES") && FMath::IsNearlyEqual(L.chance_pct, 100.f) && L.quand == TEXT("FERME"); });
				const bool bPieces = Lignes.ContainsByPredicate([bRecetteDeJour](const FHotPointLigneButin& L) { return L.categorie == TEXT("PIECES") && FMath::IsNearlyEqual(L.chance_pct, 100.f) && (L.quand.IsNone() || (bRecetteDeJour && L.quand == TEXT("OUVERT"))); });
				// lot 2b (S13, 11/11) : à la pharmacie, de l'argent à la caisse seulement et seulement ouverte (E23) : rayon et réserve sont des soins ; le stock du tabac n'est que de la marchandise (cartouches), comme le râtelier
				// bijouterie (13/11) : vitrines et coffre paient en bijoux, montres et lingots (objets de valeur), seule la caisse a de l'argent
				if (Objectif != TEXT("RATELIER") && Objectif != TEXT("STOCK") && Nom != TEXT("PHARMACIE") && !(Nom == TEXT("BIJOUTERIE") && Objectif != TEXT("CAISSE")))
				{
					TestTrue(FString::Printf(TEXT("%s/%s : toujours de l'argent (une ligne de pièces à 100 %%)"), *Nom.ToString(), *Objectif.ToString()), bPieces);
				}
			}
		}
		for (const FHotPointLigneButin& Ligne : HotPointTablesJeu::TousLesButins())
		{
			const FString Nom = FString::Printf(TEXT("%s/%s/%s"), *Ligne.lieu.ToString(), *Ligne.objectif.ToString(), *Ligne.objet.ToString());
			FHotPointLigneTypeLieu Type;
			const bool bType = TrouverTypeLieu(Ligne.lieu, Type);
			bool bObjectifConnu = bType && Liste(Type.objectifs).Contains(Ligne.objectif);
			for (const FName NomLieu : NomsLieux())
			{
				FHotPointLigneLieu Lieu;
				if (TrouverLieu(NomLieu, Lieu) && Lieu.type == Ligne.lieu && Objectifs(Lieu).Contains(Ligne.objectif))
				{
					bObjectifConnu = true;
				}
			}
			TestTrue(FString::Printf(TEXT("%s : un objectif de ce type de lieu (ou d'un de ses lieux)"), *Nom), bObjectifConnu);
			TestTrue(FString::Printf(TEXT("%s : quand vaut vide, OUVERT ou FERME"), *Nom), Ligne.quand.IsNone() || Ligne.quand == TEXT("OUVERT") || Ligne.quand == TEXT("FERME"));
		}

		int32 Min = 0, Max = 0;
		SommePiecesT06a(TEXT("SUPERETTE"), Min, Max);
		TestTrue(FString::Printf(TEXT("Supérette : 100 à 300 pièces en tout (trouvé %d à %d ; JEU-COMPLET §3, R5)"), Min, Max), Min == 100 && Max == 300);
		SommePiecesT06a(TEXT("MAISON"), Min, Max);
		TestTrue(FString::Printf(TEXT("Maison : 150 à 300 pièces en tout, 2 réserves (trouvé %d à %d)"), Min, Max), Min == 150 && Max == 300);
		SommePiecesT06a(TEXT("ARMURERIE"), Min, Max);
		TestTrue(FString::Printf(TEXT("Armurerie : 500 à 800 pièces en tout (trouvé %d à %d)"), Min, Max), Min == 500 && Max == 800);

		// le groupe de l'armurerie : lourdes à 40 %, sinon légères (100 % dans le groupe, après les lourdes)
		const TArray<FHotPointLigneButin> Reserve = ButinDeLObjectif(TEXT("ARMURERIE"), TEXT("RESERVE"));
		const int32 Lourd = Reserve.IndexOfByPredicate([](const FHotPointLigneButin& L) { return L.objet == TEXT("LOURD"); });
		const int32 Leger = Reserve.IndexOfByPredicate([](const FHotPointLigneButin& L) { return L.objet == TEXT("LEGER"); });
		TestTrue(TEXT("Armurerie, réserve : +50 lourd à 40 %, sinon +36 léger (même groupe MUNITIONS, lourd d'abord)"),
			Lourd != INDEX_NONE && Leger != INDEX_NONE && Lourd < Leger && Reserve[Lourd].groupe == TEXT("MUNITIONS") && Reserve[Leger].groupe == TEXT("MUNITIONS")
			&& EgalT06a(Reserve[Lourd].chance_pct, 40.f) && EgalT06a(Reserve[Leger].chance_pct, 100.f) && Reserve[Lourd].quantite_min == 50 && Reserve[Leger].quantite_min == 36);
		const TArray<FHotPointLigneButin> Ratelier = ButinDeLObjectif(TEXT("ARMURERIE"), TEXT("RATELIER"));
		float ChanceVide = 1.f;
		for (const FHotPointLigneButin& L : Ratelier)
		{
			ChanceVide *= 1.f - L.chance_pct / 100.f;
		}
		TestTrue(FString::Printf(TEXT("Armurerie, râtelier : vide 42 %% des fois (R21 ; trouvé %.0f %%)"), ChanceVide * 100.f), FMath::IsNearlyEqual(ChanceVide, 0.42f, 0.005f));
	}

	// ---- Lieux du quartier gris (R15, E1) ----
	{
		int32 Commerces = 0, Planques = 0, Extractions = 0;
		for (const FName Nom : NomsLieux())
		{
			FHotPointLigneLieu Lieu;
			if (!TestTrue(FString::Printf(TEXT("Lieu %s : se lit"), *Nom.ToString()), TrouverLieu(Nom, Lieu)))
			{
				continue;
			}
			const FString N = Nom.ToString();
			FHotPointLigneTypeLieu Type;
			TestTrue(FString::Printf(TEXT("%s : son type existe (%s)"), *N, *Lieu.type.ToString()), TrouverTypeLieu(Lieu.type, Type));
			TestTrue(FString::Printf(TEXT("%s : une carte et un nom affiché"), *N), !Lieu.carte.IsNone() && !Lieu.nom_affiche.IsEmpty());
			// lot 2b (S13, 11/11) : une ligne de la ville neuve sans taille prend la sienne dans Data/VilleNeuve/Lieux_VilleNeuve.csv
			float Longueur = Lieu.longueur_m, Largeur = Lieu.largeur_m;
			if ((Longueur <= 0.f || Largeur <= 0.f) && Lieu.carte == TEXT("L_VilleNeuve"))
			{
				HotPointLieuxGeometrie::FHotPointLieuPose Pose;
				FString Raison;
				if (HotPointLieuxGeometrie::PoserLigne(Nom, Lieu, Pose, Raison))
				{
					Longueur = Pose.TailleCm.X / 100.f;
					Largeur = Pose.TailleCm.Y / 100.f;
				}
			}
			TestTrue(FString::Printf(TEXT("%s : une taille au sol et une hauteur"), *N), Longueur > 0.f && Largeur > 0.f && Hauteur(Lieu) > 0.f);
			TestTrue(FString::Printf(TEXT("%s : caméras, gardes et vigiles positifs ou nuls ; alarme 0 ou 1"), *N), Lieu.cameras >= 0 && Lieu.gardes >= 0 && Lieu.vigiles >= 0 && (Lieu.alarme == 0 || Lieu.alarme == 1) && (Lieu.alarme_bouton_muette == 0 || Lieu.alarme_bouton_muette == 1));
			for (const FName Objectif : Objectifs(Lieu))
			{
				TestTrue(FString::Printf(TEXT("%s : l'objectif %s a du butin"), *N, *Objectif.ToString()), ButinDeLObjectif(Lieu.type, Objectif).Num() > 0);
			}
			float De = 0.f, A = 0.f;
			if (Horaires(Lieu, De, A))
			{
				TestTrue(FString::Printf(TEXT("%s : heures d'ouverture entre 0 et 24"), *N), De >= 0.f && De <= 24.f && A >= 0.f && A <= 24.f);
			}
			if (Lieu.carte == TEXT("L_Quartier_Proto"))
			{
				Commerces += (Lieu.type == TEXT("SUPERETTE") || Lieu.type == TEXT("MAISON") || Lieu.type == TEXT("ARMURERIE")) ? 1 : 0;
				Planques += Lieu.type == TEXT("PLANQUE") ? 1 : 0;
				Extractions += Lieu.type == TEXT("EXTRACTION") ? 1 : 0;
			}
		}
		TestTrue(FString::Printf(TEXT("Quartier gris : 3 lieux, 2 planques, 1 point d'extraction (trouvé %d, %d, %d ; R15)"), Commerces, Planques, Extractions), Commerces == 3 && Planques == 2 && Extractions == 1);

		FHotPointLigneLieu Maison;
		TestTrue(TEXT("Maison grise du quartier : un seul niveau, murs de 3,0 m (R12)"), TrouverLieu(TEXT("MAISON_QUARTIER"), Maison) && EgalT06a(Hauteur(Maison), 3.f));
		FHotPointLigneLieu Superette;
		TestTrue(TEXT("Supérette du quartier : hauteur, durées et recharge de son type (cases vides)"), TrouverLieu(TEXT("SUPERETTE_QUARTIER"), Superette)
			&& EgalT06a(Hauteur(Superette), 4.6f) && EgalT06a(DureeForcer(Superette), 2.f) && EgalT06a(DureeCrocheter(Superette), 6.f) && EgalT06a(Recharge(Superette), 600.f)
			&& Objectifs(Superette) == Liste(TEXT("CAISSE;COFFRE;RESERVE")) && Superette.alarme == 1);
	}

	// ---- Réglages de la fouille (R7, R10, R11, R14, R20, E19, Q7) ----
	{
		FHotPointLigneFouille R;
		if (TestTrue(TEXT("La ligne REGLAGES existe"), TrouverReglages(R)))
		{
			TestTrue(TEXT("Alarme : 180 s, entendue à 100 m (R7)"), EgalT06a(R.alarme_duree_s, 180.f) && EgalT06a(R.alarme_portee_m, 100.f));
			TestTrue(TEXT("Barre vue à 20 m (R10, Q2 = A)"), EgalT06a(R.barre_vue_m, 20.f));
			TestTrue(TEXT("Objectif gris 0,9 × 0,6 × 1,0 m, à 1,5 m l'un de l'autre (R11)"), EgalT06a(R.objectif_longueur_m, 0.9f) && EgalT06a(R.objectif_largeur_m, 0.6f) && EgalT06a(R.objectif_hauteur_m, 1.f) && EgalT06a(R.objectif_ecart_m, 1.5f));
			TestTrue(TEXT("Contrôle des positions toutes les 0,5 s (R14)"), EgalT06a(R.test_positions_s, 0.5f));
			TestTrue(TEXT("Pied-de-biche : forcer 25 % plus vite (R20)"), EgalT06a(R.pied_de_biche_bonus_pct, 25.f));
			TestTrue(TEXT("Braquage : la fin d'un braquage réussi fait remettre la caisse (E19) ; même butin (Q7 = A)"), Liste(R.actes_remise).Contains(TEXT("BRAQUAGE_GERANT_REUSSI")) && EgalT06a(R.braquage_bonus_pct, 0.f));
			TestTrue(TEXT("Lieux gris (lot 2, E1) : ouverture de 3 m, murs de 20 cm, sol de 10 cm"), EgalT06a(R.ouverture_m, 3.f) && EgalT06a(R.mur_epaisseur_m, 0.2f) && EgalT06a(R.sol_epaisseur_m, 0.1f));
			TestTrue(TEXT("Mesures (E15) : policiers comptés à 50 m (étiquette rouge, GAME_DESIGN §8)"), EgalT06a(R.mesure_police_m, 50.f));
		}
	}
	return true;
}

#endif
