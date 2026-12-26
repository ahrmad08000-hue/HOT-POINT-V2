// T36 : les grades de police (fiche TASKS/T36-grades.md) : règles et boutique ; puis serveur dédié + 2 clients, 100 ms et 1 % de pertes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/Material.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HotPoint.h"
#include "Partie/HotPointPartie.h"
#include "PlayInEditorDataTypes.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJoueurFPS.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesCarnet.h"
#include "Piste/HotPointDossiers.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointTraces.h"
#include "Carriere/HotPointCarriere.h"
#include "Player/HotPointATerrePack.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Components/SkeletalMeshComponent.h"
#include "Equipement/HotPointArmure.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Player/HotPointMains.h"
#include "Police/HotPointCommissariat.h"
#include "Police/HotPointForcesDonnees.h"
#include "Police/HotPointProcedure.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "Prison/HotPointArrestation.h"
#include "Sens/HotPointSens.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "UI/HotPointTextes.h"

namespace HotPointT36
{
	class FCommande : public IAutomationLatentCommand
	{
	public:
		FCommande(FAutomationTestBase* InTest, TWeakObjectPtr<AWorldSettings> InReglages, TSubclassOf<AGameModeBase> InMode)
			: Test(InTest), Reglages(InReglages), ModeAvant(InMode) {}

		virtual bool Update() override
		{
			const bool bFini = Avancer();
			if (bFini && Reglages.IsValid()) { Reglages->DefaultGameMode = ModeAvant; }
			return bFini;
		}

