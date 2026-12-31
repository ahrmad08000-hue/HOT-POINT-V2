// Les objets de jeu d'un commerce : voir HotPointCommerceObjets.h

#include "Ville/Commerces/HotPointCommerceObjets.h"

#include "Player/HotPointActeur.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"
#include "Crime/HotPointIndices.h"
#include "Player/HotPointPersonnage.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointDecor.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"

namespace
{
	/** Un objet posé par la partie : endormi, jamais chargé avec la carte (voir AHotPointObjectif) */
	void ReglerReseau(AActor* Acteur)
	{
		Acteur->NetDormancy = DORM_DormantAll;
		Acteur->bNetLoadOnClient = false;
		Acteur->SetNetCullDistanceSquared(FMath::Square(15000.f));
	}

	UStaticMeshComponent* PoserCorps(AActor* Proprietaire, USceneComponent* Parent, const FString& Chemin, float TailleM)
	{
		UStaticMesh* Maillage = HotPointVille::Maillage(Chemin);
		if (!Maillage || !Proprietaire || Proprietaire->GetNetMode() == NM_DedicatedServer)
		{
			return nullptr;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Proprietaire);
		C->SetStaticMesh(Maillage);
		C->SetupAttachment(Parent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->RegisterComponent();
		C->SetRelativeTransform(HotPointDecor::Calage(Maillage, FVector::ZeroVector, 0.f, TailleM));
		return C;
	}
}

// =====================================================================================================================
// AHotPointArticle
// =====================================================================================================================

AHotPointArticle::AHotPointArticle()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	ReglerReseau(this);
	// la boîte que trouve E (sphère de recherche de la touche E, Player/HotPointPersonnage.cpp l.570-573) : elle ne bloque rien, ni les joueurs ni la vue
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(25.f, 35.f, 20.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
}

void AHotPointArticle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointArticle, Commerce);
	DOREPLIFETIME(AHotPointArticle, Aliment);
	DOREPLIFETIME(AHotPointArticle, Stock);
	DOREPLIFETIME(AHotPointArticle, Voleur);
}

void AHotPointArticle::BeginPlay()
{
	Super::BeginPlay();
	MontrerStock();
}

void AHotPointArticle::Initialiser(AHotPointCommerce* InCommerce, FName InAliment, int32 InStock)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Commerce = InCommerce;
	Aliment = InAliment;
	Stock = FMath::Max(0, InStock);
	MontrerStock();
}

void AHotPointArticle::OnRep_Stock()
{
	MontrerStock();
}

void AHotPointArticle::MontrerStock()
{
	// la marchandise vue : une rangée d'articles qui se vide (chaque machine, d'après le stock répliqué)
	if (GetNetMode() == NM_DedicatedServer || Aliment.IsNone() || StockAffiche == Stock)
	{
		return;
	}
	FHotPointLigneNourriture Ligne;
	if (!HotPointVilleTables::TrouverNourriture(Aliment, Ligne))
	{
		return;
	}
	UStaticMesh* Maillage = HotPointVille::Maillage(Ligne.modele);
	if (!Maillage)
	{
		return;
	}
	if (!Produits)
	{
		Produits = NewObject<UInstancedStaticMeshComponent>(this);
		Produits->SetStaticMesh(Maillage);
		Produits->SetupAttachment(Boite);
		Produits->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Produits->SetCastShadow(false);
		Produits->SetCanEverAffectNavigation(false);
		Produits->RegisterComponent();
	}
	Produits->ClearInstances();
	// deux rangées, au pas de la taille de l'article (échelle d'origine : les packs sont à l'échelle réelle) ; chaque article est posé
	// sur la surface qui est dessous (présentoir, comptoir, frigo : rayon tracé sur la géométrie exacte), sinon il n'est pas montré
	const FBox BoiteArticle = Maillage->GetBoundingBox();
	// un pas par côté : un article long (le sandwich) tient en trois rangs serrés au lieu de déborder du comptoir
	const float PasX = FMath::Clamp(BoiteArticle.GetSize().X + 2.f, 6.f, 40.f);
	const float PasY = FMath::Clamp(BoiteArticle.GetSize().Y + 2.f, 6.f, 40.f);
	const int32 Montres = FMath::Min(Stock, 6);
	int32 Poses = 0;
	UWorld* Monde = GetWorld();
	for (int32 I = 0; I < Montres && Monde; ++I)
	{
		const FVector Local((I / 3) * PasX - PasX * 0.5f, (I % 3) * PasY - PasY, 0.f);
		const FVector Haut = GetActorTransform().TransformPosition(Local + FVector(0.f, 0.f, 4.f));
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(HotPointArticle), true, this);
		FHitResult Touche;
		if (!Monde->LineTraceSingleByChannel(Touche, Haut, Haut - FVector(0.f, 0.f, 60.f), ECC_Visibility, Requete) || Cast<APawn>(Touche.GetActor()))
		{
			continue;
		}
		const FVector Sol = GetActorTransform().InverseTransformPosition(Touche.ImpactPoint);
		Produits->AddInstance(HotPointDecor::Calage(Maillage, FVector(Local.X, Local.Y, Sol.Z + 0.3f), 0.f, 0.f), false);
		++Poses;
	}
	if (Poses == 0 && Montres > 0 && Essais < 20 && Monde)
	{
		// le présentoir n'est pas encore dans la scène physique chez cette machine : on réessaie un peu plus tard
		++Essais;
		FTimerHandle Poignee;
		Monde->GetTimerManager().SetTimer(Poignee, FTimerDelegate::CreateWeakLambda(this, [this]() { StockAffiche = -1; MontrerStock(); }), 0.5f, false);
		return;
	}
	StockAffiche = Stock;
}

