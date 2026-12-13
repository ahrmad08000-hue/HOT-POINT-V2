// Les gestes d'un civil : voir HotPointCivilGestes.h

#include "PNJ/HotPointCivilGestes.h"
#include "PNJ/HotPointCivil.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Prison/HotPointBlessure.h"
#include "Misc/ScopeExit.h"
#include "Sound/SoundBase.h"

namespace
{
	const FName CgCreneau(TEXT("DefaultSlot"));
	/** On lance le geste suivant un peu avant la fin du précédent : les deux se fondent l'un dans l'autre */
	constexpr double CgAvanceS = UHotPointCivilGestes::AvanceS;
	/** En dessous, le civil est à l'arrêt : la pose de repos d'ABP_Unarmed */
	constexpr float CgArretCms = 25.f;
	/** Une boucle de marche qui avance moins vite n'en est pas une (Gestes.csv : repli) */
	constexpr float CgBoucleMinCms = 40.f;
	/** Écart toléré entre la position jouée et la position voulue avant de recaler [s] */
	constexpr double CgRecalageS = 0.5;

	double CgDuree(const FHotPointGestePnj& G, float Variation)
	{
		const double Longueur = HotPointPnjTables::DureeAnimation(G.Chemin);
		return Longueur / FMath::Max(0.05, static_cast<double>(G.Cadence * Variation));
	}

	const FHotPointGestePnj* CgTirer(const TArray<FHotPointGestePnj>& Lignes, FRandomStream& Tirage)
	{
		float Total = 0.f;
		for (const FHotPointGestePnj& L : Lignes)
		{
			Total += L.Poids;
		}
		if (Lignes.Num() == 0)
		{
			return nullptr;
		}
		float R = Tirage.FRandRange(0.f, FMath::Max(Total, KINDA_SMALL_NUMBER));
		for (const FHotPointGestePnj& L : Lignes)
		{
			R -= L.Poids;
			if (R <= 0.f)
			{
				return &L;
			}
		}
		return &Lignes.Last();
	}
}

bool UHotPointCivilGestes::bJouerHorsVuePourEssais = false;
double UHotPointCivilGestes::CoutClientS = 0.0;

UHotPointCivilGestes::UHotPointCivilGestes()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(false);
}

void UHotPointCivilGestes::BeginPlay()
{
	Super::BeginPlay();
	// un serveur dédié ne dessine rien : aucun geste joué (ni chargé) chez lui
	if (GetWorld() && GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false);
	}
}

float UHotPointCivilGestes::VariationCadence(uint8 GraineCorps)
{
	return 0.9f + 0.2f * (static_cast<float>(GraineCorps) / 255.f);
}

