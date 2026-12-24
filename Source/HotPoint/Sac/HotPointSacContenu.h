// Le contenu d'un sac, sans monde ni réseau (S6 ; fiche TASKS/T06s-argent-sac-rangement.md, S1, E1, D-S6-1 à D-S6-5) :
//   - l'argent (billets), sans plafond, hors des emplacements ; la part « chaude » à part (AS1 : la piste lit ArgentChaud) ;
//   - les emplacements (6 au départ) : une pile d'un même objet par emplacement ;
//   - la poche sûre (GD §7.3) : une case à part, hors des 6, pour un objet d'équipement (jamais du butin) ; elle est sur le corps,
//     pas dans le sac : elle ne tombe jamais avec lui.
// Chaque case garde ce qu'il faut pour vivre sans relire le catalogue (valeur tirée au vol, pile, charge, butin ou équipement).
// Le même contenu sert au sac porté (UHotPointSac) et au sac au sol (AHotPointSacAuSol). Le serveur seul le modifie.

#pragma once

#include "CoreMinimal.h"
#include "Acces/HotPointCle.h"
#include "Sac/HotPointSacLignes.h"
#include "HotPointSacContenu.generated.h"

/** Les paliers de charge (D-S6-1) */
namespace HotPointSacPalier
{
	constexpr int32 Leger = 0;
	constexpr int32 Moyen = 1;
	constexpr int32 Lourd = 2;
	constexpr int32 TresLourd = 3;
}

/** Une case du sac : une pile d'un même objet */
USTRUCT()
struct FHotPointCaseSac
{
	GENERATED_BODY()

	UPROPERTY()
	FName Objet;

	UPROPERTY()
	int32 Quantite = 0;

	/** Valeur d'un objet, tirée au vol par le serveur [$] (0 pour l'équipement) */
	UPROPERTY()
	int32 ValeurUnitaire = 0;

	/** Charge d'un objet (catalogue) */
	UPROPERTY()
	float Charge = 0.f;

	/** Combien en tiennent dans la case */
	UPROPERTY()
	int32 Pile = 1;

	/** Du butin (vrai) ou de l'équipement (faux) */
	UPROPERTY()
	bool bButin = true;

	bool EstVide() const { return Objet.IsNone() || Quantite <= 0; }
	int32 Valeur() const { return EstVide() ? 0 : Quantite * ValeurUnitaire; }
	bool operator==(const FHotPointCaseSac& Autre) const
	{
		return Objet == Autre.Objet && Quantite == Autre.Quantite && ValeurUnitaire == Autre.ValeurUnitaire && bButin == Autre.bButin;
	}
};

/** Le contenu d'un sac */
USTRUCT()
struct FHotPointContenuSac
{
	GENERATED_BODY()

	/** L'argent porté [$], sans plafond */
	UPROPERTY()
	int32 Argent = 0;

	/** La part de cet argent volée « chaude » (forcée, alarme) ; le reste est froid (AS1) */
	UPROPERTY()
	int32 ArgentChaud = 0;

	/** Les emplacements occupés (au plus NbEmplacements) */
	UPROPERTY()
	TArray<FHotPointCaseSac> Cases;

	/** Le nombre d'emplacements (6 au départ ; un sac au sol n'a pas de limite : il garde ce qu'on y a mis) */
	UPROPERTY()
	int32 NbEmplacements = 6;

	/** La poche sûre (GD §7.3), hors des emplacements */
	UPROPERTY()
	FHotPointCaseSac PocheSure;

	/** T49 : le trousseau, hors des emplacements ; il tombe et se fait saisir avec le sac, sauf la clé de la poche sûre */
	UPROPERTY()
	TArray<FHotPointCle> Cles;

	/** Les places du trousseau (HotPointCles::Places) ; un sac au sol n'a pas de limite */
	UPROPERTY()
	int32 PlacesCles = MAX_int32;

	// ---- Lecture ----

	bool EstVide() const;

	/** Vrai s'il contient du butin (argent ou objet de valeur) */
	bool ContientButin() const;

	/** Le butin : l'argent et la valeur des objets de butin [$] (la poche sûre ne porte jamais de butin) */
	int32 ValeurButin() const;

	/** La charge (D-S6-1) : argent ÷ 1 000 × charge_par_1000 + charge de chaque objet */
	float Charge(const FHotPointLigneSac& Reglages) const;

	/** Combien d'un objet (cases et poche sûre) */
	int32 Combien(FName Objet) const;

	/** Combien d'emplacements libres */
	int32 EmplacementsLibres() const { return FMath::Max(0, NbEmplacements - Cases.Num()); }

	/** Peut-on ranger au moins un de cet objet (sur sa pile, ou dans un emplacement libre) ? */
	bool PeutRecevoir(FName Objet, int32 Pile) const;

	/** Le palier de charge d'une charge (0 léger à 3 très lourd) */
	static int32 Palier(float Charge, const FHotPointLigneSac& Reglages);

	/** La taille du sac de butin vu de tous (0 : rien ne se voit, jusqu'à butin_visible_min ; puis 1 à 4) */
	static int32 Taille(int32 ValeurButin, const FHotPointLigneSac& Reglages);

	// ---- Écriture (serveur) ----

	/** Ajoute de l'argent (bChaud : volé en forçant ou avec une alarme) */
	void AjouterArgent(int32 Montant, bool bChaud);

	/** Range `Quantite` objets d'une case modèle (piles d'abord, puis emplacements libres) ; renvoie ce qui n'a pas tenu */
	int32 AjouterCase(const FHotPointCaseSac& Modele, int32 Quantite);

	/** Retire jusqu'à `Quantite` d'un objet ; renvoie combien ont été retirés */
	int32 Retirer(FName Objet, int32 Quantite);

	/** Sort tout le butin (argent et objets de butin ; pas la poche sûre) dans un nouveau contenu ; équipement et soins restent */
	FHotPointContenuSac SortirButin();

	/**
	 * Arrestation confirmée (GD §8, §9, décision du créateur du 11/11) : le butin saisi sort (renvoyé) ; `Garde` reçoit ce qu'il garde :
	 * `PartGardeePct` % de l'argent (arrondi en dessous) et de chaque pile d'objets de butin (arrondi en dessous : un objet seul est saisi)
	 * et la poche sûre. Outils et soins (pas du butin, pas des armes) sont saisis aussi ; il ne reste rien dans ce contenu.
	 */
	FHotPointContenuSac SortirPourArrestation(int32 PartGardeePct, FHotPointContenuSac& Garde);

	/** Sort tout (bGarderPocheSure : la poche sûre reste ici) */
	FHotPointContenuSac SortirTout(bool bGarderPocheSure);

	/**
	 * Verse `Source` ici : l'argent entre toujours, les objets selon la place (piles, emplacements libres, poche sûre si elle est vide
	 * ici) ; ce qui ne tient pas reste dans `Source`. Renvoie vrai si quelque chose a bougé.
	 */
	bool Verser(FHotPointContenuSac& Source);

	/** Sort les clés, sauf celle de la poche sûre (bTout : elle aussi) */
	TArray<FHotPointCle> SortirCles(bool bTout);

	void Vider();
};
