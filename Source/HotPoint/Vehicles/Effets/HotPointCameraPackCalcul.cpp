// Les caméras du pack, calcul pur : voir HotPointCameraPackCalcul.h

#include "Vehicles/Effets/HotPointCameraPackCalcul.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"

namespace HotPointCameraPackPrive
{
	/** Plus petite durée prise comme une vraie durée [s] ; au-dessous, le changement est immédiat (borne, pas un réglage) */
	constexpr float DureeMin = 1.e-4f;

	/** Bornes du champ de vision [degrés] (bornes, pas des réglages) */
	constexpr float ChampMinDeg = 5.f;
	constexpr float ChampMaxDeg = 170.f;

	/** km/h par cm/s, et cm/s² par m/s² (unités) */
	constexpr float KmhParCmS = 0.036f;
	constexpr float CmParM = 100.f;

	/**
	 * Une téléportation (R, une place que le mouvement ne permet pas) : un saut de place de plus de max(300 cm, 2 × vitesse × durée de
	 * l'image), comme les effets (UHotPointEffetsVoiture) et le banc réseau de T02p (les corrections du réseau chez un invité restent en
	 * dessous) ; ou un tour de plus de max(30°, 2 × vitesse de rotation × durée de l'image) (une voiture qui tourne sur elle-même à 720°/s
	 * fait 24° par image à 30 i/s). Bornes de détection, pas des réglages.
	 */
	constexpr double TeleportationMinCm = 300.0;
	constexpr double TeleportationMinDeg = 30.0;
	constexpr double TeleportationFacteur = 2.0;

	/** FMath::PerlinNoise1D se répète tous les 256 : le temps du bruit est ramené dans cette période (garde la précision des réels) */
	constexpr double PeriodePerlin = 256.0;

	/**
	 * Décalages du bruit de Perlin, un par axe (place X, Y, Z ; orientation tangage, lacet, roulis ; ralenti tangage, lacet, roulis) :
	 * pour que les axes ne bougent pas ensemble ; ni entiers (le bruit y vaut 0) ni réglages
	 */
	constexpr float Phases[9] = { 0.37f, 41.73f, 83.19f, 125.61f, 167.29f, 209.83f, 17.47f, 59.11f, 101.53f };

	/** Une clé d'une courbe dans le temps */
	struct FCle
	{
		float Temps;
		float Valeur;
	};

	/** Valeur d'une courbe à clés à l'instant T : en S entre deux clés (Hermite à tangentes nulles), constante avant la première et après la dernière */
	template <int32 N>
	float Courbe(float T, const FCle (&Cles)[N])
	{
		if (T <= Cles[0].Temps)
		{
			return Cles[0].Valeur;
		}
		for (int32 Indice = 1; Indice < N; ++Indice)
		{
			if (T < Cles[Indice].Temps)
			{
				const FCle& Avant = Cles[Indice - 1];
				const FCle& Apres = Cles[Indice];
				return FMath::Lerp(Avant.Valeur, Apres.Valeur, FMath::SmoothStep(Avant.Temps, Apres.Temps, T));
			}
		}
		return Cles[N - 1].Valeur;
	}

	/** Part du chemin faite en Dt vers une cible suivie à Taux [par s] : exponentielle (la même à toutes les cadences) ; Taux nul : immédiat */
	float PartSuivie(float Taux, float Dt)
	{
		if (Taux <= 0.f)
		{
			return 1.f;
		}
		return Dt > 0.f ? 1.f - FMath::Exp(-Taux * Dt) : 0.f;
	}

	/** Au-dessous de ce produit taux × durée, (1 - exp(-x)) / x est pris par son développement 1 - x / 2 (borne de calcul, pas un réglage) */
	constexpr float PetitProduit = 1.e-3f;

