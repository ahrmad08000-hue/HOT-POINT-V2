// 08 (p) levier 3 : voir HotPointBudgetReseau.h

#include "Systemes/HotPointBudgetReseau.h"
#include "HotPoint.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PrimitiveComponent.h"

static TAutoConsoleVariable<int32> CVarHotPointBudgetReseau(TEXT("HotPoint.Reseau.Budget"), 1,
	TEXT("1 : le serveur règle la fréquence d'envoi des acteurs d'après Data/BudgetReseau.csv (fiche 08 (p)) ; 0 : comme avant"), ECVF_Default);

// (p) calcul du serveur (fiche 08, mesure stat dumpave du 06/12) : le squelette des joueurs était calculé sur le serveur à chaque image
// (~1 ms par joueur sur 19) alors qu'il n'y dessine rien et que les tirs se jugent sur les capsules (Weapons/HotPointTete.cpp:66).
// Serveur dédié seulement : pose et os seulement pendant un montage (coup, rechargement, arrestation : les avis d'animation et les points
// d'attache restent justes), réglage du moteur SkinnedMeshComponent.h:107.
static TAutoConsoleVariable<int32> CVarHotPointAnimServeur(TEXT("HotPoint.Serveur.AnimSansImage"), 1,
	TEXT("1 : sur un serveur dédié, les squelettes des personnages ne sont calculés que pendant un montage ; 0 : comme avant"), ECVF_Default);
// (p) levier 3 : la sphère « MapActorsCollector » du personnage du pack (ce que montre sa minicarte, interface « Get World Map Actors
// Collector » : un écran du joueur) recalculait ses chevauchements à chaque mouvement reçu du joueur (ServerMove : ~0,2 ms par mouvement
// sur un serveur dédié, mesure du 06/12). Le serveur dédié n'a pas d'écran : elle n'y calcule plus rien.
static TAutoConsoleVariable<int32> CVarHotPointCarteServeur(TEXT("HotPoint.Serveur.SansMinicarte"), 1,
	TEXT("1 : sur un serveur dédié, la sphère de minicarte des personnages du pack ne calcule plus ses chevauchements ; 0 : comme avant"), ECVF_Default);

bool UHotPointBudgetReseau::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UHotPointBudgetReseau::Charger()
{
	bCharge = true;
	const FString Chemin = FPaths::ProjectDir() / TEXT("Data/BudgetReseau.csv");
	TArray<FString> Lignes;
	if (!FFileHelper::LoadFileToStringArray(Lignes, *Chemin))
	{
		UE_LOG(LogHotPoint, Error, TEXT("Budget réseau : %s ne se lit pas"), *Chemin);
		return;
	}
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> Cases;
		Lignes[I].ParseIntoArray(Cases, TEXT(","), false);
		if (Cases.Num() < 3 || Cases[0].TrimStartAndEnd().IsEmpty())
		{
			continue;
		}
		FRegle R;
		R.Classe = Cases[0].TrimStartAndEnd();
		R.Frequence = FMath::Max(1.f, FCString::Atof(*Cases[1]));
		R.FrequenceMin = FMath::Clamp(FCString::Atof(*Cases[2]), 0.5f, R.Frequence);
		Regles.Add(R);
	}
	UE_LOG(LogHotPoint, Display, TEXT("Budget réseau : %d règles (Data/BudgetReseau.csv)"), Regles.Num());
}

void UHotPointBudgetReseau::Tick(float DeltaTime)
{
	UWorld* Monde = GetWorld();
	// le serveur seul décide (jeu seul, serveur dédié ou hôte)
	if (!Monde || Monde->GetNetMode() == NM_Client || Monde->GetNetMode() == NM_Standalone || CVarHotPointBudgetReseau.GetValueOnGameThread() == 0)
	{
		return;
	}
	const double Maintenant = Monde->GetTimeSeconds();
	if (Maintenant < Prochain)
	{
		return;
	}
	Prochain = Maintenant + 1.0;
	if (Monde->GetNetMode() == NM_DedicatedServer && CVarHotPointAnimServeur.GetValueOnGameThread() != 0)
	{
		int32 Allegees = 0;
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			TInlineComponentArray<USkeletalMeshComponent*> Squelettes(*It);
			for (USkeletalMeshComponent* S : Squelettes)
			{
				if (S->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
					|| S->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPose)
				{
					S->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesAndRefreshBonesWhenPlayingMontages;
					++Allegees;
				}
			}
		}
		if (CVarHotPointCarteServeur.GetValueOnGameThread() != 0)
		{
			for (TActorIterator<ACharacter> It(Monde); It; ++It)
			{
				TInlineComponentArray<UPrimitiveComponent*> Formes(*It);
				for (UPrimitiveComponent* F : Formes)
				{
					if (F->GetFName() == TEXT("MapActorsCollector") && F->GetGenerateOverlapEvents())
					{
						F->SetGenerateOverlapEvents(false);
						F->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						++Allegees;
					}
				}
			}
		}
		if (Allegees > 0)
		{
			UE_LOG(LogHotPoint, Display, TEXT("Calcul du serveur : %d squelettes (montage seulement) ou sphères de minicarte allégés"), Allegees);
		}
	}
	if (!bCharge)
	{
		Charger();
	}
	if (Regles.Num() == 0)
	{
		return;
	}
	int32 Nouveaux = 0;
	for (TActorIterator<AActor> It(Monde); It; ++It)
	{
		AActor* A = *It;
		if (!A->GetIsReplicated() || Regles_Faits.Contains(A))
		{
			continue;
		}
		Regles_Faits.Add(A);
		// la classe la plus précise d'abord (le plus dérivé), puis ses parents
		const FRegle* Trouvee = nullptr;
		for (const UClass* C = A->GetClass(); C && !Trouvee; C = C->GetSuperClass())
		{
			const FString Nom = C->GetName();
			for (const FRegle& R : Regles)
			{
				if (Nom.StartsWith(R.Classe))
				{
					Trouvee = &R;
					break;
				}
			}
		}
		if (Trouvee)
		{
			A->SetNetUpdateFrequency(Trouvee->Frequence);
			A->SetMinNetUpdateFrequency(Trouvee->FrequenceMin);
			++Nouveaux;
		}
	}
	if (Nouveaux > 0)
	{
		UE_LOG(LogHotPoint, Display, TEXT("Budget réseau : %d acteurs réglés (Data/BudgetReseau.csv)"), Nouveaux);
	}
}
