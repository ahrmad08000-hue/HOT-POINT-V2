// Le joueur à pied d'une base extérieure (aujourd'hui le pack RPG_Engine, fiche TASKS/TJ1-joueur-rpg-engine.md) : ce que NOTRE jeu
// lui ajoute, sans dépendre de son code (session Joueur, 14/11, essai du créateur noté 12/20, GAME_DESIGN.md §18).
//   - UHotPointEnduranceJoueur : l'endurance, règle de jeu (Data/Arrestation.csv, calcul de Prison/HotPointEndurance). LE SERVEUR DÉCIDE :
//     il regarde ce que fait vraiment le personnage (vitesse, saut, montage d'écart ou de grimper) et tient la réserve ; le joueur ne
//     reçoit que le résultat. Modèle : Payday 2 (étude TASKS/JEU-arrestation.md §3), comme pour notre personnage de base.
//   - UHotPointPackJoueur::PeutCourir : la question que la base pose avant de laisser courir (branchée dans son « CanSprint »).
//   - UHotPointChampDeVision : le champ de vision choisi par le joueur (70° à 110°, 90° par défaut), appliqué par un modificateur de
//     caméra (Engine/Classes/Camera/CameraModifier.h) : il MULTIPLIE le champ de la base, donc le zoom de visée de l'arme s'ajoute.
//   - UHotPointTirPack : le tir de la base DÉCIDÉ PAR LE SERVEUR (15/11) : le joueur annonce « j'ai tiré, d'ici, dans cette direction,
//     à tel instant » ; le serveur vérifie (arme en main, cadence, regard, murs) et applique les dégâts de Data/Armes.csv.
//   - UHotPointJoueurPackSysteme : pose tout cela sur le pion de la base quand il apparaît, et tient notre interface de jeu à jour.
// Le jour où la base change, seule la reconnaissance du pion (EstPionDeLaBase) et l'adaptateur de l'interface sont à réécrire.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Components/ActorComponent.h"
#include "Core/HotPointTypes.h"
#include "Data/HotPointLignesJeu.h"
#include "Engine/NetSerialization.h"
#include "InputModifiers.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Prison/HotPointEndurance.h"
#include "Partie/HotPointPartieTypes.h"
#include "Prison/HotPointLigneArrestation.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointJoueurPack.generated.h"

class UAnimMontage;
class AHotPointSiege;
class AHotPointVoiture;
class UMaterialInstanceDynamic;
class UHotPointEvenements;
class UEnhancedPlayerInput;
class UAnimSequenceBase;
class UInputAction;
class APlayerController;

/** Les réglages du joueur tenus par notre jeu (GameUserSettings.ini, section [HotPoint.Reglages]) */
namespace HotPointReglages
{
	inline constexpr float ChampMin = 70.f;
	inline constexpr float ChampMax = 110.f;
	inline constexpr float ChampDefaut = 90.f;

	/** Le champ de vision choisi par le joueur [degrés] */
	float ChampDeVision();
	void SetChampDeVision(float Degres);
	/** La vue du joueur à pied : vrai = 1re personne, faux = 3e personne (3e essai du créateur, 14/11) */
	bool VuePremierePersonne();
	void SetVuePremierePersonne(bool bPremiere);
	/**
	 * La sensibilité de la souris [0,1 à 3 ; 1 par défaut] et l'inversion de la vue verticale. Rangées ici depuis le 15/11 : elles
	 * étaient chez Narrative Pro, dont le joueur n'est plus en jeu, et ne faisaient plus rien (mesuré : même angle à 1 et à 2).
	 */
	inline constexpr float SensibiliteMin = 0.1f;
	inline constexpr float SensibiliteMax = 3.f;
	float Sensibilite();
	void SetSensibilite(float Valeur);
	bool InverserVertical();
	void SetInverserVertical(bool bInverser);
	/**
	 * 07.3 (06/12) : la marge d'écran [0 à 5 % de chaque côté ; 0 par défaut : blocs collés aux bords, consigne du créateur du 14/11]
	 * pour les télévisions qui rognent l'image, et la taille de l'interface [75 à 125 % ; 100 par défaut] (fiche 07, B10 et (f)).
	 */
	inline constexpr float MargeMax = 5.f;
	inline constexpr float TailleMin = 75.f;
	inline constexpr float TailleMax = 125.f;
	float MargeEcran();
	void SetMargeEcran(float Pourcent);
	float TailleInterface();
	void SetTailleInterface(float Pourcent);
	/**
	 * Le volume général [0 à 1 ; 1 par défaut], appliqué au volume principal de l'appareil audio (tous les sons du jeu). Rangé ici depuis
	 * le 15/11 : chez Narrative Pro il n'agissait pas sur les sons du joueur de la base (mesuré : même niveau à 100 % et à 20 %).
	 * Pas de volume « effets » : 1 215 des 1 364 sons du joueur et du jeu n'ont aucune famille de son, un tel réglage ne réglerait rien.
	 */
	/**
	 * Vrai dès que le joueur a choisi un mode de fenêtre ou une résolution dans le menu : Tools\Jouer.bat cesse alors d'imposer sa
	 * fenêtre d'essai (1600 x 900) et laisse les réglages d'affichage décider.
	 */
	bool FenetreChoisie();
	void SetFenetreChoisie(bool bChoisie);
	float VolumeGeneral();
	void SetVolumeGeneral(float Valeur);
	void AppliquerVolume(const UWorld* Monde);
	void Enregistrer();
}

/** L'endurance d'un joueur à pied : calculée par le serveur d'après ses mouvements réels, envoyée à son seul propriétaire */
UCLASS()
class UHotPointEnduranceJoueur : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointEnduranceJoueur();

	static UHotPointEnduranceJoueur* De(const AActor* Acteur);

	float GetEndurance() const { return Endurance; }
	float GetReserve() const { return Reserve; }
	/** Vrai depuis que la réserve est tombée à zéro, jusqu'à ce qu'elle repasse le seuil de reprise : on ne peut que marcher */
	bool EstEpuise() const { return bEpuise; }
	bool PeutCourir() const { return !bEpuise && Endurance > 0.f; }
	/** Serveur : le prix d'un franchissement (Data/Arrestation.csv, endurance_grimper) */
	void ServeurPayerFranchissement();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "HotPoint|Joueur", meta = (AllowPrivateAccess = "true"))
	float Endurance = 50.f;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "HotPoint|Joueur", meta = (AllowPrivateAccess = "true"))
	float Reserve = 50.f;

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "HotPoint|Joueur", meta = (AllowPrivateAccess = "true"))
	bool bEpuise = false;

	FHotPointEtatEndurance Etat;
	FHotPointLigneArrestation Ligne;
	bool bLigneLue = false;
	bool bEnLAir = false;
	TWeakObjectPtr<const UAnimMontage> DernierMontage;
};

/**
 * Le contrôle de cadence du serveur pour les tirs annoncés (sans monde, pour les essais). Le réseau regroupe les envois : deux tirs
 * partis à 0,1 s d'écart peuvent arriver dans la même image du serveur (mesuré le 15/11 : 2 tirs honnêtes sur 33 arrivés ensemble).
 * On compte donc en « jetons » : l'arme en regagne `CadenceParS` par seconde (plus la marge), en garde `Groupe` au plus, chaque tir
 * en coûte un. Sur la durée personne ne dépasse la cadence de l'arme ; quelques tirs groupés passent.
 */
struct FHotPointCadenceTirPack
{
	double Jetons = -1.0;
	double Dernier = 0.0;

