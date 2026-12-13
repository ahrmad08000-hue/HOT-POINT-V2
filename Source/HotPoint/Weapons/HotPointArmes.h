// Les armes d'un personnage (T05a, T05b, S8 « T05c » ; module Weapons ; GAME_DESIGN §6 et §8 ; fiche TASKS/T05c-armes-tir.md).
// Une seule classe, réglée par Armes.csv (chiffres de jeu) et les tables d'S8 (Armes_Tir, Armes_Visuels, Armes_Reglages).
//
// Le SERVEUR décide de tout ; le client demande et ne prédit que ce qu'il voit et entend (UHotPointArmesVisuel).
//   - Deux emplacements, couteau compris (GD §6) : au départ COUTEAU et PISTOLET. Touches 1 et 2 (et la molette) prennent l'un ou l'autre.
//     Sortir une arme prend `sortie_s` (Armes_Tir.csv) : le serveur refuse le tir avant. Une arme à feu sortie dehors est un objet
//     illégal (événement OnObjetIllegalSorti + crime ObjetIllegalSorti : recherché, sans chaleur, GD §8).
//   - Ramasser une 3e arme (E sur une AHotPointArmeAuSol) remplace l'arme en main, qui tombe au sol avec son chargeur. Un policier qui
//     ramasse une arme la saisit (scellés). Une arme trouvée en fouille arrive par ServeurRecevoirButin.
//   - Munitions : deux stocks (LEGER, LOURD : Munitions.csv), un chargeur par arme portée ; rechargement (R, ou tout seul à chargeur
//     vide) sur un chronomètre du serveur ; changer d'arme l'annule ; la police IA a des munitions illimitées.
//   - Le tir vérifié par le serveur malgré le retard (T05b) : le client envoie ses yeux, sa visée, l'instant où il voit les autres et
//     le numéro du tir ; le serveur borne l'œil et l'instant (bornes de Tir.csv, qu'un joueur honnête n'atteint jamais), vérifie la
//     cadence sur l'instant annoncé (des tirs groupés par le réseau gardent leur espacement), calcule LUI-MÊME la dispersion (graine =
//     numéro du tir + sel de la vie : le client prédit la même), rejoue les capsules à l'instant vu, trace chaque plomb (le premier mur
//     arrête la balle), applique dégâts (avec la chute selon la distance), chaleur (une rafale ne compte qu'une fois), balle sur une
//     voiture ou une vitre (IHotPointCibleBalle) ; puis envoie à tous ce qu'il faut voir (MulticastTir) et au tireur s'il a touché.
//   - Visée (clic droit) : envoyée au serveur (elle resserre la dispersion), vue des autres (pose).
// La police IA appelle ServeurChoisirArme / ServeurDonnerArme / ServeurTirer directement : même règle pour tout le monde.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "Data/HotPointLignesJeu.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "HotPointArmes.generated.h"

class APawn;
class UInputComponent;
class AHotPointArmeAuSol;
class UHotPointArmesVisuel;

/** La matière touchée par une balle (pour l'effet et le son de l'impact) */
UENUM()
enum class EHotPointSurfaceBalle : uint8
{
	Air,
	Beton,
	Metal,
	Bois,
	Verre,
	Personnage
};

/** Ce que tout le monde doit voir d'un tir (envoyé par le serveur ; le tireur l'a déjà prédit) */
USTRUCT()
struct FHotPointTirVu
{
	GENERATED_BODY()

	/** Les yeux du tireur selon le serveur (les effets partent de la bouche du canon affichée) */
	UPROPERTY()
	FVector_NetQuantize Oeil;

	/** Le bout de chaque plomb (l'impact, ou la portée) */
	UPROPERTY()
	TArray<FVector_NetQuantize> Fins;

	UPROPERTY()
	TArray<FVector_NetQuantizeNormal> Normales;

	/** EHotPointSurfaceBalle de chaque plomb */
	UPROPERTY()
	TArray<uint8> Surfaces;

	UPROPERTY()
	uint16 Numero = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointArmes : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointArmes();

	/** Le composant d'un acteur (nul s'il n'en a pas) */
	static UHotPointArmes* De(const AActor* Acteur);

