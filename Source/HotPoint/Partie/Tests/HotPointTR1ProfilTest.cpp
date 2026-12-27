// T01 (18/12, Claude chef) : la fin de partie écrite au profil du serveur (XP du camp, niveau, argent) : HotPoint.TR1.Profil.*
// Sans carte ni image : des joueurs sans personnage, à qui l'essai pose un salon (le profil).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Economie/HotPointEconomie.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointProfilPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointSalon.h"

namespace HotPointTR1ProfilEssai
{
	UHotPointSalon* PoserSalon(APlayerState* PS)
	{
		UHotPointSalon* S = NewObject<UHotPointSalon>(PS, TEXT("SalonEssai"));
		S->RegisterComponent();
		return S;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ProfilFin, FHotPointTR1Test, "HotPoint.TR1.Profil.Fin", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointTR1ProfilFin::RunTest(const FString&)
{
	using namespace HotPointTR1ProfilEssai;
	HotPointPartieDonnees::Recharger();
	HotPointTR1::FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(W.Monde);
	UHotPointProfilPartie* Pr = UHotPointProfilPartie::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && K && Pr))
	{
		return false;
	}
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("ProfilEssaiVoleur"));
	APlayerState* Flic = W.Joueur(EHotPointEquipe::Police, TEXT("ProfilEssaiPolicier"));
	UHotPointSalon* SV = PoserSalon(Voleur);
	UHotPointSalon* SP = PoserSalon(Flic);
	SV->ServeurDefinirNiveau(false, 3); // un profil d'avant l'XP : niveau 3, aucune XP écrite
	const int32 SaleAvant = SV->GetArgentSale();
	const int32 PropreAvant = SP->GetArgentPropre();
	const int64 XpPolAvant = SP->GetXp(true);

	P->ServeurAllerA(60.f);
	W.Passer(2.f);
	TestTrue(TEXT("le voleur extrait 2 000 $ (compteur)"), K->ServeurAjouterExtraction(Voleur, 2000));
	P->ServeurAllerA(2701.f);
	W.Passer(1.f);

	TestEqual(TEXT("au bilan, les deux profils reçoivent la fin de partie"), Pr->GetEcrits(), 2);
	TestEqual(TEXT("voleur : les 2 000 $ extraits arrivent en argent sale"), SV->GetArgentSale() - SaleAvant, 2000);
	TestTrue(FString::Printf(TEXT("voleur : son XP part du bas de son niveau 3 et monte (%lld > %lld)"), SV->GetXp(false), HotPointProgression::XpPourNiveau(3)),
		SV->GetXp(false) > HotPointProgression::XpPourNiveau(3));
	TestTrue(TEXT("voleur : jamais redescendu sous son niveau"), SV->GetNiveau(false) >= 3);
	TestEqual(TEXT("voleur : niveau = celui de son XP"), SV->GetNiveau(false), FMath::Max(3, HotPointProgression::Niveau(SV->GetXp(false))));
	TestTrue(TEXT("policier : de l'XP aussi (temps de service)"), SP->GetXp(true) >= XpPolAvant);
	const FHotPointXpPartie* FP = UHotPointProgressionPartie::Get(W.Monde)->GetFeuille(Flic);
	const FHotPointLigneXp* TP = FP ? FP->Lignes.FindByPredicate([](const FHotPointLigneXp& X) { return X.Cle == TEXT("TEMPS"); }) : nullptr;
	TestEqual(TEXT("policier : aucune saisie, mais la solde de ses minutes de service (T107), avec son renfort (GD §9 bis)"), SP->GetArgentPropre() - PropreAvant,
		HotPointEconomie::Part(HotPointEconomie::Solde(TP ? TP->Nombre : 0, 0, 0), 100.f + (P->EstRenfort(Flic) ? UHotPointPartie::RenfortPct() : 0)));
	TestTrue(TEXT("… et elle n'est pas nulle"), SP->GetArgentPropre() > PropreAvant);
	W.Passer(5.f);
	TestEqual(TEXT("une seule écriture par partie"), SV->GetArgentSale() - SaleAvant, 2000);

	UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_ProfilEssaiVoleur"), 0);
	UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_ProfilEssaiPolicier"), 0);
	return true;
}

#endif
