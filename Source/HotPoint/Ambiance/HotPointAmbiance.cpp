// Le son de la ville (S12) : voir HotPointAmbiance.h et la fiche TASKS/TS-ambiances.md.
//
// Fonctions du moteur (UE 5.8, en-têtes vérifiés) :
//   UGameplayStatics::CreateSound2D, SpawnSoundAtLocation, ActivateReverbEffect, DeactivateReverbEffect
//     (Engine/Classes/Kismet/GameplayStatics.h l.715, l.754, l.1002, l.1010) ; l'écho passe par la réverbération principale du
//     mélangeur (AudioMixer/Private/AudioMixerEffectsManager.cpp l.17, Engine/Private/AudioDevice.cpp l.4058) ;
//   UReverbEffect : champs EAX (Engine/Classes/Sound/ReverbEffect.h l.10-80), mêmes valeurs que les préréglages d'OpenAL
//     (efx-presets.h) ; envoi vers l'écho actif par défaut sur les sons 3D (Engine/Private/SoundAttenuation.cpp l.23, l.73-74) ;
//   UAudioComponent::SetVolumeMultiplier, SetLowPassFilterEnabled/Frequency, Priority (Components/AudioComponent.h l.626,
//     l.702, l.715, l.236, l.345) ; FSoundAttenuationSettings (Sound/SoundAttenuation.h l.148-353, Engine/Attenuation.h l.64-95).

#include "Ambiance/HotPointAmbiance.h"

#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/SkyLight.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "VilleNeuve/HotPointCiel.h"

DEFINE_LOG_CATEGORY(LogHotPointAmbiance);

// (pas de « using namespace » global : les fichiers sont compilés par lots, voir la fiche §11)

float UHotPointAmbiance::VolumeConsole = 0.f;
static int32 GAmbianceActive = 1;
static FAutoConsoleVariableRef CVarAmbianceVolume(TEXT("HotPoint.Ambiance.Volume"), UHotPointAmbiance::VolumeConsole,
	TEXT("Volume des ambiances de la ville, en dB (0 : celui de Data/Ambiances_Reglages.csv)"));
static FAutoConsoleVariableRef CVarAmbianceActive(TEXT("HotPoint.Ambiance.Actif"), GAmbianceActive,
	TEXT("1 : ambiances de la ville ; 0 : silence (fondu)"));

static const FName EchoTag(TEXT("HotPointAmbiance"));

namespace HotPointAmbiancePrive
{
	FString LireFichier(const FString& Chemin)
	{
		FString T;
		FFileHelper::LoadFileToString(T, *Chemin);
		return T;
	}

	float Db(float V) { return FMath::Pow(10.f, V / 20.f); }

	bool EstVivant(const UAudioComponent* C) { return IsValid(C) && C->IsPlaying(); }
}

UHotPointAmbiance* UHotPointAmbiance::Get(const UObject* Contexte)
{
	const UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointAmbiance>() : nullptr;
}

void UHotPointAmbiance::SignalerBruitFort(const UObject* Contexte, const FVector& Lieu, float Force)
{
	if (UHotPointAmbiance* A = Get(Contexte); A && A->bActif)
	{
		A->Bruits.RemoveAll([A](const FBruit& B) { return A->Horloge - B.Quand > A->Reglages.ReactionDureeS; });
		A->Bruits.Add({ Lieu, A->Horloge, FMath::Clamp(Force, 0.1f, 4.f) });
	}
}

bool UHotPointAmbiance::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->WorldType == EWorldType::Game || W->WorldType == EWorldType::PIE) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UHotPointAmbiance::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointAmbiance, STATGROUP_Tickables);
}

void UHotPointAmbiance::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;                              // personne n'écoute sur un serveur dédié
	}
	const HotPointAmbiance::FReglages R = HotPointAmbiance::LireReglages(HotPointAmbiancePrive::LireFichier(FPaths::ProjectDir() / TEXT("Data/Ambiances_Reglages.csv")));
	const FString NomCarte = UWorld::RemovePIEPrefix(FPackageName::GetShortName(InWorld.GetOutermost()->GetName()));
	if (R.Cartes.Contains(NomCarte) && !Activer())
	{
		UE_LOG(LogHotPointAmbiance, Error, TEXT("Ambiances : %s"), *Erreur);
	}
}

void UHotPointAmbiance::Deinitialize()
{
	Desactiver();
	Super::Deinitialize();
}

bool UHotPointAmbiance::Activer(const FString& DossierData)
{
	Desactiver();
	Erreur.Reset();
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_DedicatedServer)
	{
		Erreur = TEXT("pas de monde, ou serveur dédié");
		return false;
	}
	const FString Dossier = DossierData.IsEmpty() ? FPaths::ProjectDir() / TEXT("Data") : DossierData;
	Reglages = HotPointAmbiance::LireReglages(HotPointAmbiancePrive::LireFichier(Dossier / TEXT("Ambiances_Reglages.csv")));
	Couches = HotPointAmbiance::LireCouches(HotPointAmbiancePrive::LireFichier(Dossier / TEXT("Ambiances.csv")), Erreur);
	if (Couches.Num() == 0)
	{
		Erreur += TEXT("Ambiances.csv vide ou introuvable");
		return false;
	}
	Echos.Reset();
	for (const HotPointAmbiance::FEcho& E : HotPointAmbiance::LireEchos(HotPointAmbiancePrive::LireFichier(Dossier / TEXT("Ambiances_Echo.csv"))))
	{
		Echos.Add(E.Nom, E);
		if (!E.bAucun)
		{
			UReverbEffect* R = NewObject<UReverbEffect>(this);
			R->Density = E.Densite;
			R->Diffusion = E.Diffusion;
			R->Gain = E.Gain;
			R->GainHF = E.GainAigus;
			R->DecayTime = E.Declin;
			R->DecayHFRatio = E.DeclinAigus;
			R->ReflectionsGain = E.Reflexions;
			R->ReflectionsDelay = E.RetardReflexions;
			R->LateGain = E.Queue;
			R->LateDelay = E.RetardQueue;
			R->AirAbsorptionGainHF = E.AbsorptionAir;
			Effets.Add(E.Nom, R);
		}
	}
	Interieurs.Reset();
	for (const HotPointAmbiance::FInterieur& I : HotPointAmbiance::LireInterieurs(HotPointAmbiancePrive::LireFichier(Dossier / TEXT("Ambiances_Interieurs.csv"))))
	{
		Interieurs.Add(I.Usage, I);
	}
	DossiersSons.Reset();
	Sonies.Reset();
	HotPointAmbiance::LireSons(HotPointAmbiancePrive::LireFichier(Dossier / TEXT("Ambiances_Sons.csv")), DossiersSons, Sonies);
	FString ErreurCarte;
	if (!HotPointAmbiance::LireCarte(Dossier / TEXT("VilleNeuve"), Carte, ErreurCarte))
	{
		Erreur += ErreurCarte;
		return false;
	}
	Hasard.Initialize(static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff));
	Horloge = 0.0;
	ProchaineRechercheCiel = 0.0;
	TrouverCiel();
	PreparerCouches();
	bActif = true;
	UE_LOG(LogHotPointAmbiance, Log, TEXT("Ambiances : %d couches, %d échos, %d quartiers, %d bâtiments%s"), Couches.Num(),
		Echos.Num(), Carte.Quartiers.Num(), Carte.Batiments.Num(), Erreur.IsEmpty() ? TEXT("") : *(TEXT(" ; ") + Erreur));
	return true;
}

