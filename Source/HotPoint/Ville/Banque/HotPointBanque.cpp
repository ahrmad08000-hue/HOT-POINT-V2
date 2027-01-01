// La banque jouable : voir HotPointBanque.h. Numéros B… : TASKS/TB1-banque.md.

#include "Ville/Banque/HotPointBanque.h"
#include "Ville/Banque/HotPointFaisceau.h"

#include "Player/HotPointActeur.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointArmeSortie.h"
#include "Piste/HotPointPiste.h"
#include "Piste/HotPointPisteDonnees.h"
#include "Police/HotPointProcedure.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTablesJeu.h"
#include "Player/HotPointPersonnage.h"
#include "Police/HotPointPolice.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointSonnerie.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

namespace
{
	constexpr float ControleBanqueS = 0.25f;
	/** Durée de l'alarme sonore (R7 de la fouille : 3 min, 100 m) */
	constexpr double AlarmeSonoreS = 180.0;
	/** Cadence des tirs d'un vigile */
	constexpr double CadenceVigileS = 0.8;

	/**
	 * S10 : un poste de policier IA (UHotPointPolice::DefinirPoste, ajoutée par S10 le 11/11) ; sans effet tant que la police ne l'a pas
	 * (les deux sessions enregistrent à part : le code compile dans les deux ordres)
	 */
	template <typename TPolice>
	void DefinirPostePolice(TPolice* Police, FName Lieu, FName Nom, const FTransform& Ou, bool bActif)
	{
		if constexpr (requires(TPolice* P, FName L, FName N, const FTransform& T, bool B) { P->DefinirPoste(L, N, T, B); })
		{
			if (Police)
			{
				Police->DefinirPoste(Lieu, Nom, Ou, bActif);
			}
		}
	}

	void ReglerReseauBanque(AActor* Acteur)
	{
		Acteur->NetDormancy = DORM_DormantAll;
		Acteur->bNetLoadOnClient = false;
		Acteur->SetNetCullDistanceSquared(FMath::Square(15000.f));
	}
}

// =====================================================================================================================
// AHotPointPorteCoffres (B12, B13)
// =====================================================================================================================

AHotPointPorteCoffres::AHotPointPorteCoffres()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.1f;
	ReglerReseauBanque(this);
	// la porte des coffres : éveillée (une par banque), 2 envois par seconde au plus, et un envoi forcé à chaque changement
	// (Actor.h l.3723, l.4624) : son ouverture doit arriver tout de suite chez tous (essai ServeurDedie du 11/11)
	NetDormancy = DORM_Awake;
	SetNetUpdateFrequency(2.f);

	// le repère de la porte : +X vers le couloir (le côté d'où l'on arrive), +Y le long du mur
	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);
	// le mur de la salle des coffres : SM_WallDoorVault (550 × 92 × 300 cm, largeur en X : Tailles_Objets.csv), largeur le long de +Y
	Mur = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mur"));
	Mur->SetupAttachment(Racine);
	Mur->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	Mur->SetCollisionProfileName(TEXT("BlockAll"));
	// la porte ronde : SM_VaultDoor (311,7 × 97,3 × 254,5 cm ; pivot au gond, x de -18,6 à 293,1, z de -22,2 à 232,3)
	Gond = CreateDefaultSubobject<USceneComponent>(TEXT("Gond"));
	Gond->SetupAttachment(Racine);
	Gond->SetRelativeLocation(FVector(0.f, -155.f, 22.f));
	Battant = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Battant"));
	Battant->SetupAttachment(Gond);
	Battant->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
	Battant->SetCollisionProfileName(TEXT("BlockAll"));
	// la perceuse (aucune dans les packs : demandée au créateur ; en attendant, la caisse à outils posée au pied de la porte)
	Perceuse = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Perceuse"));
	Perceuse->SetupAttachment(Racine);
	Perceuse->SetRelativeLocation(FVector(45.f, 40.f, 0.f));
	Perceuse->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Perceuse->SetVisibility(false);
	// ce que E trouve : la porte et son boîtier (le boîtier à code à 1 m à droite, 1,4 m du sol : TB1 B19)
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	Boite->SetupAttachment(Racine);
	Boite->SetBoxExtent(FVector(30.f, 160.f, 120.f));
	Boite->SetRelativeLocation(FVector(30.f, 0.f, 120.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
}

void AHotPointPorteCoffres::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPorteCoffres, Banque);
	DOREPLIFETIME(AHotPointPorteCoffres, Etat);
	DOREPLIFETIME(AHotPointPorteCoffres, AvanceeGardeeS);
	DOREPLIFETIME(AHotPointPorteCoffres, MarcheDepuisS);
	DOREPLIFETIME(AHotPointPorteCoffres, bPerceuseArretee);
	DOREPLIFETIME(AHotPointPorteCoffres, FinS);
	DOREPLIFETIME(AHotPointPorteCoffres, OuvertureS);
	DOREPLIFETIME(AHotPointPorteCoffres, Occupant);
	DOREPLIFETIME(AHotPointPorteCoffres, ActionEnCours);
	DOREPLIFETIME(AHotPointPorteCoffres, Ligne);
}

void AHotPointPorteCoffres::BeginPlay()
{
	Super::BeginPlay();
	Habiller();
}

void AHotPointPorteCoffres::Habiller()
{
	// chaque machine (collisions comprises : la porte fermée barre l'accès sur le serveur aussi)
	if (UStaticMesh* M = HotPointVille::Maillage(Ligne.porte_mur))
	{
		Mur->SetStaticMesh(M);
	}
	if (UStaticMesh* M = HotPointVille::Maillage(Ligne.porte_modele))
	{
		Battant->SetStaticMesh(M);
	}
	if (UStaticMesh* M = HotPointVille::Maillage(TEXT("/Game/StorePropsCollection/StaticMeshes/Tools/SM_Toolbox")))
	{
		Perceuse->SetStaticMesh(M);
	}
	MettreAJourPorte();
}

void AHotPointPorteCoffres::Initialiser(AHotPointBanque* InBanque, const FHotPointLigneBanque& InLigne)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Banque = InBanque;
	Ligne = InLigne;
	Habiller();
}

void AHotPointPorteCoffres::OnRep_Etat()
{
	if (Mur->GetStaticMesh() == nullptr)
	{
		Habiller();
	}
	MettreAJourPorte();
}

float AHotPointPorteCoffres::AvanceePerceuseS() const
{
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	return AvanceeGardeeS + (MarcheDepuisS >= 0.0 ? static_cast<float>(Maintenant - MarcheDepuisS) : 0.f);
}

void AHotPointPorteCoffres::MettreAJourPorte()
{
	// la porte tourne sur son gond vers le couloir, en porte_mouvement_s (calculé sur chaque machine d'après l'heure d'ouverture)
	float Alpha = 0.f;
	if (Etat == EHotPointEtatPorteCoffres::Ouverte)
	{
		const double Ecoule = HotPointVille::TempsServeur(GetWorld()) - OuvertureS;
		Alpha = FMath::Clamp(static_cast<float>(Ecoule / FMath::Max(0.1f, Ligne.porte_mouvement_s)), 0.f, 1.f);
	}
	Gond->SetRelativeRotation(FRotator(0.f, -Ligne.porte_ouverture_deg * FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f), 0.f));
	Perceuse->SetVisibility(Etat == EHotPointEtatPorteCoffres::Perceuse);
}

