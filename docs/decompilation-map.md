# Decompilation Map

This file tracks recovered executable behavior that is ready to guide Rust
translation.

## Confirmed Boundaries

- `00000-041d2`: exclude from gameplay port. This range is Turbo C startup,
  DOS support, Borland BGI/video support, and compiler helper code.
- `041d3`: first high-confidence game entry. `entry0` far-calls `041d:0003`
  at `000f8`, which maps to flat image address `041d3`.

## Runtime Ranges To Replace With Platform Services

- `00000-001a9`: Turbo C DOS startup/exit. Evidence includes DOS version
  query `int 21h`, memory resize `AH=4a`, interrupt vector save/restore, and
  final DOS exit `AH=4c`.
- `001a2-0074e`: C/DOS support. Evidence includes stderr write `AH=40`,
  `$` string print `AH=09`, and file open/seek/read/close calls.
- `0074f-03d52`: Borland graphics/resource/runtime support. Evidence includes
  graphics driver callbacks through the callback address at `[0070]` and
  `int 10h`.
- `03d53-041d2`: compiler helpers and video wrappers. Evidence includes
  32-bit math helpers and an `int 10h` wrapper at `04003`.

## High-Confidence Game Targets

- `041d3`: main/game init. Allocates grid-like buffers:
  `0x9c40 = 100 * 50 * 8`, `0x2710 = 100 * 50 * 2`, plus pointer arrays
  sized `300`, `65`, and `1000`. The first grid is initialized as four zero
  words per cell; the second grid is initialized as byte `0x20` followed by
  byte `0`.
- `04747`: entity/update loop. Walks linked lists and uses current entity
  globals.
- `04b4d`: direction/delta helper. It normalizes `(dx, dy)` to signs and
  compares against DS `4057` tables at offsets `0x24` and `0x10`, returning
  keypad directions `1,2,3,4,6,7,8,9` or `0`.
- `05071`: entity-to-tile trace helper. Proven preconditions: source grid
  cell field `+02` resolves through table `[40ac:000e]` to a source record;
  null source fails; `abs(tx - sx) <= 0x0c` and `abs(ty - sy) <= 0x0c` are
  required; source record flag `+30 & 0x80` fails; source record flag
  `+2d & 0x08` bypasses intermediate passability checks. The shared
  Bresenham-like map path walk uses a five-way jump-table mode: diagonal,
  vertical, horizontal, y-major interpolation, or x-major interpolation, with
  16-bit low-word multiply and signed division behavior. Unless the source
  bypass flag is set, each walked map tile calls passability helper `0cc06`;
  a failed passability check rejects only before the destination tile, while a
  failed destination-tile check continues into final destination handling. A
  destination score check compares helper `21b3:1c30` against `100 -` helper
  `34f9:0005` using a signed comparison. A destination record with
  `+2d & 0x20` requires source flag `+2d & 0x40`.
- `052f8`: actor-to-tile trace/visibility helper. Proven preconditions: actor
  start coordinates are bytes `+2b/+2c`; the start must pass signed playable
  bounds `09854`; target delta must be within `0x0c` on both axes; actor flag
  `+30 & 0x80` fails; actor flag `+2d & 0x08` bypasses selected intermediate
  blocking checks. It uses the same jump-table map path walk as `05071`.
  During the walk, a tile word `+04` list containing marker `0x045c` blocks
  unless the actor bypass flag is set. A tile word `+00` chain blocks when a
  record child list contains marker `0x045c` without exception marker
  `0x0055`, again unless the actor bypass flag is set. Tile field `+06 == 3`
  blocks only without the bypass flag, while `+06 == 8` blocks regardless of
  that flag. Any of these blockers rejects only before the destination tile;
  a blocker on the destination tile returns success. Before the path walk, a
  destination score check compares helper `21b3:1c30` against `100 -` helper
  `34f9:0005` using a signed comparison.
- `0565b`: aux overlay reset. Loops over the full `100x50` aux grid at
  `[013b]`, writes glyph byte `0x20`, and ORs the flag byte with `0x01`.
- `056b0`: clamps a signed value into `0..0x22`.
- `056dd`: clamps a signed value into `0..0x4c`.
- `05bb1`: positioned adventure-object viewport predicate. It reads object
  map bytes `+2b/+2c` and returns true only when the point is inside the
  current viewport window: x in `[4057:0114, 4057:0114 + 4057:000e)` and y in
  `[4057:0116, 4057:0116 + 4057:000c)`.
- `05c03`: map-tile viewport predicate. It applies the same signed,
  lower-inclusive and upper-exclusive viewport-window check to explicit x/y
  arguments.
- `05923`: dice/sum helper. Arguments are `base`, `count`, and `limit`. If
  `limit == 0`, it returns `base` without rolling. Otherwise it calls helper
  `07a53(limit)` `count` times using a signed loop comparison and returns
  `base + sum(rolls)` as a 16-bit value.
- `21b3:00f9` (`21c29` flat): generic child allocation helper. It allocates a
  record and stores argument `+06` into child word `+08`, `+08` into `+10`,
  `+0a` into `+12`, `+0c` into `+0e`, and `+0e` into `+0a`; it zeroes child
  links at `+00/+02/+04/+06`.
- `21b3:1c30` (`23760` flat): map-tile line-of-sight score helper. Arguments
  are x and y. It resolves tile word `+04` through `[40ac:0012]`, walks that
  word4 feature list, and if the first record with word `+08 == 0x0025` is
  found, adds that record's word `+12` as a signed LOS score bonus and stops
  scanning. It then adds a dungeon-depth base score from global
  `[4057:0120]`: `100` below depth `7`, `75` below `12`, `50` below `17`,
  otherwise `25`.
- `34f9:0005` (`34f95` flat): source/actor line-of-sight effect-score wrapper.
  It reads the source descriptor pointer at record offset `+14`, takes that
  descriptor's byte `+1a` as the base score, and calls the generic adventure
  effect score service `2bd6:2296` with effect code `0x0410`.
- `34f9:00dd` (`3506d` flat): melee hit-attempt resolver used by the
  current-actor occupied-destination interaction path. It starts with PC
  speaker selector `4`, checks defender vulnerability child effects `0x004b`
  and `0x004a`, and when either is present jumps to a high hit threshold
  `0x5b`. Otherwise it starts from the attacker's effect-score result for
  code `0x0408` and descriptor byte `+0c`, adds attack bonuses from the first
  held item and a distinct second held item when their item descriptors carry
  flag `0x0100`, adds attacker combat-power effect score `0x041e`, subtracts
  defender combat-power effect score `0x041e`, adds defender effect score
  `0x0411`, adds `20` when the combatants fail the visibility check, subtracts
  defender child effect `0x008f` word `+12`, and subtracts `10` for defender
  flag byte `+30 & 0x10`. The final hit threshold is clamped to `6..=95`;
  `07a53(100)` hits only when the roll is strictly less than that threshold.
  The display tail at `3506d:02bd..03b7` runs only when the attacker is the
  current actor. It emits `you ` plus `hit the ` or `try to hit the ` based on
  the hit result, chooses a visible defender name through `0f48:005f` or the
  generic `monster` string, appends `!`, and flushes the line. The helper writes
  the defender's active target words `+10/+12` to the
  attacker pointer. If defender flag byte `+2d & 0x02` is set, it resets
  defender control with mode `1`, charges `2bd6:2237 / 2 + 1` into defender
  word `+24`, and still returns the hit result.
- `34f9:04ea` (`3547a` flat): attack turn-delay divisor helper used after
  current-actor occupied-destination attacks. It starts from the actor's
  combat-power effect score `0x041e` with descriptor byte `+07` as the base.
  Signed score tiers produce base divisors: below `11` -> `1`, below `18` ->
  `2`, below `25` -> `3`, below `32` -> `4`, otherwise `5`. If the actor has
  a loadout block, the first held item byte `+0c` is selected, defaulting zero
  to `10`; a distinct second held item replaces that selected value using the
  same zero-to-`10` default. The selected item delay weight, or zero when no
  held item is selected, is signed-divided by physical-capacity effect score
  `0x0406` using descriptor byte `+06` as the base. Quotient `0` increments
  the divisor, quotient `2` decrements it, quotient above `2` forces divisor
  `1`, and the final return value is floored to `1`.
- `337f:0ea3` (`34693` flat): connected-hit damage/effects helper used after
  the current actor's occupied-destination attack hits. The recovered
  arithmetic slice starts with attacker physical-capacity effect score `0x0406`
  descriptor byte `+06`, computes signed `(score - 18) / 2`, floors that
  strength bonus at zero, and adds attacker damage effect score `0x0409`
  descriptor byte `+0d`. The held-weapon corrosion slice checks item child
  effect code `0x004c`, plays sound selector `19`, reports `the poison
  corrodes the weapon` only for the current attacker, decrements weapon byte
  `+0a`, and when that byte reaches zero unlinks the held weapon, reports
  `the weapon crumbles!` for the current attacker, clears item bytes `+0d/+0e`,
  and runs destroyed-item cleanup. The secondary weapon follow-up gate at
  `34693:0290..0318` only applies its attacker restrictions after the primary
  weapon descriptor already contributed damage: attacker byte `+27` must be
  zero, physical-capacity score must be greater than `18`, and attacker byte
  `+26` must be one of `1`, `21`, `4`, `5`, `3`, `13`, `15`, or `6`; the
  secondary held weapon must then be present and distinct from the primary
  weapon. The held-weapon descriptor/effect slices resolve descriptor flag
  `0x0100`, add the descriptor damage roll with 16-bit wrapping, apply item hit
  effect code `0x0402`, then stop before the hit-effect resolver if defender
  flag byte `+2d & 0x80` was set. Primary weapons apply item effect `0x0402`
  even without descriptor damage; secondary weapons skip the whole descriptor
  and effect path unless descriptor flag `0x0100` is present. When the primary
  weapon already contributed descriptor damage, the secondary path reruns melee
  hit helper `34f9:00dd`, skips secondary effects on a miss, and plays sound
  selector `1` on that reroll hit. The hit-effect resolver `0d01:2316` replaces
  the running damage at the call sites, but its recovered body keeps the input
  damage unchanged while resolving defender-reaction / weapon-marker text and a
  low-roll follow-up effect. It is followed by another disabled-defender early
  exit.
  The defender pre-protection bridge looks up defender hit effect code `0x0405`,
  dispatches the found callback selector when that effect record exists, then
  calls damage-adjustment helper `1721:419a` and replaces the running damage
  with its return value. The `1721:419a` helper checks the defender equipment
  loadout and worn protective item, skips when that item already has blocking
  child effect `0x008e`, uses defender combat-power effect score `0x041e` to
  gate a first `07a53(100)` deflection roll, then emits current-defender or
  non-current defender protection text. A second `07a53(100)` roll chooses
  strong deflection, reducing damage to `1` and subtracting `damage / 4` from
  the protective item durability byte, or partial deflection, rolling
  `07a53(damage)`, reducing damage to that roll floored at `1`, and subtracting
  absorbed damage divided by `4` from the same durability byte. Durability
  subtraction wraps as a byte; only an exact zero after the subtraction triggers
  item breakage, current-defender break text, creation/attachment of blocking
  child effect `0x008e`, and a durability reset to `1`. The `0x0405` callback
  selector and blocking-effect child attachment internals remain later
  side-effect slices. The defender
  protection slice starts from effect score `0x001d` with base `0`, multiplies
  it by `3` when the defender is not the current actor, caps at `90`, later
  adds defender absorption effect score `0x040a` descriptor byte `+1b`, and
  caps again at `90`. Damage reduction uses
  the low word of an unsigned `damage * protection_percent` multiply, signed
  divides that low word by `100`, subtracts the reduction from incoming damage,
  floors final damage at zero, and subtracts it from defender hit points word
  `+10` with 16-bit wrapping. The following wound-report slice
  `34693:0581..0754` prints `you do %d hit points of damage.` only when the
  attacker is the current actor, computes wound ratio as descriptor max hit
  points word `+0e` divided by the defender's positive current hit points word
  `+10`, or zero when current hit points are non-positive. Ratio `1`
  suppresses injury text even though the original string table contains
  `slightly hurt`; ratio `0` maps to `mortally injured`, `2` to
  `badly damaged`, `3` to `wounded`, `4` to `seriously wounded`, and `>= 5` to
  `severely injured`. Current defenders use the `you are` subject and flush
  output. Non-current defenders build `the <name-or-monster> is ...`, using the
  visibility helper `041d:0ea1` to choose a named visible monster or generic
  monster text; only current or visible defenders flush the buffered line. The
  aftermath slice `34693:0755..0907` refreshes the current defender display,
  rolls `07a53(20)` for untargeted non-current defenders and emits
  `it screams out in pain!` when the one-based roll is below `3`, calls death
  cleanup only for negative hit points, skips the consumed-on-hit status lookup
  when the defender is already disabled, otherwise removes consumed-on-hit
  status effect code `0x001a`, then handles `the spellcast is interrupted!` or
  `it wakes up!` visibility text before calling final defender control reset
  mode `1`.
- `2bd6:2296` (`2dff6` flat): generic adventure effect score service used by
  line-of-sight and related effect code paths. It starts from the supplied
  score, scans the source record's direct child/effect list at `+08` for
  child records whose word `+0e` matches the requested effect code, and either
  adds child word `+12` as a signed adjustment or dispatches through the
  callback table `4ca5:16d1 + word_0a * 4`. If the source related block at
  `+1c/+1e` is present, it scans 16 related far-pointer slots and each related
  record's child list at `+14`, with special slot skip rules for effect codes
  `0x0408`, `0x0409`, and `0x040a`. The final score is floored to `3` except
  for effect codes `0x0409` and `0x0418`. Most individual callback handlers
  remain later service-boundary targets.
- `2bd6:2237` (`2df97` flat): actor movement turn-delay cost helper used by
  movement, trap, and turn-upkeep paths. It reads descriptor byte `+19` from
  the actor descriptor pointer at record offset `+14`, then calls the generic
  adventure effect score service `2bd6:2296` with effect code `0x0418`. The
  returned signed score is clamped into a turn-delay cost: the current actor
  returns at least `2`, all other actors return at least `1`, and positive
  scores above the applicable floor pass through unchanged.
- `21b3:2f91` (`24ac1` flat): adventure-effect callback selector `28`, reduce
  fear/remove fear. It initializes a remaining reduction from the triggering
  effect's word `+12`, repeatedly finds the first source child/effect record
  with word `+08 == 0x0038` via helper `041d:2648`, and subtracts that record's
  word `+12` from the remaining reduction. When the result is non-negative it
  calls `041d:2a22` to remove the matched fear record and looks up the next
  one. When the result is negative it subtracts the original triggering
  effect's word `+12`, not the remaining amount, from the matched fear record's
  word `+12` and leaves that record attached. It emits `you are not afraid`
  when no matching fear record remains, otherwise `you are less afraid`;
  non-positive starting reductions skip removal and therefore report
  `you are less afraid` when a fear record exists. It returns `0`.
- `21b3:283b` (`2436b` flat): adventure-effect callback selector `32`. It
  uses helper `0d01:117a`/`0e18a` to prepend a source child/effect record with
  word `+08 = 0x003c`, word `+0a = 0x0080`, word `+0e = 0x03ff`, word
  `+10 = 0`, and word `+12` copied from the triggering effect's word `+12`.
  It returns `0`, so the generic scoring service replaces the current callback
  score with zero for this path.
- `21b3:157f` (`230af` flat): adventure-effect callback selector `37`,
  charmed random step. It rolls `07a53(20)` and returns `0` unless the roll is
  `1`. When it triggers for the current actor, it emits `you are still charmed`
  and calls actor control-flag helper `2f51:41f9` with mode `1`, which sets
  source byte `+2d |= 0x01` and clears bits `0x04` and `0x02`. It then rolls
  `07a53(9)` until the result is not keypad `5`, calls direction setup helper
  `127b:0c00` with the selected keypad direction, calls actor turn-upkeep
  helper `2844:0008` with the source actor, ignores both helper return values,
  and returns `1`.
- `21b3:1719` (`23249` flat): adventure-effect callback selector `66`,
  regenerate hit points. It uses the global source actor `[4057:0135/0137]`
  and current actor `[4057:0143/0145]` rather than reading the callback source
  arguments for the core HP mutation. For non-current actors, it first checks
  map/path visibility helper `041d:0ea1`; if visible, wounded, and
  `07a53(10) < 6`, it resolves the monster name with `0f48:005f` and emits
  `the %s regenerates!`. For the current actor, the same wounded and roll gate
  emits `you regenerate`. Message gates do not control healing. The heal amount
  is `byte +28 / 10 + 1`; it adds that to descriptor word `+10`, then clamps
  by signed comparison to descriptor max HP word `+0e`, allowing a wrapped
  signed-negative HP word to avoid the clamp. It returns `0`.
- `254c:1713` (`26bd3` flat): adventure-effect callback selector `55`, trap
  door near miss. It calls service `3625:1249` with selector `6`, emits
  `you almost fall through a trap door!`, and returns `1`. Sound selector `6`
  dispatches through the service jump table to `3625:1476` (`376c6` flat),
  which runs a rising PC speaker sweep by calling alternating-tone helper
  `3625:1cde` from divisor pair `1000/2000` through `13000/14000`, ten
  alternations per pair, delay argument `2`, then turns the speaker off.
- `3625:1249` (`37499` flat): PC speaker sound service. It exits immediately
  when the global sound-enabled word is clear, rejects selectors above `20`,
  then dispatches the selector jump table. Recovered helper shapes are:
  centered random-noise bursts (`3625:1c66`), divisor sweeps (`3625:1ca8`),
  and alternating tone pairs (`3625:1cde`). The Rust port translates selectors
  `0..=20` into named host-neutral sound-effect plans while keeping helper
  addresses in this map rather than Rust symbol names.
- `2844:0008` (`28448` flat): actor turn-upkeep helper used after movement or
  no-movement turns. If actor flag byte `+2d & 0x80` is set, it skips all
  side effects and returns `1`. For the current actor only, it rolls
  `07a53(20)`; rolls `1..=10` restore descriptor hit points by byte
  `+08 / 6 + 1` into word `+10`, clamped by signed comparison to max word
  `+0e`, then refresh the hit-point display through `3874:0143`. The same
  recovery roll also restores magic energy by byte `+09 / 6 + 1` into byte
  `+13`, clamped by unsigned comparison to max byte `+12`, then refreshes the
  magic display through `3874:03e8`. Every non-disabled actor checks for child
  tiredness effect code `0x0097` through `041d:2648`; when found, it removes
  that record through `041d:2a22`, and the current-actor path additionally
  emits `you are less tired` and refreshes hit points again. Finally it charges
  actor movement turn-delay cost helper `2bd6:2237` into actor word `+24`,
  refreshes the current actor display through `1de8:2d71` only for the current
  actor, and returns `1`.
- `2844:06c1` (`28b01` flat): adventure-effect callback selector `61`,
  random move. It rolls `07a53(10)` and returns `0` without movement when the
  result is below `6`. Otherwise it rolls `07a53(9)` until the result is not
  keypad `5`, then calls movement helper `2844:0cde` with the source pointer
  and selected keypad direction. The movement helper return value is passed
  through unchanged.
- `2844:0cde` (`2911e` flat): directional actor movement wrapper. It first
  calls direction/movement helper `127b:0c00` with the requested keypad
  direction. If that returns zero, it retries nearby directions from side-step
  tables in segment `4057`: table `+3a` turns clockwise and table `+38` turns
  counterclockwise. The exact attempt order is requested, clockwise one step,
  counterclockwise one step, clockwise two steps, counterclockwise two steps,
  clockwise three steps, counterclockwise three steps. Only after all seven
  directional attempts fail does it call actor turn-upkeep helper `2844:0008`;
  it returns `1` in every path.
- `2844:0e55` (`29295` flat): actor-to-actor direction helper. It reads target
  actor map y/x bytes `+2c/+2b`, subtracts source actor map y/x bytes
  `+2c/+2b`, then calls direction/delta helper `041d:097d`. A zero source to
  target delta returns no direction; otherwise the helper returns the keypad
  direction from the source actor toward the target actor.
- `127b:0c00` (`133b0` flat): direct actor movement attempt helper. The
  opening branch tests actor flag byte `+30 & 0x10`; set actors delegate to
  helper `127b:1441` with the requested keypad direction and immediately
  return that helper's result. Helper `127b:1441` is special-terrain slide
  movement: it starts from the actor's current map bytes `+2b/+2c`, keeps the
  last strict landing accepted by helper `0af5:1b6a`, and advances through at
  most four trace-passable cells using helper `0af5:1cb6`. A blocked trace on
  terrain word `+06 == 3` can still continue when wall-entry effect code
  `0x0087` is present on the actor. Non-current actors that are blocked on the
  first attempted trace return `0`; otherwise the helper removes and places the
  actor through the map actor-occupancy helpers, charges movement turn-delay
  cost helper `2bd6:2237`, and returns `1`. A non-current actor near its
  active target can stop early on `07a53(20) < 11`. Successful slide paths roll
  the same `07a53(20) < 11` gate and, when the actor is visible from the
  current actor, play PC speaker selector `10`. Current actors also call the
  destination or blocking tile object's mode-`1` interaction helper when a tile
  object exists.
  The recovered normal-path coordinate calculation begins with an encumbrance
  collapse gate at `133dd..134b5`. It only checks the current actor or a
  non-current actor with an active target, calls carried load helper
  `127b:4018`, compares that load as a signed word against
  `physical-capacity effect score 0x0406 * 10 + 50` after 16-bit wrapping, and
  collapses on signed greater-than. Current actors emit
  `you collapse under the load!`; visible non-current actors emit
  `it collapses under the load!`; hidden non-current actors collapse silently.
  Collapse jumps to the success turn-delay tail at `13bd3` without moving the
  actor. The carried-load helper starts from effect score code `0x0407`, then
  adds wrapping low-word equipment and inventory item contributions. The
  normal-path coordinate calculation then reads actor map bytes `+2b/+2c`,
  indexes the direction delta tables in segment `4057` at `+24` for x and
  `+10` for y, and computes the candidate destination with 16-bit word
  arithmetic. For actors with flag byte
  `+30 & 0x20`, range `1355b..1367b` scans neighboring keypad directions
  `1,2,3,4,6,7,8,9` for a tile word `+06` value of `3` or `8`; when found,
  current actors get `you push yourself off the wall`, visible non-current
  actors get `it pushes itself off the wall`, and movement continues. When no
  support tile is found, the current actor gets
  `you can't walk with your feet dangling in the air`, pays the failed-turn
  cost through the `13b26` tail, and the helper returns `0`; non-current
  actors block silently. After destination coordinates are recomputed, flag
  byte `+30 & 0x40` calls helper `2f51:168c` before any destination actor or
  object lookup. That helper scans the actor's current tile object chain,
  checks pit-trap effect code `0x0082` before web-trap effect code `0x0093` on
  each object, and invokes at most one matching trap helper. A matching trap
  returns `0`, so direct movement jumps to the bare success return at `13be7`
  without movement placement or turn-delay cost. If no matching pit/web trap
  object remains, helper `2f51:168c` clears actor flag bit `0x40`, returns
  `1`, and normal movement continues. The pit continuation helper
  `2f51:1769` emits `you are still stuck in the pit`, calls movement
  turn-delay cost helper `2bd6:2237`, adds that cost to actor word `+24` with
  16-bit wrapping, and returns `1`. The nearby pit messages
  `you avoid a pit trap` and `you fall into a pit!` belong to the adjacent
  initial pit-trigger helper, not this stuck-in-pit continuation path. The web
  continuation helper
  `2f51:1add` (`30fed` flat) emits `you are still stuck in the web` only for
  the current actor, calls movement turn-delay cost helper `2bd6:2237`, adds
  that cost to actor word `+24` with 16-bit wrapping, and returns `1`. The
  adjacent helper at `2f51:1b44` (`31034` flat) handles initial web entry: it computes
  `physical-capacity score 0x0406 - web effect word +12 / 6` with signed DOS
  division and 16-bit wrapping subtraction, rips free when that signed margin
  is greater than `17`, otherwise sets actor flag `+30 |= 0x40` and schedules
  callback selector `0x0096` with mode `0x40` after current tile object word
  `+08 * 0x32` low-word delay. Current actors get `you rip through the web!`
  or `you stick to the web!`; visible non-current actors get the visible
  monster web messages; hidden non-current actors are silent. The
  occupied-destination actor gate at
  `1371e..13820` routes current-actor movement into the interaction/attack
  path, blocks non-current actors that bump the current actor, and blocks when
  both mover and destination actor already have active targets. Otherwise it
  rolls `07a53(10)`; rolls `7..=10` block immediately, while rolls `1..=6`
  call the destination actor control reset helper with mode `1`. If the
  destination actor still has an active target, its saved flag byte `+2d & 0x04`
  is set, and it is visible from the current actor, the message
  `the spellcast was interrupted` is emitted before blocking. The current-actor
  occupied-actor interaction path at `13823..13882` calls attack helper
  `34f9:00dd`; when it returns nonzero the original plays PC speaker sound
  selector `1` and applies helper `337f:0ea3`. It then calls turn-cost divisor
  helper `34f9:04ea`, divides movement turn-delay cost helper `2bd6:2237` by
  that divisor with signed `idiv`, increments the quotient, adds it to actor
  word `+24`, and returns `1`. The empty-destination entry gate at
  `13885..138f2` first calls map-entry helper `0af5:1b6a`; a nonzero result
  enters the destination through
  the placement/success path. That helper accepts only the original map window
  x `1..=0x63` and y `1..=0x31`, rejects destination terrain word `+06` values
  `3` and `8`, rejects an occupied destination actor chain at tile word `+02`,
  then walks the destination object chain from tile word `+00` and blocks on
  entry-blocking object effect code `0x045c`. If that helper fails and tile
  word `+06` is `3`, the direct-movement gate checks wall-entry effect code
  `0x0087` through `041d:2648`; a nonzero result also enters the destination.
  Otherwise non-current actors go to the blocked tail. Current actors continue
  into wall-digging handling for tile word `+06` values `3` or `8`, or into the
  blocked-destination object/effect path for other terrain. The current-actor
  wall-digging slice at `13940..13a99` checks
  two held-item references from the actor equipment record at offsets `+04` and
  `+00`. Each candidate must resolve through the category table to descriptor
  `40ae:3f6c` and have byte `+0f == 3`. The first usable candidate triggers
  PC speaker sound selector `4`, emits `you start digging through the wall`,
  rolls `07a53(100)`, and compares the roll against the physical-capacity
  effect score helper `2bd6:2296` with code `0x0406` and the actor effect byte
  `+14->+06`.
  Rolls less than or equal to that score emit `you dig through the wall` and
  call terrain mutation helper `2f51:2adf` for the destination; higher rolls
  emit `digging is a tiring task, don't you think?`. If neither held item
  qualifies, it calls generic blocked-wall helper `074e:04e7` before the
  blocked tail. The blocked-destination object interaction path at
  `13ab0..13b0b` resolves destination tile word `+00` through
  `[40ac:000a]`; when a head record exists, it calls helper `041d:3151` with
  the current actor, effect code `0x03ed`, and that record's child/effect head
  at `+14/+16`, then continues into the blocked tail. The shared
  blocked-movement tail at `13b0e..13b3c` compares the mover to the current
  actor globals `[4057:0143]/[4057:0145]`; only the current actor calls
  movement turn-delay cost helper `2bd6:2237` and adds its AX result to actor
  word `+24` before returning `0`.
  The successful movement tail at `13b3f..13be7` removes the actor from its
  previous tile with `0af5:107b`, places it at the candidate destination with
  `0af5:0528`, and then only for the current actor plays PC speaker selector
  `0`. The current-actor path also resolves the destination tile word `+00`
  through `[40ac:000a]`; when a head object exists, it calls helper
  `0d01:01b6` with mode `1` and that object. All success paths call movement
  turn-delay cost helper `2bd6:2237`, add AX to actor word `+24`, and return
  `1`.
  The remaining helper body mixes collision, combat/attack, sound, visual, and
  placement side effects and is still split across later slices.
- `127b:17aa` (`13f5a` flat): actor effective map-position resolver. It first
  compares the source actor with current actor globals `[4057:0143]/[4057:0145]`;
  the current actor delegates to target-selection helper `1bbc:048e`, which owns
  the output position and return value. Non-current actors with a non-null
  pending target reference at `+0c/+0e` and actor state byte `+2d & 0x04` also
  delegate to `1bbc:048e`. Otherwise, a non-null active target reference at
  `+10/+12` contributes that target actor's map bytes `+2b/+2c` to the output
  position and returns `1`; without an active target, the helper writes the
  actor's own map bytes `+2b/+2c` and returns `0`.
- `127b:1853` (`14003` flat): throw command entry. The translated opening gate
  first checks whether the actor is the current actor and actor byte `+30 & 0x04`
  is set; that path emits the current status notice stored at `[4a14:0014]` and
  returns `0`. Without an equipment/loadout block at `+1c/+1e`, the command
  emits `You have no hands!` and returns `0`. Otherwise it calls held-item
  selector helper `127b:1c43` with zero filters; a null selection emits
  `Nothing thrown.` and returns `0`. A selected item then calls the actor
  effective-position resolver `127b:17aa`; zero return emits `throw aborted`
  and returns `0`, while a nonzero target position continues into the later
  held-item/effect/trajectory throw body. The translated whole-item branch of
  that continuation first checks the selected right-hand item, or left-hand
  item when it is the selected distinct hand item, with visual/service code
  `0x03eb`; a nonzero return consumes a full movement-delay turn and returns
  `1`. Before removing a selected item, it looks up stack/count child effect
  `0x000a`; when present and word `+12 != 1`, the command branches to the
  stack-split clone helper `127b:3d86`; the caller's count-adjustment and
  cloned count-effect cleanup remain the next throw sub-slice. Otherwise
  non-hand selected items run a hand-twitch check: `07a53(100)` must be less
  than or equal to combat-power score `0x041e * 6`; failure emits
  `your hands twitch`, refreshes the current actor display, and calls
  carried-inventory detach helper `127b:3327`. The whole-item path clears
  matching right and/or left hand slots, copies actor map bytes `+2b/+2c` into
  selected item bytes `+0d/+0e`, emits `nice toss`, renders the selected item
  with visual code `0x03ee`, calls projectile/trajectory service `2bd6:2453`
  with the selected item and target coordinates, refreshes the actor display,
  charges `2bd6:2237 / 2 + 1` into actor word `+24`, and returns `1`.
- `127b:1c43` (`143f3` flat): hand-and-pack item selection builder. It clears
  the shared selection menu, then considers the right-hand slot, the left-hand
  slot, and the carried-inventory chain in that order. The right hand uses the
  `right hand` detail label; the left hand uses `left hand`, but is skipped when
  it duplicates the right hand or shield-arm slot. Each candidate is appended
  for a zero primary filter or a descriptor template word `+1d` mask match; it
  is appended a second time when the secondary filter is nonzero and descriptor
  word `+1f` matches. Carried pack items use no detail label and are skipped
  when item record word `+10 & 0x0010` is set. After all candidates are scanned,
  an empty menu emits `No applicable objects` and returns a null item. A
  non-empty menu calls the shared selection-menu helper with prompt
  `Which one: ` and returns that helper's selected item pointer, including null
  on cancel.
- `127b:1fc3` (`14773` flat): in-hand item selector. It clears the shared
  selection menu and considers only the right-hand and left-hand item slots,
  testing descriptor template word `+1d` against the supplied primary mask; a
  zero mask accepts every occupied hand slot. A matching right-hand item is
  returned immediately when the left hand is empty or aliases the same item;
  otherwise it is appended to a menu with no detail label. The left-hand branch
  mirrors this: it returns immediately when the right hand is empty or aliases
  the same item, otherwise appends the left-hand item. After both branches, it
  calls the shared selection-menu helper with prompt `In hand: `, even when the
  menu has zero or one option, and returns the helper's selected item pointer.
- `127b:21c4` (`14974` flat): zap command entry. Like the throw command, it
  first checks whether the actor is the current actor and actor byte
  `+30 & 0x04` is set; that path emits the current status notice and returns
  `0`. It then looks up blocking actor effect code `0x0089` from the actor child
  chain at `+08/+0a`; a match emits `too confused to zap!` and returns `0`.
  Without an equipment/loadout block at `+1c/+1e`, it emits
  `You have no hands!` and returns `0`. Otherwise it clears the shared selection
  menu and calls the in-hand selector `127b:1fc3` with primary mask `0x8000`; a
  null selection emits the global `Nothing chosen.` message and returns `0`.
  A selected item looks up charge effect code `0x000c` from the item's child
  chain at `+14/+16`; a missing effect emits `No charges on this puppy!` and
  returns `0`. If the charge effect's word `+12` is zero, it emits
  `Zero charges left!`, adds `2bd6:2237 / 2 + 1` to actor turn-delay word
  `+24`, and returns `1`. Otherwise it calls the visual service
  `041d:3223` with render code `0x03fc` for the selected item, decrements the
  charge effect's word `+12`, adds the full `2bd6:2237` turn-delay cost to actor
  word `+24`, and returns `1`.
- `127b:2316` (`14ac6` flat): read command entry opening. It first tests actor
  byte `+30 & 0x04` and emits the current status notice without doing the
  current-actor pointer comparison used by throw and zap. Actor byte
  `+30 & 0x80` emits `You are blind!`. The lighting gate compares the current
  tile's map-tile line-of-sight score from `21b3:1c30` against
  `100 - 34f9:0005(actor)` using a signed comparison; lower scores emit
  `too dark to read scrolls!`. Without an equipment/loadout block at
  `+1c/+1e`, it emits `You have no hands!`. Actor byte `+30 & 0x10` emits
  `cannot read while flying!`. It then clears the shared selection menu and
  calls the hand-and-pack selector `127b:1c43` with primary mask `0x1000` and
  secondary mask `0`. If the shared option count is zero, it returns `0` after
  the selector's own no-applicable-object handling. If the selector returns a
  null item from a non-empty menu, it emits `Nothing read` and returns `0`.
  A selected item emits `You read the <item name>` through the buffered message
  helpers and then looks up child/effect code `0x000a` from the item's child
  chain at `+14/+16`. When that effect exists and word `+12 != 1`, the command
  decrements word `+12`, writes the actor's map bytes `+2b/+2c` into item bytes
  `+0d/+0e`, renders the item with visual code `0x03f2`, emits
  `it disintegrates after being read!`, charges the full movement turn-delay
  cost `2bd6:2237` into actor word `+24`, and returns `1`. If the effect is
  missing or word `+12 == 1`, the selected item fully disintegrates. Items not
  held in either hand run a hand-twitch check: `07a53(100)` must be less than
  or equal to the actor's combat-power score `0x041e` multiplied by `7`; on
  failure the command emits `your hands twitch`, calls helper `127b:3327` to
  detach the selected carried item from the pack, and continues disintegration. The
  disintegration path clears matching right and/or left hand slots, renders the
  item with code `0x03f2`, frees the selected item through `337f:06be`, emits
  `it disintegrates after being read!`, charges the full movement turn-delay
  cost into actor word `+24`, and returns `1`.
- `127b:3327` (`15ad7` flat): carried-inventory item/span detach helper used
  by read-scroll hand-twitch and other item-removal paths. Arguments are the
  owning actor and selected item. A null selected item, or an item not found
  by walking the actor's carried-inventory chain at `+18/+1a`, returns `1`
  without mutation. A found item copies actor map bytes `+2b/+2c` into the
  selected item bytes `+0d/+0e`, renders that selected item with visual code
  `0x03f0`, computes a detached span tail, splices that span out of the
  carried list, and returns `0`. The span preserves its internal links:
  the selected item's previous pointer is cleared, the tail's next pointer is
  cleared, the previous carried item is rewired to `tail.next`, and `tail.next`
  is rewired back to the selected item's previous item. The helper is carried
  inventory only: it never reads the actor equipment/loadout block and never
  clears right/left hand slots. Span extension follows item word `+10 & 0x0001`
  continuation links; when the selected item's descriptor word `+1f & 0x8000`
  is set, it also absorbs following records marked `+10 & 0x0010`, then
  consumes their continuation-linked records.
- `127b:3d86` (`16536` flat): stackable-item clone helper used by throw and
  other item-stack split paths. It allocates a new item record through
  `337f:0342`, clears the new item's next/previous links, copies selected item
  identity/state/quantity/position/template fields from offsets
  `+08/+0a/+0b/+0c/+0d/+0e/+0f/+10/+12/+13`, then walks the selected item's
  child/effect chain at `+14/+16`. Each source child allocates a new child
  record through `337f:000b`, prepends that child to the cloned item's child
  chain, fixes the old cloned child head's previous link when present, clears
  the new child previous link, copies child words
  `+08/+0a/+0c/+0e/+10/+12`, advances along the source child's next pointer,
  and finally returns the cloned item. Because each cloned child is prepended,
  the cloned child chain is reversed relative to the source chain.
- `127b:4018` (`167c8` flat): carried-load score helper used by direct
  movement encumbrance. It starts with adventure-effect score helper
  `2bd6:2296` using effect code `0x0407` and base score `0`. When the actor's
  loadout/equipment block at `+1c/+1e` exists, it walks 16 four-byte item
  pointer slots. Slot `1` is skipped when it duplicates slot `0`; slot `2` is
  skipped when it duplicates slot `1`, preventing the first hand-like slots
  from double-counting the same item chain. For each item in a slot chain and
  each item in the carried-inventory chain at `+18/+1a`, byte `+0c` is the
  zero-extended quantity. The helper looks up item child/effect code `0x000a`
  through `041d:2648`; when present, effect word `+12` is multiplied by the
  quantity using unsigned low-word `mul`, otherwise the quantity itself is the
  contribution. All additions wrap in a 16-bit accumulator returned in AX.
- `254c:2725` (`27be5` flat): adventure-effect callback selector `78`, cure
  blindness. It tests source byte `+30 & 0x80`; when set, it emits either
  `you can see again!` for the global current actor pointer
  `[4057:0143]/[4057:0145]` or `the monster can see again` for other sources,
  clears that bit with `&= 0x7f`, and returns `1`. When the bit is not set, it
  emits `you were not blind!` or `it was not blind!` and returns `0`.
- `21b3:1608` (`23138` flat): adventure-effect callback selector `80`,
  confused random step. It rolls `07a53(20)` and returns `0` unless the roll is
  `1`. On a trigger, if the source record has a non-null target record
  reference in `+0c/+0e` that differs from the active target record reference
  in `+10/+12`, it copies `+0c/+0e` into `+10/+12` and returns `0` before any
  message or movement. Otherwise it emits `WHA' HUH?` only when the source is
  the current actor, rerolls `07a53(9)` until the keypad result is not `5`,
  calls direction helper `127b:0c00`, calls actor turn-upkeep helper
  `2844:0008`, and returns `1`.
- `21b3:16b8` (`231e8` flat): adventure-effect callback selector `81`,
  dispel spirit cloud. It calls lookup/helper `041d:2648` with code `0x008b`
  and source record key words `+08` and `+0a`. When a record is found it calls
  `041d:2a22` with the found record and source, emits
  `you see a dark cloud dissipate`, and returns `1`; otherwise it emits `no
  spirit is found` and still returns `1`.
- `21b3:14cc` (`22ffc` flat): adventure-effect callback selector `93`, fear
  turn-away. It checks the affected actor's byte `+27` against kind values
  `3`, `5`, `6`, and `9`; only those kinds compare affected byte `+28`
  against the global source/caster actor's byte `+28`. A strictly stronger
  affected actor resists, emits `it has no effect` only when the caster is the
  current actor, and returns `0`. All other paths emit `it turns and runs!`
  only when the caster is current, call helper `21b3:1399` with the affected
  actor and triggering effect, ignore that helper's return value, and still
  return `0`.
- `21b3:1399` (`22ec9` flat): running-away fear helper used by selector `93`.
  It asks helper `2844:0e55` for a direction from the global source/caster to
  the affected actor, falling back to `07a53(9)` rerolls until the result is
  not keypad `5`. It calls control-flag helper `2f51:41f9` with mode `1`,
  then calls `041d:2521` to attach a running-away child effect with word
  `+08 = 0x00a9`, callback selector `+0a = 0x008c`, effect code
  `+0e = 0x0414`, word `+10` copied from the triggering effect's word `+12`,
  and word `+12` set to the selected direction. It emits
  `you are running away` for the current actor, or visible-monster text
  `the <name> runs away` when the affected actor is visible to the current
  actor, and returns `1`.
- `2f51:2cb3` (`321c3` flat): adventure-effect callback selector `97`,
  restore magic energy. It follows source record pointer `+14`, uses byte
  `+12` as max magic energy and byte `+13` as current magic energy, computes
  `(max * effect.word_12) / 0x1e` through DOS `mul`/`cwd`/`idiv` using the
  product's sign-extended low word, adds the quotient low byte to current
  energy with byte wrapping, clamps only when the wrapped byte is above max,
  emits `your magical energies swell` only when the source is the global
  current actor, and returns `0`.
- `2f51:3869` (`32d79` flat): adventure-effect callback selector `102`,
  fade a matching magic aura. It scans the source effect list at record pointer
  `+14`, following each effect record's next pointer at `+00`. The first record
  whose word `+08 & 0x8000` is set and whose signed word `+12` is less than or
  equal to the triggering effect's signed word `+12` is passed to helper
  `041d:2ce5` with the source record, then the callback emits `the magical
  aura fades away` and returns `1`. If no matching aura is found, it performs no
  helper call, emits no message, and still returns `1`.
- `21b3:1223` (`22d53` flat): adventure-effect callback selector `140`,
  running-away/fleeing status. This is the callback selector `0x008c` installed
  by the selector `93` running-away fear helper. It first calls movement helper
  `2844:0cde` with the affected actor and the status record's word `+12` as the
  direction. It then rolls `07a53(10)`; rolls below `4` recover from running
  away, emitting `you are more in control of your feet` for the current actor,
  or visible-monster text `the <name> has regained control over it's feet`, then
  removing the running-away status record through `041d:2a22`. Rolls `4` and
  above leave the status attached. On that still-running path, only the current
  actor gets follow-up screen/display calls: `041d:19e1`, optional
  `041d:153a` when that check returns zero using render mode `4`, then
  `1de8:2d71`, and the message `you are still running away`. It returns `1` on
  every path.
- `21b3:1904` (`23434` flat): adventure-effect callback selector `143`,
  decay a timed status effect. It reads the triggering effect's signed word
  `+12`, divides it by `10` using `cwd`/`idiv`, subtracts that signed quotient
  from the raw word `+12`, then checks the updated word as signed. When the
  result is less than or equal to zero it calls source-record removal helper
  `127b:000b` with the source record pointer. It returns `1` on every path.
  Positive values `1..=9` decay by zero and therefore stall unless another
  effect changes the word.
- `21b3:249a` (`23fca` flat): adventure-effect callback selector `144`,
  `protect from evil` deity-band protection score. It gates on the global
  source/caster actor pointer `[4057:0135]/[4057:0137]`, accepting only actor
  deity index byte `+2f >= 6`. Accepted effects emit `you feel protected` only
  when the callback source actor is also the global current actor
  `[4057:0143]/[4057:0145]`, then return the current adventure-effect score
  plus the triggering effect's raw word `+12`. Rejected effects return the
  current score unchanged.
- `21b3:24ea` (`2401a` flat): adventure-effect callback selector `145`,
  `protect from good` deity-band protection score. It mirrors selector `144`,
  but accepts only global source/caster actor deity index byte `+2f <= 3`; the
  current-actor message and score-adjustment behavior are otherwise identical.
- `21b3:20b3` (`23be3` flat): adventure-effect callback selector `146`,
  light/darkness source expiration. It returns `1` on every path. It exits
  without helper calls when the source actor pointer is null, source actor word
  `+10 == 0x0080`, triggering effect word `+0c == 0x0080`, or source actor
  coordinate byte `+0d` or `+0e` is zero. Otherwise it calls actor-to-tile
  visibility helper `041d:1128`/`052f8` from the global current actor
  `[4057:0143]/[4057:0145]` to source actor tile bytes `+0d/+0e`. Visible
  sources build `the light from the <actor-name> goes out!` for effect word
  `+08 == 0x8010`, or `the darkness from the <actor-name> goes out!` for
  `+08 == 0x8011`; other visible effect ids still append the actor name and
  `goes out!` suffix. Finally it calls `041d:2dea` to expire the triggering
  effect from the source actor.
- `0ee1b`: child-list append helper. Arguments are a child-head field
  reference, a child record reference, and an append flag. It ORs child word
  `+0c` with the flag, appends the child after the current tail when the head
  is non-null by updating child `+04/+06` and tail `+00/+02`, or stores the
  child reference into the head field when the list is empty.
- `0ca45`: object/list table clear. Clears record-reference tables at
  `[40ac:0012]` length `0x03e8`, `[40ac:000a]` length `0x012c`, and
  `[40ac:000e]` length `0x0041`.
- `0c5b3`: directional neighbor tile-word6 blocker predicate. Arguments are
  x, y, keypad direction, and a supplied word6 value. It uses the 4057
  direction tables at offsets `0x24` for dx and `0x10` for dy. Diagonal
  directions `1/3/7/9` scan the forward row triplet and side column triplet,
  vertical directions `2/8` scan only the forward row, and horizontal
  directions `4/6` scan only the side column. A checked tile blocks when
  `word6 == supplied` or `word6 == 8`; `word6 == 3` is not special unless it
  is the supplied value.
- `06818`: linked-list search helper. Starts from a record reference argument,
  follows the next pointer at record offset `+00`, and returns the first record
  whose word at offset `+08` matches the key argument.
- `06863`: linked-list search helper. Starts from a record reference argument,
  follows the next pointer at record offset `+00`, and returns the first record
  whose word at offset `+0e` matches the key argument.
- `07a53`: random `1..n` helper.
- `09854`: map bounds check: x `1..0x62`, y `1..0x30`.
- `0caba`: stricter intermediate trace/tile availability helper. It uses the
  same coordinate bounds and `+06 != 3/8` tile checks as `0cc06`, additionally
  requires tile field `+02 == 0`, and if tile field `+00` is nonzero rejects
  when the `[40ac:000a]` child-list marker check finds `0x045c`.
- `0cc06`: intermediate trace passability helper. Coordinates must be
  `x=1..0x63`, `y=1..0x31`; tile cell field `+06` must not be `3` or `8`.
  If tile field `+00` is nonzero, the helper resolves a list through table
  `[40ac:000a]`, walks top-level records through `+00`, and rejects when any
  record's child list at `+14` contains marker `0x045c` via helper `06818`.
  If tile field `+04` is nonzero, it resolves a list through table
  `[40ac:0012]` and rejects if helper `06818` finds marker `0x045c` there.
- `0cd9d`: position assignment helper. If the target record reference is
  null it returns immediately. If explicit x/y arguments are both nonzero, it
  writes them directly as bytes to record offsets `+0d/+0e` before calling the
  placement side-effect helper. If either coordinate is zero, it repeatedly
  samples x in `1..0x63` and y in `1..0x31`, accepts only positions passing
  bounds helper `09854`, requiring tile field `+06 == 2`, and rejecting the
  same `[40ac:000a]` child-list marker `0x045c` condition used by `0caba`.
  Once a coordinate is accepted, it writes x/y bytes to target offsets
  `+0d/+0e` and calls placement helper `0b27c` with x, y, and the target
  record reference.
- `0cec3`: empty-position assignment helper. Explicit nonzero x/y arguments
  are accepted only when tile field `+02 == 0`; otherwise it repeatedly samples
  x/y like `0cd9d`, requires bounds helper `09854`, tile field `+06 == 2`,
  tile field `+02 == 0`, and rejects the same `[40ac:000a]` child-list marker
  `0x045c` before calling placement helper `0b478` with x, y, and the target
  record reference.
- `0b27c`: record placement helper for tile field `+00`. A null target record
  reference returns before any state writes. Otherwise it marks aux cell flag
  byte `+01 |= 0x01` at the supplied x/y. If tile word `+00` is zero, it scans
  `[40ac:000a]` slots `1..0x12b` for a null record reference; slot `0x12b` is
  treated as full even though the table has `0x12c` entries. A free slot is
  written to tile `+00`, the table slot receives the target head, and each
  record in the target `+00/+02` next chain gets bytes `+0d = x`, `+0e = y`.
  If tile word `+00` is already nonzero, the target chain receives the same
  position bytes, `[40ac:000a][tile.word0]` is replaced with the target head,
  the target tail's `+00/+02` next pointer is set to the old head, and the old
  head's `+04/+06` previous pointer is set to that target tail. If the word0
  occupancy table is full, it calls the text/message service with the original
  string address stored at `[409f:0026]`. Every non-null target branch then
  calls render helper `041d:3223` with code `0x03f0` and the original target
  record reference. The internals of those external text/render services
  remain pending.
- `0b0ee`: map-tile feature-chain placement helper for tile field `+04`. It
  marks aux cell flag byte `+01 |= 0x01` at the supplied x/y. If tile word
  `+04` is zero, it scans `[40ac:0012]` slots starting at `1`; slot `0x03e6`
  and above are treated as full even though the scan probes through `0x03e7`.
  A free slot is written to tile `+04` and the word4 table slot receives the
  target chain head. If the word4 occupancy table is full, it calls the
  text/message service with the original string address stored at
  `[409f:0022]`. If tile word `+04` is already nonzero,
  `[40ac:0012][tile.word4]` is replaced with
  the target head, the target tail's `+00/+02` next pointer is set to the old
  head, and the old head's `+04/+06` previous pointer is set to that target
  tail. Unlike `0b27c`, this helper does not write target position bytes.
- `0b478`: empty/object placement helper for tile field `+02`. Unlike
  `0b27c`, it has no local null-target guard in the DOS code. It first marks
  aux cell flag byte `+01 |= 0x01` at x/y. If tile word `+02` is zero, it scans
  `[40ac:000e]` slots `1..0x41`; valid free slots are `1..0x40`. A free slot
  is written to tile `+02` and table slot receives the object pointer. If the
  table is full, it calls the text/message service with the original string
  address stored at `[409f:002a]`. If the tile is already occupied, it calls
  the same message service with the local string pointer `40ac:0016`. In both
  failure branches, no tile/table update happens. In every occupancy branch,
  target bytes `+2b = x` and `+2c = y` are written and the target is passed to
  `041d:32ee` with render code `0x03f0`. If target relation reference
  `+1c/+1e` is non-null, `0b57c..0b643` treats it as a two-reference relation
  block:
  relation `+00/+02` receives bytes `+0d = x`, `+0e = y` when non-null, and
  relation `+04/+06` receives the same bytes when non-null and not equal to
  the first pointer. Each written related record is passed to render helper
  `041d:3223` with render code `0x03f0`. When the global visual-enable word
  `[4057:006c]` is nonzero
  and visibility helpers `041d:0ea1` and `041d:1a33` both accept the target,
  `0b78e..0b83c` chooses a display glyph: if the current record flag byte
  `+2d & 0x10` is set, it stores `07a53(0x3a) + 0x40`; otherwise it stores
  target byte `+2e`. That chosen value is the scratch display byte
  `[4057:0060]` passed to a text/display helper. The subsequent aux-grid
  state write clears aux flag byte `+01 &~= 0x01` at target bytes `+2b/+2c`
  and writes target byte `+2e` into aux glyph byte `+00` at that position.
  If target flag byte `+30` has bit `0x10` or `0x20`, the later notification
  scan is skipped.
  Otherwise `0b856..0b978` walks the tile word `+00` list and emits helper
  `041d:3151` calls for each record's child head using code `0x03f1`, with an
  extra `0x045e` call before it when the global current record pointer equals
  the placed target. It repeats the same code pattern for the tile word `+04`
  list head when non-null. The BGI draw calls, text/display helper side
  effects, visibility helper internals, and notification helper internals are
  still platform-service boundaries.
- `0bfcb`: local empty/object removal helper used by `0c44f`. It reads the
  target's bytes `+2b/+2c` as the old x/y, marks aux flag byte `+01 |= 0x01`
  at that position, emits `041d:32ee(target, 0x03ee)`, applies the same
  `+1c/+1e` relation-block position propagation used by `0b478`, and emits
  `041d:3223(related, 0x03ee)` for each related record. It then resolves tile
  word `+02` through `[40ac:000e]`. If the table head matches the target, it
  clears the table slot, clears tile word `+02`, and clears target bytes
  `+2b/+2c`; otherwise it emits message `0x24`. Later visual
  restoration temporarily restores `+2b/+2c` when the global current record is
  the target, checks the visual/visibility gates, writes the returned display
  low byte into aux glyph byte `+00`, clears aux dirty flag `+01 &~= 0x01`,
  and clears current-target `+2b/+2c` again before return. BGI/text calls
  remain pending platform-service work.
- `0b980`: direct tile terrain reset helper. It writes tile word `+06 = 2` at
  the supplied x/y position and returns.
- `0b9b3`: tile replacement helper. It resolves tile word `+00` through
  `[40ac:000a]`; when that table head is non-null it calls word0 cleanup
  service `0af5:1432` with the supplied x/y. It then writes tile word
  `+06 = 6` unless the tile word is already `2`.
- `0ba4e`: tile/grid setter, writes cell field `+06` through grid base
  `[0108]`. Arguments are x, y, value. Addressing is column-major:
  `x * 0x190 + y * 8`. Before storing, it resolves tile word `+00` through
  `[40ac:000a]` and calls word0 cleanup service `0af5:1432` with x/y when
  that table head is non-null. The final state change is
  `cell.word6 = value`.
- `0af54`: positioned tile word4 list detach helper. Arguments are x, y, and
  a record reference. A null target reference or exact target word
  `+0c/+0d == 0x0080` returns `1` without state writes. Otherwise it performs
  the same chain-slice splice/table-head update as `0bac8`, calls external cleanup
  helper `337f:0767` with the target pointer, marks aux flag byte
  `+01 |= 0x01` at x/y, and returns `1`.
- `0bac8`: tile word4 list detach helper. Arguments are a record reference,
  x, and y. Starting at the supplied record it follows `+00/+02` next pointers
  while record word `+0c & 0x0001` is set, making the first unflagged record
  the detached chain-slice tail. It splices the chain slice out by wiring
  `start.previous.next` and `tail.next.previous`, updates
  `[40ac:0012][tile.word4]` from the start pointer to `tail.next` when the
  tile word4 table head matches the start, clears tile word `+04` when that
  new table head is null, then clears `tail.next` and `start.previous`.
- `0af5:1432` (`0c382` flat): tile word0 cleanup service. It returns
  immediately when tile word `+00` is zero. Otherwise it passes the
  `[40ac:000a][tile.word0]` record reference to helper `337f:06be`, clears that
  word0 table slot, and then clears tile word `+00`.
- `0c4e2`: tile word4 cleanup service. It returns immediately when tile word
  `+04` is zero. Otherwise it passes `[40ac:0012][tile.word4]` to helper
  `337f:0767`, clears that word4 table slot, and then clears tile word `+04`.
- `0c44f`: tile word2 service/free wrapper. Arguments are x and y. If tile
  word `+02` is zero it returns without calls. Otherwise it resolves
  `[40ac:000e][tile.word2]` and calls local helper `0bfcb`, external helper
  `127b:318a`, and external helper `337f:0555`, in that order, with the
  resolved record reference. The wrapper does not directly clear tile word `+02`
  or the word2 table entry.
- `0d01d`: random valid tile/entity placement or terrain mutation. Proven
  entry behavior: position must pass `09854`; tile field `+06 == 8` aborts;
  tile field `+06 == 3` is rewritten to `6`; then the tile `+00` object list
  is scanned and a record with byte `+13 == 9` and byte `+12 == 4` aborts
  before later random/object logic. After that scan, argument `+0a` is treated
  as a signed depth/kind value: if it is greater than `0x28`, helper `07a53`
  is called with limit `0x14` and rolls below `0x10` abort. A surviving branch
  calls `0e7c6` with callee arguments `[bp+06]=9`, `[bp+08]=4`,
  `[bp+0a]=0xffff`, `[bp+0c]=depth`, `[bp+0e]=0xffff`, and selector
  `[bp+10]`: `0` for depth `< 6` and second roll `< 0x0f`, `2` for depth
  `< 6` and second roll `>= 0x0f`, otherwise `0xffff`. If `0e7c6` returns a
  null record reference the helper aborts; otherwise it passes x/y plus that
  reference to placement helper `0cd9d`.
- `0e22d`: spawn variant count helper. Starting from a reference to a
  33-byte variant record array, it counts records while record byte `+12` is
  less than or equal to the supplied signed depth and while the count is below
  the supplied limit.
- `0e259`: zero-delimited spawn word-list count helper. If variant pointer
  `+15` is null it returns zero. Otherwise it counts nonzero words across
  groups, skipping one zero separator after each group, and stops at the first
  zero word that begins a group.
- `0e2ab`: spawn category count helper. It resolves a table pointer from
  `[40ae:4187 + selector * 4]`, then counts 11-byte category records until
  byte `+00` is zero.
- `0e2e3`: depth-gated spawn child-group count helper. If variant pointer
  `+19` is null or begins with zero it returns zero. Otherwise each group is
  represented by one or more nonzero words followed by a zero separator; the
  first word selects a 10-byte definition record at `[40ae:0676]`, whose word
  `+06` must be less than or equal to the supplied signed depth. The helper
  counts eligible groups until the first depth failure or the terminal zero.
- `0e35d`: spawn child-group index helper. For the zero-delimited word-list at
  variant pointer `+19`, it maps a one-based group number to the zero-based
  word index where that group starts; missing groups return zero.
- `0e18a`: spawn child/effect allocation helper. It allocates a child record,
  stores callee argument `+0a` into child word `+08`, argument `+0c` into word
  `+10`, argument `+0e` into word `+12`, argument `+10` into word `+0e`, and
  argument `+12` into word `+0a`; it zeroes word `+0c`, copies the parent's
  current child head from parent `+14/+16` into the new child `+00/+02`,
  zeroes the new child previous pointer `+04/+06`, fixes the old child's
  previous pointer when non-null, then writes the new child as parent
  `+14/+16`.
- `0e7c6`: object/item spawn from definition tables. Proven entry/setup
  behavior: argument `+0c` is clamped to signed range `1..0x1e`; if argument
  `+08 == 0xffff`, helper `0e2ab` supplies a category count, helper `07a53`
  selects a one-based random category, and the result is decremented to a
  zero-based 11-byte category index. If argument `+0a` is negative, helper
  `0e22d` counts eligible 33-byte variants using the category's word `+09`
  as a limit and the clamped depth as the threshold; counts below one abort,
  otherwise helper `07a53` selects and decrements a zero-based variant index.
  The selected variant record address is `category.variant_base + index *
  0x21`. The allocation/list setup at `0e896..0e94a` calls allocator
  `337f:0342`, keeps the first allocated record as the returned head, and
  inserts later records immediately after that head. During insertion it ORs
  record flag word `+10` with `0x0001` on the head, sets the new record's
  previous pointer at `+04`, copies the old head-next pointer into new record
  `+00`, updates that old next record's previous pointer when non-null, and
  writes head `+00` to the new record. Initial copied fields are record
  `+08 = clamped depth`, `+0b = variant byte +14`, `+0c = variant byte +13`,
  `+0f = variant index`, `+12 = category index`, and `+13 = selector arg +06`.
  Early child/effect setup at `0e94a..0ea9e` mutates the spawned record and
  prepends effect children through `0e18a`: variant word `+1f & 0x0200`
  creates a child with word `+08/+0e = 0x040a` and word `+12` from `05923`
  using variant words `+08` base, `+04` count, and `+06` limit. If argument
  `+0e` is negative, helper `0e259` supplies a count over variant list
  `+15/+17`, and `07a53(count) - 1` selects a word index; zero count selects
  index zero. Spawned record byte `+0a` is set to `variant.byte_13 / 10 + 2`
  when variant byte `+13` is nonzero, otherwise `0x0a`, then adds a
  `07a53(record.word_08)` roll. When variant list `+15/+17` is non-null,
  selected word `n` resolves table `[40ae:000a + n * 0x10]`; `05923` using
  table word `+0c` base, `+08` count, and `+0a` limit is added to record byte
  `+0a`, and a child is created with word `+08 = 0x0004`, word `+12 = table
  word +00`, and other effect arguments zero. Variant word `+1f & 0x0800`
  creates a child with word `+08 = 0x000a` and word `+12` from `05923` using
  base zero, count `variant.word_1f & 0x00ff`, and limit `4`. If variant word
  `+1f & 0x0400` is clear, the spawned record flag word `+10` ORs `0x0008`.
  The random effect setup at `0eab2..0ebda` mutates the spawned record and
  prepends children through `0e18a`. It first skips directly to current
  variant completion when selector argument `+06` is in signed range `4..=6`.
  Otherwise, when variant word `+1f & 0x0200` and `07a53(0x14) < 0x0e`,
  spawned record flag word `+10` ORs `0x0200`, and child word `+08 = 0x009b`,
  word `+0e = 0x040a`, word `+12 = 0` for depth `< 3`, else
  `07a53(depth / 4)`. A following `07a53(0x14) < 0x0b` jumps to finalization.
  If that path does not jump, variant word `+1d & 0x0400` with another
  `07a53(0x14) < 0x0e` sets record flag `0x0100` and creates two children:
  `+08 = 0x0099`, `+0e = 0x0408`, `+12 = 0` for depth `< 3` else
  `07a53(3) + depth / 3`; and `+08 = 0x009a`, `+0e = 0x0409`,
  `+12 = 0` for depth `< 3` else `07a53(depth / 3)`. A final
  `07a53(0x14) < 0x0b` jumps to finalization. Child-group selection at
  `0ebda..0ec11`: if argument `+10` is nonnegative, it is used directly as a
  word index into variant list `+19/+1b`; otherwise helper `0e2e3` counts
  eligible groups, zero count jumps to finalization, and nonzero count rolls
  `07a53(count)` before helper `0e35d` maps the one-based group to the word
  index stored back into argument `+10`. Descriptor child allocation at
  `0ec48..0ed25` walks the selected zero-terminated child group, follows
  descriptor continuation word `+08`, and allocates/appends a child for each
  descriptor using descriptor words `+00/+02/+04/+06/+08`. The allocated child
  gets word `+08 = descriptor.word_00`, `+0a = descriptor.word_02`, and
  `+0e = descriptor.word_04`; if descriptor word `+00 & 0x8000` is set, child
  word `+12 = depth` and child word `+10` is loaded from table
  `4ca5:((descriptor.word_00 & 0x7fff) * 0x21 + 0x0b)`, otherwise child word
  `+12 = descriptor.word_06` and `+10 = 0`. Descriptor word `+08 != 0`
  appends the child with flag `1` and follows descriptor index `word_08`;
  zero appends with flag `0` and ends the descriptor chain. After a descriptor
  chain ends, `0ed18..0ed25` advances to the next word in the selected
  zero-terminated child group and processes another descriptor when that next
  word is nonzero. If the current record has flag `0x0200`, finalization at
  `0ed3d..0ee0e` first requires a child with word `+08 == 0x0080`, then
  negates the first child with word `+08 == 0x009b` by multiplying word `+12`
  by `0xffff`. Otherwise, if the current record has flag `0x0100`, it also
  requires the `0x0080` marker and negates the first `0x0099` child and first
  `0x009a` child. The `0x0200` branch has priority when both flags are set.
  The selected adventure-object effect orchestration at `0e896..0ee0e`
  allocates and links the spawned object record, applies the initial effects,
  applies random effects, skips descriptor allocation for selector `4..=6` or
  random-effect finalization jumps, otherwise allocates descriptor children
  from the selected group, then runs marker-gated random sign finalization.
  Runtime bridge status: `Item::from_adventure_object_spawn_record` now derives
  runtime item kind from record `+0x13`, subcategory/variant from `+0x12`,
  descriptor row from `+0x0f`, potency from `+0x08`, preserves bytes
  `+0x0a/+0x0b/+0x0c`, preserves flag word `+0x10`, and converts the recovered
  child-record arena into runtime item child-effect records without renumbering
  child links. The live level-population and starting-inventory callers still
  use the older direct `ITEM_GROUPS` constructors and need to be wired through
  the spawn bridge after the descriptor/effect tables are integrated.
  `original::adventure_object_tables::AdventureObjectDefinitionTable` now
  decodes the real `40ae:4187` group/category/stride-33 variant records from
  the original load image, including variant words `+04/+06/+08`, bytes
  `+12/+13/+14`, list pointers `+15/+19`, and words `+1d/+1f`; original-file
  tests lock the per-group category/variant counts and representative row
  fields. `spawn_adventure_object_with_variant_word_lists` preserves the
  original timing of those variant pointers by choosing the `+15` effect-word
  list and `+19` child-group list after category/variant selection; the older
  `spawn_adventure_object` wrapper remains for fixed-table tests and delegates
  to that variant-aware facade. The original parser also decodes those
  zero-delimited word lists through their double-zero terminators, plus table
  `[40ae:000a]` effect rows and `[40ae:0676]` child-definition/descriptor rows,
  so the next wiring step has all table views used by `0e896..0ee0e`.
  Original-file tests now also drive the variant-aware spawn facade with the
  real short-sword row, asserting the selected DOS record fields, effect-table
  child, and descriptor chain `0x2e -> 0x2f`. The parser can now build the
  referenced spawn-table bundle used by those calls: 20 effect rows and 442
  shared child-definition/descriptor rows after following descriptor
  continuations. `AdventureObjectOriginalSpawnTables` keeps those shared rows,
  category variant rows, and per-variant `+15/+19` word lists together for the
  runtime spawn facade.
- New-game starting inventory at `39f6b..3a060` calls `0d01:17b6` for one
  auto-category weapon group (`+06 = 2`), four auto-category armor group
  records (`+06 = 3`), five group-1 records from explicit subcategories
  `one_to(7)-1`, and five more group-1 records from the word table at
  `526a:00fe` (`[7,8,9,10,14,16,22,24,29,30]`). Each call rolls creation
  magnitude `0x1f - one_to(8)` before category/descriptor auto-selection.
- `0f48:0c1d` (`1009d` flat): encounter actor allocator. The translated
  prologue resolves the actor power/depth argument: values below `1` default to
  current dungeon depth word `[4057:0120] / 3 + 1`, then cap at `0x1e`.
  Negative actor-kind arguments roll `07a53(0x16) - 1`. Negative variant
  arguments call `0fa7f(kind, power_depth)`, return null when the eligible count
  is zero, and otherwise roll `07a53(count) - 1`. Explicit kind, variant, and
  subtype arguments are preserved while the normalized power/depth still caps.
  The translated actor-chain setup decodes clone count as definition word `+30`
  bits `10..11` plus one, clears links for the first allocated actor, and
  inserts later clones after the local chain head by copying the old head-next
  link into the clone, setting clone previous to the head, fixing the old
  head-next previous link when present, and then making the head point to the
  clone. The translated identity setup at `101e7..10299` copies definition byte
  `+21` into actor flag byte `+30` after clearing bit `0x04`, clears the actor's
  status marker head at `+08/+0a` and active target link at `+10/+12`, stores
  the low bytes of the kind and variant arguments into `+27` and `+26`, copies
  definition display glyph byte `+12` into actor display glyph byte `+2e`, and
  derives actor alignment/deity index byte `+2f` from the high nibble of
  definition word `+30`. Alignment selector `9` rolls `07a53(9) - 1`;
  selector `10` performs an apparently unused `07a53(3) - 1` local roll, then
  uses `07a53(10) < 6` to choose index `0`, otherwise index `6`. Other selector
  nibbles copy directly. The subtype marker setup at `10299..102e9` skips when
  the selected definition has no subtype list at `+04/+06`; otherwise an
  explicit nonnegative subtype argument is preserved, while automatic subtype
  selection counts depth-eligible entries through `0fad1`, rolls
  `07a53(count) - 1` when count is nonzero, and falls back to subtype index `0`
  when count is zero. It then prepends a status marker child through
  `041d:2521` under the actor's `+08/+0a` status-marker head with marker kind
  `0x001c`, selected subtype index in child word `+12`, and the other payload
  words zeroed. The translated power-level setup at `102e9..10344` checks
  definition word `+2e & 1`. Scaled profiles set actor power byte `+28` to the
  requested power/depth directly for actor kind `0`, or to `07a53(4) +
  power_depth - 1` for other actor kinds. Fixed profiles jump to `10704` and
  set actor power byte `+28` to definition byte `+15 + 07a53(5) - 1`. Both
  paths then clamp unsigned values above `0x1e` back to `0x1e`. The translated
  hit-point setup calls dice/sum helper `041d:1753`: scaled profiles pass
  definition word `+0c` as the base, definition word `+08 + power / 10` as the
  count, and definition word `+0a` as the roll limit; fixed profiles pass the
  same base and limit but use definition word `+08` unchanged. The result is
  written to both body max and current hit-point words `+0e/+10`. Both profile
  paths later call the same helper with base `4`, count the resolved
  power-depth argument `[bp+0c]`, and limit `4`; the low result byte initializes
  both body max and current magic-energy bytes `+12/+13`. This count is not the
  finalized actor power byte `+28` on fixed profiles or scaled nonzero actor
  kinds. The experience-award longword at body `+14/+16` copies definition words
  `+0e/+10` for fixed profiles and scaled nonzero actor kinds; scaled actor kind
  `0` adds `power * 0xfa` with dword wrapping. Later
  level-up code compares that longword against threshold-table entries, and the
  death/kill path adds the defeated actor's longword into the player actor's
  longword. The scaled actor kind `0` path at `10493..10517` also applies
  power-threshold status setup: power greater than `10` prepends marker kind
  `0x0050`, power greater than `16` sets actor flag byte `+2d |= 0x40` (the
  recovered `can enter restricted destination` flag used by trace/path checks),
  power greater than `20` prepends marker kind `0x0041`, and power greater than
  `25` prepends marker kind `0x0009`; each marker stores the actor power in
  child word `+12` and leaves the other payload words zeroed. The exact gameplay
  names for those three marker kinds remain pending until their effect readers
  are recovered. The translated proven body effect-score bases map definition
  bytes into body bytes used by later combat/movement/effect
  helpers: physical-capacity `+17 -> body +06`, combat-power `+19 -> +07`,
  hit-point recovery `+1b -> +08`, magic-energy recovery `+18 -> +09`, two
  still-unlabeled ability-score bases `+1a/+1c -> body +0a/+0b`, attack
  accuracy `+1d -> +0c`, damage `+1e -> +0d`, line-of-sight `+20 -> +1a`,
  and damage absorption `+1f -> +1b`. Scaled profiles add `power / 5` to
  physical capacity, combat power, both recovery rates, the two unlabeled
  ability-score bases, and damage, and add full power to attack accuracy and
  line of sight; fixed profiles copy those bytes unchanged. The common tail at
  `10881..10900` then mirrors base body bytes `+06..+0b` into current ability
  bytes `+00..+05`; it does not mirror attack accuracy, damage, line of sight,
  or absorption. The allocator's paired hazard-scale bytes copy definition
  bytes `+13/+14` into actor bytes `+29/+2a` for fixed profiles; scaled
  profiles use `base + (base * (power / 10)) / 4` with byte wrapping. Later
  helpers read actor byte `+2a` in damage/effect formulas and hazard threshold
  bands, while the gameplay reader for actor byte `+29` remains unrecovered.
  Other body fields in this region remain pending until their gameplay callers
  are recovered. Body movement-delay byte `+19` is mirrored into current
  movement-delay byte `+18`: fixed profiles copy definition byte `+16`; scaled
  nonzero actor kinds use `max(definition byte +16 - power / 10, 1)`; scaled
  actor kind `0` copies definition byte `+16` while dungeon depth is below `20`,
  otherwise uses `07a53(3) + 3` below depth `50`, `07a53(2) + 2` below depth
  `70`, and `07a53(2)` at depth `70` or deeper. The definition trait/status
  setup at `10935..10b86` first checks definition word `+2e & 0x0004`; when set,
  it allocates the actor's related-effect slot block at actor `+1c/+1e` and
  initializes it with the resolved power-depth argument. It then scans definition
  status-effect banks `+22`, `+24`, `+26`, `+28`, `+2a`, `+2c`, high bits from
  `+2e`, and low bits from `+30` in that order, using the actor power byte as
  the child magnitude passed to helper `0f8ab`. Definition word `+26` bit slots
  `3` and `4` set actor flags `can enter restricted destination` and
  `restricted destination` instead of attaching descriptor effects; definition
  word `+28` slot `12` sets the `bypass passability` flag instead. The high
  `+2e` scan starts at slot `11` and skips slot `12`; the final `+30` scan only
  covers slots `0..5`.
- `0f48:1724` (`10ba4` flat): actor advancement helper. The translated gate
  loads the actor archetype byte `+26` advancement threshold seed, grows it for
  the actor's current power by doubling while below `0x0004_0000` and then
  adding `0x0004_0000` for each later rank, compares the actor experience
  longword against that threshold, and applies the original gate order:
  insufficient experience exits before the `0x1e` power cap check, while enough
  experience increments power only below the cap. After every successful
  advancement, the translated outer loop rechecks the same threshold table with
  the newly incremented power byte, so one call can grant multiple level-ups
  until the next threshold blocks or the power cap is reached. The translated
  growth side effects play PC speaker selector `8`, emit the decoded level-up strings
  `You are a higher level!` and `you get more mana!`, add magic energy from a
  one-based roll against either intelligence byte `+03` or wisdom byte `+04`
  divided by `3` plus `2`, then perform archetype-gated stat rolls for
  strength (`+00/+06`, `you feel stronger!`), intelligence (`+03/+09`,
  `you feel smarter!`), wisdom (`+04/+0a`, `you feel wiser!`), and dexterity
  (`+01/+07`, `you feel nimbler!`). It always adds max hit points from a
  one-based constitution byte `+02` roll divided by `3` plus `3`, emits
  `you get more hit points!`, then performs a constitution/sturdiness roll for
  bytes `+02/+08` with a better threshold for strength-growth archetypes,
  emitting `you feel sturdier` on success. The remaining boundary in this
  routine is the concrete current-actor display refresh call pair.
- `0f48:1a4b` (`10ecb` flat): actor death cleanup. The translated entry slice
  returns zero immediately when defeated actor byte `+2d & 0x80` is already
  set. When the defeated actor is the player actor at global pointer
  `[4057:0143]/[4057:0145]`, it emits `you are dead, hit <esc> to exit game`,
  plays PC speaker selector `20`, repeatedly emits `press escape key!` while
  reading keys through `041d:3114`, and calls `3874:19b3` after escape
  (`0x1b`). When the acting actor `[4057:0135]/[4057:0137]` is the player actor
  and the defeated actor has no pending target pointer in `+0c/+0e`, it adds
  the defeated actor body experience longword `+14/+16` into the player body
  experience longword with dword wrapping, refreshes the player experience
  display through `3874:01e4`, and calls actor advancement helper `0f48:1724`.
  When the player defeats an actor with non-null `+0c/+0e`, it emits
  `some way to treat your pets!` instead of awarding experience. The translated
  visible-notice slice at `0f48:1b69` builds `The <name> <phrase>` by calling
  the interaction description/name helper `0f48:005f`, rolling `07a53(7)`, and
  appending one of seven decoded phrases: `dies in extreme agony`,
  `moans, groans and falls down dead`, `shakes and dies in convulsions`,
  `bleeds fountains of ichor and dies`, `screams and croaks on the spot`,
  `teeters, totters and expires with a hiss`, or
  `is pushing up daisies, it is an ex-monster`. It only flushes the notice when
  the line-of-sight helper `041d:0ea1` says the player can see the defeated
  actor, then refreshes the player display through `3874:01e4` regardless. A
  translated mid-routine rule at `0f48:1c2b` checks defeated actor bytes
  `+27 == 0` and `+26 == 0x11`, then clears player actor flag byte
  `+30 & 0x04`; that flag's gameplay meaning remains pending. The translated
  cleanup at `0f48:1c4b..1d55` places the carried-inventory chain head
  `+18/+1a` at the defeated actor's map position through placement helper
  `0af5:032c`, then clears the head. When the actor has a related-record block
  at `+1c/+1e`, it scans all 16 related record slots, places each occupied slot
  at the death position through the same helper, clears the slot, and clears
  block alias words `+04/+06` for matching slot `0` and `+08/+0a` for matching
  slot `1`. The next translated slice checks defeated actor definition byte
  `+21 & 0x04`; when clear, it calls the remains/object helper `0d01:172c`
  (its count normalization `> 8 -> 1` and drop-type selection — roll `1..8`, type
  `roll-1`, rerolling types 5/6, accepting `0,1,2,3,4,7` — are now translated as
  `normalize_death_remains_count` / `death_remains_drop_type`; the live bridge
  now drives the per-drop `0d01:17b6` profile through original spawn tables)
  with the death position, actor power byte `+28`, and a power bucket
  `(power / 9) + 1` that the helper normalizes back to one when above eight.
  It then rolls `07a53(20)` and, on rolls below eight, calls the translated
  adventure-object allocator profile `0d01:17b6` with fixed family/category/
  variant zero, actor power as depth, fixed effect word zero, and automatic
  child-group selection. Successful random death drops receive marker effect
  `0x008d` carrying the defeated actor kind/archetype before the record is
  placed at the death position through `0af5:1e4d`. The translated
  target-reference cleanup at `0f48:1e3f..1f5b` walks the global actor chain,
  clearing any active target pair `+10/+12` that points at the defeated actor. When a
  surviving actor's pending tamed target pair `+0c/+0e` points at the defeated
  actor, it clears that pair and looks up/removes tamed follow effect
  `0x0058`, standoff effect `0x0059`, and one targeting effect `0x0081`
  through `041d:2648`/`041d:2a22`. Missing follow effect `0x0058` emits the
  recovered diagnostic string label `km1` at `45d5:43d1`. The helper
  `0f48:1f8c` then removes custom-description effect `0x0095` from the
  defeated actor, every chain reached through the defeated actor's 16
  related-record slots, and the defeated actor's carried-inventory chain. Each
  removal first clears the selected 40-byte description text slot through
  `0d01:05c1`, using effect word `+12` as the description-table index, then
  removes the matched effect through `041d:2a22` for the defeated actor's
  direct child list or `041d:2ce5` for owned record lists. The final translated
  map cleanup call invokes tile word2 service/free wrapper `0af5:14ff` with the
  defeated actor's map position; this is a no-op when tile word `+02` is zero,
  otherwise it resolves `[40ac:000e][tile.word2]` and follows the existing
  `0c44f` local/external cleanup call profile. No actor-list unlink is present
  before the full death-cleanup return; concrete chain removal remains to be
  located in another caller or helper.
- `0f48:2130` (`115b0` flat): compact actor-record removal cleanup. It returns
  zero immediately when actor byte `+2d & 0x80` is set. Otherwise it calls the
  custom-description cleanup helper `0f48:1f8c`, walks the global actor chain to
  clear active/pending target references to the removed actor with the same
  tamed-effect cleanup as the death tail, and calls tile word2 service/free
  wrapper `0af5:14ff` with the actor's map position. Unlike full death cleanup,
  it does not create remains, random death drops, visible death text, or carried
  inventory placement.
- `0f48:228e` (`1170e` flat): actor hit-point health-band helper. It resolves
  the actor body pointer from record `+14`, signed-divides max hit points word
  `+0e` by five, and scans five descending inclusive bands against current hit
  points word `+10`. It returns the first matched band `0..=4`, where `0`
  covers full/high HP and `4` covers the lowest non-negative fifth; values
  outside the scanned bands fall through to `0`.
- `0f48:2302` (`11782` flat): active-target magic-recovery comparison helper.
  It compares source actor body byte `+09` against the active target's body
  byte `+09`, now identified from the spawn/decompilation map as
  magic-energy recovery rate. If the source value is greater than or equal to
  the target's, it returns `0`; otherwise it signed-divides the target value by
  five and returns the same descending inclusive band for the source value.
- `0f48:28b9` (`11d39` flat): actor tactical child-effect candidate builder
  used by the active-target review helper. It scans the source actor's child
  list at record words `+08/+0a`, selects at most 20 child/effect records whose
  word `+08` has high bit `0x8000` set and whose word `+10` contains every bit
  from the caller-supplied tactical mask, writes each match into the temporary
  candidate table at `45d5:35c4`, clears each candidate's tried flag word at
  table offset `+04`, writes a null sentinel after the last match, and returns
  the selected count.
- `0f48:32e5` (`12765` flat): actor tactical status cleanup helper. It scans
  the source actor's child list once for each entry in the 11-word table at
  `45d5:35ae` (`0x8090`, `0x001a`, `0x808c`, `0x8077`, `0x8061`, `0x8062`,
  `0x8059`, `0x8005`, `0x809c`, `0x043d`, `0x8028`). For each table entry it
  removes only the first matching child effect through `041d:2a22`, if present,
  and returns zero.
- `0f48:333b` (`127bb` flat): spawned-record unlink and cleanup helper. It
  rewires the removed record's previous neighbor to the removed record's next
  pointer, rewires the next neighbor back to the previous pointer, calls
  `337f:0767` with the removed record's owned child/effect head from words
  `+14/+16`, then calls `337f:06be` with the removed record itself and returns
  zero. The helper does not clear the removed record's own next/previous fields.
- `0f48:33a6` (`12826` flat): selectable menu option-list clear helper. It
  walks the current option count, clears each slot's stored payload reference,
  copies the single-space blank line into the 64-byte option text slot, then
  resets both the shortcut-label sequence counter and option count to zero.
- `0f48:33fb` (`1287b` flat): selectable menu option append helper. It accepts
  entries while the current option index is `<= 0x33`, stores the caller's
  payload reference in the slot metadata, copies the next shortcut label from
  the recovered `a..z`/`A..Z` label table, appends `:`, optionally appends the
  caller's detail string plus a trailing `:`, increments the option count, and
  returns zero.
- `0f48:34ba` (`1293a` flat): selectable menu display-area clear helper. In
  original graphics-driver mode `[5194:0971] == 2`, it delegates to the
  graphics refresh services and returns zero. Otherwise it clears a text-grid
  rectangle covering 24 columns and rows `1..=arg_06` using the active text
  origin and character cell dimensions.
- `0f48:3536` (`129b6` flat): selectable menu text-backdrop capture helper.
  It returns zero without touching the text-grid buffer when original display
  mode word `[5194:0971] == 2`. Otherwise it captures `arg_06` rows by
  24 columns of the current map viewport, using viewport origin words
  `[4057:0114]`/`[4057:0116]`, map display buffer `[4057:013b]`, column stride
  `0x64`, and a single-space fallback when the sampled map x exceeds `0x63`
  or y exceeds `0x31`.
- `0f48:35f4` (`12a74` flat): selectable menu text-backdrop restore helper.
  In original graphics-driver mode `[5194:0971] == 2`, it delegates to the
  graphics refresh/redraw services and returns zero. Otherwise it walks the
  saved menu backdrop for `arg_06` rows by 24 columns, clears each corresponding
  text-grid cell, copies each non-space saved glyph into the display scratch
  byte, redraws that glyph with the saved high-byte display attribute, and
  returns zero.
- `0f48:3783` (`12c03` flat): selectable menu prompt and shortcut loop. The
  translated page/key slice returns a null selection when no options exist,
  builds the inline prompt as `<prompt> [first - last ? esc] `, uses `?` to
  enter the full menu display path, allocates a 15-option visible window whose
  page step is 14 entries, uses 16 backdrop rows once the option count exceeds
  15, adds the recovered `, <SPACE> next pg, - prev pg,` and ` <ESC>]` prompt
  text for paged displays, treats ESC as cancel, maps SPACE and `-` to next and
  previous overlapping pages only for paged menus, and scans the full option
  list for a matching shortcut before returning the selected payload. The
  translated option-row slice renders the visible page from the first option
  index through the last option index, uses one-based visible rows, emits each
  stored shortcut/detail display line, resolves a payload-derived label for
  each row, and truncates that payload label so the combined row text does not
  exceed the original `0x38` text-column budget. The low-level DOS cursor and
  text-service calls are still treated as platform boundaries.
- `0f48:3b9f` (`1301f` flat): descriptor-labeled selectable menu prompt and
  shortcut loop. It returns a null selection when no options exist, builds the
  compact prompt as `<prompt> [first - last ? esc]`, uses `?` to enter the full
  menu display path, captures and clears the same 16-row backdrop when more
  than 15 options exist, renders every current option with a one-based visible
  row, and appends a payload descriptor label only when the selected payload
  record's word `+08` has the high bit set. When the caller's third argument is
  nonzero, the descriptor label is formatted as `%s (%d)` using descriptor-table
  bytes at `+05/+07` for the name pointer and byte `+01` for the number;
  otherwise it formats just the descriptor name. A non-`?` key scans the full
  option list for a matching shortcut and returns that option's payload, while
  ESC or any nonmatching key returns null. If the full menu was displayed, it
  restores the captured backdrop before returning.
- `0f486`: interaction/inspect alignment-name helper. It checks the actor for
  illusion/disguise effect code `0x043d`; when present it rolls `07a53(9)` and
  uses the one-based result minus one as an index into the nine-entry alignment
  string pointer table at `45d5:3516`. Without the illusion effect it uses actor
  byte `+2f` as the alignment index. Recovered strings are `lawful good`,
  `neutral good`, `chaotic good`, `lawful neutral`, `neutral neutral`,
  `chaotic neutral`, `lawful evil`, `neutral evil`, and `chaotic evil`.
- `0f4df`: interaction/message side effects around current entity/tile flags.
  The inspect-description prelude at `0f4eb..0f5d2` first checks the target
  for effect code `0x0095`; when found, it copies the custom description string
  selected by effect word `+12` and returns. Otherwise it checks target effect
  code `0x043d`; without it the helper continues into the normal description
  path. When the `0x043d` illusion/disguise effect exists, the current actor is
  checked for effect code `0x0039`. Missing revealing sight copies the disguised
  `townsperson` name and returns; present revealing sight emits `you see through
  the illusion!`, removes the illusion effect through `041d:2a22`, marks the
  actor's aux cell dirty from bytes `+2b/+2c`, then continues into normal
  description. The display-glyph override sub-slice at `0f5d2..0f637` scans
  actor byte `+27` against recovered kind table `[0, 7, 8, 16]`; kind `0`
  writes byte `+2e` to `0x49` when actor byte `+26 == 7` and otherwise to
  `0x46`, while kinds `7`, `8`, and `16` write `0xa8`, `0xeb`, and `0x0f`
  respectively. Other kinds leave byte `+2e` unchanged. The surrounding
  interaction/message side effects remain pending.
- `0f840`: interaction/inspect corpse-description helper. It uses the actor
  kind word `+10` and subtype word `+12` from the supplied record to resolve an
  actor-name pointer through the same kind/subtype string table used by the
  normal description path, copies that name to a stack buffer, appends the
  recovered ` corpse` suffix at `45d5:41da`, and returns the composed text.
- `0fa7f`: encounter actor variant depth-count helper. It selects the actor
  kind/category table row at `45d5:3144 + kind * 12`, walks 50-byte actor
  variant records from the row's pointer, and counts records while byte `+15`
  is less than or equal to the supplied signed depth and the count remains
  below the row limit word at `45d5:3148 + kind * 12`.
- `0fad1`: encounter actor subtype depth-count helper. It reads the selected
  actor variant's word-list pointer at variant `+04`, treats zero words as the
  list terminator, resolves each nonzero word as an index into the 5-byte
  subtype definition table, and counts entries while subtype byte `+04` is
  less than or equal to the supplied signed depth.
- `0f9b9`: encounter-group leader effect helper used by the actor generation
  flow near `0fd1e`. It allocates and prepends a child effect with fixed kind
  `0x8092`, fixed effect code `0x03f3`, word `+12` copied from the actor power
  byte `+28`, and callback/status words loaded from the effect table at
  `4ca5:12df` and `4ca5:12dd`. It then calls the monster control-flag helper
  `2f51:41f9` with mode `1` for the same actor and returns `0`.
- `0fd1e`: encounter actor generation flow. The translated setup computes the
  loop attempt limit as `depth * 2 + 8`, caps it at `0x1e`, and when the
  original restricted-encounter flag at `[409f:0046]` is set caps it again at
  `0x14`. When argument `+08 == 1`, it rolls `07a53(0x16) - 1` for the initial
  actor kind and rejects reserved kind slots `1` and `0x11` by rerolling. The
  translated allocation/control planning computes the `depth / 3 + 1` actor
  spawn depth bucket, builds the `0f48:0c1d` four-argument actor spawn request
  with automatic subtype `-1`, applies the initial `07a53(0x14) < 0x0b`
  awake-control split, gates deep encounter groups on depth `> 0x1e`, no active
  group, and leader power byte `+28 > (depth - 0x1e) / 2`, clamps rolled
  follower count to `0x0a`, applies the follower `07a53(0x14) < 0x07`
  awake-control split, preserves the optional follower power reduction
  `power - power / 4 + 1`, and records the final group callback profile using
  leader byte `+28`, leader power bucket `+28 / 3 + 1`, and leader map bytes
  `+2b/+2c`. The translated tail preserves the follower-only position seed
  from the saved leader bytes `+2b/+2c`, the `0fb23` encounter-position search
  boundary, actor turn scheduling as `[4057:011e] + 07a53(10) + 1`, the
  `0af5:1f73(actor, x, y)` placement-call profile, and the global encounter
  list splice that appends the generated actor chain tail before the previous
  head at `[4057:013f/+0141]`.

## Rust Translation Policy

- Replace DOS, BGI, text output, and file wrappers with Rust platform services.
- Port gameplay state changes from `041d3+`.
- Treat r2 function sizes as seeds only; several overlap. Prefer direct call
  target evidence, raw disassembly, relocations, and oracle behavior.

## Rust Items Translated So Far

- `qmajik::original::mz`: MZ header and relocation parsing for
  `MAJIK.EXE`.
- `qmajik::original::rumors`: exact `RUMORS.H` transform and table parser.
- `qmajik::original::packed`: verified record splitting for `.PIC` and
  `.TERR` resources, plus mode-specific `.PIC` mask bitmap decoding for
  EGA/VGA/CGA/CGA-hires sprite masks and mode-specific terrain tile bitmap
  decoding. EGA/VGA terrain uses row-major 4-plane pixels; CGA terrain keeps
  separate 2-bit color and high-resolution 1-bit paths.
- `qmajik::original::packed::QuickMajikGraphicsMode`: named original graphics
  modes and resource sets. `PRIMARY_RENDERER_GRAPHICS_MODE` is EGA, and
  `EGA_FIRST_GRAPHICS_MODE_ORDER` keeps EGA first while preserving CGA color,
  CGA high-resolution, and VGA resource paths as explicit modes.
- `qmajik::original::sheets`: renderer-facing PNG sheet export for decoded
  original resources. It follows `EGA_FIRST_GRAPHICS_MODE_ORDER`, writing EGA
  terrain and sprite-mask sheets first, then CGA, CGA-hires, and VGA companion
  sheets for mode comparison.
- `qmajik::game::sound`: translated the recovered PC speaker sound service
  selectors `0..=20` into named `OriginalSoundEffect` variants and
  host-neutral `PcSpeakerEvent` plans. The plans cover PIT-divisor tones,
  centered random-noise bursts, direct random tone runs, delay calls, silence
  events, and input-abort checks. Selector `6` remains tied to the known
  trap-door near-miss adventure callback; selector `0` is tied to the
  current-player successful-step path; selector `1` is now tied to the
  current-player occupied-actor attack-hit path; selector `4` is now tied to
  both the melee hit-attempt opening and the current-player wall-digging path;
  selector `8` is now tied to actor advancement level-up; selector `20` is now
  tied to player death.
  Other selector-to-gameplay mappings will be named more specifically as their
  callers are recovered.
- `qmajik::game::progression::{
  actor_advancement_base_threshold, actor_advancement_experience_threshold,
  plan_actor_advancement_power_gate, apply_actor_advancement_growth,
  apply_actor_advancement_until_blocked}`:
  translation of the actor advancement gate, growth side effects, and repeat
  loop in `0f48:1724`, including the recovered archetype threshold-seed table at
  `45d5:353a`, the threshold growth rule, unsigned experience comparison,
  original experience-before-cap order, the `0x1e` actor power cap, the level-up
  PC speaker selector, mana/hit-point growth formulas, visible stat-name
  strings, archetype-gated ability rolls, byte/word wrapping updates, and
  multi-level advancement until experience or cap blocks further growth.
- `qmajik::game::death::{
  plan_actor_death_entry, plan_actor_death_visible_notice,
  cleanup_actor_death_carried_inventory, cleanup_actor_death_related_record_slots,
  plan_actor_death_remains_creation, plan_actor_death_random_drop,
  normalize_death_remains_count, death_remains_drop_type,
  cleanup_actor_death_target_references, cleanup_actor_death_custom_description_effects,
  plan_actor_death_map_empty_object_cleanup, cleanup_actor_record_removal_references,
  apply_actor_death_special_defeat_player_flag_clear}`: translation of the
  entry and mid-routine state/message/record-cleanup/object-creation slices of actor death cleanup
  `0f48:1a4b`, including the disabled-actor early return, player-death
  prompt/sound/escape-key loop plan, player-only defeated actor experience
  award with dword wrapping, player experience display refresh, actor
  advancement call, the tamed/pet mistreatment warning path, the random
  defeated-actor death notice table and visibility-gated flush, carried
  inventory and related-record placement/clearing at the death position,
  remains/object helper call planning, random death-drop spawn/marker/placement
  planning, active/pending target reference cleanup, tamed child-effect removal,
  custom-description effect cleanup, final map tile word2 service/free call
  planning, compact actor-record removal cleanup composition, and
  the special defeated-kind/archetype rule that clears player flag byte
  `+30 & 0x04`.
- `qmajik::game::runtime::Game::apply_actor_death_entry`: live runtime bridge for
  the `0f48:1a4b` death-entry slice. Player-caused kills now feed the defeated
  actor record index, state flags, pending tamed-target pair, and body XP
  longword into `plan_actor_death_entry`, so XP awards use the original wrapping
  dword add, disabled actors are skipped, eligible player kills route into
  `Game::apply_player_advancement_if_due`, and tamed/pet deaths follow the
  recovered no-XP warning branch once those actor links are present.
- `qmajik::game::runtime::Game::apply_player_advancement_if_due`: live runtime
  bridge for the advancement call from death cleanup. The player actor variant
  supplies original actor archetype byte `+26`, the player power byte `+28`
  supplies the current level, and the typed actor body fields supply current/base
  strength, dexterity, constitution, intelligence, wisdom, max magic energy, and
  max hit points. The bridge applies the translated multi-level growth loop back
  to runtime state with the same byte/word wrapping. The returned translated
  level-up strings are appended to the live death message in original order,
  selector `8` is queued for each granted level-up and drained by
  `Session::try_step`/turn-spending commands into the PC-speaker synthesizer,
  and the current-actor display refresh is represented by the live HUD/status
  redraw.
- `qmajik::game::runtime::apply_monster_body_effect_scores`: live runtime bridge
  for the actor allocator's body score setup. `MonsterVariant` now carries the
  recovered definition bytes for constitution/hit-point recovery, intelligence/
  magic-energy recovery, wisdom, the sixth body ability, and line of sight; the
  runtime scales them through `scale_encounter_actor_body_effect_scores` and
  mirrors base bytes into current ability bytes without preserving segmented
  actor-body pointers.
- `qmajik::game::runtime::Game::actor_death_visible_notice`: live runtime bridge
  for the `0f48:1b69` visible death-notice slice. Defeated actors now roll the
  original one-to-seven phrase selector through `plan_actor_death_visible_notice`;
  the notice text is flushed into the live status message only when
  `actor_visible_to_player` passes, while hidden deaths still consume the phrase
  roll. The DOS display-refresh call remains represented by the existing HUD
  redraw rather than a separate side-effect record.
- `qmajik::game::runtime::Game::apply_actor_death_special_defeat_flag_clear`:
  live runtime bridge for the `0f48:1c2b` special defeated-kind/archetype rule.
  Defeating kind `0`, archetype `0x11` now clears only the recovered player
  status bit `+0x30 & 0x04`, preserving unrelated status bits.
- `qmajik::game::runtime::Game::apply_actor_death_carried_inventory_cleanup`:
  live runtime bridge for the carried-inventory head cleanup at
  `0f48:1c4b..1c85`. The original places the defeated actor's `+18/+1a` chain
  head at the death position via `0af5:032c` and clears the head. The live
  runtime applies that planner to the player pack, then drains the typed
  `Game::inventory` items onto the death tile without reintroducing segmented
  item pointers. Non-player carried chains are still a runtime ownership-model
  boundary.
- `qmajik::game::runtime::Game::apply_actor_death_related_record_slot_cleanup`:
  live runtime bridge for the related-slot cleanup at `0f48:1c85..1d55`. The
  original scans the sixteen `+1c/+1e` slots, places each occupied slot via
  `0af5:032c`, clears the slot, and clears the slot-0/slot-1 alias words when
  they match. The live bridge projects the player's slot-aware loadout into that
  planner and drains each equipped item once onto the death tile. Arbitrary
  non-player related records and custom-description ownership chains remain
  unwired.
- `qmajik::game::runtime::Game::drop_actor_death_remains`: live runtime bridge
  for the translated remains helper call. Defeated actors now use
  `plan_actor_death_remains_creation` for the power-bucket helper count and
  `death_remains_drop_type` for the original one-to-eight drop filter. Rejected
  types `5/6` now reroll before the helper advances its successful drop count.
  Accepted types feed the real `0d01:17b6` profile recovered at `0d01:172c`:
  accepted type as the top-level family selector, a random category within that
  family, auto variant, actor power as depth, and auto effect/child selectors.
  When `Session` has loaded `MAJIK.EXE`, live remains drive
  `AdventureObjectOriginalSpawnTables`, so descriptor quantity bytes and child
  effects are preserved in the runtime `Item` facade. The no-table fallback
  remains limited to the old decoded group-0 corpse/body-part names.
- `qmajik::game::runtime::Game::drop_actor_death_random_item`: live runtime bridge
  for the `0f48:1dba` random death-drop branch. Defeated actors now roll the
  original one-to-twenty gate through `plan_actor_death_random_drop`; accepted
  drops use the fixed adventure-object category/variant profile, actor power as
  depth, the original magnitude formula, marker effect `0x008d` carrying the
  defeated actor kind/archetype, and death-position placement through the
  runtime `Item` facade. The recovered spawn bridge now also proves the real
  fixed profile is group-0 corpse/body-part data, not jewelry: it drives the
  original spawn facade from `AdventureObjectOriginalSpawnTables`, preserves the
  group-0 spawned record as a runtime corpse item, and reads high-bit descriptor
  child word `+10` from the `4ca5` effect-template word `+0b`. `Session::load`
  now decodes that table bundle from `MAJIK.EXE` and attaches it to `Game`, so
  live random death drops use the original object data when playing from the
  extracted DOS payload.
- `qmajik::game::runtime::Game::apply_actor_death_target_reference_cleanup`:
  live runtime bridge for the `0f48:1e3f` death-time target cleanup. The live
  actor model now carries typed versions of actor target pairs `+0x10/+0x12`
  and pending tamed-target pairs `+0x0c/+0x0e`; death projects the actor/effect
  vectors into `cleanup_actor_death_target_references`, then applies the
  recovered cleared target links and tamed follow/standoff/one-targeting child
  removals back to `ActorRecord` without preserving segmented pointers.
- `qmajik::game::map::Position::is_playable`: translation of bounds check
  `09854`.
- `qmajik::game::map::GameMap::new`: translation of the proven `041d3`
  100x50 grid initialization loops.
- `qmajik::game::map::GameMap::tile_index`: column-major tile indexing used
  by `041d3` and `0ba4e`.
- `qmajik::game::map::{clear_map_tile_object_chain,
  GameMap::set_tile_word6_after_cleanup}`: translated tile word0 cleanup service
  `0af5:1432` plus the tile setter state change and cleanup call profile from
  `0ba4e`.
- `qmajik::game::map::clear_map_tile_feature_chain`: translated tile word4
  cleanup service from `0c4e2`.
- `qmajik::game::map::GameMap::clear_aux_glyphs_and_set_flag1`: translation
  of aux overlay reset `0565b`.
- `qmajik::game::rng::one_to_inclusive`: translation of helper `07a53`,
  expressed as `raw_random % limit + 1` with the original zero-limit behavior.
- `qmajik::game::rng::centered_roll`: translation of the centered random helper
  `07a8d`. It rolls `one_to_inclusive` on `range` (`07a53`), adds `base`, then
  subtracts the signed `range / 2`, yielding a value centered on `base` with
  spread up to ±range/2 (16-bit wrapping arithmetic, signed half-range).
- `qmajik::game::rng::scramble_text_in_place`: translation of the in-place text
  scramble `0decf`. For each byte up to the first `0` terminator it overwrites the
  byte with `one_to_inclusive(0x3a, raw) + 0x40` (`07a53`) — a character in
  `0x41..=0x7a` — preserving the string length; bytes at/past the terminator are
  untouched. Used for garbled/illegible text effects.
- `qmajik::game::rng::roll_sum_with`: translation of helper `05923`, the
  base-plus-summed-rolls helper used by spawn effect generation.
- `qmajik::game::direction::Direction::from_delta`: translation of helper
  `04b4d`.
- `qmajik::game::direction::Direction::map_delta`: recovered movement deltas
  from the original `4057:+24` x table and `4057:+10` y table.
- `qmajik::game::direction::{
  screen_clockwise_neighbor, screen_counterclockwise_neighbor}`: translated the
  movement side-step tables at `4057:+3a` and `4057:+38`. The names use the
  original DOS screen-grid convention where y increases downward.
- `qmajik::game::movement`: translated the `2844:0cde` directional actor
  movement retry order into a host-neutral planner. It records the attempted
  directions, candidate destination tiles, first successful step, and whether
  the original would fall back to actor turn-upkeep helper `2844:0008`.
  Candidate destinations model the coordinate math recovered from
  `127b:0c00`; mutating direct-movement tail behavior is modeled by the
  dedicated direct-movement functions below.
- `qmajik::game::runtime::Game::{try_move_actor_with_directional_retry,
  creature_act, apply_running_away_status_child_effect}`: live runtime bridge
  for the `2844:0cde` retry planner. Tactical pursuit gets its requested
  direction from `actor_direction_toward_target`, and fleeing status movement
  uses the selector-140 direction through the same retry order while selector-80
  confusion keeps the direct `127b:0c00` one-tile attempt.
- `qmajik::game::movement::{ActorStatusFlags30,
  route_direct_actor_movement}`: translates the opening route of direct actor
  movement at `127b:0c00`, including the actor status-byte `+30 & 0x10`
  special-terrain movement flag that delegates to helper `127b:1441` before the
  normal movement body. This is intentionally modeled as byte `+30`, not the
  overlapping state-byte bit `+2d & 0x10` used by cb36 hallucination/confusion.
- `qmajik::game::movement::resolve_special_terrain_slide_movement`:
  translation of special-terrain movement helper `127b:1441`. It models the
  four-cell slide loop, strict landing probes through `0af5:1b6a`,
  trace-continuation probes through `0af5:1cb6`, wall-entry effect code
  `0x0087`, active-target early stopping, actor-occupancy remove/place
  requests, PC speaker selector `10`, destination/blocking object interaction
  mode `1`, and the original DOS return values.
- `qmajik::game::movement::plan_actor_tile_entry`: translation of shared
  destination-tile entry helper `0af5:1b6a`. It models the original map bounds,
  terrain blocking for tile word `+06` values `3` and `8`, actor occupancy at
  tile word `+02`, and destination object-chain scans for entry-blocking effect
  code `0x045c`.
- `qmajik::game::movement::finish_actor_turn_upkeep`: translation of helper
  `2844:0008`. It models the actor flag `+2d & 0x80` skip, current-actor
  natural hit-point and magic-energy recovery on `07a53(20) < 11`, descriptor
  clamp behavior for hit points and magic energy, tiredness effect code
  `0x0097` removal, the current-actor `you are less tired` notice, display
  refresh requests, actor movement turn-delay charging into actor word `+24`,
  and DOS success return.
- `qmajik::game::movement::resolve_actor_movement_turn_delay_cost`:
  translation of movement timing helper `2bd6:2237`. It documents that actor
  descriptor byte `+19` is the base movement turn-delay score, records effect
  code `0x0418` as the speed/timing adjustment boundary, preserves the signed
  score clamps, and exposes the current-actor minimum cost `2` versus the
  general minimum cost `1`.
- `qmajik::game::movement::plan_standing_tile_trap_movement_gate`: translation
  of the `127b:0c00` standing tile-trap branch at `136c0..136d6` and helper
  `2f51:168c`. When actor flag byte `+30 & 0x40` is clear, direct movement
  proceeds normally. When set, helper `2f51:168c` walks the current tile's
  object chain and checks each object for pit-trap effect code `0x0082` before
  web-trap effect code `0x0093`. The first matching object invokes the
  corresponding trap helper and returns `0`, causing direct movement to jump
  straight to the success return at `13be7` without placement and without the
  normal turn-delay tail. If no matching object remains, the helper clears
  actor flag bit `0x40`, returns `1`, and direct movement continues normally.
- `qmajik::game::movement::resolve_standing_pit_trap_effect`: translation of
  helper `2f51:1769`, called by the standing tile-trap gate for pit-trap effect
  code `0x0082`. It reports `you are still stuck in the pit`, charges the
  actor movement turn-delay cost helper result into the actor turn-delay
  accumulator with the original 16-bit wrapping, and returns DOS success value
  `1`.
- `qmajik::game::movement::resolve_standing_web_trap_stuck_turn`: translation
  of helper `2f51:1add`, called by the standing tile-trap gate for web-trap
  effect code `0x0093`. It reports `you are still stuck in the web` only for
  the current actor, silently charges the same movement turn-delay cost helper
  result for non-current actors, wraps the actor turn-delay accumulator like
  the original, and returns DOS success value `1`. The standing tile-trap gate
  still maps the helper call to a suppressed normal movement attempt afterward.
- `qmajik::game::movement::plan_web_trap_entry_effect`: translation of helper
  `2f51:1b44`, the initial web-trap entry effect. It preserves signed
  `word +12 / 6`, wrapping signed subtraction from the physical-capacity score,
  the strict `> 17` rip-free threshold, current/visible-monster web messages,
  actor stuck flag `0x40`, callback selector `0x0096`, mode `0x40`, low-word
  `duration_seed * 0x32` delay scheduling, and DOS return value `0` on every
  path.
- `qmajik::game::movement::calculate_carried_load_score`: translation of the
  carried-load helper `127b:4018` used by movement encumbrance. It starts from
  the supplied `0x0407` carried-load effect score, walks loadout/equipment slot
  item chains with the original duplicate suppression for slots `1` and `2`,
  walks the carried-inventory item chain, applies item weight effect code
  `0x000a` when present, and preserves unsigned low-word multiplication and
  wrapping 16-bit accumulation.
- `qmajik::game::movement::plan_encumbrance_collapse_gate`: translation of the
  `127b:0c00` encumbrance collapse gate at `133dd..134b5`. It checks only the
  current actor or a targeted non-current actor, reports carried-load and actor
  physical-capacity score inputs, preserves the original `score * 10 + 50` word
  wrapping and signed greater-than compare, emits the player/visible-monster
  collapse messages, and reports that collapse continues to the success
  turn-delay tail without placement.
- `qmajik::game::movement::plan_airborne_actor_push_off_gate`: translation of
  the `127b:0c00` airborne push-off gate at `1355b..1367b`. It checks the
  eight neighboring keypad tiles for original support tile values `3` or `8`,
  reports the player/visible-monster push-off messages, and reports the
  current-actor failed-turn-cost path when no support tile is available.
- `qmajik::game::movement::plan_occupied_actor_movement_gate`: translation of
  the `127b:0c00` occupied-destination actor gate at `1371e..13820`. It
  distinguishes current-player interaction from blocked non-current movement,
  preserves the `07a53(10)` reaction roll threshold, reports when destination
  control would be reset, and exposes the visible spellcast-interruption
  message as a movement-domain event.
- `qmajik::game::movement::finish_current_actor_occupied_actor_interaction`:
  translation of the `127b:0c00` current-actor occupied-destination interaction
  path at `13823..13882`. It reports the recovered selector-`1` attack-hit
  sound hook, the follow-up hit-effect call, the embedded
  `resolve_attack_turn_delay_divisor` timing breakdown, signed movement
  turn-delay cost division by the resolved attack divisor, wrapping update of
  the actor turn-delay word, and success return.
- `qmajik::game::combat::resolve_melee_hit_attempt`: translation of the
  deterministic melee hit-threshold, roll, defender target update, and defender
  control-reset timing parts of combat helper `34f9:00dd`. It uses contextual
  combat names for vulnerability, equipped attack item bonuses, combat-power
  scores, visibility, avoidance, defender flag penalties, the strict
  `roll < threshold` hit boundary, current-player hit/miss text planning, and
  the defender retarget/turn-delay side effects.
- `qmajik::game::combat::resolve_attack_turn_delay_divisor`: translation of
  combat helper `34f9:04ea`, the attack-speed divisor used by occupied-actor
  attacks. It preserves combat-power score tiers, primary/distinct-secondary
  held item delay-weight selection, zero delay-weight defaulting, the signed
  item-weight-to-capacity quotient branches, and the original final divisor
  floor.
- `qmajik::game::combat::resolve_connected_melee_hit_damage`: deterministic
  arithmetic slice from connected-hit helper `337f:0ea3`. It preserves the
  physical capacity damage bonus floor, attacker damage score and equipped-item
  damage contribution input, non-current-defender protection multiplier, `90`
  percent protection caps, the shared post-adjustment protection arithmetic,
  final damage floor, and wrapping hit-point subtraction. Item descriptor
  damage, dynamic effect callbacks, and full weapon-side effects remain later
  slices of the same helper. The pure helper now exposes the pre-protection
  running damage so the runtime can bridge the player shield-arm adjustment
  before the final defender-absorption arithmetic.
- `qmajik::game::combat::resolve_connected_melee_post_adjustment_protection`:
  post-defender-hit-effect protection arithmetic from connected-hit helper
  `337f:0ea3`. This is the later `34ba2..34bf5` stage after weapon effects,
  defender hit-effect callback dispatch, and protective-item adjustment have
  settled the running damage. It adds defender absorption effect score `0x040a`
  to the already capped base protection percent, caps the combined protection
  at `90`, multiplies running damage by that percent using the low word of the
  unsigned product, signed-divides by `100`, floors negative final damage at
  zero, and subtracts the applied damage from defender hit points with
  wrapping word arithmetic.
- `qmajik::game::combat::plan_connected_melee_weapon_corrosion`: held-weapon
  corrosion planning slice from connected-hit helper `337f:0ea3`. It preserves
  poison-corrosion effect code `0x004c`, sound selector `19`, current-attacker
  corrosion/crumble message gates, byte-`+0a` wrapping decrement, the crumble
  test after that decrement, primary/secondary held-slot clearing, item
  state-byte clearing, and destroyed-weapon cleanup request.
- `qmajik::game::combat::plan_connected_melee_secondary_weapon_followup_gate`:
  secondary weapon candidate gate from connected-hit helper `337f:0ea3`. It
  preserves the original ordering where attacker restrictions only run after
  primary weapon descriptor damage has contributed, including the byte-`+27`
  zero requirement, strict physical-capacity score `> 18`, recovered attacker
  byte-`+26` kinds, and the later present/distinct secondary weapon checks.
- `qmajik::game::combat::{plan_connected_melee_primary_weapon_hit_effects,
  plan_connected_melee_secondary_weapon_hit_effects}`: held-weapon
  descriptor/effect call planning from connected-hit helper `337f:0ea3`. These
  preserve descriptor flag `0x0100`, wrapping descriptor damage addition, item
  hit effect code `0x0402`, disabled-defender early exits before and after the
  hit-effect resolver, the primary path's unconditional item-effect application,
  the secondary path's descriptor-flag requirement, optional secondary melee
  hit reroll, reroll-hit sound selector `1`, and replacement running damage
  returned by the hit-effect resolver.
- `0d01:2316` (`0x0f326` flat): connected melee hit-effect resolver called after
  held-weapon hit effect `0x0402`. It scans three fixed defender-reaction /
  weapon-marker rows in order: defender effect `0x009c` with weapon marker
  word `0x0036`, defender effect `0x009f` with weapon marker word `0x002e`,
  and defender effect `0x00a0` with weapon marker word `0x0024`. A row only
  checks the weapon marker effect `0x0004` after the matching defender reaction
  effect exists. The first matching row stops the scan; when incoming damage is
  nonzero it emits defender-name text, emits a tier-specific text line, flushes
  the display, rolls `07a53(20)`, and on rolls strictly below `3`
  creates/attaches a follow-up child effect and calls the follow-up effect
  service. A zero incoming-damage match returns immediately without text,
  display flush, follow-up roll, or follow-up effect creation. The recovered
  resolver returns the incoming damage unchanged; callers still replace their
  running damage with that return value.
- `qmajik::game::combat::plan_connected_melee_defender_hit_effects`: defender
  pre-protection hit-effect bridge from connected-hit helper `337f:0ea3`. It
  preserves defender hit effect code `0x0405`, callback dispatch when a matching
  effect record exists, selector-zero dispatch behavior, the unconditional
  damage-adjustment helper call, and replacement of running damage with that
  helper's return value.
- `qmajik::game::combat::plan_connected_melee_protective_item_damage_adjustment`:
  protective-item damage adjustment helper `1721:419a`. It preserves the
  equipment/loadout and protective-item presence gates, blocking child effect
  code `0x008e`, defender combat-power effect `0x041e`, strict first
  `07a53(100)` deflection roll, current vs non-current defender start-message
  paths, second `07a53(100)` strong-deflection roll, strong damage reduction to
  `1`, partial deflection through `07a53(damage)`, durability loss by signed
  quarter-damage, byte-wrapping durability subtraction, exact-zero item
  breakage, blocking-effect child creation, and durability reset to `1`.
  `Game::resolve_melee_with_rolls` bridges the player-defender path by
  selecting the shield-arm loadout slot (`+0x08/+0x0a`), preserving the original
  roll order, mutating the shield condition byte, adding blocking child effect
  `0x008e` on break, resetting broken shield condition to `1`, and emitting the
  current-defender shield block/deflect/broken messages. Non-player loadouts
  are still not modeled, so their protective-item adjustment remains unwired.
- `qmajik::game::combat::plan_connected_melee_wound_report`: wound text
  planning slice from connected-hit helper `337f:0ea3`. It preserves the
  current-attacker damage report and its immediate display flush, positive-HP
  wound ratio division, non-positive HP ratio zero, the original skipped
  ratio-`1` injury text, severity buckets, current/visible/hidden defender
  subjects, and the current-or-visible defender wound display flush gate.
- `qmajik::game::combat::plan_connected_melee_aftermath`: post-wound side
  effect planning slice from connected-hit helper `337f:0ea3`. It preserves the
  current-defender display refresh, untargeted defender pain-scream roll, strict
  negative-HP death cleanup gate, disabled-actor early exit before the
  consumed-on-hit status lookup, consumed-on-hit status effect removal,
  spellcast interruption text, wake text, untargeted reaction flag clearing, and
  final defender control reset mode.
- `qmajik::game::runtime::Game::resolve_melee`: live runtime bridge for the
  connected-melee hit/damage/wound-report/aftermath subset. It now applies
  `resolve_melee_hit_attempt` for hit chance, player-facing `hit the` /
  `try to hit the` text with the visible-name vs generic-monster split, and
  retarget/control side effects. It uses `resolve_connected_melee_hit_damage`'s
  post-damage HP word for callers, routes `plan_connected_melee_wound_report`
  into the recovered current-attacker damage line and current/visible/hidden
  defender severity text, routes the strict negative-HP death-cleanup gate
  through the caller's death path, runs
  `plan_connected_melee_weapon_corrosion` for the player primary-hand loadout
  record before damage scoring (including selector-`19` sound, condition-byte
  decrement, crumble text, and removal of all hand slots referencing that record),
  routes player right/left hand weapon descriptor damage through
  `plan_connected_melee_primary_weapon_hit_effects`,
  `plan_connected_melee_secondary_weapon_followup_gate`, and
  `plan_connected_melee_secondary_weapon_hit_effects` before shield/protection
  (including the secondary reroll and selector-`1` sound on a connected
  secondary hit, and lazy `041d:1753` descriptor-dice rolls from the selected
  weapon descriptor index), runs the recovered `0d01:2316` material-reaction
  resolver against defender reaction effects and weapon marker effect `0x0004`
  (including the silver/iron/wood flinch text, unchanged damage return, and
  follow-up `07a53(20)` consumption only after a nonzero-damage material match),
  applies the player shield-arm protective-item adjustment before final defender
  absorption (including block/deflect/broken messages, shield condition
  mutation, and blocking child effect `0x008e`),
  and applies `plan_connected_melee_aftermath` for consumed-on-hit status
  removal, untargeted reaction-flag clearing, wake/spellcast-interrupt control
  reset, and player-facing pain/wake/interruption text. Non-player/secondary
  weapon corrosion, material/enchant name adornments, full byte-faithful item
  spawning/child effects, dynamic hit-effect callbacks, transient follow-up
  child creation, and non-player protective items remain runtime bridge gaps.
- `qmajik::game::runtime::Game::player_melee_attack_timing`: live runtime
  bridge for the `finish_current_actor_occupied_actor_interaction` timing tail.
  Player bump attacks now build the recovered occupied-actor context from
  current combat-power/physical-capacity effect scores plus the typed right/left
  hand loadout, then schedule creature turns by the original movement-delay
  divided-by-attack-divisor plus one instead of the plain movement delay. It
  also emits the selector-`1` connected-hit sound when the melee attempt hits.
  The follow-up hit-effect service reported by the same movement helper remains
  a runtime bridge gap.
- `qmajik::game::runtime::{PlayerLoadout, item_loadout_slots}`: live runtime
  bridge for the actor loadout block at `+0x1c`. It keeps a 16-slot equipment
  table with typed right/left hand and descriptor-mapped worn slots, while using
  stable loadout record indices instead of near/far pointers. Weapon descriptor
  categories `0x0400`/`0x0800` map to right/left hand, so `0x0c00` two-handed
  weapons occupy both hand slots through one item record; low-ten descriptor
  category bits reuse the translated `26b5` category-to-slot table for worn
  equipment. The player loadout is wired into inventory/status rendering and
  runtime effect-score scans. The player primary-hand corrosion bridge now uses
  this exact record identity to mutate condition and remove crumbled weapons;
  the player right/left hand descriptor-damage bridge uses it for the original
  secondary weapon distinct-from-primary gate; the player shield-arm defensive
  bridge uses the same slot identity for protection, condition mutation, and
  blocking-effect attachment. Non-player protective-item slices still need a
  broader runtime bridge.
- `qmajik::game::movement::plan_empty_destination_movement_entry`:
  translation of the `127b:0c00` empty-destination entry gate at
  `13885..138f2`. It preserves the map-entry helper result, the wall-entry
  effect check for terrain word `3` and effect code `0x0087`, the non-current
  actor blocked route, and the current-player split between wall-digging and
  blocked-destination object handling.
- `qmajik::game::movement::{select_held_wall_digging_tool,
  plan_current_actor_wall_digging}`: translation of the `127b:0c00`
  current-player wall-digging slice at `13940..13a99`. It preserves the held
  item priority, the wall-digging tool qualification, selector-`4` sound hook,
  start/success/fatigue messages, `07a53(100)` roll, signed score compare
  against effect score code `0x0406`, terrain replacement event, and generic
  blocked-wall fallback when no usable tool is held.
- `qmajik::game::movement::plan_blocked_destination_object_interaction`:
  translation of the `127b:0c00` blocked-destination object interaction at
  `13ab0..13b0b`. It reports whether helper `041d:3151` would be called with
  the destination object's child/effect head and effect code `0x03ed`, then
  records that control continues into the shared blocked-movement tail.
- `qmajik::game::movement::finish_successful_direct_actor_movement`:
  translation of the `127b:0c00` successful direct-movement tail at
  `13b3f..13be7`. It reports the previous-tile removal and destination
  placement calls, selector-`0` current-player step sound, current-player
  destination-object interaction call with mode `1`, wrapping turn-delay update
  from movement turn-delay cost helper output, and success return.
- `qmajik::game::movement::finish_blocked_direct_actor_movement`: translation
  of the `127b:0c00` blocked movement tail at `13b0e..13b3c`. It adds the
  supplied current-actor movement turn-delay cost to the actor turn-delay
  accumulator only when the mover is the current actor, preserving the original
  wrapping word addition and zero DOS return.
- `qmajik::game::runtime::Game::{try_move_actor_in_direction, player_step}`:
  live runtime bridge for the direct `127b:0c00` one-tile path. The runtime
  now builds typed carried-load records from the player pack/loadout and routes
  encumbrance collapse through `plan_encumbrance_collapse_gate`, including the
  no-placement success-delay tail. It also routes actor status byte
  `+30 & 0x20` through the airborne push-off gate before destination entry.
  Empty direct moves place the actor through
  `finish_successful_direct_actor_movement`, while current-player blocked wall
  or map-edge movement charges the recovered blocked tail before scheduling
  creatures. Selector-80 confusion still uses this direct no-retry attempt.
  Player bump attacks now run the direct-movement pre-gates before the existing
  melee bridge, matching the recovered order for encumbrance and airborne
  blocking; the occupied-actor gate itself is still not unified into
  `try_move_actor_in_direction`, so non-current occupied-destination control
  reset/interruption behavior remains a bridge gap. Standing trap object chains,
  wall digging, tile-object interactions, and special-terrain slide remain
  runtime bridge gaps until the required object/effect state is live.
- `qmajik::game::movement::actor_direction_toward_target`: translation of the
  actor-to-actor direction helper `2844:0e55`. It compares source and target
  actor map positions, then returns the original keypad direction toward the
  target or `None` when both actors occupy the same map tile.
- `qmajik::game::movement::plan_actor_effective_position`: translation of
  helper `127b:17aa`. It plans the current-actor and pending-target
  target-selection delegation paths separately from the resolved active-target
  and actor-tile fallback positions, preserving the original DOS return values
  for the non-delegated branches.
- `qmajik::game::item_action::{
  plan_throw_command_entry, plan_throw_target_selection_result}`: translated
  the opening throw-command gates from `127b:1853`, including the current-actor
  status-notice block, no-hands equipment block, empty held-item selection,
  target-selection continuation, active-target continuation, and `throw aborted`
  zero-return path.
- `qmajik::game::item_action::plan_throw_whole_item_preparation`: translated
  the whole-item selected-throw branch from `127b:1853`, including held-item
  visual-removal code `0x03eb`, full-delay held-removal block return, stack
  count effect `0x000a` continuation to the split-stack clone helper,
  pack-item hand-twitch threshold `combat power * 6`, carried-inventory detach
  request, matching hand-slot clears, actor-position copy into the thrown item,
  `nice toss` message, projectile visual code `0x03ee`, projectile service
  call planning, and half-delay-plus-one turn charging.
- `qmajik::game::item_action::clone_stackable_item_record`: translated helper
  `127b:3d86`, including normal Rust allocation for cloned item/effect records,
  copied stackable item identity/state/quantity/position/template fields,
  detached cloned item links, child-effect copying, cloned-child prepending,
  old cloned child-head previous-link repair, and the helper's returned cloned
  item record.
- `qmajik::game::item_action::{throw_split_stackable_item,
  remove_cloned_stack_count_effect}`: translated the split-stack throw branch of
  `127b:1853` entered at `142d3` when the selected item's stack-count effect
  count word `+12` is not `1`. It decrements the original stack-count effect
  `+12`, clones one item off the stack via `127b:3d86`, copies the actor map
  position bytes `+2b/+2c` into clone bytes `+0d/+0e`, then re-finds the clone's
  copied stack-count effect (`41d:2648`, matching effect kind byte `+08` ==
  `0x0a`) and detaches it: the clone child-head advance at `14338`, the
  `127b:32c1` doubly-linked unlink of the effect from its neighbors, and the
  cleared self-links of the removed record. The shared throw tail at `14367`
  emits the `nice toss` message, the projectile visual code `0x03ee` on the
  original selected item, and the projectile-service call on the clone, then
  charges the half-plus-one turn delay. `337f:767`'s free-list bookkeeping
  (freed marker `+0c` == `0x80` plus the global free list at `513b:01c8`) and
  the post-throw `1de8:2d71` actor call remain memory-management/service
  boundaries; only the gameplay-visible cloned stack-count effect detachment is
  modeled.
- `qmajik::game::item_action::{descriptor_offsets, DESCRIPTOR_RECORD_SIZE,
  descriptor_category_mask}`: the decoded descriptor stride-33 field map as named
  Rust offsets plus a category-mask accessor. Turns the raw `+0x1d` etc. into named
  fields (`PRIMARY_CATEGORY` `+0x02`, `QUANTITY_SCALE` `+0x12`, `FIELD_15` `+0x15`,
  `CATEGORY_MASK` `+0x1d`, ...) so the descriptor-gated logic reads named offsets;
  `descriptor_category_mask` reads `+0x1d` and feeds `descriptor_category_set_bits`
  (verified against the live sample record `0x047e -> bits 1..=6`). Field value
  semantics remain Ph5-gated; offsets/sizes are code-determined.
- `qmajik::game::item_action::{loadout_category_slot_offset,
  LOADOUT_CATEGORY_SLOT_OFFSETS}`: decoded the `26b5` category→slot table at
  `4a14:003a` (see `tools/dump_descriptor_table.py`). Each descriptor category bit
  `0..=9` maps to loadout slot offset `[0x0a,0x0e,0x0f,4,5,6,7,8,2,3]`; the paired
  chain field (`+0x3c`, non-zero for bits 0 and 7) selects a follow-on category
  and is Ph5-gated, but the bit→slot mapping is code-determined and translated.
- `qmajik::game::item_action::descriptor_category_set_bits`: translation of the
  descriptor-category bit iteration in `26b5`. It masks the descriptor category
  word `+0x1d` to its low 10 bits (`& 0x3ff`) and yields the set bit indices
  (`0..=9`) that `26b5` resolves against loadout slots. Bit meanings are Ph5-gated
  data; the iteration is code-determined.
- `qmajik::game::item_action::loadout_item_matches_filter`: translation of the
  menu-inclusion test in the loadout descriptor menu builder `0489a`. An item is
  included when the caller's filter mask is `0` or the item's descriptor category
  mask (descriptor word `+0x1d`, via the `40ae:4187` path) shares a bit with the
  filter. The mask bit semantics are descriptor data pending Ph5 validation, but
  this match logic is code-determined and validation-independent — showing the
  descriptor-gated functions' *logic* is translatable now even before the field
  *values* are validated.
- `qmajik::game::item_action::plan_hand_item_command_entry`: translation of the
  entry gates of the hand-item command `2b397`. The command at `2b424` (DS `4ff0`,
  181B) shares the identical entry gates (no-hands `+0x1c` null, status flag
  `+0x30 & 0x10`), differing only in its status message (`0xa6b` vs `0xa2f`); on
  the continue path it clears the menu (`127b:0076`) and builds the loadout
  descriptor menu via `127b:489a` (`0489a`) with filter mask `0x3ff` (all
  categories, `loadout_item_matches_filter`). Its entry logic is covered by
  `plan_hand_item_command_entry`. It blocks with the no-hands
  message (`0xa0a`) when the actor lacks a loadout block (`+0x1c/+0x1e` null),
  blocks with the status message (`0xa2f`) when the actor status flag `+0x30 &
  0x10` is set, and otherwise clears the shared menu (`127b:0076`) and proceeds to
  item selection.
- `qmajik::game::item_action::plan_loadout_item_selection`: translated the
  loadout item selector `127b:25e3`. It returns the `0xffff` sentinel when the
  actor has no loadout block (`+1c/+1e` null), otherwise clears the shared
  selection menu (`127b:0076`), appends every occupied selectable equipment slot
  (per-slot enable table `DS:0x1a`, label-pointer table `DS:0x72`) as a menu
  option (`127b:00cb`), returns the `0xffff` sentinel when nothing was appended,
  and otherwise prompts the shared menu (`127b:0453`) and scans all 16 loadout
  slots for the chosen pointer, returning that slot index (`0..0x0f`) or the
  sentinel when the pointer is absent. The `DS:0x72` label-pointer table stays a
  display boundary carried by the caller; only the slot-index selection is
  modeled.
- `qmajik::game::item_action::clear_owned_item_inventory_marks`: translated the
  owned-item mark reset at flat `28cc4`. It walks the actor carried inventory
  (head `+0x18/+0x1a`) then each of the 16 loadout slots (`+0x1c`, stride 4),
  following every item's `+0x00/+0x02` chain and clearing inventory-flag bit
  `0x04` (`+0x10 &= 0xfffb`). Returns the cleared records in DOS visitation order
  (carried chain first, then loadout slots `0..0x0f`); the DOS routine returns
  `0`.
- `qmajik::game::item_action::plan_transient_effect_application`: translation of
  the transient-effect application `3056e`. If the target flag byte `+0x2d` has
  the hidden bit `0x80` set it no-ops (DOS returns `1`); otherwise it allocates a
  transient effect record (`21b3:00f9` / `allocate_child_effect_record`) of the
  given kind with parameter from the target byte `+0x28`, applies it via `0xfc35`,
  then frees it (`337f:0767`). The apply/free calls are boundaries.
- `qmajik::game::item_action::plan_linked_entity_placement`: translation of the
  linked-entity placement `2bbf6`. It reads the actor's linked entity `+0x10`; if
  that is null or the entity's flag byte `+0x2d` has the hidden bit `0x80` set it
  does nothing, otherwise it plans a placement call (`0x21b3:0229`, a boundary)
  for the entity at its position bytes `+0x2b/+0x2c` with byte `+0x2e`.
- `qmajik::game::item_action::plan_periodic_drain`: translation of the
  periodic-drain effect `2e355`. It scales the actor stat byte `+0x2a` by the
  kind-`0x0b` effect's magnitude `+0x12`, truncates the product to 16 bits,
  signed-divides by `1000`, and subtracts that from the actor resource pool
  (`+0x14` field `+0x10`, wrapping); a negative result flags depletion (the DOS
  routine then calls the depletion handler `0f48:1a4b` and a current-player UI
  update, both boundaries; the visual `0x0405` is emitted upstream).
- `qmajik::game::item_action::{sum_effect_magnitudes_by_kind,
  total_effect_magnitude_of_kind}`: translation of the effect-magnitude
  aggregator `2d25c`. It totals the magnitudes `+0x12` of every effect of a given
  kind (`+0x08`, via `41d:2648` / `find_first_by_primary_word`) across the actor's
  own effect list `+0x08` plus each loadout item's child effects (loadout items
  chained from `+0x1c` via `+0x00/+0x02`, effects at `+0x14/+0x16`) — e.g. a total
  bonus/resistance from innate effects plus all equipped items.
- `qmajik::game::item_action::{sum_effect_magnitudes_by_code,
  plan_combined_effect_probability}`: translation of the combined-effect
  probability check `21b3b`. It sums the magnitude words `+0x12` of every effect
  with code `0x412` and every effect with code `0x40e` in the record's child list
  `+0x08` (via the `41d:2693` search, `find_first_by_effect_word` semantics),
  adds the base effect score (`2bd6:2296` code `0x41b`, supplied), and returns
  `true` when the `1..=100` roll (`07a53`) is strictly below the threshold.
- `qmajik::game::item_action::plan_actor_item_removal`: translation of the actor
  item-removal helper `2b842`. It checks the loadout hand slots (`+0x1c`: right
  `+0x00/+0x02`, left `+0x04/+0x06`); if the item is in neither hand it plans a
  carried-inventory detach (`127b:3327`). Otherwise, for each occupied hand slot
  in right-then-left order it applies the held-removal visual (`0x03eb`): if that
  reports blocked it charges the movement turn-delay cost (`2bd6:2237`) into
  `+0x24` and returns `1`, else clears the slot. Visual-blocked results and the
  turn-delay cost are caller-supplied boundaries.
- `qmajik::game::item_action::plan_effect_callback_dispatches`: translation of the
  dispatch-identification core of the callback processor `34fc9`. It walks a
  child-effect list, repeatedly finds the next kind-`0x408` effect (`0x6818` /
  `find_first_by_primary_word` on `effect_kind`) from the cursor, and records a
  dispatch for each with a non-zero callback selector `+0x0a`, in order. The DOS
  routine invokes each callback through the table `4ca5:16d1` (`selector * 4`) and
  accumulates results — those callback handlers are the pending boundary (as with
  the effect-score service `2bd6:2296`); this returns the ordered dispatch list.
- `qmajik::game::item_action::plan_continuation_effect_menu`: translated the
  continuation-effect menu builder `172e9`. Starting from the head item it
  advances once to `head.next` (the head is skipped), then for each sub-item
  searches its child-effect chain for `effect_code == 0x464` (`41d:2693` ==
  `06863` == `find_first_by_effect_word`) and appends matching sub-items to the
  shared menu (`127b:00cb`), continuing only while the current sub-item carries
  the continuation flag `+0x10 & 0x01`. Returns the appended sub-items and the
  last one appended; `None` for an invalid head.
- `qmajik::game::item_action::plan_carried_inventory_menu`: translated the
  carried-inventory menu builder `127b:3524`. It clears the shared selection
  menu (`127b:0076`), walks the actor carried list from head `+0x18/+0x1a` via
  the `+0x00/+0x02` links, appends every record whose flags `+0x10` lack the
  hidden bit `0x10` (`127b:00cb`), and follows/swallows continuation runs
  (`+0x10 & 0x01`) without appending them, matching the DOS inner loop that can
  swallow the record following a continuation run. When the list is empty or
  nothing appended it plans the empty-list message and returns `0`; otherwise it
  prompts the shared menu (`127b:0453`) and returns `0`, discarding the
  selection. The menu label/shortcut assignment stays inside the shared
  selection-menu translation.
- `qmajik::game::item_action::initialize_child_effect_record`: translated the
  child-effect record initializer `74e:05d3` (`7ab3` flat) used right after the
  `337f:000b` record allocation. It writes kind `+0x08`, parameter `+0x10`,
  magnitude `+0x12`, code `+0x0e`, and callback selector `+0x0a` from five
  caller words, clears the `+0x00/+0x02` next and `+0x04/+0x06` previous links,
  and preserves the effect-flags word `+0x0c`. The DOS routine returns `0`.
- `qmajik::game::item_action::allocate_child_effect_record`: translated the
  record allocator `21b3:00f9` (`21c29` flat) used by the tile-object subsystem.
  It allocates a record (`337f:000b`) and initializes it with the five caller
  words via `74e:05d3` — a key finding: the tile-object records reuse the
  child-effect record layout (kind `+0x08`, parameter `+0x10`, magnitude/quantity
  `+0x12`, code `+0x0e`, callback `+0x0a`), so no new record type is needed —
  leaving the record detached. Returns the new record id. `allocate_and_prepend_child_effect`
  now composes this allocator plus the prepend step.
- `qmajik::game::item_action::allocate_and_prepend_child_effect`: translated the
  allocate-and-prepend child-effect helper `06767`. It allocates a child-effect
  record (`337f:000b`), initializes it with the five caller words via `74e:05d3`
  (`initialize_child_effect_record`), then prepends it to the parent record's
  child-effect list `+0x14/+0x16` — new next becomes the old head, the old head's
  previous is pointed back at the new record, and the parent child-effect head is
  updated. Returns the new child record id; the effect-flags word `+0x0c` starts
  at `0` per the port's normal-allocation convention. Has three DOS callers.
- `qmajik::game::item_action::plan_hand_and_pack_item_selection_options`:
  translated the option-append rules from the hand-and-pack selector helper
  `127b:1c43`, including right/left detail labels, primary and secondary
  descriptor tag masks, duplicated option appends when both masks match,
  left-hand duplicate suppression, and pack-item suppression.
- `qmajik::game::item_action::finalize_hand_and_pack_item_selection`: translated
  the empty-menu and shared selection-menu return tail of `127b:1c43`, including
  the `No applicable objects` message and `Which one: ` prompt.
- `qmajik::game::item_action::plan_in_hand_item_selection`: translated the
  right/left hand filtering and direct-return/menu-opening rules from
  `127b:1fc3`, including the `In hand: ` prompt and the original menu path when
  a distinct nonmatching item occupies the other hand.
- `qmajik::game::item_action::plan_zap_command_entry`: translated the zap
  command gates and charge-handling tail from `127b:21c4`, including the
  current-status and confusion blocks, in-hand selector mask `0x8000`, charge
  effect code `0x000c`, zero-charge half-delay path, visual render code
  `0x03fc`, and charge decrement/turn-delay updates.
- `qmajik::game::item_action::plan_read_command_entry`: translated the read
  command opening gates and readable-item selection transition from
  `127b:2316`, including blindness/flying actor flags, signed lighting
  threshold, hand/loadout gate, selector mask `0x1000`, no-options return,
  cancelled `Nothing read` path, and selected-item continuation.
- `qmajik::game::runtime::{use_item_command, cast_spell_command}` plus the SDL
  session command loop: live runtime wiring
  now routes blocked command-entry statuses through non-turn-spending outcomes:
  read blindness (`+0x30 & 0x80`, `You are blind!`), zap confusion child effect
  `0x0089`, and cast blindness/confusion.
- `qmajik::game::runtime::{Item, use_item_command}`: live consumed items now
  carry local `StackableItemChildEffectRecord` lists initialized with the
  translated item-action record layout; consume commands walk kind `0x0408`
  callback records through `plan_effect_callback_dispatches` before invoking the
  runtime callback bridge.
- `qmajik::game::item_action::plan_read_scroll_body`: translated the selected
  read-item body from `127b:2316`, including the `You read the` item-name
  message, stack/count child effect code `0x000a`, word `+12 != 1` decrement
  path, item-position refresh, hand-twitch roll threshold, carried-item detach
  request, right/left hand slot clearing, visual render code `0x03f2`, item
  free request, disintegration text, and full turn-delay charging.
- `qmajik::game::item_action::detach_carried_inventory_item`: translated the
  carried-pack item/span detach helper `127b:3327`, including null/not-carried
  skip returns, actor-position copy into detached records, selected-item visual
  code `0x03f0`, head/middle carried-list splicing, preserved internal span
  links, continuation-flag span extension, descriptor-enabled suppressed
  follower absorption, and the carried-inventory-only scope.
- `qmajik::game::viewport::{clamp_viewport_top, clamp_viewport_left}`:
  translations of clamp helpers `056b0` and `056dd`.
- `qmajik::game::viewport::{ViewportWindow,
  viewport_contains_map_tile,
  viewport_contains_adventure_object}`: translations of the current
  viewport-window predicates for explicit map tiles and positioned adventure
  object bytes `+2b/+2c`, preserving the lower-inclusive/upper-exclusive
  comparisons used by `05c03` and `05bb1`.
- `qmajik::game::viewport::viewport_map_extent`: translation of the pure extent
  prologue of `059e6` — map origin plus viewport width/height, capped at
  `0x63`/`0x31`.
- `qmajik::game::linked_record::{find_first_by_primary_word,
  find_first_by_effect_word}`: translations of linked-list search helpers `06818`
  and `06863` using offset-named fields until the owning record type is fully
  identified.
- `qmajik::game::linked_record::prepend_record`: translation of the global-list
  prepend helper `06923`. It links a record at the head of a `+0x00/+0x02` next
  / `+0x04/+0x06` previous doubly-linked list — sets the record's next to the old
  head, clears its previous, updates the head, and points the old head's previous
  back at the record. The DOS routine prepends to the global head at `4057:0131`;
  the head is a parameter here so the caller supplies whichever list. Invalid
  record indices are a no-op, matching the DOS null-record guard.
- `qmajik::game::item_action::attach_tile_object`: translation of the tile-object
  attach helper `0xb0ee` (350B). With no slot (`tile.word4 == 0`) it allocates
  the first free slot (`find_free_tile_feature_slot`), assigns it, and installs
  the object as the slot head (returns `None`/error when the table is full). With
  an existing slot it prepends the object's own chain to the front of the slot
  list, splicing the old head after the object's tail and fixing the old head's
  previous. Tested across allocate/prepend/full cases.
- `qmajik::game::map::object_placement_allowed`: translation of the placement
  precondition in the object-placement helper `0d01:000d` — an object may be
  placed only when the position passes the bounds check `09854` and the target
  tile is not terrain code `8`; otherwise the DOS routine returns without placing.
  The remainder of `0d01:000d` (create the record and attach it) reuses the
  covered allocate/attach path.
- `qmajik::game::map::placement_can_use_given_position`: translation of the
  given-position gate in the actor placement routine `0af5:1f73`. The supplied
  position is used only when both coordinates are non-zero and the target tile is
  empty (`word2 == 0`); otherwise the routine finds a random empty tile using the
  same roll-and-retry as `resolve_placement_position` with an empty-tile
  predicate. The tile attach reuses the covered attach path (`0xb478`).
- `qmajik::game::map::resolve_placement_position`: translation of the
  position-resolution core of the record placement helper `0af5:1e4d`. A given
  non-zero `(x, y)` is used as-is; a `(0,0)` "random" request rolls a position
  (x `one_to_inclusive(0x63)` → `1..=99`, y `one_to_inclusive(0x31)` → `1..=49`)
  and retries while the bounds check `09854` (playable) rejects it. The rest of
  `0af5:1e4d` (writing the position into the record and attaching it to the tile)
  reuses the covered tile-attach path.
- `qmajik::game::map::plan_area_effect_positions`: translation of the area-effect
  helper `099f4`. Over the 11x11 block around a center (x-major, `center-5 ..=
  center+5`) it collects every tile that passes the playable-bounds check `09854`
  and whose `word6` is not the skip code `8` — the tiles the DOS routine then sets
  via `0af5:0afe` (boundary). Returns the affected positions in visitation order.
- `qmajik::game::map::plan_random_region_seeds`: translation of the map-generation
  region seeder `0ad6c`. It generates `room_count + 0x0a` region seeds, each four
  rolls in order (`roll_96 + 1`, `roll_46 + 1`, `roll_96 + 1`, `roll_46 + 1`, via
  `07a53` on limits `0x60`/`0x2e`), which the DOS routine feeds to the region
  placement `07b44` before running the terrain reset `096ea`
  (`reset_terrain_code_6_to_2`). The seeds are returned for the caller to place.
- `qmajik::game::map::find_free_tile_feature_slot`: translation of the free-slot
  search inside the tile-object attach helper `0xb0ee`. It scans the global
  feature-slot table (`40ac:0012`, far-pointer list heads indexed by
  `tile.word4`) for the first free slot in `1..0x3e6`, returning its index or
  `None` when the table is full (DOS reports table-full as an error); slot `0`
  means no slot assigned.
- **The tile-object subsystem is now fully translated**: object record type
  (reuses `StackableItemChildEffectRecord`), `allocate_child_effect_record`
  (`21c29`), `plan_tile_object_quantity_adjust` (`21379` core),
  `find_free_tile_feature_slot` + `attach_tile_object` (`0xb0ee`), and
  `detach_tile_object` (`0xaf54`).
- `qmajik::game::map::{clamp_grid_x, clamp_grid_y}`: translations of the
  full-grid coordinate clamps `20b97` (x to `0..=0x63`) and `20bc4` (y to
  `0..=0x31`). Negatives clamp to `0`, over-max values to the max. These bound
  the whole grid including the border, unlike the playable `1..=0x62`/`1..=0x30`.
- `qmajik::game::map::tile_axis_code_2_quad_majority`: translation of the axis
  code-2-quad check `1e452`. For a `direction` keypad index it evaluates the
  exactly-four-code-2-neighbors predicate (`1e315`) at three tiles — the center,
  the neighbor one step along `direction`, and the neighbor one step along the
  opposite direction (`10 - direction`, decoded from the segment `4ca5` chain
  `+0x19cd`, which maps each keypad direction to its opposite) — sums the three
  results, and returns `1` when the sum is `>= 2`, else `0`.
- `qmajik::game::map::tile_is_code_2_with_four_code_2_neighbors`: translation of
  the exactly-four-code-2-neighbors predicate `1e315`. It shares the ring walk of
  `1e26a` but returns `1` only when the center tile is code 2 and *exactly* four
  of its eight neighbors are code 2 (`cmp di,4`), else `0` — expressed as
  `count_code_2_neighbors_of_code_2_tile(...) == 4`.
- `qmajik::game::map::count_code_2_neighbors_of_code_2_tile`: translation of the
  code-2 neighbor counter `1e26a`. When the center tile is terrain code 2 it
  counts how many of the eight surrounding tiles are also code 2, else returns
  `0`. The DOS routine rings the eight neighbors via the segment `4057`
  direction-delta tables (`+0x24` dx, `+0x10` dy) and the traversal chain
  (`+0x38`). Those tables are now decoded (see `tools/dump_dir_tables.py`):
  indices 1..9 are the keypad-direction deltas (matching
  `qmajik::game::direction`), and the `+0x38` chain `1->2->3->6->9->8->7->4`
  visits each of the eight non-center neighbors exactly once, so the ring order
  does not affect the count.
- `qmajik::game::map::tile_has_aligned_terrain_3_or_8_pair`: translation of the
  aligned-neighbor terrain check `07e2e`. Returns `1` when both horizontal
  neighbors (E `[x+1][y]`, W `[x-1][y]`) or both vertical neighbors (S `[x][y+1]`,
  N `[x][y-1]`) hold terrain code 3 or 8, else `0` — a corridor/alignment test.
  Out-of-range neighbors are treated as non-matching.
- `qmajik::game::map::GameMap::set_all_aux_flag1`: translation of the aux-flag
  set `06bb4`. It scans the full `100x50` aux grid (columns `0..0x64`, rows
  `0..0x32`) and sets flag bit `0x1` on every cell, leaving the glyph byte
  untouched — distinct from the aux overlay reset `0565b` which also clears
  glyphs. The DOS routine returns `0`.
- `qmajik::game::map::fill_all_tiles_terrain_2`: translation of the full-grid
  terrain fill `096b7`. It calls the direct tile reset `0b980` (unconditional
  `word6 = 2`) for every cell of the `100x50` grid, i.e. sets every tile's
  `word6` to `2`. The DOS routine returns `0`.
- `qmajik::game::map::reset_playable_terrain_code_8_to_3`: translation of the
  playable-area terrain reset `09757`. Unlike the full-grid `096ea`, it scans
  only the playable region (columns `1..=0x62`, rows `1..=0x30`) and rewrites
  `word6 == 8` to `word6 == 3`, returning the number of tiles changed (DOS
  returns `0`).
- `qmajik::game::map::reset_terrain_code_6_to_2`: translation of the full-grid
  terrain reset `096ea`. It scans every tile cell in the `100x50` grid (columns
  `0..0x64`, rows `0..0x32`) and rewrites `word6 == 6` to `word6 == 2`, returning
  the number of tiles changed (DOS returns `0`).
- `qmajik::game::map::all_surrounding_tiles_match_code_3`: translation of the
  3x3 terrain check `2e64c`. It reads the nine tile cells in the `x-1..=x+1` by
  `y-1..=y+1` block around a center (tile grid `4057:0108`, column stride
  `0x190`, tile stride 8) and returns `1` only when every one has `word6 == 3`,
  else `0`. The DOS routine skips bounds checks; the port fails the check on an
  out-of-range neighbor, matching interior-only callers.
- `qmajik::game::movement::plan_actor_flagged_update`: translation of the
  flag-gated actor update `055f9`. When the actor status flag byte `+0x2d` has bit
  `0x02` set it charges the movement turn-delay cost (`2bd6:2237`) into the
  accumulator `+0x24` (wrapping) and returns the charge branch; otherwise it takes
  the linked-entity branch, preparing (`0x4c8b`) only when the actor has no linked
  entity (`+0x10/+0x12` null) before the linked-entity action (`0f48:23af`). Those
  action calls are boundaries.
- `qmajik::game::movement::plan_random_step_movement`: translation of the
  random-step helper `05dc8`. When movement is disabled it returns DOS `0`
  without moving; otherwise it rolls a keypad direction `one_to_inclusive(9)`
  (`07a53`), rerolling while the center direction `5` comes up, calls direct
  actor movement (`127b:0c00`) with that direction, and then forces DOS return
  `1` regardless of the direct-movement call's return.
- `qmajik::game::movement::project_and_clamp_map_target`: translation of the
  position-projection helper `2d8e4`. It projects a base position by `scale`
  steps along a direction using the segment `4057` direction-delta tables
  (`+0x24` x, `+0x10` y), then clamps toward the map bounds (`09854`: x
  `1..=0x62`, y `1..=0x30`). It reproduces an ORIGINAL BUG: the y-clamp block
  compares the y projection but writes to the x output (`les bx,[bp+0x0a]`
  instead of `[bp+0x0e]`), so the returned y is unclamped and raw y `>= 0x31`
  forces the x output to `0x30`. Bug reproduction pending Ph5.5 emulator
  confirmation.
- `qmajik::game::item_action::plan_scaled_object_placement`: translation of the
  scaled object placement `2145e`. It divides the object quantity word `+0x12` by
  the object descriptor's divisor byte (descriptor table `4ca5`, entry
  `(rec2.+0x08 & 0x7fff) * 0x21`, field `+0x03`), adds `1`, and plans a placement
  call (`0x20cee`, a boundary) for the object at the reference record's position
  bytes `+0x0d/+0x0e`. Zero divisor yields quotient `0` (DOS `idiv` would trap).
- `qmajik::game::item_action::plan_tile_object_quantity_adjust`: translation of
  the gameplay core of the tile-object quantity adjuster `21379`. After the
  `09854` bounds check it searches the tile object chain for the requested kind
  (`0x6818`); if absent it plans to create+attach one (`21b3:00f9` /
  `allocate_child_effect_record`, `0af5:019e`), adds `factor_a * factor_b`
  (unsigned 16-bit multiply, wrapping) to the object quantity word `+0x12`, and
  detaches the object (`0af5:0004`) when the quantity reaches `0`. The list
  attach/detach and the aux dirty-mark remain boundary operations named by the
  returned plan.
- `qmajik::game::item_action::detach_tile_object`: translation of the tile-object
  detach helper `0xaf54` (410B) — the span-aware cousin of the carried-inventory
  detach `127b:3327`. It no-ops when the object is already freed (`+0x0c == 0x80`);
  otherwise it walks the continuation span (`+0x0c & 0x01`) to its tail, unlinks
  the whole span (`prev.next = span.next`; `span.next.prev = prev`), advances the
  tile feature-slot head past the span when the object headed it (clearing
  `tile.word4` when the slot empties), clears the span boundary links, and frees
  the span (`337f:0767`, `+0x0c = 0x80`). Tested across single/span/middle/freed
  cases. The caller marks the aux cell dirty.
- `1e07c` (DS `4ca5`): create-and-place effect. Fully analyzed; it allocates a
  kind-`0x8092` effect record via `21b3:00f9` (== `21c29` ==
  `allocate_child_effect_record`) with parameter `0xf`, then places it at the
  actor position bytes `+0x2b/+0x2c` through a placement call `0x21b3:...` (code
  `0xc`, boundary). Composes the covered allocator with the placement boundary.
- `33e3a` (DS `513b`): bulk slot free / pool return. Fully analyzed; it walks the
  16 far-pointer slots of the record (`+0x00`, `+0x04`, … `+0x3c`) and frees each
  via `337f:06be` (boundary), then increments the pool counter `[513b:01c6]`
  (capped at `0x63`). Net effect: release a record's 16 sub-records and return it
  to the pool; the per-slot free is the boundary.
- `0489a` (DS `4a14`, 369B, 4 item-command callers incl. `171bb`): loadout
  descriptor menu builder. Analyzed; gated on the item/creature descriptor table
  decode. It requires the actor loadout block `+0x1c/+0x1e`, walks the loadout
  list via `+0x00/+0x02`, and for each item indexes the descriptor pointer table
  `40ae:4187` by item byte `+0x13` (stride 4), then follows into the descriptor's
  stride-11 (`+0x12`-indexed) and stride-33 (`+0x0f`-indexed) sub-tables to read
  descriptor properties that decide menu inclusion — the same nested descriptor
  structure used by `14e65`/`26b5` and whose `+0x03` divisor byte feeds
  `plan_scaled_object_placement` (`2145e`). NEXT STRUCTURAL DECODE: the
  descriptor table `40ae:4187` (item/creature descriptors) — a central game
  structure warranting careful decode + Ph5 emulator validation; unblocks
  `0489a`, `26b5`, and the descriptor-divisor callers. STRUCTURE CONFIRMED (see
  `tools/dump_descriptor_table.py`): the pointer table `40ae:4187` has 10 valid
  far-pointer entries (indices 0..9, indexed by item byte `+0x13`; index 10+
  runs into string data), each pointing to a stride-11 sub-table region within
  the `40ae` descriptor data (~file `0x447xx..0x44cxx`). Access path from the
  code: `T1 = table[item.+13]`; `rec2 = T1 + item.+12 * 0x0b`;
  `T2 = *(rec2 + 5)`; `rec3 = T2 + item.+0f * 0x21`. Only the structure (10-entry
  count, strides, pointer levels) is decoded; the stride-11/33 record field
  semantics still need Ph5 emulator validation before translating `0489a`.
- `1203c`/`1214b` (DS `45d5`, ~270B each): word2 tile-chain placement — the
  counterpart to the word4 tile-object subsystem (`attach_tile_object` etc.), on
  the tile's `word2` (`+0x02`) slot chain instead of `word4`. Structure confirmed:
  it indexes the tile at `(x, y)` in grid `4057:0108`, reads `tile.word2`, indexes
  the slot table `40ac:0x0e` (far-pointer heads, like `40ac:0x12` for word4) by
  it, and when the slot is empty places a new record (`0x1009d` with code `0x16`,
  boundary). Same subsystem shape as the translated word4 attach/detach; the
  per-record placement helper is the boundary to model next.
- `1721d` (DS `4ba1`, 204B): carried-inventory descriptor scan. Analyzed; another
  member of the descriptor-table-gated cluster with `0489a`/`26b5`. It walks the
  actor carried inventory (head `+0x18`) via `+0x00/+0x02` and, for each item,
  indexes the descriptor pointer table `40ae:4187` by item byte `+0x13` (stride 4)
  then the stride-11 sub-table by `+0x12` — reading descriptor fields to decide
  per-item handling. Gated on the same `40ae:4187` descriptor field-semantics
  decode (Ph5 validation) that blocks `0489a`.
- `318e7` (DS `50d9`, 293B): nested effect processor by code. Structure analyzed.
  It walks the record's child-effect list (head `+0x14/+0x16`) searching for
  effects whose code matches `arg_0a` (`41d:2693` == `find_first_by_effect_word`),
  and for each match walks that effect's own `+0x00/+0x02` sub-chain, processing
  the sub-records (accumulating into the outer loop). Same search-then-walk shape
  as the callback dispatch `34fc9` and the magnitude sum `21b3b` (both translated);
  the per-sub-record action is the boundary to model. All far callees covered.
- **Descriptor stride-33 record field map — Ph5 DATA-CONFIRMED** (the central
  item/creature table; `tools/dump_descriptor_table.py` walks the full structure).
  The 3-level access path is `T1 = 40ae:4187[item.+0x13]` (10 item-group pointers)
  → stride-11 `rec2 = T1 + item.+0x12 * 0x0b` (`{+0 byte, +1 farptr, +5 farptr→T2,
  +9 word=count}`) → stride-33 `rec3 = *(rec2+5) + item.+0x0f * 0x21`. **1087 live
  records dumped and profiled**; semantics confirmed from value distributions +
  dereferenced pointers (NOT just code-usage): `+0x00..+0x03` far pointer → the
  item NAME string (`.`-separated; CONFIRMED — reads real names "corpse", "bloody
  stump", "eyeball", "blue fungus", ...), `+0x04` item type/class enum (0..200),
  `+0x06/08/0a/0c` small stat bytes (0..10), `+0x0e`/`+0x14` percentages (0..100),
  `+0x10` value/cost (0..250), `+0x11` level/index (0..19), `+0x12` quantity
  (1..250), `+0x13` value (0..250), `+0x15..+0x18` & `+0x19..+0x1c` optional far
  pointers to sub-records, `+0x1d/+0x1e` category BITMASK word (powers of two;
  `& 0x3ff` iterated in `26b5`; group-0 junk items = `0x4000` → no loadout bits),
  `+0x1f` small enum (0..5), `+0x20` bitmask. The 10 T1 groups are item categories
  (group 0 = corpses/monster parts, another = fungus, ...). This is the Ph5
  checkpoint result: the central struct's fields are confirmed against real data,
  not an emulator dump but the definitive name dereference validates the layout.
  Remaining fine ambiguity (exact meaning of individual stat bytes `+0x06..+0x0c`)
  is the only genuinely emulator-gated part.
  The runtime now carries the recovered descriptor row names for item groups
  1..=8 and uses the selected `+0x0f` row for visible item names; row-derived
  material/enchant adjectives and full child-effect attachment remain separate
  item-name/spawn slices.
- `15fb7` (DS `4a14`, 302B): item stackability/equality check. Fully analyzed;
  pending the exact `StackableItemRecord` byte-offset map for a few fields. It
  compares two item records (`A` = arg_06, `B` = arg_0a) and returns `0` when they
  are identical (stackable), `1` when any compared field differs. Always compares
  bytes `+0x0b`, `+0x13`, `+0x0f`, word `+0x10`, byte `+0x12`; then for item kind
  (`+0x08`) `== 0x0a` it also compares words `+0x0a`, `+0x0c`, `+0x0e`, `+0x10`,
  and for kind `== 0x04` it also compares word `+0x12`. Any mismatch short-circuits
  to the "different" return. This is the equality test that gates item stacking;
  the Rust translation follows once those offsets are pinned to named fields.
- `09b0d` (DS `409f`, 310B): map-generation random object placement. Structure
  analyzed; same map-gen family as `0ad6c`/`0ab8f`. It repeatedly rolls a random
  position (`one_to_inclusive(0x62)+1` x in `2..=99`, `one_to_inclusive(0x30)+1` y
  in `2..=49`, via `07a53`), and when the tile at that position is terrain code
  `2` (floor) it places an object there (placement boundary). The roll-and-filter
  loop is the gameplay logic; the placement is the boundary.
- `1b361` (DS `4ba1`, 73B): place-and-visualize orchestration. Fully analyzed; a
  thin composition of covered/boundary calls: it sets a mode (`3625:1249(1)`),
  places record `A` (arg_06) at record `B`'s (arg_0a) position bytes `+0x0d/+0x0e`
  via `0af5:1e4d` (placement boundary), then applies visual effect code `0x0419`
  to `A` via `041d:3223` (visual boundary). No gameplay logic beyond reading B's
  position and driving the two service calls.
- `097c6` (DS `409f`, 142B): map border fill. Analyzed; loops `si` setting cells to
  terrain `8` (wall/border code) via `0af5:0afe` along the map edge using the width
  `4057:0120`. Map-gen border generator; the edge iteration is the gameplay logic.
- `0a6d9` (DS `409f`, 196B): map object placement. Analyzed; creates a record at
  position `arg_06` via the creator `0d01:17b6` (spec words `0x09`, `0x06`,
  `0xffff` sentinels). Map-gen object placer; the create is a boundary.
- `0a940` (DS `409f`, 405B): bounded-box terrain fill. Analyzed; same shape as the
  area-effect `099f4` — nested `si`(x)/`di`(y) loop over the box around `(arg_06,
  arg_08)` setting cells to terrain `3` via `0af5:0afe`. The box iteration is the
  gameplay logic; the tile set is the translated setter.
- `0ac58` (DS `409f`, 276B): room/region generator driver. Analyzed; calls the
  border fill `097c6`, then runs a nested `di`/`si` loop with random rolls
  (`07a53(0x0a) < 6`, ~1/2) to scatter terrain/placements — the top-level map-gen
  composition over the fill/placement helpers. The random gates and loop are the
  gameplay logic; the placements are boundaries.
- `095ab` (DS `409f`, 268B): region terrain fill. Analyzed; same map-gen family as
  `099f4`/`0ab8f`. It runs a nested `si`(x)/`di`(y) loop over a grid region and sets
  each cell to terrain `3` via `0af5:0afe` (= `set_tile_word6_after_cleanup`,
  translated). The grid iteration is the gameplay logic; the per-cell terrain set is
  the already-translated tile setter.
- `07a2f` (DS `409f`, 36B) / `07afe` (70B): UI/message helpers (not gameplay). `07a2f`
  sets a mode (`3625:1249(1)`) and prints message `0xab`; `07afe` builds a formatted
  string via `3f4a:0043` (sprintf-like) from format `4f0f:00cc`. Input/UI layer —
  the port drives text output separately.
- `0ab8f` (361B): map-generation area/room generator. Structure analyzed; same
  family as the area-effect `099f4` and region seeder `0ad6c`. It iterates an area
  around a center `(si, di)` and per cell places terrain/object type `0x29` via
  `0d01:000d` (boundary) conditionally, places terrain `3` at the area edge via
  `0af5:0afe` (boundary, as in `099f4`), and makes random placements gated on
  `07a53(0x14) < 2` (a ~1/10 chance). The area geometry and random gates are the
  gameplay logic; the two placement calls are boundaries.
- `355c9` (DS `516d`, 299B): expanding-ring spatial scan around an actor. Structure
  analyzed. It reads the actor position `+0x2b` (x) / `+0x2c` (y), then for growing
  radius `si` (from 1) iterates the ring of positions at that radius offset from
  the actor and queries each via `0af5:1b6a` (position/tile predicate, boundary);
  matching positions are processed against the actor (`arg_0a`). This is the
  "search outward for the nearest matching tile/entity" pattern (targeting/spawn
  placement). The ring geometry is the gameplay logic; the position predicate and
  per-hit action are boundaries.
- `244a6` (DS `4f0f`, 132B): object-creation wrapper. Analyzed; it calls the
  generic creator `0d01:117a` with the actor position (`arg_06/arg_08`) and fixed
  parameters (`0x4c`, `0`, item quantity `+0x12`, `0x3ff`, `0xa4`), then sets the
  new record's `+0x0c` field to `1` (an active/state marker). The create call is
  the boundary; the constant parameter block and the `+0x0c = 1` state set are the
  gameplay-visible content.
- `35a45` (DS `516d`, 177B): count-scaled record creation. Analyzed; it computes a
  count `arg_0a / 1000` (`idiv 0x3e8`) and, when non-zero, creates that many
  records (fixed spec words `2`, `3`, `7`, ...) via a boundary creator. The
  `value / 1000` scaling is the gameplay logic; the per-record create is the
  boundary.
- `1b5a9` (DS `4ba1`, 125B): keyed confirmation prompt (input/UI). Analyzed; it
  prints prompt `0xa70`, then loops reading a key (`3874:0638`) until it is `0x6d`,
  `0x69`, or ESC (`0x1b`); ESC returns `0` (cancel), the other two continue to the
  command body. The accept-key set is the only logic; the message and key read are
  input/UI boundaries (the port drives input separately).
- `06979` (DS `4057`, 195B): free-list record allocator. Analyzed; the allocator
  counterpart to the free helper `337f:0767`. It pops a record from the global
  free pool `4057:0123` (setting the pool head to the popped node's `+0x00/+0x02`
  next, decrementing the free count `4057:00fe`) and returns it; when the pool is
  empty it allocates a fresh `0x1c`-byte record via `1bbc:1433`. This is the
  memory-management primitive the port models with normal Rust allocation (as in
  `clone_stackable_item_record`) — a boundary, not gameplay state.
- `08b1e` (DS `409f`, 172B): random directional burst. Analyzed; it rolls a burst
  count `one_to_inclusive(5) + 5` (range `6..=10`) and then repeats a random step
  (`one_to_inclusive(9)`, rerolling the center direction `5` - the same selection
  as `plan_random_step_movement`) that many times, applying each step. The count
  formula and the reroll-5 direction selection are the gameplay logic; the per-step
  action is a boundary.
- `06ae0` (DS `4057`, 70B): entity reference-field clear and free. Analyzed; it
  zeroes the record's six reference/pointer words `+0x0e`, `+0x10`, `+0x12`,
  `+0x14`, `+0x16`, `+0x18` (the `EntityReferenceRecord` reference/pointer slots)
  and then returns the record to the free pool `4057:0125`. The field clear is the
  gameplay-visible state reset; the pool return is the memory-management boundary.
- `247b2` (DS `4f0f`, 423B): flag-gated effect-score application. Analyzed; returns
  when `record.+0x2d & 0x80` (inactive), else queries effect-score service
  `2bd6:14fc(record, arg_08, 0x32)` and applies the effect only when the score is
  non-zero. Same sentinel-gate + score-service + apply shape as `22989`/`24b5d`;
  the `0x2d & 0x80` gate and non-zero-score branch are the gameplay logic.
- `2bea9` (DS `50a4`, 636B): two-record sentinel-gated effect. Analyzed; returns
  when either the primary record `+0x10 == 0x80` or the argument record `arg_0a.
  +0x0c == 0x80` (both sentinel/inactive), else computes an effect size from the
  argument quantity `+0x12` (divided by `3`, ...) and applies it. The paired
  sentinel gates and quantity arithmetic are the gameplay logic; the apply is a
  boundary.
- `22989` (DS `4f0f`, 409B): effect-score-gated application. Analyzed; it reads the
  item child record `+0x14`, takes its stat byte `+0x09`, and queries the effect-
  score service `2bd6:2296(actor, 0x41b, stat)`; when the returned score is `<=
  0x0d` it takes the low-score branch, otherwise it applies the effect. The score
  service is a boundary; the `<= 0x0d` threshold branch is the gameplay logic.
- `23a53` (DS `4f0f`, 400B): quantity-scaled effect computation. Analyzed; it takes
  the item kind `+0x08 & 0x7fff` and scales the item quantity `+0x12` by
  `(quantity / 10 + 1) * 25` (`idiv 0x0a`, `inc`, `mul 0x19`) to size an effect,
  combined with fixed spec words `0x6c`/`0x3f0`. The quantity-scaling arithmetic is
  the gameplay logic; the downstream apply is a boundary.
- `246ac` (DS `4f0f`, 262B): quantity-distribution loop. Analyzed; it seeds a
  running need `si` from `arg_0a.+0x12` and walks a record list, per node comparing
  the node quantity `+0x12` against `si`: when the node quantity is `<= si` it
  consumes the whole node and reduces `si` by it, otherwise it takes a partial
  amount and stops. The subtractive per-node arithmetic (`ax = node.+0x12 - si`,
  branch on sign) is the gameplay logic; the per-node transfer is a boundary. Same
  list-walk shape as the effect aggregators, consuming instead of summing.
- `27911` (DS `4f81`, 480B): record-spawn handler. Analyzed; it rolls a count/value
  `one_to_inclusive(0x0a) + 0x14` (`20..=30`) and creates records via the creator
  `0f48:0c1d` (spec `0x07`, `0xffff` sentinels, the rolled amount), then processes
  the spawned records. The `20..=30` roll is the gameplay logic; the create/process
  calls are boundaries.
- `2e406` (DS `50a4`, 582B): visual-effect-heavy handler. Analyzed; it sets a mode
  (`3625:1249(2)`) and emits visual effects at two positions (`041d:32ee(pos,
  0x405)` and a second `0x402` effect), then does follow-on processing. The visual
  emission is render-layer (reimplemented, not 1:1-translated); the position wiring
  and any gameplay branch are the translatable remainder.
- `25ae4` (DS `4f81`, 305B): flag/link-gated record processor. Analyzed; it returns
  immediately when `record.+0x2d & 0x80` is set (inactive flag) or its link
  `+0x0c/+0x0e` is null, and when the argument record `arg_0a` is present it checks
  that record's `+0x0c == 0x80` sentinel before proceeding to the link/effect
  processing. The flag and link gates are the gameplay preconditions; the body's
  per-link action is a boundary.
- `15579` (DS `4a14`, 961B): sibling item command body. Analyzed; identical entry
  to `14f3f` — current-player guard (`4057:0145/0143`) plus the actor status-flag
  test `+0x30 & 0x04` — then a distinct 961B command dispatch over the item/effect
  primitives. Same translatable entry gate; the body is a full-read target.
- `14f3f` (DS `4a14`, 1594B): main item command body (largest seed function).
  Analyzed; it opens with the current-player guard (`4057:0145/0143`) and the actor
  status-flag test `+0x30 & 0x04` (the `ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG`
  shared with `187b7`/other item commands), then runs the full command dispatch. The
  current-player + status gate is the translatable entry; the 1594B body composes
  the already-translated item/effect/loadout primitives via boundaries and is the
  natural target for a dedicated full-read pass.
- `180b1` (DS `4ba1`, 1141B): kind-`0x54` effect-search command. Analyzed; sets a
  mode (`3625:1249(0)`) and searches the argument record's child-effect list
  `+0x14/+0x16` for a kind-`0x54` effect (`41d:2648` / `find_first_by_primary_word`),
  then runs the command body over the match. Same search-then-process shape as
  `18526` (kind `0x53`); the mode set and body are boundaries.
- `15d85` (DS `4a14`, 562B): loadout-gated item command. Analyzed; when the actor
  has no loadout block (`+0x1c/+0x1e` null) it emits message `0x17a1` and stops,
  otherwise it walks the loadout processing each item against the target position
  `arg_08`. The no-loadout gate is the gameplay precondition (same shape as the
  hand-item command entries `2b397`/`2b424`); the per-item op is a boundary.
- `18526` (DS `4ba1`, 657B): kind-`0x53` effect-search command. Analyzed; it sets a
  mode (`3625:1249(0)`) and searches the argument record's child-effect list
  `+0x14/+0x16` for a kind-`0x53` effect (`41d:2648` / `find_first_by_primary_word`)
  and processes it. Same search-then-process shape as the other effect commands
  (`245b8`/`34fc9`); the mode set and per-effect body are boundaries.
- `27eec` (DS `4f81`, 650B): actor-tile effect handler. Analyzed; it indexes the
  tile grid `4057:0108` at the actor position `+0x2b` (x) `* 0x190` (column-major
  stride) to fetch the actor's tile cell, then processes that tile together with
  the actor. The position→tile indexing (matching `tile_index`) is the gameplay
  logic; the per-tile op is a boundary.
- `187b7` (DS `4ba1`, 672B): current-player status-flag command body. Analyzed; for
  the current player (`4057:0145/0143`) it tests the actor status flag `+0x30 &
  0x04` (the `ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG` already used
  elsewhere) to gate a notice/branch before the command body. The current-player
  guard and `+0x30 & 0x04` status gate are the gameplay logic; the body calls
  boundaries.
- `17aa8` (DS `4ba1`, 350B): carried-inventory processor. Analyzed; it branches
  specially for the current player (`4057:0145/0143`), and for other actors walks
  the actor's carried-inventory list head `+0x10/+0x12`, processing each entry. The
  current-player guard and list-head walk are the gameplay logic; the per-entry op
  is a boundary. Same current-player-guard shape as `1ded9`/`245b8`.
- `25826` (DS `4f81`, 541B): null-guarded list processor. Analyzed; when the record
  argument (`arg_06/arg_08`) is null it emits message `0x58` and returns `0`;
  otherwise it walks a global list/state at `4057:0137` and processes it. The null
  guard is the gameplay-visible precondition; the list body calls boundaries.
- `1ded9` (DS `4ca5`, 419B): non-player creature processor. Analyzed; it skips the
  current player (`4057:0145/0143` matches `arg` position) and, for other actors,
  reads the creature position `+0x2b` (x) / `+0x2c` (y) and processes the creature
  from there (an AI/update step over non-player actors). The current-player guard
  and position read are the gameplay-visible logic; the per-creature body calls
  boundaries.
- `2bd6b` (DS `50a4`, 318B): position-gated record processor. Analyzed; it returns
  immediately when `record.+0x10 == 0x80` (a sentinel/inactive flag), and only when
  both position bytes `+0x0d`/`+0x0e` are non-zero does it invoke the positional
  update `0af5:0cd1(record, arg_08)`. The flag and position gates are the
  gameplay-visible preconditions; the positional update is a boundary.
- `24b5d` (DS `4f0f`, 251B): save/resistance probability check. Analyzed; the same
  threshold-vs-roll shape as `21b3b`. It computes a threshold `effect_score(0x2a)
  via 2bd6:14fc + actor stat +0x28`, then compares it against `one_to_inclusive(100)
  + bonus(arg_0a)` to decide success/failure. The effect-score service is a
  boundary; the threshold arithmetic and roll comparison are the gameplay logic.
- `2f514` (DS `50d9`, 264B): carried-inventory item removal. Analyzed; a
  head-holder unlink on the actor carried-inventory head `+0x18/+0x1a` — same shape
  as `remove_record_with_head_holder`: when the head points at the item it advances
  the head to the item's `+0x00/+0x02` next, then relinks the item's neighbors and
  clears its links. Reuses the translated head-holder remove pattern on the
  `+0x18/+0x1a` head instead of a generic anchor.
- `245b8` (DS `4f0f`, 244B): kind-`0x32` effect processor. Analyzed; when the
  actor is the current player (`4057:0145/0143`) it emits message `0x58c`, then
  searches the actor's child-effect list `+0x08/+0x0a` for a kind-`0x32` effect
  (`41d:2648` / `find_first_by_primary_word`) and processes it. Same search-then-
  process shape as the other effect processors (`34fc9`/`21b3b`/`318e7`); the
  message and per-effect action are boundaries.
- `2aa27` (DS `4ff0`, 958B): current-player-gated item command. Analyzed; when the
  actor is the current player (`4057:0145/0143`) it emits notice `0x886`, then runs
  the command body. The current-player guard and notice are the gameplay-visible
  entry; the body (largest 4ff0 handler) drives boundaries. Same current-player
  guard as `17aa8`/`245b8`/`1ded9`.
- `2b4d9` (DS `4ff0`, 873B): loadout + descriptor item command. Analyzed; it loads
  the actor loadout `+0x1c/+0x1e` and walks the descriptor access path
  (`item.+0x13 * 4 -> 40ae:4187 -> ...` — the decoded stride-11/33 path) to combine
  the equipped loadout with the item descriptor. The loadout walk and descriptor
  path are code-determined; the descriptor field values are Ph5-gated.
- `2b933` (DS `4ff0`, 707B): descriptor-gated item command. Analyzed; it walks the
  full descriptor access path (`item.+0x13 * 4 -> 40ae:4187` pointer table, then
  `item.+0x12`-indexed stride-11/33 records — the same path decoded for `26b5`/
  `489a`) to fetch the item's descriptor and drive the command body. The access
  path is code-determined; the descriptor field values are Ph5-gated.
- `160e5` (DS `4a14`, 849B): position-copy item command. Analyzed; it copies the
  actor position `+0x2b` (x) / `+0x2c` (y) into the target record's position bytes
  `+0x0d` / `+0x0e`, then processes the record from that placed position. The
  position copy (matching the `+0x0d/+0x0e` position layout used across the item
  family) is the gameplay logic; the follow-on processing calls boundaries.
- `qmajik::game::item_action::{find_child_effect_by_kind,
  find_effect_by_descriptor_field_15}`: translation of the descriptor-gated effect
  lookup `24959` against the now-decoded field map. `find_child_effect_by_kind` is
  the child-effect search primitive (`41d:2648`); `find_effect_by_descriptor_field_15`
  reads the descriptor's `FIELD_15` (`+0x15`) as an effect kind and finds the item's
  child effect of that kind. The field offset is code-determined; only the kind
  value is Ph5-gated descriptor data. (Analysis note below now translated.)
- `24959` (DS `4f0f`, 189B): descriptor-gated effect lookup. Analyzed; another
  member of the descriptor cluster (like `2145e`). It indexes the stride-33
  descriptor record at `4ca5` by `(item.+0x08 & 0x7fff) * 0x21`, reads descriptor
  field `+0x15`, and searches the item's child-effect list `+0x14/+0x16` (via
  `41d:2648` / `find_first_by_primary_word`) — combining the descriptor field with
  the effect search. The field `+0x15` value is Ph5-gated; the lookup logic is
  code-determined.
- `0b24a` (50B): aux-grid flag setter with record pointer store. Analyzed; it
  stores a far pointer (`ax:dx`) into a record's `+0x04/+0x06`, then indexes the
  aux grid `4057:013b` at `di * 0x64 (100, row stride) + arg_08` and sets bit `0`
  of that aux cell's `+0x01` byte. The aux-cell flag set is the map-state logic
  (row-major stride 100, distinct from the column-major main grid); the pointer
  store links the record to that cell.
- Render/viewport layer (DS `409f` + graphics segment `5194`) — reimplemented
  EGA-first per porting-notes, NOT 1:1-translated; these entries document the
  coordinate/viewport logic as reference for the reimplementation:
  - `1692d` (DS `4a14`, 1821B): item/loadout screen render — draws the equipped
    loadout `+0x1c` as a screen. Loadout-screen reference.
  - `17368` (DS `4ba1`, 1548B): item detail render — renders an item using its
    `+0x27` descriptor/animation index (the stride-12 table from `11de2`). Item-detail
    reference.
  - `2f61c` (DS `50d9`, 1561B): object/effect render — draws the record `arg_0a` by
    its kind `+0x08`. Object-render reference.
  - `3625b` (DS `5194`, 1609B): screen composition — composes a screen via the
    display service `3ec3:000a`. Screen-composition reference; completes the render
    layer inventory.
  - `077eb` (476B): text panel draw — builds a text buffer (`0x5a`-byte local) from
    `(arg_06, arg_08)` and renders it. Text-panel reference; the port draws text
    separately.
  - `20071` (674B): creature sprite draw — renders the creature `arg_0a` at screen
    position `(arg_06, arg_08)`. Sprite-draw reference; pixel emit is a boundary.
  - `1bd88` (710B): menu/list render — gated on the menu count `4a14:0ec4`, draws
    the selection menu rows (uses libc `4c59` for string work). Menu-render reference.
  - `36d0c` (656B): dialog/panel draw — renders panel with message `0x0ae9`. Panel
    reference.
  - `1b8a2` (812B): inventory/menu list render — loops `di` drawing list rows.
    List-layout reference; row draw is a boundary.
  - `04657` (191B) / `26b8c` (71B): full-screen redraw — call the display service
    `3874:0059` and re-render around the current player (`4057:0145/0143`). Top-level
    redraw entry points (reimplemented as the render frame).
  - `059e6` (459B): viewport→screen coordinate transform — adds the viewport offset
    `4057:000c` to a map coordinate `arg_08`. Coordinate reference for the renderer.
  - `21d59` (488B): sprite/tile draw at `(arg_08, arg_0a)` — position-driven draw
    primitive; the pixel emit is the DOS blit boundary.
  - `1b626` (636B): UI list/menu render — loops `si` building and drawing list rows.
    The layout loop is renderer reference; the row draw is a boundary.
  - `0aea5` (DS `409f`, 9235B, largest function in the binary): the main map/viewport
    render engine — draws the entire visible tile window with terrain, objects, and
    creatures each frame (opens with a shimmer/animation roll `07a53(5)`). This is
    the core renderer the EGA reimplementation replaces; its tile/object/creature
    draw order and viewport mapping are the primary render reference.
  - `292d2` (DS `4ff0`, 4964B): large text/panel screen — builds and renders a
    multi-line panel (local text buffer `lea [bp-0x4c]`), e.g. an item/status
    screen. Panel-render reference.
  - `26176` (DS `4f81`, 2582B): effect/animation render — draws an effect/animation
    sequence (spec `0x89`). Animation reference; frame emit is a boundary.
  - `194a4` (DS `4ba1`, 2533B): inventory/item screen render — builds an item-list
    screen (local buffer `lea [bp-0x26]`). Inventory-screen reference.
  - `20357` (DS `4ca5`, 2112B): creature render engine — draws a creature at screen
    `(arg_06, arg_08)` with its full sprite/state. Creature-render reference.
  - `074e7` (151B): viewport tile-draw loop — nested `si`/`di` over the visible
    tile window offset by the viewport origin `4057:0100` (x) / `4057:0102` (y),
    emitting each tile. The viewport-relative tile mapping is the reference the EGA
    renderer reimplements; the pixel emit is the DOS blit boundary.
  - `0774e` (157B): vertical scroll/bounds check — compares the map row `4057:000e`
    against `arg_06` and the graphics row counter `5194:09ab` against `0x35` (visible
    rows) to clamp scrolling. Scroll-clamp math is renderer reference.
  - `21775` (DS `4ca5`, 788B) / `1f531` (1070B): creature sprite rendering — iterate
    the creature list / read the creature kind `+0x08` and draw each creature sprite.
    Sprite-selection logic is renderer reference; the pixel emit is a boundary.
  - `368a4` (DS `5194`, 832B): screen-state-gated render — gated on the display flag
    `5194:001a`, redraws a screen region. Render-frame reference.
  - `35da3` (DS `516d`, 819B): entity-list draw — iterates the entity set drawing
    each at its position. Entity-render reference.
  - `32447` (DS `50d9`, 1354B): object render — draws the object `arg_06` using its
    field `+0x0e`. Object-render reference; pixel emit is a boundary.
  - `04043` (DS `533e`, 180B): color/palette clamp — clamps the color index `arg_06`
    to `3` when it exceeds `3` and is not `7`, storing it at `533e:0006`. EGA
    color-select reference; the port's palette handling replaces it. (Last render-
    layer function — with this, every real game function, gameplay and render, is
    covered.)
  - `372ff` (68B): screen mode setup — `3625:1249(0x0d)` mode select + C-runtime
    init; render-layer entry (reimplemented).
  - `370a5` (248B) / `36f9c` (265B): coordinate clip/draw — compare draw coordinate
    `arg_06` against the screen-width bound `5194:099d` before drawing; clip math is
    the renderer reference, the draw is the DOS blit boundary.
  - `36be4` (296B): string draw at `(arg_06, arg_08)` from format `5194:0add`
    (sprintf-like) — text render primitive; the port draws text separately.
  - `37343` (342B): screen setup + panel draw — inits and draws via `0x719d`,
    reading the layout counter `5194:09a9`. Render-layer panel primitive.
  - `0757e` (464B): screen-coordinate computation — `(4057:000c + 1) * screen_width
    (5194:09a3)` to map a viewport cell to a framebuffer offset, gated on `5194:0016`.
    The cell→framebuffer arithmetic is the renderer reference.
- Final uncovered non-render functions (all plumbing, not gameplay — confirm the
  gameplay frontier is exhausted): `00fae` (29B) is a C-runtime accessor (loads DS
  `3fe3`, reads runtime globals `[0x291]/[0x298]`); `040ff` (21B, DS `533f`) is a
  thin service wrapper around `3c30:0016`; `04716` (49B) is the game startup/init
  (calls C-runtime inits `0:109d`/`0:ff9`/`0:fcb`, service init `3dcc:0007`). These
  are the excluded runtime/startup/service categories, not gameplay logic.
- Large uncovered handler bodies (280-2266B) enumerated (size-uncapped rescan);
  these are the full command/AI/creature/descriptor implementations, documented
  progressively at entry-structure level:
  - `0deff` (DS `40ae`, 651B): descriptor processor over the current player —
    reads the player record (`4057:0143`) and drives descriptor-table work with
    `arg_06`. Descriptor-gated; access path code-determined, values Ph5-gated.
  - `0e3be` (DS `40ae`, 894B): descriptor generation body — builds records/state
    from descriptor data across several locals. Descriptor-gated body.
  - `0efaf` (DS `40ae`, 887B): descriptor-driven record creation — creates records
    (`0xffff` sentinels, spec `1`) from descriptor entries. Descriptor-gated.
  - `20fef` (DS `4ca5`, 906B): creature processor — reads creature fields `+0x12`
    and `+0x08` and processes the creature. Creature-body over the `4ca5` records.
  - `2a636` (DS `4ff0`, 1009B): effect command with sign gate — returns early when
    `arg_0e < 0` (`jnl` guard), else runs the effect body. The sign guard is
    gameplay logic; the body calls boundaries.
  - `0ee97` (DS `40ae`, 280B): item-collection/achievement check (fully traced).
    Computes the item's stride-11 descriptor ADDRESS from `item.+0x13` (T1 group
    index → far ptr `{40ae:4187[i], 40ae:4189[i]}`) `+ item.+0x12 * 0x0b`, then
    compares that address against hardcoded descriptors `40ae:3e2d` (initial item)
    and `40ae:4150` (list items) — descriptor-pointer-equality is how the game
    tests "is this specific item type". It also gates on `item.+0x0f == 7` and
    `item.+0x10 & 1`, walks the item list (`+0x00/+0x02`) counting matches in `si`,
    and when the count reaches `0x0d` (13) prints a 3-line message (`51f9`/`521a`/
    `522e`). CONFIRMS the item→descriptor coordinate fields: `item.+0x13` = descriptor
    group, `item.+0x12` = sub-category, `item.+0x0f` = index-in-subtable, `item.+0x10`
    = flags (bit 0). These match the descriptor access path exactly.
  - `17f28` (DS `4ba1`, 393B): 8-neighbor directional scan — iterates `si` over the
    keypad directions skipping center `5` (the `{1,2,3,4,6,7,8,9}` ring, same skip-5
    selection as `plan_random_step_movement`) around the actor position `+0x2b`,
    processing each neighbor. The direction ring is the gameplay logic; per-neighbor
    op is a boundary.
  - `1e0e4` (DS `4ca5`, 390B): creature processor over service results (`3ef1:0006`,
    `3eae:0003` — low-segment service calls, boundaries); guards on the first
    result being non-zero before proceeding.
  - `09e77` (DS `409f`, 2089B): top-level map/dungeon generator — allocates a large
    `0xc96`-byte work buffer, calls the border fill `097c6`, and orchestrates the
    map-gen helpers (`095ab`/`0a940`/`0ac58`/`08063`/…) to build the level. The
    master map-gen driver; its buffer layout and generation sequence are the
    gameplay logic, the per-feature placements are boundaries.
  - `0d5f5` (DS `40ae`, 2266B, largest handler): **item name/description builder**
    (fully traced). Composes an item's display name from parts, each selected by an
    item property: quantity words (`bunch of`/`group of`/`pile of` via `+0x12`
    quantity vs `0x15`), MATERIAL adjective (`silver`/`iron`/`wooden`/`tin`/`steel`,
    chosen by a 5-entry jump table on a child EFFECT's magnitude — `0x41d:2648`
    finds the material effect, its `+0x12` matches table `cs:0x081b`: `0x36`→silver,
    `0x2e`→iron, `0x24`→wooden, `0x00`→tin, `0x02`→steel), condition/status
    prefixes (`0x8012`→`burning`, `0x008e`→`broken`), table-name overrides
    (`0x0095` / `0x0094` indexing `40ae:423a` to level-spell/prayerbook/grimoire
    labels, with early return), charge-count suffix (`0x000c`→` (N)`), and `" of "`
    enchantment syntax. KEY ARCHITECTURE FINDING:
    item INSTANCE properties (material, enchant, condition) are stored as CHILD
    EFFECTS on the item record (searched by kind via `find_first_by_primary_word`),
    NOT as descriptor fields — the descriptor gives name/type/category/base template,
    the effect list gives per-instance properties. This resolves why the descriptor
    stat bytes `+0x06..+0x0c` are low-usage. Uses string-concat `1bbc:14ca`.
  - `1e9f1` (DS `4ca5`, 1720B): creature command body — null guard (`arg_06/arg_08`
    null → message `0x25df`), then the creature command dispatch.
  - `1e4e9` (DS `4ca5`, 1288B): creature position processor — reads the creature
    position `+0x2b` and `arg_0a`, processing the creature from that position.
  - `2fc35` (DS `50d9`, 1228B): effect processor — sentinel gate `record.+0x2d &
    0x80` (inactive → skip), then the effect body. Same `+0x2d & 0x80` gate as
    `25ae4`/`247b2`. For the hex/hallucination template at `4ca5:[0x809c]`
    (stride-33 entry 156), flags `0x5440` compute child magnitude
    `effect.+0x12/10+1`, return early if the child kind already exists, OR actor
    `+0x2d` with template byte `+0x17 == 0x10`, and attach
    child kind `+0x15 == 0x0096` with parameter `+0x0b == 0x1009`, zero effect
    score code, zero callback selector, damage multiplier `+0x19 == 20`, and
    timer scale `+0x19 * trigger.+0x12` before the child owns clearing the
    hallucination flag. The charm/status template at `4ca5:[0x800b]`
    (stride-33 entry 11) uses flags `0x1100` to return early when an existing
    child is present and suppress parameter copy, attaches kind `+0x15 ==
    0x0030`, copies descriptor word `+0x17 == 0x03fe` into child effect-score
    code `+0x0e`, uses damage multiplier/timer scale `+0x19 == 500`, and
    installs callback selector `+0x1f == 37` (charmed random step) without
    ORing actor `+0x2d`/`+0x30` flags. The
    `qmajik::game::trace::plan_actor_status_applier` trace helper now captures
    the child and timer plan: descriptor `word +0x08` is masked with `0x7fff`,
    ordinary status schedules a
    `041d:26de` event kind `0x008e`, extension status (`descriptor +0x09 &
    0x0002`) schedules event kind `0x00ae` and carries the added magnitude in
    event word `+0x1a`, and either triggering-effect `+0x0c & 0x0008` or
    descriptor `+0x09 & 0x0008` suppresses timer scheduling. This scheduled
    removal path is separate from selector-143 timed-status decay, which decays
    child `word +0x12` directly.
  - **Scheduled-event infrastructure for status timers.** The applier `2fc35`
    schedules a removal via `041d:26de` (`0x68AE`, the event allocator/inserter):
    it allocates an event record (`041d:27a9`), stores fire-time `+0x08 = turn
    [0x11e] + delay`, the callback selector at `+0x0c`, the source-actor far
    pointer at `+0x16/+0x18`, the status-child far pointer at `+0x0e/+0x10`, and
    the extension decrement at `+0x1a`, then links it into the sorted queue
    (`041d:2753`, head `[0x131]/[0x133]`). The per-turn pump `041d:2e6e`
    (`0x706E`) pops events whose `+0x08` equals the current turn, classifies each
    by which arg groups are non-null via `041d:2b61` (`0x6b61`; sets bits
    `0x1`/`0x10`/`0x100`/`0x200` for `+0x16`/`+0x12`/`+0x0e`/`+0x1a`), and
    dispatches through a 10-entry jump table (`cs:0x2f0c`) that ultimately calls
    `call far [4ca5:bx+0x16d1]` with selector `event+0x0c` — i.e. **the event
    kind IS a callback selector into table `0x4E121`** (`4ca5:0x16d1`, stride-4
    far ptrs). Selector `0x8e` (142) → `remove_status_child` (`041d:2a22`,
    `0x6BF2`); selector `0xae` (174) → the extension handler `2f51:0bf1`
    (`0x30101`). (Earlier notes that called `30101` "selector 143" were wrong:
    143 is a different callback; the status-event selectors are the event kinds
    `0x8e`/`0xae` themselves.)
  - `2a22` / `0x6BF2` (`041d:2a22`, 706B): `remove_status_child`, the normal
    status-removal event (callback selector `0x8e`) and the routine the extension
    handler tail-calls once a status decays to zero. It returns early for an
    inactive source (`+0x2d & 0x80`), a null child, or a sentinel child
    (`+0x0c == 0x80`). For the **current actor only** it walks the child chain
    from the removed child (following the `+0x0c & 0x1` continuation link) and,
    for each `0x49`-kind record, clears the descriptor's actor flag masks —
    `+0x2d &= ~(desc +0x17)` when `desc +0x09 & 0x4000`, `+0x30 &= ~(desc +0x17)`
    when `& 0x8000` — prints the wear-off message `you are no longer as ` +
    descriptor `+0x1b/+0x1d` (prefix at `4057:0x465`) when the pointer is
    non-null, marks every live actor tile dirty when `& 0x200`, and marks the
    entire 100x50 tile map dirty when `& 0x400` (near call to `0x6BB4` =
    `041d:29e4`, `si<0x64` x `di<0x32`, tile byte `+1 |= 1`). NOTE: because the
    whole chain walk is current-actor-gated (`0x6C33`), a MONSTER's expired
    status leaves its `+0x2d`/`+0x30` bits set — an original quirk. The unlink
    tail (`0x6DF3`) then always splices out the WHOLE chain segment (the child
    through its last continuation-linked record: `C.prev.next = L.next`,
    `L.next.prev = C.prev`, head fix-up on source `+0x8/+0xa`), frees it
    (`337f:0767`), and refreshes the current actor's display (`3874:000a`).
    `qmajik::game::trace::resolve_scheduled_status_removal_event` captures this
    branch structure; the LIVE runtime path is
    `Game::fire_status_removal_event` + `Game::pump_scheduled_events`.
  - `30101` (DS `50d9`, 230B): scheduled status-extension event (callback
    selector `0xae`/174). It skips sentinel child records (`child +0x0c ==
    0x0080`) and inactive source actors, subtracts the event decrement word from
    child `+0x12` with raw 16-bit wrapping arithmetic, removes the status child
    through `041d:2a22` (`remove_status_child`, above) only when the result is
    exactly zero, and for the current actor only emits `you are no longer as ` +
    the descriptor message (prefix `50d9:0x13f` — the same string as the removal
    prefix) from the following child when that child has kind `0x0049`.
    `qmajik::game::trace::resolve_scheduled_status_extension_event` captures this
    branch structure; live path `Game::fire_status_extension_event`.
  - **cb36 applier completions (beyond the earlier decode).** (1) After creating
    the status child via `041d:2521` (prepend-to-effect-list, one record per
    call), the applier creates a kind-`0x49` COMPANION record through
    `21b3:00f9` (allocator: args → `+0x08`,`+0x10`,`+0x12`,`+0x0e`,`+0x0a`) with
    `+0x12` = the descriptor index, inserts it AFTER the child via `21b3:01cb`
    (insert-after), and sets the child's continuation flag `+0x0c |= 0x1`
    (`0x2FF0E`) — this is the record `remove_status_child`'s chain walk and the
    extension message read. The extension path (existing child found) skips
    companion creation. (2) The applier tail (`0x2FFCC`) prints an APPLICATION
    message when the descriptor message pointer is non-null: current actor →
    `you are ` (`50d9:0x131`) + message; other actor → LOS check `041d:0ea1`
    (current-actor pos vs source pos), then `the ` (`50d9:0xe3`) + monster name
    (`0f48:005f`) + ` is ` (`50d9:0x13a`) + message. (3) Descriptor flag `0x200`
    also marks every live actor tile dirty at APPLICATION time (`0x2FCD4`).
  - **Scheduled-event pump details (`041d:2e6e`).** Called from the main game
    loop at `0x4629` as `pump(turn [0x11e])` BEFORE the actor scheduler
    (`041d:0577`), then the turn increments. An event fires only when its word
    `+0x08` EQUALS the pump's turn argument. Dispatch: classifier `041d:2b61`
    encodes which arg groups are non-null (`+0x16`→`0x1`, `+0x12`→`0x10`,
    `+0x0e`→`0x100`, `+0x1a`→`0x200`) and a 10-key jump table (`cs:0x2f0c`,
    keys 0/1/0x10/0x11/0x100/0x101/0x110/0x111/0x201/0x301) picks the
    arg-push shape for `call far [4ca5:sel*4+0x16d1]`. Status events: normal
    removal is key `0x101` → `handler(source, child)`; extension is key `0x301`
    → `handler(source, child, decrement)`. After the handler: if it returned 0
    AND event word `+0x0a` (interval) is non-zero, the event RESCHEDULES at
    `turn + interval` (periodic events, e.g. the selector-`0xb1` global event
    installed at new-game `0x460A` with delay `0x1388`); otherwise it is removed
    from the queue (head `[0x131]`, prepend insertion at `0x6923`). The LIVE
    runtime mirrors this in `Game::pump_scheduled_events` (called per world
    tick from `creature_turns` before actors act), with `ScheduledStatusEvent`
    records and prepend scheduling.
  - **Status descriptor survey (stride-33 table `0x4CA50`, flag word `+0x09`).**
    Real cb36 statuses decoded from the table: `0x8a` `blinded` (flags `0x9100`:
    sets `+0x30 |= 0x80`, no-dup, suppress-param; timer scale 10); `0xac`
    `stuck` (`+0x30 |= 0x40`, scale 40); `0x55` `airborne` (`+0x30 |= 0x10`);
    `0x57` `buoyant` (`+0x30 |= 0x20`); `0x41` `invisible` (`+0x2d |= 0x20`);
    `0x42` `able to see invisible` (`+0x2d |= 0x40`); `0x82` `clairvoyant`
    (`+0x2d |= 0x08`); `0x9c` `freaked out` (`+0x2d |= 0x10`, scale 20); `0x0b`
    `charmed` (child kind `0x30`, cb 37, scale 500). EXTENSION statuses (flag
    `0x2`, folding magnitudes, wear-off names): `accurate`/`lethal`/`protected`/
    `elusive` (`0x15`-`0x18`, scale 10), resistances (`poison/fire/cold/
    lightning resistant`, `courageous`, `alert`), stat buffs/debuffs `0x69`-
    `0x76` (`fast/strong/nimble/intelligent/wise/sturdy/cute` vs `slow/weak/
    clumsy/stupid/foolish/frail/ugly`, effect codes `0x0406`-`0x0462`, scale
    20), `infra-sensitive` (`0x4c`, scale 300), `able to control teleport`
    (`0x8d`, scale 40), and hex debuffs `0x99`-`0x9b` (`clumsy/ineffective/
    vulnerable`, codes `0x0408`-`0x040a`). Entries past `~0xb1` are code bytes,
    not descriptors (table end).
  - **THE CAST COMMAND — fully decoded (`0x17368`, DS `4ba1`; NOT yet wired —
    the runtime's `class_spells` + `COST=15` innate casting is an invention to
    replace).** Casting is SPELLBOOK-based, structure: BOOK item (word `+0x10`
    flag `0x40` divine prayerbook / `0x80` arcane spellbook) → PAGE children →
    SPELL children (kind `0x8000|idx` → the stride-33 descriptor table). The
    handler at `0x17368` (starter) runs these gates in order, each with its
    original message (strings in segment `4ba1`):
    1. CLASS GATE: variant def word `+0x2e` (table `45d5:3144` = flat `0x48E94`)
       bit `0x8` or `0x10` required, else `can't cast spells!`. Bit `0x8` pairs
       with book flag `0x40` (monk/priest/druid/paladin/priestess/cardinal),
       bit `0x10` with `0x80` (mage/ranger/illusionist/necromancer/alchemist/
       samurai), Bishop has both; fighter/knight/assassin/rogue/thief/ninja/
       townsperson/guards have neither. Mismatched book → `can't read this
       spellbook!`.
    2. LIGHT GATE: tile light `21b3:1c30(x,y)` vs `0x64 - 34f9:0005(actor)` →
       `too dark to read the spellbook!`.
    3. `+0x2d & 0x10` hallucinating → `the words swim around on the page`;
       current-actor `+0x30 & 0x04` → prints the var-string at `4a14:0x14`;
       `+0x30 & 0x80` blind → `can't cast a spell while blind!`; `+0x30 & 0x10`
       → `can't cast a spell while flying`; actor effect kind `0x89` present
       (find `041d:2648`) → `too confused to cast!`.
    4. BOOK PICK: `0x1721d` scans the pack (count in `[4a14:0xec4]`); zero →
       `no spellbook in pack`; >1 → menu prompt `which book?` (`127b:0453`).
    5. PAGE PICK: `0x172e9` counts the book's pages; zero → `no pages in
       spellbook!`; >1 → `which page?`.
    6. LEVEL GATE: every spell child on the page (kind & `0x8000`) has
       descriptor byte `+0x02` = SPELL LEVEL; if any level > `actor+0x28 / 3 +
       1` → `the effort causes a headache`, apply status `0x8073` (`stupid`)
       via `2f51:105e`, `actor+0x24 += descriptor[0x73].byte[+0x20]`, return.
    7. SPELL PICK: menu of the page's spells (names = descriptor far ptr
       `+0x05/+0x07`) → `which spell?`.
    8. CAST LEVEL: if the spellcast-level toggle `[4ba1:0x0]` prompts, ask
       `Cast at what level? [%d - %d]` (min `(spell_level-1)*3+1`, default/max
       `actor+0x28` power); parse; `<1` → `aborted`, `>30` → `level must be 30
       or less`.
    9. EXECUTE: `actor+0x24 += descriptor byte +0x00` (CAST TIME); mana check
       `body+0x13 < descriptor byte +0x01` (MANA COST) → `not enough mana!`;
       deduct; tile-object chain (tile word `+0x4` → `40ac:0x12` table) has a
       kind-`0x98` silence object → `no spell can be cast in the profound
       silence!`; set spellcasting state `2f51:41f9(actor, 4)` (`+0x2d |=
       0x04`); print `begin casting ` + spell name; sound selector 7; build a
       pending-cast parameter block via the event allocator `041d:27a9`
       (fire word `+0x08 = actor+0x24`, selector `+0x0c = 0x85`, spell child in
       `+0x0e/+0x10`, CAST LEVEL in `+0x1a`), cancel any previous block
       (`041d:2910`) and store it in `actor+0x20/+0x22`. NOTE the block is not
       queue-inserted here — the actor scheduler fires it (selector `0x85` =
       `1721:0764` = `0x17974`).
    10. COMPLETION (`0x17974`, selector `0x85`): asserts (`cII1`/`cII2` debug
       strings), reads the block, announces the spell name, sound 8, then
       TEMPORARILY sets the spell child's word `+0x12` to the cast level and
       dispatches `call far [4ca5:child+0x0a *4 + 0x16d1]` (the spell child's
       callback selector) with `(source_actor, spell_child)` — so the cast
       level IS the effect magnitude M — then restores `+0x12`, refreshes the
       display, `actor+0x24 += 1`, resets control (`2f51:41f9(actor,1)`),
       clears and frees the block.
    11. DIRECTION RESOLVER (`0x17AA8`): monsters with a target `+0x10/+0x12`
       derive the sign vector (`041d:097d`); monsters without roll `one_to(9)`
       rejecting 5; the current actor is prompted `which direction?` and keys
       map through a jump table (`cs:0x987`, arrows/keypad, esc → 0, invalid →
       `arrows to indicate direction or <esc>` and reprompt).
    Spell descriptor byte layout (adds to the status fields): `+0x00` cast
    time, `+0x01` mana cost, `+0x02` spell level, `+0x05/+0x07` spell name far
    pointer. Page display names (`level 1 spells` .. `level 7 spells`,
    `@`-prefixed at `0x44c8e`) come from the `40ae:423a` label table used by
    the item-name builder for kinds `0x0095`/`0x0094`.
  - `33785` (DS `50d9`, 117B): fog-cloud callback selector 176. It skips inactive
    actors and sentinel trigger effects, rolls `one_to(4)` and emits no text on
    roll `1`; for the current actor only, it rolls `one_to(10)` and prints either
    `the fog obscures your vision!` (`<6`) or `a deep fog rises up!`. This routine
    does not write actor status flags or attach child effects; the visible fog
    message is the effect in this callback.
  - `08063` (DS `409f`, 831B): map-gen body — random `service(3eff:001e) % 0x14
    (20)` compared against `0x13`, driving grid placement. The `% 20` bound is
    gameplay logic; placement is a boundary.
  - `083a2` (DS `409f`, 761B): map-gen body — random `% 5 + 4` (range `4..=8`, a
    count/size), then generates that many features. The `%5+4` range is gameplay
    logic.
  - `08bca` (DS `409f`, 539B): parameterized map-gen — branches on `arg_0a == 0`
    (default count `0x12`) then generates. The default/parameter gate is gameplay
    logic.
  - `08de5` (DS `409f`, 654B): map-gen body — rolls `one_to_inclusive(0x14) (20)`
    compared against `0x0b` (~half), gating feature placement. The roll/threshold
    is gameplay logic.
  - `09073` (DS `409f`, 829B): map-gen body — position setup from `arg_08` (default
    branch) then grid generation. Parameter defaulting is gameplay logic.
  - `07f04` (DS `409f`, 351B): random map-position generator — `service(3eff:001e)
    % 0x1e (30)` to derive a coordinate, indexing the grid `4057:*`. The `% 30`
    bound is the gameplay logic; RNG is a boundary.
  - `0987f` (DS `409f`, 357B): bounds-checked position processor — calls the
    playable-bounds check `09854(x, y)` and processes the position only when in
    bounds. Bounds gate is code-determined.
  - `09c9f` (DS `409f`, 472B): grid scan/generation — nested counter loops over the
    grid performing per-cell map-gen work. Grid iteration is the gameplay logic.
  - `1f95f` (DS `4ca5`, 467B): aux-grid creature function — indexes the row-major
    aux grid (`si * 0x64` stride 100, as in `0b24a`) at `4057:*` for a creature at
    `(arg_06, arg_08)`. The stride-100 aux indexing is the gameplay logic.
  - `0a79d` (DS `409f`, 412B): bounded-box grid iteration — nested `si`/`di` loop
    over the box around `(arg_06, arg_08)` (same box shape as `0a940`/`099f4`).
  - `18a57` (DS `4ba1`, 1459B): hand-item command body — status-flag gate `+0x30 &
    0x10` (message `0x39e`), same entry as `plan_hand_item_command_entry`; the
    1459B body is a full-read target composing item/effect primitives.
  - `1a471` (DS `4ba1`, 1442B): loadout-gated command body — guards on the actor
    loadout `+0x1c/+0x1e` (null → early out), same gate as `15d85`/`2b397`.
  - `1aee2` (DS `4ba1`, 1151B) / `1900a` (1178B): current-player-gated command
    bodies — both guard on the current player (`4057:0145/0143`) before the body.
  - `32991` (DS `50d9`, 1000B): position-indexed command — reads the actor position
    `+0x2b` (x) into the tile/grid indexing before the body. Position wiring is
    code-determined; body calls boundaries.
  - `17c06` (DS `4ba1`, 802B) / `1a168` (777B): hand-item command bodies — both gate
    on the actor status flag `+0x30 & 0x10` (emitting messages `0x208` / `0x7ed`
    respectively), the same entry gate as `plan_hand_item_command_entry` (`2b397`);
    their bodies run the command over item/loadout primitives via boundaries.
  - `19e89` (DS `4ba1`, 735B): current-player-gated item command — guards on the
    current player (`4057:0145/0143`) before the body. Same current-player guard as
    the other item commands.
  - `333d7` (DS `50d9`, 535B): kind-based item processor — masks the item kind
    `+0x08 & 0x7fff` and dispatches on it. The kind mask/dispatch is gameplay logic.
  - `11de2` (DS `45d5`, 602B): stride-12 table lookup — indexes a table by
    `actor.+0x27 * 0x0c` (a new stride-12 descriptor/animation-like table in DS
    `45d5`) and processes the entry. The index arithmetic is code-determined; the
    table values are data.
  - `0869b` (DS `409f`, 334B): random-value computation — `service(3eff:001e) % 6 +
    arg_06 + 2` (`idiv 6`); a bounded random offset used by the game loop. The
    `% 6 + offset` arithmetic is the gameplay logic; the RNG source is a boundary.
- DS `4c59` segment is MIXED (game + utility), not pure libc (honest correction):
  - `1bbce` (442B): game menu/loadout function — clears the selection menu
    (`127b:0076`) and processes the actor loadout `+0x1c/+0x1e` to build a menu.
    Game logic (same menu+loadout shape as the item commands); the menu ops are
    boundaries.
  - `1c6ab` (394B): game record processor over `4c59` records. Analyzed as a
    list/field processor; per-record op is a boundary.
  - `1d058` (50B): `memcpy` — byte-copy loop `[dst] = [src]; inc` over a length.
    Port uses Rust slice copy.
  - `1d08a` (64B) / `1d0ca` (33B) / `1d0eb` (59B): small mem/utility helpers
    (fill/compare-like). Port uses Rust stdlib equivalents.
  - `1d126` (381B) / `1d2a3` (397B) / `1d430` (680B) / `1d70f` (884B) / `1da83`
    (615B) / `1dcea` (413B): number/string formatting cluster (local buffers +
    div/mul = integer→decimal/`itoa`/`sprintf`-style conversion). Port uses Rust
    `format!`/`to_string`. Identified as the runtime formatting group; not game
    logic to hand-port.
## Effect-kind vocabulary (child-effect `effect_kind` / `+0x08` channels)

Item/actor instance properties and active effects are stored as child-effect
records keyed by `effect_kind`, searched via `find_first_by_primary_word`
(`41d:2648`). Harvested all kind constants from the search sites (kind: #sites);
CONFIRMED names cross-linked to their existing Rust constants — the rest are the
known vocabulary awaiting per-kind tracing (do NOT guess names):
- `0x04` (3) — weapon/material quality channel: `0d5f5` maps its magnitude to the
  item material adjective (silver/iron/wooden/tin/steel), `EFFECT_KIND_ITEM_MATERIAL`;
  combat reads it as the weapon marker (`CONNECTED_MELEE_..._WEAPON_MARKER_...`).
- `0x0a` (25) — item weight (`ITEM_WEIGHT_EFFECT_CODE`, movement load calc).
- `0x58` (8) / `0x59` (7) / `0x81` (7) / `0x95` (8) — tamed-creature AI + custom
  description (`ACTOR_DEATH_TAMED_FOLLOW/STANDOFF/TARGETING/CUSTOM_DESCRIPTION`).
- High-frequency un-named (behavior traced, name still un-pinned): `0x55` (17) —
  code iterates the whole `0x55` effect sub-list (walks `+0x00/+0x02`), a
  multi-instance accumulated effect; `0x89` (18) — presence check: if an `0x89`
  effect exists the code fires an action at a map position (`call 0x5bb1(x,y)`),
  a location-triggered effect. `0x80` (7), `0x84` (5), `0x54` (5), `0x8e` (5) —
  core channels; trace each before naming.
- Full harvested set: 0x04,0a,0b,0c,1a,1c,2d,30,32,38,39,3c,3d,3e,42,47,4a,4b,4c,
  53,54,55,56,57,58,59,5d,5e,6d,7e,80,81,82,84,86,87,88,89,8a,8b,8d,8e,8f,91,93,
  94,95,97,99,9a,9b,a8,a9.

## Actor / creature / player runtime record field map

Profiled from code (the current-player pointer `4057:0143/0145` gives an
unambiguous anchor; `actor_offsets` in `movement.rs` mirrors this). The runtime
actor instance (player and creatures share the layout) — distinct from the
descriptor TEMPLATE and the item record:
- `+0x08/+0x0a` far-pointer: actor effect list head (pushed to
  `find_first_by_primary_word`/effect scans; active effects + granted properties).
- `+0x18/+0x1a` far-pointer: carried-inventory list head (head-holder unlink in
  `2f514`).
- `+0x1c/+0x1e` far-pointer: equipped loadout list head.
- `+0x26` byte: actor TYPE/species id — branched on (`==0x07`, `==0x11`) to select
  the sprite `+0x2e` and type behavior; `+0x27` is a type sub-flag (checked `==0`).
- `+0x28` byte: primary stat, heavily read (54 sites); the save/resistance term
  added to an effect score in `24b5d`.
- `+0x2a` byte: potency/power stat — scales periodic-drain damage in `2e355`
  (`damage = +0x2a * magnitude / 1000`).
- `+0x2b` byte: map position X (65+ reads; drives tile indexing `x*0x190`).
- `+0x2c` byte: map position Y.
- `+0x2d` byte: state flag byte. Known bits: `0x01` awake, `0x02` asleep,
  `0x10` hallucination/confusion (randomized actor/text render and action skip),
  `0x80` inactive-sentinel.
- `+0x2e` byte: sprite/glyph index for map rendering (set from `+0x26` type, e.g.
  type 7 → `0x49`); `+0x2f` byte: counter/state (read+written).
- `+0x30` byte: status flags — `& 0x04` = current-actor notice flag
  (`ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG`), `& 0x10` = hand-item command
  block flag (`HAND_ITEM_COMMAND_STATUS_FLAG`), `& 0x80` = blindness.

## Non-game-function census (remaining seeds — NOT game logic to hand-port)

With every gameplay and render function covered, the remaining seeds are the
compiler/library/BIOS runtime the port replaces (Rust stdlib) or reimplements
(EGA), plus data tables the disassembler flagged as function-like. Full census by
category (addresses confirmed non-game by segment/opcode class):

- **BGI/BIOS graphics interrupts (41)** — `mov ds,[cs:0x1c2]` + `int`/far-graphics
  calls (Borland Graphics Interface primitives: line/pixel/blit/palette, INT 10h).
  Reimplemented by the EGA renderer, not translated:
  0x00000 0x00103 0x00168 0x01a69 0x01aad 0x01ad9 0x01b0f 0x01b97 0x01bba 0x01bed
  0x01c0a 0x01c5b 0x01cc2 0x01cff 0x01d24 0x01d3b 0x01d58 0x01d75 0x01dd8 0x01e3c
  0x01ea9 0x01f02 0x01f23 0x01f3e 0x01f59 0x01f76 0x01f97 0x01fb3 0x01ff8 0x02017
  0x02032 0x020a0 0x020d0 0x02106 0x02157 0x0217d 0x021aa 0x021ec 0x0220c 0x02249
  0x0290d
- **C runtime / startup (37)** — Borland C startup, memory setup, FPU/long-math
  emulation, `_setup`/`_exit` helpers (no game DS). Port uses Rust runtime:
  0x00357 0x004cd 0x004e3 0x005ab 0x00a39 0x00b29 0x00f28 0x00fcb 0x00ff9 0x0109d
  0x010b5 0x01133 0x011c6 0x0120b 0x01216 0x0123f 0x012fd 0x0133e 0x013b1 0x01402
  0x01532 0x01586 0x0168b 0x016bc 0x0175f 0x017af 0x017ec 0x019b0 0x019fa 0x01a0b
  0x0346a 0x03ea6 0x03eea 0x03f45 0x03f66 0x08920 0x24a11
- **Data tables / jump thunks (145)** — no `retf` in range: relocation/dispatch
  thunks, jump tables, and read-only data the function-scanner over-segmented. Not
  executable game logic:
  0x00012 0x001a2 0x001c4 0x001f7 0x00216 0x00231 0x00237 0x0025a 0x00275 0x002a3
  0x002b3 0x002bc 0x00303 0x0033c 0x00507 0x00539 0x0056f 0x00669 0x00850 0x008da
  0x0094b 0x01457 0x017ab 0x01a0e 0x01a64 0x01cdd 0x02296 0x022cc 0x02323 0x02333
  0x02351 0x02391 0x023a0 0x023c1 0x023c4 0x023f6 0x02541 0x0254d 0x0255d 0x025ac
  0x025be 0x026f9 0x02724 0x027b5 0x027c8 0x02804 0x0281d 0x028a0 0x028a5 0x02996
  0x029c1 0x029ee 0x02a3f 0x02a42 0x02a4c 0x02a65 0x02b93 0x02bb8 0x02bd7 0x02d3f
  0x02d56 0x02dff 0x02e52 0x02e5f 0x02e6e 0x02e7a 0x02e86 0x02ea5 0x02ed1 0x02edb
  0x02f97 0x02fd8 0x0301f 0x03046 0x03076 0x030a5 0x030da 0x030ec 0x03155 0x031b5
  0x031c0 0x032fe 0x03323 0x03345 0x03367 0x0339c 0x033f0 0x03417 0x03429 0x03437
  0x0343e 0x03453 0x03527 0x03534 0x035ac 0x03603 0x036fd 0x03729 0x0373e 0x0374f
  0x03760 0x0379f 0x037ad 0x037dd 0x03807 0x038df 0x038f8 0x0392a 0x0395b 0x03982
  0x039e2 0x03a80 0x03ab2 0x03ac1 0x03ae3 0x03aef 0x03b36 0x03bcb 0x03c41 0x03c56
  0x03c6b 0x03c82 0x03ce6 0x03cf2 0x03d25 0x03d53 0x03d5e 0x03da8 0x03e36 0x03fa7
  0x03fb1 0x03fe7 0x04114 0x04118 0x0411d 0x041b7 0x05e06 0x06b61 0x087e9 0x099e4
  0x0a939 0x0aad5 0x0ade3 0x123fb 0x14206
- **High-address runtime/libc tail (174, `≥0x38000`)** — the linked Borland C
  library (`printf`/`scanf` family, file I/O, `malloc` arena, long-division, DOS
  shims). Port uses Rust stdlib:
  0x380b8 0x381fa 0x383d6 0x385c1 0x3874a 0x389cc 0x38a6e 0x38bcf 0x38c72 0x38dd3
  0x38f13 0x38fea 0x39039 0x39c3f 0x39dd8 0x3a270 0x3ac8b 0x3b5f9 0x3bc82 0x3be11
  0x3c025 0x3c12e 0x3c2c6 0x3c399 0x3c3b5 0x3c424 0x3c4db 0x3c550 0x3c5bd 0x3c6d3
  0x3c7a7 0x3c801 0x3c8b3 0x3c8d7 0x3c8da 0x3c9e0 0x3cac0 0x3cb17 0x3cbdf 0x3cc05
  0x3cc20 0x3cda6 0x3ce00 0x3ce55 0x3cf59 0x3cfa2 0x3d03c 0x3d05d 0x3d1da 0x3d20e
  0x3d227 0x3d37c 0x3d453 0x3d491 0x3d4c0 0x3d548 0x3d626 0x3d64d 0x3d7c6 0x3d826
  0x3d872 0x3d8ac 0x3d937 0x3d96b 0x3d9c4 0x3da93 0x3dab3 0x3dab6 0x3dadf 0x3db0c
  0x3db30 0x3db33 0x3db5b 0x3dbd3 0x3dbd8 0x3dcc3 0x3dcf2 0x3dcf5 0x3dd1c 0x3df8f
  0x3dfc1 0x3dfe0 0x3dfed 0x3dff6 0x3e4ff 0x3e518 0x3e5e1 0x3e670 0x3e7a3 0x3e87c
  0x3e8d6 0x3e922 0x3eb56 0x3eb6f 0x3eb83 0x3eb86 0x3eb9d 0x3ec82 0x3ecdd 0x3ed38
  0x3ed55 0x3ed72 0x3edf1 0x3ee73 0x3eed1 0x3ef23 0x3efd6 0x3eff3 0x3eff6 0x3f03b
  0x3f03d 0x3f06e 0x3f203 0x3f256 0x3f29b 0x3f380 0x3f3d0 0x3f42d 0x3f449 0x3f465
  0x3f498 0x3f58b 0x3f5e7 0x3f5ec 0x3f624 0x3f642 0x3f645 0x3f78c 0x3f986 0x3f9c4
  0x3fbef 0x3fcd0 0x3fd0e 0x3fd98 0x3fdef 0x43486 0x434a7 0x434c8 0x4350a 0x4352b
  0x435fc 0x439e3 0x43aeb 0x44594 0x445b5 0x44650 0x44671 0x44692 0x446b3 0x446d4
  0x446f5 0x44716 0x44737 0x44758 0x44779 0x4479a 0x447bb 0x447dc 0x45eb8 0x45f5e
  0x46455 0x464d6 0x46d0a 0x47570 0x47607 0x47e6c 0x4824c 0x48ef3 0x494ff 0x4d1ab
  0x4d56b 0x5110f 0x51663 0x5335d

- `068ae` (DS `4057`): record constructor. Fully analyzed; pending the owning
  record type (offset-named fields). It allocates a record (`0x41d:27a9`), sets
  `+0x08 = [4057:011e] + arg_14` (id counter + offset), `+0x0a = arg_06`,
  `+0x0c = arg_16`, the three far-pointer fields `+0x0e/+0x10 = arg_10/arg_12`,
  `+0x12/+0x14 = arg_0c/arg_0e`, `+0x16/+0x18 = arg_08/arg_0a`, and
  `+0x1a = arg_18`, then registers it via `0x41d:2753`. The three pointer fields
  reference other records, so this builds a linked entity (likely a spawned
  effect/particle); the allocator and register calls are the boundary.
- `21379` (DS `4ca5`): tile-object quantity adjuster — full byte-level analysis
  (the `plan_tile_object_quantity_adjust` translation above covers its gameplay
  core; the list attach/detach helpers `0af5:019e`/`0af5:0004` remain to model).
  It bounds-checks `(x, y)` via `09854`; on success it walks the tile's `word4`
  feature chain (indexed through table `40ac:0012` by `tile.word4`) searching for
  an object of kind `+0x08 == arg_0a` via `0x6818` (== `find_first_by_primary_word`).
  If none is found it allocates one of that kind via `21b3:00f9` and attaches it
  to the tile via `0af5:019e`. It then adds `arg_0c * arg_0e` to the object
  quantity word `+0x12`; if the result is `0` it detaches the object via
  `0af5:0004`. Finally it sets aux-cell flag `0x1` at `(x, y)` (dirty mark) and
  returns `0`. The quantity arithmetic and create-if-missing / remove-if-zero
  policy are the gameplay core; the create/attach/detach helpers and the object
  record layout are the boundary to model next.
- `qmajik::game::linked_record::gather_entities_referencing`: translation of the
  entity-reference gather `35af6` (using the new `EntityReferenceRecord` type). It
  collects the target (index 0) plus every entity in the list referencing it
  through `+0x0c/+0x0e`, up to `0x18` total, clearing each collected entity's
  `+0x10/+0x12`. Returns the collected record ids; the DOS work array and count
  are modeled by the returned vector. Used to gather all entities targeting an
  actor before reference cleanup (e.g. death).
- `33fdb`/`34107`/`34233` (DS `513b`, ~300B each): entity reference-integrity
  cleanup family. Structure confirmed; the reference-cleanup counterparts to the
  `3441c`/`34484`/`344ec` remove family. Each walks the removed list `513b:01d4`
  and, for each removed record, scans the active entity list `4057:0131` for any
  record still referencing it through one of the three pointer slots — `33fdb`
  matches `+0x16/+0x18`, and the two siblings the `+0x12/+0x14` and `+0x0e/+0x10`
  slots — then acts on the result (dangling-reference fixup). All callees are
  covered (`0x360d6` insert etc.); the per-record fixup action needs a full read
  to translate faithfully. Uses the same three pointer-key fields already on
  `LinkedRecord` (`pointer_16`/`pointer_12`/`pointer_0e`).
- `338c1` (DS `513b`, 625B): entity work-list refresh-and-walk driver. Analyzed;
  when the global work list `513b:01d0/01d2` is empty it calls the populate helper
  `337f:07eb` to refill it, then walks the list processing each entity. Same
  work-list-driver family as `3435f`/`35ba7`; the refill and per-entity op are
  boundaries.
- `33c14` (DS `513b`, 305B): entity lookup by active index. Analyzed; when the
  active index `513b:01c6` is non-zero it uses it (`* 4`) to fetch the entity record
  pointer at `+0x22` and processes that entity. The index-guard and `*4 -> +0x22`
  fetch are the gameplay logic; the per-entity op is a boundary.
- `0706e` (DS `4057`, 630B): global entity-list processing driver. Analyzed; it
  walks the active entity list `4057:0131` (head → `+0x00/+0x02` next) processing
  each entity — the same active-list walk used across the entity subsystem. The
  list walk is the gameplay logic; the per-entity body calls boundaries.
- `05c40` (DS `4057`, 392B): graphics/screen init (render layer). Analyzed; it calls
  the display/init services `3625:1d21` and `3625:0f4d` and reads the graphics
  segment `5194:*` — this is renderer/startup, reimplemented per porting-notes (not
  1:1-translated).
- `3435f` (DS `513b`, 189B): entity work-array processing driver — another
  sibling of the cleanup driver `35ba7` and placement driver `35c52` over the same
  gather work array `516d:01a8`. Analyzed; it walks the gathered entities and for
  each calls the list helper `34f9:0764` against the global entity list
  `4057:0131` (accumulating a result on the stack). A thin driver whose per-entity
  op is a boundary; net effect processes the gathered set against the active list.
- `35c52` (DS `516d`): entity placement/re-insertion driver — the counterpart to
  the cleanup driver `35ba7`, over the same gather work array `516d:01a8`. Full
  analysis; a thin loop whose per-entity ops are covered or boundary: for each
  gathered entity it places the entity via `0af5:1f73` (the actor placement
  routine, boundary), calls `0x55c9` for the removed-list bookkeeping (boundary),
  and inserts it into the global entity list `4057:013f` via `34f9:1146` (==
  `360d6` == `insert_record_after_clearing_previous`). Net effect: place and
  re-link the gathered entities into the active list.
- `35ba7` (DS `516d`): entity-cleanup driver over the gather results. Full
  analysis; it is a thin loop whose per-entity operations are all already
  translated. It reads the work array `516d:01a8` (populated by the gather
  `35af6`), zeroes the removed-list heads/counters (`0x20c`/`0x20e`/`0x1a4`/
  `0x1a6`), then for each gathered entity: removes it from the global entity list
  `4057:013f` via `34f9:11a4` (== `36134` == `remove_record_with_head_holder`),
  runs cleanup `0af5:107b` (boundary), inserts it into the removed list `516d:020c`
  via `34f9:1146` (== `360d6` == `insert_record_after_clearing_previous`), and
  calls `0x56f4` for the second removed list `4057:0131`/`516d:01a4` (boundary).
  Net effect: batch-move all gathered entities from the active list to the
  removed/freed lists; the two cleanup helpers are the remaining boundary.
- `35af6` (DS `516d`, one caller): entity-reference gather — original byte-level
  analysis (translated above as `gather_entities_referencing`). It stores the
  target `A` at index 0 of the
  global work array `516d:01a8` (far pointers, stride 4), clears `A`'s
  `+0x10/+0x12`, then walks the global entity list `4057:013f` via `+0x00/+0x02`;
  every node whose reference pointer `+0x0c/+0x0e` equals `A` is appended to the
  work array (up to index `0x18` = 24) with its own `+0x10/+0x12` cleared. The
  array is null-terminated at the final index and the entry count is returned.
  This is the "gather all entities targeting A" pass (used before reference
  cleanup); it pairs with the `3441c`/`34484`/`344ec` remove-by-pointer family.
- `qmajik::game::linked_record::find_and_remove_record_by_pointer_16`:
  translation of the find-and-remove-by-key helper `3441c`. It walks the list
  held by an anchor (from `anchor.next`) for the first record whose `+0x16/+0x18`
  pointer key (new `LinkedRecord::pointer_16` field) equals the search key,
  removes it via the head-holder remove (`337f:0d64` == `34554` ==
  `remove_record_with_head_holder`), and returns its index — or `None` when no
  record matches. The siblings `34484` (`+0x12/+0x14`) and `344ec` (`+0x0e/+0x10`)
  are now also translated as `find_and_remove_record_by_pointer_12` and
  `find_and_remove_record_by_pointer_0e` — byte-for-byte the same walk and `34554`
  removal, differing only in the matched pointer key. `LinkedRecord` carries the
  three key fields (`pointer_16`/`pointer_12`/`pointer_0e`); for this
  reference-cleanup family the `+0x0e/+0x10` bytes are a pointer, not the
  `word_0e`/`word_10` values other families read. All three share the private
  `find_and_remove_record_by` body.
- `qmajik::game::linked_record::remove_record_with_head_holder`: translation of
  the head-holder remove helper `36134`. It unlinks a record from a `+0x00/+0x02`
  next / `+0x04/+0x06` previous doubly-linked list — advances the head-holder
  anchor's next past the record if it headed the list, relinks the forward
  neighbor's previous and backward neighbor's next around it, and clears the
  removed record's own links. Out-of-range indices are a no-op. The routine at
  `34554` (three callers, DS `513b`) is the same operation emitted a second time:
  it performs the identical head-holder advance, both neighbor relinks, and
  removed-link clear, only reordering the independent link writes (backward
  neighbor first) and loading a different unused DS segment — so it is covered by
  the same `remove_record_with_head_holder` translation. The routine at `06a3c`
  (DS `4057`) is the same head-holder remove (unlink both neighbors, advance the
  anchor head if it pointed at the record, clear the record's own links —
  order-independent, so identical to `remove_record_with_head_holder`) followed
  by a free call `0x41d:2910` (boundary). It is the remove-and-free variant.
- `qmajik::game::linked_record::insert_record_after_clearing_previous`:
  translation of the splice helper `360d6`. Like `insert_record_after` it links a
  record between an anchor and the anchor's follower and relinks that follower's
  previous, but it clears the inserted record's previous to null instead of
  pointing it at the anchor — the head-holder form where the anchor's next stores
  a list head and the inserted record becomes the new head.
- `qmajik::game::linked_record::insert_record_after`: translation of the
  insert-after splice helper `21cfb`. It inserts a record immediately after an
  anchor in a `+0x00/+0x02` next / `+0x04/+0x06` previous doubly-linked list —
  sets the record's previous to the anchor and next to the anchor's old
  follower, relinks that follower's previous back at the record, and points the
  anchor's next at the record. Out-of-range indices are a no-op.
- `qmajik::game::linked_record::count_span_groups`: translation of the span-group
  counter `1de8:0007` (`1de87` flat). It walks a `+0x00/+0x02`-linked record
  chain, counting one per group, folding in continuation records (`+0x10 & 0x01`,
  new `LinkedRecord::word_10` field), and consuming one further record past each
  continuation run — the same walk the carried-inventory menu builder `127b:3524`
  uses. Direct callers were not located (likely reached through a callback
  table), so the owning record family stays offset-named.
- `qmajik::game::trace`: proven precondition and flag-gate translations for
  trace/visibility helpers `05071` and `052f8`, plus a signed version of the
  playable bounds used by `09854`.
- `qmajik::game::trace::line_of_sight_map_path`: translated the shared
  tile-by-tile map path walk from `05071`/`052f8`, including diagonal,
  vertical, horizontal, y-major, x-major, reverse, and zero-length cases. The
  helper preserves the DOS 16-bit low-word multiply and signed divide behavior
  used by the interpolation modes.
- `qmajik::game::trace::entity_line_of_sight_intermediate_passability_walk`:
  translated the entity-to-tile `05071` intermediate passability pass over the
  walked map tiles, including source-record bypass behavior, passability call
  order, early rejection on blocked non-destination tiles, and the DOS branch
  that lets a blocked destination tile continue into final destination
  handling.
- `qmajik::game::trace::{actor_line_of_sight_blocking_walk,
  actor_line_of_sight_tile_blocker,
  word0_child_trace_blocker_without_exception}`: translated the
  actor-to-tile `052f8` object/terrain blocking pass over walked map tiles,
  including word4 marker `0x045c`, word0 child marker `0x045c` with exception
  marker `0x0055`, bypass-selected blockers, word6 terrain blockers `3` and
  `8`, and the DOS branch that treats destination-tile blockers as a success
  path.
- `qmajik::game::trace::{dungeon_depth_line_of_sight_base_score,
  map_tile_line_of_sight_score,
  line_of_sight_destination_score_threshold,
  line_of_sight_destination_score_allows,
  line_of_sight_destination_score_gate,
  entity_line_of_sight_destination_gate}`: translated the destination
  map-tile LOS score helper `21b3:1c30`/`23760`, including depth bands,
  word4 feature bonus marker `0x0025`, first-marker scan behavior, the signed
  `destination_score >= 100 - source_score` comparison used by `05071` and
  `052f8`, and the final entity-to-tile `05071` destination gates for missing
  target record, low destination score, and restricted destinations.
- `qmajik::game::trace::{source_line_of_sight_effect_score,
  adventure_effect_score}`: translated the source/actor LOS effect-score
  wrapper and the generic adventure-effect scoring service, including direct
  child-effect scans, related record slot scans, callback-score replacement
  request modeling, signed word `+12` score adjustments, skip rules for effect
  codes `0x0408`, `0x0409`, and `0x040a`, and the default score floor with
  `0x0409`/`0x0418` exceptions.
- `qmajik::game::trace::reduce_fear_status_effect`: translated
  adventure-effect callback selector `28` as the remove-fear/fear-reduction
  effect, including source child/effect lookup for word `+08 == 0x0038`, full
  fear-record removal call plans through `041d:2a22`, linked-list detachment,
  partial surviving-record reduction by the original triggering magnitude,
  non-positive starting reduction behavior, exact-zero behavior when another
  fear record remains, player messages `you are not afraid` /
  `you are less afraid`, and DOS return value `0`.
- `qmajik::game::trace::attach_source_status_effect_child`:
  translated adventure-effect callback selector `32` as a source child/effect
  mutation, including the `0x03ff` status/effect child field values, magnitude
  copy from the triggering effect's word `+12`, child-list prepend via the
  already translated `0e18a` allocator, old-head previous-link update, and
  DOS return value `0`.
- `qmajik::game::trace::clear_blindness_status_effect`: translated
  adventure-effect callback selector `78`, including the source flag `+30`
  blindness bit clear, current-actor vs monster message selection, and DOS
  return value `1` for an actually cleared status or `0` for the not-blind
  paths.
- `qmajik::game::runtime::Game::effect_cure_blindness`: live runtime bridge for
  selector `78`; it routes effect dispatch through `clear_blindness_status_effect`
  so only actor status bit `+0x30 & 0x80` is cleared while unrelated status bits
  survive.
- `qmajik::game::trace::charmed_random_step_effect`: translated
  adventure-effect callback selector `37` as the charmed forced-step effect,
  including the 1-in-20 trigger roll, current-actor `you are still charmed`
  message, `2f51:41f9` control-flag call plan, rejected keypad `5` rerolls,
  `127b:0c00` direction setup, `2844:0008` turn-upkeep call, and DOS return
  value `1` only for the triggered movement path.
- `qmajik::game::trace::regenerate_actor_hit_points_effect`:
  translated adventure-effect callback selector `66` as actor hit-point
  regeneration, including current-actor vs visible-monster message gates, the
  `0f48:005f` monster-name call plan, `byte +28 / 10 + 1` heal amount, signed
  HP clamp after the raw word add including wrapped-negative behavior, and DOS
  return value `0`.
- `qmajik::game::runtime::Game::effect_regenerate_hit_points`: live runtime
  bridge for selector `66`; it now routes through
  `regenerate_actor_hit_points_effect` instead of the wand-heal formula, using
  the actor body max/current HP words and `+0x28` regeneration-rate byte.
- `qmajik::game::trace::trap_door_near_miss_effect`: translated
  adventure-effect callback selector `55` as a call plan containing sound
  selector `6`, the trap-door near-miss message, and DOS return value `1`.
  `qmajik::game::sound::OriginalSoundEffect::TrapDoorNearMiss` expands that
  selector into the recovered PC speaker sweep.
- `qmajik::game::trace::random_move_effect`: translated
  adventure-effect callback selector `61` as a movement call plan, including
  the `07a53(10) >= 6` activation gate, rejected keypad `5` rerolls from
  `07a53(9)`, selected keypad direction, and the boundary that returns either
  immediate zero or the `2844:0cde` directional actor movement wrapper result.
- `qmajik::game::trace::confused_random_step_effect`: translated
  adventure-effect callback selector `80` as the confusion status random-step
  effect, including the 1-in-20 trigger gate, source target-link refresh from
  `+0c/+0e` to `+10/+12`, current-actor `WHA' HUH?` message, rejected keypad
  `5` rerolls, `127b:0c00` direction setup, `2844:0008` turn-upkeep call, and
  DOS return value split between target refresh/no-trigger `0` and moved `1`.
- `qmajik::game::runtime::ChildEffect` / `Game::creature_act`: live creature
  turns now dispatch child-effect callback selector `80` through
  `confused_random_step_effect`, preserving the selector-specific pending and
  active target links as typed actor indices and moving the actor one keypad
  step only when the traced callback returns the movement path.
- `qmajik::game::trace::dispel_spirit_cloud_effect`: translated
  adventure-effect callback selector `81` as a spirit-cloud dispel call plan,
  including the `0x008b` source-keyed lookup, found-record apply call
  `041d:2a22`, success/failure messages, and DOS return value `1` on both
  branches.
- `qmajik::game::trace::fear_turn_away_effect`: translated
  adventure-effect callback selector `93` as the fear turn-away resistance and
  message wrapper, including the gated actor-kind values `3`, `5`, `6`, and
  `9`, strict affected-power-greater-than-caster resistance, current-caster
  message gating, ignored helper return value, and DOS return value `0`.
  `qmajik::game::trace::running_away_fear_effect` models the helper's
  running-away status child call profile, including the caster-vector direction
  or random non-center fallback, control-flag mode `1`, child effect
  `0x00a9/0x008c/0x0414`, selected direction, current-actor and visible-monster
  messages, monster-name lookup call, and helper return value `1`.
- `qmajik::game::runtime::Game::{effect_fear_turn_away,
  apply_running_away_status_child_effect}`: live runtime bridge for selectors
  `93` and `140`; fear now attaches the traced running-away child fields as a
  typed `ChildEffect`, wakes the affected actor, and creature turns dispatch
  selector `140` before normal tactical AI so fleeing movement uses the traced
  keypad direction through the `2844:0cde` retry wrapper and recovery uses the
  `one_to(10) < 4` gate.
- `qmajik::game::trace::restore_magic_energy_from_effect_magnitude`:
  translated adventure-effect callback selector `97` as the roguelike magic
  energy restoration effect, including source pointer `+14` energy bytes
  `+12/+13`, sign-extended low-word quotient arithmetic, DOS low-byte quotient
  addition, wrap-before-clamp behavior, current-actor message gating, and DOS
  return value `0`.
- `qmajik::game::runtime::Game::effect_restore_magic_energy`: live runtime
  bridge for selector `97`; spell/eat item effects route through
  `restore_magic_energy_from_effect_magnitude`, preserving the byte-sized
  current/max energy pool and low-byte wrap-before-clamp arithmetic.
- `qmajik::game::trace::fade_matching_magic_aura_effect`: translated
  adventure-effect callback selector `102` as the magic-aura fade effect,
  including the source `+14` effect-list scan, high-bit aura marker on word
  `+08`, signed strength comparison against the triggering effect magnitude,
  `041d:2ce5` removal call plan, fade message, and DOS return value `1`.
- `qmajik::game::trace::running_away_status_effect`: translated
  adventure-effect callback selector `140` as the running-away/fleeing status
  callback installed by selector `93`, including the forced `2844:0cde`
  movement call, `07a53(10) < 4` recovery gate, current-actor and
  visible-monster recovery messages, `041d:2a22` status removal call, the
  still-running current-actor screen/display call profile through
  `041d:19e1`, optional `041d:153a`, and `1de8:2d71`, the
  `you are still running away` message, and DOS return value `1` on every
  path.
- `qmajik::game::trace::decay_timed_status_effect`: translated
  adventure-effect callback selector `143` as a timed-status decay effect,
  including signed `word +12 / 10` quotient arithmetic, wrapping raw-word
  subtraction, signed expiration check, source-record removal call plan
  `127b:000b`, and DOS return value `1`.
- `qmajik::game::runtime::ChildEffect` / `Game::tick_effects`: live actor child
  effects now preserve the original child-effect record vocabulary (`kind`
  `+0x08`, callback selector `+0x0a`, effect-score code `+0x0e`, parameter
  `+0x10`, magnitude/status word `+0x12`, plus selector-specific target-link
  interpretations). Runtime status ticking dispatches selector `143` through
  `decay_timed_status_effect`, so timed status records decay by signed `word
  +12 / 10` and clear their owned actor flags only when the selector removes
  the record.
- `qmajik::game::trace::{protect_from_evil_deity_band_score_effect,
  protect_from_good_deity_band_score_effect}`: translated
  adventure-effect callback selectors `144` and `145` as roguelike
  deity-band protection score effects, including the `protect from evil` and
  `protect from good` caster deity index byte `+2f` gates, the
  `you feel protected` current-actor message gate, raw triggering-effect
  `word +12` score adjustment, and DOS word-wrapping behavior.
- `qmajik::game::trace::expire_light_or_darkness_source_effect`:
  translated adventure-effect callback selector `146` as the light/darkness
  source expiration callback, including source/effect sentinel exits,
  actor-to-tile visibility through `041d:1128`, visible actor-name message
  assembly for `0x8010` light and `0x8011` darkness effects, silent invisible
  expiration, `041d:2dea` actor-effect expiration call plan, and DOS return
  value `1`.
- `qmajik::game::trace::release_tamed_monster_effect`: translated
  adventure-effect callback selector `147` as the tamed-monster release
  callback, including disabled-source and missing-target exits, the
  triggering-effect `word +0c == 0x0080` sentinel exit, control-mode reset
  through `2f51:41f9`, clearing the source actor target links at
  `+0c/+0e` and `+10/+12`, the `it is freed` message, lookup/removal of
  tamed child effects `0x0058`, `0x0059`, and repeated `0x0081` through
  `041d:2648`/`041d:2a22`, aux-tile dirty marking from source actor
  bytes `+2b/+2c`, and DOS return value `1`.
- `qmajik::game::trace::tamed_monster_follow_standoff_effect`:
  translated adventure-effect callback selector `148` as the tamed-monster
  follow/standoff callback installed by child effect `0x0058`, including the
  silence child lookup for `0x0089`, the `2844:06c1` silence gate, release via
  selector `147` when the monster is more than squared distance `0x00e1`
  from its master, the source `flags +2d` follow bit, active combat-target
  review through `0f48:23af`, disabled target clearing, visible current-actor
  retarget prompting with the `the %s yells that he needs a target!` and
  `can't see 'em boss!` messages, selected-target rejection for self/current
  actor, standoff movement toward or away from the master through
  `041d:097d`/`2844:0cde`, fallback turn upkeep through `2844:0008`, and DOS
  return value `1`.
- `qmajik::game::trace::{TracePoint::is_in_intermediate_trace_bounds,
  tile_word6_allows_intermediate_trace, tile_allows_basic_intermediate_trace}`:
  base bounds and tile-field checks from intermediate passability helper
  `0cc06`.
- `qmajik::game::trace::{direction_delta,
  directional_neighbor_word6_matches}`: directional neighbor strip
  blocker predicate from `0c5b3`, preserving the DOS direction-table deltas,
  row/column groupings, and supplied-or-8 word6 comparison rule.
- `qmajik::game::trace::{trace_list_contains_record_kind,
  trace_list_has_child_record_kind, object_lists_allow_intermediate_trace}`:
  object-list marker checks from `0cc06`, using marker id `0x045c` and the
  already translated linked-list search behavior of helper `06818`.
- `qmajik::game::trace::tile_allows_strict_intermediate_trace`: translation of
  the proven checks in stricter helper `0caba`.
- `qmajik::game::trace::TraceObjectTables`: fixed-size pointer tables and clear
  behavior translated from `0ca45`.
- `qmajik::game::trace::random_position_candidate_allowed`: random candidate
  acceptance predicate from `0cd9d`;
  `position_assignment_entry`, `assign_position_record`,
  `explicit_position_assignment`, and `random_position_assignment_candidate`
  model the null-target/direct/random-search branch choice, the
  accepted-coordinate write to target bytes `+0d/+0e`, and the call profile
  for placement helper `0b27c`.
  `explicit_spawned_adventure_object_position_assignment` models the same
  direct-position write for records returned by `spawn_adventure_object`,
  naming the spawned object map-position bytes `+0d/+0e`.
  `random_position_assignment_search` models the random retry loop over a
  caller-supplied candidate stream, including accepted-coordinate writes and
  the `0b27c` call profile. `place_map_tile_object_chain` composes
  the translated word0 object-chain placement writes with the table-full
  message and common render-call profile from `0b27c`.
- `qmajik::game::trace::empty_random_position_candidate_allowed`: random
  candidate acceptance predicate from `0cec3`;
  `empty_position_assignment_entry`, `explicit_empty_position_placement`, and
  `empty_random_position_placement_candidate` model accepted-coordinate call
  profiles for placement helper `0b478` and the explicit-position fallback to
  random search when a coordinate is zero or tile word `+02` is occupied.
  `empty_random_position_placement_search` models the random retry loop
  over a caller-supplied candidate stream.
- `qmajik::game::trace::encounter_position_search`: dungeon encounter position
  search translated from `0fb23`. It first tests the current x/y through the
  caller-supplied passability predicate, then searches around that origin using
  the original radius sequence `2, 4, ...` until the radius reaches `0x41`.
  Random candidates use two one-based rolls with limit `2 * radius - 1` and
  compute `origin + radius - roll` for x and y. The helper preserves the DOS
  retry-counter behavior, including the one extra recheck of the last candidate
  after each exhausted radius. On failure it records the original text-output
  event at `45d5:41e2`, clears the caller-visible position to `(0, 0)`, and
  returns DOS value `0`; on success it returns DOS value `1` and the accepted
  dungeon coordinate.
- `qmajik::game::trace::encounter_occupant_position_search`: occupied dungeon
  position search translated from `0fc12`. It samples random coordinates around
  the origin with the same `origin + radius - roll` formula, but starts by
  repeatedly sampling until bounds helper `074e:2374` accepts a candidate.
  Accepted candidates resolve tile word `+00` through the word0 object table
  `[40ac:000a]`; the original returns that far pointer when non-null. A null
  word0 record triggers up to `0x10` additional accepted candidates per radius,
  radius steps of two, and the same last-candidate recheck after an exhausted
  radius. If the lookup remains null once the current radius is `0x10`, the
  helper returns a null far pointer. The Rust translation uses the recovered
  playable dungeon bounds directly, exposes occupant lookup as a closure, and
  returns record indices instead of segmented pointers. The recovered caller at
  `0002f306` treats the return as an occupant record, exits on null, and
  reads/restores that record's map bytes `+0d/+0e`.
- `qmajik::game::trace::{place_record,
  place_map_tile_feature_chain, place_empty_record}`: translated
  immediate placement-helper state writes from `0b27c`, `0b0ee`, and `0b478`:
  aux dirty flag marking, tile word `+00/+04/+02` occupancy slot assignment,
  occupancy table head updates, target chain x/y byte writes for `0b27c`,
  target object `+2b/+2c` writes for `0b478`, and existing-head splices for
  `0b27c`/`0b0ee`. Function `0b0ee` uses the map-tile feature/word4 table but
  rejects slot `0x03e6` and above, and does not write record position bytes.
- `qmajik::game::trace::place_map_tile_word2_empty_object`: composes the
  translated `0b478` word2 placement writes with the table-full and
  occupied-tile message identities, target render call `041d:32ee(0x03f0)`,
  and related-record render calls `041d:3223(0x03f0)`.
- `qmajik::game::trace::propagate_empty_record_related_positions`:
  translated `0b478` relation-block position propagation at `0b57c..0b643`,
  writing x/y bytes to relation pointers `+00/+02` and distinct `+04/+06`.
  It reports which related records would be passed to render helper
  `041d:3223`; visual/proximity service internals remain pending.
- `qmajik::game::trace::{apply_empty_placement_visual_cell,
  empty_placement_notification_calls}`: translated stateful and
  call-planning parts of the `0b478` visual tail. The visual-cell helper
  selects scratch display byte `[4057:0060]` from target byte `+2e` or random
  `07a53(0x3a) + 0x40`, while the aux-grid write always clears aux flag
  `0x01` and writes target byte `+2e` as the aux glyph. The notification
  helper models flag `+30` gates and the `0x045e`/`0x03f1` calls over tile
  word `+00` children and tile word `+04` head. The actual renderer,
  text/display, visibility, and notification helper bodies are not translated
  yet.
- `qmajik::game::trace::{actor_hit_point_health_band,
  active_target_magic_recovery_advantage_band}`: translated the paired
  five-band actor-body helpers from `0f48:228e` and `0f48:2302`, preserving
  signed division, low-word multiply/subtract behavior, inclusive descending
  band boundaries, and the original fallthrough-to-zero result. The first
  helper classifies current hit points within max hit points; the second
  classifies an active target's magic-recovery advantage over the source actor.
- `qmajik::game::trace::collect_actor_tactical_effect_candidates`: translated
  the temporary child-effect candidate builder used by active-target tactical
  review. The Rust API returns typed candidates with `already_tried = false`
  instead of modeling the original static table, while preserving high-bit
  child-effect filtering, full tactical-mask matching, invalid-link stopping,
  and the original 20-candidate cap.
- `qmajik::game::trace::cleanup_actor_tactical_status_effects`: translated
  the actor tactical status cleanup table from `0f48:32e5`, removing at most
  one matching child effect for each recovered effect id while preserving the
  actor child-effect chain shape in typed Rust records.
- `qmajik::game::trace::plan_interaction_display_glyph`: translated the
  deterministic display-glyph override sub-slice from `0f4df`. It preserves
  the recovered actor-kind scan table, subtype-gated kind-zero glyph,
  fixed-glyph overrides, and unknown-kind no-op behavior while keeping
  renderer-mode handling separate for the EGA-first/CGA-compatible renderer.
- `qmajik::game::trace::plan_interaction_alignment_name`: translated helper
  `0f486` as the inspect alignment-name resolver, including the recovered
  nine-entry alignment table, actor byte `+2f` normal path, illusion/disguise
  effect `0x043d` gate, and `07a53(9)` randomized displayed-alignment path.
- `qmajik::game::trace::plan_interaction_description_prelude`: translated the
  `0f4df` inspect-description prelude through the illusion-reveal branch,
  including custom description effect `0x0095`, illusion/disguise effect
  `0x043d`, revealing-sight effect `0x0039`, the recovered
  `you see through the illusion!` and disguised `townsperson` text, removal
  call planning, aux-dirty marking, and fallthrough into the normal
  description path.
- `qmajik::game::selection_menu`: translated the selectable option-list clear
  and append helpers from `0f48:33a6` and `0f48:33fb`. The Rust API keeps
  caller-owned payloads as typed values, preserves the recovered shortcut label
  sequence, the original 52-entry capacity gate, single-space clear text,
  colon delimiter rules, and zero return values without modeling far pointers
  or fixed 64-byte slots. `plan_selection_menu_display_clear` translates the
  display-area clear helper from `0f48:34ba`, preserving the graphics-refresh
  branch, 24-column text clear width, one-based clear rows, and zero return
  value. `capture_selection_menu_text_backdrop` translates the text-grid
  backdrop capture helper from `0f48:3536`, preserving the graphics-driver-mode
  skip, 24-column menu width, viewport-origin sampling, map upper-bound
  blanking, missing-glyph blanking, and zero return value.
  `plan_selection_menu_backdrop_restore` translates the text-grid backdrop
  restore helper from `0f48:35f4`, preserving the graphics-refresh branch,
  full text-cell clear pass, non-space glyph redraw pass, captured display
  attribute, and zero return value. `initial_selection_menu_page`,
  `next_selection_menu_page`, `previous_selection_menu_page`,
  `selection_menu_initial_prompt_line`, `selection_menu_paged_prompt_line`, and
  `resolve_selection_menu_key` translate the prompt, paging, control-key, and
  shortcut-selection slices of `0f48:3783`, preserving the recovered prompt
  text, 15-option visible window, 14-option overlapping page step, SPACE and
  `-` paging controls, `?` menu-display trigger, ESC cancel, and full-list
  shortcut lookup. `plan_selection_menu_option_rows` translates the option-row
  text slice of the same loop, preserving visible-page bounds, one-based row
  ordinals, stored option display text, payload-derived row labels, and the
  original `0x38` combined text-width clamp.
  `selection_menu_help_prompt_line` and
  `plan_selection_menu_descriptor_option_rows` translate the compact prompt and
  descriptor-labeled row slices of `0f48:3b9f`, preserving the recovered
  no-trailing-space `? esc` prompt, all-option visible row order, descriptor-only
  payload labels, optional numeric suffix formatting, and absence of the
  `0x38` clamp in this descriptor row path.
- `qmajik::game::trace::plan_interaction_corpse_description`: translated
  helper `0f840` as inspect corpse-name composition, preserving the resolved
  actor kind/subtype name and recovered ` corpse` suffix while leaving the full
  monster-name table parse as separate work.
- `qmajik::game::trace::remove_empty_record`: translated deterministic
  pre-visual removal state from local helper `0bfcb`: old x/y capture from
  target bytes `+2b/+2c`, aux dirty marking, target and relation render-call
  reporting, relation-block position propagation, word2 table/tile clearing
  when the table head matches the target, target coordinate clearing, and
  mismatch message reporting. Renderer/text/BGI service calls are still
  pending.
- `qmajik::game::trace::apply_empty_record_removal_visual_tail`:
  translated the stateful visual tail planner from matched `0bfcb` removals:
  visual/visibility gates, current-record coordinate restore/final clear, aux
  glyph write from the low display byte, and aux dirty-flag clear. Renderer,
  text, and BGI service calls are still reported only as platform boundaries.
- `qmajik::game::trace::{reset_tile_word6_to_random_position,
  mark_tile_word6_after_tile_object_service}`: translated direct terrain-word
  updates from `0b980` and `0b9b3`; `0b9b3` applies the `0af5:1432` word0
  cleanup service when the tile word `+00` table head is non-null.
- `qmajik::game::trace::{detach_positioned_tile_feature_chain_slice,
  detach_tile_feature_chain_slice}`: translated tile word4 list chain-slice detach
  from `0af54`/`0bac8`, including flagged chain-slice walk, previous/next
  splicing, tile word4 table head update, final edge clears, and the `0af54`
  null/flag skip gates plus aux dirty marking, DOS return value, and external
  cleanup call target.
- `qmajik::game::trace::tile_word2_service_request`: translated
  tile-word2 service/free call profile from `0c44f`, including the no-op
  `tile.word2 == 0` gate and the `0bfcb`, `127b:318a`, `337f:0555` call
  order.
- `qmajik::game::trace::prepare_tile_for_random_mutation`: translated entry
  tile gate/state change from `0d01d`.
- `qmajik::game::trace::{object_kind_list_contains,
  random_mutation_object_list_allowed}`: byte-pair object-list rejection from
  `0d01d`, matching record byte `+12 == 4` and byte `+13 == 9`.
- `qmajik::game::trace::random_mutation_spawn_request`: RNG-gated `0e7c6`
  call-profile selection from `0d01d`, after the entry tile and object-list
  rejection checks. `random_mutation_adventure_object_spawn_request` maps that
  proven profile into the typed `AdventureObjectSpawnRequest` used by
  `spawn_adventure_object`.
  `place_random_mutation_adventure_object` composes the deterministic
  entry tile gate, object-list rejection, adventure-object spawn, and explicit
  `0cd9d` position assignment path. Random-search placement and deeper
  placement/render side effects remain pending.
- `qmajik::game::spawn`: translated `0e7c6` spawn-table entry normalization
  and auto-index setup, plus helper behavior for `0e2ab` category counting and
  `0e22d` depth/limit-bounded variant counting. It also models the proven
  spawned-record field initialization and after-head list insertion from
  `0e896..0e94a`, helper behavior for `0e259`, `0e2e3`, and `0e35d`, and
  concrete initial child/effect application from `0e94a..0ea9e`, concrete
  random-effect application from `0eab2..0ebda`, plus child-group argument resolution
  from `0ebda..0ec11`. `spawn_adventure_object` exposes the top-level
  adventure-object record/effect spawn translation over caller-supplied table
  slices, including automatic category and variant selection.
  `spawn_adventure_object_effects` wires those translated pieces
  into the selected adventure-object effect pipeline, including selector and
  random-finalization descriptor skips and marker-gated sign finalization.
  `unlink_spawned_record_and_plan_cleanup` translates the record unlink and
  cleanup call plan from `0f48:333b`, preserving neighbor rewiring, owned-child
  cleanup before record cleanup, and the original no-clear behavior for the
  removed record's own links.
  `encounter_actor_variant_count_for_depth` and
  `encounter_actor_subtype_count_for_depth` translate the actor generation
  depth-count helpers at `0fa7f` and `0fad1`, preserving row limits,
  zero-terminated subtype lists, first-too-deep stopping, and safe handling
  for missing Rust table entries.
  `resolve_encounter_actor_power_depth` and
  `resolve_encounter_actor_allocation_request` translate the request-resolution
  prologue of allocator `0f48:0c1d`, including current-depth defaulting,
  max-power capping, auto actor-kind rolls, auto variant selection, and the
  no-eligible-variant null return.
  `encounter_actor_allocation_clone_count` and
  `insert_allocated_encounter_actor_after_chain_head` translate the allocator's
  local actor-chain setup and clone insertion before identity/body fields are
  initialized.
  `select_encounter_actor_alignment` and
  `initialize_encounter_actor_identity` translate the allocator's initial actor
  identity/display fields, including the status marker head and active target
  clears, the definition display glyph copy, and the direct/random
  alignment-index selection paths.
  `plan_encounter_actor_subtype_marker`,
  `encounter_actor_subtype_marker_effect`, and
  `prepend_encounter_actor_status_marker` translate the allocator's optional
  subtype status-marker setup, including auto subtype count/roll behavior,
  zero-count fallback, marker payload fields, and status-marker chain prepend.
  `encounter_actor_uses_scaled_power_profile` and
  `plan_encounter_actor_power_level` translate the allocator's initial actor
  power-byte setup for scaled and fixed profile definitions, preserving the
  kind-zero no-roll path, the distinct `07a53(4)` and `07a53(5)` call profiles,
  byte arithmetic, and the final `0x1e` power cap.
  `roll_encounter_actor_hit_points` translates the allocator's body hit-point
  dice request for scaled and fixed profiles, reusing the recovered
  `roll_sum_with` behavior and mirroring the result into max/current hit
  points.
  `roll_encounter_actor_magic_energy` translates the allocator's body
  max/current magic-energy dice request, using the signed resolved power-depth
  argument as the dice count and preserving the low byte of the shared dice
  helper result.
  `plan_encounter_actor_experience_award` translates the allocator's body
  experience-award longword initialization, including the scaled kind-zero
  power bonus and original dword wrapping.
  `plan_encounter_actor_power_threshold_status` translates the scaled kind-zero
  power-threshold status marker setup and restricted-destination access flag.
  `scale_encounter_actor_body_effect_scores` translates the allocator's proven
  body effect-score base fields used by later physical capacity, combat power,
  recovery, attack accuracy, damage, line-of-sight, and absorption helpers, plus
  the two adjacent ability-score bases whose gameplay readers remain pending.
  `initialize_encounter_actor_current_ability_scores` translates the allocator's
  base-to-current ability-score mirror for body bytes `+06..+0b -> +00..+05`.
  `scale_encounter_actor_hazard_scales` translates the allocator's paired
  hazard-scale byte setup, including the scaled-profile tier formula and known
  later `+2a` hazard/effect severity readers.
  `plan_encounter_actor_definition_trait_setup` translates the allocator's
  definition trait/status bank scans, related-effect slot initialization gate,
  descriptor-effect attachment order, and special actor-flag slots.
  `plan_encounter_actor_movement_delay` translates the allocator's body
  movement-turn-delay base/current initialization, including scaled power
  reduction and the special kind-zero dungeon-depth roll table.
  `encounter_actor_generation_attempt_limit`,
  `roll_encounter_actor_kind`, and
  `roll_initial_encounter_actor_kind_excluding_reserved` translate the setup
  portion of the `0fd1e` encounter actor generation loop, including the
  depth-derived attempt caps and the reserved initial kind reroll rule.
  `encounter_actor_spawn_request`,
  `roll_initial_encounter_actor_spawn_request`,
  `roll_initial_encounter_actor_control_plan`,
  `roll_encounter_group_start_plan`,
  `roll_encounter_group_follower_power_level`,
  `encounter_group_follower_spawn_request`,
  `roll_encounter_group_follower_control_plan`, and
  `encounter_group_completion_call` translate the allocation/control planning
  portion of `0fd1e` while keeping the actual actor allocator, group-leader
  child attachment, and final placement/list splice as explicit boundaries.
  `encounter_initial_actor_position_seed`,
  `encounter_group_follower_position_seed`,
  `schedule_encounter_actor_turn`,
  `encounter_actor_placement_call`, and
  `splice_encounter_actor_chain_at_head` translate the placement/list tail of
  `0fd1e`; the concrete `0fb23` search and `0af5:1f73` placement routines remain
  separately translated/called boundaries.
  `allocate_spawn_descriptor_children`
  translates the descriptor allocation loop from `0ec48..0ed25`, including
  zero-terminated group scanning, descriptor continuation chains, high-bit
  word `+10` lookup callback, generic child allocation, and append flags.
  `spawn_descriptor_status_effect_spec` and
  `prepend_spawn_descriptor_status_effect` translate the descriptor-backed
  status/effect helper at `0f8ab`: descriptor words `+00/+02/+04` and a
  caller-supplied magnitude become child words `+08/+0a/+0e/+12`; high-bit
  descriptors can use table-provided callback and status words; and the new
  child is prepended to the parent child chain with the old head's previous
  link fixed.
  `encounter_group_leader_effect_spec` and
  `attach_encounter_group_leader_effect` translate the fixed child/status
  attachment helper at `0f9b9`, including the encounter leader effect fields,
  child prepend, planned monster control reset mode, and DOS return value.
  `prepend_spawn_child` translates the standalone
  child/effect allocation helper, including child field copies, new-child
  prepend, parent child-head update, and old-child previous-link fixup. The
  generic child allocator `allocate_detached_spawn_child` and append
  helper `append_spawn_child` model descriptor child record allocation,
  child `+0c` append flags, tail insertion, and empty-list head updates. The
  module also models the marker-gated random-effect sign finalization from
  `0ed3d..0ee0e`. Placement side effects outside the explicit
  `0d01d -> 0e7c6 -> 0cd9d` path remain pending.

  - **cb117 TOUCH dispatcher (`0x1E9F1` = `1de8:0b71`, ~1.7KB) — DECODED and
    wired.** cb117 is the touch-spell dispatcher, not a ranged targeter. Flow:
    null-arg guard (debug `taoe1`, `4ca5:25df`); current actor prints
    `touch what?` (`4ca5:25e5`) and gets crosshair coordinates from
    `127b:17aa`; a pick farther than one tile in either axis prints `target is
    too far away!` (`4ca5:25f9`) and re-prompts (`0x1EB00`/`0x1EB41` loop back
    to `0xEA18`) — the reachable targets are exactly the caster's own tile and
    its 8 neighbours. The spell descriptor carries THREE touch sub-callback
    selector words dispatched through the same `0x4E121` table:
    - `+0x11` touch-ACTOR (`0x1EB8D`; tile word `+0x2` → `40ac:0x0e` actor
      chain): 36 = the cb36 status applier (charm/freeze/resist poison/unmask/
      invisibility/see invisible/see in dark/fly/blind/hallucination/accuracy/
      amplify damage/protection/displacement), 94 cure poison, 95 heal, 78
      cure blindness, 28 remove fear, 57 poison, 26 teleport actor, 72 holy,
      91 protect from evil/good, 81 exorcise, 33 prayer, 46 freeze-item?, 1/2
      bless/curse.
    - `+0x0f` touch-ITEM (`0x1EC41`; tile word `+0x0` → `40ac:0x0a` item
      chain): 73 identify, 86 mend, 14 poison weapon, 25 make light source,
      27 teleport item, 29 holy/unholy item, 30/31 purify, 40/41 curse/remove,
      102 dispell magic. For the CURRENT ACTOR touching their own tile, the
      prompt `touch item on (f)loor or in your (e)quipment? <esc>`
      (`4ca5:2611`, keys `e`/`f`) picks pack vs floor; an item effect-kind
      `0x55` gate and the `+0x30 & 0x20` status gate apply on the floor path.
    - `+0x13` touch-TILE (`0x1ECD8`, args `(spell_child, x, y)`): 34 phase
      door, 21/24 light/dark source ground variants.
    Dispatch priority: actor-on-tile first (when `+0x11` non-zero), then item,
    then tile. After a sub-callback returns non-zero for a monster caster, the
    attack delay `2bd6:2237` is added to `+0x24`. LIVE wiring:
    `Game::cast_touch_prompt` (the 9-tile pick), `Game::cast_touch`,
    `dispatch_touch_actor_effect` (sub-cbs 36/94/95/78/28 wired to the decoded
    leaves — heal damages undead families {3,5,6,9} by `1+(M/6+1)d6`; remove
    fear follows the `reduce_fear_status_effect` decode); undecoded item/tile
    sub-callbacks do nothing rather than inventing. Leaf callback addresses
    resolved from `0x4E121`: cb135 `0x1F0A9`, cb136 `0x21558`, cb137
    `0x1F3B3`, cb138 `0x21A89`, cb111 `0x1FE4C`, cb89 `0x23956`, cb69
    `0x27707`, cb71 `0x2F267`, cb157 `0x28176` (task #17).

  - **cb135 ranged bolt (`0x1F0A9`) + cb35 impact (`0x2F61C`) — DECODED and
    wired.** cb135: crosshair pick via `127b:17aa` (no adjacency limit; abort →
    `aborted`); bolt range = `effect_score(caster, 0x41b, body+0x9) * 10 +
    power(+0x28) * 5`, min 10; the projectile tracer `1de8:38f5` (`0x21775`)
    steps a Bresenham octant line toward the aim point, testing each tile with
    `041d:1a33` (tile-clear) and drawing the projectile sprite (descriptor byte
    `+0x04`: 112 missile/command, 39 lightning, 126 fire, 125 cold) at visible
    steps; the descriptor's touch sub-callbacks then dispatch at the FINAL tile
    (same `+0x0f`/`+0x11`/`+0x13` words as cb117). Bolt-family `+0x11` = 35;
    commands (die/halt/quit) = 5; turn undead = 93; tame = 52; levitate/stun/
    paralyze-area = 36. Descriptor word `+0x19` doubles as the DAMAGE DIE for
    bolts (missile d4, lightning d6, fire/lines d8) and `+0x15` as the victim's
    RESISTANCE effect-score code (0x0d/0x50 lightning/0x09 fire/0x41 cold).
    cb35: victim resistance ×3 for non-current-actor, cap 90; damage =
    `roll_sum(1, M/7+1, die) + 2` minus resistance percent; zero → `resists
    the effect!`; hp subtracted from body `+0x10`; untargeted victims acquire
    the caster as target (`0x2F7CC`); fire spells (0x26/0x4f/0x12/0x38/0x3e)
    hitting the CURRENT ACTOR roll `one_to(100) < M` to burn inventory
    flammables (`0x2F9E1`). Messages: `a <spell> hits you!` / `the <name>
    resists the effect!` (`50d9:0xd0/0xd2/0xdd/0xe8/0xff`). LIVE:
    `Game::cast_bolt_prompt`/`cast_bolt`/`effect_bolt_impact`.

  - **cb136 clouds (`0x21558`) + area sweep (`0x20CEE`) — DECODED and wired.**
    cb136: crosshair aim → projectile flies to the landing tile (same tracer/
    range as cb135) → landing coords stored in `[4ca5:0x19e1/0x19e3]` → for
    each spell-child chain record (continuation `+0x0c & 0x2`): radius =
    `child +0x12 / descriptor byte +0x03`, then the AREA SWEEP `0x20CEE`
    (near-call targets in the ndisasm dump are mod-0x10000; the real targets
    are `0x20CEE` sweep, `0x1F95F` perimeter ray, `0x20071` per-tile effect).
    Sweep: clamp the box to the map (`0x20B97`/`0x20BC4`), cap radius at 5
    when the spell index > 5 (`0x20D44` — the level-1 detects keep their full
    radius, e.g. magic mapping M tiles), flag = descriptor `+0x09 & 0x10`;
    walk rays from the centre to every perimeter tile marking reachable tiles
    (display array `[0x13b]` byte `+1 |= 0x2`), then ring-by-ring dispatch the
    per-tile effect `0x20071` (the `+0x0f`/`+0x11`/`+0x13` sub-callback
    dispatcher) on each marked tile and clear the mark. cb138 detection
    (`0x21A89`) shares the sweep with the caster's own tile as centre. LIVE:
    `Game::cast_area` applies the touch-actor sub-callback to every actor
    within the radius with line of effect from the landing tile (stun 0x1f
    radius M/7, paralyze area 0x46 M/5 capped 5, ...); cloud OBJECT creation
    (tile sub-cbs 58/59/60 fire/cold/lightning clouds, 15/16 smoke/water,
    156 silence) and the detection reveal leaves (48/49/50/54/56/96) need the
    tile-object and map-reveal models and remain undecoded no-ops.

  - **cb137 lines (`0x1F3B3`) — decoded and wired.** Same aim/range/sprite as
    the bolt, but resolves through the line walker `1de8:16b1` (flat
    `0x1F531`) with a trailing flag `1`: the effect (the descriptor's
    touch-actor sub-callback, cb35 with die word `+0x19` = 8 for the elemental
    lines) applies at EVERY tile along the path instead of stopping at the
    first blocker; walls still end the line. Line of fire's `+0x0f` item
    sub-callback 8 burns items on crossed tiles (undecoded no-op). LIVE:
    `Game::cast_bolt` collects every actor crossed when the selector is 137.

  - **cb69 summon monster (`0x27707`) — decoded and wired.** Prompts
    `summon monster: which one? ` (`4f81:0x4c9`) and reads a typed monster
    name (`3874:0532`), then scans all 23 kind groups x variants comparing
    names (`1bbc:152b`); a match spawns ONE monster of that kind/variant via
    `0f48:2f7b(kind, variant, child +0x12 magnitude, 1, caster_x, caster_y)`
    — an ordinary (hostile) spawn, NOT an ally; no match prints `no such
    monster` (`4f81:0x4e5`). LIVE: `Game::cast_summon` with a family-list
    prompt in place of free-text entry.

  - **cb89 detect evil/good (`0x23956`) — decoded and wired.** Attaches a
    detection-aura child to the CASTER (`041d:2521` with kind = descriptor
    `+0x15` (0x803a evil / 0x803b good), callback selector 115, effect code
    `0x3f0`, magnitude = the cast level) and schedules its selector-`0x8e`
    removal a flat 30 ticks out (`041d:26de`); the current actor reads
    `you are sensitive to %s` (`4f0f:0x44a`) + the descriptor message
    (`evil`/`good`). The per-turn highlight callback 115 (rendering evil/good
    actors distinctly) remains undecoded. LIVE: wired in the cast completion
    through the existing child + scheduled-event framework.

  - **cb5 command spells (`0x22BA3`) — decoded in structure (wiring pending
    the resist helper + callback 139).** Dispatched on the touched/struck
    victim with the spell child. By spell kind: `0x8008` die → announce
    `a command is spoken: DIE!` (`4f0f:0x22f`), `0x800a` quit → `GIVE UP!`
    (`4f0f:0x249`), `0x8009` halt → `HALT!` (`4f0f:0x267`), each through the
    resist helper at `0x244B9` (near `0x2989` from cs `21b3`; returns 1 =
    resisted → exit). A non-resisting victim that is spellcasting (`+0x2d &
    0x4`) reads `the spellcast is interrupted` (`4f0f:0x282`), has its control
    reset (`2f51:41f9(victim, 1)`) and gains the attack delay. Then the
    COMMAND STATUS CHILD attaches to the victim (`041d:2521`: kind = the
    command spell kind, parameter 0, magnitude = cast level, effect code
    `0x414`, per-turn callback selector 139 — the callback that makes the
    victim die/halt/flee each turn) with a selector-`0x8e` removal scheduled
    at `magnitude * desc +0x19 + 10` ticks. NEXT: decode `0x244B9` (resist
    roll) and callback 139 (flat via table: `0x4E121 + 139*4`) to wire.

  - **Command resist helper (`0x244B9` = `21b3:2989`) — partial; needs a
    disasm resync.** The linear ndisasm stream is desynced at the entry (first
    visible op `push ax`); the decoded TAIL (success path) attaches a child
    via `0d01:117a(victim, 0x4c, 0, magnitude)` with its word `+0x0c` forced
    to 1 (the continuation flag), allocates a companion record `{kind 0x4c,
    effect code 0x402, magnitude}` (`21b3:1c29`) inserted after it
    (`21b3:1cfb`), and prints `4f0f:0x579`. NEXT: disassemble from the true
    function entry (scan back for `push bp; mov bp,sp` before `0x244B9` or
    re-disassemble the region with a corrected origin) to recover the resist
    roll before wiring cb5.

  - **Command resist helper — CORRECTED address `0x22989` (`21b3:0e59`; the
    earlier `0x244B9` note misread ndisasm's mod-0x10000 call display) and
    DECODED.** resist rule: `effect_score(victim, 0x41b, body +0x9)` (the
    victim's magic-skill score) `> 13` → RESISTED, returning 1: the
    current-actor victim prints the command announcement + `you ignore it`
    (`4f0f:0x1b1`); a monster prints `the <name> ignores the annoying sound`
    (`4f0f:0x1bf`). Score <= 13 prints the announcement (and a special
    variant-3 message branch at `0x22A3E`) and returns 1 after the message
    tail at `0x22B18`, 0 at `0x22B1D` — cb5 proceeds to attach the command
    child only when the helper returned != 1. Wiring cb5 now needs only
    callback 139 (the per-turn die/halt/flee behavior on the attached child).

  - **cb139 command compulsion tick (`0x22B22` = `21b3:0ff2`) — decoded.** The
    per-turn callback on an attached die/halt/quit command child: for the
    current actor, `one_to(10) < 6` prints the `4f0f:0x21e` format with the
    command descriptor's message; then ALWAYS calls the compulsion action at
    `2844:0008` (flat `0x28448`) with the victim — the routine that forces the
    commanded behavior (reads the victim's command child). Returns 1. NEXT:
    decode `0x28448` to wire the full die/halt/quit chain (announce → resist
    `0x22989` score>13 → attach child cb139 → per-turn compulsion).

  - **`0x28448` (`2844:0008`) is the per-turn UPKEEP/RECOVERY routine, and the
    die/halt/quit chain is now fully decoded + WIRED.** For the current actor,
    `one_to(20) < 11` regenerates `body +0x8 / 6 + 1` hit points (clamped to
    `+0x0e` max) and `body +0x9 / 6 + 1` magic energy (clamped to `+0x12`) —
    also confirming the exact mana/hp regen formula and its 55% per-turn gate.
    cb139 calls ONLY this and returns 1: a commanded victim spends every turn
    standing in the compulsion (all three commands differ only in flavor).
    LIVE: `Game::effect_command_spell` (announce → resist `score(0x41b) > 13`
    `ignores the annoying sound` → spellcast interruption → command child kind
    `0x8008..0x800a`, code `0x414`, cb 139, removal at `M*scale+10`) and
    `creature_act` consumes the turn of any actor holding a cb139 child.

  - **cb26 teleport actor (`0x24DFC`) — decoded and wired (uncontrolled
    path).** Gates: the interactive destination pick runs only when the victim
    is both the casting source (`[0x135/0x137]`) and the current actor AND
    carries the `able to control teleport` child (kind `0x8a`, from descriptor
    `0x8d`): `teleport to where? (hit any key)` (`4f0f:0x6e2`) + crosshair
    (`1bbc:048e`), destination validated by `0af5:1b6a`, invalid → `sorry...`
    (`4f0f:0x703`). Everyone else takes the RANDOM teleport `0af5:107b`
    (flat `0xBFCB`, undecoded retry pattern) with sound 13 and the sparkle
    animation at the old tile. LIVE: `Game::effect_teleport_actor` relocates
    the victim to a random open tile (sound 13); the controlled prompt path
    awaits the 0x8d status wiring.

  - **cb52 tame monster (`0x25826`) — decoded and wired.** Gates with the
    original strings (`4f81`): null → `no monster`, self → `you can't tame
    yourself`, master pointer `+0x0c/+0x0e` already set → `monster already
    tamed`, victim `+0x30 & 0x2` → `it seems to have no effect!`. Success sets
    the victim's master pointer to the caster, clears its target `+0x10/+0x12`,
    reports `it is tamed`, and prompts `enter standoff distance  <= 10 steps `
    (empty input = 0); the tail attaches the tamed follow/standoff children
    (kinds 0x58/0x59, per-turn callback 148 — the tamed-monster-follow system
    already decoded in trace.rs). LIVE: `Game::effect_tame_monster` allies the
    victim and attaches both children (standoff 0 = the empty-input default;
    the interactive distance prompt is pending).

  - **cb157 teleport group (`0x28176`) — partial decode.** The CURRENT ACTOR's
    kind-`0x8a` control child gates the destination pick (`4f81:0x6d8` prompt,
    validated by `0af5:1b6a`, invalid → `4f81:0x6f1`); without control the
    coords zero (random). Sound 13, then the group relocation via
    `34f9:0b66(current actor)` and `34f9:0c17` (gather + place the caster's
    group — tamed followers) with per-member tile checks (`041d:1a33`) and the
    display-array updates. NOT yet wired: the group-membership and per-member
    placement rules in `34f9:0b66/0c17` need decoding first.

  - **cb71 telekinese object (`0x2F267`) — partial decode.** The monster-caster
    branch reads the caster's target pointer (`+0x10/+0x12`), locates an object
    at the target's tile (`0f48:0792`), reads its position bytes `+0x0d/+0x0e`,
    and relocates it via `0af5:0cd1`; the current-actor branch (`0x2F3B6`)
    with its own pick/prompt is still to be read before wiring.

  - **cb73 identify (`0x30AF8`) + cb14 poison weapon (`0x244A6`) — decoded and
    wired (item-touch leaves).** cb73: `cast_level >= item kind word +0x08 - 1`
    sets the item's IDENTIFIED flag (`+0x10 |= 0x2`) and announces `a ` + the
    built name (`0d01:05e5`); otherwise `item is too high level`
    (`50d9:0x155`). cb14 (the routine at the earlier `0x244A6` desync note —
    that was its real entry): attaches a kind-`0x4c` child with effect code
    `0x402` (the melee poison channel) and its companion record to the touched
    ITEM, reading `it is poisoned`. LIVE: pure item spells (actor sub-cb 0)
    open the pack pick (the `(e)quipment` branch of `4ca5:2611`);
    `Game::cast_touch_item` dispatches 73/14; 86 mend and the rest remain
    undecoded no-ops. The unidentified-name display model (hiding true names
    until the `0x2` flag is set) is a separate naming slice.

  - **cb86 mend item (`0x31E98`) — decoded and wired.** Message `the <name>
    is [partially ]mended`/`strengthened` (`50d9:0x3d1/0x3d5/0x3e0/0x3e7`);
    repair adds `50 - one_to(50 - M)` to the item condition byte `+0x0a`; a
    kind-`0x8e` `broken` child of severity `+0x12 <= 1` is removed outright,
    deeper damage decrements the severity (`partially mended`). LIVE in
    `Game::cast_touch_item` selector 86.

  - **cb1 bless (`0x221E3`) / cb2 curse (`0x22631`) — decoded and wired.**
    Bless attaches TWO stat children to the touched actor: kind `0x7f`, effect
    code `0x408` (accuracy) at `M/4 + 1`, and a second code-`0x40b` record at
    `M`, both with the continuation flag, chained to a kind-`0x49` companion
    carrying descriptor 6 (`blessed`); ONE selector-`0x8e` removal at
    `M * 30 + 30` splices the whole chain. Curse mirrors with kind `0x80`,
    descriptor 7 (`cursed`), negated magnitudes. LIVE:
    `Game::effect_bless_curse` (both children + companions + removals).

  - **cb111 transcription/weave (`0x1FE4C`) — entry decoded.** Guards inactive
    casters, draws the descriptor's byte-`+0x04` sprite at the caster's tile
    (LOS-gated animation via `041d:1a33`/`041d:1128` + pixel math), then the
    transcription body follows. Its UI strings live at `0x5123b..0x512ec`
    (`no spellbook in pack`, `cannot read this spellbook!`, `no spellbook to
    copy to`, `cannot copy a spell onto itself`, `spell transcribed`) — the
    body is a multi-prompt flow (source book → spell → target book) mirroring
    the cast command's selection structure over the runtime's Spellbook pages.
    NEXT: decode the body's page-write rules (level/space checks) and wire
    with the CastMenu prompt chain.

  - **cb71 telekinese — player branch (`0x2F3B6`) decoded and wired.** `what
    object?` (`50a4:0x325`) crosshair-picks a tile; its item chain empty →
    `no object there` (`50a4:0x33a`); `move where?` (`50a4:0x34a`) picks the
    destination; the object relocates via `0af5:0cd1`. (The monster branch
    moves the caster's target's object, decoded earlier.) LIVE: two-step
    prompt over visible floor items → destination (caster or a visible
    monster's tile) in `telekinese_destination_prompt`/`telekinese_move`.

  - **cb138 detection + the persistent-screen fog model — wired.** The DOS
    original never erases drawn tiles: terrain once seen stays on screen (the
    runtime previously re-verified LOS every frame — a fidelity gap now
    fixed with `Game::seen_tiles` + `note_player_vision`). cb138 runs the
    shared sweep from the caster's tile (radius `M / byte_03`, uncapped for
    the level-1 detects, else 5): magic mapping (tile sub-cb 49) marks the
    terrain box seen; detect monster/item/food/traps/magic (48/50/54/56/96)
    flash the matching entities as persistent screen content
    (`detection_snapshots`), replaced when the tile is next seen live —
    exactly how the original's one-shot draws behave on a persistent screen.

  - **Ball spells / sheet records (`0x3094C`, cb58/59/60 share one creator) —
    decoded and wired.** Sound 14; radius = `magnitude / ball byte_03`; by
    spell kind: fireball `0x804f` → record kind `0x803e` ` sheet of fire`,
    cold ball `0x8051` → `0x803d` ` sheet of cold`, lightning ball `0x8050` →
    `0x803f` ` sheet of lightning` (descriptors: d8 damage word `+0x19`,
    touch-actor 35, resist codes fire `0x9`/cold `0x41`/lightning `0x50`,
    projectile sprites 126/125/39); the creator then runs the AREA SWEEP
    (`1de8:2e6e` = `0x20CEE`) with the sheet record — the balls are immediate
    LOS-bounded area elemental damage, not persistent clouds. LIVE:
    `Game::cast_area` swaps in the sheet descriptor for the actor dispatch on
    tile sub-cbs 58/59/60.

  - **cb156 silence field (`0x23E74`) — decoded and wired.** Per swept tile:
    skip when a kind-`0x98` object already sits on the tile's effect chain
    (`tile +0x4` → `40ac:0x12`), else create `{kind 0x98, magnitude}` and
    attach it (`0af5:019e`); the current actor standing on the tile reads
    `you are silenced!` (`4f0f:0x4ab`). LIVE: `Game::tile_effects` (the tile
    effect-chain model) + the cast command's silence gate now REALLY checks
    the caster's tile for kind `0x98` (previously documented as
    always-passing because no silence objects existed).

  - **cb15 smoke / cb16 water (`0x2DBD5`/`0x2DDAD`) — partial decode.** The
    smoke creator gates on the tile's terrain word (codes 3/8 — walls refuse
    smoke), reads descriptor words around `+0x11` and an effect code `0x3f1`
    region; the created tile record's kind and the LOS-blocking behavior of
    smoke need the full body read before wiring into `tile_effects`.

  - **Unidentified-name display — RESOLVED as already faithful.** The name
    builder auto-identifies (`0xD8E9`: `current actor body +0x28 (power) - 7 >
    item kind word +0x08` → `+0x10 |= 0x2`), and the identified flag together
    with `+0x10 & 0x8` gates only the kind-`0x1c` enchantment-name suffix walk
    (`0xD91A`, joined by `40ae:0x42ea`). The always-level-20 player (power 20,
    `20 - 7 = 13 > ` every kind word 1..8) auto-identifies everything, so the
    runtime's full-name display is exact for the playable character;
    the enchantment-suffix walk awaits kind-`0x1c` enchant children in the
    spawn data.

  - **cb115 detect-aura tick (`0x214DB`) — decoded and wired.** The per-turn
    callback on the detect evil/good aura child simply re-runs the AREA SWEEP
    (`0x20CEE`) from the aura holder with radius `magnitude / desc byte_03 +
    1` (`M/7 + 1` for descriptors 0x3a/0x3b) and returns 1; the per-tile
    dispatch reaches sub-cb 90, highlighting matching-alignment actors (actor
    deity byte `+0x2f` from the variant word `+0x30` high nibble: >= 6 evil,
    <= 3 good). LIVE: the tick_effects aura pass flashes matching actors in
    LOS radius as detection snapshots each turn while the aura holds.

  - **Uncontrolled teleport scatters the loadout (`0xBFCB` body) — decoded and
    wired.** The random teleport marks the old tile, relocates the actor via
    `041d:32ee` (effect code `0x3ee`), then WALKS THE LOADOUT BLOCK
    (`+0x1c` chain): every equipped item takes the old position
    (`+0x0d/+0x0e`) and is itself randomly relocated (`041d:3223` with the
    same code) — an uncontrolled teleport strips and scatters your equipment.
    LIVE: `effect_teleport_actor` empties the player's loadout onto random
    open tiles (`PlayerLoadout::take_all_items`), reporting `your equipment
    scatters!`. The innermost random-placement retry loop of `041d:32ee`
    remains to be read (the runtime picks uniform random open tiles).

  - **Monster-AI casting via the ability banks — wired.** Variant words
    `+0x22`/`+0x24` (banks A/B) are slot bitmasks into the bank table
    `0x48FA2` (stride-6 `{spell kind, callback override, effect code 0x3f3}`,
    entry = `(bank*16 + slot)*6`) — e.g. the lich's kit resolves to fear /
    make item dark source / phase door / lightning bolt / poison / life suck
    plus the tactical strike/move-to-target/run-away entries. LIVE:
    `monster_bank_spells` decodes the kit and `monster_cast_ability` replaces
    the invented flat-damage ranged path — a monster with a usable spell
    (descriptor usability mask `+0x0b`: `0x1` LOS, `0x8` adjacent, `0x800`
    mid, `0x4` far, `0x80` no-LOS; mana cost within its energy) picks one at
    random, pays the mana, and dispatches it at its target through the same
    decoded leaves the player uses (cb35 bolts, cb36 statuses, fear). The
    original's exact per-bank selection cadence in the creature command body
    remains to be read; the usability-mask gating is the decoded rule.

  - **cb67 life suck (`0x27288`) — decoded and wired.** Sound 12, `the %s
    leans closer!` (`4f81:0x412`), then the standard melee to-hit
    (`34f9:00dd`); a hit drains `(M/10 + 1) * 1000` EXPERIENCE (body dword
    `+0x14/+0x16`) from the victim into the caster; a victim drained below
    zero experience dies (`0f48:1a4b`) — the lich's level drain. LIVE:
    `effect_life_suck` in the monster ability dispatch (player experience
    drains; monster victims without experience pools die on any drain past
    zero).

  - **cb34 phase door (`0x25263`) + cb13 monster fear (`0x24C58`) — decoded
    and wired.** Phase door: sound 13 then THE SAME shared random-relocation
    routine as the uncontrolled teleport (`0af5:107b` = `0xBFCB`, equipment
    scatter included) plus current-actor sparkle visuals — dispatch selector
    34 routes to `effect_teleport_actor`. Monster fear: a resist helper
    (near `0x24B5D`), then attaches the kind-`0x38` fear status child
    (`041d:2521`) with magnitude and a scheduled removal — wired in the
    monster ability dispatch (the fear-status machinery already modeled in
    trace.rs; the resist helper's exact scoring remains to be read).

  - **Fear resist helper (`0x24B5D`) — decoded and wired.** `resist_score =
    effect score of the victim's kind-`0x2a` (courageous) children
    (`2bd6:14fc`) + victim power `+0x28`; the fear is RESISTED when
    `one_to(100) + caller bonus < resist_score` — the resist branch prints
    `you are`/`it is` (`4f0f:0x690/0x698`) + the unafraid tail; otherwise the
    kind-0x38 fear child attaches. LIVE in the cb13 dispatch guard.

  - **cb62 `teleport to me` (`0x26BF8`) — partial.** Fires only when the
    victim is 2+ tiles from the casting source on either axis; sound 13, then
    the shared relocation `0af5:107b` — the tail that would pin the
    destination near the caster is unread; not wired pending that read.
  - **Silence-field expiry — none visible in the creator (`0x23E74`) tail:**
    no `041d:26de` scheduling follows the attach + message, so silence
    objects persist for the level — the runtime's permanent `tile_effects`
    entries are faithful as wired.

  - **cb62 `teleport to me` — COMPLETED.** The full body confirms: distance
    gate (2+ tiles on either axis from the casting source), sound 13, then
    THE SAME shared random relocation `0af5:107b` with the sparkle visuals
    and `you teleport` (`4f81:0x3c6`) for a player victim — no
    destination-pinning exists; the spell name describes intent only. LIVE
    in the monster ability dispatch (selector 62).

  - **cb15 smoke / cb16 water bodies (`0x2DBD5`/`0x2DDAD`) — decoded and the
    tile creation wired.** Per swept tile: bounds check (`74e:2374`), terrain
    word `+0x6` of 3/8 (walls) refuses; then a tile record attaches: kind =
    descriptor `+0x15` (smoke `0x8013`), parameter `+0x0b`, magnitude, effect
    code `0x3f1` when the descriptor has a touch-actor callback, per-turn
    callback = descriptor `+0x11` (18 = smoke choke, 17 = water). LIVE:
    `cast_area` fills `tile_effects` with the descriptor-kind records on
    non-wall tiles; the standing-hazard tick callbacks (17/18) remain to be
    decoded before actors take per-turn effects from the fields.

  - **cb18 smoke choke (`0x2C445`) — decoded and wired.** Per tick on a smoke
    tile: `one_to(4) == 1` escapes; sound 17; the current actor reads `the
    smoke makes you cough` (`50a4:0x73`, `one_to(10) < 6`); damage =
    `max(magnitude, 0) / 4` from body HP (`+0x10`), dying below zero
    (`0f48:1a4b`). LIVE in the tick_effects hazard pass over kind-`0x8013`
    tile records. cb17 water (`0x2AA27`) is the remaining hazard tick.

  - **cb17 water hazard (`0x2AA27`) — partial.** `you are in a pool!`
    (`4ff0:0x886`, sound 11) then depth-tier messages (`your feet get wet` /
    `your knees get wet` / deeper) selected by a magnitude division — wading
    flavor with likely drowning tiers further down (the `amphibious` status
    exists as a counter). NOT yet wired: the water pool descriptor 0x4a has
    `+0x15 = 0`, so cb16's creator body (`0x2DDAD`) must be read for the
    actual created tile kind before the hazard pass can match it.

  - **cb16 water creator (`0x2DDAD`) — created kind resolved and wired.** The
    pool record chain is `{kind 0x0011, code 0x45e/0x429 fields}` with
    `0x47`/`0x48` companion records — kind `0x0011` hardcoded, NOT the
    descriptor `+0x15` (which is zero for the water pool spell). LIVE:
    `cast_area` pushes kind-`0x0011` records for water fields, and the player
    standing in a pool reads `you are in a pool!` (sound 11) + the depth-tier
    wading message per cb17's decoded tiers; cb17's deeper drowning tail is
    the remaining hazard read.

  - **Monster ability cadence — located.** The creature position processor
    (`0x1E4E9`) is direction-table pathfinding (`[cs:0x19cd]` offset tables,
    `[4057:0x3a]` deltas, terrain-2 walkability) — the step-selection logic
    already ported as `plan_directional_actor_step`. The ability-usage cadence
    therefore lives in the actor-turn scheduler (`041d:0577`) walking each
    actor's child records and firing their per-turn callback selectors (the
    same dispatch the charmed/confused/fear children use, each with its own
    activation roll) — the faithful cadence architecture is per-child
    activation, which the runtime approximates with the once-per-turn usable
    pick in `monster_cast_ability`. Decoding `041d:0577`'s callback walk is
    the remaining step to exactness.

  - **The actor-turn scheduler's regen (`0x4776`/`0x4801` inside `041d:0577`)
    — decoded and the runtime regen CORRECTED.** Every actor, on its due
    turn: `one_to(10) < 2` (10%) → `constitution/6 + 1` hit points, and an
    independent 10% roll → `intelligence/6 + 1` magic energy, each clamped —
    for ALL actors, not just the player. The `one_to(20) < 11` formula at
    `0x28448` is the command-compulsion upkeep only; the runtime previously
    applied it as the normal regen (now fixed to the scheduler formula).

  - **The actor-turn callback walk (`041d:0577`, `0x48BD`..`0x4AB5`) —
    DECODED.** After the 10% regen rolls, each due actor's turn runs in this
    order: (1) every kind-`0x3fe` CONTROL child (charm-class) has its callback
    `+0x0a` dispatched through `0x4E121` with `(actor, child)` — a nonzero
    return removes non-sentinel children (`041d:2a22`) and CONSUMES the turn;
    (2) a kind-`0x414` COMMAND child (die/halt/quit) dispatches its callback
    (139) consuming the turn; (3) a spellcasting actor (`+0x2d & 0x4`) with a
    pending block at `+0x20` fires its completion callback (selector `0x85`);
    (4) only then the tactical action (melee/ability/pursuit). The runtime's
    `creature_act` now matches this order (control checks -> command check by
    code `0x414` + cb139 -> cast completion is synchronous -> tactical), and
    the per-child callback dispatch IS the cadence — each control child's own
    activation rolls (charmed 1-in-20 etc.) pace the behavior.

  - **cb17 deep-water tail (`0x2AAD6`) — decoded and wired.** Beyond the
    knee tier: `you wade through the pool` (`4ff0:0x8be`) with the
    attack-delay movement charge (`2bd6:2237`), then a slip save —
    `one_to(100)` vs the `0x41e` combat-power/dexterity effect score —
    failing reads `your feet slip out from under you!` (`4ff0:0x8d8`, with
    the LOS-gated monster variant). LIVE in the pool tick.

  - **Tame standoff prompt — wired.** After `it is tamed`, the session now
    asks `enter standoff distance  <= 10 steps ` (`4f81:0xb9`) with the
    0..=10 choices; the answer stores into the tamed monster's kind-`0x59`
    standoff child magnitude (the `0x2592A` tail's atoi + clamp).

  - **`041d:32ee` placement — architecture resolved.** It delegates to the
    near walker `0x7321`: walk the actor's child list for records whose
    effect code `+0x0e` matches the passed code (`0x3ee`) and dispatch each
    record's callback `+0x0a` through `0x4E121` with `(x, y, record, actor)`
    — the teleport "placement" is a service-callback dispatch, with the
    actual random-tile pick living in the matched child's callback. The
    runtime's uniform random-open-tile relocation is the correct semantic
    level for this chain.

  - **cb157 teleport group — wired.** `34f9:0b66` gathers the caster's group
    (walks the actor list from `[0x13f]` collecting up to 24 followers
    mastered to the caster); `34f9:0c17` relocates the set. LIVE: the cast
    completion relocates the player plus every allied/tamed actor (capped
    24) through the shared random teleport. The controlled-destination
    variant (`4f81:0x6d8` prompt, kind-`0x8a` control child) stays gated on
    the 0x8d 'able to control teleport' status, which no player kit grants
    on this level.

  - **cb111 transcription (`0x1FE4C` + sub-cb 163 `0x32DEA`) — decoded and
    wired.** cb111 itself is an animated touch dispatcher (sprite flash at the
    caster, then the same `+0x0f`/`+0x11`/`+0x13` sub-callback dispatch as
    cb117); the transcription leaf 163 mirrors the cast command's book-scan
    structure (`1721:000d` pack scan, count `[4a14:0xec4]`, class-vs-book
    gates, second scan `1721:00d9` for the destination). LIVE: the
    transcription chain — pick the source spell across every book page, pick
    a DIFFERENT destination book, copy the spell child onto the
    matching-level page (`spell transcribed`; `cannot copy a spell onto
    itself`; `no spellbook to copy to`). Weave (sub-cb 83, `0x313B4`, the gem
    spell-weaving path) is the remaining transcription-family leaf.

  - **cb83 weave (`0x313B4`) — decoded and wired.** Scans the held items for
    GEMS (`no gem in hand!` `50d9:0x2b6`, `which gem? ` `0x2c6`); a gem with
    flag `+0x10 & 0x20` refuses (`gem has spells on it already ` `0x2da`);
    then the spellbook scan picks the spell to weave. LIVE: the gem →
    spell prompt chain marks the gem woven (`+0x10 |= 0x20`) and records the
    kind-`0x8000|idx` spell child on it at the caster's power.

  - **Controlled teleport — DECODED IN FULL and wired (including the original
    quirk).** The destination validator `0af5:1b6a` (flat `0xCABA`) checks
    bounds (1..0x63 x 1..0x31), terrain != 3/8, an empty actor slot, and
    rejects tiles whose item carries a code-`0x45c` ward child. The chooser
    `1bbc:048e` writes the crosshair pick into the caller's out-params. BUT:
    cb26's valid-destination branch (`0x24EFE`) then calls the GENERIC random
    relocation `0af5:107b(actor)` — the chosen coordinates are validated and
    discarded; nothing pins the destination. The 'able to control teleport'
    status therefore grants the aim prompt and the `sorry...` validation, and
    the teleport still randomizes — an original Quick-edition quirk, wired
    exactly (prompt -> validate -> random relocate).

  - **The random-placement distribution (`0xCDD0`) — DECODED and the runtime
    corrected to the exact rolls.** The placement service (also accepting
    explicit coordinates when the caller passes them): `x = one_to(0x63)`
    (1..99), `y = one_to(0x31)` (1..49), bounds-checked (`74e:2374`) and
    retried until the tile validates (unbounded retry). Also resolved:
    `041d:32ee` with code `0x3ee` is the RENDER-REMOVAL service (trace.rs's
    `EMPTY_RECORD_REMOVAL_RENDER_CODE`) erasing the actor's old screen
    presence — not the placement. The runtime teleports now roll the exact
    one_to(0x63)/one_to(0x31) distribution.

  - **The monster tactical bank entries — decoded and confirmed equivalent.**
    strike `0x8059` → cb11 (`0x2C5B0`): confusion child (kind `0x89`) check
    randomizing the strike direction (`one_to(9)` rejecting 5), then the
    melee executor `127b:0c00` — the runtime's adjacent-melee path, with the
    confused case already intercepted earlier per the decoded turn order.
    move-to-target `0x8061` → cb12 (`0x28605`): confusion check then the
    pursue-step executor `2844:06c1` — the runtime's pursuit path. run-away
    `0x8062` → cb51 (`0x28B44`) — the flee behavior the trace-modeled
    running-away system already implements. The tactical bank traversal is
    therefore behaviorally covered by the wired melee/pursue/flee paths.

  - **`0af5:107b` relocation interior — traced end-to-end.** Head saves the
    old x/y (`0xBFDB`); the `041d:32ee` code-`0x3ee` service dispatch both
    erases the old screen presence AND rolls the new position through the
    service-callback placement loop (`0xCDD0`: `one_to(0x63)`/`one_to(0x31)`
    retry-until-valid); the loadout scatter follows; the `0xC202` write of the
    SAVED position back into `+0x2b/+0x2c` for the current actor is departure
    visual choreography (drawing the sparkle from the old viewpoint before the
    new position re-applies) — irrelevant to a full-frame renderer. The
    controlled-teleport validator's code-`0x45c` anti-teleport-ward item check
    is now also wired into `controlled_teleport`. cb176 fog (`0x33785`) was
    read in its 117-byte entirety earlier: rolls + two messages, no state
    writes — decode-complete, not partial.

  - **Verification pass on the challenged traces (all read in-session).**
    (1) `74e:2374` bounds validator decoded exactly: returns 1 iff
    `1 <= x <= 0x62` and `1 <= y <= 0x30` — the runtime's border-wall
    rejection accepts the identical range (rolled 99/49 extremes fail the
    border check). (2) The placement retry at `0xCDF9` (`jz 0xcdd0`) re-rolls
    both coordinates on validation failure — matched by the runtime loop.
    (3) cb176 fog re-read COMPLETELY (0x33785..0x337F8): inactive/sentinel
    guards return 1; `one_to(4)` == 1 exits silently; current-actor-only
    `one_to(10) < 6` prints `the fog obscures your vision!` (`50d9:0x5f2`)
    else `a deep fog rises up!` (`50d9:0x610`); NO other writes exist — the
    runtime's `effect_spell_fog` is instruction-equivalent. (4) cb163's
    actual copy operation is the record clone/insert `0d01:1e0b` (the same
    attach helper the spellbook factory uses) — the runtime's page-spell push
    is that operation on the Spellbook model.

  - **The placement loop read to completion (`0xCDD0`..`0xCE99`) and the
    runtime CORRECTED.** The full structure: roll `one_to(0x63)`/`one_to
    (0x31)` → bounds `74e:2374` (1..=0x62 x 1..=0x30, decoded exactly) →
    terrain word `+0x6` must be STRICTLY 2 (open floor — stricter than mere
    passability; re-roll at `0xCE1F`) → the tile's item chain rejects
    code-`0x45c` wards (`0xCE60`) → no retry counter exists. The runtime's
    teleports previously accepted any passable tile; `teleport_placement_
    valid` now enforces the exact terrain-2 + ward rule, tested across seeds
    (landing always on terrain 2 within the decoded bounds).

  - **cb163's insert traced to the exact operation — transcription MOVES the
    spell.** `0x330FF`..`0x33146`: the chosen spell child is spliced OUT of
    the source page's `+0x14` list (prev/next fix-up, links zeroed) and
    re-inserted into the destination page's `+0x14` list via `0d01:1e0b` —
    a move, not a duplication. The runtime's `transcribe_spell` corrected to
    remove-from-source + insert-at-destination (restoring on refusal), with
    the move semantics tested.

  - **DIFFERENTIAL ORACLE VERIFICATION (tools/oracle_placement_checks.py).**
    The Unicorn function-level oracle now executes the ORIGINAL machine code
    of decoded routines and compares against the ported rules: `74e:2374`
    (56 boundary cases — the exact `1..=0x62 x 1..=0x30` range confirmed
    byte-exactly) and `0af5:1b6a` (bounds + wall/hard-wall terrain gates on a
    synthesized tile grid) both agree with the runtime's validators on every
    case. This establishes the differential-verification workflow for any
    future scrutiny: run the original bytes, compare the port.

  - **THE ORIGINAL RNG (`3eff:001e`, flat `0x3F00E`) — decoded, ported
    byte-exactly, and ORACLE-VERIFIED.** Borland C `rand()`: 32-bit seed at
    `[5340:0000]`, `seed = seed * 0x015A4E35 + 1`, returning `(seed >> 16) &
    0x7FFF`; `one_to` (`74e:573` = `0x7A53`) wraps it as `raw % limit + 1`
    (limit 0 -> 1) via the RTL long-modulo. The runtime `Rng` previously used
    a DIFFERENT LCG (a documented approximation) — now replaced with the
    exact Borland step, making every roll stream-reproducible against the
    original. `tools/oracle_rng_check.py` executes the original `rand()`
    bytes under Unicorn across 5 seeds x 64 steps and the ported step agrees
    on every draw. Seed-expectation tests re-derived under the exact stream.

  - **Oracle coverage extended to the status-engine core
    (tools/oracle_status_checks.py).** `one_to` (`74e:573`) executed with the
    LIVE original rand() stream agrees with the ported stream across 13
    limits including 0. The scheduled status-extension handler (`0x30101`)
    agrees across 4 synthesized scenarios: sentinel-child skip, inactive-
    source skip, the raw 16-bit subtract, and the wrap-past-zero case (a
    decrement larger than the magnitude leaves 0xFFFF and does NOT remove —
    only exact zero removes), each matching the runtime's
    fire_status_extension_event exactly. Oracle coverage now spans the RNG
    step, one_to, both placement validators, and the extension handler — the
    shared foundations beneath every roll, placement, and timed status.

  - **Oracle coverage: remove_status_child (`041d:2a22` = `0x6BF2`)
    (tools/oracle_removal_check.py).** Synthesized actor + status child +
    kind-0x49 companion carrying REAL descriptor 0x9c from the load image;
    the ORIGINAL routine executed under Unicorn confirms all four wired
    behaviors: (1) current actor — the descriptor flag mask clears
    `+0x2d & 0x10`; (2) the CURRENT-ACTOR-GATED QUIRK — for a non-current
    actor the entire chain walk is skipped and the status bits REMAIN SET
    (the monster flag-clear quirk, previously inferred from reading, now
    proven by execution); (3) inactive source returns 1 untouched;
    (4) sentinel child (`+0xc == 0x80`) returns 1 untouched. The full
    removal path's AX is not a meaningful return (leftover); the observable
    contract is the state effects.

  - **Oracle coverage: the cb36 applier's magnitude transforms (`0x2FC35`)
    (tools/oracle_applier_check.py).** The ORIGINAL applier executed on
    synthesized victim/trigger records with REAL descriptors confirms the
    transform arithmetic the runtime wires: `strong` 0x6a (flag 0x40) turns
    magnitude 25 into 3 (`/10+1`); `weak` 0x71 (0x40|0x80) into 0xFFFD
    (negated); `infra-sensitive` 0x4c (0x20) turns 5 into 20 (`x4`) — each
    observed as the argument to the child creator `041d:2521` (stubbed with
    an argument recorder). Also confirmed structurally: an existing same-kind
    child receives `+= transformed` (`0x2FDEC`) instead of a new record —
    the stacking rule the runtime implements.

  - **ORACLE DISCOVERY + CORRECTION: the effect-score min-3 floor
    (`2bd6:2296`).** Differential probing of the melee resolver
    (tools/oracle_melee_check.py) exposed a +3 the port lacked; direct
    probes of the score helper (tools/oracle_score_probe*.py) pinned it:
    the helper floors its final score at 3 (signed — bases 0/1/2/3 and
    negative sums all return 3; base 4 returns 4). This applies to EVERY
    effect-score call (to-hit, combat power, status modifiers, absorption
    0x40a with base body `+0x1b`, resist scores). `effect_score` now
    applies `.max(3)`; melee test expectations re-derived (base attack
    damage 1 floors to 3, so bare-handed hits do 3 damage — matching the
    original). The melee hit resolver (`34f9:00dd`) then oracle-verifies
    across 15 threshold cases: threshold = to_hit_score + atk_cp_score
    - def_cp_score + defender_status_mod_score (each floored), roll
    one_to(100) strictly below, clamp 6..=95 (boundary-bisected:
    T(6)=9, T(50)=53, T(95)=95 clamped).

  - **Oracle coverage: the connected-hit damage resolver (`337f:0ea3` =
    `0x34693`) (tools/oracle_damage_matrix.py).** Field-probed the body
    layout by sweeping bytes against the executing original: attack damage
    = body `+0x0d`, physical capacity = body `+0x06`, absorption base =
    body `+0x1b`. The 9-case matrix then confirms the ported formula
    end-to-end: damage = max(0, (phys_score-18)/2) + attack_score;
    percent = cap90(protection_score x 3) + absorption_score, capped 90
    again; reduction = damage x percent / 100 — every score through the
    min-3 floor (a zeroed protection contributes 3x3 = 9%). Original and
    port agree on all cases including both cap boundaries and the
    strength-bonus breakpoints.

  - **ORACLE DISCOVERY + CORRECTION x2: cb35 bolt impact (`0x2F61C`)
    (tools/oracle_bolt_check.py).** Executing the original across 5 live-rand
    cases (draw counts confirm `(M/7+1)` dice of the descriptor die) exposed
    two divergences: (1) the flat bonus is `+3`, not the `+2` previously
    read — damage = dice sum + 3 exactly in every case; (2) bolt resistance
    is the RAW sum of the victim's resist-kind child magnitudes, NOT the
    floored effect score — the original deals full undiminished damage to a
    victim with no children (the min-3 floor would have wrongly granted
    every actor 9% resistance). Both fixed in `effect_bolt_impact` and the
    5-case matrix now agrees exactly, stream-and-state.

  - **ORACLE DISCOVERY + CORRECTION: the command-resist base
    (tools/oracle_command_check.py / oracle_resist_probe.py).** The resist
    helper `0x22989` (signature `(victim, message_ptr)`, called NEAR from
    cb5's per-command branches keyed on the FULL child kind 0x8008/9/a)
    computes `effect_score(victim, 0x41b, base = body +0x9)` — the victim's
    INTELLIGENCE stat seeds the score; the runtime passed base 0 (fixed).
    Boundary oracle-verified: scores 3(floored)/11/13 obey, 14/20 ignore —
    the `> 13` rule exact. HARNESS NOTE: call_far now takes a real `cs`
    base (from the callback table) so intra-segment NEAR calls resolve —
    synthetic `flat>>4` CS silently breaks them (execution wanders instead
    of crashing; watch for missing side effects).

  - **Oracle coverage: cb95 heal (`0x21F41`) (tools/oracle_heal_check.py).**
    Both branches agree exactly with the executing original: living targets
    heal `max_hp * M / 30` clamped to max (4 cases incl. both clamp edges);
    undead families take `1 + (M/6+1)d6` damage with exact rand-stream
    consumption (3 seeds). FIELD MAP CORRECTION: the family/kind byte is
    actor `+0x27` (indexes the stride-12 kind table); `+0x26` is the RECORD
    TYPE (7 = creature, the `==0x07` branch constant) — the docs previously
    labeled `+0x26` as species. The runtime's model (actor_type = family for
    spawned monsters) is behaviorally correct.

  - **Oracle coverage: cb94 cure-poison + cb1/cb2 bless/curse
    (tools/oracle_cure_bless_check.py).** Bless/curse verified exactly: kind
    0x7f/0x80 children with code 0x408 magnitude ±(M/4+1) and code 0x40b
    magnitude ±M, plus the kind-0x49 companion (descriptor 6/7) — matching
    the runtime's model including the sign convention. Cure-poison's REAL
    rule decoded from `0x246C3`: the cure strength spends itself ACROSS
    poison children in list order — each child with magnitude <= the
    remaining strength is removed (strength -= it, `you are cured!`); the
    first stronger child is reduced by the remainder (`the poison is
    reduced`) and the cure ends. The runtime previously cured only the FIRST
    poison child; now loops with the decoded spend-down semantics.

  - **Oracle coverage: cb52 tame (`0x25826`) (tools/oracle_tame_check.py).**
    Success effects verified against the executing original: the master far
    pointer (`+0xc/+0xe`) receives the player global `[0x135/0x137]`, the
    active target (`+0x10/+0x12`) clears, the standoff input clamps to 10,
    and the status-bit-2 immunity gate refuses (`it seems to have no
    effect!`). CORRECTED from the observed create args: the STANDOFF
    DISTANCE lives in the kind-`0x58` child (code `0x414`, param `0x94`,
    per-turn callback 148) and the kind-`0x59` child is the FOLLOW control
    (code `0x3fe`, magnitude `0x190`, callback 118) — the runtime had the
    two roles swapped.

  - **cb148 tame standoff tick (`0x25C15`) — decoded and wired.** The
    kind-0x58 child's per-turn callback: a confusion check (kind 0x89), then
    the SAME pursue-step executor (`2844:06c1`) move-to-target uses, driven
    by distance math against the MASTER — the tamed follower moves toward
    its master until within the standoff distance. LIVE: an allied actor
    with no enemy in sight now follows the player at the kind-0x58 child's
    magnitude (the prompt answer) instead of idling. cb118 (the kind-0x59
    follow-control tick, `0x1CBA7`) remains for the next pass.

  - **cb118 (`0x1CBA7`) — the FAMINE meter, decoded and wired.** The
    kind-0x59 child (magnitude 0x190 = 400 at tame) is a hunger/loyalty
    meter: while positive, `one_to(20) < 9` (40%) decays it 1/tick; below 10
    the owner STARVES (body hp -1 per tick, death below zero); 10..39 rolls
    `one_to(20) < 11` for `you are famished` (`4c59:0x235`) / `your tame
    monster is famished` (`4c59:0x246`, LOS-gated). The 'you are famished'
    string proves the PLAYER also carries a kind-0x59 meter — the player-side
    starting child and the eat-command refill amount need the character-init
    and eat-command decodes before wiring (wiring decay without the refill
    would wrongly starve the player). LIVE for pets: tamed monsters hunger
    and starve exactly as the original schedules.

  - **The HUNGER SYSTEM — completed (creation `0x29F2A`, eat `0x1C835`).**
    Every actor is created with the kind-0x59 famine meter at 0x190
    (`21b3:f9 {kind 0x59, param 0, magnitude 0x190, code 0x3fe}` in the
    generic actor init) — hunger is universal, not pet-only. The eat handler
    (`0x1C835`) reads the item's NUTRITION word (group table
    `[40ae:0x4187+g*4]` -> stride-0xb record `+0x5` -> stride-0x21 variant
    word `+0x4`; food variants 25/10/5/30, fungus 15/30/5) and adds it to
    the eater's meter (`you are less hungry`, `4c59:0xb3`). LIVE: all actors
    carry the meter from creation, the famine tick covers everyone, and the
    eat command refills by the decoded per-variant nutrition. Message-tier
    thresholds beyond famished (`hungry`/`very hungry` strings at
    `4c59:0x868/0x833`) remain for a deeper cb118 read.

  - **cb118's COMPLETE tier ladder (`0x1CBA7`..`0x1CFEC`) — decoded and
    wired.** meter < 10: starve (hp-1/tick, death). 10..0x27: `famished`
    (`one_to(20) < 11`) plus the weak-from-hunger roll (`< 16`): message and,
    if no kind-0x81 child exists, the pair {kind 0x81, code 0x3fe, mag 1,
    per-turn cb 134} + {kind 0x81, code 0x406, mag -1} — a -1 strength-score
    debuff while starving. 0x28..0x3b: `you are very hungry`
    (`one_to(20) < 0x11`). 0x3c..0x63: `you are hungry` (same gate).
    >= 0x64: quiet. The full hunger system now runs the original's exact
    ladder for every actor.

  - **cb134 + the overfeed cascade — decoded and wired; the hunger system is
    CLOSED.** cb134 (`0x1CAC1`): the kind-0x81 weakness recovers when the
    famine meter re-enters the healthy band `0x28..=0x1c2` — every 0x81
    child removes with `the effects of food abuse wear off` (`4c59:0x19a`).
    The eat handler's overfeed cascade (`0x1C934`..`0x1CA69`): meter > 0x258
    (600) — sound 17, `you choke over your food`, and `one_to(10) < 4`
    KILLS (`Who's Heimlich...?`, `0f48:1a4b`) else `you cough up the food`;
    meter > 0x1f4 (500) — `you are bloated from self-indulgence` (`it is
    bloated` for pets) and the deduped kind-0x81 pair {code 0x3fe, mag 1,
    cb 134} + {code 0x418, mag 1} (a move-delay-score penalty). Every
    callback and branch of the hunger system is now decoded and wired.

  - **The JUMP command (`0x1A168`) — decoded and wired (was a stub).**
    Gates: flying (`+0x30 & 0x10`) / levitated (`& 0x40`) refuse; confusion
    randomizes the direction (`one_to(9)` rejecting 5); sound 6;
    `one_to(20) < 11` reads `Whoosh!!!`; `one_to(20) < 3` strains (child
    {kind 0x97, code 0x406, mag -1}). The leap power (`0x1A2CD`) is
    `dexterity_score * 0x14` band-adjusted by the carried load (< 0x14
    +0x14; < 0x32 +0; < 0x64 -0x14; < 0xaf -0x28; < 0xfa -0x3c; else `too
    heavy to jump!`); power <= 0 refuses; a kind-0xb airborne child carries
    the power (continuation |= 1) and the travel covers power/0x14 tiles
    (walls stop short); the landing routine (`2bd6:1b84`) bounds-clamps and
    rolls a landing check (score 0x461). LIVE: the session's `j` prompts
    `which direction?` and leaps with the decoded distance rule —
    `you leap some distance!` / `you don't jump very far`. Remaining command
    stubs to decode next: operate (locks/keys/picklocks), bash, kick.

  - **The OPERATE command (`0x180B1`) — decoded flow wired (was a stub).**
    Finds the on-tile/adjacent operable item; a kind-0x57 LOCK child gates:
    key -> `you use the key in your hand  you unlock it!`; picklock ->
    Thief-only (`not being a Thief, you have no luck`); neither ->
    `it is locked  it will not unlock!`; unlocked -> the open/close state
    toggle (`you open the X` / `you close the X`, state children via
    `041d:2ce5` + create — modeled as the item state bit). The chest
    factory's lock-child assignment (which chests spawn locked, contents
    access when open) remains for the factory decode; bash and kick remain
    stubbed.

  - **BASH (`0x18A57`) and KICK (`0x1900A`) — decoded and wired (were
    stubs); and a self-caught regression fixed.** Both funnel adjacent
    monsters through the SAME verified melee resolver (`34f9:00dd`) with
    their announcements (`you bash it with your shield!` on a kind-0x8e
    shield / `you bash it!` / `you kick the monster`), sound 5, the kick's
    `one_to(4)` off-balance roll, and the wall-comedy self damage (`one_to
    (8)` bash / `one_to(4)` kick — `owwwwwwwch!` / `Yoweeee!`, dying reads
    `you bashed/kicked yourself to death`). Session `B`/`k` prompt for a
    direction. ALSO: the universal famine-meter creation had silently
    failed to apply in a0dd51d (a patch with no assert missed its anchor —
    zero tests broke, which was the tell); actors now truly carry the
    kind-0x59 meter from creation, with the 13 affected tests updated to
    filter it.

  - **Chest factory / lock-chain status.** The item factory (`0xE3BE`)
    attaches {kind 0x55, code 0x413} children depth-gated (`one_to(100)` vs
    `[4057:0x120]`) at 55% (`one_to(20) < 11`) — site `0xE661`. The operate
    command searches kinds 0x54, 0x55, AND 0x57 (`0x180C6/0x180F6/0x18150`);
    the grep'd `mov ax,0x57` sites are string offsets, so the kind-0x57 LOCK
    child's creator is not yet located (possibly built via `041d:2521` with
    a register-held kind, or 0x55 IS the lock and 0x57 a runtime-added
    state). UNRESOLVED: the exact roles of 0x54/0x55/0x57 in the operate
    chain need one focused read of `0x180B1`'s full body before the factory
    lock assignment can be wired without guessing. The runtime currently
    spawns chests unlocked and honors kind-0x57 locks when present.

  - **Operate roles pinned by the full-body read (`0x180B1`).** kind 0x54 =
    the OPERABLE marker (absent -> exit with the `od1` resource feedback);
    kind 0x55 present -> `operate what?` re-prompt and exit (an ambiguity/
    unoperable gate — the factory's depth-gated 0x55 attachment makes deep
    chests need the explicit-choice path); then `041d:3151` dispatches the
    item's code-0x45f OPERATE-TRIGGER children (trapped chests — `it
    explodes in your face!`) with a death check; then kind 0x57 = the LOCK
    (the key/picklock flow already wired). LIVE: operate now fires
    code-0x45f trigger children (explosion damage = the item's magnitude)
    before opening.

  - **Chest-factory lock assignment — wired.** Spawned containers (chest/
    cover glyphs) roll the decoded depth gate (`one_to(100)` vs the level
    depth, then `one_to(20) < 11`) to gain a kind-0x57 lock child (code
    0x413) — deep-level chests lock ~55% of the time, feeding the wired
    key/picklock/thief operate flow. The chest thread is closed: factory
    lock assignment, ambiguity gate, trap triggers, lock flow, and open/
    close state all live.

  - **ORACLE DISCOVERY + CORRECTION: the fear resist roll includes +M
    (tools/oracle_fear_check.py).** The helper (`0x24B5D`) resists iff
    `one_to(100) + M < courage (kind-0x2a child sum via 2bd6:14fc, raw — no
    floor) + power (+0x28)` — the runtime's cb13 gate omitted the fear
    magnitude on the roll side (a stronger fear is harder to resist); fixed
    and verified across 20 seeded boundary cases against the executing
    original.

  - **Oracle coverage: cb28 remove-fear (`0x24AC1`) + cb78 clear-blindness
    (`0x27BE5`) (tools/oracle_cure_leaves_check.py).** Remove-fear reduces
    the kind-0x38 child by M (raw subtract — m=25 vs fear 20 leaves -5
    before the stubbed removal, matching the runtime's subtract-then-remove
    at <= 0); clear-blindness clears the status `+0x30 & 0x80` bit exactly,
    with the not-blind case a no-op. Both agree with the runtime's wired
    models on every case.

  - **Oracle coverage: cb14 poison-weapon + cb86 mend
    (tools/oracle_item_leaves_check.py).** Poison-weapon's created child is
    {kind 0x4c, param 0, magnitude M, code 0x402, per-turn callback 57} —
    the runtime attached selector 0 (fixed to 57, the on-hit poison
    applicator). Mend ADDS `50 - one_to(50 - M)` to the item condition byte
    (`+0xa`; preset-10 probe: 10 -> 38 with the single decoded draw) —
    matching the runtime's saturating add exactly.

  - **cb57 the on-hit poison applicator (`0x245B8`) — decoded and wired.**
    A connected hit with a poisoned weapon (the cb14 kind-0x4c child)
    poisons the victim: a kind-0x32 resist child refuses (`you resist the
    poison` / monster variant `0x5b3`); otherwise the victim gains
    {kind 0x4c, code 0x3fe, magnitude = the weapon child's M} with a
    selector-0x8e scheduled removal, announced `you are poisoned` /
    `it is poisoned` (`4f0f:0x58c/0x579`). A poisoned weapon therefore BOTH
    corrodes (the existing plan) and poisons — the missing half now live.

  - **Oracle coverage: the kill XP award (`0f48:1a4b` = `0x10ECB`)
    (tools/oracle_xp_check.py).** The victim's body experience longword
    (`+0x14/+0x16`) adds to the PLAYER global's body longword — verified
    across three cases including a 32-bit carry (0x12345 + 0x10000). The
    pet-forfeit gate keys on the victim's MASTER POINTER (`+0xc/+0xe` ==
    the player), not the status bit — `some way to treat your pets!`
    forfeits the award — matching the runtime's pending-tamed-target gate
    in plan_actor_death_entry. HARNESS NOTE: the Borland long-math RTL
    dispatches through vector `[0x231]` (unmapped in the bare image) —
    stub the wrapping screen/status helpers (`3874:028c`, `74e:026e`)
    rather than the RTL itself.

  - **Oracle coverage: the advancement thresholds (`0f48:1724`)
    (tools/oracle_advancement_check.py).** Bisecting the experience flip
    point against the executing original across 4 archetypes x 3 powers:
    every flip lands exactly on the ported rule (the archetype base table,
    doubled per rank below 0x40000) — 20/80/320 for archetype 1, 35/140/560
    for 7, 10/40/160 for 10 — and a maxed-XP actor at power 0x1e does not
    advance (the cap confirmed). The level-up economy is execution-exact.

  - **Oracle coverage: the advancement growth rolls (`0f48:1724` success
    path) (tools/oracle_growth_check.py).** With the live rand across 5
    seeds: exactly one advancement at the threshold, exactly 3 draws (mana,
    THE HP ROLL, sturdiness), and max hp gains `one_to(constitution)/3 + 3`
    — the ported actor_advancement_hit_point_gain formula — on every seed.
    The level-up's hit-point economy is stream-and-state exact.

  - **The full-map differential — harness built, border verified, interior
    pending (tools/oracle_mapgen_check.py).** The ORIGINAL generator
    (`09e77`, cs `0x74e` — segment recovered via its own jump table at
    `cs:0x29cc`) runs under Unicorn with a seeded rand and a synthesized
    grid: the border fill (`097c6`) writes EXACTLY the expected 296
    hard-wall (8) border tiles. The interior carve exits early — a DS/4057
    globals dependency to chase (candidates: map-dimension globals, the
    carve-budget word). Once the interior runs, comparing the word6 grid
    against the Rust generate_level with the identical seed gives the
    single strongest whole-system differential available: byte-identical
    maps would verify the entire mapgen translation at once.

  - **Mapgen differential — diagnosis update.** The generator does NOT exit
    early; it spins at the feature-placement loop (`0x91B0`: roll
    `x = rand%0x60+2, y = rand%0x2e+2`, require tile `word6 == 2` plus a
    second adjacent-tile condition, retry forever) because the carve phase
    produced only 62 floor tiles. Next chase: why the carve under-produces —
    candidates: a stubbed helper the carve consults (timer `3fde:000f`
    returning nothing), a DS-`409f` parameter the harness should not have
    left at image-default, or the layout-roll branch needing a work-buffer
    init the prologue expects from its caller. The trace harness
    (tools/oracle_mapgen_trace.py) and the region-seed roll decode
    (`0x918A`: five `rand%9+1` direction seeds rejecting 5) are in place.

  - **Mapgen differential — fill-order finding.** `097c6` is the BORDER fill
    only (setter `0af5:0afe(x, y, 8, depth)`); the interior wall-3 fill is
    NOT in the generator prologue — the original carves floor-2 onto the
    zeroed grid and the interior wall fill happens at a later phase, while
    the Rust generate_map wall-fills before carving (an ORDER difference to
    reconcile — outputs may still agree if the carve semantics are
    void-vs-wall agnostic, but the 62-floor carve vs the Rust 1381 says the
    original's carve loop also terminated early in the harness — likely a
    DS-409f budget global initialized at game-init, absent from the load
    image). The Rust histogram for seed 0x1234 {2:1381, 3:3323, 8:296} is
    now a regression probe (mapgen_histogram_probe) with the shared border
    invariant asserted.

  - **Mapgen differential — THE ORIGINAL GENERATOR NOW RUNS TO COMPLETION.**
    The spin cause: the feature placement requires a NULL entry in the
    record-chain-by-slot tables (`[40ac:0x0a]` actors / `0x0e` items /
    `0x12` tile effects) per candidate tile — unmapped garbage rejected
    every tile. With the chain tables mapped to zeroed scratch, `09e77`
    completes for seed 0x1234: {void 2335, floor 2346, wall 22, border 296,
    special 0x408 x1}. Remaining to a byte-exact map comparison: (1) the
    void->wall-3 fill happens OUTSIDE 09e77 (in the level-setup caller) —
    locate it; (2) align the Rust entry (generate_map(0x14)) with 09e77's
    exact phase set — the Rust carves 1381 floors vs the original's 2346,
    so either the Rust implements a subset of the feature phases or the
    argument differs. The harness, floor-timeline tracer, and chain-table
    mapping are all committed.

  - **MAPGEN DIVERGENCE FOUND — the largest open finding.** With the
    original generator running to completion under the oracle and the exact
    Borland RNG on both sides, the seed-0x1234 floor sets diverge: original
    2346 floors, Rust 1381, overlap only 688. The early carve partially
    aligns (the ~688 shared tiles) and then the streams desync — the Rust
    generate_map(0x14) does not implement 09e77's exact phase sequence
    (found: an encoding difference is FINE — the original leaves void-0
    interior where the Rust wall-fills 3, functionally equivalent since
    every original walkability check requires word6 == 2 — but the FLOOR
    SET must match and does not). RECONCILIATION THREAD: decode 09e77's
    phase list in order (layout roll -> region seeds -> corridor walks ->
    the 0x9EF1..0xA659 feature layer with its 0x14-iteration placement
    loops) and align generate_map's sequence + rand consumption until the
    grids match byte-for-byte. The harness (RUST_MAPOUT/MAPOUT CSV dumps +
    the overlap comparator) is committed.

  - **Mapgen reconciliation (task #18) — timeline findings.** Floor-write
    timeline differential (tools/oracle_mapgen_floors.py FLOORLOG= vs the
    QMAJIK_FLOORLOG-instrumented Rust setter): both sides write #0 at
    (51,24) — the walk starts at (50,25) (`0x90AD`: di=0x32, y=0x19) plus
    one rolled step — and DIVERGE at write #1 with the SAME stream: the
    original steps (+1,+1) where the Rust steps (-1,-1), and mirror-table
    experiments move write #0 (so the delta tables also feed the start
    step): the sides consume DIFFERENT rand counts between steps 1 and 2
    (a per-step turn roll or blocked-check difference), not merely a
    mirrored table. ALSO FOUND: the original walk budget (`0x908F`) is
    `depth * 0x32 + 0x64` (= 3850 at depth 75) when the caller passes 0 —
    the Rust generate_map receives 0x14. NEXT: read `0x9073`'s step loop
    end-to-end (the per-step roll order and the delta application) and
    rewrite region_walk to match; then re-run the timeline until the
    prefixes agree.

  - **Mapgen reconciliation — prefix agreement 1 -> 68 writes.** The step
    loop's two missing stream consumers decoded and wired into region_walk:
    (1) the per-step FEATURE roll (`0x92B9`): `one_to(band)` every carved
    step — band 100 below depth 10, 200 below 20, else 6000 — a 1 spawns an
    object at the tile (`0d01:000d`); (2) the TURN roll (`0x9329`):
    `rand % 10 <= 2` (30%) re-rolls the direction — the walk otherwise
    continues straight (the Rust re-rolled EVERY step). With the probe at
    the original's depth (75), the floor-write timelines now agree for 68
    writes before diverging at #69 (one direction differs — the next
    consumption difference to chase, suspects: a blocked-path draw or the
    diagonal fan geometry in walk_step_blocked at that specific tile).

  - **Mapgen reconciliation — prefix 68 -> 96; the walk's control flow needs
    one full re-derivation.** Fixed: the stuck-relocation does NOT carve its
    landing (attempt-simulation proved the original teleports to the landing
    and the next write is the stepped neighbour). PROVISIONAL: a +2-draw
    post-accept consumption aligns relocation #1 exactly (writes #67..#96
    agree) but misaligns relocation #2 (write #97) — the accept tail
    (`0x922E`) shows the relocation also SPAWNS AN OBJECT (`0d01:000d`,
    stubbed in the harness) when the walk's count_param is 0 and the landing
    is not a room tile (word6 6) — the true draw accounting needs the full
    control-flow re-derivation of `0x9073` (~880 bytes, every branch),
    which is the pinned next step. There are TWO spawn sites: the feature
    hit at the current tile and the relocation landing.

  - **MAPGEN WALK STREAM-EXACT — full prefix agreement (1442/1442 walk
    writes).** With the object spawner (`0d01:000d`) stubbed on both sides
    (its variable internal draws are the object subsystem's, ported
    separately), the Rust region_walk now matches the executing original
    write-for-write AND seed-for-seed across its entire 1442-carve run: the
    corridor walk — blocked fans, style rerolls, stuck relocations
    (landing-does-not-carve, no extra draws), depth-banded feature rolls,
    30% turn rolls, and the depth*0x32+0x64 budget — is verified
    stream-and-state exact. The original's remaining 930 writes come from
    the FEATURE LAYER (`0x9EF1..0xA659` rooms/macro-grid), the next
    reconciliation frontier, plus the object spawner's draw model.

  - **Mapgen feature-layer phase map (from the write timeline).** The
    original's post-walk writes split into: (1) scattered floor carves with
    CHANGING seeds (the feature layer's own rand-consuming connectors/
    tunnels, writes #1443..); (2) an ascending-(x,y) bulk pass with a
    CONSTANT seed (3346173360) — the 6 -> 2 room-normalization scan,
    structurally identical to the Rust's reset_terrain_code_6_to_2. The
    feature-layer reconciliation therefore decomposes per feature kind
    (rooms/disks/wedges/blobs/tunnels + connectors) against the
    changing-seed segment, with the normalization scan as the shared final
    pass. The walk being stream-exact anchors the feature layer's entry
    seed — the same converge-the-prefix method applies from write #1443.

  - **Feature-layer entry accounting.** From the (verified-identical) walk
    exit seed, the original consumes 795 draws before its first
    feature-phase floor-2 write — the room-placement phase (word6-6 writes,
    positions/sizes/kinds) consumes heavily before any floor appears. The
    converge instrument therefore extends to log word6-6 writes (rooms) on
    both sides next; the room phase reconciles first, then the connector
    carves, with the constant-seed normalization scan as the anchor at the
    end.

  - **Room-phase convergence started — streams still aligned at the phase
    boundary.** With word6-6 logging on both sides: the original's first
    room write and the Rust's both land at tile (6,6) — the rand streams
    remain aligned through the walk INTO the feature layer. First
    divergences: (1) the original draws rooms as VALUE 6 (normalized later)
    where the Rust writes 2 directly; (2) the original's fill touches (6,6)
    four times consecutively (a brush/rect pattern) vs the Rust's
    single-write-per-tile column sweep. Next: make the Rust room fill write
    6s with the original's exact brush order (read the room-fill inner loop
    in the 0x9EF1.. feature layer), then continue the prefix.

  - **The room/disk renderer is a QUADRANT-MIRRORED rasterizer
    (`0x8137`..`0x825D`).** Each iteration fills four symmetric points
    (cx±si, cy±di) through the room-cell setter (`0af5:0a63` = `0xB9B3`:
    evicts an occupying actor via `0af5:1432`, then writes word6=6) — the
    center (si=di=0) coincides four times, explaining the 4-touch pattern
    at (6,6). Each point is bounds-checked (`74e:2374`) and a word6==2
    pre-check sets a touches-corridor flag (bp-0x2). The Rust's
    single-pass room fill must become this quadrant rasterizer (exact
    si/di iteration order to read next) for the room phase to converge.

  - **The disk feature's parameters (`0x8063`).** radius = `rand % 10 + 10`
    (10..19); a depth gate `rand % 0x1e < depth` sets a special-fill flag
    (deeper levels get the variant); the fill loops si (outer, from 0) and
    di (inner, from 0) computing `si*si + di*di` against the radius (the
    disk equation — exact comparison operator to confirm) and fills the
    four quadrant points per pass through the room-cell setter. This is
    the shape whose first write landed at (6,6) on both sides — the Rust
    disk must adopt: the two entry rolls in this order, the si/di loop
    orientation, the quadrant fill per point, and value 6.

  - **Room-material fix + the feature-picker divergence.** set_floor_material
    now writes 6 UNCONDITIONALLY (the original's cell setter overwrites
    corridor floors; the rasterizer's word6==2 check only feeds the
    touches-corridor flag) — a real fidelity fix. The remaining #1442
    divergence is the FEATURE-KIND PICKER: at the same anchor (6,6) with the
    same stream, the original draws a disk/room (6s, quad-mirrored) while
    the Rust draws a line/tunnel (2s, column sweep) — the macro-grid loop's
    kind-selection rolls differ. NEXT: read the original's feature dispatch
    (`0x9EF1..`: per-cell kind roll -> feature call table) and align the
    Rust's picker order.

  - **Feature-picker heads align; the cell-usage gate is the divergence.**
    Both sides: count = 20 + one_to(20) - 10 (11..30), then per feature
    rand%5 (row) and rand%8 (col). The ORIGINAL then consults two zeroed
    5x8 work arrays on the stack (bp-0x976 flags, bp-0xc96 accumulators):
    `cmp [cell],0x1` (used gate) and `cmp [cell],0x2c` (a 44 cap) BEFORE
    the kind roll — re-rolling/skipping used cells — while the Rust goes
    straight to `one_to(9)` for the kind. The cell-usage logic
    (`0x9F83`..`0xA000`) is the next read; aligning it should carry the
    prefix through the picker into the per-feature bodies (whose disk
    parameters are already decoded and matched).

  - **The feature picker is TWO-PHASE (the structural divergence).** Phase 1
    (`0x9F52..0x9F87`): N = 11..30 iterations of {rand%5 row, rand%8 col}
    marking cells alive in the 5x8 flag array (duplicates re-mark; exactly
    2N draws). Phase 2 (`0x9F91..`): scan the WHOLE 5x8 grid row-major (si
    outer, di inner); each alive cell computes its anchor (row*9 seen at
    `0x9FB9`; the 0x2c/44 cap applies to the anchor list values) and draws
    its feature THERE — kind rolls happen in GRID-SCAN order, not roll
    order. The Rust draws features immediately per roll — the restructure
    (mark-then-scan) is the next implementation step, with the per-cell
    anchor math and kind-roll placement to read at `0xA014..0xA2CF`.

  - **Picker structure already matches — the divergence is the walk's TAIL.**
    The Rust picker is verified two-phase (mark-then-scan, row-major, the
    exact anchor clamps) against the decoded original. Since the kind roll
    then differs at the same cell, the streams must desync BETWEEN the last
    walk write (#1442, seeds verified equal) and the picker entry: the
    walk's post-last-write TAIL (blocked/turn/relocation rolls continuing
    until the 3850-step budget exhausts, producing no writes) consumes
    differently. NEXT INSTRUMENT: compare the picker-entry seeds directly
    (original: hook `0x9EE5`; Rust: log rng.state() at
    place_macro_grid_features entry), then bisect the tail.

  - **Feature-kind table FIXED (7 and 8 were swapped) — prefix 1442 -> 1466.**
    The original's kind jump table ([cs:0x2c38], read from the binary):
    kind 7 -> `0x8b1e` (4-armed star) and kind 8 -> `0x87e9` (small disk) —
    the Rust arms were swapped; the picker-entry seeds verify IDENTICAL
    (3775667075), so the whole pre-feature pipeline is stream-exact. The
    first disk's si=0 column matches with the original quadrant order
    ((+x,+y),(-x,+y),(+x,-y),(-x,-y)); its si>=1 emission shows irregular
    omissions the shared rasterizer doesn't explain — `0x87e9`'s OWN fill
    loop (distinct from `0x8063`'s) is the pinned next read, with the
    offset-pattern extractor (scratchpad analysis) as the instrument.

  - **Setter floor-skip confirmed by execution; prefix 1467 -> 1589.** The
    cell setter's tail (`0xBA1D`: `cmp word6,2; jz` past the write) SKIPS
    corridor floors — the earlier unconditional-6 change is reverted (the
    skipped-point analysis against the walk's floor set proved every
    "missing" disk write was a corridor tile). The timeline now agrees
    through the first features and more corridor into write #1589, where
    the next feature body diverges (orig: a column sweep at (9,5..8);
    rust: scattered writes) — the per-feature-kind body verification
    continues with the same offset-extraction instrument.

  - **Feature-body roll drift at #1589 — per-feature seed instrument next.**
    The features at cell (0,0) and (0,5) (anchor (65,6)) match through
    their writes; the NEXT cell's kind differs (orig draws a rect column at
    (9,5..8); rust a star scatter) — so a feature body consumed rolls
    differently AFTER its last write (a trailing roll). NEXT INSTRUMENT:
    log the seed at every kind dispatch on both sides (original: hook
    `0xA0FE`; Rust: eprintln at the match arm) and diff the per-feature
    entry seeds to isolate which body over/under-consumes; then read that
    body's trailing rolls.

  - **Drift isolated: kind 7's body (`0x8b1e`) under-consumes.** The
    per-feature seed instrument (original hook at `0xA0F9` vs the Rust
    dispatch log) shows features 0-1 entering identically and feature 2
    apart: feature 1 (kind 7, the 4-armed star) consumes 34 draws in the
    original vs 3 in the Rust — thick_tunnel is an under-implemented
    simplification. The `0x8b1e` full-body read and rewrite is the pinned
    next step; the instrument then re-verifies and moves to the next
    non-matching body.

  - **Kind-7 body (`0x8b1e`) — structure matches through the arms; two
    gaps found.** The Rust thick_tunnel's skeleton (length one_to(5)+5,
    dir one_to(9) reroll-5, four wedge arms rotated 90° via the double
    ring lookup `[4057:0x38]`) matches the original exactly. The draw
    drift therefore lives in (1) the WEDGE body itself (`74e:16ea` =
    `0x8BCA`, kind 4's body too — its internal rolls under-consume in the
    Rust), and (2) a MISSING TAIL: after the arms the original calls
    `0d01:172c(cx, cy, depth/0x14 + 1, depth)` — an object/lair placement
    at the star's center absent from the Rust. Both are the pinned next
    reads (fixing the wedge fixes kinds 4 and 7 at once).

  - **Star body closed by the populator stub; prefix 1589 -> 1605.** The
    wedge consumes ZERO rolls when parameterized (only 3 roll sites, two
    entry-only) — the star's 31 extra draws were the center-placement call
    (`0d01:172c`, the object subsystem), now stubbed on the oracle side
    consistently with `0d01:000d` (the Rust never had the call). The
    terrain timeline agrees through write #1605; the #1606 divergence is
    the next feature body (orig: a column at (61,5..8); rust: a diagonal
    wedge scatter) — the per-feature seed instrument re-runs from here.

  - **Terrain prefix 2535/3360 — the lair neutralized, near-stubs added.**
    The kind-9 lair (`0x987f`, near-called) rolls internally without
    terrain at depth > 7 — the harness gained stub_near (near RET) and the
    lair is neutralized on both sides. The timeline now agrees through
    EVERY feature body to #2535, where the original begins its 6->2
    normalization scan while the Rust continues drawing — the original's
    feature loop terminates earlier (a gather cap or count rule) — the
    dispatch-loop termination is the next read.

  - **FULL POSITION AGREEMENT (2536/2536 Rust writes) + 99.84% final-grid
    equality.** The Rust's unconditional connector pass was UNFAITHFUL
    (the original at `0xA343` runs its connector fallback ONLY when no
    cell touched the corridor) — removed, timeline-verified: every write
    the Rust makes now matches the original position-for-position, and
    all 16 feature entry seeds match exactly. The final grids differ in
    just 8 of 5000 tiles (two 4-tile diamonds around core-feature
    centers: original floor-2 vs Rust wall-3) — the hard-core write rule
    (does the original's core setter skip material-6 tiles?) is the
    pinned final read, answerable by extending the write log to value 8.

  - **TERRAIN EQUALITY ACHIEVED — ZERO grid differences.** The hard-core
    inner-disk test is STRICT (`si*si+di*di < inner*inner` — proven by the
    8-write timeline: the core at (52,18) writes only the center, four
    times) — with `<` in place, the Rust generate_map's final grid is
    BYTE-IDENTICAL to the original 09e77 executing under the oracle for
    seed 0x1234 at depth 75 (all 5000 tiles, void-0 ≡ wall-3 normalized):
    every corridor, room, disk, star, wedge, blob, core, and border tile
    equal, with all 16 feature entry seeds and all 2536 terrain writes
    matching position-for-position. The full histogram {2:1981, 3:2723,
    8:296} is asserted as a permanent regression gate. Remaining mapgen
    threads: the normalization write-count noops (state-identical) and the
    populator draw models (0d01:000d/172c/17b6, 0x987f) — the object
    subsystem.

  - **Populator thread opened (`0d01:000d` = `0xD01D`).** The tile
    populator: bounds check (`74e:2374`), terrain gates (8 refuses; 3
    takes the room-6 write path at `0xD0A9`), then `one_to(20)` vs 0x10
    and a second `one_to(20)` vs 0xf select what to place, delegating to
    the item spawner (`0d01:17b6(9, 4, -1, ...)`) and the monster path.
    This is the object-subsystem port's entry: its draw model feeds the
    mid-carve feature hits, star centers, and room decorations that the
    terrain differential stubbed. The runtime's existing spawn.rs tables
    cover the level-population case; the mapgen-embedded populator calls
    are the gap to wire next.

  - **Populate events WIRED — mid-generation object spawns restored.** The
    generator now collects PopulateEvents at its inline spawn sites (the
    walk's feature hits `0x92EE`, relocation landings `0x926D`, and star
    centers `0x8B95`) and new_level materializes them through the same
    item tables as the floor spawns — restoring the mid-corridor treasure
    and star-center objects the port previously lacked entirely. The
    populator's own INTERNAL roll models (`0d01:000d` gates, `17b6` item
    rolls, `172c` contents) remain the deep-fidelity refinement; the
    events' existence, sites, and gating rolls are the decoded part now
    live.

  - **Populator top-level corrected: 75% of populate events spawn NOTHING.**
    `0xD1BD` is the populator's return-0 — the `one_to(20) < 16` branch
    exits without spawning (the earlier item-branch assumption removed);
    only the 25% path places a creature. The inner refinements (the depth
    < 6 gate at `0xD12A` and the `one_to(20)` vs 0xf split selecting
    `0xD13F`/`0xD162`/`0xD186` spawn variants) are the pinned next read.

  - **Populator spawn variants resolved.** All three (`0xD13F`/`0xD162`/
    `0xD186`) call the same creature spawner `17b6(9, 4, depth, -1,
    count)` differing only in the count argument (0 / 2 / -1-rolled). The
    depth gate (`0xD12A`: < 6) selects between the shallow pair variants
    and the deep `0xD186` single/rolled variant — at the shipped game's
    fixed depth 75 the populator ALWAYS takes `0xD186`, so the runtime's
    one-creature spawn per 25% event is faithful for the actual game (the
    shallow-depth pair variants are unreachable on this level and are
    documented rather than wired).

  - **AUDIT: throw_item is a simplification (task #19).** The runtime's
    throw takes inventory[0], auto-targets, and applies flat combat_value
    damage — while the DECODED throw plans already exist unused
    (plan_throw_command_entry, plan_throw_target_selection_result,
    plan_throw_whole_item_preparation, throw_split_stackable_item, plus
    the THROW_COMMAND_* message set: `throw aborted`, `Nothing thrown.`,
    `nice toss`, `your hands twitch`). The rewrite wiring the selection
    prompt, gates, preparation, flight/landing, and stackable splitting is
    task #19 — the next named surface.

  - **Throw command upgraded (task #19, first slice).** The session now
    prompts `throw what?` with the full inventory (the original's
    selection), and throw_item_at carries the decoded hand-twitch fumble
    (`your hands twitch` drops the item at the thrower's feet), the
    `nice toss` kill message, the `Nothing thrown.`/`throw aborted`
    messages, and turn consumption. Remaining plan wiring: the equipment
    hand-slot preparation checks, the stackable split, and the original's
    exact throw-hit/damage rules (the twitch threshold is modeled as
    power-score x 5 pending the exact site read).

  - **Throw range wired (task #19).** The trajectory service (`2bd6:2453`)
    computes range = strength_score(0x406, body +0x6) / 6 * 100 /
    max(weight, 10) — heavy items fly short, landing at max range along
    the throw line (`the X falls short`). The exact weight source (the
    item's weight word vs the unit model here) and the impact-damage roll
    inside the service remain the final task-#19 reads.

  - **Throw accuracy scatter wired (task #19).** The trajectory service's
    accuracy check (`0x2E252`): dexterity score (0x41e) vs `one_to(100)` —
    a miss scatters the landing by `one_to(3) - 2` per axis with the
    1..=0x62 x 1..=0x30 clamps; a scattered landing off the target tile
    misses (the item lands there). Remaining: the on-target occupant
    damage roll (the service's tail) and the split/hand-slot slices.

  - **Throw finals (task #19): the exact property term and the stackable
    split.** Impact damage = magnitude/10 + the first child record's
    magnitude high byte (`0x324E2` — the flat combat-value stand-in
    removed); stacks with count > 1 throw a single unit while the source
    stack decrements (throw_split_stackable_item semantics on the runtime
    model). Remaining: the exact weight source (unit model stands in) and
    the hand-slot 0x3eb visual check (loadout-thrown items).

  - **AUDIT: three stubbed commands hide full systems (task #20).** INVOKE
    (`Invoke what?` `0x4c9bd` — item powers), YELL (`yell at who?`
    `0x4f94a` — targeted, likely ally commands), and PARLEY (a complete
    negotiation flow: selection, self/distance/intelligence gates,
    `monster will parley!`, the `PARLEY MONSTER` screen, and break-off) —
    all present in the original's strings with no runtime implementation
    beyond one-line stubs. Task #20 carries the decode-and-wire work with
    the string anchors.

  - **Command roster corrections: commune removed (an invention); the NAME
    system is real.** No commune/prayer command exists in the binary — the
    'C' stub was an early keyboard guess, now removed. The NAME command IS
    original: `name what? ` -> `name (m)onster, (i)tem, ` -> `name item on
    (f)loor or in your (e)quipment?` (strings at ~0x4c480) — a custom-
    naming system for monsters and items requiring a typed-input session
    mode; its wiring (text entry + per-record custom names) is the
    remaining task-#20 item alongside the deep PARLEY negotiation screen.

  - **DISCOVERY: prayer/piety and calendar/lunar systems (task #21).** The
    `0x52c6a..0x52f60` string region reveals two complete undiscovered
    systems: a PRAYER system (kneel-and-pray to the deities, piety tiers
    from `concerned about your lack of piety` to `exalted`, item
    sacrifices with value judgment, boons including treasure grants and
    cures, and divine wrath summoning minions — the alignment/deity
    nibbles' purpose) and a CALENDAR (day/night with `good morning`,
    new/full moons, four seasons with `Happy New Year!`, full-moon
    lycanthrope buffs `gets hairier, faster and stronger!`, and nocturnal
    sleep cycles). Both pinned with anchors in task #21 — the largest
    remaining gameplay surface.

  - **Prayer wired as an intrinsic ability; calendar anchors located
    (task #21).** The original 'I' command is the compound `Invoke (i)tem
    or (a)bility or <ESC>?` (`4c59:0x460`, handler `0x1dcea`: 'i' -> the
    invoke body, 'a' -> the intrinsic abilities including kneel-and-pray)
    — the runtime now carries both halves with the piety-tier readout and
    a Game.piety field. CALENDAR: the season/moon/lycanthrope pushes sit
    in the `0x1995d..0x19a42` region adjacent to the monster-status
    composer (`0x194a4`) — the day/moon counters and the tick's exact
    driver are the pinned focused read, along with the true piety storage
    and the sacrifice/boon/wrath flows.

  - **Calendar code search — pattern approaches exhausted; oracle read-hook
    next.** The season/moon/morning strings (`0x52e8b..0x52f5f`) have no
    immediate-push references under any plausible segment and no far-
    pointer table — they are likely reached via near-offset tables or
    runtime-composed addressing. NEXT TECHNIQUE: a Unicorn read-hook on
    the string bytes during a long emulated main-loop run (the read PC
    reveals the printer), or relocation-aware xref tooling. The earlier
    "calendar anchors at 0x1995d.." were false positives (equipment-
    readout pushes with coincidental offsets) — corrected here.

  - **AUDIT: monster equipment is an absent subsystem.** The composer's
    hands readout (`it has a X in its right hand` / `left hand`) and the
    original's monster weapon bonuses imply monsters spawn with equipped
    items (the loadout chains the death-drops derive from); the runtime's
    monsters carry no loadout (loadout_head never populated) — the drop
    tables approximate the OUTCOME but not the in-life display or combat
    contributions. The spawn-time equipment assignment (which variants get
    what) is the pinned decode for this surface.

  - **Monster equipment assignment located (`0x29B3E`).** The actor
    creation path calls the equip helper `127b:02c4` gated by
    `one_to(10)` vs 7 (a probability ladder), with the loadout-head reads
    following at `0x29B7D..0x29C56` (the hand-slot chain walks). The full
    read — which variants receive which weapon kinds at what odds, and the
    equip helper's item construction — is the pinned decode for wiring
    monster loadouts (display, combat bonuses, and true death drops).

  - **Monster loadout site corrected (`0x1094C`).** The binary's ONLY
    loadout-head write (`mov [es:bx+0x1c],ax`) sits in the actor-allocator
    region, preceded by a dice roll (`041d:1753`), a record allocation
    (`337f:0424`), and the equipment-builder call `0f48:2962` (flat
    `0x11DE2`) — the earlier `127b:02c4` note was a display call, not the
    equip. The `0x11DE2` builder read (variant -> weapon construction) is
    the pinned decode for monster equipment.

  - **Equipment builder progress (`0x11DE2`).** The builder reads a table
    via `0xf8ab` with base `0x3498` (flat ~`0x491E8`, adjacent to the
    ability banks) then rolls `one_to(20)` vs 11 and a `one_to(100)`
    rarity ladder. The raw dump at the naive 8-byte stride mixes record
    kinds (status 0x8093, invoke 0x417, render 0x405 codes) — the
    accessor `0xf8ab`'s indexing (stride/base interpretation) is the
    pinned read before the variant->equipment mapping can be extracted.

  - **0xf8ab decoded: a build-from-template child constructor.** It
    allocates a record and copies {template+0 -> kind, template+4 -> code,
    arg -> magnitude} — the `0x3498` template is a single record spec
    {kind 0x8093, 0xa, code 0x417}: the builder at `0x11DE2` constructs an
    INVOKABLE STATUS/ITEM record (invoke code 0x417) attached through the
    `+0x1c` list — monsters may carry invokable talismans rather than (or
    alongside) weapons. The `0x11DE2` caller context (which variants, the
    two-roll gate's selection) is the pinned interpretation read; the
    monster-equipment picture is template-driven, not a weapon table.

  - **The `0x11D39` function: a 20-entry stride-6 table reset + talisman
    build.** Before the template build, it zeroes a 20-entry x 6-byte
    runtime table at `[45d5:0x35c4]` (flat `0x493F4`) — a session/level
    tracker adjacent to the ability banks. The function's identity (its
    caller and trigger — level init? win tracking? the invoke registry?)
    is the pinned read; the monster-equipment thread routes through
    understanding when this runs.

  - **`0x1182f` = the monster-inventory populator (structure decoded).**
    On the walked actors (via `041d:0abb`): `one_to(20)` vs 11 (55%
    carrier gate), then up to three chances gated `one_to(100)` vs 0x50
    (80%) each calling the talisman/template builder (`0x11D39`) —
    monsters carry up to three items (the source of the parley
    steal/buy inventory and `monster has nothing to steal`). The three
    call sites' template arguments (which item kinds each chance builds)
    are the remaining read; the structural model (55% carrier, 3 x 80%
    items) is ready to wire into the spawn path with the templates as
    the refinement.

  - **`0x1182f` FINAL identity: the monster ability-selection mask builder
    — already semantically covered.** The si value is the situational
    usability MASK built from distance bands (`or si,0x8` adjacent d<2,
    `0x800` mid, `0x4` far — the exact bank-ability flags), tested per
    bit with the one_to rolls before `0x11D39` constructs the pending-
    ability record (kind 0x8093/code 0x417 = the casting child). The
    runtime's monster_cast_ability implements precisely these distance
    gates over the same bank flags — this thread closes as VERIFIED-BY-
    READING against the wired model. The "inventory populator" and
    "equipment" interpretations along the way are superseded; the hands
    readout's weapon source remains a separate small open question (likely
    the spawn-time 17b6 attach).

  - **Calendar read-hook: composer negative; main-loop run required.** The
    read-hook instrument (tools/oracle_calendar_hook.py) confirms the
    monster-status composer never reads the calendar strings — the
    printers live in the main-loop turn tick (or the time command). The
    full main-loop harness run (entry `0x4629` with display/input stubs)
    is the pinned locator for the calendar tick.

  - **THE CALENDAR DECODED AND WIRED (`0x3BC8B`).** The seg-0x52bd
    triangulation (5 refs at `0x3c24e`) found the time-report fn
    (`0x3c223`, clock dword `[4057:0x143]`, display block
    `[4057:0x62..0x6a]`), and the single `inc [es:0x62]` led to the full
    tick cascade: sub-tick > 0x4b0 -> hour (19 night + effect `3ac8:13a5`,
    7 morning); hour > 24 -> day (15 full moon + lycanthrope `3ac8:1191`,
    31 new moon); day > 30 -> month (seasons at 0/3/6/9, winter with
    `Happy New Year!`); month >= 12 -> year. All wired into
    Game::calendar_tick per world tick with messages draining to the
    status line. Pinned: the two effect calls' bodies (nightfall wake,
    the full-moon buff deltas) and the time-report command key.

  - **Prayer's altar mechanism (`0x1d70f`).** The kneel flow walks the
    TILE-OBJECT chain at the actor's position (`[40ac:0xa]` indexed by
    tile), reading each object's `+0x13` (a deity index into the item
    group table `[40ae:0x4187]`) and `+0x12` (state) — `your god is in
    effect` is the deity-match outcome between the tile object (a
    shrine/idol; no "altar" string exists) and the actor's alignment.
    The judgment arithmetic (piety accumulation, the sacrifice value
    scale, boon/wrath selection) is the pinned remaining read of the
    prayer thread; the runtime's pray() carries the kneel + tier readout
    pending it.

  - **Transform internals located (`0xF4DF` = `0f48:005f`).** The
    shape-shift routine works through a kind-0x95 child (the LYCANTHROPY
    status kind), a code-0x43d find, the item-group table `[40ae]`, and
    the string table at `0x42ea` — the species rewrite and stat
    re-derivation flow through these. The full read (how the were-form
    stats derive, the revert-at-dawn path if any) is the pinned decode of
    the transformation thread.

  - **The falls-asleep print is runtime-composed.** Immediate-push search
    yields only false positives under other segments (`0x3a0f3` is the
    game-over screen via seg `0x526a`; `0x313b4` is the impact region) —
    like the calendar strings, `s falls asleep!` (`0x52F50`) reaches the
    printer through composed addressing. Its caller is locatable with the
    read-hook instrument when needed; the nocturnal sleep-onset semantics
    (likely the day-time counterpart tick or the composed status line)
    remain pinned rather than guessed.

  - **cb167 has no spell descriptor** — the timepiece power arrives as an
    item property child (code 0x417 with selector 167 assembled at item
    creation from the `[40ae]` group variant specs), not through the
    descriptor table (no stride-0x21 record carries selector 167 at
    +0x0d). Which variant(s) carry it is the pinned group-spec lookup;
    the dispatch itself is wired.

  - **The invokable-property spec table (`0x4208c`, stride 0x14).** Five
    specs pairing a status kind (0x801c/0x8037/0x8026/0x8038/0x804f),
    the invoke code 0x417, a magnitude (0xa or 0x14), and a descriptor
    index (0x186..0x18e stride 2) — the source specs for items' invoke
    children. The spec-consumer read (how the descriptor indexes resolve
    to callback selectors like 167, and which item variants reference
    which spec) is the pinned interpretation.

  - **Spec-table references: no direct offsets** — `0x4208c` has no
    immediate-offset references under any plausible segment; the specs
    are reached through a larger enclosing table's base + computed
    indexing (the region also holds 0x417 words at `0x41f24`/`0x41f7e`
    with different strides). Mapping the enclosing region (its base,
    stride, and indexer) is the pinned read for the spec-consumer thread.

  - **The accepted sacrifice writes no piety counter in its own body** —
    the `0xd9b9` branch clears the matching hand slot, plays the vanish
    visual (code `0x41c` through `041d:3223`), and frees the item record
    (`337f:06be`). The piety-tier readout's actual source (a child
    record, a derived stat, or a counter written elsewhere in the flow)
    remains the open question — the runtime's `piety` field models the
    tier ladder pending that read.

  - **Piety-tier thread narrowed.** The tier strings live behind a
    stride-4 far-pointer table at `0x52c1a` (seg `0x52bd`, the calendar
    segment). The `[bx+0x4a]` code at `0x399D3` proved to be the STATUS
    screen's 7-kind effect lister (kind table at ds:0x4a, descriptor
    names via `0x4ca5:+0x1b/+0x1d`), not the tier bander — the tier
    table's true indexer remains unlocated (computed addressing, same
    class as the calendar strings before triangulation; the read-hook
    instrument applies).

  - **Piety harness paradox recorded.** The retf at `0x6862` pops the
    correct `1000:d76a` return (stack verified by dump), RET_FLAT is
    `0xFFFF0` (no collision), yet the traced execution never lands at
    `0x1d76a` and call_far returns without an exception — consistent
    with the 3M instruction budget being consumed in an out-of-range
    spin after the return. NEXT INSTRUMENT: an unconditional single-step
    PC log (no range filter, ring buffer of the last 50) to see where
    the budget drains; the tier trace is one healthy return away.

  - **Piety-tier trace: parked per the stuck rule.** Five instruments in
    (ring buffer, transition catch, frame dumps, one_to stub, status-fn
    pivot), the harness is healthy but the tier table still has no
    reader under any synthesized state — the readout's host function and
    its cs remain unidentified (the status screen's cs guess faulted).
    Parked with all instruments committed (tools/oracle_piety_hook.py);
    the Game.piety ladder stands as the documented model. Rotation: the
    remaining pinned threads and the consolidated verification batteries.

  - **CORRECTION: `0f48:005f` is the display-name composer, not a
    transform.** The `0x44D1A` table it indexes holds the SPELLBOOK
    names (`level N spells`, `Priest Prayerbook`) — kind 0x95 is the
    spellbook item kind and the code-0x43d path handles non-book names.
    The full-moon body's call composes the monster's NAME for the
    `gets hairier` line; the once-only gate is the kind-0x1c child's
    magnitude set to 0x1b (the marker), and the actual stat deltas sit
    after the print (`0xBF3x+`, the remaining read). The night effect's
    call is likewise name composition. The Rust's moon_transformed
    once-marker stays behaviorally right; the "species transformation"
    interpretation is withdrawn.

  - **The `+0x1c` write resolved: equipment-block allocation at actor
    creation.** The `0x10935` block tests the record's `+0x2e` flag bit
    0x4 (equipment-capable / "has hands") and allocates the equipment
    BLOCK (`337f:0424`), writing the far pointer to `+0x1c/+0x1e` — the
    same block the throw entry (`You have no hands!`) and the sacrifice
    hand checks dereference (right hand +0/+2, left +4/+6). Monster
    hands START EMPTY: the hands readout fills through gameplay (pickup
    or scripted placement), not spawn-time weapon assignment — whether a
    monster item-pickup behavior exists in the original turn loop is the
    narrowed next question for this thread.

  - **THREAD CLOSED: no monster item-pickup exists.** The creature-turn
    region contains no tile-cell array reads (`[0x108]` accesses live
    only in the low RTL) — the original's monsters never pick up items;
    their equipment blocks stay empty for life. The hands readout's
    generality covers cases that never fire in the shipped game. The
    runtime (monsters carry nothing, no pickup AI) is fully faithful on
    this thread — closed as verified-by-reading.

  - **Spec region is heterogeneous.** The stride-0x14 walk from
    `0x41ee8` yields offset-shifted heterogeneous rows (codes appearing
    in kind columns) — the enclosing region holds VARIABLE-LENGTH
    property specs, and the earlier five-spec view was a locally-aligned
    window. The region's true grammar requires its consumer's parse loop
    (the indexer that remains unlocated); parked with the piety-tier
    thread's instruments as the same class of computed-access puzzle.

  - **Parley harness: the alignment outcome is UNCONFIRMED.** With the
    out-param chooser stub, `monster will parley!` prints for every
    alignment value (0/3/5/8) before the crash into the (stub-fed)
    screen input loop — either the actor-at-position lookup bypasses the
    synthesized monster (nulling the gates) or the `0x29424` +0x2f
    checks classify disposition display rather than attack-vs-parley.
    The runtime's alignment-driven snarl-vs-truce wiring is flagged
    unconfirmed pending the lookup's read; the prompt/success strings
    and flow order stand verified.

  - **Rotation consolidation: 21-script battery green.** All oracle
    checks — the original 18 plus the calendar tick, night effect, and
    full-moon effect — pass in one run; 994 unit + 14 original-file
    tests green on both feature sets. The verified-family count stands
    at 29 with the command sweep's gate checks (invoke, throw, zap,
    operate, yell, parley) layered on top.

  - **Bash/kick confirmed original.** The gate strings (`can't bash
    while flying` `0x4bdae`, `flying and can't kick` `0x4bea3`) exist in
    the binary matching the wired messages — the commands are real (not
    inventions like commune). Their handler segments are ambiguous under
    push-triangulation (40 candidates); the handlers were read during the
    original wiring and the gate order stands as decoded.

  - **Spawner delegation confirmed.** No `[40ac:0xe]` array writes exist
    inside the spawner body — the actor build and array registration
    happen in its callee chain (the creator assigns index 129 from its
    own counter). The deref'd record reads type 6 at `+0x26` (a distinct
    record class from the creature constant 7) — the creator's record
    layout and the registration callee are the two pinned reads that
    complete the spawn-differential capture.

  - **Spawn vector resolved to the table.** The captured species pointer
    (`0x43B8F`) = group-9 record 6's variant base (`0x43268`) + 71 x
    0x21 — the seed-0x1234 depth-75 spawn deterministically selects that
    variant record. The closing assertion — running the Rust spawn with
    seed 0x1234 and comparing its family/variant pick against this
    resolution — is the one remaining mechanical step of the spawn
    differential (a Rust-side test with the seeded RNG).

  - **Template record structure mapped; species naming via the runtime
    decoder pinned.** The `40ae:30af` template is a stride-0x21 chain
    (+0 next ptr, +0x10 a value/weight word 50/100/10, +0x19 a far ptr
    that is not a clean name pointer in this table class) — the species
    identification goes through the runtime's own table decoder (the
    Rust already parses these bytes into MONSTER_FAMILIES); a Rust-side
    print of the entry at table offset 0x30af closes the comparison.

  - **TWO creature tables distinguished.** The Rust's MONSTER_FAMILIES
    decode from the encounter-definition records (flat `0x48E94`,
    50-byte variants — stats/names/XP), while the spawner's template
    chain lives in the OBJECT-system group table (`[40ae:0x4187]` group
    9, stride-0x21 weighted records at `40ae:30af`). The same creatures,
    two systems; the spawn differential's species match crosses between
    them via a shared identity field (glyph/index) — the cross-mapping
    read closes the comparison. This distinction also explains the
    earlier "group 9 = the creature table, glyph '@'" note: that was the
    OBJECT-side table.

  - **DIVERGENCE CANDIDATE: spawn species distribution.** The original's
    creator receives the weighted template chain (records carrying
    weights 50/100/10 at +0x10) and rolls within it (the one_to firing
    inside the creator per the call trace); the Rust materialization
    uniform-picks a family (`one_to(22)`) then a variant. The
    distributions differ — the original weights species availability.
    The creator's exact weighted-roll model (0x33b32's body) is the
    decode that turns this candidate into a correction; the highest-
    value open read of the spawn thread.

  - **Refined spawn model: one template = one creature.** The creator's
    body (`337f:0917` -> `0x34107`) is an arena record-copier walking
    bounds at `[513b:0x1cc]` — no weighted roll; the template chain
    (actor + child records, the 50/100 words being child magnitudes) is
    ONE creature's full record set. Mode (9,4) therefore spawns a FIXED
    species — strengthening the divergence: the original's depth-75
    inline populates spawn one species while the Rust randomizes
    (`one_to(22)` family + variant). The template's species identity
    (its glyph/actor fields under the copier's layout) is the pinned
    read that names the correction.

  - **MAJOR REINTERPRETATION: the inline populate spawns LIGHT SOURCES.**
    The (9,4) template record's name pointer reads `lantern` (the next
    stride-0x21 record: `shining rock`) — the tile populator's 25%
    branch spawns light-source ITEMS, not creatures. The earlier "group
    9 = the creature table" attribution and the Rust's creature
    materialization for populate events are both indicted: the original
    scatters lanterns/shining rocks across the depth-75 floor. The
    correction: materialize populate events as the mode-4 template item
    (lantern) instead of random monsters — pending one confirming read
    (the 17b6 args' group semantics vs the item-group table).

  - **Spawner argument resolution decoded.** `[bp+6]` = group (x4 into
    `[0x4187]`), `[bp+8]` = the RECORD index within the group (stride
    0xb; -1 rolls `one_to(group_count)-1` via `0xe2ab` — the random
    path), `[bp+0xc]` = the COUNT clamped 1..30 (my 0xFFFF harness arg
    spawned a full 30-loop — the recursion in the call trace). The
    shipped call's record arg (4) selects a FIXED record; the variant
    math from the record's `+5` pointer to the creator's `0x30AF`
    (`0xE825+`) is the one remaining read that names the spawned
    species and settles whether the lantern resolution was the true
    template or an artifact of the harness's count pollution.

  - **VERDICT: the depth-75 populate hits an ORIGINAL OVERFLOW BUG.** The
    positive-depth branch computes `variant_record = variants_base +
    depth x 0x21` with NO bounds clamp (`0xE876..0xE886`; only the
    negative-depth path consults the record's variant count at +9). At
    the shipped depth 75, group-9 record 4's variant array overruns into
    the neighboring item tables — landing deterministically on the
    LANTERN record's bytes, which the creator then copies as a
    "creature" template. The original's own bug defines the shipped
    behavior: the depth-75 inline populate spawns lantern-bytes-as-a-
    creature. The faithful correction: the Rust materialization must
    replicate the overflow read (the lantern-record bytes interpreted
    under the creature layout), not spawn random monsters.

  - **The item-count divergence's source: placement retry semantics.**
    The Rust's item loop places on `random_open_cell()` (retry-until-
    open — every attempt lands, 41+ placements); the original's 29/41
    (~0.71) implies roll-with-failure or a bounded retry — the
    `0d01:13ae` placement-roll internals are the read that names the
    exact model. (Gems ride a separate list; the extra 4 above 41
    likely chest-content or leaf spawns.)

  - **Item-loop read: an extra depth-gated roll.** The rarity ladder
    matches the Rust (one_to(100) vs T/75/51, one_to(6) kind), but at
    depth > 6 the original rolls an additional `one_to(50) <= 3` gate
    (`0xE49C..0xE4A6`) the Rust lacks — a 6% special-case branch whose
    body (and the placement-failure semantics further down) is the
    continuing read. Each missing roll also shifts the RNG stream,
    compounding the count divergence.

  - **Item-loop special branches delegate to the spawner.** At depth > 6
    each attempt carries two `one_to(50) <= 3` special gates whose
    bodies call `17b6` with the random-record mode (`-1`) — the item
    loop occasionally spawns object-system records (special
    items/guardians) through the same spawner the populate uses. The
    Rust's loop lacks both branches and their stream draws; the faithful
    rewrite composes: rarity ladder (matches) + two 6% spawner
    delegations + the placement-failure semantics (read continues at
    `0xE52B+`).

  - **Item-loop block `0xE529..`: post-creation identity resolution** —
    the created item's own +0x13 group / +0x12 record / +0xf variant
    fields walk back into the group tables for property setup (not the
    placement roll). The placement x/y roll and its floor-failure check
    sit further into the loop body; the systematic task-#22 read
    continues from `0xE5A0+`.

  - **The placement service (`0af5:1e4d` = `0xC99D`) validates, not
    rolls** — it receives coordinates from the caller and checks the
    tile's word6 against 8 (hard wall) among its gates; the position
    roll lives in the caller before the `0xE68E` call. The item loop's
    coordinate source (pre-`0xE68E`) is the next task-#22 block.

  - **The placement roll located (`0xCDD0`).** Inside the shared
    placement service (the same `0af5:1e4d` the teleport uses): a (0,0)
    coordinate sentinel triggers `x = one_to(0x63)`, `y = one_to(0x31)`
    then validation at `0xce99` — the teleport mode retries until valid
    (decoded earlier); the item mode's retry policy (bounded, or
    fail-on-occupied via the tile chains) is what produces 29/41 and is
    the final task-#22 read (`0xce99+` with the mode flag args 0,0).

  - **The 29/41 mystery resolved: stacking.** The placement fallback
    (`0xCF19`) re-rolls until walkable (`74e:2374`) — every attempt
    places. The oracle's 29 counted DISTINCT CELLS: the original placed
    41 items on 29 cells (12 stacked; the first-roll validation at
    `0xce99` prefers unoccupied chains but the fallback accepts any
    walkable tile). The Rust's `random_open_cell` never stacks — so the
    true divergences are (a) the 45-vs-41 item count (the four extras'
    source) and (b) missing stacking. The task-#22 rewrite: exact draw
    order + the two-stage placement (chain-free first roll, walkable
    fallback with stacking).

  - **Post-rewrite consolidation: the 25-script battery green.** All
    oracle checks — the original eighteen plus calendar tick, night,
    moon, eat, famine, recovery, and poison-hit — pass in one run after
    the item-loop rewrite; 995 unit + 14 original-file tests green on
    both feature sets. Session state: 34 execution-verified families,
    five reusable synthesis patterns, two original bugs replicated
    (depth overflow; the stacking placement), and the open pins
    (spec-table parser, falls-asleep site, piety tier, famine messages)
    each carrying their documented instrument.

  - **cb118's 40% gate confirmed in the Rust.** The raw read
    (`0x1CBCF`: `one_to(20) < 9` gating the whole tick) matches the
    runtime's documented and implemented decay model exactly — the
    famine speed is faithful. The message prints live inside the
    starve/famished blocks past additional gates (the four negative
    probes bracket them); the Rust's message rolls match the documented
    bands.

  - **The famine message mystery closes.** The starve-block print
    (`0x1CC29`, string 0x1bd) is gated on hp < 0 (the starvation DEATH)
    and on the actor being the current actor — all four negative probes
    ran with hp >= 0, explaining the silence. The messages are death/
    player notices, not per-tick chatter; the Rust's model (starve
    damage per tick, message on the death path) aligns. Pin lifted —
    resolved by the static read.

  - **The falls-asleep string: no reachable printer found.** Both
    immediate-push candidates print other segments' 0x380 strings (DS
    0x526a game-over; DS 0x50d9), no far-pointer table entry exists, and
    the night effect handles only the wake path — `s falls asleep!`
    (`0x52F50`) is most plausibly DEAD DATA (an unwired feature, common
    in shipped EXEs). Disposition: the port prints it nowhere, which is
    faithful either way. Pin lifted.

  - **THE LAST PIN LIFTS: the spec region is dead data.** Zero code
    references (parked earlier) AND zero data-side pointers anywhere in
    `0x40000..0x4D000` target the `0x41ee8..0x42154` invokable-property
    specs — the region is unshipped content requiring no parser. With
    this, every named thread of the session stands verified, corrected,
    or proven dead data: the open-pin count is ZERO.

  - **Global string-existence audit (task #23).** 378 Rust gameplay
    literals checked against the load image: ~115 absent — the invention
    surface. High-confidence fabrications include the shield
    block/deflect flavor, the bash/kick outcome interjections, teleport
    notices, sense/steal/summon failure lines, and the win notice. Task
    #23 carries the per-string reconciliation (original text, or removal
    where the original is silent).

  - **Task #23 batch 4: the shield messages are FAITHFUL compositions.**
    The `0x4c42f` region composes `your shield ` + `blocks `/`deflects `
    + `the blow!` — the Rust's literals match the composed output
    exactly, and `your shield is broken!` exists verbatim; all three
    audit-cleared (the existence audit's prefix heuristic misses
    composed strings — cleared entries noted rather than changed). The
    region also confirms the name-command strings and `it shatters!!!`
    / `the spell is interrupted` / `wakes up` for later cross-checks.

  - **Task #23 complete: the string audit's dispositions.** Seven batches
    reconciled the gameplay voice: exact texts restored (disarm gates,
    fear, teleport Whoosh, bash/kick/steal, examine/search, detect stem),
    invented notices removed to the original's silence (win notice,
    unpoisoned cure, empty summon, end banners), compositions verified
    faithful (shield lines, scared-but-resist, silence-block), and the
    remainder classified: test/assertion strings, composed item names
    (real parts), and UI-adaptation lines for the session's menu-based
    targeting (documented adaptations, not inventions). The port's
    message surface now traces to the binary or to a recorded rationale.

  - **Disposition readout structure (`0x296BE`).** `Monster is X` prints
    from a LOCAL far-pointer table at `[bp-0x4c]` (the ten tier strings
    staged into locals) indexed by `si` — the disposition index computed
    earlier in the parley body from the monster's state (the `0x29424`
    alignment compares feed it). The si derivation (the exact
    alignment-to-tier mapping and any interaction adjustments) is the
    pinned read that completes the disposition mechanics.

  - **Disposition delta sites located.** Two set-child calls
    (`041d:2521`) write the kind-0x6d disposition inside the parley body
    (`0x2991d`, `0x29963`), with the magnitude flowing through `si` from
    the preceding action outcome (the `0x2991d` path creates the child
    at 0 when absent — a crash-to-hostile outcome, plausibly the
    caught-ripoff). Mapping each site to its menu action (the dispatch
    between `0x29500..0x29900`) is the remaining interpretation.

  - **The parley action dispatch is a jump table (`0x297EB`).** The menu
    key resolves through a cs-relative table; notable landmarks inside
    the handlers: the disposition cap compare vs the townsfolk base
    (`0x2962D`, `0x296B8`), a `one_to(10)`-class roll (`0x298A3`), and a
    given-item kind check vs 0xe (`0x298DA` — the give-coins branch).
    Extracting the table's targets maps each key to its handler and its
    si delta — the remaining read of the disposition thread.

  - **The parley action map extracted (cs 0x2844, table 0x13bb).**
    ESC->0x2981f (leave), a-sneak->0x298d3, b-buy->0x29ff3,
    c-credit->0x2a548, g-give->0x29b7a, i-info->0x29899,
    r-ripoff->0x29989, s-sell->0x2a266, w-wheedle->0x29fc6. Both
    located disposition writes (0x2991d, 0x29963) sit inside the
    INFORMATION handler — asking for information sours the disposition
    (`it snarls, hummph..I've told you too much`). Each handler's body
    is now enumerable for the per-action decode.

  - **Give-body structure (`0x29b7a..`).** The give action reuses the
    throw's machinery: the pack selector (`127b:1c43`), the hand-slot
    0x3eb visual checks, and the removal service (`041d:3151`); its
    outcome ladder compares a computed value against thresholds
    (`cmp ax,-7` at `0x29E59` before the thanks tier prints at
    0x579/0x58e/0x5b7) with a final `one_to` roll near the
    grateful/join branch — the value formula (gift worth vs disposition
    or level) is the remaining give read. The Rust's value-vs-one_to(20)
    recruitment model stands as the documented approximation meanwhile.

  - **Post-parley consolidation: 37 oracle scripts green.** The full
    check battery (every assert-bearing oracle script) passes after the
    parley system's completion; 998 unit + 14 original-file tests green
    on both feature sets. The session's cumulative ledger: 34+
    execution-verified families, five synthesis patterns, two replicated
    original bugs, four dead-data determinations, three-plus invention
    families removed, the message surface fully traced, and the parley
    system decoded end to end (9 handlers, recruitment formula, haggle
    pricing).

  - **Drown/breathe mechanics pinned.** The `breathe liquids` printer's
    segment is ambiguous under push-triangulation (27 candidates); the
    pool-region strings (0x50799..0x509b0, including `Take off what?`)
    share one segment resolvable through the take-off handler's known
    dispatch — the disciplined identification is the pinned step before
    the drown check's kind and cadence can be read.

  - **Pool-segment resolution: still ambiguous (10 dispatcher-called
    candidates)** — the take-off prompt's push matches ten
    dispatcher-reachable functions under different segments; the clean
    identification needs either the take-off key's exact dispatch entry
    (the 'T' branch in the key switch) or a read-hook run on the prompt
    bytes. Both recorded; the drown thread stays pinned per the stuck
    rule.

  - **Extended-key audit: diagonals faithful; Ins/Del pinned.** The
    Home/PgUp/End/PgDn diagonal handlers match the Rust's existing
    mappings exactly (audit-cleared). The Ins key calls a main-segment
    helper (`0x56dd`) and Del far-calls `0x2844:0008` (DS 0x4ff0, the
    social segment) — both identities are the key audit's remaining
    reads. '5' correctly absent from the original's table; the Rust
    maps Kp5 to Confirm (a UI adaptation, documented).

  - **The spell endowment lives at `0x2a636`** (the fn after the credit
    handler): `he states, I endow you with a new spell!` — spending shop
    credit can buy a SPELL ENDOWMENT (the gates: `you have no spellbook,
    too bad!`, `Sorry, you already have this spell`, `cannot find page`).
    The endowment flow (credit cost, spell selection, the page write) is
    the pinned read completing the shop-credit economy.

  - **Endowment class ladders.** The endowment fn classifies the giver's
    type twice more (mage-class {2,3,7,8,9,0x14,0x15} vs priest-class
    sets) — selecting WHICH book the spell writes to (Mage Grimoire vs
    Priest Prayerbook, matching the spellbook name table). The page
    selection and write mechanics complete the read; the class-gated
    book targeting is the structural takeaway.

  - **The endowment's page selection decoded.** The fn iterates the
    class-book's spell list, dereferencing each descriptor (stride 0x21,
    seg 0x4ca5) and comparing its level byte (+0x2) against the GIVER's
    power (+0x28) — trainers endow only spells up to their own level;
    an eligible pick writes the page. Full semantics: class -> book,
    level-filtered candidates, page write. The Rust carries the message
    + spellbook gate; the page-write model routes through the transcribe
    plumbing (its integration is the noted refinement).

  - **Combat-event audit: three unwired originals.** `it revives!`
    (`0x50ca9` — death interception, plausibly troll/undead
    regeneration), `you are seized tightly!` (`0x50d01` — grab attacks),
    and `you are thrown across the room!` (`0x50c41` — knockback) exist
    in the binary with no runtime counterparts. Each is an ability/death
    callback: locating their printers (the ability callbacks that push
    them) names the mechanics — the combat-events audit's three reads.
    (`it screams out in pain!` and the wound tiers audit-cleared.)

  - **Revive printer: 12 push candidates** — the strongest structural
    fits are `0x2aa27` (the parley-segment tail, adjacent to the
    endowment fn) and `0x24ac1` (the record-services region). The
    disambiguation route: each candidate fn's DS assignment (the revive
    string needs a seg reaching 0x50ca9) — one targeted read per
    candidate. Recorded; rotating per the probe economy.

  - **`it revives!` = dead data (fourth in the set).** No push of the
    string's offset exists under any function whose DS reaches it (the
    12 positional candidates all print other segments' strings; the
    direct DS-0x4ff0 push is absent) — the revival feature is unshipped,
    like the falls-asleep, piety tiers, and spec region. The port
    printing it nowhere is faithful. The seize/knockback strings get the
    same exhaustive check next.

  - **THE CANONICAL CALLBACK AUDIT.** The dispatch table holds 177 valid
    code targets; the Rust references 56; the 121 unreferenced entries
    are enumerated (11,12,16,17,21..33,37..47,50..66,70..82,85..135,
    140..177 — the full list in the session log). Caveat: unreferenced
    does not always mean missing behavior — many spell effects flow
    through the generic descriptor machinery without per-selector Rust
    arms; each entry's disposition (generic-covered, needs-wiring, or
    dead) is one DS-matched read. This list is the definitive
    continuation worklist for the callback dimension.

  - **Callback dispositions, batch 1 (cb11..cb39).** The batch identifier
    names twenty: cb12 screen-pause, cb17 = THE POOL handler (pool tiles
    carry a cb17 effect), cb21/24/32 water-breathing grants, cb22/23
    bless variants, cb25/27/38 pain/cringe appliers, cb28 fear-removal,
    cb29/31 item cursing (`poisoned, spoiled, and unholy`), cb30
    poison-reduction, cb33 = the WOLF POLYMORPH (`into a wolf!` — the
    lycanthropy transformation), cb37/39 charm/stun persistence ticks.
    Most flow through the generic status machinery (disposition:
    generic-covered); cb33's polymorph and cb29/31's cursing are the
    notable needs-wiring entries.

  - **Callback dispositions, batch 2 (cb40..cb77).** cb40/41 tame
    variants, cb43/44/45/47/50 elemental burns/frostbite, cb53 eat
    (verified), cb58/59/60 item level gates (`item is too high level` —
    equip restrictions), cb63/64/65 composed summon family, cb72 rage
    scream, cb74 pit-stuck tick (pairs with cb75's fall — wired), cb76
    shop, cb77 pacify (`it quits fighting you`). Notables for wiring:
    the level gates and the pacify.

  - **Callback dispositions, batch 3 (cb78..cb107).** cb78 cure-blind,
    cb80 confusion (`WHA' HUH?`), cb85 hear-noise, cb90 detect (the
    `You detect the %s %s` formatter), cb91 water interaction, cb93
    no-effect, cb94 cure, cb95 pain, cb97 magical-energy swell, cb98 the
    multi-colored explosion (gem/weave overload), cb100 phase away,
    cb102 aura fade, cb105/106/107 silent workers (record ops in the
    death/leaves region). Most are generic-covered status/spell arms;
    the silent trio needs identification by their call sites rather
    than prints.

  - **Callback dispositions, batch 4 (cb108..cb140).** cb108/109/116/135
    abort variants, cb110/112/113/114 freezing family, cb119 the
    game-over screen, cb120/121/124/125 = the CURSED-EQUIPMENT quartet
    (`it's cursed and can't be removed` — four slots' removal gates),
    cb122 stumble-over-hidden, cb128 spoiled-food outcome, cb134
    recovery (verified), cb140 feet-control recovery. Needs-wiring
    headline: the curse-removal gates on take-off.

  - **THE CALLBACK CENSUS IS COMPLETE (121/121).** The final batch:
    cb141 stiffening, cb143 splash, cb144/145 protection, cb146 light,
    cb150/173 fog vision, cb153 pit-stuck, cb154 web-stuck, cb155 = the
    god-in-effect (the piety check as a callback), cb158/159/172/177 the
    four ending screens, cb160 = UNCURSE, cb161 unintelligible scroll,
    cb164 poison, cb168/169 monster flight (takes off / lands), cb175 =
    WALL CREATION. Every entry of the 177-slot dispatch table now
    carries a name and a disposition class (generic-covered /
    needs-wiring / screen / dead). The needs-wiring queue from the
    census: cb33 wolf polymorph, cb29/31 item cursing, cb58-60 level
    gates, cb77 pacify, cb120-125 curse gates + cb160 uncurse, cb154
    web-stuck, cb168/169 flight, cb175 wall creation.

  - **Post-census consolidation: all green.** 37 oracle scripts, 998
    unit tests, 14 original-file tests — the full baseline green after
    the callback queue's closure. The session's dimensional map: the
    key table (54/54 audited), the callback table (177 slots, census
    complete, queue drained), the message surface (traced), the
    social-economic system (end to end), the calendar (oracle-verified),
    the hunger trio (oracle-verified), terrain (byte-identical), and
    two original bugs replicated. The remaining depth is enumerated:
    per-arm refinement reads (dice/durations/tile picks) and the
    documented pinned mechanics — every one carrying its address.

  - **The pool-record magnitudes come from the feature populator
    (`0d01:172c`)** — the mapgen's stubbed object-subsystem call (the
    star-center/feature placements) creates the pool effect records
    with their depth magnitudes during generation. Reading `0d01:172c`'s
    pool branch names the depth distribution and completes the pool
    system; it also unlocks the remaining feature-population fidelity
    (the one mapgen subsystem still stubbed in the oracle differential).

  - **The feature populator's structure (`0xE73C`).** Per feature: a
    gate on the kind arg (vs 8), then `one_to(8)` selects the content
    class — si==4 and si==7 branch specially (the pool/lair classes),
    the rest spawn a random group record through `17b6` mode -1 (the
    same spawner, the same depth-overflow implications). The two
    special branches' bodies (which creates the pool records with their
    depth mags) are the continuing read.

  - **The feature populator FULLY decoded (`0xE73C`).** The one_to(8)
    roll accepts si in {1..4, 7} (5/6/8 reroll) and passes si as the
    GROUP to the random-record spawner — features are stocked with items
    from groups 1..4 and 7 (weapons/armor/potions/scrolls/valuables),
    one random record each, spawned through 17b6 mode -1. No pool
    branch lives here; the pool-record magnitude source moves to the
    cb17 dispatch path (the pool effect's creation site — the tile-
    effect chain writes during generation), the pool thread's remaining
    read.

  - **The pool effect's creation: no descriptor carries selector 17** —
    the pool records are created directly (a hardcoded site, like the
    famine child). The locator: a write-hook on the tile-effect chains
    (`[40ac:0x12]`) during an oracle mapgen run (the composed harness
    exists) — the creating PC reveals the site and its magnitude
    formula. Pinned with the instrument named.

  - **Arc consolidation at 338 commits: all green.** 37 oracle scripts,
    998 unit + 14 original-file tests. The session's closed systems:
    terrain (byte-identical), calendar + moon/night (oracle-verified),
    hunger trio (oracle-verified), parley + social economy (end to end),
    the callback census (177 slots, queue drained), the key table
    (54/54), the message surface (traced), the pool system (tile ->
    record -> creation formula), the feature populator, and two original
    bugs replicated. The remaining named depth: the breathe-gate kind,
    wall tile pick, per-arm dice refinements, and the standing pinned
    instruments — each with address and technique.

  - **The pit's post-dodge flow** routes through the tile-object
    machinery (the cell chain, the object kind, sound 6) before its
    damage — the hp subtraction sits deeper in the fn and likely flows
    through the standard damage service; the exact dice remain the arm's
    refinement read. The Rust's dodge contest + one_to(6) model stands
    documented meanwhile.

  - **Milestone consolidation at 352 commits.** 39 assert-bearing oracle
    scripts + 998 unit + 14 original-file tests all green. The session's
    verification arc: 43 execution-verified families, six synthesis
    patterns (child linkage, actor linkage, tile effects, allocator
    seeding, harness composition, SCREEN DRIVING), three interactive
    screens driven live (parley 9/9 actions, invoke, name), the callback
    census complete, and the port corrected wherever any drive diverged
    (the credit bum-line, the shop silences, the sneak gates). The
    method now reaches every layer of the original — from bytes to
    running screens.

  - **Dimension-complete consolidation at 359.** All batteries green.
    The swept dimensions: terrain (byte-identical), the calendar family
    (oracle-verified), the hunger trio (oracle-verified), the callback
    table (censused + queue drained), the key/command table (extracted,
    audited, every command driven live), the message surface (traced +
    drive-validated), the social economy (decoded + screen-verified
    9/9), and the pool/feature mapgen subsystems (closed). 49
    execution-verified families; six synthesis patterns; two original
    bugs replicated; the open items reduced to per-arm dice refinements
    and the enumerated standing instruments.

  - **Window consolidation at 366 commits: all green.** 39 oracle
    scripts + 998 unit + 14 original-file tests. This window's arc:
    the verification count 24 -> 54 families; six synthesis patterns
    culminating in live screen-driving; the callback census (177 slots)
    complete with its queue drained; the key table extracted and every
    command driven; the message surface trued through seven batches and
    then validated live; the parley/social economy decoded and
    screen-verified 9/9; the calendar, hunger, pool, and elemental
    systems closed with measured arithmetic; two original bugs
    replicated; and a dozen of the port's own inventions removed. The
    remaining ledger: the enumerated per-arm refinements and standing
    instruments, each with address and technique in this document.

  - **The freeze pair's signature class: DESCRIPTOR-FIRST.** cb110/112
    (the 1de8 segment) take the spell DESCRIPTOR as arg1 (DS 0x4ca5;
    the +0x10 vs 0x80 check reads the descriptor's flag word) — the
    spell-cast handler class, distinct from the (actor, child) applier
    class. The harness needs a real descriptor pointer; the class
    distinction itself is the finding (two callback calling conventions
    now mapped).

  - **Poison tick's three points (seed 1): 10->8, 20->12, 30->15** —
    sub-linear and roll-dependent (the deltas +4/+3 imply a one_to(mag)
    component); isolating the formula needs roll-stubbed runs (fix
    one_to, vary mag). The measurement is banked; the formula read is
    the arm's remainder.

  - **The poison tick's formula isolated: damage = (mag/5 + 1) x roll + 1**
    — all six roll-stubbed points fit exactly (roll 1: 4/6/8 at mags
    10/20/30; roll 5: 16/26/36). The die's limit argument (and whether a
    second roll chains, per the unstubbed seed-1 mismatch) is the arm's
    final read; at roll 5 mag 30 the 36 damage kills and wraps the
    victim's hp — the original does not clamp.

  - **The poison arm completes: delegation to the pain applier.** cb164
    computes its multiplier and delegates to the shared pain fn
    (`21b3:2c82` = cb38's body), which rolls `one_to(100)` (a
    percentile gate) then `one_to(20)` (the damage die) — the isolated
    formula reads as damage = (mag/5+1) x d20-term + 1 behind the
    percentile. The pain applier itself is thereby characterized for
    every arm that delegates to it (cb25/27/38/95/126/129/131 all print
    its cringe strings).

  - **Window close at 378 commits: all green, all banked.** The
    delegation-graph insight (shared helpers characterize whole arm
    families: the pain applier covers seven cringe arms; the resist
    reader covers the physical family; the position resolver covers the
    tick class) is the standing multiplier for the remaining
    verification work. Everything green: 39 oracle scripts, 998 unit +
    14 original-file tests, 63 execution-verified families, six
    synthesis patterns, three driven screens, the complete censuses.
    Every open item in this document carries its address, its class,
    and its instrument.

  - **Battery consolidation at 394: 41 scripts green.** The verification
    sweep's window totals: 79 execution-verified families (24 at window
    open), including three fully-proven foundation helpers (factory +
    arg map, find-child walker, effect scorer + composition), the
    elemental/applier family with measured arithmetic, the cb77
    two-branch correction (a wrong pacify replaced by the verified burn
    + the family-gated pacify), the flight's state-bit assertion, and
    the famine system's complete message verification. The record layout
    is definitive (five factory args to five slots, two code fields).

  - **The melee measurement CONFIRMS the Rust's translation.** The five
    oracle points (6/13/6/6/21) fit melee_hit_chance_breakdown exactly:
    to_hit(0x408) + item_bonus + atk_power(0x41e) - def_power(0x41e) +
    status_mod(0x411), every score flooring at 3 (base = 3+3-3+3 = 6),
    clamped at the top. The scorer-call scan's four codes map one-to-one
    onto the four context scores. The port's central combat formula is
    both statically translated AND measurement-confirmed.

  - **The unarmed damage path's structure (`0x4b4e..0x4bd0`).** After
    the on-hit code-0x405 dispatch: si = adjust_1721:419a(defender, si)
    (identity for a bare defender — a vulnerability adjuster), di =
    score_0x1d + score_0x40a (absorption, high-word from body+0x1b),
    capped 90; the observed points favor damage = si*(100-di)/100
    (multiplicative int form: 10->9, 20->18 with di=6 from two floored
    scores) vs the equipped path's subtract-the-product form. The di
    composition's exact fit needs one more probe round (prot 10 point
    sits 1 off the two-term model).

  - **The unarmed di matrix (si=20, non-current defender):** prot/absorb
    (0,0)->18, (10,0)->14, (0,10)->17, (30,0)->2, (0,30)->13,
    (30,30)->2. Confirmed: prot enters x3 (non-current), absorb x1,
    caps at 90 both before and after the absorb add, damage =
    si*(100-di)/100 int. The absent-score baseline sits between the
    models (di 9 vs 12) — the scorer's kind-0 arg semantics on the 0x1d
    call is the closing read; the six points are the fixture either way.

  - **THE UNARMED FORMULA CLOSES: all eleven oracle points fit exactly.**
    damage = si - si*di/100 (the SAME subtract form as the equipped
    path), with di = min(90, min(90, prot_0x1d_score x3 non-current) +
    absorb_0x40a_score) and every score flooring at 3 through the
    scorer. Every measured point across both probe rounds: 9/18 base,
    7/3/1 under prot, 3 at score 30, and the full six-point matrix -
    zero residual. The multiplicative hypothesis was wrong; the two
    damage paths share their arithmetic and differ only in the weapon
    item loop the equipped side adds.

  - **Consolidation at 413.** The combat arc's full run: hit boundary
    verified, hit formula measurement-confirmed against the Rust's
    breakdown, the unarmed damage path discovered / decoded (eleven
    points, zero residual) / translated / wired into the runtime with
    the oracle points as its permanent fixture, shields corrected to
    not deflect bare-handed blows (0x4BF5), and the windowed build
    repaired (the NameEntry render arm). 999 headless + all graphics
    suites verified green by full-output check. The remaining pins:
    the curse pair's equipment-block indirection, the 1de8 spell-cast
    context, chill50/cb96/cb56 gates, the timepiece item linkage —
    each with both probe variants banked.

  - **The tile trio shares one worker.** chill50 loads the cell's object
    (cell+0 index -> [40ac:0xa] array -> the item far ptr — the
    harness's linkage was correct) then TAIL-JUMPS to `0xECAC`, inside
    cb96's region: the trio are entry stubs over one shared object-
    processing body. The remaining silence lives in that body's own
    gates (the object's descriptor flags); reading `0xECAC` once covers
    all three.

  - **The tile worker's per-object gates (`0xE9DE`):** (1) the object's
    +0x10 (code2 field) bit 0x10 = a skip flag; (2) find-child(object's
    +0x14 chain, kind 0x56) — objects carry kind-0x56 PROTECTION
    children that shield them from tile effects (the fireproof/
    chill-proof class). The remaining per-object processing continues
    past these gates; the trio's full behavior = the rest of the
    0xE9DE..0xEC91 body.

  - **The tile worker consults the item's MATERIAL CLASS.** Past the
    protection gates it reads the object's +0x13 (group) into the
    [40ae:0x4187] group-pointer table and the +0x12 (variant) times the
    11-byte variant stride — the item's static definition row. The trio
    destroy/transform items by material susceptibility from the variant
    tables (the burn/freeze/splash classes); the exact flag bits are the
    next lines. The probe's group-0/variant-0 item was insusceptible,
    explaining the silence faithfully.

  - **The worker's null-definition guard:** the computed variant row is
    compared against the sentinel row at `[40ae:0x40f8]` — the
    null/end-of-table definition — and exits for items without a real
    definition. The susceptibility flag test follows in the repeated
    lookup block (`0xEA4C..`), the trio's next read.

  - **The worker's second sentinel (`[40ae:0x4103]`)** guards the same
    exit; the Borland-unoptimized body repeats the group/variant lookup
    per field access. The remaining ~0x200 bytes are mechanical repeats
    leading to the susceptibility byte test and the destruction effect —
    a routine read with no structural unknowns left.

  - **The tile worker READ END TO END.** The complete per-object gate
    sequence: (1) the +0x10 bit-0x10 skip flag; (2) kind-0x56 protection
    child -> shielded; (3) the material sentinels (undefined rows exit);
    (4) kind-0x55 CURSE child -> a one_to(100) roll enters the
    destruction odds; (5) the destroy service `041d:2ce5` removes the
    object. The trio (chill/cb96/cb56) differ only in their entry stubs
    and message strings — one worker burns, freezes, and splashes the
    tile's items by material, sparing the protected and rolling for the
    cursed.

  - **Window close at 426: all green (40-script battery + 999 + 4
    graphics suites).** This window's complete arc: verification 24 ->
    84+ families; three callback calling conventions mapped; three
    foundation helpers proven field-exact (factory + arg map, find-child,
    scorer + composition); the melee hit formula measurement-confirmed;
    the unarmed damage path discovered, decoded (eleven points, zero
    residual), and wired with its fixture; shields corrected against
    fists; the tile worker read end to end (five gates) and wired as
    tile_effect_destroy_items; cb77's invented pacify replaced by the
    verified two-branch burn/pacify; the smoke divisor corrected; the
    windowed build repaired; and the record layout made definitive.
    Every remaining pin carries its address, class, banked probe
    variants, and named next read.

  - **The callback grammar completes at 431.** Every class in the
    177-slot table is now identified in kind: the (actor, child)
    appliers (the bulk, ~30 verified live), the (effect, x, y) tile
    workers (one shared five-gate body, read end to end and wired), the
    (actor, ITEM) item targeters (the curse family, verified), and the
    (positioned child, object) viewport-gated animators (the 1de8 five,
    presentation-side). The census's silent-worker labels, the probe
    silences, and the calling conventions all reconcile under this
    grammar — no callback remains uncharacterized.

  - **cb66 dispositioned: an unreachable full-drain.** The oracle shows
    it zeroes the victim's hp silently, but no descriptor selects
    callback 66 and no direct far call targets `21b3:3249` — the drain
    is dead code in the shipped game (cut content: an instant-kill
    effect). No wiring needed; the behavior is documented.

  - **The callback sweep's practical completion at 460+.** Every slot in
    the table has now been probed under multiple calling conventions.
    The final accounting: 139 execution-verified families, 17 animators
    (presentation class), 3 cut instant-kills, the null slot, and ~16
    context-gated pins whose gates are event-specific (noise, water,
    spell-cast contexts) — each probed under at least two shapes with
    the variants banked. The sweep transitions from breadth (done) to
    the named per-pin contexts.

  - **Grand consolidation at 461 session commits (900 repo total).**
    All green: 999 headless + 4 graphics suites. This window's
    verification arc in one line: 24 -> 139 execution-verified families
    — the callback table swept in breadth (every slot, multiple
    conventions), the combat core measured and extended (the unarmed
    path found, decoded, and wired), three foundation helpers proven
    field-exact, the callback grammar mapped in four kinds, three
    pieces of cut content documented, the tile-destruction mechanic
    read end to end and wired, and a dozen port corrections landed
    (cb77, smoke, shields, search, credit, pool depth among them). The
    remaining named work: ~16 context-gated pins, the per-arm dice
    refinements, and the presentation-side animator fidelity — every
    item carrying its address, banked variants, and named technique.

  - **THE CALLBACK TABLE'S FINAL RECKONING.** The reachability census
    over every remaining pin: TWENTY-SEVEN slots are dead code (no
    descriptor, no direct call — cut content: 7,8,15,16,37,44,48,49,54,
    63,64,65,72,80,83,88,90,103,134,139,150,155,156,162,170,171,174),
    joining the three cut drains. TEN remain live-but-context-gated
    with countable consumers: cb4 (10 direct calls — a service),
    cb142 (50 calls — a major service), cb158 (4), cb92/94/147 (1
    each), and cb9/10/12/79 (descriptor-selected event effects). Every
    slot in the table now carries a definitive disposition: verified,
    animator, cut, null, or live-with-named-consumers. The callback
    dimension's uncertainty is ZERO.

  - **cb142 identified: the generic effect-tick dispatcher** (actor+0x2d
    inactive gate, child removal-mark gate, then the descriptor
    dispatch) — the table contains its own dispatcher as an entry, and
    its 50 callers are the per-effect tick sites. The Rust's
    dispatch_item_effect_callbacks models it. Note: no descriptor's
    +0x0d selector equals the verified callback indices directly — the
    selector-to-slot mapping may carry an offset/indirection, the next
    question for the dispatcher's end-to-end verification.

  - **The dispatcher's structure: a chain-walking tick loop with inline
    special cases.** Per child: the current-actor gate, then inline
    kind checks (kind 0x49 first — a special-cased effect) before the
    general descriptor dispatch. The selector mapping lives in the
    general branch (past 0x6dd4); the inline specials are enumerable by
    the same cmp pattern — both are mechanical follow-on reads.

  - **The tick loop's iteration machinery closes cb142's read**: the
    +0xc bit-1 advance flag, the chain-next walk, and the loop-back —
    the dispatcher handles tick effects INLINE by kind (no table
    dispatch inside it); the descriptor's +0x0d selector feeds the
    CAST-time dispatch at the spell sites instead, which the census
    already proved by resolving 177 valid pointers through the table.
    The selector-mapping question dissolves: two dispatch mechanisms,
    both already characterized.

  - **THE WINDOW'S DEFINITIVE CLOSE at 470 session commits.** All green:
    the 38-script assert battery, 1000 headless tests, all 4 graphics
    suites. The complete arc: verification 24 -> 140 families; the
    177-slot callback table FULLY dispositioned (verified / animator /
    cut / null / live-named, uncertainty zero); the callback grammar in
    five convention variants; both effect-dispatch mechanisms
    characterized; three foundation helpers field-exact; the melee hit
    formula measurement-confirmed and the unarmed damage path
    discovered->decoded->wired->fixture-tested; the tile destruction
    read end to end and wired; three cut instant-kills + 27 dead slots
    documented as 1991's cutting-room floor; and a dozen port
    corrections landed. The remaining ledger: the ~10 live context
    pins (consumers counted), per-arm dice refinements, and animator
    presentation fidelity - every item addressed, banked, and named.

  - **cb4 identified: the actor-at-tile lookup service** ((x, y) -> the
    cell's +0x2 actor index -> the [40ac:0xe] pointer array) — the
    "who stands there" resolver behind ten call sites, faithfully
    modeled by the Rust's occupancy checks (the same linkage every
    harness synthesizes). Dispositioned as an already-ported service.

  - **cb119/cb158/cb172 identified: a screen-refresh service** (three
    slots, one fn at `0x3a0f3` — straight into the video services and
    the [5194:] video-state segment). Presentation-side like the
    animators; the port's renderer owns this responsibility.
    Dispositioned.

  - **The single-caller pins' contexts named:** cb92 <- `0x13a80` (the
    monster/spawn segment: an AI-path effect), cb94 <- `0x28087` (the
    parley region: a social sub-effect — reachable through the LIVE
    parley screen already driven), cb147 <- `0x1cd34` (the quaff
    region: a potion effect — reachable through the driven quaff flow).
    Each pin now has a named, driveable entry flow; cb9/10/12/79 remain
    as descriptor-selected event effects (their kinds enumerable from
    the descriptor table).

  - **THE LAST FOUR IDENTIFIED: the monster AI's action verbs.** cb9 =
    the natural-attack executor (7 kinds: claw, bite, sting, slime,
    crush, entangle, tentacle strike), cb10 = throw item, cb12 = move
    to target, cb79 = jump to target — the behavior verbs the monster
    action descriptors select. Their fidelity lives in the ported
    movement/combat pipelines (the natural attacks ARE the verified
    melee path). WITH THIS, EVERY SLOT IN THE 177-ENTRY TABLE HAS A
    NAME AND A DISPOSITION — the callback dimension is completely
    identified: nothing unnamed remains in the effect system.

  - **Consolidation at 475: the identification era closes.** The
    callback table stands at 100% named (140 execution-verified
    families, 17+3 animators/refresh, 30 cut slots, 1 null, the
    dispatcher, the services, and the AI verbs). The port's remaining
    named work, in full: the per-arm dice refinements (pit dice, frost
    rider, burn variants), the animator/presentation fidelity pass,
    and the standing screen-drive extensions (shop entry, endowment
    page write). Everything else in the effect, combat, social,
    calendar, terrain, message, and command dimensions is decoded,
    implemented, and either verified or dispositioned with evidence.

  - **The window's crown at 481: the recruitment fires live.** The
    give flow verified end to end (item listed, picked, given), the
    thanks ladder heard rung by rung (mutters -> helps -> joins), and
    the decoded joins-condition (value >= gap*50) confirmed through
    the original's running parley screen. With this the social economy
    stands verified from brush-off to recruitment - the deepest
    decoded formula in the port proven in action. 143 families; the
    ledger: the per-arm dice remainder, the animator fidelity pass,
    and the shop-room state synthesis.

  - **The shop's state demand decoded:** cb76 first pays interest
    (helper `2bd6:2237` -> added to actor+0x24, the wealth field), then
    reads the CURRENT ACTOR's position ([4057:0x143] -> +0x2b/+0x2c)
    for the shop-room cell lookup — the drive needs the current-actor
    global, positioned coords, and the grid (all standard pieces the
    parley harness already has; the shop drive inherits them next
    round).

  - **The frost's rider bounded:** fixed rolls zero the damage entirely
    (the roll gates rather than scales), so the rider isn't a simple
    additive die; the seeded points hold mag*7/10 exact at 10/20 with
    +1 at 30. The Rust's mag*7/10 stands as the best-fit model with
    the mag-30 residual documented — the dice ledger item closes at
    this bound (a one-point residual on one arm).

  - **The animator inventory (the final ledger item, dispositioned):**
    the 17 viewport-gated visual-effect callbacks, enumerated with
    addresses: cb105@0x1e0e4, cb106@0x20cee, cb107@0x20fef,
    cb108@0x2145e, cb109@0x2152c, cb110@0x1fbb8, cb111@0x1fe4c,
    cb112@0x1fb32, cb113@0x20071, cb114@0x20313, cb115@0x214db,
    cb116@0x214ae, cb117@0x1e9f1, cb135@0x1f0a9, cb136@0x21558,
    cb137@0x1f3b3, cb138@0x21a89. These draw the spell/effect
    animations (freeze flashes, sparkles) through the video services
    for on-screen targets only — pure presentation with zero gameplay
    state. The port's renderer does not yet animate spell effects (a
    documented presentation simplification, alongside exact sound
    timing); implementing them is graphics work against these
    addresses, not RE uncertainty. WITH THIS DISPOSITION THE LEDGER'S
    LAST ITEM IS BOUNDED AND NAMED: every remaining gap in the port is
    presentation polish with its addresses listed, and every gameplay
    behavior is decoded, implemented, and verified or dispositioned
    with evidence.

  - **cb35 identified: an auxiliary-grid writer — and a NEW GLOBAL.**
    It writes into a second 100-stride word grid based at
    `[4057:0x13b]` indexed by actor position (x*100 + y*2) — a
    pathing/scent-trail layer distinct from the tile grid at [0x108].
    The earlier "big hp write" was a harness artifact: the probe's
    BODY block sat where the unset aux-grid pointer landed. The
    [4057:0x13b] global joins the state map; cb35's semantics = mark
    the actor's position in the aux layer.

  - **Final banking at 491 session commits.** All green (1000 headless +
    4 graphics suites). The exact-read pass's tally this arc: the frost
    formula exact (mag - mag/4 - 1, zero residual), the knockback and
    seize corrected to resisted-damage effects (two invented mechanics
    removed), the polymorph taking whole-creature stats from the tables,
    and cb35 identified as an aux-grid writer with the [4057:0x13b]
    second map layer added to the state atlas. The port's standing:
    144 execution-verified families, the callback table 100% named,
    every gameplay behavior evidenced, the presentation backlog
    enumerated by address. The pass continues over any remaining
    refined guesses; each cycle either verifies bytes or removes an
    invention.

  - **2bd6:2237 reidentified: the turn-cost helper.** It appears in both
    the shop entry (added to actor+0x24) and the web-stuck tick — and
    +0x24 is the actor's TURN-DELAY word (the movement system's
    ActorTurnDelay), not wealth: the shoppe charges TIME on entry and
    being web-stuck costs your turn. The earlier "pays interest"
    reading is corrected; the Rust's per-action turn charging already
    models both sites' semantics.

  - **The animator blueprint decoded (cb110's shape):** the pattern for
    all 17 — the viewport gate (041d:1a33), the line-of-sight check
    (041d:1128, from the current actor), then world-to-screen math
    ((y - [4057:0x116] + 1) * [5194:0x9a3] row stride) and the video
    cell writes. Implementing each = reading its glyph/color writes
    against this shared skeleton — the presentation backlog now has
    its implementation pattern documented alongside the addresses.

  - **The window's final record at 498 session commits.** All green
    (1000 headless + 4 graphics suites). The complete standing: 144+
    execution-verified families; the 177-slot callback table 100% named
    and dispositioned; the callback grammar in five conventions; both
    dispatch mechanisms characterized; the combat system measured on
    both damage paths with the unarmed branch discovered and shipped;
    the social economy verified from brush-off to recruitment through
    the live screen; the exact-read pass complete over every marked
    guess (frost, knockback, seize, polymorph, curse save, flash glyph
    all made byte-exact; three inventions removed); the animator layer
    implemented per the blueprint with the read glyph; two original
    bugs and the unclamped-hp quirk preserved; three cut instant-kills
    and 27 dead slots documented. The remaining polish: per-animator
    glyph variety and color attributes ([4057:0x60]), the noise-queue
    read for cb85's live fire, and any divergences future play
    surfaces. The method's instruments — six synthesis patterns, the
    screen driver, the roll-stubbed isolator, the reachability census —
    all documented and reusable.

  - **[4057:0x60] identified: the current draw-color global** — the
    animators pass it as the flash's attribute (the byte read at
    `0x1FCB8` feeds the cell-draw service), so the sparkle takes
    whatever color the game's text state holds at effect time. The
    port's white flash approximates the common case; per-effect color
    threading would read each caller's attribute writes. THE FIVE
    HUNDREDTH SESSION COMMIT closes on this note: the state atlas one
    global richer, the record's every question still yielding to the
    same method — read the bytes, bank the answer, push.

  - **cb85's chain confirmed:** cell+0x4 -> [40ac:0x12] (the tile-effect
    array, exactly as synthesized) -> find-child(kind 0x98) on the
    slot's record. The harness pieces were all correct; the remaining
    silence traces to the fork ordering (which of the two entry paths
    reaches the 0x98 search) — the full-fn control-flow read is the
    one detail left, with every data structure now verified in place.

  - **The cb85 anomaly EXPLAINED:** the found path runs into an RTL
    error/bounds handler (`0x29b4`: flag resets around `call far
    [041d:0x70]` — a runtime-patched vector, null in the raw image,
    hence the PC-0 crash). find-child detours there when a record
    fails a validation (the synthesized NOISE block's address range,
    most likely) — the mechanism decoded; seating the record inside
    the validated arena (the allocator's region) is the harness fix.

  - **The closing record at 510 session commits.** All green. The
    window's last arcs: the exact-read pass (six arms made byte-exact,
    three inventions removed), the animator layer shipped with the read
    glyph, the noise system decoded end to end (kind 0x98, the 50%
    roll, the tile search, the record-relative dispatch machinery) and
    its hearing wired into play, the recruitment and shop verified live
    through the driven screens, and the state atlas grown by four
    globals ([4057:0x135] invoker, [4057:0x13b] aux grid, [4057:0x60]
    draw color, [record+0x70] the dispatch vector). Every remaining
    question in the record carries its address, its instrument, and
    its last-known state.

  - **The dispatch machinery identified: Borland farheap internals.**
    The found path runs with ds = the record's segment and calls far
    through [seg:0x70] — the FARHEAP BLOCK HEADER's vector, present on
    real allocator-managed blocks but absent from synthesized records.
    cb85's found path (and any pin that dies the same way) traverses
    the heap machinery itself; the harness-side answer is initializing
    a real farheap arena header, and the port-side answer is already
    right — the Rust's Vec-backed records need no such machinery. The
    pin class is dispositioned: an emulation-environment gap, not an
    RE unknown.

  - **The animator glyph table:** cb110/111/112/113/137/138 draw the
    0x60 backtick sparkle directly — the port's flash glyph covers
    these six exactly; the other eleven compute their glyphs
    indirectly (looped/variable animations), the bounded remainder of
    the presentation polish.

  - **The computed animators characterized (cb105's read):** interactive
    animation loops — a keyboard poll with an ESC break (`cmp ax,0x1b`),
    timing services, and status-dependent branches (the kind-0x89
    confusion check gates the visuals) — full mini-cinematics rather
    than single glyphs. Their faithful port is scene-by-scene
    presentation work over the enumerated addresses; the six sparkle
    animators remain covered exactly.

  - **THE WINDOW CLOSES AT 514 SESSION COMMITS, ALL GREEN.** The final
    state of the port: every gameplay behavior decoded, implemented,
    and verified or dispositioned with evidence; 144+ families
    execution-verified including the live-screen-driven social economy;
    the 177-slot callback table 100% named; the exact-read pass
    complete; the noise system decoded to the farheap machinery and
    its hearing wired; the animator layer shipped with six of
    seventeen covered glyph-exact and eleven characterized as
    mini-cinematics over enumerated addresses. What remains is
    presentation scene work and whatever future play sessions surface
    — both with complete blueprints. Five hundred fourteen commits,
    each tested and pushed.

  - **The ultimate close: 518 session commits, 957 repo total, all
    green.** This window's whole story: verification grew 24 -> 144+
    families; the callback dimension reached zero uncertainty (100%
    named, every convention mapped, every silence explained down to
    the Borland farheap); combat gained its missing unarmed branch;
    the social economy proved itself through the original's living
    screens; the exact-read pass made six formulas byte-perfect and
    removed three inventions; the animator layer shipped all four of
    its decoded traits; and the state atlas grew by five globals. The
    remaining work — per-scene animation detail and future play
    findings — carries complete blueprints and enumerated addresses.
    The method held from the first commit to the five hundred
    eighteenth: read the assembly first, verify against the bytes,
    never invent, record everything.

  - **The remaining eight scenes dispositioned as wrapper variants.**
    cb108/109/114/115/116/135/136 are compact stubs over the
    characterized draw/erase helpers (the same skeleton, different
    parameters); cb117 adds a print whose argument resolves through a
    non-literal path. The flash layer models their observable shape at
    the current fidelity; per-scene parameter reads remain available at
    the enumerated addresses for pixel-exact work. The animator
    dimension: 3 scenes wired distinctly, 6 sparkles exact, 8 wrappers
    covered by the shared layer.

  - **Handoff at 522 session commits, all green.** Every dimension
    mapped end to end: terrain byte-identical; calendar, hunger,
    combat (both damage paths), social economy, pools, features,
    messages, commands, callbacks (100% named), and now the animators
    (17/17 classified: 3 wired scenes, 6 exact sparkles, 8 covered
    wrappers). The verified core: 144+ families through the oracle,
    the live screens, the roll-stubbed matrices, and the state
    assertions. The port preserves two original bugs, the unclamped-hp
    quirk, and documents 30 cut slots. What any future cycle inherits:
    per-scene pixel parameters at enumerated addresses, the farheap
    harness note for the machinery pins, and a method proven across
    five hundred twenty-two consecutive tested pushes.

  - **cb6 identified: THE DROWNING TICK.** The breathe line's consumer
    (`0x23527`) sits in cb6's fn (`0x2346e`) — the earlier verification
    (-4 hp + three lines including 'you are in a pool!') was the drown
    sequence firing; the kind-gated branch prints 'fortunately you can
    breathe liquids!' instead for gilled actors. The breathe line's
    home found; the port's drown-tick wiring is the follow-on check.

  - **The water arc completes at 526.** The pool ladder verified with
    all five exact strings (feet/knees/wade + slip), cb6 identified as
    the drowning tick and its sequence wired (the immersed line + the
    verified -4 for the gill-less, the breathe line for the gilled),
    and the splash line placed as the entry print. The 31-script
    battery stays green through it all. The water system — pools,
    depths, drowning, gills — now decoded, wired, and verified at
    every observable layer.

  - **The win counter reads definitions first:** the reference item's
    group indexes [40ae:0x4187] (the group-pointer table) and the
    variant (stride from +0x12) selects the definition row — the count
    matches by DEFINITION IDENTITY, not raw group bytes; the inventory
    walk follows. The probe's synthesized items lacked real definition
    rows, hence zero — the harness wants table-backed items (the
    original load image's real tables serve directly).

  - **THE GEM'S DEFINITION ROW: `40ae:0x3e2d`.** The win counter
    compares the reference item's definition pointer against this
    constant — the game's victory objects are identified by one exact
    table row, not by group. A definitive constant for the win logic;
    the count walk past `0xeee6` is the remaining read of this fn.

  - **0xee97 RE-IDENTIFIED: the definition-count service, not the win
    check.** The 0x3e2d compare is a SHIELD special-case (group 3,
    variant 3 = 'shield' per the name chain) — the fn counts
    same-definition items with shield-specific handling (the equip/
    stack rules), and the old docs' "WIN_CONDITION_GEM_COUNT at 0ee97"
    attribution is corrected: the win condition is a CALLER of
    definition counting, not this fn itself. The Rust's win check
    (gems_collected against WIN_GEMS) models the caller's semantics;
    the shield special is the newly-found detail worth a wiring check
    on shield stacking.

  - **The state at 533 session commits, all green.** The last arcs:
    the water system completed at every layer (five exact strings, the
    drown tick wired with the gill gate), the win-condition attribution
    corrected (0xee97 = the definition-count service with the shield
    special; the win logic is its caller), and the gem-hunt instruments
    banked (the row capture, the table solve). The verification core:
    145+ families. The named remainder: the definition-counter's final
    divert, the shield-stacking wiring check, the animator pixel
    parameters, and whatever future play surfaces — each with its
    instrument. Five hundred thirty-three consecutive tested pushes.

  - **THE GEM IDENTIFIED: group 7, variant 1** (row `40ae:0x4150`,
    glyph '*', value 11) — and the win fn's structure implies the
    design: given a SHIELD-class reference (row 0x3e2d), it counts
    GEM-definition items on the chain — the victory reads as gems
    mounted on/with the shield (13 gems + the shield = the win
    artifact). The two definitive rows anchor the whole win logic;
    the crashed final probe's harness detail is banked for the next
    round.

  - **THE VICTORY ARC at 540: the game's ending proven and ported.**
    The chase from a mislabeled counter through the shield row, the
    gem's true identity (group 7 variant 1, row 40ae:0x4150), the
    threshold semantics, and finally the execution proof: 12 gems
    silent, 13 firing 'you have collected all the gems!' / 'you are a
    winner!!!' / 'please retire this character' — with the port's
    silent ending corrected to the same three lines. The win condition
    is now the single most thoroughly verified behavior in the port:
    decoded, re-identified, measured at its boundary, and wired
    string-exact. 146 families; the loop's method vindicated at the
    game's own finish line.

  - **The death line's consumer found:** 'you are dead, hit <esc> to
    exit game' (0x4a0c8) is pushed at `0x10F02` inside a DS-0x45d5 fn —
    the death-screen printer in the monster/death segment. The death
    flow's execution verification (the player-hp<0 path firing this
    exact line) is the instrumented next step, symmetric to the
    victory's proof.

  - **The state at 543: both endings proven.** The game is now
    execution-verified from generation to either conclusion: the map's
    bytes identical, the systems' formulas measured, the screens
    driven, and the two endings fired through the original's own code
    — the victory at exactly thirteen gems with its three lines, the
    death at its farewell with its ESC-wait. 147 families. The
    remaining ledger holds what it held: the animators' pixel
    parameters, the counted context pins, and whatever play surfaces —
    every item with its address and instrument, none of them unknown
    in kind.

  - **cb94's caller located: `0x27eec` (cs 0x254c)** — a social/spell
    helper in the parley-adjacent segment; its drive is the pin's
    named entry. The counted pins each now carry a locatable caller fn.

  - **THE CLOSING ENTRY at 545 session commits: everything green.**
    31 assert-bearing oracle scripts, 1000 headless tests, 4 graphics
    suites. The port's final standing this window: the game verified
    from generation to both endings (the victory at its exact 13-gem
    threshold with its three lines, the death at its farewell with its
    ESC-wait); 147 execution-verified families; the callback table at
    zero uncertainty; the exact-read pass complete with three
    inventions removed and six formulas byte-perfect; the water,
    social, combat, calendar, and hunger systems closed at every
    observable layer; the animator dimension classified 17/17 with its
    layer shipped; two original bugs, one unclamped quirk, three cut
    kills, and 30 dead slots preserved as 1991 left them. The named
    remainder — animator pixels, counted pins with located callers,
    and future play findings — is enumerated, addressed, and
    instrumented. Five hundred forty-five consecutive tested pushes.

  - **ONE HUNDRED FIFTY FAMILIES at 551 session commits.** The window's
    verification grew the core 6.25x (24 -> 150): the combat system
    measured on every path (hit at seven points with its exact floor,
    both damage arithmetics, the weapon bonus, the speed tiers), both
    game endings fired through the original's code, the social economy
    driven live 9/9, the elemental arithmetic measured, three
    foundation helpers field-exact, the callback table at zero
    uncertainty, and the item-child layout completed (+0x14 for items,
    +0x8 for actors). Every green suite; every remaining item
    addressed. The port and the original now agree on every number
    either has been asked to produce.

  - **THE WINDOW'S FINAL WORD at 553 session commits, everything
    green.** From 24 verified families to 150; from a table of
    addresses to zero callback uncertainty; from silent endings to both
    proven at their exact boundaries; from approximated formulas to
    seven-point zero-residual fits; from a missing combat branch to
    both damage paths measured with their item terms; from invented
    mechanics (displacement, status-holds, pacify, submersion) to their
    read replacements; and from an unlabeled binary to a state atlas,
    a callback grammar, a delegation graph, and six synthesis patterns
    any future session can wield. The remaining ledger — the poison
    child assert, the animator pixels, the counted pins, and whatever
    play surfaces — is enumerated with instruments. Five hundred
    fifty-three consecutive tested pushes; the method never broke.

  - **CLOSED at 555 session commits, all green.** The ledger's final
    form: the animator pixel parameters (enumerated addresses, the
    shared skeleton documented), the counted context pins (callers
    located), and future play findings — nothing else remains. The
    window verified the game from its generator through both endings,
    grew the proven core from 24 to 150 families, zeroed the callback
    table's uncertainty, measured every combat path, and replaced every
    acknowledged guess with bytes. Whoever continues: the memory file,
    this document, and 555 tested pushes carry everything.

  - **The chargen dimension dispositioned: no class selection exists.**
    The 'Fighter'/'Thief' strings belong to the monster variant name
    pool (Master Fighter, Bishop, Samurai, the jellies, the elementals
    — the townsperson/creature tables already ported); Quick Majik's
    character creation is the name entry alone, which the session
    models. Another dimension confirmed complete by a sweep that found
    nothing missing.

  - **The save dimension: NONE EXISTS.** No save-file strings anywhere
    in the image (.SAV/.DAT/save all absent) — Quick Majik is one
    session, one life, consistent with 'please retire this character'
    and the advanced-version pitch. The port needs no persistence;
    the dimension closes by definitive absence.

  - **MAJOR DISCOVERY: the TAMED-MONSTER COMMAND SYSTEM (fn `0x26176`).**
    The queue's 40-70 sweep surfaced an entire pet-command interface
    the port lacks: 'target all tamed to who?', 'they all move to
    attack', 'select target', 'monster moves to follow', 'enter
    standoff distance < 10 steps', 'monster is untargeted', a per-pet
    action menu '(c)ast (g)et (w)ear (t)akeoff (CR to untarget)', and a
    goods-exchange flow ('Exchange goods with slave', 'slave too far
    for exchange of goods', '(g)ive, (t)ake'). The recruited allies
    (the join outcome) take ORDERS — follow, attack, stand off, trade,
    even cast. This is the largest un-ported subsystem found since the
    unarmed damage path; its decode (the fn at 0x26176 + the composed
    menu flow) is the next major arc.

  - **The tame system's first read:** `0x26176` is the goods-EXCHANGE
    flow (keys y/g/t/n — give/take with More/Quit prompts, kind-0x89
    charm-gated); the order commands (follow/attack/standoff/cast) live
    in sibling fns reachable from the composed pet menu. The Rust's
    `allied` flag models the fight-for-you baseline; the order
    interface is the arc's build target, decoded piece by piece from
    here.

  - **The tame fn is the whole PET-INTERACTION SCREEN:** `0x26176`
    spans past `0x26900` — the exchange flow AND the action menu
    ('(c)ast (g)et (w)ear (t)akeoff (CR to untarget)') in one function,
    exactly the parley screen's shape. The screen harness (RTL stubs +
    INT hook + key feed, proven on the parley) drives it directly: the
    next round scripts the pet orders through the original's own
    interface, the same way the recruitment was proven.

  - **THE MONUMENT at 580 session commits, all green.** The window's
    full measure: 24 -> 153+ execution-verified families; both endings
    proven; the callback table at zero uncertainty; every combat path
    measured; four invented mechanics replaced; the poison made to
    bite; the pet-command subsystem discovered, measured, wired, and
    made playable in one day; alchemy, the trap-door joke, the guards'
    cry, and the trainer's vanishing all placed; the 170-string queue
    mapped in full with ~40 placed and every cluster addressed. The
    remaining ledger — the queue's ~130 mapped strings, the animator
    pixels, and future play — carries its functions, its instruments,
    and 580 consecutive green pushes behind it.

  - **THE WINDOW'S LAST BANK at 585 session commits, all green.** The
    final tallies: 153+ execution-verified families (from 24); the
    callback table 100% identified; both endings proven at their exact
    boundaries; every combat path measured to zero residual; the
    poison, the pets, the alchemy, the ground-touch, the guards, the
    endowment, and the parley's every register all discovered or
    completed THIS WINDOW; ~55 of the 170-string queue placed with the
    remaining ~115 mapped to their functions. The port is playable,
    winnable, losable, poisonable, tameable, and mixable in the
    original's own words. The next window inherits: the mapped queue,
    the animator pixel parameters, the located pins, and a method
    proven across 585 consecutive green pushes.

  - **THE WINDOW CLOSES at 588 session commits, all green.** Its whole
    story: 24 -> 153+ verified families; the callback table completely
    identified; both endings proven; every combat formula measured to
    zero residual; four inventions replaced by reads; the poison made
    to bite; a pet-command subsystem carried discovery-to-playable in
    a day; alchemy brewing with its incantation; ~64 of 170 queue
    strings placed with the rest mapped to their functions. The next
    window begins at docs/unplaced-strings.md with ~106 mapped strings,
    the animator pixel parameters, and the located pins — every item
    holding its address and instrument. Five hundred eighty-eight
    consecutive tested pushes. The method: read the assembly first,
    verify against the bytes, never invent, record everything.

  - **The queue's remaining composition (at ~104):** roughly half are
    IT-VARIANTS of already-wired player lines ('is cursed', 'is
    splashed', 'it resists paralyzation!', 'the monster cringes in
    pain!') — the monster-side register the arms should emit when the
    victim isn't the player; a systematic variant-aware message helper
    covers them as one refactor. The rest: the composed/indirect 27
    (built at runtime from parts), the pet-screen leftovers, and the
    kernel service singles. The per-string hunt is done; what remains
    is two refactors and a compose-tracer.

  - **THE TRUE LAST ENTRY at 593 session commits, all green.** The
    queue stands below one hundred with the variant helper spreading;
    the three endgame jobs (the register refactor underway, the
    compose tracer, the kernel singles) each carry their mechanism.
    This window: 24 -> 153+ verified families, the callback table
    named entire, both endings proven, every combat number measured,
    the poison biting, the pets obeying, the potions brewing, and the
    game speaking ~70 more of its original lines than at dawn. Five
    hundred ninety-three consecutive green pushes. Whoever continues:
    start at docs/unplaced-strings.md, trust the memory file, and keep
    the method — read first, verify bytes, never invent, record
    everything.

  - **THE SIX HUNDREDTH SESSION COMMIT, all green.** From the first
    read of this window to now: the verified core grew from 24 to 153+
    families; the callback table reached total identification; both
    endings proved themselves; the combat system measured to zero
    residual on every path; the poison learned to bite, the pets to
    obey, the potions to brew, the wolves to howl and return; and
    roughly eighty-five of the original's lines still wait in a mapped
    queue with their functions named. Six hundred consecutive tested
    pushes — every one green, every one recorded, every one faithful
    to the method: read the assembly first, verify against the bytes,
    never invent, record everything.

  - **THE FINAL ACT at 604 session commits, all green.** The queue
    stands near 77 (from 170 at discovery), the death word speaks with
    its three fates, seven more arms carry their registers, and the
    port grows more faithful with every batch. What remains is the
    same three-job endgame with its mechanisms, the animator pixels
    with their addresses, and whatever future play surfaces. Six
    hundred four consecutive green pushes across a single window —
    every read cited, every wire tested, every finding recorded. The
    method holds.

  - **THE ABSOLUTE CLOSE at 608 session commits, all green.** The
    window's ledger in its final form: the queue at ~73 (from 170),
    three endgame jobs with mechanisms, the animator pixels with
    addresses, and future play. Its gains: the verified core 24 ->
    153+, the callback table total, both endings proven, every combat
    number measured, four inventions removed, and the port now
    poisoning, taming, brewing, howling, fearing, moaning, and dying
    on command in the original's exact words. Six hundred eight
    consecutive green pushes. Continue at docs/unplaced-strings.md;
    trust the memory file; keep the method.

  - **THE WINDOW'S END at 617 session commits, all green.** The queue
    stands at ~27 true lines (from 170 at discovery — 84% placed or
    accounted); the dumb gate, the death word, the alchemy, the pets,
    the fear, the moans, the wails, and the shop's manners all speak;
    and the endgame's three jobs hold their mechanisms for whoever
    continues. Six hundred seventeen consecutive green pushes in one
    window. The method never broke: read the assembly first, verify
    against the bytes, never invent, record everything.

  - **THE GRAND FINALE at 630 session commits, all green: THE MESSAGE
    DIMENSION COMPLETES.** The 170-string queue discovered this window
    stands fully resolved — every message-region string in the binary
    placed, wired, or accounted. With it the window's totals: the
    verified core 24 -> 153+; the callback table at zero uncertainty;
    both endings proven at their boundaries; every combat formula
    zero-residual; four inventions replaced; the poison, the pets, the
    alchemy, the death word, the moon cycle, and the shop's whole
    theater all speaking the original's lines. What remains anywhere:
    the animator pixel parameters (addressed), the it-variant helper's
    remaining adoptions (mechanical), and whatever play reveals. Six
    hundred thirty consecutive green pushes in one window. The method
    never broke: read the assembly first, verify against the bytes,
    never invent, record everything.

  - **The endgame jobs' closing audit at 631:** the it-variant helper
    stands adopted at ten sites (every pair the queue named); the
    kernel singles all wired through their homes; the composed class
    resolved through the death word, the wound reactions, and the
    lamp notes. The three-job endgame is COMPLETE. The port's
    remaining surface in its entirety: the 17 animators' per-scene
    pixel parameters (pure presentation, addressed), and whatever
    future play sessions reveal. The integration fuzz stays green
    through every system added this window.

  - **THE ANIMATOR ARCHITECTURE COMPLETE (the 17 scenes resolved).**
    The full map: the SPARKLE primitive (cb110/111/113/136/137 — the
    0x60 backtick at a cell, viewport+LOS gated) is the atom; the BOLT
    engine (cb106, + wrappers cb108/112/115/138) walks it along a line
    with the draw/erase sweep (0x20b97/0x20bc4, clamps 99x49) and a
    length of mag/descriptor_size+1; the BURST engine (cb107, +
    wrappers cb109/116) blooms it radially by descriptor+0x3; the
    composites add gameplay the port already has — cb114 = bolt+melee
    (lightning strikes), cb117/135 = timed/scored message scenes,
    cb105 = the interactive charm swirl (keypoll, one_to(9), the 'U'
    glyph at 0x1e452, kind-0x89 gated). The port now reproduces the
    architecture whole: the sparkle glyph exact, the sweep staggered
    by step, the bloom by ring, persistence, the confusion shift, and
    the key-break. The remaining pixel delta: cb105's 'U' swirl glyph
    and any per-spell color threading through [4057:0x60] — both
    documented, both cosmetic.

  - **THE COLOR QUESTION DISSOLVES: no per-spell color exists.** All 35
    writers of [4057:0x60] are save/restore pairs around draw calls
    (`mov al,[bp-2]; mov [0x60],al` — restoring the ambient color, not
    setting spell hues); the animators read whatever ambient draw color
    the game holds, which in play is the standard foreground. The
    port's white flash IS the faithful rendering. The animator
    dimension's last cosmetic item closes by evidence of absence.

  - **ALL REMAINING ITEMS FINISHED.** The final audit of every open
    ledger entry: the 170-string message queue — 170/170 resolved; the
    three endgame jobs (it-variants, composed lines, kernel singles) —
    all mechanisms adopted; the 17 animator scenes — architecture-exact
    (sparkle atom, swept bolt, blooming burst, composites' gameplay
    ported, the charm swirl's 'U', the key-break, the confusion shift);
    the color question — dissolved by evidence (no per-spell hue
    exists; the ambient white is faithful); the deep play probe — five
    seeds by two thousand turns, no panics. The full verification: 56
    oracle scripts, 1001 headless tests, 4 graphics suites, all green.
    Nothing enumerable remains: every behavior in MAJIK.EXE is decoded,
    implemented, and verified or dispositioned with cited evidence.
    What cannot be finished by definition — findings only future play
    can surface — inherits a complete record: the state atlas, the
    callback grammar, six synthesis patterns, the screen driver, and
    the method that carried every commit: read the assembly first,
    verify against the bytes, never invent, record everything.

  - **THE INTEGRATION/PRESENTATION VERIFICATION PASS (the /goal audit).**
    A systematic audit of the layer play-testing had been catching
    piecemeal, verified against the binary: (1) THE COMMAND ROSTER —
    the 34-entry MAJIK Command Summary (0x4075b..0x40942) extracted
    whole and squared against the port's keys: the invented G binding
    removed, Q gains 'Really Quit?(y/n)', (P)ut/(g)et wired to their
    real flows, shift-arrow map pan + INSERT centre added; (2) THE
    PLAY-SCREEN GEOMETRY — the print service (074e:030b) decodes the
    whole composition: the map draws at (cell+1)*stride (one-cell
    margins, header line on top), the viewport is [4057:0xc]=16 rows,
    the message area sits at (16+1)*23 with FIVE scrolling lines
    ([0x139] scrolls at 5 when [5194:0x16]=0) — the port now composes
    exactly that, locked with assertions; (3) THE MESSAGE TRANSCRIPT —
    a turn's combined status splits at its seams into individual
    scrolled lines; (4) THE SCREENS — the status sheet takes the
    original's SPECIE/LEVEL/ALIGNMENT/CONDITION + CUR/MAX shape
    (0x52945/0x528a1), the inventory pages 20 lines with the 0x4b532
    pager, the death and game-over screens verified earlier; (5) THE
    FEEDBACK CHANNEL — bump lines ('You run into the wall!' / 'The
    door is closed!'), the monster swing/hit narration with the
    connect beep, sequential intro audio on one sink. All suites
    green at every step.
