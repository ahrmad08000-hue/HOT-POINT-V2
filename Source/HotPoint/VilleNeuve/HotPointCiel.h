// L'heure qui passe et la météo qui change sur la ville neuve (fiche TASKS/TM3-ville-neuve.md, TM3g « heure et météo »).
// Le serveur décide : il garde l'heure de référence et la suite des météos (propriétés répliquées) ; chaque machine en déduit,
// à partir du temps du serveur, la même heure et le même mélange de météos, et règle elle-même le soleil, le ciel, la brume,
// les nuages, la pluie (un rideau de pluie autour de sa caméra) et le sol mouillé (collection MPC_VN_Meteo).
// Réglages des météos : Data/VilleNeuve/Meteo.csv (repli : les valeurs de MeteosParDefaut). Commandes de la console (serveur) :
// HotPoint.Heure <0-24>, HotPoint.Meteo <SOLEIL|NUAGEUX|PLUIE|ORAGE|BROUILLARD> [durée de la transition en s].
// Ciel Good SKY (S15, 13/11, décision du créateur : « utilise, c'est décidé, Good SKY ») : sur chaque machine qui dessine, le
// Blueprint /Game/GoodSkyV3/Blueprints/BP_GoodSkyV3 est chargé sans bloquer et posé (non répliqué) ; il reçoit l'heure et la météo
// décidées par le serveur (les mêmes pour les 14 joueurs) et remplace nos nuages en volume. HotPoint.Ciel.GoodSky 0 : ancien ciel.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/Scene.h"
#include "HotPointCiel.generated.h"

class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class AVolumetricCloud;
class APostProcessVolume;
class UMaterialParameterCollection;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class SWidget;
class USpotLightComponent;
class UInstancedStaticMeshComponent;
struct FStreamableHandle;

/** Une météo : ses réglages (une ligne de Meteo.csv). */
USTRUCT()
struct FHotPointMeteo
{
	GENERATED_BODY()

	FName Nom;
	float Poids = 1.f;          // chance d'être tirée
	float Nuages = 0.f;         // Cloud_GlobalCoverage de la matière des nuages du moteur (négatif : moins de nuages)
	float DensiteNuages = 1.f;  // Cloud_GlobalDensity
	float Brume = 0.0045f;      // densité de la brume de hauteur
	float Soleil = 1.f;         // part de la lumière du soleil qui passe
	float Ciel = 1.f;           // force de la lumière du ciel
	float Pluie = 0.f;          // 0 à 1 : rideau de pluie
	float Humidite = 0.f;       // 0 à 1 : sol mouillé (sombre et luisant)
	float Eclairs = 0.f;        // 1 : orage (éclairs)
	float Exposition = 0.f;     // correction de l'exposition (crans : -1 = deux fois plus sombre)
	float Gris = 0.f;           // 0 à 1 : la brume passe du doré au gris (ciel couvert)
	float DureeMinH = 2.f;      // durée, en heures de jeu
	float DureeMaxH = 6.f;

	static FHotPointMeteo Melange(const FHotPointMeteo& A, const FHotPointMeteo& B, float T);
};

/** Quand rafraîchir la carte du volume qui sert à la lumière rebondie (TG1, 26/12). Le moteur la garde périmée après un saut
 *  (réapparition, téléportation) : des murs fantômes bouchaient les ruelles, noires en plein jour. En roulant à 90 km/h il suit bien
 *  (mesuré). Une image plus lente de 6 ms à chaque fois : seulement à 100 m du dernier passage, puis une fois le détail chargé. */
struct FHotPointVolumeLumiere
{
	static constexpr double SautCm = 10000.0;     // loin du dernier passage : tout de suite
	static constexpr double ArriveeS = 1.5;       // et encore une fois, le détail chargé
	HOTPOINT_API bool Avancer(const FVector& Camera, double Maintenant);
private:
	FVector Dernier = FVector(1.0e12);
	double Quand = -1.0e9;
	bool bReste = false;
};

UCLASS()
class HOTPOINT_API AHotPointCiel : public AActor
{
	GENERATED_BODY()

public:
	AHotPointCiel();

