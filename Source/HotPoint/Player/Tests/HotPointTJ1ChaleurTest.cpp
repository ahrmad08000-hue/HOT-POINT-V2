// Essai du branchement de la chaleur sur le joueur de la base (15/11) : HotPoint.TJ1.ChaleurTirDuPack
// Chaque tir de la base est déclaré à notre jeu par le serveur (UHotPointPackJoueur::TirDuPack, branchement n° 16 de Tools/joueur).
// L'essai vérifie LA RÈGLE (UHotPointPackJoueur::DeclarerTirSur), sans monde ni base, sur le même banc que les essais T04 :
// le canal d'événements, la chaleur et les crimes branchés l'un à l'autre comme dans une partie.
//   - un tir de pistolet : acte TIR_PISTOLET, la chaleur monte de ses points (Data/ChaleurActes.csv) ; chaque tir compte ;
//   - une rafale de fusil d'assaut (tirs séparés de moins de rafale_pause_s, Data/Armes.csv) : son acte ne compte qu'UNE fois ;
//   - après la pause, une nouvelle rafale compte de nouveau ;
//   - la chaleur redescend selon la règle (« se faire oublier » : un palier par duree_palier_s, Data/Oubli.csv) ;
//   - un policier n'a jamais de chaleur ; une arme inconnue ne déclare rien.
// Les cibles viennent des CSV lus par le jeu (pas de chiffre en dur : on vérifie le branchement, T04 vérifie les chiffres).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "UObject/StrongObjectPtr.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointCrimes.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTablesJeu.h"
#include "Heat/HotPointChaleur.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointCorpsEssai.h"

namespace HotPointTJ1Chaleur
{
	struct FJoueur
	{
		TStrongObjectPtr<AHotPointEtatJoueur> Etat;
		TStrongObjectPtr<APawn> Pion;
		TStrongObjectPtr<USceneComponent> Racine;

