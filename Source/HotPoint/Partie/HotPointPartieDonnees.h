// Les tables de la partie (une table par chiffre, socle L24) :
//   - Data/Partie/Partie.csv           (Name, valeur, description) : vies, réapparition, remplacement, déconnexion, inactif, compteur…
//   - Data/Partie/PartieMoments.csv    (Name, debut_s, description) : l'heure de départ de chaque moment ; seule source des heures
//   - Data/Interface/Annonces.csv      (Name, moment, decalage_s, destinataires, bandeau_s, voix, texte) : table unique des annonces
//     (L23, propriété du lot 07) ; une annonce « à l'heure » est dite à debut(moment) + decalage_s, une annonce sans moment est dite
//     par un système (ServeurAnnoncer).
// Les CSV sont lus directement (HotPointUI::LireCsv, comme Data/Salon.csv et Data/Interface.csv) : changer un chiffre ne coûte rien.

#pragma once

#include "CoreMinimal.h"
#include "Partie/HotPointPartieTypes.h"

namespace HotPointPartieDonnees
{
	struct FMoment
	{
		EHotPointMomentPartie Moment = EHotPointMomentPartie::Attente;
		float DebutS = 0.f;
	};

	struct FLigneAnnonce
	{
		FName Cle;
		/** Vrai : dite à l'heure (Moment + DecalageS) ; faux : dite par un système */
		bool bALHeure = false;
		EHotPointMomentPartie Moment = EHotPointMomentPartie::Attente;
		float DecalageS = 0.f;
		EHotPointDestinataires Destinataires = EHotPointDestinataires::Tous;
		float BandeauS = 0.f;
		FName Voix;
		/** Une annonce sans heure n'est pas redite avant ce délai [s] (NOVICES : 60 ; 0 : toujours) */
		float IntervalleMinS = 0.f;
		/** 07.7 : le titre court du flash info, en capitales (colonne titre ; vide : le texte seul) */
		FString Titre;
		FString Texte;

		/** L'heure de partie [s] d'une annonce à l'heure */
		float Instant() const;
	};

	/** Un réglage numérique de Partie.csv ; `ParDefaut` (et un avertissement) s'il manque */
	float Reglage(const TCHAR* Nom, float ParDefaut);
	/** Un réglage texte de Partie.csv (vide s'il manque) */
	FString ReglageTexte(const TCHAR* Nom);
	/** Un réglage numérique de Data/Partie/Extraction.csv (tronc commun de l'extraction, chose 14) ; `ParDefaut` s'il manque */
	float ReglageExtraction(const TCHAR* Nom, float ParDefaut);
	/** Un réglage texte de Data/Partie/Extraction.csv (vide s'il manque) */
	FString ReglageExtractionTexte(const TCHAR* Nom);

	/** Les moments de PartieMoments.csv, dans l'ordre des heures (Attente n'y est pas) */
	const TArray<FMoment>& Moments();
	/** L'heure de départ d'un moment [s] ; Attente : -infini */
	float Debut(EHotPointMomentPartie Moment);
	/** Le moment de la partie à cette heure (à partir de MiseEnPlace) */
	EHotPointMomentPartie MomentA(float HeureS);

	const TArray<FLigneAnnonce>& Annonces();
	const FLigneAnnonce* Annonce(FName Cle);

	/** Relit les trois CSV (essais, réglage à chaud) */
	void Recharger();

	/** L'interrupteur général (Partie.csv, `regles_actives`) : faux = aucun service des règles n'est créé dans les mondes de jeu
	 *  (Partie, Vies, Compteur, Réapparition, Présence, Piste, Pièges, Progression). Lu à la création de chaque monde. */
	bool ReglesActives();
	/** Essais : force l'interrupteur (non défini = la table) */
	void ForcerReglesActives(TOptional<bool> Valeur);

	/** Contrôle des tables : chaque moment une fois, heures croissantes, annonces vers des moments connus, destinataires connus */
	bool Verifier(TArray<FString>& Erreurs);
}