void AHotPointArticle::ServeurRemplir(int32 InStock)
{
	if (!HasAuthority() || Stock == InStock)
	{
		return;
	}
	FlushNetDormancy();
	Stock = FMath::Max(0, InStock);
	MontrerStock();
}

bool AHotPointArticle::ServeurPrendre()
{
	if (!HasAuthority() || Stock <= 0)
	{
		return false;
	}
	FlushNetDormancy();
	--Stock;
	MontrerStock();
	return true;
}

FHotPointInfoInteraction AHotPointArticle::DonnerInfoInteraction(const APawn* Acteur) const
{
	if (!Commerce || (Voleur && Voleur != Acteur))
	{
		return FHotPointInfoInteraction();
	}
	return Commerce->InfoArticle(this, Acteur);
}

void AHotPointArticle::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !Commerce || !Acteur)
	{
		return;
	}
	if (Voleur == Acteur)
	{
		// la fin d'un maintien : un vol (Maj) ou un repas sur place
		if (bVolEnCours)
		{
			Commerce->ServeurFinVol(this, Acteur, true);
			bVolEnCours = false;
		}
		else
		{
			Commerce->ServeurManger(this, Acteur);
		}
		return;
	}
	// E sans maintien : l'achat d'un aliment à emporter
	Commerce->ServeurAcheter(this, Acteur);
}

void AHotPointArticle::DebutMaintien(APawn* Acteur)
{
	if (!HasAuthority() || !Commerce || !Acteur || (Voleur && Voleur != Acteur))
	{
		return;
	}
	const bool bVol = !HotPointVille::EstPolicier(Acteur) && HotPointActeur::ForcageDemande(Acteur);
	if (bVol && !Commerce->ServeurDebutVol(this, Acteur))
	{
		return;
	}
	FlushNetDormancy();
	Voleur = Acteur;
	bVolEnCours = bVol;
}

void AHotPointArticle::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || Voleur != Acteur)
	{
		return;
	}
	if (!bTermine && bVolEnCours && Commerce)
	{
		Commerce->ServeurFinVol(this, Acteur, false);
	}
	FlushNetDormancy();
	Voleur = nullptr;
	bVolEnCours = false;
}

// =====================================================================================================================
// AHotPointCameraVille
// =====================================================================================================================

AHotPointCameraVille::AHotPointCameraVille()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.5f;
	ReglerReseau(this);
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(18.f, 12.f, 12.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	Corps->SetupAttachment(Boite);
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Corps->SetCastShadow(false);
}

void AHotPointCameraVille::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCameraVille, Proprietaire);
	DOREPLIFETIME(AHotPointCameraVille, ModeleCamera);
	DOREPLIFETIME(AHotPointCameraVille, ConeDeg);
	DOREPLIFETIME(AHotPointCameraVille, PorteeM);
	DOREPLIFETIME(AHotPointCameraVille, MasquerS);
	DOREPLIFETIME(AHotPointCameraVille, MasqueDureeS);
	DOREPLIFETIME(AHotPointCameraVille, InactiveJusquaS);
}

void AHotPointCameraVille::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Modele();
	if (GetNetMode() != NM_DedicatedServer)
	{
		// le voyant rouge : allumé quand elle filme (T04b S7)
		Voyant = NewObject<UPointLightComponent>(this, TEXT("Voyant"));
		Voyant->SetupAttachment(Boite);
		Voyant->SetLightColor(FLinearColor(1.f, 0.f, 0.f));
		Voyant->SetIntensity(60.f);
		Voyant->SetAttenuationRadius(35.f);
		Voyant->SetCastShadows(false);
		Voyant->RegisterComponent();
	}
}

