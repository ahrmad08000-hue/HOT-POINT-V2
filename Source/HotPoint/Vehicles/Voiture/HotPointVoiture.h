// LA voiture de POINT CHAUD : une seule conduite pour toutes les voitures.
//
// Conduite V2 (fiche T02z-conduite-V2, audit du QG du 30/10) : la conduite est celle du plugin DriftVehicleKit du pack
// (Plugins/DriftVehicleKit, copié de D:\ingenering\PACK_CONDUITE) : son composant UDVKVehicleComponent (rayons-ressorts, pneus, moteur,
// boîte, différentiels, freins, aides) et ses tableaux de voitures. La voiture est montée comme le pion du projet de démonstration du
// pack (DVKGame_Host, DVKVehiclePawn) : une boîte de (empattement + 160 cm) × (voie + 10 cm) × 60 cm, son centre à 55 cm du sol, avec
// la masse, le centre de gravité et l'inertie du tableau. Pas de carrosserie (T02z-MANQUANT.md) : à l'écran, la boîte et 4 roues en
// formes de base du moteur (cube, cylindres), à la taille de la voiture ; les roues braquent et suivent la route.
//
// Réseau : le serveur décide. Le conducteur lit son clavier et envoie ses touches au serveur (30 fois par seconde). Le serveur fait un
// pas du plugin à chaque pas de la physique (60 par seconde, pas fixe) ; Unreal fait suivre son état aux copies des joueurs
// (mouvement répliqué). Chaque copie fait seulement la partie « ressorts » du pas (elle tient sur ses roues comme celle du serveur,
// sans contrarier ses corrections). Les voitures posées dans une carte ne sont prises par personne : on y monte avec E (libre) ou en la
// volant (garée, E maintenu).
//
// Deux conduites (fiche T02p, 31/10) : la conduite NEUVE, écrite par nous pour les poursuites (FHotPointConduitePoursuite,
// Data/ConduitePoursuite.csv), au départ ; celle du plugin du pack, gardée pour comparer (touche F7 du tour d'essai ; les essais
// HotPoint.T02z.* la choisissent eux-mêmes). Même partage serveur / copies : le serveur fait le pas complet de la conduite en service,
// les copies ses ressorts seuls. Le mode est décidé par le serveur et répliqué ; chaque conduite pose sa boîte, sa masse, son centre de
// gravité et son inertie. Les réglages de la conduite neuve sont lus sur le fil du jeu (relus toutes les 0,5 s dans l'éditeur) et
// passés au pas de la physique sous un verrou ; le pas rend une photo de son état au fil du jeu (GetConduitePoursuite).
//
// Pour les poursuites (fiche T02p, tâche 7 ; points d'accroche des tâches T02h / T02i d'Ibrahim, sans toucher à ses dossiers), le
// serveur seul : un choc mesuré (OnChoc : l'autre acteur, la vitesse de rapprochement selon la normale, le point), un interrupteur
// « moteur cassé » (répliqué : plus de gaz ni de turbo, le volant et les freins marchent encore), le type de voiture (ligne de
// Data/Vehicules.csv : la boîte bleue pour la police, rouge pour un bandit, grise sinon).
//
// Les effets du pack (fiche T02q, tâche 4) : un composant UHotPointEffetsVoiture, créé sur chaque machine qui a un écran (jamais sur un
// serveur dédié), mis à jour à chaque image après le son ; il ne fait que lire l'état déjà répliqué (Tableau, vitesse du corps, type,
// roues). Deux ajouts pour lui, décidés par le serveur : Tableau.bTurbo (le turbo pousse en ce moment) et, à chaque choc diffusé par
// OnChoc, un multicast non fiable (MulticastChoc : point, normale, vitesse du choc) pour les étincelles chez tous les joueurs.
//
// Le plugin DVKPresentation du PluginPackage (fiche T02s, tâche 4) : un composant UHotPointPresentationDVK, créé au premier besoin et
// seulement sur la voiture que conduit le joueur de cette machine (jamais sur un serveur dédié), mis à jour à chaque image après les
// effets : vibrations de la manette (et chaque choc diffusé par MulticastChoc), écran du pack (touche J de l'outil d'essai ; notre
// tableau de bord est alors caché), pose du rig de caméra du pack (touche K). Il ne lit que l'état déjà répliqué ; rien de nouveau ne
// passe par le réseau.

#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Pawn.h"
#include "HAL/CriticalSection.h"
#include "Player/HotPointInteractif.h"
#include "Vehicles/Degats/HotPointDegatsVisibles.h"
#include "Weapons/HotPointCibleBalle.h"
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"
#include "Vehicles/Voiture/HotPointEntreesVoiture.h"
#include "Vehicles/Voiture/HotPointPredictionVoiture.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Voiture/HotPointStyleTC4.h"
#include "HotPointVoiture.generated.h"

class UHotPointVisuel3D;
struct FHotPointCarrosserie;

class UBoxComponent;
class UStaticMeshComponent;
class UDVKDriftScoreComponent;
class UDVKVehicleComponent;
class UDVKVehicleDataAsset;
class UHotPointSonVoiture;
class UHotPointEffetsVoiture;
class UHotPointPresentationDVK;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UGameViewportClient;
class SWidget;
class AHotPointPersonnage;
class AHotPointVoiture;
struct FBodyInstanceAsyncPhysicsTickHandle;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurVolee, AHotPointVoiture* /*Voiture*/, AHotPointPersonnage* /*Voleur*/);
/** Un choc du corps de la voiture (serveur) : l'autre acteur (une voiture, le décor), la vitesse de rapprochement selon la normale
 *  juste avant le choc [km/h], le point touché et la normale (tournée vers la voiture), dans le monde */
DECLARE_MULTICAST_DELEGATE_FiveParams(FHotPointSurChoc, AHotPointVoiture* /*Voiture*/, AActor* /*Autre*/, float /*VitesseRelativeKmh*/, FVector /*Point*/, FVector /*Normale*/);

