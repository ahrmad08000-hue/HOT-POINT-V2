// T30 (20/12, fiche TASKS/T30-radio.md) : la radio du policier : six appels écrits, sans voix. Le serveur vérifie, applique la reprise,
// marque un ENDROIT chez les autres policiers (jamais la position suivie d'un voleur) et fait entendre le crachotement à 20 m, voleurs
// compris. Chiffres : Data/AppelsRadio.csv.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointRadio.generated.h"

namespace HotPointRadio
{
	struct FAppel
	{
		FName Cle;
		float RepriseS = 0.f, MarqueS = 0.f;
		FString Nom, Texte;
	};
	const TArray<FAppel>& Appels();
	const FAppel* Appel(FName Cle);
	/** La case de la roue visée par ce mouvement de souris (0 en haut, puis vers la droite) ; -1 : au centre, aucun appel */
	int32 Case(const FVector2D& Mouvement, int32 Nombre);
}

/** Une marque reçue par radio, chez soi */
struct FHotPointMarqueRadio
{
	FName Appel;
	FString Auteur;
	FVector Lieu = FVector::ZeroVector;
	/** « Je poursuis » : la marque suit le policier qui appelle */
	TWeakObjectPtr<APawn> Suivi;
	double Fin = 0.0;
};

UCLASS()
class UHotPointRadio : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointRadio();
	static UHotPointRadio* De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointRadio>() : nullptr; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;

	/** Le joueur appelle (chez lui) */
	void Demander(FName Appel) { ServeurAppeler(Appel); }
	/** Serveur : vrai si l'appel est parti */
	bool Appeler(FName Appel);

	const TArray<FHotPointMarqueRadio>& GetMarques() const { return Marques; }
	bool bRoue = false;
	int32 Choix = -1;
	/** Temps qu'il reste avant de pouvoir refaire cet appel (chez lui) */
	float Reprise(FName Appel) const;
	FString Invite;

private:
	UFUNCTION(Server, Reliable)
	void ServeurAppeler(FName Appel);
	UFUNCTION(Client, Reliable)
	void ClientMarque(FName Appel, const FString& Auteur, FVector_NetQuantize Lieu, APawn* Suivi, float EnPlusS);
	UFUNCTION(Client, Reliable)
	void ClientReponse(FName Appel, bool bParti, const FString& Texte);

	APawn* Pion() const { return Cast<APawn>(GetOwner()); }
	APawn* VoleurVu() const;
	bool EnvoyerRenfort(const FVector& Lieu) const;
	void FermerRoue();

	TMap<FName, double> Derniers;
	TArray<FHotPointMarqueRadio> Marques;
	FVector2D Mouvement = FVector2D::ZeroVector;
	double InviteFin = 0.0;
};
