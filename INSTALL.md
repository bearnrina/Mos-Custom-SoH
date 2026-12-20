# Installation and upgrades · Windows x64

Mo's Custom SoH v0.5.0 Beta — Local Shuffle Edition

Use 64-bit Windows with an up-to-date graphics driver and a writable local folder. The native extractor is included. Bring your own supported ROM dump or compatible game archives.

## Start in a new folder

1. Download the Windows x64 binary ZIP and its matching checksum.
2. Compare the ZIP’s SHA-256 with the release checksum. In PowerShell, run `Get-FileHash -Algorithm SHA256 .\Mos-Custom-SoH-v0.5.0-Beta-Windows-x64.zip` in the download folder.
3. Extract the entire ZIP into a new folder you can write to, outside Temp, OneDrive and protected installation folders. Do not run from inside the ZIP. Keep soh.exe and soh.o2r from the same release.
4. Follow one of the game-data routes below. All game data must come from your own legally obtained compatible copy.

## If you already have compatible archives

Copy your compatible oot.o2r for Original or oot-mq.o2r for Master Quest next to soh.exe. Supply both for Mixed. Keep backups and leave the included assets folder in place. Never rename a ROM or a port archive to imitate a game archive.

## If you need to generate archives

1. Keep the complete assets folder beside soh.exe and soh.o2r. It contains extraction definitions for all supported versions.
2. Run soh.exe. When asked whether to generate an archive, choose Yes. Select your own supported, uncompressed .z64, .n64 or .v64 file. If the ROMs are already beside soh.exe, you can accept the prompt to process them.
3. Let extraction finish. To use both layouts, extract your other supported dump when prompted. You can also drag a supported ROM onto soh.exe in File Explorer to add the other layout later.
4. Check for oot.o2r (Original) or oot-mq.o2r (Master Quest) beside soh.exe. Keep both for Mixed. Restart normally without passing any ROMs. Keep your ROMs and generated archives private.

If a ROM is rejected, check the dump and its format. Unpack compressed files first. Do not rename an unsupported file.

## First launch

1. Run soh.exe and allow startup to finish. If you see **Extractor assets not found**, close the game and extract the entire corrected ZIP into a fresh writable folder. An empty assets folder cannot work.
2. Press Escape to open Settings. Check Controls, map your keyboard or controller and test the sticks. Choose a graphics backend and resolution supported by your display. Check audio output before starting.
3. Under Settings → Presets, review the checked sections and choose Apply for the [preset](FEATURES.md) you want. You can keep the defaults.
4. Select an empty slot. Choose Normal for a standard adventure or Shuffle Mode to choose options and generate a seed. Check the layout, review the result, accept it and finish naming the file. Let saving finish before closing.
5. Reopen the game and check that the file and preferences are still there. Returning players can now follow [Upgrade](UPGRADE.md).

## Optional mods and fanfare

Start once without mods. Close the game before adding compatible packs under mods. For example, put your own Fanfare-Mix.o2r in mods/Audio and restart. The supported Dungeon Appears recording is recognized by its sequence, sound font, sample definitions and both audio channels. A renamed pack with the same resources works. A missing channel, edited recording or unsupported revision leaves Enter Zelda as the summoning fanfare. No extra setting is required. If a mod causes startup trouble, try a fresh copy of the package with only your game archives.

## Upgrade without losing progress

Close the game. Back up the entire old folder, including Save, shipofharkinian.json, imgui.ini, presets, mods and your game archives. Keep that backup untouched. Install in a different folder and confirm a clean start before transferring copies of your saves with both games closed. Check the slot, mode, inventory and progression. Retain the original game-data combination for every file.

Use fresh defaults first. Reapply your settings and controller mappings or test a copy of the old configuration separately. Keep the new executable and port archive together. Do not overwrite new binaries with the old folder. Add optional mods one at a time, checking their supported game version. The integrated quest requires no standalone Gregforce pack. For problems, return to the intact old installation and its original saves. Downgrading an updated save is not guaranteed.

## Startup help

- Run soh.exe. Use Escape for the default menu and check the controller bindings. The game creates local configuration as needed.
- For a missing or incompatible archive, check names, versions, location and ZIP extraction. A missing port archive requires a fresh matching release download.
- For a write error, choose a folder permitted by Windows or ask the administrator for an approved location. Controlled Folder Access can restrict Documents. Leave Defender and security policy enabled.
- If startup fails after restoring preferences or mods, test a separate fresh installation with just the required archives. Keep all backups. Report the exact message, version and layout through [Issues](https://github.com/bearnrina/Mos-Custom-SoH/issues) with private information removed.
