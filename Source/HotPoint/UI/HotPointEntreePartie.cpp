#include "UI/HotPointEntreePartie.h"

#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MoviePlayer.h"
#include "ShaderPipelineCache.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SLeafWidget.h"
#include "Salon/HotPointLobby.h"
#include "UI/HotPointRevelation.h"

namespace HotPointEntree
{
	static constexpr double DureeAstuceS = 8.0;
	static constexpr double FonduS = 0.5;
	static constexpr double SeuilS = 25.0;
	static constexpr double AbandonS = 90.0;

	static TArray<FString> Champs(const FString& Ligne)
	{
		TArray<FString> R;
		FString C;
		bool bGuillemets = false;
		for (int32 I = 0; I < Ligne.Len(); ++I)
		{
			const TCHAR X = Ligne[I];
			if (X == TEXT('"'))
			{
				if (bGuillemets && I + 1 < Ligne.Len() && Ligne[I + 1] == TEXT('"'))
				{
					C.AppendChar(TEXT('"'));
					++I;
				}
				else
				{
					bGuillemets = !bGuillemets;
				}
			}
			else if (X == TEXT(',') && !bGuillemets)
			{
				R.Add(C);
				C.Reset();
			}
			else
			{
				C.AppendChar(X);
			}
		}
		R.Add(C);
		return R;
	}

