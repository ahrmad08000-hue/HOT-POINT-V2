// Essai 02.16 « soins sur le joueur du pack » (30/11, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.16) : HotPoint.L02.Soins
// Monde de jeu fabriqué par le code (sans carte, sans réseau : NM_Standalone décide comme un serveur ; outils de l'atelier B), avec un
// personnage qui n'est PAS l'ancien personnage et n'a pas de sac (comme le joueur du pack) : notre santé, notre armure, nos soins.
//   - la réserve remplie par Data/SoinsDepart.csv selon le camp (police 4/2/1, voleur 2/1/0) ;
//   - santé pleine : refus ; le soin qui ne gaspille rien (manque 20 : pansement ; 40 : auto-injecteur ; 70 : trousse) ;
//   - pansement : +15 au bout de 2 s comptées par le serveur, l'objet ne quitte la réserve qu'à la fin réussie ;
//   - coupé par un coup (santé ou bouclier), par la mise à terre, par H : rien rendu, rien retiré ; pas de soin à terre ;
//   - trousse : immobile pendant le soin, déplacement rendu à la fin ;
//   - réserve vide : refus.
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 % de pertes) : déroulé `soins` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Equipement/HotPointArmure.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Prison/HotPointSoins.h"
#include "Weapons/HotPointSante.h"

namespace HotPointL02Soins
{
	struct FPerso
	{
		ACharacter* Corps = nullptr;
		UHotPointSante* Sante = nullptr;
		UHotPointArmure* Armure = nullptr;
		UHotPointSoins* Soins = nullptr;
	};

	struct FBanc : public HotPointTR1::FMonde
	{
		FBanc() : HotPointTR1::FMonde(TEXT("L02_Soins"))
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

