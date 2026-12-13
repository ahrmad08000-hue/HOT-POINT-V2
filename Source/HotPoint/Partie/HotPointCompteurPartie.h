// Le compteur des camps et la victoire (atelier B, chose 3 ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md B5, B7, B8 ;
// socle D, L16, L17, M3).
//
//   - Compteur des camps, envoyé à tous par AHotPointPartieEtat : « Voleurs 5/7 » = voleurs encore en jeu (au moins une vie, pas
//     partis avec le convoi) ; « Police 6/7 » = forces de l'ordre debout sur leurs 7 places (ni à terre, ni évacuées, ni en attente
//     de réapparition), sans dire qui est joueur ou IA ; et les deux totaux de la victoire.
//   - Victoire : voleurs = dollars extraits (convoi compris) ; police = dollars saisis (100 % du butin des arrêtés, 50 % du sac d'un
//     mort ramassé, restes du bouclage et de 45:00) + 500 $ par arrestation confirmée (joueur ou IA). Le plus gros total gagne ;
//     égalité (0 contre 0 compris) : personne. Chiffres : Data/Partie/Partie.csv.
//   - Bilan à 45:00 (ou à la fin plus tôt) : en données (FHotPointBilanPartie) pour les écrans et l'XP du lot 06 ; chaque joueur reçoit
//     les totaux, le gagnant et sa seule ligne.
//   - Fin plus tôt : après 15:00, plus aucun voleur en jeu → le bilan s'ouvre fin_tot_s plus tard.
//
// Entrées (serveur) : ServeurAjouterExtraction (extraction, lot 01 n° 7), ServeurSignalerSaisie (sac et arrestation, lots 02 et 05),
// ServeurDefinirForcesIA (lot 03 : places tenues et debout par l'IA). Les vies et les arrestations viennent de UHotPointViesPartie,
// « à terre / relevé » du canal Core (UHotPointEvenements::OnMisATerre, OnReleve).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointCompteurPartie.generated.h"

class AActor;
class APlayerState;

DECLARE_MULTICAST_DELEGATE(FHotPointAvantBilan);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurBilanServeur, const FHotPointBilanPartie& /*Bilan*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurDollarsJoueur, APlayerState* /*Joueur*/, int32 /*Dollars*/);

UCLASS()
class UHotPointCompteurPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCompteurPartie* Get(const UObject* Contexte);

	// ---- Entrées (serveur) ----

	/** Un voleur a extrait ces dollars (bonus du convoi déjà compris) ; faux si refusé */
	bool ServeurAjouterExtraction(APlayerState* Voleur, int32 Dollars);
	/** Ce joueur est-il à terre (mis à terre, pas encore relevé) ? */
	bool EstATerre(const APlayerState* Joueur) const { return Joueur && ATerre.Contains(TWeakObjectPtr<APlayerState>(const_cast<APlayerState*>(Joueur))); }
	/** Des dollars saisis par la police ; la part comptée suit la source (table) ; renvoie les dollars comptés (-1 si refusé) */
	int32 ServeurSignalerSaisie(EHotPointSaisie Source, int32 ValeurButin, APlayerState* Policier = nullptr);
	/** Lot 03 : places tenues par l'IA et combien sont debout ; tant qu'il ne l'appelle pas, toute place sans joueur compte debout (L12) */
	void ServeurDefinirForcesIA(int32 PlacesTenues, int32 Debout);

	// ---- Lecture ----

	/** Le compteur tel que le serveur le calcule (chez un client : UHotPointPartie::GetCompteur) */
	const FHotPointCompteurCamps& GetCompteur() const { return Compteur; }
	/** Le bilan de la partie finie (serveur) ; ABilan() faux avant */
	const FHotPointBilanPartie& GetBilan() const { return Bilan; }
	bool ABilan() const { return bBilan; }

	/** Serveur : juste avant le bilan (les restes de 45:00 se saisissent là : lot 05) */
	FHotPointAvantBilan OnAvantBilan;
	/** Serveur : le bilan est fait (lot 06 : XP ; profils) */
	FHotPointSurBilanServeur OnBilan;
	/** Serveur : un voleur a extrait (XP du lot 06) */
	FHotPointSurDollarsJoueur OnExtraction;
	/** Serveur : des dollars saisis comptés à ce policier (nul : à personne) */
	FHotPointSurDollarsJoueur OnSaisie;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	//~ End

private:
	struct FCompte
	{
		int32 Dollars = 0;
		int32 Arrestations = 0;
		int32 Extractions = 0;
	};

	bool EstServeur() const;
	FCompte& Compte(APlayerState* Joueur);
	void Recompter();
	void VerifierFinTot();
	void FaireBilan();
	void Remettre();

	void SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurAvance(float Avant, float Apres);
	void SurMisATerre(AActor* Victime, AActor* Auteur);
	void SurReleve(AActor* Victime, AActor* Sauveur);
	void SurPrisonConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie);

	FHotPointCompteurCamps Compteur;
	FHotPointBilanPartie Bilan;
	bool bBilan = false;
	bool bFinTotDemandee = false;
	int32 Arrestations = 0;
	int32 VoleursVus = 0;
	bool bIAFournie = false;
	int32 IAPlaces = 0;
	int32 IADebout = 0;
	TMap<TWeakObjectPtr<APlayerState>, FCompte> Comptes;
	TSet<TWeakObjectPtr<APlayerState>> ATerre;

	FDelegateHandle HVie, HEtatVie, HPlace, HMoment, HAvance, HInscrit, HParti, HCamp, HATerre, HReleve, HPrison, HAbsent, HRevenu, HAbsenceFinie;
	/** Les comptes des absents, rangés sous leur identité (L10) */
	TMap<FString, FCompte> ComptesAbsents;
};
