#include "Vehicles/Habillage/HotPointStationnement.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HotPoint.h"
#include "Net/UnrealNetwork.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

void UHotPointStationnement::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.IsGameWorld() && Monde.GetNetMode() != NM_Client && UWorld::RemovePIEPrefix(Monde.GetMapName()) == TEXT("L_VilleNeuve"))
	{
		Monde.SpawnActor<AHotPointPlacesDeRue>();
	}
}

AHotPointPlacesDeRue::AHotPointPlacesDeRue()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	SetNetUpdateFrequency(5.f);
}

void AHotPointPlacesDeRue::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPlacesDeRue, Masquees);
}

void AHotPointPlacesDeRue::BeginPlay()
{
	Super::BeginPlay();
	Recenser();
	SetActorTickEnabled(HasAuthority() && !Places.IsEmpty());
	// La première réplication peut avoir précédé BeginPlay chez l'invité.
	OnRep_Masquees();
}

void AHotPointPlacesDeRue::Recenser()
{
	// construire.py pose ces groupes hors streaming. Les étiquettes d'éditeur n'existent pas dans le jeu livré.
	TMap<FName, UInstancedStaticMeshComponent*> Groupes;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->ActorHasTag(TEXT("VilleNeuve")))
		{
			continue;
		}
		TInlineComponentArray<UInstancedStaticMeshComponent*> Composants(*It);
		for (UInstancedStaticMeshComponent* C : Composants)
		{
			if (C->GetStaticMesh() && C->GetInstanceCount() > 0)
			{
				Groupes.Add(C->GetStaticMesh()->GetFName(), C);
			}
		}
	}

	const double Echelle = HotPointCarrosserie::ReglageRue(TEXT("echelle"), 1.f);
	const float DecorPct = HotPointCarrosserie::ReglageRue(TEXT("decor_pct"), 0.f);
	int32 Decors = 0;
	const auto& Modeles = HotPointCarrosserie::Legeres();
	TArray<FName> Lignes;
	Modeles.GetKeys(Lignes);
	Lignes.Sort(FNameLexicalLess());
	int32 Types = 0;
	for (int32 Rang = 0; Rang < Lignes.Num(); ++Rang)
	{
		const FHotPointCarrosserie& Modele = Modeles.FindChecked(Lignes[Rang]);
		const FName Boite(*FString::Printf(TEXT("SM_VN_Voiture_%s"), *Modele.TypeGaree.ToString()));
		UInstancedStaticMeshComponent* Collision = Groupes.FindRef(Boite);
		if (!Collision)
		{
			continue; // le tirage des places n'utilise pas forcément toutes les carrosseries
		}
		UInstancedStaticMeshComponent* Caisse = Groupes.FindRef(Modele.Maillage.GetAssetFName());
		UInstancedStaticMeshComponent* Roues = Groupes.FindRef(Modele.MaillageRoue.GetAssetFName());
		const int32 N = Collision->GetInstanceCount();
		if (!Caisse || !Roues || Caisse->GetInstanceCount() != N || Roues->GetInstanceCount() != 4 * N)
		{
			if (GetNetMode() != NM_DedicatedServer)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Stationnement : groupes incomplets pour %s"), *Modele.Nom);
				continue;
			}
			// Les maillages sans collision peuvent être absents du serveur dédié.
			Caisse = Roues = nullptr;
		}
		// Une écriture par groupe d’instances, y compris les places de décor. Le matériau lit la poussière en canal 3.
		if (Caisse && Modele.LaqueRue.A > 0.f && GetNetMode() != NM_DedicatedServer)
		{
			const auto& L = Modele.LaqueRue;
			Caisse->SetCustomPrimitiveDataVector4(0, FVector4(L.R, L.G, L.B, 0.f));
		}
		++Types;
		for (int32 I = 0; I < N; ++I)
		{
			FTransform Sol, Visuel;
			if (!Collision->GetInstanceTransform(I, Sol, true) ||
				(Caisse && (!Caisse->GetInstanceTransform(I, Visuel, true) || !Sol.GetLocation().Equals(Visuel.GetLocation(), 1.0))))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Stationnement : positions incohérentes pour %s, place %d"), *Modele.Nom, I);
				continue;
			}
			// Identifiant indépendant de l'ordre des acteurs et des groupes manquants sur cette machine.
			FPlace& P = Places.Add((Rang << 16) | I);
			P.Ligne = Lignes[Rang];
			P.Index = I;
			P.Sol = Sol;
			P.Collision = Collision;
			P.Caisse = Caisse;
			P.Roues = Roues;
			P.Agrandir(Echelle);
			// (le même tirage partout : le lieu, à 10 cm près)
			const uint32 Tirage = GetTypeHash(FIntVector(FMath::RoundToInt32(Sol.GetLocation().X / 10.0), FMath::RoundToInt32(Sol.GetLocation().Y / 10.0), 2712));
			P.bDecor = static_cast<float>(FMath::Abs(FRandomStream(static_cast<int32>(Tirage)).FRand())) * 100.f < DecorPct;
			Decors += P.bDecor ? 1 : 0;
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("Stationnement : %d places (%d de décor), %d modèles de rue (%s)"),
		Places.Num(), Decors, Types, HasAuthority() ? TEXT("serveur") : TEXT("invité"));
}

