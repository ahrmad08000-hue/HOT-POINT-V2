// Le sac d'un personnage : voir HotPointSac.h

#include "Sac/HotPointSac.h"
#include "Competences/HotPointCompetences.h"
#include "Acces/HotPointCles.h"
#include "Acces/HotPointSerrures.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/HotPointEtatJoueur.h"
#include "Core/HotPointEvenements.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HotPoint.h"
#include "InputCoreTypes.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Player/HotPointPersonnage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/HotPointATerrePack.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "UI/HotPointMenusPack.h"
#include "Weapons/HotPointSante.h"
#include "Prison/HotPointArrestation.h"
#include "Prison/HotPointBlessure.h"
#include "Prison/HotPointMouvement.h"
#include "Prison/HotPointSoins.h"
#include "Sac/HotPointSacAuSol.h"
#include "Sac/HotPointSacModeles.h"
#include "Sac/HotPointSacs.h"
#include "Sac/HotPointSacTables.h"

namespace
{
	/** Les os du sac de sport du pack qui se balancent (relevé du 11/11 : « body » reste fixe, ses bouts et ses sangles bougent) */
	const FName SacOsQuiBalancent[] = { TEXT("body_L"), TEXT("body_R"), TEXT("straps_1"), TEXT("straps_2"), TEXT("strap01"), TEXT("strap02") };

	/** « OBJET:quantité;… » → paires */
	TArray<TPair<FName, int32>> SacLireKit(const FString& Texte)
	{
		TArray<TPair<FName, int32>> Kit;
		TArray<FString> Morceaux;
		Texte.ParseIntoArray(Morceaux, TEXT(";"), true);
		for (const FString& Morceau : Morceaux)
		{
			FString Nom, Nombre;
			if (!Morceau.Split(TEXT(":"), &Nom, &Nombre))
			{
				Nom = Morceau;
				Nombre = TEXT("1");
			}
			Nom.TrimStartAndEndInline();
			const int32 Quantite = FCString::Atoi(*Nombre);
			if (!Nom.IsEmpty() && Quantite > 0)
			{
				Kit.Emplace(FName(*Nom), Quantite);
			}
		}
		return Kit;
	}

	/** La place d'un sac sur le dos, dans l'espace du corps (Manny : +Y devant, Z depuis les pieds) : sa face contre le dos */
	FTransform SacPlaceSurLeDos(const USkeletalMesh* Modele, float Lacet, float CentreZ, float Echelle, float DosY)
	{
		const FBoxSphereBounds Bornes = Modele ? Modele->GetBounds() : FBoxSphereBounds(FVector(0.f, 0.f, 25.f), FVector(15.f, 16.f, 25.f), 30.f);
		const FQuat Rotation = FRotator(0.f, Lacet, 0.f).Quaternion();
		// l'origine du modèle tournée ; la profondeur du sac (son étendue sur Y du corps, une fois tourné)
		const FVector Origine = Rotation.RotateVector(Bornes.Origin) * Echelle;
		const FVector Etendue = Rotation.RotateVector(Bornes.BoxExtent).GetAbs() * Echelle;
		const FVector Centre(0.f, DosY - Etendue.Y, CentreZ);
		return FTransform(Rotation, Centre - Origine, FVector(Echelle));
	}
}

UHotPointSac::UHotPointSac()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(true);
}

UHotPointSac* UHotPointSac::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointSac>() : nullptr;
}

AHotPointPersonnage* UHotPointSac::Personnage() const
{
	return Cast<AHotPointPersonnage>(GetOwner());
}

// 05.3 (04/12) : le porteur sans dépendre de sa classe (ancien personnage ou joueur du pack RPG_Engine)
ACharacter* UHotPointSac::Porteur() const
{
	return Cast<ACharacter>(GetOwner());
}

bool UHotPointSac::PorteurEnVoiture() const
{
	if (const AHotPointPersonnage* P = Personnage())
	{
		return P->EstEnVoiture();
	}
	return UHotPointPackJoueur::VoitureDe(GetOwner()) != nullptr;
}

bool UHotPointSac::PorteurNeutralise() const
{
	if (const AHotPointPersonnage* P = Personnage())
	{
		return P->EstNeutralise();
	}
	return UHotPointATerrePack::EstNeutralise(GetOwner());
}

bool UHotPointSac::PorteurMort() const
{
	if (Personnage())
	{
		const UHotPointBlessure* Blessure = GetOwner()->FindComponentByClass<UHotPointBlessure>();
		return Blessure && Blessure->EstMort();
	}
	const UHotPointSante* Sante = GetOwner() ? GetOwner()->FindComponentByClass<UHotPointSante>() : nullptr;
	return Sante && Sante->EstMort();
}

UHotPointArrestation* UHotPointSac::ArrestationDuPorteur() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UHotPointArrestation>() : nullptr;
}

float UHotPointSac::FacteurVitesse(bool bCourse) const
{
	float Marche = 1.f, Course = 1.f;
	bool bSaut = true;
	Facteurs(Marche, Course, bSaut);
	// très lourd : la course est refusée (PeutCourir) ; un pas plus rapide que la marche est borné à la marche du palier
	const float F = (bCourse && PalierCharge < HotPointSacPalier::TresLourd) ? Course : Marche;
	// T13 : des mains fortes rendent une part de la vitesse perdue, jamais plus
	return F < 1.f ? FMath::Min(1.f, F + HotPointCompetences::Bonus(GetOwner(), TEXT("VITESSE_CHARGE")) / 100.f) : F;
}

void UHotPointSac::SurPasPack(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse)
{
	ACharacter* P = Porteur();
	UCharacterMovementComponent* Mouvement = P ? P->GetCharacterMovement() : nullptr;
	if (PalierCharge <= HotPointSacPalier::Leger || !Mouvement || !Mouvement->UpdatedComponent || DeltaSeconds <= 0.f || !Mouvement->IsMovingOnGround())
	{
		return;
	}
	// l'allure du pas : la vitesse que la base a voulue pour ce pas (marche ou course) ; très lourd : jamais plus vite que la marche
	const float Allure = Mouvement->MaxWalkSpeed;
	const bool bCourse = Allure > UHotPointPackJoueur::SeuilCourse();
	// (la base marche à 500 cm/s et court à 700 avec Maj : relevé du 14/11 ; très lourd, une course est ramenée à la marche)
	const float Max = (bCourse && PalierCharge >= HotPointSacPalier::TresLourd ? FMath::Min(Allure, UHotPointPackJoueur::AllureNormale) : Allure) * FacteurVitesse(bCourse);
	const FVector Place = Mouvement->UpdatedComponent->GetComponentLocation();
	const FVector APlat(Place.X - AnciennePlace.X, Place.Y - AnciennePlace.Y, 0.0);
	const double Permis = static_cast<double>(Max) * DeltaSeconds;
	if (APlat.Size() > Permis + 0.01)
	{
		// comme ramper (02.11, UHotPointATerrePack::SurPas) : ramené sur le chemin déjà parcouru ; la hauteur reste celle du pas
		const FVector Bornee = AnciennePlace + APlat.GetSafeNormal() * Permis + FVector(0.0, 0.0, Place.Z - AnciennePlace.Z);
		Mouvement->UpdatedComponent->SetWorldLocation(Bornee, false, nullptr, ETeleportType::None);
		++NbPasBornes;
	}
	const FVector V = Mouvement->Velocity;
	const FVector VPlat(V.X, V.Y, 0.0);
	if (VPlat.Size() > Max)
	{
		const FVector VB = VPlat.GetSafeNormal() * Max;
		Mouvement->Velocity = FVector(VB.X, VB.Y, V.Z);
	}
}

