// L'interface de jeu à pied, À NOUS (session Joueur, 14/11 ; GAME_DESIGN.md §18 ; dessin officiel du QG copié dans
// Docs/Style/interface_officielle_1411 : c'est lui qui fait foi). Demande du créateur : « exploite les bordures des écrans au maximum ».
//   - Un seul écran dessiné par notre code (Slate), posé sur le jeu : bouclier et vie en bas à gauche, endurance en bas au centre,
//     munitions et cases d'armes en bas à droite, boussole en haut au centre, mini-carte ronde et quartier en haut à droite, viseur.
//     Chaque bloc est ancré à son bord et mis à l'échelle de la hauteur de l'écran (dessin de 1600 × 900) : 1600 × 900 comme 3440 × 1440.
//   - AUCUNE FAUSSE DONNÉE : un bloc sans vraie valeur n'est pas dessiné (pas de gilet : pas de barre bleue ; équipe, chrono, argent :
//     pas encore branchés sur ce joueur, donc absents). La CHALEUR est branchée depuis le 15/11 (notre état de joueur, le serveur décide).
//   - Les valeurs viennent d'un ADAPTATEUR (FHotPointEtatInterface, rempli par LireLaBase) : aujourd'hui il lit le joueur du pack
//     RPG_Engine (sa vie, son arme en main, ses compteurs de munitions) et notre endurance ; l'interface du pack est repliée.
//     Si la base du joueur change, seul l'adaptateur est à réécrire. Choix de méthode conseillé par le chef (14/11), retenu.
//   - Polices : le dessin demande Barlow et Barlow Condensed ; elles ne sont pas dans le projet : on prend Roboto et Roboto Bold
//     Condensed du moteur (les plus proches déjà là), en attendant l'accord du créateur pour les ajouter.
// Jeux de référence du dessin : Fortnite, Apex Legends, Call of Duty: Warzone, The Finals (GAME_DESIGN.md §18).

#pragma once

#include "CoreMinimal.h"
#include "Partie/HotPointPartieTypes.h"
#include "Styling/SlateBrush.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/HotPointEcranCorps.h"
#include "UI/HotPointEcranRegles.h"
#include "UI/HotPointGrandeCarte.h"
#include "HotPointInterfaceJeu.generated.h"

class SWidget;
class UMaterialInstanceDynamic;
class UUserWidget;
class APawn;

/** T01 : un point d'extraction ouvert à l'écran (place : part de l'écran ; au bord s'il est hors champ) */
struct FHotPointMarqueExtraction
{
	FString Texte;
	FString Detail;
	FVector2f Position = FVector2f(0.5f, 0.5f);
	bool bZone = false;
	bool bEnCours = false;
	/** T89 : sur la carte (touche M) : son nom, sa place [cm], ce qu'il lui reste */
	FString Nom;
	FVector2D PlaceCm = FVector2D::ZeroVector;
	int32 ResteS = 0;
	EHotPointGenreSortie Genre = EHotPointGenreSortie::Depart;
	/** À l'écran, seule la plus proche (et celle où quelqu'un part) ; toutes sont sur la carte */
	bool bEcran = true;
};

/** Tout ce que l'interface affiche, à un instant ; rempli par l'adaptateur de la base du joueur */
struct FHotPointEtatInterface
{
	bool bValide = false;

	float Vie = 0.f;
	float VieMax = 100.f;
	/** Le gilet porté : BouclierMax = 0 sans gilet (pas de barre) */
	float Bouclier = 0.f;
	float BouclierMax = 0.f;

	/** Endurance : ReserveEndurance = 0 si notre jeu ne la tient pas pour ce joueur (pas de barre) */
	float Endurance = 0.f;
	float ReserveEndurance = 0.f;
	bool bEssouffle = false;
	/** Opacité de la barre d'endurance (elle disparaît 2 s après être revenue pleine) */
	float EnduranceVisible = 0.f;

