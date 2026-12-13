// Panneau de réglage (touche F10), T02b puis T02c.
//
// Le créateur règle lui-même ce qui se SENT, en jouant : un curseur par colonne du CSV de ce qu'il règle, des interrupteurs,
// « Enregistrer » (écrit la ligne dans son CSV de Data/ et met la table livrée à jour) et « Annuler ».
// Le panneau règle une « source » : le joueur à pied (Data/Joueur.csv). La conduite n'a plus de panneau (T02z, base blanche :
// interface de réglage réservée au joueur) ; les armes pourraient venir de la même façon.
//
// Disponible seulement dans l'éditeur et les versions de développement : jamais dans une version publique (UE_BUILD_SHIPPING).
// Toute la logique est en C++ (Slate), aucune dans un Blueprint.

#pragma once

#include "CoreMinimal.h"

class APlayerController;
class AActor;
class AHotPointPersonnage;
class SWidget;

#if !UE_BUILD_SHIPPING

/** Une colonne réglable : nom dans le CSV, libellé, plage et pas du curseur */
struct FHotPointColonneReglage
{
	const TCHAR* Nom;
	const TCHAR* Libelle;
	float Min;
	float Max;
	float Pas;
	int32 Decimales;
};

struct FHotPointGroupeReglage
{
	const TCHAR* Titre;
	TArray<FHotPointColonneReglage> Colonnes;
};

/** Un interrupteur : une colonne 0 ou 1 du CSV */
struct FHotPointInterrupteurReglage
{
	const TCHAR* Nom;
	const TCHAR* Libelle;
};

/** Ce que le panneau règle : la voiture conduite, ou le joueur à pied */
class IHotPointSourceReglage
{
public:
	virtual ~IHotPointSourceReglage() = default;

	/** L'acteur réglé (la voiture ou le personnage) */
	virtual AActor* GetCible() const = 0;

	/** Titre du panneau, et ligne de lecture en direct (vitesse, angle...) */
	virtual FString Titre() const = 0;
	virtual FString Lecture() const = 0;

	/** Les curseurs, groupés, et les interrupteurs */
	virtual const TArray<FHotPointGroupeReglage>& Groupes() const = 0;
	virtual const TArray<FHotPointInterrupteurReglage>& Interrupteurs() const = 0;

	/** Lit et change une colonne de l'acteur réglé ; le changement agit tout de suite */
	virtual float Lire(FName Colonne) const = 0;
	virtual void Ecrire(FName Colonne, float Valeur) = 0;

	/** Écrit la ligne dans le CSV / revient à la dernière version enregistrée ; renvoie le message à afficher */
	virtual bool Enregistrer(FString& Message) = 0;
	virtual bool Annuler(FString& Message) = 0;

	/** La conduite seulement : curseur principal et réglages tout faits */
	virtual bool ADesStyles() const { return false; }
	virtual void DefinirStyle(float Style) {}
	virtual void AppliquerReglage(FName NomReglage, FString& Message) {}
	virtual float LireStyle() const { return 0.f; }
};

class FHotPointPanneauReglage : public TSharedFromThis<FHotPointPanneauReglage>
{
public:
	/** Le joueur à pied : la source du réglage (nulle : rien à régler) */
	static TSharedPtr<IHotPointSourceReglage> CreerSourcePied(AHotPointPersonnage* Personnage);

	/** Ouvre le panneau ; la souris sert aux curseurs, la conduite et la marche restent au clavier */
	void Ouvrir(APlayerController* Controleur, TSharedPtr<IHotPointSourceReglage> NouvelleSource);

	/** Ferme le panneau et rend la souris au jeu */
	void Fermer(APlayerController* Controleur);

	bool EstOuvert() const { return Contenu.IsValid(); }

	/** Le joueur a changé de voiture ou est descendu : le panneau règle autre chose (il est reconstruit) */
	void ChangerSource(TSharedPtr<IHotPointSourceReglage> NouvelleSource);

	// ---- Appelées par les curseurs du panneau (et par les tests) ----

	IHotPointSourceReglage* GetSource() const { return Source.Get(); }
	AActor* GetCible() const { return Source.IsValid() ? Source->GetCible() : nullptr; }

	float Lire(FName Colonne) const;
	void Ecrire(FName Colonne, float Valeur);
	void DefinirStyle(float Style);
	void AppliquerReglage(FName NomReglage);
	void Enregistrer();
	void Annuler();

	/** Message du dernier bouton (réussite ou erreur) */
	const FString& GetMessage() const { return Message; }

private:
	/** Construit le contenu du panneau pour la source actuelle et l'ajoute à la fenêtre de jeu */
	void ConstruireContenu();
	void RetirerContenu();

	TSharedPtr<IHotPointSourceReglage> Source;
	TSharedPtr<SWidget> Contenu;
	FString Message;
};

#endif // !UE_BUILD_SHIPPING
