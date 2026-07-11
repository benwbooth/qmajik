pub fn one_to_inclusive(limit: u16, raw_random: u16) -> u16 {
    if limit == 0 {
        1
    } else {
        raw_random % limit + 1
    }
}

/// The ORIGINAL game generator, decoded from `3eff:001e` (flat `0x3F00E`):
/// Borland C's `rand()` — 32-bit seed at `[5340:0000]`, stepped as
/// `seed = seed * 0x015A4E35 + 1`, returning `(seed >> 16) & 0x7FFF`.
/// Byte-exact against the original (differentially oracle-verified).
#[derive(Debug, Clone)]
pub struct Rng(u32);

impl Rng {
    pub fn new(seed: u32) -> Self {
        Self(seed)
    }

    /// The current 32-bit seed (for stream-position diagnostics).
    pub fn state(&self) -> u32 {
        self.0
    }

    /// A raw random value — the original `rand()` step (`0x3F00E`).
    pub fn next_raw(&mut self) -> u16 {
        self.0 = self.0.wrapping_mul(0x015A_4E35).wrapping_add(1);
        ((self.0 >> 16) & 0x7fff) as u16
    }

    /// A `1..=limit` roll (`one_to_inclusive` over a fresh raw value).
    pub fn one_to(&mut self, limit: u16) -> u16 {
        #[cfg(debug_assertions)]
        if let Ok(path) = std::env::var("QMAJIK_RNGLOG") {
            use std::io::Write;
            let mut f = std::fs::OpenOptions::new()
                .create(true)
                .append(true)
                .open(path)
                .unwrap();
            // (limit, pre-draw state[, caller]) — mirrors the emu_boot draw
            // trace so the sequences diff line-for-line; the caller column
            // names the port function for each draw (the original side logs
            // the asm call site).
            let bt = std::backtrace::Backtrace::force_capture().to_string();
            let mut caller = String::new();
            let mut lines = bt.lines().peekable();
            while let Some(l) = lines.next() {
                if let Some(idx) = l.find("qmajik::game::") {
                    let rest = &l[idx + 14..];
                    if rest.starts_with("rng") {
                        continue;
                    }
                    caller = rest.trim_end_matches(char::is_numeric).to_string();
                    if let Some(at) = lines.peek().and_then(|n| n.trim().strip_prefix("at ")) {
                        // keep only file:line, drop the leading path noise
                        let short = at.rsplit('/').next().unwrap_or(at);
                        caller = format!("{caller}@{short}");
                    }
                    break;
                }
            }
            writeln!(f, "{},{:#010x},{}", limit, self.state(), caller).unwrap();
        }
        // The original's limit-0 early-out (`0x7a5f..0x7a68`): ax=1 with
        // NO rand() step — a limit-0 call must not consume a raw draw.
        if limit == 0 {
            return 1;
        }
        one_to_inclusive(limit, self.next_raw())
    }
}

/// Translation of the centered random helper `07a8d`. It rolls
/// [`one_to_inclusive`] on `range` (`07a53`), adds `base`, then subtracts the
/// signed `range / 2`, yielding a value centered on `base` with spread up to
/// ±`range/2`. The DOS routine uses 16-bit wrapping arithmetic and a signed
/// division for the half-range.
pub fn centered_roll(base: i16, range: i16, raw_random: u16) -> i16 {
    let roll = one_to_inclusive(range as u16, raw_random) as i16;
    roll.wrapping_add(base).wrapping_sub(range / 2)
}

/// Roll limit and character base used by the in-place text scramble `0decf`.
pub const SCRAMBLE_ROLL_LIMIT: u16 = 0x3a;
pub const SCRAMBLE_CHAR_BASE: u8 = 0x40;

