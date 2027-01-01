// DA8 (31/12) : le train de la ville neuve (fiche TASKS/DA8-train.md, plan E). Ce fichier : la voie, les arrêts, les rames et
// l'horaire, sans acteur ni monde. Tables : Data/VilleNeuve/Train_*.csv, écrites par Tools/ville_neuve/voie_train.py.
// L'horaire ne dépend que de l'heure : la même heure du serveur donne la même place du train sur toutes les machines.

#pragma once

#include "CoreMinimal.h"

/** Une ligne : des points (haut du rail, cm) et la distance parcourue jusqu'à chacun. */
struct HOTPOINT_API FHotPointVoie
{
	TArray<FVector> Points;
	TArray<double> Cumul;
	TArray<bool> Tunnel;
	double Longueur = 0.0;
	bool bFermee = false;

	void Finir(bool bInFermee);
	/** Position et direction (de longueur 1) à la distance S ; S tourne sur une ligne fermée, est borné sinon. */
	void A(double S, FVector& Position, FVector& Direction) const;
	bool DansTunnel(double S) const;
	double Ramener(double S) const;

private:
	int32 Indice(double S) const;
};

struct HOTPOINT_API FHotPointRame
{
	FName Nom;
	FName Ligne;
	TArray<FName> Voitures;
	double Vitesse = 1500.0;       // cm/s
	double Acceleration = 80.0;    // cm/s²
	double Arret = 25.0;           // s
	double Decalage = 0.0;         // part du tour
};

struct FHotPointEtatTrain
{
	double S = 0.0;          // distance du milieu de la rame le long de la voie [cm]
	double Vitesse = 0.0;    // signée [cm/s]
	int32 Arret = INDEX_NONE;    // arrêt où la rame est à quai, INDEX_NONE en marche
	int32 Prochain = 0;          // prochain arrêt (ou l'arrêt en cours)
	double Reste = 0.0;          // à quai : secondes avant le départ ; en marche : secondes avant l'arrivée
	double Depuis = 0.0;         // secondes depuis l'arrivée ou le départ
};

/** La suite « à quai puis en route », répétée sans fin. */
struct HOTPOINT_API FHotPointHoraire
{
	struct FTrajet
	{
		double Depart = 0.0;     // s à l'arrêt de départ
		double Distance = 0.0;   // signée (la navette revient en arrière)
		double Duree = 0.0;
		int32 ArretDepart = 0;
		int32 ArretArrivee = 0;
	};

	TArray<FTrajet> Trajets;
	double Arret = 25.0;
	double Vitesse = 1500.0;
	double Acceleration = 80.0;
	double Cycle = 0.0;

	/** Arrets : les distances des arrêts, croissantes. */
	static FHotPointHoraire Construire(const FHotPointVoie& Voie, const TArray<double>& Arrets, double V, double A, double DureeArret);
	FHotPointEtatTrain A(double T) const;
	/** Durée d'un trajet de D cm, départ et arrivée à vitesse nulle. */
	static double Duree(double D, double V, double A);
	/** Distance parcourue et vitesse, T secondes après le départ d'un trajet de D cm. */
	static void Avancer(double D, double V, double A, double T, double& Parcouru, double& Allure);
};

/** Tout ce que disent les tables. */
struct HOTPOINT_API FHotPointReseauFerre
{
	TMap<FName, FHotPointVoie> Voies;
	TMap<FName, TArray<TPair<FName, double>>> Arrets;    // par ligne, distances croissantes
	TArray<FHotPointRame> Rames;

	/** Lit Data/VilleNeuve/Train_Voie.csv, Train_Gares.csv et Train_Rames.csv ; faux (et le dit au journal) s'il en manque. */
	bool Lire(const FString& Dossier = FString());
	const FHotPointRame* Rame(FName Nom) const;
	FHotPointHoraire Horaire(const FHotPointRame& R) const;
};
