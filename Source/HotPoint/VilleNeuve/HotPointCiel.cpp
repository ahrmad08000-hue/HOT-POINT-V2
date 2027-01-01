// L'heure et la météo de la ville neuve : voir HotPointCiel.h.
// En-têtes 5.8 vérifiés : Engine/Classes/Components/DirectionalLightComponent.h, SkyLightComponent.h,
// ExponentialHeightFogComponent.h (SetFogDensity), VolumetricCloudComponent.h (SetMaterial), Kismet/KismetMaterialLibrary.h.

#include "VilleNeuve/HotPointCiel.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "VilleNeuve/HotPointImage.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UObjectIterator.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "InputCoreTypes.h"
#include "Engine/StreamableManager.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/UnrealType.h"

// la matière des nuages changée en jeu (instance dynamique) : coupée par défaut, elle fait planter la carte graphique (05/11)
static TAutoConsoleVariable<int32> CVarNuagesDynamiques(TEXT("HotPoint.Ciel.NuagesDynamiques"), 0,
	TEXT("1 : la couverture des nuages suit la météo (instance dynamique de la matière des nuages) ; 0 : nuages fixes"));

// ---- ciel Good SKY (S15, 13/11) : pack du créateur, branché par les noms de ses réglages et fonctions (réflexion d'Unreal :
// UObject::FindFunction, ProcessEvent, TFieldIterator ; Runtime/CoreUObject/Public/UObject/Object.h, UnrealType.h), sans
// dépendance de compilation au pack. Mode 2 (par défaut) : il reçoit l'heure du serveur ; mode 1 : il suit notre soleil (essai du 13/11 : la nuit, il prend la lune pour le soleil et reste en plein jour).
static TAutoConsoleVariable<int32> CVarGoodSky(TEXT("HotPoint.Ciel.GoodSky"), 2,
	TEXT("Ciel Good SKY : 0 = ancien ciel (nuages en volume du moteur), 1 = Good SKY suit notre soleil, 2 = Good SKY reçoit l'heure du serveur"));
static const TCHAR* CheminGoodSky = TEXT("/Game/GoodSkyV3/Blueprints/BP_GoodSkyV3.BP_GoodSkyV3_C");
// rendu cartoon (S15, 13/11, consigne §16) : post-traitement /Game/HotPoint/Style/MI_PP_Toon (lumière en 3 tons doux, trait fin) posé
// dans l'enveloppe de la carte de chaque machine qui dessine ; 0 = rendu normal ; changeable en pleine partie
static TAutoConsoleVariable<int32> CVarToon(TEXT("HotPoint.Rendu.Toon"), 2,
	TEXT("Rendu cartoon : 0 = normal, 1 = léger, 2 = moyen, 3 = fort (ombres colorées et silhouettes)"));
static const TCHAR* CheminsToon[] = { TEXT(""), TEXT("/Game/HotPoint/Style/MI_PP_Toon.MI_PP_Toon"),
	TEXT("/Game/HotPoint/Style/MI_PP_Toon_Moyen.MI_PP_Toon_Moyen"), TEXT("/Game/HotPoint/Style/MI_PP_Toon_Fort.MI_PP_Toon_Fort") };
// la lumière des 8 images du créateur (S15, 13/11 au soir ; STYLE.md §1, consigne §17-§18) : fin d'après-midi dorée, soleil chaud
// près de l'horizon, ombres violettes (lumière du ciel teintée), étalonnage doré (ombres froides, lumières chaudes), lumière rebondie
// plus forte (Lumen), léger flou lumineux ; appliqué sur chaque machine qui dessine, changeable en pleine partie
static TAutoConsoleVariable<int32> CVarLumiere(TEXT("HotPoint.Rendu.Lumiere"), 1,
	TEXT("Lumière : 0 = celle d'avant le 13/11 au soir, 1 = la lumière dorée des 8 images du créateur"));
// l'heure de départ de la partie (serveur) : 19 h = soleil à 20°, ombres longues (PositionSoleil) ; < 0 : celle posée sur la carte
static TAutoConsoleVariable<float> CVarHeureDepart(TEXT("HotPoint.Ciel.HeureDepart"), 19.f,
	TEXT("Heure de départ de la partie (serveur), 0-24 ; < 0 : celle posée sur la carte (HeureDeDepart)"));
// DA9 (01/01/2027) : 13 minutes de nuit dans une partie de 40 (décision du créateur) ; 0 : la durée posée sur la carte
static TAutoConsoleVariable<float> CVarMinutesParJour(TEXT("HotPoint.Ciel.MinutesParJour"), 0.f,
	TEXT("Durée d'une journée de jeu en minutes réelles (serveur) ; 0 : celle posée sur la carte (MinutesParJour)"));
// dosages de la lumière dorée, réglables en pleine partie (S15, 13/11, 19 h 40 : 1er essai trop poussé, ciel magenta et image
// orangée ; on règle en jeu, plusieurs versions dans un même lancement, sans recompiler)
namespace HotPointLumiere
{
	static TAutoConsoleVariable<float> ApresPluie(TEXT("HotPoint.Lumiere.ApresPluie"), 0.96f,
		TEXT("Eau restant au sol au lancement (0 : sec). Sans incidence sur la conduite."));
	static TAutoConsoleVariable<float> Rue(TEXT("HotPoint.Lumiere.Rue"), 1.f, TEXT("Éclairage des lampadaires (0 : disques au sol, 1 : normal)"));
	static TAutoConsoleVariable<int32> Relief(TEXT("HotPoint.Lumiere.Relief"), 1, TEXT("Éclairage adaptatif de la ville (0 : sans correction adaptative)"));
	static TAutoConsoleVariable<float> Saturation(TEXT("HotPoint.Lumiere.Saturation"), 1.08f, TEXT("Saturation de l'image (1 = neutre)"));
	static TAutoConsoleVariable<float> Contraste(TEXT("HotPoint.Lumiere.Contraste"), 1.03f, TEXT("Contraste (1 = neutre)"));
	static TAutoConsoleVariable<float> OmbresViolet(TEXT("HotPoint.Lumiere.OmbresViolet"), 0.06f, TEXT("Ombres tirées vers le violet (0 = neutre)"));
	static TAutoConsoleVariable<float> LumieresChaud(TEXT("HotPoint.Lumiere.LumieresChaud"), 0.046f, TEXT("Lumières tirées vers l'or (0 = neutre)"));
	static TAutoConsoleVariable<float> Bloom(TEXT("HotPoint.Lumiere.Bloom"), 0.8f, TEXT("Flou lumineux (bloom)"));
	static TAutoConsoleVariable<int32> Volume(TEXT("HotPoint.Lumiere.Volume"), 1, TEXT("Lumière rebondie tenue à jour après un saut (0 : non, des ruelles restent noires)"));
	static TAutoConsoleVariable<float> Rebond(TEXT("HotPoint.Lumiere.Rebond"), 1.25f, TEXT("Lumière rebondie (Lumen, 1 = neutre)"));
	static TAutoConsoleVariable<float> TempBas(TEXT("HotPoint.Lumiere.TempBas"), 4000.f, TEXT("Température du soleil à 5° (K)"));
	static TAutoConsoleVariable<float> TempHaut(TEXT("HotPoint.Lumiere.TempHaut"), 6200.f, TEXT("Température du soleil à 50° et plus (K)"));
	static TAutoConsoleVariable<float> CielViolet(TEXT("HotPoint.Lumiere.CielViolet"), 0.105f, TEXT("Lumière du ciel (ombres) tirée vers le violet, 0 à 0,5"));
	static TAutoConsoleVariable<float> CielForce(TEXT("HotPoint.Lumiere.CielForce"), 1.35f, TEXT("Force de la lumière du ciel le jour (avant : 1,25)"));
	static TAutoConsoleVariable<float> Exposition(TEXT("HotPoint.Lumiere.Exposition"), 0.f, TEXT("Éclaircit (+) ou assombrit (-) toute l'image le jour, en diaphragmes (T10)"));
	static TAutoConsoleVariable<float> SoleilForce(TEXT("HotPoint.Lumiere.SoleilForce"), 1.f, TEXT("Force du soleil (1 = celle de la carte ; T10)"));
	static TAutoConsoleVariable<float> NuagesPeints(TEXT("HotPoint.Lumiere.NuagesPeints"), 1.f, TEXT("Nuages peints : présence, 0 (aucun) à 1 (T10)"));
	static TAutoConsoleVariable<float> NuagesEclat(TEXT("HotPoint.Lumiere.NuagesEclat"), 1.6f, TEXT("Nuages peints : clarté en plein jour (T10)"));
	static TAutoConsoleVariable<float> CielBleu(TEXT("HotPoint.Lumiere.CielBleu"), 0.85f, TEXT("Bleu peint par-dessus le ciel du pack en plein jour, 0 à 1 (T10)"));
	static TAutoConsoleVariable<float> CielBleuEclat(TEXT("HotPoint.Lumiere.CielBleuEclat"), 1.f, TEXT("Clarté du bleu peint (T10)"));
	// TG1 B (26/12), la nuit de cible_6 : indigo et violet, sans vert vif (l'œil voit peu les couleurs la nuit) ; les lampes et les fenêtres,
	// dans les tons clairs, gardent leurs couleurs chaudes
	static TAutoConsoleVariable<float> NuitViolet(TEXT("HotPoint.Lumiere.NuitViolet"), 0.45f, TEXT("La nuit tirée vers le violet : lune, ciel, ombres (0 = neutre, 1 = fort)"));
	static TAutoConsoleVariable<float> NuitCouleurs(TEXT("HotPoint.Lumiere.NuitCouleurs"), 0.5f, TEXT("La nuit, couleurs gardées dans le sombre (1 = comme le jour)"));
	static TAutoConsoleVariable<float> NuitClarte(TEXT("HotPoint.Lumiere.NuitClarte"), 1.f, TEXT("La nuit, force de la lumière du ciel (1 = celle d'avant)"));
	// 26/12 (créateur : « trop coloré, pas assez naturel ») : l'air entre l'œil et le lointain, les nuages sans liseré peint, clairs la nuit
	static TAutoConsoleVariable<float> Air(TEXT("HotPoint.Lumiere.Air"), 1.f, TEXT("Brume de distance (1 = celle d'avant ; plus : le lointain pâlit)"));
	static TAutoConsoleVariable<float> NuagesNaturel(TEXT("HotPoint.Lumiere.NuagesNaturel"), 1.f, TEXT("Nuages : 0 = peints (rose, liseré), 1 = naturels"));
	static TAutoConsoleVariable<float> NuagesNuit(TEXT("HotPoint.Lumiere.NuagesNuit"), 1.28f, TEXT("Clarté des nuages la nuit (lune et lumières de la ville)"));
	static TAutoConsoleVariable<float> CielVif(TEXT("HotPoint.Lumiere.CielVif"), 1.f, TEXT("Couleur du ciel peint (1 = vive, 0 = grise)"));
	static TAutoConsoleVariable<int32> NuagesMin(TEXT("HotPoint.Lumiere.NuagesMin"), 2, TEXT("Cran de nuages minimum de Good SKY"));
	// TG3 (26/12) : le ciel que l'on voit éclaire la ville et se reflète (image HDR capturée en direct) ; dosages de l'image finale
	static TAutoConsoleVariable<int32> CielImage(TEXT("HotPoint.Lumiere.CielImage"), 1, TEXT("1 : le ciel peint éclaire la ville et s'y reflète ; 0 : celui du pack, caché derrière"));
	// le bleu peint est bien plus vif qu'un vrai ciel : tel quel, il bleuit la route (photos du 26/12, 19 h)
	static TAutoConsoleVariable<float> CielImageNeutre(TEXT("HotPoint.Lumiere.CielImageNeutre"), 0.8f, TEXT("Lumière du ciel peint en plein jour : 0 = son bleu vif, 1 = grise"));
	static TAutoConsoleVariable<float> CielImageNuit(TEXT("HotPoint.Lumiere.CielImageNuit"), 5.f, TEXT("La nuit, force de la lumière du ciel peint (il est bien plus sombre que l'ancien ciel)"));
	static TAutoConsoleVariable<float> Contact(TEXT("HotPoint.Lumiere.Contact"), 12.f, TEXT("Ombres de contact du soleil : longueur en cm (0 : aucune)"));
	static TAutoConsoleVariable<float> ContactForce(TEXT("HotPoint.Lumiere.ContactForce"), 0.65f, TEXT("Ombres de contact : force, 0 à 1"));
	static TAutoConsoleVariable<float> Flou(TEXT("HotPoint.Lumiere.Flou"), 0.25f, TEXT("Flou de mouvement à pied, vue de dos (la voiture et l'arme ont leur propre réglage)"));
	static TAutoConsoleVariable<float> FilmPente(TEXT("HotPoint.Lumiere.FilmPente"), 0.88f, TEXT("Courbe cinéma : pente (moteur : 0,88)"));
	static TAutoConsoleVariable<float> FilmPied(TEXT("HotPoint.Lumiere.FilmPied"), 0.55f, TEXT("Courbe cinéma : ombres (moteur : 0,55)"));
	static TAutoConsoleVariable<float> FilmEpaule(TEXT("HotPoint.Lumiere.FilmEpaule"), 0.26f, TEXT("Courbe cinéma : hautes lumières (moteur : 0,26)"));
	static TAutoConsoleVariable<float> DecalageCiel(TEXT("HotPoint.Lumiere.DecalageCiel"), -1.5f,
		TEXT("Heures ajoutées à l'heure envoyée à Good SKY (négatif : ciel encore bleu quand le soleil est déjà bas)"));
}
bool FHotPointVolumeLumiere::Avancer(const FVector& Camera, double Maintenant)
{
	const bool bMouvement = FVector::Dist(Camera, Dernier) > SautCm;
	const bool bArrivee = bReste && Maintenant - Quand >= ArriveeS;
	if (!bMouvement && !bArrivee)
	{
		return false;
	}
	bReste = bMouvement;
	Dernier = Camera;
	Quand = Maintenant;
	return true;
}