bool UHotPointCivilGestes::Evaluer(const FHotPointGroupeGestes& Groupe, uint8 Graine, uint8 GraineCorps, double EcouleS, bool bFin,
	FHotPointGestePnj& Geste, double& Position, bool* bTermine, FHotPointSuiteGestes* Suite, FName NomGroupe)
{
	if (bTermine)
	{
		*bTermine = false;
	}
	const float Variation = VariationCadence(GraineCorps);
	FRandomStream Tirage(static_cast<int32>(Graine) * 131 + 7);
	double T = FMath::Max(0.0, EcouleS);
	auto Placer = [&](const FHotPointGestePnj& G, double Dans) -> bool
	{
		const UAnimSequenceBase* A = HotPointPnjTables::Animation(G.Chemin);
		if (!A)
		{
			return false;
		}
		const double Longueur = A->GetPlayLength();
		const double Cadence = G.Cadence * Variation;
		Geste = G;
		Position = FMath::Clamp(Dans * Cadence, 0.0, FMath::Max(0.0, Longueur - 0.01));
		return true;
	};

	if (bFin)
	{
		const FHotPointGestePnj* Fin = CgTirer(Groupe.Fin, Tirage);
		if (Fin && bTermine)
		{
			*bTermine = T >= CgDuree(*Fin, Variation);
		}
		return Fin && Placer(*Fin, T);
	}
	if (const FHotPointGestePnj* Debut = CgTirer(Groupe.Debut, Tirage))
	{
		const double D = CgDuree(*Debut, Variation);
		if (T < D || Groupe.Boucle.Num() == 0)
		{
			if (bTermine)
			{
				*bTermine = Groupe.Boucle.Num() == 0 && T >= D;   // un geste joué une fois, fini : rien à rejouer
			}
			return Placer(*Debut, FMath::Min(T, D));
		}
		T -= D;
	}
	if (Groupe.Boucle.Num() == 0)
	{
		return false;
	}
	if (Groupe.Boucle.Num() == 1)
	{
		const FHotPointGestePnj& Seule = Groupe.Boucle[0];
		const double D = CgDuree(Seule, Variation);
		return D > 0.0 && Placer(Seule, FMath::Fmod(T, D));
	}
	// une suite de boucles tirées ; au-delà de 400 tirages (plusieurs minutes), on replie le temps sur la suite déjà tirée.
	// La suite déjà parcourue est gardée (Suite) : une longue activité (serveur de terrasse) se calcule en temps constant.
	double Cycle = 0.0;
	double Ecoule = 0.0;
	int32 PasDepart = 0;
	const bool bSuite = Suite && !NomGroupe.IsNone();
	if (bSuite && Suite->bValide && Suite->Groupe == NomGroupe && Suite->Graine == Graine && Suite->GraineCorps == GraineCorps && T >= Suite->Debut)
	{
		Tirage.Initialize(Suite->Etat);
		Ecoule = Suite->Debut;
		Cycle = Suite->Cycle;
		PasDepart = Suite->Pas;
		T -= Suite->Debut;
	}
	for (int32 Pas = PasDepart; Pas < 400; ++Pas)
	{
		const int32 EtatAvant = Tirage.GetCurrentSeed();
		const FHotPointGestePnj* B = CgTirer(Groupe.Boucle, Tirage);
		const double Une = B ? CgDuree(*B, Variation) : 0.0;
		if (!B || Une <= 0.0)
		{
			return false;
		}
		const double Segment = Une * B->Repetitions;
		if (T < Segment)
		{
			if (bSuite)
			{
				Suite->Groupe = NomGroupe;
				Suite->Graine = Graine;
				Suite->GraineCorps = GraineCorps;
				Suite->bValide = true;
				Suite->Debut = Ecoule;
				Suite->Cycle = Cycle;
				Suite->Pas = Pas;
				Suite->Etat = EtatAvant;
			}
			return Placer(*B, FMath::Fmod(T, Une));
		}
		T -= Segment;
		Ecoule += Segment;
		Cycle += Segment;
		if (Pas == 399 && Cycle > 0.0)
		{
			T = FMath::Fmod(T, Cycle);
			Tirage.Initialize(static_cast<int32>(Graine) * 131 + 7);
			if (Groupe.Debut.Num() > 0)
			{
				CgTirer(Groupe.Debut, Tirage);
			}
			Pas = -1;
			Cycle = 0.0;
			Ecoule = 0.0;
			if (bSuite)
			{
				Suite->bValide = false;   // replié : le cache ne suit plus le temps écoulé
			}
		}
	}
	return false;
}

bool UHotPointCivilGestes::LigneLocomotion(FName NomGroupe, uint8 GraineCorps, FHotPointGestePnj& Geste)
{
	const FHotPointGroupeGestes* G = HotPointPnjTables::Groupe(NomGroupe);
	if (!G || G->Boucle.Num() == 0)
	{
		return false;
	}
	FRandomStream Tirage(static_cast<int32>(GraineCorps) * 977 + 3);
	const FHotPointGestePnj* L = CgTirer(G->Boucle, Tirage);
	if (!L)
	{
		return false;
	}
	Geste = *L;
	return true;
}

UAnimSequenceBase* UHotPointCivilGestes::Garder(const FString& Chemin)
{
	UAnimSequenceBase* A = HotPointPnjTables::Animation(Chemin);
	if (A)
	{
		Gardees.AddUnique(A);
	}
	return A;
}

void UHotPointCivilGestes::Oublier()
{
	MontageJoue.Reset();
	AnimJouee.Reset();
	NomJoue = NAME_None;
}

void UHotPointCivilGestes::Arreter(UAnimInstance* Instance, float Fondu)
{
	if (Instance && MontageJoue.IsValid() && Instance->Montage_IsPlaying(MontageJoue.Get()))
	{
		Instance->Montage_Stop(Fondu, MontageJoue.Get());
	}
	Oublier();
}

void UHotPointCivilGestes::Jouer(UAnimInstance* Instance, const FHotPointGestePnj& Geste, UAnimSequenceBase* Anim, float Cadence, float Debut, float Fondu)
{
	const float Longueur = Anim->GetPlayLength();
	// à chaque fois : l'instance d'animation est recréée quand le corps change (SetSkeletalMeshAsset), et un montage qui avance ne doit
	// jamais déplacer le personnage (c'est le serveur qui le déplace ; même règle que HotPointBlessure)
	Instance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	UAnimMontage* Montage = Instance->PlaySlotAnimationAsDynamicMontage(Anim, CgCreneau, Fondu, Fondu, Cadence, 1, -1.f,
		FMath::Clamp(Debut, 0.f, FMath::Max(0.f, Longueur - 0.02f)));
	MontageJoue = Montage;
	AnimJouee = Anim;
	NomJoue = Geste.Nom;
	CadenceJouee = Cadence;
}