		FPerso Perso(EHotPointEquipe Camp)
		{
			FPerso P;
			P.Corps = Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)));
			AHotPointEtatJoueur* Etat = Monde->SpawnActor<AHotPointEtatJoueur>();
			if (!P.Corps || !Etat)
			{
				return P;
			}
			Etat->ServeurDefinirEquipe(Camp);
			P.Corps->SetPlayerState(Etat);
			P.Corps->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			P.Sante = NewObject<UHotPointSante>(P.Corps, TEXT("HotPointSante"));
			P.Corps->AddInstanceComponent(P.Sante);
			P.Sante->RegisterComponent();
			P.Sante->ServeurDefinirAgonie(true);
			P.Armure = NewObject<UHotPointArmure>(P.Corps, TEXT("ArmureHotPoint"));
			P.Corps->AddInstanceComponent(P.Armure);
			P.Armure->RegisterComponent();
			P.Soins = NewObject<UHotPointSoins>(P.Corps, TEXT("HotPointSoins"));
			P.Corps->AddInstanceComponent(P.Soins);
			P.Soins->RegisterComponent();
			Tous.Add(P.Soins);
			return P;
		}

		/** Le temps du serveur avance et la boucle des soins tourne (le monde d'essai ne fait pas tourner les composants seul ;
		 *  UWorld::TimeSeconds, Engine/Classes/Engine/World.h, est l'heure que lit le composant sans état de partie) */
		TArray<UHotPointSoins*> Tous;
		void Avancer(float Secondes, float Pas = 0.05f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				const float Dt = FMath::Min(Pas, Secondes - T);
				Monde->TimeSeconds += Dt;
				for (UHotPointSoins* S : Tous)
				{
					S->TickComponent(Dt, LEVELTICK_All, nullptr);
				}
			}
		}
	};

	int32 Reserve(const FPerso& P, int32 I)
	{
		return P.Soins->Combien(UHotPointSoins::SoinsDuSac()[I]);
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02SoinsTest, FHotPointTR1Test, "HotPoint.L02.Soins", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL02SoinsTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02Soins;

	FBanc B;
	FPerso V = B.Perso(EHotPointEquipe::Bandit);
	FPerso P = B.Perso(EHotPointEquipe::Police);
	if (!TestTrue(TEXT("deux personnages et leurs composants"), V.Soins && P.Soins && V.Sante && P.Sante))
	{
		return false;
	}
	TestTrue(TEXT("joueur sans sac : la réserve est utilisée"), V.Soins->UtiliseReserve());

	// ---- la réserve par camp ----
	P.Soins->ServeurRemplirReserve(EHotPointEquipe::Police);
	V.Soins->ServeurRemplirReserve(EHotPointEquipe::Bandit);
	TestEqual(TEXT("police : 4 pansements, 2 auto-injecteurs, 1 trousse"), Reserve(P, 0) * 100 + Reserve(P, 1) * 10 + Reserve(P, 2), 421);
	TestEqual(TEXT("voleur : 2 pansements, 1 auto-injecteur, 0 trousse"), Reserve(V, 0) * 100 + Reserve(V, 1) * 10 + Reserve(V, 2), 210);

	// ---- santé pleine : refus ----
	FString Raison;
	TestTrue(TEXT("santé pleine : aucun soin"), V.Soins->ChoisirSoin(&Raison).IsNone() && Raison.Contains(TEXT("pleine")));
	TestFalse(TEXT("santé pleine : refusé"), V.Soins->ServeurCommencer());

	// ---- le soin qui ne gaspille rien ----
	P.Sante->RecevoirDegats(20.f, nullptr);
	TestEqual(TEXT("manque 20 : pansement"), P.Soins->ChoisirSoin(), FName(TEXT("PANSEMENT")));
	P.Sante->RecevoirDegats(20.f, nullptr);
	TestEqual(TEXT("manque 40 : auto-injecteur"), P.Soins->ChoisirSoin(), FName(TEXT("AUTOINJECTEUR")));
	P.Sante->RecevoirDegats(30.f, nullptr);
	TestEqual(TEXT("manque 70 : trousse"), P.Soins->ChoisirSoin(), FName(TEXT("TROUSSE_SOINS")));

	// ---- pansement réussi : 2 s comptées par le serveur, +15, retiré à la fin seulement ----
	V.Sante->RecevoirDegats(20.f, nullptr);
	TestTrue(TEXT("voleur à 80 : pansement commencé"), V.Soins->ServeurCommencer() && V.Soins->GetSoinEnCours() == TEXT("PANSEMENT"));
	B.Avancer(1.5f);
	TestTrue(TEXT("1,5 s : toujours en soin, rien rendu, rien retiré"), V.Soins->EstEnSoin() && V.Sante->GetSante() == 80.f && Reserve(V, 0) == 2);
	B.Avancer(0.7f);
	TestFalse(TEXT("2,2 s : fini"), V.Soins->EstEnSoin());
	TestEqual(TEXT("+15 : santé 95"), V.Sante->GetSante(), 95.f);
	TestEqual(TEXT("un pansement de moins"), Reserve(V, 0), 1);
	TestEqual(TEXT("un soin réussi"), V.Soins->GetNbReussis(), 1);

	// ---- coupé par un coup : rien rendu, rien retiré ----
	V.Sante->RecevoirDegats(30.f, nullptr);
	TestTrue(TEXT("voleur à 65 : auto-injecteur commencé"), V.Soins->ServeurCommencer() && V.Soins->GetSoinEnCours() == TEXT("AUTOINJECTEUR"));
	B.Avancer(1.f);
	V.Sante->RecevoirDegats(5.f, nullptr);
	B.Avancer(0.1f);
	TestFalse(TEXT("touché : coupé"), V.Soins->EstEnSoin());
	B.Avancer(3.f);
	TestTrue(TEXT("coupé : santé 60, auto-injecteur gardé"), V.Sante->GetSante() == 60.f && Reserve(V, 1) == 1);

	// ---- coupé par un coup sur le gilet seul ----
	V.Armure->ServeurEquiperGilet(TEXT("GILET_CIVIL_1"));
	TestTrue(TEXT("avec gilet : auto-injecteur commencé"), V.Soins->ServeurCommencer());
	B.Avancer(0.5f);
	V.Sante->RecevoirDegats(5.f, nullptr);
	B.Avancer(0.1f);
	TestTrue(TEXT("balle prise par le gilet seul : coupé, santé inchangée"), !V.Soins->EstEnSoin() && V.Sante->GetSante() == 60.f);

	// ---- H de nouveau : arrêté ----
	TestTrue(TEXT("recommencé"), V.Soins->ServeurCommencer());
	V.Soins->ServeurArreter(TEXT("ARRET"));
	TestFalse(TEXT("H : arrêté"), V.Soins->EstEnSoin());

	// ---- trousse : immobile, puis rendu ----
	TestTrue(TEXT("policier à 30 : trousse commencée"), P.Soins->ServeurCommencer() && P.Soins->GetSoinEnCours() == TEXT("TROUSSE_SOINS"));
	B.Avancer(0.2f);
	TestEqual(TEXT("trousse : déplacement coupé"), static_cast<int32>(P.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_None));
	B.Avancer(8.f);
	TestTrue(TEXT("8 s : +60, santé 90"), !P.Soins->EstEnSoin() && P.Sante->GetSante() == 90.f && Reserve(P, 2) == 0);
	TestEqual(TEXT("trousse finie : déplacement rendu (marche)"), static_cast<int32>(P.Corps->GetCharacterMovement()->MovementMode.GetValue()), static_cast<int32>(MOVE_Walking));

	// ---- à terre : coupé, et aucun soin ----
	TestTrue(TEXT("voleur : pansement commencé"), V.Soins->ServeurCommencer());
	V.Sante->RecevoirDegats(500.f, nullptr, true);
	B.Avancer(0.1f);
	TestTrue(TEXT("à terre : coupé"), V.Sante->EstATerre() && !V.Soins->EstEnSoin());
	TestFalse(TEXT("à terre : refusé"), V.Soins->ServeurCommencer());

	// ---- réserve vide : refus ----
	P.Soins->ServeurDefinirReserve(0, 0, 0);
	TestFalse(TEXT("réserve vide : refusé"), P.Soins->ServeurCommencer());
	return true;
}

#endif