namespace HotPointGoodSky
{
	/** Appelle la fonction Nom de l'objet si elle existe ; Valeur va dans son premier paramètre d'entrée (nombre, octet ou
	 *  énumération ; ignorée sans paramètre). Vrai si la fonction existe. */
	static bool Appeler(UObject* Objet, const TCHAR* Nom, double Valeur = 0.0)
	{
		UFunction* F = Objet ? Objet->FindFunction(FName(Nom)) : nullptr;
		if (!F)
		{
			return false;
		}
		TArray<uint8> Params;
		Params.SetNumZeroed(FMath::Max<int32>(F->ParmsSize, 1));
		bool bRempli = false;
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Params.GetData());
			if (bRempli || It->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm))
			{
				continue;
			}
			void* Ptr = It->ContainerPtrToValuePtr<void>(Params.GetData());
			if (FEnumProperty* E = CastField<FEnumProperty>(*It))
			{
				E->GetUnderlyingProperty()->SetIntPropertyValue(Ptr, static_cast<int64>(Valeur));
				bRempli = true;
			}
			else if (FNumericProperty* Num = CastField<FNumericProperty>(*It))
			{
				if (Num->IsFloatingPoint()) { Num->SetFloatingPointPropertyValue(Ptr, Valeur); }
				else { Num->SetIntPropertyValue(Ptr, static_cast<int64>(Valeur)); }
				bRempli = true;
			}
			else if (FBoolProperty* B = CastField<FBoolProperty>(*It))
			{
				B->SetPropertyValue(Ptr, Valeur != 0.0);
				bRempli = true;
			}
		}
		Objet->ProcessEvent(F, Params.GetData());
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Params.GetData());
		}
		return true;
	}

	/** L'énumération du premier paramètre d'entrée de la fonction Nom (nulle si elle n'en a pas). */
	static UEnum* EnumDe(UObject* Objet, const TCHAR* Nom)
	{
		UFunction* F = Objet ? Objet->FindFunction(FName(Nom)) : nullptr;
		if (!F)
		{
			return nullptr;
		}
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (const FEnumProperty* E = CastField<FEnumProperty>(*It)) { return E->GetEnum(); }
			if (const FByteProperty* B = CastField<FByteProperty>(*It)) { return B->Enum; }
		}
		return nullptr;
	}

	/** L'indice de la première valeur dont le nom affiché contient l'un des mots (sans casse) ; -1 sinon. */
	static int32 Chercher(const UEnum* E, std::initializer_list<const TCHAR*> Mots)
	{
		for (int32 I = 0; E && I < E->NumEnums() - 1; ++I)
		{
			const FString Affiche = E->GetDisplayNameTextByIndex(I).ToString();
			for (const TCHAR* Mot : Mots)
			{
				if (Affiche.Contains(Mot, ESearchCase::IgnoreCase)) { return I; }
			}
		}
		return -1;
	}

	static FString Valeurs(const UEnum* E)
	{
		FString T;
		for (int32 I = 0; E && I < E->NumEnums() - 1; ++I)
		{
			T += FString::Printf(TEXT("%s%d=%s"), I ? TEXT(", ") : TEXT(""), I, *E->GetDisplayNameTextByIndex(I).ToString());
		}
		return T;
	}
}

namespace HotPointCiel
{
	static constexpr float Lever = 6.5f;
	static constexpr float Coucher = 20.5f;
	static constexpr float HauteurMidi = 62.f;
	static constexpr float ProfondeurNuit = 30.f;
}

FHotPointMeteo FHotPointMeteo::Melange(const FHotPointMeteo& A, const FHotPointMeteo& B, float T)
{
	const float U = FMath::Clamp(T, 0.f, 1.f);
	FHotPointMeteo M = U < 0.5f ? A : B;
	M.Nuages = FMath::Lerp(A.Nuages, B.Nuages, U);
	M.DensiteNuages = FMath::Lerp(A.DensiteNuages, B.DensiteNuages, U);
	M.Brume = FMath::Lerp(A.Brume, B.Brume, U);
	M.Soleil = FMath::Lerp(A.Soleil, B.Soleil, U);
	M.Ciel = FMath::Lerp(A.Ciel, B.Ciel, U);
	M.Pluie = FMath::Lerp(A.Pluie, B.Pluie, U);
	M.Humidite = FMath::Lerp(A.Humidite, B.Humidite, U);
	M.Eclairs = FMath::Lerp(A.Eclairs, B.Eclairs, U);
	M.Exposition = FMath::Lerp(A.Exposition, B.Exposition, U);
	M.Gris = FMath::Lerp(A.Gris, B.Gris, U);
	return M;
}

AHotPointCiel::AHotPointCiel()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(2.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	RideauPluie = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RideauPluie"));
	RideauPluie->SetupAttachment(RootComponent);
	RideauPluie->SetUsingAbsoluteLocation(true);
	RideauPluie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RideauPluie->SetCastShadow(false);
	RideauPluie->SetVisibility(false);
	RideauPluie->SetWorldScale3D(FVector(30.f, 30.f, 40.f));     // cylindre du moteur (1 m) : 30 m de large, 40 m de haut
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylindre(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (Cylindre.Succeeded())
	{
		RideauPluie->SetStaticMesh(Cylindre.Object);
	}
	// T10 : la voûte des nuages peints ; ni ombre ni lumière rebondie, dessinée avant les autres transparences (eau, vitres, pluie)
	VouteNuages = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VouteNuages"));
	VouteNuages->SetupAttachment(RootComponent);
	VouteNuages->SetUsingAbsoluteLocation(true);
	VouteNuages->SetUsingAbsoluteRotation(true);
	VouteNuages->SetUsingAbsoluteScale(true);
	VouteNuages->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VouteNuages->SetCastShadow(false);
	VouteNuages->SetAffectDynamicIndirectLighting(false);
	VouteNuages->SetAffectDistanceFieldLighting(false);
	VouteNuages->SetTranslucentSortPriority(-1000);
	VouteNuages->SetVisibility(false);
	VouteNuages->SetRelativeScale3D(FVector(19700.f));    // dôme du pack (rayon 16,4 km) x 0,6 ; repris sur le vrai dôme à son arrivée
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sphere.Succeeded())
	{
		VouteNuages->SetStaticMesh(Sphere.Object);
	}
	// TG3 : le même ciel, opaque, vu seulement par la lumière du ciel. Le moteur n'y capture que les matières « Is Sky », forcément
	// opaques (MaterialShared.cpp l.6681) : la voûte transparente n'éclairait donc rien et ne se reflétait nulle part.
	VouteEclairage = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VouteEclairage"));
	VouteEclairage->SetupAttachment(VouteNuages);
	VouteEclairage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VouteEclairage->SetCastShadow(false);
	VouteEclairage->SetRelativeScale3D(FVector(1.02f));      // derrière la voûte transparente
	VouteEclairage->SetAffectDynamicIndirectLighting(false);
	VouteEclairage->SetAffectDistanceFieldLighting(false);
	VouteEclairage->bRenderInMainPass = false;
	VouteEclairage->bRenderInDepthPass = false;
	VouteEclairage->bVisibleInRealTimeSkyCaptures = true;
	VouteEclairage->SetVisibility(false);
	if (Sphere.Succeeded())
	{
		VouteEclairage->SetStaticMesh(Sphere.Object);
	}
}

void AHotPointCiel::PositionSoleil(float Heure, float& Elevation, float& Azimut)
{
	using namespace HotPointCiel;
	const float H = FMath::Fmod(FMath::Fmod(Heure, 24.f) + 24.f, 24.f);
	const float Jour = Coucher - Lever;
	if (H >= Lever && H <= Coucher)
	{
		const float T = (H - Lever) / Jour;
		Elevation = HauteurMidi * FMath::Sin(PI * T);
		Azimut = 110.f + 140.f * T;                                 // est-sud-est -> sud -> ouest-sud-ouest : il se couche sur la mer
	}
	else
	{
		const float Nuit = 24.f - Jour;
		const float T = FMath::Fmod(H - Coucher + 24.f, 24.f) / Nuit;
		Elevation = -ProfondeurNuit * FMath::Sin(PI * T);
		Azimut = FMath::Fmod(250.f + 220.f * T, 360.f);              // par le nord, sous l'horizon
	}
}

float AHotPointCiel::HeureA(float HeureRef, double TempsRef, double Maintenant, float MinutesJour)
{
	const double HeuresParSeconde = 24.0 / (FMath::Max(1.f, MinutesJour) * 60.0);
	const double H = HeureRef + (Maintenant - TempsRef) * HeuresParSeconde;
	return static_cast<float>(FMath::Fmod(FMath::Fmod(H, 24.0) + 24.0, 24.0));
}

TArray<FHotPointMeteo> AHotPointCiel::MeteosParDefaut()
{
	auto Une = [](const TCHAR* Nom, float Poids, float Nuages, float Densite, float Brume, float Soleil, float Ciel, float Pluie,
		float Humidite, float Eclairs, float Min, float Max, float Exposition, float Gris)
	{
		FHotPointMeteo M;
		M.Nom = Nom; M.Poids = Poids; M.Nuages = Nuages; M.DensiteNuages = Densite; M.Brume = Brume; M.Soleil = Soleil;
		M.Ciel = Ciel; M.Pluie = Pluie; M.Humidite = Humidite; M.Eclairs = Eclairs; M.DureeMinH = Min; M.DureeMaxH = Max;
		M.Exposition = Exposition; M.Gris = Gris;
		return M;
	};
	return {
		Une(TEXT("SOLEIL"), 5.f, -0.15f, 1.0f, 0.0026f, 1.0f, 1.0f, 0.f, 0.f, 0.f, 1.667f, 4.167f, 0.f, 0.f),   // moins laiteux (juges du 06/11)
		Une(TEXT("NUAGEUX"), 3.f, 0.35f, 1.2f, 0.008f, 0.5f, 0.75f, 0.f, 0.f, 0.f, 0.833f, 2.083f, -0.5f, 0.55f),
		Une(TEXT("PLUIE"), 2.f, 0.6f, 1.5f, 0.018f, 0.05f, 0.62f, 0.7f, 1.f, 0.f, 0.625f, 1.667f, -1.1f, 0.9f),
		Une(TEXT("ORAGE"), 1.f, 0.8f, 1.8f, 0.025f, 0.03f, 0.42f, 1.f, 1.f, 1.f, 0.417f, 1.042f, -1.7f, 1.f),
		Une(TEXT("BROUILLARD"), 1.f, 0.25f, 1.0f, 0.09f, 0.4f, 0.7f, 0.f, 0.3f, 0.f, 0.417f, 1.25f, -0.3f, 0.6f),
	};
}

TArray<FHotPointMeteo> AHotPointCiel::LireMeteos(const FString& Csv)
{
	TArray<FHotPointMeteo> Sortie;
	TArray<FString> Lignes;
	Csv.ParseIntoArrayLines(Lignes, true);
	if (Lignes.Num() < 2)
	{
		return Sortie;
	}
	TArray<FString> Tete;
	Lignes[0].ParseIntoArray(Tete, TEXT(","), false);
	for (int32 i = 1; i < Lignes.Num(); ++i)
	{
		TArray<FString> V;
		Lignes[i].ParseIntoArray(V, TEXT(","), false);
		if (V.Num() != Tete.Num() || V[0].IsEmpty())
		{
			continue;
		}
		auto Lire = [&](const TCHAR* Col, float Defaut)
		{
			const int32 k = Tete.IndexOfByKey(FString(Col));
			return k == INDEX_NONE ? Defaut : FCString::Atof(*V[k]);
		};
		FHotPointMeteo M;
		M.Nom = FName(*V[0].TrimStartAndEnd());
		M.Poids = Lire(TEXT("poids"), 1.f);
		M.Nuages = Lire(TEXT("nuages"), 0.f);
		M.DensiteNuages = Lire(TEXT("densite_nuages"), 1.f);
		M.Brume = Lire(TEXT("brume"), 0.0045f);
		M.Soleil = Lire(TEXT("soleil"), 1.f);
		M.Ciel = Lire(TEXT("ciel"), 1.f);
		M.Pluie = Lire(TEXT("pluie"), 0.f);
		M.Humidite = Lire(TEXT("humidite"), 0.f);
		M.Eclairs = Lire(TEXT("eclairs"), 0.f);
		M.DureeMinH = Lire(TEXT("duree_min_h"), 2.f);
		M.DureeMaxH = Lire(TEXT("duree_max_h"), 6.f);
		M.Exposition = Lire(TEXT("exposition"), 0.f);
		M.Gris = Lire(TEXT("gris"), 0.f);
		Sortie.Add(M);
	}
	return Sortie;
}

void AHotPointCiel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCiel, MinutesParJour);
	DOREPLIFETIME(AHotPointCiel, HeureReference);
	DOREPLIFETIME(AHotPointCiel, TempsReference);
	DOREPLIFETIME(AHotPointCiel, MeteoAvant);
	DOREPLIFETIME(AHotPointCiel, MeteoApres);
	DOREPLIFETIME(AHotPointCiel, DebutTransition);
	DOREPLIFETIME(AHotPointCiel, ProchainChangement);
	DOREPLIFETIME(AHotPointCiel, DureeTransition);
	DOREPLIFETIME(AHotPointCiel, EauDepart);
}

double AHotPointCiel::Maintenant() const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.0;
	}
	const AGameStateBase* Etat = Monde->GetGameState();
	return Etat ? Etat->GetServerWorldTimeSeconds() : Monde->GetTimeSeconds();
}

