// La réanimation des voleurs chez un médecin clandestin (GD §9 bis, règle du 10/12 ; méthode : TASKS/PRODUCTION-AAA/02_combat-arrestation.md
// 02.30). Service du monde, le SERVEUR décide de tout ; le client n'envoie qu'une intention (AHotPointPartieJoueur::ServerReanimer).
//
//   - Mise en place : `medecins` (3) lieux tirés parmi Data/VilleNeuve/Medecins_VilleNeuve.csv, un par secteur ; envoyés aux seuls voleurs (canal privé).
//   - Un voleur EN JEU, debout, libre, à pied, à `distance_m` d'un médecin ouvert et libre, qui porte au moins le prix, tient E
//     `duree_s` pour un voleur en AttenteReanimation. Dès le début : signalement MEDECIN_CLANDESTIN à la police. Coupé s'il perd de la
//     santé, s'éloigne, lâche E, tombe à terre ou est menotté. Réussi : il paie (froid d'abord), le prix de ce mort double, le lieu se
//     ferme `fermeture_s`, le mort revient sur place (UHotPointReapparitionPartie::ServeurReapparaitreIci) à `sante`, chaleur 0.
//   - Après `fin_s` (40:00) ou quand plus aucun voleur n'est en jeu : ceux qui attendent sont éliminés (UHotPointViesPartie).
// Chiffres : Data/Reanimation.csv.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Partie/HotPointPartieTypes.h"
#include "HotPointReanimation.generated.h"

class APawn;
class APlayerState;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FHotPointSurReanime, APlayerState* /*Payeur*/, APlayerState* /*Mort*/, int32 /*Prix*/);

namespace HotPointReanimation
{
	/** Un réglage de Data/Reanimation.csv ; `ParDefaut` s'il manque */
	float Reglage(const TCHAR* Nom, float ParDefaut);
}

UCLASS()
class UHotPointReanimation : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointReanimation* Get(const UObject* Contexte);

	// ---- Entrées (serveur) ----

	/** Le payeur commence à réanimer ce mort (E tenu) ; faux et une raison au journal si refusé */
	bool ServeurCommencer(APlayerState* Payeur, APlayerState* Mort);
	/** Le payeur arrête (E lâché, ou coupure) ; rien s'il ne réanimait pas */
	void ServeurArreter(APlayerState* Payeur, const TCHAR* Raison);

	// ---- Lecture (serveur) ----

	/** Ce voleur, s'il perdait sa vie maintenant, pourrait-il encore être réanimé (avant 40:00, un autre voleur en jeu) */
	bool EstPossible(const APlayerState* Mort) const;
	/** Le prix de la prochaine réanimation de ce voleur [$] */
	int32 GetPrix(const APlayerState* Mort) const;
	/** Les médecins ouverts cette partie (essais) */
	int32 NbMedecins() const { return Medecins.Num(); }
	FVector GetPositionMedecin(int32 Index) const { return Medecins.IsValidIndex(Index) ? Medecins[Index].Position : FVector::ZeroVector; }
	/** Essais : place un médecin ici (remplace le n° Index) */
	void ServeurPlacerMedecin(int32 Index, const FVector& Position);
	/** Le payeur est-il en train de réanimer (essais, interface) */
	bool EstEnCours(const APlayerState* Payeur) const;
	/** Le retour d'un réanimé : sa santé (>0), lue UNE fois par le personnage à sa remise sur pied ; 0 : pas un réanimé */
	float ServeurPrendreSanteRetour(const APlayerState* Joueur);
	void DefinirGraine(int32 Graine) { Hasard.Initialize(Graine); }

	/** Serveur : une réanimation a réussi */
	FHotPointSurReanime OnReanime;

	//~ Begin USubsystem
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End

private:
	struct FMedecin
	{
		FName Nom;
		FVector Position = FVector::ZeroVector;
		float FermeJusquA = -1.f;
	};
	struct FEnCours
	{
		TWeakObjectPtr<APlayerState> Payeur;
		TWeakObjectPtr<APlayerState> Mort;
		int32 Medecin = INDEX_NONE;
		float DebutA = 0.f;
		float FinA = 0.f;
		float SanteDebut = 0.f;
	};

	bool EstServeur() const;
	void Tirer();
	void Publier();
	int32 MedecinProche(const APawn* Pion, bool bLibre, float HeureS) const;
	bool PeutTenir(const FEnCours& E, FString& Raison) const;
	void Reussir(int32 Index);
	void Couper(int32 Index, const TCHAR* Raison);
	void VerifierFin();

	void SurMoment(EHotPointMomentPartie Ancien, EHotPointMomentPartie Nouveau);
	void SurAvance(float Avant, float Apres);
	void SurEtat(APlayerState* Joueur, EHotPointEtatVie Ancien, EHotPointEtatVie Nouveau);

	TArray<FMedecin> Medecins;
	TArray<FEnCours> EnCours;
	/** Réanimations déjà faites par mort (le prix double à chaque fois) */
	TMap<TWeakObjectPtr<APlayerState>, int32> Faites;
	/** Réanimés dont le personnage n'a pas encore lu sa santé de retour */
	TMap<TWeakObjectPtr<APlayerState>, float> SantesRetour;
	bool bFinie = false;
	FRandomStream Hasard;
	FDelegateHandle HMoment, HAvance, HEtat, HCamp;
};
