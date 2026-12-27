// La décision d'une voiture IA d'essai : voir HotPointPiloteIA.h
//
// Les seuls chiffres écrits ici sont ceux de la FORME des comportements : ceux que donne la fiche T02p (tâche 7 : 3 km/h pour une
// voiture coincée, 0,5 × la distance à soi pour le but d'un bandit, 60 m pour la vue du joueur côté sous-système), la règle de saisie de
// GAME_DESIGN.md §10 (5 km/h), la place de la portière sur la voiture (géométrie), le nombre de cases tirées au hasard (un coût de
// calcul), des bornes et des conversions d'unités ; tous les réglages sont dans Data/PiloteIA.csv (la ligne de ce pilote : aussi la
// place des rangs, l'arrêt contre une cible arrêtée, le rond de « bloquée », le but atteint) et Data/ConduitePoursuite.csv (la copie de
// la voiture).

#include "Vehicles/Poursuite/HotPointPiloteIA.h"

#include "HotPoint.h"
#include "Vehicles/Poursuite/HotPointRuesVille.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointPiloteIAForme
{
	// ---- unités ----

	constexpr float G = 9.81f;
	constexpr float KmhParMS = 3.6f;
	constexpr double CmParM = 100.0;

	// ---- forme des comportements ----

	/** Coincée : sous 3 km/h avec du gaz (fiche T02p, tâche 7) [km/h] */
	constexpr float CoinceKmh = 3.f;
	/** Une cible plus lente que 5 km/h est arrêtée (la règle de saisie de GAME_DESIGN.md §10) : la police se pose contre elle [km/h] */
	constexpr float CibleArreteeKmh = 5.f;
	/** La portière arrière : à un quart de la demi-longueur derrière le centre de la cible, sur son flanc (la place de la portière sur
	 *  la voiture : de la géométrie, pas un réglage) */
	constexpr double PortiereDemiLongueur = 0.25;
	/** Percuter : la position de la portière prévue à (distance / vitesse) au plus prediction_cible_s, la vitesse comptée au moins 5 m/s */
	constexpr float VitessePrevisionMinMS = 5.f;
	/** La direction de la cible : celle de sa vitesse au-dessus de 1 m/s, sinon celle qui va de soi à elle */
	constexpr double CibleRoulanteMS = 1.0;
	/** Fuir : 32 cases de chaussée tirées au hasard à chaque choix du but (un coût de calcul borné, pas un réglage : le but d'avant reste
	 *  candidat) ; poids de la distance à soi (fiche : 0,5) */
	constexpr int32 CandidatsFuite = 32;
	constexpr double PoidsDistanceSoi = 0.5;
	/** Le chemin n'est pas refait plus d'une fois par 0,25 s (chaque calcul de chemin prend de la mémoire et une milliseconde) [s] */
	constexpr float ReplanMinS = 0.25f;
	/** Les graines des cases au hasard : une suite par IA (rang × 1000) */
	constexpr int32 GraineParRang = 1000;
	/** Un appel de Decider compte au plus 0,1 s (une image très longue ne fait pas croire à une voiture coincée) [s] */
	constexpr float PasMaxS = 0.1f;
	/** Demi-tour : le point visé derrière la voiture à plus de 1 m (plus près : le pilote commun garde le volant droit) ; le frein au-delà
	 *  de la vitesse du demi-tour + 5 km/h (l'hystérésis des pédales du pilote commun, fiche T02p tâche 6) [m, km/h] */
	constexpr double DemiTourMinM = 1.0;
	/** 08.15 : le demi-tour au départ d'un chemin : commencé quand le chemin est dans le dos, fini quand elle regarde presque dedans (cosinus), à
	 *  cette vitesse [km/h] */
	constexpr double DemiTourCommence = -0.2;
	constexpr double DemiTourFini = 0.75;
	constexpr float DemiTourKmh = 18.f;
	/** 08.15 : contre une cible arrêtée : moins de cet écart entre les deux caisses [m] (la saisie en demande 6 au plus) */
	constexpr double ContreElleM = 1.0;
	constexpr float HystereseKmh = 5.f;
	/** « Droit sur » la cible : sa ligne droite vérifiée sur la grille des rues tous les 2 m (la taille d'une case), jusqu'à une longueur de
	 *  voiture d'elle [m] */
	constexpr double PasLigneM = 2.0;
}

namespace HotPointPiloteIAInterne
{
	using namespace HotPointPiloteIAForme;

	FVector2D EnMetres(const FVector& PointCm)
	{
		return FVector2D(PointCm.X / CmParM, PointCm.Y / CmParM);
	}