float AHotPointCiel::HeureActuelle() const
{
	return HeureA(HeureReference, TempsReference, Maintenant(), MinutesParJour);
}

FString AHotPointCiel::TexteHeure(float Heure)
{
	const int32 Minutes = FMath::FloorToInt(FMath::Fmod(FMath::Fmod(Heure, 24.f) + 24.f, 24.f) * 60.f) % (24 * 60);
	return FString::Printf(TEXT("%02d:%02d"), Minutes / 60, Minutes % 60);
}

void AHotPointCiel::PoserHorloge()
{
	UWorld* Monde = GetWorld();
	if (Horloge.IsValid() || !Monde || !Monde->IsGameWorld() || GetNetMode() == NM_DedicatedServer || !FSlateApplication::IsInitialized())
	{
		return;
	}
	UGameViewportClient* Vue = Monde->GetGameViewport();
	if (!Vue)
	{
		return;
	}
	TWeakObjectPtr<AHotPointCiel> Moi(this);
	Horloge = SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 22.f, 34.f, 0.f))
		.Visibility(EVisibility::HitTestInvisible)
		[
			SNew(STextBlock)
			.Text_Lambda([Moi]() { return FText::FromString(Moi.IsValid() ? TexteHeure(Moi->HeureActuelle()) : FString()); })
			.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 26))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.92f))
			.ShadowOffset(FVector2D(1.5f, 1.5f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.65f))
		];
	Vue->AddViewportWidgetContent(Horloge.ToSharedRef(), 8);
}

void AHotPointCiel::RetirerHorloge()
{
	if (!Horloge.IsValid())
	{
		return;
	}
	if (UWorld* Monde = GetWorld())
	{
		if (UGameViewportClient* Vue = Monde->GetGameViewport())
		{
			Vue->RemoveViewportWidgetContent(Horloge.ToSharedRef());
		}
	}
	Horloge.Reset();
}

void AHotPointCiel::EndPlay(const EEndPlayReason::Type Raison)
{
	MasquerHalos(false);
	RetirerHorloge();
	if (GoodSky)
	{
		GoodSky->Destroy();
		GoodSky = nullptr;
	}
	Super::EndPlay(Raison);
}

FHotPointMeteo AHotPointCiel::MeteoActuelle() const
{
	if (Meteos.Num() == 0)
	{
		return FHotPointMeteo();
	}
	const FHotPointMeteo& A = Meteos[FMath::Min<int32>(MeteoAvant, Meteos.Num() - 1)];
	const FHotPointMeteo& B = Meteos[FMath::Min<int32>(MeteoApres, Meteos.Num() - 1)];
	const float T = DureeTransition <= 0.f ? 1.f : static_cast<float>((Maintenant() - DebutTransition) / DureeTransition);
	return FHotPointMeteo::Melange(A, B, FMath::SmoothStep(0.f, 1.f, T));
}

/**
 * Les lampes d'intérieur des maisons (« VN_Kit_* », 5 m de portée) n'avaient aucune distance limite : quatre d'entre elles refaisaient
 * leurs ombres depuis l'autre bout de la ville, 5,2 ms par image sur la colline (27/12). Même limite que les lampes des commerces ;
 * au-delà, une lampe aussi courte n'éclaire plus rien de visible.
 */
static void LimiterPetitesLampes(UWorld* Monde)
{
	// 27/12 : à 35 m et 8 m de fondu, on voyait les boutiques s'allumer en marchant : plus loin, et bien plus progressif
	constexpr float PorteeMaxCm = 800.f, LoinCm = 5500.f, FonduCm = 2500.f;
	int32 Nombre = 0;
	for (TObjectIterator<UPointLightComponent> It; It; ++It)
	{
		UPointLightComponent* L = *It;
		if (L->GetWorld() == Monde && L->CastShadows && L->MaxDrawDistance <= 0.f && L->AttenuationRadius <= PorteeMaxCm)
		{
			// écrit directement : ces lampes sont « Static » dans la carte, et SetMaxDrawDistance ne fait rien sur elles
			L->MaxDrawDistance = LoinCm;
			L->MaxDistanceFadeRange = FonduCm;
			L->MarkRenderStateDirty();
			++Nombre;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("HotPointCiel : %d petites lampes éteintes au-delà de %.0f m"), Nombre, LoinCm / 100.f);
}

void AHotPointCiel::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		RepererLanternes();
		LimiterPetitesLampes(GetWorld());
	}
	PoserHorloge();
	PoserGoodSky();
	PoserNuagesPeints();
	FString Csv;
	const FString Chemin = FPaths::ProjectDir() / TEXT("Data/VilleNeuve/Meteo.csv");
	if (FFileHelper::LoadFileToString(Csv, *Chemin))
	{
		Meteos = LireMeteos(Csv);
	}
	if (Meteos.Num() == 0)
	{
		Meteos = MeteosParDefaut();
	}
	if (HasAuthority())
	{
		EauDepart = FMath::Clamp(HotPointLumiere::ApresPluie.GetValueOnGameThread(), 0.f, 1.f);
		if (CVarMinutesParJour.GetValueOnGameThread() > 0.f)
		{
			MinutesParJour = CVarMinutesParJour.GetValueOnGameThread();
		}
		const float HeureVoulue = CVarHeureDepart.GetValueOnGameThread();
		HeureReference = HeureVoulue >= 0.f ? FMath::Fmod(HeureVoulue, 24.f) : HeureDeDepart;
		TempsReference = Maintenant();
		MeteoAvant = MeteoApres = 0;                                // on commence au soleil (la première ligne)
		DureeTransition = DureeTransitionS;
		DebutTransition = TempsReference - DureeTransitionS;
		const FHotPointMeteo& M = Meteos[0];
		ProchainChangement = TempsReference + FMath::FRandRange(M.DureeMinH, M.DureeMaxH) * 3600.0 * MinutesParJour / 1440.0;
	}
	if (Etalonnage)
	{
		BiaisDeBase = Etalonnage->Settings.AutoExposureBias;
		ReglagesOrigine = Etalonnage->Settings;          // repère pour HotPoint.Rendu.Lumiere 0
	}
	if (Brume)
	{
		if (const UExponentialHeightFogComponent* B = Brume->FindComponentByClass<UExponentialHeightFogComponent>())
		{
			TeinteBrume = B->FogInscatteringLuminance;
			LueurBrume = B->DirectionalInscatteringLuminance;
		}
	}
	if (MatierePluie)
	{
		PluieDyn = UMaterialInstanceDynamic::Create(MatierePluie, this);
		RideauPluie->SetMaterial(0, PluieDyn);
	}
	if (Nuages && CVarNuagesDynamiques.GetValueOnGameThread() != 0)
	{
		if (UVolumetricCloudComponent* C = Nuages->FindComponentByClass<UVolumetricCloudComponent>())
		{
			if (UMaterialInterface* Mat = C->GetMaterial())
			{
				NuagesDyn = UMaterialInstanceDynamic::Create(Mat, this);
				C->SetMaterial(NuagesDyn);
			}
		}
	}
	if (Nuages && !NuagesDyn)
	{
		if (const UVolumetricCloudComponent* C = Nuages->FindComponentByClass<UVolumetricCloudComponent>())
		{
			NuagesClairs = C->GetMaterial();
		}
	}
}

void AHotPointCiel::ChoisirSuivante(double Quand)
{
	float Total = 0.f;
	for (int32 i = 0; i < Meteos.Num(); ++i)
	{
		Total += i == MeteoApres ? 0.f : Meteos[i].Poids;
	}
	float Tirage = FMath::FRandRange(0.f, FMath::Max(Total, 0.001f));
	uint8 Choix = MeteoApres;
	for (int32 i = 0; i < Meteos.Num(); ++i)
	{
		if (i == MeteoApres)
		{
			continue;
		}
		Tirage -= Meteos[i].Poids;
		if (Tirage <= 0.f)
		{
			Choix = static_cast<uint8>(i);
			break;
		}
	}
	MeteoAvant = MeteoApres;
	MeteoApres = Choix;
	DebutTransition = Quand;
	DureeTransition = DureeTransitionS;
	const FHotPointMeteo& M = Meteos[Choix];
	ProchainChangement = Quand + FMath::FRandRange(M.DureeMinH, M.DureeMaxH) * 3600.0 * MinutesParJour / 1440.0;
}

void AHotPointCiel::ForcerHeure(float Heure)
{
	if (!HasAuthority())
	{
		return;
	}
	HeureReference = FMath::Fmod(FMath::Max(0.f, Heure), 24.f);
	TempsReference = Maintenant();
}

void AHotPointCiel::ForcerMeteo(FName Nom, float DureeS)
{
	if (!HasAuthority())
	{
		return;
	}
	const int32 k = Meteos.IndexOfByPredicate([&](const FHotPointMeteo& M) { return M.Nom == Nom; });
	if (k == INDEX_NONE)
	{
		return;
	}
	MeteoAvant = MeteoApres;
	MeteoApres = static_cast<uint8>(k);
	DebutTransition = Maintenant();
	DureeTransition = DureeS < 0.f ? DureeTransitionS : DureeS;
	if (DureeTransition <= 0.f) { EauDepart = 0.f; } // Un ordre instantané remplace les conditions de départ.
	ProchainChangement = DebutTransition + FMath::FRandRange(Meteos[k].DureeMinH, Meteos[k].DureeMaxH) * 3600.0 * MinutesParJour / 1440.0;
}

void AHotPointCiel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && Meteos.Num() > 1 && Maintenant() >= ProchainChangement)
	{
		ChoisirSuivante(Maintenant());
	}
	// bascule en pleine partie (comparaison avant / après, retour en arrière) : HotPoint.Ciel.GoodSky 0, 1 ou 2
	const int32 ModeGoodSky = CVarGoodSky.GetValueOnGameThread();
	if (GoodSky && ModeGoodSky != ModeGoodSkyPose)
	{
		GoodSky->Destroy();
		GoodSky = nullptr;
		ChargementGoodSky.Reset();
		if (Nuages)
		{
			Nuages->SetActorHiddenInGame(false);
		}
	}
	if (!GoodSky && ModeGoodSky != 0 && !ChargementGoodSky.IsValid())
	{
		PoserGoodSky();
	}
	// F8 (essai du créateur, 13/11) : fait défiler les niveaux 0, 1, 2, 3 du rendu cartoon sur cette machine, niveau affiché 2 s
	// (F1-F5 et F9 sont pris par Unreal, F7 par le personnage : HotPointPersonnage.cpp)
	if (GetNetMode() != NM_DedicatedServer)
	{
		APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		if (PC && PC->IsLocalController() && PC->WasInputKeyJustPressed(EKeys::F8))
		{
			const int32 Suivant = (FMath::Clamp(CVarToon.GetValueOnGameThread(), 0, 3) + 1) % 4;
			CVarToon.AsVariable()->Set(Suivant, ECVF_SetByConsole);
			static const TCHAR* Noms[] = { TEXT("normal"), TEXT("LÉGER"), TEXT("MOYEN"), TEXT("FORT") };
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow, FString::Printf(TEXT("Rendu dessin animé : %d (%s)"), Suivant, Noms[Suivant]));
			}
		}
	}
	// lumière des 8 images : étalonnage posé ou retiré quand le réglage change (seulement les champs ci-dessous ; le reste, dont
	// l'exposition et le rendu cartoon, garde sa propre règle)
	const int32 Lumiere = (GetNetMode() == NM_DedicatedServer || !Etalonnage) ? -1 : FMath::Clamp(CVarLumiere.GetValueOnGameThread(), 0, 1);
	const FVector4 Dosage(HotPointLumiere::Saturation.GetValueOnGameThread() * 3.f + HotPointLumiere::Contraste.GetValueOnGameThread() * 5.f,
		HotPointLumiere::OmbresViolet.GetValueOnGameThread() * 7.f + HotPointLumiere::LumieresChaud.GetValueOnGameThread() * 11.f,
		HotPointLumiere::Bloom.GetValueOnGameThread() * 13.f + HotPointLumiere::Rebond.GetValueOnGameThread() * 17.f, double(Lumiere));
	if (Lumiere >= 0 && (Lumiere != LumierePosee || !Dosage.Equals(DosagePose, 1e-4)))
	{
		FPostProcessSettings& P = Etalonnage->Settings;
		const FPostProcessSettings& O = ReglagesOrigine;
		const bool D = Lumiere == 1;
		const double OV = HotPointLumiere::OmbresViolet.GetValueOnGameThread();
		const double LC = HotPointLumiere::LumieresChaud.GetValueOnGameThread();
		P.bOverride_ColorGainShadows = D || O.bOverride_ColorGainShadows;
		P.ColorGainShadows = D ? FVector4(1.0 - 0.6 * OV, 1.0 - OV, 1.0 + OV, 1.0) : O.ColorGainShadows;          // ombres violettes
		P.bOverride_ColorGainHighlights = D || O.bOverride_ColorGainHighlights;
		P.ColorGainHighlights = D ? FVector4(1.0 + LC, 1.0, 1.0 - 1.5 * LC, 1.0) : O.ColorGainHighlights;         // lumières dorées
		P.bOverride_ColorSaturation = D || O.bOverride_ColorSaturation;
		P.ColorSaturation = D ? FVector4(1.0, 1.0, 1.0, HotPointLumiere::Saturation.GetValueOnGameThread()) : O.ColorSaturation;
		P.bOverride_ColorContrast = D || O.bOverride_ColorContrast;
		P.ColorContrast = D ? FVector4(1.0, 1.0, 1.0, HotPointLumiere::Contraste.GetValueOnGameThread()) : O.ColorContrast;
		P.bOverride_BloomIntensity = D || O.bOverride_BloomIntensity;
		P.BloomIntensity = D ? HotPointLumiere::Bloom.GetValueOnGameThread() : O.BloomIntensity;                 // léger flou lumineux
		P.bOverride_IndirectLightingIntensity = D || O.bOverride_IndirectLightingIntensity;
		P.IndirectLightingIntensity = D ? HotPointLumiere::Rebond.GetValueOnGameThread() : O.IndirectLightingIntensity;   // rebond (Lumen)
		LumierePosee = Lumiere;
		DosagePose = Dosage;
	}
	// rendu cartoon : niveau posé ou changé quand le réglage change (matière chargée sans bloquer)
	const int32 Niveau = (GetNetMode() == NM_DedicatedServer || !Etalonnage) ? 0 : FMath::Clamp(CVarToon.GetValueOnGameThread(), 0, 3);
	if (Niveau != ToonNiveauPose && Etalonnage && (!ChargementToon.IsValid() || ChargementToon->HasLoadCompleted()))
	{
		auto Poser = [this, Niveau]()
		{
			UMaterialInterface* Nouvelle = Niveau > 0 ? Cast<UMaterialInterface>(FSoftObjectPath(CheminsToon[Niveau]).ResolveObject()) : nullptr;
			if (MatiereToon)
			{
				Etalonnage->Settings.WeightedBlendables.Array.RemoveAll([this](const FWeightedBlendable& W) { return W.Object == MatiereToon; });
			}
			MatiereToon = Nouvelle;
			if (MatiereToon)
			{
				Etalonnage->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, MatiereToon));
			}
			UE_LOG(LogTemp, Display, TEXT("HotPointCiel : cartoon %d, matière %s"), Niveau, *GetNameSafe(MatiereToon.Get()));
			ToonNiveauPose = Niveau;
		};
		if (Niveau > 0)
		{
			ChargementToon = UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(CheminsToon[Niveau]),
				FStreamableDelegate::CreateWeakLambda(this, Poser));
		}
		else
		{
			Poser();
		}
	}
	Appliquer(DeltaSeconds);
}

