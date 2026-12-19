# Undercover HD Content Support

![HDContentSupport v1.2.4.6 Final](https://img.shields.io/badge/HDContentSupport-v1.2.4.6%20Final-2ea44f) ![HD Package Installer v1.2.2 Latest](https://img.shields.io/badge/HD%20Package%20Installer-v1.2.2%20Latest-2ea44f) ![NFS Undercover v1.0.0.1 Compatible](https://img.shields.io/badge/NFS%20Undercover-v1.0.0.1%20Compatible-0078d4)

Native HD texture compatibility for **Need for Speed: Undercover (PC)**. Inspired by AeroWidescreen's [NFS HD Content Support](https://github.com/AeroWidescreen/NFSHDContentSupport) methodology, implemented independently for Undercover's engine.

The ASI enables compatible high-resolution interface textures while preserving original logical dimensions and native texture loading. It does not upscale textures itself, replace the graphics pipeline or require a specific artwork package.

## Official Downloads

[![Download HD Content Support](https://img.shields.io/badge/Nexus%20Mods-Download%20HD%20Content%20Support-DA8E35?style=for-the-badge)](https://www.nexusmods.com/needforspeedundercover/mods/12)

[![Download HD Package Installer](https://img.shields.io/badge/GitHub-Download%20HD%20Package%20Installer-24292E?style=for-the-badge&logo=github)](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package/releases/latest)

The compiled ASI is distributed exclusively through Nexus Mods. Version 1.2.4.6 is the final (EOL) source release. It requires no separate HDCS configuration file and creates no runtime log files.

The optional HD User Interface Package Binary Installer is distributed through GitHub Releases.

This repository contains the public framework source code under GPLv3.

## Features

- FEng logical font and interface dimension corrections.
- Native APT object UV normalization using original-game logical texture metadata.
- Standalone archive precedence for the three explicitly supported native packages.
- Correct logical radar geometry for HD car and helicopter icons on the validated executable profile.
- Guarded native NFS_PP expansion from 569 MiB to 768 MiB before allocator initialization on the validated LAA profile, resolving the reproduced full-HD Xbox prompt career-loading crash.
- Original textures remain usable; no mandatory HD artwork or external texture loader.
- Native Direct3D texture creation, payload upload and allocator construction remain in the game engine. The pool configuration change is process-local; no on-disk executable modification is needed.

## Compatibility

The implementation targets exact, verified Undercover executable profiles. Version 1.2.4.6 adds a validated 10,589,456-byte LAA executable profile (MD5 `7D7B0ECE1FE0F52D4622282C412B6761`), on which the radar fix, GPU observation hooks and NFS_PP expansion are enabled. The previously recognized profiles retain their earlier patch policy.

The full HD Xbox prompts were verified in career gameplay with `ImproveGamepadSupport=1` in FusionFix, including the 768 MiB live allocator. The final ASI-only build was also tested. Supported texture changes must obey the native resource format and framework scaling policy. Universal compatibility with arbitrary executable patches or texture packages is not claimed. A 60 FPS cap is recommended for the native pursuit radar's red/blue flashing appearance.

See [Compatibility.md](docs/Compatibility.md) for executable profiles, texture constraints and the memory configuration used in package testing.

## Installation

1. Install a supported copy of Need for Speed: Undercover and a compatible ASI loader (the validated setup uses FusionFix).
2. Close the game, back up the old HDCS ASI, then extract the Nexus Mods download and copy its `scripts/` directory into the game directory.
3. Remove any obsolete HDCS INI and log files left by earlier versions. Settings are embedded in the ASI; no additional HDCS files are needed. Do not remove FusionFix or other mods' configuration files.
4. Optionally install the separate [HD User Interface Package](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package).

To remove the framework, close the game and remove only `scripts/UndercoverHDContentSupport.asi`. Restore any HD archives separately if they require its compatibility corrections.

## Configuration and build

- [Configuration reference](docs/Configuration.md)
- [Build instructions](docs/Build.md)
- [Compatibility reference](docs/Compatibility.md)

The source targets C++23, MSVC v145 and Release Win32. The Visual Studio project creates only `Release/UndercoverHDContentSupport.asi`. Build settings are embedded in `src/Settings.h`; the project does not create an INI or runtime log. See [the final changelog](CHANGELOG.md).

## Visual comparison

See the [Vanilla vs HD Package comparisons](https://github.com/Gxbbykko/Undercover-HD-User-Interface-Package#vanilla-vs-hd-package) for the optional artwork package.

## Scope

The framework has been tested with original textures and the project's HD UI package. Community texture authors are responsible for adapting and validating their individual packages; their compatibility is not a release prerequisite for this project. Version 1.2.4.6 is the final planned runtime release and marks the end of active development; existing source remains available under GPLv3.

## Credits and license

- Gxbbykko — Undercover-specific reverse engineering and implementation.
- AeroWidescreen — original HD Content Support methodology.
- ThirteenAG and FusionFix contributors — game fixes and compatibility research.
- Electronic Arts / EA Black Box — original game.

Project-owned source and documentation are licensed under the [GNU General Public License, version 3](LICENSE), version 3 only. Third-party material retains its applicable license and ownership. This is an unofficial fan modification, not affiliated with Electronic Arts.