FName AHotPointPorteCoffres::ActionPour(const APawn* Acteur) const
{
	if (!Acteur || !Banque || Etat == EHotPointEtatPorteCoffres::Ouverte)
	{
		return NAME_None;
	}
	if (HotPointVille::EstPolicier(Acteur))
	{
		// B12 : un policier arrête la perceuse (E 2 s) ; il ne peut ni la prendre ni refermer la porte
		return (Etat == EHotPointEtatPorteCoffres::Perceuse && !bPerceuseArretee) ? FName(TEXT("ARRETER")) : NAME_None;
	}
	if (Etat == EHotPointEtatPorteCoffres::Perceuse)
	{
		return bPerceuseArretee ? FName(TEXT("RELANCER")) : NAME_None;
	}
	if (Etat == EHotPointEtatPorteCoffres::Temporisation)
	{
		return NAME_None;
	}
	// fermée : Maj + E pose la perceuse (jour et nuit) ; E entre le code (la nuit, s'il le connaît)
	if (HotPointActeur::ForcageDemande(Acteur))
	{
		return TEXT("PERCEUSE");
	}
	return (!Banque->EstOuverte() && Banque->ConnaitLeCode(Acteur)) ? FName(TEXT("CODE")) : FName(TEXT("CODE_INCONNU"));
}

FHotPointInfoInteraction AHotPointPorteCoffres::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || !Banque || (Occupant && Occupant != Acteur))
	{
		return Info;
	}
	// Temps répliqués : même compte à rebours chez le porteur et chez un complice arrivé en cours de route.
	// L'invite reste informative. Relancer E ne peut ni redémarrer le délai ni ouvrir plus tôt.
	if (Etat == EHotPointEtatPorteCoffres::Temporisation)
	{
		const int32 Reste = FMath::Max(0, FMath::CeilToInt(FinS - HotPointVille::TempsServeur(GetWorld())));
		Info.Message = FText::FromString(FString::Printf(TEXT("Ouverture dans %d:%02d%s"), Reste / 60, Reste % 60,
			Reste <= 10 ? TEXT("  ·  Reculez") : TEXT("")));
		return Info;
	}
	if (Etat == EHotPointEtatPorteCoffres::Ouverte && HotPointVille::TempsServeur(GetWorld()) < OuvertureS + Ligne.porte_mouvement_s)
	{
		Info.Message = FText::FromString(TEXT("Ouverture en cours  ·  Reculez"));
		return Info;
	}
	const FName Action = Occupant == Acteur ? ActionEnCours : ActionPour(Acteur);
	if (Action.IsNone())
	{
		return Info;
	}
	Info.bDisponible = true;
	if (Action == TEXT("ARRETER"))
	{
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Arrêter la perceuse (%s s)"), *HotPointVille::TexteDuree(Ligne.perceuse_arret_s)));
		Info.DureeMaintienS = Ligne.perceuse_arret_s;
	}
	else if (Action == TEXT("RELANCER"))
	{
		Info.Message = FText::FromString(FString::Printf(TEXT("Maj + E — Relancer la perceuse (%s s)"), *HotPointVille::TexteDuree(Ligne.perceuse_relance_s)));
		Info.DureeMaintienS = Ligne.perceuse_relance_s;
		Info.bDisponible = HotPointActeur::ForcageDemande(Acteur) || Occupant == Acteur;
	}
	else
	{
		const FString Code = Banque->EstOuverte() ? FString(TEXT("Code : la nuit seulement")) : (Banque->ConnaitLeCode(Acteur)
			? FString::Printf(TEXT("E — Entrer le code (%s s, temporisation %s s)"), *HotPointVille::TexteDuree(Ligne.code_entrer_s), *HotPointVille::TexteDuree(Ligne.temporisation_s))
			: FString::Printf(TEXT("Il faut le code (%s)"), Ligne.code_ou.IsEmpty() ? TEXT("bureau du directeur") : *Ligne.code_ou));
		Info.Message = FText::FromString(FString::Printf(TEXT("Maj + E — Poser la perceuse (%s s, %s s de perçage, alarme)\n%s"),
			*HotPointVille::TexteDuree(Ligne.perceuse_pose_s), *HotPointVille::TexteDuree(Ligne.perceuse_s), *Code));
		Info.DureeMaintienS = Action == TEXT("PERCEUSE") ? Ligne.perceuse_pose_s : Ligne.code_entrer_s;
		Info.bDisponible = Action != TEXT("CODE_INCONNU");
		if (!Info.bDisponible)
		{
			// le message s'affiche quand même (on lit « Il faut le code ») ; E ne fait rien
			Info.DureeMaintienS = 0.f;
		}
	}
	return Info;
}

void AHotPointPorteCoffres::DebutMaintien(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || (Occupant && Occupant != Acteur))
	{
		return;
	}
	const FName Action = ActionPour(Acteur);
	if (Action.IsNone() || Action == TEXT("CODE_INCONNU"))
	{
		return;
	}
	FlushNetDormancy();
	Occupant = Acteur;
	ActionEnCours = Action;
	if (Action == TEXT("CODE"))
	{
		JouerSonInteraction(TEXT("BOITIER_CODE"), TEXT("TOUCHE"), Acteur);
	}
}

void AHotPointPorteCoffres::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || Occupant != Acteur || !Banque)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	FlushNetDormancy();
	if (ActionEnCours == TEXT("PERCEUSE"))
	{
		// B12 : la perceuse posée : alarme sonore, CAMBRIOLAGE (15) ; elle tourne seule perceuse_s
		Etat = EHotPointEtatPorteCoffres::Perceuse;
		AvanceeGardeeS = 0.f;
		MarcheDepuisS = Maintenant;
		bPerceuseArretee = false;
		Banque->ServeurAlarme(Acteur, TEXT("CAMBRIOLAGE"), true);
		JouerSonInteraction(TEXT("PERCEUSE"), TEXT("POSE"), Acteur);
	}
	else if (ActionEnCours == TEXT("RELANCER"))
	{
		MarcheDepuisS = Maintenant;
		bPerceuseArretee = false;
		JouerSonInteraction(TEXT("PERCEUSE"), TEXT("RELANCE"), Acteur);
	}
	else if (ActionEnCours == TEXT("ARRETER"))
	{
		AvanceeGardeeS = AvanceePerceuseS();
		MarcheDepuisS = -1.0;
		bPerceuseArretee = true;
		JouerSonInteraction(TEXT("PERCEUSE"), TEXT("PANNE"), Acteur);
	}
	else if (ActionEnCours == TEXT("CODE"))
	{
		JouerSonInteraction(TEXT("BOITIER_CODE"), TEXT("ACCEPTE"), Acteur);
		ServeurTemporisation(Acteur);
	}
	ForceNetUpdate();
	MettreAJourPorte();
}

void AHotPointPorteCoffres::ServeurTemporisation(AActor* Auteur)
{
	// B13 : la porte s'ouvrira seule dans temporisation_s ; pas d'alarme pendant
	if (!HasAuthority() || Etat == EHotPointEtatPorteCoffres::Ouverte || Etat == EHotPointEtatPorteCoffres::Temporisation)
	{
		return;
	}
	FlushNetDormancy();
	ForceNetUpdate();
	Etat = EHotPointEtatPorteCoffres::Temporisation;
	FinS = HotPointVille::TempsServeur(GetWorld()) + Ligne.temporisation_s;
	AuteurCode = Auteur;
	DernierBipS = 0.0;
	if (Banque)
	{
		// la discrétion de nuit compte quand même : CAMBRIOLAGE_DISCRET (B13 ; acte de la piste)
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Auteur, this, GetActorLocation(), TEXT("CAMBRIOLAGE_DISCRET"));
	}
}

