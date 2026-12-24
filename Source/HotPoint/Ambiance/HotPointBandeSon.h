#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "HotPointBandeSon.generated.h"

class UAudioComponent;
class USoundBase;

enum class EHotPointSon : uint8
{
	Survol, Clic, Valider, Retour, Lancer, Salon, Route, Nitro, Contact, Carrosserie, Aucun
};

/** Un seul mix par joueur local. Les moteurs et les chocs du monde restent en 3D. */
UCLASS()
class UHotPointBandeSon : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void Interface(EHotPointSon Son);
	void Impact(float Force01);

private:
	bool Tic(float Dt);
	void Jouer(EHotPointSon Son, float Gain, float Hauteur = 1.f);
	void Fond(EHotPointSon Piste, float Gain);
	UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> Sons;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Musique;
	FTSTicker::FDelegateHandle Tictac;
	EHotPointSon EnCours = EHotPointSon::Aucun;
	float DernierGain = 0.f;
	double SurvolDepuis = -1.;
	double ChocDepuis = -1.;
	float DernierChoc = 0.f;
	double NitroDepuis = -1.;
	bool bTurboAvant = false;
};
