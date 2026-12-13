// Panneau de réglage (touche F10) : voir HotPointPanneauReglage.h

#include "UI/HotPointPanneauReglage.h"

#if !UE_BUILD_SHIPPING

#include "Player/HotPointPersonnage.h"
#include "Data/HotPointTableJoueur.h"
#include "Core/HotPointEtatJoueur.h"
#include "HotPoint.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UObject/UnrealType.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	/** « chaleur 35 (palier 2)   recherché   oubli 40 % » : ce que Heat et Crime ont décidé pour le joueur de cet acteur (T04) */
	FString LectureChaleur(const AActor* Acteur)
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Acteur);
		if (!Etat)
		{
			return FString();
		}
		return FString::Printf(TEXT("   |   chaleur %.0f (palier %d)   %s   oubli %.0f %%"), Etat->GetChaleur(), Etat->GetPalier(),
			Etat->EstRecherche() ? TEXT("RECHERCHÉ") : TEXT("non recherché"), Etat->GetOubli() * 100.f);
	}

	constexpr float LargeurPanneau = 560.f;
	constexpr float LargeurLibelle = 250.f;
	constexpr float LargeurValeur = 64.f;

	/** Lecture et écriture d'une colonne d'une ligne de CSV par son nom */
	template <typename TLigne>
	float LireColonne(const TLigne& Ligne, FName Nom)
	{
		const FFloatProperty* Propriete = CastField<FFloatProperty>(TLigne::StaticStruct()->FindPropertyByName(Nom));
		return Propriete ? Propriete->GetPropertyValue_InContainer(&Ligne) : 0.f;
	}

	template <typename TLigne>
	bool EcrireColonne(TLigne& Ligne, FName Nom, float Valeur)
	{
		const FFloatProperty* Propriete = CastField<FFloatProperty>(TLigne::StaticStruct()->FindPropertyByName(Nom));
		if (Propriete)
		{
			Propriete->SetPropertyValue_InContainer(&Ligne, Valeur);
		}
		return Propriete != nullptr;
	}

	void RendreLeClavierAuJeu()
	{
		// après un clic sur un curseur ou un bouton, le clavier doit rester à la conduite
		FSlateApplication::Get().SetUserFocusToGameViewport(0);
	}

	// ======================================================================================================
	// La source : le joueur à pied (Data/Joueur.csv) ; la conduite n'a pas de panneau (T02z)
	// ======================================================================================================

	class FSourcePied : public IHotPointSourceReglage
	{
	public:
		explicit FSourcePied(AHotPointPersonnage* InPersonnage) : Personnage(InPersonnage) {}

		virtual AActor* GetCible() const override { return Personnage.Get(); }

		virtual FString Titre() const override
		{
			return TEXT("Réglage : joueur à pied  (F10 ferme)");
		}

		virtual FString Lecture() const override
		{
			const AHotPointPersonnage* P = Personnage.Get();
			if (!P)
			{
				return FString();
			}
			const FVector Vitesse = P->GetVelocity();
			return FString::Printf(TEXT("%.1f m/s   %s   santé %.0f / %.0f"), FVector(Vitesse.X, Vitesse.Y, 0.0).Size() * 0.01,
				P->GetCharacterMovement()->IsFalling() ? TEXT("en l'air") : TEXT("au sol"), P->GetSante(), P->GetSanteMax()) + LectureChaleur(P);
		}

		virtual const TArray<FHotPointGroupeReglage>& Groupes() const override
		{
			static const TArray<FHotPointGroupeReglage> Liste =
			{
				{ TEXT("Déplacement"),
					{
						{ TEXT("vitesse_marche_cm_s"), TEXT("Vitesse de marche (cm/s)"), 100.f, 800.f, 10.f, 0 },
						{ TEXT("vitesse_course_cm_s"), TEXT("Vitesse de course (cm/s)"), 200.f, 1200.f, 10.f, 0 },
						{ TEXT("saut_cm_s"), TEXT("Saut (cm/s)"), 150.f, 900.f, 10.f, 0 },
						{ TEXT("controle_en_l_air"), TEXT("Contrôle en l'air"), 0.f, 1.f, 0.05f, 2 },
						{ TEXT("acceleration_marche_cm_s2"), TEXT("Accélération (cm/s²)"), 500.f, 6000.f, 50.f, 0 },
						{ TEXT("freinage_marche_cm_s2"), TEXT("Freinage (cm/s²)"), 500.f, 6000.f, 50.f, 0 },
					} },
				{ TEXT("Vue et corps"),
					{
						{ TEXT("hauteur_yeux_cm"), TEXT("Hauteur des yeux (cm)"), 100.f, 190.f, 1.f, 0 },
						{ TEXT("champ_vision_deg"), TEXT("Champ de vision (°)"), 70.f, 120.f, 1.f, 0 },
						{ TEXT("rayon_capsule_cm"), TEXT("Rayon du corps (cm)"), 20.f, 50.f, 1.f, 0 },
						{ TEXT("demi_hauteur_capsule_cm"), TEXT("Demi-hauteur du corps (cm)"), 60.f, 110.f, 1.f, 0 },
					} },
				{ TEXT("Touche E et voitures"),
					{
						{ TEXT("distance_interaction_cm"), TEXT("Portée de E (cm)"), 100.f, 400.f, 5.f, 0 },
						{ TEXT("cone_interaction_deg"), TEXT("Cône du regard pour E (°)"), 10.f, 90.f, 1.f, 0 },
						{ TEXT("duree_vol_voiture_s"), TEXT("Durée du vol d'une voiture (s)"), 0.2f, 6.f, 0.1f, 1 },
						{ TEXT("vitesse_sortie_normale_kmh"), TEXT("Sortie normale sous (km/h)"), 5.f, 60.f, 1.f, 0 },
						{ TEXT("distance_sortie_cm"), TEXT("Distance de sortie (cm)"), 40.f, 200.f, 5.f, 0 },
						{ TEXT("sante_perdue_saut"), TEXT("Santé perdue en sautant"), 0.f, 50.f, 1.f, 0 },
						{ TEXT("saut_voiture_part_vitesse_pct"), TEXT("Saut : part de la vitesse (%)"), 0.f, 100.f, 1.f, 0 },
						{ TEXT("saut_voiture_lateral_cm_s"), TEXT("Saut : vers l'extérieur (cm/s)"), 0.f, 800.f, 10.f, 0 },
						{ TEXT("saut_voiture_vertical_cm_s"), TEXT("Saut : vers le haut (cm/s)"), 0.f, 600.f, 10.f, 0 },
					} },
				{ TEXT("Portes"),
					{
						{ TEXT("porte_angle_deg"), TEXT("Angle d'ouverture (°)"), 30.f, 170.f, 1.f, 0 },
						{ TEXT("porte_duree_s"), TEXT("Durée d'ouverture (s)"), 0.1f, 2.f, 0.05f, 2 },
					} },
			};
			return Liste;
		}

		virtual const TArray<FHotPointInterrupteurReglage>& Interrupteurs() const override
		{
			static const TArray<FHotPointInterrupteurReglage> Aucun;
			return Aucun;
		}

		virtual float Lire(FName Colonne) const override
		{
			const AHotPointPersonnage* P = Personnage.Get();
			return P ? LireColonne(P->GetLigne(), Colonne) : 0.f;
		}

		virtual void Ecrire(FName Colonne, float Valeur) override
		{
			if (AHotPointPersonnage* P = Personnage.Get())
			{
				FHotPointLigneJoueur Ligne = P->GetLigne();
				if (EcrireColonne(Ligne, Colonne, Valeur))
				{
					P->AppliquerLigne(Ligne);
				}
			}
		}

		virtual bool Enregistrer(FString& Message) override
		{
			const AHotPointPersonnage* P = Personnage.Get();
			if (!P)
			{
				return false;
			}
			FString Erreur;
			if (HotPointTableJoueur::Enregistrer(P->GetLigne(), Erreur))
			{
				Message = TEXT("Enregistré : la ligne JOUEUR est dans Data/Joueur.csv");
				return true;
			}
			Message = Erreur;
			return false;
		}

		virtual bool Annuler(FString& Message) override
		{
			AHotPointPersonnage* P = Personnage.Get();
			FHotPointLigneJoueur Enregistree;
			if (P && HotPointTableJoueur::Trouver(Enregistree))
			{
				P->AppliquerLigne(Enregistree);
				Message = TEXT("Retour à la dernière version enregistrée");
				return true;
			}
			Message = TEXT("Ligne introuvable dans Data/Joueur.csv");
			return false;
		}

	private:
		TWeakObjectPtr<AHotPointPersonnage> Personnage;
	};
}

