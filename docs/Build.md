# Building the framework

## Prerequisites

- Visual Studio with Desktop development with C++ and MSVC v145.
- Windows SDK 10.0 and Win32/x86 build tools.
- Git (for obtaining the source).

Open `UndercoverHDContentSupport.vcxproj`, choose **Release | Win32**, and build. Alternatively, from a Visual Studio Developer PowerShell:

```powershell
MSBuild .\UndercoverHDContentSupport.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32
```

Expected files:

```text
Release/
  UndercoverHDContentSupport.asi
  UndercoverHDContentSupport.ini
```

The project uses C++23, targets 32-bit Windows, and automatically generates the INI from `UndercoverHDContentSupport.ini.in` after compilation. Intermediate files are generated in `.build/` and are not tracked.

## Policy tests

From an x86 Visual Studio Developer PowerShell in the repository root:

```powershell
$ErrorActionPreference = 'Stop'
$Compiler = (Get-Command cl.exe -ErrorAction Stop).Source
$TestDir = Join-Path (Get-Location).Path '.build\PolicyTests'
New-Item -ItemType Directory -Force $TestDir | Out-Null
foreach ($Name in @('PolicyTests', 'ArchivePolicyTests', 'AptUvPolicyTests')) {
    $Exe = Join-Path $TestDir "$Name.exe"
    $Obj = Join-Path $TestDir "$Name.obj"
    & $Compiler /nologo /std:c++23 /EHsc /W4 /utf-8 /O2 "/Fo$Obj" "/Fe$Exe" "tests\$Name.cpp"
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $Name" }
    if (!(Test-Path -LiteralPath $Exe -PathType Leaf)) { throw "Executable missing: $Name" }
    & $Exe
    if ($LASTEXITCODE -ne 0) { throw "Test failed: $Name" }
    Write-Host "$Name : PASS"
}
```

## Native validation results

The implementation was independently compiled and tested on Windows before final version metadata was assigned:

- Visual Studio 18 Community, MSVC v145 (14.52.37025), Windows SDK 10.0.28000.0.
- C++23, Release Win32, automatic ASI and INI generation: PASS.
- PolicyTests: 46 compile-time assertions passed.
- ArchivePolicyTests: PASS.
- AptUvPolicyTests: 265,341 checks passed across 2,091 stock registry entries and 15,530 valid enlargement scenarios.

These tests validate policy logic, not runtime hook installation. In-game validation was performed separately with original textures and the official HD UI Package. The final versioned production build requires separate validation before distribution.

Production ASI and INI downloads are distributed exclusively through Nexus Mods.
