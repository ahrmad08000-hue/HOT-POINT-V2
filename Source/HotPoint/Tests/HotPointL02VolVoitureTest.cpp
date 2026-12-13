// Essai 08.10 et 08.35 « voler une voiture garée avec le joueur du pack ; la police ne vole pas » (04/12, fiche
// TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md (m)) : HotPoint.L02.VolVoiture. Règles pures, sans monde :
//   (1) le camp : un policier ne prend que des voitures de police ; un voleur prend tout ;
//   (2) le maintien : le serveur refuse un vol dont le début n'a pas été vu sur cette voiture (tricheur qui envoie « monter » seul),
//       ou tenu moins longtemps que la table (moins la marge réseau), et l'accepte à la durée de la table.
// Le réseau (serveur dédié + 2 clients, 100 ms, 1 %, tricheurs) est le déroulé `vol` de Tools/joueur.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Player/HotPointJoueurPack.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointL02VolVoitureTest, "HotPoint.L02.VolVoiture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL02VolVoitureTest::RunTest(const FString& Parameters)
{
	using C = UHotPointConduitePack;
	// (1) le camp
	TestTrue(TEXT("policier, voiture civile : refusé"), C::VerifierCamp(EHotPointEquipe::Police, false).Contains(TEXT("voitures de police")));
	TestTrue(TEXT("policier, voiture de police : permis"), C::VerifierCamp(EHotPointEquipe::Police, true).IsEmpty());
	TestTrue(TEXT("voleur, voiture civile : permis"), C::VerifierCamp(EHotPointEquipe::Bandit, false).IsEmpty());
	TestTrue(TEXT("voleur, voiture de police : permis"), C::VerifierCamp(EHotPointEquipe::Bandit, true).IsEmpty());

	// (2) le maintien (durée 2 s, marge 0,2 s)
	const float Duree = 2.f;
	TestTrue(TEXT("début jamais vu sur cette voiture : refusé"), C::VerifierVolTenu(false, 5.0, Duree, C::ToleranceVolS).Contains(TEXT("sans maintien")));
	TestTrue(TEXT("tenu 1,0 s : refusé"), C::VerifierVolTenu(true, 1.0, Duree, C::ToleranceVolS).Contains(TEXT("trop court")));
	TestTrue(TEXT("tenu 1,7 s : refusé"), C::VerifierVolTenu(true, 1.7, Duree, C::ToleranceVolS).Contains(TEXT("trop court")));
	TestTrue(TEXT("tenu 1,85 s (marge réseau) : permis"), C::VerifierVolTenu(true, 1.85, Duree, C::ToleranceVolS).IsEmpty());
	TestTrue(TEXT("tenu 2,0 s : permis"), C::VerifierVolTenu(true, 2.0, Duree, C::ToleranceVolS).IsEmpty());
	return true;
}

#endif
