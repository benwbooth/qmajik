use crate::game::movement::{
    ActorEffectivePositionPlan, ActorEffectivePositionTargetSelectionReason, ActorMapPosition,
};

/// Actor command/status byte `+30` bit checked before the throw command starts.
pub const THROW_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG: u8 = 0x04;
pub const THROW_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const RIGHT_HAND_ITEM_SELECTION_LABEL: &str = "right hand";
pub const LEFT_HAND_ITEM_SELECTION_LABEL: &str = "left hand";
pub const HAND_AND_PACK_NO_APPLICABLE_OBJECTS_MESSAGE: &str = "No applicable objects";
pub const HAND_AND_PACK_SELECTION_PROMPT: &str = "Which one: ";
pub const IN_HAND_ITEM_SELECTION_PROMPT: &str = "In hand: ";

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ItemSelectionDescriptorTags {
    /// Item template descriptor word `+1d`.
    pub primary_tags: u16,
    /// Item template descriptor word `+1f`.
    pub secondary_tags: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ItemSelectionFilterMasks {
    pub primary_mask: u16,
    pub secondary_mask: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ItemSelectionCandidate {
    pub item_record: usize,
    pub descriptor_tags: ItemSelectionDescriptorTags,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PackItemSelectionCandidate {
    pub item_record: usize,
    pub descriptor_tags: ItemSelectionDescriptorTags,
    /// Item record word `+10 & 0x0010` suppresses pack-list appends.
    pub selection_suppressed: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ItemSelectionOptionSource {
    RightHand,
    LeftHand,
    Pack,
}

impl ItemSelectionOptionSource {
    pub const fn detail_label(self) -> Option<&'static str> {
        match self {
            Self::RightHand => Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
            Self::LeftHand => Some(LEFT_HAND_ITEM_SELECTION_LABEL),
            Self::Pack => None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ItemSelectionMatchReason {
    PrimaryMask,
    SecondaryMask,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ItemSelectionOptionPlan {
    pub item_record: usize,
    pub source: ItemSelectionOptionSource,
    pub detail_label: Option<&'static str>,
    pub match_reason: ItemSelectionMatchReason,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HandAndPackSelectionMessage {
    NoApplicableObjects,
}

impl HandAndPackSelectionMessage {
    pub const fn text(self) -> &'static str {
        match self {
            Self::NoApplicableObjects => HAND_AND_PACK_NO_APPLICABLE_OBJECTS_MESSAGE,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HandAndPackSelectionDecision {
    NoApplicableOptions,
    Cancelled,
    SelectedItem { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct HandAndPackSelectionFinalizeOutcome {
    pub decision: HandAndPackSelectionDecision,
    pub message: Option<HandAndPackSelectionMessage>,
    pub selection_prompt: Option<&'static str>,
    pub selected_item_record: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InHandItemSelectionDecision {
    AutoSelected { item_record: usize },
    OpenSelectionMenu,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct InHandItemSelectionPlan {
    pub decision: InHandItemSelectionDecision,
    pub selection_prompt: Option<&'static str>,
    pub menu_options: Vec<ItemSelectionOptionPlan>,
}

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

pub fn plan_hand_and_pack_item_selection_options(
    filters: ItemSelectionFilterMasks,
    right_hand: Option<ItemSelectionCandidate>,
    left_hand: Option<ItemSelectionCandidate>,
    shield_arm_item_record: Option<usize>,
    pack_items: &[PackItemSelectionCandidate],
) -> Vec<ItemSelectionOptionPlan> {
    let mut options = Vec::new();

    if let Some(candidate) = right_hand {
        append_item_selection_options(
            &mut options,
            filters,
            candidate,
            ItemSelectionOptionSource::RightHand,
        );
    }

    let left_hand_duplicates_other_slot = left_hand.is_some_and(|left_hand| {
        Some(left_hand.item_record) == right_hand.map(|right_hand| right_hand.item_record)
            || Some(left_hand.item_record) == shield_arm_item_record
    });
    if !left_hand_duplicates_other_slot {
        if let Some(candidate) = left_hand {
            append_item_selection_options(
                &mut options,
                filters,
                candidate,
                ItemSelectionOptionSource::LeftHand,
            );
        }
    }

    for pack_item in pack_items {
        if pack_item.selection_suppressed {
            continue;
        }

        append_item_selection_options(
            &mut options,
            filters,
            ItemSelectionCandidate {
                item_record: pack_item.item_record,
                descriptor_tags: pack_item.descriptor_tags,
            },
            ItemSelectionOptionSource::Pack,
        );
    }

    options
}

fn append_item_selection_options(
    options: &mut Vec<ItemSelectionOptionPlan>,
    filters: ItemSelectionFilterMasks,
    candidate: ItemSelectionCandidate,
    source: ItemSelectionOptionSource,
) {
    if filters.primary_mask == 0
        || candidate.descriptor_tags.primary_tags & filters.primary_mask != 0
    {
        options.push(ItemSelectionOptionPlan {
            item_record: candidate.item_record,
            source,
            detail_label: source.detail_label(),
            match_reason: ItemSelectionMatchReason::PrimaryMask,
        });
    }

    if filters.secondary_mask != 0
        && candidate.descriptor_tags.secondary_tags & filters.secondary_mask != 0
    {
        options.push(ItemSelectionOptionPlan {
            item_record: candidate.item_record,
            source,
            detail_label: source.detail_label(),
            match_reason: ItemSelectionMatchReason::SecondaryMask,
        });
    }
}

pub const fn finalize_hand_and_pack_item_selection(
    option_count: usize,
    selected_item_record: Option<usize>,
) -> HandAndPackSelectionFinalizeOutcome {
    if option_count == 0 {
        return HandAndPackSelectionFinalizeOutcome {
            decision: HandAndPackSelectionDecision::NoApplicableOptions,
            message: Some(HandAndPackSelectionMessage::NoApplicableObjects),
            selection_prompt: None,
            selected_item_record: None,
        };
    }

    match selected_item_record {
        Some(item_record) => HandAndPackSelectionFinalizeOutcome {
            decision: HandAndPackSelectionDecision::SelectedItem { item_record },
            message: None,
            selection_prompt: Some(HAND_AND_PACK_SELECTION_PROMPT),
            selected_item_record: Some(item_record),
        },
        None => HandAndPackSelectionFinalizeOutcome {
            decision: HandAndPackSelectionDecision::Cancelled,
            message: None,
            selection_prompt: Some(HAND_AND_PACK_SELECTION_PROMPT),
            selected_item_record: None,
        },
    }
}

pub fn plan_in_hand_item_selection(
    primary_mask: u16,
    right_hand: Option<ItemSelectionCandidate>,
    left_hand: Option<ItemSelectionCandidate>,
) -> InHandItemSelectionPlan {
    let mut menu_options = Vec::new();

    if let Some(candidate) = right_hand {
        if item_selection_primary_filter_matches(primary_mask, candidate.descriptor_tags) {
            if left_hand.is_none_or(|left_hand| left_hand.item_record == candidate.item_record) {
                return InHandItemSelectionPlan {
                    decision: InHandItemSelectionDecision::AutoSelected {
                        item_record: candidate.item_record,
                    },
                    selection_prompt: None,
                    menu_options,
                };
            }

            append_in_hand_item_selection_option(
                &mut menu_options,
                candidate,
                ItemSelectionOptionSource::RightHand,
            );
        }
    }

    if let Some(candidate) = left_hand {
        if item_selection_primary_filter_matches(primary_mask, candidate.descriptor_tags) {
            if right_hand.is_none_or(|right_hand| right_hand.item_record == candidate.item_record) {
                return InHandItemSelectionPlan {
                    decision: InHandItemSelectionDecision::AutoSelected {
                        item_record: candidate.item_record,
                    },
                    selection_prompt: None,
                    menu_options,
                };
            }

            append_in_hand_item_selection_option(
                &mut menu_options,
                candidate,
                ItemSelectionOptionSource::LeftHand,
            );
        }
    }

    InHandItemSelectionPlan {
        decision: InHandItemSelectionDecision::OpenSelectionMenu,
        selection_prompt: Some(IN_HAND_ITEM_SELECTION_PROMPT),
        menu_options,
    }
}

const fn item_selection_primary_filter_matches(
    primary_mask: u16,
    descriptor_tags: ItemSelectionDescriptorTags,
) -> bool {
    primary_mask == 0 || descriptor_tags.primary_tags & primary_mask != 0
}

fn append_in_hand_item_selection_option(
    options: &mut Vec<ItemSelectionOptionPlan>,
    candidate: ItemSelectionCandidate,
    source: ItemSelectionOptionSource,
) {
    options.push(ItemSelectionOptionPlan {
        item_record: candidate.item_record,
        source,
        detail_label: None,
        match_reason: ItemSelectionMatchReason::PrimaryMask,
    });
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
    const PRIMARY_THROWABLE_TAG: u16 = 0x0010;
    const SECONDARY_MAGICAL_TAG: u16 = 0x0080;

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

    const fn item_candidate(
        item_record: usize,
        primary_tags: u16,
        secondary_tags: u16,
    ) -> ItemSelectionCandidate {
        ItemSelectionCandidate {
            item_record,
            descriptor_tags: ItemSelectionDescriptorTags {
                primary_tags,
                secondary_tags,
            },
        }
    }

    const fn pack_item(
        item_record: usize,
        primary_tags: u16,
        secondary_tags: u16,
        selection_suppressed: bool,
    ) -> PackItemSelectionCandidate {
        PackItemSelectionCandidate {
            item_record,
            descriptor_tags: ItemSelectionDescriptorTags {
                primary_tags,
                secondary_tags,
            },
            selection_suppressed,
        }
    }

    const fn item_filters(primary_mask: u16, secondary_mask: u16) -> ItemSelectionFilterMasks {
        ItemSelectionFilterMasks {
            primary_mask,
            secondary_mask,
        }
    }

    #[test]
    fn hand_and_pack_selection_primary_mask_zero_lists_all_unsuppressed_sources() {
        let pack_items = [
            pack_item(20, 0, 0, false),
            pack_item(21, 0, 0, true),
            pack_item(22, 0, 0, false),
        ];

        let options = plan_hand_and_pack_item_selection_options(
            item_filters(0, 0),
            Some(item_candidate(1, 0, 0)),
            Some(item_candidate(2, 0, 0)),
            None,
            &pack_items,
        );

        assert_eq!(
            options,
            vec![
                ItemSelectionOptionPlan {
                    item_record: 1,
                    source: ItemSelectionOptionSource::RightHand,
                    detail_label: Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 2,
                    source: ItemSelectionOptionSource::LeftHand,
                    detail_label: Some(LEFT_HAND_ITEM_SELECTION_LABEL),
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 20,
                    source: ItemSelectionOptionSource::Pack,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 22,
                    source: ItemSelectionOptionSource::Pack,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
            ]
        );
    }

    #[test]
    fn hand_and_pack_selection_applies_primary_and_secondary_descriptor_masks() {
        let pack_items = [
            pack_item(20, PRIMARY_THROWABLE_TAG, 0, false),
            pack_item(21, 0, SECONDARY_MAGICAL_TAG, false),
        ];

        let options = plan_hand_and_pack_item_selection_options(
            item_filters(PRIMARY_THROWABLE_TAG, SECONDARY_MAGICAL_TAG),
            Some(item_candidate(
                1,
                PRIMARY_THROWABLE_TAG,
                SECONDARY_MAGICAL_TAG,
            )),
            Some(item_candidate(2, 0, 0)),
            None,
            &pack_items,
        );

        assert_eq!(
            options,
            vec![
                ItemSelectionOptionPlan {
                    item_record: 1,
                    source: ItemSelectionOptionSource::RightHand,
                    detail_label: Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 1,
                    source: ItemSelectionOptionSource::RightHand,
                    detail_label: Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
                    match_reason: ItemSelectionMatchReason::SecondaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 20,
                    source: ItemSelectionOptionSource::Pack,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                },
                ItemSelectionOptionPlan {
                    item_record: 21,
                    source: ItemSelectionOptionSource::Pack,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::SecondaryMask,
                },
            ]
        );
    }

    #[test]
    fn hand_and_pack_selection_suppresses_left_hand_duplicate_slots() {
        let left_duplicates_right = plan_hand_and_pack_item_selection_options(
            item_filters(0, 0),
            Some(item_candidate(1, 0, 0)),
            Some(item_candidate(1, 0, 0)),
            None,
            &[],
        );
        let left_duplicates_shield = plan_hand_and_pack_item_selection_options(
            item_filters(0, 0),
            Some(item_candidate(1, 0, 0)),
            Some(item_candidate(3, 0, 0)),
            Some(3),
            &[],
        );

        assert_eq!(
            left_duplicates_right,
            vec![ItemSelectionOptionPlan {
                item_record: 1,
                source: ItemSelectionOptionSource::RightHand,
                detail_label: Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
                match_reason: ItemSelectionMatchReason::PrimaryMask,
            }]
        );
        assert_eq!(
            left_duplicates_shield,
            vec![ItemSelectionOptionPlan {
                item_record: 1,
                source: ItemSelectionOptionSource::RightHand,
                detail_label: Some(RIGHT_HAND_ITEM_SELECTION_LABEL),
                match_reason: ItemSelectionMatchReason::PrimaryMask,
            }]
        );
    }

    #[test]
    fn hand_and_pack_selection_empty_when_all_candidates_fail_filters() {
        let options = plan_hand_and_pack_item_selection_options(
            item_filters(PRIMARY_THROWABLE_TAG, SECONDARY_MAGICAL_TAG),
            Some(item_candidate(1, 0, 0)),
            Some(item_candidate(2, 0, 0)),
            None,
            &[pack_item(20, 0, 0, false)],
        );

        assert!(options.is_empty());
    }

    #[test]
    fn hand_and_pack_selection_finalize_reports_empty_option_list() {
        let outcome = finalize_hand_and_pack_item_selection(0, Some(99));

        assert_eq!(
            outcome,
            HandAndPackSelectionFinalizeOutcome {
                decision: HandAndPackSelectionDecision::NoApplicableOptions,
                message: Some(HandAndPackSelectionMessage::NoApplicableObjects),
                selection_prompt: None,
                selected_item_record: None,
            }
        );
        assert_eq!(
            outcome.message.map(HandAndPackSelectionMessage::text),
            Some(HAND_AND_PACK_NO_APPLICABLE_OBJECTS_MESSAGE)
        );
    }

    #[test]
    fn hand_and_pack_selection_finalize_opens_prompt_and_accepts_cancel() {
        assert_eq!(
            finalize_hand_and_pack_item_selection(3, None),
            HandAndPackSelectionFinalizeOutcome {
                decision: HandAndPackSelectionDecision::Cancelled,
                message: None,
                selection_prompt: Some(HAND_AND_PACK_SELECTION_PROMPT),
                selected_item_record: None,
            }
        );
    }

    #[test]
    fn hand_and_pack_selection_finalize_returns_selected_item_record() {
        assert_eq!(
            finalize_hand_and_pack_item_selection(3, Some(42)),
            HandAndPackSelectionFinalizeOutcome {
                decision: HandAndPackSelectionDecision::SelectedItem { item_record: 42 },
                message: None,
                selection_prompt: Some(HAND_AND_PACK_SELECTION_PROMPT),
                selected_item_record: Some(42),
            }
        );
    }

    #[test]
    fn in_hand_selection_auto_selects_right_hand_when_left_hand_is_empty_or_duplicate() {
        let right_hand = item_candidate(1, PRIMARY_THROWABLE_TAG, 0);

        assert_eq!(
            plan_in_hand_item_selection(PRIMARY_THROWABLE_TAG, Some(right_hand), None),
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::AutoSelected { item_record: 1 },
                selection_prompt: None,
                menu_options: vec![],
            }
        );
        assert_eq!(
            plan_in_hand_item_selection(PRIMARY_THROWABLE_TAG, Some(right_hand), Some(right_hand)),
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::AutoSelected { item_record: 1 },
                selection_prompt: None,
                menu_options: vec![],
            }
        );
    }

    #[test]
    fn in_hand_selection_auto_selects_left_hand_when_right_hand_is_empty_or_duplicate() {
        let left_hand = item_candidate(2, PRIMARY_THROWABLE_TAG, 0);

        assert_eq!(
            plan_in_hand_item_selection(PRIMARY_THROWABLE_TAG, None, Some(left_hand)),
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::AutoSelected { item_record: 2 },
                selection_prompt: None,
                menu_options: vec![],
            }
        );
        assert_eq!(
            plan_in_hand_item_selection(PRIMARY_THROWABLE_TAG, Some(left_hand), Some(left_hand)),
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::AutoSelected { item_record: 2 },
                selection_prompt: None,
                menu_options: vec![],
            }
        );
    }

    #[test]
    fn in_hand_selection_lists_two_distinct_matching_hand_items() {
        let plan = plan_in_hand_item_selection(
            PRIMARY_THROWABLE_TAG,
            Some(item_candidate(1, PRIMARY_THROWABLE_TAG, 0)),
            Some(item_candidate(2, PRIMARY_THROWABLE_TAG, 0)),
        );

        assert_eq!(
            plan,
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::OpenSelectionMenu,
                selection_prompt: Some(IN_HAND_ITEM_SELECTION_PROMPT),
                menu_options: vec![
                    ItemSelectionOptionPlan {
                        item_record: 1,
                        source: ItemSelectionOptionSource::RightHand,
                        detail_label: None,
                        match_reason: ItemSelectionMatchReason::PrimaryMask,
                    },
                    ItemSelectionOptionPlan {
                        item_record: 2,
                        source: ItemSelectionOptionSource::LeftHand,
                        detail_label: None,
                        match_reason: ItemSelectionMatchReason::PrimaryMask,
                    },
                ],
            }
        );
    }

    #[test]
    fn in_hand_selection_uses_menu_for_one_matching_item_when_other_hand_is_distinct() {
        let right_matches = plan_in_hand_item_selection(
            PRIMARY_THROWABLE_TAG,
            Some(item_candidate(1, PRIMARY_THROWABLE_TAG, 0)),
            Some(item_candidate(2, 0, 0)),
        );
        let left_matches = plan_in_hand_item_selection(
            PRIMARY_THROWABLE_TAG,
            Some(item_candidate(1, 0, 0)),
            Some(item_candidate(2, PRIMARY_THROWABLE_TAG, 0)),
        );

        assert_eq!(
            right_matches,
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::OpenSelectionMenu,
                selection_prompt: Some(IN_HAND_ITEM_SELECTION_PROMPT),
                menu_options: vec![ItemSelectionOptionPlan {
                    item_record: 1,
                    source: ItemSelectionOptionSource::RightHand,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                }],
            }
        );
        assert_eq!(
            left_matches,
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::OpenSelectionMenu,
                selection_prompt: Some(IN_HAND_ITEM_SELECTION_PROMPT),
                menu_options: vec![ItemSelectionOptionPlan {
                    item_record: 2,
                    source: ItemSelectionOptionSource::LeftHand,
                    detail_label: None,
                    match_reason: ItemSelectionMatchReason::PrimaryMask,
                }],
            }
        );
    }

    #[test]
    fn in_hand_selection_opens_empty_menu_when_no_held_item_matches() {
        assert_eq!(
            plan_in_hand_item_selection(
                PRIMARY_THROWABLE_TAG,
                Some(item_candidate(1, 0, 0)),
                Some(item_candidate(2, 0, 0)),
            ),
            InHandItemSelectionPlan {
                decision: InHandItemSelectionDecision::OpenSelectionMenu,
                selection_prompt: Some(IN_HAND_ITEM_SELECTION_PROMPT),
                menu_options: vec![],
            }
        );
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