void UHotPointAmbiance::Desactiver()
{
	for (FHotPointCoucheVivante& V : Vivantes)
	{
		if (IsValid(V.Composant)) { V.Composant->Stop(); V.Composant->DestroyComponent(); }
		for (UAudioComponent* P : V.Ponctuels) { if (IsValid(P)) { P->Stop(); } }
	}
	Vivantes.Reset();
	if (bActif && GetWorld() && !EchoActuel.IsNone())
	{
		UGameplayStatics::DeactivateReverbEffect(GetWorld(), EchoTag);
	}
	if (Chargement.IsValid())
	{
		Chargement->CancelHandle();
		Chargement.Reset();
	}
	EchoActuel = NAME_None;
	EchoCandidat = NAME_None;
	Tonnerres.Reset();
	Bruits.Reset();
	HeureCloche = -1;
	CoupsRestants = 0;
	Etat = HotPointAmbiance::FEtat();
	Ciel.Reset();
	bActif = false;
}

void UHotPointAmbiance::TrouverCiel()
{
	if (UWorld* Monde = GetWorld())
	{
		for (TActorIterator<AHotPointCiel> It(Monde); It; ++It) { Ciel = *It; break; }
	}
}

FString UHotPointAmbiance::CheminDuSon(const FString& Nom) const
{
	if (Nom.StartsWith(TEXT("/")))
	{
		return Nom.Contains(TEXT(".")) ? Nom : Nom + TEXT(".") + FPaths::GetBaseFilename(Nom);
	}
	const FString* Dossier = DossiersSons.Find(FName(*Nom));
	const FString Base = Reglages.DossierSons / (Dossier ? *Dossier : FString());
	return Base / Nom + TEXT(".") + Nom;
}

void UHotPointAmbiance::PreparerCouches()
{
	Vivantes.Reset();
	TArray<FSoftObjectPath> Tous;
	for (int32 i = 0; i < Couches.Num(); ++i)
	{
		const HotPointAmbiance::FCouche& C = Couches[i];
		FHotPointCoucheVivante& V = Vivantes.AddDefaulted_GetRef();
		V.Index = i;
		TArray<FString> Noms;
		for (const FString& S : C.Sons)
		{
			if (S.EndsWith(TEXT("*")))
			{
				const FString Prefixe = S.LeftChop(1);
				TArray<FString> Trouves;
				for (const TPair<FName, FString>& KV : DossiersSons)
				{
					if (KV.Key.ToString().StartsWith(Prefixe)) { Trouves.Add(KV.Key.ToString()); }
				}
				Trouves.Sort();
				Noms.Append(Trouves);
			}
			else
			{
				Noms.Add(S);
			}
		}
		for (const FString& N : Noms)
		{
			V.Chemins.Add(FSoftObjectPath(CheminDuSon(N)));
			const float* L = Sonies.Find(FName(*N));
			V.Corrections.Add(L ? HotPointAmbiancePrive::Db(FMath::Clamp(Reglages.CibleLufs - *L, -12.f, 12.f)) : 1.f);
		}
		Tous.Append(V.Chemins);
		V.Prochain = Hasard.FRandRange(0.f, C.IntervalleMaxS);
		if (C.Genre != HotPointAmbiance::EGenre::Lit && C.Genre != HotPointAmbiance::EGenre::Tonnerre)
		{
			const float Plein = C.Genre == HotPointAmbiance::EGenre::Ponctuel ? FMath::Max(5.f, C.DistanceMinM * 0.25f) : C.DistanceMinM;
			const float Loin = C.Genre == HotPointAmbiance::EGenre::Ponctuel ? C.DistanceMaxM * 1.6f : C.DistanceMaxM;
			V.Attenuation = FaireAttenuation(Plein, Loin, C.Genre == HotPointAmbiance::EGenre::Point ? 4000.f : 2500.f,
				C.Genre == HotPointAmbiance::EGenre::Point ? 800.f : 200.f);
		}
	}
	if (Tous.Num() > 0)
	{
		Chargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(Tous, FStreamableDelegateWithHandle(), FStreamableManager::AsyncLoadHighPriority);
	}
}

void UHotPointAmbiance::AttendreChargement()
{
	if (Chargement.IsValid())
	{
		Chargement->WaitUntilComplete(30.f);
	}
}

USoundAttenuation* UHotPointAmbiance::FaireAttenuation(float PleinM, float MaxM, float AiguesLoinHz, float EtalementCm)
{
	USoundAttenuation* Att = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& A = Att->Attenuation;
	A.bAttenuate = true;
	A.bSpatialize = true;
	A.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	A.AttenuationShape = EAttenuationShape::Sphere;
	A.AttenuationShapeExtents = FVector(PleinM * 100.f, 0.f, 0.f);
	A.FalloffDistance = FMath::Max(100.f, (MaxM - PleinM) * 100.f);
	A.dBAttenuationAtMax = -60.f;
	A.bAttenuateWithLPF = true;                 // l'air mange les aigus avec la distance
	A.LPFRadiusMin = PleinM * 100.f;
	A.LPFRadiusMax = MaxM * 100.f;
	A.LPFFrequencyAtMin = 20000.f;
	A.LPFFrequencyAtMax = AiguesLoinHz;
	A.StereoSpread = EtalementCm;               // une source large (la mer, un stade) garde ses deux canaux
	A.NonSpatializedRadiusStart = PleinM * 100.f * 0.5f;
	A.NonSpatializedRadiusEnd = PleinM * 100.f * 0.2f;
	A.bEnableReverbSend = true;
	A.bEnableOcclusion = false;                 // les ambiances ne doivent pas tracer des rayons à chaque image (coût)
	return Att;
}

