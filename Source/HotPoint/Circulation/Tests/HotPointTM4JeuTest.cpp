// Essais de la circulation en partie (fiche TASKS/TM4-circulation.md, étape 9) :
//   HotPoint.TM4.Ville        : L_VilleNeuve, partie solo, 14 joueurs fictifs répartis sur la carte : la circulation remplit la ville
//                               (densité du CSV), chaque voiture roule posée sur la vraie route (rayon vers le sol), temps serveur
//   HotPoint.TM4.Reseau       : sol plat et grille de rues, hôte + invité (50 ms par sens, 1 % de pertes) : l'invité voit les mêmes
//                               voitures aux mêmes places (écart, sauts) ; choc d'une voiture pilotée contre une voiture de la
//                               circulation (physique, pas de décollage, vu chez l'invité) ; client tricheur (sa copie déplacée :
//                               remise par le serveur ; aucune fonction appelable par un client) ; arrivée d'une voiture en cours de
//                               partie (hors de portée, puis pertinente : apparence et place justes)
//   HotPoint.TM4.ServeurDedie : serveur dédié + invité : aucun maillage sur le serveur, les voitures chez l'invité
//   HotPoint.TM4.Charge       : 14 joueurs répartis sur une grille de 2 km : 10 en partie (hôte + 9 invités, 50 ms, 1 % ; 10 est le
//                               maximum de l'éditeur, relevé par S7) + 4 posés pour la circulation : Ko/s par invité dus à la circulation
//                               (avec et sans), temps serveur, nombre de voitures
// Bilans : Saved/Claude/TM4/*.txt.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetCompilingManager.h"
#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/HotPointFeuxCirculation.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "Circulation/Tests/HotPointTM4Outils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Camera/CameraActor.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "PlayInEditorDataTypes.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTM4Jeu
{
	const TCHAR* const Carte = TEXT("/Game/VilleNeuve/L_VilleNeuve");

	TArray<UWorld*> Mondes(ENetMode Mode)
	{
		TArray<UWorld*> R;
		for (const FWorldContext& C : GEngine->GetWorldContexts())
		{
			UWorld* W = C.World();
			if (C.WorldType == EWorldType::PIE && W && W->GetNetMode() == Mode)
			{
				R.Add(W);
			}
		}
		return R;
	}

	UWorld* Serveur()
	{
		for (ENetMode M : { NM_ListenServer, NM_DedicatedServer, NM_Standalone })
		{
			TArray<UWorld*> W = Mondes(M);
			if (W.Num() > 0)
			{
				return W[0];
			}
		}
		return nullptr;
	}

	double TempsServeur(UWorld* W)
	{
		const AGameStateBase* GS = W ? W->GetGameState() : nullptr;
		return GS ? GS->GetServerWorldTimeSeconds() : (W ? W->GetTimeSeconds() : 0.0);
	}

	AHotPointVoitureCirculation* ParNumero(UWorld* W, int32 Numero)
	{
		for (TActorIterator<AHotPointVoitureCirculation> It(W); It; ++It)
		{
			if (It->GetApparence().Numero == Numero)
			{
				return *It;
			}
		}
		return nullptr;
	}

	void Ecrire(const FString& Fichier, const TArray<FString>& Lignes)
	{
		IFileManager::Get().MakeDirectory(*HotPointTM4Outils::DossierSortie(), true);
		FFileHelper::SaveStringArrayToFile(Lignes, *(HotPointTM4Outils::DossierSortie() / Fichier), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	/** Une carte neuve avec un sol plat (cube) de Demi m de demi-côté et des départs de joueurs (3 m entre deux) */
	bool CreerSol(FAutomationTestBase* Test, double Demi, const FVector& Depart, int32 Departs = 2)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte d'essai"), Monde))
		{
			return false;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Test->TestNotNull(TEXT("Cube de base"), Cube))
		{
			return false;
		}
		AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.0, 0.0, -50.0), FRotator::ZeroRotator);
		Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Sol->SetActorScale3D(FVector(Demi * 2.0, Demi * 2.0, 1.0));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		for (int32 K = 0; K < Departs; ++K)
		{
			Monde->SpawnActor<APlayerStart>(Depart + FVector((K % 4) * 300.0, (K / 4) * 300.0, 0.0), FRotator::ZeroRotator);
		}
		return true;
	}

	/** Lance la partie dans l'éditeur (mode réseau, nombre de joueurs, émulation 50 ms et 1 % chez les invités), puis le scénario */
	void Lancer(EPlayNetMode Mode, int32 Joueurs, IAutomationLatentCommand* Scenario)
	{
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(Mode);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(Joueurs);
		Reglages->bLaunchSeparateServer = false;
		FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
		Emulation.bIsNetworkEmulationEnabled = Mode != PIE_Standalone;
		Emulation.EmulationTarget = NetworkEmulationTarget::Client;
		Emulation.CurrentProfile = TEXT("Custom");
		Emulation.OutPackets.MinLatency = 50;
		Emulation.OutPackets.MaxLatency = 50;
		Emulation.OutPackets.PacketLossPercentage = 1;
		Emulation.InPackets.MinLatency = 50;
		Emulation.InPackets.MaxLatency = 50;
		Emulation.InPackets.PacketLossPercentage = 1;
		Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	}

	/** Écart (dans le plan) entre chaque voiture du serveur et sa copie chez un client, et son mode ; renvoie le nombre comparé */
	int32 Comparer(UWorld* S, UWorld* C, float& EcartMax, double& Somme, int32& Nombre, TArray<float>* Tous = nullptr, FString* QuiPire = nullptr)
	{
		int32 N = 0;
		for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
		{
			const AHotPointVoitureCirculation* VS = ParNumero(S, It->GetApparence().Numero);
			if (!VS || VS->GetEtat().Mode != 0 || It->GetEtat().Mode != 0 || It->NbEtatsRecus < 2)
			{
				continue;
			}
			const float E = FVector::Dist2D(VS->GetActorLocation(), It->GetActorLocation());
			if (QuiPire && E > EcartMax)
			{
				const FHotPointEtatCirculation& ES = VS->GetEtat();
				const FHotPointEtatCirculation& EC = It->GetEtat();
				*QuiPire = FString::Printf(TEXT("voiture %d à %.1f s : serveur voie %d (suivante %d) s %.0f v %.0f a %.0f ; invité voie %d (suivante %d) s %.0f v %.0f, état du %.3f s (serveur au %.3f s)"),
					It->GetApparence().Numero, S->GetTimeSeconds(), ES.Voie, ES.Suivante, ES.S, ES.V, ES.A, EC.Voie, EC.Suivante, EC.S, EC.V, EC.Temps, ES.Temps);
			}
			EcartMax = FMath::Max(EcartMax, E);
			Somme += E;
			++Nombre;
			if (Tous)
			{
				Tous->Add(E);
			}
			++N;
		}
		return N;
	}
}

