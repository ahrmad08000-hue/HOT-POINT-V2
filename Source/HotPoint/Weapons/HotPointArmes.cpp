// Les armes d'un personnage : voir HotPointArmes.h

#include "Weapons/HotPointArmes.h"
#include "Police/HotPointPolicierIA.h"
#include "Player/HotPointPersonnage.h"
#include "Weapons/HotPointArmeAuSol.h"
#include "Weapons/HotPointArmesVisuel.h"
#include "Weapons/HotPointCibleBalle.h"
#include "Weapons/HotPointGrenades.h"
#include "Weapons/HotPointSante.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointTablesJeu.h"
#include "Prison/HotPointArrestation.h"
#include "Sac/HotPointSacContenu.h"
#include "Sac/HotPointSacs.h"
#include "HotPoint.h"
#include "AIController.h"
#include "CollisionQueryParams.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"
#include "Misc/ScopeExit.h"
#include "Net/UnrealNetwork.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Weapons/HotPointBalleVitres.h"
#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Circulation/HotPointVoitureCirculation.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

namespace
{
	/** Les dégâts relevés du GDD maître §9 sont ceux des joueurs ; une arme tenue par une IA garde les anciens (T132) */
	bool ArmeTenueParUneIA(const AActor* Tireur)
	{
		const APawn* Pion = Cast<APawn>(Tireur);
		return Pion && Cast<AAIController>(Pion->GetController()) != nullptr;
	}

	/** Le nom de la matière touchée → la famille d'impact (matière physique, sinon nom du maillage ou de l'acteur) */
	EHotPointSurfaceBalle SurfaceDe(const FHitResult& Touche)
	{
		FString Noms;
		if (const UPhysicalMaterial* Matiere = Touche.PhysMaterial.Get())
		{
			Noms += Matiere->GetName();
		}
		if (const UPrimitiveComponent* Composant = Touche.GetComponent())
		{
			Noms += TEXT(" ") + Composant->GetName();
			if (const UMaterialInterface* M = Composant->GetMaterial(0))
			{
				Noms += TEXT(" ") + M->GetName();
			}
		}
		if (const AActor* Acteur = Touche.GetActor())
		{
			Noms += TEXT(" ") + Acteur->GetClass()->GetName() + TEXT(" ") + Acteur->GetName();
		}
		const auto Contient = [&Noms](std::initializer_list<const TCHAR*> Mots)
		{
			for (const TCHAR* Mot : Mots)
			{
				if (Noms.Contains(Mot, ESearchCase::IgnoreCase))
				{
					return true;
				}
			}
			return false;
		};
		if (Contient({ TEXT("Verre"), TEXT("Vitre"), TEXT("Glass"), TEXT("Window"), TEXT("Vitrine") }))
		{
			return EHotPointSurfaceBalle::Verre;
		}
		if (Contient({ TEXT("Voiture"), TEXT("Vehic"), TEXT("Metal"), TEXT("Steel"), TEXT("Iron"), TEXT("Container"), TEXT("Conteneur"), TEXT("Grille"), TEXT("Poubelle"), TEXT("Panneau"), TEXT("Sign") }))
		{
			return EHotPointSurfaceBalle::Metal;
		}
		if (Contient({ TEXT("Bois"), TEXT("Wood"), TEXT("Plank"), TEXT("Crate"), TEXT("Palette"), TEXT("Table"), TEXT("Chair"), TEXT("Chaise"), TEXT("Porte"), TEXT("Door") }))
		{
			return EHotPointSurfaceBalle::Bois;
		}
		return EHotPointSurfaceBalle::Beton;
	}
}

UHotPointArmes::UHotPointArmes()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
	Arme = HotPointTablesJeu::NomCouteau();
	Emplacement1 = HotPointTablesJeu::NomCouteau();
	Emplacement2 = HotPointTablesJeu::NomPistolet();
}

UHotPointArmes* UHotPointArmes::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointArmes>() : nullptr;
}

void UHotPointArmes::BeginPlay()
{
	Super::BeginPlay();

	bTirValide = HotPointTablesJeu::TrouverTir(Tir);
	if (!bTirValide)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Armes de '%s' : ligne TIR introuvable (Data/Tir.csv) : valeurs par défaut"), *GetOwner()->GetName());
	}

	if (GetOwner()->HasAuthority())
	{
		ServeurKitDepart();
		SelVie = FMath::Rand();
		// les grenades (stock, lancer, étourdissement) : un composant à part, posé ici par le serveur et répliqué
		if (!UHotPointGrenades::De(GetOwner()))
		{
			UHotPointGrenades* Grenades = NewObject<UHotPointGrenades>(GetOwner(), TEXT("Grenades"));
			Grenades->RegisterComponent();
		}
	}

	if (APawn* Pion = Cast<APawn>(GetOwner()))
	{
		Pion->ReceiveRestartedDelegate.AddDynamic(this, &UHotPointArmes::SurRedemarrage);
		BrancherEntrees();
	}

	// l'affichage : bras, arme, étuis, effets, sons, écran (rien sur un serveur dédié : personne ne regarde)
	if (GetNetMode() != NM_DedicatedServer && !Visuel)
	{
		Visuel = NewObject<UHotPointArmesVisuel>(GetOwner(), TEXT("ArmesVisuel"));
		Visuel->RegisterComponent();
	}
}

void UHotPointArmes::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(DelaiRechargement);
	}
	Super::EndPlay(Raison);
}

void UHotPointArmes::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointArmes, Arme);
	DOREPLIFETIME(UHotPointArmes, Emplacement1);
	DOREPLIFETIME(UHotPointArmes, Emplacement2);
	DOREPLIFETIME_CONDITION(UHotPointArmes, Chargeur, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, ChargeurAutre, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, ReserveLegere, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, ReserveLourde, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, bRecharge, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, bVisee, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(UHotPointArmes, SelVie, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHotPointArmes, DernierNumeroTraite, COND_OwnerOnly);
}

bool UHotPointArmes::TrouverLigneArme(FName Nom, FHotPointLigneArme& LigneOut) const
{
	return !Nom.IsNone() && HotPointTablesJeu::TrouverArme(Nom, LigneOut);
}

bool UHotPointArmes::EstArmeAFeu() const
{
	FHotPointLigneArme L;
	return TrouverLigneArme(L) && L.chargeur > 0;
}

int32 UHotPointArmes::GetIndexEnMain() const
{
	if (Arme.IsNone())
	{
		return -1;
	}
	return Emplacement1 == Arme ? 0 : (Emplacement2 == Arme ? 1 : -1);
}

bool UHotPointArmes::LireTir(FName Nom, FHotPointLigneArmeTir& Out) const
{
	return HotPointArmesDonnees::TrouverTir(Nom, Out);
}

int32 UHotPointArmes::GetChargeur() const
{
	FHotPointLigneArme L;
	if (TrouverLigneArme(L) && L.chargeur > 0)
	{
		return Chargeur;
	}
	const int32 EnMain = GetIndexEnMain();
	FHotPointLigneArme Autre;
	return (EnMain >= 0 && TrouverLigneArme(GetEmplacement(1 - EnMain), Autre) && Autre.chargeur > 0) ? ChargeurAutre : 0;
}

int32 UHotPointArmes::GetReserveCalibre(FName Calibre) const
{
	return Calibre == TEXT("LOURD") ? ReserveLourde : (Calibre == TEXT("LEGER") ? ReserveLegere : 0);
}

int32& UHotPointArmes::ReserveDe(FName Calibre)
{
	static int32 Rien = 0;
	Rien = 0;
	return Calibre == TEXT("LOURD") ? ReserveLourde : (Calibre == TEXT("LEGER") ? ReserveLegere : Rien);
}

// ============================================================================================================
// L'historique des positions (serveur) et le tir automatique (joueur local)
// ============================================================================================================

void UHotPointArmes::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	if (!Proprietaire || !Monde)
	{
		return;
	}
	if (Proprietaire->HasAuthority())
	{
		const double Maintenant = Monde->GetTimeSeconds();
		Historique.Add({ Maintenant, Proprietaire->GetActorLocation() });
		const double Garde = bTirValide ? FMath::Max(0.1f, Tir.historique_s) : 1.0;
		int32 Perimes = 0;
		while (Perimes + 1 < Historique.Num() && Historique[Perimes + 1].Temps < Maintenant - Garde)
		{
			++Perimes;
		}
		if (Perimes > 0)
		{
			Historique.RemoveAt(0, Perimes, EAllowShrinking::No);
		}
	}

	// le tir automatique tant que le clic est tenu (chez le joueur local seulement : le serveur ne reçoit que des tirs)
	const APawn* Pion = Cast<APawn>(Proprietaire);
	if (bAppuiPrincipal && Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled())
	{
		FHotPointLigneArmeTir T;
		if (LireTir(GetArmeAffichee(), T) && HotPointArmesDonnees::EstAuto(T))
		{
			TenterTirLocal();
		}
	}
	// une demande de changement d'arme qui n'a pas abouti (refusée) n'est plus affichée après 1 s
	if (!ArmeDemandee.IsNone() && (ArmeDemandee == Arme || Monde->GetTimeSeconds() - ArmeDemandeeS > 1.0))
	{
		ArmeDemandee = NAME_None;
	}
}

