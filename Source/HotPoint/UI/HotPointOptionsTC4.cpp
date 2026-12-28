#include "UI/HotPointOptionsTC4.h"

#include "Camera/CameraActor.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PlanarReflection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "SceneView.h"
#include "Styling/CoreStyle.h"
#include "UI/HotPointEcranLobby.h"
#include "UI/HotPointMenusPack.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace HotPointOptionsTC4
{
namespace Detail
{
	enum EChoix
	{
		Volumes, Matieres, Reflets, Air, Profondeur, Confort, Vitesse, Angle, Mouvement,
		Vibrations, Impact, Lecture, Reprise, Frein, Gaz, Musique, Rendu, Nombre
	};
	struct FLigne
	{
		const TCHAR* Cle;
		const TCHAR* Nom;
		const TCHAR* Aide;
		int32 Defaut;
		TArray<FString> Niveaux;
	};
	const FLigne* Lignes()
	{
		static const TArray<FString> Intensites = { TEXT("Sans"), TEXT("25 %"), TEXT("50 %"), TEXT("75 %"), TEXT("100 %") };
		static const TArray<FString> OuiNon = { TEXT("Non"), TEXT("Oui") };
		static const FLigne Liste[] = {
			{ TEXT("Volumes"), TEXT("Éclairage volumétrique"), TEXT("Lumière dans la brume. La qualité élevée demande plus de calcul."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("Bas"), TEXT("Élevé") } },
			{ TEXT("Matieres"), TEXT("Matériaux physiques · PBR"), TEXT("Détail des matériaux et reflets du métal brossé selon les variantes disponibles."), 0,
			  { TEXT("Auto"), TEXT("Éco"), TEXT("Standard"), TEXT("Élevé") } },
			{ TEXT("Reflets"), TEXT("Réflexions planes"), TEXT("Résolution des surfaces réfléchissantes de la scène. Coût élevé."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("50 %"), TEXT("100 %") } },
			{ TEXT("Air"), TEXT("Perspective atmosphérique"), TEXT("Profondeur colorée du lointain. La météo reste identique."), 0,
			  { TEXT("Auto"), TEXT("Légère"), TEXT("Normale"), TEXT("Forte") } },
			{ TEXT("Profondeur"), TEXT("Profondeur de champ · DOF"), TEXT("Flou cinématographique en vidéo 3D ou derrière la pause. La reprise reste nette."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("Cinéma"), TEXT("Avec pause") } },
			{ TEXT("Confort"), TEXT("Mode confort"), TEXT("Coupe le zoom de vitesse, le flou, les secousses et les arrêts sur impact."), 0, OuiNon },
			{ TEXT("Camera"), TEXT("Champ de vision dynamique"), TEXT("Amplitude du changement de champ avec la vitesse."), 4, Intensites },
			{ TEXT("Suivi"), TEXT("Suivi du dérapage"), TEXT("Aide à regarder la sortie d’un virage."), 4, Intensites },
			{ TEXT("Flou"), TEXT("Flou de mouvement"), TEXT("Intensité du flou appliqué en fin de vue."), 4, Intensites },
			{ TEXT("Secousses"), TEXT("Secousses de caméra"), TEXT("Intensité des réactions aux chocs."), 4, Intensites },
			{ TEXT("ArretImpact"), TEXT("Arrêt visuel sur impact"), TEXT("Accent bref sur les impacts importants."), 4, Intensites },
			{ TEXT("Contraste"), TEXT("Contraste du compteur"), TEXT("Ajoute un fond de lecture sous les instruments."), 0, OuiNon },
			{ TEXT("Relance"), TEXT("Indication de relance"), TEXT("Signale le retour en ligne après une dérive maîtrisée."), 1, OuiNon },
			{ TEXT("FreinDerive"), TEXT("Dérapage au coup de frein"), TEXT("Ajoute ce geste au frein à main."), 0, OuiNon },
			{ TEXT("DoubleGaz"), TEXT("Dérapage au double appui"), TEXT("Deux pressions sur l’accélérateur pour amorcer la glisse."), 0, OuiNon },
			{ TEXT("Musique"), TEXT("Volume de la musique"), TEXT("Salon, conduite et poursuite. Les sirènes restent audibles."), 4, Intensites },
			{ TEXT("Etalonnage"), TEXT("Palette de la ville"), TEXT("Aperçu de la lumière et du contraste en jeu. Le compteur garde ses couleurs."), 0,
			  { TEXT("Actuelle"), TEXT("Naturelle"), TEXT("Cinéma") } }
		};
		static_assert(UE_ARRAY_COUNT(Liste) == Nombre);
		return Liste;
	}

	constexpr const TCHAR* Section = TEXT("HotPoint.ImageEtConfort");
	struct FChoix
	{
		int32 V[Nombre]{};
		FChoix()
		{
			for (int32 I = 0; I < Nombre; ++I) V[I] = Lignes()[I].Defaut;
		}
		void Charger()
		{
			for (int32 I = 0; I < Nombre; ++I)
			{
				int32 Entree = 0;
				if (GConfig->GetInt(Section, Lignes()[I].Cle, Entree, GGameUserSettingsIni) &&
					Lignes()[I].Niveaux.IsValidIndex(Entree)) V[I] = Entree;
			}
		}
		void Sauver() const
		{
			for (int32 I = 0; I < Nombre; ++I)
				GConfig->SetInt(Section, Lignes()[I].Cle, V[I], GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		float Intensite(EChoix I) const
		{
			return V[Confort] && I != Angle ? 0.f : V[I] * .25f;
		}
	};
	FChoix& Actifs()
	{
		static FChoix Choix;
		static bool bLu = false;
		if (!bLu && !GIsEditor && GConfig && !GGameUserSettingsIni.IsEmpty())
		{
			Choix.Charger();
			bLu = true;
		}
		return Choix;
	}

	// Priorité du joueur, inférieure à la ligne de commande. Auto libère seulement notre valeur.
	void Regler(const TCHAR* Nom, bool bAuto, int32 Valeur)
	{
		static const FName Etiquette(TEXT("HotPointTC4"));
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Nom))
		{
			if (bAuto) Var->Unset(ECVF_SetByGameSetting, Etiquette);
			else Var->Set(Valeur, ECVF_SetByGameSetting, Etiquette);
		}
	}
	void AppliquerQualite()
	{
		const int32* V = Actifs().V;
		const int32 Volume = V[Volumes];
		Regler(TEXT("r.VolumetricFog"), !Volume, Volume >= 2 ? 1 : 0);
		Regler(TEXT("r.VolumetricFog.GridPixelSize"), Volume < 2, Volume == 2 ? 16 : 8);
		Regler(TEXT("r.VolumetricFog.GridSizeZ"), Volume < 2, Volume == 2 ? 64 : 128);
		// UE 5.9, BaseScalability.ini : Low = 0, Medium = 2, High = 1.
		const int32 Materiau[] = { 0, 0, 2, 1 };
		Regler(TEXT("r.MaterialQualityLevel"), !V[Matieres], Materiau[V[Matieres]]);
		Regler(TEXT("r.AnisotropicMaterials"), !V[Matieres], V[Matieres] == 3 ? 1 : 0);
		Regler(TEXT("r.DepthOfFieldQuality"), !V[Profondeur], V[Profondeur] >= 2 ? 2 : 0);
	}

	struct FPlan
	{
		int32 Resolution;
		bool bVisible;
	};
	struct FSceneLocale
	{
		TWeakObjectPtr<UWorld> Monde;
		TMap<TWeakObjectPtr<USkyAtmosphereComponent>, float> Ciels;
		TMap<TWeakObjectPtr<UExponentialHeightFogComponent>, bool> Brumes;
		TMap<TWeakObjectPtr<UPlanarReflectionComponent>, FPlan> Plans;
		bool bCoupe = false;

		void Recenser(UWorld* W)
		{
			if (Monde != W)
			{
				Monde = W;
				Ciels.Reset();
				Brumes.Reset();
				Plans.Reset();
			}
			for (auto It = Brumes.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			for (TActorIterator<AExponentialHeightFog> It(W); It; ++It)
			{
				auto* C = It->FindComponentByClass<UExponentialHeightFogComponent>();
				if (C && !Brumes.Contains(C)) Brumes.Add(C, C->bEnableVolumetricFog);
			}
			for (auto It = Ciels.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			for (auto It = Plans.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			const IConsoleVariable* Coupe = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowGlobalClipPlane"));
			bCoupe = Coupe && Coupe->GetInt() != 0;
			for (TActorIterator<ASkyAtmosphere> It(W); It; ++It)
			{
				USkyAtmosphereComponent* C = It->GetComponent();
				if (C && !Ciels.Contains(C)) Ciels.Add(C, C->AerialPespectiveViewDistanceScale);
			}
			for (TActorIterator<APlanarReflection> It(W); It; ++It)
			{
				UPlanarReflectionComponent* C = It->GetPlanarReflectionComponent();
				if (C && !Plans.Contains(C)) Plans.Add(C, FPlan{ C->ScreenPercentage, C->IsVisible() });
			}
		}
		void Appliquer() const
		{
			const int32* V = Actifs().V;
			const float Echelle[] = { 1.f, .75f, 1.f, 1.35f };
			for (const auto& Paire : Brumes)
				if (auto* C = Paire.Key.Get()) C->SetVolumetricFog(V[Volumes] == 0 ? Paire.Value : V[Volumes] > 1);
			// Le ciel de la ville peut employer le voile de distance à la place de SkyAtmosphere.
			if (auto* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Lumiere.Air")))
			{
				const FName Etiquette(TEXT("HotPointTC4"));
				if (Ciels.IsEmpty() && !Brumes.IsEmpty() && V[Air])
					Var->Set(Echelle[V[Air]], ECVF_SetByGameSetting, Etiquette);
				else Var->Unset(ECVF_SetByGameSetting, Etiquette);
			}
			for (const auto& Paire : Ciels)
			{
				if (USkyAtmosphereComponent* C = Paire.Key.Get())
					C->SetAerialPespectiveViewDistanceScale(Paire.Value * Echelle[V[Air]]);
			}
			for (const auto& Paire : Plans)
			{
				if (UPlanarReflectionComponent* C = Paire.Key.Get())
				{
					const int32 Mode = V[Reflets];
					const int32 Taille = Mode >= 2 && bCoupe ? (Mode == 2 ? 50 : 100) : Paire.Value.Resolution;
					if (C->ScreenPercentage != Taille)
					{
						C->ScreenPercentage = Taille;
						C->MarkRenderStateDirty();
					}
					C->SetVisibility(Paire.Value.bVisible && Mode != 1);
				}
			}
		}
	};

	// Un panneau Slate au-dessus du pack, commun au salon et à la pause.
	// Les widgets sont détenus par la fenêtre, pas par une variable statique au déchargement.
	struct FMenu
	{
		FSceneLocale Scene;
		FChoix Avant;
		TWeakPtr<SWidget> Racine;
		TWeakPtr<SWidget> Premier;
		TWeakPtr<SWidget> Retour;
		TWeakObjectPtr<UGameViewportClient> Fenetre;
		bool bOuvert = false;
		float Attente = 0.f;
		float ProchaineScene = 0.f;

		void Terminer(bool bSauver)
		{
			if (!bOuvert) return;
			if (bSauver) Actifs().Sauver();
			else
			{
				Actifs() = Avant;
				AppliquerQualite();
				Scene.Appliquer();
			}
			bOuvert = false;
			if (TSharedPtr<SWidget> Cible = Retour.Pin()) FSlateApplication::Get().SetKeyboardFocus(Cible);
		}
		void Ouvrir()
		{
			if (bOuvert || !Racine.IsValid()) return;
			Avant = Actifs();
			Retour = FSlateApplication::Get().GetKeyboardFocusedWidget();
			bOuvert = true;
			if (TSharedPtr<SWidget> Cible = Premier.Pin()) FSlateApplication::Get().SetKeyboardFocus(Cible);
		}
		bool Disponible(int32 I) const
		{
			if (I == Reflets) return Scene.bCoupe && !Scene.Plans.IsEmpty();
			if (I == Air) return !Scene.Ciels.IsEmpty() || !Scene.Brumes.IsEmpty();
			return !(Actifs().V[Confort] && (I == Vitesse || I == Mouvement || I == Vibrations || I == Impact));
		}
		FText Aide(int32 I) const
		{
			if (I == Reflets && !Scene.bCoupe) return FText::FromString(TEXT("Indisponible · le projet doit activer le plan de coupe global et recompiler les shaders."));
			if (I == Reflets && Scene.Plans.IsEmpty()) return FText::FromString(TEXT("Aucune surface de réflexion plane dans cette scène."));
			if (I == Air && Scene.Ciels.IsEmpty() && Scene.Brumes.IsEmpty()) return FText::FromString(TEXT("Le ciel atmosphérique est absent de cette scène."));
			if (!Disponible(I)) return FText::FromString(TEXT("Neutralisé par le mode confort."));
			return FText::FromString(Lignes()[I].Aide);
		}
		TSharedRef<SWidget> Bouton(const TCHAR* Libelle, TFunction<void()> Action)
		{
			return SNew(SButton)
				.ContentPadding(FMargin(15.f, 7.f)).HAlign(HAlign_Center)
				.ButtonColorAndOpacity(FLinearColor(.025f, .12f, .14f))
				.OnClicked_Lambda([Action]() { Action(); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(Libelle)).ColorAndOpacity(FLinearColor::White)
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 12))];
		}

		TSharedRef<SWidget> Construire()
		{
			// Le style par défaut teinte déjà ses boutons en gris sombre. Ici le fond
			// uni conserve la couleur choisie et le contraste du texte sélectionné.
			static const FButtonStyle ChoixStyle = FButtonStyle()
				.SetNormal(FSlateColorBrush(FLinearColor::White))
				.SetHovered(FSlateColorBrush(FLinearColor(.74f,.85f,.95f)))
				.SetPressed(FSlateColorBrush(FLinearColor(.56f,.67f,.7f)))
				.SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f));
			const FLinearColor Bleu(.018f, .04f, .059f);
			const FLinearColor Turquoise(.18f, .93f, .78f);
			const FSlateBrush* Uni = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			TSharedRef<SScrollBox> Liste = SNew(SScrollBox).ScrollBarVisibility(EVisibility::Visible);
			for (int32 I = 0; I < Nombre; ++I)
			{
				const FLigne& L = Lignes()[I];
				TSharedRef<SHorizontalBox> Valeurs = SNew(SHorizontalBox);
				for (int32 J = 0; J < L.Niveaux.Num(); ++J)
				{
					TSharedRef<SButton> B = SNew(SButton).ButtonStyle(&ChoixStyle).HAlign(HAlign_Center)
						.ContentPadding(FMargin(5.f, 6.f))
						.IsEnabled_Lambda([this, I]() { return Disponible(I); })
						.ButtonColorAndOpacity_Lambda([I, J, Bleu, Turquoise]() -> FSlateColor
						{
							return Actifs().V[I] == J ? Turquoise : Bleu;
						})
						.OnClicked_Lambda([this, I, J]()
						{
							if (Actifs().V[I] != J)
							{
								Actifs().V[I] = J;
								if (I == Volumes || I == Matieres || I == Profondeur) AppliquerQualite();
								if (I == Reflets || I == Air || I == Volumes) Scene.Appliquer();
							}
							return FReply::Handled();
						})
						[SNew(STextBlock).Text(FText::FromString(L.Niveaux[J]))
							.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 11))
							.ColorAndOpacity_Lambda([I, J, Bleu]() -> FSlateColor
							{
								return Actifs().V[I] == J ? Bleu : FLinearColor::White;
							})];
					if (!I && !J) Premier = B;
					Valeurs->AddSlot().FillWidth(1.f).Padding(2.f, 0.f)[B];
				}
				Liste->AddSlot().Padding(0.f, 0.f, 6.f, 2.f)
				[SNew(SBorder).BorderImage(Uni).BorderBackgroundColor(I % 2 ? FLinearColor(.019f,.035f,.051f) : Bleu)
					.Padding(FMargin(10.f, 6.f))
					[SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.23f).VAlign(VAlign_Center)
						[SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[SNew(STextBlock).Text(FText::FromString(L.Nom)).ColorAndOpacity(FLinearColor::White)
								.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 12))]
							+ SVerticalBox::Slot().AutoHeight()
							[SNew(STextBlock).Text_Lambda([this, I]() { return Aide(I); })
								.WrapTextAt(460.f).ColorAndOpacity(FLinearColor(.58f,.72f,.81f))
								.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 10))]]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Valeurs]]];
			}

			return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.f)
				[SNew(SBox).Visibility_Lambda([this]() { return bOuvert ? EVisibility::Collapsed : EVisibility::Visible; })
					[Bouton(TEXT("IMAGE ET CONFORT    F8"), [this]() { Ouvrir(); })]]
				+ SOverlay::Slot()
				[SNew(SBorder).BorderImage(Uni).BorderBackgroundColor(FLinearColor(0,0,0,.60f))
					.Visibility_Lambda([this]() { return bOuvert ? EVisibility::Visible : EVisibility::Collapsed; })
					.OnMouseButtonDown_Lambda([](const FGeometry&, const FPointerEvent&) { return FReply::Handled(); })
					.Padding(16.f)
					[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
						[SNew(SBox).WidthOverride(990.f).HeightOverride(670.f)
							[SNew(SBorder).BorderImage(Uni).BorderBackgroundColor(FLinearColor(.006f,.014f,.022f)).Padding(20.f)
								[SNew(SVerticalBox)
									+ SVerticalBox::Slot().AutoHeight()
									[SNew(STextBlock).Text(FText::FromString(TEXT("IMAGE ET CONFORT"))).ColorAndOpacity(Turquoise)
										.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 21))]
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 3.f, 0.f, 12.f)
									[SNew(STextBlock).Text(FText::FromString(TEXT("Aperçu immédiat   /   Auto suit la qualité du jeu. Les choix personnalisés sont conservés sur ce PC.")))
										.ColorAndOpacity(FLinearColor(.69f,.8f,.86f))]
									+ SVerticalBox::Slot().FillHeight(1.f)[Liste]
									+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
									[SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().AutoWidth()
										[Bouton(TEXT("Réinitialiser"), [this]() { Actifs() = FChoix(); AppliquerQualite(); Scene.Appliquer(); })]
										+ SHorizontalBox::Slot().FillWidth(1.f)[SNullWidget::NullWidget]
										+ SHorizontalBox::Slot().AutoWidth().Padding(10.f,0.f)
										[Bouton(TEXT("Annuler    Échap"), [this]() { Terminer(false); })]
										+ SHorizontalBox::Slot().AutoWidth()
										[Bouton(TEXT("Appliquer"), [this]() { Terminer(true); })]
									]
								]
							]
						]
					]
				];
		}
	};
	FMenu& Menu()
	{
		static FMenu M;
		return M;
	}
}
float VolumeMusique() { return Detail::Actifs().V[Detail::Musique] * .25f; }
float Flou() { return Detail::Actifs().Intensite(Detail::Mouvement); }
float Camera() { return Detail::Actifs().Intensite(Detail::Vitesse); }
float Suivi() { return Detail::Actifs().Intensite(Detail::Angle); }
float Secousses() { return Detail::Actifs().Intensite(Detail::Vibrations); }
float ArretImpact() { return Detail::Actifs().Intensite(Detail::Impact); }
bool Contraste() { return Detail::Actifs().V[Detail::Lecture] != 0; }
bool Relance() { return Detail::Actifs().V[Detail::Reprise] != 0; }
bool FreinDerive() { return Detail::Actifs().V[Detail::Frein] != 0; }
bool DoubleGaz() { return Detail::Actifs().V[Detail::Gaz] != 0; }

