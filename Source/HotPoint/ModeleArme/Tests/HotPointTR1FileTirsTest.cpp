// Essais de la file de tirs (atelier B, chose 17) : HotPoint.TR1.FileTirs.*  — sans carte ni image.
// Fusil d'assaut : 9 tirs/s (Armes.csv) ; file : 0,5 s, cadence + 10 %, remontée 0,5 s (Data/ModeleArmeFile.csv).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "ModeleArme/HotPointFileTirs.h"
#include "ModeleArme/HotPointModeleArme.h"
#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/Tests/HotPointModeleArmeOutils.h"

namespace HotPointTR1FileTirsEssai
{

constexpr float CadenceFusil = 9.f;

struct FExecute
{
	int32 Id = 0;
	double PlaceS = 0.0;
	double HeureTirS = 0.0;
	double JugeS = 0.0;
	double ExecuteS = 0.0;
};

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1FileTirsPaquet, FHotPointModeleArmeTest, "HotPoint.TR1.FileTirs.Paquet", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1FileTirsPaquet::RunTest(const FString&)
{
	const double I = FHotPointFileTirs::Intervalle(CadenceFusil);
	TestTrue(FString::Printf(TEXT("intervalle de la file : 1/9 s moins 10 %% (%.4f s)"), I), FMath::IsNearlyEqual(I, (1.0 / 9.0) / 1.1, 1e-6));

	// un joueur honnête tire à la cadence ; le réseau se bloque 0,37 s : ses 4 tirs arrivent dans la même image
	FHotPointFileTirs F;
	TArray<FExecute> Faits;
	const auto Traiter = [&F, &Faits](double T)
	{
		F.Traiter(T, [&Faits, T](const FHotPointTirEnFile& X, double Juge) { Faits.Add({ X.Id, X.PlaceS, X.HeureTirS, Juge, T }); });
	};
	int32 Acceptes = 0;
	for (int32 K = 0; K < 4; ++K)
	{
		Acceptes += F.Recevoir(K, 10.40, 10.0 + K / 9.0, CadenceFusil) ? 1 : 0;
	}
	Traiter(10.40);
	TestEqual(TEXT("4 tirs dans la même image après un blocage : 4 acceptés"), Acceptes, 4);
	TestEqual(TEXT("… le premier part tout de suite"), Faits.Num(), 1);
	for (double T = 10.40; T < 11.0; T += 1.0 / 60.0)
	{
		Traiter(T);
	}
	TestEqual(TEXT("… les 4 sont comptés"), Faits.Num(), 4);
	bool bEtales = true;
	bool bASonHeure = true;
	for (int32 K = 0; K < Faits.Num(); ++K)
	{
		bEtales &= K == 0 || Faits[K].PlaceS - Faits[K - 1].PlaceS >= I - 1e-6;
		bASonHeure &= FMath::IsNearlyEqual(Faits[K].JugeS, 10.0 + K / 9.0, 1e-6);
	}
	TestTrue(TEXT("… étalés à la cadence de l'arme"), bEtales);
	TestTrue(TEXT("… chacun jugé à l'heure où il a été tiré"), bASonHeure);

	// un tricheur envoie 10 tirs d'un coup : aucun avantage
	FHotPointFileTirs Tricheur;
	TArray<FExecute> FaitsTricheur;
	int32 AcceptesTricheur = 0;
	for (int32 K = 0; K < 10; ++K)
	{
		AcceptesTricheur += Tricheur.Recevoir(K, 20.0, 20.0, CadenceFusil) ? 1 : 0;
	}
	Tricheur.Traiter(20.0, [&FaitsTricheur](const FHotPointTirEnFile& X, double Juge) { FaitsTricheur.Add({ X.Id, X.PlaceS, X.HeureTirS, Juge, 20.0 }); });
	TestEqual(TEXT("tricheur, 10 tirs d'un coup : 5 acceptés (1 tout de suite, 0,5 s de tir en attente), 5 refusés"), AcceptesTricheur, 5);
	TestEqual(TEXT("… un seul part tout de suite : pas de rafale instantanée"), FaitsTricheur.Num(), 1);
	for (double T = 20.0; T < 20.5 + 1e-6; T += 1.0 / 60.0)
	{
		Tricheur.Traiter(T, [&FaitsTricheur, T](const FHotPointTirEnFile& X, double Juge) { FaitsTricheur.Add({ X.Id, X.PlaceS, X.HeureTirS, Juge, T }); });
	}
	bool bCadence = true;
	for (int32 K = 1; K < FaitsTricheur.Num(); ++K)
	{
		bCadence &= FaitsTricheur[K].ExecuteS - FaitsTricheur[K - 1].ExecuteS >= I - 1.0 / 60.0;
	}
	TestTrue(TEXT("… les autres partent à la cadence, jamais en rafale"), FaitsTricheur.Num() == 5 && bCadence);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1FileTirsReseau, FHotPointModeleArmeTest, "HotPoint.TR1.FileTirs.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1FileTirsReseau::RunTest(const FString&)
{
	// réseau simulé : 50 ms à l'aller, 0 à 20 ms de gigue, 1 % de pertes (paquet renvoyé un aller-retour plus tard), dans l'ordre
	// (appel fiable) ; 50 chargeurs de 30 à 9 tirs/s, une recharge de 2,3 s entre deux ; le serveur traite 60 fois par seconde
	FRandomStream Hasard(161116);
	struct FEnvoi
	{
		double TirS;
		double ArriveeS;
	};
	TArray<FEnvoi> Envois;
	double T = 100.0;
	double Precedente = 0.0;
	int32 Pertes = 0;
	for (int32 Chargeur = 0; Chargeur < 50; ++Chargeur)
	{
		for (int32 B = 0; B < 30; ++B)
		{
			const bool bPerdu = Hasard.FRand() < 0.01f;
			Pertes += bPerdu ? 1 : 0;
			const double Arrivee = FMath::Max(Precedente, T + 0.05 + Hasard.FRand() * 0.02 + (bPerdu ? 0.1 : 0.0));
			Envois.Add({ T, Arrivee });
			Precedente = Arrivee;
			T += 1.0 / 9.0;
		}
		T += 2.3;
	}
	FHotPointFileTirs F;
	int32 Refuses = 0;
	int32 Executes = 0;
	int32 HorsHeure = 0;
	double PlaceAvant = -1.0e9;
	bool bJamaisEnRafale = true;
	int32 Prochain = 0;
	const double Fin = Envois.Last().ArriveeS + 1.0;
	for (double Image = 100.0; Image <= Fin; Image += 1.0 / 60.0)
	{
		while (Prochain < Envois.Num() && Envois[Prochain].ArriveeS <= Image)
		{
			Refuses += F.Recevoir(Prochain, Envois[Prochain].ArriveeS, Envois[Prochain].TirS, CadenceFusil) ? 0 : 1;
			++Prochain;
		}
		F.Traiter(Image, [&](const FHotPointTirEnFile& X, double Juge)
		{
			++Executes;
			HorsHeure += FMath::IsNearlyEqual(Juge, X.HeureTirS, 1e-6) ? 0 : 1;
			bJamaisEnRafale &= X.PlaceS - PlaceAvant >= FHotPointFileTirs::Intervalle(CadenceFusil) - 1e-6;
			PlaceAvant = X.PlaceS;
		});
	}
	TestTrue(FString::Printf(TEXT("pertes tirées dans la simulation : %d"), Pertes), Pertes > 0);
	TestEqual(TEXT("100 ms, gigue et 1 % de pertes, 1 500 tirs honnêtes : aucun refusé"), Refuses, 0);
	TestEqual(TEXT("… tous exécutés"), Executes, 1500);
	TestEqual(TEXT("… chacun jugé à l'heure où il a été tiré"), HorsHeure, 0);
	TestTrue(TEXT("… jamais deux à moins d'un intervalle de cadence"), bJamaisEnRafale);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1FileTirsModele, FHotPointModeleArmeTest, "HotPoint.TR1.FileTirs.Modele", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1FileTirsModele::RunTest(const FString&)
{
	HotPointModeleArme::Recharger();
	HotPointModeleArmeEssai::FMondeArme W;
	AHotPointTireurEssai* Tireur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointTirModele* C = Tireur ? Tireur->Tir.Get() : nullptr;
	if (!TestTrue(TEXT("tireur d'essai et son modèle"), C && C->GetSel() != 0))
	{
		return false;
	}
	TestFalse(TEXT("file de tirs éteinte par défaut"), C->GetFileDeTirs());
	C->SetFileDeTirs(true);
	FHotPointEtatTireur Immobile;
	Tireur->Etat = Immobile;
	Tireur->Visee = FVector::ForwardVector;
	TArray<double> Heures;
	TArray<FName> Armes;
	C->OnTirServeur.AddLambda([&Heures, &Armes](const FVector&, const FHotPointResultatTir& R)
	{
		Heures.Add(R.HeureTirS);
		Armes.Add(R.ArmeValidee);
	});
	// le joueur honnête : sa propre copie du modèle, ses annonces numérotées
	FHotPointModeleArme Joueur;
	Joueur.Prendre(TEXT("FUSIL_ASSAUT"));
	const auto Annonce = [&Joueur, C, &Immobile](double Heure)
	{
		const FHotPointResultatTir R = Joueur.Tirer(Immobile, Heure, FVector::ForwardVector, C->GetSel());
		FHotPointTirAnnonce A;
		A.Arme = TEXT("FUSIL_ASSAUT");
		A.Numero = R.Numero;
		A.HeureS = Heure;
		A.Etat = Immobile;
		A.Visee = FHotPointVecteurExact(FVector::ForwardVector);
		A.Trait = FHotPointVecteurExact(R.Directions[0]);
		return A;
	};
	// 4 tirs tirés à la cadence, arrivés dans la même image (blocage du réseau)
	W.Monde->TimeSeconds = 100.4;
	int32 Acceptes = 0;
	for (int32 K = 0; K < 4; ++K)
	{
		Acceptes += C->ServeurRecevoir(Annonce(100.0 + K / 9.0)) ? 1 : 0;
	}
	TestEqual(TEXT("4 annonces dans la même image : 4 acceptées"), Acceptes, 4);
	TestEqual(TEXT("… une seule part tout de suite au tracé"), Heures.Num(), 1);
	Tireur->Arme = TEXT("PISTOLET");
	for (double T = 100.4; T < 101.0; T += 1.0 / 60.0)
	{
		W.Monde->TimeSeconds = T;
		C->ServeurSuivreFile();
	}
	TestEqual(TEXT("… les 4 partent, à la cadence"), Heures.Num(), 4);
	TestTrue(TEXT("Les quatre gardent la ligne validée avant le changement d'arme"),
		Armes.Num() == 4 && !Armes.ContainsByPredicate([](FName Nom) { return Nom != TEXT("FUSIL_ASSAUT"); }));
	Tireur->Arme = TEXT("FUSIL_ASSAUT");
	bool bASonHeure = Heures.Num() == 4;
	for (int32 K = 0; K < Heures.Num(); ++K)
	{
		bASonHeure &= FMath::IsNearlyEqual(Heures[K], 100.0 + K / 9.0, 1e-4);
	}
	TestTrue(TEXT("… chacune jugée à l'heure où elle a été tirée"), bASonHeure);

	// un tricheur envoie 10 annonces d'un coup
	W.Monde->TimeSeconds = 102.0;
	int32 AcceptesTricheur = 0;
	for (int32 K = 0; K < 10; ++K)
	{
		AcceptesTricheur += C->ServeurRecevoir(Annonce(102.0)) ? 1 : 0;
	}
	TestEqual(TEXT("tricheur, 10 annonces d'un coup : 5 acceptées"), AcceptesTricheur, 5);
	TestEqual(TEXT("… les autres refusées : file pleine"), C->GetDernierRefus(), EHotPointRefusTir::FilePleine);
	TestEqual(TEXT("… une seule part tout de suite"), Heures.Num(), 5);
	return true;
}

} // namespace HotPointTR1FileTirsEssai

#endif
