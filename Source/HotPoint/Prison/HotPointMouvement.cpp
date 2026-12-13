// Le déplacement à pied, avec la course et l'endurance : voir HotPointMouvement.h

#include "Prison/HotPointMouvement.h"
#include "Player/HotPointPersonnage.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointSoins.h"
#include "GameFramework/PlayerController.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointTableArrestation.h"
#include "Core/HotPointEtatJoueur.h"
#include "HotPoint.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/OverlapResult.h"

// les refus d'escalade, avec leur raison (diagnostic : « LogHotPointEscalade Verbose »)
DEFINE_LOG_CATEGORY_STATIC(LogHotPointEscalade, Log, All);

namespace
{
	/** Au-dessous de cette vitesse au sol, on ne court pas vraiment (Maj tenue sans bouger ne coûte rien) [cm/s] */
	constexpr float MvtVitesseMinCourseCmS = 10.f;

	/** Un écart d'endurance n'est écrit au journal qu'une fois par période, par personnage [s] */
	constexpr double MvtPeriodeJournalEcartS = 5.0;

	/** Le nom du mouvement guidé de l'escalade */
	const FName MvtNomEscalade(TEXT("HotPointEscalade"));

	const UHotPointMouvement* MvtMouvementDe(const ACharacter* C)
	{
		return C ? Cast<UHotPointMouvement>(C->GetCharacterMovement()) : nullptr;
	}
}

// ============================================================================================================
// Ce qui voyage avec chaque mouvement
// ============================================================================================================

void FHotPointDonneesMouvement::ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType)
{
	FCharacterNetworkMoveData::ClientFillNetworkMoveData(ClientMove, MoveType);
	// tous les mouvements enregistrés de ce composant sont les nôtres (AllocateNewMove)
	Endurance = static_cast<const FHotPointMouvementEnregistre&>(ClientMove).EnduranceFin;
}

bool FHotPointDonneesMouvement::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap, ENetworkMoveType MoveType)
{
	FCharacterNetworkMoveData::Serialize(CharacterMovement, Ar, PackageMap, MoveType);
	Ar << Endurance;
	return !Ar.IsError();
}

FHotPointConteneurMouvement::FHotPointConteneurMouvement()
{
	NewMoveData = &Donnees[0];
	PendingMoveData = &Donnees[1];
	OldMoveData = &Donnees[2];
}

void FHotPointReponseMouvement::ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement, const FClientAdjustment& PendingAdjustment)
{
	FCharacterMoveResponseDataContainer::ServerFillResponseData(CharacterMovement, PendingAdjustment);
	// ce conteneur n'est posé que par UHotPointMouvement (son constructeur)
	const UHotPointMouvement& Mouvement = static_cast<const UHotPointMouvement&>(CharacterMovement);
	Endurance = Mouvement.GetEtatEndurance();
	if (Endurance.Endurance < 0.f)
	{
		Endurance.Endurance = Mouvement.GetEndurance();
	}
}

bool FHotPointReponseMouvement::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap)
{
	if (!FCharacterMoveResponseDataContainer::Serialize(CharacterMovement, Ar, PackageMap))
	{
		return false;
	}
	// une simple validation (« bon mouvement ») ne porte rien de plus ; une correction porte l'endurance du serveur
	if (IsCorrection())
	{
		uint8 Epuise = Endurance.bEpuise ? 1 : 0;
		Ar << Endurance.Endurance;
		Ar << Endurance.SansCourirS;
		Ar << Epuise;
		Endurance.bEpuise = Epuise != 0;
	}
	return !Ar.IsError();
}

// ============================================================================================================
// Les mouvements enregistrés chez le joueur
// ============================================================================================================

void FHotPointMouvementEnregistre::Clear()
{
	FSavedMove_Character::Clear();
	bVeutCourir = false;
	bVeutRamper = false;
	Soin = 0;
	EnduranceFin = 0.f;
	EtatDebut = FHotPointEtatEndurance();
}

uint8 FHotPointMouvementEnregistre::GetCompressedFlags() const
{
	uint8 Drapeaux = FSavedMove_Character::GetCompressedFlags();
	if (bVeutCourir)
	{
		Drapeaux |= FLAG_Custom_0;
	}
	if (bVeutRamper)
	{
		Drapeaux |= FLAG_Custom_1;
	}
	// S5 : le soin (deux bits)
	if (Soin & 1)
	{
		Drapeaux |= FLAG_Custom_2;
	}
	if (Soin & 2)
	{
		Drapeaux |= FLAG_Custom_3;
	}
	return Drapeaux;
}

