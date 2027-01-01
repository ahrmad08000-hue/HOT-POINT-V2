// Essais sans monde de la sous-session S13 (commerces, distributeurs, banque ; fiches TASKS/T06c-commerces.md, T06d-distributeurs.md,
// TB1-banque.md), et l'atelier de ses tables livrées.
//   HotPoint.S13.Tables   : les 9 tables se lisent sans erreur ; chaque type de commerce de la ville neuve a sa ligne et son plan ;
//                           chaque maillage, modèle et geste cité se charge ; chaque porteur de distributeur a un modèle ; la banque
//                           a sa ligne ; les lignes de la fouille ajoutées (types, butin, repères) sont là
//   HotPoint.S13.Regles   : l'horloge commune (plages qui passent minuit, jour et nuit) ; les chances de riposte (10 000 tirages à
//                           graine fixe : ± 1 point ; faute = sûre ; 0 reste 0 ; méfiance + 25) ; la sonnerie calculée (niveau, coups)
//   Atelier.CreerTablesS13 : fabrique les tables livrées /Game/Commerces/Donnees/DT_* d'après les CSV (Unreal sans écran)

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetToolsModule.h"
#include "Factories/DataTableFactory.h"
#include "Engine/DataTable.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Math/RandomStream.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HotPoint.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTablesLieux.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointSonnerie.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

