// Essais de la carte de la ville (T89, fiche TASKS/T89-carte.md).
//   HotPoint.T89.Noms  : chaque lieu de la ville a un nom sur la carte, dans le cadre ; les planques ne sont que pour les voleurs ;
//                        en 16:9 aucun nom n'en couvre un autre.
//   HotPoint.T89.Image : la carte dessinée SEULE (voleur, police). Il faut une carte graphique, comme HotPoint.T86.Couverture.
//                        Images : Saved/Claude/T89/carte_<camp>_<largeur>.png

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "HotPoint.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"
#include "TextureCompiler.h"
#include "TextureResource.h"
#include "UI/HotPointGrandeCarte.h"
#include "UI/HotPointInterfaceJeu.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "HAL/IConsoleManager.h"

// À lancer en -game, après M. Passe par le chemin Slate réel, comme HotPoint.MenusPack.Clic.
static FAutoConsoleCommandWithWorld EssaiSourisCarte(TEXT("HotPoint.Carte.EssaiSouris"), TEXT("T89 : zoom, déplacement et repère à la souris"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		auto* Interface = UHotPointInterfaceJeu::De(Monde);
		if (!Interface || !Interface->GetEtat().bGrandeCarte || !Monde->GetGameViewport()) { return; }
		const TSharedPtr<SViewport> Vue = Monde->GetGameViewport()->GetGameViewportWidget();
		if (!Vue || !FSlateApplication::IsInitialized()) { return; }
		const FGeometry G = Vue->GetTickSpaceGeometry();
		const FVector2D A = G.LocalToAbsolute(G.GetLocalSize() * FVector2D(.36, .44));
		const FVector2D B = G.LocalToAbsolute(G.GetLocalSize() * FVector2D(.43, .52));
		auto& App = FSlateApplication::Get();
		const auto Souris = [](FVector2D P, FVector2D Avant, FKey Bouton, bool bAppui, float Molette = 0.f)
		{
			TSet<FKey> Tenues;
			if (bAppui) { Tenues.Add(EKeys::LeftMouseButton); }
			return FPointerEvent(0, FSlateApplication::CursorPointerIndex, P, Avant, Tenues, Bouton, Molette, FModifierKeysState());
		};
		const auto& E = Interface->GetEtat();
		App.ProcessMouseMoveEvent(Souris(A, A, FKey(), false));
		App.ProcessMouseWheelOrGestureEvent(Souris(A, A, EKeys::MouseWheelAxis, false, 5.f), nullptr);
		const FBox2f Zoom = E.VueVille;
		App.ProcessMouseButtonDownEvent(nullptr, Souris(A, A, EKeys::LeftMouseButton, true));
		App.ProcessMouseMoveEvent(Souris(B, A, FKey(), true));
		App.ProcessMouseButtonUpEvent(Souris(B, B, EKeys::LeftMouseButton, false));
		const bool bGlisse = !E.VueVille.Min.Equals(Zoom.Min) && !E.RepereCm.IsSet();
		App.ProcessMouseButtonDownEvent(nullptr, Souris(B, B, EKeys::LeftMouseButton, true));
		App.ProcessMouseButtonUpEvent(Souris(B, B, EKeys::LeftMouseButton, false));
		const bool bPose = E.RepereCm.IsSet();
		App.ProcessMouseButtonDownEvent(nullptr, Souris(B, B, EKeys::RightMouseButton, false));
		App.ProcessMouseButtonUpEvent(Souris(B, B, EKeys::RightMouseButton, false));
		const bool bEfface = !E.RepereCm.IsSet();
		App.ProcessMouseWheelOrGestureEvent(Souris(B, B, EKeys::MouseWheelAxis, false, -2.f), nullptr);
		UE_LOG(LogHotPoint, Display, TEXT("T89 souris : zoom %d, glisser %d, poser %d, effacer %d, dézoomer %d"),
			Zoom.GetSize().X < HotPointGrandeCarte::Fenetre().GetSize().X, bGlisse, bPose, bEfface, E.VueVille.GetSize().X > Zoom.GetSize().X);
	}));

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointNavigationCarte, "HotPoint.T89.Navigation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointNavigationCarte::RunTest(const FString&)
{
	using namespace HotPointGrandeCarte;
	const FBox2f Base = Fenetre();
	const FVector2f Ancre(.3f, .72f);
	const FBox2f Zoom = Naviguer(Base, Ancre, 3.f, FVector2f::ZeroVector);
	const FVector2f UV = Base.Min + Ancre * Base.GetSize();
	TestTrue(TEXT("Le lieu sous la souris reste fixe"), UV.Equals(Zoom.Min + Ancre * Zoom.GetSize(), .00001f));
	const FVector2D O(-300000., -250000.);
	TestTrue(TEXT("Le repère rejoint le même lieu sur la mini-carte"), UV.Equals(DansImage(DansVille(UV, O, 500000.), O, 500000.), .00001f));
	const FBox2f Bord = Naviguer(Zoom, Ancre, 0.f, FVector2f(3.f, -4.f));
	TestTrue(TEXT("Glisser reste dans la ville"), FMath::IsNearlyEqual(Bord.Min.X, Base.Min.X) && FMath::IsNearlyEqual(Bord.Max.Y, Base.Max.Y));
	TestTrue(TEXT("Dézoomer revient au plan entier"), Naviguer(Bord, Ancre, -10.f, FVector2f::ZeroVector) == Base);
	return true;
}