float AHotPointCiel::EauResiduelle(double Secondes, float Depart)
{
	// Le temps du serveur donne la même chaussée à une connexion tardive.
	return FMath::Max(0.f, FMath::Clamp(Depart, 0.f, 1.f) - static_cast<float>(FMath::Max(0.0, Secondes) / 300.0));
}

float AHotPointCiel::EvoluerHumidite(float Avant, float Cible, float Dt, bool bInstantane)
{
	Cible = FMath::Clamp(Cible, 0.f, 1.f);
	if (bInstantane) return Cible;
	const float Vitesse = Cible > Avant ? 1.f / 60.f : 1.f / 300.f;
	return FMath::FInterpConstantTo(Avant, Cible, FMath::Max(0.f, Dt), Vitesse);
}

void AHotPointCiel::Appliquer(float DeltaSeconds)
{
	float Elevation = 0.f, Azimut = 0.f;
	PositionSoleil(HeureActuelle(), Elevation, Azimut);
	const FHotPointMeteo M = MeteoActuelle();
	const double T = Maintenant();

	// éclairs (orage) : un flash bref, à des moments tirés au hasard sur chaque machine
	float Flash = 0.f;
	if (M.Eclairs > 0.5f)
	{
		if (T >= ProchainEclair)
		{
			++NumeroEclair;
			FinEclair = T + 0.32;
			ProchainEclair = T + FMath::FRandRange(6.0, 18.0);
		}
		// Attaque immédiate, puis extinction progressive sur la ville.
		Flash = float(FMath::SmoothStep(0.0, 0.28, FinEclair - T));
	}

	const float Jour = FMath::SmoothStep(-4.f, 6.f, Elevation);
	const bool bRelief = CVarLumiere.GetValueOnGameThread() == 1 && HotPointLumiere::Relief.GetValueOnGameThread() != 0;
	const float Clair = 1.f - FMath::Clamp(M.Gris, 0.f, 1.f);
	const float SoleilBas = Jour * Clair * (1.f - FMath::SmoothStep(7.f, 35.f, Elevation));
	const float Relief = bRelief ? Jour : 0.f;
	const float ReliefNuit = bRelief ? 1.f - Jour : 0.f;
	static const auto* Diffus = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.DiffuseIndirect.Allow"));
	const bool bSansLumen = CVarLumiere.GetValueOnGameThread() == 1 && Diffus && !Diffus->GetInt();
	if (Soleil)
	{
		if (UDirectionalLightComponent* L = Soleil->FindComponentByClass<UDirectionalLightComponent>())
		{
			const float Contact = FMath::Clamp(HotPointLumiere::Contact.GetValueOnGameThread(), 0.f, 200.f);
			const float ContactForce = FMath::Clamp(HotPointLumiere::ContactForce.GetValueOnGameThread(), 0.f, 1.f);
			if (GetNetMode() != NM_DedicatedServer && (!L->ContactShadowLengthInWS || L->ContactShadowLength != Contact || L->ContactShadowCastingIntensity != ContactForce))
			{
				L->ContactShadowLengthInWS = true;      // en cm, indépendant du champ de vision
				L->ContactShadowLength = Contact;
				L->ContactShadowCastingIntensity = ContactForce;
				L->MarkRenderStateDirty();
			}
			if (Elevation > -4.f)
			{
				// le soleil : la lumière part de sa position vers la ville
				// par pas de 0,25° (S15, 13/11) : sinon chaque image change le soleil et aucune ombre ne peut être gardée d'une image à l'autre
				const float Cap = Azimut + HotPointImage::SoleilTour();
				if (FMath::Abs(Elevation - SoleilElevation) >= 0.25f || FMath::Abs(FMath::FindDeltaAngleDegrees(Cap, SoleilAzimut)) >= 0.25f)
				{
					SoleilElevation = Elevation;
					SoleilAzimut = Cap;
					L->SetWorldRotation(FRotator(-FMath::Max(Elevation, 1.f), Cap + 180.f, 0.f));
				}
				const bool bDoree = CVarLumiere.GetValueOnGameThread() == 1;
				L->SetIntensity(LuxSoleil * Jour * M.Soleil * (bDoree ? FMath::Clamp(HotPointLumiere::SoleilForce.GetValueOnGameThread(), 0.2f, 4.f) : 1.f) + Flash * 20.f);
				// lumière dorée : TempBas près de l'horizon, TempHaut haut dans le ciel (HotPoint.Lumiere.*)
				L->SetLightColor(FLinearColor::White);
				L->SetTemperature(bDoree ? FMath::Lerp(HotPointLumiere::TempBas.GetValueOnGameThread(), HotPointLumiere::TempHaut.GetValueOnGameThread(),
						FMath::SmoothStep(8.f, 54.f, Elevation))
					: FMath::Lerp(5200.f, 6500.f, FMath::Clamp(Elevation / 35.f, 0.f, 1.f)));   // l'atmosphère rougit déjà
			}
			else
			{
				// la nuit : une lune froide, haute à l'opposé du soleil
				if (SoleilElevation > -500.f || FMath::Abs(FMath::FindDeltaAngleDegrees(Azimut, SoleilAzimut)) >= 0.25f)
				{
					SoleilElevation = -1000.f;      // la nuit : la lune, par pas aussi
					SoleilAzimut = Azimut;
					L->SetWorldRotation(FRotator(-40.f, Azimut, 0.f));
				}
				L->SetIntensity(LuxLune * (1.f - 0.7f * M.Gris) + Flash * 20.f);
				L->SetTemperature(9000.f);
				L->SetLightColor(FMath::Lerp(FLinearColor::White, FLinearColor(0.80f, 0.50f, 1.f), CVarLumiere.GetValueOnGameThread() == 1 ? FMath::Clamp(HotPointLumiere::NuitViolet.GetValueOnGameThread(), 0.f, 1.f) : 0.f));
			}
		}
	}
	if (LumiereCiel)
	{
		if (USkyLightComponent* S = LumiereCiel->FindComponentByClass<USkyLightComponent>())
		{
			const bool bDoree = CVarLumiere.GetValueOnGameThread() == 1;
			const bool bImage = VouteEclairage && VouteEclairage->GetVisibleFlag();
			// Le réglage de qualité du moteur garde la main sur le coût de la capture.
			if (bImage && !S->bRealTimeCapture && GetNetMode() != NM_DedicatedServer)
			{
				S->SetRealTimeCapture(true);
			}
			const float NuitImage = bImage ? FMath::Clamp(HotPointLumiere::CielImageNuit.GetValueOnGameThread(), 0.f, 30.f) : 1.f;
			const float Couvert = bImage ? 1.f + 0.4f * FMath::Clamp(M.Gris, 0.f, 1.f) : 1.f;     // sans soleil, les nuages éclairent seuls
			// Sans les occultations de Lumen, le ciel éclaire aussi les pièces fermées
			// et les rues à l'ombre. Réduire uniquement cet apport, jamais les feux.
			const float PartCiel = HotPointImage::PartCiel(bSansLumen, bRelief, Jour, M.Gris);
			S->SetIntensity(PartCiel * FMath::Lerp(CielNuit * NuitImage * (bDoree ? FMath::Clamp(HotPointLumiere::NuitClarte.GetValueOnGameThread(), 0.f, 4.f) : 1.f), bDoree ? FMath::Lerp(1.6f, HotPointLumiere::CielForce.GetValueOnGameThread(), FMath::SmoothStep(0.f, 18.f, Elevation)) : 1.25f, Jour) * M.Ciel * Couvert * (1.f + Relief * (0.09f + 0.15f * SoleilBas)) + Flash * 3.f);
			// ombres colorées (8 images) : la lumière du ciel, seule à éclairer les ombres, tire vers le violet
			// (couleur en FColor, 0 à 1 : LightComponentBase.h l.44 ; l'intensité plus forte compense le bleu-violet sous 1)
			const float V = FMath::Clamp(HotPointLumiere::CielViolet.GetValueOnGameThread(), 0.f, 0.5f);
			const FLinearColor Base = bDoree ? FLinearColor(1.f - V, 1.f - 1.4f * V, 1.f) : FLinearColor::White;
			// Le ciel débouche les façades à contre-jour sans blanchir le soleil.
			const FLinearColor Teinte = FMath::Lerp(Base, FLinearColor(1.f - V * 0.65f, 1.f - V * 0.35f, 1.f), Relief);
			const FLinearColor Ombre = bSansLumen ? FMath::Lerp(Teinte, FLinearColor(1.f,.87f,.71f), Jour * .7f) : Teinte;
			const FLinearColor TeinteNuit = FMath::Lerp(Ombre, FLinearColor(0.70f, 0.48f, 1.f), bDoree ? (1.f - Jour) * FMath::Clamp(HotPointLumiere::NuitViolet.GetValueOnGameThread(), 0.f, 1.f) : 0.f);
			if (!S->GetLightColor().Equals(TeinteNuit, 0.02f))
			{
				S->SetLightColor(TeinteNuit);
			}
		}
	}
	if (Brume)
	{
		if (UExponentialHeightFogComponent* B = Brume->FindComponentByClass<UExponentialHeightFogComponent>())
		{
			// Profondeur des rues au soleil rasant. La météo garde la main par temps couvert.
			B->SetFogDensity((M.Brume + Relief * Clair * (0.0016f + 0.0014f * SoleilBas)) * FMath::Clamp(HotPointLumiere::Air.GetValueOnGameThread(), 0.f, 10.f));
			const FLinearColor Gris(0.32f, 0.34f, 0.37f);
			// Le voile bleuté sépare les plans lointains sans affecter la rue devant le joueur.
			const FLinearColor Air = FMath::Lerp(TeinteBrume, FLinearColor(0.26f, 0.38f, 0.69f), 0.80f * Relief);
			const FLinearColor Voile = FMath::Lerp(FMath::Lerp(Air, Gris, M.Gris), FLinearColor(.12f, .18f, .33f), ReliefNuit);
			B->SetFogInscatteringColor(Voile * FMath::Lerp(BrumeNuit, 1.f, Jour));
			B->SetDirectionalInscatteringColor(LueurBrume * (1.f - M.Gris) * Jour * (1.f - .30f * Relief));
		}
	}
	if (Etalonnage)
	{
		FPostProcessSettings& Image = Etalonnage->Settings;
		const FPostProcessSettings& Initial = ReglagesOrigine;
		const bool bActif = Relief > 0.f;
		// Gamma limité aux ombres : garder le noir des silhouettes et le détail des tenues.
		Image.bOverride_ColorGammaShadows = bRelief || Initial.bOverride_ColorGammaShadows;
		Image.ColorGammaShadows = Initial.ColorGammaShadows;
		Image.ColorGammaShadows.W *= 1.f + ReliefNuit * (bSansLumen ? .085f + .035f * M.Gris : .035f);
		Image.bOverride_BloomThreshold = bActif || Initial.bOverride_BloomThreshold;
		Image.BloomThreshold = Initial.BloomThreshold;
		Image.bOverride_VignetteIntensity = bActif || Initial.bOverride_VignetteIntensity;
		Image.VignetteIntensity = Initial.VignetteIntensity;
		if (bActif)
		{
			Image.ColorGammaShadows.W *= 1.f + Relief * (0.070f + 0.045f * SoleilBas);
			// Réserver le halo aux reflets et aux sources, surtout sous la pluie.
			Image.BloomThreshold = FMath::Lerp(Initial.BloomThreshold, 1.35f - 0.55f * SoleilBas, Relief);
			Image.VignetteIntensity = FMath::Lerp(Initial.VignetteIntensity, 0.27f, Relief);
		}
		if (CVarLumiere.GetValueOnGameThread() == 1)
		{
			// la nuit : le sombre perd ses couleurs et tire vers le violet ; les tons clairs (lampes, fenêtres, enseignes) ne changent pas
			const double Nuit = 1.0 - Jour, V = Nuit * FMath::Clamp(HotPointLumiere::NuitViolet.GetValueOnGameThread(), 0.f, 1.f);
			const double Couleurs = FMath::Lerp(1.0, double(FMath::Clamp(HotPointLumiere::NuitCouleurs.GetValueOnGameThread(), 0.f, 1.5f)), Nuit);
			const double OV = HotPointLumiere::OmbresViolet.GetValueOnGameThread();
			Image.bOverride_ColorSaturationShadows = true;
			Image.ColorSaturationShadows = FVector4(1.0, 1.0, 1.0, Couleurs);
			Image.bOverride_ColorGainShadows = true;
			Image.ColorGainShadows = FVector4((1.0 - 0.6 * OV) * (1.0 + 0.10 * V), (1.0 - OV) * (1.0 - 0.28 * V), (1.0 + OV) * (1.0 + 0.30 * V), 1.0);
		}
		else
		{
			Image.bOverride_ColorSaturationShadows = Initial.bOverride_ColorSaturationShadows;
			Image.ColorSaturationShadows = Initial.ColorSaturationShadows;
			Image.bOverride_ColorGainShadows = Initial.bOverride_ColorGainShadows;
			Image.ColorGainShadows = Initial.ColorGainShadows;
		}
		// TG4 : volume commun aux vues de la ville.
		const bool bFilm = CVarLumiere.GetValueOnGameThread() == 1;
		HotPointImage::Appliquer(Image, Initial, bFilm, Jour, M.Gris, M.Humidite);
		// Réchauffer la pierre au soleil rasant, sans colorer le noir ni les nuits.
		const double Dore = HotPointLumiere::LumieresChaud.GetValueOnGameThread()
			+ .095 * Jour * Clair * (1.f - FMath::SmoothStep(8.f, 43.f, Elevation));
		Image.bOverride_ColorGainHighlights = bFilm || Initial.bOverride_ColorGainHighlights;
		Image.ColorGainHighlights = bFilm ? FVector4(1.0 + Dore, 1.0, 1.0 - 1.5 * Dore, 1.0) : Initial.ColorGainHighlights;
		Image.bOverride_FilmSlope = bFilm || Initial.bOverride_FilmSlope;
		Image.FilmSlope = bFilm ? HotPointLumiere::FilmPente.GetValueOnGameThread() : Initial.FilmSlope;
		Image.bOverride_FilmToe = bFilm || Initial.bOverride_FilmToe;
		Image.FilmToe = bFilm ? HotPointLumiere::FilmPied.GetValueOnGameThread() : Initial.FilmToe;
		Image.bOverride_FilmShoulder = bFilm || Initial.bOverride_FilmShoulder;
		Image.FilmShoulder = bFilm ? HotPointLumiere::FilmEpaule.GetValueOnGameThread() : Initial.FilmShoulder;
		Image.bOverride_MotionBlurAmount = bFilm || Initial.bOverride_MotionBlurAmount;
		Image.MotionBlurAmount = bFilm ? FMath::Clamp(HotPointLumiere::Flou.GetValueOnGameThread(), 0.f, 1.f) : Initial.MotionBlurAmount;
		// la nuit et le ciel couvert assombrissent l'image (sinon l'œil de la caméra s'habitue et tout reste clair)
		Etalonnage->Settings.bOverride_AutoExposureBias = true;
		// Compensation du supplément de lumière ambiante mesuré sur les vues DA7.
		const float Compensation = bSansLumen ? FMath::Lerp(.66f, .32f, Jour) : 0.f;
		Etalonnage->Settings.AutoExposureBias = BiaisDeBase - Compensation + FMath::Lerp(ExpositionNuit, 0.f, Jour) + M.Exposition + (bRelief ? 0.55f * M.Gris * (1.f - Jour) : 0.f) + Flash * 2.f
			+ (CVarLumiere.GetValueOnGameThread() == 1 ? Jour * FMath::Clamp(HotPointLumiere::Exposition.GetValueOnGameThread(), -2.f, 2.f) : 0.f);
	}
	if (GoodSky)
	{
		PiloterGoodSky(M, HeureActuelle());
	}
	else if (NuagesDyn)
	{
		NuagesDyn->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), M.Nuages);
		NuagesDyn->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"), M.DensiteNuages);
	}
	else if (Nuages && NuagesCouverts && NuagesClairs)
	{
		// deux matières fixes : ciel dégagé, ou couvert dès que la couverture dépasse 0,3 (nuageux 0,35, pluie 0,6, orage 0,8) ;
		// avant : il pleuvait sous un ciel bleu (planche météo du 06/11)
		const bool Couvert = M.Nuages > 0.3f || M.Pluie > 0.02f;      // jamais de pluie sous un ciel bleu (relecture du 06/11)
		if (Couvert != bNuagesCouverts)
		{
			if (UVolumetricCloudComponent* C = Nuages->FindComponentByClass<UVolumetricCloudComponent>())
			{
				C->SetMaterial(Couvert ? NuagesCouverts.Get() : NuagesClairs.Get());
				bNuagesCouverts = Couvert;
				UE_LOG(LogTemp, Log, TEXT("HotPointCiel : nuages %s (couverture %.2f, pluie %.2f)"),
					Couvert ? TEXT("couverts") : TEXT("clairs"), M.Nuages, M.Pluie);
			}
		}
	}
	PiloterNuagesPeints(M, Elevation, Jour);
	// le sol mouille vite sous la pluie et sèche lentement
	HumiditeMeteo = EvoluerHumidite(HumiditeMeteo, M.Humidite, DeltaSeconds, DureeTransition <= 0.f);
	// Une transition progressive conserve le séchage initial, même si le ciel change.
	HumiditeSol = FMath::Max(HumiditeMeteo, EauResiduelle(T, EauDepart));
	if (ParametresMeteo)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(this, ParametresMeteo, TEXT("Humidite"), HumiditeSol);
		UKismetMaterialLibrary::SetScalarParameterValue(this, ParametresMeteo, TEXT("Pluie"), M.Pluie);
		// fenêtres allumées (M_VN_Vitres) : dès le soir et par temps sombre
		UKismetMaterialLibrary::SetScalarParameterValue(this, ParametresMeteo, TEXT("Nuit"),
			FMath::Clamp(1.f - Jour + 0.15f * SoleilBas + 0.35f * M.Gris * (1.f - Jour * 0.5f), 0.f, 1.f));
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		// Allumage progressif au crépuscule et sous le ciel d'orage.
		const float Soir = 1.f - FMath::SmoothStep(-2.f, 14.f, Elevation);
		EclairerRue(DeltaSeconds, FMath::Lerp(Soir, 1.f, 0.45f * M.Gris * M.Gris));
	}
	// la lumière rebondie suit la caméra de cette machine (FHotPointVolumeLumiere) ; nom vérifié dans le moteur 5.9 (aide de la console)
	if (GetNetMode() != NM_DedicatedServer && HotPointLumiere::Volume.GetValueOnGameThread() != 0)
	{
		const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		static IConsoleVariable* Rafraichir = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AOGlobalDistanceFieldForceUpdateOnce"));
		if (Rafraichir && PC && PC->PlayerCameraManager && VolumeLumiere.Avancer(PC->PlayerCameraManager->GetCameraLocation(), GetWorld()->GetRealTimeSeconds()))
		{
			Rafraichir->Set(1, ECVF_SetByCode);
		}
	}
	// le rideau de pluie suit la caméra de cette machine
	const bool Pleut = M.Pluie > 0.02f && PluieDyn;
	RideauPluie->SetVisibility(Pleut);
	if (Pleut)
	{
		PluieDyn->SetScalarParameterValue(TEXT("Force"), M.Pluie);
		if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			if (PC->PlayerCameraManager)
			{
				RideauPluie->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation() - FVector(0.f, 0.f, 1500.f));
			}
		}
	}
}

