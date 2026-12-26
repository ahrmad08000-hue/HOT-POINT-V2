// Tests automatiques de TP1 (personnalisation des joueurs), tâche 3 : le choix gardé par le serveur, les pièces construites chez
// les clients (fiche TASKS/TP1-personnages-bandits.md ; méthode, vérification 5).
//   HotPoint.TP1.Reseau       : hôte (serveur d'écoute) + 2 invités, 50 ms de retard par sens et 1 % de pertes chez les invités ;
//                               l'invité 1 choisit, l'hôte et l'invité 2 doivent le voir (chemin du serveur et chemin du réseau)
//   HotPoint.TP1.ServeurDedie : serveur dédié simulé + 1 client : le serveur ne construit aucune pièce, le client si
// Carte : /Game/Maps/L_Quartier_Proto avec le mode de jeu du prototype (remis après, sans enregistrer), comme HotPoint.T05a.Reseau.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Personnages/HotPointAssemblage.h"
#include "Personnages/HotPointPersonnagesDonnees.h"

namespace HotPointTP1Reseau
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");

	/** Le monde de jeu de l'éditeur qui a ce mode réseau (nul s'il n'existe pas encore) */
	static UWorld* MondeDuMode(ENetMode Mode)
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType == EWorldType::PIE && W && W->GetNetMode() == Mode)
			{
				return W;
			}
		}
		return nullptr;
	}

	/** L'état du joueur local de ce monde, et celui de l'autre joueur */
	static void EtatsDuMonde(UWorld* W, APlayerState*& Local, APlayerState*& Autre)
	{
		Local = nullptr;
		Autre = nullptr;
		const AGameStateBase* Jeu = W ? W->GetGameState() : nullptr;
		APlayerController* PCLocal = W ? W->GetFirstPlayerController() : nullptr;
		if (!Jeu)
		{
			return;
		}
		for (APlayerState* Etat : Jeu->PlayerArray)
		{
			if (!Etat || Etat->IsABot())
			{
				continue;
			}
			if (PCLocal && PCLocal->IsLocalController() && PCLocal->PlayerState == Etat)
			{
				Local = Etat;
			}
			else
			{
				Autre = Etat;
			}
		}
	}

	/** Les pièces du personnage sont-elles celles de l'apparence (maillages, peau, corpulence) ? Sinon Ecart dit ce qui manque */
	static bool PiecesConformes(const ACharacter* Personnage, const FHotPointApparence& Apparence, FString& Ecart)
	{
		if (!Personnage)
		{
			Ecart = TEXT("pas de personnage");
			return false;
		}
		TMap<FString, int32> Attendus;
		TSet<FString> MaillagesDePeau;
		for (const FHotPointLignePiece& Ligne : HotPointPersonnages::PiecesDe(Apparence))
		{
			const FString Chemin = FSoftObjectPath(Ligne.maillage).ToString();
			Attendus.FindOrAdd(Chemin)++;
			if (Ligne.peau == 1)
			{
				MaillagesDePeau.Add(Chemin);
			}
		}
		TArray<USkeletalMeshComponent*> Pieces = HotPointAssemblage::Pieces(Personnage);
		TMap<FString, int32> Trouves;
		const FVector4f Peau = HotPointAssemblage::ValeursPeau(Apparence.Peau);
		// T36 : les barrettes du grade ne sont pas une pièce de la tenue (leur essai : HotPoint.Barrettes)
		Pieces.RemoveAll([](const USkeletalMeshComponent* Piece) { return Piece->ComponentHasTag(TEXT("HotPoint.Barrettes")); });
		for (const USkeletalMeshComponent* Piece : Pieces)
		{
			const FString Chemin = Piece->GetSkeletalMeshAsset() ? FSoftObjectPath(Piece->GetSkeletalMeshAsset()).ToString() : FString();
			Trouves.FindOrAdd(Chemin)++;
			if (!Piece->IsVisible())
			{
				Ecart = FString::Printf(TEXT("pièce cachée : %s"), *Chemin);
				return false;
			}
			if (Piece->LeaderPoseComponent.Get() != Personnage->GetMesh())
			{
				Ecart = FString::Printf(TEXT("pièce sans meneur : %s"), *Chemin);
				return false;
			}
			if (Piece->ComponentHasTag(HotPointAssemblage::EtiquettePoils()))
			{
				UMaterialInstanceDynamic* Dynamique = Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(0));
				const FLinearColor Pointe = HotPointAssemblage::ValeursCheveux(Apparence.CouleurCheveux);
				if (!Dynamique || !Dynamique->K2_GetVectorParameterValue(TEXT("TipColor")).Equals(Pointe, 1e-4f))
				{
					Ecart = FString::Printf(TEXT("couleur de cheveux fausse sur %s"), *Chemin);
					return false;
				}
			}
			if (MaillagesDePeau.Contains(Chemin))
			{
				const TArray<float>& Donnees = Piece->GetCustomPrimitiveData().Data;
				const bool bPeau = Donnees.Num() >= 4 && FMath::IsNearlyEqual(Donnees[0], Peau.X, 1e-4f) && FMath::IsNearlyEqual(Donnees[1], Peau.Y, 1e-4f)
					&& FMath::IsNearlyEqual(Donnees[2], Peau.Z, 1e-4f) && FMath::IsNearlyEqual(Donnees[3], Peau.W, 1e-4f);
				if (!bPeau)
				{
					Ecart = FString::Printf(TEXT("teinte de peau fausse sur %s"), *Chemin);
					return false;
				}
			}
		}
		bool bMemes = Attendus.Num() == Trouves.Num();
		for (const TPair<FString, int32>& Paire : Attendus)
		{
			const int32* N = Trouves.Find(Paire.Key);
			bMemes = bMemes && N && *N == Paire.Value;
		}
		if (!bMemes)
		{
			Ecart = FString::Printf(TEXT("%d pièce(s) attendue(s), %d trouvée(s)"), HotPointPersonnages::PiecesDe(Apparence).Num(), Pieces.Num());
			return false;
		}
		float Mince = 0.f;
		float Fort = 0.f;
		HotPointPersonnages::PoidsMorphs(Apparence.Corpulence, Mince, Fort);
		const USkeletalMeshComponent* Meneur = Personnage->GetMesh();
		if (!FMath::IsNearlyEqual(Meneur->GetMorphTarget(HotPointPersonnages::NomMorphMince()), Mince, 1e-3f)
			|| !FMath::IsNearlyEqual(Meneur->GetMorphTarget(HotPointPersonnages::NomMorphFort()), Fort, 1e-3f))
		{
			Ecart = TEXT("poids des morphs de corpulence faux");
			return false;
		}
		if (Pieces.Num() > 0 && Meneur->IsVisible())
		{
			Ecart = TEXT("le mannequin meneur est encore dessiné");
			return false;
		}
		if (!Meneur->GetSkeletalMeshAsset() || Meneur->GetSkeletalMeshAsset()->GetName() != TEXT("SKM_Manny_Simple"))
		{
			Ecart = TEXT("le meneur n'est pas Manny (proportions des packs)");
			return false;
		}
		Ecart.Reset();
		return true;
	}

	/** Les mondes des clients (invités), dans l'ordre */
	static TArray<UWorld*> MondesClients()
	{
		TArray<UWorld*> Mondes;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType == EWorldType::PIE && W && W->GetNetMode() == NM_Client)
			{
				Mondes.Add(W);
			}
		}
		return Mondes;
	}

	static APlayerState* EtatLocal(UWorld* W)
	{
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? PC->PlayerState : nullptr;
	}

	/** L'état du joueur qui a ce numéro, dans ce monde (sa copie chez un client) */
	static APlayerState* EtatParId(UWorld* W, int32 Id)
	{
		const AGameStateBase* Jeu = W ? W->GetGameState() : nullptr;
		if (Jeu)
		{
			for (APlayerState* Etat : Jeu->PlayerArray)
			{
				if (Etat && Etat->GetPlayerId() == Id)
				{
					return Etat;
				}
			}
		}
		return nullptr;
	}

	/** Une tenue du camp, autre que celle-ci */
	static FName AutreTenue(const TCHAR* Camp, FName Sauf)
	{
		for (const FHotPointLigneTenue& Tenue : HotPointPersonnages::ToutesLesTenues())
		{
			if (Tenue.camp == Camp && Tenue.Nom != Sauf)
			{
				return Tenue.Nom;
			}
		}
		return NAME_None;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTP1TempsReel);
