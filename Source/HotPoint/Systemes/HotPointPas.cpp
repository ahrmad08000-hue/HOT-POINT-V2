// Les bruits de pas : voir HotPointPas.h

#include "Systemes/HotPointPas.h"
#include "HotPoint.h"
#include "Data/HotPointTableCsv.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointJoueurFPS.h"
#include "Prison/HotPointMouvement.h"
#include "Systemes/HotPointChute.h"
#include "UnrealFramework/NarrativeCharacter.h"
#include "Weapons/HotPointSante.h"
#include "CoreGlobals.h"
#include "PNJ/HotPointCivil.h"
#include "Ville/Commerces/HotPointEmploye.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/DataTable.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"

namespace HotPointPasPrive
{
	FString Cle(EHotPointSolPas Sol, EHotPointAllurePas Allure)
	{
		return FString::Printf(TEXT("%s.%s"), HotPointSystemes::NomSol(Sol), HotPointSystemes::NomAllure(Allure));
	}

	EHotPointAllurePas AllureDuNom(const FName& Nom)
	{
		for (uint8 I = 1; I <= static_cast<uint8>(EHotPointAllurePas::Mains); ++I)
		{
			const EHotPointAllurePas A = static_cast<EHotPointAllurePas>(I);
			if (Nom == FName(HotPointSystemes::NomAllure(A)))
			{
				return A;
			}
		}
		return EHotPointAllurePas::Aucune;
	}

	float Db(float Decibels) { return FMath::Pow(10.f, Decibels / 20.f); }
}

bool UHotPointPas::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld() && !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void UHotPointPas::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	if (Monde.GetNetMode() == NM_DedicatedServer)
	{
		return;   // un serveur dédié de l'éditeur (essais) : personne n'écoute
	}
	Charger();
	for (TActorIterator<ACharacter> It(&Monde); It; ++It)
	{
		Suivre(*It);
	}
	Apparitions = Monde.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UHotPointPas::Suivre));
}

void UHotPointPas::Deinitialize()
{
	if (UWorld* Monde = GetWorld())
	{
		Monde->RemoveOnActorSpawnedHandler(Apparitions);
	}
	if (Chargement.IsValid())
	{
		Chargement->CancelHandle();
		Chargement.Reset();
	}
	Super::Deinitialize();
}

TStatId UHotPointPas::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointPas, STATGROUP_Tickables);
}

bool UHotPointPas::IsTickable() const
{
	const UWorld* Monde = GetWorld();
	return bPret && Monde && Monde->HasBegunPlay() && Monde->GetNetMode() != NM_DedicatedServer;
}

void UHotPointPas::Suivre(AActor* Acteur)
{
	ACharacter* Perso = Cast<ACharacter>(Acteur);
	if (!Perso || Perso->IsA<ANarrativeCharacter>())
	{
		return;   // les personnages de Narrative Pro (plugin gardé) ont leurs propres pas (marqueurs « Foley » de leurs animations)
	}
	for (const FSuivi& S : Suivis)
	{
		if (S.Perso.Get() == Perso)
		{
			return;
		}
	}
	FSuivi S;
	S.Perso = Perso;
	S.bPnj = Perso->IsA<AHotPointCivil>() || Perso->IsA<AHotPointEmploye>();
	Suivis.Add(S);
}

void UHotPointPas::Relire()
{
	bPret = false;
	Charger();
}

USoundAttenuation* UHotPointPas::FaireAttenuation(float PorteeM)
{
	// même modèle que les sons d'interaction et les ambiances (S7, S12) ; les pas des autres sont étouffés derrière un mur
	USoundAttenuation* Att = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& A = Att->Attenuation;
	const float PleinCm = 150.f;
	A.bAttenuate = true;
	A.bSpatialize = true;
	A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	A.AttenuationShape = EAttenuationShape::Sphere;
	A.AttenuationShapeExtents = FVector(PleinCm, 0.f, 0.f);
	A.FalloffDistance = FMath::Max(100.f, PorteeM * 100.f - PleinCm);
	A.dBAttenuationAtMax = -60.f;
	A.bAttenuateWithLPF = true;
	A.LPFRadiusMin = PleinCm;
	A.LPFRadiusMax = PorteeM * 100.f;
	A.LPFFrequencyAtMin = 20000.f;
	A.LPFFrequencyAtMax = 3500.f;
	A.bEnableOcclusion = true;                    // un pas derrière un mur s'entend sourd (CS2, Hunt) : une trace par son actif
	A.OcclusionTraceChannel = ECC_Visibility;
	A.OcclusionLowPassFilterFrequency = 1200.f;
	A.OcclusionVolumeAttenuation = 0.5f;
	A.OcclusionInterpolationTime = 0.05f;
	A.bEnableReverbSend = true;
	Garde.Add(Att);
	return Att;
}

