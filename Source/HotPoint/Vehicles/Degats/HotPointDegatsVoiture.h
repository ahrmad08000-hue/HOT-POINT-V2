// 08.5 à 08.8 (03/12, session Développement) : la vie d'une voiture, décidée par le serveur seul (fiche
// TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md, B7 et la méthode 08.5 à 08.8). Chiffres : Data/DegatsVoitures.csv.
//   - 08.5 : 1 000 points pour toutes ; chaque choc (AHotPointVoiture::OnChoc, serveur) coûte la courbe de B7 selon la vitesse de
//     rapprochement ; police × 0,6 ; contre une voiture de circulation × 0,5 ; percutée par une voiture de police conduite : × 1,5 si son
//     conducteur est recherché, 0 s'il ne l'est pas.
//   - 08.6 : le contrat des dégâts visibles (FHotPointDegatsVisibles, répliqué par la voiture) : côté touché, vie, état ; turbo coupé
//     sous 10 % (l'entrée du turbo est ignorée au pas, la conduite ne change pas).
//   - 08.7 : à 0, moteur cassé (AHotPointVoiture::DefinirMoteurCasse) ; personne n'y monte ; épave 180 s, puis une voiture garée revient
//     à sa place réparée quand personne n'est à moins de 100 m, les autres disparaissent.
//   - 08.8 : balles (IHotPointCibleBalle, par la voiture) : `degats_vehicule_pct` × 10 ; jamais d'un policier sur un non-recherché.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointDegatsVoiture.generated.h"

class AHotPointVoiture;

/** La ligne VOITURES de Data/DegatsVoitures.csv */
struct FHotPointLigneDegatsVoiture
{
	float Vie = 1000.f;
	float PoliceResistance = 0.6f;
	float CirculationFacteur = 0.5f;
	float PercuterRecherche = 1.5f;
	/** La courbe des chocs : (km/h ; % de la vie), droite entre deux points, 0 sous le premier */
	TArray<FVector2f> Courbe = { { 15.f, 0.f }, { 40.f, 3.f }, { 70.f, 12.f }, { 110.f, 45.f }, { 150.f, 170.f } };
	/** Un côté est « détruit » (255) après ce pourcentage de la vie reçu sur lui */
	float ZonePleinePct = 40.f;
	float TurboCoupePct = 10.f;
	float EpaveS = 180.f;
	float RetourPersonneM = 100.f;
	/** 08.15, la saisie (Vehicles/Saisie/HotPointSaisie) : tenue à cette vitesse au plus, une voiture de police à cette distance (ou un
	 *  policier debout à celle-là), pendant ce temps ; dégagée au-delà de cet écart */
	float SaisieKmh = 5.f;
	float SaisieDistanceM = 6.f;
	float SaisiePietonM = 2.f;
	float SaisieS = 5.f;
	float SaisieEcartM = 4.f;
	/** Descendre après ce temps tenu, c'est la perdre ; sans conducteur, le compte est gardé ce temps */
	float SaisieDescenteS = 2.5f;
	float SaisieMemoireS = 10.f;
	/** Fermée à tous pendant ce temps, puis elle disparaît ; le voleur sorti ne peut être plaqué pendant ce temps */
	float SaisieFermeeS = 60.f;
	float SaisieProtectionS = 2.f;
};

/** Ce que le serveur sait d'un choc (règle pure) */
struct FHotPointCasChocVoiture
{
	float VitesseKmh = 0.f;
	bool bPolice = false;
	bool bAutreCirculation = false;
	/** L'autre est une voiture de police conduite (joueur ou IA) */
	bool bAutrePoliceConduite = false;
	/** Mon conducteur : 0 aucun, 1 recherché, 2 pas recherché */
	int32 Conducteur = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointDegatsVoiture : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointDegatsVoiture();

	static UHotPointDegatsVoiture* De(const AActor* Voiture);
	static const FHotPointLigneDegatsVoiture& Ligne();

	/** La part de la vie (en %) qu'un choc retire, avant les multiplicateurs */
	static float PctSelonVitesse(float VitesseKmh, const FHotPointLigneDegatsVoiture& L);
	/** Les points que ce choc retire à cette voiture */
	static float PointsDuChoc(const FHotPointCasChocVoiture& Cas, const FHotPointLigneDegatsVoiture& L);
	/** Les points qu'une balle retire (0 : un policier ne tire jamais utilement sur la voiture d'un non-recherché) */
	static float PointsDeLaBalle(float PctArme, bool bTireurPolice, int32 Conducteur, const FHotPointLigneDegatsVoiture& L);
	/** Le côté touché d'après la normale du choc, dans le repère de la voiture : 0 avant, 1 arrière, 2 gauche, 3 droite */
	static int32 Cote(const FVector& NormaleLocale);

	/** Mon conducteur : 0 aucun, 1 recherché, 2 pas recherché (joueur, pack ou ancien personnage) */
	static int32 EtatConducteur(const AHotPointVoiture* V);

	// ---- serveur ----
	/** Applique des points de dégâts (choc ou balle) ; `NormaleMonde` : d'où vient le coup (côté touché) */
	void ServeurDegats(float Points, const FVector& NormaleMonde, const TCHAR* Cause);
	/** Un choc (OnChoc de la voiture ; directement par les essais) */
	void ServeurChoc(AActor* Autre, float VitesseKmh, const FVector& Normale);
	/** Une balle (par la voiture, IHotPointCibleBalle) */
	void ServeurBalle(float PctArme, AActor* Tireur, const FVector& Normale);
	/** Réparée à neuf (retour d'une épave garée ; commissariat plus tard) */
	void ServeurReparer();
	/** Le temps passe (Tick du serveur ; directement par les essais) */
	void ServeurAvancer(float Dt);

	/** Sondes des essais réseau (Python) : « avant arriere gauche droite vie etat casse turbo_coupe » vu sur cette machine ; vide sans voiture */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString VisiblesDe(const AActor* Voiture);

	float GetVie() const { return Vie; }
	/** 0 à 1 (T104 : l'état de la voiture au garage) */
	float GetPartVie() const;
	bool EstEpave() const { return bEpave; }
	int32 NbChocs = 0;
	int32 NbBalles = 0;
	int32 NbBallesIgnorees = 0;
	int32 NbRetours = 0;

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent interface

private:
	void SurChoc(AHotPointVoiture* Voiture, AActor* Autre, float VitesseKmh, FVector Point, FVector Normale);
	void Publier();

	float Vie = 1000.f;
	/** Les points reçus par côté */
	float ParCote[4] = { 0.f, 0.f, 0.f, 0.f };
	bool bEpave = false;
	float EpaveDepuis = 0.f;
	bool bGaree = false;
	FTransform PlaceGaree;
};
