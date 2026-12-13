// Essais automatiques des voitures rares à voler (fiche TC1 E19, S2 ; places de la carte S9, 12/11) :
//   HotPoint.TC1.RaresPlaces      : Data/VoituresRares.csv ; les 30 places PLACE_VOITURE_RARE de Data/VilleNeuve/Reperes_VilleNeuve.csv
//                                   (6 familles de lieux, jamais deux places l'une sur l'autre) ; les 30 voitures rares ; le tirage : 6 places
//                                   différentes de 6 familles différentes, toutes les places sortent un jour, les tirages changent d'une
//                                   partie à l'autre, une même graine donne le même tirage ; le lecteur accepte les guillemets
//   HotPoint.TC1.RaresReseau      : hôte + 2 invités (50 ms, 1 % de pertes) : le serveur pose 6 voitures rares, toutes différentes, garées,
//                                   à leur place ; les invités voient les mêmes voitures, mêmes peintures ; un invité qui essaie de poser est
//                                   refusé ; une deuxième pose est refusée ; retirées chez le serveur, elles disparaissent chez les invités
//   HotPoint.TC1.RaresServeurDedie : serveur dédié + 1 client : le serveur pose et ne monte aucune voiture détaillée, le client les voit
//   HotPoint.TC1.RaresVille       : L_VilleNeuve telle qu'au début d'une partie : les voitures rares sont posées seules (10, toutes les familles)
//                                   sur leurs places, s'y reposent sur le sol (ni enfoncées, ni sur un objet, ni retournées), détaillées

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Actor.h"   // les en-têtes du plugin DVKPresentation déclarent un acteur sans inclure son en-tête
#include "AssetCompilingManager.h"
#include "CollisionQueryParams.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Player/HotPointJeuGameMode.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Habillage/HotPointVoituresRares.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTC1Rares
{
	static const TCHAR* CarteProto = TEXT("/Game/Maps/L_Quartier_Proto");
	static const TCHAR* CarteVille = TEXT("/Game/VilleNeuve/L_VilleNeuve");

	static TArray<UWorld*> Mondes(ENetMode Mode)
	{
		TArray<UWorld*> R;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType == EWorldType::PIE && W && W->GetNetMode() == Mode)
			{
				R.Add(W);
			}
		}
		return R;
	}

	/** Les voitures rares (voiture du paquet du camp « rare ») de ce monde */
	static TArray<AHotPointVoiture*> Rares(UWorld* W)
	{
		const TArray<FName> Lignes = HotPointVoituresRares::LignesRares();
		TArray<AHotPointVoiture*> R;
		for (TActorIterator<AHotPointVoiture> It(W); W && It; ++It)
		{
			if (Lignes.Contains(FName(*It->GetNomVoiture())))
			{
				R.Add(*It);
			}
		}
		return R;
	}

	/** La copie, dans ce monde, de la voiture de ce nom de paquet */
	static AHotPointVoiture* Copie(UWorld* W, const FString& NomVoiture)
	{
		for (AHotPointVoiture* V : Rares(W))
		{
			if (V->GetNomVoiture() == NomVoiture)
			{
				return V;
			}
		}
		return nullptr;
	}

	/** Le sol sous un point (rayon vers le bas, sans Ignorer) ; faux s'il n'y en a pas */
	static bool Sol(UWorld* W, const FVector& Point, FVector& SolOut, const AActor* Ignorer = nullptr)
	{
		FHitResult Impact;
		FCollisionQueryParams Requete(TEXT("SolVoituresRares"), false);
		if (Ignorer)
		{
			Requete.AddIgnoredActor(Ignorer);
		}
		if (W && W->LineTraceSingleByChannel(Impact, Point + FVector(0.0, 0.0, 400.0), Point - FVector(0.0, 0.0, 3000.0), ECC_Visibility, Requete))
		{
			SolOut = Impact.ImpactPoint;
			return true;
		}
		return false;
	}

	/** Des places d'essai devant un point, posées sur le sol, réparties en Familles familles */
	static TArray<FHotPointPlaceRare> PlacesAutour(UWorld* W, const FVector& Centre, int32 Nombre, int32 Familles)
	{
		TArray<FHotPointPlaceRare> Places;
		for (int32 I = 0; I < Nombre; ++I)
		{
			const FVector XY = Centre + FVector(900.0 + 700.0 * (I / 3), -700.0 + 700.0 * (I % 3), 0.0);
			FVector Pied = XY - FVector(0.0, 0.0, 90.0);
			Sol(W, XY, Pied);
			FHotPointPlaceRare Place;
			Place.Nom = FName(*FString::Printf(TEXT("PLACE_ESSAI_%d"), I + 1));
			Place.Repere = FTransform(FRotator(0.f, 30.f * I, 0.f), Pied);
			Place.Famille = FString::Printf(TEXT("famille %d"), I % FMath::Max(1, Familles));
			Places.Add(Place);
		}
		return Places;
	}

	/** Les copies de ce monde montrent-elles toutes les voitures du serveur, mêmes carrosseries et peintures, détaillées ? */
	static bool MemesVoitures(const TArray<AHotPointVoiture*>& Serveur, UWorld* Client, bool bDetaillees, FString& Ecart)
	{
		const TArray<AHotPointVoiture*> Copies = Rares(Client);
		if (Copies.Num() != Serveur.Num())
		{
			Ecart = FString::Printf(TEXT("%d voitures rares chez l'invité, %d chez le serveur"), Copies.Num(), Serveur.Num());
			return false;
		}
		for (const AHotPointVoiture* S : Serveur)
		{
			const AHotPointVoiture* C = Copie(Client, S->GetNomVoiture());
			if (!C || C->GetNomCarrosserie() != S->GetNomCarrosserie() || C->GetHabillage() != S->GetHabillage() || (bDetaillees && !C->GetVisuel3D()))
			{
				Ecart = FString::Printf(TEXT("%s : copie %s"), *S->GetNomVoiture(), C ? *FString::Printf(TEXT("carrosserie %s, peinture %d (serveur %s, %d), détaillée %d"),
					*C->GetNomCarrosserie(), C->GetHabillage().Couleur, *S->GetNomCarrosserie(), S->GetHabillage().Couleur, C->GetVisuel3D() ? 1 : 0) : TEXT("absente"));
				return false;
			}
		}
		return true;
	}
}