void UHotPointPas::Charger()
{
	if (Chargement.IsValid())
	{
		Chargement->CancelHandle();   // un rechargement (HotPoint.Pas.Relire) remplace le précédent
		Chargement.Reset();
	}
	Allures.Reset();
	Banques.Reset();
	Garde.Reset();
	Chute = HotPointSystemes::LireChute();

	// ---- allures
	float PorteeMax = 0.f;
	if (const UDataTable* Table = HotPointSystemes::TablePasAllures().Charger())
	{
		for (const TPair<FName, uint8*>& KV : Table->GetRowMap())
		{
			const EHotPointAllurePas A = HotPointPasPrive::AllureDuNom(KV.Key);
			if (A == EHotPointAllurePas::Aucune)
			{
				UE_LOG(LogHotPoint, Error, TEXT("Data/Pas_Allures.csv : allure inconnue « %s »"), *KV.Key.ToString());
				continue;
			}
			FAllure& F = Allures.Add(A);
			F.Ligne = *reinterpret_cast<const FHotPointLignePasAllure*>(KV.Value);
			F.Attenuation = FaireAttenuation(F.Ligne.portee_m);
			F.AttenuationPnj = FaireAttenuation(F.Ligne.portee_pnj_m);
			F.Concurrence = NewObject<USoundConcurrency>(this);
			F.Concurrence->Concurrency.MaxCount = FMath::Max(1, F.Ligne.voix_max);
			F.Concurrence->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
			Garde.Add(F.Concurrence);
			PorteeMax = FMath::Max(PorteeMax, F.Ligne.portee_m);
		}
	}
	if (const FAllure* Marche = Allures.Find(EHotPointAllurePas::Marche)) { VitesseMarcheMin = Marche->Ligne.vitesse_min_cm_s; }
	if (const FAllure* Course = Allures.Find(EHotPointAllurePas::Course)) { VitesseCourseMin = Course->Ligne.vitesse_min_cm_s; }
	PorteeSuiviM = FMath::Max(10.f, PorteeMax + 5.f);

	// ---- sons
	TArray<FSoftObjectPath> Chemins;
	if (const UDataTable* Table = HotPointSystemes::TablePas().Charger())
	{
		for (const TPair<FName, uint8*>& KV : Table->GetRowMap())
		{
			FBanque& B = Banques.Add(KV.Key.ToString());
			B.Ligne = *reinterpret_cast<const FHotPointLignePas*>(KV.Value);
			for (const FString& C : HotPointSystemes::CheminsSons(B.Ligne))
			{
				Chemins.Add(FSoftObjectPath(C));
			}
		}
	}
	if (Chemins.Num() == 0)
	{
		UE_LOG(LogHotPoint, Error, TEXT("Bruits de pas : aucun son dans Data/Pas.csv"));
		bPret = true;
		return;
	}
	// chargés en tâche de fond au début de la partie (pas d'à-coup) ; un son absent est signalé, les autres jouent
	Chargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(Chemins,
		FStreamableDelegate::CreateUObject(this, &UHotPointPas::SurSonsCharges), FStreamableManager::AsyncLoadHighPriority);
	if (!Chargement.IsValid())
	{
		SurSonsCharges();
	}
}

void UHotPointPas::SurSonsCharges()
{
	int32 Total = 0;
	for (TPair<FString, FBanque>& KV : Banques)
	{
		KV.Value.Sons.Reset();
		for (const FString& C : HotPointSystemes::CheminsSons(KV.Value.Ligne))
		{
			if (USoundBase* Son = Cast<USoundBase>(FSoftObjectPath(C).ResolveObject()))
			{
				KV.Value.Sons.Add(Son);
				Garde.Add(Son);
				++Total;
			}
			else
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Data/Pas.csv, %s : son introuvable %s"), *KV.Key, *C);
			}
		}
	}
	UE_LOG(LogHotPoint, Log, TEXT("Bruits de pas : %d sons, %d lignes, %d allures"), Total, Banques.Num(), Allures.Num());
	bPret = true;
}

const APawn* UHotPointPas::PionLocal() const
{
	const UWorld* Monde = GetWorld();
	const APlayerController* Joueur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	return Joueur ? Joueur->GetPawn() : nullptr;
}