void UHotPointSac::ServeurRedonnerKit()
{
	if (!EstServeur())
	{
		return;
	}
	// complété JUSQU'AU kit (jamais en double : la boucle du serveur l'appelle aussi à la première apparition, après le kit de BeginPlay)
	TGuardValue<bool> Silence(bSilence, true);
	bKitDonne = true;
	bKitPolice = EstPolicierMaintenant();
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	for (const TPair<FName, int32>& Objet : SacLireKit(bKitPolice ? R.kit_police : R.kit_voleur))
	{
		const int32 Manque = Objet.Value - Contenu.Combien(Objet.Key);
		if (Manque > 0)
		{
			RecevoirObjet(Objet.Key, Manque, 0);
		}
	}
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		FHotPointContenuSac Suit = Sacs->ReprendrePourJoueur(Porteur() ? Porteur()->GetPlayerState() : nullptr);
		if (!Suit.EstVide())
		{
			Contenu.Verser(Suit);
		}
	}
	ServeurTrierCles(false);
	ApresChangement();
}

bool UHotPointSac::EstServeur() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

bool UHotPointSac::EstPolicierMaintenant() const
{
	if (EstServeur())
	{
		const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(GetOwner());
		return Etat ? Etat->GetEquipe() == EHotPointEquipe::Police : bPolice;
	}
	return bPolice;
}

EHotPointModeleSac UHotPointSac::ModeleDos() const
{
	if (bPolice)
	{
		return EHotPointModeleSac::SacADos02;
	}
	const APawn* P = Porteur();
	const APlayerState* Etat = P ? P->GetPlayerState() : nullptr;
	return (Etat && Etat->GetPlayerId() % 2 != 0) ? EHotPointModeleSac::SacADos02 : EHotPointModeleSac::SacADos01;
}

double UHotPointSac::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

void UHotPointSac::BeginPlay()
{
	Super::BeginPlay();
	if (EstServeur())
	{
		Contenu.NbEmplacements = FMath::Max(1, HotPointSacTables::Reglages().emplacements);
		Surveiller();
		ApresChangement();
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		MettreAJourApparence();
	}
}

void UHotPointSac::EndPlay(const EEndPlayReason::Type Raison)
{
	// le joueur part (ou son personnage est détruit) avec quelque chose sur lui : tout tombe là où il était (L3) ; jamais pendant la
	// fermeture du monde (fin de partie, fin d'un essai) : rien n'est gardé d'une partie à l'autre
	const UWorld* Monde = GetWorld();
	if (EstServeur() && Raison == EEndPlayReason::Destroyed && Monde && !Monde->bIsTearingDown && !Contenu.EstVide())
	{
		if (!EstPolicierMaintenant())
		{
			ServeurLacher(EHotPointChuteSac::Depart);
		}
		// la poche sûre suit le joueur : son prochain personnage la reprend (GD §7.3 : elle revient avec lui)
		if (!Contenu.PocheSure.EstVide() || !Contenu.Cles.IsEmpty())
		{
			if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
			{
				FHotPointContenuSac Suit;
				Suit.PocheSure = Contenu.PocheSure;
				Suit.Cles = Contenu.Cles;
				Sacs->GarderPourJoueur(Porteur() ? Porteur()->GetPlayerState() : nullptr, Suit);
			}
		}
	}
	FermerTrousseau();
	for (USkeletalMeshComponent* Visible : { MeshDos.Get(), MeshButin.Get() })
	{
		if (Visible)
		{
			Visible->DestroyComponent();
		}
	}
	MeshDos = nullptr;
	MeshButin = nullptr;
	Super::EndPlay(Raison);
}

void UHotPointSac::TickComponent(float Delta, ELevelTick TypeTick, FActorComponentTickFunction* Fonction)
{
	Super::TickComponent(Delta, TypeTick, Fonction);
	if (EstServeur())
	{
		Surveiller();
	}
	AppliquerVitesse();
	LireToucheG();
	LireTrousseau();
	// essais réseau : la demande de la console part au pas suivant (une demande au serveur lancée de la console reste locale)
	if (DemandeProchainPas >= 0 && Porteur() && Porteur()->IsLocallyControlled())
	{
		const int32 Quoi = DemandeProchainPas;
		DemandeProchainPas = -1;
		if (Quoi == 2)
		{
			for (int32 I = 0; I < 3; ++I)
			{
				ServeurDemandePoser(false);
			}
		}
		else
		{
			DemanderPoser(Quoi == 1);
		}
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		MettreAJourApparence();
	}
}

// ============================================================================================================
// Serveur : ce qui arrive au porteur
// ============================================================================================================

void UHotPointSac::Surveiller()
{
	ACharacter* P = Porteur();
	if (!P)
	{
		return;
	}
	const AHotPointEtatJoueur* Etat = AHotPointEtatJoueur::De(P);
	const bool bPolicier = Etat && Etat->GetEquipe() == EHotPointEquipe::Police;
	if (bPolicier != bPolice)
	{
		bPolice = bPolicier;
		GetOwner()->ForceNetUpdate();
	}
	// le kit de départ, dès que le camp est connu (le personnage apparaît avant d'être pris par son joueur) ; un joueur rangé dans l'autre
	// camp ensuite (ex. : policier choisi après l'apparition) reçoit le kit de son camp, tant qu'il ne porte aucun butin
	if (Etat && (!bKitDonne || (bKitPolice != bPolicier && !Contenu.ContientButin())))
	{
		const bool bPremier = !bKitDonne;
		bKitDonne = true;
		bKitPolice = bPolicier;
		if (bPremier ? Contenu.EstVide() : true)
		{
			const FHotPointCaseSac Poche = Contenu.PocheSure;
			Contenu.Vider();
			Contenu.PocheSure = Poche;
			DonnerKitDeDepart();
			// 05.3 (04/12) : chez le joueur du pack, les soins de départ sont dans le sac ; le kit de l'autre camp vient d'être vidé : on
			// remet ceux du nouveau camp (SoinsDepart.csv, complétés sans double). L'ancien personnage garde sa réserve à part.
			if (!Cast<AHotPointPersonnage>(P))
			{
				if (UHotPointSoins* Soins = P->FindComponentByClass<UHotPointSoins>())
				{
					Soins->ServeurRemplirReserve(bPolicier ? EHotPointEquipe::Police : EHotPointEquipe::Bandit);
				}
			}
		}
	}
	// règle du créateur (11/11) : mis à terre ou menotté, il garde son sac ; tué, il se détache (4 min) ; un arrêté qui succombe est
	// traité par la confirmation de l'arrestation (tout saisi, ServeurArrestationConfirmee), pas ici
	const UHotPointArrestation* Arrestation = ArrestationDuPorteur();
	const bool bMort = PorteurMort() && !(Arrestation && Arrestation->EstSuccombe());
	if (bMort && !bEtaitMort)
	{
		ServeurLacher(EHotPointChuteSac::Tue);
	}
	bEtaitMort = bMort;
}

