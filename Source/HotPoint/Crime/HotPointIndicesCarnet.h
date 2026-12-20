// Le carnet d'un joueur (T04c) : les indices relevés, en lignes courtes, en haut à droite de l'écran pendant quelques secondes.
//   - Un policier y lit chaque indice relevé par la police (calibre, nombre, âge, tireur s'il est recherché, distance et direction).
//   - Un bandit y lit qu'on a relevé SES traces (« Tes douilles ont été relevées ») : il sait qu'il est sur la piste (GAME_DESIGN §5 :
//     le bandit voit ce qui le trahit).
// Un acteur par joueur, possédé par son contrôleur et répliqué à lui seul (bOnlyRelevantToOwner) : le nom d'un tireur ne part jamais
// chez un autre bandit. Le serveur écrit (Ecrire) ; le client affiche. Quand la piste (T04b) aura ses appels radio, ses lignes y entreront.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "HotPointIndicesCarnet.generated.h"

class APlayerController;
class SVerticalBox;
class SWidget;

USTRUCT()
struct FHotPointLigneCarnet
{
	GENERATED_BODY()

	UPROPERTY()
	FString Texte;

	/** Où (pour « à 120 m au nord-est » chez le lecteur) */
	UPROPERTY()
	FVector_NetQuantize Lieu = FVector::ZeroVector;

	/** Heure du serveur à l'écriture */
	UPROPERTY()
	float Heure = 0.f;
};

/** T28 : le dossier d'un recherché, tel que le lit un policier */
USTRUCT()
struct FHotPointDossier
{
	GENERATED_BODY()

	UPROPERTY()
	FString Nom;
	UPROPERTY()
	FString Preuves;
	UPROPERTY()
	FString Methode;
	/** Ce qu'un témoin en a dit */
	UPROPERTY()
	FString Vu;
	UPROPERTY()
	FVector_NetQuantize Lieu = FVector::ZeroVector;
	/** Heure de partie du dernier fait connu [s] */
	UPROPERTY()
	float HeureS = 0.f;
	UPROPERTY()
	bool bIdentifie = false;

	bool operator==(const FHotPointDossier& A) const
	{
		return Nom == A.Nom && Preuves == A.Preuves && Methode == A.Methode && Vu == A.Vu && FVector(Lieu).Equals(FVector(A.Lieu), 1.0) && HeureS == A.HeureS && bIdentifie == A.bIdentifie;
	}
};

UCLASS(NotPlaceable)
class AHotPointIndicesCarnet : public AActor
{
	GENERATED_BODY()

public:
	AHotPointIndicesCarnet();

	/** Écrit une ligne au carnet de ce joueur (serveur seulement ; le carnet est créé au premier mot) */
	static void Ecrire(APlayerController* Joueur, const FString& Texte, const FVector& Lieu);

	/** T28 : les dossiers des recherchés (serveur ; rien n'est envoyé s'ils n'ont pas changé) */
	static void PublierDossiers(APlayerController* Joueur, const TArray<FHotPointDossier>& Nouveaux);
	const TArray<FHotPointDossier>& GetDossiers() const { return Dossiers; }

	/** Le carnet de ce joueur, nul s'il n'en a pas encore */
	static AHotPointIndicesCarnet* De(const APlayerController* Joueur);

	const TArray<FHotPointLigneCarnet>& GetLignes() const { return Lignes; }

	/** Le texte affiché d'une ligne pour un lecteur à `Ici` (avec la distance et la direction) */
	static FString TexteAffiche(const FHotPointLigneCarnet& Ligne, const FVector& Ici);

	/** Lignes visibles à l'écran en ce moment (essais) */
	int32 NbLignesAffichees() const { return NbAffichees; }

	//~ Begin AActor interface
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Raison) override;
	//~ End AActor interface

private:
	UFUNCTION()
	void OnRep_Lignes();

	void Afficher();
	void CreerAffichage();
	static AHotPointIndicesCarnet* Ouvrir(APlayerController* Joueur);

	UPROPERTY(ReplicatedUsing = OnRep_Lignes)
	TArray<FHotPointLigneCarnet> Lignes;

	UPROPERTY(Replicated)
	TArray<FHotPointDossier> Dossiers;

	TSharedPtr<SVerticalBox> Liste;
	TSharedPtr<SWidget> Contenu;
	int32 NbAffichees = 0;
	float ChronoAffichage = 0.f;
};
