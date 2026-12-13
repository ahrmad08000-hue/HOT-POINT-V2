// TM4 — circulation civile (fiche TASKS/TM4-circulation.md) : les réglages lus dans les CSV de Data/.
//   Data/CirculationReglages.csv  : les chiffres (nom, valeur, texte)
//   Data/CirculationRoutes.csv    : par type de route du plan (Data/VilleNeuve/TypesRoutes.csv) : circulation, vitesse, apparition, sol
//   Data/CirculationVoitures.csv  : les voitures de la circulation (modèle, caisse, masse, essieux)
//   Data/CirculationCouleurs.csv  : les teintes du pack (PACK_CONDUITE Traffic_CarPaint)
//   Data/CirculationSurfaces.csv  : les 38 sols du pack (adhérence sèche et mouillée, rebond)
// C++ pur (aucun UObject) : lu de la même façon sur le serveur et les clients, et par les essais sans monde.

#pragma once

#include "CoreMinimal.h"

/** Un type de route (une ligne de CirculationRoutes.csv, complétée par TypesRoutes.csv) */
struct FHotPointCircTypeRoute
{
	FName Nom;
	bool bCirculation = false;
	float VitesseKmh = 50.f;
	float PoidsApparition = 1.f;
	FName Surface = TEXT("Tarmac");
	/** Depuis TypesRoutes.csv : voies par sens, largeur d'une voie, terre-plein central [m] */
	int32 VoiesParSens = 1;
	float LargeurVoieM = 4.f;
	float TerrePleinM = 0.f;
	bool bSensUnique = false;
};

/** Une voiture de la circulation (une ligne de CirculationVoitures.csv) */
struct FHotPointCircModele
{
	FName Nom;
	FString Modele;
	float LongueurM = 4.5f, LargeurM = 1.8f, HauteurM = 1.45f;
	float MasseKg = 1200.f;
	float EmpattementM = 2.6f, VoieM = 1.5f, RayonRoueM = 0.3f;
	float Poids = 1.f;
	/** « FIXE » : le modèle porte sa couleur ; « COMMUNES » : une teinte commune du pack ; sinon une liste de teintes « A|B|C » */
	FString Teintes;
	FString RoueModele;
	/** La banque de sons du moteur (S1, Content/Sons/Voitures/Banques) */
	FString SonBanque;
};

/** Une teinte (une ligne de CirculationCouleurs.csv), couleur linéaire */
struct FHotPointCircTeinte
{
	FName Nom;
	FLinearColor Couleur = FLinearColor::White;
	bool bCommune = false;
	float Poids = 1.f;
};

/** Un sol (une ligne de CirculationSurfaces.csv) */
struct FHotPointCircSurface
{
	FName Nom;
	float AdherenceSeche = 1.f;
	float AdherenceMouillee = 0.98f;
	float FrottementStatique = 0.f;
	float Rebond = 0.05f;
	int32 TypeSurface = 0;
	bool bRoulable = false;
};

/** Toutes les données de la circulation */
class HOTPOINT_API FHotPointCircDonnees
{
public:
	/** Lit les cinq CSV de Data/ et TypesRoutes.csv ; faux (et Erreur) si un fichier manque ou une colonne attendue est absente */
	bool Charger(const FString& DossierData, FString& Erreur);

	/** Un réglage de CirculationReglages.csv (Defaut s'il manque) */
	float Valeur(FName Nom, float Defaut) const;
	FString Texte(FName Nom) const;

	const FHotPointCircTypeRoute* TypeRoute(FName Nom) const { return Types.Find(Nom); }
	/** L'index d'un sol dans Surfaces (INDEX_NONE s'il n'existe pas) */
	int32 IndexSurface(FName Nom) const;
	/** L'adhérence d'un sol (sec 0 à mouillé 1) ; sol inconnu : 0,9 (pack : sol sans matériau, c_grip_ref C04) */
	float Adherence(int32 IndexSurfaceSol, float Mouille01) const;

	TMap<FName, float> Valeurs;
	TMap<FName, FString> Textes;
	TMap<FName, FHotPointCircTypeRoute> Types;
	TArray<FHotPointCircModele> Modeles;
	TArray<FHotPointCircTeinte> Teintes;
	TArray<FHotPointCircSurface> Surfaces;
};

/** Lecture d'un CSV simple (première ligne = noms des colonnes ; champs entre guillemets permis) */
namespace HotPointCircCsv
{
	HOTPOINT_API bool Lire(const FString& Chemin, TArray<TMap<FString, FString>>& Lignes, FString& Erreur);
	HOTPOINT_API void DecouperLigne(const FString& Ligne, TArray<FString>& Champs);
	HOTPOINT_API float Nombre(const TMap<FString, FString>& Ligne, const TCHAR* Colonne, float Defaut);
	HOTPOINT_API FString Champ(const TMap<FString, FString>& Ligne, const TCHAR* Colonne);
}
