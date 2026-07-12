//! Differential-test dispatch: maps a function name + `u64` argument vector to
//! the REAL ported implementation and returns its result vector. Used by
//! `tools/difftest.py`, which fuzzes each function and diffs this against the
//! original executed in Unicorn (return value AND side effects).
//!
//! Every entry here corresponds to one original function. Grow this table as
//! functions are ported/verified — it IS the machine-checkable mapping. Results
//! are `u64` columns whose meaning is fixed per function and documented at the
//! `difftest.py` descriptor (e.g. `[return, new_seed]`).

use crate::game::combat::{
    melee_hit_chance_breakdown, resolve_attack_turn_delay_divisor, AttackTurnDelayItem,
    AttackTurnDelayLoadout, MeleeAttackLoadout, MeleeHitAttemptContext,
};
use crate::game::rng::{one_to_inclusive, Rng};

/// Run `name(args)` and return its result columns, or empty for an unknown fn.
pub fn dispatch(name: &str, a: &[u64]) -> Vec<u64> {
    match name {
        // Borland rand() step (`3eff:001e` / flat 0x3F00E): seed -> (value,
        // new_seed). Exercises return + the seed side effect.
        "rand_step" => {
            let mut rng = Rng::new(a[0] as u32);
            let value = rng.next_raw();
            vec![value as u64, rng.state() as u64]
        }
        // The pure 1..=limit mapping (`07a53` body): (limit, raw) -> value.
        "one_to_inclusive" => {
            vec![one_to_inclusive(a[0] as u16, a[1] as u16) as u64]
        }
        // Full one_to (`074e:0573`): (seed, limit) -> (value, new_seed).
        // Steps rand() once then maps — exercises the seed side effect.
        "one_to" => {
            let mut rng = Rng::new(a[0] as u32);
            let value = rng.one_to(a[1] as u16);
            vec![value as u64, rng.state() as u64]
        }
        // Attack-speed divisor (`34f9:04ea` / 0x3547A):
        // (combat_power_score, phys_capacity_score, has_item, item_weight)
        // -> final_divisor. combat/phys are the effect-score results the
        // original computes internally (codes 0x41e / 0x406).
        "attack_divisor" => {
            let combat_power = a[0] as i16;
            let phys = a[1] as i16;
            let loadout = if a[2] != 0 {
                AttackTurnDelayLoadout {
                    primary_hand: Some(AttackTurnDelayItem {
                        record_index: 0,
                        delay_weight: a[3] as u8,
                    }),
                    secondary_hand: None,
                }
            } else {
                AttackTurnDelayLoadout::default()
            };
            let out = resolve_attack_turn_delay_divisor(combat_power, phys, loadout);
            vec![out.final_divisor as u64]
        }
        // effect_score child-chain core (`2bd6:2296` / 0x2DFF6), floored:
        // (base, code, then (child_code, magnitude) pairs) -> max(3, base+Σ).
        // Tests the child-only path (no equipment codes / dynamic callbacks).
        "effect_score" => {
            let base = a[0] as i16;
            let code = a[1] as u16;
            let children = a[2..].chunks_exact(2).map(|c| (c[0] as u16, c[1] as i16));
            let sum = crate::game::runtime::effect_score_child_sum(base, code, children);
            vec![sum.max(3) as u64]
        }
        // Melee hit-chance clamped threshold (`34f9:00dd` / 0x3506D):
        // (to_hit, atk_combat, def_combat, def_status) -> clamped threshold.
        // Empty loadout, mutually visible, no vulnerability/avoidance/flag30.
        "hit_threshold" => {
            let ctx = MeleeHitAttemptContext {
                attacker_record_index: 0,
                attacker_is_current_actor: false,
                defender_flags_2d: 0,
                defender_flags_30: 0,
                defender_turn_delay: 0,
                defender_vulnerability: None,
                attacker_to_hit_score: a[0] as i16,
                attack_loadout: MeleeAttackLoadout {
                    primary_hand: None,
                    secondary_hand: None,
                },
                attacker_combat_power_score: a[1] as i16,
                defender_combat_power_score: a[2] as i16,
                defender_status_hit_modifier_score: a[3] as i16,
                combatants_visible_to_each_other: true,
                defender_visible_to_current_actor: true,
                defender_avoidance_effect_magnitude: None,
            };
            let bd = melee_hit_chance_breakdown(&ctx);
            vec![bd.clamped_hit_threshold as u64]
        }
        // Status-apply magnitude transform (cb36 / `0x2FC35`):
        // (descriptor_flags, triggering_magnitude) -> attached child magnitude.
        "status_mag" => {
            vec![
                crate::game::runtime::actor_status_template_magnitude_for_test(
                    a[0] as u16,
                    a[1] as i16,
                ) as u16 as u64,
            ]
        }
        // Direction/delta -> keypad helper (`0x04b4d` = 41d:097d): (dx, dy) ->
        // keypad direction 1-9 (0 if no movement).
        "direction_keypad" => {
            let dir = crate::game::direction::Direction::from_delta(a[0] as i16, a[1] as i16);
            vec![dir.map(|d| d.keypad()).unwrap_or(0) as u64]
        }
        // Dice/sum helper (`0x05923` = 41d:1753): (base, count, limit, seed) ->
        // base + sum(count rolls of one_to(limit)); returns base if limit==0.
        "roll_sum" => {
            let base = a[0] as u16;
            let count = a[1] as i16;
            let limit = a[2] as u16;
            let mut rng = Rng::new(a[3] as u32);
            vec![crate::game::rng::roll_sum_with(base, count, limit, |lim| rng.one_to(lim)) as u64]
        }
        // Actor movement turn-delay cost (`0x2df97`): (effect_score, is_current)
        // -> max(floor, score), floor = 2 for the current actor else 1.
        "turn_delay_cost" => {
            let out = crate::game::movement::resolve_actor_movement_turn_delay_cost(
                0,
                a[0] as i16,
                a[1] != 0,
            );
            vec![out.resolved_turn_delay_cost as u64]
        }
        // Frost-tick damage (`0x2c2f2` = cb45): base = m - m/4 - 1, then
        // damage = base - (base*si)/100 (the SUBTRACT form — rounds differently
        // from poison's multiply-by-(100-si) form!), si = min(90, res*mult).
        "frost_dmg" => {
            let m = a[0] as i16;
            let resistance = a[1] as i16;
            let mult = if a[2] != 0 { 1 } else { 3 };
            let si = (resistance * mult).min(90);
            let base = m - m / 4 - 1;
            // base <= 2 -> the frost child is removed, no damage this tick.
            let dmg = if base <= 2 {
                0
            } else {
                (base - base * si / 100).max(0)
            };
            vec![dmg as u64]
        }
        // Smoke/acid/fumes ticks (cb18/19/20): plain m/div (4/2/3), NO
        // resistance reduction (unlike frost/fire).
        "div_dmg" => {
            vec![(a[0] as i16 / a[1] as i16) as u64]
        }
        // Fire-tick damage (`0x2c1b8` = cb104): m - m*si/100 (subtract form,
        // base = m directly), si = min(90, resistance*mult).
        "fire_dmg" => {
            let m = a[0] as i16;
            let resistance = a[1] as i16;
            let mult = if a[2] != 0 { 1 } else { 3 };
            let si = (resistance * mult).min(90);
            vec![(m - m * si / 100).max(0) as u64]
        }
        // The CORRECT poison-tick damage (`0x247b2`, decoded + fuzz-verified):
        // si = min(100, resistance*3)  [x3 for a NON-current actor; plain for
        // the current actor], damage = (mag/5 + 1) * (100 - si) / 100.
        // Resistance-percentage form; NO die. Signed integer division.
        "poison_dmg" => {
            let mag = a[0] as i16;
            let resistance = a[1] as i16;
            let is_current = a[2] != 0;
            let si = if is_current {
                resistance.min(100)
            } else {
                (resistance * 3).min(100)
            };
            let base = mag / 5 + 1;
            vec![(base * (100 - si) / 100) as u64]
        }
        // Viewport clamps (`0x056dd` -> 0..0x4c left, `0x056b0` -> 0..0x22 top):
        // (signed value) -> clamped. The originals: if v<0 ->0, if v>hi ->hi.
        "clamp_viewport_left" => {
            vec![crate::game::viewport::clamp_viewport_left(a[0] as i16) as u16 as u64]
        }
        "clamp_viewport_top" => {
            vec![crate::game::viewport::clamp_viewport_top(a[0] as i16) as u16 as u64]
        }
        // Map-tile viewport predicate (`0x05c03`): (x, y, left, top, width, height)
        // -> 1 if inside [left, left+width) x [top, top+height).
        "viewport_contains_map_tile" => {
            let vp = crate::game::viewport::ViewportWindow::new(
                a[2] as i16,
                a[3] as i16,
                a[4] as i16,
                a[5] as i16,
            );
            let hit =
                crate::game::viewport::viewport_contains_map_tile(vp, a[0] as i16, a[1] as i16);
            vec![u64::from(hit)]
        }
        // Adventure-object viewport predicate (`0x05bb1`): same window check on
        // object map bytes (+2b/+2c) passed as (x_byte, y_byte, left, top, w, h).
        "viewport_contains_adventure_object" => {
            let vp = crate::game::viewport::ViewportWindow::new(
                a[2] as i16,
                a[3] as i16,
                a[4] as i16,
                a[5] as i16,
            );
            let hit = crate::game::viewport::viewport_contains_adventure_object(
                vp, a[0] as u8, a[1] as u8,
            );
            vec![u64::from(hit)]
        }
        // Random-step movement planner (`0x05dc8`): (should_move, seed) ->
        // (dos_return, keypad_or_0, new_seed). Movement callee is planned only;
        // this port returns the direction that would be passed.
        "plan_random_step" => {
            let should_move = a[0] != 0;
            let mut rng = Rng::new(a[1] as u32);
            let plan =
                crate::game::movement::plan_random_step_movement(should_move, || rng.one_to(9));
            let dir = plan
                .direct_movement_call
                .map(|c| c.keypad_direction)
                .unwrap_or(0);
            vec![
                plan.dos_return as u16 as u64,
                dir as u64,
                rng.state() as u64,
            ]
        }
        // Playable-map bounds (`0x09854`): (x, y) -> 1 if in 1..=0x62 × 1..=0x30.
        "map_position_playable" => {
            let pos = crate::game::map::Position::new(a[0] as u16, a[1] as u16);
            vec![u64::from(pos.is_playable())]
        }
        // Object-placement gate (`0x0d01d` early path): (x, y, tile_word6) -> 1
        // when playable and word6 != 8.
        "object_placement_allowed" => {
            let playable = crate::game::map::Position::new(a[0] as u16, a[1] as u16).is_playable();
            let ok = crate::game::map::object_placement_allowed(playable, a[2] as u16);
            vec![u64::from(ok)]
        }
        // Centered roll (`0x07a8d`): (base, range, raw) -> centered value.
        "centered_roll" => {
            vec![
                crate::game::rng::centered_roll(a[0] as i16, a[1] as i16, a[2] as u16) as u16
                    as u64,
            ]
        }
        // In-place text scramble (`0x0decf`): (seed, then bytes..., 0 terminator
        // implied by arg count). Returns (0, new_seed, scrambled bytes...).
        "scramble_text" => {
            let mut rng = Rng::new(a[0] as u32);
            let mut buf: Vec<u8> = a[1..].iter().map(|&b| b as u8).collect();
            buf.push(0);
            crate::game::rng::scramble_text_in_place(&mut buf, || rng.next_raw());
            let mut out = vec![0u64, rng.state() as u64];
            out.extend(
                buf.iter()
                    .take(buf.len().saturating_sub(1))
                    .map(|&b| b as u64),
            );
            out
        }
        // Project+clamp map target (`0x2d8e4`): (base_x, base_y, dx, dy, scale)
        // -> (0, out_x, out_y) including the original y-clamp-writes-x bug.
        "project_and_clamp_map_target" => {
            let (x, y) = crate::game::movement::project_and_clamp_map_target(
                a[0] as i16,
                a[1] as i16,
                a[2] as i16,
                a[3] as i16,
                a[4] as i16,
            );
            vec![0, x as u16 as u64, y as u16 as u64]
        }
        // Flag-gated actor update planner (`0x055f9`):
        // (flags_2d, delay_before, cost, has_linked) ->
        // (kind, a, b) where kind 0 = charge (a=cost, b=accum),
        // kind 1 = linked (a=needs_prep, b=0).
        "plan_actor_flagged_update" => {
            use crate::game::movement::ActorFlaggedUpdateDecision;
            match crate::game::movement::plan_actor_flagged_update(
                a[0] as u16,
                a[1] as u16,
                a[2] as i16,
                a[3] != 0,
            ) {
                ActorFlaggedUpdateDecision::ChargeTurnDelay {
                    turn_delay_cost,
                    accumulated_turn_delay,
                } => vec![
                    0,
                    turn_delay_cost as u16 as u64,
                    accumulated_turn_delay as u64,
                ],
                ActorFlaggedUpdateDecision::LinkedEntityAction { needs_prep } => {
                    vec![1, u64::from(needs_prep), 0]
                }
            }
        }
        // Full-grid clamps (`0x20b97` / `0x20bc4`): signed value -> clamped.
        "clamp_grid_x" => {
            vec![crate::game::map::clamp_grid_x(a[0] as i16) as u16 as u64]
        }
        "clamp_grid_y" => {
            vec![crate::game::map::clamp_grid_y(a[0] as i16) as u16 as u64]
        }
        // Viewport map extent (`0x059e6` head): (x, y, width, height) ->
        // (start_x, start_y, end_x, end_y).
        "viewport_map_extent" => {
            let (sx, sy, ex, ey) = crate::game::viewport::viewport_map_extent(
                a[0] as i16,
                a[1] as i16,
                a[2] as i16,
                a[3] as i16,
            );
            vec![
                sx as u16 as u64,
                sy as u16 as u64,
                ex as u16 as u64,
                ey as u16 as u64,
            ]
        }
        // Region seeder (`0x0ad6c`): (room_count, seed) ->
        // (n, then n×4 coords, new_seed). Placement/reset callees stubbed in
        // the oracle; this returns the planned seeds only.
        "plan_random_region_seeds" => {
            use std::cell::RefCell;
            let room_count = a[0] as u16;
            let rng = RefCell::new(Rng::new(a[1] as u32));
            let seeds = crate::game::map::plan_random_region_seeds(
                room_count,
                || rng.borrow_mut().one_to(0x60),
                || rng.borrow_mut().one_to(0x2e),
            );
            let mut out = vec![seeds.len() as u64];
            for s in &seeds {
                out.push(s.coord_a as u64);
                out.push(s.coord_b as u64);
                out.push(s.coord_c as u64);
                out.push(s.coord_d as u64);
            }
            out.push(rng.borrow().state() as u64);
            out
        }
        // Vertical scroll row-limit prologue (`0x0774e`):
        // (map_row_width, arg_row, graphics_row_counter) -> resolved limit.
        "resolve_vertical_scroll_row_limit" => {
            vec![crate::game::viewport::resolve_vertical_scroll_row_limit(
                a[0] as i16,
                a[1] as i16,
                a[2] as i16,
            ) as u16 as u64]
        }
        // Area-effect outer pass (`0x099e4`): packed map cells as
        // (cx, cy, then (x,y,word6) triples...) -> (n, then n×(x,y)).
        "plan_area_effect_positions" => {
            let cx = a[0] as u16;
            let cy = a[1] as u16;
            let mut map = crate::game::map::GameMap::new();
            for chunk in a[2..].chunks_exact(3) {
                let pos = crate::game::map::Position::new(chunk[0] as u16, chunk[1] as u16);
                map.set_tile_word6(pos, chunk[2] as u16);
            }
            let positions = crate::game::map::plan_area_effect_positions(
                &map,
                crate::game::map::Position::new(cx, cy),
            );
            let mut out = vec![positions.len() as u64];
            for p in positions {
                out.push(p.x as u64);
                out.push(p.y as u64);
            }
            out
        }
        // Tile word2 service gate (`0x0c44f`): (word2, has_target) ->
        // (0=noop / 1=service, slot_or_0).
        "map_tile_empty_object_service_request" => {
            let tile = crate::game::map::TileCell {
                word2: a[0] as u16,
                ..Default::default()
            };
            let table = if a[0] == 0 {
                vec![]
            } else if a[1] != 0 {
                let mut t = vec![None; (a[0] as usize) + 1];
                t[a[0] as usize] = Some(0x42);
                t
            } else {
                vec![None; (a[0] as usize) + 1]
            };
            match crate::game::trace::map_tile_empty_object_service_request(tile, &table) {
                None => vec![0, 0],
                Some(req) => vec![1, req.slot as u64],
            }
        }
        // Random directional burst (`0x08b1e`): (seed) ->
        // (burst_length, d0, d1, d2, d3, new_seed).
        "plan_random_directional_burst" => {
            use std::cell::RefCell;
            let rng = RefCell::new(Rng::new(a[0] as u32));
            let plan = crate::game::movement::plan_random_directional_burst(
                || rng.borrow_mut().one_to(5),
                || rng.borrow_mut().one_to(9),
            );
            let seed = rng.borrow().state() as u64;
            vec![
                plan.burst_length as u64,
                plan.step_directions[0] as u64,
                plan.step_directions[1] as u64,
                plan.step_directions[2] as u64,
                plan.step_directions[3] as u64,
                seed,
            ]
        }
        // Paired-record sentinel gate (`0x06bf2` head):
        // (flags_2d, has_paired, word_0c) -> 1 early / 0 continue.
        "plan_paired_record_sentinel_gate" => {
            use crate::game::movement::PairedRecordSentinelGate;
            let gate = crate::game::movement::plan_paired_record_sentinel_gate(
                a[0] as u16,
                a[1] != 0,
                a[2] as u16,
            );
            vec![u64::from(matches!(
                gate,
                PairedRecordSentinelGate::EarlyReturn
            ))]
        }
        // Multi-category spawn planner (`0x0e73c`): (requested_count, seed,
        // then category_count table of 8 words) -> (n, n×(cat,var), new_seed).
        "plan_random_category_spawns" => {
            use std::cell::RefCell;
            let requested = a[0] as i16;
            let rng = RefCell::new(Rng::new(a[1] as u32));
            let mut counts = [0u16; 8];
            for (i, slot) in counts.iter_mut().enumerate() {
                *slot = a.get(2 + i).copied().unwrap_or(0) as u16;
            }
            let picks = crate::game::spawn::plan_random_category_spawns(
                requested,
                || rng.borrow_mut().one_to(8),
                |cat| counts.get(cat as usize).copied().unwrap_or(0),
                |n| rng.borrow_mut().one_to(n),
            );
            let seed = rng.borrow().state() as u64;
            let mut out = vec![picks.len() as u64];
            for p in picks {
                out.push(p.category_index as u64);
                out.push(p.variant_index as u64);
            }
            out.push(seed);
            out
        }
        // Playable-position gate (`0x0987f` head): (x, y) -> 1 if playable.
        "playable_position_gate" => {
            vec![u64::from(crate::game::map::playable_position_gate(
                a[0] as u16,
                a[1] as u16,
            ))]
        }
        // Actor proximity gate (`0x04c8b` head):
        // (flag30, byte28, ax, ay, px, py) -> 1 if past early skip.
        "actor_proximity_gate" => {
            vec![u64::from(crate::game::movement::actor_proximity_gate(
                a[0] as u8, a[1] as u8, a[2] as u8, a[3] as u8, a[4] as u8, a[5] as u8,
            ))]
        }
        // Viewport follow origin (`0x0570a` invisible path):
        // (object_x, object_y) -> (left, top) after bias+clamp.
        "viewport_origin_from_actor" => {
            let (left, top) =
                crate::game::viewport::viewport_origin_from_actor(a[0] as u8, a[1] as u8);
            vec![left as u16 as u64, top as u16 as u64]
        }
        // Spawn depth budget (`0x1214b` head): (depth) -> budget.
        "resolve_spawn_depth_budget" => {
            vec![crate::game::spawn::resolve_spawn_depth_budget(a[0] as i16) as u16 as u64]
        }
        // Effect-flag roll (`0x12324` head): (seed) -> (flag, new_seed).
        "plan_effect_flag_from_roll" => {
            let mut rng = Rng::new(a[0] as u32);
            let flag = crate::game::spawn::plan_effect_flag_from_roll(rng.one_to(0x14));
            vec![flag as u64, rng.state() as u64]
        }
        // Actor-effect abort gate (`0x1222f` head): (seed) -> (continue, new_seed).
        "actor_effect_roll_continues" => {
            let mut rng = Rng::new(a[0] as u32);
            let cont = crate::game::spawn::actor_effect_roll_continues(rng.one_to(0x14));
            vec![u64::from(cont), rng.state() as u64]
        }
        // Target-position resolve (`0x13f5a`):
        // (is_player, has_path, flag2d, has_linked, lx, ly, ax, ay)
        // -> (kind, x, y) where kind 0=forward, 1=linked, 2=actor.
        "resolve_target_position" => {
            use crate::game::movement::ResolveTargetPosition;
            let linked = if a[3] != 0 {
                Some((a[4] as u8, a[5] as u8))
            } else {
                None
            };
            match crate::game::movement::resolve_target_position(
                a[0] != 0,
                a[1] != 0,
                a[2] as u8,
                linked,
                a[6] as u8,
                a[7] as u8,
            ) {
                ResolveTargetPosition::ForwardToPlayerPath => vec![0, 0, 0],
                ResolveTargetPosition::FromLinkedObject { x, y } => {
                    vec![1, x as u64, y as u64]
                }
                ResolveTargetPosition::FromActor { x, y } => vec![2, x as u64, y as u64],
            }
        }
        // Player-match message gate (`0x22b22` head): (is_player, seed)
        // -> (message, new_seed).
        "player_match_message_gate" => {
            let mut rng = Rng::new(a[1] as u32);
            let msg = crate::game::movement::player_match_message_gate(a[0] != 0, rng.one_to(0xa));
            vec![u64::from(msg), rng.state() as u64]
        }
        // Actor-action continue gate (`0x230af` head): (seed) -> (continue, new_seed).
        "actor_action_roll_continues" => {
            let mut rng = Rng::new(a[0] as u32);
            let cont = crate::game::movement::actor_action_roll_continues(rng.one_to(0x14));
            vec![u64::from(cont), rng.state() as u64]
        }
        // Item-effect apply gate (`0x27af1` head):
        // (item_type, byte_2f, byte_27) -> 1 if body applies.
        "item_effect_applies" => {
            vec![u64::from(crate::game::movement::item_effect_applies(
                a[0] as u16,
                a[1] as u8,
                a[2] as u8,
            ))]
        }
        // Non-player turn-cost message (cb170 `0x126c8` tail):
        // (is_player, seed, cost) -> (dos_return, cost_added_to_24, emit_message, new_seed).
        // `cost` stands in for the stubbed turn-cost callee `2bd6:2237`.
        "plan_non_player_turn_cost_message" => {
            let is_player = a[0] != 0;
            let mut rng = Rng::new(a[1] as u32);
            let cost = a[2] as u64;
            // `0x126c8`: the player path exits at `0x1270d` BEFORE both the
            // cost callee and the `one_to(0x14)` roll — the roll must not be
            // consumed for the player, or the RNG stream desyncs.
            let plan = if is_player {
                crate::game::movement::plan_non_player_turn_cost_message(true, 0)
            } else {
                let roll = rng.one_to(0x14);
                crate::game::movement::plan_non_player_turn_cost_message(false, roll)
            };
            vec![
                1, // `0x1275f`: the routine always returns 1
                if plan.apply_turn_cost { cost } else { 0 },
                u64::from(plan.emit_message),
                rng.state() as u64,
            ]
        }
        // Score-word ×10 scale (`0x22063` / `0x22123`):
        // (is_player, word12) -> scaled.
        "scale_actor_score_word_x10_if_not_player" => {
            vec![
                crate::game::movement::scale_actor_score_word_x10_if_not_player(
                    a[0] != 0,
                    a[1] as u16,
                ) as u64,
            ]
        }
        // Actor-class damage path (`0x21f41` head): (byte27) -> 1 if damage path.
        "actor_class_takes_damage_path" => {
            vec![u64::from(
                crate::game::movement::actor_class_takes_damage_path(a[0] as u8),
            )]
        }
        // Paired-charge sentinel (`0x30101` head):
        // (paired_word_0c, actor_flags_2d) -> 1 if continues.
        "paired_charge_sentinel_continues" => {
            vec![u64::from(
                crate::game::movement::paired_charge_sentinel_continues(a[0] as u16, a[1] as u8),
            )]
        }
        // Random item-type picker (`0x335ee` head): (seed) -> (type, new_seed).
        "plan_random_item_type" => {
            let mut rng = Rng::new(a[0] as u32);
            let roll_a = rng.one_to(0xa);
            let roll_b = if roll_a < 4 { 0 } else { rng.one_to(0xa) };
            let t = crate::game::movement::plan_random_item_type(roll_a, roll_b);
            vec![t as u64, rng.state() as u64]
        }
        // Linked-item damage (`0x2e355` formula): (byte_2a, linked_word12) -> dmg.
        "linked_item_damage" => {
            vec![crate::game::movement::linked_item_damage(a[0] as u8, a[1] as u16) as u16 as u64]
        }
        // Mapgen branch picker (`0x0ade3` head): (seed) -> (branch, new_seed)
        // branch 0=famine, 1=region, 2=large.
        "plan_mapgen_branch" => {
            use crate::game::movement::MapgenBranch;
            let mut rng = Rng::new(a[0] as u32);
            let roll_a = rng.one_to(0x14);
            let roll_b = if roll_a < 3 { 0 } else { rng.one_to(0x14) };
            let branch = match crate::game::movement::plan_mapgen_branch(roll_a, roll_b) {
                MapgenBranch::Famine => 0,
                MapgenBranch::RegionSeeds => 1,
                MapgenBranch::LargeMapgen => 2,
            };
            vec![branch, rng.state() as u64]
        }
        // Terrain code-3 rewrite gate (`0x31fef`): (word6) -> 1 if continues.
        "terrain_code3_rewrite_continues" => {
            vec![u64::from(
                crate::game::movement::terrain_code3_rewrite_continues(a[0] as u16),
            )]
        }
        // Terrain code-3 spawn roll (`0x31fef`): (seed) -> (spawn, new_seed).
        "terrain_code3_spawn_triggers" => {
            let mut rng = Rng::new(a[0] as u32);
            let spawn = crate::game::movement::terrain_code3_spawn_triggers(rng.one_to(0xa));
            vec![u64::from(spawn), rng.state() as u64]
        }
        // Service score-word range (`0x1cac1`): (word12) -> 1 if in range.
        "service_score_word_in_range" => {
            vec![u64::from(
                crate::game::movement::service_score_word_in_range(a[0] as i16),
            )]
        }
        // Item table amount (`0x21a89`): (word12, table_byte3) -> amount.
        "item_table_amount" => {
            vec![crate::game::movement::item_table_amount(a[0] as i16, a[1] as u8) as u16 as u64]
        }
        // Service id from item type (`0x277e9`): (item_type) -> service_id.
        "service_id_for_item_type" => {
            vec![crate::game::movement::service_id_for_item_type(a[0] as u16) as u64]
        }
        // Service HP damage (`0x277e9`): (hp) -> damage.
        "service_hp_damage" => {
            vec![crate::game::movement::service_hp_damage(a[0] as i16) as u16 as u64]
        }
        // Actor service prologue (`0x23be3`):
        // (has_actor, word10, paired_0c, b0d, b0e) -> 1 if continues.
        "actor_service_prologue_continues" => {
            vec![u64::from(
                crate::game::movement::actor_service_prologue_continues(
                    a[0] != 0,
                    a[1] as u16,
                    a[2] as u16,
                    a[3] as u8,
                    a[4] as u8,
                ),
            )]
        }
        // Dual charge amounts (`0x256e6`): (word12) -> (first, second).
        "plan_dual_charge_amounts" => {
            let (first, second) = crate::game::movement::plan_dual_charge_amounts(a[0] as i16);
            vec![first as u16 as u64, second as u16 as u64]
        }
        // Item class effect gate (`0x23814`): (item_type, class) -> 1 if applies.
        "item_class_effect_applies" => {
            vec![u64::from(crate::game::movement::item_class_effect_applies(
                a[0] as u16,
                a[1] as u8,
            ))]
        }
        // Stat drain ticks (`0x224f0`): (word12) -> ticks.
        "plan_stat_drain_ticks" => {
            vec![crate::game::movement::plan_stat_drain_ticks(a[0] as i16) as u16 as u64]
        }
        // Stat recovery roll (`0x04747`): (roll) -> 1 if continues.
        "stat_recovery_roll_continues" => {
            vec![u64::from(
                crate::game::movement::stat_recovery_roll_continues(a[0] as u16),
            )]
        }
        // Stat recovery delta (`0x04747`): (stat_byte) -> delta.
        "stat_recovery_delta" => {
            vec![crate::game::movement::stat_recovery_delta(a[0] as u8) as u16 as u64]
        }
        // Clamp recovered stat (`0x04747`): (current, delta, max) -> clamped.
        "clamp_stat_recovery" => {
            vec![
                crate::game::movement::clamp_stat_recovery(a[0] as i16, a[1] as i16, a[2] as i16)
                    as u16 as u64,
            ]
        }
        // Clear-effects prologue (`0x25ae4`):
        // (hidden, has_pair, has_paired, paired_0c) -> 1 if continues.
        "actor_clear_effects_prologue_continues" => {
            vec![u64::from(
                crate::game::movement::actor_clear_effects_prologue_continues(
                    a[0] != 0,
                    a[1] != 0,
                    a[2] != 0,
                    a[3] as u16,
                ),
            )]
        }
        // Quarter charge (`0x221e3`): (word12) -> word12/4+1.
        "plan_quarter_charge_amount" => {
            vec![crate::game::movement::plan_quarter_charge_amount(a[0] as i16) as u16 as u64]
        }
        // Duration x30 (`0x221e3`): (word12) -> word12*0x1e+0x1e.
        "plan_scaled_duration_x30" => {
            vec![crate::game::movement::plan_scaled_duration_x30(a[0] as i16) as u16 as u64]
        }
        // Duration x10 (`0x254c9`): (word12) -> word12*0xa.
        "plan_scaled_duration_x10" => {
            vec![crate::game::movement::plan_scaled_duration_x10(a[0] as i16) as u16 as u64]
        }
        // Player match (`0x2346e`): (a_off, a_seg, p_off, p_seg) -> 1 if same.
        "actor_is_current_player" => {
            vec![u64::from(crate::game::movement::actor_is_current_player(
                a[0] as u16,
                a[1] as u16,
                a[2] as u16,
                a[3] as u16,
            ))]
        }
        // Charge transfer exceeds (`0x246ac`): (remaining, child) -> 1 if exceeds.
        "charge_transfer_exceeds" => {
            vec![u64::from(crate::game::movement::charge_transfer_exceeds(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        // Charge transfer remainder (`0x246ac`): (remaining, child) -> remainder.
        "charge_transfer_remainder" => {
            vec![
                crate::game::movement::charge_transfer_remainder(a[0] as i16, a[1] as i16) as u16
                    as u64,
            ]
        }
        // Display mode (`0x1293a`): (mode) -> 1 if == 2.
        "display_mode_is_two" => {
            vec![u64::from(crate::game::movement::display_mode_is_two(
                a[0] as u16,
            ))]
        }
        // Teleport distance (`0x25193`): (ox, oy, x, y) -> 1 if far enough.
        "teleport_candidate_far_enough" => {
            vec![u64::from(
                crate::game::movement::teleport_candidate_far_enough(
                    a[0] as i16,
                    a[1] as i16,
                    a[2] as i16,
                    a[3] as i16,
                ),
            )]
        }
        // Linked record type (`0x1721d`): (seg, off, byte_0f) -> 1 if match.
        "linked_record_is_target_type" => {
            vec![u64::from(
                crate::game::movement::linked_record_is_target_type(
                    a[0] as u16,
                    a[1] as u16,
                    a[2] as u8,
                ),
            )]
        }
        "plan_neg_fifth_charge" => {
            vec![crate::game::movement::plan_neg_fifth_charge(a[0] as i16) as u16 as u64]
        }
        "plan_scaled_duration_x20_plus_30" => {
            vec![crate::game::movement::plan_scaled_duration_x20_plus_30(a[0] as i16) as u16 as u64]
        }
        "plan_negated_charge" => {
            vec![crate::game::movement::plan_negated_charge(a[0] as i16) as u16 as u64]
        }
        "plan_tenth_times_25" => {
            vec![crate::game::movement::plan_tenth_times_25(a[0] as i16) as u16 as u64]
        }
        "plan_neg_double_charge" => {
            vec![crate::game::movement::plan_neg_double_charge(a[0] as i16) as u16 as u64]
        }
        "plan_scaled_duration_x6" => {
            vec![crate::game::movement::plan_scaled_duration_x6(a[0] as i16) as u16 as u64]
        }
        "effect_roll_lt4_continues" => {
            vec![u64::from(crate::game::movement::effect_roll_lt4_continues(
                a[0] as u16,
            ))]
        }
        "actor_word10_not_sentinel" => {
            vec![u64::from(crate::game::movement::actor_word10_not_sentinel(
                a[0] as u16,
            ))]
        }
        "item_table_row_offset" => {
            vec![crate::game::movement::item_table_row_offset(a[0] as u16) as u64]
        }
        "plan_ui_column_width" => {
            vec![
                crate::game::movement::plan_ui_column_width(a[0] as i16, a[1] as i16) as u16 as u64,
            ]
        }
        "plan_status_word_div20" => {
            vec![crate::game::movement::plan_status_word_div20(a[0] as i16) as u16 as u64]
        }
        "plan_scaled_duration_x3" => {
            vec![crate::game::movement::plan_scaled_duration_x3(a[0] as i16) as u16 as u64]
        }
        "effect_roll_lt11_continues" => {
            vec![u64::from(
                crate::game::movement::effect_roll_lt11_continues(a[0] as u16),
            )]
        }
        "actor_class_transform_continues" => {
            vec![u64::from(
                crate::game::movement::actor_class_transform_continues(
                    a[0] as u8,
                    a[1] as u8,
                    a[2] as u16,
                ),
            )]
        }
        "paired_effect_roll_continues" => {
            vec![u64::from(
                crate::game::movement::paired_effect_roll_continues(
                    a[0] != 0,
                    a[1] as u16,
                    a[2] as u16,
                ),
            )]
        }
        "item_type_is_message_variant" => {
            vec![u64::from(
                crate::game::movement::item_type_is_message_variant(a[0] as u16),
            )]
        }
        "actor_class_is_five" => {
            vec![u64::from(crate::game::movement::actor_class_is_five(
                a[0] as u8,
            ))]
        }
        "far_ptr_is_nonzero" => {
            vec![u64::from(crate::game::movement::far_ptr_is_nonzero(
                a[0] as u16,
                a[1] as u16,
            ))]
        }
        "placement_coords_nonzero" => {
            vec![u64::from(crate::game::movement::placement_coords_nonzero(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "text_input_key_is_control" => {
            vec![u64::from(crate::game::movement::text_input_key_is_control(
                a[0] as u16,
            ))]
        }
        "plan_score_percent_base" => {
            vec![crate::game::movement::plan_score_percent_base(a[0] as i16) as u16 as u64]
        }
        "plan_score_percent_adjusted" => {
            vec![
                crate::game::movement::plan_score_percent_adjusted(a[0] as i16, a[1] as i16) as u16
                    as u64,
            ]
        }
        "plan_ui_row_y" => {
            vec![
                crate::game::movement::plan_ui_row_y(a[0] as i16, a[1] as i16, a[2] as i16) as u16
                    as u64,
            ]
        }
        "plan_ui_col_x" => {
            vec![crate::game::movement::plan_ui_col_x(a[0] as i16, a[1] as i16) as u16 as u64]
        }
        "text_attr_is_special" => {
            vec![u64::from(crate::game::movement::text_attr_is_special(
                a[0] as u8,
            ))]
        }
        "far_ptrs_equal" => {
            vec![u64::from(crate::game::movement::far_ptrs_equal(
                a[0] as u16,
                a[1] as u16,
                a[2] as u16,
                a[3] as u16,
            ))]
        }
        "plan_service_table_row" => {
            vec![crate::game::movement::plan_service_table_row(a[0] as u16) as u64]
        }
        "plan_service_entry_offset" => {
            vec![crate::game::movement::plan_service_entry_offset(a[0] as u16) as u64]
        }
        "actor_is_hidden" => {
            vec![u64::from(crate::game::movement::actor_is_hidden(
                a[0] as u8,
            ))]
        }
        "tile_object_far_ptr_present" => {
            vec![u64::from(
                crate::game::movement::tile_object_far_ptr_present(a[0] as u16, a[1] as u16),
            )]
        }
        "display_mode_is_one" => {
            vec![u64::from(crate::game::movement::display_mode_is_one(
                a[0] as u16,
            ))]
        }
        "linked_entry_type_matches" => {
            vec![u64::from(crate::game::movement::linked_entry_type_matches(
                a[0] as u16,
                a[1] as u16,
            ))]
        }
        "linked_entry_charge_is_zero" => {
            vec![u64::from(
                crate::game::movement::linked_entry_charge_is_zero(a[0] as u16),
            )]
        }
        "alloc_stack_nonempty" => {
            vec![u64::from(crate::game::movement::alloc_stack_nonempty(
                a[0] as u16,
            ))]
        }
        "terrain_code_is_two" => {
            vec![u64::from(crate::game::movement::terrain_code_is_two(
                a[0] as u16,
            ))]
        }
        "plan_depth_spawn_threshold" => {
            vec![crate::game::movement::plan_depth_spawn_threshold(a[0] as i16) as u16 as u64]
        }
        "player_flag4_message_applies" => {
            vec![u64::from(
                crate::game::movement::player_flag4_message_applies(a[0] != 0, a[1] as u8),
            )]
        }
        "tile_effect_far_ptr_present" => {
            vec![u64::from(
                crate::game::movement::tile_effect_far_ptr_present(a[0] as u16, a[1] as u16),
            )]
        }
        "effect_roll_lt8_continues" => {
            vec![u64::from(crate::game::movement::effect_roll_lt8_continues(
                a[0] as u16,
            ))]
        }
        "key_not_escape_continues" => {
            vec![u64::from(crate::game::movement::key_not_escape_continues(
                a[0] as u16,
            ))]
        }
        "key_gt_escape_continues" => {
            vec![u64::from(crate::game::movement::key_gt_escape_continues(
                a[0] as u16,
            ))]
        }
        "plan_ui_y_scaled" => {
            vec![crate::game::movement::plan_ui_y_scaled(a[0] as i16, a[1] as i16) as u16 as u64]
        }
        "linked_record_word_a_is_zero" => {
            vec![u64::from(
                crate::game::movement::linked_record_word_a_is_zero(a[0] as u16),
            )]
        }
        "ui_panel_flag_nonzero" => {
            vec![u64::from(crate::game::movement::ui_panel_flag_nonzero(
                a[0] as u16,
            ))]
        }
        "key_is_space" => {
            vec![u64::from(crate::game::movement::key_is_space(a[0] as u16))]
        }
        "plan_ui_panel_y" => {
            vec![
                crate::game::movement::plan_ui_panel_y(a[0] as i16, a[1] as i16, a[2] as i16) as u16
                    as u64,
            ]
        }
        "plan_ui_base_x20" => {
            vec![crate::game::movement::plan_ui_base_x20(a[0] as i16) as u16 as u64]
        }
        "plan_ui_half_row_y" => {
            vec![crate::game::movement::plan_ui_half_row_y(a[0] as i16, a[1] as i16) as u16 as u64]
        }
        "plan_placement_roll_plus2" => {
            vec![crate::game::movement::plan_placement_roll_plus2(a[0] as u16) as u64]
        }
        "tile_object_id_nonzero" => {
            vec![u64::from(crate::game::movement::tile_object_id_nonzero(
                a[0] as u16,
            ))]
        }
        "actor_flag2d_bit1" => {
            vec![u64::from(crate::game::movement::actor_flag2d_bit1(
                a[0] as u8,
            ))]
        }
        "actor_flag30_bit4" => {
            vec![u64::from(crate::game::movement::actor_flag30_bit4(
                a[0] as u8,
            ))]
        }
        "actor_flag30_bit2" => {
            vec![u64::from(crate::game::movement::actor_flag30_bit2(
                a[0] as u8,
            ))]
        }
        "actor_flag30_bit7" => {
            vec![u64::from(crate::game::movement::actor_flag30_bit7(
                a[0] as u8,
            ))]
        }
        "actor_flag30_bit5" => {
            vec![u64::from(crate::game::movement::actor_flag30_bit5(
                a[0] as u8,
            ))]
        }
        "spawn_count_arg_nonzero" => {
            vec![u64::from(crate::game::movement::spawn_count_arg_nonzero(
                a[0] as u16,
            ))]
        }
        "plan_spawn_budget_from_depth" => {
            vec![crate::game::movement::plan_spawn_budget_from_depth(a[0] as i16) as u16 as u64]
        }
        "plan_depth_arg_or_default" => {
            vec![
                crate::game::movement::plan_depth_arg_or_default(a[0] as i16, a[1] as i16) as u16
                    as u64,
            ]
        }
        "depth_above_30" => {
            vec![u64::from(crate::game::movement::depth_above_30(
                a[0] as i16,
            ))]
        }
        "clamp_depth_1_to_30" => {
            vec![crate::game::movement::clamp_depth_1_to_30(a[0] as i16) as u16 as u64]
        }
        "plan_spawn_seed_from_arg" => {
            vec![crate::game::movement::plan_spawn_seed_from_arg(a[0] as i16) as u16 as u64]
        }
        "plan_spawn_seed_famine_clamp" => {
            vec![
                crate::game::movement::plan_spawn_seed_famine_clamp(a[0] as i16, a[1] != 0) as u16
                    as u64,
            ]
        }
        "mapgen_roll_branch_in_range" => {
            vec![u64::from(
                crate::game::movement::mapgen_roll_branch_in_range(a[0] as u16),
            )]
        }
        "effect_roll_lt2_continues" => {
            vec![u64::from(crate::game::movement::effect_roll_lt2_continues(
                a[0] as u16,
            ))]
        }
        "service_flag_bit1" => {
            vec![u64::from(crate::game::movement::service_flag_bit1(
                a[0] as u16,
            ))]
        }
        "service_flag_bits3_4" => {
            vec![u64::from(crate::game::movement::service_flag_bits3_4(
                a[0] as u16,
            ))]
        }
        "dialog_ready_flag_nonzero" => {
            vec![u64::from(crate::game::movement::dialog_ready_flag_nonzero(
                a[0] as u16,
            ))]
        }
        "plan_tile_flag_row_offset" => {
            vec![crate::game::movement::plan_tile_flag_row_offset(a[0] as u16) as u64]
        }
        "plan_tile_map_row_offset" => {
            vec![crate::game::movement::plan_tile_map_row_offset(a[0] as u16) as u64]
        }
        "terrain_code_is_eight" => {
            vec![u64::from(crate::game::movement::terrain_code_is_eight(
                a[0] as u16,
            ))]
        }
        "terrain_code_is_three" => {
            vec![u64::from(crate::game::movement::terrain_code_is_three(
                a[0] as u16,
            ))]
        }
        "actor_flag2d_bit4" => {
            vec![u64::from(crate::game::movement::actor_flag2d_bit4(
                a[0] as u8,
            ))]
        }
        "actor_flag2d_bit5" => {
            vec![u64::from(crate::game::movement::actor_flag2d_bit5(
                a[0] as u8,
            ))]
        }
        "actor_flag2d_bit6" => {
            vec![u64::from(crate::game::movement::actor_flag2d_bit6(
                a[0] as u8,
            ))]
        }
        "plan_odd_even_service_id" => {
            vec![crate::game::movement::plan_odd_even_service_id(a[0] as u16) as u64]
        }
        "signed_index_is_negative" => {
            vec![u64::from(crate::game::movement::signed_index_is_negative(
                a[0] as i16,
            ))]
        }
        "dir_index_is_five" => {
            vec![u64::from(crate::game::movement::dir_index_is_five(
                a[0] as u16,
            ))]
        }
        "abs_delta_at_least" => {
            vec![u64::from(crate::game::movement::abs_delta_at_least(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "deltas_within_one" => {
            vec![u64::from(crate::game::movement::deltas_within_one(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "byte_is_zero" => {
            vec![u64::from(crate::game::movement::byte_is_zero(a[0] as u8))]
        }
        "slot_index_below_40" => {
            vec![u64::from(crate::game::movement::slot_index_below_40(
                a[0] as u16,
            ))]
        }
        "charge_word_positive" => {
            vec![u64::from(crate::game::movement::charge_word_positive(
                a[0] as i16,
            ))]
        }
        "charge_word_below_10" => {
            vec![u64::from(crate::game::movement::charge_word_below_10(
                a[0] as i16,
            ))]
        }
        "effect_roll_lt9_continues" => {
            vec![u64::from(crate::game::movement::effect_roll_lt9_continues(
                a[0] as u16,
            ))]
        }
        "arg_above_40" => {
            vec![u64::from(crate::game::movement::arg_above_40(a[0] as i16))]
        }
        "effect_roll_lt16_continues" => {
            vec![u64::from(
                crate::game::movement::effect_roll_lt16_continues(a[0] as u16),
            )]
        }
        "tile_flag_bit1" => {
            vec![u64::from(crate::game::movement::tile_flag_bit1(a[0] as u8))]
        }
        "actor_flag2d_bit2" => {
            vec![u64::from(crate::game::movement::actor_flag2d_bit2(
                a[0] as u8,
            ))]
        }
        "signed_delta_below_two" => {
            vec![u64::from(crate::game::movement::signed_delta_below_two(
                a[0] as i16,
            ))]
        }
        "arg_above_four" => {
            vec![u64::from(crate::game::movement::arg_above_four(
                a[0] as u16,
            ))]
        }
        "plan_delta_sign_unit" => {
            vec![crate::game::movement::plan_delta_sign_unit(a[0] as i16) as u16 as u64]
        }
        "item_type_clear_high_bit" => {
            vec![crate::game::movement::item_type_clear_high_bit(a[0] as u16) as u64]
        }
        "word_not_sentinel_80" => {
            vec![u64::from(crate::game::movement::word_not_sentinel_80(
                a[0] as u16,
            ))]
        }
        "byte_is_space_code" => {
            vec![u64::from(crate::game::movement::byte_is_space_code(
                a[0] as u8,
            ))]
        }
        "actor_class_byte_is_zero" => {
            vec![u64::from(crate::game::movement::actor_class_byte_is_zero(
                a[0] as u8,
            ))]
        }
        "actor_class_in_special_set" => {
            vec![u64::from(
                crate::game::movement::actor_class_in_special_set(a[0] as u8),
            )]
        }
        "arg_nonnegative" => {
            vec![u64::from(crate::game::movement::arg_nonnegative(
                a[0] as i16,
            ))]
        }
        "key_is_yes" => {
            vec![u64::from(crate::game::movement::key_is_yes(a[0] as u16))]
        }
        "menu_flag_nonzero" => {
            vec![u64::from(crate::game::movement::menu_flag_nonzero(
                a[0] as u16,
            ))]
        }
        "arg_at_most_20" => {
            vec![u64::from(crate::game::movement::arg_at_most_20(
                a[0] as u16,
            ))]
        }
        "linked_type_is_eleven" => {
            vec![u64::from(crate::game::movement::linked_type_is_eleven(
                a[0] as u16,
            ))]
        }
        "charge_word_nonzero" => {
            vec![u64::from(crate::game::movement::charge_word_nonzero(
                a[0] as u16,
            ))]
        }
        "effect_roll_lt4_from_ten_continues" => {
            vec![u64::from(
                crate::game::movement::effect_roll_lt4_from_ten_continues(a[0] as u16),
            )]
        }
        "effect_roll_ge2_continues" => {
            vec![u64::from(crate::game::movement::effect_roll_ge2_continues(
                a[0] as u16,
            ))]
        }
        "amount_above_four" => {
            vec![u64::from(crate::game::movement::amount_above_four(
                a[0] as i16,
            ))]
        }
        "record_flag_bit4" => {
            vec![u64::from(crate::game::movement::record_flag_bit4(
                a[0] as u16,
            ))]
        }
        "item_type_is_804f" => {
            vec![u64::from(crate::game::movement::item_type_is_804f(
                a[0] as u16,
            ))]
        }
        "item_type_is_8051" => {
            vec![u64::from(crate::game::movement::item_type_is_8051(
                a[0] as u16,
            ))]
        }
        "table_word_is_ff" => {
            vec![u64::from(crate::game::movement::table_word_is_ff(
                a[0] as u16,
            ))]
        }
        "counter_below_50000" => {
            vec![u64::from(crate::game::movement::counter_below_50000(
                a[0] as u16,
            ))]
        }
        "timing_delta_below_20" => {
            vec![u64::from(crate::game::movement::timing_delta_below_20(
                a[0] as u16,
            ))]
        }
        "ui_table_entry_nonzero" => {
            vec![u64::from(crate::game::movement::ui_table_entry_nonzero(
                a[0] as u16,
            ))]
        }
        "plan_ui_table_offset" => {
            vec![crate::game::movement::plan_ui_table_offset(a[0] as u16, a[1] as u16) as u64]
        }
        "plan_slot_stride6" => {
            vec![crate::game::movement::plan_slot_stride6(a[0] as u16) as u64]
        }
        "slot_index_below_nine" => {
            vec![u64::from(crate::game::movement::slot_index_below_nine(
                a[0] as u16,
            ))]
        }
        "clamp_charge_nonnegative" => {
            vec![crate::game::movement::clamp_charge_nonnegative(a[0] as i16) as u16 as u64]
        }
        "effect_roll_ge13_continues" => {
            vec![u64::from(
                crate::game::movement::effect_roll_ge13_continues(a[0] as u16),
            )]
        }
        "bytes_equal" => {
            vec![u64::from(crate::game::movement::bytes_equal(
                a[0] as u8, a[1] as u8,
            ))]
        }
        "signed_delta_nonzero" => {
            vec![u64::from(crate::game::movement::signed_delta_nonzero(
                a[0] as i16,
            ))]
        }
        "plan_viewport_scaled_delta" => {
            vec![crate::game::movement::plan_viewport_scaled_delta(
                a[0] as i16,
                a[1] as i16,
                a[2] as i16,
            ) as u16 as u64]
        }
        "counter_below_limit" => {
            vec![u64::from(crate::game::movement::counter_below_limit(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "plan_service_row_stride11" => {
            vec![crate::game::movement::plan_service_row_stride11(a[0] as u16) as u64]
        }
        "record_flag_bit14" => {
            vec![u64::from(crate::game::movement::record_flag_bit14(
                a[0] as u16,
            ))]
        }
        "signed_ge" => {
            vec![u64::from(crate::game::movement::signed_ge(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "word_is_minus_one" => {
            vec![u64::from(crate::game::movement::word_is_minus_one(
                a[0] as u16,
            ))]
        }
        "word_is_nonzero" => {
            vec![u64::from(crate::game::movement::word_is_nonzero(
                a[0] as u16,
            ))]
        }
        "plan_ui_y_times3" => {
            vec![crate::game::movement::plan_ui_y_times3(a[0] as i16) as u16 as u64]
        }
        "plan_ptr_table_index4" => {
            vec![crate::game::movement::plan_ptr_table_index4(a[0] as u16) as u64]
        }
        "plan_rect_extent" => {
            vec![crate::game::movement::plan_rect_extent(a[0] as i16, a[1] as i16) as u16 as u64]
        }
        "plan_span_length" => {
            vec![crate::game::movement::plan_span_length(a[0] as i16, a[1] as i16) as u16 as u64]
        }
        "index_at_most" => {
            vec![u64::from(crate::game::movement::index_at_most(
                a[0] as i16,
                a[1] as i16,
            ))]
        }
        "plan_cursor_adjusted" => {
            vec![crate::game::movement::plan_cursor_adjusted(a[0] as u8, a[1] as u8) as u64]
        }
        "plan_index_minus_one" => {
            vec![crate::game::movement::plan_index_minus_one(a[0] as u16) as u64]
        }
        "word_is_zero" => {
            vec![u64::from(crate::game::movement::word_is_zero(a[0] as u16))]
        }
        "plan_panel_size_12x30" => {
            let (w, h) = crate::game::movement::plan_panel_size_12x30();
            vec![w as u64, h as u64]
        }
        "dos_ah_get_date" => {
            vec![crate::game::movement::dos_ah_get_date() as u64]
        }
        "dos_ah_get_time" => {
            vec![crate::game::movement::dos_ah_get_time() as u64]
        }
        "dos_ah_set_date" => {
            vec![crate::game::movement::dos_ah_set_date() as u64]
        }
        "dos_ah_set_time" => {
            vec![crate::game::movement::dos_ah_set_time() as u64]
        }
        "platform_alt_dispatch" => {
            vec![u64::from(crate::game::movement::platform_alt_dispatch(
                a[0] as u8,
                a[1] as u16,
            ))]
        }
        "plan_speaker_pit_divisor" => {
            match crate::game::movement::plan_speaker_pit_divisor(a[0] as u16) {
                Some(d) => vec![1, d as u64],
                None => vec![0, 0],
            }
        }
        "speaker_port_mask_off" => {
            vec![crate::game::movement::speaker_port_mask_off(a[0] as u8) as u64]
        }
        "clear_byte_zero" => {
            vec![crate::game::movement::clear_byte_zero() as u64]
        }
        "plan_const_one" => {
            vec![crate::game::movement::plan_const_one() as u64]
        }
        "plan_date_year_bias" => {
            vec![crate::game::movement::plan_date_year_bias(a[0] as u16) as u64]
        }
        "plan_leap_day_adjust" => {
            vec![u64::from(crate::game::movement::plan_leap_day_adjust(
                a[0] as i8,
                a[1] as u16,
            ))]
        }
        "plan_day_index_times24" => {
            vec![crate::game::movement::plan_day_index_times24(a[0] as u16, a[1] as u8) as u64]
        }
        "bios_key_mode_is_one" => {
            vec![u64::from(crate::game::movement::bios_key_mode_is_one(
                a[0] as u8,
            ))]
        }
        _ => Vec::new(),
    }
}