FVector UHotPointArmes::PositionA(double Temps) const
{
	const AActor* Proprietaire = GetOwner();
	if (Historique.Num() == 0 || !Proprietaire)
	{
		return Proprietaire ? Proprietaire->GetActorLocation() : FVector::ZeroVector;
	}
	if (Temps <= Historique[0].Temps)
	{
		return Historique[0].Position;
	}
	if (Temps >= Historique.Last().Temps)
	{
		return Proprietaire->GetActorLocation();
	}
	for (int32 I = 1; I < Historique.Num(); ++I)
	{
		if (Temps <= Historique[I].Temps)
		{
			const FPositionNotee& Avant = Historique[I - 1];
			const FPositionNotee& Apres = Historique[I];
			const double Duree = Apres.Temps - Avant.Temps;
			const double Part = Duree > UE_DOUBLE_SMALL_NUMBER ? (Temps - Avant.Temps) / Duree : 1.0;
			return FMath::Lerp(Avant.Position, Apres.Position, Part);
		}
	}
	return Proprietaire->GetActorLocation();
}

double UHotPointArmes::TempsVueEstime() const
{
	const AActor* Proprietaire = GetOwner();
	const UWorld* Monde = GetWorld();
	if (!Proprietaire || !Monde)
	{
		return 0.0;
	}
	if (Proprietaire->HasAuthority())
	{
		return Monde->GetTimeSeconds();
	}
	// chez un client : l'heure du serveur telle qu'il l'estime (en retard d'un aller simple, comme la position des autres : T05b)
	const AGameStateBase* Etat = Monde->GetGameState();
	const double HeureServeur = Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
	const double DelaiVue = bTirValide ? Tir.vue_delai_s : 0.0;
	return HeureServeur - DelaiVue;
}

// ============================================================================================================
// Entrées (joueur local)
// ============================================================================================================

void UHotPointArmes::SurRedemarrage(APawn* Pion)
{
	BrancherEntrees();
}

void UHotPointArmes::BrancherEntrees()
{
	APawn* Pion = Cast<APawn>(GetOwner());
	UInputComponent* Entrees = Pion ? Pion->InputComponent : nullptr;
	if (!Entrees || EntreesBranchees.Get() == Entrees)
	{
		return;
	}
	// clic gauche = frapper ou tirer (tenu : automatique) ; clic droit = viser ; 1 et 2 = les deux armes portées ; molette = l'autre ; R
	Entrees->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &UHotPointArmes::AppuiPrincipal);
	Entrees->BindKey(EKeys::LeftMouseButton, IE_Released, this, &UHotPointArmes::RelachePrincipal);
	Entrees->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &UHotPointArmes::AppuiVisee);
	Entrees->BindKey(EKeys::RightMouseButton, IE_Released, this, &UHotPointArmes::RelacheVisee);
	Entrees->BindKey(EKeys::One, IE_Pressed, this, &UHotPointArmes::Touche1);
	Entrees->BindKey(EKeys::Two, IE_Pressed, this, &UHotPointArmes::Touche2);
	Entrees->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &UHotPointArmes::MoletteAutre);
	Entrees->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &UHotPointArmes::MoletteAutre);
	Entrees->BindKey(EKeys::R, IE_Pressed, this, &UHotPointArmes::Recharger);
	EntreesBranchees = Entrees;
}

void UHotPointArmes::AppuiPrincipal()
{
	FHotPointLigneArme L;
	if (TrouverLigneArme(GetArmeAffichee(), L) && L.chargeur > 0)
	{
		bAppuiPrincipal = true;
		TenterTirLocal();
		return;
	}
	Frapper();
}

void UHotPointArmes::RelachePrincipal()
{
	bAppuiPrincipal = false;
}

void UHotPointArmes::AppuiVisee()
{
	Viser(true);
}

void UHotPointArmes::RelacheVisee()
{
	Viser(false);
}

void UHotPointArmes::Touche1()
{
	ChoisirEmplacement(0);
}

void UHotPointArmes::Touche2()
{
	ChoisirEmplacement(1);
}

void UHotPointArmes::MoletteAutre()
{
	const FName Affichee = GetArmeAffichee();
	ChoisirEmplacement(Affichee == Emplacement1 ? 1 : 0);
}

FName UHotPointArmes::GetArmeAffichee() const
{
	return ArmeDemandee.IsNone() ? Arme : ArmeDemandee;
}

// ============================================================================================================
// L'état du personnage
// ============================================================================================================

bool UHotPointArmes::ServeurPeutAgir() const
{
	const AActor* Proprietaire = GetOwner();
	if (!Proprietaire || !GetWorld() || !Proprietaire->HasAuthority())
	{
		return false;
	}
	if (const UHotPointSante* Sante = Proprietaire->FindComponentByClass<UHotPointSante>())
	{
		if (Sante->EstATerre())
		{
			return false;
		}
	}
	// étourdi par une grenade de choc : ni tir, ni rechargement, ni changement d'arme (HotPointGrenades.h)
	if (UHotPointGrenades::EstEtourdi(Proprietaire))
	{
		return false;
	}
	return !Proprietaire->GetAttachParentActor() && !Proprietaire->IsHidden();
}

bool UHotPointArmes::MunitionsIllimitees() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	return Pion && Cast<AAIController>(Pion->GetController()) != nullptr;
}

bool UHotPointArmes::EstPolice() const
{
	if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(GetOwner()))
	{
		return Etat->GetEquipe() == EHotPointEquipe::Police;
	}
	return false;
}

bool UHotPointArmes::BalleDePoliceSansEffet(const AActor* Tireur, const AActor* Victime)
{
	if (!Tireur || !Victime)
	{
		return false;
	}
	// un policier : son état de joueur, ou un pion tenu par un policier IA
	auto EstPolicier = [](const AActor* A)
	{
		if (const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(A))
		{
			return Etat->GetEquipe() == EHotPointEquipe::Police;
		}
		const APawn* Pion = Cast<APawn>(A);
		return Pion && Cast<AHotPointPolicierIA>(Pion->GetController()) != nullptr;
	};
	if (!EstPolicier(Tireur) || EstPolicier(Victime))
	{
		return false;
	}
	// un joueur voleur : protégé tant qu'il n'est pas recherché ; tout autre personnage (civil, PNJ) : protégé
	const AHotPointEtatJoueur* EtatVictime = AHotPointEtatJoueur::De(Victime);
	return !EtatVictime || !EtatVictime->EstRecherche();
}

void UHotPointArmes::AppliquerFacteurVitesse()
{
	FHotPointLigneArme L;
	const UHotPointGrenades* Grenades = UHotPointGrenades::De(GetOwner());
	const float Facteur = (TrouverLigneArme(L) ? FMath::Clamp(L.vitesse_porteur_pct / 100.f, 0.1f, 1.f) : 1.f) * (Grenades ? Grenades->GetFacteurVitesse() : 1.f);
	if (UHotPointArrestation* Arrestation = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointArrestation>() : nullptr)
	{
		Arrestation->ServeurDefinirFacteurArme(Facteur);
	}
}

void UHotPointArmes::LireMouvement(float& Vitesse01, bool& bEnLAir) const
{
	Vitesse01 = 0.f;
	bEnLAir = false;
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Mouvement = Perso ? Perso->GetCharacterMovement() : nullptr;
	if (!Mouvement)
	{
		return;
	}
	bEnLAir = Mouvement->IsFalling();
	// la course du joueur : Joueur.csv ; on rapporte à 600 cm/s (une course), borné à 1
	Vitesse01 = FMath::Clamp(static_cast<float>(Mouvement->Velocity.Size2D()) / 600.f, 0.f, 1.f);
}

float UHotPointArmes::OuvertureA(double Temps, const FHotPointLigneArmeTir& T, float OuvertureDerniere, double DernierTirS) const
{
	const double Ecoule = FMath::Max(0.0, Temps - DernierTirS);
	return FMath::Max(0.f, OuvertureDerniere - static_cast<float>(Ecoule) * T.dispersion_retour_deg_s);
}

