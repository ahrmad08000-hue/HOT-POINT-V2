// TM4 — circulation civile : une voiture de la circulation (voir l'en-tête).

#include "Circulation/HotPointVoitureCirculation.h"

#include "Circulation/HotPointCirculationDonnees.h"
#include "Circulation/HotPointCirculationReseau.h"
#include "Circulation/HotPointCirculationSousSysteme.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "Vehicles/Voiture/HotPointSonVoiture.h"
#include "Vehicles/Voiture/HotPointSonVoitureMixeur.h"

namespace HotPointVoitureCircCalc
{
	constexpr float VitesseLaterale = 130.f;  // la même que la simulation (HotPointCirculationSimulation.cpp)
	constexpr float LissageTau = 0.2f;        // s
	constexpr float SautMax = 500.f;          // au-delà : on se pose directement (aucun lissage)
}

AHotPointVoitureCirculation::AHotPointVoitureCirculation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bReplicates = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(2.f);
	SetNetCullDistanceSquared(FMath::Square(34000.f));

	Corps = CreateDefaultSubobject<UBoxComponent>(TEXT("Corps"));
	RootComponent = Corps;
	Corps->SetBoxExtent(DemiCaisse);
	Corps->SetCollisionProfileName(TEXT("Vehicle"));
	Corps->SetSimulatePhysics(false);
	Corps->SetEnableGravity(true);
	Corps->SetCanEverAffectNavigation(false);
	Corps->SetGenerateOverlapEvents(false);
	Corps->BodyInstance.bUseCCD = true;

	Carrosserie = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Carrosserie"));
	Carrosserie->SetupAttachment(Corps);
	Carrosserie->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Carrosserie->SetCanEverAffectNavigation(false);
	Carrosserie->SetGenerateOverlapEvents(false);
}

void AHotPointVoitureCirculation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointVoitureCirculation, Etat);
	DOREPLIFETIME_CONDITION(AHotPointVoitureCirculation, Apparence, COND_InitialOnly);
}

void AHotPointVoitureCirculation::Preparer(int32 InAgent, const FHotPointApparenceCirculation& InApparence, const FHotPointCircModele& Modele,
	UPhysicalMaterial* Matiere)
{
	Agent = InAgent;
	Apparence = InApparence;
	DemiCaisse = FVector(Modele.LongueurM, Modele.LargeurM, Modele.HauteurM) * 50.f;
	RayonRoue = Modele.RayonRoueM * 100.f;
	Corps->SetBoxExtent(DemiCaisse);
}

void AHotPointVoitureCirculation::BeginPlay()
{
	Super::BeginPlay();
	AppliquerApparence();
	if (HasAuthority())
	{
		Corps->SetNotifyRigidBodyCollision(true);
		Corps->OnComponentHit.AddDynamic(this, &AHotPointVoitureCirculation::SurChoc);
	}
}

double AHotPointVoitureCirculation::MaintenantServeur() const
{
	// l'heure du serveur, lissée et au présent chez un client (UHotPointCirculationSousSysteme::Horloge)
	if (const UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this))
	{
		return SS->Horloge();
	}
	const UWorld* W = GetWorld();
	const AGameStateBase* GS = W ? W->GetGameState() : nullptr;
	return GS ? GS->GetServerWorldTimeSeconds() : (W ? W->GetTimeSeconds() : 0.0);
}

