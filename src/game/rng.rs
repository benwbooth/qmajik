pub fn one_to_inclusive(limit: u16, raw_random: u16) -> u16 {
    if limit == 0 {
        1
    } else {
        raw_random % limit + 1
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn zero_limit_returns_one_like_function_07a53() {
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
}
