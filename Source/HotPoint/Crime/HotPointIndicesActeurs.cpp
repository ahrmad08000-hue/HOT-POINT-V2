// Les traces visibles d'une scène de crime : voir HotPointIndicesActeurs.h

#include "Crime/HotPointIndicesActeurs.h"
#include "Crime/HotPointIndices.h"
#include "Crime/HotPointIndicesDonnees.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointPersonnage.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"

namespace HotPointIndicesDessin
{
	/** Le lacet qui aligne l'axe +Y d'un maillage (ruban, corps, housse) sur la direction (Dx, Dy) [degrés] */
	float LacetAxeY(double Dx, double Dy)
	{
		return static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(-Dx, Dy)));
	}

	/** Une douille dessinée : son maillage et sa place (locale) */
	struct FDouille
	{
		FHotPointLigneIndiceAsset Asset;
		FTransform Place;
	};

	/** Les douilles d'un tas, tirées de la graine : la même suite sur toutes les machines (au sol et, relevé, pour les étiquettes) */
	TArray<FDouille> Douilles(FName Famille, int32 Nombre, int32 Graine)
	{
		const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
		TArray<FDouille> Sortie;
		const TArray<FHotPointLigneIndiceAsset> Couchees = HotPointIndicesDonnees::Variantes(Famille, TEXT("COUCHEE"));
		if (Couchees.IsEmpty())
		{
			return Sortie;
		}
		const TArray<FHotPointLigneIndiceAsset> Debout = HotPointIndicesDonnees::Variantes(Famille, TEXT("DEBOUT"));
		const TArray<FHotPointLigneIndiceAsset> Abimees = HotPointIndicesDonnees::Variantes(Famille, TEXT("ABIMEE"));
		const TArray<FHotPointLigneIndiceAsset> AbimeesDebout = HotPointIndicesDonnees::Variantes(Famille, TEXT("ABIMEE_DEBOUT"));
		FRandomStream Hasard(Graine);
		for (int32 i = 0; i < Nombre; ++i)
		{
			// au hasard dans un disque, un peu plus loin pour les dernières (les douilles roulent)
			const float Rayon = FMath::Sqrt(Hasard.FRand()) * R.douille_dispersion_cm;
			const float Angle = Hasard.FRand() * UE_TWO_PI;
			const float Tirage = Hasard.FRand() * 100.f;
			const bool bAbimeeDebout = Hasard.FRand() < 0.3f;
			const float Choix = Hasard.FRand();
			const float Lacet = Hasard.FRandRange(0.f, 360.f);
			const TArray<FHotPointLigneIndiceAsset>* Liste = &Couchees;
			if (Tirage < R.part_debout_pct && !Debout.IsEmpty())
			{
				Liste = &Debout;
			}
			else if (Tirage < R.part_debout_pct + R.part_abimee_pct && !Abimees.IsEmpty())
			{
				Liste = (bAbimeeDebout && !AbimeesDebout.IsEmpty()) ? &AbimeesDebout : &Abimees;
			}
			FDouille D;
			D.Asset = (*Liste)[FMath::Min(Liste->Num() - 1, FMath::FloorToInt(Choix * Liste->Num()))];
			D.Place = FTransform(FRotator(0.f, Lacet, 0.f), FVector(FMath::Cos(Angle) * Rayon, FMath::Sin(Angle) * Rayon, 0.f));
			Sortie.Add(D);
		}
		return Sortie;
	}

	FHotPointLigneIndiceAsset AuHasard(FName Famille, FRandomStream& Hasard)
	{
		const TArray<FHotPointLigneIndiceAsset> Liste = HotPointIndicesDonnees::Famille(Famille);
		if (Liste.IsEmpty())
		{
			UE_LOG(LogHotPoint, Error, TEXT("Indices : famille '%s' vide (Data/Indices_Assets.csv)"), *Famille.ToString());
			return FHotPointLigneIndiceAsset();
		}
		return Liste[Hasard.RandRange(0, Liste.Num() - 1)];
	}
}

using namespace HotPointIndicesDessin;

// ============================================================================================================
// Ce qui est commun : dessiner à partir de l'état
// ============================================================================================================

AHotPointIndicesVisuel::AHotPointIndicesVisuel()
{
	PrimaryActorTick.bCanEverTick = false;
	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	RootComponent = Racine;
	bReplicates = true;
	SetNetUpdateFrequency(2.f);
	NetDormancy = DORM_DormantAll;
	SetNetCullDistanceSquared(FMath::Square(100.f * 100.f));
}

