// Les tables de S13 : voir HotPointVilleTables.h

#include "Ville/Commerces/HotPointVilleTables.h"

#include "Engine/DataTable.h"
#include "Data/HotPointTableCsv.h"

namespace
{
	template <typename TLigne>
	TArray<TPair<FName, TLigne>> ToutesLesLignes(FHotPointTableCsv& Table)
	{
		TArray<TPair<FName, TLigne>> Resultat;
		const UDataTable* Donnees = Table.Charger();
		if (!Donnees)
		{
			return Resultat;
		}
		// l'ordre du CSV (GetRowMap garde l'ordre d'insertion de l'import, DataTable.h)
		for (const TPair<FName, uint8*>& Paire : Donnees->GetRowMap())
		{
			if (Paire.Value)
			{
				Resultat.Emplace(Paire.Key, *reinterpret_cast<const TLigne*>(Paire.Value));
			}
		}
		return Resultat;
	}
}

const TArray<HotPointVilleTables::FTableLivree>& HotPointVilleTables::TablesLivrees()
{
	static const TArray<FTableLivree> Tables = {
		{ TEXT("/Game/Commerces/Donnees/DT_Commerces.DT_Commerces"), TEXT("Data/Commerces.csv"), &FHotPointLigneCommerce::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_CommercesMobilier.DT_CommercesMobilier"), TEXT("Data/Commerces_Mobilier.csv"), &FHotPointLigneMobilier::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_BanqueMobilier.DT_BanqueMobilier"), TEXT("Data/Banque_Mobilier.csv"), &FHotPointLigneMobilier::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_CommercesGestes.DT_CommercesGestes"), TEXT("Data/Commerces_Gestes.csv"), &FHotPointLigneGesteEmploye::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_Distributeurs.DT_Distributeurs"), TEXT("Data/Distributeurs.csv"), &FHotPointLigneDistributeur::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_DistributeursModeles.DT_DistributeursModeles"), TEXT("Data/Distributeurs_Modeles.csv"), &FHotPointLigneModeleDistributeur::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_DistributeursPlaces.DT_DistributeursPlaces"), TEXT("Data/VilleNeuve/Distributeurs_VilleNeuve.csv"), &FHotPointLignePlaceDistributeur::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_Banque.DT_Banque"), TEXT("Data/Banque.csv"), &FHotPointLigneBanque::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_Nourriture.DT_Nourriture"), TEXT("Data/Nourriture.csv"), &FHotPointLigneNourriture::StaticStruct },
		{ TEXT("/Game/Commerces/Donnees/DT_CommercesKit.DT_CommercesKit"), TEXT("Data/Commerces_Kit.csv"), &FHotPointLigneKit::StaticStruct },
	};
	return Tables;
}

#define HOTPOINT_TABLE_S13(Fonction, Index) \
	FHotPointTableCsv& HotPointVilleTables::Fonction() \
	{ \
		static FHotPointTableCsv Instance(TablesLivrees()[Index].Asset, TablesLivrees()[Index].Csv, TablesLivrees()[Index].Structure); \
		return Instance; \
	}

HOTPOINT_TABLE_S13(Commerces, 0)
HOTPOINT_TABLE_S13(Mobilier, 1)
HOTPOINT_TABLE_S13(MobilierBanque, 2)
HOTPOINT_TABLE_S13(Gestes, 3)
HOTPOINT_TABLE_S13(Distributeurs, 4)
HOTPOINT_TABLE_S13(ModelesDistributeurs, 5)
HOTPOINT_TABLE_S13(PlacesDistributeurs, 6)
HOTPOINT_TABLE_S13(Banques, 7)
HOTPOINT_TABLE_S13(Nourriture, 8)
HOTPOINT_TABLE_S13(Kit, 9)

#undef HOTPOINT_TABLE_S13

TArray<FString> HotPointVilleTables::Liste(const FString& Texte)
{
	TArray<FString> Morceaux;
	Texte.ParseIntoArray(Morceaux, TEXT("|"), true);
	TArray<FString> Resultat;
	for (FString& Morceau : Morceaux)
	{
		Morceau.TrimStartAndEndInline();
		if (!Morceau.IsEmpty())
		{
			Resultat.Add(Morceau);
		}
	}
	return Resultat;
}

bool HotPointVilleTables::TrouverCommerce(FName Type, FHotPointLigneCommerce& LigneOut)
{
	const UDataTable* Table = Commerces().Charger();
	const FHotPointLigneCommerce* Ligne = Table ? Table->FindRow<FHotPointLigneCommerce>(Type, TEXT("S13 commerce"), false) : nullptr;
	if (!Ligne)
	{
		return false;
	}
	LigneOut = *Ligne;
	return true;
}

