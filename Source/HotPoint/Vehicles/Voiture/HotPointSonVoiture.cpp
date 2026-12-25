// Le son de LA voiture : voir HotPointSonVoiture.h

#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Player/HotPointActeur.h"
#include "Camera/PlayerCameraManager.h"
#include "Ambiance/HotPointBandeSon.h"
#include "Engine/LocalPlayer.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Player/HotPointPersonnage.h"
#include "Misc/ScopeLock.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundGenerator.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Vehicles/Voiture/HotPointVoitureDVK.h"
#include "VilleNeuve/CasseCalcul.h"
#include "VilleNeuve/HotPointCiel.h"
#include "HotPoint.h"

FHotPointSurSirene UHotPointSonVoiture::OnSirene;

// ============================================================================================================
// Le son calculé (repli, et toujours utilisé par les essais HotPoint.T02z.Son)
// ============================================================================================================

namespace HotPointSonPrive
{
	/** Une période de sinus, lue avec interpolation */
	constexpr int32 TailleTable = 4096;
	/** Les harmoniques du cycle du moteur calculées au plus, et la fréquence la plus haute gardée [Hz] */
	constexpr int32 OrdresMax = 40;
	constexpr double FrequenceMax = 6000.0;
	/** Lissages [s] : régime, charge, crissement et vent */
	constexpr double LissageRegimeS = 0.04;
	constexpr double LissageChargeS = 0.05;
	constexpr double LissageLentS = 0.08;
	/** Le limiteur coupe le moteur par à-coups [par seconde] */
	constexpr double CoupuresParSeconde = 16.0;
	/** Filtres : bruit des explosions, vent [Hz] ; pneus : de 800 Hz à 1 400 Hz quand ils glissent plus */
	constexpr double FiltreExplosionsHz = 2500.0;
	constexpr double FiltreVentHz = 400.0;

	/** Un nombre entre 0 et 1, toujours le même pour un même n (le caractère de chaque harmonique) */
	double Hasard(int32 N, double Graine)
	{
		const double X = FMath::Sin(N * 12.9898 + Graine * 78.233) * 43758.5453;
		return X - FMath::FloorToDouble(X);
	}

	class FHotPointGenerateurSon final : public ISoundGenerator
	{
	public:
		FHotPointGenerateurSon(float InTaux, TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> InParametres)
			: Taux(FMath::Max(static_cast<double>(InTaux), 8000.0)), P(InParametres)
		{
			Table.SetNumUninitialized(TailleTable + 1);
			for (int32 Index = 0; Index <= TailleTable; ++Index)
			{
				Table[Index] = static_cast<float>(FMath::Sin(2.0 * PI * Index / TailleTable));
			}
			KRegime = 1.0 - FMath::Exp(-1.0 / (LissageRegimeS * Taux));
			KCharge = 1.0 - FMath::Exp(-1.0 / (LissageChargeS * Taux));
			KLent = 1.0 - FMath::Exp(-1.0 / (LissageLentS * Taux));
			KExplosions = 1.0 - FMath::Exp(-2.0 * PI * FiltreExplosionsHz / Taux);
			KVent = 1.0 - FMath::Exp(-2.0 * PI * FiltreVentHz / Taux);
			Regime = P->RalentiRpm.load(std::memory_order_relaxed);
		}

		virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override { return 512; }

		virtual int32 OnGenerateAudio(float* Sortie, int32 NumSamples) override
		{
			const double RegimeVise = FMath::Max(P->Regime.load(std::memory_order_relaxed), 100.f);
			const double ChargeVisee = FMath::Clamp(P->Charge.load(std::memory_order_relaxed), 0.f, 1.f);
			const double CrissementVise = FMath::Clamp(P->Crissement.load(std::memory_order_relaxed), 0.f, 1.f);
			const double Vitesse = FMath::Abs(P->VitesseKmh.load(std::memory_order_relaxed));
			const double Limite = FMath::Max(P->LimiteRpm.load(std::memory_order_relaxed), 2000.f);
			const int32 Cylindres = FMath::Clamp(P->Cylindres.load(std::memory_order_relaxed), 2, 12);
			const double AllumageVise = FMath::Clamp(P->MoteurAllume.load(std::memory_order_relaxed), 0.f, 1.f);
			if (Cylindres != CylindresPoids)
			{
				CalculerPoids(Cylindres);
			}
			// au limiteur (régime visé tout en haut, pied au plancher) : coupé par à-coups
			const bool bLimiteur = RegimeVise >= 0.98 * Limite && ChargeVisee > 0.5;
			const double VentVise = FMath::Clamp(FMath::Square(Vitesse / 180.0), 0.0, 1.0);
			double Energie = 0.0;

			// les harmoniques plus claires sous charge (calculées pour tout le paquet : la charge change lentement)
			const double Clarte = 0.45 + 0.55 * Charge;
			for (int32 N = 1; N <= OrdresMax; ++N)
			{
				const double Au = static_cast<double>(N) / Cylindres - 1.0;
				PoidsClairs[N] = Poids[N] * (Au > 0.0 ? FMath::Pow(Clarte, Au) : 1.0);
			}

			for (int32 Index = 0; Index < NumSamples; ++Index)
			{
				Regime += (RegimeVise - Regime) * KRegime;
				Charge += (ChargeVisee - Charge) * KCharge;
				Crissement += (CrissementVise - Crissement) * KLent;
				Allumage += (AllumageVise - Allumage) * KLent;
				NiveauVent += (VentVise - NiveauVent) * KLent;

				// le cycle du moteur à quatre temps : deux tours ; ses harmoniques jusqu'à FrequenceMax
				const double FCycle = Regime / 120.0;
				Phase += FCycle / Taux;
				Phase -= FMath::FloorToDouble(Phase);
				const int32 Ordres = FMath::Clamp(static_cast<int32>(FrequenceMax / FMath::Max(FCycle, 1.0)), 1, OrdresMax);
				double Moteur = 0.0;
				for (int32 N = 1; N <= Ordres; ++N)
				{
					Moteur += PoidsClairs[N] * Sinus(Phase * N + Decalage[N]);
				}

				// le bruit des explosions, au rythme des cylindres
				BruitExplosions += (Bruit() - BruitExplosions) * KExplosions;
				const double Explosion = FMath::Max(Sinus(Phase * Cylindres), 0.0);
				const double Rapeux = BruitExplosions * Explosion * Explosion * Explosion;

				const double Niveau = (0.3 + 0.7 * Charge) * (0.6 + 0.4 * FMath::Clamp(Regime / Limite, 0.0, 1.0));
				double Coupure = 1.0;
				if (bLimiteur)
				{
					PhaseCoupure += CoupuresParSeconde / Taux;
					PhaseCoupure -= FMath::FloorToDouble(PhaseCoupure);
					Coupure = PhaseCoupure < 0.45 ? 0.25 : 1.0;
				}
				Gate += (Coupure - Gate) * KCharge * 4.0;

				// les pneus : un bruit filtré autour de 800 à 1 400 Hz (filtre à variables d'état)
				const double Centre = 800.0 + 600.0 * Crissement;
				const double F = 2.0 * FMath::Sin(PI * FMath::Min(Centre / Taux, 0.2));
				const double Haut = Bruit() - BandeBasse - 0.25 * BandePassante;
				BandePassante += F * Haut;
				BandeBasse += F * BandePassante;
				const double Pneus = BandePassante * FMath::Pow(Crissement, 1.5) * 0.6;

				// le vent : un souffle grave qui monte avec la vitesse
				BruitVent += (Bruit() - BruitVent) * KVent;
				const double Vent = BruitVent * NiveauVent * 0.5;

				const double Melange = (Moteur * 0.18 + Rapeux * 0.35) * Niveau * Gate * Allumage + Pneus + Vent;
				const double Echantillon = FMath::Tanh(Melange * 1.3) * 0.85;
				Sortie[Index] = static_cast<float>(Echantillon);
				Energie += Echantillon * Echantillon;
			}
			P->Echantillons.fetch_add(NumSamples, std::memory_order_relaxed);
			P->Niveau.store(static_cast<float>(FMath::Sqrt(Energie / FMath::Max(NumSamples, 1))), std::memory_order_relaxed);
			return NumSamples;
		}

	private:
		/** Les harmoniques des explosions (tous les « nombre de cylindres ») fortes, les autres faibles et un peu irrégulières */
		void CalculerPoids(int32 Cylindres)
		{
			CylindresPoids = Cylindres;
			for (int32 N = 1; N <= OrdresMax; ++N)
			{
				if (N % Cylindres == 0)
				{
					Poids[N] = 1.0 / FMath::Pow(static_cast<double>(N) / Cylindres, 0.8);
				}
				else
				{
					const double Paire = (2 * N) % Cylindres == 0 ? 2.0 : 1.0;
					Poids[N] = 0.16 * Paire * (0.4 + 0.6 * Hasard(N, 1.0)) / FMath::Sqrt(static_cast<double>(N));
				}
				Decalage[N] = Hasard(N, 2.0);
			}
		}

		/** Sinus d'une phase en tours (lue dans la table, avec interpolation) */
		double Sinus(double Tours) const
		{
			const double X = (Tours - FMath::FloorToDouble(Tours)) * TailleTable;
			const int32 I = FMath::Min(static_cast<int32>(X), TailleTable - 1);
			const double T = X - I;
			return Table[I] + (Table[I + 1] - Table[I]) * T;
		}

		/** Bruit blanc entre -1 et 1 (xorshift) */
		double Bruit()
		{
			Graine ^= Graine << 13;
			Graine ^= Graine >> 17;
			Graine ^= Graine << 5;
			return static_cast<double>(Graine) / 2147483648.0 - 1.0;
		}