void AHotPointCameraVille::OnRep_Modele()
{
	if (ModeleCamera.IsEmpty() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UStaticMesh* Maillage = HotPointVille::Maillage(ModeleCamera))
	{
		Corps->SetStaticMesh(Maillage);
		Corps->SetRelativeTransform(HotPointDecor::Calage(Maillage, FVector(0.f, 0.f, -12.f), 0.f, 0.35f));
	}
}

void AHotPointCameraVille::Initialiser(AActor* InProprietaire, float InConeDeg, float InPorteeM, float InMasqueDureeS, float InMasquerS, const FString& Modele)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Proprietaire = InProprietaire;
	ConeDeg = InConeDeg;
	PorteeM = InPorteeM;
	MasqueDureeS = InMasqueDureeS;
	MasquerS = InMasquerS;
	ModeleCamera = Modele;
	OnRep_Modele();
}

bool AHotPointCameraVille::EstActive() const
{
	return HotPointVille::TempsServeur(GetWorld()) >= InactiveJusquaS;
}

bool AHotPointCameraVille::Filme(const FVector& Point, const AActor* Ignore) const
{
	if (!EstActive())
	{
		return false;
	}
	const FVector Oeil = GetActorLocation();
	if (FVector::Dist(Oeil, Point) > PorteeM * 100.f)
	{
		return false;
	}
	if (HotPointVille::AngleVers(Oeil, GetActorForwardVector(), Point) > ConeDeg * 0.5f)
	{
		return false;
	}
	return HotPointVille::LigneDeVue(GetWorld(), Oeil + GetActorForwardVector() * 25.f, Point, { this, Ignore, Proprietaire.Get() });
}

void AHotPointCameraVille::ServeurCouper(double JusquaS)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	InactiveJusquaS = FMath::Max(InactiveJusquaS, JusquaS);
}

void AHotPointCameraVille::ServeurRetablir()
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	InactiveJusquaS = 0.0;
}

FHotPointInfoInteraction AHotPointCameraVille::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	// D18 : un bandit masque la caméra (bombe de peinture), elle revient au bout de masque_duree_s
	if (!Acteur || MasqueDureeS <= 0.f || !EstActive() || !HotPointVille::EstBandit(Acteur))
	{
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(FString::Printf(TEXT("E — Masquer la caméra (%s s)"), *HotPointVille::TexteDuree(MasquerS)));
	Info.DureeMaintienS = MasquerS;
	return Info;
}

void AHotPointCameraVille::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !DonnerInfoInteraction(Acteur).bDisponible)
	{
		return;
	}
	ServeurCouper(HotPointVille::TempsServeur(GetWorld()) + MasqueDureeS);
	HotPointSons::JouerPourTous(this, TEXT("BOMBE_PEINTURE"), TEXT("PULVERISER"), Acteur);
}

void AHotPointCameraVille::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	if (Voyant)
	{
		Voyant->SetIntensity(EstActive() ? 60.f : 0.f);
	}
}

// =====================================================================================================================
// AHotPointEnregistreur
// =====================================================================================================================

AHotPointEnregistreur::AHotPointEnregistreur()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = false;
	ReglerReseau(this);
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	SetRootComponent(Boite);
	Boite->SetBoxExtent(FVector(22.f, 22.f, 10.f));
	Boite->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Boite->SetCanEverAffectNavigation(false);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	Corps->SetupAttachment(Boite);
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHotPointEnregistreur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointEnregistreur, Proprietaire);
	DOREPLIFETIME(AHotPointEnregistreur, ModeleEnregistreur);
	DOREPLIFETIME(AHotPointEnregistreur, bCasse);
	DOREPLIFETIME(AHotPointEnregistreur, Occupant);
	DOREPLIFETIME(AHotPointEnregistreur, bLectureEnCours);
	DOREPLIFETIME(AHotPointEnregistreur, ConsulterS);
	DOREPLIFETIME(AHotPointEnregistreur, CasserS);
}

void AHotPointEnregistreur::OnRep_Modele()
{
	if (ModeleEnregistreur.IsEmpty() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UStaticMesh* Maillage = HotPointVille::Maillage(ModeleEnregistreur))
	{
		Corps->SetStaticMesh(Maillage);
		Corps->SetRelativeTransform(HotPointDecor::Calage(Maillage, FVector(0.f, 0.f, -10.f), 0.f, 0.45f));
	}
}

void AHotPointEnregistreur::Initialiser(AActor* InProprietaire, float InConsulterS, float InCasserS, float InMemoireS, const FString& Modele, const FString& NomLieu)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Proprietaire = InProprietaire;
	ConsulterS = InConsulterS;
	CasserS = InCasserS;
	MemoireS = InMemoireS;
	ModeleEnregistreur = Modele;
	NomDuLieu = NomLieu;
	OnRep_Modele();
}

