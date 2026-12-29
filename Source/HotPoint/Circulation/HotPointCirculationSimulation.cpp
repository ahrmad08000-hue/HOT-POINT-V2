// TM4 — circulation civile : la conduite des voitures sur leurs voies (voir l'en-tête).

#include "Circulation/HotPointCirculationSimulation.h"

#include "Circulation/HotPointCirculationDonnees.h"
#include "Circulation/HotPointCirculationReseau.h"

namespace HotPointCircSimCalc
{
	constexpr float Loin = 1.e7f;
	constexpr float VitesseLaterale = 130.f; // cm/s : changement de voie en ~3 s
	constexpr float Gravite = 981.f;
}

void FHotPointCircParams::Lire(const FHotPointCircDonnees& D)
{
	TempsSuivi = D.Valeur(TEXT("idm_temps_suivi_s"), 1.5f);
	EcartMin = D.Valeur(TEXT("idm_ecart_min_m"), 2.f) * 100.f;
	Acceleration = D.Valeur(TEXT("idm_acceleration"), 1.5f) * 100.f;
	FreinageConfort = D.Valeur(TEXT("idm_freinage_confort"), 2.f) * 100.f;
	Exposant = D.Valeur(TEXT("idm_exposant"), 4.f);
	PartUrgence = D.Valeur(TEXT("freinage_urgence_part_adherence"), 0.8f);
	PartVirage = D.Valeur(TEXT("virage_part_adherence"), 0.4f);
	VariationVitesse = D.Valeur(TEXT("variation_vitesse_kmh"), 10.f) / 0.036f;
	TempsReaction = D.Valeur(TEXT("temps_reaction_s"), 1.f);
	FeuVert = D.Valeur(TEXT("feu_vert_s"), 25.f);
	FeuJaune = D.Valeur(TEXT("feu_jaune_s"), 3.f);
	FeuDegagement = D.Valeur(TEXT("feu_rouge_degagement_s"), 2.f);
	DelaiReservation = D.Valeur(TEXT("reservation_delai_s"), 8.f);
	UrgenceDistance = D.Valeur(TEXT("urgence_distance_m"), 70.f) * 100.f;
	UrgenceDecalage = D.Valeur(TEXT("urgence_decalage_m"), 1.6f) * 100.f;
	UrgenceVitesse = D.Valeur(TEXT("urgence_vitesse_kmh"), 10.f) / 0.036f;
	UrgenceReprise = D.Valeur(TEXT("urgence_reprise_s"), 2.f);
	BloqueAttente = D.Valeur(TEXT("bloque_attente_s"), 2.f);
	PaniqueRayon = D.Valeur(TEXT("panique_rayon_m"), 80.f) * 100.f;
	PaniqueDuree = D.Valeur(TEXT("panique_duree_s"), 12.f);
	PaniqueFacteurVitesse = D.Valeur(TEXT("panique_facteur_vitesse"), 1.4f);
	PaniqueFacteurSuivi = D.Valeur(TEXT("panique_facteur_suivi"), 0.5f);
	ContournementAttente = D.Valeur(TEXT("contournement_attente_s"), 4.f);
	ContournementDuree = D.Valeur(TEXT("contournement_duree_s"), 8.f);
	ContournementLibre = D.Valeur(TEXT("contournement_libre_m"), 40.f) * 100.f;
	FileJoueur = D.Valeur(TEXT("file_joueur_m"), 40.f) * 100.f;
	PoidsToutDroit = D.Valeur(TEXT("poids_tout_droit"), 0.5f);
	PoidsTourner = D.Valeur(TEXT("poids_tourner"), 0.25f);
	KlaxonAttente = D.Valeur(TEXT("klaxon_attente_s"), 2.f);
	KlaxonRepos = D.Valeur(TEXT("klaxon_repos_s"), 4.f);
}

void FHotPointCirculationSimulation::Initialiser(const FHotPointCirculationReseau* InReseau, const FHotPointCircParams& InParams)
{
	Reseau = InReseau;
	Params = InParams;
	Agents.Reset();
	Libres.Reset();
	OccupationRaccords.Reset();
	Attentes.Reset();
	AttentesAvant.Reset();
	ParVoie.Reset();
	ParVoie.SetNum(Reseau ? Reseau->NbVoies() : 0);
	VoiesTouchees.Reset();
	NbActifsCache = 0;
}

const TArray<int32>& FHotPointCirculationSimulation::Occupation(int32 Raccord) const
{
	static const TArray<int32> Vide;
	const TArray<int32>* O = OccupationRaccords.Find(Raccord);
	return O ? *O : Vide;
}

int32 FHotPointCirculationSimulation::Ajouter(int32 Voie, float S, float V, const FHotPointCircModele& Modele, int32 IndexModele, int32 Graine)
{
	const int32 Index = Libres.Num() > 0 ? Libres.Pop(EAllowShrinking::No) : Agents.AddDefaulted();
	FHotPointCircAgent& G = Agents[Index];
	G = FHotPointCircAgent();
	G.bActif = true;
	G.Id = Graine;
	G.Modele = IndexModele;
	G.Voie = Voie;
	G.S = S;
	G.DemiLongueur = Modele.LongueurM * 50.f;
	// posée près du bout de sa voie (ligne d'arrêt d'un carrefour) : elle arrive à une vitesse qui lui permet de s'y arrêter en
	// freinage confortable (sinon une voiture posée à 5 m d'un feu rouge à 35 km/h le grille forcément)
	const float AvantLigne = FMath::Max(0.f, Reseau->Voie(Voie).Longueur - S - G.DemiLongueur - 50.f);
	G.V = FMath::Min(V, FMath::Sqrt(2.f * Params.FreinageConfort * AvantLigne));
	G.DemiLargeur = Modele.LargeurM * 50.f;
	G.Hasard.Initialize(Graine);
	// vitesse visée : celle de la route, ± VariationVitesse (pack : U[50 - 10 ; 50 + 10] km/h), en proportion
	const float VRoute = Reseau->Voie(Voie).VitesseMax;
	G.FacteurVitesse = VRoute > 1.f ? FMath::Max(0.5f, 1.f + G.Hasard.FRandRange(-1.f, 1.f) * Params.VariationVitesse / 1389.f) : 1.f;
	++NbActifsCache;
	return Index;
}

