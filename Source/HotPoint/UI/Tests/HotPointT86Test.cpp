// Essais de la règle d'écran (T86, fiche TASKS/T86-regle-ecran.md).
//   HotPoint.T86.Regles     : ce qui est au repos pâlit, ce qui change ou qui est en danger s'allume, TAB rallume tout.
//   HotPoint.T86.Messages   : un seul à la fois, 4 s au plus, le plus important d'abord.
//   HotPoint.T86.Couverture : l'interface dessinée SEULE en 16:9 et 21:9, pixels comptés (limites : RegleEcran.csv). Il faut une carte
//                             graphique : Tools\lancer_tests.ps1 -Filtre HotPoint.T86 -Dossier … -Editeur -Plus "-RenderOffscreen"
//                             Images : Saved/Claude/T86/interface_<scène>_<largeur>.png

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HotPoint.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#include "UI/HotPointInterfaceJeu.h"

namespace HotPointT86
{
	/** Un joueur à pied, arme en main, en pleine forme, en partie */
	FHotPointEtatInterface Base()
	{
		FHotPointEtatInterface E;
		E.bValide = true;
		E.Vie = 100.f;
		E.Bouclier = E.BouclierMax = 70.f;
		E.Endurance = E.ReserveEndurance = 50.f;
		E.bArmeEnMain = true;
		E.Chargeur = E.ChargeurMax = 30;
		E.Reserve = 120;
		E.CaseActive = 0;
		E.NombreArmes = 2;
		E.Grenades = 0;
		E.Famille = 1;
		E.DispersionDeg = 1.f;
		E.Chrono = TEXT("12:34");
		E.MomentTexte = TEXT("ACTE 1 · LA POLICE");
		E.Prochain = TEXT("SWAT DANS 2:26");
		E.VoleursEnJeu = 5;
		E.PoliceDebout = 7;
		E.BalanceVoleurs = 12400;
		E.BalancePolice = 8100;
		E.Quartier = TEXT("Centre-ville");
		E.Chaleur = 0.f;
		E.bCarte = true;
		return E;
	}

	/** Secondes de jeu, à 30 images par seconde */
	void Jouer(FHotPointEcranRegles& R, FHotPointEtatInterface& E, float Secondes, bool bBouge = true, bool bConsulte = false)
	{
		for (float T = 0.f; T < Secondes; T += 1.f / 30.f) { R.MettreAJour(E, 1.f / 30.f, bBouge, bConsulte); }
		E.Opa = R.GetOpacites();
		E.Message = R.GetMessage();
		E.MessageOpacite = R.GetMessageOpacite();
	}

