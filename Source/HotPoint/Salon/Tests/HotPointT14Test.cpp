// Essais du catalogue d'objets (T14, fiche TASKS/T14-catalogue-objets.md).
//   HotPoint.T14.Catalogue : toutes les tables lues et cohérentes ; quelques chiffres du GDD relus ; rien d'inachevé n'est vendu.
//   HotPoint.T14.Boutique  : le serveur refuse un objet à venir ; un policier emporte l'arme qu'il vient d'acheter, à tout niveau.
//   HotPoint.T14.Equilibre : aucune arme à venir ne bat l'arme du même rang partout à la fois.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Core/HotPointEtatJoueur.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointCatalogue.h"
#include "Salon/HotPointLobby.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT14Catalogue, "HotPoint.T14.Catalogue", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT14Catalogue::RunTest(const FString&)
{
	HotPointBoutique::Recharger();
	HotPointCatalogue::Recharger();
	TArray<FString> Erreurs;
	HotPointCatalogue::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	TestTrue(TEXT("au moins 200 objets"), HotPointCatalogue::Objets().Num() >= 200);
	TestEqual(TEXT("14 recettes"), HotPointCatalogue::Recettes().Num(), 14);
	TestEqual(TEXT("taser : paralyse 3 s"), HotPointCatalogue::Chiffre(TEXT("TASER"), TEXT("paralyse_s")), 3.f);
	TestEqual(TEXT("taser : 2 cartouches"), HotPointCatalogue::Chiffre(TEXT("TASER"), TEXT("charges")), 2.f);
	TestEqual(TEXT("silencieux : -10 % de dégâts"), HotPointCatalogue::Chiffre(TEXT("MOD_SILENCIEUX"), TEXT("degats_pct")), -10.f);
	TestEqual(TEXT("drone : entendu à 25 m"), HotPointCatalogue::Chiffre(TEXT("DRONE_MINI"), TEXT("bruit_m")), 25.f);
	TestEqual(TEXT("démonter 99 $ : 1 unité"), HotPointCatalogue::UnitesPour(99), 1);
	TestEqual(TEXT("démonter 500 $ : 4 unités"), HotPointCatalogue::UnitesPour(500), 4);
	const HotPointCatalogue::FObjet* Trophee = HotPointCatalogue::Trouver(TEXT("TROPHEE_PLAQUE"));
	TestTrue(TEXT("un trophée ne se démonte jamais"), Trophee && Trophee->Unites == 0);

	// rien d'inachevé n'est vendu : ni sous son nom d'article, ni sous son nom d'objet
	TArray<TMap<FString, FString>> Lignes;
	HotPointUI::LireCsv(TEXT("Data/Boutique.csv"), Lignes);
	int32 AVenir = 0;
	for (const TMap<FString, FString>& L : Lignes)
	{
		const bool bPret = HotPointUI::Nombre(L, TEXT("pret"), 1.f) >= 0.5f;
		// un article est en vente si, et seulement si, son objet est en jeu dans le catalogue (aucun nombre fixe : des objets entrent en jeu à chaque tâche)
		if (const HotPointCatalogue::FObjet* Objet = HotPointCatalogue::Trouver(FName(*HotPointUI::Chaine(L, TEXT("objet")))))
		{
			TestEqual(FString::Printf(TEXT("%s : en vente comme son objet est en jeu"), *HotPointUI::Chaine(L, TEXT("Name"))), bPret, Objet->bEnJeu);
		}
		if (!bPret)
		{
			++AVenir;
			const FString Nom = HotPointUI::Chaine(L, TEXT("Name"));
			TestNull(FString::Printf(TEXT("%s : pas encore en vente"), *Nom), HotPointBoutique::Trouver(FName(*Nom)));
		}
	}
	TestEqual(TEXT("tout le reste est en vente"), HotPointBoutique::Articles().Num(), Lignes.Num() - AVenir);
	UE_LOG(LogHotPoint, Display, TEXT("T14 : %d objets, %d en vente, %d à venir, %d erreurs"), HotPointCatalogue::Objets().Num(), HotPointBoutique::Articles().Num(), AVenir, Erreurs.Num());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT14Boutique, FHotPointTR1Test, "HotPoint.T14.Boutique", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT14Boutique::RunTest(const FString&)
{
	HotPointBoutique::Recharger();
	HotPointTR1::FMonde W(TEXT("T14_Boutique"));
	APlayerController* PC = W.Monde->SpawnActor<APlayerController>();
	AHotPointEtatJoueur* PS = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	PS->SetOwner(PC);
	PS->SetPlayerName(TEXT("T14Essai"));
	PC->PlayerState = PS;
	PS->ServeurDefinirEquipe(EHotPointEquipe::Police);
	UHotPointSalon* S = UHotPointSalon::De(PS);
	if (!S)
	{
		S = NewObject<UHotPointSalon>(PS, TEXT("SalonEssai"));
		S->RegisterComponent();
	}
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	S->ServeurProfilNeuf();
	FString Raison;
	const int32 Avant = S->GetArgentPropre();
	TestFalse(TEXT("acheter un objet à venir : refusé par le serveur"), S->ServeurAcheter(TEXT("SOIN_CAFE"), &Raison));
	TestEqual(TEXT("et rien n'est pris"), S->GetArgentPropre(), Avant);

	// le défaut corrigé : une arme de police achetable dépassait le plafond, donc ne s'emportait jamais.
	// Les armes prêtées ne comptent pas : on ferme le prêt, pour essayer le vrai chemin (acheter, puis emporter).
	if (const FHotPointArticle* Une = HotPointBoutique::Trouver(TEXT("ARME_FUSIL_PRECISION_P"))) { UHotPointLobby::EstPretee(*Une); } // crée l'interrupteur
	IConsoleVariable* Pret = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Lobby.ArmesOuvertes"));
	if (!TestNotNull(TEXT("l'interrupteur du prêt"), Pret)) { return false; }
	const int32 PretAvant = Pret->GetInt();
	Pret->Set(0, ECVF_SetByConsole);
	S->ServeurDonnerArgent(100000, 100000);
	int32 Armes = 0;
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.Categorie != EHotPointCategorieArticle::Arme || A.bKit)
		{
			continue;
		}
		++Armes;
		const bool bPolice = A.Camp == 2;
		PS->ServeurDefinirEquipe(bPolice ? EHotPointEquipe::Police : EHotPointEquipe::Bandit);
		S->ServeurDefinirNiveau(bPolice, A.Niveau);
		TestTrue(FString::Printf(TEXT("%s : achetée au niveau %d (%s)"), *A.Nom.ToString(), A.Niveau, *Raison), S->ServeurAcheter(A.Nom, &Raison));
		const bool bPrise = S->ServeurEquiper(A.Nom, 1, &Raison);
		TestTrue(FString::Printf(TEXT("%s : emportée au niveau %d, %d $ pour un plafond de %d $ (%s)"), *A.Nom.ToString(), A.Niveau, A.Valeur, HotPointBoutique::Plafond(A.Niveau), *Raison), bPrise && S->GetChoix().Arme == A.Nom);
		TestEqual(FString::Printf(TEXT("%s : le salon compte sa valeur"), *A.Nom.ToString()), S->ValeurChoix(S->GetChoix()), A.Valeur);
		UE_LOG(LogHotPoint, Display, TEXT("T14 : %s niveau %d : prix %d, valeur %d, plafond %d, %s"), *A.Nom.ToString(), A.Niveau, A.Prix, A.Valeur, HotPointBoutique::Plafond(A.Niveau), bPrise ? TEXT("EMPORTEE") : *Raison);
	}
	Pret->Set(PretAvant, ECVF_SetByConsole);
	TestTrue(TEXT("onze armes vendues"), Armes == 11);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT14Equilibre, "HotPoint.T14.Equilibre", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT14Equilibre::RunTest(const FString&)
{
	struct FArme { FString Nom; float TempsMort = 0.f, Portee = 0.f, Vitesse = 0.f, ParChargeur = 0.f, Recharge = 0.f; };
	TArray<FArme> Anciennes, Nouvelles;
	auto Lire = [](const TCHAR* Chemin, TArray<FArme>& Vers)
	{
		TArray<TMap<FString, FString>> Lignes;
		HotPointUI::LireCsv(Chemin, Lignes);
		for (const TMap<FString, FString>& L : Lignes)
		{
			const float Degats = HotPointUI::Nombre(L, TEXT("degats")), Cadence = HotPointUI::Nombre(L, TEXT("cadence_par_s")), Balles = HotPointUI::Nombre(L, TEXT("chargeur"));
			if (Degats < 6.f || Balles < 1.f) { continue; } // couteau, fusée, lance-grenades : pas une arme à balles
			FArme A;
			A.Nom = HotPointUI::Chaine(L, TEXT("Name"));
			// 100 points de vie, sans gilet, au corps : le premier coup part à zéro
			A.TempsMort = (FMath::CeilToInt(100.f / Degats) - 1) / Cadence;
			A.Portee = HotPointUI::Nombre(L, TEXT("portee_m"));
			A.Vitesse = HotPointUI::Nombre(L, TEXT("vitesse_porteur_pct"));
			A.ParChargeur = Degats * Balles;
			A.Recharge = HotPointUI::Nombre(L, TEXT("rechargement_s"));
			Vers.Add(A);
		}
	};
	Lire(TEXT("Data/Armes.csv"), Anciennes);
	Lire(TEXT("Data/Catalogue/Armes.csv"), Nouvelles);
	TestTrue(TEXT("armes lues"), Anciennes.Num() >= 6 && Nouvelles.Num() == 6);
	for (const FArme& N : Nouvelles)
	{
		UE_LOG(LogHotPoint, Display, TEXT("T14 : %s tue en %.2f s, %.0f m, %.0f dégâts par chargeur"), *N.Nom, N.TempsMort, N.Portee, N.ParChargeur);
		for (const FArme& A : Anciennes)
		{
			if (A.Nom == TEXT("PISTOLET") || A.Nom == TEXT("FUSIL_POMPE")) { continue; } // l'arme gratuite est faite pour être dépassée ; les plombs se comptent autrement
			TestFalse(FString::Printf(TEXT("%s meilleure que %s en tout"), *N.Nom, *A.Nom),
				N.TempsMort <= A.TempsMort && N.Portee >= A.Portee && N.Vitesse >= A.Vitesse && N.ParChargeur >= A.ParChargeur && N.Recharge <= A.Recharge);
		}
	}
	return true;
}

#endif
