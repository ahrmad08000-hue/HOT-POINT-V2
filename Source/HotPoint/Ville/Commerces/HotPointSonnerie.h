// La sonnerie d'alarme d'un lieu (commerce, distributeur, banque ; T06a E5, T06d D6, TB1 B7) : une cloche électrique de magasin
// calculée (aucun son d'alarme dans les packs : demandé au créateur, fichier des demandes ; en attendant, le son est fabriqué comme
// le klaxon des voitures, USynthComponent, Vehicles/Voiture/HotPointSonVoiture.h l.264) et une lampe rouge qui clignote.
// Chaque machine qui a un joueur la fait sonner d'après l'état répliqué de son lieu ; rien sur un serveur dédié.
//
// La cloche : un marteau frappe un timbre ~20 fois par seconde (sonnerie de magasin à timbre, 220 V) ; chaque coup excite les
// partiels d'une cloche (rapports inharmoniques 1 ; 2,76 ; 5,40 ; 8,93, d'après les modes d'une plaque circulaire) qui
// s'éteignent en ~40 ms : le « drrrring » continu qu'on entend à 100 m (GTA Online : portée de l'alarme, T06d D6).

#pragma once

#include "CoreMinimal.h"
#include <atomic>
#include "Components/SynthComponent.h"
#include "HotPointSonnerie.generated.h"

class UPointLightComponent;

struct FHotPointSonnerieParametres
{
	std::atomic<bool> bSonne{ false };
	std::atomic<float> Volume{ 1.f };
	std::atomic<int64> Echantillons{ 0 };
};

UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointSonnerie : public USynthComponent
{
	GENERATED_BODY()

public:
	UHotPointSonnerie(const FObjectInitializer& ObjectInitializer);

	/** Allume ou coupe la sonnerie et la lampe (chaque machine, d'après l'état répliqué) ; PorteeM : où le son s'éteint */
	void Definir(bool bSonne, float PorteeM = 100.f);
	bool Sonne() const { return bSonneDemande; }
	int64 GetEchantillons() const { return P->Echantillons.load(std::memory_order_relaxed); }

	/** Hors du jeu (essais) : DureeS secondes de sonnerie */
	static TArray<float> RendreHorsJeu(int32 TauxHz, float DureeS);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& InParams) override;

private:
	TSharedRef<FHotPointSonnerieParametres, ESPMode::ThreadSafe> P;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Lampe;

	bool bSonneDemande = false;
	float PorteeActuelleM = 0.f;
	float Phase = 0.f;
};