	FHotPointMessageEcran Mot(const TCHAR* Texte, int32 Priorite, float DureeS = 4.f, FName Cle = NAME_None)
	{
		FHotPointMessageEcran M;
		M.Texte = Texte;
		M.Cartouche = TEXT("CENTRAL");
		M.Priorite = Priorite;
		M.DureeS = DureeS;
		M.Cle = Cle;
		M.Couleur = FLinearColor(0.02f, 0.08f, 0.5f);
		return M;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT86Regles, "HotPoint.T86.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT86Regles::RunTest(const FString&)
{
	using namespace HotPointT86;
	FHotPointEcranRegles::Recharger();
	const float Repos = FHotPointEcranRegles::Reglage(TEXT("opacite_repos_pct"), 0.f) * 0.01f;
	TestEqual(TEXT("la table est lue : 35 % au repos"), Repos, 0.35f, 0.001f);
	FHotPointEcranRegles R;
	FHotPointEtatInterface E = Base();
	Jouer(R, E, 2.f);
	TestTrue(TEXT("à l'arrivée, tout s'allume une fois"), E.Opa.Vie == 1.f && E.Opa.Partie == 1.f && E.Opa.Quartier == 1.f && E.Opa.Cases == 1.f);
	Jouer(R, E, 10.f);
	TestEqual(TEXT("au repos : vie à 35 %"), E.Opa.Vie, Repos, 0.001f);
	TestEqual(TEXT("au repos : bouclier à 35 %"), E.Opa.Bouclier, Repos, 0.001f);
	TestTrue(TEXT("au repos : heure, quartier, cases, chaleur et détails effacés"), E.Opa.Partie + E.Opa.Quartier + E.Opa.Cases + E.Opa.Chaleur + E.Opa.Details == 0.f);
	TestEqual(TEXT("en marche : carte à 50 %"), E.Opa.Carte, 0.5f, 0.001f);
	Jouer(R, E, 5.f, false);
	TestEqual(TEXT("à l'arrêt : la carte s'estompe"), E.Opa.Carte, 0.15f, 0.001f);
	E.Chaleur = 12.f;
	Jouer(R, E, 1.f, false);
	TestTrue(TEXT("de la chaleur : la jauge s'allume, la carte revient"), E.Opa.Chaleur == 1.f && E.Opa.Carte > 0.49f);

	E.Vie = 80.f;
	Jouer(R, E, 1.f);
	TestEqual(TEXT("blessé : la vie s'allume"), E.Opa.Vie, 1.f);
	Jouer(R, E, 10.f);
	TestEqual(TEXT("10 s plus tard : repos"), E.Opa.Vie, Repos, 0.001f);
	E.Chargeur -= 1;
	Jouer(R, E, 6.f);
	TestEqual(TEXT("il a tiré il y a 6 s : encore en combat"), E.Opa.Vie, 1.f);
	Jouer(R, E, 4.f);
	TestEqual(TEXT("puis repos"), E.Opa.Vie, Repos, 0.001f);
	E.CaseActive = 1;
	E.Chargeur = 12;
	Jouer(R, E, 1.f);
	TestTrue(TEXT("changer d'arme montre les cases, ce n'est pas un combat"), E.Opa.Cases == 1.f && E.Opa.Vie < 0.36f);
	E.Vie = 40.f;
	Jouer(R, E, 60.f);
	TestTrue(TEXT("sous 50 % : la vie reste allumée une minute après, le bouclier plein non"), E.Opa.Vie == 1.f && E.Opa.Bouclier < 0.36f);

	Jouer(R, E, 1.f, false, true);
	TestTrue(TEXT("TAB : tout est allumé"), E.Opa.Partie == 1.f && E.Opa.Carte == 1.f && E.Opa.Quartier == 1.f && E.Opa.Cases == 1.f && E.Opa.Details == 1.f);
	Jouer(R, E, 1.f, false);
	TestTrue(TEXT("TAB lâché : tout s'efface"), E.Opa.Partie + E.Opa.Quartier + E.Opa.Cases + E.Opa.Details == 0.f);
	E.MomentTexte = TEXT("ACTE 2 · LE SWAT");
	Jouer(R, E, 1.f);
	TestEqual(TEXT("un nouvel acte montre l'heure"), E.Opa.Partie, 1.f);
	Jouer(R, E, 5.f);
	TestEqual(TEXT("puis elle s'efface"), E.Opa.Partie, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT86Messages, "HotPoint.T86.Messages", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT86Messages::RunTest(const FString&)
{
	using namespace HotPointT86;
	FHotPointEcranRegles::Recharger();
	FHotPointEcranRegles R;
	FHotPointEtatInterface E = Base();
	R.Annoncer(Mot(TEXT("annonce de 6 s"), 2, 6.f));
	R.Annoncer(Mot(TEXT("appel ancien"), 1, 4.f, TEXT("CENTRAL")));
	R.Annoncer(Mot(TEXT("appel frais"), 1, 4.f, TEXT("CENTRAL")));
	Jouer(R, E, 0.5f);
	TestEqual(TEXT("le plus important d'abord"), E.Message.Texte, FString(TEXT("annonce de 6 s")));
	TestEqual(TEXT("un seul appel du central attend"), R.GetEnAttente(), 1);
	Jouer(R, E, 4.f);
	TestEqual(TEXT("4 s au plus, puis l'appel le plus frais"), E.Message.Texte, FString(TEXT("appel frais")));
	R.Annoncer(Mot(TEXT("repéré"), 3));
	Jouer(R, E, 0.2f);
	TestEqual(TEXT("pas coupé tout de suite"), E.Message.Texte, FString(TEXT("appel frais")));
	Jouer(R, E, 1.2f);
	TestEqual(TEXT("un message plus important coupe après 1,5 s"), E.Message.Texte, FString(TEXT("repéré")));
	Jouer(R, E, 4.2f);
	TestTrue(TEXT("puis plus rien"), E.Message.EstVide() && E.MessageOpacite == 0.f);
	R.Annoncer(Mot(TEXT("tenu"), 2, 0.f));
	Jouer(R, E, 20.f);
	TestEqual(TEXT("un message de 0 s reste"), E.Message.Texte, FString(TEXT("tenu")));
	R.Annoncer(Mot(TEXT("suivant"), 1));
	Jouer(R, E, 0.3f);
	TestEqual(TEXT("… jusqu'au suivant"), E.Message.Texte, FString(TEXT("suivant")));
	AddExpectedMessage(TEXT("trop de messages"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	for (int32 I = 0; I < 3; ++I) { R.Annoncer(Mot(TEXT("ordinaire"), 1)); }
	R.Annoncer(Mot(TEXT("grave"), 3));
	TestEqual(TEXT("3 en attente au plus"), R.GetEnAttente(), 3);
	Jouer(R, E, 4.f);
	TestEqual(TEXT("le grave est gardé"), E.Message.Texte, FString(TEXT("grave")));
	R.Annoncer(Mot(TEXT(""), 3));
	TestEqual(TEXT("un message vide ne compte pas"), R.GetEnAttente(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT86Couverture, "HotPoint.T86.Couverture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT86Couverture::RunTest(const FString&)
{
	using namespace HotPointT86;
	if (!FApp::CanEverRender() || !FSlateApplication::IsInitialized())
	{
		AddWarning(TEXT("COUVERTURE NON MESURÉE : pas de rendu ; relancer avec -Editeur -Plus \"-RenderOffscreen\""));
		return true;
	}
	FHotPointEcranRegles::Recharger();
	const float Normale = FHotPointEcranRegles::Reglage(TEXT("couverture_normale_pct"), 0.f);
	const float Combat = FHotPointEcranRegles::Reglage(TEXT("couverture_combat_pct"), 0.f);

	// un disque plein de la même taille que la mini-carte : sa vraie matière n'est pas prête hors du jeu, elle ne serait pas comptée
	const FSlateRoundedBoxBrush Carte(FLinearColor(0.2f, 0.25f, 0.3f), FVector2f(190.f, 190.f));

	struct FScene { const TCHAR* Nom; FHotPointEtatInterface E; float Limite; };
	TArray<FScene> Scenes;
	{
		// l'interface d'avant T86 : tout allumé, tout le temps (pour comparer ; pas de limite)
		FScene S{ TEXT("avant"), Base(), 0.f };
		Scenes.Add(S);
	}
	{
		FScene S{ TEXT("calme"), Base(), Normale };
		FHotPointEcranRegles R;
		Jouer(R, S.E, 12.f);
		Scenes.Add(S);
	}
	{
		FScene S{ TEXT("volant"), Base(), Normale };
		S.E.bAuVolant = true;
		FHotPointEcranRegles R;
		Jouer(R, S.E, 12.f);
		Scenes.Add(S);
	}
	{
		// le pire moment d'un combat : blessé, recherché, il tire, on le repère, un message
		FScene S{ TEXT("combat"), Base(), Combat };
		FHotPointEcranRegles R;
		Jouer(R, S.E, 12.f);
		S.E.Vie = 46.f; S.E.Bouclier = 0.f; S.E.Chargeur = 6;
		S.E.Endurance = 14.f; S.E.EnduranceVisible = 1.f;
		S.E.Chaleur = 62.f; S.E.bRecherche = true; S.E.bArme = true; S.E.Oubli = 0.3f;
		S.E.DispersionDeg = 5.f; S.E.MarqueTouche = 0.8f;
		S.E.CoupsRecus = { FVector2f(0.7f, 1.f), FVector2f(2.6f, 0.6f) };
		S.E.Reperage = 0.6f; S.E.ReperageAngle = -0.5f;
		S.E.PisteOff = { FVector2f(0.05f, -0.1f) }; S.E.PisteRayon = { 0.3f }; S.E.PisteTeinte = { FLinearColor(1.f, 0.1f, 0.05f) }; S.E.PisteLieu = { false };
		R.Annoncer(Mot(TEXT("une caméra t'a vu : Banque du Centre"), 3));
		Jouer(R, S.E, 1.f);
		Scenes.Add(S);
	}
	{
		// la fuite : trois points ouverts, sa barre de 30 s, un message
		FScene S{ TEXT("fuite"), Base(), Combat };
		FHotPointEcranRegles R;
		S.E.Chaleur = 88.f; S.E.bRecherche = true;
		Jouer(R, S.E, 12.f);
		for (int32 I = 0; I < 3; ++I)
		{
			FHotPointMarqueExtraction M;
			M.Texte = I == 0 ? TEXT("EXTRACTION PORT") : (I == 1 ? TEXT("EXTRACTION GARE") : TEXT("EXTRACTION COLLINES"));
			M.Detail = TEXT("340 m · 1:42");
			M.Position = FVector2f(0.2f + 0.3f * I, 0.4f);
			S.E.Extractions.Add(M);
		}
		S.E.ExtrFait = 12.f; S.E.ExtrNom = TEXT("PORT");
		R.Annoncer(Mot(TEXT("Extraction ouverte : 3 points, 2 minutes"), 2));
		Jouer(R, S.E, 1.f);
		Scenes.Add(S);
	}
	{
		FScene S{ TEXT("tab"), Base(), Combat };
		S.E.Chaleur = 30.f;
		FHotPointEcranRegles R;
		Jouer(R, S.E, 12.f);
		Jouer(R, S.E, 1.f, true, true);
		Scenes.Add(S);
	}

	const FString Dossier = FPaths::ProjectSavedDir() / TEXT("Claude/T86");
	for (const FIntPoint Taille : { FIntPoint(1920, 1080), FIntPoint(3440, 1440) })
	{
		// le compteur de la voiture (HotPointVoiture::MettreAJourEcran) est un autre écran, de taille fixe : sa boîte est ajoutée au compte
		const FVector2D Ligne = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(TEXT("188 km/h     5     7200 tr/min"), FCoreStyle::GetDefaultFontStyle("Bold", 18));
		const double Compteur = (Ligne.X + 32.0) * (Ligne.Y * 2.0 + 16.0);
		for (const FScene& S : Scenes)
		{
			FWidgetRenderer Rendu(true, true);
			UTextureRenderTarget2D* Cible = FWidgetRenderer::CreateTargetFor(FVector2D(Taille), TF_Bilinear, true);
			Cible->ClearColor = FLinearColor::Transparent;
			Cible->UpdateResourceImmediate(true);
			const TSharedRef<SWidget> Ecran = UHotPointInterfaceJeu::CreerPourEssai(&S.E, &Carte);
			// deux passes : les lettres et la matière se chargent à la première ; ReadPixels attend la fin du rendu
			Rendu.DrawWidget(Cible, Ecran, FVector2D(Taille), 0.f);
			Rendu.DrawWidget(Cible, Ecran, FVector2D(Taille), 0.f);
			TArray<FColor> Pixels;
			Cible->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
			int64 Couverts = 0;
			for (const FColor& P : Pixels) { Couverts += P.A > 8 ? 1 : 0; }
			const double Part = 100.0 * (Couverts + (S.E.bAuVolant ? Compteur : 0.0)) / FMath::Max(1, Taille.X * Taille.Y);
			UE_LOG(LogHotPoint, Display, TEXT("T86 : %s en %d × %d : %.2f %% de l'image couverte (limite %.0f)"), S.Nom, Taille.X, Taille.Y, Part, S.Limite);
			TestTrue(FString::Printf(TEXT("%s : l'interface est bien dessinée"), S.Nom), Part > 0.5);
			if (S.Limite > 0.f)
			{
				TestTrue(FString::Printf(TEXT("%s en %d × %d : %.2f %% ≤ %.0f %%"), S.Nom, Taille.X, Taille.Y, Part, S.Limite), Part <= S.Limite);
			}
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Taille.X, Taille.Y, Pixels, Png);
			FFileHelper::SaveArrayToFile(Png, *(Dossier / FString::Printf(TEXT("interface_%s_%d.png"), S.Nom, Taille.X)));
		}
	}
	return true;
}

#endif