float UHotPointArmes::DispersionActuelle() const
{
	FHotPointLigneArmeTir T;
	if (!LireTir(GetArmeAffichee(), T) || !GetWorld())
	{
		return 0.f;
	}
	float Vitesse01 = 0.f;
	bool bEnLAir = false;
	LireMouvement(Vitesse01, bEnLAir);
	const bool bVise = EstEnVisee();
	const float Base = bVise ? T.dispersion_visee_deg : T.dispersion_hanche_deg;
	// le joueur local (même l'hôte) prédit avec son ouverture ; le serveur, pour un autre, avec la sienne
	const APawn* Pion = Cast<APawn>(GetOwner());
	const bool bJoueurLocal = Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled();
	const float Ouverture = bJoueurLocal
		? OuvertureA(GetWorld()->GetTimeSeconds(), T, OuvertureLocale, DernierTirLocalS)
		: OuvertureA(GetWorld()->GetTimeSeconds(), T, OuvertureServeur, DernierTirAnnonceS);
	return FMath::Min(T.dispersion_max_deg + Base, Base + T.dispersion_mouvement_deg * Vitesse01 + (bEnLAir ? T.dispersion_saut_deg : 0.f) + Ouverture);
}

FVector UHotPointArmes::DirectionDispersee(const FVector& Visee, uint16 Numero, int32 Plomb, float DispersionDeg, float ConePlombsDeg) const
{
	FVector Direction = Visee.GetSafeNormal();
	FRandomStream Flux(static_cast<int32>(HashCombine(static_cast<uint32>(SelVie), static_cast<uint32>(Numero) * 977u + static_cast<uint32>(Plomb) * 131u + 7u)));
	if (ConePlombsDeg > 0.f && Plomb > 0)
	{
		Direction = Flux.VRandCone(Direction, FMath::DegreesToRadians(ConePlombsDeg));
	}
	if (DispersionDeg > 0.f)
	{
		// la moitié des tirs dans le tiers central (répartition plus serrée au centre, comme les jeux de tir : CS2, Valorant)
		const float Rayon = FMath::DegreesToRadians(DispersionDeg) * FMath::Sqrt(Flux.FRand()) * (0.6f + 0.4f * Flux.FRand());
		Direction = Flux.VRandCone(Direction, FMath::Max(0.0001f, Rayon));
	}
	return Direction.GetSafeNormal();
}

bool UHotPointArmes::EstEnVisee() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	FHotPointLigneArme L;
	if (!TrouverLigneArme(GetArmeAffichee(), L) || L.chargeur <= 0)
	{
		return false;
	}
	if (Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled())
	{
		return bViseeLocale;
	}
	return bVisee;
}

// ============================================================================================================
// L'arme en main, les deux emplacements, ramasser et lâcher
// ============================================================================================================

void UHotPointArmes::ChoisirArme(FName NouvelleArme)
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}
	if (Proprietaire->HasAuthority())
	{
		ServeurChoisirArme(NouvelleArme);
	}
	else
	{
		ArmeDemandee = Porte(NouvelleArme) ? NouvelleArme : NAME_None;
		ArmeDemandeeS = GetWorld()->GetTimeSeconds();
		SortieLocaleS = ArmeDemandeeS;
		ServeurDemandeChoisirArme(NouvelleArme, TempsVueEstime());
	}
	if (Visuel && Porte(NouvelleArme))
	{
		Visuel->SortieLocale(NouvelleArme);
	}
}

void UHotPointArmes::ChoisirEmplacement(int32 Index)
{
	const FName Nom = GetEmplacement(Index);
	if (!Nom.IsNone() && Nom != GetArmeAffichee())
	{
		bAppuiPrincipal = false;
		ChoisirArme(Nom);
	}
}

void UHotPointArmes::ServeurDemandeChoisirArme_Implementation(FName NouvelleArme, double TempsVue)
{
	ServeurChoisirArme(NouvelleArme, TempsVue);
}

void UHotPointArmes::DiffuserSortie(const FHotPointLigneArme& L)
{
	// une arme à feu sortie dehors est un objet illégal (GAME_DESIGN §8) : recherché, sans chaleur ; rangée (couteau en main), rien
	// Sauf pour un policier IA : son arme de service n'est pas un délit. Depuis le lot A de la police (13/11) il dégaine pour riposter,
	// et chaque policier « commettait » ce délit juste après le tir du bandit (essai HotPoint.T05b.Reseau rouge, cause trouvée le 15/11).
	const APawn* Porteur = Cast<APawn>(GetOwner());
	if (Porteur && Cast<AHotPointPolicierIA>(Porteur->GetController()))
	{
		return;
	}
	if (L.chargeur > 0 && EstDehors())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			AActor* Proprietaire = GetOwner();
			Canal->DiffuserObjetIllegalSorti(Proprietaire, Arme);
			FHotPointCrime Crime;
			Crime.Type = EHotPointTypeCrime::ObjetIllegalSorti;
			Crime.Auteur = Proprietaire;
			Crime.Lieu = Proprietaire->GetActorLocation();
			Canal->DiffuserCrime(Crime);
		}
	}
}

void UHotPointArmes::PrendreEnMain(int32 Index, double InstantDemande)
{
	const FName Nom = GetEmplacement(Index);
	if (Nom.IsNone())
	{
		return;
	}
	AnnulerRechargement();
	if (Nom != Arme)
	{
		// le chargeur suit l'arme : celui de l'arme en main passe à « l'autre », et inversement
		Swap(Chargeur, ChargeurAutre);
		Arme = Nom;
	}
	const double Maintenant = GetWorld()->GetTimeSeconds();
	const double Borne = bTirValide ? Tir.rembobinage_max_s : 0.5;
	SortieS = InstantDemande < 0.0 ? Maintenant : FMath::Clamp(InstantDemande, Maintenant - Borne, Maintenant);
	SortieLocaleS = Maintenant;
	DebutRafaleS = -1.0e9;
	OuvertureServeur = 0.f;
	bVisee = bViseeDemandee && EstArmeAFeu();
	AppliquerFacteurVitesse();
}

bool UHotPointArmes::ServeurChoisirArme(FName NouvelleArme, double InstantDemande)
{
	if (!ServeurPeutAgir())
	{
		return false;
	}
	FHotPointLigneArme L;
	if (!HotPointTablesJeu::TrouverArme(NouvelleArme, L))
	{
		return false;
	}
	if (NouvelleArme == Arme)
	{
		return true;
	}
	if (!Porte(NouvelleArme))
	{
		// un policier IA reçoit son équipement du central : l'arme demandée lui est donnée (elle remplace celle en main)
		if (!MunitionsIllimitees())
		{
			return false;
		}
		return ServeurDonnerArme(NouvelleArme, -1, true);
	}
	PrendreEnMain(Emplacement1 == NouvelleArme ? 0 : 1, InstantDemande);
	DiffuserSortie(L);
	return true;
}

bool UHotPointArmes::ServeurDonnerArme(FName Nom, int32 ChargeurDonne, bool bPrendreEnMain)
{
	AActor* Proprietaire = GetOwner();
	FHotPointLigneArme L;
	if (!Proprietaire || !Proprietaire->HasAuthority() || !HotPointTablesJeu::TrouverArme(Nom, L))
	{
		return false;
	}
	const int32 Plein = FMath::Max(0, L.chargeur);
	const int32 Balles = L.chargeur > 0 ? (ChargeurDonne < 0 ? Plein : FMath::Clamp(ChargeurDonne, 0, Plein)) : 0;

	// déjà portée : ses balles vont dans la réserve de son calibre (rien ne tombe)
	if (Porte(Nom))
	{
		if (Balles > 0)
		{
			ServeurAjouterMunitions(L.calibre, Balles);
		}
		return true;
	}

	// un emplacement vide : elle y va
	const int32 Libre = Emplacement1.IsNone() ? 0 : (Emplacement2.IsNone() ? 1 : -1);
	const int32 EnMain = GetIndexEnMain();
	if (Libre >= 0)
	{
		(Libre == 0 ? Emplacement1 : Emplacement2) = Nom;
		DernierTirEmplacement[Libre] = -1.0e9;
		// un emplacement libre n'est jamais celui de l'arme en main : ses balles vont dans « l'autre » chargeur
		ChargeurAutre = Balles;
		if (bPrendreEnMain && ServeurPeutAgir())
		{
			PrendreEnMain(Libre, -1.0);
			DiffuserSortie(L);
		}
		return true;
	}

	// les deux emplacements pleins : elle remplace l'arme en main, qui tombe au sol avec son chargeur (GAME_DESIGN §6)
	const int32 Remplace = EnMain >= 0 ? EnMain : 0;
	const FName Ancienne = GetEmplacement(Remplace);
	FHotPointLigneArme LAncienne;
	const int32 ChargeurAncien = (Remplace == EnMain) ? Chargeur : ChargeurAutre;
	if (!Ancienne.IsNone() && !MunitionsIllimitees())
	{
		// un policier IA change d'équipement sans rien laisser au sol (sinon chaque changement sèmerait une arme pour les voleurs)
		Lacher(Ancienne, TrouverLigneArme(Ancienne, LAncienne) && LAncienne.chargeur > 0 ? ChargeurAncien : 0);
	}
	AnnulerRechargement();
	(Remplace == 0 ? Emplacement1 : Emplacement2) = Nom;
	DernierTirEmplacement[Remplace] = -1.0e9;
	if (Remplace == EnMain)
	{
		Chargeur = Balles;
		Arme = Nom;
		const double Maintenant = GetWorld()->GetTimeSeconds();
		SortieS = Maintenant;
		SortieLocaleS = Maintenant;
		DebutRafaleS = -1.0e9;
		OuvertureServeur = 0.f;
		AppliquerFacteurVitesse();
		DiffuserSortie(L);
	}
	else
	{
		ChargeurAutre = Balles;
	}
	return true;
}

