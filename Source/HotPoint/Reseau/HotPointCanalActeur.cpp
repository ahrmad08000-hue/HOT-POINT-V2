// 08 (p) : voir HotPointCanalActeur.h

#include "Reseau/HotPointCanalActeur.h"
#include "GameFramework/Actor.h"
#include "Net/DataBunch.h"

TMap<FName, int64>& UHotPointCanalActeur::Octets()
{
	static TMap<FName, int64> Table;
	return Table;
}

void UHotPointCanalActeur::RemettreAZero()
{
	Octets().Reset();
}

FPacketIdRange UHotPointCanalActeur::SendBunch(FOutBunch* Bunch, bool Merge)
{
	if (Bunch && GetActor())
	{
		const int64 N = (Bunch->GetNumBits() + 7) / 8;
		Octets().FindOrAdd(GetActor()->GetClass()->GetFName()) += N;
		// le détail voiture par voiture, et les ouvertures de canal à part (un réveil de sommeil réseau rouvre le canal : état complet)
		if (GetActor()->GetClass()->GetName().StartsWith(TEXT("HotPointVoiture")) && !GetActor()->GetClass()->GetName().StartsWith(TEXT("HotPointVoitureCirculation")))
		{
			Octets().FindOrAdd(FName(*FString::Printf(TEXT("  voiture %s"), *GetActor()->GetName()))) += N;
			if (Bunch->bOpen)
			{
				Octets().FindOrAdd(FName(TEXT("  voitures : ouvertures de canal"))) += N;
				Octets().FindOrAdd(FName(TEXT("  voitures : nombre d'ouvertures (x1024)"))) += 1024;
			}
		}
	}
	return Super::SendBunch(Bunch, Merge);
}