bool TraiterTouche(const FKey& Touche)
{
	Detail::FMenu& M = Detail::Menu();
	if (!M.Racine.IsValid()) return false;
	if (M.bOuvert && (Touche == EKeys::Escape || Touche == EKeys::Gamepad_Special_Right || Touche == EKeys::Gamepad_FaceButton_Right))
	{
		M.Terminer(false);
		return true;
	}
	if (Touche != EKeys::F8) return false;
	if (M.bOuvert) M.Terminer(false);
	else M.Ouvrir();
	return true;
}

void SuivreMenu(UGameViewportClient& Fenetre, float DeltaTime)
{
	if (GIsEditor || IsRunningDedicatedServer() || !FSlateApplication::IsInitialized()) return;
	UWorld* Monde = Fenetre.GetWorld();
	if (!Monde || !Monde->IsGameWorld()) return;
	Detail::FMenu& M = Detail::Menu();
	M.Attente -= DeltaTime;
	M.ProchaineScene -= DeltaTime;
	if (M.Attente > 0.f) return;
	M.Attente = .12f;
	const bool bChangement = M.Fenetre.Get() != &Fenetre || M.Scene.Monde.Get() != Monde;
	if (bChangement)
	{
		M.Terminer(false);
		if (M.Fenetre.IsValid() && M.Racine.IsValid()) M.Fenetre->RemoveViewportWidgetContent(M.Racine.Pin().ToSharedRef());
		M.Racine.Reset();
		M.Fenetre = &Fenetre;
		Detail::AppliquerQualite();
	}
	const bool bMenu = UHotPointMenusPack::EstOuvert(Monde);
	if (bChangement || (bMenu && !M.Racine.IsValid()) || M.ProchaineScene <= 0.f)
	{
		M.Scene.Recenser(Monde);
		M.Scene.Appliquer();
		M.ProchaineScene = 3.f;
	}
	if (bMenu && !M.Racine.IsValid())
	{
		TSharedRef<SWidget> Racine = M.Construire();
		M.Racine = Racine;
		Fenetre.AddViewportWidgetContent(Racine, 100000);
	}
	else if (!bMenu && M.Racine.IsValid())
	{
		M.Terminer(false);
		Fenetre.RemoveViewportWidgetContent(M.Racine.Pin().ToSharedRef());
		M.Racine.Reset();
	}
}

