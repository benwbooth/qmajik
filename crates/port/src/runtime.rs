//! Arithmetic the 1991 compiler had to write by hand.
//!
//! An 8086 has no 32-bit multiply and cannot divide 32 bits by 32, so its
//! runtime library spends dozens of instructions on things that are operators
//! here. What survives the move is not the method but the *rule* -- which way a
//! remainder leans, what a truncating multiply drops.

/// A truncating 32-bit multiply.
///
/// The original works in three 16-bit partial products and discards the upper
/// halves of the two cross terms, which is exactly what wrapping gives.
pub fn long_multiply(a: u32, b: u32) -> u32 {
    a.wrapping_mul(b)
}

/// A signed 32-bit remainder.
///
/// The remainder takes the sign of the dividend and never the divisor, which is
/// the rule the original spends four instructions preserving.
pub fn long_remainder(dividend: i32, divisor: i32) -> i32 {
    if divisor == 0 {
        return 0;
    }
    dividend.wrapping_rem(divisor)
}

/// The multiplier and increment of Borland's generator, as they appear as
/// immediates in the original.
const RANDOM_MULTIPLIER: u32 = 0x015A_4E35;
const RANDOM_INCREMENT: u32 = 1;

/// Advance the seed and take the next value.
///
/// The value is the seed's upper half with the sign bit masked off, which is
/// what gives the documented range of nought to 32767. The new seed is returned
/// rather than stored, so where it lives stays the caller's business.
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
        assert_eq!(long_multiply(0x0000_4E35, 0x015A_0000), 0xB3A2_0000);
    }

    #[test]
    fn the_remainder_follows_the_dividend_not_the_divisor() {
        assert_eq!(long_remainder(-7, 3), -1);
        assert_eq!(long_remainder(7, -3), 1);
        assert_eq!(long_remainder(-7, -3), -1);
    }

    #[test]
    fn random_matches_the_published_borland_sequence() {
        let mut seed = 1u32;
        let mut got = Vec::new();
        for _ in 0..5 {
            let (next, value) = next_random(seed);
            seed = next;
            got.push(value);
        }
        assert_eq!(got, vec![346, 130, 10982, 1090, 11656]);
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
}
