// T11 (19/12) : les personnages en 3D du lobby. Voir HotPointSceneLobby.h

#include "UI/HotPointSceneLobby.h"
#include "UI/HotPointOptionsTC4.h"

#include "Animation/AnimSequence.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UnrealEngine.h" // GetCachedScalabilityCVars
#include "HotPoint.h"
#include "Materials/MaterialInterface.h"
#include "Personnages/HotPointAssemblage.h"
#include "Weapons/HotPointArmesDonnees.h"

namespace
{
	const FVector SolSceneLobby(0.f, 0.f, -60000.f);
	constexpr float ChampCameraLobby = 24.f;
	constexpr float RetraitEquipe = 45.f;
	constexpr float MargeSol = 7.f;

	float ReculCameraLobby(float Champ)
	{
		return Champ * 0.5f / FMath::Tan(FMath::DegreesToRadians(ChampCameraLobby * 0.5f));
	}

	TAutoConsoleVariable<float> CVarLumiereLobby(TEXT("HotPoint.Lobby.Lumiere"), 1.f,
		TEXT("T11 : force des lampes sur les personnages du lobby (1 = réglage du jeu)"));
	TAutoConsoleVariable<FString> CVarLampesLobby(TEXT("HotPoint.Lobby.Lampes"), TEXT(""),
		TEXT("T11, réglage : candelas des quatre lampes du lobby, « face/remplissage/contour orange/contour bleu » ; vide = réglage du jeu"));

	AActor* ActeurSceneLobby(UWorld* Monde, const FVector& Place)
	{
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform(Place), P);
	}
}

float UHotPointSceneLobby::DecalageX(int32 Indice)
{
	// lui au milieu ; ses équipiers de part et d'autre
	static const float X[] = { 0.f, -82.f, 82.f, -158.f };
	return X[FMath::Clamp(Indice, 0, 3)];
}

bool UHotPointSceneLobby::Ouvrir(UWorld* Monde)
{
	if (Plateau.IsValid() && Plateau->GetWorld() == Monde && Camera.IsValid())
	{
		return true;
	}
	Fermer();
	AActor* A = ActeurSceneLobby(Monde, SolSceneLobby);
	if (!A)
	{
		return false;
	}
	USceneComponent* Racine = NewObject<USceneComponent>(A, TEXT("Racine"));
	A->SetRootComponent(Racine);
	Racine->RegisterComponent();
	A->SetActorLocation(SolSceneLobby);

	Image = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	Image->ClearColor = FLinearColor(0.f, 0.f, 0.f, 1.f);
	Image->InitCustomFormat(FMath::RoundToInt(Largeur * 1.6f), FMath::RoundToInt(Hauteur * 1.6f), PF_FloatRGBA, true);

	USceneCaptureComponent2D* C = NewObject<USceneCaptureComponent2D>(A, TEXT("Camera"));
	C->bCaptureEveryFrame = false;
	C->bCaptureOnMovement = false;
	C->bAlwaysPersistRenderingState = true;
	C->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	C->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	C->TextureTarget = Image;
	C->FOVAngle = ChampCameraLobby;
	// par SetShowFlagSettings et pas par ShowFlags : le composant remet ShowFlags à zéro quand il s'enregistre (SceneCaptureComponent.cpp,
	// OnRegister -> UpdateShowFlags) ; la brume de la ville, très épaisse à cette profondeur, voilait alors les personnages de brun
	TArray<FEngineShowFlagsSetting> Coupes;
	for (const TCHAR* Nom : { TEXT("Atmosphere"), TEXT("Fog"), TEXT("VolumetricFog"), TEXT("Cloud"), TEXT("SkyLighting"),
		TEXT("LumenGlobalIllumination"), TEXT("LumenReflections"), TEXT("MotionBlur"), TEXT("EyeAdaptation") })
	{
		FEngineShowFlagsSetting F;
		F.ShowFlagName = Nom;
		F.Enabled = false;
		Coupes.Add(F);
	}
	C->SetShowFlagSettings(Coupes);
	C->SetupAttachment(Racine);
	C->RegisterComponent();
	Camera = C;

	// la principale de face à gauche (presque blanche : les tissus noirs restent noirs), un faible remplissage froid, et deux contours
	// derrière, orange et bleu, qui détachent les personnages du fond comme sur nos images
	struct FLampe { FVector Ou; FLinearColor Teinte; float Candelas; bool bOmbre; };
	const FLampe Lampes[] = {
		{ FVector(-190.f, 330.f, 290.f), FLinearColor(1.f, 0.95f, 0.88f), 40.f, true },
		{ FVector(280.f, 260.f, 150.f), FLinearColor(0.50f, 0.68f, 1.f), 17.f, false },
		{ FVector(190.f, -250.f, 300.f), FLinearColor(1.f, 0.54f, 0.27f), 137.f, false },
		{ FVector(-230.f, -230.f, 260.f), FLinearColor(0.29f, 0.53f, 1.f), 138.f, false } };
	for (const FLampe& L : Lampes)
	{
		USpotLightComponent* Lampe = NewObject<USpotLightComponent>(A);
		Lampe->SetupAttachment(Racine);
		Lampe->SetRelativeLocationAndRotation(L.Ou, (FVector(0.f, 0.f, 105.f) - L.Ou).Rotation());
		Lampe->SetMobility(EComponentMobility::Movable);
		Lampe->SetIntensityUnits(ELightUnits::Candelas);
		Lampe->SetIntensity(L.Candelas);
		Lampe->SetLightColor(L.Teinte);
		Lampe->SetAttenuationRadius(1400.f);
		Lampe->SetInnerConeAngle(38.f);
		Lampe->SetOuterConeAngle(58.f);
		Lampe->SetSourceRadius(22.f);
		Lampe->SetCastShadows(L.bOmbre);
		Lampe->SetLightingChannels(false, true, false);
		Lampe->ComponentTags.Add(FName(*FString::SanitizeFloat(L.Candelas)));
		Lampe->RegisterComponent();
	}
	Plateau = A;
	return true;
}

