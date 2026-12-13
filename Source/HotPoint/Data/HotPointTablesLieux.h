// Accès aux tableaux des lieux et de la fouille (T06a) : Data/Lieux.csv, Data/TypesLieux.csv, Data/Fouille.csv,
// et au butin par type d'objectif (colonne `objectif` de Data/Butin.csv). Même méthode que HotPointTablesJeu.h :
// le CSV dans l'éditeur, la Data Table livrée /Game/Donnees/DT_* dans le jeu (HotPointTableCsv.h).
// Les valeurs « effectives » (Hauteur, Objectifs, durées) appliquent la règle « case vide = valeur du type ».

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLignesLieux.h"
#include "Data/HotPointLignesJeu.h"

class FHotPointTableCsv;

namespace HotPointTablesLieux
{
	// ---- Les 3 tables (pour HotPointTablesJeu::Toutes, l'outil d'atelier et les tests) ----

	FHotPointTableCsv& Lieux();
	FHotPointTableCsv& TypesLieux();
	FHotPointTableCsv& Fouille();

	// ---- Lieux ----

	TArray<FName> NomsLieux();
	bool TrouverLieu(FName Nom, FHotPointLigneLieu& LigneOut);

	// ---- Types de lieux ----

	TArray<FName> NomsTypesLieux();
	bool TrouverTypeLieu(FName Type, FHotPointLigneTypeLieu& LigneOut);

	// ---- Réglages de la fouille (ligne REGLAGES) ----

	bool TrouverReglages(FHotPointLigneFouille& LigneOut);

	// ---- Listes « A;B;C » ----

	/** Découpe une liste séparée par « ; » (espaces retirés, cases vides ignorées) ; garde les doublons (MAISON : RESERVE;RESERVE) */
	TArray<FName> Liste(const FString& Texte);

	// ---- Valeurs effectives d'un lieu (case vide ou 0 : la valeur du type) ----

	TArray<FName> Objectifs(const FHotPointLigneLieu& Lieu);
	float Hauteur(const FHotPointLigneLieu& Lieu);
	float DureeForcer(const FHotPointLigneLieu& Lieu);
	float DureeCrocheter(const FHotPointLigneLieu& Lieu);
	float Recharge(const FHotPointLigneLieu& Lieu);

	/** Heures d'ouverture : faux si le lieu n'a pas d'horaires (toujours ouvert) ; De et A en heures du jeu */
	bool Horaires(const FHotPointLigneLieu& Lieu, float& DeOut, float& AOut);

	// ---- Butin par type d'objectif ----

	/** Les lignes de Butin.csv d'un type de lieu et d'un type d'objectif, dans l'ordre du CSV (les groupes en dépendent) */
	TArray<FHotPointLigneButin> ButinDeLObjectif(FName TypeLieu, FName Objectif);
}
