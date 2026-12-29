// 08.15 : la police IA en voiture (fiche TASKS/T0815-police-voiture.md).
//   Routes      : les chemins par les voies de la vraie ville (sans monde) ; -T0815Data=<dossier> : une autre ville
//   Regle       : le compte de la saisie (sans monde)
//   Poursuite   : une petite ville plate avec des immeubles, un voleur au volant : la voiture arrive cachée, le rattrape, le saisit ;
//                 l'agent descend, puis reprend sa voiture quand il repart
//   Obstacles   : une patrouille parmi des voitures garées et des barrages
//   ServeurDedie: serveur dédié + 2 invités, 100 ms, 1 % : la barre, l'éjection, la voiture fermée à un tricheur

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/Tests/HotPointTM4Outils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Partie/HotPointPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointActeur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Police/HotPointPolicierIA.h"
#include "Police/Voiture/HotPointPoliceVoitures.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "Prison/HotPointArrestation.h"
#include "Salon/HotPointSalon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Vehicles/Degats/HotPointDegatsVoiture.h"
#include "Vehicles/Saisie/HotPointSaisie.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointT0815
{
	static void Dire(const FString& T) { UE_LOG(LogHotPoint, Display, TEXT("T0815 %s"), *T); }

	static void Variable(const TCHAR* Nom, int32 V)
	{
		if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Nom))
		{
			C->Set(V);
		}
	}

	// ======================================================================================================== une ville d'essai

	constexpr int32 VilleN = 5;
	constexpr double VillePasM = 150.0;

	static FString Plan() { return HotPointTM4Outils::Grille(VilleN, VillePasM, TEXT("RUE"), 2, 16.0); }

	static AStaticMeshActor* Bloc(UWorld* W, const FVector& Centre, const FVector& TailleM, float Lacet = 0.f)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(Centre, FRotator(0.f, Lacet, 0.f));
		A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(Cube);
		A->SetActorScale3D(TailleM);
		A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		return A;
	}

	/** Le sol, un immeuble par pâté (12 m derrière le bord de la chaussée) */
	/** bParc : le pâté du milieu est un parc (herbe, arbres, un muret), à 75 m de toute rue en son centre */
	static bool CreerVille(FAutomationTestBase* Test, bool bParc = false)
	{
		UWorld* W = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("carte d'essai"), W))
		{
			return false;
		}
		W->GetWorldSettings()->DefaultGameMode = AHotPointModeFPS::StaticClass();
		Bloc(W, FVector(0.0, 0.0, -50.0), FVector(2000.0, 2000.0, 1.0));
		const double Demi = 0.5 * VillePasM * (VilleN - 1);
		for (int32 I = 0; I + 1 < VilleN; ++I)
		{
			for (int32 J = 0; J + 1 < VilleN; ++J)
			{
				if (bParc && I == 1 && J == 1)
				{
					for (int32 A = 0; A < 24; ++A)
					{
						// des arbres en cercles, le milieu dégagé ; un muret au sud
						const double Angle = A * 2.399963, R = 28.0 + 1.2 * A;
						Bloc(W, (FVector(I + 0.5, J + 0.5, 0.0) * VillePasM - FVector(Demi, Demi, 0.0) + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 3.0)) * 100.0, FVector(0.6, 0.6, 6.0));
					}
					Bloc(W, (FVector(I + 0.5, J + 0.5, 0.0) * VillePasM - FVector(Demi, Demi + 40.0, -0.6)) * 100.0, FVector(50.0, 0.5, 1.2));
					continue;
				}
				Bloc(W, FVector((I + 0.5) * VillePasM - Demi, (J + 0.5) * VillePasM - Demi, 10.0) * 100.0, FVector(VillePasM - 26.0, VillePasM - 26.0, 20.0));
			}
		}
		W->SpawnActor<APlayerStart>(FVector(-30000.0 + 1500.0, -30000.0 + 1100.0, 120.0), FRotator::ZeroRotator);
		return true;
	}

	static AHotPointVoiture* PoserVoiture(UWorld* W, const FVector& Sol, float Lacet, FName Type)
	{
		const FTransform Ou(FRotator(0.f, Lacet, 0.f), Sol + FVector(0.0, 0.0, 60.0));
		AHotPointVoiture* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		V->bGaree = false;
		V->TypeVoiture = Type;
		V->FinishSpawning(Ou);
		return V;
	}

	/** Un voleur qui conduit tout seul, de rue en rue (les mêmes touches qu'un joueur) */
	struct FFuyard
	{
		FHotPointPiloteIA Pilote;
		FVector But = FVector::ZeroVector;
		FRandomStream Hasard = FRandomStream(815);
		bool bPret = false;
		void Rouler(AHotPointVoiture* V, const FHotPointCirculationReseau& R, float Kmh, double T)
		{
			if (!bPret)
			{
				bPret = true;
				Pilote.Demarrer(FHotPointPiloteIA::EComportement::Poursuivre, TEXT("POLICE_PALIER_4"), 0);
				FHotPointPlanPilote P;
				P.Chemin = [V, &R](const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)
				{
					FHotPointCheminRoute C;
					if (!HotPointRoutesPolice::Chemin(R, FVector(Ici * 100.0, 55.0), FVector(Nez, 0.0), FVector(Vers * 100.0, 0.0), C)) { return false; }
					for (const FVector& Q : C.Points) { Out.Add(FVector2D(Q) / 100.0); }
					return true;
				};
				P.LigneLibre = [](const FVector2D&, const FVector2D&) { return false; };
				Pilote.DefinirPlan(MoveTemp(P));
			}
			if (But.IsZero() || FVector::Dist2D(But, V->GetActorLocation()) < 4000.0)
			{
				FVector D;
				HotPointRoutesPolice::PointAuHasard(R, FVector::ZeroVector, 8000.f, 40000.f, Hasard, But, D);
				Pilote.RefaireChemin();
			}
			FHotPointVueIA Vue;
			Vue.bAller = true;
			Vue.CiblePos = But;
			Vue.VitesseMaxKmh = Kmh;
			V->DefinirEntrees(Pilote.Decider(*V, Vue, static_cast<float>(T)));
		}
	};

	static void Freiner(AHotPointVoiture* V)
	{
		FHotPointEntreesVoiture E;
		E.Frein = V->GetVitesseSolKmh() > 3.f ? 1.f : 0.f;
		E.bFreinMain = V->GetVitesseSolKmh() <= 3.f;
		V->DefinirEntrees(E);
	}

	DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FTemps, bool, bFixe);
	bool FTemps::Update()
	{
		FApp::SetUseFixedTimeStep(bFixe);
		FApp::SetFixedDeltaTime(1.0 / 60.0);
		Variable(TEXT("HotPoint.Police.Voitures"), bFixe ? 2 : 1);
		return true;
	}

	/** Un essai solo : des étapes numérotées, le temps du jeu, une limite */
	class FSolo : public IAutomationLatentCommand
	{
	public:
		FSolo(FAutomationTestBase* InTest, double InMax) : Test(InTest), Max(InMax) {}
		virtual bool Update() override
		{
			if (!Monde.IsValid())
			{
				for (const FWorldContext& C : GEngine->GetWorldContexts())
				{
					UWorld* W = C.World();
					APlayerController* P = C.WorldType == EWorldType::PIE && W ? W->GetFirstPlayerController() : nullptr;
					if (P && P->GetPawn() && AHotPointEtatJoueur::De(P->GetPawn()))
					{
						Monde = W;
						PC = P;
						Debut = DebutEtape = W->GetTimeSeconds();
					}
				}
				if (FPlatformTime::Seconds() - Reel > 90.0) { Test->AddError(TEXT("la partie ne démarre pas")); return true; }
				return false;
			}
			T = Monde->GetTimeSeconds();
			if (T - Debut > Max) { Test->AddError(FString::Printf(TEXT("étape %d : trop long (%.0f s de jeu)"), Etape, T - Debut)); return true; }
			return Avancer();
		}
	protected:
		virtual bool Avancer() = 0;
		double Depuis() const { return T - DebutEtape; }
		void Passer() { Dire(FString::Printf(TEXT("étape %d finie en %.1f s"), Etape, Depuis())); ++Etape; DebutEtape = T; }
		void Voir(bool bVrai, const FString& Quoi) { if (bVrai) { Dire(TEXT("vu : ") + Quoi); } else { Test->AddError(Quoi); } }
		UHotPointPolice* Police() const { return UHotPointPolice::Get(Monde.Get()); }
		FAutomationTestBase* Test;
		double Max;
		TWeakObjectPtr<UWorld> Monde;
		TWeakObjectPtr<APlayerController> PC;
		int32 Etape = 0;
		double Debut = 0.0, DebutEtape = 0.0, T = 0.0, Reel = FPlatformTime::Seconds();
	};

	// ======================================================================================================== Poursuite

	class FPoursuite : public FSolo
	{
	public:
		FPoursuite(FAutomationTestBase* InTest) : FSolo(InTest, 260.0) {}
	private:
		AHotPointPolicierIA* Agent() const { const TArray<AHotPointPolicierIA*> L = Police()->GetPoliciers(); return L.Num() ? L[0] : nullptr; }

		void Suivre()
		{
			AHotPointPolicierIA* A = Agent();
			const AHotPointVoiture* VP = A ? A->GetVoiture() : nullptr;
			if (!VP || !Voiture.IsValid()) { return; }
			const double D = FVector::Dist2D(VP->GetActorLocation(), Voiture->GetActorLocation()) / 100.0;
			Proche = FMath::Min(Proche, D);
			if (D < 30.0) { TempsPres += T - Avant; }
			KmhMax = FMath::Max(KmhMax, VP->GetVitesseSolKmh());
			if (VP->GetVitesseSolKmh() < 3.f && A->GetVolant().Conduite == EHotPointConduitePolice::Poursuite && D > 15.0) { Arretee += T - Avant; }
			if (T > Journal)
			{
				Journal = T + 2.0;
				Dire(FString::Printf(TEXT("%.0f s : police %s (pilote %s) %.0f km/h en (%.0f ; %.0f), voleur %.0f km/h en (%.0f ; %.0f), écart %.0f m, voit %d, jauge %.1f, décalage %.1f, libre %.0f m, sirène %d"),
					T - Debut, FHotPointVolantPolice::Nom(A->GetVolant().Conduite), FHotPointPiloteIA::NomEtat(A->GetVolant().Pilote.GetEtat()), VP->GetVitesseSolKmh(),
					VP->GetActorLocation().X / 100.0, VP->GetActorLocation().Y / 100.0, Voiture->GetVitesseSolKmh(), Voiture->GetActorLocation().X / 100.0, Voiture->GetActorLocation().Y / 100.0,
					D, A->VoitSaCible() ? 1 : 0, A->GetJauge(), A->GetVolant().DecalageM, A->GetVolant().LibreM, VP->GetSon()->GetSirene() != EHotPointSirene::Eteinte ? 1 : 0));
			}
		}

		void Zone() const
		{
			UHotPointEvenements::Get(Monde.Get())->DiffuserZoneRecherche(PC->GetPawn(), Voiture.IsValid() ? Voiture->GetActorLocation() : PC->GetPawn()->GetActorLocation(), 6000.f);
		}

		virtual bool Avancer() override
		{
			UWorld* W = Monde.Get();
			const FHotPointCirculationReseau& R = UHotPointCirculationSousSysteme::Get(W)->GetReseau();
			AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(PC->PlayerState);
			Suivre();
			Avant = T;
			switch (Etape)
			{
			case 0:
			{
				Voir(UHotPointCirculationSousSysteme::Get(W)->Forcer(Plan()), TEXT("les voies de la ville d'essai"));
				UHotPointCirculationSousSysteme::Get(W)->DefinirDensite(0, 0);
				Police()->DefinirPlacesPourTest(1);
				// une graine par essai, écrite au journal ; -T0815Graine=N la rejoue
				int32 Graine = 1;
				FParse::Value(FCommandLine::Get(), TEXT("T0815Graine="), Graine);
				Dire(FString::Printf(TEXT("graine %d"), Graine));
				UHotPointPoliceVoitures::Get(W)->DefinirGraine(Graine);
				Fuyard.Hasard.Initialize(800 + Graine);
				Corps = PC->GetPawn();
				FVector L, D;
				HotPointRoutesPolice::PointAuHasard(R, FVector::ZeroVector, 0.f, 9000.f, Fuyard.Hasard, L, D);
				Voiture = PoserVoiture(W, L, static_cast<float>(D.Rotation().Yaw), TEXT("CIVILE_SPORT"));
				Corps->SetActorLocation(L + FVector(-D.Y, D.X, 0.0) * -220.0 + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 1:
			{
				if (Depuis() < 1.0) { return false; }
				FString Raison;
				UHotPointConduitePack* C = UHotPointConduitePack::De(Corps.Get());
				Voir(C && C->Monter(Voiture.Get(), &Raison), TEXT("le voleur est au volant ") + Raison);
				Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
				Etat->ServeurDefinirChaleur(40.f); // palier 2 : une voiture
				Etat->ServeurDefinirRecherche(true);
				Zone();
				Passer();
				return false;
			}
			case 2:
			{
				Fuyard.Rouler(Voiture.Get(), R, 60.f, T);
				AHotPointPolicierIA* A = Agent();
				if (!A && Depuis() < 15.0) { return false; }
				Voir(A && A->GetVoiture(), TEXT("le premier policier arrive en voiture"));
				if (!A || !A->GetVoiture()) { return true; }
				const double D = FVector::Dist2D(A->GetVoiture()->GetActorLocation(), Voiture->GetActorLocation()) / 100.0;
				Voir(D >= 85.0 && !UHotPointPoliceVoitures::Get(W)->UnJoueurVoit(A->GetVoiture()->GetActorLocation(), 8000.f, 26000.f), FString::Printf(TEXT("cachée, à %.0f m du voleur"), D));
				A->GetVoiture()->OnChoc.AddLambda([this](AHotPointVoiture*, AActor* Autre, float Kmh, FVector, FVector N)
				{
					if (FMath::Abs(N.Z) < 0.7 && Autre != Voiture.Get()) { ++Murs; MurMax = FMath::Max(MurMax, Kmh); Dire(FString::Printf(TEXT("choc de la police contre %s à %.0f km/h"), *GetNameSafe(Autre), Kmh)); }
				});
				Passer();
				return false;
			}
			case 3:
				Fuyard.Rouler(Voiture.Get(), R, 80.f, T);
				if (FMath::Fmod(T, 5.0) < 0.02) { Zone(); }
				if (TempsPres < 8.0 && Depuis() < 90.0) { return false; }
				Voir(TempsPres >= 8.0, FString::Printf(TEXT("un voleur qui fuit à 80 km/h est rattrapé en %.0f s et tenu à moins de 30 m (au plus près %.0f m, pointe %.0f km/h)"), Depuis(), Proche, KmhMax));
				Voir(MurMax < 45.f, FString::Printf(TEXT("sans gros choc contre le décor (%d chocs, %.0f km/h au plus)"), Murs, MurMax));
				Voir(Arretee < 6.0, FString::Printf(TEXT("sans rester arrêtée (%.1f s)"), Arretee));
				Voir(Agent() && Agent()->GetVoiture() && Agent()->GetVoiture()->GetSon()->GetSirene() != EHotPointSirene::Eteinte, TEXT("sirène allumée"));
				Voir(Police()->NbQuiVoient(Corps.Get()) == 1, TEXT("le voleur est compté « vu »"));
				Passer();
				return false;
			case 4: // il s'arrête : il est coincé, sa voiture est saisie
				if (Voiture.IsValid() && UHotPointConduitePack::De(Corps.Get())->GetVoiture()) { Freiner(Voiture.Get()); }
				Barre = Voiture.IsValid() && !Voiture->EstSaisie() ? FMath::Max(Barre, Voiture->GetSaisie01()) : Barre;
				if (Voiture.IsValid() && Voiture->GetVitesseSolKmh() < 3.f && Arret.IsZero()) { Arret = Voiture->GetActorLocation(); }
				if (!(Voiture.IsValid() && Voiture->EstSaisie()) && Depuis() < 35.0) { return false; }
				Voir(FVector::Dist2D(Arret, Voiture->GetActorLocation()) < 400.0, FString::Printf(TEXT("la police s'est arrêtée contre lui sans le projeter (%.1f m)"), FVector::Dist2D(Arret, Voiture->GetActorLocation()) / 100.0));
				Voir(Voiture.IsValid() && Voiture->EstSaisie(), FString::Printf(TEXT("arrêté, sa voiture est saisie en %.1f s (barre vue jusqu'à %.0f %%)"), Depuis(), Barre * 100.f));
				Voir(PC->GetPawn() == Corps.Get() && !Corps->IsHidden(), TEXT("il est dehors, à pied"));
				Voir(!UHotPointConduitePack::De(Corps.Get())->PeutMonter(Voiture.Get(), 100.f), TEXT("sa voiture lui est fermée"));
				Voir(Corps->FindComponentByClass<UHotPointArrestation>()->EstProtege(), TEXT("il a un instant pour courir"));
				Passer();
				return false;
			case 5:
			{
				AHotPointPolicierIA* A = Agent();
				if (A && A->GetVoiture() && Depuis() < 12.0) { return false; }
				Voir(A && !A->GetVoiture() && Cast<ACharacter>(A->GetPawn()) && !A->GetPawn()->IsHidden(), FString::Printf(TEXT("le policier descend derrière lui (%.1f s)"), Depuis()));
				Voir(Police()->NbQuiVoient(Corps.Get()) == 1 || Depuis() > 3.0, TEXT("toujours « vu » : c'est la même personne"));
				if (!A || !A->GetVoitureLaissee()) { Test->AddError(TEXT("plus de voiture à reprendre")); return true; }
				Passer();
				return false;
			}
			case 6: // une autre voiture, juste à côté ; il repart
			{
				if (Depuis() < 1.0) { return false; }
				Voir(Agent() && Agent()->GetVoitureLaissee() && Agent()->GetVoitureLaissee()->GetSon()->GetSirene() == EHotPointSirene::Eteinte, TEXT("voiture vide : sirène éteinte"));
				FVector L = Voiture->GetActorLocation() + Voiture->GetActorForwardVector() * 1100.0;
				L.Z = 0.0;
				Deuxieme = PoserVoiture(W, L, static_cast<float>(Voiture->GetActorRotation().Yaw), TEXT("CIVILE_SPORT"));
				Corps->SetActorLocation(L + Deuxieme->GetActorRightVector() * -200.0 + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 7:
				if (Depuis() < 0.5) { return false; }
				if (!UHotPointConduitePack::De(Corps.Get())->GetVoiture())
				{
					FString Raison;
					Voir(UHotPointConduitePack::De(Corps.Get())->Monter(Deuxieme.Get(), &Raison), TEXT("il prend une autre voiture ") + Raison);
					Fuyard = FFuyard();
				}
				Fuyard.Rouler(Deuxieme.Get(), R, 70.f, T);
				if (!(Agent() && Agent()->GetVoiture()) && Depuis() < 25.0) { return false; }
				Voir(Agent() && Agent()->GetVoiture(), FString::Printf(TEXT("le policier reprend sa voiture (%.1f s)"), Depuis()));
				Passer();
				return false;
			case 8:
			{
				Fuyard.Rouler(Deuxieme.Get(), R, 60.f, T);
				if (Depuis() < 4.0) { return false; }
				// retiré au volant : ni corps fantôme, ni voiture détruite sous les yeux
				AHotPointPolicierIA* A = Agent();
				TWeakObjectPtr<AHotPointVoiture> VP = A ? A->GetVoiture() : nullptr;
				Police()->DefinirPlacesPourTest(0);
				if (A) { Police()->RetirerPolicier(A); }
				int32 Fantomes = 0;
				for (TActorIterator<AHotPointPersonnage> It(W); It; ++It) { Fantomes += IsValid(*It) && !It->IsActorBeingDestroyed() ? 1 : 0; }
				Voir(Fantomes == 0, FString::Printf(TEXT("policier retiré au volant : aucun corps oublié (%d)"), Fantomes));
				Voir(!VP.IsValid() || !VP->GetController(), TEXT("sa voiture est vide"));
				Voir(Police()->NbQuiVoient(Corps.Get()) == 0, TEXT("plus « vu »"));
				return true;
			}
			default:
				return true;
			}
		}
		TWeakObjectPtr<APawn> Corps;
		TWeakObjectPtr<AHotPointVoiture> Voiture, Deuxieme;
		FVector Arret = FVector::ZeroVector;
		FFuyard Fuyard;
		double Proche = 1e9, TempsPres = 0.0, Avant = 0.0, Journal = 0.0, Arretee = 0.0;
		float KmhMax = 0.f, MurMax = 0.f, Barre = 0.f;
		int32 Murs = 0;
	};

	// ======================================================================================================== Obstacles

	class FObstacles : public FSolo
	{
	public:
		FObstacles(FAutomationTestBase* InTest) : FSolo(InTest, 150.0) {}
	private:
		virtual bool Avancer() override
		{
			UWorld* W = Monde.Get();
			UHotPointCirculationSousSysteme* C = UHotPointCirculationSousSysteme::Get(W);
			switch (Etape)
			{
			case 0:
			{
				Voir(C->Forcer(Plan()), TEXT("les voies de la ville d'essai"));
				C->DefinirDensite(0, 0);
				Police()->DefinirPlacesPourTest(0);
				PC->GetPawn()->SetActorLocation(FVector(-90000.0, -90000.0, 120.0), false, nullptr, ETeleportType::TeleportPhysics);
				// sur chaque voie : une voiture garée au bord tous les 40 m ; et un barrage qui bouche la voie de gauche une fois sur trois
				FRandomStream H(8);
				const FHotPointCirculationReseau& R = C->GetReseau();
				int32 Garees = 0, Barrages = 0;
				for (int32 I = 0; I < R.NbVoies(); ++I)
				{
					const FHotPointCircVoie& V = R.Voie(I);
					if (V.bRaccord) { continue; }
					FVector L, D;
					if (V.Rang == 0)
					{
						for (float S = 2000.f; S < V.Longueur - 2000.f; S += 4000.f)
						{
							R.Position(I, S, 80.f, L, D);
							Bloc(W, L + FVector(0.0, 0.0, 75.0), FVector(4.4, 1.8, 1.5), static_cast<float>(D.Rotation().Yaw));
							++Garees;
						}
					}
					else if (H.FRand() < 0.34f)
					{
						R.Position(I, V.Longueur * 0.5f, 0.f, L, D);
						Bloc(W, L + FVector(0.0, 0.0, 75.0), FVector(1.0, 2.4, 1.5), static_cast<float>(D.Rotation().Yaw));
						++Barrages;
					}
				}
				// des agents à pied au milieu de la voie de gauche, un pâté sur trois
				for (int32 I = 0; I < R.NbVoies(); ++I)
				{
					const FHotPointCircVoie& V = R.Voie(I);
					if (V.bRaccord || V.Rang == 0 || H.FRand() > 0.3f) { continue; }
					FVector L, D;
					R.Position(I, V.Longueur * 0.25f, 0.f, L, D);
					if (AHotPointPolicierIA* A = Police()->PoserPolicier(L, 0.f)) { Pietons.Add(A->GetPawn(), A->GetPawn()->GetActorLocation()); }
				}
				Dire(FString::Printf(TEXT("%d voitures garées, %d barrages, %d agents à pied dans la rue"), Garees, Barrages, Pietons.Num()));
				Passer();
				return false;
			}
			case 1:
			{
				if (Depuis() < 1.0) { return false; }
				const FHotPointCirculationReseau& R = C->GetReseau();
				FRandomStream H(3);
				for (int32 I = 0; I < 3; ++I)
				{
					FVector L, D;
					FCollisionQueryParams Q;
					do { HotPointRoutesPolice::PointAuHasard(R, FVector::ZeroVector, 2000.f, 28000.f, H, L, D); }
					while (W->OverlapBlockingTestByChannel(L + FVector(0.0, 0.0, 95.0), D.Rotation().Quaternion(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(600.f, 120.f, 60.f)), Q));
					AHotPointPolicierIA* A = Police()->PoserPolicier(L + FVector(-D.Y, D.X, 0.0) * -170.0, 0.f);
					AHotPointVoiture* V = UHotPointPoliceVoitures::Get(W)->Equiper(A, L, static_cast<float>(D.Rotation().Yaw), 2 + I, 0);
					Voir(V != nullptr, TEXT("une patrouille en voiture"));
					if (!V) { return true; }
					// la première fouille la zone, les deux autres traversent la ville sirène allumée
					A->DefinirZone(I == 0 ? FVector::ZeroVector : FVector(I == 1 ? 28000.0 : -28000.0, 28000.0, 0.0), I == 0 ? 30000.f : 3000.f);
					V->OnChoc.AddLambda([this](AHotPointVoiture* Moi, AActor* Autre, float Kmh, FVector, FVector N)
					{
						if (FMath::Abs(N.Z) < 0.7 && Kmh >= 5.f) { ++Chocs; Pire = FMath::Max(Pire, Kmh); const AHotPointPolicierIA* A = Cast<AHotPointPolicierIA>(Moi->GetController()); float K = 0.f;
						Dire(FString::Printf(TEXT("choc de %s contre %s à %.0f km/h en (%.0f ; %.0f), cap %.0f : %s, pilote %s, demi-tour %d (place %.1f m), décalage %.1f, libre %.0f m"), *Moi->GetName(), *GetNameSafe(Autre), Kmh, Moi->GetActorLocation().X / 100.0, Moi->GetActorLocation().Y / 100.0,
							Moi->GetActorRotation().Yaw, A ? FHotPointVolantPolice::Nom(A->GetVolant().Conduite) : TEXT("?"), A ? FHotPointPiloteIA::NomEtat(A->GetVolant().Pilote.GetEtat()) : TEXT("?"), A && A->GetVolant().Pilote.EnDemiTour(K) ? 1 : 0, A ? A->GetVolant().DemiTourLibreM : 0.f, A ? A->GetVolant().DecalageM : 0.f, A ? A->GetVolant().LibreM : 0.f)); }
					});
					Agents.Add(A);
					Lieux.Add(L);
					Metres.Add(0.0);
				}
				Passer();
				return false;
			}
			case 2:
				for (int32 I = 0; I < Agents.Num(); ++I)
				{
					const AHotPointPolicierIA* A = Agents[I].Get();
					const AHotPointVoiture* V = A ? A->GetVoiture() : nullptr;
					if (!V) { continue; }
					Metres[I] += FVector::Dist2D(V->GetActorLocation(), Lieux[I]) / 100.0;
					Lieux[I] = V->GetActorLocation();
					KmhMax[I] = FMath::Max(KmhMax[I], V->GetVitesseSolKmh());
				}
				if (Depuis() < 75.0) { return false; }
				for (int32 I = 0; I < Agents.Num(); ++I)
				{
					const AHotPointPolicierIA* A = Agents[I].Get();
					Voir(A && A->GetVoiture(), FString::Printf(TEXT("voiture %d : toujours en route"), I));
					Voir(Metres[I] > (I == 0 ? 400.0 : 250.0), FString::Printf(TEXT("voiture %d : %.0f m en 75 s, pointe %.0f km/h, %d marches arrière (%s)"), I, Metres[I], KmhMax[I],
						A ? A->GetVolant().Pilote.GetReculs() : -1, A ? FHotPointVolantPolice::Nom(A->GetVolant().Conduite) : TEXT("?")));
				}
				Voir(KmhMax[0] < Agents[0]->GetLigne().voiture_patrouille_kmh + 8.f, TEXT("la patrouille roule doucement"));
				{
					int32 Debout = 0;
					for (const auto& P : Pietons) { Debout += P.Key.IsValid() && FVector::Dist2D(P.Key->GetActorLocation(), P.Value) < 100.0 ? 1 : 0; }
					Voir(Debout == Pietons.Num(), FString::Printf(TEXT("aucun agent à pied renversé (%d sur %d à leur place)"), Debout, Pietons.Num()));
				}
				Cout = FHotPointVolantPolice::CoutS / FMath::Max<int64>(FHotPointVolantPolice::CoutNb, 1) * 1000.0;
				Voir(Cout < 0.25, FString::Printf(TEXT("%.3f ms par image et par voiture pour le serveur"), Cout));
				Voir(Chocs <= 3 && Pire < 40.f, FString::Printf(TEXT("%d chocs, le pire à %.0f km/h"), Chocs, Pire));
				return true;
			default:
				return true;
			}
		}
		TArray<TWeakObjectPtr<AHotPointPolicierIA>> Agents;
		TMap<TWeakObjectPtr<APawn>, FVector> Pietons;
		TArray<FVector> Lieux;
		TArray<double> Metres;
		float KmhMax[3] = { 0.f, 0.f, 0.f };
		double Cout = 0.0;
		int32 Chocs = 0;
		float Pire = 0.f;
	};

	// ======================================================================================================== Parc (27/12)

	/** Un voleur au milieu d'un parc, à pied puis au volant : la police quitte la rue et le suit, au lieu de tourner autour */
	class FParc : public FSolo
	{
	public:
		FParc(FAutomationTestBase* InTest) : FSolo(InTest, 230.0) {}
		virtual ~FParc() { Variable(TEXT("HotPoint.Police.Combat"), 1); }
	private:
		static FVector Milieu() { return FVector(1.5 * VillePasM - 0.5 * VillePasM * (VilleN - 1), 1.5 * VillePasM - 0.5 * VillePasM * (VilleN - 1), 0.0) * 100.0; }
		AHotPointPolicierIA* Agent() const { const TArray<AHotPointPolicierIA*> L = Police()->GetPoliciers(); return L.Num() ? L[0] : nullptr; }
		double Ecart() const
		{
			const AHotPointPolicierIA* A = Agent();
			return A && A->GetPawn() ? FVector::Dist2D(A->GetPawn()->GetActorLocation(), PC->GetPawn()->GetActorLocation()) / 100.0 : 1.0e6;
		}
		void Noter()
		{
			if (T < Journal) { return; }
			Journal = T + 2.0;
			const AHotPointPolicierIA* A = Agent();
			const AHotPointVoiture* V = A ? A->GetVoiture() : nullptr;
			Dire(FString::Printf(TEXT("parc %.0f s : %s, pilote %s, %.0f km/h en (%.0f ; %.0f), à %.0f m du voleur, voit %d, hors route %d, %d chemins, %d ratés, %d cases, voleur %.0f km/h, voiture de police cassée %d"), T - Debut,
				!A ? TEXT("personne") : V ? FHotPointVolantPolice::Nom(A->GetVolant().Conduite) : AHotPointPolicierIA::NomEtat(A->GetEtat()), V ? FHotPointPiloteIA::NomEtat(A->GetVolant().Pilote.GetEtat()) : TEXT("à pied"),
				V ? V->GetVitesseSolKmh() : 0.f, A && A->GetPawn() ? A->GetPawn()->GetActorLocation().X / 100.0 : 0.0, A && A->GetPawn() ? A->GetPawn()->GetActorLocation().Y / 100.0 : 0.0, Ecart(),
				A && A->VoitSaCible() ? 1 : 0, A && A->GetVolant().bHorsRoute ? 1 : 0, A ? A->GetVolant().Pilote.GetPlans() : 0, A ? A->GetVolant().Pilote.GetPlansRates() : 0,
				UHotPointPoliceVoitures::Get(Monde.Get())->GetTerrain().NbCases(), Voiture.IsValid() ? Voiture->GetVitesseSolKmh() : 0.f,
				A && (V ? V : A->GetVoitureLaissee()) ? ((V ? V : A->GetVoitureLaissee())->EstMoteurCasse() ? 1 : 0) : -1));
		}
		virtual bool Avancer() override
		{
			UWorld* W = Monde.Get();
			AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(PC->PlayerState);
			Noter();
			switch (Etape)
			{
			case 0:
				Voir(UHotPointCirculationSousSysteme::Get(W)->Forcer(Plan()), TEXT("les voies de la ville d'essai"));
				UHotPointCirculationSousSysteme::Get(W)->DefinirDensite(0, 0);
				Police()->DefinirPlacesPourTest(1);
				Variable(TEXT("HotPoint.Police.Combat"), 2);
				UHotPointPoliceVoitures::Get(W)->DefinirGraine(3);
				Corps = PC->GetPawn();
				Corps->SetActorLocation(Milieu() + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
				Etat->ServeurDefinirChaleur(40.f);
				Etat->ServeurDefinirRecherche(true);
				UHotPointEvenements::Get(W)->DiffuserZoneRecherche(Corps.Get(), Milieu(), 3000.f);
				Passer();
				return false;
			case 1:
				if (!Agent() || !Agent()->GetVoiture()) { return Depuis() > 20.0 ? (Test->AddError(TEXT("aucune voiture de police")), true) : false; }
				Passer();
				return false;
			case 2: // à pied au milieu du parc : elle entre dans l'herbe et arrive jusqu'à lui
				Pres = FMath::Min(Pres, Ecart());
				bHerbe |= Agent() && Agent()->GetVoiture() && Agent()->GetVolant().bHorsRoute;
				if (Pres > 22.0 && Depuis() < 70.0) { return false; }
				Voir(Pres <= 22.0, FString::Printf(TEXT("un voleur à pied au milieu du parc est rejoint en %.0f s (au plus près %.0f m)"), Depuis(), Pres));
				Voir(bHerbe, TEXT("la voiture a quitté la rue"));
				Passer();
				return false;
			case 3: // il monte dans une voiture, dans l'herbe, et repart en rond
			{
				if (Depuis() < 1.0) { return false; }
				const FVector Ou = Corps->GetActorLocation() + FVector(600.0, 0.0, -100.0);
				Voiture = PoserVoiture(W, FVector(Ou.X, Ou.Y, 0.0), 0.f, TEXT("CIVILE_SPORT"));
				Corps->SetActorLocation(FVector(Ou.X, Ou.Y - 230.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 4:
			{
				if (Depuis() < 0.6) { return false; }
				FString Raison;
				Voir(UHotPointConduitePack::De(Corps.Get())->Monter(Voiture.Get(), &Raison), TEXT("le voleur est au volant ") + Raison);
				Avant = T;
				Passer();
				return false;
			}
			case 5:
			{
				if (!Voiture.IsValid()) { Test->AddError(TEXT("sa voiture a disparu")); return true; }
				FHotPointEntreesVoiture E;
				const float Kmh = Voiture->GetVitesseSolKmh();
				E.Gaz = Kmh < 38.f ? 0.7f : 0.f;
				E.Volant = 0.16f;
				Voiture->DefinirEntrees(E);
				if (Depuis() > 12.0)
				{
					Total += T - Avant;
					TempsPres += Ecart() < 40.0 ? T - Avant : 0.0;
					Loin = FMath::Max(Loin, Ecart());
				}
				Avant = T;
				if (Voiture->EstSaisie()) { Dire(TEXT("saisi avant la fin")); return true; }
				if (Depuis() < 45.0) { return false; }
				Voir(TempsPres > 0.7 * Total, FString::Printf(TEXT("un voleur qui tourne dans l'herbe à 38 km/h est tenu à moins de 40 m %.0f %% du temps (au plus loin %.0f m)"), 100.0 * TempsPres / FMath::Max(Total, 0.1), Loin));
				return true;
			}
			default:
				return true;
			}
		}
		TWeakObjectPtr<APawn> Corps;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		double Journal = 0.0, Pres = 1.0e6, Avant = 0.0, TempsPres = 0.0, Total = 0.0, Loin = 0.0;
		bool bHerbe = false;
	};

	// ======================================================================================================== Serveur dédié

	class FReseau : public IAutomationLatentCommand
	{
	public:
		FReseau(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode) : Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}
		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}
	private:
		static FVector Ici(double X, double Y) { return FVector(18000.0 + X, 8000.0 + Y, 20000.0); }
		static void Dalle(UWorld* W)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(FVector(6000.f, 3000.f, 50.f));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(FVector(20000.f, 8000.f, 19950.f));
			A->SetRootComponent(B);
			B->RegisterComponent();
		}
		static APawn* Chez(UWorld* W, const APlayerState* Lui)
		{
			for (APlayerState* PS : ToRawPtrTArrayUnsafe(W->GetGameState()->PlayerArray)) { if (PS && Lui && PS->GetPlayerId() == Lui->GetPlayerId()) { return PS->GetPawn(); } }
			return nullptr;
		}
		/** La copie de cette voiture sur cette machine : la plus proche du même endroit */
		static AHotPointVoiture* Copie(UWorld* W, const AHotPointVoiture* V)
		{
			AHotPointVoiture* M = nullptr;
			for (TActorIterator<AHotPointVoiture> It(W); V && It; ++It)
			{
				if (It->TypeVoiture == V->TypeVoiture && (!M || FVector::DistSquared(It->GetActorLocation(), V->GetActorLocation()) < FVector::DistSquared(M->GetActorLocation(), V->GetActorLocation()))) { M = *It; }
			}
			return M;
		}
		void Voir(bool b, const FString& Quoi) { if (b) { Dire(TEXT("réseau, vu : ") + Quoi); } else { Test->AddError(Quoi); } }
		void Passer() { ++Etape; DebutEtape = FPlatformTime::Seconds(); }
		bool Trouver()
		{
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { S = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!S.IsValid() || Clients.Num() < 2) { return false; }
			WA = Clients[0];
			WB = Clients[1];
			const auto Pion = [](UWorld* W) { const APlayerController* PC = W->GetFirstPlayerController(); return PC ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr; };
			if (!Pion(WA.Get()) || !Pion(WB.Get()) || !Pion(WA.Get())->GetPlayerState() || !Pion(WB.Get())->GetPlayerState()) { return false; }
			AC = Pion(WA.Get());
			BC = Pion(WB.Get());
			AS = Chez(S.Get(), AC->GetPlayerState());
			BS = Chez(S.Get(), BC->GetPlayerState());
			return AS.IsValid() && BS.IsValid() && UHotPointSalon::De(AS.Get()) && UHotPointSalon::De(BS.Get());
		}
		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 120.0) { Test->AddError(FString::Printf(TEXT("réseau, étape %d : trop long"), Etape)); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			switch (Etape)
			{
			case 0:
			{
				if (!Trouver()) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(S.Get());
				P->ServeurAllerA(300.f);
				for (const TPair<APawn*, EHotPointEquipe>& J : TArray<TPair<APawn*, EHotPointEquipe>>{ { AS.Get(), EHotPointEquipe::Bandit }, { BS.Get(), EHotPointEquipe::Police } })
				{
					AHotPointEtatJoueur::De(J.Key)->ServeurDefinirEquipe(J.Value);
					P->ServeurDefinirCamp(J.Key->GetPlayerState(), J.Value);
				}
				for (UWorld* W : { S.Get(), WA.Get(), WB.Get() }) { Dalle(W); }
				UHotPointPolice::Get(S.Get())->DefinirPlacesPourTest(0);
				Voleur = PoserVoiture(S.Get(), Ici(0.0, 0.0), 0.f, TEXT("CIVILE_SPORT"));
				Patrouille = PoserVoiture(S.Get(), Ici(-100.0, 600.0), 0.f, TEXT("POLICE"));
				AS->SetActorLocation(Ici(0.0, -230.0) + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				BS->SetActorLocation(Ici(3000.0, 0.0) + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 1:
			{
				if (Depuis < 3.0) { return false; }
				FString R;
				Voir(UHotPointConduitePack::De(AS.Get())->Monter(Voleur.Get(), &R), TEXT("le voleur monte ") + R);
				AHotPointEtatJoueur::De(AS.Get())->ServeurDefinirRecherche(true);
				// un policier IA au volant de la patrouille, 4,2 m de flanc à flanc
				Agent = UHotPointPolice::Get(S.Get())->PoserPolicier(Ici(-100.0, 780.0), 0.f);
				Voir(Agent.IsValid() && Agent->MonterEnVoiture(Patrouille.Get()), TEXT("un policier IA au volant"));
				Passer();
				return false;
			}
			case 2:
			{
				const AHotPointVoiture* Chez1 = Copie(WA.Get(), Voleur.Get());
				if (Chez1 && !Chez1->EstSaisie()) { Barre = FMath::Max(Barre, Chez1->GetSaisie01()); }
				if (Barre > 0.3f && !bRegarde)
				{
					bRegarde = true;
					const AHotPointVoiture* PoliceB = Copie(WB.Get(), Patrouille.Get());
					Voir(PoliceB && PoliceB->GetTableau().bMoteur && PoliceB->GetPlayerState(), TEXT("chez l'autre joueur, la voiture de police est en marche et occupée"));
					Voir(!UHotPointConduitePack::De(BC.Get())->PeutMonter(PoliceB, 1.0e6f), TEXT("personne ne se voit proposer d'y monter"));
				}
				if (!Voleur->EstSaisie() && Depuis < 14.0) { return false; }
				Voir(Voleur->EstSaisie(), FString::Printf(TEXT("saisie après %.1f s"), Depuis));
				Voir(Barre > 0.8f, FString::Printf(TEXT("chez lui, la barre est montée jusqu'à %.0f %%"), Barre * 100.f));
				Passer();
				return false;
			}
			case 3:
				if (Depuis < 1.0) { return false; }
				Voir(WA->GetFirstPlayerController()->GetPawn() == AC.Get() && !AC->IsHidden(), TEXT("chez lui, il est dehors à pied"));
				Voir(Copie(WA.Get(), Voleur.Get()) && Copie(WA.Get(), Voleur.Get())->EstSaisie(), TEXT("chez lui, sa voiture est marquée saisie"));
				// un tricheur saute les contrôles de sa machine et demande directement au serveur
				UHotPointConduitePack::De(AC.Get())->ServeurMonter(Copie(WA.Get(), Voleur.Get()));
				Passer();
				return false;
			case 4:
				if (Depuis < 1.5) { return false; }
				Voir(!UHotPointConduitePack::De(AS.Get())->GetVoiture() && !Voleur->GetController(), TEXT("le serveur refuse au tricheur de remonter"));
				// un ancien personnage ou une IA ne peut pas prendre le volant d'un joueur
				Voir(UHotPointConduitePack::De(BS.Get())->GetVoiture() == nullptr && Agent.IsValid(), TEXT("le policier IA est toujours là"));
				if (Agent.IsValid() && Agent->GetVoiture()) { Agent->DescendreDeVoiture(true); }
				Passer();
				return false;
			case 5:
			{
				if (Depuis < 1.5) { return false; }
				const AHotPointVoiture* PoliceB = Copie(WB.Get(), Patrouille.Get());
				Voir(PoliceB && !PoliceB->GetPlayerState() && PoliceB->GetSon()->GetSirene() == EHotPointSirene::Eteinte, TEXT("descendu : chez l'autre joueur, la voiture est libre et sa sirène éteinte"));
				int32 Vus = 0;
				for (TActorIterator<AHotPointPersonnage> It(WB.Get()); It; ++It) { Vus += !It->IsHidden() ? 1 : 0; }
				Voir(Vus >= 1, TEXT("et le policier est visible à pied"));
				return true;
			}
			default:
				return true;
			}
		}
		FAutomationTestBase* Test;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds(), DebutEtape = FPlatformTime::Seconds();
		TWeakObjectPtr<UWorld> S, WA, WB;
		TWeakObjectPtr<APawn> AS, AC, BS, BC;
		TWeakObjectPtr<AHotPointVoiture> Voleur, Patrouille;
		TWeakObjectPtr<AHotPointPolicierIA> Agent;
		float Barre = 0.f;
		bool bRegarde = false;
	};
}

// ============================================================================================================ les essais

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815Routes, "HotPoint.T0815.Routes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815Routes::RunTest(const FString&)
{
	using namespace HotPointT0815;
	FHotPointCircDonnees Donnees;
	FString Erreur;
	FHotPointCirculationReseau R;
	// -T0815Data=<dossier Data d'une autre ville> : ses rues et sa table des routes
	FString Dossier = HotPointTM4Outils::DossierData();
	FParse::Value(FCommandLine::Get(), TEXT("T0815Data="), Dossier);
	if (!TestTrue(TEXT("données"), Donnees.Charger(Dossier, Erreur))) { return false; }
	const bool bLu = R.ConstruireDepuisDossier(Dossier, Donnees, Erreur);
	if (!TestTrue(TEXT("la ville : ") + Erreur, bLu)) { return false; }

	int32 Hors = 0;
	for (const FHotPointCircVoie& V : R.Voies) { Hors += V.HorsChaussee > 100.f ? 1 : 0; }
	FRandomStream H(815);
	int32 Rates = 0, Sauts = 0, Coins = 0, Bords = 0, ParHors = 0, DemiTours = 0, ADroite = 0, Longs = 0;
	double Pire = 0.0, Total = 0.0;
	constexpr int32 Nb = 400;
	// 24 essais par tirage dans un rond de 900 m dont une bonne part est en mer : on retire (le chemin est jugé, pas la chance)
	auto Tirer = [&](FVector& P, FVector& D)
	{
		for (int32 K = 0; K < 5; ++K)
		{
			if (HotPointRoutesPolice::PointAuHasard(R, FVector::ZeroVector, 0.f, 90000.f, H, P, D)) { return true; }
		}
		return false;
	};
	for (int32 I = 0; I < Nb; ++I)
	{
		FVector A, DA, B, DB;
		if (!Tirer(A, DA) || !Tirer(B, DB)) { ++Rates; continue; }
		const FVector Nez = I % 4 == 0 ? -DA : DA; // une fois sur quatre, elle est tournée à l'envers
		FHotPointCheminRoute C;
		const double T0 = FPlatformTime::Seconds();
		const bool bOk = HotPointRoutesPolice::Chemin(R, A, Nez, B, C);
		const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		Pire = FMath::Max(Pire, Ms);
		Total += Ms;
		if (!bOk || C.Points.Num() < 2 || FVector::Dist2D(C.Points.Last(), B) > 1500.0) { ++Rates; Dire(FString::Printf(TEXT("raté : chemin %d de (%.0f ; %.0f) à (%.0f ; %.0f), trouvé %d, %d points"), I, A.X / 100, A.Y / 100, B.X / 100, B.Y / 100, bOk, C.Points.Num())); continue; }
		DemiTours += C.bDemiTour ? 1 : 0;
		Longs += C.LongueurCm > FVector::Dist2D(A, B) * 4.0 + 60000.0 ? 1 : 0;
		for (const int32 V : C.Voies)
		{
			ParHors += R.Voie(V).HorsChaussee > 100.f ? 1 : 0;
			ADroite += R.Voie(V).bRaccord && R.Voie(V).Virage == 1 ? 1 : 0;
		}
		for (int32 K = 1; K < C.Points.Num(); ++K)
		{
			Sauts += FVector::Dist2D(C.Points[K - 1], C.Points[K]) > 700.0 ? 1 : 0;
			if (K + 1 < C.Points.Num())
			{
				const FVector U = (C.Points[K] - C.Points[K - 1]).GetSafeNormal2D(), W = (C.Points[K + 1] - C.Points[K]).GetSafeNormal2D();
				if (FVector::DotProduct(U, W) < 0.0) // un retour en arrière
				{
					if (++Coins <= 8)
					{
						int32 VC = INDEX_NONE; float SC = 0.f, DC = 0.f;
						R.Projeter(C.Points[K], 350.f, VC, SC, DC);
						Dire(FString::Printf(TEXT("retour en arrière : chemin %d, point %d sur %d, (%.1f ; %.1f) (%.1f ; %.1f) (%.1f ; %.1f), voie %d raccord %d de %.1f m"), I, K, C.Points.Num(), C.Points[K-1].X / 100, C.Points[K-1].Y / 100,
							C.Points[K].X / 100, C.Points[K].Y / 100, C.Points[K+1].X / 100, C.Points[K+1].Y / 100, VC, VC >= 0 && R.Voie(VC).bRaccord ? 1 : 0, VC >= 0 ? R.Voie(VC).Longueur / 100.f : 0.f));
						if (Coins == 1)
						{
							for (int32 IV = 0; IV < R.NbVoies(); ++IV)
							{
								const FHotPointCircVoie& V = R.Voie(IV);
								if (FVector::Dist2D(V.Points[0], C.Points[K]) > 3000. && FVector::Dist2D(V.Points.Last(), C.Points[K]) > 3000.) { continue; }
								FString Suite;
								for (const int32 X : V.Suivantes) { Suite += FString::Printf(TEXT("%d "), X); }
								Dire(FString::Printf(TEXT("  VOIE %d raccord %d virage %d (%.1f ; %.1f) -> (%.1f ; %.1f) %.1f m suivantes %s"), IV, V.bRaccord, V.Virage, V.Points[0].X / 100, V.Points[0].Y / 100, V.Points.Last().X / 100, V.Points.Last().Y / 100, V.Longueur / 100, *Suite));
							}
						}
						Dire(FString::Printf(TEXT("  chemin : %s"), *FString::JoinBy(C.Voies, TEXT(" "), [](int32 X) { return FString::FromInt(X); })));
						for (int32 J = FMath::Max(0, K - 5); J < FMath::Min(C.Points.Num(), K + 6); ++J)
						{
							R.Projeter(C.Points[J], 350.f, VC, SC, DC);
							Dire(FString::Printf(TEXT("  suite %d (%.1f ; %.1f) voie %d raccord %d s %.1f sur %.1f"), J, C.Points[J].X / 100, C.Points[J].Y / 100, VC, VC >= 0 && R.Voie(VC).bRaccord, SC / 100, VC >= 0 ? R.Voie(VC).Longueur / 100 : 0.f));
						}
					}
				}
			}
			int32 Voie = INDEX_NONE;
			float S = 0.f, D = 0.f;
			Bords += R.Projeter(C.Points[K], 350.f, Voie, S, D) ? 0 : 1;
		}
	}
	Dire(FString::Printf(TEXT("Routes : %d voies dont %d raccords hors de la chaussée ; %d chemins : %d ratés, %d sauts, %d retours en arrière, %d points hors des voies, %d passages par un raccord hors chaussée, %d virages à droite, %d demi-tours, %d trop longs ; %.2f ms en moyenne, %.2f au pire"),
		R.NbVoies(), Hors, Nb, Rates, Sauts, Coins, Bords, ParHors, ADroite, DemiTours, Longs, Total / Nb, Pire));
	TestEqual(TEXT("tous les chemins trouvés"), Rates, 0);
	TestEqual(TEXT("chemins continus"), Sauts, 0);
	TestEqual(TEXT("aucun retour en arrière"), Coins, 0);
	TestEqual(TEXT("toujours sur une voie"), Bords, 0);
	TestTrue(TEXT("les virages à droite sont pris"), ADroite > 50);
	TestTrue(TEXT("les demi-tours aussi"), DemiTours > 20);
	TestTrue(TEXT("raccords hors chaussée évités (1 % des chemins au plus)"), ParHors <= Nb / 100);
	TestTrue(TEXT("moins de 3 ms en moyenne"), Total / Nb < 3.0);

	// au milieu d'un pâté ou au dernier étage : toujours ramené à la rue la plus proche
	FVector P;
	float D = 0.f;
	TestTrue(TEXT("la rue la plus proche d'un toit"), HotPointRoutesPolice::PlusProche(R, R.Voies[0].Points[0] + FVector(0.0, 0.0, 1100.0), P, D) && D < 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815Regle, "HotPoint.T0815.Regle", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815Regle::RunTest(const FString&)
{
	TestFalse(TEXT("Le conducteur disparaît derrière un mur et change de voiture"), FHotPointVolantPolice::ReconnaitChangement(false, 80.));
	TestTrue(TEXT("Le conducteur descend sous les yeux de l'agent"), FHotPointVolantPolice::ReconnaitChangement(true, 180.));
	TestFalse(TEXT("Pas de transfert immédiat à l'autre bout du quartier"), FHotPointVolantPolice::ReconnaitChangement(true, 3100.));
	TestTrue(TEXT("La piste est encore récente"), FHotPointVolantPolice::GardePiste(5.9, 6.));
	TestFalse(TEXT("La piste expire au terme prévu"), FHotPointVolantPolice::GardePiste(6., 6.));

	const auto Jouer = [](FHotPointCompteSaisie& C, float S, bool bVoleur, bool bPolice, float Kmh, double X = 0.0)
	{
		bool bPrise = false;
		for (float T = 0.f; T < S - 0.05f; T += 0.1f) { bPrise |= UHotPointSaisie::Compter(C, { bVoleur, bPolice, Kmh, FVector(X, 0.0, 0.0) }, 0.1f); }
		return bPrise;
	};
	{
		FHotPointCompteSaisie C;
		TestFalse(TEXT("4,8 s : pas encore"), Jouer(C, 4.8f, true, true, 0.f));
		TestTrue(TEXT("5 s : saisie"), Jouer(C, 0.4f, true, true, 0.f));
	}
	{
		FHotPointCompteSaisie C;
		Jouer(C, 4.f, true, true, 0.f);
		Jouer(C, 0.5f, true, true, 12.f, 60.0);
		TestTrue(TEXT("un coup de gaz sur place ne remet pas à zéro"), C.TenueS > 3.f && C.TenueS < 4.f);
		TestTrue(TEXT("et la saisie arrive quand même"), Jouer(C, 1.8f, true, true, 0.f, 60.0));
	}
	{
		FHotPointCompteSaisie C;
		Jouer(C, 4.f, true, true, 0.f);
		Jouer(C, 0.2f, true, true, 20.f, 450.0);
		TestTrue(TEXT("sorti de plus de 4 m : dégagé"), C.TenueS <= 0.f);
	}
	{
		FHotPointCompteSaisie C;
		bool bPrise = false;
		for (int32 I = 0; I < 51; ++I) { bPrise |= UHotPointSaisie::Compter(C, { true, true, 3.f, FVector(I * 8.3, 0.0, 0.0) }, 0.1f); }
		TestTrue(TEXT("pousser la police à 3 km/h ne dégage pas : saisie en 5 s"), bPrise);
	}
	{
		FHotPointCompteSaisie C;
		Jouer(C, 4.f, true, true, 0.f);
		Jouer(C, 0.4f, true, false, 0.f);
		TestTrue(TEXT("une vue coupée un instant ne compte pas"), C.TenueS > 3.5f);
		Jouer(C, 0.6f, true, false, 0.f);
		TestTrue(TEXT("la police partie : libre"), C.TenueS <= 0.f);
	}
	{
		FHotPointCompteSaisie C;
		Jouer(C, 4.f, true, true, 0.f);
		TestTrue(TEXT("descendre barre à moitié pleine : la voiture est perdue"), Jouer(C, 0.2f, false, true, 0.f));
	}
	{
		FHotPointCompteSaisie C;
		Jouer(C, 2.f, true, true, 0.f);
		TestFalse(TEXT("descendre plus tôt : pas perdue"), Jouer(C, 1.f, false, true, 0.f));
		TestTrue(TEXT("mais le compte attend (il remonte)"), Jouer(C, 3.2f, true, true, 0.f));
	}
	{
		FHotPointCompteSaisie C;
		TestFalse(TEXT("un voleur qui n'est pas recherché n'est jamais saisi"), Jouer(C, 20.f, false, true, 0.f));
		TestFalse(TEXT("à 6 km/h non plus"), Jouer(C, 20.f, true, true, 6.f));
	}
	const FHotPointLigneDegatsVoiture& L = UHotPointDegatsVoiture::Ligne();
	TestEqual(TEXT("5 s, lues dans la table"), L.SaisieS, 5.f);
	TestEqual(TEXT("6 m, lus dans la table"), L.SaisieDistanceM, 6.f);
	FHotPointLignePolice P;
	int32 Conducteur = 0;
	TestEqual(TEXT("palier 1 : aucune voiture"), UHotPointPoliceVoitures::Voulues(P, 1, false, Conducteur), 0);
	TestEqual(TEXT("palier 4 : trois"), UHotPointPoliceVoitures::Voulues(P, 4, false, Conducteur), 3);
	TestEqual(TEXT("conducteur du palier 4"), Conducteur, 4);
	TestEqual(TEXT("débutants au palier 4 : deux"), UHotPointPoliceVoitures::Voulues(P, 4, true, Conducteur), 2);
	TestEqual(TEXT("conducteur plus doux"), Conducteur, 3);
	TestEqual(TEXT("débutants au palier 2 : une quand même"), UHotPointPoliceVoitures::Voulues(P, 2, true, Conducteur), 1);
	return true;
}

static bool HotPointT0815Solo(FAutomationTestBase* Test, IAutomationLatentCommand* Commande, bool bParc = false)
{
	if (!HotPointT0815::CreerVille(Test, bParc)) { delete Commande; return false; }
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT0815::FTemps(true));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Commande));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT0815::FTemps(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815Poursuite, "HotPoint.T0815.Poursuite", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815Poursuite::RunTest(const FString&) { return HotPointT0815Solo(this, new HotPointT0815::FPoursuite(this)); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815Obstacles, "HotPoint.T0815.Obstacles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815Obstacles::RunTest(const FString&) { return HotPointT0815Solo(this, new HotPointT0815::FObstacles(this)); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815Parc, "HotPoint.T0815.Parc", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815Parc::RunTest(const FString&) { return HotPointT0815Solo(this, new HotPointT0815::FParc(this), true); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT0815ServeurDedie, "HotPoint.T0815.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT0815ServeurDedie::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	AWorldSettings* Carte = GEditor->GetEditorWorldContext().World()->GetWorldSettings();
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointModeFPS::StaticClass();
	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client);
	Jeu->SetRunUnderOneProcess(true);
	Jeu->SetPlayNumberOfClients(2);
	Jeu->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& E = Jeu->NetworkEmulationSettings;
	E.bIsNetworkEmulationEnabled = true;
	E.EmulationTarget = NetworkEmulationTarget::Client;
	E.CurrentProfile = TEXT("Custom");
	E.OutPackets.MinLatency = E.OutPackets.MaxLatency = 50;
	E.InPackets.MinLatency = E.InPackets.MaxLatency = 50;
	E.OutPackets.PacketLossPercentage = E.InPackets.PacketLossPercentage = 1;
	Jeu->AddToRoot(); // relâché par FHotPointDemarrerPIE
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Jeu;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT0815::FReseau(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
