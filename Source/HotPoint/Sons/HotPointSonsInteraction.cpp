// La bibliothèque commune des sons d'interaction : voir HotPointSonsInteraction.h

#include "Sons/HotPointSonsInteraction.h"
#include "Sons/HotPointEcouteurSons.h"
#include "Sons/HotPointLignesSons.h"
#include "Sons/HotPointSonsBranchements.h"
#include "Sons/HotPointTablesSons.h"
#include "Data/HotPointTableCsv.h"

#include "AudioDevice.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/AssetManager.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "TimerManager.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY(LogHotPointSons);

namespace HotPointSonsInterne {}
// noms tous préfixés « Sons » : la directive ne gêne pas les autres fichiers regroupés à la compilation
using namespace HotPointSonsInterne;

namespace HotPointSonsInterne
{
	/** Bornes du gain d'égalisation [dB] : le moteur plafonne le volume à 4, soit +12 dB (AudioMixerCore/Public/AudioDefines.h l.28) */
	constexpr float SonsGainMinDb = -24.f;
	constexpr float SonsGainMaxDb = 12.f;
	/** Variation du volume à chaque tirage [dB] */
	constexpr float SonsVariationVolumeDb = 1.f;
	/** Variation de l'intervalle d'un son répété (±15 %) */
	constexpr float SonsVariationRepetition = 0.15f;
	/** Un état minuté quitté moins de ce temps avant sa fin est « fini » : chez l'invité, son horloge du serveur estimée (en retard
	 *  d'un aller simple, GameStateBase.cpp) et la lecture à 30 par seconde ; au serveur ou en solo, l'heure est exacte */
	constexpr double SonsToleranceFinInviteS = 0.15;
	constexpr double SonsToleranceFinServeurS = 0.02;
	/** Au plus un son d'entrée par cible toutes les 0,2 s */
	constexpr double SonsIntervalleMinS = 0.2;
	/** Chez un invité, un acteur posé dans la carte attend son premier état du serveur avant d'être lu (pas de son passé) */
	constexpr double SonsAttenteCarteS = 2.0;
	/** Longueur maximale d'un enchaînement de `puis` */
	constexpr int32 SonsRangMax = 8;
	/** Lecture des états 30 fois par seconde : un changement est entendu au plus 33 ms après son arrivée */
	constexpr float SonsPasObservationS = 1.f / 30.f;
	/** Marge du serveur sur la portée (le joueur bouge pendant que le son voyage) */
	constexpr float SonsMargePorteeServeur = 1.1f;
	/** Au-delà de la plus grande portée de la table plus cette marge, une cible n'est relue que deux fois par seconde [cm] */
	constexpr float SonsMargeLointaineCm = 3000.f;
	/** Taille du journal des sons joués */
	constexpr int32 SonsTailleJournal = 1024;
	/** Sonie d'un son hors du pack (aucune mesure : pas d'égalisation) */
	constexpr float SonsSansMesure = -1000.f;
	/** Préfixe des Sound Cue du pack */
	const TCHAR* const SonsRacinePack = TEXT("/Game/Interact_Sound_Effects");

	float SonsDbVersLineaire(float Db)
	{
		return FMath::Pow(10.f, Db / 20.f);
	}

	/** « Nom_* » : Nom_<nombre> seulement (Door_1_Close_* ne prend pas Door_10_Close_3) */
	bool SonsCorrespondMotif(const FString& Nom, const FString& Prefixe)
	{
		if (!Nom.StartsWith(Prefixe, ESearchCase::CaseSensitive) || Nom.Len() == Prefixe.Len())
		{
			return false;
		}
		for (int32 I = Prefixe.Len(); I < Nom.Len(); ++I)
		{
			if (!FChar::IsDigit(Nom[I]))
			{
				return false;
			}
		}
		return true;
	}

	float SonsMediane(TArray<float> Valeurs)
	{
		if (Valeurs.IsEmpty())
		{
			return 0.f;
		}
		Valeurs.Sort();
		const int32 N = Valeurs.Num();
		return (N % 2) ? Valeurs[N / 2] : 0.5f * (Valeurs[N / 2 - 1] + Valeurs[N / 2]);
	}
}

// ============================================================================================================
// Accès, création
// ============================================================================================================

UHotPointSonsInteraction* UHotPointSonsInteraction::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointSonsInteraction>() : nullptr;
}

FName UHotPointSonsInteraction::Cle(FName Objet, FName Action)
{
	return FName(*FString::Printf(TEXT("%s.%s"), *Objet.ToString(), *Action.ToString()));
}

bool UHotPointSonsInteraction::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointSonsInteraction::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	HArrivee = FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &UHotPointSonsInteraction::SurArrivee);
	HDepart = FGameModeEvents::OnGameModeLogoutEvent().AddUObject(this, &UHotPointSonsInteraction::SurDepart);
}

void UHotPointSonsInteraction::Deinitialize()
{
	FGameModeEvents::OnGameModePostLoginEvent().Remove(HArrivee);
	FGameModeEvents::OnGameModeLogoutEvent().Remove(HDepart);
	FWorldDelegates::LevelAddedToWorld.RemoveAll(this);
	if (UWorld* Monde = GetWorld())
	{
		Monde->RemoveOnActorSpawnedHandler(HApparition);
	}
	if (Prechargement.IsValid())
	{
		Prechargement->CancelHandle();
		Prechargement.Reset();
	}
	Super::Deinitialize();
}