AHotPointArmeAuSol* UHotPointArmes::Lacher(FName Nom, int32 ChargeurLache)
{
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	if (!Proprietaire || !Monde)
	{
		return nullptr;
	}
	const FVector Devant = Proprietaire->GetActorLocation() + Proprietaire->GetActorForwardVector() * 60.f;
	return AHotPointArmeAuSol::Poser(Monde, Nom, ChargeurLache, Devant, Proprietaire->GetActorRotation().Yaw + 90.f, Proprietaire);
}

bool UHotPointArmes::ServeurRamasser(AHotPointArmeAuSol* AuSol)
{
	AActor* Proprietaire = GetOwner();
	if (!AuSol || !AuSol->EstDisponible() || !ServeurPeutAgir())
	{
		return false;
	}
	const FHotPointLigneArmesReglages& R = HotPointArmesDonnees::Reglages();
	if (FVector::Dist(Proprietaire->GetActorLocation(), AuSol->GetActorLocation()) > R.ramasser_portee_cm + 100.f)
	{
		return false;
	}
	// un policier saisit l'arme : elle part aux scellés (S6), il ne la garde pas
	if (EstPolice())
	{
		if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
		{
			FHotPointContenuSac Contenu;
			FHotPointCaseSac Case;
			Case.Objet = AuSol->GetArme();
			Case.Quantite = 1;
			Case.bButin = false;
			Contenu.Cases.Add(Case);
			Sacs->Sceller(Contenu, TEXT("ARME_SAISIE"), Proprietaire, AuSol->GetActorLocation());
		}
		AuSol->Retirer();
		return true;
	}
	const FName Nom = AuSol->GetArme();
	const int32 Balles = AuSol->GetChargeur();
	AuSol->Retirer();
	return ServeurDonnerArme(Nom, Balles, true);
}

void UHotPointArmes::ServeurKitDepart()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	AnnulerRechargement();
	Emplacement1 = HotPointTablesJeu::NomCouteau();
	Emplacement2 = HotPointTablesJeu::NomPistolet();
	DernierTirEmplacement[0] = DernierTirEmplacement[1] = -1.0e9;
	Arme = Emplacement1;
	Chargeur = 0;
	FHotPointLigneArme Pistolet;
	FHotPointLigneMunitions Legeres;
	FHotPointLigneMunitions Lourdes;
	if (HotPointTablesJeu::TrouverArme(HotPointTablesJeu::NomPistolet(), Pistolet) && HotPointTablesJeu::TrouverMunitions(Pistolet.calibre, Legeres))
	{
		// le pistolet de réapparition (GAME_DESIGN §6) : rangé, chargeur plein, le reste des munitions de départ en réserve
		ChargeurAutre = FMath::Clamp(Pistolet.chargeur, 0, Legeres.depart);
		ReserveLegere = FMath::Clamp(Legeres.depart - ChargeurAutre, 0, Legeres.plafond);
	}
	else
	{
		UE_LOG(LogHotPoint, Error, TEXT("Armes de '%s' : ligne PISTOLET ou son calibre introuvable (Data/Armes.csv, Data/Munitions.csv)"), *GetOwner()->GetName());
	}
	ReserveLourde = HotPointTablesJeu::TrouverMunitions(TEXT("LOURD"), Lourdes) ? FMath::Clamp(Lourdes.depart, 0, Lourdes.plafond) : 0;
	bVisee = false;
	AppliquerFacteurVitesse();
}

int32 UHotPointArmes::ServeurRecevoirButin(APawn* Bandit, FName Categorie, FName Objet, int32 Quantite)
{
	UHotPointArmes* Armes = De(Bandit);
	if (!Armes || !Bandit->HasAuthority() || Quantite <= 0)
	{
		return Quantite;
	}
	if (Categorie == TEXT("MUNITIONS"))
	{
		return Quantite - Armes->ServeurAjouterMunitions(Objet, Quantite);
	}
	if (Categorie != TEXT("ARME"))
	{
		return Quantite;
	}
	FHotPointLigneArme L;
	if (!HotPointTablesJeu::TrouverArme(Objet, L))
	{
		return Quantite;
	}
	const int32 Reserve = FMath::Max(0, HotPointArmesDonnees::Reglages().chargeurs_trouves) * FMath::Max(0, L.chargeur);
	for (int32 I = 0; I < Quantite; ++I)
	{
		// un emplacement libre ou la même arme : prise ; deux armes déjà portées : posée à ses pieds (il choisit de la prendre, E)
		const bool bPlace = Armes->Porte(Objet) || Armes->Emplacement1.IsNone() || Armes->Emplacement2.IsNone();
		if (bPlace)
		{
			Armes->ServeurDonnerArme(Objet, -1, false);
		}
		else
		{
			AHotPointArmeAuSol::Poser(Bandit->GetWorld(), Objet, L.chargeur, Bandit->GetActorLocation() + Bandit->GetActorForwardVector() * 50.f, Bandit->GetActorRotation().Yaw + 90.f, Bandit);
		}
		if (Reserve > 0)
		{
			Armes->ServeurAjouterMunitions(L.calibre, Reserve);
		}
	}
	return 0;
}

void UHotPointArmes::SurRepArme()
{
	// une arme changée par le serveur (don, ramassage) : la sortie commence aussi chez le joueur (pas de tir prédit puis refusé)
	if (ArmeDemandee != Arme && GetWorld())
	{
		SortieLocaleS = GetWorld()->GetTimeSeconds();
	}
	if (ArmeDemandee == Arme)
	{
		ArmeDemandee = NAME_None;
	}
}

void UHotPointArmes::SurRepEmplacements()
{
}

// ============================================================================================================
// Les munitions et le rechargement (serveur)
// ============================================================================================================

void UHotPointArmes::Recharger()
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}
	if (Proprietaire->HasAuthority())
	{
		ServeurRecharger();
	}
	else
	{
		ServeurDemandeRecharger();
	}
}

void UHotPointArmes::ServeurDemandeRecharger_Implementation()
{
	ServeurRecharger();
}

bool UHotPointArmes::ServeurRecharger()
{
	if (!ServeurPeutAgir() || bRecharge)
	{
		return false;
	}
	FHotPointLigneArme L;
	if (!TrouverLigneArme(L) || L.chargeur <= 0 || Chargeur >= L.chargeur)
	{
		return false;
	}
	if (GetReserveCalibre(L.calibre) <= 0 && !MunitionsIllimitees())
	{
		return false;
	}
	bRecharge = true;
	bVisee = false;
	const float Duree = FMath::Max(0.01f, L.rechargement_s);
	GetWorld()->GetTimerManager().SetTimer(DelaiRechargement, this, &UHotPointArmes::SurFinRechargement, Duree, false);
	MulticastRecharge(Duree);
	return true;
}

void UHotPointArmes::SurFinRechargement()
{
	bRecharge = false;
	bVisee = bViseeDemandee && EstArmeAFeu();
	FHotPointLigneArme L;
	if (!GetOwner() || !GetOwner()->HasAuthority() || !TrouverLigneArme(L) || L.chargeur <= 0)
	{
		return;
	}
	const int32 Besoin = FMath::Max(0, L.chargeur - Chargeur);
	if (MunitionsIllimitees())
	{
		Chargeur += Besoin;
		return;
	}
	int32& Reserve = ReserveDe(L.calibre);
	const int32 Pris = FMath::Min(Besoin, Reserve);
	Chargeur += Pris;
	Reserve -= Pris;
}

void UHotPointArmes::AnnulerRechargement()
{
	if (bRecharge)
	{
		GetWorld()->GetTimerManager().ClearTimer(DelaiRechargement);
		bRecharge = false;
	}
}

