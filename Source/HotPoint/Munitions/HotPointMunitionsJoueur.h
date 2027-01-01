// La réserve de munitions tenue par notre serveur (atelier B, chose 16 ; méthode : fiche TASKS/TR1-regles-atelier-b.md ; problème :
// fiche TJ1 « le chargeur du serveur perdait une recharge »). Sans lien avec un personnage : le composant se pose sur n'importe quel
// acteur ; l'arme en main se lit par IHotPointTireur (UHotPointTireurPersonnage sur le joueur du pack, déjà posé par la session Joueur).
//
//   - FHotPointRegistreMunitions (pur, sans monde) : le chargeur de chaque arme portée et la réserve par CALIBRE (Armes.csv :
//     chargeur, rechargement_s, calibre ; Munitions.csv : depart, plafond). Seules entrées : Donner, DonnerArme, DemanderRecharge,
//     Avancer (la recharge finit : le plus petit de « ce qui manque » et « ce qui reste en réserve » passe au chargeur), Tirer,
//     ChangerArme (coupe une recharge), Perdre (mort, arrestation : tout est rendu à l'appelant, pour tomber au sol 4 min, §19).
//   - UHotPointMunitionsJoueur : le registre chez le serveur, l'intention « je recharge » (ServerRecharger, appel fiable), l'état
//     envoyé au seul propriétaire (OnEtatMunitions : la session Joueur recopie ces nombres dans le sac et le chargeur du pack).
//     LE SERVEUR FAIT FOI ; le sac affiché le suit, jamais l'inverse.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointMunitionsJoueur.generated.h"

/** Pourquoi une demande est refusée (sans aucun effet) */
UENUM()
enum class EHotPointRefusMunitions : uint8
{
	Aucun,
	/** Arme absente d'Armes.csv, sans chargeur (couteau), pas portée, ou pas celle que le serveur voit en main */
	ArmeInconnue,
	ChargeurPlein,
	/** Plus aucune munition de son calibre en réserve */
	SansReserve,
	/** Cette recharge est déjà en cours (demande doublée) */
	DejaEnCours,
	ChargeurVide,
	/** Chargeur vide et recharge pas finie */
	EnRecharge
};

/** Ce qu'un joueur portait, rendu à sa mort ou à son arrestation (pour tomber au sol : lot 05) */
struct FHotPointMunitionsPortees
{
	/** Calibre → balles en réserve */
	TMap<FName, int32> Reserve;
	/** Arme → balles dans son chargeur */
	TMap<FName, int32> Chargeurs;
};

/** Le registre des munitions d'un joueur (serveur) */
struct FHotPointRegistreMunitions
{
	TMap<FName, int32> Chargeurs;
	TMap<FName, int32> Reserve;
	FName ArmeEnRecharge;
	double DebutRechargeS = 0.0;
	double FinRechargeS = 0.0;
	/** T114 « le geste net » : l'heure du « clic » du chargeur (le signal), et si l'unique essai de cette recharge est pris */
	double ClicRechargeS = 0.0;
	bool bGesteFait = false;
	/** T13 : la durée d'une recharge multipliée par cela, et les balles légères qu'il porte en plus */
	float FacteurRecharge = 1.f;
	int32 LegeresEnPlus = 0;
	/** T16 : par arme, ce que ses accessoires font au chargeur et à la recharge (1 : rien) */
	TMap<FName, float> FacteurChargeur;
	TMap<FName, float> FacteurRechargeArme;

	/** Le chargeur de cette arme, accessoires compris */
	int32 CapaciteMontee(FName Arme, int32 Base) const
	{
		const float* F = FacteurChargeur.Find(Arme);
		return F && Base > 0 ? FMath::Max(1, FMath::RoundToInt(Base * *F)) : Base;
	}

	/** Ajoute des balles à la réserve d'un calibre, sans dépasser le plafond (Munitions.csv) ; rend le nombre pris */
	int32 Donner(FName Calibre, int32 Nombre);
	/** Une arme portée et son chargeur (< 0 : plein) ; faux si l'arme n'a pas de chargeur */
	bool DonnerArme(FName Arme, int32 Balles = -1);
	/** « Je recharge » : commence la recharge (fin à rechargement_s moins la tolérance) ; sinon la raison, sans aucun effet */
	EHotPointRefusMunitions DemanderRecharge(FName Arme, double MaintenantS);
	/** Fait avancer le temps : la recharge finie transfère ce qui manque, dans la limite de la réserve ; vrai si elle vient de finir */
	bool Avancer(double MaintenantS);
	/** Un tir de cette arme (une balle) ; pendant une recharge, s'il reste des balles, la recharge est abandonnée */
	EHotPointRefusMunitions Tirer(FName Arme, double MaintenantS);
	/** L'arme en main change : une recharge d'une autre arme est coupée (rien n'est transféré) ; vrai si une recharge a été coupée */
	bool ChangerArme(FName ArmeEnMain);
	/** Mort ou arrestation : tout est retiré et rendu */
	FHotPointMunitionsPortees Perdre();

	int32 GetChargeur(FName Arme) const { const int32* N = Chargeurs.Find(Arme); return N ? *N : 0; }
	int32 GetReserve(FName Calibre) const { const int32* N = Reserve.Find(Calibre); return N ? *N : 0; }
	bool EstEnRecharge() const { return !ArmeEnRecharge.IsNone(); }

