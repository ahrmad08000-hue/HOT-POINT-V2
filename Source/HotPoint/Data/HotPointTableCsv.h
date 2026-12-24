// Une table de réglages dont la source de vérité est un fichier CSV du dossier Data/ (ARCHITECTURE.md §6) :
//   - dans l'éditeur, le CSV est lu directement (une modification est prise en compte à la lecture suivante) ;
//   - dans le jeu livré, c'est la Data Table importée (même contenu, vérifié par un test).
// Sert à Vehicules.csv, Joueur.csv et aux CSV de T03 (armes, munitions, butin, chaleur, oubli).

#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class UDataTable;
class UScriptStruct;

class FHotPointTableCsv
{
public:
	/**
	 * @param InCheminAsset  chemin de la Data Table livrée, par exemple /Game/Joueur/DT_Joueur.DT_Joueur
	 * @param InFichierCsv   chemin du CSV depuis le dossier du projet, par exemple Data/Joueur.csv
	 * @param InStructure    la structure d'une ligne (ses champs s'appellent comme les colonnes)
	 */
	FHotPointTableCsv(const TCHAR* InCheminAsset, const TCHAR* InFichierCsv, UScriptStruct* (*InDonnerStructure)());

	const TCHAR* CheminTable() const { return CheminAsset; }
	FString CheminCsv() const;

	/** La table à utiliser : le CSV lu directement dans l'éditeur, la table livrée dans le jeu */
	const UDataTable* Charger();

	/** Les noms de toutes les lignes, dans l'ordre du CSV */
	TArray<FName> NomsLignes();

	/** Copie la ligne dans `Sortie` (une structure du même type) ; renvoie faux, en l'écrivant dans le journal, si elle manque */
	bool TrouverLigne(FName NomLigne, void* Sortie);

	/** Un essai vient de réécrire un CSV lui-même : toutes les tables regardent leur fichier à la lecture suivante */
	static void ToutRelire() { ++Generation; }

	/** Écrit la ligne dans le CSV (les autres lignes et colonnes ne bougent pas), puis, dans l'éditeur, met la table livrée à jour */
	bool EnregistrerLigne(FName NomLigne, const void* Ligne, FString& Erreur);

#if WITH_EDITOR
	/** Recopie le CSV dans la table livrée et l'enregistre (éditeur seulement) */
	bool MettreAJourTableLivree(FString& Erreur);
#endif

private:
	static inline int32 Generation = 0;
	int32 GenerationLue = 0;
	const TCHAR* CheminAsset;
	const TCHAR* FichierCsv;
	UScriptStruct* (*DonnerStructure)();

#if WITH_EDITOR
	TStrongObjectPtr<UDataTable> CacheCsv;
	FDateTime HorodatageCsv = FDateTime::MinValue();
	/** La taille compte aussi : deux écritures dans le même instant ont la même date mais rarement la même taille */
	int64 TailleCsv = -1;
	/** Le fichier est regardé au plus une fois par seconde : ces tables se lisent à chaque image */
	double ProchainControleS = 0.0;
#endif
};