	/** Le regard du pilote commun : clamp(v × anticipation_s, anticipation_min_m, anticipation_max_m) [m] */
	float Regard(const FHotPointLignePiloteIA& L, float VitesseMS)
	{
		return FMath::Clamp(FMath::Max(VitesseMS, 0.f) * L.anticipation_s, L.anticipation_min_m, FMath::Max(L.anticipation_min_m, L.anticipation_max_m));
	}

	/**
	 * La ligne droite de A vers B [m] reste sur les cases roulables de la grille des rues : un point tous les 2 m, de 2 m après A jusqu'à
	 * ReserveM avant B (la voiture en A et la cible en B peuvent frôler le bord, plus près que le dégagement de la grille)
	 */
	bool LigneRoulable(const FVector2D& A, const FVector2D& B, double ReserveM)
	{
		const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
		const double Longueur = FVector2D::Distance(A, B) - ReserveM;
		const FVector2D Dir = (B - A).GetSafeNormal();
		for (double S = PasLigneM; S < Longueur; S += PasLigneM)
		{
			if (!Ville.EstRoulable(A + Dir * S))
			{
				return false;
			}
		}
		return true;
	}
}

void FHotPointPiloteIA::Demarrer(EComportement NouveauComportement, FName LignePilote, int32 NouveauRang)
{
	using namespace HotPointPiloteIAForme;
	// la ligne du pilote (fil du jeu) ; si elle manque (la table l'a écrit au journal), les valeurs par défaut (celles de POLICE)
	FHotPointLignePiloteIA Lue;
	HotPointTablePiloteIA::Trouver(LignePilote, Lue);
	*this = FHotPointPiloteIA();
	// les pédales des deux pilotes au gaz (DefinirChemin garde leur état : le « droit sur », refait à chaque image, garde son hystérésis)
	Suivi.Reinitialiser();
	Direct.Reinitialiser();
	Ligne = Lue;
	Comportement = NouveauComportement;
	Rang = NouveauRang;
	Graine = NouveauRang * GraineParRang;
	bDemarre = true;
}

const TCHAR* FHotPointPiloteIA::NomEtat(EEtat Etat)
{
	switch (Etat)
	{
	case EEtat::Chemin: return TEXT("chemin");
	case EEtat::Direct: return TEXT("direct");
	case EEtat::Percuter: return TEXT("percuter");
	case EEtat::Immobiliser: return TEXT("immobiliser");
	case EEtat::Fuite: return TEXT("fuite");
	case EEtat::Recul: return TEXT("recul");
	default: return TEXT("arret");
	}
}

void FHotPointPiloteIA::Reposee(float Maintenant)
{
	TempsCoince = 0.f;
	FinRecul = -1.f;
	bPointLibre = false;
	TempsBloque = 0.f;
	bReposer = false;
	bCheminValide = false;
	ProchainPlan = Maintenant;
	PlanPossible = Maintenant;
	// reposée ailleurs, arrêtée : elle repart au gaz
	Suivi.Reinitialiser();
	Direct.Reinitialiser();
}

bool FHotPointPiloteIA::Planifier(const FVector2D& Ici, const FVector2D& Destination, float Maintenant)
{
	using namespace HotPointPiloteIAForme;
	TArray<FVector2D> Points;
	bCheminValide = Plan.Chemin ? Plan.Chemin(Ici, Nez, Destination, Points) : FHotPointRuesVille::Ville().Chemin(Ici, Destination, Points, Interdites);
	ProchainPlan = Maintenant + Ligne.replanif_s;
	PlanPossible = Maintenant + ReplanMinS;
	if (bCheminValide)
	{
		Suivi.DefinirChemin(MoveTemp(Points), false);
		// un nouveau chemin des rues (toutes les replanif_s) repart des pédales au gaz, comme avant la relecture : les garder d'un chemin
		// à l'autre fait arriver la police plus tard dans Poursuite.Rattrape (frôlée à 5,2 m, aucun choc en 60 s, mesuré le 01/11) ;
		// l'hystérésis tient tout au long d'un chemin, et dans le « droit sur » (Direct, refait à chaque image)
		Suivi.Reinitialiser();
		++Plans;
	}
	else if (Plan.Chemin)
	{
		++PlansRates;
	}
	else
	{
		++PlansRates;
		FVector2D Accroche;
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : pas de chemin des rues de (%.0f ; %.0f) à (%.0f ; %.0f) m (départ %s, arrivée %s) ; droit vers le but, nouvel essai dans %.1f s"),
			Ici.X, Ici.Y, Destination.X, Destination.Y, FHotPointRuesVille::Ville().Accrocher(Ici, Accroche) ? TEXT("accroché") : TEXT("hors des rues"),
			FHotPointRuesVille::Ville().Accrocher(Destination, Accroche) ? TEXT("accrochée") : TEXT("hors des rues"), Ligne.replanif_s);
	}
	return bCheminValide;
}

