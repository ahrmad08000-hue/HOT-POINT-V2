// Les blessés : voir HotPointBlessure.h

#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointSoins.h"
#include "Prison/HotPointLigneArrestation.h"
#include "Prison/HotPointTableArrestation.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Weapons/HotPointSante.h"
// S4 scène de crime (pas encore enregistrée sur la branche le 11/11) : le branchement n'existe que si son en-tête est là
#if __has_include("Crime/HotPointIndices.h")
#include "Crime/HotPointIndices.h"
#define HOTPOINT_BLS_INDICES 1
#else
#define HOTPOINT_BLS_INDICES 0
#endif
#include "HotPoint.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace
{
	const FName BlsCreneau(TEXT("DefaultSlot"));

	/** Les gestes, dans l'ordre de Gestes (copies « _RM » d'IRAP, jouées racine bloquée ; voir HotPointBlessure.h) */
	enum EBls : int32
	{
		Bls_VentreChute, Bls_VentreChuteAdj, Bls_VentreChuteAdj2, Bls_DosChute,
		Bls_VentreATerre, Bls_DosATerre,
		Bls_VentreAvant, Bls_VentreGauche, Bls_VentreDroite,
		Bls_DosArriere2, Bls_DosArriere, Bls_DosGauche, Bls_DosDroite,
		Bls_VentreRelever, Bls_DosRelever, Bls_DosReleverAdj,
		Bls_ReleverAllie, Bls_ReleverDose,
		Bls_Soin, Bls_Soin2,
		Bls_Menotte,
		Bls_NbGestes
	};

	const TCHAR* BlsChemins[Bls_NbGestes] =
	{
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Knocked_RM.Front_Knocked_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Knocked_Adj_RM.Front_Knocked_Adj_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Knocked_Adj_RM1.Front_Knocked_Adj_RM1"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Knocked_RM.Back_Knocked_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Injured_Idle_RM.Front_Injured_Idle_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Injured_Idle_RM.Back_Injured_Idle_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Crawl_Forward_RM.Front_Crawl_Forward_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Crawl_Left_RM.Front_Crawl_Left_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Crawl_Right_RM.Front_Crawl_Right_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Crawl_Backward2_RM.Back_Crawl_Backward2_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Crawl_Backward_RM.Back_Crawl_Backward_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Crawl_Left_RM.Back_Crawl_Left_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Crawl_Right_RM.Back_Crawl_Right_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Front_Revive_RM.Front_Revive_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Revive_RM.Back_Revive_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Back_Revive_Adj_RM.Back_Revive_Adj_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Revive_Normal_RM.Revive_Normal_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/Revive_Injection_RM.Revive_Injection_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/SelfHeal_RM.SelfHeal_RM"),
		TEXT("/Game/Animations/Reciblees/IRAP/SelfHeal2_RM.SelfHeal2_RM"),
		// la pose « à genoux, mains menottées dans le dos » : fabriquée le 11/11 à partir du squelette de Manny (le pack n'en a pas ;
		// Tools/arrestation/pose_menotte.py) ; une animation professionnelle est demandée dans DEMANDES-ASSETS.txt
		TEXT("/Game/Prison/Animations/AS_Menotte_AGenoux.AS_Menotte_AGenoux"),
	};

	/**
	 * Vitesse propre de chaque ramper [cm/s], mesurée sur la racine des copies « _RM » (Saved/Claude/S5/irap_releve.json, 11/11) : la
	 * cadence de lecture = vitesse décidée par le serveur / vitesse propre, pour que les mains et les pieds ne glissent pas au sol
	 */
	float BlsVitessePropre(int32 Geste)
	{
		switch (Geste)
		{
		case Bls_VentreAvant: return 22.75f;
		case Bls_VentreGauche: case Bls_VentreDroite: return 21.9f;
		case Bls_DosArriere2: return 74.7f;
		case Bls_DosArriere: return 12.1f;
		case Bls_DosGauche: case Bls_DosDroite: return 27.f;
		default: return 0.f;
		}
	}

	/**
	 * Se relever : la première partie des gestes IRAP reste couchée (bassin sous 15 cm jusqu'à 1,1 à 2,2 s, relevé du 11/11) ; on commence
	 * juste avant que le corps se soulève, pour que le geste tienne dans blesse_relever_s sans être joué trop vite
	 */
	float BlsDepartRelever(int32 Geste)
	{
		switch (Geste)
		{
		case Bls_VentreRelever: return 0.9f;
		case Bls_DosRelever: return 1.3f;
		case Bls_DosReleverAdj: return 1.3f;
		default: return 0.f;
		}
	}

	/** Depuis les genoux (libéré) : la fin de Back_Revive_Adj, bassin à 41 cm à 3,2 s */
	constexpr float BlsDepartGenoux = 3.0f;

	/** La dose : le geste d'injection (4,3 s) commence par une attente ; on le prend à 1,5 s pour que la piqûre (3,2 s) tombe dans les 2 s */
	constexpr float BlsDepartDose = 1.5f;

	/** Variation à terre, sur le dos : la main presse la blessure (SelfHeal2) toutes les 9 s, après 6 s de repos */
	constexpr double BlsCycleVariationS = 9.0;
	constexpr double BlsDebutVariationS = 6.0;

	/** Menotté à terre : on se redresse à genoux (début du geste de se relever, 1,2 s) avant la pose à genoux */
	constexpr double BlsRedressementS = 1.2;

	UAnimSequenceBase* BlsGeste(const TArray<TObjectPtr<UAnimSequenceBase>>& Gestes, int32 Index)
	{
		return Gestes.IsValidIndex(Index) ? Gestes[Index].Get() : nullptr;
	}

	float BlsDuree(const UAnimSequenceBase* Anim)
	{
		return Anim ? Anim->GetPlayLength() : 0.f;
	}

	USkeletalMeshComponent* BlsMaillage(const AActor* Acteur)
	{
		if (const ACharacter* Perso = Cast<ACharacter>(Acteur))
		{
			return Perso->GetMesh();
		}
		return Acteur ? Acteur->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	}

	/**
	 * 02.6 (30/11 soir) : les animations qui jouent les gestes : celle de la maille du personnage, et celle de toute autre maille animée
	 * pour son compte (le joueur de la base montre un « Body » à part, qui porte l'arme ; une maille qui suit une meneuse est exclue :
	 * elle reprend la pose de la meneuse)
	 */
	void BlsAnimations(const AActor* Acteur, TArray<UAnimInstance*>& Sortie)
	{
		Sortie.Reset();
		if (USkeletalMeshComponent* Principal = BlsMaillage(Acteur))
		{
			if (UAnimInstance* I = Principal->GetAnimInstance())
			{
				Sortie.Add(I);
			}
		}
		if (!Acteur)
		{
			return;
		}
		TInlineComponentArray<USkeletalMeshComponent*> Mailles(Acteur);
		for (USkeletalMeshComponent* M : Mailles)
		{
			UAnimInstance* I = M ? M->GetAnimInstance() : nullptr;
			if (I && !Sortie.Contains(I) && !M->LeaderPoseComponent.IsValid() && M->GetBoneIndex(TEXT("head")) != INDEX_NONE)
			{
				Sortie.Add(I);
			}
		}
	}
}

