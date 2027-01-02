// Le tirage du butin d'un point de fouille, fait par le serveur à la fin d'une fouille (T06a, E8 ; fiche TASKS/T06a-lieux-fouille-butin.md).
// Lignes de Data/Butin.csv du type de lieu et du type de point, dans l'ordre du CSV : chaque ligne selon sa chance ; dans un
// groupe, la première ligne qui sort arrête le groupe ; la colonne quand compare à l'état de la visite (ouverte ou fermée).

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLignesJeu.h"

struct FRandomStream;

/** Une chose tirée : même forme que FHotPointObjetButin, demandé à Core par argent-sac (on passera à celui de Core quand il existera) */
struct FHotPointObjetTire
{
	FName Categorie;
	FName Objet;
	int32 Quantite = 0;
	bool bChaud = true;
};

class APawn;
float BonusButinVille(float TempsEnVilleS);
float ChanceButinVille(const FHotPointLigneButin& Ligne, float Bonus);

/** Tire des lignes données (essais, et TirerButin) */
TArray<FHotPointObjetTire> TirerLignes(const TArray<FHotPointLigneButin>& Lignes, bool bVisiteOuverte, FRandomStream& Hasard, float Bonus = 0.f);

/** Tire le contenu d'un point : lignes de Butin.csv de ce type de lieu et de ce type de point */
TArray<FHotPointObjetTire> TirerButin(FName TypeLieu, FName Objectif, bool bVisiteOuverte, FRandomStream& Hasard, const APawn* Bandit = nullptr);

/** Les pièces (l'argent) d'une liste */
int32 ValeurPiecesFouille(const TArray<FHotPointObjetTire>& Objets);
