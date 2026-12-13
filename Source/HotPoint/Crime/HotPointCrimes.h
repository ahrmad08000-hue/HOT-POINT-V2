// Les crimes et le statut « recherché » (T04, module Crime ; GAME_DESIGN §3, §5 et §8).
//   - Une voiture garée volée déclenche l'alarme : un crime « vol de voiture » est commis (Heat en fait de la chaleur).
//   - Un crime d'un bandit le rend « recherché » (alarme, tir, coup, arme sortie dehors ; pour les autres, la colonne rend_recherche
//     de son acte : un délit discret, connu seulement si quelqu'un le voit, ne le rend pas recherché, T04b A4, décision du créateur
//     du 07/11) ; à chaleur 0 il ne l'est plus. Un policier n'est jamais recherché.
//
// Le serveur décide : ce sous-système n'agit que sur le serveur (ou en jeu solo). Il passe par le canal d'événements de Core :
// il ne connaît ni Heat, ni Player, ni Vehicles. Il écrit le statut dans AHotPointEtatJoueur (Core).
// T05 (arme sortie dehors) et T06 (butin porté) y ajouteront les statuts sans chaleur.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointCrimes.generated.h"

class AActor;
class UHotPointEvenements;
struct FHotPointCrime;

UCLASS()
class UHotPointCrimes : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCrimes* Get(const UObject* Contexte);

	/** S'abonne au canal d'événements (appelé à l'initialisation ; les tests l'appellent à la main) */
	void Brancher(UHotPointEvenements* Evenements);

	//~ Begin USubsystem interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem interface

private:
	bool PeutAgir() const;

	/** Une voiture garée est volée : l'alarme se déclenche (un crime « vol de voiture ») */
	void SurVoitureVolee(AActor* Voiture, AActor* Voleur);

	/** Un crime : l'auteur devient recherché (sauf un policier), si le crime le rend recherché (RendRecherche) */
	void SurCrime(const FHotPointCrime& Crime);

public:
	/** Ce crime rend-il son auteur recherché ? Oui pour une alarme, un tir, un coup, une arme sortie dehors (GAME_DESIGN §8) ;
	 *  sinon la colonne rend_recherche de son acte (Data/ChaleurActes.csv : non pour les délits discrets et les marqueurs, T04b A4) */
	static bool RendRecherche(const FHotPointCrime& Crime);

private:

	/** La chaleur est tombée à zéro : le statut recherché disparaît */
	void SurChaleurChangee(AActor* Joueur, float Ancienne, float Nouvelle);

	TWeakObjectPtr<UHotPointEvenements> Canal;
	FDelegateHandle HVolee;
	FDelegateHandle HCrime;
	FDelegateHandle HChaleur;
};
