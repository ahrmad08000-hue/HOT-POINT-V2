// Le modèle d'arme côté serveur, indépendant du personnage (atelier B, fiche TASKS/TR1-regles-atelier-b.md ; références :
// TASKS/RECHERCHE-arme-fps-1511.md §0, §1 A-B-E, §3 ; grille TASKS/GRILLE-arme-visee-deplacement.md lignes 8 à 22, 33, 45 à 49).
//
// Le « cerveau » de l'arme : il ne connaît ni maillage, ni animation, ni pack. Il reçoit l'état du tireur (immobile, marche, course,
// sprint, accroupi, en l'air, glissade, en visée) et rend la direction réelle de chaque balle, le recul à appliquer à la caméra et
// l'ouverture du réticule. Le même code tourne chez le joueur (pour afficher son tir tout de suite) et chez le serveur (qui décide) :
//   - DISPERSION (modèle de Lyra et de CS2) : base à la hanche ou en visée (mise en joue progressive : visee_duree_s d'Armes_Tir.csv),
//     « chaleur » qui grossit à chaque tir jusqu'à un plafond puis revient après un délai, multiplicateur selon l'état (passage
//     progressif d'un état à l'autre), premier tir précis en visée immobile. Exposant : les tirs se serrent vers le centre du cône.
//   - MÊME TIRAGE (moteur Source : graine = numéro de la commande) : graine = sel de la vie (donné par le serveur) + numéro du tir +
//     plomb ; avec le même état et la même heure de tir, le joueur et le serveur trouvent EXACTEMENT la même direction.
//   - RECUL : le motif de recul existant (FHotPointMotifRecul, colonnes recul_* d'Armes_Tir.csv) tiré sur la même graine ; son retour
//     (recul_retour_pct d'ici, après recul_retour_delai_s, en recul_retour_s).
//   - DÉLAIS : cadence (Armes.csv), course → tir (course_vers_tir_s), tir en sprint interdit.
// Tables : Data/ModeleArme.csv (nouveau : dispersion, chaleur, multiplicateurs, délais, tolérances), Data/Armes_Tir.csv (recul, mise
// en joue, plombs), Data/Armes.csv (cadence). Aucune colonne existante n'est changée.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointMods.h"
#include "HotPointModeleArme.generated.h"

/** L'allure du tireur (le personnage la donne ; règles de passage : ModeleArme::EtatDepuisPersonnage) */
UENUM()
enum class EHotPointAllure : uint8
{
	Immobile,
	Marche,
	Course,
	/** Course à fond : tir impossible (tir_en_sprint = 0), puis course_vers_tir_s avant de pouvoir tirer */
	Sprint,
	Accroupi,
	Air,
	Glissade
};

/** L'état du tireur au moment d'un tir : ce que n'importe quel personnage doit fournir (petit : il voyage avec chaque tir) */
USTRUCT()
struct FHotPointEtatTireur
{
	GENERATED_BODY()

	UPROPERTY()
	EHotPointAllure Allure = EHotPointAllure::Immobile;
	/** L'allure d'avant et depuis quand on a changé [s] : le multiplicateur passe de l'une à l'autre en passage_etat_s */
	UPROPERTY()
	EHotPointAllure AllurePrecedente = EHotPointAllure::Immobile;
	UPROPERTY()
	float AllureDepuisS = 10.f;
	UPROPERTY()
	bool bVisee = false;
	/** Depuis quand il met en joue [s] (mise en joue progressive) */
	UPROPERTY()
	float ViseeDepuisS = 10.f;
	/** Depuis quand il a cessé de sprinter [s] (délai course → tir) */
	UPROPERTY()
	float SprintFiniDepuisS = 10.f;

	/** Rapport de vitesse sous lequel on est « immobile » (seuil_immobile, recherche §1 ligne 9 : 30 %) */
	static constexpr float SeuilImmobile = 0.3f;
};

/** Une ligne de Data/ModeleArme.csv (lue directement : changer un chiffre ne coûte rien) */
struct FHotPointLigneModeleArme
{
	FName Nom;
	float DispersionHancheDeg = 0.f;
	float DispersionViseeDeg = 0.f;
	float MultImmobile = 1.f;
	float MultMarche = 1.5f;
	float MultCourse = 3.f;
	float MultAccroupi = 0.75f;
	float MultAir = 5.f;
	float MultAirVisee = 2.f;
	float MultGlissade = 2.5f;
	float PassageEtatS = 0.2f;
	float ChaleurTirHancheDeg = 0.f;
	float ChaleurMaxHancheDeg = 0.f;
	float ChaleurTirViseeDeg = 0.f;
	float ChaleurMaxViseeDeg = 0.f;
	float RetourDelaiS = 0.12f;
	float RetourDureeS = 0.4f;
	/** 0 : pas de premier tir précis */
	float PremierTirApresS = 0.f;
	float Exposant = 1.f;
	float CourseVersTirS = 0.f;
	bool bTirEnSprint = false;
	float ReculRetourPct = 65.f;
	float ToleranceViseeDeg = 30.f;
	float ToleranceHeureS = 0.5f;
	float ToleranceCadencePct = 10.f;
};

