// T01 (18/12, Claude chef) : les départs d'extraction de la section 1 du GD (façon GD1) : HotPoint.TR1.Departs.*
// Sans carte ni image ; la façon est forcée allumée le temps de l'essai (la table l'allume aussi en jeu).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/PlayerState.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointDepartsExtraction.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Data/HotPointTablesLieux.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointTableCsv.h"

namespace HotPointTR1DepartsEssai
{
using FExtr = UHotPointExtractionPartie;

/** Quatre points d'ouest en est (port, plage, centre, nord), personne en vue ; les départs GD1 allumés ; tout remis à la fin */
struct FBancDeparts
{
	HotPointTR1::FMonde W;
	UHotPointPartie* P = nullptr;
	UHotPointCompteurPartie* K = nullptr;
	UHotPointExtractionPartie* X = nullptr;
	UHotPointDepartsExtraction* D = nullptr;
	TMap<FString, FVector> Positions;
	FExtr::FCrochets Avant;

	FBancDeparts()
	{
		HotPointPartieDonnees::Recharger();
		P = W.Partie();
		K = UHotPointCompteurPartie::Get(W.Monde);
		X = UHotPointExtractionPartie::Get(W.Monde);
		D = UHotPointDepartsExtraction::Get(W.Monde);
		UHotPointDepartsExtraction::ForcerActive(true);
		Avant = FExtr::Crochets();
		FExtr::FCrochets& C = FExtr::Crochets();
		C.Position = [this](const APlayerState* J) -> TOptional<FVector>
		{
			const FVector* Pos = J ? Positions.Find(J->GetPlayerName()) : nullptr;
			return Pos ? TOptional<FVector>(*Pos) : TOptional<FVector>();
		};
		C.Forces = []() { return TArray<FHotPointForceExtraction>(); };
		C.Vue = [](const FVector&, const FVector&) { return false; };
		C.Groupe = [](const APlayerState*) { return 0; };
		C.Extraire = [](APlayerState*, bool bBonus) { return bBonus ? 1250 : 1000; };
		if (X)
		{
			X->ServeurDefinirPoints({ { TEXT("EXTRACTION_PORT"), FVector(-60000.0, 0.0, 0.0) }, { TEXT("EXTRACTION_PLAGE"), FVector(-20000.0, 0.0, 0.0) },
				{ TEXT("EXTRACTION_CENTRE"), FVector(20000.0, 0.0, 0.0) }, { TEXT("EXTRACTION_NORD"), FVector(60000.0, 0.0, 0.0) } });
		}
	}

	~FBancDeparts()
	{
		FExtr::Crochets() = Avant;
	}

	bool Pret() const { return P && K && X && D; }

	int32 Dites(const TCHAR* Cle) const
	{
		int32 N = 0;
		for (const UHotPointPartie::FAnnonceDite& A : P->GetAnnoncesDites())
		{
			N += A.Cle == FName(Cle) ? 1 : 0;
		}
		return N;
	}

	int32 NbOuverts() const
	{
		int32 N = 0;
		for (int32 I = 0; I < X->GetPoints().Num(); ++I)
		{
			N += X->EstOuvert(I, 0) ? 1 : 0;
		}
		return N;
	}
};
}

