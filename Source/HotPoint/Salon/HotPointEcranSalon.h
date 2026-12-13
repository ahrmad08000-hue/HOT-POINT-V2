// L'écran du salon (S14 salon, fiche TASKS/TL1-salon-boutique.md, décision L11) : simple et fonctionnel, au clavier, à la souris et à la
// manette (navigation de Slate), en attendant l'habillage par les menus d'EasyGameUI après le choix du style (étape 2 de PROCEDURE.md).
// Il ne décide de rien : il lit le salon répliqué du joueur et envoie ses demandes (achat, choix, remise en état, lancer) au serveur.
// Ouvert par la commande HotPoint.Salon.Ecran (bascule).

#pragma once

#include "CoreMinimal.h"
#include "Salon/HotPointSalon.h"

class APlayerController;
class SWidget;

class FHotPointEcranSalon : public TSharedFromThis<FHotPointEcranSalon>
{
public:
	/** Ouvre ou ferme l'écran du joueur local de ce monde */
	static void Basculer(UWorld* Monde);
	static bool EstOuvert();

	void Ouvrir(APlayerController* Controleur);
	void Fermer();

private:
	UHotPointSalon* Salon() const;
	TSharedRef<SWidget> Construire();
	void Reconstruire();

	TWeakObjectPtr<APlayerController> Controleur;
	TSharedPtr<SWidget> Contenu;
	TSharedPtr<class SVerticalBox> ListeBoutique;
	TSharedPtr<class SVerticalBox> ListeReserve;
	/** Le choix en cours de préparation (envoyé au serveur par « Valider ») */
	FHotPointChoixSalon Brouillon;
	bool bCampPolice = false;
};
