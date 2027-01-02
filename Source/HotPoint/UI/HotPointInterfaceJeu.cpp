#include "UI/HotPointInterfaceJeu.h"
#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Player/HotPointMains.h"
#include "Acces/HotPointCles.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Sac/HotPointSac.h"
#include "Police/HotPointProcedure.h"
#include "Weapons/HotPointContact.h"
#include "Sens/HotPointRadio.h"
#include "Sens/HotPointSens.h"
#include "Core/HotPointEtatJoueur.h"

#include "UI/HotPointMenusPack.h"
#include "UI/HotPointRevelation.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointSante.h"
#include "Equipement/HotPointArmure.h"
#include "Equipement/HotPointPriseGilet.h"
#include "Prison/HotPointSoins.h"
#include "Player/HotPointATerrePack.h"
#include "Progression/HotPointProgression.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Player/HotPointSiege.h"
#include "Partie/HotPointDepartsExtraction.h"
#include "Partie/HotPointPartie.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReanimation.h"
#include "Partie/HotPointViesPartie.h"
#include "Camera/CameraActor.h"
#include "Prison/HotPointArrestation.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Blueprint/UserWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextBlock.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/TransformCalculus2D.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "UI/HotPointGrandeCarte.h"
#include "UI/HotPointTextes.h"
#include "Engine/Texture2D.h"
#include "Player/HotPointJoueurFPS.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Player/HotPointCorpsEssai.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/UObjectIterator.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointArmesMains.h"
#include "Weapons/HotPointReculCamera.h"
#include "UObject/UnrealType.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Essai des états du dessin (planche 2) pendant le développement SEULEMENT : jamais dans un lanceur.
	TAutoConsoleVariable<int32> CVarReanimationToucheE(TEXT("HotPoint.Reanimation.ToucheE"), 0,
		TEXT("Essais réseau (chez le joueur) : 1 = E tenu pour la réanimation, comme la touche"));

	TAutoConsoleVariable<int32> CVarRadio(TEXT("HotPoint.UI.Radio"), 0, TEXT("Essais : 1 = la roue des appels radio reste ouverte (T30)"));
	TAutoConsoleVariable<int32> CVarGrandeCarte(TEXT("HotPoint.UI.Carte"), 0, TEXT("Essais : 1 = la carte de la ville reste ouverte (T89)"));
	TAutoConsoleVariable<int32> CVarTrousseau(TEXT("HotPoint.UI.Trousseau"), 0, TEXT("Essais : 1 = le trousseau du voleur reste ouvert (T49)"));
	TAutoConsoleVariable<int32> CVarCarnet(TEXT("HotPoint.UI.Carnet"), 0, TEXT("Essais : 1 = le carnet du policier reste ouvert (T28)"));
	TAutoConsoleVariable<int32> CVarConsulter(TEXT("HotPoint.Interface.Consulter"), 0,
		TEXT("Essais et captures : 1 = comme TAB maintenu, toute l'interface allumée."));
	TAutoConsoleVariable<int32> CVarDiagnostics(TEXT("HotPoint.Interface.Diagnostics"), 0,
		TEXT("Affiche les réglages de développement F6, F7 et F12."));
	TAutoConsoleVariable<int32> CVarDemo(TEXT("HotPoint.Interface.Demo"), 0,
		TEXT("Développement : 1 ou 2 = valeurs d'essai dans l'interface de jeu (gilet, vie basse, munitions au quart, rechargement...). 0 = vraies valeurs."));

	// 01.1 (06/12) : contrôle sans fenêtre (Tools/joueur/controle_dedie_partie.py) : ce que le bandeau de la partie montre chez ce joueur,
	// avec l'heure réelle du PC, pour comparer deux machines au même instant (écart toléré : Partie.csv ecart_chrono_max_s)
	FAutoConsoleCommandWithWorld CommandeChrono(TEXT("HotPoint.Interface.Chrono"), TEXT("Écrit au journal le bandeau de la partie de ce joueur et l'heure du PC"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			const UHotPointInterfaceJeu* I = UHotPointInterfaceJeu::De(Monde);
			const UHotPointPartie* Partie = UHotPointPartie::Get(Monde);
			const FDateTime Mur = FDateTime::UtcNow();
			const double MurS = static_cast<double>(Mur.GetTicks() % (ETimespan::TicksPerDay)) / ETimespan::TicksPerSecond;
			UE_LOG(LogHotPoint, Warning, TEXT("CHRONO JEU : pc %.3f s ; partie %.3f s ; ecran « %s » « %s » « %s » ; voleurs %d/%d police %d/%d"),
				MurS, Partie ? Partie->GetHeurePartieS() : -1.f,
				I ? *I->GetEtat().Chrono : TEXT("?"), I ? *I->GetEtat().MomentTexte : TEXT("?"), I ? *I->GetEtat().Prochain : TEXT("?"),
				I ? I->GetEtat().VoleursEnJeu : -9, I ? I->GetEtat().VoleursPlaces : -9, I ? I->GetEtat().PoliceDebout : -9, I ? I->GetEtat().PolicePlaces : -9);
		}));

	// Couleurs du dessin officiel (Docs/Style/interface_officielle_1411/LISEZMOI.md)
	FLinearColor Couleur(uint8 R, uint8 V, uint8 B, float A = 1.f)
	{
		FLinearColor C(FColor(R, V, B));
		C.A = A;
		return C;
	}
	const FLinearColor Fond = Couleur(0x0B, 0x0F, 0x1A, 0.72f);
	const FLinearColor FondFort = Couleur(0x0B, 0x0F, 0x1A, 0.80f);
	const FLinearColor Encre = Couleur(0x0B, 0x0F, 0x1A);
	const FLinearColor Blanc = Couleur(0xFF, 0xFF, 0xFF);
	const FLinearColor Doux = Couleur(0xC9, 0xD1, 0xE0);
	const FLinearColor Bleu = Couleur(0x2F, 0x9B, 0xFF);
	const FLinearColor Vert = Couleur(0x3D, 0xDC, 0x5A);
	const FLinearColor Alerte = Couleur(0xFF, 0xB0, 0x20);
	const FLinearColor Danger = Couleur(0xFF, 0x6B, 0x6B);
	const FLinearColor Creux = Couleur(0xFF, 0xFF, 0xFF, 0.22f);

	FLinearColor Voile(const FLinearColor& C, float A)
	{
		return FLinearColor(C.R, C.G, C.B, C.A * A);
	}

	/** Dessine en pixels de l'écran local, à partir de mesures du dessin (1600 × 900) déjà mises à l'échelle */
	struct FPeintre
	{
		FSlateWindowElementList& Sortie;
		const FGeometry& Geo;
		int32 Couche;
		/** T86 : l'opacité du bloc */
		float A = 1.f;

		FLinearColor V(const FLinearColor& C) const { return FLinearColor(C.R, C.G, C.B, C.A * A); }

		void Boite(float X, float Y, float L, float H, const FLinearColor& C, float Rayon = 0.f, const FLinearColor& Bord = FLinearColor::Transparent, float Epaisseur = 0.f) const
		{
			if (L <= 0.f || H <= 0.f || (C.A <= 0.f && Epaisseur <= 0.f))
			{
				return;
			}
			// la couleur du fond est la teinte de l'élément (celle du pinceau n'est pas lue par MakeBox) ; le bord garde la sienne
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, Rayon, V(Bord), Epaisseur);
			FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(FVector2f(X, Y))), &Pinceau, ESlateDrawEffect::None, V(C));
		}

		/** Une boîte penchée comme une italique (cases d'armes et cap encadré des photos du créateur) */
		void Biais(float X, float Y, float L, float H, const FLinearColor& C, float Rayon, const FLinearColor& Bord, float Epaisseur, float Pente = -0.22f) const
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, Rayon, V(Bord), Epaisseur);
			const FGeometry Enfant = Geo.MakeChild(FVector2f(L, H), FSlateLayoutTransform(FVector2f(X, Y)), FSlateRenderTransform(FShear2f(Pente, 0.f)), FVector2f(0.5f, 0.5f));
			FSlateDrawElement::MakeBox(Sortie, Couche, Enfant.ToPaintGeometry(), &Pinceau, ESlateDrawEffect::None, V(C));
		}

		FSlateFontInfo Police(float HauteurPx, const FName Graisse, bool bLisere) const
		{
			// une taille de police de Slate est en points : 1 point = 4/3 de pixel
			FSlateFontInfo P = FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(6, FMath::RoundToInt(HauteurPx * 0.75f)));
			if (bLisere)
			{
				P.OutlineSettings.OutlineSize = 1;
				P.OutlineSettings.OutlineColor = FLinearColor(Encre.R, Encre.G, Encre.B, 0.85f * A);
			}
			return P;
		}

		FVector2f Mesure(const FString& T, float HauteurPx, const FName Graisse) const
		{
			const FVector2D M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, Police(HauteurPx, Graisse, false));
			return FVector2f(M);
		}

		/** Alignement : 0 à gauche de X, 1 centré sur X, 2 à droite (le texte finit en X) ; Y est le haut de la ligne */
		void Texte(const FString& T, float X, float Y, float HauteurPx, const FLinearColor& C, const FName Graisse = "BoldCondensed", int32 Alignement = 0, bool bLisere = false) const
		{
			const FVector2f M = Mesure(T, HauteurPx, Graisse);
			const float X0 = Alignement == 1 ? X - M.X * 0.5f : (Alignement == 2 ? X - M.X : X);
			FSlateDrawElement::MakeText(Sortie, Couche + 1, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2f(X0, Y))), T, Police(HauteurPx, Graisse, bLisere), ESlateDrawEffect::None, V(C));
		}

		void Lignes(const TArray<FVector2f>& Points, const FLinearColor& C, float Epaisseur) const
		{
			FSlateDrawElement::MakeLines(Sortie, Couche + 1, Geo.ToPaintGeometry(), Points, ESlateDrawEffect::None, V(C), true, Epaisseur);
		}
	};

