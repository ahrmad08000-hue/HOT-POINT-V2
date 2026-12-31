#include "UI/HotPointMenusPack.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Styling/CoreStyle.h"
#include "Components/Slider.h"
#include "Components/Widget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SViewport.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/TextBlock.h"
#include "Player/HotPointJoueurPack.h"
#include "Player/HotPointTouches.h"
#include "TimerManager.h"
#include "UI/HotPointMenuPause.h"
#include "UI/HotPointHabillageMenu.h"
#include "UI/HotPointOptionsTC4.h"
#include "UI/HotPointAgrandissement.h"

namespace
{
	// Types de menu du pack (Enum_MenuHandlerType, lus dans ses graphes le 14/11) : 1 = en jeu (menu fermé), 4 = pause
	const TCHAR* MenuEnJeu = TEXT("NewEnumerator1");
	const TCHAR* MenuPause = TEXT("NewEnumerator4");

	// 1 depuis le 15/11 : le menu du pack est prouvé jusqu'au bout sans fenêtre (ÉCHAP, clics, quatre pages, Reprendre, Quitter :
	// Tools/joueur/controle_menus.py). 0 coupe le menu (il n'y a plus de page faite à la main derrière).
	TAutoConsoleVariable<int32> CVarActif(TEXT("HotPoint.MenusPack.Actif"), 1,
		TEXT("1 : ÉCHAP ouvre le menu du pack de menus du créateur ; 0 : aucun menu"));

	TAutoConsoleVariable<int32> CVarJournal(TEXT("HotPoint.MenusPack.Journal"), 0, TEXT("1 : écrit au journal chaque appel fait au pack de menus, avec ses paramètres"));

