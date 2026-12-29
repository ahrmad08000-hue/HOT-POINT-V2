#include "UI/HotPointLanceur.h"
#include "UI/HotPointOptionsTC4.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "HotPointChargement.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Ambiance/HotPointBandeSon.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "UI/HotPointMenusPack.h"
#include "Widgets/SLeafWidget.h"

// ============================================================================================================
// La marche (sans écran)
// ============================================================================================================

void FHotPointLanceurEtat::Passer(EHotPointEtapeLanceur Suivante)
{
	Etape = Suivante;
	DansEtapeS = 0.f;
}

void FHotPointLanceurEtat::Avancer(float Dt)
{
	DansEtapeS += FMath::Max(0.f, Dt);
	if (Etape == EHotPointEtapeLanceur::LogoMoteur && DansEtapeS >= DureeLogoS)
	{
		Passer(EHotPointEtapeLanceur::LogoJeu);
	}
	else if (Etape == EHotPointEtapeLanceur::LogoJeu && DansEtapeS >= DureeLogoS)
	{
		Passer(EHotPointEtapeLanceur::Titre);
	}
}

bool FHotPointLanceurEtat::Touche()
{
	switch (Etape)
	{
	case EHotPointEtapeLanceur::LogoMoteur:
		if (bLogosPassables)
		{
			Passer(EHotPointEtapeLanceur::LogoJeu);
		}
		return true;
	case EHotPointEtapeLanceur::LogoJeu:
		if (bLogosPassables)
		{
			Passer(EHotPointEtapeLanceur::Titre);
		}
		return true;
	case EHotPointEtapeLanceur::Titre:
		Selection = 0;
		Passer(EHotPointEtapeLanceur::Menu);
		return true;
	default:
		return false;
	}
}

void FHotPointLanceurEtat::RetourTitre()
{
	if (Etape == EHotPointEtapeLanceur::Menu) Passer(EHotPointEtapeLanceur::Titre);
}

void FHotPointLanceurEtat::Deplacer(int32 Sens)
{
	if (Etape == EHotPointEtapeLanceur::Menu)
	{
		Selection = (Selection + (Sens >= 0 ? 1 : -1) + NombreChoix) % NombreChoix;
	}
}

EHotPointChoixLanceur FHotPointLanceurEtat::Valider()
{
	const EHotPointChoixLanceur Choix = static_cast<EHotPointChoixLanceur>(FMath::Clamp(Selection, 0, NombreChoix - 1));
	if (Etape == EHotPointEtapeLanceur::Menu && Choix == EHotPointChoixLanceur::Jouer)
	{
		Passer(EHotPointEtapeLanceur::Fini);
	}
	return Choix;
}

// ============================================================================================================
// L'écran (Slate, dessiné par notre code comme l'interface à pied)
// ============================================================================================================