void AHotPointVoitureCirculation::AppliquerApparence()
{
	UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this);
	if (!SS || !SS->EstPret())
	{
		return;
	}
	const FHotPointCircDonnees& D = SS->GetDonnees();
	if (!D.Modeles.IsValidIndex(Apparence.Modele))
	{
		return;
	}
	if (bApparencePosee)
	{
		return;
	}
	const FHotPointCircModele& M = D.Modeles[Apparence.Modele];
	DemiCaisse = FVector(M.LongueurM, M.LargeurM, M.HauteurM) * 50.f;
	RayonRoue = M.RayonRoueM * 100.f;
	Corps->SetBoxExtent(DemiCaisse);
	// la vraie masse (pack), un centre de gravité bas et la caisse qui glisse sur le sol (pneus refaits par des forces) : sur toutes les
	// machines, car l'invité fait aussi passer la voiture en physique au moment du choc avec sa propre voiture
	Corps->SetMassOverrideInKg(NAME_None, M.MasseKg, true);
	Corps->SetCenterOfMass(FVector(0.f, 0.f, -0.4f * DemiCaisse.Z));
	if (UPhysicalMaterial* Matiere = SS->GetMatiereCaisse())
	{
		Corps->SetPhysMaterialOverride(Matiere);
	}
	PeriodeSol = D.Valeur(TEXT("sol_periode_s"), 0.2f);
	if (HasAuthority())
	{
		SetNetCullDistanceSquared(FMath::Square(D.Valeur(TEXT("distance_reseau_m"), 340.f) * 100.f));
		FrequenceReseau = D.Valeur(TEXT("frequence_reseau_hz"), 10.f);
		SetNetUpdateFrequency(FrequenceReseau);
	}
	// le réseau de voies de cette machine est-il celui du serveur ? (même plan, même code ; un arrondi différent entre le serveur Linux et
	// un client Windows changerait les numéros de voie) : sinon, la place vient du lieu envoyé par le serveur (repli)
	bReseauDifferent = GetNetMode() == NM_Client && Apparence.Empreinte != SS->GetReseau().Empreinte;
	if (bReseauDifferent)
	{
		UE_LOG(LogTemp, Warning, TEXT("Circulation : réseau de voies différent de celui du serveur (empreintes %u et %u) : places reçues du serveur"),
			Apparence.Empreinte, SS->GetReseau().Empreinte);
	}
	bApparencePosee = true;
	if (GetNetMode() == NM_DedicatedServer)
	{
		return; // ni maillage, ni texture, ni son sur le serveur dédié
	}
	UStaticMesh* Mesh = SS->ChargerModele(Apparence.Modele);
	// les modèles légers de S2 (TC1 E6) ont leurs roues à part : repère avant +X, sol z = 0, milieu des essieux x = 0
	UStaticMesh* Roue = (Mesh && Roues.Num() == 0) ? SS->ChargerRoue(Apparence.Modele) : nullptr;
	float DecalageX = 0.f;
	const float Taille = HotPointCarrosserie::ReglageRue(TEXT("echelle"), 1.f);
	if (Mesh)
	{
		Carrosserie->SetStaticMesh(Mesh);
		Carrosserie->SetRelativeScale3D(FVector(Taille));
		const FBox B = Mesh->GetBoundingBox();
		const FVector Milieu = B.GetCenter() * Taille;
		// centré en long et en large sur la caisse de collision ; le sol du modèle sur le bas de la caisse (S2 : z = 0 ; silhouettes de
		// voitures garées, roues comprises : le bas du modèle)
		DecalageX = -Milieu.X;
		Carrosserie->SetRelativeLocation(FVector(DecalageX, -Milieu.Y, -DemiCaisse.Z - (Roue ? 0.f : Taille * B.Min.Z)));
	}
	if (D.Teintes.IsValidIndex(Apparence.Teinte))
	{
		const FLinearColor C = D.Teintes[Apparence.Teinte].Couleur;
		Carrosserie->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 1.f));
	}
	Carrosserie->SetCustomPrimitiveDataFloat(3, Apparence.Salete / 255.f);
	// le moteur : la banque de sons de S1 (CIRC_*), démarrée et arrêtée par le composant selon la distance de celui qui écoute
	if (!M.SonBanque.IsEmpty() && !SonMoteur)
	{
		SonMoteur = NewObject<UHotPointSonVoiture>(this, TEXT("SonMoteur"));
		SonMoteur->SetIsReplicated(false); // chaque machine crée le sien
		SonMoteur->SetupAttachment(Corps);
		SonMoteur->RegisterComponent();
		SonMoteur->DefinirMoteur(4, 800.f, 6500.f);
		SonMoteur->DefinirBanque(M.SonBanque);
	}
	if (Roue)
	{
		EmpattementCm = M.EmpattementM * 100.f;
		const float DemiEmpattement = EmpattementCm * .5f, DemiVoie = M.VoieM * 50.f;
		for (int32 K = 0; K < 4; ++K)
		{
			UStaticMeshComponent* R = NewObject<UStaticMeshComponent>(this);
			R->SetupAttachment(Corps);
			R->SetStaticMesh(Roue);
			R->SetRelativeScale3D(FVector(Taille));
			R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			// la roue de S2 est la roue avant gauche (flanc extérieur vers -Y) : les roues droites tournées de 180° en lacet
			R->SetRelativeLocation(FVector(DecalageX + (K < 2 ? DemiEmpattement : -DemiEmpattement), (K % 2 == 0) ? -DemiVoie : DemiVoie,
				-DemiCaisse.Z + RayonRoue));
			R->SetRelativeRotation(FRotator(0.f, (K % 2 == 0) ? 0.f : 180.f, 0.f));
			R->RegisterComponent();
			Roues.Add(R);
		}
	}
}

