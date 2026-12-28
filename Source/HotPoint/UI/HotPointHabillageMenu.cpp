#include "UI/HotPointHabillageMenu.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/NativeWidgetHost.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/HotPointOptionsTC4.h"
#include "Widgets/SLeafWidget.h"

namespace HotPointHabillageMenu
{
namespace
{
	struct FFiche
	{
		const TCHAR* Classe;
		const TCHAR* Titre;
		const TCHAR* Sujet;
		const TCHAR* Aide;
	};
	const FFiche Pages[] = {
		{TEXT("WB_PauseMenu_C"), TEXT("Pause"), TEXT("Ville-Neuve"), TEXT("Reprends la partie ou ouvre les réglages pour personnaliser ton expérience.")},
		{TEXT("WB_PausedSettingsPanel_C"), TEXT("Réglages"), TEXT("À ta façon"), TEXT("Choisis une rubrique. Les réglages de confort et de conduite se trouvent dans Jeu.")},
		{TEXT("WB_PausedGameplaySettings_C"), TEXT("Jeu"), TEXT("Caméra et conduite"), TEXT("Ajuste la vue, les aides au dérapage et le compteur. Fais défiler pour régler la taille de l’interface.")},
		{TEXT("WB_PausedAudioSettings_C"), TEXT("Son"), TEXT("Ambiance sonore"), TEXT("Le volume général agit sur tous les sons. La musique peut être ajustée séparément.")},
		{TEXT("WB_PausedVideoSettings_C"), TEXT("Image"), TEXT("Lumière et rendu"), TEXT("Fais défiler Affichage pour régler les matériaux, la lumière et les effets de caméra. Qualité règle le niveau de détail.")},
		{TEXT("WB_PausedKeybindingsPanel_C"), TEXT("Touches"), TEXT("Commandes"), TEXT("Sélectionne une action, puis appuie sur la touche à lui attribuer. Échap annule la saisie.")},
	};
	const FLinearColor Or = FLinearColor::FromSRGBColor(FColor(92,238,216));
	const FLinearColor Encre = FLinearColor::FromSRGBColor(FColor(6,18,30));
	const FLinearColor Clair = FLinearColor::FromSRGBColor(FColor(214,224,235));

