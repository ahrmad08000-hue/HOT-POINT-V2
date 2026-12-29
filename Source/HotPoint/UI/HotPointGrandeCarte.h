// T89 (24/12, demande du créateur : « le nom des structures doit être visible sur la carte, pas sur l'écran du joueur, comme dans
// ARC Raiders ») : la carte de la ville, touche M, sans pause. Ici, ses données et la place des noms ; le dessin est dans
// UI/HotPointPageCarte.inl, l'ouverture dans UI/HotPointInterfaceJeu.cpp.
// Données : Data/VilleNeuve/Lieux_VilleNeuve.csv (places), Data/Interface/CarteLieux.csv (nom, rang, camp, teinte),
// Data/VilleNeuve/Quartiers.csv.

#pragma once

#include "CoreMinimal.h"

struct FHotPointLieuCarte
{
	FName Lieu;
	FString Nom;
	/** Dans le monde [cm] : X au nord, Y à l'est */
	FVector2D Place = FVector2D::ZeroVector;
	/** 1 : grand coup ou repère de la ville ; 2 : lieu utile ; 3 : petit commerce */
	int32 Rang = 3;
	/** Montré aux voleurs seulement (planques) */
	bool bVoleurSeul = false;
	/** OR : à braquer ; BLEU : police ; VERT : refuge ; BLANC : le reste */
	FName Teinte;
};

/** Un nom à poser près de son point ; l'appelant donne Point et Taille, Placer donne Coin */
struct FHotPointNomCarte
{
	FVector2f Point = FVector2f::ZeroVector;
	FVector2f Taille = FVector2f::ZeroVector;
	/** Coin en haut à gauche */
	FVector2f Coin = FVector2f::ZeroVector;
	/** Du point au nom */
	float Ecart = 8.f;
	/** Le nom se pose sur le point (quartier) au lieu d'à côté */
	bool bCentre = false;
	/** Part de sa surface recouverte par d'autres noms (0 : lisible) */
	float Recouvert = 0.f;
	bool bLisible = true;
};

namespace HotPointGrandeCarte
{
	const TArray<FHotPointLieuCarte>& Lieux();
	/** Nom du quartier et centre de sa surface [cm] */
	const TArray<TPair<FString, FVector2D>>& Quartiers();
	/** La part de l'image de la ville qui est montrée (0 à 1) : la ville, sans la campagne ni la mer autour */
	FBox2f Fenetre();
	FBox2f Cadre(FVector2f Ecran);
	/** L'ancre est une position normalisée dans le cadre. Décalage en fraction du cadre. */
	FBox2f Naviguer(FBox2f Vue, FVector2f Ancre, float Crans, FVector2f Decalage);
	FVector2D DansVille(FVector2f UV, FVector2D OrigineCm, double CoteCm);
	/** Un point du monde dans l'image de la ville (0 à 1), le nord en haut */
	FVector2f DansImage(const FVector2D& PlaceCm, const FVector2D& OrigineCm, double CoteCm);
	/** Range les noms, le plus important d'abord, sans que l'un couvre l'autre ; ils restent dans le cadre */
	void Placer(TArray<FHotPointNomCarte>& Noms, const FBox2f& Cadre);
	void Recharger();
}
