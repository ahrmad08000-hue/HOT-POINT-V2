// Personnalisation des personnages joueurs (TP1, méthode : TASKS/TP1-methode-personnalisation.md) : les données.
//
// Ce qu'un joueur choisit (FHotPointApparence : tenue, peau, corpulence) et les tableaux de Data/Personnages/ qui disent
// de quoi chaque tenue est faite (pièces des packs), les 8 teintes de peau (palette commune avec les civils) et les points
// d'accroche d'arme. Le serveur ne vérifie que des identifiants (Valider) ; chaque client construit les pièces (HotPointAssemblage).
// Chaque tableau est un CSV de Data/Personnages/ (source de vérité) et une Data Table livrée /Game/Personnages/Donnees/DT_*.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/HotPointTypes.h"
#include "HotPointPersonnagesDonnees.generated.h"

class FHotPointTableCsv;

/** Le choix d'un joueur : quelques octets, envoyés par le réseau ; le serveur le vérifie (HotPointPersonnages::Valider) */
USTRUCT(BlueprintType)
struct FHotPointApparence
{
	GENERATED_BODY()

	/** Une ligne de Tenues.csv */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	FName Tenue;

	/** Numéro de la teinte de peau, de 0 à 7 (ordre de Peaux.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	uint8 Peau = 0;

	/** Le curseur de corpulence : 0 = mince, 255 = fort (HotPointPersonnages::Curseur) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	uint8 Corpulence = 128;

	/** La coupe : une pièce d'emplacement « Cheveux » de Pieces.csv ; NAME_None : crâne rasé (demande du créateur, 06/11) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	FName Cheveux;

	/** La barbe : une pièce d'emplacement « Barbe » ; NAME_None : rasé */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	FName Barbe;

	/** Couleur des cheveux et de la barbe, de 0 à 7 (ordre de CouleursCheveux.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Apparence")
	uint8 CouleurCheveux = 0;

	bool operator==(const FHotPointApparence& Autre) const
	{
		return Tenue == Autre.Tenue && Peau == Autre.Peau && Corpulence == Autre.Corpulence
			&& Cheveux == Autre.Cheveux && Barbe == Autre.Barbe && CouleurCheveux == Autre.CouleurCheveux;
	}
	bool operator!=(const FHotPointApparence& Autre) const { return !(*this == Autre); }
};

/** Une pièce : Data/Personnages/Pieces.csv. Les pièces dont l'emplacement commence par « Corps_ » forment le corps nu */
USTRUCT(BlueprintType)
struct FHotPointLignePiece : public FTableRowBase
{
	GENERATED_BODY()

	/** Corps_Tete, Corps_Torse… pour le corps ; Haut, Bas, Pieds, Mains, Visage, Couvre_Chef, Sac… pour les vêtements */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FName emplacement;

	/** Chemin du maillage (Skeletal Mesh), par exemple /Game/Modular_Police/Mesh/Male/.../SKM_Head.SKM_Head */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString maillage;

	/** Matière à poser sur toute la pièce (vide : celles du maillage) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString matiere;

	/** 1 : la pièce montre de la peau et reçoit la teinte (Custom Primitive Data 0 à 3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	int32 peau = 0;

	/** Les emplacements du corps que cette pièce cache, séparés par « | » (un haut à manches longues cache Corps_Bras) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString cache;

	/** Les zones qu'elle occupe, séparées par « | » (dos, hanche_droite…) : une arme ne s'y range pas (PointsArme.csv) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Piece")
	FString zones;

	/** Le nom de la ligne (rempli par les fonctions de lecture ; pas une colonne) */
	FName Nom;
};

/** Une tenue : Data/Personnages/Tenues.csv. Nommée par ce qu'on porte, jamais par une origine (GAME_DESIGN §13) */
USTRUCT(BlueprintType)
struct FHotPointLigneTenue : public FTableRowBase
{
	GENERATED_BODY()

	/** Bandit, Police ou Tous */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString camp;

	/** Les pièces (lignes de Pieces.csv), séparées par « | » */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString pieces;

	/** Ce que voit un témoin (couleur, cagoule…), séparé par « | » : la description de la police (GAME_DESIGN §5) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	FString etiquettes;

	/** 1 : la tenue par défaut de son camp (une par camp) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tenue")
	int32 defaut = 0;

	FName Nom;
};

/** Une teinte de peau : Data/Personnages/Peaux.csv, lue aussi par les civils (TM2). r, g, b : couleur moyenne visée, linéaire */
USTRUCT(BlueprintType)
struct FHotPointLignePeau : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	FString nom;

