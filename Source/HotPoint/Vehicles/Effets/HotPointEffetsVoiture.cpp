// Les effets du pack sur une voiture : voir HotPointEffetsVoiture.h

#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/Effets/HotPointFlashPolice.h"
#include "Vehicles/Effets/HotPointTracesPneus.h"
#include "Vehicles/Voiture/HotPointTourEssai.h"
#include "Vehicles/Voiture/HotPointCameraVoiture.h"
#include "Vehicles/Effets/HotPointTurboEcran.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Player/HotPointPersonnage.h"
#include "HotPoint.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace HotPointEffetsVoiturePrive
{
	// ---- Place des effets sur la boîte de la voiture (géométrie, pas des réglages ; repère de la voiture, origine au centre de la boîte) ----

	/** Les gyrophares, posés sur le toit de la boîte (leur x et y : Data/Effets.csv, gyrophare_x_cm et ±gyrophare_y_cm) [cm] */
	constexpr double GyrophareAuDessusDuToitCm = 10.0;
	/** Les halos : sphères lumineuses aux quatre coins (avant et arrière, à cette part de la demi-largeur et de la demi-hauteur de la boîte) ;
	 *  4 et pas les 12 du pack, posés sur la carrosserie de sa Toyota Crown de police (barre de toit, calandre, lunette) que nous n'avons
	 *  pas ; leur diamètre : Data/Effets.csv (halo_quad_cm, halo_taille_min, halo_taille_max, halo_taille_max_distance_cm ; [4.1]) */
	constexpr double HaloPartLargeur = 0.6;
	constexpr double HaloPartHauteur = 0.5;
	/** La flamme du turbo : l'échappement, à l'arrière de la boîte, côté gauche, sous son centre (parts de la demi-largeur et de la demi-hauteur) */
	constexpr double FlammePartLargeur = 0.5;
	constexpr double FlammePartHauteur = 0.5;
	/** La sphère du moteur (100 cm de diamètre) */
	const TCHAR* const Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	constexpr double TailleForme = 100.0;

	// ---- Détection d'une téléportation (R, ou une place que la vitesse ne permet pas) : bornes, comme le banc réseau de T02p ----

	/** Un saut de la voiture d'une image à l'autre plus grand que max(300 cm, 2 × vitesse × durée de l'image) est une téléportation (les
	 *  corrections du réseau chez un invité restent en dessous) */
	constexpr double TeleportationMinCm = 300.0;
	constexpr double TeleportationFacteur = 2.0;

	// ---- Paramètres utilisateur des systèmes Niagara faits à la tâche 5 ----

	const FName ParamTaille(TEXT("User.Taille"));
	const FName ParamCouleur(TEXT("User.Couleur"));
	const FName ParamGlissement(TEXT("User.Glissement"));
	const FName ParamVitesseVoiture(TEXT("User.VitesseVoiture"));
	const FName ParamGrosses(TEXT("User.Grosses"));
	const FName ParamVitesseChoc(TEXT("User.VitesseChoc"));
	const FName ParamForce(TEXT("User.Force"));
	const FName ParamFeux(TEXT("User.Feux"));
	/** Matériau du moteur des halos : couleur (alpha = opacité) */
	const FName ParamColor(TEXT("Color"));

	/** Change la visibilité d'un composant seulement si elle change (pas de mise à jour inutile de ce qui se dessine) */
	void Montrer(USceneComponent* Composant, bool bVisible)
	{
		if (Composant && Composant->IsVisible() != bVisible)
		{
			Composant->SetVisibility(bVisible);
		}
	}

	/** La place de la caméra du joueur de cette machine (sa dernière vue) ; faux s'il n'y en a pas */
	bool LieuCameraLocale(const UWorld* Monde, FVector& LieuOut)
	{
		if (!Monde)
		{
			return false;
		}
		for (FConstPlayerControllerIterator It = Monde->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Joueur = It->Get();
			if (Joueur && Joueur->IsLocalController() && Joueur->PlayerCameraManager)
			{
				LieuOut = Joueur->PlayerCameraManager->GetCameraCacheView().Location;
				return true;
			}
		}
		return false;
	}
}

bool UHotPointEffetsVoiture::EstPoliceIAEssai(const AHotPointVoiture& Voiture)
{
	// le pilote automatique décidé par le serveur (répliqué) ; un joueur au volant (son état de joueur est répliqué partout) : jamais
	return Voiture.EstPolice() && Voiture.GetTableau().bPiloteAuto && !Voiture.IsPlayerControlled();
}

float UHotPointEffetsVoiture::DiametreHaloCm(float DistanceCameraCm, const FHotPointLigneEffets& Reglages)
{
	const float Part = Reglages.halo_taille_max_distance_cm > 0.f ? FMath::Clamp(DistanceCameraCm / Reglages.halo_taille_max_distance_cm, 0.f, 1.f) : 1.f;
	return FMath::Max(Reglages.halo_quad_cm * FMath::Lerp(Reglages.halo_taille_min, Reglages.halo_taille_max, Part), 0.f);
}