void AHotPointPorteCoffres::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || Occupant != Acteur)
	{
		return;
	}
	FlushNetDormancy();
	Occupant = nullptr;
	ActionEnCours = NAME_None;
}

void AHotPointPorteCoffres::ServeurOuvrir()
{
	if (!HasAuthority() || Etat == EHotPointEtatPorteCoffres::Ouverte)
	{
		return;
	}
	const bool bParLeCode = Etat == EHotPointEtatPorteCoffres::Temporisation;
	FlushNetDormancy();
	ForceNetUpdate();
	Etat = EHotPointEtatPorteCoffres::Ouverte;
	OuvertureS = HotPointVille::TempsServeur(GetWorld());
	MarcheDepuisS = -1.0;
	AvanceeGardeeS = Ligne.perceuse_s;
	JouerSonInteraction(TEXT("PORTE_BLINDEE"), TEXT("DEVERROUILLEE"));
	if (!bParLeCode)
	{
		JouerSonInteraction(TEXT("PERCEUSE"), TEXT("FINI"));
	}
	if (Banque)
	{
		Banque->SurPorteOuverte(bParLeCode, AuteurCode.Get());
	}
	MettreAJourPorte();
}

void AHotPointPorteCoffres::ServeurFermer()
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	ForceNetUpdate();
	Etat = EHotPointEtatPorteCoffres::Fermee;
	AvanceeGardeeS = 0.f;
	MarcheDepuisS = -1.0;
	bPerceuseArretee = false;
	FinS = 0.0;
	OuvertureS = 0.0;
	Occupant = nullptr;
	ActionEnCours = NAME_None;
	MettreAJourPorte();
}

FHotPointEtatSonore AHotPointPorteCoffres::DonnerEtatSonore() const
{
	FHotPointEtatSonore Son;
	if (Etat == EHotPointEtatPorteCoffres::Perceuse && !bPerceuseArretee)
	{
		Son.Objet = TEXT("PERCEUSE");
		Son.Etat = TEXT("MARCHE");
	}
	return Son;
}

void AHotPointPorteCoffres::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	MettreAJourPorte();
	if (!HasAuthority())
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	if (Etat == EHotPointEtatPorteCoffres::Perceuse && !bPerceuseArretee && AvanceePerceuseS() >= Ligne.perceuse_s)
	{
		ServeurOuvrir();
	}
	else if (Etat == EHotPointEtatPorteCoffres::Temporisation)
	{
		// le compte à rebours : un bip toutes les 2 s (S7 : BOITIER_CODE.BIP)
		if (Maintenant - DernierBipS >= 2.0)
		{
			DernierBipS = Maintenant;
			JouerSonInteraction(TEXT("BOITIER_CODE"), TEXT("BIP"));
		}
		if (Maintenant >= FinS)
		{
			ServeurOuvrir();
		}
	}
}

// =====================================================================================================================
// AHotPointPointBanque (B9 coffret, B11 tiroir)
// =====================================================================================================================

AHotPointPointBanque::AHotPointPointBanque()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	ReglerReseauBanque(this);
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(30.f, 30.f, 45.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	Corps->SetupAttachment(Boite);
	Corps->SetCollisionProfileName(TEXT("BlockAll"));
}

void AHotPointPointBanque::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPointBanque, Banque);
	DOREPLIFETIME(AHotPointPointBanque, Genre);
	DOREPLIFETIME(AHotPointPointBanque, ModelePoint);
	DOREPLIFETIME(AHotPointPointBanque, bFait);
	DOREPLIFETIME(AHotPointPointBanque, Occupant);
	DOREPLIFETIME(AHotPointPointBanque, bForce);
	DOREPLIFETIME(AHotPointPointBanque, DebutS);
	DOREPLIFETIME(AHotPointPointBanque, DureeS);
	DOREPLIFETIME(AHotPointPointBanque, Ligne);
}

void AHotPointPointBanque::Initialiser(AHotPointBanque* InBanque, EHotPointPointBanque InGenre, const FHotPointLigneBanque& InLigne, const FString& Modele)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Banque = InBanque;
	Genre = InGenre;
	Ligne = InLigne;
	ModelePoint = Modele;
	OnRep_Modele();
}

void AHotPointPointBanque::OnRep_Modele()
{
	if (UStaticMesh* M = HotPointVille::Maillage(ModelePoint))
	{
		Corps->SetStaticMesh(M);
		Corps->SetRelativeTransform(HotPointDecor::Calage(M, FVector(0.f, 0.f, -Boite->GetUnscaledBoxExtent().Z), 0.f, 0.f));
	}
}

void AHotPointPointBanque::ServeurRemettre()
{
	if (!HasAuthority() || !bFait)
	{
		return;
	}
	FlushNetDormancy();
	bFait = false;
}

FHotPointInfoInteraction AHotPointPointBanque::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || !Banque || bFait || HotPointVille::EstPolicier(Acteur) || (Occupant && Occupant != Acteur))
	{
		return Info;
	}
	Info.bDisponible = true;
	if (Genre == EHotPointPointBanque::CoffretElectrique)
	{
		const FString Duree = HotPointVille::TexteDuree(Ligne.coffret_s);
		Info.Message = FText::FromString(Ligne.faisceaux > 0 ? FString::Printf(TEXT("E — Couper les caméras (15 min) et les faisceaux (3 min) : %s s"), *Duree)
			: FString::Printf(TEXT("E — Couper les caméras (%s s, 15 min)"), *Duree));
		Info.DureeMaintienS = Occupant == Acteur ? DureeS : Ligne.coffret_s;
		return Info;
	}
	Info.Message = FText::FromString(FString::Printf(TEXT("E — Crocheter %s (%s s)\nMaj + E — Forcer (%s s, alarme)"),
		Ligne.tiroir_nom.IsEmpty() ? TEXT("le tiroir du directeur") : *Ligne.tiroir_nom, *HotPointVille::TexteDuree(Ligne.bureau_crocheter_s), *HotPointVille::TexteDuree(Ligne.bureau_forcer_s)));
	Info.DureeMaintienS = Occupant == Acteur ? DureeS : (HotPointActeur::ForcageDemande(Acteur) ? Ligne.bureau_forcer_s : Ligne.bureau_crocheter_s);
	return Info;
}

void AHotPointPointBanque::DebutMaintien(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || !DonnerInfoInteraction(Acteur).bDisponible)
	{
		return;
	}
	FlushNetDormancy();
	Occupant = Acteur;
	bForce = Genre == EHotPointPointBanque::TiroirDirecteur && HotPointActeur::ForcageDemande(Acteur);
	DureeS = Genre == EHotPointPointBanque::CoffretElectrique ? Ligne.coffret_s : (bForce ? Ligne.bureau_forcer_s : Ligne.bureau_crocheter_s);
	DebutS = HotPointVille::TempsServeur(GetWorld());
	// forcer fait partir l'alarme tout de suite (règle de la fouille)
	if (bForce && Banque)
	{
		Banque->ServeurAlarme(Acteur, TEXT("CAMBRIOLAGE"), true);
	}
}