int32 UHotPointArmes::ServeurAjouterMunitions(FName Calibre, int32 Nombre)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Nombre <= 0)
	{
		return 0;
	}
	FHotPointLigneMunitions M;
	if (!HotPointTablesJeu::TrouverMunitions(Calibre, M))
	{
		return 0;
	}
	int32& Reserve = ReserveDe(Calibre);
	if (&Reserve != &ReserveLegere && &Reserve != &ReserveLourde)
	{
		return 0;
	}
	const int32 Pris = FMath::Clamp(M.plafond - Reserve, 0, Nombre);
	Reserve += Pris;
	return Pris;
}

// ============================================================================================================
// La visée (serveur)
// ============================================================================================================

void UHotPointArmes::Viser(bool bOui)
{
	bViseeLocale = bOui;
	if (!GetOwner())
	{
		return;
	}
	if (GetOwner()->HasAuthority())
	{
		ServeurViser(bOui);
	}
	else
	{
		ServeurDemandeViser(bOui);
	}
}

void UHotPointArmes::ServeurDemandeViser_Implementation(bool bOui)
{
	ServeurViser(bOui);
}

bool UHotPointArmes::ServeurViser(bool bOui)
{
	// la demande est gardée : la visée reprend d'elle-même après un rechargement ou un changement d'arme, clic droit toujours tenu
	bViseeDemandee = bOui;
	bVisee = bOui && ServeurPeutAgir() && EstArmeAFeu() && !bRecharge;
	return !bOui || bVisee;
}

// ============================================================================================================
// Le coup (T05a)
// ============================================================================================================

void UHotPointArmes::Frapper()
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}
	const APawn* Pion = Cast<APawn>(Proprietaire);
	if (Visuel && Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled())
	{
		Visuel->CoupLocal();
	}
	if (Proprietaire->HasAuthority())
	{
		ServeurFrapper();
	}
	else
	{
		ServeurDemandeFrapper();
	}
}

void UHotPointArmes::ServeurDemandeFrapper_Implementation()
{
	ServeurFrapper();
}

bool UHotPointArmes::ServeurFrapper()
{
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	if (!ServeurPeutAgir())
	{
		return false;
	}
	FHotPointLigneArme L;
	if (!TrouverLigneArme(L) || L.chargeur > 0)
	{
		return false; // une arme à feu en main : on tire, on ne frappe pas
	}

	const double Maintenant = Monde->GetTimeSeconds();
	if (L.cadence_par_s > 0.f && Maintenant - DernierCoupS < 1.0 / L.cadence_par_s - 0.01)
	{
		return false;
	}
	DernierCoupS = Maintenant;
	++NbCoups;

	FVector Oeil;
	FRotator Regard;
	Proprietaire->GetActorEyesViewPoint(Oeil, Regard);
	const FVector Fin = Oeil + Regard.Vector() * (L.portee_m * 100.f);

	FHotPointLigneSante Reglages;
	const float Rayon = HotPointTablesJeu::TrouverSante(Reglages) ? Reglages.coup_rayon_cm : 20.f;

	FCollisionQueryParams Requete(SCENE_QUERY_STAT(CoupArmeBlanche), false, Proprietaire);
	FHitResult Touche;
	const bool bTrace = Monde->SweepSingleByChannel(Touche, Oeil, Fin, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Rayon), Requete);
	AActor* Victime = bTrace ? Touche.GetActor() : nullptr;
	UHotPointSante* SanteVictime = Victime ? Victime->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!SanteVictime || SanteVictime->EstATerre())
	{
		MulticastCoup(false);
		return false; // un mur, une voiture, ou quelqu'un déjà à terre
	}

	SanteVictime->RecevoirDegats(L.DegatsDe(ArmeTenueParUneIA(Proprietaire)), Proprietaire);
	++NbTouches;
	MulticastCoup(true);
	if (Cast<APawn>(Proprietaire) && Cast<APawn>(Proprietaire)->IsPlayerControlled())
	{
		ClientTouche(SanteVictime->EstATerre());
	}

	// un coup touché est un crime : +chaleur (ChaleurActes.csv) et statut recherché, sauf pour la police (T04)
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Coup;
		Crime.Auteur = Proprietaire;
		Crime.Victime = Victime;
		Crime.Lieu = Proprietaire->GetActorLocation();
		Crime.Acte = L.acte_chaleur;
		Canal->DiffuserCrime(Crime);
	}
	return true;
}

void UHotPointArmes::MulticastCoup_Implementation(bool bTouche)
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (Visuel && !(Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled()))
	{
		Visuel->CoupVu(bTouche);
	}
	else if (Visuel && bTouche)
	{
		Visuel->CoupTouche();
	}
}

// ============================================================================================================
// Le tir
// ============================================================================================================

int32 UHotPointArmes::GetChargeurPredit() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (!Pion || !Pion->IsLocallyControlled() || GetOwner()->HasAuthority())
	{
		return Chargeur;
	}
	// pendant un changement d'arme pas encore confirmé, le chargeur de l'arme demandée est encore « l'autre »
	const int32 Base = (!ArmeDemandee.IsNone() && ArmeDemandee != Arme) ? ChargeurAutre : Chargeur;
	const int32 EnAttente = FMath::Clamp<int32>(static_cast<int16>(NumeroLocal - DernierNumeroTraite), 0, 500);
	return FMath::Max(0, Base - EnAttente);
}

void UHotPointArmes::TenterTirLocal()
{
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	const APawn* Pion = Cast<APawn>(Proprietaire);
	if (!Proprietaire || !Monde || !Pion)
	{
		return;
	}
	const FName Nom = GetArmeAffichee();
	FHotPointLigneArme L;
	FHotPointLigneArmeTir T;
	if (!TrouverLigneArme(Nom, L) || L.chargeur <= 0 || !LireTir(Nom, T))
	{
		return;
	}
	const ACharacter* Perso = Cast<ACharacter>(Proprietaire);
	if (Proprietaire->IsHidden() || Proprietaire->GetAttachParentActor() || (Perso && Perso->FindComponentByClass<UHotPointSante>() && Perso->FindComponentByClass<UHotPointSante>()->EstATerre()))
	{
		return;
	}
	const double Maintenant = Monde->GetTimeSeconds();
	if (bRecharge || Maintenant - SortieLocaleS < T.sortie_s || (L.cadence_par_s > 0.f && Maintenant - DernierTirLocalS < 1.0 / L.cadence_par_s))
	{
		return;
	}
	if (!HotPointArmesDonnees::EstAuto(T))
	{
		bAppuiPrincipal = false; // coup par coup : un clic, un tir
	}
	if (GetChargeurPredit() <= 0)
	{
		bAppuiPrincipal = false;
		DernierTirLocalS = Maintenant;
		if (Visuel)
		{
			Visuel->Vide();
		}
		Recharger();
		return;
	}

	// la visée : depuis la caméra du joueur (à l'épaule en 3e personne) ; la dispersion prédite avec la même graine que le serveur
	FVector Oeil;
	FRotator Regard;
	RegardTireur(Oeil, Regard);
	const FVector Direction = Regard.Vector();
	const float Dispersion = DispersionActuelle();
	// l'instant annoncé : celui où le joueur voit les autres, toujours espacé d'au moins la cadence du précédent (l'heure du serveur
	// estimée chez le client se recale par petits sauts : sans ça, deux tirs honnêtes pourraient sembler trop rapprochés au serveur)
	const double Cadence = L.cadence_par_s > 0.f ? 1.0 / L.cadence_par_s : 0.0;
	const double TempsVue = FMath::Max(TempsVueEstime(), DernierTempsVueEnvoye + Cadence);
	DernierTempsVueEnvoye = TempsVue;
	// le serveur impose le numéro qui suit le dernier traité : si un tir est passé sans nous (le serveur a tiré pour ce personnage), on se recale
	if (static_cast<int16>(NumeroLocal - DernierNumeroTraite) < 0)
	{
		NumeroLocal = DernierNumeroTraite;
	}
	++NumeroLocal;
	if (NumeroLocal == 0)
	{
		++NumeroLocal;
	}
	const FHotPointLigneArmeTir& TC = T;
	OuvertureLocale = FMath::Min(TC.dispersion_max_deg, OuvertureA(Maintenant, TC, OuvertureLocale, DernierTirLocalS) + TC.dispersion_par_tir_deg);
	DernierTirLocalS = Maintenant;

	if (Visuel)
	{
		TArray<FVector> Directions;
		for (int32 P = 0; P < FMath::Max(1, T.plombs); ++P)
		{
			Directions.Add(DirectionDispersee(Direction, NumeroLocal, P, Dispersion, T.plombs_cone_deg));
		}
		Visuel->TirPredit(Oeil, Directions, L.portee_m * 100.f, NumeroLocal);
	}

	// chaque tir envoyé garde l'instant où il est parti : des tirs regroupés par le réseau restent espacés de la cadence
	if (Proprietaire->HasAuthority())
	{
		ServeurTirer(Oeil, Direction, TempsVue, NumeroLocal);
	}
	else
	{
		ServeurDemandeTirer(Oeil, Direction, TempsVue, NumeroLocal);
	}
}

