// Outils de l'atelier (éditeur seulement), lancés comme des tests : Atelier.* (ils ne font pas partie du filtre « HotPoint »)
// Ils fabriquent des assets par le code, pour que le résultat soit reproductible et relisible :
//   Atelier.ReimporterTableVehicules : réimporte DT_Vehicules (les points de vie des voitures) depuis Data/Vehicules.csv
//   Atelier.CreerTableJoueur         : /Game/Joueur/DT_Joueur depuis Data/Joueur.csv (T02c)
//   Atelier.CreerTablesJeu           : les tables de réglage de T03 (/Game/Donnees/DT_*)
//   Atelier.QuartierAPied            : L_Quartier_Proto passe au mode de jeu à pied
// Les outils des anciennes voitures (piste de réglage, sons, matières, voitures d'Assetto Corsa) sont sortis avec elles (T02z,
// base blanche du 24/10 ; repère Git sauvegarde/avant-base-blanche). Ce ne sont pas des tests du jeu.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "GameFramework/WorldSettings.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "Modules/ModuleManager.h"
#include "Misc/PackageName.h"
#include "HotPoint.h"
#include "Data/HotPointTableVehicules.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Data/HotPointLigneJoueur.h"
#include "Factories/DataTableFactory.h"
#include "Player/HotPointJeuGameMode.h"

namespace HotPointOutils
{
	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Outils %s"), *Texte);
	}
}

// ============================================================================================================
// Réimporte DT_Vehicules après chaque changement de Data/Vehicules.csv
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilReimport, "Atelier.ReimporterTableVehicules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilReimport::RunTest(const FString& Parameters)
{
	UDataTable* Table = LoadObject<UDataTable>(nullptr, HotPointTableVehicules::CheminTable());
	if (!TestNotNull(TEXT("DT_Vehicules existe"), Table))
	{
		return false;
	}
	FString Erreur;
	if (!TestTrue(FString::Printf(TEXT("DT_Vehicules mise à jour depuis Data/Vehicules.csv et enregistrée (%s)"), *Erreur), HotPointTableVehicules::MettreAJourTableLivree(Erreur)))
	{
		AddError(Erreur);
	}
	HotPointOutils::Ecrire(FString::Printf(TEXT("DT_Vehicules : %d lignes"), Table->GetRowNames().Num()));
	return true;
}

// ============================================================================================================
// La table du joueur : /Game/Joueur/DT_Joueur, remplie d'après Data/Joueur.csv (T02c)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTableJoueur, "Atelier.CreerTableJoueur",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilTableJoueur::RunTest(const FString& Parameters)
{
	using namespace HotPointOutils;

	UDataTable* Table = LoadObject<UDataTable>(nullptr, HotPointTableJoueur::CheminTable());
	if (!Table)
	{
		IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
		UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
		Fabrique->Struct = FHotPointLigneJoueur::StaticStruct();
		Table = Cast<UDataTable>(Outils.CreateAsset(TEXT("DT_Joueur"), TEXT("/Game/Joueur"), UDataTable::StaticClass(), Fabrique));
	}
	if (!TestNotNull(TEXT("DT_Joueur existe"), Table))
	{
		return false;
	}

	FString Erreur;
	if (!TestTrue(FString::Printf(TEXT("DT_Joueur remplie d'après Data/Joueur.csv et enregistrée (%s)"), *Erreur), HotPointTableJoueur::MettreAJourTableLivree(Erreur)))
	{
		AddError(Erreur);
		return false;
	}
	Ecrire(FString::Printf(TEXT("DT_Joueur : %d ligne(s)"), Table->GetRowNames().Num()));
	return true;
}

// ============================================================================================================
// Les 6 tables de réglage de T03 : /Game/Donnees/DT_*, remplies d'après Data/*.csv (armes, munitions, butin, chaleur, oubli)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilTablesJeu, "Atelier.CreerTablesJeu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilTablesJeu::RunTest(const FString& Parameters)
{
	using namespace HotPointOutils;

	bool bToutBon = true;
	for (const HotPointTablesJeu::FDescription& Description : HotPointTablesJeu::Toutes())
	{
		FHotPointTableCsv& Csv = Description.Table();
		const FString Chemin = Csv.CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));

		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = Description.Structure();
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			bToutBon = false;
			continue;
		}

		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée (%s)"), *NomAsset, *Csv.CheminCsv(), *Erreur), Csv.MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			bToutBon = false;
			continue;
		}
		Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return bToutBon;
}

// ============================================================================================================
// L_Quartier_Proto : le joueur apparaît à pied (mode de jeu AHotPointJeuGameMode)
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilQuartierAPied, "Atelier.QuartierAPied",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilQuartierAPied::RunTest(const FString& Parameters)
{
	UWorld* Monde = UEditorLoadingAndSavingUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"));
	if (!TestNotNull(TEXT("L_Quartier_Proto chargée"), Monde))
	{
		return false;
	}
	Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	Monde->GetWorldSettings()->MarkPackageDirty();
	TestTrue(TEXT("Carte enregistrée"), UEditorLoadingAndSavingUtils::SaveMap(Monde, TEXT("/Game/Maps/L_Quartier_Proto")));
	HotPointOutils::Ecrire(TEXT("L_Quartier_Proto : mode de jeu = AHotPointJeuGameMode (à pied)"));
	return true;
}

#endif
