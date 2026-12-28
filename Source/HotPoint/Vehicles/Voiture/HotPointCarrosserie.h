// Les carrosseries 3D des 20 voitures choisies par le créateur : une ligne par voiture du paquet dans Data/Carrosseries.csv, le maillage
// dans /Game/Vehicules/Carrosseries/NN_Nom/. Faites par TRELLIS à partir des images du créateur, nettoyées dans Blender (méthode et
// limites : D:\Maestro\Selection_Voitures\Design\3d\LISEZMOI.md). Leur repère est celui de DVK_CarGeometry.csv : X vers l'avant, Y vers
// la droite, les essieux à FrontAxleXCm / RearAxleXCm, le centre des roues à WheelCenterZCm au-dessus du sol (Z = 0) ; sans les roues
// (le jeu dessine et braque les siennes), passages de roue découpés et fermés au fond.
#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

struct FHotPointCarrosserie
{
	/** Le maillage (StaticMesh) */
	FSoftObjectPath Maillage;
	/** Le camp du dessin : police ou bandit */
	FString Camp;
	/** Le repère du maillage, recopié de DVK_CarGeometry.csv quand il a été fait : pour le poser sur d'autres roues (conduite neuve) */
	float EssieuAvantCm = 0.f;
	float EssieuArriereCm = 0.f;
	float VoieAvantCm = 0.f;
	float CentreRoueZCm = 0.f;
	/** TC1 (S2, 11/11) : le nom inventé (Volute_Boucle : ses peintures dans Data/Peintures.csv) et la voiture détaillée de MODELES_3D
	 *  (ensemble visuel DA_<Nom>, UDVKCarVisualSet) ; vide : la carrosserie simple reste */
	FString Nom;
	FSoftObjectPath Modele3D;

	/** Rue : type de place et roue avant gauche du modèle léger, à retourner côté droit. */
	FName TypeGaree;
	FSoftObjectPath MaillageRoue;
	/** Peinture des modèles légers au stationnement et après activation. */
	FLinearColor LaqueRue = FLinearColor::Transparent;
};

namespace HotPointCarrosserie
{
	/** Data/CarrosseriesLegeres.csv, par ligne DVK. Séparé de Toutes car quatre lignes servent aussi à une civile détaillée. */
	HOTPOINT_API const TMap<FName, FHotPointCarrosserie>& Legeres();
	/** Data/Carrosseries.csv */
	HOTPOINT_API FString CheminCsv();
	/** Data/CarrosseriesRares.csv (TC1 E19, 11/11) : les voitures rares, mêmes colonnes, camp « rare », voiture détaillée seulement */
	HOTPOINT_API FString CheminRares();
	/** La carrosserie de la voiture Ligne (nom du paquet, ex. car_039) ; faux si elle n'en a pas ou si le tableau est illisible */
	HOTPOINT_API bool Trouver(FName Ligne, FHotPointCarrosserie& Out);
	/** Toutes les lignes des deux tableaux (nom du paquet → carrosserie ; plus POLICE et BANDIT, voir Pour) */
	HOTPOINT_API TMap<FName, FHotPointCarrosserie> Toutes();
	/**
	 * La carrosserie d'une voiture de la conduite neuve : celle de sa voiture du paquet Ligne, sauf si la voiture est de police ou de
	 * bandits (Camp « police » / « bandit ») et que ce dessin est de l'autre camp ou manque : alors celle de la ligne POLICE ou BANDIT
	 * du tableau (les IA d'essai roulent toutes avec la voiture du départ ; sans ça, police et bandits se ressembleraient). Faux si rien.
	 */
	HOTPOINT_API bool Pour(FName Ligne, const FString& Camp, FHotPointCarrosserie& Out);
	/**
	 * La carrosserie C posée sur les roues de la conduite neuve : ses attaches à ±DemiEmpattementCm (X) et ±DemiVoieCm (Y), le centre de
	 * ses roues au repos à CentreRoueReposZCm du centre de la boîte. Mise à l'échelle de l'empattement ; la voie suit à ±10 % au plus.
	 * Lieu et Echelle : par rapport à la boîte. Faux si le repère de C est vide.
	 */
	/** 27/12 : une valeur de Data/VoituresDeRue.csv (taille des voitures de rue, part de décor, durées du vol) */
	HOTPOINT_API float ReglageRue(FName Nom, float ParDefaut);

	HOTPOINT_API bool PlacementPoursuite(const FHotPointCarrosserie& C, double DemiEmpattementCm, double DemiVoieCm, double CentreRoueReposZCm,
		FVector& Lieu, FVector& Echelle);
}
