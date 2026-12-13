#include "Player/HotPointBancJoueur.h"

#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HotPoint.h"
#include "Player/HotPointJoueurPack.h"
#include "UI/HotPointMenusPack.h"
#include "Vehicles/Voiture/HotPointVoiture.h"

bool UHotPointBancJoueur::ShouldCreateSubsystem(UObject* Outer) const
{
	int32 N = 0;
	return Super::ShouldCreateSubsystem(Outer) && FParse::Value(FCommandLine::Get(), TEXT("-TJ1Banc="), N) && N > 0;
}

void UHotPointBancJoueur::Commande(const FString& Texte)
{
	if (GEngine && GetWorld())
	{
		GEngine->Exec(GetWorld(), *Texte);
	}
}

void UHotPointBancJoueur::Ecrire(const FString& Texte) const
{
	UE_LOG(LogHotPoint, Warning, TEXT("TJ1 RESEAU client%d : %s"), Numero, *Texte);
}

void UHotPointBancJoueur::Touche(const TCHAR* Nom, bool bTenir)
{
	Commande(FString::Printf(TEXT("HotPoint.JoueurPack.Touche %s %s"), Nom, bTenir ? TEXT("tenir") : TEXT("lacher")));
}

bool UHotPointBancJoueur::Une(const FString& Cle)
{
	bool bDeja = false;
	Faits.Add(Cle, &bDeja);
	return !bDeja;
}

bool UHotPointBancJoueur::AllerEtMonter(APlayerController* PC, APawn* Moi)
{
	const double T = Duree - Debut;
	if (Cast<AHotPointVoiture>(Moi))
	{
		if (ETenu >= 0.0)
		{
			Touche(TEXT("E"), false);
			ETenu = -1.0;
			Ecrire(FString::Printf(TEXT("t+%.1f AU VOLANT de %s"), T, *Moi->GetName()));
		}
		return true;
	}
	AHotPointVoiture* Proche = nullptr;
	double Mieux = TNumericLimits<double>::Max();
	for (TActorIterator<AHotPointVoiture> It(GetWorld()); It; ++It)
	{
		const double D = FVector::Dist2D(It->GetActorLocation(), Moi->GetActorLocation());
		// libre : ni contrôleur (chez le serveur), ni joueur du pack au volant (chez moi, le contrôleur des autres n'existe pas)
		if (!It->GetController() && !UHotPointPackJoueur::JoueurAuVolant(*It) && D < Mieux)
		{
			Mieux = D;
			Proche = *It;
		}
	}
	if (T >= ProchainVu)
	{
		// mesure (06/12, 2e banc empaqueté : jamais au volant) : la voiture libre la plus proche et ma place, toutes les 5 s
		ProchainVu = T + 5.0;
		Ecrire(FString::Printf(TEXT("t+%.1f CONDUCTEUR VOIT : voiture libre la plus proche %s (en %s) a %.0f m ; moi en (%.0f %.0f %.0f) ; E tenu %d"), T,
			Proche ? *Proche->GetName() : TEXT("aucune"), Proche ? *Proche->GetActorLocation().ToCompactString() : TEXT("-"), Proche ? Mieux / 100.0 : -1.0, Moi->GetActorLocation().X, Moi->GetActorLocation().Y,
			Moi->GetActorLocation().Z, ETenu >= 0.0 ? 1 : 0));
		// mesure (06/12, 3e banc : à 2 m, E tenu, aucune demande au serveur) : ce que voit le composant qui fait monter, chez moi
		const UHotPointConduitePack* Conduite = UHotPointConduitePack::De(Moi);
		FString Raison = TEXT("-");
		const bool bPeut = Conduite && Proche && Conduite->PeutMonter(Proche, 0.f, &Raison);
		FVector OeilVue;
		FRotator RegardVue;
		PC->GetPlayerViewPoint(OeilVue, RegardVue);
		Ecrire(FString::Printf(TEXT("t+%.1f CONDUCTEUR COMPOSANT : %s ; peut monter %d (%s) ; invite « %s » %.2f ; menu %d ; E enfoncee %d ; regard %.0f deg de la voiture ; vue %s"),
			T, Conduite ? TEXT("present") : TEXT("ABSENT"), bPeut ? 1 : 0, *Raison, Conduite ? *Conduite->Invite : TEXT(""), Conduite ? Conduite->InviteAvancee : -9.f,
			UHotPointMenusPack::EstOuvert(GetWorld()) ? 1 : 0, PC->IsInputKeyDown(EKeys::E) ? 1 : 0,
			Proche ? FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct((Proche->GetActorLocation() - Moi->GetActorLocation()).GetSafeNormal2D(), RegardVue.Vector().GetSafeNormal2D()), -1.0, 1.0))) : -1.0,
			PC->GetViewTarget() ? *PC->GetViewTarget()->GetName() : TEXT("aucune")));
	}
	if (!Proche)
	{
		return false;
	}
	if (Mieux > 220.0)
	{
		const FVector Vers = Proche->GetActorLocation() - Moi->GetActorLocation();
		Moi->AddMovementInput(FVector(Vers.X, Vers.Y, 0.0).GetSafeNormal(), 1.f);
		return false;
	}
	const FVector Oeil = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Moi->GetActorLocation();
	PC->SetControlRotation(UKismetMathLibrary::FindLookAtRotation(Oeil, Proche->GetActorLocation() - FVector(0.0, 0.0, 40.0)));
	if (ETenu < 0.0)
	{
		Touche(TEXT("E"), true);
		ETenu = T;
	}
	else if (T - ETenu > 4.0)
	{
		// rien n'est venu (voiture prise par un autre, mauvaise visée) : on relâche et on recommence
		Touche(TEXT("E"), false);
		ETenu = -1.0;
	}
	return false;
}

