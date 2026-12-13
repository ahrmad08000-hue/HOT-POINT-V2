// Le sous-système des sacs (S6 ; fiche TASKS/T06s-argent-sac-rangement.md) :
//   - pose un sac (UHotPointSac, composant répliqué) sur chaque personnage joueur dès qu'il apparaît, sur le serveur ;
//   - branche le sac à la fouille (UHotPointLieux::SetRemise : l'argent et les objets vont dans le sac du voleur ; armes et munitions
//     vont à ses armes, UHotPointArmes::ServeurRecevoirButin de S8 ; ce qui ne tient pas reste dans le point) ;
//   - tient le registre des scellés de la partie (L2 ; carte remise à zéro à chaque partie : rien n'est gardé) ;
//   - garde ce qui suit un joueur dont le personnage disparaît (poche sûre ; 10 % du butin d'un arrêté), pour son personnage suivant ;
//   - Prison : arrestation confirmée → tout saisi (créateur, 15/11 ; UHotPointPrison::SaisirButin, et TransferAuQG
//     pour ce qu'il garde ; avant le contrat de S5 du 11/11 : OnArrestationConfirmee à deux paramètres) ; les doses de relevage sont dans
//     le sac (UHotPointPrison::CompterDoses et ConsommerDose, demande de S5) ;
//   - Forces (S10) : arrêté par les militaires (OnArreteParMilitaires) → butin porté et équipement saisis, sauf la poche sûre (GD §1) ;
//   - remet « recherché » un porteur de sac de butin visible dont le statut tombe (GD §8 : porter un sac visible rend recherché) ;
//   - écrit les mesures du sac (Saved/Mesures/sacs.csv : poser, ramasser, saisir, scellés, vols de sacs à main).
// Exception à la règle des modules (ARCHITECTURE.md §2) : le sac vit dans Source/HotPoint/Sac (fichiers donnés par la coordinatrice le
// 11/11) et branche la remise de la fouille de Crime/Lieux, comme convenu avec la fouille le 06/11 (fiche T06s, « Partage de T06a »).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Sac/HotPointSacContenu.h"
#include "HotPointSacs.generated.h"

class AHotPointPersonnage;
class APawn;
class APlayerState;
class UHotPointSac;

/** Une entrée du registre des scellés */
struct FHotPointScelle
{
	FName Raison;          // SAISI (policier), DELAI (5 min au sol), EAU, FIN (fin de partie), ARRESTATION, MILITAIRES, ARME_SAISIE…
	FString Qui;           // le policier qui a saisi, ou rien
	int32 Valeur = 0;      // le butin [$]
	int32 Argent = 0;
	int32 Objets = 0;      // le nombre d'objets
	FVector Ou = FVector::ZeroVector;
	double TempsS = 0.0;
};

UCLASS()
class UHotPointSacs : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointSacs* Get(const UObject* Contexte);

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End USubsystem interface

	/** Serveur : pose le sac sur ce personnage s'il n'en a pas (appelé à l'apparition ; public pour les essais) */
	UHotPointSac* Equiper(AHotPointPersonnage* Personnage);

	// ---- Scellés (serveur) ----

	void Sceller(const FHotPointContenuSac& Contenu, FName Raison, const AActor* Qui, const FVector& Ou);
	const TArray<FHotPointScelle>& GetScelles() const { return Scelles; }
	int32 GetTotalScelles() const;

	// ---- Ce qui suit un joueur (serveur) ----

	/** Le personnage de ce joueur disparaît ou est arrêté : ce contenu (poche sûre, 10 % du butin) attend son personnage suivant */
	void GarderPourJoueur(const APlayerState* Joueur, FHotPointContenuSac Contenu);

	/** Ce qui attend ce joueur (vide s'il n'y a rien) ; rendu une seule fois */
	FHotPointContenuSac ReprendrePourJoueur(const APlayerState* Joueur);

	/**
	 * Arrêté par les militaires (Forces, S10) : `Joueur` est son personnage ou sa voiture (son conducteur), ou nul (plus de personnage à
	 * 45:00) ; `Militaire` nul : fin de la partie. Tout est saisi (ou perdu à 45:00) sauf la poche sûre, ce qui l'attendait compris.
	 */
	void ServeurArreteParMilitaires(const APlayerState* Etat, APawn* Joueur, const APawn* Militaire);

	// ---- Mesures (serveur) ----

	/** Une ligne dans Saved/Mesures/sacs.csv : action (POSER, RAMASSER, SAISIR, SCELLES, TOMBE_*, EXTRACTION, VOL_DOUCE, VOL_ARRACHE…) */
	void Mesurer(FName Action, const AActor* Joueur, int32 Valeur, float Charge, const FVector& Ou) const;
	FString CheminMesures() const;
	void SetCheminMesuresPourTest(const FString& Chemin) { CheminMesuresTest = Chemin; }

private:
	bool EstServeur() const;
	void SurActeurApparu(AActor* Acteur);
	void SurStatutRecherche(AActor* Joueur, bool bRecherche);

	FDelegateHandle HApparu;
	FDelegateHandle HStatut;
	FDelegateHandle HConfirmation;
	FDelegateHandle HMilitaires;
	TMap<TWeakObjectPtr<const APlayerState>, FHotPointContenuSac> Gardes;
	TArray<FHotPointScelle> Scelles;
	FString CheminMesuresTest;
};