	TArray<FAstuce> LireAstuces()
	{
		TArray<FAstuce> R;
		TArray<FString> Lignes;
		const FString Chemin = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Interface/Astuces.csv"));
		if (!FFileHelper::LoadFileToStringArray(Lignes, *Chemin))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : %s ne se lit pas"), *Chemin);
			return R;
		}
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			const TArray<FString> C = Champs(Lignes[I].TrimStartAndEnd());
			if (C.Num() < 3 || C[2].IsEmpty())
			{
				continue;
			}
			FAstuce A;
			A.Cle = FName(*C[0]);
			A.Camp = C[1] == TEXT("VOLEUR") ? ECamp::Voleur : (C[1] == TEXT("POLICE") ? ECamp::Police : ECamp::Inconnu);
			A.Texte = C[2];
			TArray<FString> Noms;
			if (C.IsValidIndex(3)) { C[3].ParseIntoArray(Noms, TEXT(";")); }
			for (const FString& N : Noms) { A.Erreurs.Add(FName(*N)); }
			R.Add(A);
		}
		return R;
	}

	int32 ChoisirAstuce(const TArray<FAstuce>& Astuces, ECamp Camp, int32 Precedente, FRandomStream& Hasard)
	{
		TArray<int32> Possibles;
		for (int32 I = 0; I < Astuces.Num(); ++I)
		{
			if (I != Precedente && (Astuces[I].Camp == ECamp::Inconnu || Astuces[I].Camp == Camp))
			{
				Possibles.Add(I);
			}
		}
		return Possibles.Num() ? Possibles[Hasard.RandHelper(Possibles.Num())] : INDEX_NONE;
	}

	int32 AstuceDErreur(const TArray<FAstuce>& Astuces, FName Erreur)
	{
		return Astuces.IndexOfByPredicate([Erreur](const FAstuce& A) { return A.Erreurs.Contains(Erreur); });
	}

	static const TCHAR* NomCamp(ECamp C) { return C == ECamp::Voleur ? TEXT("VOLEUR") : (C == ECamp::Police ? TEXT("POLICE") : TEXT("inconnu")); }

	static TSharedPtr<FSlateDynamicImageBrush> Image(const TCHAR* Nom, const FVector2f& Taille)
	{
		const FString Chemin = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Images"), Nom));
		if (!FPaths::FileExists(Chemin))
		{
			return nullptr;
		}
		return MakeShared<FSlateDynamicImageBrush>(FName(*Chemin), FVector2D(Taille));
	}

	const FLinearColor Or = FLinearColor::FromSRGBColor(FColor(232, 181, 58));

	/** Le dessin : image du camp en travelling, titre, astuce dans la bande du bas, trois cases d'étapes */
	class SEcran : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEcran) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, TSharedPtr<FEtat> InEtat) { Etat = InEtat; }

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Sortie, int32 Couche,
			const FWidgetStyle&, bool) const override
		{
			if (!Etat.IsValid())
			{
				return Couche;
			}
			const double Ici = FPlatformTime::Seconds();
			int32 Etape;
			FHotPointPreparationGraphique File;
			ECamp Camp;
			FString Astuce;
			float A;
			TSharedPtr<FSlateDynamicImageBrush> Fond;
			FVector2f TailleImage;
			{
				FScopeLock L(&Etat->Verrou);
				// l'astuce : une toutes les 8 s, jamais deux fois de suite (le créneau compte depuis le début du chargement)
				const int64 Creneau = static_cast<int64>((Ici - Etat->Debut) / DureeAstuceS);
				const bool bHorsCamp = Etat->Astuce != INDEX_NONE && Etat->Astuces.IsValidIndex(Etat->Astuce)
					&& Etat->Astuces[Etat->Astuce].Camp != ECamp::Inconnu && Etat->Astuces[Etat->Astuce].Camp != Etat->Camp;
				// T91 : les trois premières parties, une seule astuce ; un policier garde les siennes
				const bool bFixe = Etat->AstuceFixe != INDEX_NONE && Etat->Camp != ECamp::Police;
				if (bFixe ? Etat->Astuce != Etat->AstuceFixe : (Creneau != Etat->Creneau || Etat->Astuce == INDEX_NONE || bHorsCamp))
				{
					Etat->Creneau = Creneau;
					Etat->Astuce = bFixe ? Etat->AstuceFixe : ChoisirAstuce(Etat->Astuces, Etat->Camp, Etat->Astuce, Etat->Hasard);
					if (Etat->Astuces.IsValidIndex(Etat->Astuce))
					{
						UE_LOG(LogHotPoint, Display, TEXT("ENTREE : astuce %s (camp %s) a %.1f s"), *Etat->Astuces[Etat->Astuce].Cle.ToString(), NomCamp(Etat->Camp), Ici - Etat->Debut);
					}
				}
				Etape = Etat->Etape;
				File = Etat->Preparation;
				Camp = Etat->Camp;
				Astuce = Etat->Astuces.IsValidIndex(Etat->Astuce) ? Etat->Astuces[Etat->Astuce].Texte : FString();
				A = Etat->Opacite;
				const TArray<TSharedPtr<FSlateDynamicImageBrush>>& Liste = Camp == ECamp::Voleur ? Etat->ImagesVoleur : Etat->ImagesPolice;
				Fond = Camp != ECamp::Inconnu && Liste.Num() ? Liste[Etat->ImageCamp % Liste.Num()] : Etat->ImageTitre;
				TailleImage = Etat->TailleImage;
			}
			const FVector2f T = FVector2f(Geo.GetLocalSize());
			const float S = T.Y / 1080.f;
			const FLinearColor Blanc(1.f, 1.f, 1.f, A);
			Boite(Sortie, Geo, Couche, 0.f, 0.f, T.X, T.Y, FLinearColor(0.02f, 0.02f, 0.025f, A));
			if (Fond.IsValid())
			{
				const float Temps = static_cast<float>(Ici - GStartTime);
				const float Couvre = FMath::Max(T.X / TailleImage.X, T.Y / TailleImage.Y);
				const float Zoom = 1.08f + 0.04f * FMath::Sin(Temps * UE_TWO_PI / 46.f);
				const FVector2f Taille = TailleImage * Couvre * Zoom;
				const FVector2f Marge = Taille - T;
				const float Gx = 0.5f + 0.4f * FMath::Sin(Temps * UE_TWO_PI / 70.f);
				const float Gy = 0.5f + 0.3f * FMath::Cos(Temps * UE_TWO_PI / 90.f);
				FSlateDrawElement::MakeBox(Sortie, Couche + 1, Geo.ToPaintGeometry(Taille, FSlateLayoutTransform(FVector2f(-Marge.X * Gx, -Marge.Y * Gy))), Fond.Get(),
					ESlateDrawEffect::None, Blanc);
			}
			TArray<FSlateGradientStop> Voile;
			Voile.Add(FSlateGradientStop(FVector2f(0.f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.55f * A)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.22f), FLinearColor(0.f, 0.f, 0.f, 0.f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y * 0.55f), FLinearColor(0.f, 0.f, 0.f, 0.f)));
			Voile.Add(FSlateGradientStop(FVector2f(0.f, T.Y), FLinearColor(0.f, 0.f, 0.f, 0.85f * A)));
			FSlateDrawElement::MakeGradient(Sortie, Couche + 2, Geo.ToPaintGeometry(), Voile, Orient_Horizontal);

			// en haut à gauche : le titre et le camp
			const float X0 = 80.f * S;
			Texte(Sortie, Geo, Couche + 3, TEXT("POINT CHAUD"), 54.f * S, TEXT("BoldItalic"), Blanc, X0, 60.f * S);
			Boite(Sortie, Geo, Couche + 3, X0, 124.f * S, 220.f * S, 5.f * S, Or * FLinearColor(1.f, 1.f, 1.f, A));
			const TCHAR* Sous = Camp == ECamp::Voleur ? TEXT("ENTRÉE EN PARTIE · VOLEURS") : (Camp == ECamp::Police ? TEXT("ENTRÉE EN PARTIE · POLICE") : TEXT("ENTRÉE EN PARTIE"));
			Texte(Sortie, Geo, Couche + 3, Sous, 24.f * S, TEXT("Bold"), Or * FLinearColor(1.f, 1.f, 1.f, A), X0, 140.f * S);

			// la bande du bas : l'astuce sur un panneau noir translucide
			const float Yb = T.Y - 250.f * S;
			Boite(Sortie, Geo, Couche + 3, X0, Yb, T.X - 2.f * X0, 104.f * S, FLinearColor(0.f, 0.f, 0.f, 0.62f * A), 10.f * S);
			Boite(Sortie, Geo, Couche + 4, X0, Yb, 6.f * S, 104.f * S, Or * FLinearColor(1.f, 1.f, 1.f, A));
			Texte(Sortie, Geo, Couche + 4, TEXT("ASTUCE"), 20.f * S, TEXT("Bold"), Or * FLinearColor(1.f, 1.f, 1.f, A), X0 + 30.f * S, Yb + 14.f * S);
			Texte(Sortie, Geo, Couche + 4, Astuce, 30.f * S, TEXT("Regular"), Blanc, X0 + 30.f * S, Yb + 46.f * S);

			// les trois étapes vraies (P2) : faite = or plein, en cours = or qui pulse, à venir = gris
			static const TCHAR* Noms[3] = { TEXT("CARTE"), TEXT("JOUEURS"), TEXT("DÉPART") };
			const float Lc = 240.f * S, Hc = 8.f * S, Ec = 24.f * S;
			const float Xc = (T.X - (3.f * Lc + 2.f * Ec)) * 0.5f, Yc = T.Y - 100.f * S;
			const float Pulse = 0.45f + 0.55f * (0.5f + 0.5f * FMath::Sin(static_cast<float>(Ici) * 5.f));
			for (int32 I = 0; I < 3; ++I)
			{
				const float X = Xc + I * (Lc + Ec);
				const FLinearColor C = I < Etape ? Or : (I == Etape ? Or * FLinearColor(1.f, 1.f, 1.f, Pulse) : FLinearColor(1.f, 1.f, 1.f, 0.22f));
				Boite(Sortie, Geo, Couche + 4, X, Yc, Lc, Hc, C * FLinearColor(1.f, 1.f, 1.f, A), Hc * 0.5f);
				const FLinearColor Ct = I <= Etape ? Blanc : FLinearColor(1.f, 1.f, 1.f, 0.45f * A);
				Texte(Sortie, Geo, Couche + 4, Noms[I], 20.f * S, TEXT("Bold"), Ct, X, Yc + 18.f * S);
			}
			if (File.Pic && Etape < 3)
			{
				const FString Libelle = FString::Printf(TEXT("PRÉPARATION GRAPHIQUE  ·  %u EN ATTENTE"), File.Restants);
				Texte(Sortie, Geo, Couche + 4, Libelle, 20.f*S, TEXT("Bold"), Blanc, X0, Yb-57.f*S);
				Boite(Sortie, Geo, Couche + 4, X0, Yb-24.f*S, T.X-2*X0, 5.f*S, FLinearColor(1.f,1.f,1.f,.22f*A));
				Boite(Sortie, Geo, Couche + 5, X0, Yb-24.f*S, (T.X-2*X0)*File.Progression(), 5.f*S, Or.CopyWithNewOpacity(A));
			}
			return Couche + 6;
		}

	private:
		static void Boite(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, float X, float Y, float L, float H, const FLinearColor& C, float Rayon = 0.f)
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, Rayon);
			FSlateDrawElement::MakeBox(Sortie, Couche, Geo.ToPaintGeometry(FVector2f(L, H), FSlateLayoutTransform(FVector2f(X, Y))), &Pinceau, ESlateDrawEffect::None, C);
		}

		static void Texte(FSlateWindowElementList& Sortie, const FGeometry& Geo, int32 Couche, const FString& T, float HauteurPx, const FName Graisse,
			const FLinearColor& C, float X, float Y)
		{
			if (T.IsEmpty())
			{
				return;
			}
			const FSlateFontInfo P = FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(6, FMath::RoundToInt(HauteurPx * 0.75f)));
			const FVector2f M = FVector2f(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, P));
			FSlateDrawElement::MakeText(Sortie, Couche, Geo.ToPaintGeometry(M, FSlateLayoutTransform(FVector2f(X, Y))), T, P, ESlateDrawEffect::None, C);
		}

		TSharedPtr<FEtat> Etat;
	};

	static FAutoConsoleCommandWithWorldAndArgs CmdMontrer(TEXT("HotPoint.Entree.Montrer"),
		TEXT("Montre l'écran d'entrée en partie (07.24) posé sur la vue pendant N secondes (défaut 10) : capture de l'écran"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UGameInstance* GI = Monde ? Monde->GetGameInstance() : nullptr;
			if (UHotPointEntreePartie* E = GI ? GI->GetSubsystem<UHotPointEntreePartie>() : nullptr)
			{
				E->Montrer(Args.Num() ? FCString::Atof(*Args[0]) : 10.f);
			}
		}));
}


