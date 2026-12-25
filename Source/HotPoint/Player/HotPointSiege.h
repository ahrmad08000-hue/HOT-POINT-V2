// T81 : la place d'un passager à l'arrière d'un véhicule conduit par le serveur (fourgon du passeur). Son contrôleur possède ce siège tant
// qu'il est à bord, comme il possède la voiture quand il conduit : ni marche, ni arme ; il regarde autour de lui. Posé et retiré par
// UHotPointConduitePack ; envoyé à son seul joueur.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "HotPointSiege.generated.h"

class AHotPointVoiture;
class UCameraComponent;
class USpringArmComponent;

UCLASS(NotPlaceable)
class AHotPointSiege : public APawn
{
	GENERATED_BODY()

public:
	AHotPointSiege();

	/** Serveur : le fixe au véhicule, pour ce corps */
	void Installer(AHotPointVoiture* V, APawn* Assis);
	AHotPointVoiture* GetVehicule() const { return Vehicule; }
	/** Le personnage du joueur, caché à bord */
	APawn* GetCorps() const { return Corps; }

	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Depuis quand la souris ne bouge plus [s] : la caméra revient derrière le véhicule */
	float SansSourisS = 10.f;

	UPROPERTY(Replicated)
	TObjectPtr<AHotPointVoiture> Vehicule;
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Corps;
	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<USpringArmComponent> Bras;
	UPROPERTY(VisibleAnywhere, Category = "HotPoint")
	TObjectPtr<UCameraComponent> Camera;
};
