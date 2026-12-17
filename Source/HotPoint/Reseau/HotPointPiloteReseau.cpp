// Les portes « - Server » du pack, fermées à l'entrée du serveur : voir HotPointPiloteReseau.h

#include "Reseau/HotPointPiloteReseau.h"
#include "HotPoint.h"

#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	TAutoConsoleVariable<int32> CVarPortesPack(TEXT("HotPoint.Reseau.PortesPack"), 2,
		TEXT("02.2 bis : les appels « - Server » du pack RPG_Engine reçus par le serveur. 0 = ouvert (avant) ; 1 = journal (tout passe, chaque porte vue est écrite une fois : inventaire) ; 2 = fermé : seules les portes de Data/PortesServeurPack.csv (autorisee = 1) passent"),
		ECVF_Default);

	/** Le journal ne répète pas : la 1re, 2e et 3e fois, puis une fois sur RefusTousLes */
	constexpr int32 RefusEcritsAuDebut = 3;
	constexpr int32 RefusTousLes = 50;
	/** La table est relue au plus toutes les RelectureS si le fichier a changé [s] */
	constexpr double RelectureS = 2.0;

	struct FListeBlanche
	{
		TSet<FName> Autorisees;
		FDateTime DateFichier;
		double ProchainControle = 0.0;
		bool bLue = false;
	};

	FListeBlanche& Liste()
	{
		static FListeBlanche Instance;
		return Instance;
	}

	TMap<FName, int32>& RefusParNom()
	{
		static TMap<FName, int32> Instance;
		return Instance;
	}

	TSet<FName>& PortesVues()
	{
		static TSet<FName> Instance;
		return Instance;
	}

	int32 Refusees = 0;
	int32 Autorisees = 0;

	/** Lit Data/PortesServeurPack.csv : « Name,autorisee,raison » ; seules les deux premières colonnes comptent (les noms n'ont pas de virgule) */
	void LireListe(bool bForcer)
	{
		FListeBlanche& L = Liste();
		const double Maintenant = FPlatformTime::Seconds();
		if (!bForcer && L.bLue && Maintenant < L.ProchainControle)
		{
			return;
		}
		L.ProchainControle = Maintenant + RelectureS;
		const FString Chemin = HotPointPortesPack::CheminCsv();
		const FDateTime Date = IFileManager::Get().GetTimeStamp(*Chemin);
		if (L.bLue && Date == L.DateFichier)
		{
			return;
		}
		TArray<FString> Lignes;
		L.Autorisees.Reset();
		L.DateFichier = Date;
		L.bLue = true;
		if (!FFileHelper::LoadFileToStringArray(Lignes, *Chemin))
		{
			UE_LOG(LogHotPoint, Warning, TEXT("PORTES DU PACK : %s illisible : AUCUNE porte du pack n'est ouverte"), *Chemin);
			return;
		}
		for (int32 I = 1; I < Lignes.Num(); ++I)
		{
			TArray<FString> Champs;
			Lignes[I].ParseIntoArray(Champs, TEXT(","), false);
			if (Champs.Num() >= 2 && Champs[1].TrimStartAndEnd() == TEXT("1"))
			{
				L.Autorisees.Add(FName(*Champs[0].TrimStartAndEnd()));
			}
		}
		UE_LOG(LogHotPoint, Display, TEXT("PORTES DU PACK : %s lu : %d porte(s) ouverte(s), interrupteur HotPoint.Reseau.PortesPack %d"), *Chemin, L.Autorisees.Num(),
			CVarPortesPack.GetValueOnAnyThread());
	}

	FString NomDe(const UObject* Object)
	{
		if (!Object)
		{
			return TEXT("?");
		}
		const AActor* Acteur = Cast<AActor>(Object);
		if (!Acteur)
		{
			Acteur = Object->GetTypedOuter<AActor>();
		}
		return Acteur && Acteur != Object ? FString::Printf(TEXT("%s (%s)"), *Object->GetName(), *Acteur->GetName()) : Object->GetName();
	}
}

namespace
{
	// Le kit FPS n'a aucune exception. Une classe dérivée conserve cette règle,
	// y compris hors du dossier. Les méthodes natives du moteur restent hors filtre.
	bool EstAppelFPS(const UFunction* Function)
	{
		if (!Function || !Function->HasAnyFunctionFlags(FUNC_NetServer))
		{
			return false;
		}
		for (const UClass* C = Function->GetOwnerClass(); Cast<UBlueprintGeneratedClass>(C); C = C->GetSuperClass())
		{
			if (C->GetOutermost()->GetName().StartsWith(TEXT("/Game/MultiplayerFPSKIT/")))
			{
				return true;
			}
		}
		return false;
	}
}

bool HotPointPortesPack::EstPorteDuPack(const UFunction* Function)
{
	if (!Function || !Function->HasAnyFunctionFlags(FUNC_NetServer))
	{
		return false;
	}
	const UClass* Classe = Function->GetOwnerClass();
	return EstAppelFPS(Function) || (Classe && Cast<UBlueprintGeneratedClass>(Classe) != nullptr && Classe->GetPathName().StartsWith(DossierPack()));
}

