// Le turbo à l'écran du conducteur : voir HotPointTurboEcran.h

#include "Vehicles/Effets/HotPointTurboEcran.h"
#include "Vehicles/Effets/HotPointEffetsCalcul.h"
#include "Vehicles/Effets/HotPointEffetsVoiture.h"
#include "Vehicles/Effets/HotPointReglagesEffets.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace HotPointTurboEcranPrive
{
	/** Place dans la chaîne des modificateurs : après la 20/20 (127), les vues C (130) et le rig K (131) */
	constexpr uint8 Priorite = 132;
	/** Les lignes passent sous le tableau de bord (400) */
	constexpr int32 OrdreLignes = 300;
	/** FMath::PerlinNoise1D se répète tous les 256 : le temps du bruit est ramené dans cette période */
	constexpr double PeriodePerlin = 256.0;
	/** Décalages du bruit, un par axe (côté, haut-bas, tangage, lacet) : des courbes qui ne se ressemblent pas */
	constexpr float Phases[4] = { 13.7f, 71.3f, 137.1f, 199.9f };
	/** Taille de référence des lignes quand il n'y a pas d'écran (essais) et hauteur de référence de leur épaisseur */
	const FVector2D TailleSansEcran(1920.0, 1080.0);
	constexpr float HauteurReference = 1080.f;
	constexpr float DureeMin = 0.001f;
	/** S17 : l'anneau du coup de départ part de cette part du rayon de l'écran et finit à celle-ci ; il est fait de tant de côtés */
	constexpr double AnneauDebut = 0.08, AnneauFin = 1.05;
	constexpr int32 AnneauCotes = 72;
	/** S17 : une pointe est faite de tant de morceaux, de plus en plus épais vers le bord */
	constexpr int32 PointeSegments = 4;

	/** Courbe douce (0 → 1, en S) : le champ ne s'ouvre ni ne se ferme d'un coup */
	float Doux(float X)
	{
		const float C = FMath::Clamp(X, 0.f, 1.f);
		return C * C * (3.f - 2.f * C);
	}

	float Perlin(double Temps, float FrequenceHz, float Phase)
	{
		return FMath::PerlinNoise1D(static_cast<float>(FMath::Fmod(Temps * static_cast<double>(FrequenceHz) + static_cast<double>(Phase), PeriodePerlin)));
	}

	/** Un nombre de 0 à 1 qui ne dépend que de la ligne et de son passage */
	float Tirage(int32 Ligne, int64 Passage)
	{
		const uint32 Graine = HashCombine(GetTypeHash(Ligne * 7919 + 17), GetTypeHash(Passage));
		return static_cast<float>(FMath::Fmod(static_cast<double>(Graine) * 0.6180339887498949, 1.0));
	}
}

float HotPointTurboEcranCalcul::AvancerTremblement(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointTurboEcranPrive;
	const float Pas = FMath::Max(Dt, 0.f);
	const float Duree = bTurbo ? E.turbo_tremblement_entree_s : E.turbo_tremblement_sortie_s;
	if (Duree <= DureeMin)
	{
		return bTurbo ? 1.f : 0.f;
	}
	return FMath::Clamp(Niveau + (bTurbo ? Pas : -Pas) / Duree, 0.f, 1.f);
}

void HotPointTurboEcranCalcul::Tremblement(double Temps, float Niveau, const FHotPointLigneEffets& E, FVector& DecalageCm, FRotator& Rotation)
{
	using namespace HotPointTurboEcranPrive;
	DecalageCm = FVector::ZeroVector;
	Rotation = FRotator::ZeroRotator;
	const float N = FMath::Clamp(Niveau, 0.f, 1.f);
	if (N <= 0.f)
	{
		return;
	}
	const float Place = E.turbo_tremblement_position_cm * N;
	const float Angle = E.turbo_tremblement_rotation_deg * N;
	DecalageCm.Y = Place * Perlin(Temps, E.turbo_tremblement_position_hz, Phases[0]);
	DecalageCm.Z = Place * Perlin(Temps, E.turbo_tremblement_position_hz, Phases[1]);
	Rotation.Pitch = Angle * Perlin(Temps, E.turbo_tremblement_rotation_hz, Phases[2]);
	Rotation.Yaw = Angle * Perlin(Temps, E.turbo_tremblement_rotation_hz, Phases[3]);
}

