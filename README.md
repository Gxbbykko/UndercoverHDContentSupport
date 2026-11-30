# Undercover HD Content Support

![HDContentSupport v1.2.4 Latest](https://img.shields.io/badge/HDContentSupport-v1.2.4%20Latest-2ea44f) ![HD Package Installer v1.2.2 Latest](https://img.shields.io/badge/HD%20Package%20Installer-v1.2.2%20Latest-2ea44f) ![NFS Undercover v1.0.0.1 Compatible](https://img.shields.io/badge/NFS%20Undercover-v1.0.0.1%20Compatible-0078d4)

Native HD texture compatibility for **Need for Speed: Undercover (PC)**. Inspired by AeroWidescreen's [NFS HD Content Support](https://github.com/AeroWidescreen/NFSHDContentSupport) methodology, implemented independently for Undercover's engine.

The ASI enables compatible high-resolution interface textures while preserving original logical dimensions and native texture loading. It does not upscale textures itself, replace the graphics pipeline or require a specific artwork package.

## Official Downloads

[![Download HD Content Support](https://img.shields.io/badge/Nexus%20Mods-Download%20HD%20Content%20Support-DA8E35?style=for-the-badge)](https://www.nexusmods.com/needforspeedundercover/mods/12)

[![Download HD Package Installer](https://img.shields.io/badge/GitHub-Download%20HD%20Package%20Installer-24292E?style=for-the-badge&logo=github)](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package/releases/latest)

The compiled ASI and INI are distributed exclusively through Nexus Mods.

The optional HD User Interface Package Binary Installer is distributed through GitHub Releases.

This repository contains the public framework source code under GPLv3.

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

The source targets C++23, MSVC v145 and Release Win32. The Visual Studio project automatically creates the ASI and generates the INI from its source template into `Release/`.

## Visual comparison

See the [Vanilla vs HD Package comparisons](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package#vanilla-vs-hd-package) for the optional artwork package.

## Scope

The framework has been tested with original textures and the project's HD UI package. Community texture authors are responsible for adapting and validating their individual packages; their compatibility is not a release prerequisite for this project.

## Credits and license

- Gxbbykko — Undercover-specific reverse engineering and implementation.
- AeroWidescreen — original HD Content Support methodology.
- ThirteenAG and FusionFix contributors — game fixes and compatibility research.
- Electronic Arts / EA Black Box — original game.

Project-owned source and documentation are licensed under the [GNU General Public License, version 3](LICENSE), version 3 only. Third-party material retains its applicable license and ownership. This is an unofficial fan modification, not affiliated with Electronic Arts.