		const double Taux;
		TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> P;
		TArray<float> Table;
		double Poids[OrdresMax + 1] = {};
		double PoidsClairs[OrdresMax + 1] = {};
		double Decalage[OrdresMax + 1] = {};
		int32 CylindresPoids = 0;
		double KRegime = 0.0, KCharge = 0.0, KLent = 0.0, KExplosions = 0.0, KVent = 0.0;
		double Regime = 900.0, Charge = 0.0, Crissement = 0.0, NiveauVent = 0.0, Allumage = 0.0;
		double Phase = 0.0, PhaseCoupure = 0.0, Gate = 1.0;
		double BruitExplosions = 0.0, BruitVent = 0.0, BandeBasse = 0.0, BandePassante = 0.0;
		uint32 Graine = 0x1234567u;
	};

	/** Les sons enregistrés : le mélangeur de la voiture (HotPointSonVoitureMixeur.h) */
	class FHotPointGenerateurBanque final : public ISoundGenerator
	{
	public:
		FHotPointGenerateurBanque(float Taux, TSharedRef<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe> InMixeur,
			TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> InP)
			: Mixeur(InMixeur), P(InP)
		{
			Mixeur->DefinirTauxSortie(Taux);
		}

		virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override { return 512; }

		virtual int32 OnGenerateAudio(float* Sortie, int32 NumSamples) override
		{
			const float Niveau = Mixeur->Rendre(Sortie, NumSamples);
			P->Echantillons.fetch_add(NumSamples, std::memory_order_relaxed);
			P->Niveau.store(Niveau, std::memory_order_relaxed);
			P->Voix.store(Mixeur->GetVoixActives(), std::memory_order_relaxed);
			return NumSamples;
		}

	private:
		TSharedRef<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe> Mixeur;
		TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> P;
	};

	inline float Db(float Decibels)
	{
		return FMath::Pow(10.f, Decibels / 20.f);
	}

	/** Le réglage commun des sons placés dans le monde : atténuation naturelle (en décibels), filtre de l'air au loin */
	void Attenuation(USynthComponent& C, float PorteeM, bool bOcclusion)
	{
		C.bAllowSpatialization = true;
		C.bOverrideAttenuation = true;
		FSoundAttenuationSettings& A = C.AttenuationOverrides;
		A.bAttenuate = true;
		A.bSpatialize = true;
		A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
		A.dBAttenuationAtMax = -60.f;
		A.AttenuationShapeExtents = FVector(400.f, 0.f, 0.f);
		A.FalloffDistance = FMath::Max(PorteeM * 100.f - 400.f, 1000.f);
		// l'air et la ville mangent les aigus au loin
		A.bAttenuateWithLPF = true;
		A.LPFRadiusMin = 2000.f;
		A.LPFRadiusMax = PorteeM * 100.f;
		A.LPFFrequencyAtMin = 20000.f;
		A.LPFFrequencyAtMax = 2500.f;
		// derrière un immeuble : plus sourd et plus faible (la sirène seulement : c'est elle qu'on entend de loin)
		A.bEnableOcclusion = bOcclusion;
		A.OcclusionLowPassFilterFrequency = 1200.f;
		A.OcclusionVolumeAttenuation = 0.5f;
		A.OcclusionInterpolationTime = 0.3f;
	}
}

// ============================================================================================================
// Le composant
// ============================================================================================================

UHotPointSonVoiture::UHotPointSonVoiture(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, Parametres(MakeShared<FHotPointSonParametres, ESPMode::ThreadSafe>())
{
	// un seul canal, placé dans le monde sur la voiture. La voiture le met à jour (AHotPointVoiture::MettreAJourSon → MettreAJour) ;
	// rien à entendre ou trop loin : il ne tourne pas (il ne coûte rien)
	NumChannels = 1;
	PreferredBufferLength = 512;
	bAutoActivate = false;
	HotPointSonPrive::Attenuation(*this, 150.f, false);
	// le klaxon et la sirène : décidés par le serveur, répliqués (TickComponent fait respecter la règle sur le serveur)
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UHotPointSonVoiture::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointSonVoiture, bKlaxon);
	DOREPLIFETIME(UHotPointSonVoiture, Sirene);
	// le composant est répliqué (klaxon, sirène) : son état « actif » ne doit pas l'être, sinon le Start / Stop de l'hôte commanderait
	// le son des invités (ActorComponent.h l.322, bIsActive ReplicatedUsing ; SynthComponent.cpp : Start et Stop le lisent)
	DISABLE_REPLICATED_PRIVATE_PROPERTY(UActorComponent, bIsActive);
}

void UHotPointSonVoiture::DefinirMoteur(int32 Cylindres, float RalentiRpm, float LimiteRpm)
{
	Parametres->Cylindres.store(FMath::Clamp(Cylindres, 2, 12), std::memory_order_relaxed);
	Parametres->RalentiRpm.store(FMath::Max(RalentiRpm, 300.f), std::memory_order_relaxed);
	Parametres->LimiteRpm.store(FMath::Max(LimiteRpm, 2000.f), std::memory_order_relaxed);
}

void UHotPointSonVoiture::DefinirEtat(float Regime, float Charge, float Crissement, float VitesseKmh, bool bMoteurAllume)
{
	Parametres->MoteurAllume.store(bMoteurAllume ? 1.f : 0.f, std::memory_order_relaxed);
	Parametres->Regime.store(Regime, std::memory_order_relaxed);
	Parametres->Charge.store(Charge, std::memory_order_relaxed);
	Parametres->Crissement.store(Crissement, std::memory_order_relaxed);
	Parametres->VitesseKmh.store(VitesseKmh, std::memory_order_relaxed);
}

void UHotPointSonVoiture::DefinirBanque(const FString& NomBanque)
{
	BanqueImposee = NomBanque;
	ProchainChoixS = 0.0;
}

ISoundGeneratorPtr UHotPointSonVoiture::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	// appelé sur le fil du son : le mélangeur est pris sous verrou (le fil du jeu peut le remplacer)
	TSharedPtr<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe> M;
	{
		FScopeLock Garde(&VerrouMixeur);
		M = Mixeur;
	}
	if (M.IsValid())
	{
		return MakeShared<HotPointSonPrive::FHotPointGenerateurBanque, ESPMode::ThreadSafe>(InParams.SampleRate, M.ToSharedRef(), Parametres);
	}
	return MakeShared<HotPointSonPrive::FHotPointGenerateurSon, ESPMode::ThreadSafe>(InParams.SampleRate, Parametres);
}

void UHotPointSonVoiture::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetOwner() && GetOwner()->HasAuthority() && Sirene != EHotPointSirene::Eteinte)
	{
		OnSirene.Broadcast(Cast<AHotPointVoiture>(GetOwner()), false);
	}
	Super::EndPlay(EndPlayReason);
}

void UHotPointSonVoiture::ChoisirBanque(AHotPointVoiture& V)
{
	const double Maintenant = GetWorld()->GetTimeSeconds();
	if (Maintenant < ProchainChoixS && (NomBanqueVoulue.IsEmpty() || Banque.IsValid()))
	{
		return;
	}
	ProchainChoixS = Maintenant + 1.0;
	FString Voulue = BanqueImposee;
	if (Voulue.IsEmpty())
	{
		const FString Nom = V.GetNomVoiture().IsEmpty() ? HotPointVoitureDVK::VoitureDepart().ToString() : V.GetNomVoiture();
		if (const FHotPointLigneSonVoiture* L = FHotPointTablesSonVoiture::Ligne(Nom))
		{
			LigneEnService = *L;
			Voulue = L->Banque;
		}
	}
	else if (const FHotPointLigneSonVoiture* L = FHotPointTablesSonVoiture::Lignes().FindByPredicate([&Voulue](const FHotPointLigneSonVoiture& X) { return X.Banque == Voulue; }))
	{
		// une banque imposée qui est celle d'une voiture du CSV : son caractère avec (pets, klaxon, gains)
		LigneEnService = *L;
	}
	else
	{
		LigneEnService = FHotPointLigneSonVoiture();
		LigneEnService.Nom = FName(*Voulue);
		LigneEnService.Banque = Voulue;
	}
	if (Voulue != NomBanqueVoulue)
	{
		NomBanqueVoulue = Voulue;
		Banque.Reset();
	}
	if (!Banque.IsValid())
	{
		Banque = FHotPointBanquesSon::Demander(NomBanqueVoulue);
	}
	if (!Commun.IsValid())
	{
		Commun = FHotPointBanquesSon::Demander(TEXT("Commun"));
	}
}