void AHotPointIndicesVisuel::BeginPlay()
{
	Super::BeginPlay();
	// la distance du CSV, sauf pour un acteur qui en demande plus (le ruban se voit de plus loin)
	SetNetCullDistanceSquared(FMath::Max(GetNetCullDistanceSquared(), FMath::Square(HotPointIndicesDonnees::Reglages().distance_reseau_m * 100.f)));
	Redessiner();
}

void AHotPointIndicesVisuel::EtatChange()
{
	FlushNetDormancy();
	ForceNetUpdate();
	Redessiner();
}

void AHotPointIndicesVisuel::Redessiner()
{
	SuivreEtat();
	if (GetNetMode() == NM_DedicatedServer || !GetWorld())
	{
		return;
	}
	for (USceneComponent* C : Dessines)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	Dessines.Empty();
	ParMaillage.Empty();
	Dessiner();
}

TArray<FString> AHotPointIndicesVisuel::CheminsDessines() const
{
	TArray<FString> Chemins;
	for (const USceneComponent* C : Dessines)
	{
		if (const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C))
		{
			if (M->GetStaticMesh())
			{
				Chemins.Add(M->GetStaticMesh()->GetPathName());
			}
		}
		else if (const UDecalComponent* D = Cast<UDecalComponent>(C))
		{
			if (D->GetDecalMaterial())
			{
				Chemins.Add(D->GetDecalMaterial()->GetPathName());
			}
		}
	}
	return Chemins;
}

UStaticMeshComponent* AHotPointIndicesVisuel::PoserMaillage(const FHotPointLigneIndiceAsset& Asset, const FVector& Lieu, float LacetDeg, float Echelle)
{
	UStaticMesh* Maillage = HotPointIndicesDonnees::Maillage(Asset);
	if (!Maillage)
	{
		return nullptr;
	}
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	C->SetStaticMesh(Maillage);
	if (UMaterialInterface* M = HotPointIndicesDonnees::Matiere(Asset.matiere))
	{
		C->SetMaterial(0, M);
	}
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	// les petits objets (moins de 10 cm) ne font pas d'ombre : des dizaines de douilles et d'étiquettes coûteraient cher
	C->SetCastShadow(Maillage->GetBounds().BoxExtent.GetMax() * Echelle > 5.f);
	C->SetupAttachment(Racine);
	C->SetRelativeLocationAndRotation(Lieu, FRotator(0.f, LacetDeg, 0.f));
	C->SetRelativeScale3D(FVector(Echelle));
	C->RegisterComponent();
	Dessines.Add(C);
	return C;
}

UStaticMeshComponent* AHotPointIndicesVisuel::PoserMaillage(FName Famille, int32 Ordre, const FVector& Lieu, float LacetDeg)
{
	FHotPointLigneIndiceAsset Asset;
	if (!HotPointIndicesDonnees::TrouverRang(Famille, Ordre, Asset))
	{
		return nullptr;
	}
	return PoserMaillage(Asset, Lieu, LacetDeg);
}

UStaticMeshComponent* AHotPointIndicesVisuel::PoserMaillageAuHasard(FName Famille, FRandomStream& Hasard, const FVector& Lieu, float LacetDeg)
{
	return PoserMaillage(AuHasard(Famille, Hasard), Lieu, LacetDeg);
}

UDecalComponent* AHotPointIndicesVisuel::PoserCraie(const FHotPointLigneIndiceAsset& Asset, const FVector& Lieu, float LacetDeg, float TailleCm)
{
	UMaterialInterface* Matiere = HotPointIndicesDonnees::Matiere(Asset.chemin);
	if (!Matiere)
	{
		return nullptr;
	}
	const float Taille = TailleCm > 0.f ? TailleCm : (Asset.taille_cm > 0.f ? Asset.taille_cm : 50.f);
	UDecalComponent* D = NewObject<UDecalComponent>(this, NAME_None, RF_Transient);
	D->SetDecalMaterial(Matiere);
	// X : profondeur de projection (la craie suit un trottoir ou une marche) ; Y et Z : le dessin au sol
	D->DecalSize = FVector(30.f, Taille * 0.5f, Taille * 0.5f);
	D->SetFadeScreenSize(0.002f);
	D->SetupAttachment(Racine);
	// tangage -90 : le décalque projette vers le bas ; le lacet tourne le dessin au sol
	D->SetRelativeLocationAndRotation(Lieu, FRotator(-90.f, LacetDeg + HotPointIndicesDonnees::Reglages().craie_rotation_deg, 0.f));
	D->RegisterComponent();
	Dessines.Add(D);
	return D;
}

