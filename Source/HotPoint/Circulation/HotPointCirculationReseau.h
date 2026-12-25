// TM4 — circulation civile : le réseau des voies, construit depuis le plan des routes de la carte
// (Data/VilleNeuve/Graphe_VilleNeuve.json, écrit par Tools/ville_neuve/plan.py : noeuds = carrefours et raccords, arêtes = morceaux de
// tronçon, tronçons = lignes de points tous les 10 m ; repère x nord, y est, z haut, en mètres = unités d'Unreal / 100).
//
// Méthode (fiche TASKS/TM4-circulation.md, étude §1) : un graphe de voies orientées comme les « path nodes » des jeux en monde ouvert
// (GTA) ou les voies de ZoneGraph (City Sample), mais construit à l'exécution depuis notre propre plan : aucune donnée à poser à la main
// dans la carte. Conduite à droite. Pour chaque arête : des voies dans chaque sens (une seule direction sur un sens unique), décalées à
// droite du sens de marche ; coupées à la ligne d'arrêt de chaque carrefour ; reliées dans le carrefour par des « raccords » (courbes de
// Bézier) : tout droit de chaque voie, à droite depuis la voie de droite, à gauche depuis la voie de gauche ; jamais de demi-tour. Les
// raccords qui se coupent ou finissent sur la même voie sont « en conflit » : un seul à la fois (réservation, voir la simulation).
// Les carrefours qui ont un feu sur la carte (Mobilier_VilleNeuve.csv, type FEU) ont des phases : approches opposées ensemble.
// Le même réseau est construit sur le serveur et sur chaque client (même fichier, même ordre) : un numéro de voie suffit à le dire.
// C++ pur (aucun UObject) : essayé sans monde (HotPoint.TM4.Reseau.*).

#pragma once

#include "CoreMinimal.h"

class FHotPointCircDonnees;

/** Une voie (ou un raccord dans un carrefour), dans le sens de marche */
struct FHotPointCircVoie
{
	/** Points de la voie dans le monde [cm], tous les ~2,5 m (raccords : 10 points) */
	TArray<FVector> Points;
	/** Abscisse de chaque point depuis le début [cm] */
	TArray<float> S;
	/** Rayon de courbure à chaque point [cm] (1e8 : tout droit) */
	TArray<float> Rayon;
	float Longueur = 0.f;
	/** Vitesse permise [cm/s] */
	float VitesseMax = 1389.f;
	/** Largeur de la voie [cm] */
	float Largeur = 400.f;
	/** L'arête du plan (INDEX_NONE pour un raccord) */
	int32 Arete = INDEX_NONE;
	/** Le carrefour : celui du raccord, ou celui où la voie se termine (INDEX_NONE : simple raccord de deux tronçons) */
	int32 Carrefour = INDEX_NONE;
	/** Le noeud du plan au bout de la voie */
	int32 NoeudFin = INDEX_NONE;
	int32 NoeudDebut = INDEX_NONE;
	/** Approche du carrefour (voies qui y entrent et leurs raccords) : sa phase de feux */
	int32 Phase = INDEX_NONE;
	/** Recul de la ligne d'arrêt [cm] : un raccord du carrefour (d'un autre noeud de la grappe) passe sur la fin de la voie */
	float ReculLigne = 0.f;
	/** Rang depuis la droite (0 = la voie de droite) et nombre de voies de ce sens */
	int32 Rang = 0;
	int32 NbVoiesSens = 1;
	/** Le type de route (index dans FHotPointCirculationReseau::NomsTypes) et le sol (index dans FHotPointCircDonnees::Surfaces) */
	int32 TypeRoute = 0;
	int32 Surface = INDEX_NONE;
	bool bRaccord = false;
	/** Raccord : 0 tout droit, 1 à droite, -1 à gauche */
	int32 Virage = 0;
	/** Raccord : de combien son milieu sort de la chaussée du plan [cm] (0 : jamais ; 08.15, la police ne passe pas par les pires) */
	float HorsChaussee = 0.f;
	TArray<int32> Suivantes;
	TArray<int32> Precedentes;
	/** Raccords : les autres raccords du même carrefour en conflit avec celui-ci */
	TArray<int32> Conflits;
	/** Voies voisines du même sens sur la même arête (gauche, droite ; INDEX_NONE si aucune) et la voie d'en face la plus proche */
	int32 VoisineGauche = INDEX_NONE;
	int32 VoisineDroite = INDEX_NONE;
	int32 EnFace = INDEX_NONE;
	/** Poids d'apparition (type de route x longueur) */
	float PoidsApparition = 0.f;
};