void UHotPointSonVoiture::Demarrer()
{
	// les sons enregistrés si la banque de la voiture et la commune sont prêtes, sinon le son calculé
	TSharedPtr<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe> Neuf;
	if (Banque.IsValid() && Commun.IsValid())
	{
		Neuf = MakeShared<FHotPointMixeurSonVoiture, ESPMode::ThreadSafe>(48000.f, Banque, Commun, FHotPointTablesSonVoiture::Reglages(), LigneEnService);
		Neuf->DefinirEtat(EtatSon);
		NomBanqueEnService = NomBanqueVoulue;
	}
	else
	{
		NomBanqueEnService.Reset();
	}
	{
		FScopeLock Garde(&VerrouMixeur);
		Mixeur = Neuf;
	}
	bEnregistre = Mixeur.IsValid();
	Start();
	bJoue = true;
	DemarreS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void UHotPointSonVoiture::Arreter()
{
	Stop();
	bJoue = false;
}

void UHotPointSonVoiture::Pousser(const FHotPointEvenementSon& Ev)
{
	DernierEvenementS = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	++EvenementsPousses;
	EnAttente.Add(Ev);
}

void UHotPointSonVoiture::EnvoyerEnAttente()
{
	// au mélangeur en service (après le choix marche / arrêt : un mélangeur neuf les reçoit) ; son arrêté : ils sont oubliés
	if (bJoue && Mixeur.IsValid())
	{
		for (const FHotPointEvenementSon& Ev : EnAttente)
		{
			Mixeur->Pousser(Ev);
		}
	}
	EnAttente.Reset();
}

float UHotPointSonVoiture::SolSous(AHotPointVoiture& V)
{
	// le sol sous la voiture (toutes les 0,3 s) : son matériau physique dit bitume, terre, herbe ou gravier (d'après son nom)
	const double Maintenant = GetWorld()->GetTimeSeconds();
	if (Maintenant < ProchainSolS)
	{
		return SolMemorise;
	}
	ProchainSolS = Maintenant + 0.3;
	FHitResult Coup;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointSonSol), false, &V);
	Q.bReturnPhysicalMaterial = true;
	const FVector Haut = V.GetActorLocation();
	SolMemorise = 0;
	if (GetWorld()->LineTraceSingleByChannel(Coup, Haut, Haut - FVector(0.f, 0.f, 250.f), ECC_Visibility, Q) && Coup.PhysMaterial.IsValid())
	{
		const FString Nom = Coup.PhysMaterial->GetName().ToLower();
		if (Nom.Contains(TEXT("grass")) || Nom.Contains(TEXT("herbe")) || Nom.Contains(TEXT("gazon")) || Nom.Contains(TEXT("pelouse")))
		{
			SolMemorise = 2;
		}
		else if (Nom.Contains(TEXT("gravel")) || Nom.Contains(TEXT("gravier")) || Nom.Contains(TEXT("sand")) || Nom.Contains(TEXT("sable")))
		{
			SolMemorise = 3;
		}
		else if (Nom.Contains(TEXT("dirt")) || Nom.Contains(TEXT("terre")) || Nom.Contains(TEXT("mud")) || Nom.Contains(TEXT("boue")))
		{
			SolMemorise = 1;
		}
	}
	return SolMemorise;
}

