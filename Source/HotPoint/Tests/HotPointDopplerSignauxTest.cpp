#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS
#include "Vehicles/Voiture/HotPointSonVoitureBanque.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointDopplerSignauxTest, "HotPoint.SonsVoitures.DopplerSignaux",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointDopplerSignauxTest::RunTest(const FString& Parameters)
{
	FHotPointReglagesSonVoiture R;
	R.DopplerMax = 1.35f;
	TestEqual(TEXT("Éloignement brutal"), R.BornerDoppler(-2.f), 1.f / R.DopplerMax);
	TestEqual(TEXT("Approche brutale"), R.BornerDoppler(6.f), R.DopplerMax);
	TestEqual(TEXT("Passage ordinaire"), R.BornerDoppler(1.088f), 1.088f);
	TestEqual(TEXT("Au repos"), R.BornerDoppler(1.f), 1.f);
	R.DopplerMax = 0.f;
	TestEqual(TEXT("Un plafond invalide neutralise l'effet"), R.BornerDoppler(0.5f), 1.f);
	return true;
}
#endif
