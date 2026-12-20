// T91 (20/12) : la révélation par le niveau (fiche TASKS/T91-revelation.md ; Docs/GDD-COMPLET/16 §3) : le débutant ne voit que
// l'essentiel. Le serveur calcule tout dès le niveau 1 ; seul ce que le joueur a sous les yeux ou en main change.
// Table : Data/Interface/Revelation.csv. Un nouvel écran ou appareil demande Ouvert(joueur, clé) avant de se montrer.
// Ceci n'est PAS une protection : un achat ou une action interdits sont refusés par le serveur (Salon/HotPointSalon.cpp).

#pragma once

#include "CoreMinimal.h"

class AActor;

namespace HotPointRevelation
{
	struct FLigne
	{
		FName Cle;
		/** Niveau du voleur */
		int32 Niveau = 1;
		FString Genre;
		/** « BOUTIQUE:article » ou « PROGRESSION:réglage » : le même niveau y est écrit, l'essai vérifie qu'ils sont égaux */
		FString Source;
		/** Faux : pas encore construit, jamais montré */
		bool bPret = false;
		FString Tache;
		FString Nom;
	};

	const TArray<FLigne>& Lignes();
	const FLigne* Trouver(FName Cle);
	void Recharger();

	/** Construit, et le niveau est atteint ; une clé inconnue est fermée */
	bool Ouvert(FName Cle, int32 NiveauVoleur);
	/** Le même, pour ce joueur (niveau envoyé par le serveur à lui seul ; sans profil : niveau 1) */
	bool Ouvert(const AActor* Joueur, FName Cle);
	int32 NiveauVu(const AActor* Joueur);

	void Verifier(TArray<FString>& Erreurs);
}

/** Les trois premières parties : la dernière erreur du joueur choisit l'astuce du prochain chargement. Sur ce PC seulement ; aucune règle
 *  de jeu n'en dépend. En attendant le Récit du coup (T74), l'erreur est la dernière chose que son écran lui a dite. */
struct FHotPointDebutant
{
	static constexpr int32 Parties = 3;

	int32 Finies = 0;
	/** Une source de FilCentral.csv, VIE_PERDUE, BOUCLAGE, ou PREMIERE (rien encore) */
	FName Erreur = TEXT("PREMIERE");

	bool EstDebutant() const { return Finies < Parties; }

	static FHotPointDebutant Lire();
	/** Rien dans l'éditeur ni dans un essai (-ProfilPersonnage) : la mémoire du joueur n'y est jamais touchée */
	static void NoterErreur(FName Erreur);
	static void NoterFinDePartie();
};
