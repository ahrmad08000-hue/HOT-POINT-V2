// T132 « le tir » du GDD maître §9 (fiche TASKS/T132-tir.md) : HotPoint.T132.Degats, .Reglages, .GesteNet, .Recompenses.
// Règles et tables seules, sans monde. Le tir en jeu : T03, T05b, T05c, TR1 ; le réseau (serveur dédié + 2 clients) : Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Data/HotPointTablesJeu.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointTete.h"

namespace HotPointT132
{
	const TCHAR* Armes[] = { TEXT("PISTOLET"), TEXT("PISTOLET_LOURD"), TEXT("MITRAILLETTE"), TEXT("FUSIL_ASSAUT"), TEXT("MITRAILLEUSE"), TEXT("FUSIL_POMPE"), TEXT("FUSIL_PRECISION") };
}

// Les dégâts des joueurs (GDD maître §9), ceux des IA (inchangés), et rien qui tue d'une balle au corps
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT132DegatsTest, "HotPoint.T132.Degats", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT132DegatsTest::RunTest(const FString& Parameters)
{
	// arme, dégâts d'un joueur, dégâts d'une IA, balles pour abattre 100 de santé sans gilet
	const struct { const TCHAR* Arme; float Joueur; float Ia; int32 Balles; } Cas[] = {
		{ TEXT("PISTOLET"), 34.f, 12.f, 3 }, { TEXT("PISTOLET_LOURD"), 55.f, 30.f, 2 }, { TEXT("MITRAILLETTE"), 20.f, 7.f, 5 },
		{ TEXT("FUSIL_ASSAUT"), 25.f, 10.f, 4 }, { TEXT("MITRAILLEUSE"), 22.f, 9.f, 5 }, { TEXT("FUSIL_PRECISION"), 80.f, 55.f, 2 } };
	for (const auto& C : Cas)
	{
		FHotPointLigneArme L;
		if (!TestTrue(FString::Printf(TEXT("%s dans Armes.csv"), C.Arme), HotPointTablesJeu::TrouverArme(C.Arme, L)))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s : dégâts d'un joueur"), C.Arme), L.DegatsDe(false), C.Joueur);
		TestEqual(FString::Printf(TEXT("%s : dégâts d'une IA"), C.Arme), L.DegatsDe(true), C.Ia);
		TestEqual(FString::Printf(TEXT("%s : balles pour abattre"), C.Arme), FMath::CeilToInt(100.f / L.degats), C.Balles);
	}
	FHotPointLigneArme Pompe, Precision;
	if (TestTrue(TEXT("pompe et précision"), HotPointTablesJeu::TrouverArme(TEXT("FUSIL_POMPE"), Pompe) && HotPointTablesJeu::TrouverArme(TEXT("FUSIL_PRECISION"), Precision)))
	{
		TestTrue(TEXT("fusil à pompe de près : les 8 plombs abattent d'un coup"), 8.f * Pompe.degats >= 100.f);
		TestTrue(TEXT("fusil de précision : un tir à la tête abat, deux au corps"), Precision.degats < 100.f && Precision.degats * FHotPointTete::Multiplicateur(TEXT("FUSIL_PRECISION")) >= 100.f);
	}
	// aucun accessoire ne fait tomber d'une balle au corps (le fusil à pompe excepté, qui en a huit)
	TArray<TMap<FString, FString>> Mods;
	TestTrue(TEXT("Mods.csv lu"), HotPointUI::LireCsv(TEXT("Data/Mods.csv"), Mods) && Mods.Num() > 0);
	for (const TCHAR* Nom : HotPointT132::Armes)
	{
		FHotPointLigneArme L;
		if (FString(Nom) == TEXT("FUSIL_POMPE") || !HotPointTablesJeu::TrouverArme(Nom, L))
		{
			continue;
		}
		for (const TMap<FString, FString>& M : Mods)
		{
			TestTrue(FString::Printf(TEXT("%s avec %s : pas d'un coup au corps"), Nom, *HotPointUI::Chaine(M, TEXT("Name"))),
				L.degats * (1.f + HotPointUI::Nombre(M, TEXT("degats_pct")) / 100.f) < 100.f);
		}
	}
	return true;
}

// Les réglages de sensation du GDD maître §9 : visée en 0,2 s, course puis tir en 0,15 s
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT132ReglagesTest, "HotPoint.T132.Reglages", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT132ReglagesTest::RunTest(const FString& Parameters)
{
	HotPointModeleArme::Recharger();
	for (const TCHAR* Nom : HotPointT132::Armes)
	{
		FHotPointLigneArmeTir Tir;
		FHotPointLigneModeleArme Modele;
		if (TestTrue(FString::Printf(TEXT("%s : réglages de tir"), Nom), HotPointArmesDonnees::TrouverTir(Nom, Tir) && HotPointModeleArme::Ligne(Nom, Modele)))
		{
			TestTrue(FString::Printf(TEXT("%s : visée en 0,2 s au plus (%.2f)"), Nom, Tir.visee_duree_s), Tir.visee_duree_s > 0.f && Tir.visee_duree_s <= 0.2001f);
			TestTrue(FString::Printf(TEXT("%s : course puis tir en 0,15 s au plus (%.2f)"), Nom, Modele.CourseVersTirS), Modele.CourseVersTirS > 0.f && Modele.CourseVersTirS <= 0.1501f);
			TestTrue(FString::Printf(TEXT("%s : pas de tir en pleine course"), Nom), !Modele.bTirEnSprint);
		}
	}
	return true;
}

