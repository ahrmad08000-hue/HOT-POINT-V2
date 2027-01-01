#include "Partie/HotPointPointsApparition.h"

#include "HotPoint.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Train/HotPointTrain.h"

namespace HotPointPointsApparitionDetail
{
	const TCHAR* CarteVilleNeuve = TEXT("L_VilleNeuve");

	FName Etiquette(const FString& Type)
	{
		if (Type == TEXT("VOLEUR_REAPPARITION")) return FName(TEXT("HotPoint.Reapparition.Voleur"));
		if (Type == TEXT("POLICE_COMMISSARIAT")) return FName(TEXT("HotPoint.Reapparition.Police"));
		if (Type == TEXT("VOLEUR_DEPART")) return FName(TEXT("HotPoint.Depart.Voleur"));
		return NAME_None;
	}

	FString CheminParDefaut()
	{
		return FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/VilleNeuve/PointsApparition.csv"));
	}

	static FAutoConsoleCommandWithWorld CmdCompter(TEXT("HotPoint.Monde.Apparition"),
		TEXT("Écrit au journal les points d'apparition posés dans ce monde (par étiquette) et les refusés"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			TMap<FName, int32> N;
			for (TActorIterator<ATargetPoint> It(Monde); It; ++It)
			{
				for (const FName& T : It->Tags) { ++N.FindOrAdd(T); }
			}
			const UHotPointPointsApparition* S = Monde ? Monde->GetSubsystem<UHotPointPointsApparition>() : nullptr;
			for (const TPair<FName, int32>& P : N)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("APPARITION : %s : %d points"), *P.Key.ToString(), P.Value);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("APPARITION : %d refuses"), S ? S->GetRefuses() : -1);
		}));

	// 08.2 (10/12, fiche 08 (u)) : contrôle du commissariat creux, sur les points police POSÉS (serveur) et les lignes
	// CHEMIN_COMMISSARIAT (étapes de chaque sortie, nom CHEMIN_<SORTIE>_<n>, dans l'ordre de n ; la dernière est dehors) et
	// VUE_COMMISSARIAT (yeux d'un voleur sur le trottoir, face à une porte) du même CSV.
	//  - chemins : depuis chaque point police, une capsule de 42 x 90 cm balayée d'étape en étape jusque dehors ne touche rien ;
	//  - vues : aucun rayon dégagé de chaque œil (1,6 m) vers chaque point police (à 1,0 et 1,6 m du sol).
	// Écrit « COMMISSARIAT : VERT » ou « COMMISSARIAT : ROUGE » et chaque défaut.
	static FAutoConsoleCommandWithWorld CmdCommissariat(TEXT("HotPoint.Monde.Commissariat"),
		TEXT("Contrôle du commissariat : chemins libres de chaque point police vers les 3 sorties, aucune vue du trottoir sur la salle"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			TArray<FString> Lignes;
			if (!Monde || !FFileHelper::LoadFileToStringArray(Lignes, *CheminParDefaut()))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("COMMISSARIAT : ROUGE : CSV illisible"));
				return;
			}
			FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointCommissariat), false);
			auto SolSous = [Monde, &Params](const FVector& P, const double Haut) -> double
			{
				FHitResult H;
				return Monde->LineTraceSingleByChannel(H, P + FVector(0, 0, Haut), P - FVector(0, 0, 2000), ECC_Visibility, Params)
					? H.ImpactPoint.Z : P.Z;
			};
			TMap<FString, TArray<TPair<int32, FVector>>> Etapes;
			TArray<FVector> Yeux;
			for (int32 I = 1; I < Lignes.Num(); ++I)
			{
				TArray<FString> C;
				Lignes[I].TrimStartAndEnd().ParseIntoArray(C, TEXT(","), false);
				if (C.Num() < 6)
				{
					continue;
				}
				const FVector P(FCString::Atof(*C[2]) * 100.0, FCString::Atof(*C[3]) * 100.0, FCString::Atof(*C[4]) * 100.0);
				if (C[1] == TEXT("CHEMIN_COMMISSARIAT"))
				{
					FString Sortie, Rang;
					C[0].RightChop(7).Split(TEXT("_"), &Sortie, &Rang, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
					const bool bDedans = C.Num() >= 7 && C[6].EndsWith(TEXT("_SALLE"));
					Etapes.FindOrAdd(Sortie).Add({FCString::Atoi(*Rang), FVector(P.X, P.Y, SolSous(P, bDedans ? 200 : 4000) + 100.0)});
				}
				else if (C[1] == TEXT("VUE_COMMISSARIAT"))
				{
					Yeux.Add(FVector(P.X, P.Y, SolSous(P, 4000) + 160.0));
				}
			}
			TArray<FVector> Police;
			for (TActorIterator<ATargetPoint> It(Monde); It; ++It)
			{
				if (It->Tags.Contains(FName(TEXT("HotPoint.Reapparition.Police"))))
				{
					Police.Add(It->GetActorLocation());
				}
			}
			int32 Defauts = 0;
			if (Police.Num() != 8 || Etapes.Num() != 3 || Yeux.Num() == 0)
			{
				++Defauts;
				UE_LOG(LogHotPoint, Warning, TEXT("COMMISSARIAT : %d points police (8 attendus), %d sorties (3), %d yeux"), Police.Num(), Etapes.Num(), Yeux.Num());
			}
			const FCollisionShape Capsule = FCollisionShape::MakeCapsule(42.f, 90.f);
			for (TPair<FString, TArray<TPair<int32, FVector>>>& S : Etapes)
			{
				S.Value.Sort([](const TPair<int32, FVector>& A, const TPair<int32, FVector>& B) { return A.Key < B.Key; });
				for (const FVector& Depart : Police)
				{
					FVector De = Depart;
					for (const TPair<int32, FVector>& E : S.Value)
					{
						FHitResult H;
						if (Monde->SweepSingleByChannel(H, De, E.Value, FQuat::Identity, ECC_Pawn, Capsule, Params))
						{
							++Defauts;
							UE_LOG(LogHotPoint, Warning, TEXT("COMMISSARIAT : chemin %s bouche depuis (%.1f ; %.1f) vers l'etape %d, en (%.1f ; %.1f ; %.1f) par %s"),
								*S.Key, Depart.X / 100, Depart.Y / 100, E.Key, H.ImpactPoint.X / 100, H.ImpactPoint.Y / 100, H.ImpactPoint.Z / 100, *GetNameSafe(H.GetActor()));
							break;
						}
						De = E.Value;
					}
				}
			}
			for (const FVector& Oeil : Yeux)
			{
				for (const FVector& Pt : Police)
				{
					for (const double Dz : {0.0, 60.0})
					{
						FHitResult H;
						if (!Monde->LineTraceSingleByChannel(H, Oeil, Pt + FVector(0, 0, Dz), ECC_Visibility, Params))
						{
							++Defauts;
							UE_LOG(LogHotPoint, Warning, TEXT("COMMISSARIAT : le trottoir (%.1f ; %.1f) voit le point police (%.1f ; %.1f)"),
								Oeil.X / 100, Oeil.Y / 100, Pt.X / 100, Pt.Y / 100);
						}
					}
				}
			}
			UE_LOG(LogHotPoint, Warning, TEXT("COMMISSARIAT : %s (%d points police, %d sorties, %d yeux, %d defauts)"),
				Defauts == 0 ? TEXT("VERT") : TEXT("ROUGE"), Police.Num(), Etapes.Num(), Yeux.Num(), Defauts);
		}));
}

