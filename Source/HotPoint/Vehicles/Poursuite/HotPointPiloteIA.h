// Les IA d'essai de la conduite de poursuite (T02p, tâche 7) : la décision d'une voiture IA, police qui poursuit ou bandit qui fuit.
// Un calcul sans UObject à lui : il lit sa voiture (position, cap, vitesse) et ce que le sous-système lui dit voir (FHotPointVueIA), et
// rend les touches qu'un joueur appuierait (FHotPointEntreesVoiture) : la même voiture, les mêmes touches, aucune triche d'adhérence.
// Il trouve son chemin dans la grille des rues de L_Ville (FHotPointRuesVille) et le suit avec le pilote commun (FHotPointSuiviChemin).
// Tous les réglages viennent d'une ligne de Data/PiloteIA.csv (POLICE, BANDIT), lue par Demarrer sur le fil du jeu, et des réglages de
// la conduite neuve de la voiture (sa copie du fil du jeu) : le calcul de chaque image ne lit aucune table.
//
// Les comportements (fiche T02p, tâche 7) :
//   - POURSUIVRE : loin de la cible (plus de distance_directe_m) ou cible cachée : le chemin des rues vers sa position prévue
//     (position + vitesse × prediction_cible_s), refait toutes les replanif_s ; proche et visible (rien ne la cache, et la ligne droite
//     jusqu'à elle reste sur les cases roulables de la grille : sinon la police coupe les coins par les trottoirs) : droit sur la position prévue,
//     décalée selon le rang (0 derrière, 1 à gauche, 2 à droite) ; sous distance_percuter_m : plein gaz vers sa portière arrière
//     (percuter) ; turbo au-delà de turbo_au_dela_m. Ajouté à la fiche : une cible arrêtée (sous 5 km/h, la règle de saisie) n'est plus
//     percutée : la police vient se poser contre sa portière arrière et s'y arrête (sinon elle la pousserait, reculerait, la repercuterait) ;
//     en approche (« droit sur »), la police ne va pas plus vite que la cible + l'écart à combler en prediction_cible_s (sinon elle
//     arrivait sur elle 100 km/h plus vite et l'envoyait dans le décor).
//   - DEMI-TOUR (droit sur un point derrière elle, ajouté à la fiche) : volant à fond du côté du point, à la vitesse qui tient ce
//     braquage (le pilote commun viserait un grand cercle) ; depuis l'arrêt, il commence par la marche arrière de dégager (un mur peut
//     être juste devant : la police posée nez au mur de Poursuite.Coincee). Encore lancée en arrière, le volant est inversé (les roues
//     braquées la tournent dans l'autre sens tant qu'elle recule).
//   - FUIR : le but est une case de chaussée au hasard qui rend le plus grand (distance au poursuivant le plus proche − 0,5 × distance
//     à soi), à fuite_distance_min_m au moins ; refait toutes les replanif_s (le but d'avant reste candidat) ou au but ; turbo quand un
//     poursuivant est à moins de turbo_au_dela_m. Les poursuivants : les polices IA et le joueur (le bandit fuit aussi celui qui le chasse).
//   - FREINAGE (les deux, ajouté à la fiche) : le pilote commun prévoit ses freinages avec marge_adherence × frein_g (en freinant et en
//     tournant à la fois, la voiture ne freine pas à frein_g : à frein_g, l'IA arrivait aux coins des rues trop vite et les coupait).
//   - DÉGAGER (les deux) : sous 3 km/h depuis coince_s avec du gaz : marche arrière, volant inversé (à fond), pendant recul_s, puis
//     repart ; pas sortie d'un rond de degage_m en bloque_teleport_s alors qu'elle veut rouler : demande à être reposée (le sous-système le
//     fait sur la case de chaussée libre la plus proche, seulement si aucun joueur ne la voit à moins de 60 m).
//
// Tout est en mètres dans le plan du monde (X, Y d'Unreal divisés par 100), sauf la vue (unités Unreal, comme le monde). Un objet par
// voiture IA ; fil du jeu, serveur (UHotPointPoursuiteEssai).

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Poursuite/HotPointRuesVille.h"
#include "Vehicles/Poursuite/HotPointSuiviChemin.h"
#include "Vehicles/Voiture/HotPointEntreesVoiture.h"
#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"

class AHotPointVoiture;

