// L'éliminé et la fin de partie, côté règles (atelier B, lot 01 n° 10 et 9 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B1,
// B9 ; socle B, L15, L18, M1 ; GAME_DESIGN §19 : le bouclage n'arrête que les voleurs).
//
//   - ÉLIMINÉ (4 vies perdues) : il choisit tout de suite, par une intention de son canal privé : « Regarder mon camp »
//     (ServerApresElimination(true)) ou « Retour au salon » (false : OnRetourSalon, le mode de jeu le renvoie, sans attente). Spectateur :
//     le serveur choisit un joueur de SON camp encore en jeu (jamais l'autre camp) ; « Regarder ce joueur » (ServerRegarder) est refusé
//     pour un joueur de l'autre camp ou hors jeu ; si celui qu'il regarde sort du jeu, le serveur passe au suivant. La caméra suit
//     CibleSpectateur (canal privé, lot 07 / session Joueur) ; il ne parle qu'à la radio de son équipe (lot 08).
//   - FIN (45:00, ou plus tôt) : juste avant le bilan, la liste des voleurs encore libres (pas sortis) part par OnVoleursNonSortis :
//     le lot 05 leur retire ce qu'ils portent (sauf la poche sûre) et saisit le butin pour la police (UHotPointCompteurPartie,
//     source FinDePartie, sans les 500 $).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointFinPartie.generated.h"

class APlayerState;

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurRetourSalon, APlayerState* /*Joueur*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurSpectateur, APlayerState* /*Spectateur*/, APlayerState* /*Cible*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurNonSortis, const TArray<APlayerState*>& /*Voleurs*/);

UCLASS()
class UHotPointFinPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointFinPartie* Get(const UObject* Contexte);

	/** L'éliminé choisit : regarder son camp (vrai) ou retourner au salon (faux) ; faux si refusé (pas éliminé) */
	bool ServeurApresElimination(APlayerState* Joueur, bool bRegarder);
	/** Le spectateur demande à regarder ce joueur ; faux si refusé (autre camp, hors jeu, pas spectateur) */
	bool ServeurRegarder(APlayerState* Spectateur, APlayerState* Cible);
	/** Qui regarde-t-il (serveur) ; nul : personne */
	APlayerState* GetCible(const APlayerState* Spectateur) const;

	/** Serveur : l'éliminé retourne au salon (le mode de jeu ou la mise en relation le renvoie) */
	FHotPointSurRetourSalon OnRetourSalon;
	/** Serveur : ce spectateur regarde maintenant ce joueur (la caméra : session Joueur, lot 07) */
	FHotPointSurSpectateur OnSpectateur;
	/** Serveur : les voleurs pas sortis à la fin, juste avant le bilan (lot 05 : ce qu'ils perdent ; saisies FinDePartie) */
	FHotPointSurNonSortis OnVoleursNonSortis;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	/** Un joueur de son camp à regarder, après Apres (nul : personne en jeu) */
	APlayerState* Suivant(const APlayerState* Spectateur, const APlayerState* Apres) const;
	void Envoyer(APlayerState* Spectateur, APlayerState* Cible);
	void SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau);
	void SurAvantBilan();

	TMap<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<APlayerState>> Spectateurs;
	FDelegateHandle HEtat, HBilan;
};