/** La vitesse du corps notée à une image (fil du jeu, serveur) : la vitesse d'avant un choc (OnChoc) */
struct FHotPointVitesseNotee
{
	/** L'image (GFrameCounter) et le temps de jeu [s] */
	uint64 Image = 0;
	double Temps = 0.0;
	/** Vitesse du centre de masse [cm/s], rotation [rad/s], centre de masse [cm], dans le monde */
	FVector Vitesse = FVector::ZeroVector;
	FVector Rotation = FVector::ZeroVector;
	FVector Centre = FVector::ZeroVector;

	/** La vitesse du point Point du corps [cm/s] */
	FVector AuPoint(const FVector& Point) const { return Vitesse + FVector::CrossProduct(Rotation, Point - Centre); }
};

/** La conduite en service (T02p) : la conduite neuve de poursuite (écrite par nous), ou celle du plugin du pack (pour comparer) */
UENUM()
enum class EHotPointModeConduite : uint8
{
	Poursuite,
	Pack
};

/** Ce que le serveur calcule et que toutes les machines affichent ou font entendre (tableau de bord, son), en petit */
USTRUCT()
struct FHotPointTableauVoiture
{
	GENERATED_BODY()

	/** Régime du moteur [tr/min] et rapport (-1 marche arrière, 0 point mort) */
	UPROPERTY()
	uint16 Regime = 0;
	/** Heure serveur du début de l’entrée validée. Négative hors geste. */
	UPROPERTY()
	double DebutSiege = -1.;
	UPROPERTY()
	int8 AngleGlisse = 0;
	UPROPERTY()
	bool bPivot = false;
	UPROPERTY()
	int8 Rapport = 1;
	/** Charge (la pédale qui fait avancer, 0 à 255) et crissement des pneus (0 à 255) */
	UPROPERTY()
	uint8 Charge = 0;
	UPROPERTY()
	uint8 Crissement = 0;
	/** Nitro restante [%] */
	UPROPERTY()
	uint8 Nitro = 100;
	/** Réception validée par la simulation de conduite du serveur. */
	UPROPERTY()
	uint8 GainSautPct = 0;
	/** Score de dérive du plugin : la dérive en cours, son multiplicateur (×10), le total encaissé */
	UPROPERTY()
	int32 Derive = 0;
	UPROPERTY()
	uint8 Multiplicateur = 10;
	UPROPERTY()
	int32 DeriveTotale = 0;
	/** Moteur allumé : quelqu'un la conduit (joueur ou pilote automatique) */
	UPROPERTY()
	bool bMoteur = false;
	/** Le turbo (conduite neuve) ou la nitro (pack) pousse en ce moment (T02q : la flamme et la secousse des caméras du pack) */
	UPROPERTY()
	bool bTurbo = false;
	/** Conduite par un pilote automatique (IA d'essai, essais), sans joueur au volant (T02q [4.7] : les gyrophares de la police IA d'essai
	 *  seulement, sur toutes les machines) */
	UPROPERTY()
	bool bPiloteAuto = false;
};

UCLASS()
class HOTPOINT_API AHotPointVoiture : public APawn, public IHotPointInteractif, public IHotPointCibleBalle
{
	GENERATED_BODY()

public:
	AHotPointVoiture();

	/** Demi-dimensions de la boîte physique [cm] : X la longueur, Y la largeur, Z la hauteur (le personnage descend à côté) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HotPoint")
	FVector DemiBoiteCm;

	/** Garée : y monter, c'est la voler (E maintenu, crime « vol de voiture ») ; une voiture déjà conduite ne l'est plus */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "HotPoint")
	bool bGaree = true;

	/** Avant FinishSpawning, pour charger directement le bon modèle. */
	void PreparerModele(FName Ligne) { if (HasAuthority() && !HasActorBegunPlay()) NomVoiture = Ligne.ToString(); }

	/** Le serveur attribue les clés du garage. Elles expirent à la première prise du volant. */
	void ServeurDonnerCles(const TArray<APlayerState*>& Joueurs);
	bool DepartFerme() const { return bDepartFerme; }
	bool ALesCles(const APawn* Joueur) const;
	bool DoitForcer(const APawn* Joueur) const;
	float DureeMontee(const APawn* Joueur, float VolS) const;
	void ServeurOuvrir();

private:
	UPROPERTY(Replicated)
	bool bDepartFerme = false;

	TArray<TWeakObjectPtr<APlayerState>> ClesDepart;
	void RetirerCles();