bool FHotPointMouvementEnregistre::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	// une demande de course qui change sépare deux mouvements (sinon le serveur ne la verrait pas au bon moment)
	const FHotPointMouvementEnregistre* Nouveau = static_cast<const FHotPointMouvementEnregistre*>(NewMove.Get());
	if (bVeutCourir != Nouveau->bVeutCourir || bVeutRamper != Nouveau->bVeutRamper || Soin != Nouveau->Soin)
	{
		return false;
	}
	return FSavedMove_Character::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FHotPointMouvementEnregistre::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	FSavedMove_Character::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
	if (const UHotPointMouvement* Mouvement = MvtMouvementDe(C))
	{
		bVeutCourir = Mouvement->VeutCourir();
		bVeutRamper = Mouvement->VeutRamper();
		Soin = Mouvement->GetSoinMouvement();
		EtatDebut = Mouvement->GetEtatEndurance();
	}
}

void FHotPointMouvementEnregistre::CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation)
{
	FSavedMove_Character::CombineWith(OldMove, InCharacter, PC, OldStartLocation);
	// Unreal remet le personnage au début de l'ancien mouvement et refera les deux d'un coup : l'endurance revient aussi à ce début
	EtatDebut = static_cast<const FHotPointMouvementEnregistre*>(OldMove)->EtatDebut;
	if (UHotPointMouvement* Mouvement = InCharacter ? Cast<UHotPointMouvement>(InCharacter->GetCharacterMovement()) : nullptr)
	{
		Mouvement->DefinirEtatEndurance(EtatDebut);
	}
}

void FHotPointMouvementEnregistre::PostUpdate(ACharacter* C, EPostUpdateMode PostUpdateMode)
{
	FSavedMove_Character::PostUpdate(C, PostUpdateMode);
	// la réserve APRÈS le mouvement (enregistré ou rejoué) : c'est elle que le serveur compare à la sienne
	if (const UHotPointMouvement* Mouvement = MvtMouvementDe(C))
	{
		EnduranceFin = Mouvement->GetEndurance();
	}
}

FHotPointPredictionClient::FHotPointPredictionClient(const UCharacterMovementComponent& Mouvement)
	: FNetworkPredictionData_Client_Character(Mouvement)
{
}

FSavedMovePtr FHotPointPredictionClient::AllocateNewMove()
{
	return FSavedMovePtr(new FHotPointMouvementEnregistre());
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointMouvement::UHotPointMouvement()
{
	SetNetworkMoveDataContainer(ConteneurMouvement);
	SetMoveResponseDataContainer(ReponseMouvement);
	// A20 : s'accroupir (l'accroupi d'Unreal, prédit) ; la capsule et la vitesse viennent d'Arrestation.csv (TickComponent)
	GetNavAgentPropertiesRef().bCanCrouch = true;
	SetCrouchedHalfHeight(60.f);
	MaxWalkSpeedCrouched = 180.f;
}

EHotPointModeDeplacement UHotPointMouvement::GetModeDeplacement() const
{
	if (EstEnEscalade())
	{
		return EHotPointModeDeplacement::Grimpe;
	}
	// S5 : à terre, il est couché (la vue des policiers IA le voit comme un joueur qui rampe)
	if (EstATerre())
	{
		return EHotPointModeDeplacement::Rampe;
	}
	if (IsCrouching())
	{
		return bVeutRamper ? EHotPointModeDeplacement::Rampe : EHotPointModeDeplacement::Accroupi;
	}
	return EHotPointModeDeplacement::Debout;
}

const UHotPointArrestation* UHotPointMouvement::GetArrestation() const
{
	if (!ArrestationCache.IsValid() && CharacterOwner)
	{
		ArrestationCache = CharacterOwner->FindComponentByClass<UHotPointArrestation>();
	}
	return ArrestationCache.Get();
}

const UHotPointBlessure* UHotPointMouvement::GetBlessure() const
{
	return CharacterOwner ? CharacterOwner->FindComponentByClass<UHotPointBlessure>() : nullptr;
}

bool UHotPointMouvement::EstATerre() const
{
	const UHotPointBlessure* Blessure = GetBlessure();
	return Blessure && Blessure->EstATerre();
}

float UHotPointMouvement::VitesseATerre(const FVector& Demande) const
{
	const UHotPointBlessure* Blessure = GetBlessure();
	// un policier IA ne rampe pas (GAME_DESIGN §3) ; figé (chute, tenu, relevé) : immobile
	// un joueur : un contrôleur de joueur (APawn::IsPlayerControlled dit vrai pour tout pion qui a un état de joueur, IA comprise)
	if (!Blessure || !CharacterOwner || !Cast<APlayerController>(CharacterOwner->GetController()) || Blessure->EstFige() || !LigneAJour())
	{
		return 0.f;
	}
	const FVector Dir = Demande.GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return Ligne.blesse_cote_cm_s;
	}
	const FVector Avant = CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	const FVector Droite = CharacterOwner->GetActorRightVector().GetSafeNormal2D();
	const float F = static_cast<float>(FVector::DotProduct(Dir, Avant));
	const float R = FMath::Abs(static_cast<float>(FVector::DotProduct(Dir, Droite)));
	// sur le dos, on se tire en arrière (face à la menace) ; sur le ventre, on avance ; le côté pour les deux
	const float VitesseAxe = Blessure->EstSurLeDos() ? (F < 0.f ? Ligne.blesse_dos_cm_s : 0.f) : (F > 0.f ? Ligne.blesse_ventre_cm_s : 0.f);
	const float Somme = FMath::Abs(F) + R;
	return Somme > KINDA_SMALL_NUMBER ? (FMath::Abs(F) * VitesseAxe + R * Ligne.blesse_cote_cm_s) / Somme : 0.f;
}