bool UHotPointEntreePartie::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && FApp::CanEverRender();
}

void UHotPointEntreePartie::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	HAvant = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &UHotPointEntreePartie::SurAvantCarte);
	HApres = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UHotPointEntreePartie::SurApresCarte);
	Tictac = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHotPointEntreePartie::Tic));
}

void UHotPointEntreePartie::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.Remove(HAvant);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(HApres);
	FTSTicker::GetCoreTicker().RemoveTicker(Tictac);
	Retirer();
	Super::Deinitialize();
}

void UHotPointEntreePartie::Commencer()
{
	Etat = MakeShared<HotPointEntree::FEtat>();
	Etat->Astuces = HotPointEntree::LireAstuces();
	if (const FHotPointDebutant D = FHotPointDebutant::Lire(); D.EstDebutant())
	{
		Etat->AstuceFixe = HotPointEntree::AstuceDErreur(Etat->Astuces, D.Erreur);
		UE_LOG(LogHotPoint, Display, TEXT("ENTREE : debutant, %d partie(s) finie(s), derniere erreur %s"), D.Finies, *D.Erreur.ToString());
	}
	Etat->Debut = FPlatformTime::Seconds();
	Etat->Hasard.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
	Etat->ImageTitre = HotPointEntree::Image(TEXT("TITRE.png"), Etat->TailleImage);
	for (const TCHAR* N : { TEXT("CHG_VOLEUR_1.png"), TEXT("CHG_VOLEUR_2.png"), TEXT("CHG_VOLEUR_3.png") })
	{
		if (TSharedPtr<FSlateDynamicImageBrush> B = HotPointEntree::Image(N, Etat->TailleImage)) { Etat->ImagesVoleur.Add(B); }
	}
	for (const TCHAR* N : { TEXT("CHG_POLICE_1.png"), TEXT("CHG_POLICE_2.png") })
	{
		if (TSharedPtr<FSlateDynamicImageBrush> B = HotPointEntree::Image(N, Etat->TailleImage)) { Etat->ImagesPolice.Add(B); }
	}
	Etat->ImageCamp = Etat->Hasard.RandHelper(3);
	bActif = true;
	FonduDebut = -1.0;
	UE_LOG(LogHotPoint, Display, TEXT("ENTREE : debut (%d astuces, images voleur %d, police %d) a %.1f s du lancement"), Etat->Astuces.Num(),
		Etat->ImagesVoleur.Num(), Etat->ImagesPolice.Num(), FPlatformTime::Seconds() - GStartTime);
}

