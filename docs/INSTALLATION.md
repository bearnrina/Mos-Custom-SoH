# Installation and upgrades · Windows x64

[Home](../README.md) · [Features](FEATURES.md) · [Gallery](SCREENSHOTS.md) · [Install](INSTALLATION.md) · [Release Notes](releases/index.md) · [Announcements](ANNOUNCEMENTS.md) · [Development History](DEVELOPMENT-HISTORY.md)

**[Download Windows x64 ZIP](https://github.com/bearnrina/Mos-Custom-SoH/releases/download/v0.5.0-beta.1/Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip)** · [SHA256SUMS.txt](https://github.com/bearnrina/Mos-Custom-SoH/releases/download/v0.5.0-beta.1/SHA256SUMS.txt) · [Beta.1 release](https://github.com/bearnrina/Mos-Custom-SoH/releases/tag/v0.5.0-beta.1)

**Check the release label.** Both Beta packages have the same ZIP filename. The corrected Beta.1 package displays v0.5.0 Beta — Local Shuffle Edition in game. GitHub’s source archives are for developers.

Use 64-bit Windows with an up-to-date graphics driver and a writable local folder. The native extractor is included. Bring your own supported ROM dump or compatible game archives.

## Start in a new folder

1. Download the Windows x64 binary ZIP and its matching checksum.
2. Compare the ZIP’s SHA-256 with the release checksum. In PowerShell, run `Get-FileHash -Algorithm SHA256 .\Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip` in the download folder.
3. Extract the entire ZIP into a new folder you can write to, outside Temp, OneDrive and protected installation folders. Do not run from inside the ZIP. Keep soh.exe and soh.o2r from the same release.
4. Follow one of the game-data routes below. All game data must come from your own legally obtained compatible copy.

## If you already have compatible archives

Copy your compatible oot.o2r for Original or oot-mq.o2r for Master Quest next to soh.exe. Supply both for Mixed. Keep backups and leave the included assets folder in place. Never rename a ROM or a port archive to imitate a game archive.

## If you need to generate archives

1. Keep the complete assets folder beside soh.exe and soh.o2r. Check for `assets/config.yml` and the version folders. The corrected ZIP includes 20,353 extraction definitions. Leave them in place.
2. Run soh.exe. When asked whether to generate an archive, choose Yes. Select your own supported, uncompressed .z64, .n64 or .v64 file. If the ROMs are already beside soh.exe, you can accept the prompt to process them.
3. Let extraction finish. For a second layout, close the game after the first extraction and drag the other supported ROM onto `soh.exe` in File Explorer. Let that extraction finish too.
4. Check for oot.o2r (Original) or oot-mq.o2r (Master Quest) beside soh.exe. Keep both for Mixed. Restart normally without passing any ROMs. Keep your ROMs and generated archives private.

If a ROM is rejected, check the dump and its format. Unpack compressed files first. Do not rename an unsupported file.

## First launch

1. Run soh.exe and allow startup to finish. If you see **Extractor assets not found**, close the game and extract the entire corrected ZIP into a fresh writable folder. An empty assets folder cannot work.
2. Press Escape to open Settings. Check Controls, map your keyboard or controller and test the sticks. Choose a graphics backend and resolution supported by your display. Check audio output before starting.
3. Under Settings → Presets, review the checked sections and choose Apply for the [preset](PRESETS.md) you want. You can keep the defaults.
4. Select an empty slot. Choose Normal for a standard adventure or Shuffle Mode to choose options and generate a seed. Check the layout, review the result, accept it and finish naming the file. Let saving finish before closing.
5. Reopen the game and check that the file and preferences are still there. Returning players can now follow [Upgrade](UPGRADING.md).

## Optional mods and fanfare

Start once without mods. Close the game before adding compatible packs under mods. For example, put your own Fanfare-Mix.o2r in mods/Audio and restart. The supported Dungeon Appears recording is recognized by its sequence, sound font, sample definitions and both audio channels. A renamed pack with the same resources works. A missing channel, edited recording or unsupported revision leaves Enter Zelda as the summoning fanfare. No extra setting is required. If a mod causes startup trouble, try a fresh copy of the package with only your game archives.


[Startup problems and extraction errors](TROUBLESHOOTING.md)

[Home](../README.md) · [Feature reference](FEATURES.md) · [FAQ](FAQ.md)
