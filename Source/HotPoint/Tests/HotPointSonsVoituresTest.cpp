// Essais automatiques des sons des voitures (S1 sons-voitures, fiche TASKS/TS-sons-voitures.md) :
//
//   HotPoint.SonsVoitures.Tables      : les trois CSV se lisent (aucune clé inconnue), chaque famille de chocs a ses sons dans la banque commune
//   HotPoint.SonsVoitures.Banques     : chaque voiture du CSV a sa banque (moteur et échappement par régime, au moins 4 boucles chacun), la
//                                  banque commune a tous les genres que le jeu joue ; 20 voix distinctes ; mémoire de chacune
//   HotPoint.SonsVoitures.Moteur      : les 20 voitures, hors du jeu : ralenti audible, plus fort pied au plancher en haut, jamais saturé,
//                                  sans clic, la note monte avec le régime, voix bornées, coût ; fichiers à écouter (Saved/Claude/SonsVoitures/ecoute)
//   HotPoint.SonsVoitures.Evenements  : soupape, chocs (3 forces), rapports, portes, nitro, calage (silence après), démarrage
//   HotPoint.SonsVoitures.Signaux     : deux-tons à 435 / 580 Hz et 55 cycles/min, hurlement, yelp, klaxons A, B, C (silence au lâcher)
//   HotPoint.SonsVoitures.Doppler     : l'effet de passage suit la physique (343 m/s)
//   HotPoint.SonsVoitures.Charge      : 14 voitures de joueurs + 20 de circulation mélangées à la fois : coût sur un cœur
//   HotPoint.SonsVoitures.Reseau      : hôte + invité (50 ms, 1 % de pertes) : un bandit qui demande la sirène est refusé (client tricheur) ;
//                                  policier : sirène et klaxon décidés par le serveur, vus par l'hôte et l'invité ; il descend : sirène
//                                  éteinte par le serveur ; le son de l'invité joue sa banque
//   HotPoint.SonsVoitures.Dedie       : serveur dédié + invité : rien ne joue sur le serveur ; une voiture de police posée sirène allumée
//                                  (pilote automatique) arrive chez l'invité avec sa sirène (arrivée en cours de partie)

#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Core/HotPointEtatJoueur.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Serialization/Csv/CsvParser.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointSonVoitureBanque.h"
#include "Vehicles/Voiture/HotPointSonVoitureMixeur.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "HotPoint.h"

namespace HotPointSonsVoituresEssais
{
	constexpr int32 Taux = 48000;

	static FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/SonsVoitures");
	}

	static void Ecrire(FAutomationTestBase* Test, const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("SonsVoitures %s"), *Texte);
		Test->AddInfo(Texte);
	}

	/** Un fichier WAV mono 16 bits (pour écouter) */
	static bool EcrireWav(const FString& Chemin, TConstArrayView<float> S, int32 TauxHz)
	{
		TArray<uint8> O;
		auto U32 = [&O](uint32 V) { for (int32 I = 0; I < 4; ++I) { O.Add((V >> (8 * I)) & 0xFF); } };
		auto U16 = [&O](uint16 V) { O.Add(V & 0xFF); O.Add(V >> 8); };
		const uint32 Octets = S.Num() * 2;
		O.Append(reinterpret_cast<const uint8*>("RIFF"), 4); U32(36 + Octets); O.Append(reinterpret_cast<const uint8*>("WAVE"), 4);
		O.Append(reinterpret_cast<const uint8*>("fmt "), 4); U32(16); U16(1); U16(1); U32(TauxHz); U32(TauxHz * 2); U16(2); U16(16);
		O.Append(reinterpret_cast<const uint8*>("data"), 4); U32(Octets);
		for (const float X : S)
		{
			U16(static_cast<uint16>(static_cast<int16>(FMath::Clamp(X, -1.f, 1.f) * 32767.f)));
		}
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*FPaths::GetPath(Chemin));
		return FFileHelper::SaveArrayToFile(O, *Chemin);
	}

	static float Efficace(TConstArrayView<float> S, float DebutS, float FinS)
	{
		const int32 A = FMath::Clamp(FMath::RoundToInt(DebutS * Taux), 0, S.Num());
		const int32 B = FMath::Clamp(FMath::RoundToInt(FinS * Taux), A, S.Num());
		double E = 0.0;
		for (int32 I = A; I < B; ++I)
		{
			E += S[I] * S[I];
		}
		return static_cast<float>(FMath::Sqrt(E / FMath::Max(B - A, 1)));
	}

	/** Passages par zéro par seconde (après 4 filtres passe-bas à 1,5 kHz) : suit la note dominante */
	static float PassagesParZero(TConstArrayView<float> S, float DebutS, float FinS)
	{
		const int32 A = FMath::Clamp(FMath::RoundToInt(DebutS * Taux), 1, S.Num());
		const int32 B = FMath::Clamp(FMath::RoundToInt(FinS * Taux), A, S.Num());
		const float K = 1.f - FMath::Exp(-2.f * PI * 1500.f / Taux);
		float Y1 = 0.f, Y2 = 0.f, Y3 = 0.f, Y = 0.f, Avant = 0.f;
		int32 N = 0;
		for (int32 I = A; I < B; ++I)
		{
			Y1 += (S[I] - Y1) * K;
			Y2 += (Y1 - Y2) * K;
			Y3 += (Y2 - Y3) * K;
			Y += (Y3 - Y) * K;
			N += (Y >= 0.f) != (Avant >= 0.f) ? 1 : 0;
			Avant = Y;
		}
		return N / FMath::Max((B - A) / static_cast<float>(Taux), 1e-3f);
	}

	/** L'amplitude de la fréquence F [Hz] (algorithme de Goertzel) entre DebutS et FinS */
	static double Amplitude(TConstArrayView<float> S, double F, float DebutS, float FinS)
	{
		const int32 A = FMath::Clamp(FMath::RoundToInt(DebutS * Taux), 0, S.Num());
		const int32 B = FMath::Clamp(FMath::RoundToInt(FinS * Taux), A, S.Num());
		const double C = 2.0 * FMath::Cos(2.0 * PI * F / Taux);
		double P = 0.0, Q = 0.0;
		for (int32 I = A; I < B; ++I)
		{
			const double Suivant = S[I] + C * P - Q;
			Q = P;
			P = Suivant;
		}
		return 2.0 * FMath::Sqrt(FMath::Max(P * P + Q * Q - C * P * Q, 0.0)) / FMath::Max(B - A, 1);
	}

	/** Le grand saut d'un échantillon au suivant, hors d'une fenêtre (chocs, pets) */
	static float PlusGrandSaut(TConstArrayView<float> S, float ExclureDebutS, float ExclureFinS)
	{
		float Max = 0.f;
		for (int32 I = 1; I < S.Num(); ++I)
		{
			const float T = static_cast<float>(I) / Taux;
			if (T >= ExclureDebutS && T <= ExclureFinS)
			{
				continue;
			}
			Max = FMath::Max(Max, FMath::Abs(S[I] - S[I - 1]));
		}
		return Max;
	}

	/** Les 20 voitures jouables (Data/SonsVoitures.csv, lignes avec une banque) */
	static TArray<FHotPointLigneSonVoiture> Jouables()
	{
		TArray<FHotPointLigneSonVoiture> T;
		for (const FHotPointLigneSonVoiture& L : FHotPointTablesSonVoiture::Lignes())
		{
			if (!L.Banque.IsEmpty())
			{
				T.Add(L);
			}
		}
		return T;
	}

	/** Le déroulé du moteur : ralenti, pied au plancher jusqu'au limiteur, lever de pied (pets), croisière, glisse, choc */
	struct FDeroule
	{
		float Ralenti = 900.f;
		float Limite = 7000.f;
		bool bSoupape = false;

		void operator()(float T, FHotPointEtatSonVoiture& E, TArray<FHotPointEvenementSon>& Ev) const
		{
			E.Ralenti = Ralenti;
			E.Limite = Limite;
			E.bMoteur = true;
			E.Detail = 1.f;
			E.Arriere = 0.6f;
			E.Doppler = 1.f;
			E.bPets = false;
			E.bLimiteur = false;
			E.GlisseLat = 0.f;
			if (T < 1.5f)
			{
				E.Regime = Ralenti;
				E.Charge = 0.f;
				E.VitesseKmh = 0.f;
			}
			else if (T < 4.5f)
			{
				const float U = (T - 1.5f) / 3.f;
				E.Regime = FMath::Lerp(2000.f, Limite * 0.99f, U);
				E.Charge = 1.f;
				// la montée en régime : ni roulement ni turbo, pour que la mesure de la note ne suive que le moteur
				E.VitesseKmh = 0.f;
				E.Boost = 0.f;
			}
			else if (T < 5.f)
			{
				E.Regime = Limite * 0.99f;
				E.Charge = 1.f;
				E.bLimiteur = true;
				E.VitesseKmh = 85.f;
			}
			else if (T < 6.5f)
			{
				const float U = (T - 5.f) / 1.5f;
				E.Regime = FMath::Lerp(Limite * 0.99f, Limite * 0.4f, U);
				E.Charge = 0.f;
				E.Boost = FMath::Max(0.f, 1.f - U * 4.f);
				E.bPets = U < 0.9f;
				E.VitesseKmh = 85.f - 10.f * U;
			}
			else
			{
				E.Regime = Limite * 0.45f;
				E.Charge = 0.3f;
				E.VitesseKmh = 80.f;
				E.GlisseLat = T > 7.5f && T < 8.5f ? 0.6f : 0.f;
			}
			if (T >= 0.f && T < 512.f / Taux)
			{
				FHotPointEvenementSon D;
				D.bDemarrage = true;
				Ev.Add(D);
			}
			if (bSoupape && FMath::Abs(T - 5.f) < 0.5f * 512.f / Taux)
			{
				FHotPointEvenementSon S;
				S.Banque = 0;
				S.Genre = TEXT("SOUPAPE");
				S.GainDb = -8.f;
				Ev.Add(S);
			}
			if (FMath::Abs(T - 8.6f) < 0.5f * 512.f / Taux)
			{
				FHotPointEvenementSon C;
				C.Genre = TEXT("CHOC_CAR");
				C.Force = 3;
				Ev.Add(C);
			}
		}
	};

	/** Ralenti et limiteur de la voiture du plugin (DVK_CarPresets.csv) : colonnes RpmLimit, et le ralenti du pack (900 par défaut) */
	static void RegimesVoiture(const FString& Nom, float& Ralenti, float& Limite)
	{
		Ralenti = 900.f;
		Limite = 7000.f;
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectPluginsDir() / TEXT("DriftVehicleKit/DVK_CarPresets.csv"))))
		{
			return;
		}
		const FCsvParser Lecteur(Texte);
		const FCsvParser::FRows& Rangs = Lecteur.GetRows();
		if (Rangs.Num() < 2)
		{
			return;
		}
		int32 CLimite = INDEX_NONE;
		for (int32 C = 0; C < Rangs[0].Num(); ++C)
		{
			CLimite = FString(Rangs[0][C]) == TEXT("RpmLimit") ? C : CLimite;
		}
		for (const TArray<const TCHAR*>& Rang : Rangs)
		{
			if (Rang.Num() > 0 && Nom == Rang[0] && Rang.IsValidIndex(CLimite))
			{
				Limite = FMath::Max(FCString::Atof(Rang[CLimite]), 3000.f);
				break;
			}
		}
	}
}

