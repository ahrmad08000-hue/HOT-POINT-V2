#include "UI/HotPointEcranLobby.h"
#include "ShaderPipelineCache.h"

#include "Brushes/SlateImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Competences/HotPointCompetences.h"
#include "Planque/HotPointPlanque.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "ImageUtils.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Personnages/HotPointApparenceEtat.h"
#include "UI/HotPointPresentoir.h"
#include "UI/HotPointSceneLobby.h"
#include "Misc/Paths.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#endif
#include "Progression/HotPointProgression.h"
#include "Rendering/DrawElements.h"
#include "Salon/HotPointBoutique.h"
#include "Weapons/HotPointArmesDonnees.h"
#include "Weapons/HotPointMods.h"
#include "Salon/HotPointLobby.h"
#include "Salon/HotPointSalon.h"
#include "Styling/CoreStyle.h"
#include "UI/HotPointLanceur.h"
#include "Reseau/HotPointVilles.h"
#include "Core/HotPointEtatJoueur.h"
#include "UI/HotPointOptionsTC4.h"
#include "Weapons/HotPointContact.h"
#include "Ambiance/HotPointBandeSon.h"
#include "UI/HotPointMenusPack.h"
#include "UI/HotPointTextes.h"
#include "Widgets/SLeafWidget.h"

namespace HotPointEcranLobby
{
	// UI2 · Un accent pour la navigation, une couleur distincte pour chaque monnaie et chaque camp.
	const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(92, 238, 216));
	const FLinearColor OrSombre = FLinearColor::FromSRGBColor(FColor(56,128,134));
	const FLinearColor OrButin = FLinearColor::FromSRGBColor(FColor(255, 195, 65));
	const FLinearColor Blanc = FLinearColor::FromSRGBColor(FColor(247, 249, 246));
	const FLinearColor Doux = FLinearColor::FromSRGBColor(FColor(201, 218, 227));
	const FLinearColor Faible = FLinearColor::FromSRGBColor(FColor(149, 169, 182));
	const FLinearColor Vert = FLinearColor::FromSRGBColor(FColor(127, 224, 149));
	const FLinearColor Rouge = FLinearColor::FromSRGBColor(FColor(255, 115, 101));
	const FLinearColor Encre = FLinearColor::FromSRGBColor(FColor(6, 18, 30));
	const FLinearColor Fond = Encre.CopyWithNewOpacity(0.86f);
	const FLinearColor FondCase = FLinearColor::FromSRGBColor(FColor(19, 35, 51, 218));
	const FLinearColor FondActif = FLinearColor::FromSRGBColor(FColor(13, 61, 70, 239));
	const FLinearColor Trait = FLinearColor(0.56f, 0.75f, 0.86f, 0.18f);
	const FName Titre(TEXT("BoldCondensedItalic"));
	const FName Gras(TEXT("BoldCondensed"));
	const FName Normal(TEXT("Regular"));

	const TCHAR* const NomsOnglets[] = { TEXT("JOUER"), TEXT("ÉQUIPEMENT"), TEXT("RÉSERVE"), TEXT("MARCHÉ"), TEXT("GARAGE"), TEXT("CARRIÈRE"), TEXT("PERSONNAGE"), TEXT("COMPÉTENCES"), TEXT("PLANQUE") };
	/** L'ordre à l'écran (les numéros, eux, ne bougent pas) */
	const EHotPointOngletLobby OrdreOnglets[] = { EHotPointOngletLobby::Jouer, EHotPointOngletLobby::Equipement, EHotPointOngletLobby::Reserve, EHotPointOngletLobby::Marche, EHotPointOngletLobby::Garage,
		EHotPointOngletLobby::Planque, EHotPointOngletLobby::Competences, EHotPointOngletLobby::Carriere, EHotPointOngletLobby::Personnage };
	static_assert(UE_ARRAY_COUNT(OrdreOnglets) == static_cast<int32>(EHotPointOngletLobby::Nombre));
	const TCHAR* NomOnglet(EHotPointOngletLobby O, bool bPolice) { return O == EHotPointOngletLobby::Planque && bPolice ? TEXT("COMMISSARIAT") : NomsOnglets[static_cast<int32>(O)]; }
	const TCHAR* const NomsTailles[] = { TEXT("INDIVIDUEL"), TEXT("DUO"), TEXT("TRIO"), TEXT("QUATUOR") };

	FString Milliers(int64 N)
	{
		const FString Brut = LexToString(FMath::Abs(N));
		FString R;
		for (int32 I = 0; I < Brut.Len(); ++I)
		{
			if (I > 0 && (Brut.Len() - I) % 3 == 0)
			{
				R.AppendChar(TEXT('\u00A0'));
			}
			R.AppendChar(Brut[I]);
		}
		return (N < 0 ? TEXT("-") : TEXT("")) + R;
	}

	FString Dollars(int64 N) { return Milliers(N) + TEXT("\u00A0$"); }

	/** « Fusil d'assaut « Corsaire » » → « Corsaire » reste ; on retire seulement les parenthèses du kit */
	FString NomCourt(const FHotPointArticle& A)
	{
		FString N = A.NomAffiche;
		N.ReplaceInline(TEXT(" (kit de base)"), TEXT(""));
		N.ReplaceInline(TEXT(" (voiture de départ)"), TEXT(""));
		return N;
	}

	/** L'icône d'un article (nulle : un dessin simple à la place) */
	FString Icone(const FHotPointArticle& A)
	{
		// UI1 (26/12) : le dessin en couleurs de l'objet (Tools/lobby/decouper_planches.py ; armes et voitures : photos de nos vrais modèles)
		static TMap<FName, FString> Neuves;
		FString* Neuve = Neuves.Find(A.Objet);
		if (!Neuve)
		{
			const FString Chemin = FString::Printf(TEXT("Data/Lobby/Objets/%s.png"), *A.Objet.ToString());
			Neuve = &Neuves.Add(A.Objet, FPaths::FileExists(FPaths::Combine(FPaths::ProjectDir(), Chemin)) ? Chemin : FString());
		}
		if (!Neuve->IsEmpty()) { return *Neuve; }
		static const TMap<FName, FString> Par = {
			{ TEXT("PISTOLET"), TEXT("Data/Lobby/Icones/Handgun.png") },
			{ TEXT("PISTOLET_LOURD"), TEXT("Data/Lobby/Icones/Handgun.png") },
			{ TEXT("FUSIL_ASSAUT"), TEXT("Data/Lobby/Icones/Rifle.png") },
			{ TEXT("MITRAILLETTE"), TEXT("Data/Lobby/Icones/Rifle.png") },
			{ TEXT("MITRAILLEUSE"), TEXT("Data/Lobby/Icones/Rifle.png") },
			{ TEXT("FUSIL_POMPE"), TEXT("Data/Lobby/Icones/Shotgun.png") },
			{ TEXT("FUSIL_PRECISION"), TEXT("Data/Lobby/Icones/Sniper.png") },
			{ TEXT("LEGER"), TEXT("Data/Lobby/Icones/Ammobox.png") },
			{ TEXT("LOURD"), TEXT("Data/Lobby/Icones/Ammobox.png") },
			{ TEXT("PLAQUE_RENFORCEE"), TEXT("Data/Lobby/Icones/ArmorPlate.png") },
			{ TEXT("PLAQUE_RECHANGE"), TEXT("Data/Lobby/Icones/ArmorPlate.png") },
			{ TEXT("PANSEMENT"), TEXT("Data/Lobby/Icones/Health.png") },
			{ TEXT("AUTOINJECTEUR"), TEXT("Data/Lobby/Icones/StimShot.png") },
			{ TEXT("DOSE_RELEVAGE"), TEXT("Data/Lobby/Icones/Adrenalin.png") },
			{ TEXT("TROUSSE_SOINS"), TEXT("Data/Lobby/Icones/MedKit.png") },
			{ TEXT("CROCHETS_1"), TEXT("Data/Lobby/Icones/Lockpick.png") },
			{ TEXT("CROCHETS_2"), TEXT("Data/Lobby/Icones/Lockpick.png") },
			{ TEXT("CROCHETS_3"), TEXT("Data/Lobby/Icones/Lockpick.png") } };
		if (A.Categorie == EHotPointCategorieArticle::Gilet)
		{
			return TEXT("Data/Lobby/Icones/Armor.png");
		}
		if (A.Categorie == EHotPointCategorieArticle::Voiture)
		{
			return FString::Printf(TEXT("Data/Lobby/Voitures/%s.jpg"), *A.Objet.ToString());
		}
		const FString* P = Par.Find(A.Objet);
		return P ? *P : FString();
	}

	/** Une ligne de CSV retrouvée par sa première colonne (lue une fois) */
	const TMap<FString, FString>* Ligne(const TCHAR* Fichier, const TCHAR* Colonne, FName Nom)
	{
		static TMap<FString, TMap<FString, TMap<FString, FString>>> Tables;
		TMap<FString, TMap<FString, FString>>* T = Tables.Find(Fichier);
		if (!T)
		{
			T = &Tables.Add(Fichier);
			TArray<TMap<FString, FString>> Lignes;
			HotPointUI::LireCsv(Fichier, Lignes);
			for (const TMap<FString, FString>& L : Lignes)
			{
				T->Add(HotPointUI::Chaine(L, Colonne), L);
			}
		}
		return T->Find(Nom.ToString());
	}

	/** Une phrase courte : à quoi sert l'article */
	FString Effet(const FHotPointArticle& A, bool bPolice)
	{
		switch (A.Categorie)
		{
		case EHotPointCategorieArticle::Arme:
			return A.bKit ? TEXT("Gratuite, à chaque partie") : (bPolice ? TEXT("Reste à l'armoire du commissariat") : TEXT("Perdue si tu ne sors pas"));
		case EHotPointCategorieArticle::Munitions: return FString::Printf(TEXT("%d balles en réserve"), A.Quantite);
		case EHotPointCategorieArticle::Gilet: return TEXT("Encaisse les balles avant ta vie");
		case EHotPointCategorieArticle::Plaque: return A.Nom == TEXT("PLAQUE_RENFORCEE") ? TEXT("Renforce ton gilet toute la partie") : TEXT("Répare ton gilet en ville");
		case EHotPointCategorieArticle::Soin: return A.Objet == TEXT("DOSE_RELEVAGE") ? TEXT("Relève un équipier à terre") : TEXT("Rend de la vie");
		case EHotPointCategorieArticle::Outil:
			// T38 : mêlée et non létal sont rangés avec les outils : leur phrase vient de Data/Contact.csv
			if (const HotPointContact::FLigne* C = HotPointContact::Trouver(A.Objet))
			{
				if (C->AveugleS > 0.f) { return TEXT("Aveugle sans blesser"); }
				if (C->bNonLetal) { return TEXT("Paralyse sans blesser"); }
				if (C->EtourdiS > 0.f) { return TEXT("Assomme au bout de quelques coups"); }
				return A.Objet == TEXT("HACHE_POMPIER") ? TEXT("Frappe fort et force les portes blindées") : TEXT("Frappe de près, sans coup de feu");
			}
			return A.Objet.ToString().StartsWith(TEXT("CROCHETS")) ? TEXT("Ouvre les serrures sans bruit") : TEXT("Ouvre les portes en force");
		case EHotPointCategorieArticle::Accessoire:
		{
			const HotPointMods::FMod* M = HotPointMods::Trouver(A.Objet);
			return M ? M->Phrase : FString();
		}
		default: return FString();
		}
	}

	/** Une case cliquable, refaite à chaque dessin */
	struct FZone
	{
		FBox2f B;
		uint32 Cle = 0;
		TFunction<void()> Faire;
	};

	/** UI1 : une somme qui défile jusqu'à sa vraie valeur */
	struct FCompteur { double Vue = 0.0; int32 Vraie = 0; int32 Ecart = 0; double Depuis = -100.0; bool bConnue = false; };

	// Le serveur peut raccourcir une attente en cours quand le dernier joueur confirme.
	struct FDecompteDepart
	{
		double Echeance = 0.0;
		double Duree = 0.0;

		float Part(double DepartA, double Reste, bool bPret, bool bConfort)
		{
			if (!bPret || DepartA <= 0.0 || Reste < 0.0)
			{
				Echeance = Duree = 0.0;
				return -1.f;
			}
			if (Echeance != DepartA)
			{
				Echeance = DepartA;
				Duree = FMath::Clamp(FMath::CeilToDouble(Reste), 1.0, 10.0);
			}
			return bConfort || Reste > Duree ? -1.f : static_cast<float>(Reste / Duree);
		}
	};

	class SEcranLobby : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEcranLobby) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, UHotPointEcranLobby* InMaitre) { Maitre = InMaitre; }

		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

		// ---- Entrées -------------------------------------------------------------------------------------

		void SonInterface(EHotPointSon Son) const
		{
			if (auto* M = Maitre.Get())
			{
				if (auto* B = M->GetLocalPlayer()->GetSubsystem<UHotPointBandeSon>()) B->Interface(Son);
			}
		}

		virtual FReply OnMouseMove(const FGeometry& Geo, const FPointerEvent& E) override
		{
			UHotPointEcranLobby* M = Maitre.Get();
			if (M && bTire && HasMouseCapture() && !bDialogue && !M->bMenu)
			{
				const float Degres = -.38f * static_cast<float>(E.GetCursorDelta().X) / FMath::Max(.5f,S);
				if (M->Onglet == EHotPointOngletLobby::Personnage) M->Angle = FRotator::NormalizeAxis(M->Angle+Degres);
				else if (M->EstPresente() && M->GetPresentoir()) M->GetPresentoir()->Tourner(Degres);
				return FReply::Handled();
			}
			// Slate renvoie aussi des mouvements de souris immobile : posée au milieu de l'écran, elle reprenait la main sur le clavier
			if (M && !E.GetCursorDelta().IsNearlyZero() && M->GetVue() == EHotPointVueLobby::Lobby)
			{
				if (const FZone* Z = Sous(Geo, E.GetScreenSpacePosition()))
				{
					bManette = false;
					if (M->Tenue != Z->Cle) SonInterface(EHotPointSon::Survol);
					M->Tenue = Z->Cle;
				}
			}
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geo, const FPointerEvent& E) override
		{
			UHotPointEcranLobby* M = Maitre.Get();
			if (M && M->GetVue() == EHotPointVueLobby::Lobby && E.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				if (const FZone* Z = Sous(Geo, E.GetScreenSpacePosition()))
				{
					M->Tenue = Z->Cle;
					bManette = false;
					Appuyer(*M, *Z);
				}
				else if ((M->EstPresente() || M->Onglet == EHotPointOngletLobby::Personnage) && !M->bMenu && !bDialogue)
				{
					// Tourner le personnage ou l’objet uniquement à l’intérieur de sa scène centrale.
					const FVector2f Local = (FVector2f(Geo.AbsoluteToLocal(E.GetScreenSpacePosition())) - Decalage) / S;
					if (Local.X < 480.f || Local.X > 1430.f || Local.Y < 100.f || Local.Y > 860.f) return FReply::Handled();
					bTire = true;
					return FReply::Handled().CaptureMouse(SharedThis(this));
				}
			}
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override
		{
			bTire = false;
			return HasMouseCapture() ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
		}

		/** Fait l'action d'une case, avec son bruit : lancer, changer de page, ou un clic (l'achat et l'équipement sonnent à la réponse du serveur) */
		void Appuyer(UHotPointEcranLobby& M, const FZone& Z) const
		{
			const bool bLancer = Z.Cle == Cle(TEXT("lancer"));
			const bool bAnnuler = bLancer && bDepartConfirme;
			const EHotPointOngletLobby Avant = M.Onglet;
			const int32 CategorieAvant = M.Categorie, PageAvant = M.Feuille;
			const bool bMenuAvant = M.bMenu;
			const int32 BilanAvant = M.BilanVu;
			const TFunction<void()> Faire = Z.Faire; // la zone peut disparaître pendant l'action
			Faire();
			if (Avant != M.Onglet || M.Categorie != CategorieAvant || M.Feuille != PageAvant || M.bMenu != bMenuAvant || M.BilanVu != BilanAvant)
				Zones.Reset();
			SonInterface(bLancer ? (bAnnuler ? EHotPointSon::Retour : EHotPointSon::Lancer)
				: (M.Onglet != Avant ? EHotPointSon::Onglet : EHotPointSon::Clic));
		}

		virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& E) override
		{
			if (UHotPointEcranLobby* M = Maitre.Get())
			{
				if (M->GetVue() == EHotPointVueLobby::Lobby && E.GetWheelDelta() != 0.f)
				{
					ChangerPage(*M, E.GetWheelDelta() < 0.f ? 1 : -1);
				}
			}
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geo, const FPointerEvent& E) override { return OnMouseButtonDown(Geo, E); }
		virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Default); }

		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
		{
			UHotPointEcranLobby* M = Maitre.Get();
			if (!M || M->GetVue() != EHotPointVueLobby::Lobby)
			{
				return FReply::Handled();
			}
			const FKey K = E.GetKey();
			bManette = K.IsGamepadKey();
			const uint32 Avant = M->Tenue;
			const EHotPointOngletLobby OngletAvant = M->Onglet;
			if (E.IsRepeat() && (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right ||
				K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)) return FReply::Handled();
			if (K == EKeys::Left || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left) { Deplacer(FVector2f(-1.f, 0.f)); }
			else if (K == EKeys::Right || K == EKeys::Gamepad_DPad_Right || K == EKeys::Gamepad_LeftStick_Right) { Deplacer(FVector2f(1.f, 0.f)); }
			else if (K == EKeys::Up || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) { Deplacer(FVector2f(0.f, -1.f)); }
			else if (K == EKeys::Down || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) { Deplacer(FVector2f(0.f, 1.f)); }
			else if (K == EKeys::PageUp || K == EKeys::Gamepad_LeftTrigger) { ChangerPage(*M, -1); }
			else if (K == EKeys::PageDown || K == EKeys::Gamepad_RightTrigger) { ChangerPage(*M, 1); }
			else if (K == EKeys::A || K == EKeys::Gamepad_LeftShoulder) { Tourner(-1); }
			else if (K == EKeys::E || K == EKeys::Gamepad_RightShoulder) { Tourner(1); }
			else if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right)
			{
				if (!M->bMenu && bDialogue) return FReply::Handled();
				if (!M->bMenu) AvantMenu = M->Tenue;
				M->bMenu = !M->bMenu;
				M->Tenue = M->bMenu ? Cle(TEXT("menu"),0) : AvantMenu;
				Zones.Reset();
				SonInterface(EHotPointSon::Retour);
				return FReply::Handled();
			}
			else if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom)
			{
				if (const FZone* Z = Zones.FindByPredicate([M](const FZone& A) { return A.Cle == M->Tenue; }))
				{
					Appuyer(*M, *Z);
					return FReply::Handled();
				}
			}
			else if (!bDialogue && !M->bMenu && (K == EKeys::Gamepad_RightStick_Left || K == EKeys::Gamepad_RightStick_Right))
			{
				const float Degres = K == EKeys::Gamepad_RightStick_Left ? 25.f : -25.f;
				if (M->Onglet == EHotPointOngletLobby::Personnage) M->Angle = FRotator::NormalizeAxis(M->Angle+Degres);
				else if (M->EstPresente() && M->GetPresentoir()) M->GetPresentoir()->Tourner(Degres);
			}
			if (M->Onglet != OngletAvant) SonInterface(EHotPointSon::Onglet);
			else if (M->Tenue != Avant) SonInterface(EHotPointSon::Survol);
			return FReply::Handled();
		}

		// ---- Dessin --------------------------------------------------------------------------------------

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& InGeo, const FSlateRect&, FSlateWindowElementList& InSortie, int32 Couche0,
			const FWidgetStyle&, bool) const override
		{
			UHotPointEcranLobby* M = Maitre.Get();
			if (!M)
			{
				return Couche0;
			}
			Gp = &InGeo;
			Sortie = &InSortie;
			C = Couche0;
			Zones.Reset();
			ArticleMarche = 0;
			NombrePages = 1;
			const double Heure = FPlatformTime::Seconds();
			Dt = FMath::Clamp(static_cast<float>(Heure - Maintenant), 0.f, 0.1f);
			Maintenant = Heure;
			++NumeroDessin;
			bSobre = HotPointOptionsTC4::ModeConfort();
			Voile = 1.f;
			Glisse = 0.f;
			const FVector2f T = FVector2f(InGeo.GetLocalSize());
			S = FMath::Max(0.1f, FMath::Min(T.X / 1920.f, T.Y / 1080.f));
			Decalage = FVector2f((T.X - 1920.f * S) * 0.5f, (T.Y - 1080.f * S) * 0.5f);

			const UWorld* Monde = M->GetWorld();
			Canal = AHotPointLobbyJoueur::Local(Monde);
			const UHotPointLobby* L = UHotPointLobby::Get(Monde);
			Etat = L ? L->GetEtat() : nullptr;
			Salon = Canal ? UHotPointSalon::De(Canal->EtatJoueur) : nullptr;
			Moi = nullptr;
			if (Etat && Canal)
			{
				const APlayerState* Mien = Canal->EtatJoueur;
				Moi = Etat->Membres.FindByPredicate([Mien](const FHotPointLobbyMembre& A) { return Mien && A.Joueur == Mien; });
			}
			switch (M->GetVue())
			{
			case EHotPointVueLobby::Lobby: PeindreLobby(*M, T); break;
			case EHotPointVueLobby::EntreeEnVille: PeindreEntree(*M, T); break;
			case EHotPointVueLobby::RetourPropose: PeindreRetour(); break;
			default: break;
			}
			Gp = nullptr;
			Sortie = nullptr;
			Canal = nullptr;
			Etat = nullptr;
			Salon = nullptr;
			Moi = nullptr;
			return C + 1;
		}

	private:
#if WITH_DEV_AUTOMATION_TESTS
		friend class FNavigationMarche;
