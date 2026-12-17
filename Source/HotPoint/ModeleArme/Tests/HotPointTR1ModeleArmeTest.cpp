// Banc de mesure du modèle d'arme (atelier B) : HotPoint.TR1.ModeleArme.*  — sans carte ni image.
// Méthode (TASKS/RECHERCHE-arme-fps-1511.md §5) : tirs à graine fixe sur un mur à 10 m ; chaque mesure comparée à la table (± 5 %).
// Autonome : rien de Partie/. La partie réseau (vrai joueur et vrai serveur, tricheur) : HotPointTR1ModeleArmeReseauTest.cpp.

#include "Misc/AutomationTest.h"
#include "Templates/UnrealTemplate.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "ModeleArme/HotPointModeleArme.h"
#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/HotPointTireurPersonnage.h"
#include "ModeleArme/Tests/HotPointModeleArmeOutils.h"
#include "GameFramework/Character.h"
#include "Data/HotPointTablesJeu.h"

#include <limits>

namespace HotPointTR1ArmeEssai
{
	using EA = EHotPointAllure;

	FHotPointEtatTireur Etat(EA Allure, bool bVisee = false)
	{
		FHotPointEtatTireur E;
		E.Allure = Allure;
		E.AllurePrecedente = Allure;
		E.bVisee = bVisee;
		return E;
	}

	/** L'angle [deg] entre l'axe de visée (X) et l'impact sur un mur plan à 10 m */
	double AngleSurMur(const FVector& Direction)
	{
		const double Mur = 1000.0;
		const double T = Mur / FMath::Max(1e-6, Direction.X);
		const FVector Impact = Direction * T;
		return FMath::RadiansToDegrees(FMath::Atan(FVector2D(Impact.Y, Impact.Z).Size() / Mur));
	}