UHotPointEffetsVoiture::UHotPointEffetsVoiture()
{
	// mis à jour par la voiture (AHotPointVoiture::Tick), après le placement des roues à l'écran ; jamais répliqué
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

UNiagaraComponent* UHotPointEffetsVoiture::GetFumee(int32 Roue) const
{
	UNiagaraComponent* Fumee = Fumees.IsValidIndex(Roue) ? Fumees[Roue].Get() : nullptr;
	return IsValid(Fumee) ? Fumee : nullptr;
}

USpotLightComponent* UHotPointEffetsVoiture::GetLumiere(int32 Index) const
{
	return Lumieres.IsValidIndex(Index) ? Lumieres[Index].Get() : nullptr;
}

UStaticMeshComponent* UHotPointEffetsVoiture::GetHalo(int32 Index) const
{
	return Halos.IsValidIndex(Index) ? Halos[Index].Get() : nullptr;
}

// ============================================================================================================
// Mise en place
// ============================================================================================================

void UHotPointEffetsVoiture::Preparer(AHotPointVoiture& Voiture)
{
	using namespace HotPointEffetsVoiturePrive;
	bPreparation = true;
	UHotPointTracesPneus* Monde = UHotPointTracesPneus::Get(&Voiture);
	if (!Monde || !HotPointTableEffets::Trouver(E))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("T02q effets : %s : %s ; aucun effet sur cette voiture"), *Voiture.GetName(),
			Monde ? *FString::Printf(TEXT("%s illisible"), *HotPointTableEffets::CheminCsv()) : TEXT("monde sans effets"));
		return;
	}
	// le monde : le tampon des traces, les assets (une fois ; un avertissement par asset absent)
	Monde->Preparer(E);
	MondeEffets = Monde;
	bPret = true;
	FeuxArriere = E.feux_intensite;
	AActor* Conducteur = Voiture.GetConducteur();
	ConducteurPrecedent = IsValid(Conducteur) ? Conducteur : nullptr;

	// la fumée : un composant par roue, créé une fois et gardé (allumé, éteint, posé au contact de sa roue à chaque image)
	USceneComponent* Racine = Voiture.GetRootComponent();
	if (UNiagaraSystem* Systeme = Monde->GetFumee())
	{
		for (int32 Roue = 0; Roue < NombreRoues; ++Roue)
		{
			// le moteur n'en crée pas sur une machine sans rendu : la demande est comptée quand même (point de vigilance 6)
			++ComposantsDemandes;
			UNiagaraComponent* Composant = UNiagaraFunctionLibrary::SpawnSystemAttached(Systeme, Racine, NAME_None, FVector::ZeroVector, FRotator::ZeroRotator,
				EAttachLocation::KeepRelativeOffset, false, false, ENCPoolMethod::None, false);
			if (Composant)
			{
				Composant->SetVariableLinearColor(ParamCouleur, HotPointEffetsCalcul::CouleurFumee(E));
				Fumees.Add(Composant);
				++ComposantsCrees;
			}
		}
	}
	// la flamme du turbo : un composant gardé, à l'échappement (sa place suit la boîte : MettreAJourTurbo), tourné vers l'arrière
	if (UNiagaraSystem* Systeme = Monde->GetFlamme())
	{
		++ComposantsDemandes;
		Flamme = UNiagaraFunctionLibrary::SpawnSystemAttached(Systeme, Racine, NAME_None, FVector::ZeroVector, FRotator(0.0, 180.0, 0.0),
			EAttachLocation::KeepRelativeOffset, false, false, ENCPoolMethod::None, false);
		ComposantsCrees += Flamme ? 1 : 0;
	}
	PreparerBoost(Voiture);
}

// ============================================================================================================
// S17 (13/11) : le turbo réaliste. Par échappement : 3 cônes lumineux emboîtés (cœur bleu-blanc court, corps, enveloppe longue ;
// bleus à l'allumage, puis orangés), une bulle d'air chaud (réfraction) ; derrière chaque feu arrière, une traînée rouge. Formes de base
// du moteur, matériaux faits par Tools/effets/creer_boost.py. Rien sans eux (l'ancienne flamme NS_FlammeTurbo reste alors)
// ============================================================================================================

namespace HotPointBoostPrive
{
	const TCHAR* CheminCone = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* CheminSphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* CheminPlan = TEXT("/Engine/BasicShapes/Plane.Plane");
	const TCHAR* CheminFlamme = TEXT("/Game/Vehicules/Effets/M_BoostFlamme.M_BoostFlamme");
	const TCHAR* CheminChaleur = TEXT("/Game/Vehicules/Effets/M_BoostChaleur.M_BoostChaleur");
	const TCHAR* CheminTrainee = TEXT("/Game/Vehicules/Effets/M_BoostTrainee.M_BoostTrainee");
	const FName ParamForceBoost(TEXT("Force"));
	const FName ParamCouleurBoost(TEXT("Couleur"));
	const FName ParamIndice(TEXT("Indice"));
	/** Les formes de base du moteur font 100 cm (cône : base de 100 cm de diamètre, pointe vers +Z ; plan : 100 × 100 cm) */
	constexpr double TailleFormeBase = 100.0;
	/** Les 3 cônes d'une flamme, du cœur à l'enveloppe : part de la longueur, part du rayon, part de l'éclat */
	constexpr float ConeLongueur[3] = { 0.38f, 0.68f, 1.f };
	constexpr float ConeRayon[3] = { 0.45f, 0.72f, 1.f };
	constexpr float ConeEclat[3] = { 1.f, 0.4f, 0.16f };
	/** Couleurs : à l'allumage (bleu), puis en régime (cœur bleu-blanc, corps et enveloppe orangés) */
	const FLinearColor BleuCoeur(0.55f, 0.8f, 1.f);
	const FLinearColor BleuCorps(0.12f, 0.38f, 1.f);
	const FLinearColor BleuEnveloppe(0.05f, 0.18f, 1.f);
	const FLinearColor OrangeCorps(1.f, 0.5f, 0.12f);
	const FLinearColor OrangeEnveloppe(1.f, 0.24f, 0.04f);
	const FLinearColor RougeFeu(1.f, 0.06f, 0.02f);
	/** La flamme vacille : part de la longueur, fréquence [Hz] */
	constexpr float Vacillement = 0.16f;
	constexpr float VacillementHz = 19.f;
	/** À l'allumage, la flamme est plus longue de cette part */
	constexpr float AllongeAllumage = 0.45f;
	/** La bulle d'air chaud : longueur, largeur et hauteur en parts de la longueur de la flamme ; au-dessus de l'axe de la flamme */
	constexpr float AirLongueur = 2.4f, AirLargeur = 0.75f, AirHauteur = 0.7f;

	UStaticMeshComponent* Creer(AHotPointVoiture& Voiture, UStaticMesh* Forme, UMaterialInterface* Matiere, const TCHAR* Nom)
	{
		UStaticMeshComponent* Composant = NewObject<UStaticMeshComponent>(&Voiture, MakeUniqueObjectName(&Voiture, UStaticMeshComponent::StaticClass(), Nom));
		Composant->SetupAttachment(Voiture.GetRootComponent());
		Composant->SetStaticMesh(Forme);
		Composant->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Composant->SetGenerateOverlapEvents(false);
		Composant->SetCanEverAffectNavigation(false);
		Composant->SetCastShadow(false);
		Composant->bReceivesDecals = false;
		if (Matiere)
		{
			Composant->SetMaterial(0, Matiere);
		}
		Composant->SetVisibility(false);
		Composant->RegisterComponent();
		return Composant;
	}

