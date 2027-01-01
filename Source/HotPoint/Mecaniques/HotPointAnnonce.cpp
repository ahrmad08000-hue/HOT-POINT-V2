#include "Mecaniques/HotPointAnnonce.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "HotPoint.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointContact.h"
#include "Weapons/HotPointGrenades.h"

namespace
{
#if !UE_BUILD_SHIPPING
	// Preuve locale sans dégâts ni cible, uniquement dans le profil de contrôle.
	FAutoConsoleCommandWithWorldAndArgs MontrerAnnonce(TEXT("HotPoint.T119.Geste"), TEXT("Séance locale des annonces T119"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* W)
	{
		if (!W || W->GetNetMode() != NM_Standalone || !FParse::Param(FCommandLine::Get(), TEXT("EssaiT119"))
			|| Args.Num() != 1 || !W->GetFirstPlayerController()) return;
		APawn* P = W->GetFirstPlayerController()->GetPawn();
		const FName Geste(*Args[0]);
		const bool bAccepte = UHotPointAnnonceAttaque::Preparer(P, Geste, []{});
		UE_LOG(LogHotPoint, Display, TEXT("T119 témoin %s accepté=%d"), *Geste.ToString(), bAccepte);
	}));
#endif
	double HeureAnnonce(const UWorld* W)
	{
		const AGameStateBase* GS = W->GetGameState();
		return GS ? GS->GetServerWorldTimeSeconds() : W->GetTimeSeconds();
	}

	bool PeutPreparer(const APawn* P)
	{
		return IsValid(P) && !HotPointActeur::Neutralise(P) && !HotPointActeur::EnVoiture(P)
			&& !UHotPointContact::EstEtourdi(P) && !UHotPointGrenades::EstEtourdi(P);
	}

	FString CheminAnnonce(const FString& Paquet)
	{
		return Paquet + TEXT(".") + FPaths::GetCleanFilename(Paquet);
	}
}

EHotPointPhaseAttaque FHotPointTempsAttaque::Phase(int64 AgeMs) const
{
	if (AgeMs < PreparationMs) return EHotPointPhaseAttaque::Preparation;
	if (AgeMs < PreparationMs + FrappeMs) return EHotPointPhaseAttaque::Frappe;
	if (AgeMs < PreparationMs + FrappeMs + ReposMs) return EHotPointPhaseAttaque::Repos;
	return EHotPointPhaseAttaque::Libre;
}

const FHotPointTempsAttaque* UHotPointAnnonceAttaque::Regle(FName Geste)
{
	static const TMap<FName, FHotPointTempsAttaque> Regles = []()
	{
		TMap<FName, FHotPointTempsAttaque> R;
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/Mecaniques/Annonces.csv"), Csv);
		for (const auto& C : Csv)
		{
			const FName Nom(*C.FindRef(TEXT("Name")));
			FHotPointTempsAttaque L;
			L.PreparationMs = FCString::Atoi(*C.FindRef(TEXT("preparation_ms")));
			L.FrappeMs = FCString::Atoi(*C.FindRef(TEXT("frappe_ms")));
			L.ReposMs = FCString::Atoi(*C.FindRef(TEXT("repos_ms")));
			L.Pose = C.FindRef(TEXT("pose"));
			L.Son = C.FindRef(TEXT("son"));
			L.Animation = C.FindRef(TEXT("animation"));
			L.Bruit = C.FindRef(TEXT("bruit"));
			L.Volume = FCString::Atof(*C.FindRef(TEXT("volume")));
			L.Hauteur = FCString::Atof(*C.FindRef(TEXT("hauteur")));
			if (Nom.IsNone() || R.Contains(Nom) || L.PreparationMs <= 0 || L.FrappeMs <= 0 || L.ReposMs <= 0)
			{
				UE_LOG(LogHotPoint, Error, TEXT("T119 règle invalide %s"), *Nom.ToString());
				continue;
			}
			R.Add(Nom, MoveTemp(L));
		}
		return R;
	}();
	return Regles.Find(Geste);
}

UHotPointAnnonceAttaque::UHotPointAnnonceAttaque()
{
	SetIsReplicatedByDefault(true);
}

void UHotPointAnnonceAttaque::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointAnnonceAttaque, Signal);
}

EHotPointPhaseAttaque UHotPointAnnonceAttaque::Phase(const AActor* Auteur)
{
	const auto* A = Auteur ? Auteur->FindComponentByClass<UHotPointAnnonceAttaque>() : nullptr;
	const auto* L = A ? Regle(A->Signal.Geste) : nullptr;
	return L && A->GetWorld() ? L->Phase(FMath::FloorToInt64((HeureAnnonce(A->GetWorld()) - A->Signal.Debut) * 1000.))
		: EHotPointPhaseAttaque::Libre;
}

bool UHotPointAnnonceAttaque::Preparer(AActor* Auteur, FName Geste, TFunction<void()> Impact)
{
	if (!IsValid(Auteur) || !Auteur->HasAuthority() || !Auteur->GetWorld() || !Impact
		|| Phase(Auteur) != EHotPointPhaseAttaque::Libre || !PeutPreparer(Cast<APawn>(Auteur))) return false;
	const auto* L = Regle(Geste);
	if (!L || L->Animation.IsEmpty() || L->Bruit.IsEmpty()) return false;
	auto* A = Auteur->FindComponentByClass<UHotPointAnnonceAttaque>();
	if (!A)
	{
		A = NewObject<UHotPointAnnonceAttaque>(Auteur);
		A->RegisterComponent();
	}
	A->Signal.Geste = Geste;
	A->Signal.Debut = HeureAnnonce(Auteur->GetWorld());
	A->EnAttente = MoveTemp(Impact);
	Auteur->ForceNetUpdate();
	Auteur->GetWorldTimerManager().SetTimer(A->Minuteur, A, &UHotPointAnnonceAttaque::Frapper, L->PreparationMs / 1000.f, false);
	if (Auteur->GetNetMode() != NM_DedicatedServer) A->Montrer();
	return true;
}

