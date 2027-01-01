// T38 : mêlée et non létal ; serveur dédié + 2 clients, 100 ms et 1 % de pertes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Piste/HotPointDossiers.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointTraces.h"
#include "Carriere/HotPointCarriere.h"
#include "Player/HotPointATerrePack.h"
#include "Police/HotPointProcedure.h"
#include "Equipement/HotPointArmure.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacTables.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointContact.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Weapons/HotPointSante.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Salon/HotPointSalon.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

namespace HotPointT38
{
	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}

	private:
		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 170.0)
			{
				Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape));
				return true;
			}
			if (Etape == 0)
			{
				if (!Trouver()) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(Serveur.Get());
				P->ServeurAllerA(300.f);
				Camp(P, VoleurS.Get(), EHotPointEquipe::Bandit);
				Camp(P, PolicierS.Get(), EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), VoleurC->GetWorld(), PolicierC->GetWorld() }) { PoserDalle(W); }
				Placer(VoleurS.Get(), 0.f);
				Placer(PolicierS.Get(), 5000.f);
				Passer();
				return false;
			}
			if (!VoleurS.IsValid() || !VoleurC.IsValid() || !PolicierS.IsValid() || !PolicierC.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointContact* CV = UHotPointContact::De(VoleurS.Get());
			UHotPointContact* CP = UHotPointContact::De(PolicierS.Get());
			UHotPointContact* VC = UHotPointContact::De(VoleurC.Get());
			UHotPointContact* PC = UHotPointContact::De(PolicierC.Get());
			UHotPointSac* SacV = UHotPointSac::De(VoleurS.Get());
			UHotPointSac* SacP = UHotPointSac::De(PolicierS.Get());
			AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(VoleurS.Get());
			AHotPointJoueurFPS* FVC = Cast<AHotPointJoueurFPS>(VoleurC.Get());
			AHotPointJoueurFPS* FPC = Cast<AHotPointJoueurFPS>(PolicierC.Get());
			if (!CV || !CP || !VC || !PC || !SacV || !SacP || !Etat || !FVC || !FPC) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas d'arme de contact ou de sac")), true) : false; }
			const auto Corps = [](const APawn* P)
			{
				const UHotPointArmure* G = P->FindComponentByClass<UHotPointArmure>();
				return P->FindComponentByClass<UHotPointSante>()->GetSante() + (G ? G->GetArmure() : 0.f);
			};
			// la copie du voleur que voit le policier : sur elle, les mains doivent bouger quand le voleur frappe
			const ACharacter* Vu = Cast<ACharacter>(Chez(PolicierC->GetWorld(), VoleurC.Get()));
			USkeletalMeshComponent* Copie = Vu ? Vu->GetMesh() : nullptr;
			const auto Main = [Copie](const TCHAR* Os) { return Copie ? Copie->GetSocketTransform(Os, RTS_Component).GetLocation() : FVector::ZeroVector; };
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				Etat->ServeurDefinirPosture(true);
				if (Copie) { Copie->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; }	// sans écran, un corps ne s'anime pas tout seul
				Voir(!CV->ServeurUtiliser(false) && !CP->ServeurUtiliser(true), TEXT("rien dans le sac : aucun coup"));
				Voir(SacV->RecevoirObjet(TEXT("MATRAQUE")) == 0 && SacP->RecevoirObjet(TEXT("TASER")) == 0 && SacP->RecevoirObjet(TEXT("BATTE")) == 0, TEXT("les objets tiennent dans le sac"));
				Placer(PolicierS.Get(), 300.f);
				VoleurC->GetController()->SetControlRotation(FRotator(0.f, 0.f, 0.f));
				PolicierC->GetController()->SetControlRotation(FRotator(0.f, 180.f, 0.f));
				Passer();
				return false;
			case 2:
				if (Depuis < 2.5) { return false; }
				Vie = Corps(PolicierS.Get());
				Voir(VC->Porte(false) && VC->Porte(false)->Nom == TEXT("MATRAQUE") && PC->Porte(true), TEXT("chacun voit chez lui l'objet de son sac"));
				Voir(!CV->ServeurUtiliser(false) && Corps(PolicierS.Get()) == Vie, TEXT("à 3 m : le coup part dans le vide"));
				Placer(PolicierS.Get(), 130.f);
				Passer();
				return false;
			case 3:
				if (Depuis < 1.5) { return false; }
				MainsRepos[0] = Main(TEXT("hand_r"));
				MainsRepos[1] = Main(TEXT("hand_l"));
				// triche : dix demandes d'un coup, sans attendre la cadence
				for (int32 I = 0; I < 10; ++I) { VC->Demander(false); }
				Passer();
				return false;
			case 4:
				if (UHotPointAnnonceAttaque::Phase(Vu) == EHotPointPhaseAttaque::Preparation && Corps(PolicierS.Get()) == Vie) bAverti = true;
				GesteVu = FMath::Max3(GesteVu, static_cast<float>(FVector::Dist(Main(TEXT("hand_r")), MainsRepos[0])), static_cast<float>(FVector::Dist(Main(TEXT("hand_l")), MainsRepos[1])));
				if (Depuis < 1.7) { return false; }
				Voir(bAverti, TEXT("T119 le policier reçoit la préparation avant les dégâts"));
				Voir(GesteVu > 15.f, FString::Printf(TEXT("le policier voit le voleur frapper : sa main bouge de %.0f cm"), GesteVu));
				Voir(FMath::IsNearlyEqual(Vie - Corps(PolicierS.Get()), 18.f, 0.5f), FString::Printf(TEXT("dix demandes d'un coup : un seul coup de matraque, 18 points (%.1f)"), Vie - Corps(PolicierS.Get())));
				Voir(!CP->EstEtourdi(), TEXT("un coup n'étourdit pas"));
				VC->Demander(false);
				Passer();
				return false;
			case 5:
				if (Depuis < 1.7) { return false; }
				VC->Demander(false);
				Passer();
				return false;
			case 6:
				if (!CP->EstEtourdi() && Depuis < 1.5) { return false; }
				Voir(CP->EstEtourdi(), TEXT("trois coups de matraque : étourdi"));
				Voir(!UHotPointContact::ServeurNeutraliser(PolicierS.Get(), 3.f, 0.f, 0.f), TEXT("pas deux étourdissements à la suite"));
				Passer();
				return false;
			case 7:
				if (CP->EstEtourdi() || PC->EstEtourdi()) { return Depuis > 3.0 ? (Test->AddError(TEXT("l'étourdissement ne finit pas")), true) : false; }
				Voir(FPC->PeutUtiliserFPS(), TEXT("une seconde plus tard, le policier se reprend"));
				// le voleur n'est pas recherché : la batte et le taser d'un policier n'ont aucun effet
				Etat->ServeurDefinirRecherche(false);
				Vie = Corps(VoleurS.Get());
				CP->ServeurUtiliser(false);
				Voir(Corps(VoleurS.Get()) == Vie, TEXT("un policier ne blesse pas un voleur non recherché"));
				Etat->ServeurDefinirRecherche(true);
				Etat->ServeurDefinirPosture(false);
				Bavures = UHotPointProcedure::De(PolicierS.Get())->NbBavures();
				Passer();
				return false;
			case 8:
				if (Depuis < 1.6) { return false; }
				Placer(PolicierS.Get(), 450.f);
				Passer();
				return false;
			case 9:
				if (Depuis < 1.5) { return false; }
				PC->Demander(true);
				Passer();
				return false;
			case 10:
				// le message et l'état voyagent à part : avec 1 % de pertes, l'un peut arriver un instant après l'autre
				if ((!VC->EstEtourdi() || VC->Invite != TEXT("ÉTOURDI")) && Depuis < 2.5) { return false; }
				Voir(CV->EstEtourdi() && VC->EstEtourdi(), TEXT("taser à 4,5 m : le voleur est paralysé, il le sait chez lui"));
				Voir(!FVC->PeutUtiliserFPS(), TEXT("il ne peut plus rien faire"));
				Voir(VC->Invite == TEXT("ÉTOURDI"), TEXT("il le lit à l'écran : ") + VC->Invite);
				Voir(!CV->ServeurUtiliser(false), TEXT("triche : paralysé, il frappe quand même : refusé"));
				Voir(Corps(VoleurS.Get()) == Vie, TEXT("le taser ne blesse pas"));
				Voir(UHotPointProcedure::De(PolicierS.Get())->NbBavures() == Bavures, TEXT("taser sur un recherché sans sommation : pas une bavure"));
				Voir(CP->Charges(TEXT("TASER")) == 1, TEXT("il reste une cartouche"));
				Passer();
				return false;
			case 11:
				if (Depuis < 0.5) { return false; }
				Voir(VoleurC->GetMovementComponent()->GetMaxSpeed() < 1.f && VoleurS->GetMovementComponent()->GetMaxSpeed() < 1.f, TEXT("il ne marche plus, des deux côtés"));
				Passer();
				return false;
			case 12:
				if (VC->EstEtourdi()) { return Depuis > 5.0 ? (Test->AddError(TEXT("la paralysie ne finit pas")), true) : false; }
				if (Depuis < 0.5) { return false; }
				Voir(FVC->PeutUtiliserFPS() && VoleurC->GetMovementComponent()->GetMaxSpeed() > 100.f, TEXT("trois secondes plus tard, il court de nouveau"));
				PC->Demander(true);
				Passer();
				return false;
			case 13:
				if (Depuis < 1.0) { return false; }
				Voir(!CV->EstEtourdi() && CP->Charges(TEXT("TASER")) == 0, TEXT("deuxième décharge trop tôt : il tient debout, la cartouche est perdue"));
				Voir(PC->Invite.Contains(TEXT("debout")), TEXT("le policier le lit : ") + PC->Invite);
				Voir(!CP->ServeurUtiliser(true), TEXT("plus de cartouche : rien ne part"));
				SacP->ServeurRetirer(TEXT("TASER"), 1);
				SacP->RecevoirObjet(TEXT("SPRAY_POIVRE"));
				Placer(PolicierS.Get(), 220.f);
				Passer();
				return false;
			case 14:
				if (Depuis < 6.5) { return false; } // la protection est finie
				PC->Demander(true);
				Passer();
				return false;
			case 15:
				if (!VC->EstAveugle() && Depuis < 2.5) { return false; }
				Voir(VC->EstAveugle() && !VC->EstEtourdi(), TEXT("spray : le voleur ne voit plus, il bouge encore"));
				Voir(!UHotPointContact::De(Chez(PolicierC->GetWorld(), VoleurS.Get()))->EstAveugle(), TEXT("les autres joueurs ne reçoivent pas cette information"));
				Camp(UHotPointPartie::Get(Serveur.Get()), VoleurS.Get(), EHotPointEquipe::Police);
				Placer(PolicierS.Get(), 130.f);
				Passer();
				return false;
			case 16:
				if (Depuis < 1.5) { return false; }
				Voir(!CP->ServeurUtiliser(false), TEXT("on ne frappe jamais son propre camp"));
				Camp(UHotPointPartie::Get(Serveur.Get()), VoleurS.Get(), EHotPointEquipe::Bandit);
				Etat->ServeurDefinirRecherche(true);
				Passer();
				return false;
			case 17:
				if (Depuis < 1.7) return false;
				PolicierC->FindComponentByClass<UHotPointATerrePack>()->ServeurDemanderPlaquage(Chez(PolicierC->GetWorld(), VoleurS.Get()), 0.);
				Passer();
				return false;
			case 18:
				if (UHotPointAnnonceAttaque::Phase(Chez(VoleurC->GetWorld(), PolicierS.Get())) == EHotPointPhaseAttaque::Preparation)
				{
					bVuPlaquage = true;
					Voir(!VoleurS->FindComponentByClass<UHotPointArrestation>()->EstPlaque(), TEXT("T119 le voleur est libre pendant le signal"));
					Placer(VoleurS.Get(), -500.f);
					Passer();
				}
				else if (Depuis > 3.) { Test->AddError(TEXT("T119 plaquage non annoncé")); return true; }
				return false;
			case 19:
				if (Depuis < .8) return false;
				Voir(bVuPlaquage && !VoleurS->FindComponentByClass<UHotPointArrestation>()->EstPlaque(), TEXT("T119 hors de portée à la frappe, le voleur échappe au plaquage"));
				Voir(UHotPointAnnonceAttaque::Phase(PolicierS.Get()) == EHotPointPhaseAttaque::Repos, TEXT("T119 policier en récupération"));
				Voir(!UHotPointAnnonceAttaque::Preparer(PolicierS.Get(), TEXT("PLAQUAGE"), []{}), TEXT("T119 impossible de feinter pendant le repos"));
				Placer(VoleurS.Get(), 0.f);
				Passer();
				return false;
			case 20:
				if (Depuis < 1.) return false;
				Voir(UHotPointAnnonceAttaque::Preparer(PolicierS.Get(), TEXT("PLAQUAGE"),
					[Essai = Test]() { Essai->AddError(TEXT("T119 un coup annulé a porté")); }), TEXT("T119 nouvelle préparation après le repos"));
				UHotPointAnnonceAttaque::Annuler(PolicierS.Get());
				Passer();
				return false;
			case 21:
				if (Depuis < .85) return false;
				Voir(UHotPointAnnonceAttaque::Phase(PolicierS.Get()) == EHotPointPhaseAttaque::Repos
					&& !UHotPointAnnonceAttaque::Preparer(PolicierS.Get(), TEXT("MATRAQUE"), []{}), TEXT("T119 annuler impose le repos même en changeant de geste"));
				Vie = Corps(PolicierS.Get());
				PolicierS->FindComponentByClass<UHotPointSante>()->RecevoirDegats(2.f, VoleurS.Get());
				Voir(Corps(PolicierS.Get()) < Vie, TEXT("T119 le policier reste vulnérable pendant la récupération"));
				Passer();
				return false;
			case 22:
				if (Depuis < 1.) return false;
				PolicierC->FindComponentByClass<UHotPointATerrePack>()->ServeurDemanderPlaquage(Chez(PolicierC->GetWorld(), VoleurS.Get()), 0.);
				Passer();
				return false;
			case 23:
				if (Depuis < 1.5) return false;
				Voir(VoleurS->FindComponentByClass<UHotPointArrestation>()->EstPlaque()
					&& VoleurC->FindComponentByClass<UHotPointArrestation>()->EstPlaque(), TEXT("T119 resté à portée, plaqué sur serveur et client"));
				return true;
			default:
				return true;
			}
		}

		/** Sur la dalle d'essai (posée en l'air, dans chaque monde), à cette distance à l'est */
		static void Placer(APawn* P, float Est) { P->SetActorLocation(FVector(18000.f + Est, 8000.f, 20110.f), false, nullptr, ETeleportType::TeleportPhysics); }

		static void PoserDalle(UWorld* W)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(FVector(10000.f, 1000.f, 50.f));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(FVector(21000.f, 8000.f, 19950.f));
			A->SetRootComponent(B);
			B->RegisterComponent();
		}

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T38 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		static APawn* Chez(UWorld* W, const APawn* Lui)
		{
			const AGameStateBase* G = W->GetGameState();
			for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>())
			{
				if (PS && Lui && Lui->GetPlayerState() && PS->GetPlayerId() == Lui->GetPlayerState()->GetPlayerId()) { return PS->GetPawn(); }
			}
			return nullptr;
		}

		bool Trouver()
		{
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { Serveur = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!Serveur.IsValid() || Clients.Num() < 2) { return false; }
			const auto Pion = [](UWorld* W) { const APlayerController* PC = W->GetFirstPlayerController(); return PC ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr; };
			VoleurC = Pion(Clients[0]);
			PolicierC = Pion(Clients[1]);
			VoleurS = Chez(Serveur.Get(), VoleurC.Get());
			PolicierS = Chez(Serveur.Get(), PolicierC.Get());
			return VoleurS.IsValid() && PolicierS.IsValid() && AHotPointEtatJoueur::De(VoleurS.Get()) && AHotPointEtatJoueur::De(PolicierS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		float Vie = 0.f;
		int32 Bavures = 0;
		bool bAverti = false, bVuPlaquage = false;
		float GesteVu = 0.f;
		FVector MainsRepos[2];
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT38Regles, "HotPoint.T38.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT38Regles::RunTest(const FString&)
{
	using namespace HotPointContact;
	TestEqual(TEXT("Data/Contact.csv : huit objets"), Lignes().Num(), 8);
	for (const FLigne& L : Lignes())
	{
		FHotPointLigneSacObjet Objet;
		TestTrue(L.Nom.ToString() + TEXT(" : tient dans un sac"), HotPointSacTables::Objet(L.Nom, Objet));
		TestTrue(L.Nom.ToString() + TEXT(" : fait quelque chose"), L.Degats > 0.f || L.EtourdiS > 0.f || L.AveugleS > 0.f);
		TestTrue(L.Nom.ToString() + TEXT(" : personne ne reste sans défense plus de 4 s"), L.EtourdiS <= 4.f && L.AveugleS <= 4.f);
		TestTrue(L.Nom.ToString() + TEXT(" : un objet non létal ne blesse pas"), !L.bNonLetal || L.Degats <= 0.f);
		TestTrue(L.Nom.ToString() + TEXT(" : son geste finit avant le coup suivant"), L.GesteS < L.CadenceS);
	}
	// la pose vue par les yeux et les gestes que voient les autres (chargés par leur chemin : une faute de frappe les rendrait muets)
	for (const TCHAR* Anim : { TEXT("/Game/Characters/Mannequins/Anims/Pistol/MF_Pistol_Idle_ADS.MF_Pistol_Idle_ADS"),
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"),
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02") })
	{
		TestNotNull(Anim, LoadObject<UAnimSequence>(nullptr, Anim));
	}
	// les chiffres du catalogue (GDD 03) et ceux du jeu sont les mêmes
	TArray<TMap<FString, FString>> Chiffres;
	HotPointUI::LireCsv(TEXT("Data/Catalogue/Chiffres.csv"), Chiffres);
	for (const TMap<FString, FString>& C : Chiffres)
	{
		const FLigne* L = Trouver(FName(*HotPointUI::Chaine(C, TEXT("objet"))));
		const FString Cle = HotPointUI::Chaine(C, TEXT("cle"));
		const float V = HotPointUI::Nombre(C, TEXT("valeur"));
		if (!L) { continue; }
		if (Cle == TEXT("degats")) { TestEqual(L->Nom.ToString() + TEXT(" : dégâts"), L->Degats, V); }
		if (Cle == TEXT("portee_m")) { TestEqual(L->Nom.ToString() + TEXT(" : portée"), L->PorteeCm, V * 100.f, 0.1f); }
		if (Cle == TEXT("cadence_par_s")) { TestEqual(L->Nom.ToString() + TEXT(" : cadence"), 1.f / L->CadenceS, V, 0.02f); }
		if (Cle == TEXT("paralyse_s") || Cle == TEXT("etourdi_s")) { TestEqual(L->Nom.ToString() + TEXT(" : étourdit"), L->EtourdiS, V); }
		if (Cle == TEXT("charges")) { TestEqual(L->Nom.ToString() + TEXT(" : charges"), L->Charges, FMath::RoundToInt32(V)); }
	}
	const FVector Oeil(0, 0, 160), Est(1, 0, 0);
	TestTrue(TEXT("collé à lui"), Devant(Oeil, Est, FVector(60, 0, 90), 34.f, 88.f, 150.f, 45.f));
	TestTrue(TEXT("à portée, un peu de côté"), Devant(Oeil, Est, FVector(120, 90, 90), 34.f, 88.f, 150.f, 45.f));
	TestFalse(TEXT("trop loin"), Devant(Oeil, Est, FVector(250, 0, 90), 34.f, 88.f, 150.f, 45.f));
	TestFalse(TEXT("dans son dos"), Devant(Oeil, Est, FVector(-80, 0, 90), 34.f, 88.f, 150.f, 45.f));
	TestTrue(TEXT("taser à 5 m, bien visé"), Devant(Oeil, Est, FVector(500, 60, 90), 34.f, 88.f, 600.f, 12.f));
	TestFalse(TEXT("taser à 5 m, mal visé"), Devant(Oeil, Est, FVector(500, 260, 90), 34.f, 88.f, 600.f, 12.f));
	HotPointProcedure::FCas Cas;
	Cas.bNonLetal = Cas.bRecherche = true;
	TestTrue(TEXT("police : non létal sur un recherché : permis sans sommation"), HotPointProcedure::Juger(Cas).IsNone());
	Cas.bMenotte = true;
	TestEqual(TEXT("police : même non létal, jamais sur un menotté"), HotPointProcedure::Juger(Cas), FName(TEXT("BAVURE_GRAVE")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT38Reseau, "HotPoint.T38.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT38Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointModeFPS::StaticClass();

	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client); // serveur dédié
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
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT38::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
