// Le turbo à l'écran du conducteur (T02t ; d'après CORRECTIFS_2026-11-02\nitro_camera\LISEZMOI.md, refait par nous) : un modificateur
// de caméra, UHotPointTurboEcran, posé pour chaque joueur de cette machine par son contrôleur. Quand le turbo de la voiture qu'il conduit
// pousse (Tableau.bTurbo, décidé par le serveur) :
//   - un tremblement fin de la caméra (bruit de Perlin : côté et haut-bas, tangage et lacet ; ni avant-arrière, ni roulis, ni champ), qui
//     s'installe en turbo_tremblement_entree_s et s'éteint en turbo_tremblement_sortie_s ;
//   - des lignes de vitesse dessinées par-dessus l'image (Slate), du centre vers les bords, qui montent de turbo_effet_depart à 1 en
//     turbo_montee_s et retombent en turbo_retombee_s (les courbes du dossier : 0,2 → 1 en 0,2 s, 1 → 0 en 0,6 s).
// Il passe après la 20/20 (127), les vues C (130) et le rig K (131) : le tremblement s'ajoute à la vue en service, quelle qu'elle soit.
// S17 (12/11, « l'effet de boost doit être vraiment beau », style très dessin animé) : en plus,
//   - le champ de vision s'ouvre de turbo_champ_deg (en turbo_champ_montee_s, rendu en turbo_champ_retombee_s), avec un coup de départ de
//     turbo_champ_coup_deg qui s'éteint en turbo_coup_s (Need for Speed Heat, Burnout Paradise, Forza Horizon) ;
//   - au départ du turbo, un anneau blanc part du centre de l'écran vers les bords en turbo_coup_s (Mario Kart 8, Rocket League) ;
//   - les lignes de vitesse deviennent des pointes façon manga (larges au bord de l'écran, effilées vers le centre ; Fortnite, ROB RUN) ;
//   - l'image se déforme sur les bords : aberration chromatique, vignette, flou de mouvement et couleurs plus vives (post-traitement de la
//     caméra, mêlé au niveau des lignes).
// Réglages : Data/Effets.csv (turbo_ecran, turbo_tremblement_*, turbo_lignes_*, turbo_champ_*, turbo_coup_s, turbo_anneau_*,
// turbo_aberration, turbo_vignette, turbo_flou, turbo_saturation) ; turbo_ecran = 0 coupe tout.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Camera/CameraTypes.h"
#include "HotPointTurboEcran.generated.h"

class APlayerController;
class SHotPointLignesVitesse;
struct FHotPointLigneEffets;

/** Une ligne de vitesse à l'écran : ses deux bouts [unités Slate de la zone dessinée] et son opacité (0 à 1) */
struct FHotPointLigneVitesse
{
	FVector2D Debut = FVector2D::ZeroVector;
	FVector2D Fin = FVector2D::ZeroVector;
	float Opacite = 0.f;
};

/** Le calcul pur (essais sans monde) */
namespace HotPointTurboEcranCalcul
{
	/** Niveau du tremblement (0 à 1) après Dt : monte en turbo_tremblement_entree_s quand le turbo pousse, descend en turbo_tremblement_sortie_s */
	HOTPOINT_API float AvancerTremblement(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E);

	/**
	 * Le tremblement à cet instant, à ce niveau : DecalageCm dans le repère de la caméra (X avant toujours 0, Y côté, Z haut-bas) et
	 * Rotation (tangage, lacet ; roulis toujours 0). Tout est nul au niveau 0.
	 */
	HOTPOINT_API void Tremblement(double Temps, float Niveau, const FHotPointLigneEffets& E, FVector& DecalageCm, FRotator& Rotation);

	/** Vitesse des lignes : la part de turbo_lignes_vitesse à cette vitesse (de 0,5 à l'arrêt à 1,5 ; 1 à 150 km/h) */
	HOTPOINT_API float FacteurVitesseLignes(float Kmh);