#include "UI/HotPointPageCarte.inl"

	const TCHAR* NomDuCap(int32 Degres)
	{
		switch (Degres)
		{
		case 0: return TEXT("N");
		case 45: return TEXT("NE");
		case 90: return TEXT("E");
		case 135: return TEXT("SE");
		case 180: return TEXT("S");
		case 225: return TEXT("SO");
		case 270: return TEXT("O");
		case 315: return TEXT("NO");
		default: return nullptr;
		}
	}

	/** L'écran : tout est dessiné ici, d'après l'état tenu par le sous-système */
	class SHotPointInterfaceJeu : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SHotPointInterfaceJeu) : _EtatEssai(nullptr), _CarteEssai(nullptr) {}
			SLATE_ARGUMENT(const FHotPointEtatInterface*, EtatEssai)
			SLATE_ARGUMENT(const FSlateBrush*, CarteEssai)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, UHotPointInterfaceJeu* InSource)
		{
			Source = InSource;
			EtatEssai = InArgs._EtatEssai;
			CarteEssai = InArgs._CarteEssai;
			SetVisibility(EVisibility::HitTestInvisible);
		}

		// Appliquer exactement la marge et le cadre du dessin, y compris en écran large.
		static FVector2f PositionCarte(const FGeometry& G, const FPointerEvent& E)
		{
			const FVector2f T = G.GetLocalSize();
			const FVector2f Marge = T * (HotPointReglages::MargeEcran() / 100.f);
			const FBox2f Cadre = HotPointGrandeCarte::Cadre(T - Marge * 2.f);
			return (FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition())) - Marge - Cadre.Min) / Cadre.GetSize();
		}
		static bool Dedans(FVector2f P) { return P.X >= 0 && P.X <= 1 && P.Y >= 0 && P.Y <= 1; }
		FVector2f DepartCarte = FVector2f::ZeroVector, DernierPoint = FVector2f::ZeroVector;
		bool bGlisseCarte = false;

		virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
		{
			const FVector2f P = PositionCarte(G, E);
			if (Source.IsValid() && Dedans(P))
			{
				if (E.GetEffectingButton() == EKeys::RightMouseButton) { Source->MarquerCarte({}); }
				if (E.GetEffectingButton() == EKeys::LeftMouseButton)
				{
					DepartCarte = DernierPoint = P;
					bGlisseCarte = false;
					return FReply::Handled().CaptureMouse(SharedThis(this));
				}
			}
			return FReply::Handled();
		}
		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override
		{
			if (Source.IsValid()) { Source->SurvolerCarte(PositionCarte(G, E)); }
			if (HasMouseCapture() && Source.IsValid())
			{
				const FVector2f P = PositionCarte(G, E);
				bGlisseCarte |= (P - DepartCarte).SizeSquared() > .000016f;
				if (bGlisseCarte)
				{
					Source->NaviguerCarte(P, 0.f, P - DernierPoint);
					DernierPoint = P;
				}
			}
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
		{
			if (HasMouseCapture() && E.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				const FVector2f P = PositionCarte(G, E);
				if (!bGlisseCarte && Dedans(P) && Source.IsValid()) { Source->MarquerCarte(P); }
				return FReply::Handled().ReleaseMouseCapture();
			}
			// Un tir ou une visée commencés avant M doivent aussi recevoir leur relâchement.
			return FReply::Unhandled();
		}
		virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override
		{
			const FVector2f P = PositionCarte(G, E);
			if (Source.IsValid() && Dedans(P)) { Source->NaviguerCarte(P, E.GetWheelDelta(), FVector2f::ZeroVector); }
			return FReply::Handled();
		}
		virtual FReply OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) override { return OnMouseButtonDown(G, E); }

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1600.0, 900.0); }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& GeoEcran, const FSlateRect& Rognage, FSlateWindowElementList& Sortie, int32 Couche,
			const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const UHotPointInterfaceJeu* Src = Source.Get();
			const FHotPointEtatInterface* Lu = EtatEssai ? EtatEssai : (Src ? &Src->GetEtat() : nullptr);
			if (!Lu || !Lu->bValide)
			{
				return Couche;
			}
			const FHotPointEtatInterface& E = *Lu;
			// ---------------------------------------------------------------- lunette (T11) : tout noir autour d'un disque, croix fine
			// dessinée sous tout le reste de l'interface, sur l'écran entier
			if (E.bLunette)
			{
				const FVector2f T = GeoEcran.GetLocalSize();
				const float S = T.Y / 900.f;
				const FGeometry& Geo = GeoEcran;
				const FPeintre P{ Sortie, GeoEcran, Couche };
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const float Rayon = T.Y * 0.44f;
				const FLinearColor Noir(0.f, 0.f, 0.f, 1.f);
				P.Boite(0.f, 0.f, FMath::Max(0.f, C.X - Rayon), T.Y, Noir, 0.f);
				P.Boite(C.X + Rayon, 0.f, FMath::Max(0.f, T.X - C.X - Rayon), T.Y, Noir, 0.f);
				TArray<FVector2f> Anneau;
				for (int32 I = 0; I <= 96; ++I)
				{
					const float A = 2.f * UE_PI * I / 96.f;
					Anneau.Add(C + FVector2f(FMath::Cos(A), FMath::Sin(A)) * (Rayon + T.Y * 0.15f));
				}
				FSlateDrawElement::MakeLines(Sortie, Couche, Geo.ToPaintGeometry(), Anneau, ESlateDrawEffect::None, Noir, true, T.Y * 0.3f);
				const float Vide = 10.f * S, Fin = 1.5f * S, Gros = 5.f * S, Coupe = Rayon * 0.55f;
				for (const float Sens : { -1.f, 1.f })
				{
					// traits fins près du centre, épais au bord : la croix d'une lunette de chasse
					P.Boite(Sens > 0.f ? C.X + Vide : C.X - Coupe, C.Y - Fin * 0.5f, Coupe - Vide, Fin, Noir, 0.f);
					P.Boite(Sens > 0.f ? C.X + Coupe : C.X - Rayon, C.Y - Gros * 0.5f, Rayon - Coupe, Gros, Noir, 0.f);
					P.Boite(C.X - Fin * 0.5f, Sens > 0.f ? C.Y + Vide : C.Y - Coupe, Fin, Coupe - Vide, Noir, 0.f);
					P.Boite(C.X - Gros * 0.5f, Sens > 0.f ? C.Y + Coupe : C.Y - Rayon, Gros, Rayon - Coupe, Noir, 0.f);
				}
				P.Boite(C.X - 1.5f * S, C.Y - 1.5f * S, 3.f * S, 3.f * S, FLinearColor(0.9f, 0.05f, 0.03f, 1.f), 1.5f * S);
				Couche += 3;
			}

			// 07.3 : la marge d'écran (0 à 5 %, pour les télévisions qui rognent les bords) rentre les blocs collés aux bords ; la taille
			// de l'interface (75 à 125 %) grandit ou rapetisse chaque bloc vers son bord. Réglages du joueur (HotPointReglages).
			const FVector2f TE = GeoEcran.GetLocalSize();
			const FVector2f Marge = TE * (HotPointReglages::MargeEcran() / 100.f);
			const FGeometry Geo = GeoEcran.MakeChild(TE - 2.f * Marge, FSlateLayoutTransform(Marge));
			const FVector2f T = Geo.GetLocalSize();
			const float S = T.Y / 900.f * HotPointReglages::TailleInterface() / 100.f;   // le dessin fait 900 de haut : tout suit la hauteur de l'écran
			const FPeintre P{ Sortie, Geo, Couche };
			const FPeintre PE{ Sortie, GeoEcran, Couche };   // l'écran entier, sans marge : étiquettes posées sur le monde, bords assombris
			// les quatre ancrages : bord gauche, bord droit, centre, bord bas (mesures du dessin de 1600 × 900)
			auto XD = [&](float X) { return T.X - (1600.f - X) * S; };
			auto XC = [&](float X) { return T.X * 0.5f + (X - 800.f) * S; };
			auto YB = [&](float Y) { return T.Y - (900.f - Y) * S; };

			// ---------------------------------------------------------------- 01.9 : l'écran de fin (arrêté par l'armée, bilan) : plein écran, noir et or
			if (E.bEcranFin)
			{
				PE.Boite(0.f, 0.f, TE.X, TE.Y, FLinearColor(0.02f, 0.025f, 0.04f, 0.86f));
				P.Boite(XC(560.f), 300.f * S, 480.f * S, 3.f * S, FLinearColor(E.FinCouleur.R, E.FinCouleur.G, E.FinCouleur.B, 0.9f));
				P.Texte(HotPointUI::Majuscules(E.FinSousTitre), T.X * 0.5f, 318.f * S, 20.f * S, FLinearColor(1.f, 1.f, 1.f, 0.75f), "BoldCondensed", 1);
				P.Texte(E.FinTitre, T.X * 0.5f, 352.f * S, 64.f * S, E.FinCouleur, "BoldCondensed", 1);
				P.Texte(E.FinLigne, T.X * 0.5f, 452.f * S, 20.f * S, Blanc, "Regular", 1);
				if (!E.FinLigne2.IsEmpty())
				{
					P.Texte(E.FinLigne2, T.X * 0.5f, 488.f * S, 22.f * S, FLinearColor(0.91f, 0.73f, 0.29f, 1.f), "Bold", 1);
				}
				float YBas = 532.f;
				if (!E.FinLigne3.IsEmpty())
				{
					P.Texte(E.FinLigne3, T.X * 0.5f, 528.f * S, 24.f * S, FLinearColor(0.55f, 0.85f, 1.f, 1.f), "BoldCondensed", 1);
					YBas = 572.f;
				}
				P.Boite(XC(560.f), YBas * S, 480.f * S, 3.f * S, FLinearColor(E.FinCouleur.R, E.FinCouleur.G, E.FinCouleur.B, 0.9f));
				if (!E.FinBas.IsEmpty())
				{
					P.Texte(E.FinBas, T.X * 0.5f, (YBas + 22.f) * S, 18.f * S, FLinearColor(1.f, 1.f, 1.f, 0.7f), "BoldCondensed", 1);
				}
				return Couche;
			}
			// T89 : la carte de la ville (touche M) prend l'écran, sans arrêter la partie
			if (E.bGrandeCarte && E.ImageVille && E.CarteCoteCm > 0.0)
			{
				return PeindreGrandeCarte(E, Sortie, GeoEcran, Geo, Couche);
			}
			// Le décompte prend la place du chrono. Préserver la vue sur le capot et le viseur,
			// même si le joueur roule déjà pendant la préparation de la manche.
			if (E.bMiseEnPlace)
			{
				const FLinearColor Jaune = Couleur(255, 195, 46);
				const float X = XC(800.f);
				P.Boite(X - 133.f * S, 65.f * S, 266.f * S, 56.f * S, Couleur(8, 19, 32, 0.93f), 5.f * S);
				P.Boite(X - 129.f * S, 118.f * S, 258.f * S, 3.f * S, Jaune);
				P.Texte(TEXT("DÉPART DANS"), X - 46.f * S, 80.f * S, 22.f * S, Blanc, "BoldCondensed", 1);
				P.Texte(E.MiseCompte, X + 75.f * S, 69.f * S, 38.f * S, Jaune, "BoldItalic", 1);
				if (!E.MiseRecherches.IsEmpty())
				{
					const float Y = 114.f * S;
					float Largeur = 252.f * S;
					for (const FString& Prime : E.MiseRecherches)
					{
						Largeur = FMath::Max(Largeur, P.Mesure(Prime, 18.f * S, "BoldCondensed").X + 30.f * S);
					}
					P.Boite(24.f * S, Y, Largeur, (46.f + 29.f * E.MiseRecherches.Num()) * S, FondFort, 4.f * S);
					P.Texte(TEXT("LES PLUS RECHERCHÉS"), 38.f * S, Y + 9.f * S, 19.f * S, Jaune, "BoldCondensed");
					for (int32 I = 0; I < E.MiseRecherches.Num(); ++I)
					{
						P.Texte(E.MiseRecherches[I], 38.f * S, Y + (38.f + 29.f * I) * S, 18.f * S, Blanc, "BoldCondensed");
					}
				}
			}
			// ---------------------------------------------------------------- banc d'essai du corps : le réglage de saut en service (haut à gauche)
			if (CVarDiagnostics.GetValueOnGameThread() && !E.ReglageCorps.IsEmpty())
			{
				P.Texte(FString::Printf(TEXT("SAUT : %s  (F6)"), *HotPointUI::Majuscules(E.ReglageCorps)), 28.f * S, 26.f * S, 18.f * S, FLinearColor(1.f, 0.78f, 0.1f, 1.f), "BoldCondensed", 0, true);
			}
			// et l'interrupteur du tir (ancien, ou nouveau avec dispersion), juste dessous
			if (CVarDiagnostics.GetValueOnGameThread() && !E.ReglageTir.IsEmpty())
			{
				P.Texte(FString::Printf(TEXT("TIR : %s  (F7)"), *E.ReglageTir), 28.f * S, 50.f * S, 18.f * S, FLinearColor(1.f, 0.78f, 0.1f, 1.f), "BoldCondensed", 0, true);
			}
			// au volant (29/11) : la conduite en service, à la place du saut et du tir
			if (CVarDiagnostics.GetValueOnGameThread() && !E.ReglageConduite.IsEmpty())
			{
				P.Texte(FString::Printf(TEXT("CONDUITE : %s  (F12)"), *E.ReglageConduite), 28.f * S, 26.f * S, 18.f * S, FLinearColor(1.f, 0.78f, 0.1f, 1.f), "BoldCondensed", 0, true);
			}

			if (!E.NomGarage.IsEmpty() && !E.Corps.EstActif())
			{
				const FLinearColor Or(1.f, 0.78f, 0.1f, 1.f);
				const FString Titre = FString::Printf(TEXT("DÉPART   •   %d m"), E.DistanceGarageM);
				const float L = FMath::Max(148.f * S, PE.Mesure(E.NomGarage, 20.f * S, "BoldCondensed").X + 30.f * S);
				const float X = E.PositionGarage.X * TE.X, Y = E.PositionGarage.Y * TE.Y;
				if (X > L * 0.5f && X < TE.X - L * 0.5f && Y > 210.f * S && Y < TE.Y - 120.f * S)
				{
					PE.Boite(X - L * 0.5f, Y - 74.f * S, L, 58.f * S, FondFort, 8.f * S, Voile(Or, 0.65f), 1.5f * S);
					PE.Texte(Titre, X, Y - 68.f * S, 15.f * S, Or, "BoldCondensed", 1);
					PE.Texte(E.NomGarage, X, Y - 48.f * S, 20.f * S, Blanc, "BoldCondensed", 1);
					PE.Boite(X - 4.f * S, Y - 10.f * S, 8.f * S, 8.f * S, Or, 4.f * S, Encre, 1.f);
				}
			}

			// ---------------------------------------------------------------- 07.10 : étiquettes des corps à terre ou menottés (position : part de l'écran)
			for (const FHotPointEtiquetteCorps& Et : E.Etiquettes)
			{
				const FVector2f Ici(Et.Position.X * TE.X, Et.Position.Y * TE.Y);
				const float Taille = 17.f * S;
				const FVector2f M = PE.Mesure(Et.Texte, Taille, "BoldCondensed");
				const float LE = M.X + 20.f * S;
				const FLinearColor LisereEt = Et.bAllie ? FLinearColor(1.f, 0.78f, 0.1f, 0.9f) : Voile(Danger, 0.9f);
				PE.Boite(Ici.X - LE * 0.5f, Ici.Y - 30.f * S, LE, 26.f * S, FLinearColor(0.02f, 0.02f, 0.025f, 0.78f), 6.f * S, LisereEt, 1.5f * S);
				PE.Texte(Et.Texte, Ici.X, Ici.Y - 27.f * S, Taille, Blanc, "BoldCondensed", 1);
				PE.Texte(FString::Printf(TEXT("%.0f m"), Et.DistanceM), Ici.X, Ici.Y - 2.f * S, 14.f * S, Doux, "BoldCondensed", 1, true);
			}

			// ---------------------------------------------------------------- T01 : les points d'extraction ouverts (voleur vert, police bleu ; rouge « en cours »)
			for (const FHotPointMarqueExtraction& M : E.Extractions)
			{
				if (!M.bEcran) { continue; }
				// T89 : le nom du point est sur la carte (M) ; ici la marque, la distance et le temps qui reste
				const FVector2f TM = PE.Mesure(M.Detail, 14.f * S, "BoldCondensed");
				const float Demi = TM.X * 0.5f + 12.f * S;
				const FVector2f Ici(FMath::Clamp(M.Position.X * TE.X, Demi, FMath::Max(Demi, TE.X - Demi)), M.Position.Y * TE.Y);
				const FLinearColor C = M.bEnCours ? Danger : M.bZone ? Bleu : Vert;
				const float Cote = (M.bZone ? 22.f : 16.f) * S;
				PE.Boite(Ici.X - Cote * 0.5f, Ici.Y - Cote * 0.5f, Cote, Cote, Voile(C, M.bZone ? 0.35f : 0.9f), Cote * 0.5f, Encre, 2.f * S);
				PE.Boite(Ici.X - TM.X * 0.5f - 10.f * S, Ici.Y + 14.f * S, TM.X + 20.f * S, 24.f * S, FLinearColor(0.02f, 0.02f, 0.025f, 0.72f), 6.f * S);
				PE.Texte(M.Detail, Ici.X, Ici.Y + 17.f * S, 14.f * S, Doux, "BoldCondensed", 1, true);
			}
			// ---------------------------------------------------------------- T01 : sa barre d'extraction (30 s ; pause si une force debout voit le cercle)
			if (E.ExtrFait >= 0.f)
			{
				const float L = 380.f * S;
				const float X0 = TE.X * 0.5f - L * 0.5f;
				const float Y0 = TE.Y * 0.68f;
				const FLinearColor C = E.bExtrFini ? FLinearColor(1.f, 0.78f, 0.1f, 1.f) : E.bExtrPause ? Alerte : Vert;
				const FString Titre = E.bExtrFini ? FString(TEXT("BUTIN DÉPOSÉ"))
					: E.bExtrPause ? FString(TEXT("PAUSE : POLICE EN VUE"))
					: FString::Printf(TEXT("EXTRACTION · %.0f s"), FMath::Max(0.f, E.ExtrDuree - E.ExtrFait));
				PE.Boite(X0, Y0, L, 52.f * S, FondFort, 8.f * S);
				PE.Texte(Titre, TE.X * 0.5f, Y0 + 6.f * S, 18.f * S, C, "BoldCondensed", 1);
				PE.Boite(X0 + 14.f * S, Y0 + 34.f * S, L - 28.f * S, 8.f * S, Creux, 4.f * S);
				PE.Boite(X0 + 14.f * S, Y0 + 34.f * S, (L - 28.f * S) * FMath::Clamp(E.ExtrFait / E.ExtrDuree, 0.f, 1.f), 8.f * S, C, 4.f * S);
			}

			// ---------------------------------------------------------------- 07.8, 07.9 : la carte d'état du corps (bas, au centre), à la place de l'invite
			const FHotPointEcranCorps& EC = E.Corps;
			if (EC.EstActif())
			{
				const FLinearColor Or(1.f, 0.78f, 0.1f, 1.f);
				// les bords assombris : on comprend son état sans lire (rouge sombre à terre, bleu nuit sinon)
				const FLinearColor Bord = EC.Etat == EHotPointEtatCorpsEcran::ATerre || EC.Etat == EHotPointEtatCorpsEcran::Fini ? FLinearColor(0.16f, 0.f, 0.f, 1.f) : FLinearColor(0.f, 0.02f, 0.08f, 1.f);
				for (int32 Pas = 0; Pas < 6; ++Pas)
				{
					const float Ep = (18.f + Pas * 16.f) * S;
					const FLinearColor V = Voile(Bord, 0.11f);
					PE.Boite(0.f, 0.f, TE.X, Ep, V);
					PE.Boite(0.f, TE.Y - Ep, TE.X, Ep, V);
					PE.Boite(0.f, Ep, Ep, TE.Y - 2.f * Ep, V);
					PE.Boite(TE.X - Ep, Ep, Ep, TE.Y - 2.f * Ep, V);
				}
				const bool bGrise = !EC.RaisonGrisee.IsEmpty();
				const FString LigneAction = EC.Action.IsEmpty() ? FString() : (bGrise ? EC.Action + TEXT("   ") + EC.RaisonGrisee : EC.Action);
				float LargeurTexte = P.Mesure(EC.Titre, 36.f * S, "BoldCondensed").X;
				LargeurTexte = FMath::Max(LargeurTexte, P.Mesure(EC.Aide, 19.f * S, "BoldCondensed").X);
				LargeurTexte = FMath::Max(LargeurTexte, P.Mesure(EC.Aide2, 19.f * S, "BoldCondensed").X);
				LargeurTexte = FMath::Max(LargeurTexte, P.Mesure(LigneAction, 19.f * S, "BoldCondensed").X + 34.f * S);
				const bool bAnneau = EC.Anneau >= 0.f || !EC.Compteur.IsEmpty();
				const float Gauche = bAnneau ? 128.f * S : 26.f * S;
				const float Largeur = Gauche + LargeurTexte + 30.f * S;
				const float Haut = (EC.Action.IsEmpty() ? 128.f : 160.f) * S;
				const float X0 = XC(800.f) - Largeur * 0.5f;
				const float Y0 = YB(752.f) - Haut;
				P.Boite(X0, Y0, Largeur, Haut, FLinearColor(0.02f, 0.02f, 0.025f, 0.80f), 12.f * S, Voile(Or, 0.55f), 1.5f * S);
				P.Boite(X0, Y0 + 14.f * S, 4.f * S, Haut - 28.f * S, Or, 2.f * S);
				if (bAnneau)
				{
					// l'anneau d'or : ce qui reste du compte à rebours décidé par le serveur, le chiffre au centre
					const FVector2f Centre(X0 + 66.f * S, Y0 + Haut * 0.5f);
					const float R = 44.f * S;
					auto Arc = [&](float Part, const FLinearColor& Teinte, float Epaisseur)
					{
						TArray<FVector2f> Pts;
						const int32 N = FMath::Max(2, FMath::CeilToInt(64.f * Part));
						for (int32 I = 0; I <= N; ++I)
						{
							const float A = -HALF_PI + TWO_PI * Part * I / N;
							Pts.Add(Centre + FVector2f(FMath::Cos(A), FMath::Sin(A)) * R);
						}
						P.Lignes(Pts, Teinte, Epaisseur);
					};
					Arc(1.f, Creux, 7.f * S);
					if (EC.Anneau > 0.f)
					{
						Arc(FMath::Clamp(EC.Anneau, 0.f, 1.f), EC.Etat == EHotPointEtatCorpsEcran::ATerre && EC.Anneau < 0.25f ? Danger : Or, 7.f * S);
					}
					if (!EC.Compteur.IsEmpty())
					{
						P.Texte(EC.Compteur, Centre.X, Centre.Y - 16.f * S, 28.f * S, Blanc, "BoldCondensed", 1);
					}
				}
				const float XT = X0 + Gauche;
				float Y = Y0 + 16.f * S;
				P.Texte(EC.Titre, XT, Y, 36.f * S, Blanc, "BoldCondensed", 0, true);
				Y += 44.f * S;
				if (!EC.Aide.IsEmpty())
				{
					P.Texte(EC.Aide, XT, Y, 19.f * S, Doux);
					Y += 24.f * S;
				}
				if (!EC.Aide2.IsEmpty())
				{
					P.Texte(EC.Aide2, XT, Y, 19.f * S, Doux);
					Y += 24.f * S;
				}
				if (!EC.Action.IsEmpty())
				{
					Y += 6.f * S;
					// la touche dessinée, puis l'action ; grisée avec la raison quand ce n'est pas encore permis
					const float A = bGrise ? 0.45f : 1.f;
					P.Boite(XT, Y - 1.f * S, 26.f * S, 26.f * S, FLinearColor(0.f, 0.f, 0.f, 0.f), 5.f * S, Voile(Or, A), 2.f * S);
					P.Texte(EC.Touche, XT + 13.f * S, Y + 1.f * S, 19.f * S, Voile(Or, A), "BoldCondensed", 1);
					P.Texte(EC.Action, XT + 34.f * S, Y + 1.f * S, 19.f * S, Voile(Blanc, A));
					if (bGrise)
					{
						const float LA = P.Mesure(EC.Action + TEXT("   "), 19.f * S, "BoldCondensed").X;
						P.Texte(EC.RaisonGrisee, XT + 34.f * S + LA, Y + 1.f * S, 19.f * S, Alerte);
					}
					if (EC.ActionAvancee >= 0.f)
					{
						const float LB = Largeur - Gauche - 30.f * S;
						P.Boite(XT, Y + 30.f * S, LB, 5.f * S, Creux, 2.5f * S);
						P.Boite(XT, Y + 30.f * S, LB * FMath::Clamp(EC.ActionAvancee, 0.f, 1.f), 5.f * S, Or, 2.5f * S);
					}
				}
			}

			// ---------------------------------------------------------------- l'invite d'une action (bas, au centre) et la barre du maintien
			if (!E.Invite.IsEmpty() && !EC.EstActif())
			{
				const FString& Invite = E.Invite;
				const float Espace = FMath::Min(TE.X*.87f, 1040.f*S);
				float CorpsInvite = 24.f*S;
				FVector2f MesureInvite = P.Mesure(Invite,CorpsInvite,"BoldCondensed");
				if (MesureInvite.X > Espace)
				{
					CorpsInvite *= Espace / MesureInvite.X;
					MesureInvite = P.Mesure(Invite,CorpsInvite,"BoldCondensed");
				}
				const float L = MesureInvite.X + 46.f*S, H = MesureInvite.Y + 18.f*S;
				const float X = XC(800.f)-L*.5f, Y = YB(754.f)-H;
				const FLinearColor Signal = FLinearColor::FromSRGBColor(FColor(92,238,216));
				P.Boite(X,Y,L,H,FLinearColor(.002f,.008f,.017f,.88f),7.f*S);
				P.Boite(X+6.f*S,Y+7.f*S,3.f*S,H-14.f*S,Signal,1.5f*S);
				P.Texte(Invite,XC(800.f),Y+9.f*S,CorpsInvite,FLinearColor::White,"BoldCondensed",1);
				if (E.InviteAvancee >= 0.f)
				{
					const float Part = FMath::Clamp(E.InviteAvancee,0.f,1.f);
					P.Boite(X,YB(758.f),L,7.f*S,FondFort,3.f*S);
					if (Part > 0.f) P.Boite(X,YB(758.f),L*Part,7.f*S,Signal,3.f*S);
				}
			}

			// ---------------------------------------------------------------- bouclier et vie (bas à gauche, un peu de marge : photos du créateur)
			{
				auto Ligne = [&](float YMilieu, float Valeur, float Max, const FLinearColor& C, bool bBouclier)
				{
					const FPeintre PV{ Sortie, Geo, Couche, bBouclier ? E.Opa.Bouclier : E.Opa.Vie };
					const float YM = YB(YMilieu);
					const float XI = 46.f * S;
					if (bBouclier)
					{
						const FSlateRoundedBoxBrush Ecu(FLinearColor::White, FVector4(3.f * S, 3.f * S, 9.f * S, 9.f * S), PV.V(Blanc), 2.f * S);
						FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(18.f * S, 22.f * S), FSlateLayoutTransform(FVector2f(XI + 2.f * S, YM - 11.f * S))), &Ecu, ESlateDrawEffect::None, PV.V(Bleu));
					}
					else
					{
						PV.Boite(XI + 8.5f * S, YM - 8.f * S, 5.f * S, 16.f * S, Blanc, 2.5f * S, Encre, 1.f);
						PV.Boite(XI + 3.f * S, YM - 2.5f * S, 16.f * S, 5.f * S, Blanc, 2.5f * S, Encre, 1.f);
						PV.Boite(XI + 8.5f * S, YM - 7.f * S, 5.f * S, 14.f * S, Blanc, 2.5f * S);
					}
					const float XB = 82.f * S;
					const float Long = 226.f * S * FMath::Clamp(Max, 1.f, 200.f) / 100.f;      // 226 pour 100 points
					PV.Boite(XB, YM - 7.f * S, Long, 14.f * S, Couleur(0x0B, 0x0F, 0x1A, 0.45f), 7.f * S);
					PV.Boite(XB, YM - 7.f * S, Long, 14.f * S, Creux, 7.f * S);
					PV.Boite(XB, YM - 7.f * S, FMath::Max(Long * FMath::Clamp(Valeur / FMath::Max(Max, 1.f), 0.f, 1.f), 14.f * S * (Valeur > 0.f ? 1.f : 0.f)), 14.f * S, C, 7.f * S);
					PV.Texte(FString::FromInt(FMath::CeilToInt(FMath::Max(Valeur, 0.f))), XB + Long + 14.f * S, YM - 14.f * S, 24.f * S, bBouclier ? Blanc : C == Vert ? Blanc : C, "BoldCondensed", 0, true);
				};
				// menotté ou plaqué : le serveur garde la vie à 1 et intouchable ; un « 1 » rouge mentirait : l'état à la place (07.9)
				if (EC.Etat == EHotPointEtatCorpsEcran::Menotte || EC.Etat == EHotPointEtatCorpsEcran::Plaque || EC.Etat == EHotPointEtatCorpsEcran::Cellule)
				{
					P.Boite(46.f * S, YB(846.f) - 16.f * S, 180.f * S, 32.f * S, FLinearColor(0.02f, 0.02f, 0.025f, 0.80f), 8.f * S, Voile(FLinearColor(1.f, 0.78f, 0.1f, 1.f), 0.6f), 1.5f * S);
					P.Texte(EC.Titre, 46.f * S + 90.f * S, YB(846.f) - 13.f * S, 22.f * S, Blanc, "BoldCondensed", 1);
				}
				else
				{
					if (E.BouclierMax > 0.f)
					{
						Ligne(815.f, E.Bouclier, E.BouclierMax, Bleu, true);
					}
					Ligne(846.f, E.Vie, E.VieMax, E.Vie <= 25.f ? Danger : Vert, false);
				}
			}

			// ---------------------------------------------------------------- endurance (bas, au centre : un trait fin, sans fond)
			if (!E.bAuVolant && E.ReserveEndurance > 0.f && E.EnduranceVisible > 0.01f)
			{
				const float A = E.EnduranceVisible;
				const float X0 = XC(676.f);
				const float Y0 = YB(841.f);
				const FLinearColor Trait = Voile(Blanc, A);
				const FLinearColor Ombre = FLinearColor(Encre.R, Encre.G, Encre.B, 0.7f * A);
				auto Pt = [&](float X, float Y) { return FVector2f(X0 + X * S, Y0 + Y * S); };
				for (int32 Passe = 0; Passe < 2; ++Passe)
				{
					const FLinearColor& C = Passe == 0 ? Ombre : Trait;
					const float Ep = (Passe == 0 ? 4.4f : 2.4f) * S;
					P.Lignes({ Pt(6, 10), Pt(11, 7), Pt(15, 10), Pt(18, 11) }, C, Ep);
					P.Lignes({ Pt(11, 7), Pt(9, 13), Pt(13, 16), Pt(12, 22) }, C, Ep);
					P.Lignes({ Pt(9, 13), Pt(6, 16), Pt(2, 16) }, C, Ep);
				}
				P.Boite(Pt(13.f, 2.f).X, Pt(13.f, 2.f).Y, 4.f * S, 4.f * S, Trait, 2.f * S, Ombre, 1.f);
				const float Part = FMath::Clamp(E.Endurance / E.ReserveEndurance, 0.f, 1.f);
				const float XBarre = X0 + 34.f * S;
				const float LBarre = 230.f * S;
				P.Boite(XBarre - 1.f * S, Y0 + 9.f * S, LBarre + 2.f * S, 7.f * S, Ombre, 3.5f * S);
				P.Boite(XBarre, Y0 + 10.f * S, LBarre, 5.f * S, Voile(Couleur(0xFF, 0xFF, 0xFF, 0.35f), A), 2.5f * S);
				P.Boite(XBarre, Y0 + 10.f * S, LBarre * Part, 5.f * S, Voile(Part < 0.25f || E.bEssouffle ? Alerte : Blanc, A), 2.5f * S);
				if (E.bEssouffle)
				{
					P.Texte(TEXT("Essoufflé"), XC(800.f), Y0 - 24.f * S, 20.f * S, Voile(Alerte, A), "BoldCondensed", 1, true);
				}
			}

			// ---------------------------------------------------------------- munitions et cases d'armes (bas à droite) ; pas au volant
			if (!E.bAuVolant)
			{
				// Les cases : penchées, de droite à gauche, avec un peu de marge au bord (photos du créateur) ; l'arme en main a un bord
				// orange ; sous chaque case, sa touche si elle marche (1 et 2 changent d'arme ; la grenade n'a pas encore de touche à nous).
				float XFin = T.X - 22.f * S;
				const float YCases = YB(792.f);
				// les dessins une couche au-dessus des fonds : sur la même, Slate regroupe les boîtes pareilles et un fond les couvrait
				const FPeintre PDessin{ Sortie, Geo, Couche + 1, E.Opa.Cases };
				const FPeintre PCase{ Sortie, Geo, Couche, E.Opa.Cases };
				auto Case = [&](float Largeur, const TCHAR* Touche, bool bActive, int32 Quoi, int32 Nombre)
				{
					const float L = Largeur * S;
					const float X0 = XFin - L;
					const float Y0 = YCases;
					PCase.Biais(X0, Y0, L, 58.f * S, bActive ? Couleur(0x0B, 0x0F, 0x1A, 0.78f) : Couleur(0x0B, 0x0F, 0x1A, 0.60f), 6.f * S,
						bActive ? Alerte : Couleur(0xFF, 0xFF, 0xFF, 0.35f), (bActive ? 3.f : 1.5f) * S);
					const FLinearColor C = bActive ? Blanc : Doux;
					const FLinearColor Sombre = bActive ? Couleur(0xB9, 0xC2, 0xD4) : Couleur(0x8E, 0x98, 0xAE);
					auto B = [&](float X, float Y, float LL, float H, float Rayon = 1.f, bool bSombre = false) { PDessin.Boite(X0 + X * S, Y0 + Y * S, LL * S, H * S, bSombre ? Sombre : C, Rayon * S); };
					if (Quoi == 0)          // arme longue : crosse, boîtier, garde-main, canon, chargeur courbe, poignée, viseur
					{
						B(10, 23, 20, 11, 2.f, true); B(8, 27, 8, 13, 2.f, true);
						B(28, 21, 44, 11, 2.f); B(70, 23, 34, 8, 2.f, true); B(102, 25, 22, 4, 1.f);
						B(60, 31, 10, 16, 2.f, true); B(63, 44, 10, 6, 2.f, true);
						B(45, 31, 8, 13, 2.f); B(50, 16, 16, 5, 1.f, true); B(118, 20, 3, 6, 1.f);
					}
					else if (Quoi == 1)     // arme de poing : glissière, canon, poignée, pontet
					{
						B(18, 17, 50, 11, 2.f); B(64, 19, 8, 6, 1.f, true); B(22, 27, 15, 21, 3.f, true); B(37, 28, 12, 4, 2.f);
						B(46, 30, 3, 8, 1.f);
					}
					else                    // grenade : corps, bouchon, cuillère
					{
						B(17, 21, 26, 26, 13.f); B(24, 12, 12, 10, 2.f, true); B(35, 14, 11, 4, 2.f); B(43, 14, 4, 14, 2.f);
						PCase.Texte(FString::FromInt(Nombre), X0 + L - 9.f * S, Y0 + 35.f * S, 18.f * S, Blanc, "BoldCondensed", 2, true);
					}
					if (Touche)
					{
						PCase.Boite(X0 + L * 0.5f - 10.f * S, Y0 + 63.f * S, 20.f * S, 20.f * S, Blanc, 4.f * S, Encre, 1.f);
						PCase.Texte(Touche, X0 + L * 0.5f, Y0 + 64.f * S, 15.f * S, Encre, "BoldCondensed", 1);
					}
					XFin = X0 - 10.f * S;
				};
				const float XBord = XFin;
				if (E.Grenades >= 0)
				{
					Case(64.f, nullptr, false, 2, E.Grenades);
				}
				if (E.NombreArmes >= 2)
				{
					Case(86.f, TEXT("2"), E.CaseActive == 1, 1, 0);
				}
				if (E.NombreArmes >= 1 && E.bArmePrincipale)
				{
					Case(134.f, TEXT("1"), E.CaseActive == 0, E.bPrincipalePoing ? 1 : 0, 0);
				}

				// T86 : les cases effacées, les munitions glissent jusqu'au bord
				XFin = FMath::Lerp(XBord, XFin, E.Opa.Cases);
				if (E.bArmeEnMain)
				{
					// les munitions : « 26 | 120 » à gauche des cases, sans fond (photos du créateur)
					const bool bVide = E.Chargeur <= 0;
					const bool bQuart = !bVide && E.ChargeurMax > 0 && E.Chargeur * 4 <= E.ChargeurMax;
					const FLinearColor C = bVide ? Danger : (bQuart ? Alerte : Blanc);
					const FString Gros = FString::FromInt(FMath::Max(E.Chargeur, 0));
					const FString Petit = FString::Printf(TEXT("| %d"), FMath::Max(E.Reserve, 0));
					const float LG = P.Mesure(Gros, 42.f * S, "BoldCondensed").X;
					const float LP = P.Mesure(Petit, 32.f * S, "BoldCondensed").X;
					const float XDroit = XFin - 8.f * S;
					const float Y0 = YCases + 4.f * S;
					P.Texte(Petit, XDroit, Y0 + 9.f * S, 32.f * S, Couleur(0xFF, 0xFF, 0xFF, 0.9f), "BoldCondensed", 2, true);
					P.Texte(Gros, XDroit - LP - 8.f * S, Y0, 42.f * S, C, "BoldCondensed", 2, true);
					if (E.Rechargement >= 0.f)
					{
						// pendant le rechargement : la barre d'avancée, sous les chiffres
						const float LB = LG + LP + 8.f * S;
						P.Boite(XDroit - LB - 1.f * S, Y0 + 51.f * S, LB + 2.f * S, 7.f * S, FLinearColor(Encre.R, Encre.G, Encre.B, 0.7f), 3.5f * S);
						P.Boite(XDroit - LB, Y0 + 52.f * S, LB * FMath::Clamp(E.Rechargement, 0.f, 1.f), 5.f * S, Alerte, 2.5f * S);
					}
					else if ((bVide || bQuart) && E.Reserve > 0)
					{
						// le rappel « R Recharger », au-dessus des chiffres
						const FString Mot = TEXT("Recharger");
						const float LM = P.Mesure(Mot, 20.f * S, "BoldCondensed").X;
						P.Texte(Mot, XDroit, Y0 - 30.f * S, 20.f * S, C, "BoldCondensed", 2, true);
						P.Boite(XDroit - LM - 30.f * S, Y0 - 29.f * S, 22.f * S, 22.f * S, Blanc, 4.f * S, Encre, 1.f);
						P.Texte(TEXT("R"), XDroit - LM - 19.f * S, Y0 - 28.f * S, 16.f * S, Encre, "BoldCondensed", 1);
					}
				}
			}

			const FPeintre PCarte{ Sortie, Geo, Couche, E.Opa.Carte };
			// ---------------------------------------------------------------- boussole (haut, au centre : sans fond, le cap encadré)
			{
				const float XM = XC(800.f);
				const float ParDegre = 560.f * S / 150.f;
				const int32 Cap = ((FMath::RoundToInt(E.Cap) % 360) + 360) % 360;
				const FLinearColor Ombre = FLinearColor(Encre.R, Encre.G, Encre.B, 0.75f);
				for (int32 A = 0; A < 360; A += 15)
				{
					const float DX = FMath::FindDeltaAngleDegrees(E.Cap, static_cast<float>(A)) * ParDegre;
					if (FMath::Abs(DX) > 262.f * S || FMath::Abs(DX) < 40.f * S)
					{
						continue;
					}
					// un petit trait au-dessus de chaque repère
					PCarte.Boite(XM + DX - 1.5f * S, 13.f * S, 3.f * S, 8.f * S, Ombre);
					PCarte.Boite(XM + DX - 0.75f * S, 14.f * S, 1.5f * S, 6.f * S, Blanc);
					if (const TCHAR* Nom = NomDuCap(A))
					{
						PCarte.Texte(Nom, XM + DX, 24.f * S, 26.f * S, Blanc, "BoldCondensed", 1, true);
					}
					else
					{
						PCarte.Texte(FString::FromInt(A), XM + DX, 27.f * S, 22.f * S, Couleur(0xFF, 0xFF, 0xFF, 0.92f), "BoldCondensed", 1, true);
					}
				}
				// le cap : dans un cadre penché, un repère au-dessus
				const TCHAR* NomExact = NomDuCap(Cap);
				const FString Milieu = NomExact ? FString(NomExact) : FString::FromInt(Cap);
				const float LM = FMath::Max(P.Mesure(Milieu, 26.f * S, "BoldCondensed").X + 24.f * S, 54.f * S);
				PCarte.Biais(XM - LM * 0.5f, 22.f * S, LM, 34.f * S, Couleur(0x0B, 0x0F, 0x1A, 0.55f), 4.f * S, Blanc, 2.f * S);
				PCarte.Texte(Milieu, XM, 23.f * S, 26.f * S, Blanc, "BoldCondensed", 1, true);
				PCarte.Lignes({ FVector2f(XM - 5.f * S, 9.f * S), FVector2f(XM, 16.f * S), FVector2f(XM + 5.f * S, 9.f * S) }, Ombre, 4.f * S);
				PCarte.Lignes({ FVector2f(XM - 5.f * S, 9.f * S), FVector2f(XM, 16.f * S), FVector2f(XM + 5.f * S, 9.f * S) }, Blanc, 2.f * S);
			}

			// ---------------------------------------------------------------- 01.1 : le bandeau de la partie, sous la boussole (dessin officiel,
			// fiche 07 B2) : « VOLEURS 5/7 · 12:34 · POLICE 7/7 », puis le moment et le prochain ; noir et or
			if (!E.bMiseEnPlace && !E.Chrono.IsEmpty())
			{
				const float XM = XC(800.f);
				const FPeintre PPartie{ Sortie, Geo, Couche, E.Opa.Partie };
				const float Y0 = 64.f * S;
				const FLinearColor OrB(1.f, 0.78f, 0.1f, 1.f);
				const FString Voleurs = E.VoleursEnJeu >= 0 ? FString::Printf(TEXT("VOLEURS  %d/%d"), E.VoleursEnJeu, E.VoleursPlaces) : FString();
				const FString Police = E.PoliceDebout >= 0 ? FString::Printf(TEXT("POLICE  %d/%d"), E.PoliceDebout, E.PolicePlaces) : FString();
				const float LC = FMath::Max(P.Mesure(E.Chrono, 30.f * S, "BoldCondensed").X + 26.f * S, 84.f * S);
				const float LCote = 112.f * S;
				// le chrono au centre, encadré d'or ; les deux camps de chaque côté
				PPartie.Boite(XM - LC * 0.5f - LCote, Y0, LC + 2.f * LCote, 38.f * S, Couleur(0x0B, 0x0F, 0x1A, 0.72f), 4.f * S);
				PPartie.Boite(XM - LC * 0.5f, Y0, LC, 38.f * S, FLinearColor(0.f, 0.f, 0.f, 0.f), 4.f * S, OrB, 2.f * S);
				PPartie.Texte(E.Chrono, XM, Y0 + 2.f * S, 30.f * S, Blanc, "BoldCondensed", 1);
				if (!Voleurs.IsEmpty())
				{
					PPartie.Texte(Voleurs, XM - LC * 0.5f - LCote * 0.5f, Y0 + 8.f * S, 19.f * S, Blanc, "BoldCondensed", 1);
					PPartie.Texte(Police, XM + LC * 0.5f + LCote * 0.5f, Y0 + 8.f * S, 19.f * S, Bleu, "BoldCondensed", 1);
				}
				// le moment, et le prochain en or
				const FString Ligne = E.Prochain.IsEmpty() ? E.MomentTexte : E.MomentTexte + TEXT("   ·   ");
				const float LL = P.Mesure(Ligne, 17.f * S, "BoldCondensed").X;
				const float LP = E.Prochain.IsEmpty() ? 0.f : P.Mesure(E.Prochain, 17.f * S, "BoldCondensed").X;
				const float X0 = XM - (LL + LP) * 0.5f;
				PPartie.Texte(Ligne, X0, Y0 + 42.f * S, 17.f * S, Doux, "BoldCondensed", 0, true);
				if (!E.Prochain.IsEmpty())
				{
					PPartie.Texte(E.Prochain, X0 + LL, Y0 + 42.f * S, 17.f * S, OrB, "BoldCondensed", 0, true);
				}
				// 07.6 : la balance, orange (dollars extraits) contre bleu (compteur de la police), cachée à 0 contre 0
				if (E.BalanceVoleurs > 0 || E.BalancePolice > 0)
				{
					const float Lb = LC + 2.f * LCote, Xb = XM - Lb * 0.5f, Yb = Y0 + 61.f * S, Hb = 4.f * S;
					const float Part = static_cast<float>(E.BalanceVoleurs) / static_cast<float>(FMath::Max(1, E.BalanceVoleurs + E.BalancePolice));
					const FLinearColor Orange = Couleur(0xF2, 0x6A, 0x1B);
					PPartie.Boite(Xb, Yb, Lb * Part, Hb, Orange, 1.f * S);
					PPartie.Boite(Xb + Lb * Part, Yb, Lb * (1.f - Part), Hb, Bleu, 1.f * S);
					PPartie.Texte(FString::Printf(TEXT("%d $"), E.BalanceVoleurs), Xb, Yb + 5.f * S, 14.f * S, Orange, "BoldCondensed", 0, true);
					PPartie.Texte(FString::Printf(TEXT("%d $"), E.BalancePolice), Xb + Lb, Yb + 5.f * S, 14.f * S, Bleu, "BoldCondensed", 2, true);
				}
				if (!E.Service.IsEmpty())
				{
					PPartie.Texte(E.Service, XM, Y0 + 92.f * S, 17.f * S, Blanc, "BoldCondensed", 1, true);
				}
				if (!E.Guichet.IsEmpty())
				{
					PPartie.Boite(XM - 410.f * S, Y0 + 126.f * S, 820.f * S, 78.f * S, FLinearColor(0.01f,0.026f,0.04f,0.94f), 8.f * S);
					PPartie.Texte(E.Guichet, XM, Y0 + 136.f * S, 20.f * S, Blanc, "BoldCondensed", 1, true);
					PPartie.Texte(TEXT("←  →   Parcourir     ·     Entrée   Confirmer deux fois     ·     Éloigne-toi pour fermer"), XM, Y0 + 170.f * S, 16.f * S, OrB, "BoldCondensed", 1, true);
				}
				// 01.3 : les vies, un cran par vie (fiche 01 B2) : allumé en or, perdu en creux ; la dernière pulse en rouge
				if (E.Vies >= 0)
				{
					const float Lv = 22.f * S, Hv = 8.f * S, Ev = 6.f * S;
					const float Xv = XM - (E.ViesMax * Lv + (E.ViesMax - 1) * Ev) * 0.5f;
					const float Yv = Y0 + 66.f * S;
					const FLinearColor Rouge(0.92f, 0.18f, 0.14f, 1.f);
					const float Pulse = 0.55f + 0.45f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 6.f);
					for (int32 I = 0; I < E.ViesMax; ++I)
					{
						const float X = Xv + I * (Lv + Ev);
						if (I < E.Vies)
						{
							const FLinearColor Cv = E.Vies == 1 ? Rouge * FLinearColor(1.f, 1.f, 1.f, Pulse) : OrB;
							PPartie.Biais(X, Yv, Lv, Hv, Cv, 2.f * S, FLinearColor(0.f, 0.f, 0.f, 0.6f), 1.f * S);
						}
						else
						{
							PPartie.Biais(X, Yv, Lv, Hv, Couleur(0x0B, 0x0F, 0x1A, 0.55f), 2.f * S, FLinearColor(1.f, 1.f, 1.f, 0.35f), 1.f * S);
						}
					}
				}
				// 02.30 (GD §9 bis) : voleur mort, en attente de réanimation : son prix, les médecins, qui il regarde
				if (E.bAttenteReanimation)
				{
					const FLinearColor Rouge(0.92f, 0.18f, 0.14f, 1.f);
					const float Lp = 560.f * S, Xp = XM - Lp * 0.5f, Yp = 150.f * S, Hl = 26.f * S;
					const float Hp = 150.f * S + E.ReanimationMedecins.Num() * Hl;
					P.Boite(Xp, Yp, Lp, Hp, Couleur(0x0B, 0x0F, 0x1A, 0.82f), 6.f * S, Rouge, 2.f * S);
					P.Texte(E.bReanimationFinie ? TEXT("PLUS DE RÉANIMATION") : TEXT("MORT · EN ATTENTE DE RÉANIMATION"), XM, Yp + 12.f * S, 30.f * S, Rouge, "BoldCondensed", 1, true);
					P.Texte(E.bOnMeReanime ? FString(TEXT("UN COMPLICE TE RÉANIME…"))
						: FString::Printf(TEXT("UN VOLEUR PEUT TE RÉANIMER CHEZ UN MÉDECIN : %d $"), E.ReanimationPrix), XM, Yp + 50.f * S, 20.f * S, E.bOnMeReanime ? OrB : Blanc, "BoldCondensed", 1);
					float Y = Yp + 84.f * S;
					for (const FString& M : E.ReanimationMedecins)
					{
						P.Texte(M, XM, Y, 18.f * S, Doux, "BoldCondensed", 1);
						Y += Hl;
					}
					P.Texte(E.ReanimationRegarde.IsEmpty() ? FString(TEXT("PERSONNE À REGARDER")) : FString::Printf(TEXT("TU REGARDES %s"), *HotPointUI::Majuscules(E.ReanimationRegarde)),
						XM, Y + 6.f * S, 16.f * S, Doux, "BoldCondensed", 1);
				}
				// 07.20 bis : l'écran « Retour en jeu : choisis dans ta réserve » (fiche 07 (r)) : minuteur, réserve, plafond, « Valider »
				if (E.bRetour || E.RetourFondu > 0.f)
				{
					const float Ab = E.bRetour ? 1.f : FMath::Clamp(E.RetourFondu / 0.6f, 0.f, 1.f);
					const FLinearColor Fa(1.f, 1.f, 1.f, Ab);
					const FLinearColor Rouge(0.92f, 0.18f, 0.14f, 1.f);
					const int32 N = E.RetourArticles.Num();
					const float Lp = 640.f * S, Xp = XM - Lp * 0.5f, Yp = 196.f * S, Hl = 30.f * S;
					const float Hp = 196.f * S + FMath::Max(1, N) * Hl + 74.f * S;
					P.Boite(Xp, Yp, Lp, Hp, Couleur(0x0B, 0x0F, 0x1A, 0.9f * Ab), 6.f * S, OrB * Fa, 2.f * S);
					P.Texte(TEXT("RETOUR EN JEU"), XM, Yp + 12.f * S, 36.f * S, OrB * Fa, "BoldCondensed", 1, true);
					P.Texte(TEXT("CHOISIS DANS TA RÉSERVE"), XM, Yp + 52.f * S, 20.f * S, Blanc * Fa, "BoldCondensed", 1);
					// le minuteur : la barre se vide jusqu'à la réapparition d'office
					const float Yb = Yp + 84.f * S, Lb = Lp - 48.f * S;
					const float Part = FMath::Clamp(E.RetourReste / FMath::Max(1.f, E.RetourTotal), 0.f, 1.f);
					P.Boite(Xp + 24.f * S, Yb, Lb, 8.f * S, Couleur(0x26, 0x2B, 0x38, Ab), 3.f * S);
					P.Boite(Xp + 24.f * S, Yb, Lb * Part, 8.f * S, (E.RetourReste < 5.f ? Rouge : OrB) * Fa, 3.f * S);
					P.Texte(FString::Printf(TEXT("RÉAPPARITION DANS %d s"), FMath::CeilToInt32(E.RetourReste)), XM, Yb + 12.f * S, 17.f * S, Doux * Fa, "BoldCondensed", 1);
					// le kit de base, toujours donné
					float Y = Yb + 44.f * S;
					P.Texte(TEXT("KIT DE BASE · TOUJOURS DONNÉ"), Xp + 28.f * S, Y, 18.f * S, Doux * Fa, "BoldCondensed", 0);
					Y += Hl;
					if (N == 0)
					{
						P.Texte(TEXT("Ta réserve est vide : tu repars avec le kit de base."), Xp + 28.f * S, Y, 18.f * S, Blanc * Fa, "Regular", 0);
						Y += Hl;
					}
					for (int32 I = 0; I < N; ++I)
					{
						const bool bCoche = E.RetourCoches.IsValidIndex(I) && E.RetourCoches[I];
						if (I == E.RetourCurseur)
						{
							P.Boite(Xp + 16.f * S, Y - 3.f * S, Lp - 32.f * S, Hl - 2.f * S, FLinearColor(1.f, 0.78f, 0.1f, 0.16f * Ab), 3.f * S, OrB * Fa, 1.f * S);
						}
						P.Boite(Xp + 28.f * S, Y + 3.f * S, 16.f * S, 16.f * S, (bCoche ? OrB : FLinearColor(0.f, 0.f, 0.f, 0.f)) * Fa, 2.f * S, Blanc * Fa, 1.5f * S);
						P.Texte(E.RetourNoms.IsValidIndex(I) ? E.RetourNoms[I] : FString(), Xp + 56.f * S, Y, 19.f * S, (bCoche ? OrB : Blanc) * Fa, "BoldCondensed", 0);
						P.Texte(FString::Printf(TEXT("%s/ %d    %d $"), bCoche ? TEXT("1 ") : TEXT(""), E.RetourNb.IsValidIndex(I) ? E.RetourNb[I] : 0,
							E.RetourPrix.IsValidIndex(I) ? E.RetourPrix[I] : 0), Xp + Lp - 28.f * S, Y, 18.f * S, Doux * Fa, "BoldCondensed", 2);
						Y += Hl;
					}
					// valeur et plafond, la réponse du serveur, puis « Valider »
					const bool bTrop = E.RetourValeur > E.RetourPlafond;
					P.Texte(FString::Printf(TEXT("VALEUR %d $  ·  PLAFOND %d $"), E.RetourValeur, E.RetourPlafond), Xp + 28.f * S, Y + 6.f * S, 18.f * S, (bTrop ? Rouge : Blanc) * Fa, "BoldCondensed", 0);
					if (!E.RetourMessage.IsEmpty())
					{
						P.Texte(E.RetourMessage, Xp + Lp - 28.f * S, Y + 6.f * S, 16.f * S, (E.bRetourRetenu ? Doux : Rouge) * Fa, "Regular", 2);
					}
					const FString Valider = E.bRetourValide ? FString::Printf(TEXT("VALIDÉ · RÉAPPARITION DANS %d s"), FMath::CeilToInt32(FMath::Max(E.RetourValiderDans, 0.f)))
						: (E.RetourValiderDans > 0.f ? FString::Printf(TEXT("ENTRÉE : VALIDER  (dans %d s)"), FMath::CeilToInt32(E.RetourValiderDans)) : FString(TEXT("ENTRÉE : VALIDER")));
					const bool bPret = !E.bRetourValide && E.RetourValiderDans <= 0.f;
					P.Biais(XM - 150.f * S, Y + 34.f * S, 300.f * S, 30.f * S, (bPret ? OrB : Couleur(0x26, 0x2B, 0x38, 1.f)) * Fa, 3.f * S, FLinearColor(0.f, 0.f, 0.f, 0.6f * Ab), 1.f * S);
					P.Texte(Valider, XM, Y + 37.f * S, 19.f * S, (bPret ? Couleur(0x0B, 0x0F, 0x1A, 1.f) : Doux) * Fa, "BoldCondensed", 1);
					P.Texte(TEXT("HAUT / BAS : CHOISIR     ESPACE : PRENDRE OU LAISSER"), XM, Yp + Hp - 22.f * S, 14.f * S, Doux * Fa, "BoldCondensed", 1);
				}
			}

			// ---------------------------------------------------------------- T86 : le message (un seul, une ligne, 4 s au plus), sous la boussole ; sous le bandeau quand il est là
			if (!E.Message.EstVide() && E.MessageOpacite > 0.01f)
			{
				const FPeintre PM{ Sortie, Geo, Couche, E.MessageOpacite };
				const float H = 34.f * S;
				// trop long : les lettres rapetissent, jamais coupées
				const float LTexte = PM.Mesure(E.Message.Texte, 20.f * S, "BoldCondensed").X;
				const float Reduit = FMath::Min(1.f, 620.f * S / FMath::Max(1.f, LTexte));
				const float LK = PM.Mesure(E.Message.Cartouche, 17.f * S, "BoldCondensed").X + 24.f * S;
				const float L = LK + LTexte * Reduit + 30.f * S;
				const float X0 = XC(800.f) - L * 0.5f;
				const float Y0 = (E.bMiseEnPlace ? 132.f : FMath::Lerp(68.f, 190.f, E.Chrono.IsEmpty() ? 0.f : E.Opa.Partie)) * S;
				PM.Boite(X0, Y0, L, H, FondFort, 4.f * S);
				PM.Boite(X0, Y0, LK, H, E.Message.Couleur, 4.f * S);
				PM.Texte(E.Message.Cartouche, X0 + LK * 0.5f, Y0 + 6.f * S, 17.f * S, Blanc, "BoldCondensed", 1, true);
				PM.Texte(E.Message.Texte, X0 + LK + 15.f * S, Y0 + (4.f + 12.f * (1.f - Reduit)) * S, 20.f * S * Reduit, Blanc, "BoldCondensed", 0, true);
			}

			// ---------------------------------------------------------------- mini-carte ronde et quartier (haut à droite, un peu de marge)
			const float DCarte = 190.f * S;
			const float XCarte = T.X - DCarte - 26.f * S;
			const float YCarte = 22.f * S;
			float YColonne = YCarte;
			if (const FSlateBrush* Carte = EtatEssai ? CarteEssai : Src->GetPinceauCarte())
			{
				FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(DCarte, DCarte), FSlateLayoutTransform(FVector2f(XCarte, YCarte))), Carte, ESlateDrawEffect::None, PCarte.V(FLinearColor::White));
				// 07.11 / 07.12 : les points chauds reçus du serveur (police : tous les recherchés ; voleur : le sien), un anneau au rayon
				// actuel coupé au bord du rond ; hors de la carte, un repère sur le bord dans sa direction ; joueur dedans : le bord du rond se teinte
				{
					const FVector2f CentreCarte(XCarte + DCarte * 0.5f, YCarte + DCarte * 0.5f);
					const float RCarte = DCarte * 0.5f - 3.f * S;
					const int32 N = FMath::Min(FMath::Min(E.PisteOff.Num(), E.PisteRayon.Num()), FMath::Min(E.PisteTeinte.Num(), E.PisteLieu.Num()));
					for (int32 I = 0; I < N; ++I)
					{
						const FVector2f O = E.PisteOff[I] * DCarte;
						const float Rp = FMath::Max(E.PisteRayon[I] * DCarte, 4.f * S);
						const FLinearColor Teinte = E.PisteTeinte[I];
						TArray<FVector2f> Trait;
						bool bVu = false;
						for (int32 K = 0; K <= 72; ++K)
						{
							const float A = 2.f * PI * K / 72.f;
							const FVector2f Q = O + FVector2f(FMath::Cos(A), FMath::Sin(A)) * Rp;
							if (Q.Size() <= RCarte)
							{
								Trait.Add(CentreCarte + Q);
								continue;
							}
							if (Trait.Num() >= 2)
							{
								P.Lignes(Trait, Teinte, 3.f * S);
								bVu = true;
							}
							Trait.Reset();
						}
						if (Trait.Num() >= 2)
						{
							P.Lignes(Trait, Teinte, 3.f * S);
							bVu = true;
						}
						if (!bVu && O.Size() < Rp)
						{
							// toute la carte est dans la zone de recherche
							TArray<FVector2f> Bord;
							for (int32 K = 0; K <= 72; ++K)
							{
								const float A = 2.f * PI * K / 72.f;
								Bord.Add(CentreCarte + FVector2f(FMath::Cos(A), FMath::Sin(A)) * (RCarte - 2.f * S));
							}
							P.Lignes(Bord, Voile(Teinte, 0.7f), 5.f * S);
						}
						if (O.Size() <= RCarte)
						{
							const float D = (E.PisteLieu[I] ? 6.f : 4.f) * S;
							P.Boite(CentreCarte.X + O.X - D, CentreCarte.Y + O.Y - D, 2.f * D, 2.f * D, Teinte, E.PisteLieu[I] ? 1.f * S : D, Encre, 1.f);
						}
						else if (O.Size() - Rp > 0.f)
						{
							const FVector2f B = CentreCarte + O.GetSafeNormal() * (RCarte - 6.f * S);
							P.Boite(B.X - 6.f * S, B.Y - 6.f * S, 12.f * S, 12.f * S, Teinte, 6.f * S, Encre, 1.5f * S);
						}
					}
				}
				// la flèche du joueur : le nord est en haut de la carte, la flèche tourne avec le personnage
				const float R = FMath::DegreesToRadians(E.CapPerso);
				const FVector2f Centre(XCarte + DCarte * 0.5f, YCarte + DCarte * 0.5f);
				auto Tourne = [&](float X, float Y) { return Centre + FVector2f(X * FMath::Cos(R) - Y * FMath::Sin(R), X * FMath::Sin(R) + Y * FMath::Cos(R)) * S; };
				const TArray<FVector2f> Fleche = { Tourne(0, -11), Tourne(9, 10), Tourne(0, 5), Tourne(-9, 10), Tourne(0, -11) };
				PCarte.Lignes(Fleche, Encre, 6.f * S);
				PCarte.Lignes({ Tourne(0, -10), Tourne(0, 4) }, Alerte, 7.f * S);
				PCarte.Lignes(Fleche, Alerte, 3.f * S);
				// GD §9 bis : les médecins clandestins (voleurs) : croix verte ouverte, orange occupée, grise fermée ; hors de la carte, sur
				// son bord (dans leur direction). Plus grosses quand un complice attend sa réanimation
				for (int32 I = 0; I < E.MedecinsCarteOff.Num() && I < E.MedecinsCarteEtat.Num(); ++I)
				{
					FVector2f O = E.MedecinsCarteOff[I] * DCarte;
					const float Bord = DCarte * 0.5f - 10.f * S;
					if (O.Size() > Bord)
					{
						O = O.GetSafeNormal() * Bord;
					}
					const FVector2f C = Centre + O;
					const float D = (E.bComplicesAttendent ? 9.f : 6.f) * S;
					const uint8 Et = E.MedecinsCarteEtat[I];
					const FLinearColor Teinte = Et == 0 ? Couleur(0x3D, 0xDC, 0x84) : (Et == 1 ? Couleur(0xFF, 0xB0, 0x3D) : Couleur(0x9A, 0x9A, 0x9A));
					P.Boite(C.X - D - 2.f * S, C.Y - D - 2.f * S, 2.f * (D + 2.f * S), 2.f * (D + 2.f * S), Encre, 3.f * S);
					P.Boite(C.X - D, C.Y - D * 0.33f, 2.f * D, D * 0.66f, Teinte, 1.f * S);
					P.Boite(C.X - D * 0.33f, C.Y - D, D * 0.66f, 2.f * D, Teinte, 1.f * S);
				}
				if (E.RepereCm.IsSet())
				{
					FVector2f O = E.RepereMini * DCarte;
					const float Bord = DCarte * .5f - 9.f * S;
					if (O.Size() > Bord) { O = O.GetSafeNormal() * Bord; }
					const FVector2f C = Centre + O;
					const FVector2f DX(6.f * S, 0.f), Droit(0.f, 7.f * S);
					const TArray<FVector2f> Points = { C - Droit, C + DX, C + Droit, C - DX, C - Droit };
					PCarte.Lignes(Points, Encre, 6.f * S);
					PCarte.Lignes(Points, Couleur(255, 123, 75), 3.f * S);
				}
				// la touche de la grande carte, sur le bord du rond
				PCarte.Boite(XCarte + DCarte - 20.f * S, YCarte - 6.f * S, 26.f * S, 26.f * S, Blanc, 5.f * S, Encre, 1.f);
				PCarte.Texte(TEXT("M"), XCarte + DCarte - 7.f * S, YCarte - 4.f * S, 18.f * S, Encre, "BoldCondensed", 1);
				YColonne = YCarte + DCarte + 8.f * S;
			}
			// 03.4 / 03.5 : la hauteur du panneau de droite (chaleur du voleur, plus haute s'il est recherché ; recherchés en ville pour la police)
			const float HChaleur = E.bPolice ? ((E.NbRecherches > 0 ? 70.f : 48.f) + 8.f) * S
				: (E.Chaleur >= 0.f ? ((E.bRecherche ? 94.f : 56.f) + 8.f) * S : 0.f);
			const FPeintre PCh{ Sortie, Geo, Couche, E.bPolice ? E.Opa.Recherches : E.Opa.Chaleur };
			if (E.bPolice)
			{
				// 03.4 / 07.12 : la police n'a pas de chaleur : elle voit combien de recherchés sont en ville, et les 3 premiers
				const float L = 220.f * S;
				const float X0 = XCarte + DCarte * 0.5f - L * 0.5f;
				PCh.Boite(X0, YColonne, L, HChaleur - 8.f * S, Fond, 4.f * S);
				PCh.Texte(TEXT("RECHERCHÉS EN VILLE"), X0 + 12.f * S, YColonne + 11.f * S, 16.f * S, Blanc, "BoldCondensed");
				PCh.Texte(FString::FromInt(E.NbRecherches), X0 + L - 12.f * S, YColonne + 6.f * S, 24.f * S, E.NbRecherches > 0 ? Danger : Blanc, "BoldCondensed", 2);
				if (!E.NomsRecherches.IsEmpty())
				{
					PCh.Texte(E.NomsRecherches, X0 + 12.f * S, YColonne + 42.f * S, 15.f * S, Danger, "Bold");
				}
			}
			else if (E.Chaleur >= 0.f)
			{
				// LA CHALEUR (dessin officiel du 14/11) : panneau de 220, « CHALEUR » et le chiffre, puis 4 segments de 25 points ;
				// le segment en cours se remplit, les suivants restent en creux. Le chrono et l'argent viendront au-dessus avec de vraies valeurs.
				const float L = 220.f * S;
				const float X0 = XCarte + DCarte * 0.5f - L * 0.5f;
				const FLinearColor Chaud = Couleur(0xFF, 0x7A, 0x3D);
				PCh.Boite(X0, YColonne, L, HChaleur - 8.f * S, Fond, 4.f * S);
				PCh.Texte(TEXT("CHALEUR"), X0 + 12.f * S, YColonne + 9.f * S, 16.f * S, Blanc, "BoldCondensed");
				if (E.bRecherche)
				{
					// 03.5 (GD §5) : la posture (« armé » : la police IA tire ; « à interpeller » : elle plaque et menotte) et la barre
					// « Se faire oublier » (pleine : un palier de moins)
					PCh.Texte(E.bArme ? TEXT("ARMÉ : LA POLICE TIRE") : TEXT("À INTERPELLER"), X0 + 12.f * S, YColonne + 52.f * S, 14.f * S,
						E.bArme ? Couleur(0xFF, 0x3D, 0x3D) : Alerte, "BoldCondensed");
					PCh.Texte(TEXT("SE FAIRE OUBLIER"), X0 + 12.f * S, YColonne + 71.f * S, 12.f * S, FLinearColor(1.f, 1.f, 1.f, 0.7f), "BoldCondensed");
					const float XB = X0 + 112.f * S;
					const float LB = X0 + L - 12.f * S - XB;
					PCh.Boite(XB, YColonne + 75.f * S, LB, 6.f * S, Creux, 3.f * S);
					PCh.Boite(XB, YColonne + 75.f * S, LB * FMath::Clamp(E.Oubli, 0.f, 1.f), 6.f * S, Couleur(0x6B, 0xD4, 0xFF), 3.f * S);
				}
				PCh.Texte(FString::FromInt(FMath::CeilToInt(FMath::Clamp(E.Chaleur, 0.f, 100.f))), X0 + L - 12.f * S, YColonne + 4.f * S, 22.f * S, Blanc, "BoldCondensed", 2);
				const float Ecart = 4.f * S;
				const float LS = (L - 24.f * S - 3.f * Ecart) / 4.f;
				for (int32 I = 0; I < 4; ++I)
				{
					const float XS = X0 + 12.f * S + I * (LS + Ecart);
					const float Part = FMath::Clamp((E.Chaleur - I * 25.f) / 25.f, 0.f, 1.f);
					PCh.Boite(XS, YColonne + 36.f * S, LS, 10.f * S, Creux, 2.f * S);
					PCh.Boite(XS, YColonne + 36.f * S, LS * Part, 10.f * S, Chaud, 2.f * S);
				}
			}
			// T86 : en détail, à la demande seulement (TAB) ; au moment où ils arrivent, le message les dit
			const FPeintre PDetail{ Sortie, Geo, Couche, E.Opa.Details };
			if (E.RenfortPct > 0)
			{
				// GD §9 bis « RENFORT » : il a rejoint le camp en sous-nombre : +30 % d'XP et d'argent, rappelé toute la partie
				const FString Txt = FString::Printf(TEXT("RENFORT  +%d %% XP ET $"), E.RenfortPct);
				const float L = P.Mesure(Txt, 15.f * S, "BoldCondensed").X + 28.f * S;
				const float X0 = XCarte + DCarte * 0.5f - L * 0.5f;
				const float Y0 = YColonne + HChaleur;
				PDetail.Boite(X0, Y0, L, 26.f * S, Couleur(0x0B, 0x0F, 0x1A, 0.80f), 13.f * S);
				PDetail.Texte(Txt, X0 + 14.f * S, Y0 + 4.f * S, 15.f * S, Couleur(0xFF, 0xC8, 0x3D), "BoldCondensed");
			}
			if (!E.Trahi.IsEmpty() && !(E.Message.Cle == TEXT("REPERE") && !E.Message.EstVide() && E.MessageOpacite > 0.01f))
			{
				// 07.11 : ce qui a trahi le voleur, sous sa chaleur (il voit ce que la police sait de lui, R2)
				const float L = P.Mesure(E.Trahi, 15.f * S, "BoldCondensed").X + 28.f * S;
				const float X0 = FMath::Min(XCarte + DCarte * 0.5f - L * 0.5f, T.X - L - 12.f * S);
				const float Y0 = YColonne + HChaleur + (E.RenfortPct > 0 ? 34.f * S : 0.f);
				PDetail.Boite(X0, Y0, L, 26.f * S, FondFort, 13.f * S);
				PDetail.Texte(E.Trahi, X0 + 14.f * S, Y0 + 4.f * S, 15.f * S, Danger, "BoldCondensed");
			}
			if (!E.FilCentral.IsEmpty())
			{
				// 07.12 : le fil écrit du central (police seulement, R3) : 4 appels au plus, les plus frais en haut ; aucune voix (P1)
				const float X0 = 28.f * S;
				float Y0 = 210.f * S;
				PDetail.Texte(TEXT("CENTRAL"), X0, Y0, 16.f * S, Alerte, "BoldCondensed", 0, true);
				Y0 += 24.f * S;
				for (const FString& Appel : E.FilCentral)
				{
					const float L = P.Mesure(Appel, 16.f * S, "Bold").X + 26.f * S;
					PDetail.Boite(X0, Y0, L, 28.f * S, FondFort, 4.f * S);
					PDetail.Boite(X0, Y0, 4.f * S, 28.f * S, Alerte, 2.f * S);
					PDetail.Texte(Appel, X0 + 14.f * S, Y0 + 4.f * S, 16.f * S, Blanc, "Bold");
					Y0 += 34.f * S;
				}
			}

			// ---------------------------------------------------------------- réticule (centre de l'écran)
			// Dynamique : son ouverture est la dispersion du tir à cet instant (elle s'ouvre avec le déplacement, le saut et le tir,
			// se referme à l'arrêt et en visée). Croix fine pour l'arme longue, plus courte et serrée avec un point pour l'arme de
			// poing, simple point sans arme. Trait blanc à contour sombre : lisible sur clair et sur sombre. Caché dans le viseur.
			// T86 : rien sans arme en main (15 §3.1)
			if (!E.bDansLeViseur && !E.bLunette && !E.bAuVolant && E.bArmeEnMain && E.Famille != 0)
			{
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const FSlateBrush* Plein = FCoreStyle::Get().GetBrush("WhiteBrush");
				auto Trait = [&](float X, float Y, float L, float H, const FLinearColor& Teinte)
				{
					// contour sombre d'un pixel du dessin, puis le trait clair
					FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f((L + 2.f) * S, (H + 2.f) * S), FSlateLayoutTransform(FVector2f(C.X + (X - 1.f) * S, C.Y + (Y - 1.f) * S))),
						Plein, ESlateDrawEffect::None, FLinearColor(Encre.R, Encre.G, Encre.B, 0.9f));
					FSlateDrawElement::MakeBox(Sortie, Couche + 1, Geo.ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(FVector2f(C.X + X * S, C.Y + Y * S))),
						Plein, ESlateDrawEffect::None, Teinte);
				};
				const float PxParDeg = HotPointArmesDonnees::Reglages().reticule_px_par_deg;
				// le modèle d'arme : l'ouverture est le rayon VRAI du cône à l'écran = (demi-largeur de l'écran) x tan(dispersion) / tan(demi-champ)
				// (à 90° de champ sur 1 920 points : 50 points pour 3°, 152 pour 9°, 257 pour 15°), en unités du dessin
				const float RayonModele = T.X * 0.5f * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(E.DispersionDeg, 0.f, 60.f)))
					/ FMath::Max(0.1f, FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(E.ChampDeg, 10.f, 170.f) * 0.5f))) / FMath::Max(0.01f, S);
				{
					const bool bLongue = E.Famille == 1;
					const float Ecart = E.bReticuleDuModele ? FMath::Clamp(RayonModele, bLongue ? 4.f : 3.f, 400.f) : FMath::Clamp(E.DispersionDeg * PxParDeg, bLongue ? 4.f : 3.f, 90.f);
					// (un cône large : des traits un peu plus longs, et un point au centre pour garder le point visé)
					const float Long = (bLongue ? 9.f : 6.f) * (E.bReticuleDuModele ? FMath::Clamp(1.f + Ecart / 120.f, 1.f, 2.5f) : 1.f);
					Trait(-1.f, -Ecart - Long, 2.f, Long, Blanc);
					Trait(-1.f, Ecart, 2.f, Long, Blanc);
					Trait(-Ecart - Long, -1.f, Long, 2.f, Blanc);
					Trait(Ecart, -1.f, Long, 2.f, Blanc);
					if (!bLongue || (E.bReticuleDuModele && Ecart > 24.f))
					{
						Trait(-1.f, -1.f, 2.f, 2.f, Blanc);
					}
				}
			}
			// la marque de touche, confirmée par le serveur (02/12) : aussi en visée et dans le viseur, brève (0,25 s), seulement quand une
			// balle porte ; blanche au corps, rouge à la tête. Ce n'est pas une aide à viser : elle n'apparaît qu'après la touche.
			if (!E.bAuVolant && E.MarqueTouche > 0.01f)
			{
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const float A = FMath::Clamp(E.MarqueTouche * 1.6f, 0.f, 1.f);
				// fiche 02 (m) : la mise à terre : plus grande, plus épaisse, rouge (le coup qui compte se voit d'un coup d'œil)
				const float Grand = E.bMarqueATerre ? 1.6f : 1.f;
				const float D0 = (7.f + (1.f - E.MarqueTouche) * 3.f) * Grand;
				const float Long = 8.f * Grand;
				for (int32 K = 0; K < 4; ++K)
				{
					const float SX = (K & 1) ? 1.f : -1.f;
					const float SY = (K & 2) ? 1.f : -1.f;
					P.Lignes({ C + FVector2f(SX * D0, SY * D0) * S, C + FVector2f(SX * (D0 + Long), SY * (D0 + Long)) * S }, FLinearColor(Encre.R, Encre.G, Encre.B, A), (E.bMarqueATerre ? 5.5f : 4.f) * S);
					const FLinearColor Teinte = (E.bMarqueTete || E.bMarqueATerre) ? FLinearColor(0.95f, 0.12f, 0.08f, A) : FLinearColor(1.f, 1.f, 1.f, A);
					P.Lignes({ C + FVector2f(SX * D0, SY * D0) * S, C + FVector2f(SX * (D0 + Long), SY * (D0 + Long)) * S }, Teinte, (E.bMarqueATerre ? 3.f : 2.f) * S);
				}
			}
			// 03.5 / 07.11 : un policier IA te repère : un arc de points autour du viseur, tourné vers lui, qui se remplit avec sa jauge
			// (jaune → rouge). En points (des petites boîtes, comme les panneaux) : les lignes de Slate n'apparaissaient pas sur l'image.
			if (!E.bAuVolant && E.Reperage > 0.01f)
			{
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const float Rayon = 70.f * S;
				const int32 NbPoints = 9;
				const float Part = FMath::Clamp(E.Reperage, 0.f, 1.f);
				const FLinearColor Plein = FMath::Lerp(FLinearColor(1.f, 0.78f, 0.1f, 1.f), FLinearColor(1.f, 0.15f, 0.1f, 1.f), Part);
				for (int32 K = 0; K < NbPoints; ++K)
				{
					const float Ang = E.ReperageAngle + FMath::DegreesToRadians(-20.f + 40.f * K / (NbPoints - 1));
					const FVector2f Q = C + FVector2f(FMath::Sin(Ang), -FMath::Cos(Ang)) * Rayon;
					const bool bRempli = (K + 0.5f) / NbPoints <= Part;
					P.Boite(Q.X - 4.f * S, Q.Y - 4.f * S, 8.f * S, 8.f * S, FLinearColor(Encre.R, Encre.G, Encre.B, 0.6f), 4.f * S);
					P.Boite(Q.X - 2.5f * S, Q.Y - 2.5f * S, 5.f * S, 5.f * S, bRempli ? Plein : FLinearColor(1.f, 1.f, 1.f, 0.35f), 2.5f * S);
				}
			}
			// T30 : la roue des appels radio, autour du viseur
			for (int32 I = 0; I < E.Radio.Num(); ++I)
			{
				const float Ang = UE_TWO_PI * I / E.Radio.Num();
				const FVector2f Q(T.X * 0.5f + FMath::Sin(Ang) * 250.f * S, T.Y * 0.5f - FMath::Cos(Ang) * 150.f * S);
				const bool bIci = I == E.RadioChoix;
				const bool bPret = E.Radio[I].AttenteS <= 0.f;
				const FString Nom = bPret ? E.Radio[I].Nom : FString::Printf(TEXT("%s  %d"), *E.Radio[I].Nom, FMath::CeilToInt32(E.Radio[I].AttenteS));
				P.Boite(Q.X - 95.f * S, Q.Y - 19.f * S, 190.f * S, 38.f * S, FLinearColor(Encre.R, Encre.G, Encre.B, 0.82f), 6.f * S, bIci ? FLinearColor(1.f, 0.78f, 0.2f, 1.f) : FLinearColor(1.f, 1.f, 1.f, 0.15f), (bIci ? 3.f : 1.f) * S);
				P.Texte(Nom, Q.X, Q.Y - 11.f * S, 19.f * S, FLinearColor(1.f, 1.f, 1.f, bPret ? 1.f : 0.4f), "BoldCondensed", 1);
			}
			// T28 : le carnet tenu ouvert : les dossiers des recherchés, à gauche, loin du viseur
			if (E.bCarnetOuvert)
			{
				const float X = 40.f * S, L = 470.f * S;
				float Y = 190.f * S, H = 46.f * S;
				for (const FHotPointEtatInterface::FDossierIci& D : E.Dossiers) { H += (30.f + 22.f * D.Lignes.Num()) * S; }
				if (E.Dossiers.IsEmpty()) { H += 28.f * S; }
				P.Boite(X, Y, L, H, FLinearColor(Encre.R, Encre.G, Encre.B, 0.82f), 8.f * S);
				P.Texte(TEXT("DOSSIERS DES RECHERCHÉS"), X + 16.f * S, Y + 10.f * S, 20.f * S, FLinearColor(1.f, 0.78f, 0.2f, 1.f));
				Y += 40.f * S;
				if (E.Dossiers.IsEmpty()) { P.Texte(TEXT("Aucun recherché"), X + 16.f * S, Y, 17.f * S, FLinearColor(1.f, 1.f, 1.f, 0.7f)); }
				for (const FHotPointEtatInterface::FDossierIci& D : E.Dossiers)
				{
					P.Texte(D.Titre, X + 16.f * S, Y, 20.f * S, D.bIdentifie ? FLinearColor(1.f, 0.3f, 0.22f, 1.f) : FLinearColor::White);
					Y += 26.f * S;
					for (const FString& Ligne : D.Lignes) { P.Texte(Ligne, X + 16.f * S, Y, 16.f * S, FLinearColor(1.f, 1.f, 1.f, 0.8f)); Y += 22.f * S; }
					Y += 4.f * S;
				}
			}
			// T49 : l'anneau tenu ouvert : ses clés, la souris choisit la clé puis ce qu'il en fait
			if (E.bTrousseau)
			{
				const float X = 40.f * S, L = 470.f * S, Pas = 44.f * S;
				float Y = 190.f * S;
				const FLinearColor Or(1.f, 0.78f, 0.2f, 1.f);
				P.Boite(X, Y, L, 50.f * S + Pas * FMath::Max(1, E.Cles.Num()) + 34.f * S, FLinearColor(Encre.R, Encre.G, Encre.B, 0.82f), 8.f * S);
				P.Texte(FString::Printf(TEXT("TROUSSEAU  %d / %d"), E.Cles.Num(), E.PlacesCles), X + 16.f * S, Y + 10.f * S, 20.f * S, Or);
				Y += 44.f * S;
				if (E.Cles.IsEmpty()) { P.Texte(TEXT("Aucune clé"), X + 16.f * S, Y + 8.f * S, 17.f * S, FLinearColor(1.f, 1.f, 1.f, 0.7f)); Y += Pas; }
				for (int32 I = 0; I < E.Cles.Num(); ++I)
				{
					const FHotPointEtatInterface::FCleIci& C = E.Cles[I];
					const bool bIci = I == E.ChoixCle;
					if (bIci) { P.Boite(X + 8.f * S, Y, L - 16.f * S, Pas - 4.f * S, FLinearColor(1.f, 1.f, 1.f, 0.08f), 6.f * S, Or, 2.f * S); }
					P.Texte(C.Nom, X + 18.f * S, Y + 9.f * S, 17.f * S, FLinearColor::White);
					P.Texte(C.bSure ? TEXT("POCHE SÛRE  ") + C.Usages : C.Usages, X + L - 18.f * S, Y + 9.f * S, 17.f * S, C.bSure ? Or : FLinearColor(1.f, 1.f, 1.f, 0.7f), "BoldCondensed", 2);
					Y += Pas;
				}
				const TCHAR* Gestes[] = { TEXT("Garder"), TEXT("Poche sûre"), TEXT("Jeter") };
				for (int32 I = 0; I < 3; ++I) { P.Texte(Gestes[I], X + (90.f + 145.f * I) * S, Y + 6.f * S, 17.f * S, !E.Cles.IsEmpty() && I == E.GesteCle ? Or : FLinearColor(1.f, 1.f, 1.f, 0.45f), "BoldCondensed", 1); }
			}
			// T27 : les sons entendus : une flèche discrète autour du centre, dans leur direction approximative, qui pâlit en 10 s
			for (const FHotPointEtatInterface::FSonIci& Son : E.SonsEntendus)
			{
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const FVector2f Vers(FMath::Sin(Son.Angle), -FMath::Cos(Son.Angle));
				const FVector2f Cote(-Vers.Y, Vers.X);
				for (int32 K = -2; K <= 2; ++K)
				{
					const FVector2f Q = C + (Vers * (150.f - 9.f * FMath::Abs(K)) + Cote * (11.f * K)) * S;
					P.Boite(Q.X - 4.f * S, Q.Y - 4.f * S, 8.f * S, 8.f * S, FLinearColor(Encre.R, Encre.G, Encre.B, 0.5f * Son.Eclat), 4.f * S);
					P.Boite(Q.X - 2.5f * S, Q.Y - 2.5f * S, 5.f * S, 5.f * S, FLinearColor(1.f, 1.f, 1.f, 0.9f * Son.Eclat), 2.5f * S);
				}
				const FVector2f M = C + Vers * 178.f * S;
				P.Texte(Son.Nom, M.X, M.Y - 9.f * S, 16.f * S, FLinearColor(1.f, 1.f, 1.f, 0.85f * Son.Eclat), "BoldCondensed", FMath::Abs(Vers.X) < 0.5f ? 1 : (Vers.X > 0.f ? 0 : 2));
			}
			// fiche 02 (m) : d'où viennent les balles reçues : un arc rouge (45°) autour du centre, tourné vers le tireur ; aussi en visée
			if (!E.bAuVolant)
			{
				const FVector2f C(T.X * 0.5f, T.Y * 0.5f);
				const float Rayon = AHotPointJoueurFPS::SensationTir(TEXT("indicateur_rayon_px"), 92.f) * S;
				for (const FVector2f& Coup : E.CoupsRecus)
				{
					TArray<FVector2f> Arc;
					for (int32 K = 0; K <= 10; ++K)
					{
						const float Ang = Coup.X + FMath::DegreesToRadians(-22.5f + 4.5f * K);
						Arc.Add(C + FVector2f(FMath::Sin(Ang), -FMath::Cos(Ang)) * Rayon);
					}
					P.Lignes(Arc, FLinearColor(Encre.R, Encre.G, Encre.B, 0.6f * Coup.Y), 9.f * S);
					P.Lignes(Arc, FLinearColor(0.92f, 0.1f, 0.06f, 0.9f * Coup.Y), 6.f * S);
				}
			}
			// En visée, RIEN d'autre n'est dessiné sur l'écran (essai du créateur du 15/11, fusil 14/20 : « le viseur doit seulement avoir un point
			// rouge dans le viseur, pas dans l'écran ») : le fusil vise par le point rouge de la vitre de son collimateur, le pistolet par
			// sa hausse et son guidon.
			return Couche + 2;
		}

	private:
		TWeakObjectPtr<UHotPointInterfaceJeu> Source;
		const FHotPointEtatInterface* EtatEssai = nullptr;
		const FSlateBrush* CarteEssai = nullptr;
	};

	double LireNombre(const UObject* Objet, const TCHAR* Nom, double Defaut)
	{
		if (!Objet)
		{
			return Defaut;
		}
		const FProperty* P = Objet->GetClass()->FindPropertyByName(FName(Nom));
		const FNumericProperty* N = CastField<FNumericProperty>(P);
		if (!N)
		{
			return Defaut;
		}
		const void* Adresse = N->ContainerPtrToValuePtr<void>(Objet);
		return N->IsFloatingPoint() ? N->GetFloatingPointPropertyValue(Adresse) : static_cast<double>(N->GetSignedIntPropertyValue(Adresse));
	}

	int32 LireTaille(const UObject* Objet, const TCHAR* Nom)
	{
		const FArrayProperty* A = Objet ? CastField<FArrayProperty>(Objet->GetClass()->FindPropertyByName(FName(Nom))) : nullptr;
		if (!A)
		{
			return 0;
		}
		FScriptArrayHelper Aide(A, A->ContainerPtrToValuePtr<void>(Objet));
		return Aide.Num();
	}

	/** Le chiffre affiché par un compteur de l'interface de la base (-1 s'il est illisible) */
	int32 LireCompteur(const UUserWidget* Compteur)
	{
		const UTextBlock* Texte = Compteur ? Cast<UTextBlock>(Compteur->GetWidgetFromName(TEXT("Counter"))) : nullptr;
		if (!Texte)
		{
			return -1;
		}
		FString Chiffres;
		for (const TCHAR C : Texte->GetText().ToString())
		{
			if (FChar::IsDigit(C))
			{
				Chiffres.AppendChar(C);
			}
		}
		return Chiffres.IsEmpty() ? -1 : FCString::Atoi(*Chiffres);
	}

	bool DansPolygone(const FVector2D& P, const TArray<FVector2D>& Poly)
	{
		bool bDedans = false;
		for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
		{
			if ((Poly[I].Y > P.Y) != (Poly[J].Y > P.Y) && P.X < (Poly[J].X - Poly[I].X) * (P.Y - Poly[I].Y) / (Poly[J].Y - Poly[I].Y) + Poly[I].X)
			{
				bDedans = !bDedans;
			}
		}
		return bDedans;
	}

	void ChercherHeures(const TSharedRef<SWidget>& W, TArray<TSharedRef<SWidget>>& Trouves, int32 Profondeur)
	{
		static const FName TypeTexte(TEXT("STextBlock"));
		static const FName TypeUMG(TEXT("SObjectWidget"));
		if (Profondeur > 14 || W->GetType() == TypeUMG)
		{
			return;     // les écrans UMG (ceux de la base) ne sont pas fouillés
		}
		if (W->GetType() == TypeTexte)
		{
			const FString T = StaticCastSharedRef<STextBlock>(W)->GetText().ToString();
			if (T.Len() == 5 && T[2] == TEXT(':') && FChar::IsDigit(T[0]) && FChar::IsDigit(T[1]) && FChar::IsDigit(T[3]) && FChar::IsDigit(T[4]))
			{
				Trouves.Add(W);
			}
			return;
		}
		if (FChildren* Enfants = W->GetChildren())
		{
			for (int32 I = 0; I < Enfants->Num(); ++I)
			{
				ChercherHeures(Enfants->GetChildAt(I), Trouves, Profondeur + 1);
			}
		}
	}
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointInterfaceJeu* UHotPointInterfaceJeu::De(const UWorld* Monde)
{
	const ULocalPlayer* Joueur = Monde ? Monde->GetFirstLocalPlayerFromController() : nullptr;
	return Joueur ? Joueur->GetSubsystem<UHotPointInterfaceJeu>() : nullptr;
}