void AHotPointEnregistreur::ServeurEnregistrer(AActor* Bandit, FName Acte, const FVector& Lieu)
{
	if (!HasAuthority() || bCasse || !Bandit)
	{
		return;
	}
	FEnregistrement E;
	E.Bandit = Bandit;
	E.Acte = Acte;
	E.Lieu = Lieu;
	E.TempsS = HotPointVille::TempsServeur(GetWorld());
	Enregistrements.Add(E);
}

int32 AHotPointEnregistreur::NombreEnregistrements() const
{
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	int32 N = 0;
	for (const FEnregistrement& E : Enregistrements)
	{
		N += (Maintenant - E.TempsS <= MemoireS) ? 1 : 0;
	}
	return N;
}

void AHotPointEnregistreur::ServeurRemettre()
{
	if (!HasAuthority() || (!bCasse && Enregistrements.IsEmpty()))
	{
		return;
	}
	FlushNetDormancy();
	bCasse = false;
	Enregistrements.Reset();
}

FHotPointInfoInteraction AHotPointEnregistreur::DonnerInfoInteraction(const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || bCasse || (Occupant && Occupant != Acteur))
	{
		return Info;
	}
	Info.bDisponible = true;
	if (HotPointVille::EstPolicier(Acteur))
	{
		// O12 : la police lit l'enregistreur (qui, quoi, quand : un rapport pour la piste)
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Consulter l'enregistreur (%s s)"), *HotPointVille::TexteDuree(ConsulterS)));
		Info.DureeMaintienS = ConsulterS;
	}
	else
	{
		Info.Message = FText::FromString(FString::Printf(TEXT("E — Casser l'enregistreur (%s s)"), *HotPointVille::TexteDuree(CasserS)));
		Info.DureeMaintienS = CasserS;
	}
	return Info;
}

void AHotPointEnregistreur::DebutMaintien(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || bCasse || (Occupant && Occupant != Acteur))
	{
		return;
	}
	FlushNetDormancy();
	Occupant = Acteur;
	bLectureEnCours = HotPointVille::EstPolicier(Acteur);
}

void AHotPointEnregistreur::FinMaintien(APawn* Acteur, bool bTermine)
{
	if (!HasAuthority() || Occupant != Acteur)
	{
		return;
	}
	FlushNetDormancy();
	Occupant = nullptr;
	bLectureEnCours = false;
}

void AHotPointEnregistreur::Interagir(APawn* Acteur)
{
	if (!HasAuthority() || !Acteur || Occupant != Acteur || bCasse)
	{
		return;
	}
	if (!HotPointVille::EstPolicier(Acteur))
	{
		// un bandit casse l'enregistreur : les images sont perdues (une dégradation, sans témoin elle ne compte pas : GD §6)
		FlushNetDormancy();
		bCasse = true;
		Enregistrements.Reset();
		JouerSonInteraction(TEXT("ENREGISTREUR"), TEXT("CASSER"), Acteur);
		return;
	}
	// la police lit : un rapport par bandit filmé encore en mémoire (piste, source INDICE : UHotPointIndices::OnRapportIndice, S4)
	++Lectures;
	JouerSonInteraction(TEXT("ENREGISTREUR"), TEXT("EJECTER"), Acteur);
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	UHotPointIndices* Indices = UHotPointIndices::Get(this);
	TSet<const AActor*> Dits;
	for (const FEnregistrement& E : Enregistrements)
	{
		if (Maintenant - E.TempsS > MemoireS || !E.Bandit.IsValid() || Dits.Contains(E.Bandit.Get()))
		{
			continue;
		}
		Dits.Add(E.Bandit.Get());
		FHotPointRapportIndice Rapport;
		Rapport.Genre = TEXT("ENREGISTREUR");
		Rapport.Lecteur = Acteur;
		Rapport.Suspect = E.Bandit;
		Rapport.NomSuspect = UHotPointIndices::NomDe(E.Bandit.Get());
		Rapport.Lieu = E.Lieu;
		Rapport.HeureFait = E.TempsS;
		Rapport.AgeS = Maintenant - E.TempsS;
		Rapport.Texte = FString::Printf(TEXT("Enregistreur (%s) : %s filmé (%s) il y a %lld s"), *NomDuLieu, *Rapport.NomSuspect, *E.Acte.ToString(),
			FMath::RoundToInt(Rapport.AgeS));
		if (Indices)
		{
			Indices->OnRapportIndice.Broadcast(Rapport);
		}
		UE_LOG(LogHotPointVille, Log, TEXT("%s"), *Rapport.Texte);
	}
}

FHotPointEtatSonore AHotPointEnregistreur::DonnerEtatSonore() const
{
	FHotPointEtatSonore Son;
	if (Occupant && bLectureEnCours)
	{
		Son.Objet = TEXT("ENREGISTREUR");
		Son.Etat = TEXT("CONSULTER");
		Son.Acteur = Occupant;
	}
	return Son;
}
