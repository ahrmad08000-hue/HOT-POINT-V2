// Types communs à tous les modules (ARCHITECTURE.md §3, module Core) : les camps et la description d'un crime.
// Core ne dépend d'aucun autre module du jeu : tout le monde peut l'inclure.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HotPointTypes.generated.h"

/** Le camp d'un joueur (GAME_DESIGN §3). Prototype : choix libre en arrivant (T09). */
UENUM(BlueprintType)
enum class EHotPointEquipe : uint8
{
	Aucune,
	Police,
	Bandit,
	Civil
};

/** Ce qui rend un joueur « recherché » ou fait monter la chaleur (GAME_DESIGN §5 et §8) */
UENUM(BlueprintType)
enum class EHotPointTypeCrime : uint8
{
	/** Alarme d'un cambriolage */
	Alarme,
	/** Alarme d'une voiture volée */
	VolVoiture,
	/** Un coup de feu */
	Tir,
	/** Un coup de couteau ou de poing */
	Coup,
	/** Arme ou objet illégal sorti dehors */
	ObjetIllegalSorti,
	/** Sac de butin porté */
	ButinPorte
};

/** La description d'un crime, envoyée avec l'événement « crime commis » */
USTRUCT(BlueprintType)
struct FHotPointCrime
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	EHotPointTypeCrime Type = EHotPointTypeCrime::Alarme;

	/** Celui qui a commis le crime (un personnage) */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	TObjectPtr<AActor> Auteur = nullptr;

	/** Celui qui l'a subi : la personne touchée par un tir ou un coup (nul sinon) */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	TObjectPtr<AActor> Victime = nullptr;

	/** Où : le centre de la zone de recherche donnée à la police */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	FVector Lieu = FVector::ZeroVector;

	/** La valeur du butin volé, en pièces (0 s'il n'y en a pas) */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	float ValeurButin = 0.f;

	/** L'acte de chaleur (une ligne de ChaleurActes.csv : TIR_PISTOLET, CAMBRIOLAGE...). Vide : Heat prend celui du type de crime */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	FName Acte;

	/** 03.3 : le nom du lieu (AHotPointLieu::GetNomLieu) quand le crime vient d'un lieu ; la police le voit marqué (L21) */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	FName NomLieu;

	/** T48 : fait sur une serrure (HotPointSerrures) : le moteur a déjà donné le bruit et la trace de sa façon, pas d'autre */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	bool bSurSerrure = false;

	/** T60 : cette alarme ne s'entend pas (banque) : la police reçoit ALARME_SILENCIEUSE, le voleur n'est pas prévenu */
	UPROPERTY(BlueprintReadWrite, Category = "Crime")
	bool bMuette = false;
};
