// La voiture saisie : voir HotPointSaisie.h

#include "Vehicles/Saisie/HotPointSaisie.h"

#include "CollisionQueryParams.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HotPoint.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointProcedure.h"
#include "Prison/HotPointArrestation.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointSaisieForme
{
	/** Le serveur regarde dix fois par seconde */
	constexpr float PasS = 0.1f;
	/** Une vue coupée un instant (un passant, un coup de volant) ne remet pas à zéro [s] */
	constexpr float SansPoliceMaxS = 0.6f;
	/** Pas plus d'écart en hauteur : un pont n'est pas « contre elle » [cm] */
	constexpr double HauteurCm = 300.0;
	/** Une voiture saisie ne disparaît pas sous les yeux d'un joueur à pied tout près [cm] */
	constexpr double DisparaitLoinCm = 2500.0;

	FVector Ramener(const AHotPointVoiture* V, const FVector& P)
	{
		const FTransform& T = V->GetActorTransform();
		const FVector L = T.InverseTransformPositionNoScale(P);
		const FVector& D = V->DemiBoiteCm;
		return T.TransformPositionNoScale(FVector(FMath::Clamp(L.X, -D.X, D.X), FMath::Clamp(L.Y, -D.Y, D.Y), FMath::Clamp(L.Z, -D.Z, D.Z)));
	}
}

UHotPointSaisie* UHotPointSaisie::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointSaisie>() : nullptr;
}

bool UHotPointSaisie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

TStatId UHotPointSaisie::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointSaisie, STATGROUP_Tickables);
}

double UHotPointSaisie::DistanceBords(const AHotPointVoiture* A, const AHotPointVoiture* B)
{
	using namespace HotPointSaisieForme;
	// deux boîtes : ramené de l'une à l'autre, le point le plus proche se trouve en quelques allers-retours
	FVector P = B->GetActorLocation();
	FVector Q = P;
	for (int32 I = 0; I < 6; ++I)
	{
		Q = Ramener(A, P);
		P = Ramener(B, Q);
	}
	return FVector::Dist(P, Q);
}

double UHotPointSaisie::DistanceBord(const AHotPointVoiture* A, const FVector& P)
{
	return FVector::Dist(HotPointSaisieForme::Ramener(A, P), P);
}

bool UHotPointSaisie::Compter(FHotPointCompteSaisie& C, const FHotPointCasSaisie& Cas, float Dt)
{
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	if (C.bSaisie)
	{
		C.SaisieDepuisS += Dt;
		return false;
	}
	C.SansPoliceS = Cas.bPoliceContre ? 0.f : C.SansPoliceS + Dt;
	if (!Cas.bConducteurRecherche)
	{
		// il est descendu : barre assez pleine et police contre elle, elle est perdue ; sinon le compte attend un peu
		const bool bVientDeDescendre = C.TenueS > 0.f && C.SansConducteurS <= 0.f;
		C.SansConducteurS += Dt;
		if (bVientDeDescendre && Cas.bPoliceContre && C.TenueS >= L.SaisieDescenteS)
		{
			C.bSaisie = true;
			return true;
		}
		if (C.SansConducteurS > L.SaisieMemoireS)
		{
			C.TenueS = 0.f;
		}
		return false;
	}
	C.SansConducteurS = 0.f;
	if (C.TenueS > 0.f && (C.SansPoliceS > HotPointSaisieForme::SansPoliceMaxS || FVector::Dist2D(C.Ou, Cas.Ou) > L.SaisieEcartM * 100.0))
	{
		C.TenueS = 0.f; // il s'est vraiment dégagé
	}
	if (!Cas.bPoliceContre)
	{
		return false;
	}
	if (Cas.Kmh > L.SaisieKmh)
	{
		C.TenueS = FMath::Max(0.f, C.TenueS - Dt);
		return false;
	}
	// (l'endroit suit la voiture tant qu'elle est tenue : pousser la police à 3 km/h ne dégage pas, il faut faire 4 m en roulant vraiment)
	C.Ou = Cas.Ou;
	C.TenueS += Dt;
	if (C.TenueS >= L.SaisieS)
	{
		C.bSaisie = true;
		return true;
	}
	return false;
}

bool UHotPointSaisie::PoliceContre(const AHotPointVoiture* V) const
{
	using namespace HotPointSaisieForme;
	const UWorld* Monde = GetWorld();
	const AGameStateBase* GS = Monde ? Monde->GetGameState() : nullptr;
	if (!V || !GS)
	{
		return false;
	}
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	const FVector Ici = V->GetActorLocation();
	for (const APlayerState* J : GS->PlayerArray)
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
		const APawn* P = E && E->GetEquipe() == EHotPointEquipe::Police ? E->GetPawn() : nullptr;
		if (!P || FVector::DistSquared(P->GetActorLocation(), Ici) > FMath::Square(1500.0) || FMath::Abs(P->GetActorLocation().Z - Ici.Z) > HauteurCm)
		{
			continue;
		}
		const AHotPointVoiture* VP = Cast<AHotPointVoiture>(P);
		// une voiture de police avec un policier au volant (une voiture de police volée ne saisit personne), ou un policier debout
		const bool bPres = VP ? VP->EstPolice() && !VP->EstMoteurCasse() && DistanceBords(V, VP) <= L.SaisieDistanceM * 100.0
			: P->IsA<ACharacter>() && !P->IsHidden() && !HotPointActeur::Neutralise(P) && DistanceBord(V, P->GetActorLocation()) <= L.SaisiePietonM * 100.0;
		if (!bPres)
		{
			continue;
		}
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointSaisieVue), false, V);
		Q.AddIgnoredActor(P);
		const FVector Haut(0.0, 0.0, 60.0);
		if (!Monde->LineTraceTestByChannel(Ici + Haut, P->GetActorLocation() + (VP ? Haut : FVector::ZeroVector), ECC_Visibility, Q))
		{
			return true;
		}
	}
	return false;
}