public:

	// ---- Monter, descendre, voler (serveur) ----

	AHotPointPersonnage* GetConducteur() const { return Conducteur; }
	void DefinirConducteur(AHotPointPersonnage* NouveauConducteur);
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const APawn* Pion) const override;
	virtual void Interagir(APawn* Pion) override;
	/** TC1 E21 (12/11) : le geste de forcer (garée) ou d'ouvrir de force (conduite) pendant le maintien de E (UHotPointGestesVoiture) */
	virtual void DebutMaintien(APawn* Pion) override;
	virtual void FinMaintien(APawn* Pion, bool bTermine) override;

	/** Diffusé sur le serveur quand un joueur vole cette voiture */
	FHotPointSurVolee OnVolee;

	/** Touche E au volant : demande au serveur de descendre */
	void EntreeDescendre();

	// ---- Lecture (écran, caméra, essais) ----

	UBoxComponent* GetCorps() const { return Corps; }
	/** Le composant de conduite du plugin */
	UDVKVehicleComponent* GetConduite() const { return Conduite; }
	/** La voiture en service (nom, fiche) : celle des tableaux du plugin (mode pack), ou la conduite neuve (« Conduite poursuite », cylindres du CSV) */
	const FHotPointVoitureDVKInfo& GetInfoVoiture() const { return ModeConduite == EHotPointModeConduite::Poursuite ? InfoPoursuite : Info; }
	/** La conduite en service a ses réglages (tableaux du plugin, ou ligne DEFAUT de Data/ConduitePoursuite.csv) : elle roule */
	bool EstVoitureValide() const { return ModeConduite == EHotPointModeConduite::Poursuite ? bPoursuiteValide : bVoitureValide; }
	/** Vitesse vers l'avant [cm/s] et [km/h] (négative en marche arrière) */
	float GetVitesseAvantCmS() const;
	float GetVitesseKmh() const;
	/** Vitesse au sol, dans le plan horizontal [km/h] */
	float GetVitesseSolKmh() const;
	/** Glissement : angle entre le nez et la trajectoire [degrés], au dernier pas de la conduite en service (serveur) */
	float GetGlisseDeg() const;
	void DebutInstallationTC4();
	float ImpactTC4(float& Sens) const;
	float ChargePneuTC4(int32 Roue) const;
	void ExporterTC4();
	const FHotPointMesuresPoursuite& MesuresCompteurTC4() const { return PoursuiteJeu.Mesures(); }
	/** Roues au sol au dernier pas de la physique */
	int32 GetRouesAuSol() const;
	/** Régime du moteur [tr/min] et rapport engagé (-1 marche arrière), au dernier pas de la conduite en service (serveur ; virtuels
	 *  pour la conduite neuve, qui n'a pas de boîte) */
	float GetRegime() const;
	int32 GetRapport() const;
	/** L'anti-dérapage du jeu d'origine au dernier pas : son freinage le plus fort (0 à 1, serveur ; 0 avec la conduite neuve) */
	float GetEsc() const;
	/** Réserve de turbo (conduite neuve) ou de nitro (pack), 0 à 1 (sur une copie de joueur : celle du tableau de bord reçu) */
	float GetTurbo01() const;
	/** Vitesse de rotation autour du haut de la voiture [degrés/s] (positive : vers la droite) */
	float GetLacetDegS() const;
	/** Le tableau de bord (calculé par le serveur, le même sur toutes les machines) : nitro, dérive, régime, rapport, charge, crissement */
	const FHotPointTableauVoiture& GetTableau() const { return Tableau; }
	/** T02t : le joueur de cette machine prédit cette voiture (sa propre voiture, invité, hp.Voiture.Prediction 1) */
	bool EstPredite() const;
	/** T02t : les recalages de cette voiture depuis le début (joueur qui la prédit) */
	FHotPointMesuresRecalage GetMesuresRecalage() const;
	/** 08.21 (essai du client tricheur, HotPoint.Voiture.TricheEntrees) : ce client envoie au serveur des touches hors bornes, par les deux
	 * chemins (touches simples et touches datées) */
	void EssaiTricheEntrees(float Gaz, float Volant);
	/** 08.21, serveur : touches hors bornes reçues (ramenées dans les bornes, notées) */
	int32 GetNbEntreesHorsBornes() const { return NbEntreesHorsBornes; }
	/** Le texte du tableau de bord de celui qui conduit (vitesse, rapport, régime ; nitro ; dérive) */
	FString TexteTableauBord() const;

	/** Même widget pour le jeu et la mesure de couverture du HUD. */
	TSharedRef<SWidget> CreerCompteur();
	/** Le tableau de bord est à l'écran (sur la machine du conducteur) */
	bool TableauBordAffiche() const { return EcranTableau.IsValid(); }
	/** Le son de la voiture (moteur, pneus, vent), calculé par notre code */
	UHotPointSonVoiture* GetSon() const { return Son; }
	/** Angle des roues avant à l'écran [degrés] */
	float GetBraquageDeg() const { return BraquageAffiche; }
	/** Roulis et tangage de la caisse [degrés] */
	FVector2D GetPencheDeg() const { return PencheDeg; }
	/** Les touches en service (celles du conducteur sur le serveur) */
	const FHotPointEntreesVoiture& GetEntrees() const { return Entrees; }
	/** Le sol sous le centre de la voiture, dans son repère, et sa demi-longueur [cm] : la caméra se place d'après eux */
	FVector GetSolSousCentreLocal() const;
	float GetDemiLongueurCm() const { return DemiBoiteCm.X; }
	/**
	 * La roue Index (0 AvG, 1 AvD, 2 ArG, 3 ArD) touche le sol au dernier pas de la physique (les ressorts sont calculés aussi sur les
	 * copies des joueurs) : vrai si elle touche, faux si elle est en l'air. PointOut : le bas de la roue à l'écran (un rayon de roue sous
	 * son centre, selon le haut de la voiture), au sol comme en l'air (T02q [4.2] : la fumée qui se dissipe suit la roue) ; NormaleOut :
	 * le haut de la voiture ; dans le monde. Voiture sans réglages ou roue absente : faux, PointOut et NormaleOut ne changent pas. Les
	 * machines qui ont un écran seulement (les roues à l'écran n'y bougent pas ailleurs).
	 */
	bool GetContactRoue(int32 Index, FVector& PointOut, FVector& NormaleOut) const;
	/**
	 * T02q (fumée des pneus) : vitesse de rotation de la roue Index (0 AvG, 1 AvD, 2 ArG, 3 ArD) [rad/s], positive en avançant. Conduite du
	 * pack, sur la machine qui calcule ses pneus (le serveur) : la rotation de la roue du plugin (elle patine ou se bloque). Ailleurs, une
	 * roue qui roule : la vitesse du corps au centre de la roue, le long de son sens de roulement, divisée par son rayon (glissement en long
	 * pris nul) ; c'est le cas de la conduite neuve sur toutes les machines (ses roues n'ont ni rotation ni glissement en long à elles) et
	 * des copies en conduite du pack (le plugin n'y calcule que ses ressorts) : ce que chaque machine tire du mouvement répliqué du corps.
	 * 0 si la voiture n'est pas prête. Lecture seule.
	 */
	float GetRotationRoue(int32 Index) const;
	/** Les effets du pack de cette voiture (T02q ; nul sur un serveur dédié et avant le début de sa partie) */
	UHotPointEffetsVoiture* GetEffets() const { return Effets; }
	/** Le plugin DVKPresentation sur cette voiture (T02s : vibrations, écran J, rig K) ; nul tant qu'elle n'a pas été conduite par le
	 *  joueur de cette machine */
	UHotPointPresentationDVK* GetPresentationDVK() const { return PresentationDVK; }
	/** Le limiteur du moteur de la conduite en service [tr/min] : celui de la voiture du pack, ou le régime virtuel le plus haut de la
	 *  conduite neuve (Data/ConduitePoursuite.csv, regime_max_rpm) ; 0 sans réglages */
	float GetRegimeLimite() const;

	// ---- Commandes (serveur) ----

	/**
	 * Les touches à appliquer (pilote automatique des essais) : le clavier n'est plus lu jusqu'à RendreLeClavier. bVolantAngle : le
	 * volant est un angle des roues (pilote du plugin, UDVKAIDriverComponent) : ni lissage du clavier ni aide à la direction, comme
	 * le pion de démonstration quand son pilote conduit.
	 */
	void DefinirEntrees(const FHotPointEntreesVoiture& NouvellesEntrees, bool bVolantAngle = false) { Entrees = NouvellesEntrees; bPiloteAuto = true; bVolantDirect = bVolantAngle; }
	void RendreLeClavier() { bPiloteAuto = false; bVolantDirect = false; }
	/** Pose la voiture à cette place, à plat, lancée à cette vitesse vers l'avant (retour au départ, essais) */
	void Teleporter(const FTransform& Cible, float VitesseAvantCmS = 0.f);
	/** Reconstruit la voiture NomVoiture depuis les tableaux du plugin */
	bool RechargerVoiture();
	/** Devient une autre voiture des tableaux du plugin (menu du tour d'essai, touche Tab) : ses réglages et sa forme, posée sur place (serveur) */
	bool ChoisirVoiture(const FString& Nom);
	/** La voiture des tableaux (sa ligne) ; vide : celle du départ (Data/VoitureDVK.csv) */
	const FString& GetNomVoiture() const { return NomVoiture; }
	/**
	 * L'anti-dérapage du jeu d'origine (option ajoutée au plugin, bGameEsc : PACK_CONDUITE, physique_specs.md P22b) : au départ, celui
	 * de Data/VoitureDVK.csv (clé anti_derapage) ; coupé, c'est le plugin tel quel. Outil d'essai : une touche pour comparer les deux
	 * (F6, UHotPointTourEssai) ; serveur.
	 */
	void DefinirAntiDerapage(bool bEnService);
	bool GetAntiDerapage() const { return bAntiDerapage; }
	/**
	 * Outil d'essai (T02u, F6 du tour d'essai en conduite neuve, hors version livrée) : l'entrée en glisse d'avant T02u (frein à main d'un
	 * coup, moteur coupé, 0,6 g) au lieu de la progressive, pour que le créateur compare ; serveur, répliqué (l'invité prédit pareil).
	 */
	void DefinirEntreeGlisseAncienne(bool bAncienne);
	bool GetEntreeGlisseAncienne() const { return bEntreeGlisseAncienne; }
	/**
	 * 29/11 (conduite rouverte : vitesse et drift) : la conduite d'avant la reprise (ligne AVANT_2911 de Data/ConduitePoursuite.csv, le
	 * 20/20 du 13/11) au lieu de la nouvelle (DEFAUT), pour que le créateur compare au volant (F12) ; serveur, répliqué (l'invité prédit
	 * avec les mêmes réglages)
	 */
	void DefinirConduiteAvant(bool bAvant);
	bool GetConduiteAvant() const { return bConduiteAvant; }
	/** F12 au volant (et l'essai réseau) : bascule la conduite d'avant ; chez l'invité, demandée au serveur, qui décide */
	void ToucheConduiteAvant();

	// ---- Les deux conduites (T02p) ----

	/**
	 * Change de conduite (serveur ; touche F7 du tour d'essai) : la vitesse est gardée, l'état de la conduite quittée est remis à zéro
	 * (elle repart de zéro quand on la reprend), la boîte, la masse, le centre de gravité et l'inertie sont ceux de la nouvelle ; les
	 * copies des joueurs suivent (OnRep_ModeConduite).
	 */
	void DefinirModeConduite(EHotPointModeConduite Mode);
	EHotPointModeConduite GetModeConduite() const { return ModeConduite; }
	/**
	 * Essais : la conduite de départ de toute voiture qui commence sa partie, avant la ligne de commande (-HotPointConduitePack) et le
	 * CSV (mode_pack_au_depart) ; bForcer faux : le choix normal revient.
	 */
	static void ForcerModePourEssai(bool bForcer, EHotPointModeConduite Mode = EHotPointModeConduite::Pack);
	/** La conduite neuve telle qu'au dernier pas de la physique (une copie, lue sur le fil du jeu : réglages, mesures) */
	const FHotPointConduitePoursuite& GetConduitePoursuite() const { return PoursuiteJeu; }

	// ---- Pour les poursuites (T02p, tâche 7 ; serveur) ----

	/**
	 * Diffusé sur le serveur à chaque choc du corps (OnComponentHit) : la vitesse de rapprochement des deux corps au point touché,
	 * selon la normale, juste avant le choc ; au plus un par autre acteur toutes les 0,25 s
	 */
	FHotPointSurChoc OnChoc;
	/** Moteur cassé (serveur ; répliqué) : plus de gaz ni de turbo, dans les deux conduites ; le volant et les freins marchent encore ;
	 *  moteur éteint au tableau de bord (Tableau.bMoteur faux) */
	void DefinirMoteurCasse(bool bCasse);
	bool EstMoteurCasse() const { return bMoteurCasse; }

	// ---- 08.5 à 08.8 : la vie (Vehicles/Degats/HotPointDegatsVoiture, serveur) et le contrat des dégâts visibles (B7, avec TC1) ----
	/** Les dégâts visibles, écrits par le serveur seul (6 octets répliqués) : l'image, la fumée, le feu et le son les lisent */
	const FHotPointDegatsVisibles& GetDegatsVisibles() const { return DegatsVisibles; }
	void ServeurEcrireDegatsVisibles(const FHotPointDegatsVisibles& Nouveaux);
	/** Turbo coupé : la vie est sous `turbo_coupe_pct` (10 %) de DegatsVoitures.csv (lu sur toutes les machines, au pas) */
	bool EstTurboCoupe() const;
	/** 08.8 : une balle (serveur) */
	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) override;
	/** Le type de voiture : une ligne de Data/Vehicules.csv (POLICE…, CIVILE_…, BANDIT_…) ; la boîte est teintée d'après lui */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "HotPoint")
	FName TypeVoiture = TEXT("CIVILE_SPORT");

	/** Utiliser le même dessin que la place de rue, même après le vol. Le type et les réglages de conduite restent inchangés. */
	UPROPERTY(ReplicatedUsing = OnRep_NomVoiture)
	bool bModeleDeRue = false;

	/** 27/12 : sa couleur quand elle vient de la circulation (alpha = propreté, 0 réservé à la laque du modèle) ; posée par le serveur avant FinishSpawning */
	UPROPERTY(ReplicatedUsing = OnRep_NomVoiture)
	FLinearColor TeinteRue = FLinearColor(0.f, 0.f, 0.f, 0.f);

	/** 27/12, serveur : crochetée ou prise à son conducteur : l'antivol ne sonne pas (Piste) */
	bool bVolDiscret = false;

	/** T80 : véhicule du passeur, conduit par le serveur (fourgon, navette) : personne ne prend son volant ; on monte à l'arrière
	 *  (Partie/Filieres). Posé par le serveur avant FinishSpawning */
	UPROPERTY(Replicated)
	bool bDuPasseur = false;

	/** Une voiture de police (son type commence par POLICE) */
	bool EstPolice() const;
	// ---- 08.15 : la saisie (Vehicles/Saisie/HotPointSaisie, serveur) ----
	/** De 0 à 1 : la barre « on te coince » de cette voiture ; saisie : fermée à tous (sauf à la police si c'est une des siennes) */
	float GetSaisie01() const { return Saisie / 255.f; }
	bool EstSaisie() const { return Saisie == 255; }
	bool EstFermeeA(const AActor* Acteur) const;
	/** Serveur : 0 libre, 1 à 254 la barre, 255 saisie */
	void ServeurDefinirSaisie(uint8 Valeur);

	/** 03.21 et 08.35 (N4) : vrai si l'acteur est un policier et cette voiture n'est pas de la police (il ne la prend pas) */
	bool PolicierSansVoitureDePolice(const AActor* Acteur) const;
	/** La teinte de la boîte : bleue (police), rouge (bandit), grise (les autres) */
	FLinearColor GetCouleurBoite() const { return CouleurBoite; }
	/** À l'écran : la carrosserie 3D (sans maillage si la voiture n'en a pas) et la boîte */
	const UStaticMeshComponent* GetCaisse3D() const { return Caisse3D; }
	const UStaticMeshComponent* GetBoite() const { return Carrosserie; }

	// ---- L'habillage (fiche TC1, S2 du 11/11) : voiture détaillée, peinture, version ; le serveur décide ----

	/** Serveur : la peinture n° Couleur de la voiture et sa version (préparée : pièces de la planche B) ; faux hors serveur ou numéro
	 *  hors des peintures de la voiture (Data/Peintures.csv) */
	bool DefinirHabillage(uint8 Couleur, bool bPreparee);
	/** Serveur : tire la peinture (une d'usine au hasard ; la livrée pour la police) et la version (préparée une fois sur deux si la
	 *  voiture en a une) */
	void TirerHabillage();
	/**
	 * Les gyrophares voulus, sur chaque machine qui dessine : allumés quand la sirène sonne. La sirène (état répliqué, touche G, son, refus
	 * d'un bandit au volant) est celle de la session des sons (UHotPointSonVoiture, GetSirene : décision de la coordinatrice du 11/11,
	 * un seul état de sirène) ; rien de plus n'est répliqué pour les gyrophares.
	 */
	bool GyropharesVoulus() const;
	/** Serveur : appelé par la sirène de S1 quand elle s'allume ou s'éteint ; aucun état propre (les gyrophares lisent la sirène) : repose
	 *  seulement les gyrophares à l'écran de l'hôte tout de suite. Faux si la voiture n'est pas de la police. */
	bool DefinirFeuxPolice(bool bGyrophares, bool bSirene);
	const FHotPointHabillageVoiture& GetHabillage() const { return Habillage; }
	/** À l'écran : la voiture détaillée (nulle sur un serveur dédié ou sans modèle) */
	UHotPointVisuel3D* GetVisuel3D() const { return Visuel3D; }
	/** Le nom inventé de la carrosserie en service (Kestrane_Vigie…), vide sans carrosserie */
	const FString& GetNomCarrosserie() const { return NomCarrosserie; }

	/** Un client demande une autre peinture ou version : toujours refusé (la peinture est tirée par le serveur ; essai du tricheur) */
	UFUNCTION(Server, Reliable)
	void ServeurDemanderHabillage(uint8 Couleur, bool bPreparee);
	/** Demandes refusées par ce serveur (essais) */
	int32 GetRefusHabillage() const { return RefusHabillage; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float Delta) override;
	virtual void AsyncPhysicsTickActor(float Delta, float TempsSim) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
