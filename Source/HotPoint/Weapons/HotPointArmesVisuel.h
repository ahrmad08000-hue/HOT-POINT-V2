// L'affichage des armes d'un personnage (S8 armes-tir ; fiche TASKS/T05c-armes-tir.md, éléments A5 à A10). Posé par UHotPointArmes sur
// chaque machine qui affiche (jamais sur un serveur dédié). Il ne décide RIEN : il montre l'état répliqué et ce que le joueur local prédit.
//   - Corps vu des autres : l'animation du corps devient UHotPointAnimArmes (copie d'un corps caché qui garde l'animation d'origine,
//     tenue de l'arme sur le haut du corps, gestes de tir, rechargement, sortie, coup ; gestes des blessés de S5 inchangés) ; l'arme en
//     main (point HandGrip_R), l'autre arme portée à l'étui (cuisse, ceinture) ou dans le dos ; l'étui lui-même.
//   - Joueur local : bras à la 1re personne (son maillage, sa peau et ses vêtements copiés), arme, balancement, pas, recul, visée (champ
//     de vision), rendu « première personne » (l'arme ne rentre pas dans les murs) ; recul de la caméra ; écran (UHotPointViseur).
//   - Tous : éclair, lumière, traceur, douille éjectée, impacts par matière, trous, sons (tir proche, queue lointaine, mécanique, impacts).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "HotPointArmesVisuel.generated.h"

class ACharacter;
class UHotPointArmes;
class UHotPointAnimArmes;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class USceneComponent;
class UPointLightComponent;
class UCameraComponent;
class USoundBase;
class USoundAttenuation;
class UNiagaraSystem;
class UAnimSequenceBase;
class UAnimInstance;
class ULocalPlayer;
class UBlendSpace;
class SHotPointViseur;
struct FHotPointTirVu;

/** Ce que l'écran du joueur montre (rempli à chaque image par l'affichage, lu par SHotPointViseur) */
struct FHotPointEtatViseur
{
	bool bArmeAFeu = false;
	bool bVisee = false;
	bool bLunette = false;
	bool bRecharge = false;
	float AvancementRecharge = 0.f;
	float DispersionPx = 0.f;
	int32 Chargeur = 0;
	int32 Reserve = 0;
	FText NomArme;
	FText Emplacements[2];
	int32 EnMain = 0;
	float Marqueur = 0.f;
	bool bMarqueurATerre = false;
	bool bVisible = true;
};

UCLASS(ClassGroup = (HotPoint))
class UHotPointArmesVisuel : public UActorComponent
{
	GENERATED_BODY()

public:
	UHotPointArmesVisuel();

	// ---- Appelés par UHotPointArmes ----

	/** Le joueur local tire (prédit) : ses directions de plombs ; effets, sons, recul tout de suite */
	void TirPredit(const FVector& Oeil, const TArray<FVector>& Directions, float PorteeCm, uint16 Numero);
	/** Un tir reçu du serveur (un autre que soi) */
	void TirVu(const FHotPointTirVu& Vu);
	/** Le joueur local frappe (couteau) ; un coup vu d'un autre ; son coup a touché */
	void CoupLocal();
	void CoupVu(bool bTouche);
	void CoupTouche();
	/** Le rechargement commence (geste et son) */
	void RechargeVue(float Duree);
	/** Chargeur vide : clic */
	void Vide();
	/** Le joueur local sort une arme (avant la réponse du serveur) */
	void SortieLocale(FName Nom);
	/** Le serveur confirme une touche (marqueur) */
	void Touche(bool bATerre);

	/** La vue du joueur local est à ses yeux (1re personne) : ses bras et son arme vus de soi. Sinon (3e personne : caméra de S16 ;
	 *  vue extérieure de S5) il voit son arme portée comme les autres. Lu sur la caméra montrée, quelle qu'elle soit */
	bool EstVueAuxYeux() const { return bVueAuxYeux; }
	/** Avancement de la visée (0 hanche → 1 épaulé) : pour le rapprochement de la caméra à l'épaule (S16) */
	float GetAlphaVisee() const { return AlphaVisee; }

	const FHotPointEtatViseur& GetEtatViseur() const { return EtatViseur; }
	/** Essais : les composants montrés */
	USkeletalMeshComponent* GetBrasFP() const { return BrasFP; }
	USkeletalMeshComponent* GetCorpsSource() const { return CorpsSource; }
	USceneComponent* GetArmeEnMainTP() const;
	USceneComponent* GetArmeEtuiTP() const;
	int32 GetNbEffetsTir() const { return NbEffetsTir; }
	/** Essais : le point de visée de l'arme vue de soi dans le repère de la caméra (X avant, Y droite, Z haut) ; faux sans mire */
	bool MireDansCamera(FVector& Local) const;
	int32 GetNbSonsJoues() const { return NbSonsJoues; }

