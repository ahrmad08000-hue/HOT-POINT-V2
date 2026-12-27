// 08.15, essais dans la vraie ville (jamais dans la version livrée) : HotPoint.Police.EssaiVoiture <palier> <km/h> <secondes>
// Le premier joueur devient un voleur recherché au volant ; sa voiture fuit toute seule de rue en rue (les mêmes touches qu'un joueur),
// puis s'arrête. Une ligne au journal toutes les secondes pour chaque voiture de police : Tools/joueur/controle_police_voiture.py la lit.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Player/HotPointJoueurPack.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "TimerManager.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointPoliceVoitureEssai
{
	struct FEtat
	{
		TWeakObjectPtr<UWorld> Monde;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		TWeakObjectPtr<APawn> Corps;
		FHotPointPiloteIA Pilote;
		FVector But = FVector::ZeroVector;
		FRandomStream Hasard;
		int32 Palier = 2;
		float Kmh = 80.f;
		double Debut = 0.0, Fin = 0.0, Journal = 0.0, Zone = 0.0;
		bool bMonte = false;
		FTimerHandle Minuteur;
		TMap<TWeakObjectPtr<AHotPointVoiture>, int32> Suivies;
	};
	static TSharedPtr<FEtat> Essai;

	static void Avancer()
	{
		FEtat* E = Essai.Get();
		UWorld* W = E ? E->Monde.Get() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		const UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(W);
		if (!PC || !E->Corps.IsValid() || !C)
		{
			return;
		}
		const FHotPointCirculationReseau& R = C->GetReseau();
		const double T = W->GetTimeSeconds();
		AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(PC->PlayerState);
		UHotPointConduitePack* Conduite = UHotPointConduitePack::De(E->Corps.Get());
		if (!E->bMonte && T > E->Debut + 1.5 && E->Voiture.IsValid())
		{
			E->bMonte = true;
			FString Raison;
			UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE : au volant %d %s"), Conduite && Conduite->Monter(E->Voiture.Get(), &Raison) ? 1 : 0, *Raison);
		}
		if (T >= E->Journal && FHotPointVolantPolice::CoutNb > 0)
		{
			UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE : coût d'un policier au volant : %.3f ms par image"), FHotPointVolantPolice::CoutS / FHotPointVolantPolice::CoutNb * 1000.0);
		}
		static const float Chaleurs[] = { 0.f, 20.f, 40.f, 65.f, 90.f };
		if (T >= E->Journal && Etat && E->bMonte)
		{
			E->Journal = T + 1.0;
			Etat->ServeurDefinirChaleur(Chaleurs[FMath::Clamp(E->Palier, 0, 4)]);
			// un témoin le revoit toutes les dix secondes
			if (!Etat->EstRecherche() || T >= E->Zone)
			{
				E->Zone = T + 10.0;
				Etat->ServeurDefinirRecherche(true);
				UHotPointEvenements::Get(W)->DiffuserZoneRecherche(PC->GetPawn(), PC->GetPawn()->GetActorLocation(), 6000.f);
			}
			const APawn* Moi = PC->GetPawn();
			UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE %.0f : voleur %s %.0f km/h en (%.0f ; %.0f ; %.1f), saisie %.0f %%"), T - E->Debut, Moi && Moi->IsA<AHotPointVoiture>() ? TEXT("au volant") : TEXT("à pied"),
				Moi ? Moi->GetVelocity().Size2D() * 0.036 : 0.0, Moi ? Moi->GetActorLocation().X / 100.0 : 0.0, Moi ? Moi->GetActorLocation().Y / 100.0 : 0.0, Moi ? Moi->GetActorLocation().Z / 100.0 : 0.0, E->Voiture.IsValid() ? E->Voiture->GetSaisie01() * 100.f : -1.f);
			for (const AHotPointPolicierIA* A : UHotPointPolice::Get(W)->GetPoliciers())
			{
				AHotPointVoiture* V = A ? A->GetVoiture() : nullptr;
				if (!V)
				{
					continue;
				}
				if (!E->Suivies.Contains(V))
				{
					const int32 N = E->Suivies.Num() + 1;
					E->Suivies.Add(V, N);
					V->OnChoc.AddLambda([N](AHotPointVoiture* Lui, AActor* Autre, float K, FVector, FVector Normale)
					{
						if (FMath::Abs(Normale.Z) < 0.7 && K >= 5.f)
						{
							UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE : CHOC voiture %d contre %s à %.0f km/h en (%.0f ; %.0f)"), N, *GetNameSafe(Autre), K, Lui->GetActorLocation().X / 100.0, Lui->GetActorLocation().Y / 100.0);
						}
					});
				}
				const FHotPointVolantPolice& Vo = A->GetVolant();
				UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE   voiture %d : %s (pilote %s), %.0f km/h en (%.0f ; %.0f ; %.1f), à %.0f m du voleur, voit %d, décalage %.1f, libre %.0f m, %d marches arrière, %d chemins ratés"), E->Suivies[V],
					FHotPointVolantPolice::Nom(Vo.Conduite), FHotPointPiloteIA::NomEtat(Vo.Pilote.GetEtat()), V->GetVitesseSolKmh(), V->GetActorLocation().X / 100.0, V->GetActorLocation().Y / 100.0, V->GetActorLocation().Z / 100.0,
					Moi ? FVector::Dist2D(V->GetActorLocation(), Moi->GetActorLocation()) / 100.0 : 0.0, A->VoitSaCible() ? 1 : 0, Vo.DecalageM, Vo.LibreM, Vo.Pilote.GetReculs(), Vo.Pilote.GetPlansRates());
			}
		}
		AHotPointVoiture* V = E->Voiture.Get();
		if (!V || !Conduite || Conduite->GetVoiture() != V)
		{
			return;
		}
		if (T > E->Fin)
		{
			FHotPointEntreesVoiture Touches;
			Touches.Frein = V->GetVitesseSolKmh() > 3.f ? 1.f : 0.f;
			Touches.bFreinMain = V->GetVitesseSolKmh() <= 3.f;
			V->DefinirEntrees(Touches);
			return;
		}
		if (E->But.IsZero() || FVector::Dist2D(E->But, V->GetActorLocation()) < 4000.0)
		{
			FVector Sens;
			HotPointRoutesPolice::PointAuHasard(R, V->GetActorLocation(), 20000.f, 60000.f, E->Hasard, E->But, Sens);
			E->Pilote.RefaireChemin();
		}
		FHotPointVueIA Vue;
		Vue.bAller = true;
		Vue.CiblePos = E->But;
		Vue.VitesseMaxKmh = E->Kmh;
		V->DefinirEntrees(E->Pilote.Decider(*V, Vue, static_cast<float>(T)));
	}

	static void Demarrer(const TArray<FString>& Args, UWorld* W)
	{
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		const UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(W);
		if (!PC || !PC->GetPawn() || !C || !C->GetReseau().EstValide() || W->GetNetMode() == NM_Client)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("T0815 VILLE : ni joueur, ni voies"));
			return;
		}
		Essai = MakeShared<FEtat>();
		FEtat& E = *Essai;
		E.Monde = W;
		E.Corps = PC->GetPawn();
		E.Palier = Args.IsValidIndex(0) ? FCString::Atoi(*Args[0]) : 2;
		E.Kmh = Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 80.f;
		E.Debut = W->GetTimeSeconds();
		E.Fin = E.Debut + (Args.IsValidIndex(2) ? FCString::Atof(*Args[2]) : 60.f);
		E.Hasard.Initialize(Args.IsValidIndex(3) ? FCString::Atoi(*Args[3]) : 815);
		const FHotPointCirculationReseau& R = C->GetReseau();
		FVector L, D;
		if (!HotPointRoutesPolice::PointAuHasard(R, E.Corps->GetActorLocation(), 0.f, 15000.f, E.Hasard, L, D))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("T0815 VILLE : pas de rue tout près"));
			return;
		}
		const FTransform Ou(FRotator(0.f, D.Rotation().Yaw, 0.f), L + FVector(0.0, 0.0, 70.0));
		AHotPointVoiture* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		V->bGaree = false;
		V->TypeVoiture = TEXT("CIVILE_SPORT");
		V->FinishSpawning(Ou);
		E.Voiture = V;
		E.Corps->SetActorLocation(L - V->GetActorRightVector() * 210.0 + FVector(0.0, 0.0, 120.0), false, nullptr, ETeleportType::TeleportPhysics);
		const FHotPointCirculationReseau* RP = &R;
		E.Pilote.Demarrer(FHotPointPiloteIA::EComportement::Poursuivre, TEXT("POLICE_PALIER_4"), 0);
		FHotPointPlanPilote P;
		P.Chemin = [V, RP](const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)
		{
			FHotPointCheminRoute Route;
			if (!HotPointRoutesPolice::Chemin(*RP, FVector(Ici * 100.0, V->GetActorLocation().Z), FVector(Nez, 0.0), FVector(Vers * 100.0, Essai->But.Z), Route))
			{
				return false;
			}
			for (const FVector& Q : Route.Points)
			{
				Out.Add(FVector2D(Q) / 100.0);
			}
			return true;
		};
		P.LigneLibre = [](const FVector2D&, const FVector2D&) { return false; };
		E.Pilote.DefinirPlan(MoveTemp(P));
		W->GetTimerManager().SetTimer(E.Minuteur, FTimerDelegate::CreateStatic(&Avancer), 1.f / 60.f, true);
		UE_LOG(LogHotPoint, Display, TEXT("T0815 VILLE : palier %d, %.0f km/h"), E.Palier, E.Kmh);
	}
}

