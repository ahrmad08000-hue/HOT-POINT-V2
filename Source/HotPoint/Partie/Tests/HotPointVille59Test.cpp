#include "Misc/AutomationTest.h"
#if WITH_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/HotPointEtatJoueur.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPresencePartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Reseau/HotPointVilles.h"
#include "Salon/HotPointLobbyRegles.h"
#include "Salon/HotPointSalon.h"
#include "Weapons/HotPointSante.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVille59Recherche, "HotPoint.Ville59.Recherche", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FVille59Recherche::RunTest(const FString&)
{
	using namespace HotPointVilles;
	const FString Liste = TEXT(R"([
		{"hote":"a.test","port":7777,"voleurs":9,"policiers":1,"reservesV":0,"reservesP":0,"secondes":4},
		{"hote":"b.test","port":7777,"voleurs":4,"policiers":5,"reservesV":0,"reservesP":0,"secondes":2939},
		{"hote":"c.test","port":7777,"voleurs":9,"policiers":5,"reservesV":0,"reservesP":0,"secondes":2940},
		{"hote":"d.test","port":7777,"voleurs":9,"policiers":4,"reservesV":1,"reservesP":1,"secondes":0},
		{"hote":"x?listen","port":7777,"voleurs":10,"policiers":4,"reservesV":0,"reservesP":0,"secondes":0}
	])");
	TestEqual(TEXT("le voleur cherche le plus de policiers"), Choisir(Liste,false), FString(TEXT("b.test:7777")));
	TestEqual(TEXT("la police cherche le plus de voleurs"), Choisir(Liste,true), FString(TEXT("a.test:7777")));
	TestEqual(TEXT("ville précédente exclue et places gardées"), Choisir(Liste,false,TEXT("b.test:7777")), FString(TEXT("a.test:7777")));
	TestTrue(TEXT("aucun repli local"), Choisir(TEXT("[]"),true).IsEmpty());
	FHotPointLobbyRegles R;
	for (int32 I=1; I<=17; ++I)
	{
		R.Arriver(I, FString::FromInt(I), 20);
		if (I>11) { R.DefinirCamp(I, EHotPointEquipe::Police); }
		R.DefinirPret(I, true);
	}
	TestEqual(TEXT("15 départs sur 17"), R.FairePartir(10,5).Num(),15);
	TestEqual(TEXT("10 voleurs"), R.NbEnVille(EHotPointEquipe::Bandit),10);
	TestEqual(TEXT("5 policiers"), R.NbEnVille(EHotPointEquipe::Police),5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVille59Service, "HotPoint.Ville59.Service", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FVille59Service::RunTest(const FString&)
{
	using U = EHotPointService;
	FHotPointService S;
	TestTrue(TEXT("entrée à 5:00"),S.Prendre(300.f,U::Patrouille,true));
	TestFalse(TEXT("pas de deuxième service gratuit"),S.Prendre(301.f,U::Patrouille,true));
	TestFalse(TEXT("encore en fonction"), S.Civil(2099.9f));
	TestTrue(TEXT("civil à 35:00"), S.Civil(2100.f));
	TestFalse(TEXT("aucune arrestation"), S.Prendre(2150.f,U::Patrouille));
	S.Credits=7;
	TestTrue(TEXT("SWAT"),S.Prendre(2200.f,U::Swat));
	TestEqual(TEXT("15 minutes"),S.FinS,3100.f);
	TestFalse(TEXT("aucun empilement"), S.Prendre(2300.f,U::Militaire));
	TestTrue(TEXT("militaire"),S.Prendre(3200.f,U::Militaire));
	TestEqual(TEXT("5 minutes"),S.FinS,3500.f);
	TestEqual(TEXT("aucun crédit réutilisable"),S.Credits,0);
	TestEqual(TEXT("aucun salaire civil"),S.TempsPaye(3540.f),3000.f);
	S.Credits=2;
	TestTrue(TEXT("dernier service limité au bilan"),S.Prendre(3510.f,U::Patrouille));
	TestEqual(TEXT("limite à 59:00"),S.FinS,3540.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVille59Butin, "HotPoint.Ville59.Butin", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FVille59Butin::RunTest(const FString&)
{
	TestEqual(TEXT("entrée"),BonusButinVille(0),0.f);
	TestEqual(TEXT("25 minutes"),BonusButinVille(1500.f),25.f);
	TestEqual(TEXT("plafond"),BonusButinVille(3500.f),50.f);
	FHotPointLigneButin L;
	L.chance_pct=10;
	L.categorie=TEXT("OBJET");
	TestEqual(TEXT("10 % devient 15 %"),ChanceButinVille(L,90),15.f);
	L.categorie=TEXT("PIECES");
	TestEqual(TEXT("pièces inchangées"),ChanceButinVille(L,50),10.f);
	L.categorie=TEXT("ARME");
	L.chance_pct=50;
	TestEqual(TEXT("arme commune inchangée"),ChanceButinVille(L,50),50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVille59Ville, "HotPoint.Ville59.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FVille59Ville::RunTest(const FString&)
{
	HotPointTR1::FMonde W(TEXT("Essai59"),0);
	auto* P = W.Partie();
	auto* Presence = UHotPointPresencePartie::Get(W.Monde);
	auto* V = UHotPointViesPartie::Get(W.Monde);
	if (!P || !Presence || !V) { return false; }
	P->ServeurAllerA(2939.f);
	TestTrue(TEXT("entrée à 48:59"),Presence->PeutArriver(EHotPointEquipe::Bandit));
	auto* J = W.Joueur(EHotPointEquipe::Bandit,TEXT("Arrivant"));
	TestEqual(TEXT("une arrivée tardive commence à zéro"),Presence->TempsEnVilleS(J),0.f);
	P->ServeurAllerA(2940.f);
	TestFalse(TEXT("fermé à 49:00"),Presence->PeutArriver(EHotPointEquipe::Police));
	TestEqual(TEXT("une seconde en ville"),Presence->TempsEnVilleS(J),1.f);
	TestTrue(TEXT("mort définitive"),V->ServeurSignalerMort(J,EHotPointCauseVie::Agonie));
	TestTrue(TEXT("pas de spectateur"),V->GetEtat(J)==EHotPointEtatVie::Elimine);
	W.Passer(31.f);
	TestTrue(TEXT("la ville continue sans voleur"),P->EstJouee());
	P->ServeurAllerA(3540.f);
	TestTrue(TEXT("bilan"),P->GetMoment()==EHotPointMomentPartie::Bilan);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVille59Civil, "HotPoint.Ville59.Civil", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FVille59Civil::RunTest(const FString&)
{
	HotPointTR1::FMonde W(TEXT("Service59"),0);
	auto* P = W.Partie();
	auto* E = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	E->ServeurDefinirEquipe(EHotPointEquipe::Police);
	P->ServeurAllerA(0.f);
	E->ServeurDebutService(0.f);
	auto* S = NewObject<UHotPointSante>(E);
	S->RegisterComponent();
	S->ServeurRemettreDebout(S->GetSanteMax(),nullptr,false);
	P->ServeurAllerA(1800.f);
	TestTrue(TEXT("policier devenu civil"),E->GetEquipe()==EHotPointEquipe::Civil);
	S->RecevoirDegats(10000.f,nullptr,true);
	TestTrue(TEXT("plancher à 10 %"),FMath::IsNearlyEqual(S->GetSante(),0.1f*S->GetSanteMax(),0.01f) && !S->EstATerre());
	S->RecevoirDegats(10000.f,nullptr,true);
	TestFalse(TEXT("reste vivant"),S->EstMort());
	// Le client ne peut pas rouvrir gratuitement un service en changeant de contrôleur.
	auto* PC = W.Monde->SpawnActor<APlayerController>();
	auto* Agent = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	Agent->SetOwner(PC);
	PC->PlayerState = Agent;
	Agent->SetPlayerName(TEXT("Reconnexion59"));
	Agent->ServeurDefinirEquipe(EHotPointEquipe::Police);
	P->ServeurInscrire(PC);
	P->ServeurDefinirCamp(Agent,EHotPointEquipe::Police);
	Agent->ServeurCrediterArrestation();
	auto* D = UHotPointDeconnexionPartie::Get(W.Monde);
	TestTrue(TEXT("place gardée"),D && D->ServeurGarderPlace(Agent,EHotPointEquipe::Police));
	auto* Retour = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	Retour->SetPlayerName(TEXT("Reconnexion59"));
	Retour->ServeurDefinirEquipe(EHotPointEquipe::Police);
	if (D) { D->ServeurConfirmerRetour(Retour); }
	TestEqual(TEXT("échéance conservée"), Retour->GetService().FinS, Agent->GetService().FinS);
	TestEqual(TEXT("arrestation conservée"), Retour->GetService().Credits,1);
	auto* Salon = NewObject<UHotPointSalon>(E);
	Salon->RegisterComponent();
	Salon->ServeurDefinirNiveau(false,20,false);
	FString Motif;
	TestFalse(TEXT("pas de commande de voiture à distance"), Salon->ServeurAcheter(TEXT("VOITURE_car_047"),&Motif));
	TestTrue(TEXT("refus lié au lieu de vente"),Motif.Contains(TEXT("concession")));
	return true;
}
#endif
