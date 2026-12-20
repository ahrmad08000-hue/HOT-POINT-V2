// T01 (18/12, Claude chef) : le profil serveur relié à la partie (fiche 01 n° 11 et 16, fiche 06 n° 7, fiche 05 n° 6 ; méthode :
// TASKS/T01-boucle-partie.md). Avant : l'XP était calculée (UHotPointProgressionPartie) puis écrite nulle part, et l'argent extrait
// n'arrivait jamais au profil du salon.
//
//   - Pendant la partie : chaque joueur, dès qu'il a un camp, reçoit l'XP de carrière de CE camp lue dans son profil (UHotPointSalon) :
//     son niveau d'avant et d'après sont donc les vrais.
//   - Au bilan (les feuilles d'XP calculées) : chacun reçoit dans son profil son XP de la partie (niveau recalculé) et son argent :
//     voleur, ce qu'il a extrait (argent sale) ; policier, ce qu'il a saisi (argent propre gagné en service, GD §7), renfort compris.
//     Enregistré tout de suite (sauvegarde du salon). Une seule écriture par joueur et par partie.
//   - T12 (20/12) : la carrière (UHotPointCarriere) reçoit aussi le bilan : fortune, mesures du mobile, mérite, journal.
// Le client n'envoie rien : tout vient du compteur et des feuilles du serveur.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointProfilPartie.generated.h"

class APlayerState;
struct FHotPointXpPartie;

UCLASS()
class UHotPointProfilPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointProfilPartie* Get(const UObject* Contexte);

	/** Essais : les joueurs dont le profil a reçu la fin de cette partie */
	int32 GetEcrits() const { return Ecrits.Num(); }

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurFeuilles(const TArray<FHotPointXpPartie>& Feuilles);

	/** Le camp dont l'XP de carrière a été donnée à la progression, par joueur */
	TMap<TWeakObjectPtr<APlayerState>, EHotPointEquipe> XpDonnee;
	TSet<TWeakObjectPtr<APlayerState>> Ecrits;
	float ProchainTour = -1.f;
	FDelegateHandle HAvance, HMoment, HFeuilles;
};
