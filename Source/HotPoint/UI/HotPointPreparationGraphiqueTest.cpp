#include "UI/HotPointPreparationGraphique.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointPreparationTest, "HotPoint.DA7.Preparation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointPreparationTest::RunTest(const FString&)
{
    FHotPointPreparationGraphique P;
    TestFalse(TEXT("Pas de délai avec le cache prêt"), P.Attendre(1.));
    P.Relever(200);
    P.Relever(50);
    TestEqual(TEXT("File réduite de trois quarts"), P.Progression(), .75f);
    TestTrue(TEXT("Après le chargement, laisser une marge"), P.Attendre(5.));
    P.Relever(300);
    TestEqual(TEXT("Nouveaux travaux"), P.Progression(), 0.f);
    TestFalse(TEXT("Ne pas bloquer le joueur en réseau"), P.Attendre(7.));
    P.Relever(0);
    TestEqual(TEXT("File vide"), P.Progression(), 1.f);
    return true;
}
#endif