	/**
	 * Suivi exact d'une cible qui se déplace à vitesse constante pendant l'image (solution de dÉcart/dt = -Taux × Écart - vitesse de la
	 * cible) : Écart après = Écart avant × GardeOut - Chemin de la cible × RetardOut, avec GardeOut = exp(-Taux × Dt) et
	 * RetardOut = (1 - exp(-Taux × Dt)) / (Taux × Dt). À vitesse constante v, l'écart tenu vaut v / Taux à toutes les cadences d'image
	 * (point [2.1] : suivre la cible d'un coup puis la rattraper donnait v / Taux - v × Dt / 2). Taux nul : immédiat (aucun écart) ;
	 * durée nulle : la cible saute, ce qui est affiché ne bouge pas.
	 */
	void SuiviExact(float Taux, float Dt, float& GardeOut, float& RetardOut)
	{
		if (Taux <= 0.f)
		{
			GardeOut = 0.f;
			RetardOut = 0.f;
			return;
		}
		if (!(Dt > 0.f))
		{
			GardeOut = 1.f;
			RetardOut = 1.f;
			return;
		}
		const float Produit = Taux * Dt;
		GardeOut = FMath::Exp(-Produit);
		RetardOut = Produit > PetitProduit ? (1.f - GardeOut) / Produit : 1.f - 0.5f * Produit;
	}

	/** Le vecteur de rotation d'une orientation (axe × angle en radians), par le plus court chemin (angle de 0 à π) */
	FVector VecteurRotation(const FQuat& Rotation)
	{
		return Rotation.GetNormalized().GetShortestArcWith(FQuat::Identity).ToRotationVector();
	}

	/** Le bruit de Perlin (-1 à 1) d'un axe à cet instant, à cette fréquence */
	float Perlin(double Temps, float FrequenceHz, float Phase)
	{
		return FMath::PerlinNoise1D(static_cast<float>(FMath::Fmod(Temps * static_cast<double>(FrequenceHz) + static_cast<double>(Phase), PeriodePerlin)));
	}

	/** Longueur du bras à l'arrêt [cm], hauteur de la caméra au bout du bras [cm] et son inclinaison [degrés], pour une vue du bras */
	void Bras(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C, float& LongueurOut, float& HauteurOut, float& InclinaisonOut)
	{
		switch (Vue)
		{
		case EHotPointVueCamera::PoursuiteFixe:
			LongueurOut = C.bras_fixe_cm;
			HauteurOut = C.bras_fixe_hauteur_cm;
			InclinaisonOut = C.bras_fixe_inclinaison_deg;
			return;
		case EHotPointVueCamera::Eloignee:
			LongueurOut = C.bras_eloigne_cm;
			HauteurOut = C.bras_eloigne_hauteur_cm;
			InclinaisonOut = C.bras_eloigne_inclinaison_deg;
			return;
		case EHotPointVueCamera::GoPro:
			LongueurOut = C.bras_gopro_cm;
			HauteurOut = C.bras_gopro_hauteur_cm;
			InclinaisonOut = C.bras_gopro_inclinaison_deg;
			return;
		default:
			// la vue poursuite : ni hauteur ni inclinaison au bout du bras dans le pack
			LongueurOut = C.bras_poursuite_cm;
			HauteurOut = 0.f;
			InclinaisonOut = 0.f;
			return;
		}
	}

	/**
	 * La secousse de place de la vue, à la force 1 : amplitude [cm] et fréquence [par s]. Pare-chocs, bas de caisse, capot : les leurs, qui
	 * REMPLACENT celles de base (le pack : « à l'activation, les multiplicateurs de position sont remplacés par ceux de la vue ») ; les
	 * autres vues : celles de base (secousse_position_cm, secousse_position_frequence_hz)
	 */
	void SecoussePlace(EHotPointVueCamera Vue, const FHotPointLigneEffets& E, float& AmplitudeCmOut, float& FrequenceHzOut)
	{
		switch (Vue)
		{
		case EHotPointVueCamera::PareChocs:
			AmplitudeCmOut = E.secousse_pare_chocs_amplitude;
			FrequenceHzOut = E.secousse_pare_chocs_frequence;
			return;
		case EHotPointVueCamera::BasDeCaisse:
			AmplitudeCmOut = E.secousse_bas_caisse_amplitude;
			FrequenceHzOut = E.secousse_bas_caisse_frequence;
			return;
		case EHotPointVueCamera::Capot:
			AmplitudeCmOut = E.secousse_capot_amplitude;
			FrequenceHzOut = E.secousse_capot_frequence;
			return;
		default:
			AmplitudeCmOut = E.secousse_position_cm;
			FrequenceHzOut = E.secousse_position_frequence_hz;
			return;
		}
	}
}

