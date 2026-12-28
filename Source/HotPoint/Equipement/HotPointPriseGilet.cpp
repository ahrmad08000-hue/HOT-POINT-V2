// La prise du gilet de police : voir HotPointPriseGilet.h

#include "Equipement/HotPointPriseGilet.h"
#include "Player/HotPointTouches.h"
#include "Sac/HotPointSac.h"
#include "Player/HotPointATerrePack.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"
#include "Weapons/HotPointSante.h"

namespace
{
	// Essais réseau sans clavier : 1 = la touche E compte comme tenue chez le joueur local (même chemin que la vraie touche)
	TAutoConsoleVariable<int32> CVarPriseGiletToucheE(TEXT("HotPoint.Gilet.ToucheE"), 0,
		TEXT("Essai : 1 = E tenue pour la prise du gilet de police chez le joueur local"), ECVF_Default);

	// Essai du tricheur : le client envoie lui-même la demande au serveur, sur l'autre joueur le plus proche, sans aucune vérification locale
	FAutoConsoleCommandWithWorldAndArgs CommandeTricheGilet(TEXT("HotPoint.Gilet.Triche"), TEXT("Essai : envoie la demande de prise du gilet sur l'autre joueur le plus proche, sans vérifier (tricheur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* Monde)
		{
			// le joueur local : le personnage qu'il a en main (celui dont la prise envoie ses demandes)
			APawn* Moi = nullptr;
			for (TActorIterator<ACharacter> It(Monde); It && !Moi; ++It)
			{
				if (It->IsLocallyControlled() && UHotPointPriseGilet::De(*It))
				{
					Moi = *It;
				}
			}
			UHotPointPriseGilet* Prise = UHotPointPriseGilet::De(Moi);
			AActor* Autre = nullptr;
			float Mieux = TNumericLimits<float>::Max();
			for (TActorIterator<ACharacter> It(Monde); It && Moi; ++It)
			{
				if (*It != Moi && UHotPointPriseGilet::De(*It))
				{
					const float D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
					if (D < Mieux)
					{
						Mieux = D;
						Autre = *It;
					}
				}
			}
			if (Prise && Autre)
			{
				// envoyée à la prochaine image par le composant lui-même (comme une demande honnête), sans aucune vérification locale
				Prise->CibleTriche = Autre;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("GILET TRICHE : %s envoie la demande sur %s a %.0f cm%s"), *GetNameSafe(Moi), Autre ? *Autre->GetName() : TEXT("personne"), Autre ? Mieux : -1.f, Prise ? TEXT("") : TEXT(" : SANS composant, rien envoye"));
		}));
}

UHotPointPriseGilet::UHotPointPriseGilet()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

UHotPointPriseGilet* UHotPointPriseGilet::De(const AActor* Acteur)
{
	return Acteur ? Acteur->FindComponentByClass<UHotPointPriseGilet>() : nullptr;
}

const FHotPointLignePriseGilet& UHotPointPriseGilet::Ligne()
{
	static FHotPointLignePriseGilet L;
	static bool bLue = false;
	if (!bLue)
	{
		bLue = true;
		TArray<TMap<FString, FString>> Csv;
		HotPointUI::LireCsv(TEXT("Data/PriseGilet.csv"), Csv);
		for (const TMap<FString, FString>& C : Csv)
		{
			if (HotPointUI::Chaine(C, TEXT("Name")) == TEXT("PRISE"))
			{
				L.DureeS = HotPointUI::Nombre(C, TEXT("duree_s"), L.DureeS);
				L.PorteeCm = HotPointUI::Nombre(C, TEXT("portee_cm"), L.PorteeCm);
				L.MargeReseauCm = HotPointUI::Nombre(C, TEXT("marge_reseau_cm"), L.MargeReseauCm);
				L.ConeDeg = HotPointUI::Nombre(C, TEXT("cone_deg"), L.ConeDeg);
				L.ArmureSuffisante = HotPointUI::Nombre(C, TEXT("armure_suffisante"), L.ArmureSuffisante);
				L.GiletPris = FName(*HotPointUI::Chaine(C, TEXT("gilet_pris")));
				L.GiletDonne = FName(*HotPointUI::Chaine(C, TEXT("gilet_donne")));
			}
		}
		if (Csv.Num() == 0)
		{
			UE_LOG(LogHotPoint, Error, TEXT("GILET : Data/PriseGilet.csv illisible : chiffres par defaut"));
		}
	}
	return L;
}

