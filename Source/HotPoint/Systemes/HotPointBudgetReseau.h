// 08 (p) levier 3 (06/12, fiche TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md) : le BUDGET RÉSEAU par classe d'acteur.
// Sur le serveur seulement : chaque acteur répliqué dont une classe (lui ou un parent) commence par un nom de Data/BudgetReseau.csv reçoit
// sa fréquence d'envoi et son minimum (AActor::SetNetUpdateFrequency, Actor.h:4624 ; SetMinNetUpdateFrequency, Actor.h:4636).
// HotPoint.Reseau.Budget 0 : rien n'est changé (mesure avant/après au banc).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointBudgetReseau.generated.h"

UCLASS()
class HOTPOINT_API UHotPointBudgetReseau : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointBudgetReseau, STATGROUP_Tickables); }
	virtual bool IsTickableInEditor() const override { return false; }

private:
	struct FRegle
	{
		FString Classe;
		float Frequence = 100.f;
		float FrequenceMin = 2.f;
	};
	void Charger();

	TArray<FRegle> Regles;
	bool bCharge = false;
	double Prochain = 0.0;
	/** Acteurs déjà réglés (pour ne régler qu'une fois) */
	TSet<TWeakObjectPtr<AActor>> Regles_Faits;
};