// =================================================================================================================================
// HotPoint.TC1.RaresPlaces : les données et le tirage
// =================================================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1RaresPlacesTest, "HotPoint.TC1.RaresPlaces", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1RaresPlacesTest::RunTest(const FString& Parameters)
{
	// les réglages
	FString Texte, Erreur;
	FHotPointReglagesRares Reglages;
	const bool bLus = FFileHelper::LoadFileToString(Texte, *HotPointVoituresRares::CheminReglages()) && HotPointVoituresRares::LireReglagesTexte(Texte, Reglages, Erreur);
	TestTrue(*FString::Printf(TEXT("Data/VoituresRares.csv se lit (%s)"), *Erreur), bLus);
	TestEqual(TEXT("Réglages : 10 voitures rares à la fois (fiche TC1 E19, 07/11)"), Reglages.NombreParPartie, 10);
	TestEqual(TEXT("Réglages : les places de la carte"), Reglages.TypePlace, FString(TEXT("PLACE_VOITURE_RARE")));
	TestEqual(TEXT("Réglages : tirage au hasard à chaque partie (graine 0)"), Reglages.Graine, 0);
	TestFalse(TEXT("Réglages : ni police ni bandit"), Reglages.TypeVoiture.ToString().StartsWith(TEXT("POLICE")) || Reglages.TypeVoiture.ToString().StartsWith(TEXT("BANDIT")));
	FHotPointReglagesRares Faux;
	TestFalse(TEXT("Réglages : une clé mal écrite est refusée"), HotPointVoituresRares::LireReglagesTexte(TEXT("Name,valeur\nnombre_par_partei,3\n"), Faux, Erreur));

	// le lecteur des repères : guillemets, autre type écarté, note vide
	const FString Essai = TEXT("Name,type,x_m,y_m,z_m,lacet_deg,notes\n")
		TEXT("A_1,PLACE_X,1,2,3,90,\"allée, avec virgule ; le reste\"\n")
		TEXT("B_1,AUTRE,0,0,0,0,x\n")
		TEXT("C_1,PLACE_X,-1.5,0,0,0,\n");
	const TArray<FHotPointPlaceRare> Lues = HotPointVoituresRares::LirePlaces(Essai, TEXT("PLACE_X"));
	if (TestEqual(TEXT("Lecteur : 2 places du type demandé"), Lues.Num(), 2))
	{
		TestEqual(TEXT("Lecteur : la famille est la note jusqu'au « ; » (virgule entre guillemets gardée)"), Lues[0].Famille, FString(TEXT("allée, avec virgule")));
		TestTrue(TEXT("Lecteur : mètres → centimètres, lacet"), Lues[0].Repere.GetLocation().Equals(FVector(100.0, 200.0, 300.0), 0.01)
			&& FMath::IsNearlyEqual(Lues[0].Repere.Rotator().Yaw, 90.0, 0.01));
		TestEqual(TEXT("Lecteur : sans note, une famille à elle seule"), Lues[1].Famille, FString(TEXT("C_1")));
	}

	// les places de la carte
	const TArray<FHotPointPlaceRare> Places = HotPointVoituresRares::PlacesVilleNeuve(Reglages.TypePlace);
	TestEqual(TEXT("Carte : 30 places PLACE_VOITURE_RARE"), Places.Num(), 30);
	TSet<FString> Familles;
	TSet<FName> Noms;
	double Ecart = TNumericLimits<double>::Max();
	for (int32 I = 0; I < Places.Num(); ++I)
	{
		Familles.Add(Places[I].Famille);
		Noms.Add(Places[I].Nom);
		for (int32 J = I + 1; J < Places.Num(); ++J)
		{
			Ecart = FMath::Min(Ecart, FVector::Dist2D(Places[I].Repere.GetLocation(), Places[J].Repere.GetLocation()));
		}
	}
	TestEqual(TEXT("Carte : noms des places uniques"), Noms.Num(), Places.Num());
	// le nombre de familles vient de la carte (S9 la change : 6 au 12/11 matin, 7 avec les rues du résidentiel et de la cité)
	const int32 NbFamilles = Familles.Num();
	// 30/11 : la ville des 8 images (S9, 14/11) n'en a plus que 4 (port de plaisance, tour de bureaux, allée et rue du résidentiel) ;
	// le tirage prend une place par famille d'abord, quel que soit leur nombre
	TestTrue(*FString::Printf(TEXT("Carte : au moins 4 familles de lieux (%d : %s)"), NbFamilles, *FString::Join(Familles.Array(), TEXT(" | "))), NbFamilles >= 4);
	const int32 FamillesAttendues = FMath::Min(6, NbFamilles);
	TestTrue(*FString::Printf(TEXT("Carte : jamais deux places l'une sur l'autre (au moins 2,5 m ; ici %.1f m)"), Ecart / 100.0), Ecart >= 250.0);

	// les voitures
	const TArray<FName> Lignes = HotPointVoituresRares::LignesRares();
	TestEqual(TEXT("30 voitures rares avec leur voiture détaillée (la Saccade passée dans la rue le 06/12)"), Lignes.Num(), 30);

	// le tirage
	if (Places.Num() == 0)
	{
		return false;
	}
	int32 Mauvais = 0;
	TMap<FName, int32> Sorties;
	TSet<FString> Tirages;
	for (int32 Graine = 1; Graine <= 300; ++Graine)
	{
		FRandomStream Hasard(Graine);
		const TArray<int32> Choix = HotPointVoituresRares::ChoisirPlaces(Places, 6, Hasard);
		TSet<int32> Uniques;
		TSet<FString> FamillesTirees;
		TArray<FString> Cle;
		for (const int32 C : Choix)
		{
			Uniques.Add(C);
			FamillesTirees.Add(Places[C].Famille);
			Sorties.FindOrAdd(Places[C].Nom)++;
			Cle.Add(Places[C].Nom.ToString());
		}
		Cle.Sort();
		Tirages.Add(FString::Join(Cle, TEXT(",")));
		Mauvais += (Choix.Num() != 6 || Uniques.Num() != 6 || FamillesTirees.Num() != FamillesAttendues) ? 1 : 0;
	}
	TestEqual(*FString::Printf(TEXT("Tirage : 300 parties, chaque fois 6 places différentes de %d familles différentes"), FamillesAttendues), Mauvais, 0);
	TestEqual(TEXT("Tirage : chaque place sort au moins une fois en 300 parties"), Sorties.Num(), Places.Num());
	TestTrue(*FString::Printf(TEXT("Tirage : il change d'une partie à l'autre (%d tirages différents sur 300)"), Tirages.Num()), Tirages.Num() >= 250);
	FRandomStream A(42), B(42);
	TestTrue(TEXT("Tirage : une même graine donne le même tirage"), HotPointVoituresRares::ChoisirPlaces(Places, 6, A) == HotPointVoituresRares::ChoisirPlaces(Places, 6, B));
	FRandomStream C(7);
	const TArray<int32> Dix = HotPointVoituresRares::ChoisirPlaces(Places, 10, C);
	TSet<FString> FamillesDix;
	TSet<int32> UniquesDix;
	for (const int32 I : Dix)
	{
		FamillesDix.Add(Places[I].Famille);
		UniquesDix.Add(I);
	}
	TestTrue(TEXT("Tirage : 10 voitures, 10 places différentes, toutes les familles servies"), Dix.Num() == 10 && UniquesDix.Num() == 10 && FamillesDix.Num() == FMath::Min(10, NbFamilles));
	TestEqual(TEXT("Tirage : 50 demandées, 30 places au plus"), HotPointVoituresRares::ChoisirPlaces(Places, 50, C).Num(), Places.Num());
	TestEqual(TEXT("Tirage : 0 demandée, aucune"), HotPointVoituresRares::ChoisirPlaces(Places, 0, C).Num(), 0);
	return true;
}

