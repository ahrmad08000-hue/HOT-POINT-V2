// Personnalisation des joueurs (TP1) : le choix enregistré du joueur. Voir HotPointProfilPersonnage.h

#include "Personnages/HotPointProfilPersonnage.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"
#include "HotPoint.h"

FString UHotPointProfilPersonnage::EmplacementEditeur(int32 Instance)
{
	return FString::Printf(TEXT("ProfilPersonnage_Editeur%d"), Instance);
}

FString UHotPointProfilPersonnage::Emplacement(const UWorld* Monde)
{
	FString Nom;
	if (FParse::Value(FCommandLine::Get(), TEXT("ProfilPersonnage="), Nom) && !Nom.IsEmpty())
	{
		return FString::Printf(TEXT("ProfilPersonnage_%s"), *Nom);
	}
	if (Monde && Monde->WorldType == EWorldType::PIE)
	{
		// plusieurs joueurs dans l'éditeur, sur le même disque : un emplacement par instance
		return EmplacementEditeur(Monde->GetOutermost()->GetPIEInstanceID());
	}
	return TEXT("ProfilPersonnage");
}

bool UHotPointProfilPersonnage::Charger(const UWorld* Monde, FHotPointApparence& ApparenceOut)
{
	const FString Nom = Emplacement(Monde);
	if (!UGameplayStatics::DoesSaveGameExist(Nom, 0))
	{
		return false;
	}
	const UHotPointProfilPersonnage* Profil = Cast<UHotPointProfilPersonnage>(UGameplayStatics::LoadGameFromSlot(Nom, 0));
	if (!Profil)
	{
		return false;
	}
	ApparenceOut = Profil->Apparence;
	return true;
}

bool UHotPointProfilPersonnage::ChargerPourCamp(const UWorld* Monde, bool bPolice, FHotPointApparence& ApparenceOut)
{
	const FString Nom = Emplacement(Monde);
	const UHotPointProfilPersonnage* Profil = UGameplayStatics::DoesSaveGameExist(Nom, 0) ? Cast<UHotPointProfilPersonnage>(UGameplayStatics::LoadGameFromSlot(Nom, 0)) : nullptr;
	if (!Profil)
	{
		return false;
	}
	const EHotPointEquipe Camp = bPolice ? EHotPointEquipe::Police : EHotPointEquipe::Bandit;
	ApparenceOut = Profil->Apparence;
	if (bPolice && !Profil->TenuePolice.IsNone())
	{
		ApparenceOut.Tenue = Profil->TenuePolice;
	}
	FString Raison;
	if (!HotPointPersonnages::Valider(ApparenceOut, Camp, Raison))
	{
		ApparenceOut = HotPointPersonnages::AccorderAuCamp(ApparenceOut, Camp);
	}
	return HotPointPersonnages::Valider(ApparenceOut, Camp, Raison);
}

bool UHotPointProfilPersonnage::EnregistrerPourCamp(const UWorld* Monde, const FHotPointApparence& Apparence, bool bPolice)
{
	const FString Nom = Emplacement(Monde);
	UHotPointProfilPersonnage* Profil = UGameplayStatics::DoesSaveGameExist(Nom, 0) ? Cast<UHotPointProfilPersonnage>(UGameplayStatics::LoadGameFromSlot(Nom, 0)) : nullptr;
	if (!Profil)
	{
		Profil = Cast<UHotPointProfilPersonnage>(UGameplayStatics::CreateSaveGameObject(UHotPointProfilPersonnage::StaticClass()));
		if (!Profil)
		{
			return false;
		}
		Profil->Apparence.Tenue = HotPointPersonnages::ParDefaut(EHotPointEquipe::Bandit).Tenue;
	}
	const FName TenueVoleur = Profil->Apparence.Tenue;
	Profil->Apparence = Apparence;
	if (bPolice)
	{
		Profil->TenuePolice = Apparence.Tenue;
		Profil->Apparence.Tenue = TenueVoleur;
	}
	return UGameplayStatics::SaveGameToSlot(Profil, Nom, 0);
}

bool UHotPointProfilPersonnage::EnregistrerDans(const FString& Nom, const FHotPointApparence& Apparence)
{
	UHotPointProfilPersonnage* Profil = Cast<UHotPointProfilPersonnage>(UGameplayStatics::CreateSaveGameObject(UHotPointProfilPersonnage::StaticClass()));
	if (!Profil)
	{
		return false;
	}
	Profil->Apparence = Apparence;
	return UGameplayStatics::SaveGameToSlot(Profil, Nom, 0);
}

bool UHotPointProfilPersonnage::Enregistrer(const UWorld* Monde, const FHotPointApparence& Apparence)
{
	return EnregistrerDans(Emplacement(Monde), Apparence);
}

void UHotPointProfilPersonnage::Effacer(const UWorld* Monde)
{
	UGameplayStatics::DeleteGameInSlot(Emplacement(Monde), 0);
}

static FAutoConsoleCommandWithWorld GCommandeRecreer(
	TEXT("HotPoint.Personnage.Recreer"),
	TEXT("Efface le personnage enregistré sur ce PC : l'écran de création s'ouvrira à la prochaine arrivée (TP1)"),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
	{
		UHotPointProfilPersonnage::Effacer(Monde);
		UE_LOG(LogHotPoint, Display, TEXT("TP1 : personnage enregistré effacé (%s)"), *UHotPointProfilPersonnage::Emplacement(Monde));
	}));
