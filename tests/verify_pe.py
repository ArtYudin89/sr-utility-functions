import os
import struct
import sys

EXPECTED_EXPORTS = sorted([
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
])

FORBIDDEN_HARDCODED_VAS = (0x00401A10, 0x00402F20, 0x00403FA8)
FORBIDDEN_IMPORT_PREFIXES = ("vcruntime", "msvcp", "ucrtbase", "api-ms-win-crt")


def rva_to_off(rva, secs):
    for _, vaddr, vsize, rptr, rsize in secs:
        if vaddr <= rva < vaddr + max(vsize, rsize):
            return rptr + (rva - vaddr)
    return None


def read_cstr(raw, off):
    end = raw.find(b"\x00", off)
    return raw[off:end].decode("ascii", errors="replace")


def verify(path):
    raw = open(path, "rb").read()
    assert raw[:2] == b"MZ", "Not a PE file"
    pe_off = struct.unpack_from("<I", raw, 0x3C)[0]
    assert raw[pe_off:pe_off + 4] == b"PE\x00\x00", "Invalid PE signature"

    machine, n_sec = struct.unpack_from("<HH", raw, pe_off + 4)
    assert machine == 0x014C, f"Expected x86 (0x014C), got {hex(machine)}"

    opt_sz = struct.unpack_from("<H", raw, pe_off + 20)[0]
    opt_off = pe_off + 24
    magic = struct.unpack_from("<H", raw, opt_off)[0]
    assert magic == 0x10B, f"Expected PE32 (0x10B), got {hex(magic)}"

    dd_off = opt_off + 96
    exp_rva, _ = struct.unpack_from("<II", raw, dd_off)
    imp_rva, _ = struct.unpack_from("<II", raw, dd_off + 8)

    secs = []
    sec_off = opt_off + opt_sz
    for _ in range(n_sec):
        name = raw[sec_off:sec_off + 8].rstrip(b"\x00").decode("latin-1")
        vsize, vaddr, rsize, rptr = struct.unpack_from("<IIII", raw, sec_off + 8)
        secs.append((name, vaddr, vsize, rptr, rsize))
        sec_off += 40

    # 1. Verify exact export table
    exp_off = rva_to_off(exp_rva, secs)
    assert exp_off is not None, "Missing export directory"
    n_names = struct.unpack_from("<I", raw, exp_off + 24)[0]
    names_rva = struct.unpack_from("<I", raw, exp_off + 32)[0]
    names_off = rva_to_off(names_rva, secs)
    exports = []
    for i in range(n_names):
        nrva = struct.unpack_from("<I", raw, names_off + i * 4)[0]
        exports.append(read_cstr(raw, rva_to_off(nrva, secs)))
    exports_sorted = sorted(exports)
    assert exports_sorted == EXPECTED_EXPORTS, (
        f"Export mismatch!\nMissing: {set(EXPECTED_EXPORTS) - set(exports_sorted)}\n"
        f"Extra: {set(exports_sorted) - set(EXPECTED_EXPORTS)}"
    )

    # 2. Verify static CRT (no VCRUNTIME/MSVCP/UCRT imports)
    imp_off = rva_to_off(imp_rva, secs)
    imports = []
    while imp_off is not None:
        orig_thunk, ts, fwd, name_rva, first_thunk = struct.unpack_from("<IIIII", raw, imp_off)
        if name_rva == 0:
            break
        dll_name = read_cstr(raw, rva_to_off(name_rva, secs))
        imports.append(dll_name)
        imp_off += 20
    bad_imports = [d for d in imports if d.lower().startswith(FORBIDDEN_IMPORT_PREFIXES)]
    assert not bad_imports, f"Dynamic CRT dependency detected (must link /MT): {bad_imports}"

    # 3. Verify none of the old hardcoded Rangers.exe VAs remain in .text
    text_sec = [s for s in secs if s[0] == ".text"]
    assert text_sec, "No .text section"
    _, _, _, t_rptr, t_rsize = text_sec[0]
    text_bytes = raw[t_rptr:t_rptr + t_rsize]
    for va in FORBIDDEN_HARDCODED_VAS:
        packed = struct.pack("<I", va)
        assert packed not in text_bytes, f"Forbidden hardcoded Rangers.exe VA {hex(va)} found in .text!"

    print(f"[OK] PE verified: x86 PE32, {len(exports)} exports, static CRT (imports={imports}), 0 legacy hardcoded VAs.")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("Usage: verify_pe.py <UtilityFunctions.dll>")
    verify(sys.argv[1])