void UHotPointSonVoiture::MettreAJour(float Delta)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	UWorld* Monde = GetWorld();
	if (!V || !Monde || Monde->GetNetMode() == NM_DedicatedServer || Delta <= 0.f)
	{
		return;
	}
	using namespace HotPointSonPrive;
	const FHotPointReglagesSonVoiture& R = FHotPointTablesSonVoiture::Reglages();
	const double Maintenant = Monde->GetTimeSeconds();
	ChoisirBanque(*V);

	// ---- celui qui écoute : position, vitesse (effet de passage)
	FVector Oreille = V->GetActorLocation(), Devant = FVector::ForwardVector, Droite = FVector::RightVector;
	APlayerController* Ecoute = Monde->GetFirstPlayerController();
	if (Ecoute)
	{
		Ecoute->GetAudioListenerPosition(Oreille, Devant, Droite);
	}
	if (bOreilleConnue)
	{
		VitesseOreille = FMath::Lerp(VitesseOreille, (Oreille - OreillePrecedente) / Delta, FMath::Min(1.f, Delta / 0.1f));
	}
	OreillePrecedente = Oreille;
	bOreilleConnue = true;
	const FVector Place = V->GetActorLocation();
	const float Distance = FVector::Dist(Oreille, Place) / 100.f;

	// ---- l'état répliqué de la voiture
	const FHotPointTableauVoiture& T = V->GetTableau();
	const float Kmh = V->GetVitesseSolKmh();
	const float Ralenti = Parametres->RalentiRpm.load(std::memory_order_relaxed);
	const float Limite = FMath::Max(Parametres->LimiteRpm.load(std::memory_order_relaxed), Ralenti + 1000.f);
	const float Charge = T.Charge / 255.f;
	EtatSon.Regime = FMath::Max(static_cast<float>(T.Regime), 1.f);
	EtatSon.Ralenti = Ralenti;
	EtatSon.Limite = Limite;
	EtatSon.Charge = Charge;
	EtatSon.VitesseKmh = Kmh;
	EtatSon.bMoteur = T.bMoteur;
	EtatSon.bNitro = T.bTurbo;
	EtatSon.bMarcheArriere = T.Rapport < 0;
	EtatSon.bLimiteur = EtatSon.Regime >= 0.985f * Limite && Charge > 0.5f;
	EtatSon.VolumeDb = 0.f;
	// le turbo : la pression suit la charge et le régime (de turbo_debut_part à turbo_plein_part du limiteur), avec le temps de
	// réponse du turbo à la montée, et tombe vite au lever de pied (soupape)
	const float PartRegime = EtatSon.Regime / Limite;
	const float BoostVise = Charge * FMath::SmoothStep(R.TurboDebutPart, R.TurboPleinPart, PartRegime) * (T.bMoteur ? 1.f : 0.f);
	EtatSon.Boost = BoostVise > EtatSon.Boost ? EtatSon.Boost + (BoostVise - EtatSon.Boost) * (1.f - FMath::Exp(-Delta / FMath::Max(R.TurboTempsS, 0.01f)))
		: EtatSon.Boost + (BoostVise - EtatSon.Boost) * (1.f - FMath::Exp(-Delta / 0.12f));
	// la glisse : le crissement du serveur, partagé entre travers et long d'après l'angle de la trajectoire
	const float Crisse = T.Crissement / 255.f;
	const FVector Vit = V->GetVelocity();
	const float EnLong = FMath::Abs(FVector::DotProduct(Vit, V->GetActorForwardVector()));
	const float EnTravers = FMath::Abs(FVector::DotProduct(Vit, V->GetActorRightVector()));
	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(EnTravers, FMath::Max(EnLong, 1.f)));
	const float PartTravers = Kmh > 8.f ? FMath::Clamp((Angle - 4.f) / 10.f, 0.f, 1.f) : 0.f;
	EtatSon.GlisseLat = Crisse * PartTravers;
	EtatSon.GlisseLong = Crisse * (1.f - PartTravers);
	// les freins qui crissent : forte décélération à petite vitesse
	Deceleration = FMath::Lerp(Deceleration, (VitessePrecedente - Kmh) / 3.6f / Delta, FMath::Min(1.f, Delta / 0.15f));
	VitessePrecedente = Kmh;
	EtatSon.Freinage = Kmh > 2.f ? FMath::Clamp((Deceleration - R.FreinDecelMin) / 5.f, 0.f, 1.f) * FMath::Clamp(1.f - Kmh / FMath::Max(R.FreinMaxKmh, 1.f), 0.f, 1.f) : 0.f;
	// la toux : usure donnée par les dégâts (T02h) ; le calage est joué au moment où le serveur casse le moteur
	EtatSon.Toux = Usure > 0.5f ? (Usure - 0.5f) * 2.f : 0.f;
	// le sol, la pluie (la pluie sur la caisse : seulement la voiture où est celui qui écoute)
	EtatSon.Sol = static_cast<uint8>(Distance < R.DetailLoinM ? SolSous(*V) : 0.f);
	if (Maintenant >= ProchainCielS)
	{
		ProchainCielS = Maintenant + 2.0;
		if (!Ciel.IsValid())
		{
			for (TActorIterator<AHotPointCiel> It(Monde); It; ++It)
			{
				Ciel = *It;
				break;
			}
		}
	}
	const bool bVoitureDeLEcoute = Ecoute && (Ecoute->GetPawn() == V || Ecoute->GetViewTarget() == V);
	if (const AHotPointCiel* C = Ciel.Get())
	{
		const FHotPointMeteo M = C->MeteoActuelle();
		EtatSon.Mouille = C->GetHumiditeSol();
		EtatSon.Pluie = bVoitureDeLEcoute ? FMath::Clamp(M.Pluie, 0.f, 1.f) : 0.f;
	}
	// dans l'habitacle : la caméra est dans la boîte de la voiture (vues intérieures)
	FVector Camera = Oreille;
	if (Ecoute && Ecoute->PlayerCameraManager)
	{
		Camera = Ecoute->PlayerCameraManager->GetCameraLocation();
	}
	const FVector Local = V->GetActorTransform().InverseTransformPosition(Camera);
	const FVector Boite = V->DemiBoiteCm;
	const bool bDedans = FMath::Abs(Local.X) < Boite.X && FMath::Abs(Local.Y) < Boite.Y && FMath::Abs(Local.Z) < Boite.Z + 60.f;
	EtatSon.Interieur = FMath::Lerp(EtatSon.Interieur, bDedans ? 1.f : 0.f, FMath::Min(1.f, Delta / 0.1f));
	// devant ou derrière la voiture (le moteur devant, l'échappement derrière)
	const FVector VersOreille = V->GetActorTransform().InverseTransformPosition(Oreille).GetSafeNormal();
	EtatSon.Arriere = 0.5f - 0.5f * VersOreille.X;
	EtatSon.Detail = 1.f - FMath::Clamp((Distance - R.DetailProcheM) / FMath::Max(R.DetailLoinM - R.DetailProcheM, 1.f), 0.f, 1.f);
	// l'effet de passage : f' = f (c + v_oreille·u) / (c + v_voiture·u), u de l'oreille vers la voiture
	EtatSon.Doppler = bVoitureDeLEcoute ? 1.f : RapportDoppler(Oreille, VitesseOreille, Place, Vit, R.DopplerFacteur);

	// ---- les sons ponctuels décidés d'après l'état ; la première fois qu'on voit la voiture (apparition, entrée dans la portée du
	// réseau), les mémoires partent de son état : pas de faux démarrage, calage ou fin de nitro
	if (!bConducteurConnu)
	{
		bMoteurPrecedent = T.bMoteur;
		bNitroPrecedent = EtatSon.bNitro;
		bCassePrecedent = V->EstMoteurCasse();
		RapportPrecedent = T.Rapport;
	}
	const int32 Rapport = T.Rapport;
	if (RapportPrecedent > 0 && Rapport > 0 && Rapport != RapportPrecedent && T.bMoteur)
	{
		FHotPointEvenementSon Ev;
		const bool bMonte = Rapport > RapportPrecedent;
		Ev.Genre = EtatSon.Interieur > 0.5f ? FName(bMonte ? TEXT("RAPPORT_MONTE_INT") : TEXT("RAPPORT_DESCEND_INT"))
			: FName(bMonte ? TEXT("RAPPORT_MONTE_EXT") : TEXT("RAPPORT_DESCEND_EXT"));
		Ev.GainDb = R.RapportGainDb;
		Ev.CoupureS = bMonte && Charge > 0.5f ? R.RapportCoupureS : 0.f;
		Pousser(Ev);
		// un coup d'échappement au passage en charge (coupure d'allumage), selon le caractère de la voiture
		Graine = Graine * 1664525u + 1013904223u;
		if (bMonte && Charge > 0.7f && ((Graine >> 8) & 0xFFFF) / 65535.f < LigneEnService.PetsChance)
		{
			FHotPointEvenementSon Pet;
			Pet.Genre = TEXT("PET_COMMUN");
			Pet.GainDb = R.PetGainDb;
			Pet.RetardS = 0.03f;
			Pousser(Pet);
		}
	}
	RapportPrecedent = Rapport;
	// soupape de décharge : lever de pied brusque avec de la pression
	if (ChargePrecedente > R.SoupapeChargeMin && Charge < 0.15f && EtatSon.Boost > R.SoupapeBoostMin && Banque.IsValid() && Banque->A(TEXT("SOUPAPE")))
	{
		FHotPointEvenementSon Ev;
		Ev.Banque = 0;
		Ev.Genre = TEXT("SOUPAPE");
		Ev.GainDb = R.SoupapeGainDb + 20.f * FMath::LogX(10.f, FMath::Max(EtatSon.Boost, 0.2f));
		Pousser(Ev);
	}
	// admission : coup de pied franc
	if (Charge > 0.8f && ChargeIlYA < 0.2f && T.bMoteur)
	{
		FHotPointEvenementSon Ev;
		Ev.Genre = TEXT("ADMISSION");
		Ev.GainDb = R.AdmissionGainDb;
		Pousser(Ev);
		ChargeIlYA = 1.f;
	}
	ChargeIlYA = FMath::Lerp(ChargeIlYA, Charge, FMath::Min(1.f, Delta / 0.15f));
	// pets : pied levé à haut régime, pendant pets_duree_s
	if (ChargePrecedente > 0.5f && Charge < 0.1f && PartRegime > R.PetsRegimePart)
	{
		FinPets = Maintenant + R.PetsDureeS;
	}
	if (Charge > 0.3f || PartRegime < 0.4f)
	{
		FinPets = -100.0;
	}
	EtatSon.bPets = Maintenant < FinPets;
	ChargePrecedente = Charge;
	// démarrage (quelqu'un prend le volant) et calage (le serveur casse le moteur)
	if (T.bMoteur && !bMoteurPrecedent)
	{
		FHotPointEvenementSon Ev;
		Ev.bDemarrage = true;
		Ev.Genre = TEXT("ADMISSION");
		Ev.GainDb = R.AdmissionGainDb;
		Pousser(Ev);
	}
	bMoteurPrecedent = T.bMoteur;
	if (V->EstMoteurCasse() && !bCassePrecedent)
	{
		FHotPointEvenementSon Ev;
		Ev.bCalage = true;
		Ev.Genre = TEXT("PET_COMMUN");
		Ev.GainDb = R.PetGainDb;
		Ev.RetardS = R.CalageS * 0.6f;
		Pousser(Ev);
	}
	bCassePrecedent = V->EstMoteurCasse();
	// portes : quelqu'un monte ou descend
	AActor* Conducteur = HotPointActeur::Conducteur(V);
	if (bConducteurConnu && Conducteur != ConducteurPrecedent.Get())
	{
		FHotPointEvenementSon Ouvre;
		Ouvre.Genre = TEXT("PORTE_OUVRE");
		Ouvre.GainDb = R.PorteGainDb;
		Pousser(Ouvre);
		FHotPointEvenementSon Ferme = Ouvre;
		Ferme.Genre = TEXT("PORTE_FERME");
		Ferme.RetardS = 0.75f;
		Pousser(Ferme);
	}
	ConducteurPrecedent = Conducteur;
	bConducteurConnu = true;
	// nitro (ou turbo de la conduite neuve, la flamme à l'écran) : départ, puis la boucle (mélangeur), et la fin
	if (EtatSon.bNitro != bNitroPrecedent)
	{
		FHotPointEvenementSon Ev;
		Ev.Genre = EtatSon.bNitro ? FName(TEXT("NITRO_DEBUT")) : FName(TEXT("NITRO_FIN"));
		Ev.GainDb = R.NitroGainDb;
		Pousser(Ev);
		if (!EtatSon.bNitro)
		{
			FHotPointEvenementSon Fin;
			Fin.Genre = TEXT("FLAMME_FIN");
			Fin.GainDb = R.FlammeGainDb;
			Pousser(Fin);
		}
	}
	bNitroPrecedent = EtatSon.bNitro;
	// dans l'habitacle de sa voiture : les essuie-glaces sous la pluie (un aller-retour toutes les 1,6 s, cadence normale d'un
	// essuie-glace) et les feux de détresse quand le moteur est cassé (le tic-tac du clignotant, 1,5 Hz)
	if (bVoitureDeLEcoute && EtatSon.Interieur > 0.5f)
	{
		if (EtatSon.Pluie > 0.2f && T.bMoteur && Maintenant >= ProchainEssuieS)
		{
			ProchainEssuieS = Maintenant + 0.8;
			FHotPointEvenementSon Ev;
			Ev.Genre = bEssuieMonte ? FName(TEXT("ESSUIE_MONTE")) : FName(TEXT("ESSUIE_DESCEND"));
			Ev.GainDb = R.PorteGainDb - 8.f;
			Pousser(Ev);
			bEssuieMonte = !bEssuieMonte;
		}
		if (V->EstMoteurCasse() && Maintenant >= ProchainClignotantS)
		{
			ProchainClignotantS = Maintenant + 0.33;
			FHotPointEvenementSon Ev;
			Ev.Genre = bClignotantAllume ? FName(TEXT("CLIGNOTANT_ON")) : FName(TEXT("CLIGNOTANT_OFF"));
			Ev.GainDb = R.PorteGainDb - 6.f;
			Pousser(Ev);
			bClignotantAllume = !bClignotantAllume;
		}
	}

	// ---- le klaxon et la sirène : touches (si cette machine conduit) et sons
	LireTouches(*V);
	MettreAJourSignaux(*V, Distance);

	// ---- marche ou arrêt du son de la voiture ; une voix coupée par le moteur audio (trop de voix à la fois) repart
	if (bJoue && Maintenant - DemarreS > 1.0 && !IsPlaying())
	{
		Arreter();
	}
	const bool bAEntendre = Distance < R.PorteeM && (T.bMoteur || Kmh > 2.f || Maintenant - DernierEvenementS < 3.0);
	// la banque vient d'arriver (ou une autre est prête) : on repart avec les sons enregistrés ; tant que la nouvelle se lit, l'ancienne joue
	const bool bBanquePrete = Banque.IsValid() && Commun.IsValid();
	const bool bAChanger = bJoue && bBanquePrete && (!bEnregistre || NomBanqueVoulue != NomBanqueEnService);
	if (bAEntendre && (!bJoue || bAChanger))
	{
		if (bJoue)
		{
			Arreter();
		}
		Demarrer();
	}
	else if (!bAEntendre && bJoue)
	{
		Arreter();
	}
	if (bJoue)
	{
		DefinirEtat(EtatSon.Regime, Charge, Crisse, Kmh, T.bMoteur);
		if (Mixeur.IsValid())
		{
			Mixeur->DefinirEtat(EtatSon);
		}
	}
	EnvoyerEnAttente();
}

