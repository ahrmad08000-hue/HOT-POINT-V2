// Essai de la casse sur la vraie carte (fiche TASKS/TM3e-casse.md) : HotPoint.TM3.Casse.Ville. À lancer dans l'éditeur complet (rendu :
// images par seconde, photos), avec les réglages du lanceur (maillages préparés tout de suite, ombres virtuelles coupées).
//
// Ouvre /Game/VilleNeuve/L_VilleNeuve (rien n'est enregistré), lance une partie, compte les objets cassables par type, cherche une rangée
// d'au moins 5 lampadaires alignés sans mur sur le chemin, y pose une voiture du jeu avec le joueur au volant, lancée à 100 km/h, plein
// gaz le long de la rangée. Vérifié : les lampadaires cassent, la voiture ralentit sans s'arrêter, des morceaux volent ; mesuré : images
// par seconde la seconde d'avant et les 3 s d'après le premier choc ; puis le pire cas : 30 sapins (le plus gros composant à instances,
// 16 000) puis 20 platanes cassés d'un coup, 3 s de mesure chacun. Photos : Saved/Claude/TM3/casse/ville_1.png et ville_2.png ;
// bilan : Saved/Claude/TM3/casse/ville.txt.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetCompilingManager.h"
#include "Components/BoxComponent.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Containers/Ticker.h"
#include "HAL/IConsoleManager.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "VilleNeuve/CasseMonde.h"

namespace HotPointCasseVilleEssai
{
	const TCHAR* const Carte = TEXT("/Game/VilleNeuve/L_VilleNeuve");
	constexpr double LancementKmh = 100.0;
	constexpr double ReculM = 30.0;
	constexpr int32 RangeeMin = 5;
	constexpr double PreteDelaiS = 120.0, EssaiDelaiS = 60.0;

