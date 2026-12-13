// Les soins (S5 blessés-menottes, 12/11 ; GAME_DESIGN §6 « Soins » ; fiche TASKS/T08a-arrestation.md, éléments B10 à B13) avec le pack
// First_Aid_Health_Kit (fourni par le créateur, intégré d'après les noms, sans essai du pack : règle du 11/11).
//
// Le joueur appuie sur H : le serveur choisit le soin du sac qui ne gaspille rien (le plus fort dont les points ne dépassent pas ce qui
// manque ; s'il manque moins qu'un pansement, un pansement) parmi PANSEMENT (+15 en 2 s), AUTOINJECTEUR (+35 en 3 s) et TROUSSE_SOINS
// (+60 en 8 s, immobile) : chiffres et modèles dans Data/Soins.csv. Le serveur chronomètre ; un coup reçu coupe le soin (GAME_DESIGN §6) ;
// H de nouveau l'arrête ; l'objet n'est retiré du sac (S6, UHotPointSac::ServeurRetirer) qu'à la fin réussie, comme dans *Apex Legends*.
// Pendant un petit soin, on marche (60 %), sans courir ni sauter ; la trousse se fait à genoux, devant la trousse ouverte posée au sol.
//
// Ce que voient tous les joueurs (répliqué : le soin en cours et son début, en heure du serveur) : l'objet du pack dans la main (bandage
// à gauche, auto-injecteur à droite), la trousse ouverte au sol ; aussi, pendant qu'il relève un allié : le bandage roulé (à la main) ou
// la seringue de la dose de relevage (l'injection). Ces objets ne se voient pas sur un serveur dédié.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Core/HotPointTypes.h"
#include "HotPointSoins.generated.h"

class UStaticMeshComponent;

/** Une ligne de Data/Soins.csv : un soin du sac, ou l'objet tenu pendant un geste pour un autre (RELEVER, DOSE_RELEVAGE) */
USTRUCT(BlueprintType)
struct FHotPointLigneSoin : public FTableRowBase
{
	GENERATED_BODY()

	/** Le nom affiché à l'écran pendant le soin */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	FString nom;

	/** Points de santé rendus à la fin (GAME_DESIGN §6) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float soin_pv = 0.f;

	/** Durée du soin [s] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float duree_s = 1.f;

	/** Vitesse de marche pendant le soin [% de la marche] ; 0 : immobile (la trousse) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float vitesse_pct = 60.f;

	/** Le modèle du pack First_Aid_Health_Kit (chemin d'objet) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	FString modele;

	/** Où il est tenu : hand_l, hand_r (os de Manny), ou sol (posé devant lui) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	FString accroche;

	/** Décalage dans la main (repère de l'os) ou devant lui (repère du personnage) [cm], et rotation [degrés] */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float dec_x = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float dec_y = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float dec_z = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float rot_tangage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float rot_lacet = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soins")
	float rot_roulis = 0.f;
};

DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurSoin, AActor* /*Qui*/, FName /*Soin*/, bool /*bReussi*/);