void UHotPointSac::Son(EHotPointSonSac Quel)
{
	if (!bSilence)
	{
		MulticastSon(static_cast<uint8>(Quel));
	}
}

void UHotPointSac::DonnerKitDeDepart()
{
	// le kit arrive sans bruit (sinon, au départ de la partie, chaque joueur entendrait les fermetures éclair de tous)
	TGuardValue<bool> Silence(bSilence, true);
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	for (const TPair<FName, int32>& Objet : SacLireKit(EstPolicierMaintenant() ? R.kit_police : R.kit_voleur))
	{
		RecevoirObjet(Objet.Key, Objet.Value, 0);
	}
	// ce qui suit le joueur depuis son personnage précédent (arrêté : 10 % du butin ; poche sûre) : rendu ici (GD §7.3, §9)
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		FHotPointContenuSac Suit = Sacs->ReprendrePourJoueur(Porteur() ? Porteur()->GetPlayerState() : nullptr);
		if (!Suit.EstVide())
		{
			Contenu.Verser(Suit);
			ServeurTrierCles(false);
			ApresChangement();
		}
	}
}

// ============================================================================================================
// Serveur : le contenu
// ============================================================================================================

bool UHotPointSac::PeutRecevoir(FName Objet) const
{
	const bool bPolicier = EstPolicierMaintenant();
	if (Objet == TEXT("PIECES"))
	{
		return !bPolicier;
	}
	FHotPointLigneSacObjet Ligne;
	if (!HotPointSacTables::Objet(Objet, Ligne))
	{
		return false;
	}
	if (bPolicier && Ligne.butin != 0)
	{
		return false;
	}
	// un contenant s'ouvre au vol : son argent entre toujours
	return Ligne.categorie == TEXT("CONTENANT") || Contenu.PeutRecevoir(Objet, Ligne.pile);
}

bool UHotPointSac::AjouterArgent(int32 Montant, bool bChaud)
{
	if (!EstServeur() || Montant <= 0 || EstPolicierMaintenant())
	{
		return false;
	}
	Contenu.AjouterArgent(Montant, bChaud);
	Son(EHotPointSonSac::FermetureFermee);
	ApresChangement();
	return true;
}

int32 UHotPointSac::RecevoirObjet(FName Objet, int32 Quantite, int32 Valeur)
{
	if (!EstServeur() || Quantite <= 0)
	{
		return FMath::Max(0, Quantite);
	}
	if (Objet == TEXT("PIECES"))
	{
		return AjouterArgent(Quantite, true) ? 0 : Quantite;
	}
	FHotPointLigneSacObjet Ligne;
	if (!HotPointSacTables::Objet(Objet, Ligne))
	{
		UE_LOG(LogHotPoint, Warning, TEXT("Sac : objet refusé, absent de Data/SacObjets.csv : %s (%s)"), *Objet.ToString(), *GetNameSafe(GetOwner()));
		return Quantite;
	}
	if (EstPolicierMaintenant() && Ligne.butin != 0)
	{
		return Quantite; // un policier ne porte jamais de butin : il saisit (D-S6-11)
	}
	if (Ligne.categorie == TEXT("CONTENANT"))
	{
		// ouvert tout de suite : son argent, puis ce qu'il donne (portefeuille → carte, sacoche à outils → pied-de-biche)
		for (int32 i = 0; i < Quantite; ++i)
		{
			Contenu.AjouterArgent(FMath::RandRange(Ligne.valeur_min, FMath::Max(Ligne.valeur_min, Ligne.valeur_max)), true);
			if (!Ligne.donne.IsNone() && FMath::FRand() * 100.f < Ligne.donne_pct && RecevoirObjet(Ligne.donne, 1, -1) > 0)
			{
				// rien n'est détruit : ce qui ne tient pas (sac plein) tombe à ses pieds, dans un petit sac
				FHotPointLigneSacObjet Donne;
				if (ACharacter* P = Porteur(); P && HotPointSacTables::Objet(Ligne.donne, Donne))
				{
					FHotPointContenuSac Reste;
					Reste.NbEmplacements = MAX_int32;
					FHotPointCaseSac Case;
					Case.Objet = Ligne.donne;
					Case.ValeurUnitaire = FMath::RandRange(Donne.valeur_min, FMath::Max(Donne.valeur_min, Donne.valeur_max));
					Case.Charge = Donne.charge;
					Case.Pile = FMath::Max(1, Donne.pile);
					Case.bButin = Donne.butin != 0;
					Reste.AjouterCase(Case, 1);
					AHotPointSacAuSol::Poser(GetWorld(), P->GetActorLocation() + P->GetActorRightVector() * HotPointSacTables::Reglages().lache_distance_cm,
						P->GetActorRotation().Yaw + 90.f, MoveTemp(Reste), false, nullptr, ModeleDos());
				}
			}
		}
		Son(EHotPointSonSac::FermetureFermee);
		ApresChangement();
		return 0;
	}
	FHotPointCaseSac Case;
	Case.Objet = Objet;
	Case.ValeurUnitaire = Valeur >= 0 ? Valeur : FMath::RandRange(Ligne.valeur_min, FMath::Max(Ligne.valeur_min, Ligne.valeur_max));
	Case.Charge = Ligne.charge;
	Case.Pile = FMath::Max(1, Ligne.pile);
	Case.bButin = Ligne.butin != 0;
	const int32 Reste = Contenu.AjouterCase(Case, Quantite);
	if (Reste < Quantite)
	{
		Son(EHotPointSonSac::FermetureFermee);
		ApresChangement();
	}
	return Reste;
}

bool UHotPointSac::Verser(FHotPointContenuSac& Source)
{
	if (!EstServeur() || EstPolicierMaintenant())
	{
		return false;
	}
	// une clé dont la serrure a été changée pendant qu'elle traînait ne vaut plus rien
	const UHotPointCles* Serrures = UHotPointCles::Get(this);
	const int32 Mortes = Serrures ? Source.Cles.RemoveAll([Serrures](const FHotPointCle& C) { return !Serrures->Sert(C); }) : 0;
	const int32 ClesAvant = Contenu.Cles.Num();
	Contenu.PlacesCles = HotPointCles::Places(Porteur());
	const bool bBouge = Contenu.Verser(Source) || Mortes > 0;
	if (Contenu.Cles.Num() > ClesAvant) { ClientAvisCles(TEXT("Clé prise : ") + HotPointCles::Texte(Contenu.Cles.Last())); }
	else if (!Source.Cles.IsEmpty()) { ClientAvisCles(TEXT("Trousseau plein : X maintenu pour jeter une clé")); }
	if (bBouge)
	{
		Son(EHotPointSonSac::FermetureFermee);
		ApresChangement();
	}
	return bBouge;
}

