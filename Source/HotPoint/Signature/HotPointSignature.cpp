#include "Signature/HotPointSignature.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurPack.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace Tables = HotPointSignatureTables;

UHotPointSignature::UHotPointSignature()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

UHotPointSignature* UHotPointSignature::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointSignature>() : nullptr;
}

UHotPointSignature* UHotPointSignature::Poser(AActor* Acteur)
{
	if (!Acteur || !Acteur->HasAuthority() || !Acteur->GetWorld())
	{
		return nullptr;
	}
	UHotPointSignature* S = De(Acteur);
	if (!S)
	{
		S = NewObject<UHotPointSignature>(Acteur, TEXT("SignatureHotPoint"));
		S->RegisterComponent();
	}
	return S;
}

bool UHotPointSignature::ServeurEmettre(AActor* Acteur, FName Action)
{
	const Tables::FEmission* E = Tables::Emission(Action);
	UHotPointSignature* S = E ? Poser(Acteur) : nullptr;
	if (!S)
	{
		return false;
	}
	double& Fin = S->Recentes.FindOrAdd(Action);
	Fin = FMath::Max(Fin, S->GetWorld()->GetTimeSeconds() + E->DureeS);
	return true;
}

bool UHotPointSignature::ServeurTir(AActor* Acteur, FName Arme)
{
	const Tables::FEmission* E = Tables::Tir(Arme);
	return E && ServeurEmettre(Acteur, E->Nom);
}

bool UHotPointSignature::ServeurTenir(AActor* Acteur, FName Action, bool bTenue)
{
	if (!Tables::Emission(Action))
	{
		return false;
	}
	UHotPointSignature* S = Poser(Acteur);
	if (!S)
	{
		return false;
	}
	if (bTenue)
	{
		S->Tenues.Add(Action);
	}
	else if (S->Tenues.Remove(Action) > 0)
	{
		ServeurEmettre(Acteur, Action);
	}
	return true;
}

FName UHotPointSignature::ActionDuCorps(const AActor* Acteur)
{
	const AActor* Voiture = Acteur->IsA<AHotPointVoiture>() ? Acteur : UHotPointPackJoueur::VoitureDe(Acteur);
	if (const AHotPointVoiture* V = Cast<AHotPointVoiture>(Voiture))
	{
		if (!V->GetTableau().bMoteur)
		{
			return NAME_None; // une voiture garée froide ne dit rien ; celle qu'on vient d'éteindre : VOITURE_ETEINTE, notée par qui l'éteint
		}
		const float Limite = V->GetRegimeLimite();
		return Limite > 0.f && V->GetRegime() >= Limite * 0.01f * Tables::Reglage(TEXT("emballe_des_pct"), 92.f) ? TEXT("MOTEUR_EMBALLE") : TEXT("MOTEUR");
	}
	const ACharacter* C = Cast<ACharacter>(Acteur);
	if (!C)
	{
		return NAME_None;
	}
	if (UHotPointATerrePack::EstNeutralise(C))
	{
		return TEXT("RAMPER");
	}
	const UCharacterMovementComponent* M = C->GetCharacterMovement();
	if (M && M->IsFalling())
	{
		return TEXT("SAUTER");
	}
	const double Vitesse = C->GetVelocity().Size2D();
	const bool bImmobile = Vitesse < Tables::Reglage(TEXT("immobile_sous_cm_s"), 20.f);
	// une glissade accroupie va plus vite qu'une marche : elle se lit comme une course
	if (Vitesse >= Tables::Reglage(TEXT("course_des_cm_s"), 400.f))
	{
		return TEXT("COURIR");
	}
	if (C->IsCrouched())
	{
		return bImmobile ? TEXT("IMMOBILE_ACCROUPI") : TEXT("MARCHER_ACCROUPI");
	}
	return bImmobile ? TEXT("IMMOBILE") : TEXT("MARCHER");
}

FHotPointIntensites UHotPointSignature::Lire(const AActor* Acteur, TArray<FName>* Actions)
{
	FHotPointIntensites R;
	if (!Acteur || !Acteur->HasAuthority() || !Acteur->GetWorld())
	{
		return R;
	}
	const auto Compter = [&R, Actions](FName Action)
	{
		if (const Tables::FEmission* E = Tables::Emission(Action))
		{
			R.Monter(E->I);
			if (Actions) { Actions->AddUnique(Action); }
		}
	};
	Compter(ActionDuCorps(Acteur));
	if (const UHotPointSignature* S = De(Acteur))
	{
		for (const FName Action : S->Tenues) { Compter(Action); }
		const double Maintenant = Acteur->GetWorld()->GetTimeSeconds();
		for (const TPair<FName, double>& P : S->Recentes)
		{
			if (P.Value > Maintenant) { Compter(P.Key); }
		}
	}
	return R;
}

/** Essai : ce qu'émet chaque joueur, écrit dans le journal du serveur */
static FAutoConsoleCommandWithWorld CmdSignatureLire(TEXT("HotPoint.Signature.Lire"), TEXT("Écrit ce que chaque joueur émet (serveur)"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			const APawn* Pion = It->IsValid() ? (*It)->GetPawn() : nullptr;
			TArray<FName> Actions;
			const FHotPointIntensites I = UHotPointSignature::Lire(Pion, &Actions);
			FString Noms;
			for (const FName A : Actions) { Noms += A.ToString() + TEXT(" "); }
			UE_LOG(LogHotPoint, Display, TEXT("SIGNATURE : %s : %s (%s)"), *GetNameSafe(Pion), *I.Decrire(), *Noms);
		}
	}));
