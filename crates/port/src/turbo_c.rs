//! Runtime-library routines Turbo C linked into the program.
//!
//! These are not game logic, but they run constantly and they are the simplest
//! things in the binary, which makes them the right place to prove the
//! porting mechanism before anything subtle depends on it.

/// Original: MAJIK+0x03F66, entered by far call, 14,854 times from 5 sites in
/// a short session.
///
/// Turbo C's 32-bit multiply helper. The original receives one operand in
/// DX:AX and the other in CX:BX, and works in three 16-bit partial products
/// because an 8086 has no wider multiply: the two cross terms only contribute
/// to the upper half, so their own upper halves are discarded and the whole
/// thing is a truncating 32-bit multiply.
pub fn long_multiply(a: u32, b: u32) -> u32 {
    a.wrapping_mul(b)
}

/// The multiplier and increment of Borland's linear congruential generator,
/// as they appear as immediates in the original.
const RANDOM_MULTIPLIER: u32 = 0x015A_4E35;
const RANDOM_INCREMENT: u32 = 1;

/// Original: MAJIK+0x03F00E, entered by far call, 14,850 times from 21 sites.
///
/// `rand`. Advances the stored seed and returns its upper half with the sign
/// bit masked off, which is what gives the documented range of 0 to 32767.
/// The original reaches its seed through a fixed data segment and calls
/// [`long_multiply`] to do the arithmetic.
///
/// Returns the new seed alongside the value, so the caller decides where the
/// seed lives rather than this function reaching for it.
pub fn next_random(seed: u32) -> (u32, u16) {
    let seed = seed
        .wrapping_mul(RANDOM_MULTIPLIER)
        .wrapping_add(RANDOM_INCREMENT);
    (seed, ((seed >> 16) & 0x7FFF) as u16)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn multiply_truncates_to_32_bits() {
        assert_eq!(long_multiply(0x0001_0000, 0x0001_0000), 0);
        assert_eq!(long_multiply(0xFFFF_FFFF, 2), 0xFFFF_FFFE);
        // The full product is 0x69_B3A2_0000, so everything above 32 bits is
        // dropped -- which is the behaviour the original's discarded partial
        // products give.
        assert_eq!(long_multiply(0x0000_4E35, 0x015A_0000), 0xB3A2_0000);
    }

    #[test]
    fn random_stays_inside_the_documented_range() {
        let mut seed = 1u32;
        for _ in 0..10_000 {
            let (next, value) = next_random(seed);
            assert!(value <= 32_767);
            seed = next;
        }
    }

    #[test]
    fn random_matches_the_published_borland_sequence() {
        // Seeding with 1 is the documented default, and these are the first
        // values Borland's generator produces from it.
        let mut seed = 1u32;
        let mut got = Vec::new();
        for _ in 0..5 {
            let (next, value) = next_random(seed);
            seed = next;
            got.push(value);
        }
        assert_eq!(got, vec![346, 130, 10982, 1090, 11656]);
    }
}
