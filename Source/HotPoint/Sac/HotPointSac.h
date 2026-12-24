// Le sac d'un personnage (S6 ; fiche TASKS/T06s-argent-sac-rangement.md, « Mise d'accord du 11/11 », S1, S3, E1, P2, L1, L3) :
// composant posé par le serveur (UHotPointSacs) sur chaque personnage joueur, répliqué.
//
// Ce qu'il tient (serveur ; le détail n'est envoyé qu'au propriétaire) : l'argent sans plafond, 6 emplacements, la poche sûre.
// Ce que tout le monde reçoit : la taille du sac de butin (0 à 4), le palier de charge (0 à 3), « abîmé », « policier ».
//
// Ce qu'il fait :
//   - charge → vitesse (D-S6-2) : marche et course de ce personnage, chez le serveur ET chez son joueur (même palier répliqué :
//     la prédiction du déplacement reste juste, voir Prison/HotPointMouvement.h) ; très lourd : ni course ni saut (par le canal
//     « objet lourd » du composant d'arrestation, celui de l'élément M1 de cette fiche) ;
//   - butin visible (> 200 $) → recherché (GD §8 : objet illégal, comme une arme sortie) et `OnButinPorte` (Heat : oubli × 0,5) ;
//   - G (joueur local) : appui court = poser le butin, maintenu = le lancer (D-S6-4 ; Payday 2 et 3) ; le serveur vérifie et décide ;
//   - règle du créateur du 11/11 (GD §1, §4, §8, §9) : mis à terre, il GARDE son sac ; tué, son sac se détache et reste où il est mort
//     4 min ; menotté, il garde son sac et un voleur peut le lui prendre (geste de Prison : ServeurPrendre) ; arrestation confirmée :
//     90 % du butin saisi, il garde 10 % (et la poche sûre) pour son personnage suivant, rien au sol ; départ du joueur : tout tombe (L3) ;
//   - ce qui se voit (D-S6-7) : sac à dos du pack sur le dos ; au-delà de 200 $, le sac de sport du pack à sa place, à la taille du
//     butin, abîmé s'il vient d'un voleur mis à terre ; il se balance (corps physiques du pack) ; caché au joueur lui-même (première
//     personne) ;
//   - sons du pack (fermeture éclair) à chaque ajout ou retrait.
// Le policier a le même sac (soins, équipement) mais ne porte jamais de butin (D-S6-11).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sac/HotPointSacContenu.h"
#include "Sac/HotPointSacModeles.h"
#include "HotPointSac.generated.h"

class AHotPointPersonnage;
class ACharacter;
class UHotPointArrestation;
namespace HotPointSerrures { struct FSerrure; }
class AHotPointSacAuSol;
class USkeletalMeshComponent;

/** Pourquoi un sac quitte son porteur */
UENUM()
enum class EHotPointChuteSac : uint8
{
	Pose,     // G (poser ou lancer)
	Tue,      // tué : tout le sac se détache et reste 4 min là où il est mort (GD §1, §4) ; la poche sûre suit le joueur
	Depart    // le personnage disparaît (joueur parti) : tout le sac ; la poche sûre suit le joueur
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointSac : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSac();

	/** Le sac d'un personnage (nul s'il n'en a pas) */
	static UHotPointSac* De(const AActor* Acteur);

	// ---- Lecture : le contenu (serveur et propriétaire) ----

	const FHotPointContenuSac& GetContenu() const { return Contenu; }
	int32 GetArgent() const { return Contenu.Argent; }
	/** AS1 : l'argent porté chaud et froid (la piste lit ces deux nombres pour le plancher de chaleur) */
	int32 ArgentChaud() const { return FMath::Min(Contenu.Argent, Contenu.ArgentChaud); }
	int32 ArgentFroid() const { return FMath::Max(0, Contenu.Argent - Contenu.ArgentChaud); }
	int32 GetValeurButin() const { return Contenu.ValeurButin(); }

	// ---- Lecture : ce que tout le monde reçoit ----

	uint8 GetTailleButin() const { return TailleButin; }
	uint8 GetPalierCharge() const { return PalierCharge; }
	bool EstAbime() const { return bAbime; }
	bool EstPolicier() const { return bPolice; }