bool UHotPointAmbiance::TrouverEcoute(FVector& Lieu) const
{
	if (bEcouteForcee)
	{
		Lieu = Ecoute;
		return true;
	}
	UWorld* Monde = GetWorld();
	APlayerController* PC = (GEngine && Monde) ? GEngine->GetFirstLocalPlayerController(Monde) : nullptr;
	if (!PC)
	{
		return false;
	}
	FVector Devant, Droite;
	PC->GetAudioListenerPosition(Lieu, Devant, Droite);
	return true;
}

void UHotPointAmbiance::ForcerEcoute(const FVector& Lieu, bool bAucune)
{
	bEcouteForcee = !bAucune;
	Ecoute = Lieu;
}

void UHotPointAmbiance::ForcerTemps(float Heure, float Pluie, float Eclairs, float Nuages, float Brume, float Soleil)
{
	HeureForcee = Heure;
	TempsForce.Heure = Heure;
	TempsForce.Pluie = Pluie;
	TempsForce.Humidite = Pluie;
	TempsForce.Eclairs = Eclairs;
	TempsForce.Nuages = Nuages;
	TempsForce.Brume = Brume;
	TempsForce.Soleil = Soleil;
}

void UHotPointAmbiance::LireTemps(HotPointAmbiance::FEtat& E) const
{
	if (HeureForcee >= 0.f)
	{
		E.Heure = TempsForce.Heure;
		E.Pluie = TempsForce.Pluie;
		E.Humidite = TempsForce.Humidite;
		E.Eclairs = TempsForce.Eclairs;
		E.Nuages = TempsForce.Nuages;
		E.Brume = TempsForce.Brume;
		E.Soleil = TempsForce.Soleil;
		return;
	}
	if (const AHotPointCiel* C = Ciel.Get())
	{
		E.Heure = C->HeureActuelle();
		const FHotPointMeteo M = C->MeteoActuelle();
		E.Pluie = FMath::Clamp(M.Pluie, 0.f, 1.f);
		E.Humidite = FMath::Clamp(M.Humidite, 0.f, 1.f);
		E.Eclairs = FMath::Clamp(M.Eclairs, 0.f, 1.f);
		E.Nuages = FMath::Clamp((M.Nuages + 0.15f) / 0.95f, 0.f, 1.f);   // Meteo.csv : -0,15 (soleil) à 0,8 (orage)
		E.Brume = M.Brume;
		E.Soleil = M.Soleil;
		return;
	}
	E.Heure = 14.f;                              // sans ciel (autre carte) : un après-midi calme
	E.Pluie = E.Humidite = E.Eclairs = E.Nuages = E.Brume = 0.f;
	E.Soleil = 1.f;
}

void UHotPointAmbiance::Lire(HotPointAmbiance::FEtat& E, const FVector& Lieu, bool bTemps) const
{
	if (bTemps)
	{
		LireTemps(E);
	}
	HotPointAmbiance::PoidsZones(Carte, FVector2D(Lieu), Reglages.FonduZoneM * 100.f, E.Zones);
	bool bToit = false;
	E.Batiment = Carte.BatimentA(Lieu, bToit);
	E.bSurToit = bToit;
	E.Altitude = (E.Batiment && bToit) ? FMath::Max(0.f, (Lieu.Z - E.Batiment->ZBas) / 100.f - 1.7f) : 0.f;
	E.Toit = NAME_None;
	E.bDernierEtage = true;
	E.bCouvert = !E.Batiment && SondeHaut >= 0.f && SondeHaut < Reglages.CouvertHauteurM * 100.f;
	if (E.Batiment && !bToit)
	{
		const HotPointAmbiance::FInterieur* I = TrouverInterieur(*E.Batiment);
		E.Toit = I ? I->Toit : NAME_None;
		const float Etage = (E.Batiment->ZHaut - E.Batiment->ZBas) / FMath::Max(1, E.Batiment->Niveaux);
		E.bDernierEtage = Lieu.Z > E.Batiment->ZHaut - Etage - 50.f;
	}
}

const HotPointAmbiance::FInterieur* UHotPointAmbiance::TrouverInterieur(const HotPointAmbiance::FBatiment& B) const
{
	// l'usage d'abord (EGLISE, BAR, ENTREPOT…) ; pour un logement, le style dit si c'est une maison (VILLAS, VILLAGE, MAISON)
	const HotPointAmbiance::FInterieur* I = nullptr;
	if (B.Usage != FName(TEXT("LOGEMENT"))) { I = Interieurs.Find(B.Usage); }
	if (!I) { I = Interieurs.Find(B.Style); }
	if (!I) { I = Interieurs.Find(B.Usage); }
	if (!I) { I = Interieurs.Find(FName(TEXT("DEFAUT"))); }
	return I;
}

void UHotPointAmbiance::CalculerPour(const FVector& Lieu, HotPointAmbiance::FEtat& E) const
{
	Lire(E, Lieu, true);
	E.Reaction = FacteurReaction(Lieu);
	for (const HotPointAmbiance::FCouche& C : Couches)
	{
		volatile float G = HotPointAmbiance::GainCouche(C, E, Reglages);   // le travail d'une mise à jour, sans les sons
		(void)G;
	}
}

float UHotPointAmbiance::FacteurReaction(const FVector& Lieu) const
{
	float F = 1.f;
	for (const FBruit& B : Bruits)
	{
		const double Age = Horloge - B.Quand;
		if (Age >= 0.0 && Age < Reglages.ReactionDureeS
			&& FVector::Dist(Lieu, B.Lieu) < Reglages.ReactionRayonM * 100.f * B.Force)
		{
			const float T = static_cast<float>(Age / Reglages.ReactionDureeS);
			F = FMath::Min(F, FMath::Lerp(Reglages.ReactionGain, 1.f, T * T));
		}
	}
	return F;
}

