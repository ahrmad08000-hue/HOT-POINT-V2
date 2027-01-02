// Personnalisation des joueurs (TP1) : l'apparence d'un joueur, gardée par le serveur. Voir HotPointApparenceEtat.h

#include "Personnages/HotPointApparenceEtat.h"
#include "Carriere/HotPointCarriere.h"
#include "Components/SkeletalMeshComponent.h"
#include "Personnages/HotPointAssemblage.h"
#include "Personnages/HotPointEcranCreation.h"
#include "Personnages/HotPointProfilPersonnage.h"
#include "Personnages/HotPointPersonnagesSousSysteme.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreMisc.h"
#include "Misc/Parse.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointJoueurFPS.h"
#include "Salon/HotPointLobby.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"
#include "HotPoint.h"

namespace
{
	/**
	 * TJ1 (session Joueur, 14/11) : nos tenues ne se posent que sur NOTRE personnage (AHotPointPersonnage). Le joueur du pack RPG_Engine
	 * (base du joueur : ARCHITECTURE.md, paragraphe 5) a son propre corps, anime par reciblage depuis son maillage meneur : remplacer ce meneur par notre
	 * mannequin (HotPointAssemblage::PreparerMeneur) figeait son corps bras ecartes et posait nos vetements par-dessus (capture du 14/11, 15 h 20,
	 * Saved/Claude/TJ1/photos). Nos tenues iront sur le joueur du pack par son propre systeme de vetements, au branchement.
	 */
	ACharacter* PersonnageHabillable(const APlayerState* Etat)
	{
		return Etat ? Cast<AHotPointPersonnage>(Etat->GetPawn()) : nullptr;
	}

	TAutoConsoleVariable<int32> CVarTenueFPS(
		TEXT("HotPoint.Personnage.TenueFPS"),
		1,
		TEXT("T10 : 1 le joueur FPS porte la tenue de son personnage, 0 le mannequin nu du pack (pour comparer)"));

	/** T10 (19/12) : le joueur du pack FPS (base du joueur depuis le 17/12) a le corps du mannequin, mêmes os que nos pièces : on
	 *  l'habille sans toucher à son maillage meneur, donc ses animations ne se figent pas comme celles de l'ancien pack. */
	ACharacter* PersonnageVueDuCorps(const APlayerState* Etat)
	{
		return Etat && CVarTenueFPS.GetValueOnGameThread() != 0 ? Cast<AHotPointJoueurFPS>(Etat->GetPawn()) : nullptr;
	}

	/** 0 : jamais d'écran ni de profil ; 1 : oui, sauf pendant les essais automatiques (ceux des autres tâches) ; 2 : toujours */
	TAutoConsoleVariable<int32> CVarEcranCreation(
		TEXT("HotPoint.Personnage.Ecran"),
		1,
		TEXT("Écran de création du personnage (TP1) : 0 jamais, 1 oui sauf pendant les essais automatiques, 2 toujours"));

	/** Lancements automatiques (photos, mesures, essais) : ni écran ni profil du joueur */
	bool LancementAutomatique()
	{
		return GIsAutomationTesting || FApp::IsUnattended() || FParse::Param(FCommandLine::Get(), TEXT("SansEcranPersonnage"));
	}

	bool EcranPermis()
	{
		const int32 Valeur = CVarEcranCreation.GetValueOnGameThread();
		// lancements automatiques (photos, mesures des autres sessions) : jamais d'écran, sa caméra prendrait la vue du joueur
		// (photos météo de la carte, 06/11) ; -SansEcranPersonnage, -unattended, ou HotPoint.Personnage.Ecran 0
		return Valeur >= 2 || (Valeur == 1 && !LancementAutomatique());
	}
}

UHotPointApparenceEtat::UHotPointApparenceEtat()
{
	SetIsReplicatedByDefault(true);
	// deux contrôles par seconde : changement de camp (serveur), arrivée du personnage du joueur local (écran de création)
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickInterval = 0.5f;
}