	bool bArmeEnMain = false;
	int32 Chargeur = 0;
	int32 ChargeurMax = 0;
	int32 Reserve = 0;
	/** Avancée du rechargement de 0 à 1 ; négative hors rechargement */
	float Rechargement = -1.f;
	/** Les cases d'armes : 0 = arme longue (touche 1), 1 = arme de poing (touche 2) ; -1 : aucune en main */
	int32 CaseActive = -1;
	int32 NombreArmes = 0;
	/** T11 : il porte une arme principale (case 1) ; sinon seul le pistolet est dessiné */
	bool bArmePrincipale = true;
	/** T11 : son arme principale se tient comme une arme de poing (dessin de la case 1) */
	bool bPrincipalePoing = false;
	/** T11 : il regarde dans une lunette (elle couvre l'écran) */
	bool bLunette = false;
	/** Grenades : négatif si la valeur n'est pas connue (pas de case) */
	int32 Grenades = -1;

	/** Famille de l'arme en main : 0 aucune, 1 arme longue, 2 arme de poing (forme du réticule) */
	int32 Famille = 0;
	/** Dispersion du tir à cet instant [degrés] (Data/Armes_Tir.csv) : elle ouvre et referme le réticule */
	float DispersionDeg = 0.f;
	/** Vrai si l'ouverture vient du modèle d'arme : elle est alors dessinée à l'échelle vraie de l'écran (champ de vision du moment) */
	bool bReticuleDuModele = false;
	float ChampDeg = 90.f;
	bool bVisee = false;
	/** En visée dans le viseur de l'arme (vue à la première personne) : le réticule est caché */
	bool bDansLeViseur = false;
	/** Marque de touche : 1 au moment où un tir porte, 0 quand elle a disparu */
	float MarqueTouche = 0.f;
	/** La dernière marque est une touche à la tête (jugée par le serveur) : dessinée en rouge */
	bool bMarqueTete = false;
	/** La dernière marque est une mise à terre (fiche 02 (m)) : plus grande, rouge, plus longue, avec son propre son */
	bool bMarqueATerre = false;
	/** Les balles reçues (fiche 02 (m)) : angle vers le tireur par rapport au regard [radians, 0 devant, positif à droite] et force 1 → 0 */
	TArray<FVector2f> CoupsRecus;

	/** L'invite d'une action (« E (maintenir) — Voler la voiture ») ; vide : rien. Avancée du maintien de 0 à 1, négative : pas de barre */
	FString Invite;
	float InviteAvancee = -1.f;
	/** 07.8, 07.9 : la carte d'état du corps (à terre, plaqué, menotté, un geste sur moi) ; 07.10 : les étiquettes des corps */
	FHotPointEcranCorps Corps;
	TArray<FHotPointEtiquetteCorps> Etiquettes;

	/** 01.1 : le bandeau de la partie sous la boussole, calculé depuis l'heure du serveur (le même chez tous) ; vide hors partie */
	FString Chrono;
	FString MomentTexte;
	FString Prochain;
	/** Le compteur des camps (« VOLEURS 5/7 », « POLICE 7/7 ») ; négatif : pas encore connu */
	int32 VoleursEnJeu = -1;
	int32 VoleursPlaces = 7;
	int32 PoliceDebout = -1;
	int32 PolicePlaces = 7;
	/** 01.3 : ses vies, envoyées par le serveur sur son canal privé ; négatif : pas encore connues */
	FString Guichet;
	FString Service;
	int32 Vies = -1;
	int32 ViesMax = 4;
	/** 07.6 : la balance (dollars extraits par les voleurs contre compteur de la police), lue sur le compteur répliqué */
	int32 BalanceVoleurs = 0;
	int32 BalancePolice = 0;
	/** T86 : l'opacité de chaque bloc et le seul message à l'écran (UI/HotPointEcranRegles) */
	FHotPointOpacites Opa;
	FHotPointMessageEcran Message;
	float MessageOpacite = 0.f;
	/** Annonces du serveur déjà passées au message (07.7) */
	int32 AnnoncesVues = 0;
	/** Le canal de partie lu la dernière fois (un nouveau canal : rien de l'ancien n'est rejoué) */
	TWeakObjectPtr<const UObject> CanalVu;
	int32 DernieresViesRecues = 0;