void FHotPointCirculationSimulation::Liberer(int32 Index, bool bTout)
{
	FHotPointCircAgent& G = Agents[Index];
	// on garde le raccord où l'on roule (sauf quand la voiture quitte la simulation de voie : retrait, physique)
	const int32 Garde = (!bTout && G.Etat == EHotPointCircEtat::Roule && Reseau->Voies.IsValidIndex(G.Voie) && Reseau->Voie(G.Voie).bRaccord)
		? G.Voie : INDEX_NONE;
	for (TPair<int32, TArray<int32>>& O : OccupationRaccords)
	{
		if (O.Key != Garde)
		{
			O.Value.Remove(Index);
		}
	}
	G.Reservation = Garde;
	G.AgeReservation = 0.f;
}

void FHotPointCirculationSimulation::Retirer(int32 Index)
{
	if (!Agents.IsValidIndex(Index) || !Agents[Index].bActif)
	{
		return;
	}
	Liberer(Index, true);
	Agents[Index].bActif = false;
	Libres.Add(Index);
	--NbActifsCache;
}

void FHotPointCirculationSimulation::Sortir(int32 Index)
{
	FHotPointCircAgent& G = Agents[Index];
	Liberer(Index, true);
	G.Etat = EHotPointCircEtat::Physique;
	G.Route.Reset();
}

void FHotPointCirculationSimulation::Accidenter(int32 Index)
{
	Liberer(Index, true);
	Agents[Index].Etat = EHotPointCircEtat::Accidentee;
	Agents[Index].Route.Reset();
}

bool FHotPointCirculationSimulation::Reprendre(int32 Index, const FVector& Lieu, const FVector& Avant, float VitesseCmS)
{
	FHotPointCircAgent& G = Agents[Index];
	int32 Voie = INDEX_NONE;
	float S = 0.f, Dec = 0.f;
	if (!Reseau->Projeter(Lieu, 300.f, Voie, S, Dec, Avant))
	{
		return false;
	}
	G.Etat = EHotPointCircEtat::Roule;
	G.Voie = Voie;
	G.S = S;
	G.Decalage = FMath::Clamp(Dec, -Reseau->Voie(Voie).Largeur, Reseau->Voie(Voie).Largeur);
	G.DecalageCible = 0.f;
	G.V = FMath::Max(0.f, VitesseCmS);
	G.A = 0.f;
	G.Route.Reset();
	G.TempsObstacle = G.Contournement = 0.f;
	if (Reseau->Voie(Voie).bRaccord)
	{
		OccupationRaccords.FindOrAdd(Voie).AddUnique(Index);
		G.Reservation = Voie;
	}
	return true;
}

bool FHotPointCirculationSimulation::PlaceLibre(int32 Voie, float S, float Ecart) const
{
	for (const FHotPointCircAgent& G : Agents)
	{
		if (G.bActif && G.Etat == EHotPointCircEtat::Roule && G.Voie == Voie && FMath::Abs(G.S - S) < Ecart + G.DemiLongueur)
		{
			return false;
		}
	}
	return true;
}

void FHotPointCirculationSimulation::Pose(const FHotPointCircAgent& Agent, FVector& Lieu, FVector& Direction) const
{
	Reseau->Position(Agent.Voie, Agent.S, Agent.Decalage, Lieu, Direction);
}

void FHotPointCirculationSimulation::RemplirParVoie()
{
	for (int32 V : VoiesTouchees)
	{
		ParVoie[V].Reset();
	}
	VoiesTouchees.Reset();
	for (int32 I = 0; I < Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Agents[I];
		if (!G.bActif || G.Etat != EHotPointCircEtat::Roule)
		{
			continue;
		}
		if (ParVoie[G.Voie].Num() == 0)
		{
			VoiesTouchees.Add(G.Voie);
		}
		ParVoie[G.Voie].Add(I);
	}
	for (int32 V : VoiesTouchees)
	{
		ParVoie[V].Sort([this](int32 A, int32 B) { return Agents[A].S < Agents[B].S; });
	}
}

bool FHotPointCirculationSimulation::VoieBarree(int32 Voie) const
{
	if (Barrages.Num() == 0)
	{
		return false;
	}
	const FHotPointCircVoie& V = Reseau->Voie(Voie);
	for (const FVector4& Z : Barrages)
	{
		const FVector C(Z.X, Z.Y, Z.Z);
		for (const FVector& P : V.Points)
		{
			if (FVector::Dist2D(P, C) < Z.W + V.Largeur * 0.5f && FMath::Abs(P.Z - C.Z) < 500.f)
			{
				return true;
			}
		}
	}
	return false;
}

int32 FHotPointCirculationSimulation::ChoisirSuite(FHotPointCircAgent& Agent, int32 Voie) const
{
	const FHotPointCircVoie& V = Reseau->Voie(Voie);
	if (V.Suivantes.Num() == 0)
	{
		return INDEX_NONE;
	}
	if (V.Suivantes.Num() == 1)
	{
		return V.Suivantes[0];
	}
	// tout droit 0,5 ; à droite 0,25 ; à gauche 0,25 (normalisé sur les choix présents) ; jamais vers une voie sans suite si autre chose
	float Total = 0.f;
	TArray<float, TInlineAllocator<8>> Poids;
	for (int32 S : V.Suivantes)
	{
		const FHotPointCircVoie& N = Reseau->Voie(S);
		float P = N.Virage == 0 ? Params.PoidsToutDroit : Params.PoidsTourner;
		const int32 Apres = N.bRaccord && N.Suivantes.Num() > 0 ? N.Suivantes[0] : S;
		if (Reseau->Voie(Apres).Suivantes.Num() == 0)
		{
			P *= 0.01f;
		}
		// une rue barrée par la police (ruban d'une scène de crime) : on passe ailleurs si on peut
		if (VoieBarree(S) || VoieBarree(Apres))
		{
			P *= 0.01f;
		}
		Poids.Add(P);
		Total += P;
	}
	float Tirage = Agent.Hasard.FRand() * Total;
	for (int32 K = 0; K < Poids.Num(); ++K)
	{
		Tirage -= Poids[K];
		if (Tirage <= 0.f)
		{
			return V.Suivantes[K];
		}
	}
	return V.Suivantes.Last();
}

