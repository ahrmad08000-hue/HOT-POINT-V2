#include "Player/HotPointTouches.h"
#include "Player/HotPointJoueurFPS.h"
#include "Player/HotPointPersonnage.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "HotPoint.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/ConfigCacheIni.h"
#include "Player/HotPointClavier.h"

namespace
{
	const TCHAR* SectionTouches = TEXT("HotPoint.Touches");
	const TCHAR* CheminEntrees = TEXT("/Game/RPG_Engine/Inputs/IMC_RPG_Engine.IMC_RPG_Engine");

	TMap<FName, FKey> GTouches;
	bool bChargees = false;

	/** La touche d'origine de chaque liaison des entrées du pack : « nom de l'action # rang parmi les liaisons de cette action » */
	TMap<FString, FKey> GOrigines;

	/** Les voitures du pack ne sont pas en jeu : leurs touches ne sont pas déplacées */
	bool ActionDeVoiture(const FName Action)
	{
		static const TSet<FName> Voiture = { TEXT("IA_Throttle"), TEXT("IA_Brake"), TEXT("IA_Steering"), TEXT("IA_Handbrake"), TEXT("IA_VehicleLights"), TEXT("IA_ToggleCamera") };
		return Voiture.Contains(Action);
	}

	void Charger()
	{
		if (bChargees)
		{
			return;
		}
		bChargees = true;
		for (const FHotPointFonctionTouche& F : HotPointTouches::Fonctions())
		{
			FString Nom;
			FKey Touche = F.Defaut;
			if (GConfig && GConfig->GetString(SectionTouches, *F.Cle.ToString(), Nom, GGameUserSettingsIni))
			{
				const FKey Lue(*Nom);
				if (Lue.IsValid() && Lue != EKeys::Escape)
				{
					Touche = Lue;
				}
			}
			GTouches.Add(F.Cle, Touche);
		}
	}
}

const TArray<FHotPointFonctionTouche>& HotPointTouches::Fonctions()
{
	// Seulement les fonctions qui marchent aujourd'hui dans le jeu (relevé du lanceur Tools\Jouer.bat) ; le « type de munition » du pack
	// (touche V) n'a jamais été vérifié dans notre jeu : il garde sa touche et n'est pas proposé
	static const TArray<FHotPointFonctionTouche> Liste = {
		{ TEXT("Avancer"), EKeys::W, EKeys::Invalid, true },
		{ TEXT("Reculer"), EKeys::S, EKeys::Invalid, true },
		{ TEXT("Gauche"), EKeys::A, EKeys::Invalid, true },
		{ TEXT("Droite"), EKeys::D, EKeys::Invalid, true },
		{ TEXT("Sauter"), EKeys::SpaceBar, EKeys::Invalid, true },
		{ TEXT("Accroupir"), EKeys::LeftControl, EKeys::Invalid, true },
		{ TEXT("Courir"), EKeys::LeftShift, EKeys::Invalid, true },
		{ TEXT("Ecart"), EKeys::LeftAlt, EKeys::Invalid, true },
		{ TEXT("Tirer"), EKeys::LeftMouseButton, EKeys::Invalid, true },
		{ TEXT("Viser"), EKeys::RightMouseButton, EKeys::Invalid, true },
		{ TEXT("Recharger"), EKeys::R, EKeys::Invalid, true },
		{ TEXT("Agir"), EKeys::E, EKeys::Invalid, true },
		{ TEXT("Sac"), EKeys::I, EKeys::Invalid, true },
		{ TEXT("Carte"), EKeys::M, EKeys::Invalid, true },
		{ TEXT("Epaule"), EKeys::B, EKeys::Invalid, true },
		{ TEXT("Arme1"), EKeys::One, EKeys::Ampersand, false },
		{ TEXT("Arme2"), EKeys::Two, EKeys::E_AccentAigu, false },
		{ TEXT("Vue"), EKeys::C, EKeys::Invalid, false },
		{ TEXT("Ecouter"), EKeys::N, EKeys::Invalid, false },     // T27 : maintenue, il entend 50 % plus loin
		{ TEXT("Observer"), EKeys::V, EKeys::Invalid, false },    // T27 : maintenue 1,5 s sur un voleur : un constat
		{ TEXT("Sommer"), EKeys::F, EKeys::Invalid, false },      // T31 : « Police ! » (policier à pied)
		{ TEXT("Radio"), EKeys::T, EKeys::Invalid, false },       // T30 : maintenue, la souris choisit un appel, relâcher l'envoie (policier)
		{ TEXT("Carnet"), EKeys::J, EKeys::Invalid, false },      // T28 : maintenue, les dossiers des recherchés (policier)
		{ TEXT("Trousseau"), EKeys::X, EKeys::Invalid, false },   // T49 : maintenue, debout : l'anneau de clés (à terre ou menotté, X abandonne)
		{ TEXT("Frapper"), EKeys::Q, EKeys::Invalid, false },     // T38 : l'arme de mêlée du sac (A sur un AZERTY)
		{ TEXT("NonLetal"), EKeys::Z, EKeys::Invalid, false },    // T38 : taser, spray, bâton électrique (W sur un AZERTY)
		{ TEXT("Consulter"), EKeys::Tab, EKeys::Invalid, false },   // T86 : maintenue, toute l'interface s'allume
	};
	return Liste;
}

