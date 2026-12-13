// Personnalisation des joueurs (TP1) : l'écran de création du personnage. Voir HotPointEcranCreation.h

#include "Personnages/HotPointEcranCreation.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Personnages/HotPointProfilPersonnage.h"
#include "Personnages/HotPointVitrine.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "HotPointEcranCreation"

namespace
{
	// couleurs de l'image du créateur : fond bleu nuit, rouge du bouton Confirmer
	const FLinearColor FondPanneau(0.012f, 0.018f, 0.032f, 0.88f);
	const FLinearColor FondLigne(0.03f, 0.04f, 0.06f, 0.9f);
	const FLinearColor RougeBouton(0.70f, 0.045f, 0.03f, 1.f);
	const FLinearColor GrisTexte(0.75f, 0.78f, 0.82f, 1.f);
}

FText FHotPointEcranCreation::NomLisible(FName Tenue, const FText& Vide)
{
	if (Tenue.IsNone())
	{
		return Vide;
	}
	FString Texte = Tenue.ToString().Replace(TEXT("_"), TEXT(" ")).ToLower();
	if (!Texte.IsEmpty())
	{
		Texte[0] = FChar::ToUpper(Texte[0]);
	}
	return FText::FromString(Texte);
}

AHotPointVitrine* FHotPointEcranCreation::GetVitrine() const
{
	return Vitrine.Get();
}

bool FHotPointEcranCreation::Ouvrir(APlayerController* InJoueur, UHotPointApparenceEtat* InEtat, const FHotPointApparence& Depart)
{
	UWorld* Monde = InJoueur ? InJoueur->GetWorld() : nullptr;
	UGameViewportClient* InFenetre = Monde ? Monde->GetGameViewport() : nullptr;
	if (!InEtat || !InFenetre || !FSlateApplication::IsInitialized())
	{
		return false;
	}
	if (EstOuvert())
	{
		return true;
	}

	AHotPointVitrine* NouvelleVitrine = AHotPointVitrine::Ouvrir(InJoueur);
	if (!NouvelleVitrine)
	{
		return false;
	}
	Joueur = InJoueur;
	Etat = InEtat;
	Vitrine = NouvelleVitrine;
	Fenetre = InFenetre;

	// les tenues permises au camp du joueur (la police porte l'uniforme), dans l'ordre du tableau
	const AHotPointEtatJoueur* EtatJoueur = Cast<AHotPointEtatJoueur>(InEtat->GetOwner());
	const EHotPointEquipe Equipe = EtatJoueur ? EtatJoueur->GetEquipe() : EHotPointEquipe::Bandit;
	TenuesPermises.Reset();
	for (const FHotPointLigneTenue& Tenue : HotPointPersonnages::ToutesLesTenues())
	{
		if (HotPointPersonnages::TenuePermise(Tenue, Equipe))
		{
			TenuesPermises.Add(Tenue.Nom);
		}
	}
	CouleursPeaux.Reset();
	for (const FHotPointLignePeau& Peau : HotPointPersonnages::ToutesLesPeaux())
	{
		CouleursPeaux.Add(FLinearColor(Peau.r, Peau.g, Peau.b, 1.f));
	}
	Coupes = { NAME_None };
	Coupes.Append(HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementCheveux()));
	Barbes = { NAME_None };
	Barbes.Append(HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementBarbe()));
	CouleursCheveux.Reset();
	for (const FHotPointLigneCouleurCheveux& Couleur : HotPointPersonnages::ToutesLesCouleursCheveux())
	{
		CouleursCheveux.Add(FLinearColor(Couleur.r, Couleur.g, Couleur.b, 1.f));
	}
	Choix = HotPointPersonnages::AccorderAuCamp(Depart, Equipe);
	if (Choix.Tenue.IsNone() && TenuesPermises.Num() > 0)
	{
		Choix.Tenue = TenuesPermises[0];
	}
	Montrer();

	Contenu = Construire();
	InFenetre->AddViewportWidgetContent(Contenu.ToSharedRef(), 900);
	InJoueur->bShowMouseCursor = true;
	// pas de focus clavier donné au cadre (il ne peut pas le prendre : erreur de PlayerController) ; la souris fait tout
	FInputModeUIOnly Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InJoueur->SetInputMode(Mode);
	return true;
}