void FHotPointCirculationSimulation::PrevoirRoute(FHotPointCircAgent& Agent, float Distance) const
{
	float Couvert = Reseau->Voie(Agent.Voie).Longueur - Agent.S;
	int32 Derniere = Agent.Voie;
	for (int32 R : Agent.Route)
	{
		Couvert += Reseau->Voie(R).Longueur;
		Derniere = R;
	}
	while (Couvert < Distance && Agent.Route.Num() < 12)
	{
		const int32 Suite = ChoisirSuite(Agent, Derniere);
		if (Suite == INDEX_NONE)
		{
			break;
		}
		Agent.Route.Add(Suite);
		Couvert += Reseau->Voie(Suite).Longueur;
		Derniere = Suite;
	}
}

bool FHotPointCirculationSimulation::EssayerReserver(int32 Index, int32 Raccord, float DistanceFin, double Temps)
{
	FHotPointCircAgent& G = Agents[Index];
	if (G.Reservation == Raccord)
	{
		return true;
	}
	const FHotPointCircVoie& R = Reseau->Voie(Raccord);
	bRefusConflit = true;
	// une voiture arrêtée à la ligne attend depuis plus longtemps un raccord en conflit : elle passe d'abord (sinon, dans un grand
	// carrefour, le flot continu d'en face réserve sans fin et celle qui tourne attend des minutes)
	for (int32 K : R.Conflits)
	{
		const TPair<int32, float>* W = AttentesAvant.Find(K);
		if (W && W->Key != Index && W->Value > 4.f && W->Value > G.TempsArret)
		{
			++G.NbRefusPriorite;
			G.DernierBloqueur = W->Key;
			G.Refus[G.NbRefus++ % 8] = { static_cast<float>(Temps), 1, W->Key, Agents[W->Key].Voie, Agents[W->Key].Reservation, K };
			return false;
		}
	}
	for (int32 K : R.Conflits)
	{
		const TArray<int32>* O = OccupationRaccords.Find(K);
		if (O)
		{
			for (int32 J : *O)
			{
				if (J != Index)
				{
					++G.NbRefusConflit;
					G.DernierBloqueur = J;
					G.Refus[G.NbRefus++ % 8] = { static_cast<float>(Temps), 2, J, Agents[J].Voie, Agents[J].Reservation, K };
					return false;
				}
			}
		}
	}
	// place à la sortie : on n'entre pas dans un carrefour sans pouvoir en sortir, en comptant les voitures déjà engagées dans ce raccord
	bRefusConflit = false;
	if (R.Suivantes.Num() > 0)
	{
		const int32 VoieSortie = R.Suivantes[0];
		float Libre = Reseau->Voie(VoieSortie).Longueur;
		const TArray<int32>& Sortie = ParVoie[VoieSortie];
		if (Sortie.Num() > 0)
		{
			const FHotPointCircAgent& J = Agents[Sortie[0]];
			Libre = J.S - J.DemiLongueur;
		}
		int32 Engagees = 0;
		if (const TArray<int32>* O = OccupationRaccords.Find(Raccord))
		{
			for (int32 J : *O)
			{
				Engagees += J != Index ? 1 : 0;
			}
		}
		const float Besoin = (Engagees + 1) * (2.f * G.DemiLongueur + Params.EcartMin);
		const FHotPointCircVoie& Sortie2 = Reseau->Voie(VoieSortie);
		for (const FHotPointCircObstacle& O : ObstaclesPas)
		{
			if (O.Agent == Index || O.Vitesse.Size2D() > 300.f)
			{
				continue;
			}
			const float Rayon = FMath::Max(O.DemiLongueur, O.DemiLargeur);
			for (int32 K = 0; K + 1 < Sortie2.Points.Num() && Sortie2.S[K] < Besoin + 500.f; ++K)
			{
				const FVector2D A2(Sortie2.Points[K].X, Sortie2.Points[K].Y), B2(Sortie2.Points[K + 1].X, Sortie2.Points[K + 1].Y);
				const FVector2D AB = B2 - A2;
				const double L2 = AB.SizeSquared();
				const double T = L2 > 1.0 ? FMath::Clamp(FVector2D::DotProduct(FVector2D(O.Lieu.X, O.Lieu.Y) - A2, AB) / L2, 0.0, 1.0) : 0.0;
				if (FVector2D::Distance(A2 + AB * T, FVector2D(O.Lieu.X, O.Lieu.Y)) < Sortie2.Largeur * 0.5f + Rayon)
				{
					Libre = FMath::Min(Libre, static_cast<float>(FMath::Lerp(Sortie2.S[K], Sortie2.S[K + 1], static_cast<float>(T))) - Rayon);
					break;
				}
			}
		}
		// une voie de sortie plus courte qu'une voiture (rare : les grappes les absorbent) : seulement vide
		if (Libre < FMath::Min(Besoin, Reseau->Voie(VoieSortie).Longueur) || (Engagees > 0 && Reseau->Voie(VoieSortie).Longueur < Besoin))
		{
			++G.NbRefusSortie;
			G.Refus[G.NbRefus++ % 8] = { static_cast<float>(Temps), 3, INDEX_NONE, INDEX_NONE, INDEX_NONE, Raccord };
			return false;
		}
	}
	if (G.Reservation != INDEX_NONE)
	{
		Liberer(Index);
	}
	OccupationRaccords.FindOrAdd(Raccord).AddUnique(Index);
	G.Reservation = Raccord;
	G.AgeReservation = 0.f;
	return true;
}

float FHotPointCirculationSimulation::IDM(float V, float V0, float Ecart, float VMeneur, float Suivi) const
{
	const float Amax = Params.Acceleration;
	float Libre;
	if (V0 < 5.f)
	{
		Libre = V > 5.f ? -4.f : 0.f;
	}
	else
	{
		Libre = 1.f - FMath::Pow(FMath::Max(V, 0.f) / V0, Params.Exposant);
	}
	float Interaction = 0.f;
	if (Ecart < HotPointCircSimCalc::Loin)
	{
		const float SEtoile = Params.EcartMin + FMath::Max(0.f, V * Suivi + V * (V - VMeneur) / (2.f * FMath::Sqrt(Amax * Params.FreinageConfort)));
		const float SReel = FMath::Max(Ecart, 1.f);
		Interaction = FMath::Square(SEtoile / SReel);
	}
	return Amax * (Libre - Interaction);
}