namespace HotPointS13Essais
{
	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("S13 %s"), *Texte);
	}

	/** Les lignes d'un CSV du projet (en-tête puis lignes), découpées aux virgules hors guillemets */
	TArray<TArray<FString>> LireCsv(const FString& Relatif)
	{
		TArray<TArray<FString>> Lignes;
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / Relatif)))
		{
			return Lignes;
		}
		TArray<FString> Brutes;
		Texte.ParseIntoArrayLines(Brutes);
		for (const FString& Brute : Brutes)
		{
			TArray<FString> Cases;
			FString Case;
			bool bGuillemets = false;
			for (const TCHAR C : Brute)
			{
				if (C == TEXT('"'))
				{
					bGuillemets = !bGuillemets;
				}
				else if (C == TEXT(',') && !bGuillemets)
				{
					Cases.Add(Case);
					Case.Reset();
				}
				else
				{
					Case.AppendChar(C);
				}
			}
			Cases.Add(Case);
			Lignes.Add(Cases);
		}
		return Lignes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13TablesTest, "HotPoint.S13.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13TablesTest::RunTest(const FString& Parametres)
{
	// 1) chaque table se lit (le CSV dans l'éditeur ; une erreur d'import s'écrit au journal et fait échouer l'essai)
	for (const HotPointVilleTables::FTableLivree& T : HotPointVilleTables::TablesLivrees())
	{
		FHotPointTableCsv Table(T.Asset, T.Csv, T.Structure);
		const UDataTable* Donnees = Table.Charger();
		TestTrue(FString::Printf(TEXT("%s se lit et n'est pas vide"), T.Csv), Donnees && Donnees->GetRowMap().Num() > 0);
	}

	// 2) chaque type de commerce posé en ville neuve a sa ligne de comportement et son plan d'intérieur
	TSet<FName> TypesVille;
	for (const TArray<FString>& L : HotPointS13Essais::LireCsv(TEXT("Data/Lieux.csv")))
	{
		// T01 (18/12) : les points d'extraction sont des lieux de la ville neuve, pas des commerces (ni comportement ni intérieur)
		if (L.Num() > 2 && L[2] == TEXT("L_VilleNeuve") && L[1] != TEXT("EXTRACTION"))
		{
			TypesVille.Add(FName(*L[1]));
		}
	}
	TestTrue(TEXT("Lieux.csv liste les commerces et la banque de la ville neuve"), TypesVille.Num() >= 8);
	int32 Maillages = 0;
	int32 Absents = 0;
	for (const FName& Type : TypesVille)
	{
		FHotPointLigneTypeLieu TypeLieu;
		TestTrue(FString::Printf(TEXT("%s : type connu de la fouille (TypesLieux.csv)"), *Type.ToString()), HotPointTablesLieux::TrouverTypeLieu(Type, TypeLieu));
		if (Type == TEXT("CATHEDRALE"))
		{
			continue; // un grand coup tenu par la base de la banque, sans commerçant : HotPoint.TG1F.Donnees
		}
		if (Type == TEXT("BANQUE"))
		{
			FHotPointLigneBanque Banque;
			TestTrue(TEXT("BANQUE_1 a sa ligne dans Banque.csv"), HotPointVilleTables::TrouverBanque(TEXT("BANQUE_1"), Banque));
			FHotPointLigneLieu Banque1;
			TestTrue(TEXT("BANQUE_1 : 2 caisses et 6 coffres sur sa ligne de Lieux.csv (TB1 B5, B14 ; le type BANQUE reste vide : T06a)"),
				HotPointTablesLieux::TrouverLieu(TEXT("BANQUE_1"), Banque1) && HotPointTablesLieux::Objectifs(Banque1).Num() == 8 && HotPointTablesLieux::Liste(TypeLieu.objectifs).Num() == 0);
			continue;
		}
		FHotPointLigneCommerce Commerce;
		TestTrue(FString::Printf(TEXT("%s a sa ligne dans Commerces.csv"), *Type.ToString()), HotPointVilleTables::TrouverCommerce(Type, Commerce));
		const TArray<FHotPointLigneMobilier> Plan = HotPointVilleTables::MobilierDe(Type, NAME_None, false);
		TestTrue(FString::Printf(TEXT("%s a un plan d'intérieur (mobilier et places)"), *Type.ToString()), Plan.Num() >= 8);
		// les modèles d'employés existent
		for (const FString& Modele : HotPointVilleTables::Liste(Commerce.modeles))
		{
			TestNotNull(FString::Printf(TEXT("%s : modèle %s"), *Type.ToString(), *Modele), HotPointVille::MaillageSquelette(Modele));
		}
	}
	// 3) chaque maillage des plans se charge (commerces et banque)
	for (const bool bBanque : { false, true })
	{
		const TArray<FHotPointLigneMobilier> Lignes = bBanque ? HotPointVilleTables::MobilierDe(TEXT("BANQUE"), NAME_None, true) : TArray<FHotPointLigneMobilier>();
		TArray<FHotPointLigneMobilier> Tous = Lignes;
		if (!bBanque)
		{
			for (const FName& Type : TypesVille)
			{
				Tous.Append(HotPointVilleTables::MobilierDe(Type, NAME_None, false));
			}
		}
		for (const FHotPointLigneMobilier& L : Tous)
		{
			for (const FString& Chemin : HotPointVilleTables::Liste(L.maillages))
			{
				// « - » : objectif habillé par le kit du lieu (HotPointDecor : seulement le cube gris caché), pas un maillage
				if (Chemin.TrimStartAndEnd() == TEXT("-"))
				{
					continue;
				}
				++Maillages;
				if (!HotPointVille::Maillage(Chemin))
				{
					++Absents;
					AddError(FString::Printf(TEXT("Maillage introuvable : %s"), *Chemin));
				}
			}
		}
	}
	HotPointS13Essais::Ecrire(FString::Printf(TEXT("maillages des plans : %d cités, %d absents"), Maillages, Absents));
	// 4) chaque geste cité se charge
	const UDataTable* Gestes = HotPointVilleTables::Gestes().Charger();
	if (TestNotNull(TEXT("Commerces_Gestes.csv"), Gestes))
	{
		for (const TPair<FName, uint8*>& Paire : Gestes->GetRowMap())
		{
			const FHotPointLigneGesteEmploye* G = reinterpret_cast<const FHotPointLigneGesteEmploye*>(Paire.Value);
			for (const FString& Chemin : HotPointVilleTables::Liste(G->animations))
			{
				TestNotNull(FString::Printf(TEXT("geste %s : %s"), *Paire.Key.ToString(), *Chemin), HotPointVille::Geste(Chemin));
			}
		}
	}
	// 5) les aliments vendus existent, avec leur modèle
	const UDataTable* Commerces = HotPointVilleTables::Commerces().Charger();
	for (const TPair<FName, uint8*>& Paire : Commerces ? Commerces->GetRowMap() : TMap<FName, uint8*>())
	{
		const FHotPointLigneCommerce* C = reinterpret_cast<const FHotPointLigneCommerce*>(Paire.Value);
		for (const FString& Aliment : HotPointVilleTables::Liste(C->aliments))
		{
			FHotPointLigneNourriture N;
			TestTrue(FString::Printf(TEXT("%s vend %s (Nourriture.csv)"), *Paire.Key.ToString(), *Aliment), HotPointVilleTables::TrouverNourriture(FName(*Aliment), N)
				&& HotPointVille::Maillage(N.modele) != nullptr);
		}
	}
	// 6) chaque distributeur de la ville neuve a son modèle, et les règles DEFAUT sont là
	FHotPointLigneDistributeur Regles;
	TestTrue(TEXT("Distributeurs.csv : ligne DEFAUT"), HotPointVilleTables::TrouverReglesDistributeurs(Regles) && Regles.butin_max >= Regles.butin_min && Regles.butin_min > 0);
	const TArray<TPair<FName, FHotPointLignePlaceDistributeur>> Places = HotPointVilleTables::PlacesDistributeursTous();
	TestTrue(TEXT("20 distributeurs en ville neuve (D2)"), Places.Num() >= 20);
	for (const TPair<FName, FHotPointLignePlaceDistributeur>& Place : Places)
	{
		FHotPointLigneModeleDistributeur Modele;
		TestTrue(FString::Printf(TEXT("%s (porteur %s) a un modèle"), *Place.Key.ToString(), *Place.Value.porteur.ToString()),
			HotPointVilleTables::ModeleDistributeurPour(Place.Value.porteur, Modele));
	}
	// 7) les repères des objectifs : chaque lieu de commerce de la ville neuve a de quoi poser ses objectifs (fouille)
	for (const TArray<FString>& L : HotPointS13Essais::LireCsv(TEXT("Data/Lieux.csv")))
	{
		if (L.Num() < 3 || L[2] != TEXT("L_VilleNeuve"))
		{
			continue;
		}
		// les objectifs du lieu (sa ligne de Lieux.csv : BANQUE_1), sinon ceux de son type
		FHotPointLigneLieu LigneLieu;
		HotPointTablesLieux::TrouverLieu(FName(*L[0]), LigneLieu);
		const TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(FName(*L[0]));
		for (const FName& Objectif : HotPointTablesLieux::Objectifs(LigneLieu))
		{
			const bool bTrouve = Reperes.ContainsByPredicate([&Objectif](const HotPointLieuxGeometrie::FHotPointRepere& R)
			{
				return HotPointLieuxGeometrie::TypeDuRepere(R.Nom) == Objectif;
			});
			TestTrue(FString::Printf(TEXT("%s : un repère pour l'objectif %s"), *L[0], *Objectif.ToString()), bTrouve);
		}
		// S11 : la place du client PNJ au comptoir (CLIENT_1), pour chaque commerce à comptoir et la banque
		if (HotPointVilleTables::EstTypeCommerce(FName(*L[1])) || L[1] == TEXT("BANQUE"))
		{
			TestTrue(FString::Printf(TEXT("%s : une place de client au comptoir (CLIENT_1, S11)"), *L[0]),
				Reperes.ContainsByPredicate([](const HotPointLieuxGeometrie::FHotPointRepere& R) { return R.Nom == TEXT("CLIENT_1"); }));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointS13ReglesTest, "HotPoint.S13.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointS13ReglesTest::RunTest(const FString& Parametres)
{
	// l'horloge commune (S1, B2)
	TestTrue(TEXT("7 h - 20 h : 12 h ouvert"), UHotPointHorloge::DansLaPlage(12.f, 7.f, 20.f));
	TestFalse(TEXT("7 h - 20 h : 20 h fermé"), UHotPointHorloge::DansLaPlage(20.f, 7.f, 20.f));
	TestTrue(TEXT("7 h - 1 h (café) : 0 h 30 ouvert"), UHotPointHorloge::DansLaPlage(0.5f, 7.f, 1.f));
	TestFalse(TEXT("7 h - 1 h : 3 h fermé"), UHotPointHorloge::DansLaPlage(3.f, 7.f, 1.f));
	TestTrue(TEXT("6 h - 24 h : 23 h 59 ouvert"), UHotPointHorloge::DansLaPlage(23.9f, 6.f, 24.f));
	TestTrue(TEXT("0 - 0 : jour et nuit"), UHotPointHorloge::DansLaPlage(3.f, 0.f, 0.f));

	// les chances de riposte (A6, A7) : tirées 10 000 fois à graine fixe
	FHotPointLigneCommerce Tabac;
	if (TestTrue(TEXT("ligne TABAC"), HotPointVilleTables::TrouverCommerce(TEXT("TABAC"), Tabac)))
	{
		struct FCas { float Base; bool bMefiant; bool bFaute; float Attendu; const TCHAR* Nom; };
		const FCas Cas[] = {
			{ Tabac.riposte_arme_feu_pct, false, false, Tabac.riposte_arme_feu_pct, TEXT("arme à feu") },
			{ Tabac.riposte_couteau_pct, false, false, Tabac.riposte_couteau_pct, TEXT("couteau") },
			{ Tabac.riposte_arme_feu_pct, true, false, Tabac.riposte_arme_feu_pct + Tabac.riposte_repete_pts, TEXT("méfiance") },
			{ Tabac.riposte_arme_feu_pct, false, true, 100.f, TEXT("faute") },
			{ 0.f, true, true, 0.f, TEXT("pharmacien (0 reste 0)") },
		};
		for (const FCas& C : Cas)
		{
			FRandomStream Hasard(1789);
			int32 Oui = 0;
			const float Chance = AHotPointCommerce::ChanceRiposte(Tabac, C.Base, C.bMefiant, C.bFaute);
			for (int32 I = 0; I < 10000; ++I)
			{
				Oui += (Hasard.FRand() * 100.f < Chance) ? 1 : 0;
			}
			const float Mesure = Oui / 100.f;
			TestTrue(FString::Printf(TEXT("riposte %s : %.2f %% pour %.0f %% attendus (± 1 point)"), C.Nom, Mesure, C.Attendu), FMath::Abs(Mesure - C.Attendu) <= 1.f);
		}
	}

	// la sonnerie calculée : un son fort, et le marteau qui frappe ~21 fois par seconde
	const TArray<float> Son = UHotPointSonnerie::RendreHorsJeu(48000, 2.f);
	double Somme = 0.0;
	for (const float E : Son)
	{
		Somme += E * E;
	}
	const double Rms = Son.Num() ? FMath::Sqrt(Somme / Son.Num()) : 0.0;
	TestTrue(FString::Printf(TEXT("sonnerie : niveau %.3f (> 0,05)"), Rms), Rms > 0.05);
	// les coups : pics d'enveloppe sur fenêtres de 5 ms
	int32 Coups = 0;
	double Precedent = 0.0;
	bool bMontait = false;
	const int32 Fenetre = 240;
	for (int32 I = 0; I + Fenetre <= Son.Num(); I += Fenetre)
	{
		double Max = 0.0;
		for (int32 J = I; J < I + Fenetre; ++J)
		{
			Max = FMath::Max(Max, static_cast<double>(FMath::Abs(Son[J])));
		}
		if (Max > Precedent * 1.15 && !bMontait)
		{
			++Coups;
			bMontait = true;
		}
		else if (Max < Precedent)
		{
			bMontait = false;
		}
		Precedent = Max;
	}
	TestTrue(FString::Printf(TEXT("sonnerie : %d coups en 2 s (36 à 48 attendus)"), Coups), Coups >= 30 && Coups <= 50);
	return true;
}

// ============================================================================================================
// Atelier : les tables livrées
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesS13, "Atelier.CreerTablesS13", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHotPointOutilTablesS13::RunTest(const FString& Parametres)
{
	// Comme Atelier.CreerTablesPnj, ne modifier que la table verrouillée par cette session.
	FString Cible;
	const bool bFiltrer = FParse::Value(FCommandLine::Get(), TEXT("TableS13="), Cible);
	bool bTrouvee = false;
	for (const HotPointVilleTables::FTableLivree& T : HotPointVilleTables::TablesLivrees())
	{
		const FString Chemin = T.Asset;
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		if (bFiltrer && NomAsset != Cible) continue;
		bTrouvee = true;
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
		HotPointS13Essais::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return TestTrue(TEXT("Au moins une table commerce sélectionnée"), bTrouvee);
}

#endif