	/**
	 * Les lignes de vitesse d'une zone de cette taille, à cette avancée (Phase : turbo_lignes_vitesse × facteur, cumulé dans le temps) et à
	 * ce niveau. Aucune au niveau 0. Chaque ligne part au-delà de turbo_lignes_centre_libre du rayon (moitié de la diagonale) et va vers le
	 * bord, dans une direction tirée à nouveau à chaque passage ; son opacité monte puis descend le long de son trajet.
	 */
	HOTPOINT_API void Lignes(double Phase, float Niveau, const FVector2D& Taille, const FHotPointLigneEffets& E, TArray<FHotPointLigneVitesse>& Sortie);

	/** S17 : niveau du champ de vision (0 à 1) après Dt : monte en turbo_champ_montee_s quand le turbo pousse, descend en turbo_champ_retombee_s */
	HOTPOINT_API float AvancerChamp(float Niveau, bool bTurbo, float Dt, const FHotPointLigneEffets& E);

	/**
	 * S17 : le champ de vision ajouté [degrés] : turbo_champ_deg × le niveau (adouci, courbe en S), plus le coup de départ
	 * turbo_champ_coup_deg × ce qui reste du coup (CoupRestant, de 1 au départ du turbo à 0 après turbo_coup_s ; il retombe en douceur)
	 */
	HOTPOINT_API float ChampAjouteDeg(float NiveauChamp, float CoupRestant, const FHotPointLigneEffets& E);

	/** S17 : ce qui reste du coup de départ après Dt (1 au départ, 0 après turbo_coup_s) */
	HOTPOINT_API float AvancerCoup(float CoupRestant, float Dt, const FHotPointLigneEffets& E);
}

UCLASS()
class HOTPOINT_API UHotPointTurboEcran : public UCameraModifier
{
	GENERATED_BODY()

public:
	UHotPointTurboEcran(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	virtual void BeginDestroy() override;

	/** Le modificateur de ce joueur (ajouté au besoin) ; nul s'il n'a pas de gestionnaire de caméra */
	static UHotPointTurboEcran* Assurer(APlayerController* Joueur);

	/** Le modificateur de ce joueur s'il a été posé, sinon nul */
	static UHotPointTurboEcran* Trouver(const APlayerController* Joueur);

	// ---- Lecture (essais) ----

	float GetNiveauTremblement() const { return NiveauTremblement; }
	float GetNiveauLignes() const { return NiveauLignes; }
	/** Le tremblement ajouté à la dernière image (repère de la caméra) */
	const FVector& GetDernierDecalageCm() const { return DernierDecalageCm; }
	const FRotator& GetDerniereRotation() const { return DerniereRotation; }
	/** Le nombre de lignes de la dernière image (calculées pour un écran de 1920 × 1080 quand il n'y a pas d'écran) */
	int32 GetNombreLignes() const { return NombreLignes; }
	/** Les lignes sont posées sur l'écran (faux sans écran, par exemple dans les essais sans rendu) */
	bool LignesALEcran() const { return Lignes.IsValid(); }
	/** S17 : le champ de vision ajouté à la dernière image [degrés], le coup de départ (1 au départ du turbo, 0 fini) */
	float GetDernierChampAjouteDeg() const { return DernierChampDeg; }
	float GetCoupRestant() const { return CoupRestant; }
	/** S17 : le poids du post-traitement du boost à la dernière image (0 : aucun) */
	float GetPoidsPostTraitement() const { return PoidsPostTraitement; }

private:
	void PoserLignes(APlayerController* Joueur, bool bVoulu);

	TSharedPtr<SHotPointLignesVitesse> Lignes;
	double Temps = 0.0;
	double PhaseLignes = 0.0;
	float NiveauTremblement = 0.f;
	float NiveauLignes = 0.f;
	FVector DernierDecalageCm = FVector::ZeroVector;
	FRotator DerniereRotation = FRotator::ZeroRotator;
	int32 NombreLignes = 0;
	/** S17 : niveau du champ de vision, coup de départ, turbo à l'image d'avant, mesures de la dernière image */
	float NiveauChamp = 0.f;
	float CoupRestant = 0.f;
	bool bTurboAvant = false;
	float DernierChampDeg = 0.f;
	float PoidsPostTraitement = 0.f;
};
