// Essais automatiques des gestes autour des voitures (fiche TC1 E21, S2, 12/11) :
//   HotPoint.TC1.GestesDonnees      : Data/GestesVoiture.csv et Data/GestesVoiture_Reglages.csv ; chaque geste a son animation reciblée sur
//                                     Manny (/Game/Animations/Reciblees/CIA), une cadence et un début justes ; seule « monter » a une doublure,
//                                     mesurée ; un geste inconnu est refusé
//   HotPoint.TC1.GestesReseau       : hôte + 2 invités (50 ms, 1 % de pertes) : forcer une voiture garée (geste en boucle chez tous), un
//                                     invité qui demande un geste est refusé, monter (doublure à la portière chez tous, puis effacée),
//                                     descendre, sortir un conducteur (jamais un coéquipier ; un policier sort le bandit sans prendre le
//                                     volant ; un bandit sort le policier et prend le volant : vol de voiture)
//   HotPoint.TC1.GestesServeurDedie : serveur dédié + 1 client : le serveur décide sans rien jouer (ni montage, ni doublure), le client joue

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "GameFramework/Actor.h"   // les en-têtes du plugin DVKPresentation déclarent un acteur sans inclure son en-tête
#include "Animation/AnimSequenceBase.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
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
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointTypes.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Habillage/HotPointGestesVoiture.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTC1Gestes
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static const TCHAR* Voiture = TEXT("car_046");   // Volute Boucle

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

	/** La copie, dans ce monde, d'un acteur du serveur : le plus proche de sa position (à 1 m près) */
	template <typename T>
	static T* Copie(UWorld* W, const T* Serveur)
	{
		T* Meilleur = nullptr;
		double Distance = 100.0;
		for (TActorIterator<T> It(W); W && Serveur && It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Serveur->GetActorLocation());
			if (D < Distance)
			{
				Distance = D;
				Meilleur = *It;
			}
		}
		return Meilleur;
	}

	/** Le geste montré par la copie de ce personnage dans ce monde (Aucun si rien) ; bMontage : un montage joue */
	static EHotPointGesteVoiture Montre(UWorld* W, const AHotPointPersonnage* Serveur, bool* bMontage = nullptr, AActor** Doublure = nullptr)
	{
		const AHotPointPersonnage* C = Copie(W, Serveur);
		const UHotPointGestesVoiture* G = UHotPointGestesVoiture::De(C);
		if (bMontage)
		{
			*bMontage = G && G->JoueUnMontage();
		}
		if (Doublure)
		{
			*Doublure = G ? G->GetDoublure() : nullptr;
		}
		return G ? G->GetGesteAffiche() : EHotPointGesteVoiture::Aucun;
	}

	/** Une voiture garée posée sur le sol devant ce point */
	static AHotPointVoiture* PoserGaree(UWorld* W, const FVector& Devant)
	{
		FVector Sol = Devant - FVector(0.0, 0.0, 90.0);
		FHitResult Impact;
		if (W->LineTraceSingleByChannel(Impact, Devant + FVector(0.0, 0.0, 300.0), Devant - FVector(0.0, 0.0, 2000.0), ECC_Visibility,
			FCollisionQueryParams(TEXT("GestesVoiture"), false)))
		{
			Sol = Impact.ImpactPoint;
		}
		const FTransform Ou(FRotator::ZeroRotator, Sol + FVector(0.0, 0.0, 60.0));
		AHotPointVoiture* V = W->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Ou, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (V)
		{
			V->bGaree = true;
			V->TypeVoiture = TEXT("CIVILE_SPORT");
			V->FinishSpawning(Ou);
			V->ChoisirVoiture(Voiture);
		}
		return V;
	}

	static void Equipe(AActor* Personnage, EHotPointEquipe E)
	{
		if (AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Personnage))
		{
			Etat->ServeurDefinirEquipe(E);
		}
	}
}

