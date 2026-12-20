# Mo's Custom SoH v0.5.0 Beta.1 — Windows Extraction Fix

**Recommended Windows x64 download · Prerelease**

[Download Windows ZIP](https://github.com/bearnrina/Mos-Custom-SoH/releases/download/v0.5.0-beta.1/Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip) · [SHA256SUMS.txt](https://github.com/bearnrina/Mos-Custom-SoH/releases/download/v0.5.0-beta.1/SHA256SUMS.txt) · [Beta.1 release notes](https://github.com/bearnrina/Mos-Custom-SoH/releases/tag/v0.5.0-beta.1)

Beta.1 restores the extraction files missing from the original Beta ZIP. If you saw **Extractor assets not found**, extract the full Beta.1 ZIP to a new writable folder. Launch soh.exe, choose Yes and select your own supported ROM. Existing compatible archives still work. Mixed requires both Original and Master Quest.

The game still displays **v0.5.0 Beta — Local Shuffle Edition**. The executable and gameplay are unchanged. [Installation instructions](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/INSTALL.md) · [Matching tagged source](https://github.com/bearnrina/Mos-Custom-SoH/tree/v0.5.0-beta.1) · [Build and packaging instructions](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/BUILD.md)

The other files on main are historical.

Mo's Custom Ship of Harkinian is an independent fan customization of [Ship of Harkinian](https://www.shipofharkinian.com/), based on [Shipwright](https://github.com/HarbourMasters/Shipwright) 9.2.3 and later contributions. It adds ways to change the adventure while keeping the familiar game and its native modes. Harbour Masters does not issue this build.

Explore the expanded fishing and fish trading options, including the Hylian Loach Hunt. Owl Flyaway Rupee starts enabled.

## Choose your game

Play Normal, Master Quest, Randomizer, or Boss Rush. You can open a supported legacy Local Dungeon file. Alternatively, create a Shuffle Mode file. In Shuffle Mode, choose the options you want before generating the seed.

- Local Item Shuffle redistributes eligible rewards. Local Enemy Shuffle selects regional encounters with compatibility checks and authored fallbacks.
- Local World Shuffle changes supported connections. Skulltula Shuffle changes when eligible encounters appear.
- Pick Original, Master Quest or a Mixed dungeon layout when your game data supports it.
- Enable Gregforce Quest for an optional adventure with its own progression. You can also select Bank Hylia and Custom Shop Items.
- Review the seed before accepting it. Settings and assignments stay with the file. A rating is guidance, not a guarantee that every player can complete a seed.

Mo’s Features brings together gameplay, controls, interface and difficulty options. Automatic Shuffle protection applies while a Shuffle save is active. The old Seed Spoiler Protection option has been removed.

## Start playing

Extract the entire Windows x64 ZIP from [Releases](https://github.com/bearnrina/Mos-Custom-SoH/releases) into a fresh writable folder. Keep assets, soh.exe and soh.o2r together. Launch soh.exe to generate game archives from your own supported ROMs, or supply your compatible oot.o2r and/or oot-mq.o2r. Mixed needs both. No ROM or extracted game archive is included. See [Installation and upgrades](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/INSTALL.md).

Run soh.exe and configure controls. Escape opens the menu with default bindings. Back up the whole installation before upgrading. Supported older saves retain their own rules. Do not edit a rejected save or overwrite your only copy. Optional texture and audio packs are separate. Test a clean setup before enabling them.

## Plan your file

Start with [Features](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/FEATURES.md) for preset differences, shop requirements, wallet limits and quest options. For a familiar pace with fewer interruptions, try Mo's OG+. Nostalgia+ keeps story scenes. Vanilla+ starts with three hearts. Custom Settings can reset audio and cosmetics, so back up your preferences first.

Follow [Upgrade](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/UPGRADE.md) before moving saves. See [Troubleshooting](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/TROUBLESHOOTING.md) for startup, input and performance help.

Read [the changelog](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/CHANGELOG.md), [release notes](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/RELEASE-NOTES.md), [known issues](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/KNOWN-ISSUES.md) and [credits and licenses](https://github.com/bearnrina/Mos-Custom-SoH/blob/v0.5.0-beta.1/CREDITS.md). This project includes separately licensed components. No blanket license is asserted for game content or third-party mods.

Report problems in [GitHub Issues](https://github.com/bearnrina/Mos-Custom-SoH/issues). Include version, mode, layout, enabled options, reproduction steps and expected versus actual results. Remove personal paths, accounts and spoilers. Never upload game data, credentials or private saves.

Developers can follow BUILD.md in the matching source tag to compile the Windows x64 release.

### Mandatory Windows release qualification

For every public release, run the tagged build-support/Package.py procedure and verify the finished ZIP against the reviewed extraction inventory in build-support/extractor-files.json. Require assets/config.yml and every supported version folder. Check every definition’s SHA-256, safe unique paths, exact membership and ZIP integrity. Exclude ROMs, generated game archives, private resources and personal data.

Before publication, extract that ZIP into a new writable folder with no game archives, saves, settings or mods. Launch soh.exe without arguments. Use the native generation prompt and file chooser with a supported, locally owned ROM. Generate both Original and Master Quest archives, verify integrity, restart and confirm recognition and active gameplay for both layouts. Record the results. Block release if any step fails. Repeat from a fresh signed-out download after publication. Existing-archive startup alone cannot qualify a release.