EHotPointVueCamera HotPointCameraPackCalcul::VueSuivante(EHotPointVueCamera Vue)
{
	const int32 Suivante = (static_cast<int32>(Vue) + 1) % NombreVues;
	return static_cast<EHotPointVueCamera>(Suivante);
}

const TCHAR* HotPointCameraPackCalcul::NomVue(EHotPointVueCamera Vue)
{
	switch (Vue)
	{
	case EHotPointVueCamera::VingtSurVingt: return TEXT("20/20");
	case EHotPointVueCamera::Poursuite: return TEXT("poursuite");
	case EHotPointVueCamera::PoursuiteFixe: return TEXT("poursuite fixe");
	case EHotPointVueCamera::Eloignee: return TEXT("éloignée");
	case EHotPointVueCamera::GoPro: return TEXT("GoPro");
	case EHotPointVueCamera::BasDeCaisse: return TEXT("bas de caisse");
	case EHotPointVueCamera::PareChocs: return TEXT("pare-chocs");
	case EHotPointVueCamera::Capot: return TEXT("capot");
	case EHotPointVueCamera::Toit: return TEXT("toit");
	case EHotPointVueCamera::TableauDeBord: return TEXT("tableau de bord");
	case EHotPointVueCamera::Yeux: return TEXT("yeux du conducteur");
	default: return TEXT("?");
	}
}

bool HotPointCameraPackCalcul::EstVueDuBras(EHotPointVueCamera Vue)
{
	return Vue == EHotPointVueCamera::Poursuite || Vue == EHotPointVueCamera::PoursuiteFixe || Vue == EHotPointVueCamera::Eloignee || Vue == EHotPointVueCamera::GoPro;
}

FVector HotPointCameraPackCalcul::PlaceAuReposLocale(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C)
{
	using namespace HotPointCameraPackPrive;
	if (EstVueDuBras(Vue))
	{
		// le bras part du pivot vers l'arrière, incliné de bras_tangage_deg ; la caméra montée de sa hauteur le long du haut du bras
		float Longueur, Hauteur, Inclinaison;
		Bras(Vue, C, Longueur, Hauteur, Inclinaison);
		const FQuat Incline(FRotator(C.bras_tangage_deg, 0.f, 0.f));
		return FVector(C.bras_x_cm, 0.f, C.bras_z_cm) - Incline.GetForwardVector() * Longueur + Incline.GetUpVector() * Hauteur;
	}
	const FVector Capot(C.capot_x_cm, 0.f, C.capot_z_cm);
	const FVector Yeux(C.yeux_x_cm, C.yeux_y_cm, C.yeux_z_cm);
	switch (Vue)
	{
	case EHotPointVueCamera::Capot: return Capot;
	case EHotPointVueCamera::Toit: return Capot + FVector(C.toit_x_cm, 0.f, C.toit_z_cm);
	case EHotPointVueCamera::PareChocs: return Capot + FVector(C.pare_chocs_x_cm, C.pare_chocs_y_cm, C.pare_chocs_z_cm);
	case EHotPointVueCamera::BasDeCaisse: return Capot + FVector(C.bas_caisse_x_cm, C.bas_caisse_y_cm, C.bas_caisse_z_cm);
	case EHotPointVueCamera::Yeux: return Yeux;
	case EHotPointVueCamera::TableauDeBord: return Yeux + FVector(C.yeux_tableau_avance_cm, 0.f, C.yeux_tableau_hauteur_cm);
	default: return FVector::ZeroVector;
	}
}

