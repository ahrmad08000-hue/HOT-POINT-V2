// Essais automatiques de la fiche TC1 (voitures détaillées de MODELES_3D, S2 du 11/11) :
//   HotPoint.TC1.Donnees  : Data/Peintures.csv, Data/CarrosseriesPolice.csv, colonnes nom et modele3d de Data/Carrosseries.csv : 20 voitures,
//                           au moins 2 peintures chacune, aucune couleur interdite hors police (STYLE.md §4), noms inventés (aucune
//                           marque réelle), la police avec sa livrée et ses feux
//   HotPoint.TC1.Import   : chaque ensemble visuel DA_<Nom> (Tools/voitures_3d/unreal/importer_voitures.py) : caisse, 4 roues, portes,
//                           peinture du jeu sur la caisse, Nanite sur les morceaux opaques et pas sur les vitres, pièces KIT_ des
//                           bandits, gyrophares et optiques de la police
//   HotPoint.TC1.Voiture  : une voiture posée dans une carte vide devient chacune des 20 : voiture détaillée montée (carrosserie simple et
//                           cylindres cachés), peinture, version préparée, gyrophares de la police (la sirène qui les commande est
//                           celle de S1 : ses essais), phares et feux stop
//   HotPoint.TC1.Reseau   : hôte + 2 invités (50 ms, 1 % de pertes) : la même voiture, la même peinture et la même version chez tous ;
//                           un invité au volant qui demande une autre peinture est refusé ; une voiture répliquée après coup (comme chez
//                           un joueur arrivé en cours de partie) a l'état du moment
//   HotPoint.TC1.ServeurDedie : serveur dédié + 1 client : le serveur ne monte aucune voiture détaillée, le client si
//   HotPoint.TC1.Rares    : les 30 voitures rares à voler (Data/CarrosseriesRares.csv) : nom inventé, peintures, voiture détaillée montée
//   HotPoint.TC1.Legeres  : les 12 voitures légères de la circulation et des voitures garées, et le scooter de décor
//                           (Data/CarrosseriesLegeres.csv, contrat de TASKS/TM4-circulation.md §5) : maillages importés à leurs cotes,
//                           avant +X, roue d'axe Y centrée, sans Nanite, 4 niveaux de détail, matières de la circulation

#include "Misc/AutomationTest.h"
#include "Circulation/HotPointCirculationDonnees.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Vehicles/Habillage/HotPointLivrees.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"   // DVKCarVisual.h (plugin) déclare un acteur sans inclure son en-tête
#include "DVKCarVisual.h"
#include "DVKEmergencyLights.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Core/HotPointEtatJoueur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Vehicles/Habillage/HotPointHabillage.h"
#include "Vehicles/Habillage/HotPointVisuel3D.h"
#include "Vehicles/Voiture/HotPointCarrosserie.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

namespace HotPointTC1
{
	/** Les voitures du pack Vehicles_Vol1 (13/11) : les lignes car_059 et car_06x (polices et civiles des packs) */
	static bool EstDuPack(const FString& Id, const FHotPointCarrosserie& C)
	{
		return Id == TEXT("car_059") || Id.StartsWith(TEXT("car_06")) || C.Camp == TEXT("civil");
	}

	/** Les 20 voitures jouables (sans les lignes de camp POLICE et BANDIT), ou les 30 voitures rares, ou les 6 des packs Vehicles_Vol1 et CitySampleVehicles */
	static TMap<FName, FHotPointCarrosserie> Voitures(bool bRares = false, bool bPack = false)
	{
		TMap<FName, FHotPointCarrosserie> Lignes = HotPointCarrosserie::Toutes();
		Lignes.Remove(TEXT("POLICE"));
		Lignes.Remove(TEXT("BANDIT"));
		for (auto It = Lignes.CreateIterator(); It; ++It)
		{
			if (bPack)
			{
				if (!EstDuPack(It.Key().ToString(), It.Value()))
				{
					It.RemoveCurrent();
				}
				continue;
			}
			if (EstDuPack(It.Key().ToString(), It.Value()) || (It.Value().Camp == TEXT("rare")) != bRares)
			{
				It.RemoveCurrent();
			}
		}
		return Lignes;
	}

