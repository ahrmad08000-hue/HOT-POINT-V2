// Les 3 plus recherchés présents (atelier B, lot 01 n° 12 ; règles : fiche 01 « Mise en place », lot 03 R8 ; méthode : fiche
// TASKS/TR1-regles-atelier-b.md, chose 12).
//
// Au début de la mise en place (−0:20), le serveur classe les voleurs présents par PRIME (profil du joueur, lot 06 : crochet
// FournisseurPrime ; sans crochet, aucune prime, personne n'est classé). Une prime nulle n'est jamais classée ; à égalité, l'ordre
// d'inscription départage. Les recherches_nombre premiers (3) deviennent n°1, n°2, n°3 pour toute la partie (rangés sous leur
// identité : un recherché qui se déconnecte et revient garde son rang ; un voleur arrivé ensuite n'est pas classé). La liste (nom,
// prime, rang) est envoyée aux deux camps (AHotPointPartieEtat, UHotPointPartie::OnRecherches : écran du lot 07 n° 19) avec
// l'annonce RECHERCHES. Pour la prime de l'arrestation (lot 03) : GetRang et GetMajoration (×1,5 le n°1, ×1,25 les n°2 et 3).
// Aucune position n'est jamais donnée.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointRecherchesPartie.generated.h"

class APlayerState;

UCLASS()
class UHotPointRecherchesPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointRecherchesPartie* Get(const UObject* Contexte);

	/** Crochet du lot 06 : la prime d'un voleur [$] (son profil) ; sans crochet, aucune prime */
	static TFunction<int32(const APlayerState*)>& FournisseurPrime();

	/** Classe les voleurs présents et publie la liste (le serveur le fait au début de la mise en place ; les essais l'appellent) */
	void ServeurClasser();
	/** Son rang (1 à 3) ; 0 s'il n'est pas classé */
	int32 GetRang(const APlayerState* Voleur) const;
	/** La majoration de sa prime à l'arrestation confirmée (×1,5 le n°1, ×1,25 les n°2 et 3, ×1 sinon ; Partie.csv) */
	float GetMajoration(const APlayerState* Voleur) const;
	/** La liste classée (serveur) */
	const TArray<FHotPointRecherche>& GetListe() const { return Liste; }

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);

	TArray<FHotPointRecherche> Liste;
	/** Identité → rang (gardé après une déconnexion) */
	TMap<FString, int32> Rangs;
	FDelegateHandle HMoment;
};
