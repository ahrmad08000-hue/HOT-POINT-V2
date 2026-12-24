// Le sous-système des lieux (T06a). Voir HotPointLieux.h.

#include "Crime/Lieux/HotPointLieux.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Partie/HotPointPlanPartie.h"

UHotPointLieux* UHotPointLieux::Get(const UObject* Contexte)
{
	UWorld* Monde = (Contexte && GEngine) ? GEngine->GetWorldFromContextObject(Contexte, EGetWorldErrorMode::ReturnNull) : nullptr;
	return Monde ? Monde->GetSubsystem<UHotPointLieux>() : nullptr;
}

bool UHotPointLieux::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	// seulement dans une partie (jeu, PIE) : jamais dans le monde de l'éditeur ni dans un aperçu
	const UWorld* Monde = Cast<UWorld>(Outer);
	return Monde && Monde->IsGameWorld();
}

void UHotPointLieux::OnWorldComponentsUpdated(UWorld& Monde)
{
	Super::OnWorldComponentsUpdated(Monde);

	// une seule fois (cet appel peut revenir, World.cpp l.2646, 2765, 5988), sur le serveur ou en solo : les clients reçoivent
	// les lieux par le réseau ; avant UHotPointPolice::OnWorldBeginPlay, qui construit la navigation (Police/HotPointPolice.cpp l.100-102)
	if (bLieuxPoses || Monde.GetNetMode() == NM_Client || !Monde.IsGameWorld())
	{
		return;
	}
	bLieuxPoses = true;

	const FString NomCarte = Monde.GetMapName();
	for (const HotPointLieuxGeometrie::FHotPointLieuPose& Pose : HotPointLieuxGeometrie::LieuxDeLaCarte(NomCarte))
	{
		PoserLieu(Monde, Pose);
	}
	if (Lieux.Num() > 0)
	{
		UE_LOG(LogHotPointLieux, Log, TEXT("%d lieux posés sur %s"), Lieux.Num(), *NomCarte);
	}
}

AHotPointLieu* UHotPointLieux::PoserPourTest(const HotPointLieuxGeometrie::FHotPointLieuPose& Pose)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
#if WITH_DEV_AUTOMATION_TESTS
	PosesDEssai().Add(Pose.Nom, Pose);
#endif
	return PoserLieu(*Monde, Pose);
}

#if WITH_DEV_AUTOMATION_TESTS
TMap<FName, HotPointLieuxGeometrie::FHotPointLieuPose>& UHotPointLieux::PosesDEssai()
{
	static TMap<FName, HotPointLieuxGeometrie::FHotPointLieuPose> Poses;
	return Poses;
}
#endif

AHotPointLieu* UHotPointLieux::PoserLieu(UWorld& Monde, const HotPointLieuxGeometrie::FHotPointLieuPose& Pose)
{
	FActorSpawnParameters Parametres;
	Parametres.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// posé par la partie, jamais enregistré dans la carte
	Parametres.ObjectFlags |= RF_Transient;
	AHotPointLieu* Lieu = Monde.SpawnActor<AHotPointLieu>(AHotPointLieu::StaticClass(), Pose.Repere, Parametres);
	if (Lieu)
	{
		Lieu->Initialiser(Pose);
		Lieux.Add(Lieu);
	}
	return Lieu;
}

void UHotPointLieux::Remettre(APawn* Bandit, const TArray<FHotPointObjetTire>& Objets, TArray<FHotPointObjetTire>& Reste) const
{
	// par défaut tout est accepté (seulement mesuré) : argent-sac branche son sac par SetRemise
	Reste.Reset();
	if (Remise)
	{
		Remise(Bandit, Objets, Reste);
	}
	// T23 : ce qui a été volé, et dans quel type de lieu (la Commande et le Trophée refusent un objet acheté)
	UHotPointPlanPartie* Plans = Bandit ? UHotPointPlanPartie::Get(this) : nullptr;
	const TObjectPtr<AHotPointLieu>* Ici = Plans ? Lieux.FindByPredicate([Bandit](const TObjectPtr<AHotPointLieu>& L)
	{
		return L && HotPointLieuxGeometrie::EstDansPose(L->GetPose(), Bandit->GetActorLocation());
	}) : nullptr;
	if (Ici)
	{
		if (Objets.Num() > 0) { Plans->ServeurNoterCoup(Bandit->GetPlayerState(), **Ici); }
		for (const FHotPointObjetTire& O : Objets) { if (O.Categorie == TEXT("OBJET")) { Plans->ServeurNoterVol(O.Objet, O.Quantite, (*Ici)->GetPose().Ligne.type); } }
		for (const FHotPointObjetTire& O : Reste) { if (O.Categorie == TEXT("OBJET")) { Plans->ServeurNoterVol(O.Objet, -O.Quantite, (*Ici)->GetPose().Ligne.type); } }
	}
}

FString UHotPointLieux::CheminMesures() const
{
	return CheminMesuresTest.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Mesures") / TEXT("fouilles.csv") : CheminMesuresTest;
}

void UHotPointLieux::EcrireMesure(const FHotPointMesureFouille& Mesure) const
{
	const UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() == NM_Client)
	{
		return;
	}
	// convention commune des mesures (TASKS/T08a-arrestation.md l.305-306) : colonnes communes d'abord, UTF-8, virgule, point décimal
	const FString Chemin = CheminMesures();
	IFileManager& Fichiers = IFileManager::Get();
	FString Texte;
	if (!Fichiers.FileExists(*Chemin))
	{
		Fichiers.MakeDirectory(*FPaths::GetPath(Chemin), true);
		Texte = TEXT("partie,temps_s,joueur,lieu,type_lieu,objectif,mode,duree_s,terminee,pieces,objets,alarme,vu,chaleur,palier,policiers_50m\n");
	}
	Texte += FString::Printf(TEXT("%s,%.2f,%s,%s,%s,%s,%s,%.2f,%d,%d,%d,%d,%d,%.1f,%d,%d\n"),
		*FApp::GetSessionId().ToString(EGuidFormats::DigitsWithHyphens), Mesure.TempsS, *Mesure.Joueur, *Mesure.Lieu.ToString(),
		*Mesure.TypeLieu.ToString(), *Mesure.Objectif.ToString(), *Mesure.Mode.ToString(), Mesure.DureeS, Mesure.bTerminee ? 1 : 0,
		Mesure.Pieces, Mesure.Objets, Mesure.bAlarme ? 1 : 0, Mesure.bVu ? 1 : 0, Mesure.Chaleur, Mesure.Palier, Mesure.Policiers);
	if (!FFileHelper::SaveStringToFile(Texte, *Chemin, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &Fichiers, FILEWRITE_Append))
	{
		UE_LOG(LogHotPointLieux, Warning, TEXT("Mesure de fouille non écrite : %s"), *Chemin);
	}
}
