# Changelog

## 1.2.4.6 — Final / EOL (2026-12-19)

### Fixes

- Correct HD radar car and helicopter sprite geometry using original logical
  dimensions on the validated executable profile. Preserve the native color
  and timing behavior.
- Resolve the reproduced career/gameplay crash with the full HD Xbox prompts
  and FusionFix gamepad support mode 1 by expanding the verified shared native
  NFS_PP configuration from 569 MiB to 768 MiB before initialization.
- Preserve the original executable on disk. Keep exact executable identity,
  allocator timing, native instruction and rollback guards.

### Release cleanup

- All previous default HDCS INI settings are built into the ASI.
- Remove external HDCS INI loading and generation.
- Remove runtime disk log creation while retaining the validated in-memory
  trace hooks and debugger status output.
- Single ASI installation; no extra runtime configuration files.
- Keep C++23, Release Win32 and numeric version 1.2.4.6.
- Normalize C++ source and header endings without altering native hook logic.

### Validation

The exact validated LAA profile initialized NFS_PP at 768 MiB, installed all
twelve guarded patch sites, and entered career gameplay with the full HD Xbox
prompts. The cleaned release build was also confirmed working. All nine
standalone C++23 tests passed.

The three earlier recognized executable profiles retain their previous
patch policy. New pool expansion and radar fixes require the exact validated
profile. Uncapped-FPS pursuit radar color blending is a separate native
timing/display issue; use a 60 FPS cap for the tested appearance.

This is the final planned runtime version and the end of active development.
The project's source remains available under GPLv3.