// =================================================================================================================================
// HotPoint.TM4.Ville
// =================================================================================================================================
class FHotPointTM4Ville : public IAutomationLatentCommand
{
public:
	explicit FHotPointTM4Ville(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointTM4Jeu;
		const double Maintenant = FPlatformTime::Seconds();
		if (Debut == 0.0)
		{
			Debut = Maintenant;
		}
		if (Maintenant - Debut > 240.0)
		{
			Test->AddError(TEXT("Ville : délai dépassé"));
			return true;
		}
		UWorld* W = Serveur();
		UHotPointCirculationSousSysteme* SS = W ? UHotPointCirculationSousSysteme::Get(W) : nullptr;
		if (!W || !W->HasBegunPlay() || W->GetTimeSeconds() < 3.0 || !SS)
		{
			return false;
		}
		if (Etape == 0)
		{
			if (!Test->TestTrue(FString::Printf(TEXT("Ville : la circulation est prête sur L_VilleNeuve (%s)"), *SS->GetErreur()), SS->EstPret()))
			{
				return true;
			}
			// 14 joueurs fictifs aussi loin que possible les uns des autres (points des voies d'apparition)
			const FHotPointCirculationReseau& R = SS->GetReseau();
			TArray<FVector> Points;
			for (int32 V : R.VoiesApparition)
			{
				FVector L, D;
				R.Position(V, R.Voie(V).Longueur * 0.5f, 0.f, L, D);
				Points.Add(L);
			}
			TArray<FHotPointCircJoueur> J;
			FRandomStream H(14);
			J.Add({ Points[H.RandRange(0, Points.Num() - 1)], FVector::ForwardVector });
			while (J.Num() < 14)
			{
				int32 Loin = 0;
				float Meilleur = -1.f;
				for (int32 P = 0; P < Points.Num(); ++P)
				{
					float DMin = TNumericLimits<float>::Max();
					for (const FHotPointCircJoueur& X : J)
					{
						DMin = FMath::Min(DMin, static_cast<float>(FVector::Dist(Points[P], X.Lieu)));
					}
					if (DMin > Meilleur)
					{
						Meilleur = DMin;
						Loin = P;
					}
				}
				const float Angle = H.FRandRange(0.f, 2.f * PI);
				J.Add({ Points[Loin], FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) });
			}
			SS->DefinirJoueursFictifs(J);
			SS->RemettreMesures();
			Cible = FMath::Min(FMath::RoundToInt(SS->GetDonnees().Valeur(TEXT("plafond_serveur"), 96.f)),
				14 * FMath::RoundToInt(SS->GetDonnees().Valeur(TEXT("voitures_par_joueur"), 12.f)));
			DebutMesure = W->GetTimeSeconds();
			Etape = 1;
			return false;
		}
		const double T = W->GetTimeSeconds() - DebutMesure;
		NbMax = FMath::Max(NbMax, SS->NbVoitures());
		Photographier(W, SS, T);
		// les feux de la carte changent de couleur avec les phases
		if (const AHotPointFeuxCirculation* F = SS->GetFeux())
		{
			Couleurs.SetNum(F->NbFeux());
			for (int32 K = 0; K < F->NbFeux(); ++K)
			{
				if (F->CouleurMontree(K) >= 0)
				{
					Couleurs[K] |= 1 << F->CouleurMontree(K);
				}
			}
		}
		// toutes les 2 s : chaque voiture sur sa voie est posée sur la route (bas de la caisse à 40 cm du sol au plus)
		if (T > 20.0 && T - DernierSol >= 2.0)
		{
			DernierSol = T;
			for (TActorIterator<AHotPointVoitureCirculation> It(W); It; ++It)
			{
				if (It->GetEtat().Mode != 0)
				{
					continue;
				}
				const FVector C = It->GetActorLocation();
				const float Bas = C.Z - It->GetDemiCaisse().Z;
				// la chaussée sous la voiture : un point d'impact à 15 cm au plus du bas de la caisse (le mobilier posé sur le trottoir
				// ou au-dessus ne compte pas : on prend le plus proche)
				TArray<FHitResult> Hits;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointTM4Sol), false, *It);
				++SolTotal;
				W->LineTraceMultiByObjectType(Hits, C + FVector(0.f, 0.f, 100.f), C - FVector(0.f, 0.f, 600.f), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
				float Proche = 1.e9f;
				for (const FHitResult& H : Hits)
				{
					Proche = FMath::Min(Proche, static_cast<float>(FMath::Abs(H.ImpactPoint.Z - Bas)));
				}
				if (Proche <= 15.f)
				{
					++SolOk;
				}
				else if (Exemples < 5)
				{
					++Exemples;
					Test->AddInfo(FString::Printf(TEXT("Ville : voiture %d mal posée en %s (bas %.0f, sol le plus proche à %.0f cm, %d impacts)"),
						It->GetApparence().Numero, *C.ToCompactString(), Bas, Proche, Hits.Num()));
				}
			}
		}
		if (T < 75.0)
		{
			return false;
		}
		TArray<FString> Bilan;
		Bilan.Add(FString::Printf(TEXT("L_VilleNeuve, 14 joueurs fictifs répartis, 75 s : %d voitures au plus (visé %d), %d apparitions, %d retraits"),
			NbMax, Cible, SS->NbApparitions, SS->NbRetraits));
		Bilan.Add(FString::Printf(TEXT("Temps serveur de la circulation : %.3f ms en moyenne par image, %.3f ms au pire (%lld images)"),
			SS->TempsMoyenMs, SS->TempsMaxMs, SS->NbImagesMesurees));
		Bilan.Add(FString::Printf(TEXT("Posées sur la route : %d / %d relevés (bas de la caisse à 15 cm de la chaussée au plus)"), SolOk, SolTotal));
		Bilan.Add(FString::Printf(TEXT("Envois réseau : %d états en 75 s pour %d voitures"), SS->NbEnvois, NbMax));
		const AHotPointFeuxCirculation* F = SS->GetFeux();
		int32 FeuxTroisCouleurs = 0;
		for (int32 C : Couleurs)
		{
			FeuxTroisCouleurs += C == 7 ? 1 : 0;
		}
		Bilan.Add(FString::Printf(TEXT("Feux de la carte : %d, rattachés à une approche : %d, passés par vert, jaune et rouge en 75 s : %d"),
			F ? F->NbFeux() : 0, F ? F->NbRattaches() : 0, FeuxTroisCouleurs));
		Ecrire(TEXT("ville.txt"), Bilan);
		HotPointTM4Outils::EcrireSvg(HotPointTM4Outils::DossierSortie() / TEXT("ville.svg"), SS->GetReseau(), &SS->GetSimulation(),
			FString::Printf(TEXT("TM4 : L_VilleNeuve, %d voitures autour de 14 joueurs"), SS->NbVoitures()));
		for (const FString& L : Bilan)
		{
			Test->AddInfo(L);
		}
		Test->TestTrue(TEXT("Ville : la circulation atteint 90 % de la densité visée"), NbMax >= Cible * 9 / 10);
		Test->TestTrue(TEXT("Ville : 99 % des voitures posées sur la route"), SolTotal > 0 && SolOk * 100 >= SolTotal * 99);
		Test->TestTrue(TEXT("Ville : temps serveur moyen sous 3,3 ms (10 % d'une image à 30 Hz)"), SS->TempsMoyenMs < 3.3);
		Test->TestTrue(TEXT("Ville : 90 % des feux de la carte rattachés et montrant les trois couleurs"),
			F && F->NbFeux() > 0 && F->NbRattaches() * 10 >= F->NbFeux() * 9 && FeuxTroisCouleurs * 10 >= F->NbRattaches() * 9);
		SS->DefinirJoueursFictifs({});
		return true;
	}