float HotPointTurboEcranCalcul::FacteurVitesseLignes(float Kmh)
{
	return FMath::Clamp(FMath::Abs(Kmh) / 150.f, 0.5f, 1.5f);
}

void HotPointTurboEcranCalcul::Lignes(double Phase, float Niveau, const FVector2D& Taille, const FHotPointLigneEffets& E, TArray<FHotPointLigneVitesse>& Sortie)
{
	using namespace HotPointTurboEcranPrive;
	Sortie.Reset();
	const float N = FMath::Clamp(Niveau, 0.f, 1.f);
	const int32 Nombre = FMath::Clamp(FMath::RoundToInt(E.turbo_lignes_nombre), 0, 512);
	if (N <= 0.f || Nombre == 0 || Taille.X <= 0.0 || Taille.Y <= 0.0)
	{
		return;
	}
	const FVector2D Centre = Taille * 0.5;
	const double Rayon = Centre.Size();
	const double Libre = FMath::Clamp(static_cast<double>(E.turbo_lignes_centre_libre), 0.0, 1.0);
	const double Longueur = FMath::Max(static_cast<double>(E.turbo_lignes_longueur), 0.0);
	Sortie.Reserve(Nombre);
	for (int32 Ligne = 0; Ligne < Nombre; ++Ligne)
	{
		// chaque ligne a son départ dans le cycle (nombre d'or : réparties sans se suivre) ; une nouvelle direction à chaque passage
		const double Avance = Phase + static_cast<double>(Ligne) * 0.6180339887498949;
		const int64 Passage = static_cast<int64>(FMath::FloorToDouble(Avance));
		const double Part = Avance - static_cast<double>(Passage);
		const double Direction = 2.0 * UE_DOUBLE_PI * Tirage(Ligne, Passage);
		const FVector2D Sens(FMath::Cos(Direction), FMath::Sin(Direction));
		const double Depart = Rayon * (Libre + Part * (1.0 - Libre));
		FHotPointLigneVitesse Trait;
		Trait.Debut = Centre + Sens * Depart;
		Trait.Fin = Centre + Sens * (Depart + Rayon * Longueur);
		Trait.Opacite = FMath::Clamp(E.turbo_lignes_opacite, 0.f, 1.f) * N * static_cast<float>(FMath::Sin(UE_DOUBLE_PI * Part));
		Sortie.Add(Trait);
	}
}

float HotPointTurboEcranCalcul::AvancerChamp(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointTurboEcranPrive;
	const float Pas = FMath::Max(Dt, 0.f);
	const float Duree = bTurbo ? E.turbo_champ_montee_s : E.turbo_champ_retombee_s;
	if (Duree <= DureeMin)
	{
		return bTurbo ? 1.f : 0.f;
	}
	return FMath::Clamp(Niveau + (bTurbo ? Pas : -Pas) / Duree, 0.f, 1.f);
}

float HotPointTurboEcranCalcul::ChampAjouteDeg(float NiveauChamp, float CoupRestant, const FHotPointLigneEffets& E)
{
	using namespace HotPointTurboEcranPrive;
	// le coup : une bosse qui monte vite (sinus sur le premier tiers) puis retombe en douceur (cosinus² ensuite), nulle au départ et à la fin
	const float Avance = 1.f - FMath::Clamp(CoupRestant, 0.f, 1.f);
	float Bosse = 0.f;
	if (CoupRestant > 0.f)
	{
		Bosse = Avance < 1.f / 3.f ? FMath::Sin(UE_PI * 0.5f * Avance * 3.f) : FMath::Square(FMath::Cos(UE_PI * 0.5f * (Avance - 1.f / 3.f) * 1.5f));
	}
	return FMath::Max(E.turbo_champ_deg, 0.f) * Doux(NiveauChamp) + FMath::Max(E.turbo_champ_coup_deg, 0.f) * Bosse;
}