void UHotPointSac::ServeurDefinirEmplacements(int32 Nombre)
{
	if (EstServeur())
	{
		// les emplacements déjà pris restent ; on n'en retire pas sous un objet porté
		Contenu.NbEmplacements = FMath::Max(FMath::Max(1, Nombre), Contenu.Cases.Num());
		ApresChangement();
	}
}

void UHotPointSac::ServeurMarquerAbime()
{
	if (EstServeur() && Contenu.ContientButin() && !bAbime)
	{
		bAbime = true;
		ApresChangement();
	}
}

void UHotPointSac::ServeurDefinirContenu(const FHotPointContenuSac& Nouveau)
{
	if (EstServeur())
	{
		Contenu = Nouveau;
		Contenu.NbEmplacements = FMath::Max(1, Nouveau.NbEmplacements);
		bKitDonne = true;
		ApresChangement();
	}
}

void UHotPointSac::ServeurChargerEquipement(const TArray<FName>& Objets, FName ObjetPocheSure)
{
	if (!EstServeur())
	{
		return;
	}
	Contenu.Vider();
	Contenu.NbEmplacements = FMath::Max(1, HotPointSacTables::Reglages().emplacements);
	bKitDonne = true;
	for (const FName Objet : Objets)
	{
		RecevoirObjet(Objet, 1, -1);
	}
	FHotPointLigneSacObjet Ligne;
	// la poche sûre ne garde que de l'équipement (jamais du butin : il se perdrait sans risque, contraire à GD §1)
	if (!ObjetPocheSure.IsNone() && HotPointSacTables::Objet(ObjetPocheSure, Ligne) && Ligne.categorie != TEXT("CONTENANT") && Ligne.butin == 0)
	{
		Contenu.PocheSure.Objet = ObjetPocheSure;
		Contenu.PocheSure.Quantite = 1;
		Contenu.PocheSure.ValeurUnitaire = FMath::RandRange(Ligne.valeur_min, FMath::Max(Ligne.valeur_min, Ligne.valeur_max));
		Contenu.PocheSure.Charge = Ligne.charge;
		Contenu.PocheSure.Pile = FMath::Max(1, Ligne.pile);
		Contenu.PocheSure.bButin = Ligne.butin != 0;
	}
	ApresChangement();
}

int32 UHotPointSac::ServeurExtraire(bool bTempsBonus, int32* PartChaude)
{
	if (!EstServeur())
	{
		return 0;
	}
	FHotPointContenuSac Sorti = Contenu.SortirButin();
	if (PartChaude)
	{
		*PartChaude = FMath::Min(Sorti.Argent, Sorti.ArgentChaud);
	}
	int32 Valeur = Sorti.ValeurButin();
	if (bTempsBonus)
	{
		Valeur = FMath::RoundToInt(static_cast<float>(Valeur) * (1.f + HotPointSacTables::Reglages().extraction_bonus_pct / 100.f));
	}
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Mesurer(TEXT("EXTRACTION"), GetOwner(), Valeur, Sorti.Charge(HotPointSacTables::Reglages()), GetOwner()->GetActorLocation());
	}
	if (!Sorti.EstVide())
	{
		Son(EHotPointSonSac::FermetureOuverte);
	}
	bAbime = false;
	ApresChangement();
	return Valeur;
}

int32 UHotPointSac::ServeurFinDePartie()
{
	if (!EstServeur())
	{
		return 0;
	}
	const FHotPointContenuSac Perdu = Contenu.SortirTout(true);
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Mesurer(TEXT("FIN_PERDU"), GetOwner(), Perdu.ValeurButin(), Perdu.Charge(HotPointSacTables::Reglages()), GetOwner()->GetActorLocation());
	}
	bAbime = false;
	ApresChangement();
	return Perdu.ValeurButin();
}

int32 UHotPointSac::ServeurArreteParMilitaires(const AActor* Militaire)
{
	AActor* Proprietaire = GetOwner();
	if (!EstServeur() || !Proprietaire)
	{
		return 0;
	}
	const FHotPointContenuSac Saisi = Contenu.SortirTout(true);
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Sceller(Saisi, TEXT("MILITAIRES"), Militaire, Proprietaire->GetActorLocation());
		Sacs->Mesurer(TEXT("MILITAIRES"), Proprietaire, Saisi.ValeurButin(), Saisi.Charge(HotPointSacTables::Reglages()), Proprietaire->GetActorLocation());
	}
	bAbime = false;
	ApresChangement();
	return Saisi.ValeurButin();
}

bool UHotPointSac::ServeurPayer(int32 Montant)
{
	if (!EstServeur())
	{
		return false;
	}
	if (Montant <= 0 || EstPolicierMaintenant())
	{
		return true;
	}
	if (Contenu.Argent < Montant)
	{
		return false;
	}
	const int32 Froid = FMath::Max(0, Contenu.Argent - Contenu.ArgentChaud);
	Contenu.ArgentChaud = FMath::Max(0, Contenu.ArgentChaud - FMath::Max(0, Montant - Froid));
	Contenu.Argent -= Montant;
	Contenu.ArgentChaud = FMath::Min(Contenu.ArgentChaud, Contenu.Argent);
	ApresChangement();
	return true;
}

void UHotPointSac::ApresChangement()
{
	if (!EstServeur())
	{
		return;
	}
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	Contenu.PlacesCles = HotPointCles::Places(Porteur());
	TailleButin = static_cast<uint8>(FHotPointContenuSac::Taille(Contenu.ValeurButin(), R));
	PalierCharge = static_cast<uint8>(FHotPointContenuSac::Palier(Contenu.Charge(R), R));
	bAButin = Contenu.ContientButin();
	if (!bAButin)
	{
		bAbime = false;
	}
	// le sac de butin visible (plus de 200 $) : objet illégal, il rend recherché (GD §8, Q12 B) ; Heat ralentit l'oubli (OnButinPorte)
	const bool bVisible = TailleButin > 0;
	if (bVisible != bButinVisible)
	{
		bButinVisible = bVisible;
		if (UHotPointEvenements* Canal = UHotPointEvenements::Get(this))
		{
			Canal->DiffuserButinPorte(GetOwner(), bVisible);
			if (bVisible)
			{
				Canal->DiffuserObjetIllegalSorti(GetOwner(), TEXT("SAC_BUTIN"));
				FHotPointCrime Crime;
				Crime.Type = EHotPointTypeCrime::ObjetIllegalSorti;
				Crime.Auteur = GetOwner();
				Crime.Lieu = GetOwner()->GetActorLocation();
				Canal->DiffuserCrime(Crime);
			}
		}
	}
	GetOwner()->ForceNetUpdate();
	if (GetNetMode() != NM_DedicatedServer)
	{
		MettreAJourApparence();
	}
}

// ============================================================================================================
// Serveur : poser, lâcher
// ============================================================================================================

