# Configuration

Version 1.2.4.6 is a standalone ASI. All previous default HDCS INI settings
are compiled into `src/Settings.h`; there is no external HDCS INI to
install, edit or generate. A source rebuild is required to change these defaults.

| Setting | Default | Purpose |
| --- | --- | --- |
| `Enabled` | `true` | Enable the compatibility framework. |
| `FEngLogicalMetrics` | `true` | Enable FEng logical metrics corrections. |
| `AptObjectUV` | `true` | Enable APT object UV correction using stock logical dimensions. |
| `PreferStandaloneArchive` | `true` | Enable the explicit standalone archive preference policy. |
| `ExpandNfsPool` | `true` | Expand the native NFS_PP pool to 768 MiB before initialization, only on the exact validated LAA profile. |
| `RadarLogicalGeometry` | `true` | Restore stock logical car/helicopter radar geometry on the validated profile. |
| `NativeGpuTrace` | `true` | Retain the validated in-memory native observation hooks on the validated profile. |

Default archive list:

```text
GLOBAL\GLOBALA.BUN
FRONTEND\BOOTFLOWTEXTURES.BUN
LANGUAGES\LANGUAGETEXTURES.BIN
```

Archive preference is not a general-purpose external texture loader. The
framework does not automatically upscale textures. The game constructs the
native pool and textures itself. Startup status is available through debugger
output; no runtime log file is written.

Keep FusionFix's settings separate. For the tested full HD Xbox prompts
configuration, set `ImproveGamepadSupport=1` in FusionFix. Its INI is not
replaced or edited by HDCS.
