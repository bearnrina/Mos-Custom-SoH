# Build the Windows release

[Home](../README.md) · [Features](FEATURES.md) · [Gallery](SCREENSHOTS.md) · [Install](INSTALLATION.md) · [Release Notes](releases/index.md) · [Announcements](ANNOUNCEMENTS.md) · [Development History](DEVELOPMENT-HISTORY.md)

Use the [Beta.1 source](https://github.com/bearnrina/Mos-Custom-SoH/tree/v0.5.0-beta.1) and its [build and packaging instructions](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/BUILD.md). The code on main and its source snapshot notes describe an earlier build. Players can [install the Windows ZIP](INSTALLATION.md) without compiling.

## Mandatory Windows release qualification

For every public release, run the tagged build-support/Package.py procedure and verify the finished ZIP against the reviewed extraction inventory in build-support/extractor-files.json. Require assets/config.yml and every supported version folder. Check every definition’s SHA-256, safe unique paths, exact membership and ZIP integrity. Exclude ROMs, generated game archives, private resources and personal data.

Before publication, extract that ZIP into a new writable folder with no game archives, saves, settings or mods. Launch soh.exe without arguments. Use the native generation prompt and file chooser with a supported, locally owned ROM. Generate both Original and Master Quest archives, verify integrity, restart and confirm recognition and active gameplay for both layouts. Record the results. Block release if any step fails. Repeat from a fresh signed-out download after publication. Existing-archive startup alone cannot qualify a release.


[Historical v0.3.0 build page](https://github.com/bearnrina/Mos-Custom-SoH/blob/9a0afc30dd9532a75282d3dcff042a003e8d3974/docs/BUILDING.md) · [Home](../README.md)