void UHotPointSonVoiture::MettreAJourLibre(const FHotPointEtatSonVoiture& EtatVoulu, float Delta)
{
	AActor* Proprio = GetOwner();
	UWorld* Monde = GetWorld();
	if (!Proprio || !Monde || Monde->GetNetMode() == NM_DedicatedServer || Delta <= 0.f || BanqueImposee.IsEmpty())
	{
		return;
	}
	const FHotPointReglagesSonVoiture& R = FHotPointTablesSonVoiture::Reglages();
	if (NomBanqueVoulue != BanqueImposee)
	{
		NomBanqueVoulue = BanqueImposee;
		LigneEnService = FHotPointLigneSonVoiture();
		LigneEnService.Nom = FName(*BanqueImposee);
		LigneEnService.Banque = BanqueImposee;
		Banque.Reset();
	}
	if (!Banque.IsValid())
	{
		Banque = FHotPointBanquesSon::Demander(NomBanqueVoulue);
	}
	if (!Commun.IsValid())
	{
		Commun = FHotPointBanquesSon::Demander(TEXT("Commun"));
	}
	FVector Oreille = Proprio->GetActorLocation(), Devant, Droite;
	if (APlayerController* Ecoute = Monde->GetFirstPlayerController())
	{
		Ecoute->GetAudioListenerPosition(Oreille, Devant, Droite);
	}
	if (bOreilleConnue)
	{
		VitesseOreille = FMath::Lerp(VitesseOreille, (Oreille - OreillePrecedente) / Delta, FMath::Min(1.f, Delta / 0.1f));
	}
	OreillePrecedente = Oreille;
	bOreilleConnue = true;
	const FVector Place = Proprio->GetActorLocation();
	const float Distance = FVector::Dist(Oreille, Place) / 100.f;
	EtatSon = EtatVoulu;
	EtatSon.Detail = FMath::Min(EtatVoulu.Detail, 1.f - FMath::Clamp((Distance - R.DetailProcheM) / FMath::Max(R.DetailLoinM - R.DetailProcheM, 1.f), 0.f, 1.f));
	EtatSon.Doppler = RapportDoppler(Oreille, VitesseOreille, Place, Proprio->GetVelocity(), R.DopplerFacteur);
	const FVector VersOreille = Proprio->GetActorTransform().InverseTransformPosition(Oreille).GetSafeNormal();
	EtatSon.Arriere = 0.5f - 0.5f * VersOreille.X;
	const bool bAEntendre = Distance < R.PorteeM && (EtatSon.bMoteur || EtatSon.VitesseKmh > 2.f);
	const bool bBanquePrete = Banque.IsValid() && Commun.IsValid();
	const bool bAChanger = bJoue && bBanquePrete && (!bEnregistre || NomBanqueVoulue != NomBanqueEnService);
	if (bAEntendre && (!bJoue || bAChanger))
	{
		if (bJoue)
		{
			Arreter();
		}
		Demarrer();
	}
	else if (!bAEntendre && bJoue)
	{
		Arreter();
	}
	if (bJoue)
	{
		DefinirEtat(EtatSon.Regime, EtatSon.Charge, FMath::Max(EtatSon.GlisseLat, EtatSon.GlisseLong), EtatSon.VitesseKmh, EtatSon.bMoteur);
		if (Mixeur.IsValid())
		{
			Mixeur->DefinirEtat(EtatSon);
		}
	}
	EnvoyerEnAttente();
}

void UHotPointSonVoiture::Choc(const FVector& Point, const FVector& Normale, float VitesseChocKmh)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	UWorld* Monde = GetWorld();
	const FHotPointReglagesSonVoiture& R = FHotPointTablesSonVoiture::Reglages();
	if (!V || !Monde || Monde->GetNetMode() == NM_DedicatedServer || VitesseChocKmh < R.ChocMinKmh)
	{
		return;
	}
	// ce qui est touché : un petit rayon à travers le point, le long de la normale (la voiture elle-même ignorée) ; la famille est
	// copiée tout de suite (MettreAJour peut relire les CSV dans l'éditeur)
	FHitResult Coup;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointSonChoc), false, V);
	const bool bTouche = Monde->LineTraceSingleByChannel(Coup, Point + Normale * 60.f, Point - Normale * 60.f, ECC_Visibility, Q);
	const FHotPointFamilleChoc* F = FamilleChoc(bTouche ? Coup.GetActor() : nullptr, bTouche ? Coup.GetComponent() : nullptr, Normale);
	const bool bFamille = F != nullptr;
	const FName Genre = F ? F->Genre : NAME_None;
	const float GainFamilleDb = F ? F->GainDb : 0.f;
	const FString Casse = F ? F->Casse : FString();
	const double Maintenant = Monde->GetTimeSeconds();
	const bool bPleinChoc = Maintenant - DernierPleinChocS >= 0.5;
	const float Force01 = FMath::Clamp((VitesseChocKmh - R.ChocMinKmh) / FMath::Max(R.ChocFortKmh - R.ChocMinKmh, 1.f), 0.f, 1.f);
	const int32 Force = Force01 < 0.33f ? 1 : (Force01 < 0.75f ? 2 : 3);
	// Couche intérieure seulement pour le conducteur. La collision spatialisée reste audible de tous.
	const APlayerController* PC = Cast<APlayerController>(V->GetController());
	if (ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr)
	{
		if (auto* B = Local->GetSubsystem<UHotPointBandeSon>()) B->Impact(Force01);
	}
	const float ChocGainDb = R.ChocGainDb, CrashMinKmh = R.CrashMinKmh, VerreMinKmh = R.VerreMinKmh;
	if (bFamille)
	{
		FHotPointEvenementSon Ev;
		Ev.Genre = Genre;
		Ev.Force = Force;
		Ev.GainDb = ChocGainDb + GainFamilleDb - 18.f * (1.f - Force01);
		Graine = Graine * 1664525u + 1013904223u;
		Ev.Hauteur = 0.94f + 0.12f * ((Graine >> 8) & 0xFFFF) / 65535.f;
		DernierChoc = Genre;
		// un contact qui suit de près le précédent (frottement) est plus discret
		if (!bPleinChoc)
		{
			Ev.GainDb -= 9.f;
		}
		else
		{
			DernierPleinChocS = Maintenant;
		}
		++ChocsJoues;
		// le son de la voiture doit tourner pour jouer le choc (une voiture garée qu'on percute) : MettreAJour le démarre
		Pousser(Ev);
		if (!bJoue)
		{
			MettreAJour(0.016f);
		}
		EnvoyerEnAttente();
	}
	// les gros chocs : débris du pack Crash_and_Smash au point touché (métal de la caisse, verre au-delà de verre_min_kmh), les
	// mêmes 8 variantes par famille que la casse (déjà dans la version jouable : Config/DefaultGame.ini, CasseSon), avec
	// l'atténuation du son de la voiture (sinon on les entendrait partout sur la carte)
	if (!AttenuationDebris)
	{
		AttenuationDebris = NewObject<USoundAttenuation>(this);
		AttenuationDebris->Attenuation = AttenuationOverrides;
	}
	auto Debris = [&](const FString& Famille, float GainDb)
	{
		TArray<int32> Numeros;
		HotPointCasseCalcul::VariantesSon(8, 50, Numeros);
		Graine = Graine * 1664525u + 1013904223u;
		const FString Chemin = HotPointCasseCalcul::CheminSon(FName(*Famille), Numeros[(Graine >> 8) % Numeros.Num()]);
		if (USoundBase* S = LoadObject<USoundBase>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			UGameplayStatics::SpawnSoundAtLocation(this, S, Point, FRotator::ZeroRotator, HotPointSonPrive::Db(GainDb), 1.f, 0.f, AttenuationDebris, nullptr, true);
		}
	};
	// des débris seulement si la chose touchée en a (colonne « casse » de sa famille : le verre seulement pour une vitre), jamais pour le
	// sol ni pour un objet inconnu ; pas plus d'un choc complet toutes les 0,5 s (une voiture qui frotte un mur ne rejoue pas un
	// fracas à chaque contact)
	if (!Casse.IsEmpty() && VitesseChocKmh >= (Casse.StartsWith(TEXT("glass")) ? VerreMinKmh : CrashMinKmh) && bPleinChoc)
	{
		Debris(Casse, ChocGainDb - 6.f + 6.f * Force01);
	}
}

float UHotPointSonVoiture::RapportDoppler(const FVector& Oreille, const FVector& VitesseOreille, const FVector& Voiture, const FVector& VitesseVoiture, float Facteur)
{
	// vitesse du son : 343 m/s ; u : de l'oreille vers la voiture. La voiture qui s'approche (v_voiture·u < 0) sonne plus aigu
	constexpr float Son = 34300.f;
	const FVector U = (Voiture - Oreille).GetSafeNormal();
	const float Brut = (Son + FVector::DotProduct(VitesseOreille, U)) / FMath::Max(Son + FVector::DotProduct(VitesseVoiture, U), 1000.f);
	return 1.f + (Brut - 1.f) * Facteur;
}

const FHotPointFamilleChoc* UHotPointSonVoiture::FamilleChoc(const AActor* Touche, const UPrimitiveComponent* Composant, const FVector& Normale)
{
	const TArray<FHotPointFamilleChoc>& Familles = FHotPointTablesSonVoiture::Chocs();
	auto Trouver = [&Familles](FName Nom) { return Familles.FindByPredicate([Nom](const FHotPointFamilleChoc& F) { return F.Nom == Nom; }); };
	if (Touche && Touche->IsA<AHotPointVoiture>())
	{
		return Trouver(TEXT("VOITURE"));
	}
	// un objet nommé (lampadaire, panneau, barrière...) : ses mots-clés, dans le nom de l'acteur, du composant ou du maillage
	FString Noms;
	if (Touche)
	{
		Noms += Touche->GetName().ToLower() + TEXT(" ");
	}
	if (Composant)
	{
		Noms += Composant->GetName().ToLower() + TEXT(" ");
		if (const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(Composant))
		{
			if (M->GetStaticMesh())
			{
				Noms += M->GetStaticMesh()->GetName().ToLower();
			}
		}
	}
	// par MOTS entiers (12/11 : « street » contenait « tree » → un choc de bois contre une façade, « spot » contenait « pot »...) :
	// le nom est coupé aux chiffres, signes, soulignés et majuscules ; un mot-clé doit être un de ces mots (ou, s'il a 5 lettres
	// ou plus, le début d'un de ces mots : « barrier » pour « barriere »)
	TArray<FString> Mots;
	{
		FString Courant;
		for (const TCHAR C : Noms)
		{
			if (FChar::IsAlpha(C))
			{
				Courant.AppendChar(C);
			}
			else if (!Courant.IsEmpty())
			{
				Mots.Add(Courant);
				Courant.Reset();
			}
		}
		if (!Courant.IsEmpty())
		{
			Mots.Add(Courant);
		}
	}
	for (const FHotPointFamilleChoc& F : Familles)
	{
		for (const FString& Mot : F.MotsCles)
		{
			if (Mot.IsEmpty())
			{
				continue;
			}
			for (const FString& M : Mots)
			{
				if (M == Mot || (Mot.Len() >= 5 && M.StartsWith(Mot)))
				{
					return &F;
				}
			}
		}
	}
	// sinon : le sol (la voiture retombe, touche le fond) ou un mur
	return Trouver(Normale.Z > 0.7f ? FName(TEXT("ROUTE")) : FName(TEXT("MUR")));
}