void UHotPointSonsInteraction::OnWorldBeginPlay(UWorld& Monde)
{
	Super::OnWorldBeginPlay(Monde);
	Preparer();

	// les cibles déjà là, celles qui apparaissent (posées par la partie, ou envoyées par le serveur) et celles des niveaux chargés
	for (TActorIterator<AActor> It(&Monde); It; ++It)
	{
		Decouvrir(*It);
	}
	HApparition = Monde.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UHotPointSonsInteraction::Decouvrir));
	FWorldDelegates::LevelAddedToWorld.AddWeakLambda(this, [this](ULevel* Niveau, UWorld* MondeNiveau)
	{
		if (Niveau && MondeNiveau == GetWorld())
		{
			for (AActor* Acteur : Niveau->Actors)
			{
				Decouvrir(Acteur);
			}
		}
	});

	// serveur : un écouteur pour chaque joueur déjà là (les suivants : SurArrivee)
	if (Monde.GetNetMode() != NM_Client)
	{
		for (FConstPlayerControllerIterator It = Monde.GetPlayerControllerIterator(); It; ++It)
		{
			EcouteurPour(It->Get());
		}
	}

	// jeu livré : préchargement en arrière-plan de toutes les variantes (aucune attente au premier son) ; dans l'éditeur, chaque
	// ligne se charge à sa première demande (le préchargement y préparerait les 700 sons à chaque partie d'essai)
	if (EntendIci() && FPlatformProperties::RequiresCookedData())
	{
		TArray<FSoftObjectPath> Tous;
		for (const TPair<FName, FHotPointSonPrepare>& Paire : Lignes)
		{
			for (const FSoftObjectPath& Chemin : Paire.Value.Chemins)
			{
				Tous.AddUnique(Chemin);
			}
		}
		if (!Tous.IsEmpty())
		{
			Prechargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(Tous, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority);
		}
	}
}

TStatId UHotPointSonsInteraction::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointSonsInteraction, STATGROUP_Tickables);
}

bool UHotPointSonsInteraction::EntendIci() const
{
	const UWorld* Monde = GetWorld();
	return Monde && Monde->GetNetMode() != NM_DedicatedServer;
}

// ============================================================================================================
// Les tables
// ============================================================================================================

void UHotPointSonsInteraction::Recharger()
{
	bPrepare = false;
	Preparer();
}

const TMap<FName, FHotPointSonPrepare>& UHotPointSonsInteraction::GetLignes()
{
	Preparer();
	return Lignes;
}