void FHotPointEcranCreation::Fermer()
{
	if (Contenu.IsValid())
	{
		if (UGameViewportClient* F = Fenetre.Get())
		{
			F->RemoveViewportWidgetContent(Contenu.ToSharedRef());
		}
	}
	Contenu.Reset();
	if (AHotPointVitrine* V = Vitrine.Get())
	{
		V->Fermer();
	}
	Vitrine.Reset();
	if (APlayerController* PC = Joueur.Get())
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void FHotPointEcranCreation::Montrer()
{
	if (AHotPointVitrine* V = Vitrine.Get())
	{
		V->Montrer(Choix);
	}
}

void FHotPointEcranCreation::ChangerTenue(int32 Sens)
{
	if (TenuesPermises.Num() == 0)
	{
		return;
	}
	const int32 Actuel = FMath::Max(0, TenuesPermises.IndexOfByKey(Choix.Tenue));
	const int32 Nombre = TenuesPermises.Num();
	Choix.Tenue = TenuesPermises[((Actuel + Sens) % Nombre + Nombre) % Nombre];
	Montrer();
}

void FHotPointEcranCreation::ChoisirPeau(uint8 Peau)
{
	if (Peau < CouleursPeaux.Num())
	{
		Choix.Peau = Peau;
		Montrer();
	}
}

namespace
{
	/** L'élément suivant (+1) ou précédent (-1) d'une liste, en boucle */
	FName Voisin(const TArray<FName>& Liste, FName Actuel, int32 Sens)
	{
		if (Liste.Num() == 0)
		{
			return Actuel;
		}
		const int32 Index = FMath::Max(0, Liste.IndexOfByKey(Actuel));
		const int32 Nombre = Liste.Num();
		return Liste[((Index + Sens) % Nombre + Nombre) % Nombre];
	}
}

void FHotPointEcranCreation::ChangerCheveux(int32 Sens)
{
	Choix.Cheveux = Voisin(Coupes, Choix.Cheveux, Sens);
	Montrer();
}

void FHotPointEcranCreation::ChangerBarbe(int32 Sens)
{
	Choix.Barbe = Voisin(Barbes, Choix.Barbe, Sens);
	Montrer();
}

void FHotPointEcranCreation::ChoisirCouleurCheveux(uint8 Couleur)
{
	if (Couleur < CouleursCheveux.Num())
	{
		Choix.CouleurCheveux = Couleur;
		Montrer();
	}
}

void FHotPointEcranCreation::DefinirCorpulence(float Curseur01)
{
	Choix.Corpulence = HotPointPersonnages::Octet(FMath::Clamp(Curseur01, 0.f, 1.f) * 2.f - 1.f);
	Montrer();
}

void FHotPointEcranCreation::Tourner(float Degres)
{
	if (AHotPointVitrine* V = Vitrine.Get())
	{
		V->Tourner(Degres);
	}
}

void FHotPointEcranCreation::AfficherMessage(const FText& Texte)
{
	Message = Texte;
}

void FHotPointEcranCreation::Confirmer()
{
	if (UHotPointApparenceEtat* E = Etat.Get())
	{
		// enregistré sur ce PC seulement quand le serveur l'a accepté (UHotPointApparenceEtat::OnRep_Choisie)
		E->ServeurChoisir(Choix);
	}
	Message = FText::GetEmpty();
	Fermer();
}

TSharedRef<SWidget> FHotPointEcranCreation::Construire()
{
	const TWeakPtr<FHotPointEcranCreation> Faible = AsShared();
	const FSlateBrush* Blanc = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FSlateFontInfo Titre = FCoreStyle::GetDefaultFontStyle("Bold", 28);
	const FSlateFontInfo Etiquette = FCoreStyle::GetDefaultFontStyle("Bold", 15);
	const FSlateFontInfo Valeur = FCoreStyle::GetDefaultFontStyle("Bold", 18);
	const FSlateFontInfo Petit = FCoreStyle::GetDefaultFontStyle("Regular", 13);

	// un bouton de texte simple
	auto Bouton = [Blanc](const FText& Texte, const FSlateFontInfo& Police, FLinearColor Fond, TFunction<void()> Action) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonColorAndOpacity(Fond)
			.ContentPadding(FMargin(14.f, 6.f))
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([Action]() { Action(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(Texte).Font(Police).ColorAndOpacity(FLinearColor::White)
			];
	};

	// une rangée de pastilles de couleur ; celle choisie a un liseré blanc (peau, couleur des cheveux)
	auto Pastilles = [Faible, Blanc](const TArray<FLinearColor>& Couleurs, TFunction<int32(const FHotPointEcranCreation&)> Choisie,
		TFunction<void(FHotPointEcranCreation&, uint8)> Choisir) -> TSharedRef<SWidget>
	{
		TSharedRef<SHorizontalBox> Rangee = SNew(SHorizontalBox);
		for (int32 Index = 0; Index < Couleurs.Num(); ++Index)
		{
			Rangee->AddSlot().AutoWidth().Padding(3.f)
			[
				SNew(SButton)
					.ButtonColorAndOpacity(FLinearColor::Transparent)
					.ContentPadding(0.f)
					.OnClicked_Lambda([Faible, Index, Choisir]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Choisir(*Moi, static_cast<uint8>(Index)); } return FReply::Handled(); })
					[
						SNew(SBorder).BorderImage(Blanc).Padding(3.f)
							.BorderBackgroundColor_Lambda([Faible, Index, Choisie]()
							{
								const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin();
								return (Moi.IsValid() && Choisie(*Moi) == Index) ? FLinearColor::White : FLinearColor(0.f, 0.f, 0.f, 0.f);
							})
						[
							SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)
							[
								SNew(SBorder).BorderImage(Blanc).BorderBackgroundColor(Couleurs[Index])
							]
						]
					]
			];
		}
		return Rangee;
	};

	// une ligne « < valeur > »
	auto Fleches = [Faible, &Bouton, &Valeur](TFunction<void(FHotPointEcranCreation&, int32)> Changer, TFunction<FText(const FHotPointEcranCreation&)> Texte) -> TSharedRef<SWidget>
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				Bouton(FText::FromString(TEXT("<")), Valeur, FondPanneau, [Faible, Changer]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Changer(*Moi, -1); } })
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(Valeur).ColorAndOpacity(FLinearColor::White)
					.Text_Lambda([Faible, Texte]() { const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin(); return Moi.IsValid() ? Texte(*Moi) : FText::GetEmpty(); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				Bouton(FText::FromString(TEXT(">")), Valeur, FondPanneau, [Faible, Changer]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Changer(*Moi, 1); } })
			];
	};

	auto Ligne = [Blanc, &Etiquette](const FText& Nom, TSharedRef<SWidget> Contenu) -> TSharedRef<SWidget>
	{
		return SNew(SBorder).BorderImage(Blanc).BorderBackgroundColor(FondLigne).Padding(FMargin(16.f, 10.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(STextBlock).Text(Nom).Font(Etiquette).ColorAndOpacity(GrisTexte)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					Contenu
				]
			];
	};

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 48.f, 0.f))
		[
			SNew(SBox).WidthOverride(560.f)
			[
				SNew(SBorder).BorderImage(Blanc).BorderBackgroundColor(FondPanneau).Padding(FMargin(26.f, 22.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[
						SNew(STextBlock).Text(LOCTEXT("Titre", "CHOIX DE PERSONNAGE")).Font(Titre).ColorAndOpacity(FLinearColor::White)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("Tenue", "TENUE"),
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()
							[
								Bouton(FText::FromString(TEXT("<")), Valeur, FondPanneau, [Faible]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->ChangerTenue(-1); } })
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Font(Valeur).ColorAndOpacity(FLinearColor::White)
									.Text_Lambda([Faible]() { const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin(); return Moi.IsValid() ? NomLisible(Moi->Choix.Tenue) : FText::GetEmpty(); })
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								Bouton(FText::FromString(TEXT(">")), Valeur, FondPanneau, [Faible]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->ChangerTenue(1); } })
							])
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("Peau", "PEAU"), Pastilles(CouleursPeaux,
							[](const FHotPointEcranCreation& E) { return static_cast<int32>(E.Choix.Peau); },
							[](FHotPointEcranCreation& E, uint8 I) { E.ChoisirPeau(I); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("Cheveux", "CHEVEUX"), Fleches(
							[](FHotPointEcranCreation& E, int32 Sens) { E.ChangerCheveux(Sens); },
							[](const FHotPointEcranCreation& E) { return NomLisible(E.Choix.Cheveux, LOCTEXT("Rase", "Rasé")); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("Barbe", "BARBE"), Fleches(
							[](FHotPointEcranCreation& E, int32 Sens) { E.ChangerBarbe(Sens); },
							[](const FHotPointEcranCreation& E) { return NomLisible(E.Choix.Barbe, LOCTEXT("SansBarbe", "Sans barbe")); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("CouleurCheveux", "COULEUR DES CHEVEUX"), Pastilles(CouleursCheveux,
							[](const FHotPointEcranCreation& E) { return static_cast<int32>(E.Choix.CouleurCheveux); },
							[](FHotPointEcranCreation& E, uint8 I) { E.ChoisirCouleurCheveux(I); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						Ligne(LOCTEXT("Corpulence", "CORPULENCE"),
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
							[
								SNew(STextBlock).Text(LOCTEXT("Mince", "Mince")).Font(Petit).ColorAndOpacity(GrisTexte)
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
							[
								SNew(SSlider)
									.Value_Lambda([Faible]() { const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin(); return Moi.IsValid() ? (HotPointPersonnages::Curseur(Moi->Choix.Corpulence) + 1.f) * 0.5f : 0.5f; })
									.OnValueChanged_Lambda([Faible](float V) { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->DefinirCorpulence(V); } })
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
							[
								SNew(STextBlock).Text(LOCTEXT("Fort", "Fort")).Font(Petit).ColorAndOpacity(GrisTexte)
							])
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 5.f, 0.f)
						[
							Bouton(LOCTEXT("TournerGauche", "< Tourner"), Petit, FondLigne, [Faible]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->Tourner(-45.f); } })
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).Padding(5.f, 0.f, 0.f, 0.f)
						[
							Bouton(LOCTEXT("TournerDroite", "Tourner >"), Petit, FondLigne, [Faible]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->Tourner(45.f); } })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						SNew(STextBlock).Font(Petit).ColorAndOpacity(FLinearColor(1.f, 0.45f, 0.35f)).AutoWrapText(true)
							.Text_Lambda([Faible]() { const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin(); return Moi.IsValid() ? Moi->Message : FText::GetEmpty(); })
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						Bouton(LOCTEXT("Confirmer", "CONFIRMER  >"), Valeur, RougeBouton, [Faible]() { if (const TSharedPtr<FHotPointEcranCreation> Moi = Faible.Pin()) { Moi->Confirmer(); } })
					]
				]
			]
		];
}

#undef LOCTEXT_NAMESPACE
