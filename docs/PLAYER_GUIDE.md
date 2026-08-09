# Quik Majik Adventure player guide

![A fighter's original VGA map symbol](assets/player-guide/monsters/species-00-variant-01-fighter.svg)

This guide documents the 1991 shareware release of **Quik Majik Adventure** and the behavior preserved by this repository's DOS, modern C, and native Rust builds. It is based on the recovered gameplay source, typed catalogs, original `README.DOC`, and the original VGA resources. Where the recovered program contains a bug or unfinished feature, the guide says so instead of inventing a rule.

The exhaustive illustrated catalogs are separate so this guide remains readable:

- [All 487 item definitions](reference/items.md)
- [All 247 character and monster templates](reference/monsters.md)
- [All 73 learnable spells](reference/spells.md)
- [All map fixtures and terrain tiles](reference/map-symbols.md)

## The short version

You receive a randomly selected hero from sixteen playable classes, a set of identified high-level equipment, and a procedurally generated dungeon level. You move one turn at a time, fight or negotiate with creatures, collect and identify items, manage hunger, cast spells from books, interact with doors and traps, recruit followers, and survive for as long as possible.

This release is explicitly a shareware “mini-adventure.” It starts on dungeon level 75, does not expose character saving, and both stair commands report that the stairs are broken. The recovered executable contains a victory check, but the required anchor item is not produced by the ordinary item catalog. See [Victory, ending, and the shareware boundary](#victory-ending-and-the-shareware-boundary) for the exact rule and limitation.

## Starting the game

For the native Rust build, run from the repository root:

```sh
nix develop path:. -c cargo run --release -p qmajik
```

The title sequence shows the dragon, the MajiK logo, and two information pages. Press any key when prompted. On the blue menu, press `s` to start. `Esc` exits from the new-game menu.

The game then:

1. chooses one of sixteen playable human classes;
2. creates a level-20 hero;
3. gives the hero one weapon, four pieces of armour, and ten general items;
4. identifies the starting equipment;
5. creates the hero's spellbooks, class powers, hunger, and other persistent effects;
6. generates dungeon level 75; and
7. places the hero and begins the turn scheduler.

The original shareware documentation warns, accurately, that “you may not survive very long.”

## Reading the screen

The large bordered area is the map. Each map cell is an exact 20 by 23 pixel VGA tile. The same cell can hold several logical layers:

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
| `DunLev 75` | Current dungeon depth. This is not character level. Levels 1 and 2 have the special headings `Royal City` and `City Sewers`; the shareware adventure starts at dungeon level 75. |
| `HPS:n` | Current hit points. The compact side panel does not show the maximum; the `S` status screen provides fuller information. At zero or below, an actor dies. |
| `EPS:n` | Total accumulated experience points. The acronym means **experience points**. The number is huge at the start because the supplied level-20 hero is seeded with 2,916,352 EPS. See [Experience points](#experience-points). |
| `LEV:n` | Character level of the focused actor, initially 20 for the hero and capped at 30. Do not confuse this with `DunLev`. |
| `AC:n` | Effective armour class: the actor's base armour value plus active armour/power effects, including relevant equipment magic. In this game a larger protective value is better. Shields also participate in combat through their own interception rules. |
| `MANA:n` | Current spell mana, spent when a spell is successfully paid for. The compact panel does not show maximum mana. |
| `TIME:n` | The signed, wrapping scheduler clock used to order actor and effect events. It is game-turn timing, not a real-world time or the full day/month/year calendar. |

`EPS` can therefore be much larger than every other visible statistic without being corrupt. The level formula doubles early thresholds and later adds 262,144 at a time, so seven-digit totals are normal for an advanced character. The shareware setup deliberately gives its high-level sample hero a correspondingly large banked total.

The message panel at the bottom explains attacks, discoveries, item use, conditions, and failed commands. Read it carefully: many interactions consume a turn even when they fail.

The map remembers explored cells separately from currently visible cells. Darkness, walls, closed doors, smoke, blindness, invisibility, concealment, and creature senses all affect what is drawn. Detection and mapping spells can reveal information that ordinary sight cannot.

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
| `<` | Go upstairs | Present in the interface, but this shareware build says “these stairs are broken!” |
| `>` | Go downstairs | Present in the interface, but this shareware build says “these stairs are broken!” |

Diagonal movement is real movement, not a viewport shortcut. Confusion can scramble a chosen direction into a random non-center direction.

### Information and interface

| Key | Command | What it does |
|---|---|---|
| `?` | Help | Opens the original command-summary screen. |
| `x` | Examine | Selects a map location and describes the visible creature, item, cloud, pool, floor, or wall there. |
| `S` | Status | Selects a creature and opens its stat/condition page when the hero knows enough about it. |
| `W` | Weight check | Selects a visible creature, reports its current carried weight, and reports its carrying capacity. |
| `n` | Name | Gives a selected visible monster or item a player-defined name. |
| `O` | Options | Opens display and gameplay options, including whether casting prompts for a level. |
| `Q` | Quit | Prompts `Really Quit?(y/n)`. Only lowercase `y` confirms. |
| `Esc` | Cancel | Leaves the current prompt or menu where cancellation is supported. |

`W` is called “Weight check” by the original help screen. It is an appraisal command: capacity is effective strength times 10 plus 50 pounds.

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

The shareware start chooses one class uniformly from the sixteen entries below. This is the exact draw table: **Bishop is a possible hero and Rogue is not**, even though Rogue has a complete template elsewhere in the bestiary. “Magic” identifies the spell library created for the hero. The combat numbers are the class template values before the level-20 hero scaling described below.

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

The bestiary also contains Rogue, Master Fighter, Master Thief, Priestess, Cardinal, and other human templates, but they are not in this shareware starting draw. Their exact definitions appear at the start of the [monster and character reference](reference/monsters.md).

### The level-20 starting hero

The hero is created at character level 20. Level is distinct from the **dungeon level**, which is fixed at 75 in this release. Character creation applies the recovered level-scaling rules to the selected class:

- four points (`level / 5`) are added to every base attribute and to base damage;
- twenty points are added to to-hit and stealth;
- two dice (`level / 10`) are added to the class's hit-dice count;
- template armour and shield values receive the recovered level scaling;
- the deep-dungeon start sets base pace to a random 1 or 2; and
- maximum hit points are rolled from the scaled class dice, while maximum mana starts at `20d4+4`, so two heroes of the same class need not begin identically.

These are the six **actual base attributes after level-20 scaling**, before equipment, wounds, curses, blessings, hunger, or temporary effects:

| Class group | STR | DEX | CON | INT | WIS | CHA |
|---|---:|---:|---:|---:|---:|---:|
| Fighter, Priest, Mage, Ranger, Knight, Assassin, Monk, Illusionist, Necromancer, Alchemist | 19 | 16 | 16 | 16 | 16 | 16 |
| Thief | 18 | 16 | 16 | 22 | 16 | 16 |
| Samurai | 26 | 34 | 19 | 19 | 19 | 19 |
| Paladin | 21 | 19 | 18 | 19 | 17 | 19 |
| Ninja | 21 | 17 | 19 | 23 | 19 | 19 |
| Bishop | 22 | 29 | 16 | 19 | 16 | 16 |
| Druid | 16 | 19 | 19 | 19 | 19 | 19 |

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

The side panel labels experience points **EPS**. When a non-follower dies, its template XP reward is added to the focused hero and the level check runs. Followers do not award their XP to the hero when they die. There is no separate quest-XP system in the recovered shareware loop.

Each class has a small base threshold. To compute the threshold for advancing from current level `L`, start with that base and repeat the following `L - 1` times: double values below 262,144; once the value reaches 262,144, add 262,144 instead. The check uses total accumulated EPS, not points earned since the last level.

| Classes | Base threshold | Threshold while level 20 |
|---|---:|---:|
| Thief, Fighter | 20 | 1,638,400 |
| Priest, Druid | 25 | 1,720,320 |
| Mage, Illusionist, Necromancer, Alchemist | 35 | 1,859,584 |
| Ranger, Knight, Assassin, Ninja, Paladin | 45 | 1,941,504 |
| Monk, Bishop, Samurai | 50 | 1,982,464 |

The level-20 setup seeds every hero with **2,916,352 EPS**. That already exceeds several hidden thresholds. Consequently, the first later XP award invokes the level loop and normally advances Fighter, Thief, Priest, Druid, Mage, Illusionist, Necromancer, and Alchemist to at least level 25; the other starting classes reach at least level 24. A large monster reward can carry the hero farther. This abrupt multi-level rise is a recovered shareware quirk, not a documentation typo.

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

The map is 100 rows by 50 columns. Generation combines rooms/buildings, corridors, walls, rubble/floor variants, doors, objects, traps, fields, and a depth-scaled actor population. Random calls intentionally remain in recovered order, so a given seed can be compared across the modern C and Rust ports.

Creature and item generation use rank/depth data. Deeper or high-numbered levels can admit stronger definitions and richer objects. The shareware starts at 75 specifically to provide an immediately dangerous sample of the broader game.

Because stairs are disabled, treat a generated level as a self-contained expedition:

- establish a safe area;
- map nearby corridors before spending scarce resources;
- locate food, healing, and an escape route around strong enemies;
- search doors, room edges, and fixture-heavy cells;
- avoid filling the pack with low-grade clutter; and
- use parley and followers to extend survival rather than fighting everything.

## Victory, ending, and the shareware boundary

The recovered executable contains three victory messages:

> you have collected all the gems!
>
> you are a winner!!!
>
> please retire this character

They are emitted only after wearing a very specific chained item:

1. the worn anchor must be the special shield-kind object referred to by the recovered source as the **touchstone**;
2. its variant byte must be 7;
3. it must be marked as chained;
4. the chain must then contain thirteen consecutive treasure-class gem items;
5. every follower must be gem variant 7, the **Sapphire gem**; and
6. each intermediate follower must continue the chain until the thirteenth is reached.

![Shield/touchstone family](assets/player-guide/items/class-03-kind-03-shield.svg)
![Gem family](assets/player-guide/items/class-07-kind-01-gem.svg)

The check runs after the anchor is worn. It does not end the process; it prints the messages and asks the player to retire the character.

However, the armour catalog's shield family defines variants 0 through 5 only. No ordinary generation or transformation path in this shareware source creates shield variant 7, and the stair/save features advertised for the commercial game are absent. Therefore the exact victory predicate exists, but an unmodified shareware playthrough cannot assemble its anchor through normal commands. This is a recovered limitation, not a strategy secret.

For testing or future restoration, the technical win recipe is “wear a chained shield-family item with selector 7 followed by thirteen chained Sapphire gems.” A future gameplay completion should give that selector a real touchstone definition and an obtainable path without changing the preserved DOS executable's behavior.

## Survival strategy

### Opening turns

1. Press `e`, `i`, and `S` on yourself to understand the random class and loadout.
2. Keep the best weapon accessible and make sure a two-handed choice is actually worth losing the second hand.
3. Identify healing, food, ranged, detection, and escape resources before moving far.
4. Search the starting area and inspect nearby fixtures.
5. Avoid waking or engaging multiple creatures until you know their strength.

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

Regenerate the tables and lossless SVG art with:

```sh
nix develop path:. -c cargo run -p qmajik --example generate_player_reference
```

The illustrations are not redrawn approximations. They are decoded from the original `VGAPIC` and `VGATERR` files through the same character-to-picture mapping and EGA palette used by the game.

## Documentation provenance

Rules in this guide come from the translated modules that implement input, commands, inventory, combat, actors, effects, deities, map generation, status, and victory. Generated numeric tables come directly from `item_catalog()`, `bestiary_catalog()`, and `type_catalog()`. The shareware scope and level-75 start are also stated by the original `README.DOC`.

Spelling such as “magic missle,” “dispell magic,” “beneficiant,” and “adolesant” is preserved in catalog names where it is part of the game data. Explanatory prose uses modern spelling.
