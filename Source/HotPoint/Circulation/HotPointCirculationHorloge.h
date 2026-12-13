// POINT CHAUD — TM4 circulation : l'heure du serveur mesurée par chaque invité (échange de Cristian, 1989)
//
// Pourquoi : l'heure que donne AGameStateBase::GetServerWorldTimeSeconds() chez un client est celle du serveur au moment de l'envoi
// (Engine/Source/Runtime/Engine/Private/GameStateBase.cpp l.164 : décalage = heure reçue - heure du client, sans le trajet), et le ping
// du moteur retire le temps d'image du serveur (NetConnection.cpp l.3096 : RTTExclFrame). Le demi-ping ne rattrape donc pas tout :
// mesuré dans HotPoint.TM4.Reseau, l'heure du serveur vue par l'invité avait 35,6 ms de retard (49 cm à 50 km/h).
// Méthode : l'invité envoie son heure ; le serveur note l'heure de réception (UWorld::Tick reçoit avant d'avancer le temps :
// LevelTick.cpp l.1574 puis l.1610) et répond avec l'heure d'envoi ; l'invité retire le temps passé chez le
// serveur et prend la moitié du reste pour le trajet (le serveur répond dans l'image de la réception, après l'avance du temps). Des 8 dernières mesures, celle de l'aller-retour le plus court est gardée (NTP).
// Un acteur par joueur distant, posé par le serveur, à qui seul ce joueur est pertinent (RPC permis : il en est propriétaire).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "HotPointCirculationHorloge.generated.h"

UCLASS(NotPlaceable, Transient)
class HOTPOINT_API AHotPointCirculationHorloge : public AInfo
{
	GENERATED_BODY()

public:
	AHotPointCirculationHorloge();
	virtual void Tick(float DeltaSeconds) override;

	/** Client : le décalage mesuré (heure du serveur - heure du monde du client) [s] ; faux tant qu'aucune réponse n'est venue */
	bool DecalageConnu(double& Decalage, double& AllerRetour) const;

	UFUNCTION(Server, Unreliable)
	void ServeurDemander(double HeureClient);

	UFUNCTION(Client, Unreliable)
	void ClientRepondre(double HeureClient, double ServeurRecu, double ServeurEnvoi);

private:
	// serveur : les demandes reçues, à répondre dans l'image suivante
	struct FDemande { double HeureClient; double Recu; };
	TArray<FDemande> Demandes;
	// client
	double ProchaineDemande = 0.0;
	int32 NbDemandes = 0;
	struct FMesure { double Decalage; double AllerRetour; };
	TArray<FMesure> Mesures;
	double MeilleurDecalage = 0.0, MeilleurAllerRetour = 0.0;
	bool bConnu = false;
};
