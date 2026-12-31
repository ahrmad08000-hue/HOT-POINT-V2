// 07.24 (2e partie, 07/12, session Développement) : l'écran d'ENTRÉE EN PARTIE (fiche 07, B11 et (q)).
//
// Pendant le chargement bloquant de la carte, notre écran est donné au lecteur de chargement du moteur (MoviePlayer.h l.135-195),
// qui le dessine sur son propre fil ; après la carte, le même écran reste posé sur la vue du jeu tant que le joueur n'est pas prêt
// (méthode du jeu d'exemple Lyra, CommonLoadingScreen), puis fondu de 0,5 s.
// Barre vraie en trois étapes (P2) : CARTE, JOUEURS, DÉPART. Image et astuces de son camp (Data/Interface/Astuces.csv), une astuce
// toutes les 8 s, jamais deux fois de suite. Le camp vient de l'état du joueur envoyé par le serveur : le client ne décide rien.
// Quand : arrivée chez un serveur (PendingNetGame) ou changement de carte après le premier ; jamais sur un serveur ni sans image.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "UI/HotPointPreparationGraphique.h"
#include "HotPointEntreePartie.generated.h"

class SWidget;
struct FWorldContext;
class UWorld;

namespace HotPointEntree
{
	enum class ECamp : uint8 { Inconnu, Voleur, Police };

	struct FAstuce
	{
		FName Cle;
		ECamp Camp = ECamp::Inconnu;   // Inconnu = les deux camps
		FString Texte;
		/** T91 : les erreurs du joueur auxquelles cette astuce répond */
		TArray<FName> Erreurs;
	};

	/** Lit Data/Interface/Astuces.csv (colonnes Name,camp,texte,erreurs) */
	TArray<FAstuce> LireAstuces();

	/** Choisit l'astuce suivante : de son camp ou commune, jamais la même que Precedente ; INDEX_NONE si aucune */
	int32 ChoisirAstuce(const TArray<FAstuce>& Astuces, ECamp Camp, int32 Precedente, FRandomStream& Hasard);

	/** T91 : l'astuce qui répond à cette erreur du voleur ; INDEX_NONE si aucune */
	int32 AstuceDErreur(const TArray<FAstuce>& Astuces, FName Erreur);

	/** L'état partagé entre le jeu et le dessin (le dessin peut tourner sur le fil du chargement) */
	struct FEtat
	{
		FCriticalSection Verrou;
		TArray<FAstuce> Astuces;
		int32 Etape = 0;              // 0 CARTE en cours, 1 JOUEURS en cours, 2 DÉPART en cours, 3 prêt
		ECamp Camp = ECamp::Inconnu;
		int32 ImageCamp = 0;
		double Debut = 0.0;           // FPlatformTime au début du chargement
		int32 Astuce = INDEX_NONE;
		int64 Creneau = -1;
		/** T91 : débutant (voleur) : cette seule astuce pendant tout le chargement */
		int32 AstuceFixe = INDEX_NONE;
		float Opacite = 1.f;
		FHotPointPreparationGraphique Preparation;
		FRandomStream Hasard;
		TArray<TSharedPtr<struct FSlateDynamicImageBrush>> ImagesVoleur, ImagesPolice;
		TSharedPtr<struct FSlateDynamicImageBrush> ImageTitre;
		FVector2f TailleImage = FVector2f(1280.f, 720.f);
	};
}

UCLASS()
class UHotPointEntreePartie : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Montre l'écran posé sur la vue pendant DureeS (commande HotPoint.Entree.Montrer : capture de l'écran) */
	void Montrer(float DureeS);

private:
	void SurAvantCarte(const FWorldContext& Contexte, const FString& Carte);
	void SurApresCarte(UWorld* Monde);
	bool Tic(float Dt);
	void Commencer();
	void Poser();
	void Retirer();
	void PasserEtape(int32 Nouvelle);
	TSharedRef<SWidget> NouvelEcran();

	TSharedPtr<HotPointEntree::FEtat> Etat;
	TSharedPtr<SWidget> Ecran;
	bool bActif = false;
	bool bPremierFait = false;
	bool bDemonstration = false;
	double FinDemonstration = 0.0;
	double FonduDebut = -1.0;
	FTSTicker::FDelegateHandle Tictac;
	FDelegateHandle HAvant, HApres;
};
