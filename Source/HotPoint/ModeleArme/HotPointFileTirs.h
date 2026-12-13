// La file de tirs d'un tireur (atelier B, chose 17 ; méthode : fiche TASKS/TR1-regles-atelier-b.md). Le tir en trop n'est plus
// refusé : il attend son tour.
//
//   - Chaque tir reçoit une PLACE : le plus tard de « place du tir précédent + un intervalle » et « son arrivée ». L'intervalle vaut
//     1 / cadence_par_s (Armes.csv) raccourci de marge_cadence_pct (Data/ModeleArmeFile.csv). Après un silence, aucun crédit
//     accumulé : le premier part tout de suite, les suivants s'étalent à la cadence (jamais de rafale instantanée).
//   - Borne : un tir n'est accepté que si sa place est à file_max_s (0,5 s) au plus de son arrivée ; au-delà, refusé (rien compté).
//   - Chaque tir exécuté est jugé à L'HEURE OÙ IL A ÉTÉ TIRÉ, bornée à remontee_max_s avant l'exécution (la remontée des cibles).
// Pur, sans monde : UHotPointTirModele s'en sert (bFileDeTirs) ; UHotPointTirPack peut s'en servir pour le chemin du pack.

#pragma once

#include "CoreMinimal.h"

/** Un tir dans la file */
struct FHotPointTirEnFile
{
	/** Libre pour l'appelant (l'index de ses données) */
	int32 Id = 0;
	/** Heure du serveur à son arrivée [s] */
	double ArriveeS = 0.0;
	/** Heure où il a été tiré (annoncée et bornée par le modèle, ou estimée : arrivée moins l'aller simple) [s] */
	double HeureTirS = 0.0;
	/** Son tour [s, heure du serveur] */
	double PlaceS = 0.0;
};

/** Les réglages de la file (Data/ModeleArmeFile.csv) */
struct FHotPointReglagesFileTirs
{
	float FileMaxS = 0.5f;
	float MargeCadencePct = 10.f;
	float RemonteeMaxS = 0.5f;
};

struct FHotPointFileTirs
{
	double DernierePlaceS = -1.0e9;
	TArray<FHotPointTirEnFile> Attente;

	/** L'intervalle entre deux tirs exécutés [s] (0 : cadence inconnue, pas de file) */
	static double Intervalle(float CadenceParS);
	static const FHotPointReglagesFileTirs& Reglages();

	/** Un tir arrive : vrai s'il est accepté (exécuté à son tour, au plus file_max_s après son arrivée) ; faux : file pleine */
	bool Recevoir(int32 Id, double ArriveeS, double HeureTirS, float CadenceParS);
	/** Exécute, dans l'ordre, les tirs dont le tour est venu : Executer(tir, heure jugée) ; rend combien */
	int32 Traiter(double MaintenantS, TFunctionRef<void(const FHotPointTirEnFile& /*Tir*/, double /*HeureJugeeS*/)> Executer);
	/** Une nouvelle vie, une autre arme : la file repart de zéro (les tirs en attente sont abandonnés) */
	void Vider() { Attente.Reset(); DernierePlaceS = -1.0e9; }
};