		explicit FJoueur(EHotPointEquipe Equipe)
		{
			Etat.Reset(NewObject<AHotPointEtatJoueur>(GetTransientPackage()));
			Pion.Reset(NewObject<APawn>(GetTransientPackage()));
			Racine.Reset(NewObject<USceneComponent>(Pion.Get()));
			Pion->SetRootComponent(Racine.Get());
			Pion->SetPlayerState(Etat.Get());
			Etat->ServeurDefinirEquipe(Equipe);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1ChaleurTirDuPackTest, "HotPoint.TJ1.ChaleurTirDuPack", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1ChaleurTirDuPackTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTJ1Chaleur;
	TStrongObjectPtr<UHotPointEvenements> Canal(NewObject<UHotPointEvenements>(GetTransientPackage()));
	TStrongObjectPtr<UHotPointChaleur> Chaleur(NewObject<UHotPointChaleur>(GetTransientPackage()));
	TStrongObjectPtr<UHotPointCrimes> Crimes(NewObject<UHotPointCrimes>(GetTransientPackage()));
	Chaleur->RechargerTables();
	Chaleur->Brancher(Canal.Get());
	Crimes->Brancher(Canal.Get());
	TMap<TWeakObjectPtr<const AActor>, double> Tirs;

	FHotPointLigneArme Pistolet, Fusil;
	FHotPointLigneActeChaleur ActePistolet, ActeFusil;
	if (!TestTrue(TEXT("les lignes PISTOLET et FUSIL_ASSAUT existent dans Data/Armes.csv"), HotPointTablesJeu::TrouverArme(TEXT("PISTOLET"), Pistolet) && HotPointTablesJeu::TrouverArme(TEXT("FUSIL_ASSAUT"), Fusil))
		|| !TestTrue(TEXT("leurs actes de chaleur existent dans Data/ChaleurActes.csv"), HotPointTablesJeu::TrouverActeChaleur(Pistolet.acte_chaleur, ActePistolet) && HotPointTablesJeu::TrouverActeChaleur(Fusil.acte_chaleur, ActeFusil)))
	{
		return false;
	}
	TestTrue(TEXT("le fusil d'assaut tire en rafales (rafale_pause_s > 0), pas le pistolet"), Fusil.rafale_pause_s > 0.f && Pistolet.rafale_pause_s <= 0.f);

	FJoueur Voleur(EHotPointEquipe::Bandit);
	TestEqual(TEXT("au départ : aucune chaleur"), Voleur.Etat->GetChaleur(), 0.f);

	// ---- le pistolet : chaque tir compte
	TestEqual(TEXT("un tir de pistolet déclare son acte"), UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), TEXT("PISTOLET"), 0.0), Pistolet.acte_chaleur);
	TestEqual(TEXT("la chaleur monte des points du tir de pistolet"), Voleur.Etat->GetChaleur(), ActePistolet.points);
	for (int32 I = 1; I <= 3; ++I)
	{
		UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), TEXT("PISTOLET"), I * 0.3);
	}
	float Attendue = ActePistolet.points * 4.f;
	TestEqual(TEXT("quatre tirs de pistolet : quatre fois les points"), Voleur.Etat->GetChaleur(), Attendue);
	TestTrue(TEXT("un tir rend le voleur recherché"), Voleur.Etat->EstRecherche());

	// ---- le fusil d'assaut : une rafale ne compte qu'une fois
	const double Debut = 10.0;
	TestEqual(TEXT("le premier tir d'une rafale déclare l'acte du fusil"), UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), TEXT("FUSIL_ASSAUT"), Debut), Fusil.acte_chaleur);
	Attendue += ActeFusil.points;
	const double Pas = 1.0 / FMath::Max(Fusil.cadence_par_s, 1.f);
	for (int32 I = 1; I < 10; ++I)
	{
		TestEqual(TEXT("les tirs suivants de la même rafale ne recomptent pas l'acte"), UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), TEXT("FUSIL_ASSAUT"), Debut + I * Pas), FName(NAME_None));
	}
	TestEqual(TEXT("une rafale de dix tirs : une seule fois les points"), Voleur.Etat->GetChaleur(), Attendue);
	const double Reprise = Debut + 9 * Pas + Fusil.rafale_pause_s + 0.2;
	TestEqual(TEXT("après la pause, une nouvelle rafale compte"), UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), TEXT("FUSIL_ASSAUT"), Reprise), Fusil.acte_chaleur);
	Attendue = FMath::Min(Attendue + ActeFusil.points, 100.f);
	TestEqual(TEXT("deux rafales : deux fois les points"), Voleur.Etat->GetChaleur(), Attendue);

	// ---- elle redescend selon la règle : un palier perdu après la durée d'oubli, sans nouveau délit et sans être vu
	const int32 PalierAvant = Voleur.Etat->GetPalier();
	TestTrue(TEXT("le voleur a un palier de chaleur"), PalierAvant >= 1);
	for (float T = 0.f; T < 61.f; T += 0.25f)
	{
		Chaleur->Avancer(0.25f);
	}
	TestTrue(TEXT("après la durée d'oubli la chaleur a baissé"), Voleur.Etat->GetChaleur() < Attendue);
	TestEqual(TEXT("un palier de moins"), Voleur.Etat->GetPalier(), PalierAvant - 1);

	// ---- la police n'a pas de chaleur ; une arme inconnue ne déclare rien
	FJoueur Policier(EHotPointEquipe::Police);
	UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Policier.Pion.Get(), TEXT("PISTOLET"), 100.0);
	TestEqual(TEXT("un policier qui tire n'a pas de chaleur"), Policier.Etat->GetChaleur(), 0.f);
	const float Avant = Voleur.Etat->GetChaleur();
	TestEqual(TEXT("une arme inconnue ne déclare rien"), UHotPointPackJoueur::DeclarerTirSur(Canal.Get(), Tirs, Voleur.Pion.Get(), NAME_None, 200.0), FName(NAME_None));
	TestEqual(TEXT("et la chaleur ne bouge pas"), Voleur.Etat->GetChaleur(), Avant);
	return true;
}

