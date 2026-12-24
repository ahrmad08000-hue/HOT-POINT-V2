// Essai 02.5 « prise du gilet de police » (30/11, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.5) : HotPoint.L02.Armure
// Monde de jeu fabriqué par le code (sans carte, sans réseau : NM_Standalone décide comme un serveur ; outils de l'atelier B).
//   - Data/PriseGilet.csv se lit (4 s, 200 cm, marge 100 cm, gilet de service pris, gilet de police récupéré donné) ;
//   - la règle UHotPointPriseGilet::Verifier sur chaque cas (camp, à terre, voiture, mort, gilet, distance, déjà protégé) ;
//   - un monde avec un voleur et un policier, nos composants (santé en agonie, armure, prise) : refus sur un policier debout, refus pour un
//     policier, refus de trop loin ; prise coupée par la touche relâchée, par un coup reçu, par l'éloignement ; réussite au bout de 4 s
//     comptées par le serveur : voleur GILET_POLICE_RECUP 50, policier sans gilet ; une seule prise ; gilet de service redonné à la
//     réapparition (UHotPointJoueurPackSysteme::RemettreSurPied).
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 % de pertes, policier et voleur, tricheur) : déroulé `gilet` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Equipement/HotPointArmure.h"
#include "Equipement/HotPointPriseGilet.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointJoueurPack.h"
#include "Weapons/HotPointSante.h"
#include "Sac/HotPointSac.h"

namespace HotPointL02Armure
{
	struct FPerso
	{
		ACharacter* Corps = nullptr;
		UHotPointSante* Sante = nullptr;
		UHotPointArmure* Armure = nullptr;
		UHotPointPriseGilet* Prise = nullptr;
	};