	/** T114 : la note d'un appui à HeureS pour un clic à ClicS : 0 raté, 1 bien, 2 parfait (Data/Mecaniques/GesteNet.csv) */
	static int32 JugerGeste(double HeureS, double ClicS);
	static float ReglageGeste(const TCHAR* Nom, float Defaut);
	/** Le second appui sur R : la recharge raccourcie selon la note ; -1 : rien à juger (pas de recharge, essai déjà pris, appui bien
	 *  avant le clic, heure impossible) et l'essai reste libre sauf s'il est déjà pris */
	int32 GesteRecharge(double HeureS, double MaintenantS);
	/** Les données d'une arme (Armes.csv) ; faux si elle n'a pas de chargeur */
	static bool LireArme(FName Arme, int32& Capacite, float& DureeS, FName& Calibre);
	/** La marge de la recharge (Data/Munitions/Registre.csv, tolerance_recharge_pct) [0..0,9] */
	static float Tolerance();
};

/** Les balles d'une arme ou d'un calibre (état envoyé au joueur) */
USTRUCT()
struct FHotPointBallesMunitions
{
	GENERATED_BODY()

	UPROPERTY()
	FName Nom;
	UPROPERTY()
	int32 Balles = 0;

	bool operator==(const FHotPointBallesMunitions& O) const { return Nom == O.Nom && Balles == O.Balles; }
};

/** L'état des munitions du joueur, envoyé à lui seul (la session Joueur le recopie dans le pack) */
USTRUCT()
struct FHotPointEtatMunitions
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FHotPointBallesMunitions> Chargeurs;
	UPROPERTY()
	TArray<FHotPointBallesMunitions> Reserve;
	UPROPERTY()
	FName ArmeEnRecharge;
	/** Fin de la recharge en cours, heure du serveur [s] */
	UPROPERTY()
	float FinRechargeS = 0.f;
	/** Le « clic » du chargeur de cette recharge, heure du serveur [s] (T114) */
	UPROPERTY()
	float ClicRechargeS = 0.f;
	/** Augmente à chaque changement (le joueur sait si son affichage est à jour) */
	UPROPERTY()
	uint16 Version = 0;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurEtatMunitions, const FHotPointEtatMunitions& /*Etat*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurMunitionsPerdues, const FHotPointMunitionsPortees& /*Portees*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurRefusMunitions, FName /*Arme*/, EHotPointRefusMunitions /*Raison*/);

UCLASS(ClassGroup = (HotPoint), meta = (BlueprintSpawnableComponent))
class UHotPointMunitionsJoueur : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointMunitionsJoueur();

	static UHotPointMunitionsJoueur* De(const AActor* Acteur);

	// ---- Serveur ----

	/** L'équipement de départ (Munitions.csv : `depart` de chaque calibre ; les armes : DonnerArme) */
	void ServeurDonnerDepart();
	/** T16 : les accessoires des armes emportées : chargeur et recharge (à appeler avant de donner les armes) */
	void ServeurAccessoires(const TArray<struct FHotPointMontage>& Montages);
	int32 ServeurDonner(FName Calibre, int32 Nombre);
	bool ServeurDonnerArme(FName Arme, int32 Balles = -1);
	/** « Je recharge » (aussi par l'intention ServerRecharger) : refusé sans effet si ce n'est pas l'arme que le serveur voit en main */
	EHotPointRefusMunitions ServeurDemanderRecharge(FName Arme);
	/** Un tir : vrai si une balle part (UHotPointTirPack::ServeurTirer la demande au lieu de son compte du chargeur) */
	bool ServeurTirer(FName Arme, EHotPointRefusMunitions* Raison = nullptr);
	/** Mort ou arrestation confirmée : tout est retiré, rendu par OnPerdues (au sol 4 min, lot 05) */
	FHotPointMunitionsPortees ServeurPerdre();

	const FHotPointRegistreMunitions& GetRegistre() const { return Registre; }
	int32 GetNbRefus() const { return NbRefus; }

	/** Chez le joueur : l'intention « je recharge » (touche R ; appel fiable, dans l'ordre des tirs) */
	UFUNCTION(Server, Reliable)
	void ServerRecharger(FName Arme);

	/** T114 : le second appui sur R, à l'heure du serveur vue par le joueur ; le serveur juge */
	UFUNCTION(Server, Reliable)
	void ServerGesteRecharge(float HeureS);

	/** L'état reçu (chez le joueur) ou publié (chez le serveur) */
	const FHotPointEtatMunitions& GetEtat() const { return Etat; }

	/** Serveur et joueur : l'état a changé (la session Joueur recopie ces nombres dans le sac et le chargeur du pack) */
	FHotPointSurEtatMunitions OnEtatMunitions;
	/** Serveur : ce qu'il portait (mort, arrestation) */
	FHotPointSurMunitionsPerdues OnPerdues;
	/** Serveur : une demande refusée (journal, tricheur) */
	FHotPointSurRefusMunitions OnRefus;

	/** Serveur, à chaque image (et les essais) : l'arme en main change → une recharge d'une autre arme est coupée ; recharge finie → chargeur rempli */
	void ServeurSuivre();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	double Maintenant() const;
	bool EstServeur() const;
	/** L'arme que le serveur voit en main (IHotPointTireur) ; None : personne ne le dit (alors l'arme annoncée est crue) */
	FName ArmeEnMain() const;
	void Publier();
	/** T13 : ses compétences, lues avant chaque don et chaque recharge */
	void LireBonus();
	EHotPointRefusMunitions Refus(FName Arme, EHotPointRefusMunitions Raison);

	UFUNCTION()
	void OnRep_Etat();

	FHotPointRegistreMunitions Registre;
	FName DerniereArmeEnMain;
	int32 NbRefus = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	FHotPointEtatMunitions Etat;
};
