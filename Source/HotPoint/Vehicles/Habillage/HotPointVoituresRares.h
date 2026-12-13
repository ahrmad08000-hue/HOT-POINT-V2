// Les voitures rares à voler (fiche TC1 E19, S2 ; places posées par la carte S9 le 12/11).
// À chaque partie (la carte est rechargée, GAME_DESIGN §1), le serveur pose quelques voitures rares (Data/CarrosseriesRares.csv) sur les
// places PLACE_VOITURE_RARE_* de la ville neuve (Data/VilleNeuve/Reperes_VilleNeuve.csv : mètres, x nord, y est, lacet = l'avant de la
// voiture, z = le sol), au hasard : une place par famille de lieux d'abord (villas, concession, port de plaisance, tours de bureaux, zone
// commerciale, résidentiel ; la famille est la note de la ligne jusqu'au « ; »), chaque fois une voiture différente, une peinture tirée
// au sort. Garées : un voleur les vole comme toute voiture garée (E maintenu, alarme, crime « vol de voiture »).
// Réglages : Data/VoituresRares.csv. Le serveur décide de tout ; les invités reçoivent les voitures par la réplication ordinaire de
// AHotPointVoiture (voiture du paquet, carrosserie et peinture répliquées ; un joueur arrivé en cours de partie les voit telles quelles).
#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointVoituresRares.generated.h"

class AHotPointVoiture;

/** Une place de voiture rare de la carte */
struct FHotPointPlaceRare
{
	FName Nom;
	/** En cm ; le lacet est l'avant de la voiture, la position est le sol */
	FTransform Repere;
	/** La famille de lieux (la note de la ligne jusqu'au « ; ») */
	FString Famille;
};

/** Les réglages des voitures rares (Data/VoituresRares.csv) */
struct FHotPointReglagesRares
{
	int32 NombreParPartie = 10;   // fiche TC1 E19 (07/11)
	FString TypePlace = TEXT("PLACE_VOITURE_RARE");
	FName TypeVoiture = TEXT("CIVILE_SPORT");
	/** 0 : au hasard à chaque partie ; un autre nombre : toujours le même tirage */
	int32 Graine = 0;
	/** Posée à cette hauteur au-dessus du sol, elle s'y pose */
	float HauteurPoseCm = 60.f;
};

namespace HotPointVoituresRares
{
	/** Data/VoituresRares.csv */
	HOTPOINT_API FString CheminReglages();
	/** Les réglages d'un texte au format de Data/VoituresRares.csv (Name, valeur, explication) ; faux et la raison si une clé est inconnue */
	HOTPOINT_API bool LireReglagesTexte(const FString& Texte, FHotPointReglagesRares& Out, FString& Erreur);
	/** Les réglages du fichier (les valeurs par défaut s'il est illisible : écrit dans le journal) */
	HOTPOINT_API FHotPointReglagesRares LireReglages();
	/** Les places de ce type dans un texte au format de Reperes_VilleNeuve.csv (Name, type, x_m, y_m, z_m, lacet_deg, notes ; guillemets permis) */
	HOTPOINT_API TArray<FHotPointPlaceRare> LirePlaces(const FString& TexteCsv, const FString& TypePlace);
	/** Les places de ce type de Data/VilleNeuve/Reperes_VilleNeuve.csv */
	HOTPOINT_API TArray<FHotPointPlaceRare> PlacesVilleNeuve(const FString& TypePlace);
	/** Les voitures rares (noms du paquet du camp « rare », avec leur voiture détaillée), triées */
	HOTPOINT_API TArray<FName> LignesRares();
	/**
	 * Nombre places au plus, toutes différentes : une par famille d'abord, puis une deuxième par famille, et ainsi de suite ; l'ordre des
	 * familles et des places de chaque famille est tiré par Hasard (on ne les trouve pas toujours au même endroit)
	 */
	HOTPOINT_API TArray<int32> ChoisirPlaces(const TArray<FHotPointPlaceRare>& Places, int32 Nombre, FRandomStream& Hasard);
}

/** Les voitures rares d'une partie (sous-système du monde ; le serveur seul pose et retire) */
UCLASS()
class HOTPOINT_API UHotPointVoituresRares : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointVoituresRares* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;

	/** Serveur, ville neuve : les places de la carte et les réglages ; faux chez un invité, sur une autre carte ou si c'est déjà fait */
	bool ServeurPoserDepuisCarte();
	/** Serveur : pose Nombre voitures rares sur ces places (Graine 0 : au hasard) ; faux chez un invité, si c'est déjà fait ou si rien n'est posé */
	bool ServeurPoser(const TArray<FHotPointPlaceRare>& Places, int32 Nombre, int32 Graine = 0);
	/** Serveur : retire les voitures posées qui sont encore là */
	void ServeurRetirer();

	/** Les voitures posées encore là (serveur) */
	TArray<AHotPointVoiture*> GetVoitures() const;
	/** Les places occupées au départ, dans l'ordre de pose (serveur) */
	const TArray<FHotPointPlaceRare>& GetPlacesOccupees() const { return Occupees; }
	bool EstPose() const { return bPose; }

private:
	bool EstServeur() const;

	TArray<TWeakObjectPtr<AHotPointVoiture>> Voitures;
	TArray<FHotPointPlaceRare> Occupees;
	bool bPose = false;
};
