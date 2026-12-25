// Les types de la partie (atelier B, fiche TASKS/TR1-regles-atelier-b.md ; règles : TASKS/PRODUCTION-AAA/01_partie-et-horloge.md).
// Aucun lien avec un personnage, un mode de jeu ni un pack : un joueur est son APlayerState, son camp est EHotPointEquipe (Core).

#pragma once

#include "CoreMinimal.h"
#include "Core/HotPointTypes.h"
#include "HotPointPartieTypes.generated.h"

class APlayerState;

/** Les moments de la partie, dans l'ordre (heures de départ : Data/Partie/PartieMoments.csv) */
UENUM()
enum class EHotPointMomentPartie : uint8
{
	/** Le serveur reçoit les joueurs ; rien ne compte */
	Attente,
	/** Écran de départ (20 s avant 0:00) : personne ne bouge */
	MiseEnPlace,
	/** Acte 1 : la police (0:00) */
	Police,
	/** Acte 2 : le SWAT (20:00) */
	Swat,
	/** Acte 3 : l'armée (30:00) */
	Armee,
	/** Extraction ouverte jusqu'à la fin (35:00) */
	ExtractionContinue,
	/** Dernier convoi (40:00) */
	Convoi,
	/** Bouclage par l'armée (44:00) */
	Bouclage,
	/** Fin et bilan (45:00, ou plus tôt) */
	Bilan,
	/** Partie close : résultats envoyés */
	Fermee
};

/** À qui une annonce est dite */
UENUM()
enum class EHotPointDestinataires : uint8
{
	Tous,
	Voleurs,
	Police,
	/** Un seul joueur (DERNIERE_VIE, INACTIF…) */
	Joueur
};

/** Une annonce reçue par une machine (texte en clair : la machine ne reçoit que ce qu'elle a le droit de savoir) */
USTRUCT()
struct FHotPointAnnonce
{
	GENERATED_BODY()

	/** La clé de Data/Interface/Annonces.csv (SWAT, CONVOI, DERNIERE_VIE…) */
	UPROPERTY()
	FName Cle;

	/** Le texte, déjà rempli ({0} remplacé) */
	UPROPERTY()
	FString Texte;

	/** Durée du bandeau [s] (0 : jusqu'à ce qu'une autre annonce le remplace) */
	UPROPERTY()
	float BandeauS = 0.f;

	/** La voix (radio, radio_militaire ; vide : aucune) ; l'interface et le son la jouent dans le monde (règle du 14/11) */
	UPROPERTY()
	FName Voix;

	/** L'heure de partie [s] à laquelle le serveur l'a dite */
	UPROPERTY()
	float HeurePartieS = 0.f;

	UPROPERTY()
	EHotPointDestinataires Destinataires = EHotPointDestinataires::Tous;
};

/** Où en est un joueur dans la partie (ses vies : AHotPointPartieJoueur, chose 2) */
UENUM()
enum class EHotPointEtatVie : uint8
{
	/** Dans la ville, avec au moins une vie */
	EnJeu,
	/** Il vient de perdre une vie : écran de retour (voleur) ou attente au commissariat (policier), avant sa réapparition */
	AttenteRetour,
	/** Plus de vie : spectateur de son camp ou retour au salon */
	Elimine,
	/** Parti avec le convoi (voleur) : sa partie est finie, il garde tout */
	Parti,
	/** Arrêté par les militaires du bouclage, ou parti de la partie : hors jeu, sans vie perdue */
	HorsPartie,
	/** GD §9 bis (10/12) : voleur mort, sans vie ; spectateur, réanimable chez un médecin clandestin (UHotPointReanimation) */
	AttenteReanimation
};

/** Pourquoi une vie est perdue (règles : fiche 01 B2, lot 02 ; les gestes et leurs chiffres sont au lot 02) */
UENUM()
enum class EHotPointCauseVie : uint8
{
	/** Fin du compteur d'agonie (2 min 30, sans relève ni menottes) */
	Agonie,
	/** « Abandonner » : X maintenue 3 s à terre */
	Abandon,
	/** Eau, chute, explosion d'une voiture */
	Decor,
	/** Menotté et pas délivré à temps */
	ArrestationConfirmee,
	/** « Se rendre » : X maintenue 3 s, menotté depuis 30 s */
	SeRendre,
	/** Mort par le décor d'un recherché près d'une force capable de menotter : comptée comme arrestation (L8) */
	DecorPresForce,
	/** Déconnecté plaqué, à terre ou menotté : comptée comme arrestation (L10) */
	DeconnexionTenue
};

/** Qui reprend la place d'un policier joueur éliminé ou parti (selon le moment) */
UENUM()
enum class EHotPointRemplacant : uint8
{
	Novice,
	Swat,
	Militaire
};