// =================================================================================================================================
// HotPoint.TC1.GestesDonnees
// =================================================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1GestesDonneesTest, "HotPoint.TC1.GestesDonnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1GestesDonneesTest::RunTest(const FString& Parameters)
{
	HotPointGestesVoiture::Recharger();
	FString Texte, Erreur;
	TMap<FName, FHotPointLigneGesteVoiture> Gestes;
	const bool bLus = FFileHelper::LoadFileToString(Texte, *HotPointGestesVoiture::CheminGestes()) && HotPointGestesVoiture::LireGestesTexte(Texte, Gestes, Erreur);
	TestTrue(*FString::Printf(TEXT("Data/GestesVoiture.csv se lit (%s)"), *Erreur), bLus);
	FHotPointReglagesGestesVoiture R;
	const bool bRegles = FFileHelper::LoadFileToString(Texte, *HotPointGestesVoiture::CheminReglages()) && HotPointGestesVoiture::LireReglagesTexte(Texte, R, Erreur);
	TestTrue(*FString::Printf(TEXT("Data/GestesVoiture_Reglages.csv se lit (%s)"), *Erreur), bRegles);
	TestTrue(TEXT("Règles : sortir un conducteur en 0,5 à 5 s, voiture arrêtée sous 11 km/h"), R.DureeSortirS >= 0.5f && R.DureeSortirS <= 5.f && R.VitesseArretCmS > 0.f && R.VitesseArretCmS <= 300.f);
	TMap<FName, FHotPointLigneGesteVoiture> Faux;
	TestFalse(TEXT("Un geste inconnu est refusé"), HotPointGestesVoiture::LireGestesTexte(TEXT("Name,animation,cadence,debut_s,fin_s,boucle,fondu_s,doublure,")
		TEXT("bassin_debut_x,bassin_debut_y,bassin_debut_z,bassin_fin_x,bassin_fin_y,bassin_fin_z\nSAUTER,/Game/X.X,1,0,0,0,0.1,0,0,0,0,0,0,0\n"), Faux, Erreur));

	const USkeletalMesh* Manny = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	const USkeleton* Squelette = Manny ? Manny->GetSkeleton() : nullptr;
	TestNotNull(TEXT("Squelette de Manny"), Squelette);
	for (const EHotPointGesteVoiture G : { EHotPointGesteVoiture::Monter, EHotPointGesteVoiture::Descendre, EHotPointGesteVoiture::Forcer,
		EHotPointGesteVoiture::OuvrirDeForce, EHotPointGesteVoiture::EtreSorti })
	{
		const FString Nom = HotPointGestesVoiture::NomDuGeste(G).ToString();
		for (const bool bDroite : { false, true })
		{
			const FHotPointLigneGesteVoiture* L = Gestes.Find(FName(*(bDroite ? Nom + TEXT("_DROITE") : Nom)));
			if (!L)
			{
				TestTrue(*FString::Printf(TEXT("%s : présent"), *Nom), bDroite);   // le côté droit est facultatif
				continue;
			}
			const UAnimSequenceBase* Anim = Cast<UAnimSequenceBase>(L->Animation.TryLoad());
			if (!TestNotNull(*FString::Printf(TEXT("%s : animation reciblée %s"), *L->Nom.ToString(), *L->Animation.ToString()), Anim))
			{
				continue;
			}
			const float Longueur = Anim->GetPlayLength();
			TestTrue(*FString::Printf(TEXT("%s : sur le squelette de Manny"), *L->Nom.ToString()), Squelette && Anim->GetSkeleton() == Squelette);
			TestTrue(*FString::Printf(TEXT("%s : cadence de 0,25 à 4, début et fin dans l'animation (%.2f s)"), *L->Nom.ToString(), Longueur),
				L->Cadence >= 0.25f && L->Cadence <= 4.f && L->DebutS < Longueur && L->FinS <= Longueur + 0.01f && (L->FinS <= 0.f || L->FinS > L->DebutS));
			TestTrue(*FString::Printf(TEXT("%s : doublure seulement pour monter"), *L->Nom.ToString()), L->bDoublure == (G == EHotPointGesteVoiture::Monter));
			if (L->bDoublure)
			{
				TestTrue(*FString::Printf(TEXT("%s : bassin mesuré, entrée de plus de 20 cm"), *L->Nom.ToString()), (L->BassinFin - L->BassinDebut).Size2D() > 20.0);
			}
			TestTrue(*FString::Printf(TEXT("%s : en boucle seulement pour forcer et ouvrir de force"), *L->Nom.ToString()),
				L->bBoucle == (G == EHotPointGesteVoiture::Forcer || G == EHotPointGesteVoiture::OuvrirDeForce));
		}
	}
	return true;
}

// =================================================================================================================================
// Les parties dans l'éditeur
// =================================================================================================================================

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointGestesTempsReel);
bool FHotPointGestesTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointGestesRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointGestesRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