EHotPointSolPas UHotPointPas::LireSol(const FVector& Pieds, const AActor* Ignorer, bool& bSurfaceParDefaut) const
{
	bSurfaceParDefaut = false;
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return EHotPointSolPas::Beton;
	}
	FHitResult Touche;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointPasSol), false, Ignorer);
	Q.bReturnPhysicalMaterial = true;
	if (!Monde->LineTraceSingleByChannel(Touche, Pieds + FVector(0.f, 0.f, 30.f), Pieds - FVector(0.f, 0.f, 60.f), ECC_Visibility, Q))
	{
		return EHotPointSolPas::Beton;
	}
	bSurfaceParDefaut = UPhysicalMaterial::DetermineSurfaceType(Touche.PhysMaterial.Get()) == SurfaceType_Default;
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
	return HotPointSystemes::SolDepuisNoms(Noms);
}

void UHotPointPas::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* Monde = GetWorld();
	APlayerController* Joueur = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (!bPret || !Joueur || DeltaTime <= 0.f || Monde->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const double Debut = FPlatformTime::Seconds();
	FVector Oreille, Devant, Droite;
	Joueur->GetAudioListenerPosition(Oreille, Devant, Droite);
	const APawn* Moi = Joueur->GetPawn();

	for (int32 I = Suivis.Num() - 1; I >= 0; --I)
	{
		FSuivi& S = Suivis[I];
		ACharacter* Perso = S.Perso.Get();
		if (!Perso)
		{
			Suivis.RemoveAtSwap(I);
			continue;
		}
		const UCharacterMovementComponent* M = Perso->GetCharacterMovement();
		const FVector Position = Perso->GetActorLocation();
		if (!M || M->MovementMode == MOVE_None || Perso->IsHidden() || Perso->GetAttachParentActor())
		{
			// dans une voiture, caché ou figé : aucun pas, et le retour au sol ne compte pas comme un atterrissage
			S.bConnu = false;
			S.bEnLAir = false;
			continue;
		}
		const bool bSoi = Perso == Moi;
		const float DistanceM = static_cast<float>(FVector::Dist(Position, Oreille) / 100.0);
		const bool bAuSol = M->IsMovingOnGround();
		const FVector Vitesse = Perso->GetVelocity();
		if (!S.bConnu)
		{
			S.bConnu = true;
			S.Precedente = Position;
			S.bEnLAir = !bAuSol;
			S.PlusBasseVitesseZ = 0.f;
			S.Cumul = 0.f;
			continue;
		}
		const float Parcouru = FMath::Min(static_cast<float>((Position - S.Precedente).Size2D()), 250.f);   // une téléportation ne fait pas cent pas
		S.Precedente = Position;
		const bool bEcoute = bSoi || DistanceM <= PorteeSuiviM;

		// ---- mode de déplacement (accroupi, rampe, escalade : HotPointMouvement, répliqué)
		bool bAccroupi = Perso->bIsCrouched;
		bool bRampe = false;
		uint8 Mode = 0;
		if (const AHotPointPersonnage* P = Cast<AHotPointPersonnage>(Perso))
		{
			const EHotPointModeDeplacement MD = P->GetModeDeplacement();
			Mode = static_cast<uint8>(MD);
			bAccroupi |= MD == EHotPointModeDeplacement::Accroupi;
			bRampe = MD == EHotPointModeDeplacement::Rampe;
			if (const UHotPointSante* Sante = P->GetComposantSante())
			{
				bRampe |= Sante->EstATerre();   // un blessé à terre rampe (S5) : ses « pas » sont ceux du ramper
			}
			if (MD == EHotPointModeDeplacement::Grimpe && S.DernierMode != Mode && bEcoute)
			{
				Jouer(S, EHotPointAllurePas::Mains, bSoi, DistanceM);
			}
		}
		S.DernierMode = Mode;

		// ---- en l'air : saut au départ, atterrissage à l'arrivée (la plus forte vitesse de descente fait le volume)
		if (!bAuSol)
		{
			if (!S.bEnLAir && Vitesse.Z > 150.f && bEcoute)
			{
				Jouer(S, EHotPointAllurePas::Saut, bSoi, DistanceM);
			}
			S.bEnLAir = true;
			S.PlusBasseVitesseZ = FMath::Min(S.PlusBasseVitesseZ, static_cast<float>(Vitesse.Z));
			continue;
		}
		if (S.bEnLAir)
		{
			S.bEnLAir = false;
			const float Impact = -S.PlusBasseVitesseZ;
			S.PlusBasseVitesseZ = 0.f;
			if (Impact >= Chute.atterrissage_sonore_cm_s && bEcoute)
			{
				// force 0,5 au seuil, 1 à la hauteur « à terre » de Chute.csv
				const float VitesseATerre = FMath::Sqrt(2.f * FMath::Abs(M->GetGravityZ()) * Chute.hauteur_a_terre_m * 100.f);
				const float Force = FMath::GetMappedRangeValueClamped(FVector2f(Chute.atterrissage_sonore_cm_s, FMath::Max(VitesseATerre, Chute.atterrissage_sonore_cm_s + 1.f)),
					FVector2f(0.5f, 1.f), Impact);
				Jouer(S, EHotPointAllurePas::Atterrissage, bSoi, DistanceM, Force);
				if (bSoi && !Perso->IsA<AHotPointJoueurFPS>() && Chute.secousse_max > 0.f && Joueur->PlayerCameraManager)
				{
					Joueur->PlayerCameraManager->StartCameraShake(UHotPointAtterrissageSecousse::StaticClass(), Chute.secousse_max * Force);
				}
			}
			S.Cumul = 0.f;
			continue;
		}

		// ---- au sol : un pas à chaque foulée (vitesse / cadence de l'allure)
		const EHotPointAllurePas Allure = HotPointSystemes::AllureDepuis(static_cast<float>(Vitesse.Size2D()), bAccroupi, bRampe, VitesseMarcheMin, VitesseCourseMin);
		const FAllure* F = Allures.Find(Allure);
		const float Foulee = F ? HotPointSystemes::FouleeCm(F->Ligne, static_cast<float>(Vitesse.Size2D())) : 0.f;
		if (Foulee <= 0.f)
		{
			S.Cumul = 0.f;
			continue;
		}
		if (S.Cumul <= 0.f)
		{
			S.Cumul = Foulee * 0.6f;   // le premier pas part vite après le départ
		}
		S.Cumul += Parcouru;
		if (S.Cumul >= Foulee)
		{
			S.Cumul = FMath::Fmod(S.Cumul, Foulee) + KINDA_SMALL_NUMBER;
			if (bEcoute)
			{
				Jouer(S, Allure, bSoi, DistanceM);
			}
		}
	}
	CumulMs += (FPlatformTime::Seconds() - Debut) * 1000.0;
	++NombreMesures;
}