bool FHotPointPiloteIA::CheminARefaire(float Maintenant, float VitesseMS) const
{
	using namespace HotPointPiloteIAInterne;
	if (Maintenant < PlanPossible)
	{
		return false;
	}
	if (Maintenant >= ProchainPlan)
	{
		return true;
	}
	// un chemin ouvert qui finit sous le regard : le point visé s'y arrêterait, la voiture tournerait autour
	return bCheminValide && Suivi.LongueurM() - Suivi.AvancementM() < Regard(Ligne, VitesseMS);
}

bool FHotPointPiloteIA::LigneLibre(const FVector2D& A, const FVector2D& B, double ReserveM) const
{
	return Plan.LigneLibre ? Plan.LigneLibre(A, B) : HotPointPiloteIAInterne::LigneRoulable(A, B, ReserveM);
}

FHotPointEntreesVoiture FHotPointPiloteIA::SuivreChemin(const AHotPointVoiture& Moi, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float VitesseMaxKmh)
{
	using namespace HotPointPiloteIAForme;
	FHotPointEntreesVoiture Touches = Suivi.Conduire(Moi, Ligne, Conduite, VitesseMaxKmh);
	// 08.15 : le chemin part dans le dos (police du jeu : ses voies ont un sens) : se retourner d'abord vers son point un peu plus loin
	// (volant à fond, au pas de course : plus vite, la voiture élargit et finit dans les voitures garées d'en face), jusqu'à regarder presque
	// dans le sens du chemin ; le côté ne change pas en route
	FVector2D Devant;
	if (!Plan.Chemin || !Plan.bDemiTourAuDepart || !Suivi.PointDevant(Ligne.anticipation_min_m, Devant))
	{
		bTourne = false;
		return Touches;
	}
	const double Face = FVector2D::DotProduct((Devant - Ici).GetSafeNormal(), Nez);
	if (!bTourne && Face < DemiTourCommence)
	{
		bTourne = true;
		CoteDemiTour = FVector2D::CrossProduct(Nez, Devant - Ici) >= 0.0 ? 1.f : -1.f;
	}
	else if (bTourne && Face > DemiTourFini)
	{
		bTourne = false;
		Suivi.Reinitialiser();
	}
	bDemiTour = bTourne;
	if (bTourne)
	{
		const float Kmh = Moi.GetVitesseKmh();
		// (encore lancée : elle freine d'abord, droit ; braquée à 100 km/h, elle partait dans un immeuble)
		Touches.Volant = CoteDemiTour * FMath::GetMappedRangeValueClamped(FVector2f(DemiTourKmh + HystereseKmh, 45.f), FVector2f(1.f, 0.f), Kmh);
		Touches.Gaz = Kmh < DemiTourKmh ? 1.f : 0.f;
		Touches.Frein = Kmh > DemiTourKmh + HystereseKmh ? 1.f : 0.f;
		Touches.bNitro = false;
	}
	return Touches;
}

FHotPointEntreesVoiture FHotPointPiloteIA::Aller(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant)
{
	using namespace HotPointPiloteIAForme;
	using namespace HotPointPiloteIAInterne;
	FHotPointEntreesVoiture Touches;
	But = EnMetres(Vue.CiblePos);
	const double Distance = FVector2D::Distance(Ici, But);
	const float Kmh = Moi.GetVitesseSolKmh();
	if (CheminARefaire(Maintenant, FMath::Max(Moi.GetVitesseAvantCmS() / static_cast<float>(CmParM), 0.f)))
	{
		Planifier(Ici, But, Maintenant);
	}
	// arrivée : à ArretM du but, ou au bout du chemin quand le but est hors des rues
	const float Reste = bCheminValide ? Suivi.LongueurM() - Suivi.AvancementM() : 0.f;
	if (Distance <= Vue.ArretM || !bCheminValide || Reste < Conduite.demi_longueur_cm / static_cast<float>(CmParM))
	{
		Etat = EEtat::Arret;
		Touches.Frein = Kmh > CoinceKmh ? 1.f : 0.f;
		Touches.bFreinMain = Kmh <= CoinceKmh;
		return Touches;
	}
	Etat = EEtat::Chemin;
	const float Freinage = FMath::Max(Conduite.frein_g * G * Ligne.freinage_arret_part, UE_KINDA_SMALL_NUMBER);
	const float Avant = FMath::Max(FMath::Min(static_cast<float>(Distance) - Vue.ArretM, Reste), 0.5f);
	return SuivreChemin(Moi, Conduite, Ici, FMath::Min(Plafond, FMath::Sqrt(2.f * Freinage * Avant) * KmhParMS));
}