	/** Les facteurs de vitesse du palier : marche, course (0 : pas de course) ; bSaut faux : pas de saut */
	void Facteurs(float& Marche, float& Course, bool& bSaut) const;

	/** Les sacs vus sur le personnage (nuls sur un serveur dédié) */
	USkeletalMeshComponent* GetMeshDos() const { return MeshDos; }
	USkeletalMeshComponent* GetMeshButin() const { return MeshButin; }

	// ---- Serveur ----

	/** Peut-on lui donner au moins un de cet objet ? L'argent (PIECES) entre toujours chez un voleur ; un policier ne reçoit pas de butin */
	bool PeutRecevoir(FName Objet) const;

	/** Donne de l'argent (bChaud : volé en forçant ou avec une alarme) ; faux s'il est refusé (policier) */
	bool AjouterArgent(int32 Montant, bool bChaud);

	/**
	 * Donne un objet du catalogue (Data/SacObjets.csv). `Valeur` < 0 : tirée par le serveur dans la fourchette. Un contenant est
	 * ouvert tout de suite : son argent, puis ce qu'il donne (selon sa chance). Renvoie combien n'ont pas tenu (objet inconnu : tout).
	 */
	int32 RecevoirObjet(FName Objet, int32 Quantite = 1, int32 Valeur = -1);

	/** Verse un contenu (sac ramassé) : l'argent entre, les objets selon la place ; ce qui ne tient pas reste dans `Source` */
	bool Verser(FHotPointContenuSac& Source);

	/** G : pose (ou lance) le butin ; nul si c'est refusé (en voiture, neutralisé, sans butin, policier, trop tôt, un sac déjà posé) */
	AHotPointSacAuSol* ServeurPoser(bool bLancer = false);

	/** Le sac tombe (tué, départ) ; nul s'il n'y avait rien (ou policier) */
	AHotPointSacAuSol* ServeurLacher(EHotPointChuteSac Raison);

	/**
	 * GD §1 et §9 : un menotté garde son sac ; un voleur peut le lui prendre pendant ses 90 s (le geste, Maj + E, est à Prison) :
	 * il prend le butin (argent et objets de valeur ; ce qui ne tient pas reste au menotté). L'équipement et la poche sûre restent.
	 * Faux si ce porteur n'est pas menotté, si `Preneur` est lui-même, un policier (la police saisit à la confirmation), ou sans butin.
	 */
	bool ServeurPrendre(AActor* Preneur);

	/** Y a-t-il du butin à lui prendre ? (toutes les machines : le message du geste de Prison) */
	bool PeutEtrePris() const { return bAButin; }

	/**
	 * Arrestation confirmée (Prison, SaisirButin) : `PartSaisie` (1 : Arrestation.csv de Prison ; négative : 100 − arrestation_garde_pct
	 * de Sac.csv, 0) du butin, les outils et les soins saisis (scellés) ; seule sa poche sûre est rendue à son personnage suivant ; rien
	 * ne tombe au sol. Renvoie la valeur saisie.
	 */
	int32 ServeurArrestationConfirmee(float PartSaisie = -1.f);

	/** Retour au QG après une arrestation (Prison, TransferAuQG) : ce qu'il a gardé passe dans ce sac (kit déjà donné ; sinon le kit le prend) */
	void ServeurReprendreGarde();

	/** Retire des objets du sac (serveur ; doses de relevage utilisées, outil consommé) ; renvoie combien ont été retirés */
	int32 ServeurRetirer(FName Objet, int32 Quantite);

	/**
	 * L'extraction réussie (système d'extraction, GD §1, §10) : tout le butin sort ; renvoie sa valeur (argent sale du profil) et, dans
	 * `PartChaude`, la part de l'argent volée chaude (la commission du blanchiment en dépend, GD §7.4). L'équipement reste : extraire
	 * avec son équipement, c'est le garder (GD §7.3) ; le profil le lit dans le contenu.
	 */
	int32 ServeurExtraire(bool bTempsBonus, int32* PartChaude = nullptr);

	/** L'équipement emporté, préparé au salon (GD §7.3) : remplace le contenu ; `ObjetPocheSure` va dans la poche sûre */
	void ServeurChargerEquipement(const TArray<FName>& Objets, FName ObjetPocheSure);