	// ---- ce que construire.py relie (acteurs de la carte, matières)
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<ADirectionalLight> Soleil;
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<ASkyLight> LumiereCiel;
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<AExponentialHeightFog> Brume;
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<AVolumetricCloud> Nuages;
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<APostProcessVolume> Etalonnage;
	UPROPERTY(EditAnywhere, Category = "Ciel") float ExpositionNuit = -2.3f;      // la nuit : sombre, mais on voit la route
	// la nuit lisible (essai du créateur du 06/11 : « la ville pendant la nuit trop sombre on ne voit rien ») : réglées par la carte
	// (Tools/ville_neuve/construire.py, NUIT) ; les valeurs ci-dessous sont celles d'avant
	UPROPERTY(EditAnywhere, Category = "Ciel") float LuxLune = 0.14f;            // la lune : lumière directionnelle froide
	UPROPERTY(EditAnywhere, Category = "Ciel") float CielNuit = 0.06f;           // la lumière du ciel, la nuit (plancher)
	UPROPERTY(EditAnywhere, Category = "Ciel") float BrumeNuit = 0.08f;          // la part de la couleur de la brume gardée la nuit
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<UMaterialParameterCollection> ParametresMeteo;
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<UMaterialInterface> MatierePluie;
	/** Matière fixe des nuages d'un ciel couvert (nuageux, pluie, orage) : échangée avec celle de la carte quand la météo passe le
	 *  seuil de couverture (sans instance dynamique, qui fait planter la carte graphique). */
	UPROPERTY(EditAnywhere, Category = "Ciel") TObjectPtr<UMaterialInterface> NuagesCouverts;

	// ---- réglages de l'heure
	UPROPERTY(EditAnywhere, Category = "Ciel") float HeureDeDepart = 19.5f;        // l'heure dorée (soleil à 14°)
	UPROPERTY(EditAnywhere, Replicated, Category = "Ciel") float MinutesParJour = 48.f;     // une journée de jeu en minutes réelles
	UPROPERTY(EditAnywhere, Category = "Ciel") float LuxSoleil = 7.f;
	UPROPERTY(EditAnywhere, Category = "Ciel") float DureeTransitionS = 90.f;

	// ---- les calculs (purs, essayés par HotPoint.TM3.Ciel.*)
	/** Hauteur du soleil au-dessus de l'horizon et direction d'où il vient (degrés, 0 = nord, 90 = est), pour une heure 0-24 :
	 *  lever 6 h 30 à l'est-sud-est, midi et demi plein sud à 62°, coucher 20 h 30 à l'ouest-sud-ouest, sur la mer ; la nuit, sous
	 *  l'horizon. */
	static void PositionSoleil(float Heure, float& Elevation, float& Azimut);
	/** L'heure (0-24) à un instant du serveur. */
	static float HeureA(float HeureReference, double TempsReference, double Maintenant, float MinutesParJour);
	static TArray<FHotPointMeteo> MeteosParDefaut();
	static TArray<FHotPointMeteo> LireMeteos(const FString& Csv);

	float HeureActuelle() const;
	/** « 21:34 » pour une heure 0-24 (l'horloge à l'écran ; décision du créateur du 06/11 : « tout joueur doit voir l'heure de la
	 *  carte ») ; minuit = 00:00. */
	static FString TexteHeure(float Heure);
	FHotPointMeteo MeteoActuelle() const;
	// Les sons et les matériaux doivent suivre le même séchage.
	float GetHumiditeSol() const { return HumiditeSol; }
	static float EauResiduelle(double Secondes, float Depart);
	static float EvoluerHumidite(float Avant, float Cible, float Dt, bool bInstantane);
	uint32 GetNumeroEclair() const { return NumeroEclair; }

	// ---- ce que le serveur décide (commandes de la console)
	AActor* DonnerGoodSky() const { return GoodSky; }   // T10 : essais du ciel (HotPoint.Ciel.Reglage)
	void ForcerHeure(float Heure);
	void ForcerMeteo(FName Nom, float DureeS = -1.f);     // DureeS < 0 : DureeTransitionS ; 0 : tout de suite

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(Replicated) float HeureReference = 18.5f;
	UPROPERTY(Replicated) double TempsReference = 0.0;
	UPROPERTY(Replicated) uint8 MeteoAvant = 0;
	UPROPERTY(Replicated) uint8 MeteoApres = 0;
	UPROPERTY(Replicated) double DebutTransition = -1000.0;
	UPROPERTY(Replicated) double ProchainChangement = 0.0;
	UPROPERTY(Replicated) float DureeTransition = 90.f;
	UPROPERTY(Replicated) float EauDepart = 0.f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> RideauPluie;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> PluieDyn;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> NuagesDyn;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> NuagesClairs;
	bool bNuagesCouverts = false;
	/** L'horloge à l'écran de cette machine (en haut à droite) : l'heure de la carte, la même pour tous (calculée à partir des
	 *  propriétés répliquées) ; aucune sur un serveur dédié. L'interface de T09a la reprendra plus tard (Source/HotPoint/UI). */
	TSharedPtr<SWidget> Horloge;
	void PoserHorloge();
	void RetirerHorloge();