UHotPointApparenceEtat* UHotPointApparenceEtat::De(const AActor* Acteur)
{
	if (!Acteur)
	{
		return nullptr;
	}
	const AActor* Etat = Acteur;
	if (const APawn* Pion = Cast<APawn>(Acteur))
	{
		Etat = Pion->GetPlayerState();
	}
	else if (const AController* Controleur = Cast<AController>(Acteur))
	{
		Etat = Controleur->PlayerState;
	}
	return Etat ? Etat->FindComponentByClass<UHotPointApparenceEtat>() : nullptr;
}

EHotPointEquipe UHotPointApparenceEtat::EquipeDuJoueur() const
{
	const AHotPointEtatJoueur* Etat = Cast<AHotPointEtatJoueur>(GetOwner());
	return Etat ? Etat->GetEquipe() : EHotPointEquipe::Bandit;
}

void UHotPointApparenceEtat::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerState* Etat = Cast<APlayerState>(GetOwner()))
	{
		Etat->OnPawnSet.AddUniqueDynamic(this, &UHotPointApparenceEtat::QuandPionChange);
	}

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		EquipeConnue = EquipeDuJoueur();
		if (Apparence.Tenue.IsNone())
		{
			// avant tout choix, la tenue par défaut du camp : les autres voient quelqu'un d'habillé
			Apparence = HotPointPersonnages::ParDefaut(EquipeConnue);
		}
	}
	Reconstruire();
}

void UHotPointApparenceEtat::EndPlay(const EEndPlayReason::Type RaisonFin)
{
	if (APlayerState* Etat = Cast<APlayerState>(GetOwner()))
	{
		Etat->OnPawnSet.RemoveDynamic(this, &UHotPointApparenceEtat::QuandPionChange);
	}
	if (Ecran.IsValid())
	{
		Ecran->Fermer();
		Ecran.Reset();
	}
	Super::EndPlay(RaisonFin);
}

void UHotPointApparenceEtat::TickComponent(float Delta, ELevelTick TypeTick, FActorComponentTickFunction* FonctionTick)
{
	Super::TickComponent(Delta, TypeTick, FonctionTick);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServeurAccorderAuCamp();
	}
	DemarrerSiBesoin();
	SuivreGrade();
}

void UHotPointApparenceEtat::SuivreGrade()
{
	ACharacter* Personnage = DernierPion.Get();
	const UHotPointCarriere* Carriere = Personnage && GetNetMode() != NM_DedicatedServer ? GetOwner()->FindComponentByClass<UHotPointCarriere>() : nullptr;
	if (!Carriere) { return; }
	const int32 Grade = EquipeDuJoueur() == EHotPointEquipe::Police ? Carriere->GetGrade() : 0;
	// une tenue refaite a de nouvelles pièces : la première sert de repère
	if (HautGarni.IsValid() && GradeGarni == Grade) { return; }
	const TArray<USkeletalMeshComponent*> Pieces = HotPointAssemblage::Pieces(Personnage);
	if (Pieces.Num() == 0) { return; }
	HautGarni = Pieces[0];
	GradeGarni = Grade;
	HotPointAssemblage::PoserBarrettes(Personnage->GetMesh(), Grade);
}

APlayerController* UHotPointApparenceEtat::JoueurLocal() const
{
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	APlayerController* PC = Etat ? Cast<APlayerController>(Etat->GetOwner()) : nullptr;
	return (PC && PC->IsLocalController()) ? PC : nullptr;
}

void UHotPointApparenceEtat::EnvoyerProfil(const APlayerController& PC)
{
	const EHotPointEquipe Equipe = EquipeDuJoueur();
	if (EquipeEnvoyee.IsSet() && EquipeEnvoyee.GetValue() == Equipe)
	{
		return;
	}
	const bool bPremier = !EquipeEnvoyee.IsSet();
	EquipeEnvoyee = Equipe;
	const AHotPointLobbyJoueur* Lobby = AHotPointLobbyJoueur::Local(GetWorld());
	const bool bAuLobby = Lobby && Lobby->bAuLobby;
	FHotPointApparence Profil;
	if (LancementAutomatique() || (!bAuLobby && (!bPremier || bChoisie))
		|| !UHotPointProfilPersonnage::ChargerPourCamp(GetWorld(), Equipe == EHotPointEquipe::Police, Profil) || Profil == Apparence)
	{
		return;
	}
	ServeurChoisir(Profil);
}

