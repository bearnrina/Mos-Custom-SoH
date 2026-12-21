# Gameplay enhancements

[Walkthroughs & Strategy Guides](../WALKTHROUGHS.md) · [Features](../FEATURES.md) · [Troubleshooting](../TROUBLESHOOTING.md)

**v0.5.0 Beta.1 · Level 1**

Open **Enhancements → Mo’s Features** for the custom options. Review Game Over penalties before applying a preset. The settings below use game button names.

<details><summary>Level 2 · A nudge</summary>

Map the two modifiers before changing movement or the HUD.

</details>

<details><summary>Level 3 · A closer hint</summary>

Check the active file before troubleshooting a disabled row. Some are indicators for choices made at File Select.

</details>

<details><summary>Level 4 · Step by step</summary>

## Set up the controls first

Press **Escape** to open the menu. In **Settings → Controls**, check port, stick direction, deadzone and the physical keys for A, B, C buttons and modifiers. Use **Settings → General → Popout Menu** for a separate menu. Set a keyboard or controller combination under **Enhancements → Extra Modes → Main Menu**. **Ctrl+Shift+F12** opens shortcut recovery where allowed.

Open **Enhancements → Mo’s Features**. The sections below use that menu unless a different path is given. Click a switch again to turn it off. A checked reference may point to a setting elsewhere. Fresh defaults can change after applying a preset.

### Player Options

**Mo’s Custom Controls** gives C-Up an item slot. On Items, assign with C-Up and press it again in play to use that item. Tap D-pad Up for Navi or first person, Left for swords while stationary and sheathed, Down for boots and Right for shields. Turn it off to restore ordinary C-Up behavior. It takes priority over Equip Items on D-pad, Assignable Tunics and Boots and Answer Navi Prompt with L.

![Start in Player Options before changing the physical mapping.](media/7b0ecfc484fa.jpg)

*Start in Player Options before changing the physical mapping.*

- **Faster Swim Boosting** · Tap B repeatedly while swimming. The land multiplier does not stack. Turn this off to compare normal boosting.
- **Majora’s Mask Jump Flip** · Off initially. Install the compatible animation asset and restart, then run off a ledge. The flip changes the animation. For an on-demand jump, see [Roc’s Feather](items.md).
- **Speed Modifier** · Set it in Extra Modes. Start at 125% or choose 1–500%. Hold Modifier 1 or your assigned combination. Toggle Speed Modifier changes this to a tap. Keep Normal Jump Distance preserves jump range. Try a straight run before using it near a ledge. Climbing, pushing and crawling also scale.
- **Movement Speed Settings** · Under Skips & Speed-ups → Animations set Vine/Ladder Climb Speed +0–12, Block Pushing Speed +0–5 and Crawl Speed +0–8. Return to +0 for the baseline.
- **Items → Masks → Bunny Hood Effect** · Choose vanilla, faster running or faster running with longer jumps. Use 1.00–2.00× in 0.05 steps, normally 1.50× when enabled. A forced Randomizer effect controls its own speed.

### Enemy Options

**Enemy Health** is a dropdown. Choose 50%, 100% (normal), 150%, 200%, 300%, 400% or 500%. Compare a newly spawned regular enemy. Bosses and minibosses are outside this adjustment.

**Adjust Enemy Speed** unlocks **Enemy Speed** for regular enemies and minibosses. **Adjust Boss Speed** unlocks **Boss Speed**. Both start at 2.00× when enabled and range from 1.00× to 2.00×. Move to 1.00× first, then increase gradually. Dark Link can receive enemy speed. Falling fire rocks and their spawner are excluded. Boss routines include selected attacks and helpers. Blocking cutscenes suspend extra updates. Boss Rush has its own double-speed Hyper Bosses.

**Extra Modes → Randomized Enemy Sizes** varies enemy and boss scale. Leave **Prevent Size Extremes** on for the usual 65–150% bounds and narrower actor limits. Off permits wider rolls. **Scale Health with Size** separately adjusts regular health and excludes bosses. Change one variable per comparison. Health and speed together can turn an easy crowd into a long fight.

**Difficulty → Starting Hearts** changes eligible new games only. Choose 1–5, normally 3. Existing files, Randomizer and debug saves are excluded.