FString UHotPointPriseGilet::Verifier(const FHotPointCasPriseGilet& Cas, const FHotPointLignePriseGilet& L, float MargeCm)
{
	if (Cas.CampDemandeur != EHotPointEquipe::Bandit)
	{
		return TEXT("le demandeur n'est pas un voleur");
	}
	if (Cas.bDemandeurATerre)
	{
		return TEXT("le demandeur est a terre");
	}
	if (Cas.bDemandeurEnVoiture)
	{
		return TEXT("le demandeur est en voiture");
	}
	if (!Cas.bCible)
	{
		return TEXT("aucune cible");
	}
	if (Cas.CampCible != EHotPointEquipe::Police)
	{
		return TEXT("la cible n'est pas un policier");
	}
	if (Cas.bCibleMorte)
	{
		return TEXT("la cible est morte");
	}
	if (!Cas.bCibleATerre)
	{
		return TEXT("la cible n'est pas a terre");
	}
	if (Cas.GiletCible != L.GiletPris)
	{
		return TEXT("la cible ne porte pas de gilet de service");
	}
	if (Cas.DistanceCm > L.PorteeCm + MargeCm)
	{
		return FString::Printf(TEXT("trop loin (%.0f cm, permis %.0f)"), Cas.DistanceCm, L.PorteeCm + MargeCm);
	}
	if (Cas.ArmureDemandeur >= L.ArmureSuffisante && !Cas.bCleUtile)
	{
		return FString::Printf(TEXT("deja mieux protege (%.0f)"), Cas.ArmureDemandeur);
	}
	return FString();
}

FHotPointCasPriseGilet UHotPointPriseGilet::LireCas(const AActor* Demandeur, const AActor* Cible)
{
	FHotPointCasPriseGilet Cas;
	if (const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Demandeur))
	{
		Cas.CampDemandeur = E->GetEquipe();
	}
	const UHotPointSante* SD = Demandeur ? Demandeur->FindComponentByClass<UHotPointSante>() : nullptr;
	Cas.bDemandeurATerre = (SD && (SD->EstATerre() || SD->EstMort())) || UHotPointATerrePack::EstNeutralise(Demandeur);
	Cas.bDemandeurEnVoiture = UHotPointPackJoueur::VoitureDe(Demandeur) != nullptr;
	const UHotPointArmure* AD = Demandeur ? Demandeur->FindComponentByClass<UHotPointArmure>() : nullptr;
	Cas.ArmureDemandeur = AD ? AD->GetArmure() : 0.f;
	const UHotPointSac* Sac = UHotPointSac::De(Demandeur);
	Cas.bCleUtile = Sac && !Sac->ACle(TEXT("CLE_MENOTTES")) && Sac->PlaceCle();
	Cas.bCible = Cible != nullptr && Cible != Demandeur;
	if (!Cas.bCible)
	{
		return Cas;
	}
	if (const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Cible))
	{
		Cas.CampCible = E->GetEquipe();
	}
	const UHotPointSante* SC = Cible->FindComponentByClass<UHotPointSante>();
	Cas.bCibleATerre = SC && SC->EstATerre();
	Cas.bCibleMorte = SC && SC->EstMort();
	const UHotPointArmure* AC = Cible->FindComponentByClass<UHotPointArmure>();
	Cas.GiletCible = AC ? AC->GetGilet() : NAME_None;
	Cas.DistanceCm = Demandeur ? FVector::Dist(Demandeur->GetActorLocation(), Cible->GetActorLocation()) : 1e9f;
	return Cas;
}

double UHotPointPriseGilet::HeureServeur() const
{
	const UWorld* Monde = GetWorld();
	const AGameStateBase* Etat = Monde ? Monde->GetGameState() : nullptr;
	return Etat ? Etat->GetServerWorldTimeSeconds() : (Monde ? Monde->GetTimeSeconds() : 0.0);
}

float UHotPointPriseGilet::GetAvancement() const
{
	if (!CibleEnCours)
	{
		return -1.f;
	}
	const float Duree = FMath::Max(0.01f, Ligne().DureeS);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		return FMath::Clamp(Ecoule / Duree, 0.f, 1.f);
	}
	return FMath::Clamp(static_cast<float>((HeureServeur() - DebutS) / Duree), 0.f, 1.f);
}

void UHotPointPriseGilet::ServeurCommencer_Implementation(AActor* Cible)
{
	ServeurDemarrer(Cible);
}

void UHotPointPriseGilet::ServeurArreter_Implementation()
{
	if (CibleEnCours)
	{
		ServeurCouper(TEXT("touche relachee"));
	}
}