FVector UHotPointMouvement::ConstrainInputAcceleration(const FVector& InputAcceleration) const
{
	FVector Demande = Super::ConstrainInputAcceleration(InputAcceleration);
	const UHotPointBlessure* Blessure = GetBlessure();
	if (!Blessure || !CharacterOwner)
	{
		return Demande;
	}
	// figé (il tombe, se relève, est tenu, relève ou menotte un autre) : aucune demande ; à terre et pas un joueur : aucune non plus
	if (Blessure->EstFige() || (Blessure->EstATerre() && !Cast<APlayerController>(CharacterOwner->GetController())))
	{
		return FVector::ZeroVector;
	}
	if (Blessure->EstATerre())
	{
		// la direction interdite est retirée : vers l'avant sur le dos, vers l'arrière sur le ventre
		const FVector Avant = CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
		const double F = FVector::DotProduct(Demande, Avant);
		if ((Blessure->EstSurLeDos() && F > 0.0) || (!Blessure->EstSurLeDos() && F < 0.0))
		{
			Demande -= Avant * F;
		}
	}
	return Demande;
}

void UHotPointMouvement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	// S5 : à terre, la capsule couchée, chez le joueur et sur le serveur. On ne touche pas à ce que le joueur veut (bWantsToCrouch, qui
	// voyage dans chaque mouvement et qu'Unreal remet après un rejeu : ClientUpdatePositionAfterServerUpdate) : « à terre » s'ajoute
	// seulement le temps du calcul d'Unreal (Crouch / UnCrouch), puis on rend sa valeur. Relevé, il se redresse tout seul (essai réseau
	// du 11/11 : en écrivant bWantsToCrouch, un rejeu au moment du relevé le laissait accroupi)
	const bool bVoulu = bWantsToCrouch;
	if (EstATerre())
	{
		bWantsToCrouch = true;
	}
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	bWantsToCrouch = bVoulu;
}

bool UHotPointMouvement::LigneAJour() const
{
	const UHotPointArrestation* Arrestation = GetArrestation();
	const FName Version = Arrestation ? Arrestation->GetVersion() : HotPointTableArrestation::VersionParDefaut();
	if (Version != VersionChargee)
	{
		VersionChargee = Version;
		bLigneValide = HotPointTableArrestation::Trouver(Version, Ligne);
	}
	return bLigneValide;
}

bool UHotPointMouvement::EnduranceActive() const
{
	return LigneAJour() && GetReserve() > 0.f;
}

float UHotPointMouvement::GetReserve() const
{
	if (!LigneAJour())
	{
		return 0.f;
	}
	// un camp inconnu (pas encore d'état de joueur) compte comme un bandit, le camp par défaut de l'état du joueur
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(CharacterOwner);
	const bool bPolicier = EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police;
	return Ligne.Reserve(bPolicier);
}

float UHotPointMouvement::GetEndurance() const
{
	return Etat.Endurance < 0.f ? GetReserve() : Etat.Endurance;
}

bool UHotPointMouvement::CourseAutorisee() const
{
	if (!bVeutCourir || IsCrouching() || EstEnSoin())
	{
		return false;
	}
	const UHotPointArrestation* Arrestation = GetArrestation();
	if (Arrestation && Arrestation->PorteObjetLourd())
	{
		return false;
	}
	return !EnduranceActive() || HotPointEndurance::PeutCourir(Etat);
}