	/**
	 * La taille du seau (règle du chef, 16/11) : la tolérance se compte en TEMPS, pas en tirs : « le serveur pardonne une demi-seconde
	 * de réseau, pour les balles comme pour les positions » (le plafond de notre compensation du retard). Le seau contient donc le plus
	 * grand de `GroupeTirs` (3 : les armes lentes ne bougent pas) et de l'arrondi supérieur de `GroupeS` x cadence de l'arme (fusil à
	 * 9 par seconde, 0,5 s : 5). `GroupeS` à 0 : le contrôle d'avant.
	 */
	static float Capacite(float GroupeTirs, float GroupeS, float CadenceParS)
	{
		return FMath::Max(FMath::Max(1.f, GroupeTirs), FMath::CeilToFloat(FMath::Max(0.f, GroupeS) * FMath::Max(0.f, CadenceParS) - 0.001f));
	}

	/** Un tir arrive à `MaintenantS` (heure du serveur) : passe-t-il ? `MargePart` : 0,25 = cadence de l'arme + 25 %. */
	bool Accepter(double MaintenantS, float CadenceParS, float MargePart, float Groupe = 3.f)
	{
		if (CadenceParS <= 0.f)
		{
			return true;
		}
		const double Plein = FMath::Max(1.0, static_cast<double>(Groupe));
		const double Regain = FMath::Max(0.0, MaintenantS - Dernier) * CadenceParS * (1.0 + FMath::Max(0.f, MargePart));
		Jetons = Jetons < 0.0 ? Plein : FMath::Min(Plein, Jetons + Regain);
		Dernier = MaintenantS;
		if (Jetons < 1.0)
		{
			return false;
		}
		Jetons -= 1.0;
		return true;
	}
};

/**
 * Où était un personnage il y a un instant, selon le serveur (sans monde, pour les essais). Le joueur qui tire voit les autres EN
 * RETARD (le temps que leur position lui arrive) et son tir met encore du temps à arriver : le serveur remonte donc la cible à
 * l'endroit où elle était il y a « retard aller-retour du tireur » (plafonné). Modèle : Counter-Strike (Source : sv_maxunlag), repris
 * par nos armes (Weapons/HotPointArmes, Data/Tir.csv).
 */
struct FHotPointHistoriquePositions
{
	struct FNote
	{
		double Temps = 0.0;
		FVector Position = FVector::ZeroVector;
	};
	TArray<FNote> Notes;

	/** Note la position à cet instant et oublie ce qui est plus vieux que `GardeS` */
	void Noter(double MaintenantS, const FVector& Position, double GardeS)
	{
		Notes.Add({ MaintenantS, Position });
		int32 Perimes = 0;
		while (Perimes + 1 < Notes.Num() && Notes[Perimes + 1].Temps < MaintenantS - GardeS)
		{
			++Perimes;
		}
		if (Perimes > 0)
		{
			Notes.RemoveAt(0, Perimes, EAllowShrinking::No);
		}
	}

	/** La position à l'instant `TempsS` (entre deux notes : au prorata) ; `Actuelle` si l'historique ne couvre pas la fin */
	FVector PositionA(double TempsS, const FVector& Actuelle) const
	{
		if (Notes.Num() == 0 || TempsS >= Notes.Last().Temps)
		{
			return Actuelle;
		}
		if (TempsS <= Notes[0].Temps)
		{
			return Notes[0].Position;
		}
		for (int32 I = 1; I < Notes.Num(); ++I)
		{
			if (TempsS <= Notes[I].Temps)
			{
				const double Duree = Notes[I].Temps - Notes[I - 1].Temps;
				return FMath::Lerp(Notes[I - 1].Position, Notes[I].Position, Duree > UE_DOUBLE_SMALL_NUMBER ? (TempsS - Notes[I - 1].Temps) / Duree : 1.0);
			}
		}
		return Actuelle;
	}

	/** De combien le serveur remonte les cibles pour ce tireur : son retard aller-retour, plus le délai d'affichage, plafonné */
	static double Recul(double RetardAllerRetourS, double DelaiVueS, double PlafondS)
	{
		return FMath::Clamp(RetardAllerRetourS + DelaiVueS, 0.0, FMath::Max(0.0, PlafondS));
	}
};

/**
 * Le chargeur d'une arme de la base TEL QUE LE SERVEUR LE COMPTE (sans monde, pour les essais). La base, elle, tient ses munitions
 * chez le joueur. Le serveur part d'un chargeur plein, retire une balle par tir accepté, refuse un tir chargeur vide, et ne le
 * remplit qu'après une recharge qu'il a VUE durer au moins le temps de la table (moins une tolérance).
 */
struct FHotPointChargeurTirPack
{
	int32 Balles = -1;              // -1 : pas encore servi (plein au premier tir)
	bool bEnRecharge = false;
	double DebutRecharge = 0.0;

	/** Un tir : vrai s'il reste une balle (elle est retirée) */
	bool Tirer(int32 Capacite)
	{
		if (Balles < 0)
		{
			Balles = Capacite;
		}
		if (Balles <= 0)
		{
			return false;
		}
		--Balles;
		return true;
	}

	void CommencerRecharge(double MaintenantS)
	{
		bEnRecharge = true;
		DebutRecharge = MaintenantS;
	}

	/** La recharge est-elle allée au bout ? (temps de la table moins la tolérance). Si oui le chargeur est plein et la recharge finie. */
	bool TerminerSiAssezLongue(double MaintenantS, float DureeTableS, float TolerancePart, int32 Capacite)
	{
		if (!bEnRecharge || MaintenantS - DebutRecharge < DureeTableS * (1.0 - FMath::Clamp(TolerancePart, 0.f, 0.9f)))
		{
			return false;
		}
		bEnRecharge = false;
		Balles = Capacite;
		return true;
	}

	/** La recharge s'arrête (geste fini, ou coupé par un changement d'arme) : le chargeur n'est rempli que si elle a assez duré */
	bool FinirRecharge(double MaintenantS, float DureeTableS, float TolerancePart, int32 Capacite)
	{
		const bool bPlein = TerminerSiAssezLongue(MaintenantS, DureeTableS, TolerancePart, Capacite);
		bEnRecharge = false;
		return bPlein;
	}

	/**
	 * L'état de recharge de la base retombe chez le serveur. Arme changée : la recharge est coupée (FinirRecharge : le chargeur n'est
	 * rempli que si elle a assez duré). MÊME arme encore en main et pas assez duré : le serveur ne conclut pas (mesuré le 16/11 : la
	 * base traite parfois deux fois une demande de recharge, son état retombe chez le serveur au bout de 0,03 à 0,17 s alors que le
	 * joueur recharge bel et bien) : la recharge reste « en cours » depuis son début, et le tir suivant la juge sur le temps écoulé
	 * (TerminerSiAssezLongue). Aucun tir honnête n'est perdu, et personne ne tire plus tôt qu'après une recharge complète.
	 * Rend vrai si le chargeur est rempli maintenant.
	 */
	bool EtatDeRechargeRetombe(double MaintenantS, float DureeTableS, float TolerancePart, int32 Capacite, bool bMemeArmeEnMain)
	{
		if (TerminerSiAssezLongue(MaintenantS, DureeTableS, TolerancePart, Capacite))
		{
			return true;
		}
		if (!bMemeArmeEnMain)
		{
			bEnRecharge = false;
		}
		return false;
	}

	/**
	 * Un tir arrive alors qu'une recharge « gardée en cours » n'a pas assez duré et que l'état de recharge n'est plus vu : s'il reste
	 * des balles d'avant la recharge, c'est que le joueur l'a abandonnée (il tire avec ce qui lui restait) : la recharge est oubliée et
	 * le tir peut partir. Chargeur vide : il faut attendre la fin de la recharge. Rend vrai si le tir peut être jugé.
	 */
	bool AbandonnerRechargeSiBalles()
	{
		if (bEnRecharge && Balles > 0)
		{
			bEnRecharge = false;
			return true;
		}
		return false;
	}
};

