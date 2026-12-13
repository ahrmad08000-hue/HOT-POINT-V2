// Essai 02.6 à 02.9 « à terre, relever, abandonner, mort » (30/11 soir, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md) :
// HotPoint.L02.ATerre. Monde de jeu fabriqué par le code (sans carte, sans réseau : NM_Standalone décide comme un serveur).
//   (1) les règles pures : VerifierReleve, VerifierAbandon, VitesseRamper, la table Data/ATerre.csv ;
//   (2) la santé : un geste commencé avant la fin du compteur va au bout (la mort attend, puis tombe à la coupure) ; l'abandon ;
//   (3) le monde : deux voleurs et un policier (santé, gestes, composant à terre) : à terre → vitesse bornée (figé pendant la chute),
//       relève refusée à l'ennemi et de trop loin, coupée à la touche lâchée et par un coup, réussie à 5 s (50 de santé, borne retirée) ;
//       abandon refusé trop tôt et près d'un policier, permis loin, mort tout de suite (cause « abandon »).
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 % de pertes, tricheur) est le déroulé `aterre` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointATerrePack.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointLigneArrestation.h"
#include "Prison/HotPointTableArrestation.h"
#include "Weapons/HotPointSante.h"

namespace HotPointL02ATerre
{
	struct FPerso
	{
		ACharacter* Corps = nullptr;
		UHotPointSante* Sante = nullptr;
		UHotPointBlessure* Blessure = nullptr;
		UHotPointATerrePack* ATerre = nullptr;
	};

	struct FBanc : public HotPointTR1::FMonde
	{
		FBanc() : HotPointTR1::FMonde(TEXT("L02_ATerre"))
		{
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			AStaticMeshActor* Sol = Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator);
			if (Sol && Cube)
			{
				Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
				Sol->SetActorScale3D(FVector(100.f, 100.f, 1.f));
				Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			}
		}