void AHotPointPointBanque::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || Occupant != Acteur || !Banque || bFait)
	{
		return;
	}
	FlushNetDormancy();
	bFait = true;
	if (Genre == EHotPointPointBanque::CoffretElectrique)
	{
		// B9 : les caméras coupées 15 min ; un vigile qui voit le geste : SABOTAGE (10) et l'alarme
		Banque->ServeurCouperCameras();
		JouerSonInteraction(TEXT("INTERRUPTEUR"), TEXT("CLIC"), Acteur);
		if (Banque->UnVigileVoit(Acteur))
		{
			HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Acteur, this, GetActorLocation(), TEXT("SABOTAGE"));
			Banque->ServeurAlarme(Acteur, NAME_None, false);
		}
		return;
	}
	// B11 : le code du coffre (1 par nuit)
	Banque->ServeurApprendreCode(Acteur);
	JouerSonInteraction(TEXT("BUREAU"), TEXT("OUVERTURE"), Acteur);
}

void AHotPointPointBanque::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || Occupant != Acteur)
	{
		return;
	}
	FlushNetDormancy();
	Occupant = nullptr;
	bForce = false;
}

FHotPointEtatSonore AHotPointPointBanque::DonnerEtatSonore() const
{
	FHotPointEtatSonore Son;
	if (Occupant && Genre == EHotPointPointBanque::TiroirDirecteur)
	{
		Son.Objet = TEXT("BUREAU");
		Son.Etat = bForce ? TEXT("FORCAGE") : TEXT("CROCHETAGE");
		Son.Acteur = Occupant;
		Son.FinS = DebutS + DureeS;
	}
	return Son;
}

// =====================================================================================================================
// AHotPointBanque
// =====================================================================================================================

AHotPointBanque::AHotPointBanque()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.25f;
	ReglerReseauBanque(this);
	// la banque se voit de loin (la sonnerie porte à 100 m) : pertinente dans 200 m
	SetNetCullDistanceSquared(FMath::Square(20000.f));
	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);
}

void AHotPointBanque::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointBanque, Lieu);
	DOREPLIFETIME(AHotPointBanque, Ligne);
	DOREPLIFETIME(AHotPointBanque, bOuverte);
	DOREPLIFETIME(AHotPointBanque, SonoreJusquaS);
	DOREPLIFETIME(AHotPointBanque, Porte);
	DOREPLIFETIME(AHotPointBanque, Guichets);
	DOREPLIFETIME(AHotPointBanque, Vigiles);
	DOREPLIFETIME(AHotPointBanque, Cameras);
	DOREPLIFETIME(AHotPointBanque, Faisceaux);
	DOREPLIFETIME(AHotPointBanque, Tiroir);
	DOREPLIFETIME(AHotPointBanque, Coffret);
	DOREPLIFETIME(AHotPointBanque, XPrivee);
	DOREPLIFETIME(AHotPointBanque, XCoffres);
}

void AHotPointBanque::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			AbonnementCrime = Canal->OnCrime.AddUObject(this, &AHotPointBanque::SurCrime);
		}
	}
	ConstruireVisuels();
}

void AHotPointBanque::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnCrime.Remove(AbonnementCrime);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieControle);
		Monde->GetTimerManager().ClearTimer(MinuterieAlarmeNuit);
	}
	if (HasAuthority() && Raison == EEndPlayReason::Destroyed)
	{
		DeclarerPostesPolice(false);
		for (AHotPointCommerce* G : Guichets) { if (G) { G->Destroy(); } }
		for (AHotPointEmploye* V : Vigiles) { if (V) { V->Destroy(); } }
		for (AHotPointCameraVille* C : Cameras) { if (C) { C->Destroy(); } }
		for (AHotPointFaisceau* F : Faisceaux) { if (F) { F->Destroy(); } }
		if (Porte) { Porte->Destroy(); }
		if (Tiroir) { Tiroir->Destroy(); }
		if (Coffret) { Coffret->Destroy(); }
	}
	Super::EndPlay(Raison);
}

void AHotPointBanque::OnRep_Lieu()
{
	ConstruireVisuels();
}

void AHotPointBanque::Initialiser(AHotPointLieu* InLieu)
{
	if (!HasAuthority() || !InLieu || !InLieu->EstPoseConnue())
	{
		return;
	}
	FlushNetDormancy();
	Lieu = InLieu;
	if (!HotPointVilleTables::TrouverBanque(InLieu->GetNomLieu(), Ligne) && !HotPointVilleTables::TrouverBanque(InLieu->GetPose().Ligne.type, Ligne))
	{
		UE_LOG(LogHotPointVille, Warning, TEXT("Banque %s : aucune ligne dans Data/Banque.csv (valeurs par défaut)"), *InLieu->GetNomLieu().ToString());
	}
	HotPointVilleTables::TrouverCommerce(TEXT("VIGILE"), LigneVigile);
	Hasard.Initialize(GetTypeHash(InLieu->GetNomLieu().ToString()));
	// un lieu à étages (la cathédrale) : ses zones sont des boîtes (Volumes_Interieurs.csv) ; sinon, les limites en x de la banque
	BoitesDedans = HotPointLieuxGeometrie::Boites(InLieu->GetNomLieu(), TEXT("DEDANS_"));
	BoitesPrivees = HotPointLieuxGeometrie::Boites(InLieu->GetNomLieu(), TEXT("PRIVEE_"));
	BoitesCoffres = HotPointLieuxGeometrie::Boites(InLieu->GetNomLieu(), TEXT("COFFRES_"));
	ConstruireVisuels();
	PoserActeurs();
	Controler();
}

void AHotPointBanque::ConstruireVisuels()
{
	if (bVisuels || !Lieu || !Lieu->EstPoseConnue())
	{
		return;
	}
	bVisuels = true;
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	SetActorLocationAndRotation(Pose.Repere.GetLocation(), Pose.Repere.Rotator());
	RacineLieu = NewObject<USceneComponent>(this, TEXT("RacineLieu"));
	RacineLieu->SetupAttachment(Racine);
	RacineLieu->RegisterComponent();
	RacineLieu->SetWorldTransform(Pose.Repere);
	// B19 : l'intérieur de la banque (ModularBank, BankHeistBundlePack), d'après Data/Banque_Mobilier.csv
	HotPointDecor::Construire(this, RacineLieu, Pose.TailleCm, HotPointVilleTables::MobilierDe(Pose.Ligne.type, Lieu->GetNomLieu(), true), Lieu->GetNomLieu(), Decor);
	// la lumière intérieure (S15, 12/11 : banque noire) et ce que la carte demande en plus, d'après Data/Commerces_Kit.csv
	HotPointDecor::ConstruireKit(this, RacineLieu, HotPointVilleTables::KitDe(Pose.Ligne.type, Pose.Ligne.carte), GetNetMode() != NM_DedicatedServer, Kit);
	if (GetNetMode() != NM_DedicatedServer)
	{
		Sonnerie = NewObject<UHotPointSonnerie>(this);
		Sonnerie->SetupAttachment(Racine);
		Sonnerie->RegisterComponent();
		Sonnerie->SetWorldLocation(Pose.Repere.TransformPosition(FVector(Pose.TailleCm.X * 0.45f, 0.f, 420.f)));
	}
}