	FString Dossier()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude/TM3/casse");
	}

	/** Images par seconde : moyenne et pire 1 % (d'après la durée des images) */
	void Images(const TArray<double>& Durees, double& Moyenne, double& Pire)
	{
		Moyenne = 0.0;
		Pire = 0.0;
		if (Durees.IsEmpty())
		{
			return;
		}
		double Somme = 0.0;
		for (const double D : Durees)
		{
			Somme += D;
		}
		Moyenne = Durees.Num() / FMath::Max(Somme, 1.0e-6);
		TArray<double> Triees = Durees;
		Triees.Sort([](double A, double B) { return A > B; });
		const int32 N = FMath::Max(1, Durees.Num() / 100);
		double Lentes = 0.0;
		for (int32 I = 0; I < N; ++I)
		{
			Lentes += Triees[I];
		}
		Pire = N / FMath::Max(Lentes, 1.0e-6);
	}

	/**
	 * La plus longue rangée d'au moins RangeeMin lampadaires alignés (de 20 à 45 m l'un de l'autre, à 1,5 m près) sans mur ni barrière
	 * ni voiture garée sur le chemin ; Liste : les objets cassables par type ; Absents : les types cassables du tableau qu'aucun objet
	 * de la carte ne porte (modèle renommé ou retiré). Vide si aucune.
	 */
	TArray<FVector> TrouverRangee(UWorld* Monde, const UHotPointCasseSousSysteme& Casse, FString& Liste, FString& Absents, int32& NombreLampadaires)
	{
		const TArray<FHotPointCasseType>& Types = Casse.GetTypes();
		TArray<int32> ParType;
		ParType.SetNumZeroed(Types.Num());
		TArray<FVector> Lampadaires;
		const int32 TypeLampadaire = Types.IndexOfByPredicate([](const FHotPointCasseType& T) { return T.Nom == FName(TEXT("LAMPADAIRE")); });
		for (int32 O = 0; O < Casse.NombreObjets(); ++O)
		{
			FVector Pied;
			int32 Type;
			if (Casse.InfosObjet(O, Pied, Type))
			{
				++ParType[Type];
				if (Type == TypeLampadaire)
				{
					Lampadaires.Add(Pied);
				}
			}
		}
		for (int32 I = 0; I < Types.Num(); ++I)
		{
			if (ParType[I] > 0)
			{
				Liste += FString::Printf(TEXT(" %s %d ;"), *Types[I].Nom.ToString(), ParType[I]);
			}
			else if (Types[I].bCassable)
			{
				Absents += FString::Printf(TEXT(" %s"), *Types[I].Nom.ToString());
			}
		}
		NombreLampadaires = Lampadaires.Num();
		TArray<FVector> Meilleure;
		FCollisionQueryParams Requete(SCENE_QUERY_STAT(CasseVille), false);
		for (int32 A = 0; A < Lampadaires.Num() && Meilleure.Num() < 8; A += 3)
		{
			for (int32 B = 0; B < Lampadaires.Num(); ++B)
			{
				const FVector D = Lampadaires[B] - Lampadaires[A];
				const double L = D.Size2D();
				if (B == A || L < 2000.0 || L > 4500.0 || FMath::Abs(D.Z) > 100.0)
				{
					continue;
				}
				TArray<FVector> Suite = { Lampadaires[A], Lampadaires[B] };
				FVector Suivant = Lampadaires[B] + D;
				for (int32 K = 0; K < 10; ++K)
				{
					const FVector* Trouve = Lampadaires.FindByPredicate([&Suivant](const FVector& P) { return FVector::Dist2D(P, Suivant) < 150.0 && FMath::Abs(P.Z - Suivant.Z) < 100.0; });
					if (!Trouve)
					{
						break;
					}
					Suite.Add(*Trouve);
					Suivant = *Trouve + D;
				}
				if (Suite.Num() < RangeeMin || Suite.Num() <= Meilleure.Num())
				{
					continue;
				}
				const FVector Dir = D.GetSafeNormal2D();
				const FVector Depart = Suite[0] - Dir * ReculM * 100.0 + FVector(0.0, 0.0, 80.0);
				FHitResult Coup;
				const bool bMur = Monde->LineTraceSingleByChannel(Coup, Depart, Suite.Last() + Dir * 1000.0 + FVector(0.0, 0.0, 80.0), ECC_WorldStatic, Requete)
					|| Monde->LineTraceSingleByChannel(Coup, Depart + FVector(0.0, 0.0, 60.0), Suite.Last() + Dir * 1000.0 + FVector(0.0, 0.0, 140.0), ECC_WorldStatic, Requete);
				if (!bMur)
				{
					Meilleure = Suite;
				}
			}
		}
		return Meilleure;
	}

	/**
	 * 13/11 (S9) : la ligne de la rangée, ajustée sur TOUS ses pieds (sens du premier au dernier, puis décalage latéral moyen). Prise
	 * sur les deux premiers seulement (avant), un premier pied décalé de ~0,75 m (TrouverRangee tolère 1,5 m) tournait la ligne de
	 * 1,3° : la voiture roulait droit mais à côté de la rangée (écart +0,74 m par lampadaire, 3 sur 8 dans son couloir, essai rouge
	 * depuis la carte de 2 km²).
	 */
	void LigneRangee(const TArray<FVector>& Rangee, FVector& Origine, FVector& Sens)
	{
		Sens = (Rangee.Last() - Rangee[0]).GetSafeNormal2D();
		const FVector Droite(-Sens.Y, Sens.X, 0.0);
		double Moyen = 0.0;
		for (const FVector& P : Rangee)
		{
			Moyen += FVector::DotProduct(P - Rangee[0], Droite);
		}
		Origine = Rangee[0] + Droite * (Moyen / FMath::Max(1, Rangee.Num()));
	}

	/** Une voiture du jeu posée ReculM avant la rangée, le joueur au volant (la caméra la suit), lancée à LancementKmh ; nul si raté */
	AHotPointVoiture* PoserVoiture(UWorld* Monde, const TArray<FVector>& Rangee, FString& Erreur)
	{
		FVector Origine;
		FVector Sens;
		LigneRangee(Rangee, Origine, Sens);
		const FVector Depart = Origine - Sens * ReculM * 100.0 + FVector(0.0, 0.0, 60.0);
		const FTransform Place(Sens.Rotation(), Depart);
		APlayerController* PC = Monde->GetFirstPlayerController();
		AHotPointPersonnage* Perso = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointVoiture* V = Perso ? Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), Place, Param) : nullptr;
		if (!V)
		{
			Erreur = TEXT("voiture ou joueur absent (le joueur doit être à pied)");
			return nullptr;
		}
		V->bGaree = false;
		Perso->SetActorLocation(Depart + Sens.RotateAngleAxis(90.0, FVector::UpVector) * 300.0);
		if (!Perso->MonterDans(V))
		{
			Erreur = TEXT("le joueur ne monte pas dans la voiture");
			return nullptr;
		}
		V->Teleporter(Place, static_cast<float>(LancementKmh / 0.036));
		return V;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointCasseVilleRemettre, TWeakObjectPtr<AWorldSettings>, Reglages, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointCasseVilleRemettre::Update()
{
	if (AWorldSettings* R = Reglages.Get())
	{
		R->DefaultGameMode = ModeAvant;
	}
	return true;
}

