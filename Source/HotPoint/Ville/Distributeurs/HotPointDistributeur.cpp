// Un distributeur de billets : voir HotPointDistributeur.h

#include "Ville/Distributeurs/HotPointDistributeur.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointPersonnage.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointSonnerie.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"
#include "Ville/Distributeurs/HotPointDistributeurs.h"

AHotPointDistributeur::AHotPointDistributeur()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	NetDormancy = DORM_DormantAll;
	bNetLoadOnClient = false;
	// pertinence 150 m, comme les objectifs de la fouille (T06a E10 ; D1)
	SetNetCullDistanceSquared(FMath::Square(15000.f));

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);
	// la boîte : ce que E trouve et ce qui bloque (les modèles muraux et SM_Atm n'ont aucune collision : D15)
	Boite = CreateDefaultSubobject<UBoxComponent>(TEXT("Boite"));
	Boite->SetupAttachment(Racine);
	Boite->SetBoxExtent(FVector(25.f, 45.f, 80.f));
	Boite->SetRelativeLocation(FVector(25.f, 0.f, 80.f));
	Boite->SetCollisionProfileName(TEXT("BlockAll"));
	Boite->SetCanEverAffectNavigation(true);
	Corps = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Corps"));
	Corps->SetupAttachment(Racine);
	Corps->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Corps->SetCanEverAffectNavigation(false);
}

void AHotPointDistributeur::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointDistributeur, Camera);
	DOREPLIFETIME(AHotPointDistributeur, Nom);
	DOREPLIFETIME(AHotPointDistributeur, Grappe);
	DOREPLIFETIME(AHotPointDistributeur, Porteur);
	DOREPLIFETIME(AHotPointDistributeur, Modele);
	DOREPLIFETIME(AHotPointDistributeur, NomAffiche);
	DOREPLIFETIME(AHotPointDistributeur, bVide);
	DOREPLIFETIME(AHotPointDistributeur, AlarmeJusquaS);
	DOREPLIFETIME(AHotPointDistributeur, Occupant);
	DOREPLIFETIME(AHotPointDistributeur, bForcage);
	DOREPLIFETIME(AHotPointDistributeur, DebutMaintienS);
	DOREPLIFETIME(AHotPointDistributeur, DureeMaintienS);
}

void AHotPointDistributeur::BeginPlay()
{
	Super::BeginPlay();
	Habiller();
	if (GetNetMode() != NM_DedicatedServer)
	{
		Sonnerie = NewObject<UHotPointSonnerie>(this);
		Sonnerie->SetupAttachment(Racine);
		Sonnerie->SetRelativeLocation(FVector(20.f, 0.f, 230.f));
		Sonnerie->RegisterComponent();
	}
}

void AHotPointDistributeur::EndPlay(const EEndPlayReason::Type Raison)
{
	if (HasAuthority() && Camera && Raison == EEndPlayReason::Destroyed)
	{
		Camera->Destroy();
	}
	Super::EndPlay(Raison);
}

void AHotPointDistributeur::Initialiser(FName InNom, FName InGrappe, FName InPorteur, const FString& InNomAffiche)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	Nom = InNom;
	Grappe = InGrappe;
	Porteur = InPorteur;
	NomAffiche = InNomAffiche;
	// le modèle selon le porteur (D15), un par grappe (même tirage partout)
	FHotPointLigneModeleDistributeur Ligne;
	if (HotPointVilleTables::ModeleDistributeurPour(Porteur, Ligne))
	{
		const TArray<FString> Choix = HotPointVilleTables::Liste(Ligne.modeles);
		Modele = Choix.IsEmpty() ? FString() : Choix[HotPointVille::TirageStable(Grappe, 0, Choix.Num())];
	}
	Habiller();

	// D18 : sa caméra, au-dessus de l'écran, regarde la place de l'utilisateur ; masquable (E 2 s, 15 min)
	const FHotPointLigneDistributeur& Regles = UHotPointDistributeurs::Get(this) ? UHotPointDistributeurs::Get(this)->GetRegles() : FHotPointLigneDistributeur();
	FActorSpawnParameters Parametres;
	Parametres.Owner = this;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	const FVector Haut = GetActorTransform().TransformPosition(FVector(Boite->GetRelativeLocation().X + Boite->GetUnscaledBoxExtent().X, 0.f, Boite->GetUnscaledBoxExtent().Z * 2.f + 25.f));
	const FRotator Regard = (GetActorRotation().Quaternion() * FRotator(-35.f, 0.f, 0.f).Quaternion()).Rotator();
	Camera = GetWorld()->SpawnActor<AHotPointCameraVille>(AHotPointCameraVille::StaticClass(), Haut, Regard, Parametres);
	if (Camera)
	{
		Camera->Initialiser(this, 80.f, Regles.camera_portee_m, Regles.masque_duree_s, Regles.masquer_s, TEXT("/Game/CityStreets/Meshes/DomeCam/SM_DomeCamWall"));
	}
}

