// L'écran du salon : voir HotPointEcranSalon.h

#include "Salon/HotPointEcranSalon.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Salon/HotPointBoutique.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedPtr<FHotPointEcranSalon> TL1Ecran;

	FSlateFontInfo TL1Police(int32 Taille, bool bGras = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bGras ? "Bold" : "Regular", Taille);
	}

	uint32 TL1Signature(const UHotPointSalon* S)
	{
		if (!S)
		{
			return 0;
		}
		uint32 H = HashCombine(GetTypeHash(S->GetArgentSale()), GetTypeHash(S->GetArgentPropre()));
		H = HashCombine(H, GetTypeHash(S->GetNiveau(false) * 131 + S->GetNiveau(true)));
		for (const FHotPointStock& L : S->GetReserve())
		{
			H = HashCombine(H, HashCombine(GetTypeHash(L.Article), GetTypeHash(L.Quantite * 2 + (L.bAbimee ? 1 : 0))));
		}
		return H;
	}

	FAutoConsoleCommandWithWorld TL1CommandeEcran(TEXT("HotPoint.Salon.Ecran"), TEXT("Ouvre ou ferme l'écran du salon (boutique, réserve, choix, lancer)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde) { FHotPointEcranSalon::Basculer(Monde); }));
}

void FHotPointEcranSalon::Basculer(UWorld* Monde)
{
	if (TL1Ecran.IsValid())
	{
		TL1Ecran->Fermer();
		TL1Ecran.Reset();
		return;
	}
	APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	TL1Ecran = MakeShared<FHotPointEcranSalon>();
	TL1Ecran->Ouvrir(PC);
}

bool FHotPointEcranSalon::EstOuvert()
{
	return TL1Ecran.IsValid();
}

UHotPointSalon* FHotPointEcranSalon::Salon() const
{
	return UHotPointSalon::De(Controleur.Get());
}

void FHotPointEcranSalon::Ouvrir(APlayerController* NouveauControleur)
{
	Controleur = NouveauControleur;
	if (!GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized() || !NouveauControleur)
	{
		return;
	}
	if (const UHotPointSalon* S = Salon())
	{
		Brouillon = S->GetChoix();
		bCampPolice = S->EstPolicier();
	}
	Contenu = Construire();
	GEngine->GameViewport->AddViewportWidgetContent(Contenu.ToSharedRef(), 950);
	Reconstruire();
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Contenu);
	NouveauControleur->SetInputMode(Mode);
	NouveauControleur->SetShowMouseCursor(true);
}

void FHotPointEcranSalon::Fermer()
{
	if (Contenu.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Contenu.ToSharedRef());
	}
	Contenu.Reset();
	if (APlayerController* PC = Controleur.Get())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}

