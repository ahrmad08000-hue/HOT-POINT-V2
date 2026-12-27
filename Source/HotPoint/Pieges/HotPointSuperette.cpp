#include "Pieges/HotPointSuperette.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Player/HotPointActeur.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointDecor.h"
#include "Ville/Commerces/HotPointVilleOutils.h"

namespace HotPointSuperettePrive
{
	const FName ContactPorte(TEXT("CONTACT_PORTE"));
	const FName CameraFixe(TEXT("CAMERA_FIXE"));
	/** La baie de la façade (Tools/facades/lieux.py, porte « commerce ») : 1,30 m sur 2,50 m */
	constexpr double LargeurCm = 130.0;
	constexpr double HauteurCm = 250.0;
	const FColor VertEnseigne(24, 104, 88);

	UMaterialInterface* Matiere(const TCHAR* Nom)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/VilleNeuve/Materiaux/MI_VN_%s.MI_VN_%s"), Nom, Nom));
	}

	void Habiller(UStaticMeshComponent* C, USceneComponent* Parent, const FVector& Centre, const FVector& Taille, UMaterialInterface* Mat)
	{
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		C->SetMaterial(0, Mat);
		C->SetupAttachment(Parent);
		C->SetRelativeLocation(Centre);
		C->SetRelativeScale3D(Taille / 100.0);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
	}

	/** Une pièce de décor, sur les machines qui ont une image */
	UStaticMeshComponent* Piece(AActor* A, const FVector& Centre, const FVector& Taille, const TCHAR* Mat)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
		Habiller(C, A->GetRootComponent(), Centre, Taille, Matiere(Mat));
		C->RegisterComponent();
		return C;
	}

	void Texte(AActor* A, const TCHAR* Mots, const FVector& Ou, float Lacet, float Taille, const FColor& Couleur)
	{
		UTextRenderComponent* C = NewObject<UTextRenderComponent>(A);
		C->SetupAttachment(A->GetRootComponent());
		C->SetRelativeLocationAndRotation(Ou, FRotator(0.f, Lacet, 0.f));
		C->SetHorizontalAlignment(EHTA_Center);
		C->SetVerticalAlignment(EVRTA_TextCenter);
		C->SetWorldSize(Taille);
		C->SetTextRenderColor(Couleur);
		C->SetText(FText::FromString(Mots));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->RegisterComponent();
	}

	void Reseau(AActor* A)
	{
		A->SetNetCullDistanceSquared(FMath::Square(15000.f));
		A->SetNetUpdateFrequency(4.f);
	}
}

using namespace HotPointSuperettePrive;

// ---- Les capteurs ----

AHotPointCapteurMagasin::AHotPointCapteurMagasin()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
}

void AHotPointCapteurMagasin::BeginPlay()
{
	Super::BeginPlay();
	const bool bBoitier = GetNetMode() != NM_DedicatedServer && Dispositif == ContactPorte;
	SetActorTickEnabled(bBoitier);
	if (bBoitier)
	{
		Piece(this, FVector::ZeroVector, FVector(9, 33, 12), TEXT("Blanc"));
		Voyant = Piece(this, FVector(6, 0, -1), FVector(4, 6, 4), TEXT("Feu_Rouge"));
	}
}

void AHotPointCapteurMagasin::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Voyant) { Voyant->SetVisibility(GetEtat() != EHotPointEtatPiege::Coupe); }
}

// ---- La porte ----

AHotPointPorteMagasin::AHotPointPorteMagasin()
{
	bReplicates = true;
	bNetLoadOnClient = false;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Reseau(this);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Sol"));
	UMaterialInterface* Fonce = Matiere(TEXT("Metal_Fonce"));
	UMaterialInterface* Vitre = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Materials/M_Glass.M_Glass"));
	Porte = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Coulissant"));
	Habiller(Porte, RootComponent, FVector(0, 0, HauteurCm * 0.5), FVector(6, LargeurCm, HauteurCm), Vitre);
	Porte->SetMobility(EComponentMobility::Movable);
	Porte->SetCollisionProfileName(TEXT("BlockAll"));
	// cotes locales du vantail, qui entraîne sa poignée et ses traverses
	Habiller(CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Poignee")), Porte, FVector(120, 39, 0), FVector(180, 2, 24), Fonce);
	Habiller(CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BandePorte")), Porte, FVector(0, 0, -7), FVector(120, 100, 4), Matiere(TEXT("Orange")));
	Habiller(CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BasPorte")), Porte, FVector(0, 0, -47), FVector(125, 100, 6), Fonce);
}

void AHotPointPorteMagasin::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(HasAuthority());
	PlacerPorte();
}

void AHotPointPorteMagasin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointPorteMagasin, Commerce);
	DOREPLIFETIME(AHotPointPorteMagasin, bOuverte);
}