const FHotPointFonctionTouche* HotPointTouches::Trouver(FName Fonction)
{
	for (const FHotPointFonctionTouche& F : Fonctions())
	{
		if (F.Cle == Fonction)
		{
			return &F;
		}
	}
	return nullptr;
}

FKey HotPointTouches::Touche(FName Fonction)
{
	Charger();
	const FKey* T = GTouches.Find(Fonction);
	return T ? *T : EKeys::Invalid;
}

bool HotPointTouches::Changer(FName Fonction, const FKey& Nouvelle, FName* Echangee)
{
	Charger();
	const FHotPointFonctionTouche* F = Trouver(Fonction);
	// ÉCHAP reste le chemin vers le menu ; une manette n'a pas sa place dans une touche de clavier ou de souris
	if (!F || !Nouvelle.IsValid() || Nouvelle == EKeys::Escape || Nouvelle.IsGamepadKey() || Nouvelle.IsAxis1D() || Nouvelle.IsAxis2D())
	{
		return false;
	}
	const FKey Ancienne = Touche(Fonction);
	if (Ancienne == Nouvelle)
	{
		return true;
	}
	for (const FHotPointFonctionTouche& Autre : Fonctions())
	{
		const FKey Prise = Touche(Autre.Cle);
		const bool bSecours = Autre.Secours.IsValid() && Prise == Autre.Defaut && Autre.Secours == Nouvelle;
		if (Autre.Cle != Fonction && (Prise == Nouvelle || bSecours))
		{
			// jamais deux fonctions sur une touche : l'autre reçoit l'ancienne touche de celle-ci
			GTouches.Add(Autre.Cle, Ancienne);
			if (Echangee)
			{
				*Echangee = Autre.Cle;
			}
			break;
		}
	}
	GTouches.Add(Fonction, Nouvelle);
	return true;
}

void HotPointTouches::Reinitialiser()
{
	Charger();
	for (const FHotPointFonctionTouche& F : Fonctions())
	{
		GTouches.Add(F.Cle, F.Defaut);
	}
}

TMap<FName, FKey> HotPointTouches::Toutes()
{
	Charger();
	return GTouches;
}

void HotPointTouches::Remettre(const TMap<FName, FKey>& Touches)
{
	Charger();
	for (const TPair<FName, FKey>& T : Touches)
	{
		if (Trouver(T.Key) && T.Value.IsValid())
		{
			GTouches.Add(T.Key, T.Value);
		}
	}
}

void HotPointTouches::Enregistrer()
{
	Charger();
	if (!GConfig)
	{
		return;
	}
	for (const FHotPointFonctionTouche& F : Fonctions())
	{
		GConfig->SetString(SectionTouches, *F.Cle.ToString(), *Touche(F.Cle).GetFName().ToString(), GGameUserSettingsIni);
	}
	GConfig->Flush(false, GGameUserSettingsIni);
}

