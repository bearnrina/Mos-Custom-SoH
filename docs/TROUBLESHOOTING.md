# Troubleshooting

[Home](../README.md) · [Features](FEATURES.md) · [Gallery](SCREENSHOTS.md) · [Install](INSTALLATION.md) · [Release Notes](releases/index.md) · [Announcements](ANNOUNCEMENTS.md) · [Development History](DEVELOPMENT-HISTORY.md)

| Symptom | What to try |
| --- | --- |
| First launch or missing extraction files | The generation prompt is expected without game archives. Use your own supported ROM or existing compatible archives. If assets are missing, extract the entire corrected ZIP again. Keep assets/config.yml and all version subfolders beside soh.exe as described in [Install](INSTALLATION.md). |
| Controller missing or mapped incorrectly | Connect it before starting. Check Windows device detection, then Settings → Controls. Select the intended port and rebind buttons and sticks. Compare with a fresh profile before replacing your backup. |
| Blank screen or graphics error | Update the graphics driver. Test a fresh folder with default window settings and no texture packs. If the menu opens, try a supported alternative graphics backend. |
| Silent or unexpected audio | Check Windows output and volume, in-game volume and audio device. Restart with stock resources. The default Gregforce cue is Enter Zelda. |
| Missing animation or mod conflict | Check pack compatibility and enable one pack at a time after a clean restart. Some optional moves need external animations. |
| Missing file or quest choice | Confirm the Save directory, layout archives and File Select visibility settings. Restore a separate backup copy using [Upgrade](UPGRADING.md). Never regenerate a seed to repair a file. |
| Developer windows close | Shuffle gameplay restricts cheats and related tools automatically. Check outside that save. |
| Long pause or save | Allow the operation to finish. Try a local drive with free space and no mods. Note the delay and whether it repeats. |

Report reproducible problems through [GitHub Issues](https://github.com/bearnrina/Mos-Custom-SoH/issues). Include product and Windows versions, graphics backend, mode, seed and options if relevant, layout, Link’s age, location, mods, steps, expected result and what happened. Include relevant redacted log excerpts if available. Keep credentials, personal paths, game data and private files out of reports.


[Home](../README.md) · [Feature reference](FEATURES.md) · [FAQ](FAQ.md)