void UHotPointSonsInteraction::Preparer()
{
	if (bPrepare)
	{
		return;
	}
	bPrepare = true;
	Lignes.Reset();
	Pack.Reset();
	PorteeMaxCm = 0.f;

	// le pack : nom → chemin du Sound Cue et sonie mesurée
	if (const UDataTable* Mesures = HotPointTablesSons::Mesures().Charger())
	{
		for (const TPair<FName, uint8*>& Paire : Mesures->GetRowMap())
		{
			const FHotPointLigneMesureSon* Mesure = reinterpret_cast<const FHotPointLigneMesureSon*>(Paire.Value);
			const FString NomCue = Paire.Key.ToString();
			FString Nom = NomCue;
			Nom.RemoveFromEnd(TEXT("_Cue"), ESearchCase::CaseSensitive);
			const FString Chemin = FString::Printf(TEXT("%s/%s/CUE/%s.%s"), SonsRacinePack, *Mesure->famille, *NomCue, *NomCue);
			Pack.Add(Nom, TPair<FSoftObjectPath, float>(FSoftObjectPath(Chemin), Mesure->lufs_m_max));
		}
	}
	else
	{
		UE_LOG(LogHotPointSons, Error, TEXT("Mesures du pack introuvables (Data/SonsInteraction_Mesures.csv) : aucune égalisation"));
	}

	const UDataTable* Table = HotPointTablesSons::Interaction().Charger();
	if (!Table)
	{
		UE_LOG(LogHotPointSons, Error, TEXT("Table des sons introuvable (Data/SonsInteraction.csv)"));
		return;
	}

	TArray<FString> NomsPack;
	Pack.GetKeys(NomsPack);
	NomsPack.Sort();

	for (const TPair<FName, uint8*>& Paire : Table->GetRowMap())
	{
		const FHotPointLigneSonInteraction& Source = *reinterpret_cast<const FHotPointLigneSonInteraction*>(Paire.Value);
		FHotPointSonPrepare Ligne;
		Ligne.Cle = Paire.Key;

		// les variantes
		TArray<float> Sonies;      // SonsSansMesure : son hors du pack, pas de mesure
		TArray<FString> Entrees;
		Source.cues.ParseIntoArray(Entrees, TEXT("|"), true);
		for (FString Entree : Entrees)
		{
			Entree.TrimStartAndEndInline();
			if (Entree.StartsWith(TEXT("/")))
			{
				FString Chemin = Entree;
				if (!Chemin.Contains(TEXT(".")))
				{
					Chemin += TEXT(".") + FPackageName::GetShortName(Chemin);
				}
				Ligne.Chemins.Add(FSoftObjectPath(Chemin));
				Sonies.Add(SonsSansMesure);
				continue;
			}
			int32 Trouves = 0;
			if (Entree.EndsWith(TEXT("_*")))
			{
				const FString Prefixe = Entree.LeftChop(1);
				for (const FString& Nom : NomsPack)
				{
					if (SonsCorrespondMotif(Nom, Prefixe))
					{
						const TPair<FSoftObjectPath, float>& Element = Pack[Nom];
						Ligne.Chemins.Add(Element.Key);
						Sonies.Add(Element.Value);
						++Trouves;
					}
				}
			}
			else if (const TPair<FSoftObjectPath, float>* Element = Pack.Find(Entree))
			{
				Ligne.Chemins.Add(Element->Key);
				Sonies.Add(Element->Value);
				++Trouves;
			}
			if (Trouves == 0)
			{
				UE_LOG(LogHotPointSons, Error, TEXT("Data/SonsInteraction.csv, %s : « %s » ne correspond à aucun son du pack"), *Ligne.Cle.ToString(), *Entree);
			}
		}

		// égalisation sur la sonie médiane de la ligne, puis le volume voulu
		TArray<float> Mesurees;
		for (const float S : Sonies)
		{
			if (S > SonsSansMesure)
			{
				Mesurees.Add(S);
			}
		}
		const float Milieu = SonsMediane(Mesurees);
		for (const float S : Sonies)
		{
			const float GainDb = Source.volume_db + (S > SonsSansMesure ? Milieu - S : 0.f);
			Ligne.Volumes.Add(SonsDbVersLineaire(FMath::Clamp(GainDb, SonsGainMinDb, SonsGainMaxDb)));
		}

		const float PleineCm = FMath::Max(10.f, Source.portee_pleine_m * 100.f);
		Ligne.PorteeCm = FMath::Max(PleineCm + 10.f, Source.portee_m * 100.f);
		Ligne.HauteurMin = FMath::Clamp(Source.hauteur_min, 0.5f, 2.f);
		Ligne.HauteurMax = FMath::Clamp(FMath::Max(Source.hauteur_min, Source.hauteur_max), 0.5f, 2.f);
		Ligne.RepeterS = FMath::Max(0.f, Source.repeter_s);
		Ligne.RetardS = FMath::Max(0.f, Source.retard_s);
		Ligne.Puis = Source.puis.TrimStartAndEnd();
		Ligne.bActeurSeul = Source.ecoute.TrimStartAndEnd().Equals(TEXT("ACTEUR"), ESearchCase::IgnoreCase);

		// l'espace : son naturel jusqu'à la portée, aigus filtrés avec la distance, étouffé derrière un mur
		USoundAttenuation* Attenuation = NewObject<USoundAttenuation>(this);
		FSoundAttenuationSettings& A = Attenuation->Attenuation;
		A.bAttenuate = true;
		A.bSpatialize = true;
		A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		A.AttenuationShape = EAttenuationShape::Sphere;
		A.AttenuationShapeExtents = FVector(PleineCm, 0.f, 0.f);
		A.FalloffDistance = Ligne.PorteeCm - PleineCm;
		A.dBAttenuationAtMax = -60.f;
		A.bAttenuateWithLPF = true;
		A.LPFRadiusMin = PleineCm;
		A.LPFRadiusMax = Ligne.PorteeCm;
		A.LPFFrequencyAtMin = 20000.f;
		A.LPFFrequencyAtMax = 5000.f;
		A.bEnableOcclusion = Source.occlusion != 0;
		A.OcclusionTraceChannel = ECC_Visibility;
		A.OcclusionLowPassFilterFrequency = 1200.f;
		A.OcclusionVolumeAttenuation = 0.35f;
		A.OcclusionInterpolationTime = 0.1f;
		Ligne.Attenuation = Attenuation;

		USoundConcurrency* Concurrence = NewObject<USoundConcurrency>(this);
		Concurrence->Concurrency.MaxCount = FMath::Clamp(Source.max_simultanes, 1, 16);
		Concurrence->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
		Concurrence->Concurrency.bLimitToOwner = false;
		Ligne.Concurrence = Concurrence;

		PorteeMaxCm = FMath::Max(PorteeMaxCm, Ligne.PorteeCm);
		Lignes.Add(Ligne.Cle, MoveTemp(Ligne));
	}
	UE_LOG(LogHotPointSons, Log, TEXT("Sons d'interaction : %d lignes, %d sons du pack"), Lignes.Num(), Pack.Num());
}