float HotPointTurboEcranCalcul::AvancerCoup(float CoupRestant, float Dt, const FHotPointLigneEffets& E)
{
	using namespace HotPointTurboEcranPrive;
	if (E.turbo_coup_s <= DureeMin)
	{
		return 0.f;
	}
	return FMath::Clamp(CoupRestant - FMath::Max(Dt, 0.f) / E.turbo_coup_s, 0.f, 1.f);
}

/** Les lignes de vitesse par-dessus l'image : elles se dessinent d'après l'état posé par le modificateur à chaque image */
class SHotPointLignesVitesse : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SHotPointLignesVitesse) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&)
	{
		SetVisibility(EVisibility::HitTestInvisible);
		SetClipping(EWidgetClipping::ClipToBounds);
	}

	void Poser(double InPhase, float InNiveau, float InCoupRestant, const FHotPointLigneEffets& InReglages)
	{
		Phase = InPhase;
		Niveau = InNiveau;
		CoupRestant = InCoupRestant;
		Reglages = InReglages;
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		const FVector2D Taille = AllottedGeometry.GetLocalSize();
		TArray<FHotPointLigneVitesse> Traits;
		HotPointTurboEcranCalcul::Lignes(Phase, Niveau, Taille, Reglages, Traits);
		using namespace HotPointTurboEcranPrive;
		const float Echelle = static_cast<float>(Taille.Y) / HauteurReference;
		const float Epaisseur = FMath::Max(Reglages.turbo_lignes_epaisseur_px * Echelle, 0.5f);

		// S17 : les pointes façon manga : chaque ligne en PointeSegments morceaux, de plus en plus épais et opaques vers le bord de l'écran
		// (un trait effilé vers le centre). Vu avec rendu le 12/11 : un triangle de sommets faits main (MakeCustomVerts sur le pinceau
		// blanc) ne s'affichait pas, les morceaux de MakeLines s'affichent partout
		const bool bPointes = Reglages.turbo_lignes_pointes > 0.5f;
		const int32 Segments = bPointes ? PointeSegments : 1;
		TArray<FVector2D> Points;
		Points.SetNum(2);
		for (const FHotPointLigneVitesse& Trait : Traits)
		{
			if (Trait.Opacite <= 0.f)
			{
				continue;
			}
			for (int32 Segment = 0; Segment < Segments; ++Segment)
			{
				// 0 : le bout tourné vers le centre ; Segments - 1 : le bout au bord de l'écran
				const double A = static_cast<double>(Segment) / Segments, B = static_cast<double>(Segment + 1) / Segments;
				Points[0] = FMath::Lerp(Trait.Debut, Trait.Fin, A);
				Points[1] = FMath::Lerp(Trait.Debut, Trait.Fin, B);
				const float Part = bPointes ? static_cast<float>(B) : 1.f;
				FSlateDrawElement::MakeLines(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None,
					FLinearColor(1.f, 1.f, 1.f, Trait.Opacite * (bPointes ? FMath::Lerp(0.35f, 1.f, Part) : 1.f)), true, FMath::Max(Epaisseur * Part, 1.f));
			}
		}

		// S17 : l'anneau du coup de départ, du centre vers les bords, qui s'amincit et s'efface
		if (CoupRestant > 0.f && Reglages.turbo_anneau_opacite > 0.f)
		{
			const double Avance = 1.0 - FMath::Clamp(static_cast<double>(CoupRestant), 0.0, 1.0);
			const double Sortie = 1.0 - FMath::Square(1.0 - Avance);
			const FVector2D Centre = Taille * 0.5;
			const double Rayon = Centre.Size() * FMath::Lerp(AnneauDebut, AnneauFin, Sortie);
			TArray<FVector2D> Cercle;
			Cercle.SetNum(AnneauCotes + 1);
			for (int32 Cote = 0; Cote <= AnneauCotes; ++Cote)
			{
				const double Angle = 2.0 * UE_DOUBLE_PI * Cote / AnneauCotes;
				Cercle[Cote] = Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Rayon;
			}
			const float Opacite = FMath::Clamp(Reglages.turbo_anneau_opacite, 0.f, 1.f) * static_cast<float>(1.0 - Avance);
			const float Trait = FMath::Max(Reglages.turbo_anneau_epaisseur_px * Echelle * static_cast<float>(1.0 - 0.7 * Avance), 0.5f);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Cercle, ESlateDrawEffect::None,
				FLinearColor(1.f, 1.f, 1.f, Opacite), true, Trait);
			return LayerId + 1;
		}
		return LayerId;
	}

