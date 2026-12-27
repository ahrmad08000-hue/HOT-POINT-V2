// Le sous-système des sacs : voir HotPointSacs.h

#include "Sac/HotPointSacs.h"
#include "Acces/HotPointCles.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Player/HotPointActeur.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "HAL/FileManager.h"
#include "HotPoint.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointForces.h"
#include "Prison/HotPointPrison.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacAMain.h"
#include "Sac/HotPointSacTables.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Weapons/HotPointArmes.h"

namespace
{
	// Prison (S5) change son contrat le 11/11 : avant, la confirmation d'une arrestation passait par OnArrestationConfirmee (Bandit,
	// Policiers) ; ensuite, Prison appelle SaisirButin (Bandit, part saisie, 1) puis, au retour au QG, chaque TransferAuQG (ancien,
	// nouveau). Le sac se branche sur ce qui existe à la compilation : l'ordre des tours d'Unreal entre S5 et S6 n'importe pas.
	template <typename TPrison>
	FDelegateHandle SacsBrancherArrestation(TPrison& Prison, UHotPointSacs& Sacs)
	{
		if constexpr (requires (TPrison& P) { P.SaisirButin; P.TransferAuQG; })
		{
			Prison.SaisirButin = [](AActor* Bandit, float PartSaisie) -> int32
			{
				UHotPointSac* Sac = UHotPointSac::De(Bandit);
				return Sac ? Sac->ServeurArrestationConfirmee(PartSaisie) : 0;
			};
			Prison.TransferAuQG.Add([](AActor* /*Ancien*/, AActor* Nouveau)
			{
				if (UHotPointSac* Sac = UHotPointSac::De(Nouveau))
				{
					Sac->ServeurReprendreGarde();
				}
			});
			return FDelegateHandle();
		}
		else
		{
			return Prison.OnArrestationConfirmee.AddWeakLambda(&Sacs, [](AActor* Bandit, const TArray<AActor*>& /*Policiers*/)
			{
				// créateur, 15/11 (GD §8 point 4, §9) : tout ce qu'il porte est saisi, seule la poche sûre revient ; rien au sol
				if (UHotPointSac* Sac = UHotPointSac::De(Bandit))
				{
					Sac->ServeurArrestationConfirmee();
				}
			});
		}
	}

	/** « HotPoint.Blesses.DosesEssai 1 » (Prison) : une dose sans fin à chaque voleur, pour les essais */
	bool SacsDosesEssai(const AActor* Porteur)
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Blesses.DosesEssai"));
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(Porteur);
		return Var && Var->GetInt() != 0 && Etat && Etat->GetEquipe() == EHotPointEquipe::Bandit;
	}

	// Forces (S10) : OnArreteParMilitaires (Joueur, Militaire), puis au 2e tour de S10 (État du joueur, Joueur, Militaire) : le sac se
	// branche sur ce qui existe à la compilation, comme pour Prison
	template <typename TForces>
	FDelegateHandle SacsBrancherMilitaires(TForces& Forces, UHotPointSacs& Sacs)
	{
		if constexpr (requires (TForces& F, APlayerState* Etat, APawn* Pion) { F.OnArreteParMilitaires.Broadcast(Etat, Pion, Pion); })
		{
			return Forces.OnArreteParMilitaires.AddWeakLambda(&Sacs, [&Sacs](APlayerState* Etat, APawn* Joueur, APawn* Militaire)
			{
				Sacs.ServeurArreteParMilitaires(Etat, Joueur, Militaire);
			});
		}
		else
		{
			return Forces.OnArreteParMilitaires.AddWeakLambda(&Sacs, [&Sacs](APawn* Joueur, APawn* Militaire)
			{
				Sacs.ServeurArreteParMilitaires(nullptr, Joueur, Militaire);
			});
		}
	}

	template <typename TPrison>
	void SacsDebrancherArrestation(TPrison& Prison, FDelegateHandle Poignee)
	{
		if constexpr (requires (TPrison& P) { P.SaisirButin; P.TransferAuQG; })
		{
			// l'entrée de TransferAuQG reste (sans effet sans sac ; Prison disparaît avec le monde)
			Prison.SaisirButin = nullptr;
		}
		else
		{
			Prison.OnArrestationConfirmee.Remove(Poignee);
		}
	}
}

