// Le tirage du butin d'un point de fouille : voir HotPointTirageButin.h

#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointTablesLieux.h"
#include "Math/RandomStream.h"

TArray<FHotPointObjetTire> TirerLignes(const TArray<FHotPointLigneButin>& Lignes, bool bVisiteOuverte, FRandomStream& Hasard)
{
	static const FName Ouvert(TEXT("OUVERT"));
	static const FName Ferme(TEXT("FERME"));

	TArray<FHotPointObjetTire> Objets;
	TSet<FName> GroupesFinis;
	for (const FHotPointLigneButin& Ligne : Lignes)
	{
		if ((Ligne.quand == Ouvert && !bVisiteOuverte) || (Ligne.quand == Ferme && bVisiteOuverte))
		{
			continue;
		}
		if (!Ligne.groupe.IsNone() && GroupesFinis.Contains(Ligne.groupe))
		{
			continue;
		}
		if (Hasard.FRand() * 100.f >= Ligne.chance_pct)
		{
			continue;
		}
		if (!Ligne.groupe.IsNone())
		{
			GroupesFinis.Add(Ligne.groupe);
		}
		FHotPointObjetTire Objet;
		Objet.Categorie = Ligne.categorie;
		Objet.Objet = Ligne.objet;
		Objet.Quantite = Hasard.RandRange(Ligne.quantite_min, FMath::Max(Ligne.quantite_min, Ligne.quantite_max));
		Objets.Add(Objet);
	}
	return Objets;
}

TArray<FHotPointObjetTire> TirerButin(FName TypeLieu, FName Objectif, bool bVisiteOuverte, FRandomStream& Hasard)
{
	return TirerLignes(HotPointTablesLieux::ButinDeLObjectif(TypeLieu, Objectif), bVisiteOuverte, Hasard);
}

int32 ValeurPiecesFouille(const TArray<FHotPointObjetTire>& Objets)
{
	static const FName Pieces(TEXT("PIECES"));
	int32 Total = 0;
	for (const FHotPointObjetTire& Objet : Objets)
	{
		Total += Objet.Categorie == Pieces ? Objet.Quantite : 0;
	}
	return Total;
}