UDecalComponent* AHotPointIndicesVisuel::PoserCraie(FName Famille, int32 Ordre, const FVector& Lieu, float LacetDeg, float TailleCm)
{
	FHotPointLigneIndiceAsset Asset;
	if (!HotPointIndicesDonnees::TrouverRang(Famille, Ordre, Asset))
	{
		return nullptr;
	}
	return PoserCraie(Asset, Lieu, LacetDeg, TailleCm);
}

UInstancedStaticMeshComponent* AHotPointIndicesVisuel::Instances(UStaticMesh* Maillage)
{
	if (TObjectPtr<UInstancedStaticMeshComponent>* Existant = ParMaillage.Find(Maillage))
	{
		return *Existant;
	}
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
	C->SetStaticMesh(Maillage);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->SetupAttachment(Racine);
	C->RegisterComponent();
	Dessines.Add(C);
	ParMaillage.Add(Maillage, C);
	return C;
}

float AHotPointIndicesVisuel::SolLocal(const FVector& LieuLocal) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde)
	{
		return 0.f;
	}
	const FVector Monde3 = GetActorTransform().TransformPosition(LieuLocal);
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(IndicesSol), false, this);
	FHitResult Touche;
	if (Monde->LineTraceSingleByObjectType(Touche, Monde3 + FVector(0.f, 0.f, 120.f), Monde3 - FVector(0.f, 0.f, 250.f),
		FCollisionObjectQueryParams(ECC_WorldStatic), Requete))
	{
		return static_cast<float>(Touche.ImpactPoint.Z - GetActorLocation().Z);
	}
	return 0.f;
}

// ============================================================================================================
// Les douilles
// ============================================================================================================

AHotPointIndicesTas::AHotPointIndicesTas()
{
	Zone = CreateDefaultSubobject<USphereComponent>(TEXT("Zone"));
	Zone->SetupAttachment(Racine);
	Zone->InitSphereRadius(45.f);
	Zone->SetRelativeLocation(FVector(0.f, 0.f, 15.f));
	// requêtes seulement, aucune réponse : la touche E la trouve (requête par type d'objet), les balles et les personnages l'ignorent
	Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Zone->SetCollisionObjectType(ECC_WorldDynamic);
	Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zone->SetGenerateOverlapEvents(false);
	Zone->SetCanEverAffectNavigation(false);
}

void AHotPointIndicesTas::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointIndicesTas, Famille);
	DOREPLIFETIME(AHotPointIndicesTas, Nombre);
	DOREPLIFETIME(AHotPointIndicesTas, Graine);
	DOREPLIFETIME(AHotPointIndicesTas, bLisible);
	DOREPLIFETIME(AHotPointIndicesTas, Etat);
	DOREPLIFETIME(AHotPointIndicesTas, Numero);
	DOREPLIFETIME(AHotPointIndicesTas, FamillePlaquette);
	DOREPLIFETIME(AHotPointIndicesTas, bFuite);
	DOREPLIFETIME(AHotPointIndicesTas, FuiteLacetDeg);
	DOREPLIFETIME(AHotPointIndicesTas, bTrajectoire);
	DOREPLIFETIME(AHotPointIndicesTas, TrajectoireLacetDeg);
}

void AHotPointIndicesTas::OnRep_Etat()
{
	Redessiner();
}

FHotPointInfoInteraction AHotPointIndicesTas::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	const AHotPointEtatJoueur* EtatJoueur = AHotPointEtatJoueur::De(Acteur);
	if (!EtatJoueur || Etat != EHotPointEtatTas::AuSol || !bLisible)
	{
		return Info;
	}
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	if (EtatJoueur->GetEquipe() == EHotPointEquipe::Police)
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(TEXT("E (maintenir) — Relever les douilles"));
		Info.DureeMaintienS = R.lecture_police_s;
	}
	else if (EtatJoueur->GetEquipe() == EHotPointEquipe::Bandit)
	{
		Info.bDisponible = true;
		Info.Message = FText::FromString(TEXT("E (maintenir) — Ramasser les douilles"));
		Info.DureeMaintienS = R.effacer_bandit_s;
	}
	return Info;
}

void AHotPointIndicesTas::Interagir(APawn* Acteur)
{
	if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		Indices->ServeurAgirSurTas(this, Acteur);
	}
}

int32 AHotPointIndicesTas::NbDouillesDessinees() const
{
	int32 N = 0;
	for (const TPair<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>>& Paire : ParMaillage)
	{
		N += Paire.Value ? Paire.Value->GetInstanceCount() : 0;
	}
	return N;
}

