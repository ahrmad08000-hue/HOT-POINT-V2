// Essais du chef d'orchestre de la partie (atelier B, lot 01) : HotPoint.TR1.Partie.*
// Sans carte ni image : un monde de jeu fabriqué par le code (HotPointTR1Outils.h) ; l'horloge avance par ServeurAvancer.
// L'essai réseau (serveur dédié + 2 clients, client tricheur) est dans HotPointTR1ReseauTest.cpp.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointDeconnexionPartie.h"
#include "Partie/HotPointRecherchesPartie.h"
#include "Partie/HotPointResultatsPartie.h"
#include "Partie/HotPointExtractionPartie.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartieEtat.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Police/HotPointForces.h"
#include "Partie/HotPointCompteurPartie.h"
#include "Partie/HotPointFinPartie.h"
#include "Partie/HotPointPresencePartie.h"
#include "Partie/HotPointReapparitionPartie.h"
#include "Partie/HotPointViesPartie.h"
#include "Pieges/HotPointPiege.h"
#include "Piste/HotPointPiste.h"
#include "Progression/HotPointProgression.h"

namespace HotPointTR1Partie
{
	using namespace HotPointTR1;
	using EM = EHotPointMomentPartie;

	struct FMomentVu { EM Ancien; EM Nouveau; float Heure; };

	/** Note chaque moment et chaque annonce dite */
	struct FEcoute
	{
		TArray<FMomentVu> Moments;
		TArray<TPair<FName, float>> Annonces;
		FDelegateHandle H1, H2;
		UHotPointPartie* P = nullptr;

		explicit FEcoute(UHotPointPartie* InP) : P(InP)
		{
			H1 = P->OnMoment.AddLambda([this](EM A, EM N) { Moments.Add({ A, N, P->GetHeurePartieS() }); });
			H2 = P->OnAnnonceServeur.AddLambda([this](const FHotPointAnnonce& A, const TArray<APlayerState*>&) { Annonces.Add({ A.Cle, P->GetHeurePartieS() }); });
		}
		~FEcoute()
		{
			P->OnMoment.Remove(H1);
			P->OnAnnonceServeur.Remove(H2);
		}
		int32 NbAnnonces(FName Cle) const
		{
			int32 N = 0;
			for (const TPair<FName, float>& A : Annonces) { N += A.Key == Cle ? 1 : 0; }
			return N;
		}
		const FMomentVu* Moment(EM M) const
		{
			return Moments.FindByPredicate([M](const FMomentVu& V) { return V.Nouveau == M; });
		}
	};

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieTables, FHotPointTR1Test, "HotPoint.TR1.Partie.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieTables::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	TArray<FString> Erreurs;
	const bool bBon = HotPointPartieDonnees::Verifier(Erreurs);
	for (const FString& E : Erreurs)
	{
		AddError(E);
	}
	TestTrue(TEXT("tables de la partie sans erreur"), bBon);
	// les heures du créateur (15/11) et du socle A, L15
	TestEqual(TEXT("SWAT à 20:00"), HotPointPartieDonnees::Debut(EM::Swat), 1200.f);
	TestEqual(TEXT("armée à 56:00"), HotPointPartieDonnees::Debut(EM::Armee), 3360.f);
	TestEqual(TEXT("gros coups à 08:00"), HotPointPartieDonnees::Debut(EM::GrosCoups), 480.f);
	TestEqual(TEXT("dernier appel à 52:30"), HotPointPartieDonnees::Debut(EM::Convoi), 3150.f);
	TestEqual(TEXT("bouclage à 58:00"), HotPointPartieDonnees::Debut(EM::Bouclage), 3480.f);
	TestEqual(TEXT("fin à 59:00"), HotPointPartieDonnees::Debut(EM::Bilan), 3540.f);
	TestEqual(TEXT("mise en place 20 s avant 0:00"), HotPointPartieDonnees::Debut(EM::MiseEnPlace), -20.f);
	const HotPointPartieDonnees::FLigneAnnonce* Pre = HotPointPartieDonnees::Annonce(TEXT("SWAT_BIENTOT"));
	TestTrue(TEXT("SWAT_BIENTOT existe, à l'heure"), Pre && Pre->bALHeure);
	if (Pre)
	{
		TestEqual(TEXT("SWAT_BIENTOT à 19:00 (suit l'heure du SWAT)"), Pre->Instant(), 1140.f);
	}
	TestEqual(TEXT("4 vies (créateur)"), HotPointPartieDonnees::Reglage(TEXT("vies"), 0.f), 4.f);
	float H = 0.f;
	TestTrue(TEXT("« 19:58 » se lit"), HotPointPartie::LireHeure(TEXT("19:58"), H) && FMath::IsNearlyEqual(H, 1198.f));
	TestFalse(TEXT("« abc » ne se lit pas"), HotPointPartie::LireHeure(TEXT("abc"), H));
	TestEqual(TEXT("écriture de -20 s"), HotPointPartie::EcrireHeure(-20.f), FString(TEXT("-0:20")));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieHorloge, FHotPointTR1Test, "HotPoint.TR1.Partie.Horloge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieHorloge::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	FMonde W;
	UHotPointPartie* P = W.Partie();
	if (!TestNotNull(TEXT("service de la partie"), P))
	{
		return false;
	}
	TestNotNull(TEXT("état répliqué créé au départ du monde"), P->GetEtat());
	TestEqual(TEXT("en attente avant le départ"), P->GetMoment(), EM::Attente);
	W.Passer(5.f);
	TestEqual(TEXT("rien ne bouge sans départ"), P->GetMoment(), EM::Attente);