	/** La boîte d'un morceau de la carrosserie dans le repère de la voiture ; faux s'il n'y en a pas */
	bool BoiteMorceau(const AHotPointVoiture& Voiture, const TCHAR* Nom, FBox& Boite)
	{
		const UHotPointVisuel3D* Visuel = Voiture.GetVisuel3D();
		const UStaticMeshComponent* Morceau = Visuel ? Visuel->GetMorceau(FName(Nom)) : nullptr;
		if (!Morceau || !Morceau->GetStaticMesh() || !Morceau->IsVisible())
		{
			return false;
		}
		Boite = Morceau->GetStaticMesh()->GetBoundingBox().TransformBy(Morceau->GetComponentTransform().GetRelativeTransform(Voiture.GetActorTransform()));
		return Boite.IsValid != 0;
	}
}

void UHotPointEffetsVoiture::PreparerBoost(AHotPointVoiture& Voiture)
{
	using namespace HotPointBoostPrive;
	if (E.boost_realiste <= 0.5f)
	{
		return;
	}
	UStaticMesh* Cone = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, CheminCone, {}, LOAD_NoWarn | LOAD_Quiet));
	UStaticMesh* Sphere = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, CheminSphere, {}, LOAD_NoWarn | LOAD_Quiet));
	UStaticMesh* Plan = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, CheminPlan, {}, LOAD_NoWarn | LOAD_Quiet));
	UMaterialInterface* Feu = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, CheminFlamme, {}, LOAD_NoWarn | LOAD_Quiet));
	UMaterialInterface* Chaleur = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, CheminChaleur, {}, LOAD_NoWarn | LOAD_Quiet));
	UMaterialInterface* Filet = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, CheminTrainee, {}, LOAD_NoWarn | LOAD_Quiet));
	if (!Cone || !Feu)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("S17 turbo : %s : M_BoostFlamme ou le cône du moteur manque ; l'ancienne flamme reste"), *Voiture.GetName());
		return;
	}
	bBoostRealiste = true;
	for (int32 Echappement = 0; Echappement < NombreEchappements; ++Echappement)
	{
		for (int32 Rang = 0; Rang < ConesParFlamme; ++Rang)
		{
			UMaterialInstanceDynamic* Matiere = UMaterialInstanceDynamic::Create(Feu, this);
			MatieresFlamme.Add(Matiere);
			ConesFlamme.Add(Creer(Voiture, Cone, Matiere, TEXT("FlammeBoost")));
		}
		if (Sphere && Chaleur && E.boost_chaleur_indice > 1.f)
		{
			if (!MatiereAirChaud)
			{
				MatiereAirChaud = UMaterialInstanceDynamic::Create(Chaleur, this);
			}
			AirsChauds.Add(Creer(Voiture, Sphere, MatiereAirChaud, TEXT("AirChaudBoost")));
		}
		if (Plan && Filet && E.boost_trainee_longueur_cm > 0.f)
		{
			if (!MatiereTrainee)
			{
				MatiereTrainee = UMaterialInstanceDynamic::Create(Filet, this);
			}
			Trainees.Add(Creer(Voiture, Plan, MatiereTrainee, TEXT("TraineeBoost")));
		}
	}
	PlacerBoost(Voiture);
}

void UHotPointEffetsVoiture::PlacerBoost(AHotPointVoiture& Voiture)
{
	using namespace HotPointBoostPrive;
	// par défaut : l'arrière de la boîte (comme l'ancienne flamme) ; avec une carrosserie détaillée : sous son pare-chocs arrière et
	// derrière ses feux
	const FVector Demi = Voiture.DemiBoiteCm;
	for (int32 Cote = 0; Cote < NombreEchappements; ++Cote)
	{
		const double Signe = Cote == 0 ? -1.0 : 1.0;
		PlaceEchappement[Cote] = FVector(-Demi.X, Signe * 0.5 * Demi.Y, -0.5 * Demi.Z);
		PlaceFeu[Cote] = FVector(-Demi.X, Signe * 0.72 * Demi.Y, 0.15 * Demi.Z);
	}
	FBox Boite(ForceInit);
	if (BoiteMorceau(Voiture, TEXT("PARECHOC_AR"), Boite))
	{
		const FVector Taille = Boite.GetSize();
		for (int32 Cote = 0; Cote < NombreEchappements; ++Cote)
		{
			const double Signe = Cote == 0 ? -1.0 : 1.0;
			PlaceEchappement[Cote] = FVector(Boite.Min.X + 0.04 * Taille.X, Boite.GetCenter().Y + Signe * 0.3 * Taille.Y, Boite.Min.Z + 0.22 * Taille.Z);
		}
	}
	if (BoiteMorceau(Voiture, TEXT("FEUX"), Boite))
	{
		const FVector Taille = Boite.GetSize();
		for (int32 Cote = 0; Cote < NombreEchappements; ++Cote)
		{
			const double Signe = Cote == 0 ? -1.0 : 1.0;
			PlaceFeu[Cote] = FVector(Boite.Min.X, Boite.GetCenter().Y + Signe * 0.4 * Taille.Y, Boite.GetCenter().Z);
		}
	}
}

void UHotPointEffetsVoiture::CacherBoost()
{
	LongueurFlamme = 0.f;
	LongueurTrainee = 0.f;
	for (const TObjectPtr<UStaticMeshComponent>& Composant : ConesFlamme)
	{
		HotPointEffetsVoiturePrive::Montrer(Composant.Get(), false);
	}
	for (const TObjectPtr<UStaticMeshComponent>& Composant : AirsChauds)
	{
		HotPointEffetsVoiturePrive::Montrer(Composant.Get(), false);
	}
	for (const TObjectPtr<UStaticMeshComponent>& Composant : Trainees)
	{
		HotPointEffetsVoiturePrive::Montrer(Composant.Get(), false);
	}
}

