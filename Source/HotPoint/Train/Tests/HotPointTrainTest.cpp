// DA8 : essais du train (fiche TASKS/DA8-train.md).
//   HotPoint.DA8.Horaire : les tables ; la marche des rames (arrêts exacts, vitesse jamais dépassée, sans saut), les deux rames de
//                          la boucle ne se rattrapent jamais, les arrêts tiennent sur la ligne
//   HotPoint.DA8.Reseau  : ville neuve, hôte et invité à 60 ms par sens et 1 % de pertes : les trois rames chez les deux, au même
//                          endroit au même instant
//   HotPoint.DA8.Gabarit : ville neuve dans l'éditeur : une voiture parcourt les deux lignes, rien ne doit dépasser sur son passage

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetCompilingManager.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Train/HotPointTrain.h"
#include "Train/HotPointTrainTables.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA8Horaire, "HotPoint.DA8.Horaire",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDA8Horaire::RunTest(const FString&)
{
	FHotPointReseauFerre Reseau;
	if (!TestTrue(TEXT("tables du train lues"), Reseau.Lire()))
	{
		return false;
	}
	TestEqual(TEXT("deux lignes"), Reseau.Voies.Num(), 2);
	TestEqual(TEXT("trois rames"), Reseau.Rames.Num(), 3);
	TArray<TPair<const FHotPointRame*, FHotPointHoraire>> Horaires;
	for (const FHotPointRame& R : Reseau.Rames)
	{
		const FHotPointVoie* Voie = Reseau.Voies.Find(R.Ligne);
		if (!TestNotNull(TEXT("la ligne de la rame"), Voie))
		{
			return false;
		}
		const FHotPointHoraire H = Reseau.Horaire(R);
		Horaires.Emplace(&R, H);
		const double Rame = R.Voitures.Num() * AHotPointTrain::LongueurVoiture + (R.Voitures.Num() - 1) * AHotPointTrain::EcartVoitures;
		AddInfo(FString::Printf(TEXT("%s : ligne %.0f m, %d trajets, tour de %.0f s"), *R.Nom.ToString(), Voie->Longueur / 100.0, H.Trajets.Num(), H.Cycle));
		TestTrue(FString::Printf(TEXT("%s : un tour entre 3 et 9 minutes"), *R.Nom.ToString()), H.Cycle > 180.0 && H.Cycle < 540.0);

		constexpr double Pas = 0.1;
		double Avant = H.A(0.0).S, Saut = 0.0, Allure = 0.0, Ecart = 0.0;
		TSet<int32> Vus;
		for (double T = Pas; T < H.Cycle * 2.0; T += Pas)
		{
			const FHotPointEtatTrain E = H.A(T);
			double D = FMath::Abs(E.S - Avant);
			D = Voie->bFermee ? FMath::Min(D, FMath::Abs(Voie->Longueur - D)) : D;
			Saut = FMath::Max(Saut, D);
			Allure = FMath::Max(Allure, FMath::Abs(E.Vitesse));
			Avant = E.S;
			if (E.Arret != INDEX_NONE)
			{
				Vus.Add(E.Arret);
				Ecart = FMath::Max(Ecart, FMath::Abs(E.S - (*Reseau.Arrets.Find(R.Ligne))[E.Arret].Value));
				if (!Voie->bFermee)
				{
					TestTrue(TEXT("la navette à quai tient sur la ligne"), E.S - Rame / 2.0 >= 0.0 && E.S + Rame / 2.0 <= Voie->Longueur);
				}
			}
		}
		TestTrue(FString::Printf(TEXT("%s : jamais de saut (%.0f cm au plus en 0,1 s)"), *R.Nom.ToString(), Saut), Saut <= R.Vitesse * Pas + 5.0);
		TestTrue(FString::Printf(TEXT("%s : jamais plus vite que prévu"), *R.Nom.ToString()), Allure <= R.Vitesse + 1.0);
		TestTrue(FString::Printf(TEXT("%s : à quai pile à l'arrêt (%.1f cm)"), *R.Nom.ToString(), Ecart), Ecart < 1.0);
		TestEqual(FString::Printf(TEXT("%s : tous les arrêts desservis"), *R.Nom.ToString()), Vus.Num(), Reseau.Arrets.Find(R.Ligne)->Num());

		// à quelle heure (HotPoint.Train.Heure) la rame est à chaque quai, portes ouvertes : pour les photos
		for (int32 I = 0; I < Reseau.Arrets.Find(R.Ligne)->Num(); ++I)
		{
			for (double T = 0.0; T < H.Cycle; T += 0.5)
			{
				const FHotPointEtatTrain E = H.A(T + R.Decalage * H.Cycle);
				if (E.Arret == I && E.Depuis >= 6.0 && E.Reste >= 6.0)
				{
					AddInfo(FString::Printf(TEXT("QUAI %s %s heure %.1f"), *R.Nom.ToString(), *(*Reseau.Arrets.Find(R.Ligne))[I].Key.ToString(), T));
					break;
				}
			}
		}
	}

	// les deux rames de la boucle : jamais l'une dans l'autre
	const FHotPointVoie* Boucle = Reseau.Voies.Find(TEXT("BOUCLE"));
	TArray<int32> Deux;
	for (int32 I = 0; I < Horaires.Num(); ++I)
	{
		if (Horaires[I].Key->Ligne == TEXT("BOUCLE"))
		{
			Deux.Add(I);
		}
	}
	if (TestEqual(TEXT("deux rames sur la boucle"), Deux.Num(), 2) && Boucle)
	{
		const auto& A = Horaires[Deux[0]];
		const auto& B = Horaires[Deux[1]];
		double Mini = Boucle->Longueur;
		for (double T = 0.0; T < A.Value.Cycle * 2.0; T += 0.5)
		{
			const double D = FMath::Abs(A.Value.A(T + A.Key->Decalage * A.Value.Cycle).S - B.Value.A(T + B.Key->Decalage * B.Value.Cycle).S);
			Mini = FMath::Min(Mini, FMath::Min(D, Boucle->Longueur - D));
		}
		AddInfo(FString::Printf(TEXT("rames de la boucle : au plus près à %.0f m (milieu à milieu)"), Mini / 100.0));
		TestTrue(TEXT("jamais à moins de 200 m l'une de l'autre"), Mini > 20000.0);
	}
	return true;
}