#endif
		// ---- Les traits de base (en pixels de la toile 1920 × 1080) ----

		FVector2f P(float X, float Y) const { return FVector2f(X * S, (Y + Glisse) * S) + Decalage; }

		// ---- UI1 (26/12) : le mouvement ----

		/** La transparence de la page qui arrive */
		FLinearColor Voiler(const FLinearColor& Couleur) const { return Couleur.CopyWithNewOpacity(Couleur.A * Voile); }

		/** 0 à 1, adouci en un dixième de seconde : la case est tenue */
		float Chaud(uint32 K, bool bActif = true) const
		{
			FChaleur& H = Chaleurs.FindOrAdd(K);
			if (H.Dessin != NumeroDessin)
			{
				// une case absente au dessin d'avant repart froide
				if (H.Dessin + 1 != NumeroDessin) { H.V = 0.f; }
				H.V += ((bActif && EstTenue(K) ? 1.f : 0.f) - H.V) * (1.f - FMath::Exp(-Dt * 20.f));
				H.Dessin = NumeroDessin;
			}
			return H.V;
		}

		static float Doucir(float Part) { const float U = 1.f - FMath::Clamp(Part, 0.f, 1.f); return 1.f - U * U * U; }

		void Degrade(float X, float Y, float L, float H, const FLinearColor& Haut, const FLinearColor& Bas, float Rayon = 0.f, EOrientation Sens = Orient_Horizontal) const
		{
			TArray<FSlateGradientStop> G;
			G.Emplace(FVector2f(0.f, 0.f), Voiler(Haut));
			G.Emplace(Sens == Orient_Horizontal ? FVector2f(0.f, H * S) : FVector2f(L * S, 0.f), Voiler(Bas));
			FSlateDrawElement::MakeGradient(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(P(X, Y))), G, Sens, ESlateDrawEffect::None, FVector4f(Rayon * S));
		}

		/** Une ombre douce au sol, en ellipse */
		void OmbreSol(float X, float Y, float Demi, float Force = 0.16f) const
		{
			++C;
			constexpr int32 Anneaux = 26;
			for (int32 J = Anneaux; J > 0; --J)
			{
				const float R = Demi * (0.25f + 0.75f * J / Anneaux);
				const FSlateRoundedBoxBrush Disque(FLinearColor::White, R * S);
				FSlateDrawElement::MakeBox(*Sortie, C, Gp->ToPaintGeometry(FVector2f(2.f * R * S, 2.f * R * S), FSlateLayoutTransform(P(X - R, Y - R)),
					FSlateRenderTransform(FScale2f(1.f, 0.17f)), FVector2f(0.5f, 0.5f)), &Disque, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, Force * 0.32f * Voile));
			}
		}

		/** Des poussières dans la lumière : lentes, rares, jamais devant un texte */
		void Poussieres(const FVector2f& T, const FLinearColor& Teinte) const
		{
			++C;
			for (int32 I = 0; I < 34; ++I)
			{
				const float A = FMath::Frac(I * 0.6180339f), B = FMath::Frac(I * 0.7548776f), E = FMath::Frac(I * 0.5698402f);
				const float Vie = FMath::Frac(static_cast<float>(FMath::Fmod(Maintenant * (0.018 + 0.022 * B), 1.0)) + E);
				const float X = (A + 0.03f * FMath::Sin(Vie * 9.f + I)) * T.X, Y = (1.02f - Vie * 0.95f) * T.Y;
				const float R = (0.8f + 1.9f * E) * S;
				const FSlateRoundedBoxBrush Point(FLinearColor::White, R);
				FSlateDrawElement::MakeBox(*Sortie, C, Gp->ToPaintGeometry(FVector2f(2.f * R, 2.f * R), FSlateLayoutTransform(FVector2f(X, Y))), &Point, ESlateDrawEffect::None,
					Teinte.CopyWithNewOpacity((0.10f + 0.28f * B) * FMath::Sin(Vie * UE_PI)));
			}
		}

		void Boite(float X, float Y, float L, float H, const FLinearColor& Couleur, float Rayon = 0.f) const
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, Rayon * S);
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(P(X, Y))), &Pinceau, ESlateDrawEffect::None, Voiler(Couleur));
		}

		/** Un parallélogramme (accent) : une boîte penchée */
		void Penchee(float X, float Y, float L, float H, const FLinearColor& Couleur, float Pente = 0.22f) const
		{
			const FSlateRoundedBoxBrush Pinceau(FLinearColor::White, 0.f);
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(P(X, Y)), FSlateRenderTransform(FShear2D(-Pente, 0.f)), FVector2f(0.5f, 0.5f)),
				&Pinceau, ESlateDrawEffect::None, Voiler(Couleur));
		}

		/** T36 : les barrettes d'un grade, comme sur l'épaule : une fine vaut 1, une large vaut 4 (Y : milieu ; Ancre 0 gauche, 1 droite) */
		void Barrettes(float X, float Y, float H, int32 Grade, float Ancre = 0.f) const
		{
			if (Grade < 1) { return; }
			const float Fine = H * 0.16f, Large = H * 0.40f, Vide = H * 0.13f, Marge = H * 0.18f;
			const int32 Fines = Grade % 4, Nombre = Fines + (Grade >= 4 ? 1 : 0);
			const float L = Marge * 2.f + (Grade >= 4 ? Large : 0.f) + Fines * Fine + (Nombre - 1) * Vide;
			float Xb = X - L * Ancre;
			Boite(Xb, Y - H * 0.5f, L, H, FLinearColor(0.012f, 0.018f, 0.045f), H * 0.12f);
			Xb += Marge;
			for (int32 I = 0; I < Nombre; ++I)
			{
				const float Lb = I == 0 && Grade >= 4 ? Large : Fine;
				Boite(Xb, Y - H * 0.36f, Lb, H * 0.72f, Accent, Fine * 0.3f);
				Xb += Lb + Vide;
			}
		}

		void Ligne2(const TArray<FVector2f>& Points, const FLinearColor& Couleur, float Epaisseur = 1.5f) const
		{
			TArray<FVector2f> Q;
			for (const FVector2f& A : Points) { Q.Add(P(A.X, A.Y)); }
			FSlateDrawElement::MakeLines(*Sortie, ++C, Gp->ToPaintGeometry(), MoveTemp(Q), ESlateDrawEffect::None, Voiler(Couleur), true, FMath::Max(1.f, Epaisseur * S));
		}

		/** Une seule forme avec contour, sans les huit segments et le dégradé de chaque cellule. */
		void Panneau(float X, float Y, float L, float H, const FLinearColor& Bord = Trait, float Coupe = 14.f, const FLinearColor& Dedans = Fond, float Epaisseur = 1.5f) const
		{
			const bool bGrand = L > 200.f && H > 170.f;
			const float R = FMath::Min(Coupe * 0.75f, H * 0.5f);
			const FSlateRoundedBoxBrush Surface(FLinearColor::White, R*S, Voiler(Bord), FMath::Max(1.f,Epaisseur*S));
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L*S,H*S), FSlateLayoutTransform(P(X,Y))),
				&Surface, ESlateDrawEffect::None, Voiler(Dedans));
			if (bGrand && Bord == Trait)
			{
				Boite(X+16.f, Y, L-32.f, 1.6f, Trait);
				Boite(X+16.f, Y, FMath::Min(48.f,L-32.f), 2.f, Accent.CopyWithNewOpacity(.75f));
			}
			else if (Bord == Accent && L >= 160.f)
				Boite(X+1.f,Y+7.f,4.f,H-14.f,Accent,2.f);
		}

		float Largeur(const FString& T, float Taille, const FName Graisse) const
		{
			const TSharedRef<FSlateFontMeasure> Mesure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			return static_cast<float>(Mesure->Measure(T, FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(5, FMath::RoundToInt(Taille * 0.75f * S)))).X) / S;
		}

		/** Un texte ; Ancre 0 à gauche, 0,5 au centre, 1 à droite ; rétréci s'il dépasse Max ; rend sa largeur */
		float Texte(const FString& T, float X, float Y, float Taille, const FLinearColor& Couleur, const FName Graisse = Normal, float Ancre = 0.f, float Max = 0.f) const
		{
			const TSharedRef<FSlateFontMeasure> Mesure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			FSlateFontInfo Police = FCoreStyle::GetDefaultFontStyle(Graisse, FMath::Max(5, FMath::RoundToInt(Taille * 0.75f * S)));
			FVector2f M = FVector2f(Mesure->Measure(T, Police));
			if (Max > 0.f && M.X > Max * S)
			{
				Police.Size = FMath::Max(5.f, FMath::FloorToFloat(Police.Size * Max * S / M.X));
				M = FVector2f(Mesure->Measure(T, Police));
			}
			const FVector2f Ou = P(X, Y) - FVector2f(M.X * Ancre, M.Y * 0.5f);
			FSlateDrawElement::MakeText(*Sortie, ++C, Gp->ToPaintGeometry(M, FSlateLayoutTransform(Ou)), T, Police, ESlateDrawEffect::None, Voiler(Couleur));
			return M.X / S;
		}

		/** Une image qui tient dans ce cadre (bRemplir : elle le couvre, coupée) ; faux si elle manque */
		bool Dessin(const FString& Chemin, float X, float Y, float L, float H, const FLinearColor& Teinte = Blanc, bool bRemplir = false, float Visee = 0.5f) const
		{
			// les images du lobby ont une petite taille (« _p ») : une grande image très réduite scintille
			const bool bPetite = !bRemplir && Chemin.StartsWith(TEXT("Data/Lobby/")) && L * S < 200.f;
			UTexture2D* Im = Chemin.IsEmpty() || !Maitre.IsValid() ? nullptr
				: Maitre->Image(bPetite ? FPaths::GetBaseFilename(Chemin, false) + TEXT("_p.") + FPaths::GetExtension(Chemin) : Chemin);
			if (!Im && bPetite && Maitre.IsValid()) { Im = Maitre->Image(Chemin); } // pas de petite taille : la grande
			if (!Im)
			{
				return false;
			}
			const FVector2f Ti(FMath::Max(1, Im->GetSizeX()), FMath::Max(1, Im->GetSizeY()));
			FSlateImageBrush Pinceau(Im, Ti);
			if (bRemplir)
			{
				const float K = FMath::Max(L / Ti.X, H / Ti.Y);
				const FVector2f Part(L / (Ti.X * K), H / (Ti.Y * K));
				const FVector2f Debut((1.f - Part.X) * Visee, (1.f - Part.Y) * 0.5f);
				Pinceau.SetUVRegion(FBox2f(Debut, Debut + Part));
				FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(P(X, Y))), &Pinceau, ESlateDrawEffect::None, Voiler(Teinte));
				return true;
			}
			const float K = FMath::Min(L / Ti.X, H / Ti.Y);
			const FVector2f Td = Ti * K;
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(Td * S, FSlateLayoutTransform(P(X + (L - Td.X) * 0.5f, Y + (H - Td.Y) * 0.5f))), &Pinceau, ESlateDrawEffect::None, Voiler(Teinte));
			return true;
		}

		float SuivreJauge(float& Affiche, float But) const
		{
			if (bSobre || Affiche < 0.f || FMath::Abs(But - Affiche) < .001f) { Affiche = But; }
			else { Affiche = FMath::Lerp(Affiche, But, 1.f - FMath::Exp(-16.f * Dt)); }
			return Affiche;
		}

		void Jauge(const FString& Nom, float X, float Y, float L, float Part, const FLinearColor& Couleur = Accent) const
		{
			Texte(Nom, X, Y, 22.f, Doux, Gras);
			Boite(X, Y + 18.f, L, 7.f, FLinearColor(1.f, 1.f, 1.f, 0.13f), 3.5f);
			// la barre se remplit quand la page arrive
			Boite(X, Y + 18.f, L * FMath::Clamp(Part * Doucir(DepuisPage() / 0.38f), 0.f, 1.f), 7.f, Couleur, 3.5f);
		}

		void EnTete(const FString& T, float X, float Y, float L, float Taille = 38.f) const
		{
			Texte(T, X, Y, Taille, Blanc, Titre, 0.f, L);
			Boite(X, Y + Taille * 0.62f, FMath::Min(64.f, L) * Doucir(DepuisPage() / .32f), 3.f, Accent);
		}

		// ---- Les zones cliquables ----

		static uint32 Cle(const TCHAR* Nom, int32 N = 0) { return HashCombine(GetTypeHash(FString(Nom)), GetTypeHash(N)) | 1u; }
		static uint32 Cle(const TCHAR* Nom, FName A) { return HashCombine(GetTypeHash(FString(Nom)), GetTypeHash(A.ToString())) | 1u; }

		bool EstTenue(uint32 K) const { return Maitre.IsValid() && Maitre->Tenue == K; }

		void Zone(uint32 K, float X, float Y, float L, float H, TFunction<void()> Faire) const
		{
			FZone& Z = Zones.AddDefaulted_GetRef();
			Z.B = FBox2f(P(X, Y), P(X + L, Y + H));
			Z.Cle = K;
			Z.Faire = MoveTemp(Faire);
		}

		/** Le bouton principal reste dans sa zone de clic pendant le survol. */
		void ActionPrincipale(float X, float Y, float L, float H, bool bActif, float Tenu, float TempsRestant = -1.f, bool bAnnuler = false) const
		{
			if (!bActif) { Boite(X,Y,L,H,FondCase,6.f); return; }
			const FLinearColor Teinte = FMath::Lerp(Accent, Blanc, Tenu * .32f);
			if (Tenu > .02f) Boite(X-4.f,Y-4.f,L+8.f,H+8.f,Accent.CopyWithNewOpacity(.19f*Tenu),9.f);
			Boite(X,Y,L,H,Teinte,6.f);
			if (TempsRestant >= 0.f)
			{
				// Les dix dernières secondes suivent le même temps serveur que les bips.
				Boite(X+8.f, Y+H-7.f, L-16.f, 4.f, Encre.CopyWithNewOpacity(.18f));
				if (TempsRestant > 0.f)
					Boite(X+8.f, Y+H-7.f, (L-16.f)*TempsRestant, 4.f, Encre);
			}
			else Boite(X+6.f,Y+H-4.f,(L-12.f)*Tenu,3.f,Encre.CopyWithNewOpacity(.28f));
			if (bAnnuler)
			{
				const float Dx = X + L - 38.f, Dy = Y + H * .5f;
				Ligne2({{Dx-9.f,Dy-9.f},{Dx+9.f,Dy+9.f}},Encre,3.f);
				Ligne2({{Dx+9.f,Dy-9.f},{Dx-9.f,Dy+9.f}},Encre,3.f);
			}
			else if (L > 490.f)
			{
				const float Dx = X + L - 34.f + (bSobre ? 0.f : 5.f*Tenu);
				Ligne2({{Dx-9.f,Y+H*.5f-10.f},{Dx,Y+H*.5f},{Dx-9.f,Y+H*.5f+10.f}},Encre,3.f);
			}
		}

		/** Un bouton principal ou sombre ; grisé s'il n'est pas actif (aucune zone) */
		void Bouton(uint32 K, const FString& T, float X, float Y, float L, float H, bool bPrincipal, bool bActif, TFunction<void()> Faire, float Taille = 26.f) const
		{
			const float Tenu = Chaud(K, bActif);
			if (bPrincipal)
			{
				ActionPrincipale(X, Y, L, H, bActif, Tenu);
				Texte(T, X + L * 0.5f, Y + H * 0.5f, Taille, bActif ? Encre : Faible, Titre, 0.5f, L - 60.f);
			}
			else
			{
				Panneau(X, Y, L, H, FMath::Lerp(Trait, Accent, Tenu), 8.f, FMath::Lerp(FondCase, FondActif, Tenu), 1.5f + Tenu);
				Texte(T, X + L * 0.5f, Y + H * 0.5f, Taille, bActif ? FMath::Lerp(Blanc, Accent, Tenu) : Faible, Gras, 0.5f, L - 20.f);
			}
			if (bActif)
			{
				Zone(K, X, Y, L, H, MoveTemp(Faire));
			}
		}

		/** Une case à choisir (carte, ligne de liste) : fond, liseré si choisie ou tenue */
		void Case(uint32 K, float X, float Y, float L, float H, bool bChoisie, TFunction<void()> Faire) const
		{
			const float Tenu = Chaud(K);
			const FLinearColor Dedans = FMath::Lerp(FondCase, FondActif, Tenu);
			Panneau(X, Y, L, H, bChoisie ? Accent : FMath::Lerp(Trait, FLinearColor(1.f, 1.f, 1.f, 0.80f), Tenu), 8.f,
				bChoisie ? FondActif : Dedans, bChoisie ? 2.5f : 1.5f + Tenu);
			Zone(K, X, Y, L, H, MoveTemp(Faire));
		}

		const FZone* Sous(const FGeometry& G, const FVector2D& Ecran) const
		{
			const FVector2f Ici = FVector2f(G.AbsoluteToLocal(Ecran));
			for (int32 I = Zones.Num() - 1; I >= 0; --I)
			{
				if (Zones[I].B.IsInside(Ici)) { return &Zones[I]; }
			}
			return nullptr;
		}

		/** La case la plus proche dans cette direction */
		void Deplacer(const FVector2f& Sens)
		{
			UHotPointEcranLobby* M = Maitre.Get();
			if (!M || Zones.Num() == 0)
			{
				return;
			}
			const FZone* Ici = Zones.FindByPredicate([M](const FZone& Z) { return Z.Cle == M->Tenue; });
			if (!Ici)
			{
				const FZone* Grand = Zones.FindByPredicate([](const FZone& Z) { return Z.Cle == Cle(TEXT("lancer")); });
				M->Tenue = Grand && M->Onglet == EHotPointOngletLobby::Jouer ? Grand->Cle : Zones[0].Cle;
				return;
			}
			if (ArticleMarche && !M->bMenu && M->Onglet == EHotPointOngletLobby::Marche)
			{
				const uint32 Achat = Cle(TEXT("acheter"));
				if (Sens.X < 0 && Ici->Cle == Achat) { M->Tenue = ArticleMarche; return; }
				if (Sens.X > 0 && Ici->Cle == ArticleMarche)
				{
					if (Zones.ContainsByPredicate([Achat](const FZone& Z) { return Z.Cle == Achat; })) M->Tenue = Achat;
					return;
				}
			}
			const FVector2f Centre = Ici->B.GetCenter();
			const FZone* Mieux = nullptr;
			float Note = TNumericLimits<float>::Max();
			for (const FZone& Z : Zones)
			{
				const FVector2f D = Z.B.GetCenter() - Centre;
				const float Avance = D.X * Sens.X + D.Y * Sens.Y;
				const float Cote = FMath::Abs(D.X * Sens.Y) + FMath::Abs(D.Y * Sens.X);
				if (Z.Cle != Ici->Cle && Avance > 4.f && Avance + 2.5f * Cote < Note)
				{
					Note = Avance + 2.5f * Cote;
					Mieux = &Z;
				}
			}
			if (Mieux) { M->Tenue = Mieux->Cle; }
		}

		void ChangerPage(UHotPointEcranLobby& M, int32 Sens) const
		{
			if (bDialogue || M.bMenu || (M.Onglet != EHotPointOngletLobby::Reserve && M.Onglet != EHotPointOngletLobby::Marche)) return;
			const int32 Page = FMath::Clamp(M.Feuille + Sens, 0, NombrePages - 1);
			if (M.Feuille == Page) return;
			M.Feuille = Page;
			M.Article = NAME_None;
			// Une validation immédiatement après la molette ne doit pas acheter le nouvel article.
			M.Tenue = Cle(TEXT("feuille"));
			Zones.Reset();
		}

		void Tourner(int32 Sens)
		{
			if (UHotPointEcranLobby* M = Maitre.Get(); M && !M->bMenu && !bDialogue)
			{
				const int32 N = static_cast<int32>(EHotPointOngletLobby::Nombre);
				const int32 Ici = MakeArrayView(OrdreOnglets).Find(M->Onglet);
				AllerA(*M, OrdreOnglets[(Ici + Sens + N) % N]);
				M->Tenue = Cle(TEXT("onglet"),static_cast<int32>(M->Onglet));
				Zones.Reset();
				// au clavier et à la manette, revenir sur JOUER tient LANCER LA PARTIE : Entrée lance, sans passer par le personnage
				if (M->Onglet == EHotPointOngletLobby::Jouer) { M->Tenue = Cle(TEXT("lancer")); }
			}
		}

		static void AllerA(UHotPointEcranLobby& M, EHotPointOngletLobby O)
		{
			M.Onglet = O;
			M.MotOnglet = EHotPointOngletLobby::Nombre;
			M.Feuille = 0;
			M.Categorie = O == EHotPointOngletLobby::Equipement ? 0 : -1;
			M.Article = NAME_None;
		}

		void Aller(EHotPointOngletLobby O) const
		{
			if (UHotPointEcranLobby* M = Maitre.Get()) { AllerA(*M, O); }
		}

		/** Une demande au serveur */
		TFunction<void()> Demande(EHotPointDemandeLobby Quoi, FName Article = NAME_None, int32 Nombre = 0, APlayerState* Qui = nullptr) const
		{
			TWeakObjectPtr<AHotPointLobbyJoueur> Can(Canal);
			TWeakObjectPtr<APlayerState> Autre(Qui);
			TWeakObjectPtr<UHotPointEcranLobby> Lui = Maitre;
			return [Can, Quoi, Article, Nombre, Autre, Lui]()
			{
				if (Quoi == EHotPointDemandeLobby::Pret && Nombre != 0 && Lui.IsValid() && Can.IsValid())
				{
					AHotPointLobbyJoueur* J = Can.Get();
					if (J->GetWorld()->WorldType == EWorldType::Game)
					{
						const AHotPointEtatJoueur* PS = Cast<AHotPointEtatJoueur>(J->EtatJoueur);
						const UHotPointSalon* S = UHotPointSalon::De(J->EtatJoueur);
						UHotPointLanceur* L = UHotPointLanceur::De(J->GetWorld());
						if (PS && S && L) { L->ChercherVille(PS->GetEquipe() == EHotPointEquipe::Police, Lui->ApparenceMontree(), S->GetChoix()); }
						return;
					}
				}
				if (Lui.IsValid()) { Lui->NoterDemande(Quoi, Article, Nombre); }
				if (AHotPointLobbyJoueur* J = Can.Get()) { J->ServerDemander(Quoi, Article, Nombre, Autre.Get()); }
			};
		}

		// ---- Le lobby ----

		/** Le décor plein écran. bVivant : il suit légèrement la souris (jamais derrière des personnages posés au sol) */
		void Arriere(const FVector2f& T, const TCHAR* Chemin, float Sombre, bool bVivant = false) const
		{
			// plein écran : hors de la toile, pour les écrans larges
			const FSlateRoundedBoxBrush Plein(FLinearColor::White, 0.f);
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(), &Plein, ESlateDrawEffect::None, FLinearColor(0.004f, 0.004f, 0.007f, 1.f));
			const FVector2f Avant = Decalage;
			const float Sa = S;
			Decalage = FVector2f::ZeroVector;
			S = 1.f;
			if (FondIci != Chemin)
			{
				FondAvant = FondIci;
				FondIci = Chemin;
				FondDepuis = Maintenant;
			}
			const float Arrive = bSobre || FondAvant.IsEmpty() ? 1.f : Doucir(static_cast<float>(Maintenant - FondDepuis) / 0.4f);
			if (Arrive < 1.f) { Decor(T, FondAvant, 1.f, bVivant); }
			Decor(T, Chemin, Arrive, bVivant);
			Boite(0.f, 0.f, T.X, T.Y, FLinearColor(0.f, 0.f, 0.f, Sombre));
			// les côtés assombris : les panneaux se lisent, le regard reste au milieu
			Degrade(0.f, 0.f, T.X * 0.30f, T.Y, FLinearColor(0.f, 0.f, 0.f, 0.62f), FLinearColor(0.f, 0.f, 0.f, 0.f), 0.f, Orient_Vertical);
			Degrade(T.X * 0.70f, 0.f, T.X * 0.30f, T.Y, FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.62f), 0.f, Orient_Vertical);
			Degrade(0.f, T.Y * 0.66f, T.X, T.Y * 0.34f, FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor(0.f, 0.f, 0.f, 0.80f));
			Decalage = Avant;
			S = Sa;
		}

		void Decor(const FVector2f& T, const FString& Chemin, float Opacite, bool bVivant) const
		{
			UTexture2D* Im = Maitre.IsValid() ? Maitre->Image(Chemin) : nullptr;
			if (!Im) { return; }
			const FVector2f Ti(FMath::Max(1, Im->GetSizeX()), FMath::Max(1, Im->GetSizeY()));
			FVector2f Vise(0.5f, 0.5f);
			float Zoom = 1.f;
			if (bVivant)
			{
				const FVector2f Souris = FVector2f(Gp->AbsoluteToLocal(FSlateApplication::Get().GetCursorPos())) / FVector2f(FMath::Max(1.f, T.X), FMath::Max(1.f, T.Y));
				const FVector2f But(FMath::Clamp(Souris.X, 0.f, 1.f), FMath::Clamp(Souris.Y, 0.f, 1.f));
				Regard += (But - Regard) * (1.f - FMath::Exp(-Dt * 3.f));
				Zoom = 1.045f;
				Vise = FVector2f(0.5f + 0.5f * (Regard.X - 0.5f), 0.5f + 0.5f * (Regard.Y - 0.5f));
			}
			const float K = FMath::Max(T.X / Ti.X, T.Y / Ti.Y) * Zoom;
			const FVector2f Part(T.X / (Ti.X * K), T.Y / (Ti.Y * K));
			const FVector2f Debut((1.f - Part.X) * FMath::Clamp(Vise.X, 0.f, 1.f), (1.f - Part.Y) * FMath::Clamp(Vise.Y, 0.f, 1.f));
			FSlateImageBrush Pinceau(Im, Ti);
			Pinceau.SetUVRegion(FBox2f(Debut, Debut + Part));
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(T, FSlateLayoutTransform(FVector2f::ZeroVector)), &Pinceau, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Opacite));
		}

		float DepuisPage() const { return bSobre ? 1.f : static_cast<float>(Maintenant - PageDepuis); }

		void PeindreLobby(UHotPointEcranLobby& M, const FVector2f& T) const
		{
			const bool bPolice = Moi && Moi->Camp == EHotPointEquipe::Police;
			const bool bAccueil = M.Onglet == EHotPointOngletLobby::Jouer;
			const bool bFigurants = bAccueil || M.Onglet == EHotPointOngletLobby::Personnage;
			// derrière les personnages en 3D, une image sans personne
			const bool bNouvelle = OngletVu != M.Onglet || bPoliceVue != bPolice;
			if (bNouvelle || CategorieVue != M.Categorie || FeuilleVue != M.Feuille)
			{
				const int32 Index = MakeArrayView(OrdreOnglets).Find(M.Onglet);
				const int32 Avant = MakeArrayView(OrdreOnglets).Find(OngletVu);
				SensPage = bNouvelle && Avant != INDEX_NONE ? (Index > Avant ? 1.f : -1.f) : 0.f;
				DureePage = bNouvelle ? 0.245f : 0.145f;
				CategorieVue = M.Categorie;
				FeuilleVue = M.Feuille;
				OngletVu = M.Onglet;
				bPoliceVue = bPolice;
				PageDepuis = Maintenant;
			}
			M.Presente = NAME_None;
			if (bFigurants)
			{
				Arriere(T, bPolice ? TEXT("Data/Images/LOBBY_POLICE.png") : TEXT("Data/Images/LOBBY_VOLEUR.png"), 0.06f);
				Figurants(M);
			}
			else
			{
				const TCHAR* Toile = bPolice ? TEXT("Data/Images/FOND_ARMURERIE.png") : TEXT("Data/Images/FOND_PLANQUE.png");
				float Sombre = 0.42f;
				if (M.Onglet == EHotPointOngletLobby::Marche) { Toile = bPolice ? TEXT("Data/Images/FOND_ARMURERIE.png") : TEXT("Data/Images/FOND_MARCHE.png"); Sombre = 0.f; }
				else if (M.Onglet == EHotPointOngletLobby::Garage) { Toile = TEXT("Data/Images/FOND_GARAGE.png"); Sombre = 0.f; }
				// une voiture est posée au sol : son décor ne bouge pas sous elle
				Arriere(T, Toile, Sombre, M.Onglet != EHotPointOngletLobby::Garage && !bSobre);
			}
			BarreDuHaut(M, T);
			if (!Canal || !Etat || !Moi || !Salon)
			{
				Texte(TEXT("CONNEXION AU LOBBY…"), 960.f, 540.f, 44.f, Doux, Titre, 0.5f);
				return;
			}
			const FHotPointBilanLobby& B = Canal->Bilan;
			bDialogue = !Canal->InvitePar.IsEmpty() || (B.Issue != EHotPointIssueLobby::Aucune && B.Numero != M.BilanVu);
			const bool bFenetre = M.bMenu || bDialogue;
			bDepartConfirme = Moi->bPret && !Moi->bAttendFin;
			// la page arrive en un cinquième de seconde : elle monte de quelques pixels et s'éclaire
			const float Arrivee = Doucir(DepuisPage() / DureePage);
			Voile = .35f + .65f * Arrivee;
			Glisse = (1.f - Arrivee) * (SensPage == 0.f ? 12.f : 0.f);
			const FVector2f Origine = Decalage;
			Decalage.X += 28.f * S * SensPage * (1.f-Arrivee);
			switch (M.Onglet)
			{
			case EHotPointOngletLobby::Jouer: PageJouer(M); break;
			case EHotPointOngletLobby::Equipement: PageEquipement(M); break;
			case EHotPointOngletLobby::Reserve: PageReserve(M); break;
			case EHotPointOngletLobby::Marche: PageMarche(M); break;
			case EHotPointOngletLobby::Garage: PageGarage(M); break;
			case EHotPointOngletLobby::Personnage: PagePersonnage(M); break;
			case EHotPointOngletLobby::Competences: PageCompetences(M); break;
			case EHotPointOngletLobby::Planque: PagePlanque(M); break;
			default: PageCarriere(M); break;
			}
			Decalage = Origine;
			Voile = 1.f;
			Glisse = 0.f;
			if (M.Onglet == EHotPointOngletLobby::Personnage || (M.Onglet == EHotPointOngletLobby::Garage && M.EstPresente()))
			{
				Boite(782.f,1020.f,356.f,38.f,Encre.CopyWithNewOpacity(.77f),6.f);
				Texte(bManette ? TEXT("Stick droit   /   Tourner") : TEXT("Glisser pour tourner le modèle"),960.f,1039.f,21.f,Doux,Gras,.5f,336.f);
			}
			if (M.Onglet != EHotPointOngletLobby::Marche && M.Onglet != EHotPointOngletLobby::Garage)
			{
				BoutonLancer();
			}
			if (!bFenetre) Touches();
			if (M.GetMessageDepuisS() < 3.5f && !Canal->Message.IsEmpty())
			{
				const float A = FMath::Clamp((3.5f - M.GetMessageDepuisS()) * 2.f, 0.f, 1.f);
				const FString Dit = HotPointUI::Majuscules(Canal->Message.Left(1)) + Canal->Message.Mid(1);
				const float YMessage = M.Onglet == EHotPointOngletLobby::Marche ? 786.f : 112.f;
				const float XMessage = M.Onglet == EHotPointOngletLobby::Marche ? 1085.f : 960.f;
				Panneau(XMessage - 290.f, YMessage, 580.f, 54.f, (Canal->bMessageBon ? Vert : Rouge) * FLinearColor(1.f, 1.f, 1.f, A), 10.f, FLinearColor(0.f, 0.f, 0.f, 0.9f * A), 2.f);
				Texte(Dit, XMessage, YMessage + 27.f, 25.f, FLinearColor(1.f, 1.f, 1.f, A), Gras, 0.5f, 540.f);
			}
			if (bFenetre)
			{
				// une fenêtre par-dessus : le reste n'est plus cliquable
				Zones.Reset();
				Boite(-Decalage.X/S,-Decalage.Y/S,T.X/S,T.Y/S,Encre.CopyWithNewOpacity(.75f));
				const int32 Type = M.bMenu ? 1 : !Canal->InvitePar.IsEmpty() ? 2 : 3;
				if (Type != FenetreVue)
				{
					FenetreVue = Type;
					FenetreDepuis = Maintenant;
					if (Type == 1) M.Tenue = Cle(TEXT("menu"),0);
					else M.Tenue = 0;
				}
				const float Ouverture = bSobre ? 1.f : Doucir(static_cast<float>(Maintenant-FenetreDepuis)/.18f);
				Voile = .48f+.52f*Ouverture;
				Glisse = 18.f*(1.f-Ouverture);
				if (M.bMenu) { FenetreMenu(M); }
				else if (!Canal->InvitePar.IsEmpty()) { FenetreInvitation(); }
				else { FenetreBilan(M, B); }
			}
			else { BilanMontre = 0; FenetreVue = 0; }
		}

		// Symboles dessinés dans la géométrie des onglets. Un trait continu par commande.
		void Pictogramme(EHotPointOngletLobby O, float X, float Y, const FLinearColor& Teinte) const
		{
			using E = EHotPointOngletLobby;
			auto TraitFin = [this,X,Y,Teinte](TArray<FVector2f> Points)
			{
				for (auto& V : Points) V += FVector2f(X,Y);
				Ligne2(Points,Teinte,2.4f);
			};
			switch (O)
			{
			case E::Jouer: TraitFin({{-8,-11},{11,0},{-8,11},{-8,-11}}); break;
			case E::Equipement: TraitFin({{-5,-10},{-2,-6},{2,-6},{5,-10},{10,-8},{8,0},{10,10},{-10,10},{-8,0},{-10,-8},{-5,-10}}); TraitFin({{-4,2},{4,2}}); break;
			case E::Reserve: TraitFin({{-11,-6},{0,-11},{11,-6},{11,6},{0,11},{-11,6},{-11,-6},{0,0},{11,-6}}); TraitFin({{0,0},{0,11}}); break;
			case E::Marche: TraitFin({{-10,-4},{10,-4},{12,10},{-12,10},{-10,-4}}); TraitFin({{-5,0},{-5,-8},{0,-11},{5,-8},{5,0}}); break;
			case E::Garage: TraitFin({{-13,7},{-13,1},{-9,-3},{-6,-9},{6,-9},{9,-3},{13,1},{13,7},{-13,7}}); TraitFin({{-9,-2},{9,-2}}); break;
			case E::Planque: TraitFin({{-13,0},{0,-11},{13,0},{9,0},{9,10},{3,10},{3,3},{-3,3},{-3,10},{-9,10},{-9,0},{-13,0}}); break;
			case E::Competences: TraitFin({{0,-12},{4,-4},{11,0},{4,4},{0,12},{-4,4},{-11,0},{-4,-4},{0,-12}}); break;
			case E::Carriere: TraitFin({{-11,9},{-11,-1},{-5,-1},{-5,9},{-5,-10},{4,-10},{4,9},{4,-5},{11,-5},{11,9},{-11,9}}); break;
			case E::Personnage: TraitFin({{-5,-6},{-3,-11},{3,-11},{5,-6},{3,-1},{-3,-1},{-5,-6}}); TraitFin({{-11,11},{-10,6},{-4,3},{4,3},{10,6},{11,11}}); break;
			default: break;
			}
		}

		void BarreDuHaut(UHotPointEcranLobby& M, const FVector2f& T) const
		{
			Boite(-Decalage.X/S,0.f,T.X/S,96.f,Encre.CopyWithNewOpacity(.94f));
			Boite(-Decalage.X/S,95.f,T.X/S,1.f,Trait);
			const bool bAgent = Salon && Salon->EstPolicier();
			const FLinearColor Camp = FLinearColor::FromSRGBColor(bAgent ? FColor(84,151,255) : FColor(255,136,68));
			for (int32 I=0; I<3; ++I) Penchee(40.f+I*14.f, 24.f+(2-I)*7.f, 10.f, 46.f-(2-I)*7.f, I==2 ? Accent : Blanc, .28f);
			Texte(TEXT("POINT CHAUD"),96.f,34.f,35.f,Blanc,Titre,0.f,188.f);
			Boite(97.f,61.f,10.f,10.f,Camp,5.f);
			Texte(bAgent ? TEXT("QG   /   POLICE") : TEXT("QG   /   VOLEURS"),117.f,66.f,18.f,Doux,Gras);
			const float X0 = 290.f;
			// Les largeurs ne dépendent que de la taille de police et du nom du commissariat.
			if (S != EchelleOnglets || bAgent != bAgentMesure)
			{
				EchelleOnglets = S;
				bAgentMesure = bAgent;
				float Total = 0.f;
				for (int32 I=0; I<UE_ARRAY_COUNT(OrdreOnglets); ++I)
				{
					Largeurs[I] = FMath::Max(87.f, Largeur(NomOnglet(OrdreOnglets[I], bAgent), 22.f, Gras)+27.f);
					Total += Largeurs[I];
				}
				for (float& L : Largeurs) L *= 1100.f/Total;
			}
			float X = X0;
			for (int32 I=0; I<UE_ARRAY_COUNT(OrdreOnglets); ++I)
			{
				const EHotPointOngletLobby O = OrdreOnglets[I];
				const bool bIci = O == M.Onglet;
				const float L = Largeurs[I];
				const uint32 K = Cle(TEXT("onglet"),static_cast<int32>(O));
				const float Tenu = Chaud(K);
				const FLinearColor Teinte = bIci ? Accent : FMath::Lerp(Doux,Blanc,Tenu);
				if (bIci)
				{
					const float Suivi = BandeL <= 0.f || bSobre ? 1.f : 1.f - FMath::Exp(-Dt * 25.f);
					BandeX += (X-BandeX)*Suivi;
					BandeL += (L-BandeL)*Suivi;
					Degrade(X,0.f,L,94.f,Accent.CopyWithNewOpacity(0.f),Accent.CopyWithNewOpacity(.13f));
				}
				else if (Tenu > .02f) Boite(X+1.f,6.f,L-2.f,82.f,Blanc.CopyWithNewOpacity(.08f*Tenu),6.f);
				Pictogramme(O,X+L*.5f,30.f-(bSobre ? 0.f : 3.f*Tenu),Teinte);
				Texte(NomOnglet(O,bAgent),X+L*.5f,65.f,22.f,Teinte,Gras,.5f,L-10.f);
				if (O == EHotPointOngletLobby::Competences && !bIci && Salon)
				{
					const UHotPointCompetences* Mes = UHotPointCompetences::De(Salon->GetOwner());
					if (Mes && Mes->PointsLibres(bAgent)>0) Boite(X+L*.5f+19.f,16.f,9.f,9.f,OrButin,4.5f);
				}
				Zone(K,X,4.f,L,88.f,[this,O](){ Aller(O); });
				X += L;
			}
			Boite(BandeX+4.f,91.f,BandeL-8.f,5.f,Accent,2.f);
			Boite(1399.f,19.f,1.f,58.f,Trait);
			if (Salon && Moi)
			{
				const bool bPolice = Salon->EstPolicier();
				const int32 N = Salon->GetNiveau(bPolice);
				Texte(TEXT("PROPRE"), 1480.f, 33.f, 19.f, Faible, Gras, 1.f);
				Compteur(ComptePropre, Salon->GetArgentPropre(), 33.f, Vert);
				Texte(TEXT("SALE"), 1480.f, 64.f, 19.f, Faible, Gras, 1.f);
				Compteur(CompteSale, Salon->GetArgentSale(), 64.f, OrButin);
				Texte(Moi->Nom, 1874.f, 30.f, 25.f, Blanc, Gras, 1.f, 210.f);
				const float Lg = Texte(HotPointCarriereTables::LibelleNiveau(bPolice, N), 1874.f, 56.f, 20.f, Doux, Normal, 1.f);
				if (bPolice) { Barrettes(1874.f - Lg - 10.f, 56.f, 18.f, HotPointCarriereTables::NumeroGrade(N), 1.f); }
				Boite(1674.f, 74.f, 200.f, 6.f, FLinearColor(1.f, 1.f, 1.f, 0.16f));
				Boite(1674.f, 74.f, 200.f * PartNiveau(bPolice), 6.f, Accent);
			}
		}

		/** Une somme qui défile jusqu'à sa nouvelle valeur ; ce qui vient de changer s'affiche à côté */
		void Compteur(FCompteur& F, int32 Vraie, float Y, const FLinearColor& Couleur) const
		{
			if (F.Vraie != Vraie)
			{
				if (F.bConnue) { F.Ecart = Vraie - F.Vraie; F.Depuis = Maintenant; }
				else { F.Vue = Vraie; }
				F.Vraie = Vraie;
				F.bConnue = true;
			}
			F.Vue += (Vraie - F.Vue) * (bSobre ? 1.0 : 1.0 - FMath::Exp(-Dt * 7.0));
			if (FMath::Abs(F.Vue - Vraie) < 1.0) { F.Vue = Vraie; }
			const float Age = static_cast<float>(Maintenant - F.Depuis);
			const float Eclat = F.Ecart != 0 ? FMath::Clamp(1.f - Age / 0.6f, 0.f, 1.f) : 0.f;
			Texte(Dollars(FMath::RoundToInt64(F.Vue)), 1496.f, Y, 26.f + 4.f * Eclat, FMath::Lerp(Couleur, Blanc, Eclat), Gras, 0.f, 107.f);
			// l'écart, à droite de sa somme
			if (F.Ecart != 0 && Age < 2.4f)
			{
				const float A = FMath::Clamp((2.4f - Age) / 0.5f, 0.f, 1.f);
				Texte((F.Ecart > 0 ? TEXT("+") : TEXT("")) + Milliers(F.Ecart), 1606.f + 8.f * Doucir(Age / 0.3f), Y, 21.f, (F.Ecart > 0 ? Vert : Rouge).CopyWithNewOpacity(A), Gras, 0.f, 58.f);
			}
		}

		float PartNiveau(bool bPolice) const
		{
			const int32 N = Salon->GetNiveau(bPolice);
			const int64 Bas = HotPointProgression::XpPourNiveau(N), Haut = HotPointProgression::XpPourNiveau(N + 1);
			return Haut > Bas ? FMath::Clamp(static_cast<float>(Salon->GetXp(bPolice) - Bas) / static_cast<float>(Haut - Bas), 0.f, 1.f) : 1.f;
		}

		void Touches() const
		{
			auto Touche = [this](float X, const TCHAR* K, const TCHAR* T) -> float
			{
				const float L = 22.f + FCString::Strlen(K) * 11.f;
				Panneau(X, 1022.f, L, 34.f, FLinearColor(1.f, 1.f, 1.f, 0.5f), 5.f, FLinearColor(0.f, 0.f, 0.f, 0.7f));
				Texte(K, X + L * 0.5f, 1039.f, 19.f, Blanc, Gras, 0.5f);
				return X + L + 10.f + Texte(T, X + L + 10.f, 1039.f, 22.f, Doux) + 26.f;
			};
			float X = Touche(40.f, bManette ? TEXT("B") : TEXT("Échap"), TEXT("Menu"));
			X = Touche(X, bManette ? TEXT("LB") : TEXT("A"), TEXT(""));
			X = Touche(X - 30.f, bManette ? TEXT("RB") : TEXT("E"), TEXT("Onglets"));
			if (NombrePages > 1) Touche(X,bManette ? TEXT("LT / RT") : TEXT("PgUp / PgDn"),TEXT("Page"));
			const bool bDepart = EstTenue(Cle(TEXT("lancer")));
			const TCHAR* Action = bDepart ? (bDepartConfirme ? TEXT("Annuler") : TEXT("Confirmer")) : TEXT("Choisir");
			Touche(1664.f, bManette ? TEXT("A") : TEXT("Entrée"), Action);
		}

		// ---- LANCER ----

		double CompteRestant() const
		{
			const UWorld* Monde = Etat ? Etat->GetWorld() : nullptr;
			const AGameStateBase* Jeu = Monde ? Monde->GetGameState() : nullptr;
			return Jeu && Etat->DepartA > 0.0 ? FMath::Max(0.0, Etat->DepartA - Jeu->GetServerWorldTimeSeconds()) : -1.0;
		}

		void BoutonLancer() const
		{
			const double Reste = CompteRestant();
			int32 Nb = 0, Prets = 0;
			for (const FHotPointLobbyMembre& A : Etat->Membres)
			{
				if (A.Groupe == Moi->Groupe && !A.bEnVille) { ++Nb; Prets += A.bPret ? 1 : 0; }
			}
			FString Gros = Nb > 1 ? TEXT("JE SUIS PRÊT") : TEXT("TROUVER UNE VILLE");
			bool bActif = true;
			const bool bEnLigne = Canal && Canal->GetWorld()->WorldType == EWorldType::Game;
			const bool bIndisponible = bEnLigne && !HotPointVilles::Configure();
			if (bIndisponible) { Gros = TEXT("SERVEURS HORS LIGNE"); bActif = false; }
			else if (bEnLigne && !Moi->bPret) { Gros = TEXT("TROUVER UNE VILLE"); }
			else if (Moi->bAttendFin) { Gros = TEXT("PARTIE EN COURS"); bActif = false; }
			else if (!Etat->bEntreeOuverte && !Moi->bPret) { Gros = TEXT("REJOINDRE LA SUIVANTE"); }
			else if (Moi->bPret && Reste == 0.0) { Gros = TEXT("DÉPART IMMINENT"); }
			else if (Moi->bPret && Reste > 0.0) { Gros = FString::Printf(TEXT("DÉPART DANS %d s"), FMath::CeilToInt32(Reste)); }
			else if (Moi->bPret) { Gros = Nb > 1 && Prets < Nb ? FString::Printf(TEXT("PRÊTS   %d / %d"), Prets, Nb) : TEXT("EN ATTENTE…"); }
			const float Part = Decompte.Part(Etat->DepartA, Reste, bDepartConfirme, bSobre);
			const uint32 K = Cle(TEXT("lancer"));
			const float X = 600.f, Y = 872.f, L = 720.f, H = 98.f;
			ActionPrincipale(X, Y, L, H, bActif, Chaud(K, bActif), Part, bDepartConfirme);
			// le compte à rebours s'entend, une fois par seconde
			const int32 Seconde = bDepartConfirme && Reste >= 0.0 && Reste <= 10.0 ? FMath::CeilToInt32(Reste) : -1;
			if (Seconde != SecondeDite)
			{
				SecondeDite = Seconde;
				if (Seconde > 0 && Seconde <= 10) { SonInterface(EHotPointSon::Compte); }
			}
			Texte(Gros, 960.f, Y + H * 0.5f, 66.f, bActif ? Encre : Faible, Titre, 0.5f, L - 90.f);
			Penchee(X + 38.f, Y + H + 6.f, L - 76.f, 42.f, FLinearColor(0.f, 0.f, 0.f, 0.88f));
			const int32 Voleurs = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_voleurs"), 10.f));
			const int32 Police = FMath::RoundToInt(HotPointPartieDonnees::Reglage(TEXT("places_forces"), 5.f));
			const FString Sous = bIndisponible ? FString(TEXT("Multijoueur uniquement  ·  Accès au QG et à la personnalisation"))
				: !bEnLigne && Moi->bAttendFin ? FString(TEXT("La suivante s'ouvre juste après celle-ci"))
				: (Moi->bPret ? FString(TEXT("Annuler ma participation"))
				: FString::Printf(TEXT("%s   /   %s%s     ·     %d contre %d     ·     Ville-Neuve"), Moi->Camp == EHotPointEquipe::Police ? TEXT("Policier") : TEXT("Voleur"),
					NomsTailles[FMath::Clamp<int32>(Moi->Taille, 1, 4) - 1], Moi->Taille > Nb && Moi->bCompleter ? TEXT(" à compléter") : TEXT(""), Voleurs, Police));
			Texte(Sous, 960.f, Y + H + 27.f, 24.f, Blanc, Normal, 0.5f, 600.f);
			if (bActif)
			{
				Zone(K, X, Y, L, H, Demande(EHotPointDemandeLobby::Pret, NAME_None, Moi->bPret ? 0 : 1));
			}
		}

		// ---- Les personnages en 3D (HotPointSceneLobby) ----

		void Figurants(UHotPointEcranLobby& M) const
		{
			const UHotPointSceneLobby* Scene = M.GetScene();
			UTextureRenderTarget2D* Im = Scene ? Scene->GetImage() : nullptr;
			if (!Im || !Moi)
			{
				return;
			}
			const float X0 = 960.f - UHotPointSceneLobby::Largeur * 0.5f, Y0 = 112.f;
			const float Apparu = Scene->GetApparition();
			if (Apparu <= 0.f)
			{
				// ses habits arrivent : rien plutôt qu'un personnage blanc
				Texte(TEXT("Il s'habille…"), 960.f, 560.f, 26.f, Doux, Normal, 0.5f);
				return;
			}
			// Ombres de contact sur le sol du decor, a la profondeur de chaque membre.
			// Les disques aplatis partagent la meme couche Slate avant la capture.
			++C;
			for (int32 I = 0; I < M.Montres.Num(); ++I)
			{
				const FVector2f Pieds = Scene->Pieds(I);
				const float Px = (Pieds.Y - Scene->Tete(I).Y) / 190.f;
				for (int32 J = 10; J > 0; --J)
				{
					const float R = (9.f + 4.5f * J) * Px;
					const FSlateRoundedBoxBrush Disque(FLinearColor::White, R * S);
					const FPaintGeometry G = Gp->ToPaintGeometry(FVector2f(2.f * R * S, 2.f * R * S),
						FSlateLayoutTransform(P(X0 + Pieds.X - R, Y0 + Pieds.Y - R)),
						FSlateRenderTransform(FScale2f(1.f, 0.16f)), FVector2f(0.5f, 0.5f));
					FSlateDrawElement::MakeBox(*Sortie, C, G, &Disque, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, (0.19f - 0.017f * J) * Apparu));
				}
			}
			// la capture donne l'opacité à l'envers : 1 là où il n'y a personne
			FSlateImageBrush Pinceau(Im, FVector2f(Im->SizeX, Im->SizeY));
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(UHotPointSceneLobby::Largeur * S, UHotPointSceneLobby::Hauteur * S), FSlateLayoutTransform(P(X0, Y0))),
				&Pinceau, ESlateDrawEffect::InvertAlpha, FLinearColor(1.f, 1.f, 1.f, Apparu));
			if (M.Onglet != EHotPointOngletLobby::Jouer)
			{
				return;
			}
			for (int32 I = 0; I < M.Montres.Num(); ++I)
			{
				const APlayerState* Qui = M.Montres[I].Get();
				const FHotPointLobbyMembre* A = Etat->Membres.FindByPredicate([Qui](const FHotPointLobbyMembre& B) { return Qui && B.Joueur == Qui; });
				if (!A) { continue; }
				const FVector2f Ou = Scene->Tete(I) + FVector2f(X0, Y0);
				const float Y = FMath::Max(Ou.Y - 22.f, 124.f);
				if (M.Montres.Num() > 1)
				{
					Boite(Ou.X - 78.f, Y - 17.f, 156.f, 34.f, FLinearColor(0.f, 0.f, 0.f, 0.62f), 6.f);
					Texte(A->Nom, Ou.X, Y, 22.f, A->bPret ? Vert : (A == Moi ? Accent : Blanc), Gras, 0.5f, 144.f);
				}
			}
			// cliquer sur soi ouvre l'onglet PERSONNAGE
			const FVector2f Ou = Scene->Tete(0) + FVector2f(X0, Y0);
			Zone(Cle(TEXT("figurant")), Ou.X - 80.f, Ou.Y + 10.f, 160.f, 850.f - Ou.Y, [this]() { Aller(EHotPointOngletLobby::Personnage); });
			if (EstTenue(Cle(TEXT("figurant"))))
			{
				const float Yd = M.Montres.Num() > 1 ? 808.f : 112.f;
				Boite(960.f - 120.f, Yd, 240.f, 36.f, FLinearColor(0.f, 0.f, 0.f, 0.8f), 8.f);
				Texte(TEXT("Changer de personnage"), 960.f, Yd + 18.f, 23.f, Accent, Gras, 0.5f);
			}
		}

		// ---- PERSONNAGE ----

		/** Une ligne « ◄ valeur ► » */
		void Fleches(const TCHAR* Nom, const FString& Valeur, float Y, TFunction<void(int32)> Changer) const
		{
			Texte(Nom, 54.f, Y, 24.f, Blanc, Titre);
			Panneau(106.f, Y + 18.f, 306.f, 50.f, Trait, 8.f, FondCase);
			Texte(Valeur, 259.f, Y + 43.f, 25.f, Blanc, Gras, 0.5f, 290.f);
			Bouton(Cle(Nom, 1), TEXT("<"), 54.f, Y + 18.f, 46.f, 50.f, false, true, [Changer]() { Changer(-1); }, 30.f);
			Bouton(Cle(Nom, 2), TEXT(">"), 418.f, Y + 18.f, 46.f, 50.f, false, true, [Changer]() { Changer(1); }, 30.f);
		}

		/** Une rangée de huit pastilles de couleur */
		void Pastilles(const TCHAR* Nom, float Y, const TArray<FLinearColor>& Couleurs, int32 Choisie, TFunction<void(int32)> Choisir) const
		{
			Texte(Nom, 54.f, Y, 24.f, Blanc, Titre);
			for (int32 I = 0; I < Couleurs.Num(); ++I)
			{
				const float X = 54.f + I * 52.f;
				const uint32 K = Cle(Nom, 10 + I);
				Boite(X, Y + 18.f, 46.f, 46.f, I == Choisie ? Accent : (EstTenue(K) ? Blanc : Trait), 10.f);
				Boite(X + 4.f, Y + 22.f, 38.f, 38.f, Couleurs[I], 8.f);
				Zone(K, X, Y + 18.f, 46.f, 46.f, [Choisir, I]() { Choisir(I); });
			}
		}

		static FString Lisible(FName Nom, const TCHAR* Vide)
		{
			if (Nom.IsNone()) { return Vide; }
			const FString T = Nom.ToString().Replace(TEXT("_"), TEXT(" ")).ToLower();
			return HotPointUI::Majuscules(T.Left(1)) + T.Mid(1);
		}

		void PagePersonnage(UHotPointEcranLobby& M) const
		{
			using namespace HotPointPersonnages;
			const FHotPointApparence A = M.ApparenceMontree();
			TWeakObjectPtr<UHotPointEcranLobby> Lui(&M);
			auto Suivant = [](const TArray<FName>& Liste, FName Ici, int32 Sens)
			{
				const int32 I = Liste.IndexOfByKey(Ici);
				return Liste.Num() ? Liste[((I == INDEX_NONE ? 0 : I + Sens) + Liste.Num()) % Liste.Num()] : NAME_None;
			};
			TArray<FName> Tenues, Coupes, Barbes;
			for (const FHotPointLigneTenue& T : ToutesLesTenues()) { if (TenuePermise(T, Moi->Camp)) { Tenues.Add(T.Nom); } }
			Coupes = PiecesDeLEmplacement(EmplacementCheveux());
			Coupes.Insert(NAME_None, 0);
			Barbes = PiecesDeLEmplacement(EmplacementBarbe());
			Barbes.Insert(NAME_None, 0);
			TArray<FLinearColor> Peaux, Teintes;
			for (const FHotPointLignePeau& L : ToutesLesPeaux()) { Peaux.Add(FLinearColor(L.r, L.g, L.b)); }
			for (const FHotPointLigneCouleurCheveux& L : ToutesLesCouleursCheveux()) { Teintes.Add(FLinearColor(L.r, L.g, L.b)); }

			Panneau(30.f, 114.f, 460.f, 890.f);
			EnTete(TEXT("PERSONNAGE"), 54.f, 146.f, 400.f);
			auto Poser = [Lui](TFunction<void(FHotPointApparence&)> Changer) { if (Lui.IsValid()) { FHotPointApparence B = Lui->ApparenceMontree(); Changer(B); Lui->Regler(B); } };
			Fleches(TEXT("TENUE"), Lisible(A.Tenue, TEXT("")), 204.f, [=](int32 Sens) { Poser([=](FHotPointApparence& B) { B.Tenue = Suivant(Tenues, B.Tenue, Sens); }); });
			Pastilles(TEXT("PEAU"), 306.f, Peaux, A.Peau, [=](int32 I) { Poser([=](FHotPointApparence& B) { B.Peau = static_cast<uint8>(I); }); });
			Fleches(TEXT("CHEVEUX"), Lisible(A.Cheveux, TEXT("Rasé")), 404.f, [=](int32 Sens) { Poser([=](FHotPointApparence& B) { B.Cheveux = Suivant(Coupes, B.Cheveux, Sens); }); });
			Fleches(TEXT("BARBE"), Lisible(A.Barbe, TEXT("Sans barbe")), 506.f, [=](int32 Sens) { Poser([=](FHotPointApparence& B) { B.Barbe = Suivant(Barbes, B.Barbe, Sens); }); });
			Pastilles(TEXT("COULEUR DES CHEVEUX"), 608.f, Teintes, A.CouleurCheveux, [=](int32 I) { Poser([=](FHotPointApparence& B) { B.CouleurCheveux = static_cast<uint8>(I); }); });
			const TCHAR* const Carrures[] = { TEXT("Mince"), TEXT("Svelte"), TEXT("Moyenne"), TEXT("Solide"), TEXT("Forte") };
			const int32 Carrure = FMath::Clamp(FMath::RoundToInt((Curseur(A.Corpulence) + 1.f) * 2.f), 0, 4);
			Fleches(TEXT("CARRURE"), Carrures[Carrure], 706.f, [=](int32 Sens) { Poser([=](FHotPointApparence& B) { B.Corpulence = Octet(FMath::Clamp(Carrure + Sens, 0, 4) * 0.5f - 1.f); }); });
			Bouton(Cle(TEXT("hasard")), TEXT("Au hasard"), 54.f, 812.f, 410.f, 48.f, false, true, [=]()
			{
				Poser([=](FHotPointApparence& B)
				{
					B.Peau = static_cast<uint8>(FMath::RandHelper(FMath::Max(1, Peaux.Num())));
					B.CouleurCheveux = static_cast<uint8>(FMath::RandHelper(FMath::Max(1, Teintes.Num())));
					B.Cheveux = Coupes[FMath::RandHelper(Coupes.Num())];
					B.Barbe = Barbes[FMath::RandHelper(Barbes.Num())];
					B.Corpulence = Octet(FMath::RandHelper(5) * 0.5f - 1.f);
				});
			}, 24.f);
			Texte(M.Brouillon.IsSet() ? TEXT("Enregistrement…") : TEXT("Enregistré : tu le gardes à chaque partie"), 259.f, 894.f, 21.f, M.Brouillon.IsSet() ? Doux : Vert, Normal, 0.5f, 410.f);
			Texte(TEXT("En ville, on ne change plus de tenue"), 259.f, 926.f, 20.f, Faible, Normal, 0.5f, 410.f);

			Bouton(Cle(TEXT("tourner"), 1), TEXT("<"), 560.f, 480.f, 54.f, 70.f, false, true, [Lui]() { if (Lui.IsValid()) { Lui->Angle -= 45.f; } }, 36.f);
			Bouton(Cle(TEXT("tourner"), 2), TEXT(">"), 1306.f, 480.f, 54.f, 70.f, false, true, [Lui]() { if (Lui.IsValid()) { Lui->Angle += 45.f; } }, 36.f);

			// ce que sa tenue change dans le jeu : la description donnée à la police
			Panneau(1430.f, 114.f, 460.f, 300.f);
			FHotPointLigneTenue L;
			const bool bPolice = Moi->Camp == EHotPointEquipe::Police;
			EnTete(bPolice ? TEXT("EN SERVICE") : TEXT("LES TÉMOINS"), 1454.f, 146.f, 400.f, 34.f);
			Texte(bPolice ? TEXT("L'uniforme se reconnaît de loin :") : TEXT("Ce qu'un témoin dira de toi :"), 1454.f, 196.f, 23.f, Doux, Normal, 0.f, 410.f);
			float Y = 234.f;
			if (!bPolice && TrouverTenue(A.Tenue, L))
			{
				for (const FName Mot : Liste(L.etiquettes))
				{
					if (Y > 380.f) { break; }
					Boite(1454.f, Y - 4.f, 9.f, 9.f, Accent, 4.5f);
					Texte(Lisible(Mot, TEXT("")), 1478.f, Y, 24.f, Blanc, Gras, 0.f, 390.f);
					Y += 34.f;
				}
			}
			else if (bPolice)
			{
				Texte(TEXT("les voleurs te voient arriver,"), 1454.f, Y, 23.f, Blanc, Gras, 0.f, 410.f);
				Texte(TEXT("les passants te font confiance."), 1454.f, Y + 32.f, 23.f, Blanc, Gras, 0.f, 410.f);
			}
		}

		// ---- JOUER ----

		void PageJouer(UHotPointEcranLobby& M) const
		{
			const bool bPolice = Moi->Camp == EHotPointEquipe::Police;
			const bool bChef = Moi->bChef;
			Panneau(30.f, 114.f, 460.f, 890.f);
			EnTete(TEXT("PRÉPARATION"), 54.f, 146.f, 400.f);
			Texte(TEXT("TON CAMP"), 54.f, 200.f, 25.f, Blanc, Titre);
			const UHotPointCarriere* Car = UHotPointCarriere::De(Canal->EtatJoueur);
			const bool bPoliceOuverte = Salon->GetNiveau(false) >= 12 || (Car && Car->PoliceGardee()); // T22 : une Légende repartie la garde
			for (int32 I = 0; I < 2; ++I)
			{
				const float X = 54.f + I * 210.f;
				const bool bIci = (I == 1) == bPolice;
				const uint32 K = Cle(TEXT("camp"), I);
				Case(K, X, 222.f, 200.f, 186.f, bIci, Demande(EHotPointDemandeLobby::Camp, NAME_None, I + 1));
				const bool bFerme = I == 1 && !bPoliceOuverte;
				Dessin(I == 1 ? TEXT("Data/Images/CHG_POLICE_2.png") : TEXT("Data/Images/CHG_VOLEUR_2.png"), X + 4.f, 226.f, 192.f, 178.f, bFerme ? FLinearColor(0.25f, 0.25f, 0.3f, 1.f) : FLinearColor(0.85f, 0.85f, 0.85f, 1.f), true, 0.5f);
				Boite(X + 4.f, 340.f, 192.f, 64.f, FLinearColor(0.f, 0.f, 0.f, 0.72f));
				Texte(I == 1 ? TEXT("POLICIER") : TEXT("VOLEUR"), X + 100.f, 359.f, 30.f, bIci ? Accent : Blanc, Titre, 0.5f);
				Texte(I == 1 ? (bFerme ? TEXT("S'ouvre au niveau 12") : TEXT("Arrête les voleurs")) : TEXT("Braque et sors vivant"), X + 100.f, 388.f, 18.f, Doux, Normal, 0.5f, 184.f);
				if (bIci) { Ligne2({ { X + 160.f, 246.f }, { X + 170.f, 257.f }, { X + 187.f, 236.f } }, Accent, 5.f); }
			}
			Texte(TEXT("TAILLE DE L'ÉQUIPE"), 54.f, 438.f, 25.f, Blanc, Titre);
			for (int32 I = 0; I < 4; ++I)
			{
				const float X = 54.f + I * 104.f;
				const bool bIci = Moi->Taille == I + 1;
				const uint32 K = Cle(TEXT("taille"), I);
				Case(K, X, 460.f, 98.f, 74.f, bIci, Demande(EHotPointDemandeLobby::Taille, NAME_None, I + 1));
				if (bIci) { Boite(X + 3.f, 463.f, 92.f, 68.f, Accent, 10.f); }
				Texte(FString::FromInt(I + 1), X + 49.f, 483.f, 32.f, bIci ? Encre : Blanc, Titre, 0.5f);
				Texte(NomsTailles[I], X + 49.f, 514.f, 20.f, bIci ? Encre : Doux, Gras, 0.5f, 90.f);
			}
			if (Moi->Taille > 1)
			{
				const uint32 K = Cle(TEXT("completer"));
				Panneau(54.f, 548.f, 410.f, 46.f, EstTenue(K) ? Accent : Trait, 8.f, FondCase);
				Panneau(66.f, 559.f, 24.f, 24.f, Moi->bCompleter ? Accent : Doux, 4.f, FLinearColor(0.f, 0.f, 0.f, 0.8f), 2.f);
				if (Moi->bCompleter) { Ligne2({ { 71.f, 571.f }, { 77.f, 577.f }, { 86.f, 565.f } }, Accent, 4.f); }
				Texte(TEXT("Compléter avec d'autres joueurs"), 104.f, 571.f, 23.f, Blanc, Normal, 0.f, 350.f);
				Zone(K, 54.f, 548.f, 410.f, 46.f, Demande(EHotPointDemandeLobby::Completer, NAME_None, Moi->bCompleter ? 0 : 1));
			}
			// le groupe : ses membres, les places libres
			TArray<const FHotPointLobbyMembre*> Groupe, Autres;
			for (const FHotPointLobbyMembre& A : Etat->Membres)
			{
				if (A.Groupe == Moi->Groupe) { Groupe.Add(&A); }
				else if (!A.bEnVille) { Autres.Add(&A); }
			}
			Texte(FString::Printf(TEXT("TON ÉQUIPE  %d / %d"), Groupe.Num(), Moi->Taille), 54.f, 624.f, 25.f, Blanc, Titre);
			for (int32 I = 0; I < Moi->Taille; ++I)
			{
				const FHotPointLobbyMembre* A = Groupe.IsValidIndex(I) ? Groupe[I] : nullptr;
				const FLinearColor EtatPlace = !A ? Trait : A->bEnVille ? Doux : A->bPret ? Vert : Faible;
				Boite(464.f - (Moi->Taille-I)*31.f, 621.f, 25.f, 6.f, EtatPlace, 3.f);
			}
			float Y = 646.f;
			for (int32 I = 0; I < Moi->Taille; ++I, Y += 48.f)
			{
				Panneau(54.f, Y, 410.f, 44.f, Trait, 8.f, FondCase);
				if (!Groupe.IsValidIndex(I))
				{
					Texte(Moi->bCompleter ? TEXT("Place libre (complétée au départ)") : TEXT("Place libre"), 72.f, Y + 22.f, 21.f, Faible, Normal, 0.f, 380.f);
					continue;
				}
				const FHotPointLobbyMembre& A = *Groupe[I];
				const bool bCouronne = A.bChef && Groupe.Num() > 1;
				if (bCouronne)
				{
					Ligne2({ { 70.f, Y + 29.f }, { 67.f, Y + 15.f }, { 73.f, Y + 21.f }, { 78.f, Y + 12.f }, { 83.f, Y + 21.f }, { 89.f, Y + 15.f }, { 86.f, Y + 29.f }, { 70.f, Y + 29.f } }, Accent, 2.5f);
				}
				Texte(A.Nom, bCouronne ? 98.f : 72.f, Y + 22.f, 24.f, &A == Moi ? Accent : Blanc, Gras, 0.f, bCouronne ? 160.f : 186.f);
				Texte(A.bEnVille ? TEXT("EN VILLE") : (A.bPret ? TEXT("PRÊT") : TEXT("PAS PRÊT")), 350.f, Y + 22.f, 19.f, A.bEnVille ? Doux : (A.bPret ? Vert : Faible), Gras, 1.f);
				if (A.Camp == EHotPointEquipe::Police) { Barrettes(450.f, Y + 22.f, 22.f, HotPointCarriereTables::NumeroGrade(A.Niveau), 1.f); }
				else { Texte(FString::Printf(TEXT("Niv. %d"), A.Niveau), 450.f, Y + 22.f, 20.f, Doux, Normal, 1.f); }
			}
			Y += 8.f;
			if (Groupe.Num() > 1)
			{
				Bouton(Cle(TEXT("quitter")), TEXT("Quitter l'équipe"), 54.f, Y, 410.f, 40.f, false, true, Demande(EHotPointDemandeLobby::QuitterGroupe), 22.f);
				Y += 48.f;
			}
			for (int32 I = 0; I < Autres.Num() && Y < 950.f; ++I, Y += 44.f)
			{
				const FHotPointLobbyMembre& A = *Autres[I];
				Texte(A.Nom, 72.f, Y + 20.f, 22.f, Doux, Normal, 0.f, 190.f);
				Bouton(Cle(TEXT("inviter"), A.Joueur ? A.Joueur->GetPlayerId() : 0), TEXT("Inviter"), 324.f, Y, 140.f, 38.f, false, bChef && A.Joueur != nullptr, Demande(EHotPointDemandeLobby::Inviter, NAME_None, 0, A.Joueur), 21.f);
			}
			if (Autres.Num() == 0 && Groupe.Num() < Moi->Taille && Y < 960.f)
			{
				Texte(TEXT("Personne d'autre au lobby pour l'instant"), 259.f, Y + 18.f, 20.f, Faible, Normal, 0.5f, 400.f);
			}

			if (Y < 812.f) { ProchainDeblocage(54.f, 846.f); }

			// à droite : ce qu'il emporte, sa voiture, sa dernière partie
			const FHotPointChoixSalon& Q = Salon->GetChoix();
			Panneau(1430.f, 114.f, 460.f, 300.f);
			EnTete(TEXT("ÉQUIPEMENT"), 1454.f, 146.f, 400.f, 34.f);
			const FHotPointArticle* Arme = HotPointBoutique::Trouver(Q.Arme);
			const FHotPointArticle* Gilet = HotPointBoutique::Trouver(Q.Gilet);
			const FHotPointArticle* Pistolet = HotPointBoutique::Trouver(TEXT("ARME_PISTOLET"));
			PetiteCase(1454.f, 190.f, TEXT("Arme 1"), Pistolet);
			PetiteCase(1594.f, 190.f, TEXT("Arme 2"), Arme);
			PetiteCase(1734.f, 190.f, TEXT("Gilet"), Gilet ? Gilet : (bPolice ? HotPointBoutique::Trouver(TEXT("GILET_SERVICE")) : nullptr));
			Bouton(Cle(TEXT("vers"), 1), TEXT("Modifier l'équipement"), 1454.f, 352.f, 412.f, 46.f, false, true, [this]() { Aller(EHotPointOngletLobby::Equipement); }, 24.f);

			Panneau(1430.f, 430.f, 460.f, 250.f);
			EnTete(TEXT("VÉHICULE"), 1454.f, 462.f, 400.f, 34.f);
			const FHotPointArticle* V = HotPointBoutique::Trouver(Q.Voiture);
			V = V ? V : HotPointBoutique::VoitureDeDepart(bPolice);
			if (V)
			{
				if (!Dessin(Icone(*V), 1446.f, 500.f, 200.f, 120.f)) { Silhouette(1456.f, 526.f, 180.f, Doux); }
				Texte(NomCourt(*V), 1660.f, 502.f, 25.f, Blanc, Titre, 0.f, 210.f);
				JaugesVoiture(*V, 1660.f, 534.f, 206.f, 46.f, 2);
			}
			Bouton(Cle(TEXT("vers"), 2), TEXT("Changer de véhicule"), 1454.f, 620.f, 412.f, 46.f, false, true, [this]() { Aller(EHotPointOngletLobby::Garage); }, 24.f);

			Panneau(1430.f, 696.f, 460.f, 190.f, (bPolice ? Accent : Rouge).CopyWithNewOpacity(.55f));
			Risques(1454.f, 722.f);
			const FHotPointBilanLobby& B = Canal->Bilan;
			if (B.Issue != EHotPointIssueLobby::Aucune)
			{
				Bouton(Cle(TEXT("bilan")), TEXT("Revoir ma dernière partie"), 1430.f, 902.f, 460.f, 46.f, false, true, [this]() { if (Maitre.IsValid()) { Maitre->BilanVu = 0; } }, 24.f);
			}
		}

		/** Le prochain article qui s'ouvre pour lui, et l'expérience qui manque : une raison de repartir */
		void ProchainDeblocage(float X, float Y) const
		{
			const bool bPolice = Salon->EstPolicier();
			const int32 Niveau = Salon->GetNiveau(bPolice);
			const FHotPointArticle* Suivant = nullptr;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (!A.PourCamp(bPolice) || A.bKit || A.NiveauPour(bPolice) <= Niveau || !Tenable(A)) { continue; }
				if (!Suivant || A.NiveauPour(bPolice) < Suivant->NiveauPour(bPolice)) { Suivant = &A; }
			}
			if (!Suivant) { return; }
			const int32 Voulu = Suivant->NiveauPour(bPolice);
			Texte(TEXT("PROCHAIN DÉBLOCAGE"), X, Y, 25.f, Blanc, Titre);
			Panneau(X, Y + 22.f, 410.f, 114.f, Trait, 8.f, FondCase);
			DessinArticle(*Suivant, X + 14.f, Y + 32.f, 120.f, 94.f, Blanc);
			Texte(NomCourt(*Suivant), X + 152.f, Y + 50.f, 24.f, Blanc, Gras, 0.f, 244.f);
			Texte(HotPointCarriereTables::LibelleNiveau(bPolice, Voulu), X + 152.f, Y + 78.f, 20.f, Accent, Gras, 0.f, 244.f);
			const int64 Bas = HotPointProgression::XpPourNiveau(Niveau), Haut = HotPointProgression::XpPourNiveau(Voulu), Xp = Salon->GetXp(bPolice);
			Boite(X + 152.f, Y + 96.f, 244.f, 6.f, FLinearColor(1.f, 1.f, 1.f, 0.14f), 3.f);
			Boite(X + 152.f, Y + 96.f, 244.f * FMath::Clamp(Haut > Bas ? static_cast<float>(Xp - Bas) / static_cast<float>(Haut - Bas) : 1.f, 0.02f, 1.f), 6.f, Accent, 3.f);
			Texte(FString::Printf(TEXT("Encore %s XP"), *Milliers(FMath::Max<int64>(0, Haut - Xp))), X + 152.f, Y + 119.f, 19.f, Doux, Normal, 0.f, 244.f);
		}

		void PetiteCase(float X, float Y, const TCHAR* Nom, const FHotPointArticle* A) const
		{
			Panneau(X, Y, 132.f, 150.f, A ? Trait : FLinearColor(1.f, 1.f, 1.f, 0.10f), 8.f, FondCase);
			Texte(Nom, X + 66.f, Y + 18.f, 18.f, Faible, Normal, 0.5f);
			if (A)
			{
				DessinArticle(*A, X + 20.f, Y + 32.f, 92.f, 76.f, Blanc);
				Texte(NomCourt(*A), X + 66.f, Y + 128.f, 19.f, Blanc, Gras, 0.5f, 120.f);
			}
			else
			{
				Texte(TEXT("Aucun"), X + 66.f, Y + 78.f, 20.f, Faible, Normal, 0.5f);
			}
		}

		void Risques(float X, float Y) const
		{
			const bool bService = Salon->EstPolicier();
			// Les trois repères viennent de la même table que l’horloge de la partie.
			static const FString Convoi = FHotPointTextes::Temps(HotPointPartieDonnees::Debut(EHotPointMomentPartie::Swat)).ToString();
			static const FString Bouclage = FHotPointTextes::Temps(HotPointPartieDonnees::Debut(EHotPointMomentPartie::Armee)).ToString();
			static const FString Fin = FHotPointTextes::Temps(HotPointPartieDonnees::Debut(EHotPointMomentPartie::Bilan)).ToString();
			Texte(bService ? TEXT("EN SERVICE") : TEXT("VALEUR EN JEU"), X,Y,27.f,Blanc,Titre);
			Texte(bService ? FString(TEXT("Commissariat")) : Dollars(Salon->ValeurChoix(Salon->GetChoix())),
				X+402.f,Y,25.f,bService ? Accent : OrButin,Gras,1.f,178.f);
			const auto Repere = [this,X,Y](float Dx, const FString& Temps, const TCHAR* Nom, const FLinearColor& Couleur)
			{
				Texte(Temps,X+Dx,Y+48.f,29.f,Couleur,Gras);
				Texte(Nom,X+Dx,Y+77.f,20.f,Doux,Normal,0.f,131.f);
			};
			Repere(0.f,Convoi,TEXT("Butin +25 %"),Accent);
			Repere(151.f,Bouclage,TEXT("Militaires"),Blanc);
			Repere(300.f,Fin,TEXT("Fin"),Rouge);
			Boite(X,Y+96.f,402.f,1.f,Trait);
			Texte(bService ? TEXT("Ton équipement est protégé.") : TEXT("Arrêté ou hors délai, tu perds ton équipement."),
				X,Y+116.f,21.f,Blanc,Gras,0.f,405.f);
			Texte(bService ? TEXT("Retrouve-le au commissariat.") : TEXT("Tué, tu laisses ton sac. La poche sûre reste à toi."),
				X,Y+142.f,20.f,Doux,Normal,0.f,405.f);
		}

		/** Une voiture dessinée au trait, quand sa photo manque */
		void Silhouette(float X, float Y, float L, const FLinearColor& Couleur) const
		{
			const float K = L / 180.f;
			auto Q = [&](float A, float B) { return FVector2f(X + A * K, Y + B * K); };
			Ligne2({ Q(4, 50), Q(6, 34), Q(40, 27), Q(66, 8), Q(116, 8), Q(142, 28), Q(174, 35), Q(176, 50), Q(156, 50) }, Couleur, 3.f);
			Ligne2({ Q(124, 50), Q(60, 50) }, Couleur, 3.f);
			Ligne2({ Q(28, 50), Q(4, 50) }, Couleur, 3.f);
			for (const float Cx : { 44.f, 140.f })
			{
				TArray<FVector2f> R;
				for (int32 I = 0; I <= 20; ++I) { R.Add(Q(Cx + 15.f * FMath::Cos(I * UE_TWO_PI / 20.f), 51.f + 15.f * FMath::Sin(I * UE_TWO_PI / 20.f))); }
				Ligne2(R, Couleur, 3.f);
			}
		}

		void DessinArticle(const FHotPointArticle& A, float X, float Y, float L, float H, const FLinearColor& Teinte) const
		{
			if (A.Categorie != EHotPointCategorieArticle::Accessoire && Dessin(Icone(A), X, Y, L, H, Teinte))
			{
				return;
			}
			if (A.Categorie == EHotPointCategorieArticle::Voiture)
			{
				const float La = FMath::Min(L, H * 2.4f);
				Silhouette(X + (L - La) * 0.5f, Y + (H - La * 0.38f) * 0.5f, La, Teinte);
				return;
			}
			const float K = FMath::Min(L, H) / 100.f;
			const float X0 = X + (L - 100.f * K) * 0.5f, Y0 = Y + (H - 100.f * K) * 0.5f;
			auto Q = [&](float a, float b) { return FVector2f(X0 + a * K, Y0 + b * K); };
			// T38 (31/12) : mêlée et non létal n'ont pas d'image ; sans ces traits, tous les huit montraient la meuleuse
			auto RondObjet = [&](float cx, float cy, float r, float e)
			{
				TArray<FVector2f> R;
				for (int32 I = 0; I <= 20; ++I) { R.Add(Q(cx + r * FMath::Cos(I * UE_TWO_PI / 20.f), cy + r * FMath::Sin(I * UE_TWO_PI / 20.f))); }
				Ligne2(R, Teinte, e * K);
			};
			auto TraitObjet = [&](std::initializer_list<FVector2D> Points, float e)
			{
				TArray<FVector2f> R;
				for (const FVector2D& V : Points) { R.Add(Q(V.X, V.Y)); }
				Ligne2(R, Teinte, e * K);
			};
			if (A.Categorie == EHotPointCategorieArticle::Accessoire)
			{
				DessinAccessoire(A.Objet, TraitObjet, RondObjet);
			}
			else if (A.Objet == TEXT("MATRAQUE"))
			{
				TraitObjet({ { 30, 72 }, { 84, 14 } }, 9.f);
				TraitObjet({ { 14, 89 }, { 32, 70 } }, 14.f);
				RondObjet(12.f, 91.f, 5.f, 4.f);
			}
			else if (A.Objet == TEXT("BATTE"))
			{
				TraitObjet({ { 16, 86 }, { 42, 61 } }, 6.f);
				TraitObjet({ { 40, 63 }, { 62, 41 } }, 11.f);
				TraitObjet({ { 60, 43 }, { 84, 18 } }, 18.f);
				TraitObjet({ { 10, 84 }, { 18, 92 } }, 7.f);
			}
			else if (A.Objet == TEXT("MACHETTE"))
			{
				TraitObjet({ { 30, 66 }, { 70, 18 }, { 88, 10 }, { 86, 32 }, { 42, 76 }, { 30, 66 } }, 6.f);
				TraitObjet({ { 34, 72 }, { 13, 92 } }, 13.f);
			}
			else if (A.Objet == TEXT("POING_AMERICAIN"))
			{
				for (const FVector2D& C0 : { FVector2D(21, 40), FVector2D(40, 34), FVector2D(60, 34), FVector2D(79, 40) }) { RondObjet(C0.X, C0.Y, 9.f, 6.f); }
				TraitObjet({ { 14, 52 }, { 24, 70 }, { 50, 76 }, { 76, 70 }, { 86, 52 } }, 9.f);
			}
			else if (A.Objet == TEXT("HACHE_POMPIER"))
			{
				TraitObjet({ { 16, 92 }, { 68, 28 } }, 8.f);
				TraitObjet({ { 58, 18 }, { 82, 8 }, { 94, 36 }, { 80, 46 }, { 68, 28 }, { 58, 18 } }, 6.f);
				TraitObjet({ { 60, 22 }, { 42, 12 } }, 5.f);
			}
			else if (A.Objet == TEXT("TASER"))
			{
				TraitObjet({ { 10, 30 }, { 76, 30 }, { 76, 52 }, { 50, 52 }, { 42, 82 }, { 22, 82 }, { 30, 52 }, { 10, 52 }, { 10, 30 } }, 6.f);
				TraitObjet({ { 76, 36 }, { 92, 36 } }, 4.f);
				TraitObjet({ { 76, 46 }, { 92, 46 } }, 4.f);
			}
			else if (A.Objet == TEXT("SPRAY_POIVRE"))
			{
				TraitObjet({ { 28, 38 }, { 58, 38 }, { 58, 92 }, { 28, 92 }, { 28, 38 } }, 6.f);
				TraitObjet({ { 35, 38 }, { 35, 24 }, { 54, 24 }, { 54, 38 } }, 5.f);
				TraitObjet({ { 66, 20 }, { 82, 12 } }, 4.f);
				TraitObjet({ { 68, 28 }, { 90, 28 } }, 4.f);
				TraitObjet({ { 66, 36 }, { 82, 44 } }, 4.f);
			}
			else if (A.Objet == TEXT("BATON_ELECTRIQUE"))
			{
				TraitObjet({ { 12, 92 }, { 30, 72 } }, 14.f);
				TraitObjet({ { 30, 72 }, { 66, 34 } }, 7.f);
				RondObjet(70.f, 30.f, 6.f, 5.f);
				TraitObjet({ { 76, 28 }, { 86, 24 }, { 80, 16 }, { 94, 8 } }, 4.f);
			}
			else if (A.Objet == TEXT("PIED_DE_BICHE"))
			{
				Ligne2({ Q(14, 92), Q(70, 22), Q(82, 12), Q(93, 20), Q(90, 34) }, Teinte, 9.f * K);
				Ligne2({ Q(14, 92), Q(6, 90) }, Teinte, 9.f * K);
			}
			else
			{
				// disque : la disqueuse ; par défaut aussi
				TArray<FVector2f> R, Q2;
				for (int32 I = 0; I <= 28; ++I)
				{
					R.Add(Q(38.f + 30.f * FMath::Cos(I * UE_TWO_PI / 28.f), 58.f + 30.f * FMath::Sin(I * UE_TWO_PI / 28.f)));
					Q2.Add(Q(38.f + 8.f * FMath::Cos(I * UE_TWO_PI / 28.f), 58.f + 8.f * FMath::Sin(I * UE_TWO_PI / 28.f)));
				}
				Ligne2(R, Teinte, 6.f * K);
				Ligne2(Q2, Teinte, 5.f * K);
				Ligne2({ Q(52, 48), Q(94, 22) }, Teinte, 14.f * K);
			}
		}

		/** T16 : un dessin au trait par accessoire (les armes ont leur photo ; eux non) */
		template<typename FTrait, typename FRond>
		static void DessinAccessoire(FName Mod, const FTrait& T, const FRond& R)
		{
			const FString N = Mod.ToString();
			if (N == TEXT("MOD_SILENCIEUX") || N == TEXT("MOD_COMPENSATEUR") || N == TEXT("MOD_FREIN_BOUCHE") || N == TEXT("MOD_CACHE_FLAMME"))
			{
				const float Long = N == TEXT("MOD_SILENCIEUX") ? 8.f : 40.f;
				T({ { Long, 36 }, { 86, 36 }, { 86, 64 }, { Long, 64 }, { Long, 36 } }, 6.f);
				T({ { 86, 50 }, { 96, 50 } }, 14.f);
				if (N == TEXT("MOD_SILENCIEUX")) { T({ { 24, 36 }, { 24, 64 } }, 4.f); T({ { 70, 36 }, { 70, 64 } }, 4.f); }
				else if (N == TEXT("MOD_COMPENSATEUR")) { T({ { 52, 36 }, { 52, 48 } }, 5.f); T({ { 64, 36 }, { 64, 48 } }, 5.f); T({ { 76, 36 }, { 76, 48 } }, 5.f); }
				else if (N == TEXT("MOD_FREIN_BOUCHE")) { T({ { 54, 22 }, { 54, 78 } }, 6.f); T({ { 70, 22 }, { 70, 78 } }, 6.f); }
				else { T({ { 40, 44 }, { 14, 44 } }, 5.f); T({ { 40, 56 }, { 14, 56 } }, 5.f); }
			}
			else if (N == TEXT("MOD_POINT_ROUGE") || N == TEXT("MOD_HOLOGRAPHIQUE"))
			{
				const bool bHolo = N == TEXT("MOD_HOLOGRAPHIQUE");
				T({ { 14, 82 }, { 86, 82 } }, 10.f);
				if (bHolo) { T({ { 24, 76 }, { 24, 20 }, { 76, 20 }, { 76, 76 } }, 7.f); R(50.f, 48.f, 14.f, 3.f); R(50.f, 48.f, 2.f, 5.f); }
				else { R(50.f, 46.f, 30.f, 7.f); R(50.f, 46.f, 3.f, 7.f); }
			}
			else if (N == TEXT("MOD_LUNETTE_4X") || N == TEXT("MOD_LUNETTE_8X"))
			{
				const float Bout = N == TEXT("MOD_LUNETTE_8X") ? 4.f : 16.f;
				T({ { Bout, 32 }, { Bout + 18, 32 }, { Bout + 26, 40 }, { 66, 40 }, { 74, 34 }, { 96, 34 }, { 96, 62 }, { 74, 62 }, { 66, 56 }, { Bout + 26, 56 }, { Bout + 18, 66 }, { Bout, 66 }, { Bout, 32 } }, 6.f);
				T({ { 46, 40 }, { 46, 26 } }, 9.f);
				T({ { 38, 56 }, { 38, 80 } }, 7.f);
				T({ { 62, 56 }, { 62, 80 } }, 7.f);
			}
			else if (N == TEXT("MOD_LASER") || N == TEXT("MOD_LAMPE"))
			{
				T({ { 10, 38 }, { 56, 38 }, { 56, 64 }, { 10, 64 }, { 10, 38 } }, 7.f);
				if (N == TEXT("MOD_LASER")) { T({ { 60, 51 }, { 88, 51 } }, 3.f); R(92.f, 51.f, 4.f, 5.f); }
				else { T({ { 64, 40 }, { 94, 24 } }, 5.f); T({ { 66, 51 }, { 96, 51 } }, 5.f); T({ { 64, 62 }, { 94, 78 } }, 5.f); }
			}
			else if (N == TEXT("MOD_POIGNEE"))
			{
				T({ { 18, 24 }, { 82, 24 } }, 10.f);
				T({ { 40, 28 }, { 36, 88 }, { 60, 88 }, { 60, 28 } }, 7.f);
			}
			else if (N == TEXT("MOD_CROSSE_STABLE") || N == TEXT("MOD_CROSSE_LEGERE"))
			{
				if (N == TEXT("MOD_CROSSE_STABLE")) { T({ { 88, 34 }, { 14, 30 }, { 14, 78 }, { 38, 76 }, { 88, 52 }, { 88, 34 } }, 7.f); T({ { 26, 38 }, { 26, 68 } }, 6.f); }
				else { T({ { 88, 38 }, { 16, 34 }, { 16, 74 }, { 88, 38 } }, 6.f); T({ { 16, 34 }, { 16, 74 } }, 9.f); }
			}
			else
			{
				// les deux chargeurs : le long a des balles en plus, le rapide a deux flèches
				const float Bas = N == TEXT("MOD_CHARGEUR_ETENDU") ? 94.f : 76.f;
				T({ { 28, 14 }, { 58, 14 }, { 72, Bas }, { 40, Bas }, { 28, 14 } }, 7.f);
				T({ { 34, 30 }, { 60, 30 } }, 4.f);
				if (N == TEXT("MOD_CHARGEUR_ETENDU")) { T({ { 40, 58 }, { 64, 58 } }, 4.f); T({ { 44, 76 }, { 68, 76 } }, 4.f); }
				else { T({ { 74, 24 }, { 90, 40 }, { 74, 56 } }, 5.f); T({ { 86, 24 }, { 98, 40 }, { 86, 56 } }, 5.f); }
			}
		}

		// ---- Les fiches d'articles ----

		static bool Tenable(const FHotPointArticle& A)
		{
			return A.Categorie != EHotPointCategorieArticle::Arme || UHotPointLobby::ArmeTenable(A.Objet);
		}

		int32 Pris(const FHotPointArticle& A) const
		{
			const FHotPointChoixSalon& Q = Salon->GetChoix();
			if (A.Nom == Q.Arme || A.Nom == Q.Gilet || A.Nom == Q.Voiture) { return 1; }
			if (A.Nom == TEXT("PLAQUE_RENFORCEE")) { return Q.Plaques; }
			const FHotPointStock* O = Q.Objets.FindByPredicate([&A](const FHotPointStock& X) { return X.Article == A.Nom; });
			return O ? O->Quantite : 0;
		}

		bool DeCategorie(const FHotPointArticle& A, int32 Cat) const
		{
			switch (Cat)
			{
			case 0: return A.Categorie == EHotPointCategorieArticle::Arme;
			case 1: return A.Categorie == EHotPointCategorieArticle::Gilet || A.Categorie == EHotPointCategorieArticle::Plaque;
			case 2: return A.Categorie == EHotPointCategorieArticle::Soin;
			case 3: return A.Categorie == EHotPointCategorieArticle::Outil;
			case 4: return A.Categorie == EHotPointCategorieArticle::Munitions;
			case CategorieAtelier: return A.Categorie == EHotPointCategorieArticle::Accessoire;
			default: return A.Categorie != EHotPointCategorieArticle::Voiture;
			}
		}

		void Categories(UHotPointEcranLobby& M, float X, float Y, float L, bool bTout) const
		{
			static const TCHAR* const Noms[] = { TEXT("Tout"), TEXT("Armes"), TEXT("Protection"), TEXT("Soins"), TEXT("Outils"), TEXT("Munitions"), TEXT("Accessoires") };
			int32 R = 0;
			for (int32 I = bTout ? -1 : 0; I <= CategorieAtelier; ++I)
			{
				if (I == CategoriePlan) { continue; } // le plan du coup a son propre bouton
				if (I == 3 && Salon->EstPolicier()) { continue; } // pas d'outils de vol pour la police
				const bool bIci = M.Categorie == I;
				const uint32 K = Cle(TEXT("categorie"), I);
				const float Yi = Y + R++ * 56.f;
				const float Tenu = Chaud(K);
				Panneau(X, Yi, L, 52.f, bIci ? Accent : FMath::Lerp(Trait, FLinearColor(1.f, 1.f, 1.f, 0.8f), Tenu), 8.f, bIci ? FondActif : FondCase, bIci ? 2.5f : 1.5f + Tenu);
				if (bIci) { Boite(X, Yi + 7.f, 5.f, 38.f, Accent); }
				Texte(Noms[I == CategorieAtelier ? 6 : I + 1], X + 30.f, Yi + 26.f, 26.f, bIci ? Accent : Blanc, Titre);
				Zone(K, X, Yi, L, 52.f, [this, I]() { if (Maitre.IsValid()) { Maitre->Categorie = I; Maitre->Article = NAME_None; Maitre->Feuille = 0; } });
			}
		}

		// ---- ÉQUIPEMENT ----

		void PageEquipement(UHotPointEcranLobby& M) const
		{
			const FHotPointChoixSalon& Q = Salon->GetChoix();
			Panneau(30.f, 114.f, 300.f, 740.f);
			EnTete(TEXT("ÉQUIPEMENT"), 54.f, 150.f, 250.f, 42.f);
			Categories(M, 48.f, 206.f, 264.f, false);
			const int32 Valeur = Salon->ValeurChoix(Q), Plafond = Salon->Plafond();
			const float Charge = Plafond > 0 ? float(Valeur) / Plafond : 0.f;
			Jauge(TEXT("Valeur emportée"), 54.f, 620.f, 252.f, SuivreJauge(ValeurSac, Charge), Charge > 1.f ? Rouge : Accent);
			Texte(FString::Printf(TEXT("%s / %s"), *Milliers(Valeur), *Dollars(Plafond)), 306.f, 668.f, 24.f, Accent, Gras, 1.f);
			const int32 Reste = Plafond - Valeur;
			Texte(Reste < 0 ? TEXT("Dépassement de ") + Dollars(-Reste) : Reste == 0 ? FString(TEXT("Plafond atteint")) : TEXT("Encore ") + Dollars(Reste) + TEXT(" disponibles"),
				54.f, 704.f, 19.f, Reste < 0 ? Rouge : Doux, Gras, 0.f, 252.f);
			if (!Salon->EstPolicier())
			{
				BoutonPlan(M);
				if (M.Categorie == CategoriePlan) { PagePlan(M); return; }
			}
			if (M.Categorie == CategorieAtelier) { PageAtelier(M); return; }

			// ce qu'il possède dans cette catégorie
			Panneau(350.f, 114.f, 1000.f, 740.f);
			TArray<const FHotPointArticle*> Liste;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (A.PourCamp(Salon->EstPolicier()) && DeCategorie(A, M.Categorie) && Tenable(A) && (A.bKit || Salon->Possede(A.Nom) > 0)) { Liste.Add(&A); }
			}
			if (Liste.Num() == 0)
			{
				Texte(TEXT("Rien dans ta réserve pour cette catégorie."), 850.f, 420.f, 30.f, Doux, Normal, 0.5f);
				Bouton(Cle(TEXT("vers"), 3), TEXT("ALLER AU MARCHÉ"), 690.f, 470.f, 320.f, 62.f, true, true, [this]()
				{
					const int32 Cat = Maitre.IsValid() ? Maitre->Categorie : -1;
					Aller(EHotPointOngletLobby::Marche);
					if (Maitre.IsValid()) { Maitre->Categorie = Cat; }
				}, 30.f);
			}
			// Sur un inventaire court, montrer le modèle et les données de l'objet emporté.
			// Le présentoir existant est partagé avec le marché et le garage.
			if (Liste.Num() > 0 && Liste.Num() <= 3)
			{
				const FHotPointArticle* Apercu = Liste[0];
				for (const FHotPointArticle* Objet : Liste)
				{
					if (Pris(*Objet) > 0) { Apercu = Objet; break; }
				}
				if (Apercu->Categorie == EHotPointCategorieArticle::Arme || Apercu->Categorie == EHotPointCategorieArticle::Gilet)
				{
					const float Haut = 335.f + 45.f * (Liste.Num() - 1);
					Boite(382.f, Haut + 28.f, 935.f, 1.f, Trait);
					Texte(GrandNom(*Apercu), 396.f, Haut + 74.f, 35.f, Blanc, Titre, 0.f, 860.f);
					if (!Presenter(M, *Apercu, 391.f, Haut + 110.f, 505.f, Blanc))
					{
						DessinArticle(*Apercu, 420.f, Haut + 124.f, 440.f, 216.f, Blanc);
					}
					FicheChiffres(*Apercu, 930.f, Haut + 125.f, 358.f);
				}
			}
			for (int32 I = 0; I < Liste.Num() && I < 7; ++I)
			{
				const FHotPointArticle& A = *Liste[I];
				const float Y = 138.f + I * 100.f;
				const int32 N = Pris(A), Ai = Salon->Possede(A.Nom);
				const bool bUn = A.Categorie == EHotPointCategorieArticle::Arme || A.Categorie == EHotPointCategorieArticle::Gilet;
				const bool bToujours = A.Objet == TEXT("PISTOLET") || A.Nom == TEXT("GILET_SERVICE");
				Panneau(372.f, Y, 956.f, 90.f, N > 0 || bToujours ? Accent : Trait, 8.f, FondCase, N > 0 || bToujours ? 2.f : 1.5f);
				DessinArticle(A, 392.f, Y + 8.f, 120.f, 74.f, Blanc);
				Texte(NomCourt(A), 540.f, Y + 32.f, 28.f, Blanc, Titre, 0.f, 420.f);
				Texte(Effet(A, Salon->EstPolicier()), 540.f, Y + 63.f, 20.f, Doux, Normal, 0.f, 420.f);
				// T16 : ses accessoires s'ouvrent depuis l'arme (le pistolet de base aussi)
				if ((bUn || bToujours) && A.Categorie == EHotPointCategorieArticle::Arme && HotPointMods::Liste().ContainsByPredicate([&A](const HotPointMods::FMod& Mod) { return Mod.Armes.Contains(A.Objet); }))
				{
					const FName Objet = A.Objet;
					Bouton(Cle(TEXT("atelier_vers"), A.Nom), TEXT("Accessoires"), 940.f, Y + 20.f, 160.f, 50.f, false, true,
						[this, Objet]() { if (Maitre.IsValid()) { Maitre->ArmeAtelier = Objet; Maitre->Categorie = CategorieAtelier; Maitre->Article = NAME_None; Maitre->Feuille = 0; } }, 21.f);
				}
				if (bToujours)
				{
					Texte(TEXT("TOUJOURS SUR TOI"), 1306.f, Y + 45.f, 22.f, Vert, Gras, 1.f);
				}
				else if (bUn)
				{
					Bouton(Cle(TEXT("prendre"), A.Nom), N > 0 ? TEXT("RETIRER") : TEXT("PRENDRE"), 1120.f, Y + 18.f, 186.f, 54.f, N == 0, true, Demande(EHotPointDemandeLobby::Equiper, A.Nom, N > 0 ? -1 : 1), 25.f);
				}
				else if (bToujours && A.Categorie == EHotPointCategorieArticle::Arme)
				{
				}
				else
				{
					const bool bPoche = A.Categorie == EHotPointCategorieArticle::Soin || A.Categorie == EHotPointCategorieArticle::Outil;
					if (bPoche)
					{
						const bool bDedans = Q.PocheSure == A.Nom;
						Bouton(Cle(TEXT("poche"), A.Nom), bDedans ? TEXT("En poche sûre") : TEXT("Poche sûre"), 940.f, Y + 20.f, 160.f, 50.f, false, bDedans || Ai > N, Demande(EHotPointDemandeLobby::PocheSure, bDedans ? FName() : A.Nom), 21.f);
					}
					Bouton(Cle(TEXT("moins"), A.Nom), TEXT("-"), 1120.f, Y + 20.f, 50.f, 50.f, false, N > 0, Demande(EHotPointDemandeLobby::Equiper, A.Nom, -1), 34.f);
					Texte(FString::Printf(TEXT("%d / %d"), N, Ai), 1213.f, Y + 45.f, 28.f, N > 0 ? Accent : Blanc, Gras, 0.5f);
					Bouton(Cle(TEXT("plus"), A.Nom), TEXT("+"), 1256.f, Y + 20.f, 50.f, 50.f, false, N < Ai, Demande(EHotPointDemandeLobby::Equiper, A.Nom, 1), 34.f);
				}
			}

			// le sac tel qu'il partira
			Panneau(1370.f, 114.f, 520.f, 740.f);
			int32 Places = 6;
			const int32 Cases = Salon->CasesSac(Q, &Places);
			const float Lt = Texte(TEXT("MON SAC  "), 1394.f, 148.f, 36.f, Blanc, Titre);
			Texte(FString::Printf(TEXT("%d / %d"), Cases, Places), 1400.f + Lt, 148.f, 36.f, Accent, Titre);
			TArray<TPair<const FHotPointArticle*, int32>> Dedans;
			for (const FHotPointStock& O : Q.Objets)
			{
				const FHotPointArticle* A = HotPointBoutique::Trouver(O.Article);
				if (A && (A->Categorie == EHotPointCategorieArticle::Soin || A->Categorie == EHotPointCategorieArticle::Outil)) { Dedans.Emplace(A, O.Quantite); }
			}
			const int32 Offertes = Cases - Salon->CasesSac(FHotPointChoixSalon());
			const int32 Kit = Cases - Offertes;
			for (int32 I = 0; I < Places && I < 9; ++I)
			{
				// un grand sac a trois rangées : les cases se serrent au-dessus de la poche sûre
				const float Hs = Places > 6 ? 86.f : 126.f;
				const float X = 1394.f + (I % 3) * 160.f, Y = 180.f + (I / 3) * (Hs + (Places > 6 ? 8.f : 10.f));
				Panneau(X, Y, 150.f, Hs, Trait, 8.f, FondCase);
				if (I < Kit)
				{
					Texte(TEXT("KIT"), X + 75.f, Y + Hs * 0.5f - 13.f, 28.f, Doux, Titre, 0.5f);
					Texte(TEXT("gratuit"), X + 75.f, Y + Hs * 0.5f + 17.f, 19.f, Vert, Normal, 0.5f);
				}
				else if (Dedans.IsValidIndex(I - Kit))
				{
					DessinArticle(*Dedans[I - Kit].Key, X + 25.f, Y + 8.f, 100.f, Hs - 16.f, Blanc);
					Texte(FString::Printf(TEXT("×%d"), Dedans[I - Kit].Value), X + 138.f, Y + Hs - 20.f, 24.f, Blanc, Gras, 1.f);
				}
				else
				{
					Texte(I < Cases ? TEXT("Pris") : TEXT("Butin"), X + 75.f, Y + Hs * 0.5f, 22.f, Faible, Normal, 0.5f);
				}
			}
			const FHotPointArticle* Po = HotPointBoutique::Trouver(Q.PocheSure);
			Panneau(1394.f, 468.f, 472.f, 110.f, Accent, 10.f, FondCase, 2.f);
			if (Po) { DessinArticle(*Po, 1410.f, 480.f, 110.f, 86.f, Blanc); }
			Texte(TEXT("POCHE SÛRE"), 1540.f, 504.f, 28.f, Accent, Titre);
			Texte(Po ? NomCourt(*Po) + TEXT(" : revient toujours") : FString(TEXT("Un soin ou un outil qui revient toujours")), 1540.f, 540.f, 20.f, Doux, Normal, 0.f, 312.f);
			Panneau(1394.f, 600.f, 472.f, 200.f, FLinearColor(Rouge.R, Rouge.G, Rouge.B, 0.55f), 10.f, FondCase);
			Risques(1416.f, 630.f);
		}

		// ---- RÉSERVE et MARCHÉ ----

		/** Le modèle en 3D de l'article dans ce cadre ; faux tant qu'il n'est pas là */
		bool Presenter(UHotPointEcranLobby& M, const FHotPointArticle& A, float X, float Y, float L, const FLinearColor& Teinte) const
		{
			if (!UHotPointPresentoir::Sait(A)) { return false; }
			M.Presente = A.Nom;
			UHotPointPresentoir* Pr = M.GetPresentoir();
			UTextureRenderTarget2D* Im = Pr ? Pr->GetImage(A.Nom) : nullptr;
			if (!Im) { return false; }
			// il arrive en douceur
			const float E = bSobre ? 1.f : Doucir(Pr->GetDepuisS() / 0.35f);
			const float H = L * UHotPointPresentoir::Hauteur / UHotPointPresentoir::Largeur;
			FSlateImageBrush Pinceau(Im, FVector2f(Im->SizeX, Im->SizeY));
			// la capture donne l'opacité à l'envers : 1 là où il n'y a rien
			FSlateDrawElement::MakeBox(*Sortie, ++C, Gp->ToPaintGeometry(FVector2f(L * S, H * S), FSlateLayoutTransform(P(X, Y + (1.f - E) * 14.f))), &Pinceau, ESlateDrawEffect::InvertAlpha, Voiler(Teinte));
			return true;
		}

		/** Une jauge comparée à ce qu'il porte : ce qu'on gagne en vert, ce qu'on perd en rouge */
		void JaugeComparee(const FString& Nom, const FString& Valeur, float X, float Y, float L, float Part, float Reference) const
		{
			Texte(Nom, X, Y, 22.f, Doux, Gras);
			const float P1 = FMath::Clamp(Part, 0.02f, 1.f), P0 = Reference < 0.f ? P1 : FMath::Clamp(Reference, 0.02f, 1.f);
			const bool bMieux = P1 > P0 + 0.005f, bMoins = P1 < P0 - 0.005f;
			Texte(Valeur, X + L, Y, 24.f, bMieux ? Vert : (bMoins ? Rouge : Blanc), Gras, 1.f);
			// la couleur ne suffit pas : une flèche dit aussi le sens
			const float Xf = X + L - Largeur(Valeur, 24.f, Gras) - 20.f;
			if (bMieux) { Ligne2({ { Xf - 7.f, Y + 4.f }, { Xf, Y - 5.f }, { Xf + 7.f, Y + 4.f } }, Vert, 3.f); }
			if (bMoins) { Ligne2({ { Xf - 7.f, Y - 4.f }, { Xf, Y + 5.f }, { Xf + 7.f, Y - 4.f } }, Rouge, 3.f); }
			const float U = Doucir(DepuisPage() / 0.55f);
			Boite(X, Y + 19.f, L, 7.f, FLinearColor(1.f, 1.f, 1.f, 0.13f), 3.5f);
			Boite(X, Y + 19.f, L * FMath::Min(P0, P1) * U, 7.f, Accent, 3.5f);
			if (bMieux || bMoins) { Boite(X + L * FMath::Min(P0, P1) * U, Y + 19.f, L * FMath::Abs(P1 - P0) * U, 7.f, bMieux ? Vert : Rouge, 3.5f); }
		}

		/** Les chiffres d'une arme ou d'un gilet, comparés à ce qu'il a choisi ; rend la hauteur prise */
		float FicheChiffres(const FHotPointArticle& A, float X, float Y, float L) const
		{
			auto Chiffre = [](const TMap<FString, FString>* T, const TCHAR* Colonne) { return T ? static_cast<float>(HotPointUI::Nombre(*T, Colonne)) : -1.f; };
			const FHotPointChoixSalon& Q = Salon->GetChoix();
			if (A.Categorie == EHotPointCategorieArticle::Arme)
			{
				const TMap<FString, FString>* T = Ligne(TEXT("Data/Armes.csv"), TEXT("Name"), A.Objet);
				if (!T) { return 0.f; }
				const FHotPointArticle* Mienne = HotPointBoutique::Trouver(Q.Arme);
				const FName Portee = Mienne ? Mienne->Objet : FName(TEXT("PISTOLET"));
				const TMap<FString, FString>* R = Portee == A.Objet ? nullptr : Ligne(TEXT("Data/Armes.csv"), TEXT("Name"), Portee);
				struct FMesure { const TCHAR* Nom; const TCHAR* Colonne; float Max; const TCHAR* Unite; };
				const FMesure Mesures[] = { { TEXT("Dégâts"), TEXT("degats"), 80.f, TEXT("") }, { TEXT("Cadence"), TEXT("cadence_par_s"), 12.f, TEXT(" /s") },
					{ TEXT("Portée"), TEXT("portee_m"), 150.f, TEXT(" m") }, { TEXT("Chargeur"), TEXT("chargeur"), 100.f, TEXT("") } };
				for (int32 I = 0; I < 4; ++I)
				{
					const float V = Chiffre(T, Mesures[I].Colonne), V0 = Chiffre(R, Mesures[I].Colonne);
					FString Ecrit = FMath::IsNearlyEqual(V, FMath::RoundToFloat(V), 0.05f) ? FString::FromInt(FMath::RoundToInt(V)) : FString::Printf(TEXT("%.1f"), V).Replace(TEXT("."), TEXT(","));
					JaugeComparee(Mesures[I].Nom, Ecrit + Mesures[I].Unite, X, Y + I * 52.f, L, V / Mesures[I].Max, R ? V0 / Mesures[I].Max : -1.f);
				}
				Texte(R ? TEXT("Comparé à : ") + (Mienne ? NomCourt(*Mienne) : FString(TEXT("Pistolet"))) : FString(TEXT("C'est l'arme que tu portes")), X, Y + 214.f, 19.f, Faible, Normal, 0.f, L);
				return 236.f;
			}
			if (A.Categorie == EHotPointCategorieArticle::Accessoire)
			{
				return FicheMod(A, X, Y, L);
			}
			if (A.Categorie == EHotPointCategorieArticle::Gilet)
			{
				const float V = Chiffre(Ligne(TEXT("Data/Armure.csv"), TEXT("Name"), A.Objet), TEXT("armure"));
				if (V < 0.f) { return 0.f; }
				const FHotPointArticle* Mien = HotPointBoutique::Trouver(Q.Gilet);
				const float V0 = Mien && Mien != &A ? Chiffre(Ligne(TEXT("Data/Armure.csv"), TEXT("Name"), Mien->Objet), TEXT("armure")) : -1.f;
				JaugeComparee(TEXT("Armure"), FString::FromInt(FMath::RoundToInt(V)), X, Y, L, V / 100.f, V0 < 0.f ? -1.f : V0 / 100.f);
				return 52.f;
			}
			return 0.f;
		}

		/** Un cadenas (X, Y : son milieu) */
		void Cadenas(float X, float Y, float K, const FLinearColor& Couleur) const
		{
			TArray<FVector2f> Anse;
			for (int32 I = 0; I <= 12; ++I) { Anse.Add(FVector2f(X - 6.f * K * FMath::Cos(I * UE_PI / 12.f), Y - 3.f * K - 7.f * K * FMath::Sin(I * UE_PI / 12.f))); }
			Ligne2(Anse, Couleur, 2.6f * K);
			Boite(X - 10.f * K, Y - 4.f * K, 20.f * K, 14.f * K, Couleur, 2.5f * K);
		}

		static FString GrandNom(const FHotPointArticle& A) { return FText::FromString(NomCourt(A)).ToUpper().ToString(); }

		void PageMarche(UHotPointEcranLobby& M) const
		{
			const bool bPolice = Salon->EstPolicier();
			TArray<const FHotPointArticle*> Liste;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (A.PourCamp(bPolice) && DeCategorie(A, M.Categorie) && !A.bKit) { Liste.Add(&A); }
			}
			constexpr int32 ParPage = 6;
			const FHotPointArticle* Choisi = nullptr;
			for (const FHotPointArticle* A : Liste) { if (A->Nom == M.Article) { Choisi = A; } }
			NombrePages = FMath::Max(1, FMath::DivideAndRoundUp(Liste.Num(), ParPage));
			M.Feuille = FMath::Clamp(M.Feuille, 0, NombrePages - 1);
			const int32 Premier = M.Feuille * ParPage;
			if (!Choisi || Liste.IndexOfByKey(Choisi) / ParPage != M.Feuille) { Choisi = Liste.IsValidIndex(Premier) ? Liste[Premier] : nullptr; }
			constexpr float Milieu = 1085.f;

			// l'objet d'abord, sous les panneaux : posé dans la lumière du comptoir
			if (Choisi)
			{
				const bool bOuvert = Salon->GetNiveau(bPolice) >= Choisi->NiveauPour(bPolice) && Tenable(*Choisi);
				const FLinearColor Teinte = bOuvert ? Blanc : FLinearColor(0.30f, 0.30f, 0.34f, 1.f);
				OmbreSol(Milieu, 712.f, 250.f, 0.13f);
				if (!Presenter(M, *Choisi, Milieu - 305.f, 318.f, 610.f, Teinte))
				{
					const float Flotte = 5.f * FMath::Sin(static_cast<float>(FMath::Fmod(Maintenant, 600.0)) * 1.1f);
					DessinArticle(*Choisi, Milieu - 210.f, 300.f + Flotte, 420.f, 372.f, Teinte);
				}
			}

			Panneau(30.f, 114.f, 300.f, 740.f);
			EnTete(bPolice ? TEXT("ARMURERIE") : TEXT("MARCHÉ"), 54.f, 150.f, 250.f, 42.f);
			Categories(M, 48.f, 206.f, 264.f, true);
			Boite(54.f, 636.f, 12.f, 12.f, Vert, 6.f);
			Texte(TEXT("Argent propre"), 78.f, 642.f, 22.f, Blanc, Gras);
			Texte(TEXT("Magasins, solde, blanchiment"), 78.f, 668.f, 18.f, Doux, Normal, 0.f, 226.f);
			Boite(54.f, 704.f, 12.f, 12.f, OrButin, 6.f);
			Texte(TEXT("Argent sale"), 78.f, 710.f, 22.f, Blanc, Gras);
			Texte(bPolice ? TEXT("Interdit à un policier") : TEXT("Vols ; marché noir seulement"), 78.f, 736.f, 18.f, Doux, Normal, 0.f, 226.f);

			for (int32 I = 0; I + Premier < FMath::Min(Premier + ParPage, Liste.Num()); ++I)
			{
				const FHotPointArticle& A = *Liste[Premier + I];
				const FName Id = A.Nom;
				const float Y = 114.f + I * 124.f;
				const bool bNiveau = Salon->GetNiveau(bPolice) >= A.NiveauPour(bPolice);
				const bool bDispo = bNiveau && Tenable(A);
				const int32 Prix = Salon->PrixPour(A), Bourse = A.bSale ? Salon->GetArgentSale() : Salon->GetArgentPropre();
				if (Choisi == &A) { ArticleMarche = Cle(TEXT("article"), Id); }
				Case(Cle(TEXT("article"), Id), 350.f, Y, 410.f, 114.f, Choisi == &A, [this, Id]() { if (Maitre.IsValid()) { Maitre->Article = Id; } });
				DessinArticle(A, 364.f, Y + 13.f, 116.f, 88.f, bDispo ? Blanc : FLinearColor(0.45f, 0.45f, 0.5f, 0.55f));
				Texte(NomCourt(A), 496.f, Y + 38.f, 25.f, bDispo ? Blanc : Doux, Gras, 0.f, 250.f);
				if (bDispo)
				{
					Boite(496.f, Y + 73.f, 11.f, 11.f, A.bSale ? OrButin : Vert, 5.5f);
					Texte(Dollars(Prix), 515.f, Y + 78.f, 26.f, Bourse >= Prix ? (A.bSale ? OrButin : Vert) : Rouge, Titre);
				}
				else
				{
					Cadenas(505.f, Y + 77.f, 0.9f, Doux);
					Texte(Tenable(A) ? HotPointCarriereTables::LibelleNiveau(bPolice, A.NiveauPour(bPolice)) : FString(TEXT("Bientôt")), 524.f, Y + 78.f, 22.f, Doux, Gras, 0.f, 150.f);
				}
				if (const int32 Nb = Salon->Possede(Id)) { Texte(FString::Printf(TEXT("× %d"), Nb), 742.f, Y + 78.f, 22.f, Blanc, Gras, 1.f); }
			}
			if (NombrePages > 1)
			{
				Bouton(Cle(TEXT("feuille")), FString::Printf(TEXT("Page %d / %d"), M.Feuille + 1, NombrePages), 435.f, 866.f, 240.f, 46.f, false, true,
					[this]() { if (Maitre.IsValid()) { ChangerPage(*Maitre.Get(), Maitre->Feuille + 1 >= NombrePages ? 1 - NombrePages : 1); } }, 24.f);
			}

			Panneau(1410.f, 114.f, 480.f, 740.f);
			if (!Choisi)
			{
				Texte(TEXT("Rien à vendre ici pour l'instant"), Milieu, 460.f, 28.f, Doux, Normal, 0.5f);
				return;
			}
			const FHotPointArticle& A = *Choisi;
			const bool bNiveau = Salon->GetNiveau(bPolice) >= A.NiveauPour(bPolice);
			const bool bOuvert = bNiveau && Tenable(A);
			const int32 Prix = Salon->PrixPour(A), Bourse = A.bSale ? Salon->GetArgentSale() : Salon->GetArgentPropre();
			const FLinearColor Monnaie = A.bSale ? OrButin : Vert;
			Texte(A.bSale ? TEXT("MARCHÉ NOIR") : (bPolice ? TEXT("ARMURERIE DE SERVICE") : TEXT("CHEZ LE COMMERÇANT")), Milieu, 146.f, 22.f, Monnaie, Gras, 0.5f);
			Texte(GrandNom(A), Milieu, 194.f, 56.f, Blanc, Titre, 0.5f, 590.f);
			Texte(Effet(A, bPolice), Milieu, 240.f, 24.f, Doux, Normal, 0.5f, 560.f);

			// la fiche : ce que ça change pour lui, puis le compte
			EnTete(TEXT("CE QUE ÇA CHANGE"), 1434.f, 148.f, 400.f, 32.f);
			float Y = 212.f;
			const float Prise = FicheChiffres(A, 1434.f, Y, 432.f);
			if (Prise <= 0.f)
			{
				const int32 Reserve = Salon->Possede(A.Nom);
				Texte(A.Quantite > 1 ? FString::Printf(TEXT("+%d dans ta réserve"), A.Quantite) : FString(TEXT("+1 dans ta réserve")), 1434.f, Y + 6.f, 27.f, Vert, Gras, 0.f, 430.f);
				Texte(Reserve > 0 ? FString::Printf(TEXT("Tu en as déjà %d."), Reserve) : FString(TEXT("Tu n'en as pas encore.")), 1434.f, Y + 44.f, 23.f, Doux, Normal, 0.f, 430.f);
			}
			else if (const int32 Reserve = Salon->Possede(A.Nom))
			{
				Texte(FString::Printf(TEXT("Dans ta réserve : %d"), Reserve), 1434.f, Y + Prise + 16.f, 22.f, Blanc, Gras, 0.f, 430.f);
			}
			Boite(1434.f, 546.f, 432.f, 1.5f, Trait);
			EnTete(TEXT("TON ARGENT"), 1434.f, 580.f, 400.f, 32.f);
			auto Rangee = [&](const TCHAR* Nom, const FString& Valeur, float Yr, const FLinearColor& Couleur, float Taille)
			{
				Texte(Nom, 1434.f, Yr, 23.f, Doux);
				Texte(Valeur, 1866.f, Yr, Taille, Couleur, Gras, 1.f);
			};
			Rangee(A.bSale ? TEXT("Argent sale") : TEXT("Argent propre"), Dollars(Bourse), 642.f, Monnaie, 27.f);
			Rangee(TEXT("Prix"), TEXT("-") + Dollars(Prix), 684.f, Blanc, 27.f);
			Boite(1434.f, 710.f, 432.f, 1.5f, Trait);
			const bool bAssez = Bourse >= Prix;
			Rangee(bAssez ? TEXT("Il te restera") : TEXT("Il te manque"), Dollars(FMath::Abs(Bourse - Prix)), 744.f, bAssez ? Blanc : Rouge, 34.f);
			if (!bAssez && bNiveau) { Texte(A.bSale ? TEXT("Braque et sors vivant pour en gagner") : (bPolice ? TEXT("Tes arrestations rapportent ta solde") : TEXT("Blanchis ton argent sale dans ta planque")), 1434.f, 796.f, 20.f, Doux, Normal, 0.f, 432.f); }

			if (bPolice && A.Categorie == EHotPointCategorieArticle::Arme)
			{
				Texte(TEXT("VENTE AU COMMISSARIAT"), Milieu, 906.f, 36.f, Accent, Titre, 0.5f);
			}
			else if (bOuvert)
			{
				Bouton(Cle(TEXT("acheter")), TEXT("ACHETER · ") + Dollars(Prix), Milieu - 250.f, 862.f, 500.f, 92.f, true, bAssez, Demande(EHotPointDemandeLobby::Acheter, A.Nom), 50.f);
			}
			else
			{
				Panneau(Milieu - 250.f, 862.f, 500.f, 92.f, Trait, 10.f, FLinearColor(0.f, 0.f, 0.f, 0.88f));
				Cadenas(Milieu - 196.f, 908.f, 1.7f, Doux);
				Texte(Tenable(A) ? TEXT("S'ouvre : ") + HotPointCarriereTables::LibelleNiveau(bPolice, A.NiveauPour(bPolice)) : FString(TEXT("Bientôt disponible")), Milieu + 20.f, 908.f, 32.f, Blanc, Titre, 0.5f, 380.f);
			}
			if (UHotPointPresentoir::Sait(A)) { Texte(bManette ? TEXT("Stick droit pour tourner") : TEXT("Glisse la souris sur l’objet pour le tourner"), Milieu, 974.f, 19.f, Faible, Normal, 0.5f); }
		}

		void PageReserve(UHotPointEcranLobby& M) const
		{
			const bool bPolice = Salon->EstPolicier();
			Panneau(30.f, 114.f, 300.f, 740.f);
			EnTete(TEXT("RÉSERVE"), 54.f, 150.f, 250.f, 42.f);
			Categories(M, 48.f, 206.f, 264.f, true);
			TArray<const FHotPointArticle*> Liste;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (A.PourCamp(bPolice) && DeCategorie(A, M.Categorie) && (A.bKit || Salon->Possede(A.Nom) > 0)) { Liste.Add(&A); }
			}
			const float Haut = 114.f, Lc = 196.f, Hc = 178.f;
			const FHotPointArticle* Choisi = nullptr;
			for (const FHotPointArticle* A : Liste) { if (A->Nom == M.Article) { Choisi = A; } }
			constexpr int32 ParPage = 20;
			NombrePages = FMath::Max(1, FMath::DivideAndRoundUp(Liste.Num(), ParPage));
			M.Feuille = FMath::Clamp(M.Feuille, 0, NombrePages - 1);
			const int32 Premier = M.Feuille * ParPage;
			const int32 Fin = FMath::Min(Premier + ParPage, Liste.Num());
			if (!Choisi) { Choisi = Liste.IsValidIndex(Premier) ? Liste[Premier] : nullptr; }
			if (NombrePages > 1)
			{
				Bouton(Cle(TEXT("feuille")), FString::Printf(TEXT("Page %d / %d"), M.Feuille + 1, NombrePages), 350.f, 862.f, 220.f, 46.f, false, true,
					[this]() { if (Maitre.IsValid()) { ChangerPage(*Maitre.Get(), Maitre->Feuille + 1 >= NombrePages ? 1 - NombrePages : 1); } }, 24.f);
			}
			for (int32 I = 0; I + Premier < Fin; ++I)
			{
				const FHotPointArticle& A = *Liste[Premier + I];
				const float X = 350.f + (I % 5) * (Lc + 8.f), Y = Haut + (I / 5) * (Hc + 8.f);
				const FName Nom = A.Nom;
				Case(Cle(TEXT("article"), Nom), X, Y, Lc, Hc, Choisi == &A, [this, Nom]() { if (Maitre.IsValid()) { Maitre->Article = Nom; } });
				DessinArticle(A, X + 24.f, Y + 12.f, Lc - 48.f, 94.f, Blanc);
				Texte(NomCourt(A), X + Lc * 0.5f, Y + 122.f, 20.f, Blanc, Gras, 0.5f, Lc - 16.f);
				const int32 N = Pris(A);
				FString Bas = A.bKit ? FString(TEXT("Gratuit")) : (N > 0 ? FString::Printf(TEXT("Équipé %d / %d"), N, Salon->Possede(A.Nom)) : FString::Printf(TEXT("×%d"), Salon->Possede(A.Nom)));
				FLinearColor Cb = N > 0 ? Accent : (A.bKit ? Vert : Doux);
				if (UHotPointLobby::EstPretee(A)) { Bas = N > 0 ? TEXT("Équipée (prêtée)") : TEXT("Prêtée : essai"); }
				if (Salon->GetChoix().PocheSure == A.Nom) { Bas = TEXT("Poche sûre"); Cb = Accent; }
				Texte(Bas, X + Lc * 0.5f, Y + 153.f, 23.f, Cb, Gras, 0.5f, Lc - 16.f);
			}
			Panneau(1390.f, 114.f, 500.f, 740.f);
			if (!Choisi)
			{
				Texte(TEXT("Rien ici"), 1640.f, 400.f, 28.f, Faible, Normal, 0.5f);
				return;
			}
			const FHotPointArticle& A = *Choisi;
			Texte(GrandNom(A), 1640.f, 154.f, 38.f, Blanc, Titre, 0.5f, 460.f);
			OmbreSol(1640.f, 404.f, 130.f, 0.12f);
			if (!Presenter(M, A, 1420.f, 172.f, 440.f, Blanc)) { DessinArticle(A, 1460.f, 190.f, 360.f, 214.f, Blanc); }
			Texte(Effet(A, bPolice), 1640.f, 446.f, 23.f, Doux, Normal, 0.5f, 460.f);
			FicheChiffres(A, 1420.f, 488.f, 440.f);
			if (A.Categorie == EHotPointCategorieArticle::Accessoire)
			{
				const FName Mod = A.Nom;
				Bouton(Cle(TEXT("atelier_depuis")), TEXT("MONTER À L'ATELIER"), 1440.f, 724.f, 400.f, 62.f, true, true, [this, Mod]()
				{
					Aller(EHotPointOngletLobby::Equipement);
					if (Maitre.IsValid()) { Maitre->Categorie = CategorieAtelier; Maitre->Article = Mod; }
				}, 30.f);
			}
			else if (Tenable(A) && A.Objet != TEXT("PISTOLET") && A.Nom != TEXT("GILET_SERVICE"))
			{
				const int32 N = Pris(A);
				const bool bUn = A.Categorie == EHotPointCategorieArticle::Arme || A.Categorie == EHotPointCategorieArticle::Gilet;
				Bouton(Cle(TEXT("equiper")), TEXT("ÉQUIPER"), 1440.f, 724.f, 400.f, 62.f, true, bUn ? N == 0 : N < Salon->Possede(A.Nom), Demande(EHotPointDemandeLobby::Equiper, A.Nom, 1), 34.f);
				Bouton(Cle(TEXT("retirer")), TEXT("Retirer"), 1460.f, 796.f, 360.f, 44.f, false, N > 0, Demande(EHotPointDemandeLobby::Equiper, A.Nom, -1), 24.f);
			}
			if (const int32 Rendu = Salon->PrixRevente(A.Nom); Rendu > 0)
			{
				Bouton(Cle(TEXT("revendre")), TEXT("Revendre · ") + Dollars(Rendu), 1460.f, 866.f, 360.f, 46.f, false, true, Demande(EHotPointDemandeLobby::Revendre, A.Nom), 24.f);
			}
		}

		// ---- GARAGE ----

		void JaugesVoiture(const FHotPointArticle& A, float X, float Y, float L, float Pas, int32 Combien) const
		{
			const TMap<FString, FString>* V = Ligne(TEXT("Data/VoituresJouables.csv"), TEXT("id"), A.Objet);
			if (!V) { return; }
			const TCHAR* const Noms[] = { TEXT("Vitesse"), TEXT("Accélération"), TEXT("Puissance"), TEXT("Poids") };
			const float Parts[] = { HotPointUI::Nombre(*V, TEXT("vmax_kmh")) / 330.f, FMath::GetMappedRangeValueClamped(FVector2f(7.5f, 2.5f), FVector2f(0.1f, 1.f), HotPointUI::Nombre(*V, TEXT("zero_cent_s"))),
				HotPointUI::Nombre(*V, TEXT("ps")) / 930.f, HotPointUI::Nombre(*V, TEXT("masse_kg")) / 1900.f };
			for (int32 I = 0; I < Combien; ++I)
			{
				const float Part = OngletVu == EHotPointOngletLobby::Garage ? SuivreJauge(JaugesGarage[I], Parts[I]) : Parts[I];
				Jauge(Noms[I], X, Y + I * Pas, L, Part);
			}
		}

		/** Parties à jouer avant que cette voiture soit livrée */
		int32 Livraison(FName Nom) const { const FHotPointStock* X = Salon->EnReserve(Nom); return X ? X->Attente : 0; }

		/** T103, T104 : ce que cette voiture coûte vraiment : l'achat (ou la revente), puis chaque partie */
		void CoutVoiture(const FHotPointArticle& A, bool bMienne) const
		{
			namespace Eco = HotPointEconomie;
			const int32 Prix = Salon->PrixPour(A), Base = Eco::PrixVoiture(A.Prix);
			const FHotPointStock* X = Salon->EnReserve(A.Nom);
			const bool bPolice = Salon->EstPolicier();
			Panneau(1430.f, 690.f, 460.f, 314.f);
			EnTete(bMienne ? TEXT("CE QU'ELLE COÛTE") : TEXT("LA FACTURE"), 1454.f, 722.f, 400.f, 34.f);
			float Y = 768.f;
			const auto Rangee = [&](const FString& Nom, const FString& Valeur, const FLinearColor& Couleur) { Texte(Nom, 1454.f, Y, 21.f, Doux, Normal, 0.f, 280.f); Texte(Valeur, 1866.f, Y, 23.f, Couleur, Gras, 1.f); Y += 31.f; };
			if (!bMienne)
			{
				Rangee(TEXT("Prix"), Dollars(Prix), Blanc);
				Rangee(TEXT("Papiers"), Dollars(Eco::Immatriculation(Prix)), Blanc);
				Rangee(TEXT("À payer"), Dollars(Salon->Facturer(A)), Vert);
			}
			else if (X && X->bAbimee) { Rangee(X->Etat == EHotPointEtatGarage::Saisie ? TEXT("Sortie de fourrière") : (X->Etat == EHotPointEtatGarage::Detruite ? TEXT("Moteur à refaire") : TEXT("Carrosserie à refaire")), Dollars(Salon->PrixReparation(A.Nom)), Rouge); }
			Rangee(bPolice ? TEXT("Entretien, par partie") : TEXT("Entretien, par partie gagnante"), Dollars(Eco::Entretien(Base)), Blanc);
			if (bPolice)
			{
				Rangee(TEXT("Casse retenue sur ta solde"), TEXT("jusqu'à ") + Dollars(Eco::Reparation(Base, EHotPointEtatGarage::Detruite, false)), Blanc);
			}
			else
			{
				const bool bAssuree = X && X->bAssuree;
				Rangee(TEXT("Assurance, par partie gagnante"), Dollars(Eco::Assurance(Base)), bAssuree ? Accent : Blanc);
				Rangee(TEXT("Moteur cassé, sans assurance"), Dollars(Eco::Reparation(Base, EHotPointEtatGarage::Detruite, false)), Blanc);
				Rangee(TEXT("Moteur cassé, assurée"), Dollars(Eco::Reparation(Base, EHotPointEtatGarage::Detruite, true)), Blanc);
				if (bMienne) { Bouton(Cle(TEXT("assurer")), bAssuree ? TEXT("Assurée") : TEXT("Assurer"), 1448.f, 946.f, 200.f, 46.f, bAssuree, true, Demande(EHotPointDemandeLobby::Assurer, A.Nom, bAssuree ? 0 : 1), 23.f); }
			}
			if (bMienne) { Bouton(Cle(TEXT("revendre")), TEXT("Revendre · ") + Dollars(Salon->PrixRevente(A.Nom)), 1660.f, 946.f, 212.f, 46.f, false, true, Demande(EHotPointDemandeLobby::Revendre, A.Nom), 22.f); }
		}

		void PageGarage(UHotPointEcranLobby& M) const
		{
			const bool bPolice = Salon->EstPolicier();
			const FHotPointArticle* Depart = HotPointBoutique::VoitureDeDepart(bPolice);
			const FName Prise = Salon->GetChoix().Voiture.IsNone() ? (Depart ? Depart->Nom : NAME_None) : Salon->GetChoix().Voiture;
			// la voiture d'abord, sous les panneaux : posée sur le plateau tournant du décor
			const FHotPointArticle* Vue = nullptr;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (A.Categorie == EHotPointCategorieArticle::Voiture && A.PourCamp(bPolice) && A.Nom == (M.Voiture.IsNone() ? Prise : M.Voiture)) { Vue = &A; }
			}
			if (Vue)
			{
				const bool bOuverte = Vue->bKit || Salon->Possede(Vue->Nom) > 0 || Salon->GetNiveau(bPolice) >= Vue->NiveauPour(bPolice);
				const FLinearColor Teinte = bOuverte ? Blanc : FLinearColor(0.34f, 0.34f, 0.38f, 1.f);
				OmbreSol(970.f, 706.f, 430.f, 0.15f);
				if (!Presenter(M, *Vue, 970.f - 482.f, 252.f, 964.f, Teinte)) { DessinArticle(*Vue, 610.f, 330.f, 720.f, 400.f, Teinte.CopyWithNewOpacity(0.35f)); }
			}
			Panneau(30.f, 114.f, 480.f, 890.f);
			EnTete(TEXT("GARAGE"), 54.f, 146.f, 400.f, 42.f);
			int32 I = 0;
			for (const FHotPointArticle& A : HotPointBoutique::Articles())
			{
				if (A.Categorie != EHotPointCategorieArticle::Voiture || !A.PourCamp(bPolice)) { continue; }
				const FName Nom = A.Nom;
				const float Y = 194.f + I++ * 79.f;
				const bool bIci = M.Voiture.IsNone() ? Nom == Prise : Nom == M.Voiture;
				const bool bMienne = A.bKit || Salon->Possede(Nom) > 0;
				const bool bNiveau = Salon->GetNiveau(bPolice) >= A.NiveauPour(bPolice);
				Case(Cle(TEXT("voiture"), Nom), 48.f, Y, 444.f, 73.f, bIci, [this, Nom]() { if (Maitre.IsValid()) { Maitre->Voiture = Nom; } });
				DessinArticle(A, 58.f, Y + 6.f, 120.f, 61.f, bMienne ? Blanc : (bNiveau ? Doux : FLinearColor(1.f, 1.f, 1.f, 0.25f)));
				if (!bNiveau && !bMienne) { Cadenas(466.f, Y + 38.f, 1.f, Faible); }
				Texte(NomCourt(A), 194.f, Y + 25.f, 25.f, bNiveau || bMienne ? Blanc : Doux, Titre, 0.f, 262.f);
				const FString Bas = Nom == Prise ? TEXT("Choisie") : (Salon->EstAbimee(Nom) ? TEXT("À réparer") : (bMienne ? (Livraison(Nom) > 0 ? TEXT("En livraison") : TEXT("À toi")) : (bNiveau ? Dollars(Salon->PrixPour(A)) : HotPointCarriereTables::LibelleNiveau(bPolice, A.NiveauPour(bPolice)))));
				Texte(Bas, 194.f, Y + 52.f, 21.f, Nom == Prise ? Accent : (Salon->EstAbimee(Nom) ? Rouge : (bMienne ? Doux : (bNiveau ? Vert : Faible))), Gras);
			}
			if (!Vue) { M.Voiture = NAME_None; return; }
			const FHotPointArticle& A = *Vue;
			Boite(800.f, 119.f, 340.f, 42.f, Encre.CopyWithNewOpacity(.92f), 6.f);
			Texte(A.Nom == Prise ? TEXT("TA VOITURE") : (A.bKit || Salon->Possede(A.Nom) > 0 ? TEXT("DANS TON GARAGE") : (Salon->GetNiveau(bPolice) >= A.NiveauPour(bPolice) ? TEXT("À VENDRE") : TEXT("À DÉBLOQUER"))), 970.f, 140.f, 23.f, Accent, Gras, 0.5f);
			Texte(GrandNom(A), 970.f, 196.f, 72.f, Blanc, Titre, 0.5f, 820.f);
			const TMap<FString, FString>* V = Ligne(TEXT("Data/VoituresJouables.csv"), TEXT("id"), A.Objet);
			Panneau(1430.f, 114.f, 460.f, 560.f);
			EnTete(TEXT("SUR LA ROUTE"), 1454.f, 150.f, 400.f, 38.f);
			JaugesVoiture(A, 1454.f, 214.f, 412.f, 66.f, 4);
			if (V)
			{
				const FHotPointArticle* Actuelle = A.Nom != Prise ? HotPointBoutique::Trouver(Prise) : nullptr;
				const auto* Reference = Actuelle ? Ligne(TEXT("Data/VoituresJouables.csv"), TEXT("id"), Actuelle->Objet) : nullptr;
				const TCHAR* const Cles[] = { TEXT("vmax_kmh"), TEXT("zero_cent_s"), TEXT("ps") };
				const TCHAR* const Noms[] = { TEXT("Vitesse de pointe"), TEXT("0 à 100 km/h"), TEXT("Puissance") };
				const FString Val[] = { FString::Printf(TEXT("%.0f km/h"), HotPointUI::Nombre(*V, TEXT("vmax_kmh"))), FString::Printf(TEXT("%.1f s"), HotPointUI::Nombre(*V, TEXT("zero_cent_s"))).Replace(TEXT("."), TEXT(",")),
					FString::Printf(TEXT("%.0f ch"), HotPointUI::Nombre(*V, TEXT("ps"))) };
				for (int32 J = 0; J < 3; ++J)
				{
					Texte(Noms[J], 1454.f, 510.f + J * 40.f, 23.f, Doux);
					Texte(Val[J], 1866.f, 510.f + J * 40.f, 25.f, Blanc, Gras, 1.f);
					if (Reference)
					{
						const float Delta = HotPointUI::Nombre(*V, Cles[J]) - HotPointUI::Nombre(*Reference, Cles[J]);
						const FString Ecart = FMath::Abs(Delta) < .05f ? FString(TEXT("=")) : (J == 1 ? FString::Printf(TEXT("%+.1f"), Delta) : FString::Printf(TEXT("%+.0f"), Delta)).Replace(TEXT("."), TEXT(","));
						const bool bMieux = J == 1 ? Delta < 0.f : Delta > 0.f;
						Texte(Ecart, 1732.f, 510.f + J * 40.f, 22.f, FMath::Abs(Delta) < .05f ? Doux : bMieux ? Vert : Rouge, Gras, 1.f);
					}
				}
			}
			if (const auto* Choisie = HotPointBoutique::Trouver(Prise))
			{
				Texte(A.Nom == Prise ? FString(TEXT("Modèle sélectionné pour le départ")) : TEXT("Écarts avec ") + NomCourt(*Choisie),
					1454.f, 640.f, 20.f, Accent, Gras, 0.f, 410.f);
			}
			const bool bMienne = A.bKit || Salon->Possede(A.Nom) > 0;
						if (!A.bKit) { CoutVoiture(A, bMienne); }
			if (const int32 Attente = Livraison(A.Nom); Attente > 0)
			{
				Bouton(Cle(TEXT("garage")), Attente > 1 ? FString::Printf(TEXT("LIVRÉE DANS %d PARTIES"), Attente) : FString(TEXT("LIVRÉE APRÈS TA PROCHAINE PARTIE")), 620.f, 866.f, 700.f, 92.f, true, false, []() {}, 40.f);
			}
			else if (Salon->EstAbimee(A.Nom))
			{
				const int32 Cout = Salon->PrixReparation(A.Nom);
				Bouton(Cle(TEXT("garage")), TEXT("RÉPARER · ") + Dollars(Cout), 670.f, 866.f, 600.f, 92.f, true, Salon->GetArgentPropre() >= Cout, Demande(EHotPointDemandeLobby::RemettreEnEtat, A.Nom), 52.f);
			}
			else if (A.Nom == Prise)
			{
				Bouton(Cle(TEXT("garage")), TEXT("VÉHICULE CHOISI"), 670.f, 866.f, 600.f, 92.f, true, false, []() {}, 52.f);
			}
			else if (bMienne)
			{
				Bouton(Cle(TEXT("garage")), TEXT("CHOISIR CE VÉHICULE"), 670.f, 866.f, 600.f, 92.f, true, true, Demande(EHotPointDemandeLobby::Equiper, A.Nom, 1), 52.f);
			}
			else
			{
				const FString Lieu = bPolice ? TEXT("AU COMMISSARIAT") : TEXT("CONCESSION DU PORT");
				Texte(Lieu, 970.f, 894.f, 40.f, Accent, Titre, 0.5f);
				Texte(Dollars(Salon->Facturer(A)) + TEXT("   ·   Achat en ville uniquement"), 970.f, 952.f, 26.f, Blanc, Gras, 0.5f);
			}
		}

		// ---- CARRIÈRE (T22) ----
