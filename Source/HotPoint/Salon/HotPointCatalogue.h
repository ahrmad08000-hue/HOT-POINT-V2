// T14 (20/12) : le catalogue de tous les objets du GDD (fiche TASKS/T14-catalogue-objets.md ; règles : Docs/GDD-COMPLET/03 et 10).
// Data/Catalogue/ décrit aussi ce qui n'est PAS encore en jeu. Une tâche qui construit un objet lit ses chiffres ici, crée sa ligne dans la
// table vivante (Armes.csv, SacObjets.csv…), passe l'objet à « JEU » et sa ligne de Data/Boutique.csv à « pret = 1 ».
//   Objets    : identité, famille, niveau, tâche qui le construit, ou table vivante s'il est déjà en jeu
//   Chiffres  : objet, clé, valeur (une ligne par chiffre)
//   Usages    : usage, détournements, trace, matière (document 10)
//   Matieres, Demontage, Recettes, Armes (mêmes colonnes que Data/Armes.csv)

#pragma once

#include "CoreMinimal.h"

namespace HotPointCatalogue
{
	struct FObjet
	{
		FName Nom, Famille;
		FString NomAffiche, Effet;
		int32 Niveau = 1;
		bool bEnJeu = false;
		/** En jeu : la table vivante de Data/ et sa ligne (vide : la table règle l'objet sans ligne à son nom) */
		FString TableJeu;
		FName LigneJeu;
		/** Pas encore en jeu : la tâche qui le construit */
		FString Tache;
		bool bModele3D = false;
		TMap<FName, float> Chiffres;
		FString Usage, Detournements, Trace;
		FName Matiere;
		/** Unités de matière au démontage ; 0 : ne se démonte pas */
		int32 Unites = 0;
	};

	struct FRecette
	{
		FName Nom;
		FString NomAffiche;
		/** Objets ou matières, avec leur nombre */
		TMap<FName, int32> Ingredients;
		/** L'objet du catalogue obtenu (vide : un objet propre à la recette) */
		FName Donne;
		TMap<FName, float> Chiffres;
	};

	const TMap<FName, FObjet>& Objets();
	const FObjet* Trouver(FName Nom);
	/** Le chiffre d'un objet ; ParDefaut s'il n'en a pas */
	float Chiffre(FName Objet, FName Cle, float ParDefaut = 0.f);
	const TMap<FName, FRecette>& Recettes();
	/** Les unités de matière d'un objet de cette valeur */
	int32 UnitesPour(int32 ValeurDollars);
	void Recharger();

	/** Les incohérences du catalogue, de la boutique et des tables vivantes (essai HotPoint.T14) ; vide : tout est juste */
	void Verifier(TArray<FString>& Erreurs);
}
