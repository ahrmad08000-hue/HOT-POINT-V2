// Les soins : voir HotPointSoins.h

#include "Prison/HotPointSoins.h"
#include "Competences/HotPointCompetences.h"
#include "Player/HotPointATerrePack.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Data/HotPointTableCsv.h"
#include "Player/HotPointPersonnage.h"
#include "Sac/HotPointSac.h"
#include "Sac/HotPointSacContenu.h"
#include "Weapons/HotPointSante.h"
#include "Equipement/HotPointArmure.h"
#include "Equipement/HotPointPriseGilet.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "Core/HotPointEvenements.h"
#include "Core/HotPointTypes.h"
#include "HotPoint.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

namespace
{
	FHotPointTableCsv& SoiTable()
	{
		static FHotPointTableCsv Instance(TEXT("/Game/Prison/Donnees/DT_Soins.DT_Soins"), TEXT("Data/Soins.csv"), &FHotPointLigneSoin::StaticStruct);
		return Instance;
	}

	const FName SoiRelever(TEXT("RELEVER"));
	const FName SoiDose(TEXT("DOSE_RELEVAGE"));
	const FName SoiTrousse(TEXT("TROUSSE_SOINS"));
	const FName SoiSol(TEXT("sol"));

	/** 02.16 : santé + bouclier (un coup reçu fait baisser l'un ou l'autre : il coupe le soin) */
	float SoiProtection(const AActor* Qui)
	{
		const UHotPointSante* S = Qui ? Qui->FindComponentByClass<UHotPointSante>() : nullptr;
		const UHotPointArmure* A = Qui ? Qui->FindComponentByClass<UHotPointArmure>() : nullptr;
		return (S ? S->GetSante() : 0.f) + (A ? A->GetArmure() : 0.f);
	}

	/** 02.16 : le composant de soins du joueur local (celui qui a la main sur son personnage) */
	UHotPointSoins* SoiDuJoueurLocal(UWorld* Monde)
	{
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (It->IsLocallyControlled())
			{
				if (UHotPointSoins* S = It->FindComponentByClass<UHotPointSoins>())
				{
					return S;
				}
			}
		}
		return nullptr;
	}

	// Essais réseau sans clavier : la touche H du joueur local du pack (même chemin que la vraie touche)
	FAutoConsoleCommandWithWorldAndArgs CommandeSoinH(TEXT("HotPoint.Soins.H"), TEXT("Essai : appuie sur H (soin) pour le joueur local du pack"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Monde)
		{
			UHotPointSoins* Soins = SoiDuJoueurLocal(Monde);
			if (Soins)
			{
				// prise en compte à l'image suivante par le composant, comme la vraie touche (une demande envoyée depuis la console ne
				// partait pas vers le serveur : piège vu le 30/11 avec la prise du gilet)
				Soins->bHSimulee = true;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("SOINS : H %s"), Soins ? *FString::Printf(TEXT("pour %s"), *GetNameSafe(Soins->GetOwner())) : TEXT("SANS composant de soins"));
		}));
}

UHotPointSoins::UHotPointSoins()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

const TArray<FName>& UHotPointSoins::SoinsDuSac()
{
	static const TArray<FName> Soins = { TEXT("PANSEMENT"), TEXT("AUTOINJECTEUR"), TEXT("TROUSSE_SOINS") };
	return Soins;
}

bool UHotPointSoins::TrouverLigne(FName Nom, FHotPointLigneSoin& Sortie)
{
	return SoiTable().TrouverLigne(Nom, &Sortie);
}

void UHotPointSoins::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointSoins, SoinEnCours);
	DOREPLIFETIME(UHotPointSoins, DebutS);
	DOREPLIFETIME(UHotPointSoins, DureeS);
	DOREPLIFETIME_CONDITION(UHotPointSoins, Reserve, COND_OwnerOnly);
}

void UHotPointSoins::BeginPlay()
{
	Super::BeginPlay();
	// tirer pendant un soin le coupe (demande de S8 : chaque tir accepté diffuse un crime « Tir », sans dépendre du code des armes)
	if (EstServeur())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			HCrime = Canal->OnCrime.AddUObject(this, &UHotPointSoins::SurCrime);
		}
	}
	// l'objet tenu (du pack) n'existe que là où l'on affiche
	if (GetWorld() && GetWorld()->GetNetMode() != NM_DedicatedServer && GetOwner())
	{
		ObjetTenu = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("ObjetSoin"));
		ObjetTenu->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ObjetTenu->SetCastShadow(true);
		ObjetTenu->SetVisibility(false);
		ObjetTenu->SetupAttachment(GetOwner()->GetRootComponent());
		ObjetTenu->RegisterComponent();
	}
}

