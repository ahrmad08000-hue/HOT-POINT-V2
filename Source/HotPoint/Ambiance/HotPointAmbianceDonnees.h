// Les ambiances de la ville (S12, fiche TASKS/TS-ambiances.md) : données et calculs purs, sans monde ni son (essayés seuls par
// HotPoint.TSA.Calcul).
//
// Modèle repris des « zones et règles d'ambiance » de GTA V (structures Dat151AmbientZone / Dat151AmbientRule relues par
// CodeWalker, CodeWalker.Core/GameFiles/FileTypes/RelFile.cs : son, distances min/max, fenêtre d'heures, répétition min + écart,
// instances max, conditions) et des couches de Prototype et de DayZ (fonds 2D mêlés selon la position, sons 3D posés autour de
// l'auditeur, vent selon la hauteur). Chaque ligne de Data/Ambiances.csv est une COUCHE :
//   LIT       fond 2D en boucle (quartier, heure, météo, dehors ou dedans) ;
//   POINT     boucle 3D posée au point le plus proche d'une source de la carte (côte, port, fleuve, barrage, autoroute, repère,
//             bâtiment), comme les émetteurs linéaires de City Sample (autoroute) ;
//   PONCTUEL  sons isolés tirés au hasard autour de l'auditeur (ou à une source), toutes les intervalle_min..max secondes ;
//   TONNERRE  coup de tonnerre après chaque éclair vu, retardé par la distance (vitesse du son) ;
//   CLOCHE    l'église sonne les heures (un coup par heure).

#pragma once

#include "CoreMinimal.h"

namespace HotPointAmbiance
{
	enum class EGenre : uint8 { Lit, Point, Ponctuel, Tonnerre, Cloche };
	enum class ELieu : uint8 { Dehors, Dedans, Partout, Couvert };

	/** Une ligne de Data/Ambiances.csv */
	struct FCouche
	{
		FName Nom;
		EGenre Genre = EGenre::Lit;
		/** Noms courts (A_Lit_Vent : /Game/Sons/Ambiances/<dossier>/<nom>) ou chemins complets (/Game/...) ; « Prefixe* » prend
		 *  tous les sons de Data/Ambiances_Sons.csv qui commencent par Prefixe */
		TArray<FString> Sons;
		float VolumeDb = 0.f;
		TArray<FName> Zones;              // types de quartier (Quartiers.csv, colonne type), HORS (entre les quartiers) ; vide = partout
		float HeureDebut = 0.f;           // fenêtre d'heures (repliée sur minuit si Debut > Fin)
		float HeureFin = 24.f;
		bool bToujours = true;
		float FonduH = 1.f;               // entrée et sortie de la fenêtre (heures de jeu)
		FName Meteo;                      // facteur météo (voir FacteurMeteo) ; NAME_None = 1
		ELieu Lieu = ELieu::Dehors;       // DEHORS, DEDANS, PARTOUT, COUVERT (sous un pont, dans un tunnel)
		TArray<FName> Usages;             // DEDANS : usages des bâtiments (Batiments_VilleNeuve.csv) ; vide = tous
		FName Source;                     // POINT et PONCTUEL : COTE, PORT, FLEUVE, BARRAGE, AUTOROUTE, REPERE, BATIMENT, MARINE
		FName SourceType;                 // REPERE:CITY_STADE -> CITY_STADE ; BATIMENT:EGLISE -> EGLISE ; MARINE:YACHT
		float DistanceMinM = 0.f;         // PONCTUEL : anneau d'apparition ; POINT : rayon plein, puis décroissance jusqu'à Max
		float DistanceMaxM = 100.f;
		float IntervalleMinS = 20.f;
		float IntervalleMaxS = 60.f;
		float HauteurMin = 1.f;           // hauteur du son (vitesse de lecture)
		float HauteurMax = 1.f;
		float PasseBasHz = 0.f;           // filtre fixe (0 : aucun)
		bool bReaction = false;           // se tait un moment après un bruit fort (coup de feu)
		int32 MaxSimultanes = 1;
	};