	/** Appelle une fonction ou un événement d'un Blueprint du pack ; les arguments sont donnés en texte, par nom de paramètre */
	bool Appeler(UObject* Objet, const TCHAR* Nom, const TMap<FName, FString>& Arguments = {}, FString* Retour = nullptr)
	{
		UFunction* F = Objet ? Objet->FindFunction(FName(Nom)) : nullptr;
		if (!F)
		{
			if (Objet && CVarJournal.GetValueOnGameThread() != 0)
			{
				// la fonction demandée n'existe pas : on écrit celles dont le nom ressemble, pour corriger l'appel
				FString Proches;
				const FString Mot = FString(Nom).Left(6);
				for (TFieldIterator<UFunction> It(Objet->GetClass()); It; ++It)
				{
					if (It->GetName().Contains(Mot) || It->GetName().Contains(TEXT("Slider")) || It->GetName().Contains(TEXT("Selection")))
					{
						Proches += TEXT(" ") + It->GetName();
					}
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : appel %s.%s : FONCTION ABSENTE ; proches :%s"), *Objet->GetClass()->GetName(), Nom, *Proches.Left(600));
			}
			return false;
		}
		uint8* Tampon = static_cast<uint8*>(FMemory_Alloca(FMath::Max<int32>(F->ParmsSize, 1)));
		FMemory::Memzero(Tampon, F->ParmsSize);
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Tampon);
			if (const FString* Texte = Arguments.Find(It->GetFName()))
			{
				It->ImportText_InContainer(**Texte, Tampon, Objet, PPF_None);
			}
			if (CVarJournal.GetValueOnGameThread() != 0)
			{
				FString Lu;
				It->ExportText_InContainer(0, Lu, Tampon, Tampon, Objet, PPF_None);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : appel %s.%s : %s (%s) = %s"), *Objet->GetClass()->GetName(), Nom, *It->GetName(), *It->GetClass()->GetName(), *Lu);
			}
		}
		Objet->ProcessEvent(F, Tampon);
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (Retour && It->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm) && !It->HasAnyPropertyFlags(CPF_ReferenceParm))
			{
				It->ExportText_InContainer(0, *Retour, Tampon, Tampon, Objet, PPF_None);
			}
			It->DestroyValue_InContainer(Tampon);
		}
		return true;
	}

	FString LireVariable(const UObject* Objet, const TCHAR* Nom)
	{
		FString Texte;
		if (const FProperty* P = Objet ? Objet->GetClass()->FindPropertyByName(FName(Nom)) : nullptr)
		{
			P->ExportText_InContainer(0, Texte, Objet, Objet, const_cast<UObject*>(Objet), PPF_None);
		}
		return Texte;
	}

	bool EcrireVariable(UObject* Objet, const TCHAR* Nom, const TCHAR* Texte)
	{
		const FProperty* P = Objet ? Objet->GetClass()->FindPropertyByName(FName(Nom)) : nullptr;
		return P && P->ImportText_InContainer(Texte, Objet, Objet, PPF_None) != nullptr;
	}

	UUserWidget* WidgetMaitre(const UWorld* Monde)
	{
		const UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
		const FObjectPropertyBase* P = Instance ? CastField<FObjectPropertyBase>(Instance->GetClass()->FindPropertyByName(TEXT("MasterWidget"))) : nullptr;
		return P ? Cast<UUserWidget>(P->GetObjectPropertyValue_InContainer(Instance)) : nullptr;
	}

	bool EcrireVariable(UObject* Objet, const TCHAR* Nom, const TCHAR* Texte);

	/** Les genres de barres du pack que nous savons relier */
	enum class EGenre : uint8
	{
		/** Glissière : une valeur entre deux bornes (les bornes sont dans l'écran du pack) */
		Glissiere,
		/** Choix : des boutons côte à côte, nommés « 0 », « 1 », « 2 »... dans l'écran du pack */
		Choix,
		/** Liste : deux flèches et un texte ; les textes viennent de notre code (ex. les résolutions de l'écran) */
		Liste,
		/** Touche : un bouton qui porte le nom de la touche d'une fonction ; un clic dessus attend la nouvelle touche */
		Touche,
		/** Bouton d'action (remettre les touches d'origine) */
		Bouton,
	};

	/** Nos réglages, vus par les barres du pack */
	struct FReglage
	{
		const TCHAR* Cle;
		EGenre Genre;
		TFunction<double(const UWorld*)> Lire;
		TFunction<void(UWorld*, double)> Ecrire;
		/** Pour une liste : les textes proposés, dans l'ordre */
		TFunction<TArray<FString>(const UWorld*)> Options;
		int32 IndiceTC4 = INDEX_NONE;
	};

	UGameUserSettings* Affichage()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	/** Les réglages d'image qui ne touchent pas à la fenêtre s'appliquent tout de suite (jamais dans l'éditeur : ils changeraient son affichage) */
	void AppliquerImage()
	{
		UGameUserSettings* G = Affichage();
		if (G && !GIsEditor)
		{
			HotPointAgrandissement::ActualiserBudget(*G);
			G->ApplyNonResolutionSettings();
		}
	}

	// La prévisualisation ne touche pas à la configuration enregistrée, même si une autre page la sauvegarde.
	struct FApercuFenetre
	{
		double Fin = 0.;
		FIntPoint Taille = FIntPoint::ZeroValue;
		EWindowMode::Type Mode = EWindowMode::Windowed;
	};
	FApercuFenetre ApercuFenetre;

	void EssayerFenetre(FIntPoint Taille, EWindowMode::Type Mode)
	{
		UGameUserSettings* G = Affichage();
		if (!G || GIsEditor || IsRunningDedicatedServer()) return;
		if (Taille == G->GetScreenResolution() && Mode == G->GetFullscreenMode() && !ApercuFenetre.Fin) return;
		ApercuFenetre = { FPlatformTime::Seconds() + 15., Taille, Mode };
		if (!HotPointAgrandissement::HorsEcran())
		{
			UGameUserSettings::RequestResolutionChange(Taille.X, Taille.Y, Mode, false, G->GetClosestMonitorIndex());
			IConsoleManager::Get().CallAllConsoleVariableSinks();
		}
	}

	void FinirApercu(bool bGarder)
	{
		UGameUserSettings* G = Affichage();
		if (!ApercuFenetre.Fin || !G) return;
		const FApercuFenetre Essai = ApercuFenetre;
		ApercuFenetre = {};
		if (HotPointAgrandissement::HorsEcran()) return;
		if (bGarder && FPlatformTime::Seconds() < Essai.Fin)
		{
			G->SetFullscreenMode(Essai.Mode);
			G->SetScreenResolution(Essai.Taille);
			G->ConfirmVideoMode();
			HotPointReglages::SetFenetreChoisie(true);
			HotPointReglages::Enregistrer();
			G->SaveSettings();
		}
		G->ApplyResolutionSettings(false);
	}

	/** Les résolutions que l'écran sait afficher, de la plus grande à la plus petite ; la résolution en cours y est toujours */
	TArray<FIntPoint> Resolutions()
	{
		TArray<FIntPoint> Liste;
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Liste);
		if (const UGameUserSettings* G = Affichage())
		{
			Liste.AddUnique(G->GetScreenResolution());
		}
		Liste.RemoveAll([](const FIntPoint& R) { return R.X < 1024 || R.Y < 720; });
		Liste.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X != B.X ? A.X > B.X : A.Y > B.Y; });
		return Liste;
	}

	FReglage Reconstruction(const TCHAR* Cle)
	{
		return { Cle, EGenre::Choix,
			[Cle](const UWorld*) { return double(HotPointAgrandissement::Lire(Cle)); },
			[Cle](UWorld*, double V) { if (auto* G = Affichage()) HotPointAgrandissement::Regler(*G, Cle, FMath::RoundToInt32(V)); },
			nullptr };
	}

	FReglage Qualite(const TCHAR* Cle, int32 (UGameUserSettings::*Lire)() const, void (UGameUserSettings::*Ecrire)(int32))
	{
		return { Cle, EGenre::Choix,
			[Lire](const UWorld*) { const UGameUserSettings* G = Affichage(); return G ? static_cast<double>(FMath::Clamp((G->*Lire)(), 0, 4)) : 3.0; },
			[Ecrire](UWorld*, double V) { if (UGameUserSettings* G = Affichage()) { (G->*Ecrire)(FMath::Clamp(FMath::RoundToInt32(V), 0, 4)); AppliquerImage(); } },
			nullptr };
	}

	const TArray<FReglage>& Reglages()
	{
		static const TArray<FReglage> Liste = {
			// ---- jeu : rangés chez nous (HotPointReglages)
			{ TEXT("ChampDeVision"), EGenre::Glissiere,
				[](const UWorld*) { return static_cast<double>(HotPointReglages::ChampDeVision()); },
				[](UWorld*, double V) { HotPointReglages::SetChampDeVision(static_cast<float>(V)); }, nullptr },
			{ TEXT("Vue"), EGenre::Choix,
				[](const UWorld*) { return HotPointReglages::VuePremierePersonne() ? 1.0 : 0.0; },
				[](UWorld*, double V) { HotPointReglages::SetVuePremierePersonne(V > 0.5); }, nullptr },
			{ TEXT("Sensibilite"), EGenre::Glissiere,
				[](const UWorld*) { return static_cast<double>(HotPointReglages::Sensibilite()); },
				[](UWorld*, double V) { HotPointReglages::SetSensibilite(static_cast<float>(V)); }, nullptr },
			{ TEXT("Inverser"), EGenre::Choix,
				[](const UWorld*) { return HotPointReglages::InverserVertical() ? 1.0 : 0.0; },
				[](UWorld*, double V) { HotPointReglages::SetInverserVertical(V > 0.5); }, nullptr },
			// ---- interface (07.3) : lus et écrits par le registre ; la ligne du menu attend la levée du quota de fichiers lourds
			{ TEXT("MargeEcran"), EGenre::Glissiere,
				[](const UWorld*) { return static_cast<double>(HotPointReglages::MargeEcran()); },
				[](UWorld*, double V) { HotPointReglages::SetMargeEcran(static_cast<float>(V)); }, nullptr },
			{ TEXT("TailleInterface"), EGenre::Glissiere,
				[](const UWorld*) { return static_cast<double>(HotPointReglages::TailleInterface()); },
				[](UWorld*, double V) { HotPointReglages::SetTailleInterface(static_cast<float>(V)); }, nullptr },
			// ---- son
			{ TEXT("VolumeGeneral"), EGenre::Glissiere,
				[](const UWorld*) { return HotPointReglages::VolumeGeneral() * 100.0; },
				[](UWorld* M, double V) { HotPointReglages::SetVolumeGeneral(static_cast<float>(V / 100.0)); HotPointReglages::AppliquerVolume(M); }, nullptr },
			// ---- image : les réglages d'affichage du moteur (GameFramework/GameUserSettings.h), la seule source pour l'image
			{ TEXT("ModeFenetre"), EGenre::Choix,      // 0 plein écran, 1 fenêtre sans bord, 2 fenêtre
				[](const UWorld*) { const UGameUserSettings* G = Affichage(); return G ? static_cast<double>(FMath::Clamp(static_cast<int32>(ApercuFenetre.Fin ? ApercuFenetre.Mode : G->GetFullscreenMode()), 0, 2)) : 2.0; },
				[](UWorld*, double V) { if (UGameUserSettings* G = Affichage()) { EssayerFenetre(ApercuFenetre.Fin ? ApercuFenetre.Taille : G->GetScreenResolution(), EWindowMode::ConvertIntToWindowMode(FMath::Clamp(FMath::RoundToInt32(V), 0, 2))); } },
				nullptr },
			{ TEXT("Resolution"), EGenre::Liste,
				[](const UWorld*) { const UGameUserSettings* G = Affichage(); return G ? static_cast<double>(FMath::Max(0, Resolutions().IndexOfByKey(ApercuFenetre.Fin ? ApercuFenetre.Taille : G->GetScreenResolution()))) : 0.0; },
				[](UWorld*, double V) { const TArray<FIntPoint> L = Resolutions(); UGameUserSettings* G = Affichage(); const int32 i = FMath::RoundToInt32(V);
					if (G && L.IsValidIndex(i)) { EssayerFenetre(L[i], ApercuFenetre.Fin ? ApercuFenetre.Mode : G->GetFullscreenMode()); } },
				[](const UWorld*) { TArray<FString> Textes; for (const FIntPoint& R : Resolutions()) { Textes.Add(FString::Printf(TEXT("%d x %d"), R.X, R.Y)); } return Textes; } },
			{ TEXT("EchelleResolution"), EGenre::Glissiere,      // pour cent de la résolution
				[](const UWorld*) { float N = 1.f, Valeur = 100.f, Min = 0.f, Max = 100.f; if (const UGameUserSettings* G = Affichage()) { G->GetResolutionScaleInformationEx(N, Valeur, Min, Max); }
					return Valeur > 0.f ? static_cast<double>(Valeur) : 100.; },
				[](UWorld*, double V) { if (UGameUserSettings* G = Affichage()) { HotPointAgrandissement::EchelleManuelle(*G, static_cast<float>(FMath::Clamp(V, 50.0, 100.0))); AppliquerImage(); } }, nullptr },
			{ TEXT("LimiteImages"), EGenre::Choix,
				[](const UWorld*) { const auto* G = Affichage(); return double(HotPointAgrandissement::IndiceLimite(G ? G->GetFrameRateLimit() : 0.f)); },
				[](UWorld*, double V) { if (auto* G = Affichage()) { G->SetFrameRateLimit(HotPointAgrandissement::ImagesLimite(FMath::RoundToInt32(V))); AppliquerImage(); } }, nullptr },
			{ TEXT("ActionsFenetre"), EGenre::Choix, [](const UWorld*) { return -1.; },
				[](UWorld*, double V) { FinirApercu(V == 1.); }, nullptr },
			Reconstruction(TEXT("ModeTSR")),
			Reconstruction(TEXT("ResolutionDynamique")),
			{ TEXT("SynchroVerticale"), EGenre::Choix,
				[](const UWorld*) { const UGameUserSettings* G = Affichage(); return (G && G->IsVSyncEnabled()) ? 1.0 : 0.0; },
				[](UWorld*, double V) { if (UGameUserSettings* G = Affichage()) { G->SetVSyncEnabled(V > 0.5); AppliquerImage(); } }, nullptr },
			{ TEXT("QualiteGenerale"), EGenre::Choix,      // -1 quand les qualités ne sont pas toutes au même niveau : aucun bouton allumé
				[](const UWorld*) { const UGameUserSettings* G = Affichage(); return G ? static_cast<double>(G->GetOverallScalabilityLevel()) : 3.0; },
				[](UWorld*, double V) { if (UGameUserSettings* G = Affichage()) { if (V >= 0.0) { HotPointAgrandissement::ChoisirQualite(*G, FMath::Clamp(FMath::RoundToInt32(V), 0, 4)); AppliquerImage(); } } }, nullptr },
			Qualite(TEXT("QualiteTextures"), &UGameUserSettings::GetTextureQuality, &UGameUserSettings::SetTextureQuality),
			Qualite(TEXT("QualiteOmbres"), &UGameUserSettings::GetShadowQuality, &UGameUserSettings::SetShadowQuality),
			Qualite(TEXT("QualiteEffets"), &UGameUserSettings::GetVisualEffectQuality, &UGameUserSettings::SetVisualEffectQuality),
			Qualite(TEXT("QualitePostTraitement"), &UGameUserSettings::GetPostProcessingQuality, &UGameUserSettings::SetPostProcessingQuality),
			Qualite(TEXT("QualiteAntiCrenelage"), &UGameUserSettings::GetAntiAliasingQuality, &UGameUserSettings::SetAntiAliasingQuality),
			Qualite(TEXT("QualiteFeuillage"), &UGameUserSettings::GetFoliageQuality, &UGameUserSettings::SetFoliageQuality),
			Qualite(TEXT("DistanceAffichage"), &UGameUserSettings::GetViewDistanceQuality, &UGameUserSettings::SetViewDistanceQuality),
			Qualite(TEXT("QualiteMatieres"), &UGameUserSettings::GetShadingQuality, &UGameUserSettings::SetShadingQuality),
			Qualite(TEXT("QualiteEclairage"), &UGameUserSettings::GetGlobalIlluminationQuality, &UGameUserSettings::SetGlobalIlluminationQuality),
			Qualite(TEXT("QualiteReflets"), &UGameUserSettings::GetReflectionQuality, &UGameUserSettings::SetReflectionQuality),
			Qualite(TEXT("QualiteTerrain"), &UGameUserSettings::GetLandscapeQuality, &UGameUserSettings::SetLandscapeQuality),
		};
		return Liste;
	}

	/** Les barres de la page Touches (« Touche_<Fonction> ») et ses boutons : une entrée par fonction de Player/HotPointTouches.h */
	const TArray<FReglage>& ReglagesDesTouches()
	{
		static TArray<FString> Noms;
		static TArray<FReglage> Liste;
		if (Liste.IsEmpty())
		{
			for (const FHotPointFonctionTouche& F : HotPointTouches::Fonctions())
			{
				Noms.Add(TEXT("Touche_") + F.Cle.ToString());
			}
			Noms.Add(TEXT("Bouton_ReinitialiserTouches"));
			for (int32 i = 0; i < Noms.Num(); ++i)
			{
				Liste.Add({ *Noms[i], i + 1 < Noms.Num() ? EGenre::Touche : EGenre::Bouton, [](const UWorld*) { return 0.0; }, [](UWorld*, double) {}, nullptr });
			}
		}
		return Liste;
	}

	const FReglage* Trouver(FName Cle)
	{
		for (const FReglage& R : Reglages())
		{
			if (Cle == R.Cle)
			{
				return &R;
			}
		}
		for (const FReglage& R : ReglagesDesTouches())
		{
			if (Cle == R.Cle)
			{
				return &R;
			}
		}
		static const TArray<FReglage> Ajouts = []()
		{
			TArray<FReglage> Liste;
			for (int32 I = 0; I < HotPointOptionsTC4::NombreBarres(); ++I)
				Liste.Add({HotPointOptionsTC4::CleBarre(I), EGenre::Choix,
					[I](const UWorld*) { return double(HotPointOptionsTC4::ValeurBarre(I)); },
					[I](UWorld*, double V) { HotPointOptionsTC4::ChangerBarre(I, FMath::RoundToInt32(V)); }, nullptr, I});
			return Liste;
		}();
		for (const FReglage& R : Ajouts) if (Cle == R.Cle) return &R;
		return nullptr;
	}

	/** Le bouton unique d'une barre de touche (l'écran du pack WB_SwitchButton) et son texte */
	UUserWidget* BoutonDeLaBarre(UWidget* Barre)
	{
		const UUserWidget* Ecran = Cast<UUserWidget>(Barre);
		TArray<UWidget*> Tous;
		if (Ecran && Ecran->WidgetTree)
		{
			Ecran->WidgetTree->GetAllWidgets(Tous);
		}
		for (UWidget* W : Tous)
		{
			if (W && W->GetClass()->GetName().StartsWith(TEXT("WB_SwitchButton")))
			{
				return Cast<UUserWidget>(W);
			}
		}
		return nullptr;
	}

	FName FonctionCapturee(const UWorld* Monde)
	{
		const UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
		const UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
		return Etat ? Etat->FonctionCapturee : NAME_None;
	}

	bool bSynchronisationBarres = false;

	/** Pose la valeur de notre réglage dans la barre du pack */
	void Afficher(UWidget* Barre, const FReglage& R, const UWorld* Monde)
	{
		TGuardValue<bool> Garde(bSynchronisationBarres, true);
		if (FName(R.Cle) == TEXT("ActionsFenetre")) Barre->SetIsEnabled(ApercuFenetre.Fin != 0.);
		if (R.Genre == EGenre::Bouton)
		{
			return;
		}
		if (R.Genre == EGenre::Touche)
		{
			// le bouton de la barre porte le nom de la touche (lettre du clavier du joueur), ou l'invite pendant l'attente
			const FName Fonction(*FString(R.Cle).RightChop(7));
			UUserWidget* Bouton = BoutonDeLaBarre(Barre);
			UTextBlock* Texte = (Bouton && Bouton->WidgetTree) ? Cast<UTextBlock>(Bouton->WidgetTree->FindWidget(TEXT("Label"))) : nullptr;
			if (Texte)
			{
				const bool bAttente = FonctionCapturee(Monde) == Fonction;
				Texte->SetText(FText::FromString(bAttente ? TEXT("APPUIE SUR UNE TOUCHE...") : HotPointTouches::Etiquette(HotPointTouches::Touche(Fonction))));
			}
			return;
		}
		if (R.IndiceTC4 != INDEX_NONE) HotPointOptionsTC4::ActualiserBarre(Barre, R.IndiceTC4);
		const double V = R.Lire(Monde);
		if (R.Genre == EGenre::Choix)
		{
			const bool bAction = R.IndiceTC4 != INDEX_NONE && V < 0;
			const bool bPerso = FCString::Strcmp(R.Cle, TEXT("QualiteGenerale")) == 0 && HotPointOptionsTC4::RenduPersonnalise();
			if (bAction || bPerso || V < 0)
			{
				if (const auto* P = FindFProperty<FObjectPropertyBase>(Barre->GetClass(), TEXT("SelectedSwitcherButton")))
				{
					if (UObject* Bouton = P->GetObjectPropertyValue_InContainer(Barre))
					{
						Appeler(Bouton, TEXT("Set_Selected"));
						P->SetObjectPropertyValue_InContainer(Barre, nullptr);
					}
				}
				return;
			}
			Appeler(Barre, TEXT("Set_Switcher_Selected"), { { TEXT("Name"), FString::FromInt(FMath::RoundToInt32(V)) } });
		}
		else if (R.Genre == EGenre::Liste)
		{
			// les textes de la liste, puis le texte choisi
			FString Tableau;
			for (const FString& Texte : R.Options(Monde))
			{
				Tableau += FString::Printf(TEXT("%s\"%s\""), Tableau.IsEmpty() ? TEXT("") : TEXT(","), *Texte);
			}
			EcrireVariable(Barre, TEXT("SelectionArray"), *FString::Printf(TEXT("(%s)"), *Tableau));
			Appeler(Barre, TEXT("Update_Selection"), { { TEXT("SelectionIndex"), FString::FromInt(FMath::RoundToInt32(V)) } });
		}
		else
		{
			Appeler(Barre, TEXT("Update_Slider_Value"), { { TEXT("Value"), FString::SanitizeFloat(V) } });
		}
	}

	/** Repose la valeur de chaque barre reliée (un réglage peut en changer d'autres : la qualité générale change les sept qualités) */
	void RafraichirLesBarres(UWorld* Monde)
	{
		static bool bEnCours = false;
		UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
		UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
		if (!Etat || bEnCours)
		{
			return;
		}
		TGuardValue<bool> Garde(bEnCours, true);
		for (const TObjectPtr<UHotPointBarreReglage>& E : Etat->Ecoutes)
		{
			UWidget* W = E ? E->Barre.Get() : nullptr;
			const FReglage* R = W ? Trouver(E->Cle) : nullptr;
			// Le minuteur du pack lit encore le choix initial des actions pendant la construction.
			if (R && R->Genre == EGenre::Choix && E->AffichagesRestants >= 2 && R->Lire(Monde) < 0) continue;
			if (R && (R->Genre != EGenre::Glissiere || E->Cle == TEXT("EchelleResolution")) && R->Genre != EGenre::Bouton)      // une glissière en cours de mouvement n'est pas reposée
			{
				Afficher(W, *R, Monde);
			}
		}
	}

	FAutoConsoleCommandWithWorld CommandeOuvrir(TEXT("HotPoint.MenusPack.Ouvrir"), TEXT("Ouvre le menu de pause du pack de menus"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : ouverture demandée : %s"), UHotPointMenusPack::Ouvrir(Monde) ? TEXT("faite") : TEXT("REFUSÉE (pack absent)"));
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandePage(TEXT("HotPoint.MenusPack.Page"), TEXT("Montre une page du pack de menus : chemin de sa classe (contrôles sans fenêtre)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (Args.Num() > 0)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : page %s : %s"), *Args[0], UHotPointMenusPack::MontrerPage(Monde, Args[0]) ? TEXT("demandée") : TEXT("REFUSÉE"));
			}
		}));

	// Contrôles sans fenêtre : un vrai clic gauche et une vraie touche, envoyés par le chemin de Slate (celui de la souris et du clavier)
	FAutoConsoleCommandWithWorldAndArgs CommandeClic(TEXT("HotPoint.MenusPack.Clic"), TEXT("Développement : clic gauche à cet endroit de l'écran de jeu (x et y de 0 à 1)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const TSharedPtr<SViewport> Vue = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
			if (Args.Num() < 2 || !Vue.IsValid() || !FSlateApplication::IsInitialized())
			{
				return;
			}
			const FGeometry Geo = Vue->GetTickSpaceGeometry();
			const FVector2D Place = Geo.LocalToAbsolute(Geo.GetLocalSize() * FVector2D(FCString::Atod(*Args[0]), FCString::Atod(*Args[1])));
			FSlateApplication& App = FSlateApplication::Get();
			App.ProcessMouseMoveEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), FKey(), 0.f, FModifierKeysState()));
			const FPointerEvent Appui(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
			App.ProcessMouseButtonDownEvent(nullptr, Appui);
			App.ProcessMouseButtonUpEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
			// ce que Slate trouve sous ce point (les six derniers éléments du chemin), pour comprendre un clic sans effet
			FString Chemin;
			const FWidgetPath Sous = App.LocateWindowUnderMouse(Place, App.GetInteractiveTopLevelWindows(), true);
			for (int32 i = FMath::Max(0, Sous.Widgets.Num() - 14); i < Sous.Widgets.Num(); ++i)
			{
				const FGeometry GW = Sous.Widgets[i].Widget->GetPaintSpaceGeometry();
				Chemin += FString::Printf(TEXT(" > %s[%.0f,%.0f %.0fx%.0f e%.2f]"), *Sous.Widgets[i].Widget->GetTypeAsString(), GW.GetAbsolutePosition().X, GW.GetAbsolutePosition().Y,
					GW.GetAbsoluteSize().X, GW.GetAbsoluteSize().Y, GW.GetAccumulatedLayoutTransform().GetScale());
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : clic en %s (écran %s) sous le point :%s"), *Place.ToString(), *Geo.GetLocalSize().ToString(), *Chemin);
		}));

	// Le pack ne rend ses boutons cliquables qu'une fois la souris bougée (il pose un voile tant qu'on navigue au clavier) : un contrôle
	// sans fenêtre n'a pas de vraie souris, cette commande fait ce que fait le premier mouvement de souris
	FAutoConsoleCommandWithWorld CommandeSouris(TEXT("HotPoint.MenusPack.Souris"), TEXT("Développement : passe le menu du pack en mode souris (comme un mouvement de souris)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			UUserWidget* Maitre = WidgetMaitre(Monde);
			const UFunction* F = Maitre ? Maitre->FindFunction(TEXT("Toggle_Cursor")) : nullptr;
			TMap<FName, FString> Arguments;
			for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				Arguments.Add(It->GetFName(), TEXT("True"));
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : mode souris : %s"), Appeler(Maitre, TEXT("Toggle_Cursor"), Arguments) ? TEXT("demandé") : TEXT("REFUSÉ"));
		}));

	/** Les éléments nommés de la page affichée par le pack (boutons, barres), y compris ceux des écrans imbriqués */
	void ElementsDeLaPage(const UUserWidget* Page, TArray<UWidget*>& Sortie, int32 Profondeur = 0)
	{
		if (!Page || !Page->WidgetTree || Profondeur > 3)
		{
			return;
		}
		TArray<UWidget*> Tous;
		Page->WidgetTree->GetAllWidgets(Tous);
		for (UWidget* W : Tous)
		{
			if (const UUserWidget* Enfant = Cast<UUserWidget>(W))
			{
				Sortie.Add(W);
				ElementsDeLaPage(Enfant, Sortie, Profondeur + 1);
			}
			else if (W && (W->IsA<UButton>() || W->IsA<USlider>()))
			{
				Sortie.Add(W);
			}
		}
	}

	UUserWidget* PageAffichee(const UWorld* Monde)
	{
		const UUserWidget* Maitre = WidgetMaitre(Monde);
		const FObjectPropertyBase* P = Maitre ? CastField<FObjectPropertyBase>(Maitre->GetClass()->FindPropertyByName(TEXT("CurrentContent"))) : nullptr;
		return P ? Cast<UUserWidget>(P->GetObjectPropertyValue_InContainer(Maitre)) : nullptr;
	}

	// Le pack reste propriétaire des actions, des animations et de la navigation.
	// Habiller uniquement les instances du premier écran, jamais les pages de réglages.
	void HabillerPause(UUserWidget* Page)
	{
		auto Titrer = [](UWidgetTree* Arbre, const TCHAR* Nom, const TCHAR* Libelle, int32 Taille)
		{
			if (auto* T = Cast<UTextBlock>(Arbre->FindWidget(Nom)))
			{
				T->SetFont(FCoreStyle::GetDefaultFontStyle("BoldItalic", Taille));
				T->SetText(Libelle ? FText::FromString(Libelle) : T->GetText().ToUpper());
			}
		};
		UWidgetTree* Arbre = Page->WidgetTree;
		const FLinearColor Or = FLinearColor::FromSRGBColor(FColor(92, 238, 216));
		Titrer(Arbre, TEXT("TextBlock_102"), TEXT("EN PAUSE"), 65);
		Titrer(Arbre, TEXT("TextBlock_2"), TEXT("POINT CHAUD"), 22);
		if (auto* T = Cast<UTextBlock>(Arbre->FindWidget(TEXT("TextBlock_2")))) T->SetColorAndOpacity(FSlateColor(Or));
		if (auto* Zone = Cast<USizeBox>(Arbre->FindWidget(TEXT("SizeBox_0")))) Zone->SetWidthOverride(465.f);
		for (const TCHAR* Id : {TEXT("Continue"), TEXT("Settings"), TEXT("ReturnMainMenu")})
		{
			auto* Entree = Cast<UUserWidget>(Arbre->FindWidget(Id));
			if (!Entree || !Entree->WidgetTree) continue;
			UWidgetTree* Sous = Entree->WidgetTree;
			Titrer(Sous, TEXT("Label"), nullptr, 26);
			Titrer(Sous, TEXT("LabelHover"), nullptr, 26);
			Entree->SetRenderShear(FVector2D::ZeroVector);
			if (auto* B = Cast<UButton>(Sous->FindWidget(TEXT("ButtonArea")))) B->SetBackgroundColor(Or);
			for (const TCHAR* Cle : {TEXT("ButtonHoverBG"), TEXT("Border_0")})
			{
				if (auto* B = Cast<UBorder>(Sous->FindWidget(Cle))) B->SetBrushColor(Or);
			}
		}
	}

	void CliquerEn(const FVector2D& Place)
	{
		FSlateApplication& App = FSlateApplication::Get();
		App.ProcessMouseMoveEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), FKey(), 0.f, FModifierKeysState()));
		const FPointerEvent Appui(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		App.ProcessMouseButtonDownEvent(nullptr, Appui);
		App.ProcessMouseButtonUpEvent(FPointerEvent(0, FSlateApplication::CursorPointerIndex, Place, Place, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
	}

	FAutoConsoleCommandWithWorld CommandeGeometrie(TEXT("HotPoint.MenusPack.Geometrie"), TEXT("Développement : place à l'écran de chaque élément de la page affichée par le pack de menus"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			TArray<UWidget*> Elements;
			ElementsDeLaPage(PageAffichee(Monde), Elements);
			const UUserWidget* Maitre = WidgetMaitre(Monde);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : maître : curseur visible %s | au clavier %s | entrées coupées %s | peut naviguer %s | voile %s"),
				*LireVariable(Maitre, TEXT("IsCursorVisible")), *LireVariable(Maitre, TEXT("NavigatingByKeys")), *LireVariable(Maitre, TEXT("InputDisabled")),
				*LireVariable(Maitre, TEXT("CanNavigate")), *LireVariable(Maitre, TEXT("BlockingOverlay")).Right(40));
			// la chaîne des parents du premier bouton, avec leur visibilité (3 = ne reçoit pas la souris, lui et ses enfants)
			for (const UWidget* W : Elements)
			{
				if (W->IsA<UButton>())
				{
					FString Chaine;
					for (const UWidget* P = W; P; )
					{
						Chaine += FString::Printf(TEXT(" < %s(%d)"), *P->GetName(), static_cast<int32>(P->GetVisibility()));
						const UWidget* Suivant = P->GetParent();
						if (!Suivant)
						{
							// racine d'un écran : on remonte à l'écran qui le contient
							const UWidgetTree* Arbre = Cast<UWidgetTree>(P->GetOuter());
							Suivant = Arbre ? Cast<UWidget>(Arbre->GetOuter()) : nullptr;
						}
						P = Suivant;
					}
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : parents du bouton :%s"), *Chaine);
					break;
				}
			}
			for (const UWidget* W : Elements)
			{
				const FGeometry G = W->GetCachedGeometry();
				if (G.GetAbsoluteSize().X < 1.f || G.GetAbsoluteSize().Y < 1.f)
				{
					continue;       // pas à l'écran (les parties non utilisées d'une barre)
				}
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : élément %s (%s) visibilité %d actif %d : en %s, taille %s"), *W->GetName(), *W->GetClass()->GetName(),
					static_cast<int32>(W->GetVisibility()), W->GetIsEnabled(), *G.GetAbsolutePosition().ToString(), *G.GetAbsoluteSize().ToString());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandeClicSur(TEXT("HotPoint.MenusPack.ClicSur"), TEXT("Développement : clic gauche sur un élément de la page du pack (nom, puis x et y de 0 à 1 dans l'élément, 0.5 0.5 par défaut)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			TArray<UWidget*> Elements;
			ElementsDeLaPage(PageAffichee(Monde), Elements);
			// « A/B/C » : l'élément C qui suit B qui suit A, dans l'ordre de la page
			TArray<FString> Noms;
			(Args.Num() > 0 ? Args[0] : FString()).ParseIntoArray(Noms, TEXT("/"), true);
			int32 Rang = 0;
			for (const UWidget* W : Elements)
			{
				if (Rang < Noms.Num() - 1)
				{
					Rang += W->GetName() == Noms[Rang] ? 1 : 0;
					continue;
				}
				if (Noms.Num() > 0 && W->GetName() == Noms.Last())
				{
					const FGeometry G = W->GetCachedGeometry();
					const FVector2D Part(Args.Num() > 2 ? FCString::Atod(*Args[1]) : 0.5, Args.Num() > 2 ? FCString::Atod(*Args[2]) : 0.5);
					// Dans un jeu sans fenêtre (-RenderOffScreen), Slate cherche l'élément sous la souris en coordonnées du dessin : la place
					// peinte divisée par l'échelle de l'interface (mesuré le 15/11 : bouton peint en 41,401 à l'échelle 0,46, trouvé en
					// 288,893). Avec une vraie fenêtre et une vraie souris, c'est le système qui donne la place : non concerné.
					const double Echelle = FMath::Max(0.05, static_cast<double>(G.GetAccumulatedLayoutTransform().GetScale()));
					FVector2D Place = (FVector2D(G.GetAbsolutePosition()) + FVector2D(G.GetAbsoluteSize()) * Part) / Echelle;
					// Le pack incline ses pages d'après la place de la souris du bureau : la prédiction peut tomber à côté. On cherche donc
					// autour d'elle (puis partout) les points où Slate trouve vraiment cet élément, et on clique dans leur boîte.
					if (const TSharedPtr<SWidget> Cible = const_cast<UWidget*>(W)->GetCachedWidget())
					{
						FSlateApplication& App = FSlateApplication::Get();
						FBox2D Boite(ForceInit);
						auto Balayer = [&](const FVector2D& Min, const FVector2D& Max, double Pas)
						{
							for (double Y = Min.Y; Y <= Max.Y; Y += Pas)
							{
								for (double X = Min.X; X <= Max.X; X += Pas)
								{
									const FWidgetPath Chemin = App.LocateWindowUnderMouse(FVector2D(X, Y), App.GetInteractiveTopLevelWindows(), true);
									if (Chemin.ContainsWidget(Cible.Get()))
									{
										Boite += FVector2D(X, Y);
									}
								}
							}
						};
						const FVector2D Centre = (FVector2D(G.GetAbsolutePosition()) + FVector2D(G.GetAbsoluteSize()) * 0.5) / Echelle;
						Balayer(Centre - FVector2D(320.0, 200.0), Centre + FVector2D(320.0, 200.0), 4.0);
						if (!Boite.bIsValid)
						{
							Balayer(FVector2D(-200.0, -200.0), FVector2D(2600.0, 1500.0), 8.0);
						}
						if (Boite.bIsValid)
						{
							Place = Boite.Min + (Boite.Max - Boite.Min) * Part;
						}
					}
					CliquerEn(Place);
					FString Chemin;
					const FWidgetPath Sous = FSlateApplication::Get().LocateWindowUnderMouse(Place, FSlateApplication::Get().GetInteractiveTopLevelWindows(), true);
					for (int32 i = 0; i < Sous.Widgets.Num(); ++i)
					{
						Chemin += TEXT(" > ") + Sous.Widgets[i].Widget->GetTypeAsString();
					}
					// la zone cliquable elle-même, telle que Slate l'a peinte
					if (const UButton* Bouton = Cast<UButton>(W))
					{
						if (const TSharedPtr<SWidget> Zone = const_cast<UButton*>(Bouton)->GetCachedWidget())
						{
							const FGeometry GP = Zone->GetPaintSpaceGeometry();
							Chemin += FString::Printf(TEXT(" || zone peinte en %s taille %s, visibilité Slate %s, dans une fenêtre %d"), *GP.GetAbsolutePosition().ToString(),
								*GP.GetAbsoluteSize().ToString(), *Zone->GetVisibility().ToString(), FSlateApplication::Get().FindWidgetWindow(Zone.ToSharedRef()).IsValid());
						}
					}
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : clic sur %s en %s ; sous le point :%s"), *Args[0], *Place.ToString(), *Chemin);
					return;
				}
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : clic sur %s : élément INTROUVABLE dans la page affichée"), Args.Num() > 0 ? *Args[0] : TEXT("?"));
		}));

	// Contrôles sans fenêtre : où Slate trouve-t-il des boutons ? (un jeu sans fenêtre peut décaler les clics par rapport à l'image)
	FAutoConsoleCommandWithWorld CommandeBalayage(TEXT("HotPoint.MenusPack.Balayage"), TEXT("Développement : balaie l'écran et dit où Slate trouve des boutons sous la souris"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			const TSharedPtr<SViewport> Vue = (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
			if (!Vue.IsValid() || !FSlateApplication::IsInitialized())
			{
				return;
			}
			FSlateApplication& App = FSlateApplication::Get();
			const FGeometry Geo = Vue->GetTickSpaceGeometry();
			const FVector2D Origine = Geo.GetAbsolutePosition();
			const FVector2D Taille = Geo.GetAbsoluteSize();
			FBox2D Boite(ForceInit);
			int32 Trouves = 0;
			for (double Y = -200.0; Y < Taille.Y + 800.0; Y += 4.0)
			{
				for (double X = -400.0; X < Taille.X + 1200.0; X += 6.0)
				{
					const FVector2D Place = Origine + FVector2D(X, Y);
					const FWidgetPath Sous = App.LocateWindowUnderMouse(Place, App.GetInteractiveTopLevelWindows(), true);
					for (int32 i = 0; i < Sous.Widgets.Num(); ++i)
					{
						if (Sous.Widgets[i].Widget->GetTypeAsString() == TEXT("SButton"))
						{
							Boite += Place;
							++Trouves;
							break;
						}
					}
				}
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : balayage : vue en %s taille %s ; boutons trouvés sur %d points, de %s à %s"), *Origine.ToString(), *Taille.ToString(), Trouves,
				Trouves > 0 ? *Boite.Min.ToString() : TEXT("-"), Trouves > 0 ? *Boite.Max.ToString() : TEXT("-"));
			const TSharedPtr<SWindow> Fenetre = App.FindWidgetWindow(Vue.ToSharedRef());
			if (Fenetre.IsValid())
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : fenêtre en %s taille %s, échelle %.3f"), *Fenetre->GetPositionInScreen().ToString(), *Fenetre->GetSizeInScreen().ToString(),
					Fenetre->GetDPIScaleFactor());
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandeTouche(TEXT("HotPoint.MenusPack.Touche"), TEXT("Développement : presse une touche par le chemin du clavier de l'interface (ex. Escape)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (Args.Num() < 1 || !FSlateApplication::IsInitialized())
			{
				return;
			}
			const FKey Touche(*Args[0]);
			FSlateApplication& App = FSlateApplication::Get();
			const FKeyEvent Appui(Touche, FModifierKeysState(), 0, false, 0, 0);
			const bool bPrise = App.ProcessKeyDownEvent(Appui);
			App.ProcessKeyUpEvent(Appui);
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : touche %s (%s)"), *Args[0], bPrise ? TEXT("prise") : TEXT("non prise"));
		}));

	FAutoConsoleCommandWithWorld CommandeRetour(TEXT("HotPoint.MenusPack.Retour"), TEXT("Le retour du menu du pack (comme ÉCHAP dans le menu) : page d'avant, ou retour au jeu"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : retour : %s"), Appeler(WidgetMaitre(Monde), TEXT("Return_Back_In_Pause_Menu")) ? TEXT("demandé") : TEXT("REFUSÉ"));
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandeReglage(TEXT("HotPoint.MenusPack.Reglage"), TEXT("Lit (clé) ou écrit (clé valeur) un de nos réglages, comme une barre du pack de menus"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			double V = 0.0;
			if (Args.Num() > 1)
			{
				UHotPointMenusPack::Ecrire(Monde, FName(*Args[0]), FCString::Atod(*Args[1]));
			}
			if (Args.Num() > 0 && UHotPointMenusPack::Lire(Monde, FName(*Args[0]), V))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : réglage %s = %.3f"), *Args[0], V);
			}
		}));

	// Contrôles sans fenêtre : mémoriser tous nos réglages avant un essai, puis les remettre (les réglages du créateur ne bougent pas)
	TMap<FName, double> GMemoire;
	bool GMemoireFenetreChoisie = false;
	TMap<FName, FKey> GMemoireTouches;

	FAutoConsoleCommandWithWorld CommandeMemoriser(TEXT("HotPoint.MenusPack.Memoriser"), TEXT("Développement : mémorise tous nos réglages (à remettre par HotPoint.MenusPack.Remettre)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			GMemoire.Reset();
			GMemoireFenetreChoisie = HotPointReglages::FenetreChoisie();
			GMemoireTouches = HotPointTouches::Toutes();
			FString Texte;
			for (const FReglage& R : Reglages())
			{
				GMemoire.Add(R.Cle, R.Lire(Monde));
				Texte += FString::Printf(TEXT(" %s=%.2f"), R.Cle, GMemoire[R.Cle]);
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : réglages mémorisés :%s"), *Texte);
		}));

	FAutoConsoleCommandWithWorld CommandeRemettre(TEXT("HotPoint.MenusPack.Remettre"), TEXT("Développement : remet les réglages mémorisés (seulement ceux qui ont changé)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			FString Texte;
			for (const FReglage& R : Reglages())
			{
				const double* Avant = GMemoire.Find(R.Cle);
				if (Avant && !FMath::IsNearlyEqual(*Avant, R.Lire(Monde), 0.001))
				{
					Texte += FString::Printf(TEXT(" %s : %.2f -> %.2f"), R.Cle, R.Lire(Monde), *Avant);
					UHotPointMenusPack::Ecrire(Monde, R.Cle, *Avant);
				}
			}
			bool bTouches = false;
			for (const TPair<FName, FKey>& T : GMemoireTouches)
			{
				bTouches |= HotPointTouches::Touche(T.Key) != T.Value;
			}
			if (bTouches)
			{
				HotPointTouches::Remettre(GMemoireTouches);
				HotPointTouches::AppliquerAuJoueur(Monde);
				HotPointTouches::Enregistrer();
				Texte += TEXT(" touches remises");
			}
			if (HotPointReglages::FenetreChoisie() != GMemoireFenetreChoisie)
			{
				HotPointReglages::SetFenetreChoisie(GMemoireFenetreChoisie);
				HotPointReglages::Enregistrer();
				Texte += TEXT(" FenetreChoisie remise");
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : réglages remis :%s"), Texte.IsEmpty() ? TEXT(" rien à remettre") : *Texte);
		}));

	FAutoConsoleCommandWithWorldAndArgs CommandeChangerTouche(TEXT("HotPoint.MenusPack.ChangerTouche"), TEXT("Développement : donne une touche à une fonction, comme la page Touches (fonction, nom de touche Unreal) ; rien n'est enregistré"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			if (Args.Num() > 1)
			{
				FName Echangee;
				const bool bFait = HotPointTouches::Changer(FName(*Args[0]), FKey(*Args[1]), &Echangee);
				HotPointTouches::AppliquerAuJoueur(Monde);
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : touche de %s = %s : %s%s"), *Args[0], *Args[1], bFait ? TEXT("faite") : TEXT("REFUSÉE"),
					Echangee.IsNone() ? TEXT("") : *FString::Printf(TEXT(" (échange avec %s)"), *Echangee.ToString()));
			}
		}));

	FAutoConsoleCommandWithWorld CommandeTouches(TEXT("HotPoint.MenusPack.Touches"), TEXT("Développement : écrit au journal la touche de chaque fonction du joueur"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			FString Texte;
			for (const FHotPointFonctionTouche& F : HotPointTouches::Fonctions())
			{
				Texte += FString::Printf(TEXT(" %s=%s"), *F.Cle.ToString(), *HotPointTouches::Touche(F.Cle).ToString());
			}
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const APawn* Pion = PC ? PC->GetPawn() : nullptr;
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : touches :%s | attente de touche : %s | joueur en %s"), *Texte, *FonctionCapturee(Monde).ToString(),
				Pion ? *Pion->GetActorLocation().ToCompactString() : TEXT("?"));
		}));

	FAutoConsoleCommandWithWorld CommandeEtat(TEXT("HotPoint.MenusPack.Etat"), TEXT("Écrit au journal l'état du menu du pack (contrôles sans fenêtre)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* Monde)
		{
			const UUserWidget* Maitre = WidgetMaitre(Monde);
			const UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
			const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			const UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : disponible %d | ouvert %d | type de menu %s | contenu %s | à l'écran %d | souris %d | pause %d | barres reliées %d"),
				UHotPointMenusPack::Disponible(Monde), UHotPointMenusPack::EstOuvert(Monde), *LireVariable(Instance, TEXT("CurrentMenuType")),
				*LireVariable(Maitre, TEXT("CurrentContent")).Right(60), Maitre && Maitre->IsInViewport(), PC && PC->bShowMouseCursor, Monde && Monde->IsPaused(),
				Etat ? Etat->Ecoutes.Num() : 0);
		}));
}