bool UHotPointMouvement::CourtPendantCeMouvement() const
{
	return CourseAutorisee() && IsMovingOnGround() && !Acceleration.IsNearlyZero() && Velocity.SizeSquared2D() > FMath::Square(MvtVitesseMinCourseCmS);
}

void UHotPointMouvement::AvancerEndurance(float DeltaS, bool bCourt)
{
	if (EnduranceActive())
	{
		HotPointEndurance::Avancer(Etat, Ligne, GetReserve(), DeltaS, bCourt);
	}
}

float UHotPointMouvement::GetMaxSpeed() const
{
	// S5 : à terre, le ramper du blessé ; figé (relève un autre, se relève) : immobile
	if (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking)
	{
		if (EstATerre())
		{
			return VitesseATerre(Acceleration);
		}
		if (const UHotPointBlessure* Blessure = GetBlessure())
		{
			if (Blessure->EstFige())
			{
				return 0.f;
			}
		}
	}
	float Vitesse = Super::GetMaxSpeed();
	// A20 : accroupi ou couché, au sol : leur vitesse (Arrestation.csv), puis ce qui ralentit ; jamais de course
	if (IsCrouching() && (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking) && LigneAJour())
	{
		Vitesse = bVeutRamper ? Ligne.rampe_vitesse_cm_s : Ligne.accroupi_vitesse_cm_s;
		if (const UHotPointArrestation* Arrestation = GetArrestation())
		{
			Vitesse *= Arrestation->GetFacteurVitesse();
		}
		return Vitesse * FacteurSoin();
	}
	// à pied (au sol ou en l'air pendant un saut) : la course, puis ce qui ralentit ; la nage et le vol (survol) ne changent pas
	if (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling)
	{
		if (CourseAutorisee() && VitesseCourseCmS > Vitesse)
		{
			Vitesse = VitesseCourseCmS;
		}
		if (const UHotPointArrestation* Arrestation = GetArrestation())
		{
			Vitesse *= Arrestation->GetFacteurVitesse();
		}
		// S5 : pendant un soin, on marche (60 %) ; la trousse : immobile
		Vitesse *= FacteurSoin();
	}
	return Vitesse;
}

float UHotPointMouvement::FacteurSoin() const
{
	float Facteur = UHotPointSoins::FacteurVitesseIndex(SoinMouvement);
	// sur le serveur : le plus lent du soin envoyé par le joueur et du sien (un joueur qui effacerait son soin est corrigé)
	if (CharacterOwner && CharacterOwner->HasAuthority())
	{
		if (const UHotPointSoins* Soins = CharacterOwner->FindComponentByClass<UHotPointSoins>())
		{
			Facteur = FMath::Min(Facteur, UHotPointSoins::FacteurVitesseIndex(UHotPointSoins::IndexDe(Soins->GetSoinEnCours())));
		}
	}
	return Facteur;
}

bool UHotPointMouvement::EstEnSoin() const
{
	if (SoinMouvement != 0)
	{
		return true;
	}
	const UHotPointSoins* Soins = (CharacterOwner && CharacterOwner->HasAuthority()) ? CharacterOwner->FindComponentByClass<UHotPointSoins>() : nullptr;
	return Soins && Soins->EstEnSoin();
}

bool UHotPointMouvement::CanAttemptJump() const
{
	const UHotPointArrestation* Arrestation = GetArrestation();
	const UHotPointBlessure* Blessure = GetBlessure();
	return Super::CanAttemptJump() && !(Arrestation && Arrestation->PorteObjetLourd()) && !(Blessure && (Blessure->EstATerre() || Blessure->EstFige())) && !EstEnSoin();
}