// =================================================================================================================================
// Les parties dans l'éditeur (réseau et dédié sur L_Quartier_Proto ; ville sur L_VilleNeuve)
// =================================================================================================================================

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointRaresTempsReel);
bool FHotPointRaresTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FHotPointRaresRemettre, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant, int32, PoseAvant);
bool FHotPointRaresRemettre::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	if (IConsoleVariable* Pose = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.VoituresRares")))
	{
		Pose->Set(PoseAvant, ECVF_SetByCode);
	}
	return true;
}

/** Hôte + 2 invités */
class FHotPointTC1RaresReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1RaresReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - DebutPhase > (Phase == EPhase::Attente ? 120.0 : 30.0))
		{
			Test->AddError(FString::Printf(TEXT("Délai dépassé à la phase %d : %s"), static_cast<int32>(Phase), *Ecart));
			return true;
		}
		const TArray<UWorld*> Hotes = HotPointTC1Rares::Mondes(NM_ListenServer);
		const TArray<UWorld*> Clients = HotPointTC1Rares::Mondes(NM_Client);
		if (Hotes.Num() == 0 || Clients.Num() < 2)
		{
			return false;
		}
		UWorld* MH = Hotes[0];
		UHotPointVoituresRares* SH = UHotPointVoituresRares::Get(MH);
		switch (Phase)
		{
		case EPhase::Attente:
		{
			APlayerController* PCH = MH->GetFirstPlayerController();
			if (!SH || !PCH || !PCH->GetPawn() || !MH->GetGameState() || MH->GetGameState()->PlayerArray.Num() < 3)
			{
				return false;
			}
			const TArray<FHotPointPlaceRare> Places = HotPointTC1Rares::PlacesAutour(MH, PCH->GetPawn()->GetActorLocation(), 9, 3);
			Test->TestFalse(TEXT("Rien de posé au départ hors de la ville neuve"), SH->EstPose());
			UHotPointVoituresRares* SC = UHotPointVoituresRares::Get(Clients[0]);
			Test->TestTrue(TEXT("Invité : poser des voitures rares est refusé (le serveur décide)"), SC && !SC->ServeurPoser(Places, 6, 99));
			if (!Test->TestTrue(TEXT("Serveur : 6 voitures rares posées"), SH->ServeurPoser(Places, 6, 1234)))
			{
				return true;
			}
			Test->TestFalse(TEXT("Serveur : une deuxième pose dans la même partie est refusée"), SH->ServeurPoser(Places, 6, 5));
			const TArray<AHotPointVoiture*> Voitures = SH->GetVoitures();
			const TArray<FHotPointPlaceRare>& Occupees = SH->GetPlacesOccupees();
			Test->TestTrue(FString::Printf(TEXT("Serveur : 6 voitures sur 6 places (%d, %d)"), Voitures.Num(), Occupees.Num()), Voitures.Num() == 6 && Occupees.Num() == 6);
			TSet<FString> Noms, Familles;
			for (int32 I = 0; I < Voitures.Num() && I < Occupees.Num(); ++I)
			{
				const AHotPointVoiture* V = Voitures[I];
				Noms.Add(V->GetNomVoiture());
				Familles.Add(Occupees[I].Famille);
				const FVector Ecart3 = V->GetActorLocation() - Occupees[I].Repere.GetLocation();
				Test->TestTrue(*FString::Printf(TEXT("Serveur : %s garée (à voler), ni police ni bandit, à sa place %s (écart %.0f cm), dans son sens"), *V->GetNomCarrosserie(),
					*Occupees[I].Nom.ToString(), Ecart3.Size2D()),
					V->bGaree && !V->EstPolice() && !V->TypeVoiture.ToString().StartsWith(TEXT("BANDIT")) && Ecart3.Size2D() < 5.0
					&& FMath::Abs(FRotator::NormalizeAxis(V->GetActorRotation().Yaw - Occupees[I].Repere.Rotator().Yaw)) < 2.0);
				const int32 NbPeintures = HotPointHabillage::Peintures(V->GetNomCarrosserie()).Num();
				Test->TestTrue(*FString::Printf(TEXT("Serveur : %s, peinture tirée parmi les siennes (%d / %d), pas de version préparée"), *V->GetNomCarrosserie(),
					V->GetHabillage().Couleur, NbPeintures), V->GetHabillage().Couleur < NbPeintures && !V->GetHabillage().EstPreparee());
			}
			Test->TestEqual(TEXT("Serveur : 6 voitures rares toutes différentes"), Noms.Num(), 6);
			Test->TestEqual(TEXT("Serveur : les 3 familles servies (2 voitures chacune)"), Familles.Num(), 3);
			Passer(EPhase::VuPartout, Maintenant);
			return false;
		}
		case EPhase::VuPartout:
		{
			const TArray<AHotPointVoiture*> Voitures = SH->GetVoitures();
			for (UWorld* W : Clients)
			{
				if (!HotPointTC1Rares::MemesVoitures(Voitures, W, true, Ecart))
				{
					return false;
				}
			}
			Test->AddInfo(FString::Printf(TEXT("Les 2 invités voient les 6 voitures rares du serveur, détaillées, mêmes peintures (%.1f s)"), Maintenant - DebutPhase));
			SH->ServeurRetirer();
			Test->TestEqual(TEXT("Serveur : retirées"), SH->GetVoitures().Num(), 0);
			Passer(EPhase::Retirees, Maintenant);
			return false;
		}
		case EPhase::Retirees:
		{
			for (UWorld* W : Clients)
			{
				if (HotPointTC1Rares::Rares(W).Num() > 0)
				{
					Ecart = TEXT("des voitures rares restent chez un invité");
					return false;
				}
			}
			Test->AddInfo(TEXT("Retirées chez le serveur, elles ont disparu chez les 2 invités"));
			return true;
		}
		default:
			return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, VuPartout, Retirees };

	void Passer(EPhase P, double Maintenant)
	{
		Phase = P;
		DebutPhase = Maintenant;
	}

	FAutomationTestBase* Test = nullptr;
	EPhase Phase = EPhase::Attente;
	double DebutPhase = FPlatformTime::Seconds();
	FString Ecart;
};

