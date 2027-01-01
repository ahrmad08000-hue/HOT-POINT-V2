#include "Mecaniques/HotPointAnnonce.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Animation/AnimSequence.h"
#include "PNJ/HotPointPnjTables.h"
#include "Ville/Commerces/HotPointVilleTables.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointT119Temps, "HotPoint.T119.Annonces",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointT119Temps::RunTest(const FString& Parameters)
{
	TSet<FString> Paires, Ressources;
	for (const TCHAR* Nom : {TEXT("PLAQUAGE"), TEXT("MATRAQUE"), TEXT("TASER"), TEXT("CHIEN"), TEXT("TIR_IA"),
		 TEXT("GRENADE"), TEXT("BELIER"), TEXT("ENTREE_FORCE"), TEXT("BOUCLIER"), TEXT("MELEE"), TEXT("SPRAY_POIVRE")})
	{
		const auto* L = UHotPointAnnonceAttaque::Regle(Nom);
		if (!TestNotNull(Nom, L)) return false;
		const FString Paire = L->Pose + TEXT("/") + L->Son;
		TestTrue(Nom, !L->Pose.IsEmpty() && !L->Son.IsEmpty() && !Paires.Contains(Paire));
		Paires.Add(Paire);
		const bool bReserve = FCString::Strcmp(Nom, TEXT("CHIEN")) == 0 || FCString::Strcmp(Nom, TEXT("BELIER")) == 0
			|| FCString::Strcmp(Nom, TEXT("ENTREE_FORCE")) == 0 || FCString::Strcmp(Nom, TEXT("BOUCLIER")) == 0;
		if (!bReserve)
		{
			const FString Assets = L->Animation + TEXT("|") + L->Bruit;
			TestFalse(Nom, Ressources.Contains(Assets));
			Ressources.Add(Assets);
			for (const FString& Source : {L->Animation, L->Bruit})
			{
				TestTrue(Nom, !Source.IsEmpty() && FPackageName::DoesPackageExist(Source));
			}
			TestTrue(Nom, L->Volume > 0.f && L->Hauteur > 0.f);
			for (const FString& P : {L->Animation, L->Animation + TEXT("_FP")})
			{
				const FString Objet = P + TEXT(".") + FPaths::GetCleanFilename(P);
				const auto* Sequence = LoadObject<UAnimSequence>(nullptr, *Objet);
				if (!TestNotNull(P, Sequence)) return false;
				TestFalse(P + TEXT(" ne déplace pas le joueur"), Sequence->HasRootMotion());
				TestTrue(P + TEXT(" inclut la récupération"), FMath::IsNearlyEqual(Sequence->GetPlayLength(),
					(L->PreparationMs + L->FrappeMs + L->ReposMs) / 1000.f));
			}
		}
		using Phase = EHotPointPhaseAttaque;
		TestTrue(Nom, L->Phase(0)==Phase::Preparation && L->Phase(599)==Phase::Preparation
			&& L->Phase(600)==Phase::Frappe && L->Phase(699)==Phase::Frappe
			&& L->Phase(700)==Phase::Repos && L->Phase(1499)==Phase::Repos && L->Phase(1500)==Phase::Libre);
	}
	const auto* Coup = UHotPointAnnonceAttaque::Regle(TEXT("MELEE"));
	const auto* Civils = HotPointPnjTables::Groupe(TEXT("RIPOSTE_FRAPPE"));
	if (!TestNotNull(TEXT("Riposte civile"), Civils)) return false;
	TestTrue(TEXT("Riposte civile calée sur le contact"), FMath::IsNearlyEqual(
		HotPointPnjTables::Foule().riposte_frappe_instant_s, Coup->PreparationMs / 1000.f));
	TestFalse(TEXT("Geste civil présent"), Civils->Debut.IsEmpty());
	for (const auto& G : Civils->Debut)
		TestTrue(TEXT("Le civil riposte avec la mêlée Blender"), G.Chemin == Coup->Animation && G.Cadence == 1.f);
	FHotPointLigneGesteEmploye Employe;
	TestTrue(TEXT("Employé et vigile utilisent la mêlée Blender"),
		HotPointVilleTables::TrouverGeste(TEXT("DEFAUT_FRAPPE"), Employe) && Employe.animations == Coup->Animation && Employe.vitesse == 1.f);
	TestNull(TEXT("Tir de joueur immédiat"), UHotPointAnnonceAttaque::Regle(TEXT("TIR_JOUEUR")));
	return true;
}
#endif
