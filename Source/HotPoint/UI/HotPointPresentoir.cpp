// UI1 (26/12) : le présentoir en 3D du marché et du garage. Voir HotPointPresentoir.h

#include "UI/HotPointPresentoir.h"
#include "UI/HotPointOptionsTC4.h"

#include "Components/RectLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Vehicles/Habillage/HotPointFinitions.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Salon/HotPointBoutique.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Weapons/HotPointArmesDonnees.h"

namespace
{
	const FVector LieuPresentoir(40000.f, 0.f, -60000.f);
	constexpr float ChampPresentoir = 24.f;

	TAutoConsoleVariable<float> CVarLumierePresentoir(TEXT("HotPoint.Presentoir.Lumiere"), 1.f,
		TEXT("UI1 : force des lampes du présentoir du marché et du garage (1 = réglage du jeu)"));

	/** Les lampes d'un studio photo : ou (en rayons de l'objet), taille (en rayons), teinte, éclairement voulu sur l'objet (lux) */
	struct FLampeStudio { FVector Ou; FVector2D Taille; FLinearColor Teinte; float Lux; };
	const FLampeStudio Studio[] = {
		// caméra en -X : devant l'objet. Grande boîte à lumière au-dessus, un peu en avant
		{ FVector(-0.7f, 0.f, 2.6f), FVector2D(3.4f, 2.2f), FLinearColor(1.f, 0.95f, 0.88f), 7.0f },
		// bande latérale gauche (reflet long sur les flancs), froide
		{ FVector(-1.6f, -2.5f, 0.7f), FVector2D(0.7f, 2.6f), FLinearColor(0.72f, 0.84f, 1.f), 4.2f },
		// bande latérale droite, chaude
		{ FVector(-1.8f, 2.4f, 0.9f), FVector2D(0.7f, 2.4f), FLinearColor(1.f, 0.86f, 0.70f), 3.4f },
		// remplissage bas de face, faible
		{ FVector(-3.0f, 0.2f, 0.1f), FVector2D(2.4f, 1.0f), FLinearColor(0.85f, 0.90f, 1.f), 1.1f },
		// contours derrière : or d'un côté, bleu nuit de l'autre (les couleurs des menus)
		{ FVector(1.9f, 1.9f, 1.3f), FVector2D(0.8f, 1.8f), FLinearColor(1.f, 0.62f, 0.26f), 11.f },
		{ FVector(1.9f, -1.9f, 1.3f), FVector2D(0.8f, 1.8f), FLinearColor(0.34f, 0.52f, 1.f), 9.f } };

	FString CheminModele(const FHotPointArticle& Article)
	{
		if (Article.Categorie == EHotPointCategorieArticle::Arme)
		{
			FHotPointLigneArmeVisuel Vu;
			return HotPointArmesDonnees::TrouverVisuel(Article.Objet, Vu) ? Vu.maillage : FString();
		}
		if (Article.Categorie == EHotPointCategorieArticle::Voiture)
		{
			FHotPointCarrosserie C;
			return HotPointCarrosserie::Trouver(Article.Objet, C) ? C.Modele3D.ToString() : FString();
		}
		return FString();
	}
}

bool UHotPointPresentoir::Sait(const FHotPointArticle& Article)
{
	static TMap<FName, bool> Deja;
	if (const bool* B = Deja.Find(Article.Nom)) { return *B; }
	return Deja.Add(Article.Nom, !CheminModele(Article).IsEmpty());
}

