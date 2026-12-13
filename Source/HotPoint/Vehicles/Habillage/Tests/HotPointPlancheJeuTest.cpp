// Planche de captures des 20 voitures jouables DANS LE JEU (fiche TC1 E22, S2, 12/11 soir) : HotPoint.TC1.PlancheJeu.
// À lancer avec le rendu (éditeur complet, Tools/lancer_tests.ps1 -Editeur) : pose les 20 voitures de Data/VoituresJouables.csv sur L_Quartier_Proto,
// la police en livrée noir et blanc, chaque bandit dans une peinture vive, gyrophares allumés sur les voitures de police ; 4 prises de vue
// (5 voitures chacune) enregistrées dans Saved/Claude/TC1/planche_jeu/. Vérifie aussi que les 20 sont montées (voiture détaillée, 20 morceaux ou
// plus) et que les halos et gyrophares de police alternent rouge et bleu.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Actor.h"   // les en-têtes du plugin DVKPresentation déclarent un acteur sans inclure son en-tête
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "CollisionQueryParams.h"
#include "DVKCarVisual.h"
#include "DVKEmergencyLights.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "UnrealClient.h"
#include "Player/HotPointJeuGameMode.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointPlancheJeu
{
	struct FLigne
	{
		FString Id;
		FString Camp;
		FString Livree;
	};

	/** HOTPOINT_PLANCHE_EXTRA="car_059:police,car_049:bandit" : planche d'autres voitures que les 20 jouables (voitures du pack Vehicles_Vol1, fiche TC1 E24) */
	static TArray<FLigne> Extras()
	{
		TArray<FLigne> Out;
		FString Texte = FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_PLANCHE_EXTRA"));
		TArray<FString> Elements;
		Texte.ParseIntoArray(Elements, TEXT(","), true);
		for (const FString& E : Elements)
		{
			FString Id, Camp;
			if (E.Split(TEXT(":"), &Id, &Camp))
			{
				Out.Add({ Id, Camp, FString() });
			}
		}
		return Out;
	}

	/**
	 * HOTPOINT_PLANCHE_ANGLES=1 (fiche TC1, chaîne fidèle du 02/12) : 16 photos de la première voiture seule (les autres cachées),
	 * 8 angles (tous les 45°, 0 = de face) à 2 m et à 10 m de sa caisse, de jour ; puis la mesure avec toutes les voitures à l'écran
	 * (images par seconde sans plafond, temps du processeur graphique, mémoire vidéo) et deux photos avec « stat GPU » et « stat Nanite »
	 */
	/**
	 * HOTPOINT_PLANCHE_CARTE=/Game/VilleNeuve/L_VilleNeuve et HOTPOINT_PLANCHE_RUE="x_m,y_m" (fiche TC1, créateur 04/12 « en ville ») :
	 * la première voiture posée dans une rue de la carte (mètres du plan : x nord, y est), sans le sol plat du ciel, pour juger
	 * la peinture avec de vrais reflets (façades, rue) ; sans ces variables, rien ne change
	 */
	static FString Carte()
	{
		const FString C = FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_PLANCHE_CARTE"));
		return C.IsEmpty() ? FString(TEXT("/Game/Maps/L_Quartier_Proto")) : C;
	}

	static bool Rue(FVector2D& OutCm)
	{
		FString X, Y;
		if (!FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_PLANCHE_RUE")).Split(TEXT(","), &X, &Y))
		{
			return false;
		}
		OutCm = FVector2D(FCString::Atod(*X) * 100.0, FCString::Atod(*Y) * 100.0);
		return true;
	}

	static bool ModeAngles()
	{
		return FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_PLANCHE_ANGLES")) == TEXT("1");
	}

	static TArray<FLigne> Lignes()
	{
		TArray<FLigne> Out = Extras();
		if (Out.Num() > 0)
		{
			return Out;
		}
		FString Texte;
		TArray<FString> Rangs;
		if (!FFileHelper::LoadFileToString(Texte, *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("VoituresJouables.csv"))))
		{
			return Out;
		}
		Texte.ParseIntoArrayLines(Rangs);
		TArray<FString> Entete;
		if (Rangs.Num() < 2)
		{
			return Out;
		}
		Rangs[0].ParseIntoArray(Entete, TEXT(","), false);
		const int32 IId = Entete.IndexOfByKey(TEXT("id")), ICamp = Entete.IndexOfByKey(TEXT("camp")), ILivree = Entete.IndexOfByKey(TEXT("livree"));
		for (int32 I = 1; I < Rangs.Num(); ++I)
		{
			TArray<FString> V;
			Rangs[I].ParseIntoArray(V, TEXT(","), false);
			if (V.IsValidIndex(FMath::Max3(IId, ICamp, ILivree)))
			{
				Out.Add({ V[IId], V[ICamp], V[ILivree] });
			}
		}
		return Out;
	}

	/** L'indice de la n-ième peinture vive d'usine d'une voiture (saturation et luminosité d'au moins 60 %), sinon la dernière d'usine */
	static int32 PeintureVive(const FString& Nom, int32 Rang)
	{
		const TArray<FHotPointPeinture> P = HotPointHabillage::Peintures(Nom);
		TArray<int32> Vives, Usine;
		for (int32 I = 0; I < P.Num(); ++I)
		{
			if (!P[I].bLivree)
			{
				Usine.Add(I);
				const FLinearColor Hsv = P[I].Couleur.LinearRGBToHSV();
				if (Hsv.G >= 0.6f && Hsv.B >= 0.6f)
				{
					Vives.Add(I);
				}
			}
		}
		const TArray<int32>& Liste = Vives.Num() ? Vives : Usine;
		return Liste.Num() ? Liste[Rang % Liste.Num()] : 0;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointPlancheTempsReel);
bool FHotPointPlancheTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointPlancheRemettre, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointPlancheRemettre::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

class FHotPointPlancheJeu : public IAutomationLatentCommand
{
public:
	explicit FHotPointPlancheJeu(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - Debut > (HotPointPlancheJeu::ModeAngles() ? 420.0 : 240.0))
		{
			Test->AddError(FString::Printf(TEXT("Délai dépassé (étape %d)"), Etape));
			return true;
		}
		UWorld* W = nullptr;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			if (Contexte.WorldType == EWorldType::PIE && Contexte.World() && Contexte.World()->GetNetMode() == NM_Standalone)
			{
				W = Contexte.World();
			}
		}
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		if (!W || !PC || !PC->GetPawn())
		{
			return false;
		}
		if (Etape == 0)
		{
			// un grand sol plat très haut au-dessus de la ville (ni bâtiment ni piéton dans l'image), le même soleil
			FVector Haut = PC->GetPawn()->GetActorLocation() + FVector(0.0, 0.0, 9000.0);
			FVector2D RueCm;
			const bool bRue = HotPointPlancheJeu::Rue(RueCm);
			if (bRue)
			{
				// la première voiture sur le point de la rue (Pose la met à Pied + (2500, -950)) : le sol de la rue, trouvé de haut
				FVector SolRue(RueCm.X, RueCm.Y, 0.0);
				FHitResult ImpactRue;
				if (W->LineTraceSingleByChannel(ImpactRue, FVector(RueCm.X, RueCm.Y, 50000.0), FVector(RueCm.X, RueCm.Y, -50000.0), ECC_Visibility, FCollisionQueryParams(TEXT("PlancheRue"), false)))
				{
					SolRue = ImpactRue.ImpactPoint;
				}
				else
				{
					Test->AddError(TEXT("HOTPOINT_PLANCHE_RUE : aucun sol sous ce point"));
				}
				Haut = SolRue - FVector(2500.0, -950.0, 0.0);
			}
			if (UStaticMesh* Cube = bRue ? nullptr : LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
			{
				AStaticMeshActor* Sol = W->SpawnActor<AStaticMeshActor>(Haut - FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator);
				Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Sol->SetActorScale3D(FVector(120.0, 60.0, 1.0));
			}
			Pose(W, Haut);
			Camera = W->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
			if (Camera)
			{
				Camera->GetCameraComponent()->SetFieldOfView(62.f);
			}
			Dossier = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Saved/Claude/TC1/planche_jeu"));
			IFileManager::Get().MakeDirectory(*Dossier, true);
			Passer(1, Maintenant);
			return false;
		}
		if (Etape == 1)   // le temps de charger les maillages et les textures des 20 voitures
		{
			if (Maintenant - DebutEtape < 15.0)
			{
				return false;
			}
			int32 Montees = 0, AuMoins20 = 0;
			for (AHotPointVoiture* V : Voitures)
			{
				const UHotPointVisuel3D* Vis = V ? V->GetVisuel3D() : nullptr;
				Montees += Vis ? 1 : 0;
				AuMoins20 += Vis && Vis->NbMorceauxVisibles() >= (HotPointPlancheJeu::Extras().Num() > 0 ? 6 : 10) ? 1 : 0;
				// les halos et les gyrophares de la police : rouge et bleu en alternance
				UDVKEmergencyLightsComponent* Feux = Vis ? Vis->GetEmergencyLightsComponent() : nullptr;
				if (Feux && Feux->GetFlareCount() >= 2)
				{
					const UPointLightComponent* A = Feux->GetFlareLight(0);
					const UPointLightComponent* B = Feux->GetFlareLight(1);
					Test->TestTrue(*FString::Printf(TEXT("%s : halos gauche rouge, droite bleu"), *V->GetNomCarrosserie()),
						A && B && A->LightColor.R > A->LightColor.B && B->LightColor.B > B->LightColor.R);
					++Police;
				}
			}
			const int32 Attendu = HotPointPlancheJeu::Lignes().Num();
			const bool bExtras = HotPointPlancheJeu::Extras().Num() > 0;
			Test->TestEqual(TEXT("Les voitures sont montées (voiture détaillée)"), Montees, Attendu);
			Test->TestEqual(TEXT("Les voitures ont leurs morceaux visibles (10 ou plus)"), AuMoins20, Attendu);
			Test->TestTrue(*FString::Printf(TEXT("Les voitures de police ont des halos rouges et bleus (%d)"), Police), Police >= (bExtras ? 0 : 8));
			// la rampe et les inscriptions « POLICE » ne sont que sur une voiture de police en service (retour du chef, 13/11) : un modèle de
			// police pris par un bandit n'a ni rampe ni inscription, et les retrouve de retour en service
			int32 RampesVues = 0;
			for (AHotPointVoiture* V : Voitures)
			{
				const UHotPointVisuel3D* Vis = V ? V->GetVisuel3D() : nullptr;
				const UStaticMeshComponent* Rampe = Vis ? Vis->GetMorceau(TEXT("RAMPE")) : nullptr;
				if (!Rampe)
				{
					continue;
				}
				++RampesVues;
				const bool bService = V->EstPolice();
				Test->TestEqual(*FString::Printf(TEXT("%s : la rampe n'est visible qu'en service de police"), *V->GetNomCarrosserie()), Rampe->IsVisible(), bService);
				if (bService)
				{
					V->TypeVoiture = FName(TEXT("BANDIT_SPORT"));
					V->DefinirHabillage(0, false);
					Test->TestFalse(*FString::Printf(TEXT("%s : volée par un bandit, plus de rampe"), *V->GetNomCarrosserie()), Rampe->IsVisible());
					const UStaticMeshComponent* Texte = Vis->GetMorceau(TEXT("INSCRIPTION_G"));
					Test->TestFalse(*FString::Printf(TEXT("%s : volée par un bandit, plus de « POLICE »"), *V->GetNomCarrosserie()), Texte && Texte->IsVisible());
					V->TypeVoiture = FName(TEXT("POLICE"));
					V->DefinirHabillage(0, false);
					Test->TestTrue(*FString::Printf(TEXT("%s : de nouveau en service, la rampe revient"), *V->GetNomCarrosserie()), Rampe->IsVisible());
				}
			}
			Test->TestTrue(*FString::Printf(TEXT("Des voitures à rampe ont été vérifiées (%d)"), RampesVues), RampesVues >= (bExtras ? 0 : 8));
			Passer(HotPointPlancheJeu::ModeAngles() ? 10 : 2, Maintenant);
			return false;
		}
		if (Etape >= 10)
		{
			return Angles(W, PC, Maintenant);
		}
		if (Etape >= 2 && Etape < 6)   // quatre prises de vue de cinq voitures
		{
			const int32 Groupe = Etape - 2;
			const FVector Centre = Centres.IsValidIndex(Groupe) ? Centres[Groupe] : FVector::ZeroVector;
			if (!bPlace)
			{
				// de trois quarts avant, un peu en hauteur, sur la rangée de 5 voitures
				FVector Pos = Centre + FVector(1500.0, -1800.0, 480.0);
				FVector Vise = Centre + FVector(0.0, 0.0, 60.0);
				// HOTPOINT_PLANCHE_PRES=1 : quatre vues proches de la première voiture (avant 3/4, arrière 3/4, côté, dessus), pour les défauts de texture
				if (FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_PLANCHE_PRES")) == TEXT("1") && Voitures.Num() > 0 && Voitures[0])
				{
					static const FVector Vues[4] = { FVector(560.0, -560.0, 190.0), FVector(-560.0, 560.0, 190.0), FVector(0.0, -760.0, 120.0), FVector(260.0, -260.0, 620.0) };
					Vise = Voitures[0]->GetActorLocation() + FVector(0.0, 0.0, 40.0);
					Pos = Vise + Vues[Groupe];
				}
				Camera->SetActorLocationAndRotation(Pos, (Vise - Pos).Rotation());
				PC->SetViewTarget(Camera);
				bPlace = true;
				DebutEtape = Maintenant;
				return false;
			}
			if (Maintenant - DebutEtape < 3.0)
			{
				return false;
			}
			const FString Fichier = Dossier / FString::Printf(TEXT("planche_%d.png"), Groupe + 1);
			FScreenshotRequest::RequestScreenshot(Fichier, false, false);
			bPlace = false;
			Passer(Etape + 1, Maintenant);
			DebutEtape = Maintenant + 3.0;   // le temps d'écrire le fichier avant la vue suivante
			return false;
		}
		return true;
	}

private:
	void Passer(int32 E, double Maintenant)
	{
		Etape = E;
		DebutEtape = Maintenant;
	}

	/** La boîte des morceaux visibles d'une voiture (la voiture détaillée, sans les boîtes de collision) */
	static FBox BoiteVisible(const AActor* V)
	{
		FBox B(ForceInit);
		TArray<UStaticMeshComponent*> Morceaux;
		V->GetComponents<UStaticMeshComponent>(Morceaux);
		for (const UStaticMeshComponent* M : Morceaux)
		{
			if (M && M->GetStaticMesh() && M->IsVisible())
			{
				B += M->Bounds.GetBox();
			}
		}
		return B;
	}

	/** Étapes 10 à 25 : les 16 photos ; 26 : mise en place de la mesure ; 27 : mesure ; 28 et 29 : photos de « stat GPU » et « stat Nanite » */
	bool Angles(UWorld* W, APlayerController* PC, double Maintenant)
	{
		AHotPointVoiture* V0 = Voitures.Num() > 0 ? Voitures[0] : nullptr;
		if (!V0 || !Camera)
		{
			Test->AddError(TEXT("Mode angles : pas de voiture"));
			return true;
		}
		if (Etape < 26)
		{
			const int32 K = Etape - 10;
			const int32 AngleDeg = (K / 2) * 45;
			const double DistanceCm = (K % 2 == 0) ? 200.0 : 1000.0;
			if (!bPlace)
			{
				for (int32 I = 1; I < Voitures.Num(); ++I)
				{
					if (Voitures[I])
					{
						Voitures[I]->SetActorHiddenInGame(true);
					}
				}
				const FBox B = BoiteVisible(V0);
				const FVector C = B.GetCenter(), E = B.GetExtent();
				const double A = FMath::DegreesToRadians(static_cast<double>(AngleDeg));
				const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.0);
				const double Bord = FMath::Abs(Dir.X) * E.X + FMath::Abs(Dir.Y) * E.Y;
				FVector Pos = C + Dir * (Bord + DistanceCm);
				Pos.Z = B.Min.Z + (DistanceCm < 500.0 ? 130.0 : 350.0);
				Camera->SetActorLocationAndRotation(Pos, (C - Pos).Rotation());
				PC->SetViewTarget(Camera);
				bPlace = true;
				DebutEtape = Maintenant;
				return false;
			}
			if (Maintenant - DebutEtape < 3.0)
			{
				return false;
			}
			const FString Fichier = Dossier / FString::Printf(TEXT("angle_%03d_%lldm.png"), AngleDeg, FMath::RoundToInt(DistanceCm / 100.0));
			FScreenshotRequest::RequestScreenshot(Fichier, false, false);
			bPlace = false;
			Passer(Etape + 1, Maintenant);
			DebutEtape = Maintenant + 2.0;
			return false;
		}
		if (Etape == 26)
		{
			if (Maintenant - DebutEtape < 0.0)
			{
				return false;
			}
			FBox Tout(ForceInit);
			for (AHotPointVoiture* V : Voitures)
			{
				if (V)
				{
					V->SetActorHiddenInGame(false);
					Tout += BoiteVisible(V);
				}
			}
			const FVector C = Tout.GetCenter(), E = Tout.GetExtent();
			const FVector Pos = C + FVector(E.X + 1500.0, -(E.Y + 1500.0), 1200.0);
			Camera->SetActorLocationAndRotation(Pos, (C - Pos).Rotation());
			PC->SetViewTarget(Camera);
			if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
			{
				MaxFps->Set(0);
			}
			if (IConsoleVariable* Synchro = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync")))
			{
				Synchro->Set(0);
			}
			Passer(27, Maintenant);
			return false;
		}
		if (Etape == 27)
		{
			// 5 s pour que tout soit chargé, puis 5 s de mesure
			if (Maintenant - DebutEtape < 5.0)
			{
				return false;
			}
			if (Maintenant - DebutEtape < 10.0)
			{
				SommeDelta += FApp::GetDeltaTime();
				SommeGpuMs += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
				++Images;
				return false;
			}
			FTextureMemoryStats Tex;
			RHIGetTextureMemoryStats(Tex);
			FRHIMemoryStats Mem;
			RHIGetMemoryStats(Mem);
			const double ImagesS = SommeDelta > 0.0 ? Images / SommeDelta : 0.0;
			const FString Json = FString::Printf(
				TEXT("{\n \"voitures\": %d,\n \"images\": %d,\n \"images_par_seconde\": %.1f,\n \"image_ms\": %.2f,\n \"gpu_ms\": %.2f,\n")
				TEXT(" \"memoire_video_utilisee_mo\": %.1f,\n \"textures_en_flux_mo\": %.1f,\n \"textures_hors_flux_mo\": %.1f,\n \"reserve_textures_mo\": %.1f\n}\n"),
				Voitures.Num(), Images, ImagesS, Images ? 1000.0 * SommeDelta / Images : 0.0, Images ? SommeGpuMs / Images : 0.0,
				Mem.UsedLocal / (1024.0 * 1024.0), Tex.StreamingMemorySize / (1024.0 * 1024.0), Tex.NonStreamingMemorySize / (1024.0 * 1024.0),
				Tex.TexturePoolSize / (1024.0 * 1024.0));
			FFileHelper::SaveStringToFile(Json, *(Dossier / TEXT("mesure.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			Test->AddInfo(FString::Printf(TEXT("Mesure (%d voitures) : %.1f images/s, GPU %.2f ms, mémoire vidéo %.0f Mo"), Voitures.Num(), ImagesS,
				Images ? SommeGpuMs / Images : 0.0, Mem.UsedLocal / (1024.0 * 1024.0)));
			Test->TestTrue(TEXT("Mesure faite"), Images > 10);
			GEngine->Exec(W, TEXT("stat GPU"));
			Passer(28, Maintenant);
			return false;
		}
		if (Etape == 28 || Etape == 29)
		{
			if (Maintenant - DebutEtape < 3.0)
			{
				return false;
			}
			FScreenshotRequest::RequestScreenshot(Dossier / (Etape == 28 ? TEXT("stat_gpu.png") : TEXT("stat_nanite.png")), true, false);
			if (Etape == 28)
			{
				GEngine->Exec(W, TEXT("stat GPU"));
				GEngine->Exec(W, TEXT("stat Nanite"));
				Passer(29, Maintenant + 1.0);
				return false;
			}
			Passer(30, Maintenant);
			return false;
		}
		if (Maintenant - DebutEtape < 2.0)   // le temps d'écrire la dernière photo
		{
			return false;
		}
		GEngine->Exec(W, TEXT("stat Nanite"));
		if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			MaxFps->Set(60);
		}
		return true;
	}

	void Pose(UWorld* W, const FVector& Pied)
	{
		const TArray<HotPointPlancheJeu::FLigne> Liste = HotPointPlancheJeu::Lignes();
		if (HotPointPlancheJeu::Extras().Num() == 0)
		{
			Test->TestEqual(TEXT("20 voitures dans Data/VoituresJouables.csv"), Liste.Num(), 20);
		}
		int32 RangBandit = 0;
		for (int32 I = 0; I < Liste.Num(); ++I)
		{
			const int32 Groupe = I / 5, Place = I % 5;
			const FVector Base = Pied + FVector(2500.0 + 1100.0 * Groupe, -950.0 + 480.0 * Place, 0.0);   // une rangée de 5, côte à côte (avant vers +X), un groupe derrière l'autre
			FVector Sol = Base - FVector(0.0, 0.0, 90.0);
			FHitResult Impact;
			if (W->LineTraceSingleByChannel(Impact, Base + FVector(0.0, 0.0, 500.0), Base - FVector(0.0, 0.0, 2000.0), ECC_Visibility, FCollisionQueryParams(TEXT("PlancheJeu"), false)))
			{
				Sol = Impact.ImpactPoint;
			}
			if (Place == 0)
			{
				Centres.Add(Sol + FVector(0.0, 480.0 * 2, 0.0));
			}
			const bool bPolice = Liste[I].Camp == TEXT("police");
			const FTransform Ou(FRotator::ZeroRotator, Sol + FVector(0.0, 0.0, 70.0));   // l'avant vers +X
			AHotPointVoiture* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (!V)
			{
				continue;
			}
			V->bGaree = true;
			V->TypeVoiture = bPolice ? FName(TEXT("POLICE")) : (Liste[I].Camp == TEXT("civil") ? FName(TEXT("CIVIL")) : FName(TEXT("BANDIT_SPORT")));
			V->FinishSpawning(Ou);
			V->ChoisirVoiture(Liste[I].Id);
			V->DisableComponentsSimulatePhysics();   // des voitures de vitrine : ni chute ni chocs entre elles
			V->SetActorEnableCollision(false);
			if (bPolice)
			{
				V->DefinirHabillage(0, false);   // la livrée : caisse noire, portes blanches
				V->DefinirFeuxPolice(true, false);
			}
			else
			{
				V->DefinirHabillage(static_cast<uint8>(HotPointPlancheJeu::PeintureVive(V->GetNomCarrosserie(), RangBandit++)), false);
			}
			Voitures.Add(V);
		}
	}

	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	double DebutEtape = 0.0;
	int32 Etape = 0;
	int32 Police = 0;
	int32 Images = 0;
	double SommeDelta = 0.0;
	double SommeGpuMs = 0.0;
	bool bPlace = false;
	FString Dossier;
	TArray<AHotPointVoiture*> Voitures;
	TArray<FVector> Centres;
	ACameraActor* Camera = nullptr;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1PlancheJeuTest, "HotPoint.TC1.PlancheJeu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1PlancheJeuTest::RunTest(const FString& Parameters)
{
	// sans rendu (éditeur en ligne de commande), aucune image : l'essai ne sert qu'avec -Editeur
	if (!FApp::CanEverRender())
	{
		AddInfo(TEXT("Pas de rendu dans cette session : lancer avec Tools/lancer_tests.ps1 -Editeur (planche non faite)"));
		return true;
	}
	HotPointHabillage::Recharger();
	const FString CarteVoulue = HotPointPlancheJeu::Carte();
	if (!TestTrue(FString::Printf(TEXT("Ouverture de %s"), *CarteVoulue), FEditorFileUtils::LoadMap(CarteVoulue, false, false)))
	{
		return false;
	}
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_Standalone);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(1);
	Reglages->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointPlancheTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(new FHotPointPlancheJeu(this)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointPlancheRemettre(ReglagesCarte, ModeAvant));
	return true;
}

#endif