bool FHotPointTP1TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTP1RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTP1RemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

/** Le scénario à 2 joueurs : défaut, refus, choix, deuxième choix refusé, réapparition, dépossession, changement de camp */
class FHotPointTP1Reseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointTP1Reseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual ~FHotPointTP1Reseau() override
	{
		if (UHotPointApparenceEtat* C = CompIc.Get())
		{
			C->OnRefus.Remove(PoigneeRefus);
		}
	}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		const double Limite = Phase == EPhase::Attente ? 120.0 : 30.0;
		if (Maintenant - DebutPhase > Limite && Phase != EPhase::Fin)
		{
			return Echouer(FString::Printf(TEXT("Délai dépassé (%.0f s) à la phase %d : %s"), Limite, static_cast<int32>(Phase), *DernierEcart));
		}
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::Inconnue: return Refuser(Maintenant, TEXT("TENUE_QUI_N_EXISTE_PAS"), 1, EPhase::Uniforme);
		case EPhase::Uniforme: return Refuser(Maintenant, HotPointTP1Reseau::AutreTenue(TEXT("Police"), NAME_None), 2, EPhase::Choix);
		case EPhase::Choix: return Choisir(Maintenant);
		case EPhase::Deuxieme: return RefuserDeuxieme(Maintenant);
		case EPhase::Reapparition: return Reapparaitre(Maintenant);
		case EPhase::Possession: return Reposseder(Maintenant);
		case EPhase::Camp: return ChangerDeCamp(Maintenant);
		case EPhase::Fin:
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, Inconnue, Uniforme, Choix, Deuxieme, Reapparition, Possession, Camp, Fin };

	bool Echouer(const FString& Message)
	{
		Test->AddError(Message);
		Phase = EPhase::Fin;
		return true;
	}

	void Passer(EPhase Nouvelle, double Maintenant)
	{
		Phase = Nouvelle;
		DebutPhase = Maintenant;
		bEnvoye = false;
	}

	/** Le personnage de l'invité vu par l'hôte (serveur d'écoute, qui dessine) */
	ACharacter* InviteVuParHote() const
	{
		const APlayerState* Etat = EtatIs.Get();
		return Etat ? Cast<ACharacter>(Etat->GetPawn()) : nullptr;
	}

	/** Le personnage de l'invité vu par le 2e invité : le chemin du réseau (réplication, OnRep), pas celui du serveur */
	ACharacter* InviteVuParAutre() const
	{
		const APlayerState* Etat = EtatI2.Get();
		return Etat ? Cast<ACharacter>(Etat->GetPawn()) : nullptr;
	}

	/** Les pièces de l'invité sont-elles celles-ci, chez l'hôte ET chez le 2e invité ? */
	bool VuPartout(const FHotPointApparence& Apparence, FString& Ecart) const
	{
		FString EcartHote;
		FString EcartAutre;
		const bool bHote = HotPointTP1Reseau::PiecesConformes(InviteVuParHote(), Apparence, EcartHote);
		const bool bAutre = HotPointTP1Reseau::PiecesConformes(InviteVuParAutre(), Apparence, EcartAutre);
		Ecart = FString::Printf(TEXT("chez l'hôte : %s ; chez le 2e invité : %s"), bHote ? TEXT("bon") : *EcartHote, bAutre ? TEXT("bon") : *EcartAutre);
		return bHote && bAutre;
	}

	bool Preparer(double Maintenant)
	{
		// hôte + 2 invités : l'invité 1 choisit ; l'hôte (serveur) et l'invité 2 (client) doivent le voir
		UWorld* MH = HotPointTP1Reseau::MondeDuMode(NM_ListenServer);
		const TArray<UWorld*> Clients = HotPointTP1Reseau::MondesClients();
		if (!MH || Clients.Num() < 2)
		{
			return false;
		}
		APlayerState* Hs = HotPointTP1Reseau::EtatLocal(MH);
		APlayerState* Ic = HotPointTP1Reseau::EtatLocal(Clients[0]);
		if (!Hs || !Ic)
		{
			return false;
		}
		APlayerState* Is = HotPointTP1Reseau::EtatParId(MH, Ic->GetPlayerId());
		APlayerState* Hc = HotPointTP1Reseau::EtatParId(Clients[0], Hs->GetPlayerId());
		APlayerState* I2 = HotPointTP1Reseau::EtatParId(Clients[1], Ic->GetPlayerId());
		UHotPointApparenceEtat* CHs = UHotPointApparenceEtat::De(Hs);
		UHotPointApparenceEtat* CIs = UHotPointApparenceEtat::De(Is);
		UHotPointApparenceEtat* CIc = UHotPointApparenceEtat::De(Ic);
		UHotPointApparenceEtat* CHc = UHotPointApparenceEtat::De(Hc);
		if (!CHs || !CIs || !CIc || !CHc || !I2 || !UHotPointApparenceEtat::De(I2) || !Is->GetPawn() || !Hc->GetPawn() || !I2->GetPawn())
		{
			return false;
		}
		// l'invité n'a rien choisi : l'hôte et l'invité 2 le voient avec la tenue par défaut des bandits ; l'invité voit l'hôte de même
		const FHotPointApparence Defaut = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit);
		FString Ecart;
		if (!HotPointTP1Reseau::PiecesConformes(Cast<ACharacter>(Is->GetPawn()), Defaut, Ecart)
			|| !HotPointTP1Reseau::PiecesConformes(Cast<ACharacter>(I2->GetPawn()), Defaut, Ecart)
			|| !HotPointTP1Reseau::PiecesConformes(Cast<ACharacter>(Hc->GetPawn()), Defaut, Ecart))
		{
			DernierEcart = Ecart;
			return false; // pas encore construit : on attend (délai de la phase)
		}
		EtatIs = Is;
		EtatI2 = I2;
		CompHs = CHs;
		CompIs = CIs;
		CompIc = CIc;
		PCIs = Cast<APlayerController>(Is->GetOwner());
		Test->TestFalse(TEXT("Au départ, l'invité n'a pas encore choisi"), CIs->EstChoisie());
		Test->TestEqual(TEXT("Au départ, l'invité a la tenue par défaut des bandits (vue par le serveur)"), CIs->GetApparence(), Defaut);
		Test->AddInfo(TEXT("Composant d'apparence sur l'état de chaque joueur, chez l'hôte et chez l'invité ; tenue par défaut construite des deux côtés"));

		// le serveur refuse lui-même une tenue inconnue et l'uniforme pour un bandit (chemin serveur, sans réseau)
		FString Raison;
		FHotPointApparence Mauvais = Defaut;
		Mauvais.Tenue = TEXT("TENUE_QUI_N_EXISTE_PAS");
		Test->TestFalse(TEXT("Serveur : tenue inconnue refusée"), CHs->ServeurAppliquer(Mauvais, Raison));
		Mauvais.Tenue = HotPointTP1Reseau::AutreTenue(TEXT("Police"), NAME_None);
		Test->TestFalse(TEXT("Serveur : uniforme refusé à un bandit"), CHs->ServeurAppliquer(Mauvais, Raison));
		Test->TestFalse(TEXT("Serveur : après deux refus, l'hôte n'a toujours pas choisi"), CHs->EstChoisie());

		PoigneeRefus = CIc->OnRefus.AddLambda([this](const FString&) { ++NombreRefus; });
		Passer(EPhase::Inconnue, Maintenant);
		return false;
	}

	/** L'invité demande une tenue interdite par le réseau : le refus revient chez lui, rien ne change */
	bool Refuser(double Maintenant, FName Tenue, int32 RefusAttendus, EPhase Suivante)
	{
		UHotPointApparenceEtat* CIc = CompIc.Get();
		UHotPointApparenceEtat* CIs = CompIs.Get();
		if (!CIc || !CIs)
		{
			return Echouer(TEXT("Un composant d'apparence a disparu"));
		}
		if (!bEnvoye)
		{
			FHotPointApparence Demande = CIc->GetApparence();
			Demande.Tenue = Tenue;
			CIc->ServeurChoisir(Demande);
			bEnvoye = true;
			return false;
		}
		if (NombreRefus < RefusAttendus)
		{
			return false;
		}
		Test->TestFalse(FString::Printf(TEXT("Tenue %s demandée par l'invité : refus reçu (« %s »)"), *Tenue.ToString(), *CIc->GetDernierRefus()), CIc->GetDernierRefus().IsEmpty());
		Test->TestFalse(FString::Printf(TEXT("Tenue %s : l'invité n'a toujours pas choisi"), *Tenue.ToString()), CIs->EstChoisie());
		Passer(Suivante, Maintenant);
		return false;
	}

	bool Choisir(double Maintenant)
	{
		UHotPointApparenceEtat* CIc = CompIc.Get();
		UHotPointApparenceEtat* CIs = CompIs.Get();
		if (!bEnvoye)
		{
			Choix.Tenue = HotPointTP1Reseau::AutreTenue(TEXT("Bandit"), HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit).Tenue);
			if (Choix.Tenue.IsNone())
			{
				Choix.Tenue = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit).Tenue;
			}
			Choix.Peau = 5;
			Choix.Corpulence = 230;
			// cheveux longs, barbe courte, couleur n° 4 : cachés par la cagoule, mais visibles en policier (casquette : barbe seule)
			const TArray<FName> Coupes = HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementCheveux());
			const TArray<FName> Barbes = HotPointPersonnages::PiecesDeLEmplacement(HotPointPersonnages::EmplacementBarbe());
			Choix.Cheveux = Coupes.Num() > 2 ? Coupes[2] : NAME_None;
			Choix.Barbe = Barbes.Num() > 0 ? Barbes[0] : NAME_None;
			Choix.CouleurCheveux = 4;
			CIc->ServeurChoisir(Choix);
			bEnvoye = true;
			return false;
		}
		FString Ecart;
		if (!CIs->EstChoisie() || CIc->GetApparence() != Choix || !VuPartout(Choix, Ecart))
		{
			DernierEcart = Ecart;
			return false;
		}
		Test->TestEqual(TEXT("Choix de l'invité (tenue, peau 5, corpulence 230) rangé par le serveur"), CIs->GetApparence(), Choix);
		Test->AddInfo(TEXT("L'hôte et le 2e invité voient l'invité avec ses pièces, sa teinte, sa corpulence et ses cheveux"));
		Test->TestTrue(TEXT("L'invité a reçu son propre choix"), CIc->GetApparence() == Choix);
		Passer(EPhase::Deuxieme, Maintenant);
		return false;
	}

	bool RefuserDeuxieme(double Maintenant)
	{
		UHotPointApparenceEtat* CIc = CompIc.Get();
		UHotPointApparenceEtat* CIs = CompIs.Get();
		if (!bEnvoye)
		{
			FHotPointApparence Autre = Choix;
			Autre.Peau = 1;
			Autre.Corpulence = 10;
			CIc->ServeurChoisir(Autre);
			bEnvoye = true;
			return false;
		}
		if (NombreRefus < 3)
		{
			return false;
		}
		Test->TestEqual(TEXT("Un deuxième choix est refusé : l'apparence ne change pas"), CIs->GetApparence(), Choix);
		Passer(EPhase::Reapparition, Maintenant);
		return false;
	}

	bool Reapparaitre(double Maintenant)
	{
		APlayerController* PC = PCIs.Get();
		if (!PC)
		{
			return Echouer(TEXT("Contrôleur de l'invité introuvable sur le serveur"));
		}
		if (!bEnvoye)
		{
			AncienPion = PC->GetPawn();
			if (APawn* Pion = PC->GetPawn())
			{
				PC->UnPossess();
				Pion->Destroy();
			}
			if (AGameModeBase* Mode = PC->GetWorld()->GetAuthGameMode())
			{
				Mode->RestartPlayer(PC);
			}
			bEnvoye = true;
			return false;
		}
		ACharacter* Nouveau = InviteVuParHote();
		FString Ecart;
		if (!Nouveau || Nouveau == AncienPion.Get() || !VuPartout(Choix, Ecart))
		{
			DernierEcart = Ecart;
			return false;
		}
		Test->AddInfo(TEXT("Réapparition : le nouveau personnage de l'invité a ses pièces (vu par l'hôte et par le 2e invité)"));
		Passer(EPhase::Possession, Maintenant);
		return false;
	}

	bool Reposseder(double Maintenant)
	{
		APlayerController* PC = PCIs.Get();
		ACharacter* Personnage = InviteVuParHote();
		if (!bEnvoye)
		{
			if (!PC || !Personnage)
			{
				return Echouer(TEXT("Invité ou personnage introuvable avant la dépossession"));
			}
			Garde = Personnage;
			PC->UnPossess();   // comme monter en voiture : le personnage n'est plus le pion du joueur
			PC->Possess(Personnage);
			bEnvoye = true;
			DebutAttente = Maintenant;
			return false;
		}
		if (Maintenant - DebutAttente < 1.0)
		{
			return false;
		}
		FString Ecart;
		Test->TestTrue(FString::Printf(TEXT("Dépossession puis possession (comme un passage en voiture) : pièces gardées (%s)"), *Ecart),
			HotPointTP1Reseau::PiecesConformes(Garde.Get(), Choix, Ecart));
		Passer(EPhase::Camp, Maintenant);
		return false;
	}

	bool ChangerDeCamp(double Maintenant)
	{
		AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(EtatIs.Get());
		UHotPointApparenceEtat* CIs = CompIs.Get();
		if (!Etat || !CIs)
		{
			return Echouer(TEXT("État de l'invité introuvable pour le changement de camp"));
		}
		const FHotPointApparence DefautPolice = HotPointPersonnages::ParDefaut(EHotPointEquipe::Police);
		if (!bEnvoye)
		{
			Etat->ServeurDefinirEquipe(EHotPointEquipe::Police);
			bEnvoye = true;
			return false;
		}
		FString Ecart;
		if (CIs->GetApparence().Tenue != DefautPolice.Tenue || !VuPartout(CIs->GetApparence(), Ecart))
		{
			DernierEcart = Ecart;
			return false;
		}
		Test->TestEqual(TEXT("Devenu policier : tenue par défaut de la police"), CIs->GetApparence().Tenue, DefautPolice.Tenue);
		Test->TestEqual(TEXT("… même peau"), CIs->GetApparence().Peau, Choix.Peau);
		Test->TestEqual(TEXT("… même corpulence"), CIs->GetApparence().Corpulence, Choix.Corpulence);
		Etat->ServeurDefinirEquipe(EHotPointEquipe::Bandit);
		Passer(EPhase::Fin, Maintenant);
		return true;
	}

	FAutomationTestBase* Test = nullptr;
	EPhase Phase = EPhase::Attente;
	double DebutPhase = FPlatformTime::Seconds();
	double DebutAttente = 0.0;
	bool bEnvoye = false;
	int32 NombreRefus = 0;
	FString DernierEcart;
	FDelegateHandle PoigneeRefus;
	FHotPointApparence Choix;
	TWeakObjectPtr<APlayerState> EtatIs;
	TWeakObjectPtr<APlayerState> EtatI2;
	TWeakObjectPtr<APlayerController> PCIs;
	TWeakObjectPtr<UHotPointApparenceEtat> CompHs;
	TWeakObjectPtr<UHotPointApparenceEtat> CompIs;
	TWeakObjectPtr<UHotPointApparenceEtat> CompIc;
	TWeakObjectPtr<APawn> AncienPion;
	TWeakObjectPtr<ACharacter> Garde;
};