float UHotPointAmbiance::FiltreDeLaCouche(const HotPointAmbiance::FCouche& C) const
{
	float F = C.PasseBasHz > 0.f ? C.PasseBasHz : 20000.f;
	const bool bDedans = Etat.Batiment != nullptr && !Etat.bSurToit;
	if (C.Lieu == HotPointAmbiance::ELieu::Dehors && bDedans)
	{
		F = FMath::Min(F, Reglages.InterieurPasseBasHz);    // la ville à travers les murs : sourde
	}
	if (C.Lieu != HotPointAmbiance::ELieu::Dedans && C.Genre == HotPointAmbiance::EGenre::Lit && Etat.Altitude > 3.f && C.Meteo != FName(TEXT("VENT")))
	{
		// sur un toit, la rue s'éloigne : ses aigus d'abord (Prototype : fondu selon la hauteur, coupe-haut sur le sol)
		const float H = FMath::Clamp(Etat.Altitude / FMath::Max(1.f, Reglages.AltitudeVentM), 0.f, 1.f);
		F = FMath::Min(F, FMath::Lerp(20000.f, Reglages.AltitudePasseBasHz, H));
	}
	return F;
}

FVector UHotPointAmbiance::SourcePlusProche(const HotPointAmbiance::FCouche& C, const FVector& Depuis, bool& bTrouve) const
{
	static const FName Cote(TEXT("COTE")), Port(TEXT("PORT")), Fleuve(TEXT("FLEUVE")), Barrage(TEXT("BARRAGE")),
		Autoroute(TEXT("AUTOROUTE")), Repere(TEXT("REPERE")), Batiment(TEXT("BATIMENT")), Marine(TEXT("MARINE"));
	bTrouve = false;
	if (C.Source == Cote || C.Source == Port)
	{
		if (Carte.Mer.Num() < 3) return Depuis;
		const FVector P = HotPointAmbiance::PointLePlusProcheBord(Carte.Mer, Depuis, Carte.ZMer + 300.f);
		// PORT : seulement le long des quais du port ; COTE : partout ailleurs (pas de vagues contre un quai)
		bool bQuai = false;
		for (const HotPointAmbiance::FQuartier& Q : Carte.Quartiers)
		{
			if (Q.Type == Port && HotPointAmbiance::DistanceSignee(Q.Poly, FVector2D(P)) < 8000.f) { bQuai = true; break; }
		}
		if (bQuai != (C.Source == Port)) return Depuis;
		bTrouve = true;
		return P;
	}
	if (C.Source == Fleuve)
	{
		if (Carte.Fleuve.Num() < 2) return Depuis;
		FVector P = HotPointAmbiance::PointLePlusProche(Carte.Fleuve, Depuis);
		// la rive : du milieu du fleuve vers l'auditeur, d'une demi-largeur (l'eau bat le quai de son côté)
		FVector2D Vers = FVector2D(Depuis - P);
		const float D = Vers.Size();
		if (D > 1.f) { P += FVector(Vers / D * FMath::Min(D, Carte.FleuveDemiLargeur), 0.f); }
		bTrouve = true;
		return P;
	}
	if (C.Source == Barrage)
	{
		if (Carte.Barrage.Num() < 2) return Depuis;
		bTrouve = true;
		return HotPointAmbiance::PointLePlusProche(Carte.Barrage, Depuis) - FVector(0.f, 0.f, 600.f);
	}
	if (C.Source == Autoroute)
	{
		float Min2 = TNumericLimits<float>::Max();
		FVector Meilleur = Depuis;
		for (const TArray<FVector>& L : Carte.Autoroutes)
		{
			const FVector P = HotPointAmbiance::PointLePlusProche(L, Depuis);
			const float D2 = FVector::DistSquared(P, Depuis);
			if (D2 < Min2) { Min2 = D2; Meilleur = P; bTrouve = true; }
		}
		return Meilleur + FVector(0.f, 0.f, 100.f);
	}
	if (C.Source == Repere || C.Source == Marine)
	{
		const FName Type = C.Source == Marine ? FName(*(TEXT("MARINE_") + C.SourceType.ToString())) : C.SourceType;
		float Min2 = TNumericLimits<float>::Max();
		FVector Meilleur = Depuis;
		for (const HotPointAmbiance::FRepere& R : Carte.Reperes)
		{
			if (R.Type != Type) continue;
			const float D2 = FVector::DistSquared(R.Lieu, Depuis);
			if (D2 < Min2) { Min2 = D2; Meilleur = R.Lieu; bTrouve = true; }
		}
		return Meilleur + FVector(0.f, 0.f, 150.f);
	}
	if (C.Source == Batiment)
	{
		float Min2 = TNumericLimits<float>::Max();
		FVector Meilleur = Depuis;
		for (const HotPointAmbiance::FBatiment& B : Carte.Batiments)
		{
			if (B.Usage != C.SourceType && B.Style != C.SourceType) continue;
			const FVector P(B.Centre, B.ZHaut + 300.f);     // le haut du bâtiment (clocher)
			const float D2 = FVector::DistSquared(P, Depuis);
			if (D2 < Min2) { Min2 = D2; Meilleur = P; bTrouve = true; }
		}
		return Meilleur;
	}
	return Depuis;
}

void UHotPointAmbiance::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bActif)
	{
		return;
	}
	Accumule += DeltaTime;
	if (Accumule >= Reglages.MiseAJourS)
	{
		MettreAJour(Accumule);
		Accumule = 0.f;
	}
}

void UHotPointAmbiance::MettreAJour(float Dt)
{
	if (!bActif)
	{
		return;
	}
	const double Debut = FPlatformTime::Seconds();
	Horloge += Dt;
	if (!Ciel.IsValid() && Horloge >= ProchaineRechercheCiel)
	{
		TrouverCiel();
		ProchaineRechercheCiel = Horloge + 2.0;
	}
	FVector Lieu;
	const bool bEcoute = TrouverEcoute(Lieu);
	if (bEcoute)
	{
		Ecoute = Lieu;
		Lire(Etat, Lieu, true);
		Etat.Reaction = FacteurReaction(Lieu);
		AccumuleSondes += Dt;
		if (AccumuleSondes >= Reglages.SondesS)
		{
			AccumuleSondes = 0.f;
			Sonder();
			MettreAJourEcho();
		}
	}
	const float Lissage = 1.f - FMath::Exp(-Dt / FMath::Max(0.05f, Reglages.LissageS));
	bSilence = !bEcoute || GAmbianceActive == 0;     // pas d'auditeur (chargement, mort) ou ambiances coupées : fondu vers le silence
	for (FHotPointCoucheVivante& V : Vivantes)
	{
		if (V.Sons.Num() == 0 && (!Chargement.IsValid() || Chargement->HasLoadCompleted()))
		{
			for (const FSoftObjectPath& P : V.Chemins) { V.Sons.Add(Cast<USoundBase>(P.ResolveObject())); }
		}
		MettreAJourCouche(V, Dt, Lissage);
	}
	if (bEcoute && GAmbianceActive != 0)
	{
		MettreAJourTonnerre(Dt);
		MettreAJourCloche();
	}
	LimiterVoix();
	const double Ms = (FPlatformTime::Seconds() - Debut) * 1000.0;
	DureeTotaleMs += Ms;
	DureeMaxMs = FMath::Max(DureeMaxMs, Ms);
	++Mesures;
}

