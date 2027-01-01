// T102 à T108 (27/12) : l'économie : règles et chiffres, le garage qui coûte, la facture de fin de partie, les abus
// (fiche TASKS/T102-economie.md). Sans carte ni image. Le chemin réseau de l'achat : HotPoint.TL1.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Core/HotPointEtatJoueur.h"
#include "Economie/HotPointEconomie.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointPartieTypes.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Planque/HotPointPlanque.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"

namespace HotPointT13 { AHotPointEtatJoueur* Joueur(HotPointTR1::FMonde& W, EHotPointEquipe Camp, const TCHAR* Nom); }

namespace
{
	FHotPointXpPartie T102Feuille(bool bPolice, int32 Minutes)
	{
		FHotPointXpPartie F;
		F.Camp = bPolice ? EHotPointEquipe::Police : EHotPointEquipe::Bandit;
		FHotPointLigneXp T;
		T.Cle = TEXT("TEMPS");
		T.Nombre = Minutes;
		F.Lignes.Add(T);
		return F;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT102Regles, "HotPoint.T102.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT102Regles::RunTest(const FString&)
{
	namespace Eco = HotPointEconomie;
	Eco::Recharger();
	HotPointBoutique::Recharger();
	TestTrue(TEXT("table lue"), Eco::Regle(TEXT("receleur_pct"), -1.f) > 0.f);
	// la facture de l'exemple (GDD 19 §4.1) : Tremolo -> Rebond, 3 000 + 340 de papiers
	TestEqual(TEXT("papiers de 3 000 $"), Eco::Immatriculation(3000), 340);
	TestEqual(TEXT("livraison immédiate : +10 %"), Eco::Express(3000), 300);
	TestEqual(TEXT("reprise 45 %"), Eco::Reprise(2000, false), 900);
	TestEqual(TEXT("reprise d'une voiture abîmée 30 %"), Eco::Reprise(2000, true), 600);
	TestEqual(TEXT("la voiture gratuite ne coûte rien"), Eco::Immatriculation(0) + Eco::Entretien(0) + Eco::Assurance(0) + Eco::Reprise(0, false), 0);
	TestTrue(TEXT("plus c'est grave, plus c'est cher"), Eco::Reparation(10000, EHotPointEtatGarage::Abimee, false) < Eco::Reparation(10000, EHotPointEtatGarage::Saisie, false)
		&& Eco::Reparation(10000, EHotPointEtatGarage::Saisie, false) < Eco::Reparation(10000, EHotPointEtatGarage::Detruite, false));
	TestTrue(TEXT("l'assurance ne verse jamais d'argent : il reste une franchise"), Eco::Reparation(10000, EHotPointEtatGarage::Detruite, true) > 0);
	// gros lots : jamais moins en sortant plus, et partager paie mieux que tout porter seul
	TestEqual(TEXT("2 500 $ : payés en entier"), Eco::GrosLot(2500), 2500);
	TestEqual(TEXT("10 000 $ seul : 2 500 + 1 250 + 1 250"), Eco::GrosLot(10000), 5000);
	TestEqual(TEXT("un montant négatif ne crée rien"), Eco::GrosLot(-500), 0);
	for (int32 D = 0; D < 12000; D += 250) { TestTrue(TEXT("toujours croissant"), Eco::GrosLot(D + 250) > Eco::GrosLot(D)); }
	TestTrue(TEXT("à quatre, le même butin rapporte plus"), 4 * Eco::GrosLot(2500) > Eco::GrosLot(10000));
	// la police : payée pour son temps, pas seulement pour ses prises
	TestEqual(TEXT("30 min, une arrestation, 1 000 $ saisis"), Eco::Solde(30, 1, 1000), 300 + 250 + 250);
	TestEqual(TEXT("jamais plus de 30 min"), Eco::Solde(500, 0, 0), 300);
	// chaque article achetable a un prix ; aucun achat puis revente ne rapporte ; les voitures montent en prix et en niveau
	int32 PrixAvant[2] = { 0, 0 }, NiveauAvant[2] = { 0, 0 };
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.bKit) { continue; }
		TestTrue(A.Nom.ToString() + TEXT(" : un vrai prix"), A.Prix > 0);
		if (A.Categorie != EHotPointCategorieArticle::Voiture) { continue; }
		const int32 I = A.Camp == 2 ? 1 : 0, Prix = Eco::PrixVoiture(A.Prix);
		TestTrue(A.Nom.ToString() + TEXT(" : plus chère et plus haute que la précédente"), A.Prix > PrixAvant[I] && A.Niveau > NiveauAvant[I]);
		TestTrue(A.Nom.ToString() + TEXT(" : la revendre perd plus de la moitié"), Eco::Reprise(Prix, false) * 2 < Prix + Eco::Immatriculation(Prix));
		TestTrue(A.Nom.ToString() + TEXT(" : la casser coûte plus que l'assurer une partie"), Eco::Reparation(Prix, EHotPointEtatGarage::Detruite, false) >= Eco::Assurance(Prix) || Prix < 1000);
		PrixAvant[I] = A.Prix;
		NiveauAvant[I] = A.Niveau;
	}
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT102Garage, FHotPointTR1Test, "HotPoint.T102.Garage", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT102Garage::RunTest(const FString&)
{
	HotPointEconomie::Recharger();
	HotPointBoutique::Recharger();
	HotPointTR1::FMonde W(TEXT("T102_Garage"));
	AHotPointEtatJoueur* V = HotPointT13::Joueur(W, EHotPointEquipe::Bandit, TEXT("T102Voleur"));
	UHotPointSalon* S = UHotPointSalon::De(V);
	if (!TestNotNull(TEXT("salon"), S)) { return false; }
	const auto Argent = [S](int32 Sale, int32 Propre) { S->ServeurDonnerArgent(Sale - S->GetArgentSale(), Propre - S->GetArgentPropre()); };
	const FName Rebond(TEXT("VOITURE_car_017")), Tremolo(TEXT("VOITURE_car_051")), Bruit(TEXT("ARME_MITRAILLETTE_V")), Soin(TEXT("SOIN_PANSEMENT"));
	const FHotPointArticle* A = HotPointBoutique::Trouver(Rebond);
	FString Raison;
	S->ServeurDefinirNiveau(false, 10);
	if (!TestNotNull(TEXT("la Rebond est en vente"), A)) { return false; }

	// --- acheter : le prix et les papiers ; livrée après une partie
	Argent(0, S->Facturer(*A) - 1);
	TestFalse(TEXT("un dollar de moins que la facture : refusé"), S->ServeurAcheter(Rebond, &Raison));
	Argent(0, 3340);
	TestTrue(TEXT("3 000 + 340 de papiers : il ne reste rien"), S->ServeurAcheter(Rebond, &Raison) && S->GetArgentPropre() == 0);
	TestFalse(TEXT("pas encore livrée : il ne part pas avec"), S->ServeurEquiper(Rebond, 1, &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("livrée")));
	S->ServeurFacturer(false, 0, T102Feuille(false, 3), nullptr, false);
	TestTrue(TEXT("entrer et sortir ne fait pas venir la voiture"), S->EnReserve(Rebond)->Attente == 1);
	S->ServeurFacturer(false, 0, T102Feuille(false, 20), nullptr, true);
	TestTrue(TEXT("une vraie partie : livrée"), S->EnReserve(Rebond)->Attente == 0 && S->ServeurEquiper(Rebond, 1, &Raison));
	Argent(0, 1100 + 188 + 110);
	TestTrue(TEXT("livraison immédiate : 10 % de plus, elle est là"), S->ServeurAcheter(Tremolo, &Raison, true) && S->GetArgentPropre() == 0 && S->EnReserve(Tremolo)->Attente == 0);

	// --- assurer : ce qui est à lui seulement
	TestFalse(TEXT("assurer une voiture qu'il n'a pas"), S->ServeurAssurer(TEXT("VOITURE_Taipan"), true, &Raison));
	TestFalse(TEXT("assurer une arme"), S->ServeurAssurer(Bruit, true, &Raison));
	TestTrue(TEXT("assurer la Rebond"), S->ServeurAssurer(Rebond, true, &Raison) && S->EnReserve(Rebond)->bAssuree);

	// --- revendre : 45 % ; elle quitte l'équipement préparé ; jamais deux fois
	TestTrue(TEXT("la Rebond revendue 1 350 $"), S->ServeurRevendre(Rebond, &Raison) && S->GetArgentPropre() == 1350 && S->Possede(Rebond) == 0 && S->GetChoix().Voiture.IsNone());
	TestFalse(TEXT("pas deux fois"), S->ServeurRevendre(Rebond, &Raison));
	TestFalse(TEXT("la voiture gratuite ne se revend pas"), S->ServeurRevendre(TEXT("VOITURE_car_002"), &Raison));
	Argent(1000, 1000);
	TestTrue(TEXT("mitraillette achetée 300 $ sales"), S->ServeurAcheter(Bruit, &Raison) && S->GetArgentSale() == 700);
	TestTrue(TEXT("revendue 120 $, toujours sales : on ne blanchit pas ainsi"), S->ServeurRevendre(Bruit, &Raison) && S->GetArgentSale() == 820 && S->GetArgentPropre() == 1000);
	S->ServeurAcheter(Soin, &Raison);
	TestFalse(TEXT("un soin ne se revend pas"), S->ServeurRevendre(Soin, &Raison));

	// --- le profil relu garde l'assurance et l'attente
	Argent(0, 50000);
	S->ServeurAcheter(Rebond, &Raison);
	S->ServeurAssurer(Rebond, true, &Raison);
	TestTrue(TEXT("relu"), S->ServeurSauver() && S->ServeurCharger() && S->EnReserve(Rebond) && S->EnReserve(Rebond)->bAssuree && S->EnReserve(Rebond)->Attente == 1);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT102Facture, FHotPointTR1Test, "HotPoint.T102.Facture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT102Facture::RunTest(const FString&)
{
	HotPointEconomie::Recharger();
	HotPointBoutique::Recharger();
	HotPointTR1::FMonde W(TEXT("T102_Facture"));
	AHotPointEtatJoueur* V = HotPointT13::Joueur(W, EHotPointEquipe::Bandit, TEXT("T102Payeur"));
	UHotPointSalon* S = UHotPointSalon::De(V);
	UHotPointPlanque* P = UHotPointPlanque::De(V);
	UHotPointCarriere* C = UHotPointCarriere::De(V);
	if (!TestTrue(TEXT("composants"), S && P && C)) { return false; }
	const auto Argent = [S](int32 Sale, int32 Propre) { S->ServeurDonnerArgent(Sale - S->GetArgentSale(), Propre - S->GetArgentPropre()); };
	const auto Somme = [S]() { int32 T = 0; for (const FHotPointLigneFacture& L : S->GetFacture()) { T += L.Montant; } return T; };
	const FName Alibi(TEXT("VOITURE_car_016"));
	FString Raison;

	// --- le voleur : gros lot, puis charges du logement (10 % au plus)
	S->ServeurDefinirNiveau(false, 24);
	TestEqual(TEXT("rien gagné : rien à payer"), S->ServeurFacturer(false, 0, T102Feuille(false, 30), nullptr, true), 0);
	TestEqual(TEXT("au loft, 1 000 $ restent 1 000 $"), S->ServeurFacturer(false, 1000, T102Feuille(false, 30), nullptr, true), 1000);
	TestEqual(TEXT("10 000 $ portés seul : 5 000 $"), S->ServeurFacturer(false, 10000, T102Feuille(false, 30), nullptr, true), 5000);
	Argent(0, 60000);
	TestTrue(TEXT("penthouse"), P->ServeurDemenager());
	TestEqual(TEXT("penthouse : 20 $ de charges"), S->ServeurFacturer(false, 1000, T102Feuille(false, 30), nullptr, true), 980);
	TestEqual(TEXT("petite partie de 100 $ : 10 $ au plus"), S->ServeurFacturer(false, 100, T102Feuille(false, 30), nullptr, true), 90);
	TestEqual(TEXT("les lignes font le total"), Somme(), S->GetGainNet());

	// --- sa voiture : 17 000 $ ; entretien 44, assurance 180 ; jamais plus du quart du gain
	TestTrue(TEXT("Alibi achetée et assurée"), S->ServeurAcheter(Alibi, &Raison, true) && S->ServeurAssurer(Alibi, true, &Raison) && S->ServeurEquiper(Alibi, 1, &Raison));
	S->ServeurEssaiSortie(Alibi);
	const int32 PropreAvant = S->GetArgentPropre();
	TestEqual(TEXT("2 000 $ : -44 d'entretien, -180 d'assurance, -20 de charges"), S->ServeurFacturer(false, 2000, T102Feuille(false, 30), nullptr, true), 1756);
	S->ServeurEssaiSortie(Alibi);
	TestEqual(TEXT("200 $ : la voiture prend 50 au plus, le logement 20"), S->ServeurFacturer(false, 200, T102Feuille(false, 30), nullptr, true), 130);
	S->ServeurEssaiSortie(Alibi);
	TestEqual(TEXT("arrêté sans rien : aucune facture"), S->ServeurFacturer(false, 0, T102Feuille(false, 30), nullptr, true), 0);
	TestEqual(TEXT("ses économies ne bougent jamais"), S->GetArgentPropre(), PropreAvant);

	// --- cassée : assurée, il paie 20 % de 4 % ; l'assurer après coup ne sert à rien ; le plus grave compte seul
	S->ServeurEssaiSortie(Alibi);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Saisie);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Abimee);
	TestTrue(TEXT("moteur cassé, assurée : 136 $"), S->EstAbimee(Alibi) && S->PrixReparation(Alibi) == 136);
	TestFalse(TEXT("il ne repart pas avec"), S->ServeurChoisir(FHotPointChoixSalon(S->GetChoix()), &Raison));
	TestTrue(TEXT("réparée"), S->ServeurRemettreEnEtat(Alibi, &Raison) && S->GetArgentPropre() == PropreAvant - 136 && !S->EstAbimee(Alibi));
	S->ServeurAssurer(Alibi, false, &Raison);
	S->ServeurEssaiSortie(Alibi);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	S->ServeurAssurer(Alibi, true, &Raison);
	TestEqual(TEXT("assurée après l'accident : plein tarif, 680 $"), S->PrixReparation(Alibi), 680);
	Argent(0, 679);
	TestFalse(TEXT("pas assez : elle attend au garage"), S->ServeurRemettreEnEtat(Alibi, &Raison));
	TestTrue(TEXT("mais la voiture de départ est toujours là"), S->VoiturePourPartir() && S->VoiturePourPartir()->bKit);
	TestEqual(TEXT("abîmée : reprise à 30 %"), S->PrixRevente(Alibi), 5100);
	// parti de la ville : ce qui arrive ensuite à sa voiture n'est plus pour lui
	Argent(0, 680);
	S->ServeurRemettreEnEtat(Alibi, &Raison);
	S->ServeurEssaiSortie(Alibi);
	S->ServeurFacturer(false, 500, T102Feuille(false, 30), nullptr, true);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	TestFalse(TEXT("cassée après son départ : rien à payer"), S->EstAbimee(Alibi));