	/** Mots de marques et de modèles réels qui ne doivent paraître dans aucun nom montré (GAME_DESIGN §13) */
	static bool NomReel(const FString& Nom)
	{
		static const TCHAR* const Mots[] = { TEXT("nissan"), TEXT("toyota"), TEXT("honda"), TEXT("mazda"), TEXT("subaru"), TEXT("mitsubishi"),
			TEXT("lexus"), TEXT("silvia"), TEXT("skyline"), TEXT("gtr"), TEXT("gt-r"), TEXT("nsx"), TEXT("brz"), TEXT("rx7"), TEXT("rx-7"),
			TEXT("fairlady"), TEXT("datsun"), TEXT("ferrari"), TEXT("porsche"), TEXT("bmw"), TEXT("ford"), TEXT("dodge"), TEXT("chevrolet") };
		for (const TCHAR* Mot : Mots)
		{
			if (Nom.Contains(Mot, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	static bool EstPeintureDuJeu(UMaterialInterface* M)
	{
		return M && M->GetBaseMaterial() && M->GetBaseMaterial()->GetName() == TEXT("M_PeintureVoiture");
	}

	static bool EstOptiquePolice(UMaterialInterface* M)
	{
		return M && M->GetBaseMaterial() && M->GetBaseMaterial()->GetName() == TEXT("M_FeuPolice");
	}

	/** La couleur posée sur la caisse (données de primitive 0 à 2) */
	static FLinearColor CouleurPosee(const UHotPointVisuel3D* V)
	{
		const UStaticMeshComponent* Caisse = V ? V->GetMorceau(TEXT("CAISSE")) : nullptr;
		const TArray<float>& D = Caisse ? Caisse->GetCustomPrimitiveData().Data : TArray<float>();
		return D.Num() >= 3 ? FLinearColor(D[0], D[1], D[2]) : FLinearColor::Transparent;
	}
}

// ---------------------------------------------------------------- les données

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1DonneesTest, "HotPoint.TC1.Donnees", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1DonneesTest::RunTest(const FString& Parameters)
{
	HotPointHabillage::Recharger();
	const TMap<FName, FHotPointCarrosserie> Voitures = HotPointTC1::Voitures();
	TestEqual(TEXT("TC1 : 20 voitures dans Data/Carrosseries.csv"), Voitures.Num(), 20);
	int32 Police = 0;
	for (const TPair<FName, FHotPointCarrosserie>& Paire : Voitures)
	{
		const FHotPointCarrosserie& C = Paire.Value;
		const FString Id = Paire.Key.ToString();
		TestFalse(*FString::Printf(TEXT("TC1 : %s a un nom inventé"), *Id), C.Nom.IsEmpty());
		TestFalse(*FString::Printf(TEXT("TC1 : %s (%s), aucun nom de marque réelle"), *Id, *C.Nom), HotPointTC1::NomReel(C.Nom));
		TestFalse(*FString::Printf(TEXT("TC1 : %s a son modèle détaillé (modele3d)"), *C.Nom), C.Modele3D.IsNull());
		const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(C.Nom);
		TestTrue(*FString::Printf(TEXT("TC1 : %s a au moins 2 peintures (%d)"), *C.Nom, Peintures.Num()), Peintures.Num() >= 2);
		FHotPointEquipementPolice E;
		const bool bPolice = HotPointHabillage::Police(C.Nom, E);
		TestEqual(*FString::Printf(TEXT("TC1 : %s, équipement de police si et seulement si camp police"), *C.Nom), bPolice, C.Camp == TEXT("police"));
		for (const FHotPointPeinture& P : Peintures)
		{
			TestFalse(*FString::Printf(TEXT("TC1 : %s, peinture « %s » au nom inventé"), *C.Nom, *P.Nom), P.Nom.IsEmpty() || HotPointTC1::NomReel(P.Nom));
			if (C.Camp == TEXT("bandit"))
			{
				const FColor Srgb = P.Couleur.ToFColorSRGB();
				TestFalse(*FString::Printf(TEXT("TC1 : %s, « %s » n'est ni bleue ni orange vif (STYLE.md §4)"), *C.Nom, *P.Nom), HotPointHabillage::CouleurInterditeHorsPolice(Srgb));
				TestFalse(*FString::Printf(TEXT("TC1 : %s, « %s » est une peinture d'usine"), *C.Nom, *P.Nom), P.bLivree);
			}
		}
		if (bPolice)
		{
			++Police;
			TestTrue(*FString::Printf(TEXT("TC1 : %s, la première peinture est la livrée"), *C.Nom), Peintures.Num() > 0 && Peintures[0].bLivree);
			TestTrue(*FString::Printf(TEXT("TC1 : %s, feux connus (%s)"), *C.Nom, *E.Feux),
				E.Feux == TEXT("barre") || E.Feux == TEXT("gyrophare_central") || E.Feux == TEXT("gyrophare_magnetique"));
			if (E.Livree != TEXT("banalisee"))
			{
				// 12/11 soir (calage du style, *ROB RUN*) : caisse noire brillante et portes blanches (2e peinture), la barre est rouge et bleue
				const FColor Noir = Peintures.Num() > 0 ? Peintures[0].Couleur.ToFColorSRGB() : FColor::White;
				const FColor Blanc = Peintures.Num() > 1 ? Peintures[1].Couleur.ToFColorSRGB() : FColor::Black;
				TestTrue(*FString::Printf(TEXT("TC1 : %s, caisse noire de la police #0E0E12"), *C.Nom), Noir == FColor(0x0E, 0x0E, 0x12));
				TestTrue(*FString::Printf(TEXT("TC1 : %s, portes blanches #F2F2F0 (2e peinture, tous les camps de police sauf la banalisée)"), *C.Nom), Blanc == FColor(0xF2, 0xF2, 0xF0));
			}
		}
	}
	TestEqual(TEXT("TC1 : 10 voitures de police équipées"), Police, 10);
	return true;
}

// ---------------------------------------------------------------- l'import

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1ImportTest, "HotPoint.TC1.Import", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1ImportTest::RunTest(const FString& Parameters)
{
	int32 Triangles = 0;
	for (const TPair<FName, FHotPointCarrosserie>& Paire : HotPointTC1::Voitures())
	{
		const FHotPointCarrosserie& C = Paire.Value;
		const UDVKCarVisualSet* Ensemble = Cast<UDVKCarVisualSet>(C.Modele3D.TryLoad());
		if (!TestNotNull(*FString::Printf(TEXT("TC1 : %s, l'ensemble visuel %s se charge"), *C.Nom, *C.Modele3D.ToString()), Ensemble))
		{
			continue;
		}
		TMap<FName, const FDVKVisualNode*> Noeuds;
		for (const FDVKVisualNode& N : Ensemble->Nodes)
		{
			Noeuds.Add(N.Name, &N);
		}
		bool bPeinture = false;
		bool bOptique = false;
		bool bKit = false;
		int32 Tri = 0;
		for (const FDVKVisualNode& N : Ensemble->Nodes)
		{
			if (!N.Mesh)
			{
				continue;
			}
			Tri += N.Mesh->GetNumTriangles(0);
			const FString Nom = N.Name.ToString();
			bKit |= Nom.StartsWith(TEXT("KIT_"));
			for (const FStaticMaterial& M : N.Mesh->GetStaticMaterials())
			{
				bPeinture |= HotPointTC1::EstPeintureDuJeu(M.MaterialInterface.Get());
				bOptique |= HotPointTC1::EstOptiquePolice(M.MaterialInterface.Get());
			}
			const bool bNanite = N.Mesh->IsNaniteEnabled();
			if (Nom.EndsWith(TEXT("_VITRE")))
			{
				TestFalse(*FString::Printf(TEXT("TC1 : %s, la vitre %s sans Nanite (verre translucide)"), *C.Nom, *Nom), bNanite);
			}
			else if (Nom == TEXT("CAISSE"))
			{
				TestTrue(*FString::Printf(TEXT("TC1 : %s, la caisse en Nanite"), *C.Nom), bNanite);
			}
		}
		Triangles += Tri;
		for (const TCHAR* Morceau : { TEXT("CAISSE"), TEXT("ROUE_AVG"), TEXT("ROUE_AVD"), TEXT("ROUE_ARG"), TEXT("ROUE_ARD") })
		{
			const FDVKVisualNode* const* N = Noeuds.Find(Morceau);
			TestTrue(*FString::Printf(TEXT("TC1 : %s a le morceau %s, avec son maillage"), *C.Nom, Morceau), N && (*N)->Mesh);
		}
		const FDVKVisualNode* const* RoueAvg = Noeuds.Find(TEXT("ROUE_AVG"));
		if (RoueAvg)
		{
			// repère d'Unreal : avant +X, gauche -Y (ConversionUtilities.h:16) ; roue sur le sol, à son rayon
			TestTrue(*FString::Printf(TEXT("TC1 : %s, roue avant gauche devant et à gauche (%s)"), *C.Nom, *(*RoueAvg)->PivotCm.ToString()),
				(*RoueAvg)->PivotCm.X > 50.0 && (*RoueAvg)->PivotCm.Y < -40.0 && (*RoueAvg)->PivotCm.Z > 20.0 && (*RoueAvg)->PivotCm.Z < 50.0);
			TestEqual(*FString::Printf(TEXT("TC1 : %s, rôle roue, coin 0"), *C.Nom), (int32)(*RoueAvg)->Role * 10 + (*RoueAvg)->Corner, (int32)EDVKVisualRole::Wheel * 10);
		}
		TestTrue(*FString::Printf(TEXT("TC1 : %s, la caisse porte la peinture du jeu (M_PeintureVoiture)"), *C.Nom), bPeinture);
		if (C.Camp == TEXT("police"))
		{
			TestTrue(*FString::Printf(TEXT("TC1 : %s, gyrophares et halos (UDVKEmergencyLights)"), *C.Nom), Ensemble->EmergencyLights.HasContent() && Ensemble->EmergencyLights.BeaconNodes.Num() > 0);
			TestTrue(*FString::Printf(TEXT("TC1 : %s, optiques de police (M_FeuPolice)"), *C.Nom), bOptique);
		}
		else
		{
			TestTrue(*FString::Printf(TEXT("TC1 : %s, pièces de la version préparée (KIT_)"), *C.Nom), bKit);
			TestFalse(*FString::Printf(TEXT("TC1 : %s, aucun gyrophare"), *C.Nom), Ensemble->EmergencyLights.HasContent());
		}
		AddInfo(FString::Printf(TEXT("%s : %d nœuds, %d triangles"), *C.Nom, Ensemble->Nodes.Num(), Tri));
	}
	AddInfo(FString::Printf(TEXT("20 voitures : %d triangles"), Triangles));
	return true;
}

// ---------------------------------------------------------------- une voiture, sans réseau

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1VoitureTest, "HotPoint.TC1.Voiture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1VoitureTest::RunTest(const FString& Parameters)
{
	HotPointHabillage::Recharger();
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Nouvelle carte de test"), Monde))
	{
		return false;
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointVoiture* Voiture = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)), Param);
	if (!TestNotNull(TEXT("Voiture posée"), Voiture))
	{
		return false;
	}
	int32 AvecLumieres = 0;
	int32 AvecLivree = 0;
	TMap<FName, FHotPointCarrosserie> ToutesLesVoitures = HotPointTC1::Voitures();
	ToutesLesVoitures.Append(HotPointTC1::Voitures(false, true));   // les 20 jouables, puis les 6 des packs
	for (const TPair<FName, FHotPointCarrosserie>& Paire : ToutesLesVoitures)
	{
		const FHotPointCarrosserie& C = Paire.Value;
		const bool bCivil = C.Camp == TEXT("civil");   // voitures civiles du pack Vehicles_Vol1 (ni police ni bandit : aucun kit, aucun gyrophare)
		Voiture->TypeVoiture = C.Camp == TEXT("police") ? FName(TEXT("POLICE")) : (bCivil ? FName(TEXT("CIVIL")) : FName(TEXT("BANDIT_SPORT")));
		if (!TestTrue(*FString::Printf(TEXT("TC1 : la voiture devient %s"), *C.Nom), Voiture->ChoisirVoiture(Paire.Key.ToString())))
		{
			continue;
		}
		UHotPointVisuel3D* V = Voiture->GetVisuel3D();
		if (!TestNotNull(*FString::Printf(TEXT("TC1 : %s, voiture détaillée montée"), *C.Nom), V))
		{
			continue;
		}
		TestEqual(*FString::Printf(TEXT("TC1 : %s, nom de la carrosserie en service"), *C.Nom), Voiture->GetNomCarrosserie(), C.Nom);
		TestTrue(*FString::Printf(TEXT("TC1 : %s, au moins 12 morceaux visibles (%d)"), *C.Nom, V->NbMorceauxVisibles()), V->NbMorceauxVisibles() >= (HotPointTC1::EstDuPack(Paire.Key.ToString(), C) ? 6 : 12));
		TestFalse(*FString::Printf(TEXT("TC1 : %s, carrosserie simple et boîte cachées"), *C.Nom), Voiture->GetCaisse3D()->IsVisible() || Voiture->GetBoite()->IsVisible());
		if (!HotPointTC1::EstDuPack(Paire.Key.ToString(), C))
		{
			if (!TestNotNull(TEXT("Ensemble monté"), V->GetEnsemble())) continue;
			auto* Support = V->GetMorceau(TEXT("CAISSE"));
			bool bLaque = false;
			for (int32 I=0; Support && I<Support->GetNumMaterials(); ++I)
			{
				const auto* Mat = Support->GetMaterial(I);
				bLaque |= Mat && Mat->GetFName() == TEXT("M_LaqueParc") && Mat->IsTwoSided();
			}
			TestTrue(*FString::Printf(TEXT("%s : tôle double face"), *C.Nom), bLaque);
			const auto& Panneaux = HotPointLivrees::Panneaux(V->GetEnsemble()->GetFName());
			TestTrue(*FString::Printf(TEXT("%s : livrée complète"), *C.Nom), Panneaux.Num() >= 3);
			TInlineComponentArray<UProceduralMeshComponent*> Pieces(Voiture);
			int32 Total = 0;
			for (auto* L : Pieces)
			{
				if (!L->GetAttachParent() || !L->GetAttachParent()->IsAttachedTo(V)) continue;
				++Total;
				if (L->GetAttachParent() == Support)
					TestTrue(TEXT("Garnissage intérieur double face"), L->GetMaterial(0) && L->GetMaterial(0)->IsTwoSided());
				TestTrue(TEXT("Pas de collision supplémentaire"), L->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
				TestTrue(TEXT("Surface dessinée"), L->GetProcMeshSection(0) && L->GetProcMeshSection(0)->ProcIndexBuffer.Num() > 0);
				TestEqual(TEXT("Visibilité identique au panneau"), L->IsVisible(), L->GetAttachParent()->IsVisible());
			}
			TestEqual(*FString::Printf(TEXT("%s : les panneaux ne s'accumulent pas au remontage"), *C.Nom), Total, Panneaux.Num());
			if (C.Nom == TEXT("Garrick_Boucan"))
			{
				const auto* Feux = V->GetMorceau(TEXT("FEUX"));
				TestTrue(TEXT("Boucan, feux à hauteur du panneau arrière"), Feux && Feux->GetRelativeLocation().Z == 31.);
			}
			V->Cacher(true);
			for (const auto& P : Panneaux)
			{
				auto* M = V->GetMorceau(P.Nom);
				if (!TestNotNull(TEXT("Tôle support"), M)) continue;
				for (const auto& Fils : M->GetAttachChildren())
					if (Cast<UProceduralMeshComponent>(Fils)) TestFalse(TEXT("Livrée masquée"), Fils->IsVisible());
			}
			V->Cacher(false);
			if (C.Camp == TEXT("bandit"))
			{
				for (bool bKit : {true,false})
				{
					V->DefinirVersion(bKit);
					for (auto* L : Pieces)
						if (L->GetAttachParent() && L->GetAttachParent()->IsAttachedTo(V))
							TestEqual(TEXT("Le garnissage suit la version de son support"), L->IsVisible(), L->GetAttachParent()->IsVisible());
				}
			}
			if (C.Camp == TEXT("police"))
			{
				V->DefinirService(false);
				for (auto* L : Pieces)
					if (L->GetAttachParent() == V->GetMorceau(TEXT("PORTE_G")))
						TestEqual(TEXT("Aucune bande de patrouille hors service"), L->IsVisible(), C.Nom == TEXT("Embrun_Masque"));
				V->DefinirService(true);
			}
			++AvecLivree;
		}
		// E10 : phares la nuit, feux stop au freinage
		AvecLumieres += V->NbLumieres() > 0 ? 1 : 0;
		V->DefinirPhares(true, true);
		TestTrue(*FString::Printf(TEXT("TC1 : %s, phares et feux stop allumés (%d matières pilotées)"), *C.Nom, V->NbLumieres()), V->SontPharesAllumes() && V->SontFeuxStopAllumes());
		V->DefinirPhares(false, false);
		const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(C.Nom);
		const uint8 N = static_cast<uint8>(FMath::Max(0, Peintures.Num() - 1));
		const bool bBandit = C.Camp == TEXT("bandit");
		TestTrue(*FString::Printf(TEXT("TC1 : %s, le serveur pose la peinture n° %d"), *C.Nom, N), Voiture->DefinirHabillage(N, bBandit));
		TestTrue(*FString::Printf(TEXT("TC1 : %s, couleur de la caisse = peinture n° %d"), *C.Nom, N),
			Peintures.IsValidIndex(N) && HotPointTC1::CouleurPosee(V).Equals(Peintures[N].Couleur, 1e-3f));
		TestFalse(*FString::Printf(TEXT("TC1 : %s, peinture hors liste refusée"), *C.Nom), Voiture->DefinirHabillage(200, false));
		if (bCivil)
		{
			TestNull(*FString::Printf(TEXT("TC1 : %s, aucun gyrophare sur une voiture civile"), *C.Nom), V->GetEmergencyLightsComponent());
			continue;
		}
		if (bBandit)
		{
			TestTrue(*FString::Printf(TEXT("TC1 : %s, version préparée posée"), *C.Nom), V->EstVersionPreparee());
			int32 KitsVisibles = 0;
			for (const FDVKVisualNode& Noeud : V->GetEnsemble()->Nodes)
			{
				const UStaticMeshComponent* M = V->GetMorceau(Noeud.Name);
				KitsVisibles += M && Noeud.Name.ToString().StartsWith(TEXT("KIT_")) && M->IsVisible() ? 1 : 0;
			}
			TestTrue(*FString::Printf(TEXT("TC1 : %s, les pièces KIT_ se voient"), *C.Nom), KitsVisibles > 0);
			TestNull(*FString::Printf(TEXT("TC1 : %s, pas de gyrophares sur une voiture de bandit"), *C.Nom), V->GetEmergencyLightsComponent());
		}
		else
		{
			TestFalse(*FString::Printf(TEXT("TC1 : %s, pas de version préparée pour la police"), *C.Nom), Voiture->DefinirHabillage(0, true));
			TestFalse(*FString::Printf(TEXT("TC1 : %s, gyrophares éteints sans sirène"), *C.Nom), V->SontGyropharesAllumes());
			V->DefinirFeux(true, false);
			const UDVKEmergencyLightsComponent* Feux = V->GetEmergencyLightsComponent();
			TestTrue(*FString::Printf(TEXT("TC1 : %s, gyrophares allumés (plugin)"), *C.Nom), Feux && Feux->AreLightsOn() && V->SontGyropharesAllumes());
			TestTrue(*FString::Printf(TEXT("TC1 : %s, optiques de police présentes"), *C.Nom), V->NbOptiques() > 0);
			V->DefinirFeux(false, false);
			TestFalse(*FString::Printf(TEXT("TC1 : %s, feux éteints"), *C.Nom), Feux && Feux->AreLightsOn());
		}
	}
	TestTrue(*FString::Printf(TEXT("TC1 : au moins 15 voitures sur 20 ont leurs phares et feux pilotés (%d)"), AvecLumieres), AvecLumieres >= 15);
	Voiture->Destroy();
	TestEqual(TEXT("Vingt livrées contrôlées"), AvecLivree, 20);
	return true;
}

// ---------------------------------------------------------------- les voitures rares (E19)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1RaresTest, "HotPoint.TC1.Rares", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1RaresTest::RunTest(const FString& Parameters)
{
	HotPointHabillage::Recharger();
	const TMap<FName, FHotPointCarrosserie> Rares = HotPointTC1::Voitures(true);
	TestEqual(TEXT("TC1 : 30 voitures rares (Data/CarrosseriesRares.csv ; la Saccade passée dans la rue le 06/12)"), Rares.Num(), 30);
	UWorld* Monde = FAutomationEditorCommonUtils::CreateNewMap();
	if (!TestNotNull(TEXT("Nouvelle carte de test"), Monde))
	{
		return false;
	}
	FActorSpawnParameters Param;
	Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AHotPointVoiture* Voiture = Monde->SpawnActor<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(FVector(0.f, 0.f, 100.f)), Param);
	if (!TestNotNull(TEXT("Voiture posée"), Voiture))
	{
		return false;
	}
	Voiture->TypeVoiture = TEXT("CIVILE_SPORT");
	TSet<FString> Noms;
	for (const TPair<FName, FHotPointCarrosserie>& Paire : Rares)
	{
		const FHotPointCarrosserie& C = Paire.Value;
		TestFalse(*FString::Printf(TEXT("TC1 : rare %s, nom inventé sans marque réelle"), *C.Nom), C.Nom.IsEmpty() || HotPointTC1::NomReel(C.Nom));
		TestFalse(*FString::Printf(TEXT("TC1 : rare %s, nom unique"), *C.Nom), Noms.Contains(C.Nom));
		Noms.Add(C.Nom);
		const TArray<FHotPointPeinture> Peintures = HotPointHabillage::Peintures(C.Nom);
		TestTrue(*FString::Printf(TEXT("TC1 : rare %s, au moins 2 peintures (%d)"), *C.Nom, Peintures.Num()), Peintures.Num() >= 2);
		for (const FHotPointPeinture& P : Peintures)
		{
			TestFalse(*FString::Printf(TEXT("TC1 : rare %s, « %s » n'est ni bleue ni orange vif"), *C.Nom, *P.Nom), HotPointHabillage::CouleurInterditeHorsPolice(P.Couleur.ToFColorSRGB()));
		}
		if (!TestTrue(*FString::Printf(TEXT("TC1 : la voiture devient la rare %s (%s, réglages du plugin)"), *C.Nom, *Paire.Key.ToString()), Voiture->ChoisirVoiture(Paire.Key.ToString())))
		{
			continue;
		}
		const UHotPointVisuel3D* V = Voiture->GetVisuel3D();
		if (!TestNotNull(*FString::Printf(TEXT("TC1 : rare %s, voiture détaillée montée"), *C.Nom), V))
		{
			continue;
		}
		TestEqual(*FString::Printf(TEXT("TC1 : rare %s, carrosserie en service"), *C.Nom), Voiture->GetNomCarrosserie(), C.Nom);
		// une rare peut être un modèle d'un seul tenant (Embrun Pépin : caisse, vitres, pare-chocs, 4 roues) : caisse et 4 roues au moins
		TestTrue(*FString::Printf(TEXT("TC1 : rare %s, au moins 5 morceaux visibles, caisse et 4 roues (%d)"), *C.Nom, V->NbMorceauxVisibles()), V->NbMorceauxVisibles() >= 5);
		TestFalse(*FString::Printf(TEXT("TC1 : rare %s, pas de version préparée"), *C.Nom), Voiture->DefinirHabillage(0, true));
		const uint8 N = static_cast<uint8>(FMath::Max(0, Peintures.Num() - 1));
		TestTrue(*FString::Printf(TEXT("TC1 : rare %s, peinture n° %d posée"), *C.Nom, N),
			Voiture->DefinirHabillage(N, false) && Peintures.IsValidIndex(N) && HotPointTC1::CouleurPosee(V).Equals(Peintures[N].Couleur, 1e-3f));
		const FDVKVisualNode* RoueAvg = V->GetEnsemble()->Nodes.FindByPredicate([](const FDVKVisualNode& Noeud) { return Noeud.Name == TEXT("ROUE_AVG"); });
		TestTrue(*FString::Printf(TEXT("TC1 : rare %s, roue avant gauche devant et à gauche"), *C.Nom),
			RoueAvg && RoueAvg->PivotCm.X > 50.0 && RoueAvg->PivotCm.Y < -40.0 && RoueAvg->PivotCm.Z > 20.0 && RoueAvg->PivotCm.Z < 50.0);
	}
	Voiture->Destroy();
	return true;
}

// ---------------------------------------------------------------- les voitures légères (E5, E6) et le scooter de décor (E20)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1LegeresTest, "HotPoint.TC1.Legeres", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1LegeresTest::RunTest(const FString& Parameters)
{
	FString Texte;
	const FString Chemin = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data") / TEXT("CarrosseriesLegeres.csv"));
	TArray<FString> Lignes;
	if (!TestTrue(TEXT("TC1 : Data/CarrosseriesLegeres.csv se lit"), FFileHelper::LoadFileToString(Texte, *Chemin) && Texte.ParseIntoArrayLines(Lignes) > 1))
	{
		return false;
	}
	TArray<FString> Entete;
	Lignes[0].ParseIntoArray(Entete, TEXT(","), false);
	FHotPointCircDonnees Circulation;
	FString Erreur;
	if (!TestTrue(TEXT("Palettes de la circulation"), Circulation.Charger(FPaths::ProjectDir() / TEXT("Data"), Erreur)))
	{
		AddError(Erreur);
		return false;
	}
	TestTrue(TEXT("Les couleurs restent encodables dans un octet"), Circulation.Teintes.Num() < 256);
	TSet<FString> Usines;
	int32 Legeres = 0, Scooters = 0;
	TSet<FString> Places, Noms;
	for (int32 I = 1; I < Lignes.Num(); ++I)
	{
		TArray<FString> V;
		Lignes[I].ParseIntoArray(V, TEXT(","), false);
		if (!TestEqual(*FString::Printf(TEXT("TC1 : légères, ligne %d complète"), I + 1), V.Num(), Entete.Num()))
		{
			continue;
		}
		auto Val = [&V, &Entete](const TCHAR* Col) { const int32 C = Entete.IndexOfByKey(FString(Col)); return V.IsValidIndex(C) ? V[C] : FString(); };
		auto Cm = [&Val](const TCHAR* Col) { return FCString::Atod(*Val(Col)) * 100.0; };
		const FString Nom = Val(TEXT("nom"));
		const bool bScooter = Val(TEXT("categorie")) == TEXT("scooter");
		Legeres += bScooter ? 0 : 1;
		Scooters += bScooter ? 1 : 0;
		TestFalse(*FString::Printf(TEXT("TC1 : légère %s, nom inventé et unique"), *Nom), Nom.IsEmpty() || HotPointTC1::NomReel(Nom) || Noms.Contains(Nom));
		Noms.Add(Nom);
		if (!bScooter)
		{
			const FString Place = Val(TEXT("type_garee"));
			TestTrue(*FString::Printf(TEXT("TC1 : légère %s, place de voiture garée %s nouvelle"), *Nom, *Place), !Place.IsEmpty() && !Places.Contains(Place));
			Places.Add(Place);
			const auto* Auto = Circulation.Modeles.FindByPredicate([&](const auto& M) { return M.Nom == FName(*Place); });
			const FString Palette = Val(TEXT("teintes"));
			TestTrue(Nom + TEXT(" : même gamme en circulation"), Auto && Auto->Teintes == Palette);
			TArray<FString> Codes;
			Palette.ParseIntoArray(Codes, TEXT("|"));
			TestEqual(Nom + TEXT(" : six teintes"), Codes.Num(), 6);
			const FString Usine = Val(TEXT("usine_srgb"));
			TestTrue(Nom + TEXT(" : laque propre au modèle"), !Usines.Contains(Usine) && Codes.Num() &&
				Codes[0] == TEXT("LAQUE_") + Usine.Mid(1));
			Usines.Add(Usine);
			for (const FString& Code : Codes)
			{
				const auto* Peinture = Circulation.Teintes.FindByPredicate([&](const auto& T) { return T.Nom == FName(*Code); });
				const FColor Attendu = FColor::FromHex(Code.Right(6));
				TestTrue(Nom + TEXT(" : ") + Code, Peinture && Peinture->Couleur.ToFColorSRGB() == Attendu &&
					!HotPointHabillage::CouleurInterditeHorsPolice(Attendu));
			}
		}
		UStaticMesh* Caisse = Cast<UStaticMesh>(FSoftObjectPath(Val(TEXT("modele"))).TryLoad());
		if (!TestNotNull(*FString::Printf(TEXT("TC1 : légère %s, caisse d'un seul tenant importée (%s)"), *Nom, *Val(TEXT("modele"))), Caisse))
		{
			continue;
		}
		const FBox B = Caisse->GetBoundingBox();
		const FVector T = B.GetSize();
		AddInfo(FString::Printf(TEXT("%s : caisse %.0f x %.0f x %.0f cm (tableau %.0f x %.0f x %.0f), %d niveaux de détail"), *Nom, T.X, T.Y, B.Max.Z,
			Cm(TEXT("longueur_m")), Cm(TEXT("largeur_m")), Cm(TEXT("hauteur_m")), Caisse->GetNumSourceModels()));
		TestTrue(*FString::Printf(TEXT("TC1 : légère %s, longueur, largeur et hauteur du tableau (à 2 cm près)"), *Nom),
			FMath::Abs(T.X - Cm(TEXT("longueur_m"))) < 2.0 && FMath::Abs(T.Y - Cm(TEXT("largeur_m"))) < 2.0 && FMath::Abs(B.Max.Z - Cm(TEXT("hauteur_m"))) < 2.0);
		TestTrue(*FString::Printf(TEXT("TC1 : légère %s, avant vers +X (plus longue que large), centrée en Y"), *Nom), T.X > T.Y && FMath::Abs(B.GetCenter().Y) < 0.1 * T.Y);
		TestFalse(*FString::Printf(TEXT("TC1 : légère %s, sans Nanite (vitres translucides)"), *Nom), Caisse->IsNaniteEnabled());
		TestTrue(*FString::Printf(TEXT("TC1 : légère %s, 4 niveaux de détail"), *Nom), Caisse->GetNumSourceModels() >= 4);
		if (bScooter)
		{
			continue;
		}
		int32 Peinture = 0, Feux = 0;
		for (const FStaticMaterial& M : Caisse->GetStaticMaterials())
		{
			const UMaterial* Base = M.MaterialInterface ? M.MaterialInterface->GetBaseMaterial() : nullptr;
			Peinture += Base && Base->GetName() == TEXT("M_CirculationCaisse") ? 1 : 0;
			Feux += Base && Base->GetName() == TEXT("M_CirculationFeux") ? 1 : 0;
		}
		TestTrue(*FString::Printf(TEXT("TC1 : légère %s, carrosserie en M_CirculationCaisse (teinte 0-2, saleté 3)"), *Nom), Peinture > 0);
		if (Feux == 0)
		{
			AddWarning(FString::Printf(TEXT("TC1 : légère %s, aucun feu en M_CirculationFeux (stop 4, clignotants 5-6, phares 7)"), *Nom));
		}
		UStaticMesh* Roue = Cast<UStaticMesh>(FSoftObjectPath(Val(TEXT("roue_modele"))).TryLoad());
		if (!TestNotNull(*FString::Printf(TEXT("TC1 : légère %s, roue importée"), *Nom), Roue))
		{
			continue;
		}
		const FBox R = Roue->GetBoundingBox();
		TestTrue(*FString::Printf(TEXT("TC1 : légère %s, roue d'axe Y, centrée sur son pivot (à 2 cm près), du rayon du tableau (à 3 cm près)"), *Nom),
			R.GetSize().Y < R.GetSize().X && R.GetCenter().Size() < 2.0 && FMath::Abs(0.5 * R.GetSize().Z - Cm(TEXT("rayon_roue_m"))) < 3.0);
		TestFalse(*FString::Printf(TEXT("TC1 : légère %s, roue sans Nanite, 4 niveaux de détail"), *Nom), Roue->IsNaniteEnabled() || Roue->GetNumSourceModels() < 4);
	}
	TestEqual(TEXT("TC1 : 13 voitures légères (dont la Saccade, ancienne rare, 06/12)"), Legeres, 13);
	TestEqual(TEXT("TC1 : 13 places de voitures garées (CITADINE 1 à 5, BERLINE et BREAK 1 à 4)"), Places.Num(), 13);
	TestEqual(TEXT("TC1 : 1 scooter de décor"), Scooters, 1);
	return true;
}

// ---------------------------------------------------------------- en réseau

namespace HotPointTC1
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");

	static TArray<UWorld*> MondesPIE(ENetMode Mode)
	{
		TArray<UWorld*> Mondes;
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType == EWorldType::PIE && W && W->GetNetMode() == Mode)
			{
				Mondes.Add(W);
			}
		}
		return Mondes;
	}

	/** La copie, dans ce monde, de la voiture de ce nom de paquet */
	static AHotPointVoiture* Copie(UWorld* W, const FString& NomVoiture)
	{
		for (TActorIterator<AHotPointVoiture> It(W); W && It; ++It)
		{
			if (It->GetNomVoiture() == NomVoiture)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** La copie montre-t-elle cet habillage (voiture détaillée, couleur, version, feux) ? Sinon Ecart dit quoi */
	static bool Montre(const AHotPointVoiture* V, const FString& Nom, const FHotPointHabillageVoiture& H, FString& Ecart)
	{
		const UHotPointVisuel3D* Vis = V ? V->GetVisuel3D() : nullptr;
		if (!Vis)
		{
			Ecart = TEXT("pas de voiture détaillée");
			return false;
		}
		const TArray<FHotPointPeinture> P = HotPointHabillage::Peintures(Nom);
		const FLinearColor Voulue = P.IsValidIndex(H.Couleur) ? P[H.Couleur].Couleur : FLinearColor::Transparent;
		if (V->GetNomCarrosserie() != Nom || V->GetHabillage() != H || !CouleurPosee(Vis).Equals(Voulue, 1e-3f)
			|| Vis->EstVersionPreparee() != H.EstPreparee())
		{
			Ecart = FString::Printf(TEXT("%s : carrosserie %s, couleur %d (voulue %d), état %d (voulu %d), version %d"), *V->GetName(), *V->GetNomCarrosserie(),
				V->GetHabillage().Couleur, H.Couleur, V->GetHabillage().Etat, H.Etat, Vis->EstVersionPreparee() ? 1 : 0);
			return false;
		}
		return true;
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTC1TempsReel);
bool FHotPointTC1TempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(60);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTC1RemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTC1RemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

/** Le scénario à 3 joueurs (hôte + 2 invités) */
class FHotPointTC1Reseau : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1Reseau(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		const double Maintenant = FPlatformTime::Seconds();
		if (Maintenant - DebutPhase > (Phase == EPhase::Attente ? 120.0 : 30.0) && Phase != EPhase::Fin)
		{
			Test->AddError(FString::Printf(TEXT("Délai dépassé à la phase %d : %s"), static_cast<int32>(Phase), *DernierEcart));
			return true;
		}
		switch (Phase)
		{
		case EPhase::Attente: return Preparer(Maintenant);
		case EPhase::VuPartout: return AttendreVu(Maintenant);
		case EPhase::Tricheur: return Tricher(Maintenant);
		case EPhase::Tardive: return Arrivee(Maintenant);
		default: return true;
		}
	}

private:
	enum class EPhase : uint8 { Attente, VuPartout, Tricheur, Tardive, Fin };

	static constexpr const TCHAR* LignePolice = TEXT("car_048");   // Kestrane Vigie, patrouille (portes blanches, rampe)
	static constexpr const TCHAR* LigneBandit = TEXT("car_046");   // Volute Boucle (pièces de la planche B)
	static constexpr const TCHAR* LigneTardive = TEXT("car_017");  // Volute Rebond

	void Passer(EPhase P, double Maintenant)
	{
		Phase = P;
		DebutPhase = Maintenant;
		bEnvoye = false;
	}

	AHotPointVoiture* Poser(UWorld* MH, const TCHAR* Ligne, const FName& Type, const FVector& Lieu, bool bRepliquee = true)
	{
		AHotPointVoiture* V = MH->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(Lieu), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (V)
		{
			V->TypeVoiture = Type;
			V->SetReplicates(bRepliquee);
			V->FinishSpawning(FTransform(Lieu));
			V->ChoisirVoiture(Ligne);
		}
		return V;
	}

	/** Les copies des deux invités montrent-elles l'habillage du serveur ? */
	bool VuChezLesInvites(const FString& Ligne, FString& Ecart) const
	{
		UWorld* MH = HotPointTC1::MondesPIE(NM_ListenServer).Num() ? HotPointTC1::MondesPIE(NM_ListenServer)[0] : nullptr;
		const AHotPointVoiture* S = HotPointTC1::Copie(MH, Ligne);
		if (!S)
		{
			Ecart = TEXT("voiture du serveur absente");
			return false;
		}
		bool bTous = HotPointTC1::Montre(S, S->GetNomCarrosserie(), S->GetHabillage(), Ecart);
		for (UWorld* W : HotPointTC1::MondesPIE(NM_Client))
		{
			FString E;
			const AHotPointVoiture* C = HotPointTC1::Copie(W, Ligne);
			if (!C || !HotPointTC1::Montre(C, S->GetNomCarrosserie(), S->GetHabillage(), E))
			{
				Ecart = C ? E : TEXT("copie absente chez un invité");
				bTous = false;
			}
		}
		return bTous;
	}

	bool Preparer(double Maintenant)
	{
		const TArray<UWorld*> Hotes = HotPointTC1::MondesPIE(NM_ListenServer);
		const TArray<UWorld*> Clients = HotPointTC1::MondesPIE(NM_Client);
		if (Hotes.Num() == 0 || Clients.Num() < 2)
		{
			return false;
		}
		UWorld* MH = Hotes[0];
		APlayerController* PCH = MH->GetFirstPlayerController();
		if (!PCH || !PCH->GetPawn() || MH->GetGameState() == nullptr || MH->GetGameState()->PlayerArray.Num() < 3)
		{
			return false;
		}
		const FVector Pied = PCH->GetPawn()->GetActorLocation();
		Police = Poser(MH, LignePolice, TEXT("POLICE"), Pied + FVector(800.0, 0.0, 50.0));
		Bandit = Poser(MH, LigneBandit, TEXT("BANDIT_SPORT"), Pied + FVector(800.0, 600.0, 50.0));
		// la tardive : posée sans réplication, habillée par le serveur, puis répliquée : les invités l'ouvrent alors avec l'état du moment,
		// exactement comme un joueur qui arrive en cours de partie (premier envoi de l'acteur, pas un OnRep d'un changement)
		Tardive = Poser(MH, LigneTardive, TEXT("BANDIT_SPORT"), Pied + FVector(800.0, -600.0, 50.0), false);
		if (!Police.IsValid() || !Bandit.IsValid() || !Tardive.IsValid())
		{
			Test->AddError(TEXT("Voitures du serveur non posées"));
			Phase = EPhase::Fin;
			return true;
		}
		Test->TestTrue(TEXT("Serveur : peinture n° 2 et version préparée de la voiture de bandit"), Bandit->DefinirHabillage(2, true));
		Test->TestTrue(TEXT("Serveur : peinture n° 1 de la tardive"), Tardive->DefinirHabillage(1, false));
		Passer(EPhase::VuPartout, Maintenant);
		return false;
	}

	bool AttendreVu(double Maintenant)
	{
		FString E1, E2;
		if (!VuChezLesInvites(LignePolice, E1) || !VuChezLesInvites(LigneBandit, E2))
		{
			DernierEcart = E1 + TEXT(" ; ") + E2;
			return false;
		}
		Test->AddInfo(TEXT("La voiture de police et la voiture de bandit (peinture 2, préparée) sont les mêmes chez l'hôte et les 2 invités"));
		Test->TestNull(TEXT("La tardive n'est pas encore chez les invités"), HotPointTC1::Copie(HotPointTC1::MondesPIE(NM_Client)[0], LigneTardive));
		Passer(EPhase::Tricheur, Maintenant);
		return false;
	}

	/** L'invité 1 prend la voiture de bandit : il demande une autre peinture et l'autre version, refusées par le serveur */
	bool Tricher(double Maintenant)
	{
		UWorld* MH = HotPointTC1::MondesPIE(NM_ListenServer)[0];
		UWorld* MC = HotPointTC1::MondesPIE(NM_Client)[0];
		AHotPointVoiture* P = Bandit.Get();
		if (!bEnvoye)
		{
			// l'invité 1, côté serveur : son contrôleur prend la voiture de bandit
			APlayerController* PC1 = nullptr;
			const APlayerController* Local = MC->GetFirstPlayerController();
			for (FConstPlayerControllerIterator It = MH->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && Local && Local->PlayerState && It->Get()->PlayerState && It->Get()->PlayerState->GetPlayerId() == Local->PlayerState->GetPlayerId())
				{
					PC1 = It->Get();
				}
			}
			if (!PC1 || !P)
			{
				DernierEcart = TEXT("contrôleur de l'invité introuvable sur le serveur");
				return false;
			}
			PC1Serveur = PC1;
			RefusAvant = P->GetRefusHabillage();
			PC1->Possess(P);
			bEnvoye = true;
			return false;
		}
		AHotPointVoiture* CopieP = HotPointTC1::Copie(MC, LigneBandit);
		if (!bDemande)
		{
			if (!CopieP || !CopieP->IsLocallyControlled())
			{
				DernierEcart = TEXT("l'invité ne conduit pas encore la voiture de bandit");
				return false;
			}
			CopieP->ServeurDemanderHabillage(0, false);
			bDemande = true;
			return false;
		}
		if (P->GetRefusHabillage() < RefusAvant + 1)
		{
			DernierEcart = FString::Printf(TEXT("refus reçus %d"), P->GetRefusHabillage() - RefusAvant);
			return false;
		}
		Test->TestEqual(TEXT("Tricheur : la peinture demandée par le client n'est pas prise (reste n° 2)"), P->GetHabillage().Couleur, (uint8)2);
		Test->TestTrue(TEXT("Tricheur : la version demandée par le client n'est pas prise (reste préparée)"), P->GetHabillage().EstPreparee());
		bDemande = false;
		// la tardive devient répliquée : les invités l'ouvrent avec l'état du moment
		Tardive->SetReplicates(true);
		Passer(EPhase::Tardive, Maintenant);
		return false;
	}

	bool Arrivee(double Maintenant)
	{
		FString E;
		if (!VuChezLesInvites(LigneTardive, E))
		{
			DernierEcart = E;
			return false;
		}
		Test->AddInfo(TEXT("Voiture ouverte après coup chez les invités : peinture n° 1 du serveur, comme chez un joueur arrivé en cours de partie"));
		Phase = EPhase::Fin;
		return true;
	}

	FAutomationTestBase* Test = nullptr;
	EPhase Phase = EPhase::Attente;
	double DebutPhase = FPlatformTime::Seconds();
	bool bEnvoye = false;
	bool bDemande = false;
	int32 RefusAvant = 0;
	FString DernierEcart;
	TWeakObjectPtr<AHotPointVoiture> Police;
	TWeakObjectPtr<AHotPointVoiture> Bandit;
	TWeakObjectPtr<AHotPointVoiture> Tardive;
	TWeakObjectPtr<APlayerController> PC1Serveur;
};