void UHotPointAmbiance::MettreAJourCouche(FHotPointCoucheVivante& V, float Dt, float Lissage)
{
	const HotPointAmbiance::FCouche& C = Couches[V.Index];
	UWorld* Monde = GetWorld();
	const float Global = HotPointAmbiancePrive::Db(Reglages.VolumeGeneralDb + VolumeConsole);
	float G = bSilence ? 0.f : HotPointAmbiance::GainCouche(C, Etat, Reglages);
	if (C.bReaction) { G *= Etat.Reaction; }
	V.FiltreHz = FiltreDeLaCouche(C);
	const float Seuil = HotPointAmbiancePrive::Db(Reglages.SeuilArretDb);

	// sons isolés terminés
	V.Ponctuels.RemoveAll([](const TObjectPtr<UAudioComponent>& P) { return !HotPointAmbiancePrive::EstVivant(P); });

	switch (C.Genre)
	{
	case HotPointAmbiance::EGenre::Lit:
	case HotPointAmbiance::EGenre::Point:
	{
		if (C.Genre == HotPointAmbiance::EGenre::Point)
		{
			bool bTrouve = false;
			const FVector P = SourcePlusProche(C, Ecoute, bTrouve);
			V.DistanceSource = bTrouve ? FVector::Dist(P, Ecoute) : TNumericLimits<float>::Max();
			if (!bTrouve || V.DistanceSource > C.DistanceMaxM * 100.f)
			{
				G = 0.f;
			}
			// la source glisse le long de la côte ou du fleuve sans sauter (30 m/s au plus) ; un saut vers un autre repère est direct
			const FVector Ecart = P - V.Lieu;
			V.Lieu = (V.Composant == nullptr || Ecart.Size() > 8000.f) ? P : V.Lieu + Ecart.GetClampedToMaxSize(3000.f * Dt);
		}
		V.GainVise = G;
		V.GainActuel += (V.GainVise - V.GainActuel) * Lissage;
		if (V.GainVise < Seuil && V.GainActuel < Seuil * 2.f) { V.GainActuel = V.GainVise; }
		const bool bAudible = V.GainActuel > Seuil;
		if (IsValid(V.Composant) && !HotPointAmbiancePrive::EstVivant(V.Composant))
		{
			V.Composant->DestroyComponent();          // arrêté seul (voix prise par un son du jeu) : on le refait
			V.Composant = nullptr;
		}
		if (bAudible && !IsValid(V.Composant) && V.Sons.Num() > 0 && Monde && PlaceDeVoix(V.GainActuel))
		{
			// le son : une variante par couche (LIT) ou par source (POINT : chaque stade, chaque fontaine a la sienne)
			uint32 Graine = GetTypeHash(C.Nom);
			if (C.Genre == HotPointAmbiance::EGenre::Point) { Graine = HashCombine(Graine, GetTypeHash(FIntVector(FMath::FloorToInt(V.Lieu.X / 2000.f), FMath::FloorToInt(V.Lieu.Y / 2000.f), 0))); }
			V.SonChoisi = static_cast<int32>(Graine % static_cast<uint32>(V.Sons.Num()));
			USoundBase* Son = V.Sons[V.SonChoisi];
			if (Son)
			{
				const float Depart = Son->GetDuration() > 4.f && Son->GetDuration() < 3600.f ? Hasard.FRandRange(0.f, Son->GetDuration() * 0.9f) : 0.f;
				V.Composant = Creer(Son, C.Genre == HotPointAmbiance::EGenre::Lit ? nullptr : &V.Lieu, V.Attenuation, 0.6f, false);
				if (IsValid(V.Composant))
				{
					V.Composant->SetVolumeMultiplier(FMath::Max(V.GainActuel, 0.0001f) * V.Corrections[V.SonChoisi] * Global);
					V.Composant->Play(Depart);
				}
			}
		}
		if (IsValid(V.Composant))
		{
			if (!bAudible)
			{
				V.Composant->Stop();
				V.Composant->DestroyComponent();
				V.Composant = nullptr;
			}
			else
			{
				V.Composant->SetVolumeMultiplier(V.GainActuel * V.Corrections[V.SonChoisi] * Global);
				V.Composant->SetLowPassFilterEnabled(V.FiltreHz < 19999.f);
				V.Composant->SetLowPassFilterFrequency(V.FiltreHz);
				if (C.Genre == HotPointAmbiance::EGenre::Point) { V.Composant->SetWorldLocation(V.Lieu); }
			}
		}
		break;
	}
	case HotPointAmbiance::EGenre::Ponctuel:
	{
		V.GainVise = G;
		V.GainActuel = G;
		if (Horloge < V.Prochain || V.Sons.Num() == 0 || !Monde)
		{
			break;
		}
		V.Prochain = Horloge + Hasard.FRandRange(C.IntervalleMinS, C.IntervalleMaxS);
		if (G < 0.02f || (C.bReaction && Etat.Reaction < 0.9f) || V.Ponctuels.Num() >= C.MaxSimultanes || NombreVoix() >= Reglages.MaxVoix)
		{
			break;
		}
		FVector Lieu = Ecoute;
		bool bPlace = false;
		if (!C.Source.IsNone())
		{
			bool bTrouve = false;
			const FVector P = SourcePlusProche(C, Ecoute, bTrouve);
			if (bTrouve && FVector::Dist(P, Ecoute) <= C.DistanceMaxM * 100.f)
			{
				const float A = Hasard.FRandRange(0.f, 2.f * PI);
				const float R = Hasard.FRandRange(0.f, 1500.f);
				Lieu = P + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
				bPlace = true;
			}
		}
		else
		{
			// au hasard autour de l'auditeur, dans un quartier où ce son a lieu (GTA V : règles liées aux zones)
			for (int32 Essai = 0; Essai < 6 && !bPlace; ++Essai)
			{
				const float A = Hasard.FRandRange(0.f, 2.f * PI);
				const float R = FMath::Sqrt(Hasard.FRandRange(FMath::Square(C.DistanceMinM), FMath::Square(C.DistanceMaxM))) * 100.f;
				const FVector P = Ecoute + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, Hasard.FRandRange(100.f, 800.f));
				if (C.Zones.Num() == 0 || C.Lieu == HotPointAmbiance::ELieu::Dedans)
				{
					Lieu = P;
					bPlace = true;
					break;
				}
				TMap<FName, float> Z;
				HotPointAmbiance::PoidsZones(Carte, FVector2D(P), Reglages.FonduZoneM * 100.f, Z);
				for (const FName& N : C.Zones)
				{
					if (const float* W = Z.Find(N); W && *W > 0.35f) { Lieu = P; bPlace = true; break; }
				}
			}
		}
		if (bPlace)
		{
			JouerPonctuel(V, Lieu, G * Global, V.FiltreHz);
		}
		break;
	}
	case HotPointAmbiance::EGenre::Tonnerre:
	case HotPointAmbiance::EGenre::Cloche:
		V.GainVise = G;
		V.GainActuel = G;
		break;
	}
}

