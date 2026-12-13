// Atelier.NettoyerTexteDuPack (S16, demande du créateur du 12/11) : des Blueprints du pack Narrative Pro affichent en boucle un texte
// d'adresse internet (un nœud « Print String » dans le pion joueur : à l'écran et dans le journal ; un bloc de texte dans le HUD, l'écran
// de chargement et les menus). Le créateur veut que ce texte n'apparaisse nulle part. Cet outil d'atelier, à lancer une fois après
// l'installation du plugin (fiche TASKS/TS16-systemes-complets.md §8), nettoie NOTRE copie installée (Plugins/NarrativePro/Content,
// hors Git ; le pack d'origine n'est pas touché) :
//   - dans les graphes : tout nœud d'appel de fonction dont une broche de texte par défaut finit comme une adresse internet est retiré,
//     son fil d'exécution raccordé par-dessus (rien d'autre ne change) ;
//   - dans les écrans : tout bloc de texte qui contient une telle adresse est vidé et replié.
// Le critère est générique (« .COM », sans tenir compte de la casse) : le texte lui-même n'est écrit nulle part, ni ici ni au journal.
// Les originaux sont gardés dans Saved/Claude/S16/avant/texte.

#include "CoreMinimal.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Misc/AutomationTest.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HotPoint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace HotPointNettoyagePack
{
	/** Les Blueprints du pack qui portent ce texte (relevé du 12/11 dans les fichiers ; les chemins ne le contiennent pas) */
	static const TCHAR* Blueprints[] = {
		TEXT("/NarrativePro/Pro/Core/Character/BP/BP_NarrativePlayerCharacter"),
		TEXT("/NarrativePro/Pro/Core/Character/BP/BP_NarrativePlayer_GASP"),
		TEXT("/NarrativePro/Pro/Core/UI/Menus/GameHUD/WBP_DefaultGameplayHUD"),
		TEXT("/NarrativePro/Pro/Core/UI/Menus/Loading/W_NarrativeMenu_Loading"),
		TEXT("/NarrativePro/Pro/Core/UI/Menus/MainMenu/W_NarrativeMenu_MainMenu"),
		TEXT("/NarrativePro/Pro/Core/UI/Menus/MainMenu/W_NarrativeMenu_MPMainMenu"),
	};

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
				Widget->SetVisibility(ESlateVisibility::Collapsed);
				++Vides;
			}
		});
		return Vides;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointOutilNettoyerTexteDuPack, "Atelier.NettoyerTexteDuPack", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointOutilNettoyerTexteDuPack::RunTest(const FString& Parameters)
{
	using namespace HotPointNettoyagePack;
	const FString Garde = FPaths::ProjectSavedDir() / TEXT("Claude/S16/avant/texte");
	IFileManager::Get().MakeDirectory(*Garde, true);
	int32 TotalNoeuds = 0;
	int32 TotalTextes = 0;
	TArray<UPackage*> Paquets;
	for (const TCHAR* Chemin : Blueprints)
	{
		UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, Chemin);
		if (!TestNotNull(FString::Printf(TEXT("%s chargé"), Chemin), Blueprint))
		{
			continue;
		}
		// l'original, gardé une fois
		FString Fichier;
		if (FPackageName::TryConvertLongPackageNameToFilename(Chemin, Fichier, FPackageName::GetAssetPackageExtension()))
		{
			const FString Copie = Garde / FPaths::GetCleanFilename(Fichier);
			if (!IFileManager::Get().FileExists(*Copie))
			{
				IFileManager::Get().Copy(*Copie, *Fichier);
			}
		}
		const int32 Noeuds = NettoyerGraphes(Blueprint);
		const int32 Textes = NettoyerEcran(Blueprint);
		UE_LOG(LogHotPoint, Display, TEXT("S16 NETTOYAGE : %s : %d nœud(s) d'affichage retiré(s), %d bloc(s) de texte vidé(s)"), Chemin, Noeuds, Textes);
		if (Noeuds + Textes > 0)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			// un Blueprint qui ne compile plus n'est jamais enregistré : le fichier du disque reste celui d'avant
			if (TestTrue(FString::Printf(TEXT("%s compile après le nettoyage"), Chemin), Blueprint->Status != BS_Error))
			{
				Paquets.Add(Blueprint->GetOutermost());
			}
		}
		TotalNoeuds += Noeuds;
		TotalTextes += Textes;
	}
	if (Paquets.Num() > 0)
	{
		TestTrue(TEXT("Blueprints nettoyés enregistrés"), UEditorLoadingAndSavingUtils::SavePackages(Paquets, false));
	}
	UE_LOG(LogHotPoint, Display, TEXT("S16 NETTOYAGE : fini, %d nœud(s) et %d bloc(s) de texte sur %d Blueprint(s)"), TotalNoeuds, TotalTextes, Paquets.Num());
	return true;
}

#endif
