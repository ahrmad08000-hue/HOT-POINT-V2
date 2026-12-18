#include "Pieges/HotPointSuperette.h"

#include "HotPoint.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Core/HotPointEtatJoueur.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Partie/HotPointPartie.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointTouches.h"
#include "Sac/HotPointSac.h"
#include "UI/HotPointMenusPack.h"
#include "Ville/Commerces/HotPointCommerce.h"
#include "Ville/Commerces/HotPointCommerceObjets.h"
#include "Ville/Commerces/HotPointVilleOutils.h"

namespace
{
	UMaterialInterface* MatiereBoutique(const TCHAR* Nom)
	{
		return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/VilleNeuve/Materiaux/MI_VN_%s.MI_VN_%s"), Nom, Nom));
	}

	UStaticMeshComponent* PieceBoutique(AActor& A, const FString& Nom, FVector Centre, FVector Taille,
		UMaterialInterface* Matiere, bool bBloque = false, USceneComponent* Parent = nullptr)
	{
		auto* C = A.CreateDefaultSubobject<UStaticMeshComponent>(FName(*Nom));
		C->SetupAttachment(Parent ? Parent : A.GetRootComponent());
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		C->SetMaterial(0, Matiere);
		C->SetRelativeLocation(Centre);
		C->SetRelativeScale3D(Taille / 100.);
		C->SetCollisionProfileName(bBloque ? TEXT("BlockAll") : TEXT("NoCollision"));
		return C;
	}
}

AHotPointCapteurMagasin::AHotPointCapteurMagasin()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	Boitier = PieceBoutique(*this, TEXT("Contact"), FVector::ZeroVector, FVector(9,33,12), MatiereBoutique(TEXT("Blanc")));
	Voyant = PieceBoutique(*this, TEXT("Voyant"), FVector(6,0,-1), FVector(4,6,4), MatiereBoutique(TEXT("Feu_Rouge")));
}

void AHotPointCapteurMagasin::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Le boîtier de la caméra est déjà posé par le commerce.
	Boitier->SetVisibility(Dispositif == TEXT("CONTACT_PORTE"));
	Voyant->SetVisibility(GetEtat() != EHotPointEtatPiege::Coupe);
}

