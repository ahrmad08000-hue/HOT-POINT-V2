// Essais de la carrière (T12, fiche TASKS/T12-donnees-carriere.md).
//   HotPoint.T12.Tables  : toutes les tables lues et cohérentes entre elles ; quelques chiffres du GDD relus.
//   HotPoint.T12.Profil  : sans carte : mobile (gratuit, payant, refusé), paliers et récompense une seule fois, notoriété en jeu
//                          encaissée ou perdue, plafonds, bavures, rivaux, vraie fin de partie, usure, profil écrit puis relu.
//   HotPoint.T12.Reseau  : serveur dédié + 2 joueurs, 100 ms et 1 % de pertes : la demande passe, les triches sont refusées, l'autre
//                          joueur ne reçoit rien.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Competences/HotPointCompetences.h"
#include "Planque/HotPointPlanque.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointProfilPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "PlayInEditorDataTypes.h"
#include "Player/HotPointJeuGameMode.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointSalon.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"

// ============================================================================================================
// Les tables
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT12Tables, "HotPoint.T12.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT12Tables::RunTest(const FString&)
{
	namespace T = HotPointCarriereTables;
	T::Recharger();
	TArray<FString> Erreurs;
	T::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	TestEqual(TEXT("6 mobiles de voleur et 5 de policier"), T::Motivations().Num(), 11);
	TestEqual(TEXT("4 paliers par mobile"), T::Objectifs().Num(), 44);
	TestEqual(TEXT("8 plans"), T::Plans().Num(), 8);
	const T::FRang* Voleur = T::Rang(false, 12);
	const T::FRang* Police = T::Rang(true, 30);
	TestTrue(TEXT("voleur niveau 12 : Casseur"), Voleur && Voleur->Nom == TEXT("CASSEUR"));
	TestTrue(TEXT("police niveau 30 : Divisionnaire"), Police && Police->Nom == TEXT("DIVISIONNAIRE"));
	TestTrue(TEXT("notoriété 24,9 : Inconnu"), T::PalierNotoriete(24.9f) && T::PalierNotoriete(24.9f)->Nom == TEXT("INCONNU"));
	TestTrue(TEXT("notoriété 75 : Légende vivante"), T::PalierNotoriete(75.f) && T::PalierNotoriete(75.f)->Nom == TEXT("LEGENDE_VIVANTE"));
	const T::FBilan* B = T::Bilan(false, T::EPlan::Reussi);
	TestTrue(TEXT("perdu avec un plan réussi : défaite honorable, récompense gardée"), B && B->Nom == TEXT("DEFAITE_HONORABLE") && B->bGardeRecompensePlan);
	return true;
}