	struct FBanc : public HotPointTR1::FMonde
	{
		FBanc() : HotPointTR1::FMonde(TEXT("L02_Armure"))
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
			P.Sante = NewObject<UHotPointSante>(P.Corps, TEXT("HotPointSante"));
			P.Corps->AddInstanceComponent(P.Sante);
			P.Sante->RegisterComponent();
			P.Sante->ServeurDefinirAgonie(true);
			P.Armure = NewObject<UHotPointArmure>(P.Corps, TEXT("ArmureHotPoint"));
			P.Corps->AddInstanceComponent(P.Armure);
			P.Armure->RegisterComponent();
			P.Prise = NewObject<UHotPointPriseGilet>(P.Corps, TEXT("HotPointPriseGilet"));
			P.Corps->AddInstanceComponent(P.Prise);
			P.Prise->RegisterComponent();
			return P;
		}
	};

	/** Le cas de base : tout est permis */
	FHotPointCasPriseGilet CasPermis()
	{
		FHotPointCasPriseGilet C;
		C.CampDemandeur = EHotPointEquipe::Bandit;
		C.bCible = true;
		C.CampCible = EHotPointEquipe::Police;
		C.bCibleATerre = true;
		C.GiletCible = TEXT("GILET_SERVICE");
		C.DistanceCm = 150.f;
		return C;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02ArmureTest, FHotPointTR1Test, "HotPoint.L02.Armure", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL02ArmureTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02Armure;

	// ---- (1) la table ----
	const FHotPointLignePriseGilet& L = UHotPointPriseGilet::Ligne();
	TestEqual(TEXT("table : 4 s (GAME_DESIGN §6, E maintenu 4 s)"), L.DureeS, 4.f);
	TestEqual(TEXT("table : portée 200 cm"), L.PorteeCm, 200.f);
	TestEqual(TEXT("table : marge du serveur 100 cm"), L.MargeReseauCm, 100.f);
	TestEqual(TEXT("table : gilet pris = gilet de service"), L.GiletPris, FName(TEXT("GILET_SERVICE")));
	TestEqual(TEXT("table : gilet donné = gilet de police récupéré"), L.GiletDonne, FName(TEXT("GILET_POLICE_RECUP")));
	FHotPointLigneArmure LA;
	TestTrue(TEXT("Armure.csv : gilet de police récupéré, 50, illégal"), UHotPointArmure::TrouverLigne(L.GiletDonne, LA) && LA.Armure == 50.f && LA.bIllegal);

	// ---- (2) la règle, cas par cas ----
	const float M = L.MargeReseauCm;
	TestTrue(TEXT("voleur, policier à terre avec gilet, 1,5 m : permis"), UHotPointPriseGilet::Verifier(CasPermis(), L, M).IsEmpty());
	{ FHotPointCasPriseGilet C = CasPermis(); C.CampDemandeur = EHotPointEquipe::Police; TestTrue(TEXT("un policier : refusé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("pas un voleur"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.CampDemandeur = EHotPointEquipe::Aucune; TestFalse(TEXT("sans camp : refusé"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.bDemandeurATerre = true; TestFalse(TEXT("voleur à terre : refusé"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.bDemandeurEnVoiture = true; TestFalse(TEXT("voleur en voiture : refusé"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.CampCible = EHotPointEquipe::Bandit; TestTrue(TEXT("cible voleur : refusé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("pas un policier"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.bCibleATerre = false; TestTrue(TEXT("policier debout : refusé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("pas a terre"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.bCibleMorte = true; TestTrue(TEXT("policier mort : refusé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("morte"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.GiletCible = NAME_None; TestTrue(TEXT("policier sans gilet : refusé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("gilet de service"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.bCible = false; TestFalse(TEXT("aucune cible : refusé"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.DistanceCm = 299.f; TestTrue(TEXT("2,99 m (portée + marge) : permis au serveur"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.DistanceCm = 301.f; TestTrue(TEXT("3,01 m : trop loin"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("trop loin"))); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.DistanceCm = 250.f; TestFalse(TEXT("2,5 m sans marge (chez le joueur) : pas d'invite"), UHotPointPriseGilet::Verifier(C, L, 0.f).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.ArmureDemandeur = 49.f; TestTrue(TEXT("voleur à 49 de bouclier : permis"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.ArmureDemandeur = 100.f; C.bCleUtile = true; TestTrue(TEXT("T49 : déjà protégé, mais la clé de menottes lui manque : permis"), UHotPointPriseGilet::Verifier(C, L, M).IsEmpty()); }
	{ FHotPointCasPriseGilet C = CasPermis(); C.ArmureDemandeur = 50.f; TestTrue(TEXT("voleur à 50 de bouclier : déjà protégé"), UHotPointPriseGilet::Verifier(C, L, M).Contains(TEXT("deja mieux"))); }

	// ---- (3) le monde : un voleur, un policier ----
	FBanc B;
	FPerso V = B.Perso(EHotPointEquipe::Bandit, FVector(0.f, 0.f, 100.f));
	FPerso P = B.Perso(EHotPointEquipe::Police, FVector(150.f, 0.f, 100.f));
	FPerso P2 = B.Perso(EHotPointEquipe::Police, FVector(0.f, 150.f, 100.f));
	if (!TestTrue(TEXT("trois personnages et leurs composants"), V.Prise && P.Prise && P2.Prise && V.Sante && P.Sante))
	{
		return false;
	}
	TestTrue(TEXT("policier : gilet de service"), P.Armure->ServeurEquiperGilet(L.GiletPris));
	TestEqual(TEXT("le camp se lit (sonde) : voleur 2, policier 1"), UHotPointPriseGilet::CampDe(V.Corps) * 10 + UHotPointPriseGilet::CampDe(P.Corps), 21);

	TestFalse(TEXT("policier debout : refusé"), V.Prise->ServeurDemarrer(P.Corps));
	P.Sante->RecevoirDegats(P.Armure->GetArmure() + P.Sante->GetSante() + 5.f, nullptr);
	TestTrue(TEXT("policier à terre"), P.Sante->EstATerre());
	TestEqual(TEXT("à terre : il porte encore son gilet"), UHotPointPriseGilet::NomGiletDe(P.Corps), FString(TEXT("GILET_SERVICE")));
	TestFalse(TEXT("un policier sur un policier à terre : refusé"), P2.Prise->ServeurDemarrer(P.Corps));
	TestEqual(TEXT("refus comptés"), V.Prise->GetNbRefus() + P2.Prise->GetNbRefus(), 2);

	// coupée : touche relâchée à 2 s
	TestTrue(TEXT("voleur : prise commencée"), V.Prise->ServeurDemarrer(P.Corps));
	TestTrue(TEXT("prise en cours, répliquée (cible)"), V.Prise->GetCibleEnCours() == P.Corps);
	for (int32 i = 0; i < 20; ++i) { V.Prise->ServeurAvancer(0.1f); }
	TestEqual(TEXT("2 s : avancée 0,5"), V.Prise->GetAvancement(), 0.5f, 0.01f);
	V.Prise->ServeurCouper(TEXT("touche relachee"));	// ce que fait la demande « j'arrête » (ServeurArreter) chez le serveur
	TestTrue(TEXT("touche relâchée : coupée"), V.Prise->GetCibleEnCours() == nullptr && V.Prise->GetNbCoupees() == 1);
	TestEqual(TEXT("coupée : rien donné au voleur"), UHotPointPriseGilet::NomGiletDe(V.Corps), FString());
	TestEqual(TEXT("coupée : le policier garde son gilet"), UHotPointPriseGilet::NomGiletDe(P.Corps), FString(TEXT("GILET_SERVICE")));

	// coupée : le voleur est touché
	TestTrue(TEXT("2e prise commencée"), V.Prise->ServeurDemarrer(P.Corps));
	V.Prise->ServeurAvancer(1.f);
	V.Sante->RecevoirDegats(10.f, nullptr);
	V.Prise->ServeurAvancer(0.1f);
	TestTrue(TEXT("voleur touché : coupée"), V.Prise->GetCibleEnCours() == nullptr && V.Prise->GetNbCoupees() == 2);

	// coupée : le voleur s'éloigne au-delà de portée + marge
	TestTrue(TEXT("3e prise commencée"), V.Prise->ServeurDemarrer(P.Corps));
	V.Corps->SetActorLocation(FVector(-400.f, 0.f, 100.f));
	V.Prise->ServeurAvancer(0.1f);
	TestTrue(TEXT("éloigné à 5,5 m : coupée"), V.Prise->GetCibleEnCours() == nullptr && V.Prise->GetNbCoupees() == 3);
	TestFalse(TEXT("de 5,5 m : refusée"), V.Prise->ServeurDemarrer(P.Corps));
	V.Corps->SetActorLocation(FVector(0.f, 0.f, 100.f));

	// réussie au bout de 4 s comptées par le serveur
	auto* SacV = NewObject<UHotPointSac>(V.Corps, TEXT("HotPointSac"));
	V.Corps->AddInstanceComponent(SacV);
	SacV->RegisterComponent();
	TestTrue(TEXT("4e prise commencée"), V.Prise->ServeurDemarrer(P.Corps));
	for (int32 i = 0; i < 39; ++i) { V.Prise->ServeurAvancer(0.1f); }
	TestTrue(TEXT("3,9 s : toujours en cours, rien donné"), V.Prise->GetCibleEnCours() == P.Corps && UHotPointPriseGilet::NomGiletDe(V.Corps).IsEmpty());
	V.Prise->ServeurAvancer(0.15f);
	TestEqual(TEXT("4 s : une prise réussie"), V.Prise->GetNbReussies(), 1);
	TestTrue(TEXT("T49 : la clé de menottes vient avec"), SacV->ACle(TEXT("CLE_MENOTTES")));
	TestEqual(TEXT("voleur : gilet de police récupéré"), UHotPointPriseGilet::NomGiletDe(V.Corps), FString(TEXT("GILET_POLICE_RECUP")));
	TestEqual(TEXT("voleur : bouclier 50"), V.Armure->GetArmure(), 50.f);
	TestEqual(TEXT("policier : plus de gilet"), UHotPointPriseGilet::NomGiletDe(P.Corps), FString());
	TestFalse(TEXT("plus de gilet à prendre : refusé"), V.Prise->ServeurDemarrer(P.Corps));

	// le policier retrouve un gilet neuf à sa réapparition (la boucle du serveur le redonne quand bDejaEquipeParServeur est faux)
	P.Armure->bDejaEquipeParServeur = true;
	if (UHotPointJoueurPackSysteme* Sys = B.Monde->GetSubsystem<UHotPointJoueurPackSysteme>())
	{
		Sys->RemettreSurPied(P.Corps, false);
		TestFalse(TEXT("réapparition : gilet de service à redonner"), P.Armure->bDejaEquipeParServeur);
		TestFalse(TEXT("réapparition : debout"), P.Sante->EstATerre());
	}
	else
	{
		AddError(TEXT("système du joueur de la base absent"));
	}
	return true;
}

#endif