void UHotPointSoins::EndPlay(const EEndPlayReason::Type Raison)
{
	if (HCrime.IsValid())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			Canal->OnCrime.Remove(HCrime);
		}
		HCrime.Reset();
	}
	Super::EndPlay(Raison);
}

void UHotPointSoins::SurCrime(const FHotPointCrime& Crime)
{
	if (Crime.Type == EHotPointTypeCrime::Tir && Crime.Auteur == GetOwner())
	{
		ServeurArreter(TEXT("TIR"));
	}
}

bool UHotPointSoins::EstServeur() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

double UHotPointSoins::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

float UHotPointSoins::Sante() const
{
	const UHotPointSante* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSante>() : nullptr;
	return S ? S->GetSante() : 0.f;
}

float UHotPointSoins::GetProgression() const
{
	if (!EstEnSoin() || DureeS <= 0.f)
	{
		return -1.f;
	}
	return FMath::Clamp(static_cast<float>((HeureServeur() - DebutS) / DureeS), 0.f, 1.f);
}

uint8 UHotPointSoins::IndexDe(FName Soin)
{
	const int32 Index = Soin.IsNone() ? INDEX_NONE : SoinsDuSac().IndexOfByKey(Soin);
	return Index == INDEX_NONE ? 0 : static_cast<uint8>(Index + 1);
}

float UHotPointSoins::FacteurVitesseIndex(uint8 Index)
{
	if (Index == 0 || Index > SoinsDuSac().Num())
	{
		return 1.f;
	}
	// lu à chaque mouvement pendant un soin : les vitesses de Soins.csv sont gardées et relues au plus une fois par seconde
	static TArray<float> Facteurs;
	static double LuA = -1.0;
	const double Maintenant = FPlatformTime::Seconds();
	if (Facteurs.Num() != SoinsDuSac().Num() || Maintenant - LuA > 1.0)
	{
		LuA = Maintenant;
		Facteurs.SetNum(SoinsDuSac().Num());
		for (int32 I = 0; I < Facteurs.Num(); ++I)
		{
			FHotPointLigneSoin L;
			Facteurs[I] = TrouverLigne(SoinsDuSac()[I], L) ? FMath::Clamp(L.vitesse_pct / 100.f, 0.f, 1.f) : 1.f;
		}
	}
	return Facteurs[Index - 1];
}

FName UHotPointSoins::GetSoinEffectif() const
{
	return EstEnSoin() ? SoinEnCours : SoinPrevu;
}

bool UHotPointSoins::EstAGenoux() const
{
	return GetSoinEffectif() == SoiTrousse;
}

// ============================================================================================================
// Serveur
// ============================================================================================================

FName UHotPointSoins::ChoisirSoin(FString* Raison) const
{
	auto Non = [Raison](const TCHAR* Pourquoi) -> FName
	{
		if (Raison)
		{
			*Raison = Pourquoi;
		}
		return NAME_None;
	};
	const UHotPointSante* S = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!S)
	{
		return Non(TEXT("pas un personnage"));
	}
	if (EstEnSoin())
	{
		return Non(TEXT("déjà en train de se soigner"));
	}
	// à terre, plaqué, menotté, en voiture, les mains occupées (relever, menotter, prendre un gilet) : pas de soin
	const FString Empeche = Empechement();
	if (!Empeche.IsEmpty())
	{
		if (Raison)
		{
			*Raison = Empeche;
		}
		return NAME_None;
	}
	const float Manque = S->GetSanteMax() - S->GetSante();
	if (Manque < 1.f)
	{
		return Non(TEXT("santé pleine"));
	}
	if (!UtiliseReserve() && !UHotPointSac::De(GetOwner()))
	{
		return Non(TEXT("pas de sac"));
	}
	// sans gaspiller : le plus fort dont les points ne dépassent pas ce qui manque ; sinon le plus petit qu'on a (repère : le soin
	// automatique d'Apex Legends, qui prend la bonne trousse selon ce qui manque)
	FName Choix = NAME_None;
	FName PlusPetit = NAME_None;
	for (const FName& Soin : SoinsDuSac())
	{
		FHotPointLigneSoin L;
		if (Combien(Soin) <= 0 || !TrouverLigne(Soin, L))
		{
			continue;
		}
		if (PlusPetit.IsNone())
		{
			PlusPetit = Soin;
		}
		if (L.soin_pv <= Manque)
		{
			Choix = Soin;
		}
	}
	if (Choix.IsNone())
	{
		Choix = PlusPetit;
	}
	return Choix.IsNone() ? Non(TEXT("aucun soin dans le sac")) : Choix;
}