AHotPointSuperette::AHotPointSuperette()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = .1f;
	SetNetCullDistanceSquared(FMath::Square(15000.f));
	SetNetUpdateFrequency(4.f);
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Sol"));
	auto* Blanc = MatiereBoutique(TEXT("Blanc"));
	auto* Creme = MatiereBoutique(TEXT("Creme"));
	auto* Fonce = MatiereBoutique(TEXT("Metal_Fonce"));
	auto* Orange = MatiereBoutique(TEXT("Orange"));
	auto* Vert = MatiereBoutique(TEXT("Toile_Verte"));
	auto* Lumiere = MatiereBoutique(TEXT("Phare_Blanc"));
	auto* Vitre = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/MultiplayerFPSKIT/Demo/Materials/M_Glass.M_Glass"));
	auto Bloc = [this](const TCHAR* Nom, FVector Pos, FVector Taille, UMaterialInterface* Mat, bool Solide = false)
	{
		return PieceBoutique(*this, Nom, Pos, Taille, Mat, Solide);
	};
	auto Texte = [this](const TCHAR* Nom, const TCHAR* Mot, FVector Pos, float Taille, float Lacet = 0)
	{
		auto* C = CreateDefaultSubobject<UTextRenderComponent>(FName(Nom));
		C->SetupAttachment(RootComponent);
		C->SetRelativeLocationAndRotation(Pos, FRotator(0,Lacet,0));
		C->SetHorizontalAlignment(EHTA_Center);
		C->SetVerticalAlignment(EVRTA_TextCenter);
		C->SetWorldSize(Taille);
		C->SetText(FText::FromString(Mot));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
	};
	Bloc(TEXT("Carrelage"), {0,0,-6}, {800,1200,16}, MatiereBoutique(TEXT("Dalle_Grise")), true);
	Bloc(TEXT("Plafond"), {0,0,343}, {800,1200,16}, Creme, true);
	// Habillage entre le toit de la boutique et l'étage de la Ville Neuve à 4,50 m.
	Bloc(TEXT("AttiqueAvant"), {390,0,410}, {18,1200,82}, Creme, true);
	Bloc(TEXT("AttiqueArriere"), {-390,0,410}, {18,1200,82}, Creme, true);
	Bloc(TEXT("Rive"), {0,0,363}, {818,1218,24}, Fonce, true);
	Bloc(TEXT("FondGauche"), {-392,-529,168}, {16,142,336}, Creme, true);
	Bloc(TEXT("FondDroit"), {-392,151,168}, {16,898,336}, Creme, true);
	Bloc(TEXT("LinteauService"), {-392,-378,287}, {16,160,98}, Vert, true);
	Texte(TEXT("Sortie"), TEXT("SORTIE"), {-382,-378,274}, 26);
	Bloc(TEXT("Bandeau"), {400,0,303}, {28,1200,106}, Vert, true);
	Bloc(TEXT("Filet"), {417,0,352}, {8,1210,10}, Orange);
	Bloc(TEXT("Marquise"), {446,0,250}, {118,1220,12}, Blanc, true);
	Bloc(TEXT("Nez"), {505,0,244}, {10,1220,18}, Orange);
	Texte(TEXT("Enseigne"), TEXT("M A R C H É   S O L E I L"), {417,0,303}, 69);
	for (int32 S : {-1,1})
	{
		const FString Cote = S < 0 ? TEXT("Gauche") : TEXT("Droit");
		auto Piece = [&](const TCHAR* Nom, FVector Pos, FVector Taille, UMaterialInterface* Mat, bool Solide = false)
		{
			Pos.Y *= S;
			return PieceBoutique(*this, FString(Nom) + Cote, Pos, Taille, Mat, Solide);
		};
		Piece(TEXT("Mur"), {0,592,168}, {800,16,336}, Creme, true);
		Piece(TEXT("Socle"), {0,601,30}, {800,4,60}, Vert);
		Piece(TEXT("Coin"), {391,558,125}, {18,84,250}, Creme, true);
		Piece(TEXT("Montant"), {395,97,125}, {14,14,250}, Fonce, true);
		Piece(TEXT("Allege"), {393,310,25}, {14,414,50}, Vert, true);
		Piece(TEXT("Vitrine"), {393,310,147}, {4,414,194}, Vitre, true)->SetCastShadow(false);
		Piece(TEXT("Traverse"), {394,310,150}, {9,7,200}, Fonce);
		Piece(TEXT("Frise"), {398,310,101}, {4,414,8}, Orange);
		Piece(TEXT("Appui"), {398,310,50}, {20,414,7}, Blanc);
		Piece(TEXT("Rampe"), {30,270,330}, {510,16,7}, Lumiere);
		auto* Source = CreateDefaultSubobject<UPointLightComponent>(FName(*(TEXT("Eclairage") + Cote)));
		Source->SetupAttachment(RootComponent);
		Source->SetRelativeLocation(FVector(0,270*S,290));
		Source->SetMobility(EComponentMobility::Movable);
		Source->SetCastShadows(false);
		Source->SetIntensity(1650);
		Source->SetAttenuationRadius(560);
		Source->SetLightColor(FLinearColor(1.f,.9f,.76f));
	}
	Bloc(TEXT("Plaque"), {410,144,157}, {5,78,42}, Fonce);
	Texte(TEXT("Niveau"), TEXT("VIGIE 24\nN1"), {414,144,157}, 15);
	Bloc(TEXT("Coffret"), {-410,115,137}, {22,60,78}, Fonce, true);
	Bloc(TEXT("Capot"), {-422,115,137}, {4,54,70}, Blanc);
	Bloc(TEXT("Fusible"), {-426,115,137}, {5,18,29}, Orange);
	Texte(TEXT("Courant"), TEXT("COURANT"), {-425,115,188}, 16, 180);
	Porte = Bloc(TEXT("Coulissant"), {402,0,121}, {6,180,242}, Vitre, true);
	Porte->SetMobility(EComponentMobility::Movable);
	Porte->SetCastShadow(false);
	// Dimensions locales du vantail, qui entraîne sa poignée et ses traverses.
	PieceBoutique(*this, TEXT("Poignee"), {120,39,0}, {180,2,24}, Fonce, false, Porte);
	PieceBoutique(*this, TEXT("BandePorte"), {0,0,-7}, {120,100,4}, Orange, false, Porte);
	PieceBoutique(*this, TEXT("BasPorte"), {0,0,-47}, {125,100,6}, Fonce, false, Porte);
}