namespace HotPointLanceurEcran
{
	// Même accent que dans le QG.
	const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(92, 238, 216));
	const FLinearColor Blanc = FLinearColor::White;
	const FLinearColor Doux(1.f, 1.f, 1.f, 0.72f);
	const TCHAR* const Choix[] = { TEXT("JOUER"), TEXT("RÉGLAGES"), TEXT("QUITTER") };
	/** UI1 : ce que fait chaque choix, en quelques mots */
	const TCHAR* const Suite[] = { TEXT("Entrer au QG, préparer le coup"), TEXT("Image, son, touches"), TEXT("Revenir au bureau") };

	FSlateFontInfo Police(float HauteurPx, const FName Graisse)
	{
		return FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(6, FMath::RoundToInt(HauteurPx * 0.75f)));
	}

	class SEcranTitre : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEcranTitre) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, UHotPointLanceur* InLanceur)
		{
			Lanceur = InLanceur;
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Evenement) override
		{
			UHotPointLanceur* L = Lanceur.Get();
			if (!L)
			{
				return FReply::Unhandled();
			}
			const FKey Touche = Evenement.GetKey();
			L->IndiquerManette(Touche.IsGamepadKey());
			// Maintenir Entrée, Échap ou B ne doit jamais traverser deux écrans.
			if (Evenement.IsRepeat() && (L->GetEtat().Etape != EHotPointEtapeLanceur::Menu ||
				Touche == EKeys::Escape || Touche == EKeys::Gamepad_FaceButton_Right ||
				Touche == EKeys::Enter || Touche == EKeys::SpaceBar || Touche == EKeys::Gamepad_FaceButton_Bottom))
			{
				return FReply::Handled();
			}
			if (L->GetEtat().Etape == EHotPointEtapeLanceur::Menu)
			{
				if (Touche == EKeys::Up || Touche == EKeys::Z || Touche == EKeys::W || Touche == EKeys::Gamepad_DPad_Up || Touche == EKeys::Gamepad_LeftStick_Up)
				{
					L->SurDeplacer(-1);
				}
				else if (Touche == EKeys::Down || Touche == EKeys::S || Touche == EKeys::Gamepad_DPad_Down || Touche == EKeys::Gamepad_LeftStick_Down)
				{
					L->SurDeplacer(1);
				}
				else if (Touche == EKeys::Escape || Touche == EKeys::Gamepad_FaceButton_Right)
				{
					L->SurRetour();
				}
				else if (Touche == EKeys::Enter || Touche == EKeys::SpaceBar || Touche == EKeys::Gamepad_FaceButton_Bottom)
				{
					L->SurValider();
				}
				return FReply::Handled();
			}
			L->SurTouche();
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& Evenement) override
		{
			UHotPointLanceur* L = Lanceur.Get();
			if (!L)
			{
				return FReply::Unhandled();
			}
			if (Evenement.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Handled();
			L->IndiquerManette(false);
			if (L->GetEtat().Etape == EHotPointEtapeLanceur::Menu)
			{
				const int32 Sous = ChoixSous(Geo, Evenement.GetScreenSpacePosition());
				if (Sous >= 0)
				{
					L->SurSurvol(Sous);
					L->SurValider();
				}
				return FReply::Handled();
			}
			L->SurTouche();
			return FReply::Handled();
		}

		virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& Evenement) override
		{
			UHotPointLanceur* L = Lanceur.Get();
			if (Evenement.GetCursorDelta().IsNearlyZero()) return FReply::Unhandled();
			const int32 Sous = L && L->GetEtat().Etape == EHotPointEtapeLanceur::Menu ? ChoixSous(Geo, Evenement.GetScreenSpacePosition()) : -1;
			if (Sous >= 0)
			{
				L->IndiquerManette(false);
				L->SurSurvol(Sous);
			}
			return FReply::Unhandled();
		}

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Sortie, int32 Couche,
			const FWidgetStyle&, bool) const override
		{
			const UHotPointLanceur* L = Lanceur.Get();
			if (!L)
			{
				return Couche;
			}
			const FHotPointLanceurEtat& E = L->GetEtat();
			const FVector2f T = FVector2f(Geo.GetLocalSize());
			const float S = FMath::Min(T.Y / 1080.f,T.X / 1250.f);
			// l'horloge du processus : le travelling continue celui de l'écran de chargement (07.24) sans saut
			const bool bSobre = HotPointOptionsTC4::ModeConfort();
			const float Temps = bSobre ? 0.f : static_cast<float>(FMath::Fmod(FPlatformTime::Seconds() - GStartTime, 3600.0));
			const float Ouverture = bSobre ? 1.f : 1.f - FMath::Pow(1.f-FMath::Clamp(E.DansEtapeS/.36f,0.f,1.f),3.f);

			Boite(Sortie, Geo, Couche, 0.f, 0.f, T.X, T.Y, FLinearColor::Black);
			if (E.Etape == EHotPointEtapeLanceur::LogoMoteur || E.Etape == EHotPointEtapeLanceur::LogoJeu)
			{
				// fondu d'entrée et de sortie de 0,4 s
				const float A = FMath::Clamp(FMath::Min(E.DansEtapeS / 0.4f, (FHotPointLanceurEtat::DureeLogoS - E.DansEtapeS) / 0.4f), 0.f, 1.f);
				if (E.Etape == EHotPointEtapeLanceur::LogoMoteur)
				{
					Texte(Sortie, Geo, Couche + 1, TEXT("FAIT AVEC"), 22.f * S, TEXT("Regular"), Doux * FLinearColor(1, 1, 1, A), T.X * 0.5f, T.Y * 0.5f - 34.f * S, true);
					Texte(Sortie, Geo, Couche + 1, TEXT("UNREAL ENGINE"), 54.f * S, TEXT("Bold"), Blanc * FLinearColor(1, 1, 1, A), T.X * 0.5f, T.Y * 0.5f - 6.f * S, true);
				}
				else
				{
					Logo(Sortie, Geo, Couche + 1, T, S, T.Y * 0.5f - 60.f * S, A);
				}
				return Couche + 2;
			}

			// le fond : l'image de la ville en travelling lent (zoom et glissement doux), ou le crépuscule dessiné
			if (UTexture2D* Image = L->GetImageTitre())
			{
				const FVector2f TailleImage(Image->GetSizeX(), Image->GetSizeY());
				const float Couvre = FMath::Max(T.X / TailleImage.X, T.Y / TailleImage.Y);
				const float Zoom = bSobre ? 1.f : 1.08f + 0.04f * FMath::Sin(Temps * UE_TWO_PI / 46.f);
				const FVector2f Taille = TailleImage * Couvre * Zoom;
				const FVector2f Marge = Taille - T;
				const float Gx = 0.5f + 0.4f * FMath::Sin(Temps * UE_TWO_PI / 70.f);
				const float Gy = 0.5f + 0.3f * FMath::Cos(Temps * UE_TWO_PI / 90.f);
				const FSlateImageBrush Pinceau(Image, TailleImage);
				FSlateDrawElement::MakeBox(Sortie, Couche + 1, Geo.ToPaintGeometry(Taille, FSlateLayoutTransform(FVector2f(-Marge.X * Gx, -Marge.Y * Gy))), &Pinceau);
			}
			else
			{
				TArray<FSlateGradientStop> Ciel;
				Ciel.Add(FSlateGradientStop(FVector2f(0.f, 0.f), FLinearColor::FromSRGBColor(FColor(24, 26, 52))));
				Ciel.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.42f), FLinearColor::FromSRGBColor(FColor(104, 56, 92))));
				Ciel.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.62f), FLinearColor::FromSRGBColor(FColor(226, 136, 64))));
				Ciel.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.66f), FLinearColor::FromSRGBColor(FColor(40, 28, 36))));
				Ciel.Add(FSlateGradientStop(FVector2f(0.f, T.Y), FLinearColor::FromSRGBColor(FColor(14, 12, 16))));
				FSlateDrawElement::MakeGradient(Sortie, Couche + 1, Geo.ToPaintGeometry(), Ciel, Orient_Horizontal);
			}
			// la lisibilité : le haut et le bas assombris (panneaux noirs translucides, jamais un noir plat)
			TArray<FSlateGradientStop> Voile;
			Voile.Add(FSlateGradientStop(FVector2f(0.f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.45f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.34f), FLinearColor(0.005f, 0.007f, 0.016f, 0.38f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.55f), FLinearColor(0.f, 0.f, 0.f, 0.f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y), FLinearColor(0.f, 0.f, 0.f, 0.78f)));
			FSlateDrawElement::MakeGradient(Sortie, Couche + 2, Geo.ToPaintGeometry(), Voile, Orient_Horizontal);

			// Le titre reste raccord avec le chargement. Ouvrir le menu libère le virage entre les voitures.
			if (E.Etape == EHotPointEtapeLanceur::Menu)
			{
				const float X = T.X * 0.065f;
				const float Y = T.Y * 0.115f;
				const float Largeur = FMath::Min(1150.f * S, T.X);
				TArray<FSlateGradientStop> Ombre;
				Ombre.Emplace(FVector2f(0.f, 0.f), FLinearColor(0.003f, 0.009f, 0.021f, 0.96f));
				Ombre.Emplace(FVector2f(Largeur * 0.44f, 0.f), FLinearColor(0.004f, 0.012f, 0.029f, 0.72f));
				Ombre.Emplace(FVector2f(Largeur, 0.f), FLinearColor(0.004f, 0.012f, 0.029f, 0.f));
				FSlateDrawElement::MakeGradient(Sortie, Couche + 3, Geo.ToPaintGeometry(), Ombre, Orient_Vertical);
				const float Recul = 28.f * (1.f-Ouverture) * S;
				for (int32 I=0; I<3; ++I)
					Boite(Sortie,Geo,Couche+4,X+I*10.f*S,Y+(2-I)*4.f*S,6.f*S,(22.f-(2-I)*4.f)*S,I==2 ? Accent : Blanc);
				Texte(Sortie,Geo,Couche+4,TEXT("VILLE-NEUVE     /     CÔTE MÉDITERRANÉENNE"),19.f*S,TEXT("Bold"),Accent,X+42.f*S,Y-S,false);
				Texte(Sortie,Geo,Couche+4,TEXT("POINT CHAUD"),110.f*S,TEXT("BoldCondensedItalic"),Blanc,X-Recul,Y+22.f*S,false);
				Boite(Sortie,Geo,Couche+4,X,Y+166.f*S,496.f*S,1.5f*S,Doux.CopyWithNewOpacity(.36f));
				Boite(Sortie,Geo,Couche+4,X,Y+164.f*S,96.f*S*Ouverture,5.f*S,Accent);
			}
			else
			{
				Logo(Sortie, Geo, Couche + 3, T, S, T.Y * 0.30f, 1.f);
			}
			if (E.Etape == EHotPointEtapeLanceur::Titre)
			{
				const float Pulse = bSobre ? 1.f : 0.72f + 0.28f * (0.5f + 0.5f * FMath::Sin(Temps * 3.2f));
				Boite(Sortie, Geo, Couche + 3, T.X * 0.5f - 245.f * S, T.Y * 0.78f - 14.f * S, 490.f * S, 66.f * S, FLinearColor(0.005f, 0.009f, 0.018f, 0.85f), 5.f * S);
				Texte(Sortie, Geo, Couche + 4, TEXT("APPUYEZ SUR UNE TOUCHE"), 28.f * S, TEXT("Bold"), FLinearColor(1.f, 1.f, 1.f, Pulse), T.X * 0.5f, T.Y * 0.78f, true);
			}
			else if (E.Etape == EHotPointEtapeLanceur::Menu)
			{
				if (!bSobre) Poussieres(Sortie, Geo, Couche + 3, T, S);
				const float Dt = FMath::Clamp(Temps - TempsAvant, 0.f, 0.1f);
				TempsAvant = Temps;
				for (int32 I = 0; I < FHotPointLanceurEtat::NombreChoix; ++I)
				{
					const FBox2f Repos = CaseChoix(T, S, I);
					const bool bTenu = I == E.Selection;
					// Cadre fixe et curseur mobile, même zone pour la souris et le rendu.
					Avance[I] = bSobre ? (bTenu ? 1.f : 0.f) : FMath::Lerp(Avance[I], bTenu ? 1.f : 0.f, 1.f-FMath::Exp(-Dt*21.f));
					const FBox2f& Case = Repos;
					const float A = Avance[I];
					const float Y0 = Case.Min.Y;
					const float X0 = Case.Min.X;
					const float H = Case.GetSize().Y;
					const float Lg = Case.GetSize().X;
					const FLinearColor Lettre = bTenu ? Accent : Blanc;
					const FLinearColor FondEntree = FMath::Lerp(FLinearColor(.002f,.008f,.016f,.47f), FLinearColor(.006f,.065f,.083f,.90f), A);
					Boite(Sortie,Geo,Couche+4,X0,Y0,Lg,H,FondEntree,6.f*S);
					Boite(Sortie,Geo,Couche+4,X0,Y0+S*9.f,(2.f+4.f*A)*S,H-18.f*S,Lettre.CopyWithNewOpacity(bTenu?1.f:.25f),3.f*S);
					Texte(Sortie,Geo,Couche+5,FString::Printf(TEXT("0%d"),I+1),20.f*S,TEXT("Bold"),Lettre,X0+26.f*S,Y0+31.f*S,false);
					const float XTexte = X0+(76.f+9.f*A)*S;
					Texte(Sortie,Geo,Couche+5,Choix[I],35.f*S,TEXT("BoldCondensed"),Lettre,XTexte,Y0+(22.f-14.f*A)*S,false);
					if (A > .01f)
						Texte(Sortie,Geo,Couche+5,Suite[I],20.f*S,TEXT("Regular"),Blanc.CopyWithNewOpacity(A),XTexte,Y0+50.f*S,false);
					if (bTenu)
					{
						const float X = Case.Max.X - (36.f + 3.f * FMath::Cos(Temps * 4.f)) * S;
						const float Y = Case.GetCenter().Y;
						TArray<FVector2f> Fleche = { {X - 9.f * S, Y - 10.f * S}, {X + S, Y}, {X - 9.f * S, Y + 10.f * S} };
						FSlateDrawElement::MakeLines(Sortie, Couche + 5, Geo.ToPaintGeometry(), Fleche, ESlateDrawEffect::None, Lettre, true, 3.f * S);
					}
				}
				const TCHAR* Aide = L->UtiliseManette() ? TEXT("CROIX   CHOISIR       A   VALIDER       B   RETOUR") : TEXT("↑ ↓   CHOISIR       ENTRÉE   VALIDER       ÉCHAP   RETOUR");
				Texte(Sortie, Geo, Couche + 5, Aide, 21.f * S, TEXT("Bold"), Doux, T.X * 0.065f, T.Y - 80.f * S, false);
			}
			return Couche + 6;
		}

	private:
		/** Des poussières dans la lumière du soir : lentes et rares */
		static void Poussieres(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FVector2f& T, float S)
		{
			const double Heure = FPlatformTime::Seconds();
			for (int32 I = 0; I < 30; ++I)
			{
				const float A = FMath::Frac(I * 0.6180339f), B = FMath::Frac(I * 0.7548776f), E = FMath::Frac(I * 0.5698402f);
				const float Vie = FMath::Frac(static_cast<float>(FMath::Fmod(Heure * (0.018 + 0.022 * B), 1.0)) + E);
				const float R = (0.8f + 1.8f * E) * S;
				Boite(Sortie, Geo, Couche, (A + 0.03f * FMath::Sin(Vie * 9.f + I)) * T.X, (1.02f - Vie * 0.95f) * T.Y, 2.f * R, 2.f * R, FLinearColor(1.f, 0.66f, 0.30f, (0.10f + 0.26f * B) * FMath::Sin(Vie * UE_PI)), R);
			}
		}

		mutable float Avance[FHotPointLanceurEtat::NombreChoix] = {};
		mutable float TempsAvant = 0.f;

		static FBox2f CaseChoix(const FVector2f& T, float S, int32 I)
		{
			const float X = T.X * 0.065f, L = FMath::Min(496.f * S, T.X * 0.76f), H = 86.f * S;
			const float Y = T.Y * 0.325f + I * (H + 10.f * S);
			return FBox2f(FVector2f(X, Y), FVector2f(X + L, Y + H));
		}

		int32 ChoixSous(const FGeometry& Geo, const FVector2D& Ecran) const
		{
			const FVector2f Ici = FVector2f(Geo.AbsoluteToLocal(Ecran));
			const FVector2f T = FVector2f(Geo.GetLocalSize());
			const float S = FMath::Min(T.Y / 1080.f,T.X / 1250.f);
			for (int32 I = 0; I < FHotPointLanceurEtat::NombreChoix; ++I)
			{
				if (CaseChoix(T, S, I).IsInside(Ici))
				{
					return I;
				}
			}
			return -1;
		}

		static void Boite(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, float X, float Y, float L, float H, const FLinearColor& C, float Rayon = 0.f)
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, Rayon);
			FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(FVector2f(X, Y))), &Pinceau, ESlateDrawEffect::None, C);
		}

		/** Un texte ; centré sur X si bCentre ; rend sa largeur */
		static float Texte(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FString& T, float HauteurPx, const FName Graisse,
			const FLinearColor& C, float X, float Y, bool bCentre)
		{
			const FSlateFontInfo P = Police(HauteurPx, Graisse);
			const FVector2f M = FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, P));
			const float X0 = bCentre ? X - M.X * 0.5f : X;
			FSlateDrawElement::MakeText(Sortie, Couche, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2f(X0, Y))), T, P, ESlateDrawEffect::None, C);
			return M.X;
		}

		/** « POINT CHAUD » blanc, gras, en italique, souligné */
		static void Logo(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FVector2f& T, float S, float Y, float A)
		{
			Texte(Sortie, Geo, Couche, TEXT("POINT CHAUD"), 132.f * S, TEXT("BoldItalic"), FLinearColor(0.f, 0.f, 0.f, 0.65f * A), T.X * 0.5f + 2.f * S, Y + 5.f * S, true);
			const float Largeur = Texte(Sortie, Geo, Couche, TEXT("POINT CHAUD"), 132.f * S, TEXT("BoldItalic"), FLinearColor(1.f, 1.f, 1.f, A), T.X * 0.5f, Y, true);
			Boite(Sortie, Geo, Couche, T.X * 0.5f - Largeur * 0.36f, Y + 150.f * S, Largeur * 0.72f, 7.f * S, Accent * FLinearColor(1.f, 1.f, 1.f, A));
		}

		TWeakObjectPtr<UHotPointLanceur> Lanceur;
	};
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

