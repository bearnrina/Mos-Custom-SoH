# Custom feature reference

This page covers Mo's additions and changes. Shipwright also supplies its own controls, cosmetics, fixes and native modes. See [Shuffle Mode](SHUFFLE-MODE.md) for save-locked options and [Presets](PRESETS.md) for curated starting values. Defaults below describe a clean profile before preset application.

## Enhancements → Mo's Features

| Group | Setting or system | Behavior and default |
| --- | --- | --- |
| Player Options | Mo's Custom Controls | C-Up equip and D-pad equipment cycling. Up opens Navi or first-person view, Left cycles swords, Down cycles boots and Right cycles shields. Sword cycling requires standing still with the weapon put away. Default Off. This mapping takes precedence over conflicting equipment and Navi controls. |
| Player Options | Faster Swim Boosting | Adjusts repeated swimming boosts. Default Off. |
| Player Options | Majora's Mask Jump Flip | Optional running-jump animation override. Default Off. Requires separate animation assets. Breakable arrow signs also require their compatible mod, and the optional Navi icon and HD feather artwork have in-game fallbacks. |
| Player Options | Speed Modifier and Movement Speed Settings | Informational entries. Mo extends the native modifier to climbing, pushing blocks and crawling. Configure movement in **Skips & Speed-ups → Animations**. Crawl Speed ranges from +0 to +8 and starts at +0 before presets. |
| Enemy Options | Enemy Health | Scales ordinary-enemy health using 50%, 100%, 150%, 200%, 300%, 400% and 500% choices. Default 100%. Boss and miniboss health are separate from this setting. |
| Enemy Options | Adjust Enemy Speed | Off by default. Enable to expose the 1.00×–2.00× regular enemy and miniboss speed slider. Its configured default is 2.00×. |
| Enemy Options | Adjust Boss Speed | Off by default. Enable to expose the separate 1.00×–2.00× boss speed slider. Its configured default is 2.00×. |
| Death Consequences | Lose Rupees on Death, Lose Ammo on Death, Lose Consumables on Death | Optional separate loss rules. Each starts Off in a clean profile. Presets can enable them. |
| World Options | Stone of Gossip | Allows Gossip Stone hints when Link owns the Stone of Agony. Off by default. |
| World Options | Breakable Arrow Signs | Spin attacks knock down arrow signs and Zelda's Lullaby repairs them. Default Off. |
| Equipment | Durable Deku Sticks | Off by default. When enabled, choose 1–10 hits before a stick breaks. Default slider value 1. Takes precedence over Unbreakable Deku Sticks. |
| Item Drops | Rupee Drops, Ammo Drops, Bundle Drops | Vanilla by default. Each can suppress eligible container drops, enemy drops, or both. These controls apply outside Randomizer and Shuffle Mode. |
| Healing Items | Heart Drops and Magic Jar Drops | Select the eligible drop sources independently. The menu honors migrated recovery preferences. |
| Healing Items | Recovery Heart, Red Potion, Blue Potion (Health), Fairy (Bottled/Stray), Fairy Revival, Milk (Per Serving) | Adjust each health recovery amount independently using the item-specific menu. Choices include heart counts and full recovery where supported. Vanilla is the clean default. |
| Healing Items | Small Magic Jar, Large Magic Jar, Green Potion, Blue Potion (Magic) | Adjust each magic recovery as a portion of the meter. Vanilla is the clean default. |
| Audio Options | Separate Child/Adult Music | Mo adds age-specific track profiles with Shared fallback in **Enhancements → Audio Editor**. Enable the feature there and choose Music Settings For. Default uses shared music. |
| Interface Options | Expanded Navi Quest Hints, Cycle HUD with Modifier 2 | Optional expanded hints and HUD cycling. Both default Off. |
| Interface Options | Give All option enabled for Save Editor | Informational entry for expanded Developer Tools → Save Editor controls. Developer tools remain subject to protection policy. |

## Shuffle Mode economy and shop equipment

Configure **Custom Shop Items** and **Bank Hylia** at File Select before accepting the seed. The Shop Items section under Mo's Features lists availability; those rows are informational.

| System | Player-facing behavior |
| --- | --- |
| Bank Hylia | Deposit and withdraw rupees while enabled by the save. |
| Custom Shop Items and Progression Insurance | Custom stock changes with progression. Eligible protected purchases use the save's insurance history to maintain their progression path. Availability also depends on ownership and prerequisites. |
| Child's Wallet and Tycoon Wallet | With the requirement active, the Child's Wallet unlocks rupee collection and holds 99. The Market Bazaar offers the 999-capacity Tycoon Wallet for 500 after the Giant's Wallet. |
| Bombchu Bag | Required for carrying or using Bombchus and for Bombchu Bowling when that progression is active. Bag upgrades increase capacity. |
| Fishing Pole | The shop label is Fishing Pole. Zora Shop offers it for 200 rupees. Ownership grants Fishing Pond access under this system. |
| Roc's Feather | Kokiri Shop offers it for 99 rupees. Equip it to jump as either age. |
| Skeleton Key | Kakariko Bazaar offers it for 999 rupees. It opens supported small-key doors without spending a key. Boss Keys still apply. |
| Key Rings | Goron Shop offers area-specific rings for 200 rupees. They supply all small keys for the area. Stock and secondary offers follow the shop's progression and cooldown gates. |
| Spare Key sales | Sell eligible spare keys at the Goron Shop after its key progression gates. Required, consumed, ring-granted or ambiguous legacy keys are excluded from sale eligibility. |

## Extra Modes, Quality of Life and General

- **Extra Modes → Randomized Enemy Sizes** is Off by default. **Prevent Size Extremes** defaults On and limits enabled size rolls to approximately 0.65×–1.50×, with tighter limits for some enemies. The native unrestricted sizing option remains available by turning the limit off. Scale Health with Size is a separate setting.
- **Skips & Speed-ups → Animations** includes Mo's movement adjustments, including **Crawl Speed**. Under **Enhancements → Items → Masks**, Bunny Hood Effect defaults to Vanilla. Its optional effects give faster running or faster running with longer jumps. The enabled speed multiplier ranges from 1.00× to 2.00× in 0.05 increments and defaults to 1.50× once the effect is enabled. A native seed with forced Bunny Hood Effect uses 1.50×. Existing native equipment and compatible QoL settings remain available.
- **Quality of Life** contains relocated controls and misc features such as Targetable Gold Skulltula, Easy Frame Advancing with Pause, Unrestricted Items and Shield with Two-Handed Weapons.
- **Settings → General** includes **Popout Menu** and menu shortcuts. Escape is the default keyboard shortcut and the controller chord is initially unassigned. Ctrl+Shift+F12 opens recovery where allowed.
- **Settings → Presets** includes the four [permanent presets](PRESETS.md). Overlay font selection includes Fipps and the other installed fonts.
- **Fraud Protection** starts Off. When enabled it hides Cheats and Dev Tools and clears remaining prohibited cheat effects. Debug Mode and retained cheats start Off on a new process; assigned chords can persist. Debug combinations remain configurable through the available developer controls.
- **Seed Spoiler Protection** starts Off. When enabled it suppresses access to the SoH menu and ordinary recovery during active gameplay. Native pause and the title/File Select menu remain available.