bool HotPointVilleTables::EstTypeCommerce(FName Type)
{
	FHotPointLigneCommerce Ligne;
	return !Type.IsNone() && TrouverCommerce(Type, Ligne);
}

bool HotPointVilleTables::TrouverGeste(FName Nom, FHotPointLigneGesteEmploye& LigneOut)
{
	const UDataTable* Table = Gestes().Charger();
	const FHotPointLigneGesteEmploye* Ligne = Table ? Table->FindRow<FHotPointLigneGesteEmploye>(Nom, TEXT("S13 geste"), false) : nullptr;
	if (!Ligne)
	{
		return false;
	}
	LigneOut = *Ligne;
	return true;
}

bool HotPointVilleTables::TrouverReglesDistributeurs(FHotPointLigneDistributeur& LigneOut)
{
	const UDataTable* Table = Distributeurs().Charger();
	const FHotPointLigneDistributeur* Ligne = Table ? Table->FindRow<FHotPointLigneDistributeur>(TEXT("DEFAUT"), TEXT("S13 distributeurs"), false) : nullptr;
	if (!Ligne)
	{
		return false;
	}
	LigneOut = *Ligne;
	return true;
}

bool HotPointVilleTables::TrouverNourriture(FName Nom, FHotPointLigneNourriture& LigneOut)
{
	const UDataTable* Table = Nourriture().Charger();
	const FHotPointLigneNourriture* Ligne = Table ? Table->FindRow<FHotPointLigneNourriture>(Nom, TEXT("S13 nourriture"), false) : nullptr;
	if (!Ligne)
	{
		return false;
	}
	LigneOut = *Ligne;
	return true;
}

bool HotPointVilleTables::TrouverBanque(FName Nom, FHotPointLigneBanque& LigneOut)
{
	const UDataTable* Table = Banques().Charger();
	const FHotPointLigneBanque* Ligne = Table ? Table->FindRow<FHotPointLigneBanque>(Nom, TEXT("S13 banque"), false) : nullptr;
	if (!Ligne)
	{
		return false;
	}
	LigneOut = *Ligne;
	return true;
}

TArray<FHotPointLigneMobilier> HotPointVilleTables::MobilierDe(FName TypeLieu, FName NomLieu, bool bBanque)
{
	TArray<FHotPointLigneMobilier> DuLieu;
	TArray<FHotPointLigneMobilier> DuType;
	for (const TPair<FName, FHotPointLigneMobilier>& Paire : ToutesLesLignes<FHotPointLigneMobilier>(bBanque ? MobilierBanque() : Mobilier()))
	{
		if (!NomLieu.IsNone() && Paire.Value.type == NomLieu)
		{
			DuLieu.Add(Paire.Value);
		}
		else if (Paire.Value.type == TypeLieu)
		{
			DuType.Add(Paire.Value);
		}
	}
	// un lieu qui a ses propres lignes n'utilise pas celles de son type (la banque entière de BANQUE_1, par exemple)
	return DuLieu.Num() > 0 ? DuLieu : DuType;
}

TArray<FHotPointLigneKit> HotPointVilleTables::KitDe(FName TypeLieu, FName Carte)
{
	TArray<FHotPointLigneKit> Resultat;
	for (const TPair<FName, FHotPointLigneKit>& Paire : ToutesLesLignes<FHotPointLigneKit>(Kit()))
	{
		if (Paire.Value.type == TypeLieu && Paire.Value.carte == Carte)
		{
			Resultat.Add(Paire.Value);
		}
	}
	return Resultat;
}

TArray<TPair<FName, FHotPointLignePlaceDistributeur>> HotPointVilleTables::PlacesDistributeursTous()
{
	return ToutesLesLignes<FHotPointLignePlaceDistributeur>(PlacesDistributeurs());
}

bool HotPointVilleTables::ModeleDistributeurPour(FName Porteur, FHotPointLigneModeleDistributeur& LigneOut)
{
	const FString NomPorteur = Porteur.ToString();
	for (const TPair<FName, FHotPointLigneModeleDistributeur>& Paire : ToutesLesLignes<FHotPointLigneModeleDistributeur>(ModelesDistributeurs()))
	{
		for (const FString& Prefixe : Liste(Paire.Value.prefixes_porteur))
		{
			if (NomPorteur.StartsWith(Prefixe))
			{
				LigneOut = Paire.Value;
				return true;
			}
		}
	}
	return false;
}