void UHotPointEffetsVoiture::MettreAJourBoost(AHotPointVoiture& Voiture, float Delta)
{
	using namespace HotPointBoostPrive;
	using HotPointEffetsVoiturePrive::Montrer;
	const bool bAllume = NiveauTurbo > 0.f;
	if (bAllume && !bFlammeEmise)
	{
		bFlammeEmise = true;
		TempsBoost = 0.f;
		bBoostEcrit = false;
		PlacerBoost(Voiture);
	}
	else if (!bAllume && bFlammeEmise)
	{
		bFlammeEmise = false;
	}
	if (!bAllume)
	{
		CacherBoost();
		return;
	}
	const float Pas = FMath::Max(Delta, 0.f);
	TempsBoost += Pas;
	HorlogeBoost = FMath::Fmod(HorlogeBoost + Pas, 256.0);
	// la part de bleu : 1 à l'allumage, 0 après boost_bleu_s (en douceur)
	const float Avance = E.boost_bleu_s > 0.f ? FMath::Clamp(TempsBoost / E.boost_bleu_s, 0.f, 1.f) : 1.f;
	const float Bleu = 1.f - Avance * Avance * (3.f - 2.f * Avance);
	const float Longueur = FMath::Max(E.boost_flamme_longueur_cm, 0.f) * NiveauTurbo * (1.f + AllongeAllumage * Bleu);
	const float Rayon = FMath::Max(E.boost_flamme_rayon_cm, 0.f) * FMath::Lerp(0.6f, 1.f, NiveauTurbo);
	LongueurFlamme = Longueur;
	const FLinearColor Couleurs[3] = { BleuCoeur, FMath::Lerp(OrangeCorps, BleuCorps, Bleu), FMath::Lerp(OrangeEnveloppe, BleuEnveloppe, Bleu) };
	for (int32 Echappement = 0; Echappement < NombreEchappements; ++Echappement)
	{
		for (int32 Rang = 0; Rang < ConesParFlamme; ++Rang)
		{
			const int32 Index = Echappement * ConesParFlamme + Rang;
			UStaticMeshComponent* Cone = ConesFlamme.IsValidIndex(Index) ? ConesFlamme[Index].Get() : nullptr;
			if (!IsValid(Cone))
			{
				continue;
			}
			// chaque cône vacille à son rythme (bruit de Perlin) ; sa base à l'échappement, sa pointe vers l'arrière
			const float Bruit = FMath::PerlinNoise1D(static_cast<float>(HorlogeBoost) * (VacillementHz + 3.f * Rang) + 31.7f * Echappement + 7.3f * Rang);
			const float L = FMath::Max(Longueur * ConeLongueur[Rang] * (1.f + Vacillement * Bruit), 1.f);
			const float R = FMath::Max(Rayon * ConeRayon[Rang], 0.5f);
			Cone->SetRelativeLocationAndRotation(PlaceEchappement[Echappement] + FVector(-0.5 * L, 0.0, 0.0), FRotator(90.0, 0.0, 0.0));
			Cone->SetRelativeScale3D(FVector(2.0 * R, 2.0 * R, L) / TailleFormeBase);
			if (UMaterialInstanceDynamic* Matiere = MatieresFlamme.IsValidIndex(Index) ? MatieresFlamme[Index].Get() : nullptr)
			{
				Matiere->SetVectorParameterValue(ParamCouleurBoost, Couleurs[Rang]);
				Matiere->SetScalarParameterValue(ParamForceBoost, E.boost_flamme_eclat * ConeEclat[Rang] * NiveauTurbo * (1.f + 0.25f * Bruit));
			}
			Montrer(Cone, true);
		}
		if (UStaticMeshComponent* Air = AirsChauds.IsValidIndex(Echappement) ? AirsChauds[Echappement].Get() : nullptr)
		{
			const float L = FMath::Max(Longueur * AirLongueur, 1.f);
			Air->SetRelativeLocation(PlaceEchappement[Echappement] + FVector(-0.55 * L, 0.0, 0.25 * Longueur * AirHauteur));
			Air->SetRelativeScale3D(FVector(L, Longueur * AirLargeur, Longueur * AirHauteur) / TailleFormeBase);
			Montrer(Air, true);
		}
	}
	if (MatiereAirChaud)
	{
		MatiereAirChaud->SetScalarParameterValue(ParamIndice, FMath::Lerp(1.f, E.boost_chaleur_indice, NiveauTurbo));
	}
	// les traînées des feux arrière : au-dessus de boost_trainee_vitesse_kmh, plus longues avec la vitesse (pleines à 200 km/h)
	const float Kmh = FMath::Abs(Voiture.GetVitesseKmh());
	const float PartVitesse = FMath::Clamp((Kmh - E.boost_trainee_vitesse_kmh) / FMath::Max(200.f - E.boost_trainee_vitesse_kmh, 1.f), 0.f, 1.f);
	LongueurTrainee = FMath::Max(E.boost_trainee_longueur_cm, 0.f) * NiveauTurbo * FMath::Lerp(0.35f, 1.f, PartVitesse) * (PartVitesse > 0.f ? 1.f : 0.f);
	for (int32 Cote = 0; Cote < Trainees.Num(); ++Cote)
	{
		UStaticMeshComponent* Filet = Trainees[Cote].Get();
		if (!IsValid(Filet))
		{
			continue;
		}
		if (LongueurTrainee <= 1.f)
		{
			Montrer(Filet, false);
			continue;
		}
		// le plan du moteur, tourné d'un demi-tour : son bord U = 0 contre le feu, U = 1 à l'arrière
		Filet->SetRelativeLocationAndRotation(PlaceFeu[Cote] + FVector(-0.5 * LongueurTrainee, 0.0, 0.0), FRotator(0.0, 180.0, 0.0));
		Filet->SetRelativeScale3D(FVector(LongueurTrainee, FMath::Max(E.boost_trainee_largeur_cm, 1.f), TailleFormeBase) / TailleFormeBase);
		Montrer(Filet, true);
	}
	if (MatiereTrainee)
	{
		MatiereTrainee->SetVectorParameterValue(ParamCouleurBoost, RougeFeu);
		MatiereTrainee->SetScalarParameterValue(ParamForceBoost, E.boost_trainee_eclat * NiveauTurbo);
	}
	// une ligne au journal par allumage, une demi-seconde après (diagnostic : ce qui est posé, où, de quelle taille)
	if (!bBoostEcrit && TempsBoost > 0.5f)
	{
		bBoostEcrit = true;
		const UStaticMeshComponent* Filet = Trainees.Num() > 0 ? Trainees[0].Get() : nullptr;
		const UStaticMeshComponent* Air = AirsChauds.Num() > 0 ? AirsChauds[0].Get() : nullptr;
		UE_LOG(LogHotPoint, Display, TEXT("S17 turbo : %s : %d cônes, %d airs chauds, %d traînées ; échappement %s, feu %s ; flamme %.0f cm, traînée %.0f cm à %.0f km/h ; traînée 0 : %s, matière %s, en %s, échelle %s ; air 0 : %s, échelle %s"),
			*Voiture.GetName(), ConesFlamme.Num(), AirsChauds.Num(), Trainees.Num(), *PlaceEchappement[0].ToCompactString(), *PlaceFeu[0].ToCompactString(), LongueurFlamme, LongueurTrainee, Kmh,
			Filet ? (Filet->IsVisible() ? TEXT("visible") : TEXT("cachée")) : TEXT("absente"), Filet && Filet->GetMaterial(0) ? *Filet->GetMaterial(0)->GetName() : TEXT("aucune"),
			Filet ? *Filet->GetRelativeLocation().ToCompactString() : TEXT("-"), Filet ? *Filet->GetRelativeScale3D().ToCompactString() : TEXT("-"),
			Air ? (Air->IsVisible() ? TEXT("visible") : TEXT("caché")) : TEXT("absent"), Air ? *Air->GetRelativeScale3D().ToCompactString() : TEXT("-"));
	}
}