// ============================================================================================================
// Le klaxon et la sirène (le serveur décide)
// ============================================================================================================

bool UHotPointSonVoiture::SireneAutorisee(const AHotPointVoiture& Voiture)
{
	if (!Voiture.EstPolice() || Voiture.EstMoteurCasse())
	{
		return false;
	}
	if (Voiture.GetTableau().bPiloteAuto)
	{
		return true;
	}
	// le personnage assis au volant n'est plus possédé : son état de joueur passe par la voiture (AHotPointEtatJoueur::De)
	const APawn* Conducteur = HotPointActeur::Conducteur(&Voiture);
	if (!Conducteur)
	{
		return false;
	}
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Conducteur);
	if (!EtatJoueur)
	{
		EtatJoueur = AHotPointEtatJoueur::De(&Voiture);
	}
	return EtatJoueur && EtatJoueur->GetEquipe() == EHotPointEquipe::Police;
}

void UHotPointSonVoiture::DemanderSignaux(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene)
{
	AActor* Proprio = GetOwner();
	if (!Proprio)
	{
		return;
	}
	if (Proprio->HasAuthority())
	{
		AppliquerSignaux(bVeutKlaxon, VeutSirene, bChangeSirene);
	}
	else
	{
		ServeurSignaux(bVeutKlaxon, VeutSirene, bChangeSirene);
	}
}

void UHotPointSonVoiture::ServeurSignaux_Implementation(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene)
{
	// au plus 20 demandes par seconde (une machine qui en envoie plus est ignorée le reste de la seconde)
	const double Maintenant = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Maintenant - FenetreDemandesS > 1.0)
	{
		FenetreDemandesS = Maintenant;
		DemandesDansFenetre = 0;
	}
	if (++DemandesDansFenetre > 20)
	{
		++Refus;
		return;
	}
	AppliquerSignaux(bVeutKlaxon, VeutSirene, bChangeSirene);
}

void UHotPointSonVoiture::AppliquerSignaux(bool bVeutKlaxon, EHotPointSirene VeutSirene, bool bChangeSirene)
{
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		return;
	}
	const bool bConduite = HotPointActeur::Conducteur(V) != nullptr || V->GetTableau().bPiloteAuto;
	const EHotPointSirene SireneAvant = Sirene;
	bKlaxon = bVeutKlaxon && bConduite;
	if (bChangeSirene)
	{
		if (VeutSirene != EHotPointSirene::Eteinte && !SireneAutorisee(*V))
		{
			// un bandit (ou un client tricheur) ne peut pas allumer de sirène
			++Refus;
			UE_LOG(LogHotPoint, Display, TEXT("Sons des voitures : sirène refusée sur %s (pas un policier au volant d'une voiture de police)"), *V->GetName());
		}
		else
		{
			Sirene = static_cast<uint8>(VeutSirene) <= static_cast<uint8>(EHotPointSirene::MotifB) ? VeutSirene : EHotPointSirene::Eteinte;
		}
	}
	if ((SireneAvant == EHotPointSirene::Eteinte) != (Sirene == EHotPointSirene::Eteinte))
	{
		// les gyrophares de S2 suivent la sirène (décision de la coordinatrice, 11/11) ; la circulation est prévenue
		const bool bAllumee = Sirene != EHotPointSirene::Eteinte;
		V->DefinirFeuxPolice(bAllumee, bAllumee);
		OnSirene.Broadcast(V, bAllumee);
	}
}

void UHotPointSonVoiture::OnRep_Signaux()
{
	// rien à faire ici : MettreAJourSignaux lit l'état à chaque image
}

void UHotPointSonVoiture::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// la règle du serveur : sirène éteinte quand le policier descend ou que le moteur casse ; klaxon lâché sans conducteur
	AHotPointVoiture* V = Cast<AHotPointVoiture>(GetOwner());
	if (!V || !V->HasAuthority())
	{
		return;
	}
	if (!bKlaxon && Sirene == EHotPointSirene::Eteinte) { return; }
	const bool bConduite = HotPointActeur::Conducteur(V) != nullptr || V->GetTableau().bPiloteAuto;
	if (bKlaxon && !bConduite)
	{
		bKlaxon = false;
	}
	if (Sirene != EHotPointSirene::Eteinte && (!bConduite || !SireneAutorisee(*V)))
	{
		Sirene = EHotPointSirene::Eteinte;
		V->DefinirFeuxPolice(false, false);
		OnSirene.Broadcast(V, false);
	}
}

void UHotPointSonVoiture::LireTouches(AHotPointVoiture& V)
{
	// la machine du conducteur : F maintenue = klaxon ; G = sirène (éteinte → deux-tons → hurlement → éteinte) ; manette : stick
	// gauche enfoncé = klaxon, croix bas = sirène. Les touches sont à la même place sur tous les claviers (FHotPointClavier)
	APlayerController* PC = Cast<APlayerController>(V.GetController());
	if (!PC || !PC->IsLocalController())
	{
		bToucheKlaxon = false;
		bToucheSirene = false;
		return;
	}
	const bool bK = PC->IsInputKeyDown(EKeys::F) || PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);
	const bool bS = PC->IsInputKeyDown(EKeys::G) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Down);
	EHotPointSirene VeutSirene = Sirene;
	if (bS && !bToucheSirene)
	{
		VeutSirene = Sirene == EHotPointSirene::Eteinte ? EHotPointSirene::DeuxTons
			: (Sirene == EHotPointSirene::DeuxTons ? EHotPointSirene::Hurlement
			: (Sirene == EHotPointSirene::Hurlement ? EHotPointSirene::MotifA
			: (Sirene == EHotPointSirene::MotifA ? EHotPointSirene::MotifB : EHotPointSirene::Eteinte)));
		if (!V.EstPolice())
		{
			VeutSirene = EHotPointSirene::Eteinte;
		}
	}
	const bool bAppuiSirene = bS && !bToucheSirene;
	if (bK != bToucheKlaxon || bAppuiSirene)
	{
		DemanderSignaux(bK, VeutSirene, bAppuiSirene);
	}
	bToucheKlaxon = bK;
	bToucheSirene = bS;
#if !UE_BUILD_SHIPPING
	// l'essai du créateur (Tools/Essayer_sons_voitures.bat, -HotPointEssaiSons ; jamais dans la version livrée) : N = la voix suivante
	// parmi les 20 voitures (sur cette machine seulement), P = devenir policier dans une voiture de police (pour essayer la sirène ;
	// sur la machine qui est le serveur : partie solo)
	if (FParse::Param(FCommandLine::Get(), TEXT("HotPointEssaiSons")))
	{
		const bool bN = PC->IsInputKeyDown(EKeys::N);
		if (bN && !bToucheVoix)
		{
			const TArray<FHotPointLigneSonVoiture>& L = FHotPointTablesSonVoiture::Lignes();
			const int32 Ici = L.IndexOfByPredicate([this](const FHotPointLigneSonVoiture& X) { return X.Banque == NomBanqueVoulue; });
			for (int32 K = 1; K <= L.Num(); ++K)
			{
				const FHotPointLigneSonVoiture& X = L[(FMath::Max(Ici, 0) + K) % L.Num()];
				if (!X.Banque.IsEmpty())
				{
					DefinirBanque(X.Banque);
					int32 Rang = 0;
					for (const FHotPointLigneSonVoiture& Y : L)
					{
						Rang += Y.Banque.IsEmpty() ? 0 : 1;
						if (Y.Banque == X.Banque)
						{
							break;
						}
					}
					const FString Texte = FString::Printf(TEXT("Voix %d/20 : %s (%s)"), Rang, *X.Nom.ToString(), *X.Camp);
					UE_LOG(LogHotPoint, Display, TEXT("Sons des voitures (essai) : %s"), *Texte);
					if (GEngine)
					{
						GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, Texte);
					}
					break;
				}
			}
		}
		bToucheVoix = bN;
		const bool bP = PC->IsInputKeyDown(EKeys::P);
		if (bP && !bTouchePolice && V.HasAuthority())
		{
			if (AHotPointEtatJoueur* EJ = PC->GetPlayerState<AHotPointEtatJoueur>())
			{
				EJ->ServeurDefinirEquipe(EHotPointEquipe::Police);
			}
			V.TypeVoiture = TEXT("POLICE");
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, TEXT("Policier dans une voiture de police : G = sirène, F = klaxon"));
			}
		}
		bTouchePolice = bP;
	}
#endif
}

