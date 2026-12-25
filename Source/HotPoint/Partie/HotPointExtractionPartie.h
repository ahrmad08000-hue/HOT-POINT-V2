// L'extraction, tronc commun aux trois façons de la page TASKS/PRODUCTION-AAA/96_EXTRACTION-A-TOUT-MOMENT.md (atelier B, lot 01
// n° 7 et 8 en partie ; règles : fiche 01 B6, L31, M1, socle D ; méthode : fiche TASKS/TR1-regles-atelier-b.md, chose 14).
//
// Le créateur n'a pas encore choisi entre A (sorties fixes), B (appel au passeur) et C (sortie payante) : RIEN de propre à une seule
// façon n'est codé ici. Ce qui l'est, commun aux trois :
//   - les points (lieux EXTRACTION de la carte, Data/VilleNeuve/Lieux_VilleNeuve.csv ; les essais posent les leurs) ;
//   - ouverts ou fermés par la façon choisie (ServeurOuvrir / ServeurFermer, pour un groupe ou pour tous) ;
//   - le cercle : duree_s (30 s) à moins de rayon_m (10 m), compteur du GROUPE (ses membres présents sortent ensemble), remis à zéro
//     après sortie_remise_s (3 s) sans personne ; traque du palier 4 arrêtée pendant le compteur (UHotPointPiste) ;
//   - la pause (L31) : tant qu'une force de l'ordre DEBOUT à moins de pause_forces_m (30 m) VOIT le cercle ;
//   - la fin : butin déposé automatiquement (+25 % après 40:00, Sac.csv), compté pour les voleurs (UHotPointCompteurPartie) ;
//     « Partir » (E maintenu 2 s, intention ServerPartirExtraction) dans la fenêtre, dans le cercle : il quitte la partie avec tout ;
//   - plus aucun lancement après fermeture_s (45:00) ; un compteur lancé va jusqu'au bout.
// Le bouclage (44:00, voleurs seulement), la perte de qui n'est pas sorti (M1) et le compteur de victoire existent déjà (choses 2, 3, 10).
// Réglages : Data/Partie/Extraction.csv (ceux de A, B et C y sont aussi, en données seulement).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointExtractionPartie.generated.h"

class APlayerState;

/** Un point d'extraction */
struct FHotPointPointExtraction
{
	FName Nom;
	/** Centre du cercle, au sol [cm, monde] */
	FVector Centre = FVector::ZeroVector;
};

/** Une force de l'ordre vue par le serveur (pour la pause) */
struct FHotPointForceExtraction
{
	/** Son œil [cm, monde] */
	FVector Oeil = FVector::ZeroVector;
	/** Debout : ni à terre ni menottée (une force à terre ne met rien en pause) */
	bool bDebout = true;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurExtractionPoint, int32 /*Point*/, int32 /*Groupe*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurExtractionPause, int32 /*Point*/, int32 /*Groupe*/, bool /*bPause*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurExtractionDepot, APlayerState* /*Voleur*/, int32 /*Point*/, int32 /*Dollars*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurExtractionPartir, APlayerState* /*Voleur*/, int32 /*Point*/);