// Repères peints de la ville côtière. Le kit place X le long de la façade, +Y vers la rue.
// On lit les pièces déjà posées, donc ni table parallèle ni modification de la carte partagée.
namespace HotPointFacades
{
	static TAutoConsoleVariable<int32> Actives(TEXT("HotPoint.Ville.Facades"), 1,
		TEXT("Au chargement : détails du centre et repères du front de mer (0 pour désactiver)"));

	struct FDecor
	{
		static constexpr int32 NbEnseignes = 6;
		TArray<FTransform> Fleurs, Lampes, Lierre, Chassis, Bois, Email, Enseignes[NbEnseignes];
		TArray<FTransform> Commerces, Noms[NbEnseignes * 4];
		TArray<TPair<FVector, int32>> Etals;
		TArray<FTransform> Vitrines, Sols;		// Sols : pièces où l'on entre (sol du kit), pas de faux étalage devant
		FBox BoiteSol = FBox(ForceInit);

		void Lire(UInstancedStaticMeshComponent& Source, FName Nom)
		{
			if (Nom == TEXT("SM_FAC_Int_Sol"))
			{
				BoiteSol = Source.GetStaticMesh()->GetBoundingBox().ExpandBy(FVector(0, 0, 500));
				for (int32 I = 0; I < Source.GetInstanceCount(); ++I)
				{
					FTransform T;
					if (Source.GetInstanceTransform(I, T, true)) Sols.Add(T);
				}
				return;
			}
			const bool bVolets = Nom == TEXT("SM_FAC_Etage_Fenetre_Volets");
			const bool bFenetre = bVolets || Nom == TEXT("SM_FAC_Etage_Fenetre");
			const bool bPorte = Nom == TEXT("SM_FAC_RDC_Porte");
			const bool bCommerce = Nom == TEXT("SM_FAC_RDC_Porte_Commerce");
			const bool bVitrine = Nom == TEXT("SM_FAC_RDC_Vitrine");
			if (!(bFenetre || bPorte || bCommerce || bVitrine) || !Source.GetVisibleFlag()) return;
			for (int32 I = 0; I < Source.GetInstanceCount(); ++I)
			{
				FTransform T;
				if (!Source.GetInstanceTransform(I, T, true)) continue;
				const FVector P = T.GetLocation();
				if (P.Z > 1530.0 || P.Y > 0.0 || P.X > 12000.0) continue;
				// Motif stable par emplacement, indépendant de l'ordre des instances et du réseau.
				const uint32 Graine = HashCombineFast(GetTypeHash(FMath::RoundToInt(P.X)), GetTypeHash(FMath::RoundToInt(P.Y)));
				FRandomStream Hasard{int32(Graine ^ uint32(FMath::RoundToInt(P.Z)))};
				const double Milieu = 150.0 * T.GetScale3D().X;
				const FQuat Q = T.GetRotation();
				auto Pose = [&](double X, double Y, double Z, FVector E = FVector::OneVector, FQuat R = FQuat::Identity)
				{
					return FTransform(Q * R, P + Q.RotateVector(FVector(X, Y, Z)), E);
				};
				if (bFenetre)
				{
					// L'appui a 25 cm de profondeur. Le feuillage retombe depuis le bac.
					if (Hasard.FRand() >= (bVolets ? 0.47f : 0.23f)) continue;
					const double Z = 85.0 * T.GetScale3D().Z;
					Fleurs.Add(Pose(Milieu, 0, Z, FVector(1.0, 1.0, Hasard.FRandRange(1.05f, 1.55f))));
					if (Hasard.FRand() < 0.34f)
					{
						const double X = Milieu + (Hasard.FRand() < 0.5f ? -32 : 32);
						const double Largeur = Hasard.FRandRange(0.19f, 0.32f);
						const double Hauteur = Hasard.FRandRange(0.16f, 0.34f);
						Lierre.Add(Pose(X - 80 * Largeur, 22, Z + 14 - 215 * Hauteur, FVector(Largeur, 0.65, Hauteur)));
					}
					continue;
				}
				if (bVitrine)
				{
					// Le vitrage du kit est à 15,6 cm du nu, le mur de fond à 90 cm.
					// Les vitrines fermées seules reçoivent un châssis et une étagère en retrait.
					const double K = T.GetScale3D().X;
					const double Montant = (Graine % 2 ? 99 : 201) * K;
					Chassis.Add(Pose(Montant, -14, 182, FVector(0.065, 0.09, 2.40)));
					Chassis.Add(Pose(Milieu, -13, 249, FVector(2.42 * K, 0.095, 0.08)));
					if (Graine % 4) Vitrines.Add(T);
					continue;
				}
				if (bPorte)
				{
					Lampes.Add(Pose(39, 0, 283));
					continue;
				}
				// 27/12 (TG7) : le nom et l'enseigne attendent que tous les étalages soient lus (Nommer)
				Commerces.Add(T);
			}
		}

		/** Un étalage de la carte : son métier (l'ordre de Tools/facades/enseignes.py) et sa place */
		void LireEtal(const UInstancedStaticMeshComponent& Source, const FString& Nom)
		{
			static const TCHAR* const Metiers[NbEnseignes] = { TEXT("Cafe"), TEXT("Librairie"), TEXT("Fleuriste"), TEXT("Disques"), TEXT("Ceramique"), TEXT("Patisserie") };
			for (int32 K = 0; K < NbEnseignes; ++K)
			{
				if (!Nom.EndsWith(Metiers[K])) continue;
				for (int32 I = 0; I < Source.GetInstanceCount(); ++I)
				{
					FTransform T;
					if (Source.GetInstanceTransform(I, T, true)) Etals.Emplace(T.GetLocation(), K);
				}
			}
		}