FHotPointEntreesVoiture FHotPointPiloteIA::ConduireVers(const AHotPointVoiture& Moi, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, const FVector2D& Vise,
	const FVector2D& Suite, float VitesseMaxKmh)
{
	// un chemin de 3 points : la voiture, le point visé, puis au-delà dans la direction Suite (le point visé du pilote commun ne s'arrête
	// pas sur lui : la voiture passe dessus sans tourner autour)
	using namespace HotPointPiloteIAForme;
	TArray<FVector2D> Points = { Ici, Vise, Vise + Suite * FMath::Max(Ligne.anticipation_max_m, Ligne.anticipation_min_m) };
	Direct.DefinirChemin(MoveTemp(Points), false);
	FHotPointEntreesVoiture Touches = Direct.Conduire(Moi, Ligne, Conduite, VitesseMaxKmh);

	// ---- demi-tour : le point visé derrière la voiture ; volant à fond de son côté, à la vitesse qui tient ce braquage ----
	const FVector2D Avant = FVector2D(Moi.GetActorForwardVector().X, Moi.GetActorForwardVector().Y).GetSafeNormal();
	const FVector2D Droite(-Avant.Y, Avant.X);
	const FVector2D Vers = Vise - Ici;
	bDemiTour = FVector2D::DotProduct(Vers, Avant) < 0.0 && Vers.Size() > DemiTourMinM;
	if (bDemiTour)
	{
		// le plus petit cercle de la voiture : l'empattement sur la tangente du braquage à basse vitesse ; sa vitesse : la part
		// marge_adherence de l'adhérence latérale sur ce cercle
		const double Empattement = 2.0 * Conduite.demi_empattement_cm / CmParM;
		const double Rayon = Empattement / FMath::Max(FMath::Tan(FMath::DegreesToRadians(Conduite.braquage_lent_deg)), UE_KINDA_SMALL_NUMBER);
		const float VitesseDemiTour = FMath::Sqrt(FMath::Max(Ligne.marge_adherence, 0.f) * HotPointPoursuiteCalcul::AdherenceLateraleG(0.f, Conduite) * G * static_cast<float>(Rayon)) * KmhParMS;
		const float Kmh = Moi.GetVitesseKmh();
		CoteDemiTour = Touches.Volant = FVector2D::DotProduct(Vers, Droite) >= 0.0 ? 1.f : -1.f;
		Touches.Gaz = Kmh < VitesseDemiTour ? 1.f : 0.f;
		// trop vite pour ce cercle : le frein (jamais presque à l'arrêt : tenu là, il passerait la marche arrière)
		Touches.Frein = Kmh > VitesseDemiTour + HystereseKmh ? 1.f : 0.f;
	}
	return Touches;
}

void FHotPointPiloteIA::ChoisirBut(const FVector2D& Ici, const TArray<FVector2D>& Poursuivants)
{
	using namespace HotPointPiloteIAForme;
	const FHotPointRuesVille& Ville = FHotPointRuesVille::Ville();
	// la note d'un but : distance au poursuivant le plus proche − 0,5 × distance à soi ; à fuite_distance_min_m de soi au moins
	auto Noter = [&](const FVector2D& Candidat, double& OutNote)
	{
		const double Soi = FVector2D::Distance(Candidat, Ici);
		if (Soi < Ligne.fuite_distance_min_m)
		{
			return false;
		}
		double Police = Poursuivants.Num() > 0 ? TNumericLimits<double>::Max() : 0.0;
		for (const FVector2D& P : Poursuivants)
		{
			Police = FMath::Min(Police, FVector2D::Distance(Candidat, P));
		}
		OutNote = Police - PoidsDistanceSoi * Soi;
		return true;
	};
	bool bTrouve = false;
	double Meilleure = -TNumericLimits<double>::Max();
	FVector2D Choisi = But;
	double Note = 0.0;
	// le but d'avant reste candidat (il n'est quitté que pour un meilleur : pas de demi-tour à chaque choix)
	if (bBut && Noter(But, Note))
	{
		bTrouve = true;
		Meilleure = Note;
	}
	for (int32 Tirage = 0; Tirage < CandidatsFuite; ++Tirage)
	{
		const FVector2D Candidat = Ville.CaseAuHasard(Graine++);
		if (Noter(Candidat, Note) && Note > Meilleure)
		{
			bTrouve = true;
			Meilleure = Note;
			Choisi = Candidat;
		}
	}
	if (bTrouve)
	{
		But = Choisi;
		bBut = true;
	}
}

void FHotPointPiloteIA::SuivreBlocage(const FVector2D& Ici, bool bVeutRouler, float Dt)
{
	using namespace HotPointPiloteIAForme;
	// arrêtée exprès (pas de gaz : immobiliser, attendre) : rien de bloqué ; sortie du rond : le rond repart d'ici
	if (!bVeutRouler || !bPointLibre || FVector2D::Distance(Ici, PointLibre) > Ligne.degage_m)
	{
		PointLibre = Ici;
		bPointLibre = true;
		TempsBloque = 0.f;
		bReposer = false;
		return;
	}
	TempsBloque += Dt;
	bReposer = TempsBloque > Ligne.bloque_teleport_s;
}