	/** La tête du tireur, d'où part la balle (1re comme 3e personne) : le haut de sa capsule (accroupi compris), sinon ses yeux */
	static FVector PointDeTir(const AActor* Tireur);
	/** 03.21 (R13, créateur 15/11) : la police fait la loi : la balle d'un policier (joueur ou IA) ne blesse ni un civil ni un joueur
	 *  non recherché ; un recherché et un policier (tir ami : règle à part) la reçoivent normalement. Décidé par le serveur, pour
	 *  les deux chemins de tir (cette arme et le joueur du pack). */
	static bool BalleDePoliceSansEffet(const AActor* Tireur, const AActor* Victime);
	/** Le rayon de la caméra ne compte qu'à partir du plan de la tête : rien entre la caméra à l'épaule et le tireur n'est touché */
	static FVector DebutRayon(const FVector& Oeil, const FVector& Direction, const FVector& Tete)
	{
		return Oeil + Direction * FMath::Max(0.0, FVector::DotProduct(Tete - Oeil, Direction));
	}
	/** La famille d'impact d'une surface touchée (matière physique, maillage, acteur) : la même au serveur et dans la prédiction */
	static EHotPointSurfaceBalle SurfaceBalle(const FHitResult& Touche);
	/** D'où et vers où vise le joueur : la caméra montrée (à l'épaule en 3e personne), sinon ses yeux ; le regard de la souris */
	void RegardTireur(FVector& Oeil, FRotator& Regard) const;

	/**
	 * Les balles d'un tir, telles que les voit cette machine (prédiction du client, effets) : (1) le rayon de la caméra compté à partir
	 * du plan de la tête, (2) un obstacle entre la tête et ce point arrête la balle. Le monde seulement, personnages compris (traçage
	 * « Visibility ») ; le serveur, lui, rejoue les capsules à l'instant du tir (ServeurTirer).
	 */
	static void TracerBalles(const UWorld* Monde, const AActor* Tireur, const FVector& Oeil, const TArray<FVector>& Directions, float PorteeCm,
		TArray<FVector>& Fins, TArray<FVector>& Normales, TArray<uint8>& Surfaces);

	/** Serveur : ce personnage peut-il agir (ni à terre, ni menotté, ni étourdi) ? (grenades, autres systèmes) */
	bool PeutAgir() const { return ServeurPeutAgir(); }
	/** Serveur : recalcule la marche (arme en main, étourdissement d'une grenade) */
	void ServeurActualiserVitesse() { AppliquerFacteurVitesse(); }


	// ---- L'arme en main et les deux emplacements ----

	/** L'arme en main (une ligne d'Armes.csv) */
	FName GetArme() const { return Arme; }
	bool TrouverLigneArme(FName Nom, FHotPointLigneArme& LigneOut) const;
	bool TrouverLigneArme(FHotPointLigneArme& LigneOut) const { return TrouverLigneArme(Arme, LigneOut); }

	/** L'arme en main est une arme à feu (elle a un chargeur dans Armes.csv) */
	bool EstArmeAFeu() const;

	/** Les deux armes portées (emplacement 0 = touche 1, 1 = touche 2) ; NAME_None : vide */
	FName GetEmplacement(int32 Index) const { return Index == 0 ? Emplacement1 : (Index == 1 ? Emplacement2 : NAME_None); }
	/** L'emplacement de l'arme en main (0 ou 1 ; -1 : aucune) */
	int32 GetIndexEnMain() const;
	bool Porte(FName Nom) const { return !Nom.IsNone() && (Emplacement1 == Nom || Emplacement2 == Nom); }

	/** Le joueur change d'arme (par son nom) : sur un client, demande au serveur ; sur le serveur, change tout de suite */
	void ChoisirArme(FName NouvelleArme);
	/** Touche 1 ou 2 (0 ou 1) ; la molette passe à l'autre */
	void ChoisirEmplacement(int32 Index);

	/**
	 * Serveur seulement : prend en main une arme portée (une arme d'Armes.csv, debout, à pied). Un policier IA peut prendre une arme
	 * qu'il ne porte pas (son équipement est donné par le central : elle remplace celle en main). Sortir une arme à feu dehors = objet illégal.
	 */
	bool ServeurChoisirArme(FName NouvelleArme, double InstantDemande = -1.0);

