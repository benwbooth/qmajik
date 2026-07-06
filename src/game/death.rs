use crate::game::{
    map::TileCell,
    sound::{OriginalSoundEffect, PLAYER_DEATH_SOUND_SELECTOR},
    spawn::{AdventureObjectSpawnRequest, SpawnEffectSpec, SPAWN_AUTO_INDEX},
    trace::{map_tile_empty_object_service_request, TileWord2ServiceRequest},
};

pub const ACTOR_DEATH_DISABLED_FLAG: u8 = 0x80;
pub const ACTOR_DEATH_ESCAPE_KEY: u16 = 0x1b;
pub const ACTOR_DEATH_DOS_RETURN: i16 = 0;
pub const ACTOR_DEATH_SPECIAL_KIND: u8 = 0;
pub const ACTOR_DEATH_SPECIAL_ARCHETYPE: u8 = 0x11;
pub const ACTOR_DEATH_SPECIAL_PLAYER_FLAG_CLEAR_MASK: u8 = 0x04;
pub const ACTOR_DEATH_NOTICE_PHRASE_ROLL_LIMIT: u16 = 7;
pub const ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT: usize = 0x10;
pub const ACTOR_DEATH_REMAINS_SUPPRESS_FLAG: u8 = 0x04;
pub const ACTOR_DEATH_REMAINS_POWER_BUCKET_DIVISOR: u16 = 9;
pub const ACTOR_DEATH_REMAINS_POWER_BUCKET_BONUS: u16 = 1;
pub const ACTOR_DEATH_REMAINS_HELPER_SPAWN_COUNT_CAP: u16 = 8;
pub const ACTOR_DEATH_RANDOM_DROP_ROLL_LIMIT: u16 = 0x14;
pub const ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE: u16 = 0x08;
pub const ACTOR_DEATH_RANDOM_DROP_FAMILY_SELECTOR: i16 = 0;
pub const ACTOR_DEATH_RANDOM_DROP_CATEGORY_INDEX: i16 = 0;
pub const ACTOR_DEATH_RANDOM_DROP_VARIANT_INDEX: i16 = 0;
pub const ACTOR_DEATH_RANDOM_DROP_EFFECT_WORD: i16 = 0;
pub const ACTOR_DEATH_RANDOM_DROP_MARKER_KIND: u16 = 0x008d;
pub const ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND: u16 = 0x0058;
pub const ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND: u16 = 0x0059;
pub const ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND: u16 = 0x0081;
pub const ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND: u16 = 0x0095;
pub const ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT: u16 = 0x28;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathMessage {
    PlayerDied,
    PressEscapeKey,
    PetMistreatment,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathDiagnosticMessage {
    MissingTamedFollowEffectKm1,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathNoticePrefix {
    The,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathNoticePhrase {
    DiesInExtremeAgony,
    MoansGroansAndFallsDownDead,
    ShakesAndDiesInConvulsions,
    BleedsFountainsOfIchorAndDies,
    ScreamsAndCroaksOnTheSpot,
    TeetersTottersAndExpiresWithAHiss,
    IsPushingUpDaisiesItIsAnExMonster,
}

impl ActorDeathNoticePhrase {
    pub const fn from_roll_1_to_7(roll_1_to_7: u16) -> Option<Self> {
        match roll_1_to_7 {
            1 => Some(Self::DiesInExtremeAgony),
            2 => Some(Self::MoansGroansAndFallsDownDead),
            3 => Some(Self::ShakesAndDiesInConvulsions),
            4 => Some(Self::BleedsFountainsOfIchorAndDies),
            5 => Some(Self::ScreamsAndCroaksOnTheSpot),
            6 => Some(Self::TeetersTottersAndExpiresWithAHiss),
            7 => Some(Self::IsPushingUpDaisiesItIsAnExMonster),
            _ => None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathMapPosition {
    pub x: u8,
    pub y: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRecordPlacementCall {
    pub record_index: usize,
    pub position: ActorDeathMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRemainsCreationCall {
    pub actor_power: u8,
    pub requested_remains_count: u16,
    pub helper_spawn_count: u16,
    pub position: ActorDeathMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRandomDropMarkerAttachmentCall {
    pub drop_record_index: usize,
    pub marker_effect: SpawnEffectSpec,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRandomDropPlan {
    pub roll_1_to_20: u16,
    pub spawn_request: Option<AdventureObjectSpawnRequest>,
    pub allocated_drop_record_index: Option<usize>,
    pub marker_attachment_call: Option<ActorDeathRandomDropMarkerAttachmentCall>,
    pub placement_call: Option<ActorDeathRecordPlacementCall>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ActorDeathTargetCleanupActor {
    pub next_actor_record_index: Option<usize>,
    /// Original actor target pair at words `+10/+12`.
    pub active_target_record_index: Option<usize>,
    /// Original actor target pair at words `+0c/+0e`.
    pub pending_tamed_target_record_index: Option<usize>,
    /// Original actor child/effect head pair at words `+08/+0a`.
    pub child_effect_head_record_index: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ActorDeathChildEffectRecord {
    pub next_child_effect_record_index: Option<usize>,
    pub previous_child_effect_record_index: Option<usize>,
    /// Original child/effect word `+08`.
    pub effect_kind_word_08: u16,
    /// Original child/effect word `+12`.
    pub effect_word_12: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathTamedChildEffectLookupCall {
    pub actor_record_index: usize,
    pub child_effect_kind: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathTamedChildEffectRemovalCall {
    pub actor_record_index: usize,
    pub child_effect_record_index: usize,
    pub child_effect_kind: u16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorDeathTargetReferenceCleanup {
    pub actor_record_index: usize,
    pub cleared_active_target: bool,
    pub cleared_pending_tamed_target: bool,
    pub tamed_child_effect_lookup_calls: Vec<ActorDeathTamedChildEffectLookupCall>,
    pub tamed_child_effect_removal_calls: Vec<ActorDeathTamedChildEffectRemovalCall>,
    pub diagnostic_message: Option<ActorDeathDiagnosticMessage>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ActorDeathCustomDescriptionOwnerRecord {
    pub next_record_index: Option<usize>,
    /// Child/effect head used by object and related-record lists at words `+14/+16`.
    pub owned_child_effect_head_record_index: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathCustomDescriptionOwner {
    DefeatedActor,
    RelatedRecord {
        related_slot_index: usize,
        record_index: usize,
    },
    CarriedInventoryRecord {
        record_index: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathCustomDescriptionRemovalRoutine {
    DirectActorChildEffect,
    OwnedRecordChildEffect,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathCustomDescriptionTextClearCall {
    pub description_table_index: u16,
    pub byte_count: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathCustomDescriptionRemovalCall {
    pub owner: ActorDeathCustomDescriptionOwner,
    pub child_effect_record_index: usize,
    pub child_effect_kind: u16,
    pub removal_routine: ActorDeathCustomDescriptionRemovalRoutine,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathCustomDescriptionEffectCleanup {
    pub owner: ActorDeathCustomDescriptionOwner,
    pub child_effect_record_index: usize,
    pub text_clear_call: ActorDeathCustomDescriptionTextClearCall,
    pub removal_call: ActorDeathCustomDescriptionRemovalCall,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathMapEmptyObjectCleanupCall {
    pub position: ActorDeathMapPosition,
    pub service_request: Option<TileWord2ServiceRequest>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorRecordRemovalCleanupOutcome {
    pub skipped_disabled_actor: bool,
    pub custom_description_cleanups: Vec<ActorDeathCustomDescriptionEffectCleanup>,
    pub target_reference_cleanups: Vec<ActorDeathTargetReferenceCleanup>,
    pub map_empty_object_cleanup: Option<ActorDeathMapEmptyObjectCleanupCall>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathDefeatedActorNameCall {
    pub defeated_actor_record_index: usize,
    pub observing_actor_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathVisibilityCheck {
    pub player_position: ActorDeathMapPosition,
    pub defeated_actor_position: ActorDeathMapPosition,
    pub defeated_actor_visible_to_player: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PlayerDeathPromptPlan {
    pub initial_message: ActorDeathMessage,
    pub sound_effect: OriginalSoundEffect,
    pub repeated_prompt: ActorDeathMessage,
    pub exit_key: u16,
    pub calls_game_exit: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathExperienceAward {
    pub player_actor_record_index: usize,
    pub defeated_actor_record_index: usize,
    pub experience_award: u32,
    pub player_experience_before: u32,
    pub player_experience_after: u32,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathPlayerAdvancementCall {
    pub player_actor_record_index: usize,
    pub current_actor_record_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathEntryContext {
    pub defeated_actor_record_index: usize,
    pub player_actor_record_index: usize,
    pub acting_actor_record_index: usize,
    /// Original defeated actor byte `+2d`.
    pub defeated_actor_state_flags_2d: u8,
    /// Original defeated actor target pair at words `+0c/+0e`.
    pub defeated_actor_pending_target_record_index: Option<usize>,
    /// Original defeated actor body longword `+14/+16`.
    pub defeated_actor_experience_award: u32,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ActorDeathEntryPlan {
    pub skipped_disabled_actor: bool,
    pub player_death_prompt: Option<PlayerDeathPromptPlan>,
    pub experience_award: Option<ActorDeathExperienceAward>,
    pub refresh_player_experience_display: Option<usize>,
    pub player_advancement_call: Option<ActorDeathPlayerAdvancementCall>,
    pub message: Option<ActorDeathMessage>,
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathSpecialDefeatFlagClear {
    pub matched_special_defeat: bool,
    pub player_actor_flags_before: u8,
    pub player_actor_flags_after: u8,
    pub cleared_flag_mask: Option<u8>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathVisibleNoticeContext {
    pub defeated_actor_record_index: usize,
    pub player_actor_record_index: usize,
    pub defeated_actor_position: ActorDeathMapPosition,
    pub player_actor_position: ActorDeathMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathVisibleNoticePlan {
    pub prefix: ActorDeathNoticePrefix,
    pub defeated_actor_name_call: ActorDeathDefeatedActorNameCall,
    pub phrase_roll_1_to_7: u16,
    pub phrase: ActorDeathNoticePhrase,
    pub visibility_check: ActorDeathVisibilityCheck,
    pub flushes_notice_to_display: bool,
    pub refreshes_player_display: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathCarriedInventoryCleanup {
    pub placement_call: ActorDeathRecordPlacementCall,
    pub cleared_carried_inventory_head: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRelatedRecordSlots {
    pub slot_records: [Option<usize>; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT],
    /// Original related-slot block words `+04/+06`.
    pub primary_alias_record_index: Option<usize>,
    /// Original related-slot block words `+08/+0a`.
    pub secondary_alias_record_index: Option<usize>,
}

impl Default for ActorDeathRelatedRecordSlots {
    fn default() -> Self {
        Self {
            slot_records: [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT],
            primary_alias_record_index: None,
            secondary_alias_record_index: None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ActorDeathRelatedAliasCleared {
    Primary,
    Secondary,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathRelatedRecordCleanup {
    pub slot_index: usize,
    pub record_index: usize,
    pub placement_call: ActorDeathRecordPlacementCall,
    pub cleared_alias: Option<ActorDeathRelatedAliasCleared>,
}

/// Recovered from the entry slice of `0f48:1a4b`.
///
/// The original routine exits immediately for actors already carrying the
/// disabled flag, runs the player-death prompt when the defeated actor is the
/// player, and only awards defeated-actor experience when the acting actor is
/// the player and the defeated actor is not tied to a pending tamed target.
pub fn plan_actor_death_entry(
    context: ActorDeathEntryContext,
    player_experience: &mut u32,
) -> ActorDeathEntryPlan {
    if context.defeated_actor_state_flags_2d & ACTOR_DEATH_DISABLED_FLAG != 0 {
        return ActorDeathEntryPlan {
            skipped_disabled_actor: true,
            player_death_prompt: None,
            experience_award: None,
            refresh_player_experience_display: None,
            player_advancement_call: None,
            message: None,
            dos_return: ACTOR_DEATH_DOS_RETURN,
        };
    }

    let player_death_prompt = (context.defeated_actor_record_index
        == context.player_actor_record_index)
        .then(|| PlayerDeathPromptPlan {
            initial_message: ActorDeathMessage::PlayerDied,
            sound_effect: OriginalSoundEffect::from_selector(PLAYER_DEATH_SOUND_SELECTOR)
                .expect("selector 20 is the recovered player death PC speaker effect"),
            repeated_prompt: ActorDeathMessage::PressEscapeKey,
            exit_key: ACTOR_DEATH_ESCAPE_KEY,
            calls_game_exit: true,
        });

    let mut experience_award = None;
    let mut refresh_player_experience_display = None;
    let mut player_advancement_call = None;
    let mut message = None;

    if context.acting_actor_record_index == context.player_actor_record_index {
        if context.defeated_actor_pending_target_record_index.is_none() {
            let player_experience_before = *player_experience;
            *player_experience =
                player_experience_before.wrapping_add(context.defeated_actor_experience_award);
            experience_award = Some(ActorDeathExperienceAward {
                player_actor_record_index: context.player_actor_record_index,
                defeated_actor_record_index: context.defeated_actor_record_index,
                experience_award: context.defeated_actor_experience_award,
                player_experience_before,
                player_experience_after: *player_experience,
            });
            refresh_player_experience_display = Some(context.player_actor_record_index);
            player_advancement_call = Some(ActorDeathPlayerAdvancementCall {
                player_actor_record_index: context.player_actor_record_index,
                current_actor_record_index: context.player_actor_record_index,
            });
        } else {
            message = Some(ActorDeathMessage::PetMistreatment);
        }
    }

    ActorDeathEntryPlan {
        skipped_disabled_actor: false,
        player_death_prompt,
        experience_award,
        refresh_player_experience_display,
        player_advancement_call,
        message,
        dos_return: ACTOR_DEATH_DOS_RETURN,
    }
}

/// Recovered from the visible death notice slice at `0f48:1b69`.
///
/// The original builds `The <name> <phrase>` first, then only flushes that
/// buffer when the player can see the defeated actor. The player display refresh
/// runs regardless of the visibility result.
pub fn plan_actor_death_visible_notice<F>(
    context: ActorDeathVisibleNoticeContext,
    defeated_actor_visible_to_player: bool,
    one_to_limit: &mut F,
) -> ActorDeathVisibleNoticePlan
where
    F: FnMut(u16) -> u16,
{
    let phrase_roll_1_to_7 = one_to_limit(ACTOR_DEATH_NOTICE_PHRASE_ROLL_LIMIT);
    let phrase = ActorDeathNoticePhrase::from_roll_1_to_7(phrase_roll_1_to_7)
        .expect("07a53(7) returns a one-based death phrase roll");

    ActorDeathVisibleNoticePlan {
        prefix: ActorDeathNoticePrefix::The,
        defeated_actor_name_call: ActorDeathDefeatedActorNameCall {
            defeated_actor_record_index: context.defeated_actor_record_index,
            observing_actor_record_index: context.player_actor_record_index,
        },
        phrase_roll_1_to_7,
        phrase,
        visibility_check: ActorDeathVisibilityCheck {
            player_position: context.player_actor_position,
            defeated_actor_position: context.defeated_actor_position,
            defeated_actor_visible_to_player,
        },
        flushes_notice_to_display: defeated_actor_visible_to_player,
        refreshes_player_display: true,
    }
}

/// Recovered from the carried-inventory cleanup at `0f48:1c4b`.
pub fn cleanup_actor_death_carried_inventory(
    carried_inventory_head: &mut Option<usize>,
    death_position: ActorDeathMapPosition,
) -> Option<ActorDeathCarriedInventoryCleanup> {
    let record_index = carried_inventory_head.take()?;

    Some(ActorDeathCarriedInventoryCleanup {
        placement_call: ActorDeathRecordPlacementCall {
            record_index,
            position: death_position,
        },
        cleared_carried_inventory_head: true,
    })
}

/// Recovered from the related-record slot cleanup at `0f48:1c85`.
///
/// Slots `0` and `1` can be duplicated by two alias fields inside the related
/// block. The original only clears an alias when the corresponding occupied
/// slot points at the same record.
pub fn cleanup_actor_death_related_record_slots(
    related_slots: &mut ActorDeathRelatedRecordSlots,
    death_position: ActorDeathMapPosition,
) -> Vec<ActorDeathRelatedRecordCleanup> {
    let mut cleanups = Vec::new();

    for slot_index in 0..ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT {
        let Some(record_index) = related_slots.slot_records[slot_index].take() else {
            continue;
        };

        let cleared_alias = match slot_index {
            0 if related_slots.primary_alias_record_index == Some(record_index) => {
                related_slots.primary_alias_record_index = None;
                Some(ActorDeathRelatedAliasCleared::Primary)
            }
            1 if related_slots.secondary_alias_record_index == Some(record_index) => {
                related_slots.secondary_alias_record_index = None;
                Some(ActorDeathRelatedAliasCleared::Secondary)
            }
            _ => None,
        };

        cleanups.push(ActorDeathRelatedRecordCleanup {
            slot_index,
            record_index,
            placement_call: ActorDeathRecordPlacementCall {
                record_index,
                position: death_position,
            },
            cleared_alias,
        });
    }

    cleanups
}

/// Maximum drop count the remains generator `0d01:172c` accepts before
/// normalizing to one (`count > 8 -> 1`).
pub const DEATH_REMAINS_MAX_COUNT: u16 = 8;

/// Translation of the count normalization in the remains generator `0d01:172c`:
/// a requested drop count above `8` is reduced to `1`; otherwise it is unchanged.
pub fn normalize_death_remains_count(count: u16) -> u16 {
    if count > DEATH_REMAINS_MAX_COUNT {
        1
    } else {
        count
    }
}

/// Translation of the drop-type selection in the remains generator `0d01:172c`.
/// Each drop rolls `one_to_inclusive(8)` (`07a53`) and takes `roll - 1` (`0..=7`)
/// as the drop type, rerolling (returns `None`) when it lands on `5` or `6`, and
/// accepting the other six types (`0,1,2,3,4,7`). The accepted type then indexes
/// a per-type range table (`0xe2ab`) for the drop quantity.
pub fn death_remains_drop_type(roll_1_to_8: u16) -> Option<u16> {
    let drop_type = roll_1_to_8.wrapping_sub(1);
    if drop_type <= 4 || drop_type == 7 {
        Some(drop_type)
    } else {
        None
    }
}

/// Recovered from the defeated-actor remains creation call at `0f48:1d55`.
///
/// Actor definition byte `+21 & 0x04` suppresses this helper. Otherwise the
/// defeated actor's power byte chooses how many remains/object records the
/// helper should try to create at the death position. The called helper
/// (`0d01:172c`, `normalize_death_remains_count` / `death_remains_drop_type`)
/// also normalizes counts above eight back to one before it spawns records.
pub fn plan_actor_death_remains_creation(
    actor_definition_flags_21: u8,
    actor_power: u8,
    death_position: ActorDeathMapPosition,
) -> Option<ActorDeathRemainsCreationCall> {
    if actor_definition_flags_21 & ACTOR_DEATH_REMAINS_SUPPRESS_FLAG != 0 {
        return None;
    }

    let requested_remains_count = u16::from(actor_power) / ACTOR_DEATH_REMAINS_POWER_BUCKET_DIVISOR
        + ACTOR_DEATH_REMAINS_POWER_BUCKET_BONUS;
    let helper_spawn_count = if requested_remains_count > ACTOR_DEATH_REMAINS_HELPER_SPAWN_COUNT_CAP
    {
        1
    } else {
        requested_remains_count
    };

    Some(ActorDeathRemainsCreationCall {
        actor_power,
        requested_remains_count,
        helper_spawn_count,
        position: death_position,
    })
}

pub const fn actor_death_remains_spawn_request(
    drop_family_selector: u16,
    category_index: u16,
    actor_power: u8,
) -> AdventureObjectSpawnRequest {
    AdventureObjectSpawnRequest {
        family_selector_arg_06: drop_family_selector as i16,
        category_index_arg_08: category_index as i16,
        variant_index_arg_0a: SPAWN_AUTO_INDEX,
        depth_arg_0c: actor_power as i16,
        effect_word_arg_0e: SPAWN_AUTO_INDEX,
        child_group_arg_10: SPAWN_AUTO_INDEX,
    }
}

pub const fn actor_death_random_drop_spawn_request(actor_power: u8) -> AdventureObjectSpawnRequest {
    AdventureObjectSpawnRequest {
        family_selector_arg_06: ACTOR_DEATH_RANDOM_DROP_FAMILY_SELECTOR,
        category_index_arg_08: ACTOR_DEATH_RANDOM_DROP_CATEGORY_INDEX,
        variant_index_arg_0a: ACTOR_DEATH_RANDOM_DROP_VARIANT_INDEX,
        depth_arg_0c: actor_power as i16,
        effect_word_arg_0e: ACTOR_DEATH_RANDOM_DROP_EFFECT_WORD,
        child_group_arg_10: SPAWN_AUTO_INDEX,
    }
}

pub const fn actor_death_random_drop_marker_effect(
    defeated_actor_kind: u8,
    defeated_actor_archetype: u8,
) -> SpawnEffectSpec {
    SpawnEffectSpec {
        word_08: ACTOR_DEATH_RANDOM_DROP_MARKER_KIND,
        word_0a: 0,
        word_0e: 0,
        word_10: defeated_actor_kind as u16,
        word_12: defeated_actor_archetype as u16,
    }
}

/// Recovered from the random death-drop branch at `0f48:1dba`.
///
/// The original rolls `07a53(20)` and only asks the adventure-object allocator
/// for a drop when the one-based roll is below eight. When allocation succeeds
/// it prepends a marker effect carrying the defeated actor kind/archetype, then
/// places the spawned record at the death position.
pub fn plan_actor_death_random_drop<F, A>(
    defeated_actor_kind: u8,
    defeated_actor_archetype: u8,
    actor_power: u8,
    death_position: ActorDeathMapPosition,
    one_to_limit: &mut F,
    allocate_drop: &mut A,
) -> ActorDeathRandomDropPlan
where
    F: FnMut(u16) -> u16,
    A: FnMut(AdventureObjectSpawnRequest) -> Option<usize>,
{
    let roll_1_to_20 = one_to_limit(ACTOR_DEATH_RANDOM_DROP_ROLL_LIMIT);
    if roll_1_to_20 >= ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE {
        return ActorDeathRandomDropPlan {
            roll_1_to_20,
            spawn_request: None,
            allocated_drop_record_index: None,
            marker_attachment_call: None,
            placement_call: None,
        };
    }

    let spawn_request = actor_death_random_drop_spawn_request(actor_power);
    let allocated_drop_record_index = allocate_drop(spawn_request);
    let marker_attachment_call = allocated_drop_record_index.map(|drop_record_index| {
        ActorDeathRandomDropMarkerAttachmentCall {
            drop_record_index,
            marker_effect: actor_death_random_drop_marker_effect(
                defeated_actor_kind,
                defeated_actor_archetype,
            ),
        }
    });
    let placement_call =
        allocated_drop_record_index.map(|record_index| ActorDeathRecordPlacementCall {
            record_index,
            position: death_position,
        });

    ActorDeathRandomDropPlan {
        roll_1_to_20,
        spawn_request: Some(spawn_request),
        allocated_drop_record_index,
        marker_attachment_call,
        placement_call,
    }
}

/// Recovered from the actor-list target cleanup at `0f48:1e3f`.
///
/// The original walks the global actor list, clears any active target
/// `+10/+12` that still points at the defeated actor, and for matching pending
/// tamed target links `+0c/+0e` it also removes the tamed follow, standoff, and
/// one targeting child effect from the surviving actor.
pub fn cleanup_actor_death_target_references(
    actors: &mut [ActorDeathTargetCleanupActor],
    child_effects: &mut [ActorDeathChildEffectRecord],
    actor_list_head_record_index: Option<usize>,
    defeated_actor_record_index: usize,
) -> Vec<ActorDeathTargetReferenceCleanup> {
    let mut cleanups = Vec::new();
    let mut cursor = actor_list_head_record_index;

    while let Some(actor_record_index) = cursor {
        let Some(actor) = actors.get_mut(actor_record_index) else {
            break;
        };
        cursor = actor.next_actor_record_index;

        let mut cleared_active_target = false;
        if actor.active_target_record_index == Some(defeated_actor_record_index) {
            actor.active_target_record_index = None;
            cleared_active_target = true;
        }

        let mut cleared_pending_tamed_target = false;
        let mut tamed_child_effect_lookup_calls = Vec::new();
        let mut tamed_child_effect_removal_calls = Vec::new();
        let mut diagnostic_message = None;

        if actor.pending_tamed_target_record_index == Some(defeated_actor_record_index) {
            actor.pending_tamed_target_record_index = None;
            cleared_pending_tamed_target = true;

            if remove_actor_death_tamed_child_effect(
                actor_record_index,
                &mut actor.child_effect_head_record_index,
                child_effects,
                ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                &mut tamed_child_effect_lookup_calls,
                &mut tamed_child_effect_removal_calls,
            )
            .is_none()
            {
                diagnostic_message = Some(ActorDeathDiagnosticMessage::MissingTamedFollowEffectKm1);
            }

            remove_actor_death_tamed_child_effect(
                actor_record_index,
                &mut actor.child_effect_head_record_index,
                child_effects,
                ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                &mut tamed_child_effect_lookup_calls,
                &mut tamed_child_effect_removal_calls,
            );

            remove_actor_death_tamed_child_effect(
                actor_record_index,
                &mut actor.child_effect_head_record_index,
                child_effects,
                ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                &mut tamed_child_effect_lookup_calls,
                &mut tamed_child_effect_removal_calls,
            );
        }

        if cleared_active_target || cleared_pending_tamed_target {
            cleanups.push(ActorDeathTargetReferenceCleanup {
                actor_record_index,
                cleared_active_target,
                cleared_pending_tamed_target,
                tamed_child_effect_lookup_calls,
                tamed_child_effect_removal_calls,
                diagnostic_message,
            });
        }
    }

    cleanups
}

fn remove_actor_death_tamed_child_effect(
    actor_record_index: usize,
    child_effect_head_record_index: &mut Option<usize>,
    child_effects: &mut [ActorDeathChildEffectRecord],
    child_effect_kind: u16,
    lookup_calls: &mut Vec<ActorDeathTamedChildEffectLookupCall>,
    removal_calls: &mut Vec<ActorDeathTamedChildEffectRemovalCall>,
) -> Option<usize> {
    lookup_calls.push(ActorDeathTamedChildEffectLookupCall {
        actor_record_index,
        child_effect_kind,
    });

    let child_effect_record_index = find_actor_death_child_effect(
        *child_effect_head_record_index,
        child_effects,
        child_effect_kind,
    )?;
    detach_actor_death_child_effect(
        child_effect_head_record_index,
        child_effects,
        child_effect_record_index,
    );
    removal_calls.push(ActorDeathTamedChildEffectRemovalCall {
        actor_record_index,
        child_effect_record_index,
        child_effect_kind,
    });
    Some(child_effect_record_index)
}

fn find_actor_death_child_effect(
    mut cursor: Option<usize>,
    child_effects: &[ActorDeathChildEffectRecord],
    child_effect_kind: u16,
) -> Option<usize> {
    while let Some(child_effect_record_index) = cursor {
        let child_effect = child_effects.get(child_effect_record_index)?;
        if child_effect.effect_kind_word_08 == child_effect_kind {
            return Some(child_effect_record_index);
        }

        cursor = child_effect.next_child_effect_record_index;
    }

    None
}

fn detach_actor_death_child_effect(
    child_effect_head_record_index: &mut Option<usize>,
    child_effects: &mut [ActorDeathChildEffectRecord],
    child_effect_record_index: usize,
) -> bool {
    let Some(child_effect) = child_effects.get(child_effect_record_index) else {
        return false;
    };
    let previous = child_effect.previous_child_effect_record_index;
    let next = child_effect.next_child_effect_record_index;

    if let Some(previous) = previous {
        let Some(previous_child_effect) = child_effects.get_mut(previous) else {
            return false;
        };
        previous_child_effect.next_child_effect_record_index = next;
    } else if *child_effect_head_record_index == Some(child_effect_record_index) {
        *child_effect_head_record_index = next;
    }

    if let Some(next) = next {
        let Some(next_child_effect) = child_effects.get_mut(next) else {
            return false;
        };
        next_child_effect.previous_child_effect_record_index = previous;
    }

    let Some(child_effect) = child_effects.get_mut(child_effect_record_index) else {
        return false;
    };
    child_effect.next_child_effect_record_index = None;
    child_effect.previous_child_effect_record_index = None;
    true
}

/// Recovered from custom-description cleanup helper `0f48:1f8c`.
///
/// The helper removes at most one custom-description effect `0x0095` from the
/// defeated actor's direct child/effect list, then from every record in each
/// related-record slot chain, then from every carried-inventory record chain
/// node. Before each removal it clears the selected 40-byte description text
/// slot, using the matched effect's word `+12` as the description-table index.
pub fn cleanup_actor_death_custom_description_effects(
    defeated_actor_child_effect_head_record_index: &mut Option<usize>,
    related_record_slots: &[Option<usize>; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT],
    carried_inventory_head_record_index: Option<usize>,
    owner_records: &mut [ActorDeathCustomDescriptionOwnerRecord],
    child_effects: &mut [ActorDeathChildEffectRecord],
) -> Vec<ActorDeathCustomDescriptionEffectCleanup> {
    let mut cleanups = Vec::new();

    if let Some(cleanup) = cleanup_actor_death_custom_description_effect_for_owner(
        ActorDeathCustomDescriptionOwner::DefeatedActor,
        defeated_actor_child_effect_head_record_index,
        child_effects,
        ActorDeathCustomDescriptionRemovalRoutine::DirectActorChildEffect,
    ) {
        cleanups.push(cleanup);
    }

    for (related_slot_index, slot_head_record_index) in related_record_slots.iter().enumerate() {
        let mut cursor = *slot_head_record_index;
        while let Some(record_index) = cursor {
            let Some(owner_record) = owner_records.get_mut(record_index) else {
                break;
            };
            cursor = owner_record.next_record_index;

            if let Some(cleanup) = cleanup_actor_death_custom_description_effect_for_owner(
                ActorDeathCustomDescriptionOwner::RelatedRecord {
                    related_slot_index,
                    record_index,
                },
                &mut owner_record.owned_child_effect_head_record_index,
                child_effects,
                ActorDeathCustomDescriptionRemovalRoutine::OwnedRecordChildEffect,
            ) {
                cleanups.push(cleanup);
            }
        }
    }

    let mut cursor = carried_inventory_head_record_index;
    while let Some(record_index) = cursor {
        let Some(owner_record) = owner_records.get_mut(record_index) else {
            break;
        };
        cursor = owner_record.next_record_index;

        if let Some(cleanup) = cleanup_actor_death_custom_description_effect_for_owner(
            ActorDeathCustomDescriptionOwner::CarriedInventoryRecord { record_index },
            &mut owner_record.owned_child_effect_head_record_index,
            child_effects,
            ActorDeathCustomDescriptionRemovalRoutine::OwnedRecordChildEffect,
        ) {
            cleanups.push(cleanup);
        }
    }

    cleanups
}

fn cleanup_actor_death_custom_description_effect_for_owner(
    owner: ActorDeathCustomDescriptionOwner,
    child_effect_head_record_index: &mut Option<usize>,
    child_effects: &mut [ActorDeathChildEffectRecord],
    removal_routine: ActorDeathCustomDescriptionRemovalRoutine,
) -> Option<ActorDeathCustomDescriptionEffectCleanup> {
    let child_effect_record_index = find_actor_death_child_effect(
        *child_effect_head_record_index,
        child_effects,
        ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
    )?;
    let description_table_index = child_effects.get(child_effect_record_index)?.effect_word_12;
    if !detach_actor_death_child_effect(
        child_effect_head_record_index,
        child_effects,
        child_effect_record_index,
    ) {
        return None;
    }

    let text_clear_call = ActorDeathCustomDescriptionTextClearCall {
        description_table_index,
        byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
    };
    let removal_call = ActorDeathCustomDescriptionRemovalCall {
        owner,
        child_effect_record_index,
        child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
        removal_routine,
    };

    Some(ActorDeathCustomDescriptionEffectCleanup {
        owner,
        child_effect_record_index,
        text_clear_call,
        removal_call,
    })
}

/// Recovered from the final map cleanup call in `0f48:1a4b`.
///
/// After custom-description cleanup, the original calls the tile word2
/// service/free wrapper `0af5:14ff` with the defeated actor's map position.
/// The wrapper is a no-op when the tile has no empty/object slot in word `+02`;
/// otherwise it resolves the word2 table entry and runs the translated
/// local/external cleanup call sequence.
pub fn plan_actor_death_map_empty_object_cleanup(
    death_position: ActorDeathMapPosition,
    death_tile: TileCell,
    word2_table: &[Option<usize>],
) -> ActorDeathMapEmptyObjectCleanupCall {
    ActorDeathMapEmptyObjectCleanupCall {
        position: death_position,
        service_request: map_tile_empty_object_service_request(death_tile, word2_table),
    }
}

/// Recovered from the compact actor-record removal cleanup at `0f48:2130`.
///
/// This entry skips disabled actors, then runs the same custom-description
/// cleanup helper, surviving actor target-reference cleanup, and final map
/// word2 service/free call used by the actor-death tail. It does not create
/// remains, random death drops, carried-inventory placement, or death notices.
#[allow(clippy::too_many_arguments)]
pub fn cleanup_actor_record_removal_references(
    actor_state_flags_2d: u8,
    actor_record_index: usize,
    actor_position: ActorDeathMapPosition,
    actor_child_effect_head_record_index: &mut Option<usize>,
    related_record_slots: &[Option<usize>; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT],
    carried_inventory_head_record_index: Option<usize>,
    owner_records: &mut [ActorDeathCustomDescriptionOwnerRecord],
    child_effects: &mut [ActorDeathChildEffectRecord],
    actors: &mut [ActorDeathTargetCleanupActor],
    actor_list_head_record_index: Option<usize>,
    actor_tile: TileCell,
    word2_table: &[Option<usize>],
) -> ActorRecordRemovalCleanupOutcome {
    if actor_state_flags_2d & ACTOR_DEATH_DISABLED_FLAG != 0 {
        return ActorRecordRemovalCleanupOutcome {
            skipped_disabled_actor: true,
            custom_description_cleanups: Vec::new(),
            target_reference_cleanups: Vec::new(),
            map_empty_object_cleanup: None,
            dos_return: ACTOR_DEATH_DOS_RETURN,
        };
    }

    let custom_description_cleanups = cleanup_actor_death_custom_description_effects(
        actor_child_effect_head_record_index,
        related_record_slots,
        carried_inventory_head_record_index,
        owner_records,
        child_effects,
    );
    let target_reference_cleanups = cleanup_actor_death_target_references(
        actors,
        child_effects,
        actor_list_head_record_index,
        actor_record_index,
    );
    let map_empty_object_cleanup = Some(plan_actor_death_map_empty_object_cleanup(
        actor_position,
        actor_tile,
        word2_table,
    ));

    ActorRecordRemovalCleanupOutcome {
        skipped_disabled_actor: false,
        custom_description_cleanups,
        target_reference_cleanups,
        map_empty_object_cleanup,
        dos_return: ACTOR_DEATH_DOS_RETURN,
    }
}

/// Recovered from `0f48:1c2b`.
///
/// The raw cleanup checks defeated actor bytes `+27 == 0` and `+26 == 0x11`,
/// then clears bit `0x04` from the player actor's byte `+30`. The gameplay
/// meaning of this player flag is still pending.
pub fn apply_actor_death_special_defeat_player_flag_clear(
    defeated_actor_kind: u8,
    defeated_actor_archetype: u8,
    player_actor_flags_30: &mut u8,
) -> ActorDeathSpecialDefeatFlagClear {
    let player_actor_flags_before = *player_actor_flags_30;
    let matched_special_defeat = defeated_actor_kind == ACTOR_DEATH_SPECIAL_KIND
        && defeated_actor_archetype == ACTOR_DEATH_SPECIAL_ARCHETYPE;

    if matched_special_defeat {
        *player_actor_flags_30 &= !ACTOR_DEATH_SPECIAL_PLAYER_FLAG_CLEAR_MASK;
    }

    ActorDeathSpecialDefeatFlagClear {
        matched_special_defeat,
        player_actor_flags_before,
        player_actor_flags_after: *player_actor_flags_30,
        cleared_flag_mask: matched_special_defeat
            .then_some(ACTOR_DEATH_SPECIAL_PLAYER_FLAG_CLEAR_MASK),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn death_context() -> ActorDeathEntryContext {
        ActorDeathEntryContext {
            defeated_actor_record_index: 7,
            player_actor_record_index: 1,
            acting_actor_record_index: 1,
            defeated_actor_state_flags_2d: 0,
            defeated_actor_pending_target_record_index: None,
            defeated_actor_experience_award: 250,
        }
    }

    fn visible_notice_context() -> ActorDeathVisibleNoticeContext {
        ActorDeathVisibleNoticeContext {
            defeated_actor_record_index: 7,
            player_actor_record_index: 1,
            defeated_actor_position: ActorDeathMapPosition { x: 20, y: 9 },
            player_actor_position: ActorDeathMapPosition { x: 18, y: 8 },
        }
    }

    const fn death_position() -> ActorDeathMapPosition {
        ActorDeathMapPosition { x: 20, y: 9 }
    }

    #[test]
    fn actor_death_entry_exits_immediately_for_disabled_actor() {
        let mut player_experience = 10_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_state_flags_2d: ACTOR_DEATH_DISABLED_FLAG,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 10_000);
        assert_eq!(
            plan,
            ActorDeathEntryPlan {
                skipped_disabled_actor: true,
                player_death_prompt: None,
                experience_award: None,
                refresh_player_experience_display: None,
                player_advancement_call: None,
                message: None,
                dos_return: ACTOR_DEATH_DOS_RETURN,
            }
        );
    }

    #[test]
    fn actor_death_entry_plans_player_death_prompt() {
        let mut player_experience = 100;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_record_index: 1,
                acting_actor_record_index: 2,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 100);
        assert_eq!(
            plan.player_death_prompt,
            Some(PlayerDeathPromptPlan {
                initial_message: ActorDeathMessage::PlayerDied,
                sound_effect: OriginalSoundEffect::InterruptibleDeepPulseSequence,
                repeated_prompt: ActorDeathMessage::PressEscapeKey,
                exit_key: ACTOR_DEATH_ESCAPE_KEY,
                calls_game_exit: true,
            })
        );
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.dos_return, ACTOR_DEATH_DOS_RETURN);
    }

    #[test]
    fn actor_death_entry_awards_experience_when_player_defeats_untamed_actor() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(death_context(), &mut player_experience);

        assert_eq!(player_experience, 1_250);
        assert_eq!(
            plan.experience_award,
            Some(ActorDeathExperienceAward {
                player_actor_record_index: 1,
                defeated_actor_record_index: 7,
                experience_award: 250,
                player_experience_before: 1_000,
                player_experience_after: 1_250,
            })
        );
        assert_eq!(plan.refresh_player_experience_display, Some(1));
        assert_eq!(
            plan.player_advancement_call,
            Some(ActorDeathPlayerAdvancementCall {
                player_actor_record_index: 1,
                current_actor_record_index: 1,
            })
        );
        assert_eq!(plan.message, None);
    }

    #[test]
    fn actor_death_entry_uses_wrapping_experience_award() {
        let mut player_experience = u32::MAX - 5;
        let plan = plan_actor_death_entry(death_context(), &mut player_experience);

        assert_eq!(player_experience, 244);
        assert_eq!(
            plan.experience_award
                .map(|award| award.player_experience_after),
            Some(244)
        );
    }

    #[test]
    fn actor_death_entry_warns_when_player_defeats_tamed_actor() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                defeated_actor_pending_target_record_index: Some(1),
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 1_000);
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.refresh_player_experience_display, None);
        assert_eq!(plan.player_advancement_call, None);
        assert_eq!(plan.message, Some(ActorDeathMessage::PetMistreatment));
    }

    #[test]
    fn actor_death_entry_skips_player_award_when_non_player_actor_defeats_target() {
        let mut player_experience = 1_000;
        let plan = plan_actor_death_entry(
            ActorDeathEntryContext {
                acting_actor_record_index: 2,
                ..death_context()
            },
            &mut player_experience,
        );

        assert_eq!(player_experience, 1_000);
        assert_eq!(plan.experience_award, None);
        assert_eq!(plan.refresh_player_experience_display, None);
        assert_eq!(plan.player_advancement_call, None);
        assert_eq!(plan.message, None);
    }

    #[test]
    fn actor_death_notice_phrase_table_matches_recovered_order() {
        assert_eq!(
            (1..=7)
                .map(ActorDeathNoticePhrase::from_roll_1_to_7)
                .collect::<Vec<_>>(),
            vec![
                Some(ActorDeathNoticePhrase::DiesInExtremeAgony),
                Some(ActorDeathNoticePhrase::MoansGroansAndFallsDownDead),
                Some(ActorDeathNoticePhrase::ShakesAndDiesInConvulsions),
                Some(ActorDeathNoticePhrase::BleedsFountainsOfIchorAndDies),
                Some(ActorDeathNoticePhrase::ScreamsAndCroaksOnTheSpot),
                Some(ActorDeathNoticePhrase::TeetersTottersAndExpiresWithAHiss),
                Some(ActorDeathNoticePhrase::IsPushingUpDaisiesItIsAnExMonster),
            ]
        );
        assert_eq!(ActorDeathNoticePhrase::from_roll_1_to_7(0), None);
        assert_eq!(ActorDeathNoticePhrase::from_roll_1_to_7(8), None);
    }

    #[test]
    fn actor_death_visible_notice_builds_and_flushes_visible_defeat_text() {
        let mut calls = Vec::new();
        let plan = plan_actor_death_visible_notice(visible_notice_context(), true, &mut |limit| {
            calls.push(limit);
            1
        });

        assert_eq!(calls, vec![ACTOR_DEATH_NOTICE_PHRASE_ROLL_LIMIT]);
        assert_eq!(
            plan,
            ActorDeathVisibleNoticePlan {
                prefix: ActorDeathNoticePrefix::The,
                defeated_actor_name_call: ActorDeathDefeatedActorNameCall {
                    defeated_actor_record_index: 7,
                    observing_actor_record_index: 1,
                },
                phrase_roll_1_to_7: 1,
                phrase: ActorDeathNoticePhrase::DiesInExtremeAgony,
                visibility_check: ActorDeathVisibilityCheck {
                    player_position: ActorDeathMapPosition { x: 18, y: 8 },
                    defeated_actor_position: ActorDeathMapPosition { x: 20, y: 9 },
                    defeated_actor_visible_to_player: true,
                },
                flushes_notice_to_display: true,
                refreshes_player_display: true,
            }
        );
    }

    #[test]
    fn actor_death_visible_notice_still_rolls_phrase_when_defeat_is_hidden() {
        let plan = plan_actor_death_visible_notice(visible_notice_context(), false, &mut |_| 7);

        assert_eq!(plan.phrase_roll_1_to_7, 7);
        assert_eq!(
            plan.phrase,
            ActorDeathNoticePhrase::IsPushingUpDaisiesItIsAnExMonster
        );
        assert!(!plan.flushes_notice_to_display);
        assert!(plan.refreshes_player_display);
    }

    #[test]
    fn actor_death_carried_inventory_cleanup_places_and_clears_chain() {
        let mut carried_inventory_head = Some(42);

        assert_eq!(
            cleanup_actor_death_carried_inventory(&mut carried_inventory_head, death_position()),
            Some(ActorDeathCarriedInventoryCleanup {
                placement_call: ActorDeathRecordPlacementCall {
                    record_index: 42,
                    position: death_position(),
                },
                cleared_carried_inventory_head: true,
            })
        );
        assert_eq!(carried_inventory_head, None);
    }

    #[test]
    fn actor_death_carried_inventory_cleanup_skips_empty_chain() {
        let mut carried_inventory_head = None;

        assert_eq!(
            cleanup_actor_death_carried_inventory(&mut carried_inventory_head, death_position()),
            None
        );
        assert_eq!(carried_inventory_head, None);
    }

    #[test]
    fn actor_death_related_record_cleanup_places_slots_and_clears_matching_aliases() {
        let mut related_slots = ActorDeathRelatedRecordSlots::default();
        related_slots.slot_records[0] = Some(3);
        related_slots.slot_records[1] = Some(4);
        related_slots.slot_records[5] = Some(9);
        related_slots.primary_alias_record_index = Some(3);
        related_slots.secondary_alias_record_index = Some(4);

        let cleanups =
            cleanup_actor_death_related_record_slots(&mut related_slots, death_position());

        assert_eq!(
            cleanups,
            vec![
                ActorDeathRelatedRecordCleanup {
                    slot_index: 0,
                    record_index: 3,
                    placement_call: ActorDeathRecordPlacementCall {
                        record_index: 3,
                        position: death_position(),
                    },
                    cleared_alias: Some(ActorDeathRelatedAliasCleared::Primary),
                },
                ActorDeathRelatedRecordCleanup {
                    slot_index: 1,
                    record_index: 4,
                    placement_call: ActorDeathRecordPlacementCall {
                        record_index: 4,
                        position: death_position(),
                    },
                    cleared_alias: Some(ActorDeathRelatedAliasCleared::Secondary),
                },
                ActorDeathRelatedRecordCleanup {
                    slot_index: 5,
                    record_index: 9,
                    placement_call: ActorDeathRecordPlacementCall {
                        record_index: 9,
                        position: death_position(),
                    },
                    cleared_alias: None,
                },
            ]
        );
        assert_eq!(
            related_slots,
            ActorDeathRelatedRecordSlots {
                slot_records: [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT],
                primary_alias_record_index: None,
                secondary_alias_record_index: None,
            }
        );
    }

    #[test]
    fn actor_death_related_record_cleanup_preserves_nonmatching_aliases() {
        let mut related_slots = ActorDeathRelatedRecordSlots::default();
        related_slots.slot_records[0] = Some(3);
        related_slots.slot_records[1] = Some(4);
        related_slots.primary_alias_record_index = Some(30);
        related_slots.secondary_alias_record_index = Some(40);

        let cleanups =
            cleanup_actor_death_related_record_slots(&mut related_slots, death_position());

        assert_eq!(cleanups.len(), 2);
        assert_eq!(cleanups[0].cleared_alias, None);
        assert_eq!(cleanups[1].cleared_alias, None);
        assert_eq!(related_slots.primary_alias_record_index, Some(30));
        assert_eq!(related_slots.secondary_alias_record_index, Some(40));
        assert_eq!(
            related_slots.slot_records,
            [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT]
        );
    }

    #[test]
    fn actor_death_remains_creation_uses_power_bucket_and_position() {
        for (actor_power, requested_remains_count) in [(0, 1), (8, 1), (9, 2), (17, 2), (18, 3)] {
            assert_eq!(
                plan_actor_death_remains_creation(0, actor_power, death_position()),
                Some(ActorDeathRemainsCreationCall {
                    actor_power,
                    requested_remains_count,
                    helper_spawn_count: requested_remains_count,
                    position: death_position(),
                })
            );
        }
    }

    #[test]
    fn actor_death_remains_creation_honors_definition_suppress_flag() {
        assert_eq!(
            plan_actor_death_remains_creation(
                ACTOR_DEATH_REMAINS_SUPPRESS_FLAG,
                18,
                death_position()
            ),
            None
        );
    }

    #[test]
    fn actor_death_remains_creation_keeps_helper_spawn_count_cap() {
        assert_eq!(
            plan_actor_death_remains_creation(0, 72, death_position()),
            Some(ActorDeathRemainsCreationCall {
                actor_power: 72,
                requested_remains_count: 9,
                helper_spawn_count: 1,
                position: death_position(),
            })
        );
    }

    #[test]
    fn actor_death_remains_spawn_request_matches_original_call_profile() {
        assert_eq!(
            actor_death_remains_spawn_request(7, 2, 18),
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 7,
                category_index_arg_08: 2,
                variant_index_arg_0a: SPAWN_AUTO_INDEX,
                depth_arg_0c: 18,
                effect_word_arg_0e: SPAWN_AUTO_INDEX,
                child_group_arg_10: SPAWN_AUTO_INDEX,
            }
        );
    }

    #[test]
    fn actor_death_random_drop_skips_allocator_when_roll_misses() {
        let mut roll_limits = Vec::new();
        let mut allocation_calls = Vec::new();

        let plan = plan_actor_death_random_drop(
            4,
            5,
            18,
            death_position(),
            &mut |limit| {
                roll_limits.push(limit);
                ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE
            },
            &mut |request| {
                allocation_calls.push(request);
                Some(99)
            },
        );

        assert_eq!(roll_limits, vec![ACTOR_DEATH_RANDOM_DROP_ROLL_LIMIT]);
        assert!(allocation_calls.is_empty());
        assert_eq!(
            plan,
            ActorDeathRandomDropPlan {
                roll_1_to_20: ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE,
                spawn_request: None,
                allocated_drop_record_index: None,
                marker_attachment_call: None,
                placement_call: None,
            }
        );
    }

    #[test]
    fn actor_death_random_drop_records_failed_spawn_attempt() {
        let mut allocation_calls = Vec::new();
        let expected_request = actor_death_random_drop_spawn_request(18);

        let plan = plan_actor_death_random_drop(
            4,
            5,
            18,
            death_position(),
            &mut |_| ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE - 1,
            &mut |request| {
                allocation_calls.push(request);
                None
            },
        );

        assert_eq!(allocation_calls, vec![expected_request]);
        assert_eq!(
            plan,
            ActorDeathRandomDropPlan {
                roll_1_to_20: ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE - 1,
                spawn_request: Some(expected_request),
                allocated_drop_record_index: None,
                marker_attachment_call: None,
                placement_call: None,
            }
        );
    }

    #[test]
    fn actor_death_random_drop_attaches_marker_and_places_allocated_drop() {
        let mut roll_limits = Vec::new();
        let mut allocation_calls = Vec::new();
        let expected_request = AdventureObjectSpawnRequest {
            family_selector_arg_06: ACTOR_DEATH_RANDOM_DROP_FAMILY_SELECTOR,
            category_index_arg_08: ACTOR_DEATH_RANDOM_DROP_CATEGORY_INDEX,
            variant_index_arg_0a: ACTOR_DEATH_RANDOM_DROP_VARIANT_INDEX,
            depth_arg_0c: 18,
            effect_word_arg_0e: ACTOR_DEATH_RANDOM_DROP_EFFECT_WORD,
            child_group_arg_10: SPAWN_AUTO_INDEX,
        };

        let plan = plan_actor_death_random_drop(
            4,
            5,
            18,
            death_position(),
            &mut |limit| {
                roll_limits.push(limit);
                1
            },
            &mut |request| {
                allocation_calls.push(request);
                Some(55)
            },
        );

        assert_eq!(roll_limits, vec![ACTOR_DEATH_RANDOM_DROP_ROLL_LIMIT]);
        assert_eq!(allocation_calls, vec![expected_request]);
        assert_eq!(
            plan,
            ActorDeathRandomDropPlan {
                roll_1_to_20: 1,
                spawn_request: Some(expected_request),
                allocated_drop_record_index: Some(55),
                marker_attachment_call: Some(ActorDeathRandomDropMarkerAttachmentCall {
                    drop_record_index: 55,
                    marker_effect: SpawnEffectSpec {
                        word_08: ACTOR_DEATH_RANDOM_DROP_MARKER_KIND,
                        word_0a: 0,
                        word_0e: 0,
                        word_10: 4,
                        word_12: 5,
                    },
                }),
                placement_call: Some(ActorDeathRecordPlacementCall {
                    record_index: 55,
                    position: death_position(),
                }),
            }
        );
    }

    #[test]
    fn actor_death_target_cleanup_follows_actor_list_and_clears_active_targets() {
        let mut actors = vec![
            ActorDeathTargetCleanupActor {
                active_target_record_index: Some(7),
                ..ActorDeathTargetCleanupActor::default()
            },
            ActorDeathTargetCleanupActor {
                next_actor_record_index: Some(2),
                active_target_record_index: Some(7),
                pending_tamed_target_record_index: Some(30),
                ..ActorDeathTargetCleanupActor::default()
            },
            ActorDeathTargetCleanupActor {
                active_target_record_index: Some(7),
                ..ActorDeathTargetCleanupActor::default()
            },
        ];
        let mut child_effects = Vec::new();

        let cleanups =
            cleanup_actor_death_target_references(&mut actors, &mut child_effects, Some(1), 7);

        assert_eq!(
            cleanups,
            vec![
                ActorDeathTargetReferenceCleanup {
                    actor_record_index: 1,
                    cleared_active_target: true,
                    cleared_pending_tamed_target: false,
                    tamed_child_effect_lookup_calls: Vec::new(),
                    tamed_child_effect_removal_calls: Vec::new(),
                    diagnostic_message: None,
                },
                ActorDeathTargetReferenceCleanup {
                    actor_record_index: 2,
                    cleared_active_target: true,
                    cleared_pending_tamed_target: false,
                    tamed_child_effect_lookup_calls: Vec::new(),
                    tamed_child_effect_removal_calls: Vec::new(),
                    diagnostic_message: None,
                },
            ]
        );
        assert_eq!(actors[0].active_target_record_index, Some(7));
        assert_eq!(actors[1].active_target_record_index, None);
        assert_eq!(actors[1].pending_tamed_target_record_index, Some(30));
        assert_eq!(actors[2].active_target_record_index, None);
    }

    #[test]
    fn actor_death_target_cleanup_clears_tamed_target_and_removes_child_effects() {
        let mut actors = vec![ActorDeathTargetCleanupActor {
            pending_tamed_target_record_index: Some(7),
            child_effect_head_record_index: Some(0),
            ..ActorDeathTargetCleanupActor::default()
        }];
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(2),
                previous_child_effect_record_index: Some(0),
                effect_kind_word_08: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(3),
                previous_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: Some(2),
                effect_kind_word_08: 0x9999,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups =
            cleanup_actor_death_target_references(&mut actors, &mut child_effects, Some(0), 7);

        assert_eq!(
            cleanups,
            vec![ActorDeathTargetReferenceCleanup {
                actor_record_index: 0,
                cleared_active_target: false,
                cleared_pending_tamed_target: true,
                tamed_child_effect_lookup_calls: vec![
                    ActorDeathTamedChildEffectLookupCall {
                        actor_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                    },
                    ActorDeathTamedChildEffectLookupCall {
                        actor_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                    },
                    ActorDeathTamedChildEffectLookupCall {
                        actor_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                    },
                ],
                tamed_child_effect_removal_calls: vec![
                    ActorDeathTamedChildEffectRemovalCall {
                        actor_record_index: 0,
                        child_effect_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                    },
                    ActorDeathTamedChildEffectRemovalCall {
                        actor_record_index: 0,
                        child_effect_record_index: 1,
                        child_effect_kind: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                    },
                    ActorDeathTamedChildEffectRemovalCall {
                        actor_record_index: 0,
                        child_effect_record_index: 2,
                        child_effect_kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                    },
                ],
                diagnostic_message: None,
            }]
        );
        assert_eq!(actors[0].pending_tamed_target_record_index, None);
        assert_eq!(actors[0].child_effect_head_record_index, Some(3));
        assert_eq!(
            child_effects[0],
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            }
        );
        assert_eq!(
            child_effects[1],
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            }
        );
        assert_eq!(
            child_effects[2],
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            }
        );
        assert_eq!(
            child_effects[3],
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: None,
                effect_kind_word_08: 0x9999,
                ..ActorDeathChildEffectRecord::default()
            }
        );
    }

    #[test]
    fn actor_death_target_cleanup_reports_missing_tamed_follow_effect() {
        let mut actors = vec![ActorDeathTargetCleanupActor {
            pending_tamed_target_record_index: Some(7),
            child_effect_head_record_index: Some(0),
            ..ActorDeathTargetCleanupActor::default()
        }];
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: Some(0),
                effect_kind_word_08: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups =
            cleanup_actor_death_target_references(&mut actors, &mut child_effects, Some(0), 7);

        assert_eq!(
            cleanups[0].diagnostic_message,
            Some(ActorDeathDiagnosticMessage::MissingTamedFollowEffectKm1)
        );
        assert_eq!(
            cleanups[0].tamed_child_effect_lookup_calls,
            vec![
                ActorDeathTamedChildEffectLookupCall {
                    actor_record_index: 0,
                    child_effect_kind: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                },
                ActorDeathTamedChildEffectLookupCall {
                    actor_record_index: 0,
                    child_effect_kind: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                },
                ActorDeathTamedChildEffectLookupCall {
                    actor_record_index: 0,
                    child_effect_kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                },
            ]
        );
        assert_eq!(
            cleanups[0].tamed_child_effect_removal_calls,
            vec![
                ActorDeathTamedChildEffectRemovalCall {
                    actor_record_index: 0,
                    child_effect_record_index: 0,
                    child_effect_kind: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                },
                ActorDeathTamedChildEffectRemovalCall {
                    actor_record_index: 0,
                    child_effect_record_index: 1,
                    child_effect_kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                },
            ]
        );
        assert_eq!(actors[0].child_effect_head_record_index, None);
    }

    #[test]
    fn actor_death_target_cleanup_removes_only_one_targeting_effect() {
        let mut actors = vec![ActorDeathTargetCleanupActor {
            pending_tamed_target_record_index: Some(7),
            child_effect_head_record_index: Some(0),
            ..ActorDeathTargetCleanupActor::default()
        }];
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: Some(0),
                effect_kind_word_08: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups =
            cleanup_actor_death_target_references(&mut actors, &mut child_effects, Some(0), 7);

        assert_eq!(
            cleanups[0].tamed_child_effect_removal_calls,
            vec![ActorDeathTamedChildEffectRemovalCall {
                actor_record_index: 0,
                child_effect_record_index: 0,
                child_effect_kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
            }]
        );
        assert_eq!(actors[0].child_effect_head_record_index, Some(1));
        assert_eq!(child_effects[1].previous_child_effect_record_index, None);
    }

    #[test]
    fn actor_death_target_cleanup_preserves_nonmatching_targets() {
        let mut actors = vec![ActorDeathTargetCleanupActor {
            active_target_record_index: Some(8),
            pending_tamed_target_record_index: Some(9),
            child_effect_head_record_index: Some(0),
            ..ActorDeathTargetCleanupActor::default()
        }];
        let mut child_effects = vec![ActorDeathChildEffectRecord {
            effect_kind_word_08: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
            ..ActorDeathChildEffectRecord::default()
        }];

        let cleanups =
            cleanup_actor_death_target_references(&mut actors, &mut child_effects, Some(0), 7);

        assert!(cleanups.is_empty());
        assert_eq!(actors[0].active_target_record_index, Some(8));
        assert_eq!(actors[0].pending_tamed_target_record_index, Some(9));
        assert_eq!(actors[0].child_effect_head_record_index, Some(0));
        assert_eq!(
            child_effects[0].effect_kind_word_08,
            ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND
        );
    }

    #[test]
    fn actor_death_custom_description_cleanup_removes_defeated_actor_direct_effect() {
        let mut defeated_actor_child_effect_head = Some(0);
        let related_slots = [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT];
        let mut owner_records = Vec::new();
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 6,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: Some(0),
                effect_kind_word_08: 0x7777,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups = cleanup_actor_death_custom_description_effects(
            &mut defeated_actor_child_effect_head,
            &related_slots,
            None,
            &mut owner_records,
            &mut child_effects,
        );

        assert_eq!(
            cleanups,
            vec![ActorDeathCustomDescriptionEffectCleanup {
                owner: ActorDeathCustomDescriptionOwner::DefeatedActor,
                child_effect_record_index: 0,
                text_clear_call: ActorDeathCustomDescriptionTextClearCall {
                    description_table_index: 6,
                    byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
                },
                removal_call: ActorDeathCustomDescriptionRemovalCall {
                    owner: ActorDeathCustomDescriptionOwner::DefeatedActor,
                    child_effect_record_index: 0,
                    child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                    removal_routine:
                        ActorDeathCustomDescriptionRemovalRoutine::DirectActorChildEffect,
                },
            }]
        );
        assert_eq!(defeated_actor_child_effect_head, Some(1));
        assert_eq!(child_effects[0].next_child_effect_record_index, None);
        assert_eq!(child_effects[1].previous_child_effect_record_index, None);
    }

    #[test]
    fn actor_death_custom_description_cleanup_scans_related_then_carried_chains() {
        let mut defeated_actor_child_effect_head = None;
        let mut related_slots = [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT];
        related_slots[2] = Some(0);
        let mut owner_records = vec![
            ActorDeathCustomDescriptionOwnerRecord {
                next_record_index: Some(1),
                owned_child_effect_head_record_index: Some(0),
            },
            ActorDeathCustomDescriptionOwnerRecord {
                owned_child_effect_head_record_index: Some(1),
                ..ActorDeathCustomDescriptionOwnerRecord::default()
            },
            ActorDeathCustomDescriptionOwnerRecord {
                next_record_index: Some(3),
                owned_child_effect_head_record_index: Some(2),
            },
            ActorDeathCustomDescriptionOwnerRecord {
                owned_child_effect_head_record_index: Some(3),
                ..ActorDeathCustomDescriptionOwnerRecord::default()
            },
        ];
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 10,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 11,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 12,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                effect_kind_word_08: 0x7777,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups = cleanup_actor_death_custom_description_effects(
            &mut defeated_actor_child_effect_head,
            &related_slots,
            Some(2),
            &mut owner_records,
            &mut child_effects,
        );

        assert_eq!(
            cleanups,
            vec![
                ActorDeathCustomDescriptionEffectCleanup {
                    owner: ActorDeathCustomDescriptionOwner::RelatedRecord {
                        related_slot_index: 2,
                        record_index: 0,
                    },
                    child_effect_record_index: 0,
                    text_clear_call: ActorDeathCustomDescriptionTextClearCall {
                        description_table_index: 10,
                        byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
                    },
                    removal_call: ActorDeathCustomDescriptionRemovalCall {
                        owner: ActorDeathCustomDescriptionOwner::RelatedRecord {
                            related_slot_index: 2,
                            record_index: 0,
                        },
                        child_effect_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                        removal_routine:
                            ActorDeathCustomDescriptionRemovalRoutine::OwnedRecordChildEffect,
                    },
                },
                ActorDeathCustomDescriptionEffectCleanup {
                    owner: ActorDeathCustomDescriptionOwner::RelatedRecord {
                        related_slot_index: 2,
                        record_index: 1,
                    },
                    child_effect_record_index: 1,
                    text_clear_call: ActorDeathCustomDescriptionTextClearCall {
                        description_table_index: 11,
                        byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
                    },
                    removal_call: ActorDeathCustomDescriptionRemovalCall {
                        owner: ActorDeathCustomDescriptionOwner::RelatedRecord {
                            related_slot_index: 2,
                            record_index: 1,
                        },
                        child_effect_record_index: 1,
                        child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                        removal_routine:
                            ActorDeathCustomDescriptionRemovalRoutine::OwnedRecordChildEffect,
                    },
                },
                ActorDeathCustomDescriptionEffectCleanup {
                    owner: ActorDeathCustomDescriptionOwner::CarriedInventoryRecord {
                        record_index: 2,
                    },
                    child_effect_record_index: 2,
                    text_clear_call: ActorDeathCustomDescriptionTextClearCall {
                        description_table_index: 12,
                        byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
                    },
                    removal_call: ActorDeathCustomDescriptionRemovalCall {
                        owner: ActorDeathCustomDescriptionOwner::CarriedInventoryRecord {
                            record_index: 2,
                        },
                        child_effect_record_index: 2,
                        child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                        removal_routine:
                            ActorDeathCustomDescriptionRemovalRoutine::OwnedRecordChildEffect,
                    },
                },
            ]
        );
        assert_eq!(owner_records[0].owned_child_effect_head_record_index, None);
        assert_eq!(owner_records[1].owned_child_effect_head_record_index, None);
        assert_eq!(owner_records[2].owned_child_effect_head_record_index, None);
        assert_eq!(
            owner_records[3].owned_child_effect_head_record_index,
            Some(3)
        );
    }

    #[test]
    fn actor_death_custom_description_cleanup_removes_only_one_effect_per_owner() {
        let mut defeated_actor_child_effect_head = Some(0);
        let related_slots = [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT];
        let mut owner_records = Vec::new();
        let mut child_effects = vec![
            ActorDeathChildEffectRecord {
                next_child_effect_record_index: Some(1),
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 6,
                ..ActorDeathChildEffectRecord::default()
            },
            ActorDeathChildEffectRecord {
                previous_child_effect_record_index: Some(0),
                effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                effect_word_12: 7,
                ..ActorDeathChildEffectRecord::default()
            },
        ];

        let cleanups = cleanup_actor_death_custom_description_effects(
            &mut defeated_actor_child_effect_head,
            &related_slots,
            None,
            &mut owner_records,
            &mut child_effects,
        );

        assert_eq!(cleanups.len(), 1);
        assert_eq!(
            cleanups[0].text_clear_call,
            ActorDeathCustomDescriptionTextClearCall {
                description_table_index: 6,
                byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
            }
        );
        assert_eq!(defeated_actor_child_effect_head, Some(1));
        assert_eq!(child_effects[1].previous_child_effect_record_index, None);
    }

    #[test]
    fn actor_death_map_empty_object_cleanup_records_noop_tile_service_call() {
        let word2_table = vec![Some(9); 8];

        assert_eq!(
            plan_actor_death_map_empty_object_cleanup(
                death_position(),
                TileCell::default(),
                &word2_table,
            ),
            ActorDeathMapEmptyObjectCleanupCall {
                position: death_position(),
                service_request: None,
            }
        );
    }

    #[test]
    fn actor_death_map_empty_object_cleanup_uses_word2_service_request() {
        let mut word2_table = vec![None; 8];
        word2_table[4] = Some(99);

        assert_eq!(
            plan_actor_death_map_empty_object_cleanup(
                death_position(),
                TileCell {
                    word2: 4,
                    ..TileCell::default()
                },
                &word2_table,
            ),
            ActorDeathMapEmptyObjectCleanupCall {
                position: death_position(),
                service_request: Some(TileWord2ServiceRequest {
                    slot: 4,
                    target: Some(99),
                    calls: [
                        crate::game::trace::TileWord2ServiceCall::LocalRemoval,
                        crate::game::trace::TileWord2ServiceCall::ExternalPositionCleanup,
                        crate::game::trace::TileWord2ServiceCall::ExternalVisualCleanup,
                    ],
                }),
            }
        );
    }

    #[test]
    fn actor_record_removal_cleanup_skips_disabled_actor() {
        let mut actor_child_effect_head = Some(0);
        let related_slots = [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT];
        let mut owner_records = Vec::new();
        let mut child_effects = vec![ActorDeathChildEffectRecord {
            effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
            effect_word_12: 6,
            ..ActorDeathChildEffectRecord::default()
        }];
        let mut actors = vec![ActorDeathTargetCleanupActor {
            active_target_record_index: Some(7),
            ..ActorDeathTargetCleanupActor::default()
        }];
        let word2_table = vec![Some(9); 8];

        let outcome = cleanup_actor_record_removal_references(
            ACTOR_DEATH_DISABLED_FLAG,
            7,
            death_position(),
            &mut actor_child_effect_head,
            &related_slots,
            None,
            &mut owner_records,
            &mut child_effects,
            &mut actors,
            Some(0),
            TileCell {
                word2: 4,
                ..TileCell::default()
            },
            &word2_table,
        );

        assert_eq!(
            outcome,
            ActorRecordRemovalCleanupOutcome {
                skipped_disabled_actor: true,
                custom_description_cleanups: Vec::new(),
                target_reference_cleanups: Vec::new(),
                map_empty_object_cleanup: None,
                dos_return: ACTOR_DEATH_DOS_RETURN,
            }
        );
        assert_eq!(actor_child_effect_head, Some(0));
        assert_eq!(
            child_effects[0].effect_kind_word_08,
            ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND
        );
        assert_eq!(actors[0].active_target_record_index, Some(7));
    }

    #[test]
    fn actor_record_removal_cleanup_composes_description_targets_and_map_cleanup() {
        let mut actor_child_effect_head = Some(0);
        let related_slots = [None; ACTOR_DEATH_RELATED_RECORD_SLOT_COUNT];
        let mut owner_records = Vec::new();
        let mut child_effects = vec![ActorDeathChildEffectRecord {
            effect_kind_word_08: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
            effect_word_12: 6,
            ..ActorDeathChildEffectRecord::default()
        }];
        let mut actors = vec![
            ActorDeathTargetCleanupActor::default(),
            ActorDeathTargetCleanupActor {
                active_target_record_index: Some(7),
                ..ActorDeathTargetCleanupActor::default()
            },
        ];
        let mut word2_table = vec![None; 8];
        word2_table[4] = Some(99);

        let outcome = cleanup_actor_record_removal_references(
            0,
            7,
            death_position(),
            &mut actor_child_effect_head,
            &related_slots,
            None,
            &mut owner_records,
            &mut child_effects,
            &mut actors,
            Some(1),
            TileCell {
                word2: 4,
                ..TileCell::default()
            },
            &word2_table,
        );

        assert_eq!(
            outcome,
            ActorRecordRemovalCleanupOutcome {
                skipped_disabled_actor: false,
                custom_description_cleanups: vec![ActorDeathCustomDescriptionEffectCleanup {
                    owner: ActorDeathCustomDescriptionOwner::DefeatedActor,
                    child_effect_record_index: 0,
                    text_clear_call: ActorDeathCustomDescriptionTextClearCall {
                        description_table_index: 6,
                        byte_count: ACTOR_DEATH_CUSTOM_DESCRIPTION_CLEAR_BYTE_COUNT,
                    },
                    removal_call: ActorDeathCustomDescriptionRemovalCall {
                        owner: ActorDeathCustomDescriptionOwner::DefeatedActor,
                        child_effect_record_index: 0,
                        child_effect_kind: ACTOR_DEATH_CUSTOM_DESCRIPTION_EFFECT_KIND,
                        removal_routine:
                            ActorDeathCustomDescriptionRemovalRoutine::DirectActorChildEffect,
                    },
                }],
                target_reference_cleanups: vec![ActorDeathTargetReferenceCleanup {
                    actor_record_index: 1,
                    cleared_active_target: true,
                    cleared_pending_tamed_target: false,
                    tamed_child_effect_lookup_calls: Vec::new(),
                    tamed_child_effect_removal_calls: Vec::new(),
                    diagnostic_message: None,
                }],
                map_empty_object_cleanup: Some(ActorDeathMapEmptyObjectCleanupCall {
                    position: death_position(),
                    service_request: Some(TileWord2ServiceRequest {
                        slot: 4,
                        target: Some(99),
                        calls: [
                            crate::game::trace::TileWord2ServiceCall::LocalRemoval,
                            crate::game::trace::TileWord2ServiceCall::ExternalPositionCleanup,
                            crate::game::trace::TileWord2ServiceCall::ExternalVisualCleanup,
                        ],
                    }),
                }),
                dos_return: ACTOR_DEATH_DOS_RETURN,
            }
        );
        assert_eq!(actor_child_effect_head, None);
        assert_eq!(actors[1].active_target_record_index, None);
    }

    #[test]
    fn actor_death_special_defeat_clears_player_flag_bit() {
        let mut player_flags = 0xff;

        assert_eq!(
            apply_actor_death_special_defeat_player_flag_clear(
                ACTOR_DEATH_SPECIAL_KIND,
                ACTOR_DEATH_SPECIAL_ARCHETYPE,
                &mut player_flags,
            ),
            ActorDeathSpecialDefeatFlagClear {
                matched_special_defeat: true,
                player_actor_flags_before: 0xff,
                player_actor_flags_after: 0xfb,
                cleared_flag_mask: Some(ACTOR_DEATH_SPECIAL_PLAYER_FLAG_CLEAR_MASK),
            }
        );
        assert_eq!(player_flags, 0xfb);
    }

    #[test]
    fn actor_death_special_defeat_preserves_player_flags_on_nonmatches() {
        for (kind, archetype) in [
            (ACTOR_DEATH_SPECIAL_KIND + 1, ACTOR_DEATH_SPECIAL_ARCHETYPE),
            (ACTOR_DEATH_SPECIAL_KIND, ACTOR_DEATH_SPECIAL_ARCHETYPE - 1),
        ] {
            let mut player_flags = 0xff;
            assert_eq!(
                apply_actor_death_special_defeat_player_flag_clear(
                    kind,
                    archetype,
                    &mut player_flags,
                ),
                ActorDeathSpecialDefeatFlagClear {
                    matched_special_defeat: false,
                    player_actor_flags_before: 0xff,
                    player_actor_flags_after: 0xff,
                    cleared_flag_mask: None,
                }
            );
            assert_eq!(player_flags, 0xff);
        }
    }

    #[test]
    fn death_remains_count_normalizes_above_eight() {
        assert_eq!(normalize_death_remains_count(1), 1);
        assert_eq!(normalize_death_remains_count(8), 8);
        assert_eq!(normalize_death_remains_count(9), 1);
        assert_eq!(normalize_death_remains_count(255), 1);
    }

    #[test]
    fn death_remains_drop_type_rerolls_five_and_six() {
        // roll 1..8 -> type roll-1; types 0..4 and 7 accepted, 5/6 rerolled.
        assert_eq!(death_remains_drop_type(1), Some(0));
        assert_eq!(death_remains_drop_type(5), Some(4));
        assert_eq!(death_remains_drop_type(6), None); // type 5 -> reroll
        assert_eq!(death_remains_drop_type(7), None); // type 6 -> reroll
        assert_eq!(death_remains_drop_type(8), Some(7));
    }
}