void UHotPointSonsInteraction::ChargerSons(FHotPointSonPrepare& Ligne)
{
	if (Ligne.bCharge)
	{
		return;
	}
	Ligne.bCharge = true;
	Ligne.Sons.Reset();
	const double Debut = FPlatformTime::Seconds();
	ON_SCOPE_EXIT
	{
		ChargementS += FPlatformTime::Seconds() - Debut;
	};
	for (const FSoftObjectPath& Chemin : Ligne.Chemins)
	{
		USoundBase* Son = Cast<USoundBase>(Chemin.ResolveObject());
		if (!Son)
		{
			Son = LoadObject<USoundBase>(nullptr, *Chemin.ToString(), nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		if (!Son)
		{
			UE_LOG(LogHotPointSons, Error, TEXT("%s : son introuvable %s"), *Ligne.Cle.ToString(), *Chemin.ToString());
		}
		Ligne.Sons.Add(Son);
	}
}

const FHotPointSonPrepare* UHotPointSonsInteraction::Trouver(FName Objet, FName Action)
{
	Preparer();
	if (const FHotPointSonPrepare* Ligne = Lignes.Find(Cle(Objet, Action)))
	{
		return Ligne;
	}
	const FString TexteObjet = Objet.ToString();
	int32 Souligne = INDEX_NONE;
	if (TexteObjet.FindChar(TEXT('_'), Souligne) && Souligne > 0)
	{
		if (const FHotPointSonPrepare* Ligne = Lignes.Find(Cle(FName(*TexteObjet.Left(Souligne)), Action)))
		{
			return Ligne;
		}
	}
	return Lignes.Find(Cle(TEXT("DEFAUT"), Action));
}

// ============================================================================================================
// Jouer
// ============================================================================================================

bool UHotPointSonsInteraction::PointEcoute(FVector& Sortie) const
{
	UWorld* Monde = GetWorld();
	APlayerController* Controleur = (GEngine && Monde) ? GEngine->GetFirstLocalPlayerController(Monde) : nullptr;
	if (!Controleur)
	{
		return false;
	}
	if (Controleur->PlayerCameraManager)
	{
		Sortie = Controleur->PlayerCameraManager->GetCameraLocation();
		return true;
	}
	if (const APawn* Pion = Controleur->GetPawn())
	{
		Sortie = Pion->GetActorLocation();
		return true;
	}
	return false;
}

const AActor* UHotPointSonsInteraction::PionLocal() const
{
	UWorld* Monde = GetWorld();
	const APlayerController* Controleur = (GEngine && Monde) ? GEngine->GetFirstLocalPlayerController(Monde) : nullptr;
	return Controleur ? Controleur->GetPawn() : nullptr;
}

double UHotPointSonsInteraction::TempsServeur() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	return Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

bool UHotPointSonsInteraction::JouerIci(FName Objet, FName Action, const FVector& Lieu, bool bActeurLocal)
{
	if (!EntendIci())
	{
		return false;
	}
	const FHotPointSonPrepare* Trouvee = Trouver(Objet, Action);
	if (!Trouvee || Trouvee->EstMuet() || (Trouvee->bActeurSeul && !bActeurLocal))
	{
		return false;
	}
	// portée : depuis la caméra (l'oreille du moteur) ou le personnage, le plus proche des deux (caméra à ~4 m derrière lui) ;
	// le joueur qui agit entend toujours son propre geste
	FVector Oreille;
	if (!PointEcoute(Oreille))
	{
		return false;
	}
	if (!bActeurLocal)
	{
		float DistanceCarre = FVector::DistSquared(Oreille, Lieu);
		if (const AActor* Pion = PionLocal())
		{
			DistanceCarre = FMath::Min(DistanceCarre, FVector::DistSquared(Pion->GetActorLocation(), Lieu));
		}
		if (DistanceCarre > FMath::Square(Trouvee->PorteeCm))
		{
			return false;
		}
	}
	FHotPointSonPrepare& Ligne = Lignes.FindChecked(Trouvee->Cle);
	if (Ligne.RetardS > 0.f)
	{
		Attentes.Add({Ligne.Cle, Cle(Objet, Action), Objet, Lieu, bActeurLocal, GetWorld()->GetTimeSeconds() + Ligne.RetardS, 0});
		return true;
	}
	JouerLigne(Ligne, Cle(Objet, Action), Objet, Lieu, bActeurLocal);
	return true;
}

void UHotPointSonsInteraction::JouerLigne(FHotPointSonPrepare& Ligne, FName Demande, FName Objet, const FVector& Lieu, bool bActeurLocal, int32 Rang)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	ChargerSons(Ligne);

	// une variante chargée, jamais la même que la fois d'avant (s'il y en a plusieurs)
	TArray<int32> Possibles;
	for (int32 I = 0; I < Ligne.Sons.Num(); ++I)
	{
		if (Ligne.Sons[I] && (I != Ligne.Derniere || Ligne.Sons.Num() == 1))
		{
			Possibles.Add(I);
		}
	}
	if (Possibles.IsEmpty())
	{
		return;
	}
	const int32 Index = Possibles[FMath::RandRange(0, Possibles.Num() - 1)];
	Ligne.Derniere = Index;
	USoundBase* Son = Ligne.Sons[Index];
	const float Volume = FMath::Clamp(Ligne.Volumes[Index] * SonsDbVersLineaire(FMath::FRandRange(-SonsVariationVolumeDb, SonsVariationVolumeDb)), 0.f, 4.f);
	const float Hauteur = FMath::FRandRange(Ligne.HauteurMin, Ligne.HauteurMax);

	const bool bMoteur = Monde->GetAudioDevice().IsValid();
	if (bMoteur)
	{
		UGameplayStatics::PlaySoundAtLocation(Monde, Son, Lieu, FRotator::ZeroRotator, Volume, Hauteur, 0.f, Ligne.Attenuation, Ligne.Concurrence);
	}

	if (Journal.Num() >= SonsTailleJournal)
	{
		Journal.RemoveAt(0, SonsTailleJournal / 4);
	}
	FHotPointSonJoue Entree;
	Entree.Cle = Ligne.Cle;
	Entree.Demande = Demande;
	Entree.Son = Son->GetFName();
	Entree.Lieu = Lieu;
	Entree.TempsS = Monde->GetTimeSeconds();
	Entree.Volume = Volume;
	Entree.Hauteur = Hauteur;
	Entree.bMoteur = bMoteur;
	Journal.Add(Entree);
	++Comptes.FindOrAdd(Ligne.Cle);
	if (Demande != Ligne.Cle)
	{
		++Comptes.FindOrAdd(Demande);
	}

	if (!Ligne.Puis.IsEmpty() && Rang < SonsRangMax)
	{
		// « .ACTION » : même objet ; « OBJET.ACTION » : une autre ligne
		FString ObjetSuite;
		FString ActionSuite;
		if (Ligne.Puis.StartsWith(TEXT(".")))
		{
			ObjetSuite = Objet.ToString();
			ActionSuite = Ligne.Puis.Mid(1);
		}
		else if (!Ligne.Puis.Split(TEXT("."), &ObjetSuite, &ActionSuite))
		{
			UE_LOG(LogHotPointSons, Warning, TEXT("%s : suite « %s » illisible"), *Ligne.Cle.ToString(), *Ligne.Puis);
			return;
		}
		Programmer(FName(*ObjetSuite), FName(*ActionSuite), Lieu, bActeurLocal, Rang + 1);
	}
}

void UHotPointSonsInteraction::Programmer(FName Objet, FName Action, const FVector& Lieu, bool bActeurLocal, int32 Rang)
{
	const FHotPointSonPrepare* Suite = Trouver(Objet, Action);
	if (!Suite || Suite->EstMuet() || (Suite->bActeurSeul && !bActeurLocal))
	{
		return;
	}
	Attentes.Add({Suite->Cle, Cle(Objet, Action), Objet, Lieu, bActeurLocal, GetWorld()->GetTimeSeconds() + Suite->RetardS, Rang});
}

int32 UHotPointSonsInteraction::CompterJoues(FName CleLigne) const
{
	const int32* N = Comptes.Find(CleLigne);
	return N ? *N : 0;
}

// ============================================================================================================
// Le serveur : sons d'événement, écouteurs
// ============================================================================================================

int32 UHotPointSonsInteraction::JouerPourTous(const AActor* Source, FName Objet, FName Action, const AActor* Acteur, const FVector* Lieu)
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0;
	}
	if (Monde->GetNetMode() == NM_Client)
	{
		// le client ne fait que demander : il n'envoie aucun son aux autres (aucun appel vers le serveur n'existe)
		UE_LOG(LogHotPointSons, Warning, TEXT("Son %s.%s demandé par un client : refusé"), *Objet.ToString(), *Action.ToString());
		return 0;
	}
	const FHotPointSonPrepare* Ligne = Trouver(Objet, Action);
	if (!Ligne || Ligne->EstMuet())
	{
		return 0;
	}
	const FVector Ici = Lieu ? *Lieu : (Source ? Source->GetActorLocation() : FVector::ZeroVector);
	const float PorteeMax = Ligne->PorteeCm * SonsMargePorteeServeur;
	int32 N = 0;
	for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controleur = It->Get();
		if (!Controleur)
		{
			continue;
		}
		const APawn* Pion = Controleur->GetPawn();
		const bool bEstActeur = Acteur && (Pion == Acteur || Controleur == Acteur);
		if (Ligne->bActeurSeul && !bEstActeur)
		{
			continue;
		}
		// l'acteur entend toujours son propre geste ; les autres seulement à portée
		const AActor* Point = Pion ? static_cast<const AActor*>(Pion) : Controleur->GetViewTarget();
		if (!bEstActeur && (!Point || FVector::DistSquared(Point->GetActorLocation(), Ici) > FMath::Square(PorteeMax)))
		{
			continue;
		}
		if (Controleur->IsLocalController())
		{
			N += JouerIci(Objet, Action, Ici, bEstActeur) ? 1 : 0;
		}
		else if (AHotPointEcouteurSons* Ecouteur = EcouteurPour(Controleur))
		{
			Ecouteur->ClientJouer(Objet, Action, FVector_NetQuantize(Ici), bEstActeur);
			++N;
		}
	}
	Envois += N;
	return N;
}