void FHotPointCirculationSimulation::ChangerDeVoie(FHotPointCircAgent& Agent, int32 NouvelleVoie, bool bVersGauche)
{
	const FHotPointCircVoie& Avant = Reseau->Voie(Agent.Voie);
	const FHotPointCircVoie& Apres = Reseau->Voie(NouvelleVoie);
	const int32 Index = static_cast<int32>(&Agent - Agents.GetData());
	Liberer(Index);
	Agent.S = Avant.Longueur > 1.f ? Agent.S * Apres.Longueur / Avant.Longueur : Agent.S;
	// la voiture reste où elle est : son écart au milieu de la nouvelle voie, puis elle glisse vers ce milieu
	Agent.Decalage += bVersGauche ? Avant.Largeur : -Avant.Largeur;
	Agent.Voie = NouvelleVoie;
	Agent.Route.Reset();
}

void FHotPointCirculationSimulation::Avancer(float Dt, double Temps, TConstArrayView<FHotPointCircObstacle> Obstacles, TConstArrayView<FVector> Tirs)
{
	if (!Reseau || Dt <= 0.f)
	{
		return;
	}
	Dt = FMath::Min(Dt, 0.1f);
	RemplirParVoie();
	Swap(Attentes, AttentesAvant);
	Attentes.Reset();
	ObstaclesPas.Reset();
	ObstaclesPas.Append(Obstacles.GetData(), Obstacles.Num());
	for (int32 I = 0; I < Agents.Num(); ++I)
	{
		const FHotPointCircAgent& G = Agents[I];
		if (!G.bActif || G.Etat != EHotPointCircEtat::Roule)
		{
			continue;
		}
		// hors de sa voie (dépassement par la voie d'en face, changement de voie, rangement) ou engagée dans un carrefour (les raccords
		// qui partent de la même voie se recouvrent au début : celle qui suit ne la voit pas par les voies) : les autres la voient comme
		// un obstacle, à sa vraie place (SUMO : véhicule « fantôme » sur les voies qu'il touche pendant une manoeuvre)
		const bool bHorsVoie = FMath::Abs(G.Decalage) >= Reseau->Voie(G.Voie).Largeur * 0.5f - G.DemiLargeur;
		if (!bHorsVoie && !Reseau->Voie(G.Voie).bRaccord)
		{
			continue;
		}
		FHotPointCircObstacle O;
		FVector Dir;
		Pose(G, O.Lieu, Dir);
		O.Avant = Dir;
		O.Vitesse = Dir * G.V;
		O.DemiLongueur = G.DemiLongueur;
		O.DemiLargeur = G.DemiLargeur;
		O.Agent = I;
		ObstaclesPas.Add(O);
	}
	for (const FVector& Tir : Tirs)
	{
		for (FHotPointCircAgent& G : Agents)
		{
			if (!G.bActif || G.Etat != EHotPointCircEtat::Roule)
			{
				continue;
			}
			FVector Lieu, Dir;
			Pose(G, Lieu, Dir);
			if (FVector::Dist(Lieu, Tir) < Params.PaniqueRayon)
			{
				const bool bDebut = G.Panique <= 0.f;
				G.Panique = Params.PaniqueDuree;
				if (bDebut && G.ReposKlaxon <= 0.f)
				{
					++G.Klaxons;
					G.ReposKlaxon = Params.KlaxonRepos;
				}
			}
		}
	}
	for (int32 I = 0; I < Agents.Num(); ++I)
	{
		FHotPointCircAgent& G = Agents[I];
		if (!G.bActif)
		{
			continue;
		}
		G.ReposKlaxon = FMath::Max(0.f, G.ReposKlaxon - Dt);
		G.Detresse = FMath::Max(0.f, G.Detresse - Dt);
		G.Retenue = FMath::Max(0.f, G.Retenue - Dt);
		if (G.Etat == EHotPointCircEtat::Roule)
		{
			ConduireUn(I, Dt, Temps, ObstaclesPas);
		}
	}
}