	/**
	 * Serveur seulement : donne une arme (fouille, armoire du commissariat, policier IA, essais). Elle va dans un emplacement vide, sinon
	 * elle remplace l'arme en main, qui tombe au sol. Une arme déjà portée : ses balles vont dans la réserve. `ChargeurDonne` < 0 : plein.
	 * Renvoie vrai si elle est prise.
	 */
	bool ServeurDonnerArme(FName Nom, int32 ChargeurDonne = -1, bool bPrendreEnMain = true);

	/** Serveur seulement : ramasse une arme au sol (E) ; un policier la saisit (scellés). Renvoie vrai si elle est prise ou saisie. */
	bool ServeurRamasser(AHotPointArmeAuSol* AuSol);

	/** Serveur seulement : le kit de réapparition (couteau en main, pistolet rangé et chargé, 36 balles légères, aucune lourde) */
	void ServeurKitDepart();

	/**
	 * Serveur seulement : une arme ou des munitions trouvées en fouille (catégories ARME et MUNITIONS de Butin.csv), à remettre au
	 * bandit. Renvoie ce qui n'a pas pu être pris (0 : tout pris). Appelé par la remise du butin (S6).
	 */
	static int32 ServeurRecevoirButin(APawn* Bandit, FName Categorie, FName Objet, int32 Quantite);

	/** Tout est dehors dans le prototype (hypothèse 3 de la fiche T05b) ; T06a branchera les intérieurs ici */
	bool EstDehors() const { return true; }

	// ---- Les munitions (serveur ; répliquées au propriétaire) ----

	/** Balles dans le chargeur de l'arme à feu en main ; couteau en main : celui de l'arme à feu rangée (T05b : le pistolet rangé) */
	int32 GetChargeur() const;
	/** Balles dans le chargeur de l'arme en main (0 pour le couteau) et dans celui de l'autre arme portée */
	int32 GetChargeurEnMain() const { return Chargeur; }
	int32 GetChargeurAutre() const { return ChargeurAutre; }
	/** Balles en réserve pour le calibre léger (compatibilité T05b) */
	int32 GetReserve() const { return ReserveLegere; }
	int32 GetReserveLourde() const { return ReserveLourde; }
	int32 GetReserveCalibre(FName Calibre) const;
	bool EstEnRechargement() const { return bRecharge; }

	/** Le joueur recharge (touche R) : sur un client, demande au serveur */
	void Recharger();

	/** Serveur seulement : lance le rechargement si le chargeur n'est pas plein et que la réserve n'est pas vide ; renvoie vrai s'il démarre */
	bool ServeurRecharger();

	/** Serveur seulement : une boîte de munitions ; la réserve ne dépasse jamais le plafond du calibre ; renvoie ce qui a été pris */
	int32 ServeurAjouterMunitions(FName Calibre, int32 Nombre);

	// ---- La visée (clic droit) ----

	/** Vise (sur la machine du joueur : tout de suite ; au serveur : demandé) */
	void Viser(bool bOui);
	bool ServeurViser(bool bOui);
	/** Vise-t-il ? Chez le joueur : sa touche ; ailleurs : la valeur du serveur */
	bool EstEnVisee() const;

	// ---- Le coup (T05a) ----

	void Frapper();
	bool ServeurFrapper();

	// ---- Le tir ----

	/** Le joueur tire (clic gauche, arme à feu en main) : sur un client, prédit le tir et l'envoie ; sur le serveur, tire tout de suite */
	void Tirer();

	/** Le clic gauche du joueur local (entrées et essais) : appuyé = frapper ou tirer (tenu : automatique), relâché = cesser */
	void Gachette(bool bAppuyee) { if (bAppuyee) { AppuiPrincipal(); } else { RelachePrincipal(); } }

	/**
	 * Serveur seulement : vérifie l'état, la sortie, la cadence et le chargeur, rejoue les cibles à l'instant `TempsVue` (borné), disperse
	 * et trace chaque plomb (le premier mur l'arrête), applique dégâts, chaleur et balles sur les voitures et les vitres.
	 * Renvoie vrai si le tir est parti (touché ou non). `Numero` sert à la graine de la dispersion (0 : le numéro suivant du serveur).
	 */
	bool ServeurTirer(const FVector& Oeil, const FVector& Direction, double TempsVue, uint16 Numero = 0);

	/** La direction d'un plomb : la visée, dispersée d'un cône `DispersionDeg` (+ le cône des plombs), d'après la graine du tir */
	FVector DirectionDispersee(const FVector& Visee, uint16 Numero, int32 Plomb, float DispersionDeg, float ConePlombsDeg) const;

