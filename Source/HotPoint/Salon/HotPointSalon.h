// Le salon d'un joueur (S14 salon, fiche TASKS/TL1-salon-boutique.md ; GAME_DESIGN §7 point 6) : ses niveaux, son argent sale et propre,
// sa réserve (ce qu'il a acheté ou extrait), son garage et son choix pour la prochaine partie.
//
// C'est un composant de l'état du joueur (APlayerState), posé par le serveur (UHotPointSalons). Le serveur décide de tout :
//   - acheter (niveau du camp, prix, monnaie, camp de l'article) ; remettre en état une voiture abîmée (10 % du prix) ;
//   - choisir (l'article est possédé, le plafond de valeur du niveau est respecté) ;
//   - au départ en partie, sur le premier personnage du joueur : l'arme de l'emplacement 2, le gilet et ses plaques, les soins et outils
//     dans le sac, les munitions, et sa voiture posée à côté de lui ; ce qui est risqué quitte la réserve (TL1 L6) ;
//   - la sauvegarde : celle de Narrative Pro (INarrativeSavableComponent ; UNarrativeSaveSubsystem::CreateActorRecord/LoadActorFromRecord,
//     un UNarrativeSave par joueur), écrite après chaque changement.
// Le contenu n'est envoyé qu'au propriétaire (COND_OwnerOnly) ; le client ne fait que demander (RPC).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economie/HotPointEconomie.h"
#include "NarrativeSavableComponent.h"
#include "Weapons/HotPointMods.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointSalon.generated.h"

class AHotPointVoiture;
struct FHotPointArticle;
struct FHotPointXpPartie;
struct FHotPointLigneBilan;
class APlayerController;

/** Une ligne de la réserve : un article de Data/Boutique.csv et sa quantité */
USTRUCT()
struct FHotPointStock
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Article;

	UPROPERTY(SaveGame)
	int32 Quantite = 0;

	/** Une voiture détruite ou saisie : à remettre en état avant de la reprendre (TL1 L7) */
	UPROPERTY(SaveGame)
	bool bAbimee = false;

	/** T104 : pourquoi elle est arrêtée (abîmée, à la fourrière, moteur cassé) : le prix de la remise en état en dépend */
	UPROPERTY(SaveGame)
	EHotPointEtatGarage Etat = EHotPointEtatGarage::Bonne;

	/** T104 : le joueur l'assure (choisi au garage) ; couverte : elle l'était quand c'est arrivé */
	UPROPERTY(SaveGame)
	bool bAssuree = false;
	UPROPERTY(SaveGame)
	bool bCouverte = false;

	/** T103 : parties à jouer avant qu'elle soit livrée (0 : elle est là) */
	UPROPERTY(SaveGame)
	uint8 Attente = 0;
};

/** Ce que le joueur emporte dans sa prochaine partie */
USTRUCT()
struct FHotPointChoixSalon
{
	GENERATED_BODY()

	/** L'arme à feu de l'emplacement 2 (un article ARME ; vide : le pistolet du kit) */
	UPROPERTY(SaveGame)
	FName Arme;

	/** Un article GILET (vide : aucun ; la police reçoit son gilet de service) */
	UPROPERTY(SaveGame)
	FName Gilet;

	/** Plaques renforcées posées sur le gilet (article PLAQUE_RENFORCEE) */
	UPROPERTY(SaveGame)
	int32 Plaques = 0;

	/** Soins, outils, munitions, plaques de rechange : article et nombre */
	UPROPERTY(SaveGame)
	TArray<FHotPointStock> Objets;

	/** Un article VOITURE du garage (vide : la voiture de départ) */
	UPROPERTY(SaveGame)
	FName Voiture;

