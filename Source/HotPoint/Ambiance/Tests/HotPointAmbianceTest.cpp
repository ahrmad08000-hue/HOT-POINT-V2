// Essais des ambiances de la ville (S12, fiche TASKS/TS-ambiances.md, étape 9 du cycle complet). Les sons du créateur ne sont ni
// écoutés ni jugés (règle du 11/11, 16 h) : on essaie notre code (données, calculs, choix des couches, réseau, coût).
//   HotPoint.TSA.Donnees      : les CSV se lisent, chaque son nommé existe dans Ambiances_Sons.csv, chaque source a sa place sur la
//                               carte (côte, port, fleuve, barrage, autoroute, stades, grues, relais, yachts, église), chaque écho existe
//   HotPoint.TSA.Calcul       : heures (fenêtres et minuit), quartiers (fondu à puissance constante), bâtiments (dedans, toit),
//                               météo, écho d'après les sondes, cloche, tonnerre, gains des couches (jour, nuit, pluie, dedans)
//   HotPoint.TSA.Sons         : chaque son importé se charge ; les boucles bouclent (import par Tools/ambiances/importer_unreal.py)
//   HotPoint.TSA.Solo         : partie à un joueur (L_Quartier_Proto, auditeur placé sur les points de L_VilleNeuve) : centre le jour
//                               et la nuit, pluie, bar (dedans, sourd, écho de pièce), plage (mer), église (heures), tonnerre après
//                               l'éclair, silence après un coup de feu, ruelle, tunnel et dessous de pont faits de murs posés
//   HotPoint.TSA.Reseau       : hôte + invité (50 ms par sens, 1 % de pertes) : même heure et même météo des deux côtés (ciel du
//                               serveur) ; l'invité qui force son ciel (tricheur) ne change rien ; l'invité qui arrive entend
//                               tout de suite le bon temps ; aucune propriété répliquée
//   HotPoint.TSA.ServeurDedie : le serveur dédié ne démarre pas les ambiances ; l'invité les entend
//   HotPoint.TSA.Charge14     : 14 auditeurs calculés à chaque mise à jour : coût par auditeur, voix au plus

#include "CoreMinimal.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Ambiance/HotPointAmbiance.h"
#include "Ambiance/HotPointAmbianceDonnees.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "VilleNeuve/HotPointCiel.h"


namespace HotPointTSA
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	enum class EMode : uint8 { Solo, Reseau, Dedie };

	FString Lire(const TCHAR* Nom)
	{
		FString T;
		FFileHelper::LoadFileToString(T, *(FPaths::ProjectDir() / TEXT("Data") / Nom));
		return T;
	}

	/** Le point le plus profond (le plus loin du bord) d'un quartier de ce type, hors des bâtiments (cm, z = 1,7 m) */
	FVector PointProfond(const HotPointAmbiance::FCarte& C, FName Type)
	{
		FVector Meilleur = FVector::ZeroVector;
		float Profondeur = 0.f;
		for (const HotPointAmbiance::FQuartier& Q : C.Quartiers)
		{
			if (Q.Type != Type) continue;
			const FVector2D Taille = Q.Boite.GetSize();
			for (float X = Q.Boite.Min.X; X <= Q.Boite.Max.X; X += FMath::Max(1000.f, Taille.X / 60.f))
			{
				for (float Y = Q.Boite.Min.Y; Y <= Q.Boite.Max.Y; Y += FMath::Max(1000.f, Taille.Y / 60.f))
				{
					const float D = -HotPointAmbiance::DistanceSignee(Q.Poly, FVector2D(X, Y));
					bool bToit = false;
					if (D > Profondeur && !C.BatimentA(FVector(X, Y, 170.f), bToit))
					{
						Profondeur = D;
						Meilleur = FVector(X, Y, 170.f);
					}
				}
			}
		}
		return Meilleur;
	}

	const HotPointAmbiance::FBatiment* BatimentDUsage(const HotPointAmbiance::FCarte& C, FName Usage)
	{
		for (const HotPointAmbiance::FBatiment& B : C.Batiments) { if (B.Usage == Usage || B.Style == Usage) return &B; }
		return nullptr;
	}

	/** Une étape : une action, une attente (secondes réelles), une vérification */
	struct FEtape
	{
		FString Nom;
		float AttenteS = 0.f;
		TFunction<void()> Faire;
		TFunction<void(FAutomationTestBase*)> Verifier;
	};

	struct FBanc
	{
		TWeakObjectPtr<UWorld> Serveur;
		TArray<TWeakObjectPtr<UWorld>> Clients;
		UHotPointAmbiance* A(UWorld* W) const { return W ? W->GetSubsystem<UHotPointAmbiance>() : nullptr; }
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTSATempsReel);
bool FHotPointTSATempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) { MaxFps->Set(60); }
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTSATempsLibre);
bool FHotPointTSATempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) { MaxFps->Set(0); }
	return true;
}

/** Trouve les mondes de la partie, construit les étapes, puis les déroule */
class FHotPointTSACommande : public IAutomationLatentCommand
{
public:
	FHotPointTSACommande(FAutomationTestBase* InTest, int32 InClients, TFunction<void(HotPointTSA::FBanc&, TArray<HotPointTSA::FEtape>&)> InConstruire)
		: Test(InTest), NombreClients(InClients), Construire(MoveTemp(InConstruire)) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (!bPret)
		{
			if (Maintenant - Debut > 60.0)
			{
				Test->AddError(TEXT("La partie n'a pas démarré en 60 s"));
				return true;
			}
			if (!Trouver())
			{
				return false;
			}
			bPret = true;
			Construire(Banc, Etapes);
			FinAttente = 0.0;
			return false;
		}
		while (Index < Etapes.Num())
		{
			HotPointTSA::FEtape& E = Etapes[Index];
			if (FinAttente == 0.0)
			{
				if (E.Faire) { E.Faire(); }
				FinAttente = Maintenant + E.AttenteS;
			}
			if (Maintenant < FinAttente)
			{
				return false;
			}
			if (E.Verifier)
			{
				FAutomationTestExecutionInfo Info;
				Test->GetExecutionInfo(Info);
				const int32 Avant = Info.GetErrorTotal();
				E.Verifier(Test);
				Test->GetExecutionInfo(Info);
				UE_LOG(LogHotPointAmbiance, Display, TEXT("Essai TSA, étape « %s » : %s"), *E.Nom,
					Info.GetErrorTotal() == Avant ? TEXT("verte") : TEXT("ROUGE"));
			}
			FinAttente = 0.0;
			++Index;
		}
		return true;
	}