void UHotPointEffetsVoiture::PreparerPolice(AHotPointVoiture& Voiture)
{
	using namespace HotPointEffetsVoiturePrive;
	bPolicePreparee = true;
	USceneComponent* Racine = Voiture.GetRootComponent();
	const FLinearColor Couleur = HotPointEffetsCalcul::CouleurGyrophare(E);

	// les gyrophares : 2 projecteurs dos à dos chacun, sans ombre, portée courte, ni lumière indirecte ni brouillard éclairé
	for (int32 Index = 0; Index < NombreGyrophares * 2; ++Index)
	{
		USpotLightComponent* Lumiere = NewObject<USpotLightComponent>(&Voiture, MakeUniqueObjectName(&Voiture, USpotLightComponent::StaticClass(), TEXT("Gyrophare")));
		Lumiere->SetupAttachment(Racine);
		Lumiere->SetMobility(EComponentMobility::Movable);
		Lumiere->SetIntensityUnits(ELightUnits::Unitless);
		Lumiere->SetIntensity(E.gyrophare_intensite);
		Lumiere->SetLightColor(Couleur);
		Lumiere->SetAttenuationRadius(E.gyrophare_portee_cm);
		Lumiere->SetInnerConeAngle(E.gyrophare_cone_interieur_deg);
		Lumiere->SetOuterConeAngle(E.gyrophare_cone_exterieur_deg);
		Lumiere->SetCastShadows(false);
		Lumiere->SetIndirectLightingIntensity(0.f);
		Lumiere->SetVolumetricScatteringIntensity(0.f);
		Lumiere->SetAffectTranslucentLighting(false);
		Lumiere->MaxDrawDistance = E.lumiere_distance_max_cm;
		Lumiere->SetVisibility(false);
		Lumiere->RegisterComponent();
		Lumieres.Add(Lumiere);
	}

	// les halos : des sphères lumineuses (le matériau translucide sans lumière du moteur, à la couleur des gyrophares × halo_intensite)
	UStaticMesh* Forme = LoadObject<UStaticMesh>(nullptr, Sphere);
	const UHotPointTracesPneus* Monde = MondeEffets.Get();
	UMaterialInterface* Parent = Monde ? Monde->GetMatiereMoteur() : nullptr;
	MatiereHalo = Parent ? UMaterialInstanceDynamic::Create(Parent, this) : nullptr;
	if (MatiereHalo)
	{
		MatiereHalo->SetVectorParameterValue(ParamColor, FLinearColor(Couleur.R * E.halo_intensite, Couleur.G * E.halo_intensite, Couleur.B * E.halo_intensite, 1.f));
	}
	for (int32 Index = 0; Forme && Index < NombreHalos; ++Index)
	{
		UStaticMeshComponent* Halo = NewObject<UStaticMeshComponent>(&Voiture, MakeUniqueObjectName(&Voiture, UStaticMeshComponent::StaticClass(), TEXT("HaloPolice")));
		Halo->SetupAttachment(Racine);
		Halo->SetStaticMesh(Forme);
		Halo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Halo->SetGenerateOverlapEvents(false);
		Halo->SetCanEverAffectNavigation(false);
		Halo->SetCastShadow(false);
		// la taille la plus petite ; puis, à chaque image où il est allumé, d'après sa distance à la caméra (MettreAJourPolice)
		Halo->SetRelativeScale3D(FVector(DiametreHaloCm(0.f, E) / TailleForme));
		if (MatiereHalo)
		{
			Halo->SetMaterial(0, MatiereHalo);
		}
		Halo->SetVisibility(false);
		Halo->RegisterComponent();
		Halos.Add(Halo);
	}
	UE_LOG(LogHotPoint, Display, TEXT("T02q effets : %s : gyrophares posés (%d projecteurs, %d halos)"), *Voiture.GetName(), Lumieres.Num(), Halos.Num());
}

// ============================================================================================================
// Chaque image
// ============================================================================================================