	/** TL3 : la poche sûre (GD §7.3) : un soin ou un outil qui revient même après une arrestation ou la fin de la partie */
	UPROPERTY(SaveGame)
	FName PocheSure;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointSalon : public UActorComponent, public INarrativeSavableComponent
{
	GENERATED_BODY()

public:
	UHotPointSalon();

	/** Le salon d'un joueur (son état, son contrôleur, son personnage ou sa voiture) */
	static UHotPointSalon* De(const AActor* Acteur);

	// ---- Lecture (serveur et propriétaire) ----
	int32 GetNiveau(bool bPolice) const { return bPolice ? NiveauPolice : NiveauVoleur; }
	int32 GetArgentSale() const { return ArgentSale; }
	int32 GetArgentPropre() const { return ArgentPropre; }
	/** T01 : l'XP de carrière d'un camp (le niveau en découle : Data/Progression.csv) */
	int64 GetXp(bool bPolice) const { return bPolice ? XpPolice : XpVoleur; }
	const TArray<FHotPointStock>& GetReserve() const { return Reserve; }
	const TArray<TObjectPtr<AHotPointVoiture>>& GetClesGarage() const { return ClesGarage; }
	const FHotPointChoixSalon& GetChoix() const { return Choix; }
	/** Combien d'exemplaires de cet article le joueur possède (le kit : toujours 1) */
	int32 Possede(FName Article) const;
	bool EstAbimee(FName Article) const;
	/** La valeur du choix (prix d'achat de ce qui est risqué ; ni le kit ni la voiture) */
	int32 ValeurChoix(const FHotPointChoixSalon& Quoi) const;
	/** Le plafond de valeur du joueur dans son camp */
	int32 Plafond() const;
	bool EstPolicier() const;
	/** Retour en jeu (05.7 bis) : le choix retenu pour la prochaine réapparition (serveur et propriétaire) */
	const FHotPointChoixSalon& GetChoixRetour() const { return ChoixRetour; }
	bool EstChoixRetourRetenu() const { return bChoixRetour; }
	/** Le dernier refus ou la dernière réussite (affiché par l'écran du salon) */
	const FString& GetMessage() const { return Message; }
	bool EstProfilLu() const { return bProfilLu; }

	// ---- Demandes du joueur (envoyées au serveur) ----
	void DemanderAchat(FName Article);
	void DemanderChoix(const FHotPointChoixSalon& NouveauChoix);
	void DemanderRemiseEnEtat(FName Article);
	/** « Lancer » : le choix est vérifié et retenu pour le prochain départ en partie */
	void DemanderLancer();
	bool EstDepartDemande() const { return bDepartDemande; }

	/** Retour en jeu du voleur (05.7 bis ; fiche 05 (n)) : le choix dans la réserve, seulement pendant l'écran de retour */
	void DemanderChoixRetour(const FHotPointChoixSalon& NouveauChoix);

	// ---- Serveur seulement ----
	/** 05.7 bis : retient le choix du retour (refusé hors de l'écran de retour, pour un policier, avec une voiture, ou par les règles du salon) */
	bool ServeurChoisirRetour(const FHotPointChoixSalon& NouveauChoix, FString* Raison = nullptr);
	/** 05.7 bis : à la réapparition, donne le choix retenu, sinon le dernier donné, sinon rien (kit de base) ; retiré de la réserve */
	bool ServeurDonnerRetour(APawn* Personnage);
	void ServeurMarquerRetourADonner() { bRetourADonner = true; }
	bool EstRetourADonner() const { return bRetourADonner; }
	int32 GetNbRefusRetour() const { return NbRefusRetour; }
	/** Une voiture : son prix, ses papiers, et la livraison immédiate si bExpress (T103) */
	bool ServeurAcheter(FName Article, FString* Raison = nullptr, bool bExpress = false, bool bGuichet = false);
	/** T103, T105 : revend un exemplaire de la réserve ou une voiture du garage, dans la monnaie de l'achat */
	bool ServeurRevendre(FName Article, FString* Raison = nullptr);
	/** T104 : assure cette voiture, ou arrête de l'assurer */
	bool ServeurAssurer(FName Article, bool bAssurer, FString* Raison = nullptr);
	/** T103 : une partie de plus de jouée : les voitures commandées se rapprochent */
	void ServeurAvancerLivraisons();
	/** T102 à T107 : la seule facture de la partie. Gain : ce que le receleur a payé (voleur) ou ce qu'il a saisi (policier).
	 *  Rend ce qui entre vraiment dans sa poche ; jamais négatif, jamais un sou de pris sur ses économies */
	int32 ServeurFacturer(bool bPolice, int32 Gain, const FHotPointXpPartie& Feuille, const FHotPointLigneBilan* Ligne, bool bVraiePartie);
	/** Essais : fait comme si cette voiture sortait en ville (sans personnage ni carte) */
	void ServeurEssaiSortie(FName Voiture);
	const TArray<FHotPointLigneFacture>& GetFacture() const { return Facture; }
	int32 GetGainNet() const { return GainNet; }
	bool ServeurChoisir(const FHotPointChoixSalon& NouveauChoix, FString* Raison = nullptr);
	bool ServeurRemettreEnEtat(FName Article, FString* Raison = nullptr);

	// ---- T16 : l'atelier d'armes (HotPointSalonAtelier.cpp) ----
	const TArray<FHotPointMontage>& GetMontages() const { return Montages; }
	/** Les accessoires montés sur cette arme (Data/Armes.csv), dans son camp */
	TArray<FName> ModsDe(FName Arme) const;
	/** Combien d'accessoires par arme son établi permet (0 : pas d'établi) */
	int32 PlacesEtabli() const;
	bool PossedeArme(FName Arme) const;
	bool PeutMonter(FName Arme, FName Mod, FString& Pourquoi) const;
	bool ServeurMonter(FName Arme, FName Mod, FString* Raison = nullptr);
	bool ServeurDemonter(FName Arme, FName Mod, FString* Raison = nullptr);
	bool ServeurLancer(FString* Raison = nullptr);
	/** Le départ en partie : donne le choix à ce personnage, une fois, seulement si le joueur a lancé depuis le salon ; faux sinon */
	bool ServeurAppliquer(APawn* Personnage);
	bool EstApplique() const { return bApplique; }
	AHotPointVoiture* GetVoitureDePartie() const;
	/** L'article de la voiture avec laquelle il part : celle de son choix, sinon celle de départ de son camp */
	const FHotPointArticle* VoiturePourPartir() const;
	/** L'extraction (T10b) rend ce qui a été sorti de la partie : articles et quantités */
	void ServeurRendre(const TArray<FHotPointStock>& Rendus);
	/** Fin de partie : la voiture du joueur au moteur cassé passe « abîmée » */
	void ServeurFinDePartie();
	/** La voiture de partie du joueur est saisie ou détruite : à remettre en état (sauf la voiture de départ) */
	void ServeurVoitureAbimee(EHotPointEtatGarage Etat = EHotPointEtatGarage::Detruite);
	/** Argent et niveaux (extraction, progression ; commande d'essai HotPoint.Salon.Donner) */
	void ServeurDonnerArgent(int32 Sale, int32 Propre);
	void ServeurDefinirNiveau(bool bPolice, int32 Niveau, bool bSauver = true);
	/** T22 : « Partir et revenir » : le voleur repart du niveau 1, argent de départ, sans ce qui s'achète pour un voleur ; la police ne bouge pas */
	void ServeurRepartirVoleur();
	/** T01 (06.7, 05.6) : la fin de partie écrite au profil par le serveur : XP du camp (niveau recalculé), argent (voleur : sale ;
	 *  police : propre, gagné en service, GD §7) ; enregistré tout de suite. Rien ne vient du client. */
	void ServeurEcrireFinDePartie(bool bPolice, int32 Xp, int32 Dollars);
	/** Sauvegarde Narrative Pro : écrit / relit le profil de ce joueur (faux si rien n'a été relu : nouveau joueur) */
	bool ServeurSauver();
	bool ServeurCharger();
	/** Remet un profil neuf (essais) */
	void ServeurProfilNeuf();

	// ---- TL3 (19/12) : le lobby, le départ équipé, ce qui revient (HotPointSalonDepart.cpp) ----

	/** Ce que cet article lui coûte (T13 : Carnet d'adresses) */
	int32 PrixPour(const FHotPointArticle& Article) const;
	/** T103 : ce qu'il paie vraiment : le prix, et pour une voiture les papiers et l'express */
	int32 Facturer(const FHotPointArticle& Article, bool bExpress = false) const;
	/** Ce qu'il en tirerait en la revendant (0 : ne se revend pas) */
	int32 PrixRevente(FName Article) const;
	int32 PrixReparation(FName Article) const;
	const FHotPointStock* EnReserve(FName Article) const;
	/** Le kit gratuit de son camp, avec ce que sa planque et ses compétences y ajoutent */
	TMap<FName, int32> KitOffert() const;
	/** Cases du sac prises par le kit et ce choix ; Places : combien il y en a */
	int32 CasesSac(const FHotPointChoixSalon& Quoi, int32* Places = nullptr) const;
	/** Prend (+) ou pose (-) un article : un écart, pas la liste entière (deux clics rapides à 100 ms ne s'effacent pas) */
	bool ServeurEquiper(FName Article, int32 Delta, FString* Raison = nullptr);
	/** Un soin ou un outil dans la poche sûre (vide : rien) */
	bool ServeurDefinirPocheSure(FName Article, FString* Raison = nullptr);
	/** Le camp a changé : chaque camp garde son propre équipement préparé */
	void ServeurAlignerCamp();
	/** Retour au lobby : reprend l'équipement du dernier départ, dans la limite de ce qu'il possède encore */
	void ServeurReprendreDernier();
	/** Départ du joueur neuf : exactement son choix, une fois ; faux tant que son personnage n'est pas prêt */
	bool ServeurEquiperJoueur(APawn* Personnage);
	/** 2e vie du policier : le même équipement (rien n'est perdu) */
	void ServeurReequiperPolicier(APawn* Personnage);
	/** T36 : l'armoire du commissariat rend ce qui lui manque de son départ (soins, gilet, outils) ; rend le nombre d'objets donnés */
	int32 ServeurReprendreArmoire(APawn* Personnage, bool bSoins, bool bGilet, bool bOutils);
	/** À chaque passage du serveur : met en main l'arme choisie */
	void ServeurSuivreArme(APawn* Personnage);
	/** Parti par l'extraction : ce qu'il porte encore revient dans sa réserve (moins le kit gratuit) */
	void ServeurRendreEquipement(APawn* Personnage);
	/** Mort, arrêté ou pas sorti : tout est perdu sauf la poche sûre (le policier ne perd rien) */
	void ServeurPerdreEquipement(APawn* Personnage);
	const TArray<FHotPointStock>& GetRendus() const { return RendusFin; }
	const TArray<FHotPointStock>& GetPerdus() const { return PerdusFin; }
	/** Essais : ce qu'il a vraiment sur lui (mains, gilet, sac) et la distance de sa voiture [m] (-1 : aucune) */
	FString DecrireSurLui(const APawn* Personnage) const;
	float DistanceVoiture(const APawn* Personnage) const;
	const TArray<FHotPointStock>& GetEmportes() const { return Emportes; }

	/** La case de sauvegarde de ce joueur */
	FString CaseSauvegarde() const;

	//~ INarrativeSavableComponent
	virtual void PrepareForSave_Implementation() override;
	virtual void Load_Implementation() override;
	//~ UActorComponent
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Server, Reliable)
	void RpcAcheter(FName Article);