#include "UI/HotPointPageCarriere.inl"

		// ---- PLAN DU COUP (T23) ----
#include "UI/HotPointPagePlan.inl"

		// ---- ATELIER D'ARMES (T16) ----
#include "UI/HotPointPageAtelier.inl"

		// ---- COMPÉTENCES (T13), PLANQUE et COMMISSARIAT (T15) ----
#include "UI/HotPointPageCompetences.inl"
#include "UI/HotPointPagePlanque.inl"

		// ---- Les fenêtres ----

		void FenetreMenu(UHotPointEcranLobby& M) const
		{
			Panneau(710.f, 330.f, 500.f, 400.f, Accent, 16.f, Encre.CopyWithNewOpacity(.97f), 2.f);
			EnTete(TEXT("MENU"), 750.f, 374.f, 400.f, 44.f);
			Bouton(Cle(TEXT("menu"), 0), TEXT("REPRENDRE"), 750.f, 440.f, 420.f, 72.f, true, true, [this]() { if (Maitre.IsValid()) { Maitre->bMenu = false; Maitre->Tenue = AvantMenu; } }, 36.f);
			Bouton(Cle(TEXT("menu"), 1), TEXT("Réglages"), 750.f, 530.f, 420.f, 66.f, false, true, [this]() { if (Maitre.IsValid()) { Maitre->bMenu = false; Maitre->OuvrirReglages(); } }, 30.f);
			TWeakObjectPtr<UWorld> Monde(M.GetWorld());
			Bouton(Cle(TEXT("menu"), 2), TEXT("Quitter le jeu"), 750.f, 612.f, 420.f, 66.f, false, true, [Monde]() { if (Monde.IsValid()) { UHotPointMenusPack::QuitterLeJeu(Monde.Get()); } }, 30.f);
		}

		void FenetreInvitation() const
		{
			Panneau(660.f, 380.f, 600.f, 290.f, Accent, 16.f, Encre.CopyWithNewOpacity(.97f), 2.f);
			Texte(Canal->InvitePar, 960.f, 440.f, 46.f, Accent, Titre, 0.5f, 540.f);
			Texte(TEXT("t'invite dans son équipe"), 960.f, 494.f, 28.f, Blanc, Normal, 0.5f);
			Bouton(Cle(TEXT("invite"), 1), TEXT("REJOINDRE"), 700.f, 560.f, 260.f, 70.f, true, true, Demande(EHotPointDemandeLobby::Repondre, NAME_None, 1), 34.f);
			Bouton(Cle(TEXT("invite"), 0), TEXT("Refuser"), 990.f, 560.f, 230.f, 70.f, false, true, Demande(EHotPointDemandeLobby::Repondre, NAME_None, 0), 28.f);
		}

		void ListeArticles(const TArray<FHotPointStock>& Liste, const TCHAR* Nom, const FLinearColor& Couleur, float X, float Y, float L = 390.f) const
		{
			Texte(Nom, X, Y, 27.f, Couleur, Titre);
			if (Liste.Num() == 0) { Texte(TEXT("Rien"), X, Y + 40.f, 22.f, Faible); }
			for (int32 I = 0; I < Liste.Num() && I < 6; ++I)
			{
				const FHotPointArticle* A = HotPointBoutique::Trouver(Liste[I].Article);
				const float Yi = Y + 42.f + I * 34.f;
				Texte(A ? NomCourt(*A) : Liste[I].Article.ToString(), X, Yi, 22.f, Blanc, Normal, 0.f, L - 60.f);
				Texte(FString::Printf(TEXT("×%d"), Liste[I].Quantite), X + L, Yi, 22.f, Doux, Gras, 1.f);
			}
		}

		void FenetreBilan(UHotPointEcranLobby& M, const FHotPointBilanLobby& B) const
		{
			// les gains défilent, avec le bruit des billets à la fin
			if (BilanMontre != B.Numero) { BilanMontre = B.Numero; BilanDepuis = Maintenant; bBilanSonne = false; }
			const float Age = static_cast<float>(Maintenant - BilanDepuis);
			const float Compte = bSobre ? 1.f : Doucir((Age - 0.35f) / 1.2f);
			if (Age > 1.35f && !bBilanSonne) { bBilanSonne = true; if (B.Dollars > 0) { SonInterface(EHotPointSon::Achat); } }
			const bool bSorti = B.Issue == EHotPointIssueLobby::Sorti;
			const bool bService = B.Issue == EHotPointIssueLobby::Service;
			Panneau(340.f, 150.f, 1240.f, 780.f, bSorti ? Accent : Trait, 18.f, Encre.CopyWithNewOpacity(.96f), 2.f);
			Texte(bSorti ? TEXT("EXTRAIT") : (bService ? TEXT("FIN DE SERVICE") : TEXT("PAS SORTI")), 960.f, 222.f, 92.f, Blanc, Titre, 0.5f);
			Penchee(760.f, 276.f, 400.f, 8.f, bSorti || bService ? Accent : Rouge, 1.f);
			Texte(bSorti ? TEXT("Tu gardes ton butin et ton équipement") : (bService ? TEXT("Ton équipement t'attend au commissariat") : TEXT("Le butin et l'équipement emportés sont perdus")), 960.f, 318.f, 26.f, Doux, Normal, 0.5f);
			Panneau(500.f, 360.f, 450.f, 130.f, Trait, 10.f, FondCase);
			Texte(TEXT("GAGNÉ"), 725.f, 388.f, 24.f, Faible, Gras, 0.5f);
			Texte(Dollars(FMath::RoundToInt64(static_cast<double>(B.Dollars) * Compte)), 725.f, 440.f, 60.f, OrButin, Titre, 0.5f, 420.f);
			Panneau(970.f, 360.f, 450.f, 130.f, B.NiveauApres > B.NiveauAvant ? Accent : Trait, 10.f, FondCase);
			Texte(B.NiveauApres > B.NiveauAvant ? FString::Printf(TEXT("NIVEAU %d ATTEINT"), B.NiveauApres) : FString::Printf(TEXT("NIVEAU %d"), B.NiveauApres), 1195.f, 388.f, 24.f, B.NiveauApres > B.NiveauAvant ? Accent : Faible, Gras, 0.5f);
			Texte(TEXT("+") + Milliers(FMath::RoundToInt64(static_cast<double>(B.Xp) * Compte)) + TEXT(" XP"), 1195.f, 440.f, 60.f, Blanc, Titre, 0.5f, 420.f);
			Texte(TEXT("LA FACTURE"), 380.f, 530.f, 27.f, Accent, Titre);
			if (B.Facture.Num() == 0) { Texte(TEXT("Rien"), 380.f, 570.f, 22.f, Faible); }
			for (int32 I = 0; I < FMath::Min(B.Facture.Num(), 8); ++I)
			{
				const FHotPointLigneFacture& L = B.Facture[I];
				const float Yi = 570.f + I * 27.f;
				Texte(L.Texte, 380.f, Yi, 20.f, L.Montant == 0 ? Accent : Blanc, Normal, 0.f, L.Montant == 0 ? 390.f : 290.f);
				if (L.Montant != 0) { Texte((L.Montant > 0 ? TEXT("+") : TEXT("-")) + Dollars(FMath::Abs(L.Montant)), 770.f, Yi, 21.f, L.Montant > 0 ? Vert : Rouge, Gras, 1.f); }
			}
			ListeArticles(B.Rendus, TEXT("REVENU DANS TA RÉSERVE"), Vert, 810.f, 530.f, 350.f);
			ListeArticles(B.Perdus, TEXT("UTILISÉ OU PERDU"), Rouge, 1200.f, 530.f, 350.f);
			// T15 : ce que la partie a changé chez lui (objets gardés, travaux)
			FString Chez;
			for (const FString& N : B.Nouvelles) { Chez += (Chez.IsEmpty() ? TEXT("") : TEXT("  ·  ")) + N; }
			Texte(Chez, 960.f, 798.f, 23.f, Accent, Gras, 0.5f, 1160.f);
			const int32 Vu = B.Numero;
			TFunction<void()> Lancer = Demande(EHotPointDemandeLobby::Pret, NAME_None, 1);
			Bouton(Cle(TEXT("fin"), 1), TEXT("REJOUER"), 560.f, 826.f, 420.f, 76.f, true, !Moi->bAttendFin, [this, Vu, Lancer]() { if (Maitre.IsValid()) { Maitre->BilanVu = Vu; } Lancer(); }, 42.f);
			Bouton(Cle(TEXT("fin"), 0), TEXT("Changer d'équipement"), 1010.f, 826.f, 360.f, 76.f, false, true, [this, Vu]() { if (Maitre.IsValid()) { Maitre->BilanVu = Vu; } Aller(EHotPointOngletLobby::Equipement); }, 28.f);
		}

		// ---- Les autres vues ----

		void PeindreEntree(UHotPointEcranLobby& M, const FVector2f& T) const
		{
			const bool bPolice = Moi && Moi->Camp == EHotPointEquipe::Police;
			// jamais deux fois de suite la même image
			static const TCHAR* const Voleur[] = { TEXT("Data/Images/CHG_VOLEUR_1.png"), TEXT("Data/Images/CHG_VOLEUR_3.png"), TEXT("Data/Images/CHG_VOLEUR_2.png") };
			static const TCHAR* const Policier[] = { TEXT("Data/Images/CHG_POLICE_1.png"), TEXT("Data/Images/CHG_POLICE_2.png") };
			Arriere(T, bPolice ? Policier[M.NumeroEntree % 2] : Voleur[M.NumeroEntree % 3], 0.05f, !bSobre);
			if (!bSobre) Poussieres(T, bPolice ? FLinearColor(0.45f, 0.65f, 1.f) : FLinearColor(1.f, 0.66f, 0.30f));
			const float Ouverture = bSobre ? 1.f : Doucir(M.GetVueDepuisS()/.36f);
			const float X = 86.f - 22.f*(1.f-Ouverture);
			Degrade(-Decalage.X/S,616.f,T.X/S,464.f+Decalage.Y/S,Encre.CopyWithNewOpacity(0.f),Encre);
			Texte(bPolice ? TEXT("POLICE    /    COMMISSARIAT") : TEXT("VOLEURS    /    EXTRACTION"),X,795.f,24.f,Accent,Gras);
			Texte(TEXT("VILLE-NEUVE"),X,864.f,88.f,Blanc,Titre);
			Texte(bPolice ? TEXT("Repère les suspects recherchés et protège les sorties.") :
				TEXT("Navettes toutes les 3 min dès 4:00. Dernier départ à 58:00, fin à 59:00."),
				X,940.f,27.f,Doux,Normal,0.f,1190.f);
			const float A = bSobre ? .5f : .5f-.5f*FMath::Cos(M.GetVueDepuisS()*3.2f);
			const auto& File = M.Preparation;
			const FString Libelle = File.Restants ? FString::Printf(TEXT("PRÉPARATION GRAPHIQUE  ·  %u"), File.Restants) : TEXT("ENTRÉE EN VILLE");
			Texte(Libelle,1830.f,930.f,25.f,Blanc,Gras,1.f);
			Boite(1550.f,964.f,280.f,4.f,Trait);
			if (File.Pic) Boite(1550.f,964.f,280.f*File.Progression(),4.f,Accent);
			else Boite(1550.f+194.f*A,964.f,86.f,4.f,Accent);
		}

		void PeindreRetour() const
		{
			const float A = bSobre ? 1.f : 0.75f + 0.25f * FMath::Sin(static_cast<float>(FPlatformTime::Seconds()) * 4.f);
			Panneau(700.f, 900.f, 520.f, 62.f, Accent, 10.f, FLinearColor(0.f, 0.f, 0.f, 0.85f), 2.f);
			Texte(TEXT("ENTRÉE    /    RETOUR AU QG"), 960.f, 931.f, 32.f, FLinearColor(1.f, 1.f, 1.f, A), Titre, 0.5f, 490.f);
		}

		TWeakObjectPtr<UHotPointEcranLobby> Maitre;
		mutable TArray<FZone> Zones;
		uint32 AvantMenu = 0;
		bool bManette = false;
		mutable bool bDialogue = false, bSobre = false, bDepartConfirme = false;
		mutable FDecompteDepart Decompte;
		mutable float Largeurs[UE_ARRAY_COUNT(OrdreOnglets)]{};
		mutable float EchelleOnglets = -1.f;
		mutable bool bAgentMesure = false;
		mutable int32 CategorieVue = -2, FeuilleVue = -1;
		mutable float SensPage = 0.f, DureePage = .245f;
		mutable uint32 ArticleMarche = 0;
		mutable int32 NombrePages = 1;
		// UI1 : le mouvement (seulement ce que l'œil voit, rien du jeu)
		struct FChaleur { float V = 0.f; uint32 Dessin = 0; };
		mutable TMap<uint32, FChaleur> Chaleurs;
		mutable FCompteur ComptePropre, CompteSale;
		mutable FString FondIci, FondAvant;
		mutable double Maintenant = 0.0, PageDepuis = 0.0, FondDepuis = 0.0, BilanDepuis = 0.0;
		mutable uint32 NumeroDessin = 1;
		// Garder la valeur dessinée en cas de sélections rapides. Aucune animation en mode confort.
		mutable float JaugesGarage[4] = { -1.f, -1.f, -1.f, -1.f };
		mutable float ValeurSac = -1.f;
		mutable float Dt = 0.f, Voile = 1.f, Glisse = 0.f, BandeX = 350.f, BandeL = 0.f;
		mutable FVector2f Regard = FVector2f(0.5f, 0.5f);
		mutable double FenetreDepuis = 0.;
		mutable int32 FenetreVue = 0;
		mutable int32 SecondeDite = -1, BilanMontre = 0;
		mutable bool bBilanSonne = false, bPoliceVue = false;
		mutable EHotPointOngletLobby OngletVu = EHotPointOngletLobby::Nombre;
		bool bTire = false;
		// valables pendant OnPaint seulement
		mutable const FGeometry* Gp = nullptr;
		mutable FSlateWindowElementList* Sortie = nullptr;
		mutable int32 C = 0;
		mutable float S = 1.f;
		mutable FVector2f Decalage = FVector2f::ZeroVector;
		mutable AHotPointLobbyJoueur* Canal = nullptr;
		mutable const AHotPointLobbyEtat* Etat = nullptr;
		mutable const UHotPointSalon* Salon = nullptr;
		mutable const FHotPointLobbyMembre* Moi = nullptr;
	};

