// T65 (20/12) : les tables de la Signature (fiche TASKS/T65-signature.md ; règles : Docs/GDD-COMPLET/12 §4 à §6, 11 §3 et §8).
// Data/Signature/ : une ligne par action, et ce qu'elle émet sur cinq canaux, de 0 (rien) à 3 (fort). Aucun chiffre ici.

#pragma once

#include "CoreMinimal.h"

enum class EHotPointCanal : uint8 { Bruit, Vue, Mouvement, Chaleur, Ondes, Nombre };

/** Une valeur par canal : une émission (0 à 3) ou un masque (en plus ou en moins) */
struct FHotPointIntensites
{
	int32 V[static_cast<int32>(EHotPointCanal::Nombre)] = {};

	int32& operator[](EHotPointCanal C) { return V[static_cast<int32>(C)]; }
	int32 operator[](EHotPointCanal C) const { return V[static_cast<int32>(C)]; }
	bool operator==(const FHotPointIntensites& A) const { return FMemory::Memcmp(V, A.V, sizeof(V)) == 0; }
	/** Garde le plus fort de chaque canal : deux actions à la fois ne s'additionnent pas */
	void Monter(const FHotPointIntensites& A);
	/** « bruit 2, vue 2, mouvement 0, chaleur 0, ondes 0 » */
	FString Decrire() const;
};

namespace HotPointSignatureTables
{
	struct FEmission
	{
		FName Nom;
		FString NomAffiche;
		FHotPointIntensites I;
		/** Combien de temps l'action reste lisible une fois faite [s] ; 0 : tant qu'elle dure */
		float DureeS = 0.f;
		/** Les armes (Data/Armes.csv, Data/Catalogue/Armes.csv) dont c'est le tir */
		TArray<FName> Armes;
	};

	struct FDetecteur
	{
		FName Nom;
		FString NomAffiche;
		FName Camp;
		EHotPointCanal Canal = EHotPointCanal::Bruit;
		float PorteeM = 0.f, DureeS = 0.f, RepriseS = 0.f;
		/** Ce qu'il émet pendant qu'il lit (ligne d'Emissions ; vide : rien) */
		FName Emet;
		/** 0 : il ne crée pas de signalement (il montre, sans point sur la carte) */
		float PrecisionBaseM = 0.f;
		FName Signalement;
		int32 Niveau = 1, Prix = 0;
	};

	struct FEveil
	{
		FName Nom;
		FString NomAffiche, Effet;
		int32 Min = 0, Max = 0;
		bool bGrandsLieux = false;
	};

	const FEmission* Emission(FName Action);
	const TMap<FName, FEmission>& Emissions();
	/** L'émission du tir de cette arme ; nul : arme inconnue */
	const FEmission* Tir(FName Arme);
	/** Nul : ce lieu ou ce temps ne change rien */
	const FHotPointIntensites* Masque(FName ZoneOuTemps);
	const FDetecteur* Detecteur(FName Nom);
	const TMap<FName, FDetecteur>& Detecteurs();
	/** L'état d'un lieu pour cet éveil (0 à 100) ; un petit lieu ne se verrouille jamais */
	const FEveil* Eveil(float Valeur, bool bGrandLieu);
	float Reglage(const TCHAR* Nom, float ParDefaut);

	/** Ce qu'il reste d'une émission après les masques et l'écran (12 §5) : rien d'émis ne devient jamais quelque chose */
	FHotPointIntensites Efficace(const FHotPointIntensites& Emise, TConstArrayView<FName> Masques);
	/** Le rayon du signalement que crée ce détecteur pour cette intensité [m] ; négatif : rien n'est lu */
	float PrecisionM(const FDetecteur& D, int32 Intensite);
	/** L'intensité d'un bruit qui s'entend jusqu'à cette distance */
	int32 IntensiteBruit(float PorteeM);

	void Recharger();
	/** Les incohérences (essai HotPoint.T65.Tables) */
	void Verifier(TArray<FString>& Erreurs);
}
