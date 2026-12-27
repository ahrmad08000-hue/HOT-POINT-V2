// T12 (20/12) : la carrière d'un joueur (fiche TASKS/T12-donnees-carriere.md ; règles : Docs/GDD-COMPLET/01-BUT-ET-CARRIERE.md).
//
// Un composant de l'état du joueur, posé par le serveur à côté du salon (UHotPointSalons::Assurer) et gardé dans la même sauvegarde :
//   - son mobile dans chaque camp, ses paliers et ses mesures (Data/Motivations, ObjectifsVie, Mesures) ;
//   - sa notoriété (voleur) et son mérite (police) : ce qui est gardé, et ce qui est encore en jeu dans cette partie ;
//   - sa fortune (dollars extraits depuis toujours), ses trahisons, son journal, ses rivaux.
// Le serveur décide de tout. Le client ne peut demander qu'une chose : choisir un mobile. Le contenu ne part qu'au propriétaire.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeSavableComponent.h"
#include "HotPointCarriere.generated.h"

class UHotPointSalon;
namespace HotPointCarriereTables { struct FPalierNotoriete; }
struct FHotPointXpPartie;
struct FHotPointLigneBilan;

/** Une mesure de carrière (Data/Mesures.csv) depuis le choix du mobile */
USTRUCT()
struct FHotPointMesureCarriere
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Mesure;
	UPROPERTY(SaveGame)
	double Valeur = 0.0;
};

/** Le plus haut palier atteint dans un mobile : gardé même si on en change (une récompense ne se touche qu'une fois) */
USTRUCT()
struct FHotPointPalierMobile
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Mobile;
	UPROPERTY(SaveGame)
	int32 Palier = 0;
};

/** Le mobile d'un camp */
USTRUCT()
struct FHotPointMobileCarriere
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Mobile;
	/** Changements après le premier choix (Data/Carriere.csv : les premiers sont gratuits) */
	UPROPERTY(SaveGame)
	int32 Changements = 0;
	UPROPERTY(SaveGame)
	TArray<FHotPointPalierMobile> Paliers;
	UPROPERTY(SaveGame)
	TArray<FHotPointMesureCarriere> Mesures;

	int32 PalierDe(FName Quel) const;
	double ValeurDe(FName Mesure) const;
};

/** Une partie au journal de carrière */
USTRUCT()
struct FHotPointLigneJournal
{
	GENERATED_BODY()

	/** Secondes depuis 1970 (heure du serveur) */
	UPROPERTY(SaveGame)
	int64 Date = 0;
	UPROPERTY(SaveGame)
	bool bPolice = false;
	UPROPERTY(SaveGame)
	FName Plan;
	/** Une ligne de Data/Bilan.csv */
	UPROPERTY(SaveGame)
	FName Bilan;
	UPROPERTY(SaveGame)
	int32 Dollars = 0;
	UPROPERTY(SaveGame)
	int32 Xp = 0;
	/** Voleur : notoriété gagnée ou perdue [%] ; policier : mérite */
	UPROPERTY(SaveGame)
	float Renom = 0.f;
	/** Les actes qui ont le plus compté (Data/Experience.csv) */
	UPROPERTY(SaveGame)
	TArray<FName> Faits;
};

