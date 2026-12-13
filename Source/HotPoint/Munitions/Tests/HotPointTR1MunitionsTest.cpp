// Banc de la réserve de munitions tenue par le serveur (atelier B, chose 16) : HotPoint.TR1.Munitions.*  — sans carte ni image.
// Fusil d'assaut : chargeur 30, recharge 2,3 s, calibre LOURD (Armes.csv) ; LOURD : plafond 200 (Munitions.csv) ; marge 10 %.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "ModeleArme/HotPointTirModele.h"
#include "ModeleArme/Tests/HotPointModeleArmeOutils.h"
#include "Munitions/HotPointMunitionsJoueur.h"

namespace HotPointTR1MunitionsEssai
{

using ER = EHotPointRefusMunitions;
const FName Fusil(TEXT("FUSIL_ASSAUT"));
const FName Pistolet(TEXT("PISTOLET"));
const FName Lourd(TEXT("LOURD"));

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1MunitionsRegistre, FHotPointModeleArmeTest, "HotPoint.TR1.Munitions.Registre", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1MunitionsRegistre::RunTest(const FString&)
{
	FHotPointRegistreMunitions R;
	TestTrue(TEXT("une arme et son chargeur plein"), R.DonnerArme(Fusil) && R.GetChargeur(Fusil) == 30);
	TestFalse(TEXT("le couteau n'a pas de chargeur"), R.DonnerArme(TEXT("COUTEAU")));
	TestEqual(TEXT("8 balles en réserve"), R.Donner(Lourd, 8), 8);
	for (int32 I = 0; I < 30; ++I)
	{
		R.Tirer(Fusil, 1.0 + I * 0.12);
	}
	TestEqual(TEXT("30 tirs : chargeur vide"), R.GetChargeur(Fusil), 0);
	TestEqual(TEXT("le 31e : refusé, chargeur vide"), R.Tirer(Fusil, 5.0), ER::ChargeurVide);

	// recharge partielle : le sac presque vide (8 balles pour un chargeur de 30) devient un cas normal
	TestEqual(TEXT("recharge demandée"), R.DemanderRecharge(Fusil, 10.0), ER::Aucun);
	TestEqual(TEXT("… pendant la recharge, chargeur vide : le tir attend"), R.Tirer(Fusil, 11.0), ER::EnRecharge);
	TestFalse(TEXT("… pas finie à 2,06 s"), R.Avancer(12.06));
	TestTrue(TEXT("… finie à 2,07 s (2,3 s moins 10 %)"), R.Avancer(12.07));
	TestTrue(TEXT("… elle a pris ce qui restait : 8 au chargeur, 0 en réserve"), R.GetChargeur(Fusil) == 8 && R.GetReserve(Lourd) == 0);

	// sans réserve : refusée proprement, sans effet
	R.Tirer(Fusil, 13.0);
	TestEqual(TEXT("réserve vide : recharge refusée"), R.DemanderRecharge(Fusil, 14.0), ER::SansReserve);
	TestFalse(TEXT("… et aucune recharge n'est en cours"), R.EstEnRecharge());
	TestEqual(TEXT("… le chargeur est intact"), R.GetChargeur(Fusil), 7);

	// le plafond du calibre
	TestEqual(TEXT("500 balles données : 200 prises (plafond LOURD)"), R.Donner(Lourd, 500), 200);

	// recharge pleine, puis chargeur plein
	TestEqual(TEXT("recharge"), R.DemanderRecharge(Fusil, 20.0), ER::Aucun);
	R.Avancer(22.1);
	TestTrue(TEXT("… pleine : 30 au chargeur, 177 en réserve"), R.GetChargeur(Fusil) == 30 && R.GetReserve(Lourd) == 177);
	TestEqual(TEXT("chargeur plein : recharge refusée"), R.DemanderRecharge(Fusil, 23.0), ER::ChargeurPlein);

	// demande doublée : sans effet, la recharge garde son heure de début
	R.Tirer(Fusil, 24.0);
	TestEqual(TEXT("recharge à 25,0"), R.DemanderRecharge(Fusil, 25.0), ER::Aucun);
	const double Fin = R.FinRechargeS;
	TestEqual(TEXT("… la même demande à 25,03 (traitée deux fois) : sans effet"), R.DemanderRecharge(Fusil, 25.03), ER::DejaEnCours);
	TestTrue(TEXT("… la fin ne bouge pas"), R.FinRechargeS == Fin);

	// tirer pendant une recharge, avec des balles : la recharge est abandonnée, le tir part
	TestEqual(TEXT("tir pendant la recharge avec 29 balles : il part"), R.Tirer(Fusil, 26.0), ER::Aucun);
	TestFalse(TEXT("… la recharge est abandonnée"), R.EstEnRecharge());
	R.Avancer(40.0);
	TestEqual(TEXT("… et rien n'a été transféré"), R.GetChargeur(Fusil), 28);

	// changer d'arme coupe la recharge
	R.DonnerArme(Pistolet);
	TestEqual(TEXT("recharge du fusil"), R.DemanderRecharge(Fusil, 41.0), ER::Aucun);
	TestTrue(TEXT("le pistolet en main : la recharge du fusil est coupée"), R.ChangerArme(Pistolet) && !R.EstEnRecharge());
	R.Avancer(50.0);
	TestEqual(TEXT("… rien transféré"), R.GetChargeur(Fusil), 28);

	// perdre (mort, arrestation) : tout est rendu
	const FHotPointMunitionsPortees P = R.Perdre();
	TestTrue(TEXT("perdre : réserve et chargeurs rendus"), P.Reserve.FindRef(Lourd) == 177 && P.Chargeurs.FindRef(Fusil) == 28 && P.Chargeurs.FindRef(Pistolet) == 12);
	TestTrue(TEXT("… et plus rien sur lui"), R.GetChargeur(Fusil) == 0 && R.GetReserve(Lourd) == 0 && R.Chargeurs.Num() == 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1MunitionsRetard, FHotPointModeleArmeTest, "HotPoint.TR1.Munitions.Retard", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1MunitionsRetard::RunTest(const FString&)
{
	// heures d'ARRIVÉE au serveur, pour un joueur à 100 ms (50 ms à l'aller) : il commence sa recharge à 10,00 chez lui et tire
	// dès qu'elle finit chez lui (12,30)
	FHotPointRegistreMunitions R;
	R.DonnerArme(Fusil, 0);
	R.Donner(Lourd, 60);
	TestEqual(TEXT("la demande arrive à 10,05"), R.DemanderRecharge(Fusil, 10.05), ER::Aucun);
	TestEqual(TEXT("le premier tir après sa recharge arrive à 12,35 : accepté"), R.Tirer(Fusil, 12.35), ER::Aucun);

	// la demande a pris 100 ms de plus que le tir (gigue) : toujours accepté
	FHotPointRegistreMunitions G;
	G.DonnerArme(Fusil, 0);
	G.Donner(Lourd, 60);
	G.DemanderRecharge(Fusil, 10.15);
	TestEqual(TEXT("demande à 10,15, tir à 12,33 (2,18 s plus tard) : accepté"), G.Tirer(Fusil, 12.33), ER::Aucun);

	// un tricheur qui tire 1 s après le début de sa recharge, chargeur vide : refusé
	FHotPointRegistreMunitions T;
	T.DonnerArme(Fusil, 0);
	T.Donner(Lourd, 60);
	T.DemanderRecharge(Fusil, 10.05);
	TestEqual(TEXT("tir 1 s après le début de la recharge, chargeur vide : refusé"), T.Tirer(Fusil, 11.05), ER::EnRecharge);
	TestEqual(TEXT("… le tir qui suit la fin passe"), T.Tirer(Fusil, 12.2), ER::Aucun);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointTR1MunitionsComposant, FHotPointModeleArmeTest, "HotPoint.TR1.Munitions.Composant", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTR1MunitionsComposant::RunTest(const FString&)
{
	HotPointModeleArmeEssai::FMondeArme W;
	AHotPointTireurEssai* Porteur = W.Monde->SpawnActor<AHotPointTireurEssai>();
	UHotPointMunitionsJoueur* M = Porteur ? NewObject<UHotPointMunitionsJoueur>(Porteur, TEXT("Munitions")) : nullptr;
	if (!TestNotNull(TEXT("un porteur et son registre"), M))
	{
		return false;
	}
	M->RegisterComponent();
	TestTrue(TEXT("trouvé sur son porteur"), UHotPointMunitionsJoueur::De(Porteur) == M);
	Porteur->Arme = Fusil; // l'arme que le serveur voit en main
	int32 Publications = 0;
	M->OnEtatMunitions.AddLambda([&Publications](const FHotPointEtatMunitions&) { ++Publications; });
	TArray<EHotPointRefusMunitions> Refus;
	M->OnRefus.AddLambda([&Refus](FName, EHotPointRefusMunitions R) { Refus.Add(R); });
	FHotPointMunitionsPortees Perdues;
	M->OnPerdues.AddLambda([&Perdues](const FHotPointMunitionsPortees& P) { Perdues = P; });

	W.Monde->TimeSeconds = 10.0;
	M->ServeurDonnerArme(Fusil, 0);
	M->ServeurDonner(Lourd, 8);
	TestTrue(TEXT("l'état est publié au joueur (chargeur, réserve)"), Publications >= 2 && M->GetEtat().Reserve.Num() == 1 && M->GetEtat().Reserve[0].Balles == 8);

	// tricheur : recharger une arme qu'il n'a pas en main
	TestEqual(TEXT("recharger le pistolet, le fusil en main : refusé"), M->ServeurDemanderRecharge(Pistolet), ER::ArmeInconnue);

	// recharge partielle par le composant (l'intention ServerRecharger fait la même chose)
	TestEqual(TEXT("recharge du fusil"), M->ServeurDemanderRecharge(Fusil), ER::Aucun);
	const uint16 VersionAvant = M->GetEtat().Version;
	TestEqual(TEXT("… la même demande doublée : sans effet, pas un refus"), M->ServeurDemanderRecharge(Fusil), ER::DejaEnCours);
	TestEqual(TEXT("… et rien de nouveau n'est publié"), M->GetEtat().Version, VersionAvant);
	W.Monde->TimeSeconds = 12.2;
	M->ServeurSuivre();
	TestTrue(TEXT("… finie : 8 au chargeur (publié)"), M->GetRegistre().GetChargeur(Fusil) == 8 && M->GetEtat().Chargeurs.Num() == 1 && M->GetEtat().Chargeurs[0].Balles == 8);

	// le tricheur qui s'annonce en recharge sans munitions : refusé, et il ne tire pas
	for (int32 I = 0; I < 8; ++I)
	{
		TestTrue(TEXT("tir"), M->ServeurTirer(Fusil));
	}
	TestEqual(TEXT("réserve vide : « je recharge » refusé"), M->ServeurDemanderRecharge(Fusil), ER::SansReserve);
	W.Monde->TimeSeconds = 20.0;
	M->ServeurSuivre();
	EHotPointRefusMunitions Raison = ER::Aucun;
	TestFalse(TEXT("… 8 s plus tard, son tir est refusé"), M->ServeurTirer(Fusil, &Raison));
	TestEqual(TEXT("… chargeur vide"), Raison, ER::ChargeurVide);

	// l'arme change pendant une recharge : coupée
	M->ServeurDonner(Lourd, 30);
	M->ServeurDonnerArme(Pistolet, 0);
	TestEqual(TEXT("recharge du fusil"), M->ServeurDemanderRecharge(Fusil), ER::Aucun);
	Porteur->Arme = Pistolet;
	M->ServeurSuivre();
	TestFalse(TEXT("le pistolet en main : la recharge du fusil est coupée"), M->GetRegistre().EstEnRecharge());

	// mort ou arrestation : tout est rendu
	M->ServeurPerdre();
	TestTrue(TEXT("perdu : sa réserve est rendue pour tomber au sol"), Perdues.Reserve.FindRef(Lourd) == 30);
	TestTrue(TEXT("… et l'état publié est vide"), M->GetEtat().Reserve.Num() == 0 && M->GetEtat().Chargeurs.Num() == 0);
	TestTrue(TEXT("refus comptés : arme pas en main, sans réserve, chargeur vide"), Refus.Num() == 3);
	return true;
}

} // namespace HotPointTR1MunitionsEssai

#endif
