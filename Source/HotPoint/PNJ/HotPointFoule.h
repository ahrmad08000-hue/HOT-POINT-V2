// La foule des civils (S11), sur le serveur : qui apparaît, où, et ce qu'elle entend (fiche TASKS/TM2-circulation-pietons.md, S11).
//
//   - Densité : 8 civils autour de chaque joueur dans 120 m, 60 au plus (Foule.csv) ; ils apparaissent hors de la vue des joueurs
//     (à 60 m au moins, 25 m au début de la partie), disparaissent au-delà de 160 m hors de la vue (repère : AC Unity, peu de PNJ
//     pilotés et réutilisés ; GTA V). Une partie démarre sans eux et la carte les retrouve à chaque partie (rien n'est gardé).
//   - Où ils marchent : les trottoirs de la ville neuve, tirés du plan des routes (Data/VilleNeuve/Graphe_VilleNeuve.json, lu sans
//     le modifier) : une ligne au milieu de chaque trottoir, de part et d'autre de chaque tronçon qui en a un ; au bout d'une ligne,
//     la plus proche (un coin de rue). Sur une autre carte : des points au hasard du maillage de navigation.
//   - Scènes : les bancs et les abribus de Data/VilleNeuve/Mobilier_VilleNeuve.csv (places réservées une par civil).
//   - Clients au comptoir des commerces (repères CLIENT_1, CLIENT_2 des intérieurs) : l'employé du comptoir est à S13
//     (Ville/Commerces) ; il reçoit l'événement OnClientAuComptoir pour encaisser. Serveurs de café aux terrasses (CIVIL_14).
//   - Ce qu'elle entend : les crimes du canal Core (tir, coup, vol remarqué ou arraché d'un sac à main) : chaque civil à portée
//     réagit (HotPointCivilIA::Entendre) ; la panique gagne les voisins (Contagion).
//   - Ce qu'elle dit aux autres systèmes (serveur) : OnCivilCede (braqué 6 s, il donne : S6, T06d), OnTemoinAppel (appel abouti :
//     piste T04b, avec sa source TEMOIN, CORPS_TROUVE, VU_VIGILE), OnCivilTue (S4 reçoit déjà SignalerMort), OnClientAuComptoir (S13).
//   - Les voitures des joueurs traversent les civils (leur capsule les ignore) : la foule juge le choc d'après la vitesse (bousculé,
//     renversé, tué : Foule.csv ; GAME_DESIGN §6).
//   - L'heure du jeu (horloge commune) : moins de monde la nuit, terrasses fermées, pas de client dans un commerce fermé.
//   - Les distributeurs (T06d D10) : un civil qui passe s'y arrête retirer, un à la fois, au rythme d'un retrait par 104 s.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PNJ/HotPointCivil.h"
#include "HotPointFoule.generated.h"

namespace HotPointAmbiance { struct FCarte; }
struct FHotPointCrime;
struct FStreamableHandle;

DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurCivilCede, AHotPointCivil* /*Civil*/, AActor* /*Bandit*/);
DECLARE_MULTICAST_DELEGATE_FourParams(FHotPointSurTemoinAppel, AHotPointCivil* /*Temoin*/, AActor* /*Auteur*/, const FVector& /*Lieu*/, FName /*Source*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FHotPointSurCivilTue, AHotPointCivil* /*Civil*/, AActor* /*Auteur*/);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurClientAuComptoir, AHotPointCivil* /*Client*/, FName /*Lieu*/, float /*DureeS*/);

/** Une ligne de trottoir : des points du milieu du trottoir, dans l'ordre */
struct FHotPointVoiePietons
{
	TArray<FVector> Points;
	/** Les voies qui continuent depuis chaque bout (0 : début, 1 : fin) : (voie, bout d'arrivée) ; vide : il fait demi-tour */
	TArray<TPair<int32, int32>> Suites[2];
};

/** Une place de scène : banc ou abribus */
struct FHotPointPlaceScene
{
	FVector Place = FVector::ZeroVector;
	float LacetDeg = 0.f;
	FName Groupe;
	TWeakObjectPtr<AHotPointCivil> Occupant;
};