AHotPointEcouteurSons* UHotPointSonsInteraction::EcouteurPour(APlayerController* Controleur)
{
	UWorld* Monde = GetWorld();
	if (!Controleur || !Monde || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	if (const TObjectPtr<AHotPointEcouteurSons>* Existant = Ecouteurs.Find(Controleur))
	{
		if (IsValid(*Existant))
		{
			return *Existant;
		}
	}
	// un joueur sur cette machine n'a pas besoin d'écouteur (le son est joué ici)
	if (Controleur->IsLocalController())
	{
		return nullptr;
	}
	FActorSpawnParameters Parametres;
	Parametres.Owner = Controleur;
	Parametres.ObjectFlags |= RF_Transient;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointEcouteurSons* Nouveau = Monde->SpawnActor<AHotPointEcouteurSons>(AHotPointEcouteurSons::StaticClass(), FTransform::Identity, Parametres);
	Ecouteurs.Add(Controleur, Nouveau);
	return Nouveau;
}

AHotPointEcouteurSons* UHotPointSonsInteraction::GetEcouteur(const APlayerController* Controleur) const
{
	for (const TPair<TObjectPtr<APlayerController>, TObjectPtr<AHotPointEcouteurSons>>& Paire : Ecouteurs)
	{
		if (Paire.Key == Controleur)
		{
			return Paire.Value;
		}
	}
	return nullptr;
}

void UHotPointSonsInteraction::SurArrivee(AGameModeBase* Mode, APlayerController* Nouveau)
{
	if (Mode && Mode->GetWorld() == GetWorld())
	{
		EcouteurPour(Nouveau);
	}
}

void UHotPointSonsInteraction::SurDepart(AGameModeBase* Mode, AController* Parti)
{
	if (!Mode || Mode->GetWorld() != GetWorld())
	{
		return;
	}
	APlayerController* Controleur = Cast<APlayerController>(Parti);
	TObjectPtr<AHotPointEcouteurSons> Ecouteur;
	if (Controleur && Ecouteurs.RemoveAndCopyValue(Controleur, Ecouteur) && IsValid(Ecouteur))
	{
		Ecouteur->Destroy();
	}
}

// ============================================================================================================
// L'observation des états (chaque machine qui a un joueur)
// ============================================================================================================

void UHotPointSonsInteraction::Suivre(AActor* Acteur)
{
	// un serveur dédié ne joue rien : il ne suit rien (sa liste ne serait jamais nettoyée)
	if (!Acteur || !EntendIci() || SuivisConnus.Contains(FObjectKey(Acteur)))
	{
		return;
	}
	SuivisConnus.Add(FObjectKey(Acteur));
	FSuivi Suivi;
	Suivi.Acteur = Acteur;
	Suivi.DecouvertS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Suivis.Add(Suivi);
}

void UHotPointSonsInteraction::Decouvrir(AActor* Acteur)
{
	if (HotPointSonsBranchements::ASuivre(Acteur))
	{
		Suivre(Acteur);
	}
}

void UHotPointSonsInteraction::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetWorld() || !EntendIci())
	{
		return;
	}
	const double Debut = FPlatformTime::Seconds();
	ChargementS = 0.0;
	AvancerAttentes();
	CumulObservationS += DeltaTime;
	if (CumulObservationS >= SonsPasObservationS)
	{
		CumulObservationS = FMath::Fmod(CumulObservationS, SonsPasObservationS);
		Observer();
	}
	// le coût de chaque image, sans le premier chargement d'une ligne (dans l'éditeur seulement : le jeu livré précharge tout)
	PireCoutMs = FMath::Max(PireCoutMs, (FPlatformTime::Seconds() - Debut - ChargementS) * 1000.0);
}

