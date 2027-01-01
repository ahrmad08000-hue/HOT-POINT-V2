// DA8 : voir HotPointTrainTables.h.

#include "Train/HotPointTrainTables.h"

#include "Algo/BinarySearch.h"
#include "HotPoint.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void FHotPointVoie::Finir(bool bInFermee)
{
	bFermee = bInFermee;
	Cumul.Reset(Points.Num());
	double S = 0.0;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		S += I > 0 ? FVector::Dist(Points[I - 1], Points[I]) : 0.0;
		Cumul.Add(S);
	}
	Longueur = S + (bFermee && Points.Num() > 1 ? FVector::Dist(Points.Last(), Points[0]) : 0.0);
}

double FHotPointVoie::Ramener(double S) const
{
	if (Longueur <= 0.0)
	{
		return 0.0;
	}
	if (!bFermee)
	{
		return FMath::Clamp(S, 0.0, Longueur);
	}
	S = FMath::Fmod(S, Longueur);
	return S < 0.0 ? S + Longueur : S;
}

int32 FHotPointVoie::Indice(double S) const
{
	return FMath::Clamp(Algo::UpperBound(Cumul, S) - 1, 0, Points.Num() - 1);
}

void FHotPointVoie::A(double S, FVector& Position, FVector& Direction) const
{
	if (Points.Num() < 2)
	{
		Position = FVector::ZeroVector;
		Direction = FVector::ForwardVector;
		return;
	}
	S = Ramener(S);
	int32 I = Indice(S);
	if (!bFermee)
	{
		I = FMath::Min(I, Points.Num() - 2);
	}
	const int32 J = (I + 1) % Points.Num();
	const FVector Trait = Points[J] - Points[I];
	const double L = Trait.Size();
	Direction = L > 0.0 ? Trait / L : FVector::ForwardVector;
	Position = Points[I] + Direction * FMath::Clamp(S - Cumul[I], 0.0, L);
}

bool FHotPointVoie::DansTunnel(double S) const
{
	return Points.Num() > 0 && Tunnel.IsValidIndex(Indice(Ramener(S))) && Tunnel[Indice(Ramener(S))];
}

double FHotPointHoraire::Duree(double D, double V, double A)
{
	D = FMath::Abs(D);
	return D >= V * V / A ? D / V + V / A : 2.0 * FMath::Sqrt(D / A);
}

void FHotPointHoraire::Avancer(double D, double V, double A, double T, double& Parcouru, double& Allure)
{
	const double Total = Duree(D, V, A);
	D = FMath::Abs(D);
	T = FMath::Clamp(T, 0.0, Total);
	const double Pointe = D >= V * V / A ? V : FMath::Sqrt(D * A);
	const double Lancer = Pointe / A;
	if (T < Lancer)
	{
		Parcouru = 0.5 * A * T * T;
		Allure = A * T;
	}
	else if (T > Total - Lancer)
	{
		const double Fin = Total - T;
		Parcouru = D - 0.5 * A * Fin * Fin;
		Allure = A * Fin;
	}
	else
	{
		Parcouru = 0.5 * A * Lancer * Lancer + Pointe * (T - Lancer);
		Allure = Pointe;
	}
}