TSharedRef<SWidget> UHotPointEntreePartie::NouvelEcran()
{
	return SNew(HotPointEntree::SEcran, Etat);
}

void UHotPointEntreePartie::SurAvantCarte(const FWorldContext& Contexte, const FString& Carte)
{
	if (Contexte.OwningGameInstance != GetGameInstance() || GIsEditor)
	{
		return;
	}
	const bool bReseau = Contexte.PendingNetGame != nullptr;
	if (!bReseau && !bPremierFait)
	{
		return;   // premier chargement du lancement : l'écran du titre le tient (07.24, 1re partie)
	}
	Retirer();
	Commencer();
	UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : chargement de %s (%s)"), *Carte, bReseau ? TEXT("arrivee chez un serveur") : TEXT("changement de carte"));
	if (IsMoviePlayerEnabled() && GetMoviePlayer())
	{
		FLoadingScreenAttributes A;
		A.bAutoCompleteWhenLoadingCompletes = true;
		A.bMoviesAreSkippable = false;
		A.WidgetLoadingScreen = NouvelEcran();
		GetMoviePlayer()->SetupLoadingScreen(A);
	}
	else
	{
		UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : lecteur de chargement du moteur absent : ecran seulement apres la carte"));
	}
}

void UHotPointEntreePartie::SurApresCarte(UWorld* Monde)
{
	const bool bNotre = Monde && Monde->GetGameInstance() == GetGameInstance();
	if (!bNotre)
	{
		return;
	}
	bPremierFait = true;
	if (bActif && !bDemonstration)
	{
		PasserEtape(1);
	}
}