	// 07.20 bis : l'écran « Retour en jeu : choisis dans ta réserve » (règle et vérification : le serveur, 05.7 bis ; minuteur : 01.4 bis)
	bool bRetour = false;
	/** Secondes avant la réapparition d'office, avant que « Valider » prenne effet */
	float RetourReste = 0.f;
	float RetourValiderDans = 0.f;
	bool bRetourValide = false;
	/** Les lignes : un article emportable de sa réserve, le nombre possédé, coché ou non (le kit de base, toujours donné, n'est pas une ligne) */
	TArray<FName> RetourArticles;
	TArray<FString> RetourNoms;
	TArray<int32> RetourNb;
	TArray<int32> RetourPrix;
	/** Durée totale de l'écran (ouverture → réapparition d'office) */
	float RetourTotal = 20.f;
	TArray<bool> RetourCoches;
	int32 RetourCurseur = 0;
	int32 RetourValeur = 0;
	int32 RetourPlafond = 0;
	FString RetourMessage;
	bool bRetourRetenu = false;
	/** Fondu de sortie de l'écran (≤ 2 s, fiche 07 (q)) */
	float RetourFondu = 0.f;
	/** Après un choix fait ici : le temps laissé au serveur pour répondre avant que l'écran ne recopie son choix retenu */
	float RetourAttente = 0.f;

	/** 02.30 (GD §9 bis) : voleur mort en attente de réanimation : l'écran (prix, médecins, qui il regarde) ; tout vient du serveur */
	bool bAttenteReanimation = false;
	/** GD §9 bis : les médecins clandestins sur la mini-carte (voleurs seulement) : position [cm] et état (0 ouvert, 1 occupé, 2 fermé) */
	TArray<FVector> MedecinsCarte;
	TArray<uint8> MedecinsCarteEtat;
	/** Les mêmes, placés sur la mini-carte : décalage depuis son centre, en part du diamètre (au-delà de 0,5 : posés sur le bord) */
	TArray<FVector2f> MedecinsCarteOff;
	/** Un complice attend une réanimation : les médecins ressortent sur la carte */
	bool bComplicesAttendent = false;
	/** GD §9 bis « RENFORT » : son bonus [%] (0 : aucun), décidé par le serveur */
	int32 RenfortPct = 0;
	bool bReanimationFinie = false;
	bool bOnMeReanime = false;
	int32 ReanimationPrix = 0;
	FString ReanimationRegarde;
	TArray<FString> ReanimationMedecins;
	/** Sa demande de réanimation envoyée (E tenu près d'un médecin) */
	bool bReanimationDemandee = false;
	/** Sa vue suivait un autre joueur (spectateur) : secondes restantes pour rendre la caméra de son personnage au retour */
	bool bVueSpectateur = false;
	float VueRetourS = 0.f;

	/** Banc d'essai du corps : le nom du réglage de saut en service (vide : rien à afficher) */
	FString ReglageCorps;
	/** Repère de la voiture de départ la plus proche dont on a les clés. */
	FString NomGarage;
	FVector2f PositionGarage = FVector2f::ZeroVector;
	int32 DistanceGarageM = 0;
	/** 07.11 / 07.12 : les points chauds reçus du serveur sur la mini-carte : décalage depuis son centre et rayon (part du diamètre),
	 *  couleur du palier pâlie par l'âge, lieu exact (police) */
	TArray<FVector2f> PisteOff;
	TArray<float> PisteRayon;
	TArray<FLinearColor> PisteTeinte;
	TArray<bool> PisteLieu;
	/** 07.12 (police) : le fil écrit du central, 4 appels au plus, les plus frais en haut */
	TArray<FString> FilCentral;
	/** 07.11 (voleur) : ce qui l'a trahi, tant que son point chaud existe (vide : rien) */
	FString Trahi;
	/** L'interrupteur du modèle d'arme (F7) : « nouveau, avec dispersion » ou « ancien » ; vide sans le modèle */
	FString ReglageTir;
	/** 29/11 : au volant, la conduite en service (F12 : nouvelle ou d'avant) ; vide à pied */
	FString ReglageConduite;