void FinaliserVue(ULocalPlayer* Local, FSceneView& Vue)
{
	if (!Local || GIsEditor) return;
	auto& Image = Vue.FinalPostProcessSettings;
	Image.MotionBlurAmount *= Flou();
	const int32 Palette = Detail::Actifs().V[Detail::Rendu];
	if (Palette > 0)
	{
		const bool bFilmVille = Palette == 2;
		Image.ColorSaturation.W *= bFilmVille ? 0.86f : 0.94f;
		Image.ColorContrast.W *= bFilmVille ? 1.075f : 1.025f;
		Image.ColorGainShadows.Z *= bFilmVille ? 1.045f : 1.012f;
		Image.ColorGainHighlights.X *= bFilmVille ? 1.035f : 1.01f;
	}
	const int32 Choix = Detail::Actifs().V[Detail::Profondeur];
	if (!Choix) return;
	const APlayerController* PC = Local->GetPlayerController(Local->GetWorld());
	const UHotPointEcranLobby* Salon = Local->GetSubsystem<UHotPointEcranLobby>();
	const bool bSalon = Salon && Salon->GetVue() == EHotPointVueLobby::Lobby;
	// Le salon est une texture HDR avec son propre masque alpha, pas une vue de jeu.
	const bool bFilm = PC && !bSalon && (PC->bCinematicMode || Cast<ACameraActor>(PC->GetViewTarget()));
	const bool bPause = !bSalon && Choix == 3 && Detail::Menu().Racine.IsValid() &&
		UHotPointMenusPack::EstOuvert(Local->GetWorld());
	if (Choix == 1 || (!bFilm && !bPause))
	{
		Image.DepthOfFieldFocalDistance = 0.f;
		Image.DepthOfFieldScale = 0.f;
	}
	else if (Image.DepthOfFieldFocalDistance <= 0.f)
	{
		Image.DepthOfFieldScale = 1.f;
		Image.DepthOfFieldFocalDistance = bPause ? 200.f : 600.f;
		Image.DepthOfFieldFstop = 2.8f;
	}
}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Options, "HotPoint.TC4.Options",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Options::RunTest(const FString& Parameters)
{
	using namespace HotPointOptionsTC4::Detail;
	// Instance isolée, sans toucher au profil local, à la scène ni aux variables de rendu.
	FChoix Choix;
	TSet<FString> Noms;
	for (int32 I = 0; I < Nombre; ++I)
	{
		const FLigne& Ligne = Lignes()[I];
		Noms.Add(Ligne.Cle);
		TestTrue(FString(Ligne.Cle), Ligne.Niveaux.IsValidIndex(Choix.V[I]));
	}
	TestEqual(TEXT("Une clé par réglage"), Noms.Num(), int32(Nombre));
	TestEqual(TEXT("Les gestes optionnels restent inactifs au départ"), Choix.V[Frein] + Choix.V[Gaz], 0);
	for (const EChoix I : { Vitesse, Mouvement, Vibrations, Impact })
	{
		Choix.V[I] = 2;
		Choix.V[Confort] = 1;
		TestEqual(TEXT("Pas de secousse, zoom, arrêt ni flou en mode confort"), Choix.Intensite(I), 0.f);
		TestEqual(TEXT("Le suivi reste réglable"), Choix.Intensite(Angle), 1.f);
		Choix.V[Confort] = 0;
		TestEqual(TEXT("Préférence restaurée"), Choix.Intensite(I), .5f);
	}
	return true;
}
#endif