void AHotPointIndicesTas::Redessiner()
{
	const bool bAjout = Etat == EHotPointEtatTas::AuSol && EtatDessine == EHotPointEtatTas::AuSol && Famille == FamilleDessinee
		&& Graine == GraineDessinee && Nombre > NombreDessine && GetNetMode() != NM_DedicatedServer && GetWorld();
	if (bAjout)
	{
		// la même suite tirée de la graine : seules les douilles nouvelles sont ajoutées
		const TArray<FDouille> LesDouilles = Douilles(Famille, Nombre, Graine);
		for (int32 i = NombreDessine; i < LesDouilles.Num(); ++i)
		{
			if (UStaticMesh* M = HotPointIndicesDonnees::Maillage(LesDouilles[i].Asset))
			{
				Instances(M)->AddInstance(LesDouilles[i].Place, false);
			}
		}
	}
	else
	{
		Super::Redessiner();
	}
	EtatDessine = Etat;
	NombreDessine = Nombre;
	FamilleDessinee = Famille;
	GraineDessinee = Graine;
}

void AHotPointIndicesTas::SuivreEtat()
{
	// la zone d'interaction ne sert qu'au sol : relevé ou ramassé, rien à faire (et la touche E ne le trouve plus)
	Zone->SetCollisionEnabled(Etat == EHotPointEtatTas::AuSol && bLisible ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AHotPointIndicesTas::Dessiner()
{
	const TArray<FDouille> LesDouilles = Douilles(Famille, Nombre, Graine);
	if (Etat == EHotPointEtatTas::AuSol)
	{
		for (const FDouille& D : LesDouilles)
		{
			if (UStaticMesh* M = HotPointIndicesDonnees::Maillage(D.Asset))
			{
				Instances(M)->AddInstance(D.Place, false);
			}
		}
		return;
	}
	if (Etat != EHotPointEtatTas::Releve)
	{
		return;
	}

	// relevé : les douilles sont dans le sachet ; restent la plaquette, l'échelle, les étiquettes, la règle et la craie
	FRandomStream Hasard(Graine ^ 0x5EA1);
	const FVector Centre = LesDouilles.IsEmpty() ? FVector::ZeroVector : LesDouilles[0].Place.GetLocation();
	FHotPointLigneIndiceAsset Plaquette;
	if (!HotPointIndicesDonnees::TrouverRang(FamillePlaquette, Numero, Plaquette))
	{
		HotPointIndicesDonnees::TrouverRang(FamillePlaquette, 0, Plaquette); // au-delà des numéros du pack : la plaquette sans numéro
	}
	PoserMaillage(Plaquette, Centre + FVector(28.f, 6.f, 0.f), Hasard.FRandRange(-25.f, 25.f));
	PoserCraie(TEXT("CRAIE_CHIFFRE"), Numero, Centre + FVector(28.f, 38.f, 0.f), 0.f);
	PoserMaillage(TEXT("PLAQUETTE_DAMIER"), Numero <= 29 ? Numero : 0, Centre + FVector(-12.f, 16.f, 0.f), Hasard.FRandRange(-20.f, 20.f));
	PoserMaillageAuHasard(TEXT("REGLE"), Hasard, Centre + FVector(10.f, -22.f, 0.f), Hasard.FRandRange(0.f, 90.f));
	PoserMaillage(TEXT("FLECHE_PREUVE"), 0, Centre + FVector(-14.f, -6.f, 0.f), Hasard.FRandRange(0.f, 360.f));

	// le sachet plat : petit pour quelques douilles, grand pour une rafale (rangs 4 à 1)
	const int32 RangSachet = Nombre <= 3 ? 4 : (Nombre <= 10 ? 3 : (Nombre <= 25 ? 2 : 1));
	PoserMaillage(TEXT("SACHET_PLAT"), RangSachet, Centre + FVector(-40.f, -30.f, 0.f), Hasard.FRandRange(0.f, 360.f));

	// où était chaque douille : un rond à la craie et une étiquette numérotée (les 9 premières), comme sur une vraie scène
	for (int32 i = 0; i < LesDouilles.Num() && i < 9; ++i)
	{
		const FVector Lieu = LesDouilles[i].Place.GetLocation();
		PoserMaillage(TEXT("ETIQUETTE"), i + 1, Lieu + FVector(4.f, 4.f, 0.f), Hasard.FRandRange(0.f, 360.f));
		PoserCraie(AuHasard(TEXT("CRAIE_CERCLE"), Hasard), Lieu, Hasard.FRandRange(0.f, 360.f), 22.f);
	}

	// empreintes de fuite : des pas à la craie dans la direction où le tireur est parti, puis une flèche
	const float LacetActeur = GetActorRotation().Yaw;
	if (bFuite)
	{
		const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
		const float Lacet = FuiteLacetDeg - LacetActeur;
		const FVector Avant = FRotator(0.f, Lacet, 0.f).Vector();
		const FVector Cote = FRotator(0.f, Lacet + 90.f, 0.f).Vector();
		for (int32 Pas = 0; Pas < R.empreintes_nb; ++Pas)
		{
			const FVector Lieu = Avant * (R.douille_dispersion_cm + 30.f + Pas * R.empreintes_pas_cm) + Cote * ((Pas % 2) ? 12.f : -12.f);
			PoserCraie(TEXT("CRAIE_PAS"), (Pas % 2) + 1, Lieu + FVector(0.f, 0.f, SolLocal(Lieu)), Lacet);
		}
		const FVector Bout = Avant * (R.douille_dispersion_cm + 50.f + R.empreintes_nb * R.empreintes_pas_cm);
		PoserCraie(TEXT("CRAIE_FLECHE"), Hasard.RandRange(1, 2), Bout + FVector(0.f, 0.f, SolLocal(Bout)), Lacet + 90.f); // +90 : ces flèches pointent à gauche de leur lacet (T29)
	}
	// trajectoire : une flèche vers la personne touchée
	if (bTrajectoire)
	{
		const float Lacet = TrajectoireLacetDeg - LacetActeur;
		const FVector Lieu = FRotator(0.f, Lacet, 0.f).Vector() * 90.f;
		PoserCraie(TEXT("CRAIE_FLECHE"), 3, Lieu, Lacet + 90.f);
	}
}

// ============================================================================================================
// Une personne à terre, arrêtée ou morte
// ============================================================================================================

AHotPointIndicesMarque::AHotPointIndicesMarque()
{
}

void AHotPointIndicesMarque::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointIndicesMarque, Genre);
	DOREPLIFETIME(AHotPointIndicesMarque, Etat);
	DOREPLIFETIME(AHotPointIndicesMarque, Graine);
	DOREPLIFETIME(AHotPointIndicesMarque, Lettre);
	DOREPLIFETIME(AHotPointIndicesMarque, PlaceLibreDm);
	DOREPLIFETIME(AHotPointIndicesMarque, bDouble);
}