	// --- le débutant ne paie rien
	S->ServeurDefinirNiveau(false, 3);
	S->ServeurEssaiSortie(Alibi);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	TestTrue(TEXT("niveau 3 : ni casse, ni entretien, ni charges"), !S->EstAbimee(Alibi) && S->ServeurFacturer(false, 1000, T102Feuille(false, 30), nullptr, true) == 1000);

	// --- le policier : solde, prime, part de saisie ; bavures et casse, 30 % au plus
	V->ServeurDefinirEquipe(EHotPointEquipe::Police);
	S->ServeurDefinirNiveau(true, 28);
	FHotPointLigneBilan L;
	L.Dollars = 1000;
	L.Arrestations = 1;
	C->ServeurDebutPartie();
	TestEqual(TEXT("40 min déclarées plafonnées à 30, une arrestation, 1 000 $ saisis"), S->ServeurFacturer(true, 1000, T102Feuille(true, 40), &L, true), 300 + 250 + 250);
	C->ServeurNoterMerite(TEXT("BAVURE"));
	TestEqual(TEXT("une bavure : -200"), S->ServeurFacturer(true, 1000, T102Feuille(true, 30), &L, true), 600);
	C->ServeurNoterMerite(TEXT("BAVURE"));
	TestEqual(TEXT("deux bavures : 30 % au plus"), S->ServeurFacturer(true, 1000, T102Feuille(true, 30), &L, true), 560);
	C->ServeurDebutPartie();
	Argent(0, 60000);
	const FName Verdict(TEXT("VOITURE_car_039"));
	TestTrue(TEXT("Verdict de service"), S->ServeurAcheter(Verdict, &Raison, true));
	S->ServeurEssaiSortie(Verdict);
	S->ServeurVoitureAbimee(EHotPointEtatGarage::Detruite);
	TestTrue(TEXT("sa voiture cassée reste à lui"), !S->EstAbimee(Verdict));
	TestEqual(TEXT("retenue plafonnée à 90 sur 300 même avec entretien et casse"), S->ServeurFacturer(true, 0, T102Feuille(true, 30), nullptr, true), 210);
	TestEqual(TEXT("le matériel de police ne se revend pas"), S->PrixRevente(TEXT("ARME_MITRAILLETTE_P")), 0);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

#endif
