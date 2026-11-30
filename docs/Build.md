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

The project uses C++23, targets 32-bit Windows, and automatically generates the INI from UndercoverHDContentSupport.ini.in after compilation. Intermediate files are generated in `.build/` and are not tracked.

## Policy tests

From a Visual Studio Developer PowerShell, in the repository root, build and run each standalone policy test. These tests do not require the game or install any hooks.

```powershell
New-Item -ItemType Directory -Force .build\PolicyTests | Out-Null
foreach ($Name in @('PolicyTests', 'ArchivePolicyTests', 'AptUvPolicyTests')) {
    & cl.exe /nologo /std:c++latest /EHsc /W4 /utf-8 /O2 "/Fo.build\PolicyTests\$Name.obj" "/Fe.build\PolicyTests\$Name.exe" "tests\$Name.cpp"
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $Name" }
    & ".\.build\PolicyTests\$Name.exe"
    if ($LASTEXITCODE -ne 0) { throw "Test failed: $Name" }
}
```

The standalone APT test exercises every stock registry entry, supported uniform enlargement factors, permitted byte layouts and mipmap chains, and rejects invalid metadata. The tests cover policy logic only, not Windows hook installation or in-game behavior.

All three programs passed offline C++23 compilation and execution against the supplied source snapshot. Independent native MSVC Release Win32 compilation and all three policy tests passed.

## Native validation results

- Visual Studio 18 Community
- MSVC v145 (14.52.37025)
- Windows SDK 10.0.28000.0
- C++23, Release Win32
- Automatic ASI and INI generation: PASS
- PolicyTests: 46 assertions passed
- ArchivePolicyTests: PASS
- AptUvPolicyTests: 265,341 checks passed
- Stock registry coverage: 2,091 entries
- Valid enlargement scenarios: 15,530

Policy tests validate compatibility logic independently
of runtime engine hook execution.

Production ASI and INI downloads are distributed
exclusively through Nexus Mods.