void UHotPointApparenceEtat::DemarrerSiBesoin()
{
	if (APlayerController* Local = JoueurLocal(); Local && !Apparence.Tenue.IsNone())
	{
		const AHotPointLobbyJoueur* Lobby = AHotPointLobbyJoueur::Local(GetWorld());
		if ((Lobby && Lobby->bAuLobby) || Cast<AHotPointJoueurFPS>(Local->GetPawn()))
		{
			EnvoyerProfil(*Local);
			return;
		}
	}
	if (bDemarre || bChoisie)
	{
		return;
	}
	APlayerController* PC = JoueurLocal();
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	if (!PC || !Etat || !PersonnageHabillable(Etat) || Apparence.Tenue.IsNone())
	{
		return; // pas chez ce joueur, ou son personnage et l'apparence de départ ne sont pas encore arrivés
	}
	bDemarre = true;
	if (!EcranPermis())
	{
		return;
	}

	// déjà choisi sur ce PC : on renvoie le choix au serveur, qui le vérifie comme un nouveau
	FHotPointApparence Profil;
	FString Raison;
	FHotPointApparence Depart = Apparence;
	if (UHotPointProfilPersonnage::Charger(GetWorld(), Profil))
	{
		if (HotPointPersonnages::Valider(Profil, EquipeDuJoueur(), Raison))
		{
			ServeurChoisir(Profil);
			return;
		}
		// profil ancien (tenue retirée, peau hors liste) : on repart de ce qui reste valable
		UE_LOG(LogHotPoint, Log, TEXT("TP1 : profil enregistré refusé (%s), écran de création"), *Raison);
		Depart = HotPointPersonnages::AccorderAuCamp(Profil, EquipeDuJoueur());
	}
	OuvrirEcran(Depart, FText::GetEmpty());
}

void UHotPointApparenceEtat::OuvrirEcran(const FHotPointApparence& Depart, const FText& Message)
{
	APlayerController* PC = JoueurLocal();
	if (!PC)
	{
		return;
	}
	if (!Ecran.IsValid())
	{
		Ecran = MakeShared<FHotPointEcranCreation>();
	}
	if (Ecran->Ouvrir(PC, this, Depart))
	{
		Ecran->AfficherMessage(Message);
	}
}

void UHotPointApparenceEtat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointApparenceEtat, Apparence);
	DOREPLIFETIME(UHotPointApparenceEtat, bChoisie);
}

void UHotPointApparenceEtat::ClientAccepte_Implementation(const FHotPointApparence& Choix, bool bPolice)
{
	if (JoueurLocal())
	{
		UHotPointProfilPersonnage::EnregistrerPourCamp(GetWorld(), Choix, bPolice);
	}
}

void UHotPointApparenceEtat::ServeurRestaurer(const FHotPointApparence& Choix)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	bChoisie = true;
	ServeurDefinir(HotPointPersonnages::AccorderAuCamp(Choix, EquipeDuJoueur()));
}

void UHotPointApparenceEtat::ServeurChoisir_Implementation(const FHotPointApparence& Choix)
{
	FString Raison;
	if (!ServeurAppliquer(Choix, Raison))
	{
		UE_LOG(LogHotPoint, Log, TEXT("TP1 : choix refusé (%s)"), *Raison);
		ClientRefus(Raison);
	}
}

