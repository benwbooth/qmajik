# Quik Majik Adventure player guide

![A fighter's original VGA map symbol](assets/player-guide/monsters/species-00-variant-01-fighter.svg)

This guide documents the native Rust **full-campaign edition** of **Quik Majik Adventure**. Its rules come from the checksum-exact 1991 DOS reconstruction, the translated gameplay source, typed catalogs, original `README.DOC`, and original VGA resources. The Rust edition supplies the missing campaign progression and ending while the DOS and modern C editions remain faithful historical builds. Deliberate differences are called out instead of being presented as recovered facts.

The exhaustive illustrated catalogs are separate so this guide remains readable:

- [All 487 item definitions](reference/items.md)
- [All 247 character and monster templates](reference/monsters.md)
- [All 73 learnable spells](reference/spells.md)
- [All map fixtures and terrain tiles](reference/map-symbols.md)

## The short version

You receive a level-one hero selected from seventeen playable classes, identified low-rank equipment, and the Touchstone needed for the main quest. You move one turn at a time, fight or negotiate with creatures, collect and identify items, manage hunger, cast spells from books, interact with doors and traps, recruit followers, and descend through a procedurally generated dungeon.

The goal is to recover one Sapphire from each dungeon depth 2 through 14, fasten all thirteen to the Touchstone, and wear the completed Touchstone to break the dungeon's curse. Stairs work in both directions, so the quest can be completed through ordinary play. See [The Sapphire quest and victory](#the-sapphire-quest-and-victory).

## Starting the game

For the native Rust build, run from the repository root:

```sh
nix develop path:. -c cargo run --release -p qmajik
```

The title sequence shows the dragon, the MajiK logo, and two information pages. Press any key when prompted. The blue menu offers four controls:

| Key | Title action |
|---|---|
| `d` | Cycle the selected difficulty through **Original**, **Story**, and **Balanced**. |
| `s` | Start a new quest using the displayed difficulty. |
| `l` | Load the saved quest, including its original difficulty and exact turn state. |
| `Esc` | Exit the game. |

**Original** is the default. It restores the recovered enemy population,
aggression, rank, and hero-regeneration formulas without restoring the
incomplete shareware bootstrap. A new quest therefore still begins with a
level-one hero at dungeon depth 1 and exactly 0 EPS, with working stairs,
obtainable Sapphires, saves, and the restored ending. **Story** and **Balanced**
remain available as explicit easier modes. An existing save retains the
difficulty stored when that quest was created.

The game then:

1. chooses one of seventeen playable human classes, including Rogue;
2. creates a level-one hero with zero EPS;
3. gives the hero one weapon, four pieces of armour, and ten general items;
4. rolls base item ranks 1 through 3, raises a family to its catalog minimum
   when necessary, and identifies every starting item;
5. adds the identified Touchstone quest shield;
6. creates the hero's spellbooks, class powers, hunger, and other persistent effects;
7. generates dungeon level 1; and
8. places the hero and begins the turn scheduler.

The full campaign deliberately starts gently, but it still uses the recovered combat, hunger, magic, and item-durability rules. Advance carefully rather than treating the opening floor as an action tutorial with no consequences.

## Reading the screen

The large left-hand area is the map. The native edition omits the decorative DOS page border on every screen so it cannot be mistaken for a wall, waste camera space, or flash during page transitions. Each map cell is an exact 20 by 23 pixel VGA tile. The same cell can hold several logical layers:

1. the floor or stone wall;
2. a cloud, pool, trap, door, container, or other fixture;
3. one or more loose items; and
4. a creature.

The renderer chooses the highest-priority visible layer. A symbol disappearing beneath a creature does not mean the item or fixture vanished.

![Stone wall](assets/player-guide/map/terrain-05-stone-wall.svg)
![Rubble](assets/player-guide/map/terrain-04-rubble.svg)

The side panel reports the currently focused creature, normally the hero. Its abbreviations are terse because the DOS renderer reserves only a narrow text column:

| Display | Meaning |
|---|---|
| `DunLev 1` | Current dungeon depth. This is not character level. Levels 1 and 2 have the special headings `Royal City` and `City Sewers`. |
| `HPS:n` | Current hit points. The compact side panel does not show the maximum; the `S` status screen provides fuller information. At zero or below, an actor dies. |
| `EPS:n` | Total accumulated **experience points**, initially zero. EPS is cumulative: advancement compares this total with the next threshold and does not spend it. See [Experience points](#experience-points). |
| `LEV:n` | Character level of the focused actor, initially 1 for the hero and capped at 30. Do not confuse this with `DunLev`. |
| `AC:n` | Effective armour class: the actor's base armour value plus active armour/power effects, including relevant equipment magic. In this game a larger protective value is better. Shields also participate in combat through their own interception rules. |
| `MANA:n` | Current spell mana, spent when a spell is successfully paid for. The compact panel does not show maximum mana. |
| `TIME:n` | The signed, wrapping scheduler clock used to order actor and effect events. It is game-turn timing, not a real-world time or the full day/month/year calendar. |

`EPS` can eventually become much larger than every other visible statistic without being corrupt. The level formula doubles early thresholds and later adds 262,144 at a time, so seven-digit totals are normal for an advanced character. A brand-new full-campaign hero should show `EPS:0`; the enormous starting value belongs only to the preserved historical demo rules.

The complete-level minimap sits below the statistics. One minimap pixel is one dungeon square: black is unexplored, blue is remembered walkable space, light gray is remembered wall, bright green is the hero, and the cyan rectangle is the part shown by the main camera. It uses remembered terrain only; it never exposes unseen creatures or objects.

The message panel at the bottom explains attacks, discoveries, item use, conditions, and failed commands. Read it carefully: many interactions consume a turn even when they fail.

The map remembers explored cells separately from currently visible cells. Darkness, walls, closed doors, smoke, blindness, invisibility, concealment, and creature senses all affect what is drawn. Detection and mapping spells can reveal information that ordinary sight cannot.

## Mouse reference

The native Rust edition adds mouse controls without changing the preserved DOS game:

| Gesture | What it does |
|---|---|
| Hover over a map cell | Outlines the exact dungeon cell under the pointer. The hit test follows the crisp nearest-neighbor image, so black letterbox borders are never part of the map. |
| Left-click a map cell | Walks toward that cell one game turn at a time. A keyboard command interrupts the walk immediately, and a blocked step ends it instead of repeatedly walking into the obstacle. |
| Left-click the minimap | Recenters the main camera on that dungeon square without moving the hero or spending a turn. Click the resulting main-map destination to walk there through the normal known-terrain pathfinder. |
| Drag the cyan minimap rectangle | Pans the main camera continuously while preserving the point where you grabbed the rectangle. |
| Right-click a map cell | Opens a clickable context menu. Every entry calls the same movement, examination, door, combat, inventory, status, save/load, options, or help routine as its keyboard equivalent. |
| Left-click a context-menu row | Chooses that action. Examine receives the clicked map cell directly; Operate, Kick, Bash, and Jump receive the clicked adjacent direction. |
| Click outside the menu or choose Cancel | Closes the menu without spending a turn. Right-clicking another cell moves the open menu to that cell. |
| Vertical two-finger scroll / mouse wheel | Pans the dungeon map vertically without moving the hero or spending a turn. |
| Horizontal two-finger scroll / mouse wheel | Pans the dungeon map horizontally without moving the hero or spending a turn. |
| Trackpad pinch | Zooms only the dungeon map continuously between 1x and 4x, keeping the map point beneath the cursor fixed. The default 2x scale has a light magnetic snap. The DOS font, status panel, and messages stay at their crisp 2x size. Ctrl+wheel is the desktop fallback when the window system reports a pinch as wheel input. |

The native UI starts and remains at 2x. Making the window larger reveals more dungeon area instead of enlarging the font. Map panning follows high-resolution wheel input pixel by pixel, while pinch zoom accepts non-integer map scales and briefly snaps to the preferred 2x scale as it crosses it; nearest-neighbor sampling keeps the original indexed pixels sharp.

## Keyboard reference

Commands are case-sensitive. Uppercase and lowercase letters can mean different things. `Esc` cancels most selectors and menus.

### Movement and time

| Key | Command | What it does |
|---|---|---|
| Arrow keys | Walk | Moves one square north, south, east, or west. Moving into a hostile creature attempts a melee attack. |
| `Home`, `Page Up`, `End`, `Page Down` | Walk diagonally | Moves northwest, northeast, southwest, or southeast. The numeric keypad diagonals map to the same directions. |
| `r` | Run | Prompts for a direction and repeatedly walks that way under the action scheduler. A collision, threat, or input can stop the run. |
| `.` | Wait | Rests for one turn and refreshes the information panel. |
| `Delete` | Wait | Rests for one turn without the period key's explicit interaction refresh. |
| Shift plus directional keypad/arrow input | Pan map | Moves the viewport without moving the hero. The recovered command pans in larger jumps. |
| `Insert` | Center map | Recenters the viewport on the hero. |
| `<` | Go upstairs | While standing on an upstairs fixture, restores the previous depth exactly as you left it and places the party at a downstairs fixture. Depth 1 is the upper boundary. |
| `>` | Go downstairs | While standing on a downstairs fixture, restores an already visited depth or generates a new one, then places the party at an upstairs fixture. |

Diagonal movement is real movement, not a viewport shortcut. Confusion can scramble a chosen direction into a random non-center direction.

Whenever a command asks for a direction, either press an arrow/corner key or left-click any visible map square in that direction. Right-click cancels the prompt, just like Escape.

### Information and interface

| Key | Command | What it does |
|---|---|---|
| `?` | Help | Opens the original command-summary screen. |
| `x` | Examine | Selects a map location and describes the visible creature, item, cloud, pool, floor, or wall there. |
| `S` | Status | Selects a creature and opens its stat/condition page when the hero knows enough about it. |
| `W` | Weight check | Selects a visible creature, reports its current carried weight, and reports its carrying capacity. |
| `n` | Name | Gives a selected visible monster or item a player-defined name. |
| `O` | Options | Opens display and gameplay options, including whether casting prompts for a level. |
| `v` | Save | Writes the complete quest to the native save slot without spending a turn. |
| `L` | Load | Replaces the current quest with the save slot and resumes at its exact scheduler and random-generator state without advancing the discarded turn. |
| `Q` | Quit | Prompts `Really Quit?(y/n)`. Only lowercase `y` confirms. |
| `Esc` | Cancel | Leaves the current prompt or menu where cancellation is supported. |

`W` is called “Weight check” by the original help screen. It is an appraisal command: capacity is effective strength times 10 plus 50 pounds.

### Save slot

The native Rust edition has one versioned binary save slot. Its default location is:

- `$XDG_DATA_HOME/qmajik/savegame.qms` when `XDG_DATA_HOME` is set; otherwise
- `$HOME/.local/share/qmajik/savegame.qms`.

Set `QMAJIK_SAVE_PATH` to choose another file, which is useful for portable installations and automated tests. Saving first writes a temporary sibling and then atomically replaces the slot. The `.qms` file begins with a `QMAJIKSV` signature and explicit format version followed by a bounded binary Serde/bincode payload; JSON save files are not accepted. The snapshot includes the active map, every previously visited floor, actors, items, effects, events, free lists, menus, party and deity state, current difficulty, mutable names, calendar, scheduler clock, and pseudo-random-generator state. Doors, dropped or collected objects, defeated monsters, explored cells, and other floor mutations therefore survive both stair travel and save/load. Version-two binary saves migrate on load; their currently active floor is retained, and visited-floor persistence begins as play continues. Immutable item, monster, spell, and menu catalogs remain embedded in the executable and are reconstructed while loading.

### Inventory and equipment

| Key | Command | What it does |
|---|---|---|
| `p` | Pick up | Takes an item from the current square. Empty hands are filled first; otherwise the item goes into the pack. |
| `P` | Put in pack | Moves a held item from a hand into the pack. |
| `g` | Get from pack | Selects a packed item and moves it into an available hand. |
| `i` | Inventory | Lists the pack without consuming a turn. |
| `e` | Equipment | Lists worn and held equipment without consuming a turn. |
| `w` | Wear | Selects an applicable packed or held item and equips it in its legal slot. |
| `T` | Take off | Removes worn equipment and returns it to a hand or pack when possible. |
| `d` | Drop | Places a selected held, worn, or packed item on the current square. |
| `t` | Throw | Selects an item and a target/direction, then sends the item through map cells until it hits something or reaches its destination. |
| `E` | Eat | Selects edible food, applies its use and shatter effects, and consumes one dose or item. |
| `q` | Quaff | Drinks from a fountain on the current square or consumes one dose of a potion. |
| `R` | Read scroll | Selects and reads a scroll. This command is absent from the original help page but is implemented. |
| `z` | Zap wand | Uses a held charged wand and its zap action. |
| `I` | Invoke | Invokes an applicable held item or innate ability. This command is also absent from the original help page. |

### Environment and physical actions

| Key | Command | What it does |
|---|---|---|
| `o` | Operate | Chooses a direction, then opens or closes an adjacent door, chest, or other operable fixture. |
| `s` | Search | Tests every adjacent cell for concealed items and traps. |
| `D` | Disarm | Selects a visible adjacent trap and attempts to remove its complete chained hazard effect. |
| `B` | Bash | Strikes an adjacent creature or object, using a shield if one is equipped and intact. |
| `k` | Kick | Kicks an adjacent creature or sends an item flying. Kicking can injure or unbalance the hero. |
| `j` | Jump | Chooses a direction and leaps a strength-dependent distance. A poor agility check shortens the jump. |

### Magic, religion, and social commands

| Key | Command | What it does |
|---|---|---|
| `c` | Cast | Selects a compatible spellbook, page, and spell, optionally chooses casting level, pays time and mana, and schedules the spell. |
| `C` | Commune | Prays to the hero's deity and optionally sacrifices an item for favour. |
| `H` | Hold parley | Selects a nearby intelligent creature and enters negotiation if temperament and conditions permit. |
| `Y` | Yell | Issues an order to a tamed follower. |

## Turns, speed, and action costs

Quik Majik is turn-based even though the cursor blinks and sound plays in real time. The game does not advance because the modern host's CPU is fast. It advances when an actor spends scheduled moves.

Every actor has a pace. Lower pace is generally faster. Walking, attacking, resting, using an item, praying, casting, and other actions add a pace-derived cost to the actor's stored moves. The scheduler repeatedly chooses actors and due events according to those totals. Temporary speed effects change effective pace, while agility and held-item weight influence attack-speed tiers.

This has several consequences:

- A “free” information command can inspect the world without advancing monsters.
- A failed physical action may still spend time if the hero genuinely attempted it.
- A menu cancellation usually spends no turn unless the action had already begun.
- Prayer is expensive: it costs three times current pace.
- Disarming costs twice current pace when the hero survives the attempt.
- Bash and kick charge roughly one third of a normal pace, plus the recovered rounding behavior.
- Casting charges the action's fixed action cost, not a generic one-turn cost.

The original has an overflow warning for effective pace above 27. If it appears, waiting for a temporary effect to expire is safer than accepting the death prompt.

## Characters and classes

The full campaign chooses one class uniformly from the seventeen entries below. Rogue's complete recovered template has been restored to the draw alongside the original sixteen choices. “Magic” identifies the spell library created for the hero. These are the actual level-one template values before equipment or temporary effects.

| Class | Magic | Hit dice | Base hit / damage / armour | Stealth | Development |
|---|---|---:|---:|---:|---|
| Fighter | None | 6d8+20 | 65 / 9 / 25 | 110 | Strength; the straightforward weapon specialist. |
| Thief | None | 6d8+20 | 65 / 5 / 40 | 175 | Agility; exceptional stealth and lock/trap utility. |
| Priest | Divine | 6d8+20 | 60 / 6 / 35 | 110 | Wisdom; prayer and divine spell specialist. |
| Mage | Arcane | 6d8+20 | 50 / 5 / 15 | 110 | Intelligence; broad arcane spell access. |
| Samurai | Arcane | 7d8+35 | 75 / 8 / 65 | 130 | Strength and intelligence; elite offence with arcane access. |
| Ranger | Arcane | 6d8+30 | 65 / 7 / 25 | 110 | Strength and intelligence; durable hybrid fighter-caster. |
| Paladin | Divine | 7d8+20 | 70 / 7 / 55 | 115 | Strength and wisdom; armoured divine fighter. |
| Knight | None | 6d8+20 | 65 / 9 / 35 | 110 | Strength; quick, heavily protected melee fighter. |
| Ninja | None | 7d8+20 | 75 / 7 / 55 | 120 | Strength and agility; high-stat stealth fighter. |
| Assassin | None | 6d8+20 | 70 / 9 / 35 | 110 | Strength and agility; accurate offensive specialist. |
| Bishop | Arcane and divine | 6d8+30 | 60 / 7 / 55 | 125 | Intelligence and wisdom; the only starting dual-tradition caster. |
| Druid | Divine | 7d8+20 | 60 / 6 / 45 | 115 | Wisdom; resilient divine caster. |
| Monk | Divine | 6d8+20 | 55 / 9 / 30 | 110 | Strength, wisdom, and agility; fast physical/divine hybrid. |
| Illusionist | Arcane | 6d8+20 | 50 / 5 / 35 | 110 | Intelligence; protected arcane specialist. |
| Necromancer | Arcane | 6d8+20 | 50 / 5 / 25 | 110 | Intelligence; death-oriented arcane specialist. |
| Alchemist | Arcane | 6d8+20 | 50 / 5 / 25 | 110 | Intelligence; item/transformation-oriented arcane specialist. |
| Rogue | None | 6d8+20 | 65 / 8 / 45 | 110 | General item specialist; a sturdy class restored from the complete catalog template. |

The bestiary also contains Master Fighter, Master Thief, Priestess, Cardinal, and other human templates that are monsters or non-player variants rather than starting classes. Their exact definitions appear at the start of the [monster and character reference](reference/monsters.md).

### The level-one starting hero

The hero is created at character level 1 with zero EPS. Character level is distinct from **dungeon level**, which also happens to begin at 1. Creation still uses the recovered actor factory, but level-one scaling adds no artificial attribute or hit-die bonus:

- base attributes, damage, to-hit, stealth, armour, shield, and pace begin at their class template values;
- maximum hit points are rolled from the class's listed hit dice;
- maximum mana starts at `1d4+4`, so two heroes of the same class need not begin identically; and
- later levels apply the recovered scaling and advancement rules normally.

These are the six **actual base attributes at level one**, before equipment, wounds, curses, blessings, hunger, or temporary effects:

| Class group | STR | DEX | CON | INT | WIS | CHA |
|---|---:|---:|---:|---:|---:|---:|
| Fighter, Priest, Mage, Ranger, Knight, Assassin, Monk, Illusionist, Necromancer, Alchemist, Rogue | 15 | 12 | 12 | 12 | 12 | 12 |
| Thief | 14 | 12 | 12 | 18 | 12 | 12 |
| Samurai | 22 | 30 | 15 | 15 | 15 | 15 |
| Paladin | 17 | 15 | 14 | 15 | 13 | 15 |
| Ninja | 17 | 13 | 15 | 19 | 15 | 15 |
| Bishop | 18 | 25 | 12 | 15 | 12 | 12 |
| Druid | 12 | 15 | 15 | 15 | 15 | 15 |

### Attributes

| Attribute | Main uses visible in the recovered rules |
|---|---|
| Strength | Carrying capacity (`STR x 10 + 50` pounds), jump power, held-item speed interaction, and many physical effects. |
| Dexterity/agility | Added directly to melee accuracy; also used by search, trap disarming, pickup mishaps, quaff handling, jumping, and attack speed. |
| Constitution | Controls the random hit-point gain at every level and is modified by durability effects. |
| Intelligence | Combines with dexterity for searching, controls arcane/non-priestly mana gains, affects spell learning, and determines whether a creature is intelligent enough to parley. |
| Wisdom | Controls mana gains for Monk, Priest, Druid, Paladin, and Bishop and is the main divine-development attribute. |
| Charisma | Adjusts appraisal and trade, parley outcomes, prices, gifts, and recruiting. It does not have a normal level-up growth roll. |

The source's actor template calls the second attribute `agility`; player-facing text calls it dexterity. They are the same stat slot.

### Derived statistics

- **Hit points** are rolled from the creature/class hit-dice template and then changed by levels and effects.
- **Mana** powers spells. Level gains increase maximum mana using wisdom for priestly classes and intelligence for the others.
- **To hit** supplies the base attack chance before weapons, dexterity, visibility, and target modifiers.
- **Damage** supplies base physical damage before weapon dice, enchantments, resistances, armour, and shields.
- **Armour** and **shield** mitigate attacks; equipment can add more protection and can itself deteriorate or break.
- **Stealth** interacts with perception and hidden attacks.
- **Seeing** is computed from senses and effects rather than stored as a simple base field.
- **Pace** feeds the scheduler; lower effective costs produce more frequent actions.

### Experience points

The side panel labels experience points **EPS**. A new hero starts at zero. When a non-follower dies, its template XP reward is added to the focused hero and the level check runs. Followers do not award their XP to the hero when they die. There is no separate quest-XP system.

Each class has a small base threshold. To compute the threshold for advancing from current level `L`, start with that base and repeat the following `L - 1` times: double values below 262,144; once the value reaches 262,144, add 262,144 instead. The check uses total accumulated EPS, not points earned since the last level.

| Classes | EPS required for the first promotion |
|---|---:|
| Rogue | 10 |
| Thief, Fighter | 20 |
| Priest, Druid | 25 |
| Mage, Illusionist, Necromancer, Alchemist | 35 |
| Ranger, Knight, Assassin, Ninja, Paladin | 45 |
| Monk, Bishop, Samurai | 50 |

Because ordinary human and monster rewards can exceed these small first thresholds, the first defeated opponent may grant more than one level. That is expected: the advancement loop keeps checking the cumulative EPS total until the hero reaches the first unmet threshold.

### What happens when a level is gained

The advancement loop repeats until the next threshold exceeds current EPS or level 30 is reached. Every gained level:

1. plays the rising level sound and reports the new level;
2. permanently adds `floor(random 1..attribute / 5) + 1` maximum mana, using wisdom for Monk, Priest, Druid, Paladin, and Bishop, and intelligence for everyone else;
3. independently gives each class-favoured attribute a 25% chance to rise by one;
4. permanently adds `floor(random 1..CON / 5) + 1` maximum hit points; and
5. gives constitution a 25% chance to rise for strength-developing classes, or a 10% chance for the others.

The class-favoured attributes are the ones listed in the class table. Charisma never receives a normal advancement roll. Current HP and mana are not refilled by this routine: it raises their maxima. Level 30 is the hard ceiling used by creature creation, casting-level input, and advancement.

## Combat

Walking into a hostile creature is the ordinary melee command. Monsters use the same core attack resolution.

For a non-helpless target, the hit chance begins with effective to-hit and then:

1. adds the to-hit roll supplied by each distinct held weapon;
2. adds the attacker's effective dexterity;
3. subtracts the target's effective dexterity;
4. applies target, visibility, airborne, and other effect modifiers; and
5. clamps the ordinary result to a 6% minimum and 95% maximum.

An attacker the target cannot see receives an advantage. Flying targets are harder to hit. Sleeping targets wake when attacked and enter hunting behavior. Whether the blow connects is separate from damage: weapon damage rolls, base damage, material reactions, resistances, armour, and shields are applied afterward.

### Shields, bashing, and durability

An intact shield can intercept attacks and makes `B` a shield bash. Bashing a creature can damage both the target and the basher; bashing an object reduces its quality and can break a lock. The recovered DOS rule subtracts from an unsigned quality byte, including its original wraparound quirk.

Acid and other hazards can reduce item quality. Some weapons crumble, potions shatter, and shields can become broken. A high listed value does not make an item indestructible.

### Ranged attacks

Thrown and kicked items travel cell by cell. Impact damage uses the item's secondary damage definition when present; otherwise bulk contributes a small default impact. Impact effects can trigger on the struck creature, and fragile items may shatter. Terrain, blocking effects, and creatures stop flight.

### Tactical advice

- Fight in doorways or narrow approaches so fewer enemies can surround you.
- Search before entering suspicious rooms; a discovered trap can be disarmed, while an undiscovered one simply triggers.
- Use darkness, smoke, invisibility, and line-of-sight denial deliberately. They change accuracy as well as display.
- Do not assume a stationary creature is harmless. It may be asleep, unaware, held, or waiting in the scheduler.
- Check a creature with `S` before committing if you have enough knowledge to reveal its statistics.
- Keep a hand free when exploring. Pickup, drinking, and equipment changes become more awkward when both hands are occupied.

## Items, inventory, and equipment

Every physical item has a class, family, variant, level, quality, appearance, grade, flags, and a chain of effects. The readable name may be incomplete until the item is appraised or identified. A generated copy can receive enchantments and property groups beyond the base variant shown in the catalog.

### Hands, pack, and slots

The hero has sixteen equipment slots, including right hand, left hand, and shield arm. Two-handed items occupy both hands through one shared item identity. Wearable categories route to legal body slots; if that slot is occupied, the game asks you to remove the current item first.

The pack accepts up to fifty logical top-level groups. Chained parts of one logical object and items inside a pile/container do not each count as separate top-level pack entries. Compatible stackable items merge quantities automatically.

Pickup behavior is convenient but important:

- a one-handed item enters the right hand, then left hand, then pack;
- a two-handed item enters both hands only if both are empty;
- an item too bulky to carry is refused;
- flying or levitating actors cannot reach the floor;
- darkness can turn pickup into a wasted turn spent groping; and
- if the pack is full, the item falls back to the ground.

Carried weight is the sum of item grade times stack quantity, plus effect-based inventory weight. Effective carrying capacity is `strength × 10 + 50` pounds. `W` can inspect both values for a visible target.

### Curses and fastening

Some equipped items are cursed or otherwise fastened. A take-off, exchange, sacrifice, or hand-clearing command can invoke the item's fastening effect and fail. Do not wear unknown equipment casually when you lack remove-curse magic.

### Identification and appraisal

The starting items are identified, but later items may show only an appearance or generic family. Identification magic reveals true properties. Appraisal begins from base value, adds value for generated magical properties, and applies charisma-related adjustments. Coins multiply their denomination by quantity.

### Item families

The game defines corpses, general jewellery and tools, weapons, armour, restricted magic, secondary weapon/armour tables, treasure, traps, and terrain fixtures. The [complete item reference](reference/items.md) includes every variant, generation rank, grade, value, definition rolls, property choices, and exact symbol.

## Hunger and food

The hero and tamed followers have a fullness counter. It decreases probabilistically as their action phases pass.

| Fullness | Result |
|---:|---|
| 100 or more | No hunger warning. |
| 60-99 | Occasional “hungry” warning. |
| 40-59 | Occasional “very hungry” warning. |
| 10-39 | Famished; repeated checks can add weakness and strength penalties. |
| Below 10 | Loses hit points and can starve to death. |
| Above 400 | Stuffed. |
| Above 500 | Bloated; overeating applies a pace penalty until fullness returns to 40-450. |
| Above 600 | Choking risk; there is a 40% fatal check before the food is coughed up. |

Food's primary fixed definition is its nutrition. `E` consumes one unit from a stack when possible. Eating to solve immediate starvation is sensible; eating far beyond 400 is dangerous.

## Spellcasting

Spells are action definitions stored on pages chained inside spellbooks. Arcane and divine books have separate traditions, though many spells appear in both lists.

To cast with `c`, the actor must:

- belong to a class with a casting tradition;
- carry a compatible spellbook in the pack;
- have a page containing the spell;
- be able to see and have enough light to read;
- not be blind, confused, flying, or otherwise action-blocked; and
- have enough mana.

The menu first chooses a book when more than one is available, then a page, then a spell. If **prompt for spell level** is enabled in options, the game asks for a cast level and accepts values from 1 through 30; otherwise it uses the actor's current level.

Trying a spell above the class's current spell capability causes a headache effect and spends the headache action's time. A normal attempt charges the spell's action cost. If mana is insufficient, the attempt still consumed that time. Once mana is paid, a silencing field can still prevent the spell. Successful casting schedules a completion event rather than resolving as an uninterruptible menu action.

Spell level capability is based on character level in bands of three. The interface's suggested minimum for a spell of level `L` is `(L - 1) × 3 + 1`.

The [spell reference](reference/spells.md) lists every arcane and divine spell with mana, action cost, target handling, duration data, status text, and its exact in-game effect glyph.

### Useful spell planning

- Detection and magic mapping are cheap ways to reduce blind exploration.
- Carry cure poison, remove fear, cure blindness, or a comparable escape plan before relying on damage spells.
- Area effects can control groups but also persist on map cells. Treat clouds, pools, fire, cold, and lightning as terrain after casting.
- Light and darkness are item effects; the enchanted item can move with its carrier.
- Flight is powerful but prevents several ground interactions, including pickup, operating fixtures, disarming, bashing, kicking, jumping, and casting another spell while still flying.
- Transcription and spell weaving manipulate the spell/effect system rather than simply dealing damage. Use them only with books and pages you can afford to alter.

## Gods, prayer, and sacrifice

There are nine deities. The hero record stores one deity affiliation, and the world tracks favour for each deity plus which deity currently controls events.

`C` kneels and prays to the hero's deity, then asks whether to sacrifice an item. A sacrifice:

1. selects an item;
2. checks whether a held item is cursed or fastened;
3. calculates value from the base item and magical properties;
4. removes the item in a puff of blue smoke; and
5. converts value into a possible favour increase.

Very low-value sacrifices are explicitly penalized. Each magical property adds 500 to the sacrifice calculation, and each 500 points of value contributes to favour. The final favour gain succeeds on 18 of 20 random results. Favour is capped at 100. Priestly classes gain additional favour from level and are told the controlling deity and their deity's current mood.

Prayer costs three times the actor's current pace, so praying beside a hostile creature is usually a mistake. A cursed held sacrifice can produce “A POX ON YOU!!!” without giving the intended benefit.

## Parley, shops, and followers

`H` selects a nearby creature. Parley fails if the target is too far away, always hostile, temperamentally incompatible, unable to hear because of silence, or too unintelligent. A valid target opens one of two menus.

Ordinary parley actions are:

- `a` - launch a sneak attack;
- `g` - give an item or coins;
- `w` - wheedle for spare change;
- `r` - attempt a ripoff; and
- `i` - ask for information.

Shopkeepers also offer:

- `b` - buy;
- `s` - sell; and
- `c` - check credit.

The target's disposition ranges from hostile through neutral to cooperative/beneficent. Gifts can improve it, failed manipulation can worsen it, and a sufficiently angry monster breaks off and may receive a free attack. Intelligence, charisma, relative level, value, and random rolls all participate. Shop prices and appraisal are sensitive to charisma.

Some suitable creatures can become followers through parley or taming magic. The party collector supports the hero plus a bounded set of followers. Followers carry their own hunger, movement, effects, equipment, and event records. `Y` issues follower orders. Group teleportation and level transit preserve the collected party together.

### Social strategy

- Do not open with a ripoff against a neutral creature you still need as a shopkeeper or source of information.
- High charisma improves several economic and social calculations at once.
- A modest gift can be cheaper than a fight, particularly against a stronger intelligent creature.
- Feed followers. Their hunger is simulated, and a starving tame monster can die or break its bond.
- Silence prevents hostile spellcasting, but it also prevents parley.

## Doors, containers, traps, and searching

`o` works on an adjacent visible operable object. A creature standing in the target square blocks operation. If several objects are present, the game asks which openable/closable one you mean.

Closed doors and containers carry a closed-container effect. Locks are separate effects. The game recognizes held lock tools, and thief-like classes receive special lock-opening treatment. Opening or closing a door marks the map square dirty because the object's visibility and line-of-sight behavior changed.

`s` examines all eight neighboring cells. For each cell containing items, a successful search roll compares a 1-100 result against effective dexterity plus effective intelligence. Success removes concealment from every hidden item in that cell and redraws it.

`D` considers only visible adjacent items with a hazard effect. Success requires a 1-100 roll below twice effective dexterity. On success, the complete chained hazard run is detached. On failure, the trap's map-field trigger runs, followed by its post-trigger effect if the actor survives. The attempt costs twice normal pace.

The [map symbol reference](reference/map-symbols.md) shows every door, trap family, fixture, floor variation, rubble tile, and wall tile.

## Physical problem solving

Several commands overlap intentionally:

- **Operate** is precise and safe for known doors and containers.
- **Bash** damages a creature or object's quality and may break a lock, but can hurt the hero or shield.
- **Kick** attacks a creature or launches any visible, uncontained floor object in the chosen direction. Doors are floor-object records too, so the original C game really does let a kick tear a door from its square and send it sliding until flight meets an obstacle. Use **Operate** when the intent is merely to open or close it. Balance and self-injury checks also make kicking unreliable.
- **Jump** crosses multiple cells according to strength, reduced by failed agility checks, but can cause tiredness.
- **Throw** uses an inventory item as a projectile and can trigger its impact/shatter effects.
- **Tunnelling** magic or a digging tool can solve terrain problems that doors cannot.

Use the least destructive command that solves the problem. Containers can hold valuable chains of items; destroying or launching the wrong object may scatter or ruin them.

## Conditions and resistances

Actors can be asleep, hunting, casting, confused, hidden, gone, flying, levitating, held, blind, blessed, cursed, poisoned, afraid, stunned, paralyzed, invisible, tired, and more. The status screen combines state bits, mode bits, and effect records into readable condition words.

Important interactions include:

- **Confusion** randomizes movement and blocks or complicates casting, quaffing, and disarming.
- **Blindness/darkness** limits targeting, inspection, pickup, and spellbook reading.
- **Flight** changes accuracy and blocks ground-contact commands.
- **Levitation** blocks several ground-contact commands but is distinct from flight in other handlers.
- **Invisibility/hidden state** changes perception and grants unseen-attacker advantages.
- **Poison, fire, cold, acid, gas, and fields** have separate resistance effects.
- **Fear** can force fleeing; remove-fear magic removes it.
- **Paralysis, stun, and holding effects** interfere with action scheduling.
- **Curses** can invert or fasten item behavior.

Do not infer an effect solely from colour. Use `S`, identify magic, message text, and the catalog name when available.

## Dungeon generation and exploration

Each dungeon floor is a 100-by-50 grid. In the recovered coordinate system,
the 100 **rows run horizontally** and the 50 **columns run vertically**, the
opposite of the convention used by most modern graphics code. Generation
combines rooms or buildings, corridors, walls, rubble/floor variants, doors,
objects, traps, fields, and a depth-scaled actor population. The Rust campaign
intentionally changes a few population parameters, so exact seeded frame
parity with the historical ports is not expected after starting play.

Creature and item generation use rank/depth data. Deeper levels admit stronger definitions and richer objects. Difficulty changes only the deliberate native population and hero-recovery tuning:

| Difficulty | Population target | Caps (normal / scattered) | Ordinary hunters | Generation rank | Bands begin after | Band followers hunting | Hero HP/MP regeneration |
|---|---:|---:|---:|---:|---:|---:|---:|
| Story | `depth + 5` | 24 / 16 | 30% | `depth / 4 + 1` | depth 18 | 20% | 20% per due tick |
| Balanced | `floor(depth * 7 / 4) + 8` | 29 / 19 | 47.5% | `depth / 3 + 1` | depth 27 | 30% | 10% per due tick |
| Original | `depth * 2 + 8` | 30 / 20 | 50% | `depth / 3 + 1` | depth 30 | 30% | 10% per due tick |

Monsters use the recovered 10% regeneration check on every preset. Original restores the exact recovered constants but retains the completed campaign content; Story preserves the gentler curve first used by the restored edition. Balanced uses a 1.75x depth curve and 47.5% initial hunter chance: a deliberate half-step from the earlier Balanced setting toward Original, while its lower caps still prevent it from becoming the recovered population curve.

### How a dungeon floor is generated

The generator is a sequence of passes over semantic map cells, not a picture
generator. A cell independently owns base terrain, a chain of floor objects, an
optional actor, a chain of field effects, and remembered display state. The VGA
renderer chooses a picture only after those gameplay records exist.

The generator's random primitive is a one-based die: `random_below(20)` returns
1 through 20, not 0 through 19. Consequently, a test such as `roll < 3` accepts
only 1 and 2. This detail matters when reading the recovered probabilities.

At a high level, a first visit performs these stages:

```text
erase the old grid and choose one rubble picture
choose and carve one of three layout families
normalize temporary carving states into final floor and wall terrain
add ordinary objects and any layout-specific fields or hoards
populate monsters according to the selected difficulty
place two upstairs and two downstairs fixtures
place the depth's campaign Sapphire, when depth is 2 through 14
plant the party on the required entrance or return staircase
```

The layout family is selected with two sequential d20 rolls:

| Layout family | Selection | Overall chance | Character |
|---|---|---:|---|
| Structured settlement | First d20 is 1-2 | 10% | Open ground divided by regular buildings and guaranteed access points. |
| Corridor web | First roll fails, second d20 is 1-2 | 9% | Random point-to-point corridors cut through a solid map. |
| Varied dungeon | Both rare-layout checks fail | 81% | A connected maze or vein substrate overlaid with irregular rooms. |

The corridor web is 9%, rather than 10%, because its roll occurs only after
the 10% settlement check has failed: 10% of the remaining 90% is 9%. The varied dungeon is
the remaining 81%.

#### Temporary terrain states

Generation begins by razing all 5,000 cells to the uncarved `WALLED` state and
releasing any actor, item, or effect lists left by the previous active map.
Carving routines then use four semantic states:

| Working state | Meaning during generation | Final meaning |
|---|---|---|
| `WALLED` | Uncarved solid material | Ordinary wall after generation. |
| `PLAIN` | Newly reset or carved open cell | Converted to ordinary floor. |
| `OCCUPIED` / `FLOOR` | Open cell already claimed by a path or connected region | Ordinary floor; the two names intentionally share one recovered value. |
| `WALL` | Explicit carved wall, pillar, or border marker | Interior cells become ordinary wall; the outer ring remains the hard boundary. |

The names reflect the generator's recovered working states, not four terrain
tiles that the player can distinguish. Closing passes fold `PLAIN` into floor
and interior `WALL` into the normal wall state.

#### Structured settlement layout

The settlement first floods the interior open and restores the outer border.
It then walks a four-by-nine lattice whose anchors are ten cells apart:

- Where two horizontal blocks remain, a d10 result of 1-5 builds a 20-by-10
  structure and consumes both blocks. It has a 35% chance to contain a 6-by-6
  building, which in turn has a 60% chance to be paired with another small
  building in the adjacent block.
- Otherwise a block has a 75% chance to receive a 10-by-10 building and an
  independent 35% chance to receive a 6-by-6 building.
- The small building contains a depth-scaled hoard at its centre.
- Every building wall rolls for doors. If a square or large structure makes no
  door candidate, fallback doors are placed at wall midpoints. A small building
  receives a midpoint fallback when required.

This family skips the ordinary loose-item stocking pass, although building
hoards, stairs, quest objects, and creature loot still exist. Its actor pass
chooses one eligible creature family for the floor and varies templates within
that family according to generation rank.

#### Corridor-web layout

The corridor web retains the solid razed map and joins `depth + 10` pairs of
random interior coordinates. Each connector advances one cell at a time along
the longer remaining axis, producing a recovered integer line rather than a
modern pathfinder route. Carving starts when the line first enters solid
material. The pass recognizes wall-flanked choke points and can furnish them
with door objects; deeper floors make incidental doors much rarer. One path in
twenty also throws short side "sparks" that roughen the corridor edge.

After the paths are normalized, this family receives ordinary item stocking.
Like the settlement, its actor pass reuses one eligible creature family across
the level.

#### Varied-dungeon layout

The common layout has the most elaborate construction pipeline.

1. **Build a connected substrate.** An equal d4 chooses one of four walkers:
   a bouncing corridor maze, a self-avoiding rook-direction vein, a
   self-avoiding diagonal vein, or a self-avoiding eight-direction vein. The
   bouncing walker has a budget of 30 times the depth, plus 10 steps, and starts
   at coordinate (1, 25). A vein has 50 times the depth, plus 100 attempts, and starts at the
   map centre (50, 25). Veins change direction on three rolls in ten; after 17
   blocked attempts they relocate to an existing open cell and continue.
2. **Plan rooms.** The generator makes 11-30 draws into a five-by-eight room
   lattice. Duplicate draws collapse, so the number of actual rooms can be
   smaller. The lattice keeps room centres away from the boundary and spreads
   them across the full 100-by-50 floor.
3. **Carve one shape per planned room.** A d9 selects the shape. At depths 1-7,
   the ninth result falls back to the wide circular room; from depth 8 onward
   it becomes a stocked enclosure.

| d9 | Room operation |
|---:|---|
| 1 | Rectangle with independently rolled edges; deeper floors may leave random pillars. |
| 2 | Wide circular blast, usually radius 4-9 but radius 10-19 on one roll in twenty. |
| 3 | Circular room with a smaller solid inner disk. |
| 4 | Bent directional corridor or wedge made from repeated cross-sections. |
| 5 | Irregular rectangle whose second pass leaves a smaller solid block. |
| 6 | Cross- or X-shaped spoke room, sometimes with short random side sparks. |
| 7 | Four right-angled corridor arms plus a depth-scaled hoard at the centre. |
| 8 | Compact circular room, radius 3-6. |
| 9 | From depth 8: an 11-by-11 enclosure with seven shop-stock objects and a generated cell entity. |

4. **Repair connectivity.** Every room operation reports whether it touched
   the existing open substrate. If none did, the first planned room is joined
   to a randomly selected substrate cell. Every remaining isolated room is
   then connected to the nearest already connected room by Manhattan distance.
   These joining corridors use the same choke-point door rules as the corridor
   web.
5. **Apply deep-floor modifiers.** Past depth 20, selected room cells receive
   negative light records whose strength increases by depth band. Past depth
   10, three results in forty enable the rare floor-scatter mode: 25 open cells
   receive chained map-field, position, and upkeep records. Past depth 20,
   nine results in twenty also attach a generated cell entity to each such
   field. The scatter flag selects the lower monster-population cap shown in
   the difficulty table.
6. **Normalize.** Temporary carved floor and interior wall markers become the
   ordinary terrain states used by movement, sight, and rendering.

The connectivity pass guarantees that every planned varied-layout room joins
the initial connected substrate. It is a structural connectivity repair, not
a proof that every tactical situation is safe: doors, monsters, fields,
darkness, and player-created changes still affect a route during play.

#### Objects, monsters, stairs, and quest placement

The two non-settlement layouts next run the recovered loose-item stocker. Its
nominal iteration target is eight times the depth, plus 10, with the recovered maximum guard
at 40. Shallow floors favour ordinary equipment and can force useful light or
cover items; deeper floors broaden the class mix. Item power is based on a d8
plus three-fifths of the depth (rounded down), minus 4; the ordinary manufacturing code then chooses
the variant, quality, enchantments, properties, quantity, blessing, or curse.
Some objects become the visible anchor of a pile, and an increasing depth
chance conceals a new pile beneath rubble or a wall-like appearance.

Monster generation happens after item generation. The difficulty table above
defines its population curve, caps, hunter chance, and generation rank. The
varied layout rolls a creature family for each ordinary monster; the two rare
layouts reuse one family. On sufficiently deep floors, a high-ranked monster
can become a band leader with up to ten nearby followers. Followers may be
seeded asleep or hunting, and the final follower causes a hoard to be dropped
at the leader's location.

Finally, every first-time floor receives two upstairs and two downstairs
objects on passable, unoccupied cells. They are real floor objects rather than
special terrain codes, which is why object operation and collision rules also
matter around doors and fixtures. Depths 2-14 additionally receive one
identified Sapphire, subject to the campaign-wide check that prevents duplicate
quest rewards.

#### Randomness, revisiting, and saved games

World generation is deterministic only from the **complete** pseudo-random
generator state and the exact sequence of draws. The game does not derive an
independent seed from a dungeon depth, so regenerating depth 3 later from only
the original quest seed would not necessarily reproduce the old depth 3.

The Rust campaign therefore does not regenerate visited floors. Stair travel
parks the exact map, actors, items, effects, events, rubble choice, and scatter
mode for the departing depth. Returning restores that snapshot and lands the
party on the same row-major stair ordinal leading back. Scheduler deadlines are
shifted by the time spent away, so an inactive floor is frozen rather than
running monsters and hazards off screen. The binary save includes both the RNG
state and every parked floor, preserving the same rule across program restarts.

Treat each descent as an expedition:

- establish a safe area;
- map nearby corridors before spending scarce resources;
- locate food, healing, and an escape route around strong enemies;
- search doors, room edges, and fixture-heavy cells;
- avoid filling the pack with low-grade clutter;
- use parley and followers to extend survival rather than fighting everything; and
- recover the depth's Sapphire before moving farther down.

## The Sapphire quest and victory

The reconstructed executable preserved the shape of a victory condition but not an obtainable anchor or a working route through the dungeon. The Rust campaign completes that design with ordinary semantic game objects:

1. A new hero receives an identified **Touchstone**, represented by a dependable small shield with an explicit quest role.
2. Dungeon depths 2 through 14 each contain one identified **Sapphire**.
3. Wear the Touchstone with `w`; it occupies the shield arm.
4. Pick up each Sapphire and use `w` on it. Its fastener property attaches it to the worn Touchstone rather than occupying another equipment slot.
5. Once the chain holds all thirteen Sapphires, the dungeon's curse breaks and the game presents the completed-campaign ending.

![Shield/touchstone family](assets/player-guide/items/class-03-kind-03-shield.svg)
![Gem family](assets/player-guide/items/class-07-kind-01-gem.svg)

Sapphires are deliberately separate, non-stackable fastener items. The Touchstone can hold thirteen followers; ordinary fastener anchors retain the recovered seven-follower limit. The validator checks semantic identities, not a magic shield variant number: the root must have the `Touchstone` quest role and every follower must be a Sapphire. Because the recovered rules have no replacement command for the missing commercial anchor, the Touchstone cannot be sold or sacrificed and ignores ordinary shield wear, corrosion, collision damage, and shattering.

The native `v` and `L` commands make this a multi-session campaign. Each quest depth supplies its Sapphire only when that floor is first generated; later stair travel restores the same floor instead of manufacturing another copy. The live total therefore cannot exceed the cumulative allowance, and the intended route supplies exactly one on each of thirteen consecutive depths.

## Survival strategy

### Opening turns

1. Press `e`, `i`, and `S` on yourself to understand the random class and loadout.
2. Locate the Touchstone in the starting pack and wear it when you can spare the shield arm.
3. Keep the best weapon accessible and make sure a two-handed choice is actually worth losing the second hand.
4. Identify healing, food, ranged, detection, and escape resources before moving far.
5. Search the starting area and inspect nearby fixtures.
6. Avoid waking or engaging multiple creatures until you know their strength.

### Resource priorities

1. **Immediate survival:** healing, poison resistance/cure, food, and a workable weapon.
2. **Information:** magic mapping, monster detection, trap detection, true sight, and identify item.
3. **Action economy:** speed without pushing pace into the recovered over-27 warning, plus light enough to avoid wasted commands.
4. **Control:** paralysis, smoke, phase door, teleportation, fear removal, and followers.
5. **Value:** coins, enchantments, and trade goods only after weight and pack space are secure.

### Fighting safely

- Pull one monster toward a doorway rather than stepping into an open group.
- Strike sleeping or unaware enemies only when the unseen-attack advantage outweighs waking them.
- Use `r` for empty corridors, not unexplored rooms.
- Let hazards damage enemies when resistance and position favor you.
- Keep mana for escape and cures; pure damage is replaceable with weapons, while blindness or poison can end a run.
- If a monster is intelligent and not furious, try `H` before committing to a dangerous fight.

### Inventory discipline

- Stack compatible consumables and coins.
- Drop low-grade heavy items before capacity problems compound.
- Do not wear an unknown item merely because its family looks valuable.
- Preserve scrolls and wands for situations where their range or timing matters.
- Keep food in the pack but watch fullness before eating multiple large items.
- Keep a lock tool in hand before operating a locked door; keep a combat hand available afterward.

### Magic discipline

- Cast detection before area damage when unexplored cells may contain useful items or neutral creatures.
- Do not begin a long cast where a nearby attacker can reach you first.
- Leave silence fields before casting, praying socially, or attempting parley.
- Remember that the mana check and silence check occur after action time is charged.
- Treat summoned and tamed creatures as dependents: position, feed, and order them.

## Complete illustrated references

The following generated pages are part of this manual and are regenerated from the same typed catalogs used by the game:

- [Item table](reference/items.md): 487 rows across ten item classes.
- [Monster table](reference/monsters.md): 247 templates, including hero classes and townspeople.
- [Spell table](reference/spells.md): 73 unique arcane/divine actions plus both menu orderings.
- [Map table](reference/map-symbols.md): every fixture family and all six VGA terrain images.

The illustrations are not redrawn approximations. They are decoded from the original `VGAPIC` and `VGATERR` files through the same character-to-picture mapping and EGA palette used by the game.

## Documentation provenance

Rules in this guide come from the translated modules that implement input, commands, inventory, combat, actors, effects, deities, map generation, status, and victory. Generated numeric tables come directly from `item_catalog()`, `bestiary_catalog()`, and `type_catalog()`. Historical boundaries such as the demo's depth-75 start and broken stairs are established by the checksum-exact DOS source and original `README.DOC`; the level-one campaign, quest distribution, balance curve, working stairs, and ending are deliberate Rust-edition restorations kept separate from that source.
