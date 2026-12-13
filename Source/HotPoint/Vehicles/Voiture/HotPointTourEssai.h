// Le tour d'essai de la ville (fiche T02z ; le tour de T02x, gardé comme outil de mesure par la base blanche du 24/10), quand la
// ligne de commande le demande (-HotPointParcours ; Tools\Essayer_voiture.bat). Rien n'est enregistré dans la carte : tout est
// posé par le code au lancement, en un lieu libre (-HotPointParcoursLieu, la Ville Neuve) ; ou sur la piste d'essai locale RaceTrackComplex (copie du pack, hors Git, accord du
// créateur du 30/10 ; Tools\Essayer_piste.bat) : une seule ligne y fait le départ et l'arrivée du chrono, et le code y pose un soleil
// et un ciel (la piste n'en a pas).
//   - La voiture du jeu (AHotPointVoiture) est posée au départ, libre (E — Monter), sans prise en main : le personnage du joueur
//     est posé à côté d'elle, il y monte lui-même.
//   - 8 portes (deux poteaux et un panneau), un mur à frotter et un tremplin, choisis d'après le relevé des rues
//     (HotPoint.Atelier.ReleveParis, Tools/paris/choisir_tour.py, qui écrit HotPointTourVille.inl) : 1,7 km, environ 2 minutes.
//     Un fil (un point tous les 10 m) suit le tour : il guide le joueur à l'écran et le pilote automatique des essais.
//   - En haut de l'écran : le tour, la porte suivante, la direction et la distance, le chrono, la vitesse ; à l'arrivée, les temps
//     de chaque partie. Chaque porte et chaque tour sont écrits au journal (lignes « T02z tour »).
//   - Touche R : retour au départ ; au volant, la voiture est reposée au départ ; à pied, la voiture et le personnage.
//   - Touche F7 (T02p) : la conduite NEUVE (de poursuite, au départ) ou celle du PACK, pour comparer ; Tab (menu des voitures) et F6
//     (anti-dérapage) seulement avec celle du pack.
//   - Touche C (T02q) : les caméras du pack (UHotPointCameraPack, posé ici pour le joueur de cette machine) : 20/20 → poursuite → … →
//     yeux → 20/20 ; la vue en service est écrite en haut de l'écran.
//   - Touche H (T02q) : les effets du pack de ce monde en marche (au départ) ou à l'arrêt, pour comparer (UHotPointTracesPneus) ; écrit
//     en haut de l'écran.
//   - Touche K (T02s) : les 10 vues du rig de caméra du PluginPackage (UHotPointCameraRigDVK, posé ici pour le joueur de cette machine) :
//     arrêt → poursuite → … → bas de caisse → arrêt ; quand le rig passe en service, la vue de C revient à la 20/20 ; C pendant le rig
//     l'arrête d'abord. Écrit en haut de l'écran.
//   - Touche J (T02s) : l'écran de conduite du pack (ADVKHud) au lieu de notre tableau de bord, au volant seulement ; l'écran d'avant
//     revient avec J ou en quittant la voiture. Écrit en haut de l'écran.
//   - Télémétrie (HOTPOINT_TELEMETRIE=1, posé par le lanceur) : 10 lignes par seconde dans Saved/Claude/T02z/telemetrie/ (colonnes
//     modele 1 neuve / 0 pack, turbo_pct, lacet_deg_s en plus depuis T02p ; police_ia, dist_police_m : l'outil des poursuites,
//     UHotPointPoursuiteEssai, créé avec le tour sur L_Ville).
// Outil d'essai en solo : le serveur pose la voiture et les portes ; le chrono et l'écran sont ceux du joueur de cette machine.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Templates/SubclassOf.h"
#include "HotPointTourEssai.generated.h"

class AHotPointVoiture;
class AHUD;
class APawn;
class SWidget;
class UHotPointCameraPack;
class UHotPointCameraRigDVK;