TSharedRef<SWidget> FHotPointEcranSalon::Construire()
{
	const TWeakPtr<FHotPointEcranSalon> Faible = AsShared();
	auto Bouton = [](const FText& Texte, TFunction<void()> Action) -> TSharedRef<SWidget>
	{
		return SNew(SButton).OnClicked_Lambda([Action]() { Action(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(Texte).Font(TL1Police(13, true))
			];
	};
	TSharedRef<SBorder> Racine = SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.92f))
		.Padding(FMargin(32.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(TL1Police(26, true)).Text(FText::FromString(TEXT("SALON — boutique, réserve, garage")))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f)
			[
				SNew(STextBlock).Font(TL1Police(15)).Text_Lambda([Faible]()
				{
					const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin();
					const UHotPointSalon* S = Moi.IsValid() ? Moi->Salon() : nullptr;
					if (!S)
					{
						return FText::FromString(TEXT("Profil en cours de chargement…"));
					}
					const bool bPolice = S->EstPolicier();
					return FText::FromString(FString::Printf(TEXT("%s — niveau %d — argent sale %d $ — argent propre %d $ — emporté %d / %d $ %s"),
						bPolice ? TEXT("POLICE") : TEXT("VOLEUR"), S->GetNiveau(bPolice), S->GetArgentSale(), S->GetArgentPropre(),
						S->ValeurChoix(Moi->Brouillon), S->Plafond(), S->EstDepartDemande() ? TEXT("— PRÊT") : TEXT("")));
				})
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
			[
				SNew(STextBlock).Font(TL1Police(14, true)).ColorAndOpacity(FLinearColor(1.f, 0.8f, 0.3f)).Text_Lambda([Faible]()
				{
					const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin();
					const UHotPointSalon* S = Moi.IsValid() ? Moi->Salon() : nullptr;
					return FText::FromString(S ? S->GetMessage() : FString());
				})
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.55f).Padding(0.f, 0.f, 16.f, 0.f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(ListeBoutique, SVerticalBox) ]
				]
				+ SHorizontalBox::Slot().FillWidth(0.45f)
				[
					SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(ListeReserve, SVerticalBox) ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)
				[
					Bouton(FText::FromString(TEXT("Valider le choix")), [Faible]()
					{
						if (const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin()) { if (UHotPointSalon* S = Moi->Salon()) { S->DemanderChoix(Moi->Brouillon); } }
					})
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)
				[
					Bouton(FText::FromString(TEXT("LANCER")), [Faible]()
					{
						if (const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin()) { if (UHotPointSalon* S = Moi->Salon()) { S->DemanderChoix(Moi->Brouillon); S->DemanderLancer(); } }
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Bouton(FText::FromString(TEXT("Fermer")), [Faible]()
					{
						if (Faible.IsValid()) { TL1Ecran->Fermer(); TL1Ecran.Reset(); }
					})
				]
			]
		];
	// les listes suivent la réserve et l'argent reçus du serveur
	TSharedPtr<uint32> Signature = MakeShared<uint32>(0);
	Racine->RegisterActiveTimer(0.4f, FWidgetActiveTimerDelegate::CreateLambda([Faible, Signature](double, float)
	{
		const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin();
		if (!Moi.IsValid())
		{
			return EActiveTimerReturnType::Stop;
		}
		const uint32 Nouvelle = TL1Signature(Moi->Salon());
		if (Nouvelle != *Signature)
		{
			*Signature = Nouvelle;
			Moi->Reconstruire();
		}
		return EActiveTimerReturnType::Continue;
	}));
	return Racine;
}

void FHotPointEcranSalon::Reconstruire()
{
	UHotPointSalon* S = Salon();
	if (!ListeBoutique.IsValid() || !ListeReserve.IsValid())
	{
		return;
	}
	ListeBoutique->ClearChildren();
	ListeReserve->ClearChildren();
	if (!S)
	{
		return;
	}
	const TWeakPtr<FHotPointEcranSalon> Faible = AsShared();
	bCampPolice = S->EstPolicier();
	const int32 Niveau = S->GetNiveau(bCampPolice);
	ListeBoutique->AddSlot().AutoHeight()[ SNew(STextBlock).Font(TL1Police(17, true)).Text(FText::FromString(TEXT("BOUTIQUE"))) ];
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (!A.PourCamp(bCampPolice) || A.bKit)
		{
			continue;
		}
		const bool bVerrouille = Niveau < A.NiveauPour(bCampPolice);
		const bool bSale = A.bSale && !bCampPolice;
		const FName Nom = A.Nom;
		ListeBoutique->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(TL1Police(13)).ColorAndOpacity(bVerrouille ? FLinearColor(1.f, 1.f, 1.f, 0.4f) : FLinearColor::White)
					.Text(FText::FromString(FString::Printf(TEXT("[%s] %s — %d $ %s%s"), *HotPointBoutique::NomCategorie(A.Categorie), *A.NomAffiche, A.Prix,
						bSale ? TEXT("sale") : TEXT("propre"), bVerrouille ? *FString::Printf(TEXT(" — niveau %d"), A.NiveauPour(bCampPolice)) : TEXT(""))))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).IsEnabled(!bVerrouille).OnClicked_Lambda([Faible, Nom]()
				{
					if (const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin()) { if (UHotPointSalon* Sl = Moi->Salon()) { Sl->DemanderAchat(Nom); } }
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(TL1Police(12, true)).Text(FText::FromString(TEXT("Acheter")))
				]
			]
		];
	}

	// réserve, garage et choix : chaque ligne propose ce qu'on peut en faire
	ListeReserve->AddSlot().AutoHeight()[ SNew(STextBlock).Font(TL1Police(17, true)).Text(FText::FromString(TEXT("RÉSERVE ET GARAGE"))) ];
	TArray<FHotPointStock> Lignes = S->GetReserve();
	if (const FHotPointArticle* Depart = HotPointBoutique::VoitureDeDepart(bCampPolice))
	{
		FHotPointStock Kit;
		Kit.Article = Depart->Nom;
		Kit.Quantite = 1;
		Lignes.Insert(Kit, 0);
	}
	for (const FHotPointStock& L : Lignes)
	{
		const FHotPointArticle* A = HotPointBoutique::Trouver(L.Article);
		if (!A)
		{
			continue;
		}
		const FName Nom = A->Nom;
		const EHotPointCategorieArticle Categorie = A->Categorie;
		const bool bAbimee = L.bAbimee;
		auto EstChoisi = [this, Nom, Categorie]()
		{
			switch (Categorie)
			{
			case EHotPointCategorieArticle::Arme: return Brouillon.Arme == Nom;
			case EHotPointCategorieArticle::Gilet: return Brouillon.Gilet == Nom;
			case EHotPointCategorieArticle::Voiture: return Brouillon.Voiture == Nom || (Brouillon.Voiture.IsNone() && HotPointBoutique::Trouver(Nom)->bKit);
			default:
				for (const FHotPointStock& O : Brouillon.Objets) { if (O.Article == Nom) { return O.Quantite > 0; } }
				return Nom == TEXT("PLAQUE_RENFORCEE") && Brouillon.Plaques > 0;
			}
		};
		ListeReserve->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(TL1Police(13)).Text_Lambda([this, A, L, EstChoisi]()
				{
					return FText::FromString(FString::Printf(TEXT("%s %s ×%d%s"), EstChoisi() ? TEXT("●") : TEXT("○"), *A->NomAffiche, L.Quantite,
						L.bAbimee ? TEXT(" — à remettre en état") : TEXT("")));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).OnClicked_Lambda([Faible, Nom, Categorie, bAbimee]()
				{
					const TSharedPtr<FHotPointEcranSalon> Moi = Faible.Pin();
					UHotPointSalon* Sl = Moi.IsValid() ? Moi->Salon() : nullptr;
					if (!Sl)
					{
						return FReply::Handled();
					}
					if (bAbimee)
					{
						Sl->DemanderRemiseEnEtat(Nom);
						return FReply::Handled();
					}
					FHotPointChoixSalon& B = Moi->Brouillon;
					switch (Categorie)
					{
					case EHotPointCategorieArticle::Arme: B.Arme = B.Arme == Nom ? NAME_None : Nom; break;
					case EHotPointCategorieArticle::Gilet: B.Gilet = B.Gilet == Nom ? NAME_None : Nom; break;
					case EHotPointCategorieArticle::Voiture: B.Voiture = Nom; break;
					case EHotPointCategorieArticle::Accessoire: break; // T16 : il se monte à l'atelier, il ne se met pas dans le sac
					default:
						if (Nom == TEXT("PLAQUE_RENFORCEE"))
						{
							B.Plaques = (B.Plaques + 1) % (Sl->Possede(Nom) + 1);
							break;
						}
						{
							FHotPointStock* Ligne = B.Objets.FindByPredicate([Nom](const FHotPointStock& O) { return O.Article == Nom; });
							if (!Ligne)
							{
								FHotPointStock Nouvelle;
								Nouvelle.Article = Nom;
								Ligne = &B.Objets.Add_GetRef(Nouvelle);
							}
							Ligne->Quantite = (Ligne->Quantite + 1) % (Sl->Possede(Nom) + 1);
						}
						break;
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(TL1Police(12, true)).Text(FText::FromString(bAbimee ? TEXT("Remettre en état") : TEXT("Emporter")))
				]
			]
		];
	}
}
