// Table de réglages lue depuis un CSV : voir HotPointTableCsv.h

#include "Data/HotPointTableCsv.h"
#include "Misc/PackageName.h"
#include "HotPoint.h"
#include "Engine/DataTable.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR
#include "FileHelpers.h"
#endif

FHotPointTableCsv::FHotPointTableCsv(const TCHAR* InCheminAsset, const TCHAR* InFichierCsv, UScriptStruct* (*InDonnerStructure)())
	: CheminAsset(InCheminAsset), FichierCsv(InFichierCsv), DonnerStructure(InDonnerStructure)
{
}

FString FHotPointTableCsv::CheminCsv() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / FichierCsv);
}

const UDataTable* FHotPointTableCsv::Charger()
{
#if WITH_EDITOR
	// Dans l'éditeur, le CSV (la source de vérité) est lu directement : une modification est prise en compte à la prochaine
	// lecture, sans réimporter la table. La table livrée est celle du jeu livré ; un test vérifie qu'elle est identique au CSV.
	const double T = FPlatformTime::Seconds();
	if (CacheCsv.IsValid() && T < ProchainControleS && GenerationLue == Generation)
	{
		return CacheCsv.Get();
	}
	ProchainControleS = T + 1.0;
	GenerationLue = Generation;
	const FString Chemin = CheminCsv();
	const FDateTime Horodatage = IFileManager::Get().GetTimeStamp(*Chemin);
	if (Horodatage != FDateTime::MinValue())
	{
		const int64 Taille = IFileManager::Get().FileSize(*Chemin);
		if (!CacheCsv.IsValid() || Horodatage != HorodatageCsv || Taille != TailleCsv)
		{
			FString Texte;
			if (FFileHelper::LoadFileToString(Texte, *Chemin))
			{
				UDataTable* Nouvelle = NewObject<UDataTable>(GetTransientPackage());
				Nouvelle->RowStruct = DonnerStructure();
				for (const FString& Probleme : Nouvelle->CreateTableFromCSVString(Texte))
				{
					UE_LOG(LogHotPoint, Error, TEXT("%s : %s"), FichierCsv, *Probleme);
				}
				CacheCsv.Reset(Nouvelle);
				HorodatageCsv = Horodatage;
				TailleCsv = Taille;
			}
		}
		if (CacheCsv.IsValid())
		{
			return CacheCsv.Get();
		}
	}
#endif
	return LoadObject<UDataTable>(nullptr, CheminAsset);
}

TArray<FName> FHotPointTableCsv::NomsLignes()
{
	const UDataTable* Table = Charger();
	return Table ? Table->GetRowNames() : TArray<FName>();
}

bool FHotPointTableCsv::TrouverLigne(FName NomLigne, void* Sortie)
{
	const UDataTable* Table = Charger();
	if (!Table)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Table introuvable : %s (importer %s)"), CheminAsset, FichierCsv);
		return false;
	}

	const uint8* Trouvee = Table->FindRowUnchecked(NomLigne);
	if (!Trouvee)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Ligne introuvable dans %s : '%s'"), FichierCsv, *NomLigne.ToString());
		return false;
	}

	DonnerStructure()->CopyScriptStruct(Sortie, Trouvee);
	return true;
}

