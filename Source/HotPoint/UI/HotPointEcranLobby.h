// TL3 (19/12) : l'écran du lobby (fiche TASKS/TL3-lobby.md ; images validées : Docs/Style/salon_maquette_1511/images_v2).
// JOUER (camp, équipe, groupe, invitations), ÉQUIPEMENT, RÉSERVE, MARCHÉ, GARAGE, CARRIÈRE, et le grand bouton LANCER LA PARTIE.
//
// L'écran ne décide rien : il montre ce que le serveur a envoyé (AHotPointLobbyEtat, AHotPointLobbyJoueur, UHotPointSalon) et
// envoie des demandes (AHotPointLobbyJoueur::ServerDemander). Dessiné en Slate comme le lanceur, sur une toile de 1920 × 1080.
// Souris ; clavier (flèches, Entrée, A et E pour les onglets, Échap) ; manette (croix, A, LB et RB, B).

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Personnages/HotPointPersonnagesDonnees.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "UI/HotPointPreparationGraphique.h"
#include "HotPointEcranLobby.generated.h"

class SWidget;
class UHotPointPresentoir;
class UHotPointSceneLobby;
enum class EHotPointDemandeLobby : uint8;
class UTexture2D;

enum class EHotPointOngletLobby : uint8
{
	Jouer,
	Equipement,
	Reserve,
	Marche,
	Garage,
	Carriere,
	/** T11 : tenue, peau, cheveux, barbe, carrure */
	Personnage,
	/** T13 */
	Competences,
	/** T15 : la planque du voleur, le commissariat du policier */
	Planque,
	Nombre
};

/** Ce que l'écran montre */
enum class EHotPointVueLobby : uint8
{
	Cachee,
	Lobby,
	/** Lancé : en attendant que son personnage soit né et la ville chargée autour de lui */
	EntreeEnVille,
	/** En ville, sa partie est finie : une ligne « retour au lobby » */
	RetourPropose
};

UCLASS()
class UHotPointEcranLobby : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointEcranLobby* De(const UWorld* Monde);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Une image du projet (fichier de Data/ ou texture du contenu), gardée ; nulle si elle manque */
	UTexture2D* Image(const FString& Chemin);

	EHotPointVueLobby GetVue() const { return Vue; }
	FHotPointPreparationGraphique Preparation;
	float GetVueDepuisS() const { return VueDepuisS; }
	/** Depuis la dernière réponse du serveur (secondes) */
	float GetMessageDepuisS() const { return MessageDepuisS; }

	/** Échap puis RÉGLAGES : le menu du pack, comme depuis le titre */
	void OuvrirReglages();

	// ---- L'état de l'écran (ce qu'on regarde ; rien de cela ne part au serveur) ----
	EHotPointOngletLobby Onglet = EHotPointOngletLobby::Jouer;
	/** Catégorie montrée dans l'équipement, la réserve et le marché (-1 : tout) */
	int32 Categorie = -1;
	/** La page du marché et de la réserve (20 articles par page) */
	int32 Feuille = 0;
	FName Article;
	/** T16 : l'arme ouverte à l'atelier (Data/Armes.csv) */
	FName ArmeAtelier;
	/** T13 : le dernier mot du serveur en arrivant sur l'onglet : on ne montre que ce qui vient après */
	EHotPointOngletLobby MotOnglet = EHotPointOngletLobby::Nombre;
	FString MotAvant;
	FName Voiture;
	bool bMenu = false;
	/** Le dernier bilan déjà regardé */
	int32 BilanVu = 0;
	/** T11 : son personnage tel qu'il le règle (rien : celui que le serveur a) ; envoyé une demi-seconde après le dernier clic */
	TOptional<FHotPointApparence> Brouillon;
	float BrouillonDepuisS = 0.f;
	bool bBrouillonEnvoye = false;
	/** L'angle de son personnage dans l'onglet PERSONNAGE (flèches de rotation) */
	float Angle = 0.f;
	/** Les joueurs montrés en 3D, dans l'ordre de la scène (le premier : lui) */
	TArray<TWeakObjectPtr<class APlayerState>> Montres;
	UHotPointSceneLobby* GetScene() const { return Scene; }
	/** L'apparence affichée : le brouillon, sinon celle du serveur */
	FHotPointApparence ApparenceMontree() const;
	void Regler(const FHotPointApparence& Nouvelle);

	// ---- UI1 (26/12) : le présentoir 3D du marché et du garage, les bruits ----
	/** L'article que la page dessinée montre en 3D (vide : aucun) */
	FName Presente;
	/** Outil : l'article mis de force sur le présentoir (HotPoint.Presentoir.Photo) */
	FName PhotoVoulue;
	UHotPointPresentoir* GetPresentoir() const { return Presentoir; }
	/** Un modèle est à l'écran : la souris peut le tourner */
	bool EstPresente() const;
	/** Ce qu'il vient de demander : la réponse du serveur choisit le bruit */
	void NoterDemande(EHotPointDemandeLobby Quoi, FName Quel, int32 Nombre);
	/** Combien de fois il est parti en ville : change l'image d'entrée */
	int32 NumeroEntree = 0;

	/** La case tenue (clavier, manette, souris) */
	uint32 Tenue = 0;

private:
	bool Tic(float Dt);
	void Passer(EHotPointVueLobby Nouvelle);
	void Poser();
	void Retirer();
	void PrendreLaMain();
	void RendreLaMain();

	void SuivreScene(UWorld* Monde, float Dt);
	void SuivrePresentoir(UWorld* Monde, float Dt);
	void SonnerReponse(bool bBonne);

	UPROPERTY(Transient)
	TObjectPtr<UHotPointPresentoir> Presentoir;
	float PresentoirVideS = 0.f;
	int32 DerniereDemande = -1;
	FName DernierArticle;
	int32 DernierNombre = 0;

	UPROPERTY(Transient)
	TObjectPtr<UHotPointSceneLobby> Scene;
	TSharedPtr<SWidget> Ecran;
	FTSTicker::FDelegateHandle Tictac;
	EHotPointVueLobby Vue = EHotPointVueLobby::Cachee;
	float VueDepuisS = 0.f;
	float PionDepuisS = 0.f;
	float MessageDepuisS = 1000.f;
	int32 NumeroMessage = 0;
	bool bReglagesOuverts = false;
	float ReglagesDepuisS = 0.f;
	/** Le rendu de la ville est coupé derrière le lobby (la carte graphique se repose) */
	bool bRenduCoupe = false;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UTexture2D>> Images;
};
