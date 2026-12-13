// Les effets du pack sur une voiture (T02q, tâche 4) : le composant UHotPointEffetsVoiture, créé par AHotPointVoiture sur chaque
// machine qui a un écran (jamais sur un serveur dédié), et mis à jour par elle à chaque image, juste après le son (MettreAJourSon).
// Il ne fait que LIRE l'état de la voiture déjà connu sur cette machine (rien n'est écrit dans la voiture ni dans le pas de la physique) :
//   - Fumée des pneus : glissement = Tableau.Crissement / 255 (calculé par le serveur, répliqué), lissé roue par roue
//     (HotPointEffetsCalcul::AvancerGlissementLisse ; roue en l'air : il retombe), plus vite quand la roue tourne vite (sa rotation :
//     AHotPointVoiture::GetRotationRoue, celle du plugin sur le serveur en conduite du pack, sinon celle d'une roue qui roule, tirée du
//     mouvement répliqué du corps) ; allumée au-dessus de fumee_seuil. Un composant
//     Niagara par roue (NS_FumeePneu), créé une fois et gardé (allumé, éteint, ses paramètres changés : jamais recréé), posé à chaque
//     image au bas de la roue à l'écran (AHotPointVoiture::GetContactRoue) : au point de contact au sol ; roue en l'air, il suit la roue
//     pendant que la fumée retombe (remarque [4.2]), la trace s'arrête.
//   - Traces au sol : une trace par roue (HotPointEffetsCalcul::AvancerTrace : un morceau tous les trace_pas_cm ; le saut permis d'une
//     image à l'autre d'après la vitesse du bas de la roue, rotation du corps comprise), posées dans le tampon du monde
//     (UHotPointTracesPneus, 1 000 morceaux pour toutes les voitures).
//   - Turbo : Tableau.bTurbo (serveur, répliqué) ; l'effet monte en turbo_montee_s et retombe en turbo_retombee_s ; la flamme
//     (NS_FlammeTurbo, un composant gardé) à l'échappement, à l'arrière de la boîte.
//   - Étincelles : à chaque choc décidé par le serveur (AHotPointVoiture::MulticastChoc, non fiable), une gerbe NS_Etincelles au point
//     touché, petite ou grosse selon la vitesse du choc (etincelles_*), au plus une par etincelles_fenetre_s ; composants pris dans la
//     réserve de Niagara (rendus tout seuls à la fin de la gerbe).
//   - Police IA d'essai (EstPoliceIAEssai : une voiture de police conduite par le pilote automatique, pas par un joueur ; remarque [4.7],
//     fiche T02q, choix 6) : 2 gyrophares sur le toit (2 projecteurs dos à dos chacun, bleus, qui tournent à gyrophare_vitesse_deg_s) et 4
//     halos (sphères lumineuses aux coins de la boîte, halo_allume_s allumés, halo_eteint_s éteints ; diamètre halo_quad_cm × une taille
//     de halo_taille_min à halo_taille_max selon la distance à la caméra du joueur de cette machine, remarque [4.1]). Outil d'essai
//     seulement : avec l'outil du tour (-HotPointParcours, UHotPointTourEssai::EstDemande) ; la règle « gyrophare : version 1 » reste
//     vraie pour le jeu livré. Une voiture de police conduite par un joueur n'en a pas. Lumières sans ombre, portée courte, ni lumière
//     indirecte ni brouillard éclairé.
//   - Flash : sur la voiture que le joueur de cette machine conduit, avec l'outil d'essai, si elle n'est pas une voiture de police (un
//     policier n'est pas ébloui par ses collègues, remarque [4.3]) : la force du flash d'après la police IA d'essai la plus proche (ses
//     gyrophares font le flash) ; UHotPointFlashPolice, posé ici pour ce joueur dans ce cas seulement, l'applique à son écran.
//   - Touche H (UHotPointTracesPneus::EffetsEnService) : à l'arrêt, plus rien (fumée et flamme éteintes, lumières cachées, aucune trace ni
//     étincelle, flash à 0).
//   - R, téléportation, changement de conducteur : Couper() (les traces sont coupées, la fumée s'arrête) ; un saut de la voiture que sa
//     vitesse ne permet pas est vu comme une téléportation (les copies des joueurs ne reçoivent pas la touche R).
// Tous les chiffres : Data/Effets.csv (ligne DEFAUT, lue une fois). Dans le code : seulement la place des effets sur la boîte (géométrie)
// et le nombre de halos (4, aux coins de notre boîte : les 12 halos du pack sont posés sur la carrosserie de sa Toyota Crown de police,
// barre de toit, calandre et lunette arrière, que nous n'avons pas).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "HotPointEffetsVoiture.generated.h"