/** Ce que l'IA voit, donné par le sous-système à chaque image (monde, unités Unreal) */
struct FHotPointVueIA
{
	/** Police : la voiture (ou le joueur à pied) qu'elle poursuit [cm] et sa vitesse [cm/s] ; bandit : le poursuivant le plus proche */
	FVector CiblePos = FVector::ZeroVector;
	FVector CibleVitesse = FVector::ZeroVector;
	/** Police : rien ne cache la cible (rayon de vue libre entre les deux) */
	bool bCibleVisible = false;
	/** Bandit : ceux qui le poursuivent (les polices IA et le joueur) [cm] */
	TArray<FVector> PolicesPos;
	/** 08.15 : aller à CiblePos et s'y arrêter (à ArretM près), sans poursuivre ni percuter */
	bool bAller = false;
	float ArretM = 8.f;
	/** 08.15 : la vitesse à ne pas dépasser en ce moment [km/h] (obstacle devant, patrouille) ; la trajectoire décalée [m, à droite] */
	float VitesseMaxKmh = 500.f;
	float DecalageM = 0.f;
	/** 08.15 : pendant un demi-tour, la place devant la voiture sur son cercle [m] : trop courte, elle recule en braquant (en trois temps) */
	float DemiTourLibreM = 1000.f;
};

/** 08.15 : par où l'IA peut rouler, donné par l'appelant (police du jeu : les voies de la ville). Sans lui : la grille de l'ancienne L_Ville. */
struct FHotPointPlanPilote
{
	/** Le chemin d'Ici (nez vers Nez) à Vers [m] */
	TFunction<bool(const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)> Chemin;
	/** Rien ne gêne une voiture en ligne droite de A à B [m] */
	TFunction<bool(const FVector2D& A, const FVector2D& B)> LigneLibre;
	/** Un chemin commence dans le dos de la voiture : on tourne d'abord (vrai), ou on suit le chemin tel quel */
	bool bDemiTourAuDepart = true;
};

struct FHotPointPiloteIA
{
	enum class EComportement : uint8 { Poursuivre, Fuir };
	/** Ce que fait l'IA à cette image (journal, télémétrie, essais) */
	enum class EEtat : uint8 { Arret, Chemin, Direct, Percuter, Immobiliser, Fuite, Recul };

	/** Prend la ligne LignePilote de Data/PiloteIA.csv (fil du jeu) ; Rang : la place d'une police (0 derrière, 1 à gauche, 2 à droite) */
	void Demarrer(EComportement Comportement, FName LignePilote, int32 Rang);
	/** Les zones où ses chemins ne passent pas (le tremplin et le mur du tour d'essai, posés au lancement, absents de la grille des rues) */
	void DefinirZonesInterdites(TArray<FHotPointZoneInterdite> Zones) { Interdites = MoveTemp(Zones); }

	/** 08.15 : le plan des rues de l'appelant (à donner après Demarrer) */
	void DefinirPlan(FHotPointPlanPilote NouveauPlan) { Plan = MoveTemp(NouveauPlan); }
	/** Le chemin à refaire tout de suite (le but a changé) */
	void RefaireChemin() { ProchainPlan = PlanPossible = 0.f; }
	/** Le point du chemin en cours à cette distance devant la voiture [m] ; faux sans chemin */
	bool PointDevant(float DistanceM, FVector2D& Out) const { return bCheminValide && Suivi.PointDevant(DistanceM, Out); }

	/** Ce qui reste du chemin en cours [m] ; 0 sans chemin */
	float ResteDuCheminM() const { return bCheminValide ? FMath::Max(Suivi.LongueurM() - Suivi.AvancementM(), 0.f) : 0.f; }

	/** Les touches de cette image (fil du jeu, serveur) ; Maintenant : le temps de jeu [s] */
	FHotPointEntreesVoiture Decider(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, float Maintenant);

	/** Bloquée (pas sortie d'un rond de degage_m depuis bloque_teleport_s alors qu'elle veut rouler) : à reposer ailleurs (par l'appelant) */
	bool VeutEtreReposee() const { return bReposer; }
	/** L'appelant l'a reposée : le dégagement repart de zéro, le chemin sera refait */
	void Reposee(float Maintenant);
	/** Où elle va [m] : la position prévue de sa cible (police), son but (bandit) */
	FVector2D ButM() const { return But; }