UAudioComponent* UHotPointAmbiance::Creer(USoundBase* Son, const FVector* Lieu, USoundAttenuation* Attenuation, float Priorite, bool bJetable)
{
	// comme UGameplayStatics::CreateSound2D / SpawnSoundAtLocation (Private/GameplayStatics.cpp l.1649-1688), mais sans démarrer :
	// la priorité et le filtre sont posés AVANT le départ (FAudioDevice::CreateComponent, Public/AudioDevice.h l.705-740)
	UWorld* Monde = GetWorld();
	if (!Son || !Monde || !GEngine || !GEngine->UseSound() || !Monde->bAllowAudioPlayback || Monde->IsNetMode(NM_DedicatedServer))
	{
		return nullptr;
	}
	FAudioDevice::FCreateComponentParams Parametres(Monde);
	Parametres.bPlay = false;
	Parametres.bAutoDestroy = false;
	Parametres.AttenuationSettings = Attenuation;
	if (Lieu)
	{
		Parametres.SetLocation(*Lieu);
	}
	UAudioComponent* C = FAudioDevice::CreateComponent(Son, Parametres);
	if (C)
	{
		C->bAllowSpatialization = Lieu != nullptr;
		C->bIsUISound = false;
		C->bAutoDestroy = bJetable;
		C->bStopWhenOwnerDestroyed = false;
		C->bOverridePriority = true;
		C->Priority = Priorite;                  // sous les sons du jeu (1,0 par défaut) : les pas et les tirs passent avant
	}
	return C;
}

bool UHotPointAmbiance::PlaceDeVoix(float Gain)
{
	if (NombreVoix() < Reglages.MaxVoix)
	{
		return true;
	}
	// budget plein : la boucle la plus faible cède sa place, seulement si celle qui arrive est plus forte (pas de va-et-vient)
	FHotPointCoucheVivante* Faible = nullptr;
	for (FHotPointCoucheVivante& V : Vivantes)
	{
		if (HotPointAmbiancePrive::EstVivant(V.Composant) && (!Faible || V.GainActuel < Faible->GainActuel)) { Faible = &V; }
	}
	if (!Faible || Faible->GainActuel >= Gain)
	{
		return false;
	}
	Faible->Composant->Stop();
	Faible->Composant->DestroyComponent();
	Faible->Composant = nullptr;
	return true;
}

void UHotPointAmbiance::JouerPonctuel(FHotPointCoucheVivante& V, const FVector& Lieu, float Gain, float FiltreHz)
{
	const HotPointAmbiance::FCouche& C = Couches[V.Index];
	int32 i = Hasard.RandRange(0, V.Sons.Num() - 1);
	if (V.Sons.Num() > 1 && i == V.DernierSon) { i = (i + 1) % V.Sons.Num(); }   // jamais deux fois de suite le même
	V.DernierSon = i;
	USoundBase* Son = V.Sons[i];
	if (!Son || !GetWorld())
	{
		return;
	}
	const float Hauteur = Hasard.FRandRange(C.HauteurMin, C.HauteurMax);
	const float Volume = Gain * V.Corrections[i] * HotPointAmbiancePrive::Db(Hasard.FRandRange(-1.5f, 1.5f));
	UAudioComponent* P = Creer(Son, &Lieu, V.Attenuation, 0.4f, true);
	if (IsValid(P))
	{
		P->SetVolumeMultiplier(Volume);
		P->SetPitchMultiplier(Hauteur);
		if (FiltreHz < 19999.f)
		{
			P->SetLowPassFilterEnabled(true);
			P->SetLowPassFilterFrequency(FiltreHz);
		}
		P->Play();
		V.Ponctuels.Add(P);
	}
	++PonctuelsJoues;
}

void UHotPointAmbiance::RemettreMesures()
{
	DureeTotaleMs = 0.0;
	DureeMaxMs = 0.0;
	Mesures = 0;
}

void UHotPointAmbiance::SimulerEclair(float DistanceM)
{
	Tonnerres.Add({ Horloge + HotPointAmbiance::RetardTonnerre(DistanceM), DistanceM });
}

