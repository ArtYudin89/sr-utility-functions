#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

static const char* kExpectedExports[] = {
    "AdjustRuinsGoodsPricesToStorage",
    "AdvancedAdjustmentSet",
    "CustomArtCostCalc",
    "CustomArtSizeCalc",
    "DistCoords",
    "FloatToString",
    "GetObjectGenerationSeed",
    "GetObjectSeed",
    "GetParFromString",
    "GetParFromTxt",
    "GetPlanetOrbitProbe",
    "GetPlayerPlanetBattleStat",
    "GetPlayerQuestTarget",
    "GetScriptNoKlingMarksFromStar",
    "GetSectorAdjacentToDicea",
    "GetShipPath",
    "GetShipScriptName",
    "GetShipSystemKills",
    "GetStarEventTurn",
    "GetStringFromClipboard",
    "HoleStatus",
    "HullExtraSettings",
    "IdToHole",
    "IsShiftCtrlPressed",
    "OpenExternalLink",
    "ParsCountFromString",
    "PlanetItemsHiddency",
    "PlanetTextQuestId",
    "PortionInDiapason",
    "Power",
    "RndFloat",
    "RndObject",
    "RoundTo",
    "SendStringToClipboard",
    "SetParFromString",
    "SetParFromTxt",
    "SetPlanetOrbitProbe",
    "SetPlanetTextQuestId",
    "SetPlayerPlanetBattleStat",
    "SetPlayerQuestTarget",
    "SetRangersCapital",
    "SetShipExpByType",
    "SetShipPath",
    "SetShipSystemKills",
    "ShipExchangeToShip",
    "ShipJoinToScript",
    "ShipNearbyShips",
    "ShipPrevStar",
    "ShipSubrace",
    "ShipVisibility",
    "TrimNumbers",
    "UtilityFunctionsLibInit",
};

static uint32_t float_to_game(float f)
{
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

static float game_to_float(uint32_t u)
{
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "Usage: test_dll.exe <path-to-UtilityFunctions.dll>\n");
        return 2;
    }

    HMODULE h = LoadLibraryW(argv[1]);
    if (!h)
    {
        std::fprintf(stderr, "LoadLibraryW failed: err=%lu\n", GetLastError());
        return 1;
    }

    int failures = 0;
    constexpr size_t kCount = sizeof(kExpectedExports) / sizeof(kExpectedExports[0]);
    for (size_t i = 0; i < kCount; ++i)
    {
        if (!GetProcAddress(h, kExpectedExports[i]))
        {
            std::fprintf(stderr, "MISSING EXPORT: %s\n", kExpectedExports[i]);
            ++failures;
        }
    }
    if (failures > 0)
    {
        FreeLibrary(h);
        return 1;
    }
    std::printf("[OK] All %zu expected exports resolved via GetProcAddress.\n", kCount);

    // Smoke-test pure math & string exports (safe without live TGalaxy)
    using FnPower = uint32_t(__cdecl*)(uint32_t, uint32_t);
    using FnRoundTo = uint32_t(__cdecl*)(uint32_t, uint32_t, int);
    using FnDistCoords = int(__cdecl*)(int, int, int, int);
    using FnFloatToString = const wchar_t*(__cdecl*)(uint32_t, int);
    using FnParsCount = int(__cdecl*)(wchar_t*, wchar_t*);
    using FnGetPar = const wchar_t*(__cdecl*)(wchar_t*, wchar_t*, int, int);

    auto pPower = (FnPower)GetProcAddress(h, "Power");
    auto pRoundTo = (FnRoundTo)GetProcAddress(h, "RoundTo");
    auto pDistCoords = (FnDistCoords)GetProcAddress(h, "DistCoords");
    auto pFloatToString = (FnFloatToString)GetProcAddress(h, "FloatToString");
    auto pParsCount = (FnParsCount)GetProcAddress(h, "ParsCountFromString");
    auto pGetPar = (FnGetPar)GetProcAddress(h, "GetParFromString");

    float pw = game_to_float(pPower(float_to_game(2.0f), float_to_game(3.0f)));
    if (std::fabs(pw - 8.0f) > 1e-4f)
    {
        std::fprintf(stderr, "FAIL Power(2,3) = %f\n", pw);
        ++failures;
    }

    int dist = pDistCoords(0, 0, 3, 4);
    if (dist != 5)
    {
        std::fprintf(stderr, "FAIL DistCoords(0,0,3,4) = %d (expected 5)\n", dist);
        ++failures;
    }

    const wchar_t* fstr = pFloatToString(float_to_game(3.14159f), 2);
    if (!fstr || std::wcscmp(fstr, L"3.14") != 0)
    {
        std::fprintf(stderr, "FAIL FloatToString(3.14159, 2) mismatch\n");
        ++failures;
    }

    float rnd = game_to_float(pRoundTo(float_to_game(3.14159f), float_to_game(0.01f), 0));
    if (std::fabs(rnd - 3.14f) > 1e-3f)
    {
        std::fprintf(stderr, "FAIL RoundTo(3.14159, 0.01, 0) = %f\n", rnd);
        ++failures;
    }

    wchar_t sample[] = L"alpha, beta, gamma";
    wchar_t sep[] = L",";
    int cnt = pParsCount(sample, sep);
    if (cnt != 3)
    {
        std::fprintf(stderr, "FAIL ParsCountFromString = %d (expected 3)\n", cnt);
        ++failures;
    }
    const wchar_t* second = pGetPar(sample, sep, 1, 1);
    if (!second || std::wcscmp(second, L"beta") != 0)
    {
        std::fprintf(stderr, "FAIL GetParFromString(1) mismatch\n");
        ++failures;
    }

    FreeLibrary(h);
    if (failures == 0)
    {
        std::printf("[OK] Pure math and string export smoke tests passed.\n");
        return 0;
    }
    return 1;
}
