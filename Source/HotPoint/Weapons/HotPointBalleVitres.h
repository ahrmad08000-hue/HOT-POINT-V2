// Ce qu'une balle traverse et qui elle touche derrière (27/12, demande du créateur : « tirer à travers les vitres pour toucher ; à travers
// les vitres des voitures, n'importe qui » ; fiche TASKS/POURSUITE-2712.md). Un seul code pour les deux tirs du jeu (joueur : HotPointJoueurPack ;
// policiers IA et ancien personnage : HotPointArmes), sur le serveur seulement.
//   - une vitre (vitrine, fenêtre cassable, porte vitrée) : la balle la casse et continue ;
//   - une voiture : la tôle arrête la balle (portière, capot, toit) ; au-dessus de la ceinture de caisse, c'est du vitrage : elle passe ;
//   - quelqu'un d'assis dans une voiture se touche là où on le voit : la tête et le haut du corps, à son siège.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"

class ACharacter;
class AHotPointVoiture;
class UWorld;

struct HOTPOINT_API FHotPointBalle
{
	using FVitres = TArray<FHitResult, TInlineAllocator<4>>;

	/** Quelqu'un d'assis dans une voiture : du haut de la poitrine à la tête [cm, monde] */
	struct FAssis
	{
		ACharacter* Perso = nullptr;
		AHotPointVoiture* Voiture = nullptr;
		FVector Poitrine = FVector::ZeroVector;
		FVector Tete = FVector::ZeroVector;
	};

	/** Le premier obstacle qui arrête la balle de A à B (faux : rien) ; Vitres : ce qu'elle a traversé avant */
	static bool Trace(const UWorld& Monde, const FVector& A, const FVector& B, const FCollisionQueryParams& Requete, FHitResult& Arret, FVitres* Vitres = nullptr);

	/** Une vitre de la ville (elle casse), une porte vitrée ; pas le vitrage d'une voiture */
	static bool EstVitre(const FHitResult& Touche);

	/** Ceux qui sont assis dans une voiture et que Tireur peut toucher (debout ou à terre : les capsules, comme toujours) */
	static void ListerAssis(const UWorld& Monde, const AActor* Tireur, TArray<FAssis>& Out);

	/** La balle A → B touche-t-elle cet assis, sa voiture décalée de Recul (là où le tireur la voyait) ? */
	static bool ToucheAssis(const FAssis& Qui, const FVector& Recul, const FVector& A, const FVector& B, double RayonBalle, double& Distance, FVector& Point, bool& bTete);

	/** Serveur : la balle est partie : les vitres traversées jusqu'à Fin cassent */
	static void CasserVitres(const FVitres& Vitres, const FVector& A, const FVector& Fin, AActor* Tireur, float PartDeViePct);

	/** Serveur : quelqu'un a été touché au volant : sa voiture et la police le savent */
	static void SignalerAssisTouche(const ACharacter* Victime, AActor* Tireur);

	/** FHitResult::Item d'une balle qui s'arrête sur le chauffeur d'une voiture de la circulation */
	static constexpr int32 Chauffeur = 7707;

	/** Où commence le vitrage d'une voiture, en part de sa hauteur (la ceinture de caisse) */
	static constexpr double PartCeinture = 0.60;
};