void AHotPointSuperette::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHotPointSuperette, Commerce);
	DOREPLIFETIME(AHotPointSuperette, Seuil);
	DOREPLIFETIME(AHotPointSuperette, ObjectifCamera);
	DOREPLIFETIME(AHotPointSuperette, bOuverte);
}

void AHotPointSuperette::BeginPlay()
{
	Super::BeginPlay();
	PlacerPorte();
	SetActorTickEnabled(HasAuthority());
	if (auto* S = UHotPointPieges::Get(this); HasAuthority() && S)
	{
		Abonnement = S->OnAlerteLieu.AddUObject(this, &AHotPointSuperette::SurAlerte);
	}
}

void AHotPointSuperette::EndPlay(const EEndPlayReason::Type Raison)
{
	if (auto* S = UHotPointPieges::Get(this)) { S->OnAlerteLieu.Remove(Abonnement); }
	Super::EndPlay(Raison);
}

AHotPointSuperette* AHotPointSuperette::De(const AHotPointLieu* Lieu)
{
	if (Lieu && Lieu->GetPose().Ligne.type == TEXT("SUPERETTE"))
	{
		for (TActorIterator<AHotPointSuperette> It(Lieu->GetWorld()); It; ++It)
		{
			if (It->CodeLieu == Lieu->GetNomLieu()) { return *It; }
		}
	}
	return nullptr;
}

void AHotPointSuperette::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority()) { return; }
	if (!Commerce)
	{
		for (TActorIterator<AHotPointCommerce> It(GetWorld()); It; ++It)
		{
			if (!It->GetLieu() || It->GetLieu()->GetNomLieu() != CodeLieu || !It->GetCamera()) { continue; }
			Commerce = *It;
			auto Creer = [&](TSubclassOf<AHotPointCapteurMagasin> Classe, FName Nom, FTransform Pose)
			{
				auto* C = GetWorld()->SpawnActorDeferred<AHotPointCapteurMagasin>(Classe, Pose, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (C)
				{
					C->Dispositif = Nom;
					C->Lieu = CodeLieu;
					C->NomLieu = Commerce->GetLieu()->GetPose().Ligne.nom_affiche;
					C->FinishSpawning(Pose);
				}
				return C;
			};
			Seuil = Creer(Contact, TEXT("CONTACT_PORTE"), FTransform(FVector(411,0,237)) * GetActorTransform());
			ObjectifCamera = Creer(Camera, TEXT("CAMERA_FIXE"), FTransform(FVector(16,0,-6)) * Commerce->GetCamera()->GetActorTransform());
			UE_LOG(LogHotPoint, Display, TEXT("04.5 %s : contact %d camera %d points %d"), *CodeLieu.ToString(),
				Seuil != nullptr, ObjectifCamera != nullptr, Commerce->GetLieu()->GetObjectifs().Num());
			ForceNetUpdate();
			break;
		}
		return;
	}
	if (!bOuverte || GetWorld()->GetTimeSeconds() < RefermerA) { return; }
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* P = It->Get() ? It->Get()->GetPawn() : nullptr;
		if (P && FVector::Dist(P->GetActorLocation(), GetActorTransform().TransformPosition({400,0,100})) < 180) { return; }
	}
	bOuverte = false;
	PlacerPorte();
	ForceNetUpdate();
}

