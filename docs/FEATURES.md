# Mo’s Features and gameplay reference

[Home](../README.md) · [Features](FEATURES.md) · [Gallery](SCREENSHOTS.md) · [Install](INSTALLATION.md) · [Release Notes](releases/index.md) · [Announcements](ANNOUNCEMENTS.md) · [Development History](DEVELOPMENT-HISTORY.md) · [Walkthroughs & Strategy Guides](WALKTHROUGHS.md)

**Player guides** · [Gregforce](walkthroughs/gregforce.md) · [Hylian Loach Hunt](walkthroughs/hunt.md) · [Fishing and aquatic wildlife](walkthroughs/fishing.md) · [Custom items and equipment](walkthroughs/items.md) · [Bank Hylia](walkthroughs/bank.md) · [Shuffle Mode strategy](walkthroughs/shuffle.md) · [Gameplay enhancements](walkthroughs/gameplay.md) · [Secrets of Hyrule](walkthroughs/secrets.md)

**v0.5.0 Beta.1** · Start with **Enhancements → Mo’s Features** unless a different path is shown. Switches can be turned on or off. Some checked entries point to settings elsewhere.

## What belongs to the file?

| Guide | Systems |
|---|---|
| [Shuffle Mode](SHUFFLE-MODE.md) | Nine setup rows, seed creation, ratings, locked rules, dungeon layouts, Skulltulas, rewards and automatic restrictions |
| [Equipment and economy](ITEMS.md) | Custom Shop Items, all Key Rings, spare keys, progression backups, wallet and bank |
| [Quests and fishing](QUESTS.md) | Gregforce, Hylian Loach Hunt, wildlife, catch records, trading and Pond visitors |
| [Presets](PRESETS.md) | Four profiles and the settings they replace |
| [Controls](CONTROLS.md) | Player Options, button priority, equipment, movement and HUD |

Mo’s Shuffle Mode, bank and quests add file-specific rules. The regional enemy planner uses SoH spawning, and the presets configure both custom and existing SoH features. Native Randomizer, Boss Rush, controller mapping and the editors come from the underlying port.

## Player Options

**Mo’s Custom Controls** moves item assignment to C-Up and equipment cycling to the D-pad. **Faster Swim Boosting** increases the boost from repeated B presses in water. **Majora’s Mask Jump Flip** replaces running jumps with flips when compatible animations are installed. **Speed Modifier** and **Movement Speed Settings** are pointers to the controls listed in the [movement guide](CONTROLS.md).

## Enemy Options

- **Enemy Health** is a dropdown for 50%, 100% (normal), 150%, 200%, 300%, 400% or 500%. It applies when supported regular enemies spawn. Bosses and minibosses are excluded.
- **Adjust Boss Speed** enables **Boss Speed**. **Adjust Enemy Speed** enables **Enemy Speed** for regular enemies and minibosses. Each slider ranges from 1.00× to 2.00× and starts at 2.00× when first enabled. The separate Boss Rush Hyper Bosses option uses double speed.
- **Enhancements → Extra Modes → Randomized Enemy Sizes** varies enemy and boss size. **Prevent Size Extremes** starts on and limits rolls to 65–150% with tighter actor-specific limits. Turn it off for the wider range. **Scale Health with Size** separately links regular enemy health to size and excludes bosses.
- **Enhancements → Difficulty → Starting Hearts** offers 1–5, normally 3, for eligible new files. Existing files, Randomizer and debug saves are excluded.

![A brightly colored Tektite on the rocky slope of Death Mountain](images/death-mountain-tektite.jpg)

*Death Mountain. Local Enemy Shuffle checks whether a replacement can work in the room. An original enemy can still appear.*

Hyrule Field has different regional mixes around the mountain, desert, lake and forest, castle and ranch routes. Child encounters can vary after sunset. Adult daytime ambushes can include Stalfos. At night, watch for different kinds of Bubbles. Rare encounters and dungeon replacements depend on compatible placements. Jump attacks and backflips remain familiar combat moves.

## Death Consequences

All three switches start off and trigger independently at Game Over. A fairy revival skips these penalties.

| Switch | What you lose |
|---|---|
| Lose Rupees on Death | Carried rupees including pending changes |
| Lose Ammo on Death | Bombs, arrows, Deku Seeds and Bombchus |
| Lose Consumables on Death | Sticks, nuts and ordinary bottle contents, including half milk |

Keep bottles, equipment, capacity upgrades, Magic Beans, Ruto’s Letter, captured Big Poes and protected fish. These safeguards don’t recreate items lost on older files.

## Equipment and Shop Items