		/** Chaque boutique porte un nom et une enseigne de SON métier ; deux boutiques proches ne portent pas le même nom */
		void Nommer()
		{
			TArray<TPair<FVector, int32>> Pris;
			for (const FTransform& T : Commerces)
			{
				const FVector P = T.GetLocation();
				const FQuat Q = T.GetRotation();
				const FVector Milieu = P + Q.RotateVector(FVector(150.0 * T.GetScale3D().X, 0, 0));
				int32 Metier = INDEX_NONE;
				double Mieux = FMath::Square(900.0);
				for (const TPair<FVector, int32>& E : Etals)
				{
					const double D = FVector::DistSquared(E.Key, Milieu);
					if (D < Mieux) { Mieux = D; Metier = E.Value; }
				}
				if (Metier == INDEX_NONE) continue;		// un vrai magasin a sa propre enseigne
				const uint32 Graine = HashCombineFast(GetTypeHash(FMath::RoundToInt(P.X)), GetTypeHash(FMath::RoundToInt(P.Y)));
				uint32 Deja = 0;
				for (const TPair<FVector, int32>& Autre : Pris)
				{
					if (Autre.Value / 4 == Metier && FVector::DistSquared2D(Autre.Key, P) < FMath::Square(12000.0)) Deja |= 1u << (Autre.Value % 4);
				}
				int32 V = Graine % 4;
				for (int32 Essai = 0; Essai < 4 && (Deja & (1u << V)); ++Essai) V = (V + 1) % 4;
				Pris.Emplace(P, Metier * 4 + V);
				Noms[Metier * 4 + V].Add(FTransform(Q, Milieu + Q.RotateVector(FVector(0, 17, 338))));
				if (Graine % 5 >= 2) Enseignes[Metier].Add(FTransform(Q, Milieu));
			}
		}

		// Étagère et présentoirs des vitrines fermées. Un vrai magasin (sol du kit derrière la vitre) garde sa vue et son passage.
		void Garnir()
		{
			for (const FTransform& T : Vitrines)
			{
				const FVector P = T.GetLocation();
				const FQuat Q = T.GetRotation();
				const double K = T.GetScale3D().X, Milieu = 150.0 * K;
				auto Pose = [&](double X, double Y, double Z, FVector E)
				{
					return FTransform(Q, P + Q.RotateVector(FVector(X, Y, Z)), E);
				};
				const FVector Dedans = Pose(Milieu, -150, 0, FVector::OneVector).GetLocation();
				if (Sols.ContainsByPredicate([&](const FTransform& S) { return BoiteSol.IsInside(S.InverseTransformPosition(Dedans)); })) continue;
				const uint32 Graine = HashCombineFast(GetTypeHash(FMath::RoundToInt(P.X)), GetTypeHash(FMath::RoundToInt(P.Y)));
				FRandomStream Hasard{int32(Graine ^ uint32(FMath::RoundToInt(P.Z)))};
				const double H = Hasard.FRandRange(88.f, 127.f);
				Bois.Add(Pose(Milieu, -51, H, FVector(2.51 * K, 0.56, 0.085)));
				Chassis.Add(Pose(Milieu, -75, (H + 55) / 2, FVector(2.51 * K, 0.1, (H - 55) / 100)));
				// Variation des présentoirs selon la travée, sans toucher aux portes.
				if (Graine % 3 == 0)
					Fleurs.Add(Pose(Milieu, -64, H + 4.25, FVector(1.42, 1.42, 1.45)));
				else
				{
					const double Haut = Hasard.FRandRange(25.f, 62.f);
					const double A = (Graine % 2 ? 194 : 106) * K;
					Email.Add(Pose(A, -52, H + 4.25 + Haut * 0.5, FVector(0.49 * K, 0.38, Haut / 100)));
					Bois.Add(Pose(A + 48 * K, -49, H + 16.25, FVector(0.38 * K, 0.34, 0.24)));
				}
			}
		}

		void Poser(AActor& Proprietaire)
		{
			Garnir();
			if (Fleurs.IsEmpty() && Lampes.IsEmpty() && Lierre.IsEmpty() && Commerces.IsEmpty() && Chassis.IsEmpty()) return;
			UMaterialInterface* Peinture = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/VilleNeuve/Materiaux/M_VN_Base.M_VN_Base"));
			auto Groupe = [&](const TArray<FTransform>& Pieces, const TCHAR* Chemin, int32 Portee, FColor Teinte = FColor::Transparent, float Lueur = 0.f)
			{
				if (Pieces.IsEmpty()) return;
				UStaticMesh* Modele = LoadObject<UStaticMesh>(nullptr, Chemin);
				if (!Modele || (Teinte.A && !Peinture)) return;
				auto* G = NewObject<UInstancedStaticMeshComponent>(&Proprietaire, NAME_None, RF_Transient);
				G->SetMobility(EComponentMobility::Static);
				G->SetStaticMesh(Modele);
				G->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				G->SetGenerateOverlapEvents(false);
				G->SetCanEverAffectNavigation(false);
				G->SetCullDistances(Portee * 80, Portee * 100);
				G->SetCastShadow(false);
				if (Teinte.A)
				{
					auto* M = UMaterialInstanceDynamic::Create(Peinture, G);
					M->SetVectorParameterValue(TEXT("Couleur"), FLinearColor::FromSRGBColor(Teinte));
					M->SetScalarParameterValue(TEXT("Lumiere"), Lueur);
					G->SetMaterial(0, M);
				}
				G->AddInstances(Pieces, false, false, false);
				G->RegisterComponent();
			};
			Groupe(Fleurs, TEXT("/Game/VilleNeuve/Facades/Pieces/SM_FAC_Bac_Fenetre.SM_FAC_Bac_Fenetre"), 68);
			Groupe(Lampes, TEXT("/Game/VilleNeuve/Facades/Pieces/SM_FAC_Lanterne_Mur.SM_FAC_Lanterne_Mur"), 80);
			Groupe(Lierre, TEXT("/Game/VilleNeuve/Facades/Pieces/SM_FAC_Lierre.SM_FAC_Lierre"), 75);
			const TCHAR* Barre = TEXT("/Engine/BasicShapes/Cube.Cube");
			int32 NbPosees = 0;
			for (int32 K = 0; K < NbEnseignes; ++K)
			{
				Groupe(Enseignes[K], *FString::Printf(TEXT("/Game/VilleNeuve/Facades/Pieces/SM_FAC_Enseigne_Fer_%d.SM_FAC_Enseigne_Fer_%d"), K, K), 115);
				NbPosees += Enseignes[K].Num();
			}
			Groupe(Chassis, Barre, 95, FColor(48, 41, 43));
			Groupe(Bois, Barre, 75, FColor(164, 87, 47));
			Groupe(Email, Barre, 75, FColor(27, 105, 117));
			int32 NbNoms = 0;
			for (int32 K = 0; K < NbEnseignes * 4; ++K)
			{
				Groupe(Noms[K], *FString::Printf(TEXT("/Game/VilleNeuve/Facades/Pieces/SM_FAC_Nom_%d%d.SM_FAC_Nom_%d%d"), K / 4, K % 4, K / 4, K % 4), 90);
				NbNoms += Noms[K].Num();
			}
			UE_LOG(LogTemp, Display, TEXT("Facades du centre : %d bacs, %d lampes, %d lierres, %d enseignes, %d inscriptions"), Fleurs.Num(), Lampes.Num(), Lierre.Num(), NbPosees, NbNoms);
		}
	};
}

void AHotPointCiel::RepererLanternes()
{
	HotPointFacades::FDecor Decor;
	const bool bFacades = HotPointFacades::Actives.GetValueOnGameThread() != 0;
	// Mêmes modèles que Cassables.csv. Lire la carte une fois, sans créer un acteur par mât.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		for (UInstancedStaticMeshComponent* Mats : TInlineComponentArray<UInstancedStaticMeshComponent*>(*It))
		{
			if (!Mats->GetStaticMesh() || !Mats->GetInstanceCount()) continue;
			const FName Nom = Mats->GetStaticMesh()->GetFName();
			if (bFacades) Decor.Lire(*Mats, Nom);
			if (Nom.ToString().StartsWith(TEXT("SM_FAC_Etal_")))
			{
				if (bFacades) Decor.LireEtal(*Mats, Nom.ToString());
				// 27/12 : hors du centre, l'étalage était profond de 80 cm et le mur de l'immeuble, à 30 cm, le cachait : 1 177 vitrines noires.
				// Même profondeur que celles du centre (Tools/ville_neuve/implantation_vitrines.py, déjà corrigé pour une prochaine pose)
				for (int32 I = 0; I < Mats->GetInstanceCount(); ++I)
				{
					FTransform Pose;
					if (Mats->GetInstanceTransform(I, Pose, true) && Pose.GetScale3D().Y > 0.1)
					{
						Pose.SetScale3D(FVector(Pose.GetScale3D().X, 0.064, Pose.GetScale3D().Z));
						Mats->UpdateInstanceTransform(I, Pose, true, false, true);
					}
				}
				Mats->MarkRenderStateDirty();
				continue;
			}
			if (Nom == TEXT("SM_VN_Halo_Sol"))
			{
				if (Mats->GetVisibleFlag()) Halos.Add(Mats);
				continue;
			}
			// 27/12 (TG7) : les vitrines allumées n'éclairaient pas le trottoir (ruelles noires sous des vitrines vives) : une sur deux, et la
			// lanterne de chaque porte, entrent dans la même réserve de faisceaux que les lampadaires (les plus proches seulement)
			const bool bPorteLanterne = Nom == TEXT("SM_FAC_RDC_Porte");
			if (bPorteLanterne || Nom == TEXT("SM_FAC_RDC_Vitrine"))
			{
				if (!Mats->GetVisibleFlag()) continue;
				for (int32 I = 0; I < Mats->GetInstanceCount(); ++I)
				{
					FTransform Pose;
					if (!Mats->GetInstanceTransform(I, Pose, true)) continue;
					const FVector P = Pose.GetLocation();
					if (!bPorteLanterne && (FMath::Abs(FMath::RoundToInt(P.X / 150.0) + FMath::RoundToInt(P.Y / 150.0)) % 2)) continue;
					const FQuat Q = Pose.GetRotation();
					FLanterne L{Mats, I, P + Q.RotateVector(bPorteLanterne ? FVector(39, 30, 285) : FVector(150.0 * Pose.GetScale3D().X, 35, 255)), false};
					L.bDevanture = true;
					L.Vers = Q.RotateVector(FVector(0, 0.62, -1.0)).GetSafeNormal();
					Lanternes.Add(L);
				}
				continue;
			}
			const bool bDouble = Nom == TEXT("SM_StreetLight_02");
			const bool bModerne = Nom == TEXT("SM_Lamp_1");
			// TG2 (26/12) : les lampadaires de Tools/nature/mobilier.py : une lanterne au sommet, ou deux, de part et d'autre (±X, 52 cm)
			const bool bFonteDouble = Nom == TEXT("SM_OBJ_Lampadaire_Double");
			if (!bDouble && !bModerne && !bFonteDouble && Nom != TEXT("SM_OBJ_Lampadaire") && Nom != TEXT("SM_VN_Mob_Lampadaire")) continue;
			const double Haut = Mats->GetStaticMesh()->GetBoundingBox().Max.Z;
			for (int32 I = 0; I < Mats->GetInstanceCount(); ++I)
			{
				FTransform Pose;
				if (!Mats->GetInstanceTransform(I, Pose, true)) continue;
				const FVector Centre = Pose.TransformPosition(FVector(0, 0, Haut)) - FVector(0, 0, 35);
				// Bras des deux modèles modernes vers -Y local (Packs.csv, mobilier.py).
				const FVector Bras = Pose.GetRotation().RotateVector(FVector(0, bDouble ? -440 : (bModerne ? -140 : 0), 0));
				if (bFonteDouble)
				{
					const FVector Cote = Pose.TransformVector(FVector(52, 0, 0));
					Lanternes.Add(FLanterne{Mats, I, Centre + Cote, false});
					Lanternes.Add(FLanterne{Mats, I, Centre - Cote, false});
					continue;
				}
				Lanternes.Add(FLanterne{Mats, I, Centre + Bras, bModerne || bDouble});
				if (bDouble) Lanternes.Add(FLanterne{Mats, I, Centre - Bras, true});
			}
		}
	}
	Decor.Nommer();
	Decor.Poser(*this);
	UE_LOG(LogTemp, Display, TEXT("HotPointCiel : %d lanternes, %d groupes de halos"), Lanternes.Num(), Halos.Num());
}

void AHotPointCiel::MasquerHalos(bool bMasquer)
{
	if (bMasquer == bHalosMasques) return;
	for (const auto& Groupe : Halos)
	{
		if (Groupe.IsValid()) Groupe->SetVisibility(!bMasquer);
	}
	bHalosMasques = bMasquer;
}