void AHotPointSuperette::PlacerPorte()
{
	Porte->SetRelativeLocation(FVector(402,bOuverte ? -183 : 0,121));
}

void AHotPointSuperette::Ouvrir()
{
	if (!HasAuthority()) { return; }
	RefermerA = GetWorld()->GetTimeSeconds() + 5;
	bOuverte = true;
	PlacerPorte();
	ForceNetUpdate();
}

void AHotPointSuperette::SurAlerte(const FHotPointAlerteLieu& Alerte)
{
	if (Alerte.Lieu == CodeLieu && Commerce && Commerce->GetLieu())
	{
		Commerce->GetLieu()->DemarrerAlarmeLieu(Alerte.bMuette);
	}
}

void AHotPointSuperette::Filmer(APawn* Auteur)
{
	if (!HasAuthority() || !Auteur || !ObjectifCamera || ObjectifCamera->GetEtat() != EHotPointEtatPiege::Actif || !Commerce || !Commerce->GetCamera()
		|| !Commerce->GetCamera()->Filme(Auteur->GetActorLocation() + FVector(0,0,40), Auteur)) { return; }
	const auto* Aspect = UHotPointApparenceEtat::De(Auteur);
	const FName Tenue = Aspect ? Aspect->GetApparence().Tenue : NAME_None;
	FHotPointLigneTenue Ligne;
	FString Description;
	if (!Tenue.IsNone() && HotPointPersonnages::TrouverTenue(Tenue, Ligne)
		&& !Ligne.etiquettes.Contains(TEXT("cagoule")) && !Ligne.etiquettes.Contains(TEXT("masque")))
	{
		Description = Ligne.etiquettes.Replace(TEXT("|"), TEXT(" "));
	}
	ObjectifCamera->ServeurDeclencher(Auteur->GetPlayerState(), false, Description);
}

UHotPointActionMagasin::UHotPointActionMagasin()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

