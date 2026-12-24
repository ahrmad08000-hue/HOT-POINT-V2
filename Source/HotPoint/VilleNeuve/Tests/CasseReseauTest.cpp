// Essai réseau de la casse des objets (fiche TASKS/TM3e-casse.md) : HotPoint.TM3.Reseau.
//
// Deux joueurs simulés dans le même éditeur : l'hôte (serveur d'écoute) et un invité, 50 ms de retard par sens et 1 % de paquets perdus
// chez l'invité (comme HotPoint.T02t.Reseau). Sur un sol plat de 2 km, deux rangées de « lampadaires » (cylindres en instances,
// étiquetés Cassable=LAMPADAIRE : les réglages du vrai Cassables.csv) :
//   - 10 sur la route de l'invité, tous les 20 m : il y fonce plein gaz et turbo (sa voiture, qu'il prédit chez lui) ;
//   - 5 sur la route d'une voiture du serveur (sans joueur, pilotée par l'essai), tous les 10 m.
// Vérifié : chaque objet casse sur le serveur et chez l'invité (le serveur décide ; l'invité casse les siens tout de suite, le serveur
// les confirme ; ceux de la voiture du serveur lui arrivent par le réseau) ; aucun objet cassé chez l'invité sans le serveur ; la voiture
// perd de la vitesse aux chocs mais garde plus de 40 % de sa vitesse (10 lampadaires en 3 s) ; l'invité et le serveur calculent la même voiture
// (écart au même pas au plus 30 cm, aucun saut de plus d'1 m d'une image à l'autre chez l'invité) ; les objets reviennent (retour forcé
// à 3 s, personne à moins de 100 m) chez les deux ; la secousse de caméra (07/11) : le serveur en envoie au conducteur, au plus une
// par perte, plafonnée, et elle démarre dans le monde de l'invité. Bilan : Saved/Claude/TM3/casse/reseau.txt.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "VilleNeuve/CasseMonde.h"
#include "VilleNeuve/CasseSecousse.h"

namespace HotPointCasseReseauEssai
{
	constexpr int32 RetardParSensMs = 50;
	constexpr int32 PertesPct = 1;
	/** Départs : l'invité sur y = 0, la voiture du serveur 30 m à côté [cm] */
	const FVector DepartInvite(-80000.0, 0.0, 60.0);
	const FVector DepartServeur(-80000.0, 3000.0, 60.0);
	/** Les objets : l'invité de x = -400 m à -220 m (tous les 20 m), le serveur de -700 m à -660 m (tous les 10 m) [cm] */
	constexpr int32 NombreInvite = 10;
	constexpr double PremierInviteX = -40000.0, PasInviteX = 2000.0;
	constexpr int32 NombreServeur = 5;
	constexpr double PremierServeurX = -70000.0, PasServeurX = 1000.0;
	/** Un lampadaire d'essai : cylindre du moteur (1 m de diamètre et de haut, centré) réduit à 30 cm de diamètre et 4 m de haut */
	const FVector EchelleObjet(0.3, 0.3, 4.0);
	/** Fin des étapes : l'invité lâche le gaz après x = -150 m, la voiture du serveur après -500 m ; puis freins [cm] */
	constexpr double FinInviteX = -15000.0, FinServeurX = -50000.0;
	constexpr double RetourS = 3.0;
	/** Délais [s] (temps réel) */
	constexpr double PreteDelaiS = 40.0, VolantDelaiS = 20.0, EssaiDelaiS = 120.0, RetourDelaiS = 25.0;
	constexpr double EcartMaxCm = 30.0, SautMaxCm = 100.0, GardeMin = 0.4;

	FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/TM3/casse");
	}

	AStaticMeshActor* PoserBoite(UWorld* Monde, UStaticMesh* Cube, const FTransform& Place)
	{
		AStaticMeshActor* Boite = Monde->SpawnActor<AStaticMeshActor>(Place.GetLocation(), Place.Rotator());
		if (Boite)
		{
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Boite->GetStaticMeshComponent()->SetStaticMesh(Cube);
			Boite->SetActorScale3D(Place.GetScale3D());
			Boite->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			// fixe, comme la ville : sur un sol mobile l'invité jette les corrections de position du serveur (voir CasseVitresReseauTest.cpp)
			Boite->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
		}
		return Boite;
	}

	/** Une rangée d'objets cassables (un acteur, un composant à instances hiérarchiques, sans collision : comme construire.py) */
	bool PoserRangee(UWorld* Monde, UStaticMesh* Cylindre, const TCHAR* Nom, double Y, double PremierX, double Pas, int32 Nombre)
	{
		FActorSpawnParameters Param;
		Param.Name = FName(Nom);
		AActor* Acteur = Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Param);
		if (!Acteur)
		{
			return false;
		}
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(Acteur, TEXT("Instances"));
		Acteur->SetRootComponent(C);
		C->SetStaticMesh(Cylindre);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->ComponentTags.Add(FName(TEXT("Cassable=LAMPADAIRE")));
		C->RegisterComponent();
		Acteur->AddInstanceComponent(C);
		for (int32 I = 0; I < Nombre; ++I)
		{
			C->AddInstance(FTransform(FRotator::ZeroRotator, FVector(PremierX + I * Pas, Y, 50.0 * EchelleObjet.Z), EchelleObjet));
		}
		return C->GetInstanceCount() == Nombre;
	}

	bool CreerMonde(FAutomationTestBase* Test)
	{
		UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("Nouvelle carte de test"), Monde))
		{
			return false;
		}
		Monde->GetWorldSettings()->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		UStaticMesh* Cylindre = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		if (!Test->TestNotNull(TEXT("Cube de base"), Cube) || !Test->TestNotNull(TEXT("Cylindre de base"), Cylindre))
		{
			return false;
		}
		if (!Test->TestNotNull(TEXT("Sol"), PoserBoite(Monde, Cube, FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, -50.0), FVector(2000.0, 2000.0, 1.0)))))
		{
			return false;
		}
		const bool bInvite = PoserRangee(Monde, Cylindre, TEXT("CasseEssai_RangeeInvite"), 0.0, PremierInviteX, PasInviteX, NombreInvite);
		const bool bServeur = PoserRangee(Monde, Cylindre, TEXT("CasseEssai_RangeeServeur"), DepartServeur.Y, PremierServeurX, PasServeurX, NombreServeur);
		if (!Test->TestTrue(TEXT("Les deux rangées d'objets"), bInvite && bServeur))
		{
			return false;
		}
		Monde->SpawnActor<APlayerStart>(DepartInvite + FVector(0.0, -2000.0, 40.0), FRotator::ZeroRotator);
		return true;
	}
}

/** Le retour forcé des objets pour l'essai, puis celui du CSV */
class FHotPointCasseRetourForce : public IAutomationLatentCommand
{
public:
	explicit FHotPointCasseRetourForce(float InRetour) : Retour(InRetour) {}
	virtual bool Update() override
	{
		UHotPointCasseSousSysteme::ForcerRetourPourEssai(Retour);
		return true;
	}

private:
	float Retour;
};

class FHotPointCasseReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointCasseReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointCasseReseauEssai;
		const double Horloge = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Horloge - DebutReel > PreteDelaiS)
			{
				return Echouer(FString::Printf(TEXT("la partie à deux n'est pas prête après %.0f s"), PreteDelaiS));
			}
			Preparer();
			return bEchec;
		}
		UWorld* MH = MondeH.Get();
		UWorld* MI = MondeI.Get();
		AHotPointVoiture* VH = VoitureH.Get();
		AHotPointVoiture* VS = VoitureS.Get();
		if (!MH || !MI || !VH || !VS)
		{
			return Echouer(TEXT("une partie ou une voiture a disparu"));
		}
		if (Horloge - DebutEssai > EssaiDelaiS)
		{
			return Echouer(FString::Printf(TEXT("essai pas fini après %.0f s (étape %d)"), EssaiDelaiS, Etape));
		}
		UHotPointCasseSousSysteme* CH = MH->GetSubsystem<UHotPointCasseSousSysteme>();
		UHotPointCasseSousSysteme* CI = MI->GetSubsystem<UHotPointCasseSousSysteme>();
		if (!CH || !CI)
		{
			return Echouer(TEXT("la casse n'existe pas dans une des deux parties"));
		}
		if (!VoitureI.IsValid())
		{
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					VoitureI = *It;
				}
			}
			if (!VoitureI.IsValid())
			{
				return Horloge - DebutEssai > VolantDelaiS ? Echouer(TEXT("l'invité ne conduit pas sa voiture")) : false;
			}
			Ecrire(FString::Printf(TEXT("l'invité est au volant ; casse : %d objets sur le serveur (empreinte %08x), %d chez l'invité (%08x) ; acteur réseau %s chez l'invité"),
				CH->NombreObjets(), static_cast<uint32>(CH->Empreinte()), CI->NombreObjets(), static_cast<uint32>(CI->Empreinte()),
				CI->GetReseau() ? TEXT("reçu") : TEXT("pas encore reçu")));
			Test->TestTrue(TEXT("Réseau : la casse est en service sur les deux machines, avec le même catalogue (15 objets, même empreinte)"),
				CH->EstActive() && CI->EstActive() && CH->NombreObjets() == NombreInvite + NombreServeur && CI->NombreObjets() == CH->NombreObjets()
				&& CI->Empreinte() == CH->Empreinte());
			for (int32 O = 0; O < CH->NombreObjets(); ++O)
			{
				FVector Pied;
				int32 Type;
				CH->InfosObjet(O, Pied, Type);
				(FMath::Abs(Pied.Y) < 100.0 ? ObjetsInvite : ObjetsServeur).Add(O);
			}
		}
		AHotPointVoiture* VI = VoitureI.Get();
		Mesurer(VH, VI, VS, CH, CI, MI);

		FHotPointEntreesVoiture TouchesI;
		FHotPointEntreesVoiture TouchesS;
		switch (Etape)
		{
		case 0:
			// les deux foncent : l'invité plein gaz et turbo, la voiture du serveur plein gaz
			TouchesI.Gaz = 1.f;
			TouchesI.bNitro = true;
			TouchesS.Gaz = VS->GetActorLocation().X < FinServeurX ? 1.f : 0.f;
			TouchesS.Frein = VS->GetActorLocation().X < FinServeurX ? 0.f : 1.f;
			if (VH->GetActorLocation().X > FinInviteX)
			{
				Ecrire(FString::Printf(TEXT("passage fini : l'invité à %.0f km/h (serveur), la voiture du serveur à %.0f km/h"), VH->GetVitesseKmh(), VS->GetVitesseKmh()));
				Etape = 1;
			}
			break;
		case 1:
			TouchesI.Frein = 1.f;
			TouchesS.Frein = 1.f;
			if (VH->GetVitesseKmh() < 1.f && VS->GetVitesseKmh() < 1.f)
			{
				Etape = 2;
				DebutRetour = Horloge;
				Ecrire(FString::Printf(TEXT("arrêtées (invité à x = %.0f m, serveur à x = %.0f m) : on attend le retour des objets"), VH->GetActorLocation().X / 100.0, VS->GetActorLocation().X / 100.0));
			}
			break;
		case 2:
			TouchesI.Frein = 1.f;
			TouchesS.Frein = 1.f;
			if ((CH->NombreCasses() == 0 && CI->NombreCasses() == 0) || Horloge - DebutRetour > RetourDelaiS)
			{
				TempsRetour = Horloge - DebutRetour;
				Conclure(CH, CI, VI);
				return true;
			}
			break;
		default:
			break;
		}
		VI->DefinirEntrees(TouchesI);
		VS->DefinirEntrees(TouchesS);
		return false;
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(FString::Printf(TEXT("Réseau (casse) : %s"), *Message));
		bEchec = true;
		Ecrire(TEXT("ÉCHEC : ") + Message);
		Enregistrer();
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogTemp, Display, TEXT("TM3e %s"), *Texte);
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Enregistrer()
	{
		const FString Dossier = HotPointCasseReseauEssai::Dossier();
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier);
		FFileHelper::SaveStringArrayToFile(Bilan, *(Dossier / TEXT("reseau.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Trace.Insert(TEXT("t_s,x_serveur_cm,x_invite_cm,kmh_serveur,kmh_invite,casses_serveur,casses_invite,saut_cm"), 0);
		FFileHelper::SaveStringArrayToFile(Trace, *(Dossier / TEXT("reseau_trace.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	void Preparer()
	{
		using namespace HotPointCasseReseauEssai;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer)
			{
				MondeH = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MH = MondeH.Get();
		if (!MH || !MondeI.IsValid())
		{
			return;
		}
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController())
			{
				Invite = Cast<AHotPointPersonnage>(PC->GetPawn());
			}
		}
		if (!Invite || MH->GetTimeSeconds() < 3.0)
		{
			return;
		}
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* Voiture = MH->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, DepartInvite), Param);
		AHotPointVoiture* Autre = MH->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, DepartServeur), Param);
		if (!Voiture || !Autre)
		{
			Echouer(TEXT("voitures non posées sur le serveur"));
			return;
		}
		Voiture->bGaree = false;
		Autre->bGaree = false;
		Invite->SetActorLocation(DepartInvite - FVector(0.0, 300.0, 0.0));
		if (!Invite->MonterDans(Voiture))
		{
			Echouer(TEXT("l'invité ne monte pas dans la voiture (serveur)"));
			return;
		}
		VoitureH = Voiture;
		VoitureS = Autre;
		bPret = true;
		DebutEssai = FPlatformTime::Seconds();
		Ecrire(TEXT("deux voitures posées sur le serveur ; l'invité monte dans la sienne"));
	}

	void Mesurer(AHotPointVoiture* VH, AHotPointVoiture* VI, AHotPointVoiture* VS, UHotPointCasseSousSysteme* CH, UHotPointCasseSousSysteme* CI, UWorld* MI)
	{
		using namespace HotPointCasseReseauEssai;
		// chaque objet vu cassé au moins une fois, sur chaque machine ; un objet cassé chez l'invité alors que le serveur ne l'a jamais cassé
		for (int32 O = 0; O < CH->NombreObjets(); ++O)
		{
			if (CH->EstCasse(O))
			{
				VusServeur.Add(O);
			}
			if (CI->EstCasse(O))
			{
				VusInvite.Add(O);
				if (!VusServeur.Contains(O))
				{
					AvantServeur.Add(O);
				}
			}
		}
		// la vitesse (serveur) : juste avant le premier choc de l'invité, et la plus basse ensuite pendant le passage
		const double Kmh = VH->GetVitesseKmh();
		const double X = VH->GetActorLocation().X;
		if (Etape == 0)
		{
			if (X < PremierInviteX - 600.0)
			{
				VitesseAvant = Kmh;
			}
			else if (X < PremierInviteX + (NombreInvite - 1) * PasInviteX + 600.0)
			{
				VitesseMinPassage = FMath::Min(VitesseMinPassage, Kmh);
				VitesseMaxPassage = FMath::Max(VitesseMaxPassage, Kmh);
			}
		}
		// le saut d'une image chez l'invité : sa place moins (place d'avant + vitesse d'avant × durée de l'image). Physique à pas fixe de
		// 1/60 s (DefaultEngine.ini, AsyncFixedTimeStepSize) : juste après une image longue (accroc du processus d'essai : 3 mondes et
		// l'éditeur ensemble), la voiture rattrape un pas d'un coup (114 cm à 247 km/h) sans aucun recalage du réseau (07/11 : recalages
		// au plus 14 cm, sauts de 160 cm seulement après des images de 25 à 59 ms). Ces sauts sont mesurés à part ; le seuil vaut pour
		// les images régulières (cette image et les deux d'avant à moins de 1,35 fois la durée moyenne), où un recalage se verrait aussi.
		const FVector P = VI->GetActorLocation();
		const FVector V = VI->GetVelocity();
		const double Dt = MI->GetDeltaSeconds();
		double Saut = 0.0;
		if (Dt > 0.0)
		{
			DureeMoyenne = Images == 0 ? Dt : 0.95 * DureeMoyenne + 0.05 * Dt;
			++Images;
			DureesRecentes[2] = DureesRecentes[1];
			DureesRecentes[1] = DureesRecentes[0];
			DureesRecentes[0] = Dt;
		}
		const bool bReguliere = FMath::Max3(DureesRecentes[0], DureesRecentes[1], DureesRecentes[2]) <= 1.35 * DureeMoyenne;
		if (bPrecedent && Dt > 0.0 && Images > 30)
		{
			Saut = FVector::Dist(P, PrecedentI + VitessePrecedenteI * Dt);
			if (bReguliere)
			{
				SautMax = FMath::Max(SautMax, Saut);
			}
			else
			{
				SautMaxAccroc = FMath::Max(SautMaxAccroc, Saut);
				++ImagesIrregulieres;
			}
		}
		bPrecedent = true;
		PrecedentI = P;
		VitessePrecedenteI = V;
		const FHotPointMesuresRecalage Recalage = VI->GetMesuresRecalage();
		if (X < PremierInviteX - 600.0)
		{
			EcartAvantChocsCm = Recalage.PlaceMaxCm;
		}
		Trace.Add(FString::Printf(TEXT("%.3f,%.0f,%.0f,%.1f,%.1f,%d,%d,%.1f"), FPlatformTime::Seconds() - DebutEssai, X, P.X, Kmh, VI->GetVitesseKmh(),
			CH->NombreCasses(), CI->NombreCasses(), Saut));
	}

	void Conclure(UHotPointCasseSousSysteme* CH, UHotPointCasseSousSysteme* CI, AHotPointVoiture* VI)
	{
		using namespace HotPointCasseReseauEssai;
		const FHotPointCasseMesures& MH = CH->GetMesures();
		const FHotPointCasseMesures& MI = CI->GetMesures();
		const FHotPointMesuresRecalage Recalage = VI->GetMesuresRecalage();
		auto Compter = [](const TSet<int32>& Vus, const TArray<int32>& Liste)
		{
			int32 N = 0;
			for (const int32 O : Liste)
			{
				N += Vus.Contains(O) ? 1 : 0;
			}
			return N;
		};
		const int32 InviteServeur = Compter(VusServeur, ObjetsInvite);
		const int32 InviteInvite = Compter(VusInvite, ObjetsInvite);
		const int32 ServeurServeur = Compter(VusServeur, ObjetsServeur);
		const int32 ServeurInvite = Compter(VusInvite, ObjetsServeur);
		const double Garde = VitesseAvant > 1.0 ? VitesseMinPassage / VitesseAvant : 0.0;
		Ecrire(FString::Printf(TEXT("objets de l'invité : %d/%d cassés sur le serveur, %d/%d chez l'invité ; objets de la voiture du serveur : %d/%d sur le serveur, %d/%d chez l'invité ; cassés chez l'invité avant le serveur (prédits) : %d"),
			InviteServeur, NombreInvite, InviteInvite, NombreInvite, ServeurServeur, NombreServeur, ServeurInvite, NombreServeur, AvantServeur.Num()));
		Ecrire(FString::Printf(TEXT("serveur : %d chocs, %d pertes de vitesse (au plus %.1f %% en un pas), %d voitures suivies ; invité : %d chocs, %d pertes, %d prédits, %d confirmés, %d non confirmés, %d reçus du serveur ; morceaux lancés chez l'invité : %d doubles, %d éclats"),
			MH.Chocs, MH.Pertes, MH.PerteMaxPart * 100.0, MH.Voitures, MI.Chocs, MI.Pertes, MI.Predits, MI.Confirmes, MI.NonConfirmes, MI.Recus, MI.Envols, MI.Eclats));
		Ecrire(FString::Printf(TEXT("vitesse de l'invité (serveur) : %.0f km/h avant le premier objet, %.0f à %.0f km/h pendant le passage (%.0f %% gardés au plus bas)"),
			VitesseAvant, VitesseMinPassage, VitesseMaxPassage, Garde * 100.0));
		Ecrire(FString::Printf(TEXT("l'invité et le serveur : écart au même pas au plus %.1f cm (%.1f cm avant les objets), %d recalages sur %d états ; plus grand saut d'une image régulière chez l'invité %.1f cm ; après une image longue %.1f cm (%d images irrégulières sur %d, durée moyenne %.1f ms)"),
			Recalage.PlaceMaxCm, EcartAvantChocsCm, Recalage.Appliques, Recalage.Recus, SautMax, SautMaxAccroc, ImagesIrregulieres, Images, DureeMoyenne * 1000.0));
		Ecrire(FString::Printf(TEXT("retour des objets (forcé à %.0f s) : %d cassés sur le serveur, %d chez l'invité, %.1f s après l'arrêt"),
			RetourS, CH->NombreCasses(), CI->NombreCasses(), TempsRetour));
		const int32 SecoussesInvite = UHotPointCasseMotif::Departs(MondeI.Get());
		const int32 SecoussesHote = UHotPointCasseMotif::Departs(MondeH.Get());
		const float EchelleMax = CH->GetReglages().SecousseEchelle;
		Ecrire(FString::Printf(TEXT("secousses de caméra : %d envoyées par le serveur (pour %d pertes, échelle au plus %.2f sur %.2f), %d démarrées chez l'invité, %d chez l'hôte"),
			MH.Secousses, MH.Pertes, MH.SecousseMax, EchelleMax, SecoussesInvite, SecoussesHote));
		Enregistrer();

		Test->TestEqual(TEXT("Réseau : le serveur casse les 10 objets que l'invité fauche"), InviteServeur, NombreInvite);
		Test->TestEqual(TEXT("Réseau : l'invité les voit tous cassés"), InviteInvite, NombreInvite);
		Test->TestEqual(TEXT("Réseau : le serveur casse les 5 objets de sa voiture"), ServeurServeur, NombreServeur);
		Test->TestEqual(TEXT("Réseau : l'invité les reçoit tous cassés (le serveur décide)"), ServeurInvite, NombreServeur);
		Test->TestTrue(TEXT("Réseau : l'invité casse ses objets tout de suite chez lui, et le serveur les confirme tous"),
			MI.Predits >= NombreInvite && MI.Confirmes == MI.Predits && MI.NonConfirmes == 0);
		Test->TestTrue(TEXT("Réseau : les objets de la voiture du serveur ne sont jamais cassés chez l'invité avant le serveur"),
			!ObjetsServeur.ContainsByPredicate([this](int32 O) { return AvantServeur.Contains(O); }));
		Test->TestTrue(TEXT("Réseau : la voiture perd de la vitesse aux chocs (serveur et invité)"), MH.Pertes >= 3 && MI.Pertes >= 3);
		Test->TestTrue(FString::Printf(TEXT("Réseau : ralentie mais pas arrêtée : au plus bas, plus de %.0f %% de la vitesse d'avant les objets"), GardeMin * 100.0),
			VitesseAvant > 50.0 && Garde > GardeMin);
		Test->TestTrue(FString::Printf(TEXT("Réseau : l'invité et le serveur calculent la même voiture (écart au même pas au plus %.0f cm)"), EcartMaxCm),
			Recalage.Trouves > 0 && Recalage.PlaceMaxCm <= EcartMaxCm);
		Test->TestTrue(FString::Printf(TEXT("Réseau : aucun saut de plus de %.0f cm d'une image régulière à l'autre chez l'invité"), SautMaxCm), SautMax <= SautMaxCm);
		// la mesure n'a de sens que si la plupart des images sont régulières (sinon le processus d'essai est trop chargé : le dire)
		Test->TestTrue(FString::Printf(TEXT("Réseau : au moins 80 %% d'images régulières pour mesurer les sauts (%d irrégulières sur %d)"), ImagesIrregulieres, Images),
			Images > 100 && ImagesIrregulieres * 5 <= Images);
		Test->TestTrue(TEXT("Réseau : les objets reviennent sur le serveur et chez l'invité"), CH->NombreCasses() == 0 && CI->NombreCasses() == 0);
		// la secousse : décidée par le serveur (au plus une par perte, échelle plafonnée), jouée dans le monde de l'invité qui conduit ;
		// l'appel n'est pas garanti (1 % de paquets perdus ici) : au moins une suffit à prouver le chemin
		Test->TestTrue(TEXT("Réseau : le serveur envoie une secousse au conducteur à ses pertes de vitesse (au plus une par perte, plafonnée)"),
			MH.Secousses >= 3 && MH.Secousses <= MH.Pertes && MH.SecousseMax > 0.f && MH.SecousseMax <= EchelleMax + 1.0e-4f);
		Test->TestTrue(TEXT("Réseau : la secousse démarre chez l'invité qui conduit"), SecoussesInvite >= 1 && SecoussesInvite <= MH.Secousses);
		// les sons de casse (08/11) : joués chez l'invité, un par objet cassé près de sa caméra ; seulement si le pack du créateur est là
		// (il est hors Git : sur une autre machine, la casse reste muette)
		Ecrire(FString::Printf(TEXT("sons de casse chez l'invité : %d variantes chargées, %d sons joués"), MI.SonsCharges, MI.Sons));
		Enregistrer();
		if (MI.SonsCharges > 0)
		{
			Test->TestTrue(TEXT("Réseau : l'invité entend la casse (un son par objet cassé près de lui)"), MI.Sons >= NombreInvite);
		}
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureH;
	TWeakObjectPtr<AHotPointVoiture> VoitureS;
	TWeakObjectPtr<AHotPointVoiture> VoitureI;
	bool bPret = false;
	bool bEchec = false;
	double DebutReel = FPlatformTime::Seconds();
	double DebutEssai = 0.0;
	double DebutRetour = 0.0;
	double TempsRetour = 0.0;
	int32 Etape = 0;
	TArray<int32> ObjetsInvite;
	TArray<int32> ObjetsServeur;
	TSet<int32> VusServeur;
	TSet<int32> VusInvite;
	TSet<int32> AvantServeur;
	double VitesseAvant = 0.0;
	double VitesseMinPassage = 1.0e9;
	double VitesseMaxPassage = 0.0;
	double EcartAvantChocsCm = 0.0;
	bool bPrecedent = false;
	FVector PrecedentI = FVector::ZeroVector;
	FVector VitessePrecedenteI = FVector::ZeroVector;
	double SautMax = 0.0;
	/** Le saut juste après une image longue (accroc du processus d'essai), mesuré à part ; images vues et images irrégulières */
	double SautMaxAccroc = 0.0;
	int32 Images = 0;
	int32 ImagesIrregulieres = 0;
	double DureeMoyenne = 0.0;
	double DureesRecentes[3] = { 0.0, 0.0, 0.0 };
	TArray<FString> Bilan;
	TArray<FString> Trace;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTM3ReseauTest, "HotPoint.TM3.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTM3ReseauTest::RunTest(const FString& Parameters)
{
	using namespace HotPointCasseReseauEssai;
	AHotPointVoiture::ForcerModePourEssai(false);
	if (!CreerMonde(this))
	{
		return false;
	}
	FApp::SetUseFixedTimeStep(false);
	// le personnage de l'hôte posé sur le sol de cette carte jamais enregistrée ne se retrouve pas chez l'invité (piège connu, noté dans
	// HotPointT02sTest.cpp) : cette erreur-là, et elle seule, ne compte pas
	AddExpectedMessagePlain(TEXT("Invalid LongPackageName \"StaticMeshActor_0\""), ELogVerbosity::Error, EAutomationExpectedMessageFlags::Contains, -1);

	// hôte (serveur d'écoute) + 1 invité dans le même éditeur, émulation réseau chez l'invité (comme HotPoint.T02t.Reseau)
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetPlayNetMode(PIE_ListenServer);
	Reglages->SetRunUnderOneProcess(true);
	Reglages->SetPlayNumberOfClients(2);
	Reglages->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
	Emulation.bIsNetworkEmulationEnabled = true;
	Emulation.EmulationTarget = NetworkEmulationTarget::Client;
	Emulation.CurrentProfile = TEXT("Custom");
	Emulation.OutPackets.MinLatency = RetardParSensMs;
	Emulation.OutPackets.MaxLatency = RetardParSensMs;
	Emulation.OutPackets.PacketLossPercentage = PertesPct;
	Emulation.InPackets.MinLatency = RetardParSensMs;
	Emulation.InPackets.MaxLatency = RetardParSensMs;
	Emulation.InPackets.PacketLossPercentage = PertesPct;
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseRetourForce(static_cast<float>(RetourS)));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseRetourForce(-1.f));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
