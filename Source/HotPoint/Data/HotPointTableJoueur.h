// Accès à la table du joueur : Data/Joueur.csv (source de vérité), importé dans /Game/Joueur/DT_Joueur.

#pragma once

#include "CoreMinimal.h"
#include "HotPointLigneJoueur.h"

namespace HotPointTableJoueur
{
	/** Nom de l'unique ligne */
	inline FName NomLigne() { return TEXT("JOUEUR"); }

	const TCHAR* CheminTable();
	FString CheminCsv();

	/** La ligne du joueur ; renvoie faux (et écrit dans le journal) si elle manque */
	bool Trouver(FHotPointLigneJoueur& LigneOut);

	/** Écrit la ligne dans Data/Joueur.csv et met la table livrée à jour (outils de réglage) */
	bool Enregistrer(const FHotPointLigneJoueur& Ligne, FString& Erreur);

#if WITH_EDITOR
	bool MettreAJourTableLivree(FString& Erreur);
#endif
}