UHotPointBlessure::UHotPointBlessure()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(true);
}

TArray<FString> UHotPointBlessure::CheminsGestes()
{
	TArray<FString> Chemins;
	for (const TCHAR* Chemin : BlsChemins)
	{
		Chemins.Add(Chemin);
	}
	return Chemins;
}

void UHotPointBlessure::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointBlessure, bSurLeDos);
	DOREPLIFETIME(UHotPointBlessure, DebutChuteS);
	DOREPLIFETIME(UHotPointBlessure, FinRelevementS);
	DOREPLIFETIME(UHotPointBlessure, bRelevementDepuisGenoux);
	DOREPLIFETIME(UHotPointBlessure, DureeRelevementS);
	DOREPLIFETIME(UHotPointBlessure, DebutGesteS);
	DOREPLIFETIME(UHotPointBlessure, GesteMains);
	DOREPLIFETIME(UHotPointBlessure, CivilSecouru);
	DOREPLIFETIME(UHotPointBlessure, bTenu);
	DOREPLIFETIME(UHotPointBlessure, bMort);
	DOREPLIFETIME(UHotPointBlessure, ElanMort);
	DOREPLIFETIME(UHotPointBlessure, bImpactHaut);
	DOREPLIFETIME(UHotPointBlessure, bCorpsSepare);
	DOREPLIFETIME(UHotPointBlessure, bATerrePnj);
	DOREPLIFETIME(UHotPointBlessure, Variante);
}

void UHotPointBlessure::BeginPlay()
{
	Super::BeginPlay();
	const UWorld* Monde = GetWorld();
	// les gestes ne servent qu'à une machine qui affiche : un serveur dédié ne les charge pas (il garde l'état, c'est tout)
	if (Monde && Monde->GetNetMode() != NM_DedicatedServer)
	{
		Gestes.SetNum(Bls_NbGestes);
		for (int32 I = 0; I < Bls_NbGestes; ++I)
		{
			Gestes[I] = LoadObject<UAnimSequenceBase>(nullptr, BlsChemins[I]);
			if (!Gestes[I] && I != Bls_Menotte)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Blessés : geste introuvable %s"), BlsChemins[I]);
			}
		}
	}
	else
	{
		SetComponentTickEnabled(false);
	}
	if (EstServeur())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			HMisATerre = Canal->OnMisATerre.AddUObject(this, &UHotPointBlessure::SurMisATerre);
			HReleve = Canal->OnReleve.AddUObject(this, &UHotPointBlessure::SurReleve);
		}
