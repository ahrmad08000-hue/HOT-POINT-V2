// 08.15 (fiche TASKS/T0815-police-voiture.md) : ce qu'un policier IA retient quand il conduit : ce qu'il a décidé, son pilote, son chemin.
// Le comportement est dans Police/HotPointPolicierIAVoiture.cpp ; les chiffres, dans Data/Police.csv (voiture_*) et Data/PiloteIA.csv.

#pragma once

#include "CoreMinimal.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "Vehicles/Poursuite/HotPointEvitement.h"
#include "Vehicles/Poursuite/HotPointPiloteIA.h"

/** Ce que fait un policier IA au volant */
enum class EHotPointConduitePolice : uint8
{
	/** Rien à faire : arrêté */
	Attente,
	/** Il fouille la zone de recherche, sirène éteinte */
	Patrouille,
	/** Il va dans la zone, sirène allumée */
	VersZone,
	/** Il va voir un bruit, ou porter renfort */
	VersBruit,
	/** Perdu de vue : il va où le recherché allait */
	Piste,
	/** Le recherché est au volant : il le poursuit */
	Poursuite,
	/** Le recherché est à pied : il s'en approche en voiture */
	VersPieton,
	/** Il s'arrête et descend */
	Descente
};

struct FHotPointVolantPolice : FHotPointEvitement
{
	/** Le recherché qu'il suit reste vu tout autour de lui en deçà de cette distance [cm] (rétroviseurs) */
	static constexpr float RetroviseursCm = 2500.f;

	FHotPointPiloteIA Pilote;
	EHotPointConduitePolice Conduite = EHotPointConduitePolice::Attente;
	/** Son conducteur : palier 2 à 4, place dans la poursuite */
	int32 Palier = 2;
	int32 Rang = 0;
	bool bPret = false;

	/** Le point de patrouille en cours et l'heure où il en prend un autre [s] */
	FVector But = FVector::ZeroVector;
	bool bBut = false;
	double ButJusqua = 0.0;
	/** La hauteur du but, pour trouver la voie (un pont passe au-dessus d'une rue) */
	float ButZ = 0.f;
	double Decision = 0.0;
	double DescenteLe = 0.0;
	/** Arrêté au bout de ce qu'une voiture peut faire, depuis [s] ; négatif sinon */
	double AuBoutLe = -1.0;
	/** Points de patrouille inaccessibles à la suite */
	int32 ButsRates = 0;
	/** Le dernier chemin hors des rues : d'où, vers où, réutilisable jusqu'à [s] */
	FVector CheminDe = FVector::ZeroVector;
	FVector CheminVers = FVector::ZeroVector;
	double MemeCheminJusqua = -1.0;

	/** « Droit sur elle » : le dernier jugement, gardé un dixième de seconde */
	double LigneLe = -1.0;
	bool bLigneLibre = false;

	/** Le chemin des voies en cours, avec ses hauteurs */
	FHotPointCheminRoute Chemin;
	double Sirene = 0.0;
	bool bSirene = false;
	FRandomStream Hasard;

	// Changer de véhicule ne doit pas transmettre au conducteur une position invisible.
	static bool ReconnaitChangement(bool bVisible, double DistanceDernierLieuCm)
	{
		return bVisible && DistanceDernierLieuCm <= 3000.;
	}

	static bool GardePiste(double DepuisVueS, double MemoireS)
	{
		return DepuisVueS >= 0. && DepuisVueS < MemoireS;
	}

	static const TCHAR* Nom(EHotPointConduitePolice C);
	/** Temps de calcul de tous les policiers au volant depuis le début [s], et nombre d'images (mesure du serveur) */
	static double CoutS;
	static int64 CoutNb;
};