AHotPointSacAuSol* UHotPointSac::ServeurPoser(bool bLancer)
{
	if (!EstServeur())
	{
		return nullptr;
	}
	ACharacter* P = Porteur();
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	const double Maintenant = HeureServeur();
	const TCHAR* Refus = nullptr;
	if (!P)
	{
		Refus = TEXT("sans personnage");
	}
	else if (Maintenant - DerniereDemandeGS < R.g_delai_s)
	{
		Refus = TEXT("trop tôt après la précédente");
	}
	else if (PorteurEnVoiture())
	{
		Refus = TEXT("en voiture");
	}
	else if (PorteurNeutralise())
	{
		Refus = TEXT("à terre, plaqué ou menotté");
	}
	else if (EstPolicierMaintenant())
	{
		Refus = TEXT("policier (pas de butin)");
	}
	else if (!Contenu.ContientButin())
	{
		Refus = TEXT("aucun butin");
	}
	else
	{
		// un sac posé à la fois par joueur : une cachette, pas un coffre-fort (GD §1 « un sac au plus ») ; il faut reprendre le premier
		for (TActorIterator<AHotPointSacAuSol> It(GetWorld()); It; ++It)
		{
			if (It->GetFin() == 0 && It->GetPoseur() != nullptr && It->GetPoseur() == P->GetPlayerState())
			{
				Refus = TEXT("un sac déjà posé");
				break;
			}
		}
	}
	if (Refus)
	{
		UE_LOG(LogHotPoint, Log, TEXT("Sac : G refusé pour %s : %s"), *GetNameSafe(GetOwner()), Refus);
		return nullptr;
	}
	DerniereDemandeGS = Maintenant;

	// posé devant soi, ou lancé vers le regard (plus loin s'il est léger : Payday 2) ; un mur juste devant : de ce côté-ci du mur
	const uint8 Palier = PalierCharge;
	const float Charge = Contenu.Charge(R);
	FHotPointContenuSac Butin = Contenu.SortirButin();
	const FRotator Vue = P->GetBaseAimRotation();
	const float Lacet = Vue.Yaw;
	const FVector Avant = FRotator(0.f, Lacet, 0.f).Vector();
	const FVector Depart = bLancer ? P->GetPawnViewLocation() : P->GetActorLocation();
	FVector Ou = bLancer ? Depart - FVector(0.f, 0.f, 30.f) + Avant * 45.f : P->GetActorLocation() + Avant * R.poser_distance_cm;
	FHitResult Mur;
	FCollisionQueryParams Requete(SCENE_QUERY_STAT(PoserSac), false, P);
	if (GetWorld()->LineTraceSingleByChannel(Mur, Depart, Ou, ECC_WorldStatic, Requete))
	{
		Ou = Mur.ImpactPoint - Avant * 30.f;
	}
	FVector Vitesse = FVector::ZeroVector;
	if (bLancer)
	{
		const float Facteur = Palier == HotPointSacPalier::Leger ? 1.f : (Palier == HotPointSacPalier::Moyen ? R.lancer_moyen
			: (Palier == HotPointSacPalier::Lourd ? R.lancer_lourd : R.lancer_tres_lourd));
		Vitesse = Vue.Vector() * R.lancer_vitesse_cm_s * Facteur + FVector(0.f, 0.f, R.lancer_haut_cm_s * Facteur) + P->GetVelocity();
	}
	AHotPointSacAuSol* Sol = AHotPointSacAuSol::Poser(GetWorld(), Ou, Lacet + 90.f, MoveTemp(Butin), bAbime, P->GetPlayerState(), ModeleDos(), -1.f, Vitesse);
	bAbime = false;
	Son(EHotPointSonSac::FermetureOuverte);
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Mesurer(bLancer ? TEXT("LANCER") : TEXT("POSER"), P, Sol ? Sol->GetContenu().ValeurButin() : 0, Charge, Ou);
	}
	ApresChangement();
	return Sol;
}

AHotPointSacAuSol* UHotPointSac::ServeurLacher(EHotPointChuteSac Raison)
{
	ACharacter* P = Porteur();
	if (!EstServeur() || !P || EstPolicierMaintenant())
	{
		return nullptr; // un policier à terre ne perd rien (il ne porte pas de butin ; il retrouve ses soins à la réapparition)
	}
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	const float Charge = Contenu.Charge(R);
	// la poche sûre est sur le corps : elle ne tombe jamais avec le sac ; le trousseau d'un débutant non plus (08 R12)
	TArray<FHotPointCle> Protegees;
	if (HotPointCles::EstProtege(P)) { Swap(Protegees, Contenu.Cles); }
	FHotPointContenuSac Tout = Contenu.SortirTout(true);
	Contenu.Cles.Append(Protegees);
	if (Tout.EstVide())
	{
		ApresChangement();
		return nullptr;
	}
	const FVector Ou = P->GetActorLocation() + P->GetActorRightVector() * R.lache_distance_cm;
	const bool bTue = Raison == EHotPointChuteSac::Tue;
	AHotPointSacAuSol* Sol = AHotPointSacAuSol::Poser(GetWorld(), Ou, P->GetActorRotation().Yaw + 90.f, MoveTemp(Tout), bAbime || bTue,
		nullptr, ModeleDos(), bTue ? R.tue_au_sol_s : -1.f);
	bAbime = false;
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		const TCHAR* Action = bTue ? TEXT("TOMBE_TUE") : TEXT("TOMBE_DEPART");
		Sacs->Mesurer(Action, P, Sol ? Sol->GetContenu().ValeurButin() : 0, Charge, Ou);
	}
	ApresChangement();
	return Sol;
}

bool UHotPointSac::ServeurPrendre(AActor* Preneur)
{
	ACharacter* P = Porteur();
	const UHotPointArrestation* Arrestation = ArrestationDuPorteur();
	if (!EstServeur() || !Preneur || Preneur == GetOwner() || !Arrestation || !Arrestation->EstMenotte() || !Contenu.ContientButin())
	{
		return false;
	}
	const AHotPointEtatJoueur* EtatPreneur = AHotPointEtatJoueur::De(Preneur);
	UHotPointSac* SacPreneur = UHotPointSac::De(Preneur);
	if (!SacPreneur || (EtatPreneur && EtatPreneur->GetEquipe() == EHotPointEquipe::Police))
	{
		return false; // un voleur seulement : la police saisit tout à la confirmation (GD §9)
	}
	FHotPointContenuSac Butin = Contenu.SortirButin();
	const int32 Valeur = Butin.ValeurButin();
	SacPreneur->Verser(Butin);
	// ce qui ne tient pas chez le preneur reste au menotté
	Contenu.Verser(Butin);
	if (bAbime)
	{
		SacPreneur->ServeurMarquerAbime();
	}
	if (UHotPointSacs* Sacs = UHotPointSacs::Get(this))
	{
		Sacs->Mesurer(TEXT("PRIS_MENOTTE"), Preneur, Valeur, 0.f, P->GetActorLocation());
	}
	Son(EHotPointSonSac::FermetureOuverte);
	ApresChangement();
	return true;
}

