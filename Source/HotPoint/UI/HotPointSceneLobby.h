// T11 (19/12) : les personnages en 3D du lobby (fiche TASKS/T11-armes-lobby.md). Chez le joueur seulement, rien ne part au serveur.
//
// Le rendu de la ville est coupé derrière le lobby : une petite scène à part (l'équipe, quatre lampes, une caméra de capture), posée
// loin sous la carte, est photographiée 30 fois par seconde dans une image que l'écran du lobby dessine. Canal de lumière 1 : ni le
// soleil de la ville sur les figurants, ni nos lampes sur la ville. Détruite dès qu'on quitte le lobby.

#pragma once

#include "CoreMinimal.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointSceneLobby.generated.h"

class AActor;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

struct FHotPointFigurant
{
	FHotPointApparence Apparence;
	/** L'arme rangée sur lui ; aucune : on ne la connaît pas (équipier) */
	FName Arme;
	/** T36 : le grade que montrent ses épaules (sans effet sur une tenue de voleur) */
	int32 Grade = 0;
};

UCLASS()
class UHotPointSceneLobby : public UObject
{
	GENERATED_BODY()

public:
	/** La taille du cadre où l'image est dessinée, en pixels de la toile du lobby (1920 × 1080) */
	static constexpr float Largeur = 930.f, Hauteur = 756.f;

	/** Montre ces figurants (le premier au milieu, devant) ; Angle : celui du premier, en degrés */
	void Suivre(UWorld* Monde, const TArray<FHotPointFigurant>& Voulus, float Angle, float Dt);
	void Fermer();

	UTextureRenderTarget2D* GetImage() const { return bPrete ? Image.Get() : nullptr; }
	/** UI1 (26/12) : 0 tant que ses textures arrivent (sinon il se montre tout blanc quelques secondes), puis 1 en un tiers de seconde */
	float GetApparition() const { return Apparition; }
	/** Où se trouve la tête de ce figurant dans le cadre (pixels de la toile) */
	FVector2f Tete(int32 Indice) const { return Projeter(Indice, 190.f); }
	FVector2f Pieds(int32 Indice) const { return Projeter(Indice, 0.f); }

private:
	struct FPlace
	{
		TWeakObjectPtr<AActor> Acteur;
		FHotPointApparence Apparence;
		FName Arme;
		int32 Grade = 0;
	};

	bool Ouvrir(UWorld* Monde);
	void Placer(FPlace& P, const FHotPointFigurant& V, UWorld* Monde);
	static float DecalageX(int32 Indice);
	FVector2f Projeter(int32 Indice, float Altitude) const;

	TArray<FPlace> Places;
	TWeakObjectPtr<AActor> Plateau;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Image;
	float Champ = 0.f;
	float AngleAffiche = 0.f;
	float ChampCapture = 0.f;
	float DepuisPhoto = 1.f;
	bool bPrete = false;
	bool TexturesLa() const;
	float Apparition = 0.f;
	int32 MatieresEnPreparation(int32* Incompletes) const;
	float TexturesS = 0.f;
	int32 Bonnes = 0;
	float AttenteS = 0.f;
	float DepuisVerif = 0.f;
	bool bHabille = false;
};
