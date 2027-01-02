// Essai de la cellule (T133, lot 1 ; fiche TASKS/T133-arrestation-cellule.md) : HotPoint.T133.Cellule — sans carte ni image
// (HotPointTR1Outils.h). Menotté et non délivré : en cellule, sans vie perdue ; la cage retient ; un voleur force la grille ;
// sinon sortie à la fin de la peine, à une planque, fiché ; reconnexion et nouvelle manche.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "GameFramework/Character.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointDossiers.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteTypes.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointCellule.h"
#include "Prison/HotPointPrison.h"
#include "Prison/HotPointTableArrestation.h"
#include "Weapons/HotPointSante.h"

namespace HotPointT133Essai
{
	struct FJoueur
	{
		APlayerController* PC = nullptr;
		AHotPointEtatJoueur* PS = nullptr;
		ACharacter* Pion = nullptr;
		UHotPointArrestation* Arr = nullptr;
		UHotPointSante* Sante = nullptr;
	};

	/** Un corps neuf pour ce joueur : personnage nu, arrestation et santé */
	void DonnerUnCorps(UWorld* Monde, FJoueur& J, const FVector& Ou)
	{
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		J.Pion = Monde->SpawnActor<ACharacter>(Ou, FRotator::ZeroRotator, P);
		J.Arr = NewObject<UHotPointArrestation>(J.Pion);
		J.Pion->AddInstanceComponent(J.Arr);
		J.Arr->RegisterComponent();
		J.Sante = NewObject<UHotPointSante>(J.Pion);
		J.Pion->AddInstanceComponent(J.Sante);
		J.Sante->RegisterComponent();
		J.PC->Possess(J.Pion);
	}

	FJoueur Joueur(HotPointTR1::FMonde& W, EHotPointEquipe Camp, const TCHAR* Nom, const FVector& Ou)
	{
		FJoueur J;
		J.PC = W.Monde->SpawnActor<APlayerController>();
		J.PS = W.Monde->SpawnActor<AHotPointEtatJoueur>();
		J.PS->SetOwner(J.PC);
		J.PS->SetPlayerName(Nom);
		J.PC->PlayerState = J.PS;
		W.Partie()->ServeurInscrire(J.PC);
		W.Partie()->ServeurDefinirCamp(J.PS, Camp);
		J.PS->ServeurDefinirEquipe(Camp);
		DonnerUnCorps(W.Monde, J, Ou);
		return J;
	}

	void PoserLeSol(UWorld* Monde)
	{
		AActor* Sol = Monde->SpawnActor<AActor>();
		UBoxComponent* Boite = NewObject<UBoxComponent>(Sol);
		Sol->SetRootComponent(Boite);
		Boite->SetBoxExtent(FVector(8000.f, 8000.f, 50.f));
		Boite->SetCollisionProfileName(TEXT("BlockAll"));
		Boite->RegisterComponent();
		Boite->SetWorldLocation(FVector(0.f, 0.f, -50.f));
	}