void AHotPointCiel::EclairerRue(float DeltaSeconds, float Force)
{
	AttenteEclairage -= DeltaSeconds;
	if (AttenteEclairage > 0.f) return;
	AttenteEclairage = 0.1f;
	AttenteProjecteurs -= 0.1f;
	if (AttenteProjecteurs <= 0.f)
	{
		AttenteProjecteurs = 10.f;
		for (TObjectIterator<USpotLightComponent> It; It; ++It)
		{
			if (It->GetWorld() == GetWorld() && (It->ComponentHasTag(TEXT("HP_Nuit")) || It->ComponentHasTag(TEXT("HP_Jour")))
				&& !Projecteurs.ContainsByPredicate([It](const TPair<TWeakObjectPtr<USpotLightComponent>, float>& P) { return P.Key == *It; }))
			{
				Projecteurs.Emplace(*It, It->Intensity);
			}
		}
	}
	for (const TPair<TWeakObjectPtr<USpotLightComponent>, float>& P : Projecteurs)
	{
		if (USpotLightComponent* L = P.Key.Get())
		{
			// HP_Jour : le soleil par les vitraux, à l'inverse des projecteurs
			const float Part = L->ComponentHasTag(TEXT("HP_Jour")) ? 1.f - Force : Force;
			L->SetIntensity(P.Value * Part);
			L->SetVisibility(Part > 0.05f);
		}
	}
	if (Lanternes.IsEmpty()) return;
	const float Dose = FMath::Clamp(HotPointLumiere::Rue.GetValueOnGameThread(), 0.f, 4.f);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bActif = Dose > 0.f && PC && PC->PlayerCameraManager;
	MasquerHalos(bActif);
	constexpr int32 Limite = 40;		// 27/12 : 16 avant les vitrines ; faisceaux courts et sans ombre
	constexpr float Rayon = 8500.f;
	struct FCandidat { int32 Numero; float Distance; };
	TArray<FCandidat, TInlineAllocator<48>> Proches;
	if (bActif && Force > 0.001f)
	{
		const FVector Vue = PC->PlayerCameraManager->GetCameraLocation();
		for (int32 I = 0; I < Lanternes.Num(); ++I)
		{
			const FLanterne& L = Lanternes[I];
			const double D2 = FVector::DistSquared(Vue, L.Tete);
			if (D2 >= Rayon * Rayon || !L.Mats.IsValid()) continue;
			// La casse réduit l'instance à 0,001, puis la remet à sa taille d'origine.
			FTransform Pose;
			if (L.Mats->GetInstanceTransform(L.Index, Pose) && Pose.GetMaximumAxisScale() > 0.01)
			{
				Proches.Add(FCandidat{I, float(FMath::Sqrt(D2))});
			}
		}
		Proches.Sort([](const FCandidat& A, const FCandidat& B) { return A.Distance < B.Distance; });
	}

	// Fondu avant la limite, même sur les avenues où les mâts sont très rapprochés.
	const float Fin = Proches.Num() > Limite ? Proches[Limite].Distance : Rayon;
	const int32 Nombre = FMath::Min(Limite, Proches.Num());
	for (int32 I = 0; I < Nombre; ++I)
	{
		if (!Faisceaux.IsValidIndex(I))
		{
			USpotLightComponent* F = NewObject<USpotLightComponent>(this);
			F->SetMobility(EComponentMobility::Movable);
			F->SetVisibility(false);
			F->SetCastShadows(false);
			F->SetWorldRotation(FRotator(-90, 0, 0));
			F->SetIntensityUnits(ELightUnits::Candelas);
			F->SetInnerConeAngle(28.f);
			F->SetOuterConeAngle(55.f);
			F->SetSourceRadius(15.f);
			F->SetIndirectLightingIntensity(0.f);
			F->SetVolumetricScatteringIntensity(0.f);
			F->RegisterComponent();
			Faisceaux.Add(F);
		}
		const FLanterne& L = Lanternes[Proches[I].Numero];
		USpotLightComponent* F = Faisceaux[I];
		F->SetWorldLocation(L.Tete);
		F->SetWorldRotation(L.Vers.Rotation());
		F->SetOuterConeAngle(L.bDevanture ? 74.f : 55.f);
		F->SetAttenuationRadius(L.bDevanture ? 780.f : (L.bModerne ? 1750.f : 1150.f));
		F->SetLightColor(L.bDevanture ? FLinearColor(1.f, 0.70f, 0.42f) : (L.bModerne ? FLinearColor(1.f, 0.91f, 0.77f) : FLinearColor(1.f, 0.61f, 0.32f)));
		const float Fondu = 1.f - FMath::SmoothStep(0.65f * Fin, Fin, Proches[I].Distance);
		F->SetIntensity((L.bDevanture ? 13.f : (L.bModerne ? 105.f : 34.f)) * Dose * Force * Fondu);
		F->SetVisibility(true);
	}
	for (int32 I = Nombre; I < Faisceaux.Num(); ++I) Faisceaux[I]->SetVisibility(false);
}

// ---- nuages peints (T10, 19/12)

void AHotPointCiel::PoserNuagesPeints()
{
	if (GetNetMode() == NM_DedicatedServer || !VouteNuages)
	{
		return;
	}
	// chargée tout de suite (pendant le chargement de la carte) : sinon les premières secondes montrent le ciel gris du pack
	if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HotPoint/Style/Ciel/M_HP_Nuages.M_HP_Nuages")))
	{
		NuagesPeints = UMaterialInstanceDynamic::Create(Matiere, this);
		VouteNuages->SetMaterial(0, NuagesPeints);
	}
	if (UMaterialInterface* Matiere = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HotPoint/Style/Ciel/M_HP_CielEclairage.M_HP_CielEclairage")))
	{
		CielEclairage = UMaterialInstanceDynamic::Create(Matiere, this);
		VouteEclairage->SetMaterial(0, CielEclairage);
	}
}

void AHotPointCiel::EclairerParLeCiel(bool bActif)
{
	if (VouteEclairage && VouteEclairage->GetVisibleFlag() != bActif)
	{
		VouteEclairage->SetVisibility(bActif);
	}
	// la nuit, le dôme du pack est caché : sans aucun ciel dans l'image, l'éditeur écrit un avertissement dessus. Le nôtre prend sa
	// place, derrière la voûte peinte, qui le couvre à 98 %
	const bool bDansImage = bActif && (!GoodSky || GoodSky->IsHidden());
	if (VouteEclairage && VouteEclairage->bRenderInMainPass != bDansImage)
	{
		VouteEclairage->SetRenderInMainPass(bDansImage);
	}
	// un seul ciel dans la lumière : celui du pack sort de la capture tant que le nôtre y est
	if (GoodSky && bGoodSkyEclaire == bActif)
	{
		for (UPrimitiveComponent* C : TInlineComponentArray<UPrimitiveComponent*>(GoodSky))
		{
			C->bVisibleInRealTimeSkyCaptures = !bActif;
			C->MarkRenderStateDirty();
		}
		bGoodSkyEclaire = !bActif;
	}
}

void AHotPointCiel::PiloterNuagesPeints(const FHotPointMeteo& M, float Elevation, float Jour)
{
	const float Presence = FMath::Clamp(HotPointLumiere::NuagesPeints.GetValueOnGameThread(), 0.f, 1.f);
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	// sans attendre le ciel du pack (12 s de chargement en tâche de fond : le ciel restait gris jusque-là, mesuré le 19/12)
	const bool bMontrer = NuagesPeints && (GoodSky || CVarGoodSky.GetValueOnGameThread() != 0) && Presence > 0.01f && PC && PC->PlayerCameraManager;
	if (VouteNuages && VouteNuages->GetVisibleFlag() != bMontrer)
	{
		VouteNuages->SetVisibility(bMontrer);
	}
	EclairerParLeCiel(bMontrer && CielEclairage && HotPointLumiere::CielImage.GetValueOnGameThread() != 0);
	if (!bMontrer)
	{
		return;
	}
	VouteNuages->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation());
	// les mêmes valeurs pour le ciel que l'on voit et pour celui qui éclaire
	auto Nombre = [this](const TCHAR* Nom, float Valeur)
	{
		NuagesPeints->SetScalarParameterValue(Nom, Valeur);
		if (CielEclairage) { CielEclairage->SetScalarParameterValue(Nom, Valeur); }
	};
	auto Couleur = [this](const TCHAR* Nom, const FLinearColor& Valeur)
	{
		NuagesPeints->SetVectorParameterValue(Nom, Valeur);
		if (CielEclairage) { CielEclairage->SetVectorParameterValue(Nom, Valeur); }
	};
	// couleur : crème le jour, orange puis rose au couchant, bleu nuit ensuite ; gris sous la pluie
	const FLinearColor Midi(1.f, 0.97f, 0.93f), Dore(1.f, 0.86f, 0.70f), Couchant(1.f, 0.50f, 0.34f), Nuit(0.009f, 0.014f, 0.031f), Pluie(0.42f, 0.45f, 0.50f);
	FLinearColor C = Elevation > 25.f ? FMath::Lerp(Dore, Midi, FMath::Clamp((Elevation - 25.f) / 25.f, 0.f, 1.f))
		: FMath::Lerp(Couchant, Dore, FMath::Clamp(Elevation / 25.f, 0.f, 1.f));
	const float Naturel = FMath::Clamp(HotPointLumiere::NuagesNaturel.GetValueOnGameThread(), 0.f, 1.f);
	Nombre(TEXT("Naturel"), Naturel);
	// la nuit, un vrai nuage est plus clair que le ciel : la lune et la ville l'éclairent
	const FLinearColor NuitClaire = FLinearColor(0.036f, 0.043f, 0.068f) * HotPointLumiere::NuagesNuit.GetValueOnGameThread();
	C = FMath::Lerp(FMath::Lerp(Nuit, NuitClaire, Naturel), C * HotPointLumiere::NuagesEclat.GetValueOnGameThread(), Jour);
	// DA7 : garder la lumière froide de la ville sous le plafond nuageux de nuit.
	C = FMath::Lerp(C, FMath::Lerp(NuitClaire, Pluie, Jour), FMath::Clamp(M.Gris, 0.f, 1.f));
	Couleur(TEXT("Teinte"), C);
	Nombre(TEXT("Presence"), Presence * (1.f - 0.6f * M.Gris) * (1.f - 0.12f * Jour * (1.f - FMath::SmoothStep(5.f, 45.f, Elevation))));
	// le ciel peint à toute heure (un seul style de ciel) : bleu le jour, orange et violet au ras de l'horizon, bleu profond la nuit, gris
	// sous la pluie. Avant, l'aube et la nuit montraient le ciel du pack sous nos nuages (aube rouge, deux styles de nuages : 19/12)
	struct FTeintes { FLinearColor Horizon, Zenith; };
	const FTeintes Plein = { FLinearColor(0.26f, 0.77f, 1.30f), FLinearColor(0.019f, 0.225f, 0.92f) };
	const FTeintes Ras = { FLinearColor(1.42f, 0.65f, 0.54f), FLinearColor(0.24f, 0.12f, 0.57f) };
	const FTeintes Noir = { FLinearColor(0.0125f, 0.0185f, 0.041f), FLinearColor(0.0021f, 0.0028f, 0.0112f) };   // indigo (cible_6, TG1 B)
	const FTeintes Couvert = { FLinearColor(0.40f, 0.44f, 0.50f), FLinearColor(0.20f, 0.23f, 0.29f) };
	const float Haut = FMath::SmoothStep(4.f, 42.f, Elevation), E = HotPointLumiere::CielBleuEclat.GetValueOnGameThread();
	const float Gris = FMath::Clamp(M.Gris, 0.f, 1.f);
	if (CielEclairage)
	{
		// seul le bleu du beau temps est trop vif ; la nuit et la pluie ont déjà des teintes justes (sinon : route brune, briques orange)
		const float Neutre = FMath::Clamp(HotPointLumiere::CielImageNeutre.GetValueOnGameThread(), 0.f, 1.f);
		CielEclairage->SetScalarParameterValue(TEXT("Neutre"), Neutre * Jour * (1.f - Gris));
	}
	// La brume laisse deviner la lumiere du couchant derriere les nuages.
	auto Meler = [&](const FLinearColor& P, const FLinearColor& R, const FLinearColor& N, const FLinearColor& G)
	{
		const FLinearColor T = FMath::Lerp(N, FMath::Lerp(FMath::Lerp(R, P, Haut), G, Gris) * E, Jour);
		return FMath::Lerp(FLinearColor(T.GetLuminance(), T.GetLuminance(), T.GetLuminance()), T, FMath::Clamp(HotPointLumiere::CielVif.GetValueOnGameThread(), 0.f, 1.5f));
	};
	Nombre(TEXT("Bleu"), FMath::Lerp(0.98f, FMath::Clamp(HotPointLumiere::CielBleu.GetValueOnGameThread(), 0.f, 1.f), Jour * (1.f - Gris)));
	// Le disque suit la visibilite du soleil, y compris quand la lampe directionnelle sert de lune.
	const float Transmission = FMath::SmoothStep(-0.5f, 4.f, Elevation) * FMath::Square(1.f - Gris);
	Nombre(TEXT("Transmission"), Transmission);
	Couleur(TEXT("Horizon"), Meler(Plein.Horizon, Ras.Horizon, Noir.Horizon, Couvert.Horizon));
	Couleur(TEXT("Zenith"), Meler(Plein.Zenith, Ras.Zenith, Noir.Zenith, Couvert.Zenith));
	if (Soleil)
	{
		Couleur(TEXT("Soleil"), FLinearColor(-Soleil->GetActorForwardVector()));
	}
	// le vent : un tour en 3 h, à l'heure du serveur (mêmes nuages pour tous)
	Nombre(TEXT("Decalage"), float(FMath::Frac(Maintenant() / 10800.0)));
}

// ---- ciel Good SKY (S15, 13/11)

void AHotPointCiel::PoserGoodSky()
{
	UWorld* Monde = GetWorld();
	if (!Monde || GetNetMode() == NM_DedicatedServer || CVarGoodSky.GetValueOnGameThread() == 0 || GoodSky)
	{
		return;    // un serveur dédié ne dessine rien : il garde seulement l'heure et la météo (propriétés répliquées)
	}
	// chargement sans bloquer (FStreamableManager::RequestAsyncLoad, Engine/Classes/Engine/StreamableManager.h) : un chargement
	// synchrone pendant que la carte se charge force le moteur à finir tous les paquets en cours (saccades du départ, TP2)
	ChargementGoodSky = UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(CheminGoodSky),
		FStreamableDelegate::CreateWeakLambda(this, [this]() { GoodSkyCharge(); }));
}