	private:
		bool Avancer()
		{
			if (FPlatformTime::Seconds() - Debut > 170.0)
			{
				Test->AddError(FString::Printf(TEXT("étape %d : trop long"), Etape));
				return true;
			}
			if (Etape == 0)
			{
				if (!Trouver()) { return false; }
				UHotPointPartie* P = UHotPointPartie::Get(Serveur.Get());
				P->ServeurAllerA(300.f);
				Camp(P, VoleurS.Get(), EHotPointEquipe::Bandit);
				Camp(P, PolicierS.Get(), EHotPointEquipe::Police);
				for (UWorld* W : { Serveur.Get(), VoleurC->GetWorld(), PolicierC->GetWorld() }) { PoserDalle(W); }
				Placer(VoleurS.Get(), 0.f);
				Placer(PolicierS.Get(), 5000.f);
				Passer();
				return false;
			}
			if (!VoleurS.IsValid() || !VoleurC.IsValid() || !PolicierS.IsValid() || !PolicierC.IsValid()) { Test->AddError(TEXT("un des joueurs a disparu")); return true; }
			const double Depuis = FPlatformTime::Seconds() - DebutEtape;
			UHotPointProcedure* PS = UHotPointProcedure::De(PolicierS.Get());
			UHotPointProcedure* PC = UHotPointProcedure::De(PolicierC.Get());
			UHotPointProcedure* VS = UHotPointProcedure::De(VoleurS.Get());
			UHotPointProcedure* VC = UHotPointProcedure::De(VoleurC.Get());
			UHotPointCarriere* Carriere = UHotPointCarriere::De(PolicierS.Get());
			UHotPointArrestation* Arr = VoleurS->FindComponentByClass<UHotPointArrestation>();
			AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(VoleurS.Get());
			if (!PS || !PC || !VS || !VC || !Carriere || !Arr || !Etat) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas de procédure")), true) : false; }
			UHotPointSalon* Salon = UHotPointSalon::De(PolicierS->GetPlayerState());
			UHotPointCarriere* ChezLui = UHotPointCarriere::De(PolicierC->GetPlayerState());
			UHotPointSens* SensC = UHotPointSens::De(PolicierC.Get());
			UHotPointMains* MainsC = UHotPointMains::De(PolicierC.Get());
			UHotPointSac* Sac = UHotPointSac::De(PolicierS.Get());
			if (!Salon || !ChezLui || !SensC || !MainsC || !Sac) { return Depuis > 15.0 ? (Test->AddError(TEXT("pas de salon, de carrière, de sens, de mains ou de sac")), true) : false; }
			switch (Etape)
			{
			case 1:
				if (Depuis < 2.0) { return false; }
				Salon->ServeurDefinirNiveau(true, 1, false);
				if (UHotPointOuie* O = UHotPointOuie::Get(Serveur.Get())) { O->OnConstat.AddLambda([this](const FHotPointConstat&) { ++Constats; }); }
				Placer(PolicierS.Get(), 1000.f);
				Passer();
				return false;
			case 2:
				if (Depuis < 2.0) { return false; }
				Voir(ChezLui->GetGrade() == 1, TEXT("niveau 1 : Gardien, chez lui aussi"));
				SensC->DemanderObserver(Chez(PolicierC->GetWorld(), VoleurS.Get()));
				Passer();
				return false;
			case 3:
				if (Depuis < 2.5) { return false; }
				Voir(Constats == 0, TEXT("triche : un Gardien demande d'observer, le serveur refuse"));
				Salon->ServeurDefinirNiveau(true, 5, false);
				Passer();
				return false;
			case 4:
				// le niveau arrive par l'état du joueur, envoyé peu souvent : une perte de paquet peut prendre plus d'une seconde
				if (Depuis < 1.0 || (ChezLui->GetGrade() != 2 && Depuis < 5.0)) { return false; }
				Voir(ChezLui->GetGrade() == 2, TEXT("niveau 5 : Brigadier, il le sait chez lui"));
				Voir(Barrettes(Chez(VoleurC->GetWorld(), PolicierS.Get())) == TEXT("SKM_Barrettes_2 x1"), TEXT("le voleur voit ses barrettes : ") + Barrettes(Chez(VoleurC->GetWorld(), PolicierS.Get())));
				Voir(Barrettes(Chez(PolicierC->GetWorld(), VoleurS.Get())).IsEmpty(), TEXT("un voleur n'en porte pas"));
				SensC->DemanderObserver(Chez(PolicierC->GetWorld(), VoleurS.Get()));
				Passer();
				return false;
			case 5:
				if (Depuis < 2.5) { return false; }
				Voir(Constats == 1, TEXT("Brigadier : il observe"));
				Salon->ServeurDefinirNiveau(true, 1, false);
				Armoire = Serveur->SpawnActor<AHotPointArmoirePolice>(PolicierS->GetActorLocation() + FVector(0.f, 90.f, 0.f), FRotator::ZeroRotator);
				Armoire->DefinirMaillage(HotPointForcesDonnees::TrouverCommissariat(Ligne) ? Ligne.armoire_maillage : FString());
				Vider(Sac);
				Passer();
				return false;
			case 6:
			{
				if (Depuis < 1.5) { return false; }
				AHotPointArmoirePolice* ArmoireC = nullptr;
				for (TActorIterator<AHotPointArmoirePolice> It(PolicierC->GetWorld()); It; ++It) { ArmoireC = *It; }
				if (!ArmoireC) { return Depuis > 8.0 ? (Test->AddError(TEXT("l'armoire n'arrive pas chez lui")), true) : false; }
				const FHotPointInfoInteraction Info = ArmoireC->DonnerInfoInteraction(PolicierC.Get());
				Voir(Info.bDisponible && Info.Message.ToString().Contains(TEXT("Gardien")), TEXT("chez lui : ") + Info.Message.ToString());
				MainsC->ViserPourTest(ArmoireC);
				MainsC->Appuyer(false);
				Passer();
				return false;
			}
			case 7:
				if (Depuis < 1.0) { return false; }
				Voir(Armoire->GetNbReArmements() == 1 && Combien(Sac) == 0, TEXT("E sur l'armoire, Gardien : des munitions, aucun soin"));
				Voir(PC->Invite.StartsWith(TEXT("Armoire")), TEXT("il lit : ") + PC->Invite);
				Salon->ServeurDefinirNiveau(true, 5, false);
				if (UHotPointArmure* A = UHotPointArmure::De(PolicierS.Get())) { A->ServeurEquiperGilet(TEXT("GILET_SERVICE")); UHotPointArmure::ServeurAbsorber(PolicierS.Get(), 40.f); }
				MainsC->Lacher();
				MainsC->Appuyer(false);
				Passer();
				return false;
			case 8:
				if (Depuis < 1.0) { return false; }
				Soins = Combien(Sac);
				Voir(Soins > 0, FString::Printf(TEXT("Brigadier : l'armoire lui rend %d soin(s)"), Soins));
				Vider(Sac);
				Voir(Armoire->ServeurServir(PolicierS.Get()) == 0 && Combien(Sac) == 0, TEXT("triche : pas deux fois de suite (délai)"));
				if (const UHotPointArmure* A = UHotPointArmure::De(PolicierS.Get()))
				{
					const float Abime = A->GetArmure();
					Voir(Abime < A->GetArmureMax(), FString::Printf(TEXT("Brigadier : son gilet reste abîmé (%.0f sur %.0f)"), Abime, A->GetArmureMax()));
					Salon->ServeurDefinirNiveau(true, 10, false);
					AHotPointArmoirePolice* Autre = Serveur->SpawnActor<AHotPointArmoirePolice>(PolicierS->GetActorLocation() + FVector(0.f, -90.f, 0.f), FRotator::ZeroRotator); // sans le délai de la première
					Voir(Autre->ServeurServir(PolicierS.Get()) > 0 && A->GetArmure() >= A->GetArmureMax(), TEXT("Lieutenant : l'armoire lui rend un gilet neuf"));
					Autre->Destroy();
					Salon->ServeurDefinirNiveau(true, 5, false);
					Vider(Sac);
				}
				else { Test->AddError(TEXT("pas d'armure")); }
				Voir(!Etat->EstRecherche() && Armoire->ServeurServir(VoleurS.Get()) > 0 && Etat->EstRecherche(), TEXT("un voleur force l'armoire : des munitions, et le voilà recherché"));
				// un menotté près de lui
				Etat->ServeurDefinirRecherche(true);
				Placer(VoleurS.Get(), 880.f);
				Passer();
				return false;
			case 9:
				if (Depuis < 1.5) { return false; }
				Voir(Arr->ServeurPlaquer(PolicierS.Get(), 0.0) && Arr->ServeurMenotter(PolicierS.Get()), TEXT("menotté"));
				Voir(Refus().IsEmpty(), TEXT("Brigadier : il peut fouiller"));
				Carriere->ServeurNoterMerite(TEXT("RAPPORT_BAVURE"));
				Voir(Carriere->GetGrade() == 1 && Refus().Contains(TEXT("grade")), TEXT("rapport de bavure : Gardien, le serveur refuse la fouille"));
				Passer();
				return false;
			case 10:
				if (Depuis < 1.5) { return false; }
				Voir(Barrettes(Chez(VoleurC->GetWorld(), PolicierS.Get())) == TEXT("SKM_Barrettes_1 x1"), TEXT("après son rapport, le voleur lui voit une barrette de moins"));
				Voir(ChezLui->GetGrade() == 1 && UHotPointATerrePack::InviteDe(PolicierC.Get()).Contains(TEXT("suspendu")), TEXT("il lit pourquoi : ") + UHotPointATerrePack::InviteDe(PolicierC.Get()));
				Carriere->ServeurDebutPartie();
				Voir(Carriere->GetGrade() == 2 && Refus().IsEmpty(), TEXT("partie suivante : son grade revient"));
				return true;
			default:
				return true;
			}
		}