bool UHotPointMouvement::DoJump(bool bReplayingMoves, float DeltaTime)
{
	// A20 : Espace devant un obstacle qu'on peut grimper : on grimpe au lieu de sauter (le même choix chez le joueur et sur le serveur,
	// rejoué pareil après une correction : DoJump est appelé avant le déplacement de chaque mouvement)
	if (EstEnEscalade() || bEscaladeEnAttente)
	{
		return false;
	}
	FHotPointEscalade Prevue;
	if (TrouverEscalade(Prevue))
	{
		// démarrée au début du déplacement de ce mouvement (PerformMovement), pas ici : passer en vol ici effacerait la touche de saut
		// (ACharacter::OnMovementModeChanged puis ResetJumpState, Character.cpp l.1527) avant que le mouvement enregistré la copie
		// (SetInitialPosition, CharacterMovementComponent.cpp l.12846) : le serveur ne recevrait jamais la demande. Unreal fait pareil
		// pour LaunchCharacter (HandlePendingLaunch, dans PerformMovement)
		EscaladeEnAttente = Prevue;
		bEscaladeEnAttente = true;
		return true;
	}
	if (!Super::DoJump(bReplayingMoves, DeltaTime))
	{
		return false;
	}
	// rejoué après une correction aussi : la réserve se recalcule mouvement par mouvement
	if (EnduranceActive())
	{
		HotPointEndurance::Sauter(Etat, Ligne, GetReserve());
	}
	return true;
}

bool UHotPointMouvement::TrouverEscalade(FHotPointEscalade& Sortie) const
{
	// un joueur seulement (les policiers IA ne grimpent pas), au sol, ni accroupi, ni chargé
	const UWorld* Monde = GetWorld();
	const UCapsuleComponent* Capsule = CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr;
	const UHotPointArrestation* Arrestation = GetArrestation();
	const TCHAR* Cote = CharacterOwner && CharacterOwner->HasAuthority() ? TEXT("serveur") : TEXT("joueur");
	auto Refus = [this, Cote](const FString& Raison)
	{
		UE_LOG(LogHotPointEscalade, Verbose, TEXT("%s (%s) : pas d'escalade, %s"), *GetNameSafe(CharacterOwner), Cote, *Raison);
		return false;
	};
	if (!Monde || !Capsule || !CharacterOwner->IsPlayerControlled() || !IsMovingOnGround() || IsCrouching() || !LigneAJour() || (Arrestation && (Arrestation->PorteObjetLourd() || Arrestation->EstImmobilise())))
	{
		return Refus(FString::Printf(TEXT("conditions (joueur %d, au sol %d, accroupi %d, ligne %d)"), CharacterOwner && CharacterOwner->IsPlayerControlled(), IsMovingOnGround(), IsCrouching(), bLigneValide));
	}
	const float Rayon = Capsule->GetScaledCapsuleRadius();
	const float Demi = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Centre = UpdatedComponent->GetComponentLocation();
	const FVector Pieds = Centre - FVector(0.0, 0.0, Demi);
	const FVector Avant = CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointEscalade), false, CharacterOwner);
	FCollisionObjectQueryParams Decor;
	Decor.AddObjectTypesToQuery(ECC_WorldStatic);
	Decor.AddObjectTypesToQuery(ECC_WorldDynamic);

	// 1. un obstacle devant, à mi-hauteur du plus petit obstacle qu'on grimpe, et face à lui
	const FVector A = Pieds + FVector(0.0, 0.0, Ligne.grimper_hauteur_min_cm * 0.5);
	const FVector B = A + Avant * (Rayon + Ligne.grimper_portee_cm);
	FHitResult Mur;
	if (!Monde->LineTraceSingleByObjectType(Mur, A, B, Decor, Requete) || FVector::DotProduct(Mur.ImpactNormal.GetSafeNormal2D(), -Avant) < 0.5)
	{
		return Refus(FString::Printf(TEXT("pas de mur devant (touché %d : %s à %.0f cm ; pieds %s, devant %s)"), Mur.bBlockingHit, *GetNameSafe(Mur.GetActor()), Mur.Distance, *Pieds.ToCompactString(), *Avant.ToCompactString()));
	}

	// 2. son dessus : plat, entre 0,6 et 2,5 m au-dessus des pieds
	const FVector Bord = Mur.ImpactPoint + Avant * (Rayon + 10.0);
	const FVector Haut(Bord.X, Bord.Y, Pieds.Z + Ligne.grimper_hauteur_max_cm + 5.0);
	const FVector Bas(Bord.X, Bord.Y, Pieds.Z + Ligne.grimper_hauteur_min_cm - 5.0);
	FHitResult Dessus;
	if (!Monde->LineTraceSingleByObjectType(Dessus, Haut, Bas, Decor, Requete) || Dessus.bStartPenetrating || Dessus.ImpactNormal.Z < 0.7)
	{
		return Refus(FString::Printf(TEXT("pas de dessus plat (touché %d : %s, dans l'objet %d, pente %.2f)"), Dessus.bBlockingHit, *GetNameSafe(Dessus.GetActor()), Dessus.bStartPenetrating, Dessus.ImpactNormal.Z));
	}
	const float Hauteur = static_cast<float>(Dessus.ImpactPoint.Z - Pieds.Z);
	if (Hauteur < Ligne.grimper_hauteur_min_cm || Hauteur > Ligne.grimper_hauteur_max_cm)
	{
		return Refus(FString::Printf(TEXT("hauteur %.0f cm hors de %.0f à %.0f"), Hauteur, Ligne.grimper_hauteur_min_cm, Ligne.grimper_hauteur_max_cm));
	}

	// 3. la place pour le personnage en haut, et pour monter au-dessus de son départ
	const FCollisionShape Forme = FCollisionShape::MakeCapsule(Rayon, Demi);
	const FVector Arrivee = Dessus.ImpactPoint + FVector(0.0, 0.0, Demi + 2.0);
	const FVector Monte(Centre.X, Centre.Y, Arrivee.Z);
	const bool bArriveeGenee = Monde->OverlapBlockingTestByChannel(Arrivee, FQuat::Identity, ECC_Pawn, Forme, Requete);
	if (bArriveeGenee || Monde->OverlapBlockingTestByChannel(Monte, FQuat::Identity, ECC_Pawn, Forme, Requete))
	{
		FString Genes;
		if (UE_GET_LOG_VERBOSITY(LogHotPointEscalade) >= ELogVerbosity::Verbose)
		{
			TArray<FOverlapResult> Chevauchements;
			Monde->OverlapMultiByChannel(Chevauchements, bArriveeGenee ? Arrivee : Monte, FQuat::Identity, ECC_Pawn, Forme, Requete);
			for (const FOverlapResult& C : Chevauchements)
			{
				if (C.bBlockingHit)
				{
					Genes += GetNameSafe(C.GetActor()) + TEXT("/") + GetNameSafe(C.GetComponent()) + TEXT(" ");
				}
			}
		}
		return Refus(FString::Printf(TEXT("pas de place %s (gêné par %s)"), bArriveeGenee ? TEXT("en haut") : TEXT("pour monter"), *Genes));
	}

	const AGameStateBase* EtatPartie = Monde->GetGameState();
	Sortie.DebutS = EtatPartie ? EtatPartie->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
	Sortie.Depart = Pieds;
	Sortie.Arrivee = Dessus.ImpactPoint;
	Sortie.HauteurCm = Hauteur;
	Sortie.DureeS = Ligne.grimper_duree_s;
	return true;
}