bool HotPointPortesPack::EstAutorisee(FName NomFonction)
{
	LireListe(false);
	return Liste().Autorisees.Contains(NomFonction);
}

EHotPointPortePack HotPointPortesPack::DeciderFerme(const UFunction* Function)
{
	if (EstAppelFPS(Function))
	{
		return EHotPointPortePack::Refusee;
	}
	if (!EstPorteDuPack(Function))
	{
		return EHotPointPortePack::HorsPack;
	}
	return EstAutorisee(Function->GetFName()) ? EHotPointPortePack::Autorisee : EHotPointPortePack::Refusee;
}

EHotPointPortePack HotPointPortesPack::Decider(const UFunction* Function)
{
	if (EstAppelFPS(Function))
	{
		return EHotPointPortePack::Refusee;
	}
	const int32 Mode = CVarPortesPack.GetValueOnAnyThread();
	if (Mode <= 0 || !EstPorteDuPack(Function))
	{
		return EHotPointPortePack::HorsPack;
	}
	if (Mode == 1)
	{
		return EHotPointPortePack::Autorisee;
	}
	return DeciderFerme(Function);
}

int32 HotPointPortesPack::NombreRefusees()
{
	return Refusees;
}

int32 HotPointPortesPack::NombreAutorisees()
{
	return Autorisees;
}

FString HotPointPortesPack::CheminCsv()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data/PortesServeurPack.csv"));
}

bool UHotPointPiloteReseau::ShouldCallRemoteFunction(UObject* Object, UFunction* Function, const FReplicationFlags& RepFlags) const
{
	if (!Super::ShouldCallRemoteFunction(Object, Function, RepFlags))
	{
		return false;
	}
	if (!IsServer())
	{
		return true;
	}
	const EHotPointPortePack Decision = HotPointPortesPack::Decider(Function);
	if (Decision == EHotPointPortePack::HorsPack)
	{
		return true;
	}
	const FName Nom = Function->GetFName();
	if (Decision == EHotPointPortePack::Autorisee)
	{
		++Autorisees;
		bool bDejaVue = false;
		PortesVues().Add(Nom, &bDejaVue);
		if (!bDejaVue)
		{
			UE_LOG(LogHotPoint, Warning, TEXT("PORTE VUE : « %s » de %s, classe %s (%s)"), *Nom.ToString(), *NomDe(Object), *Function->GetOwnerClass()->GetName(),
				HotPointPortesPack::EstAutorisee(Nom) ? TEXT("dans la liste blanche") : TEXT("HORS de la liste blanche"));
		}
		return true;
	}
	++Refusees;
	int32& Compte = RefusParNom().FindOrAdd(Nom);
	++Compte;
	if (Compte <= RefusEcritsAuDebut || Compte % RefusTousLes == 0)
	{
		UE_LOG(LogHotPoint, Warning, TEXT("PORTE FERMÉE : « %s » de %s REFUSÉE par le serveur (%d fois pour cette porte, %d en tout)"), *Nom.ToString(), *NomDe(Object), Compte, Refusees);
	}
	return false;
}

