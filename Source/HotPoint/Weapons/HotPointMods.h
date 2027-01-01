// T16 : les accessoires d'arme (Data/Mods.csv ; fiche TASKS/T16-atelier-armes.md).
// Trois emplacements par arme (bouche, optique, crosse). Ils s'achètent au salon, se montent à l'atelier (établi de la planque ou du
// commissariat), et partent en ville avec l'arme. Le serveur décide de tout ; les accessoires portés sont envoyés à tout le monde
// (chacun voit le silencieux de l'autre, et les deux machines tirent avec les mêmes chiffres).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointMods.generated.h"

class APawn;

/** Une arme (Data/Armes.csv) et ses accessoires (Data/Mods.csv), dans un camp */
USTRUCT()
struct FHotPointMontage
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Arme;

	UPROPERTY(SaveGame)
	TArray<FName> Mods;

	UPROPERTY(SaveGame)
	bool bPolice = false;
};

/** Les accessoires d'une arme cumulés : 1 = rien de changé */
struct FHotPointEffetsMods
{
	float Degats = 1.f;
	float Bruit = 1.f;
	/** 0 : plus de flamme au canon */
	float Flash = 1.f;
	float ReculV = 1.f;
	float ReculH = 1.f;
	float Dispersion = 1.f;
	float Hanche = 1.f;
	float Visee = 1.f;
	/** La gêne de la marche en visant */
	float Marche = 1.f;
	/** La durée de la mise en joue */
	float MiseEnJoue = 1.f;
	float Chargeur = 1.f;
	float Recharge = 1.f;
	/** 0 : pas de lunette montée */
	float Zoom = 0.f;
	float ChampDeg = 0.f;
	float LampeM = 0.f;
	bool bLaser = false;
};

namespace HotPointMods
{
	enum class EEmplacement : uint8 { Bouche, Optique, Crosse };

	struct FMod
	{
		FName Nom;
		EEmplacement Emplacement = EEmplacement::Bouche;
		TArray<FName> Armes;
		/** Les chiffres de la ligne, tels quels (en pour cent) */
		float DegatsPct = 0.f, BruitPct = 0.f, FlashPct = 0.f, ReculVPct = 0.f, ReculHPct = 0.f, DispersionPct = 0.f, HanchePct = 0.f,
			ViseePct = 0.f, MarchePct = 0.f, MiseEnJouePct = 0.f, Zoom = 0.f, ChampDeg = 0.f, ChargeurPct = 0.f, RechargePct = 0.f, LampeM = 0.f;
		bool bLaser = false;
		/** Le modèle monté sur l'arme (vide : rien de visible) */
		FString Maillage;
		FVector Echelle = FVector::OneVector;
		FString Phrase;
	};

	/** Où les accessoires se posent sur une arme (Data/Mods_Places.csv), dans le repère de l'arme : Y = le canon, Z = le haut */
	struct FPlaces
	{
		FVector Bouche = FVector::ZeroVector, Optique = FVector::ZeroVector, Dessous = FVector::ZeroVector, Cote = FVector::ZeroVector;
	};

	const TArray<FMod>& Liste();
	const FMod* Trouver(FName Nom);
	bool Places(FName Arme, FPlaces& Sortie);
	bool Compatible(FName Mod, FName Arme);
	const TCHAR* NomEmplacement(EEmplacement E);
	FHotPointEffetsMods Cumuler(const TArray<FName>& Mods);
	/** Le chargeur d'une arme avec ses accessoires */
	int32 Chargeur(int32 Base, const FHotPointEffetsMods& E);
	/** Les effets des accessoires que ce personnage porte sur cette arme (rien : tout à 1) */
	FHotPointEffetsMods DuPersonnage(const AActor* Personnage, FName Arme);
	/** Les accessoires qu'il porte sur cette arme */
	TArray<FName> PortesPar(const AActor* Personnage, FName Arme);
	bool Verifier(TArray<FString>& Erreurs);
	void Recharger();
}

/** Les accessoires des armes qu'un personnage emporte : posé par le serveur au départ, envoyé à tout le monde */
UCLASS(ClassGroup = (HotPoint))
class UHotPointAccessoires : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointAccessoires();

	static UHotPointAccessoires* De(const AActor* Personnage);
	/** Serveur : ces montages-là sont sur lui (le composant est créé au besoin) */
	static void ServeurPoser(APawn* Personnage, const TArray<FHotPointMontage>& Montages);

	const TArray<FHotPointMontage>& GetMontages() const { return Montages; }
	TArray<FName> Mods(FName Arme) const;
	/** Compte les changements reçus : l'arme se rhabille quand il bouge */
	int32 GetVersion() const { return Version; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(ReplicatedUsing = OnRep_Montages)
	TArray<FHotPointMontage> Montages;

	UFUNCTION()
	void OnRep_Montages() { ++Version; }

	int32 Version = 0;
};