private:
	/** HOTPOINT_TM4_PHOTO=CITADINE_5 (fiche TC1, 06/12 : voir rouler un modèle de la circulation ; essai lancé avec -Editeur) : une
	 * caméra accrochée de trois quarts arrière à une voiture de ce modèle, trois images à 1,5 s d'écart (photo_<modèle>_<n>.png) */
	void Photographier(UWorld* W, UHotPointCirculationSousSysteme* SS, double T)
	{
		if (PhotoNom.IsNone() || Photos >= 3 || T < 25.0 || T - DernierePhoto < 1.5)
		{
			return;
		}
		if (!Camera.IsValid())
		{
			const TArray<FHotPointCircModele>& M = SS->GetDonnees().Modeles;
			for (TActorIterator<AHotPointVoitureCirculation> It(W); It; ++It)
			{
				const int32 Idx = It->GetApparence().Modele;
				if (It->GetEtat().Mode == 0 && M.IsValidIndex(Idx) && M[Idx].Nom == PhotoNom)
				{
					const FVector Rel(-650.f, -320.f, 230.f);
					ACameraActor* C = W->SpawnActor<ACameraActor>(It->GetActorLocation(), FRotator::ZeroRotator);
					C->AttachToActor(*It, FAttachmentTransformRules::KeepRelativeTransform);
					C->SetActorRelativeLocation(Rel);
					C->SetActorRelativeRotation(FRotationMatrix::MakeFromX(FVector(0.f, 0.f, 60.f) - Rel).Rotator());
					if (APlayerController* PC = W->GetFirstPlayerController())
					{
						PC->SetViewTarget(C);
					}
					Camera = C;
					DernierePhoto = T;
					Test->AddInfo(FString::Printf(TEXT("Photo : voiture %d (%s) suivie"), It->GetApparence().Numero, *PhotoNom.ToString()));
					return;
				}
			}
			return;
		}
		DernierePhoto = T;
		FScreenshotRequest::RequestScreenshot(HotPointTM4Outils::DossierSortie() / FString::Printf(TEXT("photo_%s_%d.png"), *PhotoNom.ToString(), Photos), false, false);
		++Photos;
	}

	FAutomationTestBase* Test;
	const FName PhotoNom = FName(*FPlatformMisc::GetEnvironmentVariable(TEXT("HOTPOINT_TM4_PHOTO")));
	TWeakObjectPtr<ACameraActor> Camera;
	double DernierePhoto = 0.0;
	int32 Photos = 0;
	double Debut = 0.0, DebutMesure = 0.0, DernierSol = 0.0;
	int32 Etape = 0, NbMax = 0, Cible = 0, SolOk = 0, SolTotal = 0, Exemples = 0;
	TArray<int32> Couleurs;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTM4RemettreMode, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTM4RemettreMode::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4VilleTest, "HotPoint.TM4.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4VilleTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Jeu;
	AHotPointVoiture::ForcerModePourEssai(false);
	// la carte de préférence ouverte au lancement (ligne de commande), comme HotPoint.TM3.Casse.Ville
	UWorld* Ouverte = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	const bool bDejaOuverte = Ouverte && Ouverte->GetOutermost()->GetName() == Carte;
	if (!bDejaOuverte && !TestTrue(TEXT("Ouverture de L_VilleNeuve"), FEditorFileUtils::LoadMap(Carte, false, false)))
	{
		return false;
	}
	FAssetCompilingManager::Get().FinishAllCompilation();
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte"), Reglages))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = Reglages->DefaultGameMode;
	Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	FApp::SetUseFixedTimeStep(false);
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM4Ville(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTM4RemettreMode(TWeakObjectPtr<AWorldSettings>(Reglages), ModeAvant));
	return true;
}