UHotPointSacs* UHotPointSacs::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointSacs>() : nullptr;
}

bool UHotPointSacs::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

bool UHotPointSacs::EstServeur() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_Client;
}

void UHotPointSacs::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (!EstServeur())
	{
		return;
	}
	// un sac sur chaque personnage joueur, déjà là ou à venir
	HApparu = Monde.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UHotPointSacs::SurActeurApparu));
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(&Monde))
	{
		HStatut = Canal->OnStatutRechercheChange.AddUObject(this, &UHotPointSacs::SurStatutRecherche);
	}
	// Prison (S5, 11/11) : la confirmation d'une arrestation (il a succombé) et les doses de relevage, rangées dans le sac
	if (UHotPointPrison* Prison = UHotPointPrison::Get(&Monde))
	{
		HConfirmation = SacsBrancherArrestation(*Prison, *this);
		// les doses du sac d'abord ; sans dose dans le sac, la commande d'essai de Prison reste valable (essais du créateur et de S5)
		Prison->CompterDoses = [](const AActor* Porteur)
		{
			const UHotPointSac* Sac = UHotPointSac::De(Porteur);
			const int32 Doses = Sac ? Sac->GetContenu().Combien(TEXT("DOSE_RELEVAGE")) : 0;
			return Doses > 0 ? Doses : (SacsDosesEssai(Porteur) ? 1 : 0);
		};
		Prison->ConsommerDose = [](AActor* Porteur)
		{
			UHotPointSac* Sac = UHotPointSac::De(Porteur);
			return (Sac && Sac->ServeurRetirer(TEXT("DOSE_RELEVAGE"), 1) == 1) || SacsDosesEssai(Porteur);
		};
	}
	// Forces (S10, 11/11) : arrêté par les militaires, butin et équipement saisis sauf la poche sûre (GD §1)
	if (UHotPointForces* Forces = UHotPointForces::Get(&Monde))
	{
		HMilitaires = SacsBrancherMilitaires(*Forces, *this);
	}
	for (TActorIterator<AHotPointPersonnage> It(&Monde); It; ++It)
	{
		Equiper(*It);
	}
	// la fouille remet son butin dans le sac du voleur (contrat du 06/11 : ce qui ne tient pas reste dans le point, « entamé »)
	if (UHotPointLieux* Lieux = UHotPointLieux::Get(&Monde))
	{
		Lieux->SetRemise([](APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste)
		{
			UHotPointSac* Sac = UHotPointSac::De(Bandit);
			for (const FHotPointObjetTire& Objet : Objets)
			{
				if (Objet.Categorie == TEXT("ARME") || Objet.Categorie == TEXT("MUNITIONS"))
				{
					// armes et munitions : aux armes du voleur (S8, 11/11 : emplacement libre ou posée à ses pieds, chargeur de réserve ;
					// munitions jusqu'au plafond de Munitions.csv) ; ce qu'il ne peut pas prendre reste dans le point
					const int32 NonPris = UHotPointArmes::ServeurRecevoirButin(Bandit, Objet.Categorie, Objet.Objet, Objet.Quantite);
					if (NonPris > 0)
					{
						FHotPointObjetTire Restant = Objet;
						Restant.Quantite = NonPris;
						Reste.Add(Restant);
					}
					continue;
				}
				if (!Sac)
				{
					continue;
				}
				if (Objet.Categorie == TEXT("PIECES"))
				{
					if (!Sac->AjouterArgent(Objet.Quantite, Objet.bChaud))
					{
						Reste.Add(Objet);
					}
					continue;
				}
				// T49 : un badge ou une clé trouvés vont au trousseau, pour le lieu qu'il fouille
				const AHotPointObjectif* Point = Cast<AHotPointObjectif>(HotPointActeur::CibleTenue(Bandit));
				const AHotPointLieu* Ici = Point ? Point->GetLieu() : nullptr;
				const FName Cle = HotPointCles::DuObjet(Objet.Objet, Ici ? Ici->GetPose().Ligne.type : NAME_None);
				if (!Cle.IsNone())
				{
					if (!Ici || !Sac->ServeurRecevoirCle(Cle, Ici->GetNomLieu())) { Reste.Add(Objet); }
					continue;
				}
				const int32 NonRange = Sac->RecevoirObjet(Objet.Objet, Objet.Quantite, -1);
				if (NonRange > 0)
				{
					FHotPointObjetTire Restant = Objet;
					Restant.Quantite = NonRange;
					Reste.Add(Restant);
				}
			}
		});
	}
}