/**
 * Le tir du joueur de la base, DÉCIDÉ PAR LE SERVEUR (décision du 14/11, fiche TJ1 « qui décide des tirs » ; modèle : Fortnite, Warzone).
 * La base, elle, laissait le joueur annoncer lui-même ses dégâts. Ici :
 *   - le joueur n'envoie que : d'où part le tir et dans quelle direction ;
 *   - le serveur vérifie : tireur vivant, arme à feu en main CHEZ LUI (ligne de Data/Armes.csv), cadence de cette arme (à l'heure
 *     du serveur, tirs groupés par le réseau tolérés), direction proche du regard qu'il connaît, œil proche de la tête ;
 *   - il refait le tracé avec les règles de nos armes (Weapons/HotPointArmes.cpp, ServeurTirer) : la balle part de la tête, la caméra
 *     ne donne que la direction, le premier mur l'arrête (canal « Visibility »), les personnages sont touchés sur leur capsule ;
 *   - il applique les dégâts de Data/Armes.csv (avec la baisse selon la distance) : à notre santé si la cible en a une, sinon à la vie
 *     de la base par SA fonction de dégâts (armure, réaction au coup, mort : inchangées) ; une voiture ou une vitre reçoit la balle.
 *   - il tient SON compte du chargeur (FHotPointChargeurTirPack : taille et temps de recharge de Data/Armes.csv) : tir refusé chargeur
 *     vide ou pendant la recharge.
 *   - il remonte les cibles à l'endroit où le tireur les voyait (FHotPointHistoriquePositions : le retard aller-retour du tireur,
 *     mesuré par le moteur chez le serveur, plafonné par Data/Tir.csv) : le joueur ne donne aucun instant.
 * Pas encore : la réserve de munitions (l'inventaire de la base est tenu chez le
 * joueur), la dispersion (la direction annoncée est celle du joueur). Le composant est posé par le serveur sur chaque joueur de la base et répliqué.
 */
UCLASS(ClassGroup = (HotPoint))
class UHotPointTirPack : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointTirPack();

	static UHotPointTirPack* De(const AActor* Acteur);

	/** Chez le tireur : sa recharge commence (chez le serveur : notée tout de suite) */
	void AnnoncerRecharge(FName Arme);

	/** Chez le tireur : annonce le tir au serveur (chez le serveur : le traite tout de suite) */
	void Annoncer(const FVector& Depart, const FVector& Direction);

	/** Serveur seulement : vérifie le tir annoncé, le retrace et applique les dégâts. Rend vrai si le tir est accepté (touché ou non). */
	bool ServeurTirer(const FVector& DepartAnnonce, const FVector& DirectionAnnoncee, bool bDuModele = false, bool bPlombSuivant = false, double AttenteFileS = 0.0, FName ArmeValidee = NAME_None);
	/** Serveur : un tir refait par le modèle d'arme (UHotPointTirModele::OnTirServeur) : une direction par plomb. Le modèle a déjà borné
	 *  la visée (5°) : pas de contrôle à 30° ; la cadence et la balle ne sont comptées qu'une fois par tir */
	void ServeurTirerDuModele(const FVector& Oeil, const struct FHotPointResultatTir& Resultat);
	int32 GetNbTirsDuModele() const { return NbTirsDuModele; }

	/** Les dégâts d'une balle de cette arme à cette distance (Data/Armes.csv : baisse après `degats_baisse_apres_m`, jusqu'à la portée) */
	static float DegatsSelonDistance(const FHotPointLigneArme& Ligne, double DistanceM);

	int32 GetNbAnnonces() const { return NbAnnonces; }
	int32 GetNbTirs() const { return NbTirs; }
	int32 GetNbRefus() const { return NbRefus; }
	int32 GetNbTouches() const { return NbTouches; }

	/** Chez le tireur : les marques de touche confirmées par le serveur (02.17, 02/12) ; l'interface compare le nombre à l'image d'avant */
	int32 GetNbMarques() const { return NbMarques; }
	bool DerniereMarqueTete() const { return bDerniereMarqueTete; }
	/** La dernière marque est une mise à terre (le serveur a vu la santé passer à terre sur cette balle) */
	bool DerniereMarqueATerre() const { return bDerniereMarqueATerre; }
	/** Chez le joueur touché : balles reçues (confirmées par le serveur) et d'où venait la dernière */
	int32 GetNbCoupsRecus() const { return NbCoupsRecus; }
	FVector GetOrigineDernierCoup() const { return OrigineDernierCoup; }

	/** Serveur : où était ce joueur à cet instant (heure du serveur) */
	FVector PositionA(double TempsS) const;

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UFUNCTION(Server, Reliable)
	void ServeurAnnoncerTir(FVector_NetQuantize Depart, FVector_NetQuantizeNormal Direction);

	/** La recharge de cette arme commence chez le joueur (appel fiable) : le serveur la date ; le tir suivant la juge sur le temps écoulé */
	UFUNCTION(Server, Reliable)
	void ServeurRechargeAnnoncee(FName Arme);

	/** Serveur -> tireur : sa balle a touché quelqu'un (bTete : jugée à la tête par le serveur). Non fiable : une marque perdue ne coûte rien */
	UFUNCTION(Client, Unreliable)
	void ClientMarqueTouche(bool bTete, bool bATerre);

	/** Serveur -> le joueur TOUCHÉ : d'où venait la balle (l'œil du tireur), pour l'arc rouge et le sursaut de la vue (fiche 02 (m)).
	 *  Il n'apprend que la direction d'un tireur qui vient de le blesser (comme Call of Duty). Non fiable : une perte ne coûte rien */
	UFUNCTION(Client, Unreliable)
	void ClientTouchePar(FVector_NetQuantize Origine, uint8 ForceCoup);

private:
	FHotPointCadenceTirPack Cadence;
	FName DerniereArme;
	/** Le chargeur de chaque arme selon le serveur (clé : la ligne de Data/Armes.csv) et la recharge qu'il est en train de voir */
	TMap<FName, FHotPointChargeurTirPack> Chargeurs;
	FName ArmeEnRecharge;
	/** Les positions récentes de ce joueur (serveur), pour remonter une cible à l'instant vu par un tireur */
	FHotPointHistoriquePositions Historique;
	int32 NbAnnonces = 0;
	int32 NbTirs = 0;
	int32 NbRefus = 0;
	int32 NbTouches = 0;
	int32 NbTirsDuModele = 0;
	int32 NbMarques = 0;
	bool bDerniereMarqueTete = false;
	bool bDerniereMarqueATerre = false;
	int32 NbCoupsRecus = 0;
	FVector OrigineDernierCoup = FVector::ZeroVector;
	/** Où la dernière balle jugée s'est arrêtée (journal de preuve du modèle d'arme) */
	FVector DernierImpact = FVector::ZeroVector;
};

/**
 * La règle du double saut (créateur, 15/11) : « lors du double saut il ne peut pas tirer au moment même où le double saut se fait,
 * mais il peut tirer dès que le double saut est fini, même s'il est en l'air ». Dans la base, l'état « double saut » dure jusqu'à
 * l'atterrissage (1,32 s mesuré) alors que l'impulsion ne dure qu'une image : on ne bloque donc le tir que pendant une courte durée
 * à partir du début de l'état. Sans la base, pour les essais.
 */
struct FHotPointBlocageDoubleSaut
{
	bool bEtatAvant = false;
	double Fin = -1.0;

	/** Vrai seulement à l'image où le blocage vient de finir : c'est là qu'un tir maintenu (arme automatique) repart tout seul */
	bool bVientDeFinir = false;
	bool bBloqueAvant = false;

	/** À appeler à chaque image : `bDoubleSaut` = l'état de la base est actif. Rend vrai tant que le tir est bloqué. */
	bool Avancer(bool bDoubleSaut, double MaintenantS, double DureeS)
	{
		if (bDoubleSaut && !bEtatAvant)
		{
			Fin = MaintenantS + DureeS;
		}
		bEtatAvant = bDoubleSaut;
		const bool bBloque = MaintenantS < Fin;
		bVientDeFinir = bBloqueAvant && !bBloque;
		bBloqueAvant = bBloque;
		return bBloque;
	}
};

