// Les assets du pack YI_Luggage : voir HotPointSacModeles.h

#include "Sac/HotPointSacModeles.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystem.h"
#include "CascadeFunctionLibrary.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	const TCHAR* SacRacine = TEXT("/Game/YI_Luggage");

	FString SacChemin(const TCHAR* Dossier, const TCHAR* Nom)
	{
		return FString::Printf(TEXT("%s/%s/%s.%s"), SacRacine, Dossier, Nom, Nom);
	}

	const TCHAR* SacNomStatique(EHotPointModeleSac Modele)
	{
		switch (Modele)
		{
		case EHotPointModeleSac::SacADos01: return TEXT("SM_Backpack01");
		case EHotPointModeleSac::SacADos02: return TEXT("SM_Backpack02");
		case EHotPointModeleSac::SacSport01: return TEXT("SM_Dufflebag01");
		case EHotPointModeleSac::SacSport02: return TEXT("SM_Dufflebag02");
		case EHotPointModeleSac::SacAMain02: return TEXT("SM_Handbag02");
		}
		return TEXT("SM_Dufflebag01");
	}

	const TCHAR* SacNomSquelettique(EHotPointModeleSac Modele)
	{
		switch (Modele)
		{
		case EHotPointModeleSac::SacADos01: return TEXT("SK_Backpack01");
		case EHotPointModeleSac::SacADos02: return TEXT("SK_Backpack02");
		case EHotPointModeleSac::SacSport01: return TEXT("SK_Dufflebag01");
		case EHotPointModeleSac::SacSport02: return TEXT("SK_Dufflebag02");
		case EHotPointModeleSac::SacAMain02: return TEXT("SK_Handbag02");
		}
		return TEXT("SK_Dufflebag01");
	}

	const TCHAR* SacNomSon(EHotPointSonSac Son)
	{
		switch (Son)
		{
		case EHotPointSonSac::FermetureOuverte: return TEXT("CUE_ZipperOpen");
		case EHotPointSonSac::FermetureFermee: return TEXT("CUE_ZipperClosed");
		case EHotPointSonSac::SacOuvert: return TEXT("CUE_LuggageOpen");
		case EHotPointSonSac::SacFerme: return TEXT("CUE_LuggageClose");
		case EHotPointSonSac::Chute: return TEXT("CUE_Collision_Suitcase");
		case EHotPointSonSac::ChuteSacAMain: return TEXT("CUE_Collision_Handbag");
		case EHotPointSonSac::SacAMainOuvert: return TEXT("CUE_HandbagOpen");
		case EHotPointSonSac::SacAMainFerme: return TEXT("CUE_HandbagClosed");
		}
		return TEXT("CUE_ZipperClosed");
	}

	const TCHAR* SacNomEffet(EHotPointEffetSac Effet)
	{
		switch (Effet)
		{
		case EHotPointEffetSac::Nuage: return TEXT("P_LuggagePoof");
		case EHotPointEffetSac::PetitNuage: return TEXT("P_LuggagePoof_Mini");
		case EHotPointEffetSac::Poussiere: return TEXT("P_Smoke");
		}
		return TEXT("P_LuggagePoof_Mini");
	}

	/** Charge au premier usage ; ensuite, l'objet chargé est retrouvé (pointeur faible : rien ne retient le pack à la fermeture) */
	template <typename T>
	T* SacGarder(const FString& CheminObjet)
	{
		static TMap<FString, TWeakObjectPtr<UObject>> Gardes;
		if (const TWeakObjectPtr<UObject>* Deja = Gardes.Find(CheminObjet))
		{
			if (T* Encore = Cast<T>(Deja->Get()))
			{
				return Encore;
			}
		}
		T* Charge = LoadObject<T>(nullptr, *CheminObjet, nullptr, LOAD_NoWarn);
		Gardes.Add(CheminObjet, Charge);
		return Charge;
	}

	bool SacPeutAfficher(const UObject* Contexte)
	{
		const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
		return Monde && Monde->GetNetMode() != NM_DedicatedServer && !IsRunningDedicatedServer();
	}
}

UStaticMesh* HotPointSacModeles::Statique(EHotPointModeleSac Modele, bool bOuvert)
{
	const FString Nom = FString(SacNomStatique(Modele)) + (bOuvert ? TEXT("_Open") : TEXT(""));
	return SacGarder<UStaticMesh>(SacChemin(TEXT("Meshes/Luggage_B/Static"), *Nom));
}

USkeletalMesh* HotPointSacModeles::Squelettique(EHotPointModeleSac Modele)
{
	return SacGarder<USkeletalMesh>(SacChemin(TEXT("Meshes/Luggage_B/Skeletal"), SacNomSquelettique(Modele)));
}

