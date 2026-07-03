use crate::game::direction::Direction;

pub const DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN: i16 = 1;
pub const DIRECTIONAL_ACTOR_MOVEMENT_ATTEMPT_COUNT: usize = 7;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectionalActorMovementOutcome {
    pub requested_direction: Direction,
    pub attempted_directions: Vec<Direction>,
    pub successful_direction: Option<Direction>,
    pub random_step_fallback: bool,
    pub dos_return: i16,
}

pub const fn directional_actor_movement_attempt_order(
    requested_direction: Direction,
) -> [Direction; DIRECTIONAL_ACTOR_MOVEMENT_ATTEMPT_COUNT] {
    let clockwise_1 = requested_direction.screen_clockwise_neighbor();
    let counterclockwise_1 = requested_direction.screen_counterclockwise_neighbor();
    let clockwise_2 = clockwise_1.screen_clockwise_neighbor();
    let counterclockwise_2 = counterclockwise_1.screen_counterclockwise_neighbor();
    let clockwise_3 = clockwise_2.screen_clockwise_neighbor();
    let counterclockwise_3 = counterclockwise_2.screen_counterclockwise_neighbor();

    [
        requested_direction,
        clockwise_1,
        counterclockwise_1,
        clockwise_2,
        counterclockwise_2,
        clockwise_3,
        counterclockwise_3,
    ]
}

pub fn plan_directional_actor_movement<F>(
    requested_direction: Direction,
    mut try_direction: F,
) -> DirectionalActorMovementOutcome
where
    F: FnMut(Direction) -> bool,
{
    let mut attempted_directions = Vec::new();
    for direction in directional_actor_movement_attempt_order(requested_direction) {
        attempted_directions.push(direction);
        if try_direction(direction) {
            return DirectionalActorMovementOutcome {
                requested_direction,
                attempted_directions,
                successful_direction: Some(direction),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            };
        }
    }

    DirectionalActorMovementOutcome {
        requested_direction,
        attempted_directions,
        successful_direction: None,
        random_step_fallback: true,
        dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn movement_attempt_order_matches_original_up_direction_side_steps() {
        assert_eq!(
            directional_actor_movement_attempt_order(Direction::Up),
            [
                Direction::Up,
                Direction::UpRight,
                Direction::UpLeft,
                Direction::Right,
                Direction::Left,
                Direction::DownRight,
                Direction::DownLeft,
            ]
        );
    }

    #[test]
    fn movement_attempt_order_matches_original_down_left_direction_side_steps() {
        assert_eq!(
            directional_actor_movement_attempt_order(Direction::DownLeft),
            [
                Direction::DownLeft,
                Direction::Left,
                Direction::Down,
                Direction::UpLeft,
                Direction::DownRight,
                Direction::Up,
                Direction::Right,
            ]
        );
    }

    #[test]
    fn directional_actor_movement_stops_after_first_successful_direction() {
        let mut attempted_by_helper = Vec::new();
        let outcome = plan_directional_actor_movement(Direction::Up, |direction| {
            attempted_by_helper.push(direction);
            direction == Direction::Right
        });

        assert_eq!(
            outcome,
            DirectionalActorMovementOutcome {
                requested_direction: Direction::Up,
                attempted_directions: vec![
                    Direction::Up,
                    Direction::UpRight,
                    Direction::UpLeft,
                    Direction::Right,
                ],
                successful_direction: Some(Direction::Right),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
        assert_eq!(attempted_by_helper, outcome.attempted_directions);
    }

    #[test]
    fn directional_actor_movement_falls_back_to_random_step_after_all_attempts_fail() {
        let outcome = plan_directional_actor_movement(Direction::Right, |_| false);

        assert_eq!(
            outcome,
            DirectionalActorMovementOutcome {
                requested_direction: Direction::Right,
                attempted_directions: vec![
                    Direction::Right,
                    Direction::DownRight,
                    Direction::UpRight,
                    Direction::Down,
                    Direction::Up,
                    Direction::DownLeft,
                    Direction::UpLeft,
                ],
                successful_direction: None,
                random_step_fallback: true,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
    }
}