/** Serveur dédié + 1 client : le serveur pose, sans rien monter ; le client les voit détaillées */
class FHotPointTC1RaresDedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1RaresDedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 120.0)
		{
			Test->AddError(FString::Printf(TEXT("Délai dépassé (serveur dédié) : %s"), *Ecart));
			return true;
		}
		const TArray<UWorld*> Serveurs = HotPointTC1Rares::Mondes(NM_DedicatedServer);
		const TArray<UWorld*> Clients = HotPointTC1Rares::Mondes(NM_Client);
		if (Serveurs.Num() == 0 || Clients.Num() == 0)
		{
			return false;
		}
		UHotPointVoituresRares* SS = UHotPointVoituresRares::Get(Serveurs[0]);
		if (!SS)
		{
			return false;
		}
		if (!SS->EstPose())
		{
			const APlayerController* PC = Clients[0]->GetFirstPlayerController();
			if (!PC || !PC->GetPawn())
			{
				return false;
			}
			const TArray<FHotPointPlaceRare> Places = HotPointTC1Rares::PlacesAutour(Serveurs[0], PC->GetPawn()->GetActorLocation(), 3, 3);
			Test->TestTrue(TEXT("Serveur dédié : 3 voitures rares posées"), SS->ServeurPoser(Places, 3, 321) && SS->GetVoitures().Num() == 3);
			return false;
		}
		const TArray<AHotPointVoiture*> Voitures = SS->GetVoitures();
		if (!HotPointTC1Rares::MemesVoitures(Voitures, Clients[0], true, Ecart))
		{
			return false;
		}
		int32 Montees = 0;
		for (const AHotPointVoiture* V : Voitures)
		{
			Montees += V->GetVisuel3D() ? 1 : 0;
		}
		Test->TestEqual(TEXT("Serveur dédié : aucune voiture détaillée montée (ni maillage, ni texture)"), Montees, 0);
		Test->AddInfo(TEXT("Client : les 3 voitures rares du serveur dédié, détaillées, mêmes peintures"));
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	FString Ecart;
};