**Durable Deku Sticks** enables **Hits Before Breaking**, 1–10 hits, initially 1. It takes priority over Unbreakable Deku Sticks. The seven Shop Items entries describe availability for Roc’s Feather, the Child’s Wallet requirement, Tycoon Wallet, Bombchu Bag requirement, Fishing Pole, Key Rings and Skeleton Key. Configure the file at creation. [Prices and exceptions](ITEMS.md)

### Related SoH equipment controls

Mo’s build groups these existing options under **Enhancements → Extra Modes**. Check availability on your active file.

- **Timeless Equipment** allows cross-age equipment and child use of adult strength upgrades. **Super Tunic** combines tunic effects. **Fireproof Deku Shield** prevents burning. The last two are unavailable in active Shuffle play.
- With Durable Deku Sticks off, **Deku Sticks** offers Normal, Unbreakable or Unbreakable + Always on Fire.
- **Bomb Timer Multiplier** ranges from 0.10× to 5.00×. **Hookshot Everything** makes surfaces hookshotable. **Hookshot Reach Multiplier** adjusts range from 1.00× to 5.00×.
- **Despawn Timers** has separate switches for drops, released fish and released bugs. Each keeps that category from disappearing on its normal timer.

## World Options

| Option | Effect |
|---|---|
| Witching Hour Darkness | Darkens outdoor scenes around midnight. |
| Adjust Day/Night Length | Set Day Length and Night Length independently from 1 to 720 real minutes each. Only affects areas where the clock runs. Each phase initially uses half the previous cycle length, rounded up, normally five minutes. |
| Stone of Gossip | Carry the Stone of Agony to read Gossip Stone hints. |
| Owl Flyaway Rupee | On by default. A pellet or arrow can knock one purple rupee loose per eligible departure. |
| Breakable Arrow Signs | Ordinary sword hits spark. A spin attack knocks down the sign. Play Zelda’s Lullaby or turn the option off to repair it. No extra pack required. |

**Other changes.** The three drawbridge spots share one 50-rupee claim per playthrough. Zora diving costs 20 rupees, with five green rupees on the first round and ten on repeats. These changes have no separate switch.

## Item Drops and Healing Items

For each filter choose **On (Vanilla)**, **Off (Containers)**, **Off (Enemies)** or **Off (All)**. All means both eligible sources. The three Item Drops filters apply outside Randomizer and Shuffle Mode.

| Filter | Pickups affected |
|---|---|
| Rupee Drops | Green, blue, red, purple and gold |
| Ammo Drops | Arrows and Deku Seeds |
| Bundle Drops | Deku Sticks, Deku Nuts, Bombs and Bombchus |
| Heart Drops and Magic Jar Drops | Separate source filters under Healing Items. Each explicit selection takes priority over older drop settings. |

**Enhancements → Difficulty → Tree Roll Consumable Drops** gives eligible rolls a 10% chance for a stick bundle and 10% for nuts after you’ve obtained Deku Sticks. Bundle Drops restrictions still apply.

### Recovery amounts

Each row below can use its original effect. Set the health and magic sides of Blue Potion separately.

| Item | Original and alternatives |
|---|---|
| Recovery Heart | 1 heart, or 2, 3, 4, 5, 10 or full |
| Red Potion, Blue Potion (Health), Fairy Revival | Each defaults to full. Choose 1, 2, 3, 4, 5 or 10 hearts instead. |
| Fairy (Bottled/Stray) | Full bottled or 8 stray by default. Choose 1, 2, 3, 4, 5 or 10 for both. |
| Milk (Per Serving) | 5 hearts, or 1, 2, 3, 4, 10 or full |
| Small Magic Jar, Large Magic Jar | 12 and 24 magic respectively, or 10%, 25%, 50%, 75% or full |
| Green Potion, Blue Potion (Magic) | Full, or 10%, 25%, 50% or 75% of the meter |

## Interface Options and Audio Options

**Expanded Navi Quest Hints** starts each file with an original progression hint and alternates with tips after dialogue closes. Randomizer’s Rando-Relevant Navi Hints stay separate. **Cycle HUD with Modifier 2** steps through normal, counters hidden and counters plus buttons hidden. Overlay text uses Press Start 2P. Outside native Randomizer, tracker updates can combine area changes into fewer saves.

**Separate Child/Adult Music** points to **Enhancements → Audio Editor**. Turn on **Enable Child/Adult Music**, choose **Music Settings For** and set Child or Adult tracks. Shared tracks fill gaps. Leave it off for shared music. [Gregforce fanfare](QUESTS.md)

The Save Editor entry describes a restricted editor capability. It doesn’t grant items. Developer tools and cheats follow the active file’s protections.

[Home](../README.md) · [Feature reference](FEATURES.md) · [FAQ](FAQ.md)