class FHotPointCasseVille : public IAutomationLatentCommand
{
public:
	explicit FHotPointCasseVille(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		using namespace HotPointCasseVilleEssai;
		const double Horloge = FPlatformTime::Seconds();
		if (Horloge - DebutReel > PreteDelaiS + EssaiDelaiS)
		{
			return Echouer(TEXT("essai pas fini à temps"));
		}
		if (!Voiture.IsValid())
		{
			if (Horloge - DebutReel > PreteDelaiS)
			{
				return Echouer(TEXT("partie pas prête (ou aucune rangée de lampadaires)"));
			}
			Preparer();
			return bEchec;
		}
		AHotPointVoiture* V = Voiture.Get();
		UWorld* Monde = MondeJeu.Get();
		UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		if (!V || !Monde || !Casse)
		{
			return Echouer(TEXT("la partie ou la voiture a disparu"));
		}
		const double T = Monde->GetTimeSeconds() - DebutRoule;
		const double Dt = FApp::GetDeltaTime();
		// après le passage : le pire cas, des arbres cassés d'un coup près de la voiture (30 sapins du plus gros composant, puis 20 platanes)
		if (Etape > 0)
		{
			FHotPointEntreesVoiture Frein;
			Frein.Frein = 1.f;
			V->DefinirEntrees(Frein);
			if (DebutPire < 0.0)
			{
				const TCHAR* Type = Etape == 1 ? TEXT("ARBRE_CONIFERE") : TEXT("ARBRE_PLATANE");
				const int32 Voulu = Etape == 1 ? 30 : 20;
				const int32 MorceauxAvant = Casse->GetMesures().Envols;
				CassesPire[Etape - 1] = Casse->CasserPourEssai(FName(Type), V->GetActorLocation(), Voulu, 2500.0);
				EnvolsPire[Etape - 1] = Casse->GetMesures().Envols - MorceauxAvant;
				DebutPire = Monde->GetTimeSeconds();
				return false;
			}
			DureesPire[Etape - 1].Add(Dt);
			if (Monde->GetTimeSeconds() - DebutPire > 3.0)
			{
				DebutPire = -1.0;
				if (++Etape > 2)
				{
					Conclure(*Casse, *V);
					return true;
				}
			}
			return false;
		}
		const int32 CassesMaintenant = Casse->GetMesures().Chocs - ChocsDepart;
		if (CassesMaintenant > 0 && PremierChoc < 0.0)
		{
			PremierChoc = T;
			VitesseAuChoc = V->GetVitesseKmh();
		}
		if (PremierChoc < 0.0)
		{
			if (T > 0.1)
			{
				DureesAvant.Add(Dt);
			}
		}
		else if (T - PremierChoc <= 3.0)
		{
			DureesApres.Add(Dt);
			VitesseMin = FMath::Min(VitesseMin, static_cast<double>(V->GetVitesseKmh()));
			MorceauxMax = FMath::Max(MorceauxMax, Casse->MorceauxEnVol());
			if (Photo == 0 && T - PremierChoc >= 0.35)
			{
				FScreenshotRequest::RequestScreenshot(Dossier() / TEXT("ville_1.png"), false, false);
				Photo = 1;
			}
			else if (Photo == 1 && T - PremierChoc >= 1.2)
			{
				FScreenshotRequest::RequestScreenshot(Dossier() / TEXT("ville_2.png"), false, false);
				Photo = 2;
			}
		}
		FHotPointEntreesVoiture Touches;
		Touches.Gaz = 1.f;
		// 13/11 (S9) : le joueur tient sa ligne (celle ajustée sur tous les pieds, LigneRangee) même si un choc le dévie : volant
		// proportionnel à l'écart avec la ligne et à l'angle avec elle (Volant +1 = à droite ; droite de Sens = (-Sens.Y, Sens.X)),
		// borné à un demi-tour de volant. Ce qui est vérifié ne change pas.
		if (PiedsRangee.Num() > 0)
		{
			const FVector Droite(-Sens.Y, Sens.X, 0.0);
			const double EcartM = FVector::DotProduct(V->GetActorLocation() - OrigineLigne, Droite) / 100.0;
			const double Angle = FVector::DotProduct(V->GetActorForwardVector().GetSafeNormal2D(), Droite);
			Touches.Volant = static_cast<float>(FMath::Clamp(-0.15 * EcartM - 3.0 * Angle, -0.5, 0.5));
		}
		V->DefinirEntrees(Touches);
		Trajet.Add(V->GetActorLocation());
		// le passage va jusqu'au bout de la rangée (231 m, environ 8 s au tour 27) : avant le 06/11 soir il s'arrêtait 3,2 s après
		// le premier choc et ne comptait que les chocs de ces 3,2 s
		const double Avance = FVector::DotProduct(V->GetActorLocation() - Fin, Sens);
		if (Avance > 1000.0 || T > 30.0)
		{
			FinPassage(*Casse, *V);
			Etape = 1;
		}
		return false;
	}

private:
	bool Echouer(const FString& Message)
	{
		Test->AddError(FString::Printf(TEXT("Casse (ville) : %s"), *Message));
		bEchec = true;
		Ecrire(TEXT("ÉCHEC : ") + Message);
		Enregistrer();
		return true;
	}