// =================================================================================================================================
// HotPoint.TM4.Reseau
// =================================================================================================================================
class FHotPointTM4Reseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointTM4Reseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointTM4Jeu;
		const double Maintenant = FPlatformTime::Seconds();
		if (Debut == 0.0)
		{
			Debut = Maintenant;
		}
		if (Maintenant - Debut > 260.0)
		{
			Test->AddError(FString::Printf(TEXT("Réseau : délai dépassé à l'étape %d"), Etape));
			Finir();
			return true;
		}
		UWorld* S = Serveur();
		TArray<UWorld*> Clients = Mondes(NM_Client);
		if (!S || Clients.Num() == 0 || S->GetTimeSeconds() < 3.0)
		{
			return false;
		}
		UWorld* C = Clients[0];
		UHotPointCirculationSousSysteme* SSS = UHotPointCirculationSousSysteme::Get(S);
		UHotPointCirculationSousSysteme* SSC = UHotPointCirculationSousSysteme::Get(C);
		if (!SSS || !SSC)
		{
			return false;
		}
		APawn* PionInvite = nullptr;
		for (FConstPlayerControllerIterator It = S->GetPlayerControllerIterator(); It; ++It)
		{
			if (It->Get() && !It->Get()->IsLocalController())
			{
				PionInvite = It->Get()->GetPawn();
			}
		}
		if (!PionInvite)
		{
			return false;
		}
		const double T = S->GetTimeSeconds();
		switch (Etape)
		{
		case 0:
		{
			const FString Json = HotPointTM4Outils::Grille(4, 300.0, TEXT("AVENUE"), 3, 24.0);
			if (!Test->TestTrue(TEXT("Réseau : circulation prête sur le serveur et chez l'invité"), SSS->Forcer(Json) && SSC->Forcer(Json)))
			{
				return true;
			}
			SSS->DefinirDensite(12, 30);
			DebutEtape = T;
			Etape = 1;
			return false;
		}
		case 1: // 25 s : mêmes voitures aux mêmes places
		{
			if (T - DebutEtape > 5.0)
			{
				Comparer(S, C, EcartMax, EcartSomme, EcartNombre, &Ecarts, &QuiPire);
				// l'heure du serveur vue par l'invité, comparée à la vraie au même instant (les deux mondes sont dans ce processus)
				const double ErreurHorloge = SSC->Horloge() - SSS->Horloge();
				double DecalageMesure = 0.0;
				bHorlogeMesuree |= SSC->MesureHorloge(DecalageMesure, AllerRetourMesure);
				HorlogeSomme += ErreurHorloge;
				HorlogeAbsMax = FMath::Max(HorlogeAbsMax, FMath::Abs(ErreurHorloge));
				++HorlogeNombre;
				if (T - DernierDebit >= 1.0 && S->GetNetDriver() && S->GetNetDriver()->ClientConnections.Num() > 0)
				{
					DernierDebit = T;
					Debits.Add(S->GetNetDriver()->ClientConnections[0]->OutBytesPerSecond);
				}
			}
			if (T - DebutEtape < 25.0)
			{
				return false;
			}
			for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
			{
				SautMax = FMath::Max(SautMax, It->SautMaxCm);
				++VoituresInvite;
				ReseauxDifferents += It->EstReseauDifferent() ? 1 : 0;
			}
			// le choc : une voiture de la circulation sur une voie droite près du centre, une voiture pilotée 40 m derrière à 90 km/h
			const FHotPointCirculationReseau& R = SSS->GetReseau();
			int32 Voie = INDEX_NONE;
			for (int32 V : R.VoiesApparition)
			{
				FVector L, D;
				R.Position(V, 15000.f, 0.f, L, D);
				if (R.Voie(V).Longueur > 25000.f && R.Voie(V).Rang == 1 && L.Size2D() < 25000.f)
				{
					Voie = V;
					break;
				}
			}
			if (!Test->TestTrue(TEXT("Réseau : une voie pour le choc"), Voie != INDEX_NONE))
			{
				Finir();
				return true;
			}
			AgentChoc = SSS->Apparaitre(Voie, 15000.f, 800.f);
			FVector L, D;
			R.Position(Voie, 11000.f, 0.f, L, D);
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Pilote = S->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(D.Rotation(), L + FVector(0.f, 0.f, 60.f)), P);
			if (!Test->TestTrue(TEXT("Réseau : voiture de la circulation et voiture pilotée posées"), AgentChoc != INDEX_NONE && Pilote != nullptr))
			{
				Finir();
				return true;
			}
			Pilote->bGaree = false;
			Pilote->Teleporter(FTransform(D.Rotation(), L + FVector(0.f, 0.f, 60.f)), 2500.f);
			FHotPointEntreesVoiture E;
			E.Gaz = 1.f;
			Pilote->DefinirEntrees(E);
			PhysiqueAvant = SSS->NbPassagesPhysique;
			DebutEtape = T;
			Etape = 2;
			return false;
		}
		case 2: // 8 s : le choc
		{
			AHotPointVoitureCirculation* VS = SSS->GetVoiture(AgentChoc);
			if (VS)
			{
				if (VS->GetEtat().Mode == 1)
				{
					bPhysiqueServeur = true;
					VzMax = FMath::Max(VzMax, static_cast<float>(FMath::Abs(VS->GetVelocity().Z)));
					PencheMax = FMath::Max(PencheMax, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(VS->GetActorUpVector().Z), -1.f, 1.f))));
					if (AHotPointVoitureCirculation* VC = ParNumero(C, VS->GetApparence().Numero))
					{
						if (VC->GetEtat().Mode == 1)
						{
							bPhysiqueInvite = true;
							EcartPhysiqueMax = FMath::Max(EcartPhysiqueMax, static_cast<float>(FVector::Dist(VC->GetActorLocation(), VS->GetActorLocation())));
							SautPhysique = FMath::Max(SautPhysique, VC->SautMaxCm);
						}
					}
				}
			}
			if (Pilote.IsValid())
			{
				VitessePiloteMin = FMath::Min(VitessePiloteMin, Pilote->GetVitesseKmh());
			}
			if (T - DebutEtape < 8.0)
			{
				return false;
			}
			if (Pilote.IsValid())
			{
				FHotPointEntreesVoiture E;
				E.Frein = 1.f;
				Pilote->DefinirEntrees(E);
			}
			// le tricheur : l'invité déplace sa copie d'une voiture de 50 m
			for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
			{
				if (It->GetEtat().Mode == 0 && (!SSS->GetVoiture(AgentChoc) || It->GetApparence().Numero != SSS->GetVoiture(AgentChoc)->GetApparence().Numero))
				{
					Triche = *It;
					break;
				}
			}
			if (Triche.IsValid())
			{
				AHotPointVoitureCirculation* VS2 = ParNumero(S, Triche->GetApparence().Numero);
				LieuServeurAvantTriche = VS2 ? VS2->GetActorLocation() : FVector::ZeroVector;
				Triche->SetActorLocation(Triche->GetActorLocation() + FVector(0.f, 5000.f, 0.f));
			}
			DebutEtape = T;
			Etape = 3;
			return false;
		}
		case 3: // 1 s : la copie trichée est remise ; le serveur n'a rien vu
		{
			if (T - DebutEtape < 1.0)
			{
				return false;
			}
			if (Triche.IsValid())
			{
				if (AHotPointVoitureCirculation* VS2 = ParNumero(S, Triche->GetApparence().Numero))
				{
					EcartTriche = FVector::Dist2D(Triche->GetActorLocation(), VS2->GetActorLocation());
					DeplacementServeurTriche = FVector::Dist2D(VS2->GetActorLocation(), LieuServeurAvantTriche);
				}
			}
			// l'arrivée en cours : une voiture à plus de 450 m de l'invité (hors de portée), gardée par un joueur fictif près d'elle
			const FHotPointCirculationReseau& R = SSS->GetReseau();
			for (int32 V : R.VoiesApparition)
			{
				FVector L, D;
				R.Position(V, 10000.f, 0.f, L, D);
				if (FVector::Dist2D(L, PionInvite->GetActorLocation()) > 45000.f && R.Voie(V).Longueur > 20000.f)
				{
					LieuLoin = L;
					TArray<FHotPointCircJoueur> J;
					for (FConstPlayerControllerIterator It = S->GetPlayerControllerIterator(); It; ++It)
					{
						if (It->Get() && It->Get()->GetPawn())
						{
							J.Add({ It->Get()->GetPawn()->GetActorLocation(), FVector::ForwardVector });
						}
					}
					J.Add({ L + FVector(0.f, 0.f, 0.f), FVector::ForwardVector });
					SSS->DefinirJoueursFictifs(J);
					AgentLoin = SSS->Apparaitre(V, 10000.f, 0.f);
			if (const AHotPointVoitureCirculation* VL = SSS->GetVoiture(AgentLoin))
			{
				NumeroLoin = VL->GetApparence().Numero;
			}
					break;
				}
			}
			DebutEtape = T;
			Etape = 4;
			return false;
		}
		case 4: // 3 s : l'invité ne la voit pas ; puis il s'en approche
		{
			if (T - DebutEtape < 3.0)
			{
				return false;
			}
			bLoinInvisible = ParNumero(C, NumeroLoin) == nullptr;
			PionInvite->SetActorLocation(LieuLoin + FVector(4000.f, 4000.f, 120.f));
			// l'invité y va pour de bon : son pion chez lui aussi (le serveur seul ne déplace pas un pion que l'invité pilote, et la
			// pertinence suit la vue de l'invité : AActor::IsNetRelevantFor, Engine/Private/ActorReplication.cpp)
			if (APlayerController* PCC = C->GetFirstPlayerController(); PCC && PCC->GetPawn())
			{
				PCC->GetPawn()->SetActorLocation(LieuLoin + FVector(4000.f, 4000.f, 120.f));
			}
			DebutEtape = T;
			Etape = 5;
			return false;
		}
		case 5: // 6 s au plus : elle arrive chez l'invité, avec la bonne apparence et à la bonne place
		{
			AHotPointVoitureCirculation* VC = ParNumero(C, NumeroLoin);
			AHotPointVoitureCirculation* VS = SSS->GetVoiture(AgentLoin);
			if (VC && VS && VC->NbEtatsRecus > 0 && T - DebutEtape > 1.0)
			{
				bArrivee = true;
				bApparenceJuste = VC->GetApparence().Modele == VS->GetApparence().Modele && VC->GetApparence().Teinte == VS->GetApparence().Teinte;
				EcartArrivee = FVector::Dist2D(VC->GetActorLocation(), VS->GetActorLocation());
			}
			if (!bArrivee && T - DebutEtape < 10.0)
			{
				return false;
			}
			if (!bArrivee)
			{
				const AHotPointVoitureCirculation* V2 = SSS->GetVoiture(AgentLoin);
				Test->AddInfo(FString::Printf(TEXT("Arrivée : agent %d, numéro %d, voiture du serveur %s, à %.0f m de l'invité"), AgentLoin, NumeroLoin,
					V2 ? TEXT("présente") : TEXT("absente"), V2 ? FVector::Dist(V2->GetActorLocation(), PionInvite->GetActorLocation()) / 100.f : -1.f));
				FVector VueServeur = FVector::ZeroVector, VueClient = FVector::ZeroVector, PionClient = FVector::ZeroVector;
				FRotator Rv;
				if (AController* PCS = PionInvite->GetController())
				{
					PCS->GetPlayerViewPoint(VueServeur, Rv);
				}
				if (APlayerController* PCC = C->GetFirstPlayerController())
				{
					PCC->GetPlayerViewPoint(VueClient, Rv);
					PionClient = PCC->GetPawn() ? PCC->GetPawn()->GetActorLocation() : FVector::ZeroVector;
				}
				int32 NbClient = 0, NbClientEtats = 0;
				for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
				{
					++NbClient;
					NbClientEtats += It->NbEtatsRecus > 0 ? 1 : 0;
				}
				const AHotPointVoitureCirculation* VCx = ParNumero(C, NumeroLoin);
				Test->AddInfo(FString::Printf(TEXT("Arrivée (détail) : vue du serveur pour l'invité à %.0f m de la voiture, vue de l'invité à %.0f m, pion de l'invité à %.0f m ; chez l'invité %d voitures (%d avec un état) ; la voiture chez lui %s (%d états)"),
					V2 ? FVector::Dist(V2->GetActorLocation(), VueServeur) / 100.f : -1.f, V2 ? FVector::Dist(V2->GetActorLocation(), VueClient) / 100.f : -1.f,
					V2 ? FVector::Dist(V2->GetActorLocation(), PionClient) / 100.f : -1.f, NbClient, NbClientEtats, VCx ? TEXT("présente") : TEXT("absente"), VCx ? VCx->NbEtatsRecus : -1));
			}
			// le choc de l'invité au volant : une voiture de la circulation lente sur une voie droite près de lui, sa voiture 25 m derrière
			const FHotPointCirculationReseau& R = SSS->GetReseau();
			int32 Voie = INDEX_NONE;
			float Meilleure = 1.e9f;
			for (int32 V : R.VoiesApparition)
			{
				FVector L, D;
				R.Position(V, 7000.f, 0.f, L, D);
				const float Dist = FVector::Dist2D(L, PionInvite->GetActorLocation());
				if (R.Voie(V).Longueur > 25000.f && Dist < Meilleure)
				{
					Meilleure = Dist;
					Voie = V;
				}
			}
			if (Voie != INDEX_NONE)
			{
				AgentChocInvite = SSS->Apparaitre(Voie, 9500.f, 200.f);
				FVector L, D;
				R.Position(Voie, 7000.f, 0.f, L, D);
				FActorSpawnParameters P;
				P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				VoitureInviteServeur = S->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(D.Rotation(), L + FVector(0.f, 0.f, 60.f)), P);
				if (AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(PionInvite); Perso && VoitureInviteServeur.IsValid())
				{
					VoitureInviteServeur->bGaree = false;
					Perso->SetActorLocation(L + FVector(0.f, 0.f, 120.f) + D.RotateAngleAxis(90.0, FVector::UpVector) * 300.0);
					if (APlayerController* PCC = C->GetFirstPlayerController(); PCC && PCC->GetPawn())
					{
						PCC->GetPawn()->SetActorLocation(L + FVector(0.f, 0.f, 120.f) + D.RotateAngleAxis(90.0, FVector::UpVector) * 300.0);
					}
					bInviteMonte = Perso->MonterDans(VoitureInviteServeur.Get());
				}
				PhysiqueAvantInvite = SSS->NbPassagesPhysique;
			}
			DebutEtape = T;
			Etape = 6;
			return false;
		}
		case 6: // 11 s : l'invité, chez lui, met plein gaz ; sa voiture prédite rattrape la voiture de la circulation
		{
			AHotPointVoiture* VI = nullptr;
			for (TActorIterator<AHotPointVoiture> It(C); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					VI = *It;
				}
			}
			if (VI)
			{
				if (!bRecalageDebutPris)
				{
					RecalageDebutCm = static_cast<float>(VI->GetMesuresRecalage().PlaceMaxCm);
					bRecalageDebutPris = true;
				}
				FHotPointEntreesVoiture E;
				E.Gaz = T - DebutEtape < 7.0 ? 1.f : 0.f;
				E.Frein = T - DebutEtape < 7.0 ? 0.f : 1.f;
				VI->DefinirEntrees(E);
				RecalageChocCm = FMath::Max(RecalageChocCm, static_cast<float>(VI->GetMesuresRecalage().PlaceMaxCm) - RecalageDebutCm);
			}
			// chocs prédits chez l'invité (toutes les voitures de la circulation : celle posée devant lui, ou une autre de la file)
			int32 Total = 0;
			for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
			{
				Total += It->ChocsPredits;
			}
			if (ChocsBase < 0)
			{
				ChocsBase = Total;
			}
			ChocsPreditsInvite = FMath::Max(ChocsPreditsInvite, Total - ChocsBase);
			if (VI)
			{
				bPrediteInvite |= VI->EstPredite();
				for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
				{
					DistMinInvite = FMath::Min(DistMinInvite, static_cast<float>(FVector::Dist2D(It->GetActorLocation(), VI->GetActorLocation())));
				}
			}
			bPhysiqueServeurInvite |= SSS->NbPassagesPhysique > PhysiqueAvantInvite;
			if (T - DebutEtape < 11.0)
			{
				return false;
			}
			Finir();
			return true;
		}
		default:
			return true;
		}
	}

