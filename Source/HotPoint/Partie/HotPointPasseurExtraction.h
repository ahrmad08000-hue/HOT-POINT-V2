// La façon B de l'extraction, l'appel au passeur (atelier B, chose 15 ; page TASKS/PRODUCTION-AAA/96_EXTRACTION-A-TOUT-MOMENT.md « B » ;
// méthode : fiche TASKS/TR1-regles-atelier-b.md). ÉCRITE MAIS ÉTEINTE : le créateur n'a pas tranché entre A, B et C. Elle ne fait
// rien tant que Data/Partie/Extraction.csv `facon` ne vaut pas B (les essais la forcent) ; aucune intention du joueur n'y est reliée.
//
//   - L'appel (ServeurAppeler) : un voleur en jeu, ni à terre ni tenu ; un appel à la fois par groupe ; pas dans les b_rappel_s après
//     un passeur reparti à vide ; pas après b_dernier_appel_s (44:00).
//   - Le rendez-vous : le point d'extraction le plus proche de l'appelant, à plus de b_rdv_loin_forces_m de toute force de l'ordre et
//     à b_rdv_max_m au plus de lui (sinon le plus proche). La police reçoit une zone de b_zone_precision_m (OnAppel, APPEL_EXTRACTION),
//     le point exact seulement à l'arrivée (OnPasseurArrive, PASSEUR_ARRIVE).
//   - Le passeur arrive en b_passeur_arrivee_s (30 s dès 40:00), ouvre le point pour ce groupe (tronc commun : 30 s dans le cercle,
//     pause par une force qui voit) et repart après b_passeur_attente_max_s, avec ou sans eux (compteur interrompu).
//   - La commission sur les dollars déposés (tronc commun, crochet Prelevement) : 20 % avant 15:00, 10 % jusqu'à 30:00, 0 ensuite.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointPasseurExtraction.generated.h"

class APlayerState;

/** Un appel au passeur en cours (un par groupe) */
struct FHotPointAppelPasseur
{
	int32 Groupe = 0;
	int32 Point = INDEX_NONE;
	TWeakObjectPtr<APlayerState> Appelant;
	float AppelAS = 0.f;
	float ArriveeAS = 0.f;
	float RepartAS = 0.f;
	bool bArrive = false;
	/** Quelqu'un du groupe a déposé pendant sa venue */
	bool bServi = false;
};

DECLARE_MULTICAST_DELEGATE_FourParams(FHotPointSurAppelPasseur, APlayerState* /*Appelant*/, int32 /*Point*/, const FVector& /*CentreZone*/, float /*RayonZoneM*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurPasseur, int32 /*Point*/, int32 /*Groupe*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurPasseurReparti, int32 /*Point*/, int32 /*Groupe*/, bool /*bAVide*/);

UCLASS()
class UHotPointPasseurExtraction : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPasseurExtraction* Get(const UObject* Contexte);

	/** Essais : allumer ou éteindre la façon B sans toucher à la table (vide : la table décide) */
	static void ForcerActive(TOptional<bool> Valeur);
	/** La façon B est-elle choisie (Extraction.csv `facon` = B, ou forcée) ? */
	static bool EstActive();

	/** Le voleur appelle le passeur (touche du téléphone maintenue 2 s) ; faux et la raison si refusé */
	bool ServeurAppeler(APlayerState* Voleur, FString* Raison = nullptr);
	/** L'appel en cours de ce groupe (nul : aucun) */
	const FHotPointAppelPasseur* GetAppel(int32 Groupe) const;
	/** La commission à cette heure de partie [%] */
	static int32 CommissionPct(float HeureS);

	/** Serveur : l'appel (la police reçoit une zone, pas le point) */
	FHotPointSurAppelPasseur OnAppel;
	/** Serveur : le passeur est au point (la police l'apprend exactement ; le point s'ouvre pour le groupe) */
	FHotPointSurPasseur OnPasseurArrive;
	/** Serveur : il repart (à vide : personne du groupe n'a déposé) */
	FHotPointSurPasseurReparti OnPasseurReparti;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	bool Refuser(FString* Raison, const TCHAR* Pourquoi) const;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	TArray<APlayerState*> MembresDuGroupe(int32 Groupe) const;

	TArray<FHotPointAppelPasseur> Appels;
	/** Groupe → heure de partie à partir de laquelle il peut rappeler (après un passeur reparti à vide) */
	TMap<int32, float> RappelDes;
	FRandomStream Hasard;
	FDelegateHandle HAvance, HMoment, HDepose;
};