void AHotPointPlacesDeRue::FPlace::Agrandir(double K)
{
	if (FMath::IsNearlyEqual(K, 1.0))
	{
		return;
	}
	UInstancedStaticMeshComponent* C[] = { Collision.Get(), Caisse.Get(), Roues.Get() };
	for (int32 N = 0; N < 6; ++N)
	{
		UInstancedStaticMeshComponent* I = C[FMath::Min(2, N)];
		const int32 Numero = N < 2 ? Index : 4 * Index + N - 2;
		FTransform T;
		if (I && I->GetInstanceTransform(Numero, T, true))
		{
			T.SetLocation(Sol.GetLocation() + (T.GetLocation() - Sol.GetLocation()) * K);
			T.SetScale3D(T.GetScale3D() * K);
			I->UpdateInstanceTransform(Numero, T, true, false, true);
			I->MarkRenderStateDirty();
		}
	}
	Sol.SetScale3D(Sol.GetScale3D() * K);
}

bool AHotPointPlacesDeRue::FPlace::Masquer(bool bMasquer)
{
	if (bMasquee == bMasquer)
	{
		return true;
	}
	// voitures_s2.py conserve l'ordre des boîtes, une caisse puis quatre roues consécutives par place.
	// L'échelle nulle retire le corps physique (FInstancedMeshComponentBodies::UpdateTransform, UE 5.9)
	// sans réordonner les instances. On rétablit ensuite les transformations locales exactes.
	UInstancedStaticMeshComponent* C[] = { Collision.Get(), Caisse.Get(), Roues.Get() };
	const int32 N = C[1] ? 6 : 1;
	auto Composant = [&C](int32 K) { return C[FMath::Min(2, K)]; };
	auto Instance = [this](int32 K) { return K < 2 ? Index : 4 * Index + K - 2; };
	for (int32 K = 0; K < N; ++K)
	{
		if (!Composant(K) || !Composant(K)->IsValidInstance(Instance(K)) ||
			(bMasquer && !Composant(K)->GetInstanceTransform(Instance(K), Origines[K], false)))
		{
			return false;
		}
	}
	for (int32 K = 0; K < N; ++K)
	{
		FTransform T = Origines[K];
		if (bMasquer)
		{
			T.SetScale3D(FVector::ZeroVector);
		}
		if (!Composant(K)->UpdateInstanceTransform(Instance(K), T, false, K < 2 || K == N - 1, true))
		{
			for (int32 J = 0; J < K; ++J)
			{
				FTransform Avant = Origines[J];
				if (bMasquee) Avant.SetScale3D(FVector::ZeroVector);
				Composant(J)->UpdateInstanceTransform(Instance(J), Avant, false, true, true);
			}
			return false;
		}
	}
	bMasquee = bMasquer;
	return true;
}

void AHotPointPlacesDeRue::OnRep_Masquees()
{
	TSet<int32> Actives;
	Actives.Append(Masquees);
	for (auto& Paire : Places)
	{
		Paire.Value.Masquer(Actives.Contains(Paire.Key));
	}
}

