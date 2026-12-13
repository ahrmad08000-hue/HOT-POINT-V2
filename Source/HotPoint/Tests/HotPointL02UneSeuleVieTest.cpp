// Essai 02.2 « une seule vie » (30/11, fiche TASKS/PRODUCTION-AAA/02_combat-arrestation.md, section 02.2) : HotPoint.L02.UneSeuleVie
// Monde de jeu fabriqué par le code (sans carte, sans réseau : NM_Standalone décide comme un serveur ; outils de l'atelier B).
//   - la règle « jamais de quoi tuer la base » (FHotPointVieCommune::DegatsSansTuer) sur des cas chiffrés ;
//   - le mode agonie de notre santé (UHotPointSante::ServeurDefinirAgonie, celui du joueur de la base) : à 0 → à terre, pas mort,
//     déplacement NON coupé (02.6, 30/11 soir : il rampe, borné par Player/HotPointATerrePack), pas de relève seule ; au bout du délai →
//     mort une seule fois, intouchable, pas relevable ; remis debout → santé pleine, marche ; deux cycles de suite ;
//   - hors partie : la mort remet le joueur debout au bout de `retour_hors_partie_s` (Data/ATerre.csv, 5 s : 02.9, le corps se voit tomber)
//     (UHotPointJoueurPackSysteme::SurMortDuJoueur → RemettreSurPied) ;
//   - partie jouée : la mort fait perdre UNE vie (UHotPointViesPartie), l'écran de retour s'ouvre, la réapparition des règles le remet
//     debout santé pleine ;
//   - le mode ordinaire (ancien personnage) : un voleur ne se relève jamais seul non plus : à terre, puis mort à la fin de l'agonie.
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 % de pertes, jamais « Global.Dead ») est le déroulé `unevie` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "Data/HotPointTablesJeu.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurPack.h"
#include "Weapons/HotPointSante.h"

namespace HotPointL02UneSeuleVie
{
	/** Le réglage d'essai de l'agonie, remis comme avant à la fin */
	struct FAgonieCourte
	{
		IConsoleVariable* Var = nullptr;
		float Avant = -1.f;
		explicit FAgonieCourte(float S)
		{
			Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Sante.AgonieS"));
			if (Var)
			{
				Avant = Var->GetFloat();
				Var->Set(S, ECVF_SetByCode);
			}
		}
		~FAgonieCourte()
		{
			if (Var)
			{
				Var->Set(Avant, ECVF_SetByCode);
			}
		}
	};

	struct FBanc : public HotPointTR1::FMonde
	{
		FBanc() : HotPointTR1::FMonde(TEXT("L02_UneSeuleVie"))
		{
			HotPointPartieDonnees::Recharger();
			// un sol, pour que le personnage soit « au sol » (la coupure du déplacement attend l'atterrissage)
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

		/** Un personnage avec notre santé ; `bAgonie` : le mode du joueur de la base ; `PS` : son joueur (possédé) */
		UHotPointSante* Personnage(bool bAgonie, APlayerState* PS = nullptr, bool bBrancherSysteme = false)
		{
			ACharacter* Perso = Monde->SpawnActor<ACharacter>(ACharacter::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)));
			if (!Perso)
			{
				return nullptr;
			}
			if (PS)
			{
				if (APlayerController* PC = Cast<APlayerController>(PS->GetOwner()))
				{
					PC->Possess(Perso);
				}
				Perso->SetPlayerState(PS);
			}
			Perso->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			UHotPointSante* S = NewObject<UHotPointSante>(Perso, TEXT("HotPointSante"));
			Perso->AddInstanceComponent(S);
			S->RegisterComponent();
			S->ServeurDefinirAgonie(bAgonie);
			if (bBrancherSysteme)
			{
				if (UHotPointJoueurPackSysteme* Sys = Monde->GetSubsystem<UHotPointJoueurPackSysteme>())
				{
					S->OnMort.AddUObject(Sys, &UHotPointJoueurPackSysteme::SurMortDuJoueur);
				}
			}
			return S;
		}