	/** Un préréglage d'écho (Data/Ambiances_Echo.csv), champs EAX / EFX d'OpenAL (efx-presets.h), les mêmes que UReverbEffect */
	struct FEcho
	{
		FName Nom;
		bool bAucun = false;              // plein air : pas d'écho
		float Densite = 1.f, Diffusion = 1.f, Gain = 0.32f, GainAigus = 0.89f, Declin = 1.49f, DeclinAigus = 0.83f;
		float Reflexions = 0.05f, RetardReflexions = 0.007f, Queue = 1.26f, RetardQueue = 0.011f, AbsorptionAir = 0.994f;
		float Volume = 0.5f;              // part d'écho (ActivateReverbEffect, Volume)
		float FonduS = 0.8f;
	};

	/** Un usage de bâtiment (Data/Ambiances_Interieurs.csv) : son écho et la pluie entendue sur son toit */
	struct FInterieur
	{
		FName Usage;
		FName Echo;
		FName Toit;                       // METAL, BOIS, BETON (BETON : pluie à peine entendue)
	};

	/** Réglages communs (Data/Ambiances_Reglages.csv) */
	struct FReglages
	{
		TArray<FString> Cartes = { TEXT("L_VilleNeuve") };
		FString DossierSons = TEXT("/Game/Sons/Ambiances");
		float CibleLufs = -23.f;          // sonie de référence des sons préparés (Tools/ambiances/preparer_sons.py)
		float VolumeGeneralDb = 0.f;
		float FonduZoneM = 35.f;
		float MiseAJourS = 0.1f;
		float LissageS = 1.2f;
		float SeuilArretDb = -60.f;
		float InterieurGain = 0.3f;
		float InterieurPasseBasHz = 900.f;
		float ToitGain = 0.35f;           // pluie sur le toit sous le dernier étage
		float AltitudeVentM = 30.f;       // hauteur au-dessus de la rue où le vent est plein
		float AltitudePasseBasHz = 2500.f;// la rue entendue d'en haut (toits)
		float ReactionRayonM = 120.f;
		float ReactionDureeS = 25.f;
		float ReactionGain = 0.1f;
		float SondesS = 0.25f;
		float SondesPorteeM = 30.f;
		float RuelleLargeurM = 9.f;
		float RueLargeurM = 26.f;
		float CouvertHauteurM = 16.f;
		float EchoTenueS = 0.6f;
		float TonnerreDistanceMinM = 400.f;
		float TonnerreDistanceMaxM = 4000.f;
		float ClocheIntervalleS = 2.4f;
		int32 MaxVoix = 14;
	};

	/** Un quartier (Data/VilleNeuve/Quartiers.csv) */
	struct FQuartier
	{
		FName Nom;
		FName Type;
		TArray<FVector2D> Poly;           // en cm
		FBox2D Boite = FBox2D(ForceInit);
	};

	/** Un bâtiment (Data/VilleNeuve/Batiments_VilleNeuve.csv) : boîte orientée (profondeur le long du lacet) */
	struct FBatiment
	{
		FName Nom;
		FName Usage;
		FName Style;
		FVector2D Centre = FVector2D::ZeroVector;   // cm
		FVector2D Axe = FVector2D(1.f, 0.f);        // direction du lacet (vers la rue)
		float DemiProfondeur = 0.f;                 // cm
		float DemiLongueur = 0.f;
		float ZBas = 0.f;
		float ZHaut = 0.f;
		int32 Niveaux = 1;
	};

	struct FRepere
	{
		FName Type;
		FVector Lieu = FVector::ZeroVector;         // cm
	};

	/** Tout ce que les ambiances lisent de la carte */
	struct FCarte
	{
		TArray<FQuartier> Quartiers;
		TArray<FBatiment> Batiments;
		TArray<FVector2D> Mer;                      // polygone de la mer (Relief.csv, MER), cm
		float ZMer = -600.f;
		TArray<FVector> Fleuve;                     // ligne du fleuve (Fleuve.csv)
		float FleuveDemiLargeur = 5000.f;
		TArray<TArray<FVector>> Autoroutes;         // tronçons AUTOROUTE au sol (Graphe_VilleNeuve.json)
		TArray<FVector> Barrage;                    // tronçon BARRAGE
		TArray<FRepere> Reperes;                    // Reperes_VilleNeuve.csv et Marine_VilleNeuve.csv (MARINE:<type>)
		/** Grille des bâtiments (cases de 50 m) : indices dans Batiments */
		TMap<FIntPoint, TArray<int32>> Grille;
		float CaseCm = 5000.f;

		void ConstruireGrille();
		/** Le bâtiment dont la boîte contient P (cm), ou nullptr ; bToit : P est au-dessus de son toit (sur le toit) */
		const FBatiment* BatimentA(const FVector& P, bool& bToit) const;
	};

