// Le sous-système des commerces : voir HotPointCommerces.h

#include "Ville/Commerces/HotPointCommerces.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Engine/Engine.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Data/HotPointHorloge.h"
#include "VilleNeuve/HotPointCiel.h"
#include "Ville/Banque/HotPointBanque.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

// la moyenne d'images/s tenue par le moteur (UnrealEngine.cpp), pour la mesure des lanceurs
extern ENGINE_API float GAverageFPS;
// S11 (civils) : les clients PNJ au comptoir ; la foule n'existe pas encore dans toutes les versions du code (enregistrée à part)
#if __has_include("PNJ/HotPointFoule.h")
#include "PNJ/HotPointFoule.h"
#define HOTPOINT_S13_AVEC_FOULE 1
#else
#define HOTPOINT_S13_AVEC_FOULE 0
#endif

namespace
{
	/** S'abonne aux clients au comptoir de la foule, si elle a cet événement (S11, 11/11) */
	template <typename TFoule>
	void AbonnerClients(TFoule* Foule, UHotPointCommerces* Commerces)
	{
		if constexpr (requires(TFoule* F) { F->OnClientAuComptoir; })
		{
			if (Foule)
			{
				Foule->OnClientAuComptoir.AddWeakLambda(Commerces, [Commerces](auto* Client, FName NomLieu, float DureeS)
				{
					Commerces->ClientAuComptoir(Client, NomLieu, DureeS);
				});
			}
		}
	}
}

UHotPointCommerces* UHotPointCommerces::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointCommerces>() : nullptr;
}

bool UHotPointCommerces::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointCommerces::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);

	// l'horloge : le ciel de la ville neuve, s'il y en a un (toutes les machines : les panneaux d'horaires la lisent aussi)
	// (le ciel peut naître après nous : cherché à la première lecture, puis gardé ; sans ciel, l'heure reste inconnue)
	if (UHotPointHorloge* Horloge = Monde.GetSubsystem<UHotPointHorloge>())
	{
		bool bCiel = false;
		for (TActorIterator<AHotPointCiel> It(&Monde); It; ++It)
		{
			bCiel = true;
			break;
		}
		if (bCiel || Monde.GetMapName().Contains(TEXT("VilleNeuve")))
		{
			TSharedRef<TWeakObjectPtr<AHotPointCiel>> Garde = MakeShared<TWeakObjectPtr<AHotPointCiel>>();
			TWeakObjectPtr<UWorld> MondeFaible(&Monde);
			Horloge->DefinirSource([Garde, MondeFaible]()
			{
				if (!Garde->IsValid() && MondeFaible.IsValid())
				{
					for (TActorIterator<AHotPointCiel> It(MondeFaible.Get()); It; ++It)
					{
						*Garde = *It;
						break;
					}
				}
				return Garde->IsValid() ? (*Garde)->HeureActuelle() : 12.f;
			});
		}
	}

	if (bPoses || Monde.GetNetMode() == NM_Client)
	{
		return;
	}
	bPoses = true;
#if HOTPOINT_S13_AVEC_FOULE
	AbonnerClients(UHotPointFoule::Get(this), this);
#endif
	if (const UHotPointLieux* Lieux = UHotPointLieux::Get(&Monde))
	{
		for (AHotPointLieu* Lieu : Lieux->GetLieux())
		{
			PoserPour(Lieu);
			PoserBanque(Lieu);
		}
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Commerces : %d posés, banques : %d, sur %s"), Commerces.Num(), Banques.Num(), *Monde.GetMapName());
	// lanceurs du créateur : « ?Lieu=ARMURERIE_1 » pose le premier joueur devant ce lieu (dans la rue, face à la façade)
	if (const TCHAR* Option = Monde.URL.GetOption(TEXT("Lieu="), nullptr))
	{
		LieuDeDepart = FName(Option);
		FinPoseJoueurS = Monde.GetTimeSeconds() + 60.0;
		Monde.GetTimerManager().SetTimer(MinuteriePose, this, &UHotPointCommerces::PoserJoueurDevantLieu, 0.5f, true);
		bPhotosLieu = Monde.URL.HasOption(TEXT("PhotosLieu"));
	}
}

AHotPointCommerce* UHotPointCommerces::CommerceDe(const AHotPointLieu* Lieu) const
{
	for (AHotPointCommerce* Commerce : Commerces)
	{
		if (Commerce && Commerce->GetLieu() == Lieu)
		{
			return Commerce;
		}
	}
	return nullptr;
}