/** Un joueur vu par son camp (liste de la touche Tab : jamais l'autre camp) */
USTRUCT()
struct FHotPointVieJoueur
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;

	UPROPERTY()
	uint8 Vies = 0;

	UPROPERTY()
	EHotPointEtatVie Etat = EHotPointEtatVie::EnJeu;
};

/** GD §9 bis : un médecin clandestin vu par un voleur (canal privé) */
USTRUCT()
struct FHotPointMedecinVu
{
	GENERATED_BODY()

	UPROPERTY()
	FName Nom;
	/** Où réanimer [cm, monde] */
	UPROPERTY()
	FVector Position = FVector::ZeroVector;
	/** Fermé jusqu'à cette heure de partie [s] (après une réanimation) ; < 0 : ouvert */
	UPROPERTY()
	float FermeJusquA = -1.f;
	/** Une réanimation y est en cours */
	UPROPERTY()
	bool bOccupe = false;

	bool operator==(const FHotPointMedecinVu& O) const { return Nom == O.Nom && Position.Equals(O.Position, 1.f) && FMath::IsNearlyEqual(FermeJusquA, O.FermeJusquA) && bOccupe == O.bOccupe; }
};

/** GD §9 bis : un voleur mort qu'on peut réanimer, et son prix */
USTRUCT()
struct FHotPointMortVu
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;
	UPROPERTY()
	int32 Prix = 0;

	bool operator==(const FHotPointMortVu& O) const { return Joueur == O.Joueur && Prix == O.Prix; }
};

/** GD §9 bis : ce qu'un voleur sait de la réanimation (canal privé ; jamais envoyé à un policier) */
USTRUCT()
struct FHotPointReanimationVue
{
	GENERATED_BODY()

	/** Les 3 médecins de la partie */
	UPROPERTY()
	TArray<FHotPointMedecinVu> Medecins;
	/** Les voleurs morts réanimables, avec leur prix */
	UPROPERTY()
	TArray<FHotPointMortVu> Morts;
	/** Son propre prix s'il est mort (0 : vivant) */
	UPROPERTY()
	int32 MonPrix = 0;
	/** Plus de réanimation possible (40:00, ou plus aucun voleur en jeu) */
	UPROPERTY()
	bool bFinie = false;
	/** Sa réanimation en cours (payeur) : qui, depuis quand, jusqu'à quand [heure de partie, s] ; Cible nulle : aucune */
	UPROPERTY()
	TObjectPtr<APlayerState> CibleEnCours;
	UPROPERTY()
	float DebutA = 0.f;
	UPROPERTY()
	float FinA = 0.f;
	/** Mort : quelqu'un est en train de le réanimer */
	UPROPERTY()
	bool bOnMeReanime = false;

	bool operator==(const FHotPointReanimationVue& O) const
	{
		return Medecins == O.Medecins && Morts == O.Morts && MonPrix == O.MonPrix && bFinie == O.bFinie && CibleEnCours == O.CibleEnCours
			&& FMath::IsNearlyEqual(DebutA, O.DebutA) && FMath::IsNearlyEqual(FinA, O.FinA) && bOnMeReanime == O.bOnMeReanime;
	}
};

/** D'où viennent des dollars saisis par la police (compteur de victoire, M3) */
UENUM()
enum class EHotPointSaisie : uint8
{
	/** Butin porté par un voleur à son arrestation confirmée (× saisie_arrestation_pct) */
	Arrestation,
	/** Sac d'un voleur mort ramassé par un policier (× sac_mort_saisi_police_pct ; 0 si le créateur choisit « disparaît », M2) */
	SacMort,
	/** Butin d'un voleur arrêté au bouclage ou encore libre à 45:00 (sans les 500 $, L16) */
	FinDePartie,
	/** Montant déjà calculé par l'appelant (ancienne prison) */
	Direct
};

/** Par où l'on sort (T79) */
UENUM()
enum class EHotPointGenreSortie : uint8
{
	/** Un point ouvert des départs fixes (façon GD1) */
	Depart,
	/** La navette passe là à l'heure JusquAS */
	NavetteAttendue,
	/** Elle est là, jusqu'à JusquAS */
	NavetteLa,
	/** Le fourgon de son groupe y sera à l'heure JusquAS */
	FourgonEnRoute,
	/** Il attend, jusqu'à JusquAS */
	FourgonLa
};

/** T01 (18/12) : un point d'extraction ouvert, envoyé à chacun par son canal privé (fiche 01 B6, GD §10) : le voleur reçoit la place
 *  exacte et le cercle de 10 m ; la police une zone (centre décalé, rayon zone_police_m) et « en cours » quand un compteur y tourne */