	void Ecrire(const FString& Texte)
	{
		UE_LOG(LogTemp, Display, TEXT("TM3e %s"), *Texte);
		Test->AddInfo(Texte);
		Bilan.Add(Texte);
	}

	void Enregistrer()
	{
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*HotPointCasseVilleEssai::Dossier());
		FFileHelper::SaveStringArrayToFile(Bilan, *(HotPointCasseVilleEssai::Dossier() / TEXT("ville.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	void Preparer()
	{
		using namespace HotPointCasseVilleEssai;
		UWorld* Monde = nullptr;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			if (Contexte.WorldType == EWorldType::PIE && Contexte.World())
			{
				Monde = Contexte.World();
			}
		}
		if (!Monde || Monde->GetTimeSeconds() < 3.0)
		{
			return;
		}
		MondeJeu = Monde;
		UHotPointCasseSousSysteme* Casse = Monde->GetSubsystem<UHotPointCasseSousSysteme>();
		if (!Casse || !Casse->EstActive())
		{
			Echouer(TEXT("la casse n'est pas en service sur la carte"));
			return;
		}
		FString Liste;
		int32 NombreLampadaires = 0;
		const TArray<FVector> Meilleure = TrouverRangee(Monde, *Casse, Liste, TypesAbsents, NombreLampadaires);
		Ecrire(FString::Printf(TEXT("carte : %d objets cassables ;%s%s"), Casse->NombreObjets(), *Liste,
			TypesAbsents.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" ABSENTS DE LA CARTE :%s"), *TypesAbsents)));
		NombreObjets = Casse->NombreObjets();
		if (Meilleure.Num() < RangeeMin)
		{
			Echouer(FString::Printf(TEXT("aucune rangée d'au moins %d lampadaires dégagée (%d lampadaires)"), RangeeMin, NombreLampadaires));
			return;
		}
		LigneRangee(Meilleure, OrigineLigne, Sens);
		Fin = Meilleure.Last();
		Rangee = Meilleure.Num();
		// les objets de la rangée (leurs pieds viennent de InfosObjet : mêmes valeurs) et le rayon d'un lampadaire
		const TArray<FHotPointCasseType>& Types = Casse->GetTypes();
		const int32 TypeLampadaire = Types.IndexOfByPredicate([](const FHotPointCasseType& Ty) { return Ty.Nom == FName(TEXT("LAMPADAIRE")); });
		RayonLampadaire = Types.IsValidIndex(TypeLampadaire) ? Types[TypeLampadaire].RayonM * 100.0 : 15.0;
		ObjetsRangee.Init(INDEX_NONE, Rangee);
		for (int32 O = 0; O < Casse->NombreObjets(); ++O)
		{
			FVector Pied;
			int32 Type;
			if (Casse->InfosObjet(O, Pied, Type) && Type == TypeLampadaire)
			{
				for (int32 I = 0; I < Rangee; ++I)
				{
					if (FVector::DistSquared(Pied, Meilleure[I]) < 1.0)
					{
						ObjetsRangee[I] = O;
					}
				}
			}
		}
		PiedsRangee = Meilleure;
		FString Erreur;
		AHotPointVoiture* V = PoserVoiture(Monde, Meilleure, Erreur);
		if (!V)
		{
			Echouer(Erreur);
			return;
		}
		Voiture = V;
		ChocsDepart = Casse->GetMesures().Chocs;
		DebutRoule = Monde->GetTimeSeconds();
		Ecrire(FString::Printf(TEXT("rangée de %d lampadaires tous les %.0f m (de %s à %s) ; voiture lancée à %.0f km/h, %0.f m avant le premier"),
			Rangee, FVector::Dist2D(Meilleure[0], Meilleure[1]) / 100.0, *Meilleure[0].ToCompactString(), *Fin.ToCompactString(), LancementKmh, ReculM));
	}