/** Le panneau : un titre, des lectures en direct, (le curseur principal), les interrupteurs, les curseurs, les boutons */
class SHotPointPanneauReglage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHotPointPanneauReglage) {}
		SLATE_ARGUMENT(TWeakPtr<FHotPointPanneauReglage>, Gestionnaire)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		const TWeakPtr<FHotPointPanneauReglage> G = Args._Gestionnaire;
		const TSharedPtr<FHotPointPanneauReglage> Panneau = G.Pin();
		const IHotPointSourceReglage* Source = Panneau.IsValid() ? Panneau->GetSource() : nullptr;
		const FSlateFontInfo Police = FCoreStyle::GetDefaultFontStyle("Regular", 10);
		const FSlateFontInfo PoliceTitre = FCoreStyle::GetDefaultFontStyle("Bold", 13);
		const FSlateFontInfo PoliceGroupe = FCoreStyle::GetDefaultFontStyle("Bold", 11);

		TSharedRef<SVerticalBox> Lignes = SNew(SVerticalBox);

		// ---- Curseur principal et réglages tout faits (la conduite) ----
		if (Source && Source->ADesStyles())
		{
			Lignes->AddSlot().AutoHeight().Padding(0, 8, 0, 2)
			[
				SNew(STextBlock).Font(PoliceGroupe).ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.3f)).Text(FText::FromString(TEXT("Style : Adhérence  <->  Dérapage")))
			];
			Lignes->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(LargeurLibelle)
					[
						SNew(STextBlock).Font(Police).Text(FText::FromString(TEXT("0 = The Crew   ...   100 = Need for Speed")))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SSlider)
					.Value_Lambda([G]() { const TSharedPtr<FHotPointPanneauReglage> P = G.Pin(); return P.IsValid() ? FMath::Clamp(P->Lire(TEXT("style_derapage")) / 100.f, 0.f, 1.f) : 0.f; })
					.StepSize(0.01f)
					.OnValueChanged_Lambda([G](float V) { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->DefinirStyle(V * 100.f); } })
					.OnMouseCaptureEnd_Lambda([]() { RendreLeClavierAuJeu(); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
				[
					SNew(SBox).WidthOverride(LargeurValeur)
					[
						SNew(STextBlock).Font(Police).Text_Lambda([G]() { const TSharedPtr<FHotPointPanneauReglage> P = G.Pin(); return FText::FromString(P.IsValid() ? FString::Printf(TEXT("%.0f"), P->Lire(TEXT("style_derapage"))) : FString()); })
					]
				]
			];

			Lignes->AddSlot().AutoHeight().Padding(0, 2, 0, 6)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 4, 0)
				[
					SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("The Crew")))
					.OnClicked_Lambda([G]() { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->AppliquerReglage(TEXT("THE_CREW")); } RendreLeClavierAuJeu(); return FReply::Handled(); })
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 4, 0)
				[
					SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Entre les deux")))
					.OnClicked_Lambda([G]() { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->AppliquerReglage(TEXT("ENTRE_LES_DEUX")); } RendreLeClavierAuJeu(); return FReply::Handled(); })
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Need for Speed")))
					.OnClicked_Lambda([G]() { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->AppliquerReglage(TEXT("NEED_FOR_SPEED")); } RendreLeClavierAuJeu(); return FReply::Handled(); })
				]
			];
		}

		// ---- Interrupteurs, puis un curseur par colonne, par groupe ----
		if (Source)
		{
			for (const FHotPointInterrupteurReglage& Interrupteur : Source->Interrupteurs())
			{
				const FName Nom = Interrupteur.Nom;
				Lignes->AddSlot().AutoHeight().Padding(0, 1)
				[
					SNew(SCheckBox)
					.IsChecked_Lambda([G, Nom]() { const TSharedPtr<FHotPointPanneauReglage> P = G.Pin(); return (P.IsValid() && P->Lire(Nom) > 0.5f) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
					.OnCheckStateChanged_Lambda([G, Nom](ECheckBoxState Etat) { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->Ecrire(Nom, Etat == ECheckBoxState::Checked ? 1.f : 0.f); } RendreLeClavierAuJeu(); })
					[
						SNew(STextBlock).Font(Police).Text(FText::FromString(Interrupteur.Libelle))
					]
				];
			}

			for (const FHotPointGroupeReglage& Groupe : Source->Groupes())
			{
				Lignes->AddSlot().AutoHeight().Padding(0, 10, 0, 2)
				[
					SNew(STextBlock).Font(PoliceGroupe).ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.3f)).Text(FText::FromString(Groupe.Titre))
				];
				for (const FHotPointColonneReglage& Colonne : Groupe.Colonnes)
				{
					const FName Nom = Colonne.Nom;
					const float Min = Colonne.Min;
					const float Max = Colonne.Max;
					const int32 Decimales = Colonne.Decimales;
					Lignes->AddSlot().AutoHeight().Padding(0, 1)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SBox).WidthOverride(LargeurLibelle)
							[
								SNew(STextBlock).Font(Police).Text(FText::FromString(Colonne.Libelle))
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(SSlider)
							.Value_Lambda([G, Nom, Min, Max]() { const TSharedPtr<FHotPointPanneauReglage> P = G.Pin(); return P.IsValid() ? FMath::Clamp((P->Lire(Nom) - Min) / (Max - Min), 0.f, 1.f) : 0.f; })
							.StepSize(Colonne.Pas / (Max - Min))
							.OnValueChanged_Lambda([G, Nom, Min, Max](float V) { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->Ecrire(Nom, Min + V * (Max - Min)); } })
							.OnMouseCaptureEnd_Lambda([]() { RendreLeClavierAuJeu(); })
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
						[
							SNew(SBox).WidthOverride(LargeurValeur)
							[
								SNew(STextBlock).Font(Police).Text_Lambda([G, Nom, Decimales]() { const TSharedPtr<FHotPointPanneauReglage> P = G.Pin(); return FText::FromString(P.IsValid() ? FString::Printf(TEXT("%.*f"), Decimales, P->Lire(Nom)) : FString()); })
							]
						]
					];
				}
			}
		}

		ChildSlot
		[
			SNew(SBox).WidthOverride(LargeurPanneau).Padding(8)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.82f)).Padding(10)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Font(PoliceTitre).Text_Lambda([G]()
						{
							const TSharedPtr<FHotPointPanneauReglage> P = G.Pin();
							const IHotPointSourceReglage* S = P.IsValid() ? P->GetSource() : nullptr;
							return FText::FromString(S ? S->Titre() : FString());
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 4)
					[
						SNew(STextBlock).Font(Police).ColorAndOpacity(FLinearColor(0.5f, 1.f, 0.6f)).Text_Lambda([G]()
						{
							const TSharedPtr<FHotPointPanneauReglage> P = G.Pin();
							const IHotPointSourceReglage* S = P.IsValid() ? P->GetSource() : nullptr;
							return FText::FromString(S ? S->Lecture() : FString());
						})
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SNew(SBox).MaxDesiredHeight(560.f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								Lignes
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 4, 0)
						[
							SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Enregistrer")))
							.OnClicked_Lambda([G]() { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->Enregistrer(); } RendreLeClavierAuJeu(); return FReply::Handled(); })
						]
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							SNew(SButton).HAlign(HAlign_Center).Text(FText::FromString(TEXT("Annuler")))
							.OnClicked_Lambda([G]() { if (const TSharedPtr<FHotPointPanneauReglage> P = G.Pin()) { P->Annuler(); } RendreLeClavierAuJeu(); return FReply::Handled(); })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
					[
						SNew(STextBlock).Font(Police).AutoWrapText(true).ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.3f)).Text_Lambda([G]()
						{
							const TSharedPtr<FHotPointPanneauReglage> P = G.Pin();
							return FText::FromString(P.IsValid() ? P->GetMessage() : FString());
						})
					]
				]
			]
		];
	}
};

