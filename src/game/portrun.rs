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
        // 1:1 parity fns (src/game/parity.rs). `0x0e22d`: descriptor-run length —
        // (record_flat, threshold, bound) -> stop index.
        "sub_0e22d" => {
            vec![crate::game::parity::sub_0e22d(a[0] as usize, a[1] as i16, a[2] as i16) as u16 as u64]
        }
        _ => Vec::new(),
    }
}
