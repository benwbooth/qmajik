# Function inventory — RE'd / ported / wired / missing

> **Machine-readable census:** run `python3 tools/function_census.py` to
> regenerate `docs/function-census.csv` (every function entry: class, in-degree,
> ported/RE'd/oracle status) and `docs/function-census.md` (the ranked gap list).
> That is now the authoritative address→status source; this file is the prose
> module-level companion.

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
pipeline. `combat`, `movement`, `item_action`, and `death` now have partial
playable bridges, while modules with **0 references** from the playable path still
include `selection_menu`, `linked_record`, `progression`, and `viewport`. The
remaining gap is wiring those self-consistent ported layers into the game loop.

## Module status

| Module | pub fns | Ported+tested | Wired into game | Notes |
|---|---|---|---|---|
| `mapgen` | 8 | ✅ | ✅ | full generator + LOS wired |
| `map` | 31 | ✅ | ◑ | GameMap/tile ops used; some helpers unused |
| `rng` | 7 | ✅ | ✅ | seeded RNG drives everything |
| `render`/`session`/`display` | 30 | ✅ | ✅ | presentation + loop |
| `sound`/`audio`/`playback`/`mml` | 18 | ✅ | ✅ | PC-speaker synth + combat cues |
| `spawn` | 56 | ✅ | ◑ | population REPLICATED in runtime; only `encounter_actor_generation_attempt_limit` called directly |
| `combat` | 13 | ✅ | ◑ | runtime melee uses `resolve_melee_hit_attempt` for hit chance, player hit/try-to-hit text, and target/control side effects, plus `resolve_connected_melee_hit_damage`, `plan_connected_melee_wound_report`, and `plan_connected_melee_aftermath`; player primary-hand weapon corrosion, right/left-hand descriptor damage, material hit-effect resolver messages, and player shield-arm protection are wired through the slot-aware loadout, but dynamic hit-effect callbacks, transient follow-up child creation, and non-player protective items remain unwired |
| `movement` | 21 | ✅ | ◑ | runtime tile entry uses `plan_actor_tile_entry`, pursuit/fleeing use `plan_directional_actor_step`, and player bump attacks use the recovered occupied-actor attack timing plus connected-hit sound; encumbrance/airborne/special-terrain gates remain unwired |
| `item_action` | 35 | ✅ | ◑ | consumed items carry `StackableItemChildEffectRecord`s and use `plan_effect_callback_dispatches`; equip now maps descriptor categories into the recovered 16-slot loadout block; deterministic item-name-builder branches are wired for live item text (material, burning/broken, spellbook table overrides, charges); command entry bodies, selection menus, throwing, and full inventory handling remain unwired |
| `death` | 13 | ✅ | ◑ | runtime player-kill XP uses `plan_actor_death_entry` and now triggers the player advancement helper, visible notices use `plan_actor_death_visible_notice`, special defeated-actor status clearing is wired, player pack/loadout cleanup uses the recovered carried/related-record planners, remains count/drop filtering uses `plan_actor_death_remains_creation` and original-table remains spawning loaded from `MAJIK.EXE`, random death drops use `plan_actor_death_random_drop` through the original-table corpse spawn bridge, and target cleanup clears actor target links/tamed child effects; non-player carried chains and arbitrary related records still need a typed ownership model |
| `progression` | 4 | ✅ | ✅ | XP thresholds, repeated level-up stat growth, level-up messages, selector-8 PC-speaker cues, and status redraw are wired for eligible player kills using typed actor body fields |
| `selection_menu` | 20 | ✅ | ❌ | item/target selection UI unwired (commands act on the first match) |
| `linked_record` | 11 | ✅ | ❌ | record-pool/list management unwired (runtime uses Vecs) |
| `trace` | 81 | ✅ | ❌ | large pool of ported traces (traps, effects, regen, …) unwired |
| `monsters`/`items` | data | ✅ | ✅ | decoded tables wired |

## What the runtime reimplements (simplified) instead of calling the port

- **Melee combat** → `Game::resolve_melee` bridges actor stats into `combat.rs`
  hit/damage planners, applies player hit/try-to-hit text plus connected
  wound-report text, runs the player primary-hand weapon-corrosion plan before
  damage, applies player right/left-hand descriptor damage and the recovered
  silver/iron/wood material-reaction resolver, applies player shield-arm
  protection before final defender absorption, and applies connected aftermath
  target/status/wake side effects. Dynamic hit-effect callbacks, transient
  follow-up child creation, non-player weapon/loadout handling, and non-player
  protective items remain unwired.
- **Movement** → tactical pursuit and fleeing now use the recovered directional
  retry order, tile entry uses the movement gate, and player bump attacks use
  `finish_current_actor_occupied_actor_interaction`'s attack-speed divisor plus
  connected-hit selector for turn scheduling and audio. Encumbrance collapse,
  airborne push-off, web/terrain gates, and the remaining direct-movement tails
  are still not wired.
- **Item commands** → consume/equip + message; consumable effects now dispatch
  through child-effect records, equip now places items into named loadout slots
  (right/left hand plus descriptor-mapped worn slots) with stable loadout item
  identity, and live item text uses recovered deterministic item-name-builder
  child-effect channels: material `0x0004`, burning/broken prefixes, spellbook
  table-name overrides, and charge counts. There is still no selection menu,
  throw flow, or full command-entry/body wiring.
- **Death** → player-kill XP is routed through the translated death-entry slice,
  but `hp<=0` still drives GameOver and most defeated-actor cleanup remains
  simplified. Visible death notices now use the recovered phrase table and
  visibility gate, and the special defeated-kind/archetype rule clears the
  recovered player status bit. Remains use the translated power-bucket count,
  drop filter, and decoded group-0 remains names/glyphs, and random death drops
  use the translated one-to-twenty gate, fixed adventure-object profile, marker
  attachment, and death-position placement through the runtime item facade.
  Remains now use the original helper profile too: rejected types reroll before
  advancing the count, accepted types select the top-level family, categories are
  rolled from that family, and the original table spawn preserves quantity and
  child-effect records. Player death now routes the live pack through the
  carried-inventory cleanup planner and the player loadout through the
  related-slot cleanup planner, placing those items on the death tile through the
  runtime item facade. Target cleanup now clears typed actor target links plus
  the tamed follow/standoff/targeting child effects. Non-player carried chains,
  arbitrary related records, and custom-description/map-empty cleanup are still
  not represented in live runtime state.
- **Spawn** → population loop replicates the counts/rolls rather than calling the
  `spawn.rs` `encounter_actor_*` allocation chain.
- **Player/monster records** → idiomatic `ActorRecord`/`Item` structs plus a
  typed player `PlayerLoadout`, not byte-faithful records or segmented pointers.
  The core bridge gap is now narrower: per-actor non-player loadouts and some
  item/effect descriptor payloads are still missing.

## Genuinely blocked (need the emulator — static RE exhausted)

Flagged by the RE agents as needing runtime validation, NOT guessable statically:

- **Item effect payloads** — the child-effect template grammar (which potion/scroll/
  wand does what). The dispatch machinery IS RE'd (triggers, callback table 4ca5:16d1,
  `effect_score` 2bd6:2296); the per-item DATA is not.