void HotPointTouches::AppliquerAuJoueur(const UWorld* Monde)
{
	const APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
	if (PC)
	{
		if (auto* A = Cast<AHotPointPersonnage>(PC->GetPawn())) A->ActualiserToucheAction();
		if (auto* V = Cast<AHotPointVoiture>(PC->GetPawn())) V->ActualiserToucheAction();
	}
	UEnhancedInputLocalPlayerSubsystem* Entrees = (PC && PC->GetLocalPlayer()) ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	const bool bFPS = PC && Cast<AHotPointJoueurFPS>(PC->GetPawn());
	UInputMappingContext* Contexte = LoadObject<UInputMappingContext>(nullptr, bFPS ? TEXT("/Game/MultiplayerFPSKIT/Input/IMC_Player.IMC_Player") : CheminEntrees);
	if (!Entrees || !Contexte)
	{
		return;
	}
	Charger();
	TMap<FName, int32> Rangs;
	int32 Deplacees = 0;
	for (int32 i = 0; i < Contexte->GetMappings().Num(); ++i)
	{
		FEnhancedActionKeyMapping& Liaison = Contexte->GetMapping(i);
		if (!Liaison.Action)
		{
			continue;
		}
		const FName Action = Liaison.Action->GetFName();
		const FString Repere = FString::Printf(TEXT("%s/%s#%d"), *Contexte->GetName(), *Action.ToString(), Rangs.FindOrAdd(Action)++);
		// la touche d'origine de cette liaison est notée la première fois qu'on la voit (avant tout déplacement)
		const FKey Origine = GOrigines.FindOrAdd(Repere, Liaison.Key);
		FKey Voulue = Origine;
		// Le FPS associe C à IA_Crouch. Chez nous C change la caméra.
		// Respecter le choix du joueur (Ctrl par défaut) sans toucher à la manette.
		if (bFPS && Action == TEXT("IA_Crouch") && !Origine.IsGamepadKey())
		{
			Voulue = Touche(TEXT("Accroupir"));
		}
		else if (!ActionDeVoiture(Action))
		{
			for (const FHotPointFonctionTouche& F : Fonctions())
			{
				if (F.bEntreesDuPack && F.Defaut == Origine)
				{
					Voulue = Touche(F.Cle);
					break;
				}
			}
		}
		if (Liaison.Key != Voulue)
		{
			Liaison.Key = Voulue;
			++Deplacees;
		}
	}
	if (Deplacees > 0)
	{
		Entrees->RequestRebuildControlMappings();
		UE_LOG(LogHotPoint, Display, TEXT("Touches du joueur : %d liaisons du pack déplacées"), Deplacees);
	}
}

bool HotPointTouches::JustePressee(const APlayerController* PC, FName Fonction)
{
	const FHotPointFonctionTouche* F = Trouver(Fonction);
	if (!PC || !F)
	{
		return false;
	}
	const FKey T = Touche(Fonction);
	if (PC->WasInputKeyJustPressed(T))
	{
		return true;
	}
	return T == F->Defaut && F->Secours.IsValid() && PC->WasInputKeyJustPressed(F->Secours);
}

// La disposition ne change que si Windows bascule le clavier. Éviter de refaire la table à chaque invite.
static const TMap<FKey, FKey>& TableLocale()
{
	const uint64 Active = FHotPointClavier::DispositionActive();
	static uint64 Derniere = Active;
	static TMap<FKey, FKey> Table = FHotPointClavier::ConstruireTable(Active);
	if (Active != Derniere)
	{
		Derniere = Active;
		Table = FHotPointClavier::ConstruireTable(Active);
	}
	return Table;
}

FKey HotPointTouches::ParPlace(const FKey& Recue)
{
	const TMap<FKey, FKey>& Table = TableLocale();
	const FKey* Place = Table.Find(Recue);
	return Place ? *Place : Recue;
}

