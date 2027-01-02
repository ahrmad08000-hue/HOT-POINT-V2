// La conduite de poursuite : voir HotPointConduitePoursuite.h
//
// Le pas suit l'algorithme de la fiche T02p (Tâche 2, « Le pas »). Les seuls chiffres écrits ici sont ceux de la FORME du calcul
// (bornes, seuils, rampes, conversions d'unités), la plupart donnés tels quels par la fiche ; tous les chiffres de réglage sont dans
// Data/ConduitePoursuite.csv (FHotPointLigneConduitePoursuite). Aucun UObject, aucune table : ce fichier se lit seul.

#include "Vehicles/Voiture/HotPointConduitePoursuite.h"

namespace HotPointPoursuiteForme
{
	// ---- unités ----

	constexpr float G = 9.81f;
	constexpr float KmhParMS = 3.6f;
	constexpr float CmParM = 100.f;
	/** Force [N] vers les unités de Chaos [kg·cm/s²] ; couple [N·m] vers [kg·cm²/s²] ; inertie [kg·cm²] vers [kg·m²] */
	constexpr double ForceVersUnreal = 100.0;
	constexpr double CoupleVersUnreal = 10000.0;
	constexpr double InertieVersSI = 1.0e-4;

	// ---- forme du calcul ----

	/** Basse et grande vitesse, celles des colonnes adherence_lat_g_50 et adherence_lat_g_200 : aussi pour le volant et le braquage [km/h] */
	constexpr float VitesseBasseKmh = 50.f;
	constexpr float VitesseHauteKmh = 200.f;

	/** Une roue ne porte que sur un sol assez à plat sous la voiture (normale · haut de la voiture ≥ 0,6) */
	constexpr float NormaleMin = 0.6f;
	/** Butée progressive : au-delà de 90 % du débattement, 4 fois la raideur en plus */
	constexpr float ButeeDebut = 0.9f;
	constexpr float ButeeRaideur = 4.f;

	/** Gaz lissé : monte à 10 par seconde, descend à 20 par seconde */
	constexpr float GazMonteeParS = 10.f;
	constexpr float GazDescenteParS = 20.f;
	/** Une touche est tenue au-delà de 0,1 */
	constexpr float SeuilTouche = 0.1f;

	/** Prise des pneus (charge des ressorts rapportée au poids), plafonnée à 1,2 */
	constexpr float PriseMax = 1.2f;
	/** Frein à main tiré : son effet est entier en 0,05 s */
	constexpr float FreinMainSerrageS = 0.05f;
	/** Frein à main, au-delà de glisse_max_deg : la rotation qui augmente encore la glisse s'éteint sur 10° */
	constexpr float GlisseExtinctionDeg = 10.f;
	/** Part de l'adhérence en long toujours gardée, même quand l'accroche latérale prend tout */
	constexpr float PartLongMin = 0.35f;

	/** Marche arrière : frein tenu sous 1 m/s */
	constexpr float MarcheArriereVitesseMS = 1.f;
	/** Arrêtée sans touche (ni gaz ni frein) sous 0,5 m/s : frein de maintien */
	constexpr float MaintienVitesseMS = 0.5f;

	/** La glisse se mesure au-dessus de 2 m/s ; les pneus crissent au-delà de 4° de glisse */
	constexpr float GlisseVitesseMinMS = 2.f;
	constexpr float CrissementGlisseDeg = 4.f;

	/** Sur le toit : haut de la voiture · haut du monde < -0,2, et moins de 3 m/s */
	constexpr float ToitHautMax = -0.2f;
	constexpr float ToitVitesseMaxMS = 3.f;

	/** Son : au départ, gaz à fond, l'embrayage patine à la moitié de la plage de régime (premier rapport et marche arrière) */
	constexpr float PatinageEmbrayage = 0.5f;
}

namespace HotPointPoursuiteInterne
{
	using namespace HotPointPoursuiteForme;

	/** 0 à basse vitesse (50 km/h et moins), 1 à grande vitesse (200 km/h et plus), en ligne droite entre les deux */
	float PartVitesse(float VitesseKmh)
	{
		return FMath::Clamp((FMath::Abs(VitesseKmh) - VitesseBasseKmh) / (VitesseHauteKmh - VitesseBasseKmh), 0.f, 1.f);
	}

	/** Durée du volant de 0 à fond à cette vitesse [s] */
	float DureeEntree(float VitesseKmh, const FHotPointLigneConduitePoursuite& R)
	{
		return FMath::Max(FMath::Lerp(R.volant_entree_lent_s, R.volant_entree_rapide_s, PartVitesse(VitesseKmh)), UE_KINDA_SMALL_NUMBER);
	}

	/** Braquage des roues avant volant à fond, à cette vitesse [degrés] */
	float BraquageMaxDeg(float VitesseKmh, const FHotPointLigneConduitePoursuite& R)
	{
		return FMath::Lerp(R.braquage_lent_deg, R.braquage_rapide_deg, PartVitesse(VitesseKmh));
	}

	/**
	 * La poussée [N] pour une vitesse de pointe donnée (en avant : vitesse_max_kmh, ×turbo ; en marche arrière : marche_arriere_max_kmh) :
	 * la poussée du départ, puis celle que permet la puissance, éteinte en ligne droite sur la dernière part coupure_pointe_part de la
	 * pointe (DEFAUT : les derniers 5 %).
	 */
	float PousseeAvecPointe(float VitesseMS, float Gaz01, float Multiplicateur, float PointeMS, const FHotPointLigneConduitePoursuite& R)
	{
		const float V = FMath::Abs(VitesseMS);
		if (PointeMS <= UE_KINDA_SMALL_NUMBER || V >= PointeMS)
		{
			return 0.f;
		}
		const float Depart = R.acceleration_depart_g * R.masse_kg * G;
		const float Puissance = R.puissance_kw * 1000.f;
		const float Possible = V > UE_KINDA_SMALL_NUMBER ? FMath::Min(Depart, Puissance / V) : Depart;
		const float Coupure = FMath::Clamp((PointeMS - V) / FMath::Max(R.coupure_pointe_part * PointeMS, UE_KINDA_SMALL_NUMBER), 0.f, 1.f);
		return Multiplicateur * Possible * Coupure * FMath::Clamp(Gaz01, 0.f, 1.f);
	}

	/** L'inertie du corps [kg·m²] ; si le corps n'en donne pas, celle d'une boîte pleine aux dimensions du CSV */
	FVector InertieSI(const FHotPointCorpsPoursuite& Corps, float Masse, const FHotPointLigneConduitePoursuite& R)
	{
		const FVector Inertie = Corps.InertieLocaleKgCm2 * InertieVersSI;
		if (Inertie.X > 0.0 && Inertie.Y > 0.0 && Inertie.Z > 0.0)
		{
			return Inertie;
		}
		const double A = 2.0 * R.demi_longueur_cm / CmParM, B = 2.0 * R.demi_largeur_cm / CmParM, C = 2.0 * R.demi_hauteur_cm / CmParM;
		return FVector(B * B + C * C, A * A + C * C, A * A + B * B) * (Masse * R.echelle_inertie / 12.0);
	}

	/** Le couple [N·m, monde] qui donne l'accélération de rotation Acceleration [rad/s², monde] à ce corps (inertie sur ses axes) */
	FVector CoupleDepuisAcceleration(const FVector& Acceleration, const FQuat& Rotation, const FVector& Inertie)
	{
		return Rotation.RotateVector(Rotation.UnrotateVector(Acceleration) * Inertie);
	}

	/** La valeur Valeur ramenée vers Cible d'au plus Montee (vers le haut) ou Descente (vers le bas) */
	float Suivre(float Valeur, float Cible, float Montee, float Descente)
	{
		return Cible > Valeur ? FMath::Min(Cible, Valeur + Montee) : FMath::Max(Cible, Valeur - Descente);
	}
}

// ============================================================================================================
// Les lois, pures
// ============================================================================================================