	/** Le passage le long de la rangée : ce qui est mesuré à la fin */
	/**
	 * Fin du passage : chaque lampadaire de la rangée comparé à la trajectoire réelle de la voiture. Couloir de contact = demi-largeur
	 * de la boîte de la voiture (celle que la casse balaie) + rayon du lampadaire, moins 20 cm de marge : un lampadaire dans le couloir
	 * doit être cassé (la voiture en lacet balaie plus large, jamais moins).
	 */
	void FinPassage(const UHotPointCasseSousSysteme& Casse, const AHotPointVoiture& V)
	{
		Casses = Casse.GetMesures().Chocs - ChocsDepart;
		VitesseFin = V.GetVitesseKmh();
		const UBoxComponent* Boite = V.GetCorps();
		const double DemiLargeur = Boite ? Boite->GetScaledBoxExtent().Y : 90.0;
		Couloir = DemiLargeur + RayonLampadaire - 20.0;
		FString Detail;
		for (int32 I = 0; I < PiedsRangee.Num(); ++I)
		{
			const FVector P(PiedsRangee[I].X, PiedsRangee[I].Y, 0.0);
			double Ecart = 1.0e9;
			for (int32 K = 0; K + 1 < Trajet.Num(); ++K)
			{
				Ecart = FMath::Min(Ecart, static_cast<double>(FMath::PointDistToSegment(P, FVector(Trajet[K].X, Trajet[K].Y, 0.0), FVector(Trajet[K + 1].X, Trajet[K + 1].Y, 0.0))));
			}
			const bool bCasse = Casse.EstCasse(ObjetsRangee[I]);
			const bool bDans = Ecart < Couloir;
			CassesRangee += bCasse ? 1 : 0;
			DansCouloir += bDans ? 1 : 0;
			CassesCouloir += bDans && bCasse ? 1 : 0;
			Detail += FString::Printf(TEXT(" n°%d à %.2f m %s %s ;"), I + 1, Ecart / 100.0, bDans ? TEXT("(dans le couloir)") : TEXT("(hors couloir)"),
				ObjetsRangee[I] == INDEX_NONE ? TEXT("introuvable") : (bCasse ? TEXT("cassé") : TEXT("intact")));
		}
		Ecrire(FString::Printf(TEXT("rangée : couloir de la voiture %.2f m de part et d'autre de sa trajectoire (demi-largeur %.2f m + rayon %.2f m - 0,20 m) ;%s"),
			Couloir / 100.0, DemiLargeur / 100.0, RayonLampadaire / 100.0, *Detail));
	}