FRotator HotPointCameraPackCalcul::RotationAuReposLocale(EHotPointVueCamera Vue, const FHotPointLigneCameraVoiture& C)
{
	using namespace HotPointCameraPackPrive;
	if (EstVueDuBras(Vue))
	{
		float Longueur, Hauteur, Inclinaison;
		Bras(Vue, C, Longueur, Hauteur, Inclinaison);
		return FRotator(C.bras_tangage_deg + Inclinaison, 0.f, 0.f);
	}
	switch (Vue)
	{
	case EHotPointVueCamera::Yeux:
	case EHotPointVueCamera::TableauDeBord:
		return FRotator(C.yeux_tangage_deg, 0.f, 0.f);
	case EHotPointVueCamera::Capot:
	case EHotPointVueCamera::Toit:
	case EHotPointVueCamera::PareChocs:
	case EHotPointVueCamera::BasDeCaisse:
		return FRotator(C.capot_tangage_deg, 0.f, 0.f);
	default:
		return FRotator::ZeroRotator;
	}
}

float HotPointCameraPackCalcul::ChampDeg(EHotPointVueCamera Vue, const FHotPointLigneEffets& E)
{
	return Vue == EHotPointVueCamera::GoPro ? E.champ_gopro_deg : E.champ_deg;
}

float HotPointCameraPackCalcul::AllongementBrasCm(float Kmh, const FHotPointLigneEffets& E)
{
	if (E.bras_allonge_kmh <= 0.f)
	{
		return E.bras_allonge_cm;
	}
	// courbe en S d'Hermite de (0, 0) à (bras_allonge_kmh, bras_allonge_cm), pentes du pack aux deux bouts [cm par km/h]
	const float Part = FMath::Clamp(FMath::Abs(Kmh) / E.bras_allonge_kmh, 0.f, 1.f);
	return FMath::CubicInterp(0.f, E.bras_allonge_tangente_debut * E.bras_allonge_kmh, E.bras_allonge_cm, E.bras_allonge_tangente_fin * E.bras_allonge_kmh, Part);
}

float HotPointCameraPackCalcul::ForceSecousse(EHotPointVueCamera Vue, float Kmh, float NiveauTurbo, float FacteurAtterrissage, const FHotPointLigneEffets& E)
{
	if (Vue == EHotPointVueCamera::VingtSurVingt || Vue == EHotPointVueCamera::PoursuiteFixe)
	{
		return 0.f;
	}
	const float Vitesse = FMath::Abs(Kmh);
	const float Courbe = E.secousse_pleine_kmh > 0.f ? FMath::SmoothStep(0.f, E.secousse_pleine_kmh, Vitesse) : 1.f;
	const float FacteurVue = Vue == EHotPointVueCamera::Toit ? E.secousse_toit_facteur : 1.f;
	const float Turbo = FMath::Lerp(1.f, E.turbo_secousse_facteur, FMath::Clamp(NiveauTurbo, 0.f, 1.f));
	return FMath::Max(E.secousse_pleine_force * Courbe * FacteurVue * Turbo * FacteurAtterrissage, 0.f);
}

float HotPointCameraPackCalcul::ForceRalenti(EHotPointVueCamera Vue, float Kmh, const FHotPointLigneEffets& E)
{
	if (Vue != EHotPointVueCamera::Poursuite && Vue != EHotPointVueCamera::Eloignee)
	{
		return 0.f;
	}
	if (E.secousse_ralenti_kmh <= 0.f)
	{
		return 0.f;
	}
	return 1.f - FMath::SmoothStep(0.f, E.secousse_ralenti_kmh, FMath::Abs(Kmh));
}