void UHotPointAmbiance::MettreAJourTonnerre(float Dt)
{
	FHotPointCoucheVivante* V = Vivantes.FindByPredicate([this](const FHotPointCoucheVivante& X) { return Couches[X.Index].Genre == HotPointAmbiance::EGenre::Tonnerre; });
	if (!V)
	{
		return;
	}
	const HotPointAmbiance::FCouche& C = Couches[V->Index];
	// l'éclair vu : la lumière du ciel saute au-dessus de ce que donne l'heure (AHotPointCiel::Appliquer : + 3 × flash) ;
	// sans ciel lisible (essais, autre carte), des éclairs au rythme du ciel (6 à 18 s) pendant l'orage
	bool bEclair = false;
	const AHotPointCiel* LeCiel = Ciel.Get();
	const USkyLightComponent* Lumiere = (LeCiel && LeCiel->LumiereCiel) ? LeCiel->LumiereCiel->GetLightComponent() : nullptr;
	if (HeureForcee < 0.f && Lumiere)
	{
		float Elevation = 0.f, Azimut = 0.f;
		AHotPointCiel::PositionSoleil(Etat.Heure, Elevation, Azimut);
		const float Jour = FMath::SmoothStep(-4.f, 6.f, Elevation);
		const float Base = FMath::Lerp(LeCiel->CielNuit, 1.25f, Jour) * LeCiel->MeteoActuelle().Ciel;
		bEclair = Lumiere->Intensity > Base + 1.5f;
	}
	else if (Etat.Eclairs > 0.5f && Horloge >= ProchainEclairSimule)
	{
		bEclair = true;
		ProchainEclairSimule = Horloge + Hasard.FRandRange(6.f, 18.f);
	}
	if (bEclair && !bEclairPrecedent)
	{
		const float U = FMath::Pow(Hasard.FRand(), 0.8f);
		SimulerEclair(FMath::Lerp(Reglages.TonnerreDistanceMinM, Reglages.TonnerreDistanceMaxM, U));
	}
	bEclairPrecedent = bEclair;
	for (int32 k = Tonnerres.Num() - 1; k >= 0; --k)
	{
		if (Horloge < Tonnerres[k].Quand)
		{
			continue;
		}
		const float D = Tonnerres[k].DistanceM;
		Tonnerres.RemoveAt(k);
		if (V->Sons.Num() == 0 || !GetWorld())
		{
			continue;
		}
		// plus près : plus fort et plus clair ; loin : un grondement sourd
		const float Pres = 1.f - FMath::Clamp((D - Reglages.TonnerreDistanceMinM) /
			FMath::Max(1.f, Reglages.TonnerreDistanceMaxM - Reglages.TonnerreDistanceMinM), 0.f, 1.f);
		const float Gain = HotPointAmbiance::GainCouche(C, Etat, Reglages) * FMath::Lerp(0.3f, 1.f, Pres) * HotPointAmbiancePrive::Db(Reglages.VolumeGeneralDb + VolumeConsole);
		const float Filtre = FMath::Min(FMath::Lerp(800.f, 9000.f, Pres * Pres), FiltreDeLaCouche(C));
		int32 i = Hasard.RandRange(0, V->Sons.Num() - 1);
		if (V->Sons.Num() > 1 && i == V->DernierSon) { i = (i + 1) % V->Sons.Num(); }
		V->DernierSon = i;
		if (USoundBase* Son = V->Sons[i])
		{
			UAudioComponent* P = Creer(Son, nullptr, nullptr, 0.7f, true);
			if (IsValid(P))
			{
				P->SetVolumeMultiplier(Gain * V->Corrections[i]);
				P->SetPitchMultiplier(Hasard.FRandRange(C.HauteurMin, C.HauteurMax));
				P->SetLowPassFilterEnabled(true);
				P->SetLowPassFilterFrequency(Filtre);
				P->Play();
				V->Ponctuels.Add(P);
			}
		}
		++TonnerresJoues;
	}
}

void UHotPointAmbiance::MettreAJourCloche()
{
	for (FHotPointCoucheVivante& V : Vivantes)
	{
		const HotPointAmbiance::FCouche& C = Couches[V.Index];
		if (C.Genre != HotPointAmbiance::EGenre::Cloche)
		{
			continue;
		}
		const int32 H = FMath::FloorToInt(Etat.Heure) % 24;
		if (HeureCloche < 0)
		{
			HeureCloche = H;                     // pas de coups à l'arrivée : seulement quand l'heure change
		}
		else if (H != HeureCloche)
		{
			const bool bSuivante = (H - HeureCloche + 24) % 24 == 1;
			HeureCloche = H;
			if (bSuivante && (C.bToujours || HotPointAmbiance::PoidsHeure(static_cast<float>(H) + 0.01f, C.HeureDebut, C.HeureFin, 0.f) > 0.5f))
			{
				CoupsRestants = HotPointAmbiance::CoupsCloche(H);
				ProchainCoup = Horloge;
			}
		}
		if (CoupsRestants > 0 && Horloge >= ProchainCoup)
		{
			--CoupsRestants;
			ProchainCoup = Horloge + Reglages.ClocheIntervalleS;
			bool bTrouve = false;
			const FVector Clocher = SourcePlusProche(C, Ecoute, bTrouve);
			if (bTrouve && FVector::Dist(Clocher, Ecoute) <= C.DistanceMaxM * 100.f && V.Sons.Num() > 0)
			{
				// la cloche ignore les fenêtres d'heures dans HotPointAmbiance::GainCouche (déjà décidé ci-dessus) ; dedans : étouffée
				HotPointAmbiance::FCouche SansHeure = C;
				SansHeure.bToujours = true;
				JouerPonctuel(V, Clocher, HotPointAmbiance::GainCouche(SansHeure, Etat, Reglages) * HotPointAmbiancePrive::Db(Reglages.VolumeGeneralDb + VolumeConsole), V.FiltreHz);
				++CoupsJoues;
			}
		}
		break;                                   // une seule église sonne les heures
	}
}

void UHotPointAmbiance::Sonder()
{
	UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return;
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointAmbianceSondes), false);
	if (APlayerController* PC = GEngine ? GEngine->GetFirstLocalPlayerController(Monde) : nullptr)
	{
		if (APawn* Pion = PC->GetPawn()) { Q.AddIgnoredActor(Pion); }
	}
	const FVector O = Ecoute + FVector(0.f, 0.f, 150.f);      // au-dessus des voitures garées
	const float Portee = Reglages.SondesPorteeM * 100.f;
	FHitResult Hit;
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = i * PI / 4.f;
		const FVector Fin = O + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Portee;
		SondesH[i] = Monde->LineTraceSingleByChannel(Hit, O, Fin, ECC_Visibility, Q) ? Hit.Distance : -1.f;
	}
	SondeHaut = Monde->LineTraceSingleByChannel(Hit, O, O + FVector(0.f, 0.f, 6000.f), ECC_Visibility, Q) ? Hit.Distance : -1.f;
}