	// Ce dessin appartient à la page UMG. Le pack garde ses zones de clic et son ordre de navigation.
	class SIdentite : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SIdentite) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&, const FFiche* InPage)
		{
			Page = InPage;
			SetVisibility(EVisibility::HitTestInvisible);
			if (!HotPointOptionsTC4::ModeConfort())
			{
				Entree = 0.f;
				RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateSP(this,&SIdentite::Animer));
			}
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		FString Titre, Aide, Valeur;
		bool bEnAttente = false;
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
			int32 Z, const FWidgetStyle&, bool) const override
		{
			const FVector2f Taille = G.GetLocalSize();
			const float S = FMath::Min(Taille.X / 1280.f, Taille.Y / 720.f);
			if (S < 0.1f) return Z;
			const float X = (Taille.X / S - 1280.f) * 0.5f;
			const float Y = (Taille.Y / S - 720.f) * 0.5f;
			const auto Pos = [=](float A, float B) { return FVector2f((X+A)*S, (Y+B)*S); };
			auto Boite = [&](float A, float B, float L, float H, FLinearColor Teinte, float R = 0.f)
			{
				const FSlateRoundedBoxBrush Forme(FLinearColor::White, R*S);
				FSlateDrawElement::MakeBox(Out, Z, G.ToPaintGeometry(FVector2f(L*S,H*S),FSlateLayoutTransform(Pos(A,B))),
					&Forme, ESlateDrawEffect::None, Teinte);
			};
			const auto Mesure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			auto Police = [&](int32 N, FName Style)
			{
				return FCoreStyle::GetDefaultFontStyle(Style,FMath::Max(6,FMath::RoundToInt(N*S*.75f)));
			};
			auto Texte = [&](const FString& T, float A, float B, int32 N, FLinearColor C, FName Style = "Bold", float Max = 490.f)
			{
				auto P = Police(N,Style);
				FVector2f M(Mesure->Measure(T,P));
				if (M.X > Max*S)
				{
					P.Size = FMath::Max(6.f,FMath::FloorToFloat(P.Size * Max*S/M.X));
					M = FVector2f(Mesure->Measure(T,P));
				}
				FSlateDrawElement::MakeText(Out,Z,G.ToPaintGeometry(M,FSlateLayoutTransform(Pos(A,B))),T,P,ESlateDrawEffect::None,C);
			};
			// Bandeau et titre du menu.
			for (int32 I=0; I<3; ++I) Boite(50+I*7,31+(2-I)*3,5,16-(2-I)*3,I==2 ? Or : Clair);
			Texte(TEXT("POINT CHAUD"),76,30,14,Or,"BoldItalic");
			Texte(FText::FromString(Page->Titre).ToUpper().ToString(),48,52,44,FLinearColor::White,"BoldItalic");
			const float Recul = FMath::Cube(1.f-Entree);
			const float A = 751.f+27.f*Recul, B = 148.f, L = 460.f;
			Boite(A-4,B+6,L+8,371,Encre.CopyWithNewOpacity(.28f),14);
			++Z;
			Boite(A,B,L,368,Encre.CopyWithNewOpacity(.965f),10);
			++Z;
			// Coucher de soleil et silhouette de la baie, en coordonnées du panneau.
			const bool bNuit = FName(Page->Classe) == TEXT("WB_PausedAudioSettings_C");
			const bool bAube = FName(Page->Classe) == TEXT("WB_PausedGameplaySettings_C");
			TArray<FSlateGradientStop> Ciel;
			Ciel.Emplace(FVector2f(0,0), FLinearColor::FromSRGBColor(bNuit ? FColor(14,17,48) : bAube ? FColor(40,76,108) : FColor(48,52,88)));
			Ciel.Emplace(FVector2f(0,80*S), FLinearColor::FromSRGBColor(bNuit ? FColor(56,60,117) : bAube ? FColor(68,160,169) : FColor(178,79,80)));
			Ciel.Emplace(FVector2f(0,145*S), FLinearColor::FromSRGBColor(bNuit ? FColor(202,94,154) : bAube ? FColor(248,201,142) : FColor(255,167,68)));
			FSlateDrawElement::MakeGradient(Out,Z,G.ToPaintGeometry(FVector2f((L-16)*S,151*S),FSlateLayoutTransform(Pos(A+8,B+8))),Ciel,Orient_Horizontal);
			++Z;
			if (bNuit) Boite(A+320,B+30+32*Recul,52,52,Clair,26.f);
			else Boite(A+288,B+26+32*Recul,113,113,FLinearColor::FromSRGBColor(FColor(255,211,109)),56.5f);
			++Z;
			for (int32 I=0; I<22; ++I)
			{
				const float H = 17 + (I*17)%47;
				Boite(A+8+20*I,B+151-H,24,H,FLinearColor::FromSRGBColor(bNuit ? FColor(44,40,78) : bAube ? FColor(44,81,94) : FColor(108,60,78)));
			}
			++Z;
			const int32 Hauteurs[] = {41,48,30,75,92,42,65,112,83,56,35,63,29,37,42,24,15,32,55,78};
			for (int32 I=0; I<20; ++I)
			{
				const float X0 = A+8+22*I, Y0 = B+158-Hauteurs[I];
				Boite(X0,Y0,26,Hauteurs[I]+2,Encre);
				if (I==7 || I==19) Boite(X0+12,Y0-18,1,18,Encre);
			}
			++Z;
			for (int32 I=0; I<20; ++I)
				for (int32 J=1; J*8 < Hauteurs[I]-7; ++J)
					if ((I+J*7)%4==0) Boite(A+13+22*I,B+158-Hauteurs[I]+J*8,10,2,Or.CopyWithNewOpacity(.65f));
			Boite(A+8,B+155,L-16,9,Encre);
			++Z;
			Texte(TEXT("VILLE-NEUVE"),A+24,B+19,13,FLinearColor::White,"BoldItalic");
			Boite(A+8,B+155,(L-16)*(1.f-Recul),2,Or.CopyWithNewOpacity(.72f));
			Texte(Valeur.IsEmpty() ? TEXT("POINT CHAUD    /    GUIDE") : FText::FromString(Valeur).ToUpper().ToString(),A+26,B+176,13,Or,"Bold",406);
			Texte(Titre.IsEmpty() ? Page->Sujet : Titre,A+26,B+198,28,FLinearColor::White,"Bold",406);
			TArray<FString> Mots;
			(Aide.IsEmpty() ? FString(Page->Aide) : Aide).ParseIntoArrayWS(Mots);
			FString Ligne;
			float V = B+243;
			for (const FString& Mot : Mots)
			{
				FString Essai = Ligne.IsEmpty() ? Mot : Ligne + TEXT(" ") + Mot;
				if (Mesure->Measure(Essai,Police(16,"Regular")).X > 406*S && !Ligne.IsEmpty())
				{
					Texte(Ligne,A+26,V,16,Clair,"Regular",406);
					V+=22;
					Ligne=Mot;
				}
				else Ligne=Essai;
			}
			Texte(Ligne,A+26,V,16,Clair,"Regular",406);
			Boite(A+26,B+321,408,1,Clair.CopyWithNewOpacity(.16f));
			Texte(bEnAttente ? TEXT("Aperçu en cours   /   Appliquer pour garder") : TEXT("F8     •     Réglages d’image"),
				A+26,B+334,14,bEnAttente ? Or : Clair,"Bold",406);
			return Z;
		}
	private:
		float Entree = 1.f;
		EActiveTimerReturnType Animer(double, float Delta)
		{
			Entree = HotPointOptionsTC4::ModeConfort() ? 1.f : FMath::Min(1.f, Entree + Delta / .28f);
			Invalidate(EInvalidateWidgetReason::Paint);
			return Entree < 1.f ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
		}
		const FFiche* Page = nullptr;
	};

	void Styler(UUserWidget* W, int32 Profondeur = 0)
	{
		if (!W || !W->WidgetTree || Profondeur > 6) return;
		const FString Classe = W->GetClass()->GetName();
		const bool bBouton = Classe.StartsWith(TEXT("WB_SingleButton"));
		const bool bChoix = Classe.StartsWith(TEXT("WB_SwitchButton"));
		const bool bBarre = Classe.StartsWith(TEXT("WB_SingleSettingBar"));
		const bool bOnglet = W->GetName().StartsWith(TEXT("WB_SingleButton"));
		TArray<UWidget*> Elements;
		W->WidgetTree->GetAllWidgets(Elements);
		for (UWidget* E : Elements)
		{
			if (auto* Enfant = Cast<UUserWidget>(E)) { Styler(Enfant,Profondeur+1); continue; }
			const FName Nom = E->GetFName();
			if (auto* T = Cast<UTextBlock>(E))
			{
				if (!Profondeur && (Nom == TEXT("TextBlock_102") || Nom == TEXT("TextBlock_2") || Nom == TEXT("TextBlock_129") ||
					Nom == TEXT("TextBlock_423") || Nom == TEXT("TextBlock_71"))) T->SetRenderOpacity(0.f);
				if ((bBouton || bChoix) && (Nom == TEXT("Label") || Nom == TEXT("LabelHover")))
				{
					const int32 N = bChoix ? (T->GetText().ToString().Len()>9 ? 11 : 13) : bOnglet ? 15 : 24;
					T->SetFont(FCoreStyle::GetDefaultFontStyle(bBouton && !bOnglet ? "BoldItalic" : "Bold",N));
					if (bBouton && !bOnglet) T->SetText(T->GetText().ToUpper());
				}
				if (bBarre && Nom == TEXT("Label")) T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold",14));
			}
			else if (auto* B = Cast<UBorder>(E))
			{
				if (!Profondeur && Nom == TEXT("Border_57")) B->SetBrushColor(FLinearColor(.006f,.012f,.026f,.62f));
				if (bBouton && (Nom == TEXT("ButtonHoverBG") || Nom == TEXT("Border_0"))) B->SetBrushColor(bOnglet ? FLinearColor(.008f,.17f,.18f,1.f) : Or);
				if (bBarre && Nom == TEXT("BGBorder")) B->SetBrushColor(Encre.CopyWithNewOpacity(.88f));
			}
		}
	}
}