/** L_VilleNeuve au début d'une partie (seul) : la pose au départ, les places, le sol */
class FHotPointTC1RaresVille : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1RaresVille(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - Debut > 300.0)
		{
			Test->AddError(TEXT("Délai dépassé (L_VilleNeuve)"));
			return true;
		}
		const TArray<UWorld*> Seuls = HotPointTC1Rares::Mondes(NM_Standalone);
		UWorld* W = Seuls.Num() ? Seuls[0] : nullptr;
		UHotPointVoituresRares* S = UHotPointVoituresRares::Get(W);
		if (!W || !S || !W->HasBegunPlay())
		{
			return false;
		}
		if (Pose == 0.0)
		{
			if (!Test->TestTrue(TEXT("Ville : les voitures rares sont posées seules au début de la partie"), S->EstPose()))
			{
				return true;
			}
			Pose = Maintenant;
			return false;
		}
		if (Maintenant - Pose < 6.0)
		{
			return false;   // le temps de se poser sur le sol
		}
		const FHotPointReglagesRares Reglages = HotPointVoituresRares::LireReglages();
		const TArray<AHotPointVoiture*> Voitures = S->GetVoitures();
		const TArray<FHotPointPlaceRare>& Occupees = S->GetPlacesOccupees();
		Test->TestEqual(TEXT("Ville : autant de voitures rares que le réglage"), Voitures.Num(), Reglages.NombreParPartie);
		TSet<FString> Familles, Noms;
		for (int32 I = 0; I < Voitures.Num() && I < Occupees.Num(); ++I)
		{
			const AHotPointVoiture* V = Voitures[I];
			const FHotPointPlaceRare& P = Occupees[I];
			Familles.Add(P.Famille);
			Noms.Add(V->GetNomVoiture());
			const FVector Lieu = V->GetActorLocation();
			const FVector Place = P.Repere.GetLocation();
			FVector SolSous = FVector(0.0, 0.0, -1e9);
			const bool bSol = HotPointTC1Rares::Sol(W, Lieu, SolSous, V);
			Test->AddInfo(FString::Printf(TEXT("%s (%s) sur %s (%s) : écart %.0f cm, hauteur %.0f cm au-dessus de la place, sol %.0f cm de la place, haut %.2f"),
				*V->GetNomCarrosserie(), *V->GetNomVoiture(), *P.Nom.ToString(), *P.Famille, (Lieu - Place).Size2D(), Lieu.Z - Place.Z, SolSous.Z - Place.Z,
				V->GetActorUpVector().Z));
			Test->TestTrue(*FString::Printf(TEXT("Ville : %s reste sur sa place %s (moins de 1,5 m), à l'endroit, ni enfoncée ni sur un objet"), *V->GetNomCarrosserie(), *P.Nom.ToString()),
				P.Nom.ToString().StartsWith(Reglages.TypePlace) && (Lieu - Place).Size2D() < 150.0 && Lieu.Z > Place.Z - 30.0 && Lieu.Z < Place.Z + 300.0
				&& V->GetActorUpVector().Z > 0.9 && bSol && FMath::Abs(SolSous.Z - Place.Z) < 50.0);
			Test->TestTrue(*FString::Printf(TEXT("Ville : %s garée (à voler) et détaillée"), *V->GetNomCarrosserie()), V->bGaree && V->GetVisuel3D() != nullptr);
		}
		TSet<FString> FamillesCarte;
		for (const FHotPointPlaceRare& Place : HotPointVoituresRares::PlacesVilleNeuve(Reglages.TypePlace))
		{
			FamillesCarte.Add(Place.Famille);
		}
		Test->TestEqual(TEXT("Ville : toutes les familles de lieux servies (une d'abord, puis une deuxième)"), Familles.Num(), FMath::Min(Reglages.NombreParPartie, FamillesCarte.Num()));
		Test->TestEqual(TEXT("Ville : toutes différentes"), Noms.Num(), Voitures.Num());
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	double Pose = 0.0;
};