void AHotPointIndicesMarque::OnRep_Etat()
{
	Redessiner();
}

void AHotPointIndicesMarque::Dessiner()
{
	if (Etat == EHotPointEtatMarque::Attente)
	{
		return;
	}
	FRandomStream Hasard(Graine);
	// l'acteur est tourné comme la personne : son avant (+X) est l'axe du corps ; les maillages longs du pack sont sur +Y
	const float LacetCorps = -90.f;

	if (Etat == EHotPointEtatMarque::Drap)
	{
		PoserMaillageAuHasard(TEXT("CORPS_DRAP"), Hasard, FVector::ZeroVector, LacetCorps);
		PoserMaillageAuHasard(TEXT("HOUSSE_VIDE"), Hasard, FVector(0.f, 110.f, 0.f), LacetCorps + Hasard.FRandRange(-8.f, 8.f));
		PoserMaillage(TEXT("CONE_PREUVE"), 0, FVector(-130.f, 50.f, 0.f), Hasard.FRandRange(0.f, 360.f));
	}
	else if (Etat == EHotPointEtatMarque::Housse)
	{
		PoserMaillageAuHasard(TEXT("HOUSSE"), Hasard, FVector::ZeroVector, LacetCorps);
		PoserMaillage(TEXT("CONE_PREUVE"), 0, FVector(-130.f, 50.f, 0.f), Hasard.FRandRange(0.f, 360.f));
	}
	else // Craie
	{
		if (Genre == EHotPointGenreMarque::Arrestation)
		{
			PoserCraie(AuHasard(TEXT("CRAIE_MAINS"), Hasard), FVector::ZeroVector, 0.f);
		}
		else if (bDouble)
		{
			PoserCraie(AuHasard(TEXT("CRAIE_SILHOUETTE_DOUBLE"), Hasard), FVector(0.f, 30.f, 0.f), 0.f);
		}
		else if (PlaceLibreDm >= 16)
		{
			PoserCraie(AuHasard(TEXT("CRAIE_SILHOUETTE"), Hasard), FVector::ZeroVector, 0.f);
		}
		else if (PlaceLibreDm >= 10)
		{
			// un mur tout près : on ne dessine que ce qui touchait le sol (haut du corps, une jambe repliée)
			PoserCraie(TEXT("CRAIE_PARTIELLE"), 1, FVector(25.f, 0.f, 0.f), 0.f);
			PoserCraie(TEXT("CRAIE_PARTIELLE"), Hasard.RandRange(2, 4), FVector(-45.f, 10.f, 0.f), Hasard.FRandRange(-20.f, 20.f));
		}
		else
		{
			// adossé : la tête, un bras
			PoserCraie(TEXT("CRAIE_PARTIELLE"), Hasard.RandRange(6, 7), FVector(15.f, 0.f, 0.f), 0.f);
			PoserCraie(TEXT("CRAIE_PARTIELLE"), 5, FVector(-20.f, 25.f, 0.f), Hasard.FRandRange(-30.f, 30.f));
		}
		if (Genre == EHotPointGenreMarque::Mort)
		{
			PoserMaillage(TEXT("CONE_PREUVE"), 0, FVector(-130.f, 50.f, 0.f), Hasard.FRandRange(0.f, 360.f));
		}
	}

	// la lettre de la personne (A, B...) : plaquette et craie
	if (Lettre > 0)
	{
		PoserMaillage(TEXT("PLAQUETTE_LETTRE"), Lettre, FVector(70.f, 55.f, 0.f), Hasard.FRandRange(-20.f, 20.f));
		PoserCraie(TEXT("CRAIE_LETTRE"), Lettre, FVector(70.f, 85.f, 0.f), 0.f);
	}
}

