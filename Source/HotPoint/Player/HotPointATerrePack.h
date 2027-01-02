// 02.6 à 02.8 (30/11 soir, session Développement) : le joueur de la base À TERRE, et ceux qui l'entourent (fiche
// TASKS/PRODUCTION-AAA/02_combat-arrestation.md, sections 02.6 à 02.9, arbre B3). Chiffres : Data/ATerre.csv (gestes, portées,
// abandon), Arrestation.csv (vitesses du ramper, déjà là), Sante.csv (relève 5 s, 50 de santé).
//
//   - 02.6 RAMPER : à terre, la vitesse du moteur (MaxWalkSpeed) est bornée par le serveur ET le joueur juste avant chaque pas
//     (ce composant tique après le personnage de la base et avant son mouvement) : 30 cm/s sur le ventre, 45 sur le dos, 0 pendant la
//     chute, le relevé, ou quand quelqu'un le tient. Le serveur refait chaque pas avec sa borne : un tricheur ne va pas plus vite.
//   - 02.7 RELEVER : le client DEMANDE seulement (E tenue sur un allié à terre : « je commence », « j'arrête ») ; le serveur juge
//     (VerifierReleve, règle pure), compte la durée, coupe (touche lâchée, sauveteur touché ou trop loin, cible morte) ; au bout : 50 de
//     santé. Pendant la relève, le blessé est tenu (il ne rampe plus) et le compteur ne s'arrête pas ; la mort attend la fin du geste.
//   - 02.8 ABANDONNER : X tenue 3 s ; le serveur juge (VerifierAbandon : voleur après 20 s et aucun policier debout à moins de 15 m ;
//     policier après 10 s ; pas tenu) et compte ; au bout : la mort tout de suite (cause « abandon »).
// Chez le joueur local : l'invite (bandeau « À TERRE — 2:13 », « E (maintenir) — Relever », « X (maintenir) — Abandonner ») et sa barre.

#pragma once

#include "CoreMinimal.h"
#include "UI/HotPointEcranCorps.h"
#include "Components/ActorComponent.h"
#include "Core/HotPointTypes.h"
#include "HotPointATerrePack.generated.h"

/** La ligne ATERRE de Data/ATerre.csv */
struct FHotPointLigneATerre
{
	float RelevePorteeCm = 200.f;
	float ReleveMargeReseauCm = 100.f;
	float ReleveConeDeg = 40.f;
	float AbandonMaintienS = 3.f;
	float AbandonApresVoleurS = 20.f;
	float AbandonApresPoliceS = 10.f;
	float AbandonForceProcheM = 15.f;
	/** Hors partie (le lanceur d'essai) : délai avant le retour après la mort, pour que tous voient le corps tomber */
	float RetourHorsPartieS = 5.f;
};

/** Ce que le serveur sait au moment de juger une relève (règle pure, pour les essais) */
struct FHotPointCasReleve
{
	EHotPointEquipe CampSauveur = EHotPointEquipe::Aucune;
	bool bSauveurATerre = false;
	bool bSauveurEnVoiture = false;
	bool bCible = false;
	EHotPointEquipe CampCible = EHotPointEquipe::Aucune;
	bool bCibleATerre = false;
	bool bCibleMorte = false;
	/** Un autre que ce sauveteur fait déjà un geste sur ce corps */
	bool bCibleTenueParUnAutre = false;
	/** Une cloison entre les deux */
	bool bMur = false;
	float DistanceCm = 0.f;
};

/** Ce que le serveur sait au moment de juger un abandon */
struct FHotPointCasAbandon
{
	EHotPointEquipe Camp = EHotPointEquipe::Aucune;
	bool bATerre = false;
	bool bMort = false;
	/** Un geste (relève) est en cours sur lui */
	bool bTenu = false;
	/** Temps passé à terre [s] */
	float DepuisS = 0.f;
	/** Le policier debout (joueur ou IA) le plus proche [m] ; très grand s'il n'y en a pas */
	float PolicierLePlusProcheM = 1e9f;
};

