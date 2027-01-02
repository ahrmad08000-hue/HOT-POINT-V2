// Un commerce ouvert : voir HotPointCommerce.h. Les numéros (A1…A9, O1…O12, P1, S1…S9) renvoient à TASKS/T06c-commerces.md.

#include "Ville/Commerces/HotPointCommerce.h"
#include "Mecaniques/HotPointAnnonce.h"
#include "Piste/HotPointPisteDonnees.h"
#include "Pieges/HotPointSuperette.h"
#include "Acces/HotPointCles.h"
#include "Sac/HotPointSac.h"

#include "Player/HotPointActeur.h"
#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Core/HotPointEvenements.h"
#include "Crime/HotPointIndices.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointHorloge.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Data/HotPointLignesJeu.h"
#include "Data/HotPointTablesJeu.h"
#include "Data/HotPointTablesLieux.h"
#include "Player/HotPointPersonnage.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointSonnerie.h"
#include "Ville/Commerces/HotPointVilleOutils.h"
#include "Ville/Commerces/HotPointVilleTables.h"
#include "Weapons/HotPointSante.h"

namespace
{
	/** Contrôle rapide quand un bandit est près, lent sinon (coût serveur : tenu à 14 joueurs et ~45 commerces) */
	constexpr float ControleRapideS = 0.2f;
	constexpr float ControleLentS = 1.0f;
	constexpr float PresRapideCm = 3500.f;
	/** Tolérance de la menace : hors du cône plus de 0,5 s = relâché (A9, hypothèse) */
	constexpr double ToleranceMenaceS = 0.5;
	/** Le corps reste 180 s (règle des corps) */
	constexpr double CorpsS = 180.0;
	/** Cadence des tirs du gérant (s entre deux balles) */
	constexpr double CadenceRiposteS = 0.6;

	FString TitreDe(FName Tenue)
	{
		if (Tenue == TEXT("BLOUSE")) return TEXT("Pharmacien");
		if (Tenue == TEXT("GUICHET")) return TEXT("Guichetier");
		if (Tenue == TEXT("POLO")) return TEXT("Caissier");
		return TEXT("Gérant");
	}
}

AHotPointCommerce::AHotPointCommerce()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	NetDormancy = DORM_DormantAll;
	bNetLoadOnClient = false;
	SetNetCullDistanceSquared(FMath::Square(15000.f));

	Racine = CreateDefaultSubobject<USceneComponent>(TEXT("Racine"));
	SetRootComponent(Racine);
}

void AHotPointCommerce::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointCommerce, Lieu);
	DOREPLIFETIME(AHotPointCommerce, TypeCommerce);
	DOREPLIFETIME(AHotPointCommerce, NomPoste);
	DOREPLIFETIME(AHotPointCommerce, NomCaisse);
	DOREPLIFETIME(AHotPointCommerce, bAvecDecor);
	DOREPLIFETIME(AHotPointCommerce, Etat);
	DOREPLIFETIME(AHotPointCommerce, bArme);
	DOREPLIFETIME(AHotPointCommerce, OuvertDe);
	DOREPLIFETIME(AHotPointCommerce, OuvertA);
	DOREPLIFETIME(AHotPointCommerce, Employe);
	DOREPLIFETIME(AHotPointCommerce, Articles);
	DOREPLIFETIME(AHotPointCommerce, Camera);
	DOREPLIFETIME(AHotPointCommerce, Enregistreur);
	DOREPLIFETIME(AHotPointCommerce, MenacePar);
	DOREPLIFETIME(AHotPointCommerce, DebutMenaceS);
	DOREPLIFETIME(AHotPointCommerce, Braqueur);
	DOREPLIFETIME(AHotPointCommerce, FinBraquageS);
}

void AHotPointCommerce::Initialiser(AHotPointLieu* InLieu, FName InTypeCommerce, FName InPoste, FName InCaisse, bool bInDecor)
{
	if (!HasAuthority() || !InLieu)
	{
		return;
	}
	Reveiller();
	Lieu = InLieu;
	TypeCommerce = InTypeCommerce;
	NomPoste = InPoste;
	NomCaisse = InCaisse;
	bAvecDecor = bInDecor;
	Hasard.Initialize(GetTypeHash(InLieu->GetNomLieu().ToString() + InPoste.ToString()));
	Preparer();
	PoserActeurs();
	Controler();
}

void AHotPointCommerce::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			AbonnementCrime = Canal->OnCrime.AddUObject(this, &AHotPointCommerce::SurCrime);
		}
	}
	Preparer();
}

void AHotPointCommerce::EndPlay(const EEndPlayReason::Type Raison)
{
	if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
	{
		Canal->OnCrime.Remove(AbonnementCrime);
	}
	if (UWorld* Monde = GetWorld())
	{
		Monde->GetTimerManager().ClearTimer(MinuterieControle);
	}
	// le serveur retire ce qu'il a posé (fin de partie : la carte repart de zéro)
	if (HasAuthority() && Raison == EEndPlayReason::Destroyed)
	{
		for (AHotPointArticle* Article : Articles)
		{
			if (Article)
			{
				Article->Destroy();
			}
		}
		if (Employe) { Employe->Destroy(); }
		if (Boutique) { Boutique->Destroy(); }
		if (Camera) { Camera->Destroy(); }
		if (Enregistreur) { Enregistreur->Destroy(); }
	}
	Super::EndPlay(Raison);
}

void AHotPointCommerce::Reveiller()
{
	FlushNetDormancy();
}

void AHotPointCommerce::OnRep_Lieu()
{
	Preparer();
}

void AHotPointCommerce::OnRep_Vu()
{
	MettreAJourVu();
}

// =====================================================================================================================
// Préparation et visuels (chaque machine)
// =====================================================================================================================

void AHotPointCommerce::Preparer()
{
	if (!Lieu || TypeCommerce.IsNone() || !Lieu->EstPoseConnue())
	{
		return;
	}
	if (!bPrepare)
	{
		if (!HotPointVilleTables::TrouverCommerce(TypeCommerce, Ligne))
		{
			UE_LOG(LogHotPointVille, Warning, TEXT("Commerce %s : type %s absent de Data/Commerces.csv"), *Lieu->GetNomLieu().ToString(), *TypeCommerce.ToString());
		}
		bPrepare = true;
	}
	ConstruireVisuels();
	MettreAJourVu();
}

void AHotPointCommerce::ConstruireVisuels()
{
	if (bVisuelsFaits || !Lieu || !Lieu->EstPoseConnue())
	{
		return;
	}
	bVisuelsFaits = true;
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	SetActorLocationAndRotation(Pose.Repere.GetLocation(), Pose.Repere.Rotator());

	RacineLieu = NewObject<USceneComponent>(this, TEXT("RacineLieu"));
	RacineLieu->SetupAttachment(Racine);
	RacineLieu->RegisterComponent();
	RacineLieu->SetWorldTransform(Pose.Repere);

	const TArray<FHotPointLigneMobilier> Mobilier = HotPointVilleTables::MobilierDe(Pose.Ligne.type, Lieu->GetNomLieu(), EstBanque());
	const TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(Lieu->GetNomLieu());

	// le mobilier (une seule fois par lieu : un guichet de banque n'en pose pas, la banque s'en charge)
	if (bAvecDecor)
	{
		HotPointDecor::Construire(this, RacineLieu, Pose.TailleCm, Mobilier, Lieu->GetNomLieu(), Decor);
		// le mobilier d'un pack posé tel quel (armurerie Gun_Shop des lots de la ville neuve) : le serveur dédié ne garde que les meubles
		HotPointDecor::ConstruireKit(this, RacineLieu, HotPointVilleTables::KitDe(Pose.Ligne.type, Pose.Ligne.carte), GetNetMode() != NM_DedicatedServer, Kit);
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	auto MaillageDuRole = [&Mobilier](FName RoleCherche, const TCHAR* Defaut) -> FString
	{
		for (const FHotPointLigneMobilier& L : Mobilier)
		{
			if (L.role == RoleCherche && !L.maillages.IsEmpty())
			{
				return HotPointVilleTables::Liste(L.maillages)[0];
			}
		}
		return Defaut;
	};
	auto TailleDuRole = [&Mobilier](FName RoleCherche, float Defaut) -> float
	{
		for (const FHotPointLigneMobilier& L : Mobilier)
		{
			if (L.role == RoleCherche && L.taille_m > 0.f)
			{
				return L.taille_m;
			}
		}
		return Defaut;
	};
	auto Poser = [this](UStaticMesh* Maillage, const FTransform& Monde, float TailleM) -> UStaticMeshComponent*
	{
		if (!Maillage)
		{
			return nullptr;
		}
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Maillage);
		C->SetupAttachment(Racine);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		const FTransform Cale = HotPointDecor::Calage(Maillage, FVector::ZeroVector, 0.f, TailleM);
		C->SetWorldTransform(Cale * Monde);
		return C;
	};

	FTransform Place;
	// O11 : l'étui derrière le comptoir, et le pistolet dedans quand l'employé est armé
	if (HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("ARME_GERANT"), Place))
	{
		Etui = Poser(HotPointVille::Maillage(MaillageDuRole(TEXT("ARME_GERANT"), TEXT("/Game/InfimaGames/ModernGunsBundle/ModernPistol/Meshes/SM_Pistol_GunCase"))), Place, TailleDuRole(TEXT("ARME_GERANT"), 0.55f));
		if (Etui)
		{
			Etui->SetCastShadow(false);
		}
		if (UStaticMesh* Pistolet = HotPointVille::Maillage(TEXT("/Game/InfimaGames/ModernGunsBundle/ModernPistol/Meshes/SM_Pistol_Slide_Default")))
		{
			EtuiArme = Poser(Pistolet, FTransform(FVector(0.f, 0.f, 6.f)) * Place, 0.2f);
		}
	}
	// O4 : le bouton d'alarme sous le comptoir
	if (HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("BOUTON_ALARME"), Place))
	{
		Poser(HotPointVille::Maillage(MaillageDuRole(TEXT("BOUTON_ALARME"), TEXT("/Game/QAPoliceStation/Meshes/Props/SM_ButtonEmergency"))), Place, TailleDuRole(TEXT("BOUTON_ALARME"), 0.12f));
	}
	// un guichet de banque : ni rideau, ni panneau, ni sonnerie (la banque a les siens)
	if (!bAvecDecor)
	{
		return;
	}
	// O5 : le rideau de fer, sur la façade (vu seulement : il ne bloque pas, on ne coince personne dedans)
	if (!HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("RIDEAU"), Place))
	{
		Place = FTransform(FVector(Pose.TailleCm.X * 0.5f + 5.f, 0.f, 0.f)) * Pose.Repere;
	}
	// 04.5 : une supérette a sa porte coulissante, qui se ferme vraiment : pas de rideau
	if (Ligne.proximite_m <= 0.f && (Pose.Ligne.type != TEXT("SUPERETTE") || Pose.Ligne.carte != TEXT("L_VilleNeuve"))) Rideau = Poser(HotPointVille::Maillage(MaillageDuRole(TEXT("RIDEAU"), TEXT("/Game/CityStreets/Meshes/Architecture/Commercial01/SM_Commercial_Shutters_4m"))), FTransform(FRotator(0.f, 90.f, 0.f)) * Place, TailleDuRole(TEXT("RIDEAU"), 0.f));
	// le panneau d'horaires (S1) : « OUVERT 7 h - 20 h » ou « FERMÉ — ouvre à 7 h »
	if (!HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("PANNEAU"), Place))
	{
		Place = FTransform(FVector(Pose.TailleCm.X * 0.5f + 12.f, -Pose.TailleCm.Y * 0.3f, 170.f)) * Pose.Repere;
	}
	Panneau = NewObject<UTextRenderComponent>(this);
	Panneau->SetupAttachment(Racine);
	Panneau->SetHorizontalAlignment(EHTA_Center);
	Panneau->SetWorldSize(16.f);
	Panneau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Panneau->RegisterComponent();
	Panneau->SetWorldTransform(Place);
	// la sonnerie de l'alarme du lieu (O4, T06a E5), au plafond
	Sonnerie = NewObject<UHotPointSonnerie>(this);
	Sonnerie->SetupAttachment(Racine);
	Sonnerie->RegisterComponent();
	Sonnerie->SetWorldLocation(Pose.Repere.TransformPosition(FVector(0.f, 0.f, 290.f)));
}