/** Une porte : milieu de la route [m], sens de passage, nom, altitude de la route [m], demi-largeur entre les poteaux [m] */
struct FHotPointPorteParcours
{
	FVector2D PositionM;
	FVector2D Sens;
	const TCHAR* Nom;
	float ZM = 0.f;
	float DemiLargeurM = 10.f;
};

/** Une partie du tour, de la porte De à la porte A */
struct FHotPointPartieParcours
{
	int32 De;
	int32 A;
	const TCHAR* Nom;
};

/** Ce que le code pose sur la route : un tremplin, ou un mur à frotter le long de la route */
struct FHotPointObstacleParcours
{
	enum class EType : uint8 { Tremplin, Mur };
	EType Type;
	/** Tremplin : son bord avant, au milieu ; mur : le milieu de sa face côté route [m] ; altitude de la route [m] */
	FVector2D PositionM;
	float ZM;
	/** Direction de la route (le tremplin monte dans ce sens ; le mur la longe) */
	FVector2D Sens;
	/** Longueur dans le sens de la route, largeur (tremplin) ou épaisseur (mur), hauteur [m] */
	float LongueurM;
	float LargeurM;
	float HauteurM;
};

/** Le tour : sa carte, ses portes, ses parties, ce qui est posé, son fil */
struct FHotPointDefParcours
{
	const TCHAR* Carte = TEXT("");
	TConstArrayView<FHotPointPorteParcours> Portes;
	TConstArrayView<FHotPointPartieParcours> Parties;
	TConstArrayView<FHotPointObstacleParcours> Obstacles;
	/** Points du tour [m] (x, y, altitude), tous les 10 m environ */
	TConstArrayView<FVector> Fil;
	/** La vitesse la plus basse est notée tant que cette porte est la suivante, sinon -1 ; et son nom à l'écran */
	int32 PorteVitesseMin = -1;
	const TCHAR* NomVitesseMin = TEXT("");
	/** La carte n'a ni soleil ni ciel (la piste du pack) : le code les pose au lancement */
	bool bAjouterCiel = false;
	/** Les maillages de la carte ont leurs triangles retournés (import du pack : PACK_MAP, MapData/STATUT_MAP.md §2 ; la route ne se
	 *  voyait que par-dessous) : le code inverse leur sens d'affichage au lancement */
	bool bRetournerFaces = false;
};

/** Un tour terminé */
struct FHotPointTourParcours
{
	int32 Numero = 0;
	float TotalS = 0.f;
	/** Les temps de chaque partie, dans l'ordre des Parties [s] */
	TArray<float> PartiesS;
	/** Vitesse la plus basse dans la partie notée, vitesse la plus haute du tour [km/h] */
	float CourbeMinKmh = 0.f;
	float VitesseMaxKmh = 0.f;
};

namespace HotPointParcours
{
	/** Une porte est passée quand la voiture franchit sa ligne dans le sens du tour, à moins de cette distance de son milieu [m] */
	constexpr float RayonPorteM = 13.f;
	/** La voiture est posée à cette distance avant la porte de départ [m] */
	constexpr float AvantDepartM = 25.f;

	/** La piste d'essai locale (RaceTrackComplex du pack, copie hors Git) : une porte, départ et arrivée à la fois */
	HOTPOINT_API const FHotPointDefParcours& Piste();

	/** Le point du fil le plus proche de IciM [index], en cherchant d'abord autour de Depuis (-1 : partout) */
	HOTPOINT_API int32 PointProche(const FHotPointDefParcours& Def, const FVector2D& IciM, int32 Depuis = -1);
}

/** Le suivi des tours : portes franchies, temps (sans le monde : essais) */
struct HOTPOINT_API FHotPointSuiviParcours
{
	const FHotPointDefParcours* Def = &HotPointParcours::Piste();

	/** La voiture est en IciM [m] au temps TempsS [s] ; vrai quand un tour vient de finir (dans Tours) */
	bool Avancer(const FVector2D& IciM, float TempsS, float Kmh);