void UHotPointCivilGestes::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double DebutCout = FPlatformTime::Seconds();
	ON_SCOPE_EXIT
	{
		if (GetWorld() && GetWorld()->GetNetMode() == NM_Client)
		{
			CoutClientS += FPlatformTime::Seconds() - DebutCout;
		}
	};
	AHotPointCivil* Civil = Cast<AHotPointCivil>(GetOwner());
	USkeletalMeshComponent* Corps = Civil ? Civil->GetMesh() : nullptr;
	UAnimInstance* Instance = Corps ? Corps->GetAnimInstance() : nullptr;
	if (!Instance)
	{
		return;
	}
	SonsEtObjets(Civil);
	// la blessure (S5) a la main pendant ses gestes : chute, à terre, se relever, mort
	const UHotPointBlessure* Blessure = Civil->GetBlessure();
	if (Civil->EstMort() || (Blessure && (Blessure->EstMort() || Blessure->EstATerre() || Blessure->EstEnRelevement()
		|| Blessure->GetGesteCorps() != EHotPointGesteCorps::Aucun)))
	{
		Oublier();
		return;
	}
	// hors de la vue : rien (la pose n'est pas calculée) ; en revenant dans la vue, la suite se recale sur l'heure du serveur
	if (bJouerHorsVuePourEssais)
	{
		Corps->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	}
	else if (!Corps->WasRecentlyRendered(1.0f))
	{
		Oublier();
		return;
	}
	const FHotPointGesteCivil& Paquet = Civil->GetGeste();
	if (Paquet.Etat == EHotPointEtatCivil::Fuite && !Paquet.Groupe.IsNone())
	{
		// une fuite à part (accroupie, sous les tirs) : une locomotion elle aussi, cadencée sur la vitesse
		JouerLocomotion(Civil, Instance, Paquet.Groupe);
		return;
	}
	if (Paquet.Groupe.IsNone())
	{
		const FName Locomotion = Paquet.Etat == EHotPointEtatCivil::Fuite ? Civil->GetGroupeFuite() : Civil->GetGroupeMarche();
		if (Paquet.Etat == EHotPointEtatCivil::Marche || Paquet.Etat == EHotPointEtatCivil::Fuite)
		{
			JouerLocomotion(Civil, Instance, Locomotion);
		}
		else
		{
			Arreter(Instance, 0.3f);
		}
		return;
	}
	JouerGroupe(Civil, Instance);
}

void UHotPointCivilGestes::JouerLocomotion(AHotPointCivil* Civil, UAnimInstance* Instance, FName NomGroupe)
{
	const float Vitesse = Civil->GetVelocity().Size2D();
	if (Vitesse < CgArretCms)
	{
		Arreter(Instance, 0.3f);
		return;
	}
	FHotPointGestePnj Ligne;
	UAnimSequenceBase* Anim = nullptr;
	float Propre = 0.f;
	for (const FName Essai : { NomGroupe, FName(NomGroupe.ToString().StartsWith(TEXT("FUITE")) ? TEXT("FUITE_PANIQUE") : TEXT("MARCHE_DETENDUE")) })
	{
		if (LigneLocomotion(Essai, Civil->GetGraineCorps(), Ligne) && (Anim = Garder(Ligne.Chemin)) != nullptr)
		{
			// la vitesse mesurée au pied d'appui (Gestes.csv, vitesse_propre_cms), sinon le mouvement de la racine
			Propre = HotPointPnjTables::VitessePropre(Ligne, Anim);
			if (Propre >= CgBoucleMinCms)
			{
				break;
			}
		}
		Anim = nullptr;
	}
	if (!Anim)
	{
		Arreter(Instance, 0.3f);
		return;
	}
	const float Cadence = FMath::Clamp(Vitesse / Propre, 0.5f, 2.f) * Ligne.Cadence;
	const bool bMeme = AnimJouee.Get() == Anim && MontageJoue.IsValid() && Instance->Montage_IsPlaying(MontageJoue.Get());
	if (!bMeme)
	{
		// départ décalé selon le corps : deux civils côte à côte ne posent pas le même pied en même temps
		const float Debut = Anim->GetPlayLength() * (static_cast<float>(Civil->GetGraineCorps()) / 255.f);
		Jouer(Instance, Ligne, Anim, Cadence, Debut, Ligne.Fondu);
		return;
	}
	if (!FMath::IsNearlyEqual(CadenceJouee, Cadence, 0.03f))
	{
		Instance->Montage_SetPlayRate(MontageJoue.Get(), Cadence);
		CadenceJouee = Cadence;
	}
	// la boucle repart en fondu un peu avant sa fin (pas de saut d'image)
	const float Position = Instance->Montage_GetPosition(MontageJoue.Get());
	if (Position + CgAvanceS * Cadence >= Anim->GetPlayLength())
	{
		Jouer(Instance, Ligne, Anim, Cadence, 0.f, CgAvanceS);
	}
}