	/** Plaqué puis menotté sur place par le policier (il est recherché) */
	bool Arreter(FAutomationTestBase& Test, UWorld* Monde, FJoueur& Voleur, FJoueur& Flic)
	{
		Voleur.PS->ServeurDefinirRecherche(true);
		Voleur.Pion->SetActorLocation(FVector(0.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
		Flic.Pion->SetActorLocation(FVector(120.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
		return Test.TestTrue(TEXT("plaqué"), Voleur.Arr->ServeurPlaquer(Flic.Pion, Monde->GetTimeSeconds()))
			&& Test.TestTrue(TEXT("menotté"), Voleur.Arr->ServeurMenotter(Flic.Pion));
	}

	/** Le corps peut-il s'éloigner de 3,2 m dans cette direction ? (les autres personnages ne comptent pas) */
	bool PeutSortir(UWorld* Monde, const ACharacter* Corps, const FVector& Direction, const TArray<AActor*>& Ignores)
	{
		const UCapsuleComponent* Capsule = Corps->GetCapsuleComponent();
		const FVector Depart = Corps->GetActorLocation() + FVector(0.f, 0.f, 2.f);
		FCollisionQueryParams Q;
		Q.AddIgnoredActor(Corps);
		Q.AddIgnoredActors(Ignores);
		FHitResult Touche;
		return !Monde->SweepSingleByChannel(Touche, Depart, Depart + Direction * 320.f, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight() - 4.f), Q);
	}

	int32 Recu(UHotPointPartie* P, const APlayerState* PS, FName Cle)
	{
		int32 N = 0;
		if (const AHotPointPartieJoueur* Canal = P->GetCanal(PS))
		{
			for (const FHotPointAnnonce& A : Canal->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
		}
		return N;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT133Cellule, FHotPointTR1Test, "HotPoint.T133.Cellule", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT133Cellule::RunTest(const FString&)
{
	using namespace HotPointT133Essai;
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W(TEXT("T133_Cellule"), 0); // les vies de la table : une seule au voleur
	UHotPointPartie* P = W.Partie();
	UHotPointViesPartie* V = UHotPointViesPartie::Get(W.Monde);
	UHotPointPrison* Prison = UHotPointPrison::Get(W.Monde);
	if (!TestNotNull(TEXT("service des vies"), V) || !TestNotNull(TEXT("service de la prison"), Prison))
	{
		return false;
	}
	PoserLeSol(W.Monde);

	FJoueur Voleur = Joueur(W, EHotPointEquipe::Bandit, TEXT("Detenu"), FVector(0.f, 0.f, 90.f));
	FJoueur Complice = Joueur(W, EHotPointEquipe::Bandit, TEXT("Complice"), FVector(-600.f, 0.f, 90.f));
	FJoueur Flic = Joueur(W, EHotPointEquipe::Police, TEXT("Agent"), FVector(120.f, 0.f, 90.f));

	AHotPointCellule* Cellule = W.Monde->SpawnActor<AHotPointCellule>(FVector(1000.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("la cellule"), Cellule))
	{
		return false;
	}
	TestTrue(TEXT("la prison connaît la cellule"), Prison->GetCellule() == Cellule);
	Prison->AjouterPlanque(TEXT("Planque_T133"), FTransform(FVector(-2000.f, 0.f, 95.f)));

	P->ServeurDemarrer();
	P->ServeurAllerA(60.f);
	TestEqual(TEXT("une seule vie au voleur"), V->GetVies(Voleur.PS), 1);

	int32 Perdues = 0;
	V->OnViePerdue.AddLambda([&Perdues](APlayerState*, EHotPointCauseVie, int32, const TArray<AActor*>&) { ++Perdues; });
	int32 Sorties = 0;
	bool bDerniereSortieEvasion = false;
	Prison->OnSortieDeCellule.AddLambda([&](APawn*, bool bEvasion) { ++Sorties; bDerniereSortieEvasion = bEvasion; });
	int32 Alarmes = 0;
	if (UHotPointPiste* Piste = UHotPointPiste::Get(W.Monde))
	{
		Piste->OnSignalementTraite.AddLambda([&](const FHotPointSignalement& S, const FHotPointPointChaud&)
		{
			Alarmes += (S.Suspect == Complice.PS && S.Source == TEXT("ALARME_LIEU")) ? 1 : 0;
		});
	}

	FHotPointLigneArrestation L;
	TestTrue(TEXT("Arrestation.csv lu"), HotPointTableArrestation::Trouver(Prison->GetVersion(), L));
	TestEqual(TEXT("30 s menotté avant la cellule"), L.arrete_sur_place_s, 30.f);
	TestEqual(TEXT("180 s de cellule"), L.cellule_s, 180.f);
	TestEqual(TEXT("8 s pour forcer la grille"), L.forcer_cellule_s, 8.f);

	// ---- 1. Menotté, non délivré : en cellule, la vie est gardée, l'arrestation compte une fois ----
	if (!Arreter(*this, W.Monde, Voleur, Flic))
	{
		return false;
	}
	Voleur.Arr->ServeurConfirmerArrestation();
	TestTrue(TEXT("en cellule"), Voleur.Arr->EstEnCellule());
	TestTrue(TEXT("ni arme ni action en cellule"), Voleur.Arr->EstImmobilise());
	TestFalse(TEXT("mais il peut marcher"), Voleur.Arr->EstBloqueSurPlace());
	TestTrue(TEXT("intouchable en cellule"), Voleur.Sante->EstIntouchable());
	const FVector Dedans = Cellule->GetActorTransform().InverseTransformPosition(Voleur.Pion->GetActorLocation());
	TestTrue(FString::Printf(TEXT("dans la cage (%.0f, %.0f)"), Dedans.X, Dedans.Y), FMath::Abs(Dedans.X) <= 95.f && FMath::Abs(Dedans.Y) <= 95.f);
	TestEqual(TEXT("un détenu"), Cellule->GetNbDetenus(), 1);
	TestEqual(TEXT("sa vie est gardée"), V->GetVies(Voleur.PS), 1);
	TestTrue(TEXT("toujours en jeu"), V->GetEtat(Voleur.PS) == EHotPointEtatVie::EnJeu);
	TestEqual(TEXT("l'arrestation est annoncée une fois aux règles"), Perdues, 1);
	TestEqual(TEXT("une arrestation confirmée"), Prison->GetNbConfirmations(), 1);
	TestTrue(TEXT("peine d'environ 180 s"), FMath::Abs((Voleur.Arr->GetFinCellule() - W.Monde->GetTimeSeconds()) - 180.0) <= 1.0);
	TestEqual(TEXT("« en cellule » au détenu"), Recu(P, Voleur.PS, TEXT("EN_CELLULE")), 1);
	UHotPointReapparitionPartie* Reap = UHotPointReapparitionPartie::Get(W.Monde);
	const FHotPointRetour* Retour = Reap ? Reap->GetRetour(Voleur.PS) : nullptr;
	TestTrue(TEXT("pas d'écran de retour"), !Retour || !Retour->bEnAttente);

	// ---- 2. La cage retient : aucune direction ne sort ; la police ne le reprend pas à travers les barreaux ----
	const TArray<AActor*> Autres = { Complice.Pion, Flic.Pion };
	for (int32 I = 0; I < 16; ++I)
	{
		const FVector Vers = FRotator(0.f, I * 22.5f, 0.f).Vector();
		TestFalse(FString::Printf(TEXT("grille fermée : pas de sortie à %.0f°"), I * 22.5f), PeutSortir(W.Monde, Voleur.Pion, Vers, Autres));
	}
	Flic.Pion->SetActorLocation(Voleur.Pion->GetActorLocation() + FVector(0.f, -120.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	Voleur.PS->ServeurDefinirRecherche(true);
	TestFalse(TEXT("pas de plaquage sur un détenu"), Voleur.Arr->ServeurPlaquer(Flic.Pion, W.Monde->GetTimeSeconds()));
	Voleur.Arr->ServeurMenotterParMilitaires(Flic.Pion);
	TestTrue(TEXT("les militaires non plus"), Voleur.Arr->EstEnCellule());
	Voleur.PS->ServeurDefinirRecherche(false);
	Flic.Pion->SetActorLocation(FVector(120.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);

	// ---- 3. La grille : seul un voleur libre, devant la porte ----
	const FVector Devant = Cellule->GetActorLocation() + FVector(0.f, AHotPointCellule::DemiCoteCm + 70.f, 90.f);
	Complice.Pion->SetActorLocation(Devant, false, nullptr, ETeleportType::TeleportPhysics);
	const FHotPointInfoInteraction Info = Cellule->DonnerInfoInteraction(Complice.Pion);
	TestTrue(TEXT("le complice peut forcer la grille"), Info.bDisponible);
	TestEqual(TEXT("maintien de 8 s"), Info.DureeMaintienS, 8.f);
	TestFalse(TEXT("le détenu ne force pas de l'intérieur"), Cellule->DonnerInfoInteraction(Voleur.Pion).bDisponible);
	Flic.Pion->SetActorLocation(Devant, false, nullptr, ETeleportType::TeleportPhysics);
	TestFalse(TEXT("un policier ne force pas"), Cellule->DonnerInfoInteraction(Flic.Pion).bDisponible);
	Flic.Pion->SetActorLocation(FVector(120.f, 0.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
	Complice.Pion->SetActorLocation(Cellule->GetActorLocation() + FVector(0.f, -260.f, 90.f), false, nullptr, ETeleportType::TeleportPhysics);
	TestFalse(TEXT("pas par derrière"), Cellule->DonnerInfoInteraction(Complice.Pion).bDisponible);
	Complice.Pion->SetActorLocation(Devant, false, nullptr, ETeleportType::TeleportPhysics);

	// ---- 4. Évasion ----
	Cellule->Interagir(Complice.Pion);
	TestTrue(TEXT("la porte est ouverte"), Cellule->EstPorteOuverte());
	TestTrue(TEXT("le détenu est libre"), Voleur.Arr->GetEtat() == EHotPointEtatArrestation::Libre);
	TestFalse(TEXT("touchable de nouveau"), Voleur.Sante->EstIntouchable());
	TestEqual(TEXT("cellule vide"), Cellule->GetNbDetenus(), 0);
	TestEqual(TEXT("une sortie"), Sorties, 1);
	TestTrue(TEXT("par évasion"), bDerniereSortieEvasion);
	TestTrue(TEXT("quelques secondes sans plaquage à la sortie"), Voleur.Arr->EstProtege() && !Voleur.Arr->PeutEtrePlaquePar(Flic.Pion, false));
	TestEqual(TEXT("l'alarme désigne le complice"), Alarmes, 1);
	TestEqual(TEXT("« évasion » à la police"), Recu(P, Flic.PS, TEXT("EVASION")), 1);
	TestEqual(TEXT("pas au voleur"), Recu(P, Voleur.PS, TEXT("EVASION")), 0);
	Voleur.Pion->SetActorLocation(Cellule->GetActorLocation() + FVector(0.f, 0.f, Voleur.Pion->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.f), false, nullptr, ETeleportType::TeleportPhysics);
	TestTrue(TEXT("grille ouverte : on sort par la porte"), PeutSortir(W.Monde, Voleur.Pion, FVector(0.f, 1.f, 0.f), Autres));
	TestFalse(TEXT("pas par le fond"), PeutSortir(W.Monde, Voleur.Pion, FVector(0.f, -1.f, 0.f), Autres));
	Cellule->EssaiAvancer(30.0);
	TestFalse(TEXT("la porte se referme"), Cellule->EstPorteOuverte());

	// ---- 5. Seconde arrestation, personne ne vient : il sort à la fin de sa peine, à une planque, fiché ----
	Voleur.Arr->ServeurLiberer(); // la protection de sortie est passée
	if (!Arreter(*this, W.Monde, Voleur, Flic))
	{
		return false;
	}
	Voleur.Arr->ServeurConfirmerArrestation();
	TestTrue(TEXT("de nouveau en cellule"), Voleur.Arr->EstEnCellule());
	TestEqual(TEXT("toujours sa vie"), V->GetVies(Voleur.PS), 1);
	Cellule->EssaiAvancer(179.0);
	TestTrue(TEXT("à 179 s, encore dedans"), Voleur.Arr->EstEnCellule());
	Cellule->EssaiAvancer(2.0);
	TestTrue(TEXT("peine finie : libre"), Voleur.Arr->GetEtat() == EHotPointEtatArrestation::Libre);
	TestTrue(TEXT("sorti à la planque"), FVector::Dist2D(Voleur.Pion->GetActorLocation(), FVector(-2000.f, 0.f, 0.f)) <= 50.0);
	TestEqual(TEXT("deux sorties"), Sorties, 2);
	TestFalse(TEXT("sans évasion"), bDerniereSortieEvasion);
	const UHotPointDossiers* Dossiers = UHotPointDossiers::Get(W.Monde);
	TestTrue(TEXT("fiché : reconnu de plus loin"), Dossiers && Dossiers->EstIdentifie(Voleur.PS));
	TestEqual(TEXT("« fiché » au détenu"), Recu(P, Voleur.PS, TEXT("FICHE")), 1);
	TestTrue(TEXT("protégé aussi à la fin de la peine"), Voleur.Arr->EstProtege());
	Voleur.Arr->ServeurLiberer();

	// ---- 6. Reconnexion : un nouveau corps reprend sa peine ; nouvelle manche : cellule vidée ----
	if (!Arreter(*this, W.Monde, Voleur, Flic))
	{
		return false;
	}
	Voleur.Arr->ServeurConfirmerArrestation();
	Cellule->EssaiAvancer(60.0);
	Voleur.PC->UnPossess();
	Voleur.Pion->Destroy();
	DonnerUnCorps(W.Monde, Voleur, FVector(-1500.f, 0.f, 90.f));
	Cellule->EssaiAvancer(1.0);
	TestTrue(TEXT("le nouveau corps retourne en cellule"), Voleur.Arr->EstEnCellule());
	TestTrue(TEXT("avec le temps qui restait"), FMath::Abs((Voleur.Arr->GetFinCellule() - W.Monde->GetTimeSeconds()) - 119.0) <= 2.0);
	Cellule->ServeurVider();
	TestTrue(TEXT("manche finie : libre"), Voleur.Arr->GetEtat() == EHotPointEtatArrestation::Libre);
	TestEqual(TEXT("cellule vide après la manche"), Cellule->GetNbDetenus(), 0);

	// ---- 7. Évasion au crochet : attente, clic, ronde, sortie sans bruit du seul crocheteur ----
	TestEqual(TEXT("pas de ronde à 0 s"), AHotPointCellule::Ronde(0.0), 0);
	TestEqual(TEXT("des pas à 14 s"), AHotPointCellule::Ronde(14.0), 1);
	TestEqual(TEXT("le gardien à 17 s"), AHotPointCellule::Ronde(17.0), 2);
	// l'horloge du monde est posée à la main : `Dans` secondes après le début d'une période de ronde
	auto Heure = [&W](double Dans) { W.Monde->TimeSeconds = (FMath::FloorToDouble(W.Monde->TimeSeconds / 24.0) + 1.0) * 24.0 + Dans; return W.Monde->TimeSeconds; };
	for (FJoueur* J : { &Voleur, &Complice })
	{
		J->Arr->ServeurLiberer();
		if (!Arreter(*this, W.Monde, *J, Flic))
		{
			return false;
		}
		J->Arr->ServeurConfirmerArrestation();
	}
	TestEqual(TEXT("deux détenus"), Cellule->GetNbDetenus(), 2);
	double T = Heure(1.0);
	Voleur.Arr->ServeurDefinirCrochet(0, 0.0, T + 20.0);
	Cellule->ServeurCrocheter(Voleur.Pion, T);
	TestTrue(TEXT("pas de crochet pendant l'attente"), Voleur.Arr->GetCrochetClic() == 0.0);
	Voleur.Arr->ServeurDefinirCrochet(0, 0.0, 0.0);
	Cellule->ServeurCrocheter(Voleur.Pion, T - 2.0);
	TestTrue(TEXT("heure trop vieille refusée"), Voleur.Arr->GetCrochetClic() == 0.0);
	Cellule->ServeurCrocheter(Voleur.Pion, T);
	const double Dans = Voleur.Arr->GetCrochetClic() - T;
	TestTrue(FString::Printf(TEXT("clic dans %.2f s"), Dans), Dans >= 1.19 && Dans <= 2.51);
	auto Appui = [&](int32 Crans, double ClicIlYA)
	{
		Voleur.Arr->ServeurDefinirCrochet(Crans, T - ClicIlYA, 0.0);
		Cellule->ServeurCrocheter(Voleur.Pion, T);
		return Voleur.Arr->GetCrochetCrans();
	};
	TestEqual(TEXT("parfait : deux goupilles"), Appui(0, 0.25), 2);
	TestEqual(TEXT("bien : une goupille"), Appui(2, 0.36), 3);
	TestEqual(TEXT("raté : une goupille retombe"), Appui(3, 0.9), 2);
	TestEqual(TEXT("avant le clic : raté aussi"), Appui(2, -1.0), 1);
	T = Heure(17.0);
	Cellule->ServeurCrocheter(Voleur.Pion, T);
	TestEqual(TEXT("surpris par la ronde : tout retombe"), Voleur.Arr->GetCrochetCrans(), 0);
	TestTrue(TEXT("crochet repris 15 s"), FMath::IsNearlyEqual(Voleur.Arr->GetCrochetReprise(), T + 15.0, 0.1));
	const int32 AlarmesAvant = Alarmes, SortiesAvant = Sorties;
	const int32 ForceesAvant = Recu(P, Flic.PS, TEXT("EVASION"));
	T = Heure(1.0);
	Appui(4, 0.25);
	TestTrue(TEXT("cinquième goupille : libre"), Voleur.Arr->GetEtat() == EHotPointEtatArrestation::Libre);
	const FVector Sorti = Cellule->GetActorTransform().InverseTransformPosition(Voleur.Pion->GetActorLocation());
	TestTrue(FString::Printf(TEXT("devant la porte (%.0f, %.0f)"), Sorti.X, Sorti.Y), Sorti.Y > AHotPointCellule::DemiCoteCm + 30.f && FMath::Abs(Sorti.X) < 60.f);
	TestFalse(TEXT("la porte reste fermée"), Cellule->EstPorteOuverte());
	TestTrue(TEXT("l'autre reste dedans"), Complice.Arr->EstEnCellule() && Cellule->GetNbDetenus() == 1);
	TestTrue(TEXT("une sortie par évasion"), Sorties == SortiesAvant + 1 && bDerniereSortieEvasion);
	TestEqual(TEXT("sans alarme"), Alarmes, AlarmesAvant);
	TestEqual(TEXT("pas d'annonce de grille forcée"), Recu(P, Flic.PS, TEXT("EVASION")), ForceesAvant);
	TestEqual(TEXT("rien avant la ronde"), Recu(P, Flic.PS, TEXT("EVASION_SILENCIEUSE")), 0);
	Cellule->EssaiAvancer(24.0);
	TestEqual(TEXT("la ronde trouve la place vide"), Recu(P, Flic.PS, TEXT("EVASION_SILENCIEUSE")), 1);
	Cellule->ServeurVider();
	return true;
}

#endif
