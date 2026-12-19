#requires -Version 5.1
[CmdletBinding()]
param()
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') { throw 'Build on Windows with MSVC v145 and the Windows SDK.' }
$project = Join-Path $PSScriptRoot 'UndercoverHDContentSupport.vcxproj'
$release = Join-Path $PSScriptRoot 'Release'
$asi = Join-Path $release 'UndercoverHDContentSupport.asi'

# Never delete user configuration or diagnostic files. Require a clean output folder.
if (Test-Path -LiteralPath $release -PathType Container) {
    $extras = @(Get-ChildItem -LiteralPath $release -Force | Where-Object { $_.Name -cne 'UndercoverHDContentSupport.asi' })
    if ($extras.Count) { throw 'Release contains extra files from an earlier build. Back them up outside Release, then rebuild.' }
}
$command = Get-Command MSBuild.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
$msbuild = if ($command) { $command.Source } else { $null }
if (!$msbuild -and ${env:ProgramFiles(x86)}) {
    $where = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $where) {
        $msbuild = & $where -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
    }
}
if (!$msbuild) { throw 'MSBuild not found. Install the Visual Studio C++ desktop workload with v145 and Windows SDK 10.0.' }
& $msbuild $project /nologo /t:Rebuild /p:Configuration=Release /p:Platform=Win32
if ($LASTEXITCODE -ne 0) { throw 'MSBuild failed. Review the first compiler error.' }
if (!(Test-Path -LiteralPath $asi -PathType Leaf)) { throw 'The expected ASI was not produced.' }
if ([Diagnostics.FileVersionInfo]::GetVersionInfo($asi).FileVersion -ne '1.2.4.6') { throw 'Unexpected output file version.' }
$entries = @(Get-ChildItem -LiteralPath $release -Force)
if ($entries.Count -ne 1 -or $entries[0].Name -cne 'UndercoverHDContentSupport.asi') {
    throw 'Unexpected additional Release output. Inspect the Release folder before distribution.'
}
Write-Host 'Release 1.2.4.6 built. ASI-only output; nothing installed or published.'
Write-Host $asi
Get-FileHash -LiteralPath $asi -Algorithm SHA256 | Format-List
