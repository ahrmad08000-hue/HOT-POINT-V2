// Le carnet d'un joueur : voir HotPointIndicesCarnet.h

#include "Crime/HotPointIndicesCarnet.h"
#include "Crime/HotPointIndicesDonnees.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

AHotPointIndicesCarnet::AHotPointIndicesCarnet()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	bAlwaysRelevant = false;
	SetNetUpdateFrequency(5.f);
	SetReplicatingMovement(false);
}

void AHotPointIndicesCarnet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointIndicesCarnet, Lignes);
	DOREPLIFETIME(AHotPointIndicesCarnet, Dossiers);
}

AHotPointIndicesCarnet* AHotPointIndicesCarnet::De(const APlayerController* Joueur)
{
	if (!Joueur || !Joueur->GetWorld())
	{
		return nullptr;
	}
	for (TActorIterator<AHotPointIndicesCarnet> It(Joueur->GetWorld()); It; ++It)
	{
		if (It->GetOwner() == Joueur && !It->IsActorBeingDestroyed())
		{
			return *It;
		}
	}
	return nullptr;
}

AHotPointIndicesCarnet* AHotPointIndicesCarnet::Ouvrir(APlayerController* Joueur)
{
	AHotPointIndicesCarnet* Carnet = De(Joueur);
	if (!Carnet && Joueur && Joueur->GetWorld())
	{
		FActorSpawnParameters Parametres;
		Parametres.Owner = Joueur;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Carnet = Joueur->GetWorld()->SpawnActor<AHotPointIndicesCarnet>(AHotPointIndicesCarnet::StaticClass(), FTransform::Identity, Parametres);
	}
	return Carnet;
}

void AHotPointIndicesCarnet::PublierDossiers(APlayerController* Joueur, const TArray<FHotPointDossier>& Nouveaux)
{
	AHotPointIndicesCarnet* Carnet = De(Joueur);
	if (!Carnet && !Nouveaux.IsEmpty()) { Carnet = Ouvrir(Joueur); }
	if (Carnet && Carnet->Dossiers != Nouveaux) { Carnet->Dossiers = Nouveaux; }
}

void AHotPointIndicesCarnet::Ecrire(APlayerController* Joueur, const FString& Texte, const FVector& Lieu)
{
	UWorld* Monde = Joueur ? Joueur->GetWorld() : nullptr;
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	AHotPointIndicesCarnet* Carnet = Ouvrir(Joueur);
	if (!Carnet)
	{
		return;
	}
	FHotPointLigneCarnet Ligne;
	Ligne.Texte = Texte;
	Ligne.Lieu = Lieu;
	Ligne.Heure = Monde->GetTimeSeconds();
	Carnet->Lignes.Add(Ligne);
	const int32 Garder = FMath::Max(1, HotPointIndicesDonnees::Reglages().carnet_lignes);
	if (Carnet->Lignes.Num() > Garder)
	{
		Carnet->Lignes.RemoveAt(0, Carnet->Lignes.Num() - Garder);
	}
	Carnet->ForceNetUpdate();
	// l'hôte (serveur d'écoute) lit son propre carnet sans réplication
	if (Joueur->IsLocalController())
	{
		Carnet->OnRep_Lignes();
	}
}

FString AHotPointIndicesCarnet::TexteAffiche(const FHotPointLigneCarnet& Ligne, const FVector& Ici)
{
	const FVector Ecart = FVector(Ligne.Lieu) - Ici;
	const double Distance = Ecart.Size2D() / 100.0;
	if (Distance < 15.0)
	{
		return Ligne.Texte + TEXT(" — ici");
	}
	// nord = +X du monde, est = +Y (même convention que les plaquettes de boussole du ruban)
	static const TCHAR* Directions[] = { TEXT("au nord"), TEXT("au nord-est"), TEXT("à l'est"), TEXT("au sud-est"), TEXT("au sud"),
		TEXT("au sud-ouest"), TEXT("à l'ouest"), TEXT("au nord-ouest") };
	const double Angle = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Ecart.Y, Ecart.X)) + 360.0 + 22.5, 360.0);
	const int32 Secteur = FMath::Clamp(static_cast<int32>(Angle / 45.0), 0, 7);
	return FString::Printf(TEXT("%s — à %.0f m %s"), *Ligne.Texte, FMath::RoundToDouble(Distance / 10.0) * 10.0, Directions[Secteur]);
}

void AHotPointIndicesCarnet::OnRep_Lignes()
{
	ChronoAffichage = 0.f;
	SetActorTickEnabled(true);
	Afficher();
}

void AHotPointIndicesCarnet::CreerAffichage()
{
	if (Liste.IsValid())
	{
		return;
	}
	UWorld* Monde = GetWorld();
	UGameViewportClient* Vue = Monde ? Monde->GetGameViewport() : nullptr;
	if (!Vue)
	{
		return; // pas d'écran (essais sans fenêtre) : le carnet garde ses lignes, rien ne s'affiche
	}
	Contenu = SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 90.f, 24.f, 0.f))
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.55f))
			.Padding(FMargin(10.f, 6.f))
			[
				SAssignNew(Liste, SVerticalBox)
			]
		];
	Vue->AddViewportWidgetContent(Contenu.ToSharedRef(), 5);
}

void AHotPointIndicesCarnet::Afficher()
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Joueur = Cast<APlayerController>(GetOwner());
	if (!Monde || !Joueur || !Joueur->IsLocalController())
	{
		return;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	const double Maintenant = Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
	const float Duree = HotPointIndicesDonnees::Reglages().carnet_affichage_s;
	const FVector Ici = Joueur->GetPawn() ? Joueur->GetPawn()->GetActorLocation() : FVector::ZeroVector;

	TArray<FString> Textes;
	for (const FHotPointLigneCarnet& Ligne : Lignes)
	{
		if (Maintenant - Ligne.Heure <= Duree)
		{
			Textes.Add(TexteAffiche(Ligne, Ici));
		}
	}
	NbAffichees = Textes.Num();
	if (Textes.IsEmpty())
	{
		if (Contenu.IsValid())
		{
			Contenu->SetVisibility(EVisibility::Collapsed);
		}
		SetActorTickEnabled(false);
		return;
	}
	CreerAffichage();
	if (!Liste.IsValid())
	{
		return;
	}
	Contenu->SetVisibility(EVisibility::HitTestInvisible);
	Liste->ClearChildren();
	for (const FString& Texte : Textes)
	{
		Liste->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
		[
			SNew(STextBlock)
			.Text(FText::FromString(Texte))
			.ColorAndOpacity(FLinearColor(1.f, 0.86f, 0.3f))
			.ShadowOffset(FVector2D(1.f, 1.f))
		];
	}
}

void AHotPointIndicesCarnet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// la distance et la direction changent quand on bouge, et les lignes s'effacent : on rafraîchit deux fois par seconde
	ChronoAffichage += DeltaSeconds;
	if (ChronoAffichage >= 0.5f)
	{
		ChronoAffichage = 0.f;
		Afficher();
	}
}

void AHotPointIndicesCarnet::EndPlay(const EEndPlayReason::Type Raison)
{
	if (Contenu.IsValid())
	{
		if (UWorld* Monde = GetWorld())
		{
			if (UGameViewportClient* Vue = Monde->GetGameViewport())
			{
				Vue->RemoveViewportWidgetContent(Contenu.ToSharedRef());
			}
		}
	}
	Contenu.Reset();
	Liste.Reset();
	Super::EndPlay(Raison);
}
