// 08 (p) (06/12, fiche TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md) : MESURE du budget réseau. Le canal d'acteur du moteur, qui
// compte en plus les octets réellement envoyés par classe d'acteur (UChannel::SendBunch est virtuelle, Engine/Classes/Engine/Channel.h:159).
// Employé seulement quand le serveur est lancé avec -HotPointCanaux (UHotPointPiloteReseau::PostInitProperties) : la partie normale garde le
// canal du moteur.

#pragma once

#include "CoreMinimal.h"
#include "Engine/ActorChannel.h"
#include "HotPointCanalActeur.generated.h"

UCLASS(transient, customConstructor)
class HOTPOINT_API UHotPointCanalActeur : public UActorChannel
{
	GENERATED_BODY()

public:
	UHotPointCanalActeur(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()) : UActorChannel(ObjectInitializer) {}

	virtual FPacketIdRange SendBunch(FOutBunch* Bunch, bool Merge) override;

	/** Octets envoyés par classe d'acteur depuis la dernière remise à zéro (tous les joueurs ensemble) */
	static TMap<FName, int64>& Octets();
	static void RemettreAZero();
};