/** 02.12 à 02.14 (03/12) : la ligne MENOTTES de Data/Menottes.csv */
struct FHotPointLigneMenottes
{
	float MenottesS = 8.f;
	/** T31 : plaqué au sol (il n'est pas blessé) : plus court qu'à terre */
	float MenottesPlaqueS = 4.f;
	float FouilleS = 2.f;
	float PorteeCm = 200.f;
	float MargeReseauCm = 100.f;
	/** Le policier qui s'éloigne de plus de cette distance de l'endroit où il a commencé coupe ses menottes [cm] */
	float BougerMaxCm = 100.f;
	/** Menotté : délai avant l'arrestation confirmée [s] */
	float MenotteDelaiS = 30.f;
	float DelivranceS = 5.f;
	float DelivrancePorteeCm = 200.f;
	float DelivranceMargeCm = 30.f;
	float SeRendreApresS = 10.f;
	float SeRendreS = 3.f;
	/** 02.11 (04/12) : le plaquage du joueur du pack (E court d'un policier sur un voleur recherché debout) */
	float PlaquagePorteeCm = 150.f;
	float PlaquageMargeCm = 50.f;
	float PlaquageAuSolS = 10.f;
	float PlaquageProtectionS = 5.f;
};

/** Le geste qu'un joueur fait sur un autre corps (un seul à la fois, et un seul par corps) */
UENUM()
enum class EHotPointGesteSurCorps : uint8
{
	Aucun,
	/** 02.7 : un allié à terre */
	Relever,
	/** 02.12 : un policier sur un voleur recherché à terre */
	Menotter,
	/** 02.13 : un voleur sur un menotté */
	Delivrer,
	/** 02.11 : un policier sur un voleur recherché debout (E court, instantané : jamais un geste tenu) */
	Plaquer,
	/** T31 : un policier sur un menotté : ce que porte son sac, dit à toute la police */
	Fouiller
};

/** Ce que le serveur sait au moment de juger des menottes ou une délivrance (règle pure, pour les essais) */
struct FHotPointCasCorps
{
	EHotPointEquipe CampAgent = EHotPointEquipe::Aucune;
	/** À terre, mort ou menotté */
	bool bAgentNeutralise = false;
	bool bAgentEnVoiture = false;
	/** T36 : son grade de policier ouvre la fouille */
	bool bAgentPeutFouiller = true;
	bool bCible = false;
	EHotPointEquipe CampCible = EHotPointEquipe::Aucune;
	bool bCibleRecherchee = false;
	bool bCibleATerre = false;
	bool bCibleMorte = false;
	bool bCibleMenottee = false;
	/** Menotté par un policier (pas par les militaires) : il peut être délivré */
	bool bCibleLiberable = false;
	bool bCibleTenueParUnAutre = false;
	/** 02.11 : plaquée (au sol 10 s), protégée après un plaquage, en voiture */
	bool bCiblePlaquee = false;
	bool bCibleProtegee = false;
	bool bCibleEnVoiture = false;
	/** Une cloison entre les deux */
	bool bMur = false;
	float DistanceCm = 0.f;
};

/** Ce que le serveur sait au moment de juger « se rendre » */
struct FHotPointCasSeRendre
{
	bool bMenotte = false;
	bool bLiberable = false;
	/** Temps passé menotté [s] */
	float DepuisS = 0.f;
	/** Un voleur est en train de le délivrer */
	bool bTenu = false;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointATerrePack : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointATerrePack();

	static UHotPointATerrePack* De(const AActor* Acteur);
	static const FHotPointLigneATerre& Ligne();

	/** Les règles : vide si permis, sinon la raison du refus. `MargeCm` : tolérance de réseau (serveur) */
	static FString VerifierReleve(const FHotPointCasReleve& Cas, const FHotPointLigneATerre& L, float MargeCm);
	static FString VerifierAbandon(const FHotPointCasAbandon& Cas, const FHotPointLigneATerre& L);
	/** 02.12 à 02.14 : les menottes, la délivrance, se rendre (vide si permis) */
	static const FHotPointLigneMenottes& LigneMenottes();
	/** T13 : … avec la portée et la prise de ce policier */
	static FHotPointLigneMenottes LigneMenottesDe(const AActor* Policier);
	static FString VerifierMenottes(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm);
	static FString VerifierDelivrance(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm);
	static FString VerifierFouille(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm);
	static FString VerifierSeRendre(const FHotPointCasSeRendre& Cas, const FHotPointLigneMenottes& L);
	/** 02.11 : le plaquage (vide si permis) */
	static FString VerifierPlaquage(const FHotPointCasCorps& Cas, const FHotPointLigneMenottes& L, float MargeCm);
	static FHotPointCasCorps LireCasCorps(const AActor* Agent, const AActor* Cible);
	static FHotPointCasSeRendre LireCasSeRendre(const AActor* Menotte);
	/** À terre, mort ou menotté (plaqué) : ni tir, ni soin, ni voiture, ni geste sur un autre */
	static bool EstNeutralise(const AActor* Acteur);

