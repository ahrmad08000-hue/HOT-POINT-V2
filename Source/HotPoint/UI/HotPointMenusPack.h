// POINT CHAUD : le pack de menus du créateur (Content/UltimateMenu, « Ultimate Menu System ») branché sur NOS réglages.
// Décision du créateur (14/11, 22 h 35) : « Pourquoi ne pas utiliser le pack que j'ai donné (UI) et que ce soit possible de modifier
// directement dans les réglages ? ». Son menu s'ouvre sur ÉCHAP ; ses barres de réglage lisent et écrivent nos valeurs (une seule
// source : HotPointReglages et les réglages tenus par UHotPointMenuPause). Rien du pack n'est réécrit ici : ses écrans sont atteints
// par réflexion (noms de fonctions et d'événements lus le 14/11, Tools/joueur/menus_*.py).
//
// Convention : dans un panneau du pack, une barre de réglage (WB_SingleSettingBar) nommée « HP_<Clé> » est reliée au réglage <Clé> :
// ChampDeVision, Vue, Sensibilite, Inverser, VolumeGeneral, puis les réglages d'image (ModeFenetre, Resolution, QualiteGenerale...). Le panneau appelle BrancherPanneau à sa construction.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "HotPointMenusPack.generated.h"

class UUserWidget;
class UWidget;

/** Écoute une barre de réglage du pack : chaque changement du joueur est écrit dans notre réglage */
UCLASS()
class UHotPointBarreReglage : public UObject
{
	GENERATED_BODY()

public:
	FName Cle;
	TWeakObjectPtr<UWidget> Barre;
	/** Nombre de fois où notre valeur doit encore être posée dans la barre (elle finit de se construire après son écran) */
	int32 AffichagesRestants = 0;
	/** Les événements de la barre, tels que le pack les déclare (pour lire leur valeur sans connaître leur type à l'avance) */
	TMap<FName, TWeakObjectPtr<UFunction>> Signatures;

	UFUNCTION()
	void SurGlissiere();

	UFUNCTION()
	void SurChoix();

	UFUNCTION()
	void SurSelection();

	UFUNCTION()
	void SurBouton();

	virtual void ProcessEvent(UFunction* Function, void* Parms) override;
};

/** L'état du branchement : les écoutes vivantes, l'enregistrement différé */
UCLASS()
class UHotPointMenusPackEtat : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<TObjectPtr<UHotPointBarreReglage>> Ecoutes;

	/** Prochaine demande de construction du widget maître du pack [s du monde] */
	double ProchainePreparation = 0.0;

	/** La fonction dont on attend la nouvelle touche (page Touches) ; aucune : NAME_None */
	FName FonctionCapturee;

	/** Fin de l'attente d'une touche [s réelles] : sans touche, la capture s'annule */
	double FinCapture = 0.0;

	/** La fenêtre réelle a été écrite dans les réglages d'affichage (une fois par lancement) */
	bool bFenetreLue = false;

	/** Avant le prochain regard sur la page affichée [s] */
	float ProchainSuivi = 0.f;

	/** Écran déjà habillé pour cette instance du menu. */
	TWeakObjectPtr<UUserWidget> PauseHabillee;

	FTimerHandle Enregistrement;
};

UCLASS()
class UHotPointMenusPack : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Le pack de menus est posé : l'instance de jeu sait servir ses écrans */
	static bool Disponible(const UWorld* Monde);

	/** Fait construire le widget maître du pack dès que le joueur est là (appelé de temps en temps ; ne fait rien ensuite) */
	static void Preparer(UWorld* Monde);

	/** À chaque image : tant que le menu est ouvert, relie les barres de la page affichée (onglets compris) et y pose nos valeurs */
	static void Suivre(UWorld* Monde, float DeltaTime);
	static int32 SecondesFenetre();
	static void SuivreFenetre(UWorld* Monde);

	/** Page Touches : on attend la nouvelle touche d'une fonction (la prochaine touche ou le prochain bouton de souris est pour nous) */
	static bool CaptureEnCours(const UWorld* Monde);

	/** Page Touches : la touche reçue pendant l'attente (ÉCHAP annule) */
	static void RecevoirTouche(UWorld* Monde, const FKey& Touche);

	/** Ouvre le menu de pause du pack ; faux si le pack n'est pas là */
	static bool Ouvrir(UWorld* Monde);

	/** Le menu du pack est à l'écran (pause ou une de ses pages) */
	static bool EstOuvert(const UWorld* Monde);

	/** Montre une page du pack par le chemin de sa classe (contrôles sans fenêtre) */
	static bool MontrerPage(UWorld* Monde, const FString& CheminDeClasse);

	/** Relie les barres « HP_<Clé> » de ce panneau à nos réglages : valeur affichée, puis chaque changement écrit et enregistré */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Menus", meta = (DefaultToSelf = "Panneau"))
	static void BrancherPanneau(UUserWidget* Panneau);

	/** Le bouton « Quitter le jeu » du menu de pause */
	UFUNCTION(BlueprintCallable, Category = "HotPoint|Menus", meta = (WorldContext = "Contexte"))
	static void QuitterLeJeu(const UObject* Contexte);

	/** Lit et écrit un de nos réglages par sa clé (unité de la barre : degrés, 0 ou 1, pour cent) */
	static bool Lire(const UWorld* Monde, FName Cle, double& Valeur);
	static bool Ecrire(UWorld* Monde, FName Cle, double Valeur);

	/** Ce que rend une barre du pack quand le joueur la change : un nombre, le nom d'un bouton, ou le texte choisi d'une liste */
	static void EcrireDepuisLaBarre(UWorld* Monde, FName Cle, const FString& Texte);
};