void AHotPointVoitureCirculation::OnRep_Apparence()
{
	AppliquerApparence();
}

void AHotPointVoitureCirculation::Publier(const FHotPointEtatCirculation& Nouvel)
{
	Etat = Nouvel;
}

void AHotPointVoitureCirculation::Predire(const FHotPointCirculationReseau& Reseau, const FHotPointEtatCirculation& E, double Maintenant,
	int32& VoieOut, float& SOut, float& DecalageOut)
{
	// borne au-delà du battement du serveur (un état au moins toutes les 2 s, PoserEtEnvoyer) : avec le trajet et un paquet perdu, l'état
	// suivant arrive jusqu'à ~2,4 s après ; une borne à 2 s figeait la voiture (4,6 m d'écart à 48 km/h, HotPoint.TM4.Reseau du 13/11)
	const float T = FMath::Clamp(static_cast<float>(Maintenant - E.Temps), 0.f, 3.f);
	float Dist;
	if (E.A < 0.f && E.V + E.A * T < 0.f)
	{
		Dist = 0.5f * E.V * (E.V / -E.A); // s'arrête avant la fin de T
	}
	else
	{
		Dist = E.V * T + 0.5f * E.A * T * T;
	}
	Dist = FMath::Max(0.f, Dist);
	VoieOut = E.Voie;
	SOut = E.S + Dist;
	if (Reseau.Voies.IsValidIndex(VoieOut))
	{
		const float L = Reseau.Voie(VoieOut).Longueur;
		if (SOut > L)
		{
			if (Reseau.Voies.IsValidIndex(E.Suivante))
			{
				SOut -= L;
				VoieOut = E.Suivante;
				SOut = FMath::Min(SOut, Reseau.Voie(VoieOut).Longueur);
			}
			else
			{
				SOut = L;
			}
		}
	}
	DecalageOut = FMath::FInterpConstantTo(E.Decalage, E.DecalageCible, T, HotPointVoitureCircCalc::VitesseLaterale);
}

bool AHotPointVoitureCirculation::PlaceDepuisEtat(const FHotPointEtatCirculation& E, double Maintenant, FVector& LieuSol, FVector& Direction) const
{
	const UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this);
	if (!SS || !SS->EstPret() || !SS->GetReseau().Voies.IsValidIndex(E.Voie))
	{
		return false;
	}
	int32 Voie;
	float S, Dec;
	Predire(SS->GetReseau(), E, Maintenant, Voie, S, Dec);
	SS->GetReseau().Position(Voie, S, Dec, LieuSol, Direction);
	return true;
}

