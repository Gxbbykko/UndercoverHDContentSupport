# Undercover HD Content Support

Native HD texture compatibility for **Need for Speed: Undercover (PC)**. Inspired by AeroWidescreen's [NFS HD Content Support](https://github.com/AeroWidescreen/NFSHDContentSupport) methodology, implemented independently for Undercover's engine.

The ASI enables compatible high-resolution interface textures while preserving original logical dimensions and native texture loading. It does not upscale textures itself, replace the graphics pipeline or require a specific artwork package.

> Repository preparation in progress. The compiled ASI and INI will be distributed exclusively through Nexus Mods after final validation. This repository contains the public source code.

## Features

- FEng logical font and interface dimension corrections.
- Native APT object UV normalization using original-game logical texture metadata.
- Standalone archive precedence for explicitly configured native packages.
- Original textures remain usable; no mandatory HD artwork or external texture loader.
- Native Direct3D texture creation, payload upload and allocation behavior remain in the game engine.

## Compatibility

The implementation targets verified Undercover 1.0.0.1 executable profiles. Supported texture changes must obey the native resource format and the framework's scaling policy. The framework does not promise universal compatibility with every texture or executable modification.

See [Compatibility.md](docs/Compatibility.md) for executable profiles, texture constraints and the memory configuration used in package testing.

## Installation

1. Install a supported copy of Need for Speed: Undercover and a compatible ASI loader (the validated setup uses FusionFix).
2. Extract the Nexus Mods download package and copy its `scripts/` directory into the game directory, retaining `UndercoverHDContentSupport.asi` and `UndercoverHDContentSupport.ini` together.
3. Leave the default compatibility options enabled unless troubleshooting.
4. Optionally install the separate [HD User Interface Package](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package).

To remove the framework, close the game and remove only its ASI and INI. Restore any HD archives separately if they require its compatibility corrections.

## Configuration and build

- [Configuration reference](docs/Configuration.md)
- [Build instructions](docs/Build.md)
- [Compatibility reference](docs/Compatibility.md)

The source targets C++23, MSVC v145 and Release Win32. The Visual Studio project automatically creates the ASI and copies the INI into `Release/`.

## Scope

The framework has been tested with original textures and the project's HD UI package. Community texture authors are responsible for adapting and validating their individual packages; their compatibility is not a release prerequisite for this project.

## Credits and license

- Gxbbykko — Undercover-specific reverse engineering and implementation.
- AeroWidescreen — original HD Content Support methodology.
- ThirteenAG and FusionFix contributors — game fixes and compatibility research.
- Electronic Arts / EA Black Box — original game.

Project-owned source and documentation are licensed under the [GNU General Public License, version 3](LICENSE), version 3 only. Third-party material retains its applicable license and ownership. This is an unofficial fan modification, not affiliated with Electronic Arts.
