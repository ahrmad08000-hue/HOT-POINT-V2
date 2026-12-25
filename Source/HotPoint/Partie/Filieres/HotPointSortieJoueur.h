// T80, T81, T83 côté joueur : le téléphone (T maintenue), monter dans un véhicule du passeur (E maintenue), en descendre, être sonné.
// Il demande et il affiche ; UHotPointFilieres (serveur) décide. Posé sur le personnage du joueur par UHotPointJoueurPackSysteme.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Partie/Filieres/HotPointFilieres.h"
#include "Player/HotPointJoueurPack.h"
#include "HotPointSortieJoueur.generated.h"

UCLASS()
class UHotPointSortieJoueur : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointSortieJoueur();
	static UHotPointSortieJoueur* De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointSortieJoueur>() : nullptr; }

	const FHotPointTelephone& GetTelephone() const { return Telephone; }
	void ServeurDefinirTelephone(const FHotPointTelephone& T);
	/** Serveur : éjecté d'un fourgon arrêté : il ne marche ni ne tire pendant ce temps [s] */
	void ServeurSonner(float S);
	bool EstSonne() const { return bSonne; }

	/** Le joueur local : la ligne à afficher (vide : rien) et sa barre de 0 à 1 (négative : pas de barre) */
	FString Invite;
	float InviteAvancee = -1.f;

	UFUNCTION(Client, Reliable)
	void ClientVibre();
	/** Demandes (publiques pour les essais) */
	UFUNCTION(Server, Reliable)
	void ServeurAppeler();
	UFUNCTION(Server, Reliable)
	void ServeurTenir(AHotPointVoiture* V);
	UFUNCTION(Server, Reliable)
	void ServeurDescendre();

	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fonction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION(Client, Reliable)
	void ClientReponse(const FString& Texte);
	/** Le contrôleur local dont c'est le personnage, à pied, au volant ou passager ; nul sinon */
	APlayerController* Local() const;
	/** L'état du joueur, chez le serveur */
	APlayerState* Joueur() const;
	AHotPointVoiture* VehiculeProche() const;
	void LireTelephone(APlayerController* PC, float Dt);
	void LireMontee(APlayerController* PC, float Dt);
	void AppliquerSonne();
	void Dire(const FString& Texte, double S);

	UPROPERTY(Replicated)
	FHotPointTelephone Telephone;
	UPROPERTY(Replicated)
	bool bSonne = false;
	double SonneJusqua = 0.0;
	bool bSonneApplique = false;

	FHotPointMaintienTouche Appel;
	FHotPointMaintienTouche Montee;
	TWeakObjectPtr<AHotPointVoiture> Tenu;
	bool bAttendRelache = false;
	FString Mot;
	double MotFin = 0.0;
	double EcranJusqua = 0.0;
};
