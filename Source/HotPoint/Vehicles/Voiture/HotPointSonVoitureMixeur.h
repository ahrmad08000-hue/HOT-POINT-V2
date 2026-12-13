// Le mélangeur du son d'UNE voiture (S1 sons-voitures, fiche TASKS/TS-sons-voitures.md) : il tourne sur le fil du son.
//
// Méthode (celle des jeux de course à boucles : Assetto Corsa, Forza Motorsport, Project CARS, avec FMOD) : pour le moteur et
// l'échappement, des boucles enregistrées chacune à un régime, pied au plancher et pied levé. Au régime du moment, on prend les deux
// boucles voisines (fondu à puissance égale), transposées au régime exact, et le même fondu entre pied au plancher et pied levé selon
// la charge. Le niveau suit une courbe (plus fort en montant dans les tours, plus faible pied levé). Par-dessus : sifflement du turbo,
// compresseur, limiteur, pneus (roulement selon le sol, mouillé ou sec ; glisse en travers et en long), vent, pluie sur la caisse,
// freins, nitro et flammes, et les sons ponctuels (passage de rapport, soupape de décharge, pets d'échappement, crépitements,
// admission, portes, chocs). Tout est mélangé ici en UN seul son, placé dans le monde sur la voiture : une seule voix par voiture
// (comme un événement FMOD), l'effet de passage (Doppler) appliqué à tout, et le détail réduit au loin (boucles « LOD » du pack).
//
// Le fil du jeu donne l'état (FHotPointEtatSonVoiture, sous un verrou court) et pousse les événements ; Rendre(...) calcule un
// paquet d'échantillons. Le même code sert hors du jeu (essais, fichiers à écouter).

#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "HAL/CriticalSection.h"
#include "Vehicles/Voiture/HotPointSonVoitureBanque.h"

/** L'état de la voiture pour le son (fil du jeu → fil du son) */
struct FHotPointEtatSonVoiture
{
	float Regime = 900.f;
	float Ralenti = 900.f;
	float Limite = 7000.f;
	/** Pied sur l'accélérateur, 0 à 1 */
	float Charge = 0.f;
	/** Pression du turbo, 0 à 1 */
	float Boost = 0.f;
	float VitesseKmh = 0.f;
	/** Glisse des pneus : en travers (dérive), en long (patinage, blocage), 0 à 1 */
	float GlisseLat = 0.f;
	float GlisseLong = 0.f;
	/** Gros freinage à petite vitesse (crissement des freins), 0 à 1 */
	float Freinage = 0.f;
	/** Pluie (0 à 1) sur la voiture du joueur ; sol mouillé (0 à 1) */
	float Pluie = 0.f;
	float Mouille = 0.f;
	/** Sol sous la voiture : 0 bitume, 1 terre, 2 herbe, 3 gravier */
	uint8 Sol = 0;
	/** Caméra dans l'habitacle (0 dehors, 1 dedans) ; celui qui écoute est derrière la voiture (0 devant, 1 derrière) */
	float Interieur = 0.f;
	float Arriere = 0.5f;
	/** Détail : 1 près (tout), 0 loin (boucles du loin seulement) */
	float Detail = 1.f;
	/** Effet de passage : rapport des fréquences entendues (1 : immobiles l'un par rapport à l'autre) */
	float Doppler = 1.f;
	/** Toux du moteur abîmé (0 à 1) */
	float Toux = 0.f;
	float VolumeDb = 0.f;
	bool bMoteur = false;
	bool bLimiteur = false;
	bool bNitro = false;
	bool bMarcheArriere = false;
	/** Pied levé à haut régime : la fenêtre des pets d'échappement est ouverte (décidé par le fil du jeu) */
	bool bPets = false;
};

/** Un son ponctuel demandé par le fil du jeu */
struct FHotPointEvenementSon
{
	FName Genre;
	/** Banque : 0 celle de la voiture, 1 la commune */
	uint8 Banque = 1;
	float GainDb = 0.f;
	/** Force (chocs : 1 à 3) ; 0 : n'importe lequel */
	int32 Force = 0;
	/** Hauteur (1 : telle quelle) */
	float Hauteur = 1.f;
	/** Retard avant de jouer [s] */
	float RetardS = 0.f;
	/** Spécial : coupure courte du moteur (passage de rapport) [s] ; démarrage ; calage */
	float CoupureS = 0.f;
	bool bDemarrage = false;
	bool bCalage = false;
};

class HOTPOINT_API FHotPointMixeurSonVoiture
{
public:
	FHotPointMixeurSonVoiture(float TauxSortie, FHotPointBanqueSonPtr Voiture, FHotPointBanqueSonPtr Commun,
		const FHotPointReglagesSonVoiture& Reglages, const FHotPointLigneSonVoiture& Ligne, uint32 GraineFixe = 0);

	/** Le taux de sortie réel (le générateur le donne avant le premier paquet) */
	void DefinirTauxSortie(float Taux) { TauxSortie = FMath::Max(Taux, 8000.f); }

