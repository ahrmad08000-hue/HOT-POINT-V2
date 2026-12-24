// Accès aux tableaux de réglage du jeu (T03) : armes, munitions, butin, chaleur, « Se faire oublier ».
// Chaque tableau est un CSV de Data/ (source de vérité) et une Data Table livrée /Game/Donnees/DT_*. Voir HotPointTableCsv.h.
// Les tâches suivantes lisent leurs chiffres ICI, jamais en dur dans le code.

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLignesJeu.h"

class FHotPointTableCsv;

namespace HotPointTablesJeu
{
	// ---- Les 6 tables, pour les outils et les tests ----

	FHotPointTableCsv& Armes();
	FHotPointTableCsv& Munitions();
	FHotPointTableCsv& Butin();
	FHotPointTableCsv& Chaleur();
	FHotPointTableCsv& ChaleurActes();
	FHotPointTableCsv& Oubli();
	FHotPointTableCsv& Sante();
	FHotPointTableCsv& Police();
	FHotPointTableCsv& Tir();

	/** Les 12 tables dans l'ordre (6 de T03, Sante de T05a, Police de T07a, Tir de T05b, Lieux, TypesLieux et Fouille de T06a), avec la structure de leurs lignes (outil d'atelier, tests) */
	struct FDescription
	{
		const TCHAR* Nom;
		FHotPointTableCsv& (*Table)();
		UScriptStruct* (*Structure)();
	};
	TArray<FDescription> Toutes();

	// ---- Armes ----

	FName NomCouteau();
	FName NomPistolet();
	FName NomMitraillette();
	FName NomMitrailleuse();

	bool TrouverArme(FName Nom, FHotPointLigneArme& LigneOut);
	TArray<FName> NomsArmes();

	// ---- Munitions : LEGER ou LOURD ----

	bool TrouverMunitions(FName Calibre, FHotPointLigneMunitions& LigneOut);

	// ---- Butin : ce qu'un point de fouille d'un type de lieu peut contenir (par type de point : HotPointTablesLieux::ButinDeLObjectif) ----

	TArray<FHotPointLigneButin> ButinDuLieu(FName Lieu);
	TArray<FHotPointLigneButin> TousLesButins();

	// ---- Chaleur ----

	/** Les 4 paliers, du premier au dernier */
	const TArray<FHotPointLignePalierChaleur>& Paliers();

	/** Le palier d'une chaleur de 0 à 100 ; renvoie faux pour 0 (pas de chaleur, pas de palier) */
	bool TrouverPalier(float Chaleur, FHotPointLignePalierChaleur& LigneOut);

	/** Les points de chaleur d'un acte (COUP_COUTEAU, TIR_PISTOLET, CAMBRIOLAGE...) */
	bool TrouverActeChaleur(FName Acte, FHotPointLigneActeChaleur& LigneOut);
	TArray<FName> NomsActesChaleur();

	/** « Se faire oublier » */
	bool TrouverOubli(FHotPointLigneOubli& LigneOut);

	// ---- Santé et mise à terre (T05a) ----

	bool TrouverSante(FHotPointLigneSante& LigneOut);

	// ---- Policiers IA (T07a) ----

	bool TrouverPolice(FHotPointLignePolice& LigneOut);

	// ---- Le tir vérifié par le serveur (T05b) ----

	bool TrouverTir(FHotPointLigneTir& LigneOut);
}
