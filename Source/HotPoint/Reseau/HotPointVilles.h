#pragma once

#include "CoreMinimal.h"

// L’annuaire ne compte que les humains en activité. Une réservation occupe une place sans être un adversaire.
namespace HotPointVilles
{
	FString Choisir(const FString& Json, bool bPolice, const FString& Exclue = FString());
	bool Configure();
	FString Annuaire();
}