void UHotPointEntreePartie::PasserEtape(int32 Nouvelle)
{
	if (!Etat.IsValid())
	{
		return;
	}
	static const TCHAR* Noms[4] = { TEXT("CARTE"), TEXT("JOUEURS"), TEXT("DEPART"), TEXT("PRET") };
	{
		FScopeLock L(&Etat->Verrou);
		if (Nouvelle <= Etat->Etape)
		{
			return;
		}
		Etat->Etape = Nouvelle;
	}
	UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : etape %s finie a %.1f s du debut du chargement (camp %s)"), Noms[Nouvelle - 1],
		FPlatformTime::Seconds() - Etat->Debut, HotPointEntree::NomCamp(Etat->Camp));
}

void UHotPointEntreePartie::Poser()
{
	UGameViewportClient* Vue = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (Ecran.IsValid() || !Vue || !Etat.IsValid())
	{
		return;
	}
	Ecran = NouvelEcran();
	Vue->AddViewportWidgetContent(Ecran.ToSharedRef(), 200);   // au-dessus de l'interface à pied et du titre (100)
}

void UHotPointEntreePartie::Retirer()
{
	if (Ecran.IsValid())
	{
		if (UGameViewportClient* Vue = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr)
		{
			Vue->RemoveViewportWidgetContent(Ecran.ToSharedRef());
		}
		Ecran.Reset();
	}
	bActif = false;
	bDemonstration = false;
}