/** Serveur dédié + 1 client : rien de monté sur le serveur, la voiture détaillée chez le client */
class FHotPointTC1Dedie : public IAutomationLatentCommand
{
public:
	explicit FHotPointTC1Dedie(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		if (FPlatformTime::Seconds() - Debut > 120.0)
		{
			Test->AddError(TEXT("Délai dépassé (serveur dédié)"));
			return true;
		}
		const TArray<UWorld*> Serveurs = HotPointTC1::MondesPIE(NM_DedicatedServer);
		const TArray<UWorld*> Clients = HotPointTC1::MondesPIE(NM_Client);
		if (Serveurs.Num() == 0 || Clients.Num() == 0)
		{
			return false;
		}
		UWorld* MS = Serveurs[0];
		if (!Voiture.IsValid())
		{
			const APlayerController* PC = Clients[0]->GetFirstPlayerController();
			if (!PC || !PC->GetPawn())
			{
				return false;
			}
			const FVector Lieu = PC->GetPawn()->GetActorLocation() + FVector(800.0, 0.0, 50.0);
			AHotPointVoiture* V = MS->SpawnActorDeferred<AHotPointVoiture>(AHotPointVoiture::StaticClass(), FTransform(Lieu), nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			V->TypeVoiture = TEXT("POLICE");
			V->FinishSpawning(FTransform(Lieu));
			V->ChoisirVoiture(TEXT("car_039"));
			V->DefinirHabillage(1, false);
			Voiture = V;
			return false;
		}
		// la copie de CETTE voiture (la plus proche de celle du serveur) : une autre car_039 peut exister (voiture de départ du salon, 12/11)
		const AHotPointVoiture* Copie = nullptr;
		for (TActorIterator<AHotPointVoiture> It(Clients[0]); It; ++It)
		{
			if (It->GetNomVoiture() == TEXT("car_039") && (!Copie || FVector::Dist2D(It->GetActorLocation(), Voiture->GetActorLocation())
				< FVector::Dist2D(Copie->GetActorLocation(), Voiture->GetActorLocation())))
			{
				Copie = *It;
			}
		}
		if (!Copie || !Copie->GetVisuel3D() || Copie->GetHabillage().Couleur != 1)
		{
			return false;
		}
		int32 Montees = 0;
		for (TActorIterator<AHotPointVoiture> It(MS); It; ++It)
		{
			Montees += It->GetVisuel3D() ? 1 : 0;
		}
		Test->TestEqual(TEXT("Serveur dédié : aucune voiture détaillée montée (ni maillage, ni texture, ni son)"), Montees, 0);
		Test->TestEqual(TEXT("Serveur dédié : l'habillage y est gardé (peinture n° 1)"), Voiture->GetHabillage().Couleur, (uint8)1);
		Test->TestTrue(TEXT("Client : la voiture détaillée est montée, peinte de la n° 1"), Copie->GetVisuel3D()->GetMeshCount() > 10);
		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	double Debut = FPlatformTime::Seconds();
	TWeakObjectPtr<AHotPointVoiture> Voiture;
};

namespace HotPointTC1
{
	static bool Lancer(FAutomationTestBase* Test, EPlayNetMode Mode, int32 Clients, IAutomationLatentCommand* Scenario)
	{
		HotPointHabillage::Recharger();
		if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			delete Scenario;
			return false;
		}
		UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
		AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
		if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
		{
			delete Scenario;
			return false;
		}
		const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
		ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();
		ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
		Reglages->SetPlayNetMode(Mode);
		Reglages->SetRunUnderOneProcess(true);
		Reglages->SetPlayNumberOfClients(Clients);
		Reglages->bLaunchSeparateServer = false;
		FLevelEditorPlayNetworkEmulationSettings& Emulation = Reglages->NetworkEmulationSettings;
		Emulation.bIsNetworkEmulationEnabled = true;
		Emulation.EmulationTarget = NetworkEmulationTarget::Client;
		Emulation.CurrentProfile = TEXT("Custom");
		Emulation.OutPackets.MinLatency = 50;
		Emulation.OutPackets.MaxLatency = 50;
		Emulation.OutPackets.PacketLossPercentage = 1;
		Emulation.InPackets.MinLatency = 50;
		Emulation.InPackets.MaxLatency = 50;
		Emulation.InPackets.PacketLossPercentage = 1;
		Reglages->AddToRoot();
		FRequestPlaySessionParams Parametres;
		Parametres.EditorPlaySettings = Reglages;
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTC1TempsReel());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
		FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShareable(Scenario));
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		ADD_LATENT_AUTOMATION_COMMAND(FHotPointTC1RemettreMode(ReglagesCarte, ModeAvant));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1ReseauTest, "HotPoint.TC1.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1ReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTC1::Lancer(this, PIE_ListenServer, 3, new FHotPointTC1Reseau(this));
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC1ServeurDedieTest, "HotPoint.TC1.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTC1ServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointTC1::Lancer(this, PIE_Client, 1, new FHotPointTC1Dedie(this));
}

#endif