UMaterialInterface* HotPointSacModeles::Matiere(bool bAbime)
{
	return SacGarder<UMaterialInterface>(SacChemin(TEXT("Materials/Luggage_B"), bAbime ? TEXT("MI_Luggage_B_Damaged_01") : TEXT("MI_Luggage_B_Clean")));
}

USoundBase* HotPointSacModeles::Son(EHotPointSonSac Son)
{
	return SacGarder<USoundBase>(SacChemin(TEXT("Sounds/Luggage_B/CUE"), SacNomSon(Son)));
}

UParticleSystem* HotPointSacModeles::Effet(EHotPointEffetSac Effet)
{
	return SacGarder<UParticleSystem>(SacChemin(TEXT("Particles/Master"), SacNomEffet(Effet)));
}

USoundAttenuation* HotPointSacModeles::Attenuation()
{
	return SacGarder<USoundAttenuation>(SacChemin(TEXT("Sounds/Master"), TEXT("SA_Luggage")));
}

TArray<FString> HotPointSacModeles::TousLesChemins()
{
	TArray<FString> Chemins;
	Chemins.Add(SacChemin(TEXT("Sounds/Master"), TEXT("SA_Luggage")));
	for (const EHotPointModeleSac Modele : { EHotPointModeleSac::SacADos01, EHotPointModeleSac::SacADos02, EHotPointModeleSac::SacSport01, EHotPointModeleSac::SacSport02, EHotPointModeleSac::SacAMain02 })
	{
		Chemins.Add(SacChemin(TEXT("Meshes/Luggage_B/Static"), SacNomStatique(Modele)));
		Chemins.Add(SacChemin(TEXT("Meshes/Luggage_B/Static"), *(FString(SacNomStatique(Modele)) + TEXT("_Open"))));
		Chemins.Add(SacChemin(TEXT("Meshes/Luggage_B/Skeletal"), SacNomSquelettique(Modele)));
	}
	Chemins.Add(SacChemin(TEXT("Materials/Luggage_B"), TEXT("MI_Luggage_B_Clean")));
	Chemins.Add(SacChemin(TEXT("Materials/Luggage_B"), TEXT("MI_Luggage_B_Damaged_01")));
	for (uint8 i = 0; i <= static_cast<uint8>(EHotPointSonSac::SacAMainFerme); ++i)
	{
		Chemins.Add(SacChemin(TEXT("Sounds/Luggage_B/CUE"), SacNomSon(static_cast<EHotPointSonSac>(i))));
	}
	for (uint8 i = 0; i <= static_cast<uint8>(EHotPointEffetSac::Poussiere); ++i)
	{
		Chemins.Add(SacChemin(TEXT("Particles/Master"), SacNomEffet(static_cast<EHotPointEffetSac>(i))));
	}
	return Chemins;
}

void HotPointSacModeles::JouerSon(const UObject* Contexte, EHotPointSonSac SonJoue, const FVector& Ou, float Volume)
{
	if (!SacPeutAfficher(Contexte))
	{
		return;
	}
	if (USoundBase* Cue = Son(SonJoue))
	{
		// relevé du 11/11 : seules les deux Cue de chute ont une atténuation (SA_Luggage) ; les autres s'entendraient partout :
		// on leur donne la même, celle du pack
		UGameplayStatics::PlaySoundAtLocation(Contexte, Cue, Ou, Volume, 1.f, 0.f, Attenuation());
	}
}

void HotPointSacModeles::FaireEffet(const UObject* Contexte, EHotPointEffetSac EffetFait, const FVector& Ou, float Echelle)
{
	if (!SacPeutAfficher(Contexte))
	{
		return;
	}
	if (UParticleSystem* Systeme = Effet(EffetFait))
	{
		UCascadeFunctionLibrary::SpawnEmitterAtLocation(Contexte, Systeme, Ou, FRotator::ZeroRotator, FVector(Echelle), true);
	}
}

void HotPointSacModeles::Accrocher(USceneComponent* Objet, USkeletalMeshComponent* Corps, FName Os, const FTransform& DansCorps)
{
	if (!Objet || !Corps)
	{
		return;
	}
	const USkinnedAsset* Squelette = Corps->GetSkinnedAsset();
	const int32 Index = Squelette ? Squelette->GetRefSkeleton().FindBoneIndex(Os) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		Objet->AttachToComponent(Corps, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Objet->SetRelativeTransform(DansCorps);
		return;
	}
	const FTransform OsDansCorps = FAnimationRuntime::GetComponentSpaceTransformRefPose(Squelette->GetRefSkeleton(), Index);
	Objet->AttachToComponent(Corps, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Os);
	Objet->SetRelativeTransform(DansCorps.GetRelativeTransform(OsDansCorps));
}