/** Pourquoi un tir est refusé */
UENUM()
enum class EHotPointRefusTir : uint8
{
	Aucun,
	ArmeInconnue,
	Sprint,
	CourseVersTir,
	Cadence,
	NumeroDejaVu,
	/** (plus utilisé depuis le 16/11 : une heure hors de la fenêtre est corrigée par le serveur, jamais refusée) */
	HeureImpossible,
	ViseeTropLoin,
	/** (plus utilisé depuis le 16/11 : sans sel, TirerLocal tire avec une graine provisoire, le serveur fait foi) */
	SelInconnu,
	/** Numéro plus loin que le suivant (un tricheur qui choisirait d'avance une graine qui tire au centre) */
	NumeroSaute,
	/** La file de tirs est pleine : plus de 0,5 s de tir en attente (bFileDeTirs) */
	FilePleine
};

/** Ce que rend un tir : la direction réelle de chaque balle, le recul et l'ouverture du réticule */
USTRUCT()
struct FHotPointResultatTir
{
	GENERATED_BODY()

	// Décision interne du serveur conservée en file, jamais lue dans l'annonce.
	FName ArmeValidee = NAME_None;

	UPROPERTY()
	uint32 Numero = 0;
	/** La dispersion de ce tir [deg, demi-angle du cône] */
	UPROPERTY()
	float DispersionDeg = 0.f;
	/** Une direction par plomb (une seule pour une balle) */
	UPROPERTY()
	TArray<FVector_NetQuantizeNormal> Directions;
	/** Le coup de recul à appliquer à la caméra du tireur [deg] (Pitch monte, Yaw côté) */
	UPROPERTY()
	FRotator Recul = FRotator::ZeroRotator;
	/** L'ouverture du réticule juste après ce tir [deg] */
	UPROPERTY()
	float ReticuleApresDeg = 0.f;
	/** L'heure où il a été tiré (heure commune) ; chez le serveur avec la file : l'heure à laquelle le juger (remontée des cibles) */
	UPROPERTY()
	double HeureTirS = 0.0;
	/** (atelier A, serveur seulement) Le temps passé dans la file de tirs, mesuré par l'horloge du serveur [s] : la remontée des cibles
	 *  ajoute ce temps au retard aller-retour, sans se fier à l'heure annoncée par le joueur */
	double AttenteFileS = 0.0;
};

/**
 * L'état d'UNE arme d'UN tireur (chaleur, numéro, motif de recul). Une copie chez le joueur, une chez le serveur : avec les mêmes
 * tirs (même heure, même état, même visée), elles restent identiques.
 */
struct FHotPointModeleArme
{
	FName Arme;
	/** La chaleur juste après le dernier tir [deg de dispersion ajoutée] et l'heure de ce tir (horloge commune : heure du serveur) */
	float Chaleur = 0.f;
	double DernierTirS = -1.0e9;
	uint32 Numero = 0;
	FHotPointMotifRecul Motif;
	/** T16 : les accessoires montés sur l'arme : posés avant chaque tir, les mêmes chez le joueur et chez le serveur */
	FHotPointEffetsMods Effets;

	/** Change d'arme : chaleur et motif repartent de zéro (le numéro continue : il ne doit jamais revenir en arrière) */
	void Prendre(FName NouvelleArme);

	/** La dispersion si l'on tirait à cette heure dans cet état [deg] (réticule) */
	float Dispersion(const FHotPointEtatTireur& Etat, double HeureS) const;
	/** Peut-il tirer à cette heure dans cet état ? (cadence d'Armes.csv, sprint, course → tir) */
	EHotPointRefusTir PeutTirer(const FHotPointEtatTireur& Etat, double HeureS) const;
	/** Tire : numéro suivant, directions tirées sur la graine (Sel, Numero, plomb), recul, chaleur ajoutée */
	FHotPointResultatTir Tirer(const FHotPointEtatTireur& Etat, double HeureS, const FVector& Visee, int32 Sel);

