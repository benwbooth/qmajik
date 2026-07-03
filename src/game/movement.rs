use crate::game::direction::Direction;

pub const DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN: i16 = 1;
pub const DIRECTIONAL_ACTOR_MOVEMENT_ATTEMPT_COUNT: usize = 7;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorMapPosition {
    pub x: i16,
    pub y: i16,
}

impl ActorMapPosition {
    pub const fn new(x: i16, y: i16) -> Self {
        Self { x, y }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DirectionalActorStepAttempt {
    pub direction: Direction,
    pub destination: ActorMapPosition,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectionalActorMovementOutcome {
    pub requested_direction: Direction,
    pub attempted_directions: Vec<Direction>,
    pub successful_direction: Option<Direction>,
    pub random_step_fallback: bool,
    pub dos_return: i16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DirectionalActorStepOutcome {
    pub origin: ActorMapPosition,
    pub requested_direction: Direction,
    pub attempted_steps: Vec<DirectionalActorStepAttempt>,
    pub successful_step: Option<DirectionalActorStepAttempt>,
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

pub const fn actor_step_destination(
    origin: ActorMapPosition,
    direction: Direction,
) -> ActorMapPosition {
    let delta = direction.map_delta();
    ActorMapPosition {
        x: origin.x.wrapping_add(delta.dx),
        y: origin.y.wrapping_add(delta.dy),
    }
}

pub fn actor_direction_toward_target(
    source_position: ActorMapPosition,
    target_position: ActorMapPosition,
) -> Option<Direction> {
    let dx = target_position.x.wrapping_sub(source_position.x);
    let dy = target_position.y.wrapping_sub(source_position.y);
    Direction::from_delta(dx, dy)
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

pub fn plan_directional_actor_step<F>(
    origin: ActorMapPosition,
    requested_direction: Direction,
    mut try_step: F,
) -> DirectionalActorStepOutcome
where
    F: FnMut(DirectionalActorStepAttempt) -> bool,
{
    let mut attempted_steps = Vec::new();
    for direction in directional_actor_movement_attempt_order(requested_direction) {
        let attempt = DirectionalActorStepAttempt {
            direction,
            destination: actor_step_destination(origin, direction),
        };
        attempted_steps.push(attempt);
        if try_step(attempt) {
            return DirectionalActorStepOutcome {
                origin,
                requested_direction,
                attempted_steps,
                successful_step: Some(attempt),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            };
        }
    }

    DirectionalActorStepOutcome {
        origin,
        requested_direction,
        attempted_steps,
        successful_step: None,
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
    fn actor_step_destination_matches_original_direction_delta_add() {
        let origin = ActorMapPosition::new(10, 20);

        assert_eq!(
            actor_step_destination(origin, Direction::Up),
            ActorMapPosition::new(10, 19)
        );
        assert_eq!(
            actor_step_destination(origin, Direction::DownLeft),
            ActorMapPosition::new(9, 21)
        );
    }

    #[test]
    fn actor_step_destination_preserves_original_word_wrapping() {
        assert_eq!(
            actor_step_destination(ActorMapPosition::new(0, 0), Direction::UpLeft),
            ActorMapPosition::new(-1, -1)
        );
    }

    #[test]
    fn actor_direction_toward_target_matches_original_delta_helper() {
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(10, 20),
                ActorMapPosition::new(12, 18)
            ),
            Some(Direction::UpRight)
        );
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(20, 10),
                ActorMapPosition::new(18, 14)
            ),
            Some(Direction::DownLeft)
        );
        assert_eq!(
            actor_direction_toward_target(
                ActorMapPosition::new(10, 20),
                ActorMapPosition::new(10, 20)
            ),
            None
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

    #[test]
    fn directional_actor_step_reports_destinations_until_first_success() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_directional_actor_step(origin, Direction::Up, |attempt| {
            attempt.destination == ActorMapPosition::new(11, 20)
        });

        assert_eq!(
            outcome,
            DirectionalActorStepOutcome {
                origin,
                requested_direction: Direction::Up,
                attempted_steps: vec![
                    DirectionalActorStepAttempt {
                        direction: Direction::Up,
                        destination: ActorMapPosition::new(10, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::UpRight,
                        destination: ActorMapPosition::new(11, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::UpLeft,
                        destination: ActorMapPosition::new(9, 19),
                    },
                    DirectionalActorStepAttempt {
                        direction: Direction::Right,
                        destination: ActorMapPosition::new(11, 20),
                    },
                ],
                successful_step: Some(DirectionalActorStepAttempt {
                    direction: Direction::Right,
                    destination: ActorMapPosition::new(11, 20),
                }),
                random_step_fallback: false,
                dos_return: DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN,
            }
        );
    }

    #[test]
    fn directional_actor_step_falls_back_after_all_destinations_fail() {
        let origin = ActorMapPosition::new(10, 20);
        let outcome = plan_directional_actor_step(origin, Direction::Right, |_| false);

        assert_eq!(
            outcome.attempted_steps,
            vec![
                DirectionalActorStepAttempt {
                    direction: Direction::Right,
                    destination: ActorMapPosition::new(11, 20),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::DownRight,
                    destination: ActorMapPosition::new(11, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::UpRight,
                    destination: ActorMapPosition::new(11, 19),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::Down,
                    destination: ActorMapPosition::new(10, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::Up,
                    destination: ActorMapPosition::new(10, 19),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::DownLeft,
                    destination: ActorMapPosition::new(9, 21),
                },
                DirectionalActorStepAttempt {
                    direction: Direction::UpLeft,
                    destination: ActorMapPosition::new(9, 19),
                },
            ]
        );
        assert_eq!(outcome.successful_step, None);
        assert!(outcome.random_step_fallback);
        assert_eq!(outcome.dos_return, DIRECTIONAL_ACTOR_MOVEMENT_DOS_RETURN);
    }
}