// ============================================================================================================

TSharedPtr<IHotPointSourceReglage> FHotPointPanneauReglage::CreerSourcePied(AHotPointPersonnage* Personnage)
{
	return Personnage ? MakeShared<FSourcePied>(Personnage) : TSharedPtr<IHotPointSourceReglage>();
}

void FHotPointPanneauReglage::ConstruireContenu()
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	Contenu = SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Top)
	[
		SNew(SHotPointPanneauReglage).Gestionnaire(AsShared())
	];
	GEngine->GameViewport->AddViewportWidgetContent(Contenu.ToSharedRef(), 1000);
}

void FHotPointPanneauReglage::RetirerContenu()
{
	if (Contenu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Contenu.ToSharedRef());
	}
	Contenu.Reset();
}

void FHotPointPanneauReglage::Ouvrir(APlayerController* Controleur, TSharedPtr<IHotPointSourceReglage> NouvelleSource)
{
	if (EstOuvert() || !Controleur || !NouvelleSource.IsValid() || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized())
	{
		return;
	}

	Source = NouvelleSource;
	Message.Reset();
	ConstruireContenu();

	// la souris sert aux curseurs ; le clavier reste à la conduite
	Controleur->bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Controleur->SetInputMode(Mode);
	RendreLeClavierAuJeu();
}

