#include "ModeleArme/HotPointTireurPersonnage.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

UHotPointTireurPersonnage::UHotPointTireurPersonnage()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	// posé par le serveur (comme UHotPointTirPack), il doit exister aussi chez le joueur : répliqué, sans aucune donnée envoyée
	// (chaque machine lit son propre personnage)
	SetIsReplicatedByDefault(true);
}

UHotPointTireurPersonnage::FFournisseurs& UHotPointTireurPersonnage::Fournisseurs()
{
	static FFournisseurs F;
	return F;
}

double UHotPointTireurPersonnage::Maintenant() const
{
	const UWorld* Monde = GetWorld();
	return Monde ? Monde->GetTimeSeconds() : 0.0;
}

void UHotPointTireurPersonnage::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Suivre();
}

void UHotPointTireurPersonnage::Suivre()
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	const FFournisseurs& F = Fournisseurs();
	const double T = Maintenant();
	const bool bVoulueVisee = F.Visee && Pion ? F.Visee(Pion) : false;
	const bool bVoulueSprint = F.Sprint && Pion ? F.Sprint(Pion) : false;
	if (bVoulueVisee && !bVisee)
	{
		ViseeDepuis = T;
	}
	bVisee = bVoulueVisee;
	if (!bVoulueSprint && bSprint)
	{
		SprintFini = T;
	}
	bSprint = bVoulueSprint;
	EHotPointAllure Nouvelle = HotPointModeleArme::AllureDepuisPersonnage(Cast<ACharacter>(Pion), bSprint);
	if (F.Glissade && Pion && F.Glissade(Pion))
	{
		Nouvelle = EHotPointAllure::Glissade;
	}
	if (Nouvelle != Allure)
	{
		AllurePrecedente = Allure;
		Allure = Nouvelle;
		AllureDepuis = T;
	}
	// l'arme : chaque changement est daté (le serveur accepte encore un instant l'arme d'avant)
	const FName ArmeVue = DonnerArmeEnMain();
	if (ArmeVue != ArmeSuivie)
	{
		ArmeQuittee = ArmeSuivie;
		ArmeQuitteeA = T;
		ArmeSuivie = ArmeVue;
	}
}

bool UHotPointTireurPersonnage::AvaitArmeRecemment(FName Arme, double FenetreS) const
{
	// l'arme du dernier suivi (changée depuis moins d'une image), ou celle quittée il y a au plus FenetreS secondes
	return !Arme.IsNone() && (Arme == ArmeSuivie || (Arme == ArmeQuittee && Maintenant() - ArmeQuitteeA <= FenetreS));
}

bool UHotPointTireurPersonnage::CourtMaintenant()
{
	Suivre(); // la posture vient peut-être d'arriver : l'état lu juste après doit être à jour
	const APawn* Pion = Cast<APawn>(GetOwner());
	const FFournisseurs& F = Fournisseurs();
	return F.Sprint && Pion && F.Sprint(Pion);
}

FName UHotPointTireurPersonnage::DonnerArmeEnMain() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	const FFournisseurs& F = Fournisseurs();
	return F.Arme && Pion ? F.Arme(Pion) : ArmeParDefaut;
}

FHotPointEtatTireur UHotPointTireurPersonnage::DonnerEtatTireur() const
{
	const double T = Maintenant();
	FHotPointEtatTireur E;
	E.Allure = Allure;
	E.AllurePrecedente = AllurePrecedente;
	E.AllureDepuisS = static_cast<float>(FMath::Min(T - AllureDepuis, 10.0));
	E.bVisee = bVisee;
	E.ViseeDepuisS = bVisee ? static_cast<float>(FMath::Min(T - ViseeDepuis, 10.0)) : 0.f;
	E.SprintFiniDepuisS = bSprint ? 0.f : static_cast<float>(FMath::Min(T - SprintFini, 10.0));
	return E;
}

FVector UHotPointTireurPersonnage::DonnerOeil() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (!Pion)
	{
		return FVector::ZeroVector;
	}
	const APlayerController* PC = Cast<APlayerController>(Pion->GetController());
	if (PC && PC->IsLocalController() && PC->PlayerCameraManager)
	{
		return PC->PlayerCameraManager->GetCameraLocation(); // ce que voit le joueur
	}
	return Pion->GetPawnViewLocation();
}

FVector UHotPointTireurPersonnage::DonnerVisee() const
{
	const APawn* Pion = Cast<APawn>(GetOwner());
	if (!Pion)
	{
		return FVector::ForwardVector;
	}
	const APlayerController* PC = Cast<APlayerController>(Pion->GetController());
	if (PC && PC->IsLocalController())
	{
		return PC->GetControlRotation().Vector(); // la caméra du joueur
	}
	return Pion->GetBaseAimRotation().Vector(); // ce que le serveur connaît de son regard
}