	UFUNCTION(Server, Reliable)
	void RpcChoisir(const FHotPointChoixSalon& NouveauChoix);

	UFUNCTION(Server, Reliable)
	void RpcRemettreEnEtat(FName Article);

	UFUNCTION(Server, Reliable)
	void RpcLancer();
	/** Serveur : une demande de sa machine à refuser : il est en ville (la boutique et la réserve sont au salon), ou il en envoie trop */
	bool RefuserDemande();
	double FenetreDemandesS = 0.0;
	int32 DemandesDansFenetre = 0;
	/** Son fichier de profil, choisi à son arrivée : changer de nom en route ne donne pas celui d'un autre */
	FString CaseFigee;

	UFUNCTION(Server, Reliable)
	void RpcChoisirRetour(const FHotPointChoixSalon& NouveauChoix);

	/** Les règles du choix (possédé, camp, abîmé, plaques, plafond) : salon et retour en jeu ; faux et la raison sinon */
	bool Verifier(const FHotPointChoixSalon& Quoi, FString& Pourquoi) const;

	/** T16 : les accessoires montés sur chaque arme */
	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointMontage> Montages;
	/** Les armes montées emportées dans la partie en cours (voleur) : perdues si elles ne sortent pas */
	TArray<FName> MontagesSortis;
	void PoserAccessoires(APawn* Personnage, FName ArmeChoisie);
	void PerdreMontages(const TArray<FName>& Gardees);
	void DemonterTout(FName Arme);