// ============================================================================================================
// Le ruban et le matériel
// ============================================================================================================

AHotPointIndicesPerimetre::AHotPointIndicesPerimetre()
{
	SetNetCullDistanceSquared(FMath::Square(250.f * 100.f));
}

void AHotPointIndicesPerimetre::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointIndicesPerimetre, RayonCm);
	DOREPLIFETIME(AHotPointIndicesPerimetre, Graine);
	DOREPLIFETIME(AHotPointIndicesPerimetre, Cassees);
	DOREPLIFETIME(AHotPointIndicesPerimetre, Poteaux);
	DOREPLIFETIME(AHotPointIndicesPerimetre, bMort);
}

void AHotPointIndicesPerimetre::OnRep_Etat()
{
	Redessiner();
}

TArray<FVector_NetQuantize> AHotPointIndicesPerimetre::CalculerPoteaux(const UWorld* Monde, const FVector& Centre, float Rayon, int32 Nombre, int32 Graine)
{
	TArray<FVector_NetQuantize> Points;
	FRandomStream Hasard(Graine);
	const float Depart = Hasard.FRandRange(0.f, 360.f);
	const int32 N = FMath::Clamp(Nombre, 3, 32);
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(IndicesPoteaux), false);
	for (int32 i = 0; i < N; ++i)
	{
		const float Angle = FMath::DegreesToRadians(Depart + 360.f * i / N);
		FVector Point = Centre + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Rayon;
		if (Monde)
		{
			// un mur entre le centre et le poteau : le poteau se met devant le mur
			FHitResult Mur;
			const FVector Haut(0.f, 0.f, 60.f);
			if (Monde->LineTraceSingleByObjectType(Mur, Centre + Haut, Point + Haut, FCollisionObjectQueryParams(ECC_WorldStatic), Requete))
			{
				Point = Centre + (Mur.ImpactPoint - Haut - Centre).GetSafeNormal2D() * FMath::Max(50.f, static_cast<float>(FVector::Dist2D(Mur.ImpactPoint, Centre)) - 30.f);
			}
			FHitResult Sol;
			if (Monde->LineTraceSingleByObjectType(Sol, Point + FVector(0.f, 0.f, 150.f), Point - FVector(0.f, 0.f, 300.f), FCollisionObjectQueryParams(ECC_WorldStatic), Requete))
			{
				Point.Z = Sol.ImpactPoint.Z;
			}
		}
		Points.Add(Point);
	}
	return Points;
}

