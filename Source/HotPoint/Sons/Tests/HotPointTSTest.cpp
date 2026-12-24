// Essais des sons d'interaction (S7, fiche TASKS/TS-sons-interaction.md, étape 9 du cycle complet).
//   Atelier.CreerTablesSons : crée et remplit /Game/Donnees/DT_SonsInteraction et DT_SonsInteraction_Mesures d'après Data/
//   HotPoint.TS.Table        : notre table : chaque entrée du catalogue du pack rangée, variantes et volumes préparés, replis,
//                              lignes muettes, suites ; choix de Distributeurs.csv repris tels quels ; tables livrées identiques aux CSV
//                              (les sons du créateur ne sont ni chargés ni vérifiés : règle du 11/11, 16 h)
//   HotPoint.TS.Solo         : partie à un joueur : première vue muette, portes, portée, variantes sans répétition, état minuté
//                              (répétition, fin, suites dans l'ordre et avec leurs retards), coupure sans fin, fouille réelle
//   HotPoint.TS.Reseau       : hôte + invité (50 ms par sens, 1 % de pertes) : porte, crochetage (entendu par le bandit seul),
//                              forçage (entendu par tous à portée), sons d'événement envoyés aux seuls joueurs à portée
//   HotPoint.TS.ServeurDedie : les mêmes avec un serveur dédié : le serveur ne joue rien, l'invité entend tout
//   HotPoint.TS.Tricheur     : l'invité demande un son pour les autres, ouvre une porte chez lui, force de trop loin : rien
//   HotPoint.TS.Arrivee      : l'invité arrive pendant un forçage : il l'entend pour le temps qui reste, jamais un son passé
//   HotPoint.TS.Charge14     : 14 personnages : 10 joueurs en réseau (hôte + 9 invités, le maximum d'une partie d'essai dans
//                              l'éditeur, Editor/UnrealEd/Classes/Settings/LevelEditorPlaySettings.h l.393) + 4 posés ; 60 cibles,
//                              60 changements par seconde : coût par image, envois seulement aux joueurs à portée, coût d'un envoi
//                              ramené à 14 joueurs
// Carte /Game/Maps/L_Quartier_Proto avec le mode de jeu de la partie (remis après, sans enregistrer), comme T06a (banc recopié de
// Crime/Lieux/Tests/HotPointT06aReseauTest.cpp l.64-547).

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/HotPointDemarrerPIE.h"
#include "AssetToolsModule.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Factories/DataTableFactory.h"
#include "FileHelpers.h"
#include "IAssetTools.h"
#include "PlayInEditorDataTypes.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"
#include "HotPoint.h"
#include "Core/HotPointEtatJoueur.h"
#include "Crime/Lieux/HotPointLieu.h"
#include "Crime/Lieux/HotPointLieux.h"
#include "Crime/Lieux/HotPointObjectif.h"
#include "Data/HotPointTableCsv.h"
#include "Data/HotPointTableJoueur.h"
#include "Player/HotPointJeuGameMode.h"
#include "Player/HotPointPersonnage.h"
#include "Player/HotPointPorte.h"
#include "Police/HotPointPolice.h"
#include "Sons/HotPointEcouteurSons.h"
#include "Sons/HotPointLignesSons.h"
#include "Sons/HotPointSonsCibleEssai.h"
#include "Sons/HotPointSonsInteraction.h"
#include "Sons/HotPointTablesSons.h"

namespace HotPointTS
{
	static const TCHAR* Carte = TEXT("/Game/Maps/L_Quartier_Proto");
	static constexpr int32 ImagesParSeconde = 60;
	static constexpr double DureeMaxEtapeS = 60.0;
	/** Le temps qu'un changement arrive chez l'invité (50 ms par sens, pertes, lecture des états à 30 par seconde) */
	static constexpr double DelaiReseauS = 1.5;
	/** Coût des sons par image, au pire (lecture des états, attentes, répétitions) [ms] */
	static constexpr double BudgetMsParImage = 0.5;

	static const FName Superette(TEXT("SUPERETTE_QUARTIER"));
	static const FName Caisse(TEXT("CAISSE"));
	static const FName Coffre(TEXT("COFFRE"));

	static void Ecrire(const FString& Texte)
	{
		UE_LOG(LogHotPoint, Display, TEXT("TS sons %s"), *Texte);
	}

	enum class EMode : uint8
	{
		Solo,
		Hote,
		Dedie
	};
}

// ============================================================================================================
// Atelier : les tables livrées
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSAtelierTables, "Atelier.CreerTablesSons", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointTSAtelierTables::RunTest(const FString& Parameters)
{
	struct FTable
	{
		FHotPointTableCsv* Csv;
		UScriptStruct* Structure;
	};
	const FTable Tables[] = {
		{&HotPointTablesSons::Interaction(), HotPointTablesSons::StructureInteraction()},
		{&HotPointTablesSons::Mesures(), HotPointTablesSons::StructureMesures()},
	};
	bool bToutBon = true;
	for (const FTable& T : Tables)
	{
		const FString Chemin = T.Csv->CheminTable();
		const FString NomAsset = FPackageName::ObjectPathToObjectName(Chemin);
		const FString Dossier = FPackageName::GetLongPackagePath(FPackageName::ObjectPathToPackageName(Chemin));
		UDataTable* Table = LoadObject<UDataTable>(nullptr, *Chemin, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Table)
		{
			IAssetTools& Outils = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
			UDataTableFactory* Fabrique = NewObject<UDataTableFactory>();
			Fabrique->Struct = T.Structure;
			Table = Cast<UDataTable>(Outils.CreateAsset(NomAsset, Dossier, UDataTable::StaticClass(), Fabrique));
		}
		if (!TestNotNull(FString::Printf(TEXT("%s existe"), *NomAsset), Table))
		{
			bToutBon = false;
			continue;
		}
		FString Erreur;
		if (!TestTrue(FString::Printf(TEXT("%s remplie d'après %s et enregistrée (%s)"), *NomAsset, *T.Csv->CheminCsv(), *Erreur), T.Csv->MettreAJourTableLivree(Erreur)))
		{
			AddError(Erreur);
			bToutBon = false;
			continue;
		}
		HotPointTS::Ecrire(FString::Printf(TEXT("%s : %d ligne(s)"), *NomAsset, Table->GetRowNames().Num()));
	}
	return bToutBon;
}

// ============================================================================================================
// HotPoint.TS.Table : la bibliothèque contre le pack (sans partie)
// ============================================================================================================

namespace HotPointTS
{
	/** Les noms d'assets d'une colonne de Distributeurs.csv (chemins séparés par « | ») */
	static TSet<FString> NomsDistributeurs(const FString& Colonne)
	{
		TSet<FString> Noms;
		FString Texte;
		if (!FFileHelper::LoadFileToString(Texte, *(FPaths::ProjectDir() / TEXT("Data/Distributeurs.csv"))))
		{
			return Noms;
		}
		TArray<FString> Lignes;
		Texte.ParseIntoArrayLines(Lignes);
		if (Lignes.Num() < 2)
		{
			return Noms;
		}
		TArray<FString> Entete;
		Lignes[0].ParseIntoArray(Entete, TEXT(","), false);
		const int32 Index = Entete.IndexOfByKey(Colonne);
		for (int32 L = 1; L < Lignes.Num() && Index != INDEX_NONE; ++L)
		{
			TArray<FString> Champs;
			Lignes[L].ParseIntoArray(Champs, TEXT(","), false);
			if (Champs.IsValidIndex(Index) && Champs[0] == TEXT("DEFAUT"))
			{
				TArray<FString> Chemins;
				Champs[Index].ParseIntoArray(Chemins, TEXT("|"), true);
				for (const FString& C : Chemins)
				{
					Noms.Add(FPackageName::GetShortName(C));
				}
			}
		}
		return Noms;
	}