UHotPointActionMagasin::FChoix UHotPointActionMagasin::Choisir(AHotPointJoueurFPS* J, bool bForce) const
{
	FChoix R;
	if (!J || !J->PeutUtiliserFPS() || !UHotPointPieges::Get(this)) { return R; }
	const bool bBandit = HotPointVille::EquipeDe(J) == EHotPointEquipe::Bandit;
	const FVector Oeil = J->GetPawnViewLocation();
	const FVector Vue = J->GetViewRotation().Vector();
	for (TActorIterator<AHotPointSuperette> It(GetWorld()); It; ++It)
	{
		auto* M = *It;
		auto* C = M->Commerce.Get();
		if (!C || !C->GetLieu() || !C->GetLieu()->EstPoseConnue() || FVector::DistSquared(Oeil,M->GetActorLocation()) > 1.e6) { continue; }
		R.Magasin = M;
		const FTransform Pose = M->GetActorTransform();
		const FVector Local = Pose.InverseTransformPosition(Oeil);
		const float Portee = C->GetLigne().portee_e_m * 100;
		auto Vise = [&](FVector But, const AActor* Ignore, double Cos = .82)
		{
			return FVector::DistSquared(Oeil,But) <= FMath::Square(Portee)
				&& FVector::DotProduct(Vue,(But-Oeil).GetSafeNormal()) >= Cos
				&& HotPointVille::LigneDeVue(GetWorld(),Oeil,But,{J,Ignore});
		};
		auto* Lieu = C->GetLieu();
		const bool bDedans = HotPointLieuxGeometrie::EstDansPose(Lieu->GetPose(), J->GetActorLocation());
		if (!M->bOuverte && FMath::Abs(Local.Y) < 160 && Vise(Pose.TransformPosition({402,0,142}), M,.65))
		{
			R.Nom = TEXT("PORTE");
			const bool bLibre = bDedans || !bBandit || (C->EstOuvert() && !bForce);
			R.Duree = bLibre ? 0.f : Lieu->DureeFouille(bForce);
			R.Message = bLibre ? (bBandit && !bDedans ? TEXT("E  Ouvrir   /   Maj + E  Forcer") : TEXT("E  Ouvrir"))
				: bForce ? TEXT("Maj + E  Forcer la porte") : TEXT("E  Crocheter   /   Maj + E  Forcer");
			return R;
		}
		if (!bBandit) { return R; }
		if (Local.X < -400 && Vise(Pose.TransformPosition({-427,115,137}), M))
		{
			R.Nom = TEXT("COFFRET");
			R.Duree = HotPointPiegesDonnees::Dispositif(TEXT("CONTACT_PORTE"))->CouperS;
			R.Message = TEXT("E  Couper le courant");
			return R;
		}
		if (!bDedans) { return R; }
		if (M->ObjectifCamera && C->GetCamera() && Vise(C->GetCamera()->GetActorLocation(),C->GetCamera())
			&& M->ObjectifCamera->GetEtat() != EHotPointEtatPiege::Coupe)
		{
			R.Nom = TEXT("CAMERA");
			R.Duree = HotPointPiegesDonnees::Dispositif(TEXT("CAMERA_FIXE"))->CouperS;
			R.Message = TEXT("E  Masquer la caméra");
			return R;
		}
		auto* Employe = C->GetEmploye();
		if (Employe && Employe->EstPresent() && (C->EstOuvert() || C->GetBraqueur() == J) && J->CaseFPS() >= 0
			&& (!C->GetBraqueur() || C->GetBraqueur() == J) && (!C->GetMenacePar() || C->GetMenacePar() == J)
			&& Vise(Employe->GetActorLocation() + FVector(0,0,48), Employe, .97))
		{
			R.Nom = TEXT("CAISSIER");
			R.Duree = C->GetLigne().braquage_s;
			R.Message = TEXT("E  Braquer la caisse   /   Viser  Coffre");
			return R;
		}
		for (TActorIterator<AHotPointObjectif> Point(GetWorld()); Point; ++Point)
		{
			if (Point->GetLieu() != Lieu || !Vise(Point->GetActorLocation() + FVector(0,0,36), *Point)) { continue; }
			const FName Nom = Point->GetTypeObjectif();
			const FString Etiquette = Nom == TEXT("CAISSE") ? TEXT("Caisse") : Nom == TEXT("COFFRE") ? TEXT("Coffre") : TEXT("Réserve");
			if (Point->GetEtat() == EHotPointEtatObjectif::Vide || !Lieu->ObjectifDisponible(*Point))
			{
				R.Message = Etiquette + TEXT(" vide");
				return R;
			}
			if (Point->GetOccupant() && Point->GetOccupant() != J) { R.Message = Etiquette + TEXT(" occupée"); return R; }
			R.Point = *Point;
			R.Nom = Nom;
			R.Duree = Lieu->DureeFouille(bForce);
			R.Message = Etiquette + (bForce ? TEXT("   Maj + E  Forcer") : TEXT("   E  Crocheter   /   Maj + E  Forcer"));
			return R;
		}
		return R;
	}
	return R;
}

void UHotPointActionMagasin::Annuler()
{
	if (auto* P = Occupe.Get(); P && P->Occupant == GetOwner())
	{
		P->GetLieu()->SurFouilleCoupee(P, P->Occupant, bRapide);
		P->ChangerObjectif();
		P->Occupant = nullptr;
		P->DureeMaintienS = 0;
		P->DebutMaintienS = 0;
		P->bForceEnCours = false;
	}
	if (auto* M = EnCours.Get(); M && M->Commerce && M->Commerce->GetBraqueur() == GetOwner())
	{
		M->Commerce->FinBraquage(false);
	}
	Occupe.Reset();
	EnCours.Reset();
	Action = NAME_None;
}