// Essai de la règle du double saut (créateur, 15/11) : HotPoint.TJ1.DoubleSautTir
//   le tir est bloqué à partir de l'impulsion pendant la durée réglée, puis permis même si l'état « double saut » de la base dure
//   encore (jusqu'à l'atterrissage) ; un nouveau double saut bloque de nouveau ; sans double saut, rien n'est jamais bloqué.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1DoubleSautTirTest, "HotPoint.TJ1.DoubleSautTir", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1DoubleSautTirTest::RunTest(const FString& Parameters)
{
	FHotPointBlocageDoubleSaut B;
	const double Duree = 0.30;
	TestFalse(TEXT("au sol, sans double saut : tir permis"), B.Avancer(false, 0.0, Duree));
	TestFalse(TEXT("saut simple (l'état double saut n'est pas actif) : tir permis"), B.Avancer(false, 1.0, Duree));
	TestTrue(TEXT("à l'image de l'impulsion du double saut : tir bloqué"), B.Avancer(true, 2.0, Duree));
	TestTrue(TEXT("0,29 s après l'impulsion : encore bloqué"), B.Avancer(true, 2.29, Duree));
	TestFalse(TEXT("pendant le blocage : pas de signal de reprise"), B.bVientDeFinir);
	TestFalse(TEXT("0,31 s après l'impulsion, encore en l'air (état de la base toujours actif) : tir permis"), B.Avancer(true, 2.31, Duree));
	TestTrue(TEXT("à cette image-là le blocage VIENT de finir : un tir maintenu (arme automatique) repart tout seul"), B.bVientDeFinir);
	TestFalse(TEXT("1 s après, toujours en l'air : tir permis"), B.Avancer(true, 3.0, Duree));
	TestFalse(TEXT("le signal de reprise n'est donné qu'une fois"), B.bVientDeFinir);
	TestFalse(TEXT("à l'atterrissage : tir permis"), B.Avancer(false, 3.32, Duree));
	TestTrue(TEXT("un nouveau double saut bloque de nouveau"), B.Avancer(true, 5.0, Duree));
	TestFalse(TEXT("et se débloque de même"), B.Avancer(true, 5.35, Duree));
	return true;
}

// (la protection « éditeur seulement » couvre tout le fichier : #endif à la fin ; sans elle la version jeu ne compile pas)

