// Les réglages de la scène de crime : voir HotPointIndicesDonnees.h

#include "Crime/HotPointIndicesDonnees.h"
#include "HotPoint.h"
#include "Data/HotPointTableCsv.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPath.h"

namespace
{
	FHotPointTableCsv& TableReglages()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Indices/Donnees/DT_Indices.DT_Indices"), TEXT("Data/Indices.csv"), &FHotPointLigneIndices::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TableArmes()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Indices/Donnees/DT_IndicesArmes.DT_IndicesArmes"), TEXT("Data/Indices_Armes.csv"), &FHotPointLigneIndiceArme::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TableAssets()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Indices/Donnees/DT_IndicesAssets.DT_IndicesAssets"), TEXT("Data/Indices_Assets.csv"), &FHotPointLigneIndiceAsset::StaticStruct);
		return Instance;
	}

	FHotPointTableCsv& TableDessins()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Indices/Donnees/DT_IndicesDessins.DT_IndicesDessins"), TEXT("Data/Indices_Dessins.csv"), &FHotPointLigneIndiceDessin::StaticStruct);
		return Instance;
	}

	template <typename TLigne>
	TArray<TLigne> ToutesLesLignes(FHotPointTableCsv& Table)
	{
		TArray<TLigne> Lignes;
		if (const UDataTable* DT = Table.Charger())
		{
			for (const TPair<FName, uint8*>& Paire : DT->GetRowMap())
			{
				if (Paire.Value)
				{
					Lignes.Add(*reinterpret_cast<const TLigne*>(Paire.Value));
				}
			}
		}
		return Lignes;
	}

	/** Les noms des lignes d'assets, dans le même ordre que ToutesLesLignes (pour départager deux rangs égaux) */
	TArray<TPair<FName, FHotPointLigneIndiceAsset>> AssetsNommes()
	{
		TArray<TPair<FName, FHotPointLigneIndiceAsset>> Lignes;
		if (const UDataTable* DT = TableAssets().Charger())
		{
			for (const TPair<FName, uint8*>& Paire : DT->GetRowMap())
			{
				if (Paire.Value)
				{
					Lignes.Emplace(Paire.Key, *reinterpret_cast<const FHotPointLigneIndiceAsset*>(Paire.Value));
				}
			}
		}
		return Lignes;
	}
}

namespace HotPointIndicesDonnees
{
	const FHotPointLigneIndices& Reglages()
	{
		// relue seulement quand la table change (CSV modifié dans l'éditeur) : appelée à chaque dessin
		static FHotPointLigneIndices Ligne;
		static FHotPointLigneIndices ParDefaut;
		static TWeakObjectPtr<const UDataTable> TableLue;
		static bool bTrouvee = false;
		const UDataTable* DT = TableReglages().Charger();
		if (DT != TableLue.Get() || !TableLue.IsValid())
		{
			TableLue = DT;
			bTrouvee = TableReglages().TrouverLigne(TEXT("INDICES"), &Ligne);
		}
		return bTrouvee ? Ligne : ParDefaut;
	}

	bool TrouverArme(FName Arme, FHotPointLigneIndiceArme& Sortie)
	{
		const UDataTable* DT = TableArmes().Charger();
		if (!DT)
		{
			return false;
		}
		const FHotPointLigneIndiceArme* Ligne = DT->FindRow<FHotPointLigneIndiceArme>(Arme, TEXT("Indices_Armes"), false);
		if (!Ligne)
		{
			Ligne = DT->FindRow<FHotPointLigneIndiceArme>(TEXT("DEFAUT"), TEXT("Indices_Armes"), false);
		}
		if (!Ligne)
		{
			return false;
		}
		Sortie = *Ligne;
		return true;
	}

	FName ArmeParActe(FName Acte)
	{
		if (Acte.IsNone())
		{
			return NAME_None;
		}
		if (const UDataTable* DT = TableArmes().Charger())
		{
			for (const TPair<FName, uint8*>& Paire : DT->GetRowMap())
			{
				if (Paire.Value && reinterpret_cast<const FHotPointLigneIndiceArme*>(Paire.Value)->acte == Acte)
				{
					return Paire.Key;
				}
			}
		}
		return NAME_None;
	}