float HotPointPoursuiteCalcul::VolantSuivant(float Actuel, float Cible, float VitesseKmh, float Dt, const FHotPointLigneConduitePoursuite& R)
{
	using namespace HotPointPoursuiteInterne;
	Cible = FMath::Clamp(Cible, -1.f, 1.f);
	float Volant = FMath::Clamp(Actuel, -1.f, 1.f);
	float Reste = FMath::Max(Dt, 0.f);

	// trois vitesses, données en durée pour toute la course (de 0 à fond, ou de fond à 0) :
	//   - s'éloigner du milieu vers la touche : DureeEntree (volant_entree_lent_s à basse vitesse, volant_entree_rapide_s à grande vitesse) ;
	//   - revenir vers le milieu, la touche lâchée ou moins tenue : volant_retour_s ;
	//   - revenir vers le milieu quand la touche demande l'autre côté (inversion) : ce que volant_inversion_s laisse après l'entrée
	//     (DEFAUT, basse vitesse : 0,14 - 0,12 = 0,02 s), dans la même proportion à grande vitesse.
	const float Entree = DureeEntree(VitesseKmh, R);
	const float Inversion = R.volant_inversion_s * Entree / FMath::Max(R.volant_entree_lent_s, UE_KINDA_SMALL_NUMBER);
	const float RetourInversion = FMath::Max(Inversion - Entree, 0.f);
	const float Retour = FMath::Max(R.volant_retour_s, 0.f);

	// au plus deux phases dans un pas (vers le milieu, puis vers l'autre côté) : le temps qui reste après la première sert à la seconde,
	// ce qui rend les temps indépendants de la durée du pas
	for (int32 Phase = 0; Phase < 2 && Reste > 0.f && Volant != Cible; ++Phase)
	{
		const bool bVersLeMilieu = (Volant > 0.f && Cible < Volant) || (Volant < 0.f && Cible > Volant);
		if (bVersLeMilieu)
		{
			const bool bInversion = Cible * Volant < 0.f;
			const float Duree = bInversion ? RetourInversion : Retour;
			const float Arret = bInversion ? 0.f : Cible;
			const float Ecart = FMath::Abs(Volant - Arret);
			if (Duree <= UE_KINDA_SMALL_NUMBER || Ecart * Duree <= Reste)
			{
				Reste -= Ecart * Duree;
				Volant = Arret;
			}
			else
			{
				Volant -= FMath::Sign(Volant) * Reste / Duree;
				Reste = 0.f;
			}
		}
		else
		{
			const float Ecart = FMath::Abs(Cible - Volant);
			if (Ecart * Entree <= Reste)
			{
				Reste -= Ecart * Entree;
				Volant = Cible;
			}
			else
			{
				Volant += FMath::Sign(Cible - Volant) * Reste / Entree;
				Reste = 0.f;
			}
		}
	}
	return Volant;
}

float HotPointPoursuiteCalcul::AdherenceLateraleG(float VitesseKmh, const FHotPointLigneConduitePoursuite& R)
{
	return FMath::Lerp(R.adherence_lat_g_50, R.adherence_lat_g_200, HotPointPoursuiteInterne::PartVitesse(VitesseKmh));
}

float HotPointPoursuiteCalcul::RotationViseeRadS(float Volant, float VitesseAvantMS, float FreinMain01, const FHotPointLigneConduitePoursuite& R, float* AngleRouesDeg)
{
	using namespace HotPointPoursuiteInterne;
	const float Empattement = 2.f * R.demi_empattement_cm / CmParM;
	const float Vitesse = FMath::Abs(VitesseAvantMS);
	const float VitesseKmh = Vitesse * KmhParMS;
	const float Commande = FMath::Clamp(Volant, -1.f, 1.f);
	const float ButeeDeg = BraquageMaxDeg(VitesseKmh, R);
	if (Empattement <= UE_KINDA_SMALL_NUMBER || Vitesse <= UE_KINDA_SMALL_NUMBER)
	{
		if (AngleRouesDeg) *AngleRouesDeg = Commande * ButeeDeg;
		return 0.f;
	}
	// En appui, tan(angle) = empattement × accélération latérale / vitesse².
	// Réduire la butée avant d'appliquer le stick évite un plateau dès le premier
	// quart de course. La pleine butée et le signe en marche arrière sont conservés.
	const float Marge = FMath::Lerp(0.71f, 0.79f, PartVitesse(VitesseKmh));
	const float RotationSol = AdherenceLateraleG(VitesseKmh, R) * Marge * G / Vitesse;
	const float Butee = FMath::DegreesToRadians(ButeeDeg);
	const float AngleSol = FMath::Min(Butee, FMath::Atan(RotationSol * Empattement / Vitesse));
	// Le frein à main rend progressivement le débattement mécanique pour la dérive.
	const float Part = FMath::Clamp(FreinMain01, 0.f, 1.f);
	const float Braquage = Commande * FMath::Lerp(AngleSol, Butee, Part);
	if (AngleRouesDeg) *AngleRouesDeg = FMath::RadiansToDegrees(Braquage);
	const float Roues = VitesseAvantMS * FMath::Tan(Braquage) / Empattement;
	const float Plafond = FMath::Lerp(RotationSol, FMath::DegreesToRadians(R.frein_main_lacet_deg_s), Part);
	return FMath::Clamp(Roues, -Plafond, Plafond);
}

float HotPointPoursuiteCalcul::PousseeN(float VitesseAvantMS, float Gaz01, bool bTurbo, const FHotPointLigneConduitePoursuite& R)
{
	using namespace HotPointPoursuiteInterne;
	// turbo : poussée +turbo_bonus_pct à toutes les vitesses, vitesse de pointe +turbo_pointe_pct (T02u : séparées)
	const float Multiplicateur = bTurbo ? 1.f + R.turbo_bonus_pct / 100.f : 1.f;
	const float Pointe = bTurbo ? 1.f + R.turbo_pointe_pct / 100.f : 1.f;
	return PousseeAvecPointe(VitesseAvantMS, Gaz01, Multiplicateur, Pointe * R.vitesse_max_kmh / KmhParMS, R);
}

float HotPointPoursuiteCalcul::AngleDriftViseDeg(float VolantDansVirage, const FHotPointLigneConduitePoursuite& R)
{
	const float U = FMath::Clamp(VolantDansVirage, -1.f, 1.f);
	const float Neutre = FMath::Max(R.drift_angle_neutre_deg, 0.f);
	return U >= 0.f ? FMath::Lerp(Neutre, FMath::Max(R.drift_angle_max_deg, Neutre), U) : FMath::Lerp(Neutre, 0.f, -U);
}

float HotPointPoursuiteCalcul::TurboSuivant(float Turbo01, bool bActif, float Dt, const FHotPointLigneConduitePoursuite& R)
{
	const float Pas = FMath::Max(Dt, 0.f);
	const float Variation = bActif ? -Pas / FMath::Max(R.turbo_vidage_s, UE_KINDA_SMALL_NUMBER) : Pas / FMath::Max(R.turbo_recharge_s, UE_KINDA_SMALL_NUMBER);
	return FMath::Clamp(FMath::Clamp(Turbo01, 0.f, 1.f) + Variation, 0.f, 1.f);
}

void HotPointPoursuiteCalcul::RegimeEtRapport(float VitesseAvantMS, float Gaz01, bool bMarcheArriere, const FHotPointLigneConduitePoursuite& R, float& OutRegime, int32& OutRapport)
{
	using namespace HotPointPoursuiteInterne;
	const float Vitesse = FMath::Abs(VitesseAvantMS);
	// la part de la plage de régime (0 : ralenti, 1 : régime le plus haut)
	float Part = 0.f;
	if (bMarcheArriere)
	{
		OutRapport = -1;
		Part = Vitesse / FMath::Max(R.marche_arriere_max_kmh / KmhParMS, UE_KINDA_SMALL_NUMBER);
	}
	else
	{
		// des rapports de même largeur jusqu'à la vitesse de pointe (DEFAUT : 40 km/h chacun) ; le régime monte dans chaque rapport
		// jusqu'au plus haut, à la vitesse où le suivant prend le relais
		const int32 Rapports = FMath::Max(R.rapports, 1);
		const float Largeur = FMath::Max(R.vitesse_max_kmh / KmhParMS, UE_KINDA_SMALL_NUMBER) / Rapports;
		OutRapport = FMath::Clamp(FMath::FloorToInt(Vitesse / Largeur) + 1, 1, Rapports);
		Part = Vitesse / (Largeur * OutRapport);
	}
	// au départ (premier rapport, marche arrière), gaz enfoncé, l'embrayage patine : le moteur monte avant les roues
	if (OutRapport == 1 || OutRapport == -1)
	{
		Part = FMath::Max(Part, PatinageEmbrayage * FMath::Clamp(Gaz01, 0.f, 1.f));
	}
	OutRegime = FMath::Lerp(R.regime_ralenti_rpm, FMath::Max(R.regime_max_rpm, R.regime_ralenti_rpm), FMath::Clamp(Part, 0.f, 1.f));
}

// ============================================================================================================
// La conduite d'une voiture
// ============================================================================================================

void FHotPointConduitePoursuite::Configurer(const FHotPointLigneConduitePoursuite& Reglages)
{
	Pivot = FEtatPivot{};
	R = Reglages;
	Saut = {};
	GainDerive = 0.f;
	MesuresPas.GainDerivePct = 0;
	MesuresPas.GainSautPct = 0;
}