void UHotPointSonsInteraction::Observer()
{
	UWorld* Monde = GetWorld();
	const bool bInvite = Monde->GetNetMode() == NM_Client;
	if (bInvite && !Monde->GetGameState())
	{
		// l'heure du serveur n'est pas encore connue : les fins d'états minutés seraient fausses
		return;
	}
	const double MaintenantS = Monde->GetTimeSeconds();
	const double ServeurS = TempsServeur();
	const double ToleranceFinS = bInvite ? SonsToleranceFinInviteS : SonsToleranceFinServeurS;
	const AActor* Local = PionLocal();
	FVector Oreille = FVector::ZeroVector;
	const bool bOreille = PointEcoute(Oreille);
	++CompteObservations;

	for (int32 I = Suivis.Num() - 1; I >= 0; --I)
	{
		AActor* Acteur = Suivis[I].Acteur.Get();
		if (!Acteur)
		{
			// l'acteur a disparu (détruit, ou hors de portée réseau chez un invité) : on l'oublie
			Suivis.RemoveAtSwap(I);
			continue;
		}
		// plus loin que toute portée de la table (+30 m), une lecture sur 15 suffit (2 par seconde) : l'hôte d'une partie voit toute
		// la ville ; un changement lointain met l'état à jour sans son (hors de portée)
		if (bOreille && Suivis[I].bVu && FVector::DistSquared(Oreille, Acteur->GetActorLocation()) > FMath::Square(PorteeMaxCm + SonsMargeLointaineCm)
			&& ((I + CompteObservations) % 15) != 0)
		{
			continue;
		}
		FSuivi& Suivi = Suivis[I];
		// chez un invité, un acteur posé dans la carte arrive dans l'état de la carte, puis reçoit l'état du serveur un peu plus tard :
		// sa première lecture attend, sinon une porte ouverte depuis longtemps « s'ouvrirait » à l'arrivée du joueur
		if (!Suivi.bVu && bInvite && Acteur->IsNetStartupActor() && MaintenantS - Suivi.DecouvertS < SonsAttenteCarteS)
		{
			continue;
		}
		const FHotPointEtatSonore Etat = HotPointSonsBranchements::EtatDe(Acteur);
		if (!Suivi.bVu)
		{
			// première lecture (début de partie, cible arrivée par le réseau) : pas de son d'entrée, mais un état minuté en cours
			// s'entend pour le temps qui reste
			Suivi.bVu = true;
			Suivi.Etat = Etat;
			if (!Etat.EstMuet() && Etat.FinS > ServeurS)
			{
				DemarrerRepetition(Acteur, Etat, Etat.Acteur && Etat.Acteur == Local, MaintenantS + (Etat.FinS - ServeurS));
			}
			continue;
		}
		if (Etat == Suivi.Etat && FMath::Abs(Etat.FinS - Suivi.Etat.FinS) < 0.05)
		{
			continue;
		}

		const FHotPointEtatSonore Avant = Suivi.Etat;
		Suivi.Etat = Etat;
		ArreterRepetition(Acteur);
		const FVector Lieu = Acteur->GetActorLocation();

		// un état minuté arrivé à son terme : « Objet.<Etat>_FINI »
		if (!Avant.EstMuet() && Avant.FinS > 0.0 && ServeurS >= Avant.FinS - ToleranceFinS)
		{
			JouerIci(Avant.Objet, FName(*(Avant.Etat.ToString() + TEXT("_FINI"))), Lieu, Avant.Acteur && Avant.Acteur == Local);
		}
		// l'entrée dans le nouvel état (au plus une toutes les 0,2 s par cible), et sa répétition tant qu'il dure
		if (!Etat.EstMuet())
		{
			const bool bActeurLocal = Etat.Acteur && Etat.Acteur == Local;
			if (Suivi.DernierSonS < 0.0 || MaintenantS - Suivi.DernierSonS >= SonsIntervalleMinS)
			{
				Suivi.DernierSonS = MaintenantS;
				JouerIci(Etat.Objet, Etat.Etat, Lieu, bActeurLocal);
			}
			const double FinLocale = Etat.FinS > 0.0 ? MaintenantS + (Etat.FinS - ServeurS) : 0.0;
			const FHotPointSonPrepare* Ligne = Trouver(Etat.Objet, Etat.Etat);
			if (Ligne && Ligne->RepeterS > 0.f && (FinLocale == 0.0 || FinLocale > MaintenantS))
			{
				FRepetition Repetition;
				Repetition.Source = Acteur;
				Repetition.Objet = Etat.Objet;
				Repetition.Action = Etat.Etat;
				Repetition.bActeurLocal = bActeurLocal;
				Repetition.ProchainS = MaintenantS + Ligne->RepeterS * FMath::FRandRange(1.f - SonsVariationRepetition, 1.f + SonsVariationRepetition);
				Repetition.FinS = FinLocale;
				Repetitions.Add(Repetition);
			}
		}
	}

	// les clés des acteurs oubliés
	if (SuivisConnus.Num() > Suivis.Num())
	{
		SuivisConnus.Reset();
		for (const FSuivi& Suivi : Suivis)
		{
			if (AActor* Acteur = Suivi.Acteur.Get())
			{
				SuivisConnus.Add(FObjectKey(Acteur));
			}
		}
	}
}