namespace
{
	const TCHAR* const SectionLanceur = TEXT("HotPoint.Lanceur");

	bool DejaLance()
	{
		bool b = false;
		GConfig->GetBool(SectionLanceur, TEXT("DejaLance"), b, GGameUserSettingsIni);
		return b;
	}

	UHotPointLanceur* LanceurDe(const TArray<FString>&, UWorld* Monde)
	{
		return UHotPointLanceur::De(Monde);
	}

	FAutoConsoleCommandWithWorldAndArgs CmdOuvrir(TEXT("HotPoint.Lanceur.Ouvrir"),
		TEXT("Montre l'écran du lanceur (contrôles) : 1 = depuis les logos, 0 (défaut) = l'écran titre"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (UHotPointLanceur* L = LanceurDe(Args, Monde))
			{
				L->Ouvrir(Args.Num() > 0 && Args[0] == TEXT("1"));
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs CmdTouche(TEXT("HotPoint.Lanceur.Touche"),
		TEXT("Lanceur : une touche (haut, bas, entree, ou rien = n'importe quelle touche)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointLanceur* L = LanceurDe(Args, Monde);
			if (!L)
			{
				return;
			}
			const FString Mot = Args.Num() > 0 ? Args[0].ToLower() : FString();
			if (Mot == TEXT("haut"))
			{
				L->SurDeplacer(-1);
			}
			else if (Mot == TEXT("bas"))
			{
				L->SurDeplacer(1);
			}
			else if (Mot == TEXT("entree"))
			{
				L->SurValider();
			}
			else
			{
				L->SurTouche();
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs CmdEtat(TEXT("HotPoint.Lanceur.Etat"), TEXT("Écrit l'état du lanceur au journal"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (const UHotPointLanceur* L = LanceurDe(Args, Monde))
			{
				const FHotPointLanceurEtat& E = L->GetEtat();
				UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : etape %d depuis %.2f s, choix %d, image %s, titre montre a %.1f s du debut du processus"),
					static_cast<int32>(E.Etape), E.DansEtapeS, E.Selection, L->GetImageTitre() ? TEXT("chargee") : TEXT("absente (fond dessine)"), L->GetTitreMontreS());
			}
		}));
}

UHotPointLanceur* UHotPointLanceur::De(const UWorld* Monde)
{
	const APlayerController* Pc = Monde ? Monde->GetFirstPlayerController() : nullptr;
	const ULocalPlayer* Joueur = Pc ? Pc->GetLocalPlayer() : nullptr;
	return Joueur ? Joueur->GetSubsystem<UHotPointLanceur>() : nullptr;
}

void UHotPointLanceur::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// seulement dans le vrai lanceur (Tools\Jouer.bat : -Titre), jamais dans un essai automatique ni sur un serveur
	bVoulu = FParse::Param(FCommandLine::Get(), TEXT("Titre")) && !GIsAutomationTesting && !IsRunningDedicatedServer();
	if (bVoulu)
	{
		Etat = FHotPointLanceurEtat();
		Etat.bLogosPassables = DejaLance();
		// 07.24 : les logos et l'image du titre ont déjà été montrés pendant le chargement : on reprend au titre
		if (HotPointChargement::LogosMontres())
		{
			Etat.Etape = EHotPointEtapeLanceur::Titre;
			TitreMontreS = HotPointChargement::TitreMontreS();
			UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : ecran titre montre a %.1f s du debut du processus (pendant le chargement)"), TitreMontreS);
			GConfig->SetBool(SectionLanceur, TEXT("DejaLance"), true, GGameUserSettingsIni);
		}
	}
	Tictac = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHotPointLanceur::Tic));
}

void UHotPointLanceur::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tictac);
	Retirer();
	Super::Deinitialize();
}

