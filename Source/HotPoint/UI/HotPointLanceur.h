// 07.29 (07/12, session Développement) : le lanceur, ce qu'on voit en ouvrant le jeu (fiche 07, B11 et tâche 29 ; socle O2).
//
//   1. écran de démarrage : « FAIT AVEC UNREAL ENGINE » puis le logo POINT CHAUD, 2 s chacun, passables d'une touche dès le 2e lancement ;
//   2. écran titre : l'image de la ville au crépuscule en travelling lent, « POINT CHAUD » blanc gras en italique souligné d'or,
//      « APPUYEZ SUR UNE TOUCHE » qui pulse ;
//   3. une touche : JOUER, RÉGLAGES, QUITTER (flèches, Entrée, souris).
// Le monde de jeu se charge DERRIÈRE l'écran (rien n'attend le titre ; il est posé dès que le joueur local existe).
// Seulement dans le vrai lanceur (Tools\Jouer.bat passe -Titre) : jamais sur un serveur, dans un essai automatique ni dans les outils.
// Le thème du titre continue dans le salon (UHotPointBandeSon).
// L'image n'est pas dans le dépôt (quota des gros fichiers de GitHub dépassé) : elle est lue sur le disque, Data/Images/TITRE.png ;
// absente, un fond dessiné (crépuscule) la remplace.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Salon/HotPointSalon.h"
#include "HotPointLanceur.generated.h"

class UTexture2D;
class UNetDriver;
class SWidget;

/** Les étapes du lanceur */
enum class EHotPointEtapeLanceur : uint8
{
	LogoMoteur,
	LogoJeu,
	Titre,
	Menu,
	Fini,
	/** REJOINDRE : on tape l'adresse de l'autre joueur, puis on attend la connexion */
	Adresse,
	Connexion
};

/** Le choix du menu */
enum class EHotPointChoixLanceur : uint8
{
	Jouer,
	Reglages,
	Quitter
};

/** La marche du lanceur, sans écran (essai HotPoint.TU1.Lanceur) */
struct HOTPOINT_API FHotPointLanceurEtat
{
	static constexpr float DureeLogoS = 2.f;
	static constexpr int32 NombreChoix = 3;

	EHotPointEtapeLanceur Etape = EHotPointEtapeLanceur::LogoMoteur;
	/** Temps passé dans l'étape */
	float DansEtapeS = 0.f;
	/** 2e lancement ou plus : les logos se passent d'une touche */
	bool bLogosPassables = false;
	int32 Selection = 0;
	/** L'adresse tapee (chiffres, lettres, points, deux-points) et ce qu'on dit sous la case */
	FString Adresse;
	FString Message;

	/** Un caractere de l'adresse ; « , » et « ; » valent « . » (AZERTY sans MAJ) ; faux s'il est refuse */
	bool Taper(TCHAR C);
	void Effacer();
	bool AdresseValide() const;

	void Avancer(float Dt);
	/** Une touche (ou un clic) : passe un logo si permis, ouvre le menu depuis le titre ; vrai si elle est prise */
	bool Touche();
	/** Flèche haut (-1) ou bas (+1) dans le menu, en boucle */
	void Deplacer(int32 Sens);
	void RetourTitre();
	/** Entrée sur le choix tenu ; rend le choix (Jouer ouvre le QG) */
	EHotPointChoixLanceur Valider();

private:
	void Passer(EHotPointEtapeLanceur Suivante);
};

UCLASS()
class HOTPOINT_API UHotPointLanceur : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointLanceur* De(const UWorld* Monde);

	/** Le titre et le QG sont voulus : Tools\Jouer.bat (-Titre) ou le jeu fabrique (sauf -SansTitre) ; jamais pendant les essais */
	static bool TitreVoulu();
	/** L'adresse de ce PC sur le reseau local, a donner a l'autre joueur (vide si aucune) */
	static FString AdresseLocale();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	const FHotPointLanceurEtat& GetEtat() const { return Etat; }
	FHotPointLanceurEtat& GetEtatModifiable() { return Etat; }
	/** Le titre est encore à l'écran (TL3 : le lobby s'ouvre après) */
	bool EstALEcran() const { return Ecran.IsValid() || (bVoulu && Etat.Etape != EHotPointEtapeLanceur::Fini); }
	UTexture2D* GetImageTitre() const { return ImageTitre; }
	/** Secondes depuis le début du processus quand le titre s'est montré (-1 : pas encore) */
	double GetTitreMontreS() const { return TitreMontreS; }

	/** Appelé par l'écran : touche, flèches, validation */
	void SurTouche();
	void SurDeplacer(int32 Sens);
	void SurValider();
	void SurRetour();
	void SurTaper(TCHAR C);
	void SurEffacer();
	void SurColler();
	void RetourApresElimination();
	void ChercherVille(bool bPolice, const FHotPointApparence& Apparence, const FHotPointChoixSalon& Equipement);
	bool UtiliseManette() const { return bManette; }
	void IndiquerManette(bool bActive) { bManette = bActive; }
	void SurSurvol(int32 Choix);

	/** Pose l'écran tout de suite (commande HotPoint.Lanceur.Ouvrir : contrôles sans fenêtre) */
	void Ouvrir(bool bLogos);

private:
	bool Tic(float Dt);
	void Poser();
	void Retirer();
	void PrendreLaMain();
	void Appliquer(EHotPointChoixLanceur Choix);
	void SurEchec(UWorld* Monde, const FString& Detail);
	void SurCarteChargee(UWorld* Monde);

	FHotPointApparence ApparenceDepart;
	FHotPointChoixSalon EquipementDepart;
	bool bPoliceDepart = false;
	FString VilleQuittee;
	double ExclueJusqua = 0.0;
	bool bCarteCible = false;
	bool bRecherche = false;
	int32 NumeroRecherche = 0;
	double ConnexionDepuis = 0.0;
	bool bManette = false;
	FHotPointLanceurEtat Etat;
	TSharedPtr<SWidget> Ecran;
	FTSTicker::FDelegateHandle Tictac;
	bool bVoulu = false;
	/** Il a choisi REJOINDRE : une coupure le ramene a la case de l'adresse */
	bool bRejoint = false;
	FDelegateHandle EchecReseau;
	FDelegateHandle EchecVoyage;
	FDelegateHandle CarteChargee;
	/** Réglages ouverts depuis le titre : l'écran revient quand le menu du pack se ferme */
	bool bReglagesOuverts = false;
	float ReglagesDepuisS = 0.f;
	double TitreMontreS = -1.0;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> ImageTitre;
};