using namespace HotPointTR1DepartsEssai;

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DepartsFenetres, FHotPointTR1Test, "HotPoint.TR1.Departs.Fenetres", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointTR1DepartsFenetres::RunTest(const FString&)
{
	FBancDeparts B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* Voleur = B.W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* Flic = B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 50000.0, 90.0));
	B.P->ServeurAllerA(590.f);
	B.W.Passer(5.f);
	TestEqual(TEXT("9:55 : aucun point ouvert"), B.NbOuverts(), 0);
	B.W.Passer(6.f);
	TestEqual(TEXT("10:00 : 3 points ouverts"), B.NbOuverts(), 3);
	TestEqual(TEXT("… annoncés aux voleurs"), B.Dites(TEXT("EXTRACTION_VOLEURS")), 1);
	TestEqual(TEXT("… et à la police (quartiers)"), B.Dites(TEXT("EXTRACTION_POLICE")), 1);
	// un par tiers de la carte, d'ouest en est : avec 4 points, tiers 1 = port, tiers 2 = plage, tiers 3 = centre ou nord
	TestTrue(TEXT("… un par tiers : le port et la plage toujours, puis le centre ou le nord"), B.X->EstOuvert(0, 0) && B.X->EstOuvert(1, 0) && (B.X->EstOuvert(2, 0) != B.X->EstOuvert(3, 0)));
	const AHotPointPartieJoueur* CV = B.P->GetCanal(Voleur);
	const AHotPointPartieJoueur* CP = B.P->GetCanal(Flic);
	if (TestTrue(TEXT("canaux"), CV && CP))
	{
		TestEqual(TEXT("le voleur reçoit 3 points"), CV->GetPointsOuverts().Num(), 3);
		TestEqual(TEXT("la police aussi"), CP->GetPointsOuverts().Num(), 3);
		bool bExact = true, bZone = true;
		for (int32 I = 0; I < CV->GetPointsOuverts().Num(); ++I)
		{
			const FHotPointPointOuvert& V = CV->GetPointsOuverts()[I];
			const FHotPointPointOuvert& Po = CP->GetPointsOuverts()[I];
			const FHotPointPointExtraction* Vrai = B.X->GetPoints().FindByPredicate([&V](const FHotPointPointExtraction& Q) { return Q.Nom == V.Nom; });
			bExact &= Vrai && !V.bZone && FVector::Dist(V.Centre, Vrai->Centre) < 5.0 && FMath::IsNearlyEqual(V.RayonM, 10.f);
			bZone &= Vrai && Po.bZone && FMath::IsNearlyEqual(Po.RayonM, 250.f) && FVector::Dist2D(Po.Centre, Vrai->Centre) <= 150.0 * 100.0 + 5.0;
		}
		TestTrue(TEXT("voleur : la place exacte, cercle de 10 m"), bExact);
		TestTrue(TEXT("police : une zone de 250 m qui contient le point (centre à 150 m au plus)"), bZone);
		TestEqual(TEXT("le nom court du port"), CV->GetPointsOuverts()[0].Quartier, FString(TEXT("Port")));
	}
	B.W.Passer(121.f);
	TestEqual(TEXT("12:01 : fermés (2 min)"), B.NbOuverts(), 0);
	TestTrue(TEXT("… et plus rien chez le voleur"), CV && CV->GetPointsOuverts().Num() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DepartsContinu, FHotPointTR1Test, "HotPoint.TR1.Departs.Continu", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointTR1DepartsContinu::RunTest(const FString&)
{
	FBancDeparts B;
	if (!TestTrue(TEXT("services"), B.Pret()))
	{
		return false;
	}
	APlayerState* Voleur = B.W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* Flic = B.W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 50000.0, 90.0));
	B.P->ServeurAllerA(2095.f);
	B.W.Passer(6.f);
	TestEqual(TEXT("35:00 : 3 points ouverts en continu"), B.NbOuverts(), 3);
	// le voleur va au port (toujours ouvert : seul point du tiers ouest)
	B.Positions.Add(TEXT("Voleur1"), FVector(-60000.0, 300.0, 90.0));
	B.W.Passer(2.f);
	TestEqual(TEXT("il lance son compteur : la police l'apprend (« extraction en cours »)"), B.Dites(TEXT("EXTRACTION_EN_COURS")), 1);
	const AHotPointPartieJoueur* CP = B.P->GetCanal(Flic);
	TestTrue(TEXT("… et la zone du port passe « en cours » chez elle"), CP && CP->GetPointsOuverts().ContainsByPredicate([](const FHotPointPointOuvert& O) { return O.Nom == FName(TEXT("EXTRACTION_PORT")) && O.bEnCours; }));
	B.W.Passer(31.f);
	TestEqual(TEXT("30 s au port : 1 000 $ comptés pour les voleurs (avant 40:00 : sans bonus)"), B.K->GetCompteur().DollarsVoleurs, 1000);
	B.Positions.Add(TEXT("Voleur1"), FVector(0.0, 50000.0, 90.0));
	// 35:00 + 3 min = 38:00 : préavis à 37:30, nouveau tirage à 38:00
	B.P->ServeurAllerA(2245.f);
	B.W.Passer(6.f);
	TestEqual(TEXT("37:30 : « nouveaux points dans 30 s » dit aux voleurs"), B.Dites(TEXT("ROTATION_BIENTOT")), 1);
	TestEqual(TEXT("… toujours 3 ouverts"), B.NbOuverts(), 3);
	B.W.Passer(30.f);
	TestEqual(TEXT("38:00 : un nouveau tirage, 3 ouverts"), B.NbOuverts(), 3);
	TestTrue(TEXT("… la police apprend les nouveaux quartiers"), B.Dites(TEXT("EXTRACTION_POLICE")) >= 2);
	B.P->ServeurAllerA(2701.f);
	B.W.Passer(1.f);
	TestEqual(TEXT("45:00 : tout est fermé"), B.NbOuverts(), 0);
	const AHotPointPartieJoueur* CV = B.P->GetCanal(Voleur);
	TestTrue(TEXT("… et plus rien chez le voleur"), CV && CV->GetPointsOuverts().Num() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1DepartsTable, FHotPointTR1Test, "HotPoint.TR1.Departs.Table", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointTR1DepartsTable::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	UHotPointDepartsExtraction::ForcerActive(TOptional<bool>());
	UHotPointFilieres::ForcerActives(TOptional<bool>());
	TestTrue(TEXT("la table allume le fourgon et les navettes (T79, 25/12)"), UHotPointFilieres::EstActif());
	TestFalse(TEXT("… et une seule façon à la fois : les départs fixes sont éteints"), UHotPointDepartsExtraction::EstActive());
	TestEqual(TEXT("départs de 10:00, 20:00, 30:00"), HotPointPartieDonnees::ReglageExtractionTexte(TEXT("gd1_fenetres_s")), FString(TEXT("600|1200|1800")));
	TestEqual(TEXT("2 min chacun (GD §1)"), HotPointPartieDonnees::ReglageExtraction(TEXT("gd1_fenetre_duree_s"), 0.f), 120.f);
	TestEqual(TEXT("continu dès 35:00"), HotPointPartieDonnees::ReglageExtraction(TEXT("gd1_continu_s"), 0.f), 2100.f);
	TestEqual(TEXT("rotation toutes les 3 min (L31)"), HotPointPartieDonnees::ReglageExtraction(TEXT("gd1_rotation_s"), 0.f), 180.f);
	// le défaut trouvé le 18/12 : les points de la Ville Neuve n'étaient pas inscrits dans Data/Lieux.csv, le serveur n'en posait aucun
	int32 Points = 0;
	for (const HotPointLieuxGeometrie::FHotPointLieuPose& L : HotPointLieuxGeometrie::LieuxDeLaCarte(TEXT("L_VilleNeuve")))
	{
		Points += L.Ligne.type == FName(TEXT("EXTRACTION")) ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("la Ville Neuve pose ses points d'extraction (%d ; 9 voulus, 3 placés)"), Points), Points >= 3);
	return true;
}

/** Atelier (pas un essai du jeu) : la table livrée des lieux refaite depuis Data/Lieux.csv (T01 : les 3 points d'extraction de la
 *  Ville Neuve y manquaient : le serveur ne les posait jamais). DT_Lieux doit être verrouillée (git lfs lock) avant. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointAtelierTableLieux, "Atelier.CreerTableLieux", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointAtelierTableLieux::RunTest(const FString&)
{
	FString Erreur;
	const bool bFait = HotPointTablesLieux::Lieux().MettreAJourTableLivree(Erreur);
	TestTrue(FString::Printf(TEXT("DT_Lieux refaite d'après Data/Lieux.csv (%s)"), *Erreur), bFait);
	FHotPointLigneLieu Ligne;
	TestTrue(TEXT("EXTRACTION_PORT est un lieu de L_VilleNeuve"), HotPointTablesLieux::TrouverLieu(TEXT("EXTRACTION_PORT"), Ligne) && Ligne.carte == FName(TEXT("L_VilleNeuve")));
	return true;
}

#endif