void UHotPointLanceur::Ouvrir(bool bLogos)
{
	Retirer();
	Etat = FHotPointLanceurEtat();
	Etat.bLogosPassables = true;
	if (!bLogos)
	{
		Etat.Etape = EHotPointEtapeLanceur::Titre;
	}
	bVoulu = true;
	bReglagesOuverts = false;
}

bool UHotPointLanceur::Tic(float Dt)
{
	if (!bVoulu)
	{
		return true;
	}
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UWorld* Monde = Joueur ? Joueur->GetWorld() : nullptr;
	if (!Monde || !Joueur->GetPlayerController(Monde))
	{
		return true;
	}
	if (bReglagesOuverts)
	{
		// les réglages du pack sont ouverts à la place : l'écran revient quand le menu du pack se ferme (ÉCHAP ou Retour, puis
		// Reprendre) ; 0,5 s de grâce, le temps que le pack se dise ouvert
		ReglagesDepuisS += FMath::Min(Dt, 0.1f);
		if (ReglagesDepuisS > 0.5f && !UHotPointMenusPack::EstOuvert(Monde))
		{
			bReglagesOuverts = false;
			Poser();
		}
		return true;
	}
	const EHotPointEtapeLanceur Avant = Etat.Etape;
	// une image longue (chargement, compilation) ne compte pas pour les logos : 2 s vues, pas 2 s écoulées
	Etat.Avancer(FMath::Min(Dt, 0.05f));
	Poser();
	PrendreLaMain();
	if (Avant != EHotPointEtapeLanceur::Titre && Etat.Etape == EHotPointEtapeLanceur::Titre && TitreMontreS < 0.0)
	{
		TitreMontreS = FPlatformTime::Seconds() - GStartTime;
		UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : ecran titre montre a %.1f s du debut du processus"), TitreMontreS);
		GConfig->SetBool(SectionLanceur, TEXT("DejaLance"), true, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	return true;
}

void UHotPointLanceur::Poser()
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UGameViewportClient* Vue = Joueur ? Joueur->ViewportClient.Get() : nullptr;
	if (Ecran.IsValid() || !Vue || !FSlateApplication::IsInitialized() || Etat.Etape == EHotPointEtapeLanceur::Fini)
	{
		return;
	}
	if (!ImageTitre)
	{
		const FString Chemin = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Images/TITRE.png"));
		if (FPaths::FileExists(Chemin))
		{
			ImageTitre = FImageUtils::ImportFileAsTexture2D(Chemin);
		}
		UE_LOG(LogHotPoint, Display, TEXT("LANCEUR : image du titre %s (%s)"), ImageTitre ? TEXT("chargee") : TEXT("absente : fond dessine"), *Chemin);
	}
	Ecran = SNew(HotPointLanceurEcran::SEcranTitre, this);
	// au-dessus de l'interface à pied (5) et du menu du pack
	Vue->AddViewportWidgetContent(Ecran.ToSharedRef(), 100);
	PrendreLaMain();
}

void UHotPointLanceur::PrendreLaMain()
{
	// le mode de jeu du pack remet les touches au jeu en commençant : tant que l'écran est là, il garde le clavier et la souris
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (!Ecran.IsValid() || !Joueur || Ecran->HasKeyboardFocus())
	{
		return;
	}
	if (APlayerController* Pc = Joueur->GetPlayerController(Joueur->GetWorld()))
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Ecran);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Pc->SetInputMode(Mode);
		Pc->SetShowMouseCursor(true);
	}
	FSlateApplication::Get().SetAllUserFocus(Ecran, EFocusCause::SetDirectly);
}