	void Conclure(const UHotPointCasseSousSysteme& Casse, const AHotPointVoiture& V)
	{
		using namespace HotPointCasseVilleEssai;
		const FHotPointCasseMesures& M = Casse.GetMesures();
		double MoyAvant, PireAvant, MoyApres, PireApres;
		Images(DureesAvant, MoyAvant, PireAvant);
		Images(DureesApres, MoyApres, PireApres);
		Ecrire(FString::Printf(TEXT("passage : %d objets cassés dont %d lampadaires de la rangée de %d (%d sur %d dans le couloir de la voiture), %d pertes de vitesse ; %.0f km/h au premier choc, %.0f km/h au plus bas (3 s), %.0f km/h au bout de la rangée ; %d doubles et %d éclats lancés, %d en vol au plus"),
			Casses, CassesRangee, Rangee, CassesCouloir, DansCouloir, M.Pertes, VitesseAuChoc, VitesseMin, VitesseFin, M.Envols, M.Eclats, MorceauxMax));
		Ecrire(FString::Printf(TEXT("images par seconde (éditeur, partie dans l'éditeur) : %.0f en moyenne (%.0f au pire 1 %%) la seconde d'avant ; %.0f (%.0f au pire 1 %%) les 3 s d'après le premier choc"),
			MoyAvant, PireAvant, MoyApres, PireApres));
		double MoyPire[2], PirePire[2];
		for (int32 I = 0; I < 2; ++I)
		{
			Images(DureesPire[I], MoyPire[I], PirePire[I]);
			Ecrire(FString::Printf(TEXT("pire cas : %d %s cassés d'un coup (%d volent, les autres sont trop loin de la caméra) : %.0f images par seconde (%.0f au pire 1 %%) les 3 s d'après"),
				CassesPire[I], I == 0 ? TEXT("sapins") : TEXT("platanes"), EnvolsPire[I], MoyPire[I], PirePire[I]));
		}
		Enregistrer();
		// le nombre d'arbres du décor change à chaque tour de la carte (37 528 objets le 06/11 midi, 26 582 au tour 24) : on vérifie
		// plutôt que chaque type du tableau est posé sur la carte (un modèle renommé n'y serait plus reconnu)
		Test->TestTrue(TEXT("Ville : la casse est en service sur L_VilleNeuve (plus de 1 000 objets)"), NombreObjets > 1000);
		Test->TestTrue(FString::Printf(TEXT("Ville : chaque type cassable du tableau est sur la carte (absents :%s)"), *TypesAbsents), TypesAbsents.IsEmpty());
		Test->TestTrue(FString::Printf(TEXT("Ville : la voiture longe la rangée (%d lampadaires sur %d dans son couloir, au moins la moitié)"), DansCouloir, Rangee),
			DansCouloir * 2 >= Rangee);
		Test->TestTrue(FString::Printf(TEXT("Ville : tous les lampadaires dans le couloir de la voiture sont cassés (%d sur %d)"), CassesCouloir, DansCouloir),
			DansCouloir > 0 && CassesCouloir == DansCouloir);
		Test->TestTrue(TEXT("Ville : la voiture n'est pas arrêtée (au plus bas, plus de la moitié de sa vitesse au premier choc)"),
			VitesseAuChoc > 30.0 && VitesseMin > 0.5 * VitesseAuChoc);
		Test->TestTrue(TEXT("Ville : des morceaux volent (près de la caméra)"), M.Envols > 0 && M.Eclats > 0);
		// les images par seconde de l'éditeur ne valent rien ici (préparation des ombrages : 1 par seconde le 06/11) : elles sont mesurées
		// dans le jeu par la commande HotPoint.Casse.Essai (plus bas)
		Test->TestTrue(TEXT("Ville : pire cas : des sapins et des platanes cassent d'un coup"), CassesPire[0] > 0 && CassesPire[1] > 0);
	}

	FAutomationTestBase* Test;
	TWeakObjectPtr<UWorld> MondeJeu;
	TWeakObjectPtr<AHotPointVoiture> Voiture;
	bool bEchec = false;
	double DebutReel = FPlatformTime::Seconds();
	double DebutRoule = 0.0;
	double PremierChoc = -1.0;
	double VitesseAuChoc = 0.0;
	double VitesseMin = 1.0e9;
	int32 ChocsDepart = 0;
	int32 Rangee = 0;
	int32 NombreObjets = 0;
	FString TypesAbsents;
	int32 MorceauxMax = 0;
	int32 Photo = 0;
	int32 Etape = 0;
	int32 Casses = 0;
	int32 CassesRangee = 0;
	int32 DansCouloir = 0;
	int32 CassesCouloir = 0;
	double Couloir = 0.0;
	double RayonLampadaire = 15.0;
	TArray<int32> ObjetsRangee;
	TArray<FVector> PiedsRangee;
	TArray<FVector> Trajet;
	double VitesseFin = 0.0;
	double DebutPire = -1.0;
	int32 CassesPire[2] = { 0, 0 };
	int32 EnvolsPire[2] = { 0, 0 };
	TArray<double> DureesPire[2];
	FVector Sens = FVector::ForwardVector;
	FVector OrigineLigne = FVector::ZeroVector;
	FVector Fin = FVector::ZeroVector;
	TArray<double> DureesAvant;
	TArray<double> DureesApres;
	TArray<FString> Bilan;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointCasseVilleTest, "HotPoint.TM3.Casse.Ville", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointCasseVilleTest::RunTest(const FString& Parameters)
{
	using namespace HotPointCasseVilleEssai;
	AHotPointVoiture::ForcerModePourEssai(false);
	// la carte de préférence ouverte au lancement de l'éditeur (ligne de commande) : l'ouvrir pendant les essais a planté l'éditeur
	// (« Had to pass SMU back to game thread » sur MI_VN_Beton, puis IsInGameThread dans ShowFlags.cpp, 06/11)
	UWorld* Ouverte = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	const bool bDejaOuverte = Ouverte && Ouverte->GetOutermost()->GetName() == Carte;
	if (!bDejaOuverte && !TestTrue(TEXT("Ouverture de L_VilleNeuve dans l'éditeur"), FEditorFileUtils::LoadMap(Carte, false, false)))
	{
		return false;
	}
	// les maillages prêts avant la partie (sinon pas de collision au sol : piège noté)
	FAssetCompilingManager::Get().FinishAllCompilation();
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* Reglages = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!TestNotNull(TEXT("Réglages de la carte"), Reglages))
	{
		return false;
	}
	TSubclassOf<AGameModeBase> ModeAvant = Reglages->DefaultGameMode;
	Reglages->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseVille(this));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointCasseVilleRemettre(TWeakObjectPtr<AWorldSettings>(Reglages), ModeAvant));
	return true;
}