#if HOTPOINT_BLS_INDICES
		if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
		{
			HCorpsCouvert = Indices->OnCorpsCouvert.AddUObject(this, &UHotPointBlessure::SurCorpsCouvert);
		}
#endif
	}
}

void UHotPointBlessure::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnMisATerre.Remove(HMisATerre);
		Canal->OnReleve.Remove(HReleve);
	}
#if HOTPOINT_BLS_INDICES
	if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		Indices->OnCorpsCouvert.Remove(HCorpsCouvert);
	}
#endif
	Super::EndPlay(Raison);
}

bool UHotPointBlessure::EstServeur() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

double UHotPointBlessure::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

bool UHotPointBlessure::Ligne(FHotPointLigneArrestation& Sortie) const
{
	const UHotPointArrestation* Arrestation = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointArrestation>() : nullptr;
	return HotPointTableArrestation::Trouver(Arrestation ? Arrestation->GetVersion() : HotPointTableArrestation::VersionParDefaut(), Sortie);
}

// ============================================================================================================
// L'état
// ============================================================================================================

bool UHotPointBlessure::EstATerre() const
{
	const UHotPointSante* Sante = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSante>() : nullptr;
	return Sante ? Sante->EstATerre() : bATerrePnj;
}

bool UHotPointBlessure::EstEnChute() const
{
	const UHotPointArrestation* Arrestation = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointArrestation>() : nullptr;
	const bool bAuSol = EstATerre() || (Arrestation && Arrestation->EstPlaque());
	FHotPointLigneArrestation L;
	const float Chute = Ligne(L) ? L.blesse_chute_s : 0.8f;
	return bAuSol && DebutChuteS > 0.0 && HeureServeur() - DebutChuteS < Chute;
}

bool UHotPointBlessure::EstEnRelevement() const
{
	return FinRelevementS > 0.0 && HeureServeur() < FinRelevementS;
}

bool UHotPointBlessure::EstFige() const
{
	return bMort || bTenu || GesteMains != EHotPointGesteMains::Aucun || EstEnChute() || EstEnRelevement();
}

// ============================================================================================================
// Serveur
// ============================================================================================================

void UHotPointBlessure::ServeurChute(const AActor* Auteur)
{
	if (!EstServeur())
	{
		return;
	}
	const AActor* Moi = GetOwner();
	// touché de face : il part en arrière, sur le dos ; touché de dos (ou sans auteur : chute, saut d'une voiture) : sur le ventre
	bSurLeDos = false;
	if (Auteur && Auteur != Moi)
	{
		const FVector VersAuteur = (Auteur->GetActorLocation() - Moi->GetActorLocation()).GetSafeNormal2D();
		bSurLeDos = FVector::DotProduct(VersAuteur, Moi->GetActorForwardVector().GetSafeNormal2D()) > 0.f;
	}
	DebutChuteS = HeureServeur();
	FinRelevementS = 0.0;
	Variante = static_cast<uint8>(FMath::RandRange(0, 255));
}

void UHotPointBlessure::ServeurRelevement(bool bDepuisLesGenoux)
{
	if (!EstServeur())
	{
		return;
	}
	FHotPointLigneArrestation L;
	DureeRelevementS = Ligne(L) ? FMath::Max(0.1f, L.blesse_relever_s) : 2.f;
	FinRelevementS = HeureServeur() + DureeRelevementS;
	bRelevementDepuisGenoux = bDepuisLesGenoux;
	bTenu = false;
}

ACharacter* UHotPointBlessure::GetCivilSecouru() const
{
	return GesteMains == EHotPointGesteMains::Relever ? CivilSecouru.Get() : nullptr;
}

void UHotPointBlessure::ServeurDefinirGesteMains(EHotPointGesteMains Geste, ACharacter* Secouru)
{
	if (EstServeur() && GesteMains != Geste)
	{
		CivilSecouru = Geste == EHotPointGesteMains::Relever ? Secouru : nullptr;
		GesteMains = Geste;
		DebutGesteS = HeureServeur();
	}
}

void UHotPointBlessure::ServeurDefinirTenu(bool bOui)
{
	if (EstServeur())
	{
		bTenu = bOui;
	}
}

void UHotPointBlessure::ServeurImpact(const FVector& Direction, float VitesseCmS, bool bTete)
{
	if (!EstServeur() || bMort || !GetWorld()) return;
	DernierImpactS = HeureServeur();
	ElanImpact = GetOwner()->GetVelocity() + Direction.GetSafeNormal() * FMath::Clamp(VitesseCmS, 0.f, 220.f);
	bImpactTete = bTete;
}