bool UHotPointSoins::ServeurCommencer()
{
	FString Raison;
	const FName Soin = EstServeur() ? ChoisirSoin(&Raison) : NAME_None;
	FHotPointLigneSoin L;
	if (Soin.IsNone() || !TrouverLigne(Soin, L))
	{
		++NbRefus;
		UE_LOG(LogHotPoint, Warning, TEXT("SOINS : %s REFUSE (%s)"), *GetNameSafe(GetOwner()), Raison.IsEmpty() ? TEXT("Soins.csv") : *Raison);
		return false;
	}
	SoinEnCours = Soin;
	DebutS = HeureServeur();
	DureeS = FMath::Max(0.1f, HotPointCompetences::Reduire(GetOwner(), TEXT("SOIN_DUREE"), L.duree_s));
	SanteDebut = SoiProtection(GetOwner());
	UE_LOG(LogHotPoint, Warning, TEXT("SOINS : %s commence %s (%.1f s, sante %.0f)"), *GetNameSafe(GetOwner()), *Soin.ToString(), DureeS, Sante());
	return true;
}

void UHotPointSoins::ServeurArreter(FName Raison)
{
	if (!EstServeur() || !EstEnSoin())
	{
		return;
	}
	const FName Soin = SoinEnCours;
	SoinEnCours = NAME_None;
	UE_LOG(LogHotPoint, Warning, TEXT("SOINS : %s : %s COUPE (%s)"), *GetNameSafe(GetOwner()), *Soin.ToString(), *Raison.ToString());
	OnSoin.Broadcast(GetOwner(), Soin, false);
}

void UHotPointSoins::DemanderSoin()
{
	const bool bArreter = EstEnSoin() || !SoinPrevu.IsNone();
	if (!EstServeur())
	{
		// prédiction : le même choix que le serveur, d'après le sac (le contenu est envoyé à son propriétaire) et la santé répliqués ;
		// le mouvement ralentit tout de suite chez le joueur ET, par le drapeau du mouvement, sur le serveur (aucune correction)
		SoinPrevu = bArreter ? NAME_None : ChoisirSoin();
		PrevuDepuisS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	}
	ServeurDemanderSoin(bArreter);
}

void UHotPointSoins::ServeurDemanderSoin_Implementation(bool bArreter)
{
	if (bArreter)
	{
		ServeurArreter(TEXT("ARRET"));
	}
	else if (!ServeurCommencer())
	{
		ClientSoinRefuse();
	}
}

void UHotPointSoins::ClientSoinRefuse_Implementation()
{
	SoinPrevu = NAME_None;
}

