pub fn one_to_inclusive(limit: u16, raw_random: u16) -> u16 {
    if limit == 0 {
        1
    } else {
        raw_random % limit + 1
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

    #[test]
    fn roll_sum_with_matches_function_05923_zero_limit_return() {
        let mut calls = 0;
        let result = roll_sum_with(17, 3, 0, |_| {
            calls += 1;
            99
        });

        assert_eq!(result, 17);
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_sum_with_matches_function_05923_nonpositive_count() {
        let mut calls = 0;
        let result = roll_sum_with(17, -1, 6, |_| {
            calls += 1;
            99
        });

        assert_eq!(result, 17);
        assert_eq!(calls, 0);
    }

    #[test]
    fn roll_sum_with_matches_function_05923_adds_one_based_rolls() {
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
    fn roll_sum_with_matches_function_05923_wrapping_addition() {
        let mut calls = 0;
        let result = roll_sum_with(0xfffe, 2, 6, |_| {
            calls += 1;
            2
        });

        assert_eq!(result, 2);
        assert_eq!(calls, 2);
    }
}
