// 08.15 (GAME_DESIGN §10 « Voiture saisie » ; fiche TASKS/T0815-police-voiture.md) : la voiture saisie, décidée par le serveur seul.
//
// Un voleur recherché au volant, à 5 km/h ou moins, avec contre lui une voiture de police conduite (joueur ou IA, à 6 m) ou un policier
// debout (à 2 m de la caisse), sans rien entre eux : une barre monte. Pleine (5 s), il est sorti du côté libre et sa voiture est fermée à
// tous, puis disparaît. Il n'est pas arrêté : il court.
//   - Un coup de gaz ne suffit pas : au-dessus de 5 km/h la barre redescend aussi vite ; elle retombe à zéro quand la voiture a fait 4 m
//     à cette allure, ou que plus aucun policier n'est contre elle. Pousser la voiture de police au pas ne dégage pas.
//   - Le compte appartient à la voiture : descendre et remonter ne l'efface pas (10 s) ; en descendre barre à moitié pleine, c'est la perdre.
//   - Une voiture de police volée n'est pas détruite : la police la reprend.
// Chiffres : Data/DegatsVoitures.csv (saisie_*). L'état affiché est répliqué par la voiture (AHotPointVoiture::GetSaisie01).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointSaisie.generated.h"

class AHotPointVoiture;

/** Le compte d'une voiture (règle pure, essayée sans monde) */
struct FHotPointCompteSaisie
{
	/** Secondes tenues */
	float TenueS = 0.f;
	/** Où elle a commencé d'être tenue */
	FVector Ou = FVector::ZeroVector;
	/** Depuis quand personne n'est plus contre elle ; depuis quand elle n'a plus de conducteur recherché [s] */
	float SansPoliceS = 0.f;
	float SansConducteurS = 0.f;
	/** Saisie : depuis [s] */
	bool bSaisie = false;
	float SaisieDepuisS = 0.f;
};

/** Ce que le serveur voit d'elle à cet instant */
struct FHotPointCasSaisie
{
	bool bConducteurRecherche = false;
	bool bPoliceContre = false;
	float Kmh = 0.f;
	FVector Ou = FVector::ZeroVector;
};

UCLASS()
class HOTPOINT_API UHotPointSaisie : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointSaisie* Get(const UObject* Contexte);

	/** Fait avancer le compte de Dt secondes ; vrai quand la voiture vient d'être saisie. À effacer quand il ne reste rien (EstVide). */
	static bool Compter(FHotPointCompteSaisie& C, const FHotPointCasSaisie& Cas, float Dt);
	static bool EstVide(const FHotPointCompteSaisie& C) { return C.TenueS <= 0.f && !C.bSaisie; }

	/** Un policier (en voiture ou debout) est-il contre cette voiture, sans rien entre eux ? */
	bool PoliceContre(const AHotPointVoiture* V) const;

	/** La distance entre les caisses de deux voitures, ou d'une voiture et d'un point [cm] */
	static double DistanceBords(const AHotPointVoiture* A, const AHotPointVoiture* B);
	static double DistanceBord(const AHotPointVoiture* A, const FVector& P);

	/** Serveur : saisie tout de suite */
	void ServeurSaisir(AHotPointVoiture* V);
	int32 GetNbSaisies() const { return NbSaisies; }

	//~ Begin UTickableWorldSubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End UTickableWorldSubsystem interface

private:
	void Avancer(float Dt);
	TMap<TWeakObjectPtr<AHotPointVoiture>, FHotPointCompteSaisie> Comptes;
	float Attente = 0.f;
	int32 NbSaisies = 0;
};