/** Hôte (policier) + 2 invités (le premier : bandit) */
class FHotPointTC1GestesReseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1GestesReseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - DebutPhase > (Phase == 0 ? 120.0 : 20.0))
		{
			Test->AddError(FString::Printf(TEXT("Délai dépassé à la phase %d : %s"), Phase, *Ecart));
			return true;
		}
		const TArray<UWorld*> Hotes = HotPointTC1Gestes::Mondes(NM_ListenServer);
		const TArray<UWorld*> Clients = HotPointTC1Gestes::Mondes(NM_Client);
		if (Hotes.Num() == 0 || Clients.Num() < 2)
		{
			return false;
		}
		UWorld* MH = Hotes[0];
		using namespace HotPointTC1Gestes;
		auto ChezTous = [&](const AHotPointPersonnage* P, EHotPointGesteVoiture Voulu, bool bMontage, bool bDoublure) -> bool
		{
			TArray<UWorld*> Tous = Clients;
			Tous.Add(MH);
			for (UWorld* W : Tous)
			{
				bool bM = false;
				AActor* D = nullptr;
				const EHotPointGesteVoiture G = Montre(W, P, &bM, &D);
				if (G != Voulu || (bMontage && !bM) || (bDoublure && !D))
				{
					Ecart = FString::Printf(TEXT("%s : geste %d (voulu %d), montage %d, doublure %d"), W == MH ? TEXT("hôte") : TEXT("invité"),
						static_cast<int32>(G), static_cast<int32>(Voulu), bM ? 1 : 0, D ? 1 : 0);
					return false;
				}
			}
			return true;
		};
		switch (Phase)
		{
		case 0:
		{
			APlayerController* PCH = MH->GetFirstPlayerController();
			if (!PCH || !PCH->GetPawn() || !MH->GetGameState() || MH->GetGameState()->PlayerArray.Num() < 3)
			{
				return false;
			}
			for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
			{
				AHotPointPersonnage* P = Cast<AHotPointPersonnage>(It->Get() ? It->Get()->GetPawn() : nullptr);
				if (P && It->Get() != PCH && !Bandit.IsValid())
				{
					Bandit = P;
				}
				else if (P && It->Get() != PCH && Bandit.Get() != P)
				{
					Complice = P;
				}
			}
			Policier = Cast<AHotPointPersonnage>(PCH->GetPawn());
			if (!Bandit.IsValid() || !Policier.IsValid())
			{
				return false;
			}
			if (DebutEquipes == 0.0)
			{
				// changer d'équipe refait l'habillage du corps (et son instance d'animation, qui perd un montage en cours) : on attend qu'il soit fini
				Equipe(Policier.Get(), EHotPointEquipe::Police);
				Equipe(Bandit.Get(), EHotPointEquipe::Bandit);
				Equipe(Complice.Get(), EHotPointEquipe::Bandit);   // le 3e joueur : un autre bandit (le coéquipier du conducteur)
				DebutEquipes = Maintenant;
				return false;
			}
			if (Maintenant - DebutEquipes < 4.0)
			{
				return false;
			}
			V = PoserGaree(MH, Bandit->GetActorLocation() + Bandit->GetActorForwardVector() * 450.0);
			if (!Test->TestNotNull(TEXT("Serveur : voiture garée posée"), V.Get()))
			{
				return true;
			}
			HotPointGestesVoiture::ServeurDebutMaintien(V.Get(), Bandit.Get());
			const UHotPointGestesVoiture* G = UHotPointGestesVoiture::De(Bandit.Get());
			Test->TestTrue(TEXT("Serveur : E maintenu sur une voiture garée : « forcer », composant ajouté au personnage"),
				G && G->GetEtat().Geste == EHotPointGesteVoiture::Forcer);
			Passer(1, Maintenant);
			return false;
		}
		case 1:   // forcer, vu de tous ; un invité qui demande un geste est refusé
		{
			if (!ChezTous(Bandit.Get(), EHotPointGesteVoiture::Forcer, true, false))
			{
				return false;
			}
			for (UWorld* W : Clients)
			{
				AHotPointPersonnage* C = Copie(W, Bandit.Get());
				UHotPointGestesVoiture* G = UHotPointGestesVoiture::De(C);
				const uint8 Avant = G ? G->GetEtat().Numero : 0;
				if (G)
				{
					G->ServeurJouer(EHotPointGesteVoiture::Monter, Copie(W, V.Get()));
					G->ServeurArreter();
				}
				Test->TestTrue(TEXT("Invité : demander ou arrêter un geste est refusé (le serveur décide)"), G && G->GetEtat().Numero == Avant
					&& G->GetEtat().Geste == EHotPointGesteVoiture::Forcer);
			}
			Test->AddInfo(TEXT("Forcer : le geste en boucle chez l'hôte et les 2 invités"));
			HotPointGestesVoiture::ServeurFinMaintien(V.Get(), Bandit.Get(), true);
			Test->TestTrue(TEXT("Serveur : le bandit monte (vol)"), Bandit->MonterDans(V.Get()));
			Passer(2, Maintenant);
			return false;
		}
		case 2:   // monter : la doublure à la portière chez tous
		{
			if (!ChezTous(Bandit.Get(), EHotPointGesteVoiture::Monter, false, true))
			{
				return false;
			}
			for (UWorld* W : Clients)
			{
				AActor* D = nullptr;
				Montre(W, Bandit.Get(), nullptr, &D);
				const AHotPointVoiture* VC = Copie(W, V.Get());
				Test->TestTrue(*FString::Printf(TEXT("Invité : la doublure est accrochée à la voiture, près d'elle (%.0f cm)"), D && VC ? FVector::Dist(D->GetActorLocation(), VC->GetActorLocation()) : -1.0),
					D && VC && D->GetAttachParentActor() == VC && FVector::Dist(D->GetActorLocation(), VC->GetActorLocation()) < 400.0);
			}
			Test->AddInfo(TEXT("Monter : la doublure chez l'hôte et les 2 invités"));
			Passer(3, Maintenant);
			return false;
		}
		case 3:   // la doublure s'efface à la fin du geste
		{
			if (!ChezTous(Bandit.Get(), EHotPointGesteVoiture::Aucun, false, false))
			{
				return false;
			}
			Test->AddInfo(FString::Printf(TEXT("Monter : doublure effacée partout au bout de %.1f s"), Maintenant - DebutPhase));
			Bandit->QuitterVoiture();
			Passer(4, Maintenant);
			return false;
		}
		case 4:   // descendre
		{
			if (!ChezTous(Bandit.Get(), EHotPointGesteVoiture::Descendre, true, false))
			{
				return false;
			}
			Test->AddInfo(TEXT("Descendre : le geste chez l'hôte et les 2 invités"));
			// sortir un conducteur : le bandit au volant, le policier dehors
			Test->TestTrue(TEXT("Serveur : le bandit remonte"), Bandit->MonterDans(V.Get()));
			FString Raison;
			Test->TestFalse(TEXT("Règle : jamais sortir un coéquipier (un autre bandit)"), Complice.IsValid() && HotPointGestesVoiture::PeutSortirConducteur(V.Get(), Complice.Get(), &Raison));
			Test->TestTrue(*FString::Printf(TEXT("Règle : un policier peut sortir le bandit d'une voiture arrêtée (%s)"), *Raison),
				HotPointGestesVoiture::PeutSortirConducteur(V.Get(), Policier.Get(), &Raison));
			Test->TestFalse(TEXT("Règle : le conducteur ne se sort pas lui-même"), HotPointGestesVoiture::PeutSortirConducteur(V.Get(), Bandit.Get()));
			HotPointGestesVoiture::ServeurDebutMaintien(V.Get(), Policier.Get());
			Test->TestTrue(TEXT("Serveur : E maintenu contre la portière : « ouvrir de force »"),
				UHotPointGestesVoiture::De(Policier.Get()) && UHotPointGestesVoiture::De(Policier.Get())->GetEtat().Geste == EHotPointGesteVoiture::OuvrirDeForce);
			Passer(5, Maintenant);
			return false;
		}
		case 5:
		{
			if (!ChezTous(Policier.Get(), EHotPointGesteVoiture::OuvrirDeForce, true, false))
			{
				return false;
			}
			HotPointGestesVoiture::ServeurFinMaintien(V.Get(), Policier.Get(), true);
			Test->TestTrue(TEXT("Serveur : le policier sort le bandit"), HotPointGestesVoiture::ServeurSortirConducteur(V.Get(), Policier.Get()));
			Test->TestTrue(TEXT("Serveur : le bandit est dehors, le policier n'a pas pris le volant"), !Bandit->EstEnVoiture() && !Policier->EstEnVoiture() && !V->GetConducteur());
			Passer(6, Maintenant);
			return false;
		}
		case 6:   // être sorti
		{
			if (!ChezTous(Bandit.Get(), EHotPointGesteVoiture::EtreSorti, true, false))
			{
				return false;
			}
			Test->AddInfo(TEXT("Être sorti : le geste chez l'hôte et les 2 invités"));
			// le bandit sort le policier et prend le volant (vol)
			int32 Volees = 0;
			const FDelegateHandle Poignee = V->OnVolee.AddLambda([&Volees](AHotPointVoiture*, AHotPointPersonnage*) { ++Volees; });
			Test->TestTrue(TEXT("Serveur : le policier monte"), Policier->MonterDans(V.Get()));
			Test->TestTrue(TEXT("Serveur : le bandit sort le policier"), HotPointGestesVoiture::ServeurSortirConducteur(V.Get(), Bandit.Get()));
			Test->TestTrue(TEXT("Serveur : le bandit a pris le volant, le policier est dehors, la voiture est volée"),
				Bandit->EstEnVoiture() && V->GetConducteur() == Bandit.Get() && !Policier->EstEnVoiture() && Volees == 1);
			V->OnVolee.Remove(Poignee);
			Passer(7, Maintenant);
			return false;
		}
		case 7:
		{
			if (!ChezTous(Policier.Get(), EHotPointGesteVoiture::EtreSorti, true, false))
			{
				return false;
			}
			Test->AddInfo(TEXT("Sortir un conducteur : vu de tous, dans les deux sens"));
			return true;
		}
		default:
			return true;
		}
	}