void UHotPointBlessure::TransmettreElan(USkeletalMeshComponent* Corps) const
{
	if (!Corps || ElanMort.IsNearlyZero()) return;
	Corps->SetAllPhysicsLinearVelocity(ElanMort * 0.8);
	const FName Os = bImpactHaut ? FName(TEXT("head")) : FName(TEXT("spine_01"));
	if (Corps->GetBoneIndex(Os) != INDEX_NONE)
		Corps->AddImpulseToAllBodiesBelow(ElanMort * 0.2, Os, true);
}

void UHotPointBlessure::ServeurMourir()
{
	if (!EstServeur() || bMort)
	{
		return;
	}
	// Le dernier coup ne doit pas être rejoué après une longue agonie ou un abandon.
	const bool bRecent = DernierImpactS >= 0. && HeureServeur() - DernierImpactS < 0.25;
	ElanMort = (bRecent ? ElanImpact : GetOwner()->GetVelocity()).GetClampedToMaxSize(360.);
	bImpactHaut = bRecent && bImpactTete;
	DernierImpactS = -1.;
	bMort = true;
	bTenu = false;
	CivilSecouru.Reset();
	GesteMains = EHotPointGesteMains::Aucun;
	OnRep_Mort();
}

void UHotPointBlessure::ServeurPnjATerre(const AActor* Auteur)
{
	if (EstServeur() && !bMort)
	{
		bATerrePnj = true;
		ServeurChute(Auteur);
	}
}

void UHotPointBlessure::ServeurPnjRelever()
{
	if (EstServeur() && bATerrePnj && !bMort)
	{
		bATerrePnj = false;
		ServeurRelevement(false);
	}
}

void UHotPointBlessure::SurMisATerre(AActor* Victime, AActor* Auteur)
{
	if (Victime == GetOwner())
	{
		ServeurChute(Auteur);
	}
}

void UHotPointBlessure::SurReleve(AActor* Victime, AActor* Sauveur)
{
	if (Victime == GetOwner())
	{
		ServeurRelevement(false);
	}
}

void UHotPointBlessure::SurCorpsCouvert(AActor* Mort)
{
	// le drap de la scène de crime remplace le corps (caché pour tous : bHidden est répliqué)
	if (Mort == GetOwner() && bMort)
	{
		GetOwner()->SetActorHiddenInGame(true);
	}
}

void UHotPointBlessure::OnRep_Mort()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	if (!bMort)
	{
		// 02.9 : revenu (même personnage) : capsule rendue (le déplacement est rendu par la santé, debout), visible
		if (Perso && bCorpsSepare)
		{
			Perso->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			RendreVisible();
		}
		return;
	}
	// sur toutes les machines : plus de capsule qui bloque, plus de déplacement ; la poupée de chiffon là où l'on affiche
	if (Perso)
	{
		Perso->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Perso->GetCharacterMovement()->StopMovementImmediately();
		Perso->GetCharacterMovement()->DisableMovement();
	}
	if (GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		if (bCorpsSepare)
		{
			PoserCorpsSepare();
		}
		else
		{
			PasserEnPoupee();
		}
	}
	else if (bCorpsSepare && Perso)
	{
		// le serveur dédié : rien à montrer ; le personnage est caché pour tous (bHidden est répliqué ; ses balles l'ignorent)
		Perso->SetActorHiddenInGame(true);
	}
}

void UHotPointBlessure::ServeurRessusciter()
{
	if (!EstServeur() || !bMort)
	{
		return;
	}
	bMort = false;
	ElanMort = FVector::ZeroVector;
	bImpactHaut = false;
	DernierImpactS = -1.;
	bTenu = false;
	CivilSecouru.Reset();
	GesteMains = EHotPointGesteMains::Aucun;
	DebutChuteS = 0.0;
	FinRelevementS = 0.0;
	if (AActor* Moi = GetOwner())
	{
		Moi->SetActorHiddenInGame(false);
	}
	OnRep_Mort();
}