class AHotPointVoiture;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UHotPointTracesPneus;

UCLASS()
class HOTPOINT_API UHotPointEffetsVoiture : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointEffetsVoiture();

	/** Roues de la voiture (0 AvG, 1 AvD, 2 ArG, 3 ArD), gyrophares (2 projecteurs chacun) et halos (4 aux coins de la boîte : les 12 du
	 *  pack sont posés sur la carrosserie de sa Toyota Crown de police, que nous n'avons pas) */
	static constexpr int32 NombreRoues = 4;
	static constexpr int32 NombreGyrophares = 2;
	static constexpr int32 NombreHalos = 4;

	/**
	 * Une voiture de police IA d'essai : son type est POLICE, elle est conduite par un pilote automatique (Tableau.bPiloteAuto, décidé
	 * par le serveur, répliqué) et pas par un joueur. Seules celles-là ont gyrophares et halos, et font le flash (remarque [4.7]).
	 */
	static bool EstPoliceIAEssai(const AHotPointVoiture& Voiture);

	/** Une image (appelé par la voiture, sur les machines qui ont un écran, après le placement des roues à l'écran) */
	void MettreAJour(float Delta);

	/** R, téléportation, changement de conducteur : les traces sont coupées (rien entre l'ancienne et la nouvelle place), la fumée s'arrête */
	void Couper();

	/** Un choc décidé par le serveur (AHotPointVoiture::MulticastChoc) : point touché, normale (vers la voiture), vitesse du choc [km/h] */
	void Choc(const FVector& Point, const FVector& Normale, float VitesseChocKmh);

	// ---- Lecture (essais, flash) ----

	/** Les réglages sont lus (Data/Effets.csv) ; faux : aucun effet (écrit une fois au journal) */
	bool EstPret() const { return bPret; }
	const FHotPointLigneEffets& GetReglages() const { return E; }

	/** Glissement lissé de la roue (0 à 1) et fumée allumée (au-dessus de fumee_seuil, effets en marche) */
	float GetGlissementLisse(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues ? GlissementLisse[Roue] : 0.f; }
	/** Vitesse de rotation de la roue donnée à la fumée à la dernière image [rad/s] (AHotPointVoiture::GetRotationRoue) */
	float GetRotationRoue(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues ? RotationRoue[Roue] : 0.f; }
	bool FumeeAllumee(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues && bFumee[Roue]; }
	/** Le composant Niagara de la fumée de la roue (nul sans NS_FumeePneu) ; il a été allumé (et pas éteint depuis) */
	UNiagaraComponent* GetFumee(int32 Roue) const;
	bool FumeeEmise(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues && bFumeeEmise[Roue]; }
	/** La roue touchait le sol à la dernière image (AHotPointVoiture::GetContactRoue) */
	bool RoueAuSol(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues && bRoueAuSol[Roue]; }
	/** La vitesse du bas de la roue donnée à sa trace à la dernière image [cm/s] (HotPointEffetsCalcul::VitessePointCmS) */
	float GetVitesseRoueCmS(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues ? VitesseRoue[Roue] : 0.f; }
	/** La place de la fumée de la roue à la dernière image (celle donnée à son composant Niagara quand elle fume, qu'il existe ou non) :
	 *  dans le monde, et dans le repère de la voiture à ce moment [cm] */
	FVector GetPlaceFumee(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues ? PlaceFumee[Roue] : FVector::ZeroVector; }
	FVector GetPlaceFumeeLocale(int32 Roue) const { return Roue >= 0 && Roue < NombreRoues ? PlaceFumeeLocale[Roue] : FVector::ZeroVector; }

	/** Effet du turbo (0 à 1), intensité des feux arrière, la flamme (nulle sans NS_FlammeTurbo) */
	float GetNiveauTurbo() const { return NiveauTurbo; }
	float GetFeuxArriere() const { return FeuxArriere; }
	UNiagaraComponent* GetFlamme() const { return Flamme; }
	bool FlammeEmise() const { return bFlammeEmise; }
	/** S17 : le turbo réaliste est en service (ses matériaux sont là, boost_realiste) ; ses cônes de flamme (2 échappements × 3 cônes),
	 *  ses traînées (2) ; la longueur de la flamme et de la traînée à la dernière image [cm] */
	static constexpr int32 NombreEchappements = 2;
	static constexpr int32 ConesParFlamme = 3;
	bool BoostRealiste() const { return bBoostRealiste; }
	int32 NombreConesFlamme() const { return ConesFlamme.Num(); }
	UStaticMeshComponent* GetConeFlamme(int32 Index) const { return ConesFlamme.IsValidIndex(Index) ? ConesFlamme[Index].Get() : nullptr; }
	UStaticMeshComponent* GetTrainee(int32 Index) const { return Trainees.IsValidIndex(Index) ? Trainees[Index].Get() : nullptr; }
	float GetLongueurFlammeCm() const { return LongueurFlamme; }
	float GetLongueurTraineeCm() const { return LongueurTrainee; }

	/** Gyrophares et halos en service (police IA d'essai, outil d'essai, effets en marche) */
	bool PoliceEnService() const { return bPoliceEnService; }
	/** Les projecteurs des gyrophares (2 par gyrophare : 0-1 le premier, 2-3 le second ; pairs vers l'avant du gyrophare) */
	int32 NombreLumieres() const { return Lumieres.Num(); }
	USpotLightComponent* GetLumiere(int32 Index) const;
	/** Angle des gyrophares par rapport à la voiture à la dernière image [degrés, 0 à 360] */
	float GetAngleGyrophareDeg() const { return AngleGyrophare; }
	/** Les halos sont allumés à la dernière image ; le composant d'un halo (une sphère de 100 cm mise à l'échelle de son diamètre) */
	bool HalosAllumes() const { return bHalosAllumes; }
	int32 NombreHalosPoses() const { return Halos.Num(); }
	UStaticMeshComponent* GetHalo(int32 Index) const;
	/**
	 * Diamètre d'un halo à cette distance de la caméra [cm] (remarque [4.1]) : halo_quad_cm × une taille qui va en ligne droite de
	 * halo_taille_min (distance 0) à halo_taille_max (à halo_taille_max_distance_cm et au-delà)
	 */
	static float DiametreHaloCm(float DistanceCameraCm, const FHotPointLigneEffets& Reglages);

	/** Force du flash (voiture conduite par le joueur de cette machine ; 0 sinon) et distance de la police la plus proche [cm, -1 : aucune] */
	float GetForceFlash() const { return ForceFlash; }
	float GetDistancePoliceCm() const { return DistancePoliceCm; }

	/** Chocs reçus du serveur ; gerbes décidées (petites, grosses) ; gerbes posées (Niagara) ; la dernière */
	int32 GetChocsRecus() const { return ChocsRecus; }
	int32 GetGerbesPetites() const { return GerbesPetites; }
	int32 GetGerbesGrosses() const { return GerbesGrosses; }
	int32 GetGerbesPosees() const { return GerbesPosees; }
	EHotPointEtincelles GetDerniereGerbe() const { return DerniereGerbe; }
	const FVector& GetDernierChoc() const { return DernierChoc; }

	/** Images mises à jour (MettreAJour, réglages lus) : les essais comparent d'une mise à jour à la suivante */
	int32 GetMisesAJour() const { return MisesAJour; }

	/** Morceaux de trace posés par cette voiture ; coupures (Couper, téléportations vues) ; composants Niagara gardés créés */
	int32 GetMorceauxPoses() const { return MorceauxPoses; }
	int32 GetCoupures() const { return Coupures; }
	int32 GetComposantsCrees() const { return ComposantsCrees; }
	/** Composants Niagara gardés demandés au moteur (un par roue et la flamme, quand leur système est là) : le moteur n'en crée aucun sur
	 *  une machine sans rendu (NullRHI), ce compte-là reste le même (point de vigilance 6, remarque [4.6]) */
	int32 GetComposantsDemandes() const { return ComposantsDemandes; }