namespace HotPointT89
{
	const FVector2D Origine(-133250.0, -86000.0);
	constexpr double Cote = 200000.0;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT89Noms, "HotPoint.T89.Noms", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT89Noms::RunTest(const FString&)
{
	HotPointGrandeCarte::Recharger();
	TArray<FString> Lignes;
	FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Lieux_VilleNeuve.csv")));
	int32 Attendus = 0;
	for (int32 I = 1; I < Lignes.Num(); ++I) { Attendus += !Lignes[I].TrimStartAndEnd().IsEmpty() && !Lignes[I].Contains(TEXT(",EXTRACTION,")) ? 1 : 0; }
	const TArray<FHotPointLieuCarte>& Lieux = HotPointGrandeCarte::Lieux();
	TestTrue(TEXT("la table des lieux est lue"), Attendus > 20);
	TestEqual(TEXT("tous les lieux de la ville, sauf les sorties"), Lieux.Num(), Attendus);
	TestTrue(TEXT("les quartiers ont un nom"), HotPointGrandeCarte::Quartiers().Num() >= 10);

	const FBox2f Vue = HotPointGrandeCarte::Fenetre();
	const FVector2f Taille(800.f * Vue.GetSize().X / Vue.GetSize().Y, 800.f);
	TArray<FHotPointNomCarte> Noms;
	int32 Planques = 0;
	for (const FHotPointLieuCarte& L : Lieux)
	{
		const FVector2f Uv = HotPointGrandeCarte::DansImage(L.Place, HotPointT89::Origine, HotPointT89::Cote);
		TestTrue(FString::Printf(TEXT("%s : dans le cadre"), *L.Lieu.ToString()), Vue.IsInside(Uv));
		TestTrue(FString::Printf(TEXT("%s : un vrai nom (%s)"), *L.Lieu.ToString(), *L.Nom), !L.Nom.IsEmpty() && !L.Nom.Contains(TEXT("_")));
		if (L.Lieu.ToString().StartsWith(TEXT("PLANQUE")))
		{
			++Planques;
			TestTrue(TEXT("une planque n'est montrée qu'aux voleurs"), L.bVoleurSeul);
		}
		const float Haut = L.Rang == 1 ? 18.f : (L.Rang == 2 ? 15.f : 13.f);
		FHotPointNomCarte& N = Noms.AddDefaulted_GetRef();
		N.Point = (Uv - Vue.Min) / Vue.GetSize() * Taille;
		N.Taille = FVector2f(L.Nom.Len() * Haut * 0.5f, Haut * 1.2f);
	}
	TestTrue(TEXT("il y a des planques"), Planques > 0);
	TestTrue(TEXT("les accents restent en majuscules"), Lieux.ContainsByPredicate([](const FHotPointLieuCarte& L) { return L.Nom == TEXT("MUSÉE"); }));
	// le nord en haut, l'est à droite
	const FVector2f Nord = HotPointGrandeCarte::DansImage(FVector2D(10000.0, 0.0), HotPointT89::Origine, HotPointT89::Cote);
	const FVector2f Est = HotPointGrandeCarte::DansImage(FVector2D(0.0, 10000.0), HotPointT89::Origine, HotPointT89::Cote);
	TestTrue(TEXT("nord en haut, est à droite"), Nord.Y < Est.Y && Est.X > Nord.X);

	HotPointGrandeCarte::Placer(Noms, FBox2f(FVector2f::ZeroVector, Taille));
	int32 Visibles = 0;
	for (const FHotPointNomCarte& N : Noms) { Visibles += N.bLisible ? 1 : 0; }
	TestTrue(TEXT("Au moins vingt lieux nommés sur la vue générale"), Visibles >= 20);
	for (int32 I = 0; I < Noms.Num(); ++I)
	{
		if (!Noms[I].bLisible) { continue; }
		const FBox2f A(Noms[I].Coin, Noms[I].Coin + Noms[I].Taille);
		for (int32 J = 0; J < I; ++J)
		{
			if (!Noms[J].bLisible) { continue; }
			const FBox2f B(Noms[J].Coin, Noms[J].Coin + Noms[J].Taille);
			TestTrue(TEXT("Deux noms affichés ne se recouvrent pas"), A.Overlap(B).GetArea() <= .02f * A.GetArea());
		}
	}
	for (int32 I = 0; I < Noms.Num(); ++I)
	{
		if (!Noms[I].bLisible)
		{
			// À l'échelle de la ville les points serrés se lisent au survol. Vérifier également
			// que ce nom peut être posé à lui seul, sans le couper, y compris au bord du plan.
			TArray<FHotPointNomCarte> Seul{ Noms[I] };
			HotPointGrandeCarte::Placer(Seul, FBox2f(FVector2f::ZeroVector, Taille));
			TestTrue(TEXT("Le nom du lieu reste consultable isolément"), Seul[0].bLisible);
		}
		else TestTrue(FString::Printf(TEXT("%s : son nom n'est couvert par aucun autre (%.0f %%)"), *Lieux[I].Lieu.ToString(), Noms[I].Recouvert * 100.f), Noms[I].Recouvert <= 0.02f);
		TestTrue(TEXT("… et reste dans le cadre"), Noms[I].Coin.X >= -0.1f && Noms[I].Coin.Y >= -0.1f
			&& Noms[I].Coin.X + Noms[I].Taille.X <= Taille.X + 0.1f && Noms[I].Coin.Y + Noms[I].Taille.Y <= Taille.Y + 0.1f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT89Image, "HotPoint.T89.Image", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT89Image::RunTest(const FString&)
{
	if (!FApp::CanEverRender() || !FSlateApplication::IsInitialized())
	{
		AddWarning(TEXT("CARTE NON DESSINÉE : pas de rendu ; relancer avec -Editeur -Plus \"-RenderOffscreen\""));
		return true;
	}
	UTexture2D* Ville = LoadObject<UTexture2D>(nullptr, TEXT("/Game/HotPoint/Interface/T_HP_Carte_VilleNeuve.T_HP_Carte_VilleNeuve"));
	if (!TestNotNull(TEXT("l'image de la ville"), Ville)) { return false; }
	FTextureCompilingManager::Get().FinishCompilation({ Ville }); // sinon l'éditeur dessine une image d'attente
	FSlateBrush Pinceau;
	Pinceau.SetResourceObject(Ville);
	Pinceau.DrawAs = ESlateBrushDrawType::Image;
	Pinceau.SetUVRegion(HotPointGrandeCarte::Fenetre());

	for (const bool bPolice : { false, true })
	{
		FHotPointEtatInterface E;
		E.bValide = E.bGrandeCarte = true;
		E.bPolice = bPolice;
		E.ImageVille = &Pinceau;
		E.CarteOrigineCm = HotPointT89::Origine;
		E.CarteCoteCm = HotPointT89::Cote;
		E.MoiCm = FVector2D(-30000.0, -30000.0);
		E.CapPerso = 60.f;
		E.Chrono = TEXT("23:46");
		E.MomentTexte = TEXT("ACTE 3 · L'ARMÉE");
		E.Prochain = TEXT("BOUCLAGE DANS 20:14");
		E.Quartier = TEXT("Centre-ville");
		FHotPointMarqueExtraction M;
		M.Nom = TEXT("Port");
		M.PlaceCm = FVector2D(-77110.0, 84900.0);
		M.ResteS = 102;
		M.bZone = bPolice;
		E.Extractions.Add(M);
		if (!bPolice)
		{
			E.MedecinsCarte = { FVector(-20000.0, -10000.0, 0.0) };
			E.MedecinsCarteEtat = { 0 };
		}
		E.PisteCentreCm = { FVector2D(-45000.0, 40000.0) };
		E.PisteRayonCm = { 9000.f };
		E.PisteTeinte = { FLinearColor(1.f, 0.1f, 0.05f) };
		for (const FIntPoint Taille : { FIntPoint(1920, 1080), FIntPoint(3440, 1440), FIntPoint(1280, 1024), FIntPoint(1600, 900) })
		{
			if (Taille.X == 1600)
			{
				const FVector2f UV = HotPointGrandeCarte::DansImage(FVector2D(-25000., 0.), E.CarteOrigineCm, E.CarteCoteCm);
				E.VueVille = HotPointGrandeCarte::Naviguer(E.VueVille, (UV - E.VueVille.Min) / E.VueVille.GetSize(), 7.f, FVector2f::ZeroVector);
				Pinceau.SetUVRegion(E.VueVille);
				E.RepereCm = FVector2D(-22000., 4500.);
			}
			FWidgetRenderer Rendu(true, true);
			UTextureRenderTarget2D* Cible = FWidgetRenderer::CreateTargetFor(FVector2D(Taille), TF_Bilinear, true);
			Cible->ClearColor = FLinearColor(0.2f, 0.3f, 0.2f, 1.f);
			Cible->UpdateResourceImmediate(true);
			const TSharedRef<SWidget> Ecran = UHotPointInterfaceJeu::CreerPourEssai(&E, nullptr);
			Rendu.DrawWidget(Cible, Ecran, FVector2D(Taille), 0.f);
			Rendu.DrawWidget(Cible, Ecran, FVector2D(Taille), 0.f);
			TArray<FColor> Pixels;
			Cible->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
			TSet<uint32> Teintes;
			for (const FColor& P : Pixels) { Teintes.Add(P.ToPackedARGB()); }
			TestTrue(TEXT("la carte est dessinée (ville, noms, couleurs)"), Teintes.Num() > 200);
			for (FColor& P : Pixels) { P.A = 255; }
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(Taille.X, Taille.Y, Pixels, Png);
			FFileHelper::SaveArrayToFile(Png, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Claude/T89/carte_%s_%d.png"), bPolice ? TEXT("police") : TEXT("voleur"), Taille.X)));
		}
	}
	return true;
}

#endif