void FHotPointConduitePoursuite::AnnulerCommandesTC4()
{
	const float Reserve = Turbo;
	const bool bEpuise = bTurboEpuise;
	const float DureeToit = TempsSurToit;
	const int32 PasEffectues = MesuresPas.NombrePas;
	Reinitialiser();
	Turbo = Reserve;
	bTurboEpuise = bEpuise;
	TempsSurToit = DureeToit;
	MesuresPas.Turbo01 = Reserve;
	MesuresPas.NombrePas = PasEffectues;
}

void FHotPointConduitePoursuite::Reinitialiser()
{
	Pivot = FEtatPivot{};
	Saut = {};
	Volant = 0.f;
	GazLisse = 0.f;
	GainDerive = 0.f;
	Turbo = 1.f;
	bTurboActif = false;
	bTurboEpuise = false;
	PressionTurbo = 0.f;
	bMarcheArriere = false;
	TempsFreinArret = 0.f;
	EffetFreinMain = 0.f;
	bDrift = false;
	EffetDrift = 0.f;
	DriftLeveDeg = 0.f;
	TempsSurToit = 0.f;
	MesuresPas = FHotPointMesuresPoursuite();
}

// GDD §10. Au pas physique, sans horloge du client ni modification de la suspension.
// Un vrai décollage exige une prise d'élan. Un rebond, une chute au chargement ou une remise sur roues ne paient pas.
void FHotPointConduitePoursuite::Reception(float Dt, int32 Roues, float AvantKmh, float VerticaleMS, float HautZ, bool bAutorise)
{
	Saut.AffichageS = FMath::Max(0.f, Saut.AffichageS - Dt);
	if (Saut.AffichageS == 0.f) MesuresPas.GainSautPct = 0;
	const bool bDroit = bAutorise && HautZ >= 0.8f && AvantKmh >= 40.f;
	// Une roue peut toucher un instant au bord de la rampe ou à la réception.
	if (Roues == 1)
	{
		Saut.UneRoueS += Dt;
		if (Saut.UneRoueS > 0.15f)
		{
			Saut.AppuiS = 0.f;
			Saut.bValide = false;
		}
	}
	else if (Roues >= 2) Saut.UneRoueS = 0.f;
	if (!Roues)
	{
		if (!Saut.bEnVol)
		{
			Saut.bValide = Saut.AppuiS >= 0.4f && VerticaleMS >= 1.5f;
			Saut.bEnVol = true;
		}
		Saut.AppuiS = 0.f;
		Saut.VolS += Dt;
		Saut.bValide &= bDroit;
		return;
	}
	if (Saut.bEnVol)
	{
		Saut.bValide &= bDroit && VerticaleMS > -12.f;
		if (Roues == 1) return;
		if (Saut.bValide && Saut.VolS >= 0.35f && Saut.VolS <= 2.f)
		{
			const float Avant = Turbo;
			Turbo = FMath::Min(1.f, Turbo + FMath::Min(0.20f, Saut.VolS * 0.20f));
			MesuresPas.GainSautPct = static_cast<uint8>(FMath::RoundToInt(100.f * (Turbo - Avant)));
			Saut.AffichageS = 1.25f;
		}
		Saut.bEnVol = false;
		Saut.VolS = 0.f;
	}
	// L'impulsion peut venir du turbo mais il doit être relâché avant de décoller.
	if (Roues >= 2) Saut.AppuiS = AvantKmh >= 40.f && HautZ >= 0.8f ? FMath::Min(1.f, Saut.AppuiS + Dt) : 0.f;
}

void FHotPointConduitePoursuite::SuivrePivot(const FHotPointEntreesVoiture& Entree, const FVector& Avant,
	const FVector& Vitesse, float VitesseKmh, float Vf, bool bAppuis, float Dt)
{
	// Le cap de la caisse est indépendant de l'angle de glisse, ambigu au-delà de 90°.
	const FVector Axe = Avant.GetSafeNormal2D();
	const bool bDebut = Entree.bFreinMain && !Pivot.bFreinPrecedent;
	Pivot.bFreinPrecedent = Entree.bFreinMain;
	const bool bAutorise = bAppuis && !bMarcheArriere && !bMoteurCasse && !Axe.IsNearlyZero();
	// En épingle, gaz + frein à main demande une dérive. Réserver le 180° au lever de pied
	// pendant toute l'amorce. Une fois engagé, le pilote peut réaccélérer en sortie.
	const bool bGaz = Entree.Gaz > HotPointPoursuiteForme::SeuilTouche;
	if (bDebut && !bGaz && !Pivot.bEngage && bAutorise && FMath::Abs(Entree.Volant) > 0.8f &&
		Vf > 0.f && VitesseKmh >= 25.f && VitesseKmh <= 65.f)
	{
		Pivot.Sens = FMath::Sign(Entree.Volant);
		Pivot.Duree = 0.f;
		Pivot.AngleDeg = 0.f;
		Pivot.AxePrecedent = Axe;
		Pivot.VitessePrecedente = Vitesse;
	}
	if (Pivot.Sens == 0.f) return;
	Pivot.Duree += Dt;
	const float Braquage = Entree.Volant * Pivot.Sens;
	const float Delta = static_cast<float>(FMath::Atan2(FVector::CrossProduct(Pivot.AxePrecedent, Axe).Z,
		FVector::DotProduct(Pivot.AxePrecedent, Axe)));
	Pivot.AngleDeg += FMath::RadiansToDegrees(Delta);
	Pivot.AxePrecedent = Axe;
	// Un choc ou une correction de position ne doit jamais provoquer un second coup de volant.
	const bool bChoc = (Vitesse - Pivot.VitessePrecedente).Size2D() > 2.5f + 45.f * Dt || FMath::Abs(Delta) > 5.f * Dt + 0.04f;
	Pivot.VitessePrecedente = Vitesse;
	const bool bInterrompu = !Pivot.bEngage && (bGaz || !Entree.bFreinMain || Braquage <= 0.8f);
	if (!bAutorise || bChoc || bInterrompu || Braquage < -0.15f || Pivot.Duree > 2.3f ||
		Pivot.AngleDeg * Pivot.Sens >= 177.f)
	{
		Pivot.Sens = 0.f;
		Pivot.bEngage = false;
	}
	else if (Pivot.Duree + UE_KINDA_SMALL_NUMBER >= 0.30f)
	{
		Pivot.bEngage = true;
	}
}

FVector FHotPointConduitePoursuite::AttacheLocale(int32 Roue) const
{
	// 0 AvG, 1 AvD, 2 ArG, 3 ArD ; Y vers la droite, donc la gauche en -Y. Les attaches sont à la hauteur du centre de masse
	// (centre_masse_bas_cm sous le centre de la boîte) : au repos, la boîte reste à 55 cm du sol (DEFAUT : 15 + 21 + 18 = 54 cm)
	const bool bAvant = (Roue & 2) == 0;
	const bool bGauche = (Roue & 1) == 0;
	return FVector(bAvant ? R.demi_empattement_cm : -R.demi_empattement_cm, bGauche ? -R.demi_voie_cm : R.demi_voie_cm, -R.centre_masse_bas_cm);
}

float FHotPointConduitePoursuite::LongueurSondeCm() const
{
	return R.longueur_ressort_cm;
}

float FHotPointConduitePoursuite::RayonSondeCm() const
{
	return R.rayon_sonde_cm;
}