void UHotPointArmes::Tirer()
{
	AActor* Proprietaire = GetOwner();
	if (!Proprietaire)
	{
		return;
	}
	FVector Oeil;
	FRotator Regard;
	RegardTireur(Oeil, Regard);
	const FVector Direction = Regard.Vector();
	if (Proprietaire->HasAuthority())
	{
		ServeurTirer(Oeil, Direction, TempsVueEstime());
	}
	else
	{
		++NumeroLocal;
		if (NumeroLocal == 0)
		{
			++NumeroLocal;
		}
		ServeurDemandeTirer(Oeil, Direction, TempsVueEstime(), NumeroLocal);
	}
}

FVector UHotPointArmes::PointDeTir(const AActor* Tireur)
{
	if (const ACharacter* Perso = Cast<ACharacter>(Tireur))
	{
		if (const UCapsuleComponent* Capsule = Perso->GetCapsuleComponent())
		{
			const float SousSommet = HotPointArmesDonnees::Reglages().tir_tete_sous_sommet_cm;
			return Perso->GetActorLocation() + FVector(0.0, 0.0, FMath::Max(0.f, Capsule->GetScaledCapsuleHalfHeight() - SousSommet));
		}
	}
	FVector Oeil = FVector::ZeroVector;
	FRotator Regard;
	if (Tireur)
	{
		Tireur->GetActorEyesViewPoint(Oeil, Regard);
	}
	return Oeil;
}

EHotPointSurfaceBalle UHotPointArmes::SurfaceBalle(const FHitResult& Touche)
{
	return SurfaceDe(Touche);
}

void UHotPointArmes::TracerBalles(const UWorld* Monde, const AActor* Tireur, const FVector& Oeil, const TArray<FVector>& Directions, float PorteeCm,
	TArray<FVector>& Fins, TArray<FVector>& Normales, TArray<uint8>& Surfaces)
{
	if (!Monde)
	{
		return;
	}
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(TracerBalles), false, Tireur);
	Requete.bReturnPhysicalMaterial = true;
	const FVector Tete = PointDeTir(Tireur);
	const double Marge = HotPointArmesDonnees::Reglages().tir_mur_marge_cm;
	for (const FVector& D : Directions)
	{
		FHitResult Touche;
		const FVector Debut = DebutRayon(Oeil, D, Tete);
		const FVector Fin = Debut + D * PorteeCm;
		bool bTouche = Monde->LineTraceSingleByChannel(Touche, Debut, Fin, ECC_Visibility, Requete);
		if (FVector::DistSquared(Debut, Tete) > 25.0)
		{
			const FVector Vise = bTouche ? FVector(Touche.ImpactPoint) : Fin;
			FHitResult Avant;
			if (Monde->LineTraceSingleByChannel(Avant, Tete, Vise, ECC_Visibility, Requete) && Avant.Distance < FVector::Dist(Tete, Vise) - Marge)
			{
				Touche = Avant;
				bTouche = true;
			}
		}
		if (bTouche)
		{
			Fins.Add(Touche.ImpactPoint);
			Normales.Add(Touche.ImpactNormal);
			const bool bPerso = Cast<ACharacter>(Touche.GetActor()) != nullptr;
			Surfaces.Add(static_cast<uint8>(bPerso ? EHotPointSurfaceBalle::Personnage : SurfaceDe(Touche)));
		}
		else
		{
			Fins.Add(Fin);
			Normales.Add(-D);
			Surfaces.Add(static_cast<uint8>(EHotPointSurfaceBalle::Air));
		}
	}
}

void UHotPointArmes::RegardTireur(FVector& Oeil, FRotator& Regard) const
{
	// la direction : le regard de la souris ; le départ : la caméra montrée au joueur (aux yeux, ou à l'épaule en 3e personne, quelle
	// qu'elle soit), pour que la balle aille au centre de l'écran ; le serveur la fait partir de la tête (ServeurTirer)
	const APawn* Pion = Cast<APawn>(GetOwner());
	GetOwner()->GetActorEyesViewPoint(Oeil, Regard);
	const APlayerController* PC = Pion ? Cast<APlayerController>(Pion->GetController()) : nullptr;
	if (PC && PC->IsLocalController() && PC->PlayerCameraManager && PC->PlayerCameraManager->GetViewTarget() == Pion)
	{
		Oeil = PC->PlayerCameraManager->GetCameraLocation();
	}
}

void UHotPointArmes::ServeurDemandeTirer_Implementation(FVector_NetQuantize Oeil, FVector_NetQuantizeNormal Direction, double TempsVue, uint16 Numero)
{
	// le numéro (graine de la dispersion) est imposé : celui qui suit le dernier traité (envoi fiable : les tirs arrivent dans l'ordre) ;
	// un client ne peut pas choisir le numéro qui donnerait la dispersion la plus serrée
	uint16 Attendu = static_cast<uint16>(DernierNumeroTraite + 1);
	if (Attendu == 0)
	{
		Attendu = 1;
	}
	ServeurTirer(Oeil, Direction, TempsVue, Attendu);
}

