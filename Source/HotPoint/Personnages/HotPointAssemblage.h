// Personnalisation des joueurs (TP1) : construire les pièces d'un personnage chez un client.
//
// Méthode (TASKS/TP1-methode-personnalisation.md, étape 2) : le mannequin du personnage (GetMesh) reste le corps « meneur » :
// il porte l'animation, il n'est plus dessiné. Chaque pièce (tête, torse, haut, bas…) est un Skeletal Mesh qui recopie sa pose
// (SetLeaderPoseComponent : os appariés par leur nom, SkinnedMeshComponent.cpp:3485-3498). La peau passe par la Custom Primitive
// Data (cases 0-2 teinte, 3 mélange clair/foncé), la corpulence par deux morphs posés sur le meneur et recopiés par le moteur sur
// chaque pièce qui a un morph du même nom (SkeletalMeshComponent.cpp:2501-2507).
// Rien n'est construit sur un serveur dédié (comme Lyra) : il n'a pas d'écran ; le meneur y reste pour les zones de tir.
// Les fonctions prennent un corps meneur quelconque (personnage du jeu, vitrine, acteur posé dans l'éditeur pour les photos) ;
// les pièces appartiennent à l'acteur du meneur.

#pragma once

#include "CoreMinimal.h"
#include "Personnages/HotPointPersonnagesDonnees.h"

class AActor;
class ACharacter;
class USceneComponent;
class USkeletalMeshComponent;

namespace HotPointAssemblage
{
	/** L'étiquette des composants pièces (ComponentTags) */
	FName EtiquettePiece();
	/** L'étiquette en plus des pièces qui montrent de la peau */
	FName EtiquettePeau();
	/** L'étiquette en plus des cheveux et de la barbe (leur couleur) */
	FName EtiquettePoils();

	/** La couleur des pointes des cheveux de cette teinte (linéaire) ; noir si elle est inconnue */
	FLinearColor ValeursCheveux(uint8 Couleur);

	/** Le corps meneur devient le mannequin homme (Manny) : les corps des packs police et soldat ont exactement ses proportions
	 *  (vérification 1, Saved/Claude/TP1/squelettes.csv : 0,0 cm ; Quinn, le mannequin d'avant : jusqu'à 3 cm). Sur toutes les
	 *  machines, serveur dédié compris : la zone de tir est la même partout. */
	void PreparerMeneur(USkeletalMeshComponent* Meneur);
	void PreparerMeneur(ACharacter* Personnage);

	/** Construit les pièces de cette apparence sur ce corps meneur (remplace les précédentes) ; renvoie le nombre de pièces.
	 *  0 sur un serveur dédié, ou si la tenue est inconnue (le meneur reste alors visible). */
	int32 Habiller(USkeletalMeshComponent* Meneur, const FHotPointApparence& Apparence, bool bVueDuCorps = false);

	/** Habiller le mannequin d'un personnage */
	int32 Construire(ACharacter* Personnage, const FHotPointApparence& Apparence);

	/** T10 (19/12) : habiller le joueur du pack FPS. Son corps meneur reste le sien (mêmes os du mannequin, ses animations et ses
	 *  zones de tir ne changent pas) ; caché, sauf quand le joueur regarde par ses yeux (VueDesYeux). */
	int32 ConstruireVueDuCorps(ACharacter* Personnage, const FHotPointApparence& Apparence);

	/** Sur la machine du joueur : par ses yeux (en visant), il voit les bras fins du mannequin en tissu sombre et gants, pas la manche
	 *  du blouson, qui bouchait un tiers de l'écran ; de dos, sa tenue entière. Sans effet sur un joueur non habillé. */
	void VueDesYeux(ACharacter* Personnage, bool bYeux);

	/** Change seulement la teinte et la corpulence des pièces déjà construites (même tenue) : sans rien reconstruire */
	void Ajuster(USkeletalMeshComponent* Meneur, const FHotPointApparence& Apparence);
	void Ajuster(ACharacter* Personnage, const FHotPointApparence& Apparence);

	/** T36 : les barrettes dorées de ce grade (1 à 7) sur les deux épaules de la chemise de police ; 0, ou une autre tenue : rien.
	 *  Sans effet si elles y sont déjà. Rend 1 si elles sont portées. */
	int32 PoserBarrettes(USkeletalMeshComponent* Meneur, int32 Grade);

	/** Retire les pièces et rend le meneur visible */
	void Retirer(USkeletalMeshComponent* Meneur);
	void Retirer(ACharacter* Personnage);

	/** Les pièces construites sur cet acteur */
	TArray<USkeletalMeshComponent*> Pieces(const AActor* Acteur);

	/** Accroche une arme (son maillage) au point d'arme donné (ligne de PointsArme.csv : os du mannequin et décalage), sur le
	 *  corps meneur du personnage. Le point vient de HotPointPersonnages::PlacerArmes (2 armes au plus, couteau compris, règle du
	 *  06/11) ; le serveur décide de ce que porte chacun (T05b). Faux si le point ou son os n'existe pas. */
	bool AccrocherArme(ACharacter* Personnage, USceneComponent* Arme, FName Point);

	/** Les 4 valeurs de peau d'une teinte : r, g, b (linéaires) et le mélange clair/foncé ; (1, 1, 1, 0) si la teinte est inconnue */
	FVector4f ValeursPeau(uint8 Peau);
}