	/** La dispersion [deg] de l'arme en main maintenant (sur la machine qui la demande : serveur, ou joueur local pour sa prédiction) */
	float DispersionActuelle() const;

	/** La position du personnage à cet instant du serveur, d'après l'historique (serveur) ; la position actuelle si l'historique ne couvre pas */
	FVector PositionA(double Temps) const;

	/** Instant auquel ce client voit les autres, en heure du serveur : ce qu'il envoie avec un tir (chez lui) ; « maintenant » sur le serveur */
	double TempsVueEstime() const;

	/** Chez le joueur local : le chargeur prédit (le chargeur reçu moins les tirs envoyés que le serveur n'a pas encore traités) */
	int32 GetChargeurPredit() const;
	/** L'arme en main affichée chez le joueur local (sa demande en cours, sinon celle du serveur) */
	FName GetArmeAffichee() const;

	/** Coups et tirs comptés sur le serveur (essais, télémétrie) */
	int32 GetNbCoups() const { return NbCoups; }
	int32 GetNbTouches() const { return NbTouches; }
	int32 GetNbTirs() const { return NbTirs; }
	int32 GetNbTirsTouches() const { return NbTirsTouches; }
	int32 GetNbTirsRefuses() const { return NbTirsRefuses; }
	int32 GetNbPlombsTouches() const { return NbPlombsTouches; }
	/** Plombs que la caméra voyait toucher, arrêtés par un obstacle entre la tête du tireur et le point visé (3e personne) */
	int32 GetNbPlombsArretesTete() const { return NbPlombsArretesTete; }
	int32 GetNbMulticastsTir() const { return NbMulticastsTir; }
	/** Chez le tireur : touches confirmées par le serveur (marqueur) */
	int32 GetNbTouchesConfirmees() const { return NbTouchesConfirmees; }
	/** Le temps passé par le serveur dans ServeurTirer (essai de charge) [s] */
	double GetTempsServeurTirs() const { return TempsServeurTirs; }

	UHotPointArmesVisuel* GetVisuel() const { return Visuel; }

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

protected:
	UFUNCTION(Server, Reliable)
	void ServeurDemandeFrapper();

	UFUNCTION(Server, Reliable)
	void ServeurDemandeTirer(FVector_NetQuantize Oeil, FVector_NetQuantizeNormal Direction, double TempsVue, uint16 Numero);

	UFUNCTION(Server, Reliable)
	void ServeurDemandeChoisirArme(FName NouvelleArme, double TempsVue);

	UFUNCTION(Server, Reliable)
	void ServeurDemandeRecharger();

	UFUNCTION(Server, Reliable)
	void ServeurDemandeViser(bool bOui);

	/** Ce que tout le monde voit d'un tir (non fiable : un effet perdu ne compte pas) */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastTir(const FHotPointTirVu& Vu);

	/** Un coup de couteau (geste et son chez tous) */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastCoup(bool bTouche);

	/** Le rechargement commence (geste et son chez tous) */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRecharge(float Duree);

	/** Au tireur : son tir a touché (marqueur) ; bATerre : la cible est tombée */
	UFUNCTION(Client, Unreliable)
	void ClientTouche(bool bATerre);

	UFUNCTION()
	void SurRepArme();

	UFUNCTION()
	void SurRepEmplacements();

	/** Le personnage vient d'être pris en main par un joueur : on branche les touches */
	UFUNCTION()
	void SurRedemarrage(APawn* Pion);

private:
	friend class UHotPointArmesVisuel;

	// ---- Entrées (joueur local) ----
	void BrancherEntrees();
	void AppuiPrincipal();
	void RelachePrincipal();
	void AppuiVisee();
	void RelacheVisee();
	void Touche1();
	void Touche2();
	void MoletteAutre();
	/** Chez le joueur local : tire si l'arme, la cadence et le chargeur prédits le permettent (clic, ou tenu en automatique) */
	void TenterTirLocal();