void AHotPointPorteMagasin::PlacerPorte()
{
	Porte->SetRelativeLocation(FVector(0.0, bOuverte ? -(LargeurCm + 3.0) : 0.0, HauteurCm * 0.5));
}

void AHotPointPorteMagasin::Ouvrir()
{
	if (!HasAuthority()) { return; }
	RefermerA = GetWorld()->GetTimeSeconds() + 5.0;
	if (bOuverte) { return; }
	bOuverte = true;
	PlacerPorte();
	ForceNetUpdate();
}

void AHotPointPorteMagasin::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !Commerce) { return; }
	bool bQuelquUn = false;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared(It->GetActorLocation(), GetActorLocation() + FVector(0.0, 0.0, 100.0)) > FMath::Square(180.0)) { continue; }
		bQuelquUn = true;
		// un civil ou un policier IA n'appuie pas sur E : elle s'ouvre devant lui, comme devant un client (la nuit : la police seulement)
		if (!It->IsPlayerControlled() && !HotPointVille::EstBandit(*It) && (Commerce->EstOuvert() || HotPointVille::EstPolicier(*It))) { Ouvrir(); }
	}
	if (!bOuverte || bQuelquUn || GetWorld()->GetTimeSeconds() < RefermerA) { return; }
	bOuverte = false;
	PlacerPorte();
	ForceNetUpdate();
}

FHotPointInfoInteraction AHotPointPorteMagasin::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	const AHotPointLieu* Lieu = Commerce ? Commerce->GetLieu() : nullptr;
	if (bOuverte || !Acteur || !Lieu || !Lieu->EstPoseConnue()) { return Info; }
	const bool bForce = HotPointActeur::ForcageDemande(Acteur);
	const bool bLibre = !HotPointVille::EstBandit(Acteur) || HotPointLieuxGeometrie::EstDansPose(Lieu->GetPose(), Acteur->GetActorLocation())
		|| (Commerce->EstOuvert() && !bForce);
	Info.bDisponible = true;
	Info.DureeMaintienS = bLibre ? 0.f : Lieu->DureeFouille(bForce);
	Info.Message = FText::FromString(bLibre ? FString(TEXT("E — Ouvrir")) : FString::Printf(TEXT("E — Crocheter (%s s)\nMaj + E — Forcer (%s s, alarme)"),
		*HotPointVille::TexteDuree(Lieu->DureeFouille(false)), *HotPointVille::TexteDuree(Lieu->DureeFouille(true))));
	return Info;
}

void AHotPointPorteMagasin::DebutMaintien(APawn* Acteur)
{
	// forcer déclenche le contact dès l'appui, même s'il lâche ensuite ; crocheter, jamais
	if (HasAuthority() && Seuil && Acteur && HotPointActeur::ForcageDemande(Acteur) && Seuil->ServeurDeclencher(Acteur->GetPlayerState(), true))
	{
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Acteur, nullptr, Acteur->GetActorLocation(), TEXT("CAMBRIOLAGE"));
	}
}

void AHotPointPorteMagasin::Interagir(APawn* Acteur)
{
	if (HasAuthority() && DonnerInfoInteraction(Acteur).bDisponible) { Ouvrir(); }
}

// ---- Le coffret ----

AHotPointCoffretMagasin::AHotPointCoffretMagasin()
{
	bReplicates = true;
	bNetLoadOnClient = false;
	PrimaryActorTick.bCanEverTick = false;
	Reseau(this);
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(20.f, 35.f, 45.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
}

void AHotPointCoffretMagasin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCoffretMagasin, Seuil);
}

void AHotPointCoffretMagasin::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() == NM_DedicatedServer) { return; }
	Piece(this, FVector(-5, 0, 0), FVector(22, 60, 78), TEXT("Metal_Fonce"));
	Piece(this, FVector(7, 0, 0), FVector(4, 54, 70), TEXT("Blanc"));
	Piece(this, FVector(11, 0, 0), FVector(5, 18, 29), TEXT("Orange"));
	Texte(this, TEXT("COURANT"), FVector(4, 0, 52), 0.f, 16.f, FColor(40, 40, 40));
}

