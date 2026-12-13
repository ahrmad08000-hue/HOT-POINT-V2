// Le calcul de l'endurance : voir HotPointEndurance.h

#include "Prison/HotPointEndurance.h"
#include "Prison/HotPointLigneArrestation.h"

namespace
{
	/** Au-delà, le temps sans courir ne change plus rien (la réserve est pleine) : on le borne pour garder la précision des flottants */
	constexpr float EndSansCourirMaxS = 3600.f;
}

void HotPointEndurance::Borner(FHotPointEtatEndurance& Etat, float Reserve)
{
	const float Plafond = FMath::Max(0.f, Reserve);
	Etat.Endurance = Etat.Endurance < 0.f ? Plafond : FMath::Min(Etat.Endurance, Plafond);
}

bool HotPointEndurance::PeutCourir(const FHotPointEtatEndurance& Etat)
{
	// une réserve pas encore connue est pleine
	return (Etat.Endurance < 0.f || Etat.Endurance > 0.f) && !Etat.bEpuise;
}

void HotPointEndurance::Avancer(FHotPointEtatEndurance& Etat, const FHotPointLigneArrestation& Ligne, float Reserve, float DtS, bool bVeutCourir)
{
	Borner(Etat, Reserve);
	if (DtS <= 0.f || Reserve <= 0.f)
	{
		return;
	}

	if (bVeutCourir && PeutCourir(Etat))
	{
		Etat.Endurance = FMath::Max(0.f, Etat.Endurance - Ligne.endurance_baisse_par_s * DtS);
		Etat.SansCourirS = 0.f;
		if (Etat.Endurance <= 0.f)
		{
			Etat.bEpuise = true;
		}
	}
	else
	{
		// la recharge ne compte que la part de ce pas qui tombe après la pause
		const float Avant = Etat.SansCourirS;
		const float Apres = Avant + DtS;
		const float Recharge = FMath::Clamp(Apres - FMath::Max(Avant, Ligne.endurance_pause_s), 0.f, DtS);
		Etat.SansCourirS = FMath::Min(Apres, EndSansCourirMaxS);
		Etat.Endurance = FMath::Min(Reserve, Etat.Endurance + Ligne.endurance_recharge_par_s * Recharge);
	}

	if (Etat.bEpuise && Etat.Endurance > Ligne.endurance_reprise)
	{
		Etat.bEpuise = false;
	}
}

void HotPointEndurance::Sauter(FHotPointEtatEndurance& Etat, const FHotPointLigneArrestation& Ligne, float Reserve)
{
	Depenser(Etat, Ligne.endurance_saut, Reserve);
}

void HotPointEndurance::Depenser(FHotPointEtatEndurance& Etat, float Cout, float Reserve)
{
	Borner(Etat, Reserve);
	Etat.Endurance = FMath::Max(0.f, Etat.Endurance - FMath::Max(0.f, Cout));
	Etat.SansCourirS = 0.f;
	if (Etat.Endurance <= 0.f)
	{
		Etat.bEpuise = true;
	}
}