	/** Le joueur conduit une de nos voitures : boussole, carte, chaleur, vie et gilet restent ; cases d'armes, munitions, réticule et
	 *  endurance sont retirés (le tableau de bord de la voiture garde son coin, en bas à droite) */
	bool bAuVolant = false;

	/** Cap de la vue [degrés, 0 = nord (axe X du monde), 90 = est] */
	float Cap = 0.f;
	/** Cap du personnage, pour la flèche de la mini-carte */
	float CapPerso = 0.f;
	FString Quartier;
	/** La chaleur du joueur (0 à 100, 4 paliers de 25) : -1 tant que ce joueur n'a pas notre état de joueur (pas de barre) */
	float Chaleur = -1.f;
	/** 03.5 / 07.11 (voleur) : recherché, posture (« armé » / « à interpeller »), barre « Se faire oublier » de 0 à 1 */
	bool bRecherche = false;
	bool bArme = false;
	float Oubli = 0.f;
	/** 03.5 / 07.11 (voleur) : jauge de repérage du policier IA qui le repère (0 : personne) et son angle par rapport au regard
	 *  [radians, 0 devant, positif à droite] */
	float Reperage = 0.f;
	float ReperageAngle = 0.f;
	/** T27 : les sons entendus : leur nom, leur angle par rapport au regard [radians] et leur éclat (1 : à l'instant, 0 : effacé) */
	struct FSonIci { FString Nom; float Angle = 0.f; float Eclat = 0.f; };
	TArray<FSonIci> SonsEntendus;
	/** T28 : les dossiers, pendant que le policier tient la touche du carnet */
	struct FDossierIci { FString Titre; TArray<FString> Lignes; bool bIdentifie = false; };
	TArray<FDossierIci> Dossiers;
	bool bCarnetOuvert = false;
	/** T49 : l'anneau de clés, pendant que la touche est tenue */
	struct FCleIci { FString Nom, Usages; bool bSure = false; };
	TArray<FCleIci> Cles;
	bool bTrousseau = false;
	int32 PlacesCles = 0;
	int32 ChoixCle = 0;
	int32 GesteCle = 0;
	/** T30 : la roue des appels radio, pendant que la touche est tenue : chaque appel, son attente restante, celui qui est visé */
	struct FAppelIci { FString Nom; float AttenteS = 0.f; };
	TArray<FAppelIci> Radio;
	int32 RadioChoix = -1;
	/** T01 (18/12) : les points d'extraction ouverts (voleur : place exacte ; police : zone) et sa barre de 30 s (ExtrFait < 0 : aucune) */
	TArray<FHotPointMarqueExtraction> Extractions;
	float ExtrFait = -1.f;
	float ExtrDuree = 30.f;
	bool bExtrPause = false;
	bool bExtrFini = false;
	/** 01.9 (18/12) : l'écran plein de la fin pour ce joueur : arrêté par l'armée du bouclage (hors de la partie), puis le bilan de
	 *  45:00 ; il se dessine même sans personnage (le joueur arrêté est spectateur) et cache tout le reste */
	bool bEcranFin = false;
	FString FinTitre;
	FString FinSousTitre;
	FString FinLigne;
	FString FinLigne2;
	/** T01 (06.8) : son XP de la partie et son niveau (feuille du serveur, à lui seul) */
	FString FinLigne3;
	/** T01 étape 4 (01.16) : « NOUVELLE PARTIE DANS 0:45 · ÉCHAP : QUITTER » sous le bilan */
	FString FinBas;
	/** T01 étape 4 (01.12) : la mise en place de 20 s : le compte à rebours et les 3 plus recherchés présents (envoyés aux deux camps) */
	bool bMiseEnPlace = false;
	FString MiseCompte;
	TArray<FString> MiseRecherches;
	FLinearColor FinCouleur = FLinearColor::White;
	/** 03.4 / 07.12 (police) : les recherchés en ville (nombre, 3 noms au plus) ; l'alarme d'un lieu, en grand, quelques secondes */
	bool bPolice = false;
	int32 NbRecherches = 0;
	FString NomsRecherches;
	FString AlerteLieu;
	bool bCarte = false;
	/** T89 : la carte de la ville est ouverte (touche M, sans pause) ; les noms des lieux ne sont que là */
	bool bGrandeCarte = false;
	FBox2f VueVille = HotPointGrandeCarte::Fenetre();
	TOptional<FVector2D> RepereCm;
	FVector2f RepereMini = FVector2f::ZeroVector;
	FVector2f SurvolVille = FVector2f(-1.f);
	const FSlateBrush* ImageVille = nullptr;
	FVector2D CarteOrigineCm = FVector2D::ZeroVector;
	double CarteCoteCm = 0.0;
	FVector2D MoiCm = FVector2D::ZeroVector;
	TArray<FVector2D> PisteCentreCm;
	TArray<float> PisteRayonCm;
	FString ToucheCarte = TEXT("M");
	/** En visée par la hausse et le guidon (arme sans viseur monté) : aucun point à l'écran, le guidon est le réticule */
	bool bViseurMecanique = false;
};