FHotPointHoraire FHotPointHoraire::Construire(const FHotPointVoie& Voie, const TArray<double>& Arrets, double V, double A, double DureeArret)
{
	FHotPointHoraire H;
	H.Arret = DureeArret;
	H.Vitesse = FMath::Max(V, 1.0);
	H.Acceleration = FMath::Max(A, 1.0);
	const int32 N = Arrets.Num();
	if (N < 2)
	{
		return H;
	}
	auto Ajouter = [&](int32 De, int32 Vers, double Distance)
	{
		FTrajet T;
		T.Depart = Arrets[De];
		T.Distance = Distance;
		T.Duree = Duree(Distance, H.Vitesse, H.Acceleration);
		T.ArretDepart = De;
		T.ArretArrivee = Vers;
		H.Trajets.Add(T);
		H.Cycle += H.Arret + T.Duree;
	};
	if (Voie.bFermee)
	{
		for (int32 I = 0; I < N; ++I)
		{
			const int32 J = (I + 1) % N;
			Ajouter(I, J, J > I ? Arrets[J] - Arrets[I] : Arrets[J] + Voie.Longueur - Arrets[I]);
		}
	}
	else
	{
		// la navette : aller jusqu'au bout puis revenir, sans se retourner
		for (int32 I = 0; I + 1 < N; ++I)
		{
			Ajouter(I, I + 1, Arrets[I + 1] - Arrets[I]);
		}
		for (int32 I = N - 1; I > 0; --I)
		{
			Ajouter(I, I - 1, Arrets[I - 1] - Arrets[I]);
		}
	}
	return H;
}

FHotPointEtatTrain FHotPointHoraire::A(double T) const
{
	FHotPointEtatTrain E;
	if (Trajets.IsEmpty() || Cycle <= 0.0)
	{
		return E;
	}
	T = FMath::Fmod(T, Cycle);
	if (T < 0.0)
	{
		T += Cycle;
	}
	for (const FTrajet& Trajet : Trajets)
	{
		if (T < Arret)
		{
			E.S = Trajet.Depart;
			E.Arret = Trajet.ArretDepart;
			E.Prochain = Trajet.ArretDepart;
			E.Depuis = T;
			E.Reste = Arret - T;
			return E;
		}
		T -= Arret;
		if (T < Trajet.Duree)
		{
			double Parcouru = 0.0, Allure = 0.0;
			Avancer(Trajet.Distance, Vitesse, Acceleration, T, Parcouru, Allure);
			const double Sens = Trajet.Distance < 0.0 ? -1.0 : 1.0;
			E.S = Trajet.Depart + Sens * Parcouru;
			E.Vitesse = Sens * Allure;
			E.Prochain = Trajet.ArretArrivee;
			E.Depuis = T;
			E.Reste = Trajet.Duree - T;
			return E;
		}
		T -= Trajet.Duree;
	}
	E.S = Trajets[0].Depart;
	E.Arret = Trajets[0].ArretDepart;
	return E;
}

namespace
{
	/** Un tableau CSV sans guillemets : la tête, puis une ligne par tableau de cases. */
	bool HotPointTrainTableau(const FString& Chemin, TArray<FString>& Tete, TArray<TArray<FString>>& Lignes)
	{
		TArray<FString> Brut;
		if (!FFileHelper::LoadFileToStringArray(Brut, *Chemin) || Brut.Num() < 2)
		{
			UE_LOG(LogHotPoint, Error, TEXT("Train : tableau absent ou vide : %s"), *Chemin);
			return false;
		}
		Brut[0].TrimStartAndEnd().ParseIntoArray(Tete, TEXT(","), false);
		for (int32 I = 1; I < Brut.Num(); ++I)
		{
			TArray<FString> Cases;
			Brut[I].TrimStartAndEnd().ParseIntoArray(Cases, TEXT(","), false);
			if (Cases.Num() == Tete.Num())
			{
				Lignes.Add(MoveTemp(Cases));
			}
		}
		return true;
	}
}