void AHotPointDistributeur::OnRep_Porteur()
{
	Habiller();
}

void AHotPointDistributeur::Habiller()
{
	if (bHabille || Porteur.IsNone())
	{
		return;
	}
	FHotPointLigneModeleDistributeur Ligne;
	if (!HotPointVilleTables::ModeleDistributeurPour(Porteur, Ligne))
	{
		return;
	}
	bHabille = true;
	// l'avant des modèles est +Y (relevé du 07/11) : tourné de -90° pour regarder vers l'avant de l'acteur (+X, le lacet de sa place)
	const float Largeur = FMath::Max(10.f, Ligne.boite_l_cm);
	const float Profondeur = FMath::Max(10.f, Ligne.boite_p_cm);
	const float Hauteur = FMath::Max(10.f, Ligne.boite_h_cm);
	const bool bMural = Ligne.forme == TEXT("MURAL");
	// mural : le dos contre le mur (y = 0 du modèle), le corps devant ; sur pied : centré
	Boite->SetBoxExtent(FVector(Profondeur * 0.5f, Largeur * 0.5f, Hauteur * 0.5f));
	Boite->SetRelativeLocation(FVector(bMural ? Profondeur * 0.5f : 0.f, 0.f, Hauteur * 0.5f));
	if (GetNetMode() == NM_DedicatedServer || Modele.IsEmpty())
	{
		return;
	}
	if (UStaticMesh* Maillage = HotPointVille::Maillage(Modele))
	{
		Corps->SetStaticMesh(Maillage);
		Corps->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Ligne.pivot_au_dessus_du_sol_cm), FRotator(0.f, -90.f, 0.f));
	}
}

bool AHotPointDistributeur::AlarmeSonne() const
{
	return HotPointVille::TempsServeur(GetWorld()) < AlarmeJusquaS;
}

void AHotPointDistributeur::ServeurDefinirVide(bool bInVide)
{
	if (!HasAuthority() || bVide == bInVide)
	{
		return;
	}
	FlushNetDormancy();
	bVide = bInVide;
}

void AHotPointDistributeur::ServeurDefinirAlarme(double JusquaS)
{
	if (!HasAuthority())
	{
		return;
	}
	FlushNetDormancy();
	AlarmeJusquaS = JusquaS;
}

float AHotPointDistributeur::DureeForcage(const AHotPointPersonnage* Acteur) const
{
	const UHotPointDistributeurs* S = UHotPointDistributeurs::Get(this);
	const FHotPointLigneDistributeur Regles = S ? S->GetRegles() : FHotPointLigneDistributeur();
	// D3 : -25 % avec un pied-de-biche dans le sac
	return HotPointVille::Combien(Acteur, TEXT("PIED_DE_BICHE")) > 0 ? Regles.forcer_pied_de_biche_s : Regles.forcer_s;
}