float AHotPointVoitureCirculation::HauteurSol(const FVector& Lieu)
{
	using namespace HotPointVoitureCircCalc;
	const UWorld* W = GetWorld();
	const double Maintenant = W ? W->GetTimeSeconds() : 0.0;
	if (W && (!bSolConnu || Maintenant >= ProchainSol || FVector::Dist2D(Lieu, DernierSolXY) > 300.f))
	{
		ProchainSol = Maintenant + PeriodeSol;
		DernierSolXY = Lieu;
		// tous les points d'impact sous la voiture ; on garde celui qui est le plus près de la hauteur du plan (la chaussée : relevé de
		// TM3 à ± 2 cm, ponts et rampes compris), jamais le mobilier posé dessus (bancs, bornes, potelets)
		TArray<FHitResult> Hits;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(HotPointCirculationSol), false, this);
		Q.bReturnPhysicalMaterial = true;
		FCollisionObjectQueryParams Objets(ECC_WorldStatic);
		W->LineTraceMultiByObjectType(Hits, Lieu + FVector(0.f, 0.f, 250.f), Lieu - FVector(0.f, 0.f, 400.f), Objets, Q);
		const FHitResult* Meilleur = nullptr;
		for (const FHitResult& H : Hits)
		{
			if (FMath::Abs(H.ImpactPoint.Z - Lieu.Z) <= 150.f && (!Meilleur || FMath::Abs(H.ImpactPoint.Z - Lieu.Z) < FMath::Abs(Meilleur->ImpactPoint.Z - Lieu.Z)))
			{
				Meilleur = &H;
			}
		}
		if (Meilleur)
		{
			const FHitResult& Hit = *Meilleur;
			// l'écart au plan : suivi en douceur, borné à 1 m
			const float Ecart = FMath::Clamp(static_cast<float>(Hit.ImpactPoint.Z - Lieu.Z), -100.f, 100.f);
			SolZ = bSolConnu ? FMath::Lerp(SolZ, Ecart, 0.5f) : Ecart;
			bSolConnu = true;
			if (UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this))
			{
				SS->NoterSol(Agent, Hit.PhysMaterial.Get());
			}
		}
	}
	return Lieu.Z + (bSolConnu ? SolZ : 0.f);
}

void AHotPointVoitureCirculation::CibleSurVoie(const FVector& LieuSol, const FVector& Direction, FVector& Centre, FRotator& Rot)
{
	FVector Sol = LieuSol;
	Sol.Z = HauteurSol(LieuSol);
	Rot = Direction.Rotation();
	Rot.Roll = 0.f;
	Centre = Sol + FRotationMatrix(Rot).GetUnitAxis(EAxis::Z) * DemiCaisse.Z;
}

void AHotPointVoitureCirculation::Placer(const FVector& Centre, const FRotator& Rot, ETeleportType Teleport)
{
	if (bLisserDepuisIci)
	{
		// la voiture part d'où elle est (fin de la physique, retour sur la voie) et glisse vers sa place en 0,2 s
		bLisserDepuisIci = false;
		const FVector Ecart = GetActorLocation() - Centre;
		const bool bProche = Ecart.Size() < HotPointVoitureCircCalc::SautMax;
		Lissage = bProche ? Ecart : FVector::ZeroVector;
		LissageRot = bProche ? (GetActorRotation() - Rot).GetNormalized() : FRotator::ZeroRotator;
	}
	SetActorLocationAndRotation(Centre + Lissage, (Rot + LissageRot).GetNormalized(), false, nullptr, Teleport);
}

void AHotPointVoitureCirculation::Poser(const FVector& LieuSol, const FVector& Direction, ETeleportType Teleport)
{
	FVector Centre;
	FRotator Rot;
	CibleSurVoie(LieuSol, Direction, Centre, Rot);
	Placer(Centre, Rot, Teleport);
}

void AHotPointVoitureCirculation::PoserSurVoie(const FVector& LieuSol, const FVector& Direction)
{
	Poser(LieuSol, Direction, bAPose ? ETeleportType::None : ETeleportType::TeleportPhysics);
	bAPose = true;
}

void AHotPointVoitureCirculation::PasserEnPhysique(const FVector& Vitesse)
{
	if (bPhysique)
	{
		return;
	}
	bPhysique = true;
	Lissage = FVector::ZeroVector;
	LissageRot = FRotator::ZeroRotator;
	Corps->SetSimulatePhysics(true);
	Corps->SetPhysicsLinearVelocity(Vitesse);
	Corps->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	SetNetUpdateFrequency(20.f);
	ForceNetUpdate();
}

