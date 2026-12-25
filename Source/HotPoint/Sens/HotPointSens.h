// T27 (20/12, fiche TASKS/T27-ouie-et-vue.md) : l'ouïe et la vue. Le serveur décide ce que chaque joueur entend et lui envoie SEULEMENT
// le nom du son et une direction fausse de 20° au plus, jamais une position ni l'identité de celui qui fait le bruit.
// Chiffres : Data/SonsIndices.csv (portées) et Data/Sens.csv (réglages).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HotPointTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointSens.generated.h"

class AHotPointVoiture;
class APlayerState;

namespace HotPointSens
{
	struct FSon
	{
		FName Nom;
		float PorteeCm = 0.f;
		float RepetitionS = 0.f;
		FName Signalement;
		FString Affiche;
		/** T37 : un policier IA qui l'entend va voir */
		bool bIA = false;
	};
	const TArray<FSon>& Sons();
	const FSon* Son(FName Nom);
	float Reglage(const TCHAR* Nom, float ParDefaut);
	bool Entend(const FSon& S, float DistanceCm, bool bEcoute);
	/** T37 : un policier IA l'entend-il ? Moins bien si l'auteur est un voleur novice */
	bool EntendIA(const FSon& S, float DistanceCm, bool bNovice);
	/** Le cap annoncé : le vrai, décalé au hasard, puis arrondi à 5° ; jamais plus de erreur_direction_deg d'écart */
	float CapAnnonce(float CapDeg, FRandomStream& Hasard);
}

/** Ce qu'un joueur entend ou constate : chez lui seulement */
struct FHotPointSonEntendu
{
	FName Son;
	float CapDeg = 0.f;
	double A = 0.0;
};

/** Ce qu'un policier a constaté en observant (le dossier du recherché le garde : T28) */
struct FHotPointConstat
{
	TWeakObjectPtr<APlayerState> Policier;
	TWeakObjectPtr<APlayerState> Suspect;
	bool bArme = false;
	bool bSac = false;
	bool bEnVoiture = false;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FHotPointSurConstat, const FHotPointConstat&);

/** Les sens d'un joueur (composant de son corps) */
UCLASS()
class UHotPointSens : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSens();
	static UHotPointSens* De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointSens>() : nullptr; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;

	/** Serveur : il entend ce son vers ce cap */
	void ServeurEntendre(FName Son, float CapDeg);
	bool EcouteAttentive() const { return bEcoute; }

	/** Le joueur : écouter (touche tenue) et observer ce qu'il regarde (touche tenue) */
	void DemanderEcoute(bool bTenir);
	void DemanderObserver(APawn* Cible);

	const TArray<FHotPointSonEntendu>& GetEntendus() const { return Entendus; }
	FString Invite;
	float InviteAvancee = -1.f;

private:
	UFUNCTION(Client, Reliable)
	void ClientEntendre(FName Son, int16 CapDeg);
	UFUNCTION(Client, Reliable)
	void ClientConstat(bool bArme, bool bSac, bool bEnVoiture);
	UFUNCTION(Server, Reliable)
	void ServeurEcoute(bool bTenir);
	UFUNCTION(Server, Reliable)
	void ServeurObserver(APawn* Cible);

	APawn* Pion() const { return Cast<APawn>(GetOwner()); }
	/** Un policier debout qui voit ce voleur à portée */
	bool PeutObserver(const APawn* Cible) const;
	APawn* Regarde() const;

	// serveur
	bool bEcoute = false;
	TWeakObjectPtr<APawn> Observe;
	double ObserveDepuis = 0.0;
	// chez lui
	TArray<FHotPointSonEntendu> Entendus;
	/** T13 (serveur) : Sixième sens */
	void SentirPolicier(APawn* P, double T);
	double SentirA = 0.0;
	bool bToucheEcoute = false;
	TWeakObjectPtr<APawn> ObserveIci;
	double ObserveIciDepuis = 0.0;
	double ConstatJusqua = 0.0;
	bool bConstatFait = false;
	FString TexteConstat;
};

/** Le service des bruits (serveur) */
UCLASS()
class UHotPointOuie : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointOuie* Get(const UObject* Contexte);
	virtual void OnWorldBeginPlay(UWorld& Monde) override;
	virtual void Deinitialize() override;
	virtual void Tick(float Delta) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UHotPointOuie, STATGROUP_Tickables); }

	/** Un bruit à cet endroit, fait par cet acteur (lui ne l'entend pas) ; rend le nombre de joueurs qui l'ont entendu */
	/** `PorteeCm` : à la place de celle de SonsIndices.csv (un pied-de-biche s'entend de moins loin qu'un coup d'épaule) */
	int32 ServeurBruit(FName Son, const FVector& Lieu, AActor* Auteur, float PorteeCm = 0.f);

	FHotPointSurConstat OnConstat;

private:
	/** T37 : les agents IA les plus proches vont voir (lieu approché) ; vrai si l'un d'eux a entendu */
	bool AlerterIA(const HotPointSens::FSon& S, const FVector& Lieu, AActor* Auteur);
	void SurCrime(const FHotPointCrime& Crime);
	void SurArrestation(AActor* Policier, AActor* Bandit);
	void SurChoc(AHotPointVoiture* Voiture, AActor* Autre, float VitesseKmh, FVector Point, FVector Normale);

	FDelegateHandle HCrime, HArrestation;
	TSet<TWeakObjectPtr<AHotPointVoiture>> Suivies;
	TMap<TPair<TWeakObjectPtr<AActor>, FName>, double> Derniers;
	FRandomStream Hasard;
	float Attente = 0.f;
};