bool AHotPointPlacesDeRue::Activer(int32 Id, FPlace& Place)
{
	const FTransform Pose(Place.Sol.GetRotation(), Place.Sol.GetLocation() + FVector(0, 0, 60));
	// Un joueur peut apparaître tout près, ou une autre voiture déborder sur cette place.
	FCollisionObjectQueryParams Objets(ECC_Pawn);
	Objets.AddObjectTypesToQuery(ECC_Vehicle);
	// 27/12 : la place de CE modèle, un peu réduite (la boîte commune, plus longue, touchait la voisine : la voiture restait du décor)
	const UInstancedStaticMeshComponent* Boite = Place.Collision.Get();
	const FVector Demi = Boite && Boite->GetStaticMesh() ? Boite->GetStaticMesh()->GetBoundingBox().GetExtent() * Place.Sol.GetScale3D().GetAbs() : GetDefault<AHotPointVoiture>()->DemiBoiteCm;
	if (GetWorld()->OverlapAnyTestByObjectType(Pose.GetLocation(), Pose.GetRotation(), Objets,
		FCollisionShape::MakeBox(FVector(0.92 * Demi.X, 0.9 * Demi.Y, 30.0))) || !Place.Masquer(true))
	{
		return false;
	}
	AHotPointVoiture* V = GetWorld()->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Pose, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!V)
	{
		Place.Masquer(false);
		return false;
	}
	V->bGaree = true;
	V->bModeleDeRue = true;
	V->PreparerModele(Place.Ligne);
	V->FinishSpawning(Pose);
	if (!IsValid(V) || !V->EstVoitureValide())
	{
		if (IsValid(V)) V->Destroy();
		Place.Masquer(false);
		return false;
	}
	Place.Voiture = V;
	Masquees.Add(Id);
	ForceNetUpdate();
	UE_LOG(LogHotPoint, Log, TEXT("Stationnement : place %d activée, %s (%s)"), Id, *V->GetNomCarrosserie(), *V->GetName());
	return true;
}

bool AHotPointPlacesDeRue::FPlace::PeutRanger() const
{
	// Laisser la gestion des dégâts et des épaves au véhicule. Une voiture prise reste dans le monde
	// même après la descente du conducteur. Seul le retour réparé la marque de nouveau garée.
	const AHotPointVoiture* V = Voiture.Get();
	if (!V || !V->bGaree || V->GetController() || V->GetConducteur() || V->EstMoteurCasse() ||
		FVector::DistSquared2D(V->GetActorLocation(), Sol.GetLocation()) > FMath::Square(50.0))
	{
		return false;
	}
	const UHotPointDegatsVoiture* D = UHotPointDegatsVoiture::De(V);
	return D && D->GetVie() >= UHotPointDegatsVoiture::Ligne().Vie;
}

void AHotPointPlacesDeRue::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TArray<FVector, TInlineAllocator<16>> Pietons;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		const ACharacter* P = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		if (P && !P->IsHidden())
		{
			Pietons.Add(P->GetActorLocation());
		}
	}
	const double Activation = 100.0 * HotPointCarrosserie::ReglageRue(TEXT("activation_m"), 8.f);
	// Une seule création par passage, la plus proche en premier. Les deux rayons évitent les
	// apparitions et disparitions répétées quand le joueur marche le long des places.
	TArray<TPair<double, int32>, TInlineAllocator<16>> Proches;
	for (auto& Paire : Places)
	{
		FPlace& P = Paire.Value;
		double Distance = TNumericLimits<double>::Max();
		for (const FVector& Position : Pietons)
		{
			Distance = FMath::Min(Distance, FVector::DistSquared(Position, P.Sol.GetLocation()));
		}
		if (!P.bMasquee && !P.bDecor && Distance < FMath::Square(Activation))
		{
			Proches.Emplace(Distance, Paire.Key);
		}
		else if (P.bMasquee && (!P.Voiture.IsValid() || (Distance > FMath::Square(2000.0) && P.PeutRanger())))
		{
			if (!P.Masquer(false)) continue;
			if (P.Voiture.IsValid()) P.Voiture->Destroy();
			P.Voiture.Reset();
			Masquees.RemoveSingleSwap(Paire.Key);
			ForceNetUpdate();
			UE_LOG(LogHotPoint, Log, TEXT("Stationnement : place %d rendue au décor"), Paire.Key);
		}
	}
	Proches.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
	for (const auto& Proche : Proches)
	{
		// Une place bloquée par un passant ne doit pas retarder toutes les autres.
		if (Activer(Proche.Value, Places.FindChecked(Proche.Value)))
		{
			break;
		}
	}
}