void UHotPointSonsInteraction::DemarrerRepetition(AActor* Source, const FHotPointEtatSonore& Etat, bool bActeurLocal, double FinLocaleS)
{
	const FHotPointSonPrepare* Ligne = Trouver(Etat.Objet, Etat.Etat);
	if (!Ligne || Ligne->RepeterS <= 0.f)
	{
		return;
	}
	FRepetition Repetition;
	Repetition.Source = Source;
	Repetition.Objet = Etat.Objet;
	Repetition.Action = Etat.Etat;
	Repetition.bActeurLocal = bActeurLocal;
	Repetition.ProchainS = GetWorld()->GetTimeSeconds();
	Repetition.FinS = FinLocaleS;
	Repetitions.Add(Repetition);
}

void UHotPointSonsInteraction::ArreterRepetition(const AActor* Source)
{
	Repetitions.RemoveAll([Source](const FRepetition& R) { return R.Source.Get() == Source || !R.Source.IsValid(); });
}

void UHotPointSonsInteraction::AvancerAttentes()
{
	UWorld* Monde = GetWorld();
	const double MaintenantS = Monde->GetTimeSeconds();

	// les sons en attente de leur retard (les suites qu'ils ajoutent attendent l'image suivante)
	if (!Attentes.IsEmpty())
	{
		TArray<FEnAttente> Dus;
		for (int32 I = Attentes.Num() - 1; I >= 0; --I)
		{
			if (MaintenantS >= Attentes[I].QuandS)
			{
				Dus.Add(Attentes[I]);
				Attentes.RemoveAtSwap(I);
			}
		}
		Dus.Sort([](const FEnAttente& A, const FEnAttente& B) { return A.QuandS < B.QuandS; });
		for (const FEnAttente& Du : Dus)
		{
			if (FHotPointSonPrepare* Ligne = Lignes.Find(Du.Cle))
			{
				JouerLigne(*Ligne, Du.Demande, Du.Objet, Du.Lieu, Du.bActeurLocal, Du.Rang);
			}
		}
	}

	// les sons répétés tant qu'un état dure
	for (int32 I = Repetitions.Num() - 1; I >= 0; --I)
	{
		FRepetition& R = Repetitions[I];
		AActor* Source = R.Source.Get();
		if (!Source || (R.FinS > 0.0 && MaintenantS >= R.FinS))
		{
			Repetitions.RemoveAtSwap(I);
			continue;
		}
		if (MaintenantS < R.ProchainS)
		{
			continue;
		}
		const FHotPointSonPrepare* Ligne = Trouver(R.Objet, R.Action);
		if (!Ligne || Ligne->RepeterS <= 0.f)
		{
			Repetitions.RemoveAtSwap(I);
			continue;
		}
		R.ProchainS = MaintenantS + Ligne->RepeterS * FMath::FRandRange(1.f - SonsVariationRepetition, 1.f + SonsVariationRepetition);
		const FName Objet = R.Objet;
		const FName Action = R.Action;
		const bool bActeurLocal = R.bActeurLocal;
		JouerIci(Objet, Action, Source->GetActorLocation(), bActeurLocal);
	}
}