private:
	void Passer(int32 P, double Maintenant)
	{
		Phase = P;
		DebutPhase = Maintenant;
	}

	FAutomationTestBase* Test = nullptr;
	int32 Phase = 0;
	double DebutPhase = FPlatformTime::Seconds();
	FString Ecart;
	double DebutEquipes = 0.0;
	TWeakObjectPtr<AHotPointPersonnage> Complice;
	TWeakObjectPtr<AHotPointPersonnage> Bandit;
	TWeakObjectPtr<AHotPointPersonnage> Policier;
	TWeakObjectPtr<AHotPointVoiture> V;
};

/** Serveur dédié + 1 client */
class FHotPointTC1GestesDedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1GestesDedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 120.0)
		{
			Test->AddError(TEXT("Délai dépassé (serveur dédié)"));
			return true;
		}
		const TArray<UWorld*> Serveurs = HotPointTC1Gestes::Mondes(NM_DedicatedServer);
		const TArray<UWorld*> Clients = HotPointTC1Gestes::Mondes(NM_Client);
		if (Serveurs.Num() == 0 || Clients.Num() == 0)
		{
			return false;
		}
		UWorld* MS = Serveurs[0];
		if (!P.IsValid())
		{
			for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
			{
				P = Cast<AHotPointPersonnage>(It->Get() ? It->Get()->GetPawn() : nullptr);
				if (P.IsValid())
				{
					break;
				}
			}
			if (!P.IsValid())
			{
				return false;
			}
			V = HotPointTC1Gestes::PoserGaree(MS, P->GetActorLocation() + P->GetActorForwardVector() * 450.0);
			HotPointGestesVoiture::ServeurDebutMaintien(V.Get(), P.Get());
			return false;
		}
		bool bMontage = false;
		if (HotPointTC1Gestes::Montre(Clients[0], P.Get(), &bMontage) != EHotPointGesteVoiture::Forcer || !bMontage)
		{
			return false;
		}
		const UHotPointGestesVoiture* G = UHotPointGestesVoiture::De(P.Get());
		Test->TestTrue(TEXT("Serveur dédié : il décide (« forcer ») sans rien jouer"), G && G->GetEtat().Geste == EHotPointGesteVoiture::Forcer
			&& G->GetGesteAffiche() == EHotPointGesteVoiture::Aucun && !G->JoueUnMontage());
		Test->TestTrue(TEXT("Serveur dédié : le joueur monte"), P->MonterDans(V.Get()));
		int32 Doublures = 0;
		for (TActorIterator<AHotPointDoublureGeste> It(MS); It; ++It)
		{
			++Doublures;
		}
		Test->TestEqual(TEXT("Serveur dédié : aucune doublure"), Doublures, 0);
		Test->AddInfo(TEXT("Client : « forcer » joué ; serveur dédié : rien de joué"));
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	TWeakObjectPtr<AHotPointPersonnage> P;
	TWeakObjectPtr<AHotPointVoiture> V;
};

namespace HotPointTC1Gestes
{
	static bool Lancer(FAutomationTestBase* Test, EPlayNetMode Mode, int32 Clients, IAutomationLatentCommand* Scenario)
	{
		HotPointGestesVoiture::Recharger();
		if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			delete Scenario;
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
		{
			delete Scenario;
			return false;
		}
		const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
		ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(Mode);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(Clients);
		Reglages->bLaunchSeparateServer = false;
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
		Reglages->AddToRoot();
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointGestesTempsReel());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointGestesRemettreMode(ReglagesCarte, ModeAvant));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1GestesReseauTest, "HotPoint.TC1.GestesReseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1GestesReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTC1Gestes::Lancer(this, PIE_ListenServer, 3, new FHotPointTC1GestesReseau(this));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1GestesServeurDedieTest, "HotPoint.TC1.GestesServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1GestesServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointTC1Gestes::Lancer(this, PIE_Client, 1, new FHotPointTC1GestesDedie(this));
}

#endif