void UHotPointPas::Jouer(FSuivi& S, EHotPointAllurePas Allure, bool bSoi, float DistanceM, float Force)
{
	ACharacter* Perso = S.Perso.Get();
	const FAllure* F = Allures.Find(Allure);
	if (!Perso || !F)
	{
		return;
	}
	const float Portee = S.bPnj ? F->Ligne.portee_pnj_m : F->Ligne.portee_m;
	if (!bSoi && DistanceM > Portee)
	{
		return;   // trop loin pour être entendu : rien n'est joué
	}
	const float DemiHauteur = Perso->GetCapsuleComponent() ? Perso->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Pieds = Perso->GetActorLocation() - FVector(0.f, 0.f, DemiHauteur);
	bool bSurfaceParDefaut;
	S.DernierSol = LireSol(Pieds, Perso, bSurfaceParDefaut);
	const auto* FPS = Cast<AHotPointJoueurFPS>(Perso);
	// Les marqueurs AN_FootPlant du pack déclenchent déjà le son sur cette surface.
	// Conserver la détection et le relevé pour les règles et pour les autres sols.
	const bool bPasDuPack = FPS && ((bSurfaceParDefaut &&
		(Allure == EHotPointAllurePas::Marche || Allure == EHotPointAllurePas::Course)) ||
		(FPS->GlisseEnCoursFPS() && Allure == EHotPointAllurePas::Accroupi));

	// la ligne du sol donne son niveau ; sans sons à elle (bois), ce sont ceux du béton, un peu plus graves
	FBanque* B = Banques.Find(HotPointPasPrive::Cle(S.DernierSol, Allure));
	const float VolumeSolDb = B ? B->Ligne.volume_db : 0.f;
	bool bRepli = false;
	if (!B || B->Sons.Num() == 0)
	{
		B = Banques.Find(HotPointPasPrive::Cle(EHotPointSolPas::Beton, Allure));
		bRepli = true;
	}
	if (!B || B->Sons.Num() == 0)
	{
		return;
	}
	int32 Index = FMath::RandRange(0, B->Sons.Num() - 1);
	if (B->Sons.Num() > 1 && Index == B->Dernier)
	{
		Index = (Index + 1) % B->Sons.Num();   // jamais deux fois de suite le même
	}
	B->Dernier = Index;
	const float Db = VolumeSolDb + (bSoi ? F->Ligne.volume_soi_db : F->Ligne.volume_db) + FMath::FRandRange(-1.f, 1.f);
	const float Volume = HotPointPasPrive::Db(Db) * FMath::Clamp(Force, 0.f, 1.5f);
	float Hauteur = FMath::FRandRange(B->Ligne.hauteur_min, B->Ligne.hauteur_max);
	if (bRepli && S.DernierSol == EHotPointSolPas::Bois)
	{
		Hauteur *= 0.88f;
	}
	USoundBase* Son = B->Sons[Index];
	if (FPS && (Allure == EHotPointAllurePas::Saut || Allure == EHotPointAllurePas::Atterrissage))
	{
		if (USoundBase* SonFPS = FPS->SonSautFPS(Allure == EHotPointAllurePas::Atterrissage))
		{
			Son = SonFPS;
			Hauteur = 1.f;
		}
	}
	if (!bPasDuPack && bSoi)
	{
		UGameplayStatics::PlaySound2D(this, Son, Volume, Hauteur, 0.f, F->Concurrence, Perso, false);
	}
	else if (!bPasDuPack)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Son, Pieds, Volume, Hauteur, 0.f,
			S.bPnj ? F->AttenuationPnj : F->Attenuation, F->Concurrence);
	}
	FHotPointPasJoue J;
	J.Qui = Perso;
	J.Sol = S.DernierSol;
	J.Allure = Allure;
	J.bSoi = bSoi;
	J.VolumeLineaire = Volume;
	J.TempsS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Joues.Num() >= 4096)
	{
		Joues.RemoveAt(0, 1024);
	}
	Joues.Add(J);
}