	/** 0 : détail de la texture claire du pack ; 1 : de la texture foncée (Custom Primitive Data 3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	float melange = 0.f;

	/** Couleur moyenne de la peau, linéaire, de 0 à 1 (Custom Primitive Data 0 à 2) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	float r = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	float g = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	float b = 1.f;

	FName Nom;
};

/** Une couleur de cheveux et de barbe : Data/Personnages/CouleursCheveux.csv (lue aussi par les civils). r, g, b : couleur des
 *  pointes, linéaire ; la racine est un peu plus sombre (réglages RootColor et TipColor de la matière des cheveux du pack) */
USTRUCT(BlueprintType)
struct FHotPointLigneCouleurCheveux : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheveux")
	FString nom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheveux")
	float r = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheveux")
	float g = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheveux")
	float b = 0.f;

	FName Nom;
};

/** La matière de peau à poser dans un emplacement de matière des pièces de peau : Data/Personnages/MatieresPeau.csv.
 *  Le nom de la ligne est le nom de l'emplacement dans le maillage (M_Quantum_Head, M_Quantum_Arms, M_Quantum_Body pour le pack
 *  police : Saved/Claude/TP1/matieres.csv) ; les autres emplacements (yeux, dents, sourcils) gardent leur matière. */
USTRUCT(BlueprintType)
struct FHotPointLigneMatierePeau : public FTableRowBase
{
	GENERATED_BODY()

	/** Une instance de /Game/Personnages/Materiaux/M_Personnage_Peau (teinte par Custom Primitive Data 0 à 3) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Peau")
	FString matiere;

	FName Nom;
};

/** Un point d'accroche d'arme : Data/Personnages/PointsArme.csv. Un os du mannequin et un décalage (aucun point ajouté au squelette) */
USTRUCT(BlueprintType)
struct FHotPointLignePointArme : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FName os;

	/** Décalage dans le repère de l'os [cm] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float x = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float y = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float z = 0.f;

	/** Rotation dans le repère de l'os [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float tangage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float lacet = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	float roulis = 0.f;

	/** La zone que l'arme occupe (comparée aux zones des pièces) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FName zone;

	/** Le point à prendre si la tenue occupe déjà cette zone (vide : aucun) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FName remplacement;

	/** Les armes (lignes de Data/Armes.csv) qui se rangent ici, séparées par « | » ; vide pour la main et les remplacements */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arme")
	FString armes;

	FName Nom;
};

/** Une arme portée et l'endroit où elle se tient ou se range (HotPointPersonnages::PlacerArmes) */
struct FHotPointPlaceArme
{
	FName Arme;
	/** Ligne de PointsArme.csv */
	FName Point;
};

namespace HotPointPersonnages
{
	// ---- Les tables ----

	FHotPointTableCsv& Pieces();
	FHotPointTableCsv& Tenues();
	FHotPointTableCsv& Peaux();
	FHotPointTableCsv& PointsArme();
	FHotPointTableCsv& MatieresPeau();
	FHotPointTableCsv& CouleursCheveux();

	/** Les 6 tables, avec la structure de leurs lignes (outil d'atelier, tests) */
	struct FDescription
	{
		const TCHAR* Nom;
		FHotPointTableCsv& (*Table)();
		UScriptStruct* (*Structure)();
	};
	TArray<FDescription> Toutes();

	// ---- Lecture (renvoient faux, sans rien écrire dans le journal, si la ligne n'existe pas) ----

