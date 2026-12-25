// T13 (25/12, fiche TASKS/T13-T15-competences-planque.md ; règles : Docs/GDD-COMPLET/06) : les compétences.
//
//   - HotPointCompetences : les tables (Data/Competences/) et LA porte unique des effets. Un système demande « combien pour lui ? »
//     (Bonus), sans savoir si cela vient d'une compétence ou de sa planque (T15) ; le total est borné par Data/Competences/Effets.csv.
//   - UHotPointCompetences : les rangs d'un joueur, à côté du salon et dans la même sauvegarde. Le client demande, le serveur décide ;
//     ses rangs ne partent qu'à lui.
// Les points ne sont pas gardés : ils se comptent depuis son niveau, sa Légende et ses mobiles, moins les rangs pris.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeSavableComponent.h"
#include "HotPointCompetences.generated.h"

class APlayerState;
class UHotPointSalon;

namespace HotPointCompetences
{
	/** Data/Competences/Effets.csv : ce qu'un bonus change, son plafond toutes sources réunies, et sa phrase ({v} : la valeur) */
	struct FEffet
	{
		FName Nom, Unite;
		float Plafond = 0.f;
		FString Texte;
	};
	struct FBonus
	{
		FName Effet;
		/** La valeur totale à chaque rang */
		TArray<float> Valeurs;
	};
	struct FBranche
	{
		FName Nom;
		bool bPolice = false;
		FString NomAffiche, Role, Phrase;
	};
	struct FCompetence
	{
		FName Nom, Branche;
		bool bPolice = false;
		/** 1 à 4 : libre ; 5 à 7 : porte ; 8 : maîtrise */
		int32 Numero = 1;
		FString NomAffiche;
		/** 0 : son effet n'existe pas encore dans le jeu : jamais montrée, jamais achetable */
		bool bPret = false;
		TArray<FBonus> Bonus;
		bool Maitrise() const { return Numero >= 8; }
		bool Porte() const { return Numero >= 5; }
		int32 RangMax() const { return Maitrise() ? 1 : 5; }
	};

	const TArray<FEffet>& Effets();
	const FEffet* Effet(FName Nom);
	const TArray<FBranche>& Branches();
	const FBranche* Branche(FName Nom);
	const TArray<FCompetence>& Toutes();
	const FCompetence* Trouver(FName Nom);
	float Reglage(const TCHAR* Nom, float ParDefaut);
	/** Le prix de ce rang (1 à 5) en points */
	int32 Cout(const FCompetence& C, int32 Rang);
	/** Les points à mettre d'abord dans la branche : à la mesure de ce qui y est construit (une porte n'est jamais hors d'atteinte) */
	int32 Porte(const FCompetence& C);
	/** « Crocheter : 15 % plus vite » */
	FString Phrase(FName Effet, float Valeur);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);

	/** Ce que ses compétences et sa planque lui donnent dans son camp du moment, sous le plafond ; 0 pour un agent IA ou un civil */
	float Bonus(const AActor* Qui, FName Effet);
	/** Une durée ou un prix, réduit de son bonus en % */
	float Reduire(const AActor* Qui, FName Effet, float Valeur);
	/** … ou augmenté */
	float Augmenter(const AActor* Qui, FName Effet, float Valeur);
	/** Le meilleur policier humain en jeu (ce qui sert à toute la police ne s'additionne pas) */
	float Meilleur(const UObject* Contexte, FName Effet);
	/** Un équipier proche (lui compris si bLuiAussi) qui a cet effet : sa valeur, sinon 0 */
	float Aura(const AActor* Qui, FName Effet, bool bLuiAussi = true);

	/** La durée d'un crochetage (jamais sous le plancher, sauf si elle l'était déjà) */
	float DureeCrochetage(const AActor* Qui, float DureeS);
	/** La durée des menottes : la sienne, le chef d'équipe proche, l'étau */
	float DureeMenottes(const AActor* Policier, const AActor* Cible, float DureeS);
	float DureeReleve(const AActor* Sauveur, float DureeS);
	/** L'XP en plus de son équipe [%] : rôles réunis, chef de bande */
	float XpEquipePct(const APlayerState* Joueur);
	/** Le prix d'un achat pour lui */
	int32 Prix(const AActor* Qui, int32 Prix);
}

USTRUCT()
struct FHotPointRangCompetence
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Competence;
	UPROPERTY(SaveGame)
	uint8 Rang = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointCompetences : public UActorComponent, public INarrativeSavableComponent
{
	GENERATED_BODY()

public:
	UHotPointCompetences();
	static UHotPointCompetences* De(const AActor* Acteur);

	int32 Rang(FName Competence) const;
	/** Gagnés depuis toujours, et déjà mis */
	int32 PointsGagnes(bool bPolice) const;
	int32 PointsMis(bool bPolice) const;
	int32 PointsLibres(bool bPolice) const { return FMath::Max(0, PointsGagnes(bPolice) - PointsMis(bPolice)); }
	int32 PointsDansBranche(FName Branche) const;
	/** Son bonus dans ce camp, sans la planque ni plafond */
	float Valeur(FName Effet, bool bPolice) const;
	/** Le rôle que ses compétences lui donnent dans ce camp (une étiquette ; rien : NAME_None) */
	FName Role(bool bPolice) const;
	/** Peut-il prendre le rang suivant ? Sinon la raison, lisible */
	bool PeutApprendre(FName Competence, FString* Raison = nullptr) const;
	/** Le prix pour tout reprendre (argent propre) */
	int32 PrixReprise(bool bPolice) const;
	const FString& GetMessage() const { return Message; }

	void DemanderApprendre(FName Competence);
	void DemanderReprendre(bool bPolice);

	// ---- Serveur seulement ----
	bool ServeurApprendre(FName Competence, FString* Raison = nullptr);
	bool ServeurReprendre(bool bPolice, FString* Raison = nullptr);
	/** « Partir et revenir » : le voleur oublie tout, sans payer */
	void ServeurOublierVoleur();
	void ServeurProfilNeuf();
	/** Profil relu : trop de points mis (une table a changé) : tout est rendu, sans frais */
	void ServeurVerifierPoints();
	/** Profileur : prêt ? Il sert alors, et attend son délai */
	bool ServeurPrendreProfileur(double Maintenant);

	//~ INarrativeSavableComponent
	virtual void PrepareForSave_Implementation() override {}
	virtual void Load_Implementation() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Server, Reliable)
	void RpcApprendre(FName Competence);
	UFUNCTION(Server, Reliable)
	void RpcReprendre(bool bPolice);
	UFUNCTION()
	void OnRep_Rangs() { Calculer(); }

	bool Repondre(bool bBon, const FString& Texte, FString* Raison);
	void Calculer();
	void Oublier(bool bPolice);

	UPROPERTY(ReplicatedUsing = OnRep_Rangs, SaveGame)
	TArray<FHotPointRangCompetence> Rangs;
	UPROPERTY(Replicated, SaveGame)
	int32 ReprisesVoleur = 0;
	UPROPERTY(Replicated, SaveGame)
	int32 ReprisesPolice = 0;
	UPROPERTY(Replicated)
	FString Message;

	TMap<FName, float> Totaux[2];
	double ProfileurA = -1e9;
	double FenetreS = 0.0;
	int32 Demandes = 0;
	friend class UHotPointPlanque;
	/** Une demande de sa machine : au salon seulement, et pas en rafale (chacune écrit le profil sur le disque) */
	static bool Refusee(const UActorComponent& C, double& Fenetre, int32& Nombre);
};