FHotPointInfoInteraction AHotPointCoffretMagasin::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(ContactPorte);
	if (!Seuil || !D || !Acteur || !HotPointVille::EstBandit(Acteur)) { return Info; }
	if (Seuil->GetEtat() == EHotPointEtatPiege::Coupe)
	{
		Info.Message = FText::FromString(TEXT("Courant coupé"));
		return Info;
	}
	Info.bDisponible = true;
	Info.DureeMaintienS = D->CouperS;
	Info.Message = FText::FromString(FString::Printf(TEXT("E — Couper le courant (%s s)"), *HotPointVille::TexteDuree(D->CouperS)));
	return Info;
}

void AHotPointCoffretMagasin::Interagir(APawn* Acteur)
{
	const HotPointPiegesDonnees::FDispositif* D = HotPointPiegesDonnees::Dispositif(ContactPorte);
	if (!HasAuthority() || !D || !DonnerInfoInteraction(Acteur).bDisponible) { return; }
	APlayerState* Joueur = Acteur->GetPlayerState();
	Seuil->ServeurCouper(Joueur, D->CoupureS);
	if (ObjectifCamera) { ObjectifCamera->ServeurCouper(Joueur, D->CoupureS); }
	if (Commerce && Commerce->GetCamera()) { Commerce->GetCamera()->ServeurCouper(HotPointVille::TempsServeur(GetWorld()) + D->CoupureS); }
	UE_LOG(LogHotPoint, Display, TEXT("04.5 %s : courant coupé %.0f s"), *Seuil->Lieu.ToString(), D->CoupureS);
}

// ---- La boutique ----

AHotPointSuperette::AHotPointSuperette()
{
	bReplicates = true;
	bNetLoadOnClient = false;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	Reseau(this);
	SetNetDormancy(DORM_DormantAll);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Sol"));
}

AHotPointSuperette* AHotPointSuperette::Poser(AHotPointCommerce* Pour)
{
	AHotPointLieu* Lieu = Pour ? Pour->GetLieu() : nullptr;
	if (!Lieu || !Pour->HasAuthority() || !Lieu->EstPoseConnue() || Lieu->GetPose().Ligne.type != TEXT("SUPERETTE") || !Pour->GetCamera() || !UHotPointPieges::Get(Pour))
	{
		return nullptr;
	}
	const FTransform Repere = Lieu->GetPose().Repere;
	UWorld* Monde = Pour->GetWorld();
	FActorSpawnParameters Parametres;
	Parametres.Owner = Pour;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointSuperette* S = Monde->SpawnActor<AHotPointSuperette>(StaticClass(), Repere, Parametres);
	if (!S) { return nullptr; }
	S->Commerce = Pour;
	const auto Capteur = [&](FName Type, const FTransform& Ou)
	{
		AHotPointCapteurMagasin* C = Monde->SpawnActorDeferred<AHotPointCapteurMagasin>(AHotPointCapteurMagasin::StaticClass(), Ou, S, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (C)
		{
			C->Dispositif = Type;
			C->Lieu = Lieu->GetNomLieu();
			C->NomLieu = Lieu->GetPose().Ligne.nom_affiche;
			C->FinishSpawning(Ou);
		}
		return C;
	};
	S->Seuil = Capteur(ContactPorte, FTransform(PorteRue() + FVector(16.0, 0.0, HauteurCm + 5.0)) * Repere);
	S->ObjectifCamera = Capteur(CameraFixe, Pour->GetCamera()->GetActorTransform());
	S->Porte = Monde->SpawnActor<AHotPointPorteMagasin>(AHotPointPorteMagasin::StaticClass(), FTransform(PorteRue()) * Repere, Parametres);
	if (S->Porte)
	{
		S->Porte->Commerce = Pour;
		S->Porte->Seuil = S->Seuil;
	}
	// contre le mur du fond, à droite de la porte de service quand on lui fait face
	S->Coffret = Monde->SpawnActor<AHotPointCoffretMagasin>(AHotPointCoffretMagasin::StaticClass(),
		FTransform(FRotator(0.f, 180.f, 0.f), FVector(-Lieu->GetPose().TailleCm.X * 0.5 - 20.0, -150.0, 137.0)) * Repere, Parametres);
	if (S->Coffret)
	{
		S->Coffret->Commerce = Pour;
		S->Coffret->Seuil = S->Seuil;
		S->Coffret->ObjectifCamera = S->ObjectifCamera;
	}
	return S;
}

void AHotPointSuperette::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(HasAuthority());
	if (UHotPointPieges* P = UHotPointPieges::Get(this); HasAuthority() && P) { Abonnement = P->OnAlerteLieu.AddUObject(this, &AHotPointSuperette::SurAlerte); }
	if (GetNetMode() == NM_DedicatedServer) { return; }
	// l'enseigne sur le bandeau de la façade, la plaque de l'alarme près de la porte, la sortie de service vue de l'intérieur
	Texte(this, TEXT("M A R C H É   S O L E I L"), FVector(430, 0, 368), 0.f, 50.f, VertEnseigne);
	Piece(this, FVector(428, 0, 341), FVector(3, 700, 5), TEXT("Orange"));
	Piece(this, PorteRue() + FVector(14, 88, 157), FVector(4, 26, 34), TEXT("Metal_Fonce"));
	Texte(this, TEXT("VIGIE\n24\nN1"), PorteRue() + FVector(17, 88, 157), 0.f, 9.f, FColor::White);
	Texte(this, TEXT("SORTIE"), FVector(-350, -400, 262), 0.f, 22.f, VertEnseigne);
}

