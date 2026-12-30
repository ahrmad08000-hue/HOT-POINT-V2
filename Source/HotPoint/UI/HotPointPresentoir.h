// UI1 (26/12) : le présentoir en 3D du marché et du garage (fiche TASKS/UI1-menu-qg.md). Chez le joueur seulement.
//
// Montre le VRAI modèle du jeu (l'arme qu'on tiendra, la voiture qu'on conduira, avec sa peinture) sous un éclairage de studio, dans
// une image transparente que l'écran du lobby dessine sur son décor. Même méthode que HotPointSceneLobby : une petite scène à part, loin
// sous la carte, canal de lumière 1, détruite dès qu'on quitte ces pages. Le chargement se fait sans bloquer : l'image arrive quand le
// modèle est là (d'ici là, l'écran montre l'icône).

#pragma once

#include "CoreMinimal.h"
#include "HotPointPresentoir.generated.h"

class AActor;
class URectLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
struct FHotPointArticle;
struct FStreamableHandle;

UCLASS()
class UHotPointPresentoir : public UObject
{
	GENERATED_BODY()

public:
	/** La taille du cadre dessiné, en pixels de la toile du lobby (1920 × 1080) */
	static constexpr float Largeur = 900.f, Hauteur = 600.f;

	/** Cet article a-t-il un modèle à montrer (arme ou voiture) ? */
	static bool Sait(const FHotPointArticle& Article);
	/** À appeler à chaque image tant que la page le montre */
	void Montrer(UWorld* Monde, const FHotPointArticle& Article, bool bPolice, float Dt);
	void Tourner(float Degres);
	void Fermer();

	/** L'image de cet article ; nulle tant que son modèle charge */
	UTextureRenderTarget2D* GetImage(FName Article) const { return bPrete && Montre == Article ? Image.Get() : nullptr; }
	/** Depuis l'arrivée du modèle (secondes) : pour son entrée à l'écran */
	float GetDepuisS() const { return DepuisS; }

	/** Outil : écrit l'image actuelle en PNG transparent, serrée autour de l'objet ; faux si rien n'est prêt */
	bool Enregistrer(const FString& Fichier);

private:
#if WITH_EDITOR
	bool bInspectionFaite = false;
#endif
	bool Ouvrir(UWorld* Monde);
	void Monter(const FHotPointArticle& Article, bool bPolice);
	void Photographier();

	TWeakObjectPtr<AActor> Plateau;
	TWeakObjectPtr<AActor> Objet;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> Image;
	TSharedPtr<FStreamableHandle> Chargement;
	FName Voulu;
	FName Montre;
	bool bVoiture = false;
	bool bPrete = false;
	/** Centre et rayon de l'objet, en tournant sur lui-même */
	FVector Centre = FVector::ZeroVector;
	float Rayon = 50.f;
	float DemiHauteur = 20.f;
	/** Le tour donné par le joueur, et ce qu'il en reste à parcourir */
	float Tour = 0.f;
	float Elan = 0.f;
	float TempsAuto = 0.f;
	bool bMouvement = false;
	float DepuisS = 0.f;
	float DepuisPhoto = 1.f;
};
