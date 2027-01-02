// La voiture en réseau sans retard (T02t ; idée prise de CORRECTIFS_2026-11-02\MULTIJOUEUR\LISEZMOI.md : la voiture calculée chez son
// joueur puis recalée vers l'état reçu ; chez nous le serveur garde le dernier mot). Le calcul pur, sans monde :
//   - les touches datées : le joueur date chaque touche du pas de physique où il l'applique (chez lui : son pas ; chez le serveur : le
//     pas du serveur qui lui correspond, horloge du moteur APlayerController::GetPhysicsTimestamp) ; à chaque pas, la touche en service
//     est la dernière datée de ce pas ou d'avant. Le serveur et le joueur appliquent donc les mêmes touches aux mêmes pas ;
//   - l'historique du joueur : l'état de sa voiture au début de chacun de ses pas ;
//   - le recalage : un état du serveur arrive, daté de son pas ; l'écart avec l'historique au même pas est ajouté à la voiture d'aujourd'hui
//     (et aux pas notés depuis, pour ne pas le compter deux fois). Rien n'est rejoué : l'écart est corrigé d'un coup.

#pragma once

#include "CoreMinimal.h"
#include "Vehicles/Voiture/HotPointEntreesVoiture.h"

/** L'état du corps de la voiture à un pas [cm, cm/s, rad/s] */
struct FHotPointEtatCorps
{
	int32 Pas = INDEX_NONE;
	FVector Place = FVector::ZeroVector;
	FQuat Rotation = FQuat::Identity;
	FVector Vitesse = FVector::ZeroVector;
	FVector VitesseAngulaire = FVector::ZeroVector;
};

/** Ce qu'un recalage a fait (mesures des essais) */
struct FHotPointRecalage
{
	/** Écart au même pas : place [cm], angle [degrés], vitesse [cm/s] */
	double PlaceCm = 0.0;
	double AngleDeg = 0.0;
	double VitesseCmS = 0.0;
	/** L'état du serveur était daté d'un pas trouvé dans l'historique */
	bool bTrouve = false;
	/** L'écart dépassait les seuils et a été ajouté à la voiture */
	bool bApplique = false;
	/** La hauteur et l'assiette ont été reprises aussi (grand écart) */
	bool bAssiette = false;
};

/** Les recalages depuis le début (essais) */
struct FHotPointMesuresRecalage
{
	int32 Recus = 0;
	int32 Trouves = 0;
	int32 Appliques = 0;
	double PlaceMaxCm = 0.0;
	double AngleMaxDeg = 0.0;
	double SommePlaceCm = 0.0;
	/** Le dernier recalage (traces des essais : écart à chaque état reçu) */
	FHotPointRecalage Dernier;

	void Ajouter(const FHotPointRecalage& R)
	{
		Dernier = R;
		++Recus;
		if (R.bTrouve)
		{
			++Trouves;
			PlaceMaxCm = FMath::Max(PlaceMaxCm, R.PlaceCm);
			AngleMaxDeg = FMath::Max(AngleMaxDeg, R.AngleDeg);
			SommePlaceCm += R.PlaceCm;
		}
		Appliques += R.bApplique ? 1 : 0;
	}
};

class HOTPOINT_API FHotPointPredictionVoiture
{
public:
	/** Écarts sous lesquels rien n'est corrigé : place [cm], angle [degrés], vitesse [cm/s] */
	static constexpr double SeuilPlaceCm = 1.0;
	static constexpr double SeuilAngleDeg = 0.1;
	static constexpr double SeuilVitesseCmS = 5.0;
	/**
	 * 03/12 : ce que les ressorts tiennent (hauteur, roulis, tangage) n'est repris que si l'écart dépasse ceci [cm, degrés] ; en dessous,
	 * l'écart ajouté en retard relançait le rebond (fiche T02, 03/12 23 h 30). La place à plat et le cap sont toujours repris.
	 */
	static constexpr double SeuilHauteurCm = 15.0;
	static constexpr double SeuilAssietteDeg = 3.0;
	/** Touches et états gardés (2 s à 60 pas par seconde) */
	static constexpr int32 Capacite = 120;

	/** Une touche datée de ce pas (remplace celle du même pas ; les touches arrivent dans le désordre) */
	void AjouterEntree(int32 Pas, const FHotPointEntreesVoiture& Entree);

	/**
	 * La touche en service à ce pas : la dernière datée de ce pas ou d'avant (les plus anciennes sont jetées). Faux s'il n'y en a aucune
	 * (Sortie ne change pas : garder la touche d'avant).
	 */
	bool EntreePourPas(int32 Pas, FHotPointEntreesVoiture& Sortie);

	/** Note l'état de la voiture au début de ce pas (chez le joueur) */
	void Noter(const FHotPointEtatCorps& Etat);

	/**
	 * Un état du serveur, daté d'un pas du joueur (Serveur.Pas, déjà converti) : l'écart avec l'historique au même pas est ajouté à Actuel
	 * et aux états notés après ce pas, s'il dépasse un des seuils. Rend ce qui a été fait.
	 */
	FHotPointRecalage Recaler(const FHotPointEtatCorps& Serveur, FHotPointEtatCorps& Actuel);

	/** Tout oublier (changement de conducteur, téléportation) */
	void Reinitialiser();

	/** Flux du conducteur distant. Un paquet répété confirme une touche maintenue,
	 * même si le pas du changement n'a pas bougé. Sans confirmation, relâcher les commandes. */
	void Recevoir(const FHotPointEntreesVoiture& Entree, int32 Pas = INDEX_NONE);
	void LireCommandes(int32 Pas, float Dt, FHotPointEntreesVoiture& Sortie);

	int32 NombreEntrees() const { return Entrees.Num(); }
	int32 NombreEtats() const { return Historique.Num(); }

private:
	bool bDistant = false;
	float SilenceS = 0.f;
	FHotPointEntreesVoiture Commande;
	/** Triées par pas croissant */
	TArray<TPair<int32, FHotPointEntreesVoiture>> Entrees;
	/** Triés par pas croissant */
	TArray<FHotPointEtatCorps> Historique;
};
