// T28 (20/12, fiche TASKS/T28-dossier.md) : le dossier du recherché. Le serveur rassemble, pour chaque voleur, ce que la police a VRAIMENT
// appris : constats (T27), traces relevées (T04c), dernier signalement (piste). Deux preuves : il est « identifié », un policier le
// reconnaît de plus loin. Un appel (alarme, témoin) renseigne le dossier mais n'est pas une preuve : seul le travail d'enquête identifie.
// Les dossiers partent dans le carnet privé de chaque policier ; aucun voleur ne les reçoit, il apprend seulement qu'il est identifié.

#pragma once

#include "CoreMinimal.h"
#include "Partie/HotPointPartieTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointDossiers.generated.h"

class APlayerState;
struct FHotPointConstat;
struct FHotPointPointChaud;
struct FHotPointRapportIndice;
struct FHotPointSignalement;

UCLASS()
class UHotPointDossiers : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointDossiers* Get(const UObject* Contexte);
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointDossiers, STATGROUP_Tickables); }

	/** Une preuve contre lui (serveur) : la même Cle ne compte qu'une fois */
	void ServeurPreuve(APlayerState* Suspect, FName Cle, const FString& Texte, const FVector& Lieu);
	/** Arrêté, mort, parti : son dossier est refermé */
	void ServeurFermer(const APlayerState* Suspect);
	/** T133 : sorti de cellule à la fin de sa peine : la police le reconnaît de plus loin, jusqu'à son arrestation ou sa mort */
	void ServeurFicher(APlayerState* Suspect);

	bool EstIdentifie(const APlayerState* Suspect) const;
	int32 NbPreuves(const APlayerState* Suspect) const;

private:
	struct FFiche
	{
		TWeakObjectPtr<APlayerState> Suspect;
		TMap<FName, FString> Preuves;
		TArray<FString> Methodes;
		FString Vu;
		FVector Lieu = FVector::ZeroVector;
		float HeureS = -1.f;
		bool bIdentifie = false;
	};
	FFiche* Fiche(APlayerState* Suspect);
	const FFiche* Trouver(const APlayerState* Suspect) const { return Fiches.FindByPredicate([Suspect](const FFiche& F) { return Suspect && F.Suspect.Get() == Suspect; }); }
	void SurConstat(const FHotPointConstat& C);
	void SurRapport(const FHotPointRapportIndice& R);
	void SurSignalement(const FHotPointSignalement& S, const FHotPointPointChaud& P);
	void SurVie(APlayerState* Joueur, EHotPointCauseVie Cause, int32 Restantes, const TArray<AActor*>& Auteurs);
	void Publier();

	TArray<FFiche> Fiches;
	float Attente = 0.f;
};