int32 UHotPointSac::ServeurArrestationConfirmee(float PartSaisie)
{
	ACharacter* P = Porteur();
	if (!EstServeur() || !P || EstPolicierMaintenant())
	{
		return 0;
	}
	// GAME_DESIGN §9 (créateur, 15/11) : tout est saisi, seule la poche sûre revient. La part vient de la prison (Arrestation.csv :
	// 100 % saisis) ; sans elle, de Sac.csv (0 % gardé)
	const int32 PartGardeePct = PartSaisie >= 0.f ? FMath::Clamp(FMath::RoundToInt((1.f - PartSaisie) * 100.f), 0, 100) : HotPointSacTables::Reglages().arrestation_garde_pct;
	FHotPointContenuSac Garde;
	TArray<FHotPointCle> Protegees;
	if (HotPointCles::EstProtege(P)) { Swap(Protegees, Contenu.Cles); }
	const FHotPointContenuSac Saisi = Contenu.SortirPourArrestation(PartGardeePct, Garde);
	Garde.Cles.Append(Protegees);
	UHotPointSacs* Sacs = UHotPointSacs::Get(this);
	if (Sacs)
	{
		Sacs->Sceller(Saisi, TEXT("ARRESTATION"), nullptr, P->GetActorLocation());
		Sacs->Mesurer(TEXT("ARRESTATION_SAISI"), P, Saisi.ValeurButin(), 0.f, P->GetActorLocation());
		// sa poche sûre l'attend : son personnage suivant les reprend (il réapparaît au QG, GD §9)
		Sacs->GarderPourJoueur(P->GetPlayerState(), Garde);
	}
	if (!Saisi.EstVide())
	{
		Son(EHotPointSonSac::SacFerme);
	}
	bAbime = false;
	ApresChangement();
	return Saisi.ValeurButin();
}

void UHotPointSac::ServeurReprendreGarde()
{
	// sans kit encore donné, DonnerKitDeDepart reprend ce qui est gardé (un sac déjà rempli ne recevrait pas son kit)
	ACharacter* P = Porteur();
	UHotPointSacs* Sacs = UHotPointSacs::Get(this);
	if (!EstServeur() || !bKitDonne || !P || !Sacs)
	{
		return;
	}
	FHotPointContenuSac Suit = Sacs->ReprendrePourJoueur(P->GetPlayerState());
	if (!Suit.EstVide())
	{
		Contenu.Verser(Suit);
		ServeurTrierCles(false);
		ApresChangement();
	}
}

int32 UHotPointSac::ServeurRetirer(FName Objet, int32 Quantite)
{
	if (!EstServeur() || Quantite <= 0)
	{
		return 0;
	}
	const int32 Retire = Contenu.Retirer(Objet, Quantite);
	if (Retire > 0)
	{
		ApresChangement();
	}
	return Retire;
}

// ============================================================================================================
// Joueur local : la touche G
// ============================================================================================================

void UHotPointSac::LireToucheG()
{
	ACharacter* P = Porteur();
	if (!P || !P->IsLocallyControlled())
	{
		return;
	}
	const APlayerController* Controleur = Cast<APlayerController>(P->GetController());
	if (!Controleur)
	{
		return;
	}
	// G relâché : appui court = poser, maintenu = lancer (le serveur refuse ce qui n'est pas permis)
	const bool bEnfonce = Controleur->IsInputKeyDown(EKeys::G);
	const double Maintenant = FPlatformTime::Seconds();
	if (bEnfonce && !bGEnfonce)
	{
		DebutGS = Maintenant;
	}
	else if (!bEnfonce && bGEnfonce)
	{
		DemanderPoser(Maintenant - DebutGS >= HotPointSacTables::Reglages().lancer_maintien_s);
	}
	bGEnfonce = bEnfonce;
}

void UHotPointSac::DemanderPoser(bool bLancer)
{
	if (EstServeur())
	{
		ServeurPoser(bLancer);
	}
	else
	{
		ServeurDemandePoser(bLancer);
	}
}

void UHotPointSac::ServeurDemandePoser_Implementation(bool bLancer)
{
	ServeurPoser(bLancer);
}

// ============================================================================================================
// T49 : le trousseau
// ============================================================================================================

bool UHotPointSac::ServeurRecevoirCle(FName Cle, FName Lieu)
{
	const HotPointCles::FModele* M = HotPointCles::Modele(Cle);
	if (!EstServeur() || !M || EstPolicierMaintenant()) { return false; }
	FHotPointCle C;
	C.Cle = Cle;
	C.Lieu = Lieu;
	C.Usages = M->Usages;
	if (const UHotPointCles* Serrures = UHotPointCles::Get(this)) { C.Version = Serrures->Version(Lieu); }
	Contenu.PlacesCles = HotPointCles::Places(Porteur());
	if (!HotPointCles::Ranger(Contenu.Cles, C, Contenu.PlacesCles))
	{
		ClientAvisCles(TEXT("Trousseau plein : X maintenu pour jeter une clé"));
		return false;
	}
	UE_LOG(LogHotPoint, Log, TEXT("CLES : %s reçoit %s de %s"), *GetNameSafe(GetOwner()), *Cle.ToString(), *Lieu.ToString());
	ClientAvisCles(TEXT("Clé prise : ") + HotPointCles::Texte(C));
	ApresChangement();
	return true;
}

bool UHotPointSac::ServeurUserCle(const HotPointSerrures::FSerrure& Serrure, FName Lieu)
{
	if (!EstServeur()) { return false; }
	ServeurTrierCles(false);
	const int32 I = HotPointCles::Choisir(Contenu.Cles, Serrure, Lieu, HotPointCles::Nuit(this));
	if (I == INDEX_NONE)
	{
		ClientAvisCles(TEXT("La clé ne tourne plus : la serrure a été changée"));
		return false;
	}
	FHotPointCle& C = Contenu.Cles[I];
	if (C.Usages > 0 && --C.Usages == 0)
	{
		ClientAvisCles(TEXT("Clé usée : ") + HotPointCles::Texte(C));
		Contenu.Cles.RemoveAt(I);
	}
	ApresChangement();
	return true;
}

void UHotPointSac::ServeurTrierCles(bool bDire)
{
	const UHotPointCles* Serrures = UHotPointCles::Get(this);
	if (!EstServeur() || !Serrures) { return; }
	const FHotPointCle* Morte = Contenu.Cles.FindByPredicate([Serrures](const FHotPointCle& C) { return !Serrures->Sert(C); });
	if (!Morte) { return; }
	if (bDire) { ClientAvisCles(FString::Printf(TEXT("%s : la serrure a été changée"), *HotPointCles::NomLieu(Morte->Lieu))); }
	Contenu.Cles.RemoveAll([Serrures](const FHotPointCle& C) { return !Serrures->Sert(C); });
	ApresChangement();
}