void UHotPointActionMagasin::EndPlay(const EEndPlayReason::Type Raison)
{
	if (GetOwner() && GetOwner()->HasAuthority() && Raison == EEndPlayReason::Destroyed) { Annuler(); }
	Super::EndPlay(Raison);
}

void UHotPointActionMagasin::ServeurAgir_Implementation(FName Cible, bool bForce)
{
	auto* J = Cast<AHotPointJoueurFPS>(GetOwner());
	if (Cible.IsNone()) { Annuler(); return; }
	auto* Partie = UHotPointPartie::Get(this);
	if (!Action.IsNone() || !J || !Partie || !Partie->EstJouee()) { return; }
	const FChoix R = Choisir(J,bForce);
	if (!R.Magasin || R.Nom != Cible || !UHotPointSac::De(J)
		|| (Cible != TEXT("PORTE") && Partie->GetCamp(J->GetPlayerState()) != EHotPointEquipe::Bandit))
	{
		UE_LOG(LogHotPoint, Log, TEXT("04.5 refus %s camp=%d"), *Cible.ToString(), int32(HotPointVille::EquipeDe(J)));
		return;
	}
	auto* C = R.Magasin->Commerce.Get();
	Action = Cible;
	EnCours = R.Magasin;
	Debut = HotPointVille::TempsServeur(GetWorld());
	Duree = R.Duree;
	bRapide = bForce;
	if (Cible == TEXT("PORTE") && bForce && Duree > 0 && R.Magasin->Seuil)
	{
		if (R.Magasin->Seuil->ServeurDeclencher(J->GetPlayerState(),true))
		{
			HotPointVille::DiffuserCrime(this,EHotPointTypeCrime::ButinPorte,J,nullptr,J->GetActorLocation(),TEXT("CAMBRIOLAGE"));
		}
	}
	if (R.Point)
	{
		Occupe = R.Point;
		R.Point->ChangerObjectif();
		R.Point->Occupant = J;
		R.Point->DebutMaintienS = Debut;
		R.Point->DureeMaintienS = Duree;
		R.Point->bForceEnCours = bForce;
		C->GetLieu()->SurDebutFouille(R.Point,J,bForce);
		R.Magasin->Filmer(J);
		if (!C->EmployeEstTenu() && C->GetEmploye() && C->GetEmploye()->Voit(J->GetActorLocation(), C->Ligne.vue_cone_deg, C->Ligne.vue_portee_m, J))
		{
			C->ServeurBouton(J, TEXT("CAMBRIOLAGE"));
		}
	}
	if (Cible == TEXT("CAISSIER"))
	{
		C->Reveiller();
		C->Braqueur = J;
		C->MenacePar = nullptr;
		C->DebutBraquageS = Debut;
		C->FinBraquageS = Debut + Duree;
		C->bBraquageTermine = false;
		C->bIntimidationPrise = false;
		C->BoutonAS = -1;
		C->Employe->ServeurChangerEtat(EHotPointEtatEmploye::Remplit, J);
		C->CompterBraquage(J);
		R.Magasin->Filmer(J);
	}
	if (Duree <= 0) { Terminer(J,R); }
}