void UHotPointBlessure::PoserCorpsSepare()
{
	ACharacter* Perso = Cast<ACharacter>(GetOwner());
	UWorld* Monde = GetWorld();
	if (!Perso || !Monde || CorpsSepare.IsValid())
	{
		return;
	}
	GesteCorps = EHotPointGesteCorps::Mort;
	// la pose : le geste joué en ce moment (à terre, ramper), figé où il en est ; sinon la pose à terre
	UAnimSequenceBase* Pose = AnimationJouee.Get();
	float Position = 0.f;
	TArray<UAnimInstance*> Instances;
	BlsAnimations(Perso, Instances);
	if (Pose && MontageJoue.IsValid() && Instances.Num() > 0)
	{
		Position = Instances[0]->Montage_GetPosition(MontageJoue.Get());
	}
	if (!Pose)
	{
		Pose = BlsGeste(Gestes, bSurLeDos ? Bls_DosATerre : Bls_VentreATerre);
		Position = 0.f;
	}
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	P.ObjectFlags |= RF_Transient;
	AActor* Corps = Monde->SpawnActor<AActor>(AActor::StaticClass(), Perso->GetActorTransform(), P);
	if (!Corps)
	{
		return;
	}
	USceneComponent* Racine = NewObject<USceneComponent>(Corps, TEXT("Racine"));
	Corps->SetRootComponent(Racine);
	Racine->RegisterComponent();
	Racine->SetWorldTransform(Perso->GetActorTransform());
	// chaque maille visible du personnage est copiée (même maille, mêmes matières, même place) ; une maille qui suit une meneuse
	// suit la copie de sa meneuse ; les autres jouent la pose figée
	TMap<const USkeletalMeshComponent*, USkeletalMeshComponent*> Copies;
	TInlineComponentArray<USkeletalMeshComponent*> Mailles(Perso);
	for (USkeletalMeshComponent* M : Mailles)
	{
		if (!M || !M->GetSkeletalMeshAsset() || !M->IsVisible() || M->bHiddenInGame)
		{
			continue;
		}
		USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(Corps);
		C->SetupAttachment(Racine);
		C->SetSkeletalMeshAsset(M->GetSkeletalMeshAsset());
		for (int32 I = 0; I < M->GetNumMaterials(); ++I)
		{
			C->SetMaterial(I, M->GetMaterial(I));
		}
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		C->SetWorldTransform(M->GetComponentTransform());
		Copies.Add(M, C);
	}
	int32 NbPoses = 0;
	for (const TPair<const USkeletalMeshComponent*, USkeletalMeshComponent*>& Paire : Copies)
	{
		const USkeletalMeshComponent* Meneuse = Cast<USkeletalMeshComponent>(Paire.Key->LeaderPoseComponent.Get());
		if (USkeletalMeshComponent* const* CopieMeneuse = Meneuse ? Copies.Find(Meneuse) : nullptr)
		{
			Paire.Value->SetLeaderPoseComponent(*CopieMeneuse);
			continue;
		}
		if (Pose)
		{
			// la position d'un geste en boucle (montage à 1000 tours) se ramène dans l'animation ; la racine reste sous le corps comme en
			// jeu (copies « _RM » : sans ce réglage, l'animation seule déplace la racine et le corps ne gît plus à sa place)
			const float Duree = FMath::Max(0.01f, BlsDuree(Pose));
			Paire.Value->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			Paire.Value->PlayAnimation(Pose, false);
			if (UAnimInstance* I = Paire.Value->GetAnimInstance())
			{
				I->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
			}
			Paire.Value->SetPosition(FMath::Clamp(FMath::Fmod(FMath::Max(0.f, Position), Duree), 0.f, Duree - 0.01f), false);
			Paire.Value->SetPlayRate(0.f);
			++NbPoses;
		}
	}
	// Après une agonie immobile garder la pose figée. Si l'impact entraîne encore le corps,
	// seul le double visuel reçoit l'élan. Ses os n'entrent jamais dans les traces de tir.
	if (USkeletalMeshComponent* Double = Copies.FindRef(Perso->GetMesh());
		Double && Double->GetPhysicsAsset() && !Double->LeaderPoseComponent.IsValid() && ElanMort.SizeSquared() > 900.)
	{
		Double->RefreshBoneTransforms();
		Double->SetCollisionProfileName(TEXT("Ragdoll"));
		Double->SetCollisionResponseToAllChannels(ECR_Ignore);
		Double->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Double->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		Double->SetAllBodiesSimulatePhysics(true);
		Double->SetSimulatePhysics(true);
		Double->bBlendPhysics = true;
		TransmettreElan(Double);
	}
	FHotPointLigneArrestation L;
	Corps->SetLifeSpan(Ligne(L) ? FMath::Max(1.f, L.corps_s) : 60.f);
	CorpsSepare = Corps;
	// le personnage et ce qu'il porte disparaissent de cet écran jusqu'à son retour
	Perso->SetActorHiddenInGame(true);
	TArray<AActor*> Portes;
	Perso->GetAttachedActors(Portes, true, true);
	CachesALaMort.Reset();
	for (AActor* A : Portes)
	{
		if (A && !A->IsHidden())
		{
			A->SetActorHiddenInGame(true);
			CachesALaMort.Add(A);
		}
	}
	UE_LOG(LogHotPoint, Log, TEXT("Blesses : corps de %s pose (%d mailles copiees, %d en pose figee %s a %.2f s), %.0f s"), *Perso->GetName(), Copies.Num(), NbPoses,
		Pose ? *Pose->GetName() : TEXT("AUCUNE"), Position, Corps->GetLifeSpan());
}