private:
	/** Première image : la ligne de réglages, le monde préparé, les composants gardés (fumée, flamme) */
	void Preparer(AHotPointVoiture& Voiture);
	/** Les gyrophares et les halos (la première fois qu'une voiture de police en a besoin) */
	void PreparerPolice(AHotPointVoiture& Voiture);
	void MettreAJourRoues(AHotPointVoiture& Voiture, UHotPointTracesPneus& Monde, bool bEnService, float Delta);
	void MettreAJourTurbo(AHotPointVoiture& Voiture, bool bEnService, float Delta);
	/** S17 : les cônes de flamme, l'air chaud et les traînées (créés une fois, cachés tant que le turbo ne pousse pas) */
	void PreparerBoost(AHotPointVoiture& Voiture);
	/** … leurs places sur cette voiture (à l'allumage : pare-chocs et feux de sa carrosserie, sinon l'arrière de la boîte) */
	void PlacerBoost(AHotPointVoiture& Voiture);
	void MettreAJourBoost(AHotPointVoiture& Voiture, float Delta);
	void CacherBoost();
	void MettreAJourPolice(AHotPointVoiture& Voiture, bool bEnService);
	void MettreAJourFlash(AHotPointVoiture& Voiture, bool bEnService);
	/** Éteint tout ce qui se voit (effets à l'arrêt : touche H) */
	void ToutEteindre();

	bool bPreparation = false;
	bool bPret = false;
	/** Temps des mises en place faites une fois pendant l'image en cours (gyrophares) [s] : retiré du coût de l'image */
	double PreparationImage = 0.0;
	FHotPointLigneEffets E;
	TWeakObjectPtr<UHotPointTracesPneus> MondeEffets;

	// roues : glissement lissé, rotation, fumée, traces
	float GlissementLisse[NombreRoues] = { 0.f, 0.f, 0.f, 0.f };
	float RotationRoue[NombreRoues] = { 0.f, 0.f, 0.f, 0.f };
	bool bFumee[NombreRoues] = { false, false, false, false };
	/** Le composant de fumée de la roue a été allumé (un Niagara éteint reste « actif » tant que sa fumée se dissipe : notre état à nous) */
	bool bFumeeEmise[NombreRoues] = { false, false, false, false };
	bool bRoueAuSol[NombreRoues] = { false, false, false, false };
	float VitesseRoue[NombreRoues] = { 0.f, 0.f, 0.f, 0.f };
	FVector PlaceFumee[NombreRoues] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	FVector PlaceFumeeLocale[NombreRoues] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	FHotPointTraceRoue Traces[NombreRoues];
	TArray<FHotPointMorceauTrace> MorceauxImage;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UNiagaraComponent>> Fumees;

	// turbo
	float NiveauTurbo = 0.f;
	float FeuxArriere = 0.f;
	bool bFlammeEmise = false;
	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Flamme;
	// S17 : le turbo réaliste
	bool bBoostRealiste = false;
	float TempsBoost = 0.f;
	/** La ligne de diagnostic de cet allumage est écrite au journal */
	bool bBoostEcrit = false;
	double HorlogeBoost = 0.0;
	float LongueurFlamme = 0.f;
	float LongueurTrainee = 0.f;
	FVector PlaceEchappement[NombreEchappements] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector PlaceFeu[NombreEchappements] = { FVector::ZeroVector, FVector::ZeroVector };
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ConesFlamme;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> MatieresFlamme;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> AirsChauds;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MatiereAirChaud;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Trainees;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MatiereTrainee;

	// police
	bool bPolicePreparee = false;
	bool bPoliceEnService = false;
	bool bHalosAllumes = false;
	float AngleGyrophare = 0.f;
	UPROPERTY(Transient)
	TArray<TObjectPtr<USpotLightComponent>> Lumieres;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Halos;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MatiereHalo;

	// flash
	float ForceFlash = 0.f;
	float DistancePoliceCm = -1.f;

	// étincelles
	double DernieresEtincelles = -1.e9;
	int32 ChocsRecus = 0;
	int32 GerbesPetites = 0;
	int32 GerbesGrosses = 0;
	int32 GerbesPosees = 0;
	EHotPointEtincelles DerniereGerbe = EHotPointEtincelles::Aucune;
	FVector DernierChoc = FVector::ZeroVector;

	// téléportations, conducteur
	FVector PlacePrecedente = FVector::ZeroVector;
	bool bPlaceConnue = false;
	TWeakObjectPtr<AActor> ConducteurPrecedent;
	bool bEffetsEteints = false;
	/** Le joueur de cette machine déjà équipé de la caméra 20/20 et de l'écran du turbo (S17, 13/11 : tout contrôleur, pas seulement le nôtre) */
	TWeakObjectPtr<class APlayerController> JoueurEquipe;

	int32 MisesAJour = 0;
	int32 MorceauxPoses = 0;
	int32 Coupures = 0;
	int32 ComposantsCrees = 0;
	int32 ComposantsDemandes = 0;
};