![Use the percentage list for a fresh enemy encounter.](media/c6a480e47649.jpg)

*Use the percentage list for a fresh enemy encounter.*

### Death Consequences

**Check these before starting a file or applying a preset.** Each starts off on a fresh configuration and acts independently at Game Over. A fairy revival avoids the trigger. Don’t test penalties on a valuable save.

| Switch | What to plan for |
|---|---|
| Lose Rupees on Death | Carried money, including pending changes, is lost. Deposit spare money beforehand. |
| Lose Ammo on Death | Restock Bombs, arrows, Deku Seeds and Bombchus. Your capacities remain. |
| Lose Consumables on Death | Replace sticks, nuts and ordinary bottle contents, even half milk. |

You keep bottles, equipment, capacity upgrades, Magic Beans, Ruto’s Letter, Big Poes and protected fish. Turning a switch off won’t restore a past loss. Check your stock before saving after a defeat. Keep a shop route available if you also restrict drops.

![Review all three switches after choosing a preset.](media/b3a508ac6f7e.jpg)

*Review all three switches after choosing a preset.*

### Equipment and Shop Items

Enable **Durable Deku Sticks** and set **Hits Before Breaking** from 1 to 10, initially 1. At three hits, ten sticks remain ten through two impacts and become nine on the third. Drawing a stick alone doesn’t spend one. This takes priority over **Extra Modes → Deku Sticks**, which otherwise offers Normal, Unbreakable or Unbreakable + Always on Fire.

![Compare the counter before and after the third impact.](media/64a9f1f929f2.gif)

*Compare the counter before and after the third impact.*

![Timeless Equipment allows child aiming here. This doesn’t guarantee a grapple.](media/9630a213560f.jpg)

*Timeless Equipment allows child aiming here. This doesn’t guarantee a grapple.*

Under **Extra Modes**, Timeless Equipment relaxes age rules including child strength upgrades. It doesn’t change an age-specific NPC, shelf or quest. Super Tunic combines tunic effects. Fireproof Deku Shield prevents burning. Those last two are disabled on active Shuffle saves. Bomb Timer Multiplier offers 0.10–5.00×. Hookshot Everything widens target surfaces. Hookshot Reach Multiplier offers 1.00–5.00×. Despawn Timers lets you retain drops, released fish or bugs separately.

Read **Roc’s Feather in Kokiri Shop**, **Require Child’s Wallet**, **Tycoon Wallet in Market Bazaar**, **Require Bombchu Bag**, **Fishing Pole in Zora Shop**, **Key Rings in Goron Shop** and **Skeleton Key in Kakariko Bazaar** as file indicators. [Check the actual purchase conditions](items.md).

### World Options

- **Witching Hour Darkness** starts off. Enable it to darken outdoor scenes around midnight. Use the clock to judge time indoors.
- **Adjust Day/Night Length** changes **Day Length** and **Night Length** independently, 1–720 real minutes apiece. Initial values use half the prior cycle rounded up, usually five each. Try a longer day for exploration. Frozen rooms stay frozen.
- **Stone of Gossip** starts off. Enable it and carry the Stone of Agony to read Gossip Stone hints.
- **Owl Flyaway Rupee** starts on. Shoot the departing owl with a pellet or arrow for one purple rupee on an eligible departure. It may fall out of reach.
- **Breakable Arrow Signs** starts off. Compare a sword tap with a spin. Use Zelda’s Lullaby to repair the sign or switch the option off. See [regional discoveries](secrets.md).

![Change the two phases separately where time runs.](media/3ee15328482b.jpg)

*Change the two phases separately where time runs.*

### Item Drops and Healing Items

Use **On (Vanilla)** for normal drops. **Off (Containers)** leaves enemy drops available, **Off (Enemies)** retains container drops and **Off (All)** blocks both eligible sources. The three Item Drops filters below are for play outside Shuffle and Randomizer.

| Row | Affected supplies |
|---|---|
| Rupee Drops | Green, blue, red, purple and gold |
| Ammo Drops | Arrows and Deku Seeds |
| Bundle Drops | Sticks, nuts, Bombs and Bombchus |

Under Healing Items set **Heart Drops** and **Magic Jar Drops** independently using the same four choices. An explicit choice takes priority over earlier settings. If you disable hearts, keep a reserve potion. If magic is scarce, adjust the jar amount before banning jars.

