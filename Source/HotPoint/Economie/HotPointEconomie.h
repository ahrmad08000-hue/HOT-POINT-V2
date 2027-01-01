// L'économie du jeu (T102 à T108, fiche TASKS/T102-economie.md ; règles : Docs/GDD-COMPLET/19-ECONOMIE.md).
// Des calculs purs, sans état : chaque chiffre vient de Data/Economie/Regles.csv, réglé par Tools/economie/simuler.py.
// Le serveur seul s'en sert pour payer et faire payer (UHotPointSalon) ; l'écran du salon les lit pour afficher les mêmes montants.

#pragma once

#include "CoreMinimal.h"
#include "HotPointEconomie.generated.h"

/** L'état d'une voiture du garage ; plus c'est haut, plus c'est grave */
UENUM()
enum class EHotPointEtatGarage : uint8
{
	Bonne,
	Abimee,
	/** À la fourrière */
	Saisie,
	/** Moteur cassé */
	Detruite
};

/** Une ligne de la facture de fin de partie : ce qui entre (+) ou sort (-) */
USTRUCT()
struct FHotPointLigneFacture
{
	GENERATED_BODY()

	UPROPERTY()
	FString Texte;
	UPROPERTY()
	int32 Montant = 0;
};

namespace HotPointEconomie
{
	float Regle(const TCHAR* Nom, float ParDefaut);
	void Recharger();
	/** Cette part [%] d'un montant, arrondie */
	int32 Part(int32 Montant, float Pct);

	// ---- Voitures ----
	/** Le prix d'une voiture après la molette « prix_voiture_pct » */
	int32 PrixVoiture(int32 Prix);
	int32 Immatriculation(int32 Prix);
	int32 Express(int32 Prix);
	int32 Reprise(int32 Prix, bool bAbimee);
	/** Remettre en état ; couverte : la franchise seulement */
	int32 Reparation(int32 Prix, EHotPointEtatGarage Etat, bool bCouverte);
	int32 Entretien(int32 Prix);
	int32 Assurance(int32 Prix);

	// ---- Gains ----
	/** Gros lot : ce que le réseau paie pour ce butin sorti par une seule personne */
	int32 GrosLot(int32 Dollars);
	/** Le policier : solde du temps de service, primes d'arrestation et part des saisies */
	int32 MinutesPayees(int32 Minutes);
	int32 Solde(int32 Minutes, int32 Arrestations, int32 Saisies);
	bool EstDebutant(int32 Niveau);
}