	bool TrouverPiece(FName Nom, FHotPointLignePiece& LigneOut);
	bool TrouverTenue(FName Nom, FHotPointLigneTenue& LigneOut);
	bool TrouverPointArme(FName Nom, FHotPointLignePointArme& LigneOut);
	TArray<FHotPointLignePiece> ToutesLesPieces();
	TArray<FHotPointLigneTenue> ToutesLesTenues();
	/** Les teintes, dans l'ordre de Peaux.csv (FHotPointApparence::Peau en est l'indice) */
	TArray<FHotPointLignePeau> ToutesLesPeaux();
	TArray<FHotPointLignePointArme> TousLesPointsArme();
	/** La matière de peau de cet emplacement de matière ; faux s'il n'est pas un emplacement de peau */
	bool TrouverMatierePeau(FName Emplacement, FHotPointLigneMatierePeau& LigneOut);
	TArray<FHotPointLigneMatierePeau> ToutesLesMatieresPeau();
	/** Les couleurs de cheveux, dans l'ordre de CouleursCheveux.csv (FHotPointApparence::CouleurCheveux en est l'indice) */
	TArray<FHotPointLigneCouleurCheveux> ToutesLesCouleursCheveux();
	/** Les pièces d'un emplacement (« Cheveux », « Barbe »…), dans l'ordre du tableau */
	TArray<FName> PiecesDeLEmplacement(FName Emplacement);
	FName EmplacementCheveux();
	FName EmplacementBarbe();

	/** Découpe une liste « a|b|c » (espaces retirés, éléments vides ignorés) */
	TArray<FName> Liste(const FString& Texte);

	// ---- Règles (le serveur s'en sert) ----

	/** La tenue est-elle permise à ce camp ? (Aucune compte comme Bandit, le camp de départ) */
	bool TenuePermise(const FHotPointLigneTenue& Tenue, EHotPointEquipe Equipe);

	/** Vrai si le choix est acceptable pour ce camp ; sinon Raison dit pourquoi (en français, pour le joueur) */
	bool Valider(const FHotPointApparence& Apparence, EHotPointEquipe Equipe, FString& Raison);

	/** L'apparence de quelqu'un qui n'a rien choisi : la tenue par défaut de son camp, la première peau, corpulence au milieu,
	 *  la première coupe du tableau, sans barbe, la première couleur */
	FHotPointApparence ParDefaut(EHotPointEquipe Equipe);

	/** Le même choix, rendu valable pour ce camp : tenue par défaut du camp si la sienne n'y est pas permise ; peau et corpulence gardées */
	FHotPointApparence AccorderAuCamp(const FHotPointApparence& Apparence, EHotPointEquipe Equipe);

	// ---- Corpulence : un octet sur le réseau, un curseur de -1 (mince) à +1 (fort) ----

	float Curseur(uint8 Corpulence);
	uint8 Octet(float Curseur);
	/** Poids des morphs Corpulence_Mince et Corpulence_Fort */
	void PoidsMorphs(uint8 Corpulence, float& Mince, float& Fort);

	/** Les noms des deux morphs posés sur chaque pièce (tâche 6) */
	FName NomMorphMince();
	FName NomMorphFort();

	// ---- Pièces à construire ----

	/** Les pièces de la tenue, puis celles du corps que la tenue ne cache pas ; vide si la tenue est inconnue */
	TArray<FHotPointLignePiece> PiecesDe(const FHotPointApparence& Apparence);

	// ---- Points d'arme (règle du créateur, 06/11 : 2 armes au plus sur le corps, couteau compris) ----

	/** Le nombre d'armes qu'un joueur peut porter : 2, couteau compris (GAME_DESIGN §6) */
	constexpr int32 ArmesMax = 2;

	/** Le point où l'on tient une arme en main */
	FName PointMain();

	/** Le premier point où cette arme peut se ranger (colonne « armes » de PointsArme.csv) ; NAME_None si elle n'en a pas */
	FName PointDeRangement(FName Arme);

	/** Tous les points où cette arme peut se ranger, dans l'ordre du tableau (deux armes longues : le dos, puis le dos en croix) */
	TArray<FName> PointsDeRangement(FName Arme);

	/** Le point à utiliser pour cette tenue : le point demandé, ou son remplacement si une pièce occupe sa zone ; NAME_None si impossible */
	FName PointArmeEffectif(FName Tenue, FName Point);

	/** Où se placent les armes portées : celle en main (NAME_None : mains vides) au point de la main, les autres à leur point de
	 *  rangement libre (ou à son remplacement si la tenue occupe la zone). Faux, avec Raison, si plus de 2 armes, ou si une arme
	 *  n'a aucune place libre (jamais deux armes dans la même zone). Le serveur décide de ce que porte chacun (T05b) ; ceci dit seulement où l'afficher. */
	bool PlacerArmes(FName Tenue, FName ArmeEnMain, const TArray<FName>& ArmesRangees, TArray<FHotPointPlaceArme>& PlacesOut, FString& Raison);
}
