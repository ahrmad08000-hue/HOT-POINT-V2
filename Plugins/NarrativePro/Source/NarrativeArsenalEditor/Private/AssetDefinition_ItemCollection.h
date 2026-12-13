// Copyright Narrative Tools 2024.
// Migration 5.9 (POINT CHAUD) : remplace FAssetTypeActions_ItemCollection (FAssetTypeActions_DataAsset est
// remplacé par UAssetDefinition_DataAsset, Engine/Plugins/Editor/EngineAssetDefinitions/Source/Public/AssetDefinition_DataAsset.h).

#pragma once

#include "CoreMinimal.h"
#include "AssetDefinition_DataAsset.h"
#include "Items/InventoryComponent.h"
#include "AssetDefinition_ItemCollection.generated.h"

/**
 * Adds item collections to Narrative right click menu
 */
UCLASS()
class UAssetDefinition_ItemCollection : public UAssetDefinition_DataAsset
{
	GENERATED_BODY()

public:

	virtual FText GetAssetDisplayName() const override { return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_NarrativeItemCollection", "Narrative Item Collection"); }
	virtual FLinearColor GetAssetColor() const override { return FLinearColor(FColor(201, 29, 85)); }
	virtual FText GetAssetDescription(const FAssetData& AssetData) const override { return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_NarrativeItemCollectionDesc", "Represents a container of items. Useful for grouping armor pieces into sets, weapons with ammo, etc. "); }
	virtual TSoftClassPtr<UObject> GetAssetClass() const override { return UItemCollection::StaticClass(); }
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override
	{
		static const FAssetCategoryPath Categories[] =
		{
			FAssetCategoryPath(FAssetCategoryPath(NSLOCTEXT("NarrativeArsenalEditor", "NarrativeCategory", "Narrative")),
				NSLOCTEXT("AssetTypeActions_ItemCollection", "NarrativeItemsSubMenu", "Narrative Items"))
		};
		return Categories;
	}
};
