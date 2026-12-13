// Les tables de S13 (commerces, distributeurs, banque) : lecture par FHotPointTableCsv (le CSV dans l'éditeur, la table livrée
// /Game/Commerces/Donnees/DT_* dans le jeu ; « Atelier.CreerTablesS13 » les fabrique). Lignes : HotPointVilleLignes.h.

#pragma once

#include "CoreMinimal.h"
#include "Ville/Commerces/HotPointVilleLignes.h"

class FHotPointTableCsv;
class UScriptStruct;

namespace HotPointVilleTables
{
	/** Une table livrée : son asset, son CSV, sa structure (pour l'atelier et l'essai .Tables) */
	struct FTableLivree
	{
		const TCHAR* Asset;
		const TCHAR* Csv;
		UScriptStruct* (*Structure)();
	};
	const TArray<FTableLivree>& TablesLivrees();

	FHotPointTableCsv& Commerces();
	FHotPointTableCsv& Mobilier();
	FHotPointTableCsv& MobilierBanque();
	FHotPointTableCsv& Gestes();
	FHotPointTableCsv& Distributeurs();
	FHotPointTableCsv& ModelesDistributeurs();
	FHotPointTableCsv& PlacesDistributeurs();
	FHotPointTableCsv& Banques();
	FHotPointTableCsv& Nourriture();
	FHotPointTableCsv& Kit();

	bool TrouverCommerce(FName Type, FHotPointLigneCommerce& LigneOut);
	bool EstTypeCommerce(FName Type);
	bool TrouverGeste(FName Nom, FHotPointLigneGesteEmploye& LigneOut);
	bool TrouverReglesDistributeurs(FHotPointLigneDistributeur& LigneOut);
	bool TrouverBanque(FName Nom, FHotPointLigneBanque& LigneOut);
	bool TrouverNourriture(FName Nom, FHotPointLigneNourriture& LigneOut);

	/** Les lignes de mobilier d'un type de lieu (ou d'un lieu nommé : ses lignes passent avant celles du type), dans l'ordre du CSV */
	TArray<FHotPointLigneMobilier> MobilierDe(FName TypeLieu, FName NomLieu, bool bBanque);

	/** Les lignes du kit d'un type de lieu pour les lots d'une carte (Commerces_Kit.csv), dans l'ordre du CSV */
	TArray<FHotPointLigneKit> KitDe(FName TypeLieu, FName Carte);

	/** Toutes les places de distributeurs et leur nom de ligne, dans l'ordre du CSV */
	TArray<TPair<FName, FHotPointLignePlaceDistributeur>> PlacesDistributeursTous();

	/** Le modèle d'un distributeur d'après son porteur (préfixes) ; faux s'il n'y en a aucun */
	bool ModeleDistributeurPour(FName Porteur, FHotPointLigneModeleDistributeur& LigneOut);

	/** « A|B|C » → { A, B, C } (vides retirés, espaces enlevés) */
	TArray<FString> Liste(const FString& Texte);
}