// Le tir de la base décidé par le serveur (15/11) : les deux règles qui ne demandent pas de monde. Le reste (annonce, tracé, dégâts)
// est mesuré en jeu : Tools/joueur/essai_serveur_dedie.ps1.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1TirServeurDuPackTest, "HotPoint.TJ1.TirServeurDuPack", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1TirServeurDuPackTest::RunTest(const FString& Parameters)
{
	// la cadence : 9 tirs par seconde (fusil d'assaut), marge de 25 %, 3 tirs groupés tolérés
	FHotPointCadenceTirPack C;
	TestTrue(TEXT("le premier tir passe"), C.Accepter(10.0, 9.f, 0.25f));
	TestTrue(TEXT("deux tirs arrivés dans la même image (le réseau regroupe) passent"), C.Accepter(10.0, 9.f, 0.25f));
	TestTrue(TEXT("un troisième tir groupé passe encore"), C.Accepter(10.0, 9.f, 0.25f));
	TestFalse(TEXT("le quatrième au même instant est refusé"), C.Accepter(10.0, 9.f, 0.25f));
	int32 Honnetes = 0;
	FHotPointCadenceTirPack Honnete;
	for (int32 I = 0; I < 45; ++I)
	{
		Honnetes += Honnete.Accepter(30.0 + I / 9.0, 9.f, 0.25f) ? 1 : 0;      // 9 tirs par seconde pendant 5 s
	}
	TestEqual(TEXT("5 s de tir à la cadence de l'arme : aucun refus"), Honnetes, 45);
	int32 Acceptes = 0;
	FHotPointCadenceTirPack Triche;
	for (int32 I = 0; I < 200; ++I)
	{
		Acceptes += Triche.Accepter(20.0 + I * 0.01, 9.f, 0.25f) ? 1 : 0;     // 100 tirs par seconde annoncés pendant 2 s
	}
	TestTrue(TEXT("100 tirs par seconde annoncés pendant 2 s : la cadence et sa marge, plus les 3 tirs groupés (26 au plus)"), Acceptes <= 26);
	TestTrue(TEXT("et pas moins que la cadence de l'arme (18 en 2 s)"), Acceptes >= 18);
	// la taille du seau se compte en temps (16/11) : une demi-seconde de tir de l'arme, 3 tirs au moins
	TestEqual(TEXT("fusil à 9 par seconde, 0,5 s pardonnée : seau de 5"), FHotPointCadenceTirPack::Capacite(3.f, 0.5f, 9.f), 5.f);
	TestEqual(TEXT("pistolet à 3 par seconde : le seau reste à 3"), FHotPointCadenceTirPack::Capacite(3.f, 0.5f, 3.f), 3.f);
	TestEqual(TEXT("durée à 0 : le contrôle d'avant (3 tirs)"), FHotPointCadenceTirPack::Capacite(3.f, 0.f, 9.f), 3.f);
	TestEqual(TEXT("mitraillette à 12 par seconde : seau de 6"), FHotPointCadenceTirPack::Capacite(3.f, 0.5f, 12.f), 6.f);
	// mesuré le 16/11 à 100 ms : après un silence de 0,37 s, 4 tirs honnêtes arrivent dans la même image du serveur
	FHotPointCadenceTirPack Silence, SilenceAvant;
	bool bTous = true, bTousAvant = true;
	for (int32 I = 0; I < 10; ++I)
	{
		bTous &= Silence.Accepter(50.0 + I / 9.0, 9.f, 0.05f, 5.f);
		bTousAvant &= SilenceAvant.Accepter(50.0 + I / 9.0, 9.f, 0.05f, 3.f);
	}
	for (int32 I = 0; I < 4; ++I)
	{
		bTous &= Silence.Accepter(51.0 + 0.37, 9.f, 0.05f, 5.f);
		bTousAvant &= SilenceAvant.Accepter(51.0 + 0.37, 9.f, 0.05f, 3.f);
	}
	TestTrue(TEXT("seau de 5 : les 4 tirs groupés après 0,37 s de silence passent"), bTous);
	TestFalse(TEXT("seau de 3 (avant) : le 4e était refusé"), bTousAvant);
	// un tricheur à cadence doublée (18 par seconde) pendant 3 s : la cadence de la table + 5 % (28,35), plus le seau une seule fois
	int32 Doubles = 0;
	FHotPointCadenceTirPack Double;
	for (int32 I = 0; I < 54; ++I)
	{
		Doubles += Double.Accepter(60.0 + I / 18.0, 9.f, 0.05f, 5.f) ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("cadence doublée pendant 3 s : %d tirs passent sur 54 (34 au plus : 28,35 + le seau de 5)"), Doubles), Doubles <= 34 && Doubles >= 27);

	// le chargeur compté par le serveur : 12 balles, recharge de 1,5 s (pistolet), tolérance de 15 %
	FHotPointChargeurTirPack Ch;
	int32 Partis = 0;
	for (int32 I = 0; I < 20; ++I)
	{
		Partis += Ch.Tirer(12) ? 1 : 0;
	}
	TestEqual(TEXT("20 tirs annoncés sans recharger : 12 partent, pas un de plus"), Partis, 12);
	Ch.CommencerRecharge(100.0);
	TestFalse(TEXT("0,5 s après le début de la recharge : le chargeur n'est pas rempli"), Ch.TerminerSiAssezLongue(100.5, 1.5f, 0.15f, 12));
	TestFalse(TEXT("et le tir reste refusé"), Ch.Tirer(12));
	TestTrue(TEXT("1,3 s après (dans la tolérance) : rempli"), Ch.TerminerSiAssezLongue(101.3, 1.5f, 0.15f, 12));
	TestTrue(TEXT("le tir repart"), Ch.Tirer(12));
	TestEqual(TEXT("il reste 11 balles"), Ch.Balles, 11);
	Ch.CommencerRecharge(200.0);
	TestFalse(TEXT("une recharge coupée au bout de 0,4 s (changement d'arme) ne remplit pas"), Ch.FinirRecharge(200.4, 1.5f, 0.15f, 12));
	// l'état de recharge retombe chez le serveur (16/11 : la base traite parfois deux fois une demande de recharge)
	FHotPointChargeurTirPack Coupe;
	Coupe.Balles = 0;
	Coupe.CommencerRecharge(300.0);
	TestFalse(TEXT("état retombé après 0,03 s, même arme en main : pas rempli tout de suite"), Coupe.EtatDeRechargeRetombe(300.03, 2.3f, 0.15f, 30, true));
	TestTrue(TEXT("... mais la recharge reste en cours"), Coupe.bEnRecharge);
	TestFalse(TEXT("un tir 1 s après le début : recharge pas finie, pas de balle"), Coupe.TerminerSiAssezLongue(301.0, 2.3f, 0.15f, 30));
	TestTrue(TEXT("un tir 2,3 s après le début : chargeur rempli"), Coupe.TerminerSiAssezLongue(302.3, 2.3f, 0.15f, 30) && Coupe.Balles == 30 && !Coupe.bEnRecharge);
	FHotPointChargeurTirPack Change;
	Change.Balles = 0;
	Change.CommencerRecharge(400.0);
	TestFalse(TEXT("état retombé après 0,4 s, arme changée : coupée"), Change.EtatDeRechargeRetombe(400.4, 2.3f, 0.15f, 30, false));
	TestFalse(TEXT("... et elle n'est plus en cours : rien ne se remplit plus tard"), Change.bEnRecharge || Change.TerminerSiAssezLongue(403.0, 2.3f, 0.15f, 30));
	FHotPointChargeurTirPack Abandon;
	Abandon.Balles = 10;
	Abandon.CommencerRecharge(600.0);
	Abandon.EtatDeRechargeRetombe(600.1, 2.3f, 0.15f, 30, true);
	TestTrue(TEXT("recharge abandonnée avec 10 balles : le tir suivant est jugé, avec les balles d'avant"), !Abandon.TerminerSiAssezLongue(600.5, 2.3f, 0.15f, 30) && Abandon.AbandonnerRechargeSiBalles() && Abandon.Tirer(30) && Abandon.Balles == 9);
	FHotPointChargeurTirPack Vide;
	Vide.Balles = 0;
	Vide.CommencerRecharge(700.0);
	Vide.EtatDeRechargeRetombe(700.1, 2.3f, 0.15f, 30, true);
	TestFalse(TEXT("chargeur vide et recharge pas finie : rien à abandonner, le tir attend"), Vide.AbandonnerRechargeSiBalles() || !Vide.bEnRecharge);
	FHotPointChargeurTirPack Entiere;
	Entiere.Balles = 3;
	Entiere.CommencerRecharge(500.0);
	TestTrue(TEXT("état retombé après 2,3 s : recharge acceptée comme avant"), Entiere.EtatDeRechargeRetombe(502.3, 2.3f, 0.15f, 30, true) && Entiere.Balles == 30);
	TestEqual(TEXT("le chargeur garde ses 11 balles"), Ch.Balles, 11);
	TestFalse(TEXT("et la recharge est bien finie pour le serveur"), Ch.bEnRecharge);

	// le retard réseau : la cible court à 5 m/s vers +Y, une note toutes les 33 ms pendant 2 s ; on garde 1 s
	FHotPointHistoriquePositions H;
	for (int32 I = 0; I <= 60; ++I)
	{
		H.Noter(50.0 + I / 30.0, FVector(0.0, 500.0 * (I / 30.0), 0.0), 1.0);
	}
	const FVector Actuelle(0.0, 1000.0, 0.0);
	TestTrue(TEXT("l'historique ne garde qu'environ 1 s (32 notes au plus)"), H.Notes.Num() <= 32);
	TestTrue(TEXT("il y a 0,2 s la cible était 1 m en arrière"), H.PositionA(51.8, Actuelle).Equals(FVector(0.0, 900.0, 0.0), 1.0));
	TestTrue(TEXT("entre deux notes : au prorata"), H.PositionA(51.75, Actuelle).Equals(FVector(0.0, 875.0, 0.0), 1.0));
	TestTrue(TEXT("un instant dans le futur : la position actuelle"), H.PositionA(53.0, Actuelle).Equals(Actuelle, 0.1));
	TestTrue(TEXT("un instant trop vieux : la plus vieille note gardée, jamais plus loin"), H.PositionA(40.0, Actuelle).Y >= 480.0);
	TestEqual(TEXT("retard de 200 ms : cibles remontées de 200 ms"), FHotPointHistoriquePositions::Recul(0.2, 0.0, 0.5), 0.2);
	TestEqual(TEXT("retard de 900 ms : plafonné à 500 ms (un joueur très en retard ne tire pas dans le passé lointain)"), FHotPointHistoriquePositions::Recul(0.9, 0.0, 0.5), 0.5);
	TestEqual(TEXT("retard négatif (jamais vu) : aucun recul"), FHotPointHistoriquePositions::Recul(-0.1, 0.0, 0.5), 0.0);

	// les échos de la liste d'armes (correction n° 21 de la base) : trois balles envoyées, leurs trois échos reviennent 0,28 s après
	FHotPointEchosArmes Echos;
	Echos.Envoyer(10.00);
	Echos.Envoyer(10.11);
	Echos.Envoyer(10.22);
	TestTrue(TEXT("la première liste qui revient est mon écho : ignorée"), Echos.EstMonEcho(10.28, 3.0));
	TestTrue(TEXT("la deuxième aussi"), Echos.EstMonEcho(10.39, 3.0));
	TestTrue(TEXT("la troisième aussi"), Echos.EstMonEcho(10.50, 3.0));
	TestFalse(TEXT("une liste qui arrive sans envoi en attente vient du serveur : appliquée"), Echos.EstMonEcho(10.60, 3.0));
	Echos.Envoyer(20.0);
	TestFalse(TEXT("un écho jamais revenu est oublié après 3 s : la liste suivante (du serveur) est appliquée"), Echos.EstMonEcho(24.0, 3.0));
	TestEqual(TEXT("et plus rien n'est attendu"), Echos.Envois.Num(), 0);

	// les dégâts selon la distance : les chiffres de Data/Armes.csv
	FHotPointLigneArme Fusil;
	if (!TestTrue(TEXT("FUSIL_ASSAUT existe dans Data/Armes.csv"), HotPointTablesJeu::TrouverArme(TEXT("FUSIL_ASSAUT"), Fusil)))
	{
		return false;
	}
	TestEqual(TEXT("fusil d'assaut à 2,5 m : dégâts pleins"), UHotPointTirPack::DegatsSelonDistance(Fusil, 2.5), Fusil.degats);
	const float AuBout = Fusil.degats * (1.f - Fusil.degats_baisse_pct / 100.f);
	TestEqual(TEXT("à la portée : dégâts baissés du pourcentage de la table"), UHotPointTirPack::DegatsSelonDistance(Fusil, Fusil.portee_m), AuBout, 0.01f);
	const double Milieu = (Fusil.degats_baisse_apres_m + Fusil.portee_m) / 2.0;
	TestEqual(TEXT("à mi-chemin de la baisse : la moitié de la baisse"), UHotPointTirPack::DegatsSelonDistance(Fusil, Milieu), (Fusil.degats + AuBout) / 2.f, 0.01f);
	FHotPointLigneArme Pistolet;
	if (TestTrue(TEXT("PISTOLET existe dans Data/Armes.csv"), HotPointTablesJeu::TrouverArme(TEXT("PISTOLET"), Pistolet)))
	{
		TestEqual(TEXT("pistolet (pas de baisse dans la table) : mêmes dégâts à 39 m"), UHotPointTirPack::DegatsSelonDistance(Pistolet, 39.0), Pistolet.degats);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1VieCommuneTest, "HotPoint.TJ1.VieCommune", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1VieCommuneTest::RunTest(const FString& Parameters)
{
	// une seule vie pour le joueur de la base : la nôtre ; la vie de la base la suit
	FHotPointVieCommune V;
	FHotPointVieCommune::FAccord A = V.Accorder(100.f, 100.f);
	TestEqual(TEXT("premier accord : notre santé fait foi"), A.Vie, 100.f);
	TestEqual(TEXT("premier accord : aucun dégât pour nous"), A.DegatsANous, 0.f);
	TestEqual(TEXT("premier accord : aucun dégât pour la base"), A.DegatsALaBase, 0.f);

	A = V.Accorder(90.f, 100.f);      // la police IA nous a retiré 10 points
	TestEqual(TEXT("nos armes : la vie commune est la nôtre"), A.Vie, 90.f);
	TestEqual(TEXT("nos armes : la base reçoit l'écart par sa fonction de dégâts"), A.DegatsALaBase, 10.f);
	TestEqual(TEXT("nos armes : rien de plus pour nous"), A.DegatsANous, 0.f);

	A = V.Accorder(90.f, 60.f);       // une grenade de la base lui a retiré 30 points
	TestEqual(TEXT("dégâts de la base : la vie commune baisse"), A.Vie, 60.f);
	TestEqual(TEXT("dégâts de la base : notre santé perd l'écart"), A.DegatsANous, 30.f);
	TestEqual(TEXT("dégâts de la base : rien de plus pour la base"), A.DegatsALaBase, 0.f);

	A = V.Accorder(60.f, 65.f);       // la base s'est régénérée seule
	TestEqual(TEXT("régénération de la base : la vie commune ne bouge pas"), A.Vie, 60.f);
	TestEqual(TEXT("régénération de la base : aucun dégât pour nous"), A.DegatsANous, 0.f);
	TestEqual(TEXT("régénération de la base : aucun dégât pour la base (sa vie est seulement reposée)"), A.DegatsALaBase, 0.f);

	A = V.Accorder(50.f, 50.f);       // un tir appliqué des deux côtés (tir d'un joueur de la base sur un autre)
	TestEqual(TEXT("tir appliqué des deux côtés : compté une seule fois"), A.Vie, 50.f);
	TestEqual(TEXT("tir appliqué des deux côtés : rien pour nous"), A.DegatsANous, 0.f);
	TestEqual(TEXT("tir appliqué des deux côtés : rien pour la base"), A.DegatsALaBase, 0.f);

	A = V.Accorder(80.f, 50.f);       // un soin de notre jeu
	TestEqual(TEXT("soin : la vie commune remonte avec la nôtre"), A.Vie, 80.f);
	TestEqual(TEXT("soin : aucun dégât pour nous"), A.DegatsANous, 0.f);
	TestEqual(TEXT("soin : aucun dégât pour la base"), A.DegatsALaBase, 0.f);

	A = V.Accorder(90.f, 70.f);       // soin de 10 chez nous et 10 points perdus par la base dans la même image
	TestEqual(TEXT("soin et dégâts de la base ensemble : les deux comptent"), A.Vie, 80.f);
	TestEqual(TEXT("soin et dégâts de la base ensemble : notre santé perd les dégâts de la base"), A.DegatsANous, 10.f);

	A = V.Accorder(0.f, 80.f);        // notre santé tombe à zéro
	TestEqual(TEXT("à zéro : la vie commune est à zéro"), A.Vie, 0.f);
	TestEqual(TEXT("à zéro : la base reçoit tout ce qui lui reste"), A.DegatsALaBase, 80.f);

	FHotPointVieCommune W;
	W.Accorder(40.f, 40.f);
	A = W.Accorder(40.f, -20.f);      // la base passe sous zéro : jamais de vie négative
	TestEqual(TEXT("vie de la base négative : la vie commune s'arrête à zéro"), A.Vie, 0.f);
	TestEqual(TEXT("vie de la base négative : notre santé perd tout"), A.DegatsANous, 40.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1MaintienToucheTest, "HotPoint.TJ1.MaintienTouche", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1MaintienToucheTest::RunTest(const FString& Parameters)
{
	// « E (maintenir) — Voler la voiture » : 2 s de maintien, par pas d'un dixième de seconde
	FHotPointMaintienTouche M;
	int32 Declenchements = 0;
	for (int32 I = 0; I < 19; ++I)
	{
		Declenchements += M.Avancer(true, 0.1f, 2.f) ? 1 : 0;
	}
	TestEqual(TEXT("rien avant 2 s de maintien"), Declenchements, 0);
	TestTrue(TEXT("la barre du maintien avance (95 %)"), FMath::IsNearlyEqual(M.Avancee(2.f), 0.95f, 0.01f));
	Declenchements += M.Avancer(true, 0.1f, 2.f) ? 1 : 0;
	Declenchements += M.Avancer(true, 0.1f, 2.f) ? 1 : 0;
	TestEqual(TEXT("un seul déclenchement à 2 s"), Declenchements, 1);
	for (int32 I = 0; I < 40; ++I)
	{
		Declenchements += M.Avancer(true, 0.1f, 2.f) ? 1 : 0;
	}
	TestEqual(TEXT("touche gardée enfoncée : toujours un seul déclenchement"), Declenchements, 1);
	M.Avancer(false, 0.1f, 2.f);
	TestEqual(TEXT("touche relâchée : le maintien repart de zéro"), M.Avancee(2.f), 0.f);

	// relâchée avant la fin : rien, et il faut tout refaire
	FHotPointMaintienTouche R;
	for (int32 I = 0; I < 15; ++I)
	{
		R.Avancer(true, 0.1f, 2.f);
	}
	R.Avancer(false, 0.1f, 2.f);
	bool bParti = false;
	for (int32 I = 0; I < 15; ++I)
	{
		bParti |= R.Avancer(true, 0.1f, 2.f);
	}
	TestFalse(TEXT("1,5 s, relâche, 1,5 s : pas de déclenchement"), bParti);

	// une voiture libre : un appui suffit (durée nulle), une seule fois
	FHotPointMaintienTouche Appui;
	TestTrue(TEXT("durée nulle : le premier appui déclenche"), Appui.Avancer(true, 0.016f, 0.f));
	TestFalse(TEXT("durée nulle : pas de second déclenchement tant que la touche est tenue"), Appui.Avancer(true, 0.016f, 0.f));
	return true;
}

// La cadence de l'animation de saut (16/11) : la règle pure. Le reste (planches, réseau) est mesuré en jeu : Tools/joueur/controle_corps_images.py.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTJ1CadenceSautTest, "HotPoint.TJ1.CadenceSaut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTJ1CadenceSautTest::RunTest(const FString& Parameters)
{
	// l'animation de saut du pack est faite pour son saut d'origine : 550 cm/s, gravité 1,0 (relevé du banc)
	const float V0 = 550.f, G = 1.f;
	TestEqual(TEXT("réglage d'origine : la montée se joue à la cadence 1"), FHotPointCadenceSaut::Montee(V0, G, 550.f, 1.f), 1.f);
	TestEqual(TEXT("réglage d'origine : la descente se joue à la cadence 1"), FHotPointCadenceSaut::Descente(V0, G, 550.f, 1.f, 1.f), 1.f);
	TestEqual(TEXT("multiple de descente absent (-1) : comme 1"), FHotPointCadenceSaut::Descente(V0, G, 550.f, 1.f, -1.f), 1.f);
	// « cible » : 555 cm/s, gravité 1,57, descente x1,4 : montée de 0,36 s au lieu de 0,56 s
	TestTrue(TEXT("cible : montée jouée 1,56 fois plus vite"), FMath::IsNearlyEqual(FHotPointCadenceSaut::Montee(V0, G, 555.f, 1.57f), 1.556f, 0.01f));
	TestTrue(TEXT("cible : descente jouée 1,84 fois plus vite"), FMath::IsNearlyEqual(FHotPointCadenceSaut::Descente(V0, G, 555.f, 1.57f, 1.4f), 1.841f, 0.01f));
	// la durée d'animation consommée pendant le saut cible vaut celle du saut d'origine : 2 x 550 / 980 = 1,122 s
	const float Monte = 555.f / (980.f * 1.57f);
	const float Descend = FMath::Sqrt(2.f * (555.f * 555.f / (2.f * 980.f * 1.57f)) / (980.f * 1.57f * 1.4f));
	const float Consomme = Monte * FHotPointCadenceSaut::Montee(V0, G, 555.f, 1.57f) + Descend * FHotPointCadenceSaut::Descente(V0, G, 555.f, 1.57f, 1.4f);
	TestTrue(TEXT("cible : l'animation avance d'autant que pendant le saut d'origine (1,12 s)"), FMath::IsNearlyEqual(Consomme, 2.f * 550.f / 980.f, 0.01f));
	// « entre-deux » : 571 cm/s, gravité 1,39, descente x1,2
	TestTrue(TEXT("entre-deux : montée 1,34"), FMath::IsNearlyEqual(FHotPointCadenceSaut::Montee(V0, G, 571.f, 1.39f), 1.339f, 0.01f));
	TestTrue(TEXT("entre-deux : descente 1,47"), FMath::IsNearlyEqual(FHotPointCadenceSaut::Descente(V0, G, 571.f, 1.39f, 1.2f), 1.467f, 0.01f));
	// valeurs absurdes : jamais autre chose qu'une cadence saine
	TestEqual(TEXT("valeurs nulles : cadence 1"), FHotPointCadenceSaut::Montee(0.f, 1.f, 555.f, 1.57f), 1.f);
	TestEqual(TEXT("cadence bornée à 2,5"), FHotPointCadenceSaut::Montee(V0, G, 100.f, 5.f), 2.5f);
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
