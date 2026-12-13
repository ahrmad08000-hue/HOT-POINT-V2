// Un civil (S11 animations-civils, fiche TASKS/TM2-circulation-pietons.md, partie « S11 ») : passant, commerçant ou client.
//
// Le serveur décide (ARCHITECTURE.md §2) : son contrôleur IA (AHotPointCivilIA) n'existe que sur le serveur ; il choisit l'état et le
// groupe de gestes, qui sont répliqués à tous (et aux joueurs qui arrivent en cours de partie) dans un seul petit paquet
// (FHotPointGesteCivil : état, groupe, heure du serveur, graine). Chaque machine qui affiche joue les gestes d'après ce paquet
// (UHotPointCivilGestes), calés sur l'heure du serveur : tous les écrans montrent le même geste au même moment.
// Le corps : un des 17 civils (Data/PNJ/Civils.csv, colonne maillage) sur le squelette de Manny, animé par ABP_Unarmed (marche de
// base, créneau « DefaultSlot ») ; les gestes passent par ce créneau en montages dynamiques. Tombé, relevé, mort : le composant de
// S5 (Prison/HotPointBlessure : ServeurPnjATerre, ServeurPnjRelever, ServeurMourir), qui a la main sur le créneau pendant ses gestes.
// Étiqueté « HotPoint.Civil » (témoins du sac à main, S6 : Sac/HotPointSacAMain.h).
// Les balles des armes (S8) le touchent par IHotPointCibleBalle ; les voitures le traversent (sa capsule les ignore : GAME_DESIGN §6,
// « ne bloquent jamais une voiture ») et la foule juge le choc (UHotPointFoule) ; pendant un appel, un bandit peut lui arracher son
// téléphone (E maintenu, IHotPointInteractif : T04b, Q2 A).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/HotPointInteractif.h"
#include "Weapons/HotPointCibleBalle.h"
#include "HotPointCivil.generated.h"

class UHotPointBlessure;
class AHotPointSacAMain;
class UHotPointCivilGestes;

/** Ce que fait le civil (décidé par le serveur) */
UENUM(BlueprintType)
enum class EHotPointEtatCivil : uint8
{
	/** Marche (ou attend à l'arrêt) : sa marche à lui, cadencée sur sa vitesse */
	Marche,
	/** Une activité sur place : téléphone, pause, discussion, banc, abribus, vitrine, client… (groupe de Gestes.csv) */
	Activite,
	/** Fuit en courant : sa course de fuite, cadencée sur sa vitesse */
	Fuite,
	/** Accroupi, à l'abri (coup de feu proche) */
	Cache,
	/** À plat ventre (se fige de peur, ordre « À terre ! ») */
	Couche,
	/** Braqué : mains levées */
	MainsLevees,
	/** Braqué depuis 6 s : il donne (portefeuille, caisse) */
	Donner,
	/** Appelle la police */
	Appel,
	/** Bousculé par quelqu'un qui court */
	Bouscule,
	/** Pas de côté devant une voiture ou un joueur pressé */
	Ecart,
	/** Commerçant à son comptoir (groupe POSTE, ENCAISSER, SERVIR) */
	Poste,
	/** Mort (poupée de chiffon : HotPointBlessure) */
	Mort,
	/** Curieux : il filme l'incident à distance (la piste le lit : T04b) */
	Curieux,
	/** Volé : il frappe le voleur ou sort une arme et tire (GAME_DESIGN §6) */
	Riposte
};

/** Son rôle (Data/PNJ/Civils.csv, colonne roles) */
UENUM(BlueprintType)
enum class EHotPointRoleCivil : uint8
{
	Passant,
	Commerce,
	Client,
	Garde
};

/** Le paquet répliqué des gestes : l'état, le groupe à jouer, quand il a commencé (heure du serveur) et la graine des tirages */
USTRUCT(BlueprintType)
struct FHotPointGesteCivil
{
	GENERATED_BODY()

	UPROPERTY()
	EHotPointEtatCivil Etat = EHotPointEtatCivil::Marche;

	/** Groupe de Gestes.csv (vide : la marche ou la fuite du civil) */
	UPROPERTY()
	FName Groupe;

	/** Heure du serveur au début */
	UPROPERTY()
	double DebutS = 0.0;

	UPROPERTY()
	uint8 Graine = 0;

	/** Il sort du groupe : joue la FIN (mains baissées, se relever du sol, se lever du banc) */
	UPROPERTY()
	bool bFin = false;
};

UCLASS()
class AHotPointCivil : public ACharacter, public IHotPointCibleBalle, public IHotPointInteractif
{
	GENERATED_BODY()

public:
	AHotPointCivil(const FObjectInitializer& ObjectInitializer);

	/** L'étiquette des civils (témoins du sac à main) */
	static const FName Etiquette;

	// ---- Lu sur toutes les machines ----

	FName GetTypeCivil() const { return TypeCivil; }
	EHotPointRoleCivil GetRole() const { return RoleCivil; }
	const FHotPointGesteCivil& GetGeste() const { return Geste; }
	EHotPointEtatCivil GetEtat() const { return Geste.Etat; }
	FName GetGroupeMarche() const { return GroupeMarche; }
	FName GetGroupeFuite() const { return GroupeFuite; }
	uint8 GetGraineCorps() const { return GraineCorps; }
	bool EstMort() const { return Geste.Etat == EHotPointEtatCivil::Mort; }
	UHotPointBlessure* GetBlessure() const { return Blessure; }
	UHotPointCivilGestes* GetGestes() const { return Gestes; }