// ============================================================================================================ mesure dans le jeu
//
// HotPoint.Casse.Essai [quitter] : dans le jeu (lancé comme Tools/Essayer_ville_neuve.bat, joueur à pied), après 15 s : 5 s au repos,
// puis une voiture lancée à 100 km/h le long d'une rangée de lampadaires (plein gaz, le joueur au volant), puis 30 sapins et 20 platanes
// cassés d'un coup près de la voiture ; images par seconde de chaque moment dans Saved/Claude/TM3/casse/fps_casse.txt ; « quitter » ferme
// le jeu à la fin. (Outil d'essai : il n'existe que dans l'éditeur lancé en jeu, pas dans le jeu empaqueté.)

namespace HotPointCasseVilleEssai
{
	struct FMesureJeu
	{
		bool bQuitter = false;
		int32 Etape = 0;
		double DebutEtape = 0.0;
		TWeakObjectPtr<AHotPointVoiture> Voiture;
		int32 ChocsDepart = 0;
		double PremierChoc = -1.0;
		int32 Rangee = 0;
		int32 Casses[3] = { 0, 0, 0 };
		bool bCasse[3] = { false, false, false };
		/** repos, avant le premier choc, 3 s après, sapins, platanes, 500 vitres (07/11) */
		TArray<double> Durees[6];
		TArray<FString> Bilan;
	};

