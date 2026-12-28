#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Player/HotPointAppuis.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Appuis, "HotPoint.TC4.Appuis", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Appuis::RunTest(const FString& Parameters)
{
	const FVector Sol = FVector::UpVector;
	TestEqual(TEXT("Pas de secousse en rasant le sol"), FHotPointAppuis::Reception(FVector(680, 0, 0), Sol, 595.f), 0.f);
	const float Chute = FHotPointAppuis::Reception(FVector(0, 0, -595), Sol, 595.f);
	TestTrue(TEXT("Réception amortie"), Chute > 0.f && Chute < 1.f);
	TestEqual(TEXT("Chute plafonnée"), FHotPointAppuis::Reception(FVector(0, 0, -2400), Sol, 595.f), 1.f);
	float Phase = 0.f;
	for (int32 Hz : {30, 60, 120})
	{
		FHotPointAppuis Etat;
		auto Avancer = [&](FVector V)
		{
			Etat.Avancer(1.f / Hz, V, FQuat::Identity, Sol, 325.f, 660.f, 2650.f, true, false);
		};
		for (int32 I = 0; I < Hz; ++I) Avancer(FVector(660, 0, 0));
		if (Hz == 30) Phase = Etat.Phase;
		TestTrue(TEXT("Phase de foulée selon la distance"), FMath::IsNearlyEqual(Phase, Etat.Phase, 0.001f));
		Avancer(FVector(0, 660, 0));
		TestTrue(TEXT("Réaction latérale bornée"), Etat.Inclinaison < 0.f && Etat.Inclinaison >= -1.35f);
		Etat.Compression = Chute;
		for (int32 I = 0; I < Hz; ++I) Avancer(FVector::ZeroVector);
		TestTrue(TEXT("Retour au repos sans dérive"), Etat.MainsCm.IsNearlyZero(0.001) &&
			FMath::Abs(Etat.Inclinaison) < 0.001f && Etat.Compression < 0.001f);
	}
	return true;
}
#endif