bool UHotPointPresentoir::Ouvrir(UWorld* Monde)
{
	if (Plateau.IsValid() && Plateau->GetWorld() == Monde && Camera.IsValid() && Image)
	{
		return true;
	}
	Fermer();
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* A = Monde->SpawnActor<AActor>(AActor::StaticClass(), FTransform(LieuPresentoir), P);
	if (!A)
	{
		return false;
	}
	USceneComponent* Racine = NewObject<USceneComponent>(A, TEXT("Racine"));
	A->SetRootComponent(Racine);
	Racine->RegisterComponent();
	A->SetActorLocation(LieuPresentoir);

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
	C->FOVAngle = ChampPresentoir;
	// comme HotPointSceneLobby : par SetShowFlagSettings, sinon le composant remet tout à zéro en s'enregistrant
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
	for (int32 I = 0; I < UE_ARRAY_COUNT(Studio); ++I)
	{
		URectLightComponent* Lampe = NewObject<URectLightComponent>(A);
		Lampe->SetupAttachment(Racine);
		Lampe->SetMobility(EComponentMobility::Movable);
		Lampe->SetIntensityUnits(ELightUnits::Candelas);
		Lampe->SetLightColor(Studio[I].Teinte);
		Lampe->SetBarnDoorLength(0.f);
		Lampe->SetCastShadows(I == 0);
		Lampe->SetLightingChannels(false, true, false);
		Lampe->RegisterComponent();
	}
	Plateau = A;
	return true;
}

void UHotPointPresentoir::Montrer(UWorld* Monde, const FHotPointArticle& Article, bool bPolice, float Dt)
{
	if (!Monde || !Sait(Article) || !Ouvrir(Monde))
	{
		return;
	}
	Dt = FMath::Min(Dt, 0.1f);
	if (Voulu != Article.Nom)
	{
		Voulu = Article.Nom;
		if (Chargement.IsValid()) { Chargement->CancelHandle(); }
		Chargement = UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(CheminModele(Article)), FStreamableDelegate(), FStreamableManager::AsyncLoadHighPriority);
	}
	if (Montre != Voulu)
	{
		if (Chargement.IsValid() && !Chargement->HasLoadCompleted())
		{
			return;
		}
		Monter(Article, bPolice);
	}
	if (!Objet.IsValid())
	{
		return;
	}
	DepuisS += Dt;
	DepuisPhoto += Dt;
	// Rotation inertielle indépendante de la cadence, arrêtée au repos en mode confort.
	const bool bSobre = HotPointOptionsTC4::ModeConfort();
	const bool bTourne = FMath::Abs(Elan) > .01f;
	const float Pas = bSobre ? Elan : Elan * (1.f - FMath::Exp(-Dt * 12.f));
	Elan -= Pas;
	Tour += Pas;
	if (!bSobre) TempsAuto += Dt;
	const bool bFige = bSobre && bPrete && DepuisS > 1.5f && !bTourne && !bMouvement;
	if (bTourne) bMouvement = true;
	// Un objet en manipulation est prioritaire. Au repos, réduire les captures de scène en double.
	const float Periode = bMouvement ? 1.f/60.f : (bVoiture ? 1.f/32.f : 1.f/24.f);
	if (!bFige && DepuisPhoto >= Periode)
	{
		DepuisPhoto = FMath::Fmod(DepuisPhoto, Periode);
		Photographier();
		bMouvement = false;
	}
}