void UHotPointAmbiance::MettreAJourEcho()
{
	FName Choix;
	if (Etat.Batiment && !Etat.bSurToit)
	{
		const HotPointAmbiance::FInterieur* I = TrouverInterieur(*Etat.Batiment);
		Choix = I ? I->Echo : FName(TEXT("PIECE"));
	}
	else
	{
		Choix = HotPointAmbiance::ChoisirEchoDehors(SondesH, SondeHaut, Reglages);
	}
	if (Choix != EchoCandidat)
	{
		EchoCandidat = Choix;
		EchoCandidatDepuis = Horloge;
	}
	if (EchoCandidat == EchoActuel || Horloge - EchoCandidatDepuis < Reglages.EchoTenueS || !GetWorld())
	{
		return;
	}
	const HotPointAmbiance::FEcho* E = Echos.Find(EchoCandidat);
	TObjectPtr<UReverbEffect>* Effet = Effets.Find(EchoCandidat);
	if (!E || E->bAucun || !Effet)
	{
		UGameplayStatics::DeactivateReverbEffect(GetWorld(), EchoTag);
	}
	else
	{
		UGameplayStatics::ActivateReverbEffect(GetWorld(), *Effet, EchoTag, 1.f, E->Volume, E->FonduS);
	}
	EchoActuel = EchoCandidat;
}

int32 UHotPointAmbiance::NombreVoix() const
{
	int32 N = 0;
	for (const FHotPointCoucheVivante& V : Vivantes)
	{
		N += HotPointAmbiancePrive::EstVivant(V.Composant) ? 1 : 0;
		for (const UAudioComponent* P : V.Ponctuels) { N += HotPointAmbiancePrive::EstVivant(P) ? 1 : 0; }
	}
	return N;
}

void UHotPointAmbiance::LimiterVoix()
{
	int32 N = NombreVoix();
	while (N > Reglages.MaxVoix)
	{
		// la boucle la plus faible s'arrête (elle reviendra quand elle comptera de nouveau)
		FHotPointCoucheVivante* Faible = nullptr;
		for (FHotPointCoucheVivante& V : Vivantes)
		{
			if (HotPointAmbiancePrive::EstVivant(V.Composant) && (!Faible || V.GainActuel < Faible->GainActuel)) { Faible = &V; }
		}
		if (!Faible)
		{
			break;
		}
		Faible->Composant->Stop();
		Faible->Composant->DestroyComponent();
		Faible->Composant = nullptr;
		Faible->GainActuel = 0.f;
		--N;
	}
}

float UHotPointAmbiance::GetGainVise(FName Couche) const
{
	for (const FHotPointCoucheVivante& V : Vivantes) { if (Couches[V.Index].Nom == Couche) return V.GainVise; }
	return 0.f;
}

float UHotPointAmbiance::GetGainActuel(FName Couche) const
{
	for (const FHotPointCoucheVivante& V : Vivantes) { if (Couches[V.Index].Nom == Couche) return V.GainActuel; }
	return 0.f;
}

float UHotPointAmbiance::GetFiltre(FName Couche) const
{
	for (const FHotPointCoucheVivante& V : Vivantes) { if (Couches[V.Index].Nom == Couche) return V.FiltreHz; }
	return 20000.f;
}

bool UHotPointAmbiance::EstEnTrainDeJouer(FName Couche) const
{
	for (const FHotPointCoucheVivante& V : Vivantes)
	{
		if (Couches[V.Index].Nom != Couche) continue;
		if (HotPointAmbiancePrive::EstVivant(V.Composant)) return true;
		for (const UAudioComponent* P : V.Ponctuels) { if (HotPointAmbiancePrive::EstVivant(P)) return true; }
	}
	return false;
}

bool UHotPointAmbiance::SonsCharges(FName Couche) const
{
	for (const FHotPointCoucheVivante& V : Vivantes)
	{
		if (Couches[V.Index].Nom != Couche) continue;
		if (V.Sons.Num() != V.Chemins.Num()) return false;
		for (const USoundBase* S : V.Sons) { if (!S) return false; }
		return V.Sons.Num() > 0;
	}
	return false;
}

FString UHotPointAmbiance::Decrire() const
{
	FString T = FString::Printf(TEXT("Ambiance %s : écoute (%.0f, %.0f, %.0f) m, %s, pluie %.2f, éclairs %.2f, nuages %.2f\n"),
		bActif ? TEXT("active") : TEXT("arrêtée"), Ecoute.X / 100.f, Ecoute.Y / 100.f, Ecoute.Z / 100.f,
		*AHotPointCiel::TexteHeure(Etat.Heure), Etat.Pluie, Etat.Eclairs, Etat.Nuages);
	T += TEXT("  quartiers :");
	for (const TPair<FName, float>& KV : Etat.Zones) { T += FString::Printf(TEXT(" %s %.2f"), *KV.Key.ToString(), KV.Value); }
	T += FString::Printf(TEXT("\n  %s%s, hauteur %.0f m, écho %s, voix %d, coût %.3f ms (max %.3f)\n"),
		Etat.Batiment ? *FString::Printf(TEXT("dedans : %s (%s)"), *Etat.Batiment->Nom.ToString(), *Etat.Batiment->Usage.ToString()) : TEXT("dehors"),
		Etat.bSurToit ? TEXT(", sur un toit") : TEXT(""), Etat.Altitude, *EchoActuel.ToString(), NombreVoix(), GetDureeMoyenneMs(), DureeMaxMs);
	for (const FHotPointCoucheVivante& V : Vivantes)
	{
		if (V.GainVise > 0.001f || V.GainActuel > 0.001f || V.Ponctuels.Num() > 0)
		{
			T += FString::Printf(TEXT("  %-26s visé %.3f  actuel %.3f%s%s\n"), *Couches[V.Index].Nom.ToString(), V.GainVise, V.GainActuel,
				HotPointAmbiancePrive::EstVivant(V.Composant) ? TEXT("  (joue)") : TEXT(""), V.FiltreHz < 19999.f ? *FString::Printf(TEXT("  filtre %.0f Hz"), V.FiltreHz) : TEXT(""));
		}
	}
	return T;
}

static FAutoConsoleCommandWithWorld CommandeEtat(
	TEXT("HotPoint.Ambiance.Etat"), TEXT("Écrit dans le journal ce que l'ambiance de la ville joue ici (quartiers, intérieur, écho, couches)"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		if (const UHotPointAmbiance* A = UHotPointAmbiance::Get(Monde))
		{
			UE_LOG(LogHotPointAmbiance, Display, TEXT("%s"), *A->Decrire());
		}
	}));
