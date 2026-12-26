// Les lieux posés d'une carte, leurs repères et la règle « dedans » (T06a, E1, E2, E11 ; fiche TASKS/T06a-lieux-fouille-butin.md).
// Fonctions pures du module Data : Crime/Lieux s'en sert pour poser les lieux, et Weapons (EstDehors), Prison et Heat peuvent
// les appeler sans dépendre de Crime (ARCHITECTURE.md §2, point 4).
//
// Repère d'un lieu (repère commun des intérieurs, TASKS/TM3i-interieurs.md §3) : origine au centre du sol, x vers la façade
// (le sens du lacet), y vers la droite en regardant la rue depuis l'intérieur, z en haut. Positions en centimètres.
// Sources : Data/Lieux.csv (+ Data/VilleNeuve/Lieux_VilleNeuve.csv pour la ville neuve), Data/Reperes_Gris.csv,
// Data/Interieurs/Reperes_Interieurs.csv, Data/Interieurs/Volumes_Interieurs.csv.

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLignesLieux.h"

class UWorld;

DECLARE_LOG_CATEGORY_EXTERN(LogHotPointLieux, Log, All);

namespace HotPointLieuxGeometrie
{
	/** Un repère d'un lieu : un objectif, la place d'un employé, un dispositif… */
	struct FHotPointRepere
	{
		FName Nom;
		FVector PositionCm = FVector::ZeroVector;
		float LacetDeg = 0.f;
	};

	/** Un lieu prêt à poser : sa ligne, son type, son repère dans le monde et sa taille (x longueur, y largeur, z hauteur effective) */
	struct FHotPointLieuPose
	{
		FName Nom;
		FHotPointLigneLieu Ligne;
		FHotPointLigneTypeLieu Type;
		FTransform Repere;
		FVector TailleCm = FVector::ZeroVector;
	};

	/** Une boîte « dedans » d'un intérieur (Volumes_Interieurs.csv, dedans = 1), dans le repère du lieu */
	struct FHotPointBoiteVolume
	{
		FName Boite;
		FTransform Repere;
		FVector TailleCm = FVector::ZeroVector;
	};

	/** Le type d'objectif d'un repère : RESERVE_2 → RESERVE, CAISSE_1 → CAISSE ; un suffixe qui n'est pas un nombre reste (COFFRE_BUREAU) */
	FName TypeDuRepere(FName NomRepere);

	/** Les repères d'un lieu dans un texte CSV au format lieu,type_lieu,nom,x_m,y_m,z_m,lacet_deg,notes (guillemets permis) */
	TArray<FHotPointRepere> LireReperes(const FString& TexteCsv, FName NomLieu);

	/** Les repères d'un lieu : Data/Reperes_Gris.csv, puis Data/Interieurs/Reperes_Interieurs.csv */
	TArray<FHotPointRepere> Reperes(FName NomLieu);

	/** Fait la pose d'une ligne de Lieux.csv ; faux (et la raison) si le type est inconnu ou la taille nulle (sauf lieu porteur) */
	bool PoserLigne(FName Nom, const FHotPointLigneLieu& Ligne, FHotPointLieuPose& PoseOut, FString& RaisonOut);

	/** Les lieux d'une carte (NomCarte peut porter le préfixe des parties dans l'éditeur : comparaison par la fin du nom) ; une ligne invalide est écrite dans LogHotPointLieux et écartée */
	TArray<FHotPointLieuPose> LieuxDeLaCarte(const FString& NomCarte);

	/** Vrai si la position est dans la boîte du lieu (au-dessus du toit : dehors) */
	bool EstDansPose(const FHotPointLieuPose& Pose, const FVector& PositionMonde);

	/** Les boîtes dedans = 1 d'un lieu dans un texte CSV au format de Volumes_Interieurs.csv */
	TArray<FHotPointBoiteVolume> LireVolumes(const FString& TexteCsv, FName NomLieu);

	/** Les boîtes d'un lieu dont le nom commence par ce préfixe, dedans = 0 comprises (zones de la cathédrale : PRIVEE_, COFFRES_) */
	TArray<FHotPointBoiteVolume> Boites(FName NomLieu, const TCHAR* Prefixe);

	/** Vrai si la position est dans une des boîtes (repère du lieu) */
	bool EstDansVolumes(const FHotPointLieuPose& Pose, const TArray<FHotPointBoiteVolume>& Volumes, const FVector& PositionMonde);

	/** Le lieu qui contient la position (ses boîtes « dedans » s'il en a, sinon sa boîte) */
	bool LieuA(const FString& NomCarte, const FVector& PositionMonde, FHotPointLieuPose& LieuOut);
	bool EstDedans(const FString& NomCarte, const FVector& PositionMonde);

	/** Mêmes fonctions pour le monde en cours (UWorld::GetMapName) */
	bool LieuA(const UWorld* Monde, const FVector& PositionMonde, FHotPointLieuPose& LieuOut);
	bool EstDedans(const UWorld* Monde, const FVector& PositionMonde);
}