uint16 UHotPointMouvement::GuiderVers(const FVector& Cible, float DureeS, float DebutS)
{
	TSharedPtr<FRootMotionSource_MoveToForce> Guide = MakeShared<FRootMotionSource_MoveToForce>();
	Guide->InstanceName = MvtNomEscalade;
	Guide->AccumulateMode = ERootMotionAccumulateMode::Override;
	Guide->Priority = 500;
	Guide->Duration = FMath::Max(0.05f, DureeS);
	Guide->StartLocation = UpdatedComponent->GetComponentLocation();
	Guide->TargetLocation = Cible;
	Guide->bRestrictSpeedToExpected = true;
	Guide->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
	Guide->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
	if (DebutS >= 0.f)
	{
		Guide->StartTime = DebutS;
	}
	return ApplyRootMotionSource(Guide);
}

void UHotPointMouvement::DemarrerEscalade(const FHotPointEscalade& Prevue, float DeltaTime)
{
	const float Demi = CharacterOwner ? CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	// en deux temps, la durée partagée selon les distances : monter tout droit le long du mur (vérifié libre par TrouverEscalade),
	// puis avancer sur le dessus ; une seule ligne droite passerait à travers le coin de l'obstacle
	const FVector Depart = UpdatedComponent->GetComponentLocation();
	CibleEscalade = FVector(Prevue.Arrivee) + FVector(0.0, 0.0, Demi + 2.0);
	const FVector Haut(Depart.X, Depart.Y, CibleEscalade.Z);
	const float Montee = static_cast<float>(FMath::Max(1.0, Haut.Z - Depart.Z));
	const float Avance = static_cast<float>(FMath::Max(1.0, FVector::Dist2D(Haut, CibleEscalade)));
	const float Duree = FMath::Max(0.2f, Prevue.DureeS);
	const float DureeMontee = FMath::Clamp(Duree * Montee / (Montee + Avance), 0.1f, Duree - 0.1f);
	DureeAvanceS = Duree - DureeMontee;
	SetMovementMode(MOVE_Flying);
	// le guide part du début de CE mouvement, chez le joueur comme sur le serveur. Sans heure de départ, Unreal la met à la fin du
	// mouvement (ApplyRootMotionSource) ; le serveur compte depuis le début du mouvement et le joueur depuis la fin
	// (FRootMotionSourceGroup::PrepareRootMotion, RootMotionSource.cpp l.1520-1580) : le serveur démarrait une image plus tard, et
	// l'écart de position donnait des corrections. La 2e phase, posée à la fin d'un mouvement, part au suivant des deux côtés
	float Debut = -1.f;
	if (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_AutonomousProxy)
	{
		if (const FNetworkPredictionData_Client_Character* Client = GetPredictionData_Client_Character())
		{
			Debut = Client->CurrentTimeStamp - DeltaTime;
		}
	}
	else if (CharacterOwner && CharacterOwner->GetLocalRole() == ROLE_Authority && !CharacterOwner->IsLocallyControlled())
	{
		if (const FNetworkPredictionData_Server_Character* Serveur = GetPredictionData_Server_Character())
		{
			Debut = Serveur->CurrentClientTimeStamp - DeltaTime;
		}
	}
	IdEscalade = GuiderVers(Haut, DureeMontee, Debut);
	PhaseEscalade = 1;
	UE_LOG(LogHotPointEscalade, Verbose, TEXT("%s (%s) : escalade commencée (guide %d, montée %.2f s)"), *GetNameSafe(CharacterOwner), CharacterOwner && CharacterOwner->HasAuthority() ? TEXT("serveur") : TEXT("joueur"), IdEscalade, DureeMontee);
	Escalade = Prevue;
	// grimper coûte comme un effort ponctuel (A1, A20 : 2 unités)
	if (EnduranceActive())
	{
		HotPointEndurance::Depenser(Etat, Ligne.endurance_grimper, GetReserve());
	}
}