FHotPointInfoInteraction AHotPointDistributeur::DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const
{
	FHotPointInfoInteraction Info;
	const UHotPointDistributeurs* S = UHotPointDistributeurs::Get(this);
	if (!Acteur || !S || HotPointVille::EstPolicier(Acteur) || (Occupant && Occupant != Acteur))
	{
		return Info;
	}
	const FHotPointLigneDistributeur& Regles = S->GetRegles();
	FString Lignes;
	if (!bVide)
	{
		Lignes = FString::Printf(TEXT("Maj + E — Forcer (%s s, alarme)"), *HotPointVille::TexteDuree(DureeForcage(Acteur)));
	}
	FString Raison;
	const bool bCarte = HotPointVille::Combien(Acteur, TEXT("CARTE_BANCAIRE")) > 0;
	if (bCarte)
	{
		Lignes += (Lignes.IsEmpty() ? TEXT("") : TEXT("\n")) + (S->PeutRetirer(Acteur, Raison) ? S->TexteRetrait(Acteur) : Raison);
	}
	if (Lignes.IsEmpty())
	{
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(Lignes);
	// pendant un maintien, la durée choisie au début ; avant, Maj (vue par le serveur) choisit le forçage
	if (Occupant == Acteur)
	{
		Info.DureeMaintienS = DureeMaintienS;
	}
	else if (Acteur->EstForcageDemande())
	{
		Info.bDisponible = !bVide;
		Info.DureeMaintienS = DureeForcage(Acteur);
	}
	else
	{
		Info.bDisponible = bCarte && S->PeutRetirer(Acteur, Raison);
		Info.DureeMaintienS = Regles.retrait_s;
	}
	return Info;
}

void AHotPointDistributeur::DebutMaintien(AHotPointPersonnage* Acteur)
{
	UHotPointDistributeurs* S = UHotPointDistributeurs::Get(this);
	if (!HasAuthority() || !Acteur || !S || (Occupant && Occupant != Acteur) || !DonnerInfoInteraction(Acteur).bDisponible)
	{
		return;
	}
	const bool bForce = Acteur->EstForcageDemande();
	FlushNetDormancy();
	Occupant = Acteur;
	bForcage = bForce;
	DureeMaintienS = bForce ? DureeForcage(Acteur) : S->GetRegles().retrait_s;
	DebutMaintienS = HotPointVille::TempsServeur(GetWorld());
	if (bForce)
	{
		S->ServeurDebutForcage(this, Acteur);
	}
	else
	{
		JouerSonInteraction(TEXT("DISTRIBUTEUR"), TEXT("TOUCHE"), Acteur);
	}
}

void AHotPointDistributeur::Interagir(AHotPointPersonnage* Acteur)
{
	UHotPointDistributeurs* S = UHotPointDistributeurs::Get(this);
	if (!HasAuthority() || !Acteur || !S || Occupant != Acteur)
	{
		return;
	}
	if (bForcage)
	{
		if (S->ServeurFinForcage(this, Acteur) > 0)
		{
			JouerSonInteraction(TEXT("DISTRIBUTEUR"), TEXT("BILLETS"), Acteur);
		}
		return;
	}
	FString Message;
	const bool bPaye = S->ServeurRetrait(this, Acteur, Message);
	JouerSonInteraction(TEXT("DISTRIBUTEUR"), bPaye ? TEXT("BIP") : TEXT("REFUS"), Acteur);
	if (bPaye)
	{
		JouerSonInteraction(TEXT("DISTRIBUTEUR"), TEXT("BILLETS"), Acteur);
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Distributeur %s, retrait de %s : %s"), *Nom.ToString(), *Acteur->GetName(), *Message);
}

void AHotPointDistributeur::FinMaintien(AHotPointPersonnage* Acteur, bool bTermine)
{
	if (!HasAuthority() || Occupant != Acteur)
	{
		return;
	}
	FlushNetDormancy();
	Occupant = nullptr;
	bForcage = false;
	DebutMaintienS = 0.0;
	DureeMaintienS = 0.f;
}

FHotPointEtatSonore AHotPointDistributeur::DonnerEtatSonore() const
{
	FHotPointEtatSonore Son;
	if (Occupant && bForcage)
	{
		// le forçage, puis FORCAGE_FINI au terme (S7 : ligne DISTRIBUTEUR.FORCAGE_FINI, puis .OUVERTURE, puis .BILLETS)
		Son.Objet = TEXT("DISTRIBUTEUR");
		Son.Etat = TEXT("FORCAGE");
		Son.Acteur = Occupant;
		Son.FinS = DebutMaintienS + DureeMaintienS;
	}
	return Son;
}

void AHotPointDistributeur::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	if (!Sonnerie)
	{
		return;
	}
	// D6 : la sonnerie de la grappe, entendue à 100 m, avec sa lampe rouge
	const bool bSonne = AlarmeSonne();
	if (bSonne != bSonneAffiche)
	{
		bSonneAffiche = bSonne;
		const UHotPointDistributeurs* S = UHotPointDistributeurs::Get(this);
		FHotPointLigneDistributeur Regles;
		HotPointVilleTables::TrouverReglesDistributeurs(Regles);
		Sonnerie->Definir(bSonne, S ? S->GetRegles().alarme_portee_m : Regles.alarme_portee_m);
	}
}