void UHotPointPresentoir::Monter(const FHotPointArticle& Article, bool bPolice)
{
	if (AActor* Vieux = Objet.Get()) { Vieux->Destroy(); }
	Objet.Reset();
	Montre = Article.Nom;
#if WITH_EDITOR
	bInspectionFaite = false;
#endif
	bPrete = false;
	bVoiture = Article.Categorie == EHotPointCategorieArticle::Voiture;
	Tour = 0.f;
	Elan = 0.f;
	TempsAuto = 0.f;
	bMouvement = false;
	DepuisS = 0.f;
	DepuisPhoto = 1.f;
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* A = Plateau->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform(LieuPresentoir), P);
	if (!A)
	{
		return;
	}
	// avant de monter les morceaux : sans collision, aucun n'entre dans la physique du jeu. Le 26/12, changer de voiture exposée a fait
	// planter Chaos (mise à jour de sa structure pendant que les corps partaient)
	A->SetActorEnableCollision(false);
	USceneComponent* Racine = NewObject<USceneComponent>(A, TEXT("Racine"));
	A->SetRootComponent(Racine);
	Racine->SetMobility(EComponentMobility::Movable);
	Racine->RegisterComponent();
	A->SetActorLocation(LieuPresentoir);
	bool bMonte = false;
	if (bVoiture)
	{
		FHotPointCarrosserie C;
		if (HotPointCarrosserie::Trouver(Article.Objet, C))
		{
			if (UDVKCarVisualSet* Ensemble = Cast<UDVKCarVisualSet>(C.Modele3D.TryLoad()))
			{
				UHotPointVisuel3D* V = NewObject<UHotPointVisuel3D>(A, TEXT("Voiture"));
				V->SetupAttachment(Racine);
				V->RegisterComponent();
				FHotPointEquipementPolice Police;
				const bool bService = HotPointHabillage::Police(C.Nom, Police) && bPolice;
				bMonte = V->Monter(Ensemble, bService ? &Police : nullptr);
				// la même peinture que la voiture livrée en ville (AHotPointVoiture::AppliquerHabillage)
				const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(C.Nom);
				if (bMonte && Peintures.Num() > 0)
				{
					FHotPointPeinture Caisse = Peintures[FMath::Clamp(HotPointBoutique::PeintureVoiture(Article.Objet), 0, Peintures.Num() - 1)];
					if (!bService && Caisse.bLivree)
					{
						if (const FHotPointPeinture* Usine = Peintures.FindByPredicate([](const FHotPointPeinture& X) { return !X.bLivree; })) { Caisse = *Usine; }
					}
					V->Peindre(Caisse, bService && Police.PortesBlanches() && Peintures.Num() > 1 ? &Peintures[1] : nullptr);
				}
				// les vitres du jeu sont peintes pour le plein soleil (bleu clair) : au studio, des vitres teintées, laquées noir
				if (UMaterialInterface* Laque = bMonte ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicules/Materiaux/M_LaqueParc.M_LaqueParc")) : nullptr)
				{
					for (const FDVKVisualNode& Noeud : Ensemble->Nodes)
					{
						const FString Nom = Noeud.Name.ToString();
						UStaticMeshComponent* Vitre = (Nom == TEXT("CAISSE_VITRE") || Nom == TEXT("PORTE_G_VITRE") || Nom == TEXT("PORTE_D_VITRE") || Nom == TEXT("COFFRE_VITRE") || Nom == TEXT("INTERIEUR_VITRE")) ? V->GetMorceau(Noeud.Name) : nullptr;
						if (!Vitre) { continue; }
						for (int32 I = 0; I < Vitre->GetNumMaterials(); ++I) { Vitre->SetMaterial(I, Laque); }
						Vitre->SetCustomPrimitiveDataVector4(0, FVector4(0.009, 0.016, 0.024, 0.18));
						Vitre->SetCustomPrimitiveDataVector4(4, FVector4(0.19, 0.17, 0.0, 0.0));
					}
				}
				V->DefinirService(bService);
				V->DefinirVersion(!bService && HotPointFinitions::PrepareeAuGarage(C.Nom));
				V->DefinirPhares(false, false, true);
			}
		}
	}
	else
	{
		FHotPointLigneArmeVisuel Vu;
		if (HotPointArmesDonnees::TrouverVisuel(Article.Objet, Vu))
		{
			UObject* Maillage = LoadObject<UObject>(nullptr, *Vu.maillage);
			if (USkeletalMesh* Os = Cast<USkeletalMesh>(Maillage))
			{
				USkeletalMeshComponent* X = NewObject<USkeletalMeshComponent>(A, TEXT("Arme"));
				X->SetSkeletalMeshAsset(Os);
				X->SetupAttachment(Racine);
				X->RegisterComponent();
				HotPointArmesDonnees::MonterPieces(X, Vu.pieces, [](UPrimitiveComponent*) {});
				bMonte = true;
			}
			else if (UStaticMesh* Fixe = Cast<UStaticMesh>(Maillage))
			{
				UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(A, TEXT("Arme"));
				X->SetStaticMesh(Fixe);
				X->SetupAttachment(Racine);
				X->RegisterComponent();
				bMonte = true;
			}
		}
	}
	if (!bMonte)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("PRESENTOIR : pas de modele pour %s"), *Article.Nom.ToString());
		A->Destroy();
		return;
	}
	FBox Boite(ForceInit);
	for (UPrimitiveComponent* X : TInlineComponentArray<UPrimitiveComponent*>(A))
	{
		X->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		X->SetLightingChannels(false, true, false);
		UMeshComponent* M = Cast<UMeshComponent>(X);
		if (M) { M->bForceMipStreaming = true; }
		if (M && M->IsVisible()) { Boite += M->Bounds.GetBox(); }
	}
	Objet = A;
	Centre = Boite.GetCenter() - LieuPresentoir;
	const FVector Demi = Boite.GetExtent();
	DemiHauteur = FMath::Max(1.f, Demi.Z);
	Rayon = FMath::Max(5.f, FVector2D(Demi.X, Demi.Y).Size());
	// le studio à l'échelle de l'objet : mêmes angles et même éclairement pour un pistolet et pour une voiture
	int32 Rang = 0;
	for (URectLightComponent* L : TInlineComponentArray<URectLightComponent*>(Plateau.Get()))
	{
		const FLampeStudio& S = Studio[FMath::Min<int32>(Rang++, UE_ARRAY_COUNT(Studio) - 1)];
		const FVector Ou = S.Ou * Rayon;
		L->SetRelativeLocationAndRotation(Ou, (-Ou).Rotation());
		L->SetSourceWidth(S.Taille.X * Rayon);
		L->SetSourceHeight(S.Taille.Y * Rayon);
		L->SetAttenuationRadius(Rayon * 12.f);
		L->SetIntensity(S.Lux * FMath::Square(Ou.Size() / 100.f) * CVarLumierePresentoir.GetValueOnGameThread() * (bVoiture ? 0.25f : 0.60f));
	}
	UE_LOG(LogHotPoint, Display, TEXT("PRESENTOIR : %s, rayon %.0f cm, hauteur %.0f cm"), *Article.Nom.ToString(), Rayon, DemiHauteur * 2.f);
}