		FPerso Perso(EHotPointEquipe Camp, const FVector& Ou)
		{
			FPerso P;
			P.Corps = Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(Ou));
			AHotPointEtatJoueur* Etat = Monde->SpawnActor<AHotPointEtatJoueur>();
			if (!P.Corps || !Etat)
			{
				return P;
			}
			Etat->ServeurDefinirEquipe(Camp);
			P.Corps->SetPlayerState(Etat);
			P.Corps->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			P.Corps->GetCharacterMovement()->MaxWalkSpeed = 350.f;
			P.Sante = NewObject<UHotPointSante>(P.Corps, TEXT("HotPointSante"));
			P.Corps->AddInstanceComponent(P.Sante);
			P.Sante->RegisterComponent();
			P.Sante->ServeurDefinirAgonie(true);
			P.Blessure = NewObject<UHotPointBlessure>(P.Corps, TEXT("HotPointBlessure"));
			P.Corps->AddInstanceComponent(P.Blessure);
			P.Blessure->RegisterComponent();
			P.Blessure->ServeurDefinirCorpsSepare(true);
			P.ATerre = NewObject<UHotPointATerrePack>(P.Corps, TEXT("HotPointATerre"));
			P.Corps->AddInstanceComponent(P.ATerre);
			P.ATerre->RegisterComponent();
			return P;
		}

		/** Le temps du monde avance (l'heure de la mise à terre, la chute) et ses minuteries (le compteur) */
		void Avancer(float Secondes, float Pas = 0.25f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				const float D = FMath::Min(Pas, Secondes - T);
				Monde->TimeSeconds += D;
				++GFrameCounter;
				Monde->GetTimerManager().Tick(D);
			}
		}
	};

	/** Le réglage d'essai de l'agonie, remis comme avant à la fin */
	struct FAgonie
	{
		IConsoleVariable* Var = nullptr;
		float Avant = -1.f;
		explicit FAgonie(float S)
		{
			Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"));
			if (Var)
			{
				Avant = Var->GetFloat();
				Var->Set(S, ECVF_SetByCode);
			}
		}
		~FAgonie()
		{
			if (Var)
			{
				Var->Set(Avant, ECVF_SetByCode);
			}
		}
	};

	FHotPointCasReleve RelevePermise()
	{
		FHotPointCasReleve C;
		C.CampSauveur = EHotPointEquipe::Bandit;
		C.bCible = true;
		C.CampCible = EHotPointEquipe::Bandit;
		C.bCibleATerre = true;
		C.DistanceCm = 120.f;
		return C;
	}

	FHotPointCasAbandon AbandonPermis()
	{
		FHotPointCasAbandon C;
		C.Camp = EHotPointEquipe::Bandit;
		C.bATerre = true;
		C.DepuisS = 25.f;
		C.PolicierLePlusProcheM = 40.f;
		return C;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02ATerreTest, FHotPointTR1Test, "HotPoint.L02.ATerre", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL02ATerreTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02ATerre;
	const FHotPointLigneATerre& L = UHotPointATerrePack::Ligne();
	const float M = L.ReleveMargeReseauCm;

	// ---- (1) les règles ----
	TestEqual(TEXT("table : relève à 200 cm"), L.RelevePorteeCm, 200.f);
	TestEqual(TEXT("table : abandon tenu 3 s"), L.AbandonMaintienS, 3.f);
	TestEqual(TEXT("table : voleur après 20 s"), L.AbandonApresVoleurS, 20.f);
	TestEqual(TEXT("table : policier après 10 s"), L.AbandonApresPoliceS, 10.f);
	TestEqual(TEXT("table : force proche 15 m"), L.AbandonForceProcheM, 15.f);
	FHotPointLigneArrestation LA;
	TestTrue(TEXT("Arrestation.csv se lit"), HotPointTableArrestation::Trouver(HotPointTableArrestation::VersionParDefaut(), LA));

	TestTrue(TEXT("relève : cas permis"), UHotPointATerrePack::VerifierReleve(RelevePermise(), L, M).IsEmpty());
	{ FHotPointCasReleve C = RelevePermise(); C.CampCible = EHotPointEquipe::Police; TestTrue(TEXT("relève d'un ennemi : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("meme camp"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.CampSauveur = EHotPointEquipe::Aucune; C.CampCible = EHotPointEquipe::Aucune; TestFalse(TEXT("sans camp : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).IsEmpty()); }
	{ FHotPointCasReleve C = RelevePermise(); C.bCibleATerre = false; TestTrue(TEXT("cible debout : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("pas a terre"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.bCibleMorte = true; TestTrue(TEXT("cible morte : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("morte"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.bSauveurATerre = true; TestTrue(TEXT("sauveteur à terre : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("sauveteur est a terre"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.bSauveurEnVoiture = true; TestFalse(TEXT("sauveteur en voiture : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).IsEmpty()); }
	{ FHotPointCasReleve C = RelevePermise(); C.bCibleTenueParUnAutre = true; TestTrue(TEXT("déjà tenue par un autre : refusée"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("deja"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.DistanceCm = 299.f; TestTrue(TEXT("299 cm avec la marge du serveur : permise"), UHotPointATerrePack::VerifierReleve(C, L, M).IsEmpty()); }
	{ FHotPointCasReleve C = RelevePermise(); C.DistanceCm = 301.f; TestTrue(TEXT("301 cm : trop loin"), UHotPointATerrePack::VerifierReleve(C, L, M).Contains(TEXT("trop loin"))); }
	{ FHotPointCasReleve C = RelevePermise(); C.DistanceCm = 201.f; TestFalse(TEXT("201 cm sans marge (chez le joueur) : pas d'invite"), UHotPointATerrePack::VerifierReleve(C, L, 0.f).IsEmpty()); }

	TestTrue(TEXT("abandon : cas permis"), UHotPointATerrePack::VerifierAbandon(AbandonPermis(), L).IsEmpty());
	{ FHotPointCasAbandon C = AbandonPermis(); C.DepuisS = 19.f; TestTrue(TEXT("voleur à 19 s : trop tôt"), UHotPointATerrePack::VerifierAbandon(C, L).Contains(TEXT("trop tot"))); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.PolicierLePlusProcheM = 14.f; TestTrue(TEXT("policier à 14 m : refusé"), UHotPointATerrePack::VerifierAbandon(C, L).Contains(TEXT("policier"))); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.PolicierLePlusProcheM = 16.f; TestTrue(TEXT("policier à 16 m : permis"), UHotPointATerrePack::VerifierAbandon(C, L).IsEmpty()); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.Camp = EHotPointEquipe::Police; C.DepuisS = 11.f; C.PolicierLePlusProcheM = 2.f; TestTrue(TEXT("policier à terre après 11 s : permis"), UHotPointATerrePack::VerifierAbandon(C, L).IsEmpty()); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.Camp = EHotPointEquipe::Police; C.DepuisS = 9.f; TestTrue(TEXT("policier à 9 s : trop tôt"), UHotPointATerrePack::VerifierAbandon(C, L).Contains(TEXT("trop tot"))); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.bTenu = true; TestFalse(TEXT("pendant une relève : refusé"), UHotPointATerrePack::VerifierAbandon(C, L).IsEmpty()); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.bATerre = false; TestFalse(TEXT("debout : refusé"), UHotPointATerrePack::VerifierAbandon(C, L).IsEmpty()); }
	{ FHotPointCasAbandon C = AbandonPermis(); C.bMort = true; TestFalse(TEXT("mort : refusé"), UHotPointATerrePack::VerifierAbandon(C, L).IsEmpty()); }

	TestEqual(TEXT("ramper sur le ventre : 30 cm/s"), UHotPointATerrePack::VitesseRamper(false, false, LA.blesse_ventre_cm_s, LA.blesse_dos_cm_s), 30.f);
	TestEqual(TEXT("ramper sur le dos : 45 cm/s"), UHotPointATerrePack::VitesseRamper(false, true, LA.blesse_ventre_cm_s, LA.blesse_dos_cm_s), 45.f);
	TestEqual(TEXT("figé (chute, tenu, relevé) : 0"), UHotPointATerrePack::VitesseRamper(true, true, LA.blesse_ventre_cm_s, LA.blesse_dos_cm_s), 0.f);

	FAgonie Agonie(30.f);
	{
		// ---- (2) le monde : à terre, ramper, relève ----
		FBanc B;
		FPerso V = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 100.f));
		FPerso A = B.Perso(EHotPointEquipe::Bandit, FVector(150.f, 0.f, 100.f));
		FPerso P = B.Perso(EHotPointEquipe::Police, FVector(0.f, 150.f, 100.f));
		if (!TestTrue(TEXT("trois personnages"), V.ATerre && A.ATerre && P.ATerre))
		{
			return false;
		}
		B.Avancer(1.f);
		V.ATerre->BornerVitesse();
		TestEqual(TEXT("debout : aucune borne"), UHotPointATerrePack::BorneDe(V.Corps), -1.f);
		TestEqual(TEXT("debout : vitesse de la base intacte"), V.Corps->GetCharacterMovement()->MaxWalkSpeed, 350.f);

		V.Sante->RecevoirDegats(500.f, nullptr);
		TestTrue(TEXT("à terre"), V.Sante->EstATerre());
		TestTrue(TEXT("début de la mise à terre connu"), V.Sante->GetDebutATerre() > 0.0);
		V.Blessure->ServeurChute(nullptr);
		V.ATerre->BornerVitesse();
		TestEqual(TEXT("pendant la chute : figé (0)"), V.Corps->GetCharacterMovement()->MaxWalkSpeed, 0.f);
		B.Avancer(1.f);
		V.ATerre->BornerVitesse();
		TestEqual(TEXT("après la chute, sur le ventre : 30 cm/s"), V.Corps->GetCharacterMovement()->MaxWalkSpeed, 30.f);
		TestEqual(TEXT("borne lue par la sonde"), UHotPointATerrePack::BorneDe(V.Corps), 30.f);
		TestEqual(TEXT("le déplacement n'est pas coupé (il rampe)"), static_cast<int32>(V.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_Walking));

		// relève : refusée à l'ennemi, de trop loin ; coupée à la touche lâchée ; coupée par un coup ; réussie
		TestFalse(TEXT("le policier ne relève pas un voleur"), P.ATerre->ServeurDemarrerReleve(V.Corps));
		A.Corps->SetActorLocation(FVector(400.f, 0.f, 100.f));
		TestFalse(TEXT("l'allié à 4 m : trop loin"), A.ATerre->ServeurDemarrerReleve(V.Corps));
		A.Corps->SetActorLocation(FVector(150.f, 0.f, 100.f));
		TestTrue(TEXT("l'allié à 1,5 m : relève commencée"), A.ATerre->ServeurDemarrerReleve(V.Corps));
		TestEqual(TEXT("un geste en cours sur le corps"), V.Sante->GetNbGestesEnCours(), 1);
		TestTrue(TEXT("le corps est tenu (il ne rampe plus)"), V.Blessure->EstTenu());
		V.ATerre->BornerVitesse();
		TestEqual(TEXT("tenu : figé"), V.Corps->GetCharacterMovement()->MaxWalkSpeed, 0.f);
		TestTrue(TEXT("pendant la relève, le policier ne peut pas en commencer une"), !P.ATerre->ServeurDemarrerReleve(V.Corps));
		A.ATerre->ServeurAvancer(2.f);
		TestTrue(TEXT("2 s : toujours à terre"), V.Sante->EstATerre());
		A.ATerre->ServeurCouperReleve(TEXT("touche relachee"));
		TestEqual(TEXT("touche lâchée : coupée"), A.ATerre->NbRelevesCoupees, 1);
		TestEqual(TEXT("coupée : plus de geste en cours"), V.Sante->GetNbGestesEnCours(), 0);
		TestFalse(TEXT("coupée : plus tenu"), V.Blessure->EstTenu());

		TestTrue(TEXT("de nouveau"), A.ATerre->ServeurDemarrerReleve(V.Corps));
		A.ATerre->ServeurAvancer(1.f);
		A.Sante->RecevoirDegats(10.f, P.Corps);
		A.ATerre->ServeurAvancer(0.1f);
		TestEqual(TEXT("sauveteur touché : coupée"), A.ATerre->NbRelevesCoupees, 2);

		TestTrue(TEXT("troisième fois"), A.ATerre->ServeurDemarrerReleve(V.Corps));
		for (int32 I = 0; I < 21; ++I)
		{
			A.ATerre->ServeurAvancer(0.25f);
		}
		TestEqual(TEXT("5 s : relève réussie"), A.ATerre->NbRelevesReussies, 1);
		TestFalse(TEXT("relevé : debout"), V.Sante->EstATerre());
		TestEqual(TEXT("relevé : 50 de santé"), V.Sante->GetSante(), 50.f);
		TestFalse(TEXT("relevé : plus tenu"), V.Blessure->EstTenu());
		V.ATerre->BornerVitesse();
		TestEqual(TEXT("relevé : borne retirée, vitesse de la base rendue"), V.Corps->GetCharacterMovement()->MaxWalkSpeed, 350.f);
	}
	{
		// ---- (3) le compteur ne s'arrête pas, mais un geste commencé va au bout ----
		FAgonie Courte(2.f);
		FBanc B;
		FPerso V = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 100.f));
		FPerso A = B.Perso(EHotPointEquipe::Bandit, FVector(150.f, 0.f, 100.f));
		int32 Morts = 0;
		V.Sante->OnMort.AddLambda([&Morts](UHotPointSante*, AActor*) { ++Morts; });
		V.Sante->RecevoirDegats(500.f, nullptr);
		B.Avancer(1.f);
		TestTrue(TEXT("relève commencée à 1 s de la fin"), A.ATerre->ServeurDemarrerReleve(V.Corps));
		B.Avancer(1.5f);
		TestEqual(TEXT("compteur écoulé pendant le geste : pas encore mort"), Morts, 0);
		TestTrue(TEXT("la mort attend la fin du geste"), V.Sante->EstMortDifferee());
		A.ATerre->ServeurCouperReleve(TEXT("essai"));
		TestEqual(TEXT("geste coupé : la mort tombe aussitôt"), Morts, 1);
		TestTrue(TEXT("mort"), V.Sante->EstMort());

		// la même chose, mais le geste va au bout : il est relevé
		FPerso V2 = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 300.f, 100.f));
		A.Corps->SetActorLocation(FVector(150.f, 300.f, 100.f));
		V2.Sante->RecevoirDegats(500.f, nullptr);
		B.Avancer(1.f);
		TestTrue(TEXT("2e corps : relève commencée"), A.ATerre->ServeurDemarrerReleve(V2.Corps));
		B.Avancer(1.5f);
		for (int32 I = 0; I < 21; ++I)
		{
			A.ATerre->ServeurAvancer(0.25f);
		}
		TestFalse(TEXT("geste allé au bout après la fin du compteur : relevé, pas mort"), V2.Sante->EstMort() || V2.Sante->EstATerre());
	}
	{
		// ---- (4) abandonner ----
		FBanc B;
		FPerso V = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 100.f));
		FPerso P = B.Perso(EHotPointEquipe::Police, FVector(500.f, 0.f, 100.f));
		V.Sante->RecevoirDegats(500.f, nullptr);
		B.Avancer(5.f);
		TestFalse(TEXT("5 s à terre : abandon refusé (trop tôt)"), V.ATerre->ServeurDemarrerAbandon());
		B.Avancer(20.f);
		FString Raison;
		TestFalse(TEXT("25 s, policier à 5 m : refusé"), V.ATerre->ServeurDemarrerAbandon(&Raison));
		TestTrue(TEXT("raison : le policier"), Raison.Contains(TEXT("policier")));
		P.Corps->SetActorLocation(FVector(2000.f, 0.f, 100.f));
		TestTrue(TEXT("policier à 20 m : abandon commencé"), V.ATerre->ServeurDemarrerAbandon());
		V.ATerre->ServeurAvancer(1.f);
		P.Corps->SetActorLocation(FVector(1000.f, 0.f, 100.f));
		V.ATerre->ServeurAvancer(0.1f);
		TestEqual(TEXT("un policier revient à 10 m : abandon coupé"), V.ATerre->NbAbandonsCoupes, 1);
		TestFalse(TEXT("coupé : pas mort"), V.Sante->EstMort());
		P.Corps->SetActorLocation(FVector(2000.f, 0.f, 100.f));
		TestTrue(TEXT("de nouveau"), V.ATerre->ServeurDemarrerAbandon());
		for (int32 I = 0; I < 13; ++I)
		{
			V.ATerre->ServeurAvancer(0.25f);
		}
		TestEqual(TEXT("3 s tenues : abandon réussi"), V.ATerre->NbAbandonsReussis, 1);
		TestTrue(TEXT("abandon : mort tout de suite"), V.Sante->EstMort());
		TestTrue(TEXT("abandon : cause lue par la vie perdue"), V.Sante->EstMortParAbandon());

		// la mort (02.9) : le corps de ce personnage meurt ; il revient, visible
		V.Blessure->ServeurMourir();
		TestTrue(TEXT("mort : le serveur le cache (corps séparé sur chaque écran)"), V.Corps->IsHidden());
		TestEqual(TEXT("mort : capsule sans collision"), static_cast<int32>(V.Corps->GetCapsuleComponent()->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::NoCollision));
		V.Blessure->ServeurRessusciter();
		V.Sante->ServeurRemettreDebout(V.Sante->GetSanteMax(), nullptr, false);
		TestFalse(TEXT("revenu : visible"), V.Corps->IsHidden());
		TestEqual(TEXT("revenu : capsule rendue"), static_cast<int32>(V.Corps->GetCapsuleComponent()->GetCollisionEnabled()), static_cast<int32>(ECollisionEnabled::QueryAndPhysics));
		TestEqual(TEXT("revenu : marche"), static_cast<int32>(V.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_Walking));
	}
	return true;
}

#endif
