# Compatibility

## Executable profiles

The source's `src/EngineProfile.h` records these recognized executable identities. Recognition also depends on runtime instruction verification; a version number alone is not sufficient.

| Profile | MD5 |
| --- | --- |
| Undercover 1.0.0.1 | `6919A24CBDF13D345128AFCEE812C779` |
| Undercover 1.0.0.1 + Large Address Aware | `76A72D71D1B0BEF68EF2F51BF44A57D9` |
| M02-R4 (LAA + 768 MiB NFS_PP) | `22ECB5DE49D99ABC82FF411AEA5F78E8` |
| Validated 1.2.4.6 title profile (LAA, native 569 MiB) | `7D7B0ECE1FE0F52D4622282C412B6761` |

The first three recognized profiles have an executable size of 10,584,064 bytes. The validated 1.2.4.6 title profile has a size of 10,589,456 bytes. Recognition, exact native signatures and initialization state govern patch eligibility; no executable is bundled.

## Texture policy

- APT normalization uses 2,091 original-game logical texture identities in the supplied registry.
- The APT policy supports uniform power-of-two enlargement up to a 2048-pixel side within its accepted identity and dimension rules.
- FEng font corrections use their own validated policy; the APT limit is not a universal promise for every texture class.
- Native formats, payloads, mipmaps, archive structures and other metadata must remain compatible with the original engine.
- Unrecognized or ambiguous resources are not forcibly normalized.

## Native memory

During full HD package development, frontend transition allocation failures occurred with the original 569 MiB NFS_PP pool. The 1.2.4.6 ASI safely widens the original native configuration token to 768 MiB on the exact validated title profile before pool construction, without modifying the executable on disk. Live range verification confirmed 805,306,368 nominal bytes with all twelve patches installed. Full HD Xbox prompts and career gameplay were confirmed with ImproveGamepadSupport=1. The final ASI-only release build was also confirmed working.

The native expansion, targeted radar geometry fix and GPU observation hooks remain restricted to the exact validated 1.2.4.6 title profile. The three prior recognized published identities retain their previous patch policy. If initialization is already complete or signatures differ, the pool patch refuses to write. This is not a guarantee of compatibility with other executables or arbitrary HD assets.

## Validated configurations and limits

Original artwork + ASI and project HD artwork + ASI were visually validated; Binary backup, installation and restoration were functionally validated. These observations do not constitute exhaustive testing of every game configuration. Community texture packages are the responsibility of their authors. No general world/vehicle overhaul or arbitrary executable compatibility is claimed.