USTRUCT()
struct FHotPointPointOuvert
{
	GENERATED_BODY()

	UPROPERTY()
	FName Nom;
	/** Nom court pour l'écran (« Port ») */
	UPROPERTY()
	FString Quartier;
	UPROPERTY()
	FVector_NetQuantize Centre = FVector::ZeroVector;
	/** Rayon montré [m] : le cercle (voleur) ou la zone (police) */
	UPROPERTY()
	float RayonM = 10.f;
	/** Fermeture [heure de partie, s] */
	UPROPERTY()
	float JusquAS = 0.f;
	/** Police : une zone, pas la place exacte */
	UPROPERTY()
	bool bZone = false;
	/** Police : un compteur d'extraction tourne à ce point */
	UPROPERTY()
	bool bEnCours = false;
	UPROPERTY()
	EHotPointGenreSortie Genre = EHotPointGenreSortie::Depart;

	bool operator==(const FHotPointPointOuvert& O) const
	{
		return Nom == O.Nom && Centre.Equals(O.Centre, 1.f) && FMath::IsNearlyEqual(JusquAS, O.JusquAS, 1.5f) && Genre == O.Genre && bZone == O.bZone && bEnCours == O.bEnCours;
	}
};

/** L'extraction d'un voleur, envoyée à lui seul (barre de 30 s du lot 07, « Pause : police en vue ») ; Point < 0 : aucune */
USTRUCT()
struct FHotPointEtatExtraction
{
	GENERATED_BODY()

	UPROPERTY()
	int8 Point = -1;
	UPROPERTY()
	FName NomPoint;
	UPROPERTY()
	float FaitS = 0.f;
	UPROPERTY()
	float DureeS = 30.f;
	/** Une force de l'ordre debout le voit à moins de 30 m : le compteur est arrêté */
	UPROPERTY()
	bool bPause = false;
	/** Fini : butin déposé ; « Partir » encore possible (E maintenu) */
	UPROPERTY()
	bool bPeutPartir = false;

	bool operator==(const FHotPointEtatExtraction& O) const
	{
		return Point == O.Point && NomPoint == O.NomPoint && FMath::IsNearlyEqual(FaitS, O.FaitS, 0.05f) && FMath::IsNearlyEqual(DureeS, O.DureeS) && bPause == O.bPause && bPeutPartir == O.bPeutPartir;
	}
};

/** Un des plus recherchés présents, classé au début de la mise en place (lot 01 n° 12, lot 03 R8) : envoyé aux deux camps */
USTRUCT()
struct FHotPointRecherche
{
	GENERATED_BODY()

	UPROPERTY()
	FString Nom;
	/** Sa prime [$] (profil, lot 06) */
	UPROPERTY()
	int32 Prime = 0;
	/** 1, 2 ou 3 */
	UPROPERTY()
	uint8 Rang = 0;
	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;

	bool operator==(const FHotPointRecherche& O) const { return Nom == O.Nom && Prime == O.Prime && Rang == O.Rang && Joueur == O.Joueur; }
};

/** Le compteur des camps, envoyé à tous (« Voleurs 5/7 · Police 6/7 », et la barre de victoire de Tab) */
USTRUCT()
struct FHotPointCompteurCamps
{
	GENERATED_BODY()

	/** Voleurs encore en jeu : au moins une vie, pas partis avec le convoi (L17) */
	UPROPERTY()
	uint8 VoleursEnJeu = 0;
	UPROPERTY()
	uint8 VoleursPlaces = 7;
	/** Forces de l'ordre debout (ni à terre, ni évacuées, ni en attente de réapparition) sur leurs places, sans dire qui est joueur ou IA */
	UPROPERTY()
	uint8 PoliceDebout = 0;
	UPROPERTY()
	uint8 PolicePlaces = 7;
	/** Dollars extraits par les voleurs (convoi compris) */
	UPROPERTY()
	int32 DollarsVoleurs = 0;
	/** Dollars saisis par la police + 500 $ par arrestation confirmée */
	UPROPERTY()
	int32 DollarsPolice = 0;

	bool operator==(const FHotPointCompteurCamps& O) const
	{
		return VoleursEnJeu == O.VoleursEnJeu && VoleursPlaces == O.VoleursPlaces && PoliceDebout == O.PoliceDebout && PolicePlaces == O.PolicePlaces
			&& DollarsVoleurs == O.DollarsVoleurs && DollarsPolice == O.DollarsPolice;
	}
};

