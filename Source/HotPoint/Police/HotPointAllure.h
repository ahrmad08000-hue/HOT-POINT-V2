// L'allure des forces IA (S10, fiche TASKS/T07s-swat-militaires.md, éléments A1 à A4) : à quoi ressemblent les policiers IA à pied,
// les SWAT et les militaires. Jusqu'au 11/11, un policier IA était un mannequin gris : il n'avait pas d'état d'apparence (TP1 ne
// l'ajoute qu'aux joueurs qui arrivent, HotPointPersonnagesSousSysteme.h l.5).
//
// Méthode (celle de TP1, Personnages/HotPointAssemblage.h) : le mannequin du personnage reste le corps « meneur » qui s'anime et n'est
// plus dessiné ; chaque pièce (tête, torse, chemise, gilet, casque…) est un Skeletal Mesh qui recopie sa pose (Leader Pose). Les
// corps nus, cheveux, barbes et teintes de peau sont ceux des joueurs (Data/Personnages) ; les vêtements viennent de
// Data/PolicePieces.csv (packs Modular_Police et Soldier_03). Variété « anti-clones » (repère : GTA V, environ 8 modèles de police
// variés par pièces combinées ; Assassin's Creed Unity, foule faite de pièces) : tenue tirée selon son poids, couvre-chef, visage,
// lunettes, peau, coupe, barbe et couleur tirés au sort ; une allure déjà portée par une IA de la même force est retirée (8 essais).
//
// Le serveur décide : il tire l'allure (quelques noms, un octet de peau) et la pose sur le personnage dans un composant répliqué ;
// chaque machine qui dessine construit les pièces elle-même ; un serveur dédié n'en construit aucune (comme TP1, comme Lyra).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Police/HotPointForcesDonnees.h"
#include "HotPointAllure.generated.h"

class ACharacter;
class USkeletalMeshComponent;

/** L'allure d'une IA des forces de l'ordre : quelques noms, envoyés par le réseau */
USTRUCT(BlueprintType)
struct FHotPointAllure
{
	GENERATED_BODY()

	UPROPERTY()
	EHotPointForce Force = EHotPointForce::Aucune;

	/** Ligne de PoliceTenues.csv */
	UPROPERTY()
	FName Tenue;

	/** Couvre-chef, visage, lunettes : lignes de PolicePieces.csv ; NAME_None : rien */
	UPROPERTY()
	FName Tete;

	UPROPERTY()
	FName Visage;

	UPROPERTY()
	FName Yeux;

	/** Coupe et barbe : lignes de Data/Personnages/Pieces.csv (TP1) ; NAME_None : crâne rasé, sans barbe */
	UPROPERTY()
	FName Cheveux;

	UPROPERTY()
	FName Barbe;

	/** Teinte de peau (ordre de Data/Personnages/Peaux.csv) et couleur des poils (CouleursCheveux.csv) */
	UPROPERTY()
	uint8 Peau = 0;

	UPROPERTY()
	uint8 CouleurCheveux = 0;

	bool EstVide() const { return Tenue.IsNone(); }

	/** Deux allures qu'on confondrait de loin : même tenue, même couvre-chef, même visage, même peau */
	bool Ressemble(const FHotPointAllure& Autre) const
	{
		return Force == Autre.Force && Tenue == Autre.Tenue && Tete == Autre.Tete && Visage == Autre.Visage && Peau == Autre.Peau;
	}

	bool operator==(const FHotPointAllure& Autre) const
	{
		return Force == Autre.Force && Tenue == Autre.Tenue && Tete == Autre.Tete && Visage == Autre.Visage && Yeux == Autre.Yeux
			&& Cheveux == Autre.Cheveux && Barbe == Autre.Barbe && Peau == Autre.Peau && CouleurCheveux == Autre.CouleurCheveux;
	}
	bool operator!=(const FHotPointAllure& Autre) const { return !(*this == Autre); }

	FString Decrire() const;
};

namespace HotPointAllure
{
	/** Une pièce à construire : la sienne (PolicePieces.csv) ou une de TP1 (corps, cheveux, barbe) */
	struct FPiece
	{
		FName Nom;
		FName Emplacement;
		FString Maillage;
		FString Matiere;
		FName Teinte;
		/** Montre de la peau (pièces du corps de TP1) : teinte par Custom Primitive Data */
		bool bPeau = false;
		/** Cheveux ou barbe : couleur réglée par TP1 (HotPointAssemblage::Ajuster) */
		bool bPoils = false;
	};

	/** Tire une allure pour cette force (sur le serveur) ; vide si la force n'a aucune tenue */
	FHotPointAllure Tirer(EHotPointForce Force, FRandomStream& Hasard);

	/** Comme Tirer, en évitant une allure qui ressemble à l'une de `Deja` (8 tirages au plus, puis la dernière) */
	FHotPointAllure TirerDifferente(EHotPointForce Force, FRandomStream& Hasard, const TArray<FHotPointAllure>& Deja);

	/** Les pièces d'une allure : la tenue, le couvre-chef, le visage, les lunettes, puis le corps de TP1 que rien ne cache, la coupe et
	 *  la barbe si rien ne les cache. Vide si la tenue est inconnue. Jamais deux pièces au même emplacement (la première gagne). */
	TArray<FPiece> PiecesDe(const FHotPointAllure& Allure);

	/** Le chemin de la matière sœur d'une matière du pack Soldier_03 dans une teinte (NOIR, SABLE, VERT) : MI_Armor_Green → MI_Armor_Black
	 *  du dossier Skin_01_Black, MM_Helmet → MI_Helmet_Black ; vide si la teinte est inconnue. D'après les noms du catalogue du pack. */
	FString MatiereSoeur(const FString& NomMatiere, FName Teinte);

	/** Remplace chaque matière de la pièce par sa sœur de la teinte, quand elle existe ; renvoie le nombre de matières remplacées */
	int32 Teindre(USkeletalMeshComponent* Piece, FName Teinte);

	/** Construit les pièces sur ce corps meneur (remplace les précédentes) ; renvoie leur nombre ; 0 sur un serveur dédié */
	int32 Habiller(USkeletalMeshComponent* Meneur, const FHotPointAllure& Allure);
}

/** L'allure d'une IA des forces de l'ordre, posée par le serveur sur son personnage, envoyée à tous */
UCLASS(ClassGroup = (HotPoint))
class UHotPointAllureForce : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointAllureForce();

	/** Le composant d'allure de cet acteur (le personnage) ; nul s'il n'en a pas */
	static UHotPointAllureForce* De(const AActor* Acteur);

	/** Serveur : pose (ou retrouve) le composant sur ce personnage et lui donne cette allure ; nul sur un client */
	static UHotPointAllureForce* Poser(ACharacter* Personnage, const FHotPointAllure& Allure);

	const FHotPointAllure& GetAllure() const { return Allure; }
	EHotPointForce GetForce() const { return Allure.Force; }

	/** Serveur seulement : change l'allure (envoyée à tous) ; faux sur un client (le client ne fait que recevoir) */
	bool ServeurDefinir(const FHotPointAllure& Nouvelle);

	/** Les pièces construites sur cette machine (0 sur un serveur dédié) */
	int32 GetNbPieces() const { return NbPieces; }

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	UFUNCTION()
	void OnRep_Allure();

	/** Construit les pièces si l'allure a changé depuis la dernière construction */
	void Reconstruire();

	UPROPERTY(ReplicatedUsing = OnRep_Allure)
	FHotPointAllure Allure;

	FHotPointAllure Construite;
	int32 NbPieces = 0;
};