	/** Le chrono affiché [s] : le tour en cours, sinon le dernier tour */
	float Chrono(float TempsS) const;

	/** Retour au départ : le tour en cours est abandonné, le chrono repartira à la porte de départ */
	void Reprendre();

	int32 ProchainePorte = 0;
	bool bEnCours = false;
	float DebutTour = 0.f;
	TArray<float> Passages;
	float CourbeMinKmh = 0.f;
	float VitesseMaxKmh = 0.f;
	TArray<FHotPointTourParcours> Tours;

	/** La position à l'appel précédent [m] (franchissement des lignes des portes) */
	FVector2D Precedente = FVector2D::ZeroVector;
	bool bPrecedente = false;
};

UCLASS()
class HOTPOINT_API UHotPointTourEssai : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Demandé par la ligne de commande (-HotPointParcours), ou par un essai automatique */
	static bool EstDemande();
	static void ForcerPourEssai(bool bForcer);
	/** Un essai automatique pose le tour en un lieu libre « x,y,z,lacet » [cm, cm, cm, degrés] (vide : la ligne de commande décide) */
	static void ForcerLieuPourEssai(const FString& XYZLacet);

	/** Touche R : retour au départ (serveur ; outil d'essai en solo) */
	void Retour();

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Essais : la voiture posée, sa place de départ, le tour, le suivi, le nombre de retours au départ */
	AHotPointVoiture* GetVoiture() const { return Voiture.Get(); }
	const FTransform& GetPlaceDepart() const { return PlaceDepart; }
	const FHotPointDefParcours* GetParcours() const { return Def; }
	const FHotPointSuiviParcours& GetSuivi() const { return Suivi; }
	int32 GetRetours() const { return Retours; }
	/** Le modificateur des caméras du pack posé pour le joueur de cette machine (touche C ; nul avant la pose de la voiture) */
	UHotPointCameraPack* GetCameraPack() const { return CameraPack.Get(); }
	/** Le modificateur du rig de caméra du PluginPackage (touche K ; nul avant le premier appui) */
	UHotPointCameraRigDVK* GetCameraRigDVK() const { return CameraRigDVK.Get(); }
	/** L'écran du pack est demandé (touche J ; posé seulement au volant) */
	bool EcranDVKDemande() const { return bEcranDVK; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void PoserPortes();
	void PoserObstacles();
	/** Un soleil, un ciel, la lumière du ciel et un peu de brume, tous mobiles, à la hauteur de la route (bAjouterCiel) */
	void PoserCiel();
	/** S17 (12/11, session chef) : -HotPointPleinJour : le soleil de la carte haut dans le ciel (essai du créateur en plein jour, calage du
	 *  style du 12/11 : soleil haut, ciel bleu ; la peinture et le boost se voient) ; rien sans l'option */
	void PleinJour();
	/** Plein jour posé (au moins un soleil tourné), ou abandonné après 20 s de jeu */
	bool bPleinJourFait = false;
	/** Le sens d'affichage des maillages de la carte inversé, une fois chacun (bRetournerFaces) ; ni la voiture, ni les personnages,
	 *  ni ce que l'outil pose */
	void RetournerFaces();
	/** Le joueur est en jeu : la voiture au départ, son personnage à côté d'elle */
	void PoserVoiture(APawn* Personnage);
	/** Le personnage à pied, à côté de la portière gauche de la voiture, regardant devant elle */
	void PoserPersonnage(APawn* Personnage);
	/** La direction et la distance de la porte suivante, par le fil */
	FString Guide() const;
	void CreerEcran();
	void RetirerEcran();
	FText TexteEcran() const;
	/** Une ligne de télémétrie (10 par seconde), le fichier écrit toutes les 2 s */
	void Telemetrie(bool bForcerEcriture);
	/** Le menu des voitures du dossier (conduite V2) : Tab l'ouvre et le ferme, ↑ ↓ choisissent, Entrée pose la voiture choisie ; F6,
	 *  F7 (la conduite neuve ou celle du pack) */
	void Menu(APlayerController* Joueur);
	FText TexteMenu() const;
	/** Les caméras du pack (T02q) : le modificateur posé pour le joueur de cette machine (jamais sur un serveur dédié) ; C, la vue suivante */
	void Cameras(APlayerController* Joueur);
	/** Les effets du pack (T02q) : H, en marche ou à l'arrêt (le joueur de cette machine ; jamais sur un serveur dédié) */
	void ToucheEffets(APlayerController* Joueur);
	/** Le rig de caméra du PluginPackage (T02s) : K, la vue suivante du rig (le joueur de cette machine ; jamais sur un serveur dédié) */
	void CameraDVK(APlayerController* Joueur);
	/** L'écran du pack (T02s) : J le demande ou le retire ; posé au volant, l'écran d'avant rendu sinon (le joueur de cette machine) */
	void EcranDVK(APlayerController* Joueur);

	const FHotPointDefParcours* Def = nullptr;
	bool bDemarre = false;
	bool bVoiturePosee = false;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	FTransform PlaceDepart;
	FHotPointSuiviParcours Suivi;
	/** Le dernier point du fil où était la voiture conduite (guide) */
	int32 PointFil = -1;
	bool bAuVolant = false;
	float Maintenant = 0.f;
	int32 Retours = 0;
	bool bToucheR = false;
	/** Vérification de l'outil : la photo du jeu demandée par -HotPointParcoursPhoto=<fichier.png>, 8 s après la pose, vers la voiture */
	float TempsPose = 0.f;
	bool bPhotoPrise = false;
	/** S17 (12/11) : contrôle du lanceur avec rendu (-HotPointParcoursPhotoBoost=<préfixe>) : le joueur monte, gaz puis turbo, 4 photos
	 *  (<préfixe>_1_voiture.png, _2_depart.png, _3_boost.png, _4_apres.png), puis le jeu se ferme ; nombre de photos déjà prises */
	int32 PhotosBoost = 0;
	void PhotoBoost(APlayerController* Joueur, APawn* Pion);

	FString FichierTelemetrie;
	FString TamponTelemetrie;
	float ProchaineLigne = 0.f;
	float ProchaineEcriture = 0.f;

	TSharedPtr<SWidget> Ecran;

	bool bMenu = false;
	int32 ChoixMenu = 0;
	/** Les voitures du menu : la ligne de chacune dans les tableaux du plugin (Plugins/DriftVehicleKit) et ce qu'il affiche */
	TArray<FString> LignesMenu;
	TArray<FString> TextesMenu;
	bool bToucheTab = false;
	/** F6 : l'anti-dérapage du jeu d'origine en service ou coupé (conduite du pack seulement ; comparaison, hors de la version livrée) */
	bool bToucheF6 = false;
	/** F7 : la conduite neuve (T02p) ou celle du pack (comparaison ; Tab et F6 sont ceux du pack) */
	bool bToucheF7 = false;
	bool bToucheHaut = false;
	bool bToucheBas = false;
	bool bToucheEntree = false;
	TSharedPtr<SWidget> EcranMenu;

	/** C : les caméras du pack (T02q ; outil d'essai, hors de la version livrée) */
	TWeakObjectPtr<UHotPointCameraPack> CameraPack;
	bool bToucheC = false;
	/** H : les effets du pack en marche ou à l'arrêt (T02q ; outil d'essai) */
	bool bToucheH = false;
	/** K : les vues du rig de caméra du PluginPackage (T02s ; outil d'essai, hors de la version livrée) */
	TWeakObjectPtr<UHotPointCameraRigDVK> CameraRigDVK;
	bool bToucheK = false;
	/** J : l'écran du pack demandé (T02s ; outil d'essai) ; la classe de l'écran d'avant, rendue quand il est retiré */
	bool bEcranDVK = false;
	bool bToucheJ = false;
	UPROPERTY(Transient)
	TSubclassOf<AHUD> ClasseEcranAvantDVK;
};