AHotPointCommerce* UHotPointCommerces::PoserPour(AHotPointLieu* Lieu)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client || !Lieu || !Lieu->EstPoseConnue() || CommerceDe(Lieu))
	{
		return nullptr;
	}
	const FName Type = Lieu->GetPose().Ligne.type;
	if (!HotPointVilleTables::EstTypeCommerce(Type))
	{
		return nullptr;
	}
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointCommerce* Commerce = Monde->SpawnActor<AHotPointCommerce>(AHotPointCommerce::StaticClass(), Lieu->GetPose().Repere, Parametres);
	if (Commerce)
	{
		Commerce->Initialiser(Lieu, Type);
		Commerces.Add(Commerce);
	}
	return Commerce;
}

AHotPointBanque* UHotPointCommerces::PoserBanque(AHotPointLieu* Lieu)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client || !Lieu || !Lieu->EstPoseConnue())
	{
		return nullptr;
	}
	FHotPointLigneBanque Ligne;
	if (!HotPointVilleTables::TrouverBanque(Lieu->GetNomLieu(), Ligne) && !HotPointVilleTables::TrouverBanque(Lieu->GetPose().Ligne.type, Ligne))
	{
		return nullptr;
	}
	for (AHotPointBanque* Banque : Banques)
	{
		if (Banque && Banque->GetLieu() == Lieu)
		{
			return nullptr;
		}
	}
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointBanque* Banque = Monde->SpawnActor<AHotPointBanque>(AHotPointBanque::StaticClass(), Lieu->GetPose().Repere, Parametres);
	if (Banque)
	{
		Banque->Initialiser(Lieu);
		Banques.Add(Banque);
	}
	return Banque;
}

void UHotPointCommerces::ClientAuComptoir(AActor* Client, FName NomLieu, float DureeS)
{
	if (!Client || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	// le commerce du lieu, ou le guichet de la banque dont le guichetier est le plus proche du client
	AHotPointCommerce* Choisi = nullptr;
	float Meilleure = TNumericLimits<float>::Max();
	auto Considerer = [&](AHotPointCommerce* C)
	{
		if (C && C->GetLieu() && C->GetLieu()->GetNomLieu() == NomLieu && C->GetEmploye())
		{
			const float D = FVector::DistSquared(C->GetEmploye()->GetActorLocation(), Client->GetActorLocation());
			if (D < Meilleure) { Meilleure = D; Choisi = C; }
		}
	};
	for (AHotPointCommerce* C : Commerces) { Considerer(C); }
	for (AHotPointBanque* B : Banques)
	{
		if (B) { for (AHotPointCommerce* G : B->GetGuichets()) { Considerer(G); } }
	}
	if (Choisi)
	{
		Choisi->ServeurClientAuComptoir(Client, DureeS);
	}
}

void UHotPointCommerces::PoserJoueurDevantLieu()
{
	UWorld* Monde = GetWorld();
	const UHotPointLieux* Lieux = Monde ? UHotPointLieux::Get(Monde) : nullptr;
	if (!Monde || bJoueurPose || Monde->GetTimeSeconds() > FinPoseJoueurS)
	{
		if (Monde)
		{
			Monde->GetTimerManager().ClearTimer(MinuteriePose);
			// jamais de joueur figé : sans sol trouvé à temps, il retombe dans le mouvement normal
			APlayerController* J = Monde->GetFirstPlayerController();
			ACharacter* P = J ? Cast<ACharacter>(J->GetPawn()) : nullptr;
			if (P && P->GetCharacterMovement() && P->GetCharacterMovement()->MovementMode == MOVE_None)
			{
				P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			}
		}
		return;
	}
	const AHotPointLieu* Lieu = nullptr;
	for (const AHotPointLieu* L : Lieux ? Lieux->GetLieux() : TArray<TObjectPtr<AHotPointLieu>>())
	{
		Lieu = (L && L->GetNomLieu() == LieuDeDepart) ? L : Lieu;
	}
	APlayerController* Joueur = Monde->GetFirstPlayerController();
	ACharacter* Perso = Joueur ? Cast<ACharacter>(Joueur->GetPawn()) : nullptr;
	if (!Lieu || !Lieu->EstPoseConnue() || !Perso)
	{
		return;
	}
	// 3 m devant la façade (+x du lot), au milieu ; on attend que le sol soit chargé (cellules du monde) avant de lâcher le joueur
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	const FVector Devant = Pose.Repere.TransformPosition(FVector(Pose.TailleCm.X * 0.5f + 300.f, 0.f, 0.f));
	FHitResult Sol;
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointPoseJoueur), false, Perso);
	const bool bSol = Monde->LineTraceSingleByChannel(Sol, Devant + FVector(0.f, 0.f, 400.f), Devant - FVector(0.f, 0.f, 600.f), ECC_Visibility, Requete);
	const float DemiHauteur = Perso->GetCapsuleComponent() ? Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Place = (bSol ? Sol.ImpactPoint : Devant) + FVector(0.f, 0.f, DemiHauteur + 5.f);
	const FRotator Regard = (Pose.Repere.GetLocation() - Devant).GetSafeNormal2D().Rotation();
	Perso->SetActorLocationAndRotation(Place, Regard, false, nullptr, ETeleportType::TeleportPhysics);
	Joueur->SetControlRotation(Regard);
	if (UCharacterMovementComponent* Mouvement = Perso->GetCharacterMovement())
	{
		Mouvement->Velocity = FVector::ZeroVector;
		Mouvement->SetMovementMode(bSol ? MOVE_Walking : MOVE_None);
	}
	bJoueurPose = bSol;
	if (bJoueurPose && bPhotosLieu)
	{
		Monde->GetTimerManager().SetTimer(MinuteriePhotos, this, &UHotPointCommerces::PhotoSuivante, 8.f, true);
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Départ devant %s : %s"), *LieuDeDepart.ToString(), bSol ? TEXT("posé") : TEXT("sol pas encore chargé, on attend"));
}