void UHotPointActionMagasin::Terminer(AHotPointJoueurFPS* J, const FChoix& R)
{
	auto* M = R.Magasin;
	auto* C = M->Commerce.Get();
	if (R.Point && R.Point->Occupant == J)
	{
		R.Point->GetLieu()->SurFinFouille(R.Point,J,bRapide);
		R.Point->ChangerObjectif();
		R.Point->Occupant = nullptr;
		R.Point->DebutMaintienS = 0;
		R.Point->DureeMaintienS = 0;
		R.Point->bForceEnCours = false;
	}
	else if (Action == TEXT("PORTE")) { M->Ouvrir(); }
	else if (Action == TEXT("CAISSIER") && C->GetBraqueur() == J) { C->FinBraquage(true); }
	else if (M->Seuil && M->ObjectifCamera && (Action == TEXT("COFFRET") || Action == TEXT("CAMERA")))
	{
		const auto* D = HotPointPiegesDonnees::Dispositif(Action == TEXT("COFFRET") ? TEXT("CONTACT_PORTE") : TEXT("CAMERA_FIXE"));
		if (Action == TEXT("COFFRET")) { M->Seuil->ServeurCouper(J->GetPlayerState()); }
		if (D && M->ObjectifCamera->ServeurCouper(J->GetPlayerState(),D->CoupureS) && C->GetCamera())
		{
			C->GetCamera()->ServeurCouper(HotPointVille::TempsServeur(GetWorld()) + D->CoupureS);
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("04.5 termine %s %s duree %.2f"), *M->CodeLieu.ToString(), *Action.ToString(), HotPointVille::TempsServeur(GetWorld()) - Debut);
	Annuler();
}

void UHotPointActionMagasin::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta,Type,Fonction);
	auto* J = Cast<AHotPointJoueurFPS>(GetOwner());
	if (!J) { return; }
	const double Temps = HotPointVille::TempsServeur(GetWorld());
	if (J->HasAuthority() && !Action.IsNone())
	{
		const FChoix R = Choisir(J,bRapide);
		const auto* Partie = UHotPointPartie::Get(this);
		if (!R.Magasin || R.Magasin != EnCours.Get() || R.Nom != Action || R.Point != Occupe.Get()
			|| (R.Point && R.Point->Occupant != J) || !Partie || !Partie->EstJouee()
			|| (Action != TEXT("PORTE") && Partie->GetCamp(J->GetPlayerState()) != EHotPointEquipe::Bandit)
			|| (Action == TEXT("CAISSIER") && R.Magasin->Commerce->GetBraqueur() != J)) { Annuler(); }
		else
		{
			if (R.Point || Action == TEXT("CAISSIER")) { R.Magasin->Filmer(J); }
			const double Fin = Action == TEXT("CAISSIER") ? R.Magasin->Commerce->GetFinBraquageS() : Debut + Duree;
			if (Temps >= Fin) { Terminer(J,R); }
		}
	}
	auto* PC = Cast<APlayerController>(J->GetController());
	if (!PC || !PC->IsLocalController()) { return; }
	const bool Force = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Courir")));
	const FChoix R = Choisir(J, Force);
	const bool E = PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) && !UHotPointMenusPack::EstOuvert(GetWorld());
	if (E && !bTenu && !R.Nom.IsNone())
	{
		Appui = Temps;
		ServeurAgir(R.Nom,Force);
	}
	if (!E && bTenu) { ServeurAgir(NAME_None,false); }
	bTenu = E;
	Invite = R.Message;
	Avancee = E && R.Duree > 0 ? FMath::Clamp(float((Temps-Appui)/R.Duree),0.f,1.f) : -1;
	if (R.Magasin && R.Magasin->Commerce->GetMenacePar() == J)
	{
		const auto* C = R.Magasin->Commerce.Get();
		Avancee = FMath::Clamp(float((Temps-C->GetDebutMenaceS())/C->GetLigne().menace_s),0.f,1.f);
		Invite = Avancee < 1 ? TEXT("Gardez le caissier en joue") : TEXT("Coffre ouvert");
	}
}