void AHotPointBanque::PoserActeurs()
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Lieu || Porte)
	{
		return;
	}
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	const TArray<FHotPointLigneMobilier> Mobilier = HotPointVilleTables::MobilierDe(Pose.Ligne.type, Lieu->GetNomLieu(), true);
	const TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(Lieu->GetNomLieu());
	auto PlaceOu = [&](FName Nom, const FVector& DefautLocalCm, float DefautLacet) -> FTransform
	{
		FTransform T;
		if (!HotPointVille::Place(Pose, Reperes, Mobilier, Nom, T))
		{
			T = FTransform(FRotator(0.f, DefautLacet, 0.f), DefautLocalCm) * Pose.Repere;
		}
		return T;
	};
	FActorSpawnParameters Parametres;
	Parametres.Owner = this;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	const FVector Taille = Pose.TailleCm;

	// B6 : les zones (x du repère du lieu) : le hall devant ZONE_PRIVEE, la salle des coffres derrière PORTE_COFFRES
	const FTransform PlacePorte = PlaceOu(TEXT("PORTE_COFFRES"), FVector(-Taille.X * 0.25f, 0.f, 0.f), 0.f);
	XCoffres = Pose.Repere.InverseTransformPosition(PlacePorte.GetLocation()).X;
	const FTransform PlacePrivee = PlaceOu(TEXT("ZONE_PRIVEE"), FVector(Taille.X * 0.1f, 0.f, 0.f), 0.f);
	XPrivee = Pose.Repere.InverseTransformPosition(PlacePrivee.GetLocation()).X;

	// B12, B13 : la porte de la salle des coffres
	Porte = Monde->SpawnActor<AHotPointPorteCoffres>(AHotPointPorteCoffres::StaticClass(), PlacePorte, Parametres);
	if (Porte)
	{
		Porte->Initialiser(this, Ligne);
	}
	// B11 : le tiroir du bureau du directeur
	const FTransform PlaceBureau = PlaceOu(TEXT("BUREAU_DIRECTEUR"), FVector(-Taille.X * 0.1f, Taille.Y * 0.35f, 0.f), 0.f);
	Tiroir = Monde->SpawnActor<AHotPointPointBanque>(AHotPointPointBanque::StaticClass(), PlaceBureau.GetLocation() + FVector(0.f, 0.f, 45.f), PlaceBureau.Rotator(), Parametres);
	if (Tiroir)
	{
		Tiroir->Initialiser(this, EHotPointPointBanque::TiroirDirecteur, Ligne, Ligne.tiroir_modele.IsEmpty() ? FString(TEXT("/Game/ModularBank/Models/Props/SM_File_Cabinet")) : Ligne.tiroir_modele);
	}
	// B9 : le coffret électrique, dehors à l'arrière
	const FTransform PlaceCoffret = PlaceOu(TEXT("COFFRET_ELECTRIQUE"), FVector(-Taille.X * 0.5f - 60.f, Taille.Y * 0.3f, 0.f), 180.f);
	Coffret = Monde->SpawnActor<AHotPointPointBanque>(AHotPointPointBanque::StaticClass(), PlaceCoffret.GetLocation() + FVector(0.f, 0.f, 45.f), PlaceCoffret.Rotator(), Parametres);
	if (Coffret)
	{
		Coffret->Initialiser(this, EHotPointPointBanque::CoffretElectrique, Ligne, TEXT("/Game/QAPoliceStation/Meshes/Props/SM_Cabinet"));
	}
	// B9 : les caméras du hall et de la salle des coffres (non masquables : on les coupe au coffret)
	struct FPlaceCamera { const TCHAR* Nom; FVector Defaut; float Lacet; };
	const FPlaceCamera PlacesCameras[] = {
		{ TEXT("CAMERA_HALL"), FVector(Taille.X * 0.45f, -Taille.Y * 0.45f, 400.f), 150.f },
		{ TEXT("CAMERA_COFFRES"), FVector(XCoffres - 100.f, Taille.Y * 0.1f, 280.f), -140.f } };
	for (const FPlaceCamera& PlaceCamera : PlacesCameras)
	{
		const FTransform Place = PlaceOu(FName(PlaceCamera.Nom), PlaceCamera.Defaut, PlaceCamera.Lacet);
		if (AHotPointCameraVille* C = Monde->SpawnActor<AHotPointCameraVille>(AHotPointCameraVille::StaticClass(), Place, Parametres))
		{
			C->Initialiser(this, 100.f, Ligne.camera_portee_m, 0.f, 0.f, TEXT("/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera"));
			Cameras.Add(C);
		}
	}
	// les caméras de plus : seulement celles que le lieu place lui-même (CAMERA_3, CAMERA_4…)
	for (const HotPointLieuxGeometrie::FHotPointRepere& Repere : Reperes)
	{
		if (HotPointLieuxGeometrie::TypeDuRepere(Repere.Nom) != TEXT("CAMERA"))
		{
			continue;
		}
		if (AHotPointCameraVille* C = Monde->SpawnActor<AHotPointCameraVille>(AHotPointCameraVille::StaticClass(), PlaceOu(Repere.Nom, FVector::ZeroVector, 0.f), Parametres))
		{
			C->Initialiser(this, 100.f, Ligne.camera_portee_m, 0.f, 0.f, TEXT("/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera"));
			Cameras.Add(C);
		}
	}
	// les faisceaux mobiles, en travers du couloir des coffres
	for (int32 I = 1; I <= Ligne.faisceaux; ++I)
	{
		const FTransform Place = PlaceOu(FName(*FString::Printf(TEXT("FAISCEAU_%d"), I)), FVector(XCoffres + 180.f * I, 0.f, 0.f), 0.f);
		if (AHotPointFaisceau* F = Monde->SpawnActor<AHotPointFaisceau>(AHotPointFaisceau::StaticClass(), Place, Parametres))
		{
			F->Initialiser(this, Ligne.faisceau_long_m * 100.f, Ligne.faisceau_tour_s, Ligne.faisceau_tour_s * (I - 1) / FMath::Max(1, Ligne.faisceaux));
			Faisceaux.Add(F);
		}
	}
	// B3 : les guichets (rôle « commerce », ligne GUICHETIER) : chacun son guichetier et sa caisse (l'objectif CAISSE le plus proche)
	for (int32 I = 1; I <= Ligne.guichets; ++I)
	{
		const FName Poste(*FString::Printf(TEXT("PLACE_GUICHETIER_%d"), I));
		const FTransform Place = PlaceOu(Poste, FVector(Taille.X * 0.05f, (I - 1.5f) * 300.f, 0.f), 0.f);
		AHotPointCommerce* Guichet = Monde->SpawnActor<AHotPointCommerce>(AHotPointCommerce::StaticClass(), Place, Parametres);
		if (Guichet)
		{
			Guichet->Initialiser(Lieu, TEXT("GUICHETIER"), Poste, TEXT("CAISSE"), false);
			Guichets.Add(Guichet);
		}
	}
	// GD §6 « Les gardes » : GARDE_1 et GARDE_2, les places des 2 policiers IA postés par le central (S10) aux heures d'ouverture
	PostesPolice.Reset();
	for (int32 I = 1; I <= FMath::Clamp(Ligne.postes_police, 0, 2); ++I)
	{
		const FName Nom(*FString::Printf(TEXT("GARDE_%d"), I));
		PostesPolice.Emplace(Nom, PlaceOu(Nom, FVector(Taille.X * 0.4f, (I == 1 ? -1.f : 1.f) * 400.f, 0.f), 180.f));
	}
	// B8 : les vigiles (GARDE_3 à GARDE_6 ; GARDE_1 et 2 sont les places des policiers postés de la police IA)
	const TArray<FString> Modeles = HotPointVilleTables::Liste(LigneVigile.modeles);
	const FTransform Sortie = PlaceOu(TEXT("PORTE_SERVICE"), FVector(-Taille.X * 0.5f + 60.f, Taille.Y * 0.4f, 0.f), 180.f);
	for (int32 I = 0; I < Ligne.vigiles; ++I)
	{
		const FName Nom(*FString::Printf(TEXT("GARDE_%d"), I + 3));
		const FVector Defaut(Taille.X * (I < 2 ? 0.3f : 0.12f), (I % 2 == 0 ? -1.f : 1.f) * Taille.Y * 0.3f, 0.f);
		const FTransform Place = PlaceOu(Nom, Defaut, 0.f);
		AHotPointEmploye* Vigile = Monde->SpawnActor<AHotPointEmploye>(AHotPointEmploye::StaticClass(), Place.GetLocation(), Place.Rotator(), Parametres);
		if (Vigile)
		{
			const FString Modele = Modeles.IsEmpty() ? FString() : Modeles[I % Modeles.Num()];
			Vigile->Initialiser(this, TEXT("VIGILE"), Modele, Place, Sortie, TEXT("Vigile"));
			Vigile->SetGraine(Hasard.RandHelper(1 << 20));
			Vigiles.Add(Vigile);
		}
	}
}