private:
	FAutomationTestBase* Test;
	double Debut = 0.0, DebutEtape = 0.0, DernierDebit = 0.0;
	int32 Etape = 0;
	float EcartMax = 0.f, SautMax = 0.f;
	FString QuiPire;
	double EcartSomme = 0.0;
	int32 EcartNombre = 0, VoituresInvite = 0;
	TArray<float> Ecarts;
	TArray<int32> Debits;
	int32 AgentChoc = INDEX_NONE, AgentLoin = INDEX_NONE, NumeroLoin = INDEX_NONE, PhysiqueAvant = 0;
	TWeakObjectPtr<AHotPointVoiture> Pilote;
	bool bPhysiqueServeur = false, bPhysiqueInvite = false, bLoinInvisible = false, bArrivee = false, bApparenceJuste = false;
	float VzMax = 0.f, PencheMax = 0.f, EcartPhysiqueMax = 0.f, SautPhysique = 0.f, VitessePiloteMin = 1000.f;
	TWeakObjectPtr<AHotPointVoitureCirculation> Triche;
	double HorlogeSomme = 0.0, HorlogeAbsMax = 0.0, AllerRetourMesure = 0.0;
	bool bHorlogeMesuree = false, bPrediteInvite = false;
	float DistMinInvite = 1.e9f;
	int32 HorlogeNombre = 0;
	int32 ReseauxDifferents = 0, AgentChocInvite = INDEX_NONE, PhysiqueAvantInvite = 0, ChocsPreditsInvite = 0, ChocsBase = -1;
	TWeakObjectPtr<AHotPointVoiture> VoitureInviteServeur;
	bool bInviteMonte = false, bPhysiqueServeurInvite = false, bRecalageDebutPris = false;
	float RecalageDebutCm = 0.f, RecalageChocCm = 0.f;
	FVector LieuServeurAvantTriche = FVector::ZeroVector, LieuLoin = FVector::ZeroVector;
	float EcartTriche = -1.f, DeplacementServeurTriche = 0.f, EcartArrivee = -1.f;
	bool bFini = false;

	void Finir()
	{
		using namespace HotPointTM4Jeu;
		if (bFini)
		{
			return;
		}
		bFini = true;
		Ecarts.Sort();
		const float P95 = Ecarts.Num() > 0 ? Ecarts[FMath::Min(Ecarts.Num() - 1, Ecarts.Num() * 95 / 100)] : -1.f;
		double Debit = 0.0;
		for (int32 D : Debits)
		{
			Debit += D;
		}
		Debit = Debits.Num() > 0 ? Debit / Debits.Num() : 0.0;
		// aucune fonction de la voiture n'est appelable par un client (aucun RPC « serveur »)
		int32 FonctionsServeur = 0;
		for (TFieldIterator<UFunction> It(AHotPointVoitureCirculation::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			FonctionsServeur += It->HasAnyFunctionFlags(FUNC_NetServer) ? 1 : 0;
		}
		TArray<FString> B;
		B.Add(FString::Printf(TEXT("Hôte + invité (50 ms par sens, 1 %% de pertes), grille de rues 900 m, %d voitures chez l'invité"), VoituresInvite));
		B.Add(FString::Printf(TEXT("Mêmes places : écart moyen %.1f cm, 95 %% sous %.1f cm, pire %.1f cm (%d comparaisons) ; plus grand saut chez l'invité %.1f cm"),
			EcartNombre > 0 ? EcartSomme / EcartNombre : -1.0, P95, EcartMax, EcartNombre, SautMax));
		B.Add(FString::Printf(TEXT("   le pire : %s"), *QuiPire));
		B.Add(FString::Printf(TEXT("Débit du serveur vers l'invité : %.0f o/s en moyenne (tout compris)"), Debit));
		B.Add(FString::Printf(TEXT("Horloge de l'invité (heure du serveur au présent) : erreur moyenne %+.1f ms, pire %.1f ms (%d mesures) ; échange de Cristian : %s, aller-retour %.1f ms"),
			HorlogeNombre > 0 ? HorlogeSomme / HorlogeNombre * 1000.0 : 0.0, HorlogeAbsMax * 1000.0, HorlogeNombre, bHorlogeMesuree ? TEXT("oui") : TEXT("non"), AllerRetourMesure * 1000.0));
		B.Add(FString::Printf(TEXT("Choc : physique sur le serveur %s, chez l'invité %s ; vitesse verticale max %.0f cm/s ; penche max %.1f° ; écart invité %.0f cm ; saut %.0f cm ; voiture pilotée au plus bas %.0f km/h"),
			bPhysiqueServeur ? TEXT("oui") : TEXT("non"), bPhysiqueInvite ? TEXT("oui") : TEXT("non"), VzMax, PencheMax, EcartPhysiqueMax, SautPhysique, VitessePiloteMin));
		B.Add(FString::Printf(TEXT("Tricheur : copie déplacée de 50 m, remise à %.0f cm de la voiture du serveur après 1 s ; le serveur a bougé de %.0f cm (sa conduite) ; fonctions appelables par un client : %d"),
			EcartTriche, DeplacementServeurTriche, FonctionsServeur));
		B.Add(FString::Printf(TEXT("Choc de l'invité au volant : monté %s ; chocs prédits chez lui %d ; physique sur le serveur %s ; recalage de sa voiture pendant le choc %.0f cm ; réseaux de voies différents %d ; sa voiture prédite %s ; plus près d'une voiture de la circulation %.0f cm"),
			bInviteMonte ? TEXT("oui") : TEXT("non"), ChocsPreditsInvite, bPhysiqueServeurInvite ? TEXT("oui") : TEXT("non"), RecalageChocCm, ReseauxDifferents,
			bPrediteInvite ? TEXT("oui") : TEXT("non"), DistMinInvite));
		B.Add(FString::Printf(TEXT("   (voiture de la circulation posée devant lui : agent %d)"), AgentChocInvite));
		B.Add(FString::Printf(TEXT("Arrivée en cours : hors de portée %s ; reçue %s, apparence %s, écart %.0f cm"),
			bLoinInvisible ? TEXT("invisible") : TEXT("VISIBLE"), bArrivee ? TEXT("oui") : TEXT("non"), bApparenceJuste ? TEXT("juste") : TEXT("fausse"), EcartArrivee));
		Ecrire(TEXT("reseau.txt"), B);
		for (const FString& L : B)
		{
			Test->AddInfo(L);
		}
		Test->TestTrue(TEXT("Réseau : l'invité voit les voitures"), VoituresInvite >= 5 && EcartNombre > 100);
		Test->TestTrue(TEXT("Réseau : écart moyen sous 40 cm, 95 % sous 100 cm, pire sous 250 cm"), EcartNombre > 0 && EcartSomme / EcartNombre < 40.0 && P95 < 100.f && EcartMax < 250.f);
		Test->TestTrue(TEXT("Réseau : le même réseau de voies chez l'invité (empreinte)"), ReseauxDifferents == 0);
		Test->TestTrue(TEXT("Choc de l'invité au volant : prédit chez lui (physique avant le contact), vu par le serveur, recalage de sa voiture sous 1,5 m"),
			ChocsPreditsInvite > 0 && bPhysiqueServeurInvite && RecalageChocCm < 150.f);
		Test->TestTrue(TEXT("Réseau : aucun saut de plus de 1 m chez l'invité"), SautMax < 100.f);
		Test->TestTrue(TEXT("Choc : la voiture de la circulation passe en physique, vue chez l'invité"), bPhysiqueServeur && bPhysiqueInvite);
		Test->TestTrue(TEXT("Choc : pas de décollage (vitesse verticale < 3 m/s, penche < 35°)"), VzMax < 300.f && PencheMax < 35.f);
		Test->TestTrue(TEXT("Tricheur : copie remise (moins de 2 m) et aucune fonction appelable"), EcartTriche >= 0.f && EcartTriche < 200.f && FonctionsServeur == 0);
		Test->TestTrue(TEXT("Arrivée en cours : invisible hors de portée, puis reçue juste (moins de 2 m)"), bLoinInvisible && bArrivee && bApparenceJuste && EcartArrivee < 200.f);
		if (UWorld* S = Serveur())
		{
			if (UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(S))
			{
				SS->DefinirJoueursFictifs({});
			}
		}
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4ReseauTest, "HotPoint.TM4.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4ReseauTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Jeu;
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!CreerSol(this, 1500.0, FVector(1500.0, 1500.0, 100.0)))
	{
		return false;
	}
	FApp::SetUseFixedTimeStep(false);
	AddExpectedMessagePlain(TEXT("Invalid LongPackageName"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	Lancer(PIE_ListenServer, 2, new FHotPointTM4Reseau(this));
	return true;
}

// =================================================================================================================================
// HotPoint.TM4.ServeurDedie
// =================================================================================================================================
class FHotPointTM4Dedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointTM4Dedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointTM4Jeu;
		const double Maintenant = FPlatformTime::Seconds();
		if (Debut == 0.0)
		{
			Debut = Maintenant;
		}
		if (Maintenant - Debut > 120.0)
		{
			Test->AddError(TEXT("Serveur dédié : délai dépassé"));
			return true;
		}
		TArray<UWorld*> Dedies = Mondes(NM_DedicatedServer);
		TArray<UWorld*> Clients = Mondes(NM_Client);
		if (Dedies.Num() == 0 || Clients.Num() == 0 || Dedies[0]->GetTimeSeconds() < 3.0)
		{
			return false;
		}
		UWorld* S = Dedies[0];
		UWorld* C = Clients[0];
		UHotPointCirculationSousSysteme* SSS = UHotPointCirculationSousSysteme::Get(S);
		UHotPointCirculationSousSysteme* SSC = UHotPointCirculationSousSysteme::Get(C);
		if (!SSS || !SSC || S->GetNumPlayerControllers() == 0)
		{
			return false;
		}
		if (!bPret)
		{
			const FString Json = HotPointTM4Outils::Grille(4, 300.0, TEXT("AVENUE"), 3, 24.0);
			if (!Test->TestTrue(TEXT("Serveur dédié : circulation prête"), SSS->Forcer(Json) && SSC->Forcer(Json)))
			{
				return true;
			}
			bPret = true;
			DebutEtape = S->GetTimeSeconds();
			return false;
		}
		if (S->GetTimeSeconds() - DebutEtape < 15.0)
		{
			if (S->GetTimeSeconds() - DebutEtape > 6.0)
			{
				Comparer(S, C, EcartMax, Somme, Nombre);
			}
			return false;
		}
		int32 AvecMaillageServeur = 0, Serveur = 0, AvecMaillageClient = 0, Client = 0;
		for (TActorIterator<AHotPointVoitureCirculation> It(S); It; ++It)
		{
			++Serveur;
			AvecMaillageServeur += It->GetCarrosserie()->GetStaticMesh() ? 1 : 0;
		}
		for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
		{
			++Client;
			AvecMaillageClient += It->GetCarrosserie()->GetStaticMesh() ? 1 : 0;
		}
		TArray<FString> B;
		B.Add(FString::Printf(TEXT("Serveur dédié : %d voitures (%d avec maillage) ; invité : %d voitures (%d avec maillage) ; écart moyen %.1f cm, pire %.1f cm"),
			Serveur, AvecMaillageServeur, Client, AvecMaillageClient, Nombre > 0 ? Somme / Nombre : -1.0, EcartMax));
		B.Add(FString::Printf(TEXT("Temps serveur de la circulation : %.3f ms en moyenne"), SSS->TempsMoyenMs));
		Ecrire(TEXT("serveur_dedie.txt"), B);
		for (const FString& L : B)
		{
			Test->AddInfo(L);
		}
		Test->TestTrue(TEXT("Serveur dédié : des voitures sur le serveur, aucune avec maillage"), Serveur >= 5 && AvecMaillageServeur == 0);
		Test->TestTrue(TEXT("Serveur dédié : l'invité les voit avec leur modèle"), Client >= 5 && AvecMaillageClient == Client);
		Test->TestTrue(TEXT("Serveur dédié : mêmes places (écart moyen sous 40 cm)"), Nombre > 50 && Somme / Nombre < 40.0);
		return true;
	}

private:
	FAutomationTestBase* Test;
	double Debut = 0.0, DebutEtape = 0.0, Somme = 0.0;
	bool bPret = false;
	float EcartMax = 0.f;
	int32 Nombre = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4DedieTest, "HotPoint.TM4.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4DedieTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Jeu;
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!CreerSol(this, 1500.0, FVector(1500.0, 1500.0, 100.0)))
	{
		return false;
	}
	FApp::SetUseFixedTimeStep(false);
	AddExpectedMessagePlain(TEXT("Invalid LongPackageName"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	Lancer(PIE_Client, 1, new FHotPointTM4Dedie(this));
	return true;
}

// =================================================================================================================================
// HotPoint.TM4.Charge
// =================================================================================================================================
class FHotPointTM4Charge : public IAutomationLatentCommand
{
public:
	explicit FHotPointTM4Charge(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointTM4Jeu;
		const double Maintenant = FPlatformTime::Seconds();
		if (Debut == 0.0)
		{
			Debut = Maintenant;
		}
		if (Maintenant - Debut > 420.0)
		{
			Test->AddError(FString::Printf(TEXT("Charge : délai dépassé à l'étape %d"), Etape));
			return true;
		}
		UWorld* S = Serveur();
		TArray<UWorld*> Clients = Mondes(NM_Client);
		if (!S || Clients.Num() < 9 || S->GetNumPlayerControllers() < 10 || S->GetTimeSeconds() < 5.0)
		{
			return false;
		}
		UHotPointCirculationSousSysteme* SSS = UHotPointCirculationSousSysteme::Get(S);
		if (!SSS)
		{
			return false;
		}
		const double T = S->GetTimeSeconds();
		auto Echantillon = [&](TArray<double>& Debits)
		{
			if (T - DernierDebit < 1.0 || !S->GetNetDriver())
			{
				return;
			}
			DernierDebit = T;
			double Somme = 0.0;
			int32 N = 0;
			for (UNetConnection* Co : S->GetNetDriver()->ClientConnections)
			{
				if (Co)
				{
					Somme += Co->OutBytesPerSecond;
					++N;
				}
			}
			if (N > 0)
			{
				Debits.Add(Somme / N);
			}
		};
		switch (Etape)
		{
		case 0:
		{
			const FString Json = HotPointTM4Outils::Grille(9, 250.0, TEXT("AVENUE"), 3, 24.0);
			bool bOk = SSS->Forcer(Json);
			for (UWorld* C : Clients)
			{
				if (UHotPointCirculationSousSysteme* SSC = UHotPointCirculationSousSysteme::Get(C))
				{
					bOk &= SSC->Forcer(Json);
				}
			}
			if (!Test->TestTrue(TEXT("Charge : circulation prête partout"), bOk))
			{
				return true;
			}
			// les 14 joueurs répartis sur la grille, au coin des pâtés de maisons (hors des chaussées) : les 10 de la partie, puis 4 posés
			auto Place = [](int32 K) { const int32 I = 1 + (K % 4) * 2, J = 1 + (K / 4) * 2;
				return FVector((I * 250.0 - 1000.0) * 100.0 + 1400.0, (J * 250.0 - 1000.0) * 100.0 + 1400.0, 120.0); };
			int32 K = 0;
			TArray<FHotPointCircJoueur> Quatorze;
			for (FConstPlayerControllerIterator It = S->GetPlayerControllerIterator(); It; ++It)
			{
				if (APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr)
				{
					P->SetActorLocation(Place(K));
					Quatorze.Add({ Place(K), FVector::ForwardVector });
					++K;
				}
			}
			while (Quatorze.Num() < 14)
			{
				Quatorze.Add({ Place(Quatorze.Num()), FVector::ForwardVector });
			}
			SSS->DefinirJoueursFictifs(Quatorze);
			SSS->DefinirActif(false);
			DebutEtape = T;
			Etape = 1;
			return false;
		}
		case 1: // 10 s sans circulation : le débit de base
			if (T - DebutEtape > 2.0)
			{
				Echantillon(Base);
			}
			if (T - DebutEtape < 12.0)
			{
				return false;
			}
			SSS->DefinirActif(true);
			DebutEtape = T;
			Etape = 2;
			return false;
		case 2: // 15 s pour remplir la ville, puis 20 s de mesure
			if (T - DebutEtape < 15.0)
			{
				return false;
			}
			if (Mesures.Num() == 0 && !bMesuresRemises)
			{
				SSS->RemettreMesures();
				bMesuresRemises = true;
			}
			Echantillon(Mesures);
			NbMax = FMath::Max(NbMax, SSS->NbVoitures());
			if (T - DebutEtape < 35.0)
			{
				return false;
			}
			{
				auto Moyenne = [](const TArray<double>& A) { double Total = 0.0; for (double X : A) { Total += X; } return A.Num() > 0 ? Total / A.Num() : 0.0; };
				const double DebitBase = Moyenne(Base), DebitAvec = Moyenne(Mesures);
				float SautMax = 0.f;
				int32 VoituresClients = 0;
				for (UWorld* C : Mondes(NM_Client))
				{
					for (TActorIterator<AHotPointVoitureCirculation> It(C); It; ++It)
					{
						SautMax = FMath::Max(SautMax, It->SautMaxCm);
						++VoituresClients;
					}
				}
				SSS->DefinirJoueursFictifs({});
				const int32 Cible = FMath::Min(FMath::RoundToInt(SSS->GetDonnees().Valeur(TEXT("plafond_serveur"), 96.f)),
					14 * FMath::RoundToInt(SSS->GetDonnees().Valeur(TEXT("voitures_par_joueur"), 12.f)));
				TArray<FString> B;
				B.Add(FString::Printf(TEXT("14 joueurs (hôte + 9 invités en partie, 50 ms, 1 %% ; + 4 posés), grille de 2 km : %d voitures au plus (visé %d), %.1f voitures vues par invité en moyenne"),
					NbMax, Cible, VoituresClients / 9.0));
				B.Add(FString::Printf(TEXT("Débit du serveur par joueur : %.0f o/s sans circulation, %.0f o/s avec : circulation = %.0f o/s par joueur (limite du moteur : 100 000 o/s ; budget 10 %% = 10 000)"),
					DebitBase, DebitAvec, DebitAvec - DebitBase));
				B.Add(FString::Printf(TEXT("Temps serveur de la circulation : %.3f ms en moyenne par image, %.3f ms au pire ; %d états envoyés en 20 s"),
					SSS->TempsMoyenMs, SSS->TempsMaxMs, SSS->NbEnvois));
				B.Add(FString::Printf(TEXT("Plus grand saut chez les invités : %.1f cm"), SautMax));
				Ecrire(TEXT("charge.txt"), B);
				for (const FString& L : B)
				{
					Test->AddInfo(L);
				}
				Test->TestTrue(TEXT("Charge : 90 % de la densité visée"), NbMax >= Cible * 9 / 10);
				Test->TestTrue(TEXT("Charge : circulation sous 10 000 o/s par joueur"), DebitAvec - DebitBase < 10000.0);
				Test->TestTrue(TEXT("Charge : temps serveur moyen sous 3,3 ms"), SSS->TempsMoyenMs < 3.3);
				Test->TestTrue(TEXT("Charge : aucun saut de plus de 1 m chez les invités"), SautMax < 100.f);
			}
			return true;
		default:
			return true;
		}
	}

private:
	FAutomationTestBase* Test;
	double Debut = 0.0, DebutEtape = 0.0, DernierDebit = 0.0;
	int32 Etape = 0, NbMax = 0;
	bool bMesuresRemises = false;
	TArray<double> Base, Mesures;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM4ChargeTest, "HotPoint.TM4.Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM4ChargeTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTM4Jeu;
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!CreerSol(this, 1500.0, FVector(1400.0, 1400.0, 100.0), 14))
	{
		return false;
	}
	FApp::SetUseFixedTimeStep(false);
	AddExpectedMessagePlain(TEXT("Invalid LongPackageName"), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);
	Lancer(PIE_ListenServer, 10, new FHotPointTM4Charge(this));
	return true;
}

#endif
