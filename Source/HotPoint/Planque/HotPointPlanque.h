// T15 (25/12, fiche TASKS/T13-T15-competences-planque.md ; règles : Docs/GDD-COMPLET/05) : la planque du voleur et le commissariat du
// policier : des installations à niveaux, montées avec de l'argent, du butin gardé et des parties jouées.
//
//   - Data/Planque/Modules.csv, Niveaux.csv, Logements.csv, Reglages.csv ; seules les installations qui ont un effet dans le jeu y sont.
//   - Un chantier avance d'un cran par vraie partie, jamais avec l'horloge ; on peut payer pour finir tout de suite.
//   - Le PROJET : l'installation que le voleur prépare ; à sa sortie, les objets qui lui manquent sont gardés au lieu d'être vendus
//     (leur valeur compte pour son camp, pas pour sa poche). Le choix « vendre ou construire » se fait donc avant de partir.
//   - Le blanchiment : l'argent sale devient propre, moins une part.
//   - Une installation dont il n'a plus le niveau (« Partir et revenir ») dort jusqu'à ce qu'il le retrouve.
// Le client demande, le serveur décide ; tout est dans la sauvegarde du salon et ne part qu'à lui.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NarrativeSavableComponent.h"
#include "Salon/HotPointSalon.h"
#include "HotPointPlanque.generated.h"

struct FHotPointXpPartie;
class UHotPointSac;

namespace HotPointPlanque
{
	struct FNiveau
	{
		int32 Niveau = 1, NiveauJoueur = 1, Prix = 0, Parties = 1;
		bool bSale = false;
		TArray<TPair<FName, int32>> Objets;
		float Valeur = 0.f;
	};
	struct FModule
	{
		FName Nom, Effet;
		bool bPolice = false;
		FString NomAffiche, Phrase;
		TArray<FNiveau> Niveaux;
	};
	struct FLogement
	{
		FName Nom;
		FString NomAffiche, Phrase;
		int64 FortuneMin = 0;
		int32 Prix = 0, Installations = 0;
		/** T107 : à payer par partie qui rapporte ($) */
		int32 Charges = 0;
	};
	const TArray<FModule>& Modules();
	const FModule* Trouver(FName Nom);
	const TArray<FLogement>& Logements();
	float Reglage(const TCHAR* Nom, float ParDefaut);
	/** « Bijoux », « Lingot »… */
	FString NomObjet(FName Objet);
	void Recharger();
	bool Verifier(TArray<FString>& Erreurs);
}