void FHotPointPanneauReglage::Fermer(APlayerController* Controleur)
{
	if (!EstOuvert())
	{
		return;
	}
	RetirerContenu();

	if (Controleur)
	{
		Controleur->bShowMouseCursor = false;
		Controleur->SetInputMode(FInputModeGameOnly());
	}
}

void FHotPointPanneauReglage::ChangerSource(TSharedPtr<IHotPointSourceReglage> NouvelleSource)
{
	Source = NouvelleSource;
	Message.Reset();
	if (EstOuvert())
	{
		// les curseurs ne sont pas les mêmes à pied et en voiture : le panneau est reconstruit
		RetirerContenu();
		ConstruireContenu();
	}
}

float FHotPointPanneauReglage::Lire(FName Colonne) const
{
	return Source.IsValid() ? Source->Lire(Colonne) : 0.f;
}

void FHotPointPanneauReglage::Ecrire(FName Colonne, float Valeur)
{
	if (Source.IsValid())
	{
		Source->Ecrire(Colonne, Valeur);
		Message.Reset();
	}
}

void FHotPointPanneauReglage::DefinirStyle(float Style)
{
	if (Source.IsValid() && Source->ADesStyles())
	{
		Source->DefinirStyle(Style);
		Message.Reset();
	}
}

void FHotPointPanneauReglage::AppliquerReglage(FName NomReglage)
{
	if (Source.IsValid() && Source->ADesStyles())
	{
		Source->AppliquerReglage(NomReglage, Message);
	}
}

void FHotPointPanneauReglage::Enregistrer()
{
	if (Source.IsValid())
	{
		Source->Enregistrer(Message);
	}
}

void FHotPointPanneauReglage::Annuler()
{
	if (Source.IsValid())
	{
		Source->Annuler(Message);
	}
}

#endif // !UE_BUILD_SHIPPING