		FString Refus() const { return UHotPointATerrePack::VerifierFouille(UHotPointATerrePack::LireCasCorps(PolicierS.Get(), VoleurS.Get()), UHotPointATerrePack::LigneMenottes(), 1e6f); }
		static FString Barrettes(const AActor* A)
		{
			FString Nom;
			int32 N = 0;
			for (const USkeletalMeshComponent* C : TInlineComponentArray<USkeletalMeshComponent*>(A))
			{
				if (C->ComponentHasTag(TEXT("HotPoint.Barrettes"))) { Nom = GetNameSafe(C->GetSkeletalMeshAsset()); ++N; }
			}
			return N ? FString::Printf(TEXT("%s x%d"), *Nom, N) : FString();
		}
		static void Vider(UHotPointSac* Sac)
		{
			FHotPointContenuSac C = Sac->GetContenu();
			for (FHotPointCaseSac& X : C.Cases) { X = FHotPointCaseSac(); }
			Sac->ServeurDefinirContenu(C);
		}
		static int32 Combien(const UHotPointSac* Sac)
		{
			int32 N = 0;
			for (const FHotPointCaseSac& X : Sac->GetContenu().Cases) { N += X.EstVide() ? 0 : X.Quantite; }
			return N;
		}

		/** Sur la dalle d'essai (posée en l'air, dans chaque monde), à cette distance à l'est */
		static void Placer(APawn* P, float Est) { P->SetActorLocation(FVector(18000.f + Est, 8000.f, 20110.f), false, nullptr, ETeleportType::TeleportPhysics); }