void UHotPointSceneLobby::Placer(FPlace& P, const FHotPointFigurant& V, UWorld* Monde)
{
	const bool bNeuf = !P.Acteur.IsValid();
	AActor* A = P.Acteur.Get();
	if (bNeuf)
	{
		A = ActeurSceneLobby(Monde, SolSceneLobby);
		if (!A)
		{
			return;
		}
		USkeletalMeshComponent* Corps = NewObject<USkeletalMeshComponent>(A, TEXT("Corps"));
		Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		A->SetRootComponent(Corps);
		HotPointAssemblage::PreparerMeneur(Corps);
		Corps->RegisterComponent();
		if (UAnimSequence* Repos = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle")))
		{
			Corps->PlayAnimation(Repos, true);
			Corps->SetPosition(FMath::FRandRange(0.f, Repos->GetPlayLength()), false); // pas tous au même instant de la respiration
		}
		P.Acteur = A;
	}
	USkeletalMeshComponent* Corps = Cast<USkeletalMeshComponent>(A->GetRootComponent());
	const bool bPieces = bNeuf || P.Apparence.Tenue != V.Apparence.Tenue || P.Apparence.Cheveux != V.Apparence.Cheveux || P.Apparence.Barbe != V.Apparence.Barbe;
	if (bPieces) { HotPointAssemblage::Habiller(Corps, V.Apparence); }
	else if (P.Apparence != V.Apparence) { HotPointAssemblage::Ajuster(Corps, V.Apparence); }

	static const FName EtiquetteArme(TEXT("HP_ArmeLobby"));
	if (bNeuf || P.Arme != V.Arme)
	{
		TArray<USceneComponent*> Anciennes;
		for (UActorComponent* X : A->GetComponentsByTag(USceneComponent::StaticClass(), EtiquetteArme)) { Anciennes.Add(Cast<USceneComponent>(X)); }
		for (USceneComponent* X : Anciennes)
		{
			const TArray<USceneComponent*> Morceaux = X->GetAttachChildren(); // ses pièces (lunette, chargeur…)
			for (USceneComponent* M : Morceaux) { if (M) { M->DestroyComponent(); } }
			X->DestroyComponent();
		}
		FHotPointLigneArmeVisuel Vu;
		if (!V.Arme.IsNone() && HotPointArmesDonnees::TrouverVisuel(V.Arme, Vu) && !Vu.point_etui.IsNone())
		{
			UMeshComponent* Arme = nullptr;
			UObject* Maillage = LoadObject<UObject>(nullptr, *Vu.maillage);
			if (USkeletalMesh* Os = Cast<USkeletalMesh>(Maillage))
			{
				USkeletalMeshComponent* X = NewObject<USkeletalMeshComponent>(A);
				X->SetSkeletalMeshAsset(Os);
				Arme = X;
			}
			else if (UStaticMesh* Fixe = Cast<UStaticMesh>(Maillage))
			{
				UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(A);
				X->SetStaticMesh(Fixe);
				Arme = X;
			}
			if (Arme)
			{
				Arme->ComponentTags.Add(EtiquetteArme);
				Arme->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Arme->SetupAttachment(Corps, Vu.point_etui);
				Arme->SetRelativeLocationAndRotation(FVector(Vu.etui_x, Vu.etui_y, Vu.etui_z), FRotator(Vu.etui_tangage, Vu.etui_lacet, Vu.etui_roulis));
				Arme->RegisterComponent();
				if (USkeletalMeshComponent* X = Cast<USkeletalMeshComponent>(Arme)) { HotPointArmesDonnees::MonterPieces(X, Vu.pieces, [](UPrimitiveComponent*) {}); }
			}
		}
	}
	P.Apparence = V.Apparence;
	P.Arme = V.Arme;
	P.Grade = V.Grade;
	HotPointAssemblage::PoserBarrettes(Corps, V.Grade);
	for (UPrimitiveComponent* X : TInlineComponentArray<UPrimitiveComponent*>(A))
	{
		X->SetLightingChannels(false, true, false);
		if (UMeshComponent* M = Cast<UMeshComponent>(X)) { M->bForceMipStreaming = true; } // aucune vue ne réclame ses textures
	}
}

int32 UHotPointSceneLobby::MatieresEnPreparation(int32* Incompletes) const
{
	int32 N = 0;
#if WITH_EDITOR
	// le jeu se lance par l'éditeur (Jouer.bat -game) : une matière neuve s'y prépare en route et se montre grise ou blanche d'ici là
	for (const FPlace& P : Places)
	{
		const AActor* A = P.Acteur.Get();
		if (!A) { continue; }
		for (UPrimitiveComponent* X : TInlineComponentArray<UPrimitiveComponent*>(A))
		{
			for (int32 I = 0; I < X->GetNumMaterials(); ++I)
			{
				const UMaterialInterface* M = X->GetMaterial(I);
				N += M && M->IsCompiling() ? 1 : 0;
				if (Incompletes) { *Incompletes += M && !M->IsComplete() ? 1 : 0; }
			}
		}
	}
#endif
	return N;
}

bool UHotPointSceneLobby::TexturesLa() const
{
	for (const FPlace& P : Places)
	{
		const AActor* A = P.Acteur.Get();
		if (!A) { continue; }
		for (UPrimitiveComponent* X : TInlineComponentArray<UPrimitiveComponent*>(A))
		{
			TArray<UTexture*> Textures;
			X->GetUsedTextures(Textures, GetCachedScalabilityCVars().MaterialQualityLevel);
			for (UTexture* T : Textures)
			{
				UTexture2D* T2 = Cast<UTexture2D>(T);
				if (!T2 || T2->IsCurrentlyVirtualTextured()) { continue; }
				// assez fine pour l'écran suffit : la toute dernière taille n'arrive parfois jamais (mémoire des textures pleine)
				const int32 Cote = FMath::Max(T2->GetSizeX(), T2->GetSizeY());
				const int32 Manque = FMath::Max(0, T2->GetNumMips() - T2->GetNumResidentMips());
#if WITH_EDITOR
				if (T2->IsDefaultTexture()) { return false; }
#endif
				if (Cote <= 0 || !T2->GetResource() || (Cote >> Manque) < FMath::Min(Cote, 256)) { return false; }
			}
		}
	}
	return true;
}

void UHotPointSceneLobby::Suivre(UWorld* Monde, const TArray<FHotPointFigurant>& Voulus, float Angle, float Dt)
{
	const float Ecart = FMath::FindDeltaAngleDegrees(AngleAffiche, Angle);
	const bool bTourne = FMath::Abs(Ecart) > .05f;
	AngleAffiche = !bTourne || HotPointOptionsTC4::ModeConfort() ? Angle :
		FRotator::NormalizeAxis(AngleAffiche + Ecart * (1.f-FMath::Exp(-Dt*18.f)));
	if (!Monde || Voulus.Num() == 0 || !Ouvrir(Monde))
	{
		return;
	}
	// on le montre habillé ; 20 s au plus, pour ne jamais laisser le QG vide
	if (!bHabille && bPrete)
	{
		AttenteS += FMath::Min(Dt, 0.1f);
		DepuisVerif += Dt;
		if (DepuisVerif > 0.2f)
		{
			DepuisVerif = 0.f;
			// deux vérifications bonnes de suite : une matière peut commencer à se préparer juste après la première photo
			int32 Incompletes = 0;
			const int32 Prepare = MatieresEnPreparation(&Incompletes);
			Bonnes = Prepare == 0 ? Bonnes + 1 : 0;
			TexturesS = Bonnes >= 2 ? TexturesS + 0.2f : 0.f;
			const bool bLa = Bonnes >= 2 && TexturesLa();
			if (bLa || TexturesS > 2.f || AttenteS > 20.f)
			{
				bHabille = true;
				UE_LOG(LogHotPoint, Display, TEXT("SCENE LOBBY : personnage montre apres %.1f s (textures %s, matieres en preparation %d, incompletes %d)"), AttenteS, bLa ? TEXT("la") : TEXT("en retard"), Prepare, Incompletes);
			}
		}
	}
	if (bHabille) { Apparition = FMath::Min(1.f, Apparition + FMath::Min(Dt, 0.1f) * 3.f); }
	const int32 N = FMath::Min(Voulus.Num(), 4);
	while (Places.Num() > N)
	{
		if (AActor* A = Places.Last().Acteur.Get()) { A->Destroy(); }
		Places.Pop();
	}
	bool bChange = false;
	for (int32 I = 0; I < N; ++I)
	{
		const bool bNouveau = !Places.IsValidIndex(I);
		if (bNouveau) { Places.AddDefaulted(); }
		FPlace& P = Places[I];
		if (bNouveau || !P.Acteur.IsValid() || P.Apparence != Voulus[I].Apparence || P.Arme != Voulus[I].Arme || P.Grade != Voulus[I].Grade)
		{
			Placer(P, Voulus[I], Monde);
			bChange = true;
		}
		if (AActor* A = P.Acteur.Get())
		{
			// le mannequin regarde +Y, la caméra est en +Y ; les équipiers un pas derrière, tournés vers le milieu
			const float X = DecalageX(I);
			A->SetActorLocationAndRotation(SolSceneLobby + FVector(X, I == 0 ? 0.f : -RetraitEquipe, 0.f), FRotator(0.f, I == 0 ? AngleAffiche : X * 0.10f, 0.f));
		}
	}
	// le cadre s'ouvre pour l'équipe entière (au moins 1,98 m de haut : un homme debout remplit la page)
	float Demi = 0.f;
	for (int32 I = 0; I < N; ++I) { Demi = FMath::Max(Demi, FMath::Abs(DecalageX(I)) + 52.f); }
	const float Voulu = FMath::Max(202.f * Largeur / Hauteur, Demi * 2.f);
	Champ = Champ <= 0.f ? Voulu : FMath::FInterpTo(Champ, Voulu, Dt, 6.f);
	DepuisPhoto += Dt;
	const float Intervalle = bTourne ? 1.f/60.f : 1.f/30.f;
	if (DepuisPhoto < Intervalle && !bChange)
	{
		return;
	}
	DepuisPhoto = FMath::Fmod(DepuisPhoto,Intervalle);
	USceneCaptureComponent2D* C = Camera.Get();
	const float Recul = ReculCameraLobby(Champ);
	const float Haut = Champ * Hauteur / Largeur;
	C->SetWorldLocationAndRotation(SolSceneLobby + FVector(0.f, Recul, Haut * 0.5f - MargeSol), FRotator(0.f, -90.f, 0.f));
	C->ShowOnlyActors.Reset();
	for (const FPlace& P : Places) { if (AActor* A = P.Acteur.Get()) { C->ShowOnlyActors.Add(A); } }
	if (AActor* A = Plateau.Get())
	{
		TArray<FString> Reglees;
		CVarLampesLobby.GetValueOnGameThread().ParseIntoArray(Reglees, TEXT("/"));
		int32 Rang = 0;
		for (USpotLightComponent* L : TInlineComponentArray<USpotLightComponent*>(A))
		{
			const int32 N4 = Rang++;
			const float Voulue = Reglees.IsValidIndex(N4) ? FCString::Atof(*Reglees[N4]) : L->ComponentTags.Num() ? FCString::Atof(*L->ComponentTags[0].ToString()) * CVarLumiereLobby.GetValueOnGameThread() : 0.f;
			if (!FMath::IsNearlyEqual(L->Intensity, Voulue)) { L->SetIntensity(Voulue); }
		}
	}
	C->CaptureScene();
	ChampCapture = Champ; // Le dessin Slate peut tourner plus vite que la capture.
	bPrete = true;
}

FVector2f UHotPointSceneLobby::Projeter(int32 Indice, float Altitude) const
{
	if (ChampCapture <= 0.f) { return FVector2f(Largeur * 0.5f, Hauteur); }
	const float Recul = ReculCameraLobby(ChampCapture);
	const float Perspective = Indice == 0 ? 1.f : Recul / (Recul + RetraitEquipe);
	const float Px = Largeur / ChampCapture;
	return FVector2f(Largeur * 0.5f, Hauteur * 0.5f)
		+ FVector2f(DecalageX(Indice) * Px, Hauteur * 0.5f - (MargeSol + Altitude) * Px) * Perspective;
}

void UHotPointSceneLobby::Fermer()
{
	for (const FPlace& P : Places) { if (AActor* A = P.Acteur.Get()) { A->Destroy(); } }
	Places.Reset();
	if (AActor* A = Plateau.Get()) { A->Destroy(); }
	Plateau.Reset();
	Camera.Reset();
	Image = nullptr;
	Champ = 0.f;
	ChampCapture = 0.f;
	Apparition = 0.f;
	AttenteS = 0.f;
	TexturesS = 0.f;
	Bonnes = 0;
	bHabille = false;
	bPrete = false;
}