FString HotPointTouches::Etiquette(const FKey& Touche)
{
	if (!Touche.IsValid())
	{
		return TEXT("AUCUNE");
	}
	static const TMap<FKey, FString> Noms = {
		{ EKeys::SpaceBar, TEXT("ESPACE") }, { EKeys::LeftShift, TEXT("MAJ GAUCHE") }, { EKeys::RightShift, TEXT("MAJ DROITE") },
		{ EKeys::LeftControl, TEXT("CTRL GAUCHE") }, { EKeys::RightControl, TEXT("CTRL DROITE") }, { EKeys::LeftAlt, TEXT("ALT GAUCHE") },
		{ EKeys::RightAlt, TEXT("ALT DROITE") }, { EKeys::LeftMouseButton, TEXT("CLIC GAUCHE") }, { EKeys::RightMouseButton, TEXT("CLIC DROIT") },
		{ EKeys::MiddleMouseButton, TEXT("CLIC MOLETTE") }, { EKeys::ThumbMouseButton, TEXT("SOURIS 4") }, { EKeys::ThumbMouseButton2, TEXT("SOURIS 5") },
		{ EKeys::Tab, TEXT("TAB") }, { EKeys::Enter, TEXT("ENTRÉE") }, { EKeys::CapsLock, TEXT("VERR MAJ") }, { EKeys::BackSpace, TEXT("RETOUR ARRIÈRE") },
		{ EKeys::Up, TEXT("FLÈCHE HAUT") }, { EKeys::Down, TEXT("FLÈCHE BAS") }, { EKeys::Left, TEXT("FLÈCHE GAUCHE") }, { EKeys::Right, TEXT("FLÈCHE DROITE") },
		{ EKeys::One, TEXT("1") }, { EKeys::Two, TEXT("2") }, { EKeys::Three, TEXT("3") }, { EKeys::Four, TEXT("4") }, { EKeys::Five, TEXT("5") },
		{ EKeys::Ampersand, TEXT("1 (&)") }, { EKeys::E_AccentAigu, TEXT("2 (é)") }, { EKeys::Quote, TEXT("3 (\")") }, { EKeys::Apostrophe, TEXT("4 (')") },
		{ EKeys::LeftParantheses, TEXT("5 (()") }, { EKeys::MouseScrollUp, TEXT("MOLETTE HAUT") }, { EKeys::MouseScrollDown, TEXT("MOLETTE BAS") },
	};
	// la lettre que porte cette place sur le clavier du joueur (W rangé = « Z » écrit sur un AZERTY)
	FKey Ecrite = Touche;
	const TMap<FKey, FKey>& Table = TableLocale();
	for (const TPair<FKey, FKey>& T : Table)
	{
		if (T.Value == Touche)
		{
			Ecrite = T.Key;
			break;
		}
	}
	if (const FString* Nom = Noms.Find(Ecrite))
	{
		return *Nom;
	}
	return Ecrite.GetDisplayName().ToUpper().ToString();
}

FString HotPointTouches::InviteAction(const FString& Texte)
{
	if (Texte.IsEmpty()) return FString();
	const FKey Agir = Touche(TEXT("Agir"));
	const FKey Courir = Touche(TEXT("Courir"));
	if (Agir == EKeys::E && Courir == EKeys::LeftShift) return Texte;
	FString Resultat;
	Resultat.Reserve(Texte.Len()+32);
	int32 Debut = 0;
	while (Debut < Texte.Len())
	{
		const int32 Saut = Texte.Find(TEXT("\n"),ESearchCase::CaseSensitive,ESearchDir::FromStart,Debut);
		const int32 Fin = Saut == INDEX_NONE ? Texte.Len() : Saut+1;
		const FStringView Ligne(*Texte+Debut,Fin-Debut);
		const bool bDouble = Ligne.StartsWith(TEXT("Maj + E "),ESearchCase::IgnoreCase);
		if (bDouble || Ligne.StartsWith(TEXT("E — ")) || Ligne.StartsWith(TEXT("E (")) || Ligne.StartsWith(TEXT("E : ")))
		{
			if (bDouble)
			{
				Resultat += Courir == EKeys::LeftShift ? FString(TEXT("Maj")) : Etiquette(Courir);
				Resultat += TEXT(" + ");
			}
			Resultat += Etiquette(Agir);
			Debut += bDouble ? 7 : 1;
		}
		Resultat.AppendChars(*Texte+Debut,Fin-Debut);
		Debut = Fin;
	}
	return Resultat;
}