FHotPointEntreesVoiture FHotPointPiloteIA::Decider(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, float Maintenant)
{
	using namespace HotPointPiloteIAForme;
	using namespace HotPointPiloteIAInterne;
	FHotPointEntreesVoiture Touches;
	if (!bDemarre)
	{
		Etat = EEtat::Arret;
		return Touches;
	}
	const float Dt = bPremier ? 0.f : FMath::Clamp(Maintenant - Dernier, 0.f, PasMaxS);
	bPremier = false;
	Dernier = Maintenant;
	// les réglages de la conduite de la voiture (sa copie du fil du jeu), son freinage compté avec la marge du pilote (marge_adherence,
	// comme ses virages) : en freinant et en tournant à la fois, la voiture ne freine pas à frein_g (mesuré : 0,95 g pour 1,2 g), et le
	// pilote commun, qui prévoit son freinage à frein_g, arrivait aux coins des rues trop vite (74 km/h pour 31) et les coupait
	FHotPointLigneConduitePoursuite Conduite = Moi.GetConduitePoursuite().GetReglages();
	Conduite.frein_g *= FMath::Clamp(Ligne.marge_adherence, 0.f, 1.f);
	const FVector2D Ici = EnMetres(Moi.GetActorLocation());
	Nez = FVector2D(Moi.GetActorForwardVector().X, Moi.GetActorForwardVector().Y).GetSafeNormal();
	Plafond = FMath::Min(Ligne.vitesse_max_kmh, FMath::Max(Vue.VitesseMaxKmh, 0.f));
	Suivi.DefinirDecalage(Vue.DecalageM);
	Direct.DefinirDecalage(Vue.DecalageM);

	// ---- dégager : la marche arrière, volant inversé, jusqu'à la fin de recul_s (le frein tenu presque à l'arrêt la passe) ----
	if (Maintenant < FinRecul)
	{
		Etat = EEtat::Recul;
		Touches.Frein = 1.f;
		Touches.Volant = VolantRecul;
		SuivreBlocage(Ici, true, Dt);
		return Touches;
	}

	bDemiTour = false;
	Touches = Vue.bAller ? Aller(Moi, Vue, Conduite, Ici, Maintenant) : Comportement == EComportement::Poursuivre ? Poursuivre(Moi, Vue, Conduite, Ici, Maintenant) : Fuir(Moi, Vue, Conduite, Ici, Maintenant);
	// Simuler le relâchement après épuisement, même si la cible reste loin.
	// Attendre une réserve utile avant une nouvelle poussée, sans écourter celle en cours.
	if (Touches.bNitro && !Moi.GetTableau().bTurbo && Moi.GetTurbo01() < 0.30f)
	{
		Touches.bNitro = false;
	}
	// encore lancée en arrière (après une marche arrière, un choc) : les roues braquées la tournent dans l'autre sens (la rotation suit
	// le signe de la vitesse) ; le volant inversé la tourne du côté voulu jusqu'à ce qu'elle reparte en avant
	if (Moi.GetVitesseKmh() < -CoinceKmh)
	{
		Touches.Volant = -Touches.Volant;
	}

	// ---- demi-tour depuis l'arrêt : d'abord la marche arrière, volant inversé, pendant recul_s (un mur peut être juste devant : une
	//      fois par demi-tour), puis le demi-tour en avant ----
	if (!bDemiTour)
	{
		bDemiTourRecule = false;
	}
	// 08.15 : ou quelque chose devant sur son cercle (voitures garées d'en face) : elle freine à temps, puis recule en braquant
	else if (const float Kmh = Moi.GetVitesseKmh(); Vue.DemiTourLibreM < 1.f + FMath::Square(FMath::Max(Kmh, 0.f) / KmhParMS) / (2.f * Conduite.frein_g * G) && Kmh > CoinceKmh)
	{
		Touches.Gaz = 0.f;
		Touches.Frein = 1.f;
	}
	else if ((bTourne ? Vue.DemiTourLibreM < 1.f : !bDemiTourRecule) && Moi.GetVitesseSolKmh() < CoinceKmh)
	{
		bDemiTourRecule = true;
		FinRecul = Maintenant + Ligne.recul_s;
		VolantRecul = -Touches.Volant;
		++DemiToursRecules;
		Etat = EEtat::Recul;
		Touches = FHotPointEntreesVoiture();
		Touches.Frein = 1.f;
		Touches.Volant = VolantRecul;
		SuivreBlocage(Ici, true, Dt);
		return Touches;
	}

	// ---- coincée : sous 3 km/h depuis coince_s alors qu'elle met du gaz : marche arrière, le volant à fond de l'autre côté ----
	const bool bGaz = Touches.Gaz > 0.f;
	TempsCoince = bGaz && Moi.GetVitesseSolKmh() < CoinceKmh ? TempsCoince + Dt : 0.f;
	if (TempsCoince >= Ligne.coince_s)
	{
		TempsCoince = 0.f;
		FinRecul = Maintenant + Ligne.recul_s;
		VolantRecul = Touches.Volant > 0.f ? -1.f : 1.f;
		++Reculs;
		// repartie, elle refait son chemin d'où elle sera
		bCheminValide = false;
		ProchainPlan = FinRecul;
		PlanPossible = FinRecul;
		UE_LOG(LogHotPoint, Display, TEXT("T02p poursuite : %s coincée (sous %.0f km/h depuis %.1f s avec du gaz) : marche arrière %.1f s, volant %+.0f"), *Moi.GetName(), CoinceKmh,
			Ligne.coince_s, Ligne.recul_s, VolantRecul);
		Etat = EEtat::Recul;
		Touches = FHotPointEntreesVoiture();
		Touches.Frein = 1.f;
		Touches.Volant = VolantRecul;
	}
	// (08.15 : elle freine et repart sans cesse quand elle est prise entre deux murs : tant qu'elle a où aller, elle veut rouler)
	SuivreBlocage(Ici, bGaz || Etat == EEtat::Recul || (Plan.Chemin && Etat != EEtat::Arret && Etat != EEtat::Immobiliser), Dt);
	return Touches;
}

