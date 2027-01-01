// T38 (26/12, fiche TASKS/T38-melee-non-letal.md) : frapper et neutraliser de près. Le joueur garde son arme en main : une touche donne un
// coup avec l'arme de mêlée de son sac, une autre se sert de son objet non létal (taser, spray, bâton électrique).
//   - Le serveur décide de tout : l'objet est-il dans le sac, la cadence, les charges, qui est devant. Le joueur n'envoie que « j'appuie ».
//   - Les autres sont jugés là où le joueur les voyait (même rembobinage que les balles) : un coup honnête n'est pas perdu à 100 ms.
//   - Personne ne reste bloqué à la chaîne : après un étourdissement, la victime en est protégée quelques secondes.
//   - Un coup ne touche jamais son propre camp ; la police n'a aucun effet sur un passant ou un voleur non recherché (comme ses balles).
// Chiffres : Data/Contact.csv.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HotPointContact.generated.h"

class ACharacter;

namespace HotPointContact
{
	struct FLigne
	{
		FName Nom;
		bool bNonLetal = false;
		float PorteeCm = 150.f, AngleDeg = 45.f, CadenceS = 1.f, Degats = 0.f;
		float EtourdiS = 0.f, VitesseEtourdi = 1.f, ReculCmS = 0.f, AveugleS = 0.f;
		int32 CoupsPourEtourdir = 1;
		/** 0 : sans charge. Avec une recharge : pleines après ce temps sans servir ; sans recharge : l'objet est usé à la dernière */
		int32 Charges = 0;
		float RechargeS = 0.f;
		/** Le temps que son geste est à l'écran : toujours plus court que la cadence */
		float GesteS = 0.5f;
		FName Bruit, Acte;
		FString Affiche;
	};
	HOTPOINT_API const TArray<FLigne>& Lignes();
	HOTPOINT_API const FLigne* Trouver(FName Nom);
	/** Devant lui ? Distance comptée jusqu'à la peau de la cible, angle élargi par sa largeur (de près, elle remplit la vue) */
	HOTPOINT_API bool Devant(const FVector& Oeil, const FVector& Regard, const FVector& Centre, float Rayon, float DemiHauteur, float PorteeCm, float AngleDeg, double* Ecart = nullptr);
}

/** Les charges qui restent dans un objet (répliquées à son porteur) */
USTRUCT()
struct FHotPointChargeContact
{
	GENERATED_BODY()
	UPROPERTY()
	FName Objet;
	UPROPERTY()
	uint8 Reste = 0;
	/** Serveur : dernier usage */
	double Le = -1.0e9;
};

UCLASS()
class HOTPOINT_API UHotPointContact : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointContact();
	static UHotPointContact* De(const AActor* Acteur) { return Acteur ? Acteur->FindComponentByClass<UHotPointContact>() : nullptr; }
	virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Fonction) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	/** Chez le joueur : il appuie */
	void Demander(bool bNonLetal);
	void SuivreAnnonce(FName Geste, class UAnimSequenceBase* Sequence, class UAnimMontage* Montage, float Age, float Duree);
	/** Serveur : le coup ; rend la victime touchée, ou rien (dans le vide, refusé) */
	ACharacter* ServeurUtiliser(bool bNonLetal);
	/** Serveur : étourdit et aveugle cette victime, quel que soit son corps ; faux si elle en est encore protégée */
	static bool ServeurNeutraliser(AActor* Victime, float EtourdiS, float Vitesse, float AveugleS);

	/** L'objet de ce genre dans son sac (le premier), ou rien */
	const HotPointContact::FLigne* Porte(bool bNonLetal) const;
	int32 Charges(FName Objet) const;
	bool EstEtourdi() const { return bEtourdi; }
	bool EstAveugle() const { return bAveugle; }
	static bool EstEtourdi(const AActor* Acteur) { const UHotPointContact* C = De(Acteur); return C && C->bEtourdi; }
	/** La part de sa marche qui lui reste (1 : rien ne le gêne) */
	static float PartVitesse(const AActor* Acteur) { const UHotPointContact* C = De(Acteur); return C && C->bEtourdi ? C->Vitesse : 1.f; }
	/** Essais : montrer le geste d'un objet, sans coup */
	void EssayerGeste(FName Objet) { JouerGeste(Objet); }
	/** Une ligne à l'écran de ce joueur */
	FString Invite;
	int32 GetNbTouches() const { return NbTouches; }

private:
	UFUNCTION(Server, Reliable)
	void ServeurDemande(bool bNonLetal);
	UFUNCTION(NetMulticast, Reliable)
	void VoirCoup(bool bTouche, FName Objet);
	UFUNCTION(Client, Reliable)
	void ClientDire(const FString& Texte, float DureeS);

	void JouerGeste(FName Objet);
	/** À mains nues et à la première personne : des bras devant ses yeux le temps du coup (HotPointBrasMelee) */
	void MontrerBras(class AHotPointJoueurFPS& P, const HotPointContact::FLigne& L);
	UPROPERTY(Transient)
	TObjectPtr<class UHotPointBrasMelee> Bras;
	/** Les coups de poing alternent : droite, gauche */
	bool bGaucheAuProchain = false;
	void ReprendreGeste();
	TWeakObjectPtr<class UAnimMontage> MontageContact;
	TWeakObjectPtr<class UAnimInstance> InstanceContact;
	FName ObjetContact;
	float PauseVoulue = 0.f;
	double FinPause = 0.;
	void Dire(const FString& Texte, float DureeS);
	FHotPointChargeContact& Charge(const HotPointContact::FLigne& L);

	UPROPERTY(Replicated)
	bool bEtourdi = false;
	UPROPERTY(Replicated)
	bool bAveugle = false;
	UPROPERTY(Replicated)
	float Vitesse = 1.f;
	UPROPERTY(Replicated)
	TArray<FHotPointChargeContact> Reserve;

	/** Serveur */
	double FinEtourdi = 0.0, FinAveugle = 0.0, ProtegeJusqua = 0.0, ProchainCoup = 0.0;
	TWeakObjectPtr<AActor> SerieSur;
	int32 Serie = 0;
	double SerieLe = -1.0e9;
	int32 NbTouches = 0;
	/** Chez le joueur */
	double InviteFin = 0.0, ProchainGeste = 0.0;
	float Noir = 0.f;
	bool bTenueMelee = false, bTenueNonLetal = false;
};
