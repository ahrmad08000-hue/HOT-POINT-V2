// Les mains du joueur à pied actuel (20/12, fiche TASKS/T26b-pont-touche-e.md) : E sur tout ce qui réagit à E dans la ville (lieux,
// commerces, banque, distributeurs, sacs au sol, civils, portes), avec les mêmes règles que AHotPointPersonnage.
//   - Chez lui : la cible du regard, l'invite, la barre. Il n'envoie que « je commence sur cette cible » et « je lâche ».
//   - Chez le serveur : portée, état, disponibilité relus, et le temps compté par lui seul.
// Les voitures, les corps à terre et les gilets gardent leurs propres composants et passent avant.
// Sans cible, dans un lieu qu'il vient de voler : E tenue laisse sa signature (T26).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointMains.generated.h"

UCLASS()
class UHotPointMains : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointMains();
	static UHotPointMains* De(const AActor* Acteur);

	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

	bool ForcageDemande() const;
	/** Il vise quelque chose qui réagit à E : la voiture garée à côté attend */
	bool AUneCible() const { return Cible.IsValid(); }
	AActor* GetCibleTenue() const { return Tenue.Get(); }

	/** Le joueur appuie et lâche (la touche E, et les essais) */
	UFUNCTION(BlueprintCallable, Category="Mains")
	void Appuyer(bool bForcer);
	UFUNCTION(BlueprintCallable, Category="Mains")
	void Lacher();
	/** Le serveur lui fait lâcher ce qu'il tient */
	void Couper();
	/** Les essais visent à la main */
	void ViserPourTest(AActor* Acteur) { Cible = Acteur; bVisePourTest = true; }

	UPROPERTY(Transient, BlueprintReadOnly, Category="Mains")
	FString Invite;
	float InviteAvancee = -1.f;

private:
	UFUNCTION(Server, Reliable)
	void ServeurDebut(AActor* Sur, bool bForcer);
	UFUNCTION(Server, Reliable)
	void ServeurFin();

	APawn* Pion() const;
	AActor* ChercherCible() const;
	/** Libre de ses mains : debout, à pied, en vie, pas en train de se soigner */
	bool Libre() const;
	bool APortee(const AActor* Sur, float MargeCm) const;
	void AvancerServeur();
	void AvancerLocal(float Delta);

	// chez lui
	TWeakObjectPtr<AActor> Cible;
	float Recherche = 0.f;
	double AppuiS = -1.0;
	float AppuiDureeS = 0.f;
	bool bToucheE = false;
	/** Son choix (calme ou Maj) au moment où il a appuyé : relâcher Maj ne change pas ce qu'il est en train de faire */
	bool bAppuiForce = false;
	bool bSigne = false;
	bool bVisePourTest = false;

	// chez le serveur
	TWeakObjectPtr<AActor> Tenue;
	double DebutS = 0.0;
	float DureeS = 0.f;
	bool bForcage = false;
};