void UHotPointSonVoiture::MettreAJourSignaux(AHotPointVoiture& V, float Distance)
{
	const FHotPointReglagesSonVoiture& R = FHotPointTablesSonVoiture::Reglages();
	if (!Commun.IsValid())
	{
		return;
	}
	auto Signal = [&](TObjectPtr<UHotPointSonSignal>& S, bool bSirene, float PorteeM, bool bVoulu)
	{
		if (!S && bVoulu)
		{
			S = NewObject<UHotPointSonSignal>(&V, bSirene ? TEXT("SonSirene") : TEXT("SonKlaxon"));
			const int32 Type = LigneEnService.Klaxon == FName(TEXT("C")) ? 2 : (LigneEnService.Klaxon == FName(TEXT("B")) ? 1 : 0);
			S->Preparer(bSirene, Commun, R, PorteeM, Type);
			S->SetupAttachment(V.GetRootComponent());
			S->RegisterComponent();
		}
		if (!S)
		{
			return;
		}
		S->Definir(bKlaxon, Sirene, EtatSon.Doppler);
		const bool bJouer = bVoulu && Distance < PorteeM;
		if (bJouer && !S->IsPlaying())
		{
			S->Start();
		}
		// trop loin, ou plus rien à entendre (la sirène mécanique ralentit encore 1,6 s après l'arrêt : bVoulu la garde)
		else if (!bJouer && S->IsPlaying())
		{
			S->Stop();
		}
	};
	Signal(SignalKlaxon, false, R.KlaxonPorteeM, bKlaxon && Sirene == EHotPointSirene::Eteinte);
	// les deux sirènes du pack de police IA (Cue_PoliceSiren_01 / _02 avec leurs atténuations), jouées en boucle par un composant audio
	{
		const EHotPointSirene Voulu = (Sirene == EHotPointSirene::MotifA || Sirene == EHotPointSirene::MotifB) && Distance < R.SirenePorteeM ? Sirene : EHotPointSirene::Eteinte;
		if (Voulu != MotifJoue)
		{
			if (AudioMotif)
			{
				AudioMotif->Stop();
				AudioMotif = nullptr;
			}
			MotifJoue = Voulu;
			if (Voulu != EHotPointSirene::Eteinte)
			{
				const TCHAR* Chemin = Voulu == EHotPointSirene::MotifA ? TEXT("/Game/PoliceAI/Audio/Siren/Cue_PoliceSiren_01.Cue_PoliceSiren_01")
					: TEXT("/Game/PoliceAI/Audio/Siren/Cue_PoliceSiren_02.Cue_PoliceSiren_02");
				if (USoundBase* Son = LoadObject<USoundBase>(nullptr, Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet))
				{
					AudioMotif = UGameplayStatics::SpawnSoundAttached(Son, V.GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
						true, HotPointSonPrive::Db(R.SireneGainDb), 1.f, 0.f, nullptr, nullptr, true);
				}
			}
		}
	}
	Signal(SignalSirene, true, R.SirenePorteeM, Sirene != EHotPointSirene::Eteinte || (SignalSirene && SignalSirene->GetNiveau() > 1e-4f));
}

// ============================================================================================================
// Hors du jeu (essais, écoute)
// ============================================================================================================

TArray<float> UHotPointSonVoiture::CalculerHorsJeu(int32 Cylindres, float RalentiRpm, float LimiteRpm, int32 TauxHz, float DureeS,
	TFunctionRef<void(float TempsS, float& Regime, float& Charge, float& Crissement, float& VitesseKmh, bool& bMoteur)> Etat)
{
	const TSharedRef<FHotPointSonParametres, ESPMode::ThreadSafe> P = MakeShared<FHotPointSonParametres, ESPMode::ThreadSafe>();
	P->Cylindres.store(FMath::Clamp(Cylindres, 2, 12));
	P->RalentiRpm.store(FMath::Max(RalentiRpm, 300.f));
	P->LimiteRpm.store(FMath::Max(LimiteRpm, 2000.f));
	HotPointSonPrive::FHotPointGenerateurSon Generateur(static_cast<float>(TauxHz), P);
	TArray<float> Sortie;
	Sortie.SetNumZeroed(FMath::Max(FMath::RoundToInt(DureeS * TauxHz), 0));
	// par paquets de 256 échantillons, comme sur le fil du son (l'état change entre deux paquets)
	constexpr int32 Paquet = 256;
	for (int32 Debut = 0; Debut < Sortie.Num(); Debut += Paquet)
	{
		float Regime = RalentiRpm, Charge = 0.f, Crissement = 0.f, VitesseKmh = 0.f;
		bool bMoteur = true;
		Etat(static_cast<float>(Debut) / TauxHz, Regime, Charge, Crissement, VitesseKmh, bMoteur);
		P->Regime.store(Regime);
		P->Charge.store(Charge);
		P->Crissement.store(Crissement);
		P->VitesseKmh.store(VitesseKmh);
		P->MoteurAllume.store(bMoteur ? 1.f : 0.f);
		Generateur.OnGenerateAudio(Sortie.GetData() + Debut, FMath::Min(Paquet, Sortie.Num() - Debut));
	}
	return Sortie;
}

TArray<float> UHotPointSonVoiture::RendreHorsJeu(const FString& NomVoiture, int32 TauxHz, float DureeS,
	TFunctionRef<void(float TempsS, FHotPointEtatSonVoiture& Etat, TArray<FHotPointEvenementSon>& Evenements)> Scenario, int32* VoixMax,
	TArray<float>* EcartsTransposition)
{
	TArray<float> Sortie;
	const FHotPointLigneSonVoiture* L = FHotPointTablesSonVoiture::Ligne(NomVoiture);
	FHotPointLigneSonVoiture Ligne;
	if (L)
	{
		Ligne = *L;
	}
	else
	{
		Ligne.Nom = FName(*NomVoiture);
		Ligne.Banque = NomVoiture;
	}
	const FHotPointBanqueSonPtr B = FHotPointBanquesSon::LireTout(Ligne.Banque);
	const FHotPointBanqueSonPtr C = FHotPointBanquesSon::LireTout(TEXT("Commun"));
	if (!B.IsValid() || !C.IsValid())
	{
		return Sortie;
	}
	FHotPointMixeurSonVoiture M(static_cast<float>(TauxHz), B, C, FHotPointTablesSonVoiture::Reglages(), Ligne, GetTypeHash(Ligne.Nom) | 1u);
	Sortie.SetNumZeroed(FMath::Max(FMath::RoundToInt(DureeS * TauxHz), 0));
	constexpr int32 Paquet = 512;
	FHotPointEtatSonVoiture Etat;
	TArray<FHotPointEvenementSon> Evenements;
	for (int32 Debut = 0; Debut < Sortie.Num(); Debut += Paquet)
	{
		Evenements.Reset();
		Scenario(static_cast<float>(Debut) / TauxHz, Etat, Evenements);
		M.DefinirEtat(Etat);
		for (const FHotPointEvenementSon& Ev : Evenements)
		{
			M.Pousser(Ev);
		}
		M.Rendre(Sortie.GetData() + Debut, FMath::Min(Paquet, Sortie.Num() - Debut));
		if (VoixMax)
		{
			*VoixMax = FMath::Max(*VoixMax, M.GetVoixActives());
		}
		if (EcartsTransposition)
		{
			EcartsTransposition->Add(M.GetEcartTransposition());
		}
	}
	return Sortie;
}

// ============================================================================================================
// Le klaxon et la sirène : leur son
// ============================================================================================================

namespace HotPointSignalPrive
{
	class FGenerateurSignal final : public ISoundGenerator
	{
	public:
		FGenerateurSignal(float InTaux, TSharedRef<FHotPointSignalParametres, ESPMode::ThreadSafe> InP, FHotPointBanqueSonPtr InCommun,
			const FHotPointReglagesSonVoiture& InR, bool bInSirene)
			: Taux(FMath::Max(InTaux, 8000.f)), P(InP), Commun(InCommun), R(InR), bSirene(bInSirene)
		{
		}

		virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override { return 512; }

		virtual int32 OnGenerateAudio(float* Sortie, int32 N) override
		{
			const bool bK = P->bKlaxon.load(std::memory_order_relaxed);
			const int32 S = P->Sirene.load(std::memory_order_relaxed);
			// borné comme celui du moteur : l'oreille qui saute d'un coup (réapparition, changement de caméra) donnait une vitesse énorme, un
			// rapport négatif, et la lecture partait avant le début du son : plantage (25/12)
			const float Voulu = P->Doppler.load(std::memory_order_relaxed);
			const float Max = FMath::Max(R.DopplerMax, 1.f);
			Doppler += ((FMath::IsFinite(Voulu) ? FMath::Clamp(Voulu, 1.f / Max, Max) : 1.f) - Doppler) * 0.2f;
			FMemory::Memzero(Sortie, sizeof(float) * N);
			if (bSirene)
			{
				RendreSirene(Sortie, N, S, bK && S > 0);
			}
			else
			{
				RendreKlaxon(Sortie, N, bK && S == 0);
			}
			double Energie = 0.0;
			for (int32 J = 0; J < N; ++J)
			{
				Energie += Sortie[J] * Sortie[J];
			}
			P->Echantillons.fetch_add(N, std::memory_order_relaxed);
			P->Niveau.store(static_cast<float>(FMath::Sqrt(Energie / FMath::Max(N, 1))), std::memory_order_relaxed);
			return N;
		}

		/** Un segment de la banque commune (nul s'il manque) */
		const FHotPointSegmentSon* Seg(const TCHAR* Genre) const
		{
			if (!Commun.IsValid())
			{
				return nullptr;
			}
			const TArray<int32>& T = Commun->Genre(FName(Genre));
			return T.Num() ? &Commun->Segments[T[0]] : nullptr;
		}

		static float Lire(const FHotPointSegmentSon& S, double Pos)
		{
			const int32 Nb = S.Echantillons.Num();
			const int32 I = static_cast<int32>(Pos) % Nb;
			const float F = static_cast<float>(Pos - FMath::FloorToDouble(Pos));
			return (S.Echantillons[I] + (S.Echantillons[(I + 1) % Nb] - S.Echantillons[I]) * F) * (1.f / 32768.f);
		}