	void ActualiserEtuis();

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent interface

private:
	/** Une arme portée affichée (une par emplacement) */
	struct FArmeAffichee
	{
		FName Nom;
		FHotPointLigneArmeVisuel V;
		FHotPointLigneArmeTir T;
		TWeakObjectPtr<USkeletalMeshComponent> Squelette;
		TWeakObjectPtr<UStaticMeshComponent> Statique;
		TWeakObjectPtr<USceneComponent> Etui;
		/** la bouche du canon et l'éjection, dans le repère du modèle */
		FVector Bouche = FVector::ZeroVector;
		FVector Ejection = FVector::ZeroVector;
		bool bEnMain = false;
	};

	ACharacter* Perso() const;
	UHotPointArmes* Armes() const;
	bool EstJoueurLocal() const;
	UCameraComponent* Camera() const;

	// ---- Mise en place ----
	void PreparerCorps();
	void PreparerPremierePersonne();
	void CopierApparence();
	void MettreAJourEmplacements();
	void ConstruireArme(FArmeAffichee& A, FName Nom, int32 Index);
	void DetruireArme(FArmeAffichee& A);
	void PlacerArme(FArmeAffichee& A, bool bEnMain);
	void MettreAJourArmeFP();
	void CalculerPointsArme(FArmeAffichee& A, USkeletalMesh* Maillage);

	// ---- Chaque image ----
	void MettreAJourAnimations(float Dt);
	void MettreAJourPremierePersonne(float Dt);
	void MettreAJourRecul(float Dt);
	void MettreAJourVisee(float Dt);
	void MettreAJourViseur(float Dt);
	/** En visée, la souris est plus lente : on ne garde qu'une part du mouvement de visée de cette image */
	void AppliquerSensibilite();
	/** Le point de visée de l'arme vue de soi (centre de la lunette, sinon l'os de la mire arrière) ; faux s'il n'y en a pas */
	bool PointDeMire(FVector& Monde) const;
	void MettreAJourFlou();

	/** La caméra montrée est-elle aux yeux ? (bVueAuxYeux) */
	void MettreAJourVue();

	// ---- Effets et sons ----
	void JouerEffetsTir(const FVector& Oeil, const TArray<FVector>& Fins, const TArray<FVector>& Normales, const TArray<uint8>& Surfaces, uint16 Numero, bool bPredit);
	FTransform BoucheMonde(bool bPremierePersonne) const;
	FTransform EjectionMonde(bool bPremierePersonne) const;
	void JouerSon(const FString& Chemins, const FVector& Ou, float Volume, float Hauteur, float PorteeM, int32 Graine);
	void JouerMontage(const FString& Chemin, float Duree, bool bCorps, bool bBras);
	USoundAttenuation* Attenuation(float PorteeM);
	template <typename T>
	T* Charger(const FString& Chemin);

	const FArmeAffichee* ArmeEnMain() const;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> CorpsSource;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> BrasFP;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> SuiveursFP;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> ArmeFPSquelette;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> ArmeFPStatique;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lumiere;

	bool bVueAuxYeux = true;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Garde;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<USoundAttenuation>> Attenuations;

	TMap<FString, TWeakObjectPtr<UObject>> Cache;
	/** Les chemins qui ne se chargent pas : on ne réessaie pas à chaque image */
	TSet<FString> Introuvables;
	/** Le joueur dont l'écran porte le réticule (le contrôleur peut déjà être parti à la fin du personnage) */
	TWeakObjectPtr<ULocalPlayer> JoueurViseur;

	FArmeAffichee Emplacements[2];
	FName ArmeFPNom;
	FName ArmeVue;
	TSubclassOf<UAnimInstance> ClasseOrigine;
	uint32 SignatureApparence = 0;
	double ProchaineVerifApparence = 0.0;

	// première personne
	float AlphaVisee = 0.f;
	FVector ReculArme = FVector::ZeroVector;
	FRotator ReculArmeRot = FRotator::ZeroRotator;
	FRotator Balancement = FRotator::ZeroRotator;
	FRotator RegardPrecedent = FRotator::ZeroRotator;
	/** Visée alignée sur la mire (greffe de Narrative Arsenal, « ADSSightSocketName ») : la correction qui met la mire sur l'axe de la caméra */
	FVector CorrectionMire = FVector::ZeroVector;
	/** Le flou de profondeur en visée : réglages de la caméra d'avant (rendus quand on cesse de viser) */
	bool bFlouApplique = false;
	float PhasePas = 0.f;
	float TempsRespiration = 0.f;
	FVector AncrageTete = FVector::ZeroVector;
	bool bAncrageValide = false;
	float ChampBase = 90.f;
	bool bChampModifie = false;

	// recul de la caméra
	FRotator ReculAAppliquer = FRotator::ZeroRotator;
	FRotator ReculApplique = FRotator::ZeroRotator;
	FHotPointMotifRecul MotifRecul;
	double DernierTirS = -1.0e9;

	// écran
	FHotPointEtatViseur EtatViseur;
	TSharedPtr<SHotPointViseur> Viseur;
	double DebutRechargeS = -1.0;
	float DureeRecharge = 0.f;

	int32 NbEffetsTir = 0;
	int32 NbSonsJoues = 0;
	int32 GraineSons = 0;
	float LumiereRestante = 0.f;
	FTimerHandle FinRecharge;
};
