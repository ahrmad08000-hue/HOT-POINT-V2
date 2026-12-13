#include "Player/HotPointClavier.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogHotPointClavier, Log, All);

namespace HotPointClavierPrive
{
	/** Une place du clavier (code de balayage : le même sur tous les claviers de PC) et le nom de la touche QWERTY qui s'y trouve */
	struct FPlace
	{
		uint32 Code;
		const TCHAR* Nom;
	};

	/** Le bloc de la main gauche : ces touches servent par leur place */
	const FPlace BlocGauche[] = {
		{ 0x10, TEXT("Q") }, { 0x11, TEXT("W") }, { 0x12, TEXT("E") },
		{ 0x1E, TEXT("A") }, { 0x1F, TEXT("S") }, { 0x20, TEXT("D") },
		{ 0x2C, TEXT("Z") }, { 0x2D, TEXT("X") }, { 0x2E, TEXT("C") } };

	/** Les autres places du QWERTY américain : pour une lettre du bloc rangée ailleurs (le Z du clavier allemand) */
	const FPlace AutresPlaces[] = {
		{ 0x02, TEXT("One") }, { 0x03, TEXT("Two") }, { 0x04, TEXT("Three") }, { 0x05, TEXT("Four") }, { 0x06, TEXT("Five") },
		{ 0x07, TEXT("Six") }, { 0x08, TEXT("Seven") }, { 0x09, TEXT("Eight") }, { 0x0A, TEXT("Nine") }, { 0x0B, TEXT("Zero") },
		{ 0x0C, TEXT("Hyphen") }, { 0x0D, TEXT("Equals") },
		{ 0x13, TEXT("R") }, { 0x14, TEXT("T") }, { 0x15, TEXT("Y") }, { 0x16, TEXT("U") }, { 0x17, TEXT("I") }, { 0x18, TEXT("O") },
		{ 0x19, TEXT("P") }, { 0x1A, TEXT("LeftBracket") }, { 0x1B, TEXT("RightBracket") },
		{ 0x21, TEXT("F") }, { 0x22, TEXT("G") }, { 0x23, TEXT("H") }, { 0x24, TEXT("J") }, { 0x25, TEXT("K") }, { 0x26, TEXT("L") },
		{ 0x27, TEXT("Semicolon") }, { 0x28, TEXT("Apostrophe") }, { 0x29, TEXT("Tilde") }, { 0x2B, TEXT("Backslash") },
		{ 0x2F, TEXT("V") }, { 0x30, TEXT("B") }, { 0x31, TEXT("N") }, { 0x32, TEXT("M") },
		{ 0x33, TEXT("Comma") }, { 0x34, TEXT("Period") }, { 0x35, TEXT("Slash") } };

	bool DansLeBloc(uint32 Code)
	{
		for (const FPlace& Place : BlocGauche)
		{
			if (Place.Code == Code)
			{
				return true;
			}
		}
		return false;
	}

	const TCHAR* NomQwerty(uint32 Code)
	{
		for (const FPlace& Place : AutresPlaces)
		{
			if (Place.Code == Code)
			{
				return Place.Nom;
			}
		}
		return nullptr;
	}
}

uint64 FHotPointClavier::DispositionActive()
{
#if PLATFORM_WINDOWS
	return static_cast<uint64>(reinterpret_cast<UPTRINT>(::GetKeyboardLayout(0)));
#else
	return 0;
#endif
}

TArray<uint64> FHotPointClavier::DispositionsInstallees()
{
	TArray<uint64> Sortie;
#if PLATFORM_WINDOWS
	HKL Dispositions[64];
	const int32 Nombre = ::GetKeyboardLayoutList(UE_ARRAY_COUNT(Dispositions), Dispositions);
	for (int32 Index = 0; Index < Nombre; ++Index)
	{
		Sortie.Add(static_cast<uint64>(reinterpret_cast<UPTRINT>(Dispositions[Index])));
	}
#endif
	return Sortie;
}