	static TSet<FString> NomsLigne(UHotPointSonsInteraction* Sons, const TCHAR* Cle)
	{
		TSet<FString> Noms;
		if (const FHotPointSonPrepare* Ligne = Sons->GetLignes().Find(FName(Cle)))
		{
			for (const FSoftObjectPath& C : Ligne->Chemins)
			{
				Noms.Add(C.GetAssetName());
			}
		}
		return Noms;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSTableTest, "HotPoint.TS.Table", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSTableTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTS;

	// règle du créateur (11/11, 16 h) : ses assets sont fonctionnels, on ne les vérifie pas ; on vérifie notre table
	const UDataTable* Mesures = HotPointTablesSons::Mesures().Charger();
	const UDataTable* Table = HotPointTablesSons::Interaction().Charger();
	if (!TestNotNull(TEXT("Catalogue du pack lu (Data/SonsInteraction_Mesures.csv)"), Mesures) || !TestNotNull(TEXT("Table lue"), Table))
	{
		return false;
	}

	// les tables livrées (jeu cuit) : mêmes lignes que les CSV
	for (FHotPointTableCsv* Csv : {&HotPointTablesSons::Interaction(), &HotPointTablesSons::Mesures()})
	{
		const UDataTable* Livree = LoadObject<UDataTable>(nullptr, Csv->CheminTable(), nullptr, LOAD_NoWarn | LOAD_Quiet);
		const UDataTable* Lue = Csv->Charger();
		if (TestNotNull(FString::Printf(TEXT("Table livrée %s"), Csv->CheminTable()), Livree) && Lue)
		{
			TArray<FName> A = Livree->GetRowNames();
			TArray<FName> B = Lue->GetRowNames();
			A.Sort(FNameLexicalLess());
			B.Sort(FNameLexicalLess());
			TestTrue(FString::Printf(TEXT("%s identique au CSV (%d lignes)"), Csv->CheminTable(), B.Num()), A == B);
		}
	}

	UHotPointSonsInteraction* Sons = NewObject<UHotPointSonsInteraction>();
	const TMap<FName, FHotPointSonPrepare>& Lignes = Sons->GetLignes();
	TestTrue(FString::Printf(TEXT("Lignes prêtes : %d"), Lignes.Num()), Lignes.Num() >= 200);

	// chaque ligne non muette a des variantes et un volume par variante ; toutes les entrées du catalogue sont rangées
	TSet<FSoftObjectPath> Utilises;
	int32 Muettes = 0;
	for (const TPair<FName, FHotPointSonPrepare>& Paire : Lignes)
	{
		const FHotPointSonPrepare& L = Paire.Value;
		if (L.EstMuet())
		{
			++Muettes;
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s : un volume par variante"), *Paire.Key.ToString()), L.Volumes.Num(), L.Chemins.Num());
		for (int32 I = 0; I < L.Chemins.Num(); ++I)
		{
			Utilises.Add(L.Chemins[I]);
			if (L.Volumes[I] <= 0.06f || L.Volumes[I] > 4.0001f)
			{
				AddError(FString::Printf(TEXT("%s : volume %.3f hors de [-24, +12] dB"), *Paire.Key.ToString(), L.Volumes[I]));
			}
		}
		if (!L.Attenuation || !L.Concurrence || L.PorteeCm <= 0.f || L.HauteurMin > L.HauteurMax)
		{
			AddError(FString::Printf(TEXT("%s : espace ou concurrence mal préparés"), *Paire.Key.ToString()));
		}
	}
	TestEqual(TEXT("Toutes les entrées du catalogue du pack sont rangées dans la table (« utiliser tout »)"), Utilises.Num(), Mesures->GetRowMap().Num());
	TestEqual(TEXT("Lignes muettes exprès (rideau de fer, porte de garage, carillon : sons demandés)"), Muettes, 5);

	// replis, lignes muettes, suites
	auto CleDe = [Sons](const TCHAR* Objet, const TCHAR* Action) -> FName
	{
		const FHotPointSonPrepare* L = Sons->Trouver(FName(Objet), FName(Action));
		return L ? L->Cle : NAME_None;
	};
	TestEqual(TEXT("PORTE_AVANT.CROCHETAGE → DEFAUT.CROCHETAGE"), CleDe(TEXT("PORTE_AVANT"), TEXT("CROCHETAGE")), FName(TEXT("DEFAUT.CROCHETAGE")));
	TestEqual(TEXT("PORTE_AVANT.CROCHETAGE_FINI → PORTE.CROCHETAGE_FINI"), CleDe(TEXT("PORTE_AVANT"), TEXT("CROCHETAGE_FINI")), FName(TEXT("PORTE.CROCHETAGE_FINI")));
	TestEqual(TEXT("CAISSE_GUICHET.FORCAGE → CAISSE.FORCAGE"), CleDe(TEXT("CAISSE_GUICHET"), TEXT("FORCAGE")), FName(TEXT("CAISSE.FORCAGE")));
	TestEqual(TEXT("COFFRE_INDIVIDUEL.BUTIN → COFFRE.BUTIN"), CleDe(TEXT("COFFRE_INDIVIDUEL"), TEXT("BUTIN")), FName(TEXT("COFFRE.BUTIN")));
	TestEqual(TEXT("INCONNU.RIEN : aucune ligne"), CleDe(TEXT("INCONNU"), TEXT("RIEN")), FName(NAME_None));
	const FHotPointSonPrepare* Rideau = Sons->Trouver(TEXT("RIDEAU"), TEXT("OUVERTE"));
	TestTrue(TEXT("RIDEAU.OUVERTE : muette exprès (pas de repli)"), Rideau && Rideau->EstMuet());
	TestTrue(TEXT("DEFAUT.CROCHETAGE : bandit seul"), Sons->Trouver(TEXT("CAISSE"), TEXT("CROCHETAGE")) && Sons->Trouver(TEXT("CAISSE"), TEXT("CROCHETAGE"))->bActeurSeul);
	for (const TPair<FName, FHotPointSonPrepare>& Paire : Lignes)
	{
		const FString& Puis = Paire.Value.Puis;
		if (Puis.IsEmpty())
		{
			continue;
		}
		FString Objet;
		FString Action;
		Paire.Key.ToString().Split(TEXT("."), &Objet, &Action);
		if (Puis.StartsWith(TEXT(".")))
		{
			bool bUne = false;
			for (const TPair<FName, FHotPointSonPrepare>& Autre : Lignes)
			{
				bUne |= Autre.Key.ToString().EndsWith(Puis);
			}
			TestTrue(FString::Printf(TEXT("%s : suite %s"), *Paire.Key.ToString(), *Puis), Objet == TEXT("DEFAUT") ? bUne : Sons->Trouver(FName(*Objet), FName(*Puis.Mid(1))) != nullptr);
		}
		else
		{
			FString O2, A2;
			TestTrue(FString::Printf(TEXT("%s : suite %s"), *Paire.Key.ToString(), *Puis), Puis.Split(TEXT("."), &O2, &A2) && Sons->Trouver(FName(*O2), FName(*A2)) != nullptr);
		}
	}

	// aucun enchaînement (`puis`) en boucle : on suit chaque chaîne au plus 8 maillons, comme le jeu
	for (const TPair<FName, FHotPointSonPrepare>& Paire : Lignes)
	{
		FString Objet;
		FString Action;
		Paire.Key.ToString().Split(TEXT("."), &Objet, &Action);
		if (Objet == TEXT("DEFAUT"))
		{
			continue;
		}
		const FHotPointSonPrepare* Maillon = &Paire.Value;
		int32 Longueur = 0;
		while (Maillon && !Maillon->Puis.IsEmpty() && Longueur <= 8)
		{
			FString O2 = Objet;
			FString A2;
			if (Maillon->Puis.StartsWith(TEXT(".")))
			{
				A2 = Maillon->Puis.Mid(1);
			}
			else
			{
				Maillon->Puis.Split(TEXT("."), &O2, &A2);
				Objet = O2;
			}
			Maillon = Sons->Trouver(FName(*O2), FName(*A2));
			++Longueur;
		}
		if (Longueur > 8)
		{
			AddError(FString::Printf(TEXT("%s : enchaînement en boucle"), *Paire.Key.ToString()));
		}
	}

	// les choix de la session distributeurs, repris tels quels (Distributeurs.csv, ligne DEFAUT)
	TestTrue(TEXT("Distributeur : touches"), NomsDistributeurs(TEXT("son_touches")).Difference(NomsLigne(Sons, TEXT("DISTRIBUTEUR.TOUCHE"))).IsEmpty());
	TestTrue(TEXT("Distributeur : bip"), NomsDistributeurs(TEXT("son_bip")).Difference(NomsLigne(Sons, TEXT("DISTRIBUTEUR.BIP"))).IsEmpty());
	TestTrue(TEXT("Distributeur : refus"), NomsDistributeurs(TEXT("son_refus")).Difference(NomsLigne(Sons, TEXT("DISTRIBUTEUR.REFUS"))).IsEmpty());
	TestTrue(TEXT("Distributeur : billets"), NomsDistributeurs(TEXT("son_billets")).Difference(NomsLigne(Sons, TEXT("DISTRIBUTEUR.BILLETS"))).IsEmpty());
	TestTrue(TEXT("Distributeur : forçage (poignée puis marteau)"), NomsDistributeurs(TEXT("son_forcage"))
		.Difference(NomsLigne(Sons, TEXT("DISTRIBUTEUR.FORCAGE")).Union(NomsLigne(Sons, TEXT("DISTRIBUTEUR.FORCAGE_COUP")))).IsEmpty());
	return true;
}

// ============================================================================================================
// Le banc des parties d'essai (solo, hôte + invités, serveur dédié)
// ============================================================================================================

/** Appelle une demande serveur du personnage par son nom, comme la touche E (recopié de HotPointT06aReseauTest.cpp l.73-112) */
static void HotPointTSAppeler(AHotPointPersonnage* Pion, const TCHAR* Fonction, AActor* Cible = nullptr, bool bForcer = false, double Temps = 0.0)
{
	UFunction* Appel = Pion ? Pion->FindFunction(FName(Fonction)) : nullptr;
	if (!Appel)
	{
		return;
	}
	TArray<uint8> Parametres;
	Parametres.SetNumZeroed(Appel->ParmsSize);
	for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		It->InitializeValue_InContainer(Parametres.GetData());
	}
	if (FObjectPropertyBase* ProprieteCible = CastField<FObjectPropertyBase>(Appel->FindPropertyByName(TEXT("Cible"))))
	{
		ProprieteCible->SetObjectPropertyValue_InContainer(Parametres.GetData(), Cible);
	}
	if (FBoolProperty* ProprieteForcer = CastField<FBoolProperty>(Appel->FindPropertyByName(TEXT("bForcer"))))
	{
		ProprieteForcer->SetPropertyValue_InContainer(Parametres.GetData(), bForcer);
	}
	if (FDoubleProperty* ProprieteTemps = CastField<FDoubleProperty>(Appel->FindPropertyByName(TEXT("TempsVue"))))
	{
		ProprieteTemps->SetPropertyValue_InContainer(Parametres.GetData(), Temps);
	}
	Pion->ProcessEvent(Appel, Parametres.GetData());
	for (TFieldIterator<FProperty> It(Appel); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		It->DestroyValue_InContainer(Parametres.GetData());
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTSTempsReel);
bool FHotPointTSTempsReel::Update()
{
	FApp::SetUseFixedTimeStep(false);
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(HotPointTS::ImagesParSeconde);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND(FHotPointTSTempsLibre);
bool FHotPointTSTempsLibre::Update()
{
	if (IConsoleVariable* MaxFps = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		MaxFps->Set(0);
	}
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FHotPointTSRemettreMode, TWeakObjectPtr<AWorldSettings>, ReglagesCarte, TSubclassOf<AGameModeBase>, ModeAvant);
bool FHotPointTSRemettreMode::Update()
{
	if (AWorldSettings* Reglages = ReglagesCarte.Get())
	{
		Reglages->DefaultGameMode = ModeAvant;
	}
	return true;
}

class FHotPointTSBanc
{
public:
	FAutomationTestBase* Test = nullptr;
	HotPointTS::EMode Mode = HotPointTS::EMode::Solo;
	TWeakObjectPtr<UWorld> MondeS;
	/** Les invités : leur monde, leur pion chez le serveur et chez eux (même ordre) */
	TArray<TWeakObjectPtr<UWorld>> MondesC;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> InvitesS;
	TArray<TWeakObjectPtr<AHotPointPersonnage>> InvitesC;
	/** Le joueur du serveur (solo ou hôte ; nul avec un serveur dédié) */
	TWeakObjectPtr<AHotPointPersonnage> Hote;
	FHotPointLigneJoueur Ligne;

	double Maintenant = 0.0;
	double DebutEtape = 0.0;
	double Depuis = 0.0;
	int32 Compte = 0;
	double T0 = 0.0;
	int32 Nombre = 0;
	bool bVu = false;
	TWeakObjectPtr<AHotPointObjectif> ObjS;
	TWeakObjectPtr<AHotPointPorte> PorteS;
	TArray<TWeakObjectPtr<AHotPointSonsCibleEssai>> Cibles;
	TArray<TWeakObjectPtr<AActor>> Poses;
	int32 PasFait = -1;
	double PireEnvoiMs = 0.0;

	UWorld* S() const { return MondeS.Get(); }
	UWorld* C(int32 I = 0) const { return MondesC.IsValidIndex(I) ? MondesC[I].Get() : nullptr; }
	AHotPointPersonnage* IS(int32 I = 0) const { return InvitesS.IsValidIndex(I) ? InvitesS[I].Get() : nullptr; }
	AHotPointPersonnage* IC(int32 I = 0) const { return InvitesC.IsValidIndex(I) ? InvitesC[I].Get() : nullptr; }
	/** Le joueur qui agit dans les essais : l'invité (en réseau) ou le joueur seul */
	AHotPointPersonnage* Joueur() const { return Mode == HotPointTS::EMode::Solo ? Hote.Get() : IS(0); }
	/** Son monde à lui (là où il entend) */
	UWorld* MondeJoueur() const { return Mode == HotPointTS::EMode::Solo ? S() : C(0); }

	static UHotPointSonsInteraction* Sons(UWorld* Monde) { return UHotPointSonsInteraction::Get(Monde); }
	static int32 Joues(UWorld* Monde, const TCHAR* Cle)
	{
		const UHotPointSonsInteraction* So = Sons(Monde);
		return So ? So->CompterJoues(FName(Cle)) : 0;
	}
	/** Le moment du premier son de cette ligne dans le journal (-1 s'il n'y en a pas) */
	static double Premier(UWorld* Monde, const TCHAR* Cle)
	{
		if (const UHotPointSonsInteraction* So = Sons(Monde))
		{
			for (const FHotPointSonJoue& E : So->GetJournal())
			{
				if (E.Cle == FName(Cle) || E.Demande == FName(Cle))
				{
					return E.TempsS;
				}
			}
		}
		return -1.0;
	}
	void ViderJournaux() const
	{
		if (UHotPointSonsInteraction* So = Sons(S()))
		{
			So->ViderJournal();
		}
		for (const TWeakObjectPtr<UWorld>& M : MondesC)
		{
			if (UHotPointSonsInteraction* So = Sons(M.Get()))
			{
				So->ViderJournal();
			}
		}
	}

	void Verifier(bool bVrai, const FString& Quoi) const
	{
		if (bVrai)
		{
			HotPointTS::Ecrire(TEXT("vu : ") + Quoi);
		}
		else
		{
			Test->AddError(Quoi);
		}
	}

	double TempsServeur() const
	{
		const AGameStateBase* Etat = S() ? S()->GetGameState() : nullptr;
		return Etat ? Etat->GetServerWorldTimeSeconds() : 0.0;
	}

	AHotPointLieu* LieuS(FName Nom) const
	{
		if (const UHotPointLieux* L = UHotPointLieux::Get(S()))
		{
			for (AHotPointLieu* Candidat : L->GetLieux())
			{
				if (Candidat && Candidat->GetNomLieu() == Nom)
				{
					return Candidat;
				}
			}
		}
		return nullptr;
	}

	static AHotPointObjectif* PointDe(const AHotPointLieu* L, FName Type)
	{
		if (L)
		{
			for (AHotPointObjectif* Candidat : L->GetObjectifs())
			{
				if (Candidat && Candidat->GetTypeObjectif() == Type)
				{
					return Candidat;
				}
			}
		}
		return nullptr;
	}

	template <typename T>
	T* CopieC(const T* Serveur, int32 I = 0) const
	{
		if (!Serveur || !C(I))
		{
			return nullptr;
		}
		for (TActorIterator<T> It(C(I)); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), Serveur->GetActorLocation()) < 5.0)
			{
				return *It;
			}
		}
		return nullptr;
	}

