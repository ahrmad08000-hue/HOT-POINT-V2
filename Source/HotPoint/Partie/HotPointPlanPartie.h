// T23 (20/12) : le Plan du coup et la Commande, jugés par le serveur (fiche TASKS/T23-plan-du-coup.md ; règles : Docs/GDD-COMPLET/01 §6, §9).
//
//   - Le plan se choisit au salon (UHotPointCarriere). Il est figé ici dès que le voleur entre en ville : plus rien ne le change.
//   - Le serveur regarde la partie (extractions, alertes, palier 4, allié délivré) et dit « réussi » une fois pour toutes ; ce qui n'est
//     pas réussi au bilan est raté. Un plan raté ne coûte que sa récompense.
//   - La Commande et le Trophée demandent un objet VOLÉ dans cette partie, dans le bon type de lieu : un objet acheté ne compte pas.
//   - T26 : la notoriété (Data/Notoriete.csv). Elle se gagne « en jeu » et n'est gardée qu'en extrayant ; arrêté, mort ou pas sorti à la
//     fin : tout ce qui n'est pas encaissé est perdu. La signature se laisse sur un lieu qu'on vient de voler (E tenue 2 s).
// Le client ne demande que sa signature ; tout le reste est vu par le serveur.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointPlanPartie.generated.h"

class AHotPointLieu;
class APawn;
class APlayerState;

UCLASS()
class UHotPointPlanPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointPlanPartie* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Un objet vient d'être volé dans un lieu de ce type (UHotPointLieux::Remettre) */
	void ServeurNoterVol(FName Objet, int32 Quantite, FName TypeLieu);
	/** T26 : il a pris quelque chose dans ce lieu : son coup, qu'il peut signer */
	void ServeurNoterCoup(APlayerState* Voleur, const AHotPointLieu& Lieu);
	/** T26 : il commence (ou lâche) sa signature là où il est ; le serveur compte le temps */
	bool ServeurSigner(APlayerState* Voleur, bool bTenir);
	/** T26 : un lieu signé donne sa méthode à la police : le rayon de ses signalements × ce facteur (1 : rien) */
	float FacteurRayon(const APlayerState* Voleur) const;
	/** Juste avant que le butin sorte du sac : la commande livrée ou le trophée gardé. Rend les dollars en plus ; Ensemble : combien extraient au même instant */
	int32 ServeurAvantExtraction(APlayerState* Voleur, int32 Ensemble);

	FName GetPlan(const APlayerState* Voleur) const;
	/** -1 : sans plan ; 0 : pas (encore) réussi ; 1 : réussi */
	int32 Verdict(const APlayerState* Voleur) const;
	/** Le bonus d'XP d'un plan réussi [%] */
	float BonusXpPct(const APlayerState* Voleur) const;

private:
	struct FSuivi
	{
		/** Figé à l'entrée en ville */
		bool bFige = false;
		bool bReussi = false;
		bool bAlerte = false;
		FName Plan;
		/** La ligne de Commandes.csv (Client et Trophée) */
		FName Cible;
		int32 Niveau = 1;
		int32 Dollars = 0;
		int32 Ensemble = 0;
		float PalierQuatreS = 0.f;
		bool bLivre = false;
		// T26
		float PoursuiteS = 0.f;
		int32 PalierMax = 0;
		/** Les lieux où il a volé (nom → type), et ceux qu'il a signés */
		TMap<FName, FName> Coups;
		TSet<FName> Signes;
		/** Les types de lieux volés depuis sa dernière extraction (grand coup) */
		TSet<FName> TypesVoles;
		float SigneDepuisS = -1.f;
		FVector SigneOu = FVector::ZeroVector;
		float ConnuJusquaS = -1.f;
	};

	bool EstServeur() const;
	FSuivi* Suivre(APlayerState* Voleur);
	const FSuivi* Trouver(const APlayerState* Voleur) const;
	void Reussir(APlayerState* Voleur, FSuivi& S);
	void SurAvance(float Avant, float Apres);
	void SurExtraction(APlayerState* Voleur, int32 Dollars);
	int32 Vole(FName Objet, FName TypeLieu) const;
	/** Le lieu volé par lui, pas encore signé, où il se tient */
	const AHotPointLieu* LieuASigner(const APlayerState* Voleur, const FSuivi& S) const;
	void AvancerSignatures(float Heure);
	void NoterNotoriete(APlayerState* Voleur, FName Source, float Valeur = 1.f);

	TMap<TWeakObjectPtr<APlayerState>, FSuivi> Suivis;
	TMap<FString, FSuivi> Absents;
	TMap<TPair<FName, FName>, int32> Vols;
	float ProchainTour = -1.f;

	FDelegateHandle HMoment, HAvance, HExtraction, HVie, HAlerte, HTrahison, HLibere, HAbsent, HRevenu;
};