// ============================================================================================================
// L'écoute d'une barre
// ============================================================================================================

void UHotPointBarreReglage::SurGlissiere() {}
void UHotPointBarreReglage::SurChoix() {}
void UHotPointBarreReglage::SurSelection() {}
void UHotPointBarreReglage::SurBouton() {}

void UHotPointBarreReglage::ProcessEvent(UFunction* Function, void* Parms)
{
	// Le pack appelle notre fonction avec les paramètres de SON événement : on les lit d'après sa déclaration (nombre, nom ou indice)
	const TWeakObjectPtr<UFunction>* Signature = Function ? Signatures.Find(Function->GetFName()) : nullptr;
	const UFunction* S = Signature ? Signature->Get() : nullptr;
	if (!S || !Parms)
	{
		Super::ProcessEvent(Function, Parms);
		return;
	}
	// Les boutons d’action émettent aussi une sélection à leur construction.
	if (bSynchronisationBarres || (AffichagesRestants > 0 && (Cle.ToString().StartsWith(TEXT("Actions")) ||
		HotPointOptionsTC4::BarreVideoAjoutee(Cle) || Cle == TEXT("EchelleResolution")))) return;
	FString Texte;
	for (TFieldIterator<FProperty> It(S); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
	{
		It->ExportText_InContainer(0, Texte, Parms, Parms, this, PPF_None);
		break;
	}
	UWidget* W = Barre.Get();
	UWorld* Monde = W ? W->GetWorld() : nullptr;
	if (!Monde || (Texte.IsEmpty() && Function->GetFName() != TEXT("SurBouton")))
	{
		return;
	}
	if (CVarJournal.GetValueOnGameThread() != 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("TJ1 MENUS : la barre %s rend « %s » (événement %s)"), *Cle.ToString(), *Texte, *Function->GetName());
	}
	UHotPointMenusPack::EcrireDepuisLaBarre(Monde, Cle, Texte);
}