FRotator HotPointCameraPackCalcul::InclinaisonDeg(EHotPointVueCamera Vue, const FVector& AccelerationLocaleMS2, const FHotPointLigneEffets& E)
{
	const float Avant = static_cast<float>(AccelerationLocaleMS2.X);
	const float Cote = static_cast<float>(AccelerationLocaleMS2.Y);
	switch (Vue)
	{
	case EHotPointVueCamera::Yeux:
	case EHotPointVueCamera::Toit:
	case EHotPointVueCamera::PareChocs:
	case EHotPointVueCamera::BasDeCaisse:
	{
		// en accélérant la caméra se lève, en freinant elle plonge ; en virage (accélération vers la droite) elle penche vers la gauche,
		// l'extérieur (roulis positif : côté droit vers le bas)
		const float MaxTangage = FMath::Max(E.support_tangage_max_deg, 0.f);
		const float MaxRoulis = FMath::Max(E.support_roulis_max_deg, 0.f);
		return FRotator(FMath::Clamp(Avant * E.support_tangage_deg_par_m_s2, -MaxTangage, MaxTangage), 0.f,
			-FMath::Clamp(Cote * E.support_roulis_deg_par_m_s2, -MaxRoulis, MaxRoulis));
	}
	case EHotPointVueCamera::GoPro:
	{
		const float MaxRoulis = FMath::Max(E.gopro_roulis_max_deg, 0.f);
		return FRotator(0.f, 0.f, -FMath::Clamp(Cote * E.gopro_roulis_deg_par_m_s2, -MaxRoulis, MaxRoulis));
	}
	default:
		return FRotator::ZeroRotator;
	}
}

FHotPointEffetSaut HotPointCameraPackCalcul::EffetSaut(float EffetEnLAir, float ForceAtterrissage, float TempsDepuisAtterrissage, const FHotPointLigneEffets& E)
{
	using namespace HotPointCameraPackPrive;
	FHotPointEffetSaut Effet;
	if (EffetEnLAir > 0.f)
	{
		// en l'air : vers les valeurs du saut, selon la force de l'effet
		const float F = FMath::Min(EffetEnLAir, 1.f);
		Effet.FacteurChamp = 1.f + F * (E.saut_champ_facteur - 1.f);
		Effet.FacteurBras = 1.f + F * (E.saut_bras_facteur - 1.f);
		Effet.HauteurCm = F * E.saut_hauteur_cm;
		Effet.TangageDeg = F * E.saut_tangage_deg;
		return Effet;
	}
	if (ForceAtterrissage <= 0.f)
	{
		return Effet;
	}

	// après l'atterrissage : de la valeur en l'air au coup, puis retour, selon la force du saut au moment de toucher le sol
	const float F = FMath::Min(ForceAtterrissage, 1.f);
	const float U = FMath::Max(TempsDepuisAtterrissage, 0.f);
	const FCle Champ[] = { { 0.f, E.saut_champ_facteur }, { E.atterrissage_coup_s, E.atterrissage_champ_facteur }, { E.atterrissage_retour_s, 1.f } };
	const FCle Longueur[] = { { 0.f, E.saut_bras_facteur }, { E.atterrissage_coup_s, E.atterrissage_bras_facteur }, { E.atterrissage_retour_s, 1.f } };
	const FCle Hauteur[] = {
		{ 0.f, E.saut_hauteur_cm }, { E.atterrissage_coup_s, E.atterrissage_hauteur_cm }, { E.atterrissage_hauteur_tenue_s, E.atterrissage_hauteur_cm },
		{ E.atterrissage_rebond_s, E.atterrissage_rebond_cm }, { E.atterrissage_hauteur_retour_s, 0.f }
	};
	const FCle Tangage[] = { { 0.f, E.saut_tangage_deg }, { E.atterrissage_coup_s, 0.f } };
	Effet.FacteurChamp = 1.f + F * (Courbe(U, Champ) - 1.f);
	Effet.FacteurBras = 1.f + F * (Courbe(U, Longueur) - 1.f);
	Effet.HauteurCm = F * Courbe(U, Hauteur);
	Effet.TangageDeg = F * Courbe(U, Tangage);
	const float Retombee = E.atterrissage_retour_s > 0.f ? 1.f - FMath::SmoothStep(0.f, E.atterrissage_retour_s, U) : 0.f;
	Effet.FacteurSecousse = 1.f + F * (E.atterrissage_secousse_facteur - 1.f) * Retombee;
	return Effet;
}