void UHotPointSacs::Deinitialize()
{
	if (UWorld* Monde = GetWorld())
	{
		if (HApparu.IsValid())
		{
			Monde->RemoveOnActorSpawnedHandler(HApparu);
		}
	}
	HApparu.Reset();
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnStatutRechercheChange.Remove(HStatut);
	}
	HStatut.Reset();
	if (UHotPointPrison* Prison = UHotPointPrison::Get(this))
	{
		SacsDebrancherArrestation(*Prison, HConfirmation);
		Prison->CompterDoses = nullptr;
		Prison->ConsommerDose = nullptr;
	}
	HConfirmation.Reset();
	if (UHotPointForces* Forces = UHotPointForces::Get(this))
	{
		Forces->OnArreteParMilitaires.Remove(HMilitaires);
	}
	HMilitaires.Reset();
	Scelles.Reset();
	Gardes.Reset();
	Super::Deinitialize();
}

void UHotPointSacs::SurActeurApparu(AActor* Acteur)
{
	if (AHotPointPersonnage* Personnage = Cast<AHotPointPersonnage>(Acteur))
	{
		Equiper(Personnage);
	}
}

UHotPointSac* UHotPointSacs::Equiper(AHotPointPersonnage* Personnage)
{
	if (!Personnage || !EstServeur() || !Personnage->HasAuthority())
	{
		return nullptr;
	}
	if (UHotPointSac* Deja = UHotPointSac::De(Personnage))
	{
		return Deja;
	}
	UHotPointSac* Sac = NewObject<UHotPointSac>(Personnage, TEXT("SacHotPoint"));
	Sac->SetIsReplicated(true);
	Sac->RegisterComponent();
	Personnage->AddInstanceComponent(Sac);
	return Sac;
}

void UHotPointSacs::SurStatutRecherche(AActor* Joueur, bool bRecherche)
{
	// le statut tombe (chaleur revenue à 0) alors qu'il porte toujours un sac de butin visible : l'objet illégal le rend recherché
	// aussitôt (GD §8) ; même diffusion que l'arme sortie dehors (Weapons/HotPointArmes.cpp l.296-307)
	const UHotPointSac* Sac = UHotPointSac::De(Joueur);
	if (bRecherche || !Sac || Sac->GetTailleButin() == 0 || !EstServeur())
	{
		return;
	}
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->DiffuserObjetIllegalSorti(Joueur, TEXT("SAC_BUTIN"));
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::ObjetIllegalSorti;
		Crime.Auteur = Joueur;
		Crime.Lieu = Joueur->GetActorLocation();
		Canal->DiffuserCrime(Crime);
	}
}

void UHotPointSacs::GarderPourJoueur(const APlayerState* Joueur, FHotPointContenuSac Contenu)
{
	if (!Joueur || Contenu.EstVide() || !EstServeur())
	{
		return;
	}
	Contenu.NbEmplacements = Contenu.PlacesCles = MAX_int32;
	if (FHotPointContenuSac* Deja = Gardes.Find(Joueur))
	{
		Deja->Verser(Contenu);
	}
	else
	{
		Gardes.Add(Joueur, MoveTemp(Contenu));
	}
}

FHotPointContenuSac UHotPointSacs::ReprendrePourJoueur(const APlayerState* Joueur)
{
	FHotPointContenuSac Contenu;
	if (Joueur)
	{
		Gardes.RemoveAndCopyValue(Joueur, Contenu);
	}
	return Contenu;
}

