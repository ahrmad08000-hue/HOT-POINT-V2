// T12 (20/12) : les tables de la carrière (fiche TASKS/T12-donnees-carriere.md ; règles : Docs/GDD-COMPLET/01, 02 §5, 08 R1 et R4).
// Un CSV de Data/ par table, lu sur le disque comme les autres tables du jeu ; aucun chiffre ici.
//   Motivations, ObjectifsVie, Mesures  : pourquoi on joue ce personnage, et les 4 paliers de chaque mobile
//   Rangs, Grades                       : le nom du niveau (deux camps) et ce qu'un grade de police ouvre
//   Notoriete, NotorietePaliers         : ce qui fait connaître un voleur, et ce que cela change
//   MeritePolice                        : le pendant pour la police
//   Plans, Signatures, Commandes, LegendeDepart, Bilan, Carriere (réglages)

#pragma once

#include "CoreMinimal.h"

namespace HotPointCarriereTables
{
	/** VOLEUR, POLICE ou TOUS dans les tables */
	enum class ECamp : uint8 { Voleur, Police, Tous };
	inline bool PourCamp(ECamp C, bool bPolice) { return C == ECamp::Tous || (C == ECamp::Police) == bPolice; }

	struct FMotivation
	{
		FName Nom;
		ECamp Camp = ECamp::Voleur;
		FString NomAffiche, Histoire;
		FName BonusType;
		float BonusValeur = 0.f;
		/** Le bonus ne dure que ce nombre de parties réussies (0 : toujours) */
		int32 BonusParties = 0;
		FName OptionPression;
	};

	struct FObjectif
	{
		FName Nom, Motivation, Mesure;
		int32 Palier = 0;
		double Seuil = 0.0;
		FString Titre;
		/** XP ou POINT_COMPETENCE */
		FName Recompense;
		int32 RecompenseValeur = 0;
	};

	/** Comment une mesure avance : elle s'additionne, garde son plus haut, ou compte une série qui retombe à zéro */
	enum class EMode : uint8 { Somme, Max, Serie };
	struct FMesure
	{
		FName Nom;
		EMode Mode = EMode::Somme;
		ECamp Camp = ECamp::Tous;
	};

	struct FRang
	{
		FName Nom;
		ECamp Camp = ECamp::Voleur;
		int32 NiveauMin = 1, NiveauMax = 1;
		FString NomAffiche, Description;
	};

	struct FGrade
	{
		FName Nom;
		int32 PointsIntuition = 0;
		/** Ce que CE grade ajoute (les grades du dessous restent ouverts) ; Armoire : ce que l'armoire du commissariat rend */
		TArray<FName> Objets, Pouvoirs, Armoire;
	};

	struct FSourceNotoriete
	{
		FName Nom;
		float Valeur = 0.f, ParUnite = 0.f;
		/** Au plus (ou au moins, pour une perte) ce total par partie, en % */
		float PlafondPartie = 0.f;
		/** Compte tout de suite sur la notoriété gardée ; sinon : à encaisser en sortant libre */
		bool bImmediat = false;
	};

	struct FPalierNotoriete
	{
		FName Nom;
		FString NomAffiche;
		float SeuilMin = 0.f, TemoinS = 0.f, MenaceS = 0.f, RabaisPct = 0.f;
		bool bTenuePrecise = false, bPrimeVisible = false, bTableauHonneur = false;
		int32 PointsChaudsPalier4 = 0;
	};

	struct FSourceMerite
	{
		FName Nom;
		float Valeur = 0.f, ParUnite = 0.f, PctPartie = 0.f, PlafondPartie = 0.f;
	};

	struct FPlan
	{
		FName Nom, Condition;
		ECamp Camp = ECamp::Voleur;
		FString NomAffiche, Titre, Description;
		float Seuil = 0.f, SeuilParNiveau = 0.f;
		int32 JoueursMin = 1;
		/** 0 : caché et refusé tant que le jeu ne permet pas de le réussir */
		bool bPret = true;
		float BonusNotorietePct = 0.f, NotorietePlus = 0.f, BonusXpPct = 0.f, PrixPct = 0.f;
		float SeuilPour(int32 Niveau) const { return Seuil + SeuilParNiveau * FMath::Max(0, Niveau - 1); }
	};

	struct FSignature
	{
		FName Nom;
		FString NomAffiche, Description;
		bool bSale = false;
		int32 Cout = 0, NiveauMin = 1;
		float EffetRayonPct = 0.f, DureeMin = 0.f;
	};

	struct FCommande
	{
		FName Nom, Objet, TypeLieu;
		float BonusPct = 0.f;
		int32 NiveauMin = 1;
		FString NomAffiche, Description;
	};

	struct FLegendeDepart
	{
		FName Nom;
		bool bGarde = false;
		int32 Valeur = 0;
	};

	/** Le plan d'une partie : sans plan, raté, réussi */
	enum class EPlan : int8 { Aucun = -1, Rate = 0, Reussi = 1 };
	struct FBilan
	{
		FName Nom;
		bool bPartieGagnee = false;
		EPlan Plan = EPlan::Aucun;
		FString Titre, Phrase;
		bool bGardeRecompensePlan = false;
	};

	const TArray<FMotivation>& Motivations();
	const TArray<FObjectif>& Objectifs();
	const TArray<FMesure>& Mesures();
	const TArray<FRang>& Rangs();
	const TArray<FGrade>& Grades();
	const TArray<FSourceNotoriete>& Notoriete();
	const TArray<FPalierNotoriete>& PaliersNotoriete();
	const TArray<FSourceMerite>& Merite();
	const TArray<FPlan>& Plans();
	const TArray<FSignature>& Signatures();
	const TArray<FCommande>& Commandes();
	const TArray<FLegendeDepart>& LegendeDepart();
	const TArray<FBilan>& Bilans();

	const FMotivation* Motivation(FName Nom);
	/** L'objectif d'un palier (1 à 4) ; nul au-delà du dernier */
	const FObjectif* Objectif(FName Mobile, int32 Palier);
	const FMesure* Mesure(FName Nom);
	const FRang* Rang(bool bPolice, int32 Niveau);
	/** T36 : le numéro du grade de ce niveau de policier (1 : Gardien … 7 : Divisionnaire) */
	int32 NumeroGrade(int32 NiveauPolice);
	/** T36 : le numéro du grade qui ouvre cet objet, ce pouvoir ou cette part de l'armoire ; 0 : aucun grade demandé */
	int32 GradeQuiOuvre(FName Quoi);
	/** T36 : le nom d'un grade et son premier niveau */
	FString NomGrade(int32 Numero, int32* NiveauMin = nullptr);
	/** « Niveau 6 » (voleur), « Brigadier · niv. 6 » (police) */
	FString LibelleNiveau(bool bPolice, int32 Niveau);
	const FPalierNotoriete* PalierNotoriete(float Pct);
	/** Data/GrandsCoups.csv : le rang (0 à 5) d'un type de lieu qui fait un grand coup ; -1 : lieu ordinaire */
	int32 RangGrandCoup(FName TypeLieu);
	const FBilan* Bilan(bool bPartieGagnee, EPlan Plan);
	/** Data/Carriere.csv */
	float Reglage(const TCHAR* Nom, float ParDefaut);

	void Recharger();
	/** Contrôle croisé de toutes les tables (trous de niveaux, paliers manquants, objets ou lieux inconnus…) */
	bool Verifier(TArray<FString>& Erreurs);
}
