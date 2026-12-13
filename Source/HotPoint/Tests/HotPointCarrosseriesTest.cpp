// Essais automatiques des carrosseries 3D des 20 voitures choisies (Data/Carrosseries.csv, HotPointCarrosserie.h) :
//   HotPoint.Carrosseries.Tableau : chaque ligne est une voiture des deux tableaux du paquet ; le repère recopié dans le tableau (essieux,
//                                   voie, centre des roues) est encore celui de DVK_CarGeometry.csv (sinon la carrosserie ne tombe plus
//                                   sur ses roues : il faut la refaire) ; le maillage se charge ; sa taille va avec ses roues (porte-à-faux
//                                   devant et derrière les essieux, largeur, bas de caisse au-dessus du sol, toit).
//   HotPoint.Carrosseries.Voiture : une voiture posée dans une carte vide (pas de BeginPlay : la conduite du paquet place la carrosserie) :
//                                   chacune des 20 voitures prend sa carrosserie (la boîte cachée), à (0, 0, -55 cm) sans mise à l'échelle,
//                                   c'est-à-dire sur les roues du paquet ; une voiture sans carrosserie (car_059, la Police du paquet) garde
//                                   sa boîte.
//   HotPoint.Carrosseries.Poursuite : la place de chaque carrosserie sur les roues de la conduite neuve (ligne DEFAUT) : ses essieux sur les
//                                   attaches, le centre de ses roues au repos sur celui de la conduite neuve, la voie à ±10 % ; le choix du
//                                   dessin d'après le camp (une police sur la voiture du départ, un dessin de bandit, prend la ligne POLICE).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationEditorCommon.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"
#include "HotPoint.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"