void UHotPointEntreePartie::Montrer(float DureeS)
{
	Retirer();
	Commencer();
	bDemonstration = true;
	FinDemonstration = FPlatformTime::Seconds() + FMath::Max(1.f, DureeS);
	{
		FScopeLock L(&Etat->Verrou);
		Etat->Etape = 1;
	}
	Poser();
	UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : ecran montre %.0f s (commande)"), DureeS);
}

bool UHotPointEntreePartie::Tic(float Dt)
{
	if (!bActif || !Etat.IsValid())
	{
		return true;
	}
	const double Ici = FPlatformTime::Seconds();
	UGameInstance* GI = GetGameInstance();
	APlayerController* PC = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	if (Etat->Etape < 3)
	{
		const uint32 Restants = FShaderPipelineCache::NumPrecompilesRemaining();
		FScopeLock L(&Etat->Verrou);
		Etat->Preparation.Relever(Restants);
	}
	// le camp : seulement celui que le serveur a envoyé dans l'état du joueur
	if (AHotPointEtatJoueur* E = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr)
	{
		const HotPointEntree::ECamp C = E->GetEquipe() == EHotPointEquipe::Police ? HotPointEntree::ECamp::Police : (E->GetEquipe() == EHotPointEquipe::Bandit ? HotPointEntree::ECamp::Voleur : HotPointEntree::ECamp::Inconnu);
		bool bChange = false;
		{
			FScopeLock L(&Etat->Verrou);
			bChange = C != Etat->Camp;
			Etat->Camp = C;
		}
		if (bChange)
		{
			UE_LOG(LogHotPoint, Display, TEXT("ENTREE : camp recu du serveur : %s"), HotPointEntree::NomCamp(C));
		}
	}
	if (bDemonstration)
	{
		Poser();
		if (Ici >= FinDemonstration)
		{
			Retirer();
		}
		return true;
	}
	if (Etat->Etape < 1)
	{
		return true;   // la carte se charge encore (le lecteur du moteur dessine)
	}
	Poser();
	if (Etat->Etape == 1 && PC && PC->PlayerState)
	{
		PasserEtape(2);
	}
	// TL3 : au lobby, il n'y a pas de personnage : l'écran de chargement finit quand le lobby est là
	const AHotPointLobbyJoueur* Lobby = PC && !PC->GetPawn() ? AHotPointLobbyJoueur::Local(PC->GetWorld()) : nullptr;
	if (Etat->Etape == 2 && PC && (PC->GetPawn() || (Lobby && Lobby->bAuLobby)))
	{
		{
			FScopeLock L(&Etat->Verrou);
			if (Etat->Preparation.Attendre(Ici) && Ici - Etat->Debut < HotPointEntree::AbandonS) return true;
		}
		PasserEtape(3);
		const double Duree = Ici - Etat->Debut;
		UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : EN JEU a %.1f s du debut du chargement (seuil %.0f s : %s), %.1f s du lancement"), Duree, HotPointEntree::SeuilS,
			Duree <= HotPointEntree::SeuilS ? TEXT("TENU") : TEXT("NON TENU"), Ici - GStartTime);
		FonduDebut = Ici;
	}
	if (FonduDebut > 0.0)
	{
		const float A = 1.f - FMath::Clamp(static_cast<float>((Ici - FonduDebut) / HotPointEntree::FonduS), 0.f, 1.f);
		{
			FScopeLock L(&Etat->Verrou);
			Etat->Opacite = A;
		}
		if (A <= 0.f)
		{
			Retirer();
		}
	}
	else if (Ici - Etat->Debut > HotPointEntree::AbandonS)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("ENTREE : pas pret apres %.0f s : ecran retire"), HotPointEntree::AbandonS);
		Retirer();
	}
	return true;
}