	/** La borne de vitesse à terre [cm/s] : 0 figé (chute, relevé, tenu) ; sinon le dos ou le ventre (Arrestation.csv) */
	static float VitesseRamper(bool bFige, bool bSurLeDos, float VentreCmS, float DosCmS);

	/** Les cas lus sur les personnages (toute machine ; la distance du policier : serveur) */
	static FHotPointCasReleve LireCasReleve(const AActor* Sauveur, const AActor* Cible);
	static FHotPointCasAbandon LireCasAbandon(const AActor* Blesse);

	// ---- L'état (répliqué) ----

	/** Le corps sur lequel ce joueur fait un geste (relève, menottes, délivrance ; nul : aucun) */
	AActor* GetCibleReleve() const { return CibleReleve; }
	EHotPointGesteSurCorps GetTypeGeste() const { return CibleReleve ? TypeGeste : EHotPointGesteSurCorps::Aucun; }
	/** Avancement du geste en cours, 0 à 1 ; -1 sans geste */
	float GetAvancementReleve() const;
	bool EstEnTrainDeSeRendre() const { return bSeRendre; }
	float GetAvancementSeRendre() const;
	/** Serveur : la dernière arrestation confirmée de ce joueur venait de « se rendre » (cause de la vie perdue) */
	bool bDernierRendu = false;
	bool EstEnAbandon() const { return bAbandon; }
	float GetAvancementAbandon() const;

	// ---- Joueur local ----

	bool AUneCible() const { return CibleVisee.IsValid(); }
	FString Invite;
	/** 07.8 et 07.9 : la carte d'état du corps chez le joueur local (UI/HotPointEcranCorps.h) */
	FHotPointEcranCorps Ecran;
	float InviteAvancee = -1.f;

	UFUNCTION(Server, Reliable)
	void ServeurCommencerReleve(AActor* Cible);
	UFUNCTION(Server, Reliable)
	void ServeurArreterReleve();
	UFUNCTION(Server, Reliable)
	void ServeurCommencerMenottes(AActor* Cible);
	UFUNCTION(Server, Reliable)
	void ServeurCommencerDelivrance(AActor* Cible);
	UFUNCTION(Server, Reliable)
	void ServeurCommencerFouille(AActor* Cible);
	UFUNCTION(Server, Reliable)
	void ServeurCommencerSeRendre();
	UFUNCTION(Server, Reliable)
	void ServeurArreterSeRendre();
	/** 02.11 : E court sur un voleur recherché debout ; `HeureVue` : l'heure du serveur vue par le policier (place rembobinée) */
	UFUNCTION(Server, Reliable)
	void ServeurDemanderPlaquage(AActor* Cible, double HeureVue);
	UFUNCTION(Server, Reliable)
	void ServeurCommencerAbandon();
	UFUNCTION(Server, Reliable)
	void ServeurArreterAbandon();

	// ---- Serveur ----

	bool ServeurDemarrerReleve(AActor* Cible, FString* Raison = nullptr);
	/** Le geste sur un corps, quel qu'il soit (la relève passe par ici) */
	bool ServeurDemarrerGeste(AActor* Cible, EHotPointGesteSurCorps Type, FString* Raison = nullptr);
	bool ServeurDemarrerSeRendre(FString* Raison = nullptr);
	void ServeurCouperSeRendre(const TCHAR* Raison);
	void ServeurCouperReleve(const TCHAR* Raison);
	bool ServeurDemarrerAbandon(FString* Raison = nullptr);
	void ServeurCouperAbandon(const TCHAR* Raison);
	/** 02.11 : juge et plaque (serveur ; directement par les essais) */
	bool ServeurPlaquerCible(AActor* Cible, double HeureVue, FString* Raison = nullptr);
	/** Le temps passe (TickComponent chez le serveur ; directement par les essais) */
	void ServeurAvancer(float Dt);
	/** La borne de vitesse posée sur le mouvement (serveur et joueur ; directement par les essais) */
	void BornerVitesse();

	/** Essais du tricheur (HotPoint.ATerre.Triche) : la demande à envoyer telle quelle, sans vérification locale */
	TWeakObjectPtr<AActor> CibleTriche;
	EHotPointGesteSurCorps TypeTriche = EHotPointGesteSurCorps::Relever;
	bool bSeRendreTriche = false;
	bool bAbandonTriche = false;

