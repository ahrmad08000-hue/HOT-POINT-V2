#include "Vehicles/Poursuite/HotPointVolantRoute.h"

#include "Vehicles/Voiture/HotPointVoiture.h"

void FHotPointVolantRoute::Preparer(AHotPointVoiture* V, FName LignePilote)
{
	Voiture = V;
	Pilote.Demarrer(FHotPointPiloteIA::EComportement::Poursuivre, LignePilote, 0);
	FHotPointPlanPilote Plan;
	Plan.Chemin = [this](const FVector2D& Ici, const FVector2D& Nez, const FVector2D& Vers, TArray<FVector2D>& Out)
	{
		const AHotPointVoiture* Moi = Voiture.Get();
		const FHotPointCirculationReseau* R = HotPointVolantForme::Voies(Moi);
		if (!R || !HotPointRoutesPolice::Chemin(*R, FVector(Ici * 100.0, Moi->GetActorLocation().Z), FVector(Nez, 0.0), FVector(Vers * 100.0, ButZ), Chemin))
		{
			return false;
		}
		Out.Reset(Chemin.Points.Num());
		for (const FVector& P : Chemin.Points)
		{
			Out.Add(FVector2D(P) / 100.0);
		}
		return true;
	};
	// jamais « droit dessus » : il suit les rues
	Plan.LigneLibre = [](const FVector2D&, const FVector2D&) { return false; };
	Pilote.DefinirPlan(MoveTemp(Plan));
}

void FHotPointVolantRoute::Aller(const FVector& But, float ArretM, float VitesseMaxKmh, double T, float Dt)
{
	AHotPointVoiture* V = Voiture.Get();
	if (!V)
	{
		return;
	}
	if (T >= Evitement)
	{
		Evitement = T + PasS;
		Chercher(*V, Pilote, Chemin.Points);
	}
	DecalageSuiviM = FMath::FInterpConstantTo(DecalageSuiviM, DecalageM, Dt, HotPointVolantForme::EcartMS);
	ButZ = static_cast<float>(But.Z);
	FHotPointVueIA Vue;
	Vue.bAller = true;
	Vue.CiblePos = But;
	Vue.ArretM = ArretM;
	Vue.VitesseMaxKmh = FMath::Min(VitesseMaxKmh, VitesseObstacleKmh);
	Vue.DecalageM = DecalageSuiviM;
	Vue.DemiTourLibreM = DemiTourLibreM;
	V->DefinirEntrees(Pilote.Decider(*V, Vue, static_cast<float>(T)));
}

void FHotPointVolantRoute::Freiner()
{
	if (AHotPointVoiture* V = Voiture.Get())
	{
		const float Kmh = V->GetVitesseSolKmh();
		FHotPointEntreesVoiture Touches;
		Touches.Frein = Kmh > 3.f ? 1.f : 0.f;
		Touches.bFreinMain = Kmh <= 3.f;
		V->DefinirEntrees(Touches);
	}
}