#if WITH_DEV_AUTOMATION_TESTS
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDecompteTest, "HotPoint.TL3.DecompteDepart", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FDecompteTest::RunTest(const FString&)
	{
		FDecompteDepart D;
		TestEqual(TEXT("Attente longue"), D.Part(70.,11.,true,false), -1.f);
		TestEqual(TEXT("Dix dernières secondes"), D.Part(70.,10.,true,false), 1.f);
		TestEqual(TEXT("Une seconde"), D.Part(70.,1.,true,false), .1f);
		TestEqual(TEXT("Départ avancé à cinq secondes"), D.Part(65.,5.,true,false), 1.f);
		TestEqual(TEXT("Confort sans mouvement"), D.Part(65.,4.,true,true), -1.f);
		TestEqual(TEXT("Annulation"), D.Part(65.,3.,false,false), -1.f);
		TestEqual(TEXT("Entrée en cours de partie"), D.Part(65.,3.,true,false), 1.f);
		TestEqual(TEXT("Départ imminent"), D.Part(65.,0.,true,false), 0.f);
		TestEqual(TEXT("Le serveur a arrêté le décompte"), D.Part(0.,-1.,true,false), -1.f);
		return true;
	}

	IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNavigationMarche, "HotPoint.TL3.NavigationMarche", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
	bool FNavigationMarche::RunTest(const FString&)
	{
		auto* M = NewObject<UHotPointEcranLobby>(NewObject<ULocalPlayer>(GEngine));
		const TSharedRef<SEcranLobby> Vue = SNew(SEcranLobby, M);
		SEcranLobby::AllerA(*M, EHotPointOngletLobby::Marche);
		const uint32 Article = SEcranLobby::Cle(TEXT("article"), FName(TEXT("PISTOLET")));
		const uint32 Achat = SEcranLobby::Cle(TEXT("acheter"));
		Vue->ArticleMarche = M->Tenue = Article;
		Vue->Zone(Article, 350, 112, 410, 112, [](){});
		Vue->Zone(SEcranLobby::Cle(TEXT("garage")), 910, 10, 110, 60, [](){});
		Vue->Deplacer(FVector2f(1, 0));
		TestEqual(TEXT("Achat indisponible, rester sur l'article"), M->Tenue, Article);
		Vue->Zone(Achat, 1440, 830, 400, 84, [](){});
		Vue->Deplacer(FVector2f(1, 0));
		TestEqual(TEXT("Droite tient Acheter"), M->Tenue, Achat);
		Vue->Deplacer(FVector2f(-1, 0));
		TestEqual(TEXT("Gauche retrouve l'article"), M->Tenue, Article);
		Vue->Deplacer(FVector2f(1, 0));
		Vue->NombrePages = 2;
		M->bMenu = true;
		Vue->ChangerPage(*M, 1);
		TestEqual(TEXT("Pas de défilement sous le menu"), M->Feuille, 0);
		M->bMenu = false;
		Vue->ChangerPage(*M, 1);
		TestEqual(TEXT("Deuxième page"), M->Feuille, 1);
		TestEqual(TEXT("Valider ne peut plus acheter"), M->Tenue, SEcranLobby::Cle(TEXT("feuille")));
		SEcranLobby::AllerA(*M, EHotPointOngletLobby::Reserve);
		TestEqual(TEXT("La réserve repart à la première page"), M->Feuille, 0);
		TestTrue(TEXT("Aucune commande de la page précédente"), Vue->Zones.IsEmpty());
		Vue->bDialogue = true;
		Vue->Tourner(1);
		Vue->ChangerPage(*M, 1);
		TestTrue(TEXT("Le bilan bloque les onglets et la molette"), M->Onglet == EHotPointOngletLobby::Reserve && M->Feuille == 0);
		Vue->bDialogue = false;
		Vue->Tourner(-1);
		TestTrue(TEXT("Retour vers équipement"), M->Onglet == EHotPointOngletLobby::Equipement);
		TestEqual(TEXT("Le clavier tient le nouvel onglet"), M->Tenue, SEcranLobby::Cle(TEXT("onglet"),1));
		return true;
	}
