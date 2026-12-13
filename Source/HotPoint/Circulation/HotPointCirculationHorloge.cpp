// POINT CHAUD — TM4 circulation : l'heure du serveur mesurée par chaque invité (voir l'en-tête)

#include "Circulation/HotPointCirculationHorloge.h"
#include "Engine/World.h"

AHotPointCirculationHorloge::AHotPointCirculationHorloge()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	bReplicates = true;
	bOnlyRelevantToOwner = true;
	bAlwaysRelevant = false;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(1.f);
}

void AHotPointCirculationHorloge::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	if (HasAuthority())
	{
		// la réponse part dans l'image de la réception, après l'avance du temps : son heure d'envoi est celle de cette image
		const double Envoi = W->GetTimeSeconds();
		for (const FDemande& D : Demandes)
		{
			ClientRepondre(D.HeureClient, D.Recu, Envoi);
		}
		Demandes.Reset();
		return;
	}
	if (W->GetNetMode() == NM_Client && W->GetTimeSeconds() >= ProchaineDemande)
	{
		// 10 demandes rapides au début (une mesure juste en 1 s), puis une par seconde
		ProchaineDemande = W->GetTimeSeconds() + (NbDemandes < 10 ? 0.1 : 1.0);
		++NbDemandes;
		ServeurDemander(W->GetTimeSeconds());
	}
}

void AHotPointCirculationHorloge::ServeurDemander_Implementation(double HeureClient)
{
	// reçue avant l'avance du temps de l'image (LevelTick.cpp l.1574) : l'heure de réception est celle de l'image d'avant
	const UWorld* W = GetWorld();
	if (W && Demandes.Num() < 8)
	{
		Demandes.Add({ HeureClient, W->GetTimeSeconds() });
	}
}

void AHotPointCirculationHorloge::ClientRepondre_Implementation(double HeureClient, double ServeurRecu, double ServeurEnvoi)
{
	const UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	// reçue avant l'avance du temps, comme chez le serveur : les deux trajets sont comptés de la même façon
	const double Maintenant = W->GetTimeSeconds();
	const double AllerRetour = FMath::Max(0.0, (Maintenant - HeureClient) - (ServeurEnvoi - ServeurRecu));
	const double Decalage = ServeurEnvoi + AllerRetour * 0.5 - Maintenant;
	if (Mesures.Num() >= 8)
	{
		Mesures.RemoveAt(0);
	}
	Mesures.Add({ Decalage, AllerRetour });
	// NTP : la mesure de l'aller-retour le plus court est la moins faussée par les files d'attente
	int32 Meilleure = 0;
	for (int32 K = 1; K < Mesures.Num(); ++K)
	{
		if (Mesures[K].AllerRetour < Mesures[Meilleure].AllerRetour)
		{
			Meilleure = K;
		}
	}
	MeilleurDecalage = Mesures[Meilleure].Decalage;
	MeilleurAllerRetour = Mesures[Meilleure].AllerRetour;
	bConnu = true;
}

bool AHotPointCirculationHorloge::DecalageConnu(double& Decalage, double& AllerRetour) const
{
	Decalage = MeilleurDecalage;
	AllerRetour = MeilleurAllerRetour;
	return bConnu;
}