void UHotPointMouvement::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);
	// la montée finie : on avance sur le dessus ; l'avance finie (ou un guide retiré par une correction) : on repart en marche, en haut
	if (PhaseEscalade != 0)
	{
		const TSharedPtr<FRootMotionSource> Guide = IdEscalade != 0 ? GetRootMotionSourceByID(IdEscalade) : TSharedPtr<FRootMotionSource>();
		if (!Guide.IsValid() || Guide->Status.HasFlag(ERootMotionSourceStatusFlags::Finished))
		{
			UE_LOG(LogHotPointEscalade, Verbose, TEXT("%s (%s) : phase %d finie (guide %d %s, mode %d)"), *GetNameSafe(CharacterOwner), CharacterOwner && CharacterOwner->HasAuthority() ? TEXT("serveur") : TEXT("joueur"), PhaseEscalade, IdEscalade, Guide.IsValid() ? TEXT("fini") : TEXT("absent"), static_cast<int32>(MovementMode));
			if (IdEscalade != 0)
			{
				RemoveRootMotionSourceByID(IdEscalade);
			}
			if (PhaseEscalade == 1 && Guide.IsValid())
			{
				IdEscalade = GuiderVers(CibleEscalade, DureeAvanceS);
				PhaseEscalade = 2;
			}
			else
			{
				IdEscalade = 0;
				PhaseEscalade = 0;
				if (MovementMode == MOVE_Flying)
				{
					SetMovementMode(MOVE_Walking);
				}
			}
		}
	}
}

void UHotPointMouvement::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// A20 : la capsule et la vitesse accroupi viennent d'Arrestation.csv (la ligne peut changer avec la version)
	if (LigneAJour())
	{
		if (!FMath::IsNearlyEqual(GetCrouchedHalfHeight(), Ligne.accroupi_demi_hauteur_cm))
		{
			SetCrouchedHalfHeight(Ligne.accroupi_demi_hauteur_cm);
		}
		MaxWalkSpeedCrouched = Ligne.accroupi_vitesse_cm_s;
	}
	// sans contrôleur (assis dans une voiture : c'est elle qui est conduite) il n'y a plus aucun mouvement ; la réserve remonte quand même,
	// au même rythme chez le joueur et sur le serveur. Avec un contrôleur, c'est PerformMovement qui s'en charge, mouvement par mouvement.
	if (MovementMode == MOVE_None && DeltaTime > 0.f && CharacterOwner && !CharacterOwner->GetController())
	{
		AvancerEndurance(DeltaTime, false);
	}
	// S5 : le soin de ce mouvement, chez celui qui le contrôle (joueur, hôte, IA) ; un invité l'envoie au serveur avec le mouvement
	if (CharacterOwner && CharacterOwner->IsLocallyControlled())
	{
		const UHotPointSoins* Soins = CharacterOwner->FindComponentByClass<UHotPointSoins>();
		SoinMouvement = Soins ? Soins->GetIndexMouvement() : 0;
	}
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHotPointMouvement::PerformMovement(float DeltaTime)
{
	// déplacement coupé (à terre, plaqué) : Unreal sort de PerformMovement sans appeler OnMovementUpdated ; la réserve remonte quand même,
	// dans le mouvement lui-même, pour que le joueur et le serveur (et un rejeu après correction) comptent pareil
	// A20 : l'escalade décidée par DoJump dans ce mouvement (chez le joueur, sur le serveur, et en rejouant après une correction)
	if (bEscaladeEnAttente)
	{
		bEscaladeEnAttente = false;
		DemarrerEscalade(EscaladeEnAttente, DeltaTime);
	}
	const bool bSansDeplacement = MovementMode == MOVE_None;
	Super::PerformMovement(DeltaTime);
	if (bSansDeplacement)
	{
		AvancerEndurance(DeltaTime, false);
	}
}