private:
	double Phase = 0.0;
	float Niveau = 0.f;
	float CoupRestant = 0.f;
	FHotPointLigneEffets Reglages;
};

UHotPointTurboEcran::UHotPointTurboEcran(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Priority = HotPointTurboEcranPrive::Priorite;
}

UHotPointTurboEcran* UHotPointTurboEcran::Assurer(APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	if (!Camera)
	{
		return nullptr;
	}
	if (UHotPointTurboEcran* Existant = Cast<UHotPointTurboEcran>(Camera->FindCameraModifierByClass(UHotPointTurboEcran::StaticClass())))
	{
		return Existant;
	}
	return Cast<UHotPointTurboEcran>(Camera->AddNewCameraModifier(UHotPointTurboEcran::StaticClass()));
}

UHotPointTurboEcran* UHotPointTurboEcran::Trouver(const APlayerController* Joueur)
{
	APlayerCameraManager* Camera = Joueur ? Joueur->PlayerCameraManager.Get() : nullptr;
	return Camera ? Cast<UHotPointTurboEcran>(Camera->FindCameraModifierByClass(UHotPointTurboEcran::StaticClass())) : nullptr;
}

void UHotPointTurboEcran::BeginDestroy()
{
	PoserLignes(nullptr, false);
	Super::BeginDestroy();
}

