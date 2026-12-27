// Les sons enregistrés des voitures (S1 sons-voitures, fiche TASKS/TS-sons-voitures.md) : les banques et leurs réglages.
//
// Une banque (Content/Sons/Voitures/Banques/<Nom>.hpbank) est faite par Tools/sons_voitures/construire_banques.py à partir du
// pack du créateur (PACK_CONDUITE\SONS) : des segments mono 16 bits, chacun avec son genre (MOTEUR, ECHAPPEMENT, TURBO, CHOC_CAR...),
// son état de charge (pied levé, au plancher, les deux) et son régime d'enregistrement. Une banque par voiture jouable (son nom :
// la ligne de Data/SonsVoitures.csv, celle de la voiture du plugin), la banque « Commun » (pneus, vent, chocs, klaxons, nitro,
// retours de flamme, sirène...) et une par voiture de circulation (CIRC_...). Elles sont lues une fois, sur un fil à part, et
// partagées par toutes les voitures du même modèle.
//
// Format (petit-boutiste) : « HPSB », version (u32), taux (u32), nombre de segments (u32) ; puis pour chacun : genre (u16 + UTF-8),
// charge (u8 : 0 pied levé, 1 au plancher, 2 les deux), régime (f32 ; -1 = ralenti ; force 1 à 3 pour les chocs), nom (u16 + UTF-8),
// nombre d'échantillons (u32), échantillons (i16).
//
// Les réglages : Data/SonsVoitures.csv (une ligne par voiture : banque, couches, klaxon, caractère) et
// Data/SonsVoitures_Reglages.csv (niveaux, distances, déclencheurs : une valeur par clé, chacune expliquée et sourcée), lus sur le
// disque (copiés dans le jeu livré avec Data/, Config/DefaultGame.ini), relus dans l'éditeur quand ils changent.

#pragma once

#include "CoreMinimal.h"

/** Un son de la banque */
struct FHotPointSegmentSon
{
	FName Genre;
	/** 0 pied levé, 1 pied au plancher, 2 les deux */
	uint8 Charge = 2;
	/** Régime d'enregistrement [tr/min] ; -1 : ralenti (placé au ralenti de la voiture) ; chocs : force (1 léger à 3 fort) */
	float Regime = 0.f;
	FString Nom;
	TArray<int16> Echantillons;
};

/** Une banque lue */
class HOTPOINT_API FHotPointBanqueSon
{
public:
	FString Nom;
	int32 Taux = 44100;
	TArray<FHotPointSegmentSon> Segments;
	/** Les segments de chaque genre (indices dans Segments) */
	TMap<FName, TArray<int32>> ParGenre;
	int64 Octets = 0;

	/** Lit une banque ; nul (et Erreur) si le contenu n'est pas une banque complète */
	static TSharedPtr<FHotPointBanqueSon, ESPMode::ThreadSafe> Lire(const FString& NomBanque, const TArray<uint8>& Contenu, FString& Erreur);

	/** Les segments d'un genre (vide s'il n'y en a pas) */
	const TArray<int32>& Genre(FName G) const;
	bool A(FName G) const { return Genre(G).Num() > 0; }
	/** Un segment du genre au hasard (INDEX_NONE s'il n'y en a pas) ; Force > 0 : parmi ceux de cette force si possible */
	int32 Hasard(FName G, uint32& Graine, int32 Force = 0) const;
};

using FHotPointBanqueSonPtr = TSharedPtr<const FHotPointBanqueSon, ESPMode::ThreadSafe>;

/** Les banques chargées : une fois par programme, lues sur un fil à part, partagées */
class HOTPOINT_API FHotPointBanquesSon
{
public:
	/** Content/Sons/Voitures/Banques */
	static FString Dossier();
	static FString Chemin(const FString& Nom);
	static bool Existe(const FString& Nom);
	/** La banque si elle est prête ; sinon nul, et la lecture est lancée sur un autre fil (une seule fois) */
	static FHotPointBanqueSonPtr Demander(const FString& Nom);
	/** Lecture tout de suite, sur ce fil (essais, outils) ; gardée pour les suivants */
	static FHotPointBanqueSonPtr LireTout(const FString& Nom, FString* Erreur = nullptr);
	/** Oublie toutes les banques (essais) */
	static void Vider();
	/** Octets des banques en mémoire */
	static int64 OctetsEnMemoire();
};

/** Une ligne de Data/SonsVoitures.csv : la voix d'une voiture */
struct FHotPointLigneSonVoiture
{
	FName Nom;
	FString Banque;
	FString Camp;
	/** Klaxon : A, B ou C (banque commune) */
	FName Klaxon = TEXT("A");
	/** Chance qu'une décélération à haut régime fasse péter l'échappement (0 à 1) */
	float PetsChance = 0.3f;
	float GainDb = 0.f;
	float MoteurGainDb = 0.f;
	float EchappementGainDb = 0.f;
};

