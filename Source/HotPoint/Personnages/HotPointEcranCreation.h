// Personnalisation des joueurs (TP1) : l'écran de création du personnage (méthode, étape 6).
//
// À la première arrivée du joueur (aucun choix enregistré) : le personnage en vitrine (AHotPointVitrine), et à droite
// Tenue (flèches, tenues permises à son camp), Peau (8 pastilles), Corpulence (curseur de mince à fort), Cheveux et Barbe
// (flèches, « rasé » compris), Couleur des cheveux (pastilles), Tourner, Confirmer.
// « Confirmer » envoie le choix au serveur (qui décide), l'enregistre sur ce PC et ferme l'écran. Mise en page d'après l'image
// du créateur (Saved/Claude/TM3/croquis/references/vision_jeu_3_menu.webp). Écrit en Slate, comme le message de la touche E.

#pragma once

#include "CoreMinimal.h"
#include "Personnages/HotPointPersonnagesDonnees.h"

class SWidget;
class APlayerController;
class UGameViewportClient;
class UHotPointApparenceEtat;
class AHotPointVitrine;

class FHotPointEcranCreation : public TSharedFromThis<FHotPointEcranCreation>
{
public:
	/** Ouvre l'écran pour ce joueur local, en partant de cette apparence ; faux si impossible (pas de personnage, pas de fenêtre) */
	bool Ouvrir(APlayerController* Joueur, UHotPointApparenceEtat* Etat, const FHotPointApparence& Depart);

	/** Ferme l'écran sans rien envoyer */
	void Fermer();

	bool EstOuvert() const { return Contenu.IsValid(); }

	// ---- Commandes (boutons de l'écran, tests) ----

	/** Tenue suivante (+1) ou précédente (-1) parmi les tenues permises au camp */
	void ChangerTenue(int32 Sens);
	void ChoisirPeau(uint8 Peau);
	/** Coupe ou barbe suivante (+1) ou précédente (-1) ; la première position est « rasé » */
	void ChangerCheveux(int32 Sens);
	void ChangerBarbe(int32 Sens);
	void ChoisirCouleurCheveux(uint8 Couleur);
	/** Curseur de 0 (mince) à 1 (fort) */
	void DefinirCorpulence(float Curseur01);
	void Tourner(float Degres);
	/** Envoie le choix au serveur, l'enregistre sur ce PC et ferme l'écran */
	void Confirmer();
	/** Le serveur a refusé : l'écran reste (ou se rouvre) avec ce message */
	void AfficherMessage(const FText& Texte);

	const FHotPointApparence& GetChoix() const { return Choix; }
	AHotPointVitrine* GetVitrine() const;
	const FText& GetMessage() const { return Message; }
	/** Le nom lisible d'une tenue ou d'une pièce (PULL_SOMBRE → « Pull sombre ») ; Vide si le nom est NAME_None */
	static FText NomLisible(FName Tenue, const FText& Vide = FText::GetEmpty());

private:
	void Montrer();
	TSharedRef<SWidget> Construire();

	TSharedPtr<SWidget> Contenu;
	TWeakObjectPtr<UGameViewportClient> Fenetre;
	TWeakObjectPtr<APlayerController> Joueur;
	TWeakObjectPtr<UHotPointApparenceEtat> Etat;
	TWeakObjectPtr<AHotPointVitrine> Vitrine;
	FHotPointApparence Choix;
	TArray<FName> TenuesPermises;
	/** NAME_None en tête : rasé */
	TArray<FName> Coupes;
	TArray<FName> Barbes;
	TArray<FLinearColor> CouleursPeaux;
	TArray<FLinearColor> CouleursCheveux;
	FText Message;
};