void AHotPointSuperette::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointPieges* P = UHotPointPieges::Get(this)) { P->OnAlerteLieu.Remove(Abonnement); }
	if (HasAuthority() && Raison == EEndPlayReason::Destroyed)
	{
		for (AActor* A : TArray<AActor*>{ Seuil, ObjectifCamera, Porte, Coffret }) { if (A) { A->Destroy(); } }
	}
	Super::EndPlay(Raison);
}

void AHotPointSuperette::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !Commerce || !Commerce->GetLieu() || !Commerce->GetCamera() || !ObjectifCamera) { return; }
	// peinte ou coupée pendant ses 2 s : rien ne part
	if (ObjectifCamera->GetEtat() == EHotPointEtatPiege::Alerte && !Commerce->GetCamera()->EstActive()) { ObjectifCamera->ServeurAnnulerAlerte(); }
	if (ObjectifCamera->GetEtat() != EHotPointEtatPiege::Actif) { return; }
	Filmer(Commerce->GetMenacePar());
	Filmer(Commerce->GetBraqueur());
	for (const AHotPointObjectif* Point : Commerce->GetLieu()->GetObjectifs())
	{
		if (IsValid(Point)) { Filmer(Point->GetOccupant()); }
	}
}

void AHotPointSuperette::Filmer(APawn* Auteur)
{
	if (!Auteur || !Auteur->GetPlayerState() || ObjectifCamera->GetEtat() != EHotPointEtatPiege::Actif
		|| !Commerce->GetCamera()->Filme(Auteur->GetActorLocation() + FVector(0.0, 0.0, 40.0), Auteur)) { return; }
	const UHotPointApparenceEtat* Aspect = UHotPointApparenceEtat::De(Auteur);
	const FName Tenue = Aspect ? Aspect->GetApparence().Tenue : NAME_None;
	FHotPointLigneTenue Ligne;
	FString Description;
	// masqué, la caméra ne donne pas sa tenue
	if (!Tenue.IsNone() && HotPointPersonnages::TrouverTenue(Tenue, Ligne) && !Ligne.etiquettes.Contains(TEXT("cagoule")) && !Ligne.etiquettes.Contains(TEXT("masque")))
	{
		Description = Ligne.etiquettes.Replace(TEXT("|"), TEXT(" "));
	}
	ObjectifCamera->ServeurDeclencher(Auteur->GetPlayerState(), false, Description);
}

void AHotPointSuperette::SurAlerte(const FHotPointAlerteLieu& Alerte)
{
	if (!Commerce || !Commerce->GetLieu() || Alerte.Lieu != Commerce->GetLieu()->GetNomLieu()) { return; }
	// le contact fait sonner le magasin ; la caméra prévient sans sonner (R2). Toute alarme ouvre la visite : la recharge part
	Commerce->GetLieu()->DemarrerAlarmeLieu(Alerte.bMuette || Alerte.Dispositif != ContactPorte || !Commerce->GetLieu()->ASonAlarme());
}
