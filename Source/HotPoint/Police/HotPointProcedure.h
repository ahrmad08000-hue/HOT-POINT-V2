// T31 (20/12, fiche TASKS/T31-procedure.md) : le métier du policier : sommation, bavure, fouille. Un tir n'est JAMAIS bloqué : le serveur
// le juge après coup et la force injustifiée se paie (Data/MeritePolice.csv). Réglages : Data/Sens.csv (sommation_…, bavure_…).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointProcedure.generated.h"

namespace HotPointProcedure
{
	struct FCas
	{
		bool bCivil = false, bMenotte = false, bRecherche = false, bArme = false;
		/** Une sommation encore valable, et ce qu'il en a fait */
		bool bSomme = false, bFui = false;
		/** T38 : taser, spray… : la bonne façon d'arrêter un recherché, même sans sommation */
		bool bNonLetal = false;
	};
	/** La source de Data/MeritePolice.csv que coûte ce tir ; vide : il est justifié */
	FName Juger(const FCas& Cas);
	/** Chez le policier : il a déjà fouillé ce menotté (l'invite disparaît) */
	bool DejaFouille(const AActor* Policier, const AActor* Menotte);
}

UCLASS()
class UHotPointProcedure : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointProcedure();
	static UHotPointProcedure* De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointProcedure>() : nullptr; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;

	void Demander() { ServeurSommer(); }
	/** Serveur : somme le recherché le plus au centre de son regard ; vrai si quelqu'un a été sommé */
	bool Sommer();
	/** Serveur, chez le voleur : il vient d'être sommé (par un joueur ou un policier IA) */
	void ServeurEtreSomme();
	/** 08.15 (serveur) : sorti de force de sa voiture saisie : ce déplacement n'est pas une fuite */
	void ServeurSortiDeForce() { if (!Recue.bFui && GetOwner()) { Recue.Ou = GetOwner()->GetActorLocation(); } }
	/** Serveur : ce policier vient de toucher quelqu'un d'une balle ; rend la bavure notée, ou rien */
	FName ServeurJugerTir(AActor* Victime, bool bNonLetal = false);
	void ServeurFouilleFaite(AActor* Menotte);
	/** Serveur : une ligne à l'écran de ce joueur seul */
	void ServeurDire(const FString& Texte, float DureeS) { ClientDire(Texte, DureeS); }

	/** Chez le voleur : sommé jusqu'à cette heure (0 : non) */
	bool EstSomme() const;
	int32 NbBavures() const { return Bavures.Num(); }
	FString Invite;
	TWeakObjectPtr<const AActor> Fouille;

private:
	UFUNCTION(Server, Reliable)
	void ServeurSommer();
	UFUNCTION(Client, Reliable)
	void ClientDire(const FString& Texte, float DureeS);
	UFUNCTION(Client, Reliable)
	void ClientFouille(AActor* Menotte);

	APawn* Pion() const { return Cast<APawn>(GetOwner()); }

	struct FSommation { double Le = -1e9; FVector Ou = FVector::ZeroVector; bool bFui = false; double MeriteLe = -1e9; };
	/** Serveur, chez le voleur : la dernière sommation reçue, de n'importe quel policier */
	FSommation Recue;
	double DerniereSommation = -1e9;
	TMap<TWeakObjectPtr<AActor>, double> DernierTir;
	TArray<double> Bavures;
	double InviteFin = 0.0;
	bool bTenue = false;
};