#endif
}

// ============================================================================================================
// Le sous-système
// ============================================================================================================

UHotPointEcranLobby* UHotPointEcranLobby::De(const UWorld* Monde)
{
	const APlayerController* Pc = Monde ? Monde->GetFirstPlayerController() : nullptr;
	const ULocalPlayer* Joueur = Pc ? Pc->GetLocalPlayer() : nullptr;
	return Joueur ? Joueur->GetSubsystem<UHotPointEcranLobby>() : nullptr;
}

void UHotPointEcranLobby::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Tictac = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHotPointEcranLobby::Tic));
}

void UHotPointEcranLobby::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Tictac);
	Retirer();
	Super::Deinitialize();
}

UTexture2D* UHotPointEcranLobby::Image(const FString& Chemin)
{
	if (const TObjectPtr<UTexture2D>* Deja = Images.Find(Chemin))
	{
		return *Deja;
	}
	UTexture2D* Im = nullptr;
	if (Chemin.StartsWith(TEXT("/")))
	{
		Im = LoadObject<UTexture2D>(nullptr, *(Chemin + TEXT(".") + FPaths::GetBaseFilename(Chemin)), nullptr, LOAD_Quiet | LOAD_NoWarn);
	}
	else if (const FString Fichier = FPaths::Combine(FPaths::ProjectDir(), Chemin); FPaths::FileExists(Fichier))
	{
		Im = FImageUtils::ImportFileAsTexture2D(Fichier);
	}
	if (!Im)
	{
		UE_LOG(LogHotPoint, Display, TEXT("ECRAN LOBBY : image absente, dessin simple a la place : %s"), *Chemin);
	}
	Images.Add(Chemin, Im);
	return Im;
}