void UHotPointPresentoir::Tourner(float Degres)
{
	Elan += Degres;
}

void UHotPointPresentoir::Photographier()
{
	AActor* A = Objet.Get();
	USceneCaptureComponent2D* C = Camera.Get();
	if (!A || !C)
	{
		return;
	}
#if WITH_EDITOR
	// Inspection TC1 hors écran. Vues reproductibles de la silhouette, sans toucher
	// aux photos du marché. Le mode normal ne lit jamais les pixels du GPU ici.
	static const bool bControle = FParse::Param(FCommandLine::Get(), TEXT("InspectionTole"));
	if (bControle && bVoiture && bPrete && DepuisS >= .65f && !bInspectionFaite)
	{
		bInspectionFaite = true;
		auto* V = A->FindComponentByClass<UHotPointVisuel3D>();
		const bool bKit = V && V->EstVersionPreparee();
		const FString Dossier = FPaths::ProjectSavedDir() / TEXT("Claude/InspectionTole") / Montre.ToString();
		IFileManager::Get().MakeDirectory(*Dossier, true);
		for (int32 Version=0; Version<(bKit ? 2 : 1); ++Version)
		{
			if (bKit) V->DefinirVersion(Version != 0);
			for (int32 Degres : {0, 45, 90, 135, 180, 225, 270, 315})
			{
				const FRotator Vue(0.f, Degres, 0.f);
				A->SetActorLocationAndRotation(LieuPresentoir - Vue.RotateVector(Centre), Vue);
				C->CaptureScene();
				if (!Enregistrer(Dossier / FString::Printf(TEXT("%d_%03d.png"), Version, Degres)))
					UE_LOG(LogHotPoint, Error, TEXT("Inspection incomplète %s"), *Dossier);
			}
		}
	}
#endif
	// la voiture tourne lentement, l'avant vers nous au début ; l'arme reste de profil (canon à droite) et se balance un peu
	const float Lacet = bVoiture ? 218.f + TempsAuto * 9.f + Tour : 14.f * FMath::Sin(TempsAuto * 0.55f) + Tour;
	const FRotator R(0.f, Lacet, 0.f);
	// l'objet tourne autour de son propre centre, posé au milieu de la scène
	A->SetActorLocationAndRotation(LieuPresentoir - R.RotateVector(Centre), R);
	const float Tangage = bVoiture ? -9.f : -6.f;
	const float DemiChamp = FMath::Tan(FMath::DegreesToRadians(ChampPresentoir * 0.5f));
	// tout l'objet tient dans le cadre, quel que soit son angle
	const float Recul = FMath::Max(Rayon * 1.04f / DemiChamp, (DemiHauteur + Rayon * 0.2f) * 1.1f / (DemiChamp * Hauteur / Largeur)) + (bVoiture ? Rayon * 0.35f : 0.f);
	const FRotator Regard(Tangage, 0.f, 0.f);
	C->SetWorldLocationAndRotation(LieuPresentoir - Regard.Vector() * Recul, Regard);
	C->ShowOnlyActors.Reset();
	C->ShowOnlyActors.Add(A);
	C->CaptureScene();
	bPrete = true;
}