// ============================================================================================================
// Le menu
// ============================================================================================================

bool UHotPointMenusPack::Disponible(const UWorld* Monde)
{
	const UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	return Instance && CVarActif.GetValueOnGameThread() != 0 && Instance->FindFunction(TEXT("Display_MenuContent")) != nullptr;
}

bool UHotPointMenusPack::CaptureEnCours(const UWorld* Monde)
{
	return !FonctionCapturee(Monde).IsNone();
}

void UHotPointMenusPack::RecevoirTouche(UWorld* Monde, const FKey& Touche)
{
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
	if (!Etat || Etat->FonctionCapturee.IsNone())
	{
		return;
	}
	const FName Fonction = Etat->FonctionCapturee;
	Etat->FonctionCapturee = NAME_None;
	FName Echangee;
	// ÉCHAP annule ; la touche de l'interface (lettre du clavier du joueur) est ramenée à sa place avant d'être rangée
	if (Touche != EKeys::Escape && HotPointTouches::Changer(Fonction, HotPointTouches::ParPlace(Touche), &Echangee))
	{
		HotPointTouches::AppliquerAuJoueur(Monde);
		HotPointTouches::Enregistrer();
		UE_LOG(LogHotPoint, Display, TEXT("Touches du joueur : %s = %s%s"), *Fonction.ToString(), *HotPointTouches::Touche(Fonction).ToString(),
			Echangee.IsNone() ? TEXT("") : *FString::Printf(TEXT(" (échange avec %s)"), *Echangee.ToString()));
	}
	// le bouton de la barre redevient cliquable : pour le pack, un bouton déjà choisi ne répond plus
	for (const TObjectPtr<UHotPointBarreReglage>& E : Etat->Ecoutes)
	{
		UWidget* Barre = E ? E->Barre.Get() : nullptr;
		const FReglage* R = Barre ? Trouver(E->Cle) : nullptr;
		if (R && R->Genre == EGenre::Touche)
		{
			if (UUserWidget* Bouton = BoutonDeLaBarre(Barre))
			{
				TMap<FName, FString> Faux;
				for (TFieldIterator<FProperty> It(Bouton->FindFunction(TEXT("Set_Selected"))); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
				{
					Faux.Add(It->GetFName(), TEXT("False"));
				}
				Appeler(Bouton, TEXT("Set_Selected"), Faux);
			}
			EcrireVariable(Barre, TEXT("SelectedSwitcherButton"), TEXT("None"));
		}
	}
	RafraichirLesBarres(Monde);
}

void UHotPointMenusPack::Preparer(UWorld* Monde)
{
	// Le pack construit son widget maître à la première demande, avec une animation d'entrée pendant laquelle il refuse tout autre
	// écran : on le fait construire dès que le joueur est là, sur son écran « en jeu » (vide), pour que la pause réponde tout de suite
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
	if (!Etat || !Disponible(Monde) || WidgetMaitre(Monde) || !Monde->GetFirstPlayerController() || Monde->GetTimeSeconds() < Etat->ProchainePreparation)
	{
		return;
	}
	Etat->ProchainePreparation = Monde->GetTimeSeconds() + 3.0;
	// Quand le lanceur impose sa fenêtre (-windowed -ResX), les réglages d'affichage gardent ce que dit leur fichier : la page Image
	// montrerait un mode et une résolution faux. On y écrit donc, en mémoire, la fenêtre réelle. Jamais dans un contrôle sans fenêtre
	// (sa taille de rendu n'est pas celle d'un écran).
	if (!Etat->bFenetreLue && GEngine && GEngine->GameViewport && !FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen")))
	{
		Etat->bFenetreLue = true;
		UGameUserSettings* G = Affichage();
		const TSharedPtr<SWindow> Fenetre = GEngine->GameViewport->GetWindow();
		int32 Largeur = 0;
		if (G && Fenetre.IsValid() && (FParse::Param(FCommandLine::Get(), TEXT("windowed")) || FParse::Value(FCommandLine::Get(), TEXT("ResX="), Largeur)))
		{
			FVector2D Taille;
			GEngine->GameViewport->GetViewportSize(Taille);
			G->SetFullscreenMode(Fenetre->GetWindowMode());
			G->SetScreenResolution(FIntPoint(FMath::RoundToInt32(Taille.X), FMath::RoundToInt32(Taille.Y)));
		}
	}
	// sans cela, le pack montre d'abord son écran de démonstration « Ultimate Menu System, press any key » par-dessus le jeu
	EcrireVariable(Instance, TEXT("FirstInit"), TEXT("False"));
	Appeler(Instance, TEXT("Display_MenuContent"), { { TEXT("MenuType"), MenuEnJeu }, { TEXT("AnimationType"), TEXT("NewEnumerator0") } });
}

bool UHotPointMenusPack::Ouvrir(UWorld* Monde)
{
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	if (!Disponible(Monde) || !Monde->GetFirstPlayerController())
	{
		return false;
	}
	return Appeler(Instance, TEXT("Display_MenuContent"), { { TEXT("MenuType"), MenuPause }, { TEXT("AnimationType"), TEXT("NewEnumerator1") } });
}

bool UHotPointMenusPack::EstOuvert(const UWorld* Monde)
{
	const UUserWidget* Maitre = WidgetMaitre(Monde);
	if (!Maitre || !Maitre->IsInViewport())
	{
		return false;
	}
	const FString Type = LireVariable(Monde->GetGameInstance(), TEXT("CurrentMenuType"));
	return !Type.IsEmpty() && Type != MenuEnJeu;
}

bool UHotPointMenusPack::MontrerPage(UWorld* Monde, const FString& CheminDeClasse)
{
	UUserWidget* Maitre = WidgetMaitre(Monde);
	const UClass* Classe = LoadClass<UUserWidget>(nullptr, *CheminDeClasse);
	if (!Maitre || !Classe)
	{
		return false;
	}
	return Appeler(Maitre, TEXT("Load_Content_From_Class"), { { TEXT("PanelToLoad"), Classe->GetPathName() }, { TEXT("AnimationType"), TEXT("NewEnumerator1") } });
}

void UHotPointMenusPack::QuitterLeJeu(const UObject* Contexte)
{
	UWorld* Monde = Contexte ? Contexte->GetWorld() : nullptr;
	APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (UHotPointMenuPause* R = UHotPointMenuPause::De(Monde))
	{
		R->Enregistrer();
	}
	if (PC)
	{
		UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
	}
}

bool UHotPointMenusPack::Lire(const UWorld* Monde, FName Cle, double& Valeur)
{
	const FReglage* R = Trouver(Cle);
	if (!R)
	{
		return false;
	}
	Valeur = R->Lire(Monde);
	return true;
}

void UHotPointMenusPack::EcrireDepuisLaBarre(UWorld* Monde, FName Cle, const FString& Texte)
{
	const FReglage* R = Trouver(Cle);
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
	if (!R || !Etat)
	{
		return;
	}
	if (R->Genre == EGenre::Touche)
	{
		// un clic sur le bouton d'une touche : la prochaine touche (ou le prochain bouton de souris) sera la sienne
		Etat->FonctionCapturee = FName(*Cle.ToString().RightChop(7));
		Etat->FinCapture = FPlatformTime::Seconds() + 8.0;
		RafraichirLesBarres(Monde);
		return;
	}
	if (R->Genre == EGenre::Bouton)
	{
		if (Cle == TEXT("Bouton_ReinitialiserTouches"))
		{
			HotPointTouches::Reinitialiser();
			HotPointTouches::AppliquerAuJoueur(Monde);
			HotPointTouches::Enregistrer();
			RafraichirLesBarres(Monde);
		}
		return;
	}
	// Le constructeur du pack envoie « None » quand aucune action n’est sélectionnée.
	if (R->IndiceTC4 != INDEX_NONE && !Texte.IsNumeric()) return;
	double Valeur = FCString::Atod(*Texte);
	if (R->Genre == EGenre::Liste)
	{
		// la barre rend le rang du texte choisi (mesuré le 15/11 : « 5 », une seconde après le clic sur la flèche) ; si une autre
		// version du pack rendait le texte lui-même, on retrouve son rang dans nos textes
		const TArray<FString> Textes = R->Options(Monde);
		if (Texte.IsNumeric())
		{
			Valeur = FCString::Atoi(*Texte);
		}
		else
		{
			Valeur = -1.0;
			for (int32 i = 0; i < Textes.Num(); ++i)
			{
				if (Texte.Contains(Textes[i]))
				{
					Valeur = i;
					break;
				}
			}
		}
		if (!Textes.IsValidIndex(FMath::RoundToInt32(Valeur)))
		{
			return;
		}
	}
	if (R->Genre == EGenre::Choix && !Texte.IsNumeric()) return;
	// Le pack peut renvoyer en différé la position du curseur, borné à 50 %.
	// Ne pas transformer le préréglage Ultra performance en mode Performance.
	if (Cle == TEXT("EchelleResolution") && FMath::IsNearlyEqual(
		FMath::Clamp(R->Lire(Monde), 50., 100.), FMath::Clamp(Valeur, 50., 100.), .001)) return;
	if (R->Genre != EGenre::Glissiere && FMath::IsNearlyEqual(R->Lire(Monde), Valeur, .001)) return;
	Ecrire(Monde, Cle, Valeur);
}

bool UHotPointMenusPack::Ecrire(UWorld* Monde, FName Cle, double Valeur)
{
	const FReglage* R = Trouver(Cle);
	if (!R || !Monde || !FMath::IsFinite(Valeur))
	{
		return false;
	}
	if (R->IndiceTC4 != INDEX_NONE)
	{
		const bool bEcrit = FMath::IsFinite(Valeur) && HotPointOptionsTC4::ChangerBarre(R->IndiceTC4, FMath::RoundToInt32(Valeur));
		RafraichirLesBarres(Monde);
		return bEcrit;
	}
	R->Ecrire(Monde, Valeur);
	RafraichirLesBarres(Monde);
	if (HotPointAgrandissement::HorsEcran() || Cle == TEXT("ModeFenetre") || Cle == TEXT("Resolution") || Cle == TEXT("ActionsFenetre")) return true;
	// enregistré peu après le dernier changement (une glissière en envoie beaucoup)
	if (UGameInstance* Instance = Monde->GetGameInstance())
	{
		if (UHotPointMenusPackEtat* Etat = Instance->GetSubsystem<UHotPointMenusPackEtat>())
		{
			TWeakObjectPtr<UWorld> Faible(Monde);
			Monde->GetTimerManager().SetTimer(Etat->Enregistrement, FTimerDelegate::CreateLambda([Faible]()
			{
				if (UHotPointMenuPause* M = UHotPointMenuPause::De(Faible.Get()))
				{
					M->Enregistrer();
				}
			}), 0.4f, false);
		}
	}
	return true;
}

namespace
{
	/** Relie les barres « HP_<Clé> » de cet écran et des écrans qu'il contient (les onglets) ; rend le nombre de barres nouvelles */
	int32 RelierLesBarres(UUserWidget* Ecran, UHotPointMenusPackEtat* Etat, UWorld* Monde, int32 Profondeur = 0)
	{
		if (!Ecran || !Ecran->WidgetTree || Profondeur > 4)
		{
			return 0;
		}
		const bool bOngletCree = HotPointOptionsTC4::CompleterPanneau(Ecran);
		int32 Reliees = 0;
		TArray<UWidget*> Tous;
		Ecran->WidgetTree->GetAllWidgets(Tous);
		if (bOngletCree)
		{
			// Le constructeur d’onglets a déjà initialisé les barres de la page Image.
			for (UWidget* W : Tous)
			{
				if (!W) continue;
				const FString Nom = W->GetName();
				const auto* R = Nom.StartsWith(TEXT("HP_")) ? Trouver(*Nom.RightChop(3)) : nullptr;
				if (!Nom.StartsWith(TEXT("TitreTC4_")) && (!R || (R->IndiceTC4 == INDEX_NONE &&
					!HotPointOptionsTC4::BarreVideoAjoutee(R->Cle)))) continue;
				Appeler(W, TEXT("On_WidgetConstructed"));
				W->SetRenderOpacity(1.f);
				if (UUserWidget* B = Cast<UUserWidget>(W))
					if (UWidget* Racine = B->GetRootWidget()) Racine->SetRenderOpacity(1.f);
			}
		}
		for (UWidget* W : Tous)
		{
			const FString Nom = W ? W->GetName() : FString();
			const FReglage* R = Nom.StartsWith(TEXT("HP_")) ? Trouver(FName(*Nom.RightChop(3))) : nullptr;
			if (!R)
			{
				// un écran dans l'écran (panneau à onglets) : ses barres aussi
				if (UUserWidget* Enfant = Cast<UUserWidget>(W))
				{
					if (!Enfant->GetClass()->GetName().StartsWith(TEXT("WB_SingleSettingBar")))
					{
						Reliees += RelierLesBarres(Enfant, Etat, Monde, Profondeur + 1);
					}
				}
				continue;
			}
			if (Etat->Ecoutes.ContainsByPredicate([W](const TObjectPtr<UHotPointBarreReglage>& E) { return E && E->Barre.Get() == W; }))
			{
				continue;
			}
			UHotPointBarreReglage* Ecoute = NewObject<UHotPointBarreReglage>(Etat);
			Ecoute->Cle = R->Cle;
			Ecoute->Barre = W;
			const TPair<const TCHAR*, const TCHAR*> Liens[] = { { TEXT("OnSliderValueChanged"), TEXT("SurGlissiere") }, { TEXT("OnSwitchButtonSelected"), TEXT("SurChoix") },
				{ TEXT("OnSelectionChanged"), TEXT("SurSelection") }, { TEXT("OnClicked"), TEXT("SurBouton") } };
			for (const TPair<const TCHAR*, const TCHAR*>& Lien : Liens)
			{
				// une glissière n'écoute que sa glissière, une barre à choix que ses boutons, une liste que ses flèches
				const EGenre Ecoute_Genre = FCString::Strcmp(Lien.Value, TEXT("SurGlissiere")) == 0 ? EGenre::Glissiere
					: (FCString::Strcmp(Lien.Value, TEXT("SurChoix")) == 0 ? EGenre::Choix : (FCString::Strcmp(Lien.Value, TEXT("SurBouton")) == 0 ? EGenre::Bouton : EGenre::Liste));
				// une barre de touche est une barre à choix d'un seul bouton
				const EGenre Voulu = R->Genre == EGenre::Touche ? EGenre::Choix : R->Genre;
				if (Ecoute_Genre != Voulu)
				{
					continue;
				}
				if (const FMulticastDelegateProperty* P = CastField<FMulticastDelegateProperty>(W->GetClass()->FindPropertyByName(FName(Lien.Key))))
				{
					FScriptDelegate D;
					D.BindUFunction(Ecoute, FName(Lien.Value));
					P->AddDelegate(MoveTemp(D), W);
					Ecoute->Signatures.Add(FName(Lien.Value), P->SignatureFunction);
				}
			}
			// le pack finit de construire ses barres après son écran : la valeur est posée tout de suite, puis reposée deux fois
			Ecoute->AffichagesRestants = 3;
			Etat->Ecoutes.Add(Ecoute);
			++Reliees;
		}
		return Reliees;
	}
}

void UHotPointMenusPack::BrancherPanneau(UUserWidget* Panneau)
{
	UWorld* Monde = Panneau ? Panneau->GetWorld() : nullptr;
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
	if (!Etat)
	{
		return;
	}
	const int32 Reliees = RelierLesBarres(Panneau, Etat, Monde);
	UE_LOG(LogHotPoint, Log, TEXT("Menus du pack : écran %s, %d barres reliées à nos réglages"), *Panneau->GetClass()->GetName(), Reliees);
}

int32 UHotPointMenusPack::SecondesFenetre()
{
	return ApercuFenetre.Fin ? FMath::Clamp(FMath::CeilToInt32(ApercuFenetre.Fin - FPlatformTime::Seconds()), 0, 15) : 0;
}

void UHotPointMenusPack::SuivreFenetre(UWorld* Monde)
{
	if (ApercuFenetre.Fin && (FPlatformTime::Seconds() >= ApercuFenetre.Fin || !EstOuvert(Monde)))
	{
		FinirApercu(false);
		RafraichirLesBarres(Monde);
	}
}

void UHotPointMenusPack::Suivre(UWorld* Monde, float DeltaTime)
{
	UGameInstance* Instance = Monde ? Monde->GetGameInstance() : nullptr;
	UHotPointMenusPackEtat* Etat = Instance ? Instance->GetSubsystem<UHotPointMenusPackEtat>() : nullptr;
	if (!Etat)
	{
		return;
	}
	Etat->ProchainSuivi -= DeltaTime;
	if (Etat->ProchainSuivi > 0.f)
	{
		return;
	}
	Etat->ProchainSuivi = 0.1f;
	if (!Etat->FonctionCapturee.IsNone() && (FPlatformTime::Seconds() > Etat->FinCapture || !EstOuvert(Monde)))
	{
		RecevoirTouche(Monde, EKeys::Escape);
	}
	const bool bMenuOuvert = EstOuvert(Monde);
	HotPointOptionsTC4::SuivreOuverture(bMenuOuvert);
	if (!bMenuOuvert)
	{
		return;
	}
	// Les onglets d'une page (Affichage, Qualité) sont des écrans que le pack construit lui-même, sans prévenir : on relie leurs
	// barres en regardant la page affichée dix fois par seconde tant que le menu est ouvert.
	Etat->Ecoutes.RemoveAll([](const TObjectPtr<UHotPointBarreReglage>& E) { return !E || !E->Barre.IsValid(); });
	UUserWidget* Page = PageAffichee(Monde);
	if (Page && Page->WidgetTree && Page != Etat->PauseHabillee.Get() && Page->GetClass()->GetFName() == TEXT("WB_PauseMenu_C"))
	{
		HabillerPause(Page);
		Etat->PauseHabillee = Page;
	}
	const int32 Reliees = RelierLesBarres(Page, Etat, Monde);
	UWidget* Focus = nullptr;
	if (const auto* Maitre = WidgetMaitre(Monde))
		if (const auto* P = FindFProperty<FObjectPropertyBase>(Maitre->GetClass(), TEXT("FocusedNavigable")))
			Focus = Cast<UWidget>(P->GetObjectPropertyValue_InContainer(Maitre));
	bool bStyle = Reliees > 0;
	for (const auto& Ecoute : Etat->Ecoutes)
	{
		if (UWidget* W = Ecoute->Barre.Get())
		{
			if (W->IsHovered()) Focus = W;
			bStyle |= Ecoute->AffichagesRestants == 1;
		}
	}
	HotPointHabillageMenu::Suivre(Page, Focus, bStyle);
	if (Reliees > 0)
	{
		UE_LOG(LogHotPoint, Log, TEXT("Menus du pack : page affichée, %d barres de plus reliées à nos réglages"), Reliees);
	}
	for (const TObjectPtr<UHotPointBarreReglage>& E : Etat->Ecoutes)
	{
		UWidget* W = E ? E->Barre.Get() : nullptr;
		const FReglage* R = (W && E->AffichagesRestants > 0) ? Trouver(E->Cle) : nullptr;
		if (R)
		{
			if (R->Genre == EGenre::Choix && R->Lire(Monde) < 0 && E->AffichagesRestants == 3)
			{
				--E->AffichagesRestants;
				continue;
			}
			--E->AffichagesRestants;
			Afficher(W, *R, Monde);
		}
	}
}
