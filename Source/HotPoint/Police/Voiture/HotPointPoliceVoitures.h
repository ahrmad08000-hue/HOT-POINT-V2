// 08.15 (fiche TASKS/T0815-police-voiture.md) : les voitures des policiers IA (serveur). Combien il en faut, d'où elles arrivent (par la
// route, hors de vue), et ce que deviennent celles qu'ils laissent. Le central (UHotPointPolice) l'appelle ; il ne décide pas du nombre de
// policiers : une voiture est la place d'un des policiers voulus, jamais un de plus.

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLignesJeu.h"
#include "Subsystems/WorldSubsystem.h"
#include "Vehicles/Poursuite/HotPointTerrainVoiture.h"
#include "HotPointPoliceVoitures.generated.h"

class AHotPointPolicierIA;
class AHotPointVoiture;
class UHotPointPolice;

UCLASS()
class HOTPOINT_API UHotPointPoliceVoitures : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPoliceVoitures* Get(const UObject* Contexte);

	/** HotPoint.Police.Voitures : 0 jamais, 1 oui sauf pendant les essais automatiques des autres tâches, 2 toujours */
	static bool Permises();

	/** Les agents du central qui ont une voiture : au volant, ou descendus tout près d'elle */
	static int32 NbEquipages(const UHotPointPolice& Police);

	/** Voitures voulues pour ce palier, et le palier de leurs conducteurs (recherchés débutants : une de moins, conducteurs plus doux) */
	static int32 Voulues(const FHotPointLignePolice& L, int32 Palier, bool bDebutants, int32& PalierConducteur);

	/** Tous les recherchés de cette liste sont-ils débutants (niveau 4 ou moins) ? Un joueur sans carrière ne l'est pas */
	static bool SontDebutants(const TArray<APlayerState*>& Joueurs);

	/** Un endroit de la rue d'où arriver, hors de vue, relié à Centre par les voies ; faux s'il n'y en a pas */
	bool ChoisirDepart(const FHotPointLignePolice& L, const FVector& Centre, FVector& Lieu, float& LacetDeg);

	/** Pose une voiture de police (roues au sol, Lieu : le sol) et y assoit cet agent ; nul (rien de posé) si l'un des deux échoue */
	AHotPointVoiture* Equiper(AHotPointPolicierIA* Agent, const FVector& Lieu, float LacetDeg, int32 PalierConducteur, int32 Rang);

	/** Un joueur (son corps ou sa voiture) est à moins de ProcheCm de Lieu, ou le voit à moins de VueCm sans rien entre eux */
	bool UnJoueurVoit(const FVector& Lieu, float ProcheCm, float VueCm) const;

	/** Une voiture que son policier laisse : retirée quand elle ne sert plus et que personne ne la regarde */
	void Suivre(AHotPointVoiture* Voiture);

	/** Coincée : si personne ne la voit, l'agent et sa voiture sont retirés (vrai) */
	bool RetirerSiPersonneNeVoit(AHotPointPolicierIA* Agent);

	/** À chaque image du central : les conducteurs suivent le palier, les voitures laissées s'en vont */
	void Avancer(UHotPointPolice& Police, const FHotPointLignePolice& L, int32 PalierConducteur, float DeltaS);

	/** Rend les départs reproductibles (essais) */
	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }

	const TArray<TWeakObjectPtr<AHotPointVoiture>>& GetVoitures() const { return Voitures; }

	/** 27/12 : par où passer hors des rues, commun à toutes les voitures de police */
	FHotPointTerrainVoiture& GetTerrain() { return Terrain; }

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	/** Les voitures posées ici (et pas encore disparues), et depuis quand chacune est vide [s] */
	TArray<TWeakObjectPtr<AHotPointVoiture>> Voitures;
	TMap<TWeakObjectPtr<AHotPointVoiture>, float> VideDepuis;
	float ReleveS = 0.f;
	int32 ProchainModele = 0;
	FRandomStream Hasard = FRandomStream(static_cast<int32>(FPlatformTime::Cycles()));
	FHotPointTerrainVoiture Terrain;
};