	void Ajouter(FName Article, int32 Quantite);
	bool Retirer(FName Article, int32 Quantite);
	void Repondre(bool bReussi, const FString& Texte, FString* Raison);
	friend class UHotPointSalons;
	friend class AHotPointVoiture;
	/** Chaque joueur ne reçoit que ses propres clés, jamais l'identité des autres groupes. */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<AHotPointVoiture>> ClesGarage;
	bool PoserVoiture(APawn* Personnage, const FTransform& Place);
	void DonnerArme(APawn* Personnage, FName Arme);
	/** T104 : l'état de sa voiture de partie, noté quand il quitte la ville ; ensuite, ce qui lui arrive ne le regarde plus */
	void ServeurFigerVoiture();

	UPROPERTY(Replicated, SaveGame)
	int32 NiveauVoleur = 1;

	UPROPERTY(Replicated, SaveGame)
	int32 NiveauPolice = 1;

	UPROPERTY(Replicated, SaveGame)
	int32 ArgentSale = 0;

	/** T01 : XP de carrière par camp (on évolue dans chaque camp, GD §3) */
	UPROPERTY(Replicated, SaveGame)
	int64 XpVoleur = 0;

	UPROPERTY(Replicated, SaveGame)
	int64 XpPolice = 0;

	UPROPERTY(Replicated, SaveGame)
	int32 ArgentPropre = 0;

	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointStock> Reserve;

