// T13, T15 : commandes d'essai des compétences et de la planque (joueur local ; le serveur décide comme pour un vrai clic).

#include "Competences/HotPointCompetences.h"
#include "Engine/World.h"
#include "Equipement/HotPointArmure.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HotPoint.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Planque/HotPointPlanque.h"
#include "Progression/HotPointProgression.h"
#include "Sac/HotPointSac.h"
#include "Salon/HotPointSalon.h"
#include "Weapons/HotPointSante.h"

namespace
{
	APlayerState* Local(const UWorld* W)
	{
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? PC->PlayerState : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs CmdCompetence(TEXT("HotPoint.Competences.Demander"), TEXT("T13 : apprendre <NOM> [rangs] ; reprendre voleur|police ; lire"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			UHotPointCompetences* C = UHotPointCompetences::De(Local(W));
			if (!C || A.Num() == 0) { return; }
			if (A[0] == TEXT("apprendre") && A.Num() > 1) { for (int32 I = 0; I < (A.Num() > 2 ? FCString::Atoi(*A[2]) : 1); ++I) { C->DemanderApprendre(FName(*A[1])); } }
			else if (A[0] == TEXT("reprendre")) { C->DemanderReprendre(A.Num() > 1 && A[1] == TEXT("police")); }
			// ce que cela change sur son personnage, en ville
			if (const ACharacter* P = Cast<ACharacter>(C->GetOwner<APlayerState>()->GetPawn()))
			{
				const UHotPointSante* Sa = P->FindComponentByClass<UHotPointSante>();
				const UHotPointSac* Sac = UHotPointSac::De(P);
				const UHotPointArmure* Ar = UHotPointArmure::De(P);
				UE_LOG(LogHotPoint, Warning, TEXT("T13 EN VILLE : vie %.0f sur %.0f, sac %d places, %d pansements, gilet %.0f, allure %.0f cm/s, bonus course %.1f %%, crochetage de 20 s : %.1f s"),
					Sa ? Sa->GetSante() : -1.f, Sa ? Sa->GetSanteMax() : -1.f, Sac ? Sac->GetContenu().NbEmplacements : -1, Sac ? Sac->GetContenu().Combien(TEXT("PANSEMENT")) : -1,
					Ar ? Ar->GetArmureMax() : -1.f, P->GetCharacterMovement()->MaxWalkSpeed, HotPointCompetences::Bonus(P, TEXT("COURSE")), HotPointCompetences::DureeCrochetage(P, 20.f));
			}
			for (const bool bPolice : { false, true }) { UE_LOG(LogHotPoint, Display, TEXT("Compétences : %s : %d points gagnés, %d mis, rôle %s ; %s"), bPolice ? TEXT("police") : TEXT("voleur"), C->PointsGagnes(bPolice), C->PointsMis(bPolice), *C->Role(bPolice).ToString(), *C->GetMessage()); }
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdPlanque(TEXT("HotPoint.Planque.Demander"), TEXT("T15 : construire|finir|projet|vendre <NOM> ; blanchir <dollars> ; demenager"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
		{
			UHotPointPlanque* P = UHotPointPlanque::De(Local(W));
			if (!P || A.Num() == 0) { return; }
			const FName Nom = A.Num() > 1 ? FName(*A[1]) : NAME_None;
			if (A[0] == TEXT("construire")) { P->DemanderConstruire(Nom); }
			else if (A[0] == TEXT("finir")) { P->DemanderFinir(Nom); }
			else if (A[0] == TEXT("projet")) { P->DemanderProjet(Nom); }
			else if (A[0] == TEXT("vendre")) { P->DemanderVendre(Nom); }
			else if (A[0] == TEXT("blanchir")) { P->DemanderBlanchir(A.Num() > 1 ? FCString::Atoi(*A[1]) : MAX_int32); }
			else if (A[0] == TEXT("demenager")) { P->DemanderDemenager(); }
			UE_LOG(LogHotPoint, Display, TEXT("Planque : %s"), *P->GetMessage());
		}));

#if !UE_BUILD_SHIPPING
	// captures et parties d'essai : jamais sur le vrai profil (même garde que HotPoint.Carriere.Exemple)
	FAutoConsoleCommandWithWorldAndArgs CmdExemple(TEXT("HotPoint.Planque.Exemple"), TEXT("T13, T15 (profil d'essai seulement) : compétences, installations et butin d'un joueur avancé"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* W)
		{
			APlayerState* J = Local(W);
			UHotPointSalon* S = UHotPointSalon::De(J);
			UHotPointCompetences* C = UHotPointCompetences::De(J);
			UHotPointPlanque* P = UHotPointPlanque::De(J);
			FString Profil;
			if (!S || !C || !P || !J->HasAuthority() || !FParse::Value(FCommandLine::Get(), TEXT("ProfilPersonnage="), Profil) || !Profil.StartsWith(TEXT("essai")) || FParse::Param(FCommandLine::Get(), TEXT("StableNullID")))
			{
				UE_LOG(LogHotPoint, Warning, TEXT("Planque : exemple refusé (profil d'essai seulement)"));
				return;
			}
			const auto Prendre = [C](const TCHAR* Nom, int32 N) { for (int32 I = 0; I < N; ++I) { C->ServeurApprendre(FName(Nom)); } };
			Prendre(TEXT("DOIGTS_DE_FEE"), 3);
			Prendre(TEXT("PROFIL_BAS"), 2);
			Prendre(TEXT("DOS_SOLIDE"), 5);
			Prendre(TEXT("MARCHAND"), 5);
			Prendre(TEXT("BLANCHISSEUR"), 4);
			Prendre(TEXT("PEAU_DURE"), 2);
			Prendre(TEXT("PIEDS_LEGERS"), 2);
			Prendre(TEXT("MENOTTES_RAPIDES"), 3);
			Prendre(TEXT("GILET_LOURD"), 4);
			S->ServeurDonnerArgent(9000, 6000);
			P->ServeurConstruire(TEXT("BLANCHIMENT"));
			P->ServeurFinir(TEXT("BLANCHIMENT"));
			P->ServeurConstruire(TEXT("PLANIFICATION"));
			P->ServeurDonnerButin(TEXT("BIJOUX"), 1);
			P->ServeurDonnerButin(TEXT("TELEPHONE"), 2);
			P->ServeurProjet(TEXT("BLANCHIMENT"));
		}));
#endif
}