// ============================================================================================================
// Le profil
// ============================================================================================================

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT12Profil, FHotPointTR1Test, "HotPoint.T12.Profil", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT12Profil::RunTest(const FString&)
{
	HotPointCarriereTables::Recharger();
	HotPointPartieDonnees::Recharger();
	UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_T12EssaiVoleur"), 0);
	UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_T12EssaiPolicier"), 0);
	HotPointTR1::FMonde W(TEXT("T12_Essai"));
	UHotPointPartie* P = W.Partie();
	UHotPointCompteurPartie* K = UHotPointCompteurPartie::Get(W.Monde);
	UHotPointSalons* Salons = UHotPointSalons::Get(W.Monde);
	if (!TestTrue(TEXT("services"), P && K && Salons)) { return false; }
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("T12EssaiVoleur"));
	APlayerState* Flic = W.Joueur(EHotPointEquipe::Police, TEXT("T12EssaiPolicier"));
	UHotPointSalon* SV = Salons->Assurer(Voleur);
	UHotPointSalon* SP = Salons->Assurer(Flic);
	UHotPointCarriere* CV = UHotPointCarriere::De(Voleur);
	UHotPointCarriere* CP = UHotPointCarriere::De(Flic);
	if (!TestTrue(TEXT("salon et carrière posés sur chaque joueur"), SV && SP && CV && CP)) { return false; }

	// --- le mobile : premier choix gratuit, un changement gratuit, puis 1 500 $ propres (T101)
	FString Raison;
	TestFalse(TEXT("mobile inconnu refusé"), CV->ServeurChoisirMobile(TEXT("ROI_DU_MONDE"), &Raison));
	const int32 Depart = SV->GetArgentPropre();
	TestTrue(TEXT("premier choix : La Dette"), CV->ServeurChoisirMobile(TEXT("DETTE")));
	TestFalse(TEXT("deux fois le même : refusé"), CV->ServeurChoisirMobile(TEXT("DETTE"), &Raison));
	TestTrue(TEXT("premier changement : La Fortune"), CV->ServeurChoisirMobile(TEXT("FORTUNE")));
	TestEqual(TEXT("… gratuits tous les deux"), SV->GetArgentPropre(), Depart);
	SV->ServeurDonnerArgent(0, 1499 - Depart);
	TestFalse(TEXT("1 499 $ : changement refusé"), CV->ServeurChoisirMobile(TEXT("LIBERTE"), &Raison));
	TestTrue(TEXT("la raison parle d'argent : ") + Raison, Raison.Contains(TEXT("1500 $")));
	TestEqual(TEXT("le mobile n'a pas bougé, l'argent non plus"), CV->GetMobile(false).Mobile == TEXT("FORTUNE") ? SV->GetArgentPropre() : -1, 1499);

	// --- une mesure qui ne sert pas au mobile n'est pas gardée ; les paliers donnent leur récompense une seule fois
	CV->ServeurAvancerMesure(TEXT("ALLIE_DELIVRE"), 50);
	TestEqual(TEXT("mesure d'un autre mobile : ignorée"), CV->GetMobile(false).Mesures.Num(), 0);
	const int64 XpAvant = SV->GetXp(false);
	CV->ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), 12000);
	TestEqual(TEXT("12 000 $ : deux paliers d'un coup"), CV->GetMobile(false).PalierDe(TEXT("FORTUNE")), 2);
	TestEqual(TEXT("récompense : 300 + 600 XP"), static_cast<int32>(SV->GetXp(false) - XpAvant), 900);
	SV->ServeurDonnerArgent(0, 3000);
	TestTrue(TEXT("changement payé"), CV->ServeurChoisirMobile(TEXT("RESPECT")));
	TestEqual(TEXT("1 500 $ retirés"), SV->GetArgentPropre(), 2999);
	TestTrue(TEXT("retour à La Fortune, payé"), CV->ServeurChoisirMobile(TEXT("FORTUNE")));
	const int64 XpRetour = SV->GetXp(false);
	TestEqual(TEXT("le compteur repart de zéro"), CV->GetMobile(false).ValeurDe(TEXT("DOLLARS_EXTRAITS")), 0.0);
	CV->ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), 12000);
	TestEqual(TEXT("les paliers déjà touchés ne repaient pas"), SV->GetXp(false), XpRetour);

	// --- la notoriété : en jeu, plafonnée, encaissée ou perdue
	CV->ServeurDebutPartie();
	CV->ServeurNoterNotoriete(TEXT("EXTRACTION"), 3000.f);
	TestEqual(TEXT("3 000 $ : 3 % en jeu, rien de gardé"), CV->GetNotorieteEnJeu() + 1000.f * CV->GetNotoriete(), 3.f, 0.01f);
	CV->ServeurNoterNotoriete(TEXT("EXTRACTION"), 900000.f);
	TestEqual(TEXT("plafond de la source : 10 %"), CV->GetNotorieteEnJeu(), 10.f, 0.01f);
	CV->ServeurEncaisser();
	TestEqual(TEXT("sorti libre : 10 % gardés"), CV->GetNotoriete(), 10.f, 0.01f);
	CV->ServeurNoterNotoriete(TEXT("EXTRACTION"), 5000.f);
	TestEqual(TEXT("encaisser ne remet pas le plafond à zéro"), CV->GetNotorieteEnJeu(), 0.f, 0.01f);
	CV->ServeurNoterNotoriete(TEXT("POURSUITE"));
	CV->ServeurPerdreEnJeu(true);
	TestEqual(TEXT("arrêté : en jeu perdu, 5 % de moins"), CV->GetNotoriete() + 1000.f * CV->GetNotorieteEnJeu(), 5.f, 0.01f);

	// --- le mérite : une bavure coûte toujours quelque chose
	CP->ServeurChoisirMobile(TEXT("PROTEGER"));
	CP->ServeurDebutPartie();
	CP->ServeurNoterMerite(TEXT("BAVURE"));
	TestEqual(TEXT("bavure d'entrée : 5 points de dette"), CP->GetMeriteEnJeu(), -5.f, 0.01f);
	CP->ServeurDebutPartie();
	CP->ServeurNoterMerite(TEXT("ARRESTATION_VIVANTE"));
	CP->ServeurNoterMerite(TEXT("ARRESTATION_VIVANTE"));
	CP->ServeurNoterMerite(TEXT("BAVURE"));
	TestEqual(TEXT("40 points, moins 10 %, moins 5"), CP->GetMeriteEnJeu(), 31.f, 0.01f);
	CP->ServeurDebutPartie();
	CP->ServeurNoterMerite(TEXT("CIVIL_SECOURU"));
	TestEqual(TEXT("mobile Protéger : 5 points + 10 %"), CP->GetMeriteEnJeu(), 5.5f, 0.01f);

	// --- les rivaux
	for (int32 I = 0; I < 12; ++I) { CV->ServeurNoterRival(FString::Printf(TEXT("Rival%d"), I), TEXT("VOLE")); }
	CV->ServeurNoterRival(TEXT("Rival5"), TEXT("TRAHI"));
	TestEqual(TEXT("10 rivaux au plus"), CV->GetRivaux().Num(), 10);
	TestTrue(TEXT("le même rival est regroupé"), CV->GetRivaux().Last().Nom == TEXT("Rival5") && CV->GetRivaux().Last().Fois == 2);
	TestFalse(TEXT("battre un inconnu ne rapporte rien"), CV->ServeurRivalBattu(TEXT("Personne")));

	// --- une vraie fin de partie : le bilan du compteur arrive dans la carrière
	const int64 ExtraitAvant = CV->GetDollarsExtraits();
	P->ServeurAllerA(60.f);
	W.Passer(2.f);
	CP->ServeurNoterMerite(TEXT("ARRESTATION_VIVANTE"));
	TestTrue(TEXT("le voleur extrait 2 000 $"), K->ServeurAjouterExtraction(Voleur, 2000));
	P->ServeurAllerA(1801.f);
	W.Passer(1.f);
	TestEqual(TEXT("fortune : 2 000 $ de plus"), static_cast<int32>(CV->GetDollarsExtraits() - ExtraitAvant), 2000);
	TestEqual(TEXT("une ligne de journal chacun"), CV->GetJournal().Num() * 10 + CP->GetJournal().Num(), 11);
	if (CV->GetJournal().Num() > 0)
	{
		const FHotPointLigneJournal& J = CV->GetJournal().Last();
		TestEqual(TEXT("journal : dollars"), J.Dollars, 2000);
		TestTrue(TEXT("journal : gagné sans plan : ") + J.Bilan.ToString(), J.Bilan == TEXT("VICTOIRE"));
	}
	TestTrue(TEXT("policier : défaite sans plan"), CP->GetJournal().Num() > 0 && CP->GetJournal().Last().Bilan == TEXT("DEFAITE_SANS_PLAN"));
	TestEqual(TEXT("mérite de la partie gardé"), CP->GetMerite(), CP->GetJournal().Num() > 0 ? CP->GetJournal().Last().Renom : -1.f, 0.01f);
	TestTrue(TEXT("… et il n'est pas nul"), CP->GetMerite() >= 20.f);

	// --- écrit, oublié, relu
	const float NotorieteEcrite = CV->GetNotoriete();
	const int64 ExtraitEcrit = CV->GetDollarsExtraits();
	TestTrue(TEXT("profil écrit"), SV->ServeurSauver());
	SV->ServeurProfilNeuf();
	TestTrue(TEXT("profil neuf : carrière vide"), CV->GetMobile(false).Mobile.IsNone() && CV->GetJournal().Num() == 0 && CV->GetRivaux().Num() == 0);
	TestTrue(TEXT("profil relu"), SV->ServeurCharger());
	TestTrue(TEXT("relu : mobile, paliers, journal, rivaux, fortune, notoriété"), CV->GetMobile(false).Mobile == TEXT("FORTUNE") && CV->GetMobile(false).PalierDe(TEXT("FORTUNE")) == 2
		&& CV->GetJournal().Num() == 1 && CV->GetRivaux().Num() == 10 && CV->GetDollarsExtraits() == ExtraitEcrit && FMath::IsNearlyEqual(CV->GetNotoriete(), NotorieteEcrite, 0.01f));

	// --- l'usure : par jour entier, jamais deux fois, jamais sous zéro
	const int64 Maintenant = FDateTime::UtcNow().ToUnixTimestamp();
	CV->ServeurUsure(Maintenant + 2 * 86400 + 3600);
	TestEqual(TEXT("2 jours sans jouer : 2 % de moins"), CV->GetNotoriete(), FMath::Max(0.f, NotorieteEcrite - 2.f), 0.01f);
	CV->ServeurUsure(Maintenant + 2 * 86400 + 3700);
	TestEqual(TEXT("pas comptés deux fois"), CV->GetNotoriete(), FMath::Max(0.f, NotorieteEcrite - 2.f), 0.01f);
	CV->ServeurUsure(Maintenant + 400ll * 86400);
	TestEqual(TEXT("un an : zéro, pas moins"), CV->GetNotoriete(), 0.f, 0.001f);

	// --- le bout d'un mobile : un point de compétence, une fois
	CV->ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), 200000);
	TestEqual(TEXT("La Fortune menée au bout : 1 point de compétence"), CV->PointsCompetence(false), 1);

	UGameplayStatics::DeleteGameInSlot(SV->CaseSauvegarde(), 0);
	UGameplayStatics::DeleteGameInSlot(SP->CaseSauvegarde(), 0);
	return true;
}

