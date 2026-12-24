// Essai 05.3 et 05.5 « notre sac sur le joueur du pack, tenu par le serveur » (04/12, fiche TASKS/PRODUCTION-AAA/05_voleur-economie.md (m)) :
// HotPoint.L02.Sac. Monde fabriqué par le code (sans carte, sans réseau) ; le porteur est un ACharacter (comme le joueur du pack), pas
// l'ancien personnage.
//   (1) le pont : le sac posé sur le porteur reçoit le kit de son camp, complété sans double ; les soins de départ vont DANS le sac et
//       les soins le lisent (plus de réserve à part) ;
//   (2) le sac : 4 paliers de charge, facteurs de vitesse, ni course ni saut au palier très lourd, 200 $ invisible et 201 $ visible ;
//       poser refusé sans butin, refusé trop tôt (tricheur qui répète), réussi avec du butin ;
//   (3) le pas borné à la fin de chaque pas (la base réécrit sa vitesse) : course au palier lourd → 75 %.
//   (4) 02.22 : arrêté, tout est saisi (100 %), la poche sûre part au joueur (le réseau `perte` prouve son retour).
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 %, tricheur) est le déroulé `sac` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointJoueurPack.h"
#include "Prison/HotPointSoins.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAuSol.h"
#include "Sac/HotPointSacTables.h"
#include "Weapons/HotPointSante.h"

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02SacTest, FHotPointTR1Test, "HotPoint.L02.Sac", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL02SacTest::RunTest(const FString& Parameters)
{
	HotPointTR1::FMonde Banc(TEXT("L02_Sac"));
	if (!TestNotNull(TEXT("monde"), Banc.Monde))
	{
		return false;
	}
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (AStaticMeshActor* Sol = Banc.Monde->SpawnActor<AStaticMeshActor>(FVector(0.f, 0.f, -50.f), FRotator::ZeroRotator); Sol && Cube)
	{
		Sol->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		Sol->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Sol->SetActorScale3D(FVector(100.f, 100.f, 1.f));
		Sol->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	}
	ACharacter* Corps = Banc.Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)));
	AHotPointEtatJoueur* Etat = Banc.Monde->SpawnActor<AHotPointEtatJoueur>();
	if (!TestNotNull(TEXT("porteur"), Corps) || !TestNotNull(TEXT("état du joueur"), Etat))
	{
		return false;
	}
	Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
	Corps->SetPlayerState(Etat);
	Corps->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	UHotPointSante* Sante = NewObject<UHotPointSante>(Corps, TEXT("HotPointSante"));
	Corps->AddInstanceComponent(Sante);
	Sante->RegisterComponent();
	// comme la boucle du serveur du joueur du pack : le sac, puis les soins, puis le kit et les soins de départ
	UHotPointSac* Sac = NewObject<UHotPointSac>(Corps, TEXT("HotPointSac"));
	Corps->AddInstanceComponent(Sac);
	Sac->RegisterComponent();
	UHotPointSoins* Soins = NewObject<UHotPointSoins>(Corps, TEXT("HotPointSoins"));
	Corps->AddInstanceComponent(Soins);
	Soins->RegisterComponent();
	Sac->ServeurRedonnerKit();
	Sac->ServeurRedonnerKit();
	Soins->ServeurRemplirReserve(EHotPointEquipe::Bandit);
	Soins->ServeurRemplirReserve(EHotPointEquipe::Bandit);

	// (1) le pont
	TestEqual(TEXT("le sac est celui du porteur"), UHotPointSac::De(Corps), Sac);
	TestEqual(TEXT("kit voleur : 1 jeu de crochets (complété, pas doublé)"), Sac->GetContenu().Combien(TEXT("CROCHETS_1")), 1);
	TestEqual(TEXT("soins de départ dans le sac : 2 pansements (SoinsDepart.csv, pas doublés)"), Sac->GetContenu().Combien(TEXT("PANSEMENT")), 2);
	TestEqual(TEXT("soins de départ dans le sac : 1 auto-injecteur"), Sac->GetContenu().Combien(TEXT("AUTOINJECTEUR")), 1);
	TestFalse(TEXT("les soins lisent le sac (plus de réserve à part)"), Soins->UtiliseReserve());
	TestEqual(TEXT("les soins comptent ce que le sac tient"), Soins->Combien(TEXT("PANSEMENT")), 2);
	Sac->ServeurRetirer(TEXT("PANSEMENT"), 1);
	TestEqual(TEXT("un pansement retiré du sac : les soins en voient 1"), Soins->Combien(TEXT("PANSEMENT")), 1);
	Soins->ServeurRemplirReserve(EHotPointEquipe::Bandit);
	TestEqual(TEXT("réapparition : complété jusqu'à 2"), Sac->GetContenu().Combien(TEXT("PANSEMENT")), 2);

	// (2) charge et butin visible
	TestEqual(TEXT("kit seul : palier léger"), Sac->GetPalier(), static_cast<int32>(HotPointSacPalier::Leger));
	TestTrue(TEXT("poser sans butin : refusé"), Sac->ServeurPoser(false) == nullptr);
	Sac->AjouterArgent(200, true);
	TestEqual(TEXT("200 $ : sac invisible (pas recherché)"), static_cast<int32>(Sac->GetTailleButin()), 0);
	Sac->AjouterArgent(1, true);
	TestTrue(TEXT("201 $ : sac visible (recherché)"), Sac->GetTailleButin() > 0);
	Sac->AjouterArgent(2799, true);
	TestEqual(TEXT("3 000 $ + kit (3,6) : palier moyen"), Sac->GetPalier(), static_cast<int32>(HotPointSacPalier::Moyen));
	TestEqual(TEXT("moyen : course × 0,88"), Sac->FacteurVitesse(true), HotPointSacTables::Reglages().course_moyen, 0.001f);
	Sac->RecevoirObjet(TEXT("LINGOT"), 1, 500);
	TestEqual(TEXT("+ 1 lingot (7,6) : toujours moyen"), Sac->GetPalier(), static_cast<int32>(HotPointSacPalier::Moyen));
	Sac->RecevoirObjet(TEXT("LINGOT"), 1, 500);
	TestEqual(TEXT("+ 2 lingots (11,6) : lourd"), Sac->GetPalier(), static_cast<int32>(HotPointSacPalier::Lourd));
	TestEqual(TEXT("lourd : marche × 0,92"), Sac->FacteurVitesse(false), HotPointSacTables::Reglages().marche_lourd, 0.001f);
	TestEqual(TEXT("lourd : course × 0,75"), Sac->FacteurVitesse(true), HotPointSacTables::Reglages().course_lourd, 0.001f);
	TestTrue(TEXT("lourd : la course reste permise"), UHotPointPackJoueur::PeutCourir(Corps));

	// (3) le pas borné : course (700 cm/s) au palier lourd, un pas de 0,1 s qui a parcouru 70 cm → 52,5 cm
	Sac->TickComponent(0.01f, LEVELTICK_All, nullptr);
	UCharacterMovementComponent* Mouvement = Corps->GetCharacterMovement();
	Mouvement->MaxWalkSpeed = 700.f;
	const FVector Avant = Corps->GetActorLocation();
	Corps->SetActorLocation(Avant + FVector(70.f, 0.f, 0.f));
	Mouvement->Velocity = FVector(700.f, 0.f, 0.f);
	Corps->OnCharacterMovementUpdated.Broadcast(0.1f, Avant, FVector(700.f, 0.f, 0.f));
	const float Parcouru = static_cast<float>(FVector::Dist2D(Corps->GetActorLocation(), Avant));
	AddInfo(FString::Printf(TEXT("pas borné : %.1f cm parcourus (attendu 52,5), vitesse %.0f cm/s, %d pas bornés"), Parcouru, Mouvement->Velocity.Size2D(), Sac->GetPasBornes()));
	TestEqual(TEXT("lourd, en course : le pas ramené à 75 % (52,5 cm)"), Parcouru, 52.5f, 0.5f);
	TestEqual(TEXT("lourd, en course : la vitesse ramenée à 525 cm/s"), static_cast<float>(Mouvement->Velocity.Size2D()), 525.f, 0.5f);

	Sac->RecevoirObjet(TEXT("LINGOT"), 1, 500);
	Sac->RecevoirObjet(TEXT("LINGOT"), 1, 500);
	TestEqual(TEXT("+ 4 lingots (19,6) : très lourd"), Sac->GetPalier(), static_cast<int32>(HotPointSacPalier::TresLourd));
	TestFalse(TEXT("très lourd : ni course"), UHotPointPackJoueur::PeutCourir(Corps));
	Sac->TickComponent(0.01f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("très lourd : ni saut"), Mouvement->IsJumpAllowed());

	// poser : réussi avec du butin ; le tricheur qui redemande aussitôt est refusé (trop tôt)
	AHotPointSacAuSol* Pose = Sac->ServeurPoser(false);
	TestNotNull(TEXT("poser avec du butin : un sac au sol"), Pose);
	TestEqual(TEXT("posé : plus de butin sur lui"), static_cast<int32>(Sac->GetTailleButin()), 0);
	Sac->AjouterArgent(500, true);
	TestTrue(TEXT("tricheur : reposer aussitôt est refusé"), Sac->ServeurPoser(false) == nullptr);
	TestEqual(TEXT("le kit reste sur lui (G ne lâche que le butin)"), Sac->GetContenu().Combien(TEXT("CROCHETS_1")), 1);
	Sac->TickComponent(0.01f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("butin posé : le saut revient"), Mouvement->IsJumpAllowed());

	// 02.22 (04/12, M1) : arrestation confirmée : 100 % saisi (butin ET kit) avec la part que la prison donne (Arrestation.csv)
	Sac->ServeurChargerEquipement({ TEXT("CROCHETS_1"), TEXT("PANSEMENT") }, TEXT("CARTE_BANCAIRE"));
	Sac->AjouterArgent(900, true);
	const int32 Saisi = Sac->ServeurArrestationConfirmee(1.f);
	TestEqual(TEXT("arrêté : 900 $ saisis (100 %)"), Saisi, 900);
	TestEqual(TEXT("arrêté : plus d'argent sur lui"), Sac->GetContenu().Argent, 0);
	TestEqual(TEXT("arrêté : kit saisi aussi (tout ce qu'il porte)"), Sac->GetContenu().Combien(TEXT("CROCHETS_1")) + Sac->GetContenu().Combien(TEXT("PANSEMENT")), 0);
	return true;
}

#endif
