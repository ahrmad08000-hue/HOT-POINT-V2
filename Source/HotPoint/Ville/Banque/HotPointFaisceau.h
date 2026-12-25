// Un faisceau mobile (TG1F, 25/12) : un rayon rouge en travers d'un couloir, qui monte et descend sans arrêt entre 30 cm et 1,70 m.
//   - c'est un piège (AHotPointPiege, ligne FAISCEAUX de Data/Dispositifs.csv : alarme muette, coupé coupure_s au coffret) ;
//   - on le passe au bon moment : dessous, accroupi, quand il est haut ; dessus, en sautant, quand il est bas ;
//   - sa hauteur se calcule de l'heure du serveur, la même sur toutes les machines : rien n'est envoyé pour le mouvement ;
//   - le serveur seul juge le contact (il traverse le corps d'un voleur à pied) ; un policier ne le déclenche jamais.

#pragma once

#include "CoreMinimal.h"
#include "Pieges/HotPointPiege.h"
#include "HotPointFaisceau.generated.h"

class AHotPointBanque;
class APawn;
class UStaticMeshComponent;

UCLASS(NotBlueprintable)
class AHotPointFaisceau : public AHotPointPiege
{
	GENERATED_BODY()

public:
	AHotPointFaisceau();

	/** Serveur : longueur (cm), durée d'un aller-retour (s) et avance de départ (s) */
	void Initialiser(AHotPointBanque* InBanque, float InLongueurCm, float InTourS, float InAvanceS);

	/** La hauteur du rayon au-dessus du sol (cm) à une heure du serveur */
	static float HauteurCm(double TempsS, float TourS, float AvanceS);
	/** Le rayon traverse-t-il ce corps ? Local : le centre du corps dans le repère du faisceau (cm) */
	static bool Touche(const FVector& Local, float RayonCorps, float DemiHauteurCorps, float LongueurCm, float HauteurRayonCm);

	float GetLongueurCm() const { return LongueurCm; }

	virtual void Tick(float DeltaS) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void ServeurSurveiller(float Hauteur);

	UPROPERTY(VisibleAnywhere, Category = "Faisceau") TObjectPtr<UStaticMeshComponent> Rayon;
	UPROPERTY(VisibleAnywhere, Category = "Faisceau") TObjectPtr<UStaticMeshComponent> BoitierG;
	UPROPERTY(VisibleAnywhere, Category = "Faisceau") TObjectPtr<UStaticMeshComponent> BoitierD;

	UPROPERTY(Replicated) TObjectPtr<AHotPointBanque> Banque;
	UPROPERTY(Replicated) float LongueurCm = 500.f;
	UPROPERTY(Replicated) float TourS = 5.f;
	UPROPERTY(Replicated) float AvanceS = 0.f;
};
