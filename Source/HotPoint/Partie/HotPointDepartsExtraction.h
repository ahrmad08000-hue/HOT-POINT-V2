// T01 (18/12, Claude chef) : les départs d'extraction de la section 1 du GD (« façon GD1 »), la base de travail tant que le créateur n'a
// pas choisi comment « s'extraire à tout moment » (GD §19 : « Jusqu'à cette décision, les règles de la section 1 restent la base de
// travail » ; page TASKS/PRODUCTION-AAA/96). Règles : fiche 01 B6 ; méthode et décision : TASKS/T01-boucle-partie.md.
//
//   - 10:00, 20:00, 30:00 : 3 points tirés (un par tiers de la carte, d'ouest en est ; jamais les 3 mêmes que la fois d'avant quand
//     la carte en a assez) ouverts 2 min ; annonces EXTRACTION_VOLEURS et EXTRACTION_POLICE (quartiers).
//   - 35:00 → 45:00 : ouverts en continu, nouveau tirage toutes les 3 min, annoncé aux voleurs 30 s avant (ROTATION_BIENTOT).
//   - Chaque joueur reçoit par son canal privé les points ouverts : le voleur la place exacte (cercle de 10 m), la police une zone
//     (centre décalé, rayon zone_police_m) et « en cours » quand un compteur y tourne (annonce EXTRACTION_EN_COURS).
//   - Le compteur de 30 s, la pause, le dépôt et « Partir » restent ceux du tronc commun (UHotPointExtractionPartie).
// Allumée quand Data/Partie/Extraction.csv `facon` vaut GD1 ; une seule façon à la fois (éteinte si le passeur de B l'est).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointDepartsExtraction.generated.h"

UCLASS()
class UHotPointDepartsExtraction : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointDepartsExtraction* Get(const UObject* Contexte);
	/** Essais : forcer allumée ou éteinte (non fixé : la table décide) */
	static void ForcerActive(TOptional<bool> Valeur);
	static bool EstActive();

	struct FOuvert
	{
		int32 Point = 0;
		float JusquAS = 0.f;
		/** Le centre de la zone montrée à la police (décalé du point, tiré une fois) */
		FVector ZonePolice = FVector::ZeroVector;
	};
	const TArray<FOuvert>& GetOuverts() const { return Ouverts; }
	/** Le nom court d'un point pour l'écran et les annonces (EXTRACTION_PORT → « Port ») */
	static FString Quartier(FName NomPoint);

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	void SurAvance(float Avant, float Apres);
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurLancee(int32 Point, int32 Groupe);
	/** Ferme les points du tirage d'avant (un compteur lancé va au bout) et ouvre un nouveau tirage jusqu'à JusquAS */
	void Tirer(float JusquAS, bool bAnnoncerVoleurs);
	void Fermer();
	void Publier(float Heure);

	TArray<FOuvert> Ouverts;
	/** Les points du tirage d'avant (pour ne pas reprendre les mêmes) */
	TArray<int32> Precedents;
	float ProchainePublication = -1.f;
	FDelegateHandle HAvance, HMoment, HLancee;
};