namespace HotPointTC1Rares
{
	/** Ouvre la carte, met le mode de jeu, lance la partie (Mode, Clients), le scénario, puis remet tout */
	static bool Lancer(FAutomationTestBase* Test, const TCHAR* Carte, EPlayNetMode Mode, int32 Clients, IAutomationLatentCommand* Scenario, int32 PoseVoulue)
	{
		HotPointHabillage::Recharger();
		UWorld* Ouverte = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		const bool bDejaOuverte = Ouverte && Ouverte->GetOutermost()->GetName() == Carte;
		if (!bDejaOuverte && !Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			delete Scenario;
			return false;
		}
		FAssetCompilingManager::Get().FinishAllCompilation();
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
		{
			delete Scenario;
			return false;
		}
		IConsoleVariable* Pose = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.VoituresRares"));
		if (!Test->TestNotNull(TEXT("Variable HotPoint.VoituresRares"), Pose))
		{
			delete Scenario;
			return false;
		}
		const int32 PoseAvant = Pose->GetInt();
		Pose->Set(PoseVoulue, ECVF_SetByCode);
		const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
		ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(Mode);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(Clients);
		Reglages->bLaunchSeparateServer = false;
		FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
		Emulation.bIsNetworkEmulationEnabled = Mode != PIE_Standalone;
		Emulation.EmulationTarget = NetworkEmulationTarget::Client;
		Emulation.CurrentProfile = TEXT("Custom");
		Emulation.OutPackets.MinLatency = 50;
		Emulation.OutPackets.MaxLatency = 50;
		Emulation.OutPackets.PacketLossPercentage = 1;
		Emulation.InPackets.MinLatency = 50;
		Emulation.InPackets.MaxLatency = 50;
		Emulation.InPackets.PacketLossPercentage = 1;
		Reglages->AddToRoot();
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointRaresTempsReel());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointRaresRemettre(ReglagesCarte, ModeAvant, PoseAvant));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1RaresReseauTest, "HotPoint.TC1.RaresReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1RaresReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTC1Rares::Lancer(this, HotPointTC1Rares::CarteProto, PIE_ListenServer, 3, new FHotPointTC1RaresReseau(this), 1);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1RaresServeurDedieTest, "HotPoint.TC1.RaresServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1RaresServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointTC1Rares::Lancer(this, HotPointTC1Rares::CarteProto, PIE_Client, 1, new FHotPointTC1RaresDedie(this), 1);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1RaresVilleTest, "HotPoint.TC1.RaresVille", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1RaresVilleTest::RunTest(const FString& Parameters)
{
	// la vraie pose du début de partie (2 : même pendant les essais automatiques), seul
	return HotPointTC1Rares::Lancer(this, HotPointTC1Rares::CarteVille, PIE_Standalone, 1, new FHotPointTC1RaresVille(this), 2);
}

#endif
