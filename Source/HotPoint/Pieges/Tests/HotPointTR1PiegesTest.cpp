// Essais de la brique « piège » et de l'alerte du lieu exact (atelier B, chose 6) : HotPoint.TR1.Pieges.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Pieges/HotPointPiege.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"

namespace HotPointTR1PiegesEssai
{
	using EP = EHotPointEtatPiege;

	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointPieges* S = nullptr;
		UHotPointPiste* Pi = nullptr;
		APlayerState* Voleur = nullptr;
		APlayerState* Flic = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			HotPointPisteDonnees::Recharger();
			HotPointPiegesDonnees::Recharger();
			P = Partie();
			S = UHotPointPieges::Get(Monde);
			Pi = UHotPointPiste::Get(Monde);
			Voleur = Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
			Flic = Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
			Pi->ServeurDefinirPalier(Voleur, 1);
			P->ServeurAllerA(300.f);
		}
		AHotPointPiege* Piege(FName Dispositif, FName Lieu, const TCHAR* Nom, const FVector& PositionM = FVector::ZeroVector)
		{
			FActorSpawnParameters Param;
			Param.bDeferConstruction = true;
			AHotPointPiege* Pg = Monde->SpawnActor<AHotPointPiege>(AHotPointPiege::StaticClass(), FTransform(PositionM * 100.f), Param);
			Pg->Dispositif = Dispositif;
			Pg->Lieu = Lieu;
			Pg->NomLieu = Nom;
			Pg->FinishSpawning(FTransform(PositionM * 100.f));
			return Pg;
		}
		int32 Recu(APlayerState* PS, FName Cle) const
		{
			int32 N = 0;
			if (const AHotPointPartieJoueur* C = P->GetCanal(PS))
			{
				for (const FHotPointAnnonce& A : C->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
			}
			return N;
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PiegesTables, FHotPointTR1Test, "HotPoint.TR1.Pieges.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PiegesTables::RunTest(const FString&)
{
	HotPointPiegesDonnees::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("tables des pièges sans erreur"), HotPointPiegesDonnees::Verifier(Erreurs));
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	const HotPointPiegesDonnees::FDispositif* A = HotPointPiegesDonnees::Dispositif(TEXT("ALARME_SILENCIEUSE"));
	TestTrue(TEXT("alarme silencieuse : muette, 20 s crochetée"), A && A->Alerte == FName(TEXT("MUETTE")) && FMath::IsNearlyEqual(A->DelaiS, 20.f));
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(TEXT("DETECTEUR"));
	TestTrue(TEXT("détecteur : 3 s de bips"), D && FMath::IsNearlyEqual(D->DelaiS, 3.f));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PiegesAlerte, FHotPointTR1Test, "HotPoint.TR1.Pieges.AlerteLieuExact", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PiegesAlerte::RunTest(const FString&)
{
	FBanc B;
	AHotPointPiege* Porte = B.Piege(TEXT("CONTACT_PORTE"), TEXT("SUPERETTE_1"), TEXT("Supérette du Quai"), FVector(100, 0, 0));
	AHotPointPiege* Camera = B.Piege(TEXT("CAMERA_FIXE"), TEXT("SUPERETTE_1"), TEXT("Supérette du Quai"), FVector(101, 0, 0));
	TestEqual(TEXT("2 pièges inscrits"), B.S->NbPieges(), 2);
	int32 Alertes = 0;
	B.S->OnAlerteLieu.AddLambda([&](const FHotPointAlerteLieu&) { ++Alertes; });

	TestFalse(TEXT("un policier ne déclenche rien (N1)"), Porte->ServeurDeclencher(B.Flic));
	TestTrue(TEXT("porte forcée par le voleur"), Porte->ServeurDeclencher(B.Voleur, true));
	TestEqual(TEXT("porte : déclenchée"), Porte->GetEtat(), EP::Declenche);
	TestEqual(TEXT("une alerte"), Alertes, 1);
	// au palier 1, la piste la reçoit tout de suite, au lieu exact, 30 m (pas ×2) : L21
	const FHotPointPointChaud* Pt = B.Pi->GetPointPolice(B.Voleur);
	TestTrue(TEXT("piste : tout de suite, au lieu exact"), Pt && Pt->Lieu == FName(TEXT("SUPERETTE_1")) && FMath::IsNearlyEqual(Pt->RayonBaseM, 30.f));
	TestEqual(TEXT("bandeau chez la police"), B.Recu(B.Flic, TEXT("ALERTE_LIEU")), 1);
	TestEqual(TEXT("… et chez le voleur, au même instant"), B.Recu(B.Voleur, TEXT("ALERTE_LIEU")), 1);
	if (const AHotPointPartieJoueur* C = B.P->GetCanal(B.Voleur); C && C->GetRecues().Num() > 0)
	{
		TestEqual(TEXT("un seul texte"), C->GetRecues().Last().Texte, FString(TEXT("La police sait : Supérette du Quai")));
	}

	// une alerte par lieu et par visite : la caméra du même lieu filme, mais pas de seconde alerte
	TestTrue(TEXT("caméra déclenchée"), Camera->ServeurDeclencher(B.Voleur, false, TEXT("survêtement rouge")));
	B.Passer(2.5f);
	TestEqual(TEXT("caméra : déclenchée après 2 s"), Camera->GetEtat(), EP::Declenche);
	TestEqual(TEXT("pas de seconde alerte pendant la visite"), Alertes, 1);
	TestEqual(TEXT("pas de second bandeau"), B.Recu(B.Voleur, TEXT("ALERTE_LIEU")), 1);
	// la visite suivante (600 s plus tard) : le lieu peut redonner l'alerte
	B.Passer(600.f);
	TestEqual(TEXT("porte revenue après la visite"), Porte->GetEtat(), EP::Actif);
	Porte->ServeurDeclencher(B.Voleur, true);
	TestEqual(TEXT("nouvelle visite : nouvelle alerte"), Alertes, 2);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PiegesEtats, FHotPointTR1Test, "HotPoint.TR1.Pieges.Etats", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PiegesEtats::RunTest(const FString&)
{
	FBanc B;
	int32 Alertes = 0;
	B.S->OnAlerteLieu.AddLambda([&](const FHotPointAlerteLieu&) { ++Alertes; });

	// détecteur : 3 bips, évité s'il ralentit pendant ce temps
	AHotPointPiege* Det = B.Piege(TEXT("DETECTEUR"), TEXT("PHARMACIE_1"), TEXT("Pharmacie"));
	TestTrue(TEXT("détecteur déclenché"), Det->ServeurDeclencher(B.Voleur));
	TestEqual(TEXT("bips : en alerte"), Det->GetEtat(), EP::Alerte);
	B.Passer(2.f);
	TestTrue(TEXT("il ralentit pendant les bips"), Det->ServeurAnnulerAlerte());
	B.Passer(2.f);
	TestEqual(TEXT("évité : aucune alerte"), Alertes, 0);
	TestEqual(TEXT("détecteur actif à nouveau"), Det->GetEtat(), EP::Actif);
	Det->ServeurDeclencher(B.Voleur);
	B.Passer(2.75f);
	TestEqual(TEXT("pas d'alerte avant 3 s"), Alertes, 0);
	B.Passer(0.5f);
	TestEqual(TEXT("alerte à 3 s"), Alertes, 1);

	// caméra peinte : aveugle 15 min, puis revient
	AHotPointPiege* Cam = B.Piege(TEXT("CAMERA_FIXE"), TEXT("BOULANGERIE_1"), TEXT("Boulangerie"));
	TestTrue(TEXT("caméra peinte"), Cam->ServeurCouper(B.Voleur));
	TestEqual(TEXT("coupée"), Cam->GetEtat(), EP::Coupe);
	TestFalse(TEXT("coupée : ne déclenche rien"), Cam->ServeurDeclencher(B.Voleur));
	B.Passer(899.f, 1.f);
	TestEqual(TEXT("toujours coupée à 14 min 59"), Cam->GetEtat(), EP::Coupe);
	B.Passer(2.f);
	TestEqual(TEXT("revenue à 15 min"), Cam->GetEtat(), EP::Actif);
	// une vitrine ne se coupe pas (on la contourne : clé du vendeur, ventouse)
	AHotPointPiege* Vit = B.Piege(TEXT("VITRINE_ALARME"), TEXT("BIJOUTERIE_1"), TEXT("Bijouterie"));
	TestFalse(TEXT("vitrine : pas de coupure"), Vit->ServeurCouper(B.Voleur));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PiegesSilencieuse, FHotPointTR1Test, "HotPoint.TR1.Pieges.Silencieuse", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PiegesSilencieuse::RunTest(const FString&)
{
	FBanc B;
	AHotPointPiege* Boitier = B.Piege(TEXT("ALARME_SILENCIEUSE"), TEXT("ARMURERIE_1"), TEXT("Armurerie du Port"), FVector(500, 0, 0));
	// crochetée : 20 s, puis alerte muette
	TestTrue(TEXT("crochetée"), Boitier->ServeurDeclencher(B.Voleur, false));
	B.Passer(19.5f);
	TestNull(TEXT("rien avant 20 s"), B.Pi->GetPointPolice(B.Voleur));
	B.Passer(0.75f);
	TestEqual(TEXT("déclenchée à 20 s"), Boitier->GetEtat(), EP::Declenche);
	const FHotPointPointChaud* Pt = B.Pi->GetPointPolice(B.Voleur);
	TestTrue(TEXT("police : point au lieu exact"), Pt && Pt->Lieu == FName(TEXT("ARMURERIE_1")));
	TestNull(TEXT("voleur : rien sur sa propre recherche (L21)"), B.Pi->GetPointVoleur(B.Voleur));
	TestEqual(TEXT("bandeau chez la police"), B.Recu(B.Flic, TEXT("ALERTE_LIEU")), 1);
	TestEqual(TEXT("aucun bandeau chez le voleur"), B.Recu(B.Voleur, TEXT("ALERTE_LIEU")), 0);
	TestTrue(TEXT("le voyant du boîtier passe au rouge"), Boitier->VoyantRouge());

	// forcée : tout de suite
	AHotPointPiege* B2 = B.Piege(TEXT("ALARME_SILENCIEUSE"), TEXT("BIJOUTERIE_1"), TEXT("Bijouterie"), FVector(900, 0, 0));
	TestTrue(TEXT("forcée"), B2->ServeurDeclencher(B.Voleur, true));
	TestEqual(TEXT("forcée : alerte tout de suite"), B2->GetEtat(), EP::Declenche);

	// coupée au boîtier pendant les 20 s : rien ne part
	AHotPointPiege* B3 = B.Piege(TEXT("ALARME_SILENCIEUSE"), TEXT("BANQUE_1"), TEXT("Banque"), FVector(1500, 0, 0));
	B3->ServeurDeclencher(B.Voleur, false);
	B.Passer(5.f);
	TestTrue(TEXT("boîtier coupé pendant le compte"), B3->ServeurCouper(B.Voleur));
	B.Passer(20.f);
	TestFalse(TEXT("banque : aucune alerte"), B.S->AlerteDonnee(TEXT("BANQUE_1")));

	// pas d'alerte hors partie jouée
	B.P->ServeurAllerA(2701.f);
	AHotPointPiege* B4 = B.Piege(TEXT("CONTACT_PORTE"), TEXT("MAISON_1"), TEXT("Maison"));
	TestFalse(TEXT("pendant le bilan : refusé"), B4->ServeurDeclencher(B.Voleur, true));
	return true;
}

} // namespace HotPointTR1PiegesEssai

#endif