UCLASS(ClassGroup = (HotPoint))
class UHotPointSoins : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSoins();

	/** Les soins du sac, du plus petit au plus grand */
	static const TArray<FName>& SoinsDuSac();

	/** La ligne d'un soin ou d'un objet tenu ; faux si elle manque */
	static bool TrouverLigne(FName Nom, FHotPointLigneSoin& Sortie);

	/** Le numéro d'un soin du sac pour le mouvement (0 : aucun ; 1 à 3 : SoinsDuSac) et la vitesse de marche qu'il laisse (1 : normale ;
	 *  0 : immobile). Le numéro voyage dans chaque mouvement envoyé au serveur (deux drapeaux), comme la course (HotPointMouvement) */
	static uint8 IndexDe(FName Soin);
	static float FacteurVitesseIndex(uint8 Index);

	// ---- L'état (toutes les machines) ----

	/** Le soin décidé par le serveur (répliqué) */
	FName GetSoinEnCours() const { return SoinEnCours; }
	bool EstEnSoin() const { return !SoinEnCours.IsNone(); }
	/** Chez le joueur qui se soigne : le soin du serveur, sinon celui qu'il a prévu en appuyant sur H (pas encore confirmé) ; ailleurs, celui
	 *  du serveur. C'est lui que suit le mouvement (prédit) */
	FName GetSoinEffectif() const;
	uint8 GetIndexMouvement() const { return IndexDe(GetSoinEffectif()); }
	/** Avancement du soin, 0 à 1 ; -1 sans soin */
	float GetProgression() const;
	/** La trousse : à genoux, immobile, devant la trousse ouverte */
	bool EstAGenoux() const;
	/** L'objet tenu montré en ce moment (essais) */
	const UStaticMeshComponent* GetObjetTenu() const { return ObjetTenu; }

	// ---- Joueur local ----

	/** H : commence le meilleur soin, ou arrête celui en cours (demande au serveur) */
	void DemanderSoin();

	// ---- Serveur ----

	/** Le soin que le serveur choisirait maintenant (NAME_None : aucun possible) et pourquoi pas */
	FName ChoisirSoin(FString* Raison = nullptr) const;

	/** Commence le meilleur soin ; faux (écrit au journal) s'il n'y en a aucun de possible */
	bool ServeurCommencer();

	/** Arrête le soin en cours sans rien rendre (H, coup reçu, à terre, en voiture) */
	void ServeurArreter(FName Raison);

	/** Fin réussie ou coupée (S7 sons, mesures, essais) : serveur */
	FHotPointSurSoin OnSoin;

	// ---- 02.16 (30/11) : le joueur du pack (sans sac) ----

	/** Combien de ce soin il a : dans son sac (ancien personnage), sinon dans la réserve tenue par le serveur (joueur du pack) */
	int32 Combien(FName Soin) const;
	/** La réserve est utilisée (aucun sac sur ce personnage) */
	bool UtiliseReserve() const;
	/** Serveur : remplit la réserve d'après Data/SoinsDepart.csv pour ce camp (à chaque apparition du joueur du pack) */
	void ServeurRemplirReserve(EHotPointEquipe Camp);
	/** Serveur (essais) : pose une réserve précise */
	void ServeurDefinirReserve(int32 Pansements, int32 Autoinjecteurs, int32 Trousses);

	/** Chez le joueur local du pack : la ligne à afficher (vide : rien) et l'avancée du soin (négative : pas de barre) */
	FString Invite;
	float InviteAvancee = -1.f;

	/** Essais réseau sans clavier (HotPoint.Soins.H) : H comptée à la prochaine image chez le joueur local du pack */
	bool bHSimulee = false;

	/** Sonde des essais réseau : « soin ; réserve p,a,t ; avancée » de ce personnage */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString EtatSoinsDe(const AActor* Acteur);

	/** Soins réussis et refusés depuis le début (essais) */
	int32 GetNbReussis() const { return NbReussis; }
	int32 GetNbRefus() const { return NbRefus; }

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	UFUNCTION(Server, Reliable)
	void ServeurDemanderSoin(bool bArreter);

	/** Le serveur a refusé le soin : le joueur oublie celui qu'il avait prévu (sinon il marcherait lentement pour rien jusqu'au délai) */
	UFUNCTION(Client, Reliable)
	void ClientSoinRefuse();

	/** Chez le joueur : le soin prévu en appuyant sur H, en attendant celui du serveur ; oublié à sa confirmation, à un refus ou après 1 s */
	FName SoinPrevu;
	double PrevuDepuisS = 0.0;

	/** Un tir accepté par le serveur (canal Core, crime « Tir ») : si c'est le nôtre, le soin est coupé (demande de S8) */
	void SurCrime(const struct FHotPointCrime& Crime);
	FDelegateHandle HCrime;

	bool EstServeur() const;
	double HeureServeur() const;
	float Sante() const;

	/** Montre l'objet du pack voulu maintenant (soin, ou geste pour un autre) : machine qui affiche */
	void MontrerObjet();

	/** 02.16 : ce qui empêche ce personnage de se soigner (vide : rien) ; ancien personnage ou joueur du pack */
	FString Empechement() const;
	/** 02.16 : le joueur du pack : H, invite, immobile pendant la trousse (chaque machine) */
	void TickJoueurDuPack();
	bool bImmobilise = false;

	/** 02.16 : la réserve de soins du joueur du pack (PANSEMENT, AUTOINJECTEUR, TROUSSE_SOINS), tenue par le serveur, envoyée à son joueur */
	UPROPERTY(Replicated)
	TArray<uint8> Reserve;

	UPROPERTY(Replicated)
	FName SoinEnCours;

	UPROPERTY(Replicated)
	double DebutS = 0.0;

	UPROPERTY(Replicated)
	float DureeS = 0.f;

	/** Serveur : la santé au début (un coup reçu coupe le soin) */
	float SanteDebut = 0.f;
	int32 NbReussis = 0;
	int32 NbRefus = 0;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ObjetTenu;

	FName ObjetMontre;
};
