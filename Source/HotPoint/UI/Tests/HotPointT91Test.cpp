// Essais de la révélation par le niveau (T91, fiche TASKS/T91-revelation.md).
//   HotPoint.T91.Table   : la table tient debout, et ses niveaux sont ceux de la boutique et de la progression.
//   HotPoint.T91.Astuces : chaque erreur que l'écran annonce a son astuce ; un débutant n'en voit qu'une.
// L'écran du voleur au niveau 1 puis 3, en réseau : HotPoint.TR1.Partie.Reseau.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "UI/HotPointEntreePartie.h"
#include "UI/HotPointRevelation.h"
#include "UI/HotPointTextes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT91Table, "HotPoint.T91.Table", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT91Table::RunTest(const FString&)
{
	HotPointRevelation::Recharger();
	TArray<FString> Erreurs;
	HotPointRevelation::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	TestEqual(TEXT("24 lignes et 7 introductions du document 22"), HotPointRevelation::Lignes().Num(), 31);
	TestTrue(TEXT("Les attaques sont annoncées dès le premier niveau"), HotPointRevelation::Ouvert(TEXT("DANGER_ANNONCE"), 1));
	for (const TCHAR* Cle : { TEXT("VIE"), TEXT("MUNITIONS"), TEXT("CHALEUR"), TEXT("BOUSSOLE"), TEXT("MINI_CARTE"), TEXT("CROCHETER") })
	{
		TestTrue(FString::Printf(TEXT("%s dès le niveau 1"), Cle), HotPointRevelation::Ouvert(FName(Cle), 1));
	}
	TestFalse(TEXT("niveau 2 : pas encore ce qui me trahit"), HotPointRevelation::Ouvert(TEXT("REPERE_CAUSE"), 2));
	TestTrue(TEXT("niveau 3 : ce qui me trahit"), HotPointRevelation::Ouvert(TEXT("REPERE_CAUSE"), 3));
	TestFalse(TEXT("policier fermé au niveau 11"), HotPointRevelation::Ouvert(TEXT("POLICIER"), 11));
	TestTrue(TEXT("policier ouvert au niveau 12"), HotPointRevelation::Ouvert(TEXT("POLICIER"), 12));
	TestFalse(TEXT("pas construit : jamais montré, même au niveau 100"), HotPointRevelation::Ouvert(TEXT("RADAR"), 100));
	TestFalse(TEXT("clé inconnue : fermée"), HotPointRevelation::Ouvert(TEXT("N_EXISTE_PAS"), 100));
	TestEqual(TEXT("sans profil : niveau 1"), HotPointRevelation::NiveauVu(nullptr), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT91Astuces, "HotPoint.T91.Astuces", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT91Astuces::RunTest(const FString&)
{
	using namespace HotPointEntree;
	const TArray<FAstuce> Astuces = LireAstuces();
	TArray<TMap<FString, FString>> Fil;
	TestTrue(TEXT("table des sources lue"), HotPointUI::LireCsv(TEXT("Data/Interface/FilCentral.csv"), Fil));
	TArray<FName> Attendues = { TEXT("PREMIERE"), TEXT("VIE_PERDUE"), TEXT("BOUCLAGE"), TEXT("VOITURE_SAISIE") };
	TSet<FName> Muettes;
	for (const TMap<FString, FString>& L : Fil)
	{
		// sans texte pour le voleur (alarme silencieuse) : son écran ne le dit pas, l'astuce non plus
		const FName Source(*L.FindRef(TEXT("Name")));
		if (HotPointUI::Chaine(L, TEXT("voleur")).IsEmpty()) { Muettes.Add(Source); }
		else { Attendues.Add(Source); }
	}
	for (const FName E : Attendues)
	{
		const int32 I = AstuceDErreur(Astuces, E);
		TestTrue(FString::Printf(TEXT("%s a son astuce"), *E.ToString()), Astuces.IsValidIndex(I) && Astuces[I].Camp != ECamp::Police);
	}
	TestTrue(TEXT("l'alarme silencieuse reste secrète"), Muettes.Contains(TEXT("ALARME_SILENCIEUSE")) && AstuceDErreur(Astuces, TEXT("ALARME_SILENCIEUSE")) == INDEX_NONE);
	for (const FAstuce& A : Astuces)
	{
		TestTrue(FString::Printf(TEXT("%s tient sur une ligne"), *A.Cle.ToString()), A.Texte.Len() <= 95);
		for (const FName E : A.Erreurs) { TestTrue(FString::Printf(TEXT("%s : erreur connue %s"), *A.Cle.ToString(), *E.ToString()), Attendues.Contains(E)); }
	}

	FHotPointDebutant D;
	TestTrue(TEXT("première partie : débutant, une seule astuce"), D.EstDebutant() && AstuceDErreur(Astuces, D.Erreur) != INDEX_NONE);
	D.Finies = 2;
	TestTrue(TEXT("troisième partie : encore"), D.EstDebutant());
	D.Finies = 3;
	TestFalse(TEXT("quatrième partie : les astuces tournent de nouveau"), D.EstDebutant());
	const FHotPointDebutant Avant = FHotPointDebutant::Lire();
	FHotPointDebutant::NoterErreur(TEXT("RADAR"));
	FHotPointDebutant::NoterFinDePartie();
	const FHotPointDebutant Apres = FHotPointDebutant::Lire();
	TestTrue(TEXT("un essai ne touche pas à la mémoire du joueur"), Avant.Finies == Apres.Finies && Avant.Erreur == Apres.Erreur);
	return true;
}

#endif