		static void PoserDalle(UWorld* W)
		{
			AActor* A = W->SpawnActor<AActor>();
			UBoxComponent* B = NewObject<UBoxComponent>(A);
			B->SetMobility(EComponentMobility::Static);
			B->InitBoxExtent(FVector(10000.f, 1000.f, 50.f));
			B->SetCollisionProfileName(TEXT("BlockAll"));
			B->SetWorldLocation(FVector(21000.f, 8000.f, 19950.f));
			A->SetRootComponent(B);
			B->RegisterComponent();
		}

		static void Camp(UHotPointPartie* P, APawn* Pion, EHotPointEquipe E)
		{
			AHotPointEtatJoueur::De(Pion)->ServeurDefinirEquipe(E);
			P->ServeurDefinirCamp(Pion->GetPlayerState(), E);
		}

		void Voir(bool bVrai, const FString& Quoi) const
		{
			if (bVrai) { UE_LOG(LogHotPoint, Display, TEXT("T36 : vu : %s"), *Quoi); } else { Test->AddError(Quoi); }
		}

		void Passer()
		{
			++Etape;
			DebutEtape = FPlatformTime::Seconds();
		}

		static APawn* Chez(UWorld* W, const APawn* Lui)
		{
			const AGameStateBase* G = W->GetGameState();
			for (APlayerState* PS : G ? ToRawPtrTArrayUnsafe(G->PlayerArray) : TArray<APlayerState*>())
			{
				if (PS && Lui && Lui->GetPlayerState() && PS->GetPlayerId() == Lui->GetPlayerState()->GetPlayerId()) { return PS->GetPawn(); }
			}
			return nullptr;
		}

		bool Trouver()
		{
			TArray<UWorld*> Clients;
			for (const FWorldContext& C : GEngine->GetWorldContexts())
			{
				UWorld* W = C.World();
				if (C.WorldType != EWorldType::PIE || !W) { continue; }
				if (W->GetNetMode() == NM_DedicatedServer) { Serveur = W; }
				else if (W->GetNetMode() == NM_Client) { Clients.Add(W); }
			}
			if (!Serveur.IsValid() || Clients.Num() < 2) { return false; }
			const auto Pion = [](UWorld* W) { const APlayerController* PC = W->GetFirstPlayerController(); return PC ? Cast<AHotPointJoueurFPS>(PC->GetPawn()) : nullptr; };
			VoleurC = Pion(Clients[0]);
			PolicierC = Pion(Clients[1]);
			VoleurS = Chez(Serveur.Get(), VoleurC.Get());
			PolicierS = Chez(Serveur.Get(), PolicierC.Get());
			return VoleurS.IsValid() && PolicierS.IsValid() && AHotPointEtatJoueur::De(VoleurS.Get()) && AHotPointEtatJoueur::De(PolicierS.Get());
		}

