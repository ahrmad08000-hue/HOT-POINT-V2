// Les assets du pack Content/YI_Luggage utilisés par le sac (S6, D-S6-7 à D-S6-9) : chargés par leur chemin, une fois, au premier
// usage, chez chaque machine qui affiche ou joue quelque chose (jamais nécessaire au serveur dédié pour décider).
// Assets du créateur : on les intègre seulement (AGENTS.md §7 ; aucun essai de ses assets : règle du créateur du 11/11, 16 h).
// Cuisson : /Game/YI_Luggage/Meshes, Materials, Textures, Sounds, Particles à ajouter à DirectoriesToAlwaysCook (demande à la coordinatrice).

#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class USkeletalMesh;
class UMaterialInterface;
class USoundBase;
class USoundAttenuation;
class UParticleSystem;
class USceneComponent;
class USkeletalMeshComponent;

/** Les modèles d'un sac (D-S6-7, D-S6-8) */
enum class EHotPointModeleSac : uint8
{
	SacADos01,     // sac à dos du voleur
	SacADos02,     // sac à dos du policier
	SacSport01,    // sac de butin, tailles 1 et 2
	SacSport02,    // sac de butin, tailles 3 et 4
	SacAMain02     // sac à main des civils
};

/** Les sons du pack (Sounds/Luggage_B/CUE) */
enum class EHotPointSonSac : uint8
{
	FermetureOuverte,   // CUE_ZipperOpen : on retire du sac (poser, butin sorti)
	FermetureFermee,    // CUE_ZipperClosed : on ajoute au sac (fouille, vol, ramassage)
	SacOuvert,          // CUE_LuggageOpen : on ouvre un sac au sol (ramasser)
	SacFerme,           // CUE_LuggageClose : saisi par la police
	Chute,              // CUE_Collision_Suitcase : un sac tombe ou atterrit
	ChuteSacAMain,      // CUE_Collision_Handbag
	SacAMainOuvert,     // CUE_HandbagOpen : vidé en douce, ou arraché et fouillé
	SacAMainFerme       // CUE_HandbagClosed : le sac à main jeté se referme… et disparaît
};

/** Les particules du pack (Cascade : Particles/Master) */
enum class EHotPointEffetSac : uint8
{
	Nuage,        // P_LuggagePoof : un sac part aux scellés (5 min au sol, eau)
	PetitNuage,   // P_LuggagePoof_Mini : saisi par la police, sac à main arraché ou disparu
	Poussiere     // P_Smoke, en petit : un sac tombe lourdement (voleur mis à terre)
};

namespace HotPointSacModeles
{
	UStaticMesh* Statique(EHotPointModeleSac Modele, bool bOuvert);
	USkeletalMesh* Squelettique(EHotPointModeleSac Modele);
	UMaterialInterface* Matiere(bool bAbime);
	USoundBase* Son(EHotPointSonSac Son);

	/** L'atténuation du pack (SA_Luggage), donnée à tous les sons du sac pour qu'ils restent dans le monde */
	USoundAttenuation* Attenuation();
	UParticleSystem* Effet(EHotPointEffetSac Effet);

	/** Les chemins de tout ce qui est utilisé (essai des assets) */
	TArray<FString> TousLesChemins();

	/** Joue un son du pack à un endroit (rien sur un serveur dédié) */
	void JouerSon(const UObject* Contexte, EHotPointSonSac Son, const FVector& Ou, float Volume = 1.f);

	/**
	 * Accroche `Objet` au corps d'un personnage : `DansCorps` est la place voulue dans l'espace du corps, en pose de référence
	 * (FAnimationRuntime::GetComponentSpaceTransformRefPose, AnimationRuntime.h l.705) ; elle est changée en place relative à l'os
	 * `Os`, que l'objet suit ensuite dans toutes les animations. Sans l'os : accroché au corps lui-même.
	 */
	void Accrocher(USceneComponent* Objet, USkeletalMeshComponent* Corps, FName Os, const FTransform& DansCorps);

	/** Fait un effet du pack à un endroit (rien sur un serveur dédié) */
	void FaireEffet(const UObject* Contexte, EHotPointEffetSac Effet, const FVector& Ou, float Echelle = 1.f);
}