void AHotPointCommerce::HabillerObjectifs()
{
	// O1, O2, O3 : la caisse, le coffre, le stock de la fouille habillés par les maillages du commerce (le cube gris disparaît)
	if (bObjectifsHabilles || !Lieu || !Lieu->EstPoseConnue() || GetNetMode() == NM_DedicatedServer || !bAvecDecor)
	{
		return;
	}
	bObjectifsHabilles = HotPointDecor::HabillerObjectifs(this, Racine, Lieu,
		HotPointVilleTables::MobilierDe(Lieu->GetPose().Ligne.type, Lieu->GetNomLieu(), EstBanque()), Habillages);
}

void AHotPointCommerce::MettreAJourVu()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const bool bOuvert = Etat == EHotPointEtatCommerce::Ouvert;
	HotPointDecor::Montrer(Decor, bOuvert);
	if (Rideau)
	{
		Rideau->SetVisibility(!bOuvert);
	}
	if (EtuiArme)
	{
		const bool bDegaine = Employe && Employe->GetEtat() == EHotPointEtatEmploye::Riposte;
		EtuiArme->SetVisibility(bArme && !bDegaine);
	}
	if (Panneau)
	{
		const FString Heures = FMath::IsNearlyEqual(FMath::Fmod(OuvertDe, 24.f), FMath::Fmod(OuvertA, 24.f))
			? FString(TEXT("24 h / 24"))
			: FString::Printf(TEXT("%s - %s"), *HotPointVille::TexteHeure(OuvertDe), *HotPointVille::TexteHeure(OuvertA));
		FString Texte;
		switch (Etat)
		{
		case EHotPointEtatCommerce::Ouvert: Texte = FString::Printf(TEXT("OUVERT\n%s"), *Heures); break;
		case EHotPointEtatCommerce::Ferme: Texte = FString::Printf(TEXT("FERMÉ\nOuvre à %s"), *HotPointVille::TexteHeure(OuvertDe)); break;
		case EHotPointEtatCommerce::FermeDeuil: Texte = TEXT("FERMÉ\nPour deuil"); break;
		default: Texte = TEXT("FERMÉ\nRéassort en cours"); break;
		}
		Panneau->SetText(FText::FromString(Texte));
		Panneau->SetTextRenderColor(bOuvert ? FColor(90, 230, 120) : FColor(235, 70, 60));
	}
}

void AHotPointCommerce::Tick(float DeltaS)
{
	Super::Tick(DeltaS);
	if (!bPrepare || !bVisuelsFaits)
	{
		Preparer();
	}
	HabillerObjectifs();
	// la porte de devant du bâtiment du pack (posé par la carte, chargé avec ses cellules) : ouverte chez chaque machine
	if (!Kit.bPortesOuvertes && !Kit.PortesAOuvrir.IsEmpty() && RacineLieu && GetWorld() && GetWorld()->GetTimeSeconds() >= ProchainPorteS)
	{
		ProchainPorteS = GetWorld()->GetTimeSeconds() + 2.0;
		HotPointDecor::OuvrirPortes(RacineLieu, Kit);
	}
	// les armes du râtelier (CONTENU_RATELIER du kit) disparaissent quand la fouille l'a vidé : même état sur chaque machine
	if (!Kit.Contenus.IsEmpty() && GetWorld() && GetWorld()->GetTimeSeconds() >= ProchainControleKitS)
	{
		ProchainControleKitS = GetWorld()->GetTimeSeconds() + 0.25;
		HotPointDecor::MontrerContenus(Kit, Lieu);
	}
	// les articles sur les étagères, posés sur leur vraie géométrie (HotPointDecor), une fois le mobilier dans la scène physique
	if (bVisuelsFaits && bAvecDecor && !bProduitsPoses && Lieu && Lieu->EstPoseConnue() && GetWorld() && GetNetMode() != NM_DedicatedServer)
	{
		const double Maintenant = GetWorld()->GetTimeSeconds();
		if (VisuelsDepuisS < 0.0)
		{
			VisuelsDepuisS = Maintenant;
		}
		else if (Maintenant - VisuelsDepuisS >= 0.4)
		{
			bProduitsPoses = true;
			const TArray<FHotPointLigneMobilier> Mobilier = HotPointVilleTables::MobilierDe(Lieu->GetPose().Ligne.type, Lieu->GetNomLieu(), EstBanque());
			HotPointDecor::Construire(this, RacineLieu, Lieu->GetPose().TailleCm, Mobilier, Lieu->GetNomLieu(), Decor, true);
			HotPointDecor::Montrer(Decor, Etat == EHotPointEtatCommerce::Ouvert);
		}
	}
	// la sonnerie suit l'alarme du lieu (muette : ni son ni lampe)
	if (Sonnerie && Lieu)
	{
		const bool bSonne = Lieu->AlarmeSonne() && !Lieu->EstAlarmeMuette();
		if (bSonne != bSonnerieAllumee)
		{
			bSonnerieAllumee = bSonne;
			FHotPointLigneFouille Fouille;
			const float Portee = HotPointTablesLieux::TrouverReglages(Fouille) ? Fouille.alarme_portee_m : 100.f;
			Sonnerie->Definir(bSonne, Portee);
		}
	}
	if (EtuiArme && Employe)
	{
		EtuiArme->SetVisibility(bArme && Employe->GetEtat() != EHotPointEtatEmploye::Riposte);
	}
}

// =====================================================================================================================
// Les acteurs de jeu (serveur)
// =====================================================================================================================

void AHotPointCommerce::CreerEmploye()
{
	UWorld* Monde = GetWorld();
	if (!Monde || Employe)
	{
		return;
	}
	FActorSpawnParameters Parametres;
	Parametres.Owner = this;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;
	Reveiller();
	Employe = Monde->SpawnActor<AHotPointEmploye>(AHotPointEmploye::StaticClass(), PosteEmploye.GetLocation(), PosteEmploye.Rotator(), Parametres);
	if (Employe)
	{
		Employe->Initialiser(this, Ligne.gestes, ModeleEmploye, PosteEmploye, SortieEmploye, FName(*TitreDe(Ligne.tenue)));
		Employe->SetGraine(Hasard.GetCurrentSeed() + 1);
	}
}

void AHotPointCommerce::ControlerProximite()
{
	UWorld* Monde = GetWorld();
	if (Ligne.proximite_m <= 0.f || !Monde)
	{
		return;
	}
	// 20 m de marge au départ : un joueur qui fait des allers-retours ne fait pas clignoter le vendeur
	const float Portee = (Ligne.proximite_m + (Employe ? 20.f : 0.f)) * 100.f;
	bool bPres = false;
	for (TActorIterator<APawn> It(Monde); It && !bPres; ++It)
	{
		bPres = HotPointActeur::Joueur(*It) && FVector::DistSquared2D(It->GetActorLocation(), GetActorLocation()) < FMath::Square(Portee);
	}
	if (bPres && !Employe)
	{
		CreerEmploye();
		if (Employe && Etat != EHotPointEtatCommerce::Ouvert)
		{
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::Absent);
		}
	}
	else if (!bPres && Employe && Employe->EstVivant() && !MenacePar && !Braqueur && !CibleRiposte.IsValid()
		&& (Employe->GetEtat() == EHotPointEtatEmploye::AuPoste || Employe->GetEtat() == EHotPointEtatEmploye::Absent))
	{
		Reveiller();
		Employe->Destroy();
		Employe = nullptr;
	}
}

