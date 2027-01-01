// Essais du calcul de l'expérience (atelier B, chose 7) : HotPoint.TR1.Progression.*  — sans carte ni image.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Piste/HotPointPiste.h"
#include "Progression/HotPointProgression.h"

namespace HotPointTR1ProgEssai
{
	struct FBanc : public HotPointTR1::FMonde
	{
		UHotPointPartie* P = nullptr;
		UHotPointViesPartie* V = nullptr;
		UHotPointCompteurPartie* K = nullptr;
		UHotPointProgressionPartie* X = nullptr;
		FBanc()
		{
			HotPointPartieDonnees::Recharger();
			HotPointProgression::Recharger();
			P = Partie();
			V = UHotPointViesPartie::Get(Monde);
			K = UHotPointCompteurPartie::Get(Monde);
			X = UHotPointProgressionPartie::Get(Monde);
		}
		int32 Ligne(const FHotPointXpPartie* F, const TCHAR* Cle) const
		{
			if (F)
			{
				for (const FHotPointLigneXp& L : F->Lignes)
				{
					if (L.Cle == FName(Cle))
					{
						return L.Xp;
					}
				}
			}
			return 0;
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ProgCourbe, FHotPointTR1Test, "HotPoint.TR1.Progression.Courbe", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ProgCourbe::RunTest(const FString&)
{
	HotPointProgression::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("tables sans erreur"), HotPointProgression::Verifier(Erreurs));
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	TestEqual(TEXT("niveau 2 : 600 XP"), HotPointProgression::XpPourNiveau(2), (int64)600);
	TestEqual(TEXT("niveau 12 : 19 525 XP (L26, +235 par niveau)"), HotPointProgression::XpPourNiveau(12), (int64)19525);
	TestEqual(TEXT("niveau 30 : 112 810 XP (L26, +235 par niveau)"), HotPointProgression::XpPourNiveau(30), (int64)112810);
	TestEqual(TEXT("19 524 XP : niveau 11"), HotPointProgression::Niveau(19524), 11);
	TestEqual(TEXT("19 525 XP : niveau 12 (policier débloqué)"), HotPointProgression::Niveau(19525), 12);
	TestEqual(TEXT("1 000 000 XP : niveau 30 au plus"), HotPointProgression::Niveau(1000000), 30);
	TestEqual(TEXT("réputation : 2 paliers à 112 810 + 25 000"), HotPointProgression::PaliersReputation(112810 + 25000), 2);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ProgReleve, FHotPointTR1Test, "HotPoint.TR1.Progression.Releve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ProgReleve::RunTest(const FString&)
{
	FBanc B;
	if (!TestTrue(TEXT("services"), B.P && B.V && B.K && B.X))
	{
		return false;
	}
	APlayerState* Voleur = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* Flic = B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* Inactif = B.Joueur(EHotPointEquipe::Police, TEXT("Policier2"));
	B.X->ServeurDefinirXpCarriere(Voleur, 18925);   // 600 XP sous le niveau 12 (19 525, +235 par niveau)
	UHotPointPiste::Get(B.Monde)->ServeurDefinirPalier(Voleur, 2);
	B.P->ServeurAllerA(600.f);

	// voleur : 1 200 $ extraits, un allié délivré ; tirer ne rapporte rien
	B.K->ServeurAjouterExtraction(Voleur, 1200);
	TestTrue(TEXT("allié délivré"), B.X->ServeurNoterActe(Voleur, TEXT("ALLIE_DELIVRE")));
	B.X->ServeurNoterActe(Voleur, TEXT("TIR"), 30.f);
	TestFalse(TEXT("un voleur n'a pas l'XP d'une arrestation"), B.X->ServeurNoterActe(Voleur, TEXT("ARRESTATION"), 2.f));

	// policier : arrête deux fois le même voleur (une seule compte), saisit 400 $, deux voleurs morts après sa mise à terre (une excusée)
	B.V->ServeurSignalerArrestationConfirmee(Voleur, { Flic });
	B.V->ServeurRetourEnJeu(Voleur);
	B.V->ServeurSignalerArrestationConfirmee(Voleur, { Flic });
	B.V->ServeurRetourEnJeu(Voleur);
	B.K->ServeurSignalerSaisie(EHotPointSaisie::Arrestation, 400, Flic);
	B.X->ServeurSignalerMortApresTerre(Flic);
	B.X->ServeurSignalerMortApresTerre(Flic);
	B.X->ServeurSignalerMortApresTerre(Flic, true);
	B.X->ServeurSignalerInactif(Inactif);

	B.P->ServeurAllerA(1800.f); // 30:00 : bilan, puis les feuilles
	const FHotPointXpPartie* FV = B.X->GetFeuille(Voleur);
	const FHotPointXpPartie* FF = B.X->GetFeuille(Flic);
	const FHotPointXpPartie* FI = B.X->GetFeuille(Inactif);
	if (!TestTrue(TEXT("trois feuilles"), FV && FF && FI))
	{
		return false;
	}
	// police : 2 × 500 + 400 = 1 400 $ contre 1 200 $ : la police gagne
	TestEqual(TEXT("voleur : butin 1 XP pour 2 $"), B.Ligne(FV, TEXT("BUTIN_EXTRAIT")), 600);
	TestEqual(TEXT("voleur : extraction +300"), B.Ligne(FV, TEXT("EXTRACTION")), 300);
	TestEqual(TEXT("voleur : coup sans alerte, la moitié de l'XP du coup (T23)"), B.Ligne(FV, TEXT("COUP_SANS_ALERTE")), 300);
	TestEqual(TEXT("voleur : allié délivré +200"), B.Ligne(FV, TEXT("ALLIE_DELIVRE")), 200);
	TestEqual(TEXT("voleur : 0 XP pour tirer"), B.Ligne(FV, TEXT("TIR")), 0);
	TestEqual(TEXT("voleur : 30 min à 10 XP par minute"), B.Ligne(FV, TEXT("TEMPS")), 300);
	TestEqual(TEXT("voleur perdant : pas de bonus"), FV->BonusPct, 0);
	TestEqual(TEXT("voleur : 1 700 XP"), FV->XpTotale, 1700);
	TestEqual(TEXT("voleur : niveau 11 → 12 (18 925 + 1 700)"), FV->NiveauApres, 12);
	TestEqual(TEXT("voleur : 3 points de compétence par niveau"), FV->PointsCompetence, 3);

	TestEqual(TEXT("policier : arrestation au palier 2 = 600, une seule fois pour le même voleur"), B.Ligne(FF, TEXT("ARRESTATION")), 600);
	TestEqual(TEXT("policier : butin repris 200"), B.Ligne(FF, TEXT("BUTIN_REPRIS")), 200);
	TestEqual(TEXT("policier : 10 points de service"), FF->PointsService, 10);
	// GD §9 bis : le policier est arrivé 2e, en face d'un voleur seul (0 contre 1 humain) : RENFORT +30 %, additionné à la victoire
	TestEqual(TEXT("policier : victoire +20 % et renfort +30 %"), FF->BonusPct, 50);
	TestEqual(TEXT("policier : malus 2 × 5 % (l'excusé ne compte pas)"), FF->MalusPct, 10);
	TestEqual(TEXT("policier : (600 + 200 + 300) × 1,5 × 0,9 = 1 485"), FF->XpTotale, 1485);
	TestFalse(TEXT("policier : insigne non suspendu (2 morts)"), FF->bInsigneSuspendu);

	TestEqual(TEXT("inactif : pas d'XP de temps"), B.Ligne(FI, TEXT("TEMPS")), 0);
	TestEqual(TEXT("inactif : 0 XP"), FI->XpTotale, 0);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1ProgMalus, FHotPointTR1Test, "HotPoint.TR1.Progression.Malus", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1ProgMalus::RunTest(const FString&)
{
	FBanc B;
	APlayerState* F1 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* F2 = B.Joueur(EHotPointEquipe::Police, TEXT("Policier2"));
	APlayerState* V1 = B.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	B.P->ServeurAllerA(600.f);
	for (int32 I = 0; I < 3; ++I) { B.X->ServeurSignalerMortApresTerre(F1); }
	for (int32 I = 0; I < 12; ++I) { B.X->ServeurSignalerMortApresTerre(F2); }
	B.K->ServeurAjouterExtraction(V1, 100); // les voleurs gagnent : pas de bonus pour la police
	B.P->ServeurAllerA(1800.f);
	const FHotPointXpPartie* A = B.X->GetFeuille(F1);
	const FHotPointXpPartie* C = B.X->GetFeuille(F2);
	TestTrue(TEXT("3 morts : −15 %, insigne suspendu"), A && A->MalusPct == 15 && A->bInsigneSuspendu);
	TestTrue(TEXT("12 morts : plafond −50 %"), C && C->MalusPct == 50);
	TestTrue(TEXT("temps 300 × 0,5 = 150"), C && C->XpTotale == 150);
	const FHotPointXpPartie* FV = B.X->GetFeuille(V1);
	// GD §9 bis : le voleur arrive 3e, face à 2 policiers (0 contre 2 humains) : RENFORT +30 %, additionné à la victoire
	TestTrue(TEXT("voleur gagnant : +20 % et renfort +30 %"), FV && FV->BonusPct == 50);
	return true;
}

} // namespace HotPointTR1ProgEssai

#endif