private:
	int32 IndexInteraction = INDEX_NONE;
public:
	void ActualiserToucheAction();
protected:
	virtual void PossessedBy(AController* NouveauControleur) override;
	virtual void UnPossessed() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	/** La voiture que le joueur de cette machine prédit : l'état du serveur sert à la recaler (T02t), pas à la tirer vers lui */
	virtual void PostNetReceivePhysicState() override;

private:
	/** 08.21, serveur : touches hors bornes reçues, et l'heure de la dernière ligne de journal (une par seconde au plus) */
	int32 NbEntreesHorsBornes = 0;
	FHotPointStyleTC4 StyleTC4;
	double HeureChocTC4 = -10., HeureGazTC4 = -10., HeureFreinTC4 = -10., AmorceTC4 = -10.;
	float ForceChocTC4 = 0.f, SensChocTC4 = 0.f, AccesGazTC4 = 1.f;
	bool bCouperTC4 = false;
	void ActualiserSiegeTC4();
#if !UE_BUILD_SHIPPING
	struct FTraceTC4
	{
		double Temps;
		float Dt, Cap, Trajectoire, Gaz, Volant, Frein, GazApplique, Acces, Champ;
		int32 Corrections;
		FHotPointMesuresPoursuite Mesure;
		bool bFreinMain, bNitro, bFreinMainApplique, bNitroApplique;
	};
	TArray<FTraceTC4> TracesTC4;
	double HorlogeTC4 = 0.;
	int32 IndexTC4 = 0;
	bool bTraceTC4 = false;
	float ChampTC4 = 0.f;