bool UHotPointEcranLobby::Tic(float Dt)
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UWorld* Monde = Joueur ? Joueur->GetWorld() : nullptr;
	APlayerController* Pc = Monde ? Joueur->GetPlayerController(Monde) : nullptr;
	if (!Pc || IsRunningDedicatedServer())
	{
		return true;
	}
	VueDepuisS += Dt;
	MessageDepuisS += Dt;
	const UHotPointLanceur* Lanceur = Joueur->GetSubsystem<UHotPointLanceur>();
	AHotPointLobbyJoueur* Canal = AHotPointLobbyJoueur::Local(Monde);
	if (!Canal || (Lanceur && Lanceur->EstALEcran()))
	{
		// pas de lobby dans ce monde, ou le titre est encore là ; pendant un changement de carte, l'écran attend le nouveau canal
		if (!Canal && Vue != EHotPointVueLobby::Cachee && VueDepuisS > 1.f && Monde->HasBegunPlay()) { Passer(EHotPointVueLobby::Cachee); }
		return true;
	}
	if (Canal->NumeroMessage != NumeroMessage)
	{
		NumeroMessage = Canal->NumeroMessage;
		MessageDepuisS = 0.f;
		SonnerReponse(Canal->bMessageBon);
	}
	if (bReglagesOuverts)
	{
		ReglagesDepuisS += FMath::Min(Dt, 0.1f);
		if (ReglagesDepuisS < 0.5f || UHotPointMenusPack::EstOuvert(Monde))
		{
			return true;
		}
		bReglagesOuverts = false;
		Passer(EHotPointVueLobby::Cachee);
	}
	if (Canal->bAuLobby)
	{
		if (Vue != EHotPointVueLobby::Lobby) { Passer(EHotPointVueLobby::Lobby); }
	}
	else if (Vue == EHotPointVueLobby::Lobby)
	{
		PionDepuisS = 0.f;
		Passer(EHotPointVueLobby::EntreeEnVille);
	}
	else if (Vue == EHotPointVueLobby::EntreeEnVille)
	{
		// son personnage est né et la ville a eu le temps d'arriver autour de lui ; 20 s au plus
		PionDepuisS = Pc->GetPawn() ? PionDepuisS + FMath::Min(Dt, 0.1f) : 0.f;
		Preparation.Relever(FShaderPipelineCache::NumPrecompilesRemaining());
		if ((PionDepuisS > 2.f && !Preparation.Attendre(FPlatformTime::Seconds())) || VueDepuisS > 20.f) { Passer(EHotPointVueLobby::Cachee); }
	}
	else if (Canal->bPeutRevenir != (Vue == EHotPointVueLobby::RetourPropose))
	{
		Passer(Canal->bPeutRevenir ? EHotPointVueLobby::RetourPropose : EHotPointVueLobby::Cachee);
	}
	if (Vue == EHotPointVueLobby::RetourPropose && (Pc->WasInputKeyJustPressed(EKeys::Enter) || Pc->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)))
	{
		Canal->ServerDemander(EHotPointDemandeLobby::RetourLobby, NAME_None, 0, nullptr);
	}
	Poser();
	SuivreScene(Monde, Dt);
	SuivrePresentoir(Monde, Dt);
	if (Vue == EHotPointVueLobby::Lobby || Vue == EHotPointVueLobby::EntreeEnVille)
	{
		PrendreLaMain();
	}
	return true;
}

