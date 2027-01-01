// T16 : l'atelier d'armes (fiche TASKS/T16-atelier-armes.md). Monter et démonter les accessoires, les emporter, les perdre.
// Un accessoire acheté est dans la réserve ; monté, il est sur l'arme (montages du profil). L'établi de la planque (ou du
// commissariat) dit combien par arme, un seul par emplacement. Un voleur qui ne sort pas son arme perd ce qui était dessus.

#include "Salon/HotPointSalon.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Data/HotPointTablesJeu.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Planque/HotPointPlanque.h"
#include "Player/HotPointJoueurFPS.h"
#include "Salon/HotPointBoutique.h"

#if !UE_BUILD_SHIPPING
namespace
{
	// captures d'essai : jamais sur le vrai profil (même garde que HotPoint.Planque.Exemple)
	APlayerState* JoueurEssai(const UWorld* W)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		APlayerState* J = PC ? PC->PlayerState : nullptr;
		FString Profil;
		const bool bOk = J && J->HasAuthority() && FParse::Value(FCommandLine::Get(), TEXT("ProfilPersonnage="), Profil) && Profil.StartsWith(TEXT("essai")) && !FParse::Param(FCommandLine::Get(), TEXT("StableNullID"));
		UE_CLOG(!bOk, LogHotPoint, Warning, TEXT("ATELIER : commande refusée (profil d'essai seulement)"));
		return bOk ? J : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs CmdAtelierExemple(TEXT("HotPoint.Atelier.Exemple"), TEXT("T16 (profil d'essai) : un joueur avec son établi, ses armes et des accessoires"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* W)
		{
			APlayerState* J = JoueurEssai(W);
			UHotPointSalon* S = J ? UHotPointSalon::De(J) : nullptr;
			UHotPointPlanque* P = J ? UHotPointPlanque::De(J) : nullptr;
			if (!S || !P) { return; }
			S->ServeurDefinirNiveau(false, 16);
			S->ServeurDonnerArgent(20000, 8000);
			P->ServeurDonnerButin(TEXT("CARTOUCHES"), 5);
			for (int32 I = 0; I < 2; ++I) { P->ServeurConstruire(TEXT("ETABLI")); P->ServeurFinir(TEXT("ETABLI")); }
			for (const TCHAR* A : { TEXT("ARME_FUSIL_ASSAUT_V"), TEXT("ARME_MITRAILLETTE_V"), TEXT("ARME_FUSIL_PRECISION_V"), TEXT("MOD_SILENCIEUX"), TEXT("MOD_LUNETTE_4X"), TEXT("MOD_CHARGEUR_ETENDU"), TEXT("MOD_LASER"), TEXT("MOD_POINT_ROUGE") })
			{
				S->ServeurAcheter(A);
			}
			FHotPointChoixSalon Choisi;
			Choisi.Arme = TEXT("ARME_FUSIL_ASSAUT_V");
			S->ServeurChoisir(Choisi);
			S->ServeurMonter(TEXT("FUSIL_ASSAUT"), TEXT("MOD_SILENCIEUX"));
			S->ServeurMonter(TEXT("FUSIL_ASSAUT"), TEXT("MOD_LUNETTE_4X"));
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdAtelierPoser(TEXT("HotPoint.Atelier.Poser"), TEXT("T16 (profil d'essai) : <ARME> [MOD...] : ces accessoires sur son personnage, en ville"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			APlayerState* J = JoueurEssai(W);
			APawn* Pion = J ? J->GetPawn() : nullptr;
			if (!Pion || A.Num() == 0) { return; }
			FHotPointMontage M;
			M.Arme = FName(*A[0]);
			for (int32 I = 1; I < A.Num(); ++I) { M.Mods.Add(FName(*A[I])); }
			UHotPointAccessoires::ServeurPoser(Pion, { M });
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdAtelierViser(TEXT("HotPoint.Atelier.Viser"), TEXT("T16 (profil d'essai) : 1 vise, 0 relâche"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			APlayerState* J = JoueurEssai(W);
			if (AHotPointJoueurFPS* Pion = J ? Cast<AHotPointJoueurFPS>(J->GetPawn()) : nullptr) { Pion->ViserEssaiFPS(A.Num() > 0 && FCString::Atoi(*A[0]) != 0); }
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdAtelierVoir(TEXT("HotPoint.Atelier.Voir"), TEXT("T16 (profil d'essai) : <angle> <distance en cm> : une caméra sur son arme ; sans rien : retour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			APlayerState* J = JoueurEssai(W);
			APawn* Pion = J ? J->GetPawn() : nullptr;
			APlayerController* PC = Pion ? W->GetFirstPlayerController() : nullptr;
			if (!PC) { return; }
			if (A.Num() < 2) { PC->SetViewTarget(Pion); return; }
			static TWeakObjectPtr<ACameraActor> Camera;
			if (!Camera.IsValid() || Camera->GetWorld() != W) { Camera = W->SpawnActor<ACameraActor>(); }
			if (!Camera.IsValid()) { return; }
			const FVector Cible = Pion->GetActorLocation() + FVector(0.f, 0.f, 45.f) + Pion->GetActorForwardVector() * 45.f;
			const FVector Oeil = Cible + FRotator(0.f, Pion->GetActorRotation().Yaw + FCString::Atof(*A[0]), 0.f).Vector() * FCString::Atof(*A[1]);
			Camera->SetActorLocationAndRotation(Oeil, (Cible - Oeil).Rotation());
			Camera->GetCameraComponent()->SetFieldOfView(40.f);
			Camera->GetCameraComponent()->bConstrainAspectRatio = false;
			PC->SetViewTarget(Camera.Get());
		}));
}
#endif

TArray<FName> UHotPointSalon::ModsDe(FName Arme) const
{
	const bool bPolice = EstPolicier();
	const FHotPointMontage* M = Montages.FindByPredicate([Arme, bPolice](const FHotPointMontage& X) { return X.Arme == Arme && X.bPolice == bPolice; });
	return M ? M->Mods : TArray<FName>();
}

int32 UHotPointSalon::PlacesEtabli() const
{
	const UHotPointPlanque* P = UHotPointPlanque::De(GetOwner());
	return P ? FMath::RoundToInt(P->Valeur(TEXT("MODS"), EstPolicier())) : 0;
}

bool UHotPointSalon::PossedeArme(FName Arme) const
{
	const bool bPolice = EstPolicier();
	return HotPointBoutique::Articles().ContainsByPredicate([this, Arme, bPolice](const FHotPointArticle& A)
	{
		return A.Categorie == EHotPointCategorieArticle::Arme && A.Objet == Arme && A.PourCamp(bPolice) && Possede(A.Nom) > 0;
	});
}

bool UHotPointSalon::PeutMonter(FName Arme, FName Mod, FString& Pourquoi) const
{
	const HotPointMods::FMod* M = HotPointMods::Trouver(Mod);
	const FHotPointArticle* A = HotPointBoutique::Trouver(Mod);
	if (!M || !A)
	{
		Pourquoi = TEXT("accessoire inconnu");
		return false;
	}
	if (!A->PourCamp(EstPolicier()))
	{
		Pourquoi = TEXT("pas pour ton camp");
		return false;
	}
	if (!PossedeArme(Arme))
	{
		Pourquoi = TEXT("tu n'as pas cette arme");
		return false;
	}
	if (!HotPointMods::Compatible(Mod, Arme))
	{
		Pourquoi = FString::Printf(TEXT("%s : ne se monte pas sur cette arme"), *A->NomAffiche);
		return false;
	}
	const TArray<FName> Deja = ModsDe(Arme);
	if (Deja.Contains(Mod))
	{
		Pourquoi = TEXT("déjà monté");
		return false;
	}
	if (Possede(Mod) < 1)
	{
		Pourquoi = FString::Printf(TEXT("%s : achète-le d'abord"), *A->NomAffiche);
		return false;
	}
	const int32 Places = PlacesEtabli();
	if (Places <= 0)
	{
		Pourquoi = TEXT("construis d'abord l'établi");
		return false;
	}
	// celui du même emplacement repartira en réserve : il ne compte pas
	const bool bRemplace = Deja.ContainsByPredicate([M](FName N) { const HotPointMods::FMod* X = HotPointMods::Trouver(N); return X && X->Emplacement == M->Emplacement; });
	if (Deja.Num() + (bRemplace ? 0 : 1) > Places)
	{
		Pourquoi = FString::Printf(TEXT("ton établi monte %d accessoire%s par arme"), Places, Places > 1 ? TEXT("s") : TEXT(""));
		return false;
	}
	// sur une arme qui part (le pistolet, ou la choisie), l'accessoire compte dans la valeur emportée
	const FHotPointArticle* Choisie = HotPointBoutique::Trouver(GetChoix().Arme);
	if (Arme == HotPointTablesJeu::NomPistolet() || (Choisie && Choisie->Objet == Arme))
	{
		int32 Ajout = A->Valeur;
		for (const FName N : Deja)
		{
			const HotPointMods::FMod* X = HotPointMods::Trouver(N);
			const FHotPointArticle* Ancien = HotPointBoutique::Trouver(N);
			if (X && Ancien && X->Emplacement == M->Emplacement) { Ajout -= Ancien->Valeur; }
		}
		const int32 Total = ValeurChoix(GetChoix()) + Ajout;
		if (Ajout > 0 && Total > Plafond())
		{
			Pourquoi = FString::Printf(TEXT("valeur emportée %d $ au-dessus de ton plafond (%d $)"), Total, Plafond());
			return false;
		}
	}
	return true;
}

bool UHotPointSalon::ServeurMonter(FName Arme, FName Mod, FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	FString Pourquoi;
	if (!PeutMonter(Arme, Mod, Pourquoi))
	{
		Repondre(false, Pourquoi, Raison);
		return false;
	}
	const HotPointMods::FMod* M = HotPointMods::Trouver(Mod);
	if (!Retirer(Mod, 1))
	{
		Repondre(false, TEXT("tu n'en as pas"), Raison);
		return false;
	}
	const bool bPolice = EstPolicier();
	FHotPointMontage* Sur = Montages.FindByPredicate([Arme, bPolice](const FHotPointMontage& X) { return X.Arme == Arme && X.bPolice == bPolice; });
	if (!Sur)
	{
		Sur = &Montages.AddDefaulted_GetRef();
		Sur->Arme = Arme;
		Sur->bPolice = bPolice;
	}
	for (int32 I = Sur->Mods.Num() - 1; I >= 0; --I)
	{
		const HotPointMods::FMod* X = HotPointMods::Trouver(Sur->Mods[I]);
		if (!X || X->Emplacement == M->Emplacement)
		{
			Ajouter(Sur->Mods[I], 1);
			Sur->Mods.RemoveAt(I);
		}
	}
	Sur->Mods.Add(Mod);
	Repondre(true, FString::Printf(TEXT("monté : %s"), *HotPointBoutique::Trouver(Mod)->NomAffiche), Raison);
	ServeurSauver();
	return true;
}

bool UHotPointSalon::ServeurDemonter(FName Arme, FName Mod, FString* Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	const bool bPolice = EstPolicier();
	const int32 Rang = Montages.IndexOfByPredicate([Arme, bPolice](const FHotPointMontage& X) { return X.Arme == Arme && X.bPolice == bPolice; });
	if (Rang == INDEX_NONE || Montages[Rang].Mods.Remove(Mod) == 0)
	{
		Repondre(false, TEXT("il n'est pas monté"), Raison);
		return false;
	}
	Ajouter(Mod, 1);
	if (Montages[Rang].Mods.Num() == 0)
	{
		Montages.RemoveAt(Rang);
	}
	const FHotPointArticle* A = HotPointBoutique::Trouver(Mod);
	Repondre(true, FString::Printf(TEXT("démonté : %s"), A ? *A->NomAffiche : *Mod.ToString()), Raison);
	ServeurSauver();
	return true;
}

void UHotPointSalon::DemonterTout(FName Arme)
{
	const bool bPolice = EstPolicier();
	for (int32 I = Montages.Num() - 1; I >= 0; --I)
	{
		if (Montages[I].Arme == Arme && Montages[I].bPolice == bPolice)
		{
			for (const FName Mod : Montages[I].Mods)
			{
				Ajouter(Mod, 1);
			}
			Montages.RemoveAt(I);
		}
	}
}

void UHotPointSalon::PoserAccessoires(APawn* Personnage, FName ArmeChoisie)
{
	const bool bPolice = EstPolicier();
	TArray<FHotPointMontage> SurLui;
	TArray<FName> Armes = { HotPointTablesJeu::NomPistolet() };
	if (!ArmeChoisie.IsNone())
	{
		Armes.AddUnique(ArmeChoisie);
	}
	for (const FName Arme : Armes)
	{
		if (const FHotPointMontage* M = Montages.FindByPredicate([Arme, bPolice](const FHotPointMontage& X) { return X.Arme == Arme && X.bPolice == bPolice; }))
		{
			SurLui.Add(*M);
			if (!bPolice)
			{
				MontagesSortis.AddUnique(Arme);
			}
		}
	}
	UHotPointAccessoires::ServeurPoser(Personnage, SurLui);
}

void UHotPointSalon::PerdreMontages(const TArray<FName>& Gardees)
{
	for (const FName Arme : MontagesSortis)
	{
		if (!Gardees.Contains(Arme))
		{
			const int32 Partis = Montages.RemoveAll([Arme](const FHotPointMontage& X) { return X.Arme == Arme && !X.bPolice; });
			UE_CLOG(Partis > 0, LogHotPoint, Warning, TEXT("ATELIER : %s : accessoires perdus avec %s"), *CaseSauvegarde(), *Arme.ToString());
		}
	}
	MontagesSortis.Reset();
}
