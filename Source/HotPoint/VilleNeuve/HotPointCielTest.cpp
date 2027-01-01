// Essais automatiques de l'heure et de la météo de la ville neuve (fiche TM3, TM3g « heure et météo ») :
//   HotPoint.TM3.Ciel.Soleil   : lever et coucher à l'horizon, midi plein sud et haut, la nuit sous l'horizon, aucun saut
//   HotPoint.TM3.Ciel.Heure    : l'heure avance au rythme d'une journée en 48 minutes et repasse par minuit
//   HotPoint.TM3.Ciel.Horloge  : le texte de l'horloge à l'écran (« 21:34 », minuit = 00:00)
//   HotPoint.TM3.Ciel.Meteos   : Meteo.csv se lit (5 météos, mêmes chiffres que les valeurs de repli) ; le mélange va de A à B
//   HotPoint.TM3.Ciel.Eclairage : le ciel peint existe en version « Is Sky » opaque (sinon il n'éclaire plus la ville), mêmes réglages
// Le serveur décide : toutes les machines calculent la même heure et la même météo à partir des mêmes propriétés répliquées
// (ces fonctions sont pures : mêmes entrées, même résultat).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "PNJ/HotPointPnjTables.h"
#include "VilleNeuve/HotPointCiel.h"
#include "VilleNeuve/HotPointImage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielNuit, "HotPoint.TM3.Ciel.Nuit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielNuit::RunTest(const FString& Parameters)
{
	for (float Gris : {0.f, .5f, 1.f})
	{
		const float Nuit = HotPointImage::PartCiel(true, true, 0.f, Gris);
		TestTrue(TEXT("Nuit sans Lumen, ciel limité en intérieur"), Nuit >= .239f && Nuit <= .25f);
		for (int32 i = 0; i <= 20; ++i)
		{
			const float Jour = i / 20.f;
			TestEqual(TEXT("Avec Lumen"), HotPointImage::PartCiel(false, true, Jour, Gris), 1.f);
			TestEqual(TEXT("Retour au réglage initial"), HotPointImage::PartCiel(true, false, Jour, Gris),
				FMath::Lerp(.21f - .09f * Gris, .58f, Jour));
			TestTrue(TEXT("Transition continue et même plein jour"),
				FMath::IsNearlyEqual(HotPointImage::PartCiel(true, true, Jour, Gris), Nuit + (.58f - Nuit) * Jour, .00001f));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielSoleil, "HotPoint.TM3.Ciel.Soleil",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielSoleil::RunTest(const FString& Parameters)
{
	float E = 0.f, A = 0.f;
	AHotPointCiel::PositionSoleil(6.5f, E, A);
	TestTrue(TEXT("lever : à l'horizon"), FMath::Abs(E) < 0.01f);
	TestTrue(TEXT("lever : à l'est"), A > 90.f && A < 130.f);
	AHotPointCiel::PositionSoleil(13.5f, E, A);
	TestTrue(TEXT("midi et demi : haut"), E > 60.f);
	TestTrue(TEXT("midi et demi : plein sud"), FMath::Abs(A - 180.f) < 1.f);
	AHotPointCiel::PositionSoleil(20.5f, E, A);
	TestTrue(TEXT("coucher : à l'horizon"), FMath::Abs(E) < 0.01f);
	TestTrue(TEXT("coucher : à l'ouest-sud-ouest, sur la mer"), A > 230.f && A < 270.f);
	AHotPointCiel::PositionSoleil(2.f, E, A);
	TestTrue(TEXT("nuit : sous l'horizon"), E < -10.f);
	float Avant = 0.f, Az = 0.f;
	AHotPointCiel::PositionSoleil(0.f, Avant, Az);
	for (int32 k = 1; k <= 24 * 60; ++k)
	{
		float Ek = 0.f;
		AHotPointCiel::PositionSoleil(k / 60.f, Ek, Az);
		if (!TestTrue(FString::Printf(TEXT("aucun saut à %d min"), k), FMath::Abs(Ek - Avant) < 0.6f))
		{
			break;
		}
		Avant = Ek;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielHeure, "HotPoint.TM3.Ciel.Heure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielHeure::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("au départ"), FMath::IsNearlyEqual(AHotPointCiel::HeureA(18.5f, 100.0, 100.0, 48.f), 18.5f, 1e-4f));
	TestTrue(TEXT("2 minutes réelles = 1 heure"), FMath::IsNearlyEqual(AHotPointCiel::HeureA(18.5f, 100.0, 220.0, 48.f), 19.5f, 1e-3f));
	TestTrue(TEXT("passe minuit"), FMath::IsNearlyEqual(AHotPointCiel::HeureA(23.f, 0.0, 240.0, 48.f), 1.f, 1e-3f));
	TestTrue(TEXT("une journée en 48 minutes"), FMath::IsNearlyEqual(AHotPointCiel::HeureA(7.f, 0.0, 48.0 * 60.0, 48.f), 7.f, 1e-3f));
	return true;
}

// DA9 (01/01/2027) : une partie commence en fin d'après-midi et seules ses 13 dernières minutes (sur 40) sont dans la nuit.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielPartie, "HotPoint.TM3.Ciel.Partie",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielPartie::RunTest(const FString& Parameters)
{
	const IConsoleVariable* Depart = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Ciel.HeureDepart"));
	const IConsoleVariable* Journee = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Ciel.MinutesParJour"));
	const float H0 = Depart ? Depart->GetFloat() : 18.5f;
	const float Minutes = Journee && Journee->GetFloat() > 0.f ? Journee->GetFloat() : 120.f;   // 120 : la journée posée sur la carte
	float Nuit = -1.f;
	for (int32 s = 0; s <= 45 * 60 && Nuit < 0.f; ++s)
	{
		float E = 0.f, A = 0.f;
		AHotPointCiel::PositionSoleil(AHotPointCiel::HeureA(H0, 0.0, s, Minutes), E, A);
		if (E < -2.f) { Nuit = s / 60.f; }          // le même seuil que la nuit à l'écran (Appliquer, bNuit)
	}
	TestTrue(FString::Printf(TEXT("la nuit tombe à la minute %.1f (attendu 26 à 28 : 13 min de nuit sur 40)"), Nuit), Nuit >= 26.f && Nuit <= 28.f);

	const float NuitFoule = (HotPointPnjTables::Foule().nuit_debut_h - H0) * Minutes / 24.f;
	TestTrue(FString::Printf(TEXT("passants et badge de nuit à la minute %.1f (après la nuit, avant la 32e)"), NuitFoule),
		NuitFoule >= Nuit && NuitFoule <= 32.f);

	// la météo garde son rythme en vraies minutes, et la table de repli suit le fichier
	FString Csv;
	FFileHelper::LoadFileToString(Csv, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Meteo.csv")));
	const TArray<FHotPointMeteo> Lues = AHotPointCiel::LireMeteos(Csv);
	const TArray<FHotPointMeteo> Repli = AHotPointCiel::MeteosParDefaut();
	if (TestTrue(TEXT("Meteo.csv lu"), Lues.Num() > 0))
	{
		TestTrue(FString::Printf(TEXT("soleil : %.1f min au moins (attendu 20)"), Lues[0].DureeMinH * Minutes / 24.f),
			FMath::IsNearlyEqual(Lues[0].DureeMinH * Minutes / 24.f, 20.f, 0.5f));
		TestTrue(FString::Printf(TEXT("soleil : %.1f min au plus (attendu 50)"), Lues[0].DureeMaxH * Minutes / 24.f),
			FMath::IsNearlyEqual(Lues[0].DureeMaxH * Minutes / 24.f, 50.f, 0.5f));
	}
	for (int32 i = 0; i < FMath::Min(Lues.Num(), Repli.Num()); ++i)
	{
		TestTrue(TEXT("même durée minimale que le repli"), FMath::IsNearlyEqual(Lues[i].DureeMinH, Repli[i].DureeMinH, 0.001f));
		TestTrue(TEXT("même durée maximale que le repli"), FMath::IsNearlyEqual(Lues[i].DureeMaxH, Repli[i].DureeMaxH, 0.001f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielMeteos, "HotPoint.TM3.Ciel.Meteos",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielMeteos::RunTest(const FString& Parameters)
{
	FString Csv;
	TestTrue(TEXT("Meteo.csv présent"), FFileHelper::LoadFileToString(Csv, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Meteo.csv"))));
	const TArray<FHotPointMeteo> Lues = AHotPointCiel::LireMeteos(Csv);
	const TArray<FHotPointMeteo> Repli = AHotPointCiel::MeteosParDefaut();
	TestEqual(TEXT("5 météos"), Lues.Num(), 5);
	for (int32 i = 0; i < FMath::Min(Lues.Num(), Repli.Num()); ++i)
	{
		TestEqual(TEXT("même nom que le repli"), Lues[i].Nom, Repli[i].Nom);
		TestTrue(TEXT("même pluie que le repli"), FMath::IsNearlyEqual(Lues[i].Pluie, Repli[i].Pluie));
		TestTrue(TEXT("même brume que le repli"), FMath::IsNearlyEqual(Lues[i].Brume, Repli[i].Brume));
		TestTrue(TEXT("même exposition que le repli"), FMath::IsNearlyEqual(Lues[i].Exposition, Repli[i].Exposition));
		TestTrue(TEXT("même gris que le repli"), FMath::IsNearlyEqual(Lues[i].Gris, Repli[i].Gris));
	}
	if (Repli.Num() >= 3)
	{
		const FHotPointMeteo M0 = FHotPointMeteo::Melange(Repli[0], Repli[2], 0.f);
		const FHotPointMeteo M1 = FHotPointMeteo::Melange(Repli[0], Repli[2], 1.f);
		const FHotPointMeteo Mi = FHotPointMeteo::Melange(Repli[0], Repli[2], 0.5f);
		TestTrue(TEXT("mélange à 0 : A"), FMath::IsNearlyEqual(M0.Pluie, Repli[0].Pluie));
		TestTrue(TEXT("mélange à 1 : B"), FMath::IsNearlyEqual(M1.Pluie, Repli[2].Pluie));
		TestTrue(TEXT("mélange à 0,5 : entre les deux"), Mi.Brume > Repli[0].Brume && Mi.Brume < Repli[2].Brume);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielHorloge, "HotPoint.TM3.Ciel.Horloge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielHorloge::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("21 h 34"), AHotPointCiel::TexteHeure(21.f + 34.f / 60.f + 0.001f), FString(TEXT("21:34")));
	TestEqual(TEXT("minuit"), AHotPointCiel::TexteHeure(0.f), FString(TEXT("00:00")));
	TestEqual(TEXT("juste avant minuit"), AHotPointCiel::TexteHeure(23.999f), FString(TEXT("23:59")));
	TestEqual(TEXT("24 h = minuit"), AHotPointCiel::TexteHeure(24.f), FString(TEXT("00:00")));
	TestEqual(TEXT("le matin"), AHotPointCiel::TexteHeure(7.5f), FString(TEXT("07:30")));
	TestEqual(TEXT("après minuit (26 h)"), AHotPointCiel::TexteHeure(26.25f), FString(TEXT("02:15")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielVolume, "HotPoint.TM3.Ciel.Volume",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielVolume::RunTest(const FString& Parameters)
{
	FHotPointVolumeLumiere V;
	TestTrue(TEXT("au départ"), V.Avancer(FVector::ZeroVector, 0.0));
	TestFalse(TEXT("pas deux de suite"), V.Avancer(FVector::ZeroVector, 0.1));
	TestTrue(TEXT("une dernière fois, le détail chargé"), V.Avancer(FVector::ZeroVector, 1.6));
	int32 Immobile = 0;
	for (int32 k = 0; k < 600; ++k) { Immobile += V.Avancer(FVector(k % 7, 0, 0), 2.0 + k * 0.1) ? 1 : 0; }
	TestEqual(TEXT("immobile une minute : rien"), Immobile, 0);
	TestTrue(TEXT("réapparition loin : tout de suite"), V.Avancer(FVector(50000.0, 0, 0), 62.0));
	int32 Route = 0;
	for (int32 k = 0; k < 600; ++k) { Route += V.Avancer(FVector(50000.0 + 400.0 * k, 0, 0), 62.1 + k * 0.1) ? 1 : 0; }
	TestTrue(TEXT("une minute à 144 km/h : une fois par seconde au plus"), Route >= 20 && Route <= 60);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielChaussee, "HotPoint.TM3.Ciel.Chaussee",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielChaussee::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Sol initial borne"), AHotPointCiel::EauResiduelle(-1.0, 1.1f), 1.f);
	TestEqual(TEXT("Arrivee apres une minute"), AHotPointCiel::EauResiduelle(60.0, 0.96f), 0.76f, 0.001f);
	TestEqual(TEXT("Sol sec apres cinq minutes"), AHotPointCiel::EauResiduelle(300.0, 1.f), 0.f);
	TestEqual(TEXT("Depart a sec"), AHotPointCiel::EauResiduelle(0.0, 0.f), 0.f);
	TestEqual(TEXT("Pluie, 30 secondes"), AHotPointCiel::EvoluerHumidite(0.f, 1.f, 30.f, false), 0.5f, 0.001f);
	TestEqual(TEXT("Séchage, 30 secondes"), AHotPointCiel::EvoluerHumidite(1.f, 0.f, 30.f, false), 0.9f, 0.001f);
	TestEqual(TEXT("Pas de dépassement"), AHotPointCiel::EvoluerHumidite(0.1f, 0.f, 60.f, false), 0.f);
	TestEqual(TEXT("Changement instantané"), AHotPointCiel::EvoluerHumidite(0.f, 2.f, 0.f, true), 1.f);
	return true;
}

// TG3 (26/12) : le moteur n'éclaire la ville qu'avec un ciel « Is Sky », opaque et sans éclairage ; et chaque réglage envoyé au ciel
// visible doit exister dans celui qui éclaire, sinon les deux ciels se séparent sans prévenir
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCielEclairage, "HotPoint.TM3.Ciel.Eclairage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointCielEclairage::RunTest(const FString& Parameters)
{
	const UMaterial* Vu = LoadObject<UMaterial>(nullptr, TEXT("/Game/HotPoint/Style/Ciel/M_HP_Nuages.M_HP_Nuages"));
	const UMaterial* Eclaire = LoadObject<UMaterial>(nullptr, TEXT("/Game/HotPoint/Style/Ciel/M_HP_CielEclairage.M_HP_CielEclairage"));
	if (!TestNotNull(TEXT("ciel visible"), Vu) || !TestNotNull(TEXT("ciel qui éclaire"), Eclaire))
	{
		return false;
	}
	TestTrue(TEXT("matière de ciel (Is Sky)"), Eclaire->bIsSky);
	TestTrue(TEXT("opaque"), Eclaire->GetBlendMode() == BLEND_Opaque);
	TestTrue(TEXT("sans éclairage"), Eclaire->GetShadingModels().IsUnlit());
	float Neutre = 0.f;
	TestTrue(TEXT("réglage Neutre (sinon la route bleuit)"), Eclaire->GetScalarParameterValue(FName(TEXT("Neutre")), Neutre));
	for (const TCHAR* Nom : { TEXT("Naturel"), TEXT("Presence"), TEXT("Bleu"), TEXT("Transmission"), TEXT("Decalage") })
	{
		float A = 0.f, B = 0.f;
		TestTrue(FString::Printf(TEXT("réglage %s des deux côtés"), Nom), Vu->GetScalarParameterValue(FName(Nom), A) && Eclaire->GetScalarParameterValue(FName(Nom), B));
	}
	for (const TCHAR* Nom : { TEXT("Teinte"), TEXT("Horizon"), TEXT("Zenith"), TEXT("Soleil") })
	{
		FLinearColor A, B;
		TestTrue(FString::Printf(TEXT("couleur %s des deux côtés"), Nom), Vu->GetVectorParameterValue(FName(Nom), A) && Eclaire->GetVectorParameterValue(FName(Nom), B));
	}
	return true;
}

#include "VilleNeuve/HotPointImage.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointImageTest, "HotPoint.TG4.Image",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointImageTest::RunTest(const FString& Parameters)
{
	FPostProcessSettings Base;
	Base.MotionBlurTargetFPS = 24;
	Base.bOverride_LocalExposureDetailStrength = true;
	Base.LocalExposureDetailStrength = 0.9f;
	FPostProcessSettings Image = Base;
	HotPointImage::Appliquer(Image, Base, true, 1.f, 0.f, 0.f);
	const float Jour = Image.LocalExposureHighlightContrastScale;
	const float Sec = Image.LumenReflectionQuality;
	TestTrue(TEXT("plein jour"), Image.bOverride_LocalExposureHighlightContrastScale && Jour < 0.8f);
	TestTrue(TEXT("flou borné"), Image.bOverride_MotionBlurTargetFPS && Image.MotionBlurTargetFPS == 48 &&
		Image.bOverride_MotionBlurMax && Image.MotionBlurMax < 3.f);
	TestEqual(TEXT("la caméra garde la quantité de flou"), Image.MotionBlurAmount, Base.MotionBlurAmount);
	HotPointImage::Appliquer(Image, Base, true, -1.f, 2.f, 2.f);
	TestTrue(TEXT("nuit et pluie"), Image.LocalExposureHighlightContrastScale > Jour &&
		Image.LumenReflectionQuality > Sec && Image.LumenReflectionQuality <= 1.2f);
	HotPointImage::Appliquer(Image, Base, false, 1.f, 0.f, 0.f);
	TestTrue(TEXT("retour aux choix du volume"), Image.bOverride_LocalExposureDetailStrength &&
		Image.LocalExposureDetailStrength == Base.LocalExposureDetailStrength &&
		Image.MotionBlurTargetFPS == Base.MotionBlurTargetFPS &&
		Image.bOverride_MotionBlurMax == Base.bOverride_MotionBlurMax &&
		Image.bOverride_LumenReflectionQuality == Base.bOverride_LumenReflectionQuality &&
		Image.LumenMaxRoughnessToTraceReflections == Base.LumenMaxRoughnessToTraceReflections);
	return true;
}

#endif
