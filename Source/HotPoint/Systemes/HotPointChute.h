// Les dégâts de chute (S16, fiche TASKS/TS16-systemes-complets.md, élément C1 ; logique du composant AC_FallDamage du pack CMC, réécrite).
//   - Le SERVEUR décide : à chaque atterrissage d'un personnage qui a une santé (UHotPointSante : joueurs, policiers IA, employés),
//     la vitesse verticale d'arrivée donne une hauteur équivalente (v² / 2g), et Data/Chute.csv les dégâts :
//     rien sous 4 m (un étage, un muret, le toit d'une voiture), puis proportionnels jusqu'à la santé entière à 16 m (mis à terre,
//     jamais tué : GAME_DESIGN §6). Aucun auteur : ni crime, ni chaleur.
//   - Le client n'envoie rien : son atterrissage local ne compte pas (le serveur rejoue le mouvement de chaque client).
//   - Le composant est posé par le sous-système UHotPointChuteMonde sur chaque personnage qui apparaît (aucun fichier d'une autre
//     session n'est modifié) ; il n'existe que sur le serveur et ne se réplique pas.
//   - Le son de l'atterrissage et la secousse de la vue sont faits chez chaque client par les bruits de pas (HotPointPas.h).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "Systemes/HotPointSystemesDonnees.h"
#include "HotPointChute.generated.h"

class ACharacter;
class UHotPointSante;

UCLASS(ClassGroup = (HotPoint))
class HOTPOINT_API UHotPointChute : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointChute();

	/** Serveur : applique la chute d'une vitesse verticale d'arrivée [cm/s, négative en descendant] ; renvoie les dégâts appliqués */
	float ServeurAtterrir(float VitesseVerticaleCmS);

	/** Essais : la dernière chute vue par ce composant (hauteur équivalente [m], dégâts) */
	float GetDerniereHauteurM() const { return DerniereHauteurM; }
	float GetDerniersDegats() const { return DerniersDegats; }
	int32 GetNombreChutes() const { return NombreChutes; }

	/** Relit Data/Chute.csv (commande HotPoint.Pas.Relire) */
	void Relire() { Ligne = HotPointSystemes::LireChute(); }

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	//~ End UActorComponent interface

private:
	UFUNCTION()
	void SurAtterrissage(const FHitResult& Touche);

	FHotPointLigneChute Ligne;
	double DebutS = 0.0;
	float DerniereHauteurM = 0.f;
	float DerniersDegats = 0.f;
	int32 NombreChutes = 0;
};

/** Pose UHotPointChute sur chaque personnage qui a une santé, sur le serveur (et en partie solo) */
UCLASS()
class HOTPOINT_API UHotPointChuteMonde : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;

	/** Le composant de chute d'un acteur (nul sur un client ou sans santé) */
	static UHotPointChute* De(const AActor* Acteur);

	/** Pose le composant si l'acteur est un personnage avec une santé et qu'il n'en a pas (serveur) */
	void Equiper(AActor* Acteur);

private:
	FDelegateHandle Apparitions;
};