void UHotPointLanceur::Retirer()
{
	if (!Ecran.IsValid())
	{
		return;
	}
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (UGameViewportClient* Vue = Joueur ? Joueur->ViewportClient.Get() : nullptr)
	{
		Vue->RemoveViewportWidgetContent(Ecran.ToSharedRef());
	}
	Ecran.Reset();
}

static void SonLanceur(ULocalPlayer* Local, EHotPointSon Son)
{
	if (auto* Bande = Local->GetSubsystem<UHotPointBandeSon>()) Bande->Interface(Son);
}

void UHotPointLanceur::SurRetour()
{
	if (Etat.Etape != EHotPointEtapeLanceur::Menu) return;
	Etat.RetourTitre();
	SonLanceur(GetLocalPlayer(), EHotPointSon::Retour);
}

void UHotPointLanceur::SurTouche()
{
	const bool bTitre = Etat.Etape == EHotPointEtapeLanceur::Titre;
	Etat.Touche();
	if (bTitre) SonLanceur(GetLocalPlayer(), EHotPointSon::Valider);
}

void UHotPointLanceur::SurDeplacer(int32 Sens)
{
	const int32 Avant = Etat.Selection;
	Etat.Deplacer(Sens);
	if (Etat.Selection != Avant) SonLanceur(GetLocalPlayer(), EHotPointSon::Survol);
}

