// La touche ÉCHAP du jeu et l'enregistrement des réglages du joueur.
//
// Depuis le 15/11 le menu ÉCHAP est celui du pack de menus du créateur (UI/HotPointMenusPack.h ; décision du créateur du 14/11 :
// « Pourquoi ne pas utiliser le pack que j'ai donné (UI) et que ce soit possible de modifier directement dans les réglages ? »).
// La page faite à la main (S14, fiche TU1, 13/11 : Reprendre, Réglages, Quitter) est retirée ; il reste ici :
//   - le filtre de touches : ÉCHAP (ou Start à la manette) ouvre le menu du pack ; une fois ouvert, le pack traite lui-même ses touches
//     (retour, fermeture). Pendant l'attente d'une touche de la page Touches, la touche pressée va à notre rangement des touches.
//     ÉCHAP est pris avant le jeu par un filtre de Slate (IInputProcessor, Slate/Public/Framework/Application/IInputProcessor.h),
//     seulement dans le jeu lancé (pas dans l'éditeur, où ÉCHAP arrête l'essai) ; dans l'éditeur : commande HotPoint.Menu ;
//   - Enregistrer : écrit sur le disque tous les réglages du joueur (les nôtres, les touches, les réglages d'affichage du moteur).
// Le menu ne met JAMAIS la partie en pause (jeu en ligne : GTA Online).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "HotPointMenuPause.generated.h"

class APlayerController;
class FHotPointFiltreEchap;

UCLASS()
class UHotPointMenuPause : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointMenuPause* De(const UWorld* Monde);

	/** Une touche vient d'être pressée (appelé par le filtre, avant le jeu) ; vrai si elle est prise */
	bool TraiterTouche(const FKey& Touche);

	/** Écrit sur le disque tous les réglages du joueur */
	void Enregistrer();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	APlayerController* Controleur() const;

	TSharedPtr<FHotPointFiltreEchap> Filtre;
};
