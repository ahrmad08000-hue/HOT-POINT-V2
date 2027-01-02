// Personnalisation des joueurs (TP1) : l'apparence d'un joueur, gardée par le serveur.
//
// Un composant posé par le serveur sur l'état du joueur (APlayerState) à son arrivée (HotPointPersonnagesSousSysteme) : il suit
// le JOUEUR, pas son personnage (qui change à la réapparition), et il est envoyé à tous les clients.
// Le serveur décide (méthode, étape 5) : le client ne fait que demander (ServeurChoisir) ; le serveur vérifie (identifiants connus,
// tenue permise au camp, une seule fois) et range le choix ; s'il refuse, il le dit au seul joueur (ClientRefus).
// Chaque machine qui dessine (pas le serveur dédié) construit les pièces quand l'apparence ou le personnage change.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HotPointTypes.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "HotPointApparenceEtat.generated.h"

class ACharacter;
class USkeletalMeshComponent;
class APawn;
class APlayerController;
class APlayerState;
class FHotPointEcranCreation;

UCLASS(ClassGroup = (HotPoint))
class UHotPointApparenceEtat : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointApparenceEtat();

	/** Le composant d'un joueur, depuis son état, son personnage ou son contrôleur ; nul sinon */
	static UHotPointApparenceEtat* De(const AActor* Acteur);

	const FHotPointApparence& GetApparence() const { return Apparence; }

	/** Vrai quand le joueur a confirmé son choix (une seule fois) */
	bool EstChoisie() const { return bChoisie; }

	/** Le joueur local demande cette apparence (écran de création ou profil enregistré) */
	UFUNCTION(Server, Reliable)
	void ServeurChoisir(const FHotPointApparence& Choix);

	/** Serveur seulement : accepte le choix s'il est valable, et que le joueur est au lobby ou n'a pas encore choisi ; sinon Raison */
	bool ServeurAppliquer(const FHotPointApparence& Choix, FString& Raison);

	/** Serveur seulement : un joueur revenu dans la même partie retrouve son choix (« une seule fois » : relecture du 06/11) */
	void ServeurRestaurer(const FHotPointApparence& Choix);

	/** Le serveur a refusé un choix : la raison, chez le seul joueur concerné */
	UFUNCTION(Client, Reliable)
	void ClientRefus(const FString& Raison);

	/** T11 : le serveur a accepté un choix : chez ce joueur, il est enregistré sur son PC pour ce camp */
	UFUNCTION(Client, Reliable)
	void ClientAccepte(const FHotPointApparence& Choix, bool bPolice);

	/** La dernière raison de refus reçue (écran, tests) */
	const FString& GetDernierRefus() const { return DernierRefus; }

	DECLARE_MULTICAST_DELEGATE_OneParam(FSurApparence, const FHotPointApparence& /*Apparence*/);
	/** L'apparence a changé (sur chaque machine) */
	FSurApparence OnApparenceChangee;

	DECLARE_MULTICAST_DELEGATE_OneParam(FSurRefus, const FString& /*Raison*/);
	/** Le serveur a refusé un choix (chez le joueur concerné) */
	FSurRefus OnRefus;

	/** Reconstruit les pièces sur le personnage actuel du joueur (rien sur un serveur dédié) ; renvoie le nombre de pièces */
	int32 Reconstruire();

	/** L'écran de création de ce joueur, chez lui seulement (nul s'il n'a jamais été ouvert) */
	FHotPointEcranCreation* GetEcran() const { return Ecran.Get(); }

	/** Vrai quand le joueur local a déjà envoyé son profil ou ouvert l'écran (une fois par arrivée) */
	bool EstDemarre() const { return bDemarre; }

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type RaisonFin) override;
	virtual void TickComponent(float Delta, ELevelTick TypeTick, FActorComponentTickFunction* FonctionTick) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	UPROPERTY(ReplicatedUsing = OnRep_Apparence)
	FHotPointApparence Apparence;

	UPROPERTY(Replicated)
	bool bChoisie = false;

	/** Le dernier personnage habillé et son apparence (rien à refaire s'ils n'ont pas changé : sortie de voiture…) */
	TWeakObjectPtr<ACharacter> DernierPion;
	FHotPointApparence DerniereApparence;
	TOptional<FHotPointApparence> TenueService;
	/** T36 : les barrettes déjà posées : sur quel haut, quel grade */
	TWeakObjectPtr<USkeletalMeshComponent> HautGarni;
	int32 GradeGarni = 0;

	/** Serveur : le camp vu au dernier contrôle (un changement de camp remet une tenue permise) */
	EHotPointEquipe EquipeConnue = EHotPointEquipe::Aucune;

	FString DernierRefus;

	/** Chez le joueur local : profil envoyé ou écran ouvert (une fois) */
	bool bDemarre = false;

	TSharedPtr<FHotPointEcranCreation> Ecran;

	/** T36, chaque machine qui dessine : les barrettes suivent le grade et la tenue */
	void SuivreGrade();

	/** Le contrôleur du joueur de cet état, s'il est sur cette machine ; nul sinon */
	APlayerController* JoueurLocal() const;

	/** Chez le joueur local, une fois son personnage là : renvoie son profil enregistré, ou ouvre l'écran de création */
	void DemarrerSiBesoin();

	/** Ouvre l'écran de création en partant de cette apparence (avec un message, après un refus) */
	void OuvrirEcran(const FHotPointApparence& Depart, const FText& Message);

	UFUNCTION()
	void OnRep_Apparence();

	/** T11 : chez le joueur, au lobby ou avec le joueur du pack FPS : envoie son personnage enregistré (jamais d'écran qui s'ouvre
	 *  seul ; l'onglet PERSONNAGE du lobby sert à le changer), et de nouveau quand il change de camp (une tenue par camp) */
	void EnvoyerProfil(const APlayerController& PC);
	TOptional<EHotPointEquipe> EquipeEnvoyee;

	UFUNCTION()
	void QuandPionChange(APlayerState* Etat, APawn* NouveauPion, APawn* AncienPion);

	/** Le camp du joueur (Core) */
	EHotPointEquipe EquipeDuJoueur() const;

	/** Serveur : change l'apparence, reconstruit chez soi (hôte d'une partie à écouter), prévient */
	void ServeurDefinir(const FHotPointApparence& Nouvelle);

	/** Serveur : rend la tenue permise au camp actuel (après un changement de camp) */
	void ServeurAccorderAuCamp();
};
