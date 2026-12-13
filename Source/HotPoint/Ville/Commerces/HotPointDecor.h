// Le mobilier d'un lieu (commerce, banque) d'après Commerces_Mobilier.csv ou Banque_Mobilier.csv : posé par chaque machine (rien
// n'est envoyé), dans le repère du lieu, un maillage tiré par lieu (le même partout). Chaque objet est calé par sa boîte : le bas
// au sol de la place, centré, mis à l'échelle de taille_m s'il le faut (on n'ouvre pas les packs du créateur : on les mesure en
// jeu, UStaticMesh::GetBoundingBox, StaticMesh.h l.2204). Les répétitions (rangées de produits) sont des instances d'un seul
// composant (InstancedStaticMeshComponent.h l.271 et l.275) : une seule commande de dessin par rangée.

#pragma once

#include "CoreMinimal.h"
#include "Ville/Commerces/HotPointVilleLignes.h"

class AActor;
class AHotPointLieu;
class UStaticMeshComponent;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMesh;
class UPointLightComponent;

namespace HotPointDecor
{
	struct FConstruit
	{
		/** Visibles seulement commerce ouvert (quand = JOUR) ou fermé (quand = NUIT) */
		TArray<TObjectPtr<UPrimitiveComponent>> Jour;
		TArray<TObjectPtr<UPrimitiveComponent>> Nuit;
		TArray<TObjectPtr<UPrimitiveComponent>> Tous;
		/** Ceux qui bloquent (collision = 1) : seuls ceux-là reprennent leur collision quand ils réapparaissent */
		TSet<UPrimitiveComponent*> Bloquants;
		int32 Objets = 0;
		int32 Manquants = 0;
	};

	/**
	 * Le décor (rôle DECOR) des lignes, sous Racine (placée au repère du lieu). bProduits : les rangées d'articles (rôle PRODUITS), à
	 * appeler un peu plus tard (les étagères doivent être dans la scène physique) : chaque article est posé par un rayon tracé vers le
	 * bas sur la géométrie exacte de ce qui est dessous (étagère, comptoir : World.h l.2161, bTraceComplex) ; rien dessous à moins de
	 * pas_z_m (ou 0,5 m) : l'article n'est pas posé (jamais d'objet qui flotte).
	 */
	void Construire(AActor* Proprietaire, USceneComponent* Racine, const FVector& TailleLieuCm, const TArray<FHotPointLigneMobilier>& Lignes,
		FName Graine, FConstruit& Out, bool bProduits = false);

	/** La transformation (dans le repère du lieu) qui pose le maillage par sa boîte à cette place, tourné de LacetDeg, à la taille voulue */
	FTransform Calage(const UStaticMesh* Maillage, const FVector& Place, float LacetDeg, float TailleM);

	/**
	 * Habille les objectifs de la fouille d'un lieu (caisse, coffre, stock…) par les maillages des lignes HABIT_<TYPE> et cache leur
	 * cube gris. Faux tant que tous les objectifs du lieu ne sont pas reçus par cette machine (pertinence) : à rappeler plus tard.
	 */
	bool HabillerObjectifs(AActor* Proprietaire, USceneComponent* Parent, const AHotPointLieu* Lieu, const TArray<FHotPointLigneMobilier>& Mobilier,
		TArray<TObjectPtr<UStaticMeshComponent>>& Out);

	/** Le kit d'un pack posé tel quel (Commerces_Kit.csv) : ses composants, et ceux qui disparaissent avec leur objectif */
	struct FKit
	{
		/** CONTENU_<TYPE> → ses composants : cachés quand tous les objectifs de ce type du lieu sont vidés */
		TMap<FName, TArray<TObjectPtr<UPrimitiveComponent>>> Contenus;
		TArray<TObjectPtr<UPrimitiveComponent>> Tous;
		TArray<TObjectPtr<UPointLightComponent>> Lumieres;
		int32 Instances = 0;
		int32 Manquants = 0;
		/** PORTE_OUVERTE : maillages des portes du bâtiment du pack (posé par la carte) à ouvrir ; vrai quand c'est fait */
		TArray<FString> PortesAOuvrir;
		bool bPortesOuvertes = false;
		/** SANS_COLLISION_PION : maillages du bâtiment de la carte qui ne bloquent plus les personnages (les MUR_INVISIBLE les remplacent) */
		TArray<FString> SansCollisionPion;
		/** MUR_INVISIBLE : boîtes qui bloquent seulement les personnages (murs du bâtiment, avec le trou des portes) */
		TArray<TObjectPtr<UPrimitiveComponent>> MursInvisibles;
	};

	/**
	 * Pose les lignes du kit sous Racine (au repère du lieu) : un composant par objet (le moteur regroupe les dessins), noms
	 * stables (les mêmes sur chaque machine). bVisuels faux (serveur dédié) : seulement ce qui bloque (meubles), ni petits objets
	 * ni lumières. Les lumières ne font pas d'ombre (la scène du pack en ombres de cube fait planter le pilote, 13/11).
	 */
	void ConstruireKit(AActor* Proprietaire, USceneComponent* Racine, const TArray<FHotPointLigneKit>& Lignes, bool bVisuels, FKit& Out);

	/**
	 * Ouvre les portes du bâtiment du pack posé par la carte autour du lieu (lignes PORTE_OUVERTE : le composant de ce maillage est
	 * caché et laisse passer ; lignes SANS_COLLISION_PION : il ne bloque plus les personnages, il arrête toujours balles et caméra),
	 * chez chaque machine. Faux tant que le bâtiment n'est pas chargé (cellules du monde) : à rappeler.
	 */
	bool OuvrirPortes(USceneComponent* Racine, FKit& Kit);

	/** Cache les CONTENU_<TYPE> dont aucun objectif de ce type du lieu n'est plein (entamé ou vidé) (état envoyé par le serveur), montre les autres */
	void MontrerContenus(const FKit& Kit, const AHotPointLieu* Lieu);

	/** Montre le décor de jour ou de nuit */
	void Montrer(const FConstruit& Decor, bool bOuvert);
}
