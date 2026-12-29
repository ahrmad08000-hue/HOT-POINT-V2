// TM4 — circulation civile : la conduite de toutes les voitures de la circulation, sur le serveur (fiche TASKS/TM4-circulation.md).
//
// Méthode (étude §1, sources citées dans la fiche) :
//   - suivre sa voie : position = (voie, abscisse, décalage) ; la voiture avance le long des voies et des raccords du réseau ;
//   - vitesse : modèle IDM (Intelligent Driver Model, Treiber, Hennecke et Helbing 2000 ; traffic-simulation.de) :
//       a = a_max [1 - (v/v0)^4 - (s*/s)^2], s* = s0 + v T + v dv / (2 sqrt(a_max b)) ;
//     v0 = vitesse de la route x (1 ± 10 km/h) (pack, ADVKAISpawner) ; virages : v <= sqrt(0,4 x adhérence x g x R) (pack, pile P
//     du trafic, PawnMaxAccelerationScale 0,4), anticipés au freinage confortable ; le « meneur » est la voiture, l'obstacle (voiture de
//     joueur, personnage, épave) ou la ligne d'arrêt la plus proche devant, le long du chemin prévu ;
//   - carrefours : réservation du raccord (« intersection manager » premier arrivé premier servi, Dresner et Stone 2008) : on n'entre
//     que si aucun raccord en conflit n'est réservé et s'il y a la place à la sortie (pas de blocage du carrefour) ; feux : le raccord
//     n'est réservable qu'au vert (ou à l'orange si l'on ne peut plus s'arrêter) ;
//   - réactions : se ranger devant une voiture d'urgence (sirène), laisser passer un joueur bloqué, panique aux coups de feu, contourner
//     un obstacle arrêté, klaxon ;
//   - les voitures sorties de leur voie (choc : physique) sont gérées par le sous-système, qui les rend à la simulation.
// C++ pur : le même code tourne dans le jeu (UHotPointCirculationSousSysteme) et dans les essais sans monde (HotPoint.TM4.Simulation.*).

#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

class FHotPointCirculationReseau;
class FHotPointCircDonnees;
struct FHotPointCircModele;

enum class EHotPointCircEtat : uint8
{
	/** Suit sa voie */
	Roule,
	/** Hors de sa voie, poussée par la physique (choc) : le sous-système la conduit */
	Physique,
	/** Ne peut plus repartir (retournée, hors de la route) : attend d'être retirée */
	Accidentee
};

/** Pourquoi la voiture freine (essais, journal) */
enum class EHotPointCircRaison : uint8 { Aucune, Voiture, Obstacle, Feu, Carrefour, Virage, Urgence, FinDeVoie };