	/** La chaleur restante à cette heure [deg] */
	float ChaleurA(const FHotPointLigneModeleArme& L, double HeureS, float AlphaVisee) const;
};

/** Où l'œil annoncé (départ du tracé) peut être, autour de la tête vue par le serveur (Data/ModeleArmeOeil.csv) */
struct FHotPointBornesOeil
{
	float AvantMaxCm = 50.f;
	float ArriereMaxCm = 450.f;
	float CoteMaxCm = 150.f;
	float RetardMaxS = 0.5f;
	float MargeS = 0.1f;
};

namespace HotPointModeleArme
{
	/** Les bornes de l'œil (Data/ModeleArmeOeil.csv) */
	const FHotPointBornesOeil& BornesOeil();
	/**
	 * L'œil annoncé ramené dans la zone permise autour de la tête vue par le serveur, dans le repère de la visée : au plus
	 * avant_max_cm devant, arriere_max_cm derrière, cote_max_cm de côté, chaque borne élargie de MargeCm (mouvement pendant le
	 * retard). Un œil illisible devient la tête. Vrai s'il a fallu le déplacer.
	 */
	bool BornerOeil(const FVector& Annonce, const FVector& Tete, const FVector& Visee, double MargeCm, FVector& Sortie);

	/** La ligne de Data/ModeleArme.csv d'une arme ; faux si elle manque */
	bool Ligne(FName Arme, FHotPointLigneModeleArme& Sortie);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);

	/** L'avancement de la mise en joue (0 hanche → 1 visée), d'après visee_duree_s d'Armes_Tir.csv */
	float AlphaVisee(FName Arme, const FHotPointEtatTireur& Etat, float FacteurDuree = 1.f);
	/** Le multiplicateur de l'état (avec le passage progressif depuis l'allure précédente) */
	float MultEtat(const FHotPointLigneModeleArme& L, const FHotPointEtatTireur& Etat, float AlphaVisee);
	/** La direction d'une balle : la visée écartée d'un angle tiré dans le cône (graine fixe → toujours la même) */
	FVector Disperser(const FVector& Visee, float DispersionDeg, float Exposant, uint32 Graine);
	/** La graine d'un tir */
	uint32 Graine(int32 Sel, uint32 Numero, int32 Plomb);
	/** Le recul qui revient tout seul depuis le dernier tir [deg] : ReculCumule × recul_retour_pct, après le délai, en recul_retour_s */
	FRotator ReculRendu(FName Arme, const FRotator& ReculCumule, double DepuisDernierTirS);
	/** L'état d'un personnage d'Unreal (ACharacter : mouvement, accroupi, en l'air) : de quoi remplir l'interface en une ligne */
	EHotPointAllure AllureDepuisPersonnage(const class ACharacter* Perso, bool bSprint);
	/** Un état est-il plus précis qu'un autre pour cette arme ? (le serveur refuse qu'un client se dise plus précis que ce qu'il voit) */
	bool PlusPrecis(FName Arme, const FHotPointEtatTireur& A, const FHotPointEtatTireur& B, float MargePct, float FacteurDuree = 1.f);
}

/** Ce que n'importe quel personnage fournit au modèle d'arme (le joueur du pack, notre personnage, un banc d'essai) */
UINTERFACE(MinimalAPI)
class UHotPointTireur : public UInterface
{
	GENERATED_BODY()
};

class IHotPointTireur
{
	GENERATED_BODY()

public:
	/** L'arme en main (ligne d'Armes.csv ; NAME_None : aucune arme à feu) */
	virtual FName DonnerArmeEnMain() const = 0;
	/** Son état maintenant (allure, visée, délais) */
	virtual FHotPointEtatTireur DonnerEtatTireur() const = 0;
	/** D'où part la balle : l'œil (la caméra) [cm, monde] */
	virtual FVector DonnerOeil() const = 0;
	/** Où il vise maintenant (direction unitaire de la caméra) */
	virtual FVector DonnerVisee() const = 0;
	/** Avait-il cette arme en main il y a au plus FenetreS secondes ? Le serveur voit un changement d'arme avec du retard : le
	 *  dernier tir honnête de l'arme d'avant reste accepté. Réponse par défaut : non. */
	virtual bool AvaitArmeRecemment(FName /*Arme*/, double /*FenetreS*/) const { return false; }
	/** Serveur : est-il en pleine course à cet instant, d'après sa posture du moment (pas celle de l'image d'avant) ? Il ne tire
	 *  pas (GDD maître §9). Réponse par défaut : non. */
	virtual bool CourtMaintenant() { return false; }
};