void AHotPointVoitureCirculation::RevenirSurVoie()
{
	if (!bPhysique)
	{
		return;
	}
	bPhysique = false;
	Corps->SetSimulatePhysics(false);
	// la caisse glisse de sa place de physique vers sa voie (le même lissage que chez les clients)
	bAPose = true;
	bLisserDepuisIci = true;
	SetNetUpdateFrequency(FrequenceReseau);
	ForceNetUpdate();
}

bool AHotPointVoitureCirculation::CibleDepuisEtat(double Maintenant, FVector& Centre, FRotator& Rot)
{
	if (Etat.Mode == 0 && !bReseauDifferent)
	{
		FVector Sol, Dir;
		if (!PlaceDepuisEtat(Etat, Maintenant, Sol, Dir))
		{
			return false;
		}
		CibleSurVoie(Sol, Dir, Centre, Rot);
		return true;
	}
	// physique (choc) : lieu reçu prolongé 0,3 s au plus ; repli (réseau différent) : prolongé à sa vitesse jusqu'au prochain envoi
	const float T = FMath::Clamp(static_cast<float>(Maintenant - Etat.Temps), 0.f, Etat.Mode == 0 ? 2.f : 0.3f);
	Centre = Etat.Lieu + Etat.Vitesse * T;
	Rot = Etat.Rotation;
	return true;
}

void AHotPointVoitureCirculation::OnRep_Etat()
{
	using namespace HotPointVoitureCircCalc;
	++NbEtatsRecus;
	// lissage : l'écart entre ce qui est affiché et la nouvelle place s'efface en 0,2 s (sauf grand saut : on se pose)
	const double Maintenant = MaintenantServeur();
	FVector Cible = GetActorLocation();
	FRotator CibleRot = GetActorRotation();
	if (!bApparencePosee)
	{
		AppliquerApparence();
	}
	CibleDepuisEtat(Maintenant, Cible, CibleRot);
	if (bEtatPrecedent && bAPose && !bPhysiqueLocale)
	{
		const FVector Ecart = GetActorLocation() - Cible;
		if (Ecart.Size() < SautMax)
		{
			Lissage = Ecart;
			LissageRot = (GetActorRotation() - CibleRot).GetNormalized();
		}
		else
		{
			Lissage = FVector::ZeroVector;
			LissageRot = FRotator::ZeroRotator;
			bAPose = false; // téléportation (pas comptée comme un saut)
		}
	}
	if (!bEtatPrecedent)
	{
		DerniersKlaxons = Etat.Klaxons; // arrivée en cours : les coups d'avant ne se rejouent pas
	}
	EtatPrecedent = Etat;
	bEtatPrecedent = true;
	if (!bApparencePosee)
	{
		AppliquerApparence();
	}
}

void AHotPointVoitureCirculation::Tick(float DeltaSeconds)
{
	using namespace HotPointVoitureCircCalc;
	Super::Tick(DeltaSeconds);
	const ENetMode Mode = GetNetMode();
	// le lissage s'efface (client, et serveur après un retour sur la voie)
	const float Garde = FMath::Exp(-DeltaSeconds / LissageTau);
	Lissage *= Garde;
	LissageRot = LissageRot * Garde;
	if (Mode == NM_Client && bEtatPrecedent)
	{
		const FVector Avant = GetActorLocation();
		const double Maintenant = MaintenantServeur();
		// la voiture que ce joueur prédit va la toucher : elle passe en physique ici aussi, avant le contact (même règle que le serveur),
		// pour que le choc prédit soit celui de deux voitures (et non un mur) ; elle rend la main à l'état du serveur après 0,6 s
		if (!bPhysiqueLocale && Etat.Mode == 0)
		{
			DetecterChocLocal();
		}
		if (bPhysiqueLocale)
		{
			TempsPhysiqueLocale += DeltaSeconds;
			if (TempsPhysiqueLocale > 0.6f || (Etat.Mode != 0 && TempsPhysiqueLocale > 0.3f))
			{
				bPhysiqueLocale = false;
				Corps->SetSimulatePhysics(false);
				bLisserDepuisIci = true;
			}
		}
		if (!bPhysiqueLocale)
		{
			FVector Centre;
			FRotator Rot;
			if (CibleDepuisEtat(Maintenant, Centre, Rot))
			{
				Placer(Centre, Rot, bAPose ? ETeleportType::None : ETeleportType::TeleportPhysics);
			}
		}
		if (bAPose && !bPhysiqueLocale)
		{
			const float Attendu = (Etat.Mode == 0 ? FMath::Abs(Etat.V) : Etat.Vitesse.Size()) * DeltaSeconds * 1.5f + 5.f;
			SautMaxCm = FMath::Max(SautMaxCm, static_cast<float>(FVector::Dist(Avant, GetActorLocation())) - Attendu);
		}
		bAPose = true;
	}
	if (Mode != NM_DedicatedServer)
	{
		MettreAJourVisuel(DeltaSeconds);
	}
}