void UHotPointCivilGestes::JouerGroupe(AHotPointCivil* Civil, UAnimInstance* Instance)
{
	const FHotPointGesteCivil& Paquet = Civil->GetGeste();
	const FHotPointGroupeGestes* Groupe = HotPointPnjTables::Groupe(Paquet.Groupe);
	if (!Groupe)
	{
		Arreter(Instance, 0.3f);
		return;
	}
	const double Ecoule = Civil->HeureServeur() - Paquet.DebutS;
	FHotPointGestePnj Voulu;
	double PositionVoulue = 0.0;
	// ce qui doit se jouer un peu plus tard : on le lance en avance, en fondu
	bool bTermine = false;
	if (!Evaluer(*Groupe, Paquet.Graine, Civil->GetGraineCorps(), Ecoule + CgAvanceS, Paquet.bFin, Voulu, PositionVoulue, &bTermine,
		Paquet.bFin ? nullptr : &Suite, Paquet.Groupe))
	{
		Arreter(Instance, 0.3f);
		return;
	}
	UAnimSequenceBase* Anim = Garder(Voulu.Chemin);
	if (!Anim)
	{
		Arreter(Instance, 0.3f);
		return;
	}
	const float Cadence = Voulu.Cadence * VariationCadence(Civil->GetGraineCorps());
	const bool bJoue = MontageJoue.IsValid() && Instance->Montage_IsPlaying(MontageJoue.Get());
	const bool bNouveauPaquet = !FMath::IsNearlyEqual(DebutVu, Paquet.DebutS);
	DebutVu = Paquet.DebutS;
	if (bTermine && !bNouveauPaquet && (!bJoue || AnimJouee.Get() == Anim))
	{
		return;   // joué une fois et fini (ou en train de finir) : on le laisse rendre la main, sans rejouer sa fin
	}
	if (!bJoue || AnimJouee.Get() != Anim || NomJoue != Voulu.Nom || bNouveauPaquet)
	{
		const float Debut = static_cast<float>(FMath::Max(0.0, PositionVoulue - CgAvanceS * Cadence));
		Jouer(Instance, Voulu, Anim, Cadence, Debut, Voulu.Fondu);
		return;
	}
	const double Jouee = Instance->Montage_GetPosition(MontageJoue.Get()) + CgAvanceS * Cadence;
	if (PositionVoulue + CgRecalageS < Jouee)
	{
		// la même animation recommence (répétition, boucle seule) : elle repart en fondu sur elle-même
		Jouer(Instance, Voulu, Anim, Cadence, static_cast<float>(FMath::Max(0.0, PositionVoulue - CgAvanceS * Cadence)), CgAvanceS);
	}
	else if (FMath::Abs(PositionVoulue - Jouee) > CgRecalageS)
	{
		// retard pris (image lente, réseau) : recalée sur l'heure du serveur
		Instance->Montage_SetPosition(MontageJoue.Get(), static_cast<float>(FMath::Max(0.0, PositionVoulue - CgAvanceS * Cadence)));
	}
}

void UHotPointCivilGestes::JouerSon(const AHotPointCivil* Civil, const FString& Chemin) const
{
	if (Chemin.IsEmpty() || !Civil)
	{
		return;
	}
	const FString Complet = HotPointPnjTables::CheminComplet(Chemin);
	USoundBase* Son = FindObject<USoundBase>(nullptr, *Complet);
	if (!Son)
	{
		Son = LoadObject<USoundBase>(nullptr, *Complet, nullptr, LOAD_NoWarn);
	}
	if (Son)
	{
		UGameplayStatics::PlaySoundAtLocation(Civil, Son, Civil->GetActorLocation() + FVector(0.f, 0.f, 60.f));
	}
}