void Suivre(UUserWidget* Page, UWidget* Focus, bool bActualiser)
{
	if (!Page || !Page->WidgetTree) return;
	const FFiche* Fiche = nullptr;
	for (const FFiche& F : Pages)
		if (Page->GetClass()->GetFName() == F.Classe) { Fiche = &F; break; }
	if (!Fiche) return;
	UWidgetTree* Arbre = Page->WidgetTree;
	auto* Racine = Cast<UOverlay>(Page->GetRootWidget());
	if (!Racine) return;
	auto* Hote = Cast<UNativeWidgetHost>(Arbre->FindWidget(TEXT("IdentitePointChaud")));
	if (!Hote)
	{
		Hote = Arbre->ConstructWidget<UNativeWidgetHost>(UNativeWidgetHost::StaticClass(), TEXT("IdentitePointChaud"));
		Hote->SetVisibility(ESlateVisibility::HitTestInvisible);
		Hote->SetContent(SNew(SIdentite, Fiche));
		UOverlaySlot* Zone = Racine->AddChildToOverlay(Hote);
		Zone->SetHorizontalAlignment(HAlign_Fill);
		Zone->SetVerticalAlignment(VAlign_Fill);
		bActualiser = true;
	}
	if (bActualiser) Styler(Page);
	auto Dessin = StaticCastSharedPtr<SIdentite>(Hote->GetContent());
	if (!Dessin) return;
	const FString Cle = Focus && (Focus->IsHovered() || Focus->HasAnyUserFocus()) && Focus->GetName().StartsWith(TEXT("HP_"))
		? Focus->GetName().RightChop(3) : FString();
	FString Titre, Aide, Valeur;
	const bool bEnAttente = HotPointOptionsTC4::Expliquer(Page->GetClass()->GetFName(), Cle, Titre, Aide, Valeur);
	if (Dessin->bEnAttente != bEnAttente || Dessin->Titre != Titre || Dessin->Aide != Aide || Dessin->Valeur != Valeur)
	{
		Dessin->bEnAttente = bEnAttente;
		Dessin->Titre = MoveTemp(Titre);
		Dessin->Aide = MoveTemp(Aide);
		Dessin->Valeur = MoveTemp(Valeur);
		Dessin->Invalidate(EInvalidateWidgetReason::Paint);
	}
}
}