/// Translation of the in-place text scramble `0decf`. For each byte of `buffer`
/// up to the first `0` terminator it overwrites the byte with
/// `one_to_inclusive(0x3a, raw) + 0x40` (`07a53`) — a character in `0x41..=0x7a`
/// — preserving the original string length. Bytes at and past the terminator are
/// left untouched. The DOS routine returns `0`.
pub fn scramble_text_in_place(buffer: &mut [u8], mut next_raw_random: impl FnMut() -> u16) {
    for byte in buffer.iter_mut() {
        if *byte == 0 {
            break;
        }
        let roll = one_to_inclusive(SCRAMBLE_ROLL_LIMIT, next_raw_random()) as u8;
        *byte = roll.wrapping_add(SCRAMBLE_CHAR_BASE);
    }
}

pub fn roll_sum_with(
    base: u16,
    count: i16,
    limit: u16,
    mut one_to_limit: impl FnMut(u16) -> u16,
) -> u16 {
    if limit == 0 {
        return base;
    }

    let mut total = base;
    for _ in 0..count.max(0) {
        total = total.wrapping_add(one_to_limit(limit));
    }

    total
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn centered_roll_centers_on_base() {
        // range 6 -> half 3; roll is one_to_inclusive(6, raw) = raw%6 + 1.
        assert_eq!(centered_roll(10, 6, 0), 8); // roll 1 -> 1 + 10 - 3
        assert_eq!(centered_roll(10, 6, 3), 11); // roll 4 -> 4 + 10 - 3
        assert_eq!(centered_roll(10, 6, 5), 13); // roll 6 -> 6 + 10 - 3
    }

    #[test]
    fn centered_roll_range_zero_rolls_one() {
        // one_to_inclusive(0, _) == 1, half == 0.
        assert_eq!(centered_roll(10, 0, 42), 11);
    }

    #[test]
    fn scramble_text_in_place_replaces_up_to_terminator() {
        let mut buffer = [b'A', b'B', 0, b'C', b'D'];
        let raws = [0u16, 5];
        let mut index = 0;
        scramble_text_in_place(&mut buffer, || {
            let raw = raws[index];
            index += 1;
            raw
        });

        // roll 1 -> 0x41 'A', roll 6 -> 0x46 'F'; bytes at/after the 0 untouched.
        assert_eq!(buffer, [0x41, 0x46, 0, b'C', b'D']);
    }

    #[test]
    fn zero_limit_returns_one_like_original() {
        assert_eq!(one_to_inclusive(0, 0), 1);
        assert_eq!(one_to_inclusive(0, 1234), 1);
    }

    #[test]
    fn positive_limit_maps_raw_random_to_one_based_range() {
        assert_eq!(one_to_inclusive(6, 0), 1);
        assert_eq!(one_to_inclusive(6, 5), 6);
        assert_eq!(one_to_inclusive(6, 6), 1);
        assert_eq!(one_to_inclusive(6, 17), 6);
    }

    #[test]
    fn roll_sum_with_matches_original_zero_limit_return() {
        let mut calls = 0;
        let result = roll_sum_with(17, 3, 0, |_| {
            calls += 1;
            99
        });

        assert_eq!(result, 17);
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_sum_with_matches_original_nonpositive_count() {
        let mut calls = 0;
        let result = roll_sum_with(17, -1, 6, |_| {
            calls += 1;
            99
        });

        assert_eq!(result, 17);
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_sum_with_matches_original_adds_one_based_rolls() {
        let rolls = [2, 5, 1];
        let mut index = 0;
        let result = roll_sum_with(10, 3, 6, |limit| {
            assert_eq!(limit, 6);
            let roll = rolls[index];
            index += 1;
            roll
        });

        assert_eq!(result, 18);
        assert_eq!(index, 3);
    }

    #[test]
    fn roll_sum_with_matches_original_wrapping_addition() {
        let mut calls = 0;
        let result = roll_sum_with(0xfffe, 2, 6, |_| {
            calls += 1;
            2
        });

        assert_eq!(result, 2);
        assert_eq!(calls, 2);
    }
}