/** Les réglages de Data/SonsVoitures_Reglages.csv (valeurs de départ = celles du CSV livré) */
struct FHotPointReglagesSonVoiture
{
	// distances [m]
	float PorteeM = 150.f;
	float DetailProcheM = 40.f;
	float DetailLoinM = 70.f;
	float SirenePorteeM = 600.f;
	float KlaxonPorteeM = 150.f;
	// moteur [dB]
	float NiveauRalentiDb = -9.f;
	float PiedLeveRalentiDb = -8.f;
	float PiedLeveLimiteDb = -4.f;
	float MoteurGainDb = -2.f;
	float EchappementGainDb = 0.f;
	float MoteurInterieurDb = 2.f;
	float EchappementInterieurDb = -6.f;
	float TurboGainDb = -14.f;
	float CompresseurGainDb = -16.f;
	float LimiteurGainDb = -6.f;
	float MecaniqueGainDb = -30.f;
	float LissageChargeS = 0.06f;
	// turbo : début et pleine pression (part du limiteur), temps de réponse [s], seuils de la soupape
	float TurboDebutPart = 0.35f;
	float TurboPleinPart = 0.7f;
	float TurboTempsS = 0.45f;
	float SoupapeChargeMin = 0.6f;
	float SoupapeBoostMin = 0.4f;
	float SoupapeGainDb = -8.f;
	// échappement : pets et crépitements à la décélération
	float PetsRegimePart = 0.55f;
	float PetsDureeS = 1.4f;
	float PetsParS = 5.f;
	float PetGainDb = -4.f;
	float CrepitementGainDb = -14.f;
	float AdmissionGainDb = -14.f;
	float RapportGainDb = -12.f;
	float RapportCoupureS = 0.09f;
	// limiteur : coupures par seconde, profondeur
	float LimiteurCoupuresHz = 16.f;
	float LimiteurProfondeur = 0.7f;
	// pneus, vent, pluie, freins
	float RoulementGainDb = -16.f;
	float RoulementPleinKmh = 90.f;
	float GlisseGainDb = -7.f;
	float VentGainDb = -20.f;
	float VentPleinKmh = 180.f;
	float PluieGainDb = -18.f;
	float FreinGainDb = -24.f;
	float FreinMaxKmh = 25.f;
	float FreinDecelMin = 5.f;
	float MarcheArriereGainDb = -30.f;
	// nitro, flammes
	float NitroGainDb = -8.f;
	float FlammeGainDb = -14.f;
	// portes, chocs
	float PorteGainDb = -10.f;
	float ChocGainDb = 0.f;
	float ChocMinKmh = 5.f;
	float ChocFortKmh = 45.f;
	float CrashMinKmh = 30.f;
	float VerreMinKmh = 55.f;
	// moteur cassé
	float TouxParS = 3.f;
	float CalageS = 1.4f;
	// effet de passage, intérieur
	float DopplerFacteur = 1.f;
	float DopplerMax = 1.35f;

	/** Même limite pour les boucles moteur, le klaxon et la sirène, y compris après un saut de caméra. */
	float BornerDoppler(float Rapport) const
	{
		const float Plafond = FMath::IsFinite(DopplerMax) ? FMath::Max(1.f, DopplerMax) : 1.f;
		return FMath::IsFinite(Rapport) ? FMath::Clamp(Rapport, 1.f / Plafond, Plafond) : 1.f;
	}

	float InterieurPasseBasHz = 3500.f;
	float VolumeDb = 0.f;
	// sirène et klaxon
	float SireneGainDb = -2.f;
	float SireneTon1Hz = 435.f;
	float SireneTon2Hz = 580.f;
	float SireneCyclesParMin = 55.f;
	float YelpCyclesParS = 3.3f;
	float YelpBasHz = 650.f;
	float YelpHautHz = 1600.f;
	float KlaxonGainDb = -4.f;
};

/** Une famille de chocs de Data/SonsVoitures_Chocs.csv : genre de la banque commune, mots qui la reconnaissent, son de casse */
struct FHotPointFamilleChoc
{
	FName Nom;
	FName Genre;
	TArray<FString> MotsCles;
	/** Préfixe des Sound Cue du pack Crash_and_Smash (/Game/Crash_and_Smash-Designed/cues/<préfixe>_NNN_Cue) ; vide : aucun */
	FString Casse;
	float GainDb = 0.f;
};

/** Les tables des sons des voitures, lues sur le disque (relues dans l'éditeur quand un CSV change) */
class HOTPOINT_API FHotPointTablesSonVoiture
{
public:
	static FString CheminVoitures();
	static FString CheminReglages();
	static FString CheminChocs();
	/** Les réglages en service */
	static const FHotPointReglagesSonVoiture& Reglages();
	/** La ligne d'une voiture (celle de DEFAUT si elle n'en a pas ; DEFAUT sans banque : celle de Thunderbolt_T40) ; nul : aucune table */
	static const FHotPointLigneSonVoiture* Ligne(const FString& NomVoiture);
	static const TArray<FHotPointLigneSonVoiture>& Lignes();
	static const TArray<FHotPointFamilleChoc>& Chocs();
	/** Relit les CSV s'ils ont changé (éditeur ; au plus toutes les 0,5 s) */
	static void Relire();
	/** Lit un CSV de réglages (Cle,Valeur,Explication) dans une structure ; renvoie les clés inconnues */
	static TArray<FString> LireReglages(const FString& Texte, FHotPointReglagesSonVoiture& Sortie);
};