UCLASS()
class UHotPointExtractionPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointExtractionPartie* Get(const UObject* Contexte);

	/** Tous les groupes (ServeurOuvrir) */
	static constexpr int32 TousLesGroupes = -1;

	// ---- Crochets (posés une fois par le module qui connaît le personnage ; valeurs par défaut utiles en jeu) ----
	struct FCrochets
	{
		/** Où est ce voleur ? (défaut : son pion) */
		TFunction<TOptional<FVector>(const APlayerState*)> Position;
		/** Les forces de l'ordre (défaut : les policiers joueurs en jeu ; les IA viendront du lot 03) */
		TFunction<TArray<FHotPointForceExtraction>()> Forces;
		/** Cette force voit-elle ce point ? (défaut : tracé ECC_Visibility, les pions ignorés) */
		TFunction<bool(const FVector& /*Oeil*/, const FVector& /*Cible*/)> Vue;
		/** Son groupe (défaut : chacun seul ; lot 08, L37) */
		TFunction<int32(const APlayerState*)> Groupe;
		/** Sort son butin et rend sa valeur [$] (défaut : le UHotPointSac de son pion, ServeurExtraire) */
		TFunction<int32(APlayerState*, bool /*bBonusConvoi*/)> Extraire;
		/** À terre, plaqué ou menotté ? (défaut : la blessure et l'arrestation de son pion) */
		TFunction<bool(const APlayerState*)> Neutralise;
	};
	static FCrochets& Crochets();

	// ---- Serveur ----

	/** Les points (défaut : les lieux EXTRACTION de la carte, lus au début du jeu) */
	void ServeurDefinirPoints(const TArray<FHotPointPointExtraction>& Nouveaux);
	const TArray<FHotPointPointExtraction>& GetPoints() const { return Points; }

	/** La façon choisie ouvre un point pour un groupe (TousLesGroupes : tous) jusqu'à cette heure de partie */
	void ServeurOuvrir(int32 Point, int32 Groupe, float JusquAS);
	/** … ou le ferme : un compteur lancé va quand même jusqu'au bout, sauf bInterrompre (le passeur de B repart sans eux) */
	void ServeurFermer(int32 Point, int32 Groupe, bool bInterrompre = false);
	bool EstOuvert(int32 Point, int32 Groupe) const;

	/** « Je pars » (E maintenu 2 s) : vrai s'il quitte la partie (fenêtre, cercle, heure partir_des_s) */
	bool ServeurPartir(APlayerState* Voleur);

	/** T81, T83 : ce voleur part maintenant avec son butin (fourgon passé, navette) : déposé, compté, sorti de la partie. Ensemble :
	 *  combien partent ensemble ; Ou : la filière (journal). Faux s'il n'était plus en jeu : rien n'est pris */
	bool ServeurSortir(APlayerState* Voleur, int32 Ensemble, FName Ou);
	/** T81 : le sac de ce voleur, posé dans le véhicule du passeur, est passé ; lui reste en ville */
	void ServeurSacPasse(APlayerState* Voleur, int32 ValeurButin, FName Ou);
	/** À terre, plaqué ou menotté (crochet, sinon son pion) */
	static bool EstNeutralise(const APlayerState* Voleur);

	/** Le groupe d'un joueur (crochet ; chacun seul par défaut) */
	int32 GroupeDe(const APlayerState* Joueur) const;
	/** Où est ce joueur (crochet ; son pion par défaut) */
	TOptional<FVector> PositionDe(const APlayerState* Joueur) const;
	/** Les forces de l'ordre maintenant (crochet ; les policiers joueurs en jeu par défaut) */
	TArray<FHotPointForceExtraction> ForcesActuelles() const;

	/** La part prise sur les dollars déposés (la façon choisie : commission du passeur de B) ; nul : rien. Elle ne compte pour personne */
	TFunction<int32(const APlayerState* /*Voleur*/, int32 /*Dollars*/, float /*Heure*/)> Prelevement;
	/** Le compteur en cours de ce groupe à ce point : temps fait [s] ; < 0 s'il n'y en a pas */
	float GetFait(int32 Point, int32 Groupe) const;
	bool EstEnPause(int32 Point, int32 Groupe) const;
	/** T01 : un compteur tourne à ce point, quel que soit le groupe (la police l'apprend : « extraction en cours ») */
	bool EstEnCours(int32 Point) const { return EnCours.ContainsByPredicate([Point](const FEnCours& E) { return E.Point == Point; }); }

	/** Un groupe lance son compteur à ce point (la façon choisie l'annonce à sa manière) */
	FHotPointSurExtractionPoint OnLancee;
	FHotPointSurExtractionPause OnPause;
	/** Le véhicule du receleur arrive (arrivee_receleur_s avant la fin : décor, lot 08) */
	FHotPointSurExtractionPoint OnReceleur;
	/** Plus personne du groupe dans le cercle depuis sortie_remise_s : remis à zéro */
	FHotPointSurExtractionPoint OnInterrompue;
	/** Le butin d'un voleur est déposé (compté pour les voleurs) */
	FHotPointSurExtractionDepot OnDepose;
	/** Il quitte la partie avec tout ce qu'il porte (M1 ; lots 05 et 08 : réserve, retour au salon) */
	FHotPointSurExtractionPartir OnParti;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End

private:
	struct FOuverture
	{
		int32 Point = 0;
		int32 Groupe = TousLesGroupes;
		float JusquAS = 0.f;
	};
	struct FEnCours
	{
		int32 Point = 0;
		int32 Groupe = 0;
		float FaitS = 0.f;
		float SansPersonneS = 0.f;
		bool bPause = false;
		bool bReceleur = false;
		TArray<TWeakObjectPtr<APlayerState>> Presents;
	};
	struct FFini
	{
		TWeakObjectPtr<APlayerState> Voleur;
		int32 Point = 0;
		float FiniAS = 0.f;
	};

	bool EstServeur() const;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	/** Le point dont ce voleur est dans le cercle ; INDEX_NONE sinon */
	int32 PointDe(const APlayerState* Voleur) const;
	bool EnPause(const FHotPointPointExtraction& Point) const;
	void Finir(FEnCours& E, float Heure);
	/** Sort son butin (ou SacDe : la valeur d'un sac déjà posé, si >= 0), prend la commission, compte le reste ; les dollars gardés */
	int32 Deposer(APlayerState* J, int32 Ensemble, FName Ou, float Heure, int32 SacDe = -1);
	bool Partir(APlayerState* Voleur, int32 Point);
	void Publier(APlayerState* Voleur, const FHotPointEtatExtraction& Etat);
	void Remettre();

	TArray<FHotPointPointExtraction> Points;
	TArray<FOuverture> Ouvertures;
	TArray<FEnCours> EnCours;
	TArray<FFini> Finis;
	/** « Partir » reçu juste avant la fin : appliqué à la fin */
	TArray<TWeakObjectPtr<APlayerState>> VeulentPartir;
	/** (point, groupe) finis : pas de nouveau compteur tant que le groupe n'est pas sorti du cercle */
	TSet<TPair<int32, int32>> AttendentSortie;
	/** Les voleurs dont la traque est arrêtée par le compteur (UHotPointPiste) */
	TSet<TWeakObjectPtr<APlayerState>> EnPlanque;
	FDelegateHandle HAvance, HMoment;
};