/**
 * Une seule vie pour le joueur de la base : la NÔTRE (UHotPointSante, décidée par le serveur). La vie de la base la suit, pour que
 * ses réactions et sa mort jouent encore. Règle pure (essais), appliquée à chaque image du serveur :
 *   - notre santé a baissé (nos armes, la police IA) : la base reçoit l'écart par SA fonction de dégâts (réaction, mort) ;
 *   - la vie de la base a baissé seule (une de ses grenades, une chute) : notre santé perd l'écart ;
 *   - les deux ont baissé (un tir appliqué des deux côtés) : la plus basse fait foi, rien n'est compté deux fois ;
 *   - notre santé est remontée (soin, remise debout) : la base suit ;
 *   - la vie de la base est remontée seule (sa régénération, qu'aucune règle du jeu ne prévoit) : elle est remise sur la nôtre.
 */
struct FHotPointVieCommune
{
	struct FAccord
	{
		/** La vie commune après accord */
		float Vie = 0.f;
		/** Points à retirer à notre santé (la base a été blessée par ses propres moyens) */
		float DegatsANous = 0.f;
		/** Points à donner à la base par sa fonction de dégâts (notre santé a baissé) ; sa vie est ensuite posée sur `Vie` si elle diffère */
		float DegatsALaBase = 0.f;
	};

	/** La vie commune au dernier accord ; négatif : pas encore d'accord */
	float DernierAccord = -1.f;

	FAccord Accorder(float Notre, float Base)
	{
		FAccord A;
		if (DernierAccord < 0.f)
		{
			A.Vie = Notre;
		}
		else if (Notre < DernierAccord - 0.01f)
		{
			A.Vie = FMath::Max(0.f, FMath::Min(Notre, Base));
			A.DegatsALaBase = FMath::Max(0.f, Base - A.Vie);
		}
		else
		{
			A.Vie = FMath::Max(0.f, Notre - FMath::Max(0.f, DernierAccord - Base));
		}
		A.DegatsANous = FMath::Max(0.f, Notre - A.Vie);
		DernierAccord = A.Vie;
		return A;
	}

	/** 02.2 (30/11) : les points donnés à la base par SA fonction de dégâts ne la tuent jamais (sa mort, son écran « RESPAWN », sont
	 *  coupés : la mort est la nôtre, au bout de l'agonie) : au plus sa vie moins 1 */
	static float DegatsSansTuer(float Degats, float VieBase)
	{
		return FMath::Clamp(Degats, 0.f, FMath::Max(0.f, VieBase - 1.f));
	}
};

/**
 * Une touche à tenir (« E (maintenir) — Voler la voiture ») : règle pure (essais). Rend vrai UNE fois, quand la touche a été tenue
 * `Duree` secondes sans être relâchée (tout de suite si la durée est nulle) ; il faut la relâcher avant qu'elle compte à nouveau.
 */
struct FHotPointMaintienTouche
{
	float Tenu = 0.f;
	bool bFait = false;

	bool Avancer(bool bTouche, float Dt, float Duree)
	{
		if (!bTouche)
		{
			Tenu = 0.f;
			bFait = false;
			return false;
		}
		if (bFait)
		{
			return false;
		}
		Tenu += Dt;
		if (Tenu >= Duree)
		{
			bFait = true;
			return true;
		}
		return false;
	}

	/** De 0 à 1 : où en est le maintien (1 si la durée est nulle) */
	float Avancee(float Duree) const { return Duree > 0.f ? FMath::Clamp(Tenu / Duree, 0.f, 1.f) : 1.f; }
};

/**
 * Le joueur de la base au volant d'une de NOS voitures (AHotPointVoiture, conduite du plugin DriftVehicleKit : aucun de ses réglages
 * n'est touché, ni son code). Même méthode que notre personnage (AHotPointPersonnage::MonterDans / QuitterVoiture) : le serveur cache
 * le joueur, l'attache à la voiture et donne la voiture à son contrôleur ; à la descente il le repose à côté et lui rend son
 * personnage. Le joueur demande (touche E : tenue `duree_vol_voiture_s` pour une voiture garée, un appui sinon ; E au volant :
 * descendre), le serveur décide. Chiffres : Data/Joueur.csv (distance, durée du vol, vitesse de sortie normale, saut).
 */
UCLASS(ClassGroup = (HotPoint))
class UHotPointConduitePack : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointConduitePack();

	static UHotPointConduitePack* De(const AActor* Acteur);

	/** La voiture conduite ; nulle à pied. Répliquée */
	AHotPointVoiture* GetVoiture() const { return Voiture; }

	/** Serveur : fait monter ce joueur au volant de `V` ; faux si c'est refusé (`Raison` dit pourquoi) */
	bool Monter(AHotPointVoiture* V, FString* Raison = nullptr);

	// ---- T81 : passager, à l'arrière d'un véhicule que conduit le serveur (fourgon du passeur) ----

	/** Serveur : l'assoit à l'arrière ; l'appelant a vérifié qu'il en a le droit */
	bool MonterPassager(AHotPointVoiture* V);
	bool EstPassager() const { return bPassager; }
	/** Serveur : il est sorti de la partie à bord ; son personnage lui revient, toujours caché dans le véhicule qui s'éloigne */
	void FinirCache();

	/** Serveur : le fait descendre : posé à côté (côté conducteur d'abord), son personnage rendu ; au-dessus de la vitesse de la table, il saute */
	void Descendre();

	/** Ce joueur peut-il monter dans cette voiture ? (libre, à portée) ; `MargeCm` : tolérance de réseau du serveur */
	bool PeutMonter(const AHotPointVoiture* V, float MargeCm, FString* Raison = nullptr) const;

	UFUNCTION(Server, Reliable)
	void ServeurMonter(AHotPointVoiture* V);

	/** 08.35 (04/12, N4) : règle pure du camp : vide si permis ; un policier ne prend que des voitures de police */
	static FString VerifierCamp(EHotPointEquipe Camp, bool bVoitureDePolice);
	/** 08.10 (04/12) : règle pure du vol tenu, jugée par le serveur : vide si permis (même voiture, tenue assez longtemps) */
	static FString VerifierVolTenu(bool bMemeVoiture, double TenuS, float DureeS, float ToleranceS);
	static constexpr float ToleranceVolS = 0.2f;

	/** 08.10 : « je commence à tenir E sur cette voiture garée » (le serveur compte le temps) */
	UFUNCTION(Server, Reliable)
	void ServeurDebutVol(AHotPointVoiture* V, bool bEnForce = false);
	/** 27/12 : le temps de E tenue pour voler cette voiture [s] : crocheter (sans bruit) ou casser la vitre (Maj, l'antivol sonne) */
	static float DureeDuVol(bool bEnForce);
	/** 27/12 : sortir le conducteur d'une voiture de la circulation et prendre sa place ; bFin : E a été tenue assez longtemps (le serveur compte) */
	UFUNCTION(Server, Reliable)
	void ServeurSortirConducteur(class AHotPointVoitureCirculation* V, bool bFin);
	/** Peut-il ouvrir la portière de cette voiture de la circulation ? (à portée, assez lente, un voleur debout) */
	bool PeutSortirConducteur(const class AHotPointVoitureCirculation* V, float MargeCm) const;
	int32 NbVolsRefuses = 0;

	UFUNCTION(Server, Reliable)
	void ServeurDescendre();

	/** Chez le joueur local : la ligne à afficher (vide : rien) et l'avancée du maintien de 0 à 1 (négative : pas de barre) */
	FString Invite;
	float InviteAvancee = -1.f;
	/** Essai du tricheur : la voiture où demander à monter sans vérification (envoyé à l'image suivante) */
	TWeakObjectPtr<AHotPointVoiture> MonterTriche;

	//~ Begin UActorComponent interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UActorComponent interface