UCLASS()
class UHotPointInterfaceJeu : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointInterfaceJeu* De(const UWorld* Monde);

	/** Appelé à chaque image par UHotPointJoueurPackSysteme : pose ou retire l'écran, lit les valeurs */
	void MettreAJour(float DeltaTime);

	const FHotPointEtatInterface& GetEtat() const { return Etat; }
	void NaviguerCarte(FVector2f Ancre, float Crans, FVector2f Decalage);
	void MarquerCarte(TOptional<FVector2f> Ancre);
	void SurvolerCarte(FVector2f Ancre) { Etat.SurvolVille = Ancre; }
	void RangerCarte();
	/** 07.11 / 07.12 : la piste à l'écran (cercles, fil du central, ce qui a trahi le voleur), lue dans ce que le serveur a envoyé
	 *  à ce joueur, jamais décidée ici ; publique pour l'essai réseau TR1 */
	void LirePiste(const FVector& Ici, const class APlayerState* Moi);
	const FSlateBrush* GetPinceauCarte() const { return Etat.bCarte ? &PinceauCarte : nullptr; }

	virtual void Deinitialize() override;

	/** T86 (essais) : l'écran seul, dessiné depuis un état donné qui doit vivre plus longtemps que lui */
	static TSharedRef<SWidget> CreerPourEssai(const FHotPointEtatInterface* Etat, const FSlateBrush* Carte);