	bool EstDemarre() const { return bDemarre; }
	EComportement GetComportement() const { return Comportement; }
	int32 GetRang() const { return Rang; }
	EEtat GetEtat() const { return Etat; }
	static const TCHAR* NomEtat(EEtat Etat);
	const FHotPointLignePiloteIA& GetLigne() const { return Ligne; }
	/** Combien de marches arrière (dégager), de demi-tours commencés en marche arrière, de chemins calculés, de chemins introuvables
	 *  depuis Demarrer */
	int32 GetReculs() const { return Reculs; }
	/** 08.15 : elle fait demi-tour en marche avant ; son côté (1 : vers la droite) */
	bool EnDemiTour(float& Cote) const { Cote = CoteDemiTour; return bDemiTour && Etat != EEtat::Recul; }
	int32 GetDemiToursRecules() const { return DemiToursRecules; }
	int32 GetPlans() const { return Plans; }
	int32 GetPlansRates() const { return PlansRates; }

private:
	FHotPointEntreesVoiture Aller(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant);
	/** Suivre le chemin calculé ; s'il commence dans le dos : le demi-tour d'abord */
	FHotPointEntreesVoiture SuivreChemin(const AHotPointVoiture& Moi, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float VitesseMaxKmh);
	bool LigneLibre(const FVector2D& A, const FVector2D& B, double ReserveM) const;
	FHotPointEntreesVoiture Poursuivre(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant);
	FHotPointEntreesVoiture Fuir(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant);
	/** 08.15 : la vitesse d'où elle freine encore à temps pour arriver contre sa cible à la vitesse de celle-ci (plus ce que son palier permet) [km/h] */
	float VitesseVers(const FVector2D& Cible, const FVector2D& VitesseCible, const FVector2D& Ici, const FHotPointLigneConduitePoursuite& Conduite) const;
	/** Le chemin des rues d'Ici à Destination, suivi par Suivi ; faux s'il n'y en a pas (refait au plus tôt dans replanif_s) */
	bool Planifier(const FVector2D& Ici, const FVector2D& Destination, float Maintenant);
	/** Le chemin est à refaire : son heure est passée, ou il finit à moins du regard du pilote (pas plus d'une fois par 0,25 s) */
	bool CheminARefaire(float Maintenant, float VitesseMS) const;
	/** Droit sur Vise [m] (puis dans la direction Suite au-delà), à VitesseMaxKmh au plus : le pilote commun sur un chemin de 3 points ;
	 *  Vise derrière la voiture : demi-tour (bDemiTour) */
	FHotPointEntreesVoiture ConduireVers(const AHotPointVoiture& Moi, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, const FVector2D& Vise, const FVector2D& Suite, float VitesseMaxKmh);
	/** Fuir : le but parmi des cases de chaussée au hasard (et celui d'avant) */
	void ChoisirBut(const FVector2D& Ici, const TArray<FVector2D>& Poursuivants);
	/** Le rond de dégagement : bVeutRouler (gaz, marche arrière) et pas sortie du rond depuis bloque_teleport_s → bReposer */
	void SuivreBlocage(const FVector2D& Ici, bool bVeutRouler, float Dt);

	FHotPointLignePiloteIA Ligne;
	EComportement Comportement = EComportement::Poursuivre;
	int32 Rang = 0;
	bool bDemarre = false;
	EEtat Etat = EEtat::Arret;

	/** Le chemin des rues (Chemin) et le pilote du « droit sur » (Direct, un chemin de 3 points refait à chaque image) */
	FHotPointSuiviChemin Suivi;
	FHotPointSuiviChemin Direct;
	bool bCheminValide = false;
	/** Le dernier ConduireVers était un demi-tour (Vise derrière la voiture) ; ce demi-tour a déjà commencé par sa marche arrière */
	bool bDemiTour = false;
	bool bDemiTourRecule = false;
	float CoteDemiTour = 1.f;
	bool bTourne = false;
	TArray<FHotPointZoneInterdite> Interdites;
	FHotPointPlanPilote Plan;
	/** Le nez de la voiture à cette image, dans le plan */
	FVector2D Nez = FVector2D(1.0, 0.0);
	/** La vitesse à ne pas dépasser à cette image [km/h] : celle de sa ligne, ou moins si l'appelant le dit */
	float Plafond = 500.f;
	/** Prochain calcul du chemin, et pas d'autre avant [s de jeu] */
	float ProchainPlan = 0.f;
	float PlanPossible = 0.f;
	FVector2D But = FVector2D::ZeroVector;
	bool bBut = false;
	/** Fuir : la graine des cases au hasard (une suite propre à chaque IA) */
	int32 Graine = 0;

	/** Le temps de l'appel précédent [s de jeu] */
	float Dernier = 0.f;
	bool bPremier = true;
	/** Dégager : sous 3 km/h avec du gaz depuis [s] ; marche arrière jusqu'à [s de jeu], son volant */
	float TempsCoince = 0.f;
	float FinRecul = -1.f;
	float VolantRecul = 0.f;
	/** Le rond de dégagement : son centre [m], depuis quand elle n'en sort pas [s] */
	FVector2D PointLibre = FVector2D::ZeroVector;
	bool bPointLibre = false;
	float TempsBloque = 0.f;
	bool bReposer = false;

	int32 Reculs = 0;
	int32 DemiToursRecules = 0;
	int32 Plans = 0;
	int32 PlansRates = 0;
};