struct FHotPointCircAgent
{
	bool bActif = false;
	int32 Id = 0;
	int32 Modele = 0;
	EHotPointCircEtat Etat = EHotPointCircEtat::Roule;
	int32 Voie = INDEX_NONE;
	float S = 0.f;          // abscisse [cm]
	float V = 0.f;          // vitesse [cm/s]
	float A = 0.f;          // accélération [cm/s²]
	/** Les voies à venir après la voie actuelle */
	TArray<int32, TInlineAllocator<6>> Route;
	float DemiLongueur = 225.f, DemiLargeur = 90.f;
	float FacteurVitesse = 1.f;
	/** Écart vers la droite du milieu de la voie [cm], et l'écart visé */
	float Decalage = 0.f, DecalageCible = 0.f;
	/** Adhérence du sol sous la voiture (sol x pluie) : virages et freinage */
	float Adherence = 1.f;
	float Panique = 0.f;            // s restantes
	float Rangement = 0.f;          // s restantes (sirène, joueur bloqué)
	bool bForcerPassage = false;    // passe au rouge si le carrefour est libre (joueur bloqué derrière)
	float TempsArret = 0.f;         // s à l'arrêt
	/** Diagnostic (essais) : refus de réservation par cause, et la dernière voiture qui a bloqué (conflit) ou eu la priorité */
	int32 NbRefusPriorite = 0, NbRefusConflit = 0, NbRefusSortie = 0, DernierBloqueur = INDEX_NONE;
	/** Diagnostic : les 8 derniers refus (heure, cause 1 priorité 2 conflit 3 sortie, bloqueur, sa voie, sa réservation, raccord en cause) */
	struct FRefus { float Heure = 0.f; int32 Cause = 0, Bloqueur = INDEX_NONE, VoieBloqueur = INDEX_NONE, ResBloqueur = INDEX_NONE, Raccord = INDEX_NONE; };
	FRefus Refus[8];
	int32 NbRefus = 0;
	float TempsObstacle = 0.f;      // s derrière un obstacle arrêté qui n'est pas une voiture de la circulation
	float Contournement = 0.f;      // s restantes à rouler décalée pour contourner un obstacle (voie d'en face)
	float TempsJoueurDerriere = 0.f;
	float ReposKlaxon = 0.f;
	uint8 Klaxons = 0;              // compteur (chaque +1 = un coup de klaxon)
	int32 Reservation = INDEX_NONE; // raccord réservé
	float AgeReservation = 0.f;
	float Detresse = 0.f;           // s restantes de feux de détresse
	float Retenue = 0.f;            // s : quelqu'un ouvre sa portière : elle freine et ne repart pas
	int8 Clignotant = 0;            // -1 gauche, +1 droite
	bool bFrein = false;
	EHotPointCircRaison Raison = EHotPointCircRaison::Aucune;
	float Ecart = 0.f;              // écart au meneur [cm] (essais)
	float VVisee = 0.f;             // vitesse visée au dernier pas [cm/s] (essais)
	FRandomStream Hasard;
};

/** Ce qui n'est pas une voiture de la circulation qui suit sa voie : voitures et personnages des joueurs, policiers, épaves, voitures
 *  de la circulation en physique */
struct FHotPointCircObstacle
{
	FVector Lieu = FVector::ZeroVector;
	FVector Vitesse = FVector::ZeroVector;
	FVector Avant = FVector::ForwardVector;
	float DemiLongueur = 50.f, DemiLargeur = 50.f;
	/** Voiture d'urgence (sirène allumée, police IA aux gyrophares) */
	bool bUrgence = false;
	/** Voiture d'un joueur (laisser passer quand il est bloqué derrière ; klaxon) */
	bool bVoitureJoueur = false;
	/** Index d'un agent (voiture de la circulation en physique) ; INDEX_NONE sinon */
	int32 Agent = INDEX_NONE;
	bool bPieton = false;
};

/** Les réglages de conduite (CirculationReglages.csv), en cm et s */
struct FHotPointCircParams
{
	float TempsSuivi = 1.5f, EcartMin = 200.f, Acceleration = 150.f, FreinageConfort = 200.f, Exposant = 4.f;
	float PartUrgence = 0.8f, PartVirage = 0.4f, VariationVitesse = 278.f, TempsReaction = 1.f;
	float FeuVert = 25.f, FeuJaune = 3.f, FeuDegagement = 2.f;
	float DelaiReservation = 8.f;
	float UrgenceDistance = 7000.f, UrgenceDecalage = 160.f, UrgenceVitesse = 278.f, UrgenceReprise = 2.f;
	float BloqueAttente = 2.f;
	float PaniqueRayon = 8000.f, PaniqueDuree = 12.f, PaniqueFacteurVitesse = 1.4f, PaniqueFacteurSuivi = 0.5f;
	float ContournementAttente = 4.f, ContournementDuree = 8.f, ContournementLibre = 4000.f;
	float FileJoueur = 4000.f;
	float PoidsToutDroit = 0.5f, PoidsTourner = 0.25f;
	float KlaxonAttente = 2.f, KlaxonRepos = 4.f;
	void Lire(const FHotPointCircDonnees& D);
};

class HOTPOINT_API FHotPointCirculationSimulation
{
public:
	void Initialiser(const FHotPointCirculationReseau* InReseau, const FHotPointCircParams& InParams);

	/** Ajoute une voiture (voie, abscisse, vitesse, modèle) ; renvoie son index (stable jusqu'à Retirer) */
	int32 Ajouter(int32 Voie, float S, float V, const FHotPointCircModele& Modele, int32 IndexModele, int32 Graine);
	void Retirer(int32 Index);

