// Le contrôleur du joueur : voir HotPointControleurJoueur.h

#include "Player/HotPointControleurJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "UI/HotPointMessageInteraction.h"
#include "UI/HotPointPanneauReglage.h"
#include "Vehicles/Effets/HotPointTurboEcran.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Components/InputComponent.h"

void AHotPointControleurJoueur::SetupInputComponent()
{
	Super::SetupInputComponent();

#if !UE_BUILD_SHIPPING
	if (IsLocalPlayerController() && InputComponent)
	{
		InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &AHotPointControleurJoueur::BasculerPanneauReglage);
	}
#endif
}

void AHotPointControleurJoueur::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		MessageInteraction = MakeShared<FHotPointMessageInteraction>();
		MessageInteraction->Creer();
		// la caméra de la voiture : elle ne fait rien tant que le joueur n'est pas au volant
		UHotPointCameraVoiture::Assurer(this);
		// le turbo à l'écran (tremblement, lignes de vitesse) : rien tant que le turbo de sa voiture ne pousse pas
		UHotPointTurboEcran::Assurer(this);
	}
}

void AHotPointControleurJoueur::Tick(float Delta)
{
	Super::Tick(Delta);

	if (!MessageInteraction.IsValid())
	{
		return;
	}
	// à pied : ce que ferait E sur la chose regardée ; au volant : E descend
	if (const AHotPointPersonnage* APied = Cast<AHotPointPersonnage>(GetPawn()))
	{
		const FHotPointInfoInteraction& Info = APied->GetInfoCible();
		if (Info.bDisponible)
		{
			MessageInteraction->Afficher(Info.Message, APied->GetProgressionMaintien());
			return;
		}
	}
	else if (const AHotPointVoiture* Auto = Cast<AHotPointVoiture>(GetPawn()); Auto && Auto->GetVitesseSolKmh() < 12.f && Auto->GetSaisie01() <= 0.1f)
	{
		// (08.15 : coincé par la police, la barre de la saisie prend cette place)
		MessageInteraction->Afficher(FText::FromString(TEXT("E — Descendre")), -1.f);
		return;
	}
	MessageInteraction->Masquer();
}

void AHotPointControleurJoueur::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

#if !UE_BUILD_SHIPPING
	// le panneau règle le joueur à pied seulement : au volant, il se ferme
	if (Panneau.IsValid() && Panneau->EstOuvert())
	{
		AHotPointPersonnage* Personnage = Cast<AHotPointPersonnage>(InPawn);
		if (Personnage)
		{
			Panneau->ChangerSource(FHotPointPanneauReglage::CreerSourcePied(Personnage));
		}
		else
		{
			Panneau->Fermer(this);
		}
	}
#endif
}

void AHotPointControleurJoueur::EndPlay(const EEndPlayReason::Type RaisonFin)
{
	if (MessageInteraction.IsValid())
	{
		MessageInteraction->Retirer();
		MessageInteraction.Reset();
	}

#if !UE_BUILD_SHIPPING
	if (Panneau.IsValid())
	{
		Panneau->Fermer(nullptr);
		Panneau.Reset();
	}
#endif
	Super::EndPlay(RaisonFin);
}

void AHotPointControleurJoueur::BasculerPanneauReglage()
{
#if !UE_BUILD_SHIPPING
	AHotPointPersonnage* Personnage = Cast<AHotPointPersonnage>(GetPawn());
	if (!Panneau.IsValid())
	{
		Panneau = MakeShared<FHotPointPanneauReglage>();
	}
	if (Panneau->EstOuvert())
	{
		Panneau->Fermer(this);
	}
	else if (Personnage)
	{
		Panneau->Ouvrir(this, FHotPointPanneauReglage::CreerSourcePied(Personnage));
	}
#endif
}