void AHotPointVoitureCirculation::DetecterChocLocal()
{
	const UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this);
	UWorld* W = GetWorld();
	if (!SS || !W)
	{
		return;
	}
	const float TTC = SS->GetDonnees().Valeur(TEXT("choc_ttc_s"), 0.35f);
	const FVector Centre = GetActorLocation();
	const FVector MonAvant = GetActorForwardVector();
	const FVector MaVitesse = MonAvant * Etat.V;
	// la voiture de ce joueur (prédite, ou conduite ici) : celle qui est en avance sur le serveur ; cherchée une fois par image pour toutes
	static TArray<TWeakObjectPtr<const AHotPointVoiture>> Miennes;
	static TWeakObjectPtr<const UWorld> DeMonde;
	static uint64 Image = 0;
	if (Image != GFrameCounter || DeMonde.Get() != W)
	{
		Image = GFrameCounter;
		DeMonde = W;
		Miennes.Reset();
		for (TActorIterator<AHotPointVoiture> It(W); It; ++It) { if (It->EstPredite() || It->IsLocallyControlled()) { Miennes.Add(*It); } }
	}
	for (const TWeakObjectPtr<const AHotPointVoiture>& X : Miennes)
	{
		const AHotPointVoiture* V = X.Get();
		if (!V || FVector::Dist(V->GetActorLocation(), Centre) > 2500.f)
		{
			continue;
		}
		if (UHotPointCirculationSousSysteme::ChocAVenir(Centre, MonAvant, MaVitesse, DemiCaisse, V->GetActorLocation(), V->GetActorForwardVector(),
			V->GetVelocity(), V->DemiBoiteCm, TTC))
		{
			bPhysiqueLocale = true;
			TempsPhysiqueLocale = 0.f;
			Lissage = FVector::ZeroVector;
			LissageRot = FRotator::ZeroRotator;
			Corps->SetSimulatePhysics(true);
			Corps->SetPhysicsLinearVelocity(MaVitesse);
			Corps->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
			++ChocsPredits;
			return;
		}
	}
}

void AHotPointVoitureCirculation::SurChoc(UPrimitiveComponent* Composant, AActor* Autre, UPrimitiveComponent* AutreComposant, FVector Impulsion,
	const FHitResult& Hit)
{
	// le serveur n'avait pas vu venir le choc (saut d'une rampe, prévision ratée) : la voiture passe en physique tout de suite
	if (!bPhysique && HasAuthority() && Cast<AHotPointVoiture>(Autre))
	{
		if (UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this))
		{
			SS->ChocImprevu(Agent, Autre);
		}
	}
}

