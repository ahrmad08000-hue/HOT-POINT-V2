// Personnalisation des joueurs (TP1) : la vitrine de l'écran de création. Voir HotPointVitrine.h

#include "Personnages/HotPointVitrine.h"
#include "Personnages/HotPointAssemblage.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Distance du personnage du joueur à la vitrine, et de la caméra à la vitrine [cm] */
	constexpr float DistanceVitrine = 250.f;
	constexpr float DistanceCamera = 240.f;
	/** Hauteur de la caméra au-dessus du centre de la vitrine [cm] (vue de face, à hauteur de poitrine) */
	constexpr float HauteurCamera = 25.f;
	/** Rotation lente de la vitrine [degrés par seconde] */
	constexpr float RotationLente = 12.f;
	/** Place libre cherchée devant le joueur [cm] */
	constexpr float PlaceLibre = 310.f;
}

AHotPointVitrine::AHotPointVitrine()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCharacterMovement()->SetComponentTickEnabled(false);
}

AHotPointVitrine* AHotPointVitrine::Ouvrir(APlayerController* InJoueur)
{
	ACharacter* Personnage = InJoueur ? Cast<ACharacter>(InJoueur->GetPawn()) : nullptr;
	UWorld* Monde = InJoueur ? InJoueur->GetWorld() : nullptr;
	if (!Personnage || !Monde)
	{
		return nullptr;
	}

	// une direction avec de la place (devant, à droite, à gauche, derrière), contrôlée à hauteur de poitrine et de genou ;
	// sinon celle qui a le plus de place
	FVector Avant = Personnage->GetActorForwardVector();
	Avant.Z = 0.f;
	Avant = Avant.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Cote = FVector::CrossProduct(FVector::UpVector, Avant);
	const FVector Depart = Personnage->GetActorLocation();
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointVitrine), false, Personnage);
	FVector Devant = Avant;
	float MeilleurePlace = -1.f;
	for (const FVector& Direction : { Avant, Cote, -Cote, -Avant })
	{
		float Place = PlaceLibre;
		for (const float Hauteur : { 40.f, -50.f })
		{
			FHitResult Impact;
			const FVector A = Depart + FVector(0.f, 0.f, Hauteur);
			if (Monde->LineTraceSingleByChannel(Impact, A, A + Direction * PlaceLibre, ECC_Visibility, Requete))
			{
				Place = FMath::Min(Place, Impact.Distance);
			}
		}
		if (Place > MeilleurePlace)
		{
			MeilleurePlace = Place;
			Devant = Direction;
		}
		if (Place >= PlaceLibre)
		{
			break;
		}
	}
	const FVector Position = Depart + Devant * FMath::Clamp(MeilleurePlace - 60.f, 80.f, DistanceVitrine);

	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointVitrine* Vitrine = Monde->SpawnActor<AHotPointVitrine>(Position, (-Devant).Rotation(), Parametres);
	if (!Vitrine)
	{
		return nullptr;
	}
	Vitrine->Joueur = InJoueur;

	// le personnage du joueur, caché chez lui seul (visibilité des composants : rien n'est envoyé aux autres)
	TArray<UPrimitiveComponent*> Composants;
	Personnage->GetComponents<UPrimitiveComponent>(Composants);
	for (UPrimitiveComponent* Composant : Composants)
	{
		if (Composant && !Composant->bHiddenInGame)
		{
			Composant->SetHiddenInGame(true);
			Vitrine->CachesChezMoi.Add(Composant);
		}
	}

	// même mannequin, même animation et même placement que le personnage du joueur
	USkeletalMeshComponent* Source = Personnage->GetMesh();
	USkeletalMeshComponent* Corps = Vitrine->GetMesh();
	Corps->SetSkeletalMeshAsset(Source->GetSkeletalMeshAsset());
	Corps->SetAnimInstanceClass(Source->GetAnimClass());
	Corps->SetRelativeLocationAndRotation(Source->GetRelativeLocation(), Source->GetRelativeRotation());
	Corps->SetOwnerNoSee(false);
	HotPointAssemblage::PreparerMeneur(Vitrine);

	// la caméra, devant la vitrine, qui la regarde
	const FVector Regard = Vitrine->GetActorLocation();
	const FVector PositionCamera = Regard + Vitrine->GetActorForwardVector() * DistanceCamera + FVector(0.f, 0.f, HauteurCamera);
	FActorSpawnParameters ParametresCamera;
	ParametresCamera.ObjectFlags |= RF_Transient;
	ACameraActor* Camera = Monde->SpawnActor<ACameraActor>(PositionCamera, (Regard - PositionCamera).Rotation(), ParametresCamera);
	if (Camera)
	{
		Vitrine->Camera = Camera;
		InJoueur->SetViewTargetWithBlend(Camera, 0.25f);
	}
	return Vitrine;
}

void AHotPointVitrine::Fermer()
{
	for (const TWeakObjectPtr<UPrimitiveComponent>& Composant : CachesChezMoi)
	{
		if (UPrimitiveComponent* C = Composant.Get())
		{
			C->SetHiddenInGame(false);
		}
	}
	CachesChezMoi.Reset();
	if (APlayerController* PC = Joueur.Get())
	{
		if (APawn* Pion = PC->GetPawn())
		{
			PC->SetViewTargetWithBlend(Pion, 0.25f);
		}
	}
	if (ACameraActor* Cam = Camera.Get())
	{
		Cam->Destroy();
	}
	Destroy();
}

int32 AHotPointVitrine::Montrer(const FHotPointApparence& NouvelleApparence)
{
	const bool bMemesPieces = NouvelleApparence.Tenue == Apparence.Tenue && NouvelleApparence.Cheveux == Apparence.Cheveux
		&& NouvelleApparence.Barbe == Apparence.Barbe && HotPointAssemblage::Pieces(this).Num() > 0;
	Apparence = NouvelleApparence;
	if (bMemesPieces)
	{
		// curseur ou pastille : seulement la teinte, la couleur des cheveux et les morphs (le curseur envoie une valeur à chaque mouvement)
		HotPointAssemblage::Ajuster(this, Apparence);
		return HotPointAssemblage::Pieces(this).Num();
	}
	return HotPointAssemblage::Construire(this, Apparence);
}

void AHotPointVitrine::Tourner(float Degres)
{
	AddActorWorldRotation(FRotator(0.f, Degres, 0.f));
}

void AHotPointVitrine::Tick(float Delta)
{
	Super::Tick(Delta);
	Tourner(RotationLente * Delta);
}
