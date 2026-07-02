#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Direction {
    DownLeft = 1,
    Down = 2,
    DownRight = 3,
    Left = 4,
    Right = 6,
    UpLeft = 7,
    Up = 8,
    UpRight = 9,
}

impl Direction {
    pub fn from_delta(dx: i16, dy: i16) -> Option<Self> {
        match (sign(dx), sign(dy)) {
            (-1, 1) => Some(Self::DownLeft),
            (0, 1) => Some(Self::Down),
            (1, 1) => Some(Self::DownRight),
            (-1, 0) => Some(Self::Left),
            (1, 0) => Some(Self::Right),
            (-1, -1) => Some(Self::UpLeft),
            (0, -1) => Some(Self::Up),
            (1, -1) => Some(Self::UpRight),
            _ => None,
        }
    }

    pub const fn keypad(self) -> u8 {
        self as u8
    }
}

fn sign(value: i16) -> i16 {
    match value.cmp(&0) {
        std::cmp::Ordering::Less => -1,
        std::cmp::Ordering::Equal => 0,
        std::cmp::Ordering::Greater => 1,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn direction_numbers_match_function_04b4d_tables() {
        let cases = [
            ((-5, 7), Direction::DownLeft),
            ((0, 7), Direction::Down),
            ((5, 7), Direction::DownRight),
            ((-5, 0), Direction::Left),
            ((5, 0), Direction::Right),
            ((-5, -7), Direction::UpLeft),
            ((0, -7), Direction::Up),
            ((5, -7), Direction::UpRight),
        ];

        for ((dx, dy), direction) in cases {
            assert_eq!(Direction::from_delta(dx, dy), Some(direction));
            assert_eq!(
                Direction::from_delta(dx.signum(), dy.signum()),
                Some(direction)
            );
        }
    }

    #[test]
    fn zero_delta_matches_original_no_direction_return() {
        assert_eq!(Direction::from_delta(0, 0), None);
    }
}