void UHotPointCivilGestes::SonsEtObjets(AHotPointCivil* Civil)
{
	const FHotPointGesteCivil& Paquet = Civil->GetGeste();
	const FHotPointLigneFoule& F = HotPointPnjTables::Foule();
	const double Ecoule = Civil->HeureServeur() - Paquet.DebutS;
	const bool bNouveau = !FMath::IsNearlyEqual(SonDebutVu, Paquet.DebutS);
	const uint8 Etat = static_cast<uint8>(Paquet.Etat);
	if (bNouveau)
	{
		SonDebutVu = Paquet.DebutS;
		CoupsJoues = 0;
		// un son qui marque le début : seulement s'il vient d'arriver (un joueur qui arrive en cours de partie n'entend pas le passé)
		if (Ecoule < 1.0 && Etat != EtatSonVu)
		{
			switch (Paquet.Etat)
			{
			case EHotPointEtatCivil::Fuite:
				// une partie seulement crie (graine du paquet : le même civil crie ou non sur toutes les machines)
				if ((static_cast<float>(Paquet.Graine) / 255.f) < F.cri_part)
				{
					JouerSon(Civil, F.son_cri.IsEmpty() ? F.son_panique : F.son_cri);
				}
				break;
			case EHotPointEtatCivil::Appel:
				JouerSon(Civil, F.son_appel);
				break;
			case EHotPointEtatCivil::MainsLevees:
				JouerSon(Civil, F.son_supplie);
				break;
			case EHotPointEtatCivil::Bouscule:
				JouerSon(Civil, F.son_bousculade);
				break;
			default:
				break;
			}
		}
		EtatSonVu = Etat;
	}
	// la riposte : le coup et les coups de feu aux instants du geste (Foule.csv), l'éclair du coup de feu, le pistolet en main
	const bool bTir = Paquet.Etat == EHotPointEtatCivil::Riposte && Paquet.Groupe == TEXT("RIPOSTE_TIR");
	if (Paquet.Etat == EHotPointEtatCivil::Riposte && !bTir && CoupsJoues == 0 && Ecoule >= F.riposte_frappe_instant_s && Ecoule < F.riposte_frappe_instant_s + 1.0)
	{
		CoupsJoues = 1;
		JouerSon(Civil, F.son_frappe);
	}
	USkeletalMeshComponent* Corps = Civil->GetMesh();
	if (bTir)
	{
		if (!Pistolet && Corps && !F.pistolet_maillage.IsEmpty())
		{
			const FString Complet = HotPointPnjTables::CheminComplet(F.pistolet_maillage);
			USkeletalMesh* Maillage = FindObject<USkeletalMesh>(nullptr, *Complet);
			Maillage = Maillage ? Maillage : LoadObject<USkeletalMesh>(nullptr, *Complet, nullptr, LOAD_NoWarn);
			if (Maillage)
			{
				Pistolet = NewObject<USkeletalMeshComponent>(Civil, TEXT("PistoletRiposte"));
				Pistolet->SetSkeletalMeshAsset(Maillage);
				Pistolet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Pistolet->SetupAttachment(Corps, F.pistolet_point.IsNone() ? FName(TEXT("HandGrip_R")) : F.pistolet_point);
				Pistolet->RegisterComponent();
			}
		}
		TArray<FString> Instants;
		F.riposte_tir_instants_s.ParseIntoArray(Instants, TEXT("|"), true);
		while (Instants.IsValidIndex(CoupsJoues) && Ecoule >= FCString::Atod(*Instants[CoupsJoues]))
		{
			const bool bRecent = Ecoule < FCString::Atod(*Instants[CoupsJoues]) + 0.5;
			++CoupsJoues;
			if (!bRecent)
			{
				continue;
			}
			JouerSon(Civil, F.son_tir);
			if (!Eclair && Corps)
			{
				Eclair = NewObject<UPointLightComponent>(Civil, TEXT("EclairRiposte"));
				Eclair->SetCastShadows(false);
				Eclair->SetIntensity(0.f);
				Eclair->SetAttenuationRadius(600.f);
				Eclair->SetLightColor(FLinearColor(1.f, 0.75f, 0.4f));
				Eclair->SetupAttachment(Pistolet ? static_cast<USceneComponent*>(Pistolet.Get()) : static_cast<USceneComponent*>(Corps), Pistolet ? NAME_None : FName(TEXT("hand_r")));
				Eclair->RegisterComponent();
			}
			if (Eclair)
			{
				Eclair->SetIntensity(8000.f);
				EclairJusquaS = Civil->HeureServeur() + 0.06;
			}
		}
	}
	if (Pistolet)
	{
		Pistolet->SetVisibility(bTir);
	}
	if (Eclair && EclairJusquaS > 0.0 && Civil->HeureServeur() >= EclairJusquaS)
	{
		Eclair->SetIntensity(0.f);
		EclairJusquaS = 0.0;
	}
}
