// T65 (20/12) : ce qu'un personnage ou une voiture émet en ce moment (fiche TASKS/T65-signature.md ; Docs/GDD-COMPLET/12).
// SERVEUR SEULEMENT : posé à la première action, jamais envoyé à un client, jamais calculé à chaque image. Un détecteur (T61, T62) appelle
// Lire() quand il en a besoin. L'affichage au poignet, pour le seul propriétaire, est T87.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Signature/HotPointSignatureTables.h"
#include "HotPointSignature.generated.h"

UCLASS(ClassGroup = (HotPoint))
class UHotPointSignature : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSignature();

	static UHotPointSignature* De(const AActor* Acteur);
	/** Serveur : le composant de cet acteur, créé s'il manque ; nul sur un client */
	static UHotPointSignature* Poser(AActor* Acteur);

	/** Serveur : une action vient d'être faite (tir, vitre, saut) ; elle reste lisible duree_s */
	static bool ServeurEmettre(AActor* Acteur, FName Action);
	/** Serveur : le tir de cette arme */
	static bool ServeurTir(AActor* Acteur, FName Arme);
	/** Serveur : une action qui dure commence ou finit (crocheter, arme sortie, brouilleur) ; finie, elle reste lisible duree_s */
	static bool ServeurTenir(AActor* Acteur, FName Action, bool bTenue);

	/** Tout ce que cet acteur émet maintenant : sa posture ou sa voiture, ce qu'il tient, ce qu'il vient de faire.
	 *  Sur un client : rien. Actions : leurs noms, pour le journal */
	static FHotPointIntensites Lire(const AActor* Acteur, TArray<FName>* Actions = nullptr);

private:
	/** Ce que fait le corps ou la voiture en ce moment */
	static FName ActionDuCorps(const AActor* Acteur);

	TSet<FName> Tenues;
	/** Action, heure à laquelle elle cesse d'être lisible */
	TMap<FName, double> Recentes;
};