	int32 NbRelevesReussies = 0;
	int32 NbRelevesRefusees = 0;
	int32 NbRelevesCoupees = 0;
	int32 NbAbandonsReussis = 0;
	int32 NbAbandonsRefuses = 0;
	int32 NbAbandonsCoupes = 0;
	int32 NbMenottesReussies = 0;
	int32 NbMenottesRefusees = 0;
	int32 NbMenottesCoupees = 0;
	int32 NbDelivrancesReussies = 0;
	int32 NbDelivrancesRefusees = 0;
	int32 NbDelivrancesCoupees = 0;
	int32 NbRendusReussis = 0;
	int32 NbRendusRefuses = 0;
	int32 NbPlaquagesReussis = 0;
	int32 NbPlaquagesRefuses = 0;

	// ---- Sondes des essais réseau (Python) ----

	/** L'invite affichée chez ce joueur local (vide : aucune) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString InviteDe(const AActor* Acteur);
	/** Le geste joué par le corps sur cette machine (0 aucun, 1 chute, 2 à terre, 3 rampe, 4 soin, 5 relever, 6 menotté, 7 mains, 8 mort) et son animation */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static FString GesteDe(const AActor* Acteur);
	/** Le corps laissé par sa mort existe sur cette machine */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static bool CorpsVisibleDe(const AActor* Acteur);
	/** Le nombre de pas ramenés à la borne sur cette machine (sondes) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static int32 PasBornesDe(const AActor* Acteur);
	/** Le personnage est caché sur cette machine (sondes : mort) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static bool CacheDe(const AActor* Acteur);
	/** L'état d'arrestation vu sur cette machine : 0 libre, 1 plaqué, 2 menotté, 3 confirmée (emmené) ; -1 sans composant */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static int32 ArrestationDe(const AActor* Acteur);
	/** La borne de vitesse posée sur ce personnage, ici [cm/s] (-1 : debout, pas de borne) */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Essais")
	static float BorneDe(const AActor* Acteur);

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	/**
	 * 02.6 : à la fin de chaque pas du moteur (serveur, joueur, et pas rejoués), le déplacement à plat est ramené à la borne : la base
	 * réécrit sa vitesse de marche entre deux pas (mesuré le 30/11 : 144 cm/s avec une borne posée à 30), le pas lui-même est donc borné.
	 * ACharacter::OnCharacterMovementUpdated (Engine/Classes/GameFramework/Character.h), diffusé par PerformMovement.
	 */
	UFUNCTION()
	void SurPas(float DeltaSeconds, FVector AnciennePlace, FVector AncienneVitesse);
	int32 NbPasBornes = 0;

	void TickLocal(float DeltaTime);
	double HeureServeur() const;
	float ProtectionDe() const;

	UPROPERTY(Replicated)
	TObjectPtr<AActor> CibleReleve;
	UPROPERTY(Replicated)
	double DebutReleveS = 0.0;
	/** T13 : la durée du geste en cours, fixée par le serveur */
	UPROPERTY(Replicated)
	float DureeGesteS = 0.f;
	UPROPERTY(Replicated)
	EHotPointGesteSurCorps TypeGeste = EHotPointGesteSurCorps::Aucun;
	UPROPERTY(Replicated)
	bool bSeRendre = false;
	UPROPERTY(Replicated)
	double DebutSeRendreS = 0.0;
	float EcouleSeRendre = 0.f;
	/** Serveur : où le policier a commencé ses menottes */
	FVector DepartGeste = FVector::ZeroVector;
	/** La durée du geste en cours [s] */
	float DureeGeste() const;
	float CalculerDureeGeste() const;
	UPROPERTY(Replicated)
	bool bAbandon = false;
	UPROPERTY(Replicated)
	double DebutAbandonS = 0.0;

	/** Serveur : temps comptés, protection du sauveteur au début (un coup coupe la relève) */
	float EcouleReleve = 0.f;
	float EcouleAbandon = 0.f;
	float ProtectionDebut = 0.f;

	/** La borne posée, et les vitesses de la base d'avant (rendues debout) */
	bool bBorne = false;
	float Borne = -1.f;
	float MarcheAvant = 0.f;
	float AccroupiAvant = 0.f;

	/** Joueur local */
	TWeakObjectPtr<AActor> CibleVisee;
	float ProchaineRecherche = 0.f;
	bool bReleveEnvoyee = false;
	bool bAbandonEnvoye = false;
	bool bSeRendreEnvoye = false;
	/** T133 : E en cellule (un appui = un envoi) et le clic déjà sonné */
	bool bCrochetE = false;
	double ClicCrochetSonne = 0.0;
	EHotPointGesteSurCorps TypeVise = EHotPointGesteSurCorps::Aucun;
	/** T36 : un menotté est là, mais son grade n'ouvre pas la fouille */
	bool bGradeManque = false;
};