bool FHotPointTableCsv::EnregistrerLigne(FName NomLigne, const void* Ligne, FString& Erreur)
{
	const FString Chemin = CheminCsv();
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *Chemin))
	{
		Erreur = FString::Printf(TEXT("%s introuvable (%s) : seule la version de développement peut enregistrer"), FichierCsv, *Chemin);
		return false;
	}

	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes, false);
	if (Lignes.Num() < 2)
	{
		Erreur = FString::Printf(TEXT("%s est vide"), FichierCsv);
		return false;
	}

	TArray<FString> Colonnes;
	Lignes[0].ParseIntoArray(Colonnes, TEXT(","), false);

	bool bTrouvee = false;
	for (int32 IndexLigne = 1; IndexLigne < Lignes.Num(); ++IndexLigne)
	{
		TArray<FString> Champs;
		Lignes[IndexLigne].ParseIntoArray(Champs, TEXT(","), false);
		if (Champs.Num() != Colonnes.Num() || Champs[0] != NomLigne.ToString())
		{
			continue;
		}

		// seules les colonnes connues de la structure sont réécrites, à la valeur de la ligne donnée
		for (int32 IndexColonne = 1; IndexColonne < Colonnes.Num(); ++IndexColonne)
		{
			const FProperty* Propriete = DonnerStructure()->FindPropertyByName(*Colonnes[IndexColonne]);
			if (const FFloatProperty* Reel = CastField<FFloatProperty>(Propriete))
			{
				Champs[IndexColonne] = FString::SanitizeFloat(Reel->GetPropertyValue_InContainer(Ligne));
			}
		}
		Lignes[IndexLigne] = FString::Join(Champs, TEXT(","));
		bTrouvee = true;
		break;
	}

	if (!bTrouvee)
	{
		Erreur = FString::Printf(TEXT("Ligne '%s' absente de %s"), *NomLigne.ToString(), FichierCsv);
		return false;
	}

	if (!FFileHelper::SaveStringToFile(FString::Join(Lignes, TEXT("\n")) + TEXT("\n"), *Chemin, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		Erreur = FString::Printf(TEXT("Écriture impossible : %s"), *Chemin);
		return false;
	}

#if WITH_EDITOR
	ProchainControleS = 0.0;
	// La table livrée suit le CSV qu'on vient d'écrire
	FString ErreurTable;
	if (!MettreAJourTableLivree(ErreurTable))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("La table livrée de %s n'a pas pu être mise à jour (le CSV, lui, est à jour) : %s"), FichierCsv, *ErreurTable);
	}
#endif
	return true;
}

#if WITH_EDITOR
bool FHotPointTableCsv::MettreAJourTableLivree(FString& Erreur)
{
	UDataTable* Table = LoadObject<UDataTable>(nullptr, CheminAsset);
	if (!Table)
	{
		Erreur = FString::Printf(TEXT("%s introuvable"), CheminAsset);
		return false;
	}

	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *CheminCsv()))
	{
		Erreur = FString::Printf(TEXT("%s illisible"), FichierCsv);
		return false;
	}

	// même lecture que l'import d'Unreal : une ligne par nom, colonnes reconnues par leur nom
	Table->RowStruct = DonnerStructure();
	const TArray<FString> Problemes = Table->CreateTableFromCSVString(Texte);
	if (Problemes.Num() > 0)
	{
		Erreur = FString::Join(Problemes, TEXT(" ; "));
		return false;
	}

	// 03/12 : une table livrée en lecture seule sur le disque (fichier verrouillable de Git LFS) n'est pas réenregistrée : le CSV de Data/
	// fait foi (CLAUDE.md), la table en mémoire est à jour ; tenter de l'écrire échouait (erreur « read only ») et faisait tomber T02c
	const FString FichierAsset = FPackageName::LongPackageNameToFilename(Table->GetOutermost()->GetName(), FPackageName::GetAssetPackageExtension());
	if (IFileManager::Get().IsReadOnly(*FichierAsset))
	{
		UE_LOG(LogTemp, Display, TEXT("Table %s en lecture seule sur le disque : relue depuis %s en mémoire, pas réenregistrée (le CSV fait foi)"), CheminAsset, FichierCsv);
		return true;
	}
	Table->MarkPackageDirty();
	TArray<UPackage*> Paquets;
	Paquets.Add(Table->GetOutermost());
	if (!UEditorLoadingAndSavingUtils::SavePackages(Paquets, false))
	{
		Erreur = TEXT("La table livrée n'a pas pu être enregistrée");
		return false;
	}
	return true;
}
#endif