void UHotPointAnnonceAttaque::Annuler(AActor* Auteur)
{
	// Une feinte consomme tout le cycle. Garder l'heure initiale pour les autres joueurs.
	if (IsValid(Auteur) && Auteur->HasAuthority())
	{
		if (auto* A = Auteur->FindComponentByClass<UHotPointAnnonceAttaque>())
		{
			Auteur->GetWorldTimerManager().ClearTimer(A->Minuteur);
			A->EnAttente = nullptr;
		}
	}
}

void UHotPointAnnonceAttaque::EndPlay(const EEndPlayReason::Type Raison)
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(Minuteur);
	EnAttente = nullptr;
	Super::EndPlay(Raison);
}

void UHotPointAnnonceAttaque::Frapper()
{
	if (!EnAttente || !GetOwner() || !GetOwner()->HasAuthority()) return;
	const auto Etape = Phase(GetOwner());
	if (Etape == EHotPointPhaseAttaque::Preparation)
	{
		// L'horloge des minuteurs peut précéder celle du monde d'une image.
		Minuteur = GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UHotPointAnnonceAttaque::Frapper);
		return;
	}
	auto Impact = MoveTemp(EnAttente);
	if (Etape == EHotPointPhaseAttaque::Frappe && PeutPreparer(Cast<APawn>(GetOwner()))) Impact();
}

void UHotPointAnnonceAttaque::Montrer()
{
	if (Phase(GetOwner()) != EHotPointPhaseAttaque::Preparation) return;
	JouerSignal(Cast<ACharacter>(GetOwner()), Signal.Geste, FMath::Max(0.f, float(HeureAnnonce(GetWorld()) - Signal.Debut)));
}

void UHotPointAnnonceAttaque::JouerSignal(ACharacter* P, FName Geste, float Age)
{
	const auto* L = Regle(Geste);
	if (!P || !L || L->Animation.IsEmpty() || L->Bruit.IsEmpty() || P->GetNetMode() == NM_DedicatedServer) return;
	const float Reste = L->PreparationMs / 1000.f - Age;
	if (Reste <= 0.f) return;
	USoundBase* Son = LoadObject<USoundBase>(nullptr, *CheminAnnonce(L->Bruit));
	USoundAttenuation* Portee = LoadObject<USoundAttenuation>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Lyra_Content/Audio/AttenuationPresets/ATT_Foley.ATT_Foley"));
	if (Son && Portee) UGameplayStatics::PlaySoundAtLocation(P, Son, P->GetActorLocation(), L->Volume, L->Hauteur, 0.f, Portee);
	// Les commerçants et vigiles jouent déjà un geste d'état sur leur squelette.
	if (P->GetMesh() && P->GetMesh()->GetAnimationMode() == EAnimationMode::AnimationSingleNode) return;
	UAnimInstance* Instance = P->GetMesh() ? P->GetMesh()->GetAnimInstance() : nullptr;
	if (!Instance) return;
	UAnimSequenceBase* Pose = LoadObject<UAnimSequenceBase>(nullptr, *CheminAnnonce(L->Animation));
	if (!Pose || Pose->GetPlayLength() <= 0.f) return;
	const auto* FPS = Cast<AHotPointJoueurFPS>(P);
	const FName Couche = FPS && !FPS->CorpsLibreFPS() && FPS->CaseFPS() < 0 ? TEXT("UpperBody") : TEXT("DefaultSlot");
	// La clé de contact est dans la séquence Blender. Sauter le temps déjà écoulé sur le serveur.
	const float Duree = (L->PreparationMs + L->FrappeMs + L->ReposMs) / 1000.f;
	const float Allure = Pose->GetPlayLength() / Duree;
	UHotPointContact* Contact = UHotPointContact::De(P);
	// Les bras de vue et le montage du corps ne doivent jamais apparaître ensemble devant l'œil.
	const bool bBrasSeuls = Contact && FPS && FPS->IsLocallyControlled() && FPS->CaseFPS() < 0 && HotPointReglages::VuePremierePersonne();
	if (FPS) FPS->RelierGestesFPS(FPS->CaseFPS() >= 0);
	UAnimMontage* M = bBrasSeuls ? nullptr : Instance->PlaySlotAnimationAsDynamicMontage(Pose, Couche, Reste * .15f,
		L->ReposMs / 5000.f, Allure, 1, -1.f, Age * Allure);
	if (Contact) Contact->SuivreAnnonce(Geste, Pose, M, Age, Duree);
	if (M)
	{
		if (auto* Anim = Instance->GetActiveInstanceForMontage(M)) Anim->PushDisableRootMotion();
	}
	UE_LOG(LogHotPoint, Display, TEXT("T119 %s sur %s, geste=%d bruit=%d"), *Geste.ToString(), *P->GetName(), M != nullptr || bBrasSeuls, Son && Portee);
}