void AHotPointCommerce::PoserActeurs()
{
	UWorld* Monde = GetWorld();
	if (!Monde || !Lieu || !Lieu->EstPoseConnue() || Employe)
	{
		return;
	}
	const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
	const TArray<FHotPointLigneMobilier> Mobilier = HotPointVilleTables::MobilierDe(Pose.Ligne.type, Lieu->GetNomLieu(), EstBanque());
	const TArray<HotPointLieuxGeometrie::FHotPointRepere> Reperes = HotPointLieuxGeometrie::Reperes(Lieu->GetNomLieu());

	// S1 : les heures du lieu (Lieux.csv, seule source quand elles y sont), sinon celles du type
	float De = Ligne.ouvert_de_h;
	float A = Ligne.ouvert_a_h;
	if (!HotPointTablesLieux::Horaires(Pose.Ligne, De, A))
	{
		De = Ligne.ouvert_de_h;
		A = Ligne.ouvert_a_h;
	}
	if (HotPointVilleTables::Liste(Ligne.ouverts_24h).Contains(Lieu->GetNomLieu().ToString()))
	{
		De = 0.f;
		A = 0.f;
	}
	OuvertDe = De;
	OuvertA = A;

	FActorSpawnParameters Parametres;
	Parametres.Owner = this;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Parametres.ObjectFlags |= RF_Transient;

	// P1 : l'employé, à son poste ; sa sortie : la porte de service (sinon le fond du lieu)
	FTransform Poste;
	if (!HotPointVille::Place(Pose, Reperes, Mobilier, NomPoste, Poste))
	{
		Poste = FTransform(FVector(-Pose.TailleCm.X * 0.25f, 0.f, 0.f)) * Pose.Repere;
	}
	FTransform Sortie;
	if (!HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("PORTE_SERVICE"), Sortie))
	{
		Sortie = FTransform(FVector(-Pose.TailleCm.X * 0.5f + 60.f, Pose.TailleCm.Y * 0.4f, 0.f)) * Pose.Repere;
	}
	const TArray<FString> Modeles = HotPointVilleTables::Liste(Ligne.modeles);
	const FString Modele = Modeles.IsEmpty() ? FString() : Modeles[HotPointVille::TirageStable(Lieu->GetNomLieu(), Releves + GetTypeHash(NomPoste.ToString()), Modeles.Num())];
	PosteEmploye = Poste;
	SortieEmploye = Sortie;
	ModeleEmploye = Modele;
	// Fournil, premier service. Choisir le tablier parmi les tenues autorisées par la table.
	// L'employé réplique déjà ce choix. La relève garde son tirage normal.
	if (Lieu->GetNomLieu() == TEXT("HALLES_B042") && Releves == 0)
	{
		const FString Tablier(TEXT("/Game/PNJ/Civils/Civil_14/SKM_Civil_14"));
		if (Modeles.Contains(Tablier)) ModeleEmploye = Tablier;
	}
	if (Ligne.proximite_m <= 0.f)
	{
		CreerEmploye();
	}

	// O7 : les présentoirs (pas pour un guichet)
	const TArray<FString> Aliments = HotPointVilleTables::Liste(Ligne.aliments);
	const int32 NbPresentoirs = Aliments.IsEmpty() ? 0 : HotPointVille::NombrePlaces(Reperes, Mobilier, TEXT("PRESENTOIR"));
	int32 RangLigne = 0;
	for (int32 I = 1; I <= NbPresentoirs; ++I)
	{
		FTransform Place;
		if (!HotPointVille::Place(Pose, Reperes, Mobilier, FName(*FString::Printf(TEXT("PRESENTOIR_%d"), I)), Place))
		{
			continue;
		}
		// l'aliment : celui de la ligne de mobilier du présentoir s'il est dit, sinon les aliments du commerce l'un après l'autre
		FName Aliment = FName(*Aliments[(I - 1) % Aliments.Num()]);
		int32 Compte = 0;
		for (const FHotPointLigneMobilier& L : Mobilier)
		{
			if (L.role == TEXT("PRESENTOIR"))
			{
				Compte += FMath::Max(1, L.nx) * FMath::Max(1, L.ny) * FMath::Max(1, L.nz);
				if (Compte >= I && !L.aliment.IsNone())
				{
					Aliment = L.aliment;
					break;
				}
			}
		}
		++RangLigne;
		AHotPointArticle* Article = Monde->SpawnActor<AHotPointArticle>(AHotPointArticle::StaticClass(), Place.GetLocation(), Place.Rotator(), Parametres);
		if (Article)
		{
			Article->Initialiser(this, Aliment, Ligne.stock_presentoir);
			Articles.Add(Article);
		}
	}

	// O8 : la caméra du commerce (un guichet de banque n'en a pas : la banque a les siennes)
	FTransform PlaceCamera;
	if (bAvecDecor && HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("CAMERA"), PlaceCamera))
	{
		FString ModeleCamera = TEXT("/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_CCTV_Camera");
		for (const FHotPointLigneMobilier& L : Mobilier)
		{
			if (L.role == TEXT("CAMERA") && !L.maillages.IsEmpty())
			{
				ModeleCamera = HotPointVilleTables::Liste(L.maillages)[0];
				break;
			}
		}
		Camera = Monde->SpawnActor<AHotPointCameraVille>(AHotPointCameraVille::StaticClass(), PlaceCamera.GetLocation(), PlaceCamera.Rotator(), Parametres);
		if (Camera)
		{
			// une caméra de commerce voit tout le lieu (plafond, champ large) ; elle se masque comme celle d'un distributeur (D18)
			Camera->Initialiser(this, 110.f, FMath::Max(Pose.TailleCm.Size2D() / 100.f, 8.f), 900.f, 2.f, ModeleCamera);
		}
	}
	// O12 : l'enregistreur (s'il y a une caméra)
	FTransform PlaceEnregistreur;
	if (Camera && Ligne.enregistreur != 0 && HotPointVille::Place(Pose, Reperes, Mobilier, TEXT("ENREGISTREUR"), PlaceEnregistreur))
	{
		FString ModeleEnr = TEXT("/Game/StorePropsCollection/StaticMeshes/MarketAssets/SM_PC");
		for (const FHotPointLigneMobilier& L : Mobilier)
		{
			if (L.role == TEXT("ENREGISTREUR") && !L.maillages.IsEmpty())
			{
				ModeleEnr = HotPointVilleTables::Liste(L.maillages)[0];
				break;
			}
		}
		Enregistreur = Monde->SpawnActor<AHotPointEnregistreur>(AHotPointEnregistreur::StaticClass(), PlaceEnregistreur.GetLocation(), PlaceEnregistreur.Rotator(), Parametres);
		if (Enregistreur)
		{
			Enregistreur->Initialiser(this, Ligne.enregistreur_consulter_s, Ligne.enregistreur_casser_s, Ligne.enregistreur_memoire_s, ModeleEnr, Lieu->GetNomLieu().ToString());
		}
	}
	Boutique = AHotPointSuperette::Poser(this);
}

// =====================================================================================================================
// Le contrôle (serveur)
// =====================================================================================================================

bool AHotPointCommerce::EstBanque() const
{
	// un guichet de banque prend ses places dans Banque_Mobilier.csv
	return Lieu && Lieu->EstPoseConnue() && Lieu->GetPose().Ligne.type.ToString().StartsWith(TEXT("BANQUE"));
}

bool AHotPointCommerce::EstDansLeCommerce(const FVector& Position) const
{
	return Lieu && Lieu->EstPoseConnue() && HotPointLieuxGeometrie::EstDansPose(Lieu->GetPose(), Position);
}

TArray<APawn*> AHotPointCommerce::PersonnagesDedans() const
{
	TArray<APawn*> Dedans;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (!HotPointActeur::Joueur(*It)) { continue; }
		if (HotPointVille::EstLibreAPied(*It) && EstDansLeCommerce(It->GetActorLocation()))
		{
			Dedans.Add(*It);
		}
	}
	return Dedans;
}

AHotPointObjectif* AHotPointCommerce::ObjectifDuType(FName Type) const
{
	if (!Lieu)
	{
		return nullptr;
	}
	// le plus proche du poste de l'employé (deux caisses à la banque : chaque guichetier a la sienne)
	const FVector Reference = Employe ? Employe->GetPoste().GetLocation() : GetActorLocation();
	AHotPointObjectif* Meilleur = nullptr;
	double MeilleureDistance = TNumericLimits<double>::Max();
	for (AHotPointObjectif* Objectif : Lieu->GetObjectifs())
	{
		if (Objectif && Objectif->GetTypeObjectif() == Type)
		{
			const double D = FVector::DistSquared(Objectif->GetActorLocation(), Reference);
			if (D < MeilleureDistance)
			{
				MeilleureDistance = D;
				Meilleur = Objectif;
			}
		}
	}
	return Meilleur;
}

bool AHotPointCommerce::EstMefiant() const
{
	return MefianceJusquaS >= 0.0 && HotPointVille::TempsServeur(GetWorld()) < MefianceJusquaS;
}

bool AHotPointCommerce::EmployeArmeMaintenant(double Maintenant) const
{
	if (MefianceJusquaS >= 0.0 && Maintenant < MefianceJusquaS)
	{
		return true; // tout commerce braqué s'arme pendant la méfiance (O11)
	}
	if (Ligne.gerant_arme == TEXT("OUI"))
	{
		return true;
	}
	if (Ligne.gerant_arme == TEXT("NUIT"))
	{
		float Heure = 12.f;
		const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
		if (Horloge && Horloge->Heure(Heure))
		{
			return !UHotPointHorloge::DansLaPlage(Heure, 7.f, 20.f);
		}
	}
	return false;
}

