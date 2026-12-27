#pragma once

#include "Vehicles/Voiture/HotPointReglagesPoursuite.h"

struct FHotPointProfilPoursuite
{
	float Ch = 0.f, Kmh = 0.f, Secondes = 0.f, Kg = 0.f;
	enum class ETransmission : uint8 { Traction, Propulsion, Integrale };
	ETransmission Transmission = ETransmission::Propulsion;

	static const TMap<FName, FHotPointProfilPoursuite>& Catalogue();
	void Appliquer(FHotPointLigneConduitePoursuite& R) const;
};
