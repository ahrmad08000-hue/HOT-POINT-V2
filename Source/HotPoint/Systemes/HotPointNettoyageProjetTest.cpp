// Atelier.NettoyerTexteDuProjet (S18 nettoyage, 12/11, demande du créateur) : même critère que Atelier.NettoyerTexteDuPack (S16, Narrative Pro)
// mais pour les assets de NOTRE projet : l'écran EasyGameUI du menu principal (blocs de texte vidés, jamais repliés) et le Blueprint de
// niveau de deux cartes de démonstration gardées (nœud d'affichage retiré). Le texte lui-même n'est écrit nulle part.
// Originaux gardés dans Saved/Claude/Nettoyage/avant.

#include "CoreMinimal.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "HotPoint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace HotPointNettoyageProjet
{
	static bool EstAdresse(const FString& Texte)
	{
		return Texte.Contains(TEXT(".COM"), ESearchCase::IgnoreCase);
	}

	/** Retire le nœud en raccordant son entrée d'exécution à sa sortie (le fil continue comme si le nœud n'existait pas) */
	static void RetirerEnRaccordant(UEdGraph* Graphe, UEdGraphNode* Noeud)
	{
		static const FName Exec(TEXT("exec"));
		TArray<UEdGraphPin*> Avant;
		TArray<UEdGraphPin*> Apres;
		for (UEdGraphPin* Broche : Noeud->Pins)
		{
			if (!Broche || Broche->PinType.PinCategory != Exec)
			{
				continue;
			}
			(Broche->Direction == EGPD_Input ? Avant : Apres).Append(Broche->LinkedTo);
		}
		Noeud->BreakAllNodeLinks();
		for (UEdGraphPin* Source : Avant)
		{
			for (UEdGraphPin* Cible : Apres)
			{
				// une boucle « attente → affichage → attente » : on ne relie pas un nœud à lui-même (erreur de compilation), la boucle
				// ne servait qu'à l'affichage et s'arrête là
				if (Source && Cible && Source->GetOwningNode() != Cible->GetOwningNode())
				{
					Source->MakeLinkTo(Cible);
				}
			}
		}
		Graphe->RemoveNode(Noeud);
	}

	/** Les nœuds des graphes : renvoie combien ont été retirés */
	static int32 NettoyerGraphes(UBlueprint* Blueprint)
	{
		int32 Retires = 0;
		TArray<UEdGraph*> Graphes;
		Blueprint->GetAllGraphs(Graphes);
		for (UEdGraph* Graphe : Graphes)
		{
			if (!Graphe)
			{
				continue;
			}
			TArray<UEdGraphNode*> ARetirer;
			for (UEdGraphNode* Noeud : Graphe->Nodes)
			{
				if (!Noeud)
				{
					continue;
				}
				if (!Noeud->GetClass()->GetName().StartsWith(TEXT("K2Node_CallFunction")))
				{
					// un autre genre de nœud (texte littéral, mise en forme…) : on vide seulement la valeur par défaut de sa broche
					for (UEdGraphPin* Broche : Noeud->Pins)
					{
						if (Broche && Broche->Direction == EGPD_Input && Broche->LinkedTo.Num() == 0
							&& (EstAdresse(Broche->DefaultValue) || EstAdresse(Broche->DefaultTextValue.ToString())))
						{
							Noeud->Modify();
							Broche->DefaultValue.Reset();
							Broche->DefaultTextValue = FText::GetEmpty();
							++Retires;
						}
					}
					continue;
				}
				for (const UEdGraphPin* Broche : Noeud->Pins)
				{
					if (Broche && Broche->Direction == EGPD_Input && Broche->LinkedTo.Num() == 0
						&& (EstAdresse(Broche->DefaultValue) || EstAdresse(Broche->DefaultTextValue.ToString())))
					{
						ARetirer.Add(Noeud);
						break;
					}
				}
			}
			for (UEdGraphNode* Noeud : ARetirer)
			{
				RetirerEnRaccordant(Graphe, Noeud);
				++Retires;
			}
		}
		return Retires;
	}

	/** Les blocs de texte d'un écran (l'arbre de widgets d'un Blueprint d'écran, lu par réflexion) : renvoie combien ont été vidés */
	static int32 NettoyerEcran(UBlueprint* Blueprint)
	{
		int32 Vides = 0;
		const FObjectProperty* Propriete = CastField<FObjectProperty>(Blueprint->GetClass()->FindPropertyByName(TEXT("WidgetTree")));
		UWidgetTree* Arbre = Propriete ? Cast<UWidgetTree>(Propriete->GetObjectPropertyValue_InContainer(Blueprint)) : nullptr;
		if (!Arbre)
		{
			return 0;
		}
		Arbre->ForEachWidget([&Vides](UWidget* Widget)
		{
			if (!Widget)
			{
				return;
			}
			bool bVide = false;
			if (UTextBlock* Bloc = Cast<UTextBlock>(Widget))
			{
				if (EstAdresse(Bloc->GetText().ToString()))
				{
					Bloc->Modify();
					Bloc->SetText(FText::GetEmpty());
					bVide = true;
				}
			}
			// tout autre texte posé sur un widget de l'écran (libellé d'un bouton du pack, texte riche…) : ses propriétés de texte
			for (TFieldIterator<FProperty> It(Widget->GetClass()); It; ++It)
			{
				if (const FTextProperty* Texte = CastField<FTextProperty>(*It))
				{
					if (EstAdresse(Texte->GetPropertyValue_InContainer(Widget).ToString()))
					{
						Widget->Modify();
						Texte->SetPropertyValue_InContainer(Widget, FText::GetEmpty());
						bVide = true;
					}
				}
				else if (const FStrProperty* Chaine = CastField<FStrProperty>(*It))
				{
					if (EstAdresse(Chaine->GetPropertyValue_InContainer(Widget)))
					{
						Widget->Modify();
						Chaine->SetPropertyValue_InContainer(Widget, FString());
						bVide = true;
					}
				}
			}
			if (bVide)
			{
				UE_LOG(LogHotPoint, Display, TEXT("NETTOYAGE projet : texte vidé sur le widget %s (%s)"), *Widget->GetName(), *Widget->GetClass()->GetName());
				++Vides;
			}
		});
		return Vides;
	}
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilNettoyerTexteDuProjet, "Atelier.NettoyerTexteDuProjet", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilNettoyerTexteDuProjet::RunTest(const FString& Parameters)
{
	using namespace HotPointNettoyageProjet;
	const FString Garde = FPaths::ProjectSavedDir() / TEXT("Claude/Nettoyage/avant");
	IFileManager::Get().MakeDirectory(*Garde, true);
	auto Sauvegarde = [&Garde](const TCHAR* Chemin)
	{
		FString Fichier;
		if (FPackageName::TryConvertLongPackageNameToFilename(Chemin, Fichier, FPackageName::GetAssetPackageExtension()) && !IFileManager::Get().FileExists(*Fichier))
		{
			FPackageName::TryConvertLongPackageNameToFilename(Chemin, Fichier, FPackageName::GetMapPackageExtension());
		}
		const FString Copie = Garde / FPaths::GetCleanFilename(Fichier);
		if (!IFileManager::Get().FileExists(*Copie))
		{
			IFileManager::Get().Copy(*Copie, *Fichier);
		}
	};

	// les cibles : Saved/Claude/Nettoyage/cibles.txt, une par ligne : « E /Game/... » (Blueprint ou écran) ou « C /Game/... » (carte)
	TArray<FString> Lignes;
	FFileHelper::LoadFileToStringArray(Lignes, *(FPaths::ProjectSavedDir() / TEXT("Claude/Nettoyage/cibles.txt")));
	TArray<FString> Ecrans;
	TArray<FString> CartesALire;
	for (const FString& Ligne : Lignes)
	{
		(Ligne.StartsWith(TEXT("C ")) ? CartesALire : Ecrans).Add(Ligne.Mid(2).TrimStartAndEnd());
	}

	for (const FString& EcranChemin : Ecrans)
	{
		const TCHAR* Ecran = *EcranChemin;
		Sauvegarde(Ecran);
		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, Ecran);
		if (TestNotNull(TEXT("écran chargé"), Blueprint))
		{
			const int32 Noeuds = NettoyerGraphes(Blueprint);
			const int32 Textes = NettoyerEcran(Blueprint);
			UE_LOG(LogHotPoint, Display, TEXT("NETTOYAGE projet : écran : %d nœud(s), %d texte(s)"), Noeuds, Textes);
			if (Noeuds + Textes > 0)
			{
				FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
				FKismetEditorUtilities::CompileBlueprint(Blueprint);
				if (TestTrue(TEXT("écran compile après le nettoyage"), Blueprint->Status != BS_Error))
				{
					TestTrue(TEXT("écran enregistré"), UEditorLoadingAndSavingUtils::SavePackages({Blueprint->GetOutermost()}, false));
				}
			}
		}
	}

	// 2) le Blueprint de niveau de chaque carte gardée
	for (const FString& CarteChemin : CartesALire)
	{
		const TCHAR* Carte = *CarteChemin;
		Sauvegarde(Carte);
		if (!TestTrue(FString::Printf(TEXT("%s chargée"), Carte), FEditorFileUtils::LoadMap(Carte, false, false)))
		{
			continue;
		}
		UWorld* Monde = GEditor->GetEditorWorldContext().World();
		ULevelScriptBlueprint* Niveau = Monde && Monde->PersistentLevel ? Monde->PersistentLevel->GetLevelScriptBlueprint(true) : nullptr;
		if (!TestNotNull(TEXT("Blueprint de niveau"), Niveau))
		{
			continue;
		}
		const int32 Noeuds = NettoyerGraphes(Niveau);
		UE_LOG(LogHotPoint, Display, TEXT("NETTOYAGE projet : %s : %d nœud(s) retiré(s)"), Carte, Noeuds);
		if (Noeuds > 0)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Niveau);
			FKismetEditorUtilities::CompileBlueprint(Niveau);
			if (TestTrue(TEXT("niveau compile après le nettoyage"), Niveau->Status != BS_Error))
			{
				TestTrue(TEXT("carte enregistrée"), UEditorLoadingAndSavingUtils::SavePackages({Monde->GetOutermost()}, false));
			}
		}
	}
	return true;
}

#endif
