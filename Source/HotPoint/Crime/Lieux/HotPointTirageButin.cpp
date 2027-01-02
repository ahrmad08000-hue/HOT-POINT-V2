// Le tirage du butin d'un point de fouille : voir HotPointTirageButin.h

#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointTablesLieux.h"
#include "Math/RandomStream.h"
#include "GameFramework/Pawn.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPresencePartie.h"

float BonusButinVille(float TempsEnVilleS)
{
	const float Maximum = FMath::Clamp(HotPointPartieDonnees::Reglage(TEXT("butin_bonus_max_pct"), 50.f), 0.f, 50.f);
	const float Duree = FMath::Max(1.f, HotPointPartieDonnees::Reglage(TEXT("butin_bonus_duree_s"), 3000.f));
	return Maximum * FMath::Clamp(TempsEnVilleS / Duree, 0.f, 1.f);
}

float ChanceButinVille(const FHotPointLigneButin& Ligne, float Bonus)
{
	const float Base = Ligne.chance_pct;
	if (Bonus <= 0.f || (Ligne.categorie != TEXT("ARME") && Ligne.categorie != TEXT("OBJET"))
		|| Base > HotPointPartieDonnees::Reglage(TEXT("butin_rare_seuil_pct"), 25.f)) { return Base; }
	return FMath::Min(100.f, Base * (1.f + FMath::Min(Bonus, 50.f) / 100.f));
}

TArray<FHotPointObjetTire> TirerLignes(const TArray<FHotPointLigneButin>& Lignes, bool bVisiteOuverte, FRandomStream& Hasard, float Bonus)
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
		if (Hasard.FRand() * 100.f >= ChanceButinVille(Ligne, Bonus))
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

TArray<FHotPointObjetTire> TirerButin(FName TypeLieu, FName Objectif, bool bVisiteOuverte, FRandomStream& Hasard, const APawn* Bandit)
{
	float Bonus = 0.f;
	if (Bandit && Bandit->HasAuthority())
	{
		const UHotPointPartie* P = UHotPointPartie::Get(Bandit);
		const UHotPointPresencePartie* Presence = UHotPointPresencePartie::Get(Bandit);
		if (P && Presence && P->GetCamp(Bandit->GetPlayerState()) == EHotPointEquipe::Bandit)
		{
			Bonus = BonusButinVille(Presence->TempsEnVilleS(Bandit->GetPlayerState()));
		}
	}
	return TirerLignes(HotPointTablesLieux::ButinDeLObjectif(TypeLieu, Objectif), bVisiteOuverte, Hasard, Bonus);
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