bool UHotPointArmes::ServeurTirer(const FVector& OeilDemande, const FVector& DirectionDemandee, double TempsVue, uint16 Numero)
{
	if (const auto* Agent = AHotPointEtatJoueur::De(GetOwner()); Agent && Agent->EstCivil()) { return false; }
	const double DebutMesure = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { TempsServeurTirs += FPlatformTime::Seconds() - DebutMesure; };
	AActor* Proprietaire = GetOwner();
	UWorld* Monde = GetWorld();
	const auto Refuser = [this, Numero]()
	{
		++NbTirsRefuses;
		if (Numero != 0)
		{
			DernierNumeroTraite = Numero;
		}
		return false;
	};
	if (!ServeurPeutAgir())
	{
		return Refuser();
	}
	FHotPointLigneArme L;
	if (!TrouverLigneArme(L) || L.chargeur <= 0 || bRecharge)
	{
		return Refuser(); // pas d'arme à feu en main, ou en train de recharger
	}
	FHotPointLigneArmeTir T;
	const bool bTirArme = LireTir(Arme, T);
	const FVector Visee = DirectionDemandee.GetSafeNormal();
	if (Visee.IsNearlyZero())
	{
		return Refuser();
	}

	// l'instant annoncé, borné : ni dans le futur, ni plus loin que le rembobinage maximal (Tir.csv)
	const double Maintenant = Monde->GetTimeSeconds();
	const double RembobinageMax = bTirValide ? Tir.rembobinage_max_s : 0.5;
	const double Instant = FMath::Clamp(TempsVue, Maintenant - RembobinageMax, Maintenant);
	const double Tolerance = HotPointArmesDonnees::Reglages().cadence_tolerance_s;

	// la cadence, sur l'instant annoncé (toujours croissant pour un client honnête), et la sortie de l'arme
	const int32 Emplacement = GetIndexEnMain();
	const double DernierTirArme = Emplacement >= 0 ? DernierTirEmplacement[Emplacement] : DernierTirAnnonceS;
	if (L.cadence_par_s > 0.f && Instant - DernierTirArme < 1.0 / L.cadence_par_s - Tolerance)
	{
		return Refuser();
	}
	if (bTirArme && Instant - SortieS < T.sortie_s - Tolerance)
	{
		return Refuser();
	}

	// chargeur vide : refusé, le rechargement démarre tout seul (hypothèse 5 de T05b)
	const bool bIllimitees = MunitionsIllimitees();
	if (Chargeur <= 0 && !bIllimitees)
	{
		Refuser();
		if (!bTirValide || Tir.rechargement_auto)
		{
			ServeurRecharger();
		}
		return false;
	}

	// l'œil : celui du client s'il est près de l'œil connu du serveur, sinon celui du serveur (jamais un refus)
	FVector OeilServeur;
	FRotator RegardServeur;
	Proprietaire->GetActorEyesViewPoint(OeilServeur, RegardServeur);
	const float ToleranceOeil = bTirValide ? Tir.oeil_tolerance_cm : 300.f;
	const FVector Oeil = FVector::Dist(OeilDemande, OeilServeur) <= ToleranceOeil ? OeilDemande : OeilServeur;

	// la dispersion décidée par le serveur (sa visée, sa vitesse, l'ouverture des derniers tirs), la graine partagée avec le client
	if (Numero == 0)
	{
		Numero = ++NumeroServeur;
		if (Numero == 0)
		{
			Numero = ++NumeroServeur;
		}
	}
	else
	{
		NumeroServeur = Numero;
	}
	float Vitesse01 = 0.f;
	bool bEnLAir = false;
	LireMouvement(Vitesse01, bEnLAir);
	float Dispersion = 0.f;
	if (bTirArme)
	{
		const float Base = bVisee ? T.dispersion_visee_deg : T.dispersion_hanche_deg;
		const float Ouverture = OuvertureA(Instant, T, OuvertureServeur, DernierTirAnnonceS);
		Dispersion = FMath::Min(T.dispersion_max_deg + Base, Base + T.dispersion_mouvement_deg * Vitesse01 + (bEnLAir ? T.dispersion_saut_deg : 0.f) + Ouverture);
		OuvertureServeur = FMath::Min(T.dispersion_max_deg, Ouverture + T.dispersion_par_tir_deg);
	}
	const int32 NbPlombs = bTirArme ? FMath::Clamp(T.plombs, 1, 20) : 1;
	const float Portee = L.portee_m * 100.f;
	const float RayonBalle = bTirValide ? Tir.balle_rayon_cm : 5.f;

	// les personnages sont rejoués à part, à l'instant du tir : on les ignore dans la trace du monde
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(TirArmeAFeu), false, Proprietaire);
	Requete.bReturnPhysicalMaterial = true;
	TArray<ACharacter*> Cibles;
	for (TActorIterator<ACharacter> It(Monde); It; ++It)
	{
		Requete.AddIgnoredActor(*It);
		ACharacter* Cible = *It;
		if (Cible == Proprietaire || Cible->IsHidden() || Cible->GetAttachParentActor() || !Cible->GetCapsuleComponent())
		{
			continue;
		}
		// un joueur à terre ne reçoit plus de balles (T05b) ; un personnage sans santé (civil) arrête la balle
		const UHotPointSante* SanteCible = Cible->FindComponentByClass<UHotPointSante>();
		if (!SanteCible || !SanteCible->EstATerre())
		{
			Cibles.Add(Cible);
		}
	}

	// 27/12 : ceux qui sont assis dans une voiture, touchés par ses vitres
	TArray<FHotPointBalle::FAssis> Assis;
	FHotPointBalle::ListerAssis(*Monde, Proprietaire, Assis);

	// la balle part de la tête du tireur (1re comme 3e personne) ; la caméra (à l'épaule en 3e personne) ne donne que la direction
	const FVector Tete = PointDeTir(Proprietaire);
	const double MargeMur = HotPointArmesDonnees::Reglages().tir_mur_marge_cm;

	struct FObstacleBalle
	{
		ACharacter* Victime = nullptr;
		bool bMonde = false;
		FHitResult Monde;
		FVector Point = FVector::ZeroVector;
		double Distance = 0.0;
	};
	// le premier obstacle du segment A → B : le monde (un mur arrête la balle ; une voiture ou une vitre la reçoit) ou une capsule
	// rejouée à l'instant du tir ; le plus proche l'emporte
	const auto PremierObstacle = [&](const FVector& A, const FVector& B)
	{
		FObstacleBalle R;
		const FVector Dir = (B - A).GetSafeNormal();
		R.Point = B;
		R.Distance = FVector::Dist(A, B);
		FHitResult ToucheMonde;
		if (FHotPointBalle::Trace(*Monde, A, B, Requete, ToucheMonde))
		{
			R.bMonde = true;
			R.Monde = ToucheMonde;
			R.Point = ToucheMonde.ImpactPoint;
			R.Distance = ToucheMonde.Distance;
		}
		for (ACharacter* Cible : Cibles)
		{
			const UCapsuleComponent* Capsule = Cible->GetCapsuleComponent();
			const UHotPointArmes* ArmesCible = De(Cible);
			const FVector Centre = ArmesCible ? ArmesCible->PositionA(Instant) : Cible->GetActorLocation();
			const double Rayon = Capsule->GetScaledCapsuleRadius();
			const double DemiAxe = FMath::Max(0.0, Capsule->GetScaledCapsuleHalfHeight() - Rayon);
			FVector SurBalle, SurAxe;
			FMath::SegmentDistToSegmentSafe(A, B, Centre - FVector(0.0, 0.0, DemiAxe), Centre + FVector(0.0, 0.0, DemiAxe), SurBalle, SurAxe);
			if (FVector::Dist(SurBalle, SurAxe) > Rayon + RayonBalle)
			{
				continue;
			}
			const double Distance = FVector::DotProduct(SurBalle - A, Dir);
			if (Distance >= 0.0 && Distance < R.Distance)
			{
				R.Victime = Cible;
				R.bMonde = false;
				R.Point = SurBalle;
				R.Distance = Distance;
			}
		}
		for (const FHotPointBalle::FAssis& Qui : Assis)
		{
			const UHotPointArmes* ArmesCible = De(Qui.Perso);
			const FVector Recul = ArmesCible ? ArmesCible->PositionA(Instant) - Qui.Perso->GetActorLocation() : FVector::ZeroVector;
			double Distance = 0.0;
			FVector Point;
			bool bTete = false;
			if (FHotPointBalle::ToucheAssis(Qui, Recul, A, B, RayonBalle, Distance, Point, bTete) && Distance < R.Distance)
			{
				R.Victime = Qui.Perso;
				R.bMonde = false;
				R.Point = Point;
				R.Distance = Distance;
			}
		}
		return R;
	};

	FHotPointTirVu Vu;
	Vu.Oeil = Tete;
	Vu.Numero = Numero;
	TMap<ACharacter*, float> Degats;
	ACharacter* PremiereVictime = nullptr;
	for (int32 P = 0; P < NbPlombs; ++P)
	{
		const FVector Direction = bTirArme ? DirectionDispersee(Visee, Numero, P, Dispersion, T.plombs_cone_deg) : Visee;

		// (1) la caméra : ce que montre la mire, compté à partir du plan de la tête
		const FVector Debut = DebutRayon(Oeil, Direction, Tete);
		FObstacleBalle Impact = PremierObstacle(Debut, Debut + Direction * Portee);
		// (2) l'arme : un mur (ou quelqu'un d'autre) entre la tête et ce point arrête la balle ; en 1re personne, les deux se confondent
		if (FVector::DistSquared(Debut, Tete) > FMath::Square(5.0))
		{
			const FObstacleBalle DepuisTete = PremierObstacle(Tete, Impact.Point);
			const bool bAutre = DepuisTete.bMonde || (DepuisTete.Victime && DepuisTete.Victime != Impact.Victime);
			if (bAutre && DepuisTete.Distance < FVector::Dist(Tete, Impact.Point) - MargeMur)
			{
				Impact = DepuisTete;
				++NbPlombsArretesTete;
			}
		}

		// 27/12 : les vitres que la balle a traversées cassent
		{
			FHotPointBalle::FVitres Vitres;
			FHitResult Bout;
			FHotPointBalle::Trace(*Monde, Tete, Impact.Point, Requete, Bout, &Vitres);
			FHotPointBalle::CasserVitres(Vitres, Tete, Impact.Point, Proprietaire, L.degats_vehicule_pct);
		}
		if (Impact.Victime)
		{
			// la chute des dégâts avec la distance au tireur (Armes.csv, T03)
			float DegatsPlomb = L.DegatsDe(ArmeTenueParUneIA(Proprietaire));
			const double DistanceM = FVector::Dist(Tete, Impact.Point) / 100.0;
			if (L.degats_baisse_apres_m > 0.f && DistanceM > L.degats_baisse_apres_m && L.portee_m > L.degats_baisse_apres_m)
			{
				const double Part = FMath::Clamp((DistanceM - L.degats_baisse_apres_m) / (L.portee_m - L.degats_baisse_apres_m), 0.0, 1.0);
				DegatsPlomb *= 1.f - static_cast<float>(Part) * FMath::Clamp(L.degats_baisse_pct, 0.f, 100.f) / 100.f;
			}
			Degats.FindOrAdd(Impact.Victime) += DegatsPlomb;
			PremiereVictime = PremiereVictime ? PremiereVictime : Impact.Victime;
			++NbPlombsTouches;
			Vu.Fins.Add(Impact.Point);
			Vu.Normales.Add(-Direction);
			Vu.Surfaces.Add(static_cast<uint8>(EHotPointSurfaceBalle::Personnage));
		}
		else if (Impact.bMonde)
		{
			AActor* Acteur = Impact.Monde.GetActor();
			AHotPointVoitureCirculation* Roule = Impact.Monde.Item == FHotPointBalle::Chauffeur ? Cast<AHotPointVoitureCirculation>(Acteur) : nullptr;
			UHotPointCirculationSousSysteme* Circulation = Roule && !BalleDePoliceSansEffet(Proprietaire, Roule) ? UHotPointCirculationSousSysteme::Get(this) : nullptr;
			if (Circulation)
			{
				Circulation->ServeurVider(Roule, Proprietaire, L.DegatsDe(ArmeTenueParUneIA(Proprietaire)));
			}
			else if (Acteur && Acteur->GetClass()->ImplementsInterface(UHotPointCibleBalle::StaticClass()) && L.degats_vehicule_pct > 0.f)
			{
				Cast<IHotPointCibleBalle>(Acteur)->RecevoirBalle(L.degats_vehicule_pct, Proprietaire, Impact.Monde);
			}
			Vu.Fins.Add(Impact.Monde.ImpactPoint);
			Vu.Normales.Add(Impact.Monde.ImpactNormal);
			Vu.Surfaces.Add(static_cast<uint8>(SurfaceDe(Impact.Monde)));
		}
		else
		{
			Vu.Fins.Add(Impact.Point);
			Vu.Normales.Add(-Direction);
			Vu.Surfaces.Add(static_cast<uint8>(EHotPointSurfaceBalle::Air));
		}
	}

	// le tir part : une balle de moins, la cadence, les compteurs
	if (!bIllimitees)
	{
		--Chargeur;
	}
	const double TirPrecedent = DernierTirAnnonceS;
	DernierTirAnnonceS = Instant;
	if (Emplacement >= 0)
	{
		DernierTirEmplacement[Emplacement] = Instant;
	}
	DernierNumeroTraite = Numero;
	++NbTirs;
	bool bMisATerre = false;
	// 03.21 (R13) : la balle d'un policier ne blesse ni un civil ni un voleur non recherché (l'impact reste visible)
	for (auto It = Degats.CreateIterator(); It; ++It)
	{
		if (BalleDePoliceSansEffet(Proprietaire, It->Key))
		{
			UE_LOG(LogHotPoint, Log, TEXT("Balle de police sans effet : %s sur %s (non recherché ou civil)"), *GetNameSafe(Proprietaire), *It->Key->GetName());
			It.RemoveCurrent();
		}
	}
	for (const TPair<ACharacter*, float>& Paire : Degats)
	{
		FHotPointBalle::SignalerAssisTouche(Paire.Key, Proprietaire);
		if (UHotPointSante* Sante = Paire.Key->FindComponentByClass<UHotPointSante>())
		{
			Sante->RecevoirDegats(Paire.Value, Proprietaire);
			bMisATerre |= Sante->EstATerre();
		}
		else if (Paire.Key->GetClass()->ImplementsInterface(UHotPointCibleBalle::StaticClass()))
		{
			// un personnage sans santé (civil des PNJ) qui reçoit les balles lui-même : il reçoit les dégâts (sur 100)
			FHitResult Impact;
			Impact.Location = Paire.Key->GetActorLocation();
			Cast<IHotPointCibleBalle>(Paire.Key)->RecevoirBalle(Paire.Value, Proprietaire, Impact);
		}
	}
	if (Degats.Num() > 0)
	{
		++NbTirsTouches;
	}

	UE_LOG(LogHotPoint, Verbose, TEXT("Tir de '%s' (%s n°%u) : rejoué %.0f ms en arrière, dispersion %.2f°, %d plomb(s), %d touché(s)"), *Proprietaire->GetName(),
		*Arme.ToString(), Numero, (Maintenant - Instant) * 1000.0, Dispersion, NbPlombs, Degats.Num());

	// un tir est un crime, touché ou non (GAME_DESIGN §6) ; une rafale (tirs séparés de moins de rafale_pause_s) ne compte qu'une fois
	const bool bNouvelleRafale = L.rafale_pause_s <= 0.f || Instant - TirPrecedent > L.rafale_pause_s;
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		FHotPointCrime Crime;
		Crime.Type = EHotPointTypeCrime::Tir;
		Crime.Auteur = Proprietaire;
		Crime.Victime = PremiereVictime;
		Crime.Lieu = Proprietaire->GetActorLocation();
		Crime.Acte = bNouvelleRafale ? L.acte_chaleur : NAME_None;
		Canal->DiffuserCrime(Crime);
	}

	DernierTirVu = Vu;
	++NbMulticastsTir;
	MulticastTir(Vu);
	const APawn* Pion = Cast<APawn>(Proprietaire);
	if (Degats.Num() > 0 && Pion && Pion->IsPlayerControlled())
	{
		ClientTouche(bMisATerre);
	}
	return true;
}