bool FHotPointReseauFerre::Lire(const FString& Dossier)
{
	const FString D = Dossier.IsEmpty() ? FPaths::ProjectDir() / TEXT("Data/VilleNeuve") : Dossier;
	Voies.Reset();
	Arrets.Reset();
	Rames.Reset();
	TArray<FString> Tete;
	TArray<TArray<FString>> Lignes;
	auto Col = [&Tete](const TCHAR* Nom) { return Tete.IndexOfByKey(FString(Nom)); };

	if (!HotPointTrainTableau(D / TEXT("Train_Voie.csv"), Tete, Lignes))
	{
		return false;
	}
	{
		const int32 L = Col(TEXT("ligne")), X = Col(TEXT("x_m")), Y = Col(TEXT("y_m")), Z = Col(TEXT("z_m")), G = Col(TEXT("genre"));
		if (L == INDEX_NONE || X == INDEX_NONE || Y == INDEX_NONE || Z == INDEX_NONE || G == INDEX_NONE)
		{
			return false;
		}
		for (const TArray<FString>& C : Lignes)
		{
			FHotPointVoie& V = Voies.FindOrAdd(FName(*C[L]));
			V.Points.Add(FVector(FCString::Atod(*C[X]), FCString::Atod(*C[Y]), FCString::Atod(*C[Z])) * 100.0);
			V.Tunnel.Add(C[G] == TEXT("TUNNEL"));
		}
		for (TPair<FName, FHotPointVoie>& P : Voies)
		{
			P.Value.Finir(P.Key == TEXT("BOUCLE"));
		}
	}

	Tete.Reset();
	Lignes.Reset();
	if (!HotPointTrainTableau(D / TEXT("Train_Gares.csv"), Tete, Lignes))
	{
		return false;
	}
	{
		const int32 N = Col(TEXT("Name")), L = Col(TEXT("ligne")), S = Col(TEXT("s_m"));
		if (N == INDEX_NONE || L == INDEX_NONE || S == INDEX_NONE)
		{
			return false;
		}
		for (const TArray<FString>& C : Lignes)
		{
			Arrets.FindOrAdd(FName(*C[L])).Emplace(FName(*C[N]), FCString::Atod(*C[S]) * 100.0);
		}
		for (TPair<FName, TArray<TPair<FName, double>>>& P : Arrets)
		{
			P.Value.Sort([](const TPair<FName, double>& A, const TPair<FName, double>& B) { return A.Value < B.Value; });
		}
	}

	Tete.Reset();
	Lignes.Reset();
	if (!HotPointTrainTableau(D / TEXT("Train_Rames.csv"), Tete, Lignes))
	{
		return false;
	}
	{
		const int32 N = Col(TEXT("Name")), L = Col(TEXT("ligne")), V = Col(TEXT("voitures")), K = Col(TEXT("vitesse_kmh")),
			A = Col(TEXT("acceleration_ms2")), S = Col(TEXT("arret_s")), Dc = Col(TEXT("decalage"));
		if (N == INDEX_NONE || L == INDEX_NONE || V == INDEX_NONE || K == INDEX_NONE || A == INDEX_NONE || S == INDEX_NONE || Dc == INDEX_NONE)
		{
			return false;
		}
		for (const TArray<FString>& C : Lignes)
		{
			FHotPointRame R;
			R.Nom = FName(*C[N]);
			R.Ligne = FName(*C[L]);
			TArray<FString> Types;
			C[V].ParseIntoArray(Types, TEXT("|"), true);
			for (const FString& T : Types)
			{
				R.Voitures.Add(FName(*T));
			}
			R.Vitesse = FCString::Atod(*C[K]) / 3.6 * 100.0;
			R.Acceleration = FCString::Atod(*C[A]) * 100.0;
			R.Arret = FCString::Atod(*C[S]);
			R.Decalage = FCString::Atod(*C[Dc]);
			Rames.Add(MoveTemp(R));
		}
	}
	return Voies.Num() > 0 && Rames.Num() > 0;
}

const FHotPointRame* FHotPointReseauFerre::Rame(FName Nom) const
{
	return Rames.FindByPredicate([Nom](const FHotPointRame& R) { return R.Nom == Nom; });
}

FHotPointHoraire FHotPointReseauFerre::Horaire(const FHotPointRame& R) const
{
	const FHotPointVoie* V = Voies.Find(R.Ligne);
	TArray<double> S;
	if (const TArray<TPair<FName, double>>* A = Arrets.Find(R.Ligne))
	{
		for (const TPair<FName, double>& P : *A)
		{
			S.Add(P.Value);
		}
	}
	return V ? FHotPointHoraire::Construire(*V, S, R.Vitesse, R.Acceleration, R.Arret) : FHotPointHoraire();
}