namespace
{
	/** Les points d'apparition près de la voie (PointsApparition.csv) sont posés chez l'hôte, et aucun sur le viaduc : le sol
	 *  se cherche depuis le ciel, le train ne doit pas le cacher. */
	void VerifierApparition(FAutomationTestBase& Test, UWorld& Monde)
	{
		FHotPointReseauFerre Reseau;
		TArray<FString> Lignes;
		if (!Test.TestTrue(TEXT("tables et points d'apparition lus"), Reseau.Lire()
			&& FFileHelper::LoadFileToStringArray(Lignes, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/VilleNeuve/PointsApparition.csv")))))
		{
			return;
		}
		TArray<FVector> Voie;    // la voie à l'air libre, un point par mètre
		for (const TPair<FName, FHotPointVoie>& V : Reseau.Voies)
		{
			for (double S = 0.0; S < V.Value.Longueur; S += 100.0)
			{
				if (!V.Value.DansTunnel(S))
				{
					FVector Point, Sens;
					V.Value.A(S, Point, Sens);
					Voie.Add(Point);
				}
			}
		}
		TArray<FVector> Poses;
		for (TActorIterator<ATargetPoint> It(&Monde); It; ++It)
		{
			Poses.Add(It->GetActorLocation());
		}
		// refusé même sans le train (sol sur un toit, place prise par un objet) : ce n'est pas le train qui le fait perdre
		FCollisionQueryParams Sans(TEXT("HotPointDA8"), false);
		for (TActorIterator<AActor> It(&Monde); It; ++It)
		{
			const AStaticMeshActor* Decor = Cast<AStaticMeshActor>(*It);
			const UStaticMesh* Maillage = Decor ? Decor->GetStaticMeshComponent()->GetStaticMesh() : nullptr;
			if (It->IsA<AHotPointTrain>() || (Maillage && Maillage->GetPathName().StartsWith(TEXT("/Game/VilleNeuve/Train/"))))
			{
				Sans.AddIgnoredActor(*It);
			}
		}
		auto RefuseSansTrain = [&Monde, &Sans](const FVector2D& Point, const FVector2D& Route, double Z)
		{
			FHitResult Sol, SolRoute;
			return !Monde.LineTraceSingleByChannel(Sol, FVector(Point, Z + 4000.0), FVector(Point, Z - 2000.0), ECC_Visibility, Sans)
				|| !Monde.LineTraceSingleByChannel(SolRoute, FVector(Route, Z + 4000.0), FVector(Route, Z - 2000.0), ECC_Visibility, Sans)
				|| FMath::Abs(Sol.ImpactPoint.Z - SolRoute.ImpactPoint.Z) > 150.0
				|| Monde.OverlapBlockingTestByChannel(Sol.ImpactPoint + FVector(0.0, 0.0, 100.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f), Sans);
		};
		int32 Pres = 0, DejaRefuses = 0;
		TArray<FString> Manquants;
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			TArray<FString> C;
			Lignes[I].TrimStartAndEnd().ParseIntoArray(C, TEXT(","), false);
			if (C.Num() < 9)
			{
				continue;
			}
			const FVector2D Point(FCString::Atof(*C[2]) * 100.0, FCString::Atof(*C[3]) * 100.0);
			const FVector2D Route(FCString::Atof(*C[7]) * 100.0, FCString::Atof(*C[8]) * 100.0);
			const FVector* Rail = Voie.FindByPredicate([&](const FVector& P)
			{
				return FVector2D::Distance(FVector2D(P), Point) < 450.0 || FVector2D::Distance(FVector2D(P), Route) < 450.0;
			});
			if (!Rail)
			{
				continue;
			}
			++Pres;
			const FVector* Pose = Poses.FindByPredicate([&](const FVector& P) { return FVector2D::Distance(FVector2D(P), Point) < 50.0; });
			if (!Pose && RefuseSansTrain(Point, Route, FCString::Atof(*C[4]) * 100.0))
			{
				++DejaRefuses;
			}
			else if (!Pose || (Rail->Z > 400.0 && Pose->Z > Rail->Z - 150.0))
			{
				Manquants.Add(C[0] + (Pose ? TEXT(" (sur la voie)") : TEXT(" (refusé)")));
			}
		}
		Test.AddInfo(FString::Printf(TEXT("points d'apparition près de la voie : %d, refusés même sans le train : %d, perdus ou sur la voie à cause de lui : %s"), Pres,
			DejaRefuses, Manquants.Num() ? *FString::Join(Manquants, TEXT(", ")) : TEXT("aucun")));
		Test.TestTrue(TEXT("des points près de la voie"), Pres > 10);
		Test.TestEqual(TEXT("aucun point d'apparition perdu ni posé sur la voie"), Manquants.Num(), 0);
	}

	/** Compare les rames du serveur et de l'invité pendant 40 s. */
	class FHotPointDA8Comparer : public IAutomationLatentCommand
	{
	public:
		explicit FHotPointDA8Comparer(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			UWorld* Serveur = nullptr;
			UWorld* Client = nullptr;
			for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
			{
				UWorld* W = Contexte.World();
				if (Contexte.WorldType == EWorldType::PIE && W)
				{
					(W->GetNetMode() == NM_Client ? Client : Serveur) = W;
				}
			}
			const double Maintenant = FPlatformTime::Seconds();
			TMap<FName, AHotPointTrain*> ChezServeur, ChezClient;
			for (auto [Monde, Liste] : { TPair<UWorld*, TMap<FName, AHotPointTrain*>*>(Serveur, &ChezServeur), TPair<UWorld*, TMap<FName, AHotPointTrain*>*>(Client, &ChezClient) })
			{
				if (Monde)
				{
					for (TActorIterator<AHotPointTrain> It(Monde); It; ++It)
					{
						if (It->NombreVoitures() > 0)
						{
							Liste->Add(It->Rame, *It);
						}
					}
				}
			}
			if (Debut == 0.0)
			{
				if (ChezServeur.Num() == 3 && ChezClient.Num() == 3)
				{
					Debut = Maintenant;
				}
				else if (Maintenant - Depart > 180.0)
				{
					Test->AddError(FString::Printf(TEXT("rames après 180 s : %d chez l'hôte, %d chez l'invité (3 attendues)"), ChezServeur.Num(), ChezClient.Num()));
					return true;
				}
				return false;
			}
			const double Ecoule = Maintenant - Debut;
			if (Ecoule < 6.0)     // l'heure de l'invité se cale
			{
				return false;
			}
			for (const TPair<FName, AHotPointTrain*>& P : ChezServeur)
			{
				AHotPointTrain* const* C = ChezClient.Find(P.Key);
				if (!C)
				{
					continue;
				}
				const FVector A = P.Value->Voiture(0)->Pivot->GetComponentLocation();
				const FVector B = (*C)->Voiture(0)->Pivot->GetComponentLocation();
				const double D = FVector::Dist(A, B) / 100.0;
				Pire = FMath::Max(Pire, D);
				Somme += D;
				++Mesures;
				if (FMath::Abs(P.Value->Etat().Vitesse) > 500.0)
				{
					++EnMarche;
				}
			}
			if (Ecoule < 40.0)
			{
				return false;
			}
			const double Moyenne = Mesures > 0 ? Somme / Mesures : 0.0;
			Test->AddInfo(FString::Printf(TEXT("écart hôte / invité : moyen %.2f m, pire %.2f m sur %d mesures (%d en marche)"), Moyenne, Pire, Mesures, EnMarche));
			Test->TestTrue(TEXT("des mesures en marche"), EnMarche > 100);
			Test->TestTrue(TEXT("écart moyen sous 0,6 m"), Moyenne < 0.6);
			Test->TestTrue(TEXT("pire écart sous 1,5 m"), Pire < 1.5);
			if (Serveur)
			{
				VerifierApparition(*Test, *Serveur);
			}
			return true;
		}

	private:
		FAutomationTestBase* Test;
		double Depart = FPlatformTime::Seconds();
		double Debut = 0.0;
		double Pire = 0.0;
		double Somme = 0.0;
		int32 Mesures = 0;
		int32 EnMarche = 0;
	};
}

namespace
{
	/** Une voiture (14 × 3 m, de 0,35 à 4,20 m au-dessus du rail), placée comme AHotPointTrain::PlaceVoiture, tous les 2 m. */
	class FHotPointDA8Passer : public IAutomationLatentCommand
	{
	public:
		explicit FHotPointDA8Passer(FAutomationTestBase* InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			if (Images == 0)
			{
				FAssetCompilingManager::Get().FinishAllCompilation();    // les collisions des maillages doivent être prêtes
			}
			if (++Images < 30)
			{
				return false;
			}
			UWorld* Monde = GEditor->GetEditorWorldContext().World();
			FHotPointReseauFerre Reseau;
			if (!Monde || !Reseau.Lire())
			{
				Test->AddError(TEXT("pas de monde ou pas de tables"));
				return true;
			}

			// les trois rames posées, avec leurs maillages
			int32 Rames = 0;
			for (TActorIterator<AHotPointTrain> It(Monde); It; ++It)
			{
				const FHotPointRame* R = Reseau.Rame(It->Rame);
				Test->TestNotNull(FString::Printf(TEXT("%s : une ligne dans Train_Rames.csv"), *It->Rame.ToString()), R);
				Test->TestTrue(FString::Printf(TEXT("%s : une caisse par voiture"), *It->Rame.ToString()),
					R && It->Caisses.Num() == R->Voitures.Num() && !It->Caisses.Contains(nullptr));
				++Rames;
			}
			Test->TestEqual(TEXT("trois rames posées dans la ville"), Rames, 3);

			const FCollisionObjectQueryParams Objets = FCollisionObjectQueryParams(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic));
			const FCollisionQueryParams Sans(TEXT("HotPointDA8"), false);
			TMap<FString, TPair<int32, FVector>> Genes;    // ce qui dépasse : combien de places, et la première
			int32 Places = 0, Dehors = 0, Portees = 0;
			for (const TPair<FName, FHotPointVoie>& V : Reseau.Voies)
			{
				const FHotPointVoie& Voie = V.Value;
				const double Bout = Voie.bFermee ? 0.0 : 700.0;
				for (double S = Bout; S < Voie.Longueur - Bout; S += 200.0)
				{
					// sous la montagne, la voiture n'est ni dessinée ni touchable (AHotPointTrain::Placer)
					if (Voie.DansTunnel(S) && Voie.DansTunnel(S + AHotPointTrain::LongueurVoiture) && Voie.DansTunnel(S - AHotPointTrain::LongueurVoiture))
					{
						continue;
					}
					FVector Avant, Arriere, Direction;
					Voie.A(S + 450.0, Avant, Direction);
					Voie.A(S - 450.0, Arriere, Direction);
					const FRotator Sens = (Avant - Arriere).Rotation();
					const FVector Milieu = (Avant + Arriere) / 2.0;
					const FVector Haut = Sens.RotateVector(FVector::UpVector);

					TArray<FOverlapResult> Trouves;
					Monde->OverlapMultiByObjectType(Trouves, Milieu + Haut * 227.5, Sens.Quaternion(), Objets,
						FCollisionShape::MakeBox(FVector(700.0, 150.0, 192.5)), Sans);
					++Places;
					for (const FOverlapResult& T : Trouves)
					{
						const AActor* Acteur = T.GetActor();
						const UStaticMeshComponent* C = Cast<UStaticMeshComponent>(T.GetComponent());
						// les murs invisibles (du train, et du bord de la zone que le tunnel traverse) ne se voient pas
						// (et le sol qui monte dans la galerie, une fois la voiture passée derrière le noir de la bouche)
						if (!Acteur || Acteur->GetActorLabel() == TEXT("VN_Train_Murs") || Acteur->GetActorLabel().StartsWith(TEXT("VN_Bord_"))
							|| (Voie.DansTunnel(S) && Acteur->GetActorLabel().StartsWith(TEXT("VN_Sol_"))))
						{
							continue;
						}
						const FString Qui = FString::Printf(TEXT("%s | %s | %s"), *V.Key.ToString(), *Acteur->GetActorLabel(),
							C && C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("?"));
						TPair<int32, FVector>& G = Genes.FindOrAdd(Qui, TPair<int32, FVector>(0, Milieu));
						++G.Key;
					}

					// contre-épreuve : hors tunnel, la voie repose sur quelque chose (sinon l'essai ne voit rien du tout)
					if (!Voie.DansTunnel(S))
					{
						FHitResult Sol;
						++Dehors;
						FVector Point, Sens2;
						Voie.A(S, Point, Sens2);
						Portees += Monde->LineTraceSingleByObjectType(Sol, Point + FVector(0.0, 75.0, 30.0), Point + FVector(0.0, 75.0, -150.0), Objets, Sans) ? 1 : 0;
					}
				}
			}
			Test->AddInfo(FString::Printf(TEXT("%d places essayées ; voie portée sur %d des %d places à l'air libre"), Places, Portees, Dehors));
			Test->TestTrue(TEXT("plus de 1500 places essayées"), Places > 1500);
			Test->TestTrue(TEXT("la voie repose sur quelque chose (9 places sur 10 au moins)"), Portees * 10 >= Dehors * 9);
			for (const TPair<FString, TPair<int32, FVector>>& G : Genes)
			{
				Test->AddInfo(FString::Printf(TEXT("GENE %s : %d places, la première à x %.0f y %.0f z %.1f"), *G.Key, G.Value.Key,
					G.Value.Value.X / 100.0, G.Value.Value.Y / 100.0, G.Value.Value.Z / 100.0));
			}
			Test->TestEqual(TEXT("rien sur le passage du train"), Genes.Num(), 0);
			return true;
		}

	private:
		FAutomationTestBase* Test;
		int32 Images = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA8Gabarit, "HotPoint.DA8.Gabarit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDA8Gabarit::RunTest(const FString&)
{
	if (!TestTrue(TEXT("ouverture de la ville"), FEditorFileUtils::LoadMap(TEXT("/Game/VilleNeuve/L_VilleNeuve"), false, false)))
	{
		return false;
	}
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDA8Passer(this));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDA8Reseau, "HotPoint.DA8.Reseau",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDA8Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("ouverture de la ville"), FEditorFileUtils::LoadMap(TEXT("/Game/VilleNeuve/L_VilleNeuve"), false, false)))
	{
		return false;
	}
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = 60;
	Emulation.OutPackets.MaxLatency = 60;
	Emulation.OutPackets.PacketLossPercentage = 1;
	Emulation.InPackets.MinLatency = 60;
	Emulation.InPackets.MaxLatency = 60;
	Emulation.InPackets.PacketLossPercentage = 1;
	Reglages->AddToRoot();   // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDA8Comparer(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