#endif
	/** 08.21, client tricheur : touches hors bornes à envoyer à l'image suivante, hors de la console (une commande lancée par la sonde
	 * Python s'exécute avec GAllowActorScriptExecutionInEditor : un appel au serveur y resterait local, Actor.cpp GetFunctionCallspace) */
	bool bTricheEnAttente = false;
	FHotPointEntreesVoiture TricheEnAttente;
	double JournalHorsBornes = -10.0;
	/** 08.21, serveur : ramène les touches dans leurs bornes ; un écart est compté et noté (B14 : chaque refus est noté) */
	void BornerEntrees(FHotPointEntreesVoiture& E);

	UFUNCTION(Server, Unreliable)
	void ServeurEntrees(FHotPointEntreesVoiture NouvellesEntrees);

	/** T02t : les touches du joueur qui prédit sa voiture, datées du pas du serveur où les appliquer */
	UFUNCTION(Server, Unreliable)
	void ServeurEntreesDatees(FHotPointEntreesVoiture NouvellesEntrees, int32 PasServeur);

	UFUNCTION(Server, Reliable)
	void ServeurDescendre();

	UFUNCTION(Server, Reliable)
	void ServeurBasculerConduiteAvant();

	/** Invité au volant : ses touches au serveur (datées et prédites, ou comme avant) */
	void EnvoyerEntrees(float Delta);
	/** Invité : sa copie redevient une copie comme les autres */
	void ArreterPrediction();

	/** Les copies des joueurs prennent la même voiture que le serveur */
	UFUNCTION()
	void OnRep_NomVoiture();
	UFUNCTION()
	void OnRep_DegatsVisibles();
	UPROPERTY(ReplicatedUsing = OnRep_DegatsVisibles)
	FHotPointDegatsVisibles DegatsVisibles;

	/** Les copies des joueurs prennent la conduite du serveur */
	UFUNCTION()
	void OnRep_ModeConduite();

	/** Les copies des joueurs prennent l'entrée en glisse du serveur (T02u, F6) : passée au pas de la physique */
	UFUNCTION()
	void OnRep_EntreeGlisseAncienne();

	/** Les copies des joueurs prennent la ligne de conduite du serveur (29/11, F12) */
	UFUNCTION()
	void OnRep_ConduiteAvant();

	/** La conduite de départ : ForcerModePourEssai, puis -HotPointConduitePack, puis mode_pack_au_depart (le pack si la ligne DEFAUT manque) */
	EHotPointModeConduite ModeDepart() const;
	/**
	 * Pose la conduite ModeConduite si son corps n'est pas déjà posé : boîte, masse, centre de gravité, inertie, son, roues ; la vitesse
	 * est gardée ; la conduite neuve est remise à zéro, les ressorts du plugin recalés sur le sol à son premier pas.
	 */
	void PoserModeConduite();
	/** La boîte, la masse, le centre de gravité, l'inertie, le son et les roues de la conduite neuve (d'après ReglagesPoursuite) */
	void PoserCorpsPoursuite();
	/** Lit la ligne DEFAUT de Data/ConduitePoursuite.csv (fil du jeu) et la passe au pas de la physique ; vrai si elle a changé */
	bool LireReglagesPoursuite();
	bool ActualiserProfilPoursuite();
	/**
	 * Fil du jeu : la conduite neuve remise à zéro (et les ressorts du plugin recalés sur le sol) par le pas de la physique ; après une
	 * téléportation (bAvecCible), au premier pas où la voiture est arrivée à Cible.
	 */
	void DemanderRemiseAZero(const FVector& Cible, bool bAvecCible);
	/** Une copie de joueur : l'angle des roues à l'écran d'après le virage que fait la voiture (empattement, braquage le plus grand) */
	void SuivreBraquageCopie(float EmpattementCm, float BraquageMaxDeg, float Delta);

	/** Un coup du corps (OnComponentHit, serveur) : OnChoc, au plus un par autre acteur toutes les 0,25 s */
	UFUNCTION()
	void SurCoup(UPrimitiveComponent* Composant, AActor* Autre, UPrimitiveComponent* AutreComposant, FVector Impulsion, const FHitResult& Coup);
	/**
	 * T02q : chaque choc diffusé par OnChoc (serveur), envoyé à toutes les machines, sans garantie (un effet, rien de plus) : le point
	 * touché, la normale (vers la voiture), la force du choc (la vitesse de rapprochement, en km/h, 255 au plus) ; chez chacun, les
	 * étincelles du composant d'effets. Le choc lui-même reste décidé par le serveur.
	 */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastChoc(FVector_NetQuantize Point, FVector_NetQuantizeNormal Normale, uint8 VitesseChocKmh);
	/** La vitesse du corps notée à cette image (serveur) ; faux si elle n'a pas été notée */
	bool VitesseNotee(uint64 Image, FHotPointVitesseNotee& Out) const;
	/** La boîte teintée d'après TypeVoiture */
	void Peindre();

	/** Les copies posent l'habillage du serveur */
	UFUNCTION()
	void OnRep_Habillage();
	/** La peinture, la version et les feux de Habillage sur la voiture détaillée (machines qui dessinent) */
	void AppliquerHabillage();
	/** La carrosserie en service (ligne de la voiture du paquet, ou celle de son camp avec la conduite neuve) ; faux si aucune */
	bool CarrosserieEnService(FHotPointCarrosserie& Out) const;
	/** La voiture détaillée de la carrosserie C, posée à Lieu / Echelle sur le corps ; faux si elle n'a pas de modèle (ou serveur dédié) */
	bool PoserVisuel3D(const FHotPointCarrosserie& C, const FVector& Lieu, const FVector& Echelle);


	/** La boîte à la taille de la voiture, les roues à l'écran */
	void PoserVoiture();
	/**
	 * La carrosserie 3D de la voiture du paquet NomVoiture (Data/Carrosseries.csv), à la place de la boîte : sur les roues du paquet
	 * (son repère est celui de DVK_CarGeometry.csv), ou mise à l'échelle de l'empattement et de la voie de la conduite neuve. Sans
	 * carrosserie (ou sur un serveur dédié) : la boîte, comme avant.
	 */
	void PoserCaisse3D();
	/** Masse, centre de gravité, inertie de la voiture sur la boîte, pneus chauds (comme le pion de démonstration) */
	void PreparerCorps();
	/** Le clavier du conducteur (sur sa machine) */
	void LireClavier();
	/**
	 * Un pas de la physique (pas fixe, 60 par seconde) : le pas de la conduite en service (conduite neuve ou plugin) sur le serveur, ses
	 * ressorts seuls sur les copies ; d'abord ce que le fil du jeu a passé (mode, réglages, remise à zéro), ensuite la photo rendue
	 */
	void SimulerPas(FBodyInstanceAsyncPhysicsTickHandle& Poignee, float Dt);
	/** Roues, roulis et tangage à l'écran */
	void MettreAJourVisuel(float Delta);
	/** Serveur : le tableau de bord d'après la conduite en service (régime, rapport, nitro ou turbo, dérive) et les pneus */
	void MettreAJourTableau();
	/** Le son d'après le tableau de bord (toutes les machines qui ont du son) */
	void MettreAJourSon(float Delta);
	/** Le tableau de bord à l'écran, pour celui qui conduit sur cette machine */
	void MettreAJourEcran(bool bVoulu);

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UBoxComponent> Corps;

	/** La conduite : le composant du plugin DriftVehicleKit (son pas est appelé par la voiture, à chaque pas de la physique) */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDVKVehicleComponent> Conduite;

	/** Le score de dérive du plugin (serveur ; il remplit aussi la nitro à chaque bonus) */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDVKDriftScoreComponent> Derive;

	/** Le son de la voiture : moteur, pneus, vent, calculés par notre code */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UHotPointSonVoiture> Son;

	/** Les effets du pack (T02q) : créés au début de la partie, sur les machines qui ont un écran */
	UPROPERTY(Transient)
	TObjectPtr<UHotPointEffetsVoiture> Effets;

	/** Le plugin DVKPresentation (T02s) : créé au premier besoin, sur la voiture que conduit le joueur de cette machine seulement */
	UPROPERTY(Transient)
	TObjectPtr<UHotPointPresentationDVK> PresentationDVK;

	/** À l'écran : la boîte (cube du moteur), cachée quand la voiture a sa carrosserie 3D */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Carrosserie;

	/** À l'écran : la carrosserie 3D de la voiture (PoserCaisse3D), sans maillage tant qu'elle n'en a pas */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Caisse3D;

	/** Roues visuelles de rue. Les cylindres indépendants gardent le repère des effets de conduite. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> RouesRue;
	double RayonRueCm = 0.0;
	double TourRueDeg = 0.0;
	void PoserRouesRue(const FHotPointCarrosserie& C);
	void TournerRouesRue(const FVector Centres[4], double VitesseCmS, float Delta);

	/** La caméra de cette machine est dans la carrosserie 3D : elle est cachée (MettreAJourVisuel) */
	bool bCaisseDansCamera = false;

	/** TC1 : la voiture détaillée (composant visuel du plugin DVKPresentation), créée au premier besoin, jamais sur un serveur dédié */
	UPROPERTY(Transient)
	TObjectPtr<UHotPointVisuel3D> Visuel3D;
	/** L'habillage décidé par le serveur (peinture, version, gyrophares, sirène), répliqué */
	UPROPERTY(ReplicatedUsing = OnRep_Habillage)
	FHotPointHabillageVoiture Habillage;
	/** Le nom inventé de la carrosserie en service, et celui pour lequel le serveur a tiré l'habillage */
	FString NomCarrosserie;
	FString NomHabille;
	int32 RefusHabillage = 0;
	/** E10 : la nuit d'après l'heure du ciel (relue toutes les secondes), le freinage d'après la vitesse d'avance (sur chaque machine) */
	TWeakObjectPtr<class AHotPointCiel> CielVu;
	double ProchaineLectureCiel = 0.0;
	bool bNuitVue = false;
	// Deux feux de croisement et deux reflets de freinage, créés seulement au premier allumage.
	UPROPERTY(Transient) TArray<TObjectPtr<class USpotLightComponent>> EclairageRoute;
	void EclairerRoute(bool bAllume, bool bFrein);
	double VitesseAvancePrecedente = 0.0;
	float FreinTenuS = 0.f;

	/** À l'écran : avant gauche, avant droite, arrière gauche, arrière droite (cylindres du moteur) */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> Roues;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointPersonnage> Conducteur;

	/** 08.15 : la barre de saisie (un octet) ; 255 : saisie */
	UPROPERTY(Replicated)
	uint8 Saisie = 0;

	FHotPointVoitureDVKInfo Info;
	bool bVoitureValide = false;
	bool bAntiDerapage = false;

	UPROPERTY(ReplicatedUsing = OnRep_NomVoiture)
	FString NomVoiture;

	UPROPERTY(Replicated)
	FHotPointTableauVoiture Tableau;

	/** Les touches en service : celles du clavier (conducteur), reçues (serveur) ou du pilote automatique */
	FHotPointEntreesVoiture Entrees;
	bool bPiloteAuto = false;
	bool bVolantDirect = false;
	/** Fil de la physique (serveur) : le volant au clavier, lissé comme dans le pion de démonstration du pack */
	float VolantLisse = 0.f;

	// ---- Les deux conduites (T02p) ----

	/** La conduite en service : décidée par le serveur, répliquée */
	UPROPERTY(ReplicatedUsing = OnRep_ModeConduite)
	EHotPointModeConduite ModeConduite = EHotPointModeConduite::Poursuite;
	/** La conduite dont le corps est posé (PoserModeConduite) */
	EHotPointModeConduite ModePose = EHotPointModeConduite::Poursuite;
	bool bModePose = false;

	/** Fil du jeu : la ligne DEFAUT de Data/ConduitePoursuite.csv (relue toutes les 0,5 s dans l'éditeur) et la fiche montrée à l'écran */
	FHotPointLigneConduitePoursuite ReglagesPoursuite;
	bool bPoursuiteValide = false;
	double ProchaineRelecture = 0.0;
	FHotPointVoitureDVKInfo InfoPoursuite;

	/**
	 * La conduite neuve : celle du pas de la physique (fil de la physique seulement) ; sa photo après chaque pas (sous VerrouPas) ; la
	 * copie du fil du jeu, reprise de la photo à chaque image (GetConduitePoursuite)
	 */
	FHotPointConduitePoursuite Poursuite;
	FHotPointConduitePoursuite PoursuitePhoto;
	FHotPointConduitePoursuite PoursuiteJeu;

	/** Le passage entre le fil du jeu et le pas de la physique : PoursuitePhoto et tout ce qui suit jusqu'à bMoteurCassePas */
	FCriticalSection VerrouPas;
	EHotPointModeConduite ModeVoulu = EHotPointModeConduite::Poursuite;
	FHotPointLigneConduitePoursuite ReglagesAPasser;
	bool bReglagesAPasser = false;
	bool bRemiseAPasser = false;
	bool bRemiseAvecCible = false;
	FVector RemiseCible = FVector::ZeroVector;
	int32 RemisePasAttendus = 0;
	/** Le pas de la conduite neuve demande que la voiture soit remise sur ses roues (sur le toit, arrêtée) */
	bool bRemettreSurRouesDemande = false;
	/** Moteur cassé, passé au pas de la physique (les deux conduites) */
	bool bMoteurCassePas = false;
	/** 08.6 : le turbo est coupé (vie sous 10 %) : l'entrée du turbo est ignorée au pas */
	bool bTurboCoupePas = false;
	/** L'entrée en glisse d'avant T02u (F6), passée au pas de la physique (conduite neuve) */
	bool bEntreeGlisseAnciennePas = false;
	/** Fil de la physique seulement : la conduite neuve a reçu ses réglages */
	bool bPoursuitePrete = false;
	/** (p) calcul du serveur : la voiture dort pour le réseau (calme depuis 2 s, sans conducteur) : son corps peut dormir aussi */
	bool bSommeilPhysiquePas = false;

	// ---- Réseau sans retard (T02t ; HotPointPredictionVoiture.h) ; sous VerrouPas ----

	/** Touches datées (serveur : reçues du joueur ; joueur : les siennes) et historique des états (joueur) */
	FHotPointPredictionVoiture Prediction;
	/** Serveur : des touches datées sont arrivées (sinon : Entrees, comme avant) */
	bool bEntreesDatees = false;
	/** Fil de la physique : les touches du dernier pas (datées : gardées jusqu'à la suivante) */
	FHotPointEntreesVoiture EntreesPas;
	/** Joueur : il prédit cette voiture (fil du jeu : conduite locale, invité, interrupteur hp.Voiture.Prediction, horloge prête) */
	bool bPreditPas = false;
	/** Joueur : l'écart entre son pas et celui du serveur (pas du serveur = pas du joueur + Decalage) */
	int32 DecalagePasServeur = 0;
	/** Joueur : le dernier état reçu du serveur, pas encore comparé */
	FHotPointEtatCorps EtatServeurAttente;
	bool bEtatServeurAttente = false;
	/** Joueur : le pas où ses touches ont changé pour la dernière fois, et ces touches (envoyées au serveur, datées de ce pas) */
	int32 PasChangementEntrees = INDEX_NONE;
	FHotPointEntreesVoiture EntreesChangement;
	/** Joueur : le dernier état du serveur reçu (arrêtée : la voiture rejoint sa place) */
	FHotPointEtatCorps EtatServeurDernier;
	bool bEtatServeurDernier = false;
	/** Mesures des recalages (essais) : nombre reçus, trouvés dans l'historique, appliqués ; écart le plus grand, somme des écarts */
	FHotPointMesuresRecalage MesuresRecalage;

	// ---- (p) levier 1 : sommeil réseau des voitures immobiles (serveur) ----
	double CalmeReseauDepuis = 0.0;
	uint32 SignatureReseau = 0;

	// ---- Pour les poursuites (T02p, tâche 7) ----

	/** Moteur cassé (décidé par le serveur) */
	UPROPERTY(Replicated)
	bool bMoteurCasse = false;

	/** L'entrée en glisse d'avant T02u (outil d'essai F6 ; décidée par le serveur) */
	UPROPERTY(ReplicatedUsing = OnRep_EntreeGlisseAncienne)
	bool bEntreeGlisseAncienne = false;

	/** La conduite d'avant le 29/11 (outil de comparaison F12 ; décidée par le serveur) */
	UPROPERTY(ReplicatedUsing = OnRep_ConduiteAvant)
	bool bConduiteAvant = false;
	/** Serveur : les vitesses du corps des dernières images (anneau), pour la vitesse d'avant un choc ; la prochaine case écrite */
	TArray<FHotPointVitesseNotee> VitessesNotees;
	int32 ProchaineVitesse = 0;
	/** Serveur : le temps du dernier choc diffusé avec chaque autre acteur [s de jeu] */
	TMap<TWeakObjectPtr<AActor>, double> DerniersChocs;
	/** La teinte de la boîte, le type d'après lequel elle a été teinte, sa matière */
	FLinearColor CouleurBoite = FLinearColor::White;
	FName TypePeint;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PeintureBoite;

	// ---- À l'écran ----
	float DistanceAffichee[4] = { 0.f, 0.f, 0.f, 0.f };
	float BraquageAffiche = 0.f;
	FVector2D PencheDeg = FVector2D::ZeroVector;
	float EnvoiRestant = 0.f;
	/** Les dernières touches envoyées au serveur (sans prédiction : renvoyées tout de suite quand elles changent) */
	FHotPointEntreesVoiture EntreesEnvoyees;
	TSharedPtr<SWidget> EcranTableau;
	TWeakObjectPtr<UGameViewportClient> VueTableau;
	/** Le son joue (voulu par MettreAJourSon) ; une ligne au journal après 5 s de son (échantillons calculés, niveau) */
	bool bSonJoue = false;
	float TempsSon = 0.f;
	bool bSonVerifie = false;
};