	/** Un pas de la simulation : Dt [s], Temps du serveur [s] (feux), obstacles du monde, coups de feu de ce pas */
	void Avancer(float Dt, double Temps, TConstArrayView<FHotPointCircObstacle> Obstacles, TConstArrayView<FVector> Tirs);

	/** La place d'une voiture qui suit sa voie : lieu au sol (milieu de la voiture) et sens */
	void Pose(const FHotPointCircAgent& Agent, FVector& Lieu, FVector& Direction) const;

	/** Une voiture quitte sa voie (choc) : réservation libérée, Etat = Physique */
	void Sortir(int32 Index);
	/** Une voiture en physique revient sur la voie la plus proche (dans son sens) ; faux s'il n'y en a pas à moins de 3 m */
	bool Reprendre(int32 Index, const FVector& Lieu, const FVector& Avant, float VitesseCmS);
	void Accidenter(int32 Index);

	/** Les zones barrées (ruban d'une scène de crime, S4) : centre et rayon [cm] ; le choix du chemin évite les voies qui y passent */
	void DefinirBarrages(const TArray<FVector4>& Zones) { Barrages = Zones; }
	/** La voie passe dans une zone barrée */
	bool VoieBarree(int32 Voie) const;

	/** Une place libre sur une voie : aucune voiture à moins de Ecart [cm] ; vrai si libre */
	bool PlaceLibre(int32 Voie, float S, float Ecart) const;

	int32 NbActifs() const { return NbActifsCache; }
	TArray<FHotPointCircAgent> Agents;
	const FHotPointCirculationReseau* GetReseau() const { return Reseau; }
	const FHotPointCircParams& GetParams() const { return Params; }
	/** Les voitures sur un raccord ou qui l'ont réservé (essais) */
	const TArray<int32>& Occupation(int32 Raccord) const;

	/** Lecture seule (diagnostic des essais) : raccord -> voitures qui l'occupent ou le réservent */
	const TMap<int32, TArray<int32>>& Occupations() const { return OccupationRaccords; }

private:
	const FHotPointCirculationReseau* Reseau = nullptr;
	FHotPointCircParams Params;
	TArray<int32> Libres;
	int32 NbActifsCache = 0;
	/** Par voie : les voitures (Roule) triées par abscisse ; reconstruit à chaque pas */
	TArray<TArray<int32>> ParVoie;
	TArray<int32> VoiesTouchees;
	/** Par raccord : les voitures qui l'ont réservé ou qui y roulent */
	TMap<int32, TArray<int32>> OccupationRaccords;
	TArray<FVector4> Barrages;
	/** Les obstacles du pas en cours (ceux du monde + les voitures de la circulation sorties de leur voie : dépassement, rangement) */
	TArray<FHotPointCircObstacle> ObstaclesPas;
	/** Par raccord : la voiture arrêtée à la ligne qui l'attend depuis le plus longtemps (refus pour conflit), et depuis combien de
	 *  temps [s] ; celles du pas d'avant servent de priorité (premier arrivé, premier servi : Dresner et Stone 2008) */
	TMap<int32, TPair<int32, float>> Attentes, AttentesAvant;
	/** Le dernier refus d'EssayerReserver venait d'un raccord en conflit occupé (et non de la place à la sortie) */
	bool bRefusConflit = false;

	void RemplirParVoie();
	int32 ChoisirSuite(FHotPointCircAgent& Agent, int32 Voie) const;
	void PrevoirRoute(FHotPointCircAgent& Agent, float Distance) const;
	bool EssayerReserver(int32 Index, int32 Raccord, float DistanceFin, double Temps);
	/** Libère la réservation ; bTout : aussi le raccord où l'on roule (retrait, physique) */
	void Liberer(int32 Index, bool bTout = false);
	void ConduireUn(int32 Index, float Dt, double Temps, TConstArrayView<FHotPointCircObstacle> Obstacles);
	void ChangerDeVoie(FHotPointCircAgent& Agent, int32 NouvelleVoie, bool bVersGauche);
	float IDM(float V, float V0, float Ecart, float VMeneur, float Suivi) const;
};