bool AHotPointCommerce::EmployeEstTenu() const
{
	return MenacePar != nullptr || (Braqueur != nullptr && !bBraquageTermine);
}

void AHotPointCommerce::ChangerEtat(EHotPointEtatCommerce Nouveau)
{
	if (Etat == Nouveau)
	{
		return;
	}
	Reveiller();
	Etat = Nouveau;
	MettreAJourVu();
}

void AHotPointCommerce::Controler()
{
	UWorld* Monde = GetWorld();
	if (!HasAuthority() || !Monde || !Lieu || !Lieu->EstPoseConnue())
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(Monde);
	DernierControleS = Maintenant;

	ControlerProximite();
	ControlerVisite();
	ControlerHoraires(Maintenant);
	ControlerDeuil(Maintenant);
	if (Employe && Employe->EstPresent())
	{
		ControlerBraquage(Maintenant);
		ControlerMenace(Maintenant);
		ControlerArmes(Maintenant);
		ControlerObjectifs();
	}
	ControlerRiposte(Maintenant);
	ControlerFuite(Maintenant);
	if (BoutonAS >= 0.0 && Maintenant >= BoutonAS)
	{
		BoutonAS = -1.0;
		ServeurBouton(AuteurBouton.Get(), ActeBouton);
	}
	const bool bArmeMaintenant = EmployeArmeMaintenant(Maintenant);
	if (bArmeMaintenant != bArme)
	{
		Reveiller();
		bArme = bArmeMaintenant;
		MettreAJourVu();
	}

	// le prochain contrôle : rapide si un bandit est près ou si quelque chose est en cours
	bool bPres = MenacePar || Braqueur || CibleRiposte.IsValid() || BoutonAS >= 0.0 || ArmeVueDepuisS >= 0.0;
	if (!bPres)
	{
		for (TActorIterator<APawn> It(Monde); It; ++It)
		{
			if (!HotPointActeur::Joueur(*It)) { continue; }
			if (FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(PresRapideCm))
			{
				bPres = true;
				break;
			}
		}
	}
	Monde->GetTimerManager().SetTimer(MinuterieControle, this, &AHotPointCommerce::Controler, bPres ? ControleRapideS : ControleLentS, false);
}

void AHotPointCommerce::ControlerVisite()
{
	const bool bVisite = Lieu->EstEnVisite();
	if (bVisitePrecedente && !bVisite)
	{
		// fin de la recharge : tout repart (règle 9), le rideau se relève si c'est l'heure
		bBoutonDeLaVisite = false;
		bVolDeLaVisite = false;
		bRiposteMenaceTiree = false;
		Braquages.Reset();
		AttaquesVues.Reset();
		VolsVus.Reset();
		for (AHotPointArticle* Article : Articles)
		{
			if (Article)
			{
				Article->ServeurRemplir(Ligne.stock_presentoir);
			}
		}
		if (Enregistreur)
		{
			Enregistreur->ServeurRemettre();
		}
		if (Etat == EHotPointEtatCommerce::FermeApresVol)
		{
			ChangerEtat(EHotPointEtatCommerce::Ferme);
		}
	}
	bVisitePrecedente = bVisite;
}

void AHotPointCommerce::ControlerHoraires(double Maintenant)
{
	float Heure = 12.f;
	const UHotPointHorloge* Horloge = UHotPointHorloge::Get(this);
	const bool bConnue = Horloge && Horloge->Heure(Heure);
	const bool bDansLesHeures = !bConnue || UHotPointHorloge::DansLaPlage(Heure, OuvertDe, OuvertA);
	// une visite commencée fermé garde le commerce fermé jusqu'à la fin de la recharge (règle de la fouille, E14)
	const bool bVisiteFermee = Lieu->EstEnVisite() && !Lieu->EstVisiteOuverte();
	const bool bAffaireEnCours = MenacePar || Braqueur || CibleRiposte.IsValid();

	switch (Etat)
	{
	case EHotPointEtatCommerce::Ferme:
		if (bDansLesHeures && !bVisiteFermee && Employe && Employe->EstVivant())
		{
			ChangerEtat(EHotPointEtatCommerce::Ouvert);
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
		}
		else if (Employe && Employe->EstVivant() && Employe->GetEtat() != EHotPointEtatEmploye::Absent && !bAffaireEnCours)
		{
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::Absent);
		}
		break;
	case EHotPointEtatCommerce::Ouvert:
		if (!bDansLesHeures && !bAffaireEnCours)
		{
			ChangerEtat(EHotPointEtatCommerce::Ferme);
			if (Employe && Employe->EstVivant())
			{
				Employe->ServeurChangerEtat(EHotPointEtatEmploye::Absent);
			}
		}
		break;
	case EHotPointEtatCommerce::FermeApresVol:
		// l'employé reste (caché, mains levées) tant qu'un bandit est dedans, puis s'en va
		if (Employe && Employe->EstPresent() && !bAffaireEnCours && Employe->GetEtat() != EHotPointEtatEmploye::Frappe)
		{
			bool bBanditDedans = false;
			for (const APawn* Perso : PersonnagesDedans())
			{
				bBanditDedans |= HotPointVille::EstBandit(Perso);
			}
			if (!bBanditDedans)
			{
				Employe->ServeurChangerEtat(EHotPointEtatEmploye::Absent);
			}
		}
		break;
	default:
		break;
	}
}

void AHotPointCommerce::ControlerDeuil(double Maintenant)
{
	if (Etat != EHotPointEtatCommerce::FermeDeuil || !Employe)
	{
		return;
	}
	// S9 : le corps est retiré après 180 s ; un proche reprend après fermeture_mort_min_s et la fin de la recharge
	if (Employe->GetEtat() == EHotPointEtatEmploye::Mort && Maintenant - DeuilDepuisS >= CorpsS)
	{
		Employe->ServeurRetirerCorps();
	}
	if (Maintenant - DeuilDepuisS >= Ligne.fermeture_mort_min_s && !Lieu->EstEnVisite())
	{
		++Releves;
		const TArray<FString> Modeles = HotPointVilleTables::Liste(Ligne.modeles);
		const FString Modele = Modeles.IsEmpty() ? FString() : Modeles[HotPointVille::TirageStable(Lieu->GetNomLieu(), Releves + GetTypeHash(NomPoste.ToString()), Modeles.Num())];
		// Réutiliser la tenue de la relève après un déchargement par distance.
		if (Lieu->GetNomLieu() == TEXT("HALLES_B042")) ModeleEmploye = Modele;
		const FTransform Poste = Employe->GetPoste();
		UWorld* Monde = GetWorld();
		FActorSpawnParameters Parametres;
		Parametres.Owner = this;
		Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Parametres.ObjectFlags |= RF_Transient;
		FTransform Sortie;
		const HotPointLieuxGeometrie::FHotPointLieuPose& Pose = Lieu->GetPose();
		if (!HotPointVille::Place(Pose, HotPointLieuxGeometrie::Reperes(Lieu->GetNomLieu()), HotPointVilleTables::MobilierDe(Pose.Ligne.type, Lieu->GetNomLieu(), EstBanque()), TEXT("PORTE_SERVICE"), Sortie))
		{
			Sortie = Poste;
		}
		Employe->Destroy();
		Reveiller();
		Employe = Monde->SpawnActor<AHotPointEmploye>(AHotPointEmploye::StaticClass(), Poste.GetLocation(), Poste.Rotator(), Parametres);
		if (Employe)
		{
			Employe->Initialiser(this, Ligne.gestes, Modele, Poste, Sortie, FName(*TitreDe(Ligne.tenue)));
		}
		DeuilDepuisS = -1.0;
		ChangerEtat(EHotPointEtatCommerce::Ferme);
	}
}

void AHotPointCommerce::CompterBraquage(APawn* Bandit)
{
	// A6, A9 : BRAQUAGE_GERANT (20, violence) une seule fois par bandit et par visite : menace, clé et caisse sont un seul acte
	if (!Bandit || Braquages.Contains(Bandit))
	{
		return;
	}
	Braquages.Add(Bandit);
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Bandit, Employe, Employe ? Employe->GetActorLocation() : GetActorLocation(),
		TEXT("BRAQUAGE_GERANT"));
	if (Enregistreur && Camera && Camera->Filme(Bandit->GetActorLocation(), Bandit))
	{
		Enregistreur->ServeurEnregistrer(Bandit, TEXT("BRAQUAGE_GERANT"), Bandit->GetActorLocation());
	}
}

float AHotPointCommerce::ChanceRiposte(const FHotPointLigneCommerce& L, float BasePct, bool bMefiant, bool bFaute)
{
	// une chance de 0 reste 0, même sur une faute (A6) ; une faute rend la riposte sûre ; la méfiance ajoute ses points
	if (BasePct <= 0.f)
	{
		return 0.f;
	}
	if (bFaute)
	{
		return 100.f;
	}
	return FMath::Clamp(BasePct + (bMefiant ? L.riposte_repete_pts : 0.f), 0.f, 100.f);
}

bool AHotPointCommerce::TirerRiposte(float BasePct, bool bFaute)
{
	return Hasard.FRand() * 100.f < ChanceRiposte(Ligne, BasePct, EstMefiant(), bFaute);
}