void UHotPointInterfaceJeu::Deinitialize()
{
	Retirer();
	Super::Deinitialize();
}

TSharedRef<SWidget> UHotPointInterfaceJeu::CreerPourEssai(const FHotPointEtatInterface* InEtat, const FSlateBrush* Carte)
{
	return SNew(SHotPointInterfaceJeu, nullptr).EtatEssai(InEtat).CarteEssai(Carte);
}

void UHotPointInterfaceJeu::Poser()
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UGameViewportClient* Vue = Joueur ? Joueur->ViewportClient.Get() : nullptr;
	if (Ecran.IsValid() || !Vue || !FSlateApplication::IsInitialized())
	{
		return;
	}
	Ecran = SNew(SHotPointInterfaceJeu, this);
	Vue->AddViewportWidgetContent(Ecran.ToSharedRef(), 5);
}

void UHotPointInterfaceJeu::Retirer()
{
	RangerCarte();
	if (Ecran.IsValid())
	{
		const ULocalPlayer* Joueur = GetLocalPlayer();
		if (UGameViewportClient* Vue = Joueur ? Joueur->ViewportClient.Get() : nullptr)
		{
			Vue->RemoveViewportWidgetContent(Ecran.ToSharedRef());
		}
		Ecran.Reset();
	}
	Etat.bValide = false;
}

