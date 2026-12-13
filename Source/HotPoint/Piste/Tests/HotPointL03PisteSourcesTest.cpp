// 03.2 (fiche 03 (n)) : les sources réelles nourrissent la piste, et la zone fixe ne donne plus rien.
//   HotPoint.L03.PisteSources : un tir au pistolet → COUP_DE_FEU au lieu du crime → point chaud police après le délai du palier ;
//   un acte sans source (coup de couteau) : rien ; un policier qui tire : rien (N1) ; une voiture volée → ALARME_VOITURE en voiture ;
//   aucune zone de recherche avant le premier point chaud (fin de la zone à période fixe) ; la zone diffusée est le point chaud.
// Sans carte ni image (banc des essais TR1).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/DefaultPawn.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"

namespace HotPointL03Piste
{
	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointPiste* Pi = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			HotPointPisteDonnees::Recharger();
			P = Partie();
			Pi = UHotPointPiste::Get(Monde);
			if (Pi)
			{
				Pi->DefinirGraine(11);
			}
		}
		APawn* JoueurAvecPion(EHotPointEquipe Camp, const TCHAR* Nom, const FVector& PositionM, APlayerState** SortieEtat = nullptr)
		{
			APlayerState* PS = Joueur(Camp, Nom);
			APawn* Pion = Monde->SpawnActor<ADefaultPawn>(PositionM * 100.f, FRotator::ZeroRotator);
			if (APlayerController* PC = Cast<APlayerController>(PS->GetOwner()))
			{
				PC->Possess(Pion);
			}
			Pion->SetPlayerState(PS);
			if (SortieEtat)
			{
				*SortieEtat = PS;
			}
			return Pion;
		}
		/** Tourne le regard d'un joueur (rotation de contrôle) */
		static void Regarder(APawn* Pion, float LacetDeg)
		{
			if (AController* C = Pion->GetController())
			{
				C->SetControlRotation(FRotator(0.f, LacetDeg, 0.f));
			}
		}
		void Crime(APawn* Auteur, FName Acte, const FVector& LieuM)
		{
			FHotPointCrime C;
			C.Type = EHotPointTypeCrime::Tir;
			C.Auteur = Auteur;
			C.Acte = Acte;
			C.Lieu = LieuM * 100.f;
			UHotPointEvenements::Get(Monde)->DiffuserCrime(C);
		}
	};
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL03PisteSources, FHotPointTR1Test, "HotPoint.L03.PisteSources", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL03PisteSources::RunTest(const FString&)
{
	using namespace HotPointL03Piste;
	FBanc B;
	if (!TestNotNull(TEXT("la piste existe (regles_actives 1)"), B.Pi))
	{
		return false;
	}
	APlayerState* V = nullptr;
	APlayerState* Pol = nullptr;
	APawn* PionV = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0), &V);
	APawn* PionP = B.JoueurAvecPion(EHotPointEquipe::Police, TEXT("Policier1"), FVector(300, 0, 0), &Pol);
	B.Pi->ServeurDefinirPalier(V, 1);
	B.P->ServeurAllerA(300.f);

	int32 Zones = 0;
	FVector DerniereZone = FVector::ZeroVector;
	UHotPointEvenements::Get(B.Monde)->OnZoneRecherche.AddLambda([&](AActor*, const FVector& Centre, float) { ++Zones; DerniereZone = Centre; });

	// un acte sans source : personne n'appelle
	B.Crime(PionV, TEXT("COUP_COUTEAU"), FVector(5, 0, 0));
	TestEqual(TEXT("coup de couteau : aucun signalement"), B.Pi->NbEnAttente(), 0);

	// un policier qui tire : rien (N1)
	B.Crime(PionP, TEXT("TIR_PISTOLET"), FVector(300, 0, 0));
	TestEqual(TEXT("un policier qui tire n'est jamais signalé"), B.Pi->NbEnAttente(), 0);

	// le voleur tire : COUP_DE_FEU au lieu du crime, traité 20 s plus tard (palier 1)
	B.Crime(PionV, TEXT("TIR_PISTOLET"), FVector(10, 0, 0));
	TestEqual(TEXT("tir au pistolet : un signalement en attente au central"), B.Pi->NbEnAttente(), 1);
	B.Passer(19.5f);
	TestNull(TEXT("rien pour la police avant le délai du palier 1 (20 s)"), B.Pi->GetPointPolice(V));
	TestEqual(TEXT("aucune zone de recherche avant le premier point chaud (fin de la zone fixe)"), Zones, 0);
	B.Passer(0.75f);
	const FHotPointPointChaud* Pt = B.Pi->GetPointPolice(V);
	if (TestNotNull(TEXT("le point chaud apparaît à 20 s"), Pt))
	{
		TestEqual(TEXT("source : COUP_DE_FEU"), Pt->Source, FName(TEXT("COUP_DE_FEU")));
		TestTrue(TEXT("au lieu du crime"), Pt->Centre.Equals(FVector(1000, 0, 0), 1.f));
	}
	TestTrue(FString::Printf(TEXT("la zone diffusée à la police IA est le point chaud (%d zone(s))"), Zones), Zones >= 1 && DerniereZone.Equals(FVector(1000, 0, 0), 1.f));
	TestNotNull(TEXT("le voleur voit son propre point chaud"), B.Pi->GetPointVoleur(V));

	// une voiture volée : ALARME_VOITURE à la voiture, point chaud « en voiture »
	APawn* Voiture = B.Monde->SpawnActor<ADefaultPawn>(FVector(20000, 0, 0), FRotator::ZeroRotator);
	UHotPointEvenements::Get(B.Monde)->DiffuserVoitureVolee(Voiture, PionV);
	B.Passer(20.5f);
	Pt = B.Pi->GetPointPolice(V);
	if (TestNotNull(TEXT("voiture volée : point chaud"), Pt))
	{
		TestEqual(TEXT("source : ALARME_VOITURE"), Pt->Source, FName(TEXT("ALARME_VOITURE")));
		TestTrue(TEXT("en voiture (le cercle grandit à 12 m/s)"), Pt->bVoiture);
		TestTrue(TEXT("à la voiture"), Pt->Centre.Equals(FVector(20000, 0, 0), 1.f));
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL03PisteLieu, FHotPointTR1Test, "HotPoint.L03.PisteLieu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL03PisteLieu::RunTest(const FString&)
{
	using namespace HotPointL03Piste;
	FBanc B;
	if (!TestNotNull(TEXT("la piste existe"), B.Pi))
	{
		return false;
	}
	APlayerState* V = nullptr;
	APawn* PionV = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0), &V);
	B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.Pi->ServeurDefinirPalier(V, 1);
	B.P->ServeurAllerA(300.f);
	FHotPointCrime C;
	C.Type = EHotPointTypeCrime::Alarme;
	C.Auteur = PionV;
	C.Lieu = FVector(4000, 0, 0);
	C.NomLieu = TEXT("BIJOUTERIE_ESSAI");
	UHotPointEvenements::Get(B.Monde)->DiffuserCrime(C);
	B.Passer(0.5f);
	const FHotPointPointChaud* Pol = B.Pi->GetPointPolice(V);
	if (TestNotNull(TEXT("alarme de lieu : point chaud tout de suite (sans délai, L21)"), Pol))
	{
		TestEqual(TEXT("la police voit le nom du lieu"), Pol->Lieu, FName(TEXT("BIJOUTERIE_ESSAI")));
		TestEqual(TEXT("source ALARME_LIEU"), Pol->Source, FName(TEXT("ALARME_LIEU")));
	}
	const FHotPointPointChaud* Lui = B.Pi->GetPointVoleur(V);
	TestTrue(TEXT("le voleur voit son point, jamais le lieu"), Lui && Lui->Lieu.IsNone());
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL03PisteVuPolicier, FHotPointTR1Test, "HotPoint.L03.PisteVuPolicier", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL03PisteVuPolicier::RunTest(const FString&)
{
	using namespace HotPointL03Piste;
	FBanc B;
	if (!TestNotNull(TEXT("la piste existe"), B.Pi))
	{
		return false;
	}
	APlayerState* V = nullptr;
	APawn* PionV = B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0), &V);
	APawn* PionP = B.JoueurAvecPion(EHotPointEquipe::Police, TEXT("Policier1"), FVector(20, 0, 0));
	B.P->ServeurAllerA(300.f);

	// face au voleur à 20 m, mais il n'est pas recherché : rien
	FBanc::Regarder(PionP, 180.f);
	B.Passer(2.f);
	TestEqual(TEXT("un voleur non recherché vu : aucun signalement"), B.Pi->NbEnAttente(), 0);

	// recherché, de dos : rien
	B.Pi->ServeurDefinirPalier(V, 1);
	FBanc::Regarder(PionP, 0.f);
	B.Passer(2.f);
	TestEqual(TEXT("de dos : aucun signalement"), B.Pi->NbEnAttente(), 0);

	// face à lui : rien avant 1 s, un signalement après 1 s
	FBanc::Regarder(PionP, 180.f);
	B.Passer(0.5f);
	TestEqual(TEXT("vu depuis 0,5 s : pas encore"), B.Pi->NbEnAttente(), 0);
	B.Passer(0.75f);
	TestEqual(TEXT("vu depuis 1 s : VU_POLICIER_HUMAIN au central"), B.Pi->NbEnAttente(), 1);
	B.Passer(20.f);
	const FHotPointPointChaud* Pt = B.Pi->GetPointPolice(V);
	TestTrue(TEXT("traité au délai du palier 1 : point VU_POLICIER_HUMAIN"), Pt && Pt->Source == FName(TEXT("VU_POLICIER_HUMAIN")));

	// trop loin (60 m) : rien ; d'abord, regard ailleurs, le central se vide
	FBanc::Regarder(PionP, 0.f);
	B.Passer(25.f);
	PionP->SetActorLocation(FVector(6000, 0, 0));
	FBanc::Regarder(PionP, 180.f);
	const int32 Avant = B.Pi->NbEnAttente();
	TestEqual(TEXT("le central est vide"), Avant, 0);
	B.Passer(2.f);
	TestEqual(TEXT("à 60 m : aucun signalement"), B.Pi->NbEnAttente(), Avant);

	// derrière un mur : rien
	PionP->SetActorLocation(FVector(2000, 0, 0));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	AStaticMeshActor* Mur = B.Monde->SpawnActor<AStaticMeshActor>(FVector(1000, 0, 0), FRotator::ZeroRotator);
	if (TestNotNull(TEXT("un mur"), Mur) && Cube)
	{
		Mur->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable); // sinon le maillage ne change pas une fois en jeu
		Mur->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Mur->SetActorScale3D(FVector(0.5f, 6.f, 6.f));
		Mur->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Mur->GetStaticMeshComponent()->SetCollisionResponseToAllChannels(ECR_Block);
		B.Passer(2.f);
		TestEqual(TEXT("derrière un mur : aucun signalement"), B.Pi->NbEnAttente(), Avant);
		Mur->Destroy();
		B.Passer(1.5f);
		TestTrue(TEXT("le mur enlevé : vu de nouveau"), B.Pi->NbEnAttente() > Avant);
	}
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointL03PlanqueLongue, FHotPointTR1Test, "HotPoint.L03.PlanqueLongue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointL03PlanqueLongue::RunTest(const FString&)
{
	using namespace HotPointL03Piste;
	FBanc B;
	if (!TestNotNull(TEXT("la piste existe"), B.Pi))
	{
		return false;
	}
	APlayerState* V = nullptr;
	APlayerState* V2 = nullptr;
	B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur1"), FVector(0, 0, 0), &V);
	B.JoueurAvecPion(EHotPointEquipe::Bandit, TEXT("Voleur2"), FVector(500, 0, 0), &V2);
	B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.P->ServeurAllerA(300.f);
	B.Pi->ServeurDefinirPalier(V, 1);
	int32 Activite = 0, ActiviteV2 = 0;
	B.Pi->OnSignalementTraite.AddLambda([&](const FHotPointSignalement& S, const FHotPointPointChaud&)
	{
		if (S.Source == FName(TEXT("PLANQUE_LONGUE")))
		{
			(S.Suspect == V ? Activite : ActiviteV2)++;
		}
	});
	B.Pi->ServeurDefinirPlanque(V, true);
	B.Pi->ServeurDefinirPlanque(V2, true); // ni recherché ni sac : jamais suspect
	B.Passer(178.f);
	TestEqual(TEXT("en planque depuis moins de 3 min : rien au central"), B.Pi->NbEnAttente(), 0);
	B.Passer(23.f); // 181 s d'occupation, puis le délai du palier 1 (20 s)
	TestEqual(TEXT("après 3 min : « Activité suspecte »"), Activite, 1);
	B.Passer(120.f);
	TestEqual(TEXT("puis toutes les 2 min"), Activite, 2);
	TestEqual(TEXT("un voleur non recherché sans sac : jamais"), ActiviteV2, 0);
	// sorti de la planque : le compte repart de zéro
	B.Pi->ServeurDefinirPlanque(V, false);
	B.Passer(150.f);
	TestEqual(TEXT("hors planque : plus rien"), Activite, 2);
	return true;
}

#endif