// ============================================================================================================
// Tables et banques
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresTablesTest, "HotPoint.SonsVoitures.Tables", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresTablesTest::RunTest(const FString& Parameters)
{
	FString Texte;
	TestTrue(TEXT("Data/SonsVoitures_Reglages.csv se lit"), FFileHelper::LoadFileToString(Texte, *FHotPointTablesSonVoiture::CheminReglages()));
	FHotPointReglagesSonVoiture R;
	const TArray<FString> Inconnues = FHotPointTablesSonVoiture::LireReglages(Texte, R);
	TestEqual(TEXT("Aucune clé inconnue dans SonsVoitures_Reglages.csv"), Inconnues.Num(), 0);
	TestEqual(TEXT("Deux-tons : premier ton 435 Hz (Bruitparif)"), R.SireneTon1Hz, 435.f);
	TestEqual(TEXT("Deux-tons : second ton 580 Hz"), R.SireneTon2Hz, 580.f);
	TestTrue(TEXT("La sirène porte plus loin que le moteur"), R.SirenePorteeM > R.PorteeM);
	const TArray<FHotPointLigneSonVoiture>& L = FHotPointTablesSonVoiture::Lignes();
	int32 AvecBanque = 0, Police = 0;
	for (const FHotPointLigneSonVoiture& Ligne : L)
	{
		AvecBanque += Ligne.Banque.IsEmpty() ? 0 : 1;
		Police += Ligne.Camp == TEXT("police") ? 1 : 0;
	}
	TestEqual(TEXT("20 voitures jouables avec leur voix"), AvecBanque, 20);
	TestEqual(TEXT("10 de police"), Police, 10);
	TestNotNull(TEXT("Une voiture sans ligne prend la voix de DEFAUT (Thunderbolt_T40)"), FHotPointTablesSonVoiture::Ligne(TEXT("voiture_inconnue")));
	const FHotPointBanqueSonPtr C = FHotPointBanquesSon::LireTout(TEXT("Commun"));
	if (TestTrue(TEXT("La banque commune se lit"), C.IsValid()))
	{
		for (const FHotPointFamilleChoc& F : FHotPointTablesSonVoiture::Chocs())
		{
			TestTrue(FString::Printf(TEXT("Choc %s : ses sons (%s) sont dans la banque commune"), *F.Nom.ToString(), *F.Genre.ToString()), C->A(F.Genre));
		}
	}
	TestNotNull(TEXT("Famille VOITURE"), FHotPointTablesSonVoiture::Chocs().FindByPredicate([](const FHotPointFamilleChoc& F) { return F.Nom == FName(TEXT("VOITURE")); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresBanquesTest, "HotPoint.SonsVoitures.Banques", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresBanquesTest::RunTest(const FString& Parameters)
{
	using namespace HotPointSonsVoituresEssais;
	TSet<FString> Voix;
	int64 Total = 0;
	for (const FHotPointLigneSonVoiture& L : Jouables())
	{
		FString Erreur;
		const FHotPointBanqueSonPtr B = FHotPointBanquesSon::LireTout(L.Banque, &Erreur);
		if (!TestTrue(FString::Printf(TEXT("Banque de %s : %s"), *L.Nom.ToString(), *Erreur), B.IsValid()))
		{
			continue;
		}
		Total += B->Octets;
		int32 Moteur = 0, Echap = 0;
		FString Signature;
		for (const FHotPointSegmentSon& S : B->Segments)
		{
			Moteur += S.Genre == FName(TEXT("MOTEUR")) && S.Regime > 0.f ? 1 : 0;
			Echap += S.Genre == FName(TEXT("ECHAPPEMENT")) && S.Regime > 0.f ? 1 : 0;
			if (S.Genre == FName(TEXT("MOTEUR")) || S.Genre == FName(TEXT("ECHAPPEMENT")))
			{
				Signature += S.Nom + TEXT("|");
			}
		}
		TestTrue(FString::Printf(TEXT("%s : au moins 4 boucles de moteur par régime (%d)"), *L.Nom.ToString(), Moteur), Moteur >= 4);
		TestTrue(FString::Printf(TEXT("%s : au moins 4 boucles d'échappement par régime (%d)"), *L.Nom.ToString(), Echap), Echap >= 4);
		bool bDeja = false;
		Voix.Add(Signature, &bDeja);
		TestFalse(FString::Printf(TEXT("%s : sa voix (moteur + échappement) n'est celle d'aucune autre voiture"), *L.Nom.ToString()), bDeja);
		Ecrire(this, FString::Printf(TEXT("%s (%s) : %d sons, %.1f Mo"), *L.Nom.ToString(), *L.Camp, B->Segments.Num(), B->Octets / 1e6));
	}
	TestEqual(TEXT("20 voix différentes"), Voix.Num(), 20);
	const FHotPointBanqueSonPtr C = FHotPointBanquesSon::LireTout(TEXT("Commun"));
	if (TestTrue(TEXT("Banque commune"), C.IsValid()))
	{
		for (const TCHAR* G : { TEXT("RAPPORT_MONTE_EXT"), TEXT("RAPPORT_DESCEND_EXT"), TEXT("RAPPORT_MONTE_INT"), TEXT("RAPPORT_DESCEND_INT"),
			TEXT("ADMISSION"), TEXT("PORTE_OUVRE"), TEXT("PORTE_FERME"), TEXT("MECANIQUE"), TEXT("PET_COMMUN"), TEXT("FLAMME"), TEXT("FLAMME_FIN"),
			TEXT("NITRO_DEBUT"), TEXT("NITRO_BOUCLE"), TEXT("NITRO_FIN"), TEXT("ROULEMENT_SEC"), TEXT("ROULEMENT_MOUILLE"), TEXT("ROULEMENT_MOUILLE_FORT"),
			TEXT("ROULEMENT_TERRE"), TEXT("TERRE_MOUILLEE"), TEXT("ROULEMENT_HERBE"), TEXT("ROULEMENT_HERBE_VITE"), TEXT("ROULEMENT_GRAVIER"),
			TEXT("ROULEMENT_GRAVIER_VITE"), TEXT("GLISSE_DERIVE"), TEXT("GLISSE_LAT"), TEXT("GLISSE_LONG"), TEXT("GLISSE_MOUILLE"), TEXT("GLISSE_HERBE_LAT"),
			TEXT("GLISSE_HERBE_LONG"), TEXT("FREIN"), TEXT("VENT"), TEXT("PLUIE_FAIBLE"), TEXT("PLUIE_FORTE"), TEXT("KLAXON_DEBUT_A"), TEXT("KLAXON_BOUCLE_A"),
			TEXT("KLAXON_DEBUT_B"), TEXT("KLAXON_BOUCLE_B"), TEXT("KLAXON_DEBUT_C"), TEXT("KLAXON_BOUCLE_C"), TEXT("SIRENE_DEBUT"), TEXT("SIRENE_BOUCLE"),
			TEXT("CHOC_CAR"), TEXT("CHOC_WALL"), TEXT("CHOC_HARD_ROAD") })
		{
			TestTrue(FString::Printf(TEXT("Banque commune : %s"), G), C->A(G));
		}
		Total += C->Octets;
		Ecrire(this, FString::Printf(TEXT("banque commune : %d sons, %.1f Mo ; tout (20 voitures + commune) : %.1f Mo"), C->Segments.Num(), C->Octets / 1e6, Total / 1e6));
	}
	return true;
}

// ============================================================================================================
// Le moteur des 20 voitures, hors du jeu
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresMoteurTest, "HotPoint.SonsVoitures.Moteur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresMoteurTest::RunTest(const FString& Parameters)
{
	using namespace HotPointSonsVoituresEssais;
	constexpr float Duree = 9.5f;
	double TempsTotal = 0.0;
	int32 N = 0;
	for (const FHotPointLigneSonVoiture& L : Jouables())
	{
		FDeroule D;
		RegimesVoiture(L.Nom.ToString(), D.Ralenti, D.Limite);
		const FHotPointBanqueSonPtr B = FHotPointBanquesSon::LireTout(L.Banque);
		D.bSoupape = B.IsValid() && B->A(TEXT("SOUPAPE"));
		int32 VoixMax = 0;
		TArray<float> Ecarts;
		const double Debut = FPlatformTime::Seconds();
		const TArray<float> S = UHotPointSonVoiture::RendreHorsJeu(L.Nom.ToString(), Taux, Duree, D, &VoixMax, &Ecarts);
		// la transposition la plus forte : dans la bande de conduite (de 2 000 tr/min au limiteur, 1,6 à 4,5 s) et sur tout le déroulé
		float Ecart = 0.f, EcartConduite = 0.f;
		for (int32 P = 0; P < Ecarts.Num(); ++P)
		{
			const float T = P * 512.f / Taux;
			Ecart = FMath::Max(Ecart, Ecarts[P]);
			EcartConduite = T >= 1.6f && T <= 4.5f ? FMath::Max(EcartConduite, Ecarts[P]) : EcartConduite;
		}
		const double Temps = FPlatformTime::Seconds() - Debut;
		if (!TestEqual(FString::Printf(TEXT("%s : son calculé"), *L.Nom.ToString()), S.Num(), FMath::RoundToInt(Duree * Taux)))
		{
			continue;
		}
		TempsTotal += Temps;
		++N;
		const float Ralenti = Efficace(S, 0.6f, 1.4f);
		const float Haut = Efficace(S, 3.8f, 4.4f);
		float Crete = 0.f;
		for (const float X : S)
		{
			Crete = FMath::Max(Crete, FMath::Abs(X));
		}
		const float Saut = PlusGrandSaut(TConstArrayView<float>(S).Left(FMath::RoundToInt(4.9f * Taux)), 99.f, 99.f);
		const float ZBas = PassagesParZero(S, 1.8f, 2.3f);
		const float ZHaut = PassagesParZero(S, 3.9f, 4.4f);
		const FString Nom = L.Nom.ToString();
		TestTrue(FString::Printf(TEXT("%s : le ralenti s'entend (%.4f)"), *Nom, Ralenti), Ralenti > 0.004f);
		TestTrue(FString::Printf(TEXT("%s : pied au plancher en haut, plus fort qu'au ralenti (%.3f contre %.3f)"), *Nom, Haut, Ralenti), Haut > 1.4f * Ralenti);
		TestTrue(FString::Printf(TEXT("%s : jamais saturé (crête %.2f)"), *Nom, Crete), Crete <= 0.96f);
		TestTrue(FString::Printf(TEXT("%s : aucun clic au ralenti et en montant les tours (plus grand saut %.3f)"), *Nom, Saut), Saut < 0.5f);
		// la note suit le régime : chaque boucle est jouée près de son régime d'enregistrement (transposition moyenne sous une
		// demi-octave du ralenti au limiteur, comme les jeux à boucles ; les passages par zéro sont notés pour information seulement :
		// ils dépendent trop du timbre de chaque moteur)
		TestTrue(FString::Printf(TEXT("%s : la note suit le régime en conduite, boucles transposées de %.2f octave au plus"), *Nom, EcartConduite), EcartConduite <= 0.5f);
		TestTrue(FString::Printf(TEXT("%s : du ralenti au limiteur, au plus une octave (%.2f)"), *Nom, Ecart), Ecart <= 1.f);
		TestTrue(FString::Printf(TEXT("%s : au plus 28 voix lues à la fois (%d)"), *Nom, VoixMax), VoixMax <= 28);
		Ecrire(this, FString::Printf(TEXT("%s (%s) : ralenti %.3f, haut %.3f, crête %.2f, saut %.3f, transposition %.2f octave en conduite, %.2f au plus, passages par zéro %.0f → %.0f, %d voix au plus, %.1f ms par seconde de son"),
			*Nom, *L.Camp, Ralenti, Haut, Crete, Saut, EcartConduite, Ecart, ZBas, ZHaut, VoixMax, Temps * 1000.0 / Duree));
		// à écouter : un fichier par voiture
		const FHotPointLigneSonVoiture* Ligne = &L;
		EcrireWav(Dossier() / TEXT("ecoute") / FString::Printf(TEXT("%02d_%s_%s.wav"), N, *Ligne->Camp, *Nom), S, Taux);
	}
	TestEqual(TEXT("Les 20 voitures sonnent"), N, 20);
	const double ParSeconde = N > 0 ? TempsTotal / (N * Duree) : 0.0;
	Ecrire(this, FString::Printf(TEXT("coût moyen : %.2f ms de calcul par seconde de son et par voiture (%.2f %% d'un cœur)"), ParSeconde * 1000.0, ParSeconde * 100.0));
	TestTrue(TEXT("Une voiture coûte moins de 2 % d'un cœur"), ParSeconde < 0.02);
	return true;
}

// ============================================================================================================
// Les sons ponctuels
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresEvenementsTest, "HotPoint.SonsVoitures.Evenements", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresEvenementsTest::RunTest(const FString& Parameters)
{
	using namespace HotPointSonsVoituresEssais;
	// la n° 16 (turbo, soupape, pets) au ralenti ; un son toutes les 3,5 s (les plus longs durent 3 s) : soupape à 1 s, choc fort à 4,5 s,
	// montée de rapport à 8 s, portes à 11,5 s, nitro de 15 à 16 s, calage (moteur cassé) à 18,5 s : silence après. Chaque son est
	// comparé au moment juste avant lui
	auto Scenario = [](float T, FHotPointEtatSonVoiture& E, TArray<FHotPointEvenementSon>& Ev)
	{
		E.Ralenti = 900.f;
		E.Limite = 7000.f;
		E.Regime = 900.f;
		E.bMoteur = T < 18.5f;
		E.Detail = 1.f;
		E.bNitro = T >= 15.f && T < 16.f;
		auto A = [T](float Quand) { return T >= Quand && T < Quand + 512.f / Taux; };
		FHotPointEvenementSon X;
		if (A(1.f)) { X.Banque = 0; X.Genre = TEXT("SOUPAPE"); Ev.Add(X); }
		if (A(4.5f)) { X = FHotPointEvenementSon(); X.Genre = TEXT("CHOC_CAR"); X.Force = 3; Ev.Add(X); }
		if (A(8.f)) { X = FHotPointEvenementSon(); X.Genre = TEXT("RAPPORT_MONTE_EXT"); X.CoupureS = 0.09f; Ev.Add(X); }
		if (A(11.5f)) { X = FHotPointEvenementSon(); X.Genre = TEXT("PORTE_OUVRE"); Ev.Add(X); X.Genre = TEXT("PORTE_FERME"); X.RetardS = 0.5f; Ev.Add(X); }
		if (A(15.f)) { X = FHotPointEvenementSon(); X.Genre = TEXT("NITRO_DEBUT"); Ev.Add(X); }
		if (A(18.5f)) { X = FHotPointEvenementSon(); X.bCalage = true; Ev.Add(X); }
	};
	constexpr float Duree = 22.f;
	const TArray<float> S = UHotPointSonVoiture::RendreHorsJeu(TEXT("car_046"), Taux, Duree, Scenario);
	if (!TestEqual(TEXT("Son calculé (banque car_046)"), S.Num(), FMath::RoundToInt(Duree * Taux)))
	{
		return false;
	}
	EcrireWav(Dossier() / TEXT("ecoute") / TEXT("evenements_car_046.wav"), S, Taux);
	auto Avant = [&S](float T) { return Efficace(S, T - 0.45f, T - 0.05f); };
	auto Pendant = [&S](float T, float Longueur) { return Efficace(S, T, T + Longueur); };
	const float Fond = Avant(1.f);
	TestTrue(FString::Printf(TEXT("Soupape : on l'entend (%.3f contre %.3f)"), Pendant(1.f, 0.4f), Avant(1.f)), Pendant(1.f, 0.4f) > 1.3f * Avant(1.f));
	TestTrue(FString::Printf(TEXT("Choc fort : le plus fort (%.3f contre %.3f)"), Pendant(4.5f, 0.4f), Avant(4.5f)), Pendant(4.5f, 0.4f) > 2.f * Avant(4.5f));
	TestTrue(FString::Printf(TEXT("Rapport : on l'entend (%.3f contre %.3f)"), Pendant(8.f, 0.5f), Avant(8.f)), Pendant(8.f, 0.5f) > 1.05f * Avant(8.f));
	TestTrue(FString::Printf(TEXT("Portes : on les entend (%.3f contre %.3f)"), Pendant(11.5f, 0.8f), Avant(11.5f)), Pendant(11.5f, 0.8f) > 1.1f * Avant(11.5f));
	TestTrue(FString::Printf(TEXT("Nitro : on l'entend (%.3f contre %.3f)"), Pendant(15.1f, 0.8f), Avant(15.f)), Pendant(15.1f, 0.8f) > 1.2f * Avant(15.f));
	const float Apres = Efficace(S, 21.5f, 22.f);
	TestTrue(FString::Printf(TEXT("Calage : silence après (%.4f contre %.4f avant)"), Apres, Avant(18.5f)), Apres < 0.1f * Avant(18.5f));
	Ecrire(this, FString::Printf(TEXT("ralenti %.3f ; soupape %.3f ; choc %.3f ; rapport %.3f ; portes %.3f ; nitro %.3f ; après le calage %.4f"), Fond,
		Pendant(1.f, 0.4f), Pendant(4.5f, 0.4f), Pendant(8.f, 0.5f), Pendant(11.5f, 0.8f), Pendant(15.1f, 0.8f), Apres));

	// les familles de chocs : une voiture touchée = VOITURE ; le sol = ROUTE ; un mot-clé = sa famille ; sinon un mur
	const FHotPointFamilleChoc* Sol = UHotPointSonVoiture::FamilleChoc(nullptr, nullptr, FVector::UpVector);
	const FHotPointFamilleChoc* Mur = UHotPointSonVoiture::FamilleChoc(nullptr, nullptr, FVector::ForwardVector);
	TestTrue(TEXT("Choc vers le haut : le sol"), Sol && Sol->Nom == FName(TEXT("ROUTE")));
	TestTrue(TEXT("Choc de côté sans nom : un mur"), Mur && Mur->Nom == FName(TEXT("MUR")));
	return true;
}

// ============================================================================================================
// Klaxon et sirène
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresSignauxTest, "HotPoint.SonsVoitures.Signaux", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresSignauxTest::RunTest(const FString& Parameters)
{
	using namespace HotPointSonsVoituresEssais;
	const FHotPointBanqueSonPtr C = FHotPointBanquesSon::LireTout(TEXT("Commun"));
	const FHotPointReglagesSonVoiture& R = FHotPointTablesSonVoiture::Reglages();
	if (!TestTrue(TEXT("Banque commune"), C.IsValid()))
	{
		return false;
	}
	// le deux-tons : 435 Hz dans la première moitié de chaque cycle (60/55 s), 580 Hz dans la seconde
	const TArray<float> D = UHotPointSonSignal::RendreHorsJeu(true, C, R, 0, Taux, 6.f, [](float, bool& K, EHotPointSirene& S) { K = false; S = EHotPointSirene::DeuxTons; });
	const float Periode = 60.f / R.SireneCyclesParMin;
	const double A1 = Amplitude(D, 435.0, 0.1f, Periode * 0.45f), A2 = Amplitude(D, 580.0, 0.1f, Periode * 0.45f);
	const double B1 = Amplitude(D, 435.0, Periode * 0.55f, Periode * 0.95f), B2 = Amplitude(D, 580.0, Periode * 0.55f, Periode * 0.95f);
	TestTrue(FString::Printf(TEXT("Deux-tons : 435 Hz d'abord (%.3f contre %.3f)"), A1, A2), A1 > 4.0 * A2);
	TestTrue(FString::Printf(TEXT("Deux-tons : puis 580 Hz (%.3f contre %.3f)"), B2, B1), B2 > 4.0 * B1);
	EcrireWav(Dossier() / TEXT("ecoute") / TEXT("sirene_deux_tons.wav"), D, Taux);
	// le hurlement du pack (8 s), puis arrêté : il ralentit et se tait
	const TArray<float> H = UHotPointSonSignal::RendreHorsJeu(true, C, R, 0, Taux, 12.f, [](float T, bool& K, EHotPointSirene& S) { K = false; S = T < 9.f ? EHotPointSirene::Hurlement : EHotPointSirene::Eteinte; });
	TestTrue(TEXT("Hurlement : on l'entend"), Efficace(H, 2.f, 8.f) > 0.02f);
	TestTrue(TEXT("Hurlement arrêté : silence 2 s après"), Efficace(H, 11.f, 12.f) < 0.002f);
	EcrireWav(Dossier() / TEXT("ecoute") / TEXT("sirene_hurlement.wav"), H, Taux);
	// le yelp : klaxon tenu sirène allumée
	const TArray<float> Y = UHotPointSonSignal::RendreHorsJeu(true, C, R, 0, Taux, 3.f, [](float T, bool& K, EHotPointSirene& S) { K = true; S = EHotPointSirene::DeuxTons; });
	TestTrue(TEXT("Yelp : on l'entend"), Efficace(Y, 0.5f, 2.5f) > 0.02f);
	double Max1100 = 0.0;
	for (float T0 = 0.5f; T0 < 2.5f; T0 += 0.01f)
	{
		Max1100 = FMath::Max(Max1100, Amplitude(Y, 1100.0, T0, T0 + 0.02f));
	}
	TestTrue(FString::Printf(TEXT("Yelp : il balaie (passe par 1 100 Hz : %.3f)"), Max1100), Max1100 > 0.03);
	EcrireWav(Dossier() / TEXT("ecoute") / TEXT("sirene_yelp.wav"), Y, Taux);
	// l'oreille saute (réapparition) : un rapport de passage négatif, énorme ou illisible ne plante pas, et le son reste
	for (const float Saut : { -40.f, 0.f, 500.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
	{
		for (const bool bSirene : { false, true })
		{
			const TArray<float> X = UHotPointSonSignal::RendreHorsJeu(bSirene, C, R, 0, Taux, 1.5f, [bSirene](float, bool& K, EHotPointSirene& S) { K = !bSirene; S = bSirene ? EHotPointSirene::Hurlement : EHotPointSirene::Eteinte; }, Saut);
			TestTrue(FString::Printf(TEXT("%s, rapport de passage %.0f : on l'entend"), bSirene ? TEXT("Sirène") : TEXT("Klaxon"), Saut), FMath::IsFinite(Efficace(X, 0.3f, 1.4f)) && Efficace(X, 0.3f, 1.4f) > 0.005f);
		}
	}
	// les klaxons A, B, C : tenus 1 s, lâchés : silence 0,2 s après
	for (int32 Type = 0; Type < 3; ++Type)
	{
		const TArray<float> K = UHotPointSonSignal::RendreHorsJeu(false, C, R, Type, Taux, 2.f, [](float T, bool& Kl, EHotPointSirene& S) { Kl = T < 1.f; S = EHotPointSirene::Eteinte; });
		const TCHAR Lettre = TEXT('A') + Type;
		TestTrue(FString::Printf(TEXT("Klaxon %c : on l'entend"), Lettre), Efficace(K, 0.2f, 0.9f) > 0.02f);
		TestTrue(FString::Printf(TEXT("Klaxon %c : silence 0,2 s après le lâcher"), Lettre), Efficace(K, 1.2f, 2.f) < 0.001f);
		EcrireWav(Dossier() / TEXT("ecoute") / FString::Printf(TEXT("klaxon_%c.wav"), Lettre), K, Taux);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresDopplerTest, "HotPoint.SonsVoitures.Doppler", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresDopplerTest::RunTest(const FString& Parameters)
{
	// une voiture à 100 km/h (2 778 cm/s) qui vient vers celui qui écoute (immobile) : 343 / (343 - 27,8) = 1,088 ; qui s'éloigne : 0,925
	const FVector Oreille = FVector::ZeroVector;
	const float Vient = UHotPointSonVoiture::RapportDoppler(Oreille, FVector::ZeroVector, FVector(5000.f, 0.f, 0.f), FVector(-2778.f, 0.f, 0.f), 1.f);
	const float Part = UHotPointSonVoiture::RapportDoppler(Oreille, FVector::ZeroVector, FVector(5000.f, 0.f, 0.f), FVector(2778.f, 0.f, 0.f), 1.f);
	const float Cote = UHotPointSonVoiture::RapportDoppler(Oreille, FVector::ZeroVector, FVector(5000.f, 0.f, 0.f), FVector(0.f, 2778.f, 0.f), 1.f);
	const float Ensemble = UHotPointSonVoiture::RapportDoppler(Oreille, FVector(2778.f, 0.f, 0.f), FVector(5000.f, 0.f, 0.f), FVector(2778.f, 0.f, 0.f), 1.f);
	TestTrue(FString::Printf(TEXT("Elle vient : plus aigu (%.3f, attendu 1,088)"), Vient), FMath::IsNearlyEqual(Vient, 1.088f, 0.003f));
	TestTrue(FString::Printf(TEXT("Elle part : plus grave (%.3f, attendu 0,925)"), Part), FMath::IsNearlyEqual(Part, 0.925f, 0.003f));
	TestTrue(TEXT("Elle passe de côté : rien"), FMath::IsNearlyEqual(Cote, 1.f, 0.001f));
	TestTrue(TEXT("Elle suit celui qui écoute à la même vitesse : rien"), FMath::IsNearlyEqual(Ensemble, 1.f, 0.001f));
	TestTrue(TEXT("Facteur 0 : rien"), FMath::IsNearlyEqual(UHotPointSonVoiture::RapportDoppler(Oreille, FVector::ZeroVector, FVector(5000.f, 0.f, 0.f), FVector(-2778.f, 0.f, 0.f), 0.f), 1.f, 1e-4f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresChargeTest, "HotPoint.SonsVoitures.Charge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresChargeTest::RunTest(const FString& Parameters)
{
	using namespace HotPointSonsVoituresEssais;
	// 14 voitures de joueurs (7 police, 7 bandits) près ou à mi-distance, et 20 voitures de circulation au loin : tout mélangé à la fois
	const FHotPointBanqueSonPtr C = FHotPointBanquesSon::LireTout(TEXT("Commun"));
	const TArray<FHotPointLigneSonVoiture> J = Jouables();
	if (!TestTrue(TEXT("Banques"), C.IsValid() && J.Num() == 20))
	{
		return false;
	}
	struct FVoiture { TUniquePtr<FHotPointMixeurSonVoiture> M; FHotPointEtatSonVoiture E; };
	TArray<FVoiture> Voitures;
	TArray<FString> Circulation;
	IFileManager::Get().FindFiles(Circulation, *(FHotPointBanquesSon::Dossier() / TEXT("CIRC_*.hpbank")), true, false);
	for (int32 I = 0; I < 34; ++I)
	{
		FHotPointLigneSonVoiture L;
		if (I < 14)
		{
			L = J[(I % 7) + (I < 7 ? 0 : 10)];
		}
		else if (Circulation.Num() > 0)
		{
			L.Nom = FName(*FPaths::GetBaseFilename(Circulation[I % Circulation.Num()]));
			L.Banque = L.Nom.ToString();
		}
		const FHotPointBanqueSonPtr B = FHotPointBanquesSon::LireTout(L.Banque);
		if (!B.IsValid())
		{
			continue;
		}
		FVoiture& V = Voitures.AddDefaulted_GetRef();
		V.M = MakeUnique<FHotPointMixeurSonVoiture>(static_cast<float>(Taux), B, C, FHotPointTablesSonVoiture::Reglages(), L);
		V.E.bMoteur = true;
		V.E.Regime = 2500.f + 300.f * (I % 10);
		V.E.Charge = (I % 3) / 2.f;
		V.E.VitesseKmh = 50.f + 5.f * (I % 7);
		V.E.Detail = I < 6 ? 1.f : (I < 14 ? 0.5f : 0.f);
		V.E.GlisseLat = I % 4 == 0 ? 0.5f : 0.f;
		V.E.Boost = 0.5f;
	}
	TestTrue(FString::Printf(TEXT("34 voitures mélangées (%d)"), Voitures.Num()), Voitures.Num() >= 30);
	TArray<float> Paquet;
	Paquet.SetNumZeroed(512);
	const float Duree = 3.f;
	const double Debut = FPlatformTime::Seconds();
	for (int32 P = 0; P < FMath::RoundToInt(Duree * Taux / 512); ++P)
	{
		for (FVoiture& V : Voitures)
		{
			V.E.Regime += (P % 40 < 20 ? 30.f : -30.f);
			V.M->DefinirEtat(V.E);
			V.M->Rendre(Paquet.GetData(), 512);
		}
	}
	const double Part = (FPlatformTime::Seconds() - Debut) / Duree;
	Ecrire(this, FString::Printf(TEXT("charge : %d voitures (14 joueurs dont 6 près, 20 de circulation au loin) = %.1f %% d'un cœur ; banques en mémoire %.0f Mo"),
		Voitures.Num(), Part * 100.0, FHotPointBanquesSon::OctetsEnMemoire() / 1e6));
	TestTrue(TEXT("Toutes les voitures d'une partie à 14 joueurs coûtent moins de 25 % d'un cœur (T02i)"), Part < 0.25);
	return true;
}

// ============================================================================================================
// Réseau : hôte + invité ; serveur dédié
// ============================================================================================================

namespace HotPointSonsVoituresReseau
{
	constexpr int32 RetardParSensMs = 50;
	constexpr int32 PertesPct = 1;
	static const TCHAR* const Carte = TEXT("/Game/Maps/L_Quartier_Proto");

	static AWorldSettings* Ouvrir(FAutomationTestBase* Test, TSubclassOf<AGameModeBase>& ModeAvant)
	{
		if (!Test->TestTrue(TEXT("Ouverture de la carte du quartier"), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			return nullptr;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Reglages)
		{
			return nullptr;
		}
		ModeAvant = Reglages->DefaultGameMode;
		Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		return Reglages;
	}

	static ULevelEditorPlaySettings* Reglages(bool bDedie)
	{
		ULevelEditorPlaySettings* R = NewObject<ULevelEditorPlaySettings>();
		R->SetPlayNetMode(bDedie ? PIE_Client : PIE_ListenServer);
		R->SetRunUnderOneProcess(true);
		R->SetPlayNumberOfClients(bDedie ? 1 : 2);
		R->bLaunchSeparateServer = bDedie;
		FLevelEditorPlayNetworkEmulationSettings& E = R->NetworkEmulationSettings;
		E.bIsNetworkEmulationEnabled = true;
		E.EmulationTarget = NetworkEmulationTarget::Client;
		E.CurrentProfile = TEXT("Custom");
		E.OutPackets.MinLatency = RetardParSensMs;
		E.OutPackets.MaxLatency = RetardParSensMs;
		E.OutPackets.PacketLossPercentage = PertesPct;
		E.InPackets.MinLatency = RetardParSensMs;
		E.InPackets.MaxLatency = RetardParSensMs;
		E.InPackets.PacketLossPercentage = PertesPct;
		R->AddToRoot();
		return R;
	}

	static AHotPointVoiture* Poser(UWorld* M, const FVector& Place, FName Type)
	{
		FHitResult Sol;
		const FVector Haut(Place.X, Place.Y, 2000.f);
		const float Z = M->LineTraceSingleByChannel(Sol, Haut, Haut - FVector(0.f, 0.f, 4000.f), ECC_Visibility) ? Sol.ImpactPoint.Z : 0.f;
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* V = M->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FRotator::ZeroRotator, FVector(Place.X, Place.Y, Z + 100.f)), P);
		if (V)
		{
			V->bGaree = false;
			V->TypeVoiture = Type;
		}
		return V;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointSonsVoituresRemettre, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointSonsVoituresRemettre::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	return true;
}

/** Hôte + invité : la sirène et le klaxon, décidés par le serveur */
class FHotPointSonsVoituresReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointSonsVoituresReseau(FAutomationTestBase* InTest) : Test(InTest) {}
	virtual ~FHotPointSonsVoituresReseau() override { UHotPointSonVoiture::OnSirene.Remove(Abonnement); }

	virtual bool Update() override
	{
		using namespace HotPointSonsVoituresReseau;
		const double Maintenant = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Maintenant - DebutReel > 180.0)
			{
				return Echouer(TEXT("la partie à deux n'est pas prête après 180 s"));
			}
			Preparer();
			return bEchec;
		}
		AHotPointVoiture* VH = VoitureH.Get();
		UWorld* MI = MondeI.Get();
		if (!VH || !MI)
		{
			return Echouer(TEXT("la voiture ou la partie de l'invité a disparu"));
		}
		if (!VoitureI.IsValid())
		{
			for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
			{
				if (It->IsLocallyControlled())
				{
					VoitureI = *It;
				}
			}
			if (!VoitureI.IsValid())
			{
				return Maintenant - DebutPhase > 15.0 ? Echouer(TEXT("l'invité ne conduit pas la voiture après 15 s")) : false;
			}
			DebutPhase = Maintenant;
			Etape = 0;
			Ecrire(TEXT("l'invité est au volant de la voiture de police"));
		}
		AHotPointVoiture* VI = VoitureI.Get();
		UHotPointSonVoiture* SH = VH->GetSon();
		UHotPointSonVoiture* SI = VI->GetSon();
		const double T = Maintenant - DebutPhase;
		switch (Etape)
		{
		case 0:
			// l'invité est un bandit : il demande la sirène (client tricheur : sa machine envoie la demande quand même)
			SI->DemanderSignaux(false, EHotPointSirene::DeuxTons);
			Etape = 1;
			DebutEtape = Maintenant;
			return false;
		case 1:
			if (Maintenant - DebutEtape < 2.0)
			{
				return false;
			}
			Test->TestTrue(FString::Printf(TEXT("Réseau : la sirène demandée par un bandit est refusée par le serveur (%d refus)"), SH->GetRefus()), SH->GetRefus() >= 1);
			Test->TestTrue(TEXT("Réseau : la sirène reste éteinte sur le serveur et chez l'invité"), SH->GetSirene() == EHotPointSirene::Eteinte && SI->GetSirene() == EHotPointSirene::Eteinte);
			// il devient policier (décision du serveur) et redemande
			if (AHotPointEtatJoueur* EJ = AHotPointEtatJoueur::De(VH))
			{
				EJ->ServeurDefinirEquipe(EHotPointEquipe::Police);
			}
			Etape = 2;
			DebutEtape = Maintenant;
			return false;
		case 2:
			if (Maintenant - DebutEtape < 1.0)
			{
				return false;
			}
			SI->DemanderSignaux(true, EHotPointSirene::DeuxTons);
			Etape = 3;
			DebutEtape = Maintenant;
			return false;
		case 3:
			if (Maintenant - DebutEtape < 2.0)
			{
				return false;
			}
			Test->TestTrue(TEXT("Réseau : policier au volant d'une voiture de police : la sirène s'allume sur le serveur"), SH->GetSirene() == EHotPointSirene::DeuxTons);
			Test->TestTrue(TEXT("Réseau : et chez l'invité (état répliqué)"), SI->GetSirene() == EHotPointSirene::DeuxTons);
			Test->TestTrue(TEXT("Réseau : le klaxon aussi"), SH->EstKlaxon() && SI->EstKlaxon());
			Test->TestTrue(FString::Printf(TEXT("Réseau : la circulation est prévenue (événement serveur, %d)"), Allumages), Allumages >= 1);
			// l'hôte entend la sirène de la voiture de l'invité (son propre son, qui porte loin)
			bSireneHote = SH->GetSignalSirene() && SH->GetSignalSirene()->IsPlaying();
			bBanqueHote = SH->UtiliseBanque();
			bBanqueInvite = SI->UtiliseBanque();
			Ecrire(FString::Printf(TEXT("sirène jouée chez l'hôte : %s ; son enregistré chez l'hôte : %s (%s), chez l'invité : %s ; échantillons hôte %lld, invité %lld"),
				bSireneHote ? TEXT("oui") : TEXT("non"), bBanqueHote ? TEXT("oui") : TEXT("non"), *SH->GetNomBanque(), bBanqueInvite ? TEXT("oui") : TEXT("non"),
				SH->GetEchantillons(), SI->GetEchantillons()));
			Test->TestTrue(TEXT("Réseau : le son de la voiture joue sa banque chez l'hôte et chez l'invité"), bBanqueHote && bBanqueInvite);
			if (SH->GetEchantillons() > 0)
			{
				// avec une carte son : le son de l'invité joue vraiment (l'état « actif » de l'hôte ne le coupe pas)
				Test->TestTrue(TEXT("Réseau : le son joue chez l'invité"), SI->IsPlaying());
			}
			// il descend (E) : le serveur éteint la sirène
			SI->DemanderSignaux(false, EHotPointSirene::DeuxTons);
			VI->EntreeDescendre();
			Etape = 4;
			DebutEtape = Maintenant;
			return false;
		case 4:
			if (Maintenant - DebutEtape < 3.0)
			{
				return false;
			}
			Test->TestTrue(TEXT("Réseau : le policier descend : la sirène s'éteint (serveur), chez l'invité aussi"), SH->GetSirene() == EHotPointSirene::Eteinte && SI->GetSirene() == EHotPointSirene::Eteinte);
			Test->TestTrue(FString::Printf(TEXT("Réseau : la circulation est prévenue de l'extinction (%d)"), Extinctions), Extinctions >= 1);
			Test->TestFalse(TEXT("Réseau : klaxon lâché"), SH->EstKlaxon());
			UHotPointSonVoiture::OnSirene.Remove(Abonnement);
			return true;
		default:
			return true;
		}
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(Message);
		bEchec = true;
		UHotPointSonVoiture::OnSirene.Remove(Abonnement);
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		HotPointSonsVoituresEssais::Ecrire(Test, FString::Printf(TEXT("réseau : %s"), *Texte));
	}

	bool Preparer()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			if (W->GetNetMode() == NM_ListenServer)
			{
				MondeH = W;
			}
			else if (W->GetNetMode() == NM_Client)
			{
				MondeI = W;
			}
		}
		UWorld* MH = MondeH.Get();
		if (!MH || !MondeI.IsValid())
		{
			return false;
		}
		AHotPointPersonnage* Invite = nullptr;
		for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && !PC->IsLocalController())
			{
				Invite = Cast<AHotPointPersonnage>(PC->GetPawn());
			}
		}
		APawn* Hote = MH->GetFirstPlayerController() ? MH->GetFirstPlayerController()->GetPawn() : nullptr;
		if (!Invite || !Hote || MH->GetTimeSeconds() < 3.0)
		{
			return false;
		}
		// l'invité est un bandit (le serveur le décide) ; la voiture de police à 10 m de l'hôte (il l'entend)
		if (AHotPointEtatJoueur* EJ = AHotPointEtatJoueur::De(Invite))
		{
			EJ->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		}
		AHotPointVoiture* V = HotPointSonsVoituresReseau::Poser(MH, Hote->GetActorLocation() + FVector(1000.f, 0.f, 0.f), TEXT("POLICE"));
		if (!V)
		{
			Echouer(TEXT("voiture non posée sur le serveur"));
			return false;
		}
		Invite->SetActorLocation(V->GetActorLocation() - FVector(0.f, 300.f, 0.f));
		if (!Invite->MonterDans(V))
		{
			Echouer(TEXT("l'invité ne monte pas dans la voiture (serveur)"));
			return false;
		}
		Abonnement = UHotPointSonVoiture::OnSirene.AddLambda([this](AHotPointVoiture*, bool bAllumee) { (bAllumee ? Allumages : Extinctions)++; });
		VoitureH = V;
		bPret = true;
		DebutPhase = FPlatformTime::Seconds();
		Ecrire(TEXT("voiture de police posée sur le serveur, l'invité (bandit) y monte"));
		return true;
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeH;
	TWeakObjectPtr<UWorld> MondeI;
	TWeakObjectPtr<AHotPointVoiture> VoitureH;
	TWeakObjectPtr<AHotPointVoiture> VoitureI;
	FDelegateHandle Abonnement;
	int32 Allumages = 0;
	int32 Extinctions = 0;
	int32 Etape = 0;
	bool bPret = false;
	bool bEchec = false;
	bool bSireneHote = false;
	bool bBanqueHote = false;
	bool bBanqueInvite = false;
	double DebutReel = FPlatformTime::Seconds();
	double DebutPhase = 0.0;
	double DebutEtape = 0.0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresReseauTest, "HotPoint.SonsVoitures.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresReseauTest::RunTest(const FString& Parameters)
{
	TSubclassOf<AGameModeBase> ModeAvant;
	AWorldSettings* Carte = HotPointSonsVoituresReseau::Ouvrir(this, ModeAvant);
	if (!Carte)
	{
		return false;
	}
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = HotPointSonsVoituresReseau::Reglages(false);
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointSonsVoituresReseau(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointSonsVoituresRemettre(Carte, ModeAvant));
	return true;
}

/** Serveur dédié + invité */
class FHotPointSonsVoituresDedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointSonsVoituresDedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		UWorld* MS = nullptr;
		UWorld* MI = nullptr;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType == EWorldType::PIE && W)
			{
				if (W->GetNetMode() == NM_DedicatedServer)
				{
					MS = W;
				}
				else if (W->GetNetMode() == NM_Client)
				{
					MI = W;
				}
			}
		}
		if (!MS || !MI || MS->GetTimeSeconds() < 3.0)
		{
			if (Maintenant - DebutReel > 180.0)
			{
				Test->AddError(TEXT("la partie (serveur dédié + invité) n'est pas prête après 180 s"));
				return true;
			}
			return false;
		}
		if (!VoitureS.IsValid())
		{
			// une voiture de police conduite par le pilote automatique (comme la police IA d'essai), sirène allumée par le serveur
			AHotPointVoiture* V = HotPointSonsVoituresReseau::Poser(MS, FVector(20000.f, 250.f, 0.f), TEXT("POLICE"));
			if (!V)
			{
				Test->AddError(TEXT("voiture non posée sur le serveur dédié"));
				return true;
			}
			FHotPointEntreesVoiture Touches;
			V->DefinirEntrees(Touches);
			VoitureS = V;
			Debut = Maintenant;
			return false;
		}
		AHotPointVoiture* VS = VoitureS.Get();
		if (!VS)
		{
			Test->AddError(TEXT("Dédié : la voiture a disparu"));
			return true;
		}
		if (!bAllumee && Maintenant - Debut > 0.5)
		{
			VS->GetSon()->DemanderSignaux(false, EHotPointSirene::Hurlement);
			bAllumee = true;
			Test->TestTrue(TEXT("Dédié : pilote automatique au volant d'une voiture de police : la sirène s'allume"), VS->GetSon()->GetSirene() == EHotPointSirene::Hurlement);
		}
		if (Maintenant - Debut < 4.0)
		{
			return false;
		}
		Test->TestFalse(TEXT("Dédié : rien ne joue sur le serveur dédié (son de la voiture)"), VS->GetSon()->IsPlaying());
		Test->TestNull(TEXT("Dédié : aucun son de sirène créé sur le serveur dédié"), VS->GetSon()->GetSignalSirene());
		// chez l'invité : la voiture est arrivée après le début de la partie, avec sa sirène (état initial répliqué)
		AHotPointVoiture* VI = nullptr;
		for (TActorIterator<AHotPointVoiture> It(MI); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), VS->GetActorLocation()) < 500.f)
			{
				VI = *It;
			}
		}
		if (Test->TestNotNull(TEXT("Dédié : l'invité reçoit la voiture de police"), VI))
		{
			Test->TestTrue(TEXT("Dédié : arrivée en cours de partie : l'invité reçoit la sirène déjà allumée"), VI->GetSon()->GetSirene() == EHotPointSirene::Hurlement);
		}
		HotPointSonsVoituresEssais::Ecrire(Test, FString::Printf(TEXT("dédié : sirène du serveur %d, chez l'invité %d"), static_cast<int32>(VS->GetSon()->GetSirene()),
			VI ? static_cast<int32>(VI->GetSon()->GetSirene()) : -1));
		return true;
	}

private:
	FAutomationTestBase* Test;
	TWeakObjectPtr<AHotPointVoiture> VoitureS;
	bool bAllumee = false;
	double Debut = 0.0;
	double DebutReel = FPlatformTime::Seconds();
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointSonsVoituresDedieTest, "HotPoint.SonsVoitures.Dedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointSonsVoituresDedieTest::RunTest(const FString& Parameters)
{
	TSubclassOf<AGameModeBase> ModeAvant;
	AWorldSettings* Carte = HotPointSonsVoituresReseau::Ouvrir(this, ModeAvant);
	if (!Carte)
	{
		return false;
	}
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = HotPointSonsVoituresReseau::Reglages(true);
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointSonsVoituresDedie(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointSonsVoituresRemettre(Carte, ModeAvant));
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
