// Le sous-système des distributeurs (T06d D2, D4 à D9, D16) : sur le serveur, un AHotPointDistributeur par ligne de
// Data/VilleNeuve/Distributeurs_VilleNeuve.csv (ville neuve) ; tient l'état de chaque grappe (recharge de 10 min comptée pour
// tout le serveur, une alarme par visite), le butin du forçage, les retraits à la carte volée (limite par heure, codes connus,
// essais au hasard) et les codes appris d'un civil (D8 : le système des civils l'appelle quand un bandit voit, trouve ou se fait
// donner un code).

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "Ville/Commerces/HotPointVilleLignes.h"
#include "HotPointDistributeurs.generated.h"

class AHotPointDistributeur;
class AHotPointPersonnage;

UCLASS()
class UHotPointDistributeurs : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointDistributeurs* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;

	const TArray<TObjectPtr<AHotPointDistributeur>>& GetDistributeurs() const { return Distributeurs; }
	const FHotPointLigneDistributeur& GetRegles() const { return Regles; }

	/** Serveur : pose un distributeur (essais, ou un lieu porteur posé à la main) */
	AHotPointDistributeur* Poser(FName Nom, FName Grappe, FName Porteur, const FTransform& Place, const FString& NomAffiche);

	// ---- Les règles (serveur ; appelées par le distributeur) ----

	/** D6 : le premier forçage d'une grappe pendant sa visite fait sonner l'alarme de toute la grappe et ouvre la recharge */
	void ServeurDebutForcage(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit);
	/** D4 : 55 à 160 $ chauds, le distributeur vidé jusqu'à la fin de la recharge de sa grappe ; renvoie le montant (0 : refusé) */
	int32 ServeurFinForcage(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit);
	/** D9 : un retrait de 10 s avec une carte volée ; vrai s'il a payé (20 à 80 $) */
	bool ServeurRetrait(AHotPointDistributeur* Distributeur, AHotPointPersonnage* Bandit, FString& MessageOut);
	/** Le retrait est-il permis maintenant (carte, limite par heure) ? */
	bool PeutRetirer(const AHotPointPersonnage* Bandit, FString& RaisonOut) const;
	/** Le texte de la ligne « E » d'un retrait (code connu, ou l'essai n sur 3) */
	FString TexteRetrait(const AHotPointPersonnage* Bandit) const;

	/** D8 : un bandit connaît le code d'une carte (vu, noté, donné sous la menace) : son prochain retrait réussit */
	void ServeurApprendreCode(AActor* Bandit);
	int32 CodesConnus(const AActor* Bandit) const;

	/** Une grappe est-elle en recharge, et jusqu'à quand (temps du serveur) */
	bool GrappeEnRecharge(FName Grappe, double* FinOut = nullptr) const;

	/** Essais : graine, recharge forcée, et le compte des alarmes */
	void SetGraine(int32 Graine) { Hasard.Initialize(Graine); }
	void FinirRechargePourTest(FName Grappe);
	int32 GetNbAlarmes() const { return NbAlarmes; }

private:
	struct FGrappe
	{
		double RechargeFinS = -1.0;
		bool bAlarmeDeLaVisite = false;
		FTimerHandle Minuterie;
	};
	struct FCartes
	{
		/** Codes connus (vus, notés, donnés) : un par carte */
		int32 Codes = 0;
		/** Essais au hasard faits sur la carte en cours */
		int32 Essais = 0;
		/** Le code noté de la carte en cours a-t-il été tiré (5 %, une fois par carte) */
		bool bNoteTire = false;
		TArray<double> Retraits;
	};

	void OuvrirRecharge(FName Grappe);
	void FinirRecharge(FName Grappe);
	TArray<AHotPointDistributeur*> DeLaGrappe(FName Grappe) const;

	UPROPERTY()
	TArray<TObjectPtr<AHotPointDistributeur>> Distributeurs;

	FHotPointLigneDistributeur Regles;
	TMap<FName, FGrappe> Grappes;
	TMap<TWeakObjectPtr<AActor>, FCartes> Cartes;
	FRandomStream Hasard;
	bool bPoses = false;
	int32 NbAlarmes = 0;
};