FHotPointCommandePoursuite FHotPointConduitePoursuite::Pas(const FHotPointCorpsPoursuite& Corps, const FHotPointEntreesVoiture& Touches, const FHotPointSolRoue (&Sols)[4], float Dt, bool bSuspensionSeule)
{
	using namespace HotPointPoursuiteInterne;
	using namespace HotPointPoursuiteCalcul;
	FHotPointCommandePoursuite Commande;
	if (Dt <= 0.f)
	{
		return Commande;
	}
	const float Masse = Corps.MasseKg > 0.f ? Corps.MasseKg : R.masse_kg;
	const float Poids = FMath::Max(Masse * G, UE_KINDA_SMALL_NUMBER);
	const FVector Inertie = InertieSI(Corps, Masse, R);

	// ---- 1. axes et vitesses (m/s, rad/s) ----
	const FQuat Rotation = Corps.Transform.GetRotation();
	const FVector Avant = Rotation.GetAxisX();
	const FVector Droite = Rotation.GetAxisY();
	const FVector Haut = Rotation.GetAxisZ();
	const FVector Vitesse = Corps.VitesseCmS / CmParM;
	const float Vf = static_cast<float>(FVector::DotProduct(Vitesse, Avant));
	const float Vl = static_cast<float>(FVector::DotProduct(Vitesse, Droite));
	const float VitessePlan = FMath::Sqrt(Vf * Vf + Vl * Vl);
	const float Lacet = static_cast<float>(FVector::DotProduct(Corps.VitesseAngulaireRadS, Haut));
	const float VitesseKmh = static_cast<float>(Vitesse.Size2D()) * KmhParMS;

	MesuresPas.VitesseAvantKmh = Vf * KmhParMS;
	MesuresPas.VitesseSolKmh = VitesseKmh;
	MesuresPas.LacetDegS = FMath::RadiansToDegrees(Lacet);
	++MesuresPas.NombrePas;

	FVector Force = FVector::ZeroVector;
	FVector Couple = FVector::ZeroVector;

	// ---- 2. les ressorts (serveur et copies) : chaque roue posée sur un sol assez à plat sous la voiture ----
	const float Debattement = R.debattement_cm / CmParM;
	bool bPorte[4] = { false, false, false, false };
	float Ecrase[4] = { 0.f, 0.f, 0.f, 0.f };
	for (int32 Roue = 0; Roue < 4; ++Roue)
	{
		bPorte[Roue] = Sols[Roue].bTouche && FVector::DotProduct(Sols[Roue].NormaleMonde, Haut) >= NormaleMin;
		Ecrase[Roue] = bPorte[Roue] ? FMath::Clamp((R.longueur_ressort_cm - Sols[Roue].DistanceCm) / CmParM, 0.f, Debattement) : 0.f;
	}
	int32 RouesAuSol = 0;
	int32 RouesEnAppui = 0;
	float ChargeN = 0.f;
	for (int32 Roue = 0; Roue < 4; ++Roue)
	{
		MesuresPas.bContact[Roue] = bPorte[Roue];
		MesuresPas.ChargeRoueN[Roue] = 0.f;
		MesuresPas.CompressionCm[Roue] = Ecrase[Roue] * CmParM;
		if (!bPorte[Roue])
		{
			continue;
		}
		const FVector& Contact = Sols[Roue].PointMonde;
		// l'amortisseur sur la vitesse réelle du point de contact (pas une différence de positions d'un pas à l'autre)
		const float VitesseEcrasement = -static_cast<float>(FVector::DotProduct(Corps.VitesseAuPoint(Contact) / CmParM, Haut));
		float Ressort = R.raideur_n_m * Ecrase[Roue] + R.amortissement_n_s_m * VitesseEcrasement;
		if (Ecrase[Roue] > ButeeDebut * Debattement)
		{
			Ressort += ButeeRaideur * R.raideur_n_m * (Ecrase[Roue] - ButeeDebut * Debattement);
		}
		// barre anti-roulis : l'écart d'écrasement avec l'autre roue du même essieu (0-1 devant, 2-3 derrière ; en l'air : détendue)
		const int32 Autre = Roue ^ 1;
		Ressort += R.anti_roulis_n_m * (Ecrase[Roue] - (bPorte[Autre] ? Ecrase[Autre] : 0.f));
		// un ressort pousse, il ne tire jamais
		Ressort = FMath::Max(Ressort, 0.f);
		// selon le haut de la voiture, au point de contact (remonter le point le long du haut ne changerait pas le couple : la force est
		// selon ce même axe)
		const FVector ForceRoue = Haut * Ressort;
		Force += ForceRoue;
		Couple += FVector::CrossProduct((Contact - Corps.CentreMasseMonde) / CmParM, ForceRoue);
		MesuresPas.ChargeRoueN[Roue] = Ressort;
		ChargeN += Ressort;
		if (Ressort > Poids * .01f) ++RouesEnAppui;
		++RouesAuSol;
	}
	MesuresPas.RouesAuSol = RouesAuSol;
	MesuresPas.bBraquageSimule = !bSuspensionSeule;

	if (bSuspensionSeule)
	{
		Saut = {};
		GainDerive = 0.f;
		MesuresPas.GainDerivePct = 0;
		MesuresPas.GainSautPct = 0;
		Commande.Force = Force * ForceVersUnreal;
		Commande.Couple = Couple * CoupleVersUnreal;
		return Commande;
	}

	MesuresPas.PousseeN = MesuresPas.FreinN = 0.f;
	const bool bTC4 = R.bTC4 && !bEntreeAncienne;
	const float ChargeAvantN = MesuresPas.ChargeRoueN[0] + MesuresPas.ChargeRoueN[1];
	const float ChargeArriereN = MesuresPas.ChargeRoueN[2] + MesuresPas.ChargeRoueN[3];
	if (bTC4)
	{
		SuivrePivot(Touches, Avant, Vitesse, VitesseKmh, Vf,
			ChargeAvantN > 0.f && ChargeArriereN > 0.f && ChargeN > Poids * 0.25f, Dt);
	}
	else if (Pivot.Sens != 0.f || Pivot.bFreinPrecedent)
	{
		Pivot = FEtatPivot{};
	}
	MesuresPas.bPivot = Pivot.bEngage;
	MesuresPas.RotationPivotDeg = Pivot.AngleDeg;

	// ---- 3. volant, marche arrière, gaz lissé ----
	// À grande vitesse, la butée utile est réduite. Sur un grand coup de volant,
	// atteindre cette butée plus tôt sans accélérer le retour ni le contre-braquage.
	// La caisse reste limitée par l'adhérence et le couple de lacet.
	float PasVolant = Dt;
	if (!Touches.bFreinMain && !bDrift && EffetFreinMain == 0.f && EffetDrift == 0.f &&
		Touches.Volant * Volant >= 0.f && FMath::Abs(Touches.Volant) > FMath::Abs(Volant))
	{
		const float Urgence = FMath::SmoothStep(.70f, 1.f, FMath::Abs(Touches.Volant)) *
			FMath::SmoothStep(30.f, 65.f, VitesseKmh);
		PasVolant /= FMath::Lerp(1.f, .25f, Urgence);
	}
	Volant = VolantSuivant(Volant, Touches.Volant, VitesseKmh, PasVolant, R);
	// Direction plus fine autour du centre à haute vitesse. Garder la pleine course
	// pour les épingles et le contre-braquage en dérive.
	const float Precision = HotPointPoursuiteCalcul::PrecisionVolant(VitesseKmh) * (1.f - EffetDrift);
	const float Direction = Volant * (1.f - Precision * (1.f - FMath::Abs(Volant)));
	const bool bFreinMain = Touches.bFreinMain;
	if (!Touches.bNitro) bTurboEpuise = false;
	const bool bGazTenu = Touches.Gaz > SeuilTouche;
	// La zone morte des gâchettes est déjà retirée. Le seuil fort ne sert
	// qu’à éviter une marche arrière involontaire lors d'un freinage léger.
	const bool bFreinTenu = Touches.Frein > 0.f;
	if (bMarcheArriere)
	{
		// le gaz quitte la marche arrière
		bMarcheArriere = !bGazTenu;
		TempsFreinArret = 0.f;
	}
	else if (Touches.Frein > SeuilTouche && !bGazTenu && VitessePlan < MarcheArriereVitesseMS)
	{
		// En travers, la vitesse avant peut être nulle alors que la voiture glisse encore.
		// frein tenu presque à l'arrêt pendant marche_arriere_delai_s : marche arrière
		TempsFreinArret += Dt;
		if (TempsFreinArret >= R.marche_arriere_delai_s)
		{
			bMarcheArriere = true;
			TempsFreinArret = 0.f;
		}
	}
	else
	{
		TempsFreinArret = 0.f;
	}
	// la pédale qui fait avancer : le gaz, ou le frein en marche arrière ; rien si le moteur est cassé
	// Le frein principal annule la poussée et la compensation de vitesse dès le premier pas,
	// même lors d'une sortie de dérive. Le frein à main reste une commande distincte.
	const bool bPrioriteFrein = bFreinTenu && !bMarcheArriere;
	const float Pedale = bMoteurCasse || bPrioriteFrein ? 0.f : FMath::Clamp(bMarcheArriere ? Touches.Frein : Touches.Gaz, 0.f, 1.f);
	GazLisse = Suivre(GazLisse, Pedale, GazMonteeParS * Dt, GazDescenteParS * Dt);
	// le frein qui freine (en marche arrière, il fait reculer)
	const float Frein = bMarcheArriere ? 0.f : FMath::Clamp(Touches.Frein, 0.f, 1.f);
	// le frein à main : son effet arrive en frein_main_entree_s (T02u ; avant : FreinMainSerrageS, d'un coup), s'en va en
	// frein_main_retour_s (la voiture sort dans l'axe de son nez)
	const float EntreeFreinMainS = bEntreeAncienne ? FreinMainSerrageS : FMath::Max(R.frein_main_entree_s, FreinMainSerrageS);
	EffetFreinMain = Suivre(EffetFreinMain, bFreinMain ? 1.f : 0.f, Dt / EntreeFreinMainS, Dt / FMath::Max(R.frein_main_retour_s, UE_KINDA_SMALL_NUMBER));
	// T02u, la part du frein à main pour la rotation permise, le freinage et la poussée : elle monte régulièrement (entrée progressive ;
	// une courbe en S retardait trop les coups brefs du créateur, étude du 03/11) ; entrée d'avant (F6) : tout ou rien, comme avant T02u
	const float FreinMain01 = bEntreeAncienne ? (bFreinMain ? 1.f : 0.f) : EffetFreinMain;

	const float GlisseDeg = VitessePlan > GlisseVitesseMinMS ? FMath::RadiansToDegrees(FMath::Atan2(Vl, FMath::Abs(Vf))) : 0.f;
	float ForceLaterale = 0.f;

	// S17, le drift : lancé par Espace gaz tenu (pris à drift_debut_deg de glisse), tenu ensuite par le gaz seul ; fini quand le gaz est
	// lâché, sous drift_fin_deg (contre-braquage), sous drift_vitesse_min_kmh ou en l'air. Jamais avec l'entrée d'avant (F6)
	const bool bGazDrift = !bPrioriteFrein && GazLisse > SeuilTouche && !bMarcheArriere && !bMoteurCasse;
	// 29/11 : un drift pris survit au gaz lâché (drift_leve_deg_s > 0) : son angle baisse, il finit sous drift_fin_deg
	const bool bGazOuDriftLeve = bGazDrift || (bDrift && R.drift_leve_deg_s > 0.f && !bMarcheArriere && !bMoteurCasse);
	// turbo : Maj, assez de réserve (une fois allumé, il tient jusqu'à vide), du gaz, en avant, moteur vivant
	const float ReserveMin = bTurboActif ? 0.f : R.turbo_minimum_pct / 100.f;
	// Couper juste avant la pointe. Deux seuils évitent de rallumer la flamme
	// en boucle quand la résistance de l'air ralentit légèrement la voiture.
	const float Pointe = R.vitesse_max_kmh * (1.f + R.turbo_pointe_pct / 100.f);
	const float SeuilKmh = Pointe * (bTurboActif ? 0.99f : 0.95f);
	const bool bRelancePossible = !Pivot.bEngage && Touches.bNitro && !bTurboEpuise && Turbo > ReserveMin && bGazTenu && !bFreinTenu
		&& GazLisse > SeuilTouche && !bMarcheArriere && !bMoteurCasse && Vf * KmhParMS < SeuilKmh;
	// Le frein à main amorce la glisse. Le contre-braquage réduit l'angle avant
	// de rendre la main au roulage normal. La traction se réaligne au lâcher.
	const bool bDemandeGlisse = !Pivot.bEngage && !bFreinTenu && (bFreinMain ||
		(!bRelancePossible && bDrift && (!bTC4 || R.PartMotriceAvant < 1.f)));
	const bool bDriftPermis = bDemandeGlisse && R.drift_maintien > 0.5f && !bEntreeAncienne && bGazOuDriftLeve && RouesAuSol > 0 && Vf > 0.f && VitesseKmh >= R.drift_vitesse_min_kmh;
	if (bDrift)
	{
		bDrift = bDriftPermis && (FMath::Abs(GlisseDeg) >= R.drift_fin_deg || bFreinMain);
	}
	else
	{
		bDrift = bDriftPermis && bFreinMain && FreinMain01 > 0.f && FMath::Abs(GlisseDeg) >= R.drift_debut_deg;
	}
	// l'effet du drift monte au rythme de l'entrée progressive (pas de saut quand le drift est pris), s'en va en drift_retour_s
	EffetDrift = Suivre(EffetDrift, bDrift ? 1.f : 0.f, Dt / EntreeFreinMainS, Dt / FMath::Max(R.drift_retour_s, UE_KINDA_SMALL_NUMBER));
	// 29/11 : gaz lâché en drift, l'angle visé baisse de drift_leve_deg_s ; gaz repris, il revient à drift_reprise_deg_s
	if (!bDrift)
	{
		DriftLeveDeg = 0.f;
	}
	else if (!bGazDrift || (!bFreinMain && GazLisse < 0.98f && FMath::Abs(Volant) < 0.1f))
	{
		// Au centre, moduler la pédale réduit la dérive. Un bref lever reste récupérable.
		// Au filet de gaz, refermer la dérive avant la reprise de grip.
		// Le lever complet reste tolérant aux brèves coupures du clavier.
		const float Fermeture = !bTC4 ? 1.f : FMath::Lerp(.83f, 1.20f, FMath::SmoothStep(.1f, .65f, GazLisse));
		DriftLeveDeg += FMath::Max(R.drift_leve_deg_s, 0.f) * Dt * Fermeture *
			(1.f - FMath::SmoothStep(0.82f, 0.98f, GazLisse));
	}
	else
	{
		DriftLeveDeg = FMath::Max(0.f, DriftLeveDeg - FMath::Max(R.drift_reprise_deg_s, 0.f) * Dt);
	}
	float DriftAngleVise = 0.f;

	if (RouesAuSol > 0)
	{
		// ---- 4. au sol ----
		const float Prise = FMath::Clamp(ChargeN / Poids, 0.f, PriseMax);
		const float AccelLaterale = AdherenceLateraleG(VitesseKmh, R) * G;
		const float PartAccroche = FMath::Min(FMath::Lerp(1.f, R.frein_main_adherence, bEntreeAncienne ? EffetFreinMain : FreinMain01),
			FMath::Lerp(1.f, FMath::Clamp(R.drift_adherence, 0.f, 1.f), EffetDrift));

		// ACCROCHE LATÉRALE, au centre de masse : ramène la trajectoire vers le nez, plafonnée par l'adhérence
		float LateraleMax = AccelLaterale * Masse * Prise * PartAccroche;
		// En appui rapide, la demande du pneu dépend de l'angle de dérive.
		// À réponse fixe par m/s, doubler la vitesse doublait l'effort au même angle.
		// Une saturation à 3° stabilise la réponse, sans modifier la dérive volontaire.
		const float SeuilLateral = VitessePlan * FMath::Sin(FMath::DegreesToRadians(3.f));
		const float RaideurAngle = AccelLaterale / FMath::Max(SeuilLateral, UE_KINDA_SMALL_NUMBER);
		const float Reponse = FMath::Lerp(FMath::Min(R.reponse_laterale_par_s, RaideurAngle),
			R.reponse_laterale_par_s, FMath::Max(FreinMain01, EffetDrift));
		float Laterale = -Vl * Masse * FMath::Min(1.f, Reponse * Dt) / Dt;

		// LONGITUDINAL
		float Longitudinale = 0.f;
		float FreinMainN = 0.f;
		const bool bMaintien = (bTC4 ? VitessePlan : FMath::Abs(Vf)) < MaintienVitesseMS && Pedale <= SeuilTouche && Frein <= SeuilTouche;
		if (bMaintien)
		{
			// arrêtée sans touche : frein de maintien, qui annule la vitesse et compense la pente, en long et en travers (immobile en
			// pente, sans trembler)
			bTurboActif = false;
			Longitudinale = -Vf * Masse / Dt + Poids * static_cast<float>(Avant.Z);
			Laterale = -Vl * Masse / Dt + Poids * static_cast<float>(Droite.Z);
		}
		else
		{
			bTurboActif = bRelancePossible;
			// Montée brève et progressive pour garder le contrôle en sortie de virage.
			if (bTurboActif) PressionTurbo = FMath::Min(1.f, PressionTurbo + Dt / 0.25f);
			// la poussée (vers l'avant, ou l'arrière en marche arrière jusqu'à marche_arriere_max_kmh) ; frein à main tiré : la part
			// frein_main_poussee_part (T02u, l'élan gardé ; entrée d'avant, F6 : rien)
			const float PartPoussee = bEntreeAncienne ? (bFreinMain ? 0.f : 1.f) : FMath::Lerp(1.f, FMath::Clamp(R.frein_main_poussee_part, 0.f, 1.f), FreinMain01);
			float Poussee = 0.f;
			if (PartPoussee > 0.f && !bMoteurCasse && !bPrioriteFrein)
			{
				Poussee = bMarcheArriere ? -PousseeAvecPointe(Vf, GazLisse, 1.f, R.marche_arriere_max_kmh / KmhParMS, R) : PousseeN(Vf, GazLisse, false, R);
				if (bTurboActif)
				{
					Poussee = FMath::Lerp(Poussee, PousseeN(Vf, GazLisse, true, R),
						PressionTurbo * (1.f - 0.55f * FMath::SmoothStep(95.f, 155.f, VitesseKmh)));
				}
				Poussee *= PartPoussee;
				// À grande vitesse, la réserve de motricité diminue en appui.
				// L'allure stabilisée reste accessible sans saturer la suspension.
				if (!bMarcheArriere && !bDrift && !bFreinMain && !Pivot.bEngage)
				{
					const float Appui = FMath::SmoothStep(85.f, 115.f, VitesseKmh) *
						FMath::SmoothStep(0.8f, 2.2f, FMath::Abs(Lacet) * VitessePlan / G);
					Poussee *= 1.f - 0.42f * Appui;
				}
			}
			// le frein à main freine contre le glissement (plus bas) ; jamais plus que ce qui arrête la voiture dans le pas ; T02u : de
			// frein_main_decel_g sans gaz (demi-tour) à frein_main_decel_gaz_g gaz à fond (la glisse garde l'élan), à la part du frein à main
			if (FreinMain01 > 0.f && VitessePlan > UE_KINDA_SMALL_NUMBER)
			{
				const float DecelG = bEntreeAncienne ? R.frein_main_decel_g : FMath::Lerp(R.frein_main_decel_g, R.frein_main_decel_gaz_g, GazLisse);
				FreinMainN = FMath::Min(FreinMain01 * DecelG * Poids, VitessePlan * Masse / Dt);
			}
			// ce qui ralentit par les pneus le long du nez : le frein, le frein moteur (gaz lâché), contre la vitesse et sans jamais la
			// dépasser avec la part du frein à main (aucun recul dû au frein)
			const float Ralentissement = Frein * R.frein_g * Poids + R.frein_moteur_g * Poids * (1.f - GazLisse);
			const float ResteAvant = FMath::Max(0.f, FMath::Abs(Vf) * Masse / Dt - FreinMainN * FMath::Abs(Vf) / FMath::Max(VitessePlan, UE_KINDA_SMALL_NUMBER));
			MesuresPas.PousseeN = Poussee;
			MesuresPas.FreinN = FMath::Min(Ralentissement, ResteAvant);
			Longitudinale = Poussee - FMath::Sign(Vf) * MesuresPas.FreinN;
		}

		// TC4 : séparer les deux essieux. À charge identique, la somme des deux capacités
		// retrouve celle du profil. Au frein à main, la perte d’adhérence commence à l’arrière.
		float PartLateraleMotrice = 0.f;
		float CoupleEssieux = 0.f;
		float PriseMotrice = Prise;
		if (bTC4)
		{
			const float PartAvant = ChargeAvantN / FMath::Max(ChargeN, UE_KINDA_SMALL_NUMBER);
			const float PartArriere = 1.f - PartAvant;
			const float BaseN = AccelLaterale * Masse * Prise;
			const float Glisse = 1.f - PartAccroche;
			const float GripAvantN = BaseN * PartAvant * (1.f - 0.45f * Glisse);
			const float GripArriereN = BaseN * PartArriere * FMath::Max(0.06f, 1.f - 1.55f * Glisse);
			LateraleMax = GripAvantN + GripArriereN;
			// À grande vitesse, répartir la demande selon la charge des essieux.
			// Sinon le premier essieu délesté sature malgré la réserve de l'autre.
			// Garder le décrochage de l'arrière au frein à main et pendant le drift.
			const float Equilibre = FMath::SmoothStep(85.f, 115.f, VitesseKmh) *
				(1.f - FMath::Max(FreinMain01, EffetDrift));
			const float Repartition = FMath::Lerp(.5f, PartAvant, Equilibre);
			const float EffortAvant = FMath::Clamp(Laterale * Repartition, -GripAvantN, GripAvantN);
			const float EffortArriere = FMath::Clamp(Laterale * (1.f - Repartition), -GripArriereN, GripArriereN);
			Laterale = EffortAvant + EffortArriere;
			// Le contrôleur de lacet compense l'essentiel du moment pour garder la précision au clavier.
			CoupleEssieux = (EffortAvant - EffortArriere) * R.demi_empattement_cm / CmParM;
			const float UsageAvant = FMath::Abs(EffortAvant) / FMath::Max(GripAvantN, UE_KINDA_SMALL_NUMBER);
			const float UsageArriere = FMath::Abs(EffortArriere) / FMath::Max(GripArriereN, UE_KINDA_SMALL_NUMBER);
			PartLateraleMotrice = FMath::Lerp(UsageArriere, UsageAvant, R.PartMotriceAvant);
			// Normaliser à la charge statique des roues motrices afin de préserver les moteurs TC3.
			PriseMotrice = FMath::Min(PriseMax, 2.f * FMath::Lerp(ChargeArriereN, ChargeAvantN, R.PartMotriceAvant) / Poids);
			if (Pivot.bEngage)
			{
				// Au milieu de la rotation, ne pas maintenir artificiellement la poussée vers le travers.
				MesuresPas.PousseeN *= FMath::SmoothStep(85.f, 155.f, FMath::Abs(Pivot.AngleDeg));
			}
			if (!bMaintien && MesuresPas.PousseeN != 0.f)
			{
				const float Reprise = FMath::Min(1.f, PriseMotrice);
				MesuresPas.PousseeN *= Reprise;
			}
			if (!bMaintien) Longitudinale = MesuresPas.PousseeN - FMath::Sign(Vf) * MesuresPas.FreinN;
		}

		// le cercle d'adhérence : l'accroche latérale d'abord, la part en long avec ce qui reste (jamais moins de PartLongMin)
		Laterale = FMath::Clamp(Laterale, -LateraleMax, LateraleMax);
		const float PartLaterale = LateraleMax > UE_KINDA_SMALL_NUMBER ? FMath::Abs(Laterale) / LateraleMax : 0.f;
		// le turbo qui pousse en avant passe sous son propre plafond (T02u : sinon la poussée doublée est rabotée sous 120 km/h)
		const float AdherenceLongG = bTurboActif && Longitudinale > 0.f ? FMath::Max(R.adherence_long_g, R.turbo_adherence_long_g) : R.adherence_long_g;
		// S17 : en drift, les roues patinent mais poussent (drift_adherence_long_part de l'adhérence en long toujours donnée à la poussée)
		const float PartLongMinDrift = FMath::Lerp(PartLongMin, FMath::Max(PartLongMin, R.drift_adherence_long_part), Longitudinale > 0.f ? EffetDrift : 0.f);
		const bool bMotrice = bTC4 && Longitudinale * MesuresPas.PousseeN > 0.f;
		const float Usage = bMotrice ? PartLateraleMotrice : PartLaterale;
		const float LongitudinaleMax = AdherenceLongG * Poids * (bMotrice ? PriseMotrice : Prise) *
			FMath::Max(PartLongMinDrift, FMath::Sqrt(FMath::Max(0.f, 1.f - Usage * Usage)));
		const float Echelle = FMath::Min(1.f, LongitudinaleMax / FMath::Max(UE_KINDA_SMALL_NUMBER, FMath::Abs(Longitudinale)));
		MesuresPas.PousseeN *= Echelle;
		MesuresPas.FreinN = MesuresPas.FreinN * Echelle + FreinMainN;
		Longitudinale = FMath::Clamp(Longitudinale, -LongitudinaleMax, LongitudinaleMax);
		// 29/11 (« améliorer le drift ») : en drift, gaz tenu, ce que les pneus font le long de la trajectoire ne freine pas plus que
		// drift_ralentissement_max_g ; la retenue ajoutée est sur la trajectoire même, sa rotation ne change donc pas (angle et rayon du
		// drift inchangés). Avant : volant braqué à 38° de glisse, l'accroche latérale freinait de 1,08 g contre 0,67 g de poussée
		FVector RetenueDrift = FVector::ZeroVector;
		if (EffetDrift > 0.f && bGazDrift && VitessePlan > GlisseVitesseMinMS)
		{
			const float LeLong = (Longitudinale * Vf + Laterale * Vl) / VitessePlan;
			const float Plancher = -FMath::Max(R.drift_ralentissement_max_g, 0.f) * Poids;
			if (LeLong < Plancher)
			{
				RetenueDrift = (Avant * Vf + Droite * Vl) * ((Plancher - LeLong) * EffetDrift / VitessePlan);
			}
		}
		if (bTC4)
		{
			// Le transfert de charge agit sur la vraie caisse et revient aux quatre ressorts au pas suivant.
			const FVector Tangente = Avant * Longitudinale + Droite * Laterale -
				(Avant * Vf + Droite * Vl) * (FreinMainN / FMath::Max(VitessePlan, UE_KINDA_SMALL_NUMBER));
			const FVector Moment = FVector::CrossProduct(-Haut * R.HauteurEffortM, Tangente);
			// Sous forte accélération latérale, conserver une réserve de charge sur les roues intérieures.
			const float PartTransfert = FMath::Lerp(0.62f, 0.48f, FMath::SmoothStep(85.f, 115.f, VitesseKmh));
			const float Limite = Poids * R.demi_voie_cm / CmParM * PartTransfert;
			Couple += Moment.GetClampedToMaxSize(Limite);
		}
		// la traînée de l'air (pas par les pneus : hors du plafond)
		Longitudinale -= R.trainee_n_m2_s2 * Vf * FMath::Abs(Vf);
		Force += Avant * Longitudinale + Droite * Laterale + RetenueDrift;
		ForceLaterale = Laterale;
		// FREIN À MAIN : les roues arrière bloquées frottent CONTRE LE GLISSEMENT (la vitesse dans le plan de la voiture), pas le long du
		// nez : le long du nez, en grande glisse, il pousserait la trajectoire hors du virage (tâche 4, sol plat : 65° de cap en 1,5 s au
		// lieu de 80, glisse 69°). Hors du cercle d'adhérence, comme la traînée
		if (FreinMainN > 0.f)
		{
			Force -= (Avant * Vf + Droite * Vl) * (FreinMainN / VitessePlan);
		}

		// ROTATION : la rotation visée ; frein à main au-delà de la glisse permise, la rotation qui l'augmente encore s'éteint (T02u : à
		// proportion de la part du frein à main)
		float Visee = RotationViseeRadS(Direction, Vf, FreinMain01, R, &MesuresPas.BraquageDeg);
		// Au-delà du grip disponible, suivre la courbe réelle plutôt que tourner
		// la caisse seule. Garder la liberté de contre-braquer et de drifter.
		if (!bEntreeAncienne && !bDrift && !bFreinMain && Vf > 5.f && Visee * GlisseDeg < 0.f)
		{
			const float Courbe = (Vf * Laterale - Vl * Longitudinale) / (Masse * FMath::Square(VitessePlan));
			const float Alignement = Courbe + FMath::DegreesToRadians(4.f * GlisseDeg);
			const float Correction = FMath::SmoothStep(6.f, 10.f, FMath::Abs(GlisseDeg));
			const float Limite = FMath::Clamp(Alignement * FMath::Sign(Visee), 0.f, FMath::Abs(Visee));
			Visee = FMath::Lerp(Visee, FMath::Sign(Visee) * Limite, Correction);
		}
		if (bEntreeAncienne)
		{
			if (FreinMain01 > 0.f && FMath::Abs(GlisseDeg) > R.glisse_max_deg && Visee * GlisseDeg < 0.f)
			{
				Visee *= FMath::Max(0.f, 1.f - (FMath::Abs(GlisseDeg) - R.glisse_max_deg) / GlisseExtinctionDeg);
			}
		}
		else if (FreinMain01 > 0.f && Visee * GlisseDeg <= 0.f && (R.drift_maintien <= 0.5f || !bGazDrift))
		{
			// T02u, la glisse se pose en douceur (le jeu contre-braque) : la rotation qui augmente la glisse ne dépasse pas celle que
			// l'adhérence permet à la trajectoire, plus frein_main_tenue_par_s × les degrés qui restent jusqu'à glisse_max_deg ; au-delà,
			// elle s'éteint sur GlisseExtinctionDeg. À la part du frein à main
			const float Trajectoire = AccelLaterale / FMath::Max(FMath::Abs(Vf), 1.f);
			const float Reste = R.glisse_max_deg - FMath::Abs(GlisseDeg);
			const float Limite = Reste >= 0.f ? Trajectoire + FMath::DegreesToRadians(R.frein_main_tenue_par_s * Reste)
				: Trajectoire * FMath::Max(0.f, 1.f + Reste / GlisseExtinctionDeg);
			const float Module = FMath::Abs(Visee);
			Visee = FMath::Sign(Visee) * FMath::Lerp(Module, FMath::Min(Module, Limite), FreinMain01);
		}
		// S17 : la sortie de glisse nette (contre-braquage automatique, arcade) : Espace lâché (à proportion de l'effet du frein à main qui
		// s'en va ; jamais pendant qu'il est tenu, ni pendant son entrée progressive), la rotation qui augmente une glisse de plus de
		// sortie_glisse_seuil_deg ne dépasse pas celle de la trajectoire moins sortie_glisse_par_s × les degrés en trop : le nez attend la
		// trajectoire au lieu de continuer à pivoter (F6 : comme avant)
		if (!bEntreeAncienne && !bFreinMain && !bDrift && R.sortie_glisse_par_s > 0.f && Visee * GlisseDeg <= 0.f)
		{
			const float Exces = FMath::Abs(GlisseDeg) - R.sortie_glisse_seuil_deg;
			if (Exces > 0.f)
			{
				const float Trajectoire = AccelLaterale / FMath::Max(FMath::Abs(Vf), 1.f);
				const float Limite = FMath::Max(0.f, Trajectoire - FMath::DegreesToRadians(R.sortie_glisse_par_s * Exces));
				const float Module = FMath::Abs(Visee);
				Visee = FMath::Sign(Visee) * FMath::Lerp(FMath::Min(Module, Limite), Module, FreinMain01);
			}
		}
		// S17, la loi de drift (gaz tenu : Espace tiré, ou drift pris) : le nez suit la trajectoire à l'angle visé. La trajectoire tourne
		// de ce que les forces de ce pas lui donnent (accroche et poussée, calculées plus haut) ; le nez tourne d'autant, moins
		// drift_tenue_par_s × (angle visé − angle) : la glisse rejoint l'angle visé sans à-coup (accélération bornée plus bas). Le côté du
		// drift : celui de la glisse ; au tout début (glisse nulle), celui que le volant demande
		// 29/11 : la loi de drift tient aussi un drift pris gaz lâché (son angle baisse, sans à-coup)
		const float PartDrift = !bDemandeGlisse || bEntreeAncienne || R.drift_maintien <= 0.5f || !(bGazDrift || bDrift) ? 0.f : FMath::Max(EffetDrift, FreinMain01);
		if (PartDrift > 0.f && VitessePlan > GlisseVitesseMinMS)
		{
			const float Cote = FMath::Abs(GlisseDeg) > 0.5f ? FMath::Sign(GlisseDeg) : -FMath::Sign(Volant);
			if (Cote != 0.f)
			{
				DriftAngleVise = FMath::Max(0.f, AngleDriftViseDeg(-Volant * Cote, R) - DriftLeveDeg);
				if (bTC4 && R.PartMotriceAvant >= 1.f)
				{
					DriftAngleVise *= FMath::SmoothStep(0.f, 0.38f, -Touches.Volant * Cote);
				}
				const float RotationTrajectoire = (Vf * Laterale - Vl * Longitudinale) / (Masse * FMath::Square(VitessePlan));
				const float LacetMax = FMath::DegreesToRadians(FMath::Max(R.drift_lacet_max_deg_s, 0.f));
				const float ViseeDrift = FMath::Clamp(RotationTrajectoire - FMath::DegreesToRadians(R.drift_tenue_par_s * (bDrift && !bFreinMain ? 1.22f : 1.f) * (Cote * DriftAngleVise - GlisseDeg)), -LacetMax, LacetMax);
				Visee = FMath::Lerp(Visee, ViseeDrift, PartDrift);
			}
		}
		// Relance : orienter progressivement le nez vers la vitesse réelle sur le plan de la route.
		// Le couple reste borné par les pneus. Ne pas s'opposer à un nouveau virage.
		float AideRelance = 0.f;
		if (bTurboActif && !bEntreeAncienne && !bFreinMain && !Pivot.bEngage && RouesAuSol >= 3 && Vf > 5.f)
		{
			AideRelance = FMath::Min(1.f, PressionTurbo * 3.f) * FMath::SmoothStep(1.f, 8.f, FMath::Abs(GlisseDeg))
				* (1.f - FMath::SmoothStep(.08f, .55f, FMath::Abs(Touches.Volant)));
			const float Trajectoire = (Vf * Laterale - Vl * Longitudinale) / (Masse * FMath::Square(VitessePlan));
			const float Rappel = FMath::Clamp(Trajectoire + FMath::DegreesToRadians(6.4f * GlisseDeg), -1.55f, 1.55f);
			Visee = FMath::Lerp(Visee, Rappel, AideRelance);
		}
		if (Pivot.bEngage)
		{
			// Commander le couple, jamais le cap. Avec environ 180°/s, le freinage commence
			// vers 145°. Le terme en racine borne la vitesse par la distance d'arrêt angulaire.
			const float ResteRad = FMath::DegreesToRadians(FMath::Max(0.f, 180.f - Pivot.Sens * Pivot.AngleDeg));
			const float Freinage = FMath::Min(7.5f, R.lacet_couple_max_rad_s2) * FMath::Min(Prise, 1.f);
			Visee = Pivot.Sens * FMath::Min3(UE_PI, FMath::Sqrt(2.f * Freinage * ResteRad), 7.f * ResteRad);
			DriftAngleVise = 0.f;
		}
		// un couple autour du haut de la voiture amène la rotation vers la visée (il freine aussi la rotation donnée par un choc),
		// plafonné par la prise des pneus
		const float InertieLacet = static_cast<float>(Inertie.Z);
		// Au lâcher, seule la reprise au nitro rétablit progressivement la limite normale.
		// T02u : dès que le frein à main agit (tiré, ou encore en train de revenir), l'accélération de la rotation ne dépasse pas
		// frein_main_lacet_accel_max_rad_s2 ; sans frein à main et avec l'entrée d'avant (F6) : lacet_couple_max_rad_s2 comme avant (un
		// plafond qui monte avec la part du frein à main laissait passer le début de l'entrée : 279 °/s² à 160 km/h, essai du 03/11)
		const float AccelLacetMax = !Pivot.bEngage && !bEntreeAncienne && (FreinMain01 > 0.f || EffetDrift > 0.f) ? FMath::Lerp(FMath::Min(R.lacet_couple_max_rad_s2, R.frein_main_lacet_accel_max_rad_s2), R.lacet_couple_max_rad_s2, AideRelance)
			: R.lacet_couple_max_rad_s2;
		const float CoupleLacetMax = AccelLacetMax * InertieLacet * FMath::Min(Prise, 1.f);
		const float MomentLibre = Pivot.bEngage ? 0.f : 0.06f * CoupleEssieux;
		const float CoupleLacet = FMath::Clamp(InertieLacet * (Visee - Lacet) * FMath::Min(1.f, R.lacet_reactivite_par_s * Dt) / Dt + MomentLibre, -CoupleLacetMax, CoupleLacetMax);
		Couple += Haut * CoupleLacet;

		// ROULIS / TANGAGE : au-delà de roulis_tangage_max_rad_s, un couple ramène la part en trop
		const float Roulis = static_cast<float>(FVector::DotProduct(Corps.VitesseAngulaireRadS, Avant));
		const float Tangage = static_cast<float>(FVector::DotProduct(Corps.VitesseAngulaireRadS, Droite));
		const float RoulisTrop = Roulis - FMath::Clamp(Roulis, -R.roulis_tangage_max_rad_s, R.roulis_tangage_max_rad_s);
		const float TangageTrop = Tangage - FMath::Clamp(Tangage, -R.roulis_tangage_max_rad_s, R.roulis_tangage_max_rad_s);
		Couple -= Avant * (Inertie.X * RoulisTrop / Dt) + Droite * (Inertie.Y * TangageTrop / Dt);
	}
	else
	{
		// ---- 5. en l'air : elle se remet à plat d'elle-même (ressort amorti vers le haut du monde), un peu de lacet au volant
		//      (air_lacet_part du couple de lacet permis au sol) ----
		bTurboActif = false;
		const float Redressement = R.air_redressement_par_s;
		// l'axe qui amène le haut de la voiture vers le ciel (longueur : sinus de l'écart), et la rotation hors de la verticale
		const FVector Ecart = FVector::CrossProduct(Haut, FVector::UpVector);
		const FVector RotationHorsVerticale = Corps.VitesseAngulaireRadS - FVector::UpVector * Corps.VitesseAngulaireRadS.Z;
		const FVector Acceleration = Ecart * (Redressement * Redressement) - RotationHorsVerticale * (2.f * Redressement);
		Couple += CoupleDepuisAcceleration(Acceleration, Rotation, Inertie);
		const float InertieLacet = static_cast<float>(Inertie.Z);
		const float CoupleLacetMax = R.lacet_couple_max_rad_s2 * InertieLacet * R.air_lacet_part;
		const float Visee = RotationViseeRadS(Volant, Vf, false, R, &MesuresPas.BraquageDeg);
		Couple += Haut * FMath::Clamp(InertieLacet * (Visee - Lacet) * FMath::Min(1.f, R.lacet_reactivite_par_s * Dt) / Dt, -CoupleLacetMax, CoupleLacetMax);
	}

	// sur le toit, presque arrêtée, depuis remise_sur_roues_s : la voiture doit être remise sur ses roues (la demande reste levée
	// jusqu'à ce que l'acteur la repose et appelle Reinitialiser)
	if (Haut.Z < ToitHautMax && Vitesse.Size() < ToitVitesseMaxMS)
	{
		TempsSurToit += Dt;
	}
	else
	{
		TempsSurToit = 0.f;
	}
	Commande.bRemettreSurRoues = TempsSurToit > 0.f && TempsSurToit >= R.remise_sur_roues_s;

	// ---- 6. turbo, mesures ----
	if (!bTurboActif) PressionTurbo = 0.f;
	Turbo = TurboSuivant(Turbo, bTurboActif, Dt, R);
	// Après épuisement, attendre un nouvel appui au lieu de brûler chaque recharge.
	if (bTurboActif && Turbo <= UE_KINDA_SMALL_NUMBER) bTurboEpuise = true;
	// Seule la prime au-delà de la recharge normale compte au compteur.
	// Exiger au moins deux roues en appui et une charge réelle sur les ressorts.
	if (!bDrift || bTurboActif)
	{
		GainDerive = 0.f;
	}
	else if (RouesEnAppui >= 2 && ChargeN > Poids * .25f && FMath::Abs(GlisseDeg) >= R.drift_recharge_angle_deg)
	{
		const float AvantPrime = Turbo;
		Turbo = FMath::Clamp(Turbo + FMath::Max(R.turbo_recharge_drift_par_s, 0.f) * Dt, 0.f, 1.f);
		GainDerive += Turbo - AvantPrime;
	}
	MesuresPas.GainDerivePct = static_cast<uint8>(FMath::Clamp(FMath::FloorToInt(100.f * GainDerive + .001f), 0, 100));
	Reception(Dt, RouesAuSol, MesuresPas.VitesseAvantKmh, static_cast<float>(Vitesse.Z), static_cast<float>(Haut.Z),
		!bEntreeAncienne && !bMoteurCasse && !bMarcheArriere && !bTurboActif && !Touches.bNitro);
	MesuresPas.bDrift = bDrift;
	MesuresPas.DriftAngleViseDeg = DriftAngleVise;
	MesuresPas.GlisseDeg = GlisseDeg;
	MesuresPas.AccelLateraleG = ForceLaterale / Poids;
	RegimeEtRapport(Vf, GazLisse, bMarcheArriere, R, MesuresPas.Regime, MesuresPas.Rapport);
	MesuresPas.Charge01 = GazLisse;
	MesuresPas.Turbo01 = Turbo;
	MesuresPas.bTurbo = bTurboActif;
	MesuresPas.bMarcheArriere = bMarcheArriere;
	MesuresPas.bFreinMain = bFreinMain;
	// les pneus crissent : la glisse au-delà de CrissementGlisseDeg (à fond à glisse_max_deg) ; le frein à main tiré en roulant ; le
	// départ au gaz (fort à l'arrêt, éteint à la fin du premier rapport virtuel)
	const float VitessePremierRapport = FMath::Max(R.vitesse_max_kmh / KmhParMS / FMath::Max(R.rapports, 1), UE_KINDA_SMALL_NUMBER);
	float Crissement = FMath::Clamp((FMath::Abs(GlisseDeg) - CrissementGlisseDeg) / FMath::Max(R.glisse_max_deg - CrissementGlisseDeg, 1.f), 0.f, 1.f);
	if (RouesAuSol > 0)
	{
		if (bFreinMain)
		{
			Crissement = FMath::Max(Crissement, FMath::Clamp(FMath::Abs(Vf) / VitessePremierRapport, 0.f, 1.f));
		}
		if (!bMarcheArriere)
		{
			Crissement = FMath::Max(Crissement, GazLisse * FMath::Clamp(1.f - FMath::Abs(Vf) / VitessePremierRapport, 0.f, 1.f));
		}
	}
	MesuresPas.Crissement01 = bTC4 ? Crissement * FMath::Clamp(ChargeN / Poids, 0.f, 1.f) : Crissement;

	Commande.Force = Force * ForceVersUnreal;
	Commande.Couple = Couple * CoupleVersUnreal;
	return Commande;
}