void FHotPointCirculationSimulation::ConduireUn(int32 Index, float Dt, double Temps, TConstArrayView<FHotPointCircObstacle> Obstacles)
{
	using namespace HotPointCircSimCalc;
	FHotPointCircAgent& G = Agents[Index];
	const FHotPointCirculationReseau& R = *Reseau;

	G.Panique = FMath::Max(0.f, G.Panique - Dt);
	G.Rangement = FMath::Max(0.f, G.Rangement - Dt);
	G.Contournement = FMath::Max(0.f, G.Contournement - Dt);
	if (G.Reservation != INDEX_NONE && G.Reservation != G.Voie)
	{
		G.AgeReservation += Dt;
		if (G.AgeReservation > Params.DelaiReservation)
		{
			Liberer(Index);
		}
	}
	if (G.Rangement <= 0.f)
	{
		G.bForcerPassage = false;
	}

	const bool bPanique = G.Panique > 0.f;
	const float B = Params.FreinageConfort;
	const float BMax = FMath::Max(B, Params.PartUrgence * G.Adherence * HotPointCircSimCalc::Gravite);
	const float ALat = FMath::Max(50.f, Params.PartVirage * G.Adherence * HotPointCircSimCalc::Gravite);
	const float Suivi = Params.TempsSuivi * (bPanique ? Params.PaniqueFacteurSuivi : 1.f);
	const float FacteurPanique = bPanique ? Params.PaniqueFacteurVitesse : 1.f;
	float V0 = R.Voie(G.Voie).VitesseMax * G.FacteurVitesse * FacteurPanique;
	const float Regard = FMath::Max(5000.f, G.V * Suivi + G.V * G.V / (2.f * B) + 3000.f);
	PrevoirRoute(G, Regard + G.DemiLongueur);

	float Ecart = Loin, VMeneur = 0.f;
	bool bMeneurJoueur = false, bObstacleArrete = false;
	EHotPointCircRaison Raison = EHotPointCircRaison::Aucune;
	auto Meneur = [&](float E, float Vm, EHotPointCircRaison Pourquoi, bool bJoueur, bool bArrete = false)
	{
		if (E < Ecart)
		{
			Ecart = E;
			VMeneur = Vm;
			Raison = Pourquoi;
			bMeneurJoueur = bJoueur;
			bObstacleArrete = bArrete;
		}
	};

	// ---- le chemin prévu : voies, contraintes de vitesse, voitures devant, lignes d'arrêt
	struct FMorceau { int32 Voie; float Base; float SDebut; };
	TArray<FMorceau, TInlineAllocator<12>> Chemin;
	float V0Eff = V0;
	float FreinVirage = 0.f; // décélération qu'il faut pour arriver à la vitesse du virage le plus contraignant [cm/s²]
	bool bVirage = false;
	float Base = -G.S;
	for (int32 K = 0; K <= G.Route.Num(); ++K)
	{
		const int32 L = K == 0 ? G.Voie : G.Route[K - 1];
		const FHotPointCircVoie& VL = R.Voie(L);
		const float SDebut = K == 0 ? G.S : 0.f;
		Chemin.Add({ L, Base, SDebut });
		if (K > 0)
		{
			const float VLim = VL.VitesseMax * G.FacteurVitesse * FacteurPanique;
			V0Eff = FMath::Min(V0Eff, FMath::Sqrt(VLim * VLim + 2.f * B * FMath::Max(0.f, Base - G.DemiLongueur)));
		}
		// virages : vitesse permise par le rayon, freinage confortable pour y arriver
		for (int32 P = 0; P < VL.Points.Num(); ++P)
		{
			if (VL.S[P] < SDebut)
			{
				continue;
			}
			const float Dist = Base + VL.S[P];
			if (Dist > Regard)
			{
				break;
			}
			if (VL.Rayon[P] < 1.e7f)
			{
				const float VC = FMath::Sqrt(ALat * VL.Rayon[P]);
				const float DistEff = FMath::Max(0.f, Dist - G.DemiLongueur);
				const float Permis = FMath::Sqrt(VC * VC + 2.f * B * DistEff);
				if (Permis < V0Eff)
				{
					V0Eff = Permis;
					bVirage = true;
				}
				if (G.V > VC)
				{
					FreinVirage = FMath::Max(FreinVirage, (G.V * G.V - VC * VC) / (2.f * FMath::Max(DistEff, 50.f)));
				}
			}
		}
		// la voiture de la circulation la plus proche devant, sur cette voie
		bool bTrouve = false;
		for (int32 J : ParVoie[L])
		{
			if (J == Index)
			{
				continue;
			}
			const FHotPointCircAgent& A = Agents[J];
			if (K == 0 && (A.S < G.S || (A.S == G.S && J < Index)))
			{
				continue;
			}
			float EcartMeneur = Base + A.S - A.DemiLongueur - G.DemiLongueur;
			if (K > 0)
			{
				// meneur sur une voie plus loin : dans un virage serré (raccord de 139°, rayon ~6 m) l'écart le long du chemin surestime la
				// place ; on prend aussi l'écart en ligne droite entre les deux voitures (chevauchement de l'essai du 13/11)
				FVector LA, DA, LG, DG;
				R.Position(A.Voie, A.S, A.Decalage, LA, DA);
				R.Position(G.Voie, G.S, G.Decalage, LG, DG);
				EcartMeneur = FMath::Min(EcartMeneur, static_cast<float>(FVector::Dist2D(LA, LG)) - A.DemiLongueur - G.DemiLongueur);
			}
			Meneur(EcartMeneur, A.V, EHotPointCircRaison::Voiture, false);
			bTrouve = true;
			break;
		}
		if (bTrouve)
		{
			break;
		}
		const float DistFin = Base + VL.Longueur;
		// fin de la voie : ligne d'arrêt du carrefour (feu, réservation) ou bout du réseau
		if (K < G.Route.Num())
		{
			const int32 Suite = G.Route[K];
			const FHotPointCircVoie& VS = R.Voie(Suite);
			if (VS.bRaccord)
			{
				// feu : au rouge, on s'arrête si on le peut encore (freinage fort) ; à l'orange, si on le peut sans freiner fort ;
				// sinon on passe (engagé). Puis la réservation du raccord (conflits, place à la sortie).
				bool bOuvert = true;
				EHotPointCircRaison Pourquoi = EHotPointCircRaison::Carrefour;
				const EHotPointCircFeu Feu = R.Feu(L, Temps, Params.FeuVert, Params.FeuJaune, Params.FeuDegagement);
				const bool bIgnoreFeu = bPanique || G.bForcerPassage;
				const float ArretConfort = G.V * G.V / (2.f * B);
				const float ArretFort = G.V * G.V / (2.f * 0.8f * BMax);
				const float AvantLigne = DistFin - G.DemiLongueur - VL.ReculLigne;
				if (!bIgnoreFeu && Feu == EHotPointCircFeu::Rouge && (AvantLigne > ArretFort || (G.V < 300.f && AvantLigne > 0.f)))
				{
					bOuvert = false;
					Pourquoi = EHotPointCircRaison::Feu;
				}
				else if (!bIgnoreFeu && Feu == EHotPointCircFeu::Jaune && AvantLigne > ArretConfort)
				{
					bOuvert = false;
					Pourquoi = EHotPointCircRaison::Feu;
				}
				else if (G.Reservation != Suite && DistFin <= ArretConfort + G.V * Params.TempsReaction + 1500.f + G.DemiLongueur)
				{
					bOuvert = EssayerReserver(Index, Suite, DistFin, Temps);
					// arrêtée à la ligne, refusée pour un conflit : elle se fait connaître (priorité au pas suivant)
					if (!bOuvert && bRefusConflit && G.V < 100.f && AvantLigne < 500.f)
					{
						TPair<int32, float>& W = Attentes.FindOrAdd(Suite, TPair<int32, float>(Index, -1.f));
						if (G.TempsArret > W.Value)
						{
							W = TPair<int32, float>(Index, G.TempsArret);
						}
					}
				}
				if (!bOuvert)
				{
					if (G.Reservation == Suite)
					{
						Liberer(Index);
					}
					Meneur(AvantLigne - 50.f, 0.f, Pourquoi, false);
					break;
				}
			}
		}
		else if (VL.Suivantes.Num() == 0)
		{
			Meneur(DistFin - G.DemiLongueur - 50.f, 0.f, EHotPointCircRaison::FinDeVoie, false);
			break;
		}
		Base += VL.Longueur;
		if (Base > Regard)
		{
			break;
		}
	}

	// ---- obstacles : voitures et personnages des joueurs, épaves, voitures de la circulation en physique
	FVector Ici, MonSens;
	Pose(G, Ici, MonSens);
	const FVector MaDroite(-MonSens.Y, MonSens.X, 0.f);
	bool bUrgence = false, bJoueurDerriere = false;
	bool bRetourOccupe = false;
	for (const FHotPointCircObstacle& O : Obstacles)
	{
		if (O.Agent == Index)
		{
			continue;
		}
		const FVector Rel = O.Lieu - Ici;
		const float Dist2D = FVector(Rel.X, Rel.Y, 0.f).Size();
		if (Dist2D > Regard + 2000.f || FMath::Abs(Rel.Z) > (O.bPieton ? 250.f : 500.f))
		{
			continue;
		}
		const float DevantSimple = FVector::DotProduct(Rel, MonSens);
		const float CoteSimple = FVector::DotProduct(Rel, MaDroite);
		if (G.Contournement > 0.f)
		{
			// En dépassement, sonder aussi le couloir de retour avant les rejets des objets derrière ou sur le côté.
			// La somme des demi-dimensions couvre l'obstacle même s'il est de travers.
			const float Encombrement = O.DemiLongueur + O.DemiLargeur;
			const float TempsRetour = FMath::Abs(G.Decalage) / VitesseLaterale;
			const float AvanceRelative = (G.V - FVector::DotProduct(O.Vitesse, MonSens)) * TempsRetour;
			const float Marge = G.DemiLongueur + Encombrement + Params.EcartMin;
			const float CoteRetour = G.Decalage + CoteSimple;
			if (CoteRetour >= G.Decalage - G.DemiLargeur - Encombrement
				&& CoteRetour <= Params.UrgenceDecalage + G.DemiLargeur + Encombrement
				&& DevantSimple >= FMath::Min(0.f, AvanceRelative) - Marge
				&& DevantSimple <= FMath::Max(0.f, AvanceRelative) + Marge)
			{
				bRetourOccupe = true;
			}
		}
		// derrière : une voiture d'urgence qui arrive, un joueur bloqué
		if (DevantSimple < 0.f && FMath::Abs(CoteSimple) < 700.f)
		{
			if (O.bUrgence && -DevantSimple < Params.UrgenceDistance && FVector::DotProduct(O.Vitesse, MonSens) > -100.f)
			{
				bUrgence = true;
			}
			if (O.bVoitureJoueur && -DevantSimple < G.DemiLongueur + O.DemiLongueur + Params.FileJoueur && O.Vitesse.Size2D() < 300.f)
			{
				bJoueurDerriere = true;
			}
			continue;
		}
		if (O.bUrgence && DevantSimple > 0.f && DevantSimple < Params.UrgenceDistance && FVector::DotProduct(O.Vitesse, MonSens) < -300.f
			&& FMath::Abs(CoteSimple) < 700.f)
		{
			bUrgence = true; // elle vient en face : on se range aussi
		}
		// devant : projeté sur le chemin prévu
		// le point du chemin le plus proche de l'obstacle, à la vraie distance : un obstacle dans le prolongement d'un segment droit
		// n'est pas sur ce segment (l'écart perpendiculaire seul le ramenait sur le premier segment : arrêt à 70 m de l'obstacle)
		float MeilleurLat = Loin, Long = 0.f, MeilleureDist = Loin;
		FVector Tangente = MonSens;
		for (int32 KM = 0; KM < Chemin.Num(); ++KM)
		{
			const FMorceau& M = Chemin[KM];
			const FHotPointCircVoie& VL = R.Voie(M.Voie);
			for (int32 P = 0; P + 1 < VL.Points.Num(); ++P)
			{
				if (VL.S[P + 1] < M.SDebut)
				{
					continue;
				}
				const FVector& A = VL.Points[P];
				const FVector& Bp = VL.Points[P + 1];
				const FVector2D AB(Bp.X - A.X, Bp.Y - A.Y);
				const float L2 = AB.SizeSquared();
				if (L2 < 1.f)
				{
					continue;
				}
				const float T = FMath::Clamp(FVector2D::DotProduct(FVector2D(O.Lieu.X - A.X, O.Lieu.Y - A.Y), AB) / L2, 0.f, 1.f);
				const FVector2D Q(A.X + AB.X * T, A.Y + AB.Y * T);
				const FVector2D Seg = AB / FMath::Sqrt(L2);
				const FVector2D OQ = FVector2D(O.Lieu.X, O.Lieu.Y) - Q;
				const float Dist = OQ.Size();
				if (Dist < MeilleureDist)
				{
					MeilleureDist = Dist;
					MeilleurLat = FVector2D::DotProduct(OQ, FVector2D(-Seg.Y, Seg.X));
					// au-delà du dernier point du chemin prévu : la distance qui reste dans le sens de la marche
					const bool bAuDela = KM == Chemin.Num() - 1 && P + 2 == VL.Points.Num() && T >= 1.f;
					Long = M.Base + FMath::Lerp(VL.S[P], VL.S[P + 1], T) + (bAuDela ? FMath::Max(0.f, static_cast<float>(FVector2D::DotProduct(OQ, Seg))) : 0.f);
					Tangente = FVector(Seg.X, Seg.Y, 0.f);
				}
			}
		}
		if (MeilleureDist >= Loin || Long <= 0.f)
		{
			continue;
		}
		const float C = FMath::Abs(FVector::DotProduct(O.Avant.GetSafeNormal2D(), Tangente));
		const float Sn = FMath::Sqrt(FMath::Max(0.f, 1.f - C * C));
		const float EtendueLong = C * O.DemiLongueur + Sn * O.DemiLargeur;
		const float EtendueLat = Sn * O.DemiLongueur + C * O.DemiLargeur;
		const float EcartO = Long - G.DemiLongueur - EtendueLong;
		const float Largeur = G.DemiLargeur + EtendueLat + 40.f;
		const float Lateral = MeilleurLat - G.Decalage;
		if (FMath::Abs(Lateral) > Largeur)
		{
			// Anticiper un piéton qui va traverser devant le capot. Ne pas s’arrêter
			// pour un passant longeant le trottoir, déjà sorti ou sur un pont.
			if (!O.bPieton || EcartO <= 0.f || G.V < 100.f) { continue; }
			const float Transversal = FVector::DotProduct(O.Vitesse, FVector(-Tangente.Y, Tangente.X, 0.0));
			const float Fermeture = G.V - FVector::DotProduct(O.Vitesse, Tangente);
			if (Fermeture <= 0.f || Lateral * Transversal >= 0.f || FMath::Abs(Transversal) < 35.f) { continue; }
			const float Delai = EcartO / Fermeture;
			if (Delai > 1.8f || FMath::Abs(Lateral + Transversal * Delai) > Largeur) { continue; }
		}
		const float VO = FVector::DotProduct(O.Vitesse, Tangente);
		// une voiture de la circulation (hors de sa voie, ou dans un carrefour) est une voiture : on la suit, on ne la contourne pas
		const bool bAgent = O.Agent != INDEX_NONE;
		// celle d'un carrefour qui vient en face (deux tourne-à-gauche qui se croisent) : la réservation règle les vrais conflits ;
		// la prendre pour un obstacle les arrêterait toutes les deux, nez à nez
		if (bAgent && Agents.IsValidIndex(O.Agent) && R.Voie(Agents[O.Agent].Voie).bRaccord && VO < -100.f)
		{
			continue;
		}
		// celle dont la route passe par ma voie arrive derrière moi (virage serré de 139° qui la ramène à côté de moi) : c'est elle qui me
		// suit ; la prendre pour un obstacle devant nous bloquerait toutes les deux (carrefour 3, essai du 13/11)
		if (bAgent && Agents.IsValidIndex(O.Agent) && Agents[O.Agent].Route.Contains(G.Voie))
		{
			continue;
		}
		Meneur(FMath::Max(EcartO, 1.f), VO, bAgent ? EHotPointCircRaison::Voiture : EHotPointCircRaison::Obstacle, O.bVoitureJoueur,
			!bAgent && O.Vitesse.Size2D() < 50.f && EcartO < 1500.f);
	}

	// ---- réactions
	const FHotPointCircVoie& Ma = R.Voie(G.Voie);
	if (bUrgence)
	{
		G.Rangement = FMath::Max(G.Rangement, Params.UrgenceReprise);
		// La sirène peut écourter un dépassement, sans rabattre la voiture sur l'obstacle.
		if (!bRetourOccupe)
		{
			G.Contournement = 0.f;
		}
	}
	G.TempsJoueurDerriere = (bJoueurDerriere && G.V < 50.f && Ecart < 1500.f) ? G.TempsJoueurDerriere + Dt : 0.f;
	if (G.TempsJoueurDerriere > Params.BloqueAttente)
	{
		G.Rangement = FMath::Max(G.Rangement, 3.f);
		G.bForcerPassage = true;
	}
	const int32 VoieAvantRangement = G.Voie;
	float Cible = 0.f;
	if (G.Rangement > 0.f)
	{
		// se ranger à droite : la voie de droite si elle est libre, sinon le bord de sa voie
		if (G.Contournement <= 0.f && !Ma.bRaccord && Ma.VoisineDroite != INDEX_NONE && FMath::Abs(G.Decalage) < 30.f
			&& PlaceLibre(Ma.VoisineDroite, G.S * R.Voie(Ma.VoisineDroite).Longueur / FMath::Max(Ma.Longueur, 1.f), 2.f * G.DemiLongueur + 500.f))
		{
			ChangerDeVoie(G, Ma.VoisineDroite, false);
		}
		else
		{
			// sur la voie de droite : jusqu'à l'accotement (Params.UrgenceDecalage) ; ailleurs, dans sa voie
			Cible = R.Voie(G.Voie).VoisineDroite == INDEX_NONE ? Params.UrgenceDecalage
				: FMath::Min(Params.UrgenceDecalage, R.Voie(G.Voie).Largeur * 0.5f - G.DemiLargeur - 10.f);
		}
		if (bUrgence)
		{
			V0Eff = FMath::Min(V0Eff, Params.UrgenceVitesse);
		}
	}
	// Une seule manœuvre par pas. Attendre la fin du rangement avant de doubler.
	// Un joueur bloqué peut encore demander le passage hors urgence.
	const bool bPeutContourner = G.Voie == VoieAvantRangement && !bUrgence && (G.Rangement <= 0.f || G.bForcerPassage);
	if (bPeutContourner && bObstacleArrete && Raison == EHotPointCircRaison::Obstacle)
	{
		G.TempsObstacle += Dt;
	}
	else
	{
		G.TempsObstacle = 0.f;
	}
	if (G.TempsObstacle > Params.ContournementAttente && !Ma.bRaccord)
	{
		G.TempsObstacle = 0.f;
		const float SGauche = Ma.VoisineGauche != INDEX_NONE ? G.S * R.Voie(Ma.VoisineGauche).Longueur / FMath::Max(Ma.Longueur, 1.f) : 0.f;
		const float SDroite = Ma.VoisineDroite != INDEX_NONE ? G.S * R.Voie(Ma.VoisineDroite).Longueur / FMath::Max(Ma.Longueur, 1.f) : 0.f;
		if (Ma.VoisineGauche != INDEX_NONE && PlaceLibre(Ma.VoisineGauche, SGauche, 2.f * G.DemiLongueur + 500.f))
		{
			ChangerDeVoie(G, Ma.VoisineGauche, true);
		}
		else if (Ma.VoisineDroite != INDEX_NONE && PlaceLibre(Ma.VoisineDroite, SDroite, 2.f * G.DemiLongueur + 500.f))
		{
			ChangerDeVoie(G, Ma.VoisineDroite, false);
		}
		else if (Ma.EnFace != INDEX_NONE && Ma.VoisineGauche == INDEX_NONE)
		{
			// voie la plus à gauche (route à une voie, ou voie de gauche bloquée) : passer par la voie d'en face si personne n'y vient sur 40 m
			const FHotPointCircVoie& Face = R.Voie(Ma.EnFace);
			const float SFace = Face.Longueur - G.S * Face.Longueur / FMath::Max(Ma.Longueur, 1.f);
			bool bLibre = true;
			for (int32 J : ParVoie[Ma.EnFace])
			{
				const float D = SFace - Agents[J].S;
				if (D > -1000.f && D < Params.ContournementLibre)
				{
					bLibre = false;
					break;
				}
			}
			if (bLibre)
			{
				G.Contournement = Params.ContournementDuree; // le temps de repartir et de dépasser l'obstacle (~30 m)
			}
		}
	}
	if (G.Contournement > 0.f && R.Voie(G.Voie).EnFace != INDEX_NONE)
	{
		// pendant le dépassement : une voiture arrive en face à moins de 25 m : on rentre dans sa voie
		const FHotPointCircVoie& VoieIci = R.Voie(G.Voie);
		const FHotPointCircVoie& Face = R.Voie(VoieIci.EnFace);
		const float SFace = Face.Longueur - G.S * Face.Longueur / FMath::Max(VoieIci.Longueur, 1.f);
		for (int32 J : ParVoie[VoieIci.EnFace])
		{
			const float D = SFace - Agents[J].S;
			if (D > -200.f && D < 2500.f)
			{
				G.Contournement = 0.f;
				break;
			}
		}
	}
	if (G.Contournement > 0.f)
	{
		Cible = -R.Voie(G.Voie).Largeur;
	}
	G.DecalageCible = Cible;

	// ---- vitesse (IDM) et avance le long des voies
	float AccIDM = IDM(G.V, V0Eff, Ecart, VMeneur, Suivi);
	if (FreinVirage > 0.5f * B)
	{
		AccIDM = FMath::Min(AccIDM, -FreinVirage);
	}
	if (G.Retenue > 0.f)
	{
		AccIDM = -BMax;
	}
	const float Acc = FMath::Clamp(AccIDM, -BMax, Params.Acceleration);
	const float NV = FMath::Max(0.f, G.V + Acc * Dt);
	float Avance = 0.5f * (G.V + NV) * Dt;
	if (Ecart < Loin)
	{
		Avance = FMath::Min(Avance, FMath::Max(0.f, Ecart - 10.f));
	}
	G.A = (NV - G.V) / Dt;
	G.V = (Avance <= 0.f && Ecart < 30.f) ? FMath::Min(NV, FMath::Max(0.f, VMeneur)) : NV;
	G.S += Avance;
	while (G.S > R.Voie(G.Voie).Longueur)
	{
		if (G.Route.Num() == 0)
		{
			G.S = R.Voie(G.Voie).Longueur;
			G.V = 0.f;
			break;
		}
		const int32 Avant = G.Voie;
		G.S -= R.Voie(Avant).Longueur;
		G.Voie = G.Route[0];
		G.Route.RemoveAt(0);
		if (R.Voie(Avant).bRaccord)
		{
			if (TArray<int32>* O = OccupationRaccords.Find(Avant))
			{
				O->Remove(Index);
			}
			if (G.Reservation == Avant)
			{
				G.Reservation = INDEX_NONE;
			}
		}
		if (R.Voie(G.Voie).bRaccord)
		{
			OccupationRaccords.FindOrAdd(G.Voie).AddUnique(Index);
			G.Reservation = G.Voie;
			G.AgeReservation = 0.f;
		}
	}
	// une réservation qui n'est plus sur sa route (itinéraire changé : rangement, contournement, nouveau choix) est rendue ; sinon elle
	// reste dans l'occupation et bloque le carrefour pour toujours (agent 76 tenu au carrefour 6 depuis le carrefour 47, essai du 13/11)
	if (G.Reservation != INDEX_NONE && G.Reservation != G.Voie && !G.Route.Contains(G.Reservation))
	{
		if (TArray<int32>* O = OccupationRaccords.Find(G.Reservation))
		{
			O->Remove(Index);
		}
		G.Reservation = INDEX_NONE;
	}
	G.Decalage = FMath::FInterpConstantTo(G.Decalage, G.DecalageCible, Dt, VitesseLaterale);

	// ---- ce qui se voit et s'entend
	G.Raison = (bVirage && Raison == EHotPointCircRaison::Aucune) ? EHotPointCircRaison::Virage : Raison;
	if (G.Rangement > 0.f && bUrgence)
	{
		G.Raison = EHotPointCircRaison::Urgence;
	}
	G.Ecart = Ecart;
	G.VVisee = V0Eff;
	G.bFrein = Acc < -80.f || (G.V < 30.f && Ecart < 1500.f);
	G.TempsArret = G.V < 30.f ? G.TempsArret + Dt : 0.f;
	G.Clignotant = 0;
	{
		float D = R.Voie(G.Voie).Longueur - G.S;
		for (int32 Rt : G.Route)
		{
			if (D > 4000.f)
			{
				break;
			}
			const FHotPointCircVoie& VR = R.Voie(Rt);
			if (VR.bRaccord && VR.Virage != 0)
			{
				G.Clignotant = static_cast<int8>(VR.Virage);
				break;
			}
			D += VR.Longueur;
		}
		if (R.Voie(G.Voie).bRaccord && R.Voie(G.Voie).Virage != 0)
		{
			G.Clignotant = static_cast<int8>(R.Voie(G.Voie).Virage);
		}
		if (FMath::Abs(G.DecalageCible - G.Decalage) > 40.f)
		{
			G.Clignotant = G.DecalageCible > G.Decalage ? 1 : -1;
		}
	}
	// klaxon : un joueur la bloque depuis un moment, ou lui fait faire un freinage brusque
	const bool bBloqueeParJoueur = bMeneurJoueur && Raison == EHotPointCircRaison::Obstacle && G.TempsObstacle > Params.KlaxonAttente;
	const bool bCoupee = bMeneurJoueur && Acc < -0.5f * BMax;
	if ((bBloqueeParJoueur || bCoupee) && G.ReposKlaxon <= 0.f)
	{
		++G.Klaxons;
		G.ReposKlaxon = Params.KlaxonRepos;
	}
}
