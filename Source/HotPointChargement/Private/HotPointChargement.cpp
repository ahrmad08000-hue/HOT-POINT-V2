#include "HotPointChargement.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PreLoadScreenBase.h"
#include "PreLoadScreenManager.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace HotPointChargement
{
	static bool GLogosMontres = false;
	static double GTitreMontreS = -1.0;

	bool LogosMontres() { return GLogosMontres; }
	double TitreMontreS() { return GTitreMontreS; }

	FString CheminImageTitre()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Images/TITRE.png")));
	}
}

namespace
{
	const FLinearColor Or = FLinearColor::FromSRGBColor(FColor(232, 181, 58));
	constexpr double DureeLogoS = 2.0;

	/** Le dessin de l'écran de chargement : logos, puis l'image du titre en travelling, « POINT CHAUD » et « CHARGEMENT » */
	class SEcranChargement : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEcranChargement) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&)
		{
			const FString Chemin = HotPointChargement::CheminImageTitre();
			TArray<uint8> Octets;
			if (FFileHelper::LoadFileToArray(Octets, *Chemin))
			{
				IImageWrapperModule& Module = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
				const TSharedPtr<IImageWrapper> Lecteur = Module.CreateImageWrapper(EImageFormat::PNG);
				if (Lecteur.IsValid() && Lecteur->SetCompressed(Octets.GetData(), Octets.Num()))
				{
					TailleImage = FVector2f(Lecteur->GetWidth(), Lecteur->GetHeight());
					Image = MakeShared<FSlateDynamicImageBrush>(FName(*Chemin), FVector2D(TailleImage));
				}
			}
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Sortie, int32 Couche,
			const FWidgetStyle&, bool) const override
		{
			const double Ici = FPlatformTime::Seconds();
			if (Debut < 0.0)
			{
				Debut = Ici;
			}
			const double Depuis = Ici - Debut;
			const FVector2f T = FVector2f(Geo.GetLocalSize());
			const float S = T.Y / 1080.f;
			Boite(Sortie, Geo, Couche, 0.f, 0.f, T.X, T.Y, FLinearColor::Black);
			if (Depuis < 2.0 * DureeLogoS)
			{
				const bool bMoteur = Depuis < DureeLogoS;
				const float Dans = static_cast<float>(bMoteur ? Depuis : Depuis - DureeLogoS);
				const float A = FMath::Clamp(FMath::Min(Dans / 0.4f, (static_cast<float>(DureeLogoS) - Dans) / 0.4f), 0.f, 1.f);
				if (bMoteur)
				{
					Texte(Sortie, Geo, Couche + 1, TEXT("FAIT AVEC"), 22.f * S, TEXT("Regular"), FLinearColor(1.f, 1.f, 1.f, 0.72f * A), T.X * 0.5f, T.Y * 0.5f - 34.f * S);
					Texte(Sortie, Geo, Couche + 1, TEXT("UNREAL ENGINE"), 54.f * S, TEXT("Bold"), FLinearColor(1.f, 1.f, 1.f, A), T.X * 0.5f, T.Y * 0.5f - 6.f * S);
				}
				else
				{
					Logo(Sortie, Geo, Couche + 1, T, S, T.Y * 0.5f - 60.f * S, A);
				}
				return Couche + 2;
			}
			HotPointChargement::GLogosMontres = true;
			if (HotPointChargement::GTitreMontreS < 0.0)
			{
				HotPointChargement::GTitreMontreS = Ici - GStartTime;
			}
			// le travelling : même calcul et même horloge (celle du processus) que l'écran titre du jeu, qui prend la suite sans saut
			const float Temps = static_cast<float>(Ici - GStartTime);
			if (Image.IsValid())
			{
				const float Couvre = FMath::Max(T.X / TailleImage.X, T.Y / TailleImage.Y);
				const float Zoom = 1.08f + 0.04f * FMath::Sin(Temps * UE_TWO_PI / 46.f);
				const FVector2f Taille = TailleImage * Couvre * Zoom;
				const FVector2f Marge = Taille - T;
				const float Gx = 0.5f + 0.4f * FMath::Sin(Temps * UE_TWO_PI / 70.f);
				const float Gy = 0.5f + 0.3f * FMath::Cos(Temps * UE_TWO_PI / 90.f);
				// fondu d'entrée de l'image (0,6 s)
				const float A = FMath::Clamp(static_cast<float>(Depuis - 2.0 * DureeLogoS) / 0.6f, 0.f, 1.f);
				FSlateDrawElement::MakeBox(Sortie, Couche + 1, Geo.ToPaintGeometry(Taille, FSlateLayoutTransform(FVector2f(-Marge.X * Gx, -Marge.Y * Gy))), Image.Get(),
					ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, A));
			}
			TArray<FSlateGradientStop> Voile;
			Voile.Add(FSlateGradientStop(FVector2f(0.f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.45f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.34f), FLinearColor(0.005f, 0.007f, 0.016f, 0.38f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.55f), FLinearColor(0.f, 0.f, 0.f, 0.f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y), FLinearColor(0.f, 0.f, 0.f, 0.78f)));
			FSlateDrawElement::MakeGradient(Sortie, Couche + 2, Geo.ToPaintGeometry(), Voile, Orient_Horizontal);
			Logo(Sortie, Geo, Couche + 3, T, S, T.Y * 0.30f, 1.f);
			// pas de faux pourcentage (P2) : le mot et trois points qui avancent
			const int32 Points = static_cast<int32>(Ici * 2.0) % 4;
			Texte(Sortie, Geo, Couche + 3, FString(TEXT("CHARGEMENT")) + FString::ChrN(Points, TEXT('.')) + FString::ChrN(3 - Points, TEXT(' ')), 22.f * S, TEXT("Bold"),
				FLinearColor(1.f, 1.f, 1.f, 0.7f), T.X * 0.5f, T.Y * 0.78f);
			return Couche + 4;
		}

	private:
		static void Boite(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, float X, float Y, float L, float H, const FLinearColor& C)
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, 0.f);
			FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(FVector2f(X, Y))), &Pinceau, ESlateDrawEffect::None, C);
		}

		static float Texte(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FString& T, float HauteurPx, const FName Graisse,
			const FLinearColor& C, float XCentre, float Y)
		{
			const FSlateFontInfo P = FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(6, FMath::RoundToInt(HauteurPx * 0.75f)));
			const FVector2f M = FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, P));
			FSlateDrawElement::MakeText(Sortie, Couche, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2f(XCentre - M.X * 0.5f, Y))), T, P, ESlateDrawEffect::None, C);
			return M.X;
		}

		static void Logo(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FVector2f& T, float S, float Y, float A)
		{
			Texte(Sortie, Geo, Couche, TEXT("POINT CHAUD"), 132.f * S, TEXT("BoldItalic"), FLinearColor(0.f, 0.f, 0.f, 0.65f * A), T.X * 0.5f + 2.f * S, Y + 5.f * S);
			const float Largeur = Texte(Sortie, Geo, Couche, TEXT("POINT CHAUD"), 132.f * S, TEXT("BoldItalic"), FLinearColor(1.f, 1.f, 1.f, A), T.X * 0.5f, Y);
			Boite(Sortie, Geo, Couche, T.X * 0.5f - Largeur * 0.36f, Y + 150.f * S, Largeur * 0.72f, 7.f * S, Or * FLinearColor(1.f, 1.f, 1.f, A));
		}

		TSharedPtr<FSlateDynamicImageBrush> Image;
		FVector2f TailleImage = FVector2f(1.f, 1.f);
		mutable double Debut = -1.0;
	};

	/** L'écran de chargement du moteur (EngineLoadingScreen) */
	class FEcranChargementMoteur : public FPreLoadScreenBase
	{
	public:
		virtual void Init() override
		{
			if (!GIsEditor && FApp::CanEverRender())
			{
				Ecran = SNew(SEcranChargement);
			}
		}
		virtual EPreLoadScreenTypes GetPreLoadScreenType() const override { return EPreLoadScreenTypes::EngineLoadingScreen; }
		virtual TSharedPtr<SWidget> GetWidget() override { return Ecran; }
		virtual const TSharedPtr<const SWidget> GetWidget() const override { return Ecran; }
		virtual void CleanUp() override { Ecran.Reset(); FPreLoadScreenBase::CleanUp(); }

	private:
		TSharedPtr<SWidget> Ecran;
	};
}

class FHotPointChargementModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// seulement dans le vrai lanceur, en jeu (pas l'éditeur, pas un serveur, pas les outils ni les essais)
		if (IsRunningDedicatedServer() || GIsEditor || !FApp::CanEverRender() || !FParse::Param(FCommandLine::Get(), TEXT("Titre")) || !FPreLoadScreenManager::Get())
		{
			return;
		}
		Ecran = MakeShared<FEcranChargementMoteur>();
		Ecran->Init();
		FPreLoadScreenManager::Get()->RegisterPreLoadScreen(Ecran);
		FPreLoadScreenManager::Get()->OnPreLoadScreenManagerCleanUp.AddRaw(this, &FHotPointChargementModule::Nettoyer);
	}

	virtual void ShutdownModule() override
	{
		Nettoyer();
	}

	virtual bool IsGameModule() const override { return true; }

private:
	void Nettoyer()
	{
		if (Ecran.IsValid() && FPreLoadScreenManager::Get())
		{
			FPreLoadScreenManager::Get()->UnRegisterPreLoadScreen(Ecran);
		}
		Ecran.Reset();
	}

	TSharedPtr<FEcranChargementMoteur> Ecran;
};

IMPLEMENT_MODULE(FHotPointChargementModule, HotPointChargement)
