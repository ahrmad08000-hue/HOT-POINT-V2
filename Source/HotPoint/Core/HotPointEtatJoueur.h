// L'état d'un joueur partagé par les modules (ARCHITECTURE.md §3, module Core) : son camp, sa chaleur, sa barre « Se faire oublier »
// et son statut « recherché » (GAME_DESIGN §5 et §8).
//
// C'est un APlayerState : il suit le JOUEUR (pas son personnage, qui change quand on monte dans une voiture ou qu'on réapparaît).
// Le serveur décide : seul le serveur écrit (les fonctions Serveur...). Réplication : le camp et le statut recherché vont à tous
// (la police voit les recherchés) ; la chaleur et la barre d'oubli vont seulement au propriétaire (on ne voit pas la chaleur des autres).
// Heat écrit la chaleur et l'oubli, Crime écrit le statut : ils ne s'appellent pas, ils passent par les événements de Core.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Core/HotPointTypes.h"
#include "HotPointEtatJoueur.generated.h"

UCLASS()
class AHotPointEtatJoueur : public APlayerState
{
	GENERATED_BODY()

public:
	/** L'état du joueur de cet acteur : un personnage ou une voiture conduite (par son contrôleur), ou le contrôleur lui-même ; nul sinon */
	static AHotPointEtatJoueur* De(const AActor* Acteur);

	EHotPointEquipe GetEquipe() const { return Equipe; }

	/** Serveur : le camp a été donné par le jeu (ServeurDefinirEquipe), pas le « voleur » par défaut de l'arrivée (GD §9 bis : le RENFORT se décide au vrai choix) */
	bool EquipeChoisie() const { return bEquipeChoisie; }

	/** Chaleur de 0 à 100 */
	float GetChaleur() const { return Chaleur; }

	/** Palier de la chaleur, de 1 à 4 (0 : pas de chaleur) ; lu dans Chaleur.csv */
	int32 GetPalier() const;

	/** Barre « Se faire oublier », de 0 à 1 */
	float GetOubli() const { return Oubli; }

	bool EstRecherche() const { return bRecherche; }

	/** Jauge de repérage (T07a, GAME_DESIGN §5) : la plus haute des jauges des policiers IA qui sont en train de repérer ce joueur, de 0 à 1 ; 1 = vu */
	float GetReperage() const { return Reperage; }
	/** D'où il est repéré : la place du policier IA dont la jauge est la plus haute (03.5 / 07.11 : flèche autour du viseur) */
	FVector GetSourceReperage() const { return SourceReperage; }
	/** Posture (GAME_DESIGN §5) : « armé » après une violence signalée (la police IA tire), sinon « à interpeller » ; au seul propriétaire */
	bool EstArme() const { return bArme; }

	// ---- Côté serveur seulement ----

	void ServeurDefinirEquipe(EHotPointEquipe NouvelleEquipe);
	void ServeurDefinirChaleur(float NouvelleChaleur);
	void ServeurDefinirOubli(float NouvelOubli);
	void ServeurDefinirRecherche(bool bNouveauStatut);
	void ServeurDefinirReperage(float NouveauReperage);
	void ServeurDefinirReperage(float NouveauReperage, const FVector& Source);
	void ServeurDefinirPosture(bool bNouvelleArme);

	//~ Begin AActor interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

private:
	UPROPERTY(Replicated)
	EHotPointEquipe Equipe = EHotPointEquipe::Bandit;

	/** Serveur seulement, non envoyé */
	bool bEquipeChoisie = false;

	UPROPERTY(Replicated)
	bool bRecherche = false;

	UPROPERTY(Replicated)
	float Chaleur = 0.f;

	UPROPERTY(Replicated)
	float Oubli = 0.f;

	UPROPERTY(Replicated)
	float Reperage = 0.f;

	UPROPERTY(Replicated)
	FVector_NetQuantize SourceReperage = FVector::ZeroVector;
	/** Serveur : la place du repérage envoyée la dernière fois de force (ForceNetUpdate au-delà de 3 m) */
	FVector SourceEnvoyee = FVector::ZeroVector;

	UPROPERTY(Replicated)
	bool bArme = false;
};