void AHotPointVoitureCirculation::MettreAJourVisuel(float DeltaSeconds)
{
	const double Maintenant = MaintenantServeur();
	const bool bClignote = FMath::Fmod(Maintenant, 0.66) < 0.33;
	const bool bDetresse = (Etat.Feux & 8) != 0;
	// feux : envoyés au rendu seulement quand ils changent (4 stop, 5 et 6 clignotants, 7 phares)
	const UHotPointCirculationSousSysteme* SSN = UHotPointCirculationSousSysteme::Get(this);
	const float Valeurs[4] = { (Etat.Feux & 1) ? 1.f : 0.f, ((Etat.Feux & 2) || bDetresse) && bClignote ? 1.f : 0.f,
		((Etat.Feux & 4) || bDetresse) && bClignote ? 1.f : 0.f, (SSN && SSN->EstLaNuit()) ? 1.f : 0.f };
	for (int32 K = 0; K < 4; ++K)
	{
		if (Valeurs[K] != FeuxAffiches[K])
		{
			FeuxAffiches[K] = Valeurs[K];
			Carrosserie->SetCustomPrimitiveDataFloat(4 + K, Valeurs[K]);
		}
	}
	// roues : elles tournent de la distance parcourue
	if (Roues.Num() > 0 && RayonRoue > 1.f)
	{
		const float Vitesse = Etat.Mode == 0 ? Etat.V : FVector::DotProduct(Etat.Vitesse, GetActorForwardVector());
		// Courbure du trajet rendu, sans nouvel état réseau. Ignorer les corrections brusques.
		const float Cap = GetActorRotation().Yaw;
		const float Virage = FMath::FindDeltaAngleDegrees(DernierCap, Cap);
		DernierCap = Cap;
		const bool bRoule = Etat.Mode == 0 && !bPhysiqueLocale && Vitesse > 60.f && DeltaSeconds > 0.f;
		const float Angle = bCapConnu && bRoule && FMath::Abs(Virage) < 25.f
			? FMath::RadiansToDegrees(FMath::Atan2(EmpattementCm * FMath::DegreesToRadians(Virage), Vitesse * DeltaSeconds)) : 0.f;
		bCapConnu = bRoule;
		BraquageDeg = FMath::FInterpTo(BraquageDeg, FMath::Clamp(Angle, -34.f, 34.f), DeltaSeconds, 9.f);
		TourRoues = FMath::Fmod(TourRoues + FMath::RadiansToDegrees(Vitesse * DeltaSeconds / RayonRoue), 360.f);
		for (int32 K = 0; K < Roues.Num(); ++K)
		{
			if (Roues[K])
			{
				Roues[K]->SetRelativeRotation(FRotator((K % 2 == 0) ? -TourRoues : TourRoues, ((K % 2 == 0) ? 0.f : 180.f) + (K < 2 ? BraquageDeg : 0.f), 0.f));
			}
		}
	}
	// moteur : régime tiré de la vitesse (boîte de ville à 5 rapports : 20, 35, 55, 80 km/h), charge de l'accélération
	if (SonMoteur)
	{
		const float Kmh = FMath::Abs(Etat.Mode == 0 ? Etat.V : static_cast<float>(Etat.Vitesse.Size())) * 0.036f;
		static const float Seuils[5] = { 0.f, 20.f, 35.f, 55.f, 80.f };
		int32 Rapport = 0;
		while (Rapport < 4 && Kmh > Seuils[Rapport + 1]) { ++Rapport; }
		const float Haut = Rapport < 4 ? Seuils[Rapport + 1] : 130.f;
		const float Fraction = FMath::Clamp((Kmh - Seuils[Rapport]) / FMath::Max(1.f, Haut - Seuils[Rapport]), 0.f, 1.f);
		FHotPointEtatSonVoiture S;
		S.Ralenti = 800.f;
		S.Limite = 6500.f;
		S.Regime = Kmh < 3.f ? 800.f : FMath::Lerp(1500.f, 3800.f, Fraction);
		S.Charge = Etat.Mode == 0 ? FMath::Clamp(Etat.A / 150.f, 0.05f, 1.f) : 0.f;
		S.VitesseKmh = Kmh;
		S.Freinage = (Etat.Feux & 1) && Kmh < 30.f ? 0.3f : 0.f;
		S.bMoteur = true;
		SonMoteur->MettreAJourLibre(S, DeltaSeconds);
	}
	// klaxon : un son par coup (le serveur compte, chaque machine joue)
	if (Etat.Klaxons != DerniersKlaxons)
	{
		DerniersKlaxons = Etat.Klaxons;
		++KlaxonsEntendus;
		if (UHotPointCirculationSousSysteme* SS = UHotPointCirculationSousSysteme::Get(this))
		{
			if (USoundBase* Son = SS->GetSonKlaxon())
			{
				UGameplayStatics::SpawnSoundAtLocation(this, Son, GetActorLocation());
			}
		}
	}
}
