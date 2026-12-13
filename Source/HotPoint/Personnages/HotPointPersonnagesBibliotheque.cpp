// Personnalisation des joueurs (TP1) : fonctions appelables par script. Voir HotPointPersonnagesBibliotheque.h

#include "Personnages/HotPointPersonnagesBibliotheque.h"
#include "Personnages/HotPointAssemblage.h"
#include "Components/SkeletalMeshComponent.h"

int32 UHotPointPersonnagesBibliotheque::Habiller(USkeletalMeshComponent* Meneur, FName Tenue, int32 Peau, int32 Corpulence, FName Cheveux, FName Barbe, int32 CouleurCheveux)
{
	FHotPointApparence Apparence;
	Apparence.Tenue = Tenue;
	Apparence.Cheveux = Cheveux;
	Apparence.Barbe = Barbe;
	Apparence.CouleurCheveux = static_cast<uint8>(FMath::Clamp(CouleurCheveux, 0, 255));
	Apparence.Peau = static_cast<uint8>(FMath::Clamp(Peau, 0, 255));
	Apparence.Corpulence = static_cast<uint8>(FMath::Clamp(Corpulence, 0, 255));
	HotPointAssemblage::PreparerMeneur(Meneur);
	return HotPointAssemblage::Habiller(Meneur, Apparence);
}