	void Placer(AHotPointPersonnage* Pion, const FVector& SolCm, const FVector& Regarde) const
	{
		if (!Pion)
		{
			return;
		}
		const FRotator Lacet(0.f, (Regarde - SolCm).GetSafeNormal2D().Rotation().Yaw, 0.f);
		Pion->SetActorLocationAndRotation(SolCm + FVector(0.f, 0.f, Ligne.demi_hauteur_capsule_cm + 5.f), Lacet, false, nullptr, ETeleportType::TeleportPhysics);
		Pion->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	}

	/** Le sol devant un point, du côté du milieu du lieu, à cette distance */
	FVector SolDevant(const AHotPointObjectif* Point, float DistanceCm) const
	{
		const FVector Centre = Point->GetLieu()->GetPose().Repere.GetLocation();
		FVector Sol = Point->GetActorLocation();
		Sol.Z = Centre.Z + 2.f;
		FVector Vers = (Centre - Sol).GetSafeNormal2D();
		if (Vers.IsNearlyZero())
		{
			Vers = -Point->GetActorForwardVector().GetSafeNormal2D();
		}
		return Sol + Vers * DistanceCm;
	}

	void Devant(AHotPointPersonnage* Pion, const AHotPointObjectif* Point, float DistanceCm) const
	{
		if (Pion && Point && Point->GetLieu())
		{
			Placer(Pion, SolDevant(Point, DistanceCm), Point->GetActorLocation());
		}
	}

	void Camp(AHotPointPersonnage* Pion, EHotPointEquipe Equipe) const
	{
		if (AHotPointEtatJoueur* E = AHotPointEtatJoueur::De(Pion))
		{
			E->ServeurDefinirEquipe(Equipe);
			E->ServeurDefinirChaleur(0.f);
			E->ServeurDefinirRecherche(false);
		}
	}

	AHotPointSonsCibleEssai* PoserCible(const FVector& Lieu)
	{
		FActorSpawnParameters Param;
		Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AHotPointSonsCibleEssai* Cible = S()->SpawnActor<AHotPointSonsCibleEssai>(AHotPointSonsCibleEssai::StaticClass(), FTransform(Lieu), Param);
		Cibles.Add(Cible);
		Poses.Add(Cible);
		return Cible;
	}

	/** Une copie chez l'invité I d'une cible du serveur */
	AHotPointSonsCibleEssai* CibleC(const AHotPointSonsCibleEssai* Serveur, int32 I = 0) const
	{
		return CopieC<AHotPointSonsCibleEssai>(Serveur, I);
	}

	void DebutEtapeCommune()
	{
		Compte = 0;
		T0 = Maintenant;
		Nombre = 0;
		bVu = false;
	}
};

struct FHotPointTSEtape
{
	FString Nom;
	TFunction<void(FHotPointTSBanc&)> Debut;
	TFunction<bool(FHotPointTSBanc&)> Boucle;
};

class FHotPointTSCommande : public IAutomationLatentCommand
{
public:
	FHotPointTSCommande(FAutomationTestBase* InTest, HotPointTS::EMode InMode, int32 InClients, TFunction<void(FHotPointTSBanc&, TArray<FHotPointTSEtape>&)> InConstruire)
		: Construire(MoveTemp(InConstruire)), NombreClients(InClients)
	{
		Banc.Test = InTest;
		Banc.Mode = InMode;
	}