// Le déroulé 60 ne fournit que la mise en place. Les deux clients jouent par leurs entrées normales.
void AHotPointSuperette::Parcours(UWorld* Monde, double Temps, APawn* Police, APawn* Bandit, TSet<int32>& Etapes)
{
	auto Une = [&](int32 N) { bool Deja = false; Etapes.Add(N, &Deja); return !Deja; };
	if (!UHotPointPartie::Get(Monde) || !UHotPointPieges::Get(Monde)) { return; }
	if (Une(1))
	{
		auto* P = UHotPointPartie::Get(Monde);
		P->ServeurAllerA(300.f);
		for (APawn* J : {Police,Bandit})
		{
			const auto Camp = J == Police ? EHotPointEquipe::Police : EHotPointEquipe::Bandit;
			AHotPointEtatJoueur::De(J)->ServeurDefinirEquipe(Camp);
			P->ServeurDefinirCamp(J->GetPlayerState(),Camp);
		}
	}
	const bool Deux = Temps >= 36;
	const bool VerifierAcces = Temps >= 5 && Une(7);
	for (TActorIterator<AHotPointSuperette> It(Monde); It; ++It)
	{
		if (VerifierAcces)
		{
			// Le vantail est le seul obstacle autorisé, même à la sortie de service.
			const auto* Capsule = Bandit->FindComponentByClass<UCapsuleComponent>();
			if (Capsule)
			{
				const float H = Capsule->GetScaledCapsuleHalfHeight();
				const auto Forme = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),H);
				FCollisionQueryParams Params;
				Params.AddIgnoredComponent(It->Porte.Get());
				for (int32 Sens : {-1,1})
				{
					const double Y = Sens == 1 ? 0 : -378;
					const auto Repere = It->GetActorTransform();
					FHitResult Hit;
					const bool Bloque = Monde->SweepSingleByChannel(Hit, Repere.TransformPosition(FVector(520*Sens,Y,H+8)),
						Repere.TransformPosition(FVector(280*Sens,Y,H+8)), FQuat::Identity, ECC_Pawn, Forme, Params);
					UE_LOG(LogHotPoint, Display, TEXT("04.5 PASSAGE %s %d libre=%d obstacle=%s %s"), *It->CodeLieu.ToString(),
						Sens,!Bloque,*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()));
				}
			}
		}
		if (It->CodeLieu != (Deux ? TEXT("SUPERETTE_2") : TEXT("SUPERETTE_1")) || !It->Commerce) { continue; }
		const auto Pose = It->GetActorTransform();
		auto Poser = [&](APawn* J, FVector Local)
		{
			J->SetActorLocation(Pose.TransformPosition(Local),false,nullptr,ETeleportType::TeleportPhysics);
		};
		if (Temps >= 1 && Une(2))
		{
			It->Commerce->SetGrainePourTest(43);
			Poser(Police,{1300,380,135});
			Poser(Bandit,{1380,0,135});
		}
		if (Temps >= 7 && Une(3)) { Poser(Bandit,{550,0,128}); }
		if (Temps >= 13.5 && Une(4)) { Poser(Bandit,{215,319,115}); }
		if (Temps >= 24 && Une(5))
		{
			Poser(Bandit,{264,437,115});
			Poser(Police,{187,331,115});
		}
		if (Deux && Une(6)) { Poser(Bandit,{550,0,128}); Poser(Police,{1060,350,128}); }
		if (Une(100+int32(Temps)))
		{
			const auto* S = UHotPointSac::De(Bandit);
			auto* C = It->Commerce.Get();
			UE_LOG(LogHotPoint, Display, TEXT("04.5 RESEAU t=%d %s porte=%d menace=%d bouton=%d alerte=%d visite=%d argent=%d position=%s"),
				int32(Temps),*It->CodeLieu.ToString(),It->bOuverte,C->GetMenacePar() == Bandit,C->GetNbBoutons(),
				UHotPointPieges::Get(Monde)->AlerteDonnee(It->CodeLieu), C->GetLieu()->EstEnVisite(),S ? S->GetArgent() : -1,
				*Pose.InverseTransformPosition(Bandit->GetActorLocation()).ToString());
		}
	}
}