void UHotPointBancJoueur::Conduire()
{
	const double T = Duree - Debut;
	if (!bGaz)
	{
		Touche(TEXT("W"), true);
		bGaz = true;
	}
	if (T >= ProchainVolant)
	{
		ProchainVolant = T + 2.0;
		Touche(TEXT("A"), false);
		Touche(TEXT("D"), false);
		Volant = (Volant + 1) % 3;
		if (Volant == 1) { Touche(TEXT("D"), true); }
		else if (Volant == 2) { Touche(TEXT("A"), true); }
	}
}

void UHotPointBancJoueur::Tick(float DeltaTime)
{
	UWorld* Monde = GetWorld();
	if (!Monde || Monde->GetNetMode() != NM_Client)
	{
		return;
	}
	if (Numero == 0)
	{
		FParse::Value(FCommandLine::Get(), TEXT("-TJ1Banc="), Numero);
		FParse::Value(FCommandLine::Get(), TEXT("-TJ1Fin="), FichierFin);
		Activite = Numero == 2 ? TEXT("TRICHEUR") : (Numero % 3 == 0 ? TEXT("TIREUR") : ((Numero % 3 == 1 && Numero > 1) ? TEXT("CONDUCTEUR") : TEXT("MARCHEUR")));
		Hasard.Initialize(Numero);
		Cap = Hasard.FRandRange(0.f, 360.f);
		Ecrire(FString::Printf(TEXT("joueur d'essai en C++ charge (activite %s)"), *Activite));
	}
	Duree += DeltaTime;
	APlayerController* PC = Monde->GetFirstPlayerController();
	APawn* Moi = PC ? PC->GetPawn() : nullptr;
	if (!Moi)
	{
		return;
	}
	if (Debut < 0.0)
	{
		Debut = Duree;
		Ecrire(FString::Printf(TEXT("DEPART : activite %s, pion %s"), *Activite, *Moi->GetName()));
		// chaque tir tiré ici est écrit (lignes « TJ1 RESEAU joueur : TIR MODELE ») : le bilan les compare aux tirs jugés par le serveur
		Commande(TEXT("HotPoint.JoueurPack.JournalReseau 3"));
	}
	const double T = Duree - Debut;
	const bool bAuVolant = Cast<AHotPointVoiture>(Moi) != nullptr;
	++Images;
	Somme += DeltaTime;
	Pire = FMath::Max(Pire, static_cast<double>(DeltaTime));
	if (T >= Seconde + 1.0)
	{
		Ecrire(FString::Printf(TEXT("t+%.1f BANC images/s %.1f, plus longue image %.1f ms ; activite %s ; pion %s ; tirs envoyes %d ; voiture : %s"), T,
			Images / FMath::Max(Somme, 1e-6), Pire * 1000.0, *Activite, *Moi->GetClass()->GetName(), Tirs,
			bAuVolant ? *UHotPointPackJoueur::EcartVoitureDe(Moi) : TEXT("aucune")));
		Seconde = T;
		Images = 0;
		Somme = 0.0;
		Pire = 0.0;
	}
	if ((!FichierFin.IsEmpty() && IFileManager::Get().FileExists(*FichierFin)) || T > 1200.0)
	{
		if (Une(TEXT("fin")))
		{
			for (const TCHAR* Nom : { TEXT("W"), TEXT("A"), TEXT("D"), TEXT("E") }) { Touche(Nom, false); }
			Ecrire(FString::Printf(TEXT("t+%.1f FINI (%s)"), T, T > 1200.0 ? TEXT("20 min") : TEXT("fin du banc")));
			Commande(TEXT("quit"));
		}
		return;
	}
	// l'arme : une demande faite avant que le serveur ait donné le kit est perdue ; redemandée trois fois
	for (const double Quand : { 6.0, 10.0, 14.0 })
	{
		if (T >= Quand && Une(FString::Printf(TEXT("arme%.0f"), Quand)))
		{
			Commande(TEXT("HotPoint.JoueurPack.Arme 0"));
		}
	}
	if (T < 8.0)
	{
		return;
	}
	if (Activite == TEXT("MARCHEUR"))
	{
		if (T >= ProchainCap)
		{
			ProchainCap = T + 3.0;
			Cap = Hasard.FRandRange(0.f, 360.f);
		}
		Moi->AddMovementInput(FRotator(0.f, Cap, 0.f).Vector(), 1.f);
	}
	else if (Activite == TEXT("TIREUR"))
	{
		const APawn* Cible = nullptr;
		double Mieux = TNumericLimits<double>::Max();
		for (TActorIterator<ACharacter> It(Monde); It; ++It)
		{
			const double D = FVector::Dist(It->GetActorLocation(), Moi->GetActorLocation());
			if (*It != Moi && UHotPointPackJoueur::EstPionDeLaBase(*It) && D < Mieux)
			{
				Mieux = D;
				Cible = *It;
			}
		}
		if (T >= ProchainVu)
		{
			// mesure (06/12, 2e banc empaqueté : 0 tir envoyé) : ce que le tireur voit, toutes les 5 s
			ProchainVu = T + 5.0;
			int32 NbPersos = 0;
			for (TActorIterator<ACharacter> It(Monde); It; ++It)
			{
				NbPersos += *It != Moi ? 1 : 0;
			}
			Ecrire(FString::Printf(TEXT("t+%.1f TIREUR VOIT : %d personnages autour, cible %s a %.0f m"), T, NbPersos,
				Cible ? *Cible->GetName() : TEXT("aucune"), Cible ? Mieux / 100.0 : -1.0));
		}
		if (Cible)
		{
			const FVector Oeil = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Moi->GetActorLocation();
			PC->SetControlRotation(UKismetMathLibrary::FindLookAtRotation(Oeil, Cible->GetActorLocation() + FVector(0.0, 0.0, 15.0)));
			// comme une main : nouvelle cible, la visée tourne, puis 0,3 s avant de tirer (le serveur voit la visée avec le retard
			// du réseau et refuse un tir annoncé loin de sa visée)
			if (Cible != DerniereCible.Get())
			{
				DerniereCible = Cible;
				ViseDepuis = T;
			}
			if (T >= ProchainTir && T - ViseDepuis >= 0.3)
			{
				ProchainTir = T + 0.5;
				Commande(TEXT("HotPoint.JoueurPack.Touche LeftMouseButton"));
				++Tirs;
			}
			if (static_cast<int32>(T) % 5 < 2)
			{
				Moi->AddMovementInput(FRotator(0.f, Cap, 0.f).Vector(), 1.f);
			}
		}
	}
	else if (Activite == TEXT("CONDUCTEUR"))
	{
		if (AllerEtMonter(PC, Moi))
		{
			Conduire();
		}
	}
	else if (Activite == TEXT("TRICHEUR"))
	{
		// 08.21 : à pied : monter à plus de 30 m, puis 20 demandes par seconde pendant 3 s (toutes refusées : portée)
		if (T >= 12.0 && Une(TEXT("loin")))
		{
			Commande(TEXT("HotPoint.Voiture.TricheMonterLoin"));
			Ecrire(FString::Printf(TEXT("t+%.1f TRICHEUR : monter dans une voiture a plus de 30 m"), T));
		}
		if (T >= 16.0 && T < 19.0 && !bAuVolant)
		{
			const int32 N = static_cast<int32>((T - 16.0) * 20.0);
			if (Une(FString::Printf(TEXT("rafale%d"), N)))
			{
				Commande(TEXT("HotPoint.Voiture.TricheMonterLoin"));
			}
			if (N == 59 && Une(TEXT("rafale_fin")))
			{
				Ecrire(FString::Printf(TEXT("t+%.1f TRICHEUR : 60 demandes de monter envoyees en 3 s"), T));
			}
		}
		if (T < 20.0 || !AllerEtMonter(PC, Moi))
		{
			return;
		}
		if (AuVolantDepuis < 0.0)
		{
			AuVolantDepuis = T;
		}
		const double TV = T - AuVolantDepuis;
		Conduire();
		if (TV >= 6.0 && TV < 9.0)
		{
			const int32 N = static_cast<int32>((TV - 6.0) * 10.0);
			if (Une(FString::Printf(TEXT("entrees%d"), N)))
			{
				Commande(TEXT("HotPoint.Voiture.TricheEntrees"));
			}
			if (N == 29 && Une(TEXT("entrees_fin")))
			{
				Ecrire(FString::Printf(TEXT("t+%.1f TRICHEUR : 30 envois de touches hors bornes (gaz 5, volant 9) en 3 s"), T));
			}
		}
		if (TV >= 15.0 && Une(TEXT("teleporte")))
		{
			const FVector P = Moi->GetActorLocation();
			Commande(TEXT("HotPoint.Voiture.TricheTeleporter"));
			const FVector Q = Moi->GetActorLocation();
			Ecrire(FString::Printf(TEXT("t+%.1f TRICHEUR : voiture teleportee chez moi de (%.0f %.0f) a (%.0f %.0f)"), T, P.X, P.Y, Q.X, Q.Y));
			PlaceAvantTriche = FVector2D(P.X, P.Y);
			TricheDepuis = T;
		}
		if (TricheDepuis >= 0.0 && T - TricheDepuis <= 6.0 && T >= ProchainSuivi)
		{
			ProchainSuivi = T + 0.5;
			const FVector Q = Moi->GetActorLocation();
			Ecrire(FString::Printf(TEXT("t+%.1f TRICHEUR : ma voiture chez moi en (%.0f %.0f), a %.0f m de la place avant la triche ; %s"), T, Q.X, Q.Y,
				FVector2D::Distance(PlaceAvantTriche, FVector2D(Q.X, Q.Y)) / 100.0, *UHotPointPackJoueur::EcartVoitureDe(Moi)));
		}
	}
}