	/** Fin de partie (45:00, ou arrêté par les militaires) : tout ce qui est porté est perdu, sauf la poche sûre ; renvoie la valeur perdue */
	int32 ServeurFinDePartie();

	/**
	 * Arrêté par les militaires (44:00-45:00, GD §1 ; UHotPointForces::OnArreteParMilitaires de S10) : butin porté et équipement emporté
	 * saisis (scellés « MILITAIRES »), sauf la poche sûre ; rien au sol. Renvoie la valeur saisie.
	 */
	int32 ServeurArreteParMilitaires(const AActor* Militaire);

	/**
	 * Payer (commerces de S13) : l'argent froid d'abord, puis le chaud (l'argent sale paie aussi, réponse C du créateur du 07/11).
	 * Faux, et rien n'est pris, s'il n'a pas assez ; un policier ne paie pas (vrai sans rien prendre).
	 */
	bool ServeurPayer(int32 Montant);

	// ---- T49 : le trousseau ----

	bool ACle(FName Cle) const { return Contenu.Cles.ContainsByPredicate([Cle](const FHotPointCle& C) { return C.Cle == Cle; }); }
	bool PlaceCle() const { return Contenu.Cles.Num() < Contenu.PlacesCles; }
	/** Serveur : une clé entière de ce lieu entre au trousseau ; faux (et il lit pourquoi) s'il est plein, ou pour un policier */
	bool ServeurRecevoirCle(FName Cle, FName Lieu);
	/** Serveur : la clé qui ouvre cette serrure perd un usage ; faux s'il n'en a plus aucune */
	bool ServeurUserCle(const HotPointSerrures::FSerrure& Serrure, FName Lieu);
	/** Serveur : retire les clés dont la serrure a été changée ; bDire : il l'apprend */
	void ServeurTrierCles(bool bDire);
	/** Serveur : jeter (posée à ses pieds, un équipier peut la prendre) ou mettre en poche sûre ; faux s'il ne l'a pas ou ne peut pas */
	bool ServeurGererCle(FName Cle, FName Lieu, bool bJeter);
	/** Joueur local : il demande */
	void DemanderCle(FName Cle, FName Lieu, bool bJeter) { ServeurDemandeCle(Cle, Lieu, bJeter); }

	/** Joueur local : l'anneau ouvert (touche tenue), la clé visée, ce qu'il en fera en relâchant (0 rien, 1 poche sûre, 2 jeter), et le dernier mot du serveur */
	bool bTrousseau = false;
	int32 ChoixCle = 0;
	int32 GesteCle = 0;
	FString AvisCles;

	/** Le nombre d'emplacements (GD §4 : améliorables par le niveau et les compétences ; le système de progression l'appelle) */
	void ServeurDefinirEmplacements(int32 Nombre);

	/** Le butin porté vient d'un sac abîmé (ramassé après une mise à terre) : le sac de butin vu l'est aussi */
	void ServeurMarquerAbime();

	/** Essais : remplace le contenu */
	void ServeurDefinirContenu(const FHotPointContenuSac& Nouveau);

	/**
	 * 05.5 (04/12) : le joueur du pack (sa base réécrit sa vitesse entre deux pas) : facteur de la borne de vitesse du palier pour
	 * l'allure du pas (marche ou course) ; 1 au palier léger
	 */
	float FacteurVitesse(bool bCourse) const;
	/** 05.5 : la course est permise (pas au palier très lourd) */
	bool PermetCourse() const { return PalierCharge < HotPointSacPalier::TresLourd; }
	/** 05.5 : le palier de charge (0 à 3, répliqué à tous) */
	int32 GetPalier() const { return PalierCharge; }
	/** 05.5 : à chaque nouvelle vie du joueur du pack, le kit de son camp (et ce qui le suit) : appelé par le serveur à la réapparition */
	void ServeurRedonnerKit();
	/** 05.5 (essais réseau) : le joueur local demande au prochain pas de poser (0) / lancer (1), ou triche : 3 demandes d'un coup (2) */
	void DemanderAuProchainPas(int32 Quoi) { DemandeProchainPas = Quoi; }
	/** 05.5 : pas bornés par le poids depuis le début (essais) */
	int32 GetPasBornes() const { return NbPasBornes; }

	// ---- Joueur local ----

