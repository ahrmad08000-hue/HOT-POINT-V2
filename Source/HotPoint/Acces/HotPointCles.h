// T49 (24/12, fiche TASKS/T49-cles-trousseau.md) : ce que les clés ouvrent, combien on en porte, et la serrure qu'on change.
// Tout chiffre vient de Data/Acces/Cles.csv et Trousseau.csv. Les clés elles-mêmes sont dans le sac (UHotPointSac).

#pragma once

#include "CoreMinimal.h"
#include "Acces/HotPointCle.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointCles.generated.h"

class AActor;
class APawn;
namespace HotPointSerrures { struct FSerrure; }

namespace HotPointCles
{
	struct FModele
	{
		FName Nom, Objet;
		FString Affiche;
		TArray<FName> Types;
		int32 Niveau = 0;
		int32 Usages = 0;
		bool bNuit = false;
	};

	const FModele* Modele(FName Cle);
	float Reglage(FName Nom);
	/** La clé que donne un objet trouvé dans ce type de lieu (un badge prend le niveau de sa porte la plus fermée) ; vide : ce n'est pas une clé */
	FName DuObjet(FName Objet, FName TypeLieu);
	/** Ce que ce porteur donne sous la menace : la clé de la serrure la plus longue du lieu, hors ce qu'il a déjà ouvert ; vide : rien */
	FName DuPorteur(FName Porteur, FName TypeLieu, FName DejaOuvert);

	bool Ouvre(const FHotPointCle& Cle, const HotPointSerrures::FSerrure& Serrure, FName Lieu, bool bNuit);
	/** Celle qui servirait : la plus usée d'abord, celle de la poche sûre en dernier ; -1 : aucune */
	int32 Choisir(const TArray<FHotPointCle>& Cles, const HotPointSerrures::FSerrure& Serrure, FName Lieu, bool bNuit);
	/** Range une clé (la même recharge la sienne) ; faux si l'anneau est plein */
	bool Ranger(TArray<FHotPointCle>& Dans, const FHotPointCle& Cle, int32 Places);

	int32 Places(const APawn* Joueur);
	bool EstProtege(const APawn* Joueur);
	bool Nuit(const UObject* Contexte);
	FString NomLieu(FName Lieu);
	/** « Clé de porte — Supérette du port » */
	FString Texte(const FHotPointCle& Cle);
}

/** Serveur : la serrure de chaque lieu, et les porteurs qui vont s'apercevoir du vol */
UCLASS()
class UHotPointCles : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCles* Get(const UObject* Contexte);

	int32 Version(FName Lieu) const { return Versions.FindRef(Lieu); }
	bool Sert(const FHotPointCle& Cle) const { return Cle.Lieu.IsNone() || Cle.Version == Version(Cle.Lieu); }

	/** Un porteur vient de perdre sa clé : réveillé, il change la serrure après serrure_changee_s ; tué, seulement quand un civil l'a trouvé */
	void ServeurVol(FName Lieu, AActor* Porteur);
	/** La serrure du lieu change maintenant : toutes ses clés meurent, chez tout le monde et dans les sacs au sol */
	void ServeurChangerSerrure(FName Lieu);

#if WITH_DEV_AUTOMATION_TESTS
	void VieillirPourTest(double S) { for (FVol& V : Vols) { V.DepuisS -= S; if (V.TombeS >= 0.0) { V.TombeS -= S; } } }
	int32 VolsPourTest() const { return Vols.Num(); }
#endif

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool IsTickable() const override { return !Vols.IsEmpty(); }
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override;

private:
	struct FVol
	{
		FName Lieu;
		TWeakObjectPtr<AActor> Porteur;
		double DepuisS = 0.0;
		/** Depuis quand il est tué ou à terre ; négatif : debout */
		double TombeS = -1.0;
	};

	TMap<FName, int32> Versions;
	TArray<FVol> Vols;
	float Attente = 0.f;
};
