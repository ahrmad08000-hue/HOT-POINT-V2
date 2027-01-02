#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Vehicles/Voiture/HotPointConduitePoursuite.h"
#include "Vehicles/Voiture/HotPointProfilPoursuite.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace HotPointTC4Banc
{
	// Banc plan, trois degrés de liberté : vitesse XY et lacet évoluent d'après
	// les forces/couples du vrai pas. Les sondes imposent une charge statique.
	// Ne simule ni Chaos, ni roulis, ni transferts dynamiques, ni réseau.
	enum class EGeste { Pivot, Frein, Glisse, Relance, ContreOrdre, Saut, Choc, Dosage };
	struct FResultat
	{
		float Cap = 0.f;
		float Sortie = 0.f;
		float Vitesse500 = 0.f;
		float Cap500 = 0.f;
		float PointeGlisse = 0.f;
		float GlisseFinale = 0.f;
		float GlisseDemiSeconde = 0.f;
		bool bRelance = false;
		float LacetFinal = 0.f;
		bool bEngage = false;
		bool bTurboPivot = false;
		bool bPousseeEnFreinage = false;
		bool bAideApresAnnulation = false;
	};

	FResultat Essai(const FHotPointLigneConduitePoursuite& R, EGeste Geste, int32 Hz, float Sens, float Kmh, float Volant)
	{
		FHotPointConduitePoursuite Calcul;
		Calcul.Configurer(R);
		Calcul.Reinitialiser();
		FHotPointCorpsPoursuite Corps;
		Corps.MasseKg = R.masse_kg;
		Corps.VitesseCmS.X = Kmh / 0.036f;
		Corps.CentreMasseMonde = FVector(0, 0, 55 - R.centre_masse_bas_cm);
		const double Iz = R.masse_kg * R.echelle_inertie * (FMath::Square(R.demi_longueur_cm) + FMath::Square(R.demi_largeur_cm)) / 3.0;
		const float Dt = 1.f / Hz;
		FResultat B;
		const bool bFreiner = Geste == EGeste::Frein;
		const bool bGlisser = Geste == EGeste::Glisse || Geste == EGeste::Relance;
		const int32 Relache = Hz * (bGlisser ? 6 : 4) / 10;
		const int32 Duree = bGlisser ? Relache + Hz : 2 * Hz;
		for (int32 I = 0; I < Duree; ++I)
		{
			const bool bDebut = I < Relache;
			Corps.Transform = FTransform(FRotator(0, B.Cap, 0), FVector(0, 0, 55));
			FHotPointSolRoue Sols[4];
			for (int32 N = 0; N < 4; ++N)
			{
				Sols[N].bTouche = Geste != EGeste::Saut || bDebut;
				Sols[N].DistanceCm = R.longueur_ressort_cm - 100.f * (R.masse_kg * 9.81f / 4.f) / R.raideur_n_m;
				Sols[N].PointMonde = Corps.Transform.TransformPosition(Calcul.AttacheLocale(N))
					- FVector::UpVector * (Sols[N].DistanceCm + Calcul.RayonSondeCm());
			}
			FHotPointEntreesVoiture T;
			T.Volant = bDebut ? Sens * Volant : 0.f;
			T.Frein = bFreiner ? 1.f : 0.f;
			T.Gaz = bFreiner ? 0.6f : bGlisser ? 0.8f : bDebut ? 0.f : 1.f;
			T.bFreinMain = bDebut && !bFreiner && Geste != EGeste::Dosage;
			T.bNitro = !bDebut && ((I < Hz && Geste == EGeste::Pivot) || Geste == EGeste::Relance);
			if (Geste == EGeste::ContreOrdre && !bDebut) T.Volant = -Sens;
			if (Geste == EGeste::Choc && I == Relache) Corps.VitesseCmS *= 0.1;
			const auto Action = Calcul.Pas(Corps, T, Sols, Dt, false);
			const auto& M = Calcul.Mesures();
			B.bEngage |= M.bPivot;
			B.bTurboPivot |= M.bPivot && M.bTurbo;
			B.bAideApresAnnulation |= M.bPivot && !bDebut;
			B.bPousseeEnFreinage |= bFreiner && M.PousseeN > 0.f;
			B.PointeGlisse = FMath::Max(B.PointeGlisse, FMath::Abs(M.GlisseDeg));
			B.GlisseFinale = FMath::Abs(M.GlisseDeg);
			if (I == Relache + Hz / 2) { B.GlisseDemiSeconde = B.GlisseFinale; }
			B.bRelance |= !bDebut && M.bTurbo;
			B.Sortie = M.VitesseAvantKmh;
			if (I == Hz / 2)
			{
				B.Vitesse500 = M.VitesseSolKmh;
				B.Cap500 = B.Cap * Sens;
			}
			B.LacetFinal = M.LacetDegS;
			Corps.VitesseCmS += Action.Force * (Dt / R.masse_kg);
			Corps.VitesseCmS.Z = 0.0;
			Corps.VitesseAngulaireRadS.Z += Action.Couple.Z * Dt / Iz;
			B.Cap += static_cast<float>(FMath::RadiansToDegrees(Corps.VitesseAngulaireRadS.Z) * Dt);
		}
		B.Cap *= Sens;
		return B;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4AppuiVirage, "HotPoint.TC4.AppuiVirage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4AppuiVirage::RunTest(const FString&)
{
	FHotPointLigneConduitePoursuite R;
	if (!TestTrue(TEXT("Réglages de conduite"), HotPointTableConduitePoursuite::Trouver(R))) return false;
	R.bTC4 = true;
	// Même poids total, répartition avant/arrière de 30/70 à 70/30.
	// Une demande à 75 % reste réalisable même si un essieu est délesté.
	const float Poids = R.masse_kg * 9.81f;
	const float Adherence = HotPointPoursuiteCalcul::AdherenceLateraleG(120.f, R);
	for (float PartAvant : { .3f, .5f, .7f })
	{
		FHotPointConduitePoursuite C;
		C.Configurer(R);
		C.Reinitialiser();
		FHotPointCorpsPoursuite Corps;
		Corps.MasseKg = R.masse_kg;
		// La pente rapide est définie par une saturation à trois degrés.
		const float Vy = .75f * (120.f / .036f) * FMath::Sin(FMath::DegreesToRadians(3.f));
		Corps.VitesseCmS = FVector(FMath::Sqrt(FMath::Square(120.f / .036f) - Vy * Vy), Vy, 0.f);
		FHotPointSolRoue Sols[4];
		for (int32 I = 0; I < 4; ++I)
		{
			const float Part = I < 2 ? PartAvant : 1.f - PartAvant;
			Sols[I].bTouche = true;
			Sols[I].DistanceCm = R.longueur_ressort_cm - 100.f * Part * Poids / (2.f * R.raideur_n_m);
			Sols[I].PointMonde = C.AttacheLocale(I) - FVector::UpVector * (Sols[I].DistanceCm + C.RayonSondeCm());
		}
		C.Pas(Corps, FHotPointEntreesVoiture{}, Sols, 1.f / 120.f, false);
		const float Fraction = -C.Mesures().AccelLateraleG / Adherence;
		AddInfo(FString::Printf(TEXT("Charge avant %.0f %%, effort lateral %.2f %%"), 100.f * PartAvant, 100.f * Fraction));
		TestTrue(TEXT("Toute la demande est transmise dans la limite de chaque essieu"), FMath::IsNearlyEqual(Fraction, .75f, .001f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Precision, "HotPoint.TC4.Precision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Precision::RunTest(const FString&)
{
	using namespace HotPointTC4Banc;
	using namespace HotPointPoursuiteCalcul;
	FHotPointLigneConduitePoursuite Base;
	if (!TestTrue(TEXT("Réglages de conduite"), HotPointTableConduitePoursuite::Trouver(Base))) return false;
	const auto& Catalogue = FHotPointProfilPoursuite::Catalogue();
	const int32 N = Catalogue.Num();
	if (!TestTrue(TEXT("Catalogue présent"), N > 0)) return false;
	for (float Kmh : { 80.f, 120.f, 200.f })
	{
		float Somme[4] = {};
		int32 Progressives = 0;
		for (const auto& Paire : Catalogue)
		{
			auto R = Base;
			Paire.Value.Appliquer(R);
			const float Max = RotationViseeRadS(1.f, Kmh / 3.6f, 0.f, R);
			if (!TestTrue(TEXT("Braquage disponible"), Max > 0.f)) return false;
			float Precedent = 0.f;
			bool bProgressive = true;
			for (int32 I = 0; I < 4; ++I)
			{
				const float U = (I + 1) * .25f;
				const float Direction = U * (1.f - PrecisionVolant(Kmh) * (1.f - U));
				const float Ratio = RotationViseeRadS(Direction, Kmh / 3.6f, 0.f, R) / Max;
				Somme[I] += Ratio;
				bProgressive &= Ratio > Precedent + .1f && (I != 0 || Ratio < .30f);
				Precedent = Ratio;
			}
			Progressives += bProgressive ? 1 : 0;
		}
		AddInfo(FString::Printf(TEXT("Course %.0f km/h : consigne en %% %.1f / %.1f / %.1f / %.1f, progressives %d/%d"),
			Kmh, 100.f * Somme[0] / N, 100.f * Somme[1] / N, 100.f * Somme[2] / N, 100.f * Somme[3] / N, Progressives, N));
		TestEqual(TEXT("Quatre amplitudes distinctes"), Progressives, N);
	}
	for (int32 Hz : { 30, 60, 120 })
	{
		int32 Parasites = 0, Dirigeables = 0;
		int32 Gradues = 0;
		double Cumul = 0., Angle = 0.;
		for (const auto& Paire : Catalogue)
		{
			auto R = Base;
			Paire.Value.Appliquer(R);
			for (float Sens : { -1.f, 1.f })
			{
				// Commande réellement filtrée, tenue 400 ms puis relâchée.
				// Comparer le changement de cap à 500 ms, pas seulement la consigne.
				const float Quart = Essai(R, EGeste::Dosage, Hz, Sens, 120.f, .25f).Cap500;
				const float Demi = Essai(R, EGeste::Dosage, Hz, Sens, 120.f, .50f).Cap500;
				const float TroisQuarts = Essai(R, EGeste::Dosage, Hz, Sens, 120.f, .75f).Cap500;
				const float Plein = Essai(R, EGeste::Dosage, Hz, Sens, 120.f, 1.f).Cap500;
				Gradues += Quart > 0.f && Quart < Demi && Demi < TroisQuarts && TroisQuarts < Plein &&
					Quart < .30f * Plein ? 1 : 0;
				const auto B = Essai(R, EGeste::Frein, Hz, Sens, 100.f, .6f);
				Parasites += B.bPousseeEnFreinage ? 1 : 0;
				Dirigeables += B.Cap500 > 1.f && B.Vitesse500 < 90.f ? 1 : 0;
				Cumul += B.Vitesse500;
				Angle += B.Cap500;
			}
		}
		AddInfo(FString::Printf(TEXT("Frein combine %d Hz : parasites %d/%d, dirigeables %d, a 500 ms %.2f km/h et %.2f deg"),
			Hz, Parasites, 2 * N, Dirigeables, Cumul / (2 * N), Angle / (2 * N)));
		AddInfo(FString::Printf(TEXT("Cap apres 500 ms a 120 km/h, %d Hz : quatre reponses ordonnees %d/%d"), Hz, Gradues, 2 * N));
		TestEqual(TEXT("Dosage conservé après filtrage et application des forces"), Gradues, 2 * N);
		TestEqual(TEXT("Les gaz ne poussent jamais contre le frein"), Parasites, 0);
		TestEqual(TEXT("Chaque modèle freine tout en tournant"), Dirigeables, 2 * N);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Relance, "HotPoint.TC4.Relance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Relance::RunTest(const FString&)
{
	using namespace HotPointTC4Banc;
	FHotPointLigneConduitePoursuite Base;
	if (!TestTrue(TEXT("Réglages de conduite"), HotPointTableConduitePoursuite::Trouver(Base))) { return false; }
	for (int32 Hz : { 30, 60, 120 })
	{
		int32 Nb = 0, Droites = 0, Stables = 0, Actives = 0;
		double Cumul = 0., Vitesse = 0.;
		float Pire = 0.f;
		for (const auto& Paire : FHotPointProfilPoursuite::Catalogue())
		{
			auto R = Base;
			Paire.Value.Appliquer(R);
			for (float Sens : { -1.f, 1.f })
			{
				for (float Kmh : { 75.f, 100.f, 130.f })
				{
					const FResultat B = Essai(R, EGeste::Relance, Hz, Sens, Kmh, .75f);
					++Nb;
					Actives += B.bRelance ? 1 : 0;
					Droites += B.GlisseDemiSeconde < 5.f ? 1 : 0;
					Stables += B.GlisseFinale < 3.f && FMath::Abs(B.LacetFinal) < 10.f && B.Sortie > 0.f ? 1 : 0;
					Cumul += B.GlisseDemiSeconde;
					Pire = FMath::Max(Pire, B.GlisseDemiSeconde);
					Vitesse += B.Sortie;
				}
			}
		}
		if (!TestTrue(TEXT("Catalogue présent"), Nb > 0)) { return false; }
		AddInfo(FString::Printf(TEXT("Relance %d Hz : %d essais, turbo %d, sous 5 deg a 500 ms %d, stables a 1 s %d, angle moyen %.2f max %.2f, sortie moyenne %.1f km/h"),
			Hz, Nb, Actives, Droites, Stables, Cumul / Nb, Pire, Vitesse / Nb));
		TestTrue(TEXT("Turbo disponible dans les deux sens"), Actives == Nb);
		TestTrue(TEXT("Sous cinq degrés une demi-seconde après le lâcher"), Droites == Nb);
		TestTrue(TEXT("Après une seconde, glisse sous 3 degrés et lacet sous 10 degrés par seconde"), Stables == Nb);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Manoeuvres, "HotPoint.TC4.Manoeuvres",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Manoeuvres::RunTest(const FString& Parameters)
{
	using namespace HotPointTC4Banc;
	FHotPointLigneConduitePoursuite Base;
	if (!TestTrue(TEXT("ConduitePoursuite.csv"), HotPointTableConduitePoursuite::Trouver(Base))) return false;
	const bool bSans = FParse::Param(FCommandLine::Get(), TEXT("HotPointSansTC4"));
	int32 Temoins = 0;
	for (const auto& Paire : FHotPointProfilPoursuite::Catalogue())
	{
		const auto& P = Paire.Value;
		auto Regle = Base;
		P.Appliquer(Regle);
		TestEqual(TEXT("Activation par profil"), Regle.bTC4, P.bTemoinTC4 && !bSans);
		if (!P.bTemoinTC4) continue;
		++Temoins;
		if (Regle.bTC4)
		{
			FHotPointConduitePoursuite Modele;
			Modele.Configurer(Regle);
			FHotPointCorpsPoursuite Corps;
			Corps.Transform = FTransform::Identity;
			Corps.CentreMasseMonde = FVector(0., 0., -Regle.centre_masse_bas_cm);
			Corps.MasseKg = Regle.masse_kg;
			Corps.VitesseCmS = FVector(1000., 0., 0.);
			FHotPointSolRoue Sols[4];
			for (int32 I = 0; I < 4; ++I)
			{
				Sols[I].DistanceCm = Regle.longueur_ressort_cm - 11.f;
				Sols[I].PointMonde = Modele.AttacheLocale(I) - FVector::UpVector * (Sols[I].DistanceCm + Modele.RayonSondeCm());
			}
			FHotPointEntreesVoiture T;
			T.Gaz = 1.f;
			T.bNitro = true;
			constexpr float Dt = 1.f / 60.f;
			Modele.Pas(Corps, T, Sols, Dt, false);
			TestTrue(TEXT("Pas de poussée aérienne"), Modele.Mesures().PousseeN == 0.f && !Modele.Mesures().bTurbo);
			for (int32 Essieu = 0; Essieu < 2; ++Essieu)
			{
				for (int32 I = 0; I < 4; ++I) Sols[I].bTouche = I / 2 == Essieu;
				Modele.Pas(Corps, T, Sols, Dt, true);
				TestTrue(TEXT("Charge sur copies réseau"), Modele.Mesures().ChargeRoueN[Essieu * 2] > 0.f
					&& Modele.Mesures().ChargeRoueN[2 - Essieu * 2] == 0.f);
				Modele.Pas(Corps, T, Sols, Dt, false);
				const bool bMoteur = Essieu == 0 ? Regle.PartMotriceAvant > 0.f : Regle.PartMotriceAvant < 1.f;
				TestEqual(TEXT("Poussée par les roues motrices au sol"), Modele.Mesures().PousseeN > 0.f, bMoteur);
			}
			for (auto& Sol : Sols) Sol.bTouche = true;
			Corps.VitesseCmS.Y = -100.;
			const auto Appui = Modele.Pas(Corps, T, Sols, Dt, false);
			TestTrue(TEXT("Roulis vers l'extérieur"), Appui.Couple.X > 0.);
			const float Reserve = Modele.Mesures().Turbo01;
			Modele.AnnulerCommandesTC4();
			TestTrue(TEXT("Sortie sans recharge offerte"), Reserve < 1.f && Reserve == Modele.Mesures().Turbo01);
			T = FHotPointEntreesVoiture{};
			T.Frein = 1.f;
			Corps.VitesseCmS.Y = 0.;
			const auto Frein = Modele.Pas(Corps, T, Sols, Dt, false);
			TestTrue(TEXT("Plongée au freinage sans poussée résiduelle"), Frein.Couple.Y > 0. && Modele.Mesures().PousseeN == 0.f);
		}
		for (const int32 Hz : {30, 60, 120})
		{
			for (bool bApres : {false, true})
			{
				if (bSans && bApres) continue;
				auto Profil = P;
				Profil.bTemoinTC4 = bApres;
				auto R = Base;
				Profil.Appliquer(R);
				int32 Pivots = 0, Indesirables = 0, Sorties = 0;
				float CapMin = 10000.f, CapMax = -10000.f, VMin = 10000.f, GlisseMax = 0.f;
				for (int32 I = 0; I < 10; ++I)
				{
					const float Sens = I % 2 == 0 ? 1.f : -1.f;
					const float Vitesse = 26.f + (I / 2) * 9.5f;
					const auto Pivot = Essai(R, EGeste::Pivot, Hz, Sens, Vitesse, I % 3 == 0 ? 0.88f : 1.f);
					CapMin = FMath::Min(CapMin, Pivot.Cap);
					CapMax = FMath::Max(CapMax, Pivot.Cap);
					VMin = FMath::Min(VMin, Pivot.Sortie);
					if (FMath::IsWithinInclusive(Pivot.Cap, 165.f, 195.f) && Pivot.Sortie > 0.f && FMath::Abs(Pivot.LacetFinal) < 10.f) ++Pivots;
					if (bApres)
					{
						TestFalse(TEXT("Pas de nitro pendant le pivot"), Pivot.bTurboPivot);
						const auto Epingle = Essai(R, EGeste::Glisse, Hz, Sens, Vitesse, 1.f);
						TestFalse(TEXT("Gaz et frein à main en épingle ne commandent pas un 180°"), Epingle.bEngage);
					}
					for (const float Commande : {0.f, 0.35f})
					{
						const auto Frein = Essai(R, EGeste::Frein, Hz, Sens, Vitesse, Commande);
						if (Frein.bEngage || FMath::Abs(Frein.Cap) > 150.f) ++Indesirables;
						if (bApres) TestFalse(TEXT("Priorité au frein"), Frein.bPousseeEnFreinage);
					}
					const auto Glisse = Essai(R, EGeste::Glisse, Hz, Sens, 72.f + (I / 2) * 5.f, 0.75f);
					GlisseMax = FMath::Max(GlisseMax, Glisse.GlisseFinale);
					if (Glisse.PointeGlisse >= 10.f && Glisse.GlisseFinale < 5.f && Glisse.Sortie > 0.f) ++Sorties;
				}
				const FString Resume = FString::Printf(TEXT("TC4 %s %d Hz %s : pivots %d/10 cap %.1f..%.1f sortie min %.1f km/h, parasites %d/20, récupérations %d/10 résidu max %.1f°"),
					*Paire.Key.ToString(), Hz, bApres ? TEXT("après") : TEXT("avant"), Pivots, CapMin, CapMax, VMin, Indesirables, Sorties, GlisseMax);
				AddInfo(Resume);
				if (!bApres) continue;
				TestTrue(Resume, Pivots >= 8 && Indesirables == 0 && Sorties >= 8);
				for (const auto Geste : {EGeste::ContreOrdre, EGeste::Saut, EGeste::Choc})
				{
					const auto Annule = Essai(R, Geste, Hz, 1.f, 50.f, 1.f);
					TestTrue(TEXT("Pivot amorcé puis interrompu"), Annule.bEngage && !Annule.bAideApresAnnulation);
				}
				TestFalse(TEXT("Pas de pivot à haute vitesse"), Essai(R, EGeste::Pivot, Hz, 1.f, 95.f, 1.f).bEngage);
			}
		}
	}
	TestEqual(TEXT("Quatre témoins"), Temoins, 4);
	return true;
}
#endif