	virtual bool Update() override
	{
		Banc.Maintenant = FPlatformTime::Seconds();
		if (!bPrepare)
		{
			if (Banc.Maintenant - DebutReel > 180.0)
			{
				Banc.Test->AddError(TEXT("La partie n'est pas prête après 180 s"));
				return true;
			}
			if (!Trouver())
			{
				return false;
			}
			if (++ImagesAttente < 60)
			{
				return false;
			}
			bPrepare = true;
			if (!HotPointTableJoueur::Trouver(Banc.Ligne) || !UHotPointLieux::Get(Banc.S()))
			{
				Banc.Test->AddError(TEXT("Ligne JOUEUR introuvable ou sous-système des lieux absent sur le serveur"));
				return true;
			}
			Banc.Camp(Banc.Hote.Get(), EHotPointEquipe::Bandit);
			for (const TWeakObjectPtr<AHotPointPersonnage>& P : Banc.InvitesS)
			{
				Banc.Camp(P.Get(), EHotPointEquipe::Bandit);
			}
			if (UHotPointPolice* Central = UHotPointPolice::Get(Banc.S()))
			{
				Central->DefinirPlacesPourTest(0);
			}
			Construire(Banc, Etapes);
		}
		if (!Banc.S() || !Banc.Joueur() || (Banc.Mode != HotPointTS::EMode::Solo && !Banc.C()))
		{
			Banc.Test->AddError(TEXT("Une des parties a disparu"));
			return true;
		}
		if (Index >= Etapes.Num())
		{
			return true;
		}
		FHotPointTSEtape& Etape = Etapes[Index];
		if (!bDebute)
		{
			bDebute = true;
			Banc.DebutEtape = Banc.Maintenant;
			Banc.Depuis = 0.0;
			Banc.DebutEtapeCommune();
			if (Etape.Debut)
			{
				Etape.Debut(Banc);
			}
		}
		Banc.Depuis = Banc.Maintenant - Banc.DebutEtape;
		if (Banc.Depuis > HotPointTS::DureeMaxEtapeS)
		{
			Banc.Test->AddError(FString::Printf(TEXT("Étape « %s » trop longue"), *Etape.Nom));
			return true;
		}
		if (!Etape.Boucle || Etape.Boucle(Banc))
		{
			HotPointTS::Ecrire(FString::Printf(TEXT("étape « %s » finie en %.2f s"), *Etape.Nom, Banc.Depuis));
			++Index;
			bDebute = false;
		}
		return false;
	}

	virtual ~FHotPointTSCommande() override
	{
		for (const TWeakObjectPtr<AActor>& A : Banc.Poses)
		{
			if (AActor* Acteur = A.Get())
			{
				Acteur->Destroy();
			}
		}
	}

private:
	/** Le serveur, les invités et leurs pions (associés par l'identifiant du joueur) */
	bool Trouver()
	{
		Banc.MondesC.Reset();
		for (const FWorldContext& Contexte : GEngine->GetWorldContexts())
		{
			UWorld* W = Contexte.World();
			if (Contexte.WorldType != EWorldType::PIE || !W)
			{
				continue;
			}
			const ENetMode M = W->GetNetMode();
			if (M == NM_ListenServer || M == NM_DedicatedServer || M == NM_Standalone)
			{
				Banc.MondeS = W;
			}
			else if (M == NM_Client)
			{
				Banc.MondesC.Add(W);
			}
		}
		UWorld* MS = Banc.S();
		if (!MS || Banc.MondesC.Num() < NombreClients)
		{
			return false;
		}
		Banc.InvitesS.Reset();
		Banc.InvitesC.Reset();
		TMap<int32, AHotPointPersonnage*> ParIdentifiant;
		for (FConstPlayerControllerIterator It = MS->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			AHotPointPersonnage* Pion = PC ? Cast<AHotPointPersonnage>(PC->GetPawn()) : nullptr;
			if (!Pion || !PC->PlayerState)
			{
				continue;
			}
			if (PC->IsLocalController())
			{
				Banc.Hote = Pion;
			}
			else
			{
				ParIdentifiant.Add(PC->PlayerState->GetPlayerId(), Pion);
			}
		}
		for (const TWeakObjectPtr<UWorld>& M : Banc.MondesC)
		{
			APlayerController* PCC = M.IsValid() ? M->GetFirstPlayerController() : nullptr;
			AHotPointPersonnage* PionC = PCC ? Cast<AHotPointPersonnage>(PCC->GetPawn()) : nullptr;
			AHotPointPersonnage** PionS = (PionC && PCC->PlayerState) ? ParIdentifiant.Find(PCC->PlayerState->GetPlayerId()) : nullptr;
			if (!PionC || !PionS)
			{
				return false;
			}
			Banc.InvitesC.Add(PionC);
			Banc.InvitesS.Add(*PionS);
		}
		return Banc.Mode == HotPointTS::EMode::Dedie || Banc.Hote.IsValid();
	}

	FHotPointTSBanc Banc;
	TFunction<void(FHotPointTSBanc&, TArray<FHotPointTSEtape>&)> Construire;
	TArray<FHotPointTSEtape> Etapes;
	int32 NombreClients = 0;
	int32 Index = 0;
	int32 ImagesAttente = 0;
	bool bPrepare = false;
	bool bDebute = false;
	double DebutReel = FPlatformTime::Seconds();
};

static bool HotPointTSLancer(FAutomationTestBase* Test, HotPointTS::EMode Mode, int32 Invites, TFunction<void(FHotPointTSBanc&, TArray<FHotPointTSEtape>&)> Construire)
{
	if (!Test->TestTrue(FString::Printf(TEXT("Ouverture de la carte %s"), HotPointTS::Carte), FEditorFileUtils::LoadMap(HotPointTS::Carte, false, false)))
	{
		return false;
	}
	// erreur écrite par le serveur MCP de l'éditeur (autre module) quand un client extérieur le sonde : ignorée, sans rapport avec
	// les sons (Misc/AutomationTest.h l.1866 : nombre < 0 = ignoré)
	Test->AddExpectedErrorPlain(TEXT("LogModelContextProtocol: Call to unknown method"), EAutomationExpectedErrorFlags::Contains, -1);
	UWorld* MondeEditeur = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	AWorldSettings* ReglagesCarte = MondeEditeur ? MondeEditeur->GetWorldSettings() : nullptr;
	if (!Test->TestNotNull(TEXT("Réglages de la carte ouverte"), ReglagesCarte))
	{
		return false;
	}
	const TSubclassOf<AGameModeBase> ModeAvant = ReglagesCarte->DefaultGameMode;
	ReglagesCarte->DefaultGameMode = AHotPointJeuGameMode::StaticClass();

	ULevelEditorPlaySettings* Reglages = NewObject<ULevelEditorPlaySettings>();
	Reglages->SetRunUnderOneProcess(true);
	Reglages->bLaunchSeparateServer = false;
	if (Mode == HotPointTS::EMode::Solo)
	{
		Reglages->SetPlayNetMode(PIE_Standalone);
		Reglages->SetPlayNumberOfClients(1);
	}
	else
	{
		// hôte + invités, ou serveur dédié + invités, dans le même programme ; émulation chez les invités : 50 ms par sens, 1 % de pertes
		Reglages->SetPlayNetMode(Mode == HotPointTS::EMode::Dedie ? PIE_Client : PIE_ListenServer);
		Reglages->SetPlayNumberOfClients(Mode == HotPointTS::EMode::Dedie ? Invites : Invites + 1);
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
	}
	Reglages->AddToRoot(); // relâché par FHotPointDemarrerPIE

	FRequestPlaySessionParams Parametres;
	Parametres.EditorPlaySettings = Reglages;

	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSTempsReel());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointDemarrerPIE(Parametres));
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSCommande(Test, Mode, Mode == HotPointTS::EMode::Solo ? 0 : Invites, MoveTemp(Construire)));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSTempsLibre());
	ADD_LATENT_AUTOMATION_COMMAND(FHotPointTSRemettreMode(ReglagesCarte, ModeAvant));
	return true;
}

// ============================================================================================================
// Les étapes
// ============================================================================================================

namespace HotPointTS
{
	/** Tout est là : lieux et points reçus, écouteurs posés et reçus par leur joueur */
	static FHotPointTSEtape Pret()
	{
		return {TEXT("partie prête"), nullptr, [](FHotPointTSBanc& E)
		{
			const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
			if (E.Mode == EMode::Solo)
			{
				E.Verifier(CaisseS != nullptr && FHotPointTSBanc::Sons(E.S()) && FHotPointTSBanc::Sons(E.S())->NombreSuivis() > 0,
					FString::Printf(TEXT("partie seule : caisse posée, %d cible(s) suivie(s)"), FHotPointTSBanc::Sons(E.S()) ? FHotPointTSBanc::Sons(E.S())->NombreSuivis() : 0));
				return true;
			}
			int32 Prets = 0;
			for (int32 I = 0; I < E.MondesC.Num(); ++I)
			{
				int32 Ecouteurs = 0;
				for (TActorIterator<AHotPointEcouteurSons> It(E.C(I)); It; ++It)
				{
					++Ecouteurs;
				}
				Prets += (Ecouteurs == 1) ? 1 : 0;
			}
			if (Prets < E.MondesC.Num() && E.Depuis < 20.0)
			{
				return false;
			}
			int32 EcouteursServeur = 0;
			for (TActorIterator<AHotPointEcouteurSons> It(E.S()); It; ++It)
			{
				++EcouteursServeur;
			}
			E.Verifier(Prets == E.MondesC.Num() && EcouteursServeur == E.MondesC.Num(),
				FString::Printf(TEXT("écouteurs : %d au serveur, chaque invité a le sien et lui seul (%d/%d)"), EcouteursServeur, Prets, E.MondesC.Num()));
			E.Verifier(FHotPointTSBanc::Sons(E.S()) && FHotPointTSBanc::Sons(E.S())->EntendIci() == (E.Mode != EMode::Dedie),
				E.Mode == EMode::Dedie ? TEXT("serveur dédié : aucun son joué ici") : TEXT("hôte : il entend"));
			return true;
		}};
	}

