// T48 (24/12, fiche TASKS/T48-moteur-serrure.md) : le moteur de serrure. Il lit Data/Acces/ (Serrures, TypesSerrure, Methodes) et résout une
// tentative : quelle façon, combien de temps, quel bruit, quelle trace. Aucune serrure ni durée n'est écrite dans le code.
//   - E : la façon calme la plus rapide ; Maj + E : la façon forte, avec l'outil porté s'il y en a un.
//   - Le serveur choisit et compte le temps ; un client lit la même table pour l'invite seulement.
//   - Une façon dont la colonne « moteur » n'est pas « E » appartient à une autre tâche (codes T50…) : elle n'est pas proposée.
//   - T49 : une clé n'ouvre que les serrures de son lieu : celui qui demande une façon dit lequel.

#pragma once

#include "CoreMinimal.h"

class AActor;
class APawn;

namespace HotPointSerrures
{
	struct FMethode
	{
		FName Nom;
		FString Affiche;
		float DureeS = 0.f;
		float BruitM = 0.f;
		/** Le son (Data/SonsIndices.csv), la trace (Data/Indices_Traces.csv) et ce que l'acteur émet (Data/Signature/Emissions.csv) */
		FName Son, Trace, Emission;
		/** Ce qu'il faut porter : un seul de ces objets suffit ; vide : rien */
		TArray<FName> Objets;
		int32 Joueurs = 1;
		/** Elle fait sonner le lieu : c'est une façon forte (Maj + E) */
		bool bAlarme = false;
		/** Le moteur la résout en tenant E */
		bool bTenirE = false;
		/** Il faut la clé ou le badge de cette serrure (HotPointCles) */
		bool bCle = false;
	};

	struct FFacon
	{
		const FMethode* Methode = nullptr;
		float DureeS = 0.f;
	};

	struct FSerrure
	{
		FName Nom, TypeLieu, Type, Objectif;
		FString Affiche;
		int32 Niveau = 0;
		/** Les clés qui l'ouvrent (Cles.csv) et ceux qui les portent (Porteurs.csv) */
		TArray<FName> Cles, Porteurs;
		TArray<FFacon> Facons;
	};

	const TArray<FSerrure>& Toutes();
	const FSerrure* Trouver(FName Nom);
	/** La serrure d'un point de fouille (type de lieu, type de point) ; nulle s'il n'en a pas (une caisse) */
	const FSerrure* DuPoint(FName TypeLieu, FName Objectif);
	const FMethode* Methode(FName Nom);
	/** Les erreurs de lecture des tables (essais) */
	const TArray<FString>& Erreurs();

	/** La façon que ce joueur emploierait ; sans méthode s'il n'en a aucune */
	FFacon Choisir(const FSerrure& Serrure, const APawn* Acteur, bool bForte, FName Lieu = NAME_None);
	/** « E — Crocheter (6 s) / Maj + E — Forcer (2 s, alarme) » */
	FString Invite(const FFacon& Calme, const FFacon& Forte, bool bSonne);
	FString Secondes(float S);

	/** Serveur : la tentative commence. Une façon forte s'entend et marque la serrure tout de suite */
	void ServeurDebut(const FMethode& Methode, APawn* Acteur, const FVector& Lieu);
	/** Serveur : ça va s'ouvrir : une clé perd un usage. Faux si elle ne sert plus (la serrure a été changée entre-temps) */
	bool ServeurPayer(FName Methode, const FSerrure* Serrure, APawn* Acteur, FName Lieu);
	/** Serveur : elle s'arrête ; ouverte, une façon calme laisse sa trace */
	void ServeurFin(const FMethode& Methode, APawn* Acteur, const FVector& Lieu, bool bOuverte);
}