	// ---- État ----
	bool ServeurPeutAgir() const;
	bool MunitionsIllimitees() const;
	bool EstPolice() const;
	bool LireTir(FName Nom, FHotPointLigneArmeTir& Out) const;
	int32& ReserveDe(FName Calibre);
	void SurFinRechargement();
	void AnnulerRechargement();
	void AppliquerFacteurVitesse();
	void DiffuserSortie(const FHotPointLigneArme& L);
	/** Met une arme en main (serveur) : chargeurs échangés, sortie chronométrée, rechargement annulé */
	void PrendreEnMain(int32 Index, double InstantDemande);
	/** Pose une arme au sol devant le personnage (serveur) */
	AHotPointArmeAuSol* Lacher(FName Nom, int32 ChargeurLache);
	/** La vitesse au sol rapportée à la course (0 à 1) et « en l'air » */
	void LireMouvement(float& Vitesse01, bool& bEnLAir) const;
	/** L'ouverture (la dispersion ajoutée par les derniers tirs) à cet instant, après son retour */
	float OuvertureA(double Temps, const FHotPointLigneArmeTir& T, float OuvertureDerniere, double DernierTirS) const;

	struct FPositionNotee
	{
		double Temps = 0.0;
		FVector Position = FVector::ZeroVector;
	};

	UPROPERTY(ReplicatedUsing = SurRepArme)
	FName Arme;

	UPROPERTY(ReplicatedUsing = SurRepEmplacements)
	FName Emplacement1;

	UPROPERTY(ReplicatedUsing = SurRepEmplacements)
	FName Emplacement2;

	UPROPERTY(Replicated)
	int32 Chargeur = 0;

	UPROPERTY(Replicated)
	int32 ChargeurAutre = 0;

	UPROPERTY(Replicated)
	int32 ReserveLegere = 0;

	UPROPERTY(Replicated)
	int32 ReserveLourde = 0;

	UPROPERTY(Replicated)
	bool bRecharge = false;

	/** La visée décidée par le serveur (vue des autres ; le joueur garde sa touche) */
	UPROPERTY(Replicated)
	bool bVisee = false;

	/** Le sel de la vie (graine de la dispersion), au propriétaire seulement */
	UPROPERTY(Replicated)
	int32 SelVie = 0;

	/** Le dernier numéro de tir traité par le serveur (parti ou refusé), au propriétaire */
	UPROPERTY(Replicated)
	uint16 DernierNumeroTraite = 0;

	/** Les chiffres du tir de T05b (Data/Tir.csv), lus au départ */
	FHotPointLigneTir Tir;
	bool bTirValide = false;

	// serveur
	/** La visée demandée par le joueur (clic droit tenu), gardée pendant un rechargement ou un changement d'arme */
	bool bViseeDemandee = false;
	double DernierCoupS = -1.0e9;
	double DernierTirAnnonceS = -1.0e9;
	/** Le dernier tir de chaque emplacement : la cadence est celle de l'arme (changer d'arme et revenir ne la contourne pas) */
	double DernierTirEmplacement[2] = { -1.0e9, -1.0e9 };
	double SortieS = -1.0e9;
	double DebutRafaleS = -1.0e9;
	float OuvertureServeur = 0.f;
	uint16 NumeroServeur = 0;
	int32 NbCoups = 0;
	int32 NbTouches = 0;
	int32 NbTirs = 0;
	int32 NbTirsTouches = 0;
	int32 NbTirsRefuses = 0;
	int32 NbPlombsTouches = 0;
	int32 NbPlombsArretesTete = 0;
	/** Le dernier tir parti au serveur (ses impacts) */
	FHotPointTirVu DernierTirVu;
	int32 NbMulticastsTir = 0;
	double TempsServeurTirs = 0.0;
	FTimerHandle DelaiRechargement;
	TArray<FPositionNotee> Historique;

	// joueur local
	TWeakObjectPtr<UInputComponent> EntreesBranchees;
	bool bAppuiPrincipal = false;
	bool bViseeLocale = false;
	bool bTirAutoEnCours = false;
	uint16 NumeroLocal = 0;
	double DernierTirLocalS = -1.0e9;
	double DernierTempsVueEnvoye = -1.0e9;
	double SortieLocaleS = -1.0e9;
	float OuvertureLocale = 0.f;
	FName ArmeDemandee;
	double ArmeDemandeeS = -1.0e9;
	int32 NbTouchesConfirmees = 0;

	/** L'affichage (bras, arme, effets, sons, écran) : absent sur un serveur dédié */
	UPROPERTY(Transient)
	TObjectPtr<UHotPointArmesVisuel> Visuel;
};