void AHotPointCommerce::LancerRiposte(AActor* Cible, double Maintenant)
{
	if (!Employe || !Employe->EstPresent() || !Cible)
	{
		return;
	}
	++NbRipostes;
	APawn* Perso = HotPointActeur::Joueur(Cible);
	// A7 : il tire s'il a une arme et que le bandit a une arme en main ; sinon il frappe s'il le peut ; sinon il appuie sur le bouton
	if (bArme && Perso && HotPointVille::ArmeAFeuEnMain(Perso) && HotPointVille::EstBandit(Perso))
	{
		CibleRiposte = Cible;
		DebutRiposteS = Maintenant;
		ProchainTirS = Maintenant + Ligne.degainer_s;
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::Riposte, Cible);
		MettreAJourVu();
		return;
	}
	if (FVector::Dist2D(Employe->GetActorLocation(), Cible->GetActorLocation()) <= 400.f)
	{
		++NbFrappes;
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::Frappe, Cible);
		// Le coup tombe au bout du trajet annoncé. Contrôler à nouveau la victime à cet instant.
		TWeakObjectPtr<AHotPointCommerce> Moi(this);
		TWeakObjectPtr<AActor> Vise(Cible);
		const float Degats = Ligne.coup_degats;
		const float Portee = Ligne.coup_portee_m;
		const TWeakObjectPtr<AHotPointEmploye> Auteur(Employe);
		if (!UHotPointAnnonceAttaque::Preparer(Employe, TEXT("MELEE"), [Moi, Vise, Auteur, Degats, Portee]()
		{
			AHotPointCommerce* C = Moi.Get();
			if (C && Auteur.IsValid() && C->Employe == Auteur.Get() && Auteur->GetEtat() == EHotPointEtatEmploye::Frappe && Vise.IsValid() && Auteur->GetCible() == Vise.Get())
			{
				C->Employe->ServeurFrapper(Vise.Get(), Degats, Portee);
				C->ServeurBouton(Vise.Get(), NAME_None);
			}
		}))
		{
			ServeurBouton(Cible, NAME_None);
		}
		return;
	}
	// sans arme et hors de portée de main : il ne peut rien, il appuie tout de suite (A9)
	ServeurBouton(Cible, NAME_None);
}

void AHotPointCommerce::FinRiposte()
{
	CibleRiposte.Reset();
	DebutRiposteS = -1.0;
	if (Employe && Employe->EstPresent())
	{
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::Cache);
	}
	ServeurBouton(nullptr, NAME_None);
	MettreAJourVu();
}

void AHotPointCommerce::ControlerRiposte(double Maintenant)
{
	if (!CibleRiposte.IsValid())
	{
		if (DebutRiposteS >= 0.0)
		{
			FinRiposte();
		}
		return;
	}
	AActor* Cible = CibleRiposte.Get();
	const APawn* Perso = HotPointActeur::Joueur(Cible);
	// elle cesse quand la cible tombe, sort de sa vue (après riposte_max_s au plus) ou quand l'employé ne peut plus
	const bool bFini = !Employe || !Employe->EstPresent() || !Perso || HotPointActeur::Neutralise(Perso) || HotPointActeur::ATerre(Perso)
		|| Maintenant - DebutRiposteS > Ligne.riposte_max_s || HotPointVille::EstPolicier(Perso);
	if (bFini)
	{
		FinRiposte();
		return;
	}
	if (Maintenant >= ProchainTirS)
	{
		ProchainTirS = Maintenant + CadenceRiposteS;
		if (Employe->Voit(Cible->GetActorLocation() + FVector(0.f, 0.f, 40.f), 160.f, 40.f, Cible))
		{
			FHotPointLigneArme Pistolet;
			const float Degats = HotPointTablesJeu::TrouverArme(TEXT("PISTOLET"), Pistolet) ? Pistolet.DegatsDe(true) : 12.f;
			Employe->ServeurTirer(Cible, Ligne.precision_pct, Degats);
		}
	}
}

void AHotPointCommerce::Relacher(double Maintenant)
{
	// A9, la règle du bouton : relâché, il appuie menace_alarme_s plus tard (une seule alarme par visite)
	if (!bBoutonDeLaVisite && BoutonAS < 0.0)
	{
		BoutonAS = Maintenant + Ligne.menace_alarme_s;
		AuteurBouton = MenacePar ? static_cast<AActor*>(MenacePar.Get()) : static_cast<AActor*>(Braqueur.Get());
		ActeBouton = NAME_None;
	}
}

void AHotPointCommerce::ServeurBouton(AActor* Auteur, FName Acte)
{
	if (!HasAuthority() || bBoutonDeLaVisite || !Employe || !Employe->EstVivant() || !Lieu)
	{
		return;
	}
	// tenu en joue, il n'appuie pas (A9) ; le bouton attendu est oublié
	if (EmployeEstTenu() && !CibleRiposte.IsValid())
	{
		return;
	}
	bBoutonDeLaVisite = true;
	BoutonAS = -1.0;
	++NbBoutons;
	// le lieu sonne déjà (forçage) : c'est la même alarme, aucun crime de plus (A4, étape 2)
	if (!(Lieu->AlarmeSonne() && !Lieu->EstAlarmeMuette()))
	{
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Alarme, Auteur, Employe, Employe->GetActorLocation(), Acte, 0.f,
			!Lieu->ASonAlarme() || Lieu->GetPose().Ligne.alarme_bouton_muette != 0); // T60 : rien ne sonne, la police est prévenue en silence
	}
	if (Employe->EstPresent() && Employe->GetEtat() != EHotPointEtatEmploye::Riposte && Employe->GetEtat() != EHotPointEtatEmploye::Frappe)
	{
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::Cache);
	}
	UE_LOG(LogHotPointVille, Log, TEXT("Commerce %s : bouton d'alarme (%s)"), *Lieu->GetNomLieu().ToString(), *GetNameSafe(Auteur));
}

void AHotPointCommerce::Temoin(AActor* Bandit, FName Acte, bool bVuParEmploye)
{
	// règle 10 : un vol vu est remarqué tout de suite ; la caméra est un autre témoin (O8) ; personne : rien
	const bool bFilme = Camera && Bandit && Camera->Filme(Bandit->GetActorLocation(), Bandit);
	if (!bVuParEmploye && !bFilme)
	{
		return;
	}
	HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Bandit, Employe, Bandit ? Bandit->GetActorLocation() : GetActorLocation(), Acte);
	if (bFilme && Enregistreur)
	{
		Enregistreur->ServeurEnregistrer(Bandit, Acte, Bandit->GetActorLocation());
	}
}

void AHotPointCommerce::ControlerMenace(double Maintenant)
{
	if (!Employe || (Braqueur && !bBraquageTermine))
	{
		return; // pas de vendeur (créé à l'approche), ou braquage à portée de E : la menace est comprise dedans
	}
	auto Vise = [this](const APawn* Perso) -> bool
	{
		if (!Perso || !HotPointVille::EstBandit(Perso) || !HotPointActeur::EnJoue(Perso) || !EstDansLeCommerce(Perso->GetActorLocation()))
		{
			return false;
		}
		const FVector Poitrine = Employe->GetActorLocation() + FVector(0.f, 0.f, 40.f);
		FVector Oeil;
		FVector Direction;
		if (!HotPointVille::Regard(Perso, Oeil, Direction) || FVector::Dist(Oeil, Poitrine) > Ligne.menace_portee_m * 100.f)
		{
			return false;
		}
		return HotPointVille::AngleVers(Oeil, Direction, Poitrine) <= Ligne.menace_cone_deg
			&& HotPointVille::LigneDeVue(GetWorld(), Oeil, Poitrine, { Perso, Employe.Get() });
	};

	if (MenacePar)
	{
		APawn* Menaceur = HotPointActeur::Joueur(MenacePar);
		const bool bToujoursEnJoue = Menaceur && HotPointVille::EstLibreAPied(Menaceur) && Vise(Menaceur);
		if (bToujoursEnJoue)
		{
			MenaceVueS = Maintenant;
		}
		else if (Maintenant - MenaceVueS > ToleranceMenaceS || !Menaceur || !HotPointVille::EstLibreAPied(Menaceur))
		{
			// relâché : arme baissée, trop loin, sorti, à terre (A9)
			Relacher(Maintenant);
			Reveiller();
			MenacePar = nullptr;
			DebutMenaceS = 0.0;
			bRiposteMenaceTiree = false;
			if (Employe->GetEtat() == EHotPointEtatEmploye::MainsLevees || Employe->GetEtat() == EHotPointEtatEmploye::Remplit)
			{
				Employe->ServeurChangerEtat(EHotPointEtatEmploye::MainsLevees, nullptr);
			}
			return;
		}
		// 6 s tenu : il ouvre le coffre et vide la recette dans le sac du bandit (la « clé » du QG, A9 ; voir la fiche, décision S13)
		// T26 : un voleur craint est obéi plus vite
		const HotPointCarriereTables::FPalierNotoriete* Connu = UHotPointCarriere::PalierDe(MenacePar);
		if (bToujoursEnJoue && !bCleDonnee && Maintenant - DebutMenaceS >= FMath::Max(1.f, Ligne.menace_s + (Connu ? Connu->MenaceS : 0.f)) && Employe->EstPresent())
		{
			bCleDonnee = true;
			HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, MenacePar, Employe, Employe->GetActorLocation(), TEXT("MENACE_EMPLOYE_CLE"));
			if (!Ligne.menace_ouvre.IsNone())
			{
				Remettre(MenacePar, { Ligne.menace_ouvre }, true);
			}
			// T49 : et la clé de ce qu'il n'a pas ouvert lui-même ; il changera la serrure
			const FName Cle = HotPointCles::DuPorteur(TEXT("COMMERCANT"), Lieu->GetPose().Ligne.type, Ligne.menace_ouvre);
			if (UHotPointSac* SacVoleur = Cle.IsNone() ? nullptr : UHotPointSac::De(MenacePar); SacVoleur && SacVoleur->ServeurRecevoirCle(Cle, Lieu->GetNomLieu()))
			{
				if (UHotPointCles* Cles = UHotPointCles::Get(this)) { Cles->ServeurVol(Lieu->GetNomLieu(), Employe); }
			}
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::Remplit, MenacePar);
		}
		return;
	}

	// une nouvelle menace : le premier bandit qui le tient en joue
	for (APawn* Perso : PersonnagesDedans())
	{
		if (!Vise(Perso))
		{
			continue;
		}
		Reveiller();
		MenacePar = Perso;
		DebutMenaceS = Maintenant;
		MenaceVueS = Maintenant;
		bCleDonnee = false;
		BoutonAS = -1.0; // tenu : le bouton attendu ne part pas
		ArmeVueDepuisS = -1.0;
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::MainsLevees, Perso);
		CompterBraquage(Perso);
		// la riposte, tirée une fois au début de la menace (A9) ; une arme vide est une faute
		if (!bRiposteMenaceTiree)
		{
			bRiposteMenaceTiree = true;
			if (TirerRiposte(Ligne.riposte_arme_feu_pct, HotPointVille::ArmeVide(Perso)))
			{
				MenacePar = nullptr;
				LancerRiposte(Perso, Maintenant);
			}
		}
		return;
	}
}