void UHotPointBlessure::RendreVisible()
{
	if (AActor* Moi = GetOwner())
	{
		Moi->SetActorHiddenInGame(false);
	}
	for (const TWeakObjectPtr<AActor>& A : CachesALaMort)
	{
		if (A.IsValid())
		{
			A->SetActorHiddenInGame(false);
		}
	}
	CachesALaMort.Reset();
	// le geste couché tourne encore sur le personnage caché : il s'arrête ici (sinon il revient couché)
	GesteCorps = EHotPointGesteCorps::Aucun;
	Jouer(EHotPointGesteCorps::Aucun, nullptr, 1.f, 0.f, false, 0.2f);
}

void UHotPointBlessure::PasserEnPoupee()
{
	USkeletalMeshComponent* Corps = BlsMaillage(GetOwner());
	if (!Corps || bPoupee)
	{
		return;
	}
	bPoupee = true;
	GesteCorps = EHotPointGesteCorps::Mort;
	if (UAnimInstance* Anim = Corps->GetAnimInstance())
	{
		Anim->StopAllMontages(0.f);
	}
	// les civils n'ont pas de matière physique (relevé du 11/11) : celle de Manny va à tout squelette de Manny
	if (!Corps->GetPhysicsAsset())
	{
		if (UPhysicsAsset* Physique = LoadObject<UPhysicsAsset>(nullptr, TEXT("/Game/Characters/Mannequins/Rigs/PA_Mannequin.PA_Mannequin")))
		{
			Corps->SetPhysicsAsset(Physique, true);
		}
	}
	// Chaos : chaque os simule (SkeletalMeshComponent.h l.2107, l.2344) ; le corps vu par son propre joueur aussi (vue à la troisième personne)
	Corps->SetCollisionProfileName(TEXT("Ragdoll"));
	// 07/12 (T02p.Plat.30 instable) : la poupée n'est qu'un affichage (aucune sur le serveur dédié) ; avec le profil Ragdoll (PhysicsBody,
	// BaseEngine.ini l.3118) ses os bloquaient les voitures : un civil tué sous le capot poussait la voiture de 1,28 m de côté chez le
	// joueur seulement (écart avec le serveur). GAME_DESIGN §6 : un corps ne bloque jamais une voiture, comme la capsule du civil.
	Corps->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	Corps->SetAllBodiesSimulatePhysics(true);
	Corps->SetSimulatePhysics(true);
	Corps->WakeAllRigidBodies();
	TransmettreElan(Corps);
	Corps->bBlendPhysics = true;
	AnimationJouee.Reset();
	MontageJoue.Reset();
}

// ============================================================================================================
// Les gestes (machine qui affiche)
// ============================================================================================================