namespace HotPointCarrosseriesTest
{
	/** DVK_CarGeometry.csv : nom → colonne → valeur */
	static TMap<FString, TMap<FString, FString>> Geometrie()
	{
		TMap<FString, TMap<FString, FString>> Lignes;
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectPluginsDir() / TEXT("DriftVehicleKit") / TEXT("DVK_CarGeometry.csv"))))
		{
			return Lignes;
		}
		const FCsvParser Lecteur(Texte);
		const FCsvParser::FRows& Rangs = Lecteur.GetRows();
		for (int32 Index = 1; Index < Rangs.Num(); ++Index)
		{
			TMap<FString, FString>& L = Lignes.Add(Rangs[Index][0]);
			for (int32 Col = 1; Col < Rangs[Index].Num() && Col < Rangs[0].Num(); ++Col)
			{
				L.Add(Rangs[0][Col], Rangs[Index][Col]);
			}
		}
		return Lignes;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCarrosseriesTableauTest, "HotPoint.Carrosseries.Tableau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCarrosseriesTableauTest::RunTest(const FString& Parameters)
{
	const TMap<FName, FHotPointCarrosserie> Toutes = HotPointCarrosserie::Toutes();
	TestEqual(TEXT("Carrosseries : 20 voitures, plus POLICE et BANDIT (Data/Carrosseries.csv), plus 30 rares (la Saccade passée dans la rue le 06/12) (Data/CarrosseriesRares.csv), plus 2 polices et 10 civiles des packs Vehicles_Vol1 et CitySampleVehicles"), Toutes.Num(), 64);
	int32 Police = 0, Bandit = 0, Rares = 0, Civiles = 0;
	for (const TPair<FName, FHotPointCarrosserie>& Paire : Toutes)
	{
		Police += Paire.Value.Camp == TEXT("police") ? 1 : 0;
		Bandit += Paire.Value.Camp == TEXT("bandit") ? 1 : 0;
		Rares += Paire.Value.Camp == TEXT("rare") ? 1 : 0;
		Civiles += Paire.Value.Camp == TEXT("civil") ? 1 : 0;
	}
	TestEqual(TEXT("Carrosseries : 30 voitures rares"), Rares, 30);
	TestEqual(TEXT("Carrosseries : 10 dessins de police, les Kestrane Sentinelle et Rempart des packs et la ligne POLICE"), Police, 13);
	TestEqual(TEXT("Carrosseries : 10 voitures civiles des packs (berlines, taxis, break, 3 portes, monospaces, 4x4, coupé)"), Civiles, 10);
	TestEqual(TEXT("Carrosseries : 10 dessins de bandits et la ligne BANDIT"), Bandit, 11);
	const TMap<FString, TMap<FString, FString>> Geo = HotPointCarrosseriesTest::Geometrie();
	TestTrue(TEXT("Carrosseries : DVK_CarGeometry.csv se lit"), Geo.Num() > 20);
	for (const TPair<FName, FHotPointCarrosserie>& Paire : Toutes)
	{
		const FString Nom = Paire.Key.ToString();
		const FHotPointCarrosserie& C = Paire.Value;
		if (Nom == TEXT("POLICE") || Nom == TEXT("BANDIT"))
		{
			// une ligne de camp : le maillage d'une des 20 voitures, de ce camp
			bool bTrouve = false;
			for (const TPair<FName, FHotPointCarrosserie>& Autre : Toutes)
			{
				bTrouve |= Autre.Key != Paire.Key && Autre.Value.Maillage == C.Maillage && Autre.Value.Camp == C.Camp;
			}
			TestTrue(*FString::Printf(TEXT("Carrosseries : %s est le dessin d'une voiture de ce camp (%s)"), *Nom, *C.Camp), bTrouve && C.Camp == Nom.ToLower());
			continue;
		}
		const TMap<FString, FString>* G = Geo.Find(Nom);
		if (!TestNotNull(*FString::Printf(TEXT("Carrosseries : %s est dans DVK_CarGeometry.csv"), *Nom), G))
		{
			continue;
		}
		auto Valeur = [G](const TCHAR* Col) { const FString* V = G->Find(Col); return V ? FCString::Atof(**V) : -1.f; };
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, essieu avant du tableau = celui du paquet"), *Nom), C.EssieuAvantCm, Valeur(TEXT("FrontAxleXCm")), 0.05f);
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, essieu arrière du tableau = celui du paquet"), *Nom), C.EssieuArriereCm, Valeur(TEXT("RearAxleXCm")), 0.05f);
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, voie avant du tableau = celle du paquet"), *Nom), C.VoieAvantCm, Valeur(TEXT("FrontTrackCm")), 0.05f);
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, centre des roues du tableau = celui du paquet"), *Nom), C.CentreRoueZCm, Valeur(TEXT("WheelCenterZCm")), 0.05f);

		if (C.Maillage.IsNull())
		{
			// une voiture rare : seulement sa voiture détaillée (HotPoint.TC1.Rares)
			TestFalse(*FString::Printf(TEXT("Carrosseries : %s, voiture rare avec sa voiture détaillée"), *Nom), C.Modele3D.IsNull());
			continue;
		}
		const UStaticMesh* Mesh = Cast<UStaticMesh>(C.Maillage.TryLoad());
		if (!TestNotNull(*FString::Printf(TEXT("Carrosseries : %s, le maillage %s se charge"), *Nom, *C.Maillage.ToString()), Mesh))
		{
			continue;
		}
		const FBox Boite = Mesh->GetBoundingBox();
		AddInfo(FString::Printf(TEXT("%s : X %.0f..%.0f, Y %.0f..%.0f, Z %.0f..%.0f cm (essieux %.0f / %.0f, voie %.0f, centre des roues %.0f)"), *Nom,
			Boite.Min.X, Boite.Max.X, Boite.Min.Y, Boite.Max.Y, Boite.Min.Z, Boite.Max.Z, C.EssieuArriereCm, C.EssieuAvantCm, C.VoieAvantCm, C.CentreRoueZCm));
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, au moins 40 cm de carrosserie devant l'essieu avant"), *Nom), Boite.Max.X > C.EssieuAvantCm + 40.f);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, au moins 40 cm de carrosserie derrière l'essieu arrière"), *Nom), Boite.Min.X < C.EssieuArriereCm - 40.f);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, plus large que la voie, moins de 2,3 m"), *Nom), Boite.Max.Y - Boite.Min.Y > C.VoieAvantCm && Boite.Max.Y - Boite.Min.Y < 230.f);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, centrée en Y (à 2 cm près)"), *Nom), FMath::Abs(Boite.Max.Y + Boite.Min.Y) < 4.f);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, le bas de caisse au-dessus du sol, sous le centre des roues"), *Nom), Boite.Min.Z > -1.f && Boite.Min.Z < C.CentreRoueZCm);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, le toit entre 1 et 1,6 m"), *Nom), Boite.Max.Z > 100.f && Boite.Max.Z < 160.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCarrosseriesVoitureTest, "HotPoint.Carrosseries.Voiture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCarrosseriesVoitureTest::RunTest(const FString& Parameters)
{
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Nouvelle carte de test"), Monde))
	{
		return false;
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointVoiture* Voiture = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)), Param);
	if (!TestNotNull(TEXT("Voiture posée"), Voiture) || !TestNotNull(TEXT("Carrosserie 3D"), Voiture->GetCaisse3D()) || !TestNotNull(TEXT("Boîte"), Voiture->GetBoite()))
	{
		return false;
	}
	for (const TPair<FName, FHotPointCarrosserie>& Paire : HotPointCarrosserie::Toutes())
	{
		const FString Nom = Paire.Key.ToString();
		if (Nom == TEXT("POLICE") || Nom == TEXT("BANDIT"))
		{
			continue;
		}
		if (!TestTrue(*FString::Printf(TEXT("Carrosseries : la voiture devient %s"), *Nom), Voiture->ChoisirVoiture(Nom)))
		{
			continue;
		}
		TestFalse(*FString::Printf(TEXT("Carrosseries : %s, la boîte est cachée"), *Nom), Voiture->GetBoite()->IsVisible());
		// TC1 (S2, 11/11) : la voiture détaillée de MODELES_3D prend la place de la carrosserie simple quand son modèle existe
		if (const UHotPointVisuel3D* Visuel = Voiture->GetVisuel3D())
		{
			TestFalse(*FString::Printf(TEXT("Carrosseries : %s, voiture détaillée : la carrosserie simple est cachée"), *Nom), Voiture->GetCaisse3D()->IsVisible());
			TestTrue(*FString::Printf(TEXT("Carrosseries : %s, voiture détaillée posée sur les roues du paquet (0, 0, -55 cm), sans mise à l'échelle"), *Nom),
				Visuel->GetRelativeLocation().Equals(FVector(0.0, 0.0, -55.0), 0.01) && Visuel->GetRelativeScale3D().Equals(FVector::OneVector, 1e-4));
			continue;
		}
		const UStaticMeshComponent* Caisse = Voiture->GetCaisse3D();
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s a son maillage, visible"), *Nom), Caisse->GetStaticMesh() != nullptr && Caisse->IsVisible());
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, le maillage est celui du tableau"), *Nom),
			Caisse->GetStaticMesh() && FSoftObjectPath(Caisse->GetStaticMesh()) == Paire.Value.Maillage);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, posée sur les roues du paquet (0, 0, -55 cm), sans mise à l'échelle"), *Nom),
			Caisse->GetRelativeLocation().Equals(FVector(0.0, 0.0, -55.0), 0.01) && Caisse->GetRelativeScale3D().Equals(FVector::OneVector, 1e-4));
	}
	// car_059 : la ligne « Police » du paquet porte désormais la Kestrane Sentinelle (berline de police du pack Vehicles_Vol1, 13/11)
	TestTrue(TEXT("Carrosseries : la voiture devient car_059 (la Kestrane Sentinelle)"), Voiture->ChoisirVoiture(TEXT("car_059")));
	TestEqual(TEXT("Carrosseries : car_059 est la Kestrane Sentinelle"), Voiture->GetNomCarrosserie(), FString(TEXT("Kestrane_Sentinelle")));
	Voiture->Destroy();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCarrosseriesPoursuiteTest, "HotPoint.Carrosseries.Poursuite", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCarrosseriesPoursuiteTest::RunTest(const FString& Parameters)
{
	// la ligne DEFAUT d'aujourd'hui : attaches à ±135 / ±80 cm ; centre des roues au repos : -15 - (32 - 1300 × 9,81 / 4 / 29000 × 100) + (34 - 18)
	const double DemiEmp = 135.0, DemiVoie = 80.0;
	const double Repos = -15.0 - (32.0 - 1300.0 * 9.81 / (4.0 * 29000.0) * 100.0) + (34.0 - 18.0);
	for (const TPair<FName, FHotPointCarrosserie>& Paire : HotPointCarrosserie::Toutes())
	{
		const FString Nom = Paire.Key.ToString();
		const FHotPointCarrosserie& C = Paire.Value;
		FVector Lieu, Echelle;
		if (!TestTrue(*FString::Printf(TEXT("Carrosseries : %s se pose sur la conduite neuve"), *Nom), HotPointCarrosserie::PlacementPoursuite(C, DemiEmp, DemiVoie, Repos, Lieu, Echelle)))
		{
			continue;
		}
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, essieu avant sur l'attache avant"), *Nom), Lieu.X + Echelle.X * C.EssieuAvantCm, DemiEmp, 0.01);
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, essieu arrière sur l'attache arrière"), *Nom), Lieu.X + Echelle.X * C.EssieuArriereCm, -DemiEmp, 0.01);
		TestNearlyEqual(*FString::Printf(TEXT("Carrosseries : %s, centre des roues au repos"), *Nom), Lieu.Z + Echelle.Z * C.CentreRoueZCm, Repos, 0.01);
		TestTrue(*FString::Printf(TEXT("Carrosseries : %s, voie à ±10 %% de l'échelle, mise à l'échelle 0,8 à 1,25"), *Nom),
			Echelle.Y >= 0.9 * Echelle.X - 1e-6 && Echelle.Y <= 1.1 * Echelle.X + 1e-6 && Echelle.X > 0.8 && Echelle.X < 1.25);
	}
	const TMap<FName, FHotPointCarrosserie> Toutes = HotPointCarrosserie::Toutes();
	FHotPointCarrosserie C;
	TestTrue(TEXT("Carrosseries : une police sur la Thunderbolt_T40 (dessin de bandit) prend la ligne POLICE"),
		HotPointCarrosserie::Pour(TEXT("Thunderbolt_T40"), TEXT("police"), C) && Toutes.Contains(TEXT("POLICE")) && C.Maillage == Toutes[TEXT("POLICE")].Maillage);
	TestTrue(TEXT("Carrosseries : un bandit sur la Thunderbolt_T40 garde la sienne"),
		HotPointCarrosserie::Pour(TEXT("Thunderbolt_T40"), TEXT("bandit"), C) && C.Maillage == Toutes[TEXT("Thunderbolt_T40")].Maillage);
	TestTrue(TEXT("Carrosseries : une police sur car_039 (dessin de police) garde la sienne"),
		HotPointCarrosserie::Pour(TEXT("car_039"), TEXT("police"), C) && C.Maillage == Toutes[TEXT("car_039")].Maillage);
	TestTrue(TEXT("Carrosseries : une voiture sans camp sur car_039 garde la sienne"),
		HotPointCarrosserie::Pour(TEXT("car_039"), FString(), C) && C.Maillage == Toutes[TEXT("car_039")].Maillage);
	TestTrue(TEXT("Carrosseries : une voiture sans camp sur car_059 est la Kestrane Sentinelle (pack Vehicles_Vol1)"), HotPointCarrosserie::Pour(TEXT("car_059"), FString(), C) && !C.Modele3D.IsNull());
	return true;
}

#endif