void AHotPointCommerce::ControlerBraquage(double Maintenant)
{
	if (!Braqueur || bBraquageTermine)
	{
		return;
	}
	APawn* Perso = HotPointActeur::Joueur(Braqueur);
	// A6 : la faute du dos tourné (plus de dos_tourne_deg pendant dos_tourne_s) rend la riposte sûre
	FVector Oeil;
	FVector Direction;
	if (Perso && Employe && HotPointVille::Regard(Perso, Oeil, Direction))
	{
		const float Angle = HotPointVille::AngleVers(Oeil, Direction, Employe->GetActorLocation());
		if (Angle > Ligne.dos_tourne_deg)
		{
			if (DosTourneDepuisS < 0.0)
			{
				DosTourneDepuisS = Maintenant;
			}
			else if (Maintenant - DosTourneDepuisS >= Ligne.dos_tourne_s && TirerRiposte(Ligne.riposte_arme_feu_pct, true))
			{
				FinBraquage(false);
				LancerRiposte(Perso, Maintenant);
				return;
			}
		}
		else
		{
			DosTourneDepuisS = -1.0;
		}
	}
	// la fin du remplissage (raccourcie par le tir d'intimidation) : le braquage réussit ici, le maintien du bandit est coupé
	if (Maintenant >= FinBraquageS)
	{
		FinBraquage(true);
	}
}

void AHotPointCommerce::ControlerArmes(double Maintenant)
{
	// A4.1 : une arme à feu en main dans le commerce, sans menace ni braquage : mains levées 6 s, puis il s'enfuit par l'arrière
	if (!Employe || EmployeEstTenu() || CibleRiposte.IsValid() || Etat != EHotPointEtatCommerce::Ouvert)
	{
		return;
	}
	APawn* Arme = nullptr;
	for (APawn* Perso : PersonnagesDedans())
	{
		if (HotPointVille::EstBandit(Perso) && HotPointVille::ArmeAFeuEnMain(Perso) && Employe->Voit(Perso->GetActorLocation(), Ligne.vue_cone_deg, Ligne.vue_portee_m, Perso))
		{
			Arme = Perso;
			break;
		}
	}
	if (Arme)
	{
		DernierArmeDedansS = Maintenant;
	}
	// le retour au calme : mains levées ou en train de remplir sans personne qui le tienne ni arme vue depuis 3 s
	const EHotPointEtatEmploye EtatEmploye = Employe->GetEtat();
	if (!Arme && ArmeVueDepuisS < 0.0 && (EtatEmploye == EHotPointEtatEmploye::MainsLevees || EtatEmploye == EHotPointEtatEmploye::Remplit)
		&& Maintenant - FMath::Max(Employe->GetDebutEtatS(), DernierArmeDedansS) > 3.0)
	{
		Employe->ServeurChangerEtat(bBoutonDeLaVisite ? EHotPointEtatEmploye::Cache : EHotPointEtatEmploye::AuPoste);
	}
	if (Ligne.reaction_arme == TEXT("BOUTON"))
	{
		// le guichetier : mis en joue ou témoin d'une mise en joue, il appuie tout de suite et se cache (TB1 B3 : alarme à 0 s) ; l'arme baissée,
		// il laisse le temps de la ranger, comme le vigile (T60)
		if (!Arme) { ArmeBaisseeDepuisS = -1.0; }
		else if (ArmeBaisseeDepuisS < 0.0) { ArmeBaisseeDepuisS = Maintenant; }
		if (Arme && !bBoutonDeLaVisite && (HotPointActeur::EnJoue(Arme) || Maintenant - ArmeBaisseeDepuisS >= HotPointPisteDonnees::Reglage(TEXT("arme_sommation_s"), 6.f)))
		{
			ServeurBouton(Arme, NAME_None);
		}
		return;
	}
	if (ArmeVueDepuisS < 0.0)
	{
		if (Arme)
		{
			ArmeVueDepuisS = Maintenant;
			ArmeVuePar = Arme;
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::MainsLevees, Arme);
		}
		return;
	}
	if (Maintenant - ArmeVueDepuisS >= Ligne.mains_levees_s)
	{
		ArmeVueDepuisS = -1.0;
		if (Ligne.reaction_arme == TEXT("FUITE"))
		{
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::Fuite);
			ChangerEtat(EHotPointEtatCommerce::FermeFuite);
		}
		else
		{
			Employe->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
		}
	}
	else if (!Arme && ArmeVuePar.IsValid() && !HotPointVille::ArmeAFeuEnMain(HotPointActeur::Joueur(ArmeVuePar.Get())))
	{
		// arme rangée avant la fin : il baisse les mains
		ArmeVueDepuisS = -1.0;
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
	}
}

void AHotPointCommerce::ControlerFuite(double Maintenant)
{
	if (Etat != EHotPointEtatCommerce::FermeFuite)
	{
		return;
	}
	for (const APawn* Perso : PersonnagesDedans())
	{
		if (HotPointVille::EstBandit(Perso) && HotPointVille::ArmeAFeuEnMain(Perso))
		{
			DernierArmeDedansS = Maintenant;
		}
	}
	// il revient fermeture_fuite_s après le départ du dernier bandit armé (S2), si c'est l'heure (sinon le commerce reste fermé)
	if (Maintenant - DernierArmeDedansS >= Ligne.fermeture_fuite_s && Employe && Employe->EstVivant())
	{
		ChangerEtat(EHotPointEtatCommerce::Ferme);
		ControlerHoraires(Maintenant);
	}
}

void AHotPointCommerce::ControlerObjectifs()
{
	// A4.2 : un objectif attaqué sous ses yeux, sans menace : 30 % il frappe, sinon le bouton (CAMBRIOLAGE) ; une fois par voleur
	for (AHotPointObjectif* Objectif : Lieu->GetObjectifs())
	{
		if (!Objectif)
		{
			continue;
		}
		if (Objectif->GetEtat() != EHotPointEtatObjectif::Plein && Lieu->EstEnVisite() && !bVolDeLaVisite)
		{
			// une caisse ou un coffre vidé : le rideau baisse après le vol (S2)
			bVolDeLaVisite = true;
			if (Etat == EHotPointEtatCommerce::Ouvert)
			{
				ChangerEtat(EHotPointEtatCommerce::FermeApresVol);
			}
		}
		APawn* Voleur = Objectif->GetOccupant();
		if (!Voleur || !Employe || AttaquesVues.Contains(Voleur) || EmployeEstTenu() || !HotPointVille::EstBandit(Voleur))
		{
			continue;
		}
		if (!Employe->Voit(Voleur->GetActorLocation(), Ligne.vue_cone_deg, Ligne.vue_portee_m, Voleur))
		{
			continue;
		}
		AttaquesVues.Add(Voleur);
		if (Hasard.FRand() * 100.f < Ligne.riposte_sans_arme_pct && FVector::Dist2D(Employe->GetActorLocation(), Voleur->GetActorLocation()) <= 400.f)
		{
			++NbFrappes;
			LancerRiposte(Voleur, HotPointVille::TempsServeur(GetWorld()));
		}
		else
		{
			ServeurBouton(Voleur, TEXT("CAMBRIOLAGE"));
		}
	}
}

void AHotPointCommerce::Remettre(APawn* Bandit, const TArray<FName>& TypesObjectifs, bool bMarquerVol)
{
	if (!Bandit || !Lieu)
	{
		return;
	}
	int32 Total = 0;
	for (const FName& Type : TypesObjectifs)
	{
		AHotPointObjectif* Objectif = ObjectifDuType(Type);
		if (!Objectif || Objectif->GetEtat() == EHotPointEtatObjectif::Vide || Objectif->GetOccupant())
		{
			continue;
		}
		const TArray<FHotPointObjetTire> Contenu = Objectif->GetEtat() == EHotPointEtatObjectif::Entame
			? Objectif->GetReste()
			: TirerButin(Lieu->GetPose().Ligne.type, Type, Lieu->EstEnVisite() ? Lieu->EstVisiteOuverte() : Lieu->EstOuvertFouille(), Hasard, Bandit);
		TArray<FHotPointObjetTire> Reste;
		HotPointVille::Remettre(Bandit, Contenu, Reste);
		Objectif->Vider(Reste);
		Total += ValeurPiecesFouille(Contenu) - ValeurPiecesFouille(Reste);
	}
	if (Total > 0)
	{
		// le butin compte pour la chaleur (BUTIN_PAR_100_PIECES) ; l'enregistreur le filme
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Bandit, Employe, Bandit->GetActorLocation(), TEXT("BRAQUAGE_GERANT_REUSSI"), static_cast<float>(Total));
	}
	if (bMarquerVol)
	{
		bVolDeLaVisite = true;
		MefianceJusquaS = HotPointVille::TempsServeur(GetWorld()) + Ligne.mefiance_s;
		// la recharge du lieu part de la remise (comme une fouille finie) : une alarme muette sans auteur ouvre la visite
		if (!Lieu->EstEnVisite())
		{
			HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::Alarme, nullptr, Employe, Employe ? Employe->GetActorLocation() : GetActorLocation(), TEXT("CAMBRIOLAGE_DISCRET"));
		}
	}
}