bool UHotPointSac::ServeurGererCle(FName Cle, FName Lieu, bool bJeter)
{
	ACharacter* P = Porteur();
	const int32 I = Contenu.Cles.IndexOfByPredicate([=](const FHotPointCle& C) { return C.Est(Cle, Lieu); });
	if (!EstServeur() || !P || I == INDEX_NONE || PorteurNeutralise() || PorteurEnVoiture()) { return false; }
	if (bJeter)
	{
		FHotPointContenuSac Posee;
		Posee.NbEmplacements = MAX_int32;
		Posee.Cles.Add(Contenu.Cles[I]);
		Posee.Cles[0].bSure = false;
		Contenu.Cles.RemoveAt(I);
		AHotPointSacAuSol::Poser(GetWorld(), P->GetActorLocation() + P->GetActorForwardVector() * HotPointSacTables::Reglages().poser_distance_cm,
			P->GetActorRotation().Yaw + 90.f, MoveTemp(Posee), false, nullptr, EHotPointModeleSac::SacAMain02);
	}
	else
	{
		// une seule à la fois (poche_sure) : la nouvelle prend la place de l'ancienne ; redemandée, elle en sort
		const bool bEtait = Contenu.Cles[I].bSure;
		for (FHotPointCle& C : Contenu.Cles) { C.bSure = false; }
		Contenu.Cles[I].bSure = !bEtait && HotPointCles::Reglage(TEXT("poche_sure")) >= 1.f;
	}
	ApresChangement();
	return true;
}

void UHotPointSac::ServeurDemandeCle_Implementation(FName Cle, FName Lieu, bool bJeter) { ServeurGererCle(Cle, Lieu, bJeter); }

void UHotPointSac::ClientAvisCles_Implementation(const FString& Texte)
{
	AvisCles = Texte;
	FinAvisCles = FPlatformTime::Seconds() + 4.0;
}

void UHotPointSac::FermerTrousseau()
{
	if (!bTrousseau) { return; }
	bTrousseau = false;
	if (APlayerController* PC = Porteur() ? Cast<APlayerController>(Porteur()->GetController()) : nullptr) { PC->SetIgnoreLookInput(false); }
}

void UHotPointSac::LireTrousseau()
{
	ACharacter* P = Porteur();
	APlayerController* PC = P && P->IsLocallyControlled() ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (!PC) { return; }
	if (!AvisCles.IsEmpty() && FPlatformTime::Seconds() > FinAvisCles) { AvisCles.Reset(); }
	// à terre ou menotté, la même touche abandonne ou se rend (UHotPointATerrePack) : l'anneau se ferme sans rien faire
	const bool bPeut = !bPolice && !PorteurNeutralise() && !PorteurEnVoiture() && !UHotPointMenusPack::EstOuvert(GetWorld());
	if (bPeut && PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Trousseau"))))
	{
		if (!bTrousseau)
		{
			bTrousseau = true;
			MouvementCles = FVector2D::ZeroVector;
			PC->SetIgnoreLookInput(true);
		}
		float DX = 0.f, DY = 0.f;
		PC->GetInputMouseDelta(DX, DY);
		MouvementCles += FVector2D(DX, DY) * 10.0;
		MouvementCles.X = FMath::Clamp(MouvementCles.X, 0.0, 110.0);
		MouvementCles.Y = FMath::Clamp(MouvementCles.Y, -25.0 * FMath::Max(0, Contenu.Cles.Num() - 1), 0.0);
		ChoixCle = FMath::RoundToInt32(-MouvementCles.Y / 25.0);
		GesteCle = MouvementCles.X >= 80.0 ? 2 : (MouvementCles.X >= 35.0 ? 1 : 0);
	}
	else if (bTrousseau)
	{
		FermerTrousseau();
		if (bPeut && GesteCle > 0 && Contenu.Cles.IsValidIndex(ChoixCle)) { DemanderCle(Contenu.Cles[ChoixCle].Cle, Contenu.Cles[ChoixCle].Lieu, GesteCle == 2); }
	}
}

void UHotPointSac::MulticastSon_Implementation(uint8 Quel)
{
	if (const AActor* Porteur = GetOwner())
	{
		HotPointSacModeles::JouerSon(this, static_cast<EHotPointSonSac>(Quel), Porteur->GetActorLocation(), 0.7f);
	}
}

// ============================================================================================================
// La vitesse (serveur et joueur local, même palier répliqué)
// ============================================================================================================

void UHotPointSac::Facteurs(float& Marche, float& Course, bool& bSaut) const
{
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();
	Marche = 1.f;
	Course = 1.f;
	bSaut = true;
	switch (PalierCharge)
	{
	case HotPointSacPalier::Moyen:
		Marche = R.marche_moyen;
		Course = R.course_moyen;
		break;
	case HotPointSacPalier::Lourd:
		Marche = R.marche_lourd;
		Course = R.course_lourd;
		break;
	case HotPointSacPalier::TresLourd:
		Marche = R.marche_tres_lourd;
		Course = 0.f;
		bSaut = false;
		break;
	default:
		break;
	}
}

void UHotPointSac::AppliquerVitesse()
{
	// 05.5 : le joueur du pack : la borne à la fin de chaque pas (sa base réécrit sa vitesse entre deux pas), liée une fois
	if (!Personnage())
	{
		ACharacter* Pack = Porteur();
		if (Pack && !bPasPackLie && (EstServeur() || Pack->IsLocallyControlled()))
		{
			Pack->OnCharacterMovementUpdated.AddDynamic(this, &UHotPointSac::SurPasPack);
			bPasPackLie = true;
		}
		// très lourd : ni saut (B3) ; rendu dès que le palier baisse
		if (UCharacterMovementComponent* M = Pack ? Pack->GetCharacterMovement() : nullptr; M && (EstServeur() || Pack->IsLocallyControlled()))
		{
			const bool bSautPermis = PermetCourse();
			if (bSautPermis != bSautPackPermis)
			{
				M->SetJumpAllowed(bSautPermis);
				bSautPackPermis = bSautPermis;
			}
		}
		return;
	}
	AHotPointPersonnage* P = Personnage();
	if (!P || !P->EstLigneValide() || (!EstServeur() && !P->IsLocallyControlled()))
	{
		return;
	}
	const bool bActif = PalierCharge > HotPointSacPalier::Leger;
	if (!bActif && !bVitesseChangee)
	{
		return; // au palier léger, ce sac ne touche jamais aux vitesses (les autres systèmes gardent les leurs)
	}
	UHotPointMouvement* Mouvement = P->GetMouvement();
	if (!Mouvement)
	{
		return;
	}
	float Marche = 1.f, Course = 1.f;
	bool bSaut = true;
	Facteurs(Marche, Course, bSaut);
	const bool bTresLourd = PalierCharge >= HotPointSacPalier::TresLourd;
	const FHotPointLigneJoueur& Ligne = P->GetLigne();
	// très lourd : ni course ni saut, par le canal « objet lourd » du composant d'arrestation (il porte aussi le facteur de marche)
	const float MarcheVoulue = Ligne.vitesse_marche_cm_s * (bTresLourd ? 1.f : Marche);
	const float CourseVoulue = Ligne.vitesse_course_cm_s * (bTresLourd ? 1.f : Course);
	if (!FMath::IsNearlyEqual(Mouvement->MaxWalkSpeed, MarcheVoulue))
	{
		Mouvement->MaxWalkSpeed = MarcheVoulue;
	}
	if (!FMath::IsNearlyEqual(Mouvement->GetVitesseCourse(), CourseVoulue))
	{
		Mouvement->DefinirVitesseCourse(CourseVoulue);
	}
	if (EstServeur() && bTresLourd != bObjetLourdMis)
	{
		if (UHotPointArrestation* Arrestation = ArrestationDuPorteur())
		{
			Arrestation->ServeurDefinirObjetLourd(bTresLourd, Marche);
			bObjetLourdMis = bTresLourd;
		}
	}
	bVitesseChangee = bActif;
}

// ============================================================================================================
// Ce qui se voit (chez chaque machine qui affiche)
// ============================================================================================================

void UHotPointSac::OnRep_Apparence()
{
	MettreAJourApparence();
}

void UHotPointSac::MettreAJourApparence()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	ACharacter* P = Porteur();
	USkeletalMeshComponent* Corps = P ? P->GetMesh() : nullptr;
	// seuls les joueurs (un état de joueur) portent un sac ; un civil ou un figurant n'en a pas
	if (!Corps || !Corps->GetSkinnedAsset() || !P->GetPlayerState())
	{
		return;
	}
	if (TailleAffichee == TailleButin && PoliceAffichee == static_cast<int32>(bPolice) && AbimeAffiche == static_cast<int32>(bAbime) && MeshDos)
	{
		return;
	}
	TailleAffichee = TailleButin;
	PoliceAffichee = bPolice;
	AbimeAffiche = bAbime;
	const FHotPointLigneSac& R = HotPointSacTables::Reglages();

	auto Creer = [this, P](const TCHAR* Nom) -> USkeletalMeshComponent*
	{
		USkeletalMeshComponent* Nouveau = NewObject<USkeletalMeshComponent>(P, Nom, RF_Transient);
		Nouveau->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Nouveau->SetGenerateOverlapEvents(false);
		Nouveau->SetCanEverAffectNavigation(false);
		Nouveau->CanCharacterStepUpOn = ECB_No;
		// première personne : le joueur ne voit pas son propre dos (comme son corps, HotPointPersonnage.cpp l.62)
		Nouveau->SetOwnerNoSee(true);
		Nouveau->bCastHiddenShadow = true;
		Nouveau->RegisterComponent();
		return Nouveau;
	};

	// le sac à dos (voleur : 01 ; policier : 02), caché quand le sac de butin prend sa place
	if (!MeshDos)
	{
		MeshDos = Creer(TEXT("SacADos"));
	}
	if (USkeletalMesh* Dos = HotPointSacModeles::Squelettique(ModeleDos()))
	{
		if (MeshDos->GetSkinnedAsset() != Dos)
		{
			MeshDos->SetSkeletalMesh(Dos);
			// relevé du 11/11 : les bretelles du sac à dos sont vers -Y : tourné d'un demi-tour, il les a contre le dos
			HotPointSacModeles::Accrocher(MeshDos, Corps, R.dos_os, SacPlaceSurLeDos(Dos, 180.f, R.dos_z_sac, 1.f, R.dos_y));
		}
	}
	MeshDos->SetVisibility(TailleButin == 0);

	// le sac de butin : sac de sport en travers du dos, à la taille du butin, abîmé s'il vient d'un voleur mis à terre
	if (TailleButin == 0)
	{
		if (MeshButin)
		{
			MeshButin->SetVisibility(false);
		}
		return;
	}
	if (!MeshButin)
	{
		MeshButin = Creer(TEXT("SacDeButin"));
	}
	USkeletalMesh* Butin = HotPointSacModeles::Squelettique(TailleButin <= 2 ? EHotPointModeleSac::SacSport01 : EHotPointModeleSac::SacSport02);
	if (!Butin)
	{
		return;
	}
	const float Echelles[] = { R.echelle_taille_1, R.echelle_taille_2, R.echelle_taille_3, R.echelle_taille_4 };
	const float Echelle = Echelles[FMath::Clamp<int32>(TailleButin, 1, 4) - 1];
	if (MeshButin->GetSkinnedAsset() != Butin)
	{
		MeshButin->SetSkeletalMesh(Butin);
	}
	HotPointSacModeles::Accrocher(MeshButin, Corps, R.dos_os, SacPlaceSurLeDos(Butin, 0.f, R.dos_z_butin, Echelle, R.dos_y));
	if (UMaterialInterface* Matiere = HotPointSacModeles::Matiere(bAbime))
	{
		MeshButin->SetMaterial(0, Matiere);
	}
	MeshButin->SetVisibility(true);

	// il se balance : les bouts et les sangles suivent la physique du pack, le corps du sac reste accroché (D-S6-7)
	if (R.balancement != 0)
	{
		const UPhysicsAsset* Physique = MeshButin->GetPhysicsAsset();
		bool bUnCorps = false;
		for (const FName Os : SacOsQuiBalancent)
		{
			bUnCorps |= Physique && Physique->FindBodyIndex(Os) != INDEX_NONE;
		}
		if (bUnCorps)
		{
			MeshButin->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
			MeshButin->SetCollisionResponseToAllChannels(ECR_Ignore);
			for (const FName Os : SacOsQuiBalancent)
			{
				if (Physique->FindBodyIndex(Os) != INDEX_NONE)
				{
					MeshButin->SetAllBodiesBelowSimulatePhysics(Os, true, true);
					MeshButin->SetAllBodiesBelowPhysicsBlendWeight(Os, 1.f, false, true);
				}
			}
		}
	}
}

