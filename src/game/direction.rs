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

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct MapStepDelta {
    pub dx: i16,
    pub dy: i16,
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

    /// Inverse of [`Self::keypad`]: 1-based keypad code → direction (5 and
    /// out-of-range are `None`).
    pub const fn from_keypad(keypad: u8) -> Option<Self> {
        Some(match keypad {
            1 => Self::DownLeft,
            2 => Self::Down,
            3 => Self::DownRight,
            4 => Self::Left,
            6 => Self::Right,
            7 => Self::UpLeft,
            8 => Self::Up,
            9 => Self::UpRight,
            _ => return None,
        })
    }

    pub const fn map_delta(self) -> MapStepDelta {
        match self {
            Self::DownLeft => MapStepDelta { dx: -1, dy: 1 },
            Self::Down => MapStepDelta { dx: 0, dy: 1 },
            Self::DownRight => MapStepDelta { dx: 1, dy: 1 },
            Self::Left => MapStepDelta { dx: -1, dy: 0 },
            Self::Right => MapStepDelta { dx: 1, dy: 0 },
            Self::UpLeft => MapStepDelta { dx: -1, dy: -1 },
            Self::Up => MapStepDelta { dx: 0, dy: -1 },
            Self::UpRight => MapStepDelta { dx: 1, dy: -1 },
        }
    }

    pub const fn screen_clockwise_neighbor(self) -> Self {
        match self {
            Self::DownLeft => Self::Left,
            Self::Down => Self::DownLeft,
            Self::DownRight => Self::Down,
            Self::Left => Self::UpLeft,
            Self::Right => Self::DownRight,
            Self::UpLeft => Self::Up,
            Self::Up => Self::UpRight,
            Self::UpRight => Self::Right,
        }
    }

    pub const fn screen_counterclockwise_neighbor(self) -> Self {
        match self {
            Self::DownLeft => Self::Down,
            Self::Down => Self::DownRight,
            Self::DownRight => Self::Right,
            Self::Left => Self::DownLeft,
            Self::Right => Self::UpRight,
            Self::UpLeft => Self::Left,
            Self::Up => Self::UpLeft,
            Self::UpRight => Self::Up,
        }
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
    fn direction_numbers_match_original_tables() {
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

    #[test]
    fn map_deltas_match_original_direction_tables() {
        let cases = [
            (Direction::DownLeft, MapStepDelta { dx: -1, dy: 1 }),
            (Direction::Down, MapStepDelta { dx: 0, dy: 1 }),
            (Direction::DownRight, MapStepDelta { dx: 1, dy: 1 }),
            (Direction::Left, MapStepDelta { dx: -1, dy: 0 }),
            (Direction::Right, MapStepDelta { dx: 1, dy: 0 }),
            (Direction::UpLeft, MapStepDelta { dx: -1, dy: -1 }),
            (Direction::Up, MapStepDelta { dx: 0, dy: -1 }),
            (Direction::UpRight, MapStepDelta { dx: 1, dy: -1 }),
        ];

        for (direction, expected) in cases {
            assert_eq!(direction.map_delta(), expected);
        }
    }

    #[test]
    fn screen_clockwise_neighbors_match_original_side_step_table() {
        let cases = [
            (Direction::DownLeft, Direction::Left),
            (Direction::Down, Direction::DownLeft),
            (Direction::DownRight, Direction::Down),
            (Direction::Left, Direction::UpLeft),
            (Direction::Right, Direction::DownRight),
            (Direction::UpLeft, Direction::Up),
            (Direction::Up, Direction::UpRight),
            (Direction::UpRight, Direction::Right),
        ];

        for (direction, expected) in cases {
            assert_eq!(direction.screen_clockwise_neighbor(), expected);
        }
    }

    #[test]
    fn screen_counterclockwise_neighbors_match_original_side_step_table() {
        let cases = [
            (Direction::DownLeft, Direction::Down),
            (Direction::Down, Direction::DownRight),
            (Direction::DownRight, Direction::Right),
            (Direction::Left, Direction::DownLeft),
            (Direction::Right, Direction::UpRight),
            (Direction::UpLeft, Direction::Left),
            (Direction::Up, Direction::UpLeft),
            (Direction::UpRight, Direction::Up),
        ];

        for (direction, expected) in cases {
            assert_eq!(direction.screen_counterclockwise_neighbor(), expected);
        }
    }
}
