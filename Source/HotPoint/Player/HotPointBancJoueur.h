// 08.19 et 08.21 (06/12, fiche TASKS/PRODUCTION-AAA/08_monde-vehicules-reseau.md (o)) : le JOUEUR D'ESSAI du banc « serveur dédié +
// 14 joueurs + 7 IA », en C++ pour le jeu empaqueté (Python n'existe que dans l'éditeur). Inactif sauf si la ligne de commande porte
// -TJ1Banc=N (N : numéro du client). Il refait la sonde Tools/joueur/controle_dedie_banc.py, avec les mêmes lignes de journal :
//   client 2 : TRICHEUR des voitures ; N % 3 == 0 : TIREUR ; N % 3 == 1 (N > 1) : CONDUCTEUR ; sinon : MARCHEUR.
// Chaque seconde : images par seconde, plus longue image, écart de la voiture conduite. Fin : le fichier -TJ1Fin=<chemin> existe.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointBancJoueur.generated.h"

class APawn;
class APlayerController;

UCLASS()
class HOTPOINT_API UHotPointBancJoueur : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointBancJoueur, STATGROUP_Tickables); }
	virtual bool IsTickableInEditor() const override { return false; }

private:
	void Commande(const FString& Texte);
	void Ecrire(const FString& Texte) const;
	void Touche(const TCHAR* Nom, bool bTenir);
	bool Une(const FString& Cle);
	/** Va à la voiture libre la plus proche et tient E ; vrai une fois au volant */
	bool AllerEtMonter(APlayerController* PC, APawn* Moi);
	void Conduire();

	int32 Numero = 0;
	FString Activite;
	FString FichierFin;
	double Duree = 0.0;
	double Debut = -1.0;
	double Seconde = 0.0;
	int32 Images = 0;
	double Somme = 0.0;
	double Pire = 0.0;
	double ProchainTir = 0.0;
	double ProchainCap = 0.0;
	float Cap = 0.f;
	double ProchainVolant = 0.0;
	int32 Volant = 0;
	double ETenu = -1.0;
	int32 Tirs = 0;
	TWeakObjectPtr<const APawn> DerniereCible;
	double ViseDepuis = 0.0;
	bool bGaz = false;
	double AuVolantDepuis = -1.0;
	FVector2D PlaceAvantTriche = FVector2D::ZeroVector;
	double TricheDepuis = -1.0;
	double ProchainSuivi = 0.0;
	/** Mesure : ce que voit le tireur ou le conducteur, toutes les 5 s */
	double ProchainVu = 0.0;
	TSet<FString> Faits;
	FRandomStream Hasard;
};