	TArray<FHotPointLigneIndiceAsset> Famille(FName NomFamille)
	{
		// en cache tant que la table ne change pas : chaque client redessine souvent (un tir = un tas qui grossit)
		static TMap<FName, TArray<FHotPointLigneIndiceAsset>> Cache;
		static TWeakObjectPtr<const UDataTable> TableDuCache;
		const UDataTable* DT = TableAssets().Charger();
		if (TableDuCache.Get() != DT)
		{
			Cache.Reset();
			TableDuCache = DT;
		}
		if (const TArray<FHotPointLigneIndiceAsset>* Trouvee = Cache.Find(NomFamille))
		{
			return *Trouvee;
		}
		TArray<TPair<FName, FHotPointLigneIndiceAsset>> Lignes = AssetsNommes();
		Lignes.RemoveAll([NomFamille](const TPair<FName, FHotPointLigneIndiceAsset>& L) { return L.Value.famille != NomFamille; });
		Lignes.Sort([](const TPair<FName, FHotPointLigneIndiceAsset>& A, const TPair<FName, FHotPointLigneIndiceAsset>& B)
		{
			return A.Value.ordre != B.Value.ordre ? A.Value.ordre < B.Value.ordre : A.Key.LexicalLess(B.Key);
		});
		TArray<FHotPointLigneIndiceAsset> Sortie;
		for (const TPair<FName, FHotPointLigneIndiceAsset>& L : Lignes)
		{
			Sortie.Add(L.Value);
		}
		Cache.Add(NomFamille, Sortie);
		return Sortie;
	}

	bool TrouverRang(FName NomFamille, int32 Ordre, FHotPointLigneIndiceAsset& Sortie)
	{
		for (const FHotPointLigneIndiceAsset& A : Famille(NomFamille))
		{
			if (A.ordre == Ordre)
			{
				Sortie = A;
				return true;
			}
		}
		return false;
	}

	TArray<FHotPointLigneIndiceAsset> Variantes(FName NomFamille, FName Variante)
	{
		TArray<FHotPointLigneIndiceAsset> Sortie = Famille(NomFamille);
		Sortie.RemoveAll([Variante](const FHotPointLigneIndiceAsset& A) { return A.variante != Variante; });
		return Sortie;
	}

	TArray<FHotPointLigneIndiceAsset> TousLesAssets()
	{
		return ToutesLesLignes<FHotPointLigneIndiceAsset>(TableAssets());
	}

	TArray<FHotPointLigneIndiceDessin> Dessin(FName NomDessin)
	{
		TArray<FHotPointLigneIndiceDessin> Lignes = ToutesLesLignes<FHotPointLigneIndiceDessin>(TableDessins());
		Lignes.RemoveAll([NomDessin](const FHotPointLigneIndiceDessin& L) { return L.dessin != NomDessin; });
		return Lignes;
	}

	TArray<FName> NomsDessins()
	{
		TArray<FName> Noms;
		for (const FHotPointLigneIndiceDessin& L : ToutesLesLignes<FHotPointLigneIndiceDessin>(TableDessins()))
		{
			Noms.AddUnique(L.dessin);
		}
		return Noms;
	}

	UStaticMesh* Maillage(const FHotPointLigneIndiceAsset& Asset)
	{
		if (Asset.chemin.IsEmpty())
		{
			return nullptr;
		}
		UStaticMesh* M = Cast<UStaticMesh>(FSoftObjectPath(Asset.chemin).TryLoad());
		if (!M)
		{
			UE_LOG(LogHotPoint, Error, TEXT("Indices : maillage introuvable '%s' (Data/Indices_Assets.csv, famille %s)"), *Asset.chemin, *Asset.famille.ToString());
		}
		return M;
	}

	UMaterialInterface* Matiere(const FString& Chemin)
	{
		if (Chemin.IsEmpty())
		{
			return nullptr;
		}
		UMaterialInterface* M = Cast<UMaterialInterface>(FSoftObjectPath(Chemin).TryLoad());
		if (!M)
		{
			UE_LOG(LogHotPoint, Error, TEXT("Indices : matière introuvable '%s' (Data/Indices_Assets.csv)"), *Chemin);
		}
		return M;
	}

	TArray<FTableLivree> TablesLivrees()
	{
		return {
			{ TEXT("/Game/Indices/Donnees/DT_Indices.DT_Indices"), TEXT("Data/Indices.csv"), &FHotPointLigneIndices::StaticStruct },
			{ TEXT("/Game/Indices/Donnees/DT_IndicesArmes.DT_IndicesArmes"), TEXT("Data/Indices_Armes.csv"), &FHotPointLigneIndiceArme::StaticStruct },
			{ TEXT("/Game/Indices/Donnees/DT_IndicesAssets.DT_IndicesAssets"), TEXT("Data/Indices_Assets.csv"), &FHotPointLigneIndiceAsset::StaticStruct },
			{ TEXT("/Game/Indices/Donnees/DT_IndicesDessins.DT_IndicesDessins"), TEXT("Data/Indices_Dessins.csv"), &FHotPointLigneIndiceDessin::StaticStruct },
		};
	}
}