FHotPointApparence UHotPointEcranLobby::ApparenceMontree() const
{
	if (Brouillon.IsSet())
	{
		return Brouillon.GetValue();
	}
	const ULocalPlayer* Joueur = GetLocalPlayer();
	const UHotPointApparenceEtat* Mien = Joueur && Joueur->GetWorld() ? UHotPointApparenceEtat::De(Joueur->GetPlayerController(Joueur->GetWorld())) : nullptr;
	return Mien ? Mien->GetApparence() : FHotPointApparence();
}

void UHotPointEcranLobby::Regler(const FHotPointApparence& Nouvelle)
{
	Brouillon = Nouvelle;
	BrouillonDepuisS = 0.f;
	bBrouillonEnvoye = false;
}

bool UHotPointEcranLobby::EstPresente() const
{
	return Presentoir && !Presente.IsNone() && Presentoir->GetImage(Presente) != nullptr;
}

void UHotPointEcranLobby::NoterDemande(EHotPointDemandeLobby Quoi, FName Quel, int32 Nombre)
{
	DerniereDemande = static_cast<int32>(Quoi);
	DernierArticle = Quel;
	DernierNombre = Nombre;
}

void UHotPointEcranLobby::SonnerReponse(bool bBonne)
{
	// le bruit vient avec la réponse du serveur : un achat refusé ne sonne jamais comme un achat
	const int32 Quoi = DerniereDemande;
	DerniereDemande = -1;
	UHotPointBandeSon* Bande = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UHotPointBandeSon>() : nullptr;
	if (!Bande || Quoi < 0) { return; }
	if (!bBonne) { Bande->Interface(EHotPointSon::Refus); return; }
	const FHotPointArticle* A = HotPointBoutique::Trouver(DernierArticle);
	switch (static_cast<EHotPointDemandeLobby>(Quoi))
	{
	case EHotPointDemandeLobby::Monter:
	case EHotPointDemandeLobby::Demonter:
		Bande->Interface(EHotPointSon::EquiperArme);
		break;
	case EHotPointDemandeLobby::Acheter:
	case EHotPointDemandeLobby::AcheterExpress:
		Bande->Interface(EHotPointSon::Achat);
		if (A && A->Categorie == EHotPointCategorieArticle::Voiture) { Bande->Interface(EHotPointSon::Voiture); }
		break;
	case EHotPointDemandeLobby::RemettreEnEtat:
	case EHotPointDemandeLobby::Revendre: Bande->Interface(EHotPointSon::Achat); break;
	case EHotPointDemandeLobby::Equiper:
		if (A && A->Categorie == EHotPointCategorieArticle::Voiture) { Bande->Interface(EHotPointSon::Voiture); }
		else { Bande->Interface(A && A->Categorie == EHotPointCategorieArticle::Arme && DernierNombre > 0 ? EHotPointSon::EquiperArme : EHotPointSon::EquiperSac); }
		break;
	case EHotPointDemandeLobby::PocheSure: Bande->Interface(EHotPointSon::EquiperSac); break;
	default: break;
	}
}