	/** L'état du monde vu par l'auditeur, d'où partent tous les gains */
	struct FEtat
	{
		float Heure = 12.f;
		float Pluie = 0.f, Humidite = 0.f, Eclairs = 0.f, Nuages = 0.f, Brume = 0.f, Soleil = 1.f;
		TMap<FName, float> Zones;                   // poids par type de quartier (et HORS)
		const FBatiment* Batiment = nullptr;        // dedans
		FName Toit;                                 // TOIT_METAL, TOIT_BOIS, TOIT_BETON (Ambiances_Interieurs.csv)
		bool bDernierEtage = true;                  // la pluie sur le toit s'entend pleinement au dernier étage
		bool bSurToit = false;
		bool bCouvert = false;                      // dehors, sous un pont ou dans un tunnel (sondes)
		float Altitude = 0.f;                       // m au-dessus de la rue
		float Reaction = 1.f;                       // 1 : calme ; ReactionGain juste après un bruit fort
	};

	// ---- lecture des CSV (texte déjà lu)
	TArray<TMap<FString, FString>> LireCsv(const FString& Texte);
	TArray<FCouche> LireCouches(const FString& Texte, FString& Erreur);
	TArray<FEcho> LireEchos(const FString& Texte);
	TArray<FInterieur> LireInterieurs(const FString& Texte);
	FReglages LireReglages(const FString& Texte);
	/** Data/Ambiances_Sons.csv : nom -> (dossier, sonie) */
	void LireSons(const FString& Texte, TMap<FName, FString>& Dossiers, TMap<FName, float>& Sonies);
	/** Seulement les limites des quartiers, y compris sur serveur sans audio. */
	bool LireQuartiers(const FString& Dossier, FCarte& Carte, FString& Erreur);
	/** Lit Data/VilleNeuve (Quartiers, Relief, Fleuve, Graphe, Batiments, Reperes, Marine) ; false si les quartiers manquent */
	bool LireCarte(const FString& DossierVilleNeuve, FCarte& Carte, FString& Erreur);

	// ---- calculs purs
	/** Distance signée (cm) de P au bord du polygone : négative dedans */
	float DistanceSignee(const TArray<FVector2D>& Poly, const FVector2D& P);
	/** Poids de chaque type de quartier en P (fondu de FonduCm de part et d'autre du bord, à puissance constante) ; HORS = ce
	 *  qui reste quand aucun quartier ne couvre P */
	void PoidsZones(const FCarte& Carte, const FVector2D& P, float FonduCm, TMap<FName, float>& Poids);
	/** 0..1 : dans la fenêtre [Debut, Fin] (repliée sur minuit), avec des rampes de FonduH heures */
	float PoidsHeure(float Heure, float Debut, float Fin, float FonduH);
	/** Facteur d'une couche selon la météo : SEC, PLUIE, HUMIDE, ORAGE, BROUILLARD, VENT, SOLEIL, CALME */
	float FacteurMeteo(FName Meteo, const FEtat& E, float AltitudeVentM);
	/** Point le plus proche de P sur une ligne brisée (cm) */
	FVector PointLePlusProche(const TArray<FVector>& Ligne, const FVector& P);
	/** Point le plus proche de P sur le bord d'un polygone fermé (cm, z = Z) */
	FVector PointLePlusProcheBord(const TArray<FVector2D>& Poly, const FVector& P, float Z);
	/** Gain linéaire visé d'une couche (sans la réaction ni le volume général) */
	float GainCouche(const FCouche& C, const FEtat& E, const FReglages& R);
	/** Choix de l'écho d'après les sondes : distances (cm, < 0 : rien touché) des 8 rayons horizontaux (tous les 45°) et du rayon
	 *  vers le haut. Renvoie RUELLE, RUE, SOUS_PONT, TUNNEL ou PLEIN_AIR (dehors) */
	FName ChoisirEchoDehors(const float Horizontaux[8], float Haut, const FReglages& R);
	/** Le nombre de coups que sonne l'église à cette heure (1 à 12) */
	int32 CoupsCloche(int32 Heure);
	/** Délai (s) du tonnerre après l'éclair, pour une distance en m (vitesse du son : 343 m/s) */
	inline float RetardTonnerre(float DistanceM) { return DistanceM / 343.f; }
}
