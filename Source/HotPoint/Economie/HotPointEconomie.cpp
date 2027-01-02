#include "Economie/HotPointEconomie.h"

#include "HotPoint.h"
#include "Partie/HotPointPartieDonnees.h"
#include "UI/HotPointTextes.h"

namespace HotPointEconomie
{
	namespace Prive
	{
		TMap<FName, float> Regles;
		bool bLu = false;

		void Lire()
		{
			if (bLu) { return; }
			bLu = true;
			Regles.Reset();
			TArray<TMap<FString, FString>> Lignes;
			if (!HotPointUI::LireCsv(TEXT("Data/Economie/Regles.csv"), Lignes) || Lignes.IsEmpty())
			{
				UE_LOG(LogHotPoint, Error, TEXT("Economie : Data/Economie/Regles.csv absent ou vide"));
			}
			for (const TMap<FString, FString>& L : Lignes) { Regles.Add(FName(*HotPointUI::Chaine(L, TEXT("Name"))), HotPointUI::Nombre(L, TEXT("valeur"))); }
		}
	}

	float Regle(const TCHAR* Nom, float ParDefaut)
	{
		Prive::Lire();
		const float* V = Prive::Regles.Find(FName(Nom));
		return V ? *V : ParDefaut;
	}

	void Recharger() { Prive::bLu = false; }

	int32 Part(int32 Montant, float Pct) { return static_cast<int32>(FMath::RoundToInt64(static_cast<double>(FMath::Max(0, Montant)) * FMath::Max(0.f, Pct) / 100.0)); }

	int32 PrixVoiture(int32 Prix) { return Prix <= 0 ? 0 : FMath::Max(1, Part(Prix, Regle(TEXT("prix_voiture_pct"), 100.f))); }
	int32 Immatriculation(int32 Prix) { return Prix <= 0 ? 0 : Part(Prix, Regle(TEXT("immatriculation_pct"), 8.f)) + FMath::RoundToInt(Regle(TEXT("immatriculation_fixe"), 100.f)); }
	int32 Express(int32 Prix) { return Part(Prix, Regle(TEXT("express_pct"), 10.f)); }
	int32 Reprise(int32 Prix, bool bAbimee) { return Part(Prix, bAbimee ? Regle(TEXT("reprise_abimee_pct"), 30.f) : Regle(TEXT("reprise_pct"), 45.f)); }

	int32 Reparation(int32 Prix, EHotPointEtatGarage Etat, bool bCouverte)
	{
		float Pct = 0.f;
		switch (Etat)
		{
		case EHotPointEtatGarage::Abimee: Pct = Regle(TEXT("abimee_pct"), 1.f); break;
		case EHotPointEtatGarage::Saisie: Pct = Regle(TEXT("fourriere_pct"), 2.f); break;
		case EHotPointEtatGarage::Detruite: Pct = Regle(TEXT("detruite_pct"), 4.f); break;
		default: return 0;
		}
		return Part(Prix, Pct * (bCouverte ? Regle(TEXT("franchise_pct"), 20.f) / 100.f : 1.f));
	}

	int32 Entretien(int32 Prix) { return Prix <= 0 ? 0 : Part(Prix, Regle(TEXT("entretien_pct"), 0.2f)) + FMath::RoundToInt(Regle(TEXT("entretien_fixe"), 10.f)); }
	int32 Assurance(int32 Prix) { return Prix <= 0 ? 0 : Part(Prix, Regle(TEXT("assurance_pct"), 1.f)) + FMath::RoundToInt(Regle(TEXT("assurance_fixe"), 10.f)); }

	int32 GrosLot(int32 Dollars)
	{
		const int32 D = FMath::Max(0, Dollars);
		const int32 S1 = FMath::Max(0, FMath::RoundToInt(Regle(TEXT("gros_lot_1"), 2500.f)));
		const int32 S2 = FMath::Max(S1, FMath::RoundToInt(Regle(TEXT("gros_lot_2"), 5000.f)));
		return FMath::Min(D, S1) + Part(FMath::Min(D, S2) - S1, Regle(TEXT("gros_lot_1_pct"), 50.f)) + Part(D - S2, Regle(TEXT("gros_lot_2_pct"), 25.f));
	}

	int32 MinutesPayees(int32 Minutes)
	{
		const float Fin = HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan);
		const int32 Plafond = Fin > 0.f && Fin < 86400.f ? FMath::FloorToInt(Fin / 60.f) : 59;
		return FMath::Clamp(Minutes, 0, Plafond);
	}

	int32 Solde(int32 Minutes, int32 Arrestations, int32 Saisies)
	{
		return FMath::RoundToInt(MinutesPayees(Minutes) * Regle(TEXT("police_solde_minute"), 10.f) + FMath::Max(0, Arrestations) * Regle(TEXT("police_prime_arrestation"), 250.f))
			+ Part(Saisies, Regle(TEXT("police_part_saisie_pct"), 25.f));
	}

	bool EstDebutant(int32 Niveau) { return Niveau <= FMath::RoundToInt(Regle(TEXT("debutant_niveau"), 3.f)); }
}