USTRUCT()
struct FHotPointRival
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Nom;
	/** TRAHI, TUE ou VOLE */
	UPROPERTY(SaveGame)
	FName Raison;
	UPROPERTY(SaveGame)
	int32 Fois = 0;
	UPROPERTY(SaveGame)
	int32 Battu = 0;
	UPROPERTY(SaveGame)
	int64 Date = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointCarriere : public UActorComponent, public INarrativeSavableComponent
{
	GENERATED_BODY()

public:
	UHotPointCarriere();

	static UHotPointCarriere* De(const AActor* Acteur);

	// ---- Lecture (serveur et propriétaire) ----
	const FHotPointMobileCarriere& GetMobile(bool bPolice) const { return bPolice ? MobilePolice : MobileVoleur; }
	float GetNotoriete() const { return Notoriete; }
	float GetNotorieteEnJeu() const { return NotorieteEnJeu; }
	float GetMerite() const { return Merite; }
	float GetMeriteEnJeu() const { return MeriteEnJeu; }
	int64 GetDollarsExtraits() const { return DollarsExtraits; }
	int32 GetBavuresEnJeu() const { return BavuresEnJeu; }
	int32 GetTrahisons() const { return Trahisons; }
	const TArray<FHotPointLigneJournal>& GetJournal() const { return Journal; }
	const TArray<FHotPointRival>& GetRivaux() const { return Rivaux; }
	/** Points de compétence gagnés par les mobiles menés au bout (T13) */
	int32 PointsCompetence(bool bPolice) const;
	/** La jauge FORTUNE : argent propre et sale, plus la valeur de sa réserve et de son garage */
	int64 Richesse() const;
	/** Il joue en ce moment : rien ne s'achète ni ne se change */
	bool EnPleinePartie() const;
	// ---- T22 : l'écran Carrière ----
	/** Le palier de Légende du voleur ou la médaille du policier (0 : pas encore) */
	int32 Legende(bool bPolice) const;
	/** « Braqueur », « Légende II », « Médaille d'honneur I »… */
	FString NomRang(bool bPolice) const;
	/** Les trois branches du triangle, de 0 à 1 */
	float JaugeFortune() const;
	float JaugeReputation(bool bPolice) const;
	float JaugePouvoir() const;
	FName GetSignature() const { return Signature; }
	bool PossedeSignature(FName Nom) const;
	/** Le titre porté, tel qu'on le lit (vide : aucun) */
	FString TitrePorte() const;
	/** Tous les titres gagnés : objectifs de vie, plans, Légende */
	TArray<TPair<FName, FString>> Titres() const;
	/** Mobile La Dette : ce qui reste à payer, intérêts compris */
	int32 GetDette() const;
	int32 GetDeparts() const { return Departs; }
	/** Paliers de Légende gardés par « Partir et revenir » (insigne pour toujours) */
	int32 GetLegendesGardees() const { return LegendesGardees; }
	int32 GetPlansReussis() const { return PlansReussis; }
	int32 GetPlansRates() const { return PlansRates; }
	bool PeutPartir(FString* Raison = nullptr) const;
	// ---- T23 : le Plan du coup ----
	/** Une ligne de Data/Plans.csv (aucun : « Faire le maximum ») */
	FName GetPlan() const { return Plan; }
	/** Une ligne de Data/Commandes.csv : l'objet du Client ou du Trophée */
	FName GetCible() const { return Cible; }
	/** Les objets volés et gardés */
	const TArray<FName>& GetVitrine() const { return Vitrine; }
	/** Peut-il viser cet objet avec ce plan ? (niveau ; un trophée est du butin) */
	/** Un plan « pret = 0 » (Data/Plans.csv) reste caché et refusé tant que le jeu ne permet pas de le réussir */
	static bool PlanOuvert(FName NomPlan);
	bool PeutViser(FName NomPlan, FName NomCible, FString* Raison = nullptr) const;
	/** Le plan de la dernière partie finie : -1 sans plan, 0 raté, 1 réussi */
	int32 GetDernierVerdict() const { return DernierVerdict; }
	FName GetDernierPlan() const { return DernierPlan; }
	/** Places de sac en plus : mobile La Fortune, et le départ d'une Légende */
	int32 PlacesSac() const;
	/** Un policier déjà ouvert le reste quand le voleur repart du niveau 1 */
	bool PoliceGardee() const { return Departs > 0; }
	const FString& GetMessage() const { return Message; }
	// ---- T36 : les grades ----
	/** Son grade de policier en ce moment (1 : Gardien … 7) : celui de son niveau, moins ce qu'un rapport de bavure lui a retiré */
	int32 GetGrade() const { return Grade; }
	bool GradeSuspendu() const { return GradesPerdus > 0; }
	uint8 GetGradesPerdus() const { return GradesPerdus; }
	/** Serveur : revenu d'une coupure : se déconnecter n'efface pas un rapport de bavure */
	void ServeurReprendreGradesPerdus(uint8 Perdus) { GradesPerdus = Perdus; ServeurActualiserGrade(); }
	/** Son grade ouvre-t-il cet objet, ce pouvoir, cette part de l'armoire (Data/Grades.csv) ? Sinon la raison, lisible */
	bool GradeOuvre(FName Quoi, FString* Raison = nullptr) const;

	// ---- Demande du joueur ----
	/** Choisir ou changer de mobile (le camp est celui du mobile) ; au salon seulement */
	void DemanderMobile(FName Mobile);
	/** Porter une signature, en la payant si elle n'est pas à lui */
	void DemanderSignature(FName Nom);
	/** Porter un titre gagné (aucun : NAME_None) */
	void DemanderTitre(FName Nom);
	void DemanderRembourser(int32 Dollars);
	/** « Partir et revenir » (GDD 01 §4.2) : le voleur repart du niveau 1 */
	void DemanderPartir();
	/** T26 : E tenue (ou lâchée) sur un lieu qu'il vient de voler : laisser sa marque */
	void DemanderSigner(bool bTenir);
	/** T26 : il se tient dans un lieu volé par lui, pas encore signé */
	bool PeutSigner() const { return bSignable; }
	/** T26 : ce que sa notoriété gardée change pour lui (nul : pas de carrière) */
	static const HotPointCarriereTables::FPalierNotoriete* PalierDe(const AActor* PionOuEtat);
	/** Choisir son plan avant de partir (aucun : NAME_None), avec l'objet visé s'il en faut un */
	void DemanderPlan(FName NomPlan, FName NomCible);

	// ---- Serveur seulement (sans effet chez un client) ----
	bool ServeurChoisirMobile(FName Mobile, FString* Raison = nullptr);
	bool ServeurChoisirSignature(FName Nom, FString* Raison = nullptr);
	bool ServeurPorterTitre(FName Nom, FString* Raison = nullptr);
	/** Rend ce qui a été payé (jamais plus que la dette ni que son argent propre) */
	int32 ServeurRembourser(int32 Dollars);
	bool ServeurPartirEtRevenir(FString* Raison = nullptr);
	bool ServeurChoisirPlan(FName NomPlan, FName NomCible, FString* Raison = nullptr);
	void ServeurAjouterVitrine(FName Objet);
	void ServeurDefinirSignable(bool bOui) { bSignable = bOui; }
	/** Une source de Data/Notoriete.csv, bornée par partie ; rend ce qui a compté [%] */
	float ServeurNoterNotoriete(FName Source, float Valeur = 1.f);
	/** Une source de Data/MeritePolice.csv ; rend ce qui a compté */
	float ServeurNoterMerite(FName Source, float Valeur = 1.f);
	/** Il a extrait ou il est rentré libre : la notoriété en jeu est gardée */
	/** BonusPct : la part en plus d'un plan réussi (Le gros coup) */
	void ServeurEncaisser(float BonusPct = 0.f);
	/** T36 : après un changement de niveau, un rapport de bavure ou un début de partie */
	void ServeurActualiserGrade();
	/** Arrêté ou mort : la notoriété en jeu est perdue ; arrêté, il en perd aussi un peu de la gardée */
	void ServeurPerdreEnJeu(bool bArrete);
	/** Fait avancer une mesure (Data/Mesures.csv) et donne les paliers atteints */
	void ServeurAvancerMesure(FName Mesure, double Valeur = 1.0);
	void ServeurNoterRival(const FString& Nom, FName Raison);
	/** Faux s'il n'était pas un rival */
	bool ServeurRivalBattu(const FString& Nom);
	/** Une partie neuve commence : rien en jeu, plafonds remis à zéro */
	void ServeurDebutPartie();
	/** Le bilan : fortune, mesures lues sur la feuille d'XP, mérite gardé, ligne de journal. PlanReussi : -1 sans plan, 0 raté, 1 réussi */
	void ServeurFinDePartie(const FHotPointXpPartie& Feuille, const FHotPointLigneBilan& Ligne, FName Plan = NAME_None, int32 PlanReussi = -1);
	/** Les jours passés sans jouer (Maintenant : secondes depuis 1970) */
	void ServeurUsure(int64 Maintenant);
	void ServeurProfilNeuf();

	//~ INarrativeSavableComponent
	virtual void PrepareForSave_Implementation() override;
	virtual void Load_Implementation() override;
	//~ UActorComponent
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Server, Reliable)
	void RpcChoisirMobile(FName Mobile);
	UFUNCTION(Server, Reliable)
	void RpcSignature(FName Nom);
	UFUNCTION(Server, Reliable)
	void RpcTitre(FName Nom);
	UFUNCTION(Server, Reliable)
	void RpcRembourser(int32 Dollars);
	UFUNCTION(Server, Reliable)
	void RpcPartir();
	UFUNCTION(Server, Reliable)
	void RpcPlan(FName NomPlan, FName NomCible);
	UFUNCTION(Server, Reliable)
	void RpcSigner(bool bTenir);

	bool EstServeur() const;
	UHotPointSalon* Salon() const;
	bool Refuser(const FString& Texte, FString* Raison);
	FHotPointMobileCarriere& Mobile(bool bPolice) { return bPolice ? MobilePolice : MobileVoleur; }
	void EcrireMesure(FHotPointMobileCarriere& M, FName Mesure, double Valeur) const;
	/** Les valeurs d'état (niveau, notoriété gardée), puis les paliers atteints, l'un après l'autre */
	void Evaluer(bool bPolice);
	/** Ce qu'une source peut encore donner dans cette partie */
	float Borner(FName Source, float Delta, float Plafond);

	UPROPERTY(Replicated, SaveGame)
	FHotPointMobileCarriere MobileVoleur;
	UPROPERTY(Replicated, SaveGame)
	FHotPointMobileCarriere MobilePolice;
	/** Gardée, de 0 à 100 % */
	UPROPERTY(Replicated, SaveGame)
	float Notoriete = 0.f;
	UPROPERTY(Replicated)
	float NotorieteEnJeu = 0.f;
	UPROPERTY(Replicated, SaveGame)
	float Merite = 0.f;
	/** Peut descendre sous zéro (bavures) */
	UPROPERTY(Replicated)
	float MeriteEnJeu = 0.f;
	UPROPERTY(Replicated)
	uint8 Grade = 1;
	/** Retirés jusqu'à la fin de la partie */
	UPROPERTY(Replicated)
	uint8 GradesPerdus = 0;
	/** T31 : au moins une bavure dans cette partie (serveur) */
	bool bBavureEnJeu = false;
	/** T107 : combien, pour la retenue sur sa solde */
	int32 BavuresEnJeu = 0;
	double DernierTitreS = 0.0;
	UPROPERTY(Replicated, SaveGame)
	int64 DollarsExtraits = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 Trahisons = 0;
	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointLigneJournal> Journal;
	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointRival> Rivaux;
	// ---- T22 ----
	UPROPERTY(Replicated, SaveGame)
	FName Signature;
	/** Payées (la gratuite est à tout le monde) */
	UPROPERTY(Replicated, SaveGame)
	TArray<FName> Signatures;
	UPROPERTY(Replicated, SaveGame)
	FName Titre;
	/** Titres gagnés hors des objectifs de vie (plans, Légende) */
	UPROPERTY(Replicated, SaveGame)
	TArray<FName> TitresGagnes;
	/** La Dette : déjà payé, et intérêts ajoutés */
	UPROPERTY(Replicated, SaveGame)
	int32 DettePayee = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 DetteInterets = 0;
	/** Ce qui était payé à la dernière usure : un versement depuis, et les intérêts s'arrêtent pour cette absence */
	UPROPERTY(SaveGame)
	int32 DettePayeeVue = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 Departs = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 LegendesGardees = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 PlansReussis = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 PlansRates = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 RivauxBattus = 0;
	// ---- T23 ----
	UPROPERTY(Replicated, SaveGame)
	FName Plan;
	UPROPERTY(Replicated, SaveGame)
	FName Cible;
	UPROPERTY(Replicated, SaveGame)
	TArray<FName> Vitrine;
	UPROPERTY(Replicated)
	FName DernierPlan;
	UPROPERTY(Replicated)
	int32 DernierVerdict = -1;
	UPROPERTY(Replicated)
	bool bSignable = false;
	UPROPERTY(Replicated)
	FString Message;

	/** Dernière écriture du profil [secondes depuis 1970] : l'usure se compte depuis elle */
	UPROPERTY(SaveGame)
	int64 DerniereVue = 0;

	/** Ce que chaque source a déjà donné dans cette partie */
	TMap<FName, float> DejaCompte;
	/** Notoriété gagnée ou perdue pour de bon dans cette partie (journal) */
	float RenomPartie = 0.f;
};