void HotPointCameraPackCalcul::AvancerSaut(FHotPointCameraPackLisse& Lisse, bool bEnLAir, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointCameraPackPrive;
	const float Pas = Dt > 0.f ? Dt : 0.f;
	Lisse.TempsDepuisAtterrissage += Pas;
	if (bEnLAir)
	{
		Lisse.TempsEnLAir += Pas;
		const float Cible = FMath::SmoothStep(E.saut_debut_s, E.saut_plein_s, Lisse.TempsEnLAir);
		const float Montee = E.saut_montee_s > DureeMin ? Pas / E.saut_montee_s : 1.f;
		Lisse.EffetEnLAir = FMath::Clamp(FMath::Min(Cible, Lisse.EffetEnLAir + Montee), 0.f, 1.f);
		return;
	}
	// au sol : un vrai saut (effet non nul) laisse un atterrissage à jouer ; un petit saut ne coupe pas celui en cours
	if (Lisse.EffetEnLAir > 0.f)
	{
		Lisse.ForceAtterrissage = Lisse.EffetEnLAir;
		Lisse.TempsDepuisAtterrissage = 0.f;
	}
	Lisse.EffetEnLAir = 0.f;
	Lisse.TempsEnLAir = 0.f;
}

bool HotPointCameraPackCalcul::EstTeleportee(const FTransform& RepereAvant, const FTransform& Repere, float VitesseCmS, float RotationDegS, float Dt)
{
	using namespace HotPointCameraPackPrive;
	const double Pas = Dt > 0.f ? static_cast<double>(Dt) : 0.0;
	const double PlacePermise = FMath::Max(TeleportationMinCm, TeleportationFacteur * FMath::Abs(static_cast<double>(VitesseCmS)) * Pas);
	if (FVector::Dist(RepereAvant.GetLocation(), Repere.GetLocation()) > PlacePermise)
	{
		return true;
	}
	const double TourPermisDeg = FMath::Max(TeleportationMinDeg, TeleportationFacteur * FMath::Abs(static_cast<double>(RotationDegS)) * Pas);
	const double TourDeg = FMath::RadiansToDegrees(RepereAvant.GetRotation().GetNormalized().AngularDistance(Repere.GetRotation().GetNormalized()));
	return TourDeg > TourPermisDeg;
}