UCLASS()
class UHotPointFoule : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointFoule* Get(const UObject* Contexte);

	// ---- Événements (serveur) ----
	FHotPointSurCivilCede OnCivilCede;
	FHotPointSurTemoinAppel OnTemoinAppel;
	FHotPointSurCivilTue OnCivilTue;
	FHotPointSurClientAuComptoir OnClientAuComptoir;

	// ---- Réglages (essais) ----
	/** Coupe ou remet la population automatique (les civils posés à la main restent) */
	void DefinirAuto(bool bOui) { bAuto = bOui; }
	bool EstAuto() const { return bAuto; }

	// ---- Les civils ----
	/** Serveur : fait apparaître un civil à `Ou` (sol), tourné de `LacetDeg` */
	AHotPointCivil* FaireApparaitre(FName Type, EHotPointRoleCivil Role, const FVector& Ou, float LacetDeg, FName Lieu = NAME_None);
	/** 27/12, serveur : un passant tiré au hasard descend d'une voiture à `Ou` (sol) */
	AHotPointCivil* FaireDescendre(const FVector& Ou, float LacetDeg);
	/** Serveur : le retire (recyclage) */
	void Retirer(AHotPointCivil* Civil);
	TArray<AHotPointCivil*> Civils() const;
	int32 NombrePassants() const;

	/** Essais de charge : un personnage posé par le serveur compte comme un joueur (14 joueurs simulés) */
	void AjouterJoueurFictifPourEssai(APawn* Pion) { JoueursFictifs.AddUnique(Pion); }

	/** Essais : un comptoir à clients posé à la main (le quartier gris n'a pas de repère CLIENT_1) */
	void AjouterComptoirPourEssai(FName Lieu, const FTransform& Place);
#if WITH_AUTOMATION_TESTS
	/** Avance seulement l'échéance des places du lieu. Tous les contrôles d'apparition restent actifs. */
	int32 AvancerClientsPourEssai(FName Lieu);
#endif
	int32 NombreComptoirs() const { return Comptoirs.Num(); }
	int32 NombreTerrasses() const { return Terrasses.Num(); }

	/** Coût au serveur de la foule et des cerveaux des civils [s], cumulé depuis le début (essais de charge) */
	static double CoutServeurS;

	/** Essais : une place de scène (banc, abribus) posée à la main ; un corps gardé moins longtemps ; des rencontres forcées */
	void AjouterScenePourEssai(const FVector& Place, float LacetDeg, FName Groupe);
	void DefinirCorpsPourEssai(float DureeCorpsS) { CorpsSEssai = DureeCorpsS; }
	void ForcerRencontresPourEssai() { Rencontres(1.f); }

	/** La densité du moment (par joueur) et le plafond (la nuit : moins de monde) */
	int32 CibleParJoueur() const;
	int32 Plafond() const;
	bool EstNuit() const;
	bool TerrassesOuvertes() const;

	/** « À terre ! » d'un bandit armé (GAME_DESIGN §6, TB1 QB7) : les civils à portée de voix qui le voient se couchent.
	 *  À brancher sur le cri du joueur (touche F) par la session des personnages ou de la banque ; renvoie combien obéissent. */
	int32 OrdreATerre(AActor* Bandit);

	/** Les personnages et voitures des joueurs (mis à jour chaque seconde) */
	const TArray<TWeakObjectPtr<APawn>>& Joueurs() const { return JoueursConnus; }
	/** Les voitures qui roulent : celles des joueurs et (08.15) celles des policiers IA, qui ne comptent pas pour « vu » */
	const TArray<TWeakObjectPtr<APawn>>& Voitures() const { return VoituresConnues; }

	// ---- Pour le cerveau des civils ----
	bool NavigationPrete() const;
	bool EntrerSurVoie(const FVector& Pres, int32& Voie, int32& Index, int32& Sens, FVector& Sortie) const;
	bool PointSuivant(int32& Voie, int32& Index, int32& Sens, FVector& Sortie);
	bool PointAuHasard(const FVector& Pres, float RayonCm, FVector& Sortie) const;
	bool PointLoin(const FVector& Depuis, const FVector& Direction, float DistanceCm, FVector& Sortie) const;
	int32 ReserverScene(AHotPointCivil* Civil, const FVector& Pres, float RayonCm, FVector& Place, float& LacetDeg, FName& Groupe);
	void LibererScene(int32 Indice, AHotPointCivil* Civil);

	void Contagion(AHotPointCivil* Source, const FVector& Lieu, AActor* Auteur);
	void TemoinAppel(AHotPointCivil* Temoin, AActor* Auteur, const FVector& Lieu, FName Source);
	/** Un commerce (comptoir à clients) à moins de `RayonCm` : où regarder sa vitrine */
	bool CommerceProche(const FVector& Pres, float RayonCm, FVector& Sortie) const;
	/** Un distributeur libre et en service à quelques mètres (T06d D10) : réservé pour ce civil, la place devant l'écran */
	AActor* ReserverDistributeur(AHotPointCivil* Civil, FVector& Place, float& LacetDeg);
	void LibererDistributeur(AActor* Machine, AHotPointCivil* Civil);
	/** Un corps (civil mort) à moins de `RayonCm`, ligne dégagée, pas encore vu par ce témoin */
	AActor* CorpsVisible(const AHotPointCivil* Temoin, float RayonCm, const TArray<TWeakObjectPtr<AActor>>& DejaVus) const;
	void CivilCede(AHotPointCivil* Civil, AActor* Bandit);
	void SurCivilMort(AHotPointCivil* Civil, AActor* Auteur);

	/** Les trottoirs et scènes chargés (essais) */
	const TArray<FHotPointVoiePietons>& GetVoies() const { return Voies; }
	const TArray<FHotPointPlaceScene>& GetScenes() const { return Scenes; }

	/** Une position est-elle vue par un joueur (champ de vision large et ligne dégagée) ? */
	bool EstVu(const FVector& Position) const;

	/** Lit le plan des trottoirs d'un texte JSON au format de Graphe_VilleNeuve.json (essais) */
	static TArray<FHotPointVoiePietons> LireTrottoirs(const FString& TexteJson);

	//~ Begin USubsystem / UTickableWorldSubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	//~ End interface