// Le geste net au rechargement (GDD doc 22, T114) : fenêtres exactes, même résultat avec 100 ms de retard, heure truquée refusée
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT132GesteNetTest, "HotPoint.T132.GesteNet", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT132GesteNetTest::RunTest(const FString& Parameters)
{
	const auto Recharge = [this]()
	{
		FHotPointRegistreMunitions R;
		R.Donner(TEXT("LEGER"), 36);
		R.DonnerArme(TEXT("PISTOLET"), 0);
		TestTrue(TEXT("la recharge commence"), R.DemanderRecharge(TEXT("PISTOLET"), 100.0) == EHotPointRefusMunitions::Aucun);
		return R;
	};
	const FHotPointRegistreMunitions Temoin = Recharge();
	const double Duree = Temoin.FinRechargeS - 100.0;
	for (int32 I = 0; I < 20; ++I)
	{
		const FHotPointRegistreMunitions R = Recharge();
		const double Part = (R.ClicRechargeS - 100.0) / Duree;
		TestTrue(TEXT("le clic tombe vers 40 % de la recharge, à 80 ms près"), FMath::Abs(R.ClicRechargeS - 100.0 - 0.4 * Duree) <= 0.0801);
		TestTrue(TEXT("toute la fenêtre est avant la fin"), R.ClicRechargeS + 0.4 < R.FinRechargeS && Part > 0.0);
	}
	const auto Juge = [](double Apres) { return FHotPointRegistreMunitions::JugerGeste(50.0 + Apres, 50.0); };
	TestEqual(TEXT("clic + 0,25 s : parfait"), Juge(0.25), 2);
	TestEqual(TEXT("clic + 0,29 s : parfait (fenêtre de 100 ms)"), Juge(0.299), 2);
	TestEqual(TEXT("clic + 0,31 s : bien"), Juge(0.31), 1);
	TestEqual(TEXT("clic + 0,11 s : bien (fenêtre de 300 ms)"), Juge(0.11), 1);
	TestEqual(TEXT("clic + 0,09 s : raté"), Juge(0.09), 0);
	TestEqual(TEXT("clic + 0,41 s : raté"), Juge(0.41), 0);

	// parfait : le temps restant divisé par trois, que le serveur reçoive l'appui tout de suite ou 100 ms après
	double Restants[2] = { 0.0, 0.0 };
	for (int32 I = 0; I < 2; ++I)
	{
		FHotPointRegistreMunitions R = Recharge();
		const double Appui = R.ClicRechargeS + 0.25;
		const double Avant = R.FinRechargeS - Appui;
		TestEqual(TEXT("appui parfait"), R.GesteRecharge(Appui, Appui + (I == 0 ? 0.0 : 0.1)), 2);
		Restants[I] = (R.FinRechargeS - Appui) / Avant;
	}
	TestTrue(TEXT("parfait : temps restant ÷ 3"), FMath::IsNearlyEqual(Restants[0], 0.333, 0.002));
	TestTrue(TEXT("même résultat à 0 et 100 ms de retard"), FMath::IsNearlyEqual(Restants[0], Restants[1], 1e-6));

	FHotPointRegistreMunitions R = Recharge();
	const double Fin = R.FinRechargeS;
	TestEqual(TEXT("appui bien avant le clic : ignoré"), R.GesteRecharge(R.ClicRechargeS - 0.4, R.ClicRechargeS - 0.4), -1);
	TestEqual(TEXT("heure dans le futur : refusée"), R.GesteRecharge(R.ClicRechargeS + 0.25, R.ClicRechargeS - 0.2), -1);
	TestEqual(TEXT("heure vieille d'une seconde : refusée"), R.GesteRecharge(R.ClicRechargeS + 0.25, R.ClicRechargeS + 1.25), -1);
	TestEqual(TEXT("les refus laissent l'essai libre et la recharge intacte ; raté : normal"), R.GesteRecharge(R.ClicRechargeS + 0.05, R.ClicRechargeS + 0.05), 0);
	TestTrue(TEXT("raté : la recharge ne change pas"), R.FinRechargeS == Fin);
	TestEqual(TEXT("un seul essai : le deuxième appui ne fait rien"), R.GesteRecharge(R.ClicRechargeS + 0.25, R.ClicRechargeS + 0.25), -1);
	return true;
}

// « Un mort vaut moins qu'une arrestation » (GDD maître §9) : abattre ne rapporte rien, arrêter rapporte
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT132RecompensesTest, "HotPoint.T132.Recompenses", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT132RecompensesTest::RunTest(const FString& Parameters)
{
	TArray<TMap<FString, FString>> Xp;
	TArray<TMap<FString, FString>> Argent;
	TestTrue(TEXT("tables lues"), HotPointUI::LireCsv(TEXT("Data/Experience.csv"), Xp) && HotPointUI::LireCsv(TEXT("Data/Economie/Regles.csv"), Argent));
	float XpTir = -1.f;
	float XpArrestation = 0.f;
	float Prime = 0.f;
	for (const TMap<FString, FString>& L : Xp)
	{
		if (HotPointUI::Chaine(L, TEXT("Name")) == TEXT("TIR")) { XpTir = HotPointUI::Nombre(L, TEXT("xp")); }
		if (HotPointUI::Chaine(L, TEXT("Name")) == TEXT("ARRESTATION")) { XpArrestation = HotPointUI::Nombre(L, TEXT("xp")); }
	}
	for (const TMap<FString, FString>& L : Argent)
	{
		if (HotPointUI::Chaine(L, TEXT("Name")) == TEXT("police_prime_arrestation")) { Prime = HotPointUI::Nombre(L, TEXT("valeur")); }
	}
	TestEqual(TEXT("tirer, mettre à terre, tuer : 0 XP"), XpTir, 0.f);
	TestTrue(TEXT("une arrestation rapporte de l'XP et de l'argent"), XpArrestation > 0.f && Prime > 0.f);
	return true;
}

#endif