bool UHotPointInterfaceJeu::RemplirEcranFin(APlayerController* PC)
{
	Etat.bEcranFin = false;
	const UHotPointPartie* Partie = UHotPointPartie::Get(GetWorld());
	const AHotPointPartieJoueur* Canal = (Partie && PC && PC->PlayerState) ? Partie->GetCanal(PC->PlayerState) : nullptr;
	if (!Canal)
	{
		return false;
	}
	auto Pluriel = [](int32 N, const TCHAR* Mot) { return FString::Printf(TEXT("%d %s%s"), N, Mot, N > 1 ? TEXT("s") : TEXT("")); };
	const FLinearColor Or(0.91f, 0.73f, 0.29f, 1.f);
	if (Canal->ABilan())
	{
		// le bilan de 30:00 (ou de la fin plus tôt), envoyé par le serveur (UHotPointCompteurPartie) : qui gagne et pourquoi (M3)
		const FHotPointBilanPartie& B = Canal->GetBilan();
		Etat.FinTitre = B.Gagnant == EHotPointEquipe::Police ? TEXT("VICTOIRE DE LA POLICE")
			: B.Gagnant == EHotPointEquipe::Bandit ? TEXT("VICTOIRE DES VOLEURS") : TEXT("ÉGALITÉ");
		Etat.FinCouleur = B.Gagnant == EHotPointEquipe::Police ? FLinearColor(0.42f, 0.70f, 1.f, 1.f)
			: B.Gagnant == EHotPointEquipe::Bandit ? FLinearColor(1.f, 0.35f, 0.30f, 1.f) : Or;
		Etat.FinSousTitre = B.DollarsVoleurs == B.DollarsPolice && B.Gagnant == EHotPointEquipe::Police
			? TEXT("ÉGALITÉ EN FAVEUR DE LA POLICE") : TEXT("FIN DE LA PARTIE");
		Etat.FinLigne = FString::Printf(TEXT("Butin des voleurs : %d $   ·   Saisi par la police : %d $   ·   %s"),
			B.DollarsVoleurs, B.DollarsPolice, *Pluriel(B.ArrestationsConfirmees, TEXT("arrestation")));
		Etat.FinLigne2.Reset();
		for (const FHotPointLigneBilan& L : B.Lignes)
		{
			if (L.Joueur == PC->PlayerState)
			{
				Etat.FinLigne2 = L.Camp == EHotPointEquipe::Police
					? FString::Printf(TEXT("Toi : %d $ saisis, %s"), L.Dollars, *Pluriel(L.Arrestations, TEXT("arrestation")))
					: FString::Printf(TEXT("Toi : %d $ mis à l'abri"), L.Dollars);
			}
		}
		// T23 : le plan de cette partie, jugé par le serveur
		if (const UHotPointCarriere* Carriere = UHotPointCarriere::De(PC->PlayerState); Carriere && Carriere->GetDernierVerdict() >= 0)
		{
			const HotPointCarriereTables::FPlan* Plan = HotPointCarriereTables::Plans().FindByPredicate([Carriere](const HotPointCarriereTables::FPlan& X) { return X.Nom == Carriere->GetDernierPlan(); });
			Etat.FinLigne2 += FString(TEXT("   ·   ")) + (Carriere->GetDernierVerdict() > 0 ? TEXT("PLAN RÉUSSI") : TEXT("PLAN RATÉ")) + (Plan ? TEXT(" : ") + Plan->NomAffiche : FString());
		}
		// T26 : ce que sa notoriété gardée a bougé dans cette partie
		if (const UHotPointCarriere* Carriere = UHotPointCarriere::De(PC->PlayerState); Carriere && Carriere->GetJournal().Num() > 0 && !Carriere->GetJournal().Last().bPolice && FMath::Abs(Carriere->GetJournal().Last().Renom) >= 0.1f)
		{
			Etat.FinLigne2 += FString::Printf(TEXT("   ·   NOTORIÉTÉ %+.1f %%"), Carriere->GetJournal().Last().Renom).Replace(TEXT("."), TEXT(","));
		}
		// T01 (06.8) : son XP, calculée par le serveur et envoyée à lui seul (AHotPointProgressionJoueur) ; le profil l'a déjà enregistrée
		Etat.FinLigne3.Reset();
		for (TActorIterator<AHotPointProgressionJoueur> It(GetWorld()); It; ++It)
		{
			if (It->GetOwner() == PC && It->AFeuille())
			{
				const FHotPointXpPartie& F = It->GetFeuille();
				Etat.FinLigne3 = F.NiveauApres > F.NiveauAvant
					? FString::Printf(TEXT("+%d XP   ·   NIVEAU %d → %d"), F.XpTotale, F.NiveauAvant, F.NiveauApres)
					: FString::Printf(TEXT("+%d XP   ·   NIVEAU %d"), F.XpTotale, F.NiveauApres);
				if (F.BonusPct > 0)
				{
					Etat.FinLigne3 += FString::Printf(TEXT("   ·   BONUS +%d %%"), F.BonusPct);
				}
			}
		}
		// T01 étape 4 (01.16) : à la fermeture (46:00), le serveur recharge la carte pour une partie neuve ; ÉCHAP ouvre le menu (Quitter)
		Etat.FinBas.Reset();
		if (HotPointPartieDonnees::Reglage(TEXT("nouvelle_partie_auto"), 1.f) > 0.f)
		{
			const float Reste = HotPointPartieDonnees::Debut(EHotPointMomentPartie::Fermee) + HotPointPartieDonnees::Reglage(TEXT("nouvelle_partie_s"), 2.f)
				- Partie->GetHeurePartieS();
			const int32 R = FMath::Max(0, FMath::CeilToInt32(Reste));
			Etat.FinBas = Partie->GetMoment() == EHotPointMomentPartie::Fermee ? TEXT("NOUVELLE PARTIE…")
				: FString::Printf(TEXT("NOUVELLE PARTIE DANS %d:%02d   ·   ÉCHAP : QUITTER"), R / 60, R % 60);
		}
		Etat.bEcranFin = true;
		return true;
	}
	if (Canal->GetEtatVie() == EHotPointEtatVie::HorsPartie)
	{
		// le bouclage de 27:00 (GD §19 : voleurs seulement) : hors de la partie, ce qu'il porte est saisi (M1), il attend le bilan
		Etat.FinTitre = TEXT("ARRÊTÉ PAR L'ARMÉE");
		Etat.FinCouleur = Or;
		Etat.FinSousTitre = TEXT("Le bouclage t'a pris : tu es hors de la partie");
		Etat.FinLigne = TEXT("Ce que tu portais est saisi par la police (ta poche sûre est gardée)");
		const float Reste = HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan) - Partie->GetHeurePartieS();
		const int32 R = FMath::Max(0, FMath::CeilToInt32(Reste));
		Etat.FinLigne2 = FString::Printf(TEXT("Bilan de la partie dans %d:%02d"), R / 60, R % 60);
		Etat.FinLigne3.Reset();
		Etat.FinBas.Reset();
		Etat.bEcranFin = true;
		return true;
	}
	return false;
}