	FEcoute E(P);
	TestTrue(TEXT("départ accepté"), P->ServeurDemarrer());
	TestFalse(TEXT("second départ refusé"), P->ServeurDemarrer());
	TestEqual(TEXT("mise en place"), P->GetMoment(), EM::MiseEnPlace);
	TestTrue(TEXT("gelé pendant la mise en place"), P->EstGele());
	TestEqual(TEXT("DEPART dit au départ"), E.NbAnnonces(TEXT("DEPART")), 1);
	TestTrue(TEXT("heure -0:20"), FMath::IsNearlyEqual(P->GetHeurePartieS(), -20.f, 0.01f));

	// toute la partie, par pas de 0,5 s
	W.Passer(3640.f, 0.5f);
	const EM Ordre[] = { EM::MiseEnPlace, EM::Police, EM::GrosCoups, EM::Swat, EM::Convoi, EM::Armee, EM::Bouclage, EM::Bilan, EM::Fermee };
	TestEqual(TEXT("9 moments, chacun une fois"), E.Moments.Num(), 9);
	for (int32 I = 0; I < E.Moments.Num() && I < UE_ARRAY_COUNT(Ordre); ++I)
	{
		const FMomentVu& V = E.Moments[I];
		TestEqual(FString::Printf(TEXT("moment n° %d dans l'ordre"), I), V.Nouveau, Ordre[I]);
		const float Attendu = HotPointPartieDonnees::Debut(V.Nouveau);
		TestTrue(FString::Printf(TEXT("%s à la bonne seconde (%.2f pour %.0f)"), *HotPointPartie::NomMoment(V.Nouveau).ToString(), V.Heure, Attendu),
			V.Heure >= Attendu - 0.01f && V.Heure <= Attendu + 0.51f);
	}
	for (const HotPointPartieDonnees::FLigneAnnonce& A : HotPointPartieDonnees::Annonces())
	{
		if (!A.bALHeure)
		{
			TestEqual(FString::Printf(TEXT("%s n'est pas dite par l'horloge"), *A.Cle.ToString()), E.NbAnnonces(A.Cle), 0);
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s dite une fois"), *A.Cle.ToString()), E.NbAnnonces(A.Cle), 1);
		for (const TPair<FName, float>& D : E.Annonces)
		{
			if (D.Key == A.Cle)
			{
				TestTrue(FString::Printf(TEXT("%s à la seconde (%.2f pour %.0f)"), *A.Cle.ToString(), D.Value, A.Instant()),
					D.Value >= A.Instant() - 0.01f && D.Value <= A.Instant() + 0.51f);
			}
		}
	}
	TestEqual(TEXT("fermée à la fin"), P->GetMoment(), EM::Fermee);
	TestTrue(TEXT("heure de fin 59:00"), FMath::IsNearlyEqual(P->GetHeureFinS(), 3540.f, 0.01f));
	TestFalse(TEXT("l'horloge s'arrête à la fermeture"), P->GetEtat() && P->GetEtat()->HorlogeEnMarche());
	const float Arret = P->GetHeurePartieS();
	W.Passer(30.f);
	TestEqual(TEXT("plus rien n'avance après la fermeture"), P->GetHeurePartieS(), Arret);
	TestEqual(TEXT("état répliqué à jour (moment)"), P->GetEtat() ? P->GetEtat()->GetMoment() : EM::Attente, EM::Fermee);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieSaut, FHotPointTR1Test, "HotPoint.TR1.Partie.Saut", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieSaut::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	FMonde W;
	UHotPointPartie* P = W.Partie();
	FEcoute E(P);
	// AllerA démarre la partie si besoin (essai du créateur : HotPoint.Partie.AllerA 19:50)
	TestTrue(TEXT("AllerA 19:58 accepté"), P->ServeurAllerA(1198.f));
	TestEqual(TEXT("gros coups à 19:58"), P->GetMoment(), EM::GrosCoups);
	TestEqual(TEXT("SWAT_BIENTOT (19:00) sauté, pas dit 58 s en retard"), E.NbAnnonces(TEXT("SWAT_BIENTOT")), 0);
	W.Passer(3.f);
	TestEqual(TEXT("SWAT à 20:00"), P->GetMoment(), EM::Swat);
	TestEqual(TEXT("annonce SWAT dite"), E.NbAnnonces(TEXT("SWAT")), 1);

	// en avant de 20:01 à 56:02 : chaque moment franchi est dit aux systèmes, dans l'ordre ; seules les annonces des 5 dernières s
	E.Moments.Reset();
	P->ServeurAllerA(3362.f);
	TestEqual(TEXT("2 moments franchis"), E.Moments.Num(), 2);
	if (E.Moments.Num() == 2)
	{
		TestEqual(TEXT("dernier appel"), E.Moments[0].Nouveau, EM::Convoi);
		TestEqual(TEXT("puis militaires"), E.Moments[1].Nouveau, EM::Armee);
	}
	TestEqual(TEXT("CONVOI pas dit après le saut"), E.NbAnnonces(TEXT("CONVOI")), 0);
	TestEqual(TEXT("ARMEE (56:00) dite : 2 s de retard"), E.NbAnnonces(TEXT("ARMEE")), 1);

	// en arrière : 10:00 ; le SWAT sera annoncé à nouveau
	E.Moments.Reset();
	P->ServeurAllerA(600.f);
	TestEqual(TEXT("gros coups à 10:00"), P->GetMoment(), EM::GrosCoups);
	TestEqual(TEXT("un seul changement en arrière"), E.Moments.Num(), 1);
	P->ServeurAllerA(1199.f);
	W.Passer(2.f);
	TestEqual(TEXT("SWAT dit une seconde fois après le retour en arrière"), E.NbAnnonces(TEXT("SWAT")), 2);

	// vitesse : 10 fois plus vite
	TestTrue(TEXT("vitesse 10 acceptée"), P->ServeurDefinirVitesse(10.f));
	const float Avant = P->GetHeurePartieS();
	W.Passer(1.f);
	TestTrue(TEXT("1 s réelle = 10 s de partie"), FMath::IsNearlyEqual(P->GetHeurePartieS() - Avant, 10.f, 0.05f));
	TestFalse(TEXT("vitesse nulle refusée"), P->ServeurDefinirVitesse(0.f));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieDestinataires, FHotPointTR1Test, "HotPoint.TR1.Partie.Destinataires", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieDestinataires::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	FMonde W;
	UHotPointPartie* P = W.Partie();
	APlayerState* V1 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur1"));
	APlayerState* V2 = W.Joueur(EHotPointEquipe::Bandit, TEXT("Voleur2"));
	APlayerState* Flic = W.Joueur(EHotPointEquipe::Police, TEXT("Policier1"));
	APlayerState* Sans = W.Joueur(EHotPointEquipe::Aucune, TEXT("SansCamp"));
	TestEqual(TEXT("4 joueurs inscrits"), P->GetJoueurs().Num(), 4);
	TestEqual(TEXT("camp fixé"), P->GetCamp(Flic), EHotPointEquipe::Police);
	TestEqual(TEXT("sans camp"), P->GetCamp(Sans), EHotPointEquipe::Aucune);

	auto Recu = [P](APlayerState* PS, FName Cle) -> int32
	{
		int32 N = 0;
		if (const AHotPointPartieJoueur* C = P->GetCanal(PS))
		{
			for (const FHotPointAnnonce& A : C->GetRecues()) { N += A.Cle == Cle ? 1 : 0; }
		}
		return N;
	};

	P->ServeurAllerA(3149.f);
	W.Passer(2.f);
	TestEqual(TEXT("CONVOI (voleurs) : voleur 1"), Recu(V1, TEXT("CONVOI")), 1);
	TestEqual(TEXT("CONVOI (voleurs) : policier"), Recu(Flic, TEXT("CONVOI")), 0);
	TestEqual(TEXT("CONVOI (voleurs) : sans camp"), Recu(Sans, TEXT("CONVOI")), 0);

	TestTrue(TEXT("EXTRACTION_EN_COURS acceptée"), P->ServeurAnnoncer(TEXT("EXTRACTION_EN_COURS"), nullptr, TEXT("Port")));
	TestEqual(TEXT("police seulement : le policier l'a"), Recu(Flic, TEXT("EXTRACTION_EN_COURS")), 1);
	TestEqual(TEXT("police seulement : pas le voleur 1"), Recu(V1, TEXT("EXTRACTION_EN_COURS")), 0);
	TestEqual(TEXT("police seulement : pas le sans camp"), Recu(Sans, TEXT("EXTRACTION_EN_COURS")), 0);
	if (const AHotPointPartieJoueur* C = P->GetCanal(Flic); C && C->GetRecues().Num() > 0)
	{
		TestEqual(TEXT("texte rempli"), C->GetRecues().Last().Texte, FString(TEXT("Extraction en cours : quartier Port")));
	}
	P->ServeurAnnoncer(TEXT("EXTRACTION_VOLEURS"));
	TestEqual(TEXT("voleurs seulement : voleur 2"), Recu(V2, TEXT("EXTRACTION_VOLEURS")), 1);
	TestEqual(TEXT("voleurs seulement : pas le policier"), Recu(Flic, TEXT("EXTRACTION_VOLEURS")), 0);

	TestTrue(TEXT("DERNIERE_VIE à un joueur"), P->ServeurAnnoncer(TEXT("DERNIERE_VIE"), V2));
	TestEqual(TEXT("le voleur 2 l'a"), Recu(V2, TEXT("DERNIERE_VIE")), 1);
	TestEqual(TEXT("le voleur 1 ne l'a pas"), Recu(V1, TEXT("DERNIERE_VIE")), 0);
	TestFalse(TEXT("DERNIERE_VIE sans joueur refusée"), P->ServeurAnnoncer(TEXT("DERNIERE_VIE")));
	TestFalse(TEXT("clé inconnue refusée"), P->ServeurAnnoncer(TEXT("PAS_UNE_CLE")));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieFinTot, FHotPointTR1Test, "HotPoint.TR1.Partie.FinTot", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieFinTot::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	FMonde W;
	UHotPointPartie* P = W.Partie();
	P->ServeurDemarrer();
	TestFalse(TEXT("fin plus tôt refusée pendant la mise en place"), P->ServeurFinirTot(30.f));
	P->ServeurAllerA(1260.f); // 21:00
	FEcoute E(P);
	TestTrue(TEXT("fin plus tôt acceptée"), P->ServeurFinirTot(30.f));
	W.Passer(29.f);
	TestEqual(TEXT("encore en jeu 29 s après"), P->GetMoment(), EM::Swat);
	W.Passer(2.f);
	TestEqual(TEXT("bilan 30 s après"), P->GetMoment(), EM::Bilan);
	TestTrue(TEXT("heure de fin réelle 21:30"), FMath::IsNearlyEqual(P->GetHeureFinS(), 1290.f, 0.3f));
	TestTrue(TEXT("pas de convoi annoncé aux systèmes"), E.Moment(EM::Convoi) == nullptr && E.Moment(EM::Bouclage) == nullptr);
	TestEqual(TEXT("CONVOI jamais dit"), E.NbAnnonces(TEXT("CONVOI")), 0);
	TestEqual(TEXT("FIN dite"), E.NbAnnonces(TEXT("FIN")), 1);
	W.Passer(61.f);
	TestEqual(TEXT("fermée 60 s après le bilan"), P->GetMoment(), EM::Fermee);
	FMonde Autre(TEXT("TR1_ArrestationTardive"));
	UHotPointPartie* Derniere = Autre.Partie();
	Derniere->ServeurAllerA(3538.f);
	TestFalse(TEXT("58:58 + 30 s ne décale pas le bilan"), Derniere->ServeurFinirTot(30.f));
	Autre.Passer(3.f);
	TestEqual(TEXT("Bilan à 59:00 après une arrestation tardive"), Derniere->GetMoment(), EM::Bilan);
	TestEqual(TEXT("Durée réelle plafonnée"), Derniere->GetHeureFinS(), 3540.f);
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieForces, FHotPointTR1Test, "HotPoint.TR1.Partie.Forces", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieForces::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	FMonde W;
	UHotPointPartie* P = W.Partie();
	UHotPointForces* F = UHotPointForces::Get(W.Monde);
	if (!TestNotNull(TEXT("état-major des forces"), F))
	{
		return false;
	}
	P->ServeurAllerA(1500.f);
	TestTrue(TEXT("une seule horloge : les forces sont à 25:00"), FMath::IsNearlyEqual(F->GetHeurePartieS(), 1500.f, 1.f));
	P->ServeurAllerA(300.f);
	TestTrue(TEXT("… et suivent un retour à 5:00"), FMath::IsNearlyEqual(F->GetHeurePartieS(), 300.f, 1.f));
	return true;
}

// ------------------------------------------------------------------------------------------------------------
IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1PartieInterrupteur, FHotPointTR1Test, "HotPoint.TR1.Partie.Interrupteur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1PartieInterrupteur::RunTest(const FString&)
{
	HotPointPartieDonnees::Recharger();
	TestTrue(TEXT("la table dit : règles actives"), HotPointPartieDonnees::ReglesActives());
	HotPointPartieDonnees::ForcerReglesActives(false);
	{
		FMonde W;
		TestNull(TEXT("éteint : pas de partie"), UHotPointPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de vies"), UHotPointViesPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de compteur"), UHotPointCompteurPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de réapparition"), UHotPointReapparitionPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de présence"), UHotPointPresencePartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de fin de partie"), UHotPointFinPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de piste"), UHotPointPiste::Get(W.Monde));
		TestNull(TEXT("éteint : pas de pièges"), UHotPointPieges::Get(W.Monde));
		TestNull(TEXT("éteint : pas de progression"), UHotPointProgressionPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de déconnexion"), UHotPointDeconnexionPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de plus recherchés"), UHotPointRecherchesPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de résultats"), UHotPointResultatsPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas d'extraction"), UHotPointExtractionPartie::Get(W.Monde));
		TestNull(TEXT("éteint : pas de fourgon"), UHotPointFilieres::Get(W.Monde));
		int32 Acteurs = 0;
		for (TActorIterator<AActor> It(W.Monde); It; ++It)
		{
			Acteurs += (It->IsA<AHotPointPartieEtat>() || It->IsA<AHotPointPartieJoueur>()) ? 1 : 0;
		}
		TestEqual(TEXT("éteint : aucun acteur des règles"), Acteurs, 0);
	}
	HotPointPartieDonnees::ForcerReglesActives(TOptional<bool>());
	{
		FMonde W;
		TestNotNull(TEXT("rallumé : la partie revient"), UHotPointPartie::Get(W.Monde));
		TestNotNull(TEXT("rallumé : la piste revient"), UHotPointPiste::Get(W.Monde));
	}
	return true;
}

} // namespace HotPointTR1Partie

#endif