		void RendreKlaxon(float* Sortie, int32 N, bool bTenu)
		{
			static const TCHAR* Debuts[3] = { TEXT("KLAXON_DEBUT_A"), TEXT("KLAXON_DEBUT_B"), TEXT("KLAXON_DEBUT_C") };
			static const TCHAR* Boucles[3] = { TEXT("KLAXON_BOUCLE_A"), TEXT("KLAXON_BOUCLE_B"), TEXT("KLAXON_BOUCLE_C") };
			const int32 Type = FMath::Clamp(P->TypeKlaxon.load(std::memory_order_relaxed), 0, 2);
			const FHotPointSegmentSon* Debut = Seg(Debuts[Type]);
			const FHotPointSegmentSon* Boucle = Seg(Boucles[Type]);
			if (!Boucle)
			{
				return;
			}
			if (bTenu && Etape == 0)
			{
				Etape = Debut ? 1 : 2;
				Pos = 0.0;
			}
			const float G = HotPointSonPrive::Db(R.KlaxonGainDb);
			const float Pas = Doppler * Commun->Taux / Taux;
			const float KMonte = 1.f - FMath::Exp(-1.f / (0.003f * Taux));
			const float KDescend = 1.f - FMath::Exp(-1.f / (0.04f * Taux));
			for (int32 J = 0; J < N && Etape > 0; ++J)
			{
				Gain += ((bTenu ? 1.f : 0.f) - Gain) * (bTenu ? KMonte : KDescend);
				if (Etape == 1)
				{
					Sortie[J] = G * Gain * Lire(*Debut, Pos);
					Pos += Pas;
					if (Pos >= Debut->Echantillons.Num() - 1)
					{
						Etape = 2;
						Pos = 0.0;
					}
				}
				else
				{
					Sortie[J] = G * Gain * Lire(*Boucle, Pos);
					Pos = FMath::Fmod(Pos + Pas, static_cast<double>(Boucle->Echantillons.Num()));
				}
				if (!bTenu && Gain < 1e-4f)
				{
					Etape = 0;
					Gain = 0.f;
				}
			}
		}

		/** Une onde carrée sans repliement (harmoniques impaires jusqu'à 9 kHz), comme le haut-parleur d'une sirène électronique */
		float Carree(double Phase, float F) const
		{
			const int32 Max = FMath::Clamp(static_cast<int32>(9000.f / FMath::Max(F, 50.f)), 1, 41);
			float Somme = 0.f;
			for (int32 K = 1; K <= Max; K += 2)
			{
				Somme += FMath::Sin(2.0 * PI * K * Phase) / K * FMath::Pow(0.92f, (K - 1) / 2);
			}
			// un peu d'harmonique paire (le pavillon n'est pas parfait)
			return 0.7f * Somme + 0.06f * FMath::Sin(4.0 * PI * Phase);
		}

		void RendreSirene(float* Sortie, int32 N, int32 Mode, bool bYelp)
		{
			const float G = HotPointSonPrive::Db(R.SireneGainDb);
			const float KGain = 1.f - FMath::Exp(-1.f / (0.02f * Taux));
			const float KGlisse = 1.f - FMath::Exp(-1.f / (0.012f * Taux));
			const FHotPointSegmentSon* Debut = Seg(TEXT("SIRENE_DEBUT"));
			const FHotPointSegmentSon* Boucle = Seg(TEXT("SIRENE_BOUCLE"));
			for (int32 J = 0; J < N; ++J)
			{
				Temps += 1.0 / Taux;
				float Synth = 0.f;
				// le deux-tons (et le yelp quand on klaxonne sirène allumée)
				const bool bSynth = bYelp || Mode == 1;
				GainSynth += ((bSynth ? 1.f : 0.f) - GainSynth) * KGain;
				if (GainSynth > 1e-4f)
				{
					float Vise;
					if (bYelp)
					{
						const double Cycle = FMath::Frac(Temps * R.YelpCyclesParS);
						const float Tri = static_cast<float>(Cycle < 0.5 ? Cycle * 2.0 : 2.0 - Cycle * 2.0);
						Vise = R.YelpBasHz + (R.YelpHautHz - R.YelpBasHz) * Tri;
					}
					else
					{
						const double Periode = 60.0 / FMath::Max(R.SireneCyclesParMin, 1.f);
						Vise = FMath::Frac(Temps / Periode) < 0.5 ? R.SireneTon1Hz : R.SireneTon2Hz;
					}
					Frequence += (Vise - Frequence) * KGlisse;
					PhaseOsc += Frequence * Doppler / Taux;
					PhaseOsc -= FMath::FloorToDouble(PhaseOsc);
					Synth = 0.33f * GainSynth * Carree(PhaseOsc, Frequence * Doppler);
				}
				// le hurlement du pack : le départ, puis la boucle ; arrêté : il ralentit (sirène mécanique) en 1,6 s
				float Meca = 0.f;
				if (Boucle)
				{
					if (Mode == 2 && !bYelp)
					{
						if (EtapeMeca == 0 || Ralentit > 0.f)
						{
							EtapeMeca = Debut ? 1 : 2;
							PosMeca = 0.0;
							Ralentit = 0.f;
						}
					}
					else if (EtapeMeca > 0 && Ralentit <= 0.f)
					{
						Ralentit = 1e-6f;
					}
					if (EtapeMeca > 0)
					{
						float Vitesse = 1.f;
						float GainM = 1.f;
						if (Ralentit > 0.f)
						{
							Ralentit += 1.f / (1.6f * Taux);
							Vitesse = FMath::Max(1.f - 0.65f * Ralentit, 0.3f);
							GainM = FMath::Max(1.f - Ralentit, 0.f);
							if (Ralentit >= 1.f)
							{
								EtapeMeca = 0;
								Ralentit = 0.f;
							}
						}
						const FHotPointSegmentSon& S = EtapeMeca == 1 ? *Debut : *Boucle;
						Meca = GainM * Lire(S, PosMeca);
						PosMeca += Vitesse * Doppler * Commun->Taux / Taux;
						if (PosMeca >= S.Echantillons.Num() - 1)
						{
							PosMeca = EtapeMeca == 1 ? 0.0 : FMath::Fmod(PosMeca, static_cast<double>(S.Echantillons.Num()));
							EtapeMeca = 2;
						}
					}
				}
				Sortie[J] = G * (Synth + Meca);
			}
		}

	private:
		const float Taux;
		TSharedRef<FHotPointSignalParametres, ESPMode::ThreadSafe> P;
		FHotPointBanqueSonPtr Commun;
		FHotPointReglagesSonVoiture R;
		const bool bSirene;
		float Doppler = 1.f;
		int32 Etape = 0;
		double Pos = 0.0;
		float Gain = 0.f;
		double Temps = 0.0;
		double PhaseOsc = 0.0;
		float Frequence = 435.f;
		float GainSynth = 0.f;
		int32 EtapeMeca = 0;
		double PosMeca = 0.0;
		float Ralentit = 0.f;
	};
}

UHotPointSonSignal::UHotPointSonSignal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, P(MakeShared<FHotPointSignalParametres, ESPMode::ThreadSafe>())
{
	NumChannels = 1;
	PreferredBufferLength = 512;
	bAutoActivate = false;
}

void UHotPointSonSignal::Preparer(bool bSirene, FHotPointBanqueSonPtr InCommun, const FHotPointReglagesSonVoiture& InReglages, float PorteeM, int32 TypeKlaxon)
{
	bEstSirene = bSirene;
	Commun = InCommun;
	Reglages = InReglages;
	P->TypeKlaxon.store(TypeKlaxon, std::memory_order_relaxed);
	HotPointSonPrive::Attenuation(*this, PorteeM, bSirene);
}

void UHotPointSonSignal::Definir(bool bKlaxonTenu, EHotPointSirene Sirene, float Doppler)
{
	P->bKlaxon.store(bKlaxonTenu, std::memory_order_relaxed);
	P->Sirene.store(static_cast<int32>(Sirene), std::memory_order_relaxed);
	P->Doppler.store(Doppler, std::memory_order_relaxed);
}

ISoundGeneratorPtr UHotPointSonSignal::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	return MakeShared<HotPointSignalPrive::FGenerateurSignal, ESPMode::ThreadSafe>(InParams.SampleRate, P, Commun, Reglages, bEstSirene);
}

TArray<float> UHotPointSonSignal::RendreHorsJeu(bool bSirene, FHotPointBanqueSonPtr InCommun, const FHotPointReglagesSonVoiture& InReglages,
	int32 TypeKlaxon, int32 TauxHz, float DureeS, TFunctionRef<void(float TempsS, bool& bKlaxon, EHotPointSirene& Sirene)> Etat, float Doppler)
{
	const TSharedRef<FHotPointSignalParametres, ESPMode::ThreadSafe> Params = MakeShared<FHotPointSignalParametres, ESPMode::ThreadSafe>();
	Params->TypeKlaxon.store(TypeKlaxon);
	Params->Doppler.store(Doppler);
	HotPointSignalPrive::FGenerateurSignal G(static_cast<float>(TauxHz), Params, InCommun, InReglages, bSirene);
	TArray<float> Sortie;
	Sortie.SetNumZeroed(FMath::Max(FMath::RoundToInt(DureeS * TauxHz), 0));
	constexpr int32 Paquet = 512;
	for (int32 Debut = 0; Debut < Sortie.Num(); Debut += Paquet)
	{
		bool bK = false;
		EHotPointSirene S = EHotPointSirene::Eteinte;
		Etat(static_cast<float>(Debut) / TauxHz, bK, S);
		Params->bKlaxon.store(bK);
		Params->Sirene.store(static_cast<int32>(S));
		G.OnGenerateAudio(Sortie.GetData() + Debut, FMath::Min(Paquet, Sortie.Num() - Debut));
	}
	return Sortie;
}