	/** 100 tirs « à froid » (chaleur nulle) dans cet état : le plus grand écart mesuré au mur */
	double ConeMesure(FName Arme, const FHotPointEtatTireur& E, double& DispersionTable)
	{
		FHotPointModeleArme M;
		M.Prendre(Arme);
		double Max = 0.0;
		for (int32 I = 0; I < 100; ++I)
		{
			M.Chaleur = 0.f;
			M.DernierTirS = -1.0e9;
			const FHotPointResultatTir R = M.Tirer(E, 100.0, FVector::ForwardVector, 12345);
			DispersionTable = R.DispersionDeg;
			Max = FMath::Max(Max, AngleSurMur(R.Directions[0]));
		}
		return Max;
	}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeTables, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeTables::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("table du modèle d'arme sans erreur"), HotPointModeleArme::Verifier(Erreurs));
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	FHotPointLigneModeleArme F;
	if (TestTrue(TEXT("fusil d'assaut présent"), HotPointModeleArme::Ligne(TEXT("FUSIL_ASSAUT"), F)))
	{
		// valeurs de départ du rapport (recherche §0)
		TestTrue(TEXT("fusil : 3° hanche, 0,25° visée"), FMath::IsNearlyEqual(F.DispersionHancheDeg, 3.f) && FMath::IsNearlyEqual(F.DispersionViseeDeg, 0.25f));
		TestTrue(TEXT("fusil : marche ×1,5, course ×3, accroupi ×0,75, en l'air ×5"), F.MultMarche == 1.5f && F.MultCourse == 3.f && F.MultAccroupi == 0.75f && F.MultAir == 5.f);
		TestTrue(TEXT("fusil : +0,4° par tir, plafond 8°, retour 0,4 s"), F.ChaleurTirHancheDeg == 0.4f && F.ChaleurMaxHancheDeg == 8.f && F.RetourDureeS == 0.4f);
	}
	FHotPointLigneModeleArme P;
	if (TestTrue(TEXT("pistolet présent"), HotPointModeleArme::Ligne(TEXT("PISTOLET"), P)))
	{
		TestTrue(TEXT("pistolet : 2,5° / 0,5°, en l'air ×4"), P.DispersionHancheDeg == 2.5f && P.DispersionViseeDeg == 0.5f && P.MultAir == 4.f);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeCone, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Cone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeCone::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	struct FCas { const TCHAR* Nom; FHotPointEtatTireur E; float Base; float Mult; };
	for (const TCHAR* Arme : { TEXT("FUSIL_ASSAUT"), TEXT("PISTOLET") })
	{
		FHotPointLigneModeleArme L;
		HotPointModeleArme::Ligne(Arme, L);
		const FCas Cas[] = {
			{ TEXT("immobile, hanche"), Etat(EA::Immobile), L.DispersionHancheDeg, L.MultImmobile },
			{ TEXT("marche"), Etat(EA::Marche), L.DispersionHancheDeg, L.MultMarche },
			{ TEXT("course"), Etat(EA::Course), L.DispersionHancheDeg, L.MultCourse },
			{ TEXT("accroupi"), Etat(EA::Accroupi), L.DispersionHancheDeg, L.MultAccroupi },
			{ TEXT("en l'air"), Etat(EA::Air), L.DispersionHancheDeg, L.MultAir },
			{ TEXT("glissade"), Etat(EA::Glissade), L.DispersionHancheDeg, L.MultGlissade },
			{ TEXT("visée, accroupi"), Etat(EA::Accroupi, true), L.DispersionViseeDeg, L.MultAccroupi },
			{ TEXT("visée, en l'air"), Etat(EA::Air, true), L.DispersionViseeDeg, L.MultAirVisee },
		};
		for (const FCas& C : Cas)
		{
			double Table = 0.0;
			const double Mesure = ConeMesure(Arme, C.E, Table);
			const double Attendu = C.Base * C.Mult;
			TestTrue(FString::Printf(TEXT("%s, %s : dispersion %.3f° = table %.3f°"), Arme, C.Nom, Table, Attendu), FMath::IsNearlyEqual(Table, Attendu, 1e-3));
			TestTrue(FString::Printf(TEXT("%s, %s : cône mesuré au mur %.3f° à ± 5 %% de %.3f°"), Arme, C.Nom, Mesure, Attendu),
				Mesure >= Attendu * 0.95 && Mesure <= Attendu * 1.0 + 1e-4);
		}
	}
	// premier tir précis : en visée complète et immobile, après 0,3 s sans tirer ; pas juste après un tir
	FHotPointModeleArme M;
	M.Prendre(TEXT("FUSIL_ASSAUT"));
	const FHotPointEtatTireur Visee = Etat(EA::Immobile, true);
	TestEqual(TEXT("premier tir précis : 0°"), M.Dispersion(Visee, 100.0), 0.f);
	const FHotPointResultatTir R1 = M.Tirer(Visee, 100.0, FVector::ForwardVector, 7);
	TestTrue(TEXT("premier tir : droit au centre"), AngleSurMur(R1.Directions[0]) < 1e-4);
	TestTrue(FString::Printf(TEXT("tir suivant (0,11 s) : 0,25 + 0,06 = 0,31° (%.3f)"), M.Dispersion(Visee, 100.111)), FMath::IsNearlyEqual(M.Dispersion(Visee, 100.111), 0.31f, 1e-3));
	TestEqual(TEXT("0,35 s plus tard : de nouveau précis"), M.Dispersion(Visee, 100.35), 0.f);
	// mise en joue progressive (fusil : visee_duree_s d'Armes_Tir.csv) et passage d'une allure à l'autre (0,2 s)
	FHotPointLigneArmeTir TirFusil;
	HotPointArmesDonnees::TrouverTir(TEXT("FUSIL_ASSAUT"), TirFusil);
	FHotPointEtatTireur Mi = Etat(EA::Marche, true);
	Mi.ViseeDepuisS = TirFusil.visee_duree_s * 0.5f;
	FHotPointModeleArme M2;
	M2.Prendre(TEXT("FUSIL_ASSAUT"));
	TestTrue(FString::Printf(TEXT("mi-mise en joue en marchant : (3 + 0,25) / 2 × 1,5 = 2,4375° (%.4f)"), M2.Dispersion(Mi, 10.0)), FMath::IsNearlyEqual(M2.Dispersion(Mi, 10.0), 2.4375f, 1e-3));
	FHotPointEtatTireur Pas = Etat(EA::Immobile);
	Pas.AllurePrecedente = EA::Course;
	Pas.AllureDepuisS = 0.1f;
	TestTrue(FString::Printf(TEXT("arrêt d'une course depuis 0,1 s : 3 × (3 + 1) / 2 = 6° (%.3f)"), M2.Dispersion(Pas, 10.0)), FMath::IsNearlyEqual(M2.Dispersion(Pas, 10.0), 6.f, 1e-3));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeChaleur, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Chaleur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeChaleur::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	FHotPointModeleArme M;
	M.Prendre(TEXT("FUSIL_ASSAUT"));
	const FHotPointEtatTireur Hanche = Etat(EA::Immobile);
	const double Pas = 1.0 / 9.0; // cadence du fusil (Armes.csv)
	double T = 50.0;
	for (int32 N = 1; N <= 25; ++N)
	{
		const FHotPointResultatTir R = M.Tirer(Hanche, T, FVector::ForwardVector, 99);
		const float Attendu = 3.f + FMath::Min(8.f, 0.4f * (N - 1));
		if (N == 1 || N == 11 || N == 21 || N == 25)
		{
			TestTrue(FString::Printf(TEXT("tir %d : %.2f° (table %.2f°)"), N, R.DispersionDeg, Attendu), FMath::IsNearlyEqual(R.DispersionDeg, Attendu, Attendu * 0.01f));
		}
		T += Pas;
	}
	const double Fin = T - Pas;
	TestTrue(FString::Printf(TEXT("plafond : 3 + 8 = 11° (%.2f)"), M.Dispersion(Hanche, Fin + 0.05)), FMath::IsNearlyEqual(M.Dispersion(Hanche, Fin + 0.05), 11.f, 0.05f));
	TestTrue(TEXT("pendant le délai de 0,12 s : rien ne revient"), FMath::IsNearlyEqual(M.Dispersion(Hanche, Fin + 0.11), 11.f, 0.05f));
	const float Moitie = M.Dispersion(Hanche, Fin + 0.12 + 0.2);
	TestTrue(FString::Printf(TEXT("à mi-retour (0,12 + 0,2 s) : 7° à ± 5 %% (%.2f)"), Moitie), FMath::Abs(Moitie - 7.f) <= 7.f * 0.05f);
	TestTrue(FString::Printf(TEXT("retour complet en 0,12 + 0,4 s : 3° (%.2f)"), M.Dispersion(Hanche, Fin + 0.53)), FMath::IsNearlyEqual(M.Dispersion(Hanche, Fin + 0.53), 3.f, 0.01f));

	// en visée (accroupi, pour ne pas être au premier tir précis) : +0,06° par tir, plafond 1,2°
	FHotPointModeleArme V;
	V.Prendre(TEXT("FUSIL_ASSAUT"));
	const FHotPointEtatTireur Visee = Etat(EA::Accroupi, true);
	T = 80.0;
	FHotPointResultatTir Dernier;
	for (int32 N = 1; N <= 30; ++N)
	{
		Dernier = V.Tirer(Visee, T, FVector::ForwardVector, 5);
		if (N == 11)
		{
			TestTrue(FString::Printf(TEXT("visée, tir 11 : (0,25 + 0,6) × 0,75 = 0,6375° (%.4f)"), Dernier.DispersionDeg), FMath::IsNearlyEqual(Dernier.DispersionDeg, 0.6375f, 0.01f));
		}
		T += Pas;
	}
	TestTrue(FString::Printf(TEXT("visée, plafond : (0,25 + 1,2) × 0,75 = 1,0875° (%.4f)"), Dernier.DispersionDeg), FMath::IsNearlyEqual(Dernier.DispersionDeg, 1.0875f, 0.01f));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeDelaisRecul, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.DelaisRecul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeDelaisRecul::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	FHotPointModeleArme M;
	M.Prendre(TEXT("FUSIL_ASSAUT"));
	TestEqual(TEXT("en sprint : tir impossible"), M.PeutTirer(Etat(EA::Sprint), 10.0), EHotPointRefusTir::Sprint);
	FHotPointEtatTireur Apres = Etat(EA::Course);
	Apres.SprintFiniDepuisS = 0.1f;
	TestEqual(TEXT("0,1 s après le sprint : trop tôt (0,21 s)"), M.PeutTirer(Apres, 10.0), EHotPointRefusTir::CourseVersTir);
	Apres.SprintFiniDepuisS = 0.25f;
	TestEqual(TEXT("0,25 s après le sprint : permis"), M.PeutTirer(Apres, 10.0), EHotPointRefusTir::Aucun);
	M.Tirer(Etat(EA::Immobile), 10.0, FVector::ForwardVector, 3);
	TestEqual(TEXT("0,05 s après un tir : plus vite que 9 tirs/s"), M.PeutTirer(Etat(EA::Immobile), 10.05), EHotPointRefusTir::Cadence);
	TestEqual(TEXT("0,111 s après : permis"), M.PeutTirer(Etat(EA::Immobile), 10.111), EHotPointRefusTir::Aucun);

	// le recul : celui d'Armes_Tir.csv (motif × 0,4°, hasard ± 7,5 %), réduit en visée (65 %)
	FHotPointLigneArmeTir Tir;
	HotPointArmesDonnees::TrouverTir(TEXT("FUSIL_ASSAUT"), Tir);
	FHotPointModeleArme R;
	R.Prendre(TEXT("FUSIL_ASSAUT"));
	FRotator Cumul = FRotator::ZeroRotator;
	double T = 20.0;
	for (int32 K = 0; K < 6; ++K)
	{
		const FHotPointResultatTir X = R.Tirer(Etat(EA::Immobile), T, FVector::ForwardVector, 11);
		const float Attendu = Tir.recul_vertical_deg * FHotPointMotifRecul::LireMotif(Tir.recul_motif_v, K, 1.f);
		TestTrue(FString::Printf(TEXT("recul du tir %d : %.3f° (table %.3f° ± 8 %%)"), K + 1, X.Recul.Pitch, Attendu), FMath::Abs(X.Recul.Pitch - Attendu) <= Attendu * 0.08f + 1e-4f);
		Cumul += X.Recul;
		T += 1.0 / 9.0;
	}
	FHotPointModeleArme RV;
	RV.Prendre(TEXT("FUSIL_ASSAUT"));
	const FHotPointResultatTir XV = RV.Tirer(Etat(EA::Accroupi, true), 30.0, FVector::ForwardVector, 11);
	TestTrue(FString::Printf(TEXT("recul en visée : %.3f° ≈ recul_vertical_deg × recul_visee_pct"), XV.Recul.Pitch), FMath::Abs(XV.Recul.Pitch - Tir.recul_vertical_deg * Tir.recul_visee_pct / 100.f) <= Tir.recul_vertical_deg * Tir.recul_visee_pct / 100.f * 0.08f + 1e-4f);
	// son retour : rien pendant le délai, puis recul_retour_pct (65 %) en recul_retour_s
	TestTrue(TEXT("retour : rien pendant le délai"), HotPointModeleArme::ReculRendu(TEXT("FUSIL_ASSAUT"), Cumul, Tir.recul_retour_delai_s * 0.9).IsNearlyZero());
	const FRotator Rendu = HotPointModeleArme::ReculRendu(TEXT("FUSIL_ASSAUT"), Cumul, Tir.recul_retour_delai_s + Tir.recul_retour_s);
	TestTrue(FString::Printf(TEXT("retour complet : 65 %% du recul (%.3f sur %.3f)"), Rendu.Pitch, Cumul.Pitch), FMath::IsNearlyEqual(Rendu.Pitch, Cumul.Pitch * 0.65f, Cumul.Pitch * 0.05f));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeMemeTirage, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.MemeTirage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeMemeTirage::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	// le joueur et le serveur, chacun sa copie ; 100 tirs avec des états et des heures variés : même trait au bit près
	FHotPointModeleArme Joueur;
	FHotPointModeleArme Serveur;
	Joueur.Prendre(TEXT("FUSIL_ASSAUT"));
	Serveur.Prendre(TEXT("FUSIL_ASSAUT"));
	FRandomStream Hasard(2024);
	const EA Allures[] = { EA::Immobile, EA::Marche, EA::Course, EA::Accroupi, EA::Air, EA::Glissade };
	double T = 5.0;
	int32 Egaux = 0;
	double EcartMax = 0.0;
	for (int32 I = 0; I < 100; ++I)
	{
		FHotPointEtatTireur E = Etat(Allures[Hasard.RandRange(0, 5)], Hasard.FRand() < 0.5f);
		E.ViseeDepuisS = Hasard.FRandRange(0.f, 0.5f);
		const FVector Visee = FHotPointVecteurExact(FRotator(Hasard.FRandRange(-20.f, 20.f), Hasard.FRandRange(-180.f, 180.f), 0.f).Vector()).Vecteur();
		T += Hasard.FRandRange(0.112f, 0.6f);
		const FHotPointResultatTir A = Joueur.Tirer(E, T, Visee, 777);
		const FHotPointResultatTir B = Serveur.Tirer(E, T, Visee, 777);
		const bool bEgal = A.Directions.Num() == B.Directions.Num() && A.Directions[0] == B.Directions[0] && A.Recul == B.Recul && A.DispersionDeg == B.DispersionDeg;
		Egaux += bEgal ? 1 : 0;
		EcartMax = FMath::Max(EcartMax, FVector::Dist(FVector(A.Directions[0]) * 1000.0, FVector(B.Directions[0]) * 1000.0));
	}
	TestEqual(TEXT("100 tirs : même trait, même recul, même dispersion"), Egaux, 100);
	TestTrue(FString::Printf(TEXT("écart d'impact au mur à 10 m : %.6f cm (attendu 0)"), EcartMax), EcartMax == 0.0);
	// un autre sel : d'autres traits (un tricheur ne peut pas prévoir le tirage sans le sel)
	FHotPointModeleArme Autre;
	Autre.Prendre(TEXT("FUSIL_ASSAUT"));
	FHotPointModeleArme Ref;
	Ref.Prendre(TEXT("FUSIL_ASSAUT"));
	const FHotPointResultatTir X = Ref.Tirer(Etat(EA::Course), 1.0, FVector::ForwardVector, 777);
	const FHotPointResultatTir Y = Autre.Tirer(Etat(EA::Course), 1.0, FVector::ForwardVector, 778);
	TestFalse(TEXT("un autre sel donne un autre trait"), X.Directions[0] == Y.Directions[0]);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
/** Un joueur honnête hors réseau : sa propre copie du modèle et un sel ; il tire et annonce ses tirs comme TirerLocal */
struct FJoueurHonnete
{
	FHotPointModeleArme Modele;
	FHotPointResultatTir Dernier;
	int32 Sel = 0;
	FName Arme;

	explicit FJoueurHonnete(int32 InSel, FName InArme = TEXT("FUSIL_ASSAUT")) : Sel(InSel), Arme(InArme) { Modele.Prendre(Arme); }

	FHotPointTirAnnonce Annonce(double Heure, const FHotPointEtatTireur& E, const FVector& Visee)
	{
		// la visée en trois flottants exacts, comme TirerLocal (le serveur refait le tir avec ces mêmes bits)
		const FVector Exacte = FHotPointVecteurExact(Visee.GetSafeNormal()).Vecteur();
		Modele.Prendre(Arme);
		Dernier = Modele.Tirer(E, Heure, Exacte, Sel);
		FHotPointTirAnnonce A;
		A.Arme = Arme;
		A.Numero = Dernier.Numero;
		A.HeureS = Heure;
		A.Etat = E;
		A.Visee = FHotPointVecteurExact(Exacte);
		A.Trait = FHotPointVecteurExact(Dernier.Directions[0]);
		return A;
	}
};

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeTricheur, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeTricheur::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
	if (!TestTrue(TEXT("tireur d'essai et son modèle"), C && C->GetSel() != 0))
	{
		return false;
	}
	TestFalse(TEXT("délais du modèle coupés par défaut (la cadence du pack reste seule)"), C->GetDelaisActifs());
	// ce que voit le serveur : immobile, à la hanche, visée droit devant
	Tireur->Etat = Etat(EA::Immobile);
	Tireur->Visee = FVector::ForwardVector;
	TArray<FHotPointResultatTir> Recus;
	C->OnTirServeur.AddLambda([&Recus](const FVector&, const FHotPointResultatTir& R) { Recus.Add(R); });
	FJoueurHonnete Joueur(C->GetSel());
	const auto Recevoir = [&W, C](double Maintenant, const FHotPointTirAnnonce& A)
	{
		W.Monde->TimeSeconds = Maintenant;
		return C->ServeurRecevoir(A);
	};

	// 1. un tir honnête
	const FHotPointTirAnnonce Honnete = Joueur.Annonce(100.0, Etat(EA::Immobile), FVector::ForwardVector);
	TestTrue(TEXT("tir honnête accepté"), Recevoir(100.0, Honnete));
	TestTrue(TEXT("… trait du serveur = trait du joueur, au bit près"), Recus.Num() == 1 && Recus[0].Directions[0] == Joueur.Dernier.Directions[0] && Recus[0].Recul == Joueur.Dernier.Recul);

	// 2. le numéro : rejoué, puis sauté (choisir d'avance une graine qui tire au centre)
	TestFalse(TEXT("tricheur : même numéro rejoué"), Recevoir(100.05, Honnete));
	TestEqual(TEXT("… refusé : numéro déjà vu"), C->GetDernierRefus(), EHotPointRefusTir::NumeroDejaVu);
	FHotPointTirAnnonce Saute = Honnete;
	Saute.Numero = Honnete.Numero + 5;
	Saute.HeureS = 100.1;
	TestFalse(TEXT("tricheur : numéro sauté"), Recevoir(100.1, Saute));
	TestEqual(TEXT("… refusé : numéro sauté"), C->GetDernierRefus(), EHotPointRefusTir::NumeroSaute);

	// 3. la visée : 20° (retard d'un joueur qui tourne vite) acceptée, 40° refusée
	TestTrue(TEXT("visée à 20° de celle du serveur : acceptée (30° au plus)"), Recevoir(100.6, Joueur.Annonce(100.6, Etat(EA::Immobile), FRotator(0.f, 20.f, 0.f).Vector())));
	TestTrue(TEXT("… le numéro sauté n'a rien consommé, et même trait qu'au joueur"), Recus.Num() == 2 && Recus.Last().Directions[0] == Joueur.Dernier.Directions[0]);
	TestFalse(TEXT("visée à 40° : refusée"), Recevoir(101.2, Joueur.Annonce(101.2, Etat(EA::Immobile), FRotator(0.f, 40.f, 0.f).Vector())));
	TestEqual(TEXT("… refusé : visée trop loin"), C->GetDernierRefus(), EHotPointRefusTir::ViseeTropLoin);
	// le tir refusé a consommé son numéro et compté dans la copie du serveur : le suivant, 0,2 s après (chaleur encore là), passe
	TestTrue(TEXT("après un refus, le tir suivant passe (le numéro refusé est consommé)"), Recevoir(101.4, Joueur.Annonce(101.4, Etat(EA::Immobile), FVector::ForwardVector)));
	TestTrue(TEXT("… même trait qu'au joueur : le tir refusé a chauffé l'arme du serveur comme celle du joueur"), Recus.Num() == 3 && Recus.Last().Directions[0] == Joueur.Dernier.Directions[0] && Recus.Last().DispersionDeg > 3.f);

	// 4. l'heure n'est jamais un motif de refus : hors de la fenêtre, le serveur prend la sienne
	TestTrue(TEXT("heure 1 s dans le futur : acceptée"), Recevoir(102.4, Joueur.Annonce(103.4, Etat(EA::Immobile), FVector::ForwardVector)));
	TestEqual(TEXT("… heure corrigée par le serveur"), C->GetNbHeuresCorrigees(), 1);
	TestTrue(TEXT("… bornée à maintenant + 0,125 s"), FMath::IsNearlyEqual(C->GetModeleServeur().DernierTirS, 102.525, 1e-6));
	TestTrue(TEXT("heure 1 s dans le passé, 0,1 s après : acceptée"), Recevoir(102.5, Joueur.Annonce(101.5, Etat(EA::Immobile), FVector::ForwardVector)));
	TestTrue(TEXT("… jamais avant le tir précédent : tir précédent + une cadence, borné à maintenant + 0,125 s"), FMath::IsNearlyEqual(C->GetModeleServeur().DernierTirS, 102.625, 1e-6));
	TestTrue(TEXT("heure 1 s dans le passé, plus tard : acceptée"), Recevoir(104.0, Joueur.Annonce(103.0, Etat(EA::Immobile), FVector::ForwardVector)));
	TestTrue(TEXT("… bornée à maintenant − 0,5 s"), FMath::IsNearlyEqual(C->GetModeleServeur().DernierTirS, 103.5, 1e-6));
	TestEqual(TEXT("… trois heures corrigées"), C->GetNbHeuresCorrigees(), 3);

	// 5. délais coupés (par défaut) : ni la cadence ni le sprint ne refusent
	TestTrue(TEXT("délais coupés : tir à 105,0 accepté"), Recevoir(105.0, Joueur.Annonce(105.0, Etat(EA::Immobile), FVector::ForwardVector)));
	TestTrue(TEXT("délais coupés : 0,02 s après (cadence doublée), accepté aussi"), Recevoir(105.02, Joueur.Annonce(105.02, Etat(EA::Immobile), FVector::ForwardVector)));
	Tireur->Etat = Etat(EA::Sprint);
	TestTrue(TEXT("délais coupés : en sprint, accepté"), Recevoir(105.6, Joueur.Annonce(105.6, Etat(EA::Sprint), FVector::ForwardVector)));

	// 6. « je suis immobile en visée » alors que le serveur le voit courir : son état n'est pas cru, le trait du serveur fait foi
	Tireur->Etat = Etat(EA::Course);
	const int32 Corriges = C->GetNbEtatsCorriges();
	const FHotPointTirAnnonce Menteur = Joueur.Annonce(106.6, Etat(EA::Immobile, true), FVector::ForwardVector);
	TestTrue(TEXT("tir du menteur traité"), Recevoir(106.6, Menteur));
	TestEqual(TEXT("… son état est remplacé par celui du serveur"), C->GetNbEtatsCorriges(), Corriges + 1);
	TestTrue(TEXT("… avec la dispersion de la course (9°)"), FMath::IsNearlyEqual(Recus.Last().DispersionDeg, 9.f, 0.5f));
	TestTrue(TEXT("… et son trait « droit » n'est pas celui retenu"), !(FVector(Recus.Last().Directions[0]) == Menteur.Trait.Vecteur()));

	// 7. « pas de dispersion » : il annonce un trait parfaitement droit ; le serveur tire quand même sa dispersion
	Tireur->Etat = Etat(EA::Marche);
	FHotPointTirAnnonce SansDispersion = Joueur.Annonce(107.6, Etat(EA::Marche), FVector::ForwardVector);
	SansDispersion.Trait = FHotPointVecteurExact(FVector::ForwardVector);
	const int32 TraitsAvant = C->GetNbTraitsCorriges();
	TestTrue(TEXT("tir sans dispersion traité"), Recevoir(107.6, SansDispersion));
	TestEqual(TEXT("… trait corrigé par le serveur"), C->GetNbTraitsCorriges(), TraitsAvant + 1);
	TestTrue(TEXT("… la balle part dans le cône du serveur, pas droit"), AngleSurMur(Recus.Last().Directions[0]) > 1e-3);

	// 8. une arme qu'il n'a pas en main ; le tir suivant passe quand même
	FHotPointTirAnnonce Autre = Joueur.Annonce(108.6, Etat(EA::Marche), FVector::ForwardVector);
	Autre.Arme = TEXT("FUSIL_PRECISION");
	TestFalse(TEXT("tricheur : arme pas en main"), Recevoir(108.6, Autre));
	TestEqual(TEXT("… refusé : arme"), C->GetDernierRefus(), EHotPointRefusTir::ArmeInconnue);
	TestTrue(TEXT("… et le tir suivant passe"), Recevoir(109.6, Joueur.Annonce(109.6, Etat(EA::Marche), FVector::ForwardVector)));

	// 9. valeurs illisibles : une visée NaN est refusée, une heure NaN est remplacée par celle du serveur
	FHotPointTirAnnonce ViseeNan = Joueur.Annonce(110.6, Etat(EA::Marche), FVector::ForwardVector);
	ViseeNan.Visee.X = std::numeric_limits<float>::quiet_NaN();
	TestFalse(TEXT("visée illisible : refusée"), Recevoir(110.6, ViseeNan));
	FHotPointTirAnnonce HeureNan = Joueur.Annonce(111.6, Etat(EA::Marche), FVector::ForwardVector);
	HeureNan.HeureS = std::numeric_limits<double>::quiet_NaN();
	TestTrue(TEXT("heure illisible : acceptée à l'heure du serveur"), Recevoir(111.6, HeureNan) && FMath::IsNearlyEqual(C->GetModeleServeur().DernierTirS, 111.6, 1e-6));

	TestEqual(TEXT("bilan : 13 tirs acceptés"), C->GetNbAcceptes(), 13);
	TestEqual(TEXT("bilan : 5 refusés, tous de tricheurs (rejoué, sauté, 40°, autre arme, visée illisible)"), C->GetNbRefus(), 5);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeHorloge, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Horloge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeHorloge::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	for (const bool bActifs : { false, true })
	{
		AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
		UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
		if (!TestTrue(TEXT("tireur d'essai et son modèle"), C && C->GetSel() != 0))
		{
			return false;
		}
		C->SetDelaisActifs(bActifs);
		Tireur->Etat = Etat(EA::Immobile);
		Tireur->Visee = FVector::ForwardVector;
		FJoueurHonnete Joueur(C->GetSel());
		// un joueur honnête dont l'horloge commune est fausse : +0,6 s pendant 5 tirs, puis −0,6 s pendant 5 tirs (un tir toutes les 0,15 s)
		int32 Acceptes = 0;
		double Maintenant = 500.0;
		for (int32 I = 0; I < 10; ++I)
		{
			const double Decalage = I < 5 ? 0.6 : -0.6;
			W.Monde->TimeSeconds = Maintenant;
			Acceptes += C->ServeurRecevoir(Joueur.Annonce(Maintenant + Decalage, Etat(EA::Immobile), FVector::ForwardVector)) ? 1 : 0;
			Maintenant += 0.15;
		}
		const TCHAR* Position = bActifs ? TEXT("délais actifs") : TEXT("délais coupés");
		TestEqual(FString::Printf(TEXT("%s : horloge du joueur à +0,6 s puis −0,6 s : 10 tirs sur 10 acceptés"), Position), Acceptes, 10);
		TestEqual(FString::Printf(TEXT("%s : … les 10 heures prises par le serveur"), Position), C->GetNbHeuresCorrigees(), 10);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeDelais, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Delais", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeDelais::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	for (const bool bActifs : { false, true })
	{
		AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
		UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
		if (!TestTrue(TEXT("tireur d'essai et son modèle"), C && C->GetSel() != 0))
		{
			return false;
		}
		C->SetDelaisActifs(bActifs);
		const TCHAR* Position = bActifs ? TEXT("délais actifs") : TEXT("délais coupés");
		const auto Dire = [Position](const TCHAR* Quoi) { return FString::Printf(TEXT("%s : %s"), Position, Quoi); };
		Tireur->Visee = FVector::ForwardVector;
		FHotPointResultatTir Res;
		EHotPointRefusTir Raison = EHotPointRefusTir::Aucun;

		// chez le joueur (ici l'hôte : TirerLocal passe directement au serveur)
		Tireur->Etat = Etat(EA::Immobile);
		W.Monde->TimeSeconds = 200.0;
		TestTrue(Dire(TEXT("premier tir local parti")), C->TirerLocal(Res, &Raison));
		W.Monde->TimeSeconds = 200.02;
		TestEqual(Dire(TEXT("tir local 0,02 s après le précédent : parti seulement si les délais sont coupés")), C->TirerLocal(Res, &Raison), !bActifs);
		TestEqual(Dire(TEXT("… raison")), Raison, bActifs ? EHotPointRefusTir::Cadence : EHotPointRefusTir::Aucun);
		Tireur->Etat = Etat(EA::Sprint);
		W.Monde->TimeSeconds = 201.0;
		TestEqual(Dire(TEXT("tir local en sprint : parti seulement si les délais sont coupés")), C->TirerLocal(Res, &Raison), !bActifs);
		TestEqual(Dire(TEXT("… raison")), Raison, bActifs ? EHotPointRefusTir::Sprint : EHotPointRefusTir::Aucun);
		FHotPointEtatTireur Apres = Etat(EA::Course);
		Apres.SprintFiniDepuisS = 0.1f;
		Tireur->Etat = Apres;
		W.Monde->TimeSeconds = 202.0;
		TestEqual(Dire(TEXT("tir local 0,1 s après le sprint : parti seulement si les délais sont coupés")), C->TirerLocal(Res, &Raison), !bActifs);
		TestEqual(Dire(TEXT("… raison")), Raison, bActifs ? EHotPointRefusTir::CourseVersTir : EHotPointRefusTir::Aucun);
		TestEqual(Dire(TEXT("aucun tir parti n'a été refusé par le serveur")), C->GetNbRefus(), 0);

		// chez le serveur : un client qui passe outre son propre contrôle et annonce directement
		uint32 Suivant = C->GetModeleLocal().Numero + 1;
		const auto Directe = [&Suivant](double Heure)
		{
			FHotPointTirAnnonce A;
			A.Arme = TEXT("FUSIL_ASSAUT");
			A.Numero = Suivant++;
			A.HeureS = Heure;
			A.Etat = Etat(EA::Immobile);
			A.Visee = FHotPointVecteurExact(FVector::ForwardVector);
			A.Trait = A.Visee;
			return A;
		};
		Tireur->Etat = Etat(EA::Immobile);
		W.Monde->TimeSeconds = 203.0;
		TestTrue(Dire(TEXT("serveur : tir à 203,0 accepté")), C->ServeurRecevoir(Directe(203.0)));
		W.Monde->TimeSeconds = 203.02;
		TestEqual(Dire(TEXT("serveur : 0,02 s après, accepté seulement si les délais sont coupés")), C->ServeurRecevoir(Directe(203.02)), !bActifs);
		if (bActifs)
		{
			TestEqual(Dire(TEXT("… refusé : cadence")), C->GetDernierRefus(), EHotPointRefusTir::Cadence);
		}
		W.Monde->TimeSeconds = 203.2;
		TestTrue(Dire(TEXT("serveur : le tir suivant, à la bonne cadence, passe")), C->ServeurRecevoir(Directe(203.2)));
		Tireur->Etat = Etat(EA::Sprint);
		W.Monde->TimeSeconds = 204.0;
		TestEqual(Dire(TEXT("serveur : un coureur en sprint qui se dit immobile, accepté seulement si les délais sont coupés")), C->ServeurRecevoir(Directe(204.0)), !bActifs);
		if (bActifs)
		{
			TestEqual(Dire(TEXT("… refusé : sprint (l'état du serveur fait foi)")), C->GetDernierRefus(), EHotPointRefusTir::Sprint);
		}
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeSansSel, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.SansSel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeSansSel::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
	if (!TestTrue(TEXT("tireur d'essai et son modèle"), C != nullptr))
	{
		return false;
	}
	Tireur->Etat = Etat(EA::Immobile);
	Tireur->Visee = FVector::ForwardVector;
	FHotPointResultatTir Res;
	EHotPointRefusTir Raison = EHotPointRefusTir::SelInconnu;

	// début de vie : le sel n'est pas encore arrivé chez le joueur
	C->EssaiViderSel();
	W.Monde->TimeSeconds = 300.0;
	TestTrue(TEXT("sans sel : TirerLocal tire quand même (vrai)"), C->TirerLocal(Res, &Raison));
	TestEqual(TEXT("… sans raison de refus"), Raison, EHotPointRefusTir::Aucun);
	TestEqual(TEXT("… et le serveur l'accepte"), C->GetNbAcceptes(), 1);

	// une arme absente de ModeleArme.csv : faux, rien n'est envoyé, aucun numéro consommé (le chemin du pack tire lui-même)
	Tireur->Arme = TEXT("ARME_HORS_MODELE");
	W.Monde->TimeSeconds = 301.0;
	TestFalse(TEXT("arme absente du modèle : TirerLocal rend faux"), C->TirerLocal(Res, &Raison));
	TestEqual(TEXT("… raison : arme inconnue"), Raison, EHotPointRefusTir::ArmeInconnue);
	TestEqual(TEXT("… rien n'est arrivé au serveur"), C->GetNbRefus() + C->GetNbAcceptes(), 1);
	Tireur->Arme = TEXT("FUSIL_ASSAUT");
	W.Monde->TimeSeconds = 302.0;
	TestTrue(TEXT("… le tir suivant au fusil part et passe (aucun numéro perdu)"), C->TirerLocal(Res, &Raison) && C->GetNbAcceptes() == 2 && C->GetNbRefus() == 0);

	// vu de deux machines : le joueur sans sel (graine provisoire), le serveur avec le vrai ; le trait du serveur fait foi
	AHotPointTireurEssai* Serveur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointTirModele* S = Serveur ? Serveur->Tir.Get() : nullptr;
	if (!TestTrue(TEXT("second tireur (le serveur)"), S && S->GetSel() != 0))
	{
		return false;
	}
	Serveur->Etat = Etat(EA::Marche);
	Serveur->Visee = FVector::ForwardVector;
	FJoueurHonnete SansSel(0);
	W.Monde->TimeSeconds = 400.0;
	TestTrue(TEXT("joueur sans sel : son tir est accepté"), S->ServeurRecevoir(SansSel.Annonce(400.0, Etat(EA::Marche), FVector::ForwardVector)));
	TestEqual(TEXT("… son trait (graine provisoire) est remplacé par celui du serveur"), S->GetNbTraitsCorriges(), 1);
	W.Monde->TimeSeconds = 400.5;
	TestTrue(TEXT("… et le suivant aussi est accepté"), S->ServeurRecevoir(SansSel.Annonce(400.5, Etat(EA::Marche), FVector::ForwardVector)));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeChangementArme, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.ChangementArme", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeChangementArme::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	ACharacter* Perso = W.Monde->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("un personnage d'Unreal"), Perso))
	{
		return false;
	}
	UHotPointTireurPersonnage::FFournisseurs& F = UHotPointTireurPersonnage::Fournisseurs();
	const UHotPointTireurPersonnage::FFournisseurs Avant = F;
	F = UHotPointTireurPersonnage::FFournisseurs(); // sans crochet : l'arme par défaut du tireur
	UHotPointTireurPersonnage* T = NewObject<UHotPointTireurPersonnage>(Perso, TEXT("TireurPersonnage"));
	T->RegisterComponent();
	UHotPointTirModele* M = NewObject<UHotPointTirModele>(Perso, TEXT("TirModele"));
	M->RegisterComponent();
	if (!TestTrue(TEXT("le modèle et son sel"), M->GetSel() != 0))
	{
		F = Avant;
		return false;
	}
	// le serveur voit le pistolet, puis le fusil à 10,2 ; le joueur tire encore au pistolet à 10,3 (il ne voit pas encore le changement)
	FJoueurHonnete Pistolet(M->GetSel(), TEXT("PISTOLET"));
	T->ArmeParDefaut = TEXT("PISTOLET");
	W.Monde->TimeSeconds = 10.0;
	T->Suivre();
	TestTrue(TEXT("pistolet en main : tir accepté"), M->ServeurRecevoir(Pistolet.Annonce(10.0, Etat(EA::Immobile), FVector::ForwardVector)));
	T->ArmeParDefaut = TEXT("FUSIL_ASSAUT");
	W.Monde->TimeSeconds = 10.2;
	T->Suivre();
	W.Monde->TimeSeconds = 10.3;
	TestTrue(TEXT("changement d'arme vu par le serveur 0,1 s avant : le dernier tir du pistolet est accepté"), M->ServeurRecevoir(Pistolet.Annonce(10.3, Etat(EA::Immobile), FVector::ForwardVector)));
	TestTrue(TEXT("… refait avec le pistolet (sa dispersion, pas celle du fusil)"), M->GetModeleServeur().Arme == FName(TEXT("PISTOLET")));
	W.Monde->TimeSeconds = 11.0;
	TestFalse(TEXT("0,8 s après le changement : le pistolet est refusé"), M->ServeurRecevoir(Pistolet.Annonce(11.0, Etat(EA::Immobile), FVector::ForwardVector)));
	TestEqual(TEXT("… refusé : arme"), M->GetDernierRefus(), EHotPointRefusTir::ArmeInconnue);
	// changement vu par le serveur dans la même image que le tir (avant son suivi) : l'arme du dernier suivi reste acceptée
	FJoueurHonnete Fusil(M->GetSel());
	Fusil.Modele.Numero = Pistolet.Modele.Numero; // la même suite de numéros chez le joueur (une seule copie du modèle chez lui)
	T->ArmeParDefaut = TEXT("MITRAILLETTE");
	W.Monde->TimeSeconds = 11.5;
	TestTrue(TEXT("changement pas encore suivi : le fusil (arme du dernier suivi) est accepté"), M->ServeurRecevoir(Fusil.Annonce(11.5, Etat(EA::Immobile), FVector::ForwardVector)));
	F = Avant;
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeOeil, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Oeil", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeOeil::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	const FHotPointBornesOeil& B = HotPointModeleArme::BornesOeil();
	TestTrue(TEXT("table de l'œil lue : 50 cm devant, 450 derrière, 150 de côté"), B.AvantMaxCm == 50.f && B.ArriereMaxCm == 450.f && B.CoteMaxCm == 150.f);
	const FVector Tete(1000.0, 2000.0, 160.0);
	const FVector V = FVector::ForwardVector;
	FVector Sortie;

	// la fonction seule
	TestFalse(TEXT("œil à la tête (première personne) : gardé"), HotPointModeleArme::BornerOeil(Tete, Tete, V, 0.0, Sortie));
	const FVector Camera = Tete - V * 300.0 + FVector(0.0, 60.0, 0.0);
	TestFalse(TEXT("caméra honnête à la troisième personne (3 m derrière, 60 cm de côté) : gardée"), HotPointModeleArme::BornerOeil(Camera, Tete, V, 0.0, Sortie));
	TestTrue(TEXT("… au même endroit"), Sortie.Equals(Camera, 0.01));
	TestTrue(TEXT("œil 10 m devant (à côté de la cible) : ramené"), HotPointModeleArme::BornerOeil(Tete + V * 1000.0, Tete, V, 0.0, Sortie));
	TestTrue(TEXT("… à 50 cm devant la tête"), Sortie.Equals(Tete + V * 50.0, 0.01));
	TestTrue(TEXT("œil 4 m sur le côté (derrière un coin) : ramené"), HotPointModeleArme::BornerOeil(Tete + FVector(0.0, 400.0, 0.0), Tete, V, 0.0, Sortie));
	TestTrue(TEXT("… à 150 cm de côté"), Sortie.Equals(Tete + FVector(0.0, 150.0, 0.0), 0.01));
	TestTrue(TEXT("œil 10 m derrière : ramené"), HotPointModeleArme::BornerOeil(Tete - V * 1000.0, Tete, V, 0.0, Sortie));
	TestTrue(TEXT("… à 450 cm derrière"), Sortie.Equals(Tete - V * 450.0, 0.01));
	TestFalse(TEXT("coureur (marge de mouvement 120 cm) : 1,5 m devant gardé"), HotPointModeleArme::BornerOeil(Tete + V * 150.0, Tete, V, 120.0, Sortie));
	TestTrue(TEXT("… mais 2 m devant ramené à 1,7 m"), HotPointModeleArme::BornerOeil(Tete + V * 200.0, Tete, V, 120.0, Sortie) && Sortie.Equals(Tete + V * 170.0, 0.01));
	const FVector V45 = FRotator(0.f, 45.f, 0.f).Vector();
	TestFalse(TEXT("visée à 45° : la caméra 3 m derrière le long de cette visée est gardée (la zone suit la visée)"), HotPointModeleArme::BornerOeil(Tete - V45 * 300.0, Tete, V45, 0.0, Sortie));
	const FVector Illisible(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0);
	TestTrue(TEXT("œil illisible : la tête"), HotPointModeleArme::BornerOeil(Illisible, Tete, V, 0.0, Sortie) && Sortie.Equals(Tete));

	// le composant : le serveur borne l'œil annoncé, sans jamais refuser le tir
	HotPointModeleArmeEssai::FMondeArme W;
	AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
	if (!TestTrue(TEXT("tireur d'essai et son modèle"), C && C->GetSel() != 0))
	{
		return false;
	}
	Tireur->Etat = Etat(EA::Immobile);
	Tireur->Visee = V;
	Tireur->Oeil = Tete; // la tête que voit le serveur
	TArray<FVector> Oeils;
	C->OnTirServeur.AddLambda([&Oeils](const FVector& O, const FHotPointResultatTir&) { Oeils.Add(O); });
	FJoueurHonnete Joueur(C->GetSel());
	const auto Tirer = [&W, &Joueur, C](double Heure, const FVector& OeilAnnonce)
	{
		FHotPointTirAnnonce A = Joueur.Annonce(Heure, Etat(EA::Immobile), FVector::ForwardVector);
		A.Oeil = FHotPointVecteurExact(OeilAnnonce);
		W.Monde->TimeSeconds = Heure;
		return C->ServeurRecevoir(A);
	};
	TestTrue(TEXT("caméra honnête : tir accepté"), Tirer(100.0, Camera));
	TestTrue(TEXT("… œil gardé, aucun œil corrigé"), Oeils.Num() == 1 && Oeils[0].Equals(Camera, 0.1) && C->GetNbOeilsCorriges() == 0);
	TestTrue(TEXT("tricheur : œil annoncé 10 m devant, tir accepté (jamais un refus)"), Tirer(101.0, Tete + V * 1000.0));
	TestTrue(TEXT("… mais il part à 50 cm devant la tête"), Oeils.Num() == 2 && Oeils[1].Equals(Tete + V * 50.0, 0.1) && C->GetNbOeilsCorriges() == 1);
	Tireur->Vitesse = FVector(600.0, 0.0, 0.0);
	TestTrue(TEXT("coureur à 6 m/s (sans ping : marge 0,6 m) : 1 m devant, tir accepté"), Tirer(102.0, Tete + V * 100.0));
	TestTrue(TEXT("… œil gardé"), Oeils.Num() == 3 && Oeils[2].Equals(Tete + V * 100.0, 0.1) && C->GetNbOeilsCorriges() == 1);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmePersonnage, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.Personnage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmePersonnage::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	ACharacter* Perso = W.Monde->SpawnActor<ACharacter>();
	if (!TestNotNull(TEXT("un personnage d'Unreal"), Perso))
	{
		return false;
	}
	// Une partie PIE précédente peut avoir installé les fournisseurs du jeu pour tout le processus.
	// Isoler le cas sans crochet dès la création, puis restituer les fournisseurs à la sortie.
	using FFournisseurs = UHotPointTireurPersonnage::FFournisseurs;
	FFournisseurs& F = UHotPointTireurPersonnage::Fournisseurs();
	TGuardValue<FFournisseurs> Garde(F, FFournisseurs{});
	// les deux composants, posés comme le ferait le serveur sur le personnage du pack
	UHotPointTireurPersonnage* T = NewObject<UHotPointTireurPersonnage>(Perso, TEXT("TireurPersonnage"));
	T->RegisterComponent();
	UHotPointTirModele* M = NewObject<UHotPointTirModele>(Perso, TEXT("TirModele"));
	M->RegisterComponent();
	TestTrue(TEXT("le modèle trouve le tireur dans un composant du personnage"), M->Tireur() == static_cast<const IHotPointTireur*>(T));
	// sans crochet : l'arme par défaut, immobile, ni visée ni sprint
	T->ArmeParDefaut = TEXT("PISTOLET");
	T->Suivre();
	TestEqual(TEXT("sans crochet : arme par défaut"), T->DonnerArmeEnMain(), FName(TEXT("PISTOLET")));
	TestFalse(TEXT("pas en visée"), T->DonnerEtatTireur().bVisee);
	// les crochets du personnage (ce que poserait HotPointJoueurPack.cpp) ; retirés à la fin de l'essai
	bool bVisee = false;
	bool bSprint = true;
	F.Arme = [](const APawn*) { return FName(TEXT("FUSIL_ASSAUT")); };
	F.Visee = [&bVisee](const APawn*) { return bVisee; };
	F.Sprint = [&bSprint](const APawn*) { return bSprint; };
	W.Monde->TimeSeconds = 10.0;
	T->Suivre();
	TestEqual(TEXT("crochet : arme en main"), T->DonnerArmeEnMain(), FName(TEXT("FUSIL_ASSAUT")));
	TestEqual(TEXT("crochet : en sprint (aucun délai de sprint fini)"), T->DonnerEtatTireur().SprintFiniDepuisS, 0.f);
	bSprint = false;
	bVisee = true;
	W.Monde->TimeSeconds = 10.1;
	T->Suivre();
	W.Monde->TimeSeconds = 10.2;
	const FHotPointEtatTireur E = T->DonnerEtatTireur();
	TestTrue(FString::Printf(TEXT("sprint fini depuis 0,1 s (%.3f)"), E.SprintFiniDepuisS), FMath::IsNearlyEqual(E.SprintFiniDepuisS, 0.1f, 1e-3f));
	TestTrue(FString::Printf(TEXT("en visée depuis 0,1 s (%.3f)"), E.ViseeDepuisS), E.bVisee && FMath::IsNearlyEqual(E.ViseeDepuisS, 0.1f, 1e-3f));
	TestTrue(FString::Printf(TEXT("le réticule suit le modèle : mise en joue en cours, plus ouvert que la visée complète (%.3f°)"), M->ReticuleDeg()), M->ReticuleDeg() > 0.25f);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
// Livraison 2 : mise en joue, course → tir, recul cumulé, mesurés contre la table (± 5 %)
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeMiseEnJoue, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.MiseEnJoue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeMiseEnJoue::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	for (const TCHAR* Arme : { TEXT("FUSIL_ASSAUT"), TEXT("PISTOLET") })
	{
		FHotPointLigneArmeTir Tir;
		FHotPointLigneModeleArme L;
		HotPointArmesDonnees::TrouverTir(Arme, Tir);
		HotPointModeleArme::Ligne(Arme, L);
		FHotPointModeleArme M;
		M.Prendre(Arme);
		// en marchant (pas de premier tir précis) : le temps pour que la dispersion atteigne celle de la visée complète
		FHotPointEtatTireur E = Etat(EA::Marche, true);
		const float Cible = L.DispersionViseeDeg * L.MultMarche;
		float Mesure = -1.f;
		for (float T = 0.f; T <= 1.f; T += 0.005f)
		{
			E.ViseeDepuisS = T;
			if (M.Dispersion(E, 10.0) <= Cible + 1e-4f)
			{
				Mesure = T;
				break;
			}
		}
		TestTrue(FString::Printf(TEXT("%s : mise en joue mesurée %.3f s, table %.3f s (± 5 %%)"), Arme, Mesure, Tir.visee_duree_s),
			Mesure >= 0.f && FMath::Abs(Mesure - Tir.visee_duree_s) <= Tir.visee_duree_s * 0.05f + 0.005f);
		// et à mi-chemin, la dispersion est à mi-chemin entre la hanche et la visée
		E.ViseeDepuisS = Tir.visee_duree_s * 0.5f;
		const float Milieu = (L.DispersionHancheDeg + L.DispersionViseeDeg) * 0.5f * L.MultMarche;
		TestTrue(FString::Printf(TEXT("%s : à mi-mise en joue %.3f° (attendu %.3f°)"), Arme, M.Dispersion(E, 10.0), Milieu), FMath::IsNearlyEqual(M.Dispersion(E, 10.0), Milieu, Milieu * 0.01f));
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeCourseVersTir, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.CourseVersTir", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeCourseVersTir::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	for (const TCHAR* Arme : { TEXT("FUSIL_ASSAUT"), TEXT("PISTOLET") })
	{
		FHotPointLigneModeleArme L;
		HotPointModeleArme::Ligne(Arme, L);
		FHotPointModeleArme M;
		M.Prendre(Arme);
		TestEqual(FString::Printf(TEXT("%s : en sprint, pas de tir"), Arme), M.PeutTirer(Etat(EA::Sprint), 10.0), EHotPointRefusTir::Sprint);
		FHotPointEtatTireur E = Etat(EA::Course);
		float Mesure = -1.f;
		for (float T = 0.f; T <= 1.f; T += 0.005f)
		{
			E.SprintFiniDepuisS = T;
			if (M.PeutTirer(E, 10.0) == EHotPointRefusTir::Aucun)
			{
				Mesure = T;
				break;
			}
		}
		TestTrue(FString::Printf(TEXT("%s : premier tir permis %.3f s après le sprint, table %.3f s (± 5 %%)"), Arme, Mesure, L.CourseVersTirS),
			Mesure >= 0.f && FMath::Abs(Mesure - L.CourseVersTirS) <= L.CourseVersTirS * 0.05f + 0.005f);
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ArmeReculCumule, FHotPointModeleArmeTest, "HotPoint.TR1.ModeleArme.ReculCumule", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ArmeReculCumule::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	for (const TCHAR* Arme : { TEXT("FUSIL_ASSAUT"), TEXT("PISTOLET") })
	{
		FHotPointLigneArmeTir Tir;
		FHotPointLigneArme Jeu;
		FHotPointLigneModeleArme L;
		HotPointArmesDonnees::TrouverTir(Arme, Tir);
		HotPointTablesJeu::TrouverArme(Arme, Jeu);
		HotPointModeleArme::Ligne(Arme, L);
		FHotPointModeleArme M;
		M.Prendre(Arme);
		// 10 tirs à la cadence de l'arme : recul cumulé = somme des coups de la table (motif), le hasard (± 7,5 %) se compense
		double T = 40.0;
		const double Pas = 1.0 / FMath::Max(0.1f, Jeu.cadence_par_s);
		FRotator Cumul = FRotator::ZeroRotator;
		float Table = 0.f;
		for (int32 K = 0; K < 10; ++K)
		{
			Cumul += M.Tirer(Etat(EA::Immobile), T, FVector::ForwardVector, 4242).Recul;
			const int32 Rang = Pas <= Tir.recul_retour_delai_s ? K : 0; // au-delà du délai, le motif repart du début à chaque tir
			Table += Tir.recul_vertical_deg * FHotPointMotifRecul::LireMotif(Tir.recul_motif_v, Rang, 1.f);
			T += Pas;
		}
		TestTrue(FString::Printf(TEXT("%s : recul cumulé sur 10 tirs %.3f°, table %.3f° (± 5 %%)"), Arme, Cumul.Pitch, Table), FMath::Abs(Cumul.Pitch - Table) <= Table * 0.05f);
		// le retour : recul_retour_pct du recul, après le délai et la durée de retour de la table
		const FRotator Rendu = HotPointModeleArme::ReculRendu(Arme, Cumul, Tir.recul_retour_delai_s + Tir.recul_retour_s);
		TestTrue(FString::Printf(TEXT("%s : retour %.1f %% du recul (table %.0f %%)"), Arme, 100.f * Rendu.Pitch / FMath::Max(1e-4f, Cumul.Pitch), L.ReculRetourPct),
			FMath::IsNearlyEqual(Rendu.Pitch / FMath::Max(1e-4f, Cumul.Pitch), L.ReculRetourPct / 100.f, 0.01f));
	}
	return true;
}

} // namespace HotPointTR1ArmeEssai

#endif