private:
	/** Chaque machine : cache (ou remontre) ce que le joueur porte, attaché à lui (armes), quand il est au volant */
	void CacherCeQuIlPorte(bool bCacher);

	/** Serveur : la place libre où poser le joueur qui descend (comme AHotPointPersonnage::TrouverPlaceDeSortie) */
	void PlaceDeSortie(const AHotPointVoiture* V, FVector& Position, FVector& Cote) const;

	UPROPERTY(ReplicatedUsing = OnRep_Voiture)
	TObjectPtr<AHotPointVoiture> Voiture;

	/** À l'arrière, pas au volant */
	UPROPERTY(Replicated)
	bool bPassager = false;
	/** Serveur : le siège que possède son contrôleur tant qu'il est passager ; bFini : sorti de la partie, plus rien à surveiller */
	UPROPERTY()
	TObjectPtr<AHotPointSiege> Siege;
	bool bFini = false;

	/** Serveur : son corps disparaît dans le véhicule (volant ou arrière) */
	void EntrerDans(AHotPointVoiture* V, APlayerController* PC);

	/** 06/12 : chaque machine, comme AHotPointPersonnage::OnRep_VoitureActuelle : au volant, le corps n'a plus de collision (la coupure du
	 * serveur n'est pas répliquée : chez le conducteur, le corps attaché au milieu de la voiture la projetait, mesuré après le vol) */
	UFUNCTION()
	void OnRep_Voiture();

	/** Serveur : le contrôleur du joueur au volant, et ce qu'il regardait avant de monter (la caméra de la base) */
	TWeakObjectPtr<APlayerController> Controleur;
	TWeakObjectPtr<AActor> VueAvant;
	bool bToujoursVuAvant = false;

	/** Chaque machine : ce qui a été caché par nous (pour ne remontrer que cela) */
	TArray<TWeakObjectPtr<AActor>> Caches;
	TArray<TWeakObjectPtr<AActor>> SansCollision;
	bool bAuVolantVu = false;
	float ProchainCache = 0.f;

	/** 08.10, serveur : la voiture garée sur laquelle E est tenue, et depuis quand (heure du serveur) */
	TWeakObjectPtr<AHotPointVoiture> VolCible;
	double VolDebutS = -1.0;
	/** (vrai par défaut : montée sans passer par E, l'antivol sonne, comme avant) */
	bool bVolEnForce = true;
	TWeakObjectPtr<class AHotPointVoitureCirculation> SortieCible;
	double SortieDebutS = -1.0;
	/** Joueur local : la voiture de la circulation visée ; E tenue en force (Maj) au moment de l'appui */
	TWeakObjectPtr<class AHotPointVoitureCirculation> CibleRoule;
	bool bForceLocale = false;
	/** Joueur local : le début du vol a été envoyé pour cet appui */
	bool bDebutVolEnvoye = false;

	/** Joueur local : la voiture visée, le maintien de E, et « E doit être relâchée avant de compter à nouveau » */
	TWeakObjectPtr<AHotPointVoiture> Cible;
	float ProchaineRecherche = 0.f;
	FHotPointMaintienTouche Maintien;
	bool bAttendRelache = false;

	/** Joueur local : la caméra de la base par laquelle il regarde à pied, et le temps depuis sa dernière descente */
	TWeakObjectPtr<AActor> VueLocale;
	float DepuisDescente = 100.f;
};

/** Que faire d'une liste d'armes que le serveur diffuse à tout le monde (voir UHotPointPackJoueur::EchoArmesRecu) */
UENUM(BlueprintType)
enum class EHotPointEchoArmes : uint8
{
	Appliquer,
	Ignorer
};

/**
 * Les copies de sa propre liste d'armes que le joueur attend en retour du serveur (sans monde, pour les essais). La base envoie toute
 * la liste d'armes au serveur à chaque balle, et le serveur la diffuse à tous, AUTEUR COMPRIS : avec du retard, la copie revient
 * périmée et écrase le compteur de balles du joueur (mesuré le 15/11 : 58 tirs avant de recharger au lieu de 30, à 280 ms). Le joueur
 * compte donc ses envois : chaque liste qui lui revient tant qu'il en attend une est SON écho, il ne l'applique pas (il a déjà plus
 * récent). Une liste qui arrive sans envoi en attente vient du serveur lui-même : elle est appliquée. Un écho jamais revenu (perdu)
 * est oublié après `OubliS`.
 */
struct FHotPointEchosArmes
{
	TArray<double> Envois;

	void Envoyer(double MaintenantS)
	{
		Envois.Add(MaintenantS);
	}

	/** Une liste arrive : vrai si c'est l'écho d'un de mes envois (à ignorer) */
	bool EstMonEcho(double MaintenantS, double OubliS)
	{
		while (Envois.Num() > 0 && MaintenantS - Envois[0] > OubliS)
		{
			Envois.RemoveAt(0, 1, EAllowShrinking::No);
		}
		if (Envois.Num() == 0)
		{
			return false;
		}
		Envois.RemoveAt(0, 1, EAllowShrinking::No);
		return true;
	}
};