void UHotPointSoins::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// chez le joueur : le soin prévu cède la place à celui du serveur dès qu'il arrive (ou est oublié après 1 s sans réponse)
	if (!SoinPrevu.IsNone() && (EstEnSoin() || (GetWorld() && GetWorld()->GetTimeSeconds() - PrevuDepuisS > 1.0)))
	{
		SoinPrevu = NAME_None;
	}
	TickJoueurDuPack();
	if (EstServeur() && EstEnSoin())
	{
		const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(GetOwner());
		const ACharacter* Corps = Cast<ACharacter>(GetOwner());
		// un coup reçu (santé ou bouclier) coupe le soin (GAME_DESIGN §6) ; à terre, tenu, en voiture aussi
		if (SoiProtection(GetOwner()) < SanteDebut - 0.01f)
		{
			ServeurArreter(TEXT("TOUCHE"));
		}
		else if (Perso ? (Perso->EstNeutralise() || Perso->EstEnVoiture()) : !Empechement().IsEmpty())
		{
			ServeurArreter(TEXT("AUTRE"));
		}
		else if (!Perso && Corps && Corps->GetCharacterMovement() && Corps->GetCharacterMovement()->IsFalling())
		{
			// 02.16 : le joueur du pack qui saute coupe son soin (GAME_DESIGN §6 : « sans courir ni sauter »)
			ServeurArreter(TEXT("SAUT"));
		}
		else if (HeureServeur() - DebutS >= DureeS)
		{
			const FName Soin = SoinEnCours;
			FHotPointLigneSoin L;
			UHotPointSac* Sac = UHotPointSac::De(GetOwner());
			const int32 Index = SoinsDuSac().IndexOfByKey(Soin);
			// l'objet ne quitte le sac (ou la réserve) qu'à la fin réussie (S6 : ServeurRetirer)
			bool bRetire = false;
			if (TrouverLigne(Soin, L))
			{
				if (UtiliseReserve())
				{
					bRetire = Reserve.IsValidIndex(Index) && Reserve[Index] > 0;
					if (bRetire)
					{
						--Reserve[Index];
					}
				}
				else
				{
					bRetire = Sac && Sac->ServeurRetirer(Soin, 1) == 1;
				}
			}
			if (bRetire)
			{
				float Rendu = 0.f;
				if (UHotPointSante* S = GetOwner()->FindComponentByClass<UHotPointSante>())
				{
					Rendu = S->ServeurSoigner(HotPointCompetences::Augmenter(GetOwner(), TEXT("SOIN_PV"), L.soin_pv));
				}
				SoinEnCours = NAME_None;
				++NbReussis;
				UE_LOG(LogHotPoint, Warning, TEXT("SOINS : %s : %s FINI apres %.2f s (+%.0f, sante %.0f)"), *GetNameSafe(GetOwner()), *Soin.ToString(), HeureServeur() - DebutS, Rendu, Sante());
				OnSoin.Broadcast(GetOwner(), Soin, true);
			}
			else
			{
				ServeurArreter(TEXT("PLUS_DANS_LE_SAC"));
			}
		}
	}
	if (ObjetTenu)
	{
		MontrerObjet();
	}
}

// ============================================================================================================
// L'objet du pack, tenu ou posé (machine qui affiche)
// ============================================================================================================

