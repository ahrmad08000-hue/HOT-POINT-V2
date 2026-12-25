// Un véhicule que le serveur conduit seul, par les voies de la ville, d'un point à un autre (T80 : le fourgon et la navette du passeur).
// Le pilote, les chemins et l'évitement sont ceux de la police (08.15) ; pas de conducteur : les touches sont données à la voiture.
// À garder à une adresse fixe (le pilote garde un lien vers lui) : dans un TUniquePtr ou un TSharedPtr.

#pragma once

#include "CoreMinimal.h"
#include "Police/Voiture/HotPointRoutesPolice.h"
#include "Vehicles/Poursuite/HotPointEvitement.h"
#include "Vehicles/Poursuite/HotPointPiloteIA.h"

class AHotPointVoiture;

struct FHotPointVolantRoute : FHotPointEvitement
{
	FHotPointVolantRoute() = default;
	FHotPointVolantRoute(const FHotPointVolantRoute&) = delete;
	FHotPointVolantRoute& operator=(const FHotPointVolantRoute&) = delete;

	/** Une fois, quand la voiture est posée (LignePilote : Data/PiloteIA.csv) */
	void Preparer(AHotPointVoiture* V, FName LignePilote);
	/** À chaque image : rouler vers But et s'y arrêter */
	void Aller(const FVector& But, float ArretM, float VitesseMaxKmh, double T, float Dt);
	/** À chaque image : rester sur place */
	void Freiner();
	/** Le but a changé */
	void NouveauBut() { Pilote.RefaireChemin(); }

	FHotPointPiloteIA Pilote;
	/** Le chemin qui lui reste (refait chaque seconde depuis sa place) */
	FHotPointCheminRoute Chemin;
	TWeakObjectPtr<AHotPointVoiture> Voiture;

private:
	float ButZ = 0.f;
};