/** Ce que la base (Blueprints) peut demander à notre jeu */
UCLASS()
class UHotPointPackJoueur : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Le joueur a-t-il assez d'endurance pour courir ? (vrai s'il n'a pas d'endurance tenue par notre jeu) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Joueur"))
	static bool PeutCourir(const AActor* Joueur);

	/** 05.5 : au-dessus de cette vitesse au sol [cm/s], le joueur de la base court (HotPoint.JoueurPack.SeuilCourse) */
	static float SeuilCourse();
	/** 05.5 : l'allure normale de la base, sans Maj [cm/s] (relevé du 14/11, Tools/joueur/controle_enquete.py) */
	static constexpr float AllureNormale = 500.f;

	/** Le joueur est-il essoufflé (réserve tombée à zéro, pas encore remontée au seuil de reprise) ? Il ne peut alors que marcher. */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Joueur"))
	static bool EstEpuise(const AActor* Joueur);

	/** Le joueur peut-il faire un effort (saut, écart, grimper) ? Non s'il est essoufflé. */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Joueur"))
	static bool PeutAgir(const AActor* Joueur);

	/** Ce pion est-il le joueur à pied de la base extérieure ? */
	static bool EstPionDeLaBase(const APawn* Pion);

	/**
	 * Un tir de la base vient de partir (branchement n° 16 : appelé par sa diffusion du son de tir, qui passe par le serveur à chaque
	 * tir). SEUL LE SERVEUR agit : le tir est un délit, touché ou non (`GAME_DESIGN.md` §5 et §6), il fait donc monter NOTRE chaleur.
	 * En attendant que le tir lui-même passe par notre serveur (étape « réseau »), c'est la seule chose que ce tir déclenche chez nous.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Composant"))
	static void TirDuPack(const UActorComponent* Composant);

	/**
	 * La règle, sans la base (essais) : déclare le tir de `Auteur` avec l'arme `LigneArme` (Data/Armes.csv) à l'instant `InstantS`.
	 * Même règle que nos armes (Weapons/HotPointArmes.cpp) : chaque tir est un délit ; une rafale (tirs séparés de moins de
	 * `rafale_pause_s`) ne compte son acte de chaleur qu'une fois. Rend l'acte compté (NAME_None : tir d'une rafale déjà comptée).
	 */
	static FName DeclarerTir(AActor* Auteur, FName LigneArme, double InstantS);

	/**
	 * La base va tracer une balle (branchement n° 19, dans son « Make Damage Linetrace », chez le joueur qui tire) : on annonce ce tir
	 * à NOTRE serveur, qui décide des dégâts (UHotPointTirPack). Sans effet ailleurs que chez le joueur qui tient ce personnage.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Composant"))
	static void AnnoncerTirDuPack(const UActorComponent* Composant, FVector Depart, FVector Fin);

	/**
	 * Le tir de la base par le MODÈLE D'ARME (branchement n° 22, à la place d'AnnoncerTirDuPack, juste avant le tracé de la base) :
	 * chez le joueur qui tient ce personnage, le modèle (ModeleArme/HotPointTirModele) tire avec la graine commune, envoie le tir au
	 * serveur, et `FinCorrigee` rend la fin du tracé dans SA direction (la base trace et dessine donc le vrai trait). Interrupteur
	 * `HotPoint.JoueurPack.TirModele` à 0, modèle absent ou tir refusé par le modèle : l'ancienne annonce, `FinCorrigee` = `Fin`.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Composant"))
	static void TirerDuPack(const UActorComponent* Composant, FVector Depart, FVector Fin, FVector& FinCorrigee);

	/** Vrai si les tirs de ce pion passent par le modèle d'arme sur cette machine (interrupteur à 1, composant arrivé, sel reçu) */
	static bool TirParLeModele(const APawn* Pion);
	static void JournaliserTir(APawn* Pion, const FHotPointResultatTir& Resultat, const FVector& DirectionInitiale);
	/** L'ouverture du réticule selon le modèle d'arme [deg] ; faux si les tirs de ce pion ne passent pas par le modèle */
	static bool ReticuleDuModele(const APawn* Pion, float& Deg);
	/** F7 (comparaison en jeu, comme F6 pour le saut) : bascule l'interrupteur du modèle d'arme sur cette machine */
	static void BasculerTirModele();
	/** Le texte de l'interrupteur pour ce pion (« nouveau, avec dispersion » ou « ancien ») ; vide s'il ne porte pas le modèle d'arme */
	static FString TexteTirModele(const APawn* Pion);

	/**
	 * Correction n° 21 de la base : le joueur vient d'envoyer sa liste d'armes au serveur (« ReplicateWeapons - Server »). À appeler
	 * juste avant cet envoi, chez le joueur.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Composant"))
	static void EchoArmesEnvoye(const UActorComponent* Composant);

	/**
	 * Correction n° 21 de la base : une liste d'armes diffusée par le serveur arrive (« ReplicateWeapons- ALL »). Chez le joueur qui
	 * tient ce personnage (et qui n'est pas le serveur), l'écho de son propre envoi est ignoré ; partout ailleurs elle est appliquée.
	 */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Composant", ExpandEnumAsExecs = "Suite"))
	static void EchoArmesRecu(const UActorComponent* Composant, EHotPointEchoArmes& Suite);

	/** Les points de gilet (UHotPointArmure) de cet acteur, tels que CETTE machine les connaît ; -1 s'il ne porte pas le composant (sondes) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static float GiletDe(const AActor* Acteur);

	/** Le joueur de la base qui conduit cette voiture, tel que CETTE machine le connaît ; rien si personne (interface au volant) */
	static APawn* JoueurAuVolant(const APawn* Voiture);

	/** La voiture que ce joueur de la base conduit, telle que CETTE machine la connaît ; rien s'il est à pied (sondes) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static AActor* VoitureDe(const AActor* Acteur);

	/**
	 * 05.5 (sondes) : le sac de cet acteur tel que CETTE machine le connaît : « palier P taille T argent A pansements N crochets C
	 * butin B » ; « aucun » sans sac (le contenu n'arrive qu'à son propriétaire : ailleurs, argent et objets à 0)
	 */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static FString SacVuDe(const AActor* Acteur);

	/** 08.10 (sondes) : l'invite de voiture affichée chez ce joueur local (vide : aucune) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static FString InviteVoitureDe(const AActor* Acteur);

	/** 08.19 (sondes du banc) : l'écart de la voiture conduite ici à celle du serveur (recalages reçus, appliqués, plus grands écarts de
	 * place et d'angle, écart moyen) ; Acteur = la voiture, ou le joueur qui la conduit ; « aucune » sinon */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur pack")
	static FString EcartVoitureDe(const AActor* Acteur);

	/** Notre santé (UHotPointSante) de cet acteur, telle que CETTE machine la connaît ; -1 s'il n'en porte pas (sondes, interface) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static float SanteDe(const AActor* Acteur);

	/** 02.2 : l'état de notre santé de cet acteur, tel que CETTE machine le connaît : 0 debout, 1 à terre (agonie), 2 mort ; -1 sans santé (sondes) */
	UFUNCTION(BlueprintPure, Category = "HotPoint|Joueur", meta = (DefaultToSelf = "Acteur"))
	static int32 EtatSanteDe(const AActor* Acteur);

	/** La même règle sur un canal et un relevé des derniers tirs donnés (les essais n'ont pas de monde) */
	static FName DeclarerTirSur(UHotPointEvenements* Canal, TMap<TWeakObjectPtr<const AActor>, double>& DerniersTirs, AActor* Auteur, FName LigneArme, double InstantS);
};

/**
 * La caméra du joueur à pied, par-dessus la caméra de la base (3e personne, par-dessus l'épaule) :
 *  - le champ de vision réglé par le joueur ;
 *  - la vue à la 1re personne (réglage du joueur, touche C) : l'œil à la place de la tête, tête cachée pour lui seul ;
 *  - la visée DANS LE VISEUR (clic droit, depuis les deux vues) : l'œil se place derrière la pièce de visée montée sur l'arme en main
 *    (point rouge, lunette), sur l'axe du regard ; le centre de l'écran passe donc par le centre du viseur.
 * La base n'a cette visée que pour ses lunettes (image dans l'image) et aucune vue à la 1re personne à pied : lu le 14/11.
 */
UCLASS()
class UHotPointChampDeVision : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** Mesure du dernier calcul : écart entre l'axe du regard et le centre du viseur [cm], -1 quand l'arme n'est pas devant l'œil (contrôles) */
	float EcartViseur = -1.f;
	/** Mesure : angle entre le canon de l'arme et l'axe du regard, après placement [degrés], -1 sinon */
	float AngleArme = -1.f;
	/** Mesure : inclinaison de l'arme autour de l'axe du regard [degrés], 0 sinon */
	float RoulisArmeMesure = 0.f;
	/** Mesure, visée mécanique : écart entre l'axe du regard et le guidon [cm], -1 sinon */
	float EcartGuidon = -1.f;
	/** Un tir vient de partir : l'arme tenue devant l'œil (visée, ou vue à la 1re personne) prend un coup de recul visible, qui revient */
	void CoupDArme(bool bArmeDePoing);
	float CoupRecul() const { return ReculArme; }
	float CoupLeve() const { return LeveArme; }
	/** Contrôles : le cadrage de l'arme à l'écran (centre du viseur en pixels, arme centrée, hauteur du viseur), en une ligne */
	FString DecrireCadre(const APlayerController* PC) const;

	/** Vrai en visée quand l'arme n'a pas de viseur monté : on vise par la hausse et le guidon (pas de point à l'écran) */
	bool bViseurMecanique = false;
	float AlphaViseur = 0.f;
	float AlphaPremiere = 0.f;

