$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw "vswhere.exe not found. Install Visual Studio 2022 with Desktop development with C++ (x86)."
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw "Visual Studio with MSVC x86 tools not found."
}

$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars32.bat"
$root = $PSScriptRoot
$outDir = Join-Path $root "build\x86-release"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$batPath = Join-Path $outDir "run_msvc.bat"
$bat = @"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /LD /MT /O2 /EHs /std:c++20 /utf-8 /DWIN32 /D_WINDOWS /D_USRDLL /D_CRT_SECURE_NO_WARNINGS /D_SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING /I"$root\src" "$root\src\pch.cpp" "$root\src\src\DateTime.cpp" "$root\src\src\Tests.cpp" "$root\src\dllmain.cpp" /Fo"$outDir\\" /Fe"$outDir\UtilityFunctions.dll" /link /DEF:"$root\src\UtilityFunctions.def" /OPT:REF /OPT:ICF kernel32.lib user32.lib shell32.lib
if errorlevel 1 exit /b %errorlevel%
cl /nologo /MT /O2 /EHsc /std:c++17 /utf-8 /D_CRT_SECURE_NO_WARNINGS "$root\tests\test_dll.cpp" /Fo"$outDir\\" /Fe"$outDir\test_dll.exe"
if errorlevel 1 exit /b %errorlevel%
"@
[System.IO.File]::WriteAllText($batPath, $bat, (New-Object System.Text.ASCIIEncoding))

& cmd.exe /c "`"$batPath`""
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& "$outDir\test_dll.exe" "$outDir\UtilityFunctions.dll"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

python -X utf8 "$root\tests\verify_pe.py" "$outDir\UtilityFunctions.dll"
exit $LASTEXITCODE