void UHotPointCommerces::PhotoSuivante()
{
	UWorld* Monde = GetWorld();
	const UHotPointLieux* Lieux = Monde ? UHotPointLieux::Get(Monde) : nullptr;
	APlayerController* Joueur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	ACharacter* Perso = Joueur ? Cast<ACharacter>(Joueur->GetPawn()) : nullptr;
	const AHotPointLieu* Lieu = nullptr;
	for (const AHotPointLieu* L : Lieux ? Lieux->GetLieux() : TArray<TObjectPtr<AHotPointLieu>>())
	{
		Lieu = (L && L->GetNomLieu() == LieuDeDepart) ? L : Lieu;
	}
	if (!Monde || !Perso || !Lieu || !GEngine)
	{
		return;
	}
	const FString Dossier = FPaths::ProjectSavedDir() / TEXT("Claude/S13/photos_lanceur");
	const TCHAR* Noms[] = { TEXT("1_rue"), TEXT("2_entree"), TEXT("3_fond") };
	if (PhotoLieu >= 3)
	{
		Monde->GetTimerManager().ClearTimer(MinuteriePhotos);
		GEngine->Exec(Monde, TEXT("QUIT"));
		return;
	}
	// la capture de ce que voit le joueur maintenant, puis le joueur est posé pour la suivante (elle part 8 s plus tard)
	// par le contrôleur du joueur : la commande arrive à la fenêtre de jeu (GEngine->Exec ne prend pas HighResShot, essai du 13/11)
	Joueur->ConsoleCommand(FString::Printf(TEXT("HighResShot 1600x900 filename=\"%s/%s.png\""), *FPaths::ConvertRelativePathToFull(Dossier), Noms[PhotoLieu]));
	// la mesure d'images/s du lieu (moyenne du moteur, UnrealEngine.cpp) : ce que le joueur a vu pendant les 8 s avant la capture
	UE_LOG(LogHotPointVille, Log, TEXT("Photo du lanceur : %s ; %.0f images/s (moyenne du moteur)"), Noms[PhotoLieu], GAverageFPS);
	++PhotoLieu;
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	const FVector T = Pose.TailleCm;
	const FVector Places[] = { FVector(T.X * 0.25f, -T.Y * 0.15f, 0.f), FVector(-T.X * 0.05f, -T.Y * 0.2f, 0.f) };
	const FVector Vers[] = { FVector(-T.X * 0.1f, T.Y * 0.4f, 140.f), FVector(-T.X * 0.45f, T.Y * 0.1f, 120.f) };
	if (PhotoLieu <= 2)
	{
		const FVector Ici = Pose.Repere.TransformPosition(Places[PhotoLieu - 1]);
		const FVector Cible = Pose.Repere.TransformPosition(Vers[PhotoLieu - 1]);
		const float DemiHauteur = Perso->GetCapsuleComponent() ? Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
		Perso->SetActorLocation(Ici + FVector(0.f, 0.f, DemiHauteur + 5.f), false, nullptr, ETeleportType::TeleportPhysics);
		Joueur->SetControlRotation((Cible - (Ici + FVector(0.f, 0.f, 160.f))).Rotation());
	}
}