private:
	void CacherLaTete(APawn* Pion, bool bCacher);

	/**
	 * L'ŒIL RESTE À LA TÊTE, C'EST L'ARME QUI VIENT À L'ŒIL (règle des jeux de tir à la première personne, demande du créateur du 15/11 :
	 * « lorsque je vise, l'arme n'est pas droit »). Les poses d'arme de la base sont faites pour être vues de l'extérieur : le canon y
	 * pointe à 6 ou 7 degrés du regard et le viseur est 25 cm sous la tête. Dès que l'arme doit être devant l'œil (en visée dans toutes
	 * les vues, et à la hanche à la 1re personne), on déplace d'un bloc le CORPS VISIBLE du joueur local (le composant qui porte l'arme :
	 * bras et arme ensemble, les mains restent donc exactement sur l'arme) pour que la ligne de mire tombe où il faut devant la caméra.
	 * Le maillage caché du moteur (boîtes de touche, capsule) ne bouge pas ; rien n'est répliqué : c'est une affaire d'image locale.
	 */
	void RendreLeCorps();

	/** Le corps visible déplacé, sa place d'origine (celle de la base) et la dernière place que nous lui avons donnée */
	TWeakObjectPtr<USceneComponent> CorpsPlace;
	FTransform BaseCorps = FTransform::Identity;
	FTransform PoseCorps = FTransform::Identity;
	/**
	 * Le point rouge de la vitre du collimateur : sa taille et sa force se règlent en console (HotPoint.JoueurPack.PointRougeTaille,
	 * PointRougeForce) ; on tient pour cela une matière réglable sur la pièce de visée de l'arme en main.
	 */
	void ReglerPointRouge(const UStaticMeshComponent* Piece);
	TWeakObjectPtr<UMaterialInstanceDynamic> MatierePoint;
	float EchellePointDeBase = 0.f;
	float TaillePointPosee = -1.f;
	float ForcePointPosee = -1.f;

	/** L'arme et les points du dernier placement (pour les mesures de contrôle) */
	TWeakObjectPtr<AActor> ArmeCadree;
	FVector CentreFinal = FVector::ZeroVector;

	/** La rotation de redressement, dans le repère du regard, lissée hors visée : les gestes de l'animation (recharge) restent visibles */
	FQuat EcartLisse = FQuat::Identity;
	bool bEcartLisse = false;
	/** Le coup de recul visible de l'arme : recul vers l'œil [cm], nez levé et roulis [degrés] ; ressort amorti qui revient à zéro */
	float ReculArme = 0.f;
	float LeveArme = 0.f;
	float RoulisArme = 0.f;
	float VitesseRecul = 0.f;
	float VitesseLeve = 0.f;
	float VitesseRoulis = 0.f;
	int32 NumeroCoup = 0;
	/**
	 * La place de la TÊTE au repos dans le repère du joueur ([0] debout, [1] accroupi ; Z en part de la demi-hauteur du corps). L'œil s'y
	 * tient : l'animation de la base fait plonger la tête de 28 cm à chaque départ de course, la fait osciller à chaque pas et la déplace
	 * de 14 cm pendant une recharge (mesuré le 15/11) ; une caméra qui suit cela donne le mal de mer.
	 */
	FVector TeteRepos[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bTeteRepos[2] = { false, false };
	float ReposDepuis = 0.f;
	/** Hauteur de l oeil au-dessus des pieds [cm], lissee (debout, accroupi) : la meme quelle que soit l arme ou la pose */
	float HauteurOeil = 0.f;

	/**
	 * Où la base tient la mire de l'arme, dans un repère qui tourne avec le regard autour d'un pivot du buste, suivie lentement : c'est
	 * la tenue « habituelle ». Ce que l'animation y ajoute (pas, départ de course, recharge) reste visible sur l'arme, à l'écran.
	 */
	FVector PlaceHanche = FVector::ZeroVector;
	bool bPlaceHanche = false;
	FName CleHanche;
	/** Temps restant de suivi rapide (changement d'arme, de posture, entrée dans la vue) [s] */
	float SuiviVite = 0.f;
	/** Angle moyen du redressement de l'arme : une pose qui s'en écarte (recharge) n'est pas suivie du tout */
	float AngleMoyen = 0.f;
	/** Dernier redressement demandé à l'arme, avant lissage [degrés] */
	float AngleBrut = 0.f;
	/** La pose de l image d avant etait la tenue habituelle (sinon : recharge ou autre geste, on ne releve pas le repos de la tete) */
	bool bPoseHabituelle = true;
	/** Part de la tenue exacte (1 : l'arme est tenue ferme devant l'œil ; 0 : elle suit toute l'animation), lissée */
	float Fermete = 0.f;
	/** Arme baissée pendant un geste hors tenue (recharge) : 0 à 1, lissé */
	float Repli = 0.f;
	/** Inclinaison en pas de côté [degrés], lissée ; temps de la respiration [s] */
	float Inclinaison = 0.f;
	float TempsSouffle = 0.f;

	bool bTeteCachee = false;
	TWeakObjectPtr<APawn> PionTete;
	/** La place de l'œil, lissée, dans le repère du joueur */
	FVector OeilLisse = FVector::ZeroVector;
	bool bOeilLisse = false;
};

/**
 * Le regard à la souris du joueur : sensibilité réglée, inversion verticale, et en visée la sensibilité suit le zoom
 * (× tan(champ en cours / 2) / tan(champ réglé / 2) : la cible défile à la même vitesse à l'écran, règle des jeux de tir).
 * Posé en mémoire sur l'action de regard de la base (IA_Look) ; le mouvement de souris n'est jamais multiplié par le temps d'image.
 */
UCLASS()
class UHotPointRegardModifier : public UInputModifier
{
	GENERATED_BODY()

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};

UCLASS()
class UHotPointJoueurPackSysteme : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointJoueurPackSysteme, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

	/** Le blocage du tir pendant l'impulsion du double saut, par joueur de la base (serveur : tous ; client : le sien) */
	TMap<TWeakObjectPtr<const APawn>, FHotPointBlocageDoubleSaut> BlocagesDoubleSaut;

	/** Serveur : l'instant du dernier tir de chaque joueur de la base (pour ne compter une rafale qu'une fois) */
	TMap<TWeakObjectPtr<const AActor>, double> DernierTirDuPack;
	/** Les échos de liste d'armes attendus par le joueur local de chaque personnage de la base (correction n° 21) */
	TMap<TWeakObjectPtr<const UActorComponent>, FHotPointEchosArmes> EchosArmes;
	int32 NbEchosIgnores = 0;

	/** Serveur : une seule vie par joueur de la base, la nôtre (voir FHotPointVieCommune), tenue à chaque image */
	void AccorderVie(APawn* Pion);
	struct FVieDuJoueur
	{
		FHotPointVieCommune Regle;
		/** La base a été vue morte (par ses propres moyens : nous ne la tuons plus, 02.2) : à son retour, notre santé est remise au maximum */
		bool bMortVue = false;
		/** 02.2 : à terre, la vie de la base a été posée au plus bas (1), une seule fois */
		bool bBaseAuPlusBas = false;
	};
	TMap<TWeakObjectPtr<const APawn>, FVieDuJoueur> Vies;

	/** 02.2 (serveur) : la fin de l'agonie de notre santé : vie perdue par les règles de partie (UHotPointViesPartie), ou, hors partie,
	 *  réapparition tout de suite au départ */
	void SurMortDuJoueur(class UHotPointSante* Sante, AActor* Auteur);
	/** 02.14 : l'arrestation confirmée d'un joueur de la base (Prison::OnArrestationConfirmee) : une vie perdue, le retour */
	void SurArrestationConfirmee(AActor* Bandit, const TArray<AActor*>& Policiers, int32 ValeurSaisie);
	/** T133 (Prison::OnSortieDeCellule) : peine finie ou évasion : debout, santé pleine, kit de base (il a tout perdu à l'arrestation) */
	void SurSortieDeCellule(APawn* Detenu, bool bEvasion);
	/** La vie perdue et le retour, après une mort ou une arrestation confirmée */
	void PerdreUneVie(APawn* Pion, EHotPointCauseVie Cause, AActor* Auteur, const TArray<AActor*>& Forces = TArray<AActor*>());
	/** 02.2 (serveur) : les règles de partie ont posé le joueur (UHotPointReapparitionPartie::OnReapparition) : il est remis debout */
	void SurReapparitionPartie(APlayerState* Joueur, const FTransform& Point, float ProtectionS);
	/** 02.2 (serveur) : debout, santé pleine, vie de la base reposée ; `bAuDepart` : d'abord posé au départ du mode de jeu */
	void RemettreSurPied(APawn* Pion, bool bAuDepart);
	/** 02.2 : morts annoncées et réapparitions faites (essais, journal) */
	int32 NbMorts = 0;
	int32 NbRetours = 0;
	int32 NbArrestations = 0;

	/**
	 * 02.9 : hors partie, le retour après la mort attend `retour_hors_partie_s` (Data/ATerre.csv), décompté ici à chaque image du
	 * serveur (pas de minuterie : posée depuis la minuterie de l'agonie, celle d'Unreal partait au double du délai, puis tout de suite)
	 */
	void AvancerRetours(float DeltaTime);
	TMap<TWeakObjectPtr<APawn>, float> RetoursHorsPartie;
	/** Revenus depuis peu : aucun dégât tant que UHotPointReapparitionPartie::EstProtege (voleur 5 s, policier 10 s, ou son premier tir) */
	TArray<TWeakObjectPtr<APawn>> Proteges;
	/** 02.2 : l'abonnement à OnReapparition des règles de partie (pris une fois, au premier joueur posé) */
	FDelegateHandle HReapparition;
	FDelegateHandle HConfirmation;
	FDelegateHandle HSortieDeCellule;