bool UHotPointPriseGilet::ServeurDemarrer(AActor* Cible, FString* Raison)
{
	AActor* Moi = GetOwner();
	if (!Moi || !Moi->HasAuthority())
	{
		return false;
	}
	if (CibleEnCours)
	{
		ServeurCouper(TEXT("nouvelle demande"));
	}
	const FString Refus = Verifier(LireCas(Moi, Cible), Ligne(), Ligne().MargeReseauCm);
	if (Raison)
	{
		*Raison = Refus;
	}
	if (!Refus.IsEmpty())
	{
		++NbRefus;
		UE_LOG(LogHotPoint, Warning, TEXT("GILET : prise de %s sur %s REFUSEE : %s"), *Moi->GetName(), Cible ? *Cible->GetName() : TEXT("rien"), *Refus);
		return false;
	}
	CibleEnCours = Cible;
	DebutS = HeureServeur();
	Ecoule = 0.f;
	const UHotPointSante* S = Moi->FindComponentByClass<UHotPointSante>();
	const UHotPointArmure* A = Moi->FindComponentByClass<UHotPointArmure>();
	ProtectionDebut = (S ? S->GetSante() : 0.f) + (A ? A->GetArmure() : 0.f);
	UE_LOG(LogHotPoint, Warning, TEXT("GILET : prise de %s sur %s COMMENCEE (%.1f s)"), *Moi->GetName(), *Cible->GetName(), Ligne().DureeS);
	return true;
}

void UHotPointPriseGilet::ServeurCouper(const TCHAR* Raison)
{
	if (!CibleEnCours)
	{
		return;
	}
	++NbCoupees;
	UE_LOG(LogHotPoint, Warning, TEXT("GILET : prise de %s sur %s COUPEE apres %.2f s : %s"), *GetOwner()->GetName(), *CibleEnCours->GetName(), Ecoule, Raison);
	CibleEnCours = nullptr;
	DebutS = 0.0;
	Ecoule = 0.f;
}

void UHotPointPriseGilet::ServeurAvancer(float Dt)
{
	AActor* Moi = GetOwner();
	if (!CibleEnCours || !Moi || !Moi->HasAuthority())
	{
		return;
	}
	const FString Refus = Verifier(LireCas(Moi, CibleEnCours), Ligne(), Ligne().MargeReseauCm);
	if (!Refus.IsEmpty())
	{
		ServeurCouper(*Refus);
		return;
	}
	const UHotPointSante* S = Moi->FindComponentByClass<UHotPointSante>();
	UHotPointArmure* A = Moi->FindComponentByClass<UHotPointArmure>();
	if ((S ? S->GetSante() : 0.f) + (A ? A->GetArmure() : 0.f) < ProtectionDebut - 0.01f)
	{
		ServeurCouper(TEXT("le voleur est touche"));
		return;
	}
	Ecoule += Dt;
	if (Ecoule < Ligne().DureeS)
	{
		return;
	}
	AActor* Cible = CibleEnCours;
	// T49 : la clé de menottes vient avec, dans le même geste
	if (UHotPointSac* Sac = UHotPointSac::De(Moi)) { Sac->ServeurRecevoirCle(TEXT("CLE_MENOTTES"), NAME_None); }
	if (A && A->GetArmure() >= Ligne().ArmureSuffisante)
	{
		++NbReussies;
		UE_LOG(LogHotPoint, Warning, TEXT("GILET : %s, deja protege, ne prend que la cle de menottes de %s"), *Moi->GetName(), *Cible->GetName());
		CibleEnCours = nullptr;
		DebutS = 0.0;
		Ecoule = 0.f;
		return;
	}
	UHotPointArmure* AC = Cible->FindComponentByClass<UHotPointArmure>();
	if (!A)
	{
		A = NewObject<UHotPointArmure>(Moi, TEXT("ArmureHotPoint"));
		A->SetIsReplicated(true);
		Moi->AddInstanceComponent(A);
		A->RegisterComponent();
	}
	if (AC)
	{
		AC->ServeurRetirerGilet();
	}
	const bool bMis = A->ServeurEquiperGilet(Ligne().GiletDonne);
	++NbReussies;
	UE_LOG(LogHotPoint, Warning, TEXT("GILET : prise de %s sur %s REUSSIE apres %.2f s : %s porte %s (%.0f) ; %s sans gilet"), *Moi->GetName(), *Cible->GetName(), Ecoule,
		*Moi->GetName(), bMis ? *Ligne().GiletDonne.ToString() : TEXT("RIEN (ligne absente)"), A->GetArmure(), *Cible->GetName());
	CibleEnCours = nullptr;
	DebutS = 0.0;
	Ecoule = 0.f;
}

