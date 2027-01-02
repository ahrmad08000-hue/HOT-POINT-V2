#include "UI/HotPointOptionsTC4.h"
#include "UI/HotPointAgrandissement.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"

#include "Camera/CameraActor.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/PlanarReflection.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "SceneView.h"
#include "UI/HotPointEcranLobby.h"
#include "UI/HotPointMenusPack.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace HotPointOptionsTC4
{
namespace Detail
{
	enum EChoix
	{
		Volumes, Matieres, Reflets, Air, Profondeur, Confort, Vitesse, Angle, Mouvement,
		Vibrations, Impact, Lecture, Reprise, Frein, Gaz, CentreVolant, SeuilPedales, Musique, Rendu, Halo, Bords, Grain, Lentille, Chargement, Luminosite, Nombre
	};
	struct FLigne
	{
		const TCHAR* Cle;
		const TCHAR* Nom;
		const TCHAR* Aide;
		int32 Defaut;
		TArray<FString> Niveaux;
	};
	const FLigne* Lignes()
	{
		static const TArray<FString> Intensites = { TEXT("Sans"), TEXT("25 %"), TEXT("50 %"), TEXT("75 %"), TEXT("100 %") };
		static const TArray<FString> OuiNon = { TEXT("Non"), TEXT("Oui") };
		static const TArray<FString> Actions = { TEXT("Défaut"), TEXT("Annuler"), TEXT("Appliquer") };
		static const FLigne Liste[] = {
			{ TEXT("Volumes"), TEXT("Éclairage volumétrique"), TEXT("Lumière dans la brume. La qualité élevée demande plus de calcul."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("Bas"), TEXT("Élevé") } },
			{ TEXT("Matieres"), TEXT("Matériaux physiques · PBR"), TEXT("Détail des matériaux et reflets du métal brossé selon les variantes disponibles."), 0,
			  { TEXT("Auto"), TEXT("Éco"), TEXT("Standard"), TEXT("Élevé") } },
			{ TEXT("Reflets"), TEXT("Réflexions planes"), TEXT("Résolution des surfaces réfléchissantes de la scène. Coût élevé."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("50 %"), TEXT("100 %") } },
			{ TEXT("Air"), TEXT("Perspective atmosphérique"), TEXT("Profondeur colorée du lointain. La météo reste identique."), 0,
			  { TEXT("Auto"), TEXT("Légère"), TEXT("Normale"), TEXT("Forte") } },
			{ TEXT("Profondeur"), TEXT("Profondeur de champ · DOF"), TEXT("Flou cinématographique en vidéo 3D ou derrière la pause. La reprise reste nette."), 0,
			  { TEXT("Auto"), TEXT("Sans"), TEXT("Cinéma"), TEXT("Avec pause") } },
			{ TEXT("Confort"), TEXT("Mode confort"), TEXT("Coupe le zoom de vitesse, le flou, les secousses et les arrêts sur impact."), 0, OuiNon },
			{ TEXT("Camera"), TEXT("Champ de vision dynamique"), TEXT("Amplitude du changement de champ avec la vitesse."), 4, Intensites },
			{ TEXT("Suivi"), TEXT("Suivi du dérapage"), TEXT("Aide à regarder la sortie d’un virage."), 4, Intensites },
			{ TEXT("Flou"), TEXT("Flou de mouvement"), TEXT("Intensité du flou appliqué en fin de vue."), 4, Intensites },
			{ TEXT("Secousses"), TEXT("Secousses de caméra"), TEXT("Intensité des réactions aux chocs."), 4, Intensites },
			{ TEXT("ArretImpact"), TEXT("Arrêt visuel sur impact"), TEXT("Accent bref sur les impacts importants."), 4, Intensites },
			{ TEXT("Contraste"), TEXT("Contraste du compteur"), TEXT("Ajoute un fond de lecture sous les instruments."), 0, OuiNon },
			{ TEXT("Relance"), TEXT("Indication de relance"), TEXT("Signale le retour en ligne après une dérive maîtrisée."), 1, OuiNon },
			{ TEXT("FreinDerive"), TEXT("Dérapage au coup de frein"), TEXT("Ajoute ce geste au frein à main."), 0, OuiNon },
			{ TEXT("DoubleGaz"), TEXT("Dérapage au double appui"), TEXT("Deux pressions sur l’accélérateur pour amorcer la glisse."), 0, OuiNon },
			{ TEXT("CentreVolant"), TEXT("Zone morte du volant"), TEXT("Augmenter si la voiture tourne seule quand le stick gauche est centré."), 1,
			  { TEXT("5 %"), TEXT("12 %"), TEXT("20 %") } },
			{ TEXT("SeuilPedales"), TEXT("Zone morte des gâchettes"), TEXT("Ignore une pression résiduelle sur le frein et l’accélérateur."), 1,
			  { TEXT("0 %"), TEXT("3 %"), TEXT("10 %") } },
			{ TEXT("Musique"), TEXT("Volume de la musique"), TEXT("Salon, conduite et poursuite. Les sirènes restent audibles."), 4, Intensites },
			{ TEXT("Etalonnage"), TEXT("Palette de la ville"), TEXT("Aperçu de la lumière et du contraste en jeu. Le compteur garde ses couleurs."), 0,
			  { TEXT("Actuelle"), TEXT("Naturelle"), TEXT("Cinéma") } },
			{ TEXT("Halo"), TEXT("Halo lumineux"), TEXT("Dose la lumière qui déborde des phares et des néons."), 4, Intensites },
			{ TEXT("Vignette"), TEXT("Vignettage"), TEXT("Atténue ou rétablit les bords sombres de l’image."), 4, Intensites },
			{ TEXT("Grain"), TEXT("Grain de pellicule"), TEXT("Ajoute une texture fine aux zones peu éclairées."), 0, Intensites },
			{ TEXT("Lentille"), TEXT("Reflets d’objectif"), TEXT("Règle les éclats lumineux visibles face au soleil."), 4, Intensites },
			{ TEXT("MusiqueChargement"), TEXT("Musique en entrée de ville"), TEXT("Prolonge le thème du QG pendant la préparation de la manche. Suit le volume musical."), 1, OuiNon },
			{ TEXT("Luminosite"), TEXT("Luminosité"), TEXT("Ajuste la clarté de la scène, sans modifier l’interface."), 2,
			  { TEXT("80 %"), TEXT("90 %"), TEXT("100 %"), TEXT("110 %"), TEXT("120 %") } },
			{ TEXT("ActionsRendu"), TEXT("Lumière et rendu"), TEXT("Rétablir, annuler ou valider les réglages de lumière et de rendu."), -1, Actions },
			{ TEXT("ActionsConduite"), TEXT("Caméra et conduite"), TEXT("Règle les deux sections de caméra et de conduite."), -1, Actions },
			{ TEXT("ActionsMusique"), TEXT("Musique"), TEXT("Rétablir, annuler ou valider le volume musical."), -1, Actions }
		};
		static_assert(UE_ARRAY_COUNT(Liste) == Nombre + 3);
		return Liste;
	}

	constexpr const TCHAR* Section = TEXT("HotPoint.ImageEtConfort");
	struct FChoix
	{
		int32 V[Nombre]{};
		FChoix()
		{
			for (int32 I = 0; I < Nombre; ++I) V[I] = Lignes()[I].Defaut;
		}
		void Charger()
		{
			for (int32 I = 0; I < Nombre; ++I)
			{
				int32 Entree = 0;
				if (GConfig->GetInt(Section, Lignes()[I].Cle, Entree, GGameUserSettingsIni) &&
					Lignes()[I].Niveaux.IsValidIndex(Entree)) V[I] = Entree;
			}
		}
		void Sauver() const
		{
			for (int32 I = 0; I < Nombre; ++I)
				GConfig->SetInt(Section, Lignes()[I].Cle, V[I], GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		float Course(float Brut, EChoix Axe) const
		{
			if (!FMath::IsFinite(Brut)) return 0.f;
			constexpr float Stick[] = { .05f, .12f, .20f };
			constexpr float Pedales[] = { 0.f, .03f, .10f };
			const bool bStick = Axe == CentreVolant;
			const float Seuil = bStick ? Stick[V[CentreVolant]] : Pedales[V[SeuilPedales]];
			const float Amplitude = bStick ? FMath::Abs(Brut) : Brut;
			const float CourseUtile = FMath::Clamp((Amplitude - Seuil) / (1.f - Seuil), 0.f, 1.f);
			return bStick && Brut < 0.f ? -CourseUtile : CourseUtile;
		}
		float Intensite(EChoix I) const
		{
			return V[Confort] && I != Angle ? 0.f : V[I] * .25f;
		}
	};
	FChoix& Actifs()
	{
		static FChoix Choix;
		static bool bLu = false;
		if (!bLu && !GIsEditor && GConfig && !GGameUserSettingsIni.IsEmpty())
		{
			Choix.Charger();
			bLu = true;
		}
		return Choix;
	}

	// Priorité du joueur, inférieure à la ligne de commande. Auto libère seulement notre valeur.
	void Regler(const TCHAR* Nom, bool bAuto, int32 Valeur)
	{
		static const FName Etiquette(TEXT("HotPointTC4"));
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Nom))
		{
			if (bAuto) Var->Unset(ECVF_SetByGameSetting, Etiquette);
			else Var->Set(Valeur, ECVF_SetByGameSetting, Etiquette);
		}
	}
	void AppliquerQualite()
	{
		const int32* V = Actifs().V;
		const int32 Volume = V[Volumes];
		Regler(TEXT("r.VolumetricFog"), !Volume, Volume >= 2 ? 1 : 0);
		Regler(TEXT("r.VolumetricFog.GridPixelSize"), Volume < 2, Volume == 2 ? 16 : 8);
		Regler(TEXT("r.VolumetricFog.GridSizeZ"), Volume < 2, Volume == 2 ? 64 : 128);
		// UE 5.9, BaseScalability.ini : Low = 0, Medium = 2, High = 1.
		const int32 Materiau[] = { 0, 0, 2, 1 };
		Regler(TEXT("r.MaterialQualityLevel"), !V[Matieres], Materiau[V[Matieres]]);
		Regler(TEXT("r.AnisotropicMaterials"), !V[Matieres], V[Matieres] == 3 ? 1 : 0);
		Regler(TEXT("r.DepthOfFieldQuality"), !V[Profondeur], V[Profondeur] >= 2 ? 2 : 0);
	}

	struct FPlan
	{
		int32 Resolution;
		bool bVisible;
	};
	struct FSceneLocale
	{
		TWeakObjectPtr<UWorld> Monde;
		TMap<TWeakObjectPtr<USkyAtmosphereComponent>, float> Ciels;
		TMap<TWeakObjectPtr<UExponentialHeightFogComponent>, bool> Brumes;
		TMap<TWeakObjectPtr<UPlanarReflectionComponent>, FPlan> Plans;
		bool bCoupe = false;

		void Recenser(UWorld* W)
		{
			if (Monde != W)
			{
				Monde = W;
				Ciels.Reset();
				Brumes.Reset();
				Plans.Reset();
			}
			for (auto It = Brumes.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			for (TActorIterator<AExponentialHeightFog> It(W); It; ++It)
			{
				auto* C = It->FindComponentByClass<UExponentialHeightFogComponent>();
				if (C && !Brumes.Contains(C)) Brumes.Add(C, C->bEnableVolumetricFog);
			}
			for (auto It = Ciels.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			for (auto It = Plans.CreateIterator(); It; ++It)
				if (!It.Key().IsValid()) It.RemoveCurrent();
			const IConsoleVariable* Coupe = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AllowGlobalClipPlane"));
			bCoupe = Coupe && Coupe->GetInt() != 0;
			for (TActorIterator<ASkyAtmosphere> It(W); It; ++It)
			{
				USkyAtmosphereComponent* C = It->GetComponent();
				if (C && !Ciels.Contains(C)) Ciels.Add(C, C->AerialPespectiveViewDistanceScale);
			}
			for (TActorIterator<APlanarReflection> It(W); It; ++It)
			{
				UPlanarReflectionComponent* C = It->GetPlanarReflectionComponent();
				if (C && !Plans.Contains(C)) Plans.Add(C, FPlan{ C->ScreenPercentage, C->IsVisible() });
			}
		}
		void Appliquer() const
		{
			const int32* V = Actifs().V;
			const float Echelle[] = { 1.f, .75f, 1.f, 1.35f };
			for (const auto& Paire : Brumes)
				if (auto* C = Paire.Key.Get()) C->SetVolumetricFog(V[Volumes] == 0 ? Paire.Value : V[Volumes] > 1);
			// Le ciel de la ville peut employer le voile de distance à la place de SkyAtmosphere.
			if (auto* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("HotPoint.Lumiere.Air")))
			{
				const FName Etiquette(TEXT("HotPointTC4"));
				if (Ciels.IsEmpty() && !Brumes.IsEmpty() && V[Air])
					Var->Set(Echelle[V[Air]], ECVF_SetByGameSetting, Etiquette);
				else Var->Unset(ECVF_SetByGameSetting, Etiquette);
			}
			for (const auto& Paire : Ciels)
			{
				if (USkyAtmosphereComponent* C = Paire.Key.Get())
					C->SetAerialPespectiveViewDistanceScale(Paire.Value * Echelle[V[Air]]);
			}
			for (const auto& Paire : Plans)
			{
				if (UPlanarReflectionComponent* C = Paire.Key.Get())
				{
					const int32 Mode = V[Reflets];
					const int32 Taille = Mode >= 2 && bCoupe ? (Mode == 2 ? 50 : 100) : Paire.Value.Resolution;
					if (C->ScreenPercentage != Taille)
					{
						C->ScreenPercentage = Taille;
						C->MarkRenderStateDirty();
					}
					C->SetVisibility(Paire.Value.bVisible && Mode != 1);
				}
			}
		}
	};

	// Les pages du pack sont recréées à chaque ouverture et à chaque changement d’onglet.
	struct FMenu
	{
		FSceneLocale Scene;
		FChoix Avant;
		int32 Dernier[3] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
		bool bOuvert = false;
		float ProchaineScene = 0.f;

		bool Disponible(int32 I) const
		{
			if (I == Reflets) return Scene.bCoupe && !Scene.Plans.IsEmpty();
			if (I == Air) return !Scene.Ciels.IsEmpty() || !Scene.Brumes.IsEmpty();
			return !(Actifs().V[Confort] && (I == Vitesse || I == Mouvement || I == Vibrations || I == Impact));
		}
		FText Aide(int32 I) const
		{
			if (I == Reflets && !Scene.bCoupe) return FText::FromString(TEXT("Indisponible · le projet doit activer le plan de coupe global et recompiler les shaders."));
			if (I == Reflets && Scene.Plans.IsEmpty()) return FText::FromString(TEXT("Aucune surface de réflexion plane dans cette scène."));
			if (I == Air && Scene.Ciels.IsEmpty() && Scene.Brumes.IsEmpty()) return FText::FromString(TEXT("Le ciel atmosphérique est absent de cette scène."));
			if (!Disponible(I)) return FText::FromString(TEXT("Neutralisé par le mode confort."));
			return FText::FromString(Lignes()[I].Aide);
		}
	};
	FMenu& Menu()
	{
		static FMenu M;
		return M;
	}
	enum EPage { Image, Jeu, Son };
	EPage Page(int32 I)
	{
		if (I == Musique || I == Chargement) return Son;
		return I <= Profondeur || I >= Rendu ? Image : Jeu;
	}

	// Les champs des structures Blueprint portent un suffixe généré différent selon la version du pack.
	template<typename T>
	T* Champ(UStruct* Type, const TCHAR* Nom)
	{
		for (TFieldIterator<T> It(Type); It; ++It)
			if (It->GetName().StartsWith(Nom)) return *It;
		return nullptr;
	}

	bool Remplir(UUserWidget* Barre, const FLigne& Ligne, int32 Valeur)
	{
		auto* Style = FindFProperty<FStructProperty>(Barre->GetClass(), TEXT("SettingBar"));
		auto* Etiquette = Style ? Champ<FStructProperty>(Style->Struct, TEXT("LabelSettings_")) : nullptr;
		auto* Texte = Etiquette ? Champ<FTextProperty>(Etiquette->Struct, TEXT("Text_")) : nullptr;
		auto* Liste = FindFProperty<FArrayProperty>(Barre->GetClass(), TEXT("SwitcherButtons"));
		auto* Bouton = Liste ? CastField<FStructProperty>(Liste->Inner) : nullptr;
		if (!Texte || !Bouton) return false;
		Texte->SetPropertyValue_InContainer(Etiquette->ContainerPtrToValuePtr<void>(Style->ContainerPtrToValuePtr<void>(Barre)),
			FText::FromString(Ligne.Nom));
		if (Ligne.Niveaux.IsEmpty()) return true;
		auto* Cle = Champ<FNameProperty>(Bouton->Struct, TEXT("ButtonName_"));
		auto* Libelle = Champ<FTextProperty>(Bouton->Struct, TEXT("LabelText_"));
		auto* Selection = Champ<FBoolProperty>(Bouton->Struct, TEXT("Selected?"));
		auto* Actif = Champ<FBoolProperty>(Bouton->Struct, TEXT("IsEnabled?"));
		if (!Cle || !Libelle || !Selection || !Actif) return false;
		FScriptArrayHelper Choix(Liste, Liste->ContainerPtrToValuePtr<void>(Barre));
		Choix.Resize(Ligne.Niveaux.Num());
		for (int32 J = 0; J < Choix.Num(); ++J)
		{
			uint8* B = Choix.GetRawPtr(J);
			if (J > 0) Bouton->CopyCompleteValue(B, Choix.GetRawPtr(0));
			Cle->SetPropertyValue_InContainer(B, FName(*FString::FromInt(J)));
			Libelle->SetPropertyValue_InContainer(B, FText::FromString(Ligne.Niveaux[J]).ToUpper());
			Selection->SetPropertyValue_InContainer(B, J == Valeur);
			Actif->SetPropertyValue_InContainer(B, true);
		}
		return true;
	}
}
bool ModeConfort() { return Detail::Actifs().V[Detail::Confort] != 0; }
bool MusiqueChargement() { return Detail::Actifs().V[Detail::Chargement] != 0; }
float VolumeMusique() { return Detail::Actifs().V[Detail::Musique] * .25f; }
float Flou() { return Detail::Actifs().Intensite(Detail::Mouvement); }
float Camera() { return Detail::Actifs().Intensite(Detail::Vitesse); }
float Suivi() { return Detail::Actifs().Intensite(Detail::Angle); }
float Secousses() { return Detail::Actifs().Intensite(Detail::Vibrations); }
float ArretImpact() { return Detail::Actifs().Intensite(Detail::Impact); }
bool Contraste() { return Detail::Actifs().V[Detail::Lecture] != 0; }
bool Relance() { return Detail::Actifs().V[Detail::Reprise] != 0; }
bool FreinDerive() { return Detail::Actifs().V[Detail::Frein] != 0; }
bool DoubleGaz() { return Detail::Actifs().V[Detail::Gaz] != 0; }

float DirectionManette(float Brut) { return Detail::Actifs().Course(Brut, Detail::CentreVolant); }
float PedaleManette(float Brut) { return Detail::Actifs().Course(Brut, Detail::SeuilPedales); }

int32 NombreBarres() { return Detail::Nombre + 3; }
const TCHAR* CleBarre(int32 I) { return Detail::Lignes()[I].Cle; }
int32 ValeurBarre(int32 I) { return I < Detail::Nombre ? Detail::Actifs().V[I] : -1; }

void ActualiserBarre(UWidget* W, int32 I)
{
	using namespace Detail;
	W->SetIsEnabled(Menu().Disponible(I));

}

bool ChangerBarre(int32 I, int32 Valeur)
{
	using namespace Detail;
	if (I < 0 || I >= NombreBarres() || !Lignes()[I].Niveaux.IsValidIndex(Valeur) || !Menu().Disponible(I)) return false;
	FChoix& Choix = Actifs();
	if (I < Nombre)
	{
		if (Choix.V[I] == Valeur) return true;
		Choix.V[I] = Valeur;
		Menu().Dernier[Page(I)] = I;
	}
	else
	{
		// Chaque rangée d’actions ne touche que les réglages ajoutés sur sa page.
		for (int32 J = 0; J < Nombre; ++J)
		{
			if (Page(J) != I - Nombre) continue;
			if (Valeur == 0) Choix.V[J] = Lignes()[J].Defaut;
			else if (Valeur == 1) Choix.V[J] = Menu().Avant.V[J];
			else Menu().Avant.V[J] = Choix.V[J];
		}
	}
	if (I <= Profondeur || I == Nombre + Image)
	{
		AppliquerQualite();
		Menu().Scene.Appliquer();
	}
	if (I >= Nombre && Valeur == 2 && !HotPointAgrandissement::HorsEcran() && !GIsEditor && GConfig && !GGameUserSettingsIni.IsEmpty()) Menu().Avant.Sauver();
	return true;
}

namespace Detail
{
	struct FVideo
	{
		const TCHAR* Cle;
		const TCHAR* Nom;
		const TCHAR* Aide;
		TArray<FString> Niveaux;
		bool bQualite = false;
	};

	const TArray<FVideo>& Video()
	{
		using namespace HotPointAgrandissement;
		static const TArray<FVideo> Liste = {
			{ TEXT("ModeFenetre"), TEXT("Mode de fenêtre"), TEXT("Change la présentation de l’écran. Coût faible."), {} },
			{ TEXT("Resolution"), TEXT("Résolution"), TEXT("Une image plus grande demande plus de calcul. Coût fort."), {} },
			{ TEXT("EchelleResolution"), TEXT("Échelle de résolution"), TEXT("Ajuste la définition 3D et quitte le mode dynamique. Coût fort."), {} },
			{ TEXT("SynchroVerticale"), TEXT("Synchronisation verticale"), TEXT("Évite les déchirures. Retard possible. Coût faible."), {} },
			{ TEXT("ActionsFenetre"), TEXT("Nouvel affichage"), TEXT("Sans confirmation, le jeu revient au réglage précédent après 15 s."), {TEXT("Annuler"), TEXT("Garder")} },
			{ TEXT("LimiteImages"), TEXT("Limite d’images/s"), TEXT("Réduit la consommation en plafonnant le débit. Coût faible."), Limites() },
			{ TEXT("ModeTSR"), TEXT("Agrandissement · TSR"), TEXT("Natif, Qualité, Équilibré, Performance ou Ultra performance (33 %). Coût fort en natif."), Modes() },
			{ TEXT("ResolutionDynamique"), TEXT("Cible dynamique · i/s"), TEXT("Adapte la définition 3D pour viser ce débit. Coût moyen."), Cibles() },
			{ TEXT("QualiteGenerale"), TEXT("Qualité générale"), TEXT("Règle tous les niveaux. Cinéma privilégie les captures. Coût fort."), Niveaux(), true },
			{ TEXT("QualiteEclairage"), TEXT("Éclairage"), TEXT("Lumière indirecte sans Lumen en Bas, allégée en Moyen. Coût fort."), Niveaux(), true },
			{ TEXT("QualiteReflets"), TEXT("Reflets"), TEXT("Affiche davantage de détails dans les vitres et les flaques. Coût fort."), Niveaux(), true },
			{ TEXT("QualiteTextures"), TEXT("Textures"), TEXT("Précision des surfaces selon la mémoire disponible. Coût moyen."), Niveaux(), true },
			{ TEXT("QualiteOmbres"), TEXT("Ombres"), TEXT("Finesse et portée des ombres. Coût fort."), Niveaux(), true },
			{ TEXT("QualiteEffets"), TEXT("Effets visuels"), TEXT("Détail des effets et particules. Coût moyen."), Niveaux(), true },
			{ TEXT("QualitePostTraitement"), TEXT("Post-traitement"), TEXT("Qualité des effets après le rendu. Coût moyen."), Niveaux(), true },
			{ TEXT("QualiteAntiCrenelage"), TEXT("Anticrénelage"), TEXT("Stabilise les contours en mouvement. Coût moyen."), Niveaux(), true },
			{ TEXT("QualiteFeuillage"), TEXT("Végétation"), TEXT("Densité de l’herbe décorative. Coût moyen."), Niveaux(), true },
			{ TEXT("DistanceAffichage"), TEXT("Détail à distance"), TEXT("Détail du décor au loin. Coût moyen."), Niveaux(), true },
			{ TEXT("QualiteMatieres"), TEXT("Matières"), TEXT("Finesse des surfaces et de leurs nuances. Coût moyen."), Niveaux(), true },
			{ TEXT("QualiteTerrain"), TEXT("Terrain"), TEXT("Détail des paysages du moteur. Coût moyen."), Niveaux(), true }
		};
		return Liste;
	}

	void AjouterVideo(UUserWidget* Panneau, UUserWidget* Modele, UPanelWidget* Liste, bool bQualite)
	{
		UWidgetTree* Arbre = Panneau->WidgetTree;
		for (const auto& Ligne : Video())
		{
			if (Ligne.bQualite != bQualite || Ligne.Niveaux.IsEmpty()) continue;
			if (FName(Ligne.Cle) == TEXT("ResolutionDynamique") && !HotPointAgrandissement::Disponible(Ligne.Cle)) continue;
			const FName Nom(*(FString(TEXT("HP_")) + Ligne.Cle));
			UWidget* Ancien = Arbre->FindWidget(Nom);
			// Les boutons d'origine sont déjà construits. Remplacer uniquement la barre transitoire
			// permet de conserver la clé de navigation sans modifier le Blueprint du pack.
			UUserWidget* W = Arbre->ConstructWidget<UUserWidget>(Modele->GetClass());
			if (!W) continue;
			for (const TCHAR* Cle : { TEXT("SettingBar"), TEXT("SwitcherButtons"), TEXT("LabelContainerWidth"), TEXT("BarType") })
				if (FProperty* P = W->GetClass()->FindPropertyByName(Cle)) P->CopyCompleteValue_InContainer(W, Modele);
			double Valeur = 0.;
			UHotPointMenusPack::Lire(Panneau->GetWorld(), Ligne.Cle, Valeur);
			const FLigne Barre{Ligne.Cle, Ligne.Nom, Ligne.Aide, 0, Ligne.Niveaux};
			if (!Remplir(W, Barre, FMath::Max(0, FMath::RoundToInt32(Valeur)))) continue;
			const ERenameFlags Options = REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty;
			if (Ancien && !Ancien->Rename(*(FString(TEXT("Original_")) + Ligne.Cle), nullptr, Options)) continue;
			if (!W->Rename(*Nom.ToString(), nullptr, Options)) continue;
			if (Ancien) Ancien->SetVisibility(ESlateVisibility::Collapsed);
			W->SetIsFocusable(true);
			Liste->AddChild(W);
		}
	}
}

bool BarreVideoAjoutee(FName Cle)
{
	return Detail::Video().ContainsByPredicate([Cle](const auto& L) { return !L.Niveaux.IsEmpty() && Cle == L.Cle; });
}

bool CompleterPanneau(UUserWidget* Panneau)
{
	using namespace Detail;
	const FName Type = Panneau->GetClass()->GetFName();
	const bool bImage = Type == TEXT("WB_Video_VideoSettings_C");
	if (Type == TEXT("WB_Video_GraphicSettings_C"))
	{
		auto* Modele = Cast<UUserWidget>(Panneau->WidgetTree->FindWidget(TEXT("HP_QualiteGenerale")));
		if (!Modele || !Modele->GetParent() || Panneau->WidgetTree->FindWidget(TEXT("HP_QualiteEclairage"))) return false;
		AjouterVideo(Panneau, Modele, Modele->GetParent(), true);
		return true;
	}
	const bool bJeu = Type == TEXT("WB_PausedGameplaySettings_C");
	const bool bSon = Type == TEXT("WB_PausedAudioSettings_C");
	if (!bImage && !bJeu && !bSon) return false;
	UWidgetTree* Arbre = Panneau->WidgetTree;
	const FName Marque = bImage ? TEXT("HP_Volumes") : bJeu ? TEXT("HP_Confort") : TEXT("HP_Musique");
	if (Arbre->FindWidget(Marque)) return false;
	UUserWidget* Modele = Cast<UUserWidget>(Arbre->FindWidget(bImage ? TEXT("HP_SynchroVerticale") :
		bJeu ? TEXT("HP_Inverser") : TEXT("HP_VolumeGeneral")));
	UPanelWidget* Liste = Modele ? Modele->GetParent() : nullptr;
	if (!Liste) return false;
	auto Ajouter = [&](int32 I, const TCHAR* Titre = nullptr)
	{
		const FName Nom = Titre ? FName(*FString::Printf(TEXT("TitreTC4_%d"), I)) :
			FName(*(FString(TEXT("HP_")) + Lignes()[I].Cle));
		UUserWidget* W = Arbre->ConstructWidget<UUserWidget>(Modele->GetClass(), Nom);
		if (!W) return;
		for (const TCHAR* Cle : { TEXT("SettingBar"), TEXT("SwitcherButtons"), TEXT("LabelContainerWidth") })
			if (FProperty* P = W->GetClass()->FindPropertyByName(Cle)) P->CopyCompleteValue_InContainer(W, Modele);
		FProperty* Genre = W->GetClass()->FindPropertyByName(TEXT("BarType"));
		if (!Genre || !Genre->ImportText_InContainer(Titre ? TEXT("NewEnumerator4") : TEXT("NewEnumerator1"), W, W, PPF_None)) return;
		W->SetIsFocusable(!Titre);
		if (Titre)
		{
			if (auto* P = FindFProperty<FTextProperty>(W->GetClass(), TEXT("Title")))
				P->SetPropertyValue_InContainer(W, FText::FromString(Titre));
			if (auto* P = FindFProperty<FTextProperty>(W->GetClass(), TEXT("DescriptionText")))
				P->SetPropertyValue_InContainer(W, FText::FromString(bImage ? (I == Halo ? TEXT("Appliquer enregistre les effets et le rendu.") : TEXT("Auto suit la qualité du jeu. Les reflets plans nécessitent une scène compatible."))
					: I == Nombre ? TEXT("La taille et les marges s’appliquent directement.") : I == Confort ? TEXT("Le mode confort réduit les mouvements de caméra.") : TEXT("Appliquer enregistre aussi les réglages de caméra.")));
		}
		else
		{
			if (!ensureMsgf(Remplir(W, Lignes()[I], I >= Nombre ? 2 : ValeurBarre(I)), TEXT("Structure Ultimate Menu incompatible pour %s"), *Nom.ToString())) return;
			ActualiserBarre(W, I);
		}
		Liste->AddChild(W);
	};
	if (bImage)
	{
		AjouterVideo(Panneau, Modele, Liste, false);
		Ajouter(Volumes, TEXT("Lumière et rendu"));
		for (int32 I : { Luminosite, Volumes, Matieres, Reflets, Air, Profondeur, Rendu }) Ajouter(I);
		Ajouter(Halo, TEXT("Effets de caméra"));
		for (int32 I : { Halo, Bords, Grain, Lentille }) Ajouter(I);
		Ajouter(Nombre + Image);
	}
	else if (bJeu)
	{
		Ajouter(Confort, TEXT("Caméra et confort"));
		for (int32 I : { Confort, Vitesse, Angle, Mouvement, Vibrations, Impact }) Ajouter(I);
		Ajouter(Frein, TEXT("Conduite et compteur"));
		for (int32 I : { CentreVolant, SeuilPedales, Frein, Gaz, Lecture, Reprise }) Ajouter(I);
		Ajouter(Nombre + Jeu);
		Ajouter(Nombre, TEXT("Interface"));
		for (bool bTaille : { true, false })
		{
			UUserWidget* W = Arbre->ConstructWidget<UUserWidget>(Modele->GetClass(), bTaille ? TEXT("HP_TailleInterface") : TEXT("HP_MargeEcran"));
			if (!W) continue;
			if (FProperty* P = W->GetClass()->FindPropertyByName(TEXT("SettingBar"))) P->CopyCompleteValue_InContainer(W, Modele);
			const FLigne Ligne { TEXT(""), bTaille ? TEXT("Taille de l’interface (%)") : TEXT("Marge de l’écran (%)"), TEXT(""), 0, {} };
			if (!Remplir(W, Ligne, 0)) continue;
			auto Fixer = [W](const TCHAR* Nom, const TCHAR* V)
			{
				if (FProperty* P = W->GetClass()->FindPropertyByName(Nom)) P->ImportText_InContainer(V, W, W, PPF_None);
			};
			Fixer(TEXT("BarType"), TEXT("NewEnumerator2"));
			Fixer(TEXT("MinSliderRange"), bTaille ? TEXT("75") : TEXT("0"));
			Fixer(TEXT("MaxSliderRange"), bTaille ? TEXT("125") : TEXT("5"));
			Fixer(TEXT("DefaultValue"), bTaille ? TEXT("100") : TEXT("0"));
			Fixer(TEXT("FractionalDigits"), bTaille ? TEXT("0") : TEXT("1"));
			W->SetIsFocusable(true);
			Liste->AddChild(W);
		}
	}
	else
	{
		Ajouter(Musique);
		Ajouter(Chargement);
		Ajouter(Nombre + Son);
	}
	return bImage;
}

bool Expliquer(FName Classe, const FString& Cle, FString& Titre, FString& Aide, FString& Valeur)
{
	using namespace Detail;
	Titre.Reset();
	Aide.Reset();
	Valeur.Reset();
	int32 P = INDEX_NONE;
	if (Classe == TEXT("WB_PausedVideoSettings_C")) P = Image;
	if (Classe == TEXT("WB_PausedGameplaySettings_C")) P = Jeu;
	if (Classe == TEXT("WB_PausedAudioSettings_C")) P = Son;
	if (P == INDEX_NONE) return false;

	int32 Selection = Cle.IsEmpty() ? Menu().Dernier[P] : INDEX_NONE;
	bool bApercu = false;
	for (int32 I = 0; I < Nombre; ++I)
	{
		if (Page(I) != P) continue;
		bApercu |= Actifs().V[I] != Menu().Avant.V[I];
		if (Cle == Lignes()[I].Cle) Selection = I;
	}
	if (P == Image)
	{
		const int32 Secondes = UHotPointMenusPack::SecondesFenetre();
		Valeur = HotPointAgrandissement::Memoire();
		if (Secondes > 0)
		{
			Titre = FString::Printf(TEXT("Retour dans %d s"), Secondes);
			Aide = TEXT("Choisis Garder sur la ligne Nouvel affichage pour confirmer la fenêtre et la résolution.");
			return bApercu;
		}
		for (const auto& L : Video())
		{
			if (Cle != L.Cle) continue;
			Titre = L.Nom;
			Aide = L.Aide;
			return bApercu;
		}
	}
	if (Selection != INDEX_NONE)
	{
		const auto& L = Lignes()[Selection];
		Titre = L.Nom;
		Aide = Menu().Aide(Selection).ToString();
		Valeur = Menu().Disponible(Selection) ? L.Niveaux[Actifs().V[Selection]] : TEXT("Indisponible");
		if (P == Image)
		{
			Valeur += TEXT("   ·   ") + HotPointAgrandissement::Memoire();
			if (Menu().Disponible(Selection) && !Aide.Contains(TEXT("Coût")))
				Aide += Selection == Volumes ? TEXT(" Coût fort.") :
					(Selection == Matieres || Selection == Profondeur ? TEXT(" Coût moyen.") : TEXT(" Coût faible."));
		}
	}
	return bApercu;
}

bool RenduPersonnalise()
{
	using namespace Detail;
	for (int32 I = Volumes; I < Nombre; ++I)
		if (Page(I) == Image && Actifs().V[I] != Lignes()[I].Defaut) return true;
	return false;
}

void SuivreMenu(UGameViewportClient& Fenetre, float DeltaTime)
{
	if (GIsEditor || IsRunningDedicatedServer()) return;
	UWorld* Monde = Fenetre.GetWorld();
	if (!Monde || !Monde->IsGameWorld()) return;
	if (auto* Jeu = GEngine ? GEngine->GetGameUserSettings() : nullptr) HotPointAgrandissement::Suivre(*Jeu, DeltaTime);
	UHotPointMenusPack::SuivreFenetre(Monde);
	Detail::FMenu& M = Detail::Menu();
	const bool bChangement = M.Scene.Monde.Get() != Monde;
	M.ProchaineScene -= DeltaTime;
	if (M.ProchaineScene > 0.f && !bChangement) return;
	if (bChangement) Detail::AppliquerQualite();
	M.Scene.Recenser(Monde);
	M.Scene.Appliquer();
	M.ProchaineScene = 3.f;
}

void SuivreOuverture(bool bOuvert)
{
	auto& M = Detail::Menu();
	if (bOuvert && !M.bOuvert) M.Avant = Detail::Actifs();
	if (!bOuvert && M.bOuvert)
	{
		for (int32& Dernier : M.Dernier) Dernier = INDEX_NONE;
		Detail::Actifs() = M.Avant;
		Detail::AppliquerQualite();
		M.Scene.Appliquer();
	}
	M.bOuvert = bOuvert;
}

// Vue à pied seulement. La marche à 325 cm/s doit laisser les montants nets.
// Le fondu du recul évite une bascule franche quand la caméra se rapproche d'un mur.
static float PartFlouMarche(float Vitesse, float Recul)
{
	return FMath::Lerp(1.f, FMath::SmoothStep(170.f, 570.f, Vitesse),
		FMath::SmoothStep(85.f, 150.f, Recul));
}

void FinaliserVue(ULocalPlayer* Local, FSceneView& Vue)
{
	if (!Local || GIsEditor) return;
	auto& Image = Vue.FinalPostProcessSettings;
	Image.MotionBlurAmount *= Flou();
	const APlayerController* PC = Local->GetPlayerController(Local->GetWorld());
	const ACharacter* Pieton = PC && !PC->bCinematicMode ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (Pieton && PC->GetViewTarget() == Pieton && Image.MotionBlurAmount > 0.f)
	{
		const float Recul = FVector::Dist2D(Vue.ViewLocation, Pieton->GetActorLocation());
		Image.MotionBlurAmount *= PartFlouMarche(Pieton->GetVelocity().Size2D(), Recul);
	}
	Image.ColorGain.W *= .8f + .1f * Detail::Actifs().V[Detail::Luminosite];
	const auto& ChoixImage = Detail::Actifs();
	Image.BloomIntensity *= ChoixImage.V[Detail::Halo] * 0.25f;
	Image.VignetteIntensity *= ChoixImage.V[Detail::Bords] * 0.25f;
	Image.LensFlareIntensity *= ChoixImage.V[Detail::Lentille] * 0.25f;
	Image.FilmGrainIntensity = 0.12f * ChoixImage.V[Detail::Grain];
	const int32 Palette = Detail::Actifs().V[Detail::Rendu];
	if (Palette > 0)
	{
		const bool bFilmVille = Palette == 2;
		Image.ColorSaturation.W *= bFilmVille ? 0.86f : 0.94f;
		Image.ColorContrast.W *= bFilmVille ? 1.075f : 1.025f;
		Image.ColorGainShadows.Z *= bFilmVille ? 1.045f : 1.012f;
		Image.ColorGainHighlights.X *= bFilmVille ? 1.035f : 1.01f;
	}
	const int32 Choix = Detail::Actifs().V[Detail::Profondeur];
	if (!Choix) return;
	const UHotPointEcranLobby* Salon = Local->GetSubsystem<UHotPointEcranLobby>();
	const bool bSalon = Salon && Salon->GetVue() == EHotPointVueLobby::Lobby;
	// Le salon est une texture HDR avec son propre masque alpha, pas une vue de jeu.
	const bool bFilm = PC && !bSalon && (PC->bCinematicMode || Cast<ACameraActor>(PC->GetViewTarget()));
	const bool bPause = !bSalon && Choix == 3 && Detail::Menu().bOuvert &&
		UHotPointMenusPack::EstOuvert(Local->GetWorld());
	if (Choix == 1 || (!bFilm && !bPause))
	{
		Image.DepthOfFieldFocalDistance = 0.f;
		Image.DepthOfFieldScale = 0.f;
	}
	else if (Image.DepthOfFieldFocalDistance <= 0.f)
	{
		Image.DepthOfFieldScale = 1.f;
		Image.DepthOfFieldFocalDistance = bPause ? 200.f : 600.f;
		Image.DepthOfFieldFstop = 2.8f;
	}
}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointTC4Options, "HotPoint.TC4.Options",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointTC4Options::RunTest(const FString& Parameters)
{
	using namespace HotPointOptionsTC4::Detail;
	// Instance isolée, sans toucher au profil local, à la scène ni aux variables de rendu.
	FChoix Choix;
	TSet<FString> Noms;
	for (int32 I = 0; I < HotPointOptionsTC4::NombreBarres(); ++I)
	{
		double Lu = 0.;
		TestTrue(TEXT("Clé enregistrée dans Ultimate Menu"), UHotPointMenusPack::Lire(nullptr, HotPointOptionsTC4::CleBarre(I), Lu));
		TestEqual(TEXT("Valeur du registre et de la barre"), Lu, double(HotPointOptionsTC4::ValeurBarre(I)));
	}
	for (int32 I = 0; I < Nombre; ++I)
	{
		const FLigne& Ligne = Lignes()[I];
		Noms.Add(Ligne.Cle);
		TestTrue(FString(Ligne.Cle), Ligne.Niveaux.IsValidIndex(Choix.V[I]));
	}
	for (const auto& Ligne : Video())
	{
		double Lu = 0.;
		TestTrue(FString(Ligne.Cle), UHotPointMenusPack::Lire(nullptr, Ligne.Cle, Lu));
		if (Ligne.bQualite) TestEqual(TEXT("Tous les niveaux, y compris Cinéma"), Ligne.Niveaux.Num(), 5);
	}
	TestTrue(TEXT("Les deux zones mortes appartiennent à la conduite"), Page(CentreVolant) == Jeu && Page(SeuilPedales) == Jeu);
	TestEqual(TEXT("Le stick au repos ne tourne pas"), Choix.Course(-.12f, CentreVolant), 0.f);
	TestEqual(TEXT("Pas de pression résiduelle"), Choix.Course(.03f, SeuilPedales), 0.f);
	TestTrue(TEXT("Demi-course après le seuil"), FMath::IsNearlyEqual(Choix.Course(.56f, CentreVolant), .5f));
	for (int32 Niveau = 0; Niveau < 3; ++Niveau)
	{
		Choix.V[CentreVolant] = Choix.V[SeuilPedales] = Niveau;
		TestEqual(TEXT("Butée gauche"), Choix.Course(-1.f, CentreVolant), -1.f);
		TestEqual(TEXT("Butée droite"), Choix.Course(1.f, CentreVolant), 1.f);
		TestEqual(TEXT("Pédale entière"), Choix.Course(1.f, SeuilPedales), 1.f);
		TestEqual(TEXT("Pédale bornée"), Choix.Course(-.2f, SeuilPedales), 0.f);
		TestEqual(TEXT("Stick symétrique"), Choix.Course(-.4f, CentreVolant), -Choix.Course(.4f, CentreVolant));
		TestTrue(TEXT("Seuil du stick réglable"), (Choix.Course(.1f, CentreVolant) > 0.f) == (Niveau == 0));
		TestTrue(TEXT("Seuil des gâchettes réglable"), (Choix.Course(.05f, SeuilPedales) > 0.f) == (Niveau < 2));
	}
	TestEqual(TEXT("Luminosité neutre"), Choix.V[Luminosite], 2);
	TestEqual(TEXT("Arrêt à pied sans flou"), HotPointOptionsTC4::PartFlouMarche(0.f, 300.f), 0.f);
	TestTrue(TEXT("Marche nette au seuil"), HotPointOptionsTC4::PartFlouMarche(325.f, 300.f) < .4f);
	TestEqual(TEXT("Première personne inchangée"), HotPointOptionsTC4::PartFlouMarche(0.f, 20.f), 1.f);
	TestEqual(TEXT("Course rapide au niveau choisi"), HotPointOptionsTC4::PartFlouMarche(600.f, 300.f), 1.f);
	TestTrue(TEXT("Le thème d’entrée se règle dans Son"), Page(Chargement) == Son && Choix.V[Chargement] == 1);
	TestEqual(TEXT("Une clé par réglage"), Noms.Num(), int32(Nombre));
	TestEqual(TEXT("Les gestes optionnels restent inactifs au départ"), Choix.V[Frein] + Choix.V[Gaz], 0);
	for (const EChoix I : { Vitesse, Mouvement, Vibrations, Impact })
	{
		Choix.V[I] = 2;
		Choix.V[Confort] = 1;
		TestEqual(TEXT("Pas de secousse, zoom, arrêt ni flou en mode confort"), Choix.Intensite(I), 0.f);
		TestEqual(TEXT("Le suivi reste réglable"), Choix.Intensite(Angle), 1.f);
		Choix.V[Confort] = 0;
		TestEqual(TEXT("Préférence restaurée"), Choix.Intensite(I), .5f);
	}
	return true;
}
#endif