void UHotPointInterfaceJeu::LireSaisie(const APlayerController* PC, const AActor* Voiture, const APawn* Pion)
{
	const UWorld* Monde = PC ? PC->GetWorld() : nullptr;
	const AHotPointEtatJoueur* Moi = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
	if (!Monde || !Moi)
	{
		return;
	}
	const double T = Monde->GetTimeSeconds();
	const AHotPointVoiture* Mienne = Cast<AHotPointVoiture>(Voiture);
	if (const AHotPointVoiture* V = VoitureConduite.Get(); V && V->EstSaisie() && T - VoitureConduiteLe < 3.0 && Moi->GetEquipe() != EHotPointEquipe::Police)
	{
		// la police l'a sorti de sa voiture : dit avant tout le reste, une fois
		VoitureConduite.Reset();
		FHotPointDebutant::NoterErreur(TEXT("VOITURE_SAISIE"));
		FHotPointMessageEcran Mot;
		Mot.Cle = TEXT("VOITURE_SAISIE");
		Mot.Cartouche = TEXT("VOITURE SAISIE");
		Mot.Texte = TEXT("COURS !");
		Mot.Couleur = Couleur(0xC8, 0x1E, 0x1E);
		Mot.DureeS = 3.f;
		Mot.Priorite = 4;
		Regles.Annoncer(MoveTemp(Mot));
	}
	if (Mienne && !Mienne->EstSaisie())
	{
		VoitureConduite = Mienne;
		VoitureConduiteLe = T;
	}
	if (Moi->GetEquipe() != EHotPointEquipe::Police)
	{
		// (0,5 s de marge : un feu rouge à côté d'une patrouille ne fait pas clignoter l'écran)
		if (Mienne && !Mienne->EstSaisie() && Mienne->GetSaisie01() > 0.1f)
		{
			Etat.Invite = TEXT("ON TE COINCE : REPARS !");
			Etat.InviteAvancee = Mienne->GetSaisie01();
		}
		return;
	}
	// un policier : la voiture que lui (ou un collègue) tient, tout près de lui
	const FVector Ici = (Mienne ? static_cast<const AActor*>(Mienne) : Pion)->GetActorLocation();
	for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
	{
		if (*It != Mienne && !It->EstSaisie() && It->GetSaisie01() > 0.1f && FVector::Dist(It->GetActorLocation(), Ici) < 1500.0)
		{
			Etat.Invite = TEXT("TU LE COINCES");
			Etat.InviteAvancee = It->GetSaisie01();
			return;
		}
	}
}