FString UHotPointPriseGilet::NomGiletDe(const AActor* Acteur)
{
	const UHotPointArmure* A = Acteur ? Acteur->FindComponentByClass<UHotPointArmure>() : nullptr;
	return (A && A->PorteGilet()) ? A->GetGilet().ToString() : FString();
}

FString UHotPointPriseGilet::InviteDe(const AActor* Acteur)
{
	const UHotPointPriseGilet* P = De(Acteur);
	return P ? P->Invite : FString();
}

int32 UHotPointPriseGilet::CampDe(const AActor* Acteur)
{
	const AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Acteur);
	return E ? static_cast<int32>(E->GetEquipe()) : 0;
}

void UHotPointPriseGilet::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ServeurAvancer(DeltaTime);
	}
	TickLocal(DeltaTime);
}

void UHotPointPriseGilet::TickLocal(float DeltaTime)
{
	APawn* Moi = Cast<APawn>(GetOwner());
	APlayerController* PC = Moi ? Cast<APlayerController>(Moi->GetController()) : nullptr;
	if (!PC || !PC->IsLocalController())
	{
		return;
	}
	const FHotPointLignePriseGilet& L = Ligne();
	// la cible : un policier à terre qui porte encore son gilet, devant le regard, à portée (vérifié de nouveau par le serveur)
	ProchaineRecherche -= DeltaTime;
	if (ProchaineRecherche <= 0.f)
	{
		ProchaineRecherche = 0.1f;
		CibleVisee.Reset();
		FVector Oeil;
		FRotator Regard;
		PC->GetPlayerViewPoint(Oeil, Regard);
		const double Cos = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(L.ConeDeg)));
		float Mieux = TNumericLimits<float>::Max();
		for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
		{
			if (*It == Moi || FVector::DistSquared(It->GetActorLocation(), Moi->GetActorLocation()) > FMath::Square(1000.0) || !Verifier(LireCas(Moi, *It), L, 0.f).IsEmpty())
			{
				continue;
			}
			const FVector Vers = (It->GetActorLocation() - Moi->GetActorLocation()).GetSafeNormal2D();
			if (FVector::DotProduct(Vers, Regard.Vector().GetSafeNormal2D()) < Cos)
			{
				continue;
			}
			const float D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
			if (D < Mieux)
			{
				Mieux = D;
				CibleVisee = *It;
			}
		}
	}
	if (CibleTriche.IsValid())
	{
		ServeurCommencer(CibleTriche.Get());
		UE_LOG(LogHotPoint, Warning, TEXT("GILET TRICHE : demande partie vers le serveur (%s)"), *CibleTriche->GetName());
		CibleTriche.Reset();
	}
	const bool bE = (PC->IsInputKeyDown(HotPointTouches::Touche(TEXT("Agir"))) || CVarPriseGiletToucheE.GetValueOnGameThread() != 0) && !UHotPointMenusPack::EstOuvert(GetWorld());
	if (!bE)
	{
		if (bDemandeEnvoyee)
		{
			bDemandeEnvoyee = false;
			ServeurArreter();
		}
	}
	else if (!bDemandeEnvoyee && CibleVisee.IsValid())
	{
		bDemandeEnvoyee = true;
		ServeurCommencer(CibleVisee.Get());
	}
	const FHotPointCasPriseGilet CasVise = LireCas(Moi, CibleEnCours ? CibleEnCours.Get() : CibleVisee.Get());
	const TCHAR* Quoi = CasVise.ArmureDemandeur >= L.ArmureSuffisante ? TEXT("E (maintenir) — Prendre la clé de menottes")
		: (CasVise.bCleUtile ? TEXT("E (maintenir) — Prendre le gilet de police et la clé de menottes") : TEXT("E (maintenir) — Prendre le gilet de police"));
	if (CibleEnCours)
	{
		Invite = Quoi;
		InviteAvancee = GetAvancement();
	}
	else if (CibleVisee.IsValid())
	{
		Invite = Quoi;
		InviteAvancee = -1.f;
	}
	else
	{
		Invite.Reset();
		InviteAvancee = -1.f;
	}
}

void UHotPointPriseGilet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHotPointPriseGilet, CibleEnCours);
	DOREPLIFETIME(UHotPointPriseGilet, DebutS);
}
