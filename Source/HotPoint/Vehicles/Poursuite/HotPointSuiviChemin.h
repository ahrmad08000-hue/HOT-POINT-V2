// Suivre un chemin (T02p, tâche 6) : le pilote commun aux essais (le tour de L_Ville conduit par la conduite neuve) et aux IA d'essai
// (police qui poursuit, bandit qui fuit : tâche 7). Un calcul sans UObject à lui : il lit la voiture (position, cap, vitesse) et rend
// les touches qu'un joueur appuierait (FHotPointEntreesVoiture), sans aucune triche : la même voiture, les mêmes touches, la même
// adhérence. Tous les chiffres de réglage viennent des lignes de Data/PiloteIA.csv (FHotPointLignePiloteIA) et de
// Data/ConduitePoursuite.csv (FHotPointLigneConduitePoursuite), lues par l'appelant sur le fil du jeu : ce calcul ne lit aucune table.
//
// Le pilote (fiche T02p, tâche 6) :
//   - VOLANT : poursuite pure. Le point visé est sur le chemin, clamp(v × anticipation_s, anticipation_min_m, anticipation_max_m)
//     devant le point du chemin le plus proche de la voiture ; la rotation voulue pour l'atteindre est 2·v·sin(α)/distance (α : angle
//     entre le nez et le point visé, positif à droite ; point visé derrière la voiture : sin(α) compté ±1, volant à fond de son côté) ;
//     le volant est celui qui fait viser cette rotation à la conduite (HotPointPoursuiteCalcul::RotationViseeRadS, la loi même de la
//     conduite, inversée), borné à ±1. La fiche dit « rotation voulue / RotationViseeRadS(1, v) » : c'est pareil là où la loi est
//     droite, mais elle ne l'est pas (tangente du braquage, plafond de l'adhérence : à 150 km/h, 8 % de volant donnent déjà la
//     rotation la plus grande) ; le simple rapport y demanderait jusqu'à 13 fois trop de rotation.
//   - VITESSE VISÉE : la plus petite de VitesseMaxKmh et de √(marge_adherence × adhérence latérale / courbure) sur les prochains
//     (v² / 2·frein + 10 m) de chemin, et sur l'arc qui mène au point visé (2·sin(α)/distance : ajouté à la fiche, sans lui la voiture
//     réaccélère au milieu d'une épingle dès que le virage est passé derrière le point du chemin le plus proche d'elle, et sort large) ;
//     gaz ou frein tout ou rien, avec 5 km/h d'hystérésis. Ni frein à main ni turbo (l'IA de la tâche 7 les ajoute elle-même).
//
// Tout est en mètres dans le plan du monde (X, Y d'Unreal divisés par 100), comme FHotPointRuesVille. Un objet par voiture conduite
// (il garde le point du chemin où en est la voiture et l'état des pédales) ; fil du jeu, serveur.

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Voiture/HotPointEntreesVoiture.h"
#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"

class AHotPointVoiture;

struct FHotPointSuiviChemin
{
	/**
	 * Le chemin à suivre [m] (au moins 2 points distincts, sinon aucun : Conduire rend des touches lâchées) ; bBoucle : le dernier point
	 * rejoint le premier (un tour). Chemin ouvert : le point visé s'arrête au dernier point. La voiture repart du point du chemin le
	 * plus proche d'elle. Les pédales gardent leur état (l'hystérésis tient quand le chemin est refait à chaque image, comme le « droit
	 * sur » des IA) : seul Reinitialiser les remet au gaz.
	 */
	void DefinirChemin(TArray<FVector2D> PointsM, bool bBoucle);

	/** Rouler à côté du chemin [m, positif à droite] : éviter un obstacle (08.15) ; gardé d'un chemin à l'autre */
	void DefinirDecalage(float DroiteM) { Decalage = DroiteM; }

	/** Les pédales remises au gaz : une voiture qui repart de zéro (IA démarrée, voiture reposée ailleurs, nouveau chemin des rues d'une IA) */
	void Reinitialiser();

	/**
	 * Les touches qui font suivre le chemin à la voiture (fil du jeu, serveur ; à chaque image). Pilote : la ligne de Data/PiloteIA.csv ;
	 * Conduite : les réglages de la conduite neuve de cette voiture (GetConduitePoursuite().GetReglages()) ; VitesseMaxKmh : la vitesse
	 * que le pilote ne dépasse jamais.
	 */
	FHotPointEntreesVoiture Conduire(const AHotPointVoiture& Voiture, const FHotPointLignePiloteIA& Pilote, const FHotPointLigneConduitePoursuite& Conduite, float VitesseMaxKmh);

	/**
	 * Le même calcul, la voiture donnée par ce qu'il en lit : Ici, sa position dans le plan du monde [m] ; NezPlan, la direction de son
	 * nez dans ce plan (X, Y du vecteur avant ; pas forcément de longueur 1) ; VitesseMS, sa vitesse vers le nez [m/s]. Pour les essais
	 * sans monde.
	 */
	FHotPointEntreesVoiture Conduire(const FVector2D& Ici, const FVector2D& NezPlan, float VitesseMS, const FHotPointLignePiloteIA& Pilote, const FHotPointLigneConduitePoursuite& Conduite, float VitesseMaxKmh);

	/** Le point du chemin à DistanceM devant la voiture [m] (chemin ouvert : son dernier point au plus) ; faux sans chemin */
	bool PointDevant(float DistanceM, FVector2D& Out) const
	{
		Out = PointA(Avancement + DistanceM);
		return Points.Num() > 1;
	}

	/** La distance sur le chemin, depuis son premier point, du point le plus proche de la voiture [m] (au dernier Conduire) */
	float AvancementM() const { return Avancement; }
	/** La distance de la voiture au chemin [m] (au dernier Conduire) */
	float EcartM() const { return Ecart; }

	/** Pour comprendre (essais, télémétrie) : la longueur du chemin [m], la vitesse visée [km/h] et le volant voulu (-1 à 1) au dernier Conduire */
	float LongueurM() const { return Longueur; }
	float VitesseViseeKmh() const { return VitesseVisee; }
	float VolantVoulu() const { return Volant; }

private:
	/** Le point du chemin à cette distance de son premier point, le long du chemin [m] (bouclé : ramenée dans le tour ; ouvert : bornée) */
	FVector2D PointA(float DistanceM) const;
	/** Le point du chemin le plus proche de IciM [m] : Segment, PartSegment, Avancement, Ecart */
	void Projeter(const FVector2D& IciM);

	/** Les points du chemin [m] et la distance de chacun au premier, le long du chemin (bouclé : un de plus, le retour au premier) [m] */
	TArray<FVector2D> Points;
	TArray<float> Cumul;
	/** La courbure du chemin à chaque point [1/m] */
	TArray<float> Courbure;
	bool bBoucle = false;
	float Longueur = 0.f;

	/** Le segment du chemin où est le point le plus proche de la voiture (INDEX_NONE : à chercher partout), et où sur lui (0 à 1) */
	int32 Segment = INDEX_NONE;
	float PartSegment = 0.f;
	float Avancement = 0.f;
	float Ecart = 0.f;
	float VitesseVisee = 0.f;
	float Volant = 0.f;
	float Decalage = 0.f;

	/** Les pédales, tout ou rien : gaz jusqu'à la vitesse visée, frein au-delà de la vitesse visée + l'hystérésis, sinon ni l'un ni l'autre
	 *  (gardées d'un chemin à l'autre ; Reinitialiser les remet au gaz) */
	enum class EPedale : uint8 { Gaz, Libre, Frein };
	EPedale Pedale = EPedale::Gaz;
};
