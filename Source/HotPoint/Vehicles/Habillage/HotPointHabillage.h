// L'habillage des voitures jouables (fiche TC1, S2 du 11/11) : les peintures d'usine (Data/Peintures.csv, tirées des 512 peintures
// décrites de PACK_CONDUITE, noms inventés, couleurs interdites hors police retirées) et l'équipement de la police
// (Data/CarrosseriesPolice.csv : livrée, feux, motif, sirènes). Lu sur toutes les machines (les copies peignent la couleur choisie par
// le serveur) ; rien n'est chargé ici (ni maillage ni son) : un serveur dédié peut lire ces tableaux sans rien dessiner.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"
#include "HotPointHabillage.generated.h"

/** Une peinture d'une voiture (une ligne de Data/Peintures.csv) */
struct FHotPointPeinture
{
	/** Nom inventé (« Rouge Braise ») et famille (rouge, noire… : la description d'un signalement, GAME_DESIGN §5) */
	FString Nom;
	FString Famille;
	/** Couleur de la couche de base, linéaire */
	FLinearColor Couleur = FLinearColor::White;
	float Metal = 0.4f;
	float Rugosite = 0.35f;
	/** Rugosité du vernis (ClearCoatRoughness) */
	float RugositeVernis = 0.03f;
	/** Grain de paillettes, 0 à 1 */
	float Paillettes = 0.f;
	/** Livrée de la police (bleu, blanc, banalisée) plutôt que peinture d'usine */
	bool bLivree = false;
};

/** L'équipement d'une voiture de police (une ligne de Data/CarrosseriesPolice.csv) */
struct FHotPointEquipementPolice
{
	/** patrouille (portes blanches), intercepteur (toute bleue), classique (portes blanches), banalisee (sombre, gyrophare posé) */
	FString Livree;
	/** barre, gyrophare_central, gyrophare_magnetique */
	FString Feux;
	FString Motif;
	/** Cadence de clignotement des optiques [Hz] (d'après le motif : simple 2, double 2,5, triple 3, quadruple 3,5, stroboscope 6) */
	float CadenceHz = 2.5f;
	/** Sirènes du pack (wail, yelp…) : renseignement pour la session des sons (S1), qui joue la sirène */
	FString SirenePatrouille;
	FString SirenePoursuite;
	/** Les portes sont peintes de la 2e peinture de la livrée (blanc) : toutes les voitures de police sauf la banalisée (12/11 : caisse noire,
	 *  portes blanches, barre rouge et bleue, comme *ROB RUN*) */
	bool PortesBlanches() const { return Livree != TEXT("banalisee"); }
	/** Le gyrophare n'est posé sur le toit que feux allumés (voiture banalisée) */
	bool GyrophareMagnetique() const { return Feux == TEXT("gyrophare_magnetique"); }
};

/** Ce que le serveur décide de l'habillage d'une voiture, répliqué à tous (2 octets). La sirène et les gyrophares n'y sont pas : un
 *  seul état de sirène, celui de la session des sons (S1, UHotPointSonVoiture ; décision de la coordinatrice du 11/11) */
USTRUCT()
struct FHotPointHabillageVoiture
{
	GENERATED_BODY()

	/** Numéro de la peinture dans les lignes de la voiture (Data/Peintures.csv, colonne n) */
	UPROPERTY()
	uint8 Couleur = 0;

	/** Bits : 1 version préparée (pièces de la planche B) */
	UPROPERTY()
	uint8 Etat = 0;

	bool EstPreparee() const { return (Etat & 1) != 0; }
	void Definir(bool bPreparee) { Etat = bPreparee ? 1 : 0; }
	bool operator==(const FHotPointHabillageVoiture& Autre) const { return Couleur == Autre.Couleur && Etat == Autre.Etat; }
	bool operator!=(const FHotPointHabillageVoiture& Autre) const { return !(*this == Autre); }
};

namespace HotPointHabillage
{
	/** Data/Peintures.csv, Data/CarrosseriesPolice.csv */
	HOTPOINT_API FString CheminPeintures();
	HOTPOINT_API FString CheminPolice();
	/** Les peintures de la voiture Voiture (nom inventé : Volute_Boucle), dans l'ordre de la colonne n ; vide si elle n'en a pas */
	HOTPOINT_API TArray<FHotPointPeinture> Peintures(const FString& Voiture);
	/** L'équipement de police de la voiture Voiture (nom inventé : Kestrane_Vigie) ; faux si ce n'est pas une voiture de police */
	HOTPOINT_API bool Police(const FString& Voiture, FHotPointEquipementPolice& Out);
	/** Relit les deux tableaux (essais, rechargement dans l'éditeur) */
	HOTPOINT_API void Recharger();
	/** Vrai si la couleur est interdite hors police (STYLE.md §4 ; seuils de la fiche TC1 E11 : bleu = teinte 180 à 255°, saturation
	 *  > 0,35 ; orange vif = teinte 15 à 40°, saturation > 0,5), couleur en sRGB */
	HOTPOINT_API bool CouleurInterditeHorsPolice(const FColor& Srgb);
}