EHotPointGesteCorps UHotPointBlessure::ChoisirGeste(UAnimSequenceBase*& Anim, float& Cadence, float& Depart, bool& bBoucle, float& Fondu) const
{
	Anim = nullptr;
	Cadence = 1.f;
	Depart = 0.f;
	bBoucle = false;
	Fondu = 0.25f;
	const AActor* Moi = GetOwner();
	if (!Moi)
	{
		return EHotPointGesteCorps::Aucun;
	}
	if (bMort)
	{
		return EHotPointGesteCorps::Mort;
	}
	const double Maintenant = HeureServeur();
	const UHotPointArrestation* Arrestation = Moi->FindComponentByClass<UHotPointArrestation>();
	const UHotPointSante* Sante = Moi->FindComponentByClass<UHotPointSante>();
	const EHotPointEtatArrestation EtatArr = Arrestation ? Arrestation->GetEtat() : EHotPointEtatArrestation::Libre;

	// ---- menotté sur place : à genoux, mains dans le dos (après s'être redressé s'il était au sol) ----
	if (EtatArr == EHotPointEtatArrestation::Menotte)
	{
		const double Depuis = Maintenant - Arrestation->GetDebutSurPlace();
		if (Arrestation->EstMenotteDepuisLeSol() && Depuis >= 0.0 && Depuis < BlsRedressementS)
		{
			const int32 Index = bSurLeDos ? Bls_DosReleverAdj : Bls_VentreRelever;
			Anim = BlsGeste(Gestes, Index);
			Depart = BlsDepartRelever(Index) + static_cast<float>(Depuis);
			Fondu = 0.2f;
			return EHotPointGesteCorps::Relever;
		}
		Anim = BlsGeste(Gestes, Bls_Menotte);
		if (!Anim)
		{
			// sans la pose fabriquée : accroupi, figé (Revive_Normal au repos)
			Anim = BlsGeste(Gestes, Bls_ReleverAllie);
			Cadence = 0.f;
		}
		bBoucle = true;
		Fondu = 0.4f;
		return EHotPointGesteCorps::Menotte;
	}

	// ---- au sol : à terre (santé) ou plaqué (arrestation) ----
	const bool bAuSol = EstATerre() || EtatArr == EHotPointEtatArrestation::Plaque;
	if (bAuSol)
	{
		const double Chute = Maintenant - DebutChuteS;
		const int32 IndexChute = bSurLeDos ? Bls_DosChute : (Bls_VentreChute + Variante % 3);
		UAnimSequenceBase* AnimChute = BlsGeste(Gestes, IndexChute);
		if (DebutChuteS > 0.0 && Chute >= 0.0 && Chute < BlsDuree(AnimChute))
		{
			Anim = AnimChute;
			Depart = static_cast<float>(Chute);
			Fondu = 0.1f;
			return EHotPointGesteCorps::Chute;
		}

		// ramper : la vitesse et la direction viennent du serveur (le déplacement prédit) ; la cadence suit la vitesse
		const FVector Vitesse = Moi->GetVelocity();
		const float VitesseSol = static_cast<float>(Vitesse.Size2D());
		if (VitesseSol > 3.f)
		{
			const FVector Locale = Moi->GetActorTransform().InverseTransformVectorNoScale(Vitesse);
			int32 Index;
			if (FMath::Abs(Locale.Y) > FMath::Abs(Locale.X))
			{
				// Y d'Unreal : la droite du personnage
				Index = Locale.Y > 0.0 ? (bSurLeDos ? Bls_DosDroite : Bls_VentreDroite) : (bSurLeDos ? Bls_DosGauche : Bls_VentreGauche);
			}
			else if (bSurLeDos)
			{
				// sur le dos, on se tire en arrière : la poussée lente (Backward) au pas, la longue (Backward2) à la vitesse du CSV
				Index = VitesseSol < 25.f ? Bls_DosArriere : Bls_DosArriere2;
			}
			else
			{
				Index = Bls_VentreAvant;
			}
			Anim = BlsGeste(Gestes, Index);
			Cadence = FMath::Clamp(VitesseSol / FMath::Max(1.f, BlsVitessePropre(Index)), 0.4f, 2.5f);
			bBoucle = true;
			Fondu = 0.2f;
			return EHotPointGesteCorps::Rampe;
		}

		// au repos : sur le dos, la main presse la blessure de temps en temps (SelfHeal2) ; sinon le souffle du blessé
		UAnimSequenceBase* AnimVariation = BlsGeste(Gestes, Bls_Soin2);
		const double Repos = Chute - BlsDuree(AnimChute);
		if (bSurLeDos && !bTenu && AnimVariation && Repos > 0.0)
		{
			const double Phase = FMath::Fmod(Repos, BlsCycleVariationS);
			if (Phase >= BlsDebutVariationS && Phase < BlsDebutVariationS + BlsDuree(AnimVariation))
			{
				Anim = AnimVariation;
				Depart = static_cast<float>(Phase - BlsDebutVariationS);
				Fondu = 0.3f;
				return EHotPointGesteCorps::Soin;
			}
		}
		Anim = BlsGeste(Gestes, bSurLeDos ? Bls_DosATerre : Bls_VentreATerre);
		bBoucle = true;
		Fondu = 0.3f;
		return EHotPointGesteCorps::ATerre;
	}

	// ---- se relever (seul, relevé, fin d'un plaquage, libéré) ----
	if (EstEnRelevement())
	{
		const double Reste = FinRelevementS - Maintenant;
		int32 Index;
		float Debut;
		if (bRelevementDepuisGenoux)
		{
			Index = Bls_DosReleverAdj;
			Debut = BlsDepartGenoux;
		}
		else
		{
			Index = bSurLeDos ? ((Variante & 1) ? Bls_DosReleverAdj : Bls_DosRelever) : Bls_VentreRelever;
			Debut = BlsDepartRelever(Index);
		}
		Anim = BlsGeste(Gestes, Index);
		const float Duree = BlsDuree(Anim);
		Cadence = FMath::Clamp((Duree - Debut) / FMath::Max(0.1f, DureeRelevementS), 0.5f, 2.f);
		Depart = FMath::Clamp(Duree - static_cast<float>(Reste) * Cadence, Debut, Duree);
		Fondu = 0.15f;
		return EHotPointGesteCorps::Relever;
	}

	// ---- les mains occupées pour un autre : relever, dose, menotter, libérer ----
	if (GesteMains != EHotPointGesteMains::Aucun)
	{
		const double Depuis = FMath::Max(0.0, Maintenant - DebutGesteS);
		if (GesteMains == EHotPointGesteMains::Dose)
		{
			FHotPointLigneArrestation L;
			const float DureeDose = Ligne(L) ? FMath::Max(0.5f, L.releve_dose_s) : 2.f;
			Anim = BlsGeste(Gestes, Bls_ReleverDose);
			Cadence = FMath::Clamp((BlsDuree(Anim) - BlsDepartDose) / DureeDose, 0.5f, 2.f);
			Depart = BlsDepartDose + static_cast<float>(Depuis) * Cadence;
		}
		else
		{
			Anim = BlsGeste(Gestes, Bls_ReleverAllie);
			bBoucle = true;
		}
		Fondu = 0.25f;
		return EHotPointGesteCorps::Mains;
	}

	// ---- S5 (12/11) : la trousse de soins : à genoux, les mains dans la trousse ouverte posée devant lui (Revive_Normal en boucle) ;
	//      le pansement et l'auto-injecteur se font en marchant : seul l'objet du pack se voit dans la main (pas de créneau du haut du corps)
	if (const UHotPointSoins* Soins = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSoins>() : nullptr)
	{
		if (Soins->EstAGenoux())
		{
			Anim = BlsGeste(Gestes, Bls_ReleverAllie);
			bBoucle = true;
			Fondu = 0.25f;
			return EHotPointGesteCorps::Soin;
		}
	}
	return EHotPointGesteCorps::Aucun;
}

