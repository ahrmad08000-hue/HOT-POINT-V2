// T22 (20/12) : signature, titres, dette, Légende, « Partir et revenir » (fiche TASKS/T22-ecran-carriere.md). Le serveur décide de tout.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Carriere/HotPointCarriere.h"
#include "Carriere/HotPointCarriereTables.h"
#include "Kismet/GameplayStatics.h"
#include "Partie/HotPointPartie.h"
#include "Partie/HotPointPartieDonnees.h"
#include "Partie/Tests/HotPointTR1Outils.h"
#include "Progression/HotPointProgression.h"
#include "Salon/HotPointBoutique.h"
#include "Salon/HotPointSalon.h"
#include "UI/HotPointTextes.h"

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FHotPointT22Carriere, FHotPointTR1Test, "HotPoint.T22.Carriere", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHotPointT22Carriere::RunTest(const FString&)
{
	HotPointCarriereTables::Recharger();
	HotPointPartieDonnees::Recharger();
	TArray<FString> Erreurs;
	TestTrue(TEXT("tables justes"), HotPointCarriereTables::Verifier(Erreurs));
	for (const FString& E : Erreurs) { AddError(E); }
	// chaque mesure montrée a son texte pour le joueur
	TArray<TMap<FString, FString>> Lignes;
	HotPointUI::LireCsv(TEXT("Data/Mesures.csv"), Lignes);
	for (const TMap<FString, FString>& L : Lignes)
	{
		TestFalse(TEXT("texte de ") + HotPointUI::Chaine(L, TEXT("Name")), HotPointUI::Chaine(L, TEXT("affichage")).IsEmpty());
	}

	UGameplayStatics::DeleteGameInSlot(TEXT("HotPointSalon_T22EssaiVoleur"), 0);
	HotPointTR1::FMonde W(TEXT("T22_Essai"));
	UHotPointSalons* Salons = UHotPointSalons::Get(W.Monde);
	if (!TestNotNull(TEXT("salons"), Salons)) { return false; }
	APlayerState* Voleur = W.Joueur(EHotPointEquipe::Bandit, TEXT("T22EssaiVoleur"));
	UHotPointSalon* S = Salons->Assurer(Voleur);
	UHotPointCarriere* C = UHotPointCarriere::De(Voleur);
	if (!TestTrue(TEXT("salon et carrière"), S && C)) { return false; }
	S->ServeurProfilNeuf();
	FString Raison;

	// --- la signature : la gratuite est à tous ; les autres demandent un niveau et de l'argent, une seule fois
	TestTrue(TEXT("La Clé tordue est gratuite"), C->ServeurChoisirSignature(TEXT("CLE_TORDUE")));
	TestFalse(TEXT("niveau 5 demandé"), C->ServeurChoisirSignature(TEXT("PLUME_NOIRE"), &Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("niveau 5")));
	S->ServeurDefinirNiveau(false, 5);
	S->ServeurDonnerArgent(0, 149 - S->GetArgentPropre());
	TestFalse(TEXT("149 $ : refusé"), C->ServeurChoisirSignature(TEXT("PLUME_NOIRE"), &Raison));
	TestTrue(TEXT("la signature n'a pas bougé"), C->GetSignature() == TEXT("CLE_TORDUE") && S->GetArgentPropre() == 149);
	S->ServeurDonnerArgent(0, 51);
	TestTrue(TEXT("200 $ : achetée"), C->ServeurChoisirSignature(TEXT("PLUME_NOIRE")));
	C->ServeurChoisirSignature(TEXT("CLE_TORDUE"));
	C->ServeurChoisirSignature(TEXT("PLUME_NOIRE"));
	TestEqual(TEXT("payée une seule fois"), S->GetArgentPropre(), 50);
	TestFalse(TEXT("signature inventée"), C->ServeurChoisirSignature(TEXT("FAUSSE")));

	// --- la dette : on paie ce qu'on a ; les intérêts montent seulement si on ne verse rien, et jamais sans fin
	TestEqual(TEXT("sans ce mobile, aucune dette"), C->GetDette(), 0);
	C->ServeurChoisirMobile(TEXT("DETTE"));
	TestEqual(TEXT("20 000 $ dus"), C->GetDette(), 20000);
	TestEqual(TEXT("on ne paie pas plus que ce qu'on a"), C->ServeurRembourser(5000), 50);
	TestEqual(TEXT("une somme négative ne rend pas d'argent"), C->ServeurRembourser(-5000), 0);
	TestEqual(TEXT("plus un sou"), S->GetArgentPropre(), 0);
	S->ServeurSauver(); // date la dernière visite
	const int64 Ici = FDateTime::UtcNow().ToUnixTimestamp();
	C->ServeurUsure(Ici + 86400 + 60);
	TestEqual(TEXT("il a versé : pas d'intérêts pour cette absence"), C->GetDette(), 19950);
	C->ServeurUsure(Ici + 2 * 86400 + 120);
	TestTrue(TEXT("un jour sans rien verser : 1 %"), FMath::Abs(C->GetDette() - (19950 + 200)) <= 1);
	C->ServeurUsure(Ici + 900ll * 86400);
	TestEqual(TEXT("plafond : 25 % de 20 000 $"), C->GetDette(), 19950 + 5000);
	S->ServeurDonnerArgent(0, 30000);
	C->ServeurRembourser(MAX_int32);
	TestEqual(TEXT("tout payé, le reste lui appartient"), S->GetArgentPropre(), 30000 - 24950);
	TestEqual(TEXT("La Dette menée au bout"), C->GetMobile(false).PalierDe(TEXT("DETTE")), 4);
	TestEqual(TEXT("un point de compétence"), C->PointsCompetence(false), 1);

	// --- les titres : seulement les siens
	TestFalse(TEXT("titre pas gagné"), C->ServeurPorterTitre(TEXT("FORTUNE_4")));
	TestTrue(TEXT("« Libre », gagné en payant tout"), C->ServeurPorterTitre(TEXT("DETTE_4")));
	TestTrue(TEXT("titre porté : ") + C->TitrePorte(), C->TitrePorte() == TEXT("Libre"));

	// --- la Légende
	const int64 Trente = HotPointProgression::XpPourNiveau(30);
	S->ServeurEcrireFinDePartie(false, static_cast<int32>(Trente + 29999 - S->GetXp(false)), 0);
	TestEqual(TEXT("un XP de moins : Légende II"), C->Legende(false), 2);
	TestTrue(TEXT("rang : ") + C->NomRang(false), C->NomRang(false) == TEXT("Légende II"));
	TestFalse(TEXT("Partir : refusé sous la Légende III"), C->ServeurPartirEtRevenir(&Raison));
	TestTrue(TEXT("raison : ") + Raison, Raison.Contains(TEXT("Légende III")));
	TestEqual(TEXT("un refus ne touche à rien"), S->GetNiveau(false), 30);
	S->ServeurEcrireFinDePartie(false, 1, 4000);
	S->ServeurDefinirNiveau(true, 14);
	// de quoi voir ce qui part : un article de voleur, un de policier
	FName ArtV, ArtP;
	for (const FHotPointArticle& A : HotPointBoutique::Articles())
	{
		if (A.bKit || A.Prix <= 0) { continue; }
		if (ArtV.IsNone() && A.PourCamp(false)) { ArtV = A.Nom; }
		if (ArtP.IsNone() && A.PourCamp(true) && !A.PourCamp(false)) { ArtP = A.Nom; }
	}
	FHotPointStock R1, R2;
	R1.Article = ArtV;
	R1.Quantite = 2;
	R2.Article = ArtP;
	R2.Quantite = 1;
	S->ServeurRendre({ R1, R2 });
	const bool bArtP = S->Possede(ArtP) > 0;
	TestTrue(TEXT("articles dans la réserve"), S->Possede(ArtV) >= 2);
	TestEqual(TEXT("places de sac avant"), C->PlacesSac(), 0);

	TestTrue(TEXT("Légende III : il part et revient"), C->ServeurPartirEtRevenir(&Raison));
	TestEqual(TEXT("niveau 1"), S->GetNiveau(false), 1);
	TestEqual(TEXT("XP à zéro"), static_cast<int32>(S->GetXp(false)), static_cast<int32>(HotPointProgression::XpPourNiveau(1)));
	TestEqual(TEXT("argent sale de départ"), S->GetArgentSale(), FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_sale_depart"), 0.f)));
	TestEqual(TEXT("argent propre de départ"), S->GetArgentPropre(), FMath::RoundToInt(HotPointBoutique::Reglage(TEXT("argent_propre_depart"), 500.f)));
	TestEqual(TEXT("la réserve de voleur part aussi (sinon on achète tout avant)"), S->Possede(ArtV), 0);
	TestTrue(TEXT("l'armoire de policier reste"), !bArtP || S->Possede(ArtP) > 0);
	TestEqual(TEXT("sa carrière de policier ne bouge pas"), S->GetNiveau(true), 14);
	TestTrue(TEXT("… et reste ouverte"), C->PoliceGardee());
	TestEqual(TEXT("insigne : trois Légendes gardées"), C->GetLegendesGardees(), 3);
	TestEqual(TEXT("+2 places de sac"), C->PlacesSac(), 2);
	TestEqual(TEXT("+1 point par Légende, et celui de son mobile"), C->PointsCompetence(false), 4);
	TestTrue(TEXT("ses titres et sa signature restent"), C->TitrePorte() == TEXT("Libre") && C->GetSignature() == TEXT("PLUME_NOIRE") && C->ServeurPorterTitre(TEXT("LEGENDE")));
	TestFalse(TEXT("pas deux fois de suite"), C->ServeurPartirEtRevenir());

	// --- relu de la sauvegarde
	TestTrue(TEXT("écrit"), S->ServeurSauver());
	S->ServeurProfilNeuf();
	TestTrue(TEXT("profil neuf : rien"), C->GetDeparts() == 0 && C->GetLegendesGardees() == 0 && C->GetSignature().IsNone());
	TestTrue(TEXT("relu"), S->ServeurCharger());
	TestTrue(TEXT("départ, Légendes, signature, titre relus"), C->GetDeparts() == 1 && C->GetLegendesGardees() == 3 && C->GetSignature() == TEXT("PLUME_NOIRE")
		&& C->PossedeSignature(TEXT("PLUME_NOIRE")) && C->TitrePorte() == TEXT("Légende") && C->PlacesSac() == 2);
	UGameplayStatics::DeleteGameInSlot(S->CaseSauvegarde(), 0);
	return true;
}

#endif