USTRUCT()
struct FHotPointInstallation
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FName Module;
	/** Le niveau construit (0 : rien encore) */
	UPROPERTY(SaveGame)
	uint8 Niveau = 0;
	/** Parties avant la fin des travaux du niveau suivant (0 : aucun chantier) */
	UPROPERTY(SaveGame)
	uint8 Reste = 0;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointPlanque : public UActorComponent, public INarrativeSavableComponent
{
	GENERATED_BODY()

public:
	struct FCondition
	{
		FString Texte;
		bool bOk = false;
	};

	UHotPointPlanque();
	static UHotPointPlanque* De(const AActor* Acteur);

	int32 Niveau(FName Module) const;
	/** Le niveau qui sert vraiment : celui construit, dans la limite de son niveau de joueur */
	int32 NiveauActif(FName Module) const;
	int32 Chantier(FName Module) const;
	int32 Chantiers(bool bPolice) const;
	int32 ChantiersMax() const;
	/** Installations construites ou en travaux ; les places de son logement (la police n'a pas de limite) */
	int32 Installations(bool bPolice) const;
	const HotPointPlanque::FLogement& Logement() const;
	const HotPointPlanque::FLogement* LogementSuivant() const;
	int32 Objets(FName Objet) const;
	const TArray<FHotPointStock>& GetButin() const { return Butin; }
	FName GetProjet() const { return Projet; }
	/** L'argent mis dans la planque : il fait partie de sa fortune */
	int64 GetInvesti() const { return Investi; }
	/** Le niveau suivant et ce qu'il demande ; vrai si tout y est */
	const HotPointPlanque::FNiveau* Suivant(FName Module) const;
	int32 PrixDe(const HotPointPlanque::FNiveau& N) const;
	bool PeutConstruire(FName Module, TArray<FCondition>* Conditions = nullptr, FString* Raison = nullptr) const;
	/** Finir les travaux en cours tout de suite */
	int32 PrixFinir(FName Module) const;
	bool PeutDemenager(FString* Raison = nullptr) const;
	/** La part perdue en blanchissant [%] */
	int32 FraisPct() const;
	int32 PrixButin(FName Objet) const;
	/** Le bonus de ses installations dans ce camp, sans plafond */
	float Valeur(FName Effet, bool bPolice) const;
	const FString& GetMessage() const { return Message; }
	/** Ce que la dernière partie a changé (bilan) */
	const TArray<FString>& GetNouvelles() const { return Nouvelles; }
	int32 GetGain() const { return Gain; }

	void DemanderConstruire(FName Module);
	void DemanderFinir(FName Module);
	void DemanderProjet(FName Module);
	void DemanderDemenager();
	void DemanderBlanchir(int32 Dollars);
	void DemanderVendre(FName Objet);

	// ---- Serveur seulement ----
	bool ServeurConstruire(FName Module, FString* Raison = nullptr);
	bool ServeurFinir(FName Module, FString* Raison = nullptr);
	/** Choisit le projet (le même : l'enlève) */
	bool ServeurProjet(FName Module, FString* Raison = nullptr);
	bool ServeurDemenager(FString* Raison = nullptr);
	/** Rend l'argent propre reçu */
	int32 ServeurBlanchir(int32 Dollars, FString* Raison = nullptr);
	bool ServeurVendre(FName Objet, FString* Raison = nullptr);
	/** À la sortie, avant la vente : garde ce que demande son projet ; rend la valeur gardée */
	int32 ServeurAvantDepot(UHotPointSac* Sac);
	/** À la fin de la partie : avance les travaux, et rend l'argent qui arrive vraiment dans sa poche */
	int32 ServeurFinDePartie(const FHotPointXpPartie& Feuille, int32 Dollars, bool bSorti);
	/** Il est resté assez longtemps pour que la partie compte (travaux, livraisons) : entrer et sortir ne suffit pas */
	static bool VraiePartie(const FHotPointXpPartie& Feuille);
	void ServeurDebutPartie();
	void ServeurDonnerButin(FName Objet, int32 Quantite);
	void ServeurProfilNeuf();

	//~ INarrativeSavableComponent
	virtual void PrepareForSave_Implementation() override {}
	virtual void Load_Implementation() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Server, Reliable)
	void RpcConstruire(FName Module);
	UFUNCTION(Server, Reliable)
	void RpcFinir(FName Module);
	UFUNCTION(Server, Reliable)
	void RpcProjet(FName Module);
	UFUNCTION(Server, Reliable)
	void RpcDemenager();
	UFUNCTION(Server, Reliable)
	void RpcBlanchir(int32 Dollars);
	UFUNCTION(Server, Reliable)
	void RpcVendre(FName Objet);

	bool Repondre(bool bBon, const FString& Texte, FString* Raison);
	/** Le salon, s'il peut agir maintenant (serveur, hors partie) ; sinon nul et la raison */
	UHotPointSalon* Pret(FString* Raison);
	UHotPointSalon* Salon() const;
	FHotPointInstallation& Installation(FName Module);
	const FHotPointInstallation* Trouver(FName Module) const;

	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointInstallation> Liste;
	UPROPERTY(Replicated, SaveGame)
	uint8 Palier = 1;
	/** Objets rapportés et gardés */
	UPROPERTY(Replicated, SaveGame)
	TArray<FHotPointStock> Butin;
	UPROPERTY(Replicated, SaveGame)
	FName Projet;
	UPROPERTY(Replicated, SaveGame)
	int64 Investi = 0;
	UPROPERTY(Replicated)
	FString Message;

	TArray<FString> Nouvelles;
	int32 Gain = 0;
	/** Dans cette partie : la valeur gardée, et celle des objets vendus */
	int32 Retenue = 0, Vendus = 0;
	double FenetreS = 0.0;
	int32 Demandes = 0;
};
