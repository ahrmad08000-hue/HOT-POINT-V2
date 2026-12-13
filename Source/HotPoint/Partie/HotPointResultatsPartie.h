// Les résultats de la partie, envoyés une fois à la fermeture (atelier B, lot 01 n° 16 ; règles : fiche 01 « Fermeture », B7, B8,
// socle L35 ; méthode : fiche TASKS/TR1-regles-atelier-b.md, chose 13).
//
// À la fermeture (46:00, ou après une fin plus tôt), le serveur assemble UN enregistrement : le bilan du compteur (gagnant,
// totaux, une ligne par joueur), l'expérience de chacun (UHotPointProgressionPartie) et les joueurs partis sans revenir (« partie
// quittée » : ni bonus de victoire ni XP de temps, B7). Il l'envoie par OnResultats (lot 06 : argent et XP au profil du salon ;
// lot 08 : Nakama) et, tant que Nakama n'est pas là (L35), l'écrit en local : Saved/HotPoint/Resultats/partie_AAAAMMJJ_HHMMSS.json
// (Partie.csv : ecrire_resultats). Rien ne sort de la machine. Une partie suivante (ServeurDemarrer après la fermeture) repart de
// zéro : chaque service se remet à zéro à la mise en place.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointResultatsPartie.generated.h"

class APlayerState;
struct FHotPointAbsence;

/** Le résultat d'un joueur */
struct FHotPointResultatJoueur
{
	/** L'identifiant en ligne, sinon le nom */
	FString Identite;
	FString Nom;
	EHotPointEquipe Camp = EHotPointEquipe::Aucune;
	EHotPointEtatVie EtatFinal = EHotPointEtatVie::HorsPartie;
	int32 ViesPerdues = 0;
	int32 Dollars = 0;
	int32 Arrestations = 0;
	int32 Extractions = 0;
	bool bGagnant = false;
	/** GD §9 bis : renfort, et l'argent gagné pour lui (Dollars + renfort) */
	bool bRenfort = false;
	int32 DollarsGagnes = 0;
	int32 XpTotale = 0;
	int32 NiveauAvant = 0;
	int32 NiveauApres = 0;
	/** Parti sans revenir à temps (L10) : ni bonus de victoire ni XP de temps */
	bool bPartieQuittee = false;
};

/** Le résultat d'une partie (un seul enregistrement) */
struct FHotPointResultatsPartie
{
	/** Heure locale de la fermeture (AAAA-MM-JJ HH:MM:SS) */
	FString Date;
	float HeureFinS = 0.f;
	EHotPointEquipe Gagnant = EHotPointEquipe::Aucune;
	int32 DollarsVoleurs = 0;
	int32 DollarsPolice = 0;
	int32 ArrestationsConfirmees = 0;
	TArray<FHotPointResultatJoueur> Joueurs;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurResultats, const FHotPointResultatsPartie& /*Resultats*/);

UCLASS()
class UHotPointResultatsPartie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointResultatsPartie* Get(const UObject* Contexte);

	/** Serveur : les résultats, une fois par partie, à la fermeture (lot 06 : profil du salon ; lot 08 : Nakama) */
	FHotPointSurResultats OnResultats;

	/** Le dernier enregistrement envoyé (serveur ; vide avant la première fermeture) */
	const FHotPointResultatsPartie& GetDerniers() const { return Derniers; }
	/** Le chemin du dernier fichier écrit (vide si rien n'a été écrit) */
	const FString& GetDernierFichier() const { return DernierFichier; }
	/** Le dossier des fichiers (Saved/HotPoint/Resultats par défaut ; les essais en prennent un autre) */
	void DefinirDossier(const FString& Dossier) { DossierFichiers = Dossier; }

	/** Le texte JSON d'un enregistrement (une ligne par joueur) */
	static FString EnJson(const FHotPointResultatsPartie& R);

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	bool EstServeur() const;
	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void Envoyer();

	/** Le bilan du compteur (au bilan) ; propriété suivie : un joueur parti entre le bilan et la fermeture y devient nul */
	UPROPERTY()
	FHotPointBilanPartie Bilan;
	bool bBilan = false;
	bool bEnvoye = false;
	/** Les joueurs partis sans revenir pendant cette partie */
	TArray<FHotPointResultatJoueur> Quittees;
	FHotPointResultatsPartie Derniers;
	FString DernierFichier;
	FString DossierFichiers;
	FDelegateHandle HMoment, HBilan, HAbsenceFinie;
};
