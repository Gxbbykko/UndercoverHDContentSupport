# Building the framework

## Prerequisites

- Visual Studio with Desktop development with C++ and MSVC v145.
- Windows SDK 10.0 and Win32/x86 build tools.
- Git (for obtaining the source).

Open `UndercoverHDContentSupport.vcxproj`, choose **Release | Win32**, and build.
Alternatively, run:

```powershell
powershell -ExecutionPolicy Bypass -File ".\Build-Release.ps1"
```

Or from a Visual Studio Developer PowerShell:

```powershell
MSBuild .\UndercoverHDContentSupport.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32
```

Expected files in a clean output directory:

```text
Release/
  UndercoverHDContentSupport.asi
```

The project uses C++23 and targets 32-bit Windows. Intermediate and symbol
files are generated in `.build/` and are not tracked. No HDCS INI or log is
created by the build or runtime. The build script refuses unexpected extra
files rather than deleting them.

## Policy tests

From an x86 Visual Studio Developer PowerShell in the repository root:

```powershell
$ErrorActionPreference = 'Stop'
$Compiler = (Get-Command cl.exe -ErrorAction Stop).Source
$TestDir = Join-Path (Get-Location).Path '.build\PolicyTests'
New-Item -ItemType Directory -Force $TestDir | Out-Null
foreach ($Source in Get-ChildItem -LiteralPath 'tests' -Filter '*.cpp' -File) {
    $Name = $Source.BaseName
    $Exe = Join-Path $TestDir "$Name.exe"
    $Obj = Join-Path $TestDir "$Name.obj"
    & $Compiler /nologo /std:c++23 /EHsc /W4 /utf-8 /O2 /I src "/Fo$Obj" "/Fe$Exe" $Source.FullName
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $Name" }
    if (!(Test-Path -LiteralPath $Exe -PathType Leaf)) { throw "Executable missing: $Name" }
    & $Exe
    if ($LASTEXITCODE -ne 0) { throw "Test failed: $Name" }
    Write-Host "$Name : PASS"
}
```

## Validation

- All nine standalone C++23 tests passed, including 265,341 APT policy checks,
  archive policy, the exact executable-profile gates, radar, pool policy,
  GPU/UV telemetry and embedded settings.
- Native range verification confirmed a 768 MiB live NFS_PP pool, all twelve
  guarded patch sites and an unchanged executable hash under the tested profile.
- Full HD Xbox prompts and career gameplay were confirmed with
  `ImproveGamepadSupport=1`; the final ASI-only build was separately tested.

Policy tests validate logic, not runtime hook installation. The tested
configuration is documented in [Compatibility.md](Compatibility.md).
Compiled ASI downloads are hosted exclusively on Nexus Mods.
