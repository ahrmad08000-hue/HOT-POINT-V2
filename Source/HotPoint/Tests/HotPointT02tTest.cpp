// Essais automatiques de la tâche T02t (fiche TASKS/T02t-turbo-reseau.md), sans monde :
//   HotPoint.T02t.Turbo.Reglages    : Data/Effets.csv porte les chiffres de départ du dossier du turbo (tremblement 1 cm à 35 Hz, 0,1° à 25 Hz,
//                                     entrée 0,1 s, sortie 0,5 s ; lignes 0,2 → 1 en 0,2 s, 1 → 0 en 0,6 s) et l'interrupteur turbo_ecran.
//   HotPoint.T02t.Turbo.Courbes     : le tremblement monte en 0,1 s et descend en 0,5 s ; les lignes partent de 0,2, sont pleines à 0,2 s,
//                                     éteintes 0,6 s après.
//   HotPoint.T02t.Turbo.Tremblement : au niveau 1, sur 4 s : côté et haut-bas au plus 1 cm, tangage et lacet au plus 0,1°, jamais d'avant-arrière
//                                     ni de roulis ; il bouge vraiment, et vite (au moins 8 changements de signe par seconde) ; au niveau 0,5
//                                     la moitié ; au niveau 0 rien.
//   HotPoint.T02t.Turbo.Lignes      : 48 lignes sur 1920 × 1080 ; le centre libre ; la longueur ; l'opacité bornée ; elles avancent vers le bord
//                                     quand la phase avance ; aucune au niveau 0 ou avec 0 ligne ; vitesse ×0,5 / ×1 / ×1,5.
//   HotPoint.T02t.Turbo.Boost       : S17 (12/11) : réglages du boost dans leurs bornes ; champ de vision plein en turbo_champ_montee_s, rendu
//                                     en turbo_champ_retombee_s ; coup de départ jusqu'à turbo_champ_coup_deg, fini en turbo_coup_s, sans saut.
//   HotPoint.T02t.Prediction        : la voiture en réseau sans retard (FHotPointPredictionVoiture) : la touche en service à un pas est la
//                                     dernière datée de ce pas ou d'avant, même arrivée dans le désordre ; aucune → rien ; un état du serveur
//                                     comparé au même pas corrige la voiture d'aujourd'hui et l'historique d'après (une seule fois) ; sous les
//                                     seuils rien ; un pas absent de l'historique rien ; une rotation et son opposé comptent pour le même angle.
// (Le turbo à l'écran dans une partie : HotPoint.T02t.Turbo.Ecran, dans HotPointT02sTest.cpp ; le réseau à deux : HotPoint.T02t.Reseau,
//  dans HotPointT02pTest.cpp.)

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "Vehicles/Effets/HotPointTurboEcran.h"
#include "Vehicles/Voiture/HotPointPredictionVoiture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboReglagesTest, "HotPoint.T02t.Turbo.Reglages", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboReglagesTest::RunTest(const FString& Parameters)
{
	FHotPointLigneEffets E;
	if (!TestTrue(TEXT("Data/Effets.csv : la ligne DEFAUT se lit"), HotPointTableEffets::Trouver(E)))
	{
		return false;
	}
	TestEqual(TEXT("turbo_ecran = 1 (en service)"), E.turbo_ecran, 1.f);
	TestEqual(TEXT("tremblement : 1 cm"), E.turbo_tremblement_position_cm, 1.f);
	TestEqual(TEXT("tremblement : 35 Hz"), E.turbo_tremblement_position_hz, 35.f);
	TestEqual(TEXT("tremblement : 0,07° (20/12, plus doux)"), E.turbo_tremblement_rotation_deg, 0.07f);
	TestEqual(TEXT("tremblement : 25 Hz"), E.turbo_tremblement_rotation_hz, 25.f);
	TestEqual(TEXT("tremblement : entrée 0,1 s"), E.turbo_tremblement_entree_s, 0.1f);
	TestEqual(TEXT("tremblement : sortie 0,5 s"), E.turbo_tremblement_sortie_s, 0.5f);
	TestEqual(TEXT("lignes : départ 0,2"), E.turbo_effet_depart, 0.2f);
	TestEqual(TEXT("lignes : montée 0,2 s"), E.turbo_montee_s, 0.2f);
	TestEqual(TEXT("lignes : retombée 0,6 s"), E.turbo_retombee_s, 0.6f);
	// S17 (13/11, « le turbo, c'est trop enfantin ») : plus de lignes voyantes ; 20/12 : 18 traits fins, pâles et sur les bords (essai Boost)
	TestTrue(TEXT("lignes : aucune ou plus, centre libre et longueur entre 0 et 1, opacité entre 0 et 1"),
		E.turbo_lignes_nombre >= 0.f && E.turbo_lignes_centre_libre > 0.f && E.turbo_lignes_centre_libre < 1.f && E.turbo_lignes_longueur > 0.f
		&& E.turbo_lignes_longueur < 1.f && E.turbo_lignes_opacite > 0.f && E.turbo_lignes_opacite <= 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboCourbesTest, "HotPoint.T02t.Turbo.Courbes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboCourbesTest::RunTest(const FString& Parameters)
{
	const FHotPointLigneEffets E;
	const float Dt = 1.f / 120.f;
	auto Avancer = [&E, Dt](float Niveau, bool bTurbo, float Duree, bool bTremblement)
	{
		const int32 Pas = FMath::RoundToInt(Duree / Dt);
		for (int32 I = 0; I < Pas; ++I)
		{
			Niveau = bTremblement ? HotPointTurboEcranCalcul::AvancerTremblement(Niveau, bTurbo, Dt, E) : HotPointEffetsCalcul::AvancerNiveauTurbo(Niveau, bTurbo, Dt, E);
		}
		return Niveau;
	};
	TestNearlyEqual(TEXT("tremblement : à moitié après 0,05 s"), Avancer(0.f, true, 0.05f, true), 0.5f, 0.02f);
	TestEqual(TEXT("tremblement : plein après 0,1 s"), Avancer(0.f, true, 0.1f, true), 1.f);
	TestNearlyEqual(TEXT("tremblement : à moitié 0,25 s après l'arrêt"), Avancer(1.f, false, 0.25f, true), 0.5f, 0.02f);
	TestEqual(TEXT("tremblement : éteint 0,5 s après l'arrêt"), Avancer(1.f, false, 0.5f, true), 0.f);
	TestTrue(TEXT("lignes : au moins 0,2 dès la première image"), HotPointEffetsCalcul::AvancerNiveauTurbo(0.f, true, Dt, E) >= 0.2f);
	TestTrue(TEXT("lignes : pas encore pleines à 0,1 s"), Avancer(0.f, true, 0.1f, false) < 0.7f);
	TestEqual(TEXT("lignes : pleines après 0,2 s"), Avancer(0.f, true, 0.2f, false), 1.f);
	TestNearlyEqual(TEXT("lignes : à moitié 0,3 s après l'arrêt"), Avancer(1.f, false, 0.3f, false), 0.5f, 0.02f);
	TestEqual(TEXT("lignes : éteintes 0,6 s après l'arrêt"), Avancer(1.f, false, 0.6f, false), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboTremblementTest, "HotPoint.T02t.Turbo.Tremblement", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboTremblementTest::RunTest(const FString& Parameters)
{
	const FHotPointLigneEffets E;
	const double Duree = 4.0, Dt = 1.0 / 2000.0;
	double PlaceMax = 0.0, AngleMax = 0.0, AutreMax = 0.0;
	int32 SignesY = 0, SignesTangage = 0;
	float AncienY = 0.f, AncienTangage = 0.f;
	for (double T = 10.0; T < 10.0 + Duree; T += Dt)
	{
		FVector D;
		FRotator R;
		HotPointTurboEcranCalcul::Tremblement(T, 1.f, E, D, R);
		PlaceMax = FMath::Max(PlaceMax, FMath::Max(FMath::Abs(D.Y), FMath::Abs(D.Z)));
		AngleMax = FMath::Max(AngleMax, FMath::Max(FMath::Abs(R.Pitch), FMath::Abs(R.Yaw)));
		AutreMax = FMath::Max(AutreMax, FMath::Abs(D.X) + FMath::Abs(R.Roll));
		SignesY += (D.Y * AncienY < 0.f) ? 1 : 0;
		SignesTangage += (R.Pitch * AncienTangage < 0.f) ? 1 : 0;
		AncienY = static_cast<float>(D.Y);
		AncienTangage = static_cast<float>(R.Pitch);
	}
	AddInfo(FString::Printf(TEXT("niveau 1 sur %.0f s : au plus %.3f cm, %.4f° ; changements de signe par seconde : côté %.1f, tangage %.1f"), Duree, PlaceMax, AngleMax,
		SignesY / Duree, SignesTangage / Duree));
	TestTrue(TEXT("côté et haut-bas : au plus 1 cm, et ils bougent (plus de 0,3 cm)"), PlaceMax <= 1.0 + 1e-4 && PlaceMax > 0.3);
	TestTrue(TEXT("tangage et lacet : au plus 0,1°, et ils bougent (plus de 0,03°)"), AngleMax <= 0.1 + 1e-5 && AngleMax > 0.03);
	TestEqual(TEXT("ni avant-arrière ni roulis"), AutreMax, 0.0);
	TestTrue(TEXT("un tremblement rapide : au moins 8 changements de signe par seconde (côté et tangage)"), SignesY / Duree >= 8.0 && SignesTangage / Duree >= 8.0);

	double DemiMax = 0.0;
	for (double T = 10.0; T < 12.0; T += Dt)
	{
		FVector D;
		FRotator R;
		HotPointTurboEcranCalcul::Tremblement(T, 0.5f, E, D, R);
		DemiMax = FMath::Max(DemiMax, FMath::Max(FMath::Abs(D.Y), FMath::Abs(D.Z)));
	}
	TestTrue(TEXT("niveau 0,5 : au plus 0,5 cm"), DemiMax <= 0.5 + 1e-4 && DemiMax > 0.1);
	FVector D;
	FRotator R;
	HotPointTurboEcranCalcul::Tremblement(11.3, 0.f, E, D, R);
	TestTrue(TEXT("niveau 0 : rien"), D.IsZero() && R.IsZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboLignesTest, "HotPoint.T02t.Turbo.Lignes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboLignesTest::RunTest(const FString& Parameters)
{
	FHotPointLigneEffets E;
	const FVector2D Taille(1920.0, 1080.0);
	const FVector2D Centre = Taille * 0.5;
	const double Rayon = Centre.Size();
	TArray<FHotPointLigneVitesse> Traits;
	HotPointTurboEcranCalcul::Lignes(3.7, 1.f, Taille, E, Traits);
	TestEqual(TEXT("niveau 1 : turbo_lignes_nombre lignes"), Traits.Num(), FMath::RoundToInt(E.turbo_lignes_nombre));
	bool bLibre = true, bLongueur = true, bOpacite = true, bVersBord = true;
	for (const FHotPointLigneVitesse& L : Traits)
	{
		const double R0 = (L.Debut - Centre).Size();
		const double R1 = (L.Fin - Centre).Size();
		bLibre &= R0 >= E.turbo_lignes_centre_libre * Rayon - 0.01;
		bLongueur &= FMath::IsNearlyEqual((L.Fin - L.Debut).Size(), E.turbo_lignes_longueur * Rayon, 0.01);
		bOpacite &= L.Opacite >= 0.f && L.Opacite <= E.turbo_lignes_opacite + 1e-6f;
		bVersBord &= R1 > R0;
	}
	TestTrue(TEXT("le centre reste libre (turbo_lignes_centre_libre)"), bLibre);
	TestTrue(TEXT("longueur : turbo_lignes_longueur du rayon"), bLongueur);
	TestTrue(TEXT("opacité : de 0 à turbo_lignes_opacite"), bOpacite);
	TestTrue(TEXT("chaque ligne va du centre vers le bord"), bVersBord);

	// la phase avance un peu (moins d'un passage) : chaque ligne s'éloigne du centre dans la même direction
	TArray<FHotPointLigneVitesse> Apres;
	HotPointTurboEcranCalcul::Lignes(3.7 + 0.01, 1.f, Taille, E, Apres);
	int32 Avancent = 0;
	for (int32 I = 0; I < Traits.Num() && I < Apres.Num(); ++I)
	{
		Avancent += (Apres[I].Debut - Centre).Size() > (Traits[I].Debut - Centre).Size() ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("phase +0,01 : %d lignes sur %d avancent vers le bord (les autres repartent du centre)"), Avancent, Traits.Num()));
	TestTrue(TEXT("les lignes avancent vers le bord quand la phase avance (au moins 90 %)"), Avancent >= FMath::CeilToInt(0.9 * Traits.Num()));

	HotPointTurboEcranCalcul::Lignes(3.7, 0.f, Taille, E, Traits);
	TestEqual(TEXT("niveau 0 : aucune ligne"), Traits.Num(), 0);
	E.turbo_lignes_nombre = 0.f;
	HotPointTurboEcranCalcul::Lignes(3.7, 1.f, Taille, E, Traits);
	TestEqual(TEXT("turbo_lignes_nombre 0 : aucune ligne"), Traits.Num(), 0);

	TestEqual(TEXT("vitesse des lignes : ×0,5 à l'arrêt"), HotPointTurboEcranCalcul::FacteurVitesseLignes(0.f), 0.5f);
	TestEqual(TEXT("vitesse des lignes : ×1 à 150 km/h"), HotPointTurboEcranCalcul::FacteurVitesseLignes(150.f), 1.f);
	TestEqual(TEXT("vitesse des lignes : ×1,5 au plus"), HotPointTurboEcranCalcul::FacteurVitesseLignes(400.f), 1.5f);
	return true;
}

// S17 (12/11) : le boost « dessin animé » (champ de vision, coup de départ) et ses réglages de Data/Effets.csv
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tTurboBoostTest, "HotPoint.T02t.Turbo.Boost", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tTurboBoostTest::RunTest(const FString& Parameters)
{
	FHotPointLigneEffets E;
	if (!TestTrue(TEXT("Data/Effets.csv : la ligne DEFAUT se lit"), HotPointTableEffets::Trouver(E)))
	{
		return false;
	}
	// S17 (13/11) : turbo réaliste, sans anneau. 20/12 : la vue s'ouvre en 0,24 s avec un léger coup, et des traits discrets sur les bords.
	// Garde-fou contre le « trop enfantin » du créateur : traits peu nombreux, fins, pâles, jamais au centre.
	TestTrue(TEXT("boost : traits absents ou discrets (24 au plus, 3 px, opacité 0,3, 60 % du centre libre)"), E.turbo_lignes_nombre == 0.f
		|| (E.turbo_lignes_nombre <= 24.f && E.turbo_lignes_epaisseur_px <= 3.f && E.turbo_lignes_opacite <= 0.3f && E.turbo_lignes_centre_libre >= 0.6f));
	TestTrue(TEXT("boost : champ ouvert en douceur (5 à 20°, en 0,2 s au moins), coup de 5° au plus, pas d'anneau, flamme toujours"),
		E.turbo_champ_deg >= 5.f && E.turbo_champ_deg <= 20.f && E.turbo_champ_montee_s >= 0.2f && E.turbo_champ_coup_deg >= 0.f && E.turbo_champ_coup_deg <= 5.f
		&& E.turbo_coup_s >= 0.1f && E.turbo_coup_s <= 1.f && E.turbo_anneau_opacite == 0.f && E.turbo_flamme_toujours > 0.5f);
	TestTrue(TEXT("boost réaliste : flamme (20 à 150 cm), air chaud (indice 1 à 1,2), traînées (0 à 500 cm)"),
		E.boost_realiste > 0.5f && E.boost_flamme_longueur_cm >= 20.f && E.boost_flamme_longueur_cm <= 150.f && E.boost_chaleur_indice >= 1.f && E.boost_chaleur_indice <= 1.2f
		&& E.boost_trainee_longueur_cm >= 0.f && E.boost_trainee_longueur_cm <= 500.f);
	TestTrue(TEXT("boost : image déformée sur les bords (aberration, vignette, flou, saturation) dans leurs bornes"),
		E.turbo_aberration >= 0.f && E.turbo_aberration <= 5.f && E.turbo_vignette > 0.f && E.turbo_vignette <= 1.f && E.turbo_flou >= 0.f && E.turbo_flou <= 1.f
		&& E.turbo_saturation >= 1.f && E.turbo_saturation <= 1.5f);

	// le champ : 0 sans turbo ; plein en turbo_champ_montee_s ; rendu en turbo_champ_retombee_s
	const float Dt = 1.f / 120.f;
	float Niveau = 0.f;
	TestEqual(TEXT("champ : rien sans turbo ni coup"), HotPointTurboEcranCalcul::ChampAjouteDeg(0.f, 0.f, E), 0.f);
	const int32 PasMontee = FMath::CeilToInt(E.turbo_champ_montee_s / Dt);
	for (int32 I = 0; I < PasMontee; ++I)
	{
		Niveau = HotPointTurboEcranCalcul::AvancerChamp(Niveau, true, Dt, E);
	}
	TestEqual(TEXT("champ : plein après turbo_champ_montee_s"), Niveau, 1.f);
	TestNearlyEqual(TEXT("champ : turbo_champ_deg ajoutés au plein, coup fini"), HotPointTurboEcranCalcul::ChampAjouteDeg(1.f, 0.f, E), E.turbo_champ_deg, 1e-4f);
	const int32 PasRetombee = FMath::CeilToInt(E.turbo_champ_retombee_s / Dt);
	for (int32 I = 0; I < PasRetombee; ++I)
	{
		Niveau = HotPointTurboEcranCalcul::AvancerChamp(Niveau, false, Dt, E);
	}
	TestEqual(TEXT("champ : rendu après turbo_champ_retombee_s"), Niveau, 0.f);

	// le coup : 1 au départ, 0 après turbo_coup_s ; il ajoute au plus turbo_champ_coup_deg, rien au tout début ni à la fin, sans saut
	float Coup = 1.f, Plus = 0.f, Avant = HotPointTurboEcranCalcul::ChampAjouteDeg(0.f, Coup, E), SautMax = 0.f;
	TestTrue(TEXT("coup : presque rien à l'instant du départ (pas de saut d'image)"), Avant <= 0.05f * E.turbo_champ_coup_deg + 1e-4f);
	const int32 PasCoup = FMath::CeilToInt(E.turbo_coup_s / Dt);
	for (int32 I = 0; I < PasCoup; ++I)
	{
		Coup = HotPointTurboEcranCalcul::AvancerCoup(Coup, Dt, E);
		const float Champ = HotPointTurboEcranCalcul::ChampAjouteDeg(0.f, Coup, E);
		Plus = FMath::Max(Plus, Champ);
		SautMax = FMath::Max(SautMax, FMath::Abs(Champ - Avant));
		Avant = Champ;
	}
	AddInfo(FString::Printf(TEXT("coup de départ : au plus %.2f° en plus (réglage %.1f°), plus grand saut d'une image (1/120 s) %.2f°"), Plus, E.turbo_champ_coup_deg, SautMax));
	TestEqual(TEXT("coup : fini après turbo_coup_s"), Coup, 0.f);
	TestTrue(TEXT("coup : il monte jusqu'à presque turbo_champ_coup_deg (0 : pas de coup)"), Plus >= 0.95f * E.turbo_champ_coup_deg && Plus <= E.turbo_champ_coup_deg + 1e-4f);
	TestTrue(TEXT("coup : aucun saut de plus de 1° d'une image à l'autre"), SautMax <= 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT02tPredictionTest, "HotPoint.T02t.Prediction", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT02tPredictionTest::RunTest(const FString& Parameters)
{
	// ---- les touches datées ----
	FHotPointPredictionVoiture P;
	FHotPointEntreesVoiture A, B, C, Sortie;
	A.Gaz = 1.f;
	B.Volant = -1.f;
	C.Frein = 1.f;
	Sortie.bNitro = true;
	TestFalse(TEXT("aucune touche : rien (la touche d'avant est gardée)"), P.EntreePourPas(100, Sortie));
	TestTrue(TEXT("aucune touche : la sortie ne change pas"), Sortie.bNitro);
	P.AjouterEntree(110, B);
	P.AjouterEntree(100, A);
	P.AjouterEntree(120, C);
	TestFalse(TEXT("pas 99 : toutes les touches sont plus tard"), P.EntreePourPas(99, Sortie));
	TestTrue(TEXT("pas 105 : la touche du pas 100 (arrivée après celle du 110)"), P.EntreePourPas(105, Sortie) && Sortie == A);
	TestTrue(TEXT("pas 110 : celle du pas 110"), P.EntreePourPas(110, Sortie) && Sortie == B);
	TestTrue(TEXT("pas 119 : toujours celle du pas 110"), P.EntreePourPas(119, Sortie) && Sortie == B);
	TestTrue(TEXT("pas 200 : la dernière (120)"), P.EntreePourPas(200, Sortie) && Sortie == C);
	TestEqual(TEXT("les touches passées sont jetées, la dernière gardée"), P.NombreEntrees(), 1);
	P.AjouterEntree(130, A);
	P.AjouterEntree(130, B);
	TestTrue(TEXT("même pas : la plus récente remplace"), P.EntreePourPas(130, Sortie) && Sortie == B);

	// Envoi répété tant que la touche est maintenue, puis coupure, changement
	// d'horloge et remplacement du conducteur. Aucun gaz hérité du siège précédent.
	FHotPointPredictionVoiture Flux;
	A.bNitro = true;
	Flux.Recevoir(A, 100);
	Flux.LireCommandes(100, .01f, Sortie);
	Flux.Recevoir(A, 100);
	Flux.LireCommandes(125, .42f, Sortie);
	TestTrue(TEXT("brève perte, accélération maintenue"), Sortie == A);
	Flux.LireCommandes(131, .1f, Sortie);
	TestTrue(TEXT("coupure prolongée, plus de turbo ni de gaz"), Sortie == FHotPointEntreesVoiture());
	Flux.Recevoir(A, 100);
	Flux.LireCommandes(132, .01f, Sortie);
	TestTrue(TEXT("reprise sur confirmation de pédale maintenue"), Sortie == A);
	Flux.Recevoir(C);
	Flux.LireCommandes(133, .01f, Sortie);
	TestTrue(TEXT("sans horloge, le frein remplace les anciennes touches datées"), Sortie == C);
	Flux.Reinitialiser();
	Flux.Recevoir(B, 150);
	Flux.LireCommandes(149, .01f, Sortie);
	TestTrue(TEXT("conducteur suivant, commandes neutres avant le premier pas"), Sortie == FHotPointEntreesVoiture());
	Flux.LireCommandes(150, .01f, Sortie);
	TestTrue(TEXT("la nouvelle direction arrive au bon pas"), Sortie == B);

	// ---- le recalage ----
	FHotPointPredictionVoiture R;
	for (int32 Pas = 0; Pas < 10; ++Pas)
	{
		FHotPointEtatCorps E;
		E.Pas = Pas;
		E.Place = FVector(100.0 * Pas, 0.0, 50.0);
		E.Vitesse = FVector(6000.0, 0.0, 0.0);
		R.Noter(E);
	}
	FHotPointEtatCorps Actuel;
	Actuel.Pas = 10;
	Actuel.Place = FVector(1000.0, 0.0, 50.0);
	Actuel.Vitesse = FVector(6000.0, 0.0, 0.0);

	FHotPointEtatCorps Serveur;
	Serveur.Pas = 4;
	Serveur.Place = FVector(400.0, 0.4, 50.0);
	Serveur.Vitesse = FVector(6000.0, 0.0, 0.0);
	FHotPointEtatCorps Copie = Actuel;
	FHotPointRecalage Re = R.Recaler(Serveur, Copie);
	TestTrue(TEXT("écart sous les seuils (0,4 cm) : trouvé, rien corrigé"), Re.bTrouve && !Re.bApplique && Copie.Place == Actuel.Place);

	Serveur.Place = FVector(400.0, 30.0, 50.0);
	Serveur.Vitesse = FVector(6000.0, 100.0, 0.0);
	Re = R.Recaler(Serveur, Actuel);
	TestTrue(TEXT("30 cm de côté au pas 4 : corrigé"), Re.bTrouve && Re.bApplique && FMath::IsNearlyEqual(Re.PlaceCm, 30.0, 1e-6));
	TestTrue(TEXT("la voiture d'aujourd'hui décalée de 30 cm, sa vitesse de 100 cm/s"), Actuel.Place.Equals(FVector(1000.0, 30.0, 50.0), 1e-6) && Actuel.Vitesse.Equals(FVector(6000.0, 100.0, 0.0), 1e-6));
	// le même état reçu deux fois (l'historique d'après a été décalé) : plus d'écart
	FHotPointEtatCorps Encore = Actuel;
	Re = R.Recaler(Serveur, Encore);
	TestTrue(TEXT("le même état reçu une 2e fois : plus d'écart (l'historique a été corrigé), rien de plus"), Re.bTrouve && !Re.bApplique && Encore.Place == Actuel.Place);

	Serveur.Pas = 42;
	Re = R.Recaler(Serveur, Actuel);
	TestTrue(TEXT("un pas absent de l'historique : rien"), !Re.bTrouve && !Re.bApplique);

	// une rotation et son opposé : le même angle (le plus court)
	FHotPointPredictionVoiture Q;
	FHotPointEtatCorps E0;
	E0.Pas = 1;
	E0.Rotation = FQuat(FVector::UpVector, FMath::DegreesToRadians(10.0));
	Q.Noter(E0);
	FHotPointEtatCorps S0 = E0;
	const FQuat Tourne = FQuat(FVector::UpVector, FMath::DegreesToRadians(13.0));
	S0.Rotation = FQuat(-Tourne.X, -Tourne.Y, -Tourne.Z, -Tourne.W);
	FHotPointEtatCorps A0 = E0;
	Re = Q.Recaler(S0, A0);
	AddInfo(FString::Printf(TEXT("rotation opposée : écart %.3f°"), Re.AngleDeg));
	TestTrue(TEXT("rotation donnée par son opposé : écart de 3°, pas 357°"), FMath::IsNearlyEqual(Re.AngleDeg, 3.0, 1e-3));
	TestTrue(TEXT("et la voiture tournée de 3° (à 13°)"), A0.Rotation.AngularDistance(Tourne) < FMath::DegreesToRadians(0.01));

	// 03/12 : ce que les ressorts tiennent (hauteur, roulis, tangage) n'est repris qu'au-delà de 15 cm ou 3° (sinon le rebond se relançait)
	{
		FHotPointPredictionVoiture H;
		FHotPointEtatCorps Pas1;
		Pas1.Pas = 1;
		Pas1.Place = FVector(0.0, 0.0, 53.0);
		H.Noter(Pas1);
		FHotPointEtatCorps Ici = Pas1;
		Ici.Place = FVector(100.0, 0.0, 70.0);
		FHotPointEtatCorps Srv = Pas1;
		Srv.Place = FVector(0.0, 10.0, 45.0);
		Srv.Vitesse = FVector(0.0, 0.0, -50.0);
		Srv.Rotation = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(2.0)) * FQuat(FVector::UpVector, FMath::DegreesToRadians(5.0));
		Re = H.Recaler(Srv, Ici);
		TestTrue(TEXT("8 cm de hauteur, 2° de roulis, 10 cm de côté, 5° de cap : appliqué sans l'assiette"), Re.bApplique && !Re.bAssiette);
		TestTrue(TEXT("la place à plat reprise, la hauteur laissée aux ressorts"), Ici.Place.Equals(FVector(100.0, 10.0, 70.0), 1e-6) && FMath::IsNearlyZero(Ici.Vitesse.Z));
		const FRotator Rot = Ici.Rotation.Rotator();
		TestTrue(TEXT("le cap repris (5°), le roulis laissé (0°)"), FMath::IsNearlyEqual(Rot.Yaw, 5.0, 0.01) && FMath::IsNearlyZero(Rot.Roll, 0.01) && FMath::IsNearlyZero(Rot.Pitch, 0.01));

		FHotPointPredictionVoiture G;
		G.Noter(Pas1);
		FHotPointEtatCorps Ici2 = Pas1;
		FHotPointEtatCorps Srv2 = Pas1;
		Srv2.Rotation = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(20.0));
		Srv2.Place = FVector(0.0, 0.0, 90.0);
		Re = G.Recaler(Srv2, Ici2);
		TestTrue(TEXT("grand écart (37 cm, 20° de roulis : choc) : hauteur et assiette reprises"), Re.bApplique && Re.bAssiette
			&& FMath::IsNearlyEqual(Ici2.Place.Z, 90.0, 1e-6) && Ici2.Rotation.AngularDistance(Srv2.Rotation) < FMath::DegreesToRadians(0.01));
		AddInfo(FString::Printf(TEXT("grand écart : appliqué %d, assiette %d, hauteur %.1f, écart de rotation %.3f°"), Re.bApplique, Re.bAssiette, Ici2.Place.Z, FMath::RadiansToDegrees(Ici2.Rotation.AngularDistance(Srv2.Rotation))));
	}
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