void AHotPointBanque::ReglerPourTest(const FHotPointLigneBanque& InLigne)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Ligne = InLigne;
	if (Porte) { Porte->Initialiser(this, Ligne); }
	if (Tiroir) { Tiroir->Initialiser(this, EHotPointPointBanque::TiroirDirecteur, Ligne, Ligne.tiroir_modele.IsEmpty() ? FString(TEXT("/Game/ModularBank/Models/Props/SM_File_Cabinet")) : Ligne.tiroir_modele); }
	if (Coffret) { Coffret->Initialiser(this, EHotPointPointBanque::CoffretElectrique, Ligne, TEXT("/Game/QAPoliceStation/Meshes/Props/SM_Cabinet")); }
}

bool AHotPointBanque::AlarmeSonore() const
{
	return HotPointVille::TempsServeur(GetWorld()) < SonoreJusquaS;
}

bool AHotPointBanque::EstDedans(const FVector& Position) const
{
	return Lieu && Lieu->EstPoseConnue() && (BoitesDedans.Num() > 0 ? HotPointLieuxGeometrie::EstDansVolumes(Lieu->GetPose(), BoitesDedans, Position)
		: HotPointLieuxGeometrie::EstDansPose(Lieu->GetPose(), Position));
}

int32 AHotPointBanque::ZoneDe(const FVector& Position) const
{
	if (!EstDedans(Position))
	{
		return 0;
	}
	if (BoitesPrivees.Num() > 0 || BoitesCoffres.Num() > 0)
	{
		return HotPointLieuxGeometrie::EstDansVolumes(Lieu->GetPose(), BoitesCoffres, Position) ? 3
			: (HotPointLieuxGeometrie::EstDansVolumes(Lieu->GetPose(), BoitesPrivees, Position) ? 2 : 1);
	}
	const float X = Lieu->GetPose().Repere.InverseTransformPosition(Position).X;
	return X > XPrivee ? 1 : (X > XCoffres ? 2 : 3);
}

void AHotPointBanque::ServeurAlarme(AActor* Auteur, FName Acte, bool bSonore)
{
	if (!HasAuthority() || !Lieu)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	// une sonore pendant une silencieuse : elle se met à sonner ; sinon une alarme par visite (R6)
	if (bSonore && !AlarmeSonore())
	{
		FlushNetDormancy();
		SonoreJusquaS = Maintenant + AlarmeSonoreS;
	}
	if (bAlarmeDeLaVisite)
	{
		return;
	}
	bAlarmeDeLaVisite = true;
	++NbAlarmes;
	// le crime d'alarme dans le lieu : la fouille ouvre la visite et la recharge (15 min) ; la piste prévient la police (B7)
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Alarme, Auteur, this, GetActorLocation(), Acte, 0.f, !bSonore);
	UE_LOG(LogHotPointVille, Log, TEXT("Banque %s : alarme %s (%s)"), *Lieu->GetNomLieu().ToString(), bSonore ? TEXT("sonore") : TEXT("silencieuse"), *GetNameSafe(Auteur));
}

void AHotPointBanque::ServeurApprendreCode(AActor* Bandit)
{
	if (Bandit)
	{
		CodesConnus.Add(Bandit);
	}
}

bool AHotPointBanque::ConnaitLeCode(const AActor* Bandit) const
{
	return Bandit && CodesConnus.Contains(const_cast<AActor*>(Bandit));
}

void AHotPointBanque::ServeurCouperCameras()
{
	const double Jusqua = HotPointVille::TempsServeur(GetWorld()) + Ligne.coffret_coupure_s;
	for (AHotPointCameraVille* C : Cameras)
	{
		if (C)
		{
			C->ServeurCouper(Jusqua);
		}
	}
	for (AHotPointFaisceau* F : Faisceaux)
	{
		if (F) { F->ServeurCouper(nullptr); } // coupure_s de Dispositifs.csv (3 min) : ils reviennent avant les caméras
	}
}

void AHotPointBanque::SurPorteOuverte(bool bParLeCode, AActor* Auteur)
{
	// le code est oublié de tous à l'ouverture (B13)
	CodesConnus.Reset();
	// la nuit, le contact de la porte prévient en silence alarme_ouverture_nuit_s plus tard, quoi qu'il arrive (B13)
	if (!bOuverte)
	{
		TWeakObjectPtr<AHotPointBanque> Moi(this);
		TWeakObjectPtr<AActor> Qui(Auteur);
		GetWorldTimerManager().SetTimer(MinuterieAlarmeNuit, FTimerDelegate::CreateLambda([Moi, Qui]()
		{
			if (AHotPointBanque* B = Moi.Get())
			{
				B->ServeurAlarme(Qui.Get(), NAME_None, false);
			}
		}), FMath::Max(0.1f, Ligne.alarme_ouverture_nuit_s), false);
	}
}

bool AHotPointBanque::UnVigileVoit(const AActor* Bandit) const
{
	if (!Bandit || LigneVigile.vue_portee_m <= 0.f)
	{
		return false;
	}
	for (const AHotPointEmploye* V : Vigiles)
	{
		// IsValid : un vigile détruit reste dans la liste jusqu'au ménage du moteur, il ne doit plus rien voir
		if (IsValid(V) && V->Voit(Bandit->GetActorLocation() + FVector(0.f, 0.f, 40.f), LigneVigile.vue_cone_deg, LigneVigile.vue_portee_m, Bandit))
		{
			return true;
		}
	}
	return false;
}