	/** G relâché : demande au serveur de poser ou de lancer le butin (le clavier l'appelle ; public pour les essais) */
	void DemanderPoser(bool bLancer = false);

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float Delta, ELevelTick TypeTick, FActorComponentTickFunction* Fonction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

protected:
	UFUNCTION(Server, Reliable)
	void ServeurDemandePoser(bool bLancer);

	UFUNCTION(Server, Reliable)
	void ServeurDemandeCle(FName Cle, FName Lieu, bool bJeter);

	/** Clé reçue, usée, morte, refusée : lui seul le lit */
	UFUNCTION(Client, Reliable)
	void ClientAvisCles(const FString& Texte);

	/** Un son du pack au porteur, chez chaque machine proche */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastSon(uint8 Quel);

private:
	AHotPointPersonnage* Personnage() const;
	/** 05.3 (04/12) : le porteur, ancien personnage ou joueur du pack, et ce qu'on lit de lui sans dépendre de sa classe */
	ACharacter* Porteur() const;
	bool PorteurEnVoiture() const;
	bool PorteurNeutralise() const;
	bool PorteurMort() const;
	UHotPointArrestation* ArrestationDuPorteur() const;
	/** 05.5 : joueur du pack : borne le pas à la vitesse du palier, à la fin de chaque pas (serveur et joueur) */
	UFUNCTION()
	void SurPasPack(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse);
	bool bPasPackLie = false;
	bool bSautPackPermis = true;
	int32 DemandeProchainPas = -1;
	int32 NbPasBornes = 0;
	bool EstServeur() const;

	/** Le sac à dos de ce joueur : 02 pour un policier ; 01 ou 02 pour un voleur, selon son numéro de joueur (de la variété dans la rue) */
	EHotPointModeleSac ModeleDos() const;

	/** Le camp lu maintenant (serveur : l'état du joueur ; ailleurs : la valeur répliquée) */
	bool EstPolicierMaintenant() const;
	double HeureServeur() const;

	/** Serveur : après chaque changement du contenu : taille, palier, butin visible, réseau */
	void ApresChangement();

	/** Serveur : à terre, menotté, camp */
	void Surveiller();

	/** Serveur et joueur local : la vitesse du palier */
	void AppliquerVitesse();

	/** Joueur local : la touche G */
	void LireToucheG();

	/** Joueur local : l'anneau du trousseau */
	void LireTrousseau();
	void FermerTrousseau();
	FVector2D MouvementCles = FVector2D::ZeroVector;
	double FinAvisCles = 0.0;

	/** Machines qui affichent : les sacs vus sur le personnage */
	void MettreAJourApparence();

	/** Serveur : le kit de départ du camp (sans salon : proposition du QG, E1), et la poche sûre gardée d'un personnage précédent */
	void DonnerKitDeDepart();

	/** Serveur : un son du pack chez chaque machine proche (sauf pendant le kit de départ) */
	void Son(EHotPointSonSac Quel);
	bool bSilence = false;

	UFUNCTION()
	void OnRep_Apparence();

	/** Le contenu : propriétaire seulement (COND_OwnerOnly) */
	UPROPERTY(Replicated)
	FHotPointContenuSac Contenu;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	uint8 TailleButin = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	uint8 PalierCharge = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	bool bAbime = false;

	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	bool bPolice = false;

	/** Il porte du butin (même invisible, sous 200 $) : envoyé à tous pour le geste « prendre son sac » d'un menotté */
	UPROPERTY(Replicated)
	bool bAButin = false;

	// ---- Serveur ----
	bool bButinVisible = false;
	bool bEtaitMort = false;
	bool bKitDonne = false;
	/** Le camp pour lequel le kit a été donné (un joueur rangé dans l'autre camp reçoit le sien) */
	bool bKitPolice = false;
	double DerniereDemandeGS = -1000.0;
	/** Vrai tant que ce sac a changé la vitesse du personnage (palier > 0), pour la rendre au palier 0 */
	bool bVitesseChangee = false;
	bool bObjetLourdMis = false;

	// ---- Joueur local ----
	bool bGEnfonce = false;
	double DebutGS = 0.0;

	// ---- Apparence ----
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> MeshDos;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> MeshButin;

	int32 TailleAffichee = -1;
	int32 PoliceAffichee = -1;
	int32 AbimeAffiche = -1;
};
