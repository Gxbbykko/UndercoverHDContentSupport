# Configuration

`UndercoverHDContentSupport.ini` is copied into the build output automatically. Place it next to the ASI in the game's `scripts/` directory.

| Section | Setting | Default | Purpose |
| --- | --- | --- | --- |
| General | `Enabled` | `1` | Enable the compatibility framework. |
| Compatibility | `FEngLogicalMetrics` | `1` | Enable FEng logical metrics corrections. |
| Compatibility | `AptObjectUV` | `1` | Enable APT object UV correction using stock logical dimensions. |
| Compatibility | `PreferStandaloneArchive` | `1` | Enable the explicit standalone archive preference policy. |
| Archives | `Standalone` | See below | Semicolon-separated relative archive paths; up to eight explicit paths. |

Default archive list:

```ini
[Archives]
Standalone=GLOBAL\GLOBALA.BUN;FRONTEND\BOOTFLOWTEXTURES.BUN;LANGUAGES\LANGUAGETEXTURES.BIN
```

Keep the default configuration unless you have a specific reason to change it. Archive preference is not a general-purpose external texture loader. The framework does not automatically enlarge textures or allocate additional native memory.
