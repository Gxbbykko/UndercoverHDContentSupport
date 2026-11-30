# Compatibility

## Executable profiles

The source's `src/EngineProfile.h` records these recognized executable identities. Recognition also depends on runtime instruction verification; a version number alone is not sufficient.

| Profile | MD5 |
| --- | --- |
| Undercover 1.0.0.1 | `6919A24CBDF13D345128AFCEE812C779` |
| Undercover 1.0.0.1 + Large Address Aware | `76A72D71D1B0BEF68EF2F51BF44A57D9` |
| M02-R4 (LAA + 768 MiB NFS_PP) | `22ECB5DE49D99ABC82FF411AEA5F78E8` |

The executable size in this source profile is 10,584,064 bytes. The third profile is a development-validated memory configuration, not a bundled executable or a promise of compatibility with arbitrary executable patches.

## Texture policy

- APT normalization uses 2,091 original-game logical texture identities in the supplied registry.
- The APT policy supports uniform power-of-two enlargement up to a 2048-pixel side within its accepted identity and dimension rules.
- FEng font corrections use their own validated policy; the APT limit is not a universal promise for every texture class.
- Native formats, payloads, mipmaps, archive structures and other metadata must remain compatible with the original engine.
- Unrecognized or ambiguous resources are not forcibly normalized.

## Native memory

During full HD package development, frontend transition allocation failures occurred with the original 569 MiB NFS_PP pool. The 768 MiB native pool configuration with Large Address Aware resolved the observed failures in the tested configuration. The supplied ASI recognizes this configuration but does not itself enlarge the pool or change the executable. Final distribution instructions for obtaining a compatible configuration must be settled before the artwork release.

## Validated configurations and limits

Original artwork + ASI and project HD artwork + ASI were visually validated; Binary backup, installation and restoration were functionally validated. These observations do not constitute exhaustive testing of every game configuration. Community texture packages are the responsibility of their authors. No general world/vehicle overhaul or arbitrary executable compatibility is claimed.