void UHotPointInterfaceJeu::MettreAJour(float DeltaTime)
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	APlayerController* PC = Joueur ? Joueur->GetPlayerController(GetWorld()) : nullptr;
	APawn* Pion = PC ? PC->GetPawn() : nullptr;
	// Au volant d'une de nos voitures (décision du chef, 15/11 : « en poursuite, la chaleur et la carte sont ce que le joueur regarde
	// le plus ») : le joueur de la base reste le joueur de l'interface ; boussole, mini-carte, quartier, chaleur, vie et gilet restent,
	// les cases d'armes, les munitions, le réticule et l'endurance sont retirés ; le tableau de bord de la voiture garde son coin.
	APawn* Voiture = nullptr;
	if (Pion && !UHotPointPackJoueur::EstPionDeLaBase(Pion))
	{
		Voiture = Pion;
		Pion = UHotPointPackJoueur::JoueurAuVolant(Voiture);
		if (const AHotPointSiege* Siege = Cast<AHotPointSiege>(Voiture)) // T81 : passager
		{
			Voiture = Siege->GetVehicule();
			Pion = Siege->GetCorps();
		}
	}
	// 01.9 : arrêté par l'armée du bouclage, ou partie finie : l'écran de fin, même sans personnage (le joueur est spectateur)
	const bool bEcranFin = RemplirEcranFin(PC);
	// T91 : une partie finie compte une fois ; l'écran « arrêté par l'armée » vient avant le bilan de la même partie
	if (bEcranFin && !bFinNotee)
	{
		if (Etat.FinTitre == TEXT("ARRÊTÉ PAR L'ARMÉE")) { FHotPointDebutant::NoterErreur(TEXT("BOUCLAGE")); }
		FHotPointDebutant::NoterFinDePartie();
	}
	bFinNotee = bEcranFin;
	if (!Pion || !UHotPointPackJoueur::EstPionDeLaBase(Pion))
	{
		if (bEcranFin)
		{
			RangerCarte();
			Poser();
			Etat.bValide = true;
			return;
		}
		Retirer();      // notre personnage de base et les voitures conduites par lui gardent leur interface à eux
		return;
	}
	Poser();
	LireLaBase(Pion, DeltaTime);
	Etat.bAuVolant = Voiture != nullptr;
	const UHotPointCorpsEssai* CorpsEssai = UHotPointCorpsEssai::De(Pion);
	Etat.ReglageCorps = (CorpsEssai && !Etat.bAuVolant) ? CorpsEssai->NomDuReglage() : FString();
	Etat.ReglageTir = Etat.bAuVolant ? FString() : UHotPointPackJoueur::TexteTirModele(Pion);
	{
		const AHotPointVoiture* Car = Cast<AHotPointVoiture>(Voiture);
		Etat.ReglageConduite = Car && Car->GetModeConduite() == EHotPointModeConduite::Poursuite
			? FString::Printf(TEXT("%s, %.0f KM/H"), Car->GetConduiteAvant() ? TEXT("D'AVANT") : TEXT("NOUVELLE"), Car->GetInfoVoiture().VitesseKmh)
			: FString();
	}
	if (Etat.bAuVolant)
	{
		Etat.MarqueTouche = 0.f;
		const UHotPointSortieJoueur* Sortie = UHotPointSortieJoueur::De(Pion); // T80 : au volant, le téléphone ; à l'arrière, la fuite
		Etat.Invite = Sortie ? Sortie->Invite : FString();
		Etat.InviteAvancee = Sortie ? Sortie->InviteAvancee : -1.f;
	}
	else
	{
		SuivreLesTirs(PC, Pion, DeltaTime);
	}
	LireSaisie(PC, Voiture, Pion);

	// cap de la vue et du personnage : 0 = nord (axe X du monde), 90 = est
	Etat.Cap = FRotator::ClampAxis(PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Yaw : PC->GetControlRotation().Yaw);
	Etat.CapPerso = FRotator::ClampAxis((Voiture ? Voiture : Pion)->GetActorRotation().Yaw);

	// 01.1 : le bandeau de la partie. L'heure vient du serveur (état de la partie répliqué + heure du serveur) : chaque écran la calcule,
	// aucun n'en tient une à lui ; hors partie (Attente) rien n'est dessiné (aucune fausse donnée).
	Etat.Chrono.Reset();
	Etat.Guichet.Reset();
	Etat.Service.Reset();
	Etat.MomentTexte.Reset();
	Etat.Prochain.Reset();
	Etat.VoleursEnJeu = Etat.PoliceDebout = -1;
	const int32 ViesAvant = Etat.Vies;
	Etat.Vies = -1;
	Etat.bAttenteReanimation = false;
	Etat.RetourFondu = FMath::Max(0.f, Etat.RetourFondu - DeltaTime);
	Etat.RetourAttente = FMath::Max(0.f, Etat.RetourAttente - DeltaTime);
	Etat.bMiseEnPlace = false;
	Etat.MiseRecherches.Reset();
	if (const UHotPointPartie* Partie = UHotPointPartie::Get(GetWorld()))
	{
		const EHotPointMomentPartie M = Partie->GetMoment();
		if (M != EHotPointMomentPartie::Attente && M != EHotPointMomentPartie::Fermee)
		{
			const float H = Partie->GetHeurePartieS();
			auto MinSec = [](float Secondes)
			{
				const int32 T = FMath::Max(0, FMath::FloorToInt32(Secondes));
				return FString::Printf(TEXT("%d:%02d"), T / 60, T % 60);
			};
			struct FRepere { EHotPointMomentPartie Moment; const TCHAR* Titre; const TCHAR* Annonce; };
			static const FRepere Reperes[] = {
				{ EHotPointMomentPartie::MiseEnPlace, TEXT("DÉPART"), nullptr },
				{ EHotPointMomentPartie::Police, TEXT("REPÉRAGE"), nullptr },
				{ EHotPointMomentPartie::GrosCoups, TEXT("GROS COUPS"), TEXT("GROS COUPS") },
				{ EHotPointMomentPartie::Swat, TEXT("VILLE EN FEU · +25 %"), TEXT("BONUS") },
				{ EHotPointMomentPartie::Convoi, TEXT("VILLE EN FEU · +25 %"), TEXT("DERNIER APPEL") },
				{ EHotPointMomentPartie::Armee, TEXT("DERNIÈRE CHANCE"), TEXT("DERNIÈRE CHANCE") },
				{ EHotPointMomentPartie::Bouclage, TEXT("DERNIÈRE MINUTE"), TEXT("NAVETTE") },
				{ EHotPointMomentPartie::Bilan, TEXT("FIN DE LA PARTIE"), TEXT("FIN") },
			};
			for (int32 i = 0; i < UE_ARRAY_COUNT(Reperes); ++i)
			{
				if (Reperes[i].Moment != M)
				{
					continue;
				}
				Etat.MomentTexte = Reperes[i].Titre;
				if (i + 1 < UE_ARRAY_COUNT(Reperes))
				{
					const float Reste = HotPointPartieDonnees::Debut(Reperes[i + 1].Moment) - H;
					if (M == EHotPointMomentPartie::MiseEnPlace)
					{
						Etat.MomentTexte = FString::Printf(TEXT("DÉPART DANS %s"), *MinSec(FMath::CeilToFloat(Reste)));
						// T01 étape 4 (01.12) : l'écran de départ (personne ne bouge) : compte à rebours et les plus recherchés présents
						Etat.bMiseEnPlace = true;
						Etat.MiseCompte = MinSec(FMath::CeilToFloat(Reste));
						for (const FHotPointRecherche& R : Partie->GetRecherches())
						{
							Etat.MiseRecherches.Add(FString::Printf(TEXT("%d   %s   ·   PRIME %s $"), R.Rang, *HotPointUI::Majuscules(R.Nom),
								*FText::AsNumber(R.Prime).ToString()));
						}
					}
					else if (Reperes[i + 1].Annonce)
					{
						Etat.Prochain = FString::Printf(TEXT("%s DANS %s"), Reperes[i + 1].Annonce, *MinSec(FMath::CeilToFloat(Reste)));
					}
				}
				break;
			}
			Etat.Chrono = MinSec(H);
			if (const AHotPointPartieEtat* EP = Partie->GetEtat())
			{
				const FHotPointCompteurCamps& C = EP->GetCompteur();
				Etat.VoleursEnJeu = C.VoleursEnJeu; Etat.VoleursPlaces = C.VoleursPlaces;
				Etat.PoliceDebout = C.PoliceDebout; Etat.PolicePlaces = C.PolicePlaces;
				Etat.BalanceVoleurs = C.DollarsVoleurs; Etat.BalancePolice = C.DollarsPolice;
			}
			// 01.3 : ses vies et « DERNIÈRE VIE » viennent du serveur (canal privé) ; l'écran ne compte rien lui-même
			if (AHotPointPartieJoueur* Canal = Partie->GetCanal(PC->PlayerState))
			{
				// 02.30 (GD §9 bis) : aucun compteur de vies, un voleur éliminé sort et le policier reste en service
				const AHotPointEtatJoueur* MonEtatVies = Cast<AHotPointEtatJoueur>(PC->PlayerState);
				const EHotPointEquipe MonCampVies = MonEtatVies ? MonEtatVies->GetEquipe() : EHotPointEquipe::Aucune;
				Etat.Vies = -1;
				Etat.ViesMax = UHotPointViesPartie::ViesDeDepart(MonCampVies);
				if (MonEtatVies)
				{
					Etat.Guichet = MonEtatVies->TexteGuichet();
					Etat.Service = MonEtatVies->TexteService();
				}
				int32 Recues = 0;
				for (const FHotPointAnnonce& A : Canal->GetRecues())
				{
					Recues += A.Cle == FName(TEXT("DERNIERE_VIE")) ? 1 : 0;
				}
				if (Recues > Etat.DernieresViesRecues)
				{
					const HotPointPartieDonnees::FLigneAnnonce* L = HotPointPartieDonnees::Annonce(TEXT("DERNIERE_VIE"));
					FHotPointMessageEcran Mot;
					Mot.Cartouche = TEXT("ATTENTION");
					Mot.Texte = TEXT("DERNIÈRE VIE");
					Mot.Couleur = Couleur(0xC8, 0x1E, 0x1E);
					Mot.DureeS = L && L->BandeauS > 0.f ? L->BandeauS : 4.f;
					Mot.Priorite = 3;
					UE_LOG(LogHotPoint, Warning, TEXT("VIES ECRAN : bandeau DERNIERE VIE recu du serveur (%.0f s)"), Mot.DureeS);
					Regles.Annoncer(MoveTemp(Mot));
				}
				Etat.DernieresViesRecues = Recues;
				// 07.7 : chaque annonce reçue du serveur entre dans la file du flash info (3 au plus) ; une seule à l'écran
				const TArray<FHotPointAnnonce>& Toutes = Canal->GetRecues();
				if (Etat.CanalVu.Get() != Canal)
				{
					Etat.CanalVu = Canal;
					Etat.AnnoncesVues = 0;
				}
				for (int32 I = FMath::Max(0, Etat.AnnoncesVues); I < Toutes.Num(); ++I)
				{
					const FHotPointAnnonce& A = Toutes[I];
					if (A.Cle == FName(TEXT("DERNIERE_VIE")))
					{
						continue; // annoncée juste au-dessus, avant les autres
					}
					const HotPointPartieDonnees::FLigneAnnonce* L = HotPointPartieDonnees::Annonce(A.Cle);
					const int32 Hs = FMath::Max(0, FMath::FloorToInt32(A.HeurePartieS));
					const bool bCentral = A.Destinataires == EHotPointDestinataires::Police, bScanner = A.Destinataires == EHotPointDestinataires::Voleurs;
					FHotPointMessageEcran Mot;
					Mot.Cartouche = bCentral ? TEXT("CENTRAL") : bScanner ? TEXT("SCANNER") : TEXT("FLASH INFO");
					Mot.Couleur = bCentral ? Couleur(0x1F, 0x4F, 0xB8) : bScanner ? Couleur(0xF2, 0x6A, 0x1B) : Couleur(0xC8, 0x1E, 0x1E);
					Mot.Texte = !A.Texte.IsEmpty() ? A.Texte : (L ? L->Titre : FString()); // une seule ligne : la phrase dit tout
					Mot.Heure = FString::Printf(TEXT("%d:%02d"), Hs / 60, Hs % 60);
					Mot.DureeS = A.BandeauS;
					Mot.Priorite = 2;
					Regles.Annoncer(MoveTemp(Mot));
				}
				Etat.AnnoncesVues = Toutes.Num();
				if (Etat.Vies >= 0 && Etat.Vies < ViesAvant && !Etat.bPolice) { FHotPointDebutant::NoterErreur(TEXT("VIE_PERDUE")); }
				if (Etat.Vies != ViesAvant)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("VIES ECRAN : %d/%d crans allumes"), Etat.Vies, Etat.ViesMax);
				}
				// 02.30 (GD §9 bis) : la réanimation. Mort : l'écran d'attente (prix, médecins, qui il regarde). Vivant près d'un médecin ouvert
				// avec un voleur mort : l'invite « E (maintenir) » ; E tenu = une INTENTION au serveur, qui vérifie tout et coupe si besoin.
				{
					const FHotPointReanimationVue& RV = Canal->GetReanimation();
					const EHotPointEtatVie MonEtatVie = Canal->GetEtatVie();
					Etat.bAttenteReanimation = MonEtatVie == EHotPointEtatVie::AttenteReanimation;
					Etat.bReanimationFinie = RV.bFinie;
					Etat.bOnMeReanime = RV.bOnMeReanime;
					Etat.ReanimationPrix = RV.MonPrix;
					Etat.ReanimationMedecins.Reset();
					// la mini-carte : les médecins (seul un voleur en reçoit ; rien après 27:00)
					Etat.MedecinsCarte.Reset();
					Etat.MedecinsCarteEtat.Reset();
					Etat.bComplicesAttendent = RV.Morts.Num() > 0;
					const int32 RenfortAvant = Etat.RenfortPct;
					Etat.RenfortPct = Canal->GetRenfortPct();
					if (Etat.RenfortPct != RenfortAvant)
					{
						UE_LOG(LogHotPoint, Warning, TEXT("RENFORT ECRAN : %d %%"), Etat.RenfortPct);
						if (Etat.RenfortPct > 0)
						{
							FHotPointMessageEcran Mot;
							Mot.Cle = TEXT("RENFORT");
							Mot.Cartouche = TEXT("RENFORT");
							Mot.Texte = FString::Printf(TEXT("+%d %% d'XP et d'argent toute la partie"), Etat.RenfortPct);
							Mot.Couleur = Couleur(0xB8, 0x86, 0x1B);
							Regles.Annoncer(MoveTemp(Mot));
						}
					}
					for (const FHotPointMedecinVu& Med : RV.Medecins)
					{
						if (!RV.bFinie)
						{
							Etat.MedecinsCarte.Add(Med.Position);
							Etat.MedecinsCarteEtat.Add(Med.bOccupe ? 1 : (H < Med.FermeJusquA ? 2 : 0));
						}
						const FString Nom = Med.Nom.ToString().Replace(TEXT("_"), TEXT(" "));
						Etat.ReanimationMedecins.Add(Med.bOccupe ? FString::Printf(TEXT("%s · OCCUPÉ"), *Nom)
							: (H < Med.FermeJusquA ? FString::Printf(TEXT("%s · FERMÉ %s"), *Nom, *MinSec(Med.FermeJusquA - H)) : FString::Printf(TEXT("%s · OUVERT"), *Nom)));
					}
					const APlayerState* Regarde = Canal->GetCibleSpectateur();
					Etat.ReanimationRegarde = Regarde ? Regarde->GetPlayerName() : FString();
					bool bVeut = false;
					if (MonEtatVie == EHotPointEtatVie::EnJeu && RV.Morts.Num() > 0 && Pion && !Voiture)
					{
						const float Portee = HotPointReanimation::Reglage(TEXT("distance_m"), 3.f) * 100.f;
						const bool bPres = RV.Medecins.ContainsByPredicate([&](const FHotPointMedecinVu& Med)
						{
							return (!Med.bOccupe || RV.CibleEnCours) && H >= Med.FermeJusquA && FVector::Dist2D(Pion->GetActorLocation(), Med.Position) <= Portee;
						});
						if (bPres || RV.CibleEnCours)
						{
							// le premier mort de la liste (le serveur la tient) ; le choix entre plusieurs morts : plus tard (fiche 02.30)
							const FHotPointMortVu& Cible = RV.Morts[0];
							const FString NomMort = Cible.Joueur ? Cible.Joueur->GetPlayerName() : FString(TEXT("?"));
							Etat.Invite = RV.CibleEnCours ? FString::Printf(TEXT("RÉANIMATION DE %s… (%d $)"), *NomMort, Cible.Prix)
								: FString::Printf(TEXT("E (MAINTENIR) — RÉANIMER %s (%d $)"), *NomMort, Cible.Prix);
							if (!RV.CibleEnCours) Etat.Invite = HotPointTouches::InviteAction(Etat.Invite);
							Etat.InviteAvancee = RV.CibleEnCours && RV.FinA > RV.DebutA ? FMath::Clamp((H - RV.DebutA) / (RV.FinA - RV.DebutA), 0.f, 1.f) : -1.f;
							bVeut = (PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || CVarReanimationToucheE.GetValueOnGameThread() != 0) && !UHotPointMenusPack::EstOuvert(GetWorld());
							if (bVeut && !Etat.bReanimationDemandee)
							{
								Canal->ServerReanimer(Cible.Joueur, true);
								UE_LOG(LogHotPoint, Warning, TEXT("REANIMATION ECRAN : E tenu, demande envoyee pour %s (%d $)"), *NomMort, Cible.Prix);
							}
						}
					}
					if (!bVeut && Etat.bReanimationDemandee)
					{
						Canal->ServerReanimer(nullptr, false);
						UE_LOG(LogHotPoint, Warning, TEXT("REANIMATION ECRAN : E lache"));
					}
					Etat.bReanimationDemandee = bVeut;

					// la vue du spectateur : suivre la cible du canal (le serveur met aussi sa vue dessus) ; au retour, la caméra de son personnage
					const bool bSpectateur = MonEtatVie == EHotPointEtatVie::AttenteReanimation || MonEtatVie == EHotPointEtatVie::Elimine;
					APawn* PionRegarde = Regarde ? Regarde->GetPawn() : nullptr;
					if (bSpectateur && PionRegarde)
					{
						// la vue a souvent déjà été mise par le serveur (ClientSetViewTarget) : on retient seulement qu'il est spectateur
						if (PC->GetViewTarget() != PionRegarde)
						{
							PC->SetViewTargetWithBlend(PionRegarde, 0.4f);
						}
						if (!Etat.bVueSpectateur)
						{
							UE_LOG(LogHotPoint, Warning, TEXT("SPECTATEUR ECRAN : je regarde %s"), *Regarde->GetPlayerName());
						}
						Etat.bVueSpectateur = true;
					}
					else if (!bSpectateur && Etat.bVueSpectateur)
					{
						Etat.bVueSpectateur = false;
						Etat.VueRetourS = 3.f;
					}
					if (Etat.VueRetourS > 0.f && Pion)
					{
						Etat.VueRetourS -= DeltaTime;
						// la caméra de la base est un acteur attaché au personnage (HotPointJoueurPack : VueLocale)
						AActor* CameraBase = nullptr;
						TArray<AActor*> Attaches;
						Pion->GetAttachedActors(Attaches);
						for (AActor* A : Attaches)
						{
							CameraBase = A && A->IsA<ACameraActor>() ? A : CameraBase;
						}
						AActor* Voulue = CameraBase ? CameraBase : Pion;
						if (PC->GetViewTarget() != Voulue)
						{
							PC->SetViewTarget(Voulue);
							UE_LOG(LogHotPoint, Warning, TEXT("SPECTATEUR ECRAN : vue rendue a mon personnage (%s)"), CameraBase ? TEXT("camera de la base") : TEXT("personnage"));
						}
					}
				}
				// 07.20 bis : l'écran « Retour en jeu : choisis dans ta réserve ». Le serveur dit s'il est ouvert et ses heures (canal privé) ;
				// la réserve vient du salon (envoyée au seul propriétaire) ; chaque changement est une DEMANDE, le serveur vérifie (05.7 bis)
				const FHotPointRetour& R = Canal->GetRetour();
				const bool bOuvert = R.bEnAttente && R.bEcran;
				UHotPointSalon* Salon = UHotPointSalon::De(PC);
				if (bOuvert && !Etat.bRetour)
				{
					Etat.bRetour = true;
					Etat.bRetourValide = false;
					Etat.bRetourRetenu = false;
					Etat.RetourCurseur = 0;
					Etat.RetourMessage.Reset();
					Etat.RetourTotal = FMath::Max(1.f, R.OfficeA - R.OuvertA);
					Etat.RetourArticles.Reset(); Etat.RetourNoms.Reset(); Etat.RetourNb.Reset(); Etat.RetourPrix.Reset(); Etat.RetourCoches.Reset();
					for (const FHotPointStock& S : Salon ? Salon->GetReserve() : TArray<FHotPointStock>())
					{
						const FHotPointArticle* A = HotPointBoutique::Trouver(S.Article);
						if (!A || A->bKit || S.Quantite <= 0 || S.bAbimee || A->Categorie == EHotPointCategorieArticle::Voiture || A->Categorie == EHotPointCategorieArticle::Accessoire || !A->PourCamp(false))
						{
							continue;
						}
						Etat.RetourArticles.Add(A->Nom);
						Etat.RetourNoms.Add(A->NomAffiche.IsEmpty() ? A->Nom.ToString() : A->NomAffiche);
						Etat.RetourNb.Add(S.Quantite);
						Etat.RetourPrix.Add(A->Prix);
						Etat.RetourCoches.Add(false);
					}
					UE_LOG(LogHotPoint, Warning, TEXT("RETOUR ECRAN : ouvert : %d lignes de la reserve, valider dans %.1f s, reapparition d'office dans %.1f s"),
						Etat.RetourArticles.Num(), R.ValiderDesA - H, R.OfficeA - H);
				}
				else if (!bOuvert && Etat.bRetour)
				{
					Etat.bRetour = false;
					Etat.RetourFondu = 0.6f;
					UE_LOG(LogHotPoint, Warning, TEXT("RETOUR ECRAN : ferme (reapparition)"));
				}
				if (Etat.bRetour)
				{
					Etat.RetourReste = FMath::Max(0.f, R.OfficeA - H);
					Etat.RetourValiderDans = FMath::Max(0.f, R.ValiderDesA - H);
					Etat.bRetourValide = R.bValide;
					Etat.RetourPlafond = Salon ? Salon->Plafond() : 0;
					Etat.bRetourRetenu = Salon && Salon->EstChoixRetourRetenu();
					if (Salon)
					{
						Etat.RetourMessage = Salon->GetMessage();
					}
					const int32 N = Etat.RetourArticles.Num();
					bool bChange = false;
					if (N > 0)
					{
						if (PC->WasInputKeyJustPressed(EKeys::Down)) { Etat.RetourCurseur = (Etat.RetourCurseur + 1) % N; }
						if (PC->WasInputKeyJustPressed(EKeys::Up)) { Etat.RetourCurseur = (Etat.RetourCurseur + N - 1) % N; }
						Etat.RetourCurseur = FMath::Clamp(Etat.RetourCurseur, 0, N - 1);
						if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Right))
						{
							const int32 C = Etat.RetourCurseur;
							const FHotPointArticle* A = HotPointBoutique::Trouver(Etat.RetourArticles[C]);
							const bool bPrendre = !Etat.RetourCoches[C];
							// une seule arme et un seul gilet : en prendre un laisse l'autre
							for (int32 I = 0; A && bPrendre && I < N; ++I)
							{
								const FHotPointArticle* B = HotPointBoutique::Trouver(Etat.RetourArticles[I]);
								if (I != C && B && B->Categorie == A->Categorie && (A->Categorie == EHotPointCategorieArticle::Arme || A->Categorie == EHotPointCategorieArticle::Gilet))
								{
									Etat.RetourCoches[I] = false;
								}
							}
							Etat.RetourCoches[C] = bPrendre;
							bChange = true;
						}
					}
					// l'écran montre ce que le SERVEUR a retenu (essai du 09/12 : choix retenu, écran à 0 $) ; après un choix fait ici,
					// 1 s laissée à la réponse (100 ms de retard et des pertes) pour que l'ancien choix ne revienne pas sous le doigt
					if (!bChange && Etat.RetourAttente <= 0.f && Salon && Salon->EstChoixRetourRetenu())
					{
						const FHotPointChoixSalon& Retenu = Salon->GetChoixRetour();
						for (int32 I = 0; I < N; ++I)
						{
							const FName Nom = Etat.RetourArticles[I];
							Etat.RetourCoches[I] = Nom == Retenu.Arme || Nom == Retenu.Gilet || (Nom == FName(TEXT("PLAQUE_RENFORCEE")) && Retenu.Plaques > 0)
								|| Retenu.Objets.ContainsByPredicate([Nom](const FHotPointStock& O) { return O.Article == Nom && O.Quantite > 0; });
						}
					}
					FHotPointChoixSalon Q;
					for (int32 I = 0; I < N; ++I)
					{
						const FHotPointArticle* A = Etat.RetourCoches[I] ? HotPointBoutique::Trouver(Etat.RetourArticles[I]) : nullptr;
						if (!A) { continue; }
						if (A->Categorie == EHotPointCategorieArticle::Arme) { Q.Arme = A->Nom; }
						else if (A->Categorie == EHotPointCategorieArticle::Gilet) { Q.Gilet = A->Nom; }
						else if (A->Nom == FName(TEXT("PLAQUE_RENFORCEE"))) { Q.Plaques = 1; }
						else { FHotPointStock S; S.Article = A->Nom; S.Quantite = 1; Q.Objets.Add(S); }
					}
					Etat.RetourValeur = Salon ? Salon->ValeurChoix(Q) : 0;
					if (bChange && Salon)
					{
						Etat.RetourAttente = 1.f;
						Salon->DemanderChoixRetour(Q);
						UE_LOG(LogHotPoint, Warning, TEXT("RETOUR ECRAN : choix demande au serveur (valeur %d $ / plafond %d $)"), Etat.RetourValeur, Etat.RetourPlafond);
					}
					if (!R.bValide && (PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)))
					{
						Canal->ServerValiderRetour();
						UE_LOG(LogHotPoint, Warning, TEXT("RETOUR ECRAN : VALIDER envoye (effet dans %.1f s au plus tot)"), Etat.RetourValiderDans);
					}
				}
			}
		}
	}

	// 07.10 : les étiquettes des corps à terre ou menottés (fiche 07 (m)) : mon équipe partout (à travers les murs), les autres à moins
	// de 50 m et en vue ; un policier voit toujours les menottés (appât, GD §9). Rien n'est décidé ici : états et fins viennent du serveur.
	Etat.Etiquettes.Reset();
	{
		const AHotPointEtatJoueur* MonEtat = AHotPointEtatJoueur::De(Pion);
		const EHotPointEquipe MonCamp = MonEtat ? MonEtat->GetEquipe() : EHotPointEquipe::Aucune;
		const AGameStateBase* EtatPartie = GetWorld()->GetGameState();
		const double Heure = EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
		FVector Oeil = Pion->GetActorLocation();
		FRotator Regard;
		PC->GetPlayerViewPoint(Oeil, Regard);
		int32 LargeurVue = 0, HauteurVue = 0;
		PC->GetViewportSize(LargeurVue, HauteurVue);
		// T01 : les points d'extraction ouverts (canal privé : le serveur a choisi quoi montrer à ce camp) et sa barre de 30 s
		{
			const int32 AvantNb = Etat.Extractions.Num();
			const float AvantFait = Etat.ExtrFait;
			Etat.Extractions.Reset();
			Etat.ExtrFait = -1.f;
			const UHotPointPartie* PartieX = UHotPointPartie::Get(GetWorld());
			const AHotPointPartieJoueur* CanalX = (PartieX && PC->PlayerState) ? PartieX->GetCanal(PC->PlayerState) : nullptr;
			if (CanalX && LargeurVue > 0 && HauteurVue > 0)
			{
				const float HeureP = PartieX->GetHeurePartieS();
				int32 AuBord[2] = { 0, 0 };
				for (const FHotPointPointOuvert& O : CanalX->GetPointsOuverts())
				{
					FHotPointMarqueExtraction M;
					const int32 Reste = FMath::Max(0, FMath::CeilToInt32(O.JusquAS - HeureP));
					M.Texte = FString::Printf(TEXT("%s %s%s"), O.bZone ? TEXT("EXTRACTION SIGNALÉE") : TEXT("EXTRACTION"), *HotPointUI::Majuscules(O.Quartier),
						O.bEnCours ? TEXT(" · EN COURS") : TEXT(""));
					M.Detail = FString::Printf(TEXT("%s%.0f m · %d:%02d"), O.bZone ? TEXT("zone · ") : TEXT(""), FVector::Dist2D(Oeil, O.Centre) * 0.01, Reste / 60, Reste % 60);
					M.Nom = O.Quartier;
					M.Genre = O.Genre;
					// T79 : à l'écran, la place et la distance ; l'heure se lit au téléphone (T) ou sur la carte (M)
					const bool bNavette = O.Genre == EHotPointGenreSortie::NavetteAttendue || O.Genre == EHotPointGenreSortie::NavetteLa;
					if (O.Genre != EHotPointGenreSortie::Depart)
					{
						M.Texte = bNavette ? TEXT("NAVETTE") : TEXT("FOURGON");
						M.Detail = FString::Printf(TEXT("%s · %.0f m"), *M.Texte, FVector::Dist2D(Oeil, O.Centre) * 0.01);
						M.Nom = bNavette ? TEXT("Navette ") + O.Quartier : O.Quartier;
					}
					M.PlaceCm = FVector2D(O.Centre.X, O.Centre.Y);
					M.ResteS = Reste;
					M.bZone = O.bZone;
					M.bEnCours = O.bEnCours;
					const FVector Cible = FVector(O.Centre) + FVector(0.0, 0.0, 300.0);
					FVector2D SurEcran;
					if (FVector::DotProduct((Cible - Oeil).GetSafeNormal(), Regard.Vector()) > 0.f && PC->ProjectWorldLocationToScreen(Cible, SurEcran, true))
					{
						M.Position = FVector2f(SurEcran.X / LargeurVue, SurEcran.Y / HauteurVue);
					}
					else
					{
						// hors champ : au bord, du côté où il faut se tourner
						// (plusieurs au même bord : les uns sous les autres)
						const float Lacet = FRotator::NormalizeAxis((Cible - Oeil).Rotation().Yaw - Regard.Yaw);
						const int32 Cote = Lacet < 0.f ? 0 : 1;
						M.Position = FVector2f(Cote == 0 ? 0.f : 1.f, 0.36f + 0.09f * AuBord[Cote]++);
					}
					M.Position.X = FMath::Clamp(M.Position.X, 0.06f, 0.94f);
					M.Position.Y = FMath::Clamp(M.Position.Y, 0.12f, 0.86f);
					Etat.Extractions.Add(M);
				}
				int32 Proche = INDEX_NONE;
				for (int32 I = 0; I < Etat.Extractions.Num(); ++I)
				{
					const auto Loin = [&](int32 K) { return FVector2D::DistSquared(Etat.Extractions[K].PlaceCm, FVector2D(Oeil.X, Oeil.Y)); };
					if (Proche == INDEX_NONE || Loin(I) < Loin(Proche)) { Proche = I; }
				}
				for (int32 I = 0; I < Etat.Extractions.Num(); ++I)
				{
					FHotPointMarqueExtraction& M = Etat.Extractions[I];
					const double Loin = FVector2D::Distance(M.PlaceCm, FVector2D(Oeil.X, Oeil.Y));
					// une navette ne se montre que si on peut encore l'attraper à pied ; le fourgon, toujours
					M.bEcran = M.Genre == EHotPointGenreSortie::Depart ? I == Proche || M.bEnCours
						: M.Genre == EHotPointGenreSortie::NavetteAttendue ? Loin < 15000.0 && M.ResteS <= 60 : M.Genre == EHotPointGenreSortie::NavetteLa ? Loin < 25000.0 : true;
				}
				const FHotPointEtatExtraction& EX = CanalX->GetExtraction();
				if (EX.Point >= 0)
				{
					Etat.ExtrFait = EX.FaitS;
					Etat.ExtrDuree = FMath::Max(1.f, EX.DureeS);
					Etat.bExtrPause = EX.bPause;
					Etat.bExtrFini = EX.bPeutPartir;
				}
			}
			if (Etat.Extractions.Num() != AvantNb || (Etat.ExtrFait >= 0.f) != (AvantFait >= 0.f) || FMath::FloorToInt32(Etat.ExtrFait / 5.f) != FMath::FloorToInt32(AvantFait / 5.f))
			{
				UE_LOG(LogHotPoint, Display, TEXT("ETAT EXTRACTION ECRAN : %d points%s%s, compteur %.0f / %.0f s%s"), Etat.Extractions.Num(),
					Etat.Extractions.Num() > 0 ? TEXT(" : ") : TEXT(""), Etat.Extractions.Num() > 0 ? *Etat.Extractions[0].Texte : TEXT(""),
					Etat.ExtrFait, Etat.ExtrDuree, Etat.bExtrPause ? TEXT(" (pause)") : Etat.bExtrFini ? TEXT(" (fini)") : TEXT(""));
			}
		}
		Etat.NomGarage.Reset();
		const UHotPointSalon* SalonGarage = Etat.bAuVolant ? nullptr : UHotPointSalon::De(Pion);
		if (SalonGarage && LargeurVue > 0 && HauteurVue > 0)
		{
			double Limite = 1500.;
			for (const AHotPointVoiture* Auto : SalonGarage->GetClesGarage())
			{
				if (!IsValid(Auto) || !Auto->DepartFerme() || Auto->GetNomCarrosserie().IsEmpty()) continue;
				const double Distance = FVector::Dist(Pion->GetActorLocation(), Auto->GetActorLocation());
				if (Distance >= Limite) continue;
				Limite = Distance;
				Etat.NomGarage.Reset();
				FVector2D Point;
				if (Distance < 300. || !PC->ProjectWorldLocationToScreen(Auto->GetActorLocation() + FVector(0, 0, 155), Point, true)) continue;
				Etat.NomGarage = Auto->GetNomCarrosserie().Replace(TEXT("_"), TEXT(" "));
				Etat.DistanceGarageM = FMath::RoundToInt(Distance * 0.01);
				Etat.PositionGarage = FVector2f(Point.X / LargeurVue, Point.Y / HauteurVue);
			}
		}
		for (TActorIterator<ACharacter> It(GetWorld()); It && LargeurVue > 0; ++It)
		{
			ACharacter* Autre = *It;
			if (Autre == Pion || Autre->IsHidden())
			{
				continue;
			}
			const UHotPointSante* SanteAutre = Autre->FindComponentByClass<UHotPointSante>();
			const UHotPointArrestation* ArrAutre = Autre->FindComponentByClass<UHotPointArrestation>();
			const bool bATerre = SanteAutre && SanteAutre->EstATerre() && !SanteAutre->EstMort();
			const bool bMenotte = ArrAutre && ArrAutre->EstMenotte();
			if (!bATerre && !bMenotte)
			{
				continue;
			}
			const AHotPointEtatJoueur* SonEtat = AHotPointEtatJoueur::De(Autre);
			const bool bAllie = SonEtat && MonCamp != EHotPointEquipe::Aucune && SonEtat->GetEquipe() == MonCamp;
			const FVector Tete = Autre->GetActorLocation() + FVector(0.0, 0.0, Autre->GetSimpleCollisionHalfHeight() + 40.0);
			const float DistanceM = static_cast<float>(FVector::Dist(Oeil, Tete) / 100.0);
			if (!bAllie && !(bMenotte && MonCamp == EHotPointEquipe::Police))
			{
				if (DistanceM > 50.f)
				{
					continue;
				}
				FCollisionQueryParams Requete(SCENE_QUERY_STAT(EtiquetteCorps), false, Pion);
				Requete.AddIgnoredActor(Autre);
				if (GetWorld()->LineTraceTestByChannel(Oeil, Tete, ECC_Visibility, Requete))
				{
					continue;
				}
			}
			FVector2D PointEcran;
			if (!PC->ProjectWorldLocationToScreen(Tete, PointEcran, true))
			{
				continue;
			}
			const double Fin = bMenotte ? ArrAutre->GetFinSurPlace() : SanteAutre->GetFinATerre();
			const int32 Reste = FMath::Max(0, FMath::CeilToInt(Fin - Heure));
			FHotPointEtiquetteCorps Etiquette;
			Etiquette.Position = FVector2f(static_cast<float>(PointEcran.X / LargeurVue), static_cast<float>(PointEcran.Y / HauteurVue));
			Etiquette.Texte = Fin > 0.0 ? FString::Printf(TEXT("%s %d:%02d"), bMenotte ? TEXT("MENOTTÉ") : TEXT("À TERRE"), Reste / 60, Reste % 60)
				: FString(bMenotte ? TEXT("MENOTTÉ") : TEXT("À TERRE"));
			Etiquette.DistanceM = DistanceM;
			Etiquette.bAllie = bAllie;
			Etiquette.bMenotte = bMenotte;
			Etat.Etiquettes.Add(Etiquette);
		}
		// T30 : les marques reçues par radio
		if (const UHotPointRadio* Radio = LargeurVue > 0 && HauteurVue > 0 ? UHotPointRadio::De(Pion) : nullptr)
		{
			for (const FHotPointMarqueRadio& M : Radio->GetMarques())
			{
				const HotPointRadio::FAppel* A = HotPointRadio::Appel(M.Appel);
				const FVector Ou = (M.Suivi.IsValid() ? M.Suivi->GetActorLocation() : M.Lieu) + FVector(0.0, 0.0, 130.0);
				FVector2D PointRadio;
				if (!A || FVector::DotProduct((Ou - Oeil).GetSafeNormal(), Regard.Vector()) <= 0.f || !PC->ProjectWorldLocationToScreen(Ou, PointRadio, true)) { continue; }
				FHotPointEtiquetteCorps Marque;
				Marque.Position = FVector2f(static_cast<float>(PointRadio.X / LargeurVue), static_cast<float>(PointRadio.Y / HauteurVue));
				Marque.Texte = A->Texte + TEXT(" · ") + M.Auteur;
				Marque.DistanceM = static_cast<float>(FVector::Dist(Oeil, Ou) / 100.0);
				Marque.bAllie = true;
				Etat.Etiquettes.Add(Marque);
			}
		}
	}

	// la chaleur : celle de notre état de joueur, décidée par le serveur et répliquée (Heat/HotPointChaleur)
	const AHotPointEtatJoueur* EtatNous = AHotPointEtatJoueur::De(Pion);
	Etat.Chaleur = EtatNous ? EtatNous->GetChaleur() : -1.f;
	// 03.4 / 03.5 : ce que le serveur dit de nous (posture, oubli, repérage : à nous seul) et, pour la police, les recherchés en ville
	Etat.bPolice = EtatNous && EtatNous->GetEquipe() == EHotPointEquipe::Police;
	Etat.bRecherche = EtatNous && !Etat.bPolice && EtatNous->EstRecherche();
	Etat.bArme = Etat.bRecherche && EtatNous->EstArme();
	Etat.Oubli = EtatNous ? EtatNous->GetOubli() : 0.f;
	Etat.Radio.Reset();
	if (const UHotPointRadio* Radio = UHotPointRadio::De(Pion))
	{
		if (Radio->bRoue || CVarRadio.GetValueOnGameThread() != 0)
		{
			for (const HotPointRadio::FAppel& A : HotPointRadio::Appels()) { Etat.Radio.Add({ A.Nom, Radio->Reprise(A.Cle) }); }
			Etat.RadioChoix = Radio->bRoue ? Radio->Choix : 0;
		}
	}
	Etat.Dossiers.Reset();
	const APlayerController* Lecteur = Cast<APlayerController>(Pion->GetController());
	Etat.bCarnetOuvert = Lecteur && Etat.bPolice && (Lecteur->IsInputKeyDown(HotPointTouches::Touche(TEXT("Carnet"))) || CVarCarnet.GetValueOnGameThread() != 0);
	if (const AHotPointIndicesCarnet* Carnet = Etat.bCarnetOuvert ? AHotPointIndicesCarnet::De(Lecteur) : nullptr)
	{
		const UHotPointPartie* LaPartie = UHotPointPartie::Get(this);
		for (const FHotPointDossier& D : Carnet->GetDossiers())
		{
			if (Etat.Dossiers.Num() >= 4) { break; }
			FHotPointEtatInterface::FDossierIci& F = Etat.Dossiers.AddDefaulted_GetRef();
			F.Titre = D.Nom + (D.bIdentifie ? TEXT("  ·  IDENTIFIÉ") : TEXT(""));
			F.bIdentifie = D.bIdentifie;
			const auto Ligne = [&F](const FString& T) { if (!T.IsEmpty()) { F.Lignes.Add(T.Len() > 62 ? T.Left(60) + TEXT("…") : T); } };
			Ligne(D.Preuves);
			Ligne(D.Methode.IsEmpty() ? FString() : TEXT("Méthode : ") + D.Methode);
			Ligne(D.Vu);
			FHotPointLigneCarnet Ou;
			Ou.Texte = FString::Printf(TEXT("Il y a %d min"), LaPartie ? FMath::Max(0, FMath::FloorToInt32((LaPartie->GetHeurePartieS() - D.HeureS) / 60.f)) : 0);
			Ou.Lieu = D.Lieu;
			Ligne(AHotPointIndicesCarnet::TexteAffiche(Ou, Pion->GetActorLocation()));
		}
	}
	Etat.Cles.Reset();
	const UHotPointSac* SacCles = UHotPointSac::De(Pion);
	Etat.bTrousseau = SacCles && !Etat.bPolice && (SacCles->bTrousseau || CVarTrousseau.GetValueOnGameThread() != 0);
	if (Etat.bTrousseau)
	{
		Etat.PlacesCles = SacCles->GetContenu().PlacesCles;
		Etat.ChoixCle = SacCles->ChoixCle;
		Etat.GesteCle = SacCles->GesteCle;
		for (const FHotPointCle& C : SacCles->GetContenu().Cles)
		{
			const FString Nom = HotPointCles::Texte(C);
			Etat.Cles.Add({ Nom.Len() > 44 ? Nom.Left(42) + TEXT("…") : Nom, C.Usages > 0 ? FString::Printf(TEXT("× %d"), C.Usages) : FString(), C.bSure });
		}
	}
	Etat.SonsEntendus.Reset();
	if (const UHotPointSens* Sens = UHotPointSens::De(Pion))
	{
		for (const FHotPointSonEntendu& Entendu : Sens->GetEntendus())
		{
			const HotPointSens::FSon* Quoi = HotPointSens::Son(Entendu.Son);
			const float Age = static_cast<float>(GetWorld()->GetTimeSeconds() - Entendu.A) / HotPointSens::Reglage(TEXT("fleche_s"), 10.f);
			if (Quoi) { Etat.SonsEntendus.Add({ Quoi->Affiche, static_cast<float>(FMath::DegreesToRadians(FRotator::NormalizeAxis(Entendu.CapDeg - Pion->GetViewRotation().Yaw))), FMath::Clamp(1.f - Age, 0.f, 1.f) }); }
		}
	}
	Etat.Reperage = (EtatNous && !Etat.bPolice) ? EtatNous->GetReperage() : 0.f;
	if (Etat.Reperage > 0.f)
	{
		const FVector Vers = EtatNous->GetSourceReperage() - Pion->GetActorLocation();
		Etat.ReperageAngle = FMath::DegreesToRadians(FRotator::NormalizeAxis(Vers.Rotation().Yaw - Pion->GetViewRotation().Yaw));
	}
	{
		// 03.4 / 03.5 : le journal de ce que ce client reçoit de son état (une ligne à chaque changement ; les essais réseau la lisent)
		static FString DerniereLigneEtat;
		const FString Ligne = EtatNous ? FString::Printf(TEXT("chaleur %.0f, recherche %d, arme %d, oubli %.1f, reperage %.1f, proprietaire %s"),
			EtatNous->GetChaleur(), (int32)EtatNous->EstRecherche(), (int32)EtatNous->EstArme(), EtatNous->GetOubli(), EtatNous->GetReperage(),
			EtatNous->GetOwner() ? *EtatNous->GetOwner()->GetName() : TEXT("aucun")) : FString(TEXT("pas d'etat"));
		if (GetWorld()->GetNetMode() == NM_Client && Ligne != DerniereLigneEtat)
		{
			DerniereLigneEtat = Ligne;
			UE_LOG(LogHotPoint, Log, TEXT("ETAT ECRAN %s"), *Ligne);
		}
	}
	Etat.NbRecherches = 0;
	Etat.NomsRecherches.Reset();
	if (Etat.bPolice)
	{
		if (const AGameStateBase* GS = GetWorld()->GetGameState())
		{
			for (const APlayerState* PS : GS->PlayerArray)
			{
				const AHotPointEtatJoueur* Autre = Cast<AHotPointEtatJoueur>(PS);
				if (Autre && Autre->EstRecherche() && Autre->GetEquipe() != EHotPointEquipe::Police)
				{
					if (++Etat.NbRecherches <= 3)
					{
						Etat.NomsRecherches += (Etat.NomsRecherches.IsEmpty() ? TEXT("") : TEXT(" · ")) + Autre->GetPlayerName();
					}
				}
			}
		}
	}

	// le quartier où l'on se trouve
	LireQuartiers();
	const FVector Ici = Pion->GetActorLocation();
	const FVector2D IciM(Ici.X / 100.0, Ici.Y / 100.0);
	Etat.Quartier.Reset();
	for (const TPair<FString, TArray<FVector2D>>& Q : Quartiers)
	{
		if (DansPolygone(IciM, Q.Value))
		{
			Etat.Quartier = Q.Key;
			break;
		}
	}

	// la mini-carte : centrée sur le joueur, le nord en haut
	PreparerCarte();
	Etat.bCarte = MatiereCarte != nullptr && CoteCarteCm > 0.f;
	if (Etat.bCarte)
	{
		MatiereCarte->SetScalarParameterValue(TEXT("PosU"), (Ici.Y - OrigineCarteCm.Y) / CoteCarteCm);
		MatiereCarte->SetScalarParameterValue(TEXT("PosV"), (OrigineCarteCm.X + CoteCarteCm - Ici.X) / CoteCarteCm);
	}
	// GD §9 bis : les médecins sur la mini-carte, même calcul que la matière (Tools/joueur/faire_interface_jeu.py : (UV − 0,5) × Zoom + Pos) :
	// un point du monde est à ((Y − Yici) / Côté / Zoom, (Xici − X) / Côté / Zoom) du centre, en part du diamètre
	Etat.MedecinsCarteOff.Reset();
	if (Etat.bCarte)
	{
		const float Zoom = FMath::Max(MatiereCarte->K2_GetScalarParameterValue(TEXT("Zoom")), 0.01f);
		if (Etat.RepereCm.IsSet())
		{
			const FVector2D M = Etat.RepereCm.GetValue();
			Etat.RepereMini = FVector2f((M.Y - Ici.Y) / CoteCarteCm / Zoom, (Ici.X - M.X) / CoteCarteCm / Zoom);
		}
		for (const FVector& M : Etat.MedecinsCarte)
		{
			Etat.MedecinsCarteOff.Add(FVector2f((M.Y - Ici.Y) / CoteCarteCm / Zoom, (Ici.X - M.X) / CoteCarteCm / Zoom));
		}
		// le journal (essais) : une ligne quand les états des croix changent, avec leur place (part du diamètre) et leur couleur
		FString Resume;
		for (int32 I = 0; I < Etat.MedecinsCarteOff.Num() && I < Etat.MedecinsCarteEtat.Num(); ++I)
		{
			const uint8 Et = Etat.MedecinsCarteEtat[I];
			Resume += FString::Printf(TEXT(" (%.2f, %.2f %s)"), Etat.MedecinsCarteOff[I].X, Etat.MedecinsCarteOff[I].Y, Et == 0 ? TEXT("verte") : (Et == 1 ? TEXT("orange") : TEXT("grise")));
		}
		FString Cle;
		for (const uint8 Et : Etat.MedecinsCarteEtat) { Cle.AppendInt(Et); }
		if (Cle != MedecinsCarteJournal)
		{
			MedecinsCarteJournal = Cle;
			UE_LOG(LogHotPoint, Warning, TEXT("MEDECINS CARTE : %d croix (zoom %.3f) :%s"), Etat.MedecinsCarteOff.Num(), Zoom, *Resume);
		}
	}

	// 07.11 / 07.12 : la piste à l'écran (cercles, fil du central, ce qui a trahi le voleur)
	LirePiste(Ici, PC ? PC->PlayerState : nullptr);
	SuivreGrandeCarte(PC, Ici);

	ProchainRangement -= DeltaTime;
	if (ProchainRangement <= 0.f)
	{
		ProchainRangement = 0.5f;
		ReplierInterfaceDeLaBase();
		ReplierHorlogeDuCiel();
	}

	// développement seulement : les états du dessin (planche 2)
	const int32 Demo = CVarDemo.GetValueOnGameThread();
	if (Demo > 0)
	{
		Etat.BouclierMax = 70.f; Etat.Bouclier = Demo == 1 ? 35.f : 0.f;
		Etat.Vie = Demo == 1 ? 64.f : 22.f;
		Etat.ReserveEndurance = 50.f; Etat.Endurance = Demo == 1 ? 9.f : 0.f; Etat.bEssouffle = Demo == 2; Etat.EnduranceVisible = 1.f;
		Etat.bArmeEnMain = true; Etat.ChargeurMax = 12; Etat.Chargeur = Demo == 1 ? 3 : 0; Etat.Reserve = 45;
		Etat.Rechargement = Demo == 2 ? 0.6f : -1.f;
		// 07.8 à 07.10 (captures) : 3 = à terre, abandon pas encore permis ; 4 = menotté, se rendre en cours ; 5 = à terre, abandon
		// interdit par un policier proche, et des étiquettes de corps
		if (Demo >= 3)
		{
			FHotPointEcranCorps& EC = Etat.Corps;
			EC = FHotPointEcranCorps();
			EC.Touche = TEXT("X");
			if (Demo == 4)
			{
				EC.Etat = EHotPointEtatCorpsEcran::Menotte; EC.Titre = TEXT("MENOTTÉ"); EC.Compteur = TEXT("1:12"); EC.Anneau = 0.8f;
				EC.Aide = TEXT("Un allié peut te délivrer : tu gardes tout"); EC.Aide2 = TEXT("Ton équipe voit où tu es");
				EC.Action = TEXT("maintenir 3 s : se rendre"); EC.ActionAvancee = 0.4f;
			}
			else
			{
				EC.Etat = EHotPointEtatCorpsEcran::ATerre; EC.Titre = TEXT("À TERRE"); EC.Compteur = Demo == 3 ? TEXT("2:21") : TEXT("0:31"); EC.Anneau = Demo == 3 ? 0.94f : 0.2f;
				EC.Aide = TEXT("Un allié peut te relever"); EC.Aide2 = TEXT("Allié le plus proche : 85 m");
				EC.Action = TEXT("maintenir 3 s : abandonner (tu perds ce que tu portes)");
				EC.RaisonGrisee = Demo == 3 ? TEXT("dans 0:11") : TEXT("Policier trop proche");
			}
			if (Demo == 5)
			{
				FHotPointEtiquetteCorps A; A.Position = FVector2f(0.38f, 0.46f); A.Texte = TEXT("À TERRE 1:52"); A.DistanceM = 34.f; A.bAllie = true;
				FHotPointEtiquetteCorps B; B.Position = FVector2f(0.64f, 0.40f); B.Texte = TEXT("MENOTTÉ 1:12"); B.DistanceM = 21.f; B.bMenotte = true;
				Etat.Etiquettes = { A, B };      // la carte reste : abandon grisé « Policier trop proche », anneau rouge sous le quart
			}
			Etat.Invite.Reset();
		}
	}

	// T86 : la règle d'écran, sur ce qui vient d'être lu ; TAB maintenu montre tout
	{
		const AActor* Corps = Voiture ? Voiture : Pion;
		const bool bConsulte = CVarConsulter.GetValueOnGameThread() != 0 || PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Consulter")));
		Regles.MettreAJour(Etat, DeltaTime, Corps->GetVelocity().Size() > 20.0, bConsulte);
		Etat.Opa = Regles.GetOpacites();
		Etat.Message = Regles.GetMessage();
		Etat.MessageOpacite = Regles.GetMessageOpacite();
	}
}