bool UHotPointPointsApparition::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointPointsApparition::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_Client || !Monde.GetMapName().EndsWith(HotPointPointsApparitionDetail::CarteVilleNeuve))
	{
		return;
	}
	Poser(HotPointPointsApparitionDetail::CheminParDefaut());
}

TMap<FString, int32> UHotPointPointsApparition::Poser(const FString& CheminCsv)
{
	TMap<FString, int32> Poses;
	UWorld* Monde = GetWorld();
	TArray<FString> Lignes;
	if (bPoses || !Monde || !FFileHelper::LoadFileToStringArray(Lignes, *CheminCsv))
	{
		if (!bPoses)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("APPARITION : %s ne se lit pas"), *CheminCsv);
		}
		return Poses;
	}
	bPoses = true;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HotPointApparition), false);
	const FCollisionShape Joueur = FCollisionShape::MakeCapsule(34.f, 88.f);
	// DA8 (31/12) : le sol se cherche depuis 40 m ; le viaduc du train, au-dessus de la rue, ne doit pas la cacher. La place
	// debout, elle, se vérifie avec le train (un pilier gêne).
	FCollisionQueryParams ParamsSol = Params;
	for (TActorIterator<AActor> It(Monde); It; ++It)
	{
		const AStaticMeshActor* Decor = Cast<AStaticMeshActor>(*It);
		const UStaticMesh* Maillage = Decor ? Decor->GetStaticMeshComponent()->GetStaticMesh() : nullptr;
		if (It->IsA<AHotPointTrain>() || (Maillage && Maillage->GetPathName().StartsWith(TEXT("/Game/VilleNeuve/Train/"))))
		{
			ParamsSol.AddIgnoredActor(*It);
		}
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> C;
		Lignes[I].TrimStartAndEnd().ParseIntoArray(C, TEXT(","), false);
		if (C.Num() < 6)
		{
			continue;
		}
		const FName Etiquette = HotPointPointsApparitionDetail::Etiquette(C[1]);
		if (Etiquette.IsNone())
		{
			continue;
		}
		const FVector Prevu(FCString::Atof(*C[2]) * 100.0, FCString::Atof(*C[3]) * 100.0, FCString::Atof(*C[4]) * 100.0);
		// 08.2 (10/12) : un point « dedans » (quartier en _SALLE : salle du commissariat) cherche son sol depuis 2 m au-dessus de sa
		// hauteur prévue, sous le plafond ; les autres depuis 40 m (dehors, au-dessus des arbres et des objets)
		const bool bDedans = C.Num() >= 7 && C[6].EndsWith(TEXT("_SALLE"));
		FHitResult Sol;
		const bool bSol = Monde->LineTraceSingleByChannel(Sol, Prevu + FVector(0, 0, bDedans ? 200 : 4000), Prevu - FVector(0, 0, 2000), ECC_Visibility, ParamsSol);
		FString Raison;
		if (!bSol)
		{
			Raison = TEXT("aucun sol");
		}
		else if (C.Num() >= 9 && !C[7].IsEmpty())
		{
			// la ville a du relief : le sol du point se compare à celui de la chaussée d'à côté (trottoir : quelques cm plus haut)
			const FVector Route(FCString::Atof(*C[7]) * 100.0, FCString::Atof(*C[8]) * 100.0, Prevu.Z);
			FHitResult SolRoute;
			if (!Monde->LineTraceSingleByChannel(SolRoute, Route + FVector(0, 0, 4000), Route - FVector(0, 0, 2000), ECC_Visibility, ParamsSol))
			{
				Raison = TEXT("aucune chaussee sous le point de la route");
			}
			else if (FMath::Abs(Sol.ImpactPoint.Z - SolRoute.ImpactPoint.Z) > 150.0)
			{
				Raison = FString::Printf(TEXT("sol a %.1f m de celui de la chaussee (toit, objet ou talus : %s)"),
					(Sol.ImpactPoint.Z - SolRoute.ImpactPoint.Z) / 100.0, *GetNameSafe(Sol.GetActor()));
			}
		}
		else if (Sol.ImpactPoint.Z > Prevu.Z + 250.0)
		{
			Raison = FString::Printf(TEXT("sol a %.1f m au-dessus du prevu (toit ou objet : %s)"), (Sol.ImpactPoint.Z - Prevu.Z) / 100.0, *GetNameSafe(Sol.GetActor()));
		}
		const FVector Centre = bSol ? Sol.ImpactPoint + FVector(0, 0, 100.0) : Prevu;
		if (Raison.IsEmpty() && Monde->OverlapBlockingTestByChannel(Centre, FQuat::Identity, ECC_Pawn, Joueur, Params))
		{
			Raison = TEXT("pas la place d'un joueur debout");
		}
		if (!Raison.IsEmpty())
		{
			++Refuses;
			UE_LOG(LogHotPoint, Display, TEXT("APPARITION : %s refuse : %s"), *C[0], *Raison);
			continue;
		}
		FActorSpawnParameters P;
		P.Name = MakeUniqueObjectName(Monde->PersistentLevel, ATargetPoint::StaticClass(), FName(*C[0]));
		P.ObjectFlags |= RF_Transient;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ATargetPoint* Point = Monde->SpawnActor<ATargetPoint>(Centre, FRotator(0.0, FCString::Atof(*C[5]), 0.0), P))
		{
			Point->Tags.Add(Etiquette);
			// Le lacet suit la rue. Conserver son côté pour garer la voiture vers la chaussée.
			if (C[1] == TEXT("VOLEUR_DEPART") && C.Num() >= 9)
			{
				const FVector Route(FCString::Atof(*C[7]) * 100., FCString::Atof(*C[8]) * 100., Prevu.Z);
				Point->Tags.Add(FVector::DotProduct(Route - Prevu, Point->GetActorRightVector()) > 0.
					? TEXT("HotPoint.Route.Droite") : TEXT("HotPoint.Route.Gauche"));
			}
			++Poses.FindOrAdd(C[1]);
		}
	}
	FString Bilan;
	for (const TPair<FString, int32>& P : Poses)
	{
		Bilan += FString::Printf(TEXT("%s %d ; "), *P.Key, P.Value);
	}
	UE_LOG(LogHotPoint, Warning, TEXT("APPARITION : poses : %s%d refuses (%s)"), *Bilan, Refuses, *CheminCsv);
	return Poses;
}