	UPROPERTY(Replicated, SaveGame)
	FHotPointChoixSalon Choix;

	/** Le joueur a lancé depuis le salon : son choix sera donné à son premier personnage en partie */
	UPROPERTY(Replicated, SaveGame)
	bool bDepartDemande = false;

	UPROPERTY(Replicated)
	FString Message;

	/** Version de la sauvegarde (changements de format) */
	UPROPERTY(SaveGame)
	int32 VersionProfil = 1;

	/** 05.7 bis : le choix de l'écran de retour, pas encore donné (rien n'est retiré de la réserve avant le don) */
	UPROPERTY(Replicated)
	FHotPointChoixSalon ChoixRetour;

	UPROPERTY(Replicated)
	bool bChoixRetour = false;

	/** Le dernier choix donné au retour dans cette partie (repris s'il ne choisit rien) */
	FHotPointChoixSalon DernierRetour;
	bool bDernierRetour = false;
	bool bRetourADonner = false;
	int32 NbRefusRetour = 0;

	// ---- TL3 ----
	void ServeurEcourterChoix();
	/** T22 : les places de sac gagnées par la carrière, une fois par personnage */
	void AgrandirSac(APawn* Personnage) const;
	/** T13, T15 : les pansements offerts en plus du kit, et la vie pleine (ses compétences la montent) */
	void DonnerOfferts(APawn* Personnage) const;
	void DonnerMains(APawn* Personnage, const FHotPointChoixSalon& Quoi);
	void DonnerEquipement(APawn* Personnage, const FHotPointChoixSalon& Quoi, bool bRetirer, TArray<FHotPointStock>* Donnes);
	/** L'équipement préparé de l'autre camp */
	UPROPERTY(SaveGame)
	FHotPointChoixSalon ChoixAutreCamp;
	UPROPERTY(SaveGame)
	bool bChoixDePolice = false;
	/** Le dernier départ : repris au retour au lobby (même après un rechargement de la carte) */
	UPROPERTY(SaveGame)
	FHotPointChoixSalon DernierDepart;
	UPROPERTY(SaveGame)
	bool bDernierDepart = false;
	UPROPERTY(SaveGame)
	bool bDernierDepartPolice = false;
	/** Sorti de la réserve au départ ; puis ce qui est revenu et ce qui est perdu */
	TArray<FHotPointStock> Emportes, RendusFin, PerdusFin;
	TArray<FHotPointLigneFacture> Facture;
	int32 GainNet = 0;
	bool bGiletAbime = false;
	bool bVoitureFigee = false;
	/** Policier : ce qui est arrivé à sa voiture de service pendant cette partie (retenu sur sa solde, elle reste à lui) */
	EHotPointEtatGarage EtatService = EHotPointEtatGarage::Bonne;
	FName PocheEmportee;
	bool bEquipementClos = false;
	FName ArmeVoulue;
	int32 EssaisArme = 0;

	bool bProfilLu = false;
	bool bApplique = false;
	/** Le personnage du joueur au moment de « Lancer » : le choix va au personnage SUIVANT (celui qui entre en partie) */
	TWeakObjectPtr<APawn> PionAuLancer;
	TWeakObjectPtr<AHotPointVoiture> VoitureDePartie;
	FName ArticleVoitureDePartie;
};

/** Serveur : pose le salon sur chaque joueur, relit son profil, l'équipe au départ en partie, marque sa voiture saisie */
UCLASS()
class UHotPointSalons : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointSalons* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Le salon de cet état de joueur (posé et relu s'il ne l'était pas) */
	UHotPointSalon* Assurer(APlayerState* Etat);

	/** Uniquement depuis la borne du commissariat, à pied. */
	void DemanderService(APawn* Pion);

private:
	void SurVoitureSaisie(AActor* Voiture, AActor* Conducteur);
	/** Phase des forces (S10) : à la fin de la partie (45:00), chaque voiture de partie au moteur cassé passe « abîmée » */
	void SurPhase(uint8 Phase);

	/** Une attribution par identité et par monde, même après destruction ou réanimation. */
	struct FDepart
	{
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		FName Article;
		TWeakObjectPtr<APlayerState> Titulaire;
	};
	TMap<FString, FDepart> Departs;
	TMap<TWeakObjectPtr<APlayerState>, int32> Tentatives;
	TMap<int32, FTransform> Entrees;
	void PreparerDepart(APlayerState* Etat, UHotPointSalon* Salon);
	void ActualiserCles();

	FDelegateHandle HSaisie;
	FDelegateHandle HPhase;
	FDelegateHandle HReapparition;
	float Attente = 0.f;
};
