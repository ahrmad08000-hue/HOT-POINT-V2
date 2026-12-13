// L'horloge commune des lieux (T06a E14, T06c S1, TB1 B2) : l'heure du jeu (0-24) que lisent les commerces, la banque et la
// fouille, sans dépendre du module qui la tient. La ville neuve la branche sur son ciel (AHotPointCiel::HeureActuelle, une seule
// horloge : GAME_DESIGN §6) ; sans source (quartier gris, essais), l'heure est inconnue et tout est « ouvert » (règle de la fouille).
// Module Data : ne dépend de rien (ARCHITECTURE.md §2, point 4).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "HotPointHorloge.generated.h"

UCLASS()
class UHotPointHorloge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UHotPointHorloge* Get(const UObject* Contexte);

	/** L'heure du jeu ; faux (et 12 h) si aucune horloge n'est branchée */
	bool Heure(float& HeureOut) const;

	/** Branche la source (le ciel de la ville neuve) */
	void DefinirSource(TFunction<float()> InSource) { Source = MoveTemp(InSource); }

	/** Essais : une heure fixe (au-dessus de la source) ; < 0 pour l'enlever */
	void ForcerHeurePourTest(float InHeure) { HeureForcee = InHeure; }

	/** Une heure est-elle dans la plage [De, A[ ? (A < De : la plage passe minuit ; De = A : jour et nuit) */
	static bool DansLaPlage(float Heure, float De, float A);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	TFunction<float()> Source;
	float HeureForcee = -1.f;
};