	TArray<FHotPointMeteo> Meteos;
	float HumiditeMeteo = 0.f;      // séchage de la pluie tombée pendant la partie
	float HumiditeSol = 0.f;        // humidité effective, y compris les restes de l'averse initiale
	float BiaisDeBase = 0.f;
	FLinearColor TeinteBrume = FLinearColor::White;
	FLinearColor LueurBrume = FLinearColor::White;
	uint32 NumeroEclair = 0;
	double FinEclair = 0.0;
	double ProchainEclair = 0.0;

	double Maintenant() const;
	void ChoisirSuivante(double Quand);
	void Appliquer(float DeltaSeconds);

	// Les mâts sont des instances cassables. Seuls les plus proches ont une lumière locale.
	struct FLanterne
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mats;
		int32 Index;
		FVector Tete;
		bool bModerne;
		/** Une vitrine ou la lanterne d'une porte (27/12) : lumière plus courte, tournée vers le trottoir */
		bool bDevanture = false;
		FVector Vers = FVector::DownVector;
	};
	TArray<FLanterne> Lanternes;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Halos;
	UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> Faisceaux;
	/** Projecteurs des monuments (étiquette HP_Nuit) : allumés au crépuscule comme les rues ; leur force est celle posée dans la carte */
	TArray<TPair<TWeakObjectPtr<class USpotLightComponent>, float>> Projecteurs;
	float AttenteProjecteurs = 0.f;
	float AttenteEclairage = 0.f;
	FHotPointVolumeLumiere VolumeLumiere;
	bool bHalosMasques = false;
	void RepererLanternes();
	void EclairerRue(float DeltaSeconds, float Force);
	void MasquerHalos(bool bMasquer);

	/** Ciel Good SKY de cette machine (non répliqué, transitoire) ; nul sur un serveur dédié ou si HotPoint.Ciel.GoodSky vaut 0. */
	UPROPERTY(Transient) TObjectPtr<AActor> GoodSky;
	TSharedPtr<FStreamableHandle> ChargementGoodSky;   // gardé jusqu'à la fin du chargement
	int32 ModeGoodSkyPose = 0;         // mode du ciel posé (1 : suit notre soleil ; 2 : reçoit l'heure)
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> MatiereToon;   // rendu cartoon (HotPoint.Rendu.Toon)
	TSharedPtr<FStreamableHandle> ChargementToon;
	int32 ToonNiveauPose = 0;          // niveau du rendu cartoon posé (HotPoint.Rendu.Toon)
	int32 LumierePosee = -1;           // lumière posée (HotPoint.Rendu.Lumiere) ; -1 : rien encore
	FVector4 DosagePose = FVector4(0.0, 0.0, 0.0, 0.0);   // empreinte des dosages posés (HotPoint.Lumiere.*)
	FPostProcessSettings ReglagesOrigine;   // l'étalonnage de la carte au départ (repère du niveau 0)
	float GoodSkyHeure = -100.f;       // dernière heure envoyée (on n'envoie qu'après un vrai changement)
	int32 GoodSkyNuages = -1;          // dernière couverture envoyée (indice de l'énumération du pack)
	int32 GoodSkyEffet = -1;           // dernier effet envoyé (orage ou aucun)
	float SoleilElevation = -1000.f;   // dernière orientation donnée au soleil (on ne la change que par pas de 0,25° :
	float SoleilAzimut = -1000.f;      // le cache des ombres n'est plus invalidé à chaque image)
	/** T10 (19/12) : nuages peints (textures de ChatGPT) sur une voûte qui suit la caméra de cette machine, devant le dôme de Good SKY :
	 *  cumulus dorés des images du créateur, que le pack n'a pas. HotPoint.Lumiere.NuagesPeints 0 : sans eux. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> VouteNuages;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> NuagesPeints;
	/** TG3 (26/12) : le même ciel, opaque, que seule la lumière du ciel voit : la ville est éclairée et reflétée par le ciel affiché.
	 *  HotPoint.Lumiere.CielImage 0 : comme avant (le ciel du pack, caché derrière la voûte). */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> VouteEclairage;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CielEclairage;
	bool bGoodSkyEclaire = true;       // le dôme du pack entre dans la lumière du ciel
	void EclairerParLeCiel(bool bActif);
	void PoserNuagesPeints();
	void PiloterNuagesPeints(const FHotPointMeteo& M, float Elevation, float Jour);
	void PoserGoodSky();
	void GoodSkyCharge();
	void PiloterGoodSky(const FHotPointMeteo& M, float Heure);
};