bool HotPointCameraPackCalcul::CalculerVue(EHotPointVueCamera Vue, const FHotPointEtatVoitureCamera& Voiture, const FHotPointLigneCameraVoiture& C, const FHotPointLigneEffets& E,
	float Dt, FHotPointCameraPackLisse& Lisse, FHotPointVueCalculee& Sortie)
{
	using namespace HotPointCameraPackPrive;
	if (Vue == EHotPointVueCamera::VingtSurVingt)
	{
		// la 20/20 n'est pas calculée ici ; la prochaine vue du pack repartira de zéro (aucune secousse ni retard qui traîne)
		Lisse.Reinitialiser();
		return false;
	}
	const float Pas = Dt > 0.f ? Dt : 0.f;
	const bool bPremiere = !Lisse.bInitialise;
	const bool bNouvelleVue = bPremiere || Lisse.Vue != Vue;

	// ---- l'état de la voiture : vitesse, accélération lissée, saut, turbo ----
	const FQuat RotationVoiture = Voiture.Repere.GetRotation();
	const float Kmh = static_cast<float>(FVector::DotProduct(Voiture.VitesseMonde, RotationVoiture.GetForwardVector())) * KmhParCmS;
	if (bPremiere)
	{
		Lisse.VitessePrecedente = Voiture.VitesseMonde;
		Lisse.AccelerationLissee = FVector::ZeroVector;
		Lisse.Temps = 0.0;
	}
	else if (Pas > 0.f)
	{
		// la différence des vitesses dans le monde, ramenée dans le repère de la voiture (un virage à vitesse constante donne bien une
		// accélération vers l'intérieur) ; lissée, car le pas de la physique et l'image ne tombent pas ensemble
		const FVector AccelerationMonde = (Voiture.VitesseMonde - Lisse.VitessePrecedente) / (Pas * CmParM);
		const FVector AccelerationLocale = RotationVoiture.UnrotateVector(AccelerationMonde);
		const float Taux = E.support_lissage_s > DureeMin ? 1.f / E.support_lissage_s : 0.f;
		Lisse.AccelerationLissee += (AccelerationLocale - Lisse.AccelerationLissee) * PartSuivie(Taux, Pas);
		Lisse.VitessePrecedente = Voiture.VitesseMonde;
		Lisse.Temps += Pas;
	}
	Lisse.TempsDansLaVue = bNouvelleVue ? 0.f : Lisse.TempsDansLaVue + Pas;
	AvancerSaut(Lisse, Voiture.bEnLAir, Pas, E);
	Lisse.NiveauTurbo = HotPointEffetsCalcul::AvancerNiveauTurbo(Lisse.NiveauTurbo, Voiture.bTurbo, Pas, E);

	// ---- la place, l'orientation et le champ sans secousse ----
	FVector Lieu;
	FQuat RotationCamera;
	float Champ;
	FVector Origine;
	float FacteurSecousseSaut = 1.f;
	if (EstVueDuBras(Vue))
	{
		const bool bFixe = Vue == EHotPointVueCamera::PoursuiteFixe;
		const FHotPointEffetSaut Saut = bFixe ? FHotPointEffetSaut() : EffetSaut(Lisse.EffetEnLAir, Lisse.ForceAtterrissage, Lisse.TempsDepuisAtterrissage, E);
		float Longueur, Hauteur, Inclinaison;
		Bras(Vue, C, Longueur, Hauteur, Inclinaison);
		if (Vue == EHotPointVueCamera::Poursuite)
		{
			Longueur += AllongementBrasCm(Kmh, E);
		}
		Longueur *= Saut.FacteurBras;
		Hauteur += Saut.HauteurCm;

		// le bras suit le cap et le tangage de la voiture, pas son roulis (horizon droit)
		const FVector PivotVrai = Voiture.Repere.TransformPositionNoScale(FVector(C.bras_x_cm, 0.f, C.bras_z_cm));
		FRotator BrasVise = (RotationVoiture * FQuat(FRotator(C.bras_tangage_deg, 0.f, 0.f))).Rotator();
		BrasVise.Roll = 0.f;
		const FQuat RotationBrasVisee(BrasVise);
		if (bNouvelleVue || bFixe)
		{
			Lisse.PivotAffiche = PivotVrai;
			Lisse.RotationBras = RotationBrasVisee;
		}
		else
		{
			// retard du bras : le pivot suit celui de la voiture à bras_retard_par_s, jamais plus loin que bras_retard_max_cm ; le bras
			// tourne vers son orientation à bras_retard_rotation_par_s. Suivi exact d'une voiture qui avance et tourne à vitesse constante
			// pendant l'image (SuiviExact) : le même retard à 30, 60 ou 144 images par seconde
			float Garde = 0.f, Retard = 0.f;
			SuiviExact(E.bras_retard_par_s, Pas, Garde, Retard);
			FVector Ecart = (Lisse.PivotAffiche - Lisse.PivotVraiAvant) * Garde - (PivotVrai - Lisse.PivotVraiAvant) * Retard;
			Ecart = Ecart.GetClampedToMaxSize(FMath::Max(E.bras_retard_max_cm, 0.f));
			Lisse.PivotAffiche = PivotVrai + Ecart;
			// l'orientation, en vecteurs de rotation dans le monde : son écart à la visée d'avant, et le tour fait par la visée pendant l'image
			// (exact quand la voiture tourne autour d'un même axe, le cas d'un virage)
			SuiviExact(E.bras_retard_rotation_par_s, Pas, Garde, Retard);
			const FQuat ViseeAvantInverse = Lisse.RotationBrasViseeAvant.Inverse();
			const FVector EcartRotation = VecteurRotation(Lisse.RotationBras * ViseeAvantInverse);
			const FVector TourVisee = VecteurRotation(RotationBrasVisee * ViseeAvantInverse);
			Lisse.RotationBras = (FQuat::MakeFromRotationVector(EcartRotation * Garde - TourVisee * Retard) * RotationBrasVisee).GetNormalized();
		}
		Lisse.PivotVraiAvant = PivotVrai;
		Lisse.RotationBrasViseeAvant = RotationBrasVisee;
		Lieu = Lisse.PivotAffiche - Lisse.RotationBras.GetForwardVector() * Longueur + Lisse.RotationBras.GetUpVector() * Hauteur;
		const float Roulis = static_cast<float>(InclinaisonDeg(Vue, Lisse.AccelerationLissee, E).Roll);
		RotationCamera = Lisse.RotationBras * FQuat(FRotator(Inclinaison + Saut.TangageDeg, 0.f, Roulis));
		Champ = ChampDeg(Vue, E) * Saut.FacteurChamp;
		Origine = Lisse.PivotAffiche;
		FacteurSecousseSaut = Saut.FacteurSecousse;
	}
	else
	{
		// vues embarquées : fixées à la voiture ; certaines penchent avec l'accélération
		const FVector Local = PlaceAuReposLocale(Vue, C);
		const FRotator Repos = RotationAuReposLocale(Vue, C);
		const FRotator Penche = InclinaisonDeg(Vue, Lisse.AccelerationLissee, E);
		Lieu = Voiture.Repere.TransformPositionNoScale(Local);
		RotationCamera = RotationVoiture * FQuat(FRotator(Repos.Pitch + Penche.Pitch, Repos.Yaw, Repos.Roll + Penche.Roll));
		Champ = ChampDeg(Vue, E);
		Origine = Voiture.Repere.TransformPositionNoScale(FVector(0.f, 0.f, Local.Z));
	}

	// ---- les secousses (jamais en poursuite fixe), en fondu sur secousse_fondu_s à l'entrée dans la vue ----
	const float Fondu = E.secousse_fondu_s > DureeMin ? FMath::Clamp(Lisse.TempsDansLaVue / E.secousse_fondu_s, 0.f, 1.f) : 1.f;
	const float Force = ForceSecousse(Vue, Kmh, Lisse.NiveauTurbo, FacteurSecousseSaut, E) * Fondu;
	const float Ralenti = ForceRalenti(Vue, Kmh, E) * Fondu;
	float AmplitudeVueCm, FrequencePlace;
	SecoussePlace(Vue, E, AmplitudeVueCm, FrequencePlace);
	const double T = Lisse.Temps;
	const float AmplitudePlace = AmplitudeVueCm * Force;
	const FVector Decalage(AmplitudePlace * Perlin(T, FrequencePlace, Phases[0]), AmplitudePlace * Perlin(T, FrequencePlace, Phases[1]),
		AmplitudePlace * Perlin(T, FrequencePlace, Phases[2]));
	const float AmplitudeRotation = E.secousse_rotation_deg * Force;
	const float AmplitudeRalenti = E.secousse_ralenti_rotation_deg * Ralenti;
	const float FR = E.secousse_rotation_frequence_hz;
	const float FL = E.secousse_ralenti_frequence_hz;
	const FRotator Tremblement(
		AmplitudeRotation * Perlin(T, FR, Phases[3]) + AmplitudeRalenti * Perlin(T, FL, Phases[6]),
		AmplitudeRotation * Perlin(T, FR, Phases[4]) + AmplitudeRalenti * Perlin(T, FL, Phases[7]),
		AmplitudeRotation * Perlin(T, FR, Phases[5]) + AmplitudeRalenti * Perlin(T, FL, Phases[8]));

	Sortie.Lieu = Lieu + RotationCamera.RotateVector(Decalage);
	Sortie.Rotation = RotationCamera.Rotator() + Tremblement;
	Sortie.ChampDeg = FMath::Clamp(Champ, ChampMinDeg, ChampMaxDeg);
	Sortie.OrigineSonde = Origine;
	Sortie.OeilPoissonDensite = Vue == EHotPointVueCamera::GoPro ? E.gopro_oeil_poisson_densite : 0.f;
	Sortie.OeilPoissonRayon = Vue == EHotPointVueCamera::GoPro ? E.gopro_oeil_poisson_rayon : 0.f;
	// la vue a sauté (première image, autre vue, état remis à zéro) : une coupure de caméra pour le rendu
	Sortie.bCoupure = bNouvelleVue;
	Lisse.Vue = Vue;
	Lisse.bInitialise = true;
	return true;
}