bool UHotPointPresentoir::Enregistrer(const FString& Fichier)
{
	FTextureRenderTargetResource* Res = bPrete && Image ? Image->GameThread_GetRenderTargetResource() : nullptr;
	TArray<FLinearColor> Pixels;
	if (!Res || !Res->ReadLinearColorPixels(Pixels))
	{
		return false;
	}
	const int32 L = Image->SizeX, H = Image->SizeY;
	int32 X0 = L, X1 = -1, Y0 = H, Y1 = -1;
	for (int32 Y = 0; Y < H; ++Y)
	{
		for (int32 X = 0; X < L; ++X)
		{
			FLinearColor& P = Pixels[Y * L + X];
			const float A = FMath::Clamp(1.f - P.A, 0.f, 1.f); // la capture donne l'opacité à l'envers
			P = A > 0.004f ? FLinearColor(P.R / A, P.G / A, P.B / A, A) : FLinearColor(0.f, 0.f, 0.f, 0.f);
			if (A > 0.05f) { X0 = FMath::Min(X0, X); X1 = FMath::Max(X1, X); Y0 = FMath::Min(Y0, Y); Y1 = FMath::Max(Y1, Y); }
		}
	}
	if (X1 <= X0 || Y1 <= Y0)
	{
		return false;
	}
	FImage Sortie(X1 - X0 + 1, Y1 - Y0 + 1, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	TArrayView64<FColor> Vers = Sortie.AsBGRA8();
	for (int32 Y = 0; Y < Sortie.SizeY; ++Y)
	{
		for (int32 X = 0; X < Sortie.SizeX; ++X) { Vers[static_cast<int64>(Y) * Sortie.SizeX + X] = Pixels[(Y + Y0) * L + X + X0].GetClamped().ToFColor(true); }
	}
	return FImageUtils::SaveImageByExtension(*Fichier, Sortie);
}

void UHotPointPresentoir::Fermer()
{
	if (Chargement.IsValid()) { Chargement->CancelHandle(); }
	Chargement.Reset();
	if (AActor* A = Objet.Get()) { A->Destroy(); }
	if (AActor* A = Plateau.Get()) { A->Destroy(); }
	Objet.Reset();
	Plateau.Reset();
	Camera.Reset();
	Image = nullptr;
	Voulu = NAME_None;
	Montre = NAME_None;
	bPrete = false;
}