void UHotPointEffetsVoiture::MettreAJour(float Delta)
{
	using namespace HotPointEffetsVoiturePrive;
	AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(GetOwner());
	if (!Voiture || Voiture->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// S17 (13/11 au soir, conduite 20/20 portée dans la ville et le lanceur unique) : la caméra 20/20 et l'écran du turbo sont posés pour
	// tout joueur au volant sur cette machine, quel que soit son contrôleur (le nôtre les pose déjà à son BeginPlay ; celui d'un pack ne
	// le fait pas) ; une fois par contrôleur, sans effet s'ils y sont déjà
	if (Voiture->IsLocallyControlled())
	{
		APlayerController* Joueur = Cast<APlayerController>(Voiture->GetController());
		if (Joueur && JoueurEquipe.Get() != Joueur)
		{
			JoueurEquipe = Joueur;
			UHotPointCameraVoiture::Assurer(Joueur);
			UHotPointTurboEcran::Assurer(Joueur);
		}
	}
	// la mise en place (une fois : réglages, composants gardés) comptée à part, pas dans le coût de l'image
	if (!bPreparation)
	{
		const double DebutPreparation = FPlatformTime::Seconds();
		Preparer(*Voiture);
		if (UHotPointTracesPneus* Prepare = MondeEffets.Get())
		{
			Prepare->AjouterPreparation(FPlatformTime::Seconds() - DebutPreparation);
		}
	}
	const double Debut = FPlatformTime::Seconds();
	PreparationImage = 0.0;
	UHotPointTracesPneus* Monde = MondeEffets.Get();
	if (!bPret || !Monde)
	{
		return;
	}
	++MisesAJour;

	// un autre conducteur (ou plus personne) : les traces coupées, la fumée s'arrête. Chez un invité, le personnage d'un autre joueur
	// peut ne pas exister (pas pertinent pour lui) : le pointeur répliqué reste, vers un acteur détruit ; il compte comme « personne »
	AActor* Conducteur = Voiture->GetConducteur();
	if (!IsValid(Conducteur))
	{
		Conducteur = nullptr;
	}
	if (Conducteur != ConducteurPrecedent.Get())
	{
		ConducteurPrecedent = Conducteur;
		Couper();
	}
	// une téléportation (R, ou une place que la vitesse ne permet pas : les copies des joueurs ne reçoivent pas la touche R)
	const FVector Ici = Voiture->GetActorLocation();
	if (bPlaceConnue)
	{
		const double Permis = FMath::Max(TeleportationMinCm, TeleportationFacteur * Voiture->GetVelocity().Size() * FMath::Max(Delta, 0.f));
		if (FVector::Dist(Ici, PlacePrecedente) > Permis)
		{
			Couper();
		}
	}
	PlacePrecedente = Ici;
	bPlaceConnue = true;

	// touche H : effets à l'arrêt, tout est éteint une fois
	const bool bEnService = Monde->EffetsEnService();
	if (!bEnService)
	{
		if (!bEffetsEteints)
		{
			ToutEteindre();
		}
		// S17 (12/11) : le boost fait partie du jeu, pas des effets du pack : sa flamme se voit même quand H les coupe (réglage validé par
		// le créateur : « H effets NON »)
		if (E.turbo_flamme_toujours > 0.5f)
		{
			MettreAJourTurbo(*Voiture, true, Delta);
		}
		// S17 (13/11) : la fumée et les traces des pneus font partie du drift : elles restent aussi (glisse_effets_toujours)
		if (E.glisse_effets_toujours > 0.5f)
		{
			MettreAJourRoues(*Voiture, *Monde, true, Delta);
		}
	}
	else
	{
		bEffetsEteints = false;
		MettreAJourRoues(*Voiture, *Monde, bEnService, Delta);
		MettreAJourTurbo(*Voiture, bEnService, Delta);
	}
	MettreAJourPolice(*Voiture, bEnService);
	MettreAJourFlash(*Voiture, bEnService);
	Monde->AjouterCout(FPlatformTime::Seconds() - Debut - PreparationImage);
}

void UHotPointEffetsVoiture::MettreAJourRoues(AHotPointVoiture& Voiture, UHotPointTracesPneus& Monde, bool bEnService, float Delta)
{
	using namespace HotPointEffetsVoiturePrive;
	// le glissement calculé par le serveur (le même pour les 4 roues), la vitesse du corps (répliquée)
	const float Glissement = Voiture.GetTableau().Crissement / 255.f;
	const FVector VitesseMonde = Voiture.GetVelocity();
	const float VitesseCmS = static_cast<float>(VitesseMonde.Size());
	const float Taille = HotPointEffetsCalcul::TailleFumee(VitesseCmS / 100.f, E);
	const FTransform Repere = Voiture.GetActorTransform();
	// le mouvement du corps (simulé sur chaque machine) : la vitesse du bas de chaque roue, pour la trace (une voiture qui tourne sur
	// elle-même déplace ses roues plus vite que son centre)
	const UPrimitiveComponent* Corps = Voiture.GetCorps();
	const bool bCorps = Corps && Corps->IsSimulatingPhysics();
	const FVector VitesseCentre = bCorps ? Corps->GetPhysicsLinearVelocity() : VitesseMonde;
	const FVector Rotation = bCorps ? Corps->GetPhysicsAngularVelocityInRadians() : FVector::ZeroVector;
	const FVector CentreMasse = bCorps ? Corps->GetCenterOfMass() : Voiture.GetActorLocation();
	for (int32 Roue = 0; Roue < NombreRoues; ++Roue)
	{
		// le bas de la roue à l'écran : au sol, son point de contact ; en l'air, là où est la roue (la fumée qui retombe la suit, la trace
		// s'arrête : remarque [4.2]) ; voiture sans réglages : son centre
		FVector Point = Voiture.GetActorLocation();
		FVector Normale = Voiture.GetActorUpVector();
		const bool bAuSol = Voiture.GetContactRoue(Roue, Point, Normale);
		bRoueAuSol[Roue] = bAuSol;
		const float Effort = FMath::Clamp(Glissement * FMath::Sqrt(Voiture.ChargePneuTC4(Roue)), 0.f, 1.f);
		PlaceFumee[Roue] = Point;
		PlaceFumeeLocale[Roue] = Repere.InverseTransformPositionNoScale(Point);

		// fumée : le glissement du serveur, lissé ; la montée plus rapide quand la roue tourne vite
		RotationRoue[Roue] = Voiture.GetRotationRoue(Roue);
		GlissementLisse[Roue] = HotPointEffetsCalcul::AvancerGlissementLisse(GlissementLisse[Roue], Effort, bAuSol, RotationRoue[Roue], Delta, E);
		bFumee[Roue] = bEnService && HotPointEffetsCalcul::FumeeAllumee(GlissementLisse[Roue], E);
		if (UNiagaraComponent* Fumee = GetFumee(Roue))
		{
			if (bFumee[Roue])
			{
				Fumee->SetWorldLocation(PlaceFumee[Roue]);
				Fumee->SetVariableFloat(ParamTaille, Taille);
				Fumee->SetVariableFloat(ParamGlissement, GlissementLisse[Roue]);
				Fumee->SetVariableVec3(ParamVitesseVoiture, VitesseMonde);
				if (!bFumeeEmise[Roue])
				{
					bFumeeEmise[Roue] = true;
					Fumee->Activate(false);
				}
			}
			else if (bFumeeEmise[Roue])
			{
				// plus de nouvelle fumée ; celle qui est déjà là se dissipe sur place
				bFumeeEmise[Roue] = false;
				Fumee->Deactivate();
			}
		}

		// traces : un morceau tous les trace_pas_cm, dans le tampon du monde ; le saut permis d'après la vitesse du bas de la roue
		VitesseRoue[Roue] = HotPointEffetsCalcul::VitessePointCmS(VitesseCentre, Rotation, Point - CentreMasse);
		MorceauxImage.Reset();
		HotPointEffetsCalcul::AvancerTrace(Traces[Roue], Point, Normale, Effort, bAuSol, VitesseRoue[Roue], Delta, E, MorceauxImage);
		if (MorceauxImage.Num() > 0)
		{
			Monde.Ajouter(MorceauxImage);
			MorceauxPoses += MorceauxImage.Num();
		}
	}
}

void UHotPointEffetsVoiture::MettreAJourTurbo(AHotPointVoiture& Voiture, bool bEnService, float Delta)
{
	using namespace HotPointEffetsVoiturePrive;
	// le turbo décidé par le serveur (Tableau.bTurbo, répliqué)
	const bool bTurbo = bEnService && Voiture.GetTableau().bTurbo;
	NiveauTurbo = HotPointEffetsCalcul::AvancerNiveauTurbo(NiveauTurbo, bTurbo, Delta, E);
	FeuxArriere = HotPointEffetsCalcul::AvancerFeuxArriere(FeuxArriere, bTurbo, Delta, E);
	// S17 : le turbo réaliste remplace la flamme Niagara (qui reste éteinte)
	if (bBoostRealiste)
	{
		MettreAJourBoost(Voiture, Delta);
		return;
	}
	UNiagaraComponent* Feu = Flamme.Get();
	if (!IsValid(Feu))
	{
		return;
	}
	if (NiveauTurbo > 0.f)
	{
		const FVector Demi = Voiture.DemiBoiteCm;
		Feu->SetRelativeLocation(FVector(-Demi.X, -FlammePartLargeur * Demi.Y, -FlammePartHauteur * Demi.Z));
		Feu->SetVariableFloat(ParamForce, NiveauTurbo);
		Feu->SetVariableFloat(ParamFeux, FeuxArriere);
		if (!bFlammeEmise)
		{
			bFlammeEmise = true;
			Feu->Activate(false);
		}
	}
	else if (bFlammeEmise)
	{
		bFlammeEmise = false;
		Feu->Deactivate();
	}
}

void UHotPointEffetsVoiture::MettreAJourPolice(AHotPointVoiture& Voiture, bool bEnService)
{
	using namespace HotPointEffetsVoiturePrive;
	// une voiture de police IA d'essai (conduite par le pilote automatique, pas par un joueur : [4.7]), l'outil du tour demandé, effets en
	// marche
	const bool bVoulu = bEnService && UHotPointTourEssai::EstDemande() && EstPoliceIAEssai(Voiture);
	if (bVoulu && !bPolicePreparee)
	{
		// une fois : comptée à part, pas dans le coût de l'image
		const double DebutPreparation = FPlatformTime::Seconds();
		PreparerPolice(Voiture);
		const double Duree = FPlatformTime::Seconds() - DebutPreparation;
		PreparationImage += Duree;
		if (UHotPointTracesPneus* Prepare = MondeEffets.Get())
		{
			Prepare->AjouterPreparation(Duree);
		}
	}
	bPoliceEnService = bVoulu && bPolicePreparee;
	if (!bPolicePreparee)
	{
		return;
	}
	const UWorld* Monde = Voiture.GetWorld();
	const double Temps = Monde ? Monde->GetTimeSeconds() : 0.0;
	AngleGyrophare = HotPointEffetsCalcul::AngleGyrophareDeg(Temps, E);
	bHalosAllumes = bPoliceEnService && HotPointEffetsCalcul::HaloAllume(Temps, 0.f, E);

	// les gyrophares sur le toit (leur place suit la boîte : F7 et Tab la changent), qui tournent ensemble ; les halos aux coins
	const FVector Demi = Voiture.DemiBoiteCm;
	for (int32 Gyrophare = 0; Gyrophare < NombreGyrophares; ++Gyrophare)
	{
		const FVector Centre(E.gyrophare_x_cm, (Gyrophare == 0 ? -1.0 : 1.0) * E.gyrophare_y_cm, Demi.Z + GyrophareAuDessusDuToitCm);
		for (int32 Face = 0; Face < 2; ++Face)
		{
			USpotLightComponent* Lumiere = GetLumiere(2 * Gyrophare + Face);
			if (!Lumiere)
			{
				continue;
			}
			Montrer(Lumiere, bPoliceEnService);
			if (bPoliceEnService)
			{
				Lumiere->SetRelativeLocationAndRotation(Centre, FRotator(0.0, AngleGyrophare + 180.0 * Face, 0.0));
			}
		}
	}
	// les halos allumés : leur diamètre d'après leur distance à la caméra du joueur de cette machine (sa dernière vue ; sans caméra : la
	// taille la plus petite) [4.1]
	FVector Camera = FVector::ZeroVector;
	const bool bCamera = bHalosAllumes && LieuCameraLocale(Monde, Camera);
	for (int32 Index = 0; Index < Halos.Num(); ++Index)
	{
		UStaticMeshComponent* Halo = Halos[Index].Get();
		if (!Halo)
		{
			continue;
		}
		// 0 avant gauche, 1 avant droite, 2 arrière gauche, 3 arrière droite
		const double X = Index < 2 ? Demi.X : -Demi.X;
		const double Y = (Index % 2 == 0 ? -1.0 : 1.0) * HaloPartLargeur * Demi.Y;
		if (bHalosAllumes)
		{
			Halo->SetRelativeLocation(FVector(X, Y, HaloPartHauteur * Demi.Z));
			const float Distance = bCamera ? static_cast<float>(FVector::Dist(Halo->GetComponentLocation(), Camera)) : 0.f;
			Halo->SetRelativeScale3D(FVector(DiametreHaloCm(Distance, E) / TailleForme));
		}
		Montrer(Halo, bHalosAllumes);
	}
}

void UHotPointEffetsVoiture::MettreAJourFlash(AHotPointVoiture& Voiture, bool bEnService)
{
	ForceFlash = 0.f;
	DistancePoliceCm = -1.f;
	// la voiture que le joueur de cette machine conduit, l'outil d'essai demandé (comme les caméras du pack), effets en marche, et pas une
	// voiture de police (un policier n'est pas ébloui par ses collègues) : son modificateur du flash posé (une fois, dans ce cas seulement :
	// rien dans le jeu livré) [4.3] ; la police IA d'essai la plus proche (celle qui a ses gyrophares) [4.7]
	UWorld* Monde = Voiture.GetWorld();
	if (!Monde || !Voiture.IsLocallyControlled() || !Voiture.IsPlayerControlled() || !bEnService || !UHotPointTourEssai::EstDemande() || Voiture.EstPolice())
	{
		return;
	}
	UHotPointFlashPolice::Assurer(Cast<APlayerController>(Voiture.GetController()));
	double PlusProche2 = -1.0;
	const FVector Ici = Voiture.GetActorLocation();
	for (TActorIterator<AHotPointVoiture> It(Monde); It; ++It)
	{
		if (*It == &Voiture || !EstPoliceIAEssai(**It))
		{
			continue;
		}
		const double Distance2 = FVector::DistSquared(Ici, It->GetActorLocation());
		if (PlusProche2 < 0.0 || Distance2 < PlusProche2)
		{
			PlusProche2 = Distance2;
		}
	}
	if (PlusProche2 >= 0.0)
	{
		DistancePoliceCm = static_cast<float>(FMath::Sqrt(PlusProche2));
		ForceFlash = HotPointEffetsCalcul::ForceFlash(DistancePoliceCm, E);
	}
}

// ============================================================================================================
// Coupures, H, chocs
// ============================================================================================================

void UHotPointEffetsVoiture::Couper()
{
	++Coupures;
	for (int32 Roue = 0; Roue < NombreRoues; ++Roue)
	{
		Traces[Roue].Couper();
		GlissementLisse[Roue] = 0.f;
		bFumee[Roue] = false;
		UNiagaraComponent* Fumee = GetFumee(Roue);
		if (Fumee && bFumeeEmise[Roue])
		{
			Fumee->Deactivate();
		}
		bFumeeEmise[Roue] = false;
	}
}

void UHotPointEffetsVoiture::ToutEteindre()
{
	using namespace HotPointEffetsVoiturePrive;
	bEffetsEteints = true;
	Couper();
	NiveauTurbo = 0.f;
	FeuxArriere = E.feux_intensite;
	UNiagaraComponent* Feu = Flamme.Get();
	if (IsValid(Feu) && bFlammeEmise)
	{
		Feu->Deactivate();
	}
	bFlammeEmise = false;
	CacherBoost();
	bPoliceEnService = false;
	bHalosAllumes = false;
	for (const TObjectPtr<USpotLightComponent>& Lumiere : Lumieres)
	{
		Montrer(Lumiere.Get(), false);
	}
	for (const TObjectPtr<UStaticMeshComponent>& Halo : Halos)
	{
		Montrer(Halo.Get(), false);
	}
	ForceFlash = 0.f;
}

void UHotPointEffetsVoiture::Choc(const FVector& Point, const FVector& Normale, float VitesseChocKmh)
{
	using namespace HotPointEffetsVoiturePrive;
	++ChocsRecus;
	AHotPointVoiture* Voiture = Cast<AHotPointVoiture>(GetOwner());
	if (!Voiture || Voiture->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!bPreparation)
	{
		Preparer(*Voiture);
	}
	UHotPointTracesPneus* Monde = MondeEffets.Get();
	if (!bPret || !Monde || !Monde->EffetsEnService())
	{
		return;
	}
	// petite ou grosse gerbe selon la vitesse du choc ; au plus une par etincelles_fenetre_s
	const EHotPointEtincelles Gerbe = HotPointEffetsCalcul::Etincelles(VitesseChocKmh, E);
	const double Maintenant = Voiture->GetWorld()->GetTimeSeconds();
	if (Gerbe == EHotPointEtincelles::Aucune || !HotPointEffetsCalcul::EtincellesPermises(static_cast<float>(Maintenant - DernieresEtincelles), E))
	{
		return;
	}
	DernieresEtincelles = Maintenant;
	DerniereGerbe = Gerbe;
	DernierChoc = Point;
	GerbesGrosses += Gerbe == EHotPointEtincelles::Grosses ? 1 : 0;
	GerbesPetites += Gerbe == EHotPointEtincelles::Petites ? 1 : 0;
	UNiagaraSystem* Systeme = Monde->GetEtincelles();
	if (!Systeme)
	{
		return;
	}
	// une gerbe prise dans la réserve de Niagara, rendue toute seule à la fin ; tournée selon la normale (vers la voiture)
	UNiagaraComponent* Composant = UNiagaraFunctionLibrary::SpawnSystemAtLocation(Voiture, Systeme, Point, Normale.Rotation(), FVector(1.0), true, true,
		ENCPoolMethod::AutoRelease, false);
	if (Composant)
	{
		Composant->SetVariableBool(ParamGrosses, Gerbe == EHotPointEtincelles::Grosses);
		Composant->SetVariableFloat(ParamVitesseChoc, VitesseChocKmh);
		Composant->SetVariableVec3(ParamVitesseVoiture, Voiture->GetVelocity());
		++GerbesPosees;
	}
}