bool UHotPointApparenceEtat::ServeurAppliquer(const FHotPointApparence& Choix, FString& Raison)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		Raison = TEXT("Seul le serveur range le choix");
		return false;
	}
	// T11 : au lobby on change autant qu'on veut ; en ville jamais (changer de tenue effacerait la description de la police)
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	if (bChoisie && !UHotPointLobby::Retient(Etat ? Cast<AController>(Etat->GetOwner()) : nullptr))
	{
		Raison = TEXT("Le personnage est déjà choisi (une seule fois)");
		return false;
	}
	ServeurAccorderAuCamp(); // un changement de camp pas encore vu : sinon il remplacerait ce choix juste après
	if (!HotPointPersonnages::Valider(Choix, EquipeDuJoueur(), Raison))
	{
		return false;
	}
	bChoisie = true;
	ServeurDefinir(Choix);
	// souvenir du choix pour toute la partie (un joueur qui se déconnecte et revient ne rechoisit pas)
	UHotPointPersonnagesSousSysteme::Retenir(Cast<APlayerState>(GetOwner()), Choix);
	const bool bPolice = EquipeDuJoueur() == EHotPointEquipe::Police;
	if (JoueurLocal()) { UHotPointProfilPersonnage::EnregistrerPourCamp(GetWorld(), Choix, bPolice); }
	else { ClientAccepte(Choix, bPolice); }
	return true;
}

void UHotPointApparenceEtat::ClientRefus_Implementation(const FString& Raison)
{
	DernierRefus = Raison;
	OnRefus.Broadcast(Raison);
	// après un refus, le joueur choisit à nouveau (si l'écran est permis et que rien n'est encore choisi)
	if (bDemarre && !bChoisie && EcranPermis())
	{
		OuvrirEcran(Apparence, FText::FromString(Raison));
	}
}

void UHotPointApparenceEtat::ServeurDefinir(const FHotPointApparence& Nouvelle)
{
	Apparence = Nouvelle;
	Reconstruire();
	OnApparenceChangee.Broadcast(Apparence);
	// l'état du joueur n'est envoyé qu'une fois par seconde (PlayerState.cpp:28) : tout de suite
	GetOwner()->ForceNetUpdate();
}

void UHotPointApparenceEtat::ServeurAccorderAuCamp()
{
	const EHotPointEquipe Equipe = EquipeDuJoueur();
	if (Equipe == EquipeConnue)
	{
		return;
	}
	EquipeConnue = Equipe;
	if (Equipe == EHotPointEquipe::Civil)
	{
		TenueService = Apparence;
		ServeurDefinir(HotPointPersonnages::AccorderAuCamp(Apparence, EHotPointEquipe::Bandit));
		return;
	}
	const FHotPointApparence Accordee = Equipe == EHotPointEquipe::Police && TenueService.IsSet()
		? TenueService.GetValue() : HotPointPersonnages::AccorderAuCamp(Apparence, Equipe);
	TenueService.Reset();
	if (Accordee != Apparence)
	{
		ServeurDefinir(Accordee);
	}
}

void UHotPointApparenceEtat::OnRep_Apparence()
{
	Reconstruire();
	OnApparenceChangee.Broadcast(Apparence);
}

void UHotPointApparenceEtat::QuandPionChange(APlayerState* Etat, APawn* NouveauPion, APawn* AncienPion)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServeurAccorderAuCamp();
	}
	Reconstruire();
}

int32 UHotPointApparenceEtat::Reconstruire()
{
	const APlayerState* Etat = Cast<APlayerState>(GetOwner());
	ACharacter* VueDuCorps = PersonnageVueDuCorps(Etat);
	ACharacter* Personnage = VueDuCorps ? VueDuCorps : PersonnageHabillable(Etat);
	if (!Personnage || Apparence.Tenue.IsNone())
	{
		return 0;
	}
	if (!VueDuCorps)
	{
		HotPointAssemblage::PreparerMeneur(Personnage);
	}
	const int32 Deja = HotPointAssemblage::Pieces(Personnage).Num();
	if (Deja > 0 && DernierPion.Get() == Personnage && DerniereApparence == Apparence)
	{
		return Deja;   // même personnage, même apparence (sortie de voiture, possession) : rien à refaire
	}
	DernierPion = Personnage;
	DerniereApparence = Apparence;
	return VueDuCorps ? HotPointAssemblage::ConstruireVueDuCorps(Personnage, Apparence) : HotPointAssemblage::Construire(Personnage, Apparence);
}
