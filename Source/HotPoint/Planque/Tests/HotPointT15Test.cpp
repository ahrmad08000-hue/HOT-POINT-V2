// T15 (25/12) : la planque et le commissariat : tables, conditions, chantiers, projet, blanchiment, logement
// (fiche TASKS/T13-T15-competences-planque.md).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Competences/HotPointCompetences.h"
#include "Core/HotPointEtatJoueur.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Planque/HotPointPlanque.h"
#include "Progression/HotPointProgression.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointSalon.h"

namespace HotPointT13 { AHotPointEtatJoueur* Joueur(HotPointTR1::FMonde& W, EHotPointEquipe Camp, const TCHAR* Nom); }

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT15Planque, FHotPointTR1Test, "HotPoint.T15.Planque", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT15Planque::RunTest(const FString&)
{
	HotPointPlanque::Recharger();
	TArray<FString> Erreurs;
	HotPointPlanque::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	HotPointTR1::FMonde W(TEXT("T15_Essai"));
	AHotPointEtatJoueur* V = HotPointT13::Joueur(W, EHotPointEquipe::Bandit, TEXT("T15Voleur"));
	UHotPointSalon* S = UHotPointSalon::De(V);
	UHotPointPlanque* P = UHotPointPlanque::De(V);
	if (!TestTrue(TEXT("composants posés"), S && P)) { return false; }
	FString Raison;
	const auto Argent = [S](int32 Sale, int32 Propre) { S->ServeurDonnerArgent(Sale - S->GetArgentSale(), Propre - S->GetArgentPropre()); };
	const auto Feuille = [](bool bPolice, int32 Minutes)
	{
		FHotPointXpPartie F;
		F.Camp = bPolice ? EHotPointEquipe::Police : EHotPointEquipe::Bandit;
		FHotPointLigneXp T;
		T.Cle = TEXT("TEMPS");
		T.Nombre = Minutes;
		F.Lignes.Add(T);
		return F;
	};

	// --- blanchir : 30 % sans installation (T101) ; jamais plus que ce qu'il a
	Argent(1000, 0);
	TestEqual(TEXT("30 % de frais au départ"), P->FraisPct(), 30);
	TestEqual(TEXT("500 $ sales : 350 $ propres"), P->ServeurBlanchir(500), 350);
	TestEqual(TEXT("une somme négative ne crée rien"), P->ServeurBlanchir(-500), 0);
	TestEqual(TEXT("tout : les 500 qui restent"), P->ServeurBlanchir(MAX_int32), 350);
	TestTrue(TEXT("plus rien de sale"), S->GetArgentSale() == 0 && S->GetArgentPropre() == 700);
	TestEqual(TEXT("rien à blanchir"), P->ServeurBlanchir(100), 0);

	// --- construire : niveau, argent, puis des parties jouées
	Argent(450, 0);
	TestFalse(TEXT("niveau 1 : refusé"), P->ServeurConstruire(TEXT("BLANCHIMENT"), &Raison));
	S->ServeurDefinirNiveau(false, 10);
	Argent(449, 0);
	TestFalse(TEXT("449 $ : refusé"), P->ServeurConstruire(TEXT("BLANCHIMENT"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("450 $")));
	Argent(450, 0);
	TestTrue(TEXT("travaux lancés"), P->ServeurConstruire(TEXT("BLANCHIMENT")) && S->GetArgentSale() == 0 && P->Chantier(TEXT("BLANCHIMENT")) == 1);
	TestFalse(TEXT("pas deux fois"), P->ServeurConstruire(TEXT("BLANCHIMENT")));
	TestEqual(TEXT("en travaux : aucun effet"), P->FraisPct(), 30);
	P->ServeurFinDePartie(Feuille(false, 3), 0, false);
	TestEqual(TEXT("3 minutes de présence : rien n'avance"), P->Chantier(TEXT("BLANCHIMENT")), 1);
	P->ServeurFinDePartie(Feuille(true, 40), 0, false);
	TestEqual(TEXT("une partie de policier n'avance pas la planque"), P->Chantier(TEXT("BLANCHIMENT")), 1);
	P->ServeurFinDePartie(Feuille(false, 12), 0, false);
	TestTrue(TEXT("une vraie partie : fini"), P->Niveau(TEXT("BLANCHIMENT")) == 1 && P->Chantier(TEXT("BLANCHIMENT")) == 0 && P->FraisPct() == 26);
	TestTrue(TEXT("le bilan le dit"), P->GetNouvelles().Num() > 0 && P->GetNouvelles().Last().Contains(TEXT("Travaux finis")));

	// --- le niveau 2 demande un bijou ; finir tout de suite coûte la moitié
	Argent(5000, 5000);
	TestFalse(TEXT("sans bijou : refusé"), P->ServeurConstruire(TEXT("BLANCHIMENT"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("Bijou")));
	TestTrue(TEXT("le projet : garder le bijou"), P->ServeurProjet(TEXT("BLANCHIMENT")) && P->GetProjet() == TEXT("BLANCHIMENT"));
	// la sortie : deux bijoux et un lingot dans le sac ; un seul bijou est gardé
	APawn* Corps = W.Monde->SpawnActor<ADefaultPawn>();
	UHotPointSac* Sac = NewObject<UHotPointSac>(Corps, TEXT("SacEssai"));
	Sac->RegisterComponent();
	Sac->RecevoirObjet(TEXT("BIJOUX"), 2, 200);
	Sac->RecevoirObjet(TEXT("LINGOT"), 1, 500);
	P->ServeurDebutPartie();
	const int32 Avant = Sac->GetValeurButin();
	const int32 Garde = P->ServeurAvantDepot(Sac);
	TestTrue(FString::Printf(TEXT("un bijou gardé (%d $ sur %d $)"), Garde, Avant), Garde == 200 && P->Objets(TEXT("BIJOUX")) == 1 && Sac->GetContenu().Combien(TEXT("BIJOUX")) == 1 && Sac->GetContenu().Combien(TEXT("LINGOT")) == 1);
	TestEqual(TEXT("rien n'est créé ni perdu"), Sac->GetValeurButin() + Garde, Avant);
	TestEqual(TEXT("son camp compte 900 $ ; un bijou gardé (200), les 700 $ d'objets payés à moitié"), P->ServeurFinDePartie(Feuille(false, 20), 900, true), 350);
	TestTrue(TEXT("travaux du niveau 2"), P->ServeurConstruire(TEXT("BLANCHIMENT")) && P->Objets(TEXT("BIJOUX")) == 0 && P->Chantier(TEXT("BLANCHIMENT")) == 2 && P->GetProjet().IsNone());
	const int32 Sale = S->GetArgentSale();
	TestTrue(TEXT("finir tout de suite : la moitié du prix"), P->PrixFinir(TEXT("BLANCHIMENT")) == 1150 && P->ServeurFinir(TEXT("BLANCHIMENT")) && S->GetArgentSale() == Sale - 1150 && P->FraisPct() == 23);
	TestFalse(TEXT("rien à finir deux fois"), P->ServeurFinir(TEXT("BLANCHIMENT")));

	// --- deux travaux à la fois ; la place du loft ; déménager
	Argent(50000, 50000);
	S->ServeurDefinirNiveau(false, 12);
	TestTrue(TEXT("deux travaux"), P->ServeurConstruire(TEXT("INFIRMERIE")) && P->ServeurConstruire(TEXT("PLANIFICATION")));
	TestFalse(TEXT("pas trois"), P->ServeurConstruire(TEXT("RECELEUR"), &Raison));
	P->ServeurFinir(TEXT("INFIRMERIE"));
	P->ServeurFinir(TEXT("PLANIFICATION"));
	TestFalse(TEXT("loft plein"), P->ServeurConstruire(TEXT("RECELEUR"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("déménage")));
	const int64 Fortune = UHotPointCarriere::De(V)->Richesse();
	TestTrue(TEXT("déménager : penthouse"), P->ServeurDemenager() && P->Logement().Nom == TEXT("PENTHOUSE"));
	TestEqual(TEXT("l'argent mis dans la planque reste dans sa fortune"), UHotPointCarriere::De(V)->Richesse(), Fortune);
	TestTrue(TEXT("il y a de la place"), P->ServeurConstruire(TEXT("RECELEUR")) && P->ServeurFinir(TEXT("RECELEUR")));
	TestEqual(TEXT("infirmerie : un pansement de plus au départ"), S->KitOffert().FindRef(TEXT("PANSEMENT")), 3);

	// --- le receleur attitré paie mieux les objets, pas les billets
	P->ServeurDebutPartie();
	P->ServeurAvantDepot(Sac); // un bijou 200, un lingot 500
	TestEqual(TEXT("1 700 $ dont 700 d'objets, payés 60 %"), P->ServeurFinDePartie(Feuille(false, 20), 1700, true), 1420);

	// --- vendre un objet gardé
	P->ServeurDonnerButin(TEXT("LINGOT"), 1);
	const int32 AvantVente = S->GetArgentSale();
	TestTrue(TEXT("lingot revendu 200 $"), P->ServeurVendre(TEXT("LINGOT")) && S->GetArgentSale() == AvantVente + 200 && P->Objets(TEXT("LINGOT")) == 0);
	TestFalse(TEXT("pas deux fois"), P->ServeurVendre(TEXT("LINGOT")));

	// --- la sauvegarde, puis « Partir et revenir » : la planque reste, mais dort
	S->ServeurSauver();
	S->ServeurCharger();
	TestTrue(TEXT("relu"), P->Niveau(TEXT("BLANCHIMENT")) == 2 && P->Logement().Nom == TEXT("PENTHOUSE") && P->FraisPct() == 23);
	S->ServeurRepartirVoleur();
	TestTrue(TEXT("niveau 1 : tout dort"), P->Niveau(TEXT("BLANCHIMENT")) == 2 && P->NiveauActif(TEXT("BLANCHIMENT")) == 0 && P->FraisPct() == 30);
	S->ServeurDefinirNiveau(false, 3);
	TestEqual(TEXT("niveau 3 : le premier niveau se réveille"), P->FraisPct(), 26);

	// --- la police : son commissariat, en argent propre ; rien de la planque
	V->ServeurDefinirEquipe(EHotPointEquipe::Police);
	S->ServeurDefinirNiveau(true, 12);
	Argent(1000, 1000);
	TestFalse(TEXT("un policier ne construit pas la planque"), P->ServeurConstruire(TEXT("RECELEUR")));
	TestEqual(TEXT("un policier ne blanchit pas"), P->ServeurBlanchir(500), 0);
	TestTrue(TEXT("salle de briefing"), P->ServeurConstruire(TEXT("BRIEFING")) && S->GetArgentPropre() == 400 && P->ServeurFinir(TEXT("BRIEFING")));
	TestEqual(TEXT("mérite : 5 %"), HotPointCompetences::Bonus(V, TEXT("MERITE")), 5.f);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

#endif
