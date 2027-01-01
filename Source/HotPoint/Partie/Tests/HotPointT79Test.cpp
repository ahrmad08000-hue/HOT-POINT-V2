// T79 à T81, T83 (fiche TASKS/T79-sortie-a-tout-moment.md) : sortir à tout moment. HotPoint.T79.*
//   Regles      : prix, heures, choix du lieu, appel, refus, montée, fuite, arrêt, navette ; sans voiture, en quelques secondes
//   Fourgon     : une ville d'essai, la vraie conduite : il vient, prend un recherché et un sac, fuit, passe ; compté une fois
//   Arrete      : le même, cassé en pleine fuite : passager et sac dehors, une fois, sonné, puis libre
//   ServeurDedie: serveur dédié + 2 invités, 100 ms, 1 % : montée jugée par le serveur, passager caché, refus d'un tricheur, sortie
//   -T79Graine=N rejoue une ville

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/Tests/HotPointTM4Outils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Partie/Filieres/HotPointSortieJoueur.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointSiege.h"
#include "Police/HotPointPolice.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAuSol.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Vehicles/Poursuite/HotPointVolantRoute.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointT79
{
	static void Dire(const FString& T) { UE_LOG(LogHotPoint, Display, TEXT("T79 essai : %s"), *T); }

	// ======================================================================================================== les règles, sans voiture

	struct FBanc
	{
		HotPointTR1::FMonde W;
		UHotPointPartie* P = nullptr;
		UHotPointCompteurPartie* K = nullptr;
		UHotPointViesPartie* V = nullptr;
		UHotPointFilieres* F = nullptr;
		TMap<FString, FVector> Positions;
		TMap<FString, int32> Groupes;
		TArray<FHotPointForceExtraction> Forces;
		TSet<FString> Tenus;
		TMap<FString, int32> Extraits;
		UHotPointExtractionPartie::FCrochets Avant;

		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			UHotPointFilieres::ForcerActives(true);
			P = W.Partie();
			K = UHotPointCompteurPartie::Get(W.Monde);
			V = UHotPointViesPartie::Get(W.Monde);
			F = UHotPointFilieres::Get(W.Monde);
			Avant = UHotPointExtractionPartie::Crochets();
			auto& C = UHotPointExtractionPartie::Crochets();
			C.Position = [this](const APlayerState* J) -> TOptional<FVector>
			{
				const FVector* Pos = J ? Positions.Find(J->GetPlayerName()) : nullptr;
				return Pos ? TOptional<FVector>(*Pos) : TOptional<FVector>();
			};
			C.Forces = [this]() { return Forces; };
			C.Vue = [](const FVector&, const FVector&) { return true; };
			C.Groupe = [this](const APlayerState* J) { const int32* G = J ? Groupes.Find(J->GetPlayerName()) : nullptr; return G ? *G : 0; };
			C.Extraire = [this](APlayerState* J, bool bBonus) { ++Extraits.FindOrAdd(J->GetPlayerName()); return bBonus ? 1250 : 1000; };
			C.Neutralise = [this](const APlayerState* J) { return J && Tenus.Contains(J->GetPlayerName()); };
			F->RouteSimuleeS = 20.f;
			F->DefinirLieux({ { TEXT("A"), FVector::ZeroVector }, { TEXT("B"), FVector(30000.0, 0.0, 0.0) }, { TEXT("C"), FVector(100000.0, 0.0, 0.0) } }, { { TEXT("LOIN"), FVector(0.0, 90000.0, 0.0) } });
		}
		~FBanc()
		{
			UHotPointExtractionPartie::Crochets() = Avant;
			UHotPointFilieres::ForcerActives(TOptional<bool>());
		}
		APlayerState* Voleur(const TCHAR* Nom, int32 Groupe, const FVector& Ou)
		{
			Groupes.Add(Nom, Groupe);
			Positions.Add(Nom, Ou);
			return W.Joueur(EHotPointEquipe::Bandit, Nom);
		}
		void Passer(float S)
		{
			for (float T = 0.f; T < S - 1e-4f; T += 0.25f)
			{
				P->ServeurAvancer(0.25f);
				F->Avancer(0.25f);
			}
		}
		EHotPointPhaseFiliere Phase(int32 Groupe) const { const FHotPointVehiculePasseur* X = F->FourgonDe(Groupe); return X ? X->Phase : EHotPointPhaseFiliere::Loin; }
		bool Dite(const TCHAR* Cle) const { return P->GetAnnoncesDites().ContainsByPredicate([Cle](const UHotPointPartie::FAnnonceDite& A) { return A.Cle == FName(Cle); }); }
	};

	IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT79Regles, FHotPointTR1Test, "HotPoint.T79.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FHotPointT79Regles::RunTest(const FString&)
	{
		// ---- les tables
		TestEqual(TEXT("commission à 2:00"), HotPointFilieres::CommissionPct(120.f), 20);
		TestEqual(TEXT("commission à 15:00"), HotPointFilieres::CommissionPct(900.f), 10);
		TestEqual(TEXT("commission à 20:00"), HotPointFilieres::CommissionPct(1200.f), 0);
		TestEqual(TEXT("première navette au premier point : 5:00"), HotPointFilieres::ProchaineNavette(0, 0.f), 300.f);
		TestEqual(TEXT("première au troisième : 11:00"), HotPointFilieres::ProchaineNavette(2, 0.f), 660.f);
		TestEqual(TEXT("la suivante au premier : 14:00"), HotPointFilieres::ProchaineNavette(0, 301.f), 840.f);
		TestTrue(TEXT("aucune après la fin"), HotPointFilieres::ProchaineNavette(0, 1800.f) < 0.f);
		TestTrue(TEXT("Après 27:00 il ne reste que le troisième quai à 29:00"), HotPointFilieres::ProchaineNavette(0, 1620.f) < 0.f && HotPointFilieres::ProchaineNavette(1, 1620.f) < 0.f && HotPointFilieres::ProchaineNavette(2, 1620.f) == 1740.f);
		const TArray<HotPointFilieres::FLieu> Aires = HotPointFilieres::LireLieux(TEXT("AiresRDV.csv"));
		TestEqual(TEXT("24 lieux de rendez-vous"), Aires.Num(), 24);
		TestEqual(TEXT("3 fuites"), HotPointFilieres::LireLieux(TEXT("SortiesVille.csv")).Num(), 3);
		int32 SansRepli = 0;
		for (const HotPointFilieres::FLieu& A : Aires) { SansRepli += Aires.ContainsByPredicate([&A](const HotPointFilieres::FLieu& X) { return X.Nom != A.Nom && FVector::Dist2D(X.Lieu, A.Lieu) < 60000.0; }) ? 0 : 1; }
		TestEqual(TEXT("chaque lieu en a un autre à moins de 600 m"), SansRepli, 0);
		{
			const TArray<HotPointFilieres::FLieu> L = { { TEXT("A"), FVector(1000.0, 0.0, 0.0) }, { TEXT("B"), FVector(40000.0, 0.0, 0.0) } };
			TestEqual(TEXT("le plus proche"), HotPointFilieres::ChoisirLieu(L, FVector::ZeroVector, {}, {}, 15000.0, 60000.0), 0);
			TestEqual(TEXT("loin de la police"), HotPointFilieres::ChoisirLieu(L, FVector::ZeroVector, { FVector::ZeroVector }, {}, 15000.0, 60000.0), 1);
			TestEqual(TEXT("police partout : le plus proche"), HotPointFilieres::ChoisirLieu(L, FVector::ZeroVector, { FVector::ZeroVector, L[1].Lieu }, {}, 15000.0, 60000.0), 0);
			TestEqual(TEXT("déjà pris : l'autre"), HotPointFilieres::ChoisirLieu(L, FVector::ZeroVector, {}, { 0 }, 15000.0, 60000.0), 1);
		}

		// ---- un fourgon, de l'appel à la sortie
		FBanc B;
		if (!TestTrue(TEXT("services"), B.P && B.K && B.V && B.F)) { return false; }
		APlayerState* V1 = B.Voleur(TEXT("V1"), 1, FVector(5000.0, 0.0, 90.0));
		APlayerState* V2 = B.Voleur(TEXT("V2"), 1, FVector(5000.0, 0.0, 90.0));
		APlayerState* V3 = B.Voleur(TEXT("V3"), 2, FVector(5000.0, 0.0, 90.0));
		APlayerState* Flic = B.W.Joueur(EHotPointEquipe::Police, TEXT("Flic"));
		B.Forces = { { FVector(0.0, 10000.0, 170.0), true } };
		B.P->ServeurAllerA(100.f);
		FString R;
		TestFalse(TEXT("un policier n'appelle pas"), B.F->ServeurAppeler(Flic, &R));
		B.Tenus.Add(TEXT("V1"));
		TestFalse(TEXT("menotté : pas d'appel"), B.F->ServeurAppeler(V1, &R));
		B.Tenus.Reset();
		TestTrue(TEXT("il appelle"), B.F->ServeurAppeler(V1, &R));
		TestFalse(TEXT("un seul fourgon par groupe"), B.F->ServeurAppeler(V2, &R));
		TestTrue(TEXT("la police l'apprend"), B.Dite(TEXT("APPEL_EXTRACTION")));
		B.Passer(5.f);
		TestTrue(TEXT("à 5 s : il est encore au téléphone"), B.Phase(1) == EHotPointPhaseFiliere::Appel);
		B.Passer(6.f);
		TestTrue(TEXT("à 11 s : le fourgon roule"), B.Phase(1) == EHotPointPhaseFiliere::Route);
		TestEqual(TEXT("rendez-vous en B : un policier est à 100 m de A, C est trop loin"), B.F->FourgonDe(1)->Aire, 1);
		TestFalse(TEXT("la police ne connaît pas encore le lieu"), B.Dite(TEXT("PASSEUR_ARRIVE")));
		TestTrue(TEXT("T encore : il change de coin"), B.F->ServeurAppeler(V2, &R));
		TestTrue(TEXT("pour un autre lieu"), B.F->FourgonDe(1)->Aire != 1);
		TestFalse(TEXT("une seule fois"), B.F->ServeurAppeler(V1, &R));
		B.Passer(21.f);
		TestTrue(TEXT("il attend"), B.Phase(1) == EHotPointPhaseFiliere::Attente);
		TestTrue(TEXT("la police apprend où"), B.Dite(TEXT("PASSEUR_ARRIVE")));
		TestTrue(TEXT("V1 monte"), B.F->AsseoirPourEssai(V1));
		B.Passer(5.f);
		TestTrue(TEXT("V2 n'est pas là : il attend encore"), B.Phase(1) == EHotPointPhaseFiliere::Attente);
		TestTrue(TEXT("V2 monte"), B.F->AsseoirPourEssai(V2));
		B.Passer(4.f);
		TestTrue(TEXT("tout le groupe à bord : il part 3 s après"), B.Phase(1) == EHotPointPhaseFiliere::Fuite);
		TestTrue(TEXT("pas encore sortis"), B.V->EstEnJeu(V1) && B.K->GetCompteur().DollarsVoleurs == 0);
		B.Passer(18.f);
		TestTrue(TEXT("350 m plus loin, ils sont sortis de la partie"), B.V->GetEtat(V1) == EHotPointEtatVie::Parti && B.V->GetEtat(V2) == EHotPointEtatVie::Parti);
		TestEqual(TEXT("1 000 $ chacun, moins 20 %"), B.K->GetCompteur().DollarsVoleurs, 1600);
		TestTrue(TEXT("leur butin est sorti une fois"), B.Extraits.FindRef(TEXT("V1")) == 1 && B.Extraits.FindRef(TEXT("V2")) == 1);
		TestFalse(TEXT("sorti, il n'appelle plus"), B.F->ServeurAppeler(V1, &R));

		// ---- arrêté en route
		B.P->ServeurAllerA(1000.f);
		TestTrue(TEXT("V3 appelle"), B.F->ServeurAppeler(V3, &R));
		B.Passer(32.f);
		TestTrue(TEXT("V3 monte"), B.F->AsseoirPourEssai(V3));
		B.Passer(5.f);
		TestTrue(TEXT("il fuit"), B.Phase(2) == EHotPointPhaseFiliere::Fuite);
		B.F->ArreterPourEssai(2);
		B.Passer(1.f);
		TestTrue(TEXT("arrêté : V3 est toujours en jeu, rien n'est compté"), B.V->EstEnJeu(V3) && B.K->GetCompteur().DollarsVoleurs == 1600 && !B.Extraits.Contains(TEXT("V3")));
		TestFalse(TEXT("il ne rappelle pas tout de suite"), B.F->ServeurAppeler(V3, &R));
		B.Passer(121.f);
		TestTrue(TEXT("2 min après, si"), B.F->ServeurAppeler(V3, &R));
		B.Tenus.Add(TEXT("V3"));
		B.Passer(1.f);
		TestTrue(TEXT("menotté pendant l'appel : coupé"), B.F->FourgonDe(2) == nullptr);
		B.Tenus.Reset();
		B.Passer(4.f);
		TestTrue(TEXT("ce n'était pas la faute du passeur : il rappelle vite"), B.F->ServeurAppeler(V3, &R));
		// personne ne monte
		B.Passer(32.f + 61.f);
		TestTrue(TEXT("personne en 60 s : il repart"), B.Dite(TEXT("PASSEUR_REPARTI")) && B.F->FourgonDe(2) == nullptr);

		// ---- la fin de partie ne reprend pas un fourgon parti
		B.P->ServeurAllerA(1495.f);
		TestTrue(TEXT("dernier appel avant 25:00"), B.F->ServeurAppeler(V3, &R));
		B.Passer(32.f);
		TestTrue(TEXT("il monte"), B.F->AsseoirPourEssai(V3));
		B.Passer(28.f);
		TestTrue(TEXT("sorti avant la fin, sans commission, +25 % du dernier convoi"), B.V->GetEtat(V3) == EHotPointEtatVie::Parti && B.K->GetCompteur().DollarsVoleurs == 1600 + 1250);
		return true;
	}

	IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT79Navette, FHotPointTR1Test, "HotPoint.T79.Navette", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FHotPointT79Navette::RunTest(const FString&)
	{
		FBanc B;
		if (!TestTrue(TEXT("services"), B.P && B.F)) { return false; }
		UHotPointExtractionPartie::Get(B.W.Monde)->ServeurDefinirPoints({ { TEXT("PORT"), FVector::ZeroVector }, { TEXT("PLAGE"), FVector(30000.0, 0.0, 0.0) } });
		APlayerState* V1 = B.Voleur(TEXT("V1"), 1, FVector::ZeroVector);
		B.Voleur(TEXT("V2"), 2, FVector::ZeroVector);
		B.P->ServeurAllerA(250.f);
		int32 Arrivees = 0;
		float Arrivee = 0.f;
		B.F->OnPhase.AddLambda([&](const FHotPointVehiculePasseur& X, EHotPointPhaseFiliere) { if (X.Phase == EHotPointPhaseFiliere::Attente) { ++Arrivees; Arrivee = B.P->GetHeurePartieS(); } });
		B.Passer(52.f);
		TestTrue(FString::Printf(TEXT("la navette est au port à 5:00 (%.0f s)"), Arrivee), Arrivees == 1 && FMath::Abs(Arrivee - 300.f) < 3.f);
		TestTrue(TEXT("V1 monte"), B.F->AsseoirPourEssai(V1));
		B.Passer(20.f);
		TestTrue(TEXT("elle attend son heure, même occupée"), B.V->EstEnJeu(V1));
		B.Passer(12.f);
		TestTrue(TEXT("partie : V1 est sorti"), B.V->GetEtat(V1) == EHotPointEtatVie::Parti);
		TestEqual(TEXT("même commission"), B.K->GetCompteur().DollarsVoleurs, 800);
		B.Passer(170.f);
		TestTrue(FString::Printf(TEXT("la suivante est à la plage à 8:00 (%.0f s)"), Arrivee), Arrivees == 2 && FMath::Abs(Arrivee - 480.f) < 3.f);
		return true;
	}

	// ======================================================================================================== la vraie conduite, dans une ville d'essai

	constexpr int32 VilleN = 7;
	constexpr double VillePasM = 150.0;

	static AStaticMeshActor* Bloc(UWorld* W, const FVector& Centre, const FVector& TailleM)
	{
		AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(Centre, FRotator::ZeroRotator);
		A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		A->SetActorScale3D(TailleM);
		A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		return A;
	}

	static bool CreerVille(FAutomationTestBase* Test)
	{
		UWorld* W = FAutomationEditorCommonUtils::CreateNewMap();
		if (!Test->TestNotNull(TEXT("carte d'essai"), W)) { return false; }
		W->GetWorldSettings()->DefaultGameMode = AHotPointModeFPS::StaticClass();
		Bloc(W, FVector(0.0, 0.0, -50.0), FVector(2400.0, 2400.0, 1.0));
		const double Demi = 0.5 * VillePasM * (VilleN - 1);
		for (int32 I = 0; I + 1 < VilleN; ++I)
		{
			for (int32 J = 0; J + 1 < VilleN; ++J) { Bloc(W, FVector((I + 0.5) * VillePasM - Demi, (J + 0.5) * VillePasM - Demi, 10.0) * 100.0, FVector(VillePasM - 26.0, VillePasM - 26.0, 20.0)); }
		}
		W->SpawnActor<APlayerStart>(FVector(1100.0, 3000.0, 120.0), FRotator::ZeroRotator);
		return true;
	}

	DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FTemps, bool, bFixe);
	bool FTemps::Update()
	{
		FApp::SetUseFixedTimeStep(bFixe);
		FApp::SetFixedDeltaTime(1.0 / 60.0);
		return true;
	}

	class FTrajet : public IAutomationLatentCommand
	{
	public:
		FTrajet(FAutomationTestBase* InTest, bool bInArrete) : Test(InTest), bArrete(bInArrete) {}
		virtual bool Update() override
		{
			if (!Monde.IsValid())
			{
				for (const FWorldContext& C : GEngine->GetWorldContexts())
				{
					UWorld* W = C.World();
					APlayerController* P = C.WorldType == EWorldType::PIE && W ? W->GetFirstPlayerController() : nullptr;
					if (P && P->GetPawn() && UHotPointSortieJoueur::De(P->GetPawn()) && UHotPointConduitePack::De(P->GetPawn()))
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
			if (T - Debut > 300.0) { Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape)); return true; }
			return Avancer();
		}

	private:
		double Depuis() const { return T - DebutEtape; }
		void Passer() { Dire(FString::Printf(TEXT("étape %d finie en %.1f s"), Etape, Depuis())); ++Etape; DebutEtape = T; }
		void Voir(bool b, const FString& Quoi) { if (b) { Dire(TEXT("vu : ") + Quoi); } else { Test->AddError(Quoi); } }
		UHotPointFilieres* Filieres() const { return UHotPointFilieres::Get(Monde.Get()); }
		const FHotPointVehiculePasseur* Fourgon() const { return Filieres()->FourgonDe(UHotPointExtractionPartie::Get(Monde.Get())->GroupeDe(PC->PlayerState)); }
		void Choc(AHotPointVoiture* V)
		{
			V->OnChoc.AddLambda([this](AHotPointVoiture*, AActor* Autre, float Kmh, FVector, FVector N)
			{
				if (FMath::Abs(N.Z) < 0.7 && Kmh > 8.f) { ++Chocs; Dire(FString::Printf(TEXT("choc du fourgon contre %s à %.0f km/h"), *GetNameSafe(Autre), Kmh)); }
			});
		}
		int32 SacsAuSol() const { int32 N = 0; for (TActorIterator<AHotPointSacAuSol> It(Monde.Get()); It; ++It) { N += It->GetFin() == 0 ? 1 : 0; } return N; }

		bool Avancer()
		{
			UWorld* W = Monde.Get();
			UHotPointPartie* P = UHotPointPartie::Get(W);
			AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(PC->PlayerState);
			const FHotPointVehiculePasseur* F = Fourgon();
			if (F && F->Voiture.IsValid() && T > Journal)
			{
				Journal = T + 3.0;
				const FVector L = F->Voiture->GetActorLocation();
				Dire(FString::Printf(TEXT("%.0f s : phase %d, %.0f km/h en (%.0f ; %.0f), à %.0f m du lieu, écart %.1f m, libre %.0f m, fait %.0f m"), T - Debut, static_cast<int32>(F->Phase), F->Voiture->GetVitesseSolKmh(),
					L.X / 100.0, L.Y / 100.0, FVector::Dist2D(L, F->Lieu) / 100.0, F->Volant->DecalageM, F->Volant->LibreM, F->FaitCm / 100.f));
			}
			switch (Etape)
			{
			case 0:
			{
				Voir(UHotPointCirculationSousSysteme::Get(W)->Forcer(HotPointTM4Outils::Grille(VilleN, VillePasM, TEXT("RUE"), 2, 16.0)), TEXT("les rues d'essai"));
				UHotPointCirculationSousSysteme::Get(W)->DefinirDensite(0, 0);
				UHotPointPolice::Get(W)->DefinirPlacesPourTest(0);
				UHotPointFilieres::ForcerActives(true);
				int32 Graine = 1;
				FParse::Value(FCommandLine::Get(), TEXT("T79Graine="), Graine);
				Dire(FString::Printf(TEXT("graine %d"), Graine));
				Filieres()->DefinirGraine(Graine);
				Corps = PC->GetPawn();
				const FHotPointCirculationReseau& R = UHotPointCirculationSousSysteme::Get(W)->GetReseau();
				const auto Rue = [&R](double X, double Y) { FVector L; float D; HotPointRoutesPolice::PlusProche(R, FVector(X, Y, 0.0) * 100.0, L, D); return L; };
				Filieres()->DefinirLieux({ { TEXT("A"), Rue(75.0, 150.0) }, { TEXT("B"), Rue(-150.0, -75.0) } }, { { TEXT("LOIN_1"), Rue(440.0, 300.0) }, { TEXT("LOIN_2"), Rue(-440.0, -300.0) } });
				P->ServeurAllerA(1280.f); // dès 20:00 : sans commission
				Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
				P->ServeurDefinirCamp(Etat, EHotPointEquipe::Bandit);
				Passer();
				return false;
			}
			case 1:
			{
				if (Depuis() < 1.0) { return false; }
				UHotPointSac* Sac = UHotPointSac::De(Corps.Get());
				Voir(Sac && Sac->AjouterArgent(1000, false), TEXT("il porte 1 000 $"));
				UHotPointSortieJoueur::De(Corps.Get())->ServeurAppeler();
				Voir(Fourgon() && Fourgon()->Phase == EHotPointPhaseFiliere::Appel, TEXT("il appelle"));
				Passer();
				return false;
			}
			case 2:
				if (!F || !F->Voiture.IsValid()) { if (Depuis() > 25.0) { Test->AddError(TEXT("aucun fourgon ne part")); return true; } return false; }
				Choc(F->Voiture.Get());
				Voir(FVector::Dist2D(F->Voiture->GetActorLocation(), Corps->GetActorLocation()) > 7500.0, FString::Printf(TEXT("il part de loin (%.0f m)"), FVector::Dist2D(F->Voiture->GetActorLocation(), Corps->GetActorLocation()) / 100.0));
				Voir(UHotPointConduitePack::De(Corps.Get())->PeutMonter(F->Voiture.Get(), 1.0e6f) == false, TEXT("personne ne prend son volant"));
				Passer();
				DebutEtape = F->Depuis; // instant de départ relevé par le serveur
				return false;
			case 3:
				if (!F) { Test->AddError(TEXT("le fourgon a disparu en route")); return true; }
				if (F->Phase != EHotPointPhaseFiliere::Attente) { return false; }
				{
					// Le scénario démarre à 21:20, pendant la course rapide du passeur.
					const float MinS = HotPointFilieres::Reglage(TEXT("route_vite_min_s"), 25.f);
					const float MaxS = HotPointFilieres::Reglage(TEXT("route_vite_max_s"), 50.f);
					const double Duree = F->Depuis - DebutEtape;
					Voir(Duree >= MinS && Duree <= MaxS, FString::Printf(TEXT("trajet rapide en %.1f s (%.0f à %.0f s)"), Duree, MinS, MaxS));
				}
				Voir(FVector::Dist2D(F->Voiture->GetActorLocation(), F->Lieu) < 1800.0, TEXT("au rendez-vous"));
				Corps->SetActorLocation(F->Voiture->GetActorLocation() - F->Voiture->GetActorRightVector() * 230.0 + FVector(0.0, 0.0, 60.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			case 4:
			{
				if (Depuis() < 1.0) { return false; }
				if (!F) { Test->AddError(TEXT("le fourgon n'a pas attendu")); return true; }
				if (bArrete && !bSacPose)
				{
					// il pose 1 000 $ contre le fourgon, puis en reprend 500 ailleurs
					bSacPose = true;
					Voir(UHotPointSac::De(Corps.Get())->ServeurPoser(false) != nullptr, TEXT("il pose son sac"));
					return false;
				}
				if (bArrete && F->Sacs.Num() == 0) { if (Depuis() > 6.0) { Test->AddError(TEXT("le fourgon ne prend pas le sac")); return true; } return false; }
				if (bArrete)
				{
					Voir(SacsAuSol() == 0 && F->Sacs[0].Contenu.ValeurButin() == 1000, TEXT("le sac est dans le fourgon, plus au sol"));
					UHotPointSac::De(Corps.Get())->AjouterArgent(500, false);
				}
				Etat->ServeurDefinirRecherche(true);
				Filieres()->ServeurTenir(Etat, F->Voiture.Get());
				Passer();
				return false;
			}
			case 5:
			{
				const UHotPointConduitePack* C = UHotPointConduitePack::De(Corps.Get());
				if (!C->EstPassager()) { if (Depuis() > 5.0) { Test->AddError(TEXT("il ne monte pas")); return true; } return false; }
				Voir(Depuis() > 1.7, FString::Printf(TEXT("il monte en %.1f s"), Depuis()));
				Voir(Corps->IsHidden() && Cast<AHotPointSiege>(PC->GetPawn()), TEXT("il est caché à l'arrière, assis"));
				Passer();
				return false;
			}
			case 6:
				if (!F || F->Phase == EHotPointPhaseFiliere::Attente) { if (Depuis() > 8.0) { Test->AddError(TEXT("il ne part pas")); return true; } return false; }
				Voir(F->Phase == EHotPointPhaseFiliere::Fuite, TEXT("il fuit"));
				Voir(AHotPointEtatJoueur::De(F->Voiture.Get()) == Etat, TEXT("la police le voit comme la voiture d'un recherché"));
				Voir(PC->PlayerCameraManager && FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), F->Voiture->GetActorLocation()) < 900.0, TEXT("il voit le fourgon de l'extérieur"));
				Van = F->Voiture;
				Passer();
				return false;
			case 7:
				if (bArrete)
				{
					if (!F) { Test->AddError(TEXT("passé trop tôt")); return true; }
					if (F->FaitCm < 12000.f) { return false; }
					Van->DefinirMoteurCasse(true);
					Passer();
					return false;
				}
				if (F) { if (Depuis() > 60.0) { Test->AddError(TEXT("il ne passe jamais")); return true; } return false; }
				Voir(true, FString::Printf(TEXT("passé après %.0f s de fuite"), Depuis()));
				Voir(UHotPointViesPartie::Get(W)->GetEtat(Etat) == EHotPointEtatVie::Parti, TEXT("il est sorti de la partie"));
				Voir(UHotPointCompteurPartie::Get(W)->GetCompteur().DollarsVoleurs == 1250, FString::Printf(TEXT("ses 1 000 $ + prime comptés une fois (%d)"), UHotPointCompteurPartie::Get(W)->GetCompteur().DollarsVoleurs));
				Voir(PC->GetPawn() == Corps.Get() && Corps->IsHidden(), TEXT("son personnage lui revient, caché"));
				Voir(Van.IsValid(), TEXT("le fourgon s'éloigne encore"));
				Voir(Chocs == 0, FString::Printf(TEXT("sans choc (%d)"), Chocs));
				Passer();
				return false;
			case 8:
				if (!bArrete)
				{
					if (Van.IsValid()) { if (Depuis() > 95.0) { Test->AddError(TEXT("le fourgon ne disparaît pas")); return true; } return false; }
					Voir(true, FString::Printf(TEXT("il a disparu %.0f s après"), Depuis()));
					return true;
				}
				if (Depuis() < 0.5) { return false; }
				Voir(PC->GetPawn() == Corps.Get() && !Corps->IsHidden() && !UHotPointConduitePack::De(Corps.Get())->GetVoiture(), TEXT("fourgon cassé : il est dehors"));
				Voir(UHotPointSortieJoueur::De(Corps.Get())->EstSonne() && Cast<ACharacter>(Corps.Get())->GetCharacterMovement()->MovementMode == MOVE_None, TEXT("sonné"));
				Voir(UHotPointSac::De(Corps.Get())->GetValeurButin() == 500, TEXT("il a toujours ses 500 $"));
				Voir(SacsAuSol() == 1, FString::Printf(TEXT("un sac au sol, un seul (%d)"), SacsAuSol()));
				Voir(!Van->GetPlayerState() && Etat->GetPawn() == Corps.Get(), TEXT("le fourgon n'est plus à lui, son état non plus"));
				Voir(UHotPointCompteurPartie::Get(W)->GetCompteur().DollarsVoleurs == 0 && UHotPointViesPartie::Get(W)->EstEnJeu(Etat), TEXT("rien de compté, il est toujours en jeu"));
				Passer();
				return false;
			case 9:
				if (Depuis() < 4.0) { return false; }
				Voir(!UHotPointSortieJoueur::De(Corps.Get())->EstSonne() && Cast<ACharacter>(Corps.Get())->GetCharacterMovement()->IsMovingOnGround(), TEXT("3 s après, il court"));
				Voir(!Filieres()->ServeurAppeler(Etat), TEXT("le passeur ne revient pas tout de suite"));
				return true;
			default:
				return true;
			}
		}

		FAutomationTestBase* Test;
		bool bArrete = false;
		bool bSacPose = false;
		TWeakObjectPtr<UWorld> Monde;
		TWeakObjectPtr<APlayerController> PC;
		TWeakObjectPtr<APawn> Corps;
		TWeakObjectPtr<AHotPointVoiture> Van;
		int32 Etape = 0, Chocs = 0;
		double Debut = 0.0, DebutEtape = 0.0, T = 0.0, Journal = 0.0, Reel = FPlatformTime::Seconds();
	};

	// ======================================================================================================== serveur dédié, deux invités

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
			B->InitBoxExtent(FVector(6000.f, 4500.f, 50.f));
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
		static AHotPointVoiture* Copie(UWorld* W) { for (TActorIterator<AHotPointVoiture> It(W); It; ++It) { if (It->bDuPasseur) { return *It; } } return nullptr; }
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
			return AS.IsValid() && BS.IsValid() && UHotPointSortieJoueur::De(AS.Get()) && UHotPointSortieJoueur::De(BS.Get()) && UHotPointSortieJoueur::De(AC.Get()) && UHotPointSortieJoueur::De(BC.Get());
		}
		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 150.0) { Test->AddError(FString::Printf(TEXT("réseau, étape %d : trop long"), Etape)); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointFilieres* F = S.IsValid() ? UHotPointFilieres::Get(S.Get()) : nullptr;
			switch (Etape)
			{
			case 0:
			{
				if (!Trouver()) { return false; }
				UHotPointFilieres::ForcerActives(true);
				UHotPointPartie* P = UHotPointPartie::Get(S.Get());
				P->ServeurAllerA(1280.f);
				for (APawn* J : { AS.Get(), BS.Get() })
				{
					AHotPointEtatJoueur::De(J)->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
					P->ServeurDefinirCamp(J->GetPlayerState(), EHotPointEquipe::Bandit);
				}
				for (UWorld* W : { S.Get(), WA.Get(), WB.Get() }) { Dalle(W); }
				UHotPointPolice::Get(S.Get())->DefinirPlacesPourTest(0);
				const FTransform Ou(FRotator::ZeroRotator, Ici(0.0, 0.0) + FVector(0.0, 0.0, 60.0));
				Van = S->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				Van->bGaree = false;
				Van->bDuPasseur = true;
				Van->bModeleDeRue = true;
				Van->TypeVoiture = TEXT("CIVILE_LOURDE");
				Van->PreparerModele(TEXT("car_038"));
				Van->FinishSpawning(Ou);
				AS->SetActorLocation(Ici(0.0, -230.0) + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				BS->SetActorLocation(Ici(0.0, 260.0) + FVector(0.0, 0.0, 110.0), false, nullptr, ETeleportType::TeleportPhysics);
				Passer();
				return false;
			}
			case 1:
				if (Depuis < 2.5) { return false; }
				UHotPointSac::De(AS.Get())->AjouterArgent(700, false);
				F->PoserPourEssai(Van.Get(), UHotPointExtractionPartie::Get(S.Get())->GroupeDe(AS->GetPlayerState()));
				// l'autre groupe essaie tout de suite : les 10 premières secondes ne sont pas pour lui
				if (!Copie(WB.Get()) || !Copie(WA.Get())) { Test->AddError(TEXT("le fourgon n'est pas chez les invités")); return true; }
				UHotPointSortieJoueur::De(BC.Get())->ServeurTenir(Copie(WB.Get()));
				UHotPointConduitePack::De(BC.Get())->ServeurMonter(Copie(WB.Get())); // et un tricheur demande le volant
				Passer();
				return false;
			case 2:
				if (Depuis < 4.0) { return false; }
				Voir(!UHotPointConduitePack::De(BS.Get())->GetVoiture() && !Van->GetController(), TEXT("ni place réservée prise, ni volant volé"));
				Voir(UHotPointSortieJoueur::De(AC.Get())->GetTelephone().Etat == 3, FString::Printf(TEXT("chez A, le téléphone dit que le fourgon attend (%d)"), UHotPointSortieJoueur::De(AC.Get())->GetTelephone().Etat));
				Voir(UHotPointSortieJoueur::De(BC.Get())->GetTelephone().Etat == 0, TEXT("B n'en sait rien"));
				UHotPointSortieJoueur::De(AC.Get())->ServeurTenir(Copie(WA.Get()));
				Passer();
				return false;
			case 3:
				if (!UHotPointConduitePack::De(AS.Get())->EstPassager()) { if (Depuis > 6.0) { Test->AddError(TEXT("A ne monte pas")); return true; } return false; }
				Voir(Depuis > 1.6, FString::Printf(TEXT("A monte en %.1f s, comptées par le serveur"), Depuis));
				Passer();
				return false;
			case 4:
			{
				if (Depuis < 1.2) { return false; }
				const APlayerController* PCA = WA->GetFirstPlayerController();
				const AHotPointSiege* Siege = Cast<AHotPointSiege>(PCA->GetPawn());
				Voir(Siege && Siege->GetCorps() == AC.Get() && Siege->GetVehicule() == Copie(WA.Get()), TEXT("chez lui, il est assis à l'arrière"));
				Voir(FVector::Dist(PCA->PlayerCameraManager->GetCameraLocation(), Copie(WA.Get())->GetActorLocation()) < 900.0, TEXT("et voit le fourgon"));
				const APawn* AChezB = nullptr;
				for (TActorIterator<AHotPointJoueurFPS> It(WB.Get()); It; ++It) { if (*It != BC.Get()) { AChezB = *It; } }
				Voir(AChezB && AChezB->IsHidden() && !AChezB->GetActorEnableCollision(), TEXT("chez B, il a disparu dans le fourgon"));
				// il redescend et remonte : rien ne casse
				UHotPointSortieJoueur::De(AC.Get())->ServeurDescendre();
				Passer();
				return false;
			}
			case 5:
				if (Depuis < 1.2) { return false; }
				Voir(!UHotPointConduitePack::De(AS.Get())->GetVoiture() && WA->GetFirstPlayerController()->GetPawn() == AC.Get() && !AC->IsHidden() && AC->GetPlayerState(), TEXT("redescendu : chez lui, il est à pied"));
				Voir(FVector::Dist2D(AS->GetActorLocation(), AC->GetActorLocation()) < 60.0, TEXT("au même endroit que chez le serveur"));
				UHotPointSortieJoueur::De(AC.Get())->ServeurTenir(Copie(WA.Get()));
				Passer();
				return false;
			case 6:
				// tout son groupe est à bord : il part ; sans rue ici, il reste bloqué, et sans police il passe quand même
				if (UHotPointViesPartie::Get(S.Get())->GetEtat(AHotPointEtatJoueur::De(AS.Get())) != EHotPointEtatVie::Parti) { if (Depuis > 45.0) { Test->AddError(TEXT("A ne sort jamais")); return true; } return false; }
				Voir(UHotPointCompteurPartie::Get(S.Get())->GetCompteur().DollarsVoleurs == 875, FString::Printf(TEXT("ses 700 $ + prime comptés une fois (%d)"), UHotPointCompteurPartie::Get(S.Get())->GetCompteur().DollarsVoleurs));
				Passer();
				return false;
			case 7:
				if (Depuis < 1.5) { return false; }
				Voir(WA->GetFirstPlayerController()->GetPawn() == AC.Get() && AC->IsHidden(), TEXT("chez lui, son personnage est revenu, caché"));
				Voir(UHotPointCompteurPartie::Get(WB.Get())->GetCompteur().DollarsVoleurs == 875 || UHotPointPartie::Get(WB.Get())->GetCompteur().DollarsVoleurs == 875, TEXT("chez B, le compteur le dit"));
				return true;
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
		TWeakObjectPtr<AHotPointVoiture> Van;
	};
}

static bool HotPointT79Solo(FAutomationTestBase* Test, bool bArrete)
{
	if (!HotPointT79::CreerVille(Test)) { return false; }
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT79::FTemps(true));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(new HotPointT79::FTrajet(Test, bArrete)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT79::FTemps(false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT79Fourgon, "HotPoint.T79.Fourgon", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT79Fourgon::RunTest(const FString&) { return HotPointT79Solo(this, false); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT79Arrete, "HotPoint.T79.Arrete", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT79Arrete::RunTest(const FString&) { return HotPointT79Solo(this, true); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT79ServeurDedie, "HotPoint.T79.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT79ServeurDedie::RunTest(const FString&)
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT79::FReseau(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
