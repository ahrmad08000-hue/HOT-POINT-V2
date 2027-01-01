#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointAppuis.h"
#include "HotPointJoueurFPS.generated.h"

class UInputMappingContext;
struct FInputActionValue;

// Parent natif de la copie de BP_BaseCharacter. Les composants, le corps et les
// animations viennent de ce Blueprint. La partie et les décisions restent ici.
UCLASS()
class AHotPointJoueurFPS : public ACharacter
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void ProcessEvent(UFunction* Function, void* Parameters) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& Vue) override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void CheckJumpInput(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	FName LigneFPS() const;
	/** T11 : son arme principale (touche 1), tenue par le serveur d'après le registre de munitions ; vide : il n'a que son pistolet */
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	FName ArmePrincipale() const { return ArmePrincipaleFPS; }
	/** L'arme en main se tient comme une arme de poing (Data/Armes_Mains.csv) */
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	bool PoingFPS() const;
	/** À mains nues, le corps joue le schéma « libre » (ABP_Unarmed) et non celui du pack (accroupi : le pack) */
	bool CorpsLibreFPS() const;
	/** Il regarde dans la lunette de son arme (Data/Armes_Tir.csv, lunette) : l'écran la dessine, son corps et son arme sont cachés */
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	bool LunetteFPS() const { return bLunetteFPS; }
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	int32 CaseFPS() const { return EmplacementFPS; }
	/** Les gestes du corps (rechargement, crosse) passent aussi dans le schéma des bras, ou non (tir) */
	void RelierGestesFPS(bool bRelier) const;
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	bool RechargeFPS() const { return CaseRechargeFPS >= 0 && CaseRechargeFPS == EmplacementFPS; }
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	bool ViseFPS() const { return bViseeFPS; }
#if !UE_BUILD_SHIPPING
	/** Essais (images) : comme la touche de visée tenue */
	void ViserEssaiFPS(bool bVise) { bActionViseeFPS = bVise; }
	void CourirEssaiFPS(bool bCourt) { bActionCourseFPS = bCourt; }
#endif
	bool PeutUtiliserFPS() const;
	AActor* ObjetFPS() const;
	void DemanderCaseFPS(int32 Indice);
	void DebutTirFPS();
	void FinTirFPS();
	/** La touche R : recharger, puis le geste net */
	void RechargerFPS();
	/** Il court pour de vrai : chez lui ce qu'il demande, sur le serveur la posture décidée */
	bool CourtFPS() const;
	/** En train de franchir un obstacle (GDD maître §9) */
	bool FranchitFPS() const { return DebutFranchiFPS >= 0.; }
	/** La touche Saut : franchir si un obstacle est devant, sauter sinon */
	void SautFPS();
	/** Caméra de la mort en cours (GDD maître §9) ; Origine : l'endroit d'où venait le coup, figé à cet instant */
	bool VueMortFPS(FVector* Origine = nullptr) const;
	/** Serveur : -1 mains vides, 0 arme principale, 1 pistolet */
	void EquiperFPS(int32 Indice);
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	void LireBallesFPS(int32& Chargeur, int32& Max, int32& Reserve, float& Recharge) const;
	UFUNCTION(BlueprintPure, Category="POINT CHAUD")
	int32 VersionMunitionsFPS() const;
	void ConfirmerCoupFPS(FName ArmeValidee);
	/** Un réglage de Data/SensationTir.csv (fiche 02 (m)) ; Defaut si la ligne manque */
	static float SensationTir(const TCHAR* Nom, float Defaut);
	/** Chez celui qui est touché : la vue sursaute (visuel seulement, la visée ne bouge pas) */
	void SursautFPS(const FVector& Origine, float Degats);
	const FVector& DeplacementMainsFPS() const { return Appuis.MainsCm; }
	/** Pour les essais : le coup visible en cours sur l'image [degrés], le rapport de sensibilité en visée */
	float CoupVueFPS() const { return CoupVuePitch; }
	/** L'avancée de la mise en joue, 0 hanche → 1 visée (le champ de vision et l'arme devant l'œil la suivent ensemble) */
	float ZoomVueFPS() const { return ZoomFPS; }
	float SensibiliteVueFPS() const { return RapportSensibiliteFPS; }
	class USoundBase* SonSautFPS(bool bReception) const { return bReception ? ReceptionFPS.Get() : DepartSautFPS.Get(); }
	bool GlisseEnCoursFPS() const { return bGlisseVueFPS; }

private:
	UPROPERTY(Replicated)
	int8 EmplacementFPS = -1;
	UPROPERTY(Replicated)
	FName ArmePrincipaleFPS;
	UPROPERTY(Replicated)
	bool bViseeFPS = false;
	UPROPERTY(Replicated)
	bool bCourseFPS = false;
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ContexteFPS;
	TWeakObjectPtr<class ULocalPlayer> JoueurLocalFPS;
	UFUNCTION(Server, Reliable)
	void ServeurCaseFPS(int32 Indice);
	UFUNCTION(Server, Reliable)
	void ServeurPostureFPS(bool Course, bool Visee);
	UFUNCTION(NetMulticast, Unreliable)
	void EffetCoupFPS();
	UFUNCTION(Client, Reliable)
	void ClientVueMortFPS(FVector_NetQuantize Origine);
	/** Serveur : retient d'où vient chaque coup reçu, et l'envoie au joueur quand il tombe */
	/** Franchir : un obstacle devant de grimper_hauteur_min à max (Data/Arrestation.csv). Le serveur revérifie avant d'accepter les
	 *  positions du joueur pendant le mouvement, et le remet à l'arrivée s'il finit ailleurs */
	bool TrouverFranchissementFPS(FVector& Arrivee, float& DureeS) const;
	void DemarrerFranchissementFPS(const FVector& Arrivee, float DureeS);
	void SuivreFranchissementFPS();
	UFUNCTION(Server, Reliable)
	void ServeurFranchirFPS();
	FVector DepartFranchiFPS = FVector::ZeroVector;
	FVector ArriveeFranchiFPS = FVector::ZeroVector;
	double DebutFranchiFPS = -1.;
	float DureeFranchiFPS = 0.f;
	float VitesseVolAvantFPS = 0.f;
	void SurToucheFPS(class UHotPointSante* Sante, AActor* Auteur);
	void SuivreVueMortFPS();
	TWeakObjectPtr<class UHotPointSante> SanteSuivieFPS;
	FVector OrigineCoupSubiFPS = FVector::ZeroVector;
	bool bATerreVuFPS = false;
	FVector VueMortOrigineFPS = FVector::ZeroVector;
	double VueMortDebutFPS = -100.;

	void BougerFPS(const FInputActionValue& Valeur);
	void RegarderFPS(const FInputActionValue& Valeur);
	void AccroupirFPS();
	void TirerFPS();
	void RetirerEntreesFPS();
	void AppliquerPostureFPS(bool Course, bool Visee);
	void ActualiserAnimationsFPS();
	/** La place du fusil devant l'épaule, pour tous ceux qui voient ce corps de l'extérieur (Data/Armes_Mains.csv, tenue_*) */
	void PlacerArmeFPS(float DeltaTime);
	void JouerGesteFPS(bool Recharge);
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UAnimSequence>> GestesFPS;

	/** Serveur : l'arme principale suit le registre de munitions ; si elle change en main, la nouvelle est sortie */
	void SuivreArmePrincipaleFPS(bool bLibre);
	/** Chaque écran : l'objet en main prend le modèle, la mire et la bouche de son arme (Data/Armes_Mains.csv) */
	void HabillerObjetFPS();
	void RetirerHabillageFPS(AActor* Objet);
	class USceneComponent* RepereObjetFPS(FName Etiquette) const;
	/** Le geste du corps que l'objet en main annonce (propriétés Character_… du pack) */
	class UAnimSequenceBase* GesteObjetFPS(const TCHAR* Nom) const;
	void SonDuCoupFPS();
	void RegarderDansLaLunetteFPS();
	int32 CaseSuivanteFPS(int32 Sens) const;
	/** Serveur : l'arme que l'objet en main représente */
	FName ArmeEquipeeFPS;
	TWeakObjectPtr<AActor> ObjetHabilleFPS;
	FName LigneHabilleeFPS;
	/** T16 : les accessoires déjà posés sur l'arme (UHotPointAccessoires::GetVersion) : un changement la rhabille */
	int32 VersionModsFPS = -1;
	/** T16 : la lampe et le point du laser montés sur l'arme en main (dessinés sur chaque machine) */
	UPROPERTY(Transient)
	TObjectPtr<class USpotLightComponent> LampeFPS;
	UPROPERTY(Transient)
	TObjectPtr<class UStaticMeshComponent> PointLaserFPS;
	void SuivreLaserFPS();
	double RehabillerFPS = 0;
	bool bLunetteFPS = false;
	TWeakObjectPtr<APlayerController> LunetteChezFPS;
	TWeakObjectPtr<AActor> ObjetCacheFPS;
	/** Son corps n'est pas dessiné chez lui : dans la lunette, ou la caméra collée à lui (distance de l'œil à la caméra, cm) */
	bool bCorpsCacheFPS = false;
	float ReculCameraFPS = 300.f;
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<class USoundBase>> SonsTirFPS;
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<class USoundAttenuation>> PorteesTirFPS;
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<class UNiagaraSystem>> EclairsArmesFPS;

	void ActualiserGlisseFPS(bool bLibre);
	void ChoisirAllureFPS();
	UPROPERTY(Transient)
	TSubclassOf<class UAnimInstance> AnimationArmeeFPS;
	UPROPERTY(Transient)
	TSubclassOf<class UAnimInstance> AnimationLibreFPS;
	void SuivreCameraFPS(bool bActif);
	void ChangerModeFPS();
	void EffetsVisuelsFPS();
	UPROPERTY(Replicated)
	double FinGlisseFPS = 0;
	UPROPERTY(Transient)
	TObjectPtr<class UAnimSequence> GlisseFPS;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> DepartSautFPS;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> ReceptionFPS;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> SonGlisseFPS;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> FinSonGlisseFPS;
	UPROPERTY(Transient)
	TObjectPtr<class USoundAttenuation> PorteeGlisseFPS;
	UPROPERTY(Transient)
	TArray<TSubclassOf<class UCameraShakeBase>> CamerasFPS;

	TWeakObjectPtr<class UAudioComponent> GlissementAudioFPS;
	TWeakObjectPtr<class UCameraShakeBase> BalancementFPS;
	TWeakObjectPtr<class APlayerCameraManager> CameraLocaleFPS;
	int32 AllureCameraFPS = -1;
	bool bGlisseVueFPS = false;
	bool bEtaitAccroupiFPS = false;
	double SautEnAttenteFPS = 0.;
	double DernierElanFPS = -1.;
	double ProchaineGlisseFPS = 0.;
	float ElanFPS = 0.f;
	float FrictionAvantGlisseFPS = 0.f;
	float FreinAvantGlisseFPS = 0.f;
	float FacteurAvantGlisseFPS = 0.f;
	FHotPointAppuis Appuis;
	float OuvertureCourseFPS = 0.f;
	bool bCoupParCoupFPS = false;
	bool bActionCourseFPS = false;
	/** GDD maître §9, course puis tir : la dernière image où il courait, l'heure avant laquelle la course ne reprend pas, et un
	 *  appui donné pendant que l'arme remonte (le coup part, touche relâchée ou non) */
	double FinCourseFPS = -10.;
	double PasDeCourseFPS = 0.;
	bool bCoupDuFPS = false;
	/** T114 : le « clic » du chargeur et le second appui sur R (le serveur juge) */
	void SuivreClicFPS();
	void GesteNetFPS(class UHotPointMunitionsJoueur& Munitions);
	void SonClicFPS(float Hauteur);
	double HeureServeurFPS() const;
	float ClicJoueFPS = 0.f;
	float GesteFaitFPS = 0.f;
	UPROPERTY(Transient)
	TObjectPtr<class USoundBase> ClicFPS;
	void CourirFPS() { bActionCourseFPS = true; }
	void RelacherCourseFPS() { bActionCourseFPS = false; }
	float MarcheViseeFPS = 0;
	float FovViseeFPS = 0;
	bool bTirTenuFPS = false;
	bool bTirDirectFPS = false;
	uint64 ImageRegardFPS = MAX_uint64;
	uint64 ImageTirFPS = MAX_uint64;
	void OrienterFPS(FVector2D Mouvement);
	bool bActionViseeFPS = false;
	void ViserFPS() { bActionViseeFPS = true; }
	void RelacherFPS() { bActionViseeFPS = false; }
	int32 BallesPrevuesFPS = -1;
	int32 CasePrevueFPS = -1;
	double RevoirPrevisionFPS = 0.0;
	bool bCourseDemandeeFPS = false;
	bool bViseeDemandeeFPS = false;
	bool bKitInitialFPS = false;
	/** T60 : il a commencé les mains vides et n'a encore rien choisi (devenu policier, il reçoit son arme de service en main) */
	bool bMainsVidesFPS = false;
	bool bCourseServeurFPS = false;
	bool bViseeServeurFPS = false;
	UPROPERTY(Replicated)
	int8 CaseRechargeFPS = -1;
	bool bRechargeVueFPS = false;
	double ProchainCoupFPS = 0;
	double ProchaineCaseFPS = 0;
	float MarcheFPS = 0;
	float AccroupiFPS = 0;
	float CourseFPS = 0;
	float ZoomFPS = 0;
	float PartDehorsFPS = 1.f;
	TWeakObjectPtr<UActorComponent> TenueFPS;
	/** Le coup visible sur l'image (ressort amorti : position et vitesse), le roulis, et l'alternance du roulis */
	float CoupVuePitch = 0, VitesseVuePitch = 0, CoupVueRoulis = 0, VitesseVueRoulis = 0;
	int32 NumeroCoupVue = 0;
	FName LigneVueFPS = NAME_None;
	float ChampViseeFPS = 80, DureeViseeFPS = 0.2f;
	/** tan(champ actuel / 2) / tan(champ à la hanche / 2) : la souris tourne d'autant moins que l'image est grossie */
	float RapportSensibiliteFPS = 1;
	void CoupVue(float Pitch, float Roulis);
};

/** Met le joueur à pied actuel comme corps de ce mode de jeu ; faux (et la raison) s'il ne peut pas servir */
bool HotPointChoisirJoueurFPS(AGameModeBase& Mode, FString& Refus);

UCLASS()
class AHotPointModeFPS : public AHotPointJeuGameMode
{
	GENERATED_BODY()
public:
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};