void AHotPointCiel::GoodSkyCharge()
{
	UWorld* Monde = GetWorld();
	UClass* Classe = FSoftClassPath(CheminGoodSky).ResolveClass();
	if (!Monde || !Classe || GoodSky)
	{
		UE_LOG(LogTemp, Warning, TEXT("HotPointCiel : Good SKY absent (%s) : ancien ciel"), CheminGoodSky);
		return;
	}
	FActorSpawnParameters P;
	P.bDeferConstruction = true;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Ciel = Monde->SpawnActor<AActor>(Classe, FTransform::Identity, P);
	if (!Ciel)
	{
		return;
	}
	Ciel->SetReplicates(false);
	const int32 Mode = CVarGoodSky.GetValueOnGameThread();
	// réglages du Blueprint : relevés au journal (le pack n'est pas ouvert dans l'éditeur, règle du créateur) ; en mode 1, toute
	// référence à une lumière directionnelle reçoit notre soleil
	FString Releve;
	for (TFieldIterator<FProperty> It(Classe, EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		Releve += FString::Printf(TEXT("%s (%s) ; "), *It->GetAuthoredName(), *It->GetCPPType());
		if (Mode != 1 || !Soleil)
		{
			continue;
		}
		if (FObjectPropertyBase* O = CastField<FObjectPropertyBase>(*It))
		{
			if (O->PropertyClass && Soleil->IsA(O->PropertyClass))
			{
				O->SetObjectPropertyValue_InContainer(Ciel, Soleil);
			}
			else if (O->PropertyClass && O->PropertyClass->IsChildOf(UDirectionalLightComponent::StaticClass()))
			{
				O->SetObjectPropertyValue_InContainer(Ciel, Soleil->FindComponentByClass<UDirectionalLightComponent>());
			}
		}
	}
	// l'heure vient du serveur : le pack ne fait pas tourner sa propre journée (réglage bAutoCycleInPlay du Blueprint)
	auto Booleen = [&](const TCHAR* Nom, bool Valeur)
	{
		if (FBoolProperty* B = CastField<FBoolProperty>(Classe->FindPropertyByName(FName(Nom))))
		{
			B->SetPropertyValue_InContainer(Ciel, Valeur);
		}
	};
	Booleen(TEXT("bAutoCycleInPlay"), false);
	Booleen(TEXT("Enable Time of Day"), true);     // couleurs du dôme selon l'heure (courbes du pack)
	Booleen(TEXT("bUseTimeCurves"), true);
	Ciel->FinishSpawning(FTransform::Identity);
	HotPointGoodSky::Appeler(Ciel, TEXT("SetAutoCycleEnabled"), 0.0);
	// le pack : « Call UseManualTime first to switch to manual control » (texte du Blueprint) : l'heure est alors la nôtre
	HotPointGoodSky::Appeler(Ciel, TEXT("Use Manual Time"), 1.0);
	GoodSky = Ciel;
	bGoodSkyEclaire = true;
	ModeGoodSkyPose = Mode;
	UE_LOG(LogTemp, Display, TEXT("HotPointCiel : Good SKY posé (mode %d) ; réglages : %s"), Mode, *Releve);
	FString Fonctions;
	for (TFieldIterator<UFunction> It(Classe, EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		Fonctions += It->GetName() + TEXT(" ; ");
	}
	UE_LOG(LogTemp, Display, TEXT("HotPointCiel : Good SKY, fonctions : %s"), *Fonctions);
	for (const TCHAR* Nom : { TEXT("SetTimeOfDay"), TEXT("Use Manual Time"), TEXT("SetCloudCoverage"), TEXT("SetSkyEffect"), TEXT("RefreshSky") })
	{
		FString Params;
		if (UFunction* F = Ciel->FindFunction(FName(Nom)))
		{
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				Params += FString::Printf(TEXT("%s %s ; "), *It->GetCPPType(), *It->GetAuthoredName());
			}
		}
		UE_LOG(LogTemp, Display, TEXT("HotPointCiel : Good SKY, %s(%s)"), Nom, *Params);
	}
	UE_LOG(LogTemp, Display, TEXT("HotPointCiel : Good SKY, couvertures : %s ; effets : %s"),
		*HotPointGoodSky::Valeurs(HotPointGoodSky::EnumDe(Ciel, TEXT("SetCloudCoverage"))),
		*HotPointGoodSky::Valeurs(HotPointGoodSky::EnumDe(Ciel, TEXT("SetSkyEffect"))));
	// T10 : la voûte des nuages peints se tient juste devant le dôme du pack
	TInlineComponentArray<UStaticMeshComponent*> Maillages(Ciel);
	float Rayon = 0.f;
	for (const UStaticMeshComponent* C : Maillages)
	{
		if (C->GetName().Contains(TEXT("SM_Skybox")))
		{
			Rayon = C->Bounds.BoxExtent.GetMax();
		}
	}
	if (Rayon > 0.f && VouteNuages)
	{
		VouteNuages->SetWorldScale3D(FVector(Rayon * 0.6f / 50.f));
	}
	UE_LOG(LogTemp, Display, TEXT("HotPointCiel : dôme de Good SKY, rayon %.0f m"), Rayon / 100.f);
	// nos nuages en volume cèdent la place à ceux du pack (le ciel du pack est un dôme : moins cher que des nuages en volume)
	if (Nuages)
	{
		Nuages->SetActorHiddenInGame(true);
	}
	GoodSkyHeure = -100.f;
	GoodSkyNuages = GoodSkyEffet = -1;
}

void AHotPointCiel::PiloterGoodSky(const FHotPointMeteo& M, float Heure)
{
	using namespace HotPointGoodSky;
	float Elevation = 0.f, Azimut = 0.f;
	PositionSoleil(Heure, Elevation, Azimut);
	const bool bNuit = Elevation < -2.f;
	if (GoodSky->IsHidden() != bNuit)
	{
		GoodSky->SetActorHiddenInGame(bNuit);
		if (Nuages)
		{
			Nuages->SetActorHiddenInGame(!bNuit || HotPointLumiere::NuagesPeints.GetValueOnGameThread() > 0.01f);
		}
	}
	// l'heure : la même pour tous (déduite des propriétés répliquées), envoyée par pas d'une minute de jeu
	// lumière dorée : le ciel peut être en avance ou en retard sur notre soleil (ciel bleu vif, soleil déjà bas : 8 images)
	const float HeureCiel = (CVarLumiere.GetValueOnGameThread() == 1 && !bNuit)
		? FMath::Clamp(Heure + HotPointLumiere::DecalageCiel.GetValueOnGameThread(), 10.f, 20.f) : Heure;    // 10 h au moins : à 7 h, le ciel rouge du pack teintait toute la ville en lie-de-vin
	if (CVarGoodSky.GetValueOnGameThread() == 2 && FMath::Abs(HeureCiel - GoodSkyHeure) >= 1.f / 60.f)
	{
		GoodSkyHeure = HeureCiel;
		Appeler(GoodSky, TEXT("SetTimeOfDay"), HeureCiel);
		if (FDoubleProperty* H = CastField<FDoubleProperty>(GoodSky->GetClass()->FindPropertyByName(TEXT("TimeOfDayHours"))))
		{
			H->SetPropertyValue_InContainer(GoodSky, HeureCiel);
		}
	}
	// la couverture : nos valeurs (Meteo.csv : soleil 0,09, nuageux 0,35, pluie 0,6, orage 0,8) réparties sur les crans du pack
	{
		const UEnum* E = EnumDe(GoodSky, TEXT("SetCloudCoverage"));
		const int32 N = E ? FMath::Max(1, E->NumEnums() - 1) : 6;     // SetCloudCoverage(int32 Step) : 6 crans (relevé du 13/11)
		int32 Cran = FMath::Clamp(FMath::RoundToInt(FMath::Clamp(M.Nuages / 0.8f, 0.f, 1.f) * (N - 1)), 0, N - 1);
		if (CVarLumiere.GetValueOnGameThread() == 1)
		{
			Cran = FMath::Max(Cran, FMath::Clamp(HotPointLumiere::NuagesMin.GetValueOnGameThread(), 0, N - 1));   // 8 images : quelques nuages
		}
		if (Cran != GoodSkyNuages)
		{
			GoodSkyNuages = Cran;
			Appeler(GoodSky, TEXT("SetCloudCoverage"), Cran);
		}
	}
	// l'orage : l'effet du pack dont le nom parle d'orage ou d'éclairs ; sinon le premier (aucun)
	if (const UEnum* E = EnumDe(GoodSky, TEXT("SetSkyEffect")))
	{
		const int32 Orage = Chercher(E, { TEXT("Storm"), TEXT("Lightning"), TEXT("Orage") });
		// en temps normal : soleil, étoiles et lune suivant l'heure (« Sun / Stars + Moon (From Custom Mode / Time of Day) »)
		int32 Aucun = Chercher(E, { TEXT("+ Moon") });
		Aucun = Aucun >= 0 ? Aucun : FMath::Max(0, Chercher(E, { TEXT("Sun") }));
		const int32 Effet = (M.Eclairs > 0.5f && Orage >= 0) ? Orage : Aucun;
		if (Effet != GoodSkyEffet)
		{
			GoodSkyEffet = Effet;
			Appeler(GoodSky, TEXT("SetSkyEffect"), Effet);
		}
	}
}

// ---- commandes de la console (serveur, ou partie seule)
static AHotPointCiel* TrouverCiel(UWorld* Monde)
{
	if (!Monde)
	{
		return nullptr;
	}
	for (TActorIterator<AHotPointCiel> It(Monde); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

static FAutoConsoleCommandWithWorldAndArgs CommandeHeure(
	TEXT("HotPoint.Heure"), TEXT("HotPoint.Heure <0-24> : met l'heure de la ville neuve (serveur)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		if (AHotPointCiel* C = TrouverCiel(Monde); C && Args.Num() > 0)
		{
			C->ForcerHeure(FCString::Atof(*Args[0]));
		}
	}));

static FAutoConsoleCommandWithWorldAndArgs CommandeMeteo(
	TEXT("HotPoint.Meteo"), TEXT("HotPoint.Meteo <SOLEIL|NUAGEUX|PLUIE|ORAGE|BROUILLARD> : change la météo (serveur)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		if (AHotPointCiel* C = TrouverCiel(Monde); C && Args.Num() > 0)
		{
			C->ForcerMeteo(FName(*Args[0].ToUpper()), Args.Num() > 1 ? FCString::Atof(*Args[1]) : -1.f);
		}
	}));

// T10 (19/12) : essayer les réglages du ciel du pack sur cette machine sans recompiler ; « HotPoint.Ciel.Reglage ? » les écrit au journal
static FAutoConsoleCommandWithWorldAndArgs CommandeReglageCiel(
	TEXT("HotPoint.Ciel.Reglage"), TEXT("HotPoint.Ciel.Reglage <réglage ou fonction de Good SKY> <valeur ou r,v,b> : essai sur cette machine ; ? : liste"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
	{
		AHotPointCiel* C = TrouverCiel(Monde);
		AActor* Ciel = C ? C->DonnerGoodSky() : nullptr;
		if (!Ciel || Args.Num() == 0)
		{
			return;
		}
		if (Args[0] == TEXT("?"))
		{
			for (TFieldIterator<FProperty> It(Ciel->GetClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
			{
				FString Valeur;
				It->ExportTextItem_InContainer(Valeur, Ciel, nullptr, nullptr, PPF_None);
				const FByteProperty* Octet = CastField<FByteProperty>(*It);
				UE_LOG(LogTemp, Display, TEXT("GoodSky %s = %s%s%s"), *It->GetAuthoredName(), *Valeur.Left(120),
					Octet && Octet->Enum ? TEXT(" | ") : TEXT(""), Octet && Octet->Enum ? *HotPointGoodSky::Valeurs(Octet->Enum) : TEXT(""));
			}
			return;
		}
		const FString Texte = Args.Num() > 1 ? Args[1] : FString();
		FString Issue = TEXT("inconnu");
		if (HotPointGoodSky::Appeler(Ciel, *Args[0], FCString::Atod(*Texte)))
		{
			Issue = TEXT("fonction appelée");
		}
		else
		{
			for (TFieldIterator<FProperty> It(Ciel->GetClass()); It; ++It)
			{
				if (It->GetAuthoredName().Replace(TEXT(" "), TEXT("")) != Args[0]) { continue; }
				void* Ptr = It->ContainerPtrToValuePtr<void>(Ciel);
				TArray<FString> RVB;
				Texte.ParseIntoArray(RVB, TEXT(","));
				FStructProperty* Structure = CastField<FStructProperty>(*It);
				if (Structure && Structure->Struct == TBaseStructure<FLinearColor>::Get() && RVB.Num() >= 3)
				{
					*static_cast<FLinearColor*>(Ptr) = FLinearColor(FCString::Atof(*RVB[0]), FCString::Atof(*RVB[1]), FCString::Atof(*RVB[2]), 1.f);
				}
				else if (FNumericProperty* Nombre = CastField<FNumericProperty>(*It))
				{
					Nombre->IsFloatingPoint() ? Nombre->SetFloatingPointPropertyValue(Ptr, FCString::Atod(*Texte)) : Nombre->SetIntPropertyValue(Ptr, int64(FCString::Atoi(*Texte)));
				}
				else if (FBoolProperty* Booleen = CastField<FBoolProperty>(*It))
				{
					Booleen->SetPropertyValue(Ptr, FCString::Atoi(*Texte) != 0);
				}
				Issue = TEXT("réglage écrit");
				break;
			}
			HotPointGoodSky::Appeler(Ciel, TEXT("RefreshSky"));
		}
		UE_LOG(LogTemp, Display, TEXT("GoodSky %s %s : %s"), *Args[0], *Texte, *Issue);
	}));