void AHotPointBanque::Controler()
{
	UWorld* Monde = GetWorld();
	if (!HasAuthority() || !Monde || !Lieu)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(Monde);
	const float DeltaS = DernierControleS < 0.0 ? ControleBanqueS : static_cast<float>(Maintenant - DernierControleS);
	DernierControleS = Maintenant;

	// B2 : les horaires (l'horloge commune ; sans horloge : ouverte)
	float Heure = 12.f;
	const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
	const bool bConnue = Horloge && Horloge->Heure(Heure);
	const bool bOuverteMaintenant = (!bConnue || UHotPointHorloge::DansLaPlage(Heure, Ligne.ouvert_de_h, Ligne.ouvert_a_h))
		&& !(Lieu->EstEnVisite() && !Lieu->EstVisiteOuverte());
	if (bOuverteMaintenant != bOuverte)
	{
		FlushNetDormancy();
		bOuverte = bOuverteMaintenant;
	}
	// les policiers postés suivent les heures d'ouverture (B2 ; pas pendant une visite fermée : la banque est fermée)
	if (PostesDeclares != (bOuverte ? 1 : 0))
	{
		DeclarerPostesPolice(bOuverte);
	}

	// B16 : la fin de la recharge remet tout à zéro (porte refermée, codes oubliés, tiroir et coffret remis)
	const bool bVisite = Lieu->EstEnVisite();
	if (bVisitePrecedente && !bVisite)
	{
		bAlarmeDeLaVisite = false;
		Jauges.Reset();
		Violents.Reset();
		Sommations.Reset();
		CodesConnus.Reset();
		if (Porte) { Porte->ServeurFermer(); }
		if (Tiroir) { Tiroir->ServeurRemettre(); }
		if (Coffret) { Coffret->ServeurRemettre(); }
		GetWorldTimerManager().ClearTimer(MinuterieAlarmeNuit);
	}
	bVisitePrecedente = bVisite;

	ControlerVigiles(Maintenant);
	ControlerZones(DeltaS);
	Monde->GetTimerManager().SetTimer(MinuterieControle, this, &AHotPointBanque::Controler, ControleBanqueS, false);
}

void AHotPointBanque::DeclarerPostesPolice(bool bOuverts)
{
	if (!HasAuthority() || !Lieu)
	{
		return;
	}
	PostesDeclares = bOuverts ? 1 : 0;
	UHotPointPolice* Police = UHotPointPolice::Get(this);
	for (const TPair<FName, FTransform>& Poste : PostesPolice)
	{
		DefinirPostePolice(Police, Lieu->GetNomLieu(), Poste.Key, Poste.Value, bOuverts);
	}
}

void AHotPointBanque::ControlerZones(float DeltaS)
{
	// B6 : un bandit vu dans la zone privée ou la salle des coffres (par un vigile, un guichetier ou une caméra) : sa jauge monte ;
	// pleine, l'alarme silencieuse part (une par visite) et il devient recherché (Alarme, CAMBRIOLAGE)
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (!HotPointActeur::Joueur(*It)) { continue; }
		APawn* Perso = *It;
		if (!HotPointVille::EstBandit(Perso) || !HotPointVille::EstLibreAPied(Perso) || ZoneDe(Perso->GetActorLocation()) < 2)
		{
			Jauges.Remove(Perso);
			continue;
		}
		bool bVu = UnVigileVoit(Perso);
		for (const AHotPointCameraVille* C : Cameras)
		{
			bVu |= C && C->Filme(Perso->GetActorLocation() + FVector(0.f, 0.f, 40.f), Perso);
		}
		for (const AHotPointCommerce* G : Guichets)
		{
			const AHotPointEmploye* E = G ? G->GetEmploye() : nullptr;
			bVu |= E && E->Voit(Perso->GetActorLocation() + FVector(0.f, 0.f, 40.f), 120.f, 15.f, Perso);
		}
		float& Jauge = Jauges.FindOrAdd(Perso);
		Jauge = bVu ? Jauge + DeltaS : FMath::Max(0.f, Jauge - DeltaS * 0.5f);
		if (Jauge >= Ligne.jauge_zone_s)
		{
			ServeurAlarme(Perso, TEXT("CAMBRIOLAGE"), false);
		}
	}
}

void AHotPointBanque::ControlerVigiles(double Maintenant)
{
	FHotPointLigneArme Pistolet;
	const float Degats = HotPointTablesJeu::TrouverArme(TEXT("PISTOLET"), Pistolet) ? Pistolet.DegatsDe(true) : 12.f;
	for (int32 Rang = 0; Rang < Vigiles.Num(); ++Rang)
	{
		AHotPointEmploye* Vigile = Vigiles[Rang];
		if (!IsValid(Vigile) || !Vigile->EstVivant())
		{
			continue;
		}
		const bool bDeService = bOuverte || Rang < Ligne.vigiles_nuit;
		// postés de 9 h à 17 h (la banque fermée libère la place : décision 7 B) ; jamais retirés en pleine riposte
		const bool bEnRiposte = CiblesVigiles.Contains(Vigile);
		Vigile->ServeurRonde(bOuverte ? 0.f : Ligne.vigile_ronde_s);
		if (!bDeService && !bEnRiposte && Vigile->GetEtat() != EHotPointEtatEmploye::Absent)
		{
			Vigile->ServeurChangerEtat(EHotPointEtatEmploye::Absent);
			continue;
		}
		if (bDeService && Vigile->GetEtat() == EHotPointEtatEmploye::Absent)
		{
			Vigile->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
		}
		if (!Vigile->EstPresent())
		{
			continue;
		}
		// B8, revu par T60 : il tire sur un bandit qui met quelqu'un en joue, ou violent, qu'il voit ; l'arme baissée : il le somme
		TWeakObjectPtr<AActor>* Cible = CiblesVigiles.Find(Vigile);
		AActor* Vise = Cible ? Cible->Get() : nullptr;
		const APawn* PersoVise = HotPointActeur::Joueur(Vise);
		const double* Debut = DebutRiposte.Find(Vigile);
		if (Vise && (!PersoVise || HotPointActeur::Neutralise(PersoVise) || HotPointActeur::ATerre(PersoVise) || !EstDedans(Vise->GetActorLocation())
			|| (Debut && Maintenant - *Debut > LigneVigile.riposte_max_s)))
		{
			CiblesVigiles.Remove(Vigile);
			DebutRiposte.Remove(Vigile);
			Vigile->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
			Vise = nullptr;
		}
		if (const TWeakObjectPtr<AActor>* Tenu = EnRespect.Find(Vigile))
		{
			const APawn* P = HotPointActeur::Joueur(Tenu->Get());
			if (Vise || !P || !HotPointVille::ArmeAFeuEnMain(P) || !HotPointVille::EstLibreAPied(P) || !EstDedans(P->GetActorLocation()))
			{
				EnRespect.Remove(Vigile);
				if (!Vise) { Vigile->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste); }
			}
		}
		if (!Vise)
		{
			for (TActorIterator<APawn> It(GetWorld()); It; ++It)
			{
				if (!HotPointActeur::Joueur(*It)) { continue; }
				APawn* Perso = *It;
				if (!HotPointVille::EstBandit(Perso) || !HotPointVille::EstLibreAPied(Perso) || !EstDedans(Perso->GetActorLocation()))
				{
					continue;
				}
				const bool bMenace = HotPointActeur::EnJoue(Perso) || Violents.Contains(Perso);
				if (!bMenace && HotPointVille::ArmeAFeuEnMain(Perso) && Vigile->Voit(Perso->GetActorLocation() + FVector(0.f, 0.f, 40.f), LigneVigile.vue_cone_deg, LigneVigile.vue_portee_m, Perso))
				{
					Sommer(Vigile, Perso, Maintenant);
				}
				if (bMenace && Vigile->Voit(Perso->GetActorLocation() + FVector(0.f, 0.f, 40.f), LigneVigile.vue_cone_deg, LigneVigile.vue_portee_m, Perso))
				{
					Vise = Perso;
					CiblesVigiles.Add(Vigile, Perso);
					DebutRiposte.Add(Vigile, Maintenant);
					ProchainTir.Add(Vigile, Maintenant + LigneVigile.degainer_s);
					Vigile->ServeurChangerEtat(EHotPointEtatEmploye::Riposte, Perso);
					// un vigile qui voit une arme donne l'alerte (B8)
					ServeurAlarme(Perso, NAME_None, false);
					break;
				}
			}
		}
		if (Vise)
		{
			double& Prochain = ProchainTir.FindOrAdd(Vigile);
			if (Maintenant >= Prochain)
			{
				Prochain = Maintenant + CadenceVigileS;
				if (Vigile->Voit(Vise->GetActorLocation() + FVector(0.f, 0.f, 40.f), 160.f, LigneVigile.vue_portee_m * 1.5f, Vise))
				{
					Vigile->ServeurTirer(Vise, LigneVigile.precision_pct, Degats);
				}
			}
		}
	}
}