private:
	bool Trouver()
	{
		Banc.Clients.Reset();
		for (const FWorldContext& C : GEngine->GetWorldContexts())
		{
			UWorld* W = C.World();
			if (C.WorldType != EWorldType::PIE || !W || !W->HasBegunPlay()) continue;
			const ENetMode M = W->GetNetMode();
			if (M == NM_Client) { Banc.Clients.Add(W); }
			else { Banc.Serveur = W; }
		}
		if (!Banc.Serveur.IsValid() || Banc.Clients.Num() < NombreClients) return false;
		for (const TWeakObjectPtr<UWorld>& W : Banc.Clients)
		{
			if (!W.IsValid() || !W->GetFirstPlayerController()) return false;
		}
		return true;
	}

	FAutomationTestBase* Test;
	int32 NombreClients;
	TFunction<void(HotPointTSA::FBanc&, TArray<HotPointTSA::FEtape>&)> Construire;
	HotPointTSA::FBanc Banc;
	TArray<HotPointTSA::FEtape> Etapes;
	int32 Index = 0;
	bool bPret = false;
	double Debut = FPlatformTime::Seconds();
	double FinAttente = 0.0;
};

static bool HotPointTSALancer(FAutomationTestBase* Test, HotPointTSA::EMode Mode, TFunction<void(HotPointTSA::FBanc&, TArray<HotPointTSA::FEtape>&)> Construire,
	const TCHAR* CarteEssai = HotPointTSA::Carte)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), CarteEssai), FEditorFileUtils::LoadMap(CarteEssai, false, false)))
	{
		return false;
	}
	Test->AddExpectedErrorPlain(TEXT("LogModelContextProtocol: Call to unknown method"), EAutomationExpectedErrorFlags::Contains, -1);
	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetRunUnderOneProcess(true);
	Reglages->bLaunchSeparateServer = false;
	int32 Clients = 0;
	if (Mode == HotPointTSA::EMode::Solo)
	{
		Reglages->SetPlayNetMode(PIE_Standalone);
		Reglages->SetPlayNumberOfClients(1);
	}
	else
	{
		Reglages->SetPlayNetMode(Mode == HotPointTSA::EMode::Dedie ? PIE_Client : PIE_ListenServer);
		Reglages->SetPlayNumberOfClients(Mode == HotPointTSA::EMode::Dedie ? 1 : 2);
		Clients = 1;
		FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
		Emulation.bIsNetworkEmulationEnabled = true;
		Emulation.EmulationTarget = NetworkEmulationTarget::Client;
		Emulation.CurrentProfile = TEXT("Custom");
		Emulation.OutPackets.MinLatency = 50;
		Emulation.OutPackets.MaxLatency = 50;
		Emulation.OutPackets.PacketLossPercentage = 1;
		Emulation.InPackets.MinLatency = 50;
		Emulation.InPackets.MaxLatency = 50;
		Emulation.InPackets.PacketLossPercentage = 1;
	}
	Reglages->AddToRoot();
	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSATempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSACommande(Test, Clients, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSATempsLibre());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- données

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSADonnees, "HotPoint.TSA.Donnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSADonnees::RunTest(const FString& Parameters)
{
	FString Erreur;
	const TArray<HotPointAmbiance::FCouche> Couches = HotPointAmbiance::LireCouches(HotPointTSA::Lire(TEXT("Ambiances.csv")), Erreur);
	TestTrue(FString::Printf(TEXT("Ambiances.csv lu sans erreur (%s)"), *Erreur), Erreur.IsEmpty());
	TestTrue(TEXT("au moins 40 couches"), Couches.Num() >= 40);
	TMap<FName, FString> Dossiers;
	TMap<FName, float> Sonies;
	HotPointAmbiance::LireSons(HotPointTSA::Lire(TEXT("Ambiances_Sons.csv")), Dossiers, Sonies);
	TestTrue(TEXT("Ambiances_Sons.csv : plus de 60 sons mesurés"), Sonies.Num() > 60);
	TSet<FName> Noms;
	for (const HotPointAmbiance::FCouche& C : Couches)
	{
		TestFalse(FString::Printf(TEXT("%s : nom unique"), *C.Nom.ToString()), Noms.Contains(C.Nom));
		Noms.Add(C.Nom);
		TestTrue(FString::Printf(TEXT("%s : volume entre -40 et +6 dB"), *C.Nom.ToString()), C.VolumeDb >= -40.f && C.VolumeDb <= 6.f);
		for (const FString& S : C.Sons)
		{
			if (S.StartsWith(TEXT("/"))) { TestTrue(FString::Printf(TEXT("%s : %s dans /Game/Interact_Sound_Effects"), *C.Nom.ToString(), *S), S.StartsWith(TEXT("/Game/Interact_Sound_Effects/"))); continue; }
			bool bTrouve = false;
			if (S.EndsWith(TEXT("*"))) { for (const TPair<FName, FString>& KV : Dossiers) { bTrouve |= KV.Key.ToString().StartsWith(S.LeftChop(1)); } }
			else { bTrouve = Dossiers.Contains(FName(*S)); }
			TestTrue(FString::Printf(TEXT("%s : son %s préparé"), *C.Nom.ToString(), *S), bTrouve);
		}
	}
	const TArray<HotPointAmbiance::FEcho> Echos = HotPointAmbiance::LireEchos(HotPointTSA::Lire(TEXT("Ambiances_Echo.csv")));
	TSet<FName> NomsEchos;
	for (const HotPointAmbiance::FEcho& E : Echos)
	{
		NomsEchos.Add(E.Nom);
		TestTrue(FString::Printf(TEXT("écho %s : bornes de UReverbEffect"), *E.Nom.ToString()),
			E.Declin >= 0.1f && E.Declin <= 20.f && E.RetardReflexions <= 0.3f && E.RetardQueue <= 0.1f && E.Reflexions <= 3.16f && E.Queue <= 10.f);
	}
	for (const TCHAR* N : { TEXT("PLEIN_AIR"), TEXT("RUE"), TEXT("RUELLE"), TEXT("SOUS_PONT"), TEXT("TUNNEL") })
	{
		TestTrue(FString::Printf(TEXT("écho %s défini"), N), NomsEchos.Contains(FName(N)));
	}
	const TArray<HotPointAmbiance::FInterieur> Interieurs = HotPointAmbiance::LireInterieurs(HotPointTSA::Lire(TEXT("Ambiances_Interieurs.csv")));
	TSet<FName> Usages;
	for (const HotPointAmbiance::FInterieur& I : Interieurs)
	{
		Usages.Add(I.Usage);
		TestTrue(FString::Printf(TEXT("intérieur %s : écho %s défini"), *I.Usage.ToString(), *I.Echo.ToString()), NomsEchos.Contains(I.Echo));
	}
	TestTrue(TEXT("intérieur DEFAUT"), Usages.Contains(FName(TEXT("DEFAUT"))));
	HotPointAmbiance::FCarte Carte;
	FString ErreurCarte;
	TestTrue(TEXT("carte de L_VilleNeuve lue"), HotPointAmbiance::LireCarte(FPaths::ProjectDir() / TEXT("Data/VilleNeuve"), Carte, ErreurCarte));
	TestTrue(TEXT("mer et fleuve"), Carte.Mer.Num() > 3 && Carte.Fleuve.Num() > 2);
	// Le plan actuel n'a ni barrage ni autoroute : leurs couches se taisent (SourcePlusProche). S'ils reviennent dans
	// Routes.csv, la carte doit les lire ; s'ils n'y sont pas, elle ne doit pas en garder d'un ancien graphe.
	FString Routes;
	TestTrue(TEXT("Routes.csv lu"), FFileHelper::LoadFileToString(Routes, *(FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Routes.csv"))));
	TestEqual(TEXT("autoroute : la carte suit Routes.csv"), Carte.Autoroutes.Num() > 0, Routes.Contains(TEXT(",AUTOROUTE,")));
	TestEqual(TEXT("barrage : la carte suit Routes.csv"), Carte.Barrage.Num() > 1, Routes.Contains(TEXT("\nBARRAGE,")));
	TestTrue(TEXT("plus de 600 bâtiments"), Carte.Batiments.Num() > 600);
	for (const HotPointAmbiance::FCouche& C : Couches)
	{
		if (C.SourceType.IsNone()) continue;
		bool bTrouve = false;
		const FName Marine(*(TEXT("MARINE_") + C.SourceType.ToString()));
		for (const HotPointAmbiance::FRepere& R : Carte.Reperes) { bTrouve |= R.Type == C.SourceType || R.Type == Marine; }
		for (const HotPointAmbiance::FBatiment& B : Carte.Batiments) { bTrouve |= B.Usage == C.SourceType || B.Style == C.SourceType; }
		TestTrue(FString::Printf(TEXT("%s : %s:%s sur la carte"), *C.Nom.ToString(), *C.Source.ToString(), *C.SourceType.ToString()), bTrouve);
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- calculs

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSACalcul, "HotPoint.TSA.Calcul", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSACalcul::RunTest(const FString& Parameters)
{
	// heures
	TestEqual(TEXT("midi dans 7-21"), HotPointAmbiance::PoidsHeure(12.f, 7.f, 21.f, 1.f), 1.f);
	TestEqual(TEXT("bord 7 h : 0,5"), HotPointAmbiance::PoidsHeure(7.f, 7.f, 21.f, 1.f), 0.5f, 0.001f);
	TestEqual(TEXT("5 h hors de 7-21"), HotPointAmbiance::PoidsHeure(5.f, 7.f, 21.f, 1.f), 0.f);
	TestEqual(TEXT("2 h dans 21-6 (minuit)"), HotPointAmbiance::PoidsHeure(2.f, 21.f, 6.f, 1.f), 1.f);
	TestEqual(TEXT("12 h hors de 21-6"), HotPointAmbiance::PoidsHeure(12.f, 21.f, 6.f, 1.f), 0.f);
	TestEqual(TEXT("21 h 30 : rampe 21-6 (0,5 au bord, 1 à une heure)"), HotPointAmbiance::PoidsHeure(21.5f, 21.f, 6.f, 1.f), 0.75f, 0.001f);
	TestEqual(TEXT("0-24 : toujours"), HotPointAmbiance::PoidsHeure(3.f, 0.f, 24.f, 1.f), 1.f);
	TestEqual(TEXT("sans fondu : dedans"), HotPointAmbiance::PoidsHeure(10.01f, 7.f, 21.f, 0.f), 1.f);
	TestEqual(TEXT("cloche à 15 h : 3 coups"), HotPointAmbiance::CoupsCloche(15), 3);
	TestEqual(TEXT("cloche à minuit : 12 coups"), HotPointAmbiance::CoupsCloche(0), 12);
	TestEqual(TEXT("tonnerre à 686 m : 2 s"), HotPointAmbiance::RetardTonnerre(686.f), 2.f, 0.01f);

	// polygone
	const TArray<FVector2D> Carre = { FVector2D(0, 0), FVector2D(1000, 0), FVector2D(1000, 1000), FVector2D(0, 1000) };
	TestEqual(TEXT("centre du carré : -500"), HotPointAmbiance::DistanceSignee(Carre, FVector2D(500, 500)), -500.f, 0.1f);
	TestEqual(TEXT("dehors : +200"), HotPointAmbiance::DistanceSignee(Carre, FVector2D(1200, 500)), 200.f, 0.1f);

	// carte réelle
	HotPointAmbiance::FCarte Carte;
	FString E;
	if (!TestTrue(TEXT("carte lue"), HotPointAmbiance::LireCarte(FPaths::ProjectDir() / TEXT("Data/VilleNeuve"), Carte, E))) return false;
	HotPointAmbiance::FReglages R = HotPointAmbiance::LireReglages(HotPointTSA::Lire(TEXT("Ambiances_Reglages.csv")));
	const FVector Centre = HotPointTSA::PointProfond(Carte, FName(TEXT("CENTRE")));
	TMap<FName, float> Z;
	HotPointAmbiance::PoidsZones(Carte, FVector2D(Centre), R.FonduZoneM * 100.f, Z);
	TestEqual(TEXT("au cœur du centre : CENTRE = 1"), Z.FindRef(FName(TEXT("CENTRE"))), 1.f, 0.01f);
	TestEqual(TEXT("au cœur du centre : HORS = 0"), Z.FindRef(FName(TEXT("HORS"))), 0.f, 0.01f);
	// au bord d'un quartier isolé : la moitié du quartier et la moitié de HORS, à puissance constante (racine de 0,5 chacun)
	// Le côté du parc de l'Arc est cherché : il doit être loin de toute autre zone (ville D, 25/12 : le premier côté touche presque un quartier).
	const HotPointAmbiance::FQuartier* Parc = Carte.Quartiers.FindByPredicate([](const HotPointAmbiance::FQuartier& Q) { return Q.Nom == FName(TEXT("PARC_ARC")); });
	if (TestNotNull(TEXT("quartier PARC_ARC"), Parc))
	{
		bool bIsole = false;
		for (int32 i = 0; i < Parc->Poly.Num() && !bIsole; ++i)
		{
			const FVector2D Bord = (Parc->Poly[i] + Parc->Poly[(i + 1) % Parc->Poly.Num()]) * 0.5f;
			HotPointAmbiance::PoidsZones(Carte, Bord, R.FonduZoneM * 100.f, Z);
			bIsole = true;
			for (const TPair<FName, float>& P : Z)
			{
				bIsole &= P.Value < 0.001f || P.Key == FName(TEXT("PARC")) || P.Key == FName(TEXT("HORS"));
			}
		}
		TestTrue(TEXT("un côté du parc loin de toute autre zone"), bIsole);
		const float Dedans = Z.FindRef(FName(TEXT("PARC")));
		const float Dehors = Z.FindRef(FName(TEXT("HORS")));
		TestEqual(TEXT("bord du parc : PARC ≈ 0,71"), Dedans, FMath::Sqrt(0.5f), 0.03f);
		TestEqual(TEXT("bord du parc : HORS ≈ 0,71"), Dehors, FMath::Sqrt(0.5f), 0.03f);
		TestEqual(TEXT("bord du parc : puissance totale 1"), FMath::Square(Dedans) + FMath::Square(Dehors), 1.f, 0.03f);
	}
	const HotPointAmbiance::FBatiment* Bar = HotPointTSA::BatimentDUsage(Carte, FName(TEXT("BAR")));
	if (TestNotNull(TEXT("un bar sur la carte"), Bar))
	{
		bool bToit = false;
		TestTrue(TEXT("dans le bar"), Carte.BatimentA(FVector(Bar->Centre, Bar->ZBas + 170.f), bToit) == Bar && !bToit);
		TestTrue(TEXT("sur le toit du bar"), Carte.BatimentA(FVector(Bar->Centre, Bar->ZHaut + 170.f), bToit) == Bar && bToit);
		TestTrue(TEXT("à 3 m devant la porte : dehors"), Carte.BatimentA(FVector(Bar->Centre + Bar->Axe * (Bar->DemiProfondeur + 300.f), Bar->ZBas + 170.f), bToit) != Bar);
	}

	// écho d'après les sondes (cm ; -1 = rien)
	const float Ruelle[8] = { -1, 566, 400, 566, -1, 566, 400, 566 };
	const float Large[8] = { -1, -1, 1800, -1, -1, -1, 1600, -1 };
	const float Rien[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
	const float Tunnel[8] = { 2000, 566, 400, 566, 2000, 566, 400, 566 };
	TestEqual(TEXT("murs à 4 m de chaque côté : RUELLE"), HotPointAmbiance::ChoisirEchoDehors(Ruelle, -1.f, R), FName(TEXT("RUELLE")));
	TestEqual(TEXT("façades à 34 m : PLEIN_AIR"), HotPointAmbiance::ChoisirEchoDehors(Large, -1.f, R), FName(TEXT("PLEIN_AIR")));
	const float Rue[8] = { -1, -1, 1100, -1, -1, -1, 900, -1 };
	TestEqual(TEXT("façades à 20 m : RUE"), HotPointAmbiance::ChoisirEchoDehors(Rue, -1.f, R), FName(TEXT("RUE")));
	TestEqual(TEXT("plafond à 8 m, rien autour : SOUS_PONT"), HotPointAmbiance::ChoisirEchoDehors(Rien, 800.f, R), FName(TEXT("SOUS_PONT")));
	TestEqual(TEXT("plafond et murs : TUNNEL"), HotPointAmbiance::ChoisirEchoDehors(Tunnel, 600.f, R), FName(TEXT("TUNNEL")));
	TestEqual(TEXT("rien : PLEIN_AIR"), HotPointAmbiance::ChoisirEchoDehors(Rien, -1.f, R), FName(TEXT("PLEIN_AIR")));

	// gains des couches
	FString Erreur;
	const TArray<HotPointAmbiance::FCouche> Couches = HotPointAmbiance::LireCouches(HotPointTSA::Lire(TEXT("Ambiances.csv")), Erreur);
	auto Couche = [&](const TCHAR* N) -> const HotPointAmbiance::FCouche* { return Couches.FindByPredicate([N](const HotPointAmbiance::FCouche& C) { return C.Nom == FName(N); }); };
	const HotPointAmbiance::FCouche* Jour = Couche(TEXT("LIT_CENTRE_JOUR"));
	const HotPointAmbiance::FCouche* Nuit = Couche(TEXT("LIT_NUIT_VILLE"));
	const HotPointAmbiance::FCouche* Pluie = Couche(TEXT("LIT_PLUIE"));
	const HotPointAmbiance::FCouche* Bars = Couche(TEXT("INT_BAR"));
	const HotPointAmbiance::FCouche* Vent = Couche(TEXT("LIT_VENT"));
	if (!TestTrue(TEXT("couches d'essai présentes"), Jour && Nuit && Pluie && Bars && Vent)) return false;
	HotPointAmbiance::FEtat Midi;
	Midi.Heure = 12.f;
	HotPointAmbiance::PoidsZones(Carte, FVector2D(Centre), R.FonduZoneM * 100.f, Midi.Zones);
	TestTrue(TEXT("midi au centre : fond du jour"), HotPointAmbiance::GainCouche(*Jour, Midi, R) > 0.3f);
	TestEqual(TEXT("midi au centre : pas de fond de nuit"), HotPointAmbiance::GainCouche(*Nuit, Midi, R), 0.f);
	TestEqual(TEXT("midi sec : pas de pluie"), HotPointAmbiance::GainCouche(*Pluie, Midi, R), 0.f);
	HotPointAmbiance::FEtat DeuxHeures = Midi;
	DeuxHeures.Heure = 2.f;
	TestEqual(TEXT("2 h : pas de fond du jour"), HotPointAmbiance::GainCouche(*Jour, DeuxHeures, R), 0.f);
	TestTrue(TEXT("2 h : fond de nuit"), HotPointAmbiance::GainCouche(*Nuit, DeuxHeures, R) > 0.1f);
	HotPointAmbiance::FEtat Averse = Midi;
	Averse.Pluie = 1.f;
	TestTrue(TEXT("averse : pluie"), HotPointAmbiance::GainCouche(*Pluie, Averse, R) > 0.4f);
	TestEqual(TEXT("averse : le fond sec se tait"), HotPointAmbiance::GainCouche(*Jour, Averse, R), 0.f);
	if (Bar)
	{
		HotPointAmbiance::FEtat Dedans = Midi;
		Dedans.Batiment = Bar;
		TestTrue(TEXT("dans le bar : brouhaha"), HotPointAmbiance::GainCouche(*Bars, Dedans, R) > 0.1f);
		TestEqual(TEXT("dans le bar : la rue à 30 %"), HotPointAmbiance::GainCouche(*Jour, Dedans, R), HotPointAmbiance::GainCouche(*Jour, Midi, R) * R.InterieurGain, 0.001f);
		TestEqual(TEXT("dehors : pas de brouhaha de bar"), HotPointAmbiance::GainCouche(*Bars, Midi, R), 0.f);
	}
	HotPointAmbiance::FEtat Toit = Midi;
	Toit.Altitude = 30.f;
	TestTrue(TEXT("vent plus fort sur un toit à 30 m"), HotPointAmbiance::FacteurMeteo(FName(TEXT("VENT")), Toit, R.AltitudeVentM) > HotPointAmbiance::FacteurMeteo(FName(TEXT("VENT")), Midi, R.AltitudeVentM) + 0.5f);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- sons importés

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSASons, "HotPoint.TSA.Sons", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSASons::RunTest(const FString& Parameters)
{
	TMap<FName, FString> Dossiers;
	TMap<FName, float> Sonies;
	HotPointAmbiance::LireSons(HotPointTSA::Lire(TEXT("Ambiances_Sons.csv")), Dossiers, Sonies);
	const HotPointAmbiance::FReglages R = HotPointAmbiance::LireReglages(HotPointTSA::Lire(TEXT("Ambiances_Reglages.csv")));
	int32 Charges = 0;
	for (const TPair<FName, FString>& KV : Dossiers)
	{
		const FString N = KV.Key.ToString();
		const FString Chemin = R.DossierSons / KV.Value / N + TEXT(".") + N;
		USoundWave* Son = LoadObject<USoundWave>(nullptr, *Chemin);
		if (!TestNotNull(FString::Printf(TEXT("%s importé"), *Chemin), Son)) continue;
		++Charges;
		if (N.Contains(TEXT("_Lit_")))
		{
			TestTrue(FString::Printf(TEXT("%s boucle"), *N), Son->bLooping);
		}
	}
	TestEqual(TEXT("tous les sons préparés sont importés"), Charges, Dossiers.Num());
	return true;
}

// ---------------------------------------------------------------------------------------------------------------- solo

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSASolo, "HotPoint.TSA.Solo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSASolo::RunTest(const FString& Parameters)
{
	return HotPointTSALancer(this, HotPointTSA::EMode::Solo, [this](HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes)
	{
		UWorld* W = Banc.Serveur.Get();
		UHotPointAmbiance* A = Banc.A(W);
		if (!TestNotNull(TEXT("sous-système des ambiances"), A) || !TestTrue(TEXT("activation"), A->Activer()))
		{
			return;
		}
		A->AttendreChargement();
		const HotPointAmbiance::FCarte& C = A->GetCarte();
		const FVector Centre = HotPointTSA::PointProfond(C, FName(TEXT("CENTRE")));
		const FVector Residentiel = HotPointTSA::PointProfond(C, FName(TEXT("RESIDENTIEL")));
		const FVector Plage = HotPointTSA::PointProfond(C, FName(TEXT("PLAGE")));
		const HotPointAmbiance::FBatiment* Bar = HotPointTSA::BatimentDUsage(C, FName(TEXT("BAR")));
		const HotPointAmbiance::FBatiment* Eglise = HotPointTSA::BatimentDUsage(C, FName(TEXT("EGLISE")));
		// la mer, au-dessus de l'eau, très haut : rien autour (sondes)
		const FVector Ciel = FVector(C.Mer[0] * 0.5f + C.Mer[1] * 0.5f, 50000.f);
		TWeakObjectPtr<UWorld> MW = W;
		TArray<TWeakObjectPtr<AActor>>* Murs = new TArray<TWeakObjectPtr<AActor>>();
		auto Mur = [MW, Murs](const FVector& Lieu, const FVector& Echelle)
		{
			AStaticMeshActor* M = MW->SpawnActor<AStaticMeshActor>(Lieu, FRotator::ZeroRotator);
			M->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			M->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			M->SetActorScale3D(Echelle);
			Murs->Add(M);
		};
		auto Vider = [Murs]() { for (TWeakObjectPtr<AActor>& M : *Murs) { if (M.IsValid()) M->Destroy(); } Murs->Reset(); };
		const FName CentreJour(TEXT("LIT_CENTRE_JOUR"));
		auto Voix = [this, A]() { TestTrue(FString::Printf(TEXT("voix des ambiances au plus %d (%d)"), A->GetReglages().MaxVoix, A->NombreVoix()), A->NombreVoix() <= A->GetReglages().MaxVoix); };

		Etapes.Add({ TEXT("centre, midi, sec"), 2.5f, [A, Centre]() { A->ForcerEcoute(Centre); A->ForcerTemps(12.f); A->RemettreMesures(); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("fond du centre joue"), A->EstEnTrainDeJouer(CentreJour));
			T->TestTrue(TEXT("fond du centre monté (> 70 %)"), A->GetGainActuel(CentreJour) > 0.7f * A->GetGainVise(CentreJour) && A->GetGainVise(CentreJour) > 0.3f);
			T->TestFalse(TEXT("pas de grillons à midi"), A->EstEnTrainDeJouer(FName(TEXT("LIT_GRILLONS"))));
			T->TestTrue(TEXT("dehors"), A->GetEtat().Batiment == nullptr);
			Voix();
		} });
		Etapes.Add({ TEXT("centre, 2 h"), 6.f, [A]() { A->ForcerTemps(2.f); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("la nuit : la ville gronde au loin"), A->EstEnTrainDeJouer(FName(TEXT("LIT_NUIT_VILLE"))));
			T->TestTrue(TEXT("le fond du jour s'est tu"), A->GetGainActuel(CentreJour) < 0.05f);
		} });
		Etapes.Add({ TEXT("centre, averse"), 6.f, [A]() { A->ForcerTemps(14.f, 1.f); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("pluie"), A->EstEnTrainDeJouer(FName(TEXT("LIT_PLUIE"))));
			T->TestTrue(TEXT("chaussée mouillée"), A->EstEnTrainDeJouer(FName(TEXT("LIT_PLUIE_VILLE"))));
			T->TestTrue(TEXT("le fond sec s'est tu"), A->GetGainActuel(CentreJour) < 0.05f);
			Voix();
		} });
		if (Bar)
		{
			const FVector DansBar(Bar->Centre, Bar->ZBas + 170.f);
			Etapes.Add({ TEXT("dans le bar, 14 h, pluie"), 3.f, [A, DansBar]() { A->ForcerEcoute(DansBar); A->ForcerTemps(14.f, 1.f); }, [=](FAutomationTestBase* T)
			{
				T->TestTrue(TEXT("dedans"), A->GetEtat().Batiment == Bar);
				T->TestTrue(TEXT("brouhaha du bar"), A->EstEnTrainDeJouer(FName(TEXT("INT_BAR"))));
				T->TestTrue(TEXT("la pluie dehors est sourde"), A->GetFiltre(FName(TEXT("LIT_PLUIE"))) <= A->GetReglages().InterieurPasseBasHz + 1.f);
				T->TestEqual(TEXT("écho de pièce"), A->GetEcho(), FName(TEXT("PIECE")));
			} });
		}
		Etapes.Add({ TEXT("plage"), 3.f, [A, Plage]() { A->ForcerEcoute(Plage); A->ForcerTemps(12.f); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("les vagues"), A->EstEnTrainDeJouer(FName(TEXT("POINT_MER"))));
			T->TestFalse(TEXT("pas de clapot de port sur la plage"), A->EstEnTrainDeJouer(FName(TEXT("POINT_PORT"))));
		} });
		if (Eglise)
		{
			const FVector PresEglise(Eglise->Centre + FVector2D(10000.f, 0.f), Eglise->ZBas + 170.f);
			Etapes.Add({ TEXT("église, 9 h 57"), 1.f, [A, PresEglise]() { A->ForcerEcoute(PresEglise); A->ForcerTemps(9.95f); }, nullptr });
			Etapes.Add({ TEXT("église, 10 h"), 1.f, [A]() { A->ForcerTemps(10.02f); }, [=](FAutomationTestBase* T)
			{
				T->TestTrue(TEXT("la cloche sonne"), A->NombreCoupsCloche() >= 1);
			} });
		}
		Etapes.Add({ TEXT("orage : tonnerre après l'éclair"), 2.5f, [A, Centre]() { A->ForcerEcoute(Centre); A->ForcerTemps(15.f, 1.f, 1.f, 1.f); A->SimulerEclair(400.f); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("tonnerre joué (400 m : 1,2 s après)"), A->NombreTonnerres() >= 1);
			T->TestTrue(TEXT("orage"), A->EstEnTrainDeJouer(FName(TEXT("LIT_ORAGE"))));
			Voix();
		} });
		const FName Oiseaux(TEXT("LIT_RESIDENTIEL_JOUR"));
		TSharedRef<float> Avant = MakeShared<float>(0.f);
		Etapes.Add({ TEXT("quartier résidentiel, 11 h"), 3.f, [A, Residentiel]() { A->ForcerEcoute(Residentiel); A->ForcerTemps(11.f); }, [=](FAutomationTestBase* T)
		{
			*Avant = A->GetGainVise(Oiseaux);
			T->TestTrue(TEXT("les oiseaux"), *Avant > 0.2f && A->EstEnTrainDeJouer(Oiseaux));
		} });
		Etapes.Add({ TEXT("coup de feu tout près"), 0.5f, [A, Residentiel]() { UHotPointAmbiance::SignalerBruitFort(A->GetWorld(), Residentiel + FVector(1000.f, 0.f, 0.f)); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("les oiseaux se taisent (≤ 15 %)"), A->GetGainVise(Oiseaux) <= 0.15f * *Avant + 0.001f);
			T->TestTrue(TEXT("la circulation, elle, continue"), A->GetGainVise(FName(TEXT("LIT_VENT"))) > 0.f);
		} });
		Etapes.Add({ TEXT("plein air"), 1.5f, [A, Ciel]() { A->ForcerEcoute(Ciel); }, [=](FAutomationTestBase* T)
		{
			T->TestEqual(TEXT("plein air"), A->GetEcho(), FName(TEXT("PLEIN_AIR")));
		} });
		Etapes.Add({ TEXT("ruelle"), 1.5f, [Mur, Ciel]() { Mur(Ciel + FVector(0.f, 450.f, 0.f), FVector(20.f, 1.f, 12.f)); Mur(Ciel + FVector(0.f, -450.f, 0.f), FVector(20.f, 1.f, 12.f)); }, [=](FAutomationTestBase* T)
		{
			T->TestEqual(TEXT("murs à 4 m de chaque côté : ruelle"), A->GetEcho(), FName(TEXT("RUELLE")));
		} });
		Etapes.Add({ TEXT("tunnel"), 1.5f, [Mur, Ciel]() { Mur(Ciel + FVector(0.f, 0.f, 800.f), FVector(20.f, 20.f, 0.5f)); }, [=](FAutomationTestBase* T)
		{
			T->TestEqual(TEXT("murs et plafond : tunnel"), A->GetEcho(), FName(TEXT("TUNNEL")));
			T->TestTrue(TEXT("courant d'air sous le plafond"), A->EstEnTrainDeJouer(FName(TEXT("LIT_SOUS_PONT"))));
		} });
		Etapes.Add({ TEXT("dessous de pont"), 1.5f, [Vider, Mur, Ciel]() { Vider(); Mur(Ciel + FVector(0.f, 0.f, 800.f), FVector(20.f, 20.f, 0.5f)); }, [=](FAutomationTestBase* T)
		{
			T->TestEqual(TEXT("plafond seul : sous un pont"), A->GetEcho(), FName(TEXT("SOUS_PONT")));
			T->TestTrue(TEXT("coût moyen d'une mise à jour < 0,5 ms"), A->GetDureeMoyenneMs() < 0.5);
			T->TestTrue(TEXT("coût maximal < 3 ms"), A->GetDureeMaxMs() < 3.0);
			UE_LOG(LogHotPointAmbiance, Display, TEXT("Coût des ambiances : %.4f ms en moyenne, %.4f ms au pire"), A->GetDureeMoyenneMs(), A->GetDureeMaxMs());
			UE_LOG(LogHotPointAmbiance, Display, TEXT("%s"), *A->Decrire());
		} });
		Etapes.Add({ TEXT("fin"), 0.f, [Vider, Murs]() { Vider(); delete Murs; }, nullptr });
	});
}

// ---------------------------------------------------------------------------------------------------------------- réseau

static void HotPointTSAReseau(FAutomationTestBase* Test, HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes, bool bDedie)
{
	UWorld* S = Banc.Serveur.Get();
	UWorld* Cl = Banc.Clients[0].Get();
	UHotPointAmbiance* AS = Banc.A(S);
	UHotPointAmbiance* AC = Banc.A(Cl);
	if (!Test->TestNotNull(TEXT("ambiance du serveur"), AS) || !Test->TestNotNull(TEXT("ambiance de l'invité"), AC))
	{
		return;
	}
	TWeakObjectPtr<AHotPointCiel> CielS = S->SpawnActor<AHotPointCiel>();
	Etapes.Add({ TEXT("le serveur décide : 13 h, pluie"), 3.f, [CielS]() { if (CielS.IsValid()) { CielS->ForcerHeure(13.f); CielS->ForcerMeteo(FName(TEXT("PLUIE")), 0.f); } }, nullptr });
	Etapes.Add({ TEXT("ambiances démarrées"), 3.f, [AS, AC, bDedie]()
	{
		if (!bDedie) { AS->Activer(); AS->AttendreChargement(); }
		AC->Activer();
		AC->AttendreChargement();
		const FVector Centre = HotPointTSA::PointProfond(AC->GetCarte(), FName(TEXT("CENTRE")));
		if (!bDedie) { AS->ForcerEcoute(Centre); }
		AC->ForcerEcoute(Centre);
	}, [=](FAutomationTestBase* T)
	{
		if (bDedie)
		{
			T->TestFalse(TEXT("serveur dédié : pas d'ambiance"), AS->EstActif());
			T->TestFalse(TEXT("serveur dédié : refuse de démarrer"), AS->Activer());
		}
		else
		{
			T->TestTrue(TEXT("hôte : pluie (ciel du serveur)"), AS->GetEtat().Pluie > 0.6f && AS->EstEnTrainDeJouer(FName(TEXT("LIT_PLUIE"))));
			T->TestEqual(TEXT("hôte et invité : même heure"), AS->GetEtat().Heure, AC->GetEtat().Heure, 0.05f);
		}
		T->TestTrue(TEXT("invité : pluie (ciel répliqué)"), AC->GetEtat().Pluie > 0.6f && AC->EstEnTrainDeJouer(FName(TEXT("LIT_PLUIE"))));
		// DA9 : le serveur décide de la durée de la journée, l'invité la reçoit
		int32 Ciels = 0;
		for (TActorIterator<AHotPointCiel> It(Cl); It; ++It, ++Ciels)
		{
			T->TestEqual(TEXT("invité : journée de 288 minutes (répliquée)"), It->MinutesParJour, 288.f);
		}
		T->TestTrue(TEXT("invité : un ciel"), Ciels > 0);
		T->TestEqual(TEXT("invité : 13 h"), AC->GetEtat().Heure, 13.f, 0.2f);
	} });
	Etapes.Add({ TEXT("tricheur : l'invité force son ciel"), 2.f, [Cl]()
	{
		for (TActorIterator<AHotPointCiel> It(Cl); It; ++It) { It->ForcerMeteo(FName(TEXT("SOLEIL")), 0.f); It->ForcerHeure(2.f); }
	}, [=](FAutomationTestBase* T)
	{
		T->TestTrue(TEXT("rien ne change chez l'invité (seul le serveur décide)"), AC->GetEtat().Pluie > 0.6f && FMath::Abs(AC->GetEtat().Heure - 13.f) < 0.3f);
		if (!bDedie) { T->TestTrue(TEXT("ni chez l'hôte"), AS->GetEtat().Pluie > 0.6f); }
	} });
	Etapes.Add({ TEXT("arrivée en cours de partie"), 0.f, [AC]() { AC->Desactiver(); AC->Activer(); AC->AttendreChargement();
		AC->ForcerEcoute(HotPointTSA::PointProfond(AC->GetCarte(), FName(TEXT("CENTRE")))); AC->MettreAJour(0.1f); }, [=](FAutomationTestBase* T)
	{
		T->TestTrue(TEXT("dès la première mise à jour : la pluie du serveur"), AC->GetEtat().Pluie > 0.6f && AC->GetGainVise(FName(TEXT("LIT_PLUIE"))) > 0.3f);
		T->TestEqual(TEXT("dès la première mise à jour : le fond sec à 0"), AC->GetGainVise(FName(TEXT("LIT_CENTRE_JOUR"))), 0.f);
		int32 Repliquees = 0;
		for (TFieldIterator<FProperty> It(UHotPointAmbiance::StaticClass()); It; ++It) { Repliquees += It->HasAnyPropertyFlags(CPF_Net) ? 1 : 0; }
		T->TestEqual(TEXT("aucune propriété répliquée : 0 octet réseau"), Repliquees, 0);
	} });
	Etapes.Add({ TEXT("fin"), 0.f, [CielS]() { if (CielS.IsValid()) CielS->Destroy(); }, nullptr });
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSAReseau, "HotPoint.TSA.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSAReseau::RunTest(const FString& Parameters)
{
	return HotPointTSALancer(this, HotPointTSA::EMode::Reseau, [this](HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes)
	{
		HotPointTSAReseau(this, Banc, Etapes, false);
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSAServeurDedie, "HotPoint.TSA.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSAServeurDedie::RunTest(const FString& Parameters)
{
	return HotPointTSALancer(this, HotPointTSA::EMode::Dedie, [this](HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes)
	{
		HotPointTSAReseau(this, Banc, Etapes, true);
	});
}

// ---------------------------------------------------------------------------------------------------------------- charge

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSACharge14, "HotPoint.TSA.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSACharge14::RunTest(const FString& Parameters)
{
	return HotPointTSALancer(this, HotPointTSA::EMode::Solo, [this](HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes)
	{
		UHotPointAmbiance* A = Banc.A(Banc.Serveur.Get());
		if (!TestNotNull(TEXT("ambiance"), A) || !TestTrue(TEXT("activation"), A->Activer())) return;
		A->AttendreChargement();
		Etapes.Add({ TEXT("14 auditeurs"), 3.f, [A]() { A->ForcerTemps(18.f, 0.4f, 0.f, 0.6f); A->ForcerEcoute(HotPointTSA::PointProfond(A->GetCarte(), FName(TEXT("CENTRE")))); },
			[=](FAutomationTestBase* T)
		{
			// 14 joueurs répartis sur la carte : chacun calcule seulement son propre auditeur ; ici, une machine les calcule tous
			TArray<FVector> Lieux;
			for (const TCHAR* Type : { TEXT("CENTRE"), TEXT("AFFAIRES"), TEXT("COMMERCES"), TEXT("PORT"), TEXT("CITE"), TEXT("VILLAS"), TEXT("VILLAGE"),
				TEXT("PLAGE"), TEXT("RESIDENTIEL"), TEXT("ACTIVITES"), TEXT("CHAMPS"), TEXT("FORET"), TEXT("PARC") })
			{
				Lieux.Add(HotPointTSA::PointProfond(A->GetCarte(), FName(Type)));
			}
			Lieux.Add(FVector::ZeroVector);
			const int32 Tours = 300;
			HotPointAmbiance::FEtat E;
			const double Debut = FPlatformTime::Seconds();
			for (int32 k = 0; k < Tours; ++k) { for (const FVector& L : Lieux) { A->CalculerPour(L, E); } }
			const double MsParAuditeur = (FPlatformTime::Seconds() - Debut) * 1000.0 / (Tours * Lieux.Num());
			UE_LOG(LogHotPointAmbiance, Display, TEXT("Charge : %d auditeurs, %.4f ms par auditeur et par mise à jour (10 par seconde) ; mise à jour complète %.4f ms en moyenne, %.4f au pire ; %d voix"),
				Lieux.Num(), MsParAuditeur, A->GetDureeMoyenneMs(), A->GetDureeMaxMs(), A->NombreVoix());
			T->TestEqual(TEXT("14 auditeurs"), Lieux.Num(), 14);
			T->TestTrue(TEXT("< 0,05 ms par auditeur (14 auditeurs : < 0,7 ms, 10 fois par seconde)"), MsParAuditeur < 0.05);
			T->TestTrue(TEXT("mise à jour complète < 0,5 ms en moyenne"), A->GetDureeMoyenneMs() < 0.5);
			T->TestTrue(TEXT("voix au plus"), A->NombreVoix() <= A->GetReglages().MaxVoix);
		} });
	});
}

// ---------------------------------------------------------------------------------------------------------------- la vraie carte

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSAVilleNeuve, "HotPoint.TSA.VilleNeuve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSAVilleNeuve::RunTest(const FString& Parameters)
{
	// L_VilleNeuve telle quelle : les ambiances démarrent seules (Ambiances_Reglages.csv, cartes), lisent le vrai ciel, écoutent
	// le vrai joueur (son auditeur), sondent les vrais murs
	return HotPointTSALancer(this, HotPointTSA::EMode::Solo, [this](HotPointTSA::FBanc& Banc, TArray<HotPointTSA::FEtape>& Etapes)
	{
		UWorld* W = Banc.Serveur.Get();
		UHotPointAmbiance* A = Banc.A(W);
		if (!TestNotNull(TEXT("sous-système"), A)) return;
		Etapes.Add({ TEXT("démarrage seul sur L_VilleNeuve"), 6.f, [A]() { A->AttendreChargement(); A->RemettreMesures(); }, [=](FAutomationTestBase* T)
		{
			T->TestTrue(TEXT("ambiances démarrées seules"), A->EstActif());
			AHotPointCiel* LeCiel = nullptr;
			for (TActorIterator<AHotPointCiel> It(W); It; ++It) { LeCiel = *It; break; }
			if (T->TestNotNull(TEXT("ciel de la carte"), LeCiel))
			{
				T->TestEqual(TEXT("l'heure du ciel"), A->GetEtat().Heure, LeCiel->HeureActuelle(), 0.05f);
			}
			T->TestTrue(TEXT("des fonds jouent"), A->NombreVoix() > 0 && A->NombreVoix() <= A->GetReglages().MaxVoix);
			T->TestFalse(TEXT("un écho est choisi"), A->GetEcho().IsNone());
			T->TestTrue(TEXT("coût moyen < 0,5 ms"), A->GetDureeMoyenneMs() < 0.5);
			TArray<FString> Lignes;
			A->Decrire().ParseIntoArrayLines(Lignes);
			for (const FString& L : Lignes) { UE_LOG(LogHotPointAmbiance, Display, TEXT("VilleNeuve | %s"), *L); }
		} });
	}, TEXT("/Game/VilleNeuve/L_VilleNeuve"));
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
