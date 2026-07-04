use crate::game::movement::{
    ActorEffectivePositionPlan, ActorEffectivePositionTargetSelectionReason, ActorMapPosition,
};

/// Actor command/status byte `+30` bit checked before the throw command starts.
pub const THROW_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG: u8 = 0x04;
pub const THROW_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowCommandMessage {
    CurrentActorStatusNotice,
    ThrowAborted,
    NothingThrown,
    NoHands,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowCommandHeldItemSelection {
    NoItemSelected,
    Selected {
        item_record: usize,
        effective_position: ActorEffectivePositionPlan,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowCommandEntryContext {
    pub actor_is_current: bool,
    pub actor_command_flags: u8,
    pub equipment_block_present: bool,
    pub held_item_selection: ThrowCommandHeldItemSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowTargetSelectionResult {
    Aborted,
    Selected(ActorMapPosition),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowTargetPositionSource {
    ActiveTarget,
    TargetSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowCommandEntryDecision {
    BlockedByCurrentActorStatusNotice,
    NoHands,
    NothingSelected,
    ResolveTargetSelection {
        item_record: usize,
        reason: ActorEffectivePositionTargetSelectionReason,
    },
    AbortMissingTarget,
    ContinueThrow {
        item_record: usize,
        target_position: ActorMapPosition,
        target_source: ThrowTargetPositionSource,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowCommandEntryOutcome {
    pub decision: ThrowCommandEntryDecision,
    pub message: Option<ThrowCommandMessage>,
    pub final_dos_return: Option<i16>,
}

pub const fn plan_throw_command_entry(
    context: ThrowCommandEntryContext,
) -> ThrowCommandEntryOutcome {
    if context.actor_is_current
        && context.actor_command_flags & THROW_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0
    {
        return ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::BlockedByCurrentActorStatusNotice,
            message: Some(ThrowCommandMessage::CurrentActorStatusNotice),
            final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
        };
    }

    if !context.equipment_block_present {
        return ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::NoHands,
            message: Some(ThrowCommandMessage::NoHands),
            final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
        };
    }

    let ThrowCommandHeldItemSelection::Selected {
        item_record,
        effective_position,
    } = context.held_item_selection
    else {
        return ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::NothingSelected,
            message: Some(ThrowCommandMessage::NothingThrown),
            final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
        };
    };

    match effective_position {
        ActorEffectivePositionPlan::RunTargetSelection { reason } => ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::ResolveTargetSelection {
                item_record,
                reason,
            },
            message: None,
            final_dos_return: None,
        },
        ActorEffectivePositionPlan::UseActiveTargetPosition { position, .. } => {
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::ContinueThrow {
                    item_record,
                    target_position: position,
                    target_source: ThrowTargetPositionSource::ActiveTarget,
                },
                message: None,
                final_dos_return: None,
            }
        }
        ActorEffectivePositionPlan::UseActorMapPosition { .. } => ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::AbortMissingTarget,
            message: Some(ThrowCommandMessage::ThrowAborted),
            final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
        },
    }
}

pub const fn plan_throw_target_selection_result(
    item_record: usize,
    result: ThrowTargetSelectionResult,
) -> ThrowCommandEntryOutcome {
    match result {
        ThrowTargetSelectionResult::Aborted => ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::AbortMissingTarget,
            message: Some(ThrowCommandMessage::ThrowAborted),
            final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
        },
        ThrowTargetSelectionResult::Selected(target_position) => ThrowCommandEntryOutcome {
            decision: ThrowCommandEntryDecision::ContinueThrow {
                item_record,
                target_position,
                target_source: ThrowTargetPositionSource::TargetSelection,
            },
            message: None,
            final_dos_return: None,
        },
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SELECTED_ITEM_RECORD: usize = 7;

    const fn selected_item(
        effective_position: ActorEffectivePositionPlan,
    ) -> ThrowCommandHeldItemSelection {
        ThrowCommandHeldItemSelection::Selected {
            item_record: SELECTED_ITEM_RECORD,
            effective_position,
        }
    }

    const fn throw_context() -> ThrowCommandEntryContext {
        ThrowCommandEntryContext {
            actor_is_current: false,
            actor_command_flags: 0,
            equipment_block_present: true,
            held_item_selection: ThrowCommandHeldItemSelection::NoItemSelected,
        }
    }

    #[test]
    fn throw_command_status_notice_preempts_equipment_and_selection_checks() {
        let outcome = plan_throw_command_entry(ThrowCommandEntryContext {
            actor_is_current: true,
            actor_command_flags: THROW_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG,
            equipment_block_present: false,
            held_item_selection: ThrowCommandHeldItemSelection::NoItemSelected,
        });

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::BlockedByCurrentActorStatusNotice,
                message: Some(ThrowCommandMessage::CurrentActorStatusNotice),
                final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_command_without_equipment_block_reports_no_hands() {
        let outcome = plan_throw_command_entry(ThrowCommandEntryContext {
            equipment_block_present: false,
            ..throw_context()
        });

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::NoHands,
                message: Some(ThrowCommandMessage::NoHands),
                final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_command_without_selected_held_item_reports_nothing_thrown() {
        let outcome = plan_throw_command_entry(throw_context());

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::NothingSelected,
                message: Some(ThrowCommandMessage::NothingThrown),
                final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_command_requests_target_selection_for_current_actor_delegate() {
        let outcome = plan_throw_command_entry(ThrowCommandEntryContext {
            held_item_selection: selected_item(ActorEffectivePositionPlan::RunTargetSelection {
                reason: ActorEffectivePositionTargetSelectionReason::CurrentActor,
            }),
            ..throw_context()
        });

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::ResolveTargetSelection {
                    item_record: SELECTED_ITEM_RECORD,
                    reason: ActorEffectivePositionTargetSelectionReason::CurrentActor,
                },
                message: None,
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn throw_command_aborts_when_effective_position_falls_back_to_actor_tile() {
        let outcome = plan_throw_command_entry(ThrowCommandEntryContext {
            held_item_selection: selected_item(ActorEffectivePositionPlan::UseActorMapPosition {
                position: ActorMapPosition::new(10, 20),
                dos_return: 0,
            }),
            ..throw_context()
        });

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::AbortMissingTarget,
                message: Some(ThrowCommandMessage::ThrowAborted),
                final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_command_continues_with_active_target_position() {
        let target_position = ActorMapPosition::new(30, 40);
        let outcome = plan_throw_command_entry(ThrowCommandEntryContext {
            held_item_selection: selected_item(
                ActorEffectivePositionPlan::UseActiveTargetPosition {
                    position: target_position,
                    dos_return: 1,
                },
            ),
            ..throw_context()
        });

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::ContinueThrow {
                    item_record: SELECTED_ITEM_RECORD,
                    target_position,
                    target_source: ThrowTargetPositionSource::ActiveTarget,
                },
                message: None,
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn throw_target_selection_abort_reports_throw_aborted() {
        let outcome = plan_throw_target_selection_result(
            SELECTED_ITEM_RECORD,
            ThrowTargetSelectionResult::Aborted,
        );

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::AbortMissingTarget,
                message: Some(ThrowCommandMessage::ThrowAborted),
                final_dos_return: Some(THROW_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_target_selection_success_continues_throw() {
        let target_position = ActorMapPosition::new(21, 12);
        let outcome = plan_throw_target_selection_result(
            SELECTED_ITEM_RECORD,
            ThrowTargetSelectionResult::Selected(target_position),
        );

        assert_eq!(
            outcome,
            ThrowCommandEntryOutcome {
                decision: ThrowCommandEntryDecision::ContinueThrow {
                    item_record: SELECTED_ITEM_RECORD,
                    target_position,
                    target_source: ThrowTargetPositionSource::TargetSelection,
                },
                message: None,
                final_dos_return: None,
            }
        );
    }
}