void UHotPointBlessure::Jouer(EHotPointGesteCorps Geste, UAnimSequenceBase* Anim, float Cadence, float Depart, bool bBoucle, float Fondu)
{
	TArray<UAnimInstance*> Instances;
	BlsAnimations(GetOwner(), Instances);
	if (Instances.Num() == 0)
	{
		return;
	}
	// 02.6 : chaque animation du corps joue le même geste (le montage de chacune est retenu à part ; la première sert de référence)
	MontagesJoues.SetNum(Instances.Num());
	if (Geste == EHotPointGesteCorps::Aucun || !Anim)
	{
		for (int32 I = 0; I < Instances.Num(); ++I)
		{
			if (MontagesJoues[I].IsValid() && Instances[I]->Montage_IsPlaying(MontagesJoues[I].Get()))
			{
				Instances[I]->Montage_Stop(0.3f, MontagesJoues[I].Get());
			}
			MontagesJoues[I].Reset();
		}
		MontageJoue.Reset();
		AnimationJouee.Reset();
		GesteCorps = Geste;
		return;
	}

	const bool bMemeAnim = AnimationJouee.Get() == Anim;
	for (int32 I = 0; I < Instances.Num(); ++I)
	{
		UAnimInstance* Instance = Instances[I];
		const bool bMeme = bMemeAnim && MontagesJoues[I].IsValid() && Instance->Montage_IsPlaying(MontagesJoues[I].Get());
		if (!bMeme)
		{
			// la racine reste sous la capsule : c'est le serveur qui déplace le personnage (copies « _RM » : racine extraite, pas appliquée)
			Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
			const float Duree = BlsDuree(Anim);
			const float Debut = bBoucle ? FMath::Fmod(FMath::Max(0.f, Depart), FMath::Max(0.01f, Duree)) : FMath::Clamp(Depart, 0.f, FMath::Max(0.f, Duree - 0.01f));
			UAnimMontage* Montage = Instance->PlaySlotAnimationAsDynamicMontage(Anim, BlsCreneau, Fondu, 0.25f, Cadence > 0.f ? Cadence : 1.f, bBoucle ? 1000 : 1, -1.f, Debut);
			MontagesJoues[I] = Montage;
			// une cadence nulle : la pose figée (Montage_SetPlayRate à 0 après le départ)
			if (Montage && Cadence <= 0.f)
			{
				Instance->Montage_SetPlayRate(Montage, 0.f);
			}
		}
		else
		{
			if (!FMath::IsNearlyEqual(CadenceJouee, Cadence, 0.05f))
			{
				Instance->Montage_SetPlayRate(MontagesJoues[I].Get(), Cadence);
			}
			// un geste chronométré (chute, se relever, soin, dose) reste calé sur l'heure du serveur
			if (!bBoucle)
			{
				const float Position = Instance->Montage_GetPosition(MontagesJoues[I].Get());
				if (FMath::Abs(Position - Depart) > 0.25f)
				{
					Instance->Montage_SetPosition(MontagesJoues[I].Get(), FMath::Clamp(Depart, 0.f, FMath::Max(0.f, BlsDuree(Anim) - 0.01f)));
				}
			}
		}
	}
	MontageJoue = MontagesJoues[0];
	AnimationJouee = Anim;
	CadenceJouee = Cadence;
	GesteCorps = Geste;
}

void UHotPointBlessure::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bMort)
	{
		if (bCorpsSepare)
		{
			if (!CorpsSepare.IsValid() && GesteCorps != EHotPointGesteCorps::Mort)
			{
				PoserCorpsSepare();
			}
		}
		else if (!bPoupee)
		{
			PasserEnPoupee();
		}
		return;
	}
	UAnimSequenceBase* Anim = nullptr;
	float Cadence = 1.f;
	float Depart = 0.f;
	bool bBoucle = false;
	float Fondu = 0.25f;
	const EHotPointGesteCorps Geste = ChoisirGeste(Anim, Cadence, Depart, bBoucle, Fondu);
	Jouer(Geste, Anim, Cadence, Depart, bBoucle, Fondu);
}
