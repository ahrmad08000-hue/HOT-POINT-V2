// Présence des joueurs (atelier B, lot 01 n° 13 et 15 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B10, B13 ; L11, L12).
//
//   - ARRIVÉE EN COURS : permise jusqu'à `arrivee_fin_s` (49:00) si une place est libre dans le camp (`places_voleurs`,
//     `places_forces`) ; sinon le joueur est retiré (OnArriveeRefusee : le mode de jeu ou la mise en relation le renvoie au salon).
//     Un policier qui arrive prend la place d'une IA : le compteur des camps le compte déjà (places sans joueur = IA) ;
//     OnPlaceReprise dit au lot 03 de retirer une IA hors de vue.
//   - INACTIF : `inactif_avertissement_s` (90 s) sans aucune intention (bouger, viser, tirer, maintenir une touche) : annonce INACTIF
//     au joueur seul ; `inactif_retrait_s` (180 s) : retiré comme « partie quittée », sans XP de temps, sa place de policier à l'IA.
//     Les intentions arrivent par ServeurSignalerIntention (le pont du personnage l'appelle sur le serveur à chaque mouvement ou
//     geste reçu ; le client ne peut ni l'appeler ni l'empêcher : il n'y a rien à appeler de chez lui). Un joueur n'est surveillé
//     qu'après une première intention reçue : sans pont branché, personne n'est retiré par erreur.
// Seuls comptent les joueurs en jeu pendant la partie jouée (en attente de réapparition, éliminé, parti : pas d'inactivité).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointPresencePartie.generated.h"

class APlayerState;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurArriveeRefusee, APlayerState* /*Joueur*/, const FString& /*Raison*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurPresence, APlayerState* /*Joueur*/);

UCLASS()
class UHotPointPresencePartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPresencePartie* Get(const UObject* Contexte);

	/** Ce camp peut-il recevoir un joueur maintenant ? (avant 49:00, une place libre) ; Raison : pourquoi non */
	bool PeutArriver(EHotPointEquipe Camp, FString* Raison = nullptr) const;

	/** Serveur : ce joueur a montré une intention (mouvement, visée, tir, touche maintenue) */
	void ServeurSignalerIntention(APlayerState* Joueur);

	/** Depuis combien de temps (heure de partie) ce joueur n'a rien fait [s] */
	float TempsEnVilleS(const APlayerState* Joueur) const;
	float InactifDepuisS(const APlayerState* Joueur) const;

	FHotPointSurArriveeRefusee OnArriveeRefusee;
	/** Un policier joueur arrive : une IA doit lui rendre sa place (lot 03) */
	FHotPointSurPresence OnPlaceReprise;
	FHotPointSurPresence OnAvertiInactif;
	/** Retiré pour inactivité (le mode de jeu le renvoie au salon) */
	FHotPointSurPresence OnRetireInactif;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	struct FPresence
	{
		float EntreeS = 0.f;
		float DerniereIntentionS = 0.f;
		bool bAverti = false;
		/** Son arrivée a été vérifiée avec son camp (une seule fois : un camp redonné plus tard ne le renvoie pas), ou il était là au départ */
		bool bArriveeVue = false;
		/** Le pont de son personnage a déjà signalé au moins une intention : on le surveille (sans pont, personne n'est retiré) */
		bool bSuivi = false;
	};

	bool EstServeur() const;
	void Rafraichir(APlayerState* Joueur);
	int32 Occupes(EHotPointEquipe Camp, const APlayerState* Sauf) const;
	void Verifier(APlayerState* Joueur);
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);

	TMap<TWeakObjectPtr<APlayerState>, FPresence> Presences;
	TMap<FString, float> TempsSuspendus;
	/** Inscrits à vérifier au prochain pas (les vies doivent d'abord les avoir inscrits) */
	TArray<TWeakObjectPtr<APlayerState>> AVerifier;
	FDelegateHandle HCamp, HInscrit, HAvance, HMoment, HEtat, HAbsent, HRevenu;
};
