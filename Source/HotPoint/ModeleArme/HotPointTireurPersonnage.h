// Le tireur « personnage » : remplit IHotPointTireur pour n'importe quel personnage d'Unreal (ACharacter), sans toucher à son Blueprint.
//
// À poser, avec UHotPointTirModele, sur le personnage (par le serveur, comme UHotPointTirPack aujourd'hui ; composants répliqués).
//   - L'allure vient du composant de mouvement du moteur (HotPointModeleArme::AllureDepuisPersonnage : en l'air, accroupi, immobile
//     sous 30 % de la vitesse, marche, course, sprint) ; le composant retient l'allure d'avant et depuis quand elle a changé, depuis
//     quand on vise, depuis quand le sprint est fini (heure de chaque machine).
//   - Ce que le moteur ne sait pas (quelle arme est en main, vise-t-il, sprinte-t-il, glisse-t-il) vient de CROCHETS posés une fois
//     par le code du personnage (pour le pack : HotPointJoueurPack.cpp, qui sait lire ses états) : Fournisseurs().Arme, .Visee,
//     .Sprint, .Glissade. Sans crochet : arme = ArmeParDefaut, ni visée, ni sprint, ni glissade.
//   - L'œil et la visée : chez le joueur qui tient ce personnage, sa caméra ; chez le serveur, la vue du personnage
//     (APawn::GetPawnViewLocation, GetBaseAimRotation, Pawn.h:451 et 459), que le serveur connaît par le mouvement répliqué.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "HotPointTireurPersonnage.generated.h"

class APawn;

UCLASS(ClassGroup = (HotPoint), meta = (BlueprintSpawnableComponent))
class UHotPointTireurPersonnage : public UActorComponent, public IHotPointTireur
{
	GENERATED_BODY()

public:
	UHotPointTireurPersonnage();

	/** Les crochets du personnage (posés une fois au démarrage du module qui connaît ce personnage) */
	struct FFournisseurs
	{
		TFunction<FName(const APawn*)> Arme;
		TFunction<bool(const APawn*)> Visee;
		TFunction<bool(const APawn*)> Sprint;
		TFunction<bool(const APawn*)> Glissade;
	};
	static FFournisseurs& Fournisseurs();

	/** L'arme si aucun crochet ne la donne (essais, personnage à une seule arme) */
	UPROPERTY(EditAnywhere, Category = "Tireur")
	FName ArmeParDefaut = NAME_None;

	//~ IHotPointTireur
	virtual FName DonnerArmeEnMain() const override;
	virtual FHotPointEtatTireur DonnerEtatTireur() const override;
	virtual FVector DonnerOeil() const override;
	virtual FVector DonnerVisee() const override;
	virtual bool AvaitArmeRecemment(FName Arme, double FenetreS) const override;
	virtual bool CourtMaintenant() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Met à jour l'allure et les délais tout de suite (le tick le fait à chaque image ; essais) */
	void Suivre();

private:
	double Maintenant() const;

	EHotPointAllure Allure = EHotPointAllure::Immobile;
	EHotPointAllure AllurePrecedente = EHotPointAllure::Immobile;
	double AllureDepuis = -1.0e9;
	bool bVisee = false;
	double ViseeDepuis = -1.0e9;
	bool bSprint = false;
	double SprintFini = -1.0e9;
	/** L'arme vue au dernier suivi, celle d'avant et quand elle a été quittée */
	FName ArmeSuivie = NAME_None;
	FName ArmeQuittee = NAME_None;
	double ArmeQuitteeA = -1.0e9;
};