#if !UE_BUILD_SHIPPING
namespace
{
	/**
	 * Essai du client tricheur (02.2 bis) : « HotPoint.Tricheur.Appel <nom de la fonction>|<valeur> » appelle, chez ce joueur, une fonction
	 * de son pion ou d'un de ses composants (une porte « - Server » du pack : elle part au serveur), tous les nombres à <valeur> (1000
	 * par défaut), les vrais/faux à vrai, les acteurs à son propre pion. Le serveur doit la refuser (« PORTE FERMÉE »).
	 */
	FAutoConsoleCommandWithWorldAndArgs CommandeTricheur(TEXT("HotPoint.Tricheur.Appel"),
		TEXT("Essai du client tricheur (02.2 bis) : HotPoint.Tricheur.Appel <nom de la fonction>|<valeur> (une porte « - Server » du pack, appelée par ce joueur)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* Monde)
		{
			const FString Tout = FString::Join(Args, TEXT(" "));
			FString NomTexte, ValeurTexte;
			if (!Tout.Split(TEXT("|"), &NomTexte, &ValeurTexte))
			{
				NomTexte = Tout;
			}
			NomTexte.TrimStartAndEndInline();
			const double Valeur = ValeurTexte.IsEmpty() ? 1000.0 : FCString::Atod(*ValeurTexte);
			APlayerController* PC = Monde ? Monde->GetFirstPlayerController() : nullptr;
			APawn* Pion = PC ? PC->GetPawn() : nullptr;
			if (!Pion)
			{
				UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TRICHEUR : pas de pion, « %s » non appelée"), *NomTexte);
				return;
			}
			TArray<UObject*> Candidats;
			Candidats.Add(Pion);
			for (UActorComponent* C : Pion->GetComponents())
			{
				Candidats.Add(C);
			}
			for (UObject* Cible : Candidats)
			{
				UFunction* Fonction = Cible ? Cible->FindFunction(FName(*NomTexte)) : nullptr;
				// la console ne garde qu'une espace entre deux mots (« Receive Damage Shot  - Server » en a deux) : comparaison sans les espaces
				if (!Fonction && Cible)
				{
					const FString Cherche = NomTexte.Replace(TEXT(" "), TEXT(""));
					for (TFieldIterator<UFunction> ItF(Cible->GetClass()); ItF && !Fonction; ++ItF)
					{
						Fonction = ItF->GetName().Replace(TEXT(" "), TEXT("")) == Cherche ? *ItF : nullptr;
					}
				}
				if (!Fonction)
				{
					continue;
				}
				uint8* Parametres = static_cast<uint8*>(FMemory::Malloc(FMath::Max<int32>(Fonction->ParmsSize, 1), Fonction->GetMinAlignment()));
				FMemory::Memzero(Parametres, FMath::Max<int32>(Fonction->ParmsSize, 1));
				int32 Remplis = 0;
				for (TFieldIterator<FProperty> It(Fonction); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
				{
					FProperty* P = *It;
					if (P->HasAnyPropertyFlags(CPF_ReturnParm))
					{
						continue;
					}
					P->InitializeValue_InContainer(Parametres);
					void* Ici = P->ContainerPtrToValuePtr<void>(Parametres);
					if (FNumericProperty* N = CastField<FNumericProperty>(P))
					{
						if (N->IsFloatingPoint())
						{
							N->SetFloatingPointPropertyValue(Ici, Valeur);
						}
						else if (!N->IsEnum())
						{
							N->SetIntPropertyValue(Ici, static_cast<int64>(Valeur));
						}
						++Remplis;
					}
					else if (FBoolProperty* B = CastField<FBoolProperty>(P))
					{
						B->SetPropertyValue(Ici, true);
						++Remplis;
					}
					else if (FObjectPropertyBase* O = CastField<FObjectPropertyBase>(P))
					{
						if (Pion->IsA(O->PropertyClass))
						{
							O->SetObjectPropertyValue(Ici, Pion);
							++Remplis;
						}
					}
				}
				// un événement de Blueprint n'est envoyé au serveur que par la machine virtuelle de script : ProcessEvent l'exécuterait chez
				// ce joueur (UObject::ProcessEvent n'aiguille que les fonctions C++). Comme un vrai tricheur : l'envoi réseau lui-même
				// (le calcul du moteur, GetFunctionCallspace, répondait « ici » pour ces portes : on l'écrit, mais on envoie quand même,
				// comme le ferait un tricheur qui écrit directement au réseau)
				const int32 Espace = Cible->GetFunctionCallspace(Fonction, nullptr);
				const bool bPorteServeur = Fonction->HasAnyFunctionFlags(FUNC_NetServer);
				if (bPorteServeur && Monde->GetNetMode() == NM_Client)
				{
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TRICHEUR : appel « %s » sur %s (%d paramètre(s) mis à %g ou vrai ; drapeaux 0x%08X, callspace %d), envoyé au serveur"), *NomTexte,
						*Cible->GetName(), Remplis, Valeur, static_cast<uint32>(Fonction->FunctionFlags), Espace);
					Cible->CallRemoteFunction(Fonction, Parametres, nullptr, nullptr);
				}
				else
				{
					UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TRICHEUR : « %s » sur %s non envoyée (porte du serveur : %s ; drapeaux 0x%08X ; callspace %d ; mode réseau %d)"), *NomTexte,
						*Cible->GetName(), bPorteServeur ? TEXT("oui") : TEXT("non"), static_cast<uint32>(Fonction->FunctionFlags), Espace, static_cast<int32>(Monde->GetNetMode()));
				}
				for (TFieldIterator<FProperty> It(Fonction); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
				{
					It->DestroyValue_InContainer(Parametres);
				}
				FMemory::Free(Parametres);
				return;
			}
			UE_LOG(LogHotPoint, Warning, TEXT("TJ1 TRICHEUR : « %s » introuvable sur %s et ses composants"), *NomTexte, *Pion->GetName());
		}));
}
#endif

// 08 (p) (06/12) : mesure du budget réseau par classe d'acteur, seulement sur demande (-HotPointCanaux) ; la partie normale garde le canal du moteur
void UHotPointPiloteReseau::PostInitProperties()
{
	if (!HasAnyFlags(RF_ClassDefaultObject) && FParse::Param(FCommandLine::Get(), TEXT("HotPointCanaux")))
	{
		for (FChannelDefinition& Def : ChannelDefinitions)
		{
			if (Def.ChannelName == NAME_Actor)
			{
				Def.ClassName = FName(TEXT("/Script/HotPoint.HotPointCanalActeur"));
				UE_LOG(LogHotPoint, Display, TEXT("Pilote réseau : canal d'acteur compteur d'octets (-HotPointCanaux, fiche 08 (p))"));
			}
		}
	}
	Super::PostInitProperties();
}
