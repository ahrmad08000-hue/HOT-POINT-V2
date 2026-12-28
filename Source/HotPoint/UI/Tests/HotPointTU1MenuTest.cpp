// Essai des réglages du joueur derrière le menu Échap : HotPoint.TU1.MenuPause
// Depuis le 15/11 le menu est celui du pack de menus du créateur (UI/HotPointMenusPack.h) ; ses écrans se contrôlent en jeu sans
// fenêtre (Tools/joueur/controle_menus.py : clics, ÉCHAP, captures). Cet essai vérifie ce qui est derrière, sans carte ni écran :
//   - les touches (Player/HotPointTouches.h) : une touche prise est échangée, jamais partagée ; ÉCHAP est refusée ; la touche de
//     secours d'une fonction (« & » pour l'arme 1 d'un clavier AZERTY) compte comme prise ; remise aux touches d'origine ;
//   - les réglages (HotPointReglages) : bornes de la sensibilité, du champ de vision et du volume ;
//   - le registre que lisent les barres du menu rend bien ces valeurs.
// Tout ce que l'essai change est remis ; rien n'est enregistré sur le disque.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS

#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "UI/HotPointMenusPack.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTU1MenuPauseTest, "HotPoint.TU1.MenuPause", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTU1MenuPauseTest::RunTest(const FString& Parameters)
{
	// ---- les touches
	const TMap<FName, FKey> Avant = HotPointTouches::Toutes();
	HotPointTouches::Reinitialiser();
	TestEqual(TEXT("Avancer est sur W à l'origine (place du Z d'un AZERTY)"), HotPointTouches::Touche(TEXT("Avancer")), EKeys::W);
	TestTrue(TEXT("une touche libre est acceptée"), HotPointTouches::Changer(TEXT("Avancer"), EKeys::T));
	TestEqual(TEXT("Avancer est sur T"), HotPointTouches::Touche(TEXT("Avancer")), EKeys::T);
	FName Echangee;
	TestTrue(TEXT("une touche prise est acceptée"), HotPointTouches::Changer(TEXT("Avancer"), EKeys::S, &Echangee));
	TestEqual(TEXT("la fonction qui l'avait est nommée"), Echangee, FName(TEXT("Reculer")));
	TestEqual(TEXT("Avancer est sur S"), HotPointTouches::Touche(TEXT("Avancer")), EKeys::S);
	TestEqual(TEXT("Reculer a reçu l'ancienne touche d'Avancer (échange, jamais deux fonctions sur une touche)"), HotPointTouches::Touche(TEXT("Reculer")), EKeys::T);
	TestFalse(TEXT("ÉCHAP est refusée (le chemin vers le menu ne se perd pas)"), HotPointTouches::Changer(TEXT("Sauter"), EKeys::Escape));
	TestEqual(TEXT("Sauter garde sa touche"), HotPointTouches::Touche(TEXT("Sauter")), EKeys::SpaceBar);
	TestFalse(TEXT("un bouton de manette est refusé"), HotPointTouches::Changer(TEXT("Sauter"), EKeys::Gamepad_FaceButton_Bottom));
	TestFalse(TEXT("une fonction inconnue est refusée"), HotPointTouches::Changer(TEXT("Voler"), EKeys::P));
	Echangee = NAME_None;
	TestTrue(TEXT("la touche de secours d'une autre fonction est acceptée"), HotPointTouches::Changer(TEXT("Vue"), EKeys::Ampersand, &Echangee));
	TestEqual(TEXT("« & » était la touche de secours de l'arme 1 : elle est échangée"), Echangee, FName(TEXT("Arme1")));
	TestEqual(TEXT("l'arme 1 a reçu l'ancienne touche de la vue"), HotPointTouches::Touche(TEXT("Arme1")), EKeys::C);
	TSet<FKey> Vues;
	bool bDouble = false;
	for (const FHotPointFonctionTouche& F : HotPointTouches::Fonctions())
	{
		bool bDeja = false;
		Vues.Add(HotPointTouches::Touche(F.Cle), &bDeja);
		bDouble |= bDeja;
	}
	TestFalse(TEXT("aucune touche n'est sur deux fonctions"), bDouble);
	HotPointTouches::Reinitialiser();
	for (const FHotPointFonctionTouche& F : HotPointTouches::Fonctions())
	{
		TestEqual(*FString::Printf(TEXT("touche d'origine de %s"), *F.Cle.ToString()), HotPointTouches::Touche(F.Cle), F.Defaut);
	}
	TestEqual(TEXT("étiquette française d'une touche nommée"), HotPointTouches::Etiquette(EKeys::SpaceBar), FString(TEXT("ESPACE")));
	TestEqual(TEXT("étiquette du clic gauche"), HotPointTouches::Etiquette(EKeys::LeftMouseButton), FString(TEXT("CLIC GAUCHE")));
	HotPointTouches::Changer(TEXT("Agir"), EKeys::F);
	HotPointTouches::Changer(TEXT("Courir"), EKeys::LeftAlt);
	const FString Double = HotPointTouches::InviteAction(TEXT("E (maintenir) — Crocheter\nMaj + E — Casser la vitre"));
	TestEqual(TEXT("Les deux commandes de la voiture suivent les touches"), Double,
		FString(TEXT("F (maintenir) — Crocheter\nALT GAUCHE + F — Casser la vitre")));
	TestEqual(TEXT("Sortie du fourgon"), HotPointTouches::InviteAction(TEXT("À bord\nE : descendre")), FString(TEXT("À bord\nF : descendre")));
	TestEqual(TEXT("Conserver les lettres dans les noms"), HotPointTouches::InviteAction(TEXT("E — Aider MAXIME (12 m)")), FString(TEXT("F — Aider MAXIME (12 m)")));
	HotPointTouches::Remettre(Avant);

	// ---- les réglages et leurs bornes
	const float Sensibilite = HotPointReglages::Sensibilite();
	const float Champ = HotPointReglages::ChampDeVision();
	const float Volume = HotPointReglages::VolumeGeneral();
	const bool bVue = HotPointReglages::VuePremierePersonne();
	HotPointReglages::SetSensibilite(9.f);
	TestEqual(TEXT("sensibilité bornée en haut"), HotPointReglages::Sensibilite(), HotPointReglages::SensibiliteMax);
	HotPointReglages::SetSensibilite(0.f);
	TestEqual(TEXT("sensibilité bornée en bas"), HotPointReglages::Sensibilite(), HotPointReglages::SensibiliteMin);
	HotPointReglages::SetChampDeVision(200.f);
	TestEqual(TEXT("champ de vision borné en haut"), HotPointReglages::ChampDeVision(), HotPointReglages::ChampMax);
	HotPointReglages::SetChampDeVision(10.f);
	TestEqual(TEXT("champ de vision borné en bas"), HotPointReglages::ChampDeVision(), HotPointReglages::ChampMin);
	HotPointReglages::SetVolumeGeneral(3.f);
	TestEqual(TEXT("volume borné en haut"), HotPointReglages::VolumeGeneral(), 1.f);
	// 07.3 : marge d'écran et taille de l'interface, bornées, lues par le registre
	const float Marge = HotPointReglages::MargeEcran();
	const float TailleUI = HotPointReglages::TailleInterface();
	HotPointReglages::SetMargeEcran(9.f);
	TestEqual(TEXT("marge d'écran bornée en haut"), HotPointReglages::MargeEcran(), HotPointReglages::MargeMax);
	HotPointReglages::SetMargeEcran(-2.f);
	TestEqual(TEXT("marge d'écran bornée en bas"), HotPointReglages::MargeEcran(), 0.f);
	HotPointReglages::SetTailleInterface(300.f);
	TestEqual(TEXT("taille de l'interface bornée en haut"), HotPointReglages::TailleInterface(), HotPointReglages::TailleMax);
	HotPointReglages::SetTailleInterface(10.f);
	TestEqual(TEXT("taille de l'interface bornée en bas"), HotPointReglages::TailleInterface(), HotPointReglages::TailleMin);
	{
		double LuUI = 0.0;
		HotPointReglages::SetMargeEcran(2.5f);
		TestTrue(TEXT("le registre connaît la marge d'écran"), UHotPointMenusPack::Lire(nullptr, TEXT("MargeEcran"), LuUI) && FMath::IsNearlyEqual(LuUI, 2.5, 0.01));
		HotPointReglages::SetTailleInterface(110.f);
		TestTrue(TEXT("le registre connaît la taille de l'interface"), UHotPointMenusPack::Lire(nullptr, TEXT("TailleInterface"), LuUI) && FMath::IsNearlyEqual(LuUI, 110.0, 0.01));
	}
	HotPointReglages::SetMargeEcran(Marge);
	HotPointReglages::SetTailleInterface(TailleUI);

	// ---- le registre que lisent les barres du menu
	double Lu = 0.0;
	HotPointReglages::SetChampDeVision(104.f);
	TestTrue(TEXT("le registre connaît le champ de vision"), UHotPointMenusPack::Lire(nullptr, TEXT("ChampDeVision"), Lu));
	TestEqual(TEXT("le registre rend le champ de vision réglé"), Lu, 104.0);
	HotPointReglages::SetVolumeGeneral(0.4f);
	TestTrue(TEXT("le registre connaît le volume général"), UHotPointMenusPack::Lire(nullptr, TEXT("VolumeGeneral"), Lu));
	TestTrue(TEXT("le registre rend le volume en pour cent"), FMath::IsNearlyEqual(Lu, 40.0, 0.01));
	HotPointReglages::SetVuePremierePersonne(true);
	TestTrue(TEXT("le registre connaît la vue"), UHotPointMenusPack::Lire(nullptr, TEXT("Vue"), Lu));
	TestEqual(TEXT("le registre rend la vue à la 1re personne"), Lu, 1.0);
	TestFalse(TEXT("un réglage inconnu est refusé"), UHotPointMenusPack::Lire(nullptr, TEXT("Inconnu"), Lu));
	TestTrue(TEXT("le registre connaît la touche de chaque fonction (barres de la page Touches)"), UHotPointMenusPack::Lire(nullptr, TEXT("Touche_Avancer"), Lu));

	HotPointReglages::SetSensibilite(Sensibilite);
	HotPointReglages::SetChampDeVision(Champ);
	HotPointReglages::SetVolumeGeneral(Volume);
	HotPointReglages::SetVuePremierePersonne(bVue);
	return true;
}

#endif
