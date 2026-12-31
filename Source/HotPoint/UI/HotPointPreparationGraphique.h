#pragma once

#include "CoreMinimal.h"

// Une file peut se remplir de nouveau au chargement d'un quartier.
// La jauge décrit la file courante, pas le pourcentage du chargement complet.
struct FHotPointPreparationGraphique
{
    uint32 Restants = 0;
    uint32 Pic = 0;
    double DebutAttente = -1.0;

    void Relever(uint32 Nombre)
    {
        Restants = Nombre;
        Pic = FMath::Max(Pic, Nombre);
    }

    float Progression() const
    {
        return Pic ? 1.f - float(Restants) / float(Pic) : 0.f;
    }

    // Seulement quand le jeu serait prêt à rendre la main au joueur.
    bool Attendre(double Maintenant)
    {
        if (!Restants) return false;
        if (DebutAttente < 0.) DebutAttente = Maintenant;
        return Maintenant - DebutAttente < 2.;
    }
};