void AHotPointCommerce::FinBraquage(bool bReussi)
{
	if (!Braqueur || bBraquageTermine)
	{
		return;
	}
	bBraquageTermine = true;
	APawn* Bandit = Braqueur;
	if (bReussi)
	{
		// A6 : il remet le contenu des objectifs « braquage_ouvre » du type de lieu (fouille, E19 ; même butin que forcé, Q7 = A)
		FHotPointLigneTypeLieu TypeLieu;
		TArray<FName> Ouvre;
		if (HotPointTablesLieux::TrouverTypeLieu(Lieu->GetPose().Ligne.type, TypeLieu))
		{
			Ouvre = HotPointTablesLieux::Liste(TypeLieu.braquage_ouvre);
		}
		if (Ouvre.IsEmpty())
		{
			Ouvre.Add(NomCaisse);
		}
		// à la banque : la caisse de ce guichet seulement (le type CAISSE de l'objectif le plus proche)
		Remettre(Bandit, Ouvre, true);
	}
	Reveiller();
	Braqueur = nullptr;
	FinBraquageS = 0.0;
	if (APawn* Perso = HotPointActeur::Joueur(Bandit))
	{
		if (HotPointActeur::CibleTenue(Perso) == Employe)
		{
			HotPointActeur::CouperMaintien(Perso);
		}
	}
	if (Employe && Employe->EstPresent())
	{
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::MainsLevees, Bandit);
	}
	// relâché à la fin (réussi ou arrêté) : il appuie 3 s plus tard (A6, A9)
	BoutonAS = -1.0;
	if (!bBoutonDeLaVisite)
	{
		BoutonAS = HotPointVille::TempsServeur(GetWorld()) + Ligne.menace_alarme_s;
		AuteurBouton = Bandit;
		ActeBouton = NAME_None;
	}
}

// =====================================================================================================================
// La touche E sur l'employé (A6 : braquer)
// =====================================================================================================================

FHotPointInfoInteraction AHotPointCommerce::InfoSurEmploye(const AHotPointEmploye* InEmploye, const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Acteur || InEmploye != Employe || !Employe || !Employe->EstPresent() || !HotPointVille::EstBandit(Acteur))
	{
		return Info;
	}
	// une arme en main (le couteau compte à portée de E) ; un seul braqueur à la fois
	if (HotPointVille::ArmeEnMain(Acteur).IsNone() || (Braqueur && Braqueur != Acteur) || CibleRiposte.IsValid())
	{
		return Info;
	}
	if (FVector::Dist(Acteur->GetActorLocation(), Employe->GetActorLocation()) > Ligne.portee_e_m * 100.f)
	{
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(FString::Printf(TEXT("E — Braquer (%s s)"), *HotPointVille::TexteDuree(Ligne.braquage_s)));
	Info.DureeMaintienS = (Braqueur == Acteur) ? static_cast<float>(FMath::Max(0.1, FinBraquageS - DebutBraquageS)) : Ligne.braquage_s;
	return Info;
}

void AHotPointCommerce::DebutMaintienEmploye(AHotPointEmploye* InEmploye, APawn* Acteur)
{
	if (!HasAuthority() || InEmploye != Employe || !Acteur || Braqueur || !InfoSurEmploye(InEmploye, Acteur).bDisponible)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	Reveiller();
	Braqueur = Acteur;
	DebutBraquageS = Maintenant;
	FinBraquageS = Maintenant + Ligne.braquage_s;
	bBraquageTermine = false;
	bIntimidationPrise = false;
	DosTourneDepuisS = -1.0;
	BoutonAS = -1.0;
	ArmeVueDepuisS = -1.0;
	// la menace en cours se fond dans le braquage (un seul acte)
	if (MenacePar == Acteur)
	{
		MenacePar = nullptr;
	}
	Employe->ServeurChangerEtat(EHotPointEtatEmploye::Remplit, Acteur);
	CompterBraquage(Acteur);
	// A6 : la riposte, tirée une fois au début ; arme à feu ou couteau ; une arme vide est une faute
	if (!bRiposteBraquageTiree)
	{
		bRiposteBraquageTiree = true;
		const bool bFeu = HotPointVille::ArmeAFeuEnMain(Acteur);
		if (TirerRiposte(bFeu ? Ligne.riposte_arme_feu_pct : Ligne.riposte_couteau_pct, HotPointVille::ArmeVide(Acteur)))
		{
			FinBraquage(false);
			LancerRiposte(Acteur, Maintenant);
		}
	}
	Controler();
}

void AHotPointCommerce::InteragirEmploye(AHotPointEmploye* InEmploye, APawn* Acteur)
{
	// la fin du maintien (20 s) : le braquage réussit (si le contrôle ne l'a pas déjà conclu)
	if (HasAuthority() && Braqueur == Acteur && !bBraquageTermine)
	{
		FinBraquage(true);
	}
}

void AHotPointCommerce::FinMaintienEmploye(AHotPointEmploye* InEmploye, APawn* Acteur, bool bTermine)
{
	// relâché avant la fin : rien n'est remis (A6) ; il appuie 3 s plus tard
	if (HasAuthority() && Braqueur == Acteur && !bBraquageTermine && !bTermine)
	{
		FinBraquage(false);
	}
	bRiposteBraquageTiree = false;
}

void AHotPointCommerce::EmployeTouche(AHotPointEmploye* InEmploye, AActor* Auteur)
{
	// A7 : touché sans mourir : la menace est rompue ; il riposte selon les chances, sinon il appuie tout de suite puis fuit
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	Reveiller();
	MenacePar = nullptr;
	if (Braqueur && !bBraquageTermine)
	{
		FinBraquage(false);
	}
	BoutonAS = -1.0;
	if (CibleRiposte.IsValid() || !HotPointVille::EstBandit(Auteur))
	{
		return;
	}
	if (TirerRiposte(Ligne.riposte_arme_feu_pct, false))
	{
		LancerRiposte(Auteur, Maintenant);
		return;
	}
	ServeurBouton(Auteur, NAME_None);
	if (Employe && Employe->EstPresent() && Ligne.reaction_arme == TEXT("FUITE"))
	{
		Employe->ServeurChangerEtat(EHotPointEtatEmploye::Fuite);
		DernierArmeDedansS = Maintenant;
		ChangerEtat(EHotPointEtatCommerce::FermeFuite);
	}
}

void AHotPointCommerce::EmployeMort(AHotPointEmploye* InEmploye, AActor* Auteur)
{
	// A7, S9 : GERANT_TUE (20, violence) ; plus d'appel ; méfiance ; scène de crime (S4) ; le commerce ferme pour deuil
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	Reveiller();
	MenacePar = nullptr;
	if (Braqueur && !bBraquageTermine)
	{
		FinBraquage(false);
	}
	BoutonAS = -1.0;
	CibleRiposte.Reset();
	DebutRiposteS = -1.0;
	if (Auteur)
	{
		HotPointVille::DiffuserCrime(this, EHotPointTypeCrime::ButinPorte, Auteur, InEmploye, InEmploye->GetActorLocation(), TEXT("GERANT_TUE"));
		if (Enregistreur && Camera && Camera->Filme(Auteur->GetActorLocation(), Auteur))
		{
			Enregistreur->ServeurEnregistrer(Auteur, TEXT("GERANT_TUE"), Auteur->GetActorLocation());
		}
	}
	if (UHotPointIndices* Indices = UHotPointIndices::Get(this))
	{
		Indices->SignalerMort(InEmploye, Auteur, InEmploye->GetActorLocation(), InEmploye->GetActorRotation().Yaw, TEXT("commerçant"));
	}
	MefianceJusquaS = Maintenant + Ligne.mefiance_s;
	DeuilDepuisS = Maintenant;
	ChangerEtat(EHotPointEtatCommerce::FermeDeuil);
}

void AHotPointCommerce::SurCrime(const FHotPointCrime& Crime)
{
	// A6 : un tir du braqueur qui ne touche personne divise par deux le temps restant, une fois ; il relâche aussi l'employé
	if (Crime.Type != EHotPointTypeCrime::Tir || Crime.Victime)
	{
		return;
	}
	const double Maintenant = HotPointVille::TempsServeur(GetWorld());
	if (Braqueur && Crime.Auteur == Braqueur && !bBraquageTermine && !bIntimidationPrise)
	{
		bIntimidationPrise = true;
		Reveiller();
		FinBraquageS = Maintenant + (FinBraquageS - Maintenant) * Ligne.tir_intimidation;
		Controler();
	}
	else if (MenacePar && Crime.Auteur == MenacePar)
	{
		// la menace : un tir relâche (bouton 3 s plus tard)
		Relacher(Maintenant);
		Reveiller();
		MenacePar = nullptr;
	}
}

// =====================================================================================================================
// Les présentoirs (A1, A2, A3)
// =====================================================================================================================

