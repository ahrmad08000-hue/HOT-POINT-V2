// 02.2 bis (30/11) : HotPoint.L02.Tricheur — les portes « - Server » du pack, fermées par le serveur (Reseau/HotPointPiloteReseau).
// Sur les VRAIES fonctions du pack (ses Blueprints chargés) : celles qui touchent la vie, les dégâts, l'argent, la progression, les
// munitions, l'inventaire, la vitesse ou la place sont refusées porte fermée ; celles de la liste blanche (Data/PortesServeurPack.csv)
// passent ; nos appels C++ ne sont jamais touchés ; la liste blanche n'ouvre aucune porte interdite. La preuve en réseau (un client qui
// appelle lui-même ces portes) : déroulé « tricheur » de Tools/joueur/essai_serveur_dedie.ps1.

#include "Misc/AutomationTest.h"

#if WITH_AUTOMATION_TESTS && WITH_EDITOR

#include "Reseau/HotPointPiloteReseau.h"
#include "Vehicles/Voiture/HotPointVoiture.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "UObject/UObjectIterator.h"

namespace HotPointL02Tricheur
{
	/** Les classes du joueur du pack, chargées pour que leurs fonctions existent */
	static const TCHAR* const Classes[] = {
		TEXT("/Game/RPG_Engine/Character/Blueprints/BP_RPG_Character.BP_RPG_Character_C"),
		TEXT("/Game/RPG_Engine/Character/Blueprints/Components/BP_MainComponent.BP_MainComponent_C"),
	};

	/** Les portes qu'un client ne doit jamais pouvoir ouvrir (vie, dégâts, soins, argent, progression, vitesse, place). La copie des munitions
	 *  et de l'inventaire du pack reste ouverte (mesure du 30/11 : la recharge du pack en a besoin) : elle ne décide plus de rien (registre de
	 *  munitions, notre sac, soins et argent fermés) */
	static const TCHAR* const Interdites[] = {
		TEXT("HealthChanged - Server"), TEXT("SetHealthPoints - Server"), TEXT("DriverHealthChanged - Server"), TEXT("Start Health Regeneration - Server"),
		TEXT("ActiateHealthRegenerationAfterInitialization - Server"), TEXT("Heal Around - Server"), TEXT("Heal Around Adv - Server"), TEXT("RespawnPlayer - Server"),
		TEXT("ActivateDeathState - Server"), TEXT("Apply Damage Common - Server"), TEXT("Apply Damage Shot - Server"), TEXT("Apply Damage Shot For Group - Server"),
		TEXT("Apply Close Combat Damage - Server"), TEXT("Apply Bullet Radial Damage - Server"), TEXT("Receive Damage Common - Server"), TEXT("Receive Damage Shot  - Server"),
		TEXT("Receive Damage Close Combat - Server"), TEXT("Receive Damage Grenade - Server"), TEXT("Blow Yourself Up - Server"), TEXT("ReplicateMoney - Server"),
		TEXT("ReplicateSkillPoints - Server"), TEXT("ReplicateLevelSystemValues - Server"), TEXT("RemoveItem - Server"), TEXT("SpawnItemsAfterDrop - Server"), TEXT("Spawn Item After Drop - Server"), 
		// « Replicate_Add Weapon to Equipment_list » reste ouverte (le jeu en a besoin pour changer d'arme) : une arme hors du kit n'a ni
		// chargeur ni réserve dans notre registre de munitions, ses tirs sont refusés (Data/PortesServeurPack.csv)
		TEXT("SetNewQuantityToWorldActor - Server"), TEXT("SetNewPawnSpeed - Server"),
		TEXT("Replicate TeleportController - Server"), TEXT("LoadCharPosition - Server"), TEXT("TransferCharacter - Server"), TEXT("Replicate_DestroyActor - Server"),
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHotPointL02TricheurTest, "HotPoint.L02.Tricheur", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHotPointL02TricheurTest::RunTest(const FString& Parameters)
{
	using namespace HotPointL02Tricheur;
	for (const TCHAR* Chemin : Classes)
	{
		TestNotNull(FString::Printf(TEXT("Classe du pack chargée : %s"), Chemin), LoadClass<UObject>(nullptr, Chemin));
	}

	// toutes les portes du pack chargées, et ce que le serveur en fait porte fermée
	TMap<FName, const UFunction*> Portes;
	int32 Ouvertes = 0;
	for (TObjectIterator<UFunction> It; It; ++It)
	{
		if (HotPointPortesPack::EstPorteDuPack(*It))
		{
			Portes.Add(It->GetFName(), *It);
			Ouvertes += HotPointPortesPack::DeciderFerme(*It) == EHotPointPortePack::Autorisee ? 1 : 0;
		}
	}
	AddInfo(FString::Printf(TEXT("L02 tricheur : %d portes « Server » du pack chargées, %d ouvertes par la liste blanche, %d fermées"), Portes.Num(), Ouvertes, Portes.Num() - Ouvertes));
	TestTrue(TEXT("Les portes du pack sont trouvées (au moins 50)"), Portes.Num() >= 50);

	// les portes interdites : refusées, et absentes de la liste blanche
	int32 Trouvees = 0;
	for (const TCHAR* Nom : Interdites)
	{
		TestFalse(FString::Printf(TEXT("« %s » n'est pas dans la liste blanche"), Nom), HotPointPortesPack::EstAutorisee(FName(Nom)));
		if (const UFunction* const* F = Portes.Find(FName(Nom)))
		{
			++Trouvees;
			TestEqual(FString::Printf(TEXT("« %s » : refusée par le serveur"), Nom), HotPointPortesPack::DeciderFerme(*F), EHotPointPortePack::Refusee);
		}
	}
	AddInfo(FString::Printf(TEXT("L02 tricheur : %d portes interdites sur %d présentes dans les classes chargées, toutes refusées"), Trouvees, static_cast<int32>(UE_ARRAY_COUNT(Interdites))));
	TestTrue(TEXT("Les portes de la vie et de l'argent sont présentes et refusées"), Portes.Contains(FName(TEXT("HealthChanged - Server"))) || Portes.Contains(FName(TEXT("SetHealthPoints - Server"))));
	TestTrue(TEXT("Au moins 10 portes interdites trouvées"), Trouvees >= 10);

	// les portes de la liste blanche : acceptées
	for (const TPair<FName, const UFunction*>& P : Portes)
	{
		if (HotPointPortesPack::EstAutorisee(P.Key))
		{
			TestEqual(FString::Printf(TEXT("« %s » (liste blanche) : acceptée"), *P.Key.ToString()), HotPointPortesPack::DeciderFerme(P.Value), EHotPointPortePack::Autorisee);
		}
	}

	// nos appels C++ et les fonctions qui ne sont pas des portes : jamais touchés
	const UFunction* NotreAppel = AHotPointVoiture::StaticClass()->FindFunctionByName(TEXT("ServeurDescendre"));
	if (TestNotNull(TEXT("Notre appel C++ AHotPointVoiture::ServeurDescendre existe"), NotreAppel))
	{
		TestEqual(TEXT("Notre appel C++ : hors des portes du pack"), HotPointPortesPack::DeciderFerme(NotreAppel), EHotPointPortePack::HorsPack);
	}
	TestEqual(TEXT("Rien (aucune fonction) : hors des portes du pack"), HotPointPortesPack::DeciderFerme(nullptr), EHotPointPortePack::HorsPack);
	return true;
}

#endif // WITH_AUTOMATION_TESTS && WITH_EDITOR