void UHotPointInterfaceJeu::LireLaBase(APawn* Pion, float DeltaTime)
{
	if (PionLu.Get() != Pion)
	{
		PionLu = Pion;
		ComposantBase.Reset();
		if (Cast<AHotPointJoueurFPS>(Pion)) { ComposantBase = Pion; }
		DerniereCase = -2;
	}
	if (!ComposantBase.IsValid())
	{
		for (UActorComponent* C : Pion->GetComponents())
		{
			if (C && C->GetClass()->GetName().StartsWith(TEXT("BP_MainComponent")))
			{
				ComposantBase = C;
				break;
			}
		}
	}
	const UObject* Base = ComposantBase.Get();
	// le menu du créateur (pack de menus) prend tout l'écran : notre interface de jeu s'efface derrière lui
	Etat.bValide = Base != nullptr && !UHotPointMenusPack::EstOuvert(Pion->GetWorld());
	if (!Base)
	{
		return;
	}
	// une seule vie : la NÔTRE (UHotPointSante, décidée par le serveur et répliquée) ; celle de la base seulement si ce joueur n'en porte pas encore
	if (const UHotPointSante* Sante = Pion->FindComponentByClass<UHotPointSante>())
	{
		Etat.Vie = Sante->GetSante();
		Etat.VieMax = Sante->GetSanteMax();
	}
	else
	{
		Etat.Vie = static_cast<float>(LireNombre(Base, TEXT("Health"), 0.0));
		Etat.VieMax = static_cast<float>(LireNombre(Base, TEXT("Health Maximal"), 100.0));
	}
	// 07.8, 07.9 : la carte d'état du corps (lue, jamais décidée ici)
	if (const UHotPointATerrePack* ATerreEcran = UHotPointATerrePack::De(Pion))
	{
		Etat.Corps = ATerreEcran->Ecran;
	}
	else
	{
		Etat.Corps = FHotPointEcranCorps();
	}
	// l'invite de la voiture (point e2) : tenue par le composant de conduite de ce joueur
	if (const UHotPointATerrePack* ATerre = UHotPointATerrePack::De(Pion); ATerre && !ATerre->Invite.IsEmpty())
	{
		// 02.6 à 02.9 : à terre (compte à rebours, abandon), relever un allié, hors de combat : avant tout le reste
		Etat.Invite = HotPointTouches::InviteAction(ATerre->Invite);
		Etat.InviteAvancee = ATerre->InviteAvancee;
	}
	else if (const UHotPointPriseGilet* Prise = UHotPointPriseGilet::De(Pion); Prise && !Prise->Invite.IsEmpty())
	{
		// 02.5 : la prise du gilet de police passe avant la voiture (barre : début décidé par le serveur)
		Etat.Invite = HotPointTouches::InviteAction(Prise->Invite);
		Etat.InviteAvancee = Prise->InviteAvancee;
	}
	else if (const UHotPointMains* Mains = UHotPointMains::De(Pion); Mains && !Mains->Invite.IsEmpty())
	{
		// 20/12 : E sur un lieu, un commerce, un distributeur, un sac, un civil ; ou sa signature
		Etat.Invite = HotPointTouches::InviteAction(Mains->Invite);
		Etat.InviteAvancee = Mains->InviteAvancee;
	}
	else if (const UHotPointSortieJoueur* Sortie = UHotPointSortieJoueur::De(Pion); Sortie && !Sortie->Invite.IsEmpty())
	{
		Etat.Invite = Sortie->Invite; // T80 : le téléphone, monter dans le véhicule du passeur
		Etat.InviteAvancee = Sortie->InviteAvancee;
	}
	else if (const UHotPointContact* Contact = UHotPointContact::De(Pion); Contact && !Contact->Invite.IsEmpty())
	{
		Etat.Invite = Contact->Invite; // T38 : étourdi, aveuglé, vide, rechargé
	}
	else if (const UHotPointSac* SacAvis = UHotPointSac::De(Pion); SacAvis && !SacAvis->AvisCles.IsEmpty())
	{
		Etat.Invite = SacAvis->AvisCles; // T49 : clé prise, usée, morte, trousseau plein
	}
	else if (const UHotPointProcedure* ProcedureIci = UHotPointProcedure::De(Pion); ProcedureIci && !ProcedureIci->Invite.IsEmpty())
	{
		Etat.Invite = ProcedureIci->Invite; // T31 : sommation, bavure, fouille
	}
	else if (const UHotPointRadio* RadioIci = UHotPointRadio::De(Pion); RadioIci && !RadioIci->Invite.IsEmpty())
	{
		Etat.Invite = RadioIci->Invite; // T30 : l'appel est parti, ou pourquoi non
	}
	else if (const UHotPointSens* SensIci = UHotPointSens::De(Pion); SensIci && !SensIci->Invite.IsEmpty())
	{
		// T27 : il observe, il écoute, ou son dernier constat
		Etat.Invite = SensIci->Invite;
		Etat.InviteAvancee = SensIci->InviteAvancee;
	}
	else if (const UHotPointSoins* Soins = Pion->FindComponentByClass<UHotPointSoins>(); Soins && !Soins->Invite.IsEmpty())
	{
		// 02.16 : le soin en cours (barre : début décidé par le serveur), ou « H — Se soigner » quand il manque de la santé
		Etat.Invite = Soins->Invite;
		Etat.InviteAvancee = Soins->InviteAvancee;
	}
	else if (const UHotPointConduitePack* Conduite = UHotPointConduitePack::De(Pion))
	{
		Etat.Invite = HotPointTouches::InviteAction(Conduite->Invite);
		Etat.InviteAvancee = Conduite->InviteAvancee;
	}
	else
	{
		Etat.Invite.Reset();
		Etat.InviteAvancee = -1.f;
	}
	// le gilet (point e3) : la barre bleue du dessin officiel, seulement quand un gilet est porté (BouclierMax = 0 sans gilet)
	const UHotPointArmure* Gilet = Pion->FindComponentByClass<UHotPointArmure>();
	Etat.Bouclier = Gilet ? Gilet->GetArmure() : 0.f;
	Etat.BouclierMax = Gilet ? Gilet->GetArmureMax() : 0.f;

	// l'endurance : la nôtre, décidée par le serveur
	if (const UHotPointEnduranceJoueur* E = UHotPointEnduranceJoueur::De(Pion))
	{
		Etat.ReserveEndurance = E->GetReserve();
		Etat.Endurance = E->GetEndurance();
		Etat.bEssouffle = E->EstEpuise();
		PleineDepuis = Etat.Endurance >= Etat.ReserveEndurance - 0.01f ? PleineDepuis + DeltaTime : 0.f;
		Etat.EnduranceVisible = FMath::FInterpTo(Etat.EnduranceVisible, PleineDepuis < 2.f ? 1.f : 0.f, DeltaTime, 8.f);
	}
	else
	{
		Etat.ReserveEndurance = 0.f;
	}

	// les armes : l'arme en main (indice de la base : 0 = arme longue, 1 = arme de poing, ordre de l'équipement de départ)
	if (const auto* FPS = Cast<AHotPointJoueurFPS>(Pion))
	{
		Etat.CaseActive = FPS->CaseFPS();
		Etat.NombreArmes = 2;
		Etat.bArmePrincipale = !FPS->ArmePrincipale().IsNone();
		Etat.bLunette = FPS->LunetteFPS();
		const FHotPointArmeMains* Principale = HotPointArmesMains::Trouver(FPS->ArmePrincipale());
		Etat.bPrincipalePoing = Principale && Principale->bPoing;
		Etat.bArmeEnMain = Etat.CaseActive >= 0 && FPS->PeutUtiliserFPS();
		FPS->LireBallesFPS(Etat.Chargeur, Etat.ChargeurMax, Etat.Reserve, Etat.Rechargement);
		Etat.Grenades = 0;
		return;
	}
	const int32 Indice = static_cast<int32>(LireNombre(Base, TEXT("WeaponInHandsIndex"), -1.0));
	Etat.NombreArmes = LireTaille(Base, TEXT("Weapons"));
	Etat.bArmePrincipale = true;
	Etat.bLunette = false;
	Etat.bArmeEnMain = Indice >= 0;
	Etat.CaseActive = Indice;

	// les munitions : les compteurs de l'interface de la base (repliée, mais toujours tenue à jour par la base)
	if (!CompteurChargeur.IsValid() || !CompteurReserve.IsValid() || !CompteurGrenades.IsValid())
	{
		const UWorld* Monde = GetWorld();
		for (TObjectIterator<UUserWidget> It; It; ++It)
		{
			if (It->GetWorld() != Monde || It->GetClass()->GetName() != TEXT("WB_Ammo_Counter_C"))
			{
				continue;
			}
			const FString Nom = It->GetName();
			if (Nom == TEXT("AmmoinClip")) { CompteurChargeur = *It; }
			else if (Nom == TEXT("TotalAmmo")) { CompteurReserve = *It; }
			else if (Nom == TEXT("Grenades")) { CompteurGrenades = *It; }
		}
	}
	Etat.Chargeur = LireCompteur(CompteurChargeur.Get());
	Etat.Reserve = LireCompteur(CompteurReserve.Get());
	Etat.Grenades = LireCompteur(CompteurGrenades.Get());
	if (Etat.Chargeur < 0 || Etat.Reserve < 0)
	{
		Etat.bArmeEnMain = false;
	}
	// la taille du chargeur : le plus grand nombre vu depuis que cette arme est en main (elle arrive pleine, ou le devient au rechargement)
	if (Indice != DerniereCase)
	{
		DerniereCase = Indice;
		Etat.ChargeurMax = 0;
	}
	Etat.ChargeurMax = FMath::Max(Etat.ChargeurMax, Etat.Chargeur);

	// le rechargement : le montage d'animation « Reload » de la base, s'il joue
	Etat.Rechargement = -1.f;
	TInlineComponentArray<USkeletalMeshComponent*> Corps(Pion);
	for (const USkeletalMeshComponent* C : Corps)
	{
		const UAnimInstance* Anim = C ? C->GetAnimInstance() : nullptr;
		const UAnimMontage* M = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
		if (M && M->GetName().Contains(TEXT("Reload"), ESearchCase::IgnoreCase) && M->GetPlayLength() > 0.f)
		{
			Etat.Rechargement = FMath::Clamp(Anim->Montage_GetPosition(M) / M->GetPlayLength(), 0.f, 1.f);
			break;
		}
	}
}

void UHotPointInterfaceJeu::ReplierInterfaceDeLaBase()
{
	// L'interface de jeu de la base reste créée (elle tient ses compteurs à jour), mais ses blocs que notre écran remplace sont repliés :
	// vie, niveau, mini-carte, munitions, faim et soif, point central, message d'aide.
	static const FName Blocs[] = { TEXT("WB_Stats_Container"), TEXT("WB_Minimap"), TEXT("WeaponsDataContainer"), TEXT("HorizontalBox_95"), TEXT("CentralDot"), TEXT("TextBlock_109") };
	const UWorld* Monde = GetWorld();
	for (TObjectIterator<UUserWidget> It; It; ++It)
	{
		if (It->GetWorld() != Monde)
		{
			continue;
		}
		// le réticule de la base (cercle en pointillés autour du centre) : le nôtre le remplace
		const FString Classe = It->GetClass()->GetName();
		if ((Classe.Contains(TEXT("Reticle")) || Classe.Contains(TEXT("Crosshair")) || Classe.StartsWith(TEXT("WB_Aim_"))) && It->GetVisibility() != ESlateVisibility::Collapsed)
		{
			It->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (Classe != TEXT("WB_Gameplay_Container_C"))
		{
			continue;
		}
		for (const FName& Nom : Blocs)
		{
			UWidget* Bloc = It->GetWidgetFromName(Nom);
			if (Bloc && Bloc->GetVisibility() != ESlateVisibility::Collapsed)
			{
				Bloc->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UHotPointInterfaceJeu::ReplierHorlogeDuCiel()
{
	// Notre ciel (VilleNeuve/HotPointCiel.cpp) affiche l'heure du jour en haut à droite, là où le dessin officiel met la mini-carte.
	// Le dessin n'a pas d'heure du jour : on la replie tant que cette interface est à l'écran (sans toucher au code du ciel).
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UGameViewportClient* Vue = Joueur ? Joueur->ViewportClient.Get() : nullptr;
	const TSharedPtr<SViewport> Fenetre = Vue ? Vue->GetGameViewportWidget() : nullptr;
	if (!Fenetre.IsValid())
	{
		return;
	}
	TArray<TSharedRef<SWidget>> Heures;
	ChercherHeures(Fenetre.ToSharedRef(), Heures, 0);
	for (const TSharedRef<SWidget>& H : Heures)
	{
		H->SetVisibility(EVisibility::Collapsed);
	}
}

void UHotPointInterfaceJeu::LireTextesFil()
{
	if (bFilLu)
	{
		return;
	}
	bFilLu = true;
	TArray<FString> Lignes;
	if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / TEXT("Data/Interface/FilCentral.csv"))))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Interface de jeu : Data/Interface/FilCentral.csv absent, fil du central sans textes"));
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> C;
		Lignes[I].ParseIntoArray(C, TEXT(","), false);
		if (C.Num() >= 3)
		{
			TextesFil.Add(FName(*C[0].TrimStartAndEnd()), TPair<FString, FString>(C[1].TrimStartAndEnd(), C[2].TrimStartAndEnd()));
		}
	}
	// les noms affichés des lieux : la dernière colonne (nom_affiche) de la table des lieux de la carte
	Lignes.Reset();
	FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Lieux_VilleNeuve.csv")));
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> C;
		Lignes[I].ParseIntoArray(C, TEXT(","), false);
		if (C.Num() >= 2 && !C.Last().TrimStartAndEnd().IsEmpty())
		{
			NomsLieux.Add(FName(*C[0].TrimStartAndEnd()), C.Last().TrimStartAndEnd().TrimQuotes());
		}
	}
}