		FAutomationTestBase* Test = nullptr;
		TWeakObjectPtr<AWorldSettings> Reglages;
		TSubclassOf<AGameModeBase> ModeAvant;
		int32 Etape = 0;
		int32 Constats = 0, Soins = 0;
		TWeakObjectPtr<AHotPointArmoirePolice> Armoire;
		FHotPointLigneCommissariat Ligne;
		double Debut = FPlatformTime::Seconds();
		double DebutEtape = 0.0;
		TWeakObjectPtr<UWorld> Serveur;
		TWeakObjectPtr<APawn> VoleurS, VoleurC, PolicierS, PolicierC;
	};
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT36Regles, FHotPointTR1Test, "HotPoint.T36.Regles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT36Regles::RunTest(const FString&)
{
	namespace T = HotPointCarriereTables;
	T::Recharger();
	TArray<FString> Erreurs;
	T::Verifier(Erreurs);
	for (const FString& E : Erreurs) { AddError(E); }
	const TPair<int32, int32> Attendus[] = { { 1, 1 }, { 4, 1 }, { 5, 2 }, { 9, 2 }, { 10, 3 }, { 15, 4 }, { 20, 5 }, { 25, 6 }, { 29, 6 }, { 30, 7 }, { 60, 7 } };
	// les barrettes des 7 grades : là, et d'une matière permise sur un maillage à os (sinon le jeu les dessine en gris uni)
	for (int32 G = 1; G <= 7; ++G)
	{
		const FString Nom = FString::Printf(TEXT("SKM_Barrettes_%d"), G);
		const USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Personnages/Grades/%s.%s"), *Nom, *Nom));
		if (!TestNotNull(*Nom, M)) { continue; }
		TestEqual(Nom + TEXT(" : tissu et or"), M->GetMaterials().Num(), 2);
		for (const FSkeletalMaterial& Matiere : M->GetMaterials())
		{
			const UMaterial* Base = Matiere.MaterialInterface ? Matiere.MaterialInterface->GetMaterial() : nullptr;
			TestTrue(Nom + TEXT(" : matière permise sur un maillage à os"), Base && Base->GetUsageByFlag(MATUSAGE_SkeletalMesh));
		}
	}
	for (const TPair<int32, int32>& A : Attendus) { TestEqual(FString::Printf(TEXT("niveau %d"), A.Key), T::NumeroGrade(A.Key), A.Value); }

	// chaque objet de grade vendu à la boutique y demande bien le premier niveau de son grade
	int32 Vus = 0;
	// le fichier et non HotPointBoutique::Articles() : les objets « bientôt » (pret = 0) n'y sont pas, et ce sont presque tous ceux des grades
	TArray<TMap<FString, FString>> Articles;
	HotPointUI::LireCsv(TEXT("Data/Boutique.csv"), Articles);
	for (const TMap<FString, FString>& A : Articles)
	{
		const int32 G = HotPointUI::Chaine(A, TEXT("camp")) == TEXT("VOLEUR") ? 0 : T::GradeQuiOuvre(FName(*HotPointUI::Chaine(A, TEXT("objet"))));
		if (G == 0) { continue; }
		int32 Min = 0;
		T::NomGrade(G, &Min);
		FHotPointArticle Article;
		Article.Objet = FName(*HotPointUI::Chaine(A, TEXT("objet")));
		Article.Niveau = FMath::RoundToInt(HotPointUI::Nombre(A, TEXT("niveau")));
		TestEqual(HotPointUI::Chaine(A, TEXT("Name")) + TEXT(" : le policier l'achète au premier niveau du grade"), Article.NiveauPour(true), Min);
		TestEqual(HotPointUI::Chaine(A, TEXT("Name")) + TEXT(" : rien ne change pour le voleur"), Article.NiveauPour(false), Article.Niveau);
		++Vus;
	}
	TestTrue(FString::Printf(TEXT("%d objets de grade à la boutique"), Vus), Vus >= 10);

	HotPointTR1::FMonde W(TEXT("T36_Essai"));
	UHotPointSalons* Salons = UHotPointSalons::Get(W.Monde);
	APlayerController* PC = W.Monde->SpawnActor<APlayerController>();
	AHotPointEtatJoueur* Flic = W.Monde->SpawnActor<AHotPointEtatJoueur>();
	Flic->SetOwner(PC);
	Flic->SetPlayerName(TEXT("T36EssaiPolicier"));
	PC->PlayerState = Flic;
	Flic->ServeurDefinirEquipe(EHotPointEquipe::Police);
	UHotPointSalon* S = Salons ? Salons->Assurer(Flic) : nullptr;
	UHotPointCarriere* C = UHotPointCarriere::De(Flic);
	if (!TestTrue(TEXT("salon et carrière"), S && C)) { return false; }
	FString Raison;
	S->ServeurDefinirNiveau(true, 1, false);
	C->ServeurDebutPartie();
	TestFalse(TEXT("Gardien : pas de fouille"), C->GradeOuvre(TEXT("FOUILLE"), &Raison));
	TestEqual(TEXT("la raison"), Raison, FString(TEXT("grade Brigadier requis (niveau 5)")));
	TestTrue(TEXT("ce qui n'a pas de grade est libre"), C->GradeOuvre(TEXT("PISTOLET")));
	TestTrue(TEXT("Gardien : les munitions de l'armoire"), C->GradeOuvre(TEXT("ARMOIRE_MUNITIONS")));
	C->ServeurNoterMerite(TEXT("RAPPORT_BAVURE"));
	TestEqual(TEXT("jamais sous Gardien"), C->GetGrade(), 1);
	TestFalse(TEXT("un Gardien n'a rien de suspendu"), C->GradeSuspendu());
	TestFalse(TEXT("achat refusé"), S->ServeurAcheter(TEXT("ARME_FUSIL_POMPE_P"), &Raison));
	TestTrue(TEXT("… avec le grade : ") + Raison, Raison.Contains(TEXT("Brigadier")) && Raison.Contains(TEXT("niveau 6")));
	S->ServeurDefinirNiveau(true, 15, false);
	TestTrue(TEXT("Capitaine : les grades du dessous restent ouverts"), C->GetGrade() == 4 && C->GradeOuvre(TEXT("FOUILLE")) && C->GradeOuvre(TEXT("ARMOIRE_OUTILS")) && !C->GradeOuvre(TEXT("SALLE_CAMERAS")));
	C->ServeurNoterMerite(TEXT("RAPPORT_BAVURE"));
	C->ServeurNoterMerite(TEXT("RAPPORT_BAVURE"));
	TestTrue(TEXT("deux rapports : Brigadier"), C->GetGrade() == 2 && !C->GradeOuvre(TEXT("ARMOIRE_OUTILS"), &Raison) && Raison.Contains(TEXT("suspendu")));
	C->ServeurDebutPartie();
	TestEqual(TEXT("partie suivante : Capitaine"), C->GetGrade(), 4);
	S->ServeurDefinirNiveau(true, 30, false);
	TestTrue(TEXT("Divisionnaire : tous les accès"), C->GradeOuvre(TEXT("SALLE_CAMERAS")) && C->NomRang(true) == TEXT("Divisionnaire"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT36Reseau, "HotPoint.T36.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT36Reseau::RunTest(const FString&)
{
	if (!TestTrue(TEXT("carte d'essai"), FEditorFileUtils::LoadMap(TEXT("/Game/Maps/L_Quartier_Proto"), false, false))) { return false; }
	UWorld* Editeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Carte = Editeur ? Editeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("réglages de la carte"), Carte)) { return false; }
	const TSubclassOf<AGameModeBase> ModeAvant = Carte->DefaultGameMode;
	Carte->DefaultGameMode = AHotPointModeFPS::StaticClass();

	ULevelEditorPlaySettings* Jeu = NewObject<ULevelEditorPlaySettings>();
	Jeu->SetPlayNetMode(PIE_Client); // serveur dédié
	Jeu->SetRunUnderOneProcess(true);
	Jeu->SetPlayNumberOfClients(2);
	Jeu->bLaunchSeparateServer = false;
	FLevelEditorPlayNetworkEmulationSettings& E = Jeu->NetworkEmulationSettings;
	E.bIsNetworkEmulationEnabled = true;
	E.EmulationTarget = NetworkEmulationTarget::Client;
	E.CurrentProfile = TEXT("Custom");
	E.OutPackets.MinLatency = E.OutPackets.MaxLatency = 50;
	E.InPackets.MinLatency = E.InPackets.MaxLatency = 50;
	E.OutPackets.PacketLossPercentage = E.InPackets.PacketLossPercentage = 1;
	Jeu->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Jeu;
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(HotPointT36::FCommande(this, Carte, ModeAvant));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
