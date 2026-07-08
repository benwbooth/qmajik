//! Differential-test dispatch: maps a function name + `u64` argument vector to
//! the REAL ported implementation and returns its result vector. Used by
//! `tools/difftest.py`, which fuzzes each function and diffs this against the
//! original executed in Unicorn (return value AND side effects).
//!
//! Every entry here corresponds to one original function. Grow this table as
//! functions are ported/verified — it IS the machine-checkable mapping. Results
//! are `u64` columns whose meaning is fixed per function and documented at the
//! `difftest.py` descriptor (e.g. `[return, new_seed]`).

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
        _ => Vec::new(),
    }
}