![Choose which source should stop giving a supply.](media/5abbd98a63d6.jpg)

*Choose which source should stop giving a supply.*

Choose Vanilla to restore the original effect for each row. Blue Potion has independent health and magic controls.

| Row | Original | Other choices |
|---|---|---|
| Recovery Heart | 1 heart | 2, 3, 4, 5, 10 or full |
| Red Potion | Full | 1, 2, 3, 4, 5 or 10 hearts |
| Blue Potion (Health) | Full | 1, 2, 3, 4, 5 or 10 hearts |
| Fairy (Bottled/Stray) | Full / 8 | 1, 2, 3, 4, 5 or 10 for both |
| Fairy Revival | Full | 1, 2, 3, 4, 5 or 10 hearts |
| Milk (Per Serving) | 5 hearts | 1, 2, 3, 4, 10 or full |
| Small Magic Jar | 12 | 10%, 25%, 50%, 75% or full |
| Large Magic Jar | 24 | 10%, 25%, 50%, 75% or full |
| Green Potion | Full | 10%, 25%, 50% or 75% |
| Blue Potion (Magic) | Full | 10%, 25%, 50% or 75% |

![Milk changes per serving. Check each potion separately.](media/6cab82fa4257.jpg)

*Milk changes per serving. Check each potion separately.*

### Interface Options and Audio Options

**Expanded Navi Quest Hints** starts with an original hint on each file. Close the textbox to alternate with tips. Native Rando-Relevant Navi Hints stay separate. Enable **Cycle HUD with Modifier 2**. Tap Modifier 2 once to hide counters, again to hide buttons too and a third time to restore everything. Both switches start off.

![Find the Modifier 2 setting in Interface Options.](media/afa78685fbea.jpg)

*Find the Modifier 2 setting in Interface Options.*

Open **Randomizer → Item Tracker → Toggle Item Tracker** where available. Check, Entrance and Hint trackers have their own pages. Avoid spoiler views if you want to explore unaided. Outside native Randomizer some area updates can share a save. Let writing finish. The Give All description refers to a restricted Save Editor feature and grants nothing during play.

**Separate Child/Adult Music** points to **Enhancements → Audio Editor**. Enable **Enable Child/Adult Music**, choose the era under **Music Settings For** and assign tracks. Gaps use shared tracks. Turn it off for one shared selection. Gregforce uses Enter Zelda with stock resources or Dungeon Appears with compatible Fanfare-Mix. A silent clip can’t demonstrate the sound.

### Quality of Life

Under Enhancements → Quality of Life, enable Targetable Gold Skulltula to lock on. With Easy Frame Advancing with Pause, keep Start held when unpausing for a single frame. Unrestricted Items relaxes location limits where allowed. Shield with Two-Handed Weapons permits guarding except with Deku Sticks.

### Settings → Presets

Back up your configuration before replacing it. Select the intended sections, read the choices and press **Apply**. With Enhancements selected, all three gameplay profiles set the Speed Modifier to 125%, enable Faster Swim Boosting, Breakable Arrow Signs and **Lose Rupees on Death**.

![Review the selected sections before applying a preset.](media/07d0a75c5e5f.jpg)

*Review the selected sections before applying a preset.*

| Preset | Pick it for |
|---|---|
| Mo’s OG+ | Four hearts, 150% health for enemies, size variation, dark midnight, faster chests and selected scene skips |
| Mo’s Nostalgia+ | The same heart and difficulty starting point with story scenes and regular chest timing |
| Mo’s Vanilla+ | Three hearts, normal enemy health and regular heart and magic drop settings |
| Mo’s Custom Settings | A separate merge of selected settings that replaces audio and cosmetics and leaves the speed multiplier alone |

OG+ and Nostalgia+ enable custom controls and three-hit sticks. Vanilla+ leaves both off. Reopen individual rows to customize after applying. For exact restoration use your own backup. Vanilla+ includes enhancements. No preset reassigns a seed or changes starting hearts retroactively.

See [controls](../CONTROLS.md), [presets](../PRESETS.md) and [known limits](../KNOWN-LIMITATIONS.md).

</details>

---

[All guides](../WALKTHROUGHS.md) · [Home](../../README.md)