int32 UHotPointPas::NombreJoues(const ACharacter* Qui, EHotPointAllurePas Allure) const
{
	int32 N = 0;
	for (const FHotPointPasJoue& J : Joues)
	{
		if ((!Qui || J.Qui.Get() == Qui) && (Allure == EHotPointAllurePas::Aucune || J.Allure == Allure))
		{
			++N;
		}
	}
	return N;
}

EHotPointSolPas UHotPointPas::DernierSol(const ACharacter* Qui) const
{
	for (const FSuivi& S : Suivis)
	{
		if (S.Perso.Get() == Qui)
		{
			return S.DernierSol;
		}
	}
	return EHotPointSolPas::Beton;
}

int32 UHotPointPas::NombreVariantes(const FString& Cle) const
{
	const FBanque* B = Banques.Find(Cle);
	return B ? B->Sons.Num() : 0;
}

// ---------------------------------------------------------------------------------------------------------------- la vue qui plonge

UHotPointAtterrissageMotif::UHotPointAtterrissageMotif(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UHotPointAtterrissageMotif::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(0.25f);
	OutInfo.BlendIn = 0.f;
	OutInfo.BlendOut = 0.f;
}

void UHotPointAtterrissageMotif::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	Temps = 0.0;
	bEnCours = true;
}

void UHotPointAtterrissageMotif::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult)
{
	if (!bEnCours)
	{
		return;
	}
	Temps += FMath::Max(Params.DeltaTime, 0.f);
	constexpr double DureeS = 0.25;
	if (Temps >= DureeS)
	{
		bEnCours = false;
		return;
	}
	// une demi-onde : la vue descend de 5 cm et pique de 1,5° à pleine force, puis revient (l'échelle de la secousse règle la force)
	const double Onde = FMath::Sin(PI * Temps / DureeS) * (1.0 - 0.35 * Temps / DureeS);
	OutResult.Location = FVector(0.0, 0.0, -5.0 * Onde);
	OutResult.Rotation = FRotator(-1.5 * Onde, 0.0, 0.0);
}

bool UHotPointAtterrissageMotif::IsFinishedImpl() const
{
	return !bEnCours;
}

void UHotPointAtterrissageMotif::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	bEnCours = false;
}

UHotPointAtterrissageSecousse::UHotPointAtterrissageSecousse(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UHotPointAtterrissageMotif>(TEXT("RootShakePattern")))
{
	bSingleInstance = true;
}

// ---------------------------------------------------------------------------------------------------------------- commandes

static FAutoConsoleCommandWithWorld GHotPointPasRelire(
	TEXT("HotPoint.Pas.Relire"),
	TEXT("Relit Data/Pas.csv, Data/Pas_Allures.csv et Data/Chute.csv et recharge les sons de pas (cette machine)"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		if (UHotPointPas* Pas = Monde ? Monde->GetSubsystem<UHotPointPas>() : nullptr)
		{
			Pas->Relire();
		}
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			if (UHotPointChute* Chute = UHotPointChuteMonde::De(*It))
			{
				Chute->Relire();   // serveur : la nouvelle ligne de Chute.csv
			}
		}
	}));