void UHotPointSoins::MontrerObjet()
{
	// chez le joueur qui se soigne : dès H (le soin prévu), sans attendre le serveur
	FName Voulu = GetSoinEffectif();
	const UHotPointBlessure* Blessure = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointBlessure>() : nullptr;
	if (Voulu.IsNone() && Blessure && !Blessure->EstMort())
	{
		// pendant qu'il relève un allié : le bandage roulé, ou la seringue de la dose de relevage
		Voulu = Blessure->GetGesteMains() == EHotPointGesteMains::Relever ? SoiRelever
			: (Blessure->GetGesteMains() == EHotPointGesteMains::Dose ? SoiDose : NAME_None);
	}
	const ACharacter* Perso = Cast<ACharacter>(GetOwner());
	// l'objet dans la main suit le corps : caché à son joueur en première personne, vu en troisième (S8, touche V, 12/11)
	if (Perso && Perso->GetMesh() && ObjetTenu->GetAttachParent() == Perso->GetMesh())
	{
		ObjetTenu->SetOwnerNoSee(Perso->GetMesh()->bOwnerNoSee);
	}
	if (Voulu == ObjetMontre)
	{
		return;
	}
	ObjetMontre = Voulu;
	FHotPointLigneSoin L;
	UStaticMesh* Modele = (!Voulu.IsNone() && TrouverLigne(Voulu, L)) ? LoadObject<UStaticMesh>(nullptr, *L.modele) : nullptr;
	if (!Modele || !Perso)
	{
		ObjetTenu->SetVisibility(false);
		return;
	}
	ObjetTenu->SetStaticMesh(Modele);
	const FVector Decalage(L.dec_x, L.dec_y, L.dec_z);
	const FRotator Rotation(L.rot_tangage, L.rot_lacet, L.rot_roulis);
	if (FName(*L.accroche) == SoiSol)
	{
		// la trousse ouverte, posée au sol devant lui : vue de tous, lui compris
		ObjetTenu->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		const FVector Pieds = Perso->GetActorLocation() - FVector(0.0, 0.0, Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		ObjetTenu->SetWorldLocationAndRotation(Pieds + Perso->GetActorRotation().RotateVector(Decalage), Perso->GetActorRotation() + Rotation);
		ObjetTenu->SetOwnerNoSee(false);
	}
	else
	{
		// dans la main (os de Manny, le même squelette pour tous) ; vu ou caché à son joueur comme son corps (première ou troisième personne)
		ObjetTenu->AttachToComponent(Perso->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(*L.accroche));
		ObjetTenu->SetRelativeLocationAndRotation(Decalage, Rotation);
		ObjetTenu->SetOwnerNoSee(Perso->GetMesh()->bOwnerNoSee);
	}
	ObjetTenu->SetVisibility(true);
}

// ============================================================================================================
// 02.16 (30/11) : le joueur du pack (sans sac : réserve tenue par le serveur)
// ============================================================================================================

bool UHotPointSoins::UtiliseReserve() const
{
	return GetOwner() && !GetOwner()->IsA<AHotPointPersonnage>() && !UHotPointSac::De(GetOwner());
}

int32 UHotPointSoins::Combien(FName Soin) const
{
	if (UtiliseReserve())
	{
		const int32 Index = SoinsDuSac().IndexOfByKey(Soin);
		return Reserve.IsValidIndex(Index) ? Reserve[Index] : 0;
	}
	const UHotPointSac* Sac = UHotPointSac::De(GetOwner());
	return Sac ? Sac->GetContenu().Combien(Soin) : 0;
}

void UHotPointSoins::ServeurDefinirReserve(int32 Pansements, int32 Autoinjecteurs, int32 Trousses)
{
	if (!EstServeur())
	{
		return;
	}
	Reserve = { static_cast<uint8>(FMath::Clamp(Pansements, 0, 255)), static_cast<uint8>(FMath::Clamp(Autoinjecteurs, 0, 255)), static_cast<uint8>(FMath::Clamp(Trousses, 0, 255)) };
	// 05.3 (04/12) : le joueur du pack a son sac : ces nombres y sont mis exactement (le sac fait foi)
	if (UHotPointSac* Sac = !GetOwner()->IsA<AHotPointPersonnage>() ? UHotPointSac::De(GetOwner()) : nullptr)
	{
		const int32 Voulus[3] = { Pansements, Autoinjecteurs, Trousses };
		for (int32 I = 0; I < 3; ++I)
		{
			const FName Soin = SoinsDuSac()[I];
			const int32 Ecart = FMath::Max(0, Voulus[I]) - Sac->GetContenu().Combien(Soin);
			if (Ecart > 0)
			{
				Sac->RecevoirObjet(Soin, Ecart, 0);
			}
			else if (Ecart < 0)
			{
				Sac->ServeurRetirer(Soin, -Ecart);
			}
		}
	}
}

void UHotPointSoins::ServeurRemplirReserve(EHotPointEquipe Camp)
{
	TArray<TMap<FString, FString>> Csv;
	HotPointUI::LireCsv(TEXT("Data/SoinsDepart.csv"), Csv);
	const FString Nom = Camp == EHotPointEquipe::Police ? TEXT("POLICE") : TEXT("BANDIT");
	for (const TMap<FString, FString>& L : Csv)
	{
		if (HotPointUI::Chaine(L, TEXT("Name")) == Nom)
		{
			const int32 Voulus[3] = { FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("pansement"))), FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("autoinjecteur"))),
				FMath::RoundToInt(HotPointUI::Nombre(L, TEXT("trousse_soins"))) };
			// 05.3 : avec un sac, complété jusqu'à ces nombres (jamais retiré : ce qu'il a trouvé en plus lui reste)
			if (!UtiliseReserve())
			{
				ServeurDefinirReserve(FMath::Max(Voulus[0], Combien(SoinsDuSac()[0])), FMath::Max(Voulus[1], Combien(SoinsDuSac()[1])),
					FMath::Max(Voulus[2], Combien(SoinsDuSac()[2])));
			}
			else
			{
				ServeurDefinirReserve(Voulus[0], Voulus[1], Voulus[2]);
			}
			UE_LOG(LogHotPoint, Log, TEXT("SOINS : reserve de %s (%s) : %d pansements, %d auto-injecteurs, %d trousses"), *GetNameSafe(GetOwner()), *Nom,
				Combien(SoinsDuSac()[0]), Combien(SoinsDuSac()[1]), Combien(SoinsDuSac()[2]));
			return;
		}
	}
	UE_LOG(LogHotPoint, Error, TEXT("SOINS : Data/SoinsDepart.csv sans ligne %s"), *Nom);
}