// ============================================================================================================
// L'appel commun (HotPointInteractif.h) et les commandes
// ============================================================================================================

void HotPointSons::JouerPourTous(const UObject* Source, FName Objet, FName Action, const AActor* Acteur, const FVector* Lieu)
{
	if (UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(Source))
	{
		Sons->JouerPourTous(Cast<AActor>(Source), Objet, Action, Acteur, Lieu);
	}
}

namespace HotPointSonsInterne
{
	/** Le lieu d'écoute d'essai : 3 m devant la caméra du joueur local */
	bool SonsLieuEssai(UWorld* Monde, FVector& Sortie)
	{
		APlayerController* Controleur = (GEngine && Monde) ? GEngine->GetFirstLocalPlayerController(Monde) : nullptr;
		if (!Controleur || !Controleur->PlayerCameraManager)
		{
			return false;
		}
		Sortie = Controleur->PlayerCameraManager->GetCameraLocation() + Controleur->PlayerCameraManager->GetCameraRotation().Vector() * 300.f;
		return true;
	}

	FAutoConsoleCommandWithWorldAndArgs SonsCommandeEssai(TEXT("HotPoint.Sons.Essai"),
		TEXT("Joue une ligne de Data/SonsInteraction.csv à 3 m devant la caméra, sur cette machine : HotPoint.Sons.Essai PORTE_BLINDEE.OUVERTE"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arguments, UWorld* Monde)
		{
			UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(Monde);
			FVector Lieu;
			FString Objet;
			FString Action;
			if (!Sons || Arguments.IsEmpty() || !Arguments[0].Split(TEXT("."), &Objet, &Action) || !SonsLieuEssai(Monde, Lieu))
			{
				UE_LOG(LogHotPointSons, Warning, TEXT("HotPoint.Sons.Essai OBJET.ACTION (en partie, avec un joueur)"));
				return;
			}
			const bool bJoue = Sons->JouerIci(FName(*Objet), FName(*Action), Lieu, true);
			UE_LOG(LogHotPointSons, Display, TEXT("%s : %s"), *Arguments[0], bJoue ? TEXT("joué") : TEXT("aucune ligne (ou muette)"));
		}));

	FAutoConsoleCommandWithWorldAndArgs SonsCommandeTous(TEXT("HotPoint.Sons.Tous"),
		TEXT("Fait écouter toute la bibliothèque, une ligne toutes les 1,5 s, à 3 m devant la caméra (essai à l'oreille du créateur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Arguments, UWorld* Monde)
		{
			UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(Monde);
			if (!Sons)
			{
				return;
			}
			TArray<FName> Cles;
			Sons->GetLignes().GetKeys(Cles);
			Cles.Sort(FNameLexicalLess());
			const FString Filtre = Arguments.IsEmpty() ? FString() : Arguments[0];
			float Decalage = 0.f;
			for (const FName CleLigne : Cles)
			{
				if (!Filtre.IsEmpty() && !CleLigne.ToString().StartsWith(Filtre))
				{
					continue;
				}
				FString Objet;
				FString Action;
				CleLigne.ToString().Split(TEXT("."), &Objet, &Action);
				FTimerHandle Minuterie;
				Monde->GetTimerManager().SetTimer(Minuterie, FTimerDelegate::CreateWeakLambda(Sons, [Sons, Monde, CleLigne, Objet, Action]()
				{
					FVector Lieu;
					if (SonsLieuEssai(Monde, Lieu))
					{
						UE_LOG(LogHotPointSons, Display, TEXT("Écoute : %s"), *CleLigne.ToString());
						Sons->JouerIci(FName(*Objet), FName(*Action), Lieu, true);
					}
				}), 0.01f + Decalage, false);
				Decalage += 1.5f;
			}
		}));

	FAutoConsoleCommandWithWorld SonsCommandeJournal(TEXT("HotPoint.Sons.Journal"),
		TEXT("Écrit dans le journal les 20 derniers sons d'interaction joués sur cette machine"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			if (const UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(Monde))
			{
				const TArray<FHotPointSonJoue>& Journal = Sons->GetJournal();
				for (int32 I = FMath::Max(0, Journal.Num() - 20); I < Journal.Num(); ++I)
				{
					const FHotPointSonJoue& E = Journal[I];
					UE_LOG(LogHotPointSons, Display, TEXT("%.2f s  %s (%s)  %s  volume %.2f  hauteur %.2f%s"), E.TempsS, *E.Demande.ToString(),
						*E.Cle.ToString(), *E.Son.ToString(), E.Volume, E.Hauteur, E.bMoteur ? TEXT("") : TEXT("  (sans appareil audio)"));
				}
			}
		}));

	FAutoConsoleCommandWithWorld SonsCommandeRecharger(TEXT("HotPoint.Sons.Recharger"),
		TEXT("Relit Data/SonsInteraction.csv et ses mesures"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			if (UHotPointSonsInteraction* Sons = UHotPointSonsInteraction::Get(Monde))
			{
				Sons->Recharger();
			}
		}));
}
