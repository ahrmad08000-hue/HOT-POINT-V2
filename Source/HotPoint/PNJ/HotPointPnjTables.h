// Accès aux tables des civils (S11) : Data/PNJ/Gestes.csv, Foule.csv, Civils.csv (lues directement dans l'éditeur, tables livrées
// /Game/PNJ/Donnees/DT_Pnj* dans le jeu : Data/HotPointTableCsv.h). Relues au plus une fois par seconde.

#pragma once

#include "CoreMinimal.h"
#include "PNJ/HotPointPnjLignes.h"
#include "UObject/SoftObjectPath.h"

class FHotPointTableCsv;
class UAnimSequenceBase;

/** Une animation d'un groupe, prête à jouer */
struct FHotPointGestePnj
{
	FName Nom;
	FString Chemin;
	int32 Repetitions = 1;
	float Cadence = 1.f;
	float Fondu = 0.3f;
	float Poids = 1.f;
	/** Boucle de marche ou de fuite : vitesse de marche mesurée au pied d'appui [cm/s] (0 : inconnue) */
	float VitessePropreCms = 0.f;
};

/** Un groupe de Gestes.csv : ses débuts, ses boucles, ses fins */
struct FHotPointGroupeGestes
{
	TArray<FHotPointGestePnj> Debut;
	TArray<FHotPointGestePnj> Boucle;
	TArray<FHotPointGestePnj> Fin;

	bool EstVide() const { return Debut.Num() + Boucle.Num() + Fin.Num() == 0; }
};

namespace HotPointPnjTables
{
	FHotPointTableCsv& TableGestes();
	FHotPointTableCsv& TableFoule();
	FHotPointTableCsv& TableCivils();

	/** La ligne FOULE (valeurs par défaut de la structure si elle manque : écrit dans le journal) */
	const FHotPointLigneFoule& Foule();

	/** Un groupe de gestes (nul s'il n'existe pas) */
	const FHotPointGroupeGestes* Groupe(FName NomGroupe);

	/** Tous les groupes (essais) */
	const TMap<FName, FHotPointGroupeGestes>& Groupes();

	/** Un civil de Civils.csv */
	bool Civil(FName Nom, FHotPointLigneCivilPnj& Sortie);

	/** Tous les civils, dans l'ordre du CSV */
	const TArray<TPair<FName, FHotPointLigneCivilPnj>>& Civils();

	/** Le rôle est-il dans la colonne roles (PASSANT, COMMERCE, GARDE) ? */
	bool ARole(const FHotPointLigneCivilPnj& Ligne, const TCHAR* Role);

	/** Les vitesses d'un civil selon son allure [cm/s] */
	float VitesseMarche(const FHotPointLigneCivilPnj& Ligne);
	float VitesseFuite(const FHotPointLigneCivilPnj& Ligne);

	/** Une animation chargée (gardée en mémoire par le préchargement de la foule, UHotPointFoule) ; nulle si le chemin est faux */
	UAnimSequenceBase* Animation(const FString& Chemin);

	/** Tout ce que les civils chargeront pendant la partie : animations des gestes, corps, pistolet et sons (préchargement asynchrone) */
	TArray<FSoftObjectPath> ARecharger();

	/** « /Game/Dossier/Nom » → « /Game/Dossier/Nom.Nom » */
	FString CheminComplet(const FString& Chemin);

	/** La durée d'une animation [s], lue une fois puis gardée (le serveur s'en sert pour finir un geste à temps) */
	float DureeAnimation(const FString& Chemin);

	/** La vitesse propre d'une animation qui avance [cm/s], d'après son mouvement racine (0 si elle n'avance pas) */
	float VitessePropre(UAnimSequenceBase* Anim);

	/** La vitesse propre d'une ligne de locomotion : la mesure au pied d'appui de Gestes.csv, sinon le mouvement racine */
	float VitessePropre(const FHotPointGestePnj& Geste, UAnimSequenceBase* Anim);
}