int32 AHotPointIndicesPerimetre::TraveeFranchie(const FVector& Avant, const FVector& Apres) const
{
	const TArray<FVector_NetQuantize>& P = Poteaux;
	for (int32 i = 0; i < P.Num(); ++i)
	{
		const FVector2D A(P[i]);
		const FVector2D B(P[(i + 1) % P.Num()]);
		const FVector2D C(Avant);
		const FVector2D D(Apres);
		// deux segments se coupent si chacun sépare les extrémités de l'autre
		const auto Cote = [](const FVector2D& O, const FVector2D& U, const FVector2D& V) { return FVector2D::CrossProduct(U - O, V - O); };
		const double D1 = Cote(A, B, C), D2 = Cote(A, B, D), D3 = Cote(C, D, A), D4 = Cote(C, D, B);
		if (((D1 > 0.0) != (D2 > 0.0)) && ((D3 > 0.0) != (D4 > 0.0)))
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool AHotPointIndicesPerimetre::CasserTravee(int32 Travee)
{
	if (Travee < 0 || Travee >= 32 || (Cassees & (1 << Travee)))
	{
		return false;
	}
	Cassees |= (1 << Travee);
	EtatChange();
	return true;
}

void AHotPointIndicesPerimetre::Dessiner()
{
	const FHotPointLigneIndices& R = HotPointIndicesDonnees::Reglages();
	FRandomStream Hasard(Graine ^ 0x7A9E);
	const TArray<FVector_NetQuantize>& P = Poteaux;
	const FTransform Repere = GetActorTransform();
	const FName FamilleRuban(*FString::Printf(TEXT("RUBAN_%d"), Hasard.RandRange(1, 6)));
	const TArray<FHotPointLigneIndiceAsset> Couches = HotPointIndicesDonnees::Variantes(FamilleRuban, TEXT("COUCHE"));

	for (int32 i = 0; i < P.Num(); ++i)
	{
		const FVector A = Repere.InverseTransformPosition(P[i]);
		const FVector B = Repere.InverseTransformPosition(P[(i + 1) % P.Num()]);
		PoserMaillage(TEXT("POTEAU"), 0, A, Hasard.FRandRange(0.f, 360.f));
		const FVector AB = B - A;
		const float Longueur = static_cast<float>(AB.Size2D());
		const float Lacet = LacetAxeY(AB.X, AB.Y);
		if (Cassees & (1 << i))
		{
			// cassé : deux bouts de ruban tombés au sol
			if (!Couches.IsEmpty())
			{
				PoserMaillage(Couches[Hasard.RandRange(0, Couches.Num() - 1)], A + AB * 0.25f, Lacet + Hasard.FRandRange(-40.f, 40.f));
				PoserMaillage(Couches[Hasard.RandRange(0, Couches.Num() - 1)], A + AB * 0.75f, Lacet + 180.f + Hasard.FRandRange(-40.f, 40.f));
			}
			continue;
		}
		// tendu : des bouts du pack (1, 2 ou 3 m) mis à la suite, le moins étirés possible (le texte du ruban reste lisible) ;
		// à longueur égale, l'un ou l'autre au hasard (les deux bouts de 1 m du ruban 3 servent tous les deux)
		TArray<TPair<FHotPointLigneIndiceAsset, int32>> Choix;
		float MeilleurEcart = TNumericLimits<float>::Max();
		float LongueurAsset = 100.f;
		for (const FHotPointLigneIndiceAsset& Asset : HotPointIndicesDonnees::Famille(FamilleRuban))
		{
			const float L = FCString::Atof(*Asset.variante.ToString());
			if (L <= 0.f)
			{
				continue;
			}
			const int32 Bouts = FMath::Max(1, FMath::RoundToInt(Longueur / L));
			const float Ecart = FMath::Abs(Longueur / (Bouts * L) - 1.f) + 0.01f * Bouts;
			if (Ecart < MeilleurEcart - KINDA_SMALL_NUMBER)
			{
				MeilleurEcart = Ecart;
				Choix.Reset();
				LongueurAsset = L;
			}
			if (FMath::IsNearlyEqual(Ecart, MeilleurEcart, KINDA_SMALL_NUMBER) && L == LongueurAsset)
			{
				Choix.Emplace(Asset, Bouts);
			}
		}
		if (!Choix.IsEmpty())
		{
			const TPair<FHotPointLigneIndiceAsset, int32>& Pris = Choix[Hasard.RandRange(0, Choix.Num() - 1)];
			const int32 Bouts = Pris.Value;
			const float Etirement = Longueur / (Bouts * LongueurAsset);
			// le ruban suit la pente entre deux poteaux
			const float Pente = FMath::RadiansToDegrees(FMath::Atan2(AB.Z, FMath::Max(1.0, AB.Size2D())));
			for (int32 b = 0; b < Bouts; ++b)
			{
				const FVector Debut = A + AB * (static_cast<float>(b) / Bouts) + FVector(0.f, 0.f, R.ruban_hauteur_cm);
				if (UStaticMeshComponent* Ruban = PoserMaillage(Pris.Key, Debut, Lacet))
				{
					Ruban->SetRelativeScale3D(FVector(1.f, Etirement, 1.f));
					Ruban->SetRelativeRotation(FRotator(0.f, Lacet, -Pente));
				}
			}
		}
		// un nœud au poteau, une fois sur trois
		if (Hasard.FRand() < 0.33f)
		{
			PoserMaillageAuHasard(TEXT("RUBAN_NOEUD"), Hasard, A + FVector(0.f, 0.f, R.ruban_hauteur_cm - 3.f), Lacet);
		}
	}

	// dehors : deux barrières en vis-à-vis et des cônes de signalisation à côté
	const float AngleBarriere = Hasard.FRandRange(0.f, 360.f);
	for (int32 k = 0; k < 2; ++k)
	{
		const float Angle = AngleBarriere + 180.f * k;
		const FVector Dir = FRotator(0.f, Angle, 0.f).Vector();
		const FVector Lieu = Dir * (RayonCm + 130.f);
		PoserMaillageAuHasard(TEXT("BARRIERE"), Hasard, Lieu + FVector(0.f, 0.f, SolLocal(Lieu)), Angle + 90.f);
		for (int32 c = -1; c <= 1; c += 2)
		{
			const FVector Cone = Dir * (RayonCm + 80.f) + FRotator(0.f, Angle + 90.f, 0.f).Vector() * (190.f * c);
			PoserMaillage(TEXT("CONE_ROUTE"), 0, Cone + FVector(0.f, 0.f, SolLocal(Cone)), Hasard.FRandRange(0.f, 360.f));
		}
	}

	// dedans : les plaquettes de boussole (nord = +X du monde) et la mallette de la police technique
	const TArray<FHotPointLigneIndiceAsset> Boussole = HotPointIndicesDonnees::Famille(TEXT("BOUSSOLE"));
	for (int32 k = 0; k < Boussole.Num(); ++k)
	{
		const float Angle = Boussole[k].ordre == 1 ? 0.f : (Boussole[k].ordre == 2 ? 90.f : (Boussole[k].ordre == 3 ? 180.f : 270.f));
		const FVector Monde3 = GetActorLocation() + FRotator(0.f, Angle, 0.f).Vector() * (RayonCm - 60.f);
		const FVector Lieu = Repere.InverseTransformPosition(Monde3);
		PoserMaillage(Boussole[k], Lieu + FVector(0.f, 0.f, SolLocal(Lieu)), Angle - GetActorRotation().Yaw + 180.f);
	}
	const float AngleKit = AngleBarriere + 90.f;
	const FVector Kit = FRotator(0.f, AngleKit, 0.f).Vector() * (RayonCm - 110.f);
	const FVector KitSol = Kit + FVector(0.f, 0.f, SolLocal(Kit));
	PoserMaillageAuHasard(TEXT("BOITE_OUVERTE"), Hasard, KitSol, AngleKit);
	const FVector Pile = KitSol + FRotator(0.f, AngleKit + 90.f, 0.f).Vector() * 55.f;
	if (UStaticMeshComponent* Boite = PoserMaillageAuHasard(TEXT("BOITE"), Hasard, Pile, AngleKit + Hasard.FRandRange(-10.f, 10.f)))
	{
		// une boîte à couvercle (la 5) reçoit son couvercle ; les autres, un sachet fermé posé dessus
		const float Haut = Boite->GetStaticMesh() ? Boite->GetStaticMesh()->GetBounds().GetBox().Max.Z : 15.f;
		if (Boite->GetStaticMesh() && Boite->GetStaticMesh()->GetName().Contains(TEXT("_body")))
		{
			PoserMaillage(TEXT("BOITE_COUVERCLE"), 0, Pile + FVector(0.f, 0.f, Haut + 1.8f), AngleKit);
		}
		else
		{
			PoserMaillageAuHasard(TEXT("SACHET_FERME"), Hasard, Pile + FVector(0.f, 0.f, Haut), AngleKit + 90.f);
		}
	}
	PoserMaillageAuHasard(TEXT("SACHET_FERME"), Hasard, KitSol + FRotator(0.f, AngleKit - 90.f, 0.f).Vector() * 50.f, Hasard.FRandRange(0.f, 360.f));
	PoserMaillageAuHasard(TEXT("SACHET_OUVERT"), Hasard, KitSol + FRotator(0.f, AngleKit - 60.f, 0.f).Vector() * 70.f, Hasard.FRandRange(0.f, 360.f));
	if (bMort)
	{
		PoserMaillage(TEXT("HOUSSE_PLIEE"), 0, KitSol + FRotator(0.f, AngleKit + 160.f, 0.f).Vector() * 80.f, AngleKit);
	}
}

// ============================================================================================================
// Un dessin à la craie de la carte
// ============================================================================================================

AHotPointIndicesDessin::AHotPointIndicesDessin()
{
	bReplicates = false;
	NetDormancy = DORM_Initial;
}

void AHotPointIndicesDessin::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Redessiner();
}

void AHotPointIndicesDessin::Dessiner()
{
	for (const FHotPointLigneIndiceDessin& L : HotPointIndicesDonnees::Dessin(NomDessin))
	{
		PoserCraie(L.famille, L.ordre, FVector(L.x_cm, L.y_cm, 0.f), L.rotation_deg, L.taille_cm);
	}
}
