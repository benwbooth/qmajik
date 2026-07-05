# Function inventory — RE'd / ported / wired / missing

Status ledger of MAJIK.EXE's functions and their state in the Rust port, so the
remaining gaps can be closed systematically. Categories:

- **RE'd** — understood and documented (docs/decompilation-map.md or cited in code)
- **Ported** — translated to a Rust function with tests (pure, in `src/game/*.rs`)
- **Wired** — actually CALLED by the playable runtime (`runtime.rs`/`session.rs`)
- **Missing** — not yet RE'd/implemented

## The headline finding: extensive decompilation, thin wiring

~900 functions exist in the binary; most are Borland C runtime / BGI library code.
The **game-logic** subset (~370 functions) is largely **RE'd + ported + tested** —
but the live runtime reimplements simplified versions instead of calling the ported
pipeline. Modules with **0 references** from the playable path today: `combat`,
`item_action`, `death`, `selection_menu`, `linked_record`, `progression`,
`viewport`. They form a self-consistent ported layer (combat←movement←item_action)
that nothing in the game loop invokes.

## Module status

| Module | pub fns | Ported+tested | Wired into game | Notes |
|---|---|---|---|---|
| `mapgen` | 8 | ✅ | ✅ | full generator + LOS wired |
| `map` | 31 | ✅ | ◑ | GameMap/tile ops used; some helpers unused |
| `rng` | 7 | ✅ | ✅ | seeded RNG drives everything |
| `render`/`session`/`display` | 30 | ✅ | ✅ | presentation + loop |
| `sound`/`audio`/`playback`/`mml` | 18 | ✅ | ✅ | PC-speaker synth + combat cues |
| `spawn` | 56 | ✅ | ◑ | population REPLICATED in runtime; only `encounter_actor_generation_attempt_limit` called directly |
| `combat` | 13 | ✅ | ❌ | runtime uses a hand-translated `resolve_melee` (same cited formula) — the tested `resolve_melee_hit_attempt`/`resolve_connected_melee_hit_damage` pipeline is NOT called |
| `movement` | 21 | ✅ | ❌ | runtime uses signum + `tile_enterable`; the real `plan_actor_tile_entry`/`plan_directional_actor_step`/`finish_*_movement`/encumbrance/airborne gates are unwired |
| `item_action` | 35 | ✅ | ❌ | runtime item commands are simplified; `plan_hand_item_command_entry`/`plan_zap_command_entry`/`plan_read_scroll_body`/`plan_throw_whole_item_preparation`/inventory menus unwired |
| `death` | 13 | ✅ | ❌ | runtime just checks `hp<=0`; the real death cleanup (inventory drop, remains, record-slot cleanup, visible notice) is unwired |
| `progression` | 4 | ✅ | ❌ | XP thresholds + level-up growth unwired (player is fixed L20, no advancement) |
| `selection_menu` | 20 | ✅ | ❌ | item/target selection UI unwired (commands act on the first match) |
| `linked_record` | 11 | ✅ | ❌ | record-pool/list management unwired (runtime uses Vecs) |
| `trace` | 81 | ✅ | ❌ | large pool of ported traces (traps, effects, regen, …) unwired |
| `monsters`/`items` | data | ✅ | ✅ | decoded tables wired |

## What the runtime reimplements (simplified) instead of calling the port

- **Melee combat** → `Game::resolve_melee` replicates the cited to-hit/damage
  formulas but bypasses `combat.rs` (no equipment attack bonus, no vulnerability
  effects, no weapon corrosion/secondary-weapon/hit-effect callbacks).
- **Movement** → signum step toward player + `tile_enterable`; no encumbrance
  collapse, airborne push-off, web/terrain gates, or the real diagonal-fallback.
- **Item commands** → consume/equip + message; no selection menu, no effect
  dispatch, no equipment stat contribution.
- **Death** → `hp<=0` → GameOver; no inventory drop, remains, or cleanup.
- **Spawn** → population loop replicates the counts/rolls rather than calling the
  `spawn.rs` `encounter_actor_*` allocation chain.
- **Player/monster records** → idiomatic `ActorRecord`/`Item` structs, not the
  byte-faithful records the ported context structs expect (the core bridge gap).

## Genuinely blocked (need the emulator — static RE exhausted)

Flagged by the RE agents as needing runtime validation, NOT guessable statically:

- **Item effect payloads** — the child-effect template grammar (which potion/scroll/
  wand does what). The dispatch machinery IS RE'd (triggers, callback table 4ca5:16d1,
  `effect_score` 2bd6:2296); the per-item DATA is not.
- **Worn-gear stat contribution** — depends on the same effect descriptor data.
- **Ranged-monster / immobile flags** — descriptor-effect bits attached at spawn.
- **Enchant/material adjective vocabulary** — the item-name builder's effect channel.

## Prioritized wiring plan (to "implement the incomplete correctly")

1. **Bridge layer** — build the ported context structs (`MeleeHitAttemptContext`,
   movement contexts, item contexts) from `ActorRecord`/`Item` so the ported
   functions can be called with faithful inputs.
2. **Combat** — replace `resolve_melee` with `combat::resolve_melee_hit_attempt` +
   `resolve_connected_melee_hit_damage` + `plan_connected_melee_aftermath`.
3. **Death** — call `death::plan_actor_death_entry` + cleanup on kill.
4. **Movement** — route player + creature steps through `movement::plan_actor_tile_entry`
   / `plan_directional_actor_step` and the encumbrance/airborne gates.
5. **Items** — route the item commands through `item_action` entries + `selection_menu`.
6. **Progression** — wire `progression` for XP/level-up.
7. **Emulator pass** (last resort) — extract the item-effect template data, then wire
   the effect dispatch (`item_action::plan_effect_callback_dispatches`).