/** Un carrefour du plan (noeud de degré 3 ou plus) */
struct FHotPointCircCarrefour
{
	int32 Noeud = INDEX_NONE;
	FVector Centre = FVector::ZeroVector;
	bool bFeux = false;
	int32 NbPhases = 0;
	/** Décalage du cycle des feux [s] (tiré du numéro du carrefour : le même sur toutes les machines) */
	float Decalage = 0.f;
	TArray<int32> Raccords;
};

/** Couleur d'un feu pour une approche */
enum class EHotPointCircFeu : uint8 { Vert, Jaune, Rouge };

class HOTPOINT_API FHotPointCirculationReseau
{
public:
	/**
	 * Construit le réseau. Json : le texte de Graphe_VilleNeuve.json ; Feux : la place des feux de la carte [cm] (vide : aucun feu).
	 * Faux (et Erreur) si le plan est illisible ou ne donne aucune voie.
	 */
	bool Construire(const FString& Json, const FHotPointCircDonnees& Donnees, const TArray<FVector>& Feux, FString& Erreur);

	/** Lit Graphe_VilleNeuve.json et la place des feux (Mobilier_VilleNeuve.csv) dans DossierData, puis construit */
	bool ConstruireDepuisDossier(const FString& DossierData, const FHotPointCircDonnees& Donnees, FString& Erreur);

	int32 NbVoies() const { return Voies.Num(); }
	const FHotPointCircVoie& Voie(int32 Index) const { return Voies[Index]; }
	bool EstValide() const { return Voies.Num() > 0; }

	/** Point et direction (unitaire, dans le sens de marche) à l'abscisse S [cm] de la voie, décalé de Decalage [cm] vers la droite */
	void Position(int32 IndexVoie, float S, float Decalage, FVector& Lieu, FVector& Direction) const;
	/** Le plus petit rayon de courbure [cm] entre S et S + Distance sur la voie */
	float RayonMin(int32 IndexVoie, float S, float Distance) const;
	/**
	 * La voie la plus proche de Lieu (à moins de RayonMaxCm, dans le plan ; à moins de 4 m en hauteur) ; si Direction n'est pas nulle,
	 * seulement une voie dont le sens est à moins de 60° de Direction. VoieOut, SOut (abscisse), DecalageOut (vers la droite, cm).
	 */
	bool Projeter(const FVector& Lieu, float RayonMaxCm, int32& VoieOut, float& SOut, float& DecalageOut,
		const FVector& Direction = FVector::ZeroVector) const;

	/** La couleur du feu pour la voie qui entre dans un carrefour à feux (vert si le carrefour n'a pas de feu), à l'instant Temps [s] */
	EHotPointCircFeu Feu(int32 IndexVoie, double Temps, float VertS, float JauneS, float DegagementS) const;

	TArray<FHotPointCircVoie> Voies;
	TArray<FHotPointCircCarrefour> Carrefours;
	TArray<FName> NomsTypes;
	/** Les feux de la carte (Mobilier_VilleNeuve.csv, type FEU) : pied [cm] et lacet [deg] */
	TArray<FVector> FeuxLieux;
	TArray<float> FeuxLacets;
	/** Les voies où une voiture peut apparaître (pas les raccords), et la somme de leurs poids */
	TArray<int32> VoiesApparition;
	float PoidsTotal = 0.f;
	/** Contrôles de construction (essais) : noeuds du plan, arêtes roulables, voies sans suite, raccords en conflit */
	int32 NbNoeuds = 0;
	int32 NbAretesRoulables = 0;
	int32 NbVoiesSansSuite = 0;
	/** Empreinte du réseau (nombre de voies, suites, longueurs au mètre) : la même sur le serveur et les clients, sinon repli */
	uint32 Empreinte = 0;

private:
	/** Grille des segments de voies (cases de 40 m) pour Projeter */
	TMap<FIntPoint, TArray<FIntPoint>> Grille;
	static constexpr float CaseCm = 4000.f;
	void RemplirGrille();
	static void Echantillonner(FHotPointCircVoie& Voie);
};
