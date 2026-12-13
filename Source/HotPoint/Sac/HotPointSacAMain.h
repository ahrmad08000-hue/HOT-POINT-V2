// Le sac à main d'un civil (S6, D-S6-9 ; GAME_DESIGN §6 « Les civils », deux façons choisies par le créateur le 06/11) :
//   - en douce, de dos : E maintenu 1,5 s ; le voleur prend son contenu, le sac reste au civil, qui ne s'aperçoit de rien
//     (acte VOL_CIVIL_DISCRET) ; si un autre civil regarde (étiquette HotPoint.Civil, 15 m, vue dégagée) : VOL_CIVIL_REMARQUE ;
//   - de face : E d'un coup, il l'arrache (VOL_CIVIL_ARRACHE, rend recherché) ; il le vide et le jette, ouvert, à ses pieds ;
//     le sac jeté reste 30 s (ce qui n'a pas tenu dans le sac du voleur y reste, à reprendre), puis disparaît (petit nuage).
// Contenu tiré par le serveur à l'équipement : 20 à 80 $ et un téléphone 1 fois sur 4 (Data/SacObjets.csv, ligne SAC_A_MAIN).
// Le civil et ses réactions (crier, fuir, appeler, riposter) sont à la session des civils (TM2) : elle reçoit le crime (`OnCrime`,
// Victime = le civil) et pose le sac sur ses civils par `Equiper` (note partagée S6-sacs-pour-pnj-civils.md).
// Modèles du pack YI_Luggage : SK_Handbag02 porté (place dans Data/Sac.csv, colonnes sac_main_*), SM_Handbag02_Open jeté ;
// sons CUE_HandbagOpen, CUE_Collision_Handbag, CUE_HandbagClosed ; nuage P_LuggagePoof_Mini.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Player/HotPointInteractif.h"
#include "HotPointSacAMain.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** L'état d'un sac à main */
UENUM()
enum class EHotPointEtatSacAMain : uint8
{
	Porte,      // porté par son civil, plein
	Vide,       // porté, vidé en douce
	Jete,       // arraché, vidé et jeté au sol
	Disparu     // le sac jeté a disparu
};

UCLASS()
class AHotPointSacAMain : public AActor, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointSacAMain();

	/** Serveur : donne un sac à main à ce civil, accroché à son corps (os et place : Data/Sac.csv) ; le contenu est tiré ici */
	static AHotPointSacAMain* Equiper(AActor* Civil, USkeletalMeshComponent* Corps);

	EHotPointEtatSacAMain GetEtat() const { return Etat; }
	AActor* GetPorteur() const { return Porteur; }

	/** Serveur : ce qu'il contient (essais) */
	int32 GetArgent() const { return Argent; }
	bool ATelephone() const { return bTelephone; }

	/** Le voleur est-il dans le dos du civil (vol en douce) ? Même question chez le joueur et au serveur */
	bool EstDeDos(const AActor* Voleur) const;

	//~ Begin IHotPointInteractif interface
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	//~ End IHotPointInteractif interface

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End AActor interface

private:
	/** Un autre civil voit-il le voleur ? */
	bool UnTemoinVoit(const AActor* Voleur) const;

	/** Serveur : arraché : vidé, jeté aux pieds du voleur */
	void Jeter(const AActor* Voleur);

	/** Serveur : le sac jeté disparaît */
	void Disparaitre();

	/** Serveur : le civil disparaît (recyclage de la foule) avec son sac encore sur lui : le sac disparaît aussi */
	UFUNCTION()
	void SurPorteurDetruit(AActor* Detruit);

	void AppliquerEtat();

	UFUNCTION()
	void OnRep_Etat();

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<UBoxComponent> Boite;

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<USkeletalMeshComponent> Porte;

	UPROPERTY(VisibleAnywhere, Category = "Sac")
	TObjectPtr<UStaticMeshComponent> AuSol;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> Porteur;

	UPROPERTY(ReplicatedUsing = OnRep_Etat)
	EHotPointEtatSacAMain Etat = EHotPointEtatSacAMain::Porte;

	/** Serveur : le contenu */
	int32 Argent = 0;
	bool bTelephone = false;

	int32 EtatApplique = -1;
	FTimerHandle Minuteur;
};