/** Une ligne du bilan : un joueur */
USTRUCT()
struct FHotPointLigneBilan
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<APlayerState> Joueur;
	UPROPERTY()
	FString Nom;
	UPROPERTY()
	EHotPointEquipe Camp = EHotPointEquipe::Aucune;
	UPROPERTY()
	EHotPointEtatVie EtatFinal = EHotPointEtatVie::EnJeu;
	UPROPERTY()
	int32 ViesPerdues = 0;
	/** Voleur : dollars extraits ; policier : dollars saisis lors des arrestations auxquelles il a pris part */
	UPROPERTY()
	int32 Dollars = 0;
	/** Policier : arrestations confirmées auxquelles il a pris part ; voleur : fois où il a été arrêté */
	UPROPERTY()
	int32 Arrestations = 0;
	/** Voleur : extractions réussies */
	UPROPERTY()
	int32 Extractions = 0;
	/** Son camp a gagné (le +20 % d'XP du lot 06 en dépend) */
	UPROPERTY()
	bool bGagnant = false;
	/** GD §9 bis « RENFORT » : il a rejoint le camp qui avait le moins de joueurs humains ; RenfortPct d'XP et d'argent en plus */
	UPROPERTY()
	bool bRenfort = false;
	UPROPERTY()
	int32 RenfortPct = 0;
	/** L'argent qu'il gagne pour lui : Dollars, plus le renfort (le score des camps, lui, reste Dollars : le renfort ne fait pas gagner) */
	UPROPERTY()
	int32 DollarsGagnes = 0;
};

/** Le bilan de la partie (fiche 01 B8) : en données ; les écrans et l'XP sont au lot 06 */
USTRUCT()
struct FHotPointBilanPartie
{
	GENERATED_BODY()

	/** Le camp gagnant ; Aucune : égalité (0 contre 0 compris), personne n'a le bonus */
	UPROPERTY()
	EHotPointEquipe Gagnant = EHotPointEquipe::Aucune;
	UPROPERTY()
	int32 DollarsVoleurs = 0;
	UPROPERTY()
	int32 DollarsPolice = 0;
	UPROPERTY()
	int32 ArrestationsConfirmees = 0;
	/** Heure de fin réelle [s] (45:00, ou plus tôt) */
	UPROPERTY()
	float HeureFinS = 0.f;
	/** Serveur : tous les joueurs ; envoyé à un joueur : sa seule ligne */
	UPROPERTY()
	TArray<FHotPointLigneBilan> Lignes;
};

/** L'écran de retour (voleur) ou l'attente au commissariat (policier) après une vie perdue, vu par le joueur (minuteur de l'écran) */
USTRUCT()
struct FHotPointRetour
{
	GENERATED_BODY()

	/** Une réapparition est en attente */
	UPROPERTY()
	bool bEnAttente = false;
	/** Voleur : l'écran « Retour en jeu : choisis dans ta réserve » est ouvert (M4) ; policier : non (M7) */
	UPROPERTY()
	bool bEcran = false;
	/** Heures de partie [s] : ouverture, « Valider » permis à partir de, réapparition d'office à */
	UPROPERTY()
	float OuvertA = 0.f;
	UPROPERTY()
	float ValiderDesA = 0.f;
	UPROPERTY()
	float OfficeA = 0.f;
	/** Il a validé (la réapparition a lieu à ValiderDesA au plus tôt) */
	UPROPERTY()
	bool bValide = false;
	/** Protégé jusqu'à cette heure de partie après sa réapparition (sans dégâts ni plaquage ; annulé s'il tire) */
	UPROPERTY()
	float ProtegeJusquA = -1.f;
};

namespace HotPointPartie
{
	/** La cause compte-t-elle comme une arrestation confirmée (compteur de la police, prime) ? */
	inline bool EstArrestation(EHotPointCauseVie C)
	{
		return C == EHotPointCauseVie::ArrestationConfirmee || C == EHotPointCauseVie::SeRendre || C == EHotPointCauseVie::DecorPresForce || C == EHotPointCauseVie::DeconnexionTenue;
	}

	/** Le nom d'un moment dans les tables (MISE_EN_PLACE, SWAT…) ; NAME_None pour Attente */
	FName NomMoment(EHotPointMomentPartie Moment);
	/** Le moment d'un nom des tables ; faux s'il n'existe pas */
	bool MomentDepuisNom(const FString& Nom, EHotPointMomentPartie& Sortie);
	/** La partie est-elle jouée (de 0:00 au bouclage compris) ? */
	inline bool EstJouee(EHotPointMomentPartie M) { return M >= EHotPointMomentPartie::Police && M <= EHotPointMomentPartie::Bouclage; }
	/** « 19:58 » ou « 1198 » en secondes ; faux si illisible */
	bool LireHeure(const FString& Texte, float& Sortie);
	/** « 19:58 » (négatif : « -0:20 ») */
	FString EcrireHeure(float HeureS);
}