void UHotPointLanceur::SurSurvol(int32 Choix)
{
	if (Etat.Etape == EHotPointEtapeLanceur::Menu)
	{
		bManette = false;
		const int32 Avant = Etat.Selection;
		Etat.Selection = FMath::Clamp(Choix, 0, FHotPointLanceurEtat::NombreChoix - 1);
		if (Etat.Selection != Avant) SonLanceur(GetLocalPlayer(), EHotPointSon::Survol);
	}
}

void UHotPointLanceur::SurValider()
{
	if (Etat.Etape != EHotPointEtapeLanceur::Menu)
	{
		return;
	}
	SonLanceur(GetLocalPlayer(), EHotPointSon::Valider);
	Appliquer(Etat.Valider());
}

void UHotPointLanceur::Appliquer(EHotPointChoixLanceur Choix)
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UWorld* Monde = Joueur ? Joueur->GetWorld() : nullptr;
	APlayerController* Pc = Monde ? Joueur->GetPlayerController(Monde) : nullptr;
	switch (Choix)
	{
	case EHotPointChoixLanceur::Jouer:
		UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : JOUER"));
		Retirer();
		bVoulu = false;
		if (Pc)
		{
			Pc->SetInputMode(FInputModeGameOnly());
			Pc->SetShowMouseCursor(false);
		}
		break;
	case EHotPointChoixLanceur::Reglages:
		UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : REGLAGES"));
		// le menu du pack, comme ÉCHAP en jeu (Reprendre, Réglages, Quitter) : sa page Réglages demandée directement ne s'affichait
		// pas (essai du 07/12 : le pack remet son menu de pause) ; « Reprendre » ramène au titre
		if (Monde && UHotPointMenusPack::Ouvrir(Monde))
		{
			Retirer();
			bReglagesOuverts = true;
			ReglagesDepuisS = 0.f;
		}
		break;
	case EHotPointChoixLanceur::Quitter:
		UE_LOG(LogHotPoint, Warning, TEXT("LANCEUR : QUITTER"));
		UHotPointMenusPack::QuitterLeJeu(Monde);
		break;
	}
}