		/** Les minuteries du monde avancent (le délai à terre en est une). FTimerManager::Tick ne compte qu'une fois par image
		 *  (HasBeenTickedThisFrame, Engine/Public/TimerManager.h) : chaque pas est une image de plus */
		void Minuteries(float Secondes, float Pas = 0.25f)
		{
			for (float T = 0.f; T < Secondes - 1e-4f; T += Pas)
			{
				++GFrameCounter;
				Monde->GetTimerManager().Tick(FMath::Min(Pas, Secondes - T));
				// 02.9 : le retour hors partie est décompté par le système à chaque image du serveur
				if (UHotPointJoueurPackSysteme* Sys = Monde->GetSubsystem<UHotPointJoueurPackSysteme>())
				{
					Sys->AvancerRetours(FMath::Min(Pas, Secondes - T));
				}
			}
		}
	};

	EMovementMode Mode(const UHotPointSante* S)
	{
		const ACharacter* P = S ? Cast<ACharacter>(S->GetOwner()) : nullptr;
		return P ? P->GetCharacterMovement()->MovementMode.GetValue() : MOVE_MAX;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL02UneSeuleVieTest, FHotPointTR1Test, "HotPoint.L02.UneSeuleVie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL02UneSeuleVieTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02UneSeuleVie;

	// ---- (1) la règle : jamais de quoi tuer la base ----
	TestEqual(TEXT("balle mortelle (10 points, base à 10) : la base garde 1 point"), FHotPointVieCommune::DegatsSansTuer(10.f, 10.f), 9.f);
	TestEqual(TEXT("balle mortelle plus forte que la vie de la base (35 sur 12) : 11"), FHotPointVieCommune::DegatsSansTuer(35.f, 12.f), 11.f);
	TestEqual(TEXT("balle ordinaire (10 sur 100) : inchangée"), FHotPointVieCommune::DegatsSansTuer(10.f, 100.f), 10.f);
	TestEqual(TEXT("base déjà au plus bas (1) : rien"), FHotPointVieCommune::DegatsSansTuer(50.f, 1.f), 0.f);
	TestEqual(TEXT("dégâts négatifs : rien"), FHotPointVieCommune::DegatsSansTuer(-3.f, 50.f), 0.f);

	FHotPointLigneSante Ligne;
	TestTrue(TEXT("Data/Sante.csv se lit"), HotPointTablesJeu::TrouverSante(Ligne));
	TestEqual(TEXT("agonie de la table : 150 s (arbre B3, 2 min 30)"), Ligne.agonie_s, 150.f);

	FAgonieCourte Court(2.f);
	{
		// ---- (2) le mode agonie, hors partie, branché comme sur le joueur de la base ----
		FBanc B;
		UHotPointJoueurPackSysteme* Sys = B.Monde->GetSubsystem<UHotPointJoueurPackSysteme>();
		UHotPointSante* S = B.Personnage(true, nullptr, true);
		if (!TestNotNull(TEXT("personnage et santé"), S) || !TestNotNull(TEXT("système du joueur de la base"), Sys))
		{
			return false;
		}
		int32 Morts = 0;
		S->OnMort.AddLambda([&Morts](UHotPointSante*, AActor*) { ++Morts; });
		TestEqual(TEXT("délai d'agonie en vigueur : le réglage d'essai (2 s)"), S->GetDelaiAgonie(), 2.f);
		TestEqual(TEXT("santé pleine au départ"), S->GetSante(), S->GetSanteMax());

		S->RecevoirDegats(S->GetSanteMax() + 20.f, nullptr);
		TestTrue(TEXT("à 0 : à terre"), S->EstATerre());
		TestFalse(TEXT("à 0 : pas mort"), S->EstMort());
		TestEqual(TEXT("à 0 : santé 0 (la barre lit celle-ci)"), S->GetSante(), 0.f);
		TestEqual(TEXT("à terre : le déplacement n'est plus coupé par la santé (02.6 : il rampe)"), static_cast<int32>(Mode(S)), static_cast<int32>(MOVE_Walking));
		TestTrue(TEXT("à terre : fin de l'agonie connue (compte à rebours)"), S->GetFinATerre() > 0.0);

		B.Minuteries(1.5f);
		TestFalse(TEXT("1,5 s sur 2 : toujours en agonie, pas mort"), S->EstMort());
		TestTrue(TEXT("1,5 s sur 2 : toujours à terre"), S->EstATerre());
		TestEqual(TEXT("1,5 s : aucune mort annoncée"), Morts, 0);

		// le système, hors partie, le remet debout `retour_hors_partie_s` après la mort (02.9 : le corps se voit tomber)
		const float Retour = UHotPointATerrePack::Ligne().RetourHorsPartieS;
		TestEqual(TEXT("retour hors partie de la table : 5 s"), Retour, 5.f);
		B.Minuteries(1.f);
		TestEqual(TEXT("2 s : mort annoncée une fois"), Morts, 1);
		TestEqual(TEXT("hors partie : le système a compté la mort"), Sys->NbMorts, 1);
		TestTrue(TEXT("hors partie : d'abord mort (le corps se voit)"), S->EstMort());
		TestEqual(TEXT("hors partie : pas encore revenu"), Sys->NbRetours, 0);
		B.Minuteries(Retour);
		TestEqual(TEXT("hors partie : revenu au bout du délai"), Sys->NbRetours, 1);
		TestFalse(TEXT("revenu : debout"), S->EstATerre());
		TestFalse(TEXT("revenu : plus mort"), S->EstMort());
		TestFalse(TEXT("revenu : plus intouchable"), S->EstIntouchable());
		TestEqual(TEXT("revenu : santé pleine"), S->GetSante(), S->GetSanteMax());
		TestEqual(TEXT("revenu : déplacement rendu (marche)"), static_cast<int32>(Mode(S)), static_cast<int32>(MOVE_Walking));
		B.Minuteries(5.f);
		TestEqual(TEXT("plus tard : pas de seconde mort"), Morts, 1);

		// deuxième cycle : tout repart de zéro
		S->RecevoirDegats(30.f, nullptr);
		TestEqual(TEXT("2e cycle : 30 points ôtés"), S->GetSante(), S->GetSanteMax() - 30.f);
		S->RecevoirDegats(S->GetSanteMax(), nullptr);
		TestTrue(TEXT("2e cycle : à terre"), S->EstATerre());
		B.Minuteries(2.5f + Retour);
		TestEqual(TEXT("2e cycle : 2e mort annoncée"), Morts, 2);
		TestEqual(TEXT("2e cycle : 2e retour"), Sys->NbRetours, 2);
	}
	{
		// ---- (3) mort sans personne pour la relever : intouchable, pas relevable, rien ne la fait revenir seule ----
		FBanc B;
		APlayerState* Moi = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		APlayerState* Ami = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
		UHotPointSante* S = B.Personnage(true, Moi, false);
		UHotPointSante* SAmi = B.Personnage(false, Ami, false);
		if (!TestNotNull(TEXT("deux personnages"), S) || !SAmi)
		{
			return false;
		}
		S->RecevoirDegats(500.f, SAmi->GetOwner());
		B.Minuteries(3.f);
		TestTrue(TEXT("sans système branché : mort et à terre"), S->EstMort() && S->EstATerre());
		S->RecevoirDegats(10.f, nullptr);
		TestEqual(TEXT("mort : plus de dégâts"), S->GetSante(), 0.f);
		TestFalse(TEXT("mort : un allié ne le relève pas"), S->ServeurRelever(SAmi->GetOwner()));
		B.Minuteries(60.f, 1.f);
		TestTrue(TEXT("mort : ne se relève jamais seul"), S->EstMort() && S->EstATerre());

		// le mode ordinaire (ancien personnage) : même règle, jamais de relève seul (corps sans contrôleur : il reste mort au sol)
		if (APawn* PionAmi = Cast<APawn>(SAmi->GetOwner()))
		{
			if (AController* CAmi = PionAmi->GetController())
			{
				CAmi->UnPossess();
				PionAmi->SetPlayerState(Ami);
			}
		}
		SAmi->RecevoirDegats(500.f, nullptr);
		B.Minuteries(1.f);
		TestTrue(TEXT("mode ordinaire : à terre, pas encore mort"), SAmi->EstATerre() && !SAmi->EstMort());
		B.Minuteries(40.f, 1.f);
		TestTrue(TEXT("mode ordinaire : mort à la fin de l'agonie, jamais relevé seul"), SAmi->EstMort() && SAmi->EstATerre());
	}
	{
		// ---- (4) partie jouée : une vie perdue, écran de retour, réapparition des règles, debout santé pleine ----
		FBanc B;
		UHotPointPartie* P = B.Partie();
		UHotPointViesPartie* V = UHotPointViesPartie::Get(B.Monde);
		UHotPointReapparitionPartie* R = UHotPointReapparitionPartie::Get(B.Monde);
		UHotPointJoueurPackSysteme* Sys = B.Monde->GetSubsystem<UHotPointJoueurPackSysteme>();
		if (!TestTrue(TEXT("services de la partie et du joueur"), P && V && R && Sys))
		{
			return false;
		}
		APlayerState* Moi = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
		B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
		P->ServeurAllerA(300.f);
		UHotPointSante* S = B.Personnage(true, Moi, true);
		if (!TestNotNull(TEXT("personnage"), S))
		{
			return false;
		}
		const int32 ViesAvant = V->GetVies(Moi);
		int32 Retours = 0;
		R->OnRetourOuvert.AddLambda([&Retours](APlayerState*, const FHotPointRetour&) { ++Retours; });

		S->RecevoirDegats(500.f, nullptr);
		B.Minuteries(2.5f);
		TestEqual(TEXT("partie : une vie perdue, une seule"), V->GetVies(Moi), ViesAvant - 1);
		TestEqual(TEXT("partie : l'écran de retour s'ouvre (voleur)"), Retours, 1);
		TestTrue(TEXT("partie : en attendant, il reste mort à terre"), S->EstMort() && S->EstATerre());
		TestEqual(TEXT("partie : pas encore revenu"), Sys->NbRetours, 0);

		B.Passer(25.f);
		TestEqual(TEXT("partie : la réapparition des règles le remet debout"), Sys->NbRetours, 1);
		TestFalse(TEXT("partie : debout"), S->EstATerre());
		TestFalse(TEXT("partie : plus mort"), S->EstMort());
		TestEqual(TEXT("partie : santé pleine"), S->GetSante(), S->GetSanteMax());
		TestEqual(TEXT("partie : toujours une seule vie perdue"), V->GetVies(Moi), ViesAvant - 1);
	}
	return true;
}

#endif
