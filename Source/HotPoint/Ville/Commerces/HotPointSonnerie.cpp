// La sonnerie d'alarme d'un lieu : voir HotPointSonnerie.h

#include "Ville/Commerces/HotPointSonnerie.h"

#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Sound/SoundGenerator.h"

namespace HotPointSonneriePrive
{
	/** Le générateur : chaque coup de marteau relance une enveloppe ; les partiels tournent en continu (le timbre vibre) */
	class FGenerateur final : public ISoundGenerator
	{
	public:
		FGenerateur(int32 InTaux, TSharedRef<FHotPointSonnerieParametres, ESPMode::ThreadSafe> InP)
			: Taux(FMath::Max(8000, InTaux)), P(MoveTemp(InP))
		{
		}

		virtual int32 GetDesiredNumSamplesToRenderPerCallback() const override { return 512; }

		virtual int32 OnGenerateAudio(float* Sortie, int32 NumSamples) override
		{
			const bool bSonne = P->bSonne.load(std::memory_order_relaxed);
			const float Volume = P->Volume.load(std::memory_order_relaxed);
			for (int32 I = 0; I < NumSamples; ++I)
			{
				Sortie[I] = Echantillon(bSonne) * Volume;
			}
			P->Echantillons.fetch_add(NumSamples, std::memory_order_relaxed);
			return NumSamples;
		}

		/** Un échantillon (public pour le rendu hors du jeu) */
		float Echantillon(bool bSonne)
		{
			const float Dt = 1.f / static_cast<float>(Taux);
			// le marteau : 21 coups par seconde (bobine sur le secteur, demi-onde), un peu irrégulier
			TempsCoup += Dt;
			if (bSonne && TempsCoup >= ProchainCoup)
			{
				TempsCoup = 0.f;
				ProchainCoup = 1.f / 21.f * (0.94f + 0.12f * Hasard.FRand());
				Enveloppe = FMath::Min(1.f, Enveloppe + 0.85f);
			}
			// les partiels du timbre (fondamental ~1 150 Hz)
			static constexpr float Rapports[4] = { 1.f, 2.76f, 5.40f, 8.93f };
			static constexpr float Niveaux[4] = { 1.f, 0.55f, 0.30f, 0.12f };
			static constexpr float Fondamental = 1150.f;
			float Somme = 0.f;
			for (int32 K = 0; K < 4; ++K)
			{
				Phases[K] += 2.f * UE_PI * Fondamental * Rapports[K] * Dt;
				if (Phases[K] > 2.f * UE_PI)
				{
					Phases[K] -= 2.f * UE_PI;
				}
				Somme += Niveaux[K] * FMath::Sin(Phases[K]);
			}
			// le claquement du marteau (bruit bref) donne l'attaque métallique
			const float Claquement = (TempsCoup < 0.002f && bSonne) ? (Hasard.FRand() * 2.f - 1.f) * 0.35f : 0.f;
			// l'extinction du timbre : ~40 ms
			Enveloppe *= FMath::Exp(-Dt / 0.040f);
			// une coupure douce quand la sonnerie s'arrête (pas de clic)
			return FMath::Clamp((Somme * 0.42f + Claquement) * Enveloppe, -1.f, 1.f);
		}

	private:
		int32 Taux;
		TSharedRef<FHotPointSonnerieParametres, ESPMode::ThreadSafe> P;
		FRandomStream Hasard{ 1789 };
		float Phases[4] = { 0.f, 0.f, 0.f, 0.f };
		float TempsCoup = 0.f;
		float ProchainCoup = 1.f / 21.f;
		float Enveloppe = 0.f;
	};
}

UHotPointSonnerie::UHotPointSonnerie(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, P(MakeShared<FHotPointSonnerieParametres, ESPMode::ThreadSafe>())
{
	NumChannels = 1;
	PreferredBufferLength = 512;
	bAutoActivate = false;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.05f;

	// un son dans le monde : atténué jusqu'à la portée (Engine/Attenuation.h l.87 et l.95 ; SynthComponent.h l.219, l.245)
	bAllowSpatialization = true;
	bOverrideAttenuation = true;
	AttenuationOverrides.bAttenuate = true;
	AttenuationOverrides.bSpatialize = true;
	AttenuationOverrides.AttenuationShapeExtents = FVector(500.f, 0.f, 0.f);
	AttenuationOverrides.FalloffDistance = 9500.f;
}

void UHotPointSonnerie::Definir(bool bSonne, float PorteeM)
{
	const UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (PorteeM > 0.f && !FMath::IsNearlyEqual(PorteeM, PorteeActuelleM))
	{
		PorteeActuelleM = PorteeM;
		AttenuationOverrides.FalloffDistance = FMath::Max(100.f, PorteeM * 100.f - AttenuationOverrides.AttenuationShapeExtents.X);
	}
	if (bSonne == bSonneDemande)
	{
		return;
	}
	bSonneDemande = bSonne;
	P->bSonne.store(bSonne, std::memory_order_relaxed);
	// la lampe rouge : sans ombre (règle C11 des intérieurs : aucune lumière à ombre ajoutée), créée à la première alarme
	if (bSonne && !Lampe && GetOwner())
	{
		Lampe = NewObject<UPointLightComponent>(GetOwner());
		Lampe->SetupAttachment(this);
		Lampe->SetLightColor(FLinearColor(1.f, 0.05f, 0.02f));
		Lampe->SetIntensity(0.f);
		Lampe->SetAttenuationRadius(900.f);
		Lampe->SetCastShadows(false);
		Lampe->RegisterComponent();
	}
	if (bSonne)
	{
		if (!IsPlaying())
		{
			Start();
		}
		SetComponentTickEnabled(true);
	}
	else
	{
		// le générateur s'éteint de lui-même (enveloppe) ; on l'arrête au tick suivant, une fois la cloche tue
		if (Lampe)
		{
			Lampe->SetIntensity(0.f);
		}
	}
}

void UHotPointSonnerie::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bSonneDemande)
	{
		Phase = 0.f;
		if (IsPlaying())
		{
			Stop();
		}
		SetComponentTickEnabled(false);
		return;
	}
	// la lampe : 2 éclats par seconde (gyrophare d'alarme)
	Phase = FMath::Fmod(Phase + DeltaTime * 2.f, 1.f);
	if (Lampe)
	{
		Lampe->SetIntensity(Phase < 0.5f ? 9000.f : 0.f);
	}
}

ISoundGeneratorPtr UHotPointSonnerie::CreateSoundGenerator(const FSoundGeneratorInitParams& InParams)
{
	return MakeShared<HotPointSonneriePrive::FGenerateur, ESPMode::ThreadSafe>(InParams.SampleRate, P);
}

TArray<float> UHotPointSonnerie::RendreHorsJeu(int32 TauxHz, float DureeS)
{
	TSharedRef<FHotPointSonnerieParametres, ESPMode::ThreadSafe> Parametres = MakeShared<FHotPointSonnerieParametres, ESPMode::ThreadSafe>();
	Parametres->bSonne.store(true);
	HotPointSonneriePrive::FGenerateur Generateur(TauxHz, Parametres);
	TArray<float> Sortie;
	const int32 N = FMath::Max(0, FMath::RoundToInt(TauxHz * DureeS));
	Sortie.SetNumZeroed(N);
	Generateur.OnGenerateAudio(Sortie.GetData(), N);
	return Sortie;
}