void UHotPointMouvement::OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity)
{
	Super::OnMovementUpdated(DeltaSeconds, OldLocation, OldVelocity);
	AvancerEndurance(DeltaSeconds, CourtPendantCeMouvement());
}

void UHotPointMouvement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	// sur le serveur, la demande de course du joueur arrive avec chaque mouvement
	bVeutCourir = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bVeutRamper = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
	// S5 : le soin vu par le joueur (rejoué tel quel chez lui après une correction)
	SoinMouvement = ((Flags & FSavedMove_Character::FLAG_Custom_2) ? 1 : 0) | ((Flags & FSavedMove_Character::FLAG_Custom_3) ? 2 : 0);
}

FNetworkPredictionData_Client* UHotPointMouvement::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UHotPointMouvement* Moi = const_cast<UHotPointMouvement*>(this);
		Moi->ClientPredictionData = new FHotPointPredictionClient(*this);
	}
	return ClientPredictionData;
}

bool UHotPointMouvement::ServerCheckClientError(float ClientTimeStamp, float DeltaTime, const FVector& Accel, const FVector& ClientWorldLocation, const FVector& RelativeClientLocation, FMovementBaseInterfaceData* ClientMovementBaseInterfaceData, FName ClientBaseBoneName, uint8 ClientMovementMode)
{
	if (Super::ServerCheckClientError(ClientTimeStamp, DeltaTime, Accel, ClientWorldLocation, RelativeClientLocation, ClientMovementBaseInterfaceData, ClientBaseBoneName, ClientMovementMode))
	{
		return true;
	}
	if (!EnduranceActive())
	{
		return false;
	}
	// notre conteneur (constructeur) : le mouvement en cours de traitement porte la réserve annoncée par le joueur
	const FHotPointDonneesMouvement* Donnees = static_cast<const FHotPointDonneesMouvement*>(GetCurrentNetworkMoveData());
	if (!Donnees)
	{
		return false;
	}
	const float Serveur = GetEndurance();
	if (FMath::Abs(Donnees->Endurance - Serveur) <= Ligne.endurance_ecart)
	{
		return false;
	}

	// écart : le serveur renvoie sa réserve dans la correction (ReponseMouvement) ; un tricheur est ramené à la vérité du serveur
	++EcartsEnduranceServeur;
	const UWorld* Monde = GetWorld();
	const double Maintenant = Monde ? Monde->GetTimeSeconds() : 0.0;
	if (Maintenant - DernierJournalEcart >= MvtPeriodeJournalEcartS)
	{
		DernierJournalEcart = Maintenant;
		UE_LOG(LogHotPoint, Warning, TEXT("Arrestation : endurance de %s corrigée par le serveur (joueur %.1f, serveur %.1f, écart toléré %.1f ; %d écart(s) depuis le début)"),
			CharacterOwner ? *CharacterOwner->GetName() : TEXT("?"), Donnees->Endurance, Serveur, Ligne.endurance_ecart, EcartsEnduranceServeur);
	}
	return true;
}

void UHotPointMouvement::ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& MoveResponse)
{
	if (MoveResponse.IsCorrection())
	{
		// notre conteneur (constructeur) : la réserve du serveur au mouvement corrigé ; les mouvements suivants seront rejoués à partir d'elle
		Etat = static_cast<const FHotPointReponseMouvement&>(MoveResponse).Endurance;
		++CorrectionsRecues;
	}
	Super::ClientHandleMoveResponse(MoveResponse);
}