float FHotPointPiloteIA::VitesseVers(const FVector2D& Cible, const FVector2D& VitesseCible, const FVector2D& Ici, const FHotPointLigneConduitePoursuite& Conduite) const
{
	using namespace HotPointPiloteIAForme;
	const double Garde = 2.0 * Conduite.demi_longueur_cm / CmParM + ContreElleM;
	const double Fuyante = FMath::Max(0.0, FVector2D::DotProduct(VitesseCible, (Cible - Ici).GetSafeNormal()));
	const double Freinage = Conduite.frein_g * G * FMath::Max(Ligne.freinage_arret_part, 0.1f);
	return static_cast<float>(FMath::Sqrt(FMath::Square(Fuyante) + 2.0 * Freinage * FMath::Max(FVector2D::Distance(Ici, Cible) - Garde, 0.0)) * KmhParMS)
		+ (VitesseCible.Size() * KmhParMS < CibleArreteeKmh ? 0.f : FMath::Max(Ligne.percuter_ecart_kmh, 0.f));
}

FHotPointEntreesVoiture FHotPointPiloteIA::Poursuivre(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant)
{
	using namespace HotPointPiloteIAForme;
	using namespace HotPointPiloteIAInterne;
	FHotPointEntreesVoiture Touches;
	const FVector2D Cible = EnMetres(Vue.CiblePos);
	const FVector2D VitesseCible = EnMetres(Vue.CibleVitesse);
	const float VitesseMS = FMath::Max(Moi.GetVitesseAvantCmS() / static_cast<float>(CmParM), 0.f);
	const double Distance = FVector2D::Distance(Ici, Cible);
	const FVector2D Prevue = Cible + VitesseCible * Ligne.prediction_cible_s;
	// la direction de la cible (sa vitesse ; arrêtée : de soi vers elle) et sa droite (Unreal : X avant, Y droite)
	FVector2D DirCible = VitesseCible.Size() > CibleRoulanteMS ? VitesseCible.GetSafeNormal() : (Cible - Ici).GetSafeNormal();
	if (DirCible.IsNearlyZero())
	{
		DirCible = FVector2D(1.0, 0.0);
	}
	const FVector2D DroiteCible(-DirCible.Y, DirCible.X);
	const double DemiLongueurM = Conduite.demi_longueur_cm / CmParM;
	const double DemiLargeurM = Conduite.demi_largeur_cm / CmParM;
	// « visible » pour aller droit sur elle : rien ne la cache (la vue du sous-système) et la ligne droite reste sur la chaussée (sinon
	// la police coupe les coins par les trottoirs, où un poteau l'arrête)
	const bool bDroit = Vue.bCibleVisible && Distance <= Ligne.distance_directe_m && LigneLibre(Ici, Cible, 2.0 * DemiLongueurM);
	// 08.15 : une police qui ne percute pas suit sa cible à distance_percuter_m tant qu'elle roule
	const bool bPercute = Ligne.percuter_ecart_kmh > 0.f || VitesseCible.Size() * KmhParMS < CibleArreteeKmh;

	if (!bDroit)
	{
		// ---- loin ou cachée : le chemin des rues vers la position prévue, refait toutes les replanif_s ----
		if ((Etat != EEtat::Chemin && Maintenant >= PlanPossible) || CheminARefaire(Maintenant, VitesseMS))
		{
			Planifier(Ici, Prevue, Maintenant);
		}
		Etat = EEtat::Chemin;
		But = Prevue;
		// pas de chemin (cible hors des rues) : droit sur elle
		// 08.15 : en vue et plus lente : elle arrive sur elle en freinant, au lieu de la percuter lancée
		float VitesseChemin = Plafond;
		if (Plan.Chemin && Vue.bCibleVisible)
		{
			VitesseChemin = FMath::Min(VitesseChemin, VitesseVers(Cible, VitesseCible, Ici, Conduite));
		}
		// 27/12 : le chemin s'arrête avant elle (une voiture ne passe pas plus loin) : elle s'arrête au bout, au lieu de tourner autour
		if (Plan.Chemin && bCheminValide)
		{
			FVector2D Bout;
			if (Suivi.PointDevant(ResteDuCheminM(), Bout) && FMath::Min(FVector2D::Distance(Bout, Cible), FVector2D::Distance(Bout, Prevue)) > 12.0 + 1.2 * VitesseCible.Size())
			{
				const float Reste = ResteDuCheminM();
				if (Reste < static_cast<float>(DemiLongueurM) + 1.f)
				{
					Etat = EEtat::Arret;
					Touches.Frein = Moi.GetVitesseSolKmh() > CoinceKmh ? 1.f : 0.f;
					Touches.bFreinMain = Moi.GetVitesseSolKmh() <= CoinceKmh;
					return Touches;
				}
				VitesseChemin = FMath::Min(VitesseChemin, FMath::Max(10.f, FMath::Sqrt(2.f * Conduite.frein_g * G * FMath::Max(Ligne.freinage_arret_part, 0.1f) * Reste) * KmhParMS));
			}
		}
		Touches = bCheminValide ? SuivreChemin(Moi, Conduite, Ici, VitesseChemin)
			: ConduireVers(Moi, Conduite, Ici, Prevue, DirCible, VitesseChemin);
	}
	else if (Distance > Ligne.distance_percuter_m || !bPercute)
	{
		// ---- proche et visible : droit sur la position prévue, décalée selon le rang (0 derrière, 1 à gauche, 2 à droite) ; pas plus
		//      vite que la cible (sa vitesse qui s'éloigne de la police) + l'écart jusqu'à distance_percuter_m comblé en prediction_cible_s ----
		Etat = EEtat::Direct;
		const double Decalage = Ligne.decalage_rang_largeurs * 2.0 * DemiLargeurM;
		const FVector2D Vise = Prevue + (Rang == 1 ? -DroiteCible : (Rang == 2 ? DroiteCible : FVector2D::ZeroVector)) * Decalage;
		But = Vise;
		float VitesseApproche = Plafond;
		if (Ligne.prediction_cible_s > 0.f)
		{
			const double Fuyante = FMath::Max(0.0, FVector2D::DotProduct(VitesseCible, (Cible - Ici).GetSafeNormal()));
			// (08.15 : une cible arrêtée se rejoint jusqu'au bout)
			const double Garde = Plan.Chemin && VitesseCible.Size() * KmhParMS < CibleArreteeKmh ? 2.0 * DemiLongueurM : static_cast<double>(Ligne.distance_percuter_m);
			VitesseApproche = FMath::Min(VitesseApproche, static_cast<float>(FMath::Max(0.0, Fuyante + (Distance - Garde) / Ligne.prediction_cible_s) * KmhParMS));
		}
		if (Plan.Chemin && VitesseCible.Size() * KmhParMS < Moi.GetVitesseSolKmh())
		{
			VitesseApproche = FMath::Min(VitesseApproche, VitesseVers(Cible, VitesseCible, Ici, Conduite));
		}
		Touches = ConduireVers(Moi, Conduite, Ici, Vise, DirCible, VitesseApproche);
	}
	else
	{
		// ---- tout près : la portière arrière, du côté du rang (rang 0 : du côté où elle est) ----
		const double CoteIci = FVector2D::DotProduct(Ici - Cible, DroiteCible);
		const double Cote = Rang == 1 ? -1.0 : (Rang == 2 ? 1.0 : (CoteIci >= 0.0 ? 1.0 : -1.0));
		const FVector2D Portiere = Cible - DirCible * (PortiereDemiLongueur * DemiLongueurM) + DroiteCible * (Cote * DemiLargeurM);
		if (VitesseCible.Size() * KmhParMS < CibleArreteeKmh)
		{
			// la cible est arrêtée : se poser contre sa portière et s'y arrêter (la saisie), sans la pousser
			Etat = EEtat::Immobiliser;
			But = Portiere;
			const double Reste = FVector2D::Distance(Portiere, Ici) - DemiLongueurM;
			// (08.15 : déjà contre elle, par l'arrière ou le flanc : elle y reste, au lieu de pousser puis de reculer pour chercher la portière)
			if (Reste < Ligne.arret_pedales_m || (Plan.Chemin && Distance < 2.0 * DemiLongueurM + ContreElleM))
			{
				// les pédales lâchées : le frein de maintien la tient (le frein, tenu à l'arrêt, passerait la marche arrière)
				Touches.Frein = Moi.GetVitesseSolKmh() > CoinceKmh ? 1.f : 0.f;
			}
			else
			{
				// la vitesse d'où elle s'arrête à arret_contre_m avec la part freinage_arret_part de son freinage (POLICE : la moitié ; de la
				// marge : les pédales sont tout ou rien)
				const float Freinage = FMath::Max(Conduite.frein_g * G * Ligne.freinage_arret_part, UE_KINDA_SMALL_NUMBER);
				const float Arret = FMath::Sqrt(2.f * Freinage * static_cast<float>(FMath::Max(Reste - static_cast<double>(Ligne.arret_contre_m), 0.0))) * KmhParMS;
				Touches = ConduireVers(Moi, Conduite, Ici, Portiere, DirCible, FMath::Min(Arret, Plafond));
			}
		}
		else
		{
			// percuter : vers la portière, là où elle sera quand la police l'atteindra (prediction_cible_s au plus) ; plein gaz, ou pas plus
			// vite que la cible + percuter_ecart_kmh (08.15 : le palier rend la police plus dure, pas plus rapide)
			Etat = EEtat::Percuter;
			const float Avance = FMath::Min(Ligne.prediction_cible_s, static_cast<float>(Distance) / FMath::Max(VitesseMS, VitessePrevisionMinMS));
			const FVector2D Vise = Portiere + VitesseCible * Avance;
			But = Vise;
			Touches = ConduireVers(Moi, Conduite, Ici, Vise, DirCible, Plafond);
			// (la portière derrière elle : d'abord le demi-tour)
			const double FuyanteKmh = FMath::Max(0.0, FVector2D::DotProduct(VitesseCible, (Cible - Ici).GetSafeNormal())) * KmhParMS;
			if (!bDemiTour && Moi.GetVitesseKmh() > FMath::Min(FuyanteKmh + Ligne.percuter_ecart_kmh, static_cast<double>(Plafond)))
			{
				Touches.Gaz = 0.f;
			}
			else if (!bDemiTour)
			{
				Touches.Gaz = 1.f;
				Touches.Frein = 0.f;
			}
		}
	}
	// le turbo loin de la cible, avec du gaz
	Touches.bNitro = Touches.Gaz > 0.f && Distance > Ligne.turbo_au_dela_m && Plafond >= Ligne.vitesse_max_kmh;
	return Touches;
}