void UHotPointInterfaceJeu::LirePiste(const FVector& Ici, const APlayerState* Moi)
{
	Etat.PisteOff.Reset();
	Etat.PisteRayon.Reset();
	Etat.PisteTeinte.Reset();
	Etat.PisteLieu.Reset();
	Etat.PisteCentreCm.Reset();
	Etat.PisteRayonCm.Reset();
	Etat.FilCentral.Reset();
	Etat.Trahi.Reset();
	Etat.AlerteLieu.Reset();
	const UHotPointPiste* Piste = UHotPointPiste::Get(this);
	const TArray<FHotPointPointChaud>* Recus = Piste ? Piste->GetPointsRecus() : nullptr;
	const UHotPointPartie* Partie = UHotPointPartie::Get(this);
	const float Heure = Partie ? Partie->GetHeurePartieS() : 0.f;
	// le camp se lit dans ce que le serveur a envoyé : un voleur ne reçoit que son propre point (« ce qui t'a trahi ») ; les points
	// des autres ne vont qu'aux policiers (fil du central). Aucun choix de camp ici, donc rien à tromper.
	bool bCentral = false;
	LireTextesFil();
	const float PerduS = FMath::Max(1.f, HotPointPisteDonnees::Reglage(TEXT("perdu_apres_s"), 90.f));
	const float FusionS = HotPointPisteDonnees::Reglage(TEXT("fusion_s"), 20.f);
	const float GardeS = HotPointPisteDonnees::Reglage(TEXT("appel_garde_s"), 120.f);
	const int32 AppelsMax = FMath::Max(1, FMath::RoundToInt(HotPointPisteDonnees::Reglage(TEXT("appels_max"), 4.f)));
	const float Zoom = (Etat.bCarte && MatiereCarte) ? FMath::Max(MatiereCarte->K2_GetScalarParameterValue(TEXT("Zoom")), 0.01f) : 0.f;
	auto Texte = [this](FName Source, bool bPourPolice) -> FString
	{
		if (const TPair<FString, FString>* T = TextesFil.Find(Source))
		{
			return bPourPolice ? T->Key : T->Value;
		}
		return bPourPolice ? FString(TEXT("Signalement")) : FString(TEXT("un signalement"));
	};
	auto Endroit = [this](const FHotPointPointChaud& Point) -> FString
	{
		if (!Point.Lieu.IsNone())
		{
			const FString* Nom = NomsLieux.Find(Point.Lieu);
			return Nom ? *Nom : Point.Lieu.ToString();
		}
		LireQuartiers();
		const FVector2D M(Point.Centre.X / 100.0, Point.Centre.Y / 100.0);
		for (const TPair<FString, TArray<FVector2D>>& Q : Quartiers)
		{
			if (DansPolygone(M, Q.Value))
			{
				return Q.Key;
			}
		}
		return FString();
	};
	FString CleVoleur;
	if (Recus && Piste)
	{
		for (const FHotPointPointChaud& Point : *Recus)
		{
			const float Age = FMath::Max(0.f, Heure - Point.SignaleA);
			if (Zoom > 0.f && CoteCarteCm > 0.f)
			{
				Etat.PisteOff.Add(FVector2f((Point.Centre.Y - Ici.Y) / CoteCarteCm / Zoom, (Ici.X - Point.Centre.X) / CoteCarteCm / Zoom));
				Etat.PisteRayon.Add(Piste->RayonActuelM(Point) * 100.f / CoteCarteCm / Zoom);
				const FLinearColor Base = Point.Palier >= 4 ? Couleur(0xC8, 0x10, 0x30) : (Point.Palier == 3 ? Couleur(0xFF, 0x3D, 0x3D)
					: (Point.Palier == 2 ? Couleur(0xFF, 0x7A, 0x3D) : Couleur(0xFF, 0xC8, 0x3D)));
				Etat.PisteTeinte.Add(Voile(Base, FMath::Lerp(1.f, 0.35f, FMath::Clamp(Age / PerduS, 0.f, 1.f))));
				Etat.PisteLieu.Add(!Point.Lieu.IsNone());
				Etat.PisteCentreCm.Add(FVector2D(Point.Centre.X, Point.Centre.Y));
				Etat.PisteRayonCm.Add(Piste->RayonActuelM(Point) * 100.f);
			}
			if (Point.Suspect != Moi)
			{
				bCentral = true;
				float& Vu = SignalesVus.FindOrAdd(Point.Suspect, -1.f);
				if (Point.SignaleA + 1.f < Vu)
				{
					Vu = -1.f; // une nouvelle partie : l'horloge est repartie
				}
				if (Point.SignaleA > Vu + 0.01f)
				{
					Vu = Point.SignaleA;
					FString T = Texte(Point.Source, true);
					if (!T.IsEmpty() && !Point.Description.IsEmpty()) { T += TEXT(", ") + Point.Description; } // T60 : « Caméra, arme visible »
					const FString Lieu = Endroit(Point);
					FAppelCentral* Meme = Appels.FindByPredicate([&](const FAppelCentral& A)
						{ return A.Texte == T && A.Lieu == Lieu && Point.SignaleA - A.Heure < FusionS; });
					if (Meme)
					{
						++Meme->Nombre;
						Meme->Heure = Point.SignaleA;
					}
					else
					{
						Appels.Add({ T, Lieu, Point.SignaleA, 1 });
					}
					// 03.4 (L21) : une alerte au lieu exact s'affiche en grand chez le policier, quelques secondes (jamais une ancienne)
					if (!Point.Lieu.IsNone() && Age < 3.f)
					{
						AlerteLieuTexte = FString::Printf(TEXT("%s : %s"), *HotPointUI::Majuscules(T), *HotPointUI::Majuscules(Lieu));
						AlerteLieuJusqua = Heure + HotPointPisteDonnees::Reglage(TEXT("alerte_lieu_s"), 6.f);
					}
					if (Age < 3.f)
					{
						// T86 : un appel du central est un message ; seul le plus frais attend, une alarme au lieu exact passe devant
						FHotPointMessageEcran Mot;
						const bool bLieu = !Point.Lieu.IsNone();
						Mot.Cle = bLieu ? TEXT("ALARME") : TEXT("CENTRAL");
						Mot.Cartouche = bLieu ? TEXT("ALARME") : TEXT("CENTRAL");
						Mot.Texte = Lieu.IsEmpty() ? T : T + TEXT(" : ") + Lieu;
						Mot.Couleur = bLieu ? Couleur(0xC8, 0x1E, 0x1E) : Couleur(0x1F, 0x4F, 0xB8);
						Mot.Priorite = bLieu ? 3 : 1;
						Regles.Annoncer(MoveTemp(Mot));
					}
				}
			}
			else
			{
				// un voleur ne reçoit que son propre point (le serveur filtre) ; rien pour une alarme silencieuse (texte vide)
				const FString T = Texte(Point.Source, false);
				if (!T.IsEmpty())
				{
					// T91 : la cause se lit à partir du niveau 3 ; avant, il sait seulement qu'on l'a vu
					const bool bCause = HotPointRevelation::Ouvert(Moi, TEXT("REPERE_CAUSE"));
					Etat.Trahi = bCause ? FString::Printf(TEXT("REPÉRÉ : %s · il y a %d s"), *T, FMath::FloorToInt(Age))
						: FString::Printf(TEXT("REPÉRÉ · il y a %d s"), FMath::FloorToInt(Age));
					CleVoleur = T;
					if (Point.SignaleA + 1.f < TrahiVu) { TrahiVu = -1.f; } // nouvelle partie
					if (Point.SignaleA > TrahiVu + 0.01f && Age < 5.f)
					{
						TrahiVu = Point.SignaleA;
						FHotPointDebutant::NoterErreur(Point.Source);
						FHotPointMessageEcran Mot;
						Mot.Cle = TEXT("REPERE");
						Mot.Cartouche = TEXT("REPÉRÉ");
						Mot.Texte = bCause ? T : FString(TEXT("la police sait où tu es"));
						Mot.Couleur = Couleur(0xC8, 0x1E, 0x1E);
						Mot.Priorite = 3;
						Regles.Annoncer(MoveTemp(Mot));
					}
				}
			}
		}
	}
	if (bCentral || !Appels.IsEmpty())
	{
		Appels.RemoveAll([&](const FAppelCentral& A) { return Heure - A.Heure > GardeS || A.Heure > Heure + 1.f; });
		Appels.Sort([](const FAppelCentral& A, const FAppelCentral& B) { return A.Heure > B.Heure; });
		for (int32 I = 0; I < Appels.Num() && I < AppelsMax; ++I)
		{
			const FAppelCentral& A = Appels[I];
			FString Ligne = FString::Printf(TEXT("[%s]"), *A.Texte);
			if (!A.Lieu.IsEmpty())
			{
				Ligne += TEXT(" ") + A.Lieu;
			}
			if (A.Nombre > 1)
			{
				Ligne += FString::Printf(TEXT(" ×%d"), A.Nombre);
			}
			const int32 Il = FMath::FloorToInt(FMath::Max(0.f, Heure - A.Heure));
			Ligne += Il < 2 ? FString(TEXT(" · à l'instant")) : FString::Printf(TEXT(" · il y a %d s"), Il);
			Etat.FilCentral.Add(Ligne);
		}
	}
	if (AlerteLieuJusqua > Heure && AlerteLieuJusqua - Heure < 60.f)
	{
		Etat.AlerteLieu = AlerteLieuTexte;
	}
	// le journal (essais) : une ligne quand ce que voit ce joueur change
	const FString Cle = FString::Printf(TEXT("%s : %d cercle(s), %d appel(s)%s%s%s%s"), bCentral ? TEXT("central") : (CleVoleur.IsEmpty() ? TEXT("rien") : TEXT("son point")),
		Recus ? Recus->Num() : 0, Etat.FilCentral.Num(), Appels.IsEmpty() ? TEXT("") : *(TEXT(", dernier ") + Appels[0].Texte + TEXT(" ") + Appels[0].Lieu),
		CleVoleur.IsEmpty() ? TEXT("") : TEXT(", repéré par "), *CleVoleur, Etat.AlerteLieu.IsEmpty() ? TEXT("") : *(TEXT(", EN GRAND ") + Etat.AlerteLieu));
	if (Cle != PisteJournal)
	{
		PisteJournal = Cle;
		UE_LOG(LogHotPoint, Warning, TEXT("PISTE ECRAN %s"), *Cle);
	}
}

void UHotPointInterfaceJeu::NaviguerCarte(FVector2f Ancre, float Crans, FVector2f Decalage)
{
	if (!Etat.bGrandeCarte) { return; }
	Etat.VueVille = HotPointGrandeCarte::Naviguer(Etat.VueVille, Ancre, Crans, Decalage);
	PinceauVille.SetUVRegion(Etat.VueVille);
}

void UHotPointInterfaceJeu::MarquerCarte(TOptional<FVector2f> Ancre)
{
	if (!Etat.bGrandeCarte) { return; }
	Etat.RepereCm.Reset();
	if (Ancre.IsSet())
	{
		const FVector2f UV = Etat.VueVille.Min + Ancre.GetValue() * Etat.VueVille.GetSize();
		Etat.RepereCm = HotPointGrandeCarte::DansVille(UV, Etat.CarteOrigineCm, Etat.CarteCoteCm);
	}
}

void UHotPointInterfaceJeu::RangerCarte()
{
	if (!Etat.bGrandeCarte && !LecteurCarte.IsValid()) { return; }
	Etat.bGrandeCarte = false;
	if (Ecran.IsValid())
	{
		if (Ecran->HasMouseCapture() && FSlateApplication::IsInitialized()) { FSlateApplication::Get().ReleaseAllPointerCapture(); }
		Ecran->SetVisibility(EVisibility::HitTestInvisible);
	}
	if (APlayerController* PC = LecteurCarte.Get())
	{
		PC->SetIgnoreLookInput(false);
		if (!UHotPointMenusPack::EstOuvert(PC->GetWorld()))
		{
			PC->SetShowMouseCursor(bCurseurAvantCarte);
			PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
		}
	}
	Etat.SurvolVille = FVector2f(-1.f);
	LecteurCarte.Reset();
}

void UHotPointInterfaceJeu::SuivreGrandeCarte(APlayerController* PC, const FVector& Ici)
{
	Etat.MoiCm = FVector2D(Ici.X, Ici.Y);
	Etat.CarteOrigineCm = OrigineCarteCm;
	Etat.CarteCoteCm = CoteCarteCm;
	const bool bAvant = Etat.bGrandeCarte;
	if (HotPointTouches::JustePressee(PC, TEXT("Carte"))) { Etat.bGrandeCarte = !Etat.bGrandeCarte; }
	if (CVarGrandeCarte.GetValueOnGameThread() > 0) { Etat.bGrandeCarte = true; }
	if (Etat.bEcranFin || Etat.bRetour || Etat.Corps.EstActif() || !Etat.bValide || CoteCarteCm <= 0.f || !PC)
	{
		Etat.bGrandeCarte = false;
	}
	if (Etat.bGrandeCarte && !ImageVille)
	{
		ImageVille = LoadObject<UTexture2D>(nullptr, TEXT("/Game/HotPoint/Interface/T_HP_Carte_VilleNeuve.T_HP_Carte_VilleNeuve"));
		PinceauVille.SetResourceObject(ImageVille);
		PinceauVille.DrawAs = ESlateBrushDrawType::Image;
		PinceauVille.SetUVRegion(Etat.VueVille);
	}
	Etat.ImageVille = ImageVille ? &PinceauVille : nullptr;
	if (!ImageVille || !Ecran.IsValid()) { Etat.bGrandeCarte = false; }
	if (Etat.bGrandeCarte && LecteurCarte.Get() != PC)
	{
		LecteurCarte = PC;
		bCurseurAvantCarte = PC->bShowMouseCursor;
		Ecran->SetVisibility(EVisibility::Visible);
		PC->SetIgnoreLookInput(true);
		PC->SetShowMouseCursor(true);
		PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	}
	else if (!Etat.bGrandeCarte && bAvant) { RangerCarte(); }
	if (bAvant != Etat.bGrandeCarte)
	{
		Etat.ToucheCarte = HotPointUI::Majuscules(HotPointTouches::Touche(TEXT("Carte")).GetDisplayName().ToString());
		UE_LOG(LogHotPoint, Display, TEXT("CARTE DE LA VILLE : %s (%d lieux)"), Etat.bGrandeCarte ? TEXT("ouverte") : TEXT("rangée"), HotPointGrandeCarte::Lieux().Num());
	}
}

void UHotPointInterfaceJeu::PreparerCarte()
{
	if (bCarteCherchee)
	{
		return;
	}
	bCarteCherchee = true;
	// La carte de la ville et son cadre sont faits par Tools/joueur/faire_interface_jeu.py depuis Data/VilleNeuve.
	FString Texte;
	if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/Interface/CarteVille.csv"))))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Interface de jeu : Data/Interface/CarteVille.csv absent, pas de mini-carte"));
		return;
	}
	TArray<FString> Lignes;
	Texte.ParseIntoArrayLines(Lignes);
	TArray<FString> Champs;
	if (Lignes.Num() < 2 || Lignes[1].ParseIntoArray(Champs, TEXT(","), false) < 4)
	{
		return;
	}
	OrigineCarteCm = FVector2D(FCString::Atod(*Champs[1]), FCString::Atod(*Champs[2]));
	CoteCarteCm = FCString::Atof(*Champs[3]);
	UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HotPoint/Interface/M_HP_MiniCarteJeu.M_HP_MiniCarteJeu"));
	if (!Matiere)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Interface de jeu : matière de la mini-carte absente (Tools/joueur/faire_interface_jeu.py), pas de mini-carte"));
		return;
	}
	MatiereCarte = UMaterialInstanceDynamic::Create(Matiere, this);
	PinceauCarte.SetResourceObject(MatiereCarte);
	PinceauCarte.ImageSize = FVector2D(190.0, 190.0);
	PinceauCarte.DrawAs = ESlateBrushDrawType::Image;
}

void UHotPointInterfaceJeu::LireQuartiers()
{
	if (bQuartiersLus)
	{
		return;
	}
	bQuartiersLus = true;
	// Data/VilleNeuve/Quartiers.csv : Name, type, titre, polygone (« x:y|x:y... » en mètres, x au nord, y à l'est)
	TArray<FString> Lignes;
	if (!FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Quartiers.csv"))))
	{
		return;
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> Champs;
		if (Lignes[I].ParseIntoArray(Champs, TEXT(","), false) < 4)
		{
			continue;
		}
		TArray<FString> Points;
		Champs[3].ParseIntoArray(Points, TEXT("|"), true);
		TArray<FVector2D> Poly;
		for (const FString& Pt : Points)
		{
			FString X, Y;
			if (Pt.Split(TEXT(":"), &X, &Y))
			{
				Poly.Add(FVector2D(FCString::Atod(*X), FCString::Atod(*Y)));
			}
		}
		if (Poly.Num() >= 3)
		{
			Quartiers.Emplace(Champs[2], MoveTemp(Poly));
		}
	}
}

void UHotPointInterfaceJeu::SuivreLesTirs(APlayerController* PC, APawn* Pion, float DeltaTime)
{
	// L'arme en main et sa ligne de règles (Data/Armes.csv, Data/Armes_Tir.csv) : la base dit où l'arme est tenue (prise de main)
	FName Ligne;
	Etat.Famille = 0;
	if (const auto* FPS = Cast<AHotPointJoueurFPS>(Pion))
	{
		Ligne = FPS->LigneFPS();
		Etat.Famille = Etat.bArmeEnMain ? (FPS->PoingFPS() ? 2 : 1) : 0;
	}
	else if (const UObject* Base = ComposantBase.Get())
	{
		const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(Base->GetClass()->FindPropertyByName(TEXT("WeaponInHandsActor_Ref")));
		const AActor* Arme = O ? Cast<AActor>(O->GetObjectPropertyValue(O->ContainerPtrToValuePtr<void>(Base))) : nullptr;
		const USceneComponent* Racine = Arme ? Arme->GetRootComponent() : nullptr;
		const FString Prise = Racine ? Racine->GetAttachSocketName().ToString() : FString();
		if (Etat.bArmeEnMain && Prise.Contains(TEXT("Pistol"))) { Ligne = TEXT("PISTOLET"); Etat.Famille = 2; }
		else if (Etat.bArmeEnMain && Prise.Contains(TEXT("Sniper"))) { Ligne = TEXT("FUSIL_PRECISION"); Etat.Famille = 1; }
		else if (Etat.bArmeEnMain && Prise.Contains(TEXT("Rifle"))) { Ligne = TEXT("FUSIL_ASSAUT"); Etat.Famille = 1; }
	}
	FHotPointLigneArmeTir Tir;
	const bool bRegles = !Ligne.IsNone() && HotPointArmesDonnees::TrouverTir(Ligne, Tir);

	// la visée : le champ de la caméra est plus serré que le réglage du joueur ; « dans le viseur » : la caméra est dans la tête
	const APlayerCameraManager* Camera = PC->PlayerCameraManager;
	const float Champ = Camera ? Camera->GetFOVAngle() : HotPointReglages::ChampDeVision();
	Etat.bVisee = Etat.bArmeEnMain && Champ < HotPointReglages::ChampDeVision() * 0.93f;
	const FVector Oeil = Camera ? Camera->GetCameraLocation() : Pion->GetActorLocation();
	Etat.bDansLeViseur = Etat.bVisee && FVector::Dist(Oeil, Pion->GetActorLocation() + FVector(0.f, 0.f, 60.f)) < 45.f;
	UHotPointChampDeVision* Visee = Camera ? Cast<UHotPointChampDeVision>(const_cast<APlayerCameraManager*>(Camera)->FindCameraModifierByClass(UHotPointChampDeVision::StaticClass())) : nullptr;
	Etat.bViseurMecanique = Visee && Visee->bViseurMecanique;

	// les tirs : le chargeur de l'arme en main a baissé depuis l'image d'avant
	int32 Tirs = 0;
	if (Etat.bArmeEnMain && Etat.CaseActive == IndiceAvant && ChargeurAvant > 0 && Etat.Chargeur >= 0 && Etat.Chargeur < ChargeurAvant)
	{
		Tirs = FMath::Min(ChargeurAvant - Etat.Chargeur, 3);
	}
	IndiceAvant = Etat.CaseActive;
	ChargeurAvant = Etat.bArmeEnMain ? Etat.Chargeur : -1;
	if (Ligne != LigneArme)
	{
		LigneArme = Ligne;
		DispersionTirs = 0.f;
	}
	if (bRegles)
	{
		for (int32 I = 0; I < Tirs; ++I)
		{
			// le recul : coup de caméra vers le haut avec sa dérive, puis retour (motif de l'arme, plus faible en visée) ; chez le tireur
			// seulement, pour la sensation : le serveur ne s'en sert pas
			// le joueur FPS donne son recul et le coup de l'arme lui-même, au départ de la balle (fiche 02 (m))
			UHotPointReculCamera* Recul = Cast<AHotPointJoueurFPS>(Pion) ? nullptr : UHotPointReculCamera::Pour(Pion);
			if (Recul)
			{
				Recul->Tirer(Ligne, Etat.bVisee, ++NumeroTir);
				UE_LOG(LogHotPoint, Verbose, TEXT("Interface de jeu : tir %d de %s (%s), recul %s"), NumeroTir, *Ligne.ToString(), Etat.bVisee ? TEXT("en visée") : TEXT("à la hanche"), *Recul->GetDernierCoup().ToCompactString());
			}
			// le coup visible sur l'arme tenue devant l'œil (visée, 1re personne) : elle recule et lève le nez, puis revient
			if (Visee && !Cast<AHotPointJoueurFPS>(Pion))
			{
				Visee->CoupDArme(Ligne.ToString().Contains(TEXT("PISTOLET")));
			}
			DispersionTirs = FMath::Min(DispersionTirs + Tir.dispersion_par_tir_deg, Tir.dispersion_max_deg);
		}
		if (Tirs > 0 && Camera && !UHotPointTirPack::De(Pion))
		{
			// la marque de touche : le tir porte s'il arrive sur un personnage ou un véhicule
			FHitResult Touche;
			FCollisionQueryParams Sauf(SCENE_QUERY_STAT(HotPointMarqueTouche), false, Pion);
			const FVector Vers = Camera->GetCameraRotation().Vector();
			if (GetWorld()->LineTraceSingleByChannel(Touche, Oeil, Oeil + Vers * 30000.f, ECC_Visibility, Sauf))
			{
				const AActor* Cible = Touche.GetActor();
				if (Cible && Cible != Pion && (Cible->IsA<APawn>() || Cible->GetClass()->GetName().Contains(TEXT("Voiture"))))
				{
					Etat.MarqueTouche = 1.f;
				}
			}
		}
		// la dispersion du moment : la base de l'arme (hanche ou visée), plus le déplacement, le saut et les tirs qui se suivent
		const ACharacter* Perso = Cast<ACharacter>(Pion);
		const UCharacterMovementComponent* Mvt = Perso ? Perso->GetCharacterMovement() : nullptr;
		const float Allure = FMath::Clamp(Pion->GetVelocity().Size2D() / 500.f, 0.f, 1.4f);
		const bool bEnLAir = Mvt && Mvt->IsFalling();
		const bool bAccroupi = Mvt && Mvt->IsCrouching();
		DispersionTirs = FMath::Max(0.f, DispersionTirs - Tir.dispersion_retour_deg_s * DeltaTime * (Tirs > 0 ? 0.f : 1.f));
		float Cible = (Etat.bVisee ? Tir.dispersion_visee_deg : Tir.dispersion_hanche_deg) + Tir.dispersion_mouvement_deg * Allure
			+ (bEnLAir ? Tir.dispersion_saut_deg : 0.f) + DispersionTirs;
		if (bAccroupi)
		{
			Cible *= 0.7f;
		}
		Etat.DispersionDeg = FMath::FInterpTo(Etat.DispersionDeg, Cible, DeltaTime, Cible > Etat.DispersionDeg ? 30.f : 12.f);
		// le modele d arme : le reticule montre SA dispersion du moment (celle du prochain tir), sans lissage
		float DuModele = 0.f;
		Etat.bReticuleDuModele = UHotPointPackJoueur::ReticuleDuModele(Pion, DuModele);
		Etat.ChampDeg = Champ;
		if (Etat.bReticuleDuModele)
		{
			Etat.DispersionDeg = DuModele;
		}
	}
	else
	{
		Etat.DispersionDeg = 0.f;
	}
	// le joueur du pack : la marque vient du serveur (une touche qu'il a jugée), blanche au corps, rouge à la tête
	if (const UHotPointTirPack* TirPack = UHotPointTirPack::De(Pion))
	{
		if (TirPack->GetNbMarques() != MarquesVues)
		{
			if (MarquesVues >= 0)
			{
				Etat.MarqueTouche = 1.f;
				Etat.bMarqueTete = TirPack->DerniereMarqueTete();
				Etat.bMarqueATerre = TirPack->DerniereMarqueATerre();
				// fiche 02 (m) : le son de la touche, au moment où le serveur la confirme (Call of Duty : « tu touches », sec et immédiat) ;
				// un autre, plus fort, pour la mise à terre. Une marque par message : une rafale fait un son par balle qui porte.
				const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
				const FString& Chemins = (Etat.bMarqueATerre && !R.son_touche_a_terre.IsEmpty()) ? R.son_touche_a_terre : R.son_touche;
				if (USoundBase* Son = LoadObject<USoundBase>(nullptr, *HotPointArmesDonnees::UnChemin(Chemins, TirPack->GetNbMarques())))
				{
					UGameplayStatics::PlaySound2D(this, Son, Etat.bMarqueATerre ? AHotPointJoueurFPS::SensationTir(TEXT("son_a_terre_volume"), 0.95f)
						: AHotPointJoueurFPS::SensationTir(TEXT("son_touche_volume"), 0.7f), Etat.bMarqueTete ? 1.15f : 1.f);
				}
			}
			MarquesVues = TirPack->GetNbMarques();
		}
		// fiche 02 (m) : les balles reçues : un arc rouge autour du centre, tourné vers le tireur, qui suit le regard tant qu'il dure
		if (TirPack->GetNbCoupsRecus() != CoupsRecusVus)
		{
			if (CoupsRecusVus >= 0)
			{
				if (Indicateurs.Num() >= 4) { Indicateurs.RemoveAt(0); }
				Indicateurs.Add({ TirPack->GetOrigineDernierCoup(), AHotPointJoueurFPS::SensationTir(TEXT("indicateur_duree_s"), 1.6f) });
			}
			CoupsRecusVus = TirPack->GetNbCoupsRecus();
		}
	}
	else
	{
		Etat.bMarqueTete = false;
		Etat.bMarqueATerre = false;
	}
	Etat.CoupsRecus.Reset();
	{
		const float Duree = FMath::Max(AHotPointJoueurFPS::SensationTir(TEXT("indicateur_duree_s"), 1.6f), 0.1f);
		const FRotator Regard = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation() : PC->GetControlRotation();
		for (int32 I = Indicateurs.Num() - 1; I >= 0; --I)
		{
			Indicateurs[I].Value -= DeltaTime;
			if (Indicateurs[I].Value <= 0.f) { Indicateurs.RemoveAt(I); continue; }
			const FVector Vers = Indicateurs[I].Key - Pion->GetActorLocation();
			const float Angle = FMath::DegreesToRadians(FRotator::NormalizeAxis(Vers.Rotation().Yaw - Regard.Yaw));
			Etat.CoupsRecus.Add(FVector2f(Angle, FMath::Clamp(Indicateurs[I].Value / Duree * 1.5f, 0.f, 1.f)));
		}
	}
	const float DureeMarque = Etat.bMarqueATerre ? FMath::Max(AHotPointJoueurFPS::SensationTir(TEXT("marque_a_terre_duree_s"), 0.5f), 0.05f)
		: FMath::Max(HotPointArmesDonnees::Reglages().marqueur_duree_s, 0.05f);
	Etat.MarqueTouche = FMath::Max(0.f, Etat.MarqueTouche - DeltaTime / DureeMarque);
}