void UHotPointSac::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UHotPointSac, Contenu, COND_OwnerOnly);
	DOREPLIFETIME(UHotPointSac, TailleButin);
	DOREPLIFETIME(UHotPointSac, PalierCharge);
	DOREPLIFETIME(UHotPointSac, bAbime);
	DOREPLIFETIME(UHotPointSac, bPolice);
	DOREPLIFETIME(UHotPointSac, bAButin);
}

// 05.5 (04/12) : essais réseau du sac sur le joueur du pack (la touche G n'est pas pressable par une sonde)
namespace HotPointSacConsole
{
	static void Demander(UWorld* Monde, int32 Quoi)
	{
		APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
		UHotPointSac* Sac = PC ? UHotPointSac::De(PC->GetPawn()) : nullptr;
		if (!Sac)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("Sac : pas de sac sur le joueur local"));
			return;
		}
		Sac->DemanderAuProchainPas(Quoi);
		UE_LOG(LogHotPoint, Log, TEXT("Sac : demande %d au prochain pas (%s)"), Quoi, *GetNameSafe(PC->GetPawn()));
	}
	static FAutoConsoleCommandWithWorldAndArgs CommandePoser(TEXT("HotPoint.Sac.Poser"), TEXT("Essais : le joueur local pose (0) ou lance (1) son butin, comme G"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			Demander(Monde, Args.Num() > 0 && Args[0] == TEXT("1") ? 1 : 0);
		}));
	static FAutoConsoleCommandWithWorldAndArgs CommandeTriche(TEXT("HotPoint.Sac.Triche"), TEXT("Essais : tricheur : 3 demandes de pose d'un coup (le serveur doit refuser la 2e et la 3e)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			Demander(Monde, 2);
		}));
}