	UWorld* MondeDeJeu()
	{
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			if ((Contexte.WorldType == EWorldType::Game || Contexte.WorldType == EWorldType::PIE) && Contexte.World() && Contexte.World()->HasBegunPlay())
			{
				return Contexte.World();
			}
		}
		return nullptr;
	}

	void Noter(FMesureJeu& M, const FString& Texte)
	{
		UE_LOG(LogTemp, Display, TEXT("TM3e %s"), *Texte);
		M.Bilan.Add(Texte);
	}

	/** Une image ; faux quand c'est fini */
	bool ImageMesure(FMesureJeu& M, float Dt)
	{
		UWorld* Monde = MondeDeJeu();
		UHotPointCasseSousSysteme* Casse = Monde ? Monde->GetSubsystem<UHotPointCasseSousSysteme>() : nullptr;
		if (!Monde || !Casse)
		{
			return true;
		}
		const double T = Monde->GetTimeSeconds();
		AHotPointVoiture* V = M.Voiture.Get();
		auto Passer = [&M, T](int32 Etape) { M.Etape = Etape; M.DebutEtape = T; };
		switch (M.Etape)
		{
		case 0:
			if (T >= 15.0)
			{
				Noter(M, FString::Printf(TEXT("casse : %d objets cassables ; mesure au repos (5 s)"), Casse->NombreObjets()));
				Passer(1);
			}
			return true;
		case 1:
			M.Durees[0].Add(Dt);
			if (T - M.DebutEtape >= 5.0)
			{
				FString Liste;
				FString Absents;
				int32 NombreLampadaires = 0;
				const TArray<FVector> Rangee = TrouverRangee(Monde, *Casse, Liste, Absents, NombreLampadaires);
				FString Erreur = TEXT("aucune rangée de lampadaires dégagée");
				V = Rangee.Num() >= RangeeMin ? PoserVoiture(Monde, Rangee, Erreur) : nullptr;
				if (!V)
				{
					Noter(M, TEXT("ÉCHEC : ") + Erreur);
					Passer(6);
					return true;
				}
				M.Voiture = V;
				M.Rangee = Rangee.Num();
				M.ChocsDepart = Casse->GetMesures().Chocs;
				Noter(M, FString::Printf(TEXT("rangée de %d lampadaires ; voiture lancée à %.0f km/h"), Rangee.Num(), LancementKmh));
				Passer(2);
			}
			return true;
		case 2:
		{
			if (!V)
			{
				Passer(6);
				return true;
			}
			FHotPointEntreesVoiture Gaz;
			Gaz.Gaz = 1.f;
			V->DefinirEntrees(Gaz);
			if (M.PremierChoc < 0.0 && Casse->GetMesures().Chocs > M.ChocsDepart)
			{
				M.PremierChoc = T;
			}
			M.Durees[M.PremierChoc < 0.0 ? 1 : 2].Add(Dt);
			if ((M.PremierChoc >= 0.0 && T - M.PremierChoc >= 3.0) || T - M.DebutEtape > 10.0)
			{
				Noter(M, FString::Printf(TEXT("passage : %d objets cassés, %d doubles et %d éclats lancés depuis le début"), Casse->GetMesures().Chocs - M.ChocsDepart,
					Casse->GetMesures().Envols, Casse->GetMesures().Eclats));
				Passer(3);
			}
			return true;
		}
		case 3:
		case 4:
		case 5:
		{
			const int32 I = M.Etape - 3;
			if (V)
			{
				FHotPointEntreesVoiture Frein;
				Frein.Frein = 1.f;
				V->DefinirEntrees(Frein);
			}
			if (!M.bCasse[I])
			{
				M.bCasse[I] = true;
				const FVector Place = V ? V->GetActorLocation() : FVector::ZeroVector;
				if (I < 2)
				{
					M.Casses[I] = Casse->CasserPourEssai(FName(I == 0 ? TEXT("ARBRE_CONIFERE") : TEXT("ARBRE_PLATANE")), Place, I == 0 ? 30 : 20, 2500.0);
				}
				else
				{
					// 500 vitres d'un coup autour de la voiture (rez-de-chaussée et vitrines) : plaques de verre brisé et éclats
					M.Casses[I] = Casse->CasserPourEssai(FName(TEXT("VITRE_RDC")), Place, 300, 400.0) + Casse->CasserPourEssai(FName(TEXT("VITRE_VITRINE")), Place, 200, 400.0);
				}
			}
			M.Durees[3 + I].Add(Dt);
			if (T - M.DebutEtape >= 3.0)
			{
				Passer(M.Etape + 1);
			}
			return true;
		}
		default:
			break;
		}
		const TCHAR* Noms[6] = { TEXT("au repos (à pied)"), TEXT("en voiture avant le premier choc"), TEXT("les 3 s après le premier choc"),
			TEXT("30 sapins cassés d'un coup (3 s)"), TEXT("20 platanes cassés d'un coup (3 s)"), TEXT("500 vitres cassées d'un coup (3 s)") };
		Noter(M, FString::Printf(TEXT("vitres au catalogue : %d ; plaques de verre brisé posées : %d"), Casse->NombreVitres(), Casse->PlaquesPosees()));
		for (int32 I = 0; I < 6; ++I)
		{
			double Moyenne, Pire;
			Images(M.Durees[I], Moyenne, Pire);
			Noter(M, FString::Printf(TEXT("%s : %.0f images par seconde en moyenne, %.0f au pire 1 %% (%d images)%s"), Noms[I], Moyenne, Pire, M.Durees[I].Num(),
				I >= 3 ? *FString::Printf(TEXT(" ; %d cassés"), M.Casses[I - 3]) : TEXT("")));
		}
		FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Dossier());
		FFileHelper::SaveStringArrayToFile(M.Bilan, *(Dossier() / TEXT("fps_casse.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		if (M.bQuitter)
		{
			FPlatformMisc::RequestExit(false);
		}
		return false;
	}

	void LancerMesure(const TArray<FString>& Arguments)
	{
		TSharedRef<FMesureJeu> M = MakeShared<FMesureJeu>();
		M->bQuitter = Arguments.Contains(TEXT("quitter"));
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([M](float Dt) { return ImageMesure(*M, Dt); }));
		UE_LOG(LogTemp, Display, TEXT("TM3e mesure de la casse lancée (15 s d'attente)"));
	}

	FAutoConsoleCommand CommandeMesure(TEXT("HotPoint.Casse.Essai"),
		TEXT("Essai de la casse dans le jeu : repos, rangée de lampadaires fauchée à 100 km/h, 30 sapins et 20 platanes cassés d'un coup ; images par seconde dans Saved/Claude/TM3/casse/fps_casse.txt (argument quitter : ferme le jeu)"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&LancerMesure));
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