FHotPointInfoInteraction AHotPointCommerce::InfoArticle(const AHotPointArticle* Article, const APawn* Acteur) const
{
	FHotPointInfoInteraction Info;
	if (!Article || !Acteur || Etat != EHotPointEtatCommerce::Ouvert || Article->GetStock() <= 0)
	{
		return Info;
	}
	FHotPointLigneNourriture Aliment;
	if (!HotPointVilleTables::TrouverNourriture(Article->GetAliment(), Aliment))
	{
		return Info;
	}
	const bool bPolicier = HotPointVille::EstPolicier(Acteur);
	const bool bServi = Employe && (Employe->GetEtat() == EHotPointEtatEmploye::AuPoste || Employe->GetEtat() == EHotPointEtatEmploye::Encaisse);
	const FString Nom = Article->GetAliment().ToString().ToLower();
	const FString Prix = bPolicier ? FString(TEXT("offert")) : FString::Printf(TEXT("%d $"), Aliment.prix);
	FString Lignes;
	if (bServi)
	{
		Lignes = FString::Printf(TEXT("E — %s : %s (+%d, %s)"), Aliment.sur_place ? TEXT("Manger sur place") : TEXT("Acheter"), *Nom, FMath::RoundToInt(Aliment.soin), *Prix);
	}
	if (!bPolicier)
	{
		Lignes += FString::Printf(TEXT("%sMaj + E — Voler (%s s)"), Lignes.IsEmpty() ? TEXT("") : TEXT("\n"), *HotPointVille::TexteDuree(Ligne.etalage_s));
	}
	if (Lignes.IsEmpty())
	{
		return Info;
	}
	Info.bDisponible = true;
	Info.Message = FText::FromString(Lignes);
	const bool bVol = !bPolicier && HotPointActeur::ForcageDemande(Acteur);
	if (Article->GetVoleur() == Acteur)
	{
		Info.DureeMaintienS = bVol ? Ligne.etalage_s : Aliment.duree_manger_s;
	}
	else if (bVol)
	{
		Info.DureeMaintienS = Ligne.etalage_s;
	}
	else if (!bServi)
	{
		Info.bDisponible = false; // pas servi : seulement le vol
	}
	else
	{
		Info.DureeMaintienS = Aliment.sur_place ? Aliment.duree_manger_s : 0.f;
	}
	return Info;
}

void AHotPointCommerce::ServeurAcheter(AHotPointArticle* Article, APawn* Acteur)
{
	FHotPointLigneNourriture Aliment;
	if (!HasAuthority() || !Article || !Acteur || !EstOuvert() || !Employe || !HotPointVilleTables::TrouverNourriture(Article->GetAliment(), Aliment))
	{
		return;
	}
	const bool bServi = Employe->GetEtat() == EHotPointEtatEmploye::AuPoste || Employe->GetEtat() == EHotPointEtatEmploye::Encaisse;
	if (!bServi || Article->GetStock() <= 0 || Aliment.sur_place)
	{
		return;
	}
	const FName Objet = Aliment.taille == TEXT("MOYEN") ? FName(TEXT("NOURRITURE_MOYEN")) : FName(TEXT("NOURRITURE_PETIT"));
	// refus sans débit : pas assez d'argent, sac plein (A1)
	if (!HotPointVille::EstPolicier(Acteur) && HotPointVille::Argent(Acteur) < Aliment.prix)
	{
		UE_LOG(LogHotPointVille, Log, TEXT("Achat refusé (argent) : %s"), *Acteur->GetName());
		return;
	}
	const int32 Avant = HotPointVille::Combien(Acteur, Objet);
	if (HotPointVille::DonnerObjet(Acteur, Objet, 1) > 0 || HotPointVille::Combien(Acteur, Objet) <= Avant)
	{
		UE_LOG(LogHotPointVille, Log, TEXT("Achat refusé (sac plein) : %s"), *Acteur->GetName());
		return;
	}
	if (!HotPointVille::Payer(Acteur, Aliment.prix))
	{
		HotPointVille::RetirerObjet(Acteur, Objet, 1);
		return;
	}
	Article->ServeurPrendre();
	Employe->ServeurChangerEtat(EHotPointEtatEmploye::Encaisse, Acteur);
	TWeakObjectPtr<AHotPointEmploye> E(Employe);
	FTimerHandle Poignee;
	GetWorldTimerManager().SetTimer(Poignee, FTimerDelegate::CreateLambda([E]()
	{
		if (E.IsValid() && E->GetEtat() == EHotPointEtatEmploye::Encaisse)
		{
			E->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
		}
	}), 1.5f, false);
	const FVector Comptoir = Employe->GetActorLocation();
	HotPointSons::JouerPourTous(this, TEXT("CAISSE_ENREGISTREUSE"), TEXT("BIP"), Acteur, &Comptoir);
	HotPointSons::JouerPourTous(Article, TEXT("ALIMENT"), TEXT("PRENDRE"), Acteur);
}

void AHotPointCommerce::ServeurClientAuComptoir(AActor* Client, float DureeS)
{
	// le client demande (1,5 s), l'employé encaisse (la moitié du temps du client, 2 à 5 s) puis revient à son poste ; jamais pendant
	// une menace, un braquage, une fuite (repère : les clients des supérettes de GTA V, qui rendent un lieu vivant sans rien bloquer)
	if (!HasAuthority() || !Client || !Employe || Etat != EHotPointEtatCommerce::Ouvert)
	{
		return;
	}
	const float EncaisseS = FMath::Clamp(DureeS * 0.5f, 2.f, 5.f);
	TWeakObjectPtr<AHotPointCommerce> Moi(this);
	TWeakObjectPtr<AActor> ClientFaible(Client);
	FTimerHandle Poignee;
	GetWorldTimerManager().SetTimer(Poignee, FTimerDelegate::CreateLambda([Moi, ClientFaible, EncaisseS]()
	{
		AHotPointCommerce* C = Moi.Get();
		AHotPointEmploye* E = C ? C->Employe.Get() : nullptr;
		if (!E || !ClientFaible.IsValid() || C->Etat != EHotPointEtatCommerce::Ouvert || C->MenacePar || C->Braqueur
			|| E->GetEtat() != EHotPointEtatEmploye::AuPoste)
		{
			return;
		}
		E->ServeurChangerEtat(EHotPointEtatEmploye::Encaisse, ClientFaible.Get());
		const FVector Comptoir = E->GetActorLocation();
		HotPointSons::JouerPourTous(C, TEXT("CAISSE_ENREGISTREUSE"), TEXT("BIP"), ClientFaible.Get(), &Comptoir);
		TWeakObjectPtr<AHotPointEmploye> EFaible(E);
		FTimerHandle Retour;
		C->GetWorldTimerManager().SetTimer(Retour, FTimerDelegate::CreateLambda([EFaible]()
		{
			if (EFaible.IsValid() && EFaible->GetEtat() == EHotPointEtatEmploye::Encaisse)
			{
				EFaible->ServeurChangerEtat(EHotPointEtatEmploye::AuPoste);
			}
		}), EncaisseS, false);
	}), 1.5f, false);
}

void AHotPointCommerce::ServeurManger(AHotPointArticle* Article, APawn* Acteur)
{
	// A2 : le repas mangé sur place (1,6 s) : payé puis soigné (+50, plafonné) ; la santé passe par le composant de S5
	FHotPointLigneNourriture Aliment;
	if (!HasAuthority() || !Article || !Acteur || !EstOuvert() || !HotPointVilleTables::TrouverNourriture(Article->GetAliment(), Aliment) || !Aliment.sur_place)
	{
		return;
	}
	if (!HotPointVille::Payer(Acteur, Aliment.prix))
	{
		return;
	}
	if (UHotPointSante* Sante = Acteur->FindComponentByClass<UHotPointSante>())
	{
		if (!Sante->EstATerre())
		{
			Sante->ServeurRemettreDebout(FMath::Min(Sante->GetSanteMax(), Sante->GetSante() + Aliment.soin), nullptr, false);
		}
	}
	Article->ServeurPrendre();
	HotPointSons::JouerPourTous(Article, TEXT("MANGER"), TEXT("BOUCHEE"), Acteur);
}

bool AHotPointCommerce::ServeurDebutVol(AHotPointArticle* Article, APawn* Acteur)
{
	if (!HasAuthority() || !Article || !Acteur || !EstOuvert() || Article->GetStock() <= 0 || HotPointVille::EstPolicier(Acteur))
	{
		return false;
	}
	// A3 : s'il voit la prise, 49 % des fois il intervient (frappe, la prise est coupée) ; sinon il appelle (à la fin du vol)
	const bool bVu = Employe && Employe->EstPresent() && !EmployeEstTenu()
		&& Employe->Voit(Acteur->GetActorLocation() + FVector(0.f, 0.f, 40.f), Ligne.vue_cone_deg, Ligne.vue_portee_m, Acteur);
	VolsVus.Add(Article, bVu);
	if (bVu && Hasard.FRand() * 100.f < Ligne.riposte_etalage_pct)
	{
		LancerRiposte(Acteur, HotPointVille::TempsServeur(GetWorld()));
	}
	return true;
}

void AHotPointCommerce::ServeurFinVol(AHotPointArticle* Article, APawn* Acteur, bool bTermine)
{
	const bool* Vu = VolsVus.Find(Article);
	const bool bVu = Vu && *Vu;
	VolsVus.Remove(Article);
	if (!HasAuthority() || !bTermine || !Article || !Acteur || Article->GetStock() <= 0)
	{
		return;
	}
	FHotPointLigneNourriture Aliment;
	if (!HotPointVilleTables::TrouverNourriture(Article->GetAliment(), Aliment))
	{
		return;
	}
	const FName Objet = Aliment.taille == TEXT("MOYEN") ? FName(TEXT("NOURRITURE_MOYEN")) : FName(TEXT("NOURRITURE_PETIT"));
	if (HotPointVille::DonnerObjet(Acteur, Objet, 1) > 0)
	{
		return; // sac plein : rien n'est pris
	}
	Article->ServeurPrendre();
	HotPointSons::JouerPourTous(Article, TEXT("ETALAGE"), TEXT("PRENDRE"), Acteur);
	// remarqué s'il a été vu (le gérant ou la caméra) : VOL_ETALAGE (2), recherché ; en douce sans témoin : rien (GD §6)
	Temoin(Acteur, TEXT("VOL_ETALAGE"), bVu);
}