/** Serveur dédié simulé : le serveur garde l'apparence mais ne construit rien ; le client construit */
class FHotPointTP1Dedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointTP1Dedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 60.0)
		{
			Test->AddError(TEXT("Serveur dédié : partie pas prête ou pièces jamais construites chez le client après 60 s"));
			return true;
		}
		UWorld* MS = HotPointTP1Reseau::MondeDuMode(NM_DedicatedServer);
		UWorld* MC = HotPointTP1Reseau::MondeDuMode(NM_Client);
		APlayerState* Local = nullptr;
		APlayerState* Autre = nullptr;
		HotPointTP1Reseau::EtatsDuMonde(MC, Local, Autre);
		ACharacter* Pion = Local ? Cast<ACharacter>(Local->GetPawn()) : nullptr;
		if (!MS || !Pion || HotPointAssemblage::Pieces(Pion).Num() == 0)
		{
			return false;
		}
		int32 PiecesServeur = 0;
		int32 Composants = 0;
		int32 MeneursManny = 0;
		for (TActorIterator<ACharacter> It(MS); It; ++It)
		{
			PiecesServeur += HotPointAssemblage::Pieces(*It).Num();
			if (UHotPointApparenceEtat::De(*It))
			{
				++Composants;
				const USkeletalMesh* Maillage = It->GetMesh() ? It->GetMesh()->GetSkeletalMeshAsset() : nullptr;
				MeneursManny += (Maillage && Maillage->GetName() == TEXT("SKM_Manny_Simple")) ? 1 : 0;
			}
		}
		Test->TestEqual(TEXT("Serveur dédié : le corps meneur des joueurs est Manny (même zone de tir que chez les clients)"), MeneursManny, Composants);
		Test->TestEqual(TEXT("Serveur dédié : aucune pièce construite"), PiecesServeur, 0);
		Test->TestTrue(TEXT("Serveur dédié : l'apparence du joueur y est gardée"), Composants > 0);
		Test->TestTrue(TEXT("Client : son personnage a ses pièces"), HotPointAssemblage::Pieces(Pion).Num() > 0);
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
};

namespace HotPointTP1Reseau
{
	/** Ouvre la carte, met le mode de jeu du prototype et lance la partie (mode réseau donné) ; faux si la carte ne s'ouvre pas */
	static bool Lancer(FAutomationTestBase* Test, EPlayNetMode Mode, int32 Clients, IAutomationLatentCommand* Scenario)
	{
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
		Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;

		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1TempsReel());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTP1RemettreMode(ReglagesCarte, ModeAvant));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1ReseauTest, "HotPoint.TP1.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1ReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTP1Reseau::Lancer(this, PIE_ListenServer, 3, new FHotPointTP1Reseau(this));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTP1ServeurDedieTest, "HotPoint.TP1.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTP1ServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointTP1Reseau::Lancer(this, PIE_Client, 1, new FHotPointTP1Dedie(this));
}

#endif