void UHotPointSaisie::ServeurSaisir(AHotPointVoiture* V)
{
	const UWorld* Monde = GetWorld();
	if (!V || !Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	FHotPointCompteSaisie& C = Comptes.FindOrAdd(V);
	C.bSaisie = true;
	C.SaisieDepuisS = 0.f;
	++NbSaisies;
	V->ServeurDefinirSaisie(255);
	// il sort du côté libre, sans dégâts ; il a un instant pour courir avant d'être plaqué
	APawn* Conducteur = HotPointActeur::Conducteur(V);
	if (UHotPointConduitePack* Conduite = UHotPointConduitePack::De(Conducteur))
	{
		Conduite->Descendre();
	}
	else if (AHotPointPersonnage* Ancien = Cast<AHotPointPersonnage>(Conducteur))
	{
		Ancien->QuitterVoiture();
	}
	if (UHotPointArrestation* A = Conducteur ? Conducteur->FindComponentByClass<UHotPointArrestation>() : nullptr)
	{
		A->ServeurProteger(L.SaisieProtectionS);
	}
	if (UHotPointProcedure* P = UHotPointProcedure::De(Conducteur))
	{
		P->ServeurSortiDeForce();
	}
	if (UHotPointEvenements* Evenements = UHotPointEvenements::Get(this))
	{
		Evenements->DiffuserVoitureSaisie(V, Conducteur);
	}
	UE_LOG(LogHotPoint, Display, TEXT("08.15 : voiture %s saisie, %s dehors"), *V->GetName(), *GetNameSafe(Conducteur));
}

void UHotPointSaisie::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	Attente += DeltaTime;
	if (Attente >= HotPointSaisieForme::PasS)
	{
		const float Dt = FMath::Min(Attente, 0.3f);
		Attente = 0.f;
		Avancer(Dt);
	}
}

void UHotPointSaisie::Avancer(float Dt)
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* GS = Monde->GetGameState();
	if (!GS)
	{
		return;
	}
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	// les voitures à regarder : celles que conduisent des voleurs recherchés, et celles qui ont déjà un compte
	TMap<AHotPointVoiture*, bool> Cas;
	for (const TPair<TWeakObjectPtr<AHotPointVoiture>, FHotPointCompteSaisie>& P : Comptes)
	{
		if (P.Key.IsValid())
		{
			Cas.Add(P.Key.Get(), false);
		}
	}
	for (const APlayerState* J : GS->PlayerArray)
	{
		const AHotPointEtatJoueur* E = Cast<AHotPointEtatJoueur>(J);
		if (E && E->EstRecherche() && E->GetEquipe() != EHotPointEquipe::Police)
		{
			if (AHotPointVoiture* V = Cast<AHotPointVoiture>(E->GetPawn()))
			{
				Cas.Add(V, true);
			}
		}
	}
	for (const TPair<AHotPointVoiture*, bool>& P : Cas)
	{
		AHotPointVoiture* V = P.Key;
		FHotPointCompteSaisie* C = Comptes.Find(V);
		if (C && C->bSaisie)
		{
			C->SaisieDepuisS += Dt;
			if (C->SaisieDepuisS < L.SaisieFermeeS)
			{
				continue;
			}
			if (V->EstPolice())
			{
				V->ServeurDefinirSaisie(0); // la police a eu le temps de la reprendre
				Comptes.Remove(V);
				continue;
			}
			bool bRegardee = false;
			for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It && !bRegardee; ++It)
			{
				const APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr;
				bRegardee = Pion && FVector::Dist(Pion->GetActorLocation(), V->GetActorLocation()) < HotPointSaisieForme::DisparaitLoinCm;
			}
			if (!bRegardee || C->SaisieDepuisS > L.SaisieFermeeS * 2.f)
			{
				Comptes.Remove(V);
				V->Destroy();
			}
			continue;
		}
		FHotPointCasSaisie S;
		S.bConducteurRecherche = P.Value;
		S.Kmh = V->GetVitesseSolKmh();
		S.Ou = V->GetActorLocation();
		// la recherche d'un policier ne coûte rien tant qu'elle roule sans compte
		S.bPoliceContre = (C || S.Kmh <= L.SaisieKmh) && PoliceContre(V);
		if (!C && !(S.bConducteurRecherche && S.bPoliceContre))
		{
			continue;
		}
		FHotPointCompteSaisie& Compte = C ? *C : Comptes.Add(V);
		if (Compter(Compte, S, Dt))
		{
			ServeurSaisir(V);
			continue;
		}
		V->ServeurDefinirSaisie(static_cast<uint8>(FMath::Clamp(FMath::CeilToInt(Compte.TenueS / FMath::Max(L.SaisieS, 0.1f) * 254.f), 0, 254)));
		if (EstVide(Compte))
		{
			Comptes.Remove(V);
		}
	}
	for (auto It = Comptes.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
}