private:
	void Poser();
	void Retirer();
	/** L'adaptateur : lit le joueur de la base (pack RPG_Engine) */
	void LireLaBase(APawn* Pion, float DeltaTime);
	/** 01.9 : remplit l'écran de fin (arrêté par l'armée, bilan) d'après le canal privé de la partie ; vrai s'il doit se montrer */
	bool RemplirEcranFin(APlayerController* PC);
	void ReplierInterfaceDeLaBase();
	void ReplierHorlogeDuCiel();
	void PreparerCarte();
	/** T89 : la touche M ouvre et range la carte ; tirer, viser, tomber ou un menu la rangent */
	void SuivreGrandeCarte(class APlayerController* PC, const FVector& Ici);
	void LireQuartiers();

	TWeakObjectPtr<APlayerController> LecteurCarte;
	bool bCurseurAvantCarte = false;
	TSharedPtr<SWidget> Ecran;
	FHotPointEtatInterface Etat;
	FHotPointEcranRegles Regles;
	/** 08.15 : la dernière voiture conduite par ce joueur et l'heure (« voiture saisie » s'annonce quand il en a été sorti) */
	TWeakObjectPtr<const class AHotPointVoiture> VoitureConduite;
	double VoitureConduiteLe = 0.0;
	/** 08.15 : la voiture saisie, chez le voleur qui la conduit et chez le policier qui la tient */
	void LireSaisie(const APlayerController* PC, const AActor* Voiture, const APawn* Pion);
	/** T86 : l'heure du dernier « repéré » du voleur déjà annoncé */
	float TrahiVu = -1.f;
	/** T91 : cette partie est déjà comptée comme finie */
	bool bFinNotee = false;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatiereCarte;

	FSlateBrush PinceauCarte;
	UPROPERTY()
	TObjectPtr<class UTexture2D> ImageVille;
	FSlateBrush PinceauVille;
	/** Les états des croix des médecins déjà écrits au journal (une ligne par changement) */
	FString MedecinsCarteJournal;
	FVector2D OrigineCarteCm = FVector2D::ZeroVector;
	float CoteCarteCm = 0.f;
	bool bCarteCherchee = false;

	TWeakObjectPtr<UUserWidget> CompteurChargeur;
	TWeakObjectPtr<UUserWidget> CompteurReserve;
	TWeakObjectPtr<UUserWidget> CompteurGrenades;
	TWeakObjectPtr<UObject> ComposantBase;
	TWeakObjectPtr<APawn> PionLu;

	TArray<TPair<FString, TArray<FVector2D>>> Quartiers;
	bool bQuartiersLus = false;

	void LireTextesFil();
	struct FAppelCentral
	{
		FString Texte;
		FString Lieu;
		float Heure = 0.f;
		int32 Nombre = 1;
	};
	TArray<FAppelCentral> Appels;
	/** L'heure du dernier signalement déjà mis au fil, par recherché */
	TMap<TWeakObjectPtr<class APlayerState>, float> SignalesVus;
	/** Data/Interface/FilCentral.csv : source → (texte police, texte voleur) */
	TMap<FName, TPair<FString, FString>> TextesFil;
	/** Data/VilleNeuve/Lieux_VilleNeuve.csv : lieu → nom affiché */
	TMap<FName, FString> NomsLieux;
	bool bFilLu = false;
	FString PisteJournal;

	/** Les tirs du joueur local : recul de la caméra, dispersion, marque de touche (nos règles : Data/Armes_Tir.csv) */
	void SuivreLesTirs(class APlayerController* PC, APawn* Pion, float DeltaTime);

	int32 ChargeurAvant = -1;
	int32 IndiceAvant = -2;
	/** Les marques de touche du serveur déjà vues (-1 : pas encore lues ; la première lecture ne dessine rien) */
	int32 MarquesVues = -1;
	FName LigneArme;
	float DispersionTirs = 0.f;
	int32 NumeroTir = 0;
	/** Les balles reçues déjà vues (-1 : pas encore lues) ; d'où elles venaient et leur temps restant [s] */
	int32 CoupsRecusVus = -1;
	TArray<TPair<FVector, float>> Indicateurs;
	/** 03.4 : l'alarme de lieu à montrer en grand (police) et l'heure de partie jusqu'à laquelle la montrer */
	FString AlerteLieuTexte;
	float AlerteLieuJusqua = -1.f;

	float ProchainRangement = 0.f;
	float PleineDepuis = 0.f;
	int32 DerniereCase = -2;
};
