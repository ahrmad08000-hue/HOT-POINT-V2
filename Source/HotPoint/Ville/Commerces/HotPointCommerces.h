// Le sous-système des commerces (T06c) : au début de la partie, sur le serveur, un AHotPointCommerce sur chaque lieu dont le type a
// une ligne dans Data/Commerces.csv (les lieux sont posés avant par la fouille, UHotPointLieux::OnWorldComponentsUpdated) ; branche
// l'horloge commune (UHotPointHorloge) sur le ciel de la ville neuve (AHotPointCiel::HeureActuelle, une seule horloge : GD §6).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointCommerces.generated.h"

class AHotPointBanque;
class AHotPointCommerce;
class AHotPointLieu;

UCLASS()
class UHotPointCommerces : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointCommerces* Get(const UObject* Contexte);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& Monde) override;

	const TArray<TObjectPtr<AHotPointCommerce>>& GetCommerces() const { return Commerces; }
	AHotPointCommerce* CommerceDe(const AHotPointLieu* Lieu) const;

	/** Serveur : pose le commerce d'un lieu (essais, lieu posé à la main) ; nul si son type n'est pas un commerce */
	AHotPointCommerce* PoserPour(AHotPointLieu* Lieu);

	/** Serveur : pose la banque d'un lieu de type BANQUE (sa ligne dans Banque.csv : par son nom, sinon son type) ; nul sinon */
	AHotPointBanque* PoserBanque(AHotPointLieu* Lieu);
	const TArray<TObjectPtr<AHotPointBanque>>& GetBanques() const { return Banques; }

	/** Serveur : un client PNJ au comptoir du lieu `NomLieu` (S11) : l'employé le plus proche du client encaisse (commerce ou guichet) */
	void ClientAuComptoir(AActor* Client, FName NomLieu, float DureeS);

private:
	UPROPERTY()
	TArray<TObjectPtr<AHotPointCommerce>> Commerces;

	UPROPERTY()
	TArray<TObjectPtr<AHotPointBanque>> Banques;

	bool bPoses = false;

	/** Option de carte « ?Lieu=ARMURERIE_1 » (lanceurs du créateur) : le premier joueur est posé devant ce lieu, une fois */
	void PoserJoueurDevantLieu();
	FName LieuDeDepart;
	bool bJoueurPose = false;
	double FinPoseJoueurS = 0.0;
	FTimerHandle MinuteriePose;
	/** « ?PhotosLieu » en plus : 3 captures vues par le joueur (rue, entrée, fond de la boutique), puis le jeu se ferme (preuve du lanceur) */
	void PhotoSuivante();
	bool bPhotosLieu = false;
	int32 PhotoLieu = 0;
	FTimerHandle MinuteriePhotos;
};