TMap<FKey, FKey> FHotPointClavier::ConstruireTable(uint64 Disposition)
{
	TMap<FKey, FKey> Sortie;
#if PLATFORM_WINDOWS
	using namespace HotPointClavierPrive;
	const HKL Hkl = reinterpret_cast<HKL>(static_cast<UPTRINT>(Disposition));

	// La touche qu'Unreal reçoit pour un code de touche Windows, calculée comme le fait FWindowsApplication
	auto Recue = [Hkl](uint32 CodeWindows)
	{
		const uint32 Caractere = ::MapVirtualKeyExW(CodeWindows, MAPVK_VK_TO_CHAR, Hkl);
		return FInputKeyManager::Get().GetKeyFromCodes(CodeWindows, Caractere);
	};

	// 1. Chaque place du bloc : la touche qui s'y trouve devient la touche QWERTY de cette place
	for (const FPlace& Place : BlocGauche)
	{
		const uint32 CodeWindows = ::MapVirtualKeyExW(Place.Code, MAPVK_VSC_TO_VK, Hkl);
		if (CodeWindows == 0)
		{
			continue;
		}
		const FKey Touche = Recue(CodeWindows);
		const FKey Voulue(Place.Nom);
		if (Touche.IsValid() && Touche != Voulue)
		{
			Sortie.Add(Touche, Voulue);
		}
	}

	// 2. Une lettre du bloc rangée hors du bloc (le Z du clavier allemand) devient la touche QWERTY de sa place : sinon elle
	// ferait la même chose que la touche du bloc qui porte son nom
	for (const FPlace& Place : BlocGauche)
	{
		const uint32 Lettre = static_cast<uint32>(Place.Nom[0]); // le code Windows d'une lettre est sa majuscule
		const uint32 Code = ::MapVirtualKeyExW(Lettre, MAPVK_VK_TO_VSC, Hkl);
		const TCHAR* Nom = (Code != 0 && !DansLeBloc(Code)) ? NomQwerty(Code) : nullptr;
		if (!Nom)
		{
			continue;
		}
		const FKey Touche = Recue(Lettre);
		const FKey Voulue(Nom);
		if (Touche.IsValid() && Touche != Voulue && !Sortie.Contains(Touche))
		{
			Sortie.Add(Touche, Voulue);
		}
	}
#endif
	return Sortie;
}

void FHotPointClavier::Actualiser()
{
	const uint64 Disposition = DispositionImposee != 0 ? DispositionImposee : DispositionActive();
	if (bTablePrete && Disposition == DispositionTable)
	{
		return;
	}
	Table = ConstruireTable(Disposition);
	DispositionTable = Disposition;
	bTablePrete = true;

	FString Liste;
	for (const TPair<FKey, FKey>& Paire : Table)
	{
		Liste += FString::Printf(TEXT(" %s→%s"), *Paire.Key.ToString(), *Paire.Value.ToString());
	}
	UE_LOG(LogHotPointClavier, Log, TEXT("Clavier : disposition %08llx, %d touche(s) ramenée(s) à leur place QWERTY :%s"),
		Disposition, Table.Num(), Liste.IsEmpty() ? TEXT(" aucune") : *Liste);
}

FKey FHotPointClavier::Traduire(const FKey& Recue, EInputEvent Evenement)
{
	if (Evenement == IE_Released)
	{
		FKey Traduite;
		return Enfoncees.RemoveAndCopyValue(Recue, Traduite) ? Traduite : Recue;
	}
	if (Evenement == IE_Repeat)
	{
		const FKey* Traduite = Enfoncees.Find(Recue);
		return Traduite ? *Traduite : Recue;
	}

	Actualiser();
	const FKey* Traduite = Table.Find(Recue);
	if (!Traduite)
	{
		return Recue;
	}
	if (Evenement == IE_Pressed)
	{
		Enfoncees.Add(Recue, *Traduite);
	}
	return *Traduite;
}
