#include "Vehicles/Voiture/HotPointProfilPoursuite.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

const TMap<FName, FHotPointProfilPoursuite>& FHotPointProfilPoursuite::Catalogue()
{
	// Le nom de la carrosserie distingue aussi les quatre paires partageant une mécanique du pack.
	static const auto Fiches = []
	{
		TMap<FName, FHotPointProfilPoursuite> Resultat;
		for (const TCHAR* Fichier : { TEXT("VoituresJouables.csv"), TEXT("ConduiteComplement.csv") })
		{
			FString Texte;
			if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data") / Fichier)))
			{
				UE_LOG(LogHotPoint, Error, TEXT("Conduite : %s absent"), Fichier);
				continue;
			}
			const FCsvParser Csv(Texte);
			const auto& Lignes = Csv.GetRows();
			if (Lignes.IsEmpty()) continue;
			TMap<FString, int32> Colonnes;
			for (int32 I = 0; I < Lignes[0].Num(); ++I) Colonnes.Add(Lignes[0][I], I);
			for (int32 I = 1; I < Lignes.Num(); ++I)
			{
				auto Lire = [&](const TCHAR* Cle) -> FString
				{
					const int32* Index = Colonnes.Find(Cle);
					return Index && Lignes[I].IsValidIndex(*Index) ? FString(Lignes[I][*Index]).TrimStartAndEnd() : FString();
				};
				const FName Nom(*Lire(TEXT("nom")));
				const FString Type = Lire(TEXT("transmission"));
				FHotPointProfilPoursuite P;
				P.Ch = FCString::Atof(*Lire(TEXT("ps")));
				P.Kmh = FCString::Atof(*Lire(TEXT("vmax_kmh")));
				P.Secondes = FCString::Atof(*Lire(TEXT("zero_cent_s")));
				P.Kg = FCString::Atof(*Lire(TEXT("masse_kg")));
				if (Nom.IsNone() || Resultat.Contains(Nom) || !FMath::IsWithinInclusive(P.Ch, 30.f, 1800.f) ||
					!FMath::IsWithinInclusive(P.Kmh, 105.f, 440.f) || !FMath::IsWithinInclusive(P.Secondes, 2.f, 30.f) ||
					!FMath::IsWithinInclusive(P.Kg, 550.f, 3500.f) ||
					(Type != TEXT("traction") && Type != TEXT("propulsion") && Type != TEXT("integrale")))
				{
					UE_LOG(LogHotPoint, Error, TEXT("Conduite : %s ligne %d invalide ou en double"), Fichier, I + 1);
					continue;
				}
				P.Transmission = Type == TEXT("traction") ? ETransmission::Traction :
					Type == TEXT("integrale") ? ETransmission::Integrale : ETransmission::Propulsion;
				P.bHautTC4 = Nom == FName(TEXT("Volute_Galet"));
				P.bTemoinTC4 = P.bHautTC4 || Nom == FName(TEXT("Volute_Pastille")) ||
					Nom == FName(TEXT("Volute_Vrille")) || Nom == FName(TEXT("Kestrane_Verdict"));
				Resultat.Add(Nom, P);
			}
		}
		return Resultat;
	}();
	return Fiches;
}

void FHotPointProfilPoursuite::Appliquer(FHotPointLigneConduitePoursuite& R) const
{
	// Même enfoncement au repos et même taux d'amortissement, sans modifier la taille des sondes.
	const float Ratio = Kg / FMath::Max(1.f, R.masse_kg);
	R.raideur_n_m *= Ratio;
	R.amortissement_n_s_m *= Ratio;
	R.anti_roulis_n_m *= Ratio;
	R.masse_kg = Kg;
	R.vitesse_max_kmh = Kmh;
	R.puissance_kw = Ch * 0.735499f;
	R.acceleration_depart_g = 2.832f / (Secondes - 0.065f) + 0.007f;
	// Laisser une réserve de poussée avant la coupure progressive, même sur les petits moteurs.
	R.trainee_n_m2_s2 = FMath::Min(R.trainee_n_m2_s2, 650.f * R.puissance_kw / FMath::Pow(Kmh / 3.6f, 3.f));
	R.coupure_pointe_part = 0.009f;
	// Poussée progressive, sans augmenter la vitesse de pointe.
	R.turbo_bonus_pct = FMath::Min(85.f, R.turbo_bonus_pct);
	R.turbo_adherence_long_g = FMath::Min(1.86f, R.turbo_adherence_long_g);
	R.rapports = FMath::Clamp(FMath::CeilToInt(Kmh / 39.f), 5, 9);

	const bool Avant = Transmission == ETransmission::Traction;
	const bool Integrale = Transmission == ETransmission::Integrale;
	const float Sport = FMath::SmoothStep(60.f, 450.f, Ch * 1000.f / Kg);
	const float Agilite = FMath::Clamp((1450.f - Kg) / 750.f, -1.f, 1.f);
	const float Grip = 0.79f + 0.18f * Sport + (Integrale ? 0.07f : 0.f);
	R.frein_g *= 0.82f + 0.16f * Sport + 0.06f * Agilite;
	R.adherence_lat_g_50 *= Grip;
	R.adherence_lat_g_200 *= Grip;
	R.braquage_lent_deg *= 1.f + 0.12f * Agilite;
	R.braquage_rapide_deg *= 0.85f + 0.11f * Sport + 0.08f * Agilite;
	R.lacet_reactivite_par_s *= 0.94f + 0.19f * Agilite + 0.12f * Sport;
	R.volant_entree_rapide_s *= 1.08f - 0.17f * Agilite;
	// Traction qui se réaligne, intégrale stable, propulsion qui garde l'angle sous les gaz.
	const float Derive = (Avant ? 0.69f : Integrale ? 0.83f : 1.f) + 0.09f * Sport + 0.04f * Agilite;
	R.frein_main_lacet_deg_s *= Derive;
	R.frein_main_adherence /= Derive;
	R.drift_angle_neutre_deg *= Derive;
	R.drift_angle_max_deg *= Derive;
	R.drift_adherence /= Derive;
	R.drift_retour_s *= Derive;
	R.drift_debut_deg /= Derive;
	R.drift_maintien = Avant ? 0.f : R.drift_maintien;

	// TC4 : le réglage de comparaison conserve aussi la motorisation et la masse du modèle.
	static const bool bSansTC4 = FParse::Param(FCommandLine::Get(), TEXT("HotPointSansTC4"));
	R.bTC4 = bTemoinTC4 && !bSansTC4;
	if (R.bTC4)
	{
		// Le changement de côté doit rester réactif même en appui sur l'essieu extérieur.
		// Réduire la phase de retour au centre, sans amplifier les petites corrections.
		R.volant_inversion_s = R.volant_entree_lent_s + 0.006f;
		R.volant_entree_rapide_s *= 0.84f;
		R.PartMotriceAvant = Avant ? 1.f : Integrale ? 0.5f : 0.f;
		// Bras de levier effectif au roulis, limité pour conserver les appuis à grande vitesse.
		R.HauteurEffortM = bHautTC4 ? 0.44f : FMath::Lerp(0.39f, 0.33f, Sport);
		R.anti_roulis_n_m *= bHautTC4 ? 0.58f : 1.f + 0.18f * Sport;
		R.frein_main_entree_s = 0.38f;
		R.drift_maintien = 1.f;
		R.drift_debut_deg = Avant ? 8.f : R.drift_debut_deg;
		R.drift_retour_s = FMath::Min(0.19f, R.drift_retour_s);
	}
}