	/** Fil du jeu */
	void DefinirEtat(const FHotPointEtatSonVoiture& Etat);
	void Pousser(const FHotPointEvenementSon& Evenement);

	/** Fil du son : NumSamples échantillons (mono) ; renvoie le niveau efficace du paquet */
	float Rendre(float* Sortie, int32 NumSamples);

	/** Voix lues au dernier paquet (essais : coût) */
	int32 GetVoixActives() const { return VoixActives; }
	/** Transposition moyenne des boucles du moteur et de l'échappement au dernier paquet (en octaves, pondérée par leur niveau) : la
	 *  qualité du fondu (les jeux à boucles restent sous une demi-octave ; 0 : boucles jouées à leur régime d'enregistrement) */
	float GetEcartTransposition() const { return EcartTransposition; }
	bool APonctuels() const { return Ponctuels.Num() > 0; }

private:
	struct FVoix
	{
		double Position = 0.0;
		float Gain = 0.f;
		float Cible = 0.f;
		float Hauteur = 1.f;
		float HauteurCible = 1.f;
		/** Groupe : 0 moteur (coupé par le limiteur, la toux, le rapport), 1 le reste */
		uint8 Groupe = 1;
		bool bActive = false;
	};
	struct FPonctuel
	{
		const FHotPointSegmentSon* Segment = nullptr;
		double Position = 0.0;
		float Gain = 1.f;
		float Hauteur = 1.f;
		float RetardS = 0.f;
	};
	/** Un jeu de boucles par régime (moteur ou échappement, pied au plancher ou pied levé), trié */
	struct FJeu
	{
		const FHotPointBanqueSon* Banque = nullptr;
		TArray<int32> Indices;
		TArray<float> Regimes;
		int32 Base = 0;
		/** Le premier est le ralenti enregistré, placé au ralenti de la voiture */
		bool bRalenti = false;
		bool Vide() const { return Indices.Num() == 0; }
		/** Boucles enregistrées à un régime (le ralenti mis à part) */
		int32 Enregistrees() const { return Indices.Num() - (bRalenti ? 1 : 0); }
		/** Le régime de la première boucle enregistrée à un régime (le ralenti mis à part) */
		float RegimeMin() const { return Regimes.Num() > (bRalenti ? 1 : 0) ? Regimes[bRalenti ? 1 : 0] : 0.f; }
	};

	void PreparerJeux();
	FJeu Jeu(const FHotPointBanqueSon* B, FName Genre, uint8 ChargeVoulue, int32 Base) const;
	/** Bouche les grands trous d'un jeu (deux boucles voisines à plus d'une quinte : rapport 1,5) avec les boucles de l'autre
	 *  état de charge qui tombent dedans : une boucle au bon régime vaut mieux qu'une boucle transposée de près d'une octave */
	static FJeu Combler(const FJeu& J, const FJeu& Autre);
	void ViserJeu(const FJeu& J, float Regime, float GainLin, uint8 Groupe);
	void Viser(int32 Voix, float GainLin, float Hauteur, uint8 Groupe);
	void ViserBoucle(const FHotPointBanqueSon* B, int32 Base, FName Genre, float GainLin, float Hauteur, uint8 Groupe, int32 Variante = 0);
	const FHotPointSegmentSon* Segment(int32 Voix) const;
	void Lancer(const FHotPointEvenementSon& E);
	static float Lire(const FHotPointSegmentSon& S, double Position);

	float TauxSortie;
	FHotPointBanqueSonPtr Voiture;
	FHotPointBanqueSonPtr Commun;
	FHotPointReglagesSonVoiture R;
	FHotPointLigneSonVoiture Ligne;

	FCriticalSection VerrouEtat;
	FHotPointEtatSonVoiture EtatPartage;
	TQueue<FHotPointEvenementSon, EQueueMode::Spsc> Evenements;

	// fil du son
	FHotPointEtatSonVoiture E;
	TArray<FVoix> Voix;
	TArray<int32> Actives;
	TArray<FPonctuel> Ponctuels;
	FJeu MoteurOn, MoteurOff, EchapOn, EchapOff, MoteurLoinOn, MoteurLoinOff, EchapLoinOn, EchapLoinOff;
	float RalentiJeux = -1.f;
	float Charge = 0.f;
	float Allumage = 0.f;
	float Coupure = 1.f;
	double CoupureFinS = 0.0;
	double DemarrageS = -1.0;
	double CalageS = -1.0;
	double TempsS = 0.0;
	double PhaseLimiteur = 0.0;
	double PhaseRecul = 0.0;
	double ToucheToux = 0.0;
	double FinToux = 0.0;
	float PasseBas = 0.f;
	float Doppler = 1.f;
	uint32 Graine = 0x2545F491u;
	int32 VoixActives = 0;
	double SommeEcart = 0.0;
	double SommeGainMoteur = 0.0;
	float EcartTransposition = 0.f;
	double ProchainPet = 0.0;
};