void UHotPointSacs::ServeurArreteParMilitaires(const APlayerState* Etat, APawn* Joueur, const APawn* Militaire)
{
	if (!EstServeur())
	{
		return;
	}
	// au volant : la voiture est le pion, son conducteur porte le sac
	APawn* Pion = Joueur;
	if (const AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(Joueur))
	{
		Pion = HotPointActeur::Conducteur(Voiture);
	}
	if (!Etat && Pion)
	{
		Etat = Pion->GetPlayerState();
	}
	// ce qui attendait son personnage suivant (10 % d'une arrestation) : perdu aussi, sauf la poche sûre (il ne revient pas)
	if (Etat)
	{
		if (FHotPointContenuSac* Garde = Gardes.Find(Etat))
		{
			const FHotPointContenuSac Perdu = Garde->SortirTout(true);
			Sceller(Perdu, Militaire ? FName(TEXT("MILITAIRES")) : FName(TEXT("FIN")), Militaire, Pion ? Pion->GetActorLocation() : FVector::ZeroVector);
			if (Garde->EstVide())
			{
				Gardes.Remove(Etat);
			}
		}
	}
	if (UHotPointSac* Sac = UHotPointSac::De(Pion))
	{
		if (Militaire)
		{
			Sac->ServeurArreteParMilitaires(Militaire);
		}
		else
		{
			Sac->ServeurFinDePartie();
		}
	}
}

void UHotPointSacs::Sceller(const FHotPointContenuSac& Contenu, FName Raison, const AActor* Qui, const FVector& Ou)
{
	if (!EstServeur() || Contenu.EstVide())
	{
		return;
	}
	FHotPointScelle Scelle;
	Scelle.Raison = Raison;
	Scelle.Qui = Qui ? Qui->GetName() : FString();
	Scelle.Valeur = Contenu.ValeurButin();
	Scelle.Argent = Contenu.Argent;
	for (const FHotPointCaseSac& Case : Contenu.Cases)
	{
		Scelle.Objets += Case.Quantite;
	}
	Scelle.Objets += Contenu.PocheSure.EstVide() ? 0 : Contenu.PocheSure.Quantite;
	Scelle.Ou = Ou;
	const AGameStateBase* Etat = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	Scelle.TempsS = Etat ? Etat->GetServerWorldTimeSeconds() : 0.0;
	Scelles.Add(Scelle);
	// T49 : une clé saisie par la police, et la serrure de son lieu est changée
	if (Raison == TEXT("ARRESTATION") || Raison == TEXT("SAISI") || Raison == TEXT("MILITAIRES"))
	{
		for (const FHotPointCle& C : Contenu.Cles) { if (UHotPointCles* Cles = UHotPointCles::Get(this)) { Cles->ServeurChangerSerrure(C.Lieu); } }
	}
	UE_LOG(LogHotPoint, Log, TEXT("Scellés : %s, %d $ (%d objets) par %s"), *Raison.ToString(), Scelle.Valeur, Scelle.Objets, Scelle.Qui.IsEmpty() ? TEXT("personne") : *Scelle.Qui);
}

int32 UHotPointSacs::GetTotalScelles() const
{
	int64 Total = 0;
	for (const FHotPointScelle& Scelle : Scelles)
	{
		Total += Scelle.Valeur;
	}
	return static_cast<int32>(FMath::Min<int64>(Total, MAX_int32));
}

FString UHotPointSacs::CheminMesures() const
{
	return CheminMesuresTest.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Mesures") / TEXT("sacs.csv") : CheminMesuresTest;
}

void UHotPointSacs::Mesurer(FName Action, const AActor* Joueur, int32 Valeur, float Charge, const FVector& Ou) const
{
	if (!EstServeur())
	{
		return;
	}
	// convention commune des mesures (TASKS/T08a-arrestation.md l.305-306) : colonnes communes d'abord, UTF-8, virgule, point décimal
	const FString Chemin = CheminMesures();
	IFileManager& Fichiers = IFileManager::Get();
	FString Texte;
	if (!Fichiers.FileExists(*Chemin))
	{
		Fichiers.MakeDirectory(*FPaths::GetPath(Chemin), true);
		Texte = TEXT("partie,temps_s,joueur,action,valeur,charge,x,y,z\n");
	}
	const AGameStateBase* Etat = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	Texte += FString::Printf(TEXT("%s,%.2f,%s,%s,%d,%.2f,%.0f,%.0f,%.0f\n"), *FApp::GetSessionId().ToString(EGuidFormats::DigitsWithHyphens),
		Etat ? Etat->GetServerWorldTimeSeconds() : 0.0, Joueur ? *Joueur->GetName() : TEXT(""), *Action.ToString(), Valeur, Charge, Ou.X, Ou.Y, Ou.Z);
	FFileHelper::SaveStringToFile(Texte, *Chemin, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &Fichiers, FILEWRITE_Append);
}

