// 02.2 bis (30/11, session Joueur) : LES PORTES « - Server » DU PACK, FERMÉES À L'ENTRÉE DU SERVEUR.
// Le pack RPG_Engine laisse un joueur appeler 264 fonctions du serveur (« HealthChanged - Server », « ReplicateMoney - Server »,
// « Replicate_Inventory List - Server »…) : un client tricheur pouvait se rendre sa vie, son argent ou ses objets. Ce pilote réseau
// (le GameNetDriver du jeu, Config/DefaultEngine.ini) refuse, sur le serveur, tout appel « Server » d'une classe Blueprint du pack qui
// n'est pas dans la liste blanche Data/PortesServeurPack.csv. Nos appels C++ et les autres packs ne sont pas touchés.
// Moteur 5.8 : UNetDriver::ShouldCallRemoteFunction est demandé à chaque appel reçu (Engine/Private/DataReplication.cpp l. 1391).
// Méthode et décisions : TASKS/PRODUCTION-AAA/02_combat-arrestation.md, « 02.2 bis — méthode ».
#pragma once

#include "CoreMinimal.h"
#include "IpNetDriver.h"
#include "HotPointPiloteReseau.generated.h"

/** Ce que le serveur fait d'un appel reçu d'un joueur */
enum class EHotPointPortePack : uint8
{
	/** Pas une porte du pack (nos appels C++, un autre pack, un appel vers un client) : la règle du moteur seule */
	HorsPack,
	/** Porte du pack, dans la liste blanche : exécutée */
	Autorisee,
	/** Porte du pack, hors de la liste blanche : refusée (interrupteur à 2) */
	Refusee,
};

/** Les portes du pack : la liste blanche et la décision, sans réseau (l'essai HotPoint.L02.Tricheur s'en sert directement) */
namespace HotPointPortesPack
{
	/** Le dossier des Blueprints du pack dont les appels « Server » passent par la liste blanche */
	inline const TCHAR* DossierPack() { return TEXT("/Game/RPG_Engine/"); }

	/** Vrai si Function est un appel « Server » d'une classe Blueprint du pack */
	HOTPOINT_API bool EstPorteDuPack(const UFunction* Function);

	/** Vrai si le nom est dans Data/PortesServeurPack.csv avec autorisee = 1 (la table est lue une fois, puis relue si le fichier change) */
	HOTPOINT_API bool EstAutorisee(FName NomFonction);

	/** La décision du serveur pour cet appel, selon l'interrupteur HotPoint.Reseau.PortesPack (0 ouvert, 1 journal, 2 fermé) */
	HOTPOINT_API EHotPointPortePack Decider(const UFunction* Function);

	/** La décision avec la porte fermée (interrupteur à 2), quel que soit l'interrupteur : pour les essais */
	HOTPOINT_API EHotPointPortePack DeciderFerme(const UFunction* Function);

	/** Compteurs depuis le lancement (essais, journal) */
	HOTPOINT_API int32 NombreRefusees();
	HOTPOINT_API int32 NombreAutorisees();

	/** Chemin complet de Data/PortesServeurPack.csv */
	HOTPOINT_API FString CheminCsv();
}

/**
 * Le pilote réseau du jeu : celui du moteur (UIpNetDriver), plus les portes du pack fermées sur le serveur. Chaque refus est écrit au
 * journal (« PORTE FERMÉE »), chaque porte vue en mode journal aussi, une fois (« PORTE VUE »).
 */
UCLASS(transient, config = Engine)
class HOTPOINT_API UHotPointPiloteReseau : public UIpNetDriver
{
	GENERATED_BODY()

public:
	virtual bool ShouldCallRemoteFunction(UObject* Object, UFunction* Function, const FReplicationFlags& RepFlags) const override;
	/** 08 (p) : avec -HotPointCanaux, le canal d'acteur devient UHotPointCanalActeur (octets par classe), avant la lecture des canaux (NetDriver.cpp:842) */
	virtual void PostInitProperties() override;
};