/** 27/12 : HotPoint.Police.EssaiPieton <palier> <secondes> : le joueur, là où il est, devient un voleur recherché ; une ligne par seconde */
static FAutoConsoleCommandWithWorldAndArgs CmdPoliceEssaiPieton(TEXT("HotPoint.Police.EssaiPieton"), TEXT("Essais : le joueur est recherché ici : palier, secondes"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		if (!Monde) { return; }
		const int32 Palier = FMath::Clamp(Args.IsValidIndex(0) ? FCString::Atoi(*Args[0]) : 2, 1, 4);
		const double Fin = Monde->GetTimeSeconds() + (Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 60.0);
		static FTimerHandle Minuteur;
		TSharedRef<double> Proche = MakeShared<double>(1.0e6);
		Monde->GetTimerManager().SetTimer(Minuteur, FTimerDelegate::CreateLambda([W = TWeakObjectPtr<UWorld>(Monde), Palier, Fin, Proche, bZone = false]() mutable
		{
			APlayerController* PC = W.IsValid() ? W->GetFirstPlayerController() : nullptr;
			APawn* Moi = PC ? PC->GetPawn() : nullptr;
			AHotPointEtatJoueur* Etat = PC ? Cast<AHotPointEtatJoueur>(PC->PlayerState) : nullptr;
			if (!Moi || !Etat) { return; }
			static const float Chaleurs[] = { 0.f, 20.f, 40.f, 65.f, 90.f };
			Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
			Etat->ServeurDefinirChaleur(Chaleurs[Palier]);
			Etat->ServeurDefinirRecherche(true);
			if (!bZone)
			{
				bZone = true;
				UHotPointEvenements::Get(W.Get())->DiffuserZoneRecherche(Moi, Moi->GetActorLocation(), 3000.f);
			}
			for (const AHotPointPolicierIA* A : UHotPointPolice::Get(W.Get())->GetPoliciers())
			{
				const APawn* P = A ? A->GetPawn() : nullptr;
				if (!P) { continue; }
				const double D = FVector::Dist2D(P->GetActorLocation(), Moi->GetActorLocation()) / 100.0;
				*Proche = FMath::Min(*Proche, D);
				const AHotPointVoiture* V = A->GetVoiture();
				UE_LOG(LogHotPoint, Display, TEXT("PIETON %s : %s, %s, %.0f km/h en (%.0f ; %.0f ; %.1f), à %.0f m, voit %d, hors route %d"), *A->GetName(),
					V ? FHotPointVolantPolice::Nom(A->GetVolant().Conduite) : AHotPointPolicierIA::NomEtat(A->GetEtat()), V ? FHotPointPiloteIA::NomEtat(A->GetVolant().Pilote.GetEtat()) : TEXT("à pied"),
					P->GetVelocity().Size2D() * 0.036, P->GetActorLocation().X / 100.0, P->GetActorLocation().Y / 100.0, P->GetActorLocation().Z / 100.0, D, A->VoitSaCible() ? 1 : 0, A->GetVolant().bHorsRoute ? 1 : 0);
			}
			if (W->GetTimeSeconds() > Fin)
			{
				UE_LOG(LogHotPoint, Display, TEXT("PIETON : FIN en (%.0f ; %.0f), au plus près %.1f m, %.3f ms par image et par conducteur"), Moi->GetActorLocation().X / 100.0, Moi->GetActorLocation().Y / 100.0, *Proche,
					FHotPointVolantPolice::CoutS / FMath::Max<int64>(FHotPointVolantPolice::CoutNb, 1) * 1000.0);
				W->GetTimerManager().ClearTimer(Minuteur);
			}
		}), 1.f, true, 0.1f);
	}));

/** (au tic suivant : lancé par Python, le moteur jouerait les appels réseau en local) */
static FAutoConsoleCommandWithWorldAndArgs CmdPoliceEssaiVoiture(TEXT("HotPoint.Police.EssaiVoiture"), TEXT("08.15, essais : palier, km/h, secondes de fuite, graine"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		if (Monde)
		{
			Monde->GetTimerManager().SetTimerForNextTick([Args, W = TWeakObjectPtr<UWorld>(Monde)] { HotPointPoliceVoitureEssai::Demarrer(Args, W.Get()); });
		}
	}));

#endif