FString UHotPointSoins::Empechement() const
{
	const AActor* Moi = GetOwner();
	if (const AHotPointPersonnage* Perso = Cast<AHotPointPersonnage>(Moi))
	{
		if (Perso->EstNeutralise() || Perso->EstEnVoiture() || Perso->EstEnMaintien() || (Perso->GetBlessure() && Perso->GetBlessure()->EstFige()))
		{
			return TEXT("à terre, tenu ou en voiture");
		}
		return FString();
	}
	const UHotPointSante* S = Moi ? Moi->FindComponentByClass<UHotPointSante>() : nullptr;
	if (!S)
	{
		return TEXT("pas un personnage");
	}
	if (S->EstATerre() || S->EstMort() || UHotPointATerrePack::EstNeutralise(Moi))
	{
		return TEXT("à terre ou menotté");
	}
	if (UHotPointPackJoueur::VoitureDe(Moi))
	{
		return TEXT("en voiture");
	}
	if (const UHotPointPriseGilet* Prise = UHotPointPriseGilet::De(Moi); Prise && Prise->GetCibleEnCours())
	{
		return TEXT("mains prises (gilet)");
	}
	return FString();
}

void UHotPointSoins::TickJoueurDuPack()
{
	ACharacter* Corps = Cast<ACharacter>(GetOwner());
	if (!Corps || Corps->IsA<AHotPointPersonnage>())
	{
		return;
	}
	// la trousse : à genoux, immobile (chaque machine : le serveur et le joueur, comme l'agonie) ; rendu à la fin, sauf à terre
	UCharacterMovementComponent* Mouvement = Corps->GetCharacterMovement();
	const UHotPointSante* S = Corps->FindComponentByClass<UHotPointSante>();
	const bool bTrousse = GetSoinEffectif() == SoiTrousse;
	if (Mouvement && bTrousse && !bImmobilise && !Mouvement->IsFalling())
	{
		bImmobilise = true;
		Mouvement->StopMovementImmediately();
		Mouvement->DisableMovement();
	}
	else if (Mouvement && !bTrousse && bImmobilise)
	{
		bImmobilise = false;
		if (!S || (!S->EstATerre() && !S->EstMort()))
		{
			Mouvement->SetMovementMode(MOVE_Walking);
		}
	}
	APlayerController* PC = Cast<APlayerController>(Corps->GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	if ((PC->WasInputKeyJustPressed(EKeys::H) || bHSimulee) && !UHotPointMenusPack::EstOuvert(GetWorld()))
	{
		DemanderSoin();
	}
	bHSimulee = false;
	const FName Effectif = GetSoinEffectif();
	FHotPointLigneSoin L;
	const int32 Nb0 = Combien(SoinsDuSac()[0]), Nb1 = Combien(SoinsDuSac()[1]), Nb2 = Combien(SoinsDuSac()[2]);
	if (!Effectif.IsNone() && TrouverLigne(Effectif, L))
	{
		Invite = FString::Printf(TEXT("%s — H : arrêter"), *L.nom);
		InviteAvancee = FMath::Max(0.f, GetProgression());
	}
	else if (S && S->GetSante() < S->GetSanteMax() - 0.5f && Empechement().IsEmpty() && Nb0 + Nb1 + Nb2 > 0)
	{
		// 02/12 (vu à l'image) : seulement ce qu'il a, au singulier ou au pluriel (« 2 pansements, 1 auto-injecteur »)
		TArray<FString> Morceaux;
		const TCHAR* Noms[3][2] = { { TEXT("pansement"), TEXT("pansements") }, { TEXT("auto-injecteur"), TEXT("auto-injecteurs") }, { TEXT("trousse"), TEXT("trousses") } };
		const int32 Nbs[3] = { Nb0, Nb1, Nb2 };
		for (int32 K = 0; K < 3; ++K)
		{
			if (Nbs[K] > 0)
			{
				Morceaux.Add(FString::Printf(TEXT("%d %s"), Nbs[K], Noms[K][Nbs[K] > 1 ? 1 : 0]));
			}
		}
		Invite = FString::Printf(TEXT("H — Se soigner (%s)"), *FString::Join(Morceaux, TEXT(", ")));
		InviteAvancee = -1.f;
	}
	else
	{
		Invite.Reset();
		InviteAvancee = -1.f;
	}
}

FString UHotPointSoins::EtatSoinsDe(const AActor* Acteur)
{
	const UHotPointSoins* Soins = Acteur ? Acteur->FindComponentByClass<UHotPointSoins>() : nullptr;
	if (!Soins)
	{
		return TEXT("aucun");
	}
	return FString::Printf(TEXT("soin %s ; reserve %d,%d,%d ; avancee %.2f ; invite '%s'"), Soins->EstEnSoin() ? *Soins->GetSoinEnCours().ToString() : TEXT("-"),
		Soins->Combien(SoinsDuSac()[0]), Soins->Combien(SoinsDuSac()[1]), Soins->Combien(SoinsDuSac()[2]), Soins->GetProgression(), *Soins->Invite);
}