	/** L'heure du serveur (chez un client : son estimation) */
	double HeureServeur() const;

	/** Le lieu (Lieux.csv) où il travaille ou fait ses courses (vide pour un passant) */
	FName GetLieu() const { return Lieu; }

	// ---- Serveur seulement ----

	/** Pose son type (une ligne de Civils.csv), son rôle et sa graine ; règle vitesses, marche, fuite, corps et sac à main */
	void ServeurInitialiser(FName Type, EHotPointRoleCivil NouveauRole, int32 GraineTirage, FName NouveauLieu = NAME_None);

	/** Change l'état et le groupe joué ; l'heure de départ est celle du serveur ; une nouvelle graine est tirée (ou `GraineImposee`
	 *  si elle est donnée : deux civils qui se saluent jouent le même salut) */
	void ServeurDefinirGeste(EHotPointEtatCivil Etat, FName Groupe = NAME_None, bool bFin = false, int32 GraineImposee = -1);

	/** Une graine de geste (pour la partager entre deux civils) */
	uint8 TirerGraine() { return static_cast<uint8>(Tirage.RandRange(0, 255)); }

	/** Change son rôle (un serveur de terrasse qui a fui redevient un passant) */
	void ServeurDefinirRole(EHotPointRoleCivil NouveauRole);

	/** La vitesse de marche du moment (cm/s) */
	void ServeurDefinirVitesse(float VitesseCms);

	/** Ses vitesses de marche et de fuite (Civils.csv, allure ; ±10 % par civil) */
	float GetVitesseMarche() const { return VitesseMarche; }
	float GetVitesseFuite() const { return VitesseFuite; }

	/** Serveur : sa vie (Foule.csv, vie) */
	float GetVie() const { return Vie; }

	/** Serveur : il meurt (poupée de chiffon chez tous, mort signalée à la scène de crime S4, CIVIL_TUE pour la chaleur) */
	void ServeurMourir(AActor* Auteur);

	// ---- Ce qu'il porte (serveur) ----

	/** A-t-il un téléphone pour appeler (le sien, ou celui de son sac à main encore porté) ? GAME_DESIGN §6 : sans téléphone, il n'appelle pas */
	bool PeutAppeler() const;
	/** Le bandit lui arrache son téléphone (pendant un appel : l'appel est coupé) */
	void ServeurArracherTelephone(AActor* Voleur);
	/** Braqué 6 s : il donne son portefeuille et dit le code de sa carte (une seule fois par civil : T06d D8) ; vrai s'il a donné */
	bool ServeurDonnerPortefeuille(AActor* Bandit);
	bool APortefeuille() const { return bPortefeuille && !bPortefeuilleDonne; }
	/** Porte-t-il encore son sac à main (S6) ? */
	bool PorteSacAMain() const;
	/** Distributeurs (T06d D10) : il vient de retirer (sa carte est dans son portefeuille, S6 et T06d) */
	void ServeurNoterRetrait();
	bool VientDeRetirer() const;

	//~ Begin AActor interface
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float Degats, const struct FDamageEvent& Evenement, AController* Instigateur, AActor* Causeur) override;
	//~ End AActor interface

	//~ Begin IHotPointCibleBalle interface (S8 : une balle qui le touche, dégâts sur 100)
	virtual void RecevoirBalle(float PartDeViePct, AActor* Tireur, const FHitResult& Impact) override;
	//~ End IHotPointCibleBalle interface

	//~ Begin IHotPointInteractif interface (pendant un appel : arracher le téléphone)
	virtual FHotPointInfoInteraction DonnerInfoInteraction(const AHotPointPersonnage* Acteur) const override;
	virtual void Interagir(AHotPointPersonnage* Acteur) override;
	//~ End IHotPointInteractif interface

	/** Le maillage d'un type de civil (nul s'il manque) */
	static class USkeletalMesh* MaillageDuType(FName Type);

private:
	UFUNCTION()
	void OnRep_TypeCivil();

	/** Pose le corps du type (chaque machine) */
	void AppliquerApparence();

	UPROPERTY(ReplicatedUsing = OnRep_TypeCivil)
	FName TypeCivil;

	UPROPERTY(Replicated)
	EHotPointRoleCivil RoleCivil = EHotPointRoleCivil::Passant;

	UPROPERTY(Replicated)
	FName GroupeMarche;

	UPROPERTY(Replicated)
	FName GroupeFuite;

	/** Variation du corps (cadence des gestes ±10 %, départs décalés) */
	UPROPERTY(Replicated)
	uint8 GraineCorps = 0;

	UPROPERTY(Replicated)
	FHotPointGesteCivil Geste;

	UPROPERTY(Replicated)
	FName Lieu;

	UPROPERTY(VisibleAnywhere, Category = "Civil")
	TObjectPtr<UHotPointBlessure> Blessure;

	UPROPERTY(VisibleAnywhere, Category = "Civil")
	TObjectPtr<UHotPointCivilGestes> Gestes;

	float VitesseMarche = 130.f;
	float VitesseFuite = 300.f;
	float Vie = 100.f;
	// ce qu'il porte (serveur)
	bool bTelephone = false;
	bool bTelephoneVole = false;
	bool bPortefeuille = false;
	bool bPortefeuilleDonne = false;
	double RetraitS = -1.0;
	UPROPERTY()
	TObjectPtr<AHotPointSacAMain> SacAMain;
	FName TypeApplique;
	FRandomStream Tirage;
};
