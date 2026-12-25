// T13 (25/12) : les compétences : tables, points, portes, reprise, effets et plafonds (fiche TASKS/T13-T15-competences-planque.md).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Competences/HotPointCompetences.h"
#include "Core/HotPointEtatJoueur.h"
#include "GameFramework/GameStateBase.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Munitions/HotPointMunitionsJoueur.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Planque/HotPointPlanque.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"

namespace HotPointT13
{
	/** Un joueur du jeu (son camp se lit sur son état), avec un profil neuf */
	AHotPointEtatJoueur* Joueur(HotPointTR1::FMonde& W, EHotPointEquipe Camp, const TCHAR* Nom)
	{
		UGameplayStatics::DeleteGameInSlot(FString(TEXT("HotPointSalon_")) + Nom, 0);
		APlayerController* PC = W.Monde->SpawnActor<APlayerController>();
		AHotPointEtatJoueur* E = W.Monde->SpawnActor<AHotPointEtatJoueur>();
		E->SetOwner(PC);
		E->SetPlayerName(Nom);
		PC->PlayerState = E;
		E->ServeurDefinirEquipe(Camp);
		UHotPointSalons::Get(W.Monde)->Assurer(E)->ServeurProfilNeuf();
		return E;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT13Regles, FHotPointTR1Test, "HotPoint.T13.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT13Regles::RunTest(const FString&)
{
	namespace Co = HotPointCompetences;
	Co::Recharger();
	HotPointProgression::Recharger();
	TArray<FString> Erreurs;
	Co::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	TestEqual(TEXT("64 compétences"), Co::Toutes().Num(), 64);
	int32 Pretes = 0;
	for (const Co::FCompetence& C : Co::Toutes()) { Pretes += C.bPret ? 1 : 0; }
	AddInfo(FString::Printf(TEXT("%d compétences ont un effet dans le jeu"), Pretes));
	TestTrue(TEXT("au moins 40 prêtes"), Pretes >= 40);
	// chaque effet annoncé est lu quelque part : le nom est cherché dans le code du jeu
	FString Code;
	TArray<FString> Fichiers;
	IFileManager::Get().FindFilesRecursive(Fichiers, *(FPaths::ProjectDir() / TEXT("Source/HotPoint")), TEXT("*.cpp"), true, false);
	for (const FString& F : Fichiers) { FString T; if (!F.Contains(TEXT("Tests/")) && FFileHelper::LoadFileToString(T, *F)) { Code += T; } }
	for (const Co::FEffet& E : Co::Effets()) { TestTrue(E.Nom.ToString() + TEXT(" : lu par le jeu"), Code.Contains(FString::Printf(TEXT("TEXT(\"%s\")"), *E.Nom.ToString()))); }

	HotPointTR1::FMonde W(TEXT("T13_Essai"));
	AHotPointEtatJoueur* V = HotPointT13::Joueur(W, EHotPointEquipe::Bandit, TEXT("T13Voleur"));
	UHotPointSalon* S = UHotPointSalon::De(V);
	UHotPointCompetences* C = UHotPointCompetences::De(V);
	if (!TestTrue(TEXT("composants posés"), S && C)) { return false; }
	FString Raison;

	// --- les points : 3 par niveau, 87 au niveau 30, 2 par palier de Légende
	TestEqual(TEXT("niveau 1 : aucun point"), C->PointsLibres(false), 0);
	TestFalse(TEXT("sans point : refusé"), C->ServeurApprendre(TEXT("DOIGTS_DE_FEE"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("manque 1 point")));
	S->ServeurDefinirNiveau(false, 5);
	TestEqual(TEXT("niveau 5 : 12 points"), C->PointsLibres(false), 12);
	for (int32 I = 0; I < 5; ++I) { TestTrue(TEXT("un rang de plus"), C->ServeurApprendre(TEXT("DOIGTS_DE_FEE"))); }
	TestEqual(TEXT("cinq rangs coûtent 9 points"), C->PointsLibres(false), 3);
	TestFalse(TEXT("pas de sixième rang"), C->ServeurApprendre(TEXT("DOIGTS_DE_FEE"), &Raison));
	TestFalse(TEXT("nom inventé"), C->ServeurApprendre(TEXT("PAS_UNE_COMPETENCE")));
	TestFalse(TEXT("pas encore dans le jeu"), C->ServeurApprendre(TEXT("FREQUENCE"), &Raison));

	// --- la porte : à la mesure de ce qui est construit, jamais hors d'atteinte
	for (const Co::FBranche& B : Co::Branches())
	{
		int32 Libres = 0, Avant = 0;
		const Co::FCompetence *P5 = nullptr, *M = nullptr;
		for (const Co::FCompetence& Q : Co::Toutes())
		{
			if (Q.Branche != B.Nom || !Q.bPret) { continue; }
			Libres += Q.Porte() ? 0 : 9;
			Avant += Q.Maitrise() ? 0 : 9;
			if (Q.Maitrise()) { M = &Q; } else if (Q.Porte()) { P5 = &Q; }
		}
		if (P5) { TestTrue(FString::Printf(TEXT("%s : porte %d dans %d points libres"), *B.Nom.ToString(), Co::Porte(*P5), Libres), Co::Porte(*P5) > 0 && Co::Porte(*P5) <= Libres); }
		if (M) { TestTrue(FString::Printf(TEXT("%s : maîtrise à %d points sur %d"), *B.Nom.ToString(), Co::Porte(*M), Avant), Co::Porte(*M) <= Avant && Co::Porte(*M) > 0); }
	}
	S->ServeurDefinirNiveau(false, 30);
	TestEqual(TEXT("niveau 30 : 87 points"), C->PointsGagnes(false), 87);
	TestFalse(TEXT("porte fermée"), C->ServeurApprendre(TEXT("SIXIEME_SENS"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("Cavale")));
	TestFalse(TEXT("maîtrise fermée"), C->ServeurApprendre(TEXT("CHEF_DE_BANDE")));
	for (const TCHAR* N : { TEXT("PEAU_DURE"), TEXT("PIEDS_LEGERS") }) { for (int32 I = 0; I < 5; ++I) { C->ServeurApprendre(FName(N)); } }
	TestTrue(TEXT("18 points mis : la porte s'ouvre"), C->ServeurApprendre(TEXT("SIXIEME_SENS")));
	S->ServeurEcrireFinDePartie(false, 20000, 0); // le bas du niveau 30, plus deux paliers
	TestEqual(TEXT("deux paliers de Légende : +4"), C->PointsGagnes(false), 91);

	// --- les effets, et rien dans l'autre camp
	TestEqual(TEXT("crochetage : 25 %"), Co::Bonus(V, TEXT("CROCHETAGE")), 25.f);
	TestEqual(TEXT("20 s deviennent 15 s"), Co::DureeCrochetage(V, 20.f), 15.f);
	TestEqual(TEXT("jamais sous 3 s"), Co::DureeCrochetage(V, 3.5f), 3.f);
	TestEqual(TEXT("une serrure de 2 s reste à 2 s"), Co::DureeCrochetage(V, 2.f), 2.f);
	TestEqual(TEXT("course : 7,5 %"), Co::Augmenter(V, TEXT("COURSE"), 100.f), 107.5f);
	TestEqual(TEXT("sans joueur, aucun bonus"), Co::Bonus(nullptr, TEXT("COURSE")), 0.f);
	V->ServeurDefinirEquipe(EHotPointEquipe::Police);
	TestEqual(TEXT("policier : ses compétences de voleur se taisent"), Co::Bonus(V, TEXT("COURSE")), 0.f);
	V->ServeurDefinirEquipe(EHotPointEquipe::Bandit);

	// --- le rôle : trois compétences de la branche au rang 3
	TestTrue(TEXT("pas encore de rôle"), C->Role(false).IsNone());
	for (int32 I = 0; I < 3; ++I) { C->ServeurApprendre(TEXT("SOUFFLE")); }
	TestTrue(TEXT("Cavale : chauffeur"), C->Role(false) == TEXT("CAVALE"));

	// --- sauvegarde relue, puis tout reprendre : gratuit une fois, payant ensuite
	const int32 Mis = C->PointsMis(false);
	S->ServeurSauver();
	S->ServeurCharger();
	TestEqual(TEXT("relu : les mêmes points mis"), C->PointsMis(false), Mis);
	TestEqual(TEXT("relu : le même effet"), Co::Bonus(V, TEXT("CROCHETAGE")), 25.f);
	S->ServeurDonnerArgent(0, 100 - S->GetArgentPropre());
	TestTrue(TEXT("première reprise gratuite"), C->PrixReprise(false) == 0 && C->ServeurReprendre(false));
	TestTrue(TEXT("tous les points reviennent"), C->PointsMis(false) == 0 && C->PointsLibres(false) == 91 && Co::Bonus(V, TEXT("CROCHETAGE")) == 0.f);
	TestFalse(TEXT("rien à reprendre deux fois"), C->ServeurReprendre(false));
	C->ServeurApprendre(TEXT("PEAU_DURE"));
	TestEqual(TEXT("ensuite : 600 $ au niveau 30"), C->PrixReprise(false), 600);
	TestFalse(TEXT("sans argent : refusé, rien ne bouge"), C->ServeurReprendre(false) || C->Rang(TEXT("PEAU_DURE")) != 1);
	S->ServeurDonnerArgent(0, 900);
	TestTrue(TEXT("payée"), C->ServeurReprendre(false) && S->GetArgentPropre() == 400);

	// --- le profil d'un joueur qui a plus de points mis que gagnés est rendu, pas refusé
	for (int32 I = 0; I < 5; ++I) { C->ServeurApprendre(TEXT("PEAU_DURE")); }
	S->ServeurDefinirNiveau(false, 2);
	C->ServeurVerifierPoints();
	TestEqual(TEXT("trop de points mis : tout est rendu"), C->PointsMis(false), 0);

	// --- les munitions : recharge et réserve
	FHotPointRegistreMunitions R;
	R.DonnerArme(TEXT("PISTOLET"), 1);
	R.LegeresEnPlus = 30;
	R.Donner(TEXT("LEGER"), 500);
	TestEqual(TEXT("réserve : 90 + 30"), R.GetReserve(TEXT("LEGER")), 120);
	R.DemanderRecharge(TEXT("PISTOLET"), 0.0);
	const double Normale = R.FinRechargeS;
	R.ChangerArme(NAME_None);
	R.FacteurRecharge = 0.75f;
	R.DemanderRecharge(TEXT("PISTOLET"), 0.0);
	TestTrue(TEXT("recharge 25 % plus courte"), Normale > 0.0 && FMath::IsNearlyEqual(R.FinRechargeS, Normale * 0.75, 0.001));

	// --- la sortie : le réseau prend moins à un bon marchand
	S->ServeurDefinirNiveau(false, 10);
	for (int32 I = 0; I < 5; ++I) { C->ServeurApprendre(TEXT("MARCHAND")); }
	TestTrue(TEXT("20 % deviennent 10 %, 0 % reste 0 %"), HotPointFilieres::CommissionPour(V, 60.f) == HotPointFilieres::CommissionPct(60.f) - 10 && HotPointFilieres::CommissionPour(V, 2600.f) == 0);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT13Police, FHotPointTR1Test, "HotPoint.T13.Police", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT13Police::RunTest(const FString&)
{
	namespace Co = HotPointCompetences;
	HotPointTR1::FMonde W(TEXT("T13_Police"));
	AHotPointEtatJoueur* A = HotPointT13::Joueur(W, EHotPointEquipe::Police, TEXT("T13PolA"));
	AHotPointEtatJoueur* B = HotPointT13::Joueur(W, EHotPointEquipe::Police, TEXT("T13PolB"));
	AHotPointEtatJoueur* V = HotPointT13::Joueur(W, EHotPointEquipe::Bandit, TEXT("T13Vol"));
	AGameStateBase* G = W.Monde->GetGameState();
	if (!G)
	{
		G = W.Monde->SpawnActor<AGameStateBase>();
		W.Monde->SetGameState(G);
	}
	TArray<APawn*> Corps;
	for (AHotPointEtatJoueur* E : { A, B, V })
	{
		G->AddPlayerState(E);
		APawn* P = W.Monde->SpawnActor<ADefaultPawn>(FVector(200.0 * Corps.Num(), 0.0, 100.0), FRotator::ZeroRotator);
		APlayerController* PC = Cast<APlayerController>(E->GetOwner());
		PC->Possess(P);
		Corps.Add(P);
		UHotPointSalon::De(E)->ServeurDefinirNiveau(E != V, 30);
	}
	UHotPointCompetences *CA = UHotPointCompetences::De(A), *CB = UHotPointCompetences::De(B);
	const auto Prendre = [](UHotPointCompetences* C, const TCHAR* N, int32 K) { for (int32 I = 0; I < K; ++I) { C->ServeurApprendre(FName(N)); } };
	TestTrue(TEXT("les pions ont leur joueur"), Corps[0]->GetPlayerState() == A && UHotPointCompetences::De(Corps[0]) == CA);
	TestEqual(TEXT("menottes : 8 s"), Co::DureeMenottes(Corps[0], Corps[2], 8.f), 8.f);
	Prendre(CA, TEXT("MENOTTES_RAPIDES"), 5);
	TestEqual(TEXT("menottes rapides : 6,75 s"), Co::DureeMenottes(Corps[0], Corps[2], 8.f), 6.75f);
	TestEqual(TEXT("jamais sous 2 s"), Co::DureeMenottes(Corps[0], Corps[2], 2.5f), 2.f);
	// --- ce qui sert à toute la police : le meilleur, jamais la somme
	Prendre(CA, TEXT("ZONE_SERREE"), 5);
	Prendre(CB, TEXT("ZONE_SERREE"), 3);
	TestEqual(TEXT("zone : 20 %, pas 32"), Co::Meilleur(W.Monde, TEXT("ZONE")), 20.f);
	// --- le chef d'équipe aide ses collègues, pas lui-même
	Prendre(CB, TEXT("MENOTTES_RAPIDES"), 5);
	Prendre(CB, TEXT("GILET_LOURD"), 5);
	Prendre(CB, TEXT("TIREUR_P"), 5);
	Prendre(CB, TEXT("SECOURISTE_P"), 5);
	Prendre(CB, TEXT("PRISE_FERME"), 5);
	Prendre(CB, TEXT("CHEF_EQUIPE"), 1);
	TestEqual(TEXT("chef d'équipe pris"), CB->Rang(TEXT("CHEF_EQUIPE")), 1);
	TestEqual(TEXT("A près du chef : 6,25 s"), Co::DureeMenottes(Corps[0], Corps[2], 8.f), 6.25f);
	TestEqual(TEXT("le chef seul : 6,75 s"), Co::DureeMenottes(Corps[1], Corps[2], 8.f), 6.75f);
	Corps[1]->SetActorLocation(FVector(5000.0, 0.0, 100.0));
	TestEqual(TEXT("le chef est loin : 6,75 s"), Co::DureeMenottes(Corps[0], Corps[2], 8.f), 6.75f);
	TestEqual(TEXT("relever : 5 s"), Co::DureeReleve(Corps[2], 5.f), 5.f);
	TestEqual(TEXT("secouriste : 3 s"), Co::DureeReleve(Corps[1], 5.f), 3.f);
	// --- le profileur sert une fois par 20 min
	Prendre(CA, TEXT("OEIL_DU_LIMIER"), 5);
	Prendre(CA, TEXT("RAPPORTS_RAPIDES"), 5);
	Prendre(CA, TEXT("PROFILEUR"), 1);
	TestTrue(TEXT("profileur : prêt, puis plus"), CA->ServeurPrendreProfileur(100.0) && !CA->ServeurPrendreProfileur(1200.0) && CA->ServeurPrendreProfileur(1301.0));
	for (AHotPointEtatJoueur* E : { A, B, V }) { UGameplayStatics::DeleteGameInSlot(UHotPointSalon::De(E)->CaseSauvegarde(), 0); }
	return true;
}

#endif