private:
	void Charger();
	void MettreAJourJoueurs();
	void Peupler(float DeltaS);
	void Recycler();
	void Rencontres(float Part = -1.f);
	/** Option de carte « ?PhotosCivils » (lanceur Tools/Essayer_civils.bat) : 5 scènes devant le joueur, une capture à chacune, puis le jeu se ferme */
	void PhotosCivils();
	void VerifierChocsVoitures();
	void Clients();
	void Serveurs();
	void SurCrime(const FHotPointCrime& Crime);
	TSharedPtr<HotPointAmbiance::FCarte> Quartiers;
	TMap<FName, TArray<FName>> SecteursParType;
	bool ChoisirType(const FVector& Ou, FName& Type);
	bool PointApparition(const FVector& Joueur, float MinCm, float MaxCm, FVector& Sortie, float& LacetDeg);
	FVector AuSol(const FVector& Point) const;
	double Heure() const;

	TArray<TWeakObjectPtr<AHotPointCivil>> Liste;
	TArray<TWeakObjectPtr<APawn>> JoueursConnus;
	TArray<TWeakObjectPtr<APawn>> VoituresConnues;
	TArray<TWeakObjectPtr<APawn>> JoueursFictifs;
	TArray<FHotPointVoiePietons> Voies;
	TArray<FHotPointPlaceScene> Scenes;
	/** Terrasses (centre et lacet) et leur serveur */
	TArray<TPair<FTransform, TWeakObjectPtr<AHotPointCivil>>> Terrasses;
	/** Comptoirs à clients : lieu, place du client, client en cours, prochaine venue */
	struct FComptoir
	{
		FName Lieu;
		FTransform Place;
		TWeakObjectPtr<AHotPointCivil> Client;
		double ProchainS = 0.0;
	};
	TArray<FComptoir> Comptoirs;
	TMap<TWeakObjectPtr<AHotPointCivil>, double> Morts;

	/** Distributeurs : la machine, le civil qui y retire, le dernier retrait d'un civil */
	struct FPlaceDistributeur
	{
		TWeakObjectPtr<AActor> Machine;
		TWeakObjectPtr<AHotPointCivil> Occupant;
		double DernierRetraitS = -1.0e9;
	};
	TArray<FPlaceDistributeur> PlacesDistributeurs;
	/** Voitures des joueurs : leur position au pas d'avant (choc balayé) ; civils déjà heurtés (une fois par passage) */
	TMap<TWeakObjectPtr<APawn>, FVector> PositionsVoitures;
	TMap<TWeakObjectPtr<AHotPointCivil>, double> DerniersChocs;
	/** Animations, corps, sons : préchargés au début de la partie (pas de chargement pendant le jeu) */
	TSharedPtr<FStreamableHandle> Prechargement;
	float CorpsSEssai = -1.f;
	int32 PhotoEtape = -1;
	double PhotoT0 = 0.0;
	bool bPhotosVu = false;
	bool bPhotosActif = false;
	TArray<TWeakObjectPtr<AHotPointCivil>> PhotoCivils;

	FDelegateHandle HCrime;
	bool bCharge = false;
	bool bAuto = true;
	double DebutS = -1.0;
	double ProchainPasS = 0.0;
	double ProchainesRencontresS = 0.0;
	float Credit = 0.f;
	FRandomStream Tirage;
};
