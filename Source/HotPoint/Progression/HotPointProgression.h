// Le calcul de l'expérience de fin de partie (atelier B, chose 7 ; lot 06 n° 7 ; règles : TASKS/PRODUCTION-AAA/06_progression-salon.md
// B1, B2, B3 ; socle C, D, G, L20, L26).
//
//   - La courbe : 600 + 235 × (n − 1) XP pour passer de n à n + 1 (niveau 12 = 19 525 XP, niveau 30 = 112 810 XP), puis un palier de
//     réputation tous les 10 000 XP (Data/Progression.csv).
//   - Le relevé : pendant la partie, le serveur note les actes de chaque joueur (Data/Experience.csv : butin extrait, extraction,
//     arrestation selon le palier du voleur, butin repris…), son temps vivant, ses malus ; 0 XP pour tirer, mettre à terre ou tuer.
//   - À la fin (bilan du compteur) : XP des actes + temps (10 XP/min, 450 au plus, rien si retiré pour inactivité) ; bonus additionnés
//     (victoire +20 %, plafond +60 %) ; malus de mort du policier (−5 % par voleur mort après sa mise à terre, plafond −50 %, insigne
//     suspendu à la 3e) ; niveaux et points de compétence gagnés depuis l'XP de sa carrière (profil). Chaque joueur reçoit sa seule
//     feuille (AHotPointProgressionJoueur, envoyé à lui seul) ; le profil s'écrit ailleurs (lot 06 : sauvegarde, puis Nakama).
// Entrées des autres systèmes (serveur) : ServeurNoterActe, ServeurSignalerMortApresTerre, ServeurSignalerInactif,
// ServeurDefinirXpCarriere. Les extractions, saisies, arrestations et le temps vivant sont lus seuls (compteur, vies).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointProgression.generated.h"

class AActor;
class APlayerState;

/** Une ligne de la feuille d'XP */
USTRUCT()
struct FHotPointLigneXp
{
	GENERATED_BODY()

	UPROPERTY()
	FName Cle;
	UPROPERTY()
	int32 Nombre = 0;
	UPROPERTY()
	int32 Xp = 0;
};

/** La feuille d'XP d'un joueur pour une partie */
USTRUCT()
struct FHotPointXpPartie
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;
	UPROPERTY()
	EHotPointEquipe Camp = EHotPointEquipe::Aucune;
	UPROPERTY()
	TArray<FHotPointLigneXp> Lignes;
	/** XP des actes et du temps, avant bonus et malus */
	UPROPERTY()
	int32 XpBase = 0;
	UPROPERTY()
	int32 BonusPct = 0;
	UPROPERTY()
	int32 MalusPct = 0;
	UPROPERTY()
	int32 XpTotale = 0;
	UPROPERTY()
	int32 PointsService = 0;
	UPROPERTY()
	int32 NiveauAvant = 1;
	UPROPERTY()
	int32 NiveauApres = 1;
	UPROPERTY()
	int32 PointsCompetence = 0;
	/** Policier : droit à l'insigne SWAT suspendu (3e mort, L20) */
	UPROPERTY()
	bool bInsigneSuspendu = false;
};

UCLASS(NotPlaceable)
class AHotPointProgressionJoueur : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointProgressionJoueur();
	const FHotPointXpPartie& GetFeuille() const { return Feuille; }
	bool AFeuille() const { return bFeuille; }
	void ServeurEnvoyer(const FHotPointXpPartie& Sienne);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Replicated)
	FHotPointXpPartie Feuille;
	UPROPERTY(Replicated)
	bool bFeuille = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurFeuillesXp, const TArray<FHotPointXpPartie>& /*Feuilles*/);

UCLASS()
class UHotPointProgressionPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointProgressionPartie* Get(const UObject* Contexte);

	// ---- Entrées (serveur) ----

	/** Un acte de Data/Experience.csv (Valeur : dollars, palier, XP du coup…) ; faux si inconnu, du mauvais camp ou partie pas jouée */
	bool ServeurNoterActe(APlayerState* Joueur, FName Acte, float Valeur = 1.f);
	/** L'XP que vaut un acte, sans rien noter (T23 : le +50 % du coup sans alerte se compte sur l'XP du coup) */
	static float XpDe(FName Acte, float Valeur);
	/** Un voleur mis à terre par ce policier est mort (fin de l'agonie, ni menottes ni relève) ; bExcuse : le policier a été mis à terre
	 *  ou éliminé pendant l'agonie (pas de malus, L20) */
	void ServeurSignalerMortApresTerre(APlayerState* Policier, bool bExcuse = false);
	/** Retiré pour inactivité (L11) : pas d'XP de temps */
	void ServeurSignalerInactif(APlayerState* Joueur);
	/** L'XP de sa carrière avant la partie (profil) : niveau avant et après */
	void ServeurDefinirXpCarriere(APlayerState* Joueur, int64 Xp);

	// ---- Lecture ----

	const TArray<FHotPointXpPartie>& GetFeuilles() const { return Feuilles; }
	const FHotPointXpPartie* GetFeuille(const APlayerState* Joueur) const;
	/** Serveur : les feuilles d'XP sont faites (lot 06 : profil, écrans de fin) */
	FHotPointSurFeuillesXp OnFeuilles;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	struct FActe
	{
		int32 Nombre = 0;
		float Valeur = 0.f;
	};
	struct FReleve
	{
		TMap<FName, FActe> Actes;
		int32 MortsApresTerre = 0;
		bool bInactif = false;
		int64 XpCarriere = 0;
		/** Rangé pendant une absence seulement (UHotPointCarriere le tient sinon) */
		uint8 GradesPerdus = 0;
		float EnJeuDepuis = -1.f;
		float SecondesVivant = 0.f;
		TMap<TWeakObjectPtr<APlayerState>, int32> ArrestationsPar; // policier : voleur → arrestations comptées
	};

	bool EstServeur() const;
	FReleve& Releve(APlayerState* Joueur);
	void Faire(const FHotPointBilanPartie& Bilan);
	void Remettre();

	void SurViePerdue(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs);
	void SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau);

	TMap<TWeakObjectPtr<APlayerState>, FReleve> Releves;
	TArray<FHotPointXpPartie> Feuilles;
	TMap<TWeakObjectPtr<APlayerState>, TWeakObjectPtr<AHotPointProgressionJoueur>> Canaux;
	FDelegateHandle HBilan, HExtraction, HSaisie, HVie, HEtat, HMoment, HInscrit, HAbsent, HRevenu, HAbsenceFinie;
	/** Les relevés des absents, rangés sous leur identité (L10) */
	TMap<FString, FReleve> RelevesAbsents;
};

namespace HotPointProgression
{
	/** XP totale pour atteindre le niveau n depuis le niveau 1 (n ≥ 1) */
	int64 XpPourNiveau(int32 N);
	/** Le niveau atteint avec cette XP de carrière (1 au niveau max) */
	int32 Niveau(int64 Xp);
	/** Les paliers de réputation après le niveau max */
	int32 PaliersReputation(int64 Xp);
	float Reglage(const TCHAR* Nom, float ParDefaut);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);
}