private:
	/**
	 * Le changement d'arme du joueur local (défaut 6 de l'essai du 14/11) : la base range et sort ses armes d'un coup. Notre jeu prend
	 * la molette et les touches 1 et 2 à sa place, joue d'abord un geste de rangement (l'arme reste dans la main pendant ce geste),
	 * puis demande le changement à la base, et tient l'arme sortie à sa place de port (dos, cuisse) jusqu'à l'instant du geste où la
	 * main y arrive (délai réglable par arme).
	 */
	void GestesArmes(APlayerController* PC, APawn* Pion, float DeltaTime);

	/**
	 * Vue à la 1re personne : au repos la base tient le fusil en travers de la poitrine et le pistolet contre le torse, hors du champ.
	 * On lui demande sa pose de visée (« WantsToAim » de son état d'entrées : pose, corps tourné vers le regard, rien d'autre : ni la
	 * course ni l'allure n'en dépendent, lu le 15/11) sans que le joueur vise : pas de zoom, dispersion de la hanche.
	 */
	void TenirArmeLevee(APawn* Pion);

	/**
	 * Essais réseau (HotPoint.JoueurPack.JournalReseau 1, serveur seulement) : une ligne par seconde et par joueur de la base (place,
	 * vitesse, vie, arme, chaleur, états), et à t+17 s après l'arrivée du 2e joueur le serveur pose les deux joueurs face à face.
	 * Un serveur dédié n'a ni écran ni script : c'est sa façon de dire ce qu'IL voit (Tools/joueur/essai_serveur_dedie.ps1).
	 */
	void JournalReseau(float DeltaTime);


	/**
	 * La recharge de la base dure le temps de NOTRE table (Data/Armes.csv, rechargement_s) quand la sienne est plus courte : son geste
	 * est ralenti d'autant, chez le joueur qui recharge (c'est lui qui rythme sa recharge). La base rend la main 0,5 s avant la fin du
	 * geste (mesuré le 15/11 sur le fusil : 1,70 s pour un geste de 2,20 s ; réglable : HotPoint.JoueurPack.RechargeAvantFin). On ne fait
	 * que ralentir : une recharge plus longue que la table (le pistolet, noté par le créateur) n'est pas touchée.
	 */
	void AccorderRecharge(APawn* Pion);
	struct FRechargeAccordee
	{
		TWeakObjectPtr<const UAnimMontage> Geste;
		/** La vitesse que la base avait donnée à son geste : on ne va jamais plus vite */
		float VitesseDeLaBase = 1.f;
	};
	TMap<TWeakObjectPtr<const APawn>, FRechargeAccordee> RechargesAccordees;
	/** Les joueurs locaux dont la recharge en cours a déjà été annoncée à notre serveur (une annonce par recharge) */
	TSet<TWeakObjectPtr<const APawn>> RechargesAnnoncees;
	double JournalDepuis = -1.0;
	float JournalProchain = 0.f;
	bool bJournalFaceAFace = false;
	bool bJournalPresCivil = false;
	bool bJournalMort = false;
	bool bJournalVoiture = false;
	bool bJournalGilet = false;
	/** T01 : déroulé 56 (extraction de 10:00) : étape faite */
	int32 EtapeExtraction = 0;
	int32 EtapeMiseEnPlace = 0;
	/** 02.6 à 02.9, déroulé « à terre » (7) */
	bool bJournalATerreLoin = false;
	float JournalATerreProchain = 0.f;
	/** Déroulé « menottes » (8) : les étapes déjà faites */
	TSet<int32> EtapesDeroule;
	/** 08.19, déroulé « banc » (14) : le calcul du serveur sur la seconde en cours, les joueurs déjà mis dans un camp */
	double BancCalculSomme = 0.0;
	double BancCalculMax = 0.0;
	int32 BancImages = 0;
	double BancProchain = -1.0;
	TSet<TWeakObjectPtr<const APawn>> BancCamps;
	int32 BancNbCamps = 0;
	/** 08.19 : relevé de chaque voiture du banc (place de départ, sol dessous, dernière place vue) : où et quand une voiture disparaît */
	struct FBancVoiture { TWeakObjectPtr<AActor> Voiture; FString Nom; bool bCopie = false; FVector Depart = FVector::ZeroVector; double SolZ = 0.0; FVector Derniere = FVector::ZeroVector; double Vitesse = 0.0; bool bNotee = false; };
	TArray<FBancVoiture> BancVoitures;
	double BancPoseS = -1.0;
	double BancRemiseCanauxS = 0.0;
	/** Déroulé « dégâts » (9) : la voiture garée choisie */
	TWeakObjectPtr<class AHotPointVoiture> VoitureDeroule;
	TMap<TWeakObjectPtr<const APawn>, double> JournalGilets;
	/** Journal détaillé (niveau « Verbose ») de chaque délit diffusé dans ce monde : qui, sur qui, quel acte (diagnostic des essais) */
	bool bDelitsSuivis = false;
	TMap<TWeakObjectPtr<const APawn>, double> JournalVies;
	TMap<TWeakObjectPtr<const APawn>, double> JournalViesBase;

	/** Pose ou retire, dans les états de la base, notre étiquette « impulsion du double saut » (celle qui interdit le tir : réglage n° 13) */
	void SuivreDoubleSaut(APawn* Pion);

	/** Banc d'essai (HotPoint.JoueurPack.FranchirVolontaire 1) : ESPACE saute, et il faut la TENIR pour franchir. Notre étiquette
	 *  « FranchirInterdit » est tenue dans les états de la base (sa table d'états interdit alors de commencer un franchissement) ;
	 *  elle est levée quand la touche est tenue assez longtemps, et le franchissement est alors demandé à la base. */
	void SuivreFranchissement(APawn* Pion, float DeltaTime);
	TMap<TWeakObjectPtr<const APawn>, float> SautTenuS;

	float ProchainTour = 0.f;

	/** 0 : repos ; 1 : geste de rangement ; 2 : la base change d'arme ; 3 : l'arme sortie est tenue à sa place de port */
	int32 PhaseArme = 0;
	float TempsArme = 0.f;
	int32 CibleArme = -2;
	int32 DernierIndice = -2;
	/** À la 1re personne, arme en main : la pose « arme levée » de la base est tenue par nous (sinon l'arme reste hors du champ) */
	bool bArmeLevee = false;
	int32 ImagesMolette = 0;
	/** La dernière demande du joueur pas encore servie (-3 : aucune) : une pression n'est jamais perdue, la plus récente gagne */
	int32 DemandeEnAttente = -3;
	/** 02.6 : l'arme a été rangée à terre ; celle qu'il tenait avant (rendue debout ; -1 : mains nues) */
	bool bArmeRangeeATerre = false;
	int32 ArmeAvantATerre = -1;
	/** Avant de retourner la molette de la base si elle n'a pas encore changé d'arme [s] */
	float ProchaineMolette = 0.f;
	bool bEntreesPretes = false;

	UPROPERTY()
	TObjectPtr<const UInputAction> ActionMolette;

	UPROPERTY()
	TObjectPtr<UAnimSequenceBase> AnimRanger;

	TWeakObjectPtr<AActor> ArmeAvant;
	TWeakObjectPtr<AActor> ArmeTenue;
	TWeakObjectPtr<USceneComponent> ParentMain;
	FName PriseMain;
	FTransform RelatifMain;
};
