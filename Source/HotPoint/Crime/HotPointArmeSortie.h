// T60 (24/12, fiche TASKS/T60-arme-sortie.md) : l'arme à feu en main est une menace pour ceux qui la voient, et rien d'autre.
// Elle rend « recherché » (un policier qui le voit peut l'interpeller), sans chaleur, sans signalement, sans point sur la carte.
// La police ne l'apprend que par des yeux : policier (la piste), garde (la banque), caméra (ici), témoin qui appelle (les civils).

#pragma once

#include "CoreMinimal.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointArmeSortie.generated.h"

class APlayerState;

UCLASS()
class UHotPointArmeSortie : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointArmeSortie* Get(const UObject* Contexte);

	/** Serveur : les voleurs à pied, arme à feu en main, en ce moment (relu deux fois par seconde) */
	const TArray<TWeakObjectPtr<APawn>>& Armes() const { return EnMain; }
	/** Serveur : son arme s'est vue : recherché, sans chaleur ni signalement */
	void ServeurRendreRecherche(APawn* Voleur);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override;

private:
	bool EstDehors(const FVector& Position);
	/** Les caméras actives qui l'ont dans leur champ préviennent le central ; vrai s'il est filmé */
	bool Filmer(APawn* Voleur);
	void Oublier(double T);
	void SurObjet(AActor* Joueur, FName Objet);

	/** Un voleur que son arme SEULE a rendu recherché : rangée et hors de vue un moment, le statut tombe */
	struct FSuivi
	{
		TWeakObjectPtr<APlayerState> Joueur;
		double RangeeDepuis = -1.0;
	};

	TArray<TWeakObjectPtr<APawn>> EnMain;
	TArray<FSuivi> Suivis;
	TMap<TPair<TWeakObjectPtr<AActor>, TWeakObjectPtr<APawn>>, double> Filmes;
	TArray<HotPointLieuxGeometrie::FHotPointLieuPose> Lieux;
	FDelegateHandle HObjet;
	float Attente = 0.f;
};