- **Worn-gear stat contribution** — depends on the same effect descriptor data.
- **Ranged-monster / immobile flags** — descriptor-effect bits attached at spawn.
- **Name-builder payloads beyond deterministic child-effect branches** — randomized
  quantity wording, descriptor-text enchantment labels, item-flag-gated bonuses,
  unpaid flag handling, and hallucination/hidden text scrambling from `0d5f5`.

## Prioritized wiring plan (to "implement the incomplete correctly")

1. **Bridge layer** — build the ported context structs (`MeleeHitAttemptContext`,
   movement contexts, item contexts) from `ActorRecord`/`Item`/`PlayerLoadout` so
   the ported functions can be called with faithful inputs. Player loadout slots
   are now typed; per-actor loadouts and more descriptor payloads still need to
   be added.
2. **Combat effects** — finish the remaining connected-melee slices: weapon
   corrosion for non-player/secondary held weapons, dynamic hit-effect
   callbacks, transient follow-up child creation, and non-player/secondary
   protective-item coverage.
3. **Death cleanup** — extend the death bridge beyond `plan_actor_death_entry`,
   visible notices, special defeated-actor status clearing, player
   pack/loadout cleanup, remains count/drop filtering, original-table
   remains/random-drop spawning, and target cleanup into non-player carried
   chains, arbitrary related records, custom-description cleanup, and map-empty
   cleanup.
4. **Movement** — wire the direct-movement finish tails plus the
   encumbrance/airborne/special-terrain gates.
5. **Items** — route the item commands through `item_action` entries + `selection_menu`.
6. **Emulator pass** (last resort) — extract the full item-effect template data;
   the dispatch walker is wired for the currently known consumable callbacks.
