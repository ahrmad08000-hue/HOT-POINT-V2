// Les petits outils communs de S13 (commerces, distributeurs, banque) : temps du serveur, camp d'un joueur, arme en main, regard,
// ligne de vue, maillages et gestes chargés par leur chemin, sac (payer, donner, retirer), crimes, places d'un lieu.

#pragma once

#include "CoreMinimal.h"
#include "Core/HotPointTypes.h"
#include "Crime/Lieux/HotPointTirageButin.h"
#include "Data/HotPointLieuxGeometrie.h"
#include "Ville/Commerces/HotPointVilleLignes.h"

class AActor;
class APawn;
class AHotPointPersonnage;
class UAnimSequence;
class UStaticMesh;
class USkeletalMesh;
class UWorld;

DECLARE_LOG_CATEGORY_EXTERN(LogHotPointVille, Log, All);

namespace HotPointVille
{
	/** Le temps du serveur (AGameStateBase::GetServerWorldTimeSeconds, GameStateBase.h l.72), le même sur toutes les machines */
	double TempsServeur(const UWorld* Monde);

	EHotPointEquipe EquipeDe(const AActor* Acteur);
	bool EstBandit(const AActor* Acteur);
	bool EstPolicier(const AActor* Acteur);

	/** Un personnage à pied, debout et libre (ni à terre, ni plaqué, ni menotté, ni en voiture) */
	bool EstLibreAPied(const AHotPointPersonnage* Perso);

	/** L'arme en main (NAME_None sans arme) et si c'est une arme à feu (le couteau n'en est pas une) */
	FName ArmeEnMain(const AHotPointPersonnage* Perso);
	bool ArmeAFeuEnMain(const AHotPointPersonnage* Perso);
	/** Une arme à feu dont le chargeur est vide (une « faute » : riposte sûre, A6) */
	bool ArmeVide(const AHotPointPersonnage* Perso);

	/** L'œil et la direction du regard, comme la touche E (Player/HotPointPersonnage.cpp : caméra et GetViewRotation) */
	bool Regard(const APawn* Pion, FVector& OeilOut, FVector& DirectionOut);

	/** L'angle (degrés) entre une direction et la cible vue depuis l'œil */
	float AngleVers(const FVector& Oeil, const FVector& Direction, const FVector& Cible);

	/** Rien ne bloque la vue entre deux points (World.h l.2161, canal Visibility), en ignorant ces acteurs */
	bool LigneDeVue(const UWorld* Monde, const FVector& De, const FVector& A, const TArray<const AActor*>& Ignores);

	/** Chargés par leur chemin (« /Game/X/Y » ou « /Game/X/Y.Y ») ; nul si absent (le pack hors Git peut manquer : écrit au journal) */
	UStaticMesh* Maillage(const FString& Chemin);
	USkeletalMesh* MaillageSquelette(const FString& Chemin);
	UAnimSequence* Geste(const FString& Chemin);

	/** Un tirage stable, le même sur toutes les machines : d'après un nom (graine) et un indice */
	int32 TirageStable(FName Graine, int32 Indice, int32 Nombre);

	// ---- Le sac (session sacs, S6) ----

	/** L'argent porté par un personnage (0 sans sac) */
	int32 Argent(const AActor* Porteur);
	/** Combien d'un objet il porte */
	int32 Combien(const AActor* Porteur, FName Objet);
	/** Payer (froid d'abord) ; faux et rien n'est débité s'il manque de l'argent. Un policier est servi gratuitement (Q4). */
	bool Payer(AActor* Porteur, int32 Montant);
	/** Retire des objets (carte avalée…) ; renvoie combien ont été retirés */
	int32 RetirerObjet(AActor* Porteur, FName Objet, int32 Quantite);
	/** Donne un objet du catalogue ; renvoie combien n'ont pas tenu */
	int32 DonnerObjet(AActor* Porteur, FName Objet, int32 Quantite);
	/** Donne de l'argent ; faux s'il est refusé (policier) */
	bool DonnerArgent(AActor* Porteur, int32 Montant, bool bChaud);
	/** Remet un butin tiré par la fouille (même chemin que la fouille : UHotPointLieux::Remettre) ; Reste = ce qui n'a pas tenu */
	void Remettre(APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste);

	// ---- Les crimes (Core, OnCrime : la piste et la chaleur écoutent, la fouille aussi pour les alarmes) ----

	void DiffuserCrime(const UObject* Contexte, EHotPointTypeCrime Type, AActor* Auteur, AActor* Victime, const FVector& Lieu,
		FName Acte, float ValeurButin = 0.f);

	// ---- Les places d'un lieu ----

	/** La position d'une ligne de mobilier dans le repère du lieu (cm), pour l'élément (ix, iy, iz) de sa répétition */
	FVector PositionLocale(const FHotPointLigneMobilier& Ligne, const FVector& TailleLieuCm, int32 Ix = 0, int32 Iy = 0, int32 Iz = 0);

	/**
	 * Une place du lieu, dans le monde : d'abord le repère du même nom (Reperes_Gris.csv, Reperes_Interieurs.csv), sinon la n-ième ligne
	 * de mobilier du rôle (« PRESENTOIR_2 » : la 2e ligne PRESENTOIR ; « COMPTOIR » : la 1re). Faux si le lieu n'a ni l'un ni l'autre.
	 */
	bool Place(const HotPointLieuxGeometrie::FHotPointLieuPose& Pose, const TArray<HotPointLieuxGeometrie::FHotPointRepere>& Reperes,
		const TArray<FHotPointLigneMobilier>& Mobilier, FName Nom, FTransform& PlaceOut);

	/** Combien de places d'un rôle (repères ROLE_1..n, sinon lignes de mobilier du rôle, répétitions comprises) */
	int32 NombrePlaces(const TArray<HotPointLieuxGeometrie::FHotPointRepere>& Reperes, const TArray<FHotPointLigneMobilier>& Mobilier, FName Role);

	/** « 21:34 » pour une heure 0-24 */
	FString TexteHeure(float Heure);

	/** Une durée pour un message : « 6 », « 1,5 » (virgule française) */
	FString TexteDuree(float DureeS);
}