	/** Une porte branchée (AHotPointPorte) : muette à la première vue, puis ouverte et fermée par le serveur ; l'hôte loin n'entend rien */
	static FHotPointTSEtape Porte()
	{
		return {TEXT("porte : première vue muette, ouverture, fermeture, portée"),
			[](FHotPointTSBanc& E)
			{
				const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
				E.Devant(E.Joueur(), CaisseS, 110.f);
				if (E.Mode == EMode::Hote)
				{
					E.Placer(E.Hote.Get(), E.SolDevant(CaisseS, 110.f) + FVector(6000.f, 0.f, 0.f), CaisseS->GetActorLocation());
				}
				const FVector Ici = E.Joueur()->GetActorLocation() + E.Joueur()->GetActorForwardVector() * 300.f - FVector(0.f, 0.f, E.Ligne.demi_hauteur_capsule_cm);
				FActorSpawnParameters Param;
				Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				E.PorteS = E.S()->SpawnActor<AHotPointPorte>(AHotPointPorte::StaticClass(), FTransform(Ici), Param);
				E.Poses.Add(E.PorteS.Get());
			},
			[](FHotPointTSBanc& E)
			{
				AHotPointPorte* P = E.PorteS.Get();
				if (!P)
				{
					E.Test->AddError(TEXT("Porte perdue"));
					return true;
				}
				UWorld* Ecoute = E.MondeJoueur();
				if (E.Compte == 0)
				{
					if (E.Depuis < DelaiReseauS)
					{
						return false;
					}
					E.Verifier(FHotPointTSBanc::Joues(Ecoute, TEXT("PORTE.OUVERTE")) + FHotPointTSBanc::Joues(Ecoute, TEXT("PORTE.FERMEE")) == 0,
						TEXT("la porte arrive fermée : aucun son à la première vue"));
					E.ViderJournaux();
					P->Interagir(E.Joueur());
					E.Compte = 1;
					E.T0 = E.Maintenant;
					return false;
				}
				const TCHAR* Attendu = (E.Compte == 1) ? TEXT("PORTE.OUVERTE") : TEXT("PORTE.FERMEE");
				if (FHotPointTSBanc::Joues(Ecoute, Attendu) == 0)
				{
					if (E.Maintenant - E.T0 > DelaiReseauS)
					{
						E.Test->AddError(FString::Printf(TEXT("%s n'est pas entendue par le joueur à 3 m"), Attendu));
						return true;
					}
					return false;
				}
				if (!E.bVu)
				{
					E.bVu = true;
					E.Verifier(true, FString::Printf(TEXT("%s entendue à 3 m en %.2f s"), Attendu, E.Maintenant - E.T0));
					E.Verifier(FHotPointTSBanc::Joues(Ecoute, Attendu) == 1, FString::Printf(TEXT("%s une seule fois"), Attendu));
					if (E.Mode == EMode::Hote)
					{
						E.Verifier(FHotPointTSBanc::Joues(E.S(), Attendu) == 0, TEXT("l'hôte à 60 m n'entend rien (portée 20 m)"));
					}
				}
				if (E.Compte == 1)
				{
					// refermée quand le battant a fini de s'ouvrir (0,6 s) : plus vite, c'est un martèlement, limité exprès (0,2 s)
					if (E.Maintenant - E.T0 < 0.7)
					{
						return false;
					}
					P->Interagir(E.Joueur());
					E.Compte = 2;
					E.T0 = E.Maintenant;
					E.bVu = false;
					return false;
				}
				return true;
			}};
	}

	/** Une vraie fouille (AHotPointObjectif branché) : le joueur crochète ou force ; ce que lui et l'hôte proche entendent */
	static FHotPointTSEtape Fouille(FName Type, bool bForcer)
	{
		return {FString::Printf(TEXT("fouille : %s %s"), bForcer ? TEXT("forcer") : TEXT("crocheter"), *Type.ToString()),
			[Type](FHotPointTSBanc& E)
			{
				E.ObjS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Type);
				E.Devant(E.Joueur(), E.ObjS.Get(), 110.f);
				if (E.Mode == EMode::Hote)
				{
					E.Devant(E.Hote.Get(), E.ObjS.Get(), 250.f);
				}
				E.ViderJournaux();
			},
			[Type, bForcer](FHotPointTSBanc& E)
			{
				AHotPointObjectif* PointS = E.ObjS.Get();
				if (!PointS)
				{
					E.Test->AddError(TEXT("Point perdu"));
					return true;
				}
				const FString T = Type.ToString();
				const FString Etat = bForcer ? TEXT("FORCAGE") : TEXT("CROCHETAGE");
				UWorld* Ecoute = E.MondeJoueur();
				if (E.Compte == 0)
				{
					if (E.Depuis < 1.0)
					{
						return false;
					}
					E.ViderJournaux();
					if (E.Mode == EMode::Solo)
					{
						HotPointTSAppeler(E.Joueur(), TEXT("ServeurDebutInteraction"), PointS, bForcer, E.S()->GetTimeSeconds());
					}
					else if (AHotPointObjectif* PointC = E.CopieC(PointS))
					{
						HotPointTSAppeler(E.IC(), TEXT("ServeurDebutInteraction"), PointC, bForcer, E.C()->GetTimeSeconds());
					}
					E.Compte = 1;
					return false;
				}
				if (E.Compte == 1)
				{
					if (PointS->GetOccupant() == nullptr)
					{
						if (E.Depuis > 5.0)
						{
							E.Test->AddError(TEXT("La fouille n'a pas commencé"));
							return true;
						}
						return false;
					}
					E.Compte = 2;
					return false;
				}
				if (E.Compte == 2)
				{
					if (PointS->GetOccupant() != nullptr)
					{
						return false;
					}
					E.Compte = 3;
					E.T0 = E.Maintenant;
					return false;
				}
				// la fin arrive chez le joueur, puis ses suites (0,15 s et 0,35 s)
				if (E.Maintenant - E.T0 < DelaiReseauS + 0.6)
				{
					return false;
				}
				const int32 Pendant = FHotPointTSBanc::Joues(Ecoute, *(T + TEXT(".") + Etat));
				const double TFini = FHotPointTSBanc::Premier(Ecoute, *(T + TEXT(".") + Etat + TEXT("_FINI")));
				const double TOuverture = FHotPointTSBanc::Premier(Ecoute, *(T + TEXT(".OUVERTURE")));
				const double TButin = FHotPointTSBanc::Premier(Ecoute, *(T + TEXT(".BUTIN")));
				E.Verifier(Pendant >= (bForcer ? 1 : 4), FString::Printf(TEXT("le joueur entend %s pendant la fouille : %d fois"), *Etat, Pendant));
				if (bForcer)
				{
					E.Verifier(FHotPointTSBanc::Joues(Ecoute, TEXT("DEFAUT.FORCAGE_COUP")) >= 1, TEXT("le coup de pied-de-biche suit le bruit de forçage"));
				}
				E.Verifier(TFini >= 0.0 && TOuverture >= TFini + 0.1 && TButin >= TOuverture + 0.3,
					FString::Printf(TEXT("fin, ouverture et butin dans l'ordre (%.2f, %.2f, %.2f s)"), TFini, TOuverture, TButin));
				if (E.Mode == EMode::Hote)
				{
					const int32 PendantHote = FHotPointTSBanc::Joues(E.S(), *(T + TEXT(".") + Etat));
					E.Verifier(bForcer ? PendantHote >= 1 : PendantHote == 0, FString::Printf(TEXT("l'hôte à 2,5 m : %s %d fois (%s)"), *Etat, PendantHote,
						bForcer ? TEXT("entendu par tous à portée") : TEXT("le crochetage n'est entendu que par le bandit")));
					E.Verifier(FHotPointTSBanc::Joues(E.S(), *(T + TEXT(".OUVERTURE"))) >= 1 && FHotPointTSBanc::Joues(E.S(), *(T + TEXT(".BUTIN"))) >= 1,
						TEXT("l'hôte proche entend l'ouverture et le butin"));
				}
				return true;
			}};
	}

	/** Sons d'événement : envoyés aux seuls joueurs à portée ; une ligne ACTEUR à l'acteur seul */
	static FHotPointTSEtape Evenements()
	{
		const TSharedRef<int32> Pres = MakeShared<int32>(0);
		const TSharedRef<int32> Acteur = MakeShared<int32>(0);
		return {TEXT("sons d'événement du serveur"), nullptr, [Pres, Acteur](FHotPointTSBanc& E)
		{
			UHotPointSonsInteraction* SonsS = FHotPointTSBanc::Sons(E.S());
			AHotPointPersonnage* J = E.Joueur();
			if (E.Compte == 0)
			{
				E.ViderJournaux();
				const FVector Ici = J->GetActorLocation();
				const FVector Loin = Ici + FVector(10000.f, 0.f, 0.f);
				E.T0 = E.Maintenant;
				*Pres = *Acteur = 0;
				const int32 Envoyes = SonsS->JouerPourTous(nullptr, TEXT("DISTRIBUTEUR"), TEXT("TOUCHE"), nullptr, &Loin);
				E.Verifier(Envoyes == 0, TEXT("touches à 100 m de tous : aucun envoi"));
			}
			// un appui toutes les 0,15 s, comme un vrai joueur : cinq sons dans la même image partent dans un seul paquet, et 1 % de pertes les perd
			// tous à la fois (0 reçu sur 5, vu le 24/12)
			if (E.Compte < 5)
			{
				if (E.Maintenant - E.T0 < 0.15 * E.Compte)
				{
					return false;
				}
				const FVector Ici = J->GetActorLocation();
				*Pres += SonsS->JouerPourTous(nullptr, TEXT("DISTRIBUTEUR"), TEXT("TOUCHE"), nullptr, &Ici);
				*Acteur += E.Compte < 3 ? SonsS->JouerPourTous(J, TEXT("TELEPHONE"), TEXT("APPEL"), J, &Ici) : 0;
				if (++E.Compte < 5)
				{
					return false;
				}
				const int32 ProchesAttendus = (E.Mode == EMode::Hote) ? 2 : 1;   // l'hôte est à 2,5 m du joueur (étape d'avant)
				E.Verifier(*Pres == 5 * ProchesAttendus, FString::Printf(TEXT("touches à côté du joueur : %d envois (%d attendus)"), *Pres, 5 * ProchesAttendus));
				E.Verifier(*Acteur == 3, FString::Printf(TEXT("tonalité d'appel (ACTEUR) : %d envois, au seul joueur qui appelle"), *Acteur));
				E.T0 = E.Maintenant;
				return false;
			}
			if (E.Maintenant - E.T0 < DelaiReseauS)
			{
				return false;
			}
			UWorld* Ecoute = E.MondeJoueur();
			const int32 Touches = FHotPointTSBanc::Joues(Ecoute, TEXT("DISTRIBUTEUR.TOUCHE"));
			E.Verifier(Touches >= 4, FString::Printf(TEXT("le joueur entend %d touches sur 5 (envoi non fiable, 1 %% de pertes)"), Touches));
			E.Verifier(FHotPointTSBanc::Joues(Ecoute, TEXT("TELEPHONE.APPEL")) >= 2, TEXT("le joueur entend sa tonalité d'appel"));
			if (E.Mode == EMode::Hote)
			{
				E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("TELEPHONE.APPEL")) == 0, TEXT("l'hôte à côté n'entend pas la tonalité d'appel du joueur"));
				E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("DISTRIBUTEUR.TOUCHE")) == 5, TEXT("l'hôte à côté entend les 5 touches"));
			}
			if (E.Mode == EMode::Dedie)
			{
				E.Verifier(FHotPointTSBanc::Sons(E.S())->GetJournal().IsEmpty(), TEXT("serveur dédié : journal vide (aucun son joué)"));
			}
			for (const FHotPointSonJoue& S : FHotPointTSBanc::Sons(Ecoute)->GetJournal())
			{
				if (S.Volume <= 0.f || S.Volume > 4.f)
				{
					E.Test->AddError(FString::Printf(TEXT("%s : volume %.2f"), *S.Cle.ToString(), S.Volume));
				}
			}
			return true;
		}};
	}

	/** Le coût des sons sur chaque machine qui entend */
	static FHotPointTSEtape Cout()
	{
		return {TEXT("coût par image"), nullptr, [](FHotPointTSBanc& E)
		{
			double Pire = 0.0;
			if (E.Mode != EMode::Dedie)
			{
				Pire = FMath::Max(Pire, FHotPointTSBanc::Sons(E.S())->GetPireCoutMs());
			}
			for (int32 I = 0; I < E.MondesC.Num(); ++I)
			{
				Pire = FMath::Max(Pire, FHotPointTSBanc::Sons(E.C(I))->GetPireCoutMs());
			}
			E.Verifier(Pire <= BudgetMsParImage, FString::Printf(TEXT("sons d'interaction : %.3f ms par image au pire (budget %.1f ms)"), Pire, BudgetMsParImage));
			return true;
		}};
	}
}