void AHotPointBanque::Sommer(AHotPointEmploye* Vigile, APawn* Bandit, double Maintenant)
{
	const float Laisse = HotPointPisteDonnees::Reglage(TEXT("arme_sommation_s"), 6.f);
	if (!EnRespect.Contains(Vigile))
	{
		EnRespect.Add(Vigile, Bandit);
		Vigile->ServeurChangerEtat(EHotPointEtatEmploye::Riposte, Bandit); // l'arme au poing, sans tirer
	}
	FSommation* S = Sommations.Find(Bandit);
	if (!S)
	{
		S = &Sommations.Add(Bandit);
		S->DepuisS = Maintenant;
		if (UHotPointProcedure* Ecran = UHotPointProcedure::De(Bandit)) { Ecran->ServeurDire(FString::Printf(TEXT("VIGILE : RANGE TON ARME (%.0f s)"), Laisse), Laisse); }
	}
	if (S->bAlerte || Maintenant - S->DepuisS < Laisse || !Lieu) { return; }
	S->bAlerte = true;
	// il n'a encore rien volé : la police est prévenue en silence, sans chaleur (la règle de l'arme sortie)
	if (UHotPointArmeSortie* Sortie = UHotPointArmeSortie::Get(this)) { Sortie->ServeurRendreRecherche(Bandit); }
	if (UHotPointPiste* Piste = UHotPointPiste::Get(this))
	{
		FHotPointSignalement A;
		A.Source = TEXT("ALARME_SILENCIEUSE");
		A.Suspect = Bandit->GetPlayerState();
		A.Position = Bandit->GetActorLocation();
		A.Lieu = Lieu->GetNomLieu();
		A.Description = TEXT("arme visible");
		A.Emetteur = Vigile;
		if (A.Suspect) { Piste->ServeurSignaler(A); }
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Banque %s : arme gardée en main malgré la sommation, alarme silencieuse (%s)"), *Lieu->GetNomLieu().ToString(), *GetNameSafe(Bandit));
}

void AHotPointBanque::SurCrime(const FHotPointCrime& Crime)
{
	if (!Lieu || !Crime.Auteur || !EstDedans(Crime.Lieu))
	{
		return;
	}
	// une violence dans la banque (tir, coup, braquage) : les vigiles tirent sur son auteur (B8)
	if (Crime.Type == EHotPointTypeCrime::Tir || Crime.Type == EHotPointTypeCrime::Coup || Crime.Acte == TEXT("BRAQUAGE_GERANT"))
	{
		if (HotPointVille::EstBandit(Crime.Auteur))
		{
			Violents.Add(Crime.Auteur);
		}
	}
	// B25 : le guichetier menacé donne le code : il l'entre lui-même ; temporisation et alarme silencieuse aussitôt
	if (Crime.Acte == TEXT("MENACE_EMPLOYE_CLE") && Porte && !Porte->EstOuverte())
	{
		for (const AHotPointCommerce* G : Guichets)
		{
			if (G && Crime.Victime == G->GetEmploye())
			{
				Porte->ServeurTemporisation(Crime.Auteur);
				ServeurAlarme(Crime.Auteur, NAME_None, false);
				break;
			}
		}
	}
}

FHotPointInfoInteraction AHotPointBanque::InfoSurEmploye(const AHotPointEmploye* Employe, const APawn* Acteur) const
{
	// un vigile ne se braque pas à la touche E (il se tient en joue et se tue comme tout PNJ)
	return FHotPointInfoInteraction();
}

void AHotPointBanque::EmployeTouche(AHotPointEmploye* Employe, AActor* Auteur)
{
	// touché : il riposte sur son agresseur et donne l'alerte
	if (!Employe || !HotPointVille::EstBandit(Auteur))
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	Violents.Add(Auteur);
	CiblesVigiles.Add(Employe, Auteur);
	DebutRiposte.Add(Employe, Maintenant);
	ProchainTir.Add(Employe, Maintenant + LigneVigile.degainer_s * 0.5f);
	Employe->ServeurChangerEtat(EHotPointEtatEmploye::Riposte, Auteur);
	ServeurAlarme(Auteur, NAME_None, false);
}

void AHotPointBanque::EmployeMort(AHotPointEmploye* Employe, AActor* Auteur)
{
	// un vigile tué : CIVIL_TUE (10, violence) ; son corps reste le temps des corps (S4 : scène de crime)
	CiblesVigiles.Remove(Employe);
	if (Auteur)
	{
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Auteur, Employe, Employe->GetActorLocation(), TEXT("CIVIL_TUE"));
		Violents.Add(Auteur);
	}
	ServeurAlarme(Auteur, NAME_None, false);
}

void AHotPointBanque::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	if (!bVisuels)
	{
		ConstruireVisuels();
	}
	// la porte de devant de la coque du pack (posée par la carte, chargée avec ses cellules) : ouverte chez chaque machine
	if (!Kit.bPortesOuvertes && !Kit.PortesAOuvrir.IsEmpty() && RacineLieu && GetWorld() && GetWorld()->GetTimeSeconds() >= ProchainPorteS)
	{
		ProchainPorteS = GetWorld()->GetTimeSeconds() + 2.0;
		HotPointDecor::OuvrirPortes(RacineLieu, Kit);
	}
	// les caisses des guichets et les 6 coffres individuels de la fouille, habillés (B5, B14 : SM_Vault_Box, caisses)
	if (bVisuels && !bHabille && Lieu && GetNetMode() != NM_DedicatedServer)
	{
		bHabille = HotPointDecor::HabillerObjectifs(this, Racine, Lieu, HotPointVilleTables::MobilierDe(Lieu->GetPose().Ligne.type, Lieu->GetNomLieu(), true), Habillages);
	}
	// les articles du mobilier (liasses sur les tables, papiers) posés sur leur vraie géométrie, un peu après le mobilier
	if (bVisuels && !bProduits && GetNetMode() != NM_DedicatedServer && Lieu && GetWorld())
	{
		const double Maintenant = GetWorld()->GetTimeSeconds();
		if (VisuelsDepuisS < 0.0)
		{
			VisuelsDepuisS = Maintenant;
		}
		else if (Maintenant - VisuelsDepuisS >= 0.4)
		{
			bProduits = true;
			HotPointDecor::Construire(this, RacineLieu, Lieu->GetPose().TailleCm, HotPointVilleTables::MobilierDe(Lieu->GetPose().Ligne.type, Lieu->GetNomLieu(), true),
				Lieu->GetNomLieu(), Decor, true);
		}
	}
	if (Sonnerie)
	{
		const bool bSonne = AlarmeSonore();
		if (bSonne != bSonneAffiche)
		{
			bSonneAffiche = bSonne;
			Sonnerie->Definir(bSonne, 100.f);
		}
	}
}