// ============================================================================================================
// Le réseau
// ============================================================================================================

namespace HotPointT12
{
	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}

	private:
		bool Avancer()
		{
			const double Maintenant = FPlatformTime::Seconds();
			if (Maintenant - Debut > 150.0)
			{
				Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape));
				return true;
			}
			if (Etape == 0)
			{
				if (!Trouver()) { return false; }
				SalonS->ServeurProfilNeuf();
				SalonS->ServeurDonnerArgent(0, 100 - SalonS->GetArgentPropre());
				Passer();
				return false;
			}
			if (!CarS.IsValid() || !CarC.IsValid() || !SalonS.IsValid())
			{
				Test->AddError(TEXT("un des joueurs a disparu"));
				return true;
			}
			const double Depuis = Maintenant - DebutEtape;
			switch (Etape)
			{
			case 1:
				CarC->DemanderMobile(TEXT("DETTE"));
				Passer();
				return false;
			case 2:
				if (CarC->GetMobile(false).Mobile != TEXT("DETTE") && Depuis < 15.0) { return false; }
				Voir(CarS->GetMobile(false).Mobile == TEXT("DETTE") && CarC->GetMobile(false).Mobile == TEXT("DETTE"), TEXT("la demande du joueur arrive au serveur, sa réponse revient"));
				// les triches : écrire chez soi, se servir des fonctions du serveur, demander n'importe quoi
				Voir(!CarC->ServeurChoisirMobile(TEXT("FORTUNE")), TEXT("triche : la fonction du serveur ne fait rien chez un client"));
				CarC->ServeurAvancerMesure(TEXT("DETTE_REMBOURSEE"), 1e6);
				CarC->ServeurEncaisser();
				Voir(CarC->ServeurNoterNotoriete(TEXT("GRAND_COUP"), 5.f) == 0.f && CarC->GetMobile(false).PalierDe(TEXT("DETTE")) == 0, TEXT("triche : pas de notoriété ni de palier pris chez soi"));
				CarC->DemanderMobile(TEXT("PAS_UN_MOBILE"));
				CarC->DemanderMobile(TEXT("FORTUNE")); // gratuit
				CarC->DemanderMobile(TEXT("LIBERTE")); // 1 500 $ : il en a 100
				Passer();
				return false;
			case 3:
				if ((!CarC->GetMessage().Contains(TEXT("1500 $")) || Depuis < 2.0) && Depuis < 15.0) { return false; }
				Voir(CarS->GetMobile(false).Mobile == TEXT("FORTUNE") && SalonS->GetArgentPropre() == 100, TEXT("triche : sans argent, le changement est refusé par le serveur"));
				Voir(CarC->GetMessage().Contains(TEXT("1500 $")), TEXT("le joueur lit la raison : ") + CarC->GetMessage());
				Voir(CarC->GetMobile(false).Mobile == TEXT("FORTUNE"), TEXT("chez lui : le même mobile que le serveur"));
				CarS->ServeurAvancerMesure(TEXT("DOLLARS_EXTRAITS"), 2500);
				CarS->ServeurNoterNotoriete(TEXT("EXTRACTION"), 2500.f);
				Passer();
				return false;
			case 4:
				if ((CarC->GetMobile(false).PalierDe(TEXT("FORTUNE")) != 1 || CarC->GetNotorieteEnJeu() < 2.f) && Depuis < 15.0) { return false; }
				Voir(CarC->GetMobile(false).PalierDe(TEXT("FORTUNE")) == 1 && FMath::IsNearlyEqual(CarC->GetNotorieteEnJeu(), 2.5f, 0.01f), TEXT("palier atteint et notoriété en jeu vus par le joueur"));
				Voir(CarAutre.IsValid() && CarAutre->GetMobile(false).Mobile.IsNone() && CarAutre->GetNotorieteEnJeu() == 0.f, TEXT("l'autre joueur ne reçoit rien de sa carrière"));
				// T22 : les mêmes tricheurs devant la signature, le titre, la dette et le nouveau départ
				Voir(!CarC->ServeurChoisirSignature(TEXT("CLE_TORDUE")) && !CarC->ServeurPartirEtRevenir() && CarC->ServeurRembourser(50) == 0, TEXT("triche : les fonctions du serveur ne font rien chez un client"));
				CarC->DemanderSignature(TEXT("COURONNE_FENDUE"));
				CarC->DemanderTitre(TEXT("FORTUNE_4"));
				CarC->DemanderPartir();
				Passer();
				return false;
			case 5:
				if ((!CarC->GetMessage().Contains(TEXT("Légende III")) || Depuis < 2.0) && Depuis < 15.0) { return false; }
				Voir(CarS->GetSignature().IsNone() && CarS->TitrePorte().IsEmpty() && CarS->GetDeparts() == 0, TEXT("triche : signature, titre et départ refusés par le serveur"));
				CarC->DemanderSignature(TEXT("CLE_TORDUE"));
				CarC->DemanderTitre(TEXT("FORTUNE_1"));
				Passer();
				return false;
			case 6:
				if ((CarC->GetSignature().IsNone() || CarC->TitrePorte().IsEmpty()) && Depuis < 15.0) { return false; }
				Voir(CarC->GetSignature() == TEXT("CLE_TORDUE") && CarC->TitrePorte() == TEXT("Premiers billets"), TEXT("signature et titre mérités : acceptés, et vus par le joueur"));
				Voir(CarAutre.IsValid() && CarAutre->GetSignature().IsNone(), TEXT("l'autre joueur ne reçoit pas sa signature"));
				// T23 : le plan du coup
				Voir(!CarC->ServeurChoisirPlan(TEXT("COUP_PROPRE"), NAME_None), TEXT("triche : la fonction du serveur ne choisit rien chez un client"));
				CarC->DemanderPlan(TEXT("PAS_UN_PLAN"), NAME_None);
				CarC->DemanderPlan(TEXT("CLIENT"), TEXT("LINGOT"));
				Passer();
				return false;
			case 7:
				if ((!CarC->GetMessage().Contains(TEXT("demande le niveau")) || Depuis < 2.0) && Depuis < 15.0) { return false; }
				Voir(CarS->GetPlan().IsNone() && CarS->GetCible().IsNone(), TEXT("triche : plan inventé et commande au-dessus de son niveau refusés par le serveur"));
				Voir(CarC->GetMessage().Contains(TEXT("demande le niveau")), TEXT("le joueur lit la raison : ") + CarC->GetMessage());
				CarC->DemanderPlan(TEXT("COUP_PROPRE"), TEXT("LINGOT"));
				Passer();
				return false;
			case 8:
				if (CarC->GetPlan().IsNone() && Depuis < 15.0) { return false; }
				Voir(CarC->GetPlan() == TEXT("COUP_PROPRE") && CarS->GetPlan() == TEXT("COUP_PROPRE") && CarS->GetCible().IsNone(), TEXT("plan choisi : accepté, et vu par le joueur"));
				Voir(CarAutre.IsValid() && CarAutre->GetPlan().IsNone(), TEXT("l'autre joueur ne voit pas son plan"));
				// T13, T15 : le tricheur devant les compétences et la planque
				SalonS->ServeurDefinirNiveau(false, 3); // 6 points ; 100 $ propres, 0 $ sale
				CoC = UHotPointCompetences::De(CarC->GetOwner());
				CoS = UHotPointCompetences::De(CarS->GetOwner());
				PlC = UHotPointPlanque::De(CarC->GetOwner());
				PlS = UHotPointPlanque::De(CarS->GetOwner());
				if (!CoC.IsValid() || !CoS.IsValid() || !PlC.IsValid() || !PlS.IsValid()) { Voir(false, TEXT("compétences et planque absentes")); return true; }
				Voir(!CoC->ServeurApprendre(TEXT("PIEDS_LEGERS")) && PlC->ServeurBlanchir(100) == 0 && !PlC->ServeurConstruire(TEXT("BLANCHIMENT")), TEXT("triche : les fonctions du serveur ne font rien chez un client"));
				PlC->ServeurDonnerButin(TEXT("LINGOT"), 5);
				CoC->DemanderApprendre(TEXT("CHEF_DE_BANDE"));
				CoC->DemanderApprendre(TEXT("SIXIEME_SENS"));
				PlC->DemanderConstruire(TEXT("BLANCHIMENT"));
				PlC->DemanderVendre(TEXT("LINGOT"));
				PlC->DemanderBlanchir(MAX_int32);
				PlC->DemanderDemenager();
				Passer();
				return false;
			case 9:
				if ((!PlC->GetMessage().Contains(TEXT("fortune")) || Depuis < 2.0) && Depuis < 15.0) { return false; }
				Voir(CoS->PointsMis(false) == 0 && PlS->Installations(false) == 0 && PlS->Logement().Nom == TEXT("LOFT") && SalonS->GetArgentSale() == 0 && SalonS->GetArgentPropre() == 100,
					TEXT("triche : maîtrise, travaux, lingot inventé, blanchiment et déménagement refusés par le serveur"));
				Voir(PlC->GetMessage().Contains(TEXT("fortune")), TEXT("le joueur lit la raison : ") + PlC->GetMessage());
				CoC->DemanderApprendre(TEXT("PIEDS_LEGERS"));
				CoC->DemanderApprendre(TEXT("PIEDS_LEGERS"));
				Passer();
				return false;
			case 10:
				if (CoC->Rang(TEXT("PIEDS_LEGERS")) < 2 && Depuis < 15.0) { return false; }
				Voir(CoS->Rang(TEXT("PIEDS_LEGERS")) == 2 && CoC->Rang(TEXT("PIEDS_LEGERS")) == 2, TEXT("deux rangs mérités : acceptés, et vus par le joueur"));
				Voir(HotPointCompetences::Bonus(CarC->GetOwner(), TEXT("COURSE")) == HotPointCompetences::Bonus(CarS->GetOwner(), TEXT("COURSE")) && HotPointCompetences::Bonus(CarC->GetOwner(), TEXT("COURSE")) == 3.f,
					TEXT("la même vitesse des deux côtés : 3 %"));
				Voir(CarAutre.IsValid() && UHotPointCompetences::De(CarAutre->GetOwner()) && UHotPointCompetences::De(CarAutre->GetOwner())->PointsMis(false) == 0, TEXT("l'autre joueur ne reçoit pas ses compétences"));
				UGameplayStatics::DeleteGameInSlot(SalonS->CaseSauvegarde(), 0);
				return true;
			default:
				return true;
			}
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T12 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		bool Trouver()
		{
			UWorld* Serveur = nullptr;
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { Serveur = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!Serveur || Clients.Num() < 2) { return false; }
			const APlayerController* PC = Clients[0]->GetFirstPlayerController();
			const APlayerState* Moi = PC ? PC->PlayerState : nullptr;
			if (!Moi) { return false; }
			const int32 Id = Moi->GetPlayerId();
			const auto Chez = [Id](const UWorld* W) -> APlayerState*
			{
				const AGameStateBase* G = W->GetGameState();
				for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>()) { if (PS && PS->GetPlayerId() == Id) { return PS; } }
				return nullptr;
			};
			CarC = UHotPointCarriere::De(Moi);
			CarS = UHotPointCarriere::De(Chez(Serveur));
			SalonS = UHotPointSalon::De(Chez(Serveur));
			CarAutre = UHotPointCarriere::De(Chez(Clients[1]));
			return CarC.IsValid() && CarS.IsValid() && SalonS.IsValid() && CarAutre.IsValid();
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UHotPointCarriere> CarS, CarC, CarAutre;
		TWeakObjectPtr<UHotPointSalon> SalonS;
		TWeakObjectPtr<UHotPointCompetences> CoS, CoC;
		TWeakObjectPtr<UHotPointPlanque> PlS, PlC;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT12Reseau, "HotPoint.T12.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT12Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client); // serveur dédié
	Jeu->SetRunUnderOneProcess(true);
	Jeu->SetPlayNumberOfClients(2);
	Jeu->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& E = Jeu->NetworkEmulationSettings;
	E.bIsNetworkEmulationEnabled = true;
	E.EmulationTarget = NetworkEmulationTarget::Client;
	E.CurrentProfile = TEXT("Custom");
	E.OutPackets.MinLatency = E.OutPackets.MaxLatency = 50;
	E.InPackets.MinLatency = E.InPackets.MaxLatency = 50;
	E.OutPackets.PacketLossPercentage = E.InPackets.PacketLossPercentage = 1;
	Jeu->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Jeu;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT12::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