void UHotPointTurboEcran::PoserLignes(APlayerController* Joueur, bool bVoulu)
{
	if (!bVoulu)
	{
		if (Lignes.IsValid())
		{
			if (GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->RemoveViewportWidgetContent(Lignes.ToSharedRef());
			}
			Lignes.Reset();
		}
		return;
	}
	if (Lignes.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	const ULocalPlayer* Local = Joueur ? Joueur->GetLocalPlayer() : nullptr;
	if (!Local || !Local->ViewportClient)
	{
		return;
	}
	Lignes = SNew(SHotPointLignesVitesse);
	Local->ViewportClient->AddViewportWidgetContent(Lignes.ToSharedRef(), HotPointTurboEcranPrive::OrdreLignes);
}

bool UHotPointTurboEcran::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	using namespace HotPointTurboEcranPrive;
	DernierDecalageCm = FVector::ZeroVector;
	DerniereRotation = FRotator::ZeroRotator;
	NombreLignes = 0;

	// la voiture que ce joueur conduit, ses réglages d'effets ; à pied ou sans effets : rien, tout de suite
	APlayerController* Joueur = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	const AHotPointVoiture* Voiture = Joueur ? Cast<AHotPointVoiture>(Joueur->GetPawn()) : nullptr;
	const UHotPointEffetsVoiture* Effets = Voiture && Voiture->IsLocallyControlled() ? Voiture->GetEffets() : nullptr;
	if (!Effets || !Effets->EstPret())
	{
		NiveauTremblement = 0.f;
		NiveauLignes = 0.f;
		NiveauChamp = 0.f;
		CoupRestant = 0.f;
		bTurboAvant = false;
		DernierChampDeg = 0.f;
		PoidsPostTraitement = 0.f;
		PoserLignes(Joueur, false);
		return false;
	}
	const FHotPointLigneEffets& E = Effets->GetReglages();
	// le turbo décidé par le serveur (Tableau.bTurbo, répliqué), jamais d'après les touches de cette machine
	const bool bTurbo = E.turbo_ecran > 0.5f && Voiture->GetTableau().bTurbo;
	const float Pas = FMath::Max(DeltaTime, 0.f);
	Temps += Pas;
	NiveauTremblement = HotPointTurboEcranCalcul::AvancerTremblement(NiveauTremblement, bTurbo, Pas, E);
	NiveauLignes = HotPointEffetsCalcul::AvancerNiveauTurbo(NiveauLignes, bTurbo, Pas, E);
	PhaseLignes = FMath::Fmod(PhaseLignes + Pas * E.turbo_lignes_vitesse * HotPointTurboEcranCalcul::FacteurVitesseLignes(Voiture->GetVitesseKmh()), 1.0e6);
	// S17 : le coup de départ (au moment où le turbo s'allume), le champ de vision
	CoupRestant = bTurbo && !bTurboAvant ? 1.f : HotPointTurboEcranCalcul::AvancerCoup(CoupRestant, Pas, E);
	bTurboAvant = bTurbo;
	NiveauChamp = HotPointTurboEcranCalcul::AvancerChamp(NiveauChamp, bTurbo, Pas, E);
	DernierChampDeg = HotPointTurboEcranCalcul::ChampAjouteDeg(NiveauChamp, CoupRestant, E);
	if (DernierChampDeg > 0.f)
	{
		InOutPOV.FOV = FMath::Clamp(InOutPOV.FOV + DernierChampDeg, 5.f, 170.f);
	}

	// S17 : l'image qui se déforme sur les bords (aberration chromatique, vignette, flou de mouvement, couleurs plus vives), au niveau des
	// lignes ; mêlée au post-traitement de la caméra par le gestionnaire de caméra
	PoidsPostTraitement = NiveauLignes;
	// S17 (13/11) : au volant, le flou de mouvement de base (conduite_flou) remplace celui du moteur : l'image reste lisible en drift
	if (E.conduite_flou >= 0.f && CameraOwner)
	{
		FPostProcessSettings Base;
		Base.bOverride_MotionBlurAmount = true;
		Base.MotionBlurAmount = FMath::Clamp(E.conduite_flou, 0.f, 1.f);
		CameraOwner->AddCachedPPBlend(Base, 1.f);
	}
	if (PoidsPostTraitement > 0.f && CameraOwner)
	{
		FPostProcessSettings Boost;
		Boost.bOverride_SceneFringeIntensity = true;
		Boost.SceneFringeIntensity = FMath::Clamp(E.turbo_aberration, 0.f, 5.f);
		Boost.bOverride_ChromaticAberrationStartOffset = true;
		Boost.ChromaticAberrationStartOffset = 0.25f;
		Boost.bOverride_VignetteIntensity = true;
		Boost.VignetteIntensity = FMath::Clamp(E.turbo_vignette, 0.f, 1.f);
		Boost.bOverride_MotionBlurAmount = true;
		Boost.MotionBlurAmount = FMath::Clamp(E.turbo_flou, 0.f, 1.f);
		Boost.bOverride_ColorSaturation = true;
		Boost.ColorSaturation = FVector4(E.turbo_saturation, E.turbo_saturation, E.turbo_saturation, 1.f);
		CameraOwner->AddCachedPPBlend(Boost, PoidsPostTraitement);
	}

	// le tremblement, ajouté à la vue en service (dans le repère de la caméra)
	if (NiveauTremblement > 0.f)
	{
		HotPointTurboEcranCalcul::Tremblement(Temps, NiveauTremblement, E, DernierDecalageCm, DerniereRotation);
		InOutPOV.Location += InOutPOV.Rotation.RotateVector(DernierDecalageCm);
		InOutPOV.Rotation.Pitch += DerniereRotation.Pitch;
		InOutPOV.Rotation.Yaw += DerniereRotation.Yaw;
	}

	// les lignes : posées tant qu'elles se voient, retirées ensuite
	PoserLignes(Joueur, NiveauLignes > 0.f || CoupRestant > 0.f);
	if (Lignes.IsValid())
	{
		Lignes->Poser(PhaseLignes, NiveauLignes, CoupRestant, E);
	}
	if (NiveauLignes > 0.f)
	{
		TArray<FHotPointLigneVitesse> Traits;
		HotPointTurboEcranCalcul::Lignes(PhaseLignes, NiveauLignes, TailleSansEcran, E, Traits);
		NombreLignes = Traits.Num();
	}
	return false;
}