void UHotPointEcranLobby::SuivrePresentoir(UWorld* Monde, float Dt)
{
	const FHotPointArticle* A = HotPointBoutique::Trouver(PhotoVoulue.IsNone() ? Presente : PhotoVoulue);
	if (Vue != EHotPointVueLobby::Lobby || !A)
	{
		// une page sans objet à montrer : le studio se démonte au bout d'un instant (revenir d'une arme à un soin ne le refait pas)
		PresentoirVideS += Dt;
		if (Presentoir && (Vue != EHotPointVueLobby::Lobby || PresentoirVideS > 5.f)) { Presentoir->Fermer(); Presentoir = nullptr; }
		return;
	}
	PresentoirVideS = 0.f;
	if (!Presentoir) { Presentoir = NewObject<UHotPointPresentoir>(this); }
	Presentoir->Montrer(Monde, *A, A->PourCamp(true) && !A->PourCamp(false), Dt);
}

void UHotPointEcranLobby::SuivreScene(UWorld* Monde, float Dt)
{
	const APlayerController* Pc = GetLocalPlayer() ? GetLocalPlayer()->GetPlayerController(Monde) : nullptr;
	UHotPointApparenceEtat* Mien = UHotPointApparenceEtat::De(Pc);
	if (Vue != EHotPointVueLobby::Lobby || !Mien)
	{
		return;
	}
	if (Brouillon.IsSet())
	{
		// rien à valider : le réglage part tout seul une demi-seconde après le dernier clic ; le serveur le vérifie
		BrouillonDepuisS += Dt;
		if (Brouillon.GetValue() == Mien->GetApparence()) { Brouillon.Reset(); }
		else if (!bBrouillonEnvoye && BrouillonDepuisS > 0.5f)
		{
			bBrouillonEnvoye = true;
			Mien->ServeurChoisir(Brouillon.GetValue());
		}
		else if (bBrouillonEnvoye && BrouillonDepuisS > 4.f) { Brouillon.Reset(); } // refusé ou camp changé : on remontre celui du serveur
	}
	const bool bSeul = Onglet == EHotPointOngletLobby::Personnage;
	if (Onglet != EHotPointOngletLobby::Jouer && !bSeul)
	{
		return;
	}
	const UHotPointSalon* Salon = UHotPointSalon::De(Pc->PlayerState);
	const FHotPointArticle* Arme = Salon ? HotPointBoutique::Trouver(Salon->GetChoix().Arme) : nullptr;
	TArray<FHotPointFigurant> Voulus;
	Montres.Reset();
	Montres.Add(Pc->PlayerState);
	Voulus.Add({ ApparenceMontree(), Arme ? Arme->Objet : NAME_None, Salon ? HotPointCarriereTables::NumeroGrade(Salon->GetNiveau(true)) : 0 });
	const UHotPointLobby* L = UHotPointLobby::Get(Monde);
	const AHotPointLobbyEtat* Salle = L ? L->GetEtat() : nullptr;
	if (Salle && !bSeul)
	{
		const APlayerState* Moi = Pc->PlayerState;
		const FHotPointLobbyMembre* Ici = Salle->Membres.FindByPredicate([Moi](const FHotPointLobbyMembre& A) { return A.Joueur == Moi; });
		for (const FHotPointLobbyMembre& A : Salle->Membres)
		{
			const UHotPointApparenceEtat* Sien = Ici && A.Groupe == Ici->Groupe && A.Joueur != Moi && !A.bEnVille ? UHotPointApparenceEtat::De(A.Joueur) : nullptr;
			if (Sien && Voulus.Num() < 4)
			{
				Montres.Add(A.Joueur);
				Voulus.Add({ Sien->GetApparence(), NAME_None, HotPointCarriereTables::NumeroGrade(A.Niveau) });
			}
		}
	}
	if (Voulus[0].Apparence.Tenue.IsNone())
	{
		return;
	}
	if (!Scene) { Scene = NewObject<UHotPointSceneLobby>(this); }
	Scene->Suivre(Monde, Voulus, bSeul ? Angle : 0.f, Dt);
}

void UHotPointEcranLobby::Passer(EHotPointVueLobby Nouvelle)
{
	const EHotPointVueLobby Avant = Vue;
	Vue = Nouvelle;
	if (Nouvelle != EHotPointVueLobby::Lobby && Scene) { Scene->Fermer(); }
	if (Nouvelle != EHotPointVueLobby::Lobby && Presentoir) { Presentoir->Fermer(); Presentoir = nullptr; }
	if (Nouvelle == EHotPointVueLobby::EntreeEnVille)
	{
		Preparation = {};
		++NumeroEntree;
		if (UHotPointBandeSon* Bande = GetLocalPlayer()->GetSubsystem<UHotPointBandeSon>()) { Bande->Interface(EHotPointSon::Depart); }
	}
	VueDepuisS = 0.f;
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (UGameViewportClient* Fenetre = Joueur ? Joueur->ViewportClient.Get() : nullptr)
	{
		const bool bCouper = Vue == EHotPointVueLobby::Lobby;
		if (bCouper != bRenduCoupe)
		{
			Fenetre->bDisableWorldRendering = bCouper;
			bRenduCoupe = bCouper;
		}
	}
	if (Nouvelle == EHotPointVueLobby::Lobby)
	{
		Onglet = EHotPointOngletLobby::Jouer;
		Categorie = -1;
		Voiture = NAME_None;
		bMenu = false;
	}
	if (Ecran.IsValid())
	{
		Ecran->SetVisibility(Nouvelle == EHotPointVueLobby::RetourPropose ? EVisibility::HitTestInvisible : EVisibility::Visible);
	}
	if (Nouvelle == EHotPointVueLobby::Cachee)
	{
		Retirer();
	}
	if (Avant == EHotPointVueLobby::Lobby || Avant == EHotPointVueLobby::EntreeEnVille)
	{
		if (Nouvelle == EHotPointVueLobby::Cachee || Nouvelle == EHotPointVueLobby::RetourPropose)
		{
			RendreLaMain();
		}
	}
	UE_LOG(LogHotPoint, Display, TEXT("ECRAN LOBBY : vue %d -> %d"), static_cast<int32>(Avant), static_cast<int32>(Nouvelle));
}

void UHotPointEcranLobby::Poser()
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UGameViewportClient* Fenetre = Joueur ? Joueur->ViewportClient.Get() : nullptr;
	if (Vue == EHotPointVueLobby::Cachee || Ecran.IsValid() || !Fenetre || !FSlateApplication::IsInitialized())
	{
		return;
	}
	Ecran = SNew(HotPointEcranLobby::SEcranLobby, this);
	Ecran->SetVisibility(Vue == EHotPointVueLobby::RetourPropose ? EVisibility::HitTestInvisible : EVisibility::Visible);
	// au-dessus de l'interface à pied (5), sous l'écran titre (100)
	Fenetre->AddViewportWidgetContent(Ecran.ToSharedRef(), 90);
}

void UHotPointEcranLobby::Retirer()
{
	if (!Ecran.IsValid())
	{
		return;
	}
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (UGameViewportClient* Fenetre = Joueur ? Joueur->ViewportClient.Get() : nullptr)
	{
		Fenetre->RemoveViewportWidgetContent(Ecran.ToSharedRef());
		if (bRenduCoupe)
		{
			Fenetre->bDisableWorldRendering = false;
			bRenduCoupe = false;
		}
	}
	Ecran.Reset();
}

void UHotPointEcranLobby::PrendreLaMain()
{
	// le mode de jeu remet les touches au jeu en commençant : tant que le lobby est là, il garde le clavier et la souris
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (!Ecran.IsValid() || !Joueur || Ecran->HasKeyboardFocus())
	{
		return;
	}
	if (APlayerController* Pc = Joueur->GetPlayerController(Joueur->GetWorld()))
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Ecran);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Pc->SetInputMode(Mode);
		Pc->SetShowMouseCursor(Vue == EHotPointVueLobby::Lobby);
	}
	FSlateApplication::Get().SetAllUserFocus(Ecran, EFocusCause::SetDirectly);
}

void UHotPointEcranLobby::RendreLaMain()
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	if (APlayerController* Pc = Joueur && Joueur->GetWorld() ? Joueur->GetPlayerController(Joueur->GetWorld()) : nullptr)
	{
		Pc->SetShowMouseCursor(false);
		// Le premier clic en ville appartient déjà au jeu.
		Pc->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
	}
}

void UHotPointEcranLobby::OuvrirReglages()
{
	const ULocalPlayer* Joueur = GetLocalPlayer();
	UWorld* Monde = Joueur ? Joueur->GetWorld() : nullptr;
	if (Monde && UHotPointMenusPack::Ouvrir(Monde))
	{
		Passer(EHotPointVueLobby::Cachee);
		bReglagesOuverts = true;
		ReglagesDepuisS = 0.f;
	}
}

// ============================================================================================================
// Essais : HotPoint.Lobby.Onglet <0 à 6> [catégorie] [article] [page]
// ============================================================================================================

namespace
{
	FAutoConsoleCommandWithWorldAndArgs CmdPhoto(TEXT("HotPoint.Presentoir.Photo"),
		TEXT("Outil (icônes du marché) : <article> le met sur le présentoir ; sans rien, retour à la page ; « enregistrer » l'écrit dans Data/Lobby/Objets"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointEcranLobby* E = UHotPointEcranLobby::De(Monde);
			if (!E) { return; }
			if (Args.Num() == 0) { E->PhotoVoulue = NAME_None; return; }
			if (Args[0] != TEXT("enregistrer")) { E->PhotoVoulue = FName(*Args[0]); return; }
			const FHotPointArticle* A = HotPointBoutique::Trouver(E->PhotoVoulue);
			const bool bOk = A && E->GetPresentoir() && E->GetPresentoir()->GetImage(A->Nom)
				&& E->GetPresentoir()->Enregistrer(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data/Lobby/Objets"), A->Objet.ToString() + TEXT(".png")));
			UE_LOG(LogHotPoint, Warning, TEXT("PRESENTOIR PHOTO : %s : %s"), *E->PhotoVoulue.ToString(), bOk ? TEXT("ecrite") : TEXT("ECHEC"));
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdOnglet(TEXT("HotPoint.Lobby.Onglet"),
		TEXT("Écran du lobby (captures) : onglet 0 à 6, puis catégorie (-1 tout) et article, ou « vu » pour fermer le bilan, « menu » pour le menu"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			UHotPointEcranLobby* E = UHotPointEcranLobby::De(Monde);
			if (!E || Args.Num() == 0)
			{
				return;
			}
			const AHotPointLobbyJoueur* C = AHotPointLobbyJoueur::Local(Monde);
			if (Args[0] == TEXT("vu")) { E->BilanVu = C ? C->Bilan.Numero : 0; return; }
			if (Args[0] == TEXT("menu")) { E->bMenu = !E->bMenu; return; }
			if (Args[0] == TEXT("perso") && Args.Num() >= 6)
			{
				// perso <tenue> <peau> <cheveux> <barbe> <couleur> : comme les flèches de l'onglet PERSONNAGE (« - » : aucun)
				FHotPointApparence A = E->ApparenceMontree();
				A.Tenue = FName(*Args[1]);
				A.Peau = static_cast<uint8>(FCString::Atoi(*Args[2]));
				A.Cheveux = Args[3] == TEXT("-") ? NAME_None : FName(*Args[3]);
				A.Barbe = Args[4] == TEXT("-") ? NAME_None : FName(*Args[4]);
				A.CouleurCheveux = static_cast<uint8>(FCString::Atoi(*Args[5]));
				E->Regler(A);
				return;
			}
			E->Onglet = static_cast<EHotPointOngletLobby>(FMath::Clamp(FCString::Atoi(*Args[0]), 0, static_cast<int32>(EHotPointOngletLobby::Nombre) - 1));
			E->Categorie = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : (E->Onglet == EHotPointOngletLobby::Equipement ? 0 : -1);
			E->Article = Args.Num() > 2 ? FName(*Args[2]) : NAME_None;
			E->Voiture = E->Article;
			if (Args.Num() > 3) { E->Feuille = FCString::Atoi(*Args[3]); }	// la page de la liste (0 : la première)
		}));
}