// ============================================================================================================
// HotPoint.TS.Solo
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSSoloTest, "HotPoint.TS.Solo", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSSoloTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTS;
	return HotPointTSLancer(this, EMode::Solo, 0, [](FHotPointTSBanc&, TArray<FHotPointTSEtape>& Etapes)
	{
		Etapes.Add(Pret());
		Etapes.Add(Porte());

		// variantes : jamais deux fois la même de suite, hauteur et volume dans leurs bornes ; portée ; repli ; muettes ; ACTEUR
		Etapes.Add({TEXT("variantes, portée, replis, lignes muettes"), nullptr, [](FHotPointTSBanc& E)
		{
			UHotPointSonsInteraction* So = FHotPointTSBanc::Sons(E.S());
			const FVector Pres = E.Joueur()->GetActorLocation() + FVector(200.f, 0.f, 0.f);
			So->ViderJournal();
			for (int32 K = 0; K < 20; ++K)
			{
				So->JouerIci(TEXT("PORTE"), TEXT("FERMEE"), Pres, false);
			}
			const TArray<FHotPointSonJoue>& J = So->GetJournal();
			TSet<FName> Differents;
			int32 Repetes = 0;
			bool bBornes = true;
			for (int32 K = 0; K < J.Num(); ++K)
			{
				Differents.Add(J[K].Son);
				Repetes += (K > 0 && J[K].Son == J[K - 1].Son) ? 1 : 0;
				bBornes &= J[K].Hauteur >= 0.95f && J[K].Hauteur <= 1.05f && J[K].Volume > 0.f && J[K].Volume <= 4.f;
			}
			E.Verifier(J.Num() == 20 && Repetes == 0 && Differents.Num() >= 3,
				FString::Printf(TEXT("20 portes fermées : %d variantes, %d répétition(s) de suite"), Differents.Num(), Repetes));
			E.Verifier(bBornes, TEXT("hauteurs dans [0,95 ; 1,05], volumes dans ]0 ; 4]"));
			So->ViderJournal();
			const FVector Loin = E.Joueur()->GetActorLocation() + FVector(2500.f, 0.f, 0.f);
			E.Verifier(!So->JouerIci(TEXT("PORTE"), TEXT("FERMEE"), Loin, false), TEXT("porte à 25 m : rien (portée 20 m)"));
			E.Verifier(!So->JouerIci(TEXT("PORTE_AVANT"), TEXT("CROCHETAGE"), Pres, false), TEXT("crochetage d'un autre : rien (bandit seul)"));
			E.Verifier(So->JouerIci(TEXT("PORTE_AVANT"), TEXT("CROCHETAGE"), Pres, true) && So->GetJournal().Last().Cle == FName(TEXT("DEFAUT.CROCHETAGE")),
				TEXT("son propre crochetage : DEFAUT.CROCHETAGE (repli)"));
			E.Verifier(!So->JouerIci(TEXT("RIDEAU"), TEXT("OUVERTE"), Pres, true), TEXT("rideau de fer : muet (son demandé), sans repli"));
			E.Verifier(So->JouerIci(TEXT("CAISSE_GUICHET"), TEXT("FORCAGE"), Pres, true) && So->GetJournal().Last().Cle == FName(TEXT("CAISSE.FORCAGE")),
				TEXT("CAISSE_GUICHET.FORCAGE : CAISSE.FORCAGE (repli)"));
			return true;
		}});

		// une cible qui rend son état elle-même : état minuté répété, fin, suites ; coupure sans fin ; première vue d'un état en cours
		Etapes.Add({TEXT("cible branchée par l'interface : état minuté, fin, suites, coupure"),
			[](FHotPointTSBanc& E)
			{
				const FVector Ici = E.Joueur()->GetActorLocation() + E.Joueur()->GetActorForwardVector() * 150.f;
				E.PoserCible(Ici);
			},
			[](FHotPointTSBanc& E)
			{
				AHotPointSonsCibleEssai* Cible = E.Cibles.Last().Get();
				if (E.Compte == 0)
				{
					if (E.Depuis < 0.5)
					{
						return false;
					}
					E.ViderJournaux();
					Cible->ServeurDefinirEtat(TEXT("CAISSE"), TEXT("CROCHETAGE"), 3.f, E.Joueur());
					E.T0 = E.Maintenant;
					E.Compte = 1;
					return false;
				}
				if (E.Compte == 1)
				{
					if (E.Maintenant - E.T0 < 3.05)
					{
						return false;
					}
					Cible->ServeurDefinirEtat(TEXT("CAISSE"), TEXT("REPOS"));
					E.Compte = 2;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Compte == 2)
				{
					if (E.Maintenant - E.T0 < 1.0)
					{
						return false;
					}
					const int32 Pendant = FHotPointTSBanc::Joues(E.S(), TEXT("CAISSE.CROCHETAGE"));
					const double TFini = FHotPointTSBanc::Premier(E.S(), TEXT("CAISSE.CROCHETAGE_FINI"));
					const double TOuverture = FHotPointTSBanc::Premier(E.S(), TEXT("CAISSE.OUVERTURE"));
					const double TButin = FHotPointTSBanc::Premier(E.S(), TEXT("CAISSE.BUTIN"));
					E.Verifier(Pendant >= 4 && Pendant <= 6, FString::Printf(TEXT("crochetage de 3 s rejoué toutes les 0,7 s : %d fois"), Pendant));
					E.Verifier(TFini >= 0.0 && TOuverture - TFini >= 0.14 && TButin - TOuverture >= 0.34,
						FString::Printf(TEXT("fin puis ouverture (+%.2f s) puis butin (+%.2f s)"), TOuverture - TFini, TButin - TOuverture));
					E.ViderJournaux();
					Cible->ServeurDefinirEtat(TEXT("CAISSE"), TEXT("CROCHETAGE"), 3.f, E.Joueur());
					E.Compte = 3;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Compte == 3)
				{
					if (E.Maintenant - E.T0 < 1.0)
					{
						return false;
					}
					Cible->ServeurDefinirEtat(TEXT("CAISSE"), TEXT("REPOS"));   // coupé avant la fin
					E.Compte = 4;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Compte == 4)
				{
					if (E.Maintenant - E.T0 < 1.0)
					{
						return false;
					}
					E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("CAISSE.CROCHETAGE_FINI")) == 0 && FHotPointTSBanc::Joues(E.S(), TEXT("CAISSE.OUVERTURE")) == 0,
						TEXT("crochetage coupé à 1 s : ni fin ni ouverture"));
					const int32 Avant = FHotPointTSBanc::Joues(E.S(), TEXT("CAISSE.CROCHETAGE"));
					E.Verifier(Avant <= 2, FString::Printf(TEXT("la répétition s'arrête avec la coupure (%d sons)"), Avant));
					// première vue : une cible déjà ouverte reste muette ; une cible déjà en forçage s'entend pour le temps qui reste
					AHotPointSonsCibleEssai* Ouverte = E.PoserCible(E.Joueur()->GetActorLocation() + FVector(0.f, 200.f, 0.f));
					Ouverte->ServeurDefinirEtat(TEXT("PORTE_BLINDEE"), TEXT("OUVERTE"));
					AHotPointSonsCibleEssai* Forcee = E.PoserCible(E.Joueur()->GetActorLocation() + FVector(0.f, -200.f, 0.f));
					Forcee->ServeurDefinirEtat(TEXT("COFFRE"), TEXT("FORCAGE"), 2.f, nullptr);
					E.ViderJournaux();
					E.Compte = 5;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Maintenant - E.T0 < 3.0)
				{
					return false;
				}
				E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("PORTE_BLINDEE.OUVERTE")) == 0, TEXT("porte blindée déjà ouverte à la première vue : muette"));
				E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("COFFRE.FORCAGE")) >= 1, TEXT("forçage déjà en cours à la première vue : entendu"));
				return true;
			}});

		Etapes.Add(Fouille(Caisse, false));
		Etapes.Add(Fouille(Coffre, true));
		Etapes.Add(Evenements());
		Etapes.Add(Cout());
	});
}