FHotPointEntreesVoiture FHotPointPiloteIA::Fuir(const AHotPointVoiture& Moi, const FHotPointVueIA& Vue, const FHotPointLigneConduitePoursuite& Conduite, const FVector2D& Ici, float Maintenant)
{
	using namespace HotPointPiloteIAForme;
	using namespace HotPointPiloteIAInterne;
	FHotPointEntreesVoiture Touches;
	Etat = EEtat::Fuite;
	TArray<FVector2D> Poursuivants;
	double Proche = TNumericLimits<double>::Max();
	for (const FVector& Police : Vue.PolicesPos)
	{
		Poursuivants.Add(EnMetres(Police));
		Proche = FMath::Min(Proche, FVector2D::Distance(Poursuivants.Last(), Ici));
	}
	const float VitesseMS = FMath::Max(Moi.GetVitesseAvantCmS() / static_cast<float>(CmParM), 0.f);
	// le but : refait toutes les replanif_s, ou au but (le chemin aussi, d'où elle est)
	const bool bAuBut = bBut && FVector2D::Distance(Ici, But) < Ligne.but_atteint_m;
	if (!bBut || bAuBut || CheminARefaire(Maintenant, VitesseMS))
	{
		ChoisirBut(Ici, Poursuivants);
		if (bBut)
		{
			Planifier(Ici, But, Maintenant);
		}
	}
	if (bCheminValide)
	{
		Touches = Suivi.Conduire(Moi, Ligne, Conduite, Ligne.vitesse_max_kmh);
	}
	else if (bBut)
	{
		// pas de chemin d'ici (hors des rues) : droit vers le but (coincée, elle reculera ; bloquée, elle sera reposée)
		const FVector2D Vers = (But - Ici).GetSafeNormal();
		Touches = ConduireVers(Moi, Conduite, Ici, But, Vers.IsNearlyZero() ? FVector2D(1.0, 0.0) : Vers, Ligne.vitesse_max_kmh);
	}
	// le turbo quand un poursuivant est tout près, avec du gaz
	Touches.bNitro = Touches.Gaz > 0.f && Proche < Ligne.turbo_au_dela_m;
	return Touches;
}