void UHotPointArmes::MulticastTir_Implementation(const FHotPointTirVu& Vu)
{
	// le tireur humain a déjà vu et entendu son tir (prédit) ; les autres le voient maintenant
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (Pion && Pion->IsLocallyControlled() && Pion->IsPlayerControlled())
	{
		return;
	}
	if (Visuel)
	{
		Visuel->TirVu(Vu);
	}
}

void UHotPointArmes::MulticastRecharge_Implementation(float Duree)
{
	if (Visuel)
	{
		Visuel->RechargeVue(Duree);
	}
}

void UHotPointArmes::ClientTouche_Implementation(bool bATerre)
{
	++NbTouchesConfirmees;
	if (Visuel)
	{
		Visuel->Touche(bATerre);
	}
}

// ============================================================================================================
// Commandes d'essai (console, jamais dans le jeu livré) : l'essai du créateur (fiche T05c, étape 10)
// ============================================================================================================

#if !UE_BUILD_SHIPPING
namespace
{
	APawn* PionDuJoueurServeur(UWorld* Monde)
	{
		if (!Monde || Monde->GetNetMode() == NM_Client)
		{
			return nullptr;
		}
		APlayerController* PC = Monde->GetFirstPlayerController();
		return PC ? PC->GetPawn() : nullptr;
	}

	/** HotPoint.Armes.Donner FUSIL_ASSAUT : l'arme en main (et des munitions) pour le joueur de cette partie */
	FAutoConsoleCommandWithWorldAndArgs CommandeDonner(TEXT("HotPoint.Armes.Donner"),
		TEXT("Essai : donne une arme d'Armes.csv au joueur (serveur ou partie seule), avec 90 balles légères et 200 lourdes"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APawn* Pion = PionDuJoueurServeur(Monde);
			UHotPointArmes* Armes = UHotPointArmes::De(Pion);
			if (!Armes || Args.Num() == 0)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("HotPoint.Armes.Donner <ARME> : sur le serveur ou en partie seule, avec un personnage"));
				return;
			}
			Armes->ServeurAjouterMunitions(TEXT("LEGER"), 90);
			Armes->ServeurAjouterMunitions(TEXT("LOURD"), 200);
			const bool bDonnee = Armes->ServeurDonnerArme(FName(*Args[0].ToUpper()));
			UE_LOG(LogHotPoint, Display, TEXT("HotPoint.Armes.Donner %s : %s"), *Args[0], bDonnee ? TEXT("en main") : TEXT("arme inconnue"));
		}));

	/** HotPoint.Armes.Essai : les 7 armes à feu posées en ligne devant le joueur (E pour les prendre), munitions pleines */
	FAutoConsoleCommandWithWorldAndArgs CommandeEssai(TEXT("HotPoint.Armes.Essai"),
		TEXT("Essai : pose toutes les armes à feu d'Armes.csv devant le joueur (E pour ramasser), munitions pleines"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			APawn* Pion = PionDuJoueurServeur(Monde);
			UHotPointArmes* Armes = UHotPointArmes::De(Pion);
			if (!Armes)
			{
				return;
			}
			Armes->ServeurAjouterMunitions(TEXT("LEGER"), 90);
			Armes->ServeurAjouterMunitions(TEXT("LOURD"), 200);
			const FVector Devant = Pion->GetActorForwardVector();
			const FVector Droite = Pion->GetActorRightVector();
			int32 I = 0;
			for (const FName Nom : HotPointTablesJeu::NomsArmes())
			{
				FHotPointLigneArme L;
				if (HotPointTablesJeu::TrouverArme(Nom, L) && L.chargeur > 0)
				{
					const FVector Ou = Pion->GetActorLocation() + Devant * 250.f + Droite * (static_cast<float>(I) - 3.f) * 90.f;
					AHotPointArmeAuSol::Poser(Monde, Nom, L.chargeur, Ou, Pion->GetActorRotation().Yaw + 90.f, Pion);
					++I;
				}
			}
			UE_LOG(LogHotPoint, Display, TEXT("HotPoint.Armes.Essai : %d armes posées devant le joueur"), I);
		}));
}
#endif