// ============================================================================================================
// HotPoint.TS.Reseau, HotPoint.TS.ServeurDedie
// ============================================================================================================

static void HotPointTSConstruireReseau(FHotPointTSBanc& Banc, TArray<FHotPointTSEtape>& Etapes)
{
	using namespace HotPointTS;
	Etapes.Add(Pret());
	Etapes.Add(Porte());
	Etapes.Add(Fouille(Caisse, false));
	Etapes.Add(Fouille(Coffre, true));
	Etapes.Add(Evenements());
	Etapes.Add(Cout());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSReseauTest, "HotPoint.TS.Reseau", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSReseauTest::RunTest(const FString& Parameters)
{
	return HotPointTSLancer(this, HotPointTS::EMode::Hote, 1, &HotPointTSConstruireReseau);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSServeurDedieTest, "HotPoint.TS.ServeurDedie", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSServeurDedieTest::RunTest(const FString& Parameters)
{
	return HotPointTSLancer(this, HotPointTS::EMode::Dedie, 1, &HotPointTSConstruireReseau);
}

// ============================================================================================================
// HotPoint.TS.Tricheur
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSTricheurTest, "HotPoint.TS.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSTricheurTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTS;
	return HotPointTSLancer(this, EMode::Hote, 1, [](FHotPointTSBanc&, TArray<FHotPointTSEtape>& Etapes)
	{
		Etapes.Add(Pret());
		Etapes.Add({TEXT("l'invité triche"),
			[](FHotPointTSBanc& E)
			{
				const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
				E.Devant(E.Hote.Get(), CaisseS, 150.f);
				E.Devant(E.IS(), CaisseS, 1000.f);   // 10 m : trop loin pour fouiller
				FActorSpawnParameters Param;
				Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				E.PorteS = E.S()->SpawnActor<AHotPointPorte>(AHotPointPorte::StaticClass(), FTransform(E.SolDevant(CaisseS, 400.f)), Param);
				E.Poses.Add(E.PorteS.Get());
			},
			[](FHotPointTSBanc& E)
			{
				AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
				UHotPointSonsInteraction* SonsS = FHotPointTSBanc::Sons(E.S());
				if (E.Compte == 0)
				{
					if (E.Depuis < DelaiReseauS)
					{
						return false;
					}
					E.ViderJournaux();
					E.Nombre = SonsS->NombreEnvois();
					// 1. il demande des sons pour les autres depuis chez lui
					for (int32 K = 0; K < 10; ++K)
					{
						HotPointSons::JouerPourTous(E.IC(), TEXT("PORTE_BLINDEE"), TEXT("FORCAGE_FINI"), E.IC());
						if (UHotPointSonsInteraction* SonsC = FHotPointTSBanc::Sons(E.C()))
						{
							SonsC->JouerPourTous(E.IC(), TEXT("TELEPHONE"), TEXT("SONNE"), E.IC(), nullptr);
						}
					}
					// 2. il ouvre la porte chez lui (sa copie)
					if (AHotPointPorte* PorteC = E.CopieC(E.PorteS.Get()))
					{
						PorteC->Interagir(E.IC());
					}
					// 3. il force la caisse à 10 m, dix fois
					if (AHotPointObjectif* CaisseC = E.CopieC(CaisseS))
					{
						for (int32 K = 0; K < 10; ++K)
						{
							HotPointTSAppeler(E.IC(), TEXT("ServeurDebutInteraction"), CaisseC, true, E.C()->GetTimeSeconds());
						}
					}
					E.Compte = 1;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Maintenant - E.T0 < 2.5)
				{
					return false;
				}
				E.Verifier(SonsS->NombreEnvois() == E.Nombre, TEXT("serveur : aucun son envoyé à la demande du client"));
				E.Verifier(FHotPointTSBanc::Joues(E.S(), TEXT("PORTE_BLINDEE.FORCAGE_FINI")) == 0 && FHotPointTSBanc::Joues(E.S(), TEXT("TELEPHONE.SONNE")) == 0,
					TEXT("l'hôte n'entend aucun son demandé par l'invité"));
				E.Verifier(E.PorteS.IsValid() && !E.PorteS->EstOuverte() && FHotPointTSBanc::Joues(E.S(), TEXT("PORTE.OUVERTE")) == 0,
					TEXT("la porte ouverte chez l'invité reste fermée au serveur : l'hôte n'entend rien"));
				E.Verifier(CaisseS && CaisseS->GetOccupant() == nullptr && FHotPointTSBanc::Joues(E.S(), TEXT("CAISSE.FORCAGE")) == 0,
					TEXT("forçage demandé à 10 m (dix fois) : refusé, aucun bruit de forçage chez l'hôte"));
				return true;
			}});
		Etapes.Add({TEXT("porte martelée (E vingt fois par seconde) : au plus un son toutes les 0,2 s"), nullptr, [](FHotPointTSBanc& E)
		{
			AHotPointPorte* P = E.PorteS.Get();
			if (!P)
			{
				E.Test->AddError(TEXT("Porte perdue"));
				return true;
			}
			if (E.Compte == 0)
			{
				E.ViderJournaux();
				E.T0 = E.Maintenant;
				E.PasFait = -1;
				E.Compte = 1;
				return false;
			}
			const double T = E.Maintenant - E.T0;
			if (T < 1.0)
			{
				const int32 Pas = FMath::FloorToInt(T * 20.0);
				if (Pas != E.PasFait)
				{
					E.PasFait = Pas;
					P->Interagir(E.Hote.Get());   // ce que ferait le serveur pour un client qui martèle E
				}
				return false;
			}
			if (T < 1.0 + DelaiReseauS)
			{
				return false;
			}
			const int32 Hote = FHotPointTSBanc::Joues(E.S(), TEXT("PORTE.OUVERTE")) + FHotPointTSBanc::Joues(E.S(), TEXT("PORTE.FERMEE"));
			const int32 Invite = FHotPointTSBanc::Joues(E.C(), TEXT("PORTE.OUVERTE")) + FHotPointTSBanc::Joues(E.C(), TEXT("PORTE.FERMEE"));
			E.Verifier(Hote >= 3 && Hote <= 6, FString::Printf(TEXT("l'hôte à côté : %d sons de porte pour 20 changements en 1 s (5 ou 6 au plus)"), Hote));
			E.Verifier(Invite <= 6, FString::Printf(TEXT("l'invité : %d sons de porte (6 au plus)"), Invite));
			return true;
		}});
	});
}

// ============================================================================================================
// HotPoint.TS.Arrivee
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSArriveeTest, "HotPoint.TS.Arrivee", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSArriveeTest::RunTest(const FString& Parameters)
{
	using namespace HotPointTS;
	return HotPointTSLancer(this, EMode::Hote, 1, [](FHotPointTSBanc&, TArray<FHotPointTSEtape>& Etapes)
	{
		Etapes.Add(Pret());
		Etapes.Add({TEXT("l'invité arrive pendant un forçage"),
			[](FHotPointTSBanc& E)
			{
				const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
				const FVector Ici = E.SolDevant(CaisseS, 200.f) + FVector(0.f, 0.f, 100.f);
				// deux cibles à portée réseau courte (30 m) ; l'invité à 80 m ne les a pas
				E.Placer(E.IS(), E.SolDevant(CaisseS, 200.f) + FVector(8000.f, 0.f, 0.f), Ici);
				for (int32 K = 0; K < 2; ++K)
				{
					AHotPointSonsCibleEssai* Cible = E.PoserCible(Ici + FVector(0.f, K ? 150.f : -150.f, 0.f));
					Cible->SetNetCullDistanceSquared(FMath::Square(3000.f));
				}
			},
			[](FHotPointTSBanc& E)
			{
				AHotPointSonsCibleEssai* Ouverte = E.Cibles[E.Cibles.Num() - 2].Get();
				AHotPointSonsCibleEssai* Forcee = E.Cibles.Last().Get();
				if (E.Compte == 0)
				{
					if (E.Depuis < DelaiReseauS)
					{
						return false;
					}
					E.Verifier(!E.CibleC(Ouverte) && !E.CibleC(Forcee), TEXT("l'invité à 80 m n'a pas les cibles (portée réseau 30 m)"));
					Ouverte->ServeurDefinirEtat(TEXT("PORTE_BLINDEE"), TEXT("OUVERTE"));
					Forcee->ServeurDefinirEtat(TEXT("COFFRE"), TEXT("FORCAGE"), 6.f, E.Hote.Get());
					E.T0 = E.Maintenant;
					E.Compte = 1;
					return false;
				}
				if (E.Compte == 1)
				{
					if (E.Maintenant - E.T0 < 1.5)
					{
						return false;
					}
					E.ViderJournaux();
					E.Placer(E.IS(), Forcee->GetActorLocation() - FVector(0.f, 0.f, 100.f) + FVector(300.f, 0.f, 0.f), Forcee->GetActorLocation());
					E.Compte = 2;
					return false;
				}
				if (E.Compte == 2)
				{
					if (!E.CibleC(Forcee))
					{
						if (E.Maintenant - E.T0 > 5.0)
						{
							E.Test->AddError(TEXT("Les cibles ne sont pas arrivées chez l'invité revenu"));
							return true;
						}
						return false;
					}
					E.Verifier(true, FString::Printf(TEXT("cibles reçues %.2f s après le début du forçage (6 s)"), E.Maintenant - E.T0));
					E.Compte = 3;
					return false;
				}
				if (E.Maintenant - E.T0 < 6.0 + DelaiReseauS + 0.5)
				{
					return false;
				}
				E.Verifier(FHotPointTSBanc::Joues(E.C(), TEXT("PORTE_BLINDEE.OUVERTE")) == 0, TEXT("la porte ouverte avant son arrivée : il ne l'entend pas (son passé)"));
				const int32 Forcage = FHotPointTSBanc::Joues(E.C(), TEXT("COFFRE.FORCAGE"));
				E.Verifier(Forcage >= 2, FString::Printf(TEXT("il entend le forçage en cours pour le temps qui reste : %d fois"), Forcage));
				E.Verifier(FHotPointTSBanc::Joues(E.C(), TEXT("DEFAUT.FORCAGE_COUP")) >= 1, TEXT("avec les coups de pied-de-biche"));
				return true;
			}});
	});
}

// ============================================================================================================
// HotPoint.TS.Charge14
// ============================================================================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTSCharge14Test, "HotPoint.TS.Charge14", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FHotPointTSCharge14Test::RunTest(const FString& Parameters)
{
	using namespace HotPointTS;
	return HotPointTSLancer(this, EMode::Hote, 9, [](FHotPointTSBanc&, TArray<FHotPointTSEtape>& Etapes)
	{
		Etapes.Add(Pret());
		Etapes.Add({TEXT("14 personnages (10 joueurs en réseau, 4 posés) : 60 cibles, 60 changements par seconde pendant 8 s ; touches 2 fois par seconde"),
			[](FHotPointTSBanc& E)
			{
				const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
				const FVector Centre = E.SolDevant(CaisseS, 300.f);
				// l'hôte et 5 invités autour du centre (2 à 4 m) ; 4 invités et 4 personnages posés à 70 m et plus
				E.Placer(E.Hote.Get(), Centre + FVector(250.f, 0.f, 0.f), Centre);
				for (int32 I = 0; I < E.InvitesS.Num(); ++I)
				{
					const bool bPres = I < 5;
					const float Angle = 2.f * PI * static_cast<float>(I) / (bPres ? 5.f : 4.f);
					const float Rayon = bPres ? 300.f : 7000.f + 500.f * static_cast<float>(I - 5);
					E.Placer(E.IS(I), Centre + FVector(FMath::Cos(Angle) * Rayon, FMath::Sin(Angle) * Rayon, 0.f), Centre);
				}
				for (int32 K = 0; K < 4; ++K)
				{
					FActorSpawnParameters Param;
					Param.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					const FVector Loin = Centre + FVector(-7000.f - 500.f * static_cast<float>(K), 3000.f, E.Ligne.demi_hauteur_capsule_cm + 5.f);
					E.Poses.Add(E.S()->SpawnActor<AHotPointPersonnage>(AHotPointPersonnage::StaticClass(), FTransform(Loin), Param));
				}
				for (int32 K = 0; K < 60; ++K)
				{
					E.PoserCible(Centre + FVector(-600.f + 150.f * static_cast<float>(K % 10), -900.f + 300.f * static_cast<float>(K / 10), 100.f));
				}
				// les sons de touches chargés une fois chez l'hôte (dans l'éditeur, chaque ligne se charge à sa première demande)
				FHotPointTSBanc::Sons(E.S())->JouerIci(TEXT("DISTRIBUTEUR"), TEXT("TOUCHE"), Centre, true);
				FHotPointTSBanc::Sons(E.S())->JouerIci(TEXT("PORTE_SERVICE"), TEXT("OUVERTE"), Centre, true);
				FHotPointTSBanc::Sons(E.S())->JouerIci(TEXT("PORTE_SERVICE"), TEXT("FERMEE"), Centre, true);
				FHotPointTSBanc::Sons(E.S())->RemettreCout();
				for (int32 I = 0; I < E.MondesC.Num(); ++I)
				{
					FHotPointTSBanc::Sons(E.C(I))->RemettreCout();
				}
			},
			[](FHotPointTSBanc& E)
			{
				UHotPointSonsInteraction* SonsS = FHotPointTSBanc::Sons(E.S());
				if (E.Compte == 0)
				{
					if (E.Depuis < 2.0)
					{
						return false;
					}
					E.ViderJournaux();
					E.Nombre = SonsS->NombreEnvois();
					E.T0 = E.Maintenant;
					E.Compte = 1;
					return false;
				}
				const double T = E.Maintenant - E.T0;
				if (E.Compte == 1)
				{
					// à chaque quart de seconde, un quart des cibles change (60 changements par seconde, chaque cible une fois par
					// seconde : plus que 14 joueurs qui ouvrent tous une porte à la fois) ; 2 touches par seconde au centre ; 8 s
					const int32 Pas = FMath::FloorToInt(T * 4.0);
					if (T < 8.0)
					{
						if (Pas != E.PasFait)
						{
							E.PasFait = Pas;
							for (int32 K = 0; K < E.Cibles.Num(); ++K)
							{
								AHotPointSonsCibleEssai* C = E.Cibles[K].Get();
								if (C && K % 4 == Pas % 4)
								{
									C->ServeurDefinirEtat(TEXT("PORTE_SERVICE"), ((Pas / 4) % 2) ? TEXT("OUVERTE") : TEXT("FERMEE"));
								}
							}
							if (Pas % 2 == 0)
							{
								const AHotPointObjectif* CaisseS = FHotPointTSBanc::PointDe(E.LieuS(Superette), Caisse);
								const FVector Centre = E.SolDevant(CaisseS, 300.f);
								const double Avant = FPlatformTime::Seconds();
								SonsS->JouerPourTous(nullptr, TEXT("DISTRIBUTEUR"), TEXT("TOUCHE"), nullptr, &Centre);
								E.PireEnvoiMs = FMath::Max(E.PireEnvoiMs, (FPlatformTime::Seconds() - Avant) * 1000.0);
							}
						}
						return false;
					}
					E.Compte = 2;
					E.T0 = E.Maintenant;
					return false;
				}
				if (E.Maintenant - E.T0 < DelaiReseauS)
				{
					return false;
				}
				// 16 envois de touches (8 s, 2 par seconde) ; chacun à l'hôte et aux 5 invités proches
				const int32 Envois = SonsS->NombreEnvois() - E.Nombre;
				E.Verifier(Envois == 16 * 6, FString::Printf(TEXT("touches : %d envois (16 × 6 joueurs à portée attendus)"), Envois));
				const double Pour14 = E.PireEnvoiMs * 14.0 / 10.0;
				E.Verifier(Pour14 < 0.3, FString::Printf(TEXT("un envoi coûte %.3f ms au serveur au pire pour 10 joueurs, soit %.3f ms pour 14 (budget 0,3 ms)"), E.PireEnvoiMs, Pour14));
				int32 ProchesQuiEntendent = 0;
				int32 LoinsQuiEntendent = 0;
				for (int32 I = 0; I < E.MondesC.Num(); ++I)
				{
					const int32 Portes = FHotPointTSBanc::Joues(E.C(I), TEXT("PORTE_SERVICE.OUVERTE")) + FHotPointTSBanc::Joues(E.C(I), TEXT("PORTE_SERVICE.FERMEE"));
					const int32 Touches = FHotPointTSBanc::Joues(E.C(I), TEXT("DISTRIBUTEUR.TOUCHE"));
					if (I < 5)
					{
						ProchesQuiEntendent += (Portes >= 20 && Touches >= 14) ? 1 : 0;
					}
					else
					{
						LoinsQuiEntendent += (Portes + Touches > 0) ? 1 : 0;
					}
				}
				E.Verifier(ProchesQuiEntendent == 5, FString::Printf(TEXT("les 5 invités proches entendent portes et touches (%d/5)"), ProchesQuiEntendent));
				E.Verifier(LoinsQuiEntendent == 0, FString::Printf(TEXT("les 4 invités à 70 m et plus n'entendent rien (%d)"), LoinsQuiEntendent));
				return true;
			}});
		Etapes.Add(Cout());
	});
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
