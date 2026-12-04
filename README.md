# Mo's Custom SoH

**Mo's Custom SoH v0.3.0 Beta — Local Shuffle Edition**

> This page documents the qualified v0.3.0 Beta. The Windows download and matching production source are pending publication. Existing downloads remain on the releases page.

A custom Windows x64 build of [Ship of Harkinian](https://www.shipofharkinian.com), the PC port of *The Legend of Zelda: Ocarina of Time*. Mo's Custom SoH adds gameplay, equipment, economy, control and interface options while keeping the familiar game and its native modes. This independent fan build uses Ackbar Delta 9.2.3 and later inherited Shipwright development.

## Links

- [Mo's Custom SoH releases](https://github.com/bearnrina/Mos-Custom-SoH/releases)
- [Ship of Harkinian](https://www.shipofharkinian.com), [Shipwright source](https://github.com/HarbourMasters/Shipwright) and [libultraship](https://github.com/Kenix3/libultraship/)
- [ROM compatibility checker](https://ship.equipment/) and [supported ROM hashes](https://github.com/HarbourMasters/Shipwright/blob/develop/docs/supportedHashes.json)

Optional texture and animation downloads come separately. Install the compatible Ship of Harkinian version of any pack you use.

- [OoT Reloaded — downloads and instructions](https://evilgames.eu/texture-packs/oot-reloaded.htm)
- [HD Roc's Feather](https://gamebanana.com/mods/662992)
- [HD Navi Icon / Fairy Talk Icon](https://gamebanana.com/mods/614571)
- [Alternate Skies](https://gamebanana.com/mods/579269)
- [Alternate Rupees](https://gamebanana.com/mods/694120)
- [MM Jump Flip Animation](https://gamebanana.com/mods/688588)

## Features

### Gameplay and difficulty

Start under **Enhancements → Mo's Features**. These settings describe a clean profile before applying a preset.

- **Enemy Health** scales ordinary enemies from 50% to 500% in the listed steps and defaults to 100%. Separate boss and miniboss health sliders remain future work. **Adjust Enemy Speed** affects ordinary enemies and minibosses, and **Adjust Boss Speed** is separate. Both speed toggles start Off. Enabled sliders run from 1.00× to 2.00×.
- **Adjust Day/Night Length** lets you set the two phases independently in real-world minutes, from 1 to 720 minutes each. Time changes only where the game normally advances it. The adjustment starts Off.
- **Movement Speed Settings** and **Speed Modifier** in Mo's Features point to the controls they extend. **Skips & Speed-ups → Animations** includes vine and ladder climbing, block pushing and **Crawl Speed**. Crawl Speed ranges from +0 to +8, with +0 using normal crawl behavior. The active Speed Modifier can affect these movements too.
- **Faster Swim Boosting** improves repeated B-button boosts while swimming. It starts Off. Under **Enhancements → Items → Masks**, **Bunny Hood Effect** offers faster running or faster running with longer jumps. The speed slider runs from 1.00× to 2.00× and defaults to 1.50× when the effect is enabled. A native Randomizer seed can force the original 1.50× effect.
- **Death Consequences** has independent **Lose Rupees on Death**, **Lose Ammo on Death** and **Lose Consumables on Death** options. They start Off. The gameplay presets can turn them on.
- **Durable Deku Sticks** starts Off. Turn it on and choose 1–10 hits before breaking. It takes priority over Unbreakable Deku Sticks.
- **Item Drops** controls rupees, ammo and bundles independently. The menus keep vanilla drops by default and can suppress eligible drops from containers, enemies or both. These three controls apply outside native Randomizer and Shuffle Mode.
- **Healing Items** includes separate Heart Drops and Magic Jar Drops controls. Choose how much health a Recovery Heart, Red Potion, Blue Potion, bottled or stray Fairy, Fairy Revival, or each serving of Milk restores. Small and Large Magic Jars, Green Potion and Blue Potion have separate magic controls. Recovery amounts start at their vanilla values.
- **Extra Modes → Randomized Enemy Sizes** starts Off. **Prevent Size Extremes** starts On and bounds the enabled size rolls to roughly 0.65×–1.50×, with tighter caps for certain actors. Turn it off for the unrestricted sizing behavior. **Scale Health with Size** remains a separate choice. Existing actor collision behavior still varies by enemy.

Normal, Master Quest, native Randomizer, Boss Rush and Local Dungeon remain supported. This build also retains Ship of Harkinian's existing fixes, enhancements and cutscene skips.

### Items, shops, and economy

**Bank Hylia** lets you deposit and withdraw rupees. Choose it during Shuffle setup to lock the bank rules to the save. **Custom Shop Items** enables special merchandise and **Progression Insurance** in Shuffle Mode. Insurance tracks eligible protected purchases and their progression backups. Shop stock also follows ownership and prerequisites. The **Shop Items** rows in Mo's Features describe availability. Choose the actual system during Shuffle setup.

| Item | Where and how it works |
| --- | --- |
| Child's Wallet | With wallet progression active, find the starting wallet before collecting rupees. It holds 99. |
| Tycoon Wallet | The Market Bazaar sells it for 500 rupees after the Giant's Wallet. It holds 999. |
| Bombchu Bag | With the bag requirement active, a bag is required to carry and use Bombchus and enter Bombchu Bowling. Bag upgrades raise capacity. |
| Fishing Rod | Listed as **Fishing Pole** in Zora Shop for 200 rupees. It grants access to fishing when the requirement is active. |
| Roc's Feather | Kokiri Shop sells it for 99 rupees. Equip it to jump as child or adult Link. |
| Skeleton Key | Kakariko Bazaar sells it for 999 rupees. It opens supported Small Key doors without spending keys. Boss Keys are still required. |
| Key Rings | Goron Shop charges 200 rupees for an area-specific ring that supplies its Small Keys. Ring stock changes with Medallion progression. |

**Key Rings and Spare Keys.** The next primary ring takes priority when its progression stage opens. The secondary queue is Well, Fortress and Training Ground. Buying a secondary closes that offer for the rest of the current stage, even after leaving the shop or reloading. Skipped secondary stock can return at a later stage. Ganon's Castle still requires all six Medallions. The **Sell Spare Keys** dialogue offers 10 rupees per eligible key. The full sale must fit in your wallet. Keys still needed for doors, spent keys, ring-supplied keys and older balances of uncertain origin are excluded from the offer.

**Stone of Gossip** lets the Stone of Agony open Gossip Stone hints, with its revised introductory dialogue. It starts Off. **Save Editor → Give All** offers bulk actions for resources, inventory, equipment, quest items and dungeon items when developer tools are available.

### Shuffle Mode — Local Shuffle Edition

Choose **Shuffle Mode** as a quest from File Select. Its screens follow the familiar quest menu and the gold subtitle matches the displayed logo resolution. Native Randomizer is a separate quest with its own generation and settings. Local Shuffle uses curated regional pools, destination compatibility checks and progression protection.

#### Start a new file

1. Pick an empty slot and choose **Shuffle Mode**.
2. Set **Item Shuffle** and **Enemy Shuffle** to **Off** or **Local**. Set **Bank Hylia**, **Custom Shop Items** and **Skulltula Shuffle** to **Off** or **On**. Choose **Original** or **Master Quest** under **Dungeon Layout**, with the appropriate game data supplied.
3. Select **Generate New Seed**. Generation runs in the background. The review screen shows the candidate rating and asks whether to continue. Choose **Yes** to accept. **No** or **B** returns to the seed menu, where you can generate again.
4. **Start Shuffle Mode** and **Review Seed** become available with an accepted candidate. Start and finish entering your name to create the save. A failed or canceled generation does not create a file.

#### Seed ratings

Ratings describe the item evaluator's progression route. Enemy placement, enemy size and combat settings have their own effects. Enemy-only seeds use **Standard**.

| Rating | How to read it | Completion fanfare |
| --- | --- | --- |
| Standard | The evaluator found a route under standard logic. | Obtain Heart Container |
| Tricky | The demonstrated route may use advanced tricks. | Obtain Item |
| Glitches Required | The demonstrated route uses the configured glitch allowance. | Enter Zelda |
| Unverified | The evaluator could not establish a verified route. Completion may require advanced glitches or be impossible. Consider another seed. | Obtain Small Item |

#### Local Item Shuffle, upgrades and age restrictions

Items shuffle among compatible locations in their regions. Small Keys stay in their own dungeons, and Boss Keys can appear within their associated regions. Key Rings stay in shop progression. Protected rewards, age gates and access checks constrain the legal pool. A reward can stay in its original location when a suitable swap is unavailable.

Progressive upgrades advance within their families, including scales, strength, wallets, Hookshot and Longshot, bow and slingshot capacities, bomb bags, Deku Stick and Nut capacities, and magic-meter upgrades. Previews, item awards and progression checks use these rules. Inventory already on a save stays as earned. Some chests still require child or adult Link. A rusty-lock or stuck-lid message can indicate that you need to return at the other age.

#### Local Enemy Shuffle and Hyrule Field

New files use Enemy Rules 83. The planner targets about three replacements per four eligible placements across seeds. A room can have a smaller legal pool or keep an authored encounter. Scripted and progression-critical enemies retain necessary behavior. Replacements also have to work with the destination's floor, space, objects and room logic.

Hyrule Field uses territory-specific encounter pools. Routes near the desert, mountain, forest, castle, ranch and lake can yield different encounters. Child pools can draw enemies such as Stalchildren, Leevers, Baby Dodongos, Poes and Wolfos. Child territory pools and adult encounters use distinct selection paths. For example, eligible adult field spawns can include Blue Bubbles as well as draws from a separate rare roster. In Rules 83 the timed rare roll is higher near dawn and dusk than in the rest of the night and is absent during ordinary daylight. The roll applies to its own eligible opportunity, with placement checks still required. These are seed- and location-dependent possibilities. Original and Master Quest use their own layout data and compatibility checks.

#### Skulltula Shuffle

Each eligible nighttime Gold Skulltula gets a seed-defined window. **Dawn** runs from 04:00 up to 08:00 and **dusk** runs from 16:00 up to 20:00 in game time. Permanent, dungeon and other protected Skulltulas keep their applicable behavior. The token's identity and collection flag stay with the original token. **Nighttime GS Always Spawn** is disabled while Skulltula Shuffle is active. Older supported Rules 1 files can retain their overnight assignment.

#### Locked settings and older saves

The accepted layout, configuration and placements belong to the save. File Select copying and reloading retain them, including stored rules on supported older files. New files use Item Rules 6, Enemy Rules 83 and Skulltula Rules 2 where enabled. Historical Enemy Rules 84 files still replay their recorded assignments.

Native Enemy Randomizer, Fireproof Deku Shield and Super Tunic are suppressed where they conflict with locked Shuffle gameplay. **Fraud Protection** and **Seed Spoiler Protection** are separate controls explained below. Back up your saves before upgrading. The [Shuffle Mode guide](docs/SHUFFLE-MODE.md) has a separate step-by-step reference.

### Mo's Custom Controls

The **Mo's Custom Controls** checkbox in **Enhancements → Mo's Features** starts Off. It combines the C-Up equipment slot with D-pad shortcuts:

- **Up** calls Navi or enables first-person view.
- **Left**, **Down** and **Right** cycle swords, boots and shields respectively. Stand still and put your sword away before cycling swords.
- The optional Navi icon is used when installed. Standard localized Navi text is available otherwise.

The mapping takes precedence over conflicting D-pad item equipping, assignable equipment and Answer Navi with L. Consult the in-game control tooltips and HUD placement settings before changing those related options.

### Interface, animations, and signs

- Customize Navi's D-pad HUD position and use **Cycle HUD with Modifier 2** to change the displayed HUD. **Expanded Navi Quest Hints** gives Navi additional quest guidance. Both options start Off.
- **Majora's Mask Jump Flip** allows the alternate running-jump animation when the optional assets are installed. Without them the setting is unavailable and regular jumps are used.
- **Breakable Arrow Signs** starts Off. With the compatible separate archive, ordinary strikes can spark and a spin attack can knock the sign down. Zelda's Lullaby repairs the sign.
- Under **Enhancements → Audio Editor**, **Enable Child/Adult Music** and **Music Settings For** let you set age-specific area tracks. The Shared profile supplies fallback tracks.
- **Settings → General** includes **Popout Menu**, display choices and overlay fonts including Fipps. The keyboard menu shortcut starts as Escape. Assign a controller shortcut if you want one.
- **Enhancements → Quality of Life** includes relocated controls and miscellaneous options such as Targetable Gold Skulltula, Easy Frame Advancing with Pause, Unrestricted Items and Shield with Two-Handed Weapons. Their availability follows the active mode and protection rules.

### Protection and Debug Mode

- **Fraud Protection** starts Off. When enabled, it hides Cheats and Developer Tools and clears remaining prohibited cheat effects.
- **Seed Spoiler Protection** starts Off. While enabled in active gameplay, it closes off SoH menu access and ordinary menu-shortcut recovery. Native pause still works. For ordinary recovery, return to the title screen or File Select.
- **Debug Mode** and retained cheats start Off on a fresh launch. Assigned debug combinations can persist. Under **Dev Tools → General → Debug**, enable Debug Mode to configure keyboard or controller combinations for Map Select, Debug Menu, No Clip and Moon Jump. Hold the assigned No Clip or Moon Jump combination to use that action. **Ctrl+Shift+F12** recovers menu shortcuts where permitted.

### Mo's built-in presets

Open **Settings → Presets** for the four embedded profiles.

| Preset | Intended play and meaningful differences |
| --- | --- |
| **Mo's OG+** | For veterans who want a more altered pace. Starts with four hearts, applies Crawl Speed +1, remembers save location and enables Sunlight Arrows. It skips more boss, entrance and story sequences than the other two gameplay presets. |
| **Mo's Nostalgia+** | For newcomers or players who want enhancements with more of the familiar presentation. Starts with four hearts, Crawl Speed +1, Remember Save Location and Sunlight Arrows. More boss, entrance and story sequences remain visible. |
| **Mo's Vanilla+** | For players who prefer a more traditional presentation. Starts with three hearts and Crawl Speed +1, leaves Remember Save Location and Sunlight Arrows off, and retains more original sequences. |
| **Mo's Custom Settings** | A customization and reset baseline. It applies a curated HUD, Navi colors, the Press Start 2P overlay font, 2× internal resolution and other presentation settings. Read its reset warning before applying it. |

The three gameplay presets enable Lose Rupees on Death. Review the individual settings if that outcome is unwelcome. Preset application preserves controller mappings, menu shortcut assignments and applicable window preferences. Active Fraud Protection and locked Shuffle rules continue to apply. See the [preset guide](docs/PRESETS.md) for a compact comparison.

## Requirements and legal game assets

Supply your own supported copy of *The Legend of Zelda: Ocarina of Time* or a compatible archive you created from it. Use the compatibility links above to check your game version. The Windows x64 download contains the executable, its matching project archive, extraction descriptions, controller database and notices. ROMs, stock `oot.o2r` and `oot-mq.o2r`, personal saves, configuration and optional mod archives come separately. Keep your game data and personal files out of anything you share.

## Installing and running

1. Once published, download `Mos-Custom-SoH-v0.3.0-Beta-Windows-x64.zip` from the release page. Compare the ZIP's SHA-256 with the posted checksum when verifying the download.
2. Extract the entire ZIP to a writable folder and run `soh.exe` from the extracted copy. Keep its `soh.o2r`, `assets`, controller database and supplied directories together.
3. Supply your own compatible `oot.o2r` or `oot-mq.o2r` beside the executable, or use the first-run prompts to extract a supported ROM you own. The `assets` folder contains extraction descriptions.
4. Configure display, audio and input, then select a quest. Apply a preset if desired.

**Upgrading.** Close the old game and back up saves, preferences, game archives and mods. Extract this release alongside your old installation, verify it starts with compatible game data, then test copies of the saves you want to transfer. Keep the original installation until you have checked progress and settings. Use the new executable and project archive as a pair. See [Installation](docs/INSTALLATION.md), [Upgrading](docs/UPGRADING.md) and [Troubleshooting](docs/TROUBLESHOOTING.md).

## Optional assets and texture packs

Place compatible `.o2r` or `.otr` files in `mods` and restart after adding or removing them.

| Feature | Without optional assets | With compatible assets |
| --- | --- | --- |
| Mo's Custom Controls | The Navi shortcut uses standard text. | The custom Navi icon is available. |
| Majora's Mask Jump Flip | Normal jumping and landing animations remain active. | The setting can be enabled with supported jump and landing resources installed. |
| Roc's Feather | The item uses fallback presentation. | The optional HD artwork can be displayed. |
| Breakable Arrow Signs | Custom sign assets are unavailable. | Use the compatible standalone `BreakableArrowSigns.o2r` mod if you have it. |

The old combined `MoCustomAssets.o2r` is unnecessary for Mo's Custom Controls and normal Roc's Feather use. Optional archives, including the previous standalone arrow-sign mod, are separate from this beta download. For [OoT Reloaded](https://evilgames.eu/texture-packs/oot-reloaded.htm), use GhostlyDark's Ship of Harkinian installation instructions.

## Controls

The original Ship of Harkinian keyboard defaults are a useful starting point:

| N64 | A | B | Z | Start | Analog stick | C buttons | D-pad |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Keyboard | X | C | Z | Space | WASD | Arrow keys | TFGH |

**Escape** opens the SoH menu, **F11** toggles fullscreen and **Ctrl+R** resets with the original shortcuts. Configure a physical controller and assign its menu chord separately. Use **Ctrl+Shift+F12** for shortcut recovery at title or File Select if needed. Presets, Mo's Custom Controls and active protection settings affect their relevant inputs as described above.

## Source and development

Mo's Custom SoH builds on [Shipwright](https://github.com/HarbourMasters/Shipwright), [libultraship](https://github.com/Kenix3/libultraship/) and the *Ocarina of Time* decompilation project. The prepared release source includes the customized libultraship and matching Torch trees. Keep the paired trees for reproduction. [Building](docs/BUILDING.md) and [Dependencies](docs/DEPENDENCIES.md) describe the tested Windows toolchain and cached inputs.

The Windows ZIP passed a fresh-folder test. A separate Windows x64 Release build compiled, linked and launched from the prepared source with verified local dependencies. A fully independent fresh-machine dependency bootstrap remains unverified. The owner completed 24 acceptance checks spanning setup, presentation, controls, presets and natural gameplay. Historical save evidence covers representative files and layouts. See the [changelog](CHANGELOG.md) for changes since the original public beta.

### Known limitations

- Initial startup and the first native pause may hitch.
- Some dungeon destinations have a narrow enemy pool. Stock fallbacks preserve compatible behavior and progression.
- Randomized enemy sizes retain actor-specific collision behavior.
- Locked Shuffle Mode suppresses the separate native Enemy Randomizer.
- Historical compatibility was tested with representative saves. Back up your files when bringing over saves or optional mods from another build. See [Known limitations](docs/KNOWN-LIMITATIONS.md).

## Credits and third-party notices

- **Mo** — project direction, custom changes, presets and gameplay testing.
- **Harbour Masters and Ship of Harkinian contributors** — the original PC port and its features.
- **libultraship contributors** — platform support and related components.
- **Ocarina of Time decompilation contributors** — foundational reverse engineering.
- **GhostlyDark and OoT Reloaded contributors** — [OoT Reloaded](https://evilgames.eu/texture-packs/oot-reloaded.htm).
- **CGWolf95** — [HD Roc's Feather](https://gamebanana.com/mods/662992) and [Fairy Talk Icon](https://gamebanana.com/mods/614571).
- **evanlynx** — [Alternate Skies](https://gamebanana.com/mods/579269).
- **Mag0riA** — [Alternate Rupees](https://gamebanana.com/mods/694120).
- **Neirn and VioLink** — [MM Jump Flips](https://gamebanana.com/mods/688588).

The project includes its generated Shuffle subtitle artwork. The artwork and generation notes are under `soh/assets/sources/local-item-shuffle/` in the source tree. See [upstream credits](docs/CREDITS.md) and the notices included with the qualified package. Optional mods remain the work of their respective creators.

## Planned features

| Designation | Project milestone |
| --- | --- |
| v0.1.0 Beta | Historical public release originally labeled v1.1 |
| v0.2.0 Beta | Historical private build originally labeled v1.2 |
| v0.3.0 Beta | Local Shuffle Edition |
| v1.0.0 | Future completed Shuffle Mode product designation |
| v2.0.0 | Future Gregforce Edition product designation |

Planned Shuffle work includes Mixed Dungeon Layout, Local World Shuffle, Global World Shuffle and more curated dungeon encounters. The custom **Global Item Shuffle** and **Global Enemy Shuffle** concepts were canceled. Native Randomizer stays available. Historical Git tags retain their original identities. The future product designations do not rename those tags.

<details>
<summary>Earlier design ideas</summary>

Earlier public notes collected ideas for Song of Storms plant watering, superslide assists, a backflip slide exit, more granular drop and enemy-detection controls, purchasable regional maps, a Stone of Agony compass, post-Water Temple world restoration, Lost Woods art, additional cutscene skips, equipment skins, a loach hunt, more mask quests and field guard patrols. These remain historical ideas, with their old version assignments retired. See the [roadmap](docs/ROADMAP.md) for the planned direction.

</details>

## Disclaimer

This is an independent fan modification with no affiliation, endorsement or sponsorship from Nintendo or Harbour Masters. *The Legend of Zelda* and *Ocarina of Time* are trademarks of their respective owners.
