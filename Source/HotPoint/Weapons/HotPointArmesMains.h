// T11 (19/12) : comment chaque arme se tient dans les mains du joueur neuf (Data/Armes_Mains.csv ; fiche TASKS/T11-armes-lobby.md).
//
// Le pack FPS a cinq objets d'armes complets (gestes du corps, poses). Les armes sans objet à elles (mitraillette, mitrailleuse)
// prennent l'objet du fusil et son maillage est remplacé, sur chaque écran, par le modèle de leur pack. Une arme qui a sa ligne ici se
// tient, se vend et s'équipe au lobby ; une arme sans ligne reste « bientôt ».

#pragma once

#include "CoreMinimal.h"

struct FHotPointPieceMains
{
	FString Maillage;
	/** L'os du modèle où la pièce se pose ; vide : posée à Place, dans le repère du modèle */
	FName Os;
	FVector Place = FVector::ZeroVector;
};

struct FHotPointArmeMains
{
	/** 0 : arme principale (touche 1), 1 : arme de poing toujours portée (touche 2) */
	int32 Case = 0;
	/** L'objet du pack que le serveur met en main */
	FString Classe;
	/** Le modèle qui remplace celui de l'objet ; vide : l'objet garde le sien */
	FString Corps;
	FVector CorpsPlace = FVector::ZeroVector;
	float Echelle = 1.f;
	TArray<FHotPointPieceMains> Pieces;
	/** La ligne de mire [cm, repère du modèle : Y le canon, Z le haut] ; sans valeur : les organes de visée de l'objet */
	bool bMire = false;
	FVector Hausse = FVector::ZeroVector, Guidon = FVector::ZeroVector;
	bool bBouche = false;
	FVector Bouche = FVector::ZeroVector;
	/** Tenue comme une arme de poing (caméra, recul de l'image, réticule, dessin de la case) */
	bool bPoing = false;
	/** Le geste de tir à la place de celui de l'objet ; le son du coup (vide : il est dans le geste) */
	FString GesteTir, SonTir;
	float SonHauteur = 1.f, SonVolume = 1.f, SonPorteeM = 130.f;
	FString Eclair;
	/** Sa place sur le corps vu de l'extérieur [cm et degrés, repère de l'os ik_hand_gun], ajoutée à celle du pack */
	FVector TenueLieu = FVector::ZeroVector;
	FRotator TenueTour = FRotator::ZeroRotator;
};

namespace HotPointArmesMains
{
	/** La tenue de cette arme ; nulle si le joueur neuf ne sait pas encore la tenir */
	const FHotPointArmeMains* Trouver(FName Arme);
	const TMap<FName, FHotPointArmeMains>& Toutes();
}