#if !UE_BUILD_SHIPPING
// ============================================================================================================
// Commandes de la console, pour l'essai du créateur (serveur ou partie solo ; touche ² puis la commande) ; absentes du jeu livré
// (un hôte ne doit pas pouvoir se donner du butin)
// ============================================================================================================

namespace
{
	/** Les personnages des joueurs de ce monde (serveur) */
	TArray<AHotPointPersonnage*> SacPersonnagesJoueurs(UWorld* Monde)
	{
		TArray<AHotPointPersonnage*> Pions;
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			if (AHotPointPersonnage* Pion = It->Get() ? Cast<AHotPointPersonnage>(It->Get()->GetPawn()) : nullptr)
			{
				Pions.Add(Pion);
			}
		}
		return Pions;
	}

	/** HotPoint.Sac.Donner 3000 [LINGOT 2] : de l'argent (et des objets) dans le sac de chaque joueur */
	void SacDonner(const TArray<FString>& Arguments, UWorld* Monde)
	{
		if (!Monde || Monde->GetNetMode() == NM_Client)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("HotPoint.Sac.Donner : à lancer sur le serveur (ou en partie solo)"));
			return;
		}
		const int32 Montant = Arguments.Num() > 0 ? FCString::Atoi(*Arguments[0]) : 3000;
		const FName Objet = Arguments.Num() > 1 ? FName(*Arguments[1].ToUpper()) : NAME_None;
		const int32 Quantite = Arguments.Num() > 2 ? FMath::Max(1, FCString::Atoi(*Arguments[2])) : 1;
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* Pion = It->Get() ? It->Get()->GetPawn() : nullptr;	// l'ancien personnage comme le joueur du pack
			if (UHotPointSac* Sac = Pion ? UHotPointSac::De(Pion) : nullptr)
			{
				Sac->AjouterArgent(Montant, true);
				if (!Objet.IsNone())
				{
					Sac->RecevoirObjet(Objet, Quantite, -1);
				}
				UE_LOG(LogHotPoint, Display, TEXT("Sac de %s : %d $ de butin, palier de charge %d, taille %d"), *Pion->GetName(), Sac->GetValeurButin(), Sac->GetPalierCharge(), Sac->GetTailleButin());
			}
		}
	}

	/** HotPoint.Sac.Civil : un civil d'essai avec un sac à main, à 3 m devant le premier joueur, dos tourné (vol en douce) */
	void SacPoserCivil(const TArray<FString>& Arguments, UWorld* Monde)
	{
		if (!Monde || Monde->GetNetMode() == NM_Client)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("HotPoint.Sac.Civil : à lancer sur le serveur (ou en partie solo)"));
			return;
		}
		const TArray<AHotPointPersonnage*> Pions = SacPersonnagesJoueurs(Monde);
		if (Pions.Num() == 0)
		{
			return;
		}
		const AHotPointPersonnage* Joueur = Pions[0];
		const FVector Avant = FRotator(0.f, Joueur->GetActorRotation().Yaw, 0.f).Vector();
		FActorSpawnParameters Parametres;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		Parametres.ObjectFlags |= RF_Transient;
		AHotPointPersonnage* Civil = Monde->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(),
			FTransform(Avant.Rotation(), Joueur->GetActorLocation() + Avant * 300.f), Parametres);
		if (Civil)
		{
			Civil->Tags.Add(TEXT("HotPoint.Civil"));
			AHotPointSacAMain::Equiper(Civil, Civil->GetMesh());
		}
	}

	FAutoConsoleCommandWithWorldAndArgs SacCommandeDonner(TEXT("HotPoint.Sac.Donner"),
		TEXT("Essai du sac : HotPoint.Sac.Donner <argent> [OBJET quantité] (ex. : HotPoint.Sac.Donner 3000 LINGOT 2)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SacDonner));

	FAutoConsoleCommandWithWorldAndArgs SacCommandeCivil(TEXT("HotPoint.Sac.Civil"),
		TEXT("Essai du sac à main : un civil à 3 m devant soi, dos tourné, avec un sac à main"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SacPoserCivil));
}
#endif
