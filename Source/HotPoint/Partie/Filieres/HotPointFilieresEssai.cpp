// T79, essais dans la vraie ville (jamais dans la version livrée) : HotPoint.Sortie.Essai <palier> <graine>
// Le premier joueur, voleur avec 1 000 $, appelle le fourgon ; quand il attend, il est posé contre lui et monte. Palier 1 à 4 : il est
// recherché dès le départ du fourgon (la police peut l'arrêter). Une ligne au journal par seconde : Tools/joueur/controle_sortie.py la lit.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Player/HotPointJoueurPack.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Sac/HotPointSac.h"
#include "TimerManager.h"
#include "Vehicles/Poursuite/HotPointVolantRoute.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointFilieresEssai
{
	struct FEtat
	{
		TWeakObjectPtr<UWorld> Monde;
		TWeakObjectPtr<APawn> Corps;
		TWeakObjectPtr<AHotPointVoiture> Suivie;
		int32 Palier = 0;
		double Debut = 0.0, Journal = 0.0, Zone = 0.0, Tenir = 0.0;
		bool bMonte = false, bFini = false;
		int32 Chocs = 0;
		FTimerHandle Minuteur;
	};
	static TSharedPtr<FEtat> Essai;

	static void Avancer()
	{
		FEtat* E = Essai.Get();
		UWorld* W = E ? E->Monde.Get() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		UHotPointFilieres* F = UHotPointFilieres::Get(W);
		AHotPointEtatJoueur* Etat = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
		if (!F || !Etat || !E->Corps.IsValid() || E->bFini) { return; }
		const double T = W->GetTimeSeconds();
		const FHotPointVehiculePasseur* V = F->FourgonDe(UHotPointExtractionPartie::Get(W)->GroupeDe(Etat));
		const UHotPointConduitePack* C = UHotPointConduitePack::De(E->Corps.Get());
		if (V && V->Voiture.IsValid() && E->Suivie != V->Voiture)
		{
			E->Suivie = V->Voiture;
			V->Voiture->OnChoc.AddLambda([](AHotPointVoiture* Lui, AActor* Autre, float K, FVector, FVector N)
			{
				if (FMath::Abs(N.Z) < 0.7 && K >= 5.f && Essai)
				{
					++Essai->Chocs;
					UE_LOG(LogHotPoint, Display, TEXT("T79 VILLE : CHOC contre %s à %.0f km/h en (%.0f ; %.0f)"), *GetNameSafe(Autre), K, Lui->GetActorLocation().X / 100.0, Lui->GetActorLocation().Y / 100.0);
				}
			});
		}
		if (V && V->Phase == EHotPointPhaseFiliere::Attente && !C->GetVoiture() && T > E->Tenir)
		{
			// posé contre lui, puis il tient E
			E->Tenir = T + 6.0;
			const AHotPointVoiture* A = V->Voiture.Get();
			E->Corps->SetActorLocation(A->GetActorLocation() - A->GetActorRightVector() * 220.0 - A->GetActorForwardVector() * 60.0 + FVector(0.0, 0.0, 70.0), false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation(FRotator(-5.0, A->GetActorRotation().Yaw + 70.0, 0.0));
		}
		if (V && V->Phase == EHotPointPhaseFiliere::Attente && !C->GetVoiture() && T > E->Tenir - 3.5) { F->ServeurTenir(Etat, V->Voiture.Get()); }
		E->bMonte |= C->EstPassager();
		if (E->Palier > 0 && V && V->Phase >= EHotPointPhaseFiliere::Route && T >= E->Zone)
		{
			static const float Chaleurs[] = { 0.f, 20.f, 40.f, 65.f, 90.f };
			E->Zone = T + 8.0;
			Etat->ServeurDefinirChaleur(Chaleurs[FMath::Clamp(E->Palier, 0, 4)]);
			Etat->ServeurDefinirRecherche(true);
			UHotPointEvenements::Get(W)->DiffuserZoneRecherche(PC->GetPawn(), V->Voiture.IsValid() ? V->Voiture->GetActorLocation() : E->Corps->GetActorLocation(), 6000.f);
		}
		if (T >= E->Journal)
		{
			E->Journal = T + 1.0;
			const AHotPointVoiture* A = V ? V->Voiture.Get() : nullptr;
			double Pres = 9999.0;
			for (const AHotPointPolicierIA* P : UHotPointPolice::Get(W)->GetPoliciers()) { if (A && P && P->GetPawn()) { Pres = FMath::Min(Pres, FVector::Dist(P->GetPawn()->GetActorLocation(), A->GetActorLocation()) / 100.0); } }
			UE_LOG(LogHotPoint, Display, TEXT("T79 VILLE %.0f : phase %d, %.0f km/h en (%.0f ; %.0f ; %.1f), à %.0f m du lieu, reste %.0f m, écart %.1f m, libre %.0f m, fait %.0f m, saisie %.0f %%, police à %.0f m"), T - E->Debut, V ? static_cast<int32>(V->Phase) : -1,
				A ? A->GetVitesseSolKmh() : 0.f, A ? A->GetActorLocation().X / 100.0 : 0.0, A ? A->GetActorLocation().Y / 100.0 : 0.0, A ? A->GetActorLocation().Z / 100.0 : 0.0, A ? FVector::Dist2D(A->GetActorLocation(), V->Lieu) / 100.0 : 0.0,
				V && V->Volant ? V->Volant->Chemin.LongueurCm / 100.f : 0.f, V && V->Volant ? V->Volant->DecalageM : 0.f, V && V->Volant ? V->Volant->LibreM : 0.f, V ? V->FaitCm / 100.f : 0.f, A ? A->GetSaisie01() * 100.f : 0.f, Pres);
		}
		const bool bParti = UHotPointViesPartie::Get(W)->GetEtat(Etat) == EHotPointEtatVie::Parti;
		if (bParti || (E->bMonte && !C->GetVoiture()) || (!V && T - E->Debut > 3.0))
		{
			E->bFini = true;
			UE_LOG(LogHotPoint, Warning, TEXT("T79 VILLE : RESULTAT %s en %.0f s, %d choc(s)"), bParti ? TEXT("SORTI") : (E->bMonte ? TEXT("ARRETE") : TEXT("PAS VENU")), T - E->Debut, E->Chocs);
		}
	}

	static void Demarrer(const TArray<FString>& Args, UWorld* W)
	{
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		UHotPointFilieres* F = UHotPointFilieres::Get(W);
		AHotPointEtatJoueur* Etat = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
		if (!PC || !PC->GetPawn() || !F || !Etat || W->GetNetMode() == NM_Client)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("T79 VILLE : ni joueur, ni filières"));
			return;
		}
		Essai = MakeShared<FEtat>();
		Essai->Monde = W;
		Essai->Corps = PC->GetPawn();
		Essai->Palier = Args.IsValidIndex(0) ? FCString::Atoi(*Args[0]) : 0;
		Essai->Debut = W->GetTimeSeconds();
		if (Args.IsValidIndex(1)) { F->DefinirGraine(FCString::Atoi(*Args[1])); }
		if (UHotPointSac* Sac = UHotPointSac::De(PC->GetPawn())) { Sac->AjouterArgent(1000, false); }
		FString Raison;
		const bool bParti = F->ServeurAppeler(Etat, &Raison);
		UE_LOG(LogHotPoint, Warning, TEXT("T79 VILLE : appel %s %s"), bParti ? TEXT("parti") : TEXT("refusé :"), *Raison);
		W->GetTimerManager().SetTimer(Essai->Minuteur, FTimerDelegate::CreateStatic(&Avancer), 0.05f, true);
	}

	static FAutoConsoleCommandWithWorldAndArgs Commande(TEXT("HotPoint.Sortie.Essai"), TEXT("Développement : le premier joueur appelle le fourgon, monte et fuit. Arguments : palier de recherche (0 à 4), graine"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Demarrer));
}

#endif
