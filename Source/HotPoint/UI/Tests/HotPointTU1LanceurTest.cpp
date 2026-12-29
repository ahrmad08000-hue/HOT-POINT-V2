// 07.29 (07/12, session Développement) : HotPoint.TU1.Lanceur, la marche du lanceur sans écran (fiche 07, tâche 29).
//   - 1er lancement : les logos durent 2 s chacun et une touche ne les passe pas ; le titre vient à 4 s ;
//   - lancements suivants : une touche passe chaque logo ;
//   - au titre, une touche ouvre le menu sur JOUER ; flèches en boucle (JOUER, RÉGLAGES, QUITTER) ;
//   - RÉGLAGES et QUITTER gardent le menu ; JOUER finit le lanceur ; une touche après la fin n'est plus prise.
// Le temps réel du double-clic à l'écran titre (seuil 15 s) est mesuré dans le vrai lanceur : ligne « LANCEUR : ecran titre montre a … ».

#include "Misc/AutomationTest.h"
#include "UI/HotPointLanceur.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTU1LanceurTest, "HotPoint.TU1.Lanceur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTU1LanceurTest::RunTest(const FString&)
{
	auto Avancer = [](FHotPointLanceurEtat& E, float Duree)
	{
		for (float T = 0.f; T < Duree - KINDA_SMALL_NUMBER; T += 1.f / 60.f)
		{
			E.Avancer(1.f / 60.f);
		}
	};

	{
		FHotPointLanceurEtat E;
		E.Etape = EHotPointEtapeLanceur::Titre;
		E.Touche();
		E.Deplacer(-1);
		E.RetourTitre();
		TestTrue(TEXT("Retour depuis Quitter sans fermer le jeu"), E.Etape == EHotPointEtapeLanceur::Titre);
		E.Touche();
		TestEqual(TEXT("Le menu se rouvre sur Jouer"), E.Selection, 0);
	}

	// 1er lancement
	{
		FHotPointLanceurEtat E;
		TestTrue(TEXT("1er lancement : commence par le logo du moteur"), E.Etape == EHotPointEtapeLanceur::LogoMoteur);
		TestTrue(TEXT("1er lancement : une touche est prise"), E.Touche());
		TestTrue(TEXT("1er lancement : une touche ne passe pas le logo"), E.Etape == EHotPointEtapeLanceur::LogoMoteur);
		Avancer(E, 1.9f);
		TestTrue(TEXT("1er lancement : logo du moteur encore là à 1,9 s"), E.Etape == EHotPointEtapeLanceur::LogoMoteur);
		Avancer(E, 0.2f);
		TestTrue(TEXT("1er lancement : logo POINT CHAUD à 2,1 s"), E.Etape == EHotPointEtapeLanceur::LogoJeu);
		E.Touche();
		TestTrue(TEXT("1er lancement : une touche ne passe pas le logo du jeu"), E.Etape == EHotPointEtapeLanceur::LogoJeu);
		Avancer(E, 2.0f);
		TestTrue(TEXT("1er lancement : écran titre après les deux logos (4 s)"), E.Etape == EHotPointEtapeLanceur::Titre);
		Avancer(E, 30.f);
		TestTrue(TEXT("le titre attend une touche (30 s plus tard, toujours là)"), E.Etape == EHotPointEtapeLanceur::Titre);
	}

	// lancements suivants : logos passables
	{
		FHotPointLanceurEtat E;
		E.bLogosPassables = true;
		E.Touche();
		TestTrue(TEXT("2e lancement : une touche passe le logo du moteur"), E.Etape == EHotPointEtapeLanceur::LogoJeu);
		E.Touche();
		TestTrue(TEXT("2e lancement : une touche passe le logo du jeu"), E.Etape == EHotPointEtapeLanceur::Titre);
		E.Touche();
		TestTrue(TEXT("au titre, une touche ouvre le menu"), E.Etape == EHotPointEtapeLanceur::Menu);
		TestEqual(TEXT("le menu s'ouvre sur JOUER"), E.Selection, 0);
		E.Deplacer(-1);
		TestEqual(TEXT("flèche haut depuis JOUER : QUITTER (en boucle)"), E.Selection, 4);
		E.Deplacer(-1);
		TestEqual(TEXT("encore : RÉGLAGES"), E.Selection, 3);
		TestTrue(TEXT("RÉGLAGES rendu"), E.Valider() == EHotPointChoixLanceur::Reglages);
		TestTrue(TEXT("RÉGLAGES garde le menu"), E.Etape == EHotPointEtapeLanceur::Menu);
		E.Deplacer(1);
		TestTrue(TEXT("QUITTER rendu"), E.Valider() == EHotPointChoixLanceur::Quitter);
		E.Deplacer(1);
		TestEqual(TEXT("flèche bas depuis QUITTER : JOUER (en boucle)"), E.Selection, 0);
		TestTrue(TEXT("JOUER rendu"), E.Valider() == EHotPointChoixLanceur::Jouer);
		TestTrue(TEXT("JOUER finit le lanceur"), E.Etape == EHotPointEtapeLanceur::Fini);
		TestFalse(TEXT("après la fin, une touche n'est plus prise"), E.Touche());
	}

	// jeu à deux : HÉBERGER entre en jeu ; REJOINDRE demande une adresse
	{
		FHotPointLanceurEtat E;
		E.Etape = EHotPointEtapeLanceur::Menu;
		E.Selection = 1;
		TestTrue(TEXT("HÉBERGER rendu"), E.Valider() == EHotPointChoixLanceur::Heberger);
		TestTrue(TEXT("HÉBERGER finit le lanceur"), E.Etape == EHotPointEtapeLanceur::Fini);
		E.Etape = EHotPointEtapeLanceur::Menu;
		E.Selection = 2;
		TestTrue(TEXT("REJOINDRE rendu"), E.Valider() == EHotPointChoixLanceur::Rejoindre);
		TestTrue(TEXT("REJOINDRE demande l'adresse"), E.Etape == EHotPointEtapeLanceur::Adresse);
		TestFalse(TEXT("adresse vide refusée"), E.AdresseValide());
		for (const TCHAR C : FString(TEXT("192;168,1.25"))) { E.Taper(C); }
		TestEqual(TEXT("« ; » et « , » valent « . »"), E.Adresse, FString(TEXT("192.168.1.25")));
		TestTrue(TEXT("adresse complète acceptée"), E.AdresseValide());
		TestFalse(TEXT("pas d'option cachée dans l'adresse (?)"), E.Taper(TEXT('?')));
		TestFalse(TEXT("pas de chemin dans l'adresse (/)"), E.Taper(TEXT('/')));
		TestFalse(TEXT("pas d'espace"), E.Taper(TEXT(' ')));
		E.Effacer();
		TestEqual(TEXT("effacer retire le dernier signe"), E.Adresse, FString(TEXT("192.168.1.2")));
	}
	return true;
}
