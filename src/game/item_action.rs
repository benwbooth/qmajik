use crate::game::map::find_free_tile_feature_slot;
use crate::game::movement::{
    ActorEffectivePositionPlan, ActorEffectivePositionTargetSelectionReason, ActorMapPosition,
};

/// Actor command/status byte `+30` bit checked before hand-driven item commands.
pub const ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG: u8 = 0x04;
pub const THROW_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG: u8 =
    ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG;
pub const THROW_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const THROW_COMMAND_SUCCESS_DOS_RETURN: i16 = 1;
pub const THROW_ITEM_STACK_COUNT_EFFECT_CODE: u16 = 0x000a;
pub const THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE: u16 = 0x03eb;
pub const THROW_PROJECTILE_VISUAL_EFFECT_CODE: u16 = 0x03ee;
pub const THROW_HAND_TWITCH_ROLL_LIMIT: u16 = 100;
pub const THROW_HAND_TWITCH_SCORE_MULTIPLIER: u16 = 6;
pub const ZAP_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const ZAP_COMMAND_SUCCESS_DOS_RETURN: i16 = 1;
pub const ZAP_IN_HAND_ITEM_PRIMARY_MASK: u16 = 0x8000;
pub const ZAP_BLOCKING_CONFUSION_EFFECT_CODE: u16 = 0x0089;
pub const ZAP_ITEM_CHARGE_EFFECT_CODE: u16 = 0x000c;
pub const ZAP_ITEM_VISUAL_EFFECT_CODE: u16 = 0x03fc;
pub const READ_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const READ_SCROLL_ITEM_PRIMARY_MASK: u16 = 0x1000;
pub const READ_COMMAND_BLIND_FLAG: u8 = 0x80;
pub const READ_COMMAND_FLYING_FLAG: u8 = 0x10;
pub const READ_COMMAND_VISIBILITY_BASELINE: i16 = 100;
pub const READ_SCROLL_STACK_COUNT_EFFECT_CODE: u16 = 0x000a;
pub const READ_SCROLL_VISUAL_EFFECT_CODE: u16 = 0x03f2;
pub const READ_SCROLL_HAND_TWITCH_ROLL_LIMIT: u16 = 100;
pub const READ_SCROLL_HAND_TWITCH_SCORE_MULTIPLIER: u16 = 7;
pub const READ_SCROLL_SUCCESS_DOS_RETURN: i16 = 1;
pub const CARRIED_INVENTORY_DETACH_VISUAL_EFFECT_CODE: u16 = 0x03f0;
pub const CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG: u16 = 0x0001;
pub const CARRIED_INVENTORY_SELECTION_SUPPRESSED_FLAG: u16 = 0x0010;
pub const CARRIED_INVENTORY_DESCRIPTOR_EXTENDED_CHAIN_FLAG: u16 = 0x8000;
pub const CARRIED_INVENTORY_DETACH_MUTATED_DOS_RETURN: i16 = 0;
pub const CARRIED_INVENTORY_DETACH_SKIPPED_DOS_RETURN: i16 = 1;
pub const RIGHT_HAND_ITEM_SELECTION_LABEL: &str = "right hand";
pub const LEFT_HAND_ITEM_SELECTION_LABEL: &str = "left hand";
pub const ITEM_ACTION_NO_HANDS_MESSAGE: &str = "You have no hands!";
pub const ITEM_ACTION_NOTHING_CHOSEN_MESSAGE: &str = "Nothing chosen.";
pub const HAND_AND_PACK_NO_APPLICABLE_OBJECTS_MESSAGE: &str = "No applicable objects";
pub const HAND_AND_PACK_SELECTION_PROMPT: &str = "Which one: ";
pub const IN_HAND_ITEM_SELECTION_PROMPT: &str = "In hand: ";
pub const THROW_COMMAND_ABORTED_MESSAGE: &str = "throw aborted";
pub const THROW_COMMAND_NOTHING_THROWN_MESSAGE: &str = "Nothing thrown.";
pub const THROW_COMMAND_NICE_TOSS_MESSAGE: &str = "nice toss";
pub const THROW_COMMAND_HANDS_TWITCH_MESSAGE: &str = "your hands twitch";
pub const ZAP_COMMAND_CONFUSED_MESSAGE: &str = "too confused to zap!";
pub const ZAP_COMMAND_NO_CHARGE_EFFECT_MESSAGE: &str = "No charges on this puppy!";
pub const ZAP_COMMAND_EMPTY_CHARGE_EFFECT_MESSAGE: &str = "Zero charges left!";
pub const READ_COMMAND_BLIND_MESSAGE: &str = "You are blind!";
pub const READ_COMMAND_TOO_DARK_MESSAGE: &str = "too dark to read scrolls!";
pub const READ_COMMAND_FLYING_MESSAGE: &str = "cannot read while flying!";
pub const READ_COMMAND_NOTHING_READ_MESSAGE: &str = "Nothing read";
pub const READ_SCROLL_READ_PREFIX_MESSAGE: &str = "You read the";
pub const READ_SCROLL_HANDS_TWITCH_MESSAGE: &str = "your hands twitch";
pub const READ_SCROLL_DISINTEGRATES_MESSAGE: &str = "it disintegrates after being read!";
pub const WEAR_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const WEAR_COMMAND_FLYING_FLAG: u8 = 0x10;
/// Hand-and-pack selector masks for wear (`127b:1c43` args `0x4000` / `0x03ff`).
pub const WEAR_ITEM_PRIMARY_MASK: u16 = 0x4000;
pub const WEAR_ITEM_SECONDARY_MASK: u16 = 0x03ff;
pub const WEAR_COMMAND_EMPTY_PACK_MESSAGE: &str = "nothing in your pack!";
pub const WEAR_COMMAND_FLYING_MESSAGE: &str = "cannot wear things while flying!";
pub const TAKE_OFF_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const TAKE_OFF_SELECTION_PROMPT: &str = "Take off what?";
pub const TAKE_OFF_PUT_HANDS_IN_PACK_MESSAGE: &str = "(P)ut things in your hand in the pack";
pub const TAKE_OFF_YOU_TAKE_OFF_PREFIX: &str = "You take off the";
pub const DROP_COMMAND_BLOCKED_DOS_RETURN: i16 = 0;
pub const DROP_COMMAND_NO_HANDS_MESSAGE: &str = "You cannot drop anything, having no hands!";
pub const DROP_COMMAND_MUST_TAKE_OFF_PREFIX: &str = "You must take off the";
pub const DROP_COMMAND_MUST_TAKE_OFF_SUFFIX: &str = " first";
pub const DROP_COMMAND_NOTHING_DROPPED_MESSAGE: &str = "nothing dropped";
pub const DROP_COMMAND_YOU_DROPPED_PREFIX: &str = "you dropped";
pub const DROP_COMMAND_HANDS_TWITCH_MESSAGE: &str = "your hands twitch";

/// Copy actor map bytes `+2b/+2c` into an item/record's position bytes `+0d/+0e`
/// — the gameplay core of position-copy helper `127b:3935` (`160e5` flat).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorItemMapPositionCopy {
    pub item_x: u8,
    pub item_y: u8,
}

pub const fn copy_actor_map_position_to_item(actor_x: u8, actor_y: u8) -> ActorItemMapPositionCopy {
    ActorItemMapPositionCopy {
        item_x: actor_x,
        item_y: actor_y,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DropCommandMessage {
    NoHands,
    MustTakeOffWornItem,
    NothingDropped,
    HandsTwitch,
    YouDropped,
}

impl DropCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::NoHands => Some(DROP_COMMAND_NO_HANDS_MESSAGE),
            Self::MustTakeOffWornItem => Some(DROP_COMMAND_MUST_TAKE_OFF_PREFIX),
            Self::NothingDropped => Some(DROP_COMMAND_NOTHING_DROPPED_MESSAGE),
            Self::HandsTwitch => Some(DROP_COMMAND_HANDS_TWITCH_MESSAGE),
            Self::YouDropped => Some(DROP_COMMAND_YOU_DROPPED_PREFIX),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DropCommandItemSelection {
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DropCommandEntryContext {
    pub equipment_block_present: bool,
    pub item_selection: DropCommandItemSelection,
    /// Selected item occupies a worn (non-hand) loadout slot that must be
    /// removed before drop — original emits `You must take off the … first`.
    pub selected_item_requires_takeoff: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DropCommandEntryDecision {
    NoHands,
    NothingSelected,
    MustTakeOffFirst { item_record: usize },
    ContinueDrop { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DropCommandEntryOutcome {
    pub decision: DropCommandEntryDecision,
    pub message: Option<DropCommandMessage>,
    pub final_dos_return: Option<i16>,
}

/// One loadout slot considered by descriptor menu builder `127b:489a` (`1704a`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LoadoutDescriptorMenuSlot {
    pub item_record: Option<usize>,
    /// Descriptor word `+1d` category mask for [`loadout_item_matches_filter`].
    pub descriptor_category_mask: u16,
    /// Descriptor word `+1f & 0x4000` marks a pin-style secondary append.
    pub pin_secondary_tag: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LoadoutDescriptorMenuAppend {
    pub slot_index: usize,
    pub item_record: usize,
    pub pin_label: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LoadoutDescriptorMenuPlan {
    pub appended: Vec<LoadoutDescriptorMenuAppend>,
}

/// Gameplay core of loadout descriptor menu builder `127b:489a` (`1704a` /
/// `0489a`): walk 16 loadout slots, include each occupied slot whose descriptor
/// category matches [`loadout_item_matches_filter`], and mark pin-tagged
/// secondaries (`+1f & 0x4000`).
pub fn plan_loadout_descriptor_menu(
    loadout_block_present: bool,
    filter_mask: u16,
    slots: &[LoadoutDescriptorMenuSlot; LOADOUT_ITEM_SLOT_COUNT],
) -> LoadoutDescriptorMenuPlan {
    let mut appended = Vec::new();
    if !loadout_block_present {
        return LoadoutDescriptorMenuPlan { appended };
    }
    for (slot_index, slot) in slots.iter().enumerate() {
        let Some(item_record) = slot.item_record else {
            continue;
        };
        if !loadout_item_matches_filter(slot.descriptor_category_mask, filter_mask) {
            continue;
        }
        appended.push(LoadoutDescriptorMenuAppend {
            slot_index,
            item_record,
            pin_label: slot.pin_secondary_tag,
        });
    }
    LoadoutDescriptorMenuPlan { appended }
}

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
    HandsTwitch,
    NiceToss,
}

impl ThrowCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::CurrentActorStatusNotice => None,
            Self::ThrowAborted => Some(THROW_COMMAND_ABORTED_MESSAGE),
            Self::NothingThrown => Some(THROW_COMMAND_NOTHING_THROWN_MESSAGE),
            Self::NoHands => Some(ITEM_ACTION_NO_HANDS_MESSAGE),
            Self::HandsTwitch => Some(THROW_COMMAND_HANDS_TWITCH_MESSAGE),
            Self::NiceToss => Some(THROW_COMMAND_NICE_TOSS_MESSAGE),
        }
    }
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

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowItemStackCountEffect {
    pub effect_record: usize,
    pub remaining_count: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowEquipmentSlot {
    RightHand,
    LeftHand,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ThrowWholeItemPreparationDecision {
    SplitStackBeforeThrow {
        item_record: usize,
        effect_record: usize,
    },
    HeldItemRemovalBlocked {
        item_record: usize,
        slot: ThrowEquipmentSlot,
    },
    ThrowWholeItem {
        item_record: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowHeldItemRemovalVisualCheck {
    pub item_record: usize,
    pub slot: ThrowEquipmentSlot,
    pub visual_effect_code: u16,
    pub blocked: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowHandTwitchCheck {
    pub roll_1_to_100: u16,
    pub success_threshold: u16,
    pub hands_twitch: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowItemPositionUpdate {
    pub item_record: usize,
    pub position: ActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowProjectileVisualEffectPlan {
    pub item_record: usize,
    pub visual_effect_code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowProjectileCallPlan {
    pub actor_record: usize,
    pub item_record: usize,
    pub target_position: ActorMapPosition,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ThrowWholeItemPreparationOutcome {
    pub decision: ThrowWholeItemPreparationDecision,
    pub held_item_removal_visual_check: Option<ThrowHeldItemRemovalVisualCheck>,
    pub hand_twitch_check: Option<ThrowHandTwitchCheck>,
    pub hand_twitch_carried_item_detach_request: Option<usize>,
    pub cleared_equipment_slots: Vec<ThrowEquipmentSlot>,
    pub item_position_update: Option<ThrowItemPositionUpdate>,
    pub messages: Vec<ThrowCommandMessage>,
    pub projectile_visual_effect: Option<ThrowProjectileVisualEffectPlan>,
    pub projectile_call: Option<ThrowProjectileCallPlan>,
    pub applied_turn_delay: Option<i16>,
    pub accumulated_turn_delay: Option<u16>,
    pub final_dos_return: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowWholeItemPreparationContext {
    pub actor_record: usize,
    pub item_record: usize,
    pub right_hand_item_record: Option<usize>,
    pub left_hand_item_record: Option<usize>,
    pub actor_map_position: ActorMapPosition,
    pub target_map_position: ActorMapPosition,
    pub stack_count_effect: Option<ThrowItemStackCountEffect>,
    pub held_item_removal_blocked: bool,
    pub actor_combat_power_score: i16,
    pub hand_twitch_roll_1_to_100: u16,
    pub actor_turn_delay_before: u16,
    pub movement_turn_delay_cost: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ScaledObjectPlacementPlan {
    /// The object record placed (`rec2`, the routine's second argument).
    pub object_record: usize,
    /// `object_quantity / descriptor_divisor + 1` (signed 16-bit divide + inc).
    pub scaled_value: i16,
    /// Reference position (`rec1` bytes `+0x0d/+0x0e`) passed to the placement.
    pub position: ActorMapPosition,
}

/// Translation of the scaled object placement `2145e`. It divides the object
/// quantity word `+0x12` by the object descriptor's divisor byte (descriptor
/// table `4ca5`, entry `(rec2.+0x08 & 0x7fff) * 0x21`, field `+0x03`), adds `1`,
/// and plans a placement call (`0x20cee`) for the object at the reference
/// record's position bytes `+0x0d/+0x0e`. The placement service `0x20cee` is a
/// boundary named by the returned plan; the DOS routine returns `0`. A zero
/// divisor (which the DOS `idiv` would trap on but game data never supplies) is
/// treated as a quotient of `0`.
pub fn plan_scaled_object_placement(
    reference_position: ActorMapPosition,
    object_record: usize,
    object_quantity: i16,
    descriptor_divisor: i16,
) -> ScaledObjectPlacementPlan {
    let quotient = object_quantity.checked_div(descriptor_divisor).unwrap_or(0);
    ScaledObjectPlacementPlan {
        object_record,
        scaled_value: quotient.wrapping_add(1),
        position: reference_position,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StackableItemRecord {
    pub next_item_record: Option<usize>,
    pub previous_item_record: Option<usize>,
    pub child_effect_head_record: Option<usize>,
    pub item_kind: u16,
    pub item_condition: u8,
    pub item_state: u8,
    pub quantity: u8,
    pub map_position: ActorMapPosition,
    /// Descriptor coordinate: index `j` within the stride-33 sub-table (`+0x0f`).
    /// Together `(descriptor_group_index, descriptor_subcategory_index,
    /// descriptor_item_index)` address one row of the item/creature descriptor
    /// table via `T1[group] -> +subcategory*0x0b -> *(+5) -> +item*0x21`
    /// (confirmed in `0ee97` and `tools/dump_descriptor_table.py`).
    pub descriptor_item_index: u8,
    pub inventory_flags: u16,
    /// Descriptor coordinate: stride-11 sub-category index `k` (`+0x12`).
    pub descriptor_subcategory_index: u8,
    /// Descriptor coordinate: top-level item-group index `i` into `40ae:4187`
    /// (`+0x13`).
    pub descriptor_group_index: u8,
}

/// A child-effect record hung off an item/actor. Beyond active spell/status
/// effects, this list also stores the item INSTANCE PROPERTIES the descriptor
/// template does not carry: the item name builder `0d5f5` finds the material
/// effect by `effect_kind` and reads its `effect_magnitude` to pick the material
/// adjective (iron/wooden/tin/steel), and enchantment/condition work the same way.
/// So `effect_kind` selects a property channel and `effect_magnitude` is that
/// property's value.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StackableItemChildEffectRecord {
    pub next_child_effect_record: Option<usize>,
    pub previous_child_effect_record: Option<usize>,
    /// Property/effect channel selector (`+0x08`); searched via
    /// [`find_child_effect_by_kind`] to fetch a specific property or active effect.
    pub effect_kind: u16,
    pub callback_selector: u16,
    pub effect_flags: u16,
    pub effect_code: u16,
    pub effect_parameter: u16,
    pub effect_magnitude: u16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct StackableItemCloneOutcome {
    pub source_item_record: usize,
    pub cloned_item_record: usize,
    pub cloned_child_effect_records: Vec<usize>,
    pub stopped_at_invalid_child_link: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowSplitStackContext {
    pub actor_record: usize,
    pub source_item_record: usize,
    pub source_stack_count_effect_record: usize,
    pub actor_map_position: ActorMapPosition,
    pub target_map_position: ActorMapPosition,
    pub actor_turn_delay_before: u16,
    pub movement_turn_delay_cost: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ThrowClonedStackCountEffectRemoval {
    pub cloned_effect_record: usize,
    pub was_cloned_child_head: bool,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ThrowSplitStackOutcome {
    pub source_stack_remaining_count_after: u16,
    pub cloned_item_record: usize,
    pub cloned_stack_count_effect_removal: Option<ThrowClonedStackCountEffectRemoval>,
    pub item_position_update: ThrowItemPositionUpdate,
    pub messages: Vec<ThrowCommandMessage>,
    pub projectile_visual_effect: ThrowProjectileVisualEffectPlan,
    pub projectile_call: ThrowProjectileCallPlan,
    pub applied_turn_delay: i16,
    pub accumulated_turn_delay: u16,
    pub final_dos_return: i16,
}

/// Number of equipment/loadout slots scanned by the loadout item selector at
/// `127b:25e3`; the DOS loop runs `si` from `0` through `0x0f`.
pub const LOADOUT_ITEM_SLOT_COUNT: usize = 16;

/// Actor status flag `+0x30 & 0x10` that blocks the hand-item command `2b397`.
pub const HAND_ITEM_COMMAND_STATUS_FLAG: u8 = 0x10;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HandItemCommandEntryDecision {
    /// Actor has no loadout block (`+0x1c/+0x1e` null): emit the no-hands message
    /// (`0xa0a`) and stop.
    NoHands,
    /// Actor status flag `+0x30 & 0x10` set: emit the status message (`0xa2f`) and
    /// stop.
    BlockedByStatus,
    /// Clear the shared selection menu (`127b:0076`) and proceed to item
    /// selection.
    Continue,
}

/// Translation of the entry gates of the hand-item command `2b397`. It blocks with
/// the no-hands message when the actor lacks a loadout block, blocks with the
/// status message when the actor status flag `+0x30 & 0x10` is set, and otherwise
/// proceeds (clearing the shared menu) to item selection.
pub fn plan_hand_item_command_entry(
    loadout_block_present: bool,
    actor_status_flags: u8,
) -> HandItemCommandEntryDecision {
    if !loadout_block_present {
        return HandItemCommandEntryDecision::NoHands;
    }
    if actor_status_flags & HAND_ITEM_COMMAND_STATUS_FLAG != 0 {
        return HandItemCommandEntryDecision::BlockedByStatus;
    }
    HandItemCommandEntryDecision::Continue
}

/// Size of the stride-33 item/creature descriptor record (`rec3` in the
/// `40ae:4187` access path).
pub const DESCRIPTOR_RECORD_SIZE: usize = 0x21;

/// Named descriptor group indices — the `descriptor_group_index` (`+0x13`)
/// coordinate into the 10-entry `40ae:4187` table. Decoded from the actual item
/// names (`tools/dump_descriptor_table.py`). The A/B pairs and the terrain groups
/// share stride-33 sub-tables via pointer aliasing (the same sub-table is reached
/// from several groups), so they are parallel category views, not copied data.
pub mod descriptor_groups {
    /// Terrain/features (floor, wall, door, stairs) + junk (corpse, fungus) + gems.
    pub const TERRAIN_AND_JUNK_A: u8 = 0;
    /// Jewelry (rings, bracelets, necklaces, amulets, brooches).
    pub const JEWELRY_A: u8 = 1;
    /// Weapons (sword, dagger, axe, halberd, glaive, hammer).
    pub const WEAPONS_A: u8 = 2;
    /// Armor (gloves, cap, shield, leather, cape).
    pub const ARMOR_A: u8 = 3;
    pub const JEWELRY_B: u8 = 4;
    pub const WEAPONS_B: u8 = 5;
    pub const ARMOR_B: u8 = 6;
    /// Special items: gems (subcat 1, 11 types ending in "GOD'S JEWEL"), coins,
    /// touchstone, traps.
    pub const SPECIAL: u8 = 7;
    pub const TRAPS: u8 = 8;
    /// Terrain/features + junk + gems (alias view of group 0).
    pub const TERRAIN_AND_JUNK_B: u8 = 9;
}

/// Number of gem pickups the win check `0ee97` counts before declaring victory
/// ("you are a winner!!!"). The gem sub-table (`40ae:4150`, reachable from groups
/// 0/7/9) holds 11 gem TYPES; the win counts gem items collected.
pub const WIN_CONDITION_GEM_COUNT: u16 = 13;

/// Named byte offsets within the descriptor record. Field inventory and sizes
/// are code-determined (239 `mul 0x21` accessor sites); the semantics below are
/// Ph5 DATA-CONFIRMED across 1087 live records (see `tools/dump_descriptor_table.py`
/// and docs/decompilation-map.md) — the `+0x00` pointer dereferences to real item
/// names ("corpse", "blue fungus", ...), confirming this is the item/creature table.
pub mod descriptor_offsets {
    /// Far pointer (`40ae:*`) to the item/creature NAME string (`.`-separated name
    /// list). CONFIRMED: dereferences to real game item names.
    pub const NAME_POINTER: usize = 0x00;
    /// Item type/class enum (0..200, ~16 distinct values).
    pub const ITEM_TYPE: usize = 0x04;
    /// Base-template stat bytes (0..10). Per-INSTANCE properties (material,
    /// enchant, condition) live in the item's child-effect list, not here (see
    /// [`StackableItemChildEffectRecord`]); these are the shared template values.
    pub const BASE_STAT_06: usize = 0x06;
    pub const BASE_STAT_08: usize = 0x08;
    pub const BASE_STAT_0A: usize = 0x0a;
    pub const BASE_STAT_0C: usize = 0x0c;
    /// Percentage-like value (0..100).
    pub const PERCENT_0E: usize = 0x0e;
    /// Value/cost (0..250).
    pub const VALUE_10: usize = 0x10;
    /// Level/index (0..19).
    pub const LEVEL_11: usize = 0x11;
    /// Quantity/scale (1..250).
    pub const QUANTITY_SCALE: usize = 0x12;
    /// Value (0..250).
    pub const VALUE_13: usize = 0x13;
    /// Percentage-like value (0..100).
    pub const PERCENT_14: usize = 0x14;
    /// Byte read by `24959` as an effect kind (context-dependent: the low byte of
    /// an optional `+0x15..+0x18` far pointer when `+0x17 != 0`, else a data byte).
    pub const FIELD_15: usize = 0x15;
    /// Optional far pointer to a sub-record/table (null or `40ae:*`).
    pub const SUB_POINTER_15: usize = 0x15;
    pub const SUB_POINTER_19: usize = 0x19;
    /// Category BITMASK word (values are powers of two; `& 0x3ff` iterated in
    /// `26b5`; group-0 junk items read `0x4000` → no low-10 bits → not equippable).
    pub const CATEGORY_MASK: usize = 0x1d;
    /// Small enum (0..5).
    pub const ENUM_1F: usize = 0x1f;
    /// Bitmask byte (powers of two).
    pub const FLAGS_20: usize = 0x20;
}

/// Read the descriptor category mask word (`+0x1d`) from a raw stride-33 record.
/// Panics if the slice is shorter than the record size.
pub fn descriptor_category_mask(record: &[u8]) -> u16 {
    u16::from_le_bytes([
        record[descriptor_offsets::CATEGORY_MASK],
        record[descriptor_offsets::CATEGORY_MASK + 1],
    ])
}

/// Mask applied to the descriptor category word `+0x1d` before iterating its bits
/// in `26b5` (10 low bits).
pub const DESCRIPTOR_CATEGORY_MASK: u16 = 0x03ff;

/// Loadout slot offset each descriptor category bit `0..=9` maps to, decoded from
/// the `26b5` / `14e65` slot table at `4a14:003a` (records `{+0x3a slot_offset,
/// +0x3c chain}`, stride 4). The bit→slot mapping is code-determined.
pub const LOADOUT_CATEGORY_SLOT_OFFSETS: [u16; 10] = [0x0a, 0x0e, 0x0f, 4, 5, 6, 7, 8, 2, 3];

/// Follow-on table indices from the same `4a14:003a` records' `+0x3c` chain
/// words (indices `0..=0xd`). Non-zero for bits 0 (`0xa`) and 7 (`0xd`); used by
/// `14e65` when the primary slot is already occupied.
pub const LOADOUT_SLOT_TABLE_CHAINS: [u16; 14] =
    [0x0a, 0, 0, 0, 0, 0, 0, 0x0d, 0, 0, 0x0b, 0x0c, 0, 0];

/// Extended slot-offset table covering the chain targets used by `14e65`
/// (indices `0..=0xd`).
pub const LOADOUT_SLOT_TABLE_OFFSETS: [u16; 14] =
    [0x0a, 0x0e, 0x0f, 4, 5, 6, 7, 8, 2, 3, 0x0b, 0x0c, 0x0d, 9];

/// Resolve a descriptor category bit (`0..=9`) to its loadout slot offset via the
/// decoded `26b5` slot table. Returns `None` for a bit index outside `0..=9`.
pub fn loadout_category_slot_offset(category_bit: u16) -> Option<u16> {
    LOADOUT_CATEGORY_SLOT_OFFSETS
        .get(category_bit as usize)
        .copied()
}

/// Outcome of the empty loadout-slot search `14e65` / `0x14e65`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EmptyLoadoutSlotSearch {
    /// No matching empty slot among the descriptor's category bits.
    NoneFound,
    /// Primary slot occupied and its chain field is zero (`0xffff` DOS return).
    OccupiedWithoutChain,
    /// First empty slot offset from the `4a14:003a` table.
    EmptySlot { slot_offset: u16 },
}

/// Translation of the empty loadout-slot finder `14e65`.
///
/// Walks descriptor category bits `0..=9` (mask `& 0x3ff`). For each set bit it
/// inspects the actor loadout entry at `table[bit].slot_offset`; an empty entry
/// returns that offset. An occupied entry with a zero chain returns
/// [`EmptyLoadoutSlotSearch::OccupiedWithoutChain`]; a non-zero chain retries
/// against `table[chain]` under the same bit. `loadout_slot_occupied(slot_offset)`
/// reports whether the actor's loadout block already holds that slot.
pub fn plan_empty_loadout_slot_for_descriptor_categories<F>(
    descriptor_category_word: u16,
    mut loadout_slot_occupied: F,
) -> EmptyLoadoutSlotSearch
where
    F: FnMut(u16) -> bool,
{
    let mask = descriptor_category_word & DESCRIPTOR_CATEGORY_MASK;
    let mut bit = 1u16;
    let mut index: u16 = 0;
    while index < 10 {
        if mask & bit != 0 {
            let mut cursor = index;
            loop {
                let Some(&slot_offset) = LOADOUT_SLOT_TABLE_OFFSETS.get(cursor as usize) else {
                    break;
                };
                if !loadout_slot_occupied(slot_offset) {
                    return EmptyLoadoutSlotSearch::EmptySlot { slot_offset };
                }
                let chain = LOADOUT_SLOT_TABLE_CHAINS
                    .get(cursor as usize)
                    .copied()
                    .unwrap_or(0);
                if chain == 0 {
                    return EmptyLoadoutSlotSearch::OccupiedWithoutChain;
                }
                cursor = chain;
            }
        }
        bit <<= 1;
        index += 1;
    }
    EmptyLoadoutSlotSearch::NoneFound
}

/// Translation of the descriptor-category bit iteration in `26b5`. It masks the
/// descriptor category word (`+0x1d`) to its low 10 bits and yields the set bit
/// indices (`0..=9`) in order — each of which `26b5` then resolves against a
/// loadout slot. The bit *meanings* are descriptor data pending Ph5 validation;
/// this iteration is code-determined.
pub fn descriptor_category_set_bits(descriptor_category_word: u16) -> Vec<u16> {
    let mask = descriptor_category_word & DESCRIPTOR_CATEGORY_MASK;
    (0..10).filter(|&bit| mask & (1u16 << bit) != 0).collect()
}

/// Translation of the menu-inclusion test in the loadout descriptor menu builder
/// `0489a`. An item is included in the menu when the caller's `filter_mask` is `0`
/// (no filtering) or the item's descriptor category mask (descriptor record word
/// `+0x1d`, reached via the `40ae:4187` table `-> +0x12*0x0b -> *(+5) -> +0x0f*0x21`
/// path) shares a bit with the filter. The mask bit *semantics* are descriptor
/// data pending Ph5 validation, but this match logic is code-determined and does
/// not depend on them.
pub fn loadout_item_matches_filter(descriptor_category_mask: u16, filter_mask: u16) -> bool {
    filter_mask == 0 || (descriptor_category_mask & filter_mask) != 0
}

/// DOS sentinel word returned by `127b:25e3` for every non-selection outcome
/// (no loadout block, empty menu, or selected pointer absent from the slots).
pub const LOADOUT_ITEM_SELECTION_SENTINEL: u16 = 0xffff;

/// Item inventory-flag bit `+0x10 & 0x04` cleared across an actor's owned items
/// by the routine at flat `28cc4` via the mask `0xfffb`.
pub const ITEM_INVENTORY_MARK_FLAG: u16 = 0x0004;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LoadoutItemSelectionSlot {
    /// `DS:0x1a` per-slot enable word `!= 0` (slot participates in selection).
    pub selectable: bool,
    /// Loadout block entry `+si*4`; `None` when the slot is empty (null pointer).
    pub item_record: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LoadoutItemMenuSelection {
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LoadoutItemSelectionContext {
    pub loadout_block_present: bool,
    pub slots: [LoadoutItemSelectionSlot; LOADOUT_ITEM_SLOT_COUNT],
    /// Result of the shared selection-menu prompt (`127b:0453`); only consulted
    /// when at least one slot option was appended.
    pub menu_selection: LoadoutItemMenuSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LoadoutItemSelectionDecision {
    NoLoadoutBlock,
    NoSelectableItems,
    SelectionCancelled,
    SelectionNotInSlots,
    Selected { slot_index: usize },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct LoadoutItemSelectionOutcome {
    pub decision: LoadoutItemSelectionDecision,
    /// Slot indices appended as menu options after the shared-menu clear; empty
    /// on the no-loadout path (where the menu is not touched).
    pub appended_slot_options: Vec<usize>,
    /// DOS return value: the selected slot index, or the `0xffff` sentinel.
    pub dos_return: u16,
}

/// Child-effect `effect_code` (`+0x0e`) that marks a continuation sub-item for
/// inclusion in the continuation-effect menu `172e9`.
pub const CONTINUATION_MENU_EFFECT_CODE: u16 = 0x0464;

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ActorItemRemovalOutcome {
    /// Item is in neither hand: detach it from the carried inventory
    /// (`127b:3327` / `detach_carried_inventory_item`). DOS returns `0`.
    CarriedInventoryDetach,
    /// Item is in a hand slot but its removal visual (`0x03eb`) reported blocked:
    /// charge the movement turn-delay cost into `+0x24` and return `1`.
    HandRemovalBlocked {
        blocked_slot: ThrowEquipmentSlot,
        turn_delay_cost: i16,
        accumulated_turn_delay: u16,
    },
    /// Item was cleared from the hand slot(s) it occupied; DOS returns `0`.
    HandSlotsCleared { cleared: Vec<ThrowEquipmentSlot> },
}

/// Translation of the actor item-removal helper `2b842`. It checks the actor
/// loadout hand slots (`+0x1c`: right `+0x00/+0x02`, left `+0x04/+0x06`). If the
/// item is in neither hand it plans a carried-inventory detach (`127b:3327`).
/// Otherwise, for each occupied hand slot in right-then-left order, it applies the
/// held-removal visual (`0x03eb`, `41d:3223`): if that reports blocked it charges
/// the movement turn-delay cost (`2bd6:2237`) into `+0x24` and stops (DOS returns
/// `1`); otherwise it clears the slot. The removal-visual blocked results and the
/// turn-delay cost are supplied by the caller (boundaries).
pub fn plan_actor_item_removal(
    item_in_right_hand: bool,
    item_in_left_hand: bool,
    right_removal_blocked: bool,
    left_removal_blocked: bool,
    turn_delay_before: u16,
    turn_delay_cost: i16,
) -> ActorItemRemovalOutcome {
    if !item_in_right_hand && !item_in_left_hand {
        return ActorItemRemovalOutcome::CarriedInventoryDetach;
    }

    let mut cleared = Vec::new();

    if item_in_right_hand {
        if right_removal_blocked {
            return ActorItemRemovalOutcome::HandRemovalBlocked {
                blocked_slot: ThrowEquipmentSlot::RightHand,
                turn_delay_cost,
                accumulated_turn_delay: turn_delay_before.wrapping_add(turn_delay_cost as u16),
            };
        }
        cleared.push(ThrowEquipmentSlot::RightHand);
    }

    if item_in_left_hand {
        if left_removal_blocked {
            return ActorItemRemovalOutcome::HandRemovalBlocked {
                blocked_slot: ThrowEquipmentSlot::LeftHand,
                turn_delay_cost,
                accumulated_turn_delay: turn_delay_before.wrapping_add(turn_delay_cost as u16),
            };
        }
        cleared.push(ThrowEquipmentSlot::LeftHand);
    }

    ActorItemRemovalOutcome::HandSlotsCleared { cleared }
}

/// Linked-entity flag `+0x2d & 0x80`: the entity is hidden and is not placed by
/// the linked-entity placement `2bbf6`.
pub const LINKED_ENTITY_HIDDEN_FLAG: u16 = 0x0080;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TransientEffectApplicationDecision {
    /// Target flag `+0x2d & 0x80` set: the DOS routine returns `1` and does
    /// nothing.
    HiddenNoOp,
    /// Create a transient effect record (kind, param from target `+0x28`), apply
    /// it to the target (`0xfc35`), then free it (`337f:0767`).
    Apply {
        effect_kind: u16,
        effect_param: u16,
        target_record: usize,
    },
}

/// Translation of the transient-effect application `3056e`. If the target flag
/// byte `+0x2d` has the hidden bit `0x80` set it no-ops (DOS returns `1`).
/// Otherwise it allocates a transient effect record (`21b3:00f9` /
/// `allocate_child_effect_record`) of the given kind with parameter from the
/// target's byte `+0x28`, applies it to the target via `0xfc35`, then frees it
/// (`337f:0767`). The apply and free calls are boundaries named by the plan.
pub fn plan_transient_effect_application(
    target_flags: u16,
    target_param: u16,
    target_record: usize,
    effect_kind: u16,
) -> TransientEffectApplicationDecision {
    if target_flags & LINKED_ENTITY_HIDDEN_FLAG != 0 {
        return TransientEffectApplicationDecision::HiddenNoOp;
    }

    TransientEffectApplicationDecision::Apply {
        effect_kind,
        effect_param: target_param,
        target_record,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct LinkedEntityPlacementPlan {
    pub entity_record: usize,
    /// Entity map position bytes `+0x2b/+0x2c`.
    pub position: ActorMapPosition,
    /// Entity byte `+0x2e` passed to the placement call.
    pub extra_byte: u8,
}

/// Translation of the linked-entity placement `2bbf6`. It reads the actor's
/// linked entity `+0x10`; if that pointer is null, or the entity's flag byte
/// `+0x2d` has the hidden bit `0x80` set, it does nothing. Otherwise it plans a
/// placement call (`0x21b3:0229`, a boundary) for the entity at its position
/// bytes `+0x2b/+0x2c` with byte `+0x2e`. The DOS routine returns `0`.
pub fn plan_linked_entity_placement(
    linked_entity: Option<usize>,
    entity_flags: u16,
    entity_position: ActorMapPosition,
    entity_extra: u8,
) -> Option<LinkedEntityPlacementPlan> {
    let entity_record = linked_entity?;
    if entity_flags & LINKED_ENTITY_HIDDEN_FLAG != 0 {
        return None;
    }

    Some(LinkedEntityPlacementPlan {
        entity_record,
        position: entity_position,
        extra_byte: entity_extra,
    })
}

/// Effect kind (`+0x08`) whose entries the callback-dispatch processor `34fc9`
/// walks and dispatches through the callback table (`4ca5:16d1`).
pub const EFFECT_CALLBACK_DISPATCH_KIND: u16 = 0x0408;

/// Effect codes summed by the combined-effect probability check `21b3b`.
pub const COMBINED_EFFECT_CODE_A: u16 = 0x0412;
pub const COMBINED_EFFECT_CODE_B: u16 = 0x040e;

/// Divisor applied to the scaled drain amount in the periodic-drain effect
/// `2e355` (`idiv 0x3e8`).
pub const PERIODIC_DRAIN_DIVISOR: i16 = 1000;

/// Child-effect `effect_kind` for the weapon/material quality channel. The name
/// builder `0d5f5` searches the item effect list for this kind and maps the found
/// effect's `effect_magnitude` to the material adjective (iron/wooden/tin/steel);
/// combat reads the same channel as the weapon marker (see combat.rs
/// `CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE`).
pub const EFFECT_KIND_ITEM_MATERIAL: u16 = 0x0004;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct PeriodicDrainOutcome {
    /// `(actor_stat * effect_magnitude)` truncated to 16 bits, signed-divided by
    /// `1000`.
    pub damage: i16,
    /// Resource pool `+0x10` after subtracting the damage (wrapping).
    pub pool_after: i16,
    /// True when the pool dropped below `0` (triggers depletion `0f48:1a4b`).
    pub depleted: bool,
}

/// Translation of the periodic-drain effect `2e355`. It scales the actor stat
/// byte `+0x2a` by the found effect's magnitude `+0x12` (the kind-`0x0b` effect),
/// truncates the product to 16 bits, signed-divides by `1000`, and subtracts that
/// from the actor resource pool at `+0x14` field `+0x10` (wrapping). When the pool
/// goes negative the DOS routine invokes the depletion handler (`0f48:1a4b`,
/// boundary) and, for the current player, a UI update — both boundaries. The
/// visual effect `0x0405` is also emitted upstream.
pub fn plan_periodic_drain(
    actor_stat: u16,
    effect_magnitude: u16,
    pool_before: i16,
) -> PeriodicDrainOutcome {
    let product = actor_stat.wrapping_mul(effect_magnitude) as i16;
    let damage = product.wrapping_div(PERIODIC_DRAIN_DIVISOR);
    let pool_after = pool_before.wrapping_sub(damage);

    PeriodicDrainOutcome {
        damage,
        pool_after,
        depleted: pool_after < 0,
    }
}

/// Sum of the magnitude words `+0x12` of every effect in a child-effect list
/// whose `effect_code` (`+0x0e`) matches `effect_code`. Mirrors the DOS
/// nested-search-then-add loop (`41d:2693` from each cursor, advancing past each
/// match) used by `21b3b`, which sums each matching effect once.
pub fn sum_effect_magnitudes_by_code(
    child_effect_records: &[StackableItemChildEffectRecord],
    head: Option<usize>,
    effect_code: u16,
) -> i16 {
    let mut sum: i16 = 0;
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(effect) = child_effect_records.get(index) else {
            break;
        };
        if effect.effect_code == effect_code {
            sum = sum.wrapping_add(effect.effect_magnitude as i16);
        }
        cursor = effect.next_child_effect_record;
    }
    sum
}

/// Find the first child effect whose `effect_kind` (`+0x08`) matches `effect_kind`
/// (`41d:2648` / `find_first_by_primary_word` over the child-effect list). Returns
/// the record index, or `None` when the list has no such effect.
pub fn find_child_effect_by_kind(
    child_effect_records: &[StackableItemChildEffectRecord],
    head: Option<usize>,
    effect_kind: u16,
) -> Option<usize> {
    let mut cursor = head;
    while let Some(index) = cursor {
        let effect = child_effect_records.get(index)?;
        if effect.effect_kind == effect_kind {
            return Some(index);
        }
        cursor = effect.next_child_effect_record;
    }
    None
}

/// Translation of the descriptor-gated effect lookup `24959`, now against the
/// decoded descriptor field map: it reads the item descriptor's `FIELD_15`
/// (`+0x15`) as an effect kind and finds the item's child effect of that kind.
/// The descriptor field offset is code-determined; only the kind *value* comes
/// from the (Ph5-gated) descriptor data.
pub fn find_effect_by_descriptor_field_15(
    child_effect_records: &[StackableItemChildEffectRecord],
    effect_list_head: Option<usize>,
    descriptor_record: &[u8],
) -> Option<usize> {
    let target_kind = descriptor_record[descriptor_offsets::FIELD_15] as u16;
    find_child_effect_by_kind(child_effect_records, effect_list_head, target_kind)
}

/// Kind searched by effect-search command `18526` (`41d:2648` over item `+14/+16`).
pub const KIND_53_EFFECT_SEARCH_KIND: u16 = 0x53;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Kind53EffectSearchDecision {
    /// No kind-`0x53` child on the selected item — emit the missing-effect notice
    /// and stop (DOS returns without the follow-on `041d:2ce5` body).
    MissingEffect,
    /// Kind-`0x53` effect found — continue into the command body with that record.
    Continue { effect_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Kind53EffectSearchPlan {
    pub decision: Kind53EffectSearchDecision,
}

/// Entry of kind-`0x53` effect-search command `18526`: after mode set
/// `3625:1249(0)`, search the argument item's child-effect list for kind
/// [`KIND_53_EFFECT_SEARCH_KIND`].
pub fn plan_kind_53_effect_search_command(
    child_effect_records: &[StackableItemChildEffectRecord],
    effect_list_head: Option<usize>,
) -> Kind53EffectSearchPlan {
    match find_child_effect_by_kind(
        child_effect_records,
        effect_list_head,
        KIND_53_EFFECT_SEARCH_KIND,
    ) {
        None => Kind53EffectSearchPlan {
            decision: Kind53EffectSearchDecision::MissingEffect,
        },
        Some(effect_record) => Kind53EffectSearchPlan {
            decision: Kind53EffectSearchDecision::Continue { effect_record },
        },
    }
}

/// Sum of the magnitude words `+0x12` of every effect in a child-effect list
/// whose `effect_kind` (`+0x08`) matches `effect_kind` — the by-kind sibling of
/// [`sum_effect_magnitudes_by_code`] (`41d:2648` / `find_first_by_primary_word`).
pub fn sum_effect_magnitudes_by_kind(
    child_effect_records: &[StackableItemChildEffectRecord],
    head: Option<usize>,
    effect_kind: u16,
) -> i16 {
    let mut sum: i16 = 0;
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(effect) = child_effect_records.get(index) else {
            break;
        };
        if effect.effect_kind == effect_kind {
            sum = sum.wrapping_add(effect.effect_magnitude as i16);
        }
        cursor = effect.next_child_effect_record;
    }
    sum
}

/// Translation of the effect-magnitude aggregator `2d25c`. It totals the
/// magnitudes of every effect of kind `effect_kind` across the actor's own
/// effect list (`+0x08`) plus each loadout item's child-effect list (the loadout
/// items chained from `+0x1c` via `+0x00/+0x02`, each item's effects at
/// `+0x14/+0x16`). Returns the summed magnitude — e.g. a total bonus/resistance
/// from innate effects and all equipped items. An invalid item link ends the
/// loadout walk.
pub fn total_effect_magnitude_of_kind(
    child_effect_records: &[StackableItemChildEffectRecord],
    item_records: &[StackableItemRecord],
    actor_effect_head: Option<usize>,
    loadout_item_head: Option<usize>,
    effect_kind: u16,
) -> i16 {
    let mut total =
        sum_effect_magnitudes_by_kind(child_effect_records, actor_effect_head, effect_kind);

    let mut item = loadout_item_head;
    while let Some(index) = item {
        let Some(record) = item_records.get(index) else {
            break;
        };
        total = total.wrapping_add(sum_effect_magnitudes_by_kind(
            child_effect_records,
            record.child_effect_head_record,
            effect_kind,
        ));
        item = record.next_item_record;
    }

    total
}

/// Translation of the combined-effect probability check `21b3b`. It sums the
/// magnitudes of every `0x412` and every `0x40e` effect in the record's
/// child-effect list `+0x08`, adds the base effect score (`2bd6:2296` with code
/// `0x41b`, supplied here), and returns `true` (DOS `1`) when the `1..=100` roll
/// (`07a53`) is strictly less than that threshold, else `false`.
pub fn plan_combined_effect_probability(
    child_effect_records: &[StackableItemChildEffectRecord],
    effect_list_head: Option<usize>,
    base_effect_score: i16,
    roll_1_to_100: i16,
) -> bool {
    let magnitude_sum = sum_effect_magnitudes_by_code(
        child_effect_records,
        effect_list_head,
        COMBINED_EFFECT_CODE_A,
    )
    .wrapping_add(sum_effect_magnitudes_by_code(
        child_effect_records,
        effect_list_head,
        COMBINED_EFFECT_CODE_B,
    ));
    let threshold = base_effect_score.wrapping_add(magnitude_sum);
    roll_1_to_100 < threshold
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EffectCallbackDispatch {
    pub effect_record: usize,
    /// Callback selector `+0x0a`; the DOS routine indexes the callback table at
    /// `selector * 4` (far pointers at `4ca5:16d1`).
    pub callback_selector: u16,
}

/// Translation of the dispatch-identification core of the callback processor
/// `34fc9`. It walks a child-effect list, repeatedly finding the next effect of
/// kind `0x408` (`0x6818` / `find_first_by_primary_word` on `effect_kind`) from
/// the cursor, and for each such effect with a non-zero callback selector `+0x0a`
/// records a dispatch, in order. The DOS routine then invokes each callback
/// through the table `4ca5:16d1` and accumulates the results — those callback
/// handlers are the pending boundary (as noted for the effect-score service
/// `2bd6:2296`); this returns the ordered dispatch list.
pub fn plan_effect_callback_dispatches(
    child_effect_records: &[StackableItemChildEffectRecord],
    child_head: Option<usize>,
) -> Vec<EffectCallbackDispatch> {
    let mut dispatches = Vec::new();
    let mut cursor = child_head;

    while let Some(start) = cursor {
        // Find the next kind-0x408 effect from the cursor (`0x6818`).
        let mut search = Some(start);
        let found = loop {
            let Some(index) = search else {
                break None;
            };
            let Some(effect) = child_effect_records.get(index) else {
                break None;
            };
            if effect.effect_kind == EFFECT_CALLBACK_DISPATCH_KIND {
                break Some(index);
            }
            search = effect.next_child_effect_record;
        };

        let Some(found) = found else {
            break;
        };
        let effect = &child_effect_records[found];
        if effect.callback_selector != 0 {
            dispatches.push(EffectCallbackDispatch {
                effect_record: found,
                callback_selector: effect.callback_selector,
            });
        }
        cursor = effect.next_child_effect_record;
    }

    dispatches
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ContinuationEffectMenuOutcome {
    /// Sub-items appended to the shared menu, in DOS visitation order.
    pub appended_item_records: Vec<usize>,
    /// The last appended sub-item — the DOS routine's returned record.
    pub last_appended_item_record: Option<usize>,
}

/// Carried-inventory record flag `+0x10 & 0x10`: item is hidden from the
/// carried-inventory menu (`127b:3524` does not append it).
pub const CARRIED_INVENTORY_MENU_HIDDEN_FLAG: u16 = 0x10;
/// Carried-inventory record flag `+0x10 & 0x01`: item is a span continuation;
/// the menu walk follows and swallows the continuation run without appending it.
pub const CARRIED_INVENTORY_MENU_CONTINUATION_FLAG: u16 = 0x01;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CarriedInventoryMenuItem {
    /// Record flags `+0x10`.
    pub flags: u16,
    /// Record link `+0x00/+0x02` to the next carried record.
    pub next_item_record: Option<usize>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CarriedInventoryMenuSelection {
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CarriedInventoryMenuContext<'a> {
    /// Actor carried-inventory head `+0x18/+0x1a`; `None` when the list is empty.
    pub carried_inventory_head: Option<usize>,
    /// Carried records indexed by record id (`item_record`).
    pub items: &'a [CarriedInventoryMenuItem],
    /// Shared-menu prompt result, consulted only when at least one item appended.
    pub menu_selection: CarriedInventoryMenuSelection,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum CarriedInventoryMenuDecision {
    /// No head, or nothing appended: emits the empty-list message, no prompt.
    Empty,
    /// Menu shown and prompted; the DOS routine discards the selection.
    Prompted { selected_item_record: Option<usize> },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CarriedInventoryMenuOutcome {
    pub decision: CarriedInventoryMenuDecision,
    pub appended_item_records: Vec<usize>,
    /// DOS return value: `127b:3524` always returns `0`.
    pub dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ZapCommandMessage {
    CurrentActorStatusNotice,
    TooConfusedToZap,
    NoHands,
    NothingChosen,
    NoChargeEffect,
    EmptyChargeEffect,
}

impl ZapCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::CurrentActorStatusNotice => None,
            Self::TooConfusedToZap => Some(ZAP_COMMAND_CONFUSED_MESSAGE),
            Self::NoHands => Some(ITEM_ACTION_NO_HANDS_MESSAGE),
            Self::NothingChosen => Some(ITEM_ACTION_NOTHING_CHOSEN_MESSAGE),
            Self::NoChargeEffect => Some(ZAP_COMMAND_NO_CHARGE_EFFECT_MESSAGE),
            Self::EmptyChargeEffect => Some(ZAP_COMMAND_EMPTY_CHARGE_EFFECT_MESSAGE),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ZapItemChargeEffect {
    pub effect_record: usize,
    pub remaining_charges: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ZapCommandHeldItemSelection {
    NoItemSelected,
    Selected {
        item_record: usize,
        charge_effect: Option<ZapItemChargeEffect>,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ZapCommandEntryContext {
    pub actor_is_current: bool,
    pub actor_command_flags: u8,
    pub confusion_effect_present: bool,
    pub equipment_block_present: bool,
    pub held_item_selection: ZapCommandHeldItemSelection,
    pub actor_turn_delay_before: u16,
    pub movement_turn_delay_cost: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ZapCommandEntryDecision {
    BlockedByCurrentActorStatusNotice,
    BlockedByConfusionEffect,
    NoHands,
    NothingSelected,
    NoChargeEffect {
        item_record: usize,
    },
    EmptyChargeEffect {
        item_record: usize,
        effect_record: usize,
    },
    ConsumeChargeAndZap {
        item_record: usize,
        effect_record: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ZapItemChargeUpdate {
    pub effect_record: usize,
    pub remaining_charges_after: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ZapVisualEffectPlan {
    pub item_record: usize,
    pub visual_effect_code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ZapCommandEntryOutcome {
    pub decision: ZapCommandEntryDecision,
    pub message: Option<ZapCommandMessage>,
    pub final_dos_return: i16,
    pub visual_effect: Option<ZapVisualEffectPlan>,
    pub charge_update: Option<ZapItemChargeUpdate>,
    pub applied_turn_delay: Option<i16>,
    pub accumulated_turn_delay: Option<u16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadCommandMessage {
    CurrentActorStatusNotice,
    Blind,
    TooDark,
    NoHands,
    Flying,
    NothingRead,
}

impl ReadCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::CurrentActorStatusNotice => None,
            Self::Blind => Some(READ_COMMAND_BLIND_MESSAGE),
            Self::TooDark => Some(READ_COMMAND_TOO_DARK_MESSAGE),
            Self::NoHands => Some(ITEM_ACTION_NO_HANDS_MESSAGE),
            Self::Flying => Some(READ_COMMAND_FLYING_MESSAGE),
            Self::NothingRead => Some(READ_COMMAND_NOTHING_READ_MESSAGE),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadCommandItemSelection {
    NoApplicableReadableItems,
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadCommandEntryContext {
    pub actor_command_flags: u8,
    pub map_tile_visibility_score: i16,
    pub actor_vision_score: i16,
    pub equipment_block_present: bool,
    pub item_selection: ReadCommandItemSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadCommandEntryDecision {
    BlockedByCurrentActorStatusNotice,
    BlockedByBlindness,
    BlockedByDarkness {
        map_tile_visibility_score: i16,
        required_visibility_score: i16,
    },
    NoHands,
    BlockedByFlying,
    NoReadableItems,
    NothingSelected,
    ContinueRead {
        item_record: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadCommandEntryOutcome {
    pub decision: ReadCommandEntryDecision,
    pub message: Option<ReadCommandMessage>,
    pub final_dos_return: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WearCommandMessage {
    CurrentActorStatusNotice,
    EmptyPack,
    Flying,
    NothingChosen,
}

impl WearCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::CurrentActorStatusNotice => None,
            Self::EmptyPack => Some(WEAR_COMMAND_EMPTY_PACK_MESSAGE),
            Self::Flying => Some(WEAR_COMMAND_FLYING_MESSAGE),
            Self::NothingChosen => Some(ITEM_ACTION_NOTHING_CHOSEN_MESSAGE),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WearCommandItemSelection {
    NoApplicableItems,
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct WearCommandEntryContext {
    pub actor_is_current: bool,
    pub actor_command_flags: u8,
    pub carried_inventory_present: bool,
    pub item_selection: WearCommandItemSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WearCommandEntryDecision {
    BlockedByCurrentActorStatusNotice,
    EmptyPack,
    BlockedByFlying,
    NoApplicableItems,
    NothingSelected,
    ContinueWear { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct WearCommandEntryOutcome {
    pub decision: WearCommandEntryDecision,
    pub message: Option<WearCommandMessage>,
    pub final_dos_return: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TakeOffCommandMessage {
    CurrentActorStatusNotice,
    SelectionPrompt,
    Cancelled,
    PutHandsInPackHint,
}

impl TakeOffCommandMessage {
    pub const fn text(self) -> Option<&'static str> {
        match self {
            Self::CurrentActorStatusNotice => None,
            Self::SelectionPrompt => Some(TAKE_OFF_SELECTION_PROMPT),
            Self::Cancelled => Some(ITEM_ACTION_NOTHING_CHOSEN_MESSAGE),
            Self::PutHandsInPackHint => Some(TAKE_OFF_PUT_HANDS_IN_PACK_MESSAGE),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TakeOffCommandItemSelection {
    NoEquippedItems,
    Cancelled,
    Selected { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TakeOffCommandEntryContext {
    pub actor_is_current: bool,
    pub actor_command_flags: u8,
    pub item_selection: TakeOffCommandItemSelection,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TakeOffCommandEntryDecision {
    BlockedByCurrentActorStatusNotice,
    NoEquippedItems,
    NothingSelected,
    ContinueTakeOff { item_record: usize },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TakeOffCommandEntryOutcome {
    pub decision: TakeOffCommandEntryDecision,
    pub message: Option<TakeOffCommandMessage>,
    pub final_dos_return: Option<i16>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadScrollBodyMessage {
    ReadSelectedItemName,
    HandsTwitch,
    ItemDisintegratesAfterRead,
}

impl ReadScrollBodyMessage {
    pub const fn text(self) -> &'static str {
        match self {
            Self::ReadSelectedItemName => READ_SCROLL_READ_PREFIX_MESSAGE,
            Self::HandsTwitch => READ_SCROLL_HANDS_TWITCH_MESSAGE,
            Self::ItemDisintegratesAfterRead => READ_SCROLL_DISINTEGRATES_MESSAGE,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollStackCountEffect {
    pub effect_record: usize,
    pub remaining_count: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollBodyContext {
    pub item_record: usize,
    pub right_hand_item_record: Option<usize>,
    pub left_hand_item_record: Option<usize>,
    pub actor_map_position: ActorMapPosition,
    pub stack_count_effect: Option<ReadScrollStackCountEffect>,
    pub actor_combat_power_score: i16,
    pub hand_twitch_roll_1_to_100: u16,
    pub actor_turn_delay_before: u16,
    pub movement_turn_delay_cost: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadScrollBodyDecision {
    DecrementStackAndRead {
        item_record: usize,
        effect_record: usize,
    },
    DisintegrateItem {
        item_record: usize,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReadScrollEquipmentSlot {
    RightHand,
    LeftHand,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollStackCountUpdate {
    pub effect_record: usize,
    pub remaining_count_after: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollHandTwitchCheck {
    pub roll_1_to_100: u16,
    pub success_threshold: u16,
    pub hands_twitch: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollItemPositionUpdate {
    pub item_record: usize,
    pub position: ActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReadScrollVisualEffectPlan {
    pub item_record: usize,
    pub visual_effect_code: u16,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ReadScrollBodyOutcome {
    pub decision: ReadScrollBodyDecision,
    pub messages: Vec<ReadScrollBodyMessage>,
    pub stack_update: Option<ReadScrollStackCountUpdate>,
    pub hand_twitch_check: Option<ReadScrollHandTwitchCheck>,
    pub hand_twitch_carried_item_detach_request: Option<usize>,
    pub cleared_equipment_slots: Vec<ReadScrollEquipmentSlot>,
    pub item_position_update: Option<ReadScrollItemPositionUpdate>,
    pub visual_effect: ReadScrollVisualEffectPlan,
    pub freed_item_record: Option<usize>,
    pub applied_turn_delay: i16,
    pub accumulated_turn_delay: u16,
    pub final_dos_return: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CarriedInventoryItemRecord {
    pub next_carried_item_record: Option<usize>,
    pub previous_carried_item_record: Option<usize>,
    /// Item record word `+10`, used by the original to choose chained followers.
    pub inventory_flags: u16,
    /// Selected item descriptor word `+1f`, resolved by the original from the item template.
    pub descriptor_chain_flags: u16,
    pub map_position: ActorMapPosition,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CarriedInventoryDetachVisualEffect {
    pub item_record: usize,
    pub visual_effect_code: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DetachCarriedInventoryItemDecision {
    MissingSelectedItem,
    SelectedItemNotCarried {
        item_record: usize,
    },
    Detached {
        detached_head_record: usize,
        detached_tail_record: usize,
    },
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DetachCarriedInventoryItemOutcome {
    pub decision: DetachCarriedInventoryItemDecision,
    pub carried_inventory_head_after: Option<usize>,
    pub previous_before_detached_chain: Option<usize>,
    pub next_after_detached_chain: Option<usize>,
    pub positioned_item_records: Vec<usize>,
    pub visual_effect: Option<CarriedInventoryDetachVisualEffect>,
    pub final_dos_return: i16,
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
        && context.actor_command_flags & ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0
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

pub fn plan_throw_whole_item_preparation(
    context: ThrowWholeItemPreparationContext,
) -> ThrowWholeItemPreparationOutcome {
    let selected_item_in_right_hand = context.right_hand_item_record == Some(context.item_record);
    let selected_item_in_left_hand = context.left_hand_item_record == Some(context.item_record);

    if let Some(slot) =
        throw_held_item_removal_check_slot(selected_item_in_right_hand, selected_item_in_left_hand)
    {
        let visual_check = ThrowHeldItemRemovalVisualCheck {
            item_record: context.item_record,
            slot,
            visual_effect_code: THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE,
            blocked: context.held_item_removal_blocked,
        };
        if context.held_item_removal_blocked {
            return ThrowWholeItemPreparationOutcome {
                decision: ThrowWholeItemPreparationDecision::HeldItemRemovalBlocked {
                    item_record: context.item_record,
                    slot,
                },
                held_item_removal_visual_check: Some(visual_check),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: Vec::new(),
                item_position_update: None,
                messages: Vec::new(),
                projectile_visual_effect: None,
                projectile_call: None,
                applied_turn_delay: Some(context.movement_turn_delay_cost),
                accumulated_turn_delay: Some(throw_accumulated_turn_delay(
                    context.actor_turn_delay_before,
                    context.movement_turn_delay_cost,
                )),
                final_dos_return: Some(THROW_COMMAND_SUCCESS_DOS_RETURN),
            };
        }

        return plan_throw_whole_item_after_held_visual_check(context, Some(visual_check));
    }

    plan_throw_whole_item_after_held_visual_check(context, None)
}

fn plan_throw_whole_item_after_held_visual_check(
    context: ThrowWholeItemPreparationContext,
    held_item_removal_visual_check: Option<ThrowHeldItemRemovalVisualCheck>,
) -> ThrowWholeItemPreparationOutcome {
    if let Some(stack_count_effect) = context.stack_count_effect {
        if stack_count_effect.remaining_count != 1 {
            return ThrowWholeItemPreparationOutcome {
                decision: ThrowWholeItemPreparationDecision::SplitStackBeforeThrow {
                    item_record: context.item_record,
                    effect_record: stack_count_effect.effect_record,
                },
                held_item_removal_visual_check,
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: Vec::new(),
                item_position_update: None,
                messages: Vec::new(),
                projectile_visual_effect: None,
                projectile_call: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
                final_dos_return: None,
            };
        }
    }

    let selected_item_in_right_hand = context.right_hand_item_record == Some(context.item_record);
    let selected_item_in_left_hand = context.left_hand_item_record == Some(context.item_record);

    let mut messages = Vec::new();
    let hand_twitch_check = if selected_item_in_right_hand || selected_item_in_left_hand {
        None
    } else {
        let success_threshold =
            throw_hand_twitch_success_threshold(context.actor_combat_power_score);
        let hands_twitch = context.hand_twitch_roll_1_to_100 > success_threshold;
        if hands_twitch {
            messages.push(ThrowCommandMessage::HandsTwitch);
        }

        Some(ThrowHandTwitchCheck {
            roll_1_to_100: context.hand_twitch_roll_1_to_100,
            success_threshold,
            hands_twitch,
        })
    };

    let mut cleared_equipment_slots = Vec::new();
    if selected_item_in_right_hand {
        cleared_equipment_slots.push(ThrowEquipmentSlot::RightHand);
    }
    if selected_item_in_left_hand {
        cleared_equipment_slots.push(ThrowEquipmentSlot::LeftHand);
    }

    messages.push(ThrowCommandMessage::NiceToss);

    let applied_turn_delay = throw_success_turn_delay(context.movement_turn_delay_cost);

    ThrowWholeItemPreparationOutcome {
        decision: ThrowWholeItemPreparationDecision::ThrowWholeItem {
            item_record: context.item_record,
        },
        held_item_removal_visual_check,
        hand_twitch_check,
        hand_twitch_carried_item_detach_request: hand_twitch_check
            .filter(|check| check.hands_twitch)
            .map(|_| context.item_record),
        cleared_equipment_slots,
        item_position_update: Some(ThrowItemPositionUpdate {
            item_record: context.item_record,
            position: context.actor_map_position,
        }),
        messages,
        projectile_visual_effect: Some(ThrowProjectileVisualEffectPlan {
            item_record: context.item_record,
            visual_effect_code: THROW_PROJECTILE_VISUAL_EFFECT_CODE,
        }),
        projectile_call: Some(ThrowProjectileCallPlan {
            actor_record: context.actor_record,
            item_record: context.item_record,
            target_position: context.target_map_position,
        }),
        applied_turn_delay: Some(applied_turn_delay),
        accumulated_turn_delay: Some(throw_accumulated_turn_delay(
            context.actor_turn_delay_before,
            applied_turn_delay,
        )),
        final_dos_return: Some(THROW_COMMAND_SUCCESS_DOS_RETURN),
    }
}

const fn throw_held_item_removal_check_slot(
    selected_item_in_right_hand: bool,
    selected_item_in_left_hand: bool,
) -> Option<ThrowEquipmentSlot> {
    if selected_item_in_right_hand {
        Some(ThrowEquipmentSlot::RightHand)
    } else if selected_item_in_left_hand {
        Some(ThrowEquipmentSlot::LeftHand)
    } else {
        None
    }
}

const fn throw_hand_twitch_success_threshold(actor_combat_power_score: i16) -> u16 {
    (actor_combat_power_score as u16).wrapping_mul(THROW_HAND_TWITCH_SCORE_MULTIPLIER)
}

const fn throw_success_turn_delay(movement_turn_delay_cost: i16) -> i16 {
    (movement_turn_delay_cost / 2).wrapping_add(1)
}

const fn throw_accumulated_turn_delay(
    actor_turn_delay_before: u16,
    applied_turn_delay: i16,
) -> u16 {
    actor_turn_delay_before.wrapping_add(applied_turn_delay as u16)
}

pub fn clone_stackable_item_record(
    item_records: &mut Vec<StackableItemRecord>,
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    source_item_record: usize,
) -> Option<StackableItemCloneOutcome> {
    let source_item = *item_records.get(source_item_record)?;
    let cloned_item_record = item_records.len();
    item_records.push(StackableItemRecord {
        next_item_record: None,
        previous_item_record: None,
        child_effect_head_record: None,
        item_kind: source_item.item_kind,
        item_condition: source_item.item_condition,
        item_state: source_item.item_state,
        quantity: source_item.quantity,
        map_position: source_item.map_position,
        descriptor_item_index: source_item.descriptor_item_index,
        inventory_flags: source_item.inventory_flags,
        descriptor_subcategory_index: source_item.descriptor_subcategory_index,
        descriptor_group_index: source_item.descriptor_group_index,
    });

    let mut cloned_child_effect_records = Vec::new();
    let mut cursor = source_item.child_effect_head_record;
    let mut stopped_at_invalid_child_link = None;

    while let Some(source_child_record) = cursor {
        let Some(source_child) = child_effect_records.get(source_child_record).copied() else {
            stopped_at_invalid_child_link = Some(source_child_record);
            break;
        };

        let cloned_child_record = child_effect_records.len();
        let old_clone_child_head = item_records[cloned_item_record].child_effect_head_record;
        child_effect_records.push(StackableItemChildEffectRecord {
            next_child_effect_record: old_clone_child_head,
            previous_child_effect_record: None,
            effect_kind: source_child.effect_kind,
            callback_selector: source_child.callback_selector,
            effect_flags: source_child.effect_flags,
            effect_code: source_child.effect_code,
            effect_parameter: source_child.effect_parameter,
            effect_magnitude: source_child.effect_magnitude,
        });

        if let Some(old_head) = old_clone_child_head {
            child_effect_records[old_head].previous_child_effect_record = Some(cloned_child_record);
        }
        item_records[cloned_item_record].child_effect_head_record = Some(cloned_child_record);
        cloned_child_effect_records.push(cloned_child_record);

        cursor = source_child.next_child_effect_record;
    }

    Some(StackableItemCloneOutcome {
        source_item_record,
        cloned_item_record,
        cloned_child_effect_records,
        stopped_at_invalid_child_link,
    })
}

/// Translation of the split-stack throw branch of `127b:1853` (`14003`), entered
/// at `142d3` when the selected item's stack-count effect count word `+12` is not
/// `1`. It decrements the original stack-count effect, clones one item off the
/// stack via `127b:3d86`, moves the clone to the actor map position, then removes
/// the clone's copied stack-count effect so the thrown clone is a single item.
/// The shared throw tail at `14367` emits `nice toss`, the projectile visual on
/// the original selected item, and the projectile-service call on the clone,
/// then charges half-plus-one turn delay. `337f:767`'s free-list bookkeeping is
/// left as a memory-management boundary; only the gameplay-visible detachment of
/// the cloned stack-count effect is modeled.
pub fn throw_split_stackable_item(
    item_records: &mut Vec<StackableItemRecord>,
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    context: ThrowSplitStackContext,
) -> Option<ThrowSplitStackOutcome> {
    // `dec word [es:bx+0x12]` on the original stack-count effect.
    let source_stack_remaining_count_after = {
        let source_effect =
            child_effect_records.get_mut(context.source_stack_count_effect_record)?;
        source_effect.effect_magnitude = source_effect.effect_magnitude.wrapping_sub(1);
        source_effect.effect_magnitude
    };

    // `127b:3d86` clone of the stackable item, including its copied child effects.
    let clone = clone_stackable_item_record(
        item_records,
        child_effect_records,
        context.source_item_record,
    )?;
    let cloned_item_record = clone.cloned_item_record;

    // Copy actor map position bytes `+2b/+2c` into clone bytes `+0d/+0e`.
    item_records[cloned_item_record].map_position = context.actor_map_position;

    // Detach the clone's copied stack-count effect so the thrown clone is single.
    let cloned_stack_count_effect_removal =
        remove_cloned_stack_count_effect(item_records, child_effect_records, cloned_item_record);

    let applied_turn_delay = throw_success_turn_delay(context.movement_turn_delay_cost);

    Some(ThrowSplitStackOutcome {
        source_stack_remaining_count_after,
        cloned_item_record,
        cloned_stack_count_effect_removal,
        item_position_update: ThrowItemPositionUpdate {
            item_record: cloned_item_record,
            position: context.actor_map_position,
        },
        messages: vec![ThrowCommandMessage::NiceToss],
        projectile_visual_effect: ThrowProjectileVisualEffectPlan {
            item_record: context.source_item_record,
            visual_effect_code: THROW_PROJECTILE_VISUAL_EFFECT_CODE,
        },
        projectile_call: ThrowProjectileCallPlan {
            actor_record: context.actor_record,
            item_record: cloned_item_record,
            target_position: context.target_map_position,
        },
        applied_turn_delay,
        accumulated_turn_delay: throw_accumulated_turn_delay(
            context.actor_turn_delay_before,
            applied_turn_delay,
        ),
        final_dos_return: THROW_COMMAND_SUCCESS_DOS_RETURN,
    })
}

/// Re-finds the clone's copied stack-count effect (`41d:2648`, matching kind byte
/// `+08` == `0x0a`) and detaches it from the clone child list: the clone child
/// head advance (`14338`), the `127b:32c1` doubly-linked unlink of the effect
/// from its neighbors, and the cleared self-links of the removed record.
fn remove_cloned_stack_count_effect(
    item_records: &mut [StackableItemRecord],
    child_effect_records: &mut [StackableItemChildEffectRecord],
    cloned_item_record: usize,
) -> Option<ThrowClonedStackCountEffectRemoval> {
    let mut cursor = item_records[cloned_item_record].child_effect_head_record;
    let cloned_effect_record = loop {
        let record = cursor?;
        let child = child_effect_records.get(record)?;
        if child.effect_kind == THROW_ITEM_STACK_COUNT_EFFECT_CODE {
            break record;
        }
        cursor = child.next_child_effect_record;
    };

    let effect_next = child_effect_records[cloned_effect_record].next_child_effect_record;
    let effect_prev = child_effect_records[cloned_effect_record].previous_child_effect_record;

    // Clone child-head advance when the stack-count effect heads the list.
    let was_cloned_child_head =
        item_records[cloned_item_record].child_effect_head_record == Some(cloned_effect_record);
    if was_cloned_child_head {
        item_records[cloned_item_record].child_effect_head_record = effect_next;
    }

    // `127b:32c1` doubly-linked unlink: repair neighbors, then clear own links.
    if let Some(prev) = effect_prev {
        child_effect_records[prev].next_child_effect_record = effect_next;
    }
    if let Some(next) = effect_next {
        child_effect_records[next].previous_child_effect_record = effect_prev;
    }
    child_effect_records[cloned_effect_record].next_child_effect_record = None;
    child_effect_records[cloned_effect_record].previous_child_effect_record = None;

    Some(ThrowClonedStackCountEffectRemoval {
        cloned_effect_record,
        was_cloned_child_head,
    })
}

/// Translation of the loadout item selector `127b:25e3`. It clears the shared
/// selection menu (`127b:0076`), appends every occupied selectable equipment
/// slot as a menu option (`127b:00cb`), prompts the shared menu (`127b:0453`),
/// then returns the loadout slot index (`0..0x0f`) holding the chosen item. The
/// DOS routine returns the `0xffff` sentinel when the actor has no loadout block
/// (`+1c/+1e` null), when no slot was appended, or when the chosen pointer is
/// not found in the slot scan. The per-slot enable table (`DS:0x1a`) and label
/// pointer table (`DS:0x72`) drive which slots append and with what label; only
/// the slot-index selection semantics are modeled, so the label table stays a
/// display boundary carried by the caller.
pub fn plan_loadout_item_selection(
    context: LoadoutItemSelectionContext,
) -> LoadoutItemSelectionOutcome {
    if !context.loadout_block_present {
        return LoadoutItemSelectionOutcome {
            decision: LoadoutItemSelectionDecision::NoLoadoutBlock,
            appended_slot_options: Vec::new(),
            dos_return: LOADOUT_ITEM_SELECTION_SENTINEL,
        };
    }

    let appended_slot_options: Vec<usize> = (0..LOADOUT_ITEM_SLOT_COUNT)
        .filter(|&slot| context.slots[slot].selectable && context.slots[slot].item_record.is_some())
        .collect();

    if appended_slot_options.is_empty() {
        return LoadoutItemSelectionOutcome {
            decision: LoadoutItemSelectionDecision::NoSelectableItems,
            appended_slot_options,
            dos_return: LOADOUT_ITEM_SELECTION_SENTINEL,
        };
    }

    let decision = match context.menu_selection {
        LoadoutItemMenuSelection::Cancelled => LoadoutItemSelectionDecision::SelectionCancelled,
        LoadoutItemMenuSelection::Selected { item_record } => {
            // Second DOS loop scans all 16 slots for the chosen pointer.
            match (0..LOADOUT_ITEM_SLOT_COUNT)
                .find(|&slot| context.slots[slot].item_record == Some(item_record))
            {
                Some(slot_index) => LoadoutItemSelectionDecision::Selected { slot_index },
                None => LoadoutItemSelectionDecision::SelectionNotInSlots,
            }
        }
    };

    let dos_return = match decision {
        LoadoutItemSelectionDecision::Selected { slot_index } => slot_index as u16,
        _ => LOADOUT_ITEM_SELECTION_SENTINEL,
    };

    LoadoutItemSelectionOutcome {
        decision,
        appended_slot_options,
        dos_return,
    }
}

/// Translation of the owned-item mark reset at flat `28cc4`. It walks the actor
/// carried inventory (head `+0x18/+0x1a`) and then each of the 16 loadout slots
/// (`+0x1c`, stride 4), following every item's `+0x00/+0x02` chain and clearing
/// the inventory-flag bit `0x04` (`+0x10 &= 0xfffb`). The DOS routine returns
/// `0`; this returns the records it cleared, in DOS visitation order (carried
/// chain first, then loadout slots `0..0x0f`). A pointer past the slice ends a
/// chain, as a null far pointer does in the DOS loops.
pub fn clear_owned_item_inventory_marks(
    item_records: &mut [StackableItemRecord],
    carried_inventory_head: Option<usize>,
    loadout_slot_heads: &[Option<usize>; LOADOUT_ITEM_SLOT_COUNT],
) -> Vec<usize> {
    let mut cleared = Vec::new();
    clear_item_mark_chain(item_records, carried_inventory_head, &mut cleared);
    for &slot_head in loadout_slot_heads.iter() {
        clear_item_mark_chain(item_records, slot_head, &mut cleared);
    }
    cleared
}

fn clear_item_mark_chain(
    item_records: &mut [StackableItemRecord],
    head: Option<usize>,
    cleared: &mut Vec<usize>,
) {
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(item) = item_records.get_mut(index) else {
            break;
        };
        item.inventory_flags &= !ITEM_INVENTORY_MARK_FLAG;
        cleared.push(index);
        cursor = item.next_item_record;
    }
}

/// Translation of the continuation-effect menu builder `172e9`. Starting from
/// the head item it advances once to `head.next` (the head itself is skipped),
/// then for each sub-item it searches the sub-item's child-effect chain for an
/// `effect_code == 0x464` (`41d:2693` == `06863` == `find_first_by_effect_word`)
/// and, when found, appends the sub-item to the shared menu (`127b:00cb`). It
/// continues to the next sub-item only while the current one carries the
/// continuation flag `+0x10 & 0x01`. Returns the appended sub-items and the last
/// one appended (the DOS return value); `None` when the head record is invalid.
pub fn plan_continuation_effect_menu(
    item_records: &[StackableItemRecord],
    child_effect_records: &[StackableItemChildEffectRecord],
    head_item_record: usize,
) -> Option<ContinuationEffectMenuOutcome> {
    let mut appended_item_records = Vec::new();
    let mut last_appended_item_record = None;

    let mut cursor = item_records.get(head_item_record)?.next_item_record;
    while let Some(node) = cursor {
        let item = item_records.get(node)?;

        let has_effect = item_has_child_effect_code(
            child_effect_records,
            item.child_effect_head_record,
            CONTINUATION_MENU_EFFECT_CODE,
        );
        if has_effect {
            appended_item_records.push(node);
            last_appended_item_record = Some(node);
        }

        if item.inventory_flags & CARRIED_INVENTORY_MENU_CONTINUATION_FLAG == 0 {
            break;
        }
        cursor = item.next_item_record;
    }

    Some(ContinuationEffectMenuOutcome {
        appended_item_records,
        last_appended_item_record,
    })
}

fn item_has_child_effect_code(
    child_effect_records: &[StackableItemChildEffectRecord],
    head: Option<usize>,
    effect_code: u16,
) -> bool {
    let mut cursor = head;
    while let Some(index) = cursor {
        let Some(effect) = child_effect_records.get(index) else {
            return false;
        };
        if effect.effect_code == effect_code {
            return true;
        }
        cursor = effect.next_child_effect_record;
    }
    false
}

/// Translation of the carried-inventory menu builder `127b:3524`. It clears the
/// shared selection menu, walks the actor carried list from head `+0x18/+0x1a`
/// via the `+0x00/+0x02` links, appends every record whose flags `+0x10` lack
/// the hidden bit `0x10`, and — matching the DOS inner loop — follows and
/// swallows continuation runs (`+0x10 & 0x01`) without appending them. If the
/// list is empty or nothing was appended it emits the empty-list message and
/// returns `0`; otherwise it prompts the shared menu and returns `0`, discarding
/// the selection. Malformed links (a record id past the slice) terminate the
/// walk, mirroring how a null far pointer ends the DOS loop.
pub fn plan_carried_inventory_menu(
    context: CarriedInventoryMenuContext<'_>,
) -> CarriedInventoryMenuOutcome {
    let mut appended_item_records = Vec::new();
    let mut cursor = context.carried_inventory_head;

    while let Some(record) = cursor {
        let Some(item) = context.items.get(record).copied() else {
            break;
        };

        if item.flags & CARRIED_INVENTORY_MENU_HIDDEN_FLAG == 0 {
            appended_item_records.push(record);
        }

        // Inner DOS loop: follow the continuation run.
        let mut span_tail = record;
        loop {
            let Some(tail_item) = context.items.get(span_tail).copied() else {
                break;
            };
            match tail_item.next_item_record {
                Some(next) if tail_item.flags & CARRIED_INVENTORY_MENU_CONTINUATION_FLAG != 0 => {
                    span_tail = next;
                }
                _ => break,
            }
        }

        // Advance one record past the span tail.
        cursor = context
            .items
            .get(span_tail)
            .and_then(|tail_item| tail_item.next_item_record);
    }

    if context.carried_inventory_head.is_none() || appended_item_records.is_empty() {
        return CarriedInventoryMenuOutcome {
            decision: CarriedInventoryMenuDecision::Empty,
            appended_item_records,
            dos_return: 0,
        };
    }

    let selected_item_record = match context.menu_selection {
        CarriedInventoryMenuSelection::Cancelled => None,
        CarriedInventoryMenuSelection::Selected { item_record } => Some(item_record),
    };

    CarriedInventoryMenuOutcome {
        decision: CarriedInventoryMenuDecision::Prompted {
            selected_item_record,
        },
        appended_item_records,
        dos_return: 0,
    }
}

/// Translation of the child-effect record initializer `74e:05d3` (`7ab3` flat),
/// called right after the `337f:000b` record allocation. It writes five caller
/// words into the freshly allocated record — kind `+0x08`, parameter `+0x10`,
/// magnitude `+0x12`, code `+0x0e`, callback selector `+0x0a` — then clears the
/// `+0x00/+0x02` next and `+0x04/+0x06` previous link words. The effect-flags
/// word `+0x0c` is deliberately left untouched (the allocator supplies it). The
/// DOS routine returns `0`; the arg order below mirrors the DOS push order.
pub fn initialize_child_effect_record(
    record: &mut StackableItemChildEffectRecord,
    effect_kind: u16,
    effect_parameter: u16,
    effect_magnitude: u16,
    effect_code: u16,
    callback_selector: u16,
) {
    record.effect_kind = effect_kind;
    record.effect_parameter = effect_parameter;
    record.effect_magnitude = effect_magnitude;
    record.effect_code = effect_code;
    record.callback_selector = callback_selector;
    record.next_child_effect_record = None;
    record.previous_child_effect_record = None;
    // Effect-flags word `+0x0c` intentionally preserved.
}

/// Shared allocate-and-prepend body for `066f1` / `06767`: allocate via
/// [`allocate_child_effect_record`], then link the new record at the head of
/// `child_effect_head`.
pub fn allocate_and_prepend_child_effect_on_head(
    child_effect_head: &mut Option<usize>,
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    effect_kind: u16,
    effect_parameter: u16,
    effect_magnitude: u16,
    effect_code: u16,
    callback_selector: u16,
) -> usize {
    let old_head = *child_effect_head;

    let new_record = allocate_child_effect_record(
        child_effect_records,
        effect_kind,
        effect_parameter,
        effect_magnitude,
        effect_code,
        callback_selector,
    );

    child_effect_records[new_record].next_child_effect_record = old_head;
    if let Some(old) = old_head {
        child_effect_records[old].previous_child_effect_record = Some(new_record);
    }
    *child_effect_head = Some(new_record);

    new_record
}

/// Translation of the allocate-and-prepend status-effect helper `066f1`. Same
/// body as [`allocate_and_prepend_child_effect`], but the caller supplies the
/// actor/item list head that DOS stores at `+0x08/+0x0a` (status/effect chain).
pub fn allocate_and_prepend_status_effect(
    status_effect_head: &mut Option<usize>,
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    effect_kind: u16,
    effect_parameter: u16,
    effect_magnitude: u16,
    effect_code: u16,
    callback_selector: u16,
) -> usize {
    allocate_and_prepend_child_effect_on_head(
        status_effect_head,
        child_effect_records,
        effect_kind,
        effect_parameter,
        effect_magnitude,
        effect_code,
        callback_selector,
    )
}

/// Translation of the allocate-and-prepend child-effect helper `06767`. It
/// allocates a child-effect record (`337f:000b`), initializes it with the five
/// caller words via `74e:05d3` ([`initialize_child_effect_record`]), then
/// prepends it to the parent record's child-effect list at `+0x14/+0x16`: the
/// new record's next becomes the old head, the old head's previous (if any) is
/// pointed back at the new record, and the parent's child-effect head is updated
/// to the new record. Returns the new child record id. Following the port's
/// normal-allocation convention, the effect-flags word `+0x0c` starts at `0`
/// rather than reusing a freed record's marker.
pub fn allocate_and_prepend_child_effect(
    parent_item: &mut StackableItemRecord,
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    effect_kind: u16,
    effect_parameter: u16,
    effect_magnitude: u16,
    effect_code: u16,
    callback_selector: u16,
) -> usize {
    allocate_and_prepend_child_effect_on_head(
        &mut parent_item.child_effect_head_record,
        child_effect_records,
        effect_kind,
        effect_parameter,
        effect_magnitude,
        effect_code,
        callback_selector,
    )
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileObjectMatch {
    pub object_record: usize,
    /// Current object quantity, stored in the record magnitude word `+0x12`.
    pub quantity: u16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileObjectQuantityAdjustContext {
    /// Result of the `09854` bounds check on the target tile.
    pub in_bounds: bool,
    /// The object of the requested kind already present on the tile, if any
    /// (`0x6818` search of the tile object chain for `effect_kind == object_kind`).
    pub existing_object: Option<TileObjectMatch>,
    pub object_kind: u16,
    pub quantity_factor_a: i16,
    pub quantity_factor_b: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TileObjectQuantityAdjustDecision {
    /// Tile position failed the bounds check; DOS returns `0` with no side effects.
    OutOfBounds,
    Adjusted {
        /// True when no object of the kind existed and one was created+attached.
        created_object: bool,
        /// The existing object adjusted, or `None` when a new one was created.
        object_record: Option<usize>,
        /// Object quantity after adding `factor_a * factor_b` (16-bit wrapping).
        quantity_after: u16,
        /// True when the quantity reached `0` and the object is detached.
        detach_object: bool,
    },
}

/// Translation of the tile-object quantity adjuster `21379`. After the `09854`
/// bounds check it searches the tile's object chain for the requested kind
/// (`0x6818`); if absent it plans to create one (`21b3:00f9`,
/// [`allocate_child_effect_record`]) and attach it (`0af5:019e`). It then adds
/// `factor_a * factor_b` (unsigned 16-bit multiply, wrapping add) to the object
/// quantity word `+0x12`; when that reaches `0` the object is detached
/// (`0af5:0004`). The caller marks the aux cell dirty afterward. The list
/// attach/detach remain boundary operations named by the returned plan.
pub fn plan_tile_object_quantity_adjust(
    context: TileObjectQuantityAdjustContext,
) -> TileObjectQuantityAdjustDecision {
    if !context.in_bounds {
        return TileObjectQuantityAdjustDecision::OutOfBounds;
    }

    let base_quantity = context.existing_object.map_or(0, |object| object.quantity);
    let delta = (context.quantity_factor_a as u16).wrapping_mul(context.quantity_factor_b as u16);
    let quantity_after = base_quantity.wrapping_add(delta);

    TileObjectQuantityAdjustDecision::Adjusted {
        created_object: context.existing_object.is_none(),
        object_record: context.existing_object.map(|object| object.object_record),
        quantity_after,
        detach_object: quantity_after == 0,
    }
}

/// Tile-object record flags word `+0x0c`: freed marker (`337f:0767`) and the
/// continuation-span bit.
pub const TILE_OBJECT_FREED_MARKER: u16 = 0x0080;
pub const TILE_OBJECT_CONTINUATION_FLAG: u16 = 0x0001;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TileObjectDetachOutcome {
    /// The detached span (object head through span tail), marked freed in order.
    pub freed_span_records: Vec<usize>,
    /// True when the object headed its tile's feature slot and the slot head was
    /// advanced past the span.
    pub slot_head_advanced: bool,
    /// True when advancing the slot head left it empty and `tile.word4` was
    /// cleared to `0`.
    pub slot_emptied: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TileObjectAttachOutcome {
    /// Feature-slot index the object list now lives in (`tile.word4`).
    pub slot: usize,
    /// True when a fresh slot was allocated (the tile had none before).
    pub allocated_new_slot: bool,
}

/// Translation of the tile-object attach helper `0xb0ee`. When the tile has no
/// feature slot (`tile.word4 == 0`) it allocates the first free slot
/// ([`find_free_tile_feature_slot`]), assigns it to `tile.word4`, and installs
/// the object as the slot list head (returns `None` if the slot table is full —
/// the DOS routine then reports an error and attaches nothing). When the tile
/// already has a slot it prepends the object's own chain to the front of the
/// slot list: the slot head becomes the object, the object's chain tail's next
/// is spliced to the old head, and the old head's previous is pointed back at
/// that tail. The caller marks the aux cell dirty afterward.
pub fn attach_tile_object(
    object_records: &mut [StackableItemChildEffectRecord],
    feature_slot_table: &mut [Option<usize>],
    tile_word4: &mut u16,
    object_record: usize,
) -> Option<TileObjectAttachOutcome> {
    if *tile_word4 == 0 {
        let slot = find_free_tile_feature_slot(feature_slot_table)?;
        *tile_word4 = slot as u16;
        feature_slot_table[slot] = Some(object_record);
        return Some(TileObjectAttachOutcome {
            slot,
            allocated_new_slot: true,
        });
    }

    let slot = *tile_word4 as usize;
    let old_head = feature_slot_table.get(slot).copied().flatten();
    feature_slot_table[slot] = Some(object_record);

    // Walk the object's own chain to its tail, then splice the old list after it.
    let mut tail = object_record;
    while let Some(next) = object_records[tail].next_child_effect_record {
        tail = next;
    }
    object_records[tail].next_child_effect_record = old_head;
    if let Some(head) = old_head {
        object_records[head].previous_child_effect_record = Some(tail);
    }

    Some(TileObjectAttachOutcome {
        slot,
        allocated_new_slot: false,
    })
}

/// Translation of the tile-object detach helper `0xaf54` — the span-aware cousin
/// of the carried-inventory detach `127b:3327`. It no-ops (returns `None`) when
/// the object is already freed (`+0x0c == 0x80`). Otherwise it walks the
/// continuation span (`+0x0c & 0x01`) from the object to its tail, unlinks the
/// whole span from the doubly-linked list (`prev.next = span.next`;
/// `span.next.prev = prev`), advances the tile feature-slot head past the span
/// when the object headed it (clearing `tile.word4` to `0` if the slot becomes
/// empty), clears the span's boundary links, and frees the span (`337f:0767`,
/// setting `+0x0c = 0x80`). The caller marks the aux cell dirty afterward.
pub fn detach_tile_object(
    object_records: &mut [StackableItemChildEffectRecord],
    feature_slot_table: &mut [Option<usize>],
    tile_word4: &mut u16,
    object_record: usize,
) -> Option<TileObjectDetachOutcome> {
    if object_records.get(object_record)?.effect_flags == TILE_OBJECT_FREED_MARKER {
        return None;
    }

    // Walk the continuation span to its tail.
    let mut span_tail = object_record;
    while let Some(next) = object_records[span_tail].next_child_effect_record {
        if object_records[span_tail].effect_flags & TILE_OBJECT_CONTINUATION_FLAG != 0 {
            span_tail = next;
        } else {
            break;
        }
    }

    let object_prev = object_records[object_record].previous_child_effect_record;
    let span_next = object_records[span_tail].next_child_effect_record;

    // Unlink the whole span.
    if let Some(prev) = object_prev {
        object_records[prev].next_child_effect_record = span_next;
    }
    if let Some(next) = span_next {
        object_records[next].previous_child_effect_record = object_prev;
    }

    // Advance the tile feature-slot head if the object headed it.
    let slot = *tile_word4 as usize;
    let mut slot_head_advanced = false;
    let mut slot_emptied = false;
    if feature_slot_table.get(slot).copied().flatten() == Some(object_record) {
        feature_slot_table[slot] = span_next;
        slot_head_advanced = true;
        if span_next.is_none() {
            *tile_word4 = 0;
            slot_emptied = true;
        }
    }

    // Clear the removed span's boundary links.
    object_records[span_tail].next_child_effect_record = None;
    object_records[object_record].previous_child_effect_record = None;

    // Free the span chain (337f:0767): mark each record freed, following next.
    let mut freed_span_records = Vec::new();
    let mut cursor = Some(object_record);
    while let Some(index) = cursor {
        if object_records[index].effect_flags == TILE_OBJECT_FREED_MARKER {
            break;
        }
        let next = object_records[index].next_child_effect_record;
        object_records[index].effect_flags = TILE_OBJECT_FREED_MARKER;
        freed_span_records.push(index);
        cursor = next;
    }

    Some(TileObjectDetachOutcome {
        freed_span_records,
        slot_head_advanced,
        slot_emptied,
    })
}

/// Translation of the record allocator `21b3:00f9` (`21c29` flat) used by the
/// tile-object subsystem. It allocates a record (`337f:000b`) and initializes it
/// with the five caller words via `74e:05d3` ([`initialize_child_effect_record`])
/// — the tile-object records reuse the child-effect record layout (kind `+0x08`,
/// parameter `+0x10`, magnitude/quantity `+0x12`, code `+0x0e`, callback
/// `+0x0a`) — leaving the record detached (next/previous cleared). Returns the
/// new record id; the effect-flags word `+0x0c` starts at `0`.
pub fn allocate_child_effect_record(
    child_effect_records: &mut Vec<StackableItemChildEffectRecord>,
    effect_kind: u16,
    effect_parameter: u16,
    effect_magnitude: u16,
    effect_code: u16,
    callback_selector: u16,
) -> usize {
    let new_record = child_effect_records.len();

    let mut record = StackableItemChildEffectRecord {
        next_child_effect_record: None,
        previous_child_effect_record: None,
        effect_kind: 0,
        callback_selector: 0,
        effect_flags: 0,
        effect_code: 0,
        effect_parameter: 0,
        effect_magnitude: 0,
    };
    initialize_child_effect_record(
        &mut record,
        effect_kind,
        effect_parameter,
        effect_magnitude,
        effect_code,
        callback_selector,
    );
    child_effect_records.push(record);

    new_record
}

pub fn plan_zap_command_entry(context: ZapCommandEntryContext) -> ZapCommandEntryOutcome {
    if context.actor_is_current
        && context.actor_command_flags & ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0
    {
        return zap_blocked_outcome(
            ZapCommandEntryDecision::BlockedByCurrentActorStatusNotice,
            ZapCommandMessage::CurrentActorStatusNotice,
        );
    }

    if context.confusion_effect_present {
        return zap_blocked_outcome(
            ZapCommandEntryDecision::BlockedByConfusionEffect,
            ZapCommandMessage::TooConfusedToZap,
        );
    }

    if !context.equipment_block_present {
        return zap_blocked_outcome(ZapCommandEntryDecision::NoHands, ZapCommandMessage::NoHands);
    }

    let ZapCommandHeldItemSelection::Selected {
        item_record,
        charge_effect,
    } = context.held_item_selection
    else {
        return zap_blocked_outcome(
            ZapCommandEntryDecision::NothingSelected,
            ZapCommandMessage::NothingChosen,
        );
    };

    let Some(charge_effect) = charge_effect else {
        return zap_blocked_outcome(
            ZapCommandEntryDecision::NoChargeEffect { item_record },
            ZapCommandMessage::NoChargeEffect,
        );
    };

    if charge_effect.remaining_charges == 0 {
        let applied_turn_delay = zap_empty_charge_turn_delay(context.movement_turn_delay_cost);

        return ZapCommandEntryOutcome {
            decision: ZapCommandEntryDecision::EmptyChargeEffect {
                item_record,
                effect_record: charge_effect.effect_record,
            },
            message: Some(ZapCommandMessage::EmptyChargeEffect),
            final_dos_return: ZAP_COMMAND_SUCCESS_DOS_RETURN,
            visual_effect: None,
            charge_update: None,
            applied_turn_delay: Some(applied_turn_delay),
            accumulated_turn_delay: Some(zap_accumulated_turn_delay(
                context.actor_turn_delay_before,
                applied_turn_delay,
            )),
        };
    }

    let applied_turn_delay = context.movement_turn_delay_cost;

    ZapCommandEntryOutcome {
        decision: ZapCommandEntryDecision::ConsumeChargeAndZap {
            item_record,
            effect_record: charge_effect.effect_record,
        },
        message: None,
        final_dos_return: ZAP_COMMAND_SUCCESS_DOS_RETURN,
        visual_effect: Some(ZapVisualEffectPlan {
            item_record,
            visual_effect_code: ZAP_ITEM_VISUAL_EFFECT_CODE,
        }),
        charge_update: Some(ZapItemChargeUpdate {
            effect_record: charge_effect.effect_record,
            remaining_charges_after: charge_effect.remaining_charges.wrapping_sub(1),
        }),
        applied_turn_delay: Some(applied_turn_delay),
        accumulated_turn_delay: Some(zap_accumulated_turn_delay(
            context.actor_turn_delay_before,
            applied_turn_delay,
        )),
    }
}

const fn zap_blocked_outcome(
    decision: ZapCommandEntryDecision,
    message: ZapCommandMessage,
) -> ZapCommandEntryOutcome {
    ZapCommandEntryOutcome {
        decision,
        message: Some(message),
        final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
        visual_effect: None,
        charge_update: None,
        applied_turn_delay: None,
        accumulated_turn_delay: None,
    }
}

const fn zap_empty_charge_turn_delay(movement_turn_delay_cost: i16) -> i16 {
    (movement_turn_delay_cost / 2).wrapping_add(1)
}

const fn zap_accumulated_turn_delay(actor_turn_delay_before: u16, applied_turn_delay: i16) -> u16 {
    actor_turn_delay_before.wrapping_add(applied_turn_delay as u16)
}

const fn wear_blocked_outcome(
    decision: WearCommandEntryDecision,
    message: WearCommandMessage,
) -> WearCommandEntryOutcome {
    WearCommandEntryOutcome {
        decision,
        message: Some(message),
        final_dos_return: Some(WEAR_COMMAND_BLOCKED_DOS_RETURN),
    }
}

/// Entry gates of wear/put-on `127b:278f` (`14f3f` flat) through hand-and-pack
/// selection (`127b:1c43` with masks [`WEAR_ITEM_PRIMARY_MASK`] /
/// [`WEAR_ITEM_SECONDARY_MASK`]). Equip/pin body remains in the live
/// [`crate::game::runtime::Game::wear_item`] path.
pub const fn plan_wear_command_entry(context: WearCommandEntryContext) -> WearCommandEntryOutcome {
    if context.actor_is_current
        && context.actor_command_flags & ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0
    {
        return wear_blocked_outcome(
            WearCommandEntryDecision::BlockedByCurrentActorStatusNotice,
            WearCommandMessage::CurrentActorStatusNotice,
        );
    }

    if !context.carried_inventory_present {
        return wear_blocked_outcome(
            WearCommandEntryDecision::EmptyPack,
            WearCommandMessage::EmptyPack,
        );
    }

    if context.actor_command_flags & WEAR_COMMAND_FLYING_FLAG != 0 {
        return wear_blocked_outcome(
            WearCommandEntryDecision::BlockedByFlying,
            WearCommandMessage::Flying,
        );
    }

    match context.item_selection {
        WearCommandItemSelection::NoApplicableItems => WearCommandEntryOutcome {
            decision: WearCommandEntryDecision::NoApplicableItems,
            message: None,
            final_dos_return: Some(WEAR_COMMAND_BLOCKED_DOS_RETURN),
        },
        WearCommandItemSelection::Cancelled => wear_blocked_outcome(
            WearCommandEntryDecision::NothingSelected,
            WearCommandMessage::NothingChosen,
        ),
        WearCommandItemSelection::Selected { item_record } => WearCommandEntryOutcome {
            decision: WearCommandEntryDecision::ContinueWear { item_record },
            message: None,
            final_dos_return: None,
        },
    }
}

const fn take_off_blocked_outcome(
    decision: TakeOffCommandEntryDecision,
    message: TakeOffCommandMessage,
) -> TakeOffCommandEntryOutcome {
    TakeOffCommandEntryOutcome {
        decision,
        message: Some(message),
        final_dos_return: Some(TAKE_OFF_COMMAND_BLOCKED_DOS_RETURN),
    }
}

/// Entry gates of take-off `127b:2dc9` (`15579` flat) through the equipment-list
/// selector (`127b:489a` / `1704a`) and `Take off what?` menu. Unequip body is
/// live in [`crate::game::runtime::Game::takeoff_item`].
pub const fn plan_take_off_command_entry(
    context: TakeOffCommandEntryContext,
) -> TakeOffCommandEntryOutcome {
    if context.actor_is_current
        && context.actor_command_flags & ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0
    {
        return take_off_blocked_outcome(
            TakeOffCommandEntryDecision::BlockedByCurrentActorStatusNotice,
            TakeOffCommandMessage::CurrentActorStatusNotice,
        );
    }

    match context.item_selection {
        TakeOffCommandItemSelection::NoEquippedItems => TakeOffCommandEntryOutcome {
            decision: TakeOffCommandEntryDecision::NoEquippedItems,
            message: None,
            final_dos_return: Some(TAKE_OFF_COMMAND_BLOCKED_DOS_RETURN),
        },
        TakeOffCommandItemSelection::Cancelled => take_off_blocked_outcome(
            TakeOffCommandEntryDecision::NothingSelected,
            TakeOffCommandMessage::Cancelled,
        ),
        TakeOffCommandItemSelection::Selected { item_record } => TakeOffCommandEntryOutcome {
            decision: TakeOffCommandEntryDecision::ContinueTakeOff { item_record },
            message: Some(TakeOffCommandMessage::SelectionPrompt),
            final_dos_return: None,
        },
    }
}

const fn drop_blocked_outcome(
    decision: DropCommandEntryDecision,
    message: DropCommandMessage,
) -> DropCommandEntryOutcome {
    DropCommandEntryOutcome {
        decision,
        message: Some(message),
        final_dos_return: Some(DROP_COMMAND_BLOCKED_DOS_RETURN),
    }
}

/// Entry gates of drop `127b:417d` (`1692d` flat) through hand-and-pack selection
/// (`127b:1c43` with zero filters) and the worn-item take-off refusal. Quantity /
/// container / hand-twitch body remains partially live in
/// [`crate::game::runtime::Game::drop_item`].
pub const fn plan_drop_command_entry(context: DropCommandEntryContext) -> DropCommandEntryOutcome {
    if !context.equipment_block_present {
        return drop_blocked_outcome(
            DropCommandEntryDecision::NoHands,
            DropCommandMessage::NoHands,
        );
    }

    match context.item_selection {
        DropCommandItemSelection::Cancelled => DropCommandEntryOutcome {
            decision: DropCommandEntryDecision::NothingSelected,
            message: None,
            final_dos_return: Some(DROP_COMMAND_BLOCKED_DOS_RETURN),
        },
        DropCommandItemSelection::Selected { item_record } => {
            if context.selected_item_requires_takeoff {
                return drop_blocked_outcome(
                    DropCommandEntryDecision::MustTakeOffFirst { item_record },
                    DropCommandMessage::MustTakeOffWornItem,
                );
            }
            DropCommandEntryOutcome {
                decision: DropCommandEntryDecision::ContinueDrop { item_record },
                message: None,
                final_dos_return: None,
            }
        }
    }
}

pub const fn plan_read_command_entry(context: ReadCommandEntryContext) -> ReadCommandEntryOutcome {
    if context.actor_command_flags & ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG != 0 {
        return read_blocked_outcome(
            ReadCommandEntryDecision::BlockedByCurrentActorStatusNotice,
            ReadCommandMessage::CurrentActorStatusNotice,
        );
    }

    if context.actor_command_flags & READ_COMMAND_BLIND_FLAG != 0 {
        return read_blocked_outcome(
            ReadCommandEntryDecision::BlockedByBlindness,
            ReadCommandMessage::Blind,
        );
    }

    let required_visibility_score = read_required_visibility_score(context.actor_vision_score);
    if context.map_tile_visibility_score < required_visibility_score {
        return read_blocked_outcome(
            ReadCommandEntryDecision::BlockedByDarkness {
                map_tile_visibility_score: context.map_tile_visibility_score,
                required_visibility_score,
            },
            ReadCommandMessage::TooDark,
        );
    }

    if !context.equipment_block_present {
        return read_blocked_outcome(
            ReadCommandEntryDecision::NoHands,
            ReadCommandMessage::NoHands,
        );
    }

    if context.actor_command_flags & READ_COMMAND_FLYING_FLAG != 0 {
        return read_blocked_outcome(
            ReadCommandEntryDecision::BlockedByFlying,
            ReadCommandMessage::Flying,
        );
    }

    match context.item_selection {
        ReadCommandItemSelection::NoApplicableReadableItems => ReadCommandEntryOutcome {
            decision: ReadCommandEntryDecision::NoReadableItems,
            message: None,
            final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
        },
        ReadCommandItemSelection::Cancelled => read_blocked_outcome(
            ReadCommandEntryDecision::NothingSelected,
            ReadCommandMessage::NothingRead,
        ),
        ReadCommandItemSelection::Selected { item_record } => ReadCommandEntryOutcome {
            decision: ReadCommandEntryDecision::ContinueRead { item_record },
            message: None,
            final_dos_return: None,
        },
    }
}

const fn read_blocked_outcome(
    decision: ReadCommandEntryDecision,
    message: ReadCommandMessage,
) -> ReadCommandEntryOutcome {
    ReadCommandEntryOutcome {
        decision,
        message: Some(message),
        final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
    }
}

const fn read_required_visibility_score(actor_vision_score: i16) -> i16 {
    READ_COMMAND_VISIBILITY_BASELINE.wrapping_sub(actor_vision_score)
}

pub fn plan_read_scroll_body(context: ReadScrollBodyContext) -> ReadScrollBodyOutcome {
    let visual_effect = ReadScrollVisualEffectPlan {
        item_record: context.item_record,
        visual_effect_code: READ_SCROLL_VISUAL_EFFECT_CODE,
    };

    let mut messages = vec![ReadScrollBodyMessage::ReadSelectedItemName];

    if let Some(stack_count_effect) = context.stack_count_effect {
        if stack_count_effect.remaining_count != 1 {
            messages.push(ReadScrollBodyMessage::ItemDisintegratesAfterRead);

            return ReadScrollBodyOutcome {
                decision: ReadScrollBodyDecision::DecrementStackAndRead {
                    item_record: context.item_record,
                    effect_record: stack_count_effect.effect_record,
                },
                messages,
                stack_update: Some(ReadScrollStackCountUpdate {
                    effect_record: stack_count_effect.effect_record,
                    remaining_count_after: stack_count_effect.remaining_count.wrapping_sub(1),
                }),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: Vec::new(),
                item_position_update: Some(ReadScrollItemPositionUpdate {
                    item_record: context.item_record,
                    position: context.actor_map_position,
                }),
                visual_effect,
                freed_item_record: None,
                applied_turn_delay: context.movement_turn_delay_cost,
                accumulated_turn_delay: read_scroll_accumulated_turn_delay(
                    context.actor_turn_delay_before,
                    context.movement_turn_delay_cost,
                ),
                final_dos_return: READ_SCROLL_SUCCESS_DOS_RETURN,
            };
        }
    }

    let mut cleared_equipment_slots = Vec::new();
    let selected_item_in_right_hand = context.right_hand_item_record == Some(context.item_record);
    let selected_item_in_left_hand = context.left_hand_item_record == Some(context.item_record);

    let hand_twitch_check = if selected_item_in_right_hand || selected_item_in_left_hand {
        None
    } else {
        let success_threshold =
            read_scroll_hand_twitch_success_threshold(context.actor_combat_power_score);
        let hands_twitch = context.hand_twitch_roll_1_to_100 > success_threshold;
        if hands_twitch {
            messages.push(ReadScrollBodyMessage::HandsTwitch);
        }

        Some(ReadScrollHandTwitchCheck {
            roll_1_to_100: context.hand_twitch_roll_1_to_100,
            success_threshold,
            hands_twitch,
        })
    };

    if selected_item_in_right_hand {
        cleared_equipment_slots.push(ReadScrollEquipmentSlot::RightHand);
    }
    if selected_item_in_left_hand {
        cleared_equipment_slots.push(ReadScrollEquipmentSlot::LeftHand);
    }

    messages.push(ReadScrollBodyMessage::ItemDisintegratesAfterRead);

    ReadScrollBodyOutcome {
        decision: ReadScrollBodyDecision::DisintegrateItem {
            item_record: context.item_record,
        },
        messages,
        stack_update: None,
        hand_twitch_check,
        hand_twitch_carried_item_detach_request: hand_twitch_check
            .filter(|check| check.hands_twitch)
            .map(|_| context.item_record),
        cleared_equipment_slots,
        item_position_update: None,
        visual_effect,
        freed_item_record: Some(context.item_record),
        applied_turn_delay: context.movement_turn_delay_cost,
        accumulated_turn_delay: read_scroll_accumulated_turn_delay(
            context.actor_turn_delay_before,
            context.movement_turn_delay_cost,
        ),
        final_dos_return: READ_SCROLL_SUCCESS_DOS_RETURN,
    }
}

const fn read_scroll_hand_twitch_success_threshold(actor_combat_power_score: i16) -> u16 {
    (actor_combat_power_score as u16).wrapping_mul(READ_SCROLL_HAND_TWITCH_SCORE_MULTIPLIER)
}

const fn read_scroll_accumulated_turn_delay(
    actor_turn_delay_before: u16,
    applied_turn_delay: i16,
) -> u16 {
    actor_turn_delay_before.wrapping_add(applied_turn_delay as u16)
}

pub fn detach_carried_inventory_item(
    carried_inventory_head: &mut Option<usize>,
    item_records: &mut [CarriedInventoryItemRecord],
    actor_map_position: ActorMapPosition,
    selected_item_record: Option<usize>,
) -> DetachCarriedInventoryItemOutcome {
    let Some(selected_item_record) = selected_item_record else {
        return skipped_carried_inventory_detach_outcome(
            DetachCarriedInventoryItemDecision::MissingSelectedItem,
            *carried_inventory_head,
        );
    };

    if !carried_inventory_chain_contains(
        item_records,
        *carried_inventory_head,
        selected_item_record,
    ) {
        return skipped_carried_inventory_detach_outcome(
            DetachCarriedInventoryItemDecision::SelectedItemNotCarried {
                item_record: selected_item_record,
            },
            *carried_inventory_head,
        );
    }

    let mut positioned_item_records = vec![selected_item_record];
    if let Some(item) = item_records.get_mut(selected_item_record) {
        item.map_position = actor_map_position;
    }

    let visual_effect = Some(CarriedInventoryDetachVisualEffect {
        item_record: selected_item_record,
        visual_effect_code: CARRIED_INVENTORY_DETACH_VISUAL_EFFECT_CODE,
    });

    let detached_tail_record = carried_inventory_detach_tail(
        item_records,
        selected_item_record,
        actor_map_position,
        &mut positioned_item_records,
    );
    let previous_before_detached_chain =
        item_records[selected_item_record].previous_carried_item_record;
    let next_after_detached_chain = item_records[detached_tail_record].next_carried_item_record;

    if *carried_inventory_head == Some(selected_item_record) {
        *carried_inventory_head = next_after_detached_chain;
    }

    if let Some(previous) = previous_before_detached_chain {
        if let Some(previous_record) = item_records.get_mut(previous) {
            previous_record.next_carried_item_record = next_after_detached_chain;
        }
    }

    if let Some(next_after) = next_after_detached_chain {
        if let Some(next_record) = item_records.get_mut(next_after) {
            next_record.previous_carried_item_record = previous_before_detached_chain;
        }
    }

    item_records[detached_tail_record].next_carried_item_record = None;
    item_records[selected_item_record].previous_carried_item_record = None;

    DetachCarriedInventoryItemOutcome {
        decision: DetachCarriedInventoryItemDecision::Detached {
            detached_head_record: selected_item_record,
            detached_tail_record,
        },
        carried_inventory_head_after: *carried_inventory_head,
        previous_before_detached_chain,
        next_after_detached_chain,
        positioned_item_records,
        visual_effect,
        final_dos_return: CARRIED_INVENTORY_DETACH_MUTATED_DOS_RETURN,
    }
}

fn skipped_carried_inventory_detach_outcome(
    decision: DetachCarriedInventoryItemDecision,
    carried_inventory_head_after: Option<usize>,
) -> DetachCarriedInventoryItemOutcome {
    DetachCarriedInventoryItemOutcome {
        decision,
        carried_inventory_head_after,
        previous_before_detached_chain: None,
        next_after_detached_chain: None,
        positioned_item_records: Vec::new(),
        visual_effect: None,
        final_dos_return: CARRIED_INVENTORY_DETACH_SKIPPED_DOS_RETURN,
    }
}

fn carried_inventory_chain_contains(
    item_records: &[CarriedInventoryItemRecord],
    mut cursor: Option<usize>,
    selected_item_record: usize,
) -> bool {
    while let Some(item_record) = cursor {
        let Some(item) = item_records.get(item_record) else {
            return false;
        };
        if item_record == selected_item_record {
            return true;
        }

        cursor = item.next_carried_item_record;
    }

    false
}

fn carried_inventory_detach_tail(
    item_records: &mut [CarriedInventoryItemRecord],
    selected_item_record: usize,
    actor_map_position: ActorMapPosition,
    positioned_item_records: &mut Vec<usize>,
) -> usize {
    let mut tail = selected_item_record;
    if item_records[selected_item_record].descriptor_chain_flags
        & CARRIED_INVENTORY_DESCRIPTOR_EXTENDED_CHAIN_FLAG
        != 0
    {
        loop {
            let Some(next) = item_records[tail].next_carried_item_record else {
                break;
            };
            let Some(next_record) = item_records.get(next) else {
                break;
            };
            if next_record.inventory_flags & CARRIED_INVENTORY_SELECTION_SUPPRESSED_FLAG == 0 {
                break;
            }

            let mut next_in_span = next;
            loop {
                tail = next_in_span;
                item_records[tail].map_position = actor_map_position;
                positioned_item_records.push(tail);

                if item_records[tail].inventory_flags & CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG == 0
                {
                    break;
                }

                let Some(next) = item_records[tail].next_carried_item_record else {
                    return tail;
                };
                if item_records.get(next).is_none() {
                    return tail;
                }
                next_in_span = next;
            }
        }

        return tail;
    }

    while item_records[tail].inventory_flags & CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG != 0 {
        let Some(next) = item_records[tail].next_carried_item_record else {
            break;
        };
        if item_records.get(next).is_none() {
            break;
        }

        tail = next;
        item_records[tail].map_position = actor_map_position;
        positioned_item_records.push(tail);
    }

    tail
}

#[cfg(test)]
mod tests {
    use super::*;

    const SELECTED_ITEM_RECORD: usize = 7;
    const THROW_ACTOR_RECORD: usize = 5;
    const SELECTED_ZAP_ITEM_RECORD: usize = 11;
    const SELECTED_READ_ITEM_RECORD: usize = 17;
    const THROW_STACK_COUNT_EFFECT_RECORD: usize = 23;
    const ZAP_CHARGE_EFFECT_RECORD: usize = 13;
    const READ_STACK_COUNT_EFFECT_RECORD: usize = 19;
    const DETACHED_ITEM_RECORD: usize = 1;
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

    const fn throw_whole_item_context() -> ThrowWholeItemPreparationContext {
        ThrowWholeItemPreparationContext {
            actor_record: THROW_ACTOR_RECORD,
            item_record: SELECTED_ITEM_RECORD,
            right_hand_item_record: None,
            left_hand_item_record: None,
            actor_map_position: ActorMapPosition::new(12, 34),
            target_map_position: ActorMapPosition::new(40, 9),
            stack_count_effect: None,
            held_item_removal_blocked: false,
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 50,
            actor_turn_delay_before: 20,
            movement_turn_delay_cost: 7,
        }
    }

    const fn throw_stack_count_effect(remaining_count: u16) -> ThrowItemStackCountEffect {
        ThrowItemStackCountEffect {
            effect_record: THROW_STACK_COUNT_EFFECT_RECORD,
            remaining_count,
        }
    }

    const fn stackable_item(
        next_item_record: Option<usize>,
        previous_item_record: Option<usize>,
        child_effect_head_record: Option<usize>,
    ) -> StackableItemRecord {
        StackableItemRecord {
            next_item_record,
            previous_item_record,
            child_effect_head_record,
            item_kind: 0x1200,
            item_condition: 0x34,
            item_state: 0x56,
            quantity: 3,
            map_position: ActorMapPosition::new(12, 34),
            descriptor_item_index: 0x78,
            inventory_flags: 0x0090,
            descriptor_subcategory_index: 0x0a,
            descriptor_group_index: 0x0b,
        }
    }

    const fn stackable_item_child_effect(
        next_child_effect_record: Option<usize>,
        previous_child_effect_record: Option<usize>,
        effect_kind: u16,
    ) -> StackableItemChildEffectRecord {
        StackableItemChildEffectRecord {
            next_child_effect_record,
            previous_child_effect_record,
            effect_kind,
            callback_selector: 0x0102,
            effect_flags: 0x0304,
            effect_code: 0x0506,
            effect_parameter: 0x0708,
            effect_magnitude: 0x090a,
        }
    }

    const fn selected_zap_item(
        charge_effect: Option<ZapItemChargeEffect>,
    ) -> ZapCommandHeldItemSelection {
        ZapCommandHeldItemSelection::Selected {
            item_record: SELECTED_ZAP_ITEM_RECORD,
            charge_effect,
        }
    }

    const fn zap_charge_effect(remaining_charges: u16) -> ZapItemChargeEffect {
        ZapItemChargeEffect {
            effect_record: ZAP_CHARGE_EFFECT_RECORD,
            remaining_charges,
        }
    }

    const fn zap_context() -> ZapCommandEntryContext {
        ZapCommandEntryContext {
            actor_is_current: false,
            actor_command_flags: 0,
            confusion_effect_present: false,
            equipment_block_present: true,
            held_item_selection: ZapCommandHeldItemSelection::NoItemSelected,
            actor_turn_delay_before: 20,
            movement_turn_delay_cost: 7,
        }
    }

    const fn read_context() -> ReadCommandEntryContext {
        ReadCommandEntryContext {
            actor_command_flags: 0,
            map_tile_visibility_score: 80,
            actor_vision_score: 30,
            equipment_block_present: true,
            item_selection: ReadCommandItemSelection::NoApplicableReadableItems,
        }
    }

    const fn read_scroll_context() -> ReadScrollBodyContext {
        ReadScrollBodyContext {
            item_record: SELECTED_READ_ITEM_RECORD,
            right_hand_item_record: None,
            left_hand_item_record: None,
            actor_map_position: ActorMapPosition::new(12, 34),
            stack_count_effect: None,
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 50,
            actor_turn_delay_before: 20,
            movement_turn_delay_cost: 7,
        }
    }

    const fn read_scroll_stack_count_effect(remaining_count: u16) -> ReadScrollStackCountEffect {
        ReadScrollStackCountEffect {
            effect_record: READ_STACK_COUNT_EFFECT_RECORD,
            remaining_count,
        }
    }

    const fn carried_inventory_item(
        next_carried_item_record: Option<usize>,
        previous_carried_item_record: Option<usize>,
        inventory_flags: u16,
        descriptor_chain_flags: u16,
    ) -> CarriedInventoryItemRecord {
        CarriedInventoryItemRecord {
            next_carried_item_record,
            previous_carried_item_record,
            inventory_flags,
            descriptor_chain_flags,
            map_position: ActorMapPosition::new(0, 0),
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

    #[test]
    fn throw_whole_item_preparation_exposes_original_effect_codes() {
        assert_eq!(THROW_ITEM_STACK_COUNT_EFFECT_CODE, 0x000a);
        assert_eq!(THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE, 0x03eb);
        assert_eq!(THROW_PROJECTILE_VISUAL_EFFECT_CODE, 0x03ee);
        assert_eq!(THROW_HAND_TWITCH_ROLL_LIMIT, 100);
        assert_eq!(THROW_HAND_TWITCH_SCORE_MULTIPLIER, 6);
        assert_eq!(THROW_COMMAND_SUCCESS_DOS_RETURN, 1);
    }

    #[test]
    fn throw_whole_item_preparation_reports_message_text() {
        assert_eq!(
            ThrowCommandMessage::ThrowAborted.text(),
            Some(THROW_COMMAND_ABORTED_MESSAGE)
        );
        assert_eq!(
            ThrowCommandMessage::NothingThrown.text(),
            Some(THROW_COMMAND_NOTHING_THROWN_MESSAGE)
        );
        assert_eq!(
            ThrowCommandMessage::NoHands.text(),
            Some(ITEM_ACTION_NO_HANDS_MESSAGE)
        );
        assert_eq!(
            ThrowCommandMessage::HandsTwitch.text(),
            Some(THROW_COMMAND_HANDS_TWITCH_MESSAGE)
        );
        assert_eq!(
            ThrowCommandMessage::NiceToss.text(),
            Some(THROW_COMMAND_NICE_TOSS_MESSAGE)
        );
    }

    #[test]
    fn throw_whole_item_preparation_defers_multi_stack_split() {
        let outcome = plan_throw_whole_item_preparation(ThrowWholeItemPreparationContext {
            stack_count_effect: Some(throw_stack_count_effect(3)),
            right_hand_item_record: Some(SELECTED_ITEM_RECORD),
            ..throw_whole_item_context()
        });

        assert_eq!(
            outcome,
            ThrowWholeItemPreparationOutcome {
                decision: ThrowWholeItemPreparationDecision::SplitStackBeforeThrow {
                    item_record: SELECTED_ITEM_RECORD,
                    effect_record: THROW_STACK_COUNT_EFFECT_RECORD,
                },
                held_item_removal_visual_check: Some(ThrowHeldItemRemovalVisualCheck {
                    item_record: SELECTED_ITEM_RECORD,
                    slot: ThrowEquipmentSlot::RightHand,
                    visual_effect_code: THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE,
                    blocked: false,
                }),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: vec![],
                item_position_update: None,
                messages: vec![],
                projectile_visual_effect: None,
                projectile_call: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn throw_whole_item_preparation_held_visual_block_consumes_full_turn() {
        let outcome = plan_throw_whole_item_preparation(ThrowWholeItemPreparationContext {
            right_hand_item_record: Some(SELECTED_ITEM_RECORD),
            held_item_removal_blocked: true,
            actor_turn_delay_before: 0xfffe,
            movement_turn_delay_cost: 7,
            ..throw_whole_item_context()
        });

        assert_eq!(
            outcome,
            ThrowWholeItemPreparationOutcome {
                decision: ThrowWholeItemPreparationDecision::HeldItemRemovalBlocked {
                    item_record: SELECTED_ITEM_RECORD,
                    slot: ThrowEquipmentSlot::RightHand,
                },
                held_item_removal_visual_check: Some(ThrowHeldItemRemovalVisualCheck {
                    item_record: SELECTED_ITEM_RECORD,
                    slot: ThrowEquipmentSlot::RightHand,
                    visual_effect_code: THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE,
                    blocked: true,
                }),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: vec![],
                item_position_update: None,
                messages: vec![],
                projectile_visual_effect: None,
                projectile_call: None,
                applied_turn_delay: Some(7),
                accumulated_turn_delay: Some(5),
                final_dos_return: Some(THROW_COMMAND_SUCCESS_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_whole_item_preparation_clears_held_slots_and_plans_projectile() {
        let outcome = plan_throw_whole_item_preparation(ThrowWholeItemPreparationContext {
            right_hand_item_record: Some(SELECTED_ITEM_RECORD),
            left_hand_item_record: Some(SELECTED_ITEM_RECORD),
            stack_count_effect: Some(throw_stack_count_effect(1)),
            actor_turn_delay_before: 20,
            movement_turn_delay_cost: 7,
            ..throw_whole_item_context()
        });

        assert_eq!(
            outcome,
            ThrowWholeItemPreparationOutcome {
                decision: ThrowWholeItemPreparationDecision::ThrowWholeItem {
                    item_record: SELECTED_ITEM_RECORD,
                },
                held_item_removal_visual_check: Some(ThrowHeldItemRemovalVisualCheck {
                    item_record: SELECTED_ITEM_RECORD,
                    slot: ThrowEquipmentSlot::RightHand,
                    visual_effect_code: THROW_HELD_ITEM_REMOVAL_VISUAL_EFFECT_CODE,
                    blocked: false,
                }),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: vec![
                    ThrowEquipmentSlot::RightHand,
                    ThrowEquipmentSlot::LeftHand,
                ],
                item_position_update: Some(ThrowItemPositionUpdate {
                    item_record: SELECTED_ITEM_RECORD,
                    position: ActorMapPosition::new(12, 34),
                }),
                messages: vec![ThrowCommandMessage::NiceToss],
                projectile_visual_effect: Some(ThrowProjectileVisualEffectPlan {
                    item_record: SELECTED_ITEM_RECORD,
                    visual_effect_code: THROW_PROJECTILE_VISUAL_EFFECT_CODE,
                }),
                projectile_call: Some(ThrowProjectileCallPlan {
                    actor_record: THROW_ACTOR_RECORD,
                    item_record: SELECTED_ITEM_RECORD,
                    target_position: ActorMapPosition::new(40, 9),
                }),
                applied_turn_delay: Some(4),
                accumulated_turn_delay: Some(24),
                final_dos_return: Some(THROW_COMMAND_SUCCESS_DOS_RETURN),
            }
        );
    }

    #[test]
    fn throw_whole_item_preparation_pack_item_can_twitch_and_detach() {
        let outcome = plan_throw_whole_item_preparation(ThrowWholeItemPreparationContext {
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 61,
            ..throw_whole_item_context()
        });

        assert_eq!(
            outcome.hand_twitch_check,
            Some(ThrowHandTwitchCheck {
                roll_1_to_100: 61,
                success_threshold: 60,
                hands_twitch: true,
            })
        );
        assert_eq!(
            outcome.hand_twitch_carried_item_detach_request,
            Some(SELECTED_ITEM_RECORD)
        );
        assert_eq!(
            outcome.messages,
            vec![
                ThrowCommandMessage::HandsTwitch,
                ThrowCommandMessage::NiceToss
            ]
        );
        assert_eq!(outcome.cleared_equipment_slots, vec![]);
        assert_eq!(
            outcome.item_position_update,
            Some(ThrowItemPositionUpdate {
                item_record: SELECTED_ITEM_RECORD,
                position: ActorMapPosition::new(12, 34),
            })
        );
        assert_eq!(outcome.applied_turn_delay, Some(4));
    }

    #[test]
    fn throw_whole_item_preparation_pack_item_can_throw_without_twitching() {
        let outcome = plan_throw_whole_item_preparation(ThrowWholeItemPreparationContext {
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 60,
            ..throw_whole_item_context()
        });

        assert_eq!(
            outcome.hand_twitch_check,
            Some(ThrowHandTwitchCheck {
                roll_1_to_100: 60,
                success_threshold: 60,
                hands_twitch: false,
            })
        );
        assert_eq!(outcome.hand_twitch_carried_item_detach_request, None);
        assert_eq!(outcome.messages, vec![ThrowCommandMessage::NiceToss]);
    }

    #[test]
    fn stackable_item_clone_copies_item_fields_but_clears_item_links() {
        let mut items = vec![stackable_item(Some(1), Some(2), None)];
        let mut effects = Vec::new();

        let outcome = clone_stackable_item_record(&mut items, &mut effects, 0).unwrap();

        assert_eq!(
            outcome,
            StackableItemCloneOutcome {
                source_item_record: 0,
                cloned_item_record: 1,
                cloned_child_effect_records: vec![],
                stopped_at_invalid_child_link: None,
            }
        );
        assert_eq!(items.len(), 2);
        assert_eq!(items[0].next_item_record, Some(1));
        assert_eq!(items[0].previous_item_record, Some(2));
        assert_eq!(
            items[1],
            StackableItemRecord {
                next_item_record: None,
                previous_item_record: None,
                child_effect_head_record: None,
                item_kind: 0x1200,
                item_condition: 0x34,
                item_state: 0x56,
                quantity: 3,
                map_position: ActorMapPosition::new(12, 34),
                descriptor_item_index: 0x78,
                inventory_flags: 0x0090,
                descriptor_subcategory_index: 0x0a,
                descriptor_group_index: 0x0b,
            }
        );
    }

    #[test]
    fn stackable_item_clone_copies_child_effect_chain_by_prepending_clones() {
        let mut items = vec![stackable_item(None, None, Some(0))];
        let mut effects = vec![
            StackableItemChildEffectRecord {
                callback_selector: 0x1111,
                effect_flags: 0x2222,
                effect_code: 0x3333,
                effect_parameter: 0x4444,
                effect_magnitude: 0x5555,
                ..stackable_item_child_effect(Some(1), None, 0x1000)
            },
            StackableItemChildEffectRecord {
                callback_selector: 0xaaaa,
                effect_flags: 0xbbbb,
                effect_code: 0xcccc,
                effect_parameter: 0xdddd,
                effect_magnitude: 0xeeee,
                ..stackable_item_child_effect(None, Some(0), 0x2000)
            },
        ];

        let outcome = clone_stackable_item_record(&mut items, &mut effects, 0).unwrap();

        assert_eq!(
            outcome,
            StackableItemCloneOutcome {
                source_item_record: 0,
                cloned_item_record: 1,
                cloned_child_effect_records: vec![2, 3],
                stopped_at_invalid_child_link: None,
            }
        );
        assert_eq!(items[1].child_effect_head_record, Some(3));
        assert_eq!(
            effects[2],
            StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: Some(3),
                effect_kind: 0x1000,
                callback_selector: 0x1111,
                effect_flags: 0x2222,
                effect_code: 0x3333,
                effect_parameter: 0x4444,
                effect_magnitude: 0x5555,
            }
        );
        assert_eq!(
            effects[3],
            StackableItemChildEffectRecord {
                next_child_effect_record: Some(2),
                previous_child_effect_record: None,
                effect_kind: 0x2000,
                callback_selector: 0xaaaa,
                effect_flags: 0xbbbb,
                effect_code: 0xcccc,
                effect_parameter: 0xdddd,
                effect_magnitude: 0xeeee,
            }
        );
        assert_eq!(effects[0].next_child_effect_record, Some(1));
        assert_eq!(effects[1].previous_child_effect_record, Some(0));
    }

    #[test]
    fn stackable_item_clone_reports_invalid_child_link_after_cloning_valid_prefix() {
        let mut items = vec![stackable_item(None, None, Some(0))];
        let mut effects = vec![stackable_item_child_effect(Some(99), None, 0x1000)];

        let outcome = clone_stackable_item_record(&mut items, &mut effects, 0).unwrap();

        assert_eq!(
            outcome,
            StackableItemCloneOutcome {
                source_item_record: 0,
                cloned_item_record: 1,
                cloned_child_effect_records: vec![1],
                stopped_at_invalid_child_link: Some(99),
            }
        );
        assert_eq!(items[1].child_effect_head_record, Some(1));
        assert_eq!(effects[1].next_child_effect_record, None);
        assert_eq!(effects[1].previous_child_effect_record, None);
    }

    #[test]
    fn stackable_item_clone_skips_missing_source_item() {
        let mut items = vec![stackable_item(None, None, None)];
        let mut effects = Vec::new();

        assert_eq!(
            clone_stackable_item_record(&mut items, &mut effects, 99),
            None
        );
        assert_eq!(items.len(), 1);
        assert!(effects.is_empty());
    }

    const fn throw_split_context() -> ThrowSplitStackContext {
        ThrowSplitStackContext {
            actor_record: 5,
            source_item_record: 0,
            source_stack_count_effect_record: 0,
            actor_map_position: ActorMapPosition::new(7, 9),
            target_map_position: ActorMapPosition::new(20, 25),
            actor_turn_delay_before: 100,
            movement_turn_delay_cost: 6,
        }
    }

    #[test]
    fn throw_split_stack_decrements_original_and_detaches_clone_stack_effect() {
        // Stack-count effect heads the source chain, so its clone lands at the
        // tail of the reversed clone chain (not the clone child head).
        let mut items = vec![stackable_item(None, None, Some(0))];
        let mut effects = vec![
            StackableItemChildEffectRecord {
                effect_magnitude: 3,
                ..stackable_item_child_effect(Some(1), None, THROW_ITEM_STACK_COUNT_EFFECT_CODE)
            },
            stackable_item_child_effect(None, Some(0), 0x00c0),
        ];

        let outcome = throw_split_stackable_item(&mut items, &mut effects, throw_split_context())
            .expect("split should succeed");

        assert_eq!(
            outcome,
            ThrowSplitStackOutcome {
                source_stack_remaining_count_after: 2,
                cloned_item_record: 1,
                cloned_stack_count_effect_removal: Some(ThrowClonedStackCountEffectRemoval {
                    cloned_effect_record: 2,
                    was_cloned_child_head: false,
                }),
                item_position_update: ThrowItemPositionUpdate {
                    item_record: 1,
                    position: ActorMapPosition::new(7, 9),
                },
                messages: vec![ThrowCommandMessage::NiceToss],
                projectile_visual_effect: ThrowProjectileVisualEffectPlan {
                    item_record: 0,
                    visual_effect_code: THROW_PROJECTILE_VISUAL_EFFECT_CODE,
                },
                projectile_call: ThrowProjectileCallPlan {
                    actor_record: 5,
                    item_record: 1,
                    target_position: ActorMapPosition::new(20, 25),
                },
                applied_turn_delay: 4,
                accumulated_turn_delay: 104,
                final_dos_return: THROW_COMMAND_SUCCESS_DOS_RETURN,
            }
        );

        // Original stack decremented but its chain untouched.
        assert_eq!(effects[0].effect_magnitude, 2);
        assert_eq!(effects[0].next_child_effect_record, Some(1));
        assert_eq!(effects[1].previous_child_effect_record, Some(0));
        assert_eq!(items[0].child_effect_head_record, Some(0));

        // Clone moved to the actor position; its stack-count effect detached.
        assert_eq!(items[1].map_position, ActorMapPosition::new(7, 9));
        assert_eq!(items[1].child_effect_head_record, Some(3));
        assert_eq!(effects[3].next_child_effect_record, None);
        assert_eq!(effects[2].next_child_effect_record, None);
        assert_eq!(effects[2].previous_child_effect_record, None);
    }

    #[test]
    fn throw_split_stack_advances_clone_head_when_stack_effect_is_head() {
        // Stack-count effect is last in source order, so its clone becomes the
        // clone child head and the head-advance path runs.
        let mut items = vec![stackable_item(None, None, Some(0))];
        let mut effects = vec![
            stackable_item_child_effect(Some(1), None, 0x00c0),
            StackableItemChildEffectRecord {
                effect_magnitude: 5,
                ..stackable_item_child_effect(None, Some(0), THROW_ITEM_STACK_COUNT_EFFECT_CODE)
            },
        ];

        let outcome = throw_split_stackable_item(
            &mut items,
            &mut effects,
            ThrowSplitStackContext {
                source_stack_count_effect_record: 1,
                ..throw_split_context()
            },
        )
        .expect("split should succeed");

        assert_eq!(outcome.source_stack_remaining_count_after, 4);
        assert_eq!(
            outcome.cloned_stack_count_effect_removal,
            Some(ThrowClonedStackCountEffectRemoval {
                cloned_effect_record: 3,
                was_cloned_child_head: true,
            })
        );
        assert_eq!(effects[1].effect_magnitude, 4);
        // Clone child head advanced past the removed stack-count effect.
        assert_eq!(items[1].child_effect_head_record, Some(2));
        assert_eq!(effects[2].previous_child_effect_record, None);
        assert_eq!(effects[3].next_child_effect_record, None);
        assert_eq!(effects[3].previous_child_effect_record, None);
    }

    #[test]
    fn throw_split_stack_skips_missing_records() {
        let mut items = vec![stackable_item(None, None, None)];
        let mut effects = vec![stackable_item_child_effect(None, None, 0x00c0)];

        assert_eq!(
            throw_split_stackable_item(
                &mut items,
                &mut effects,
                ThrowSplitStackContext {
                    source_stack_count_effect_record: 99,
                    ..throw_split_context()
                },
            ),
            None
        );

        assert_eq!(
            throw_split_stackable_item(
                &mut items,
                &mut effects,
                ThrowSplitStackContext {
                    source_item_record: 99,
                    ..throw_split_context()
                },
            ),
            None
        );
    }

    fn loadout_slots(
        entries: &[(bool, Option<usize>)],
    ) -> [LoadoutItemSelectionSlot; LOADOUT_ITEM_SLOT_COUNT] {
        let mut slots = [LoadoutItemSelectionSlot {
            selectable: false,
            item_record: None,
        }; LOADOUT_ITEM_SLOT_COUNT];
        for (slot, &(selectable, item_record)) in entries.iter().enumerate() {
            slots[slot] = LoadoutItemSelectionSlot {
                selectable,
                item_record,
            };
        }
        slots
    }

    #[test]
    fn loadout_category_slot_offset_maps_bits_to_slots() {
        assert_eq!(loadout_category_slot_offset(0), Some(0x0a));
        assert_eq!(loadout_category_slot_offset(3), Some(4));
        assert_eq!(loadout_category_slot_offset(9), Some(3));
        assert_eq!(loadout_category_slot_offset(10), None);
    }

    #[test]
    fn plan_empty_loadout_slot_for_descriptor_categories_matches_14e65() {
        assert_eq!(
            plan_empty_loadout_slot_for_descriptor_categories(0, |_| true),
            EmptyLoadoutSlotSearch::NoneFound
        );
        assert_eq!(
            plan_empty_loadout_slot_for_descriptor_categories(0x0002, |_| false),
            EmptyLoadoutSlotSearch::EmptySlot { slot_offset: 0x0e }
        );
        assert_eq!(
            plan_empty_loadout_slot_for_descriptor_categories(0x0002, |_| true),
            EmptyLoadoutSlotSearch::OccupiedWithoutChain
        );
        // Bit 0 primary slot 0xa occupied → chain index 0xa → slot 0xb.
        assert_eq!(
            plan_empty_loadout_slot_for_descriptor_categories(0x0001, |slot| slot == 0x0a),
            EmptyLoadoutSlotSearch::EmptySlot { slot_offset: 0x0b }
        );
    }

    #[test]
    fn descriptor_category_mask_reads_field_1d() {
        // 33-byte record with 0x047e at +0x1d (the sample record's category mask).
        let mut record = [0u8; DESCRIPTOR_RECORD_SIZE];
        record[descriptor_offsets::CATEGORY_MASK] = 0x7e;
        record[descriptor_offsets::CATEGORY_MASK + 1] = 0x04;
        assert_eq!(descriptor_category_mask(&record), 0x047e);
        // Feeds the bit iteration: 0x047e & 0x3ff = 0x07e -> bits 1..=6.
        assert_eq!(
            descriptor_category_set_bits(descriptor_category_mask(&record)),
            vec![1, 2, 3, 4, 5, 6]
        );
    }

    #[test]
    fn descriptor_category_set_bits_masks_low_ten_bits() {
        // bits 0, 2, 9 set (0x205); bit 10 (0x400) masked off.
        let word = 0x0205 | 0x0400;
        assert_eq!(descriptor_category_set_bits(word), vec![0, 2, 9]);
        assert_eq!(descriptor_category_set_bits(0), Vec::<u16>::new());
        // 0x400 alone (bit 10) is masked out.
        assert_eq!(descriptor_category_set_bits(0x0400), Vec::<u16>::new());
    }

    #[test]
    fn hand_item_command_entry_gates_on_hands_and_status() {
        assert_eq!(
            plan_hand_item_command_entry(false, 0),
            HandItemCommandEntryDecision::NoHands
        );
        assert_eq!(
            plan_hand_item_command_entry(true, HAND_ITEM_COMMAND_STATUS_FLAG),
            HandItemCommandEntryDecision::BlockedByStatus
        );
        assert_eq!(
            plan_hand_item_command_entry(true, 0),
            HandItemCommandEntryDecision::Continue
        );
    }

    #[test]
    fn loadout_item_matches_filter_no_filter_or_shared_bit() {
        // No filter -> always included.
        assert!(loadout_item_matches_filter(0x0000, 0));
        assert!(loadout_item_matches_filter(0x00f0, 0));
        // Shared bit -> included.
        assert!(loadout_item_matches_filter(0b0110, 0b0100));
        // No shared bit -> excluded.
        assert!(!loadout_item_matches_filter(0b0010, 0b0100));
    }

    #[test]
    fn loadout_item_selection_reports_missing_loadout_block() {
        let outcome = plan_loadout_item_selection(LoadoutItemSelectionContext {
            loadout_block_present: false,
            slots: loadout_slots(&[(true, Some(7))]),
            menu_selection: LoadoutItemMenuSelection::Selected { item_record: 7 },
        });

        assert_eq!(
            outcome,
            LoadoutItemSelectionOutcome {
                decision: LoadoutItemSelectionDecision::NoLoadoutBlock,
                appended_slot_options: vec![],
                dos_return: LOADOUT_ITEM_SELECTION_SENTINEL,
            }
        );
    }

    #[test]
    fn loadout_item_selection_appends_only_occupied_selectable_slots() {
        // slot 0: selectable+occupied (appended), slot 1: selectable+empty (skip),
        // slot 2: non-selectable+occupied (skip), slot 3: selectable+occupied.
        let outcome = plan_loadout_item_selection(LoadoutItemSelectionContext {
            loadout_block_present: true,
            slots: loadout_slots(&[
                (true, Some(10)),
                (true, None),
                (false, Some(20)),
                (true, Some(30)),
            ]),
            menu_selection: LoadoutItemMenuSelection::Selected { item_record: 30 },
        });

        assert_eq!(outcome.appended_slot_options, vec![0, 3]);
        assert_eq!(
            outcome.decision,
            LoadoutItemSelectionDecision::Selected { slot_index: 3 }
        );
        assert_eq!(outcome.dos_return, 3);
    }

    #[test]
    fn loadout_item_selection_reports_empty_menu() {
        let outcome = plan_loadout_item_selection(LoadoutItemSelectionContext {
            loadout_block_present: true,
            slots: loadout_slots(&[(false, Some(1)), (true, None)]),
            menu_selection: LoadoutItemMenuSelection::Cancelled,
        });

        assert_eq!(
            outcome.decision,
            LoadoutItemSelectionDecision::NoSelectableItems
        );
        assert_eq!(outcome.appended_slot_options, vec![]);
        assert_eq!(outcome.dos_return, LOADOUT_ITEM_SELECTION_SENTINEL);
    }

    #[test]
    fn loadout_item_selection_handles_cancel_and_missing_selection() {
        let cancelled = plan_loadout_item_selection(LoadoutItemSelectionContext {
            loadout_block_present: true,
            slots: loadout_slots(&[(true, Some(5))]),
            menu_selection: LoadoutItemMenuSelection::Cancelled,
        });
        assert_eq!(
            cancelled.decision,
            LoadoutItemSelectionDecision::SelectionCancelled
        );
        assert_eq!(cancelled.appended_slot_options, vec![0]);
        assert_eq!(cancelled.dos_return, LOADOUT_ITEM_SELECTION_SENTINEL);

        let missing = plan_loadout_item_selection(LoadoutItemSelectionContext {
            loadout_block_present: true,
            slots: loadout_slots(&[(true, Some(5))]),
            menu_selection: LoadoutItemMenuSelection::Selected { item_record: 999 },
        });
        assert_eq!(
            missing.decision,
            LoadoutItemSelectionDecision::SelectionNotInSlots
        );
        assert_eq!(missing.dos_return, LOADOUT_ITEM_SELECTION_SENTINEL);
    }

    const fn carried_item(flags: u16, next: Option<usize>) -> CarriedInventoryMenuItem {
        CarriedInventoryMenuItem {
            flags,
            next_item_record: next,
        }
    }

    #[test]
    fn carried_inventory_menu_reports_empty_list() {
        let outcome = plan_carried_inventory_menu(CarriedInventoryMenuContext {
            carried_inventory_head: None,
            items: &[carried_item(0, None)],
            menu_selection: CarriedInventoryMenuSelection::Cancelled,
        });

        assert_eq!(
            outcome,
            CarriedInventoryMenuOutcome {
                decision: CarriedInventoryMenuDecision::Empty,
                appended_item_records: vec![],
                dos_return: 0,
            }
        );
    }

    #[test]
    fn carried_inventory_menu_appends_visible_items_and_prompts() {
        let items = [carried_item(0, Some(1)), carried_item(0, None)];
        let outcome = plan_carried_inventory_menu(CarriedInventoryMenuContext {
            carried_inventory_head: Some(0),
            items: &items,
            menu_selection: CarriedInventoryMenuSelection::Selected { item_record: 1 },
        });

        assert_eq!(outcome.appended_item_records, vec![0, 1]);
        assert_eq!(
            outcome.decision,
            CarriedInventoryMenuDecision::Prompted {
                selected_item_record: Some(1),
            }
        );
        assert_eq!(outcome.dos_return, 0);
    }

    #[test]
    fn carried_inventory_menu_skips_hidden_items() {
        let items = [
            carried_item(CARRIED_INVENTORY_MENU_HIDDEN_FLAG, Some(1)),
            carried_item(0, None),
        ];
        let outcome = plan_carried_inventory_menu(CarriedInventoryMenuContext {
            carried_inventory_head: Some(0),
            items: &items,
            menu_selection: CarriedInventoryMenuSelection::Cancelled,
        });

        assert_eq!(outcome.appended_item_records, vec![1]);
        assert_eq!(
            outcome.decision,
            CarriedInventoryMenuDecision::Prompted {
                selected_item_record: None,
            }
        );
    }

    #[test]
    fn carried_inventory_menu_swallows_continuation_runs() {
        // A(0) -> B(cont) -> C(cont) -> D(0): the DOS inner loop follows the
        // continuation run from B, lands past D, and swallows D.
        let items = [
            carried_item(0, Some(1)),
            carried_item(CARRIED_INVENTORY_MENU_CONTINUATION_FLAG, Some(2)),
            carried_item(CARRIED_INVENTORY_MENU_CONTINUATION_FLAG, Some(3)),
            carried_item(0, None),
        ];
        let outcome = plan_carried_inventory_menu(CarriedInventoryMenuContext {
            carried_inventory_head: Some(0),
            items: &items,
            menu_selection: CarriedInventoryMenuSelection::Cancelled,
        });

        assert_eq!(outcome.appended_item_records, vec![0, 1]);
    }

    #[test]
    fn carried_inventory_menu_empty_when_only_hidden_items() {
        let items = [carried_item(CARRIED_INVENTORY_MENU_HIDDEN_FLAG, None)];
        let outcome = plan_carried_inventory_menu(CarriedInventoryMenuContext {
            carried_inventory_head: Some(0),
            items: &items,
            menu_selection: CarriedInventoryMenuSelection::Selected { item_record: 0 },
        });

        assert_eq!(outcome.decision, CarriedInventoryMenuDecision::Empty);
        assert_eq!(outcome.appended_item_records, vec![]);
    }

    fn marked_item(next: Option<usize>, inventory_flags: u16) -> StackableItemRecord {
        StackableItemRecord {
            inventory_flags,
            ..stackable_item(next, None, None)
        }
    }

    fn no_loadout_heads() -> [Option<usize>; LOADOUT_ITEM_SLOT_COUNT] {
        [None; LOADOUT_ITEM_SLOT_COUNT]
    }

    #[test]
    fn clear_owned_item_marks_clears_bit_across_carried_and_loadout() {
        let mut items = vec![
            marked_item(Some(1), 0x0090 | ITEM_INVENTORY_MARK_FLAG),
            marked_item(None, 0x0001 | ITEM_INVENTORY_MARK_FLAG),
            marked_item(None, 0x0080 | ITEM_INVENTORY_MARK_FLAG),
        ];
        let mut slots = no_loadout_heads();
        slots[3] = Some(2);

        let cleared = clear_owned_item_inventory_marks(&mut items, Some(0), &slots);

        // Carried chain first (0 -> 1), then loadout slot 3's item (2).
        assert_eq!(cleared, vec![0, 1, 2]);
        assert_eq!(items[0].inventory_flags, 0x0090);
        assert_eq!(items[1].inventory_flags, 0x0001);
        assert_eq!(items[2].inventory_flags, 0x0080);
    }

    #[test]
    fn clear_owned_item_marks_stops_on_invalid_pointer() {
        let mut items = vec![marked_item(Some(99), ITEM_INVENTORY_MARK_FLAG)];

        let cleared = clear_owned_item_inventory_marks(&mut items, Some(0), &no_loadout_heads());

        assert_eq!(cleared, vec![0]);
        assert_eq!(items[0].inventory_flags, 0x0000);
    }

    #[test]
    fn clear_owned_item_marks_handles_no_owned_items() {
        let mut items = vec![marked_item(None, ITEM_INVENTORY_MARK_FLAG)];

        let cleared = clear_owned_item_inventory_marks(&mut items, None, &no_loadout_heads());

        assert_eq!(cleared, Vec::<usize>::new());
        // Untouched: no chain referenced it.
        assert_eq!(items[0].inventory_flags, ITEM_INVENTORY_MARK_FLAG);
    }

    #[test]
    fn actor_item_removal_handles_hands_and_carried() {
        // In neither hand -> carried detach.
        assert_eq!(
            plan_actor_item_removal(false, false, false, false, 100, 6),
            ActorItemRemovalOutcome::CarriedInventoryDetach
        );
        // In right hand, not blocked -> right cleared.
        assert_eq!(
            plan_actor_item_removal(true, false, false, false, 100, 6),
            ActorItemRemovalOutcome::HandSlotsCleared {
                cleared: vec![ThrowEquipmentSlot::RightHand],
            }
        );
        // In both hands, not blocked -> both cleared.
        assert_eq!(
            plan_actor_item_removal(true, true, false, false, 100, 6),
            ActorItemRemovalOutcome::HandSlotsCleared {
                cleared: vec![ThrowEquipmentSlot::RightHand, ThrowEquipmentSlot::LeftHand],
            }
        );
        // In right hand, blocked -> charge delay, return 1 (not cleared).
        assert_eq!(
            plan_actor_item_removal(true, false, true, false, 100, 6),
            ActorItemRemovalOutcome::HandRemovalBlocked {
                blocked_slot: ThrowEquipmentSlot::RightHand,
                turn_delay_cost: 6,
                accumulated_turn_delay: 106,
            }
        );
        // In left hand only, blocked -> charge delay for left.
        assert_eq!(
            plan_actor_item_removal(false, true, false, true, 100, 6),
            ActorItemRemovalOutcome::HandRemovalBlocked {
                blocked_slot: ThrowEquipmentSlot::LeftHand,
                turn_delay_cost: 6,
                accumulated_turn_delay: 106,
            }
        );
    }

    #[test]
    fn transient_effect_application_gates_on_hidden_flag() {
        assert_eq!(
            plan_transient_effect_application(LINKED_ENTITY_HIDDEN_FLAG, 7, 3, 0x40),
            TransientEffectApplicationDecision::HiddenNoOp
        );
        assert_eq!(
            plan_transient_effect_application(0, 7, 3, 0x40),
            TransientEffectApplicationDecision::Apply {
                effect_kind: 0x40,
                effect_param: 7,
                target_record: 3,
            }
        );
    }

    #[test]
    fn linked_entity_placement_gates_on_hidden_flag() {
        // No linked entity -> nothing.
        assert_eq!(
            plan_linked_entity_placement(None, 0, ActorMapPosition::new(5, 6), 3),
            None
        );
        // Hidden flag set -> nothing.
        assert_eq!(
            plan_linked_entity_placement(
                Some(4),
                LINKED_ENTITY_HIDDEN_FLAG,
                ActorMapPosition::new(5, 6),
                3
            ),
            None
        );
        // Visible -> placement plan.
        assert_eq!(
            plan_linked_entity_placement(Some(4), 0, ActorMapPosition::new(5, 6), 3),
            Some(LinkedEntityPlacementPlan {
                entity_record: 4,
                position: ActorMapPosition::new(5, 6),
                extra_byte: 3,
            })
        );
    }

    #[test]
    fn find_effect_by_descriptor_field_15_matches_kind() {
        let effects = vec![
            stackable_item_child_effect(Some(1), None, 0x0011),
            stackable_item_child_effect(None, None, 0x0022),
        ];
        // Descriptor with FIELD_15 = 0x22 -> should find effect [1].
        let mut descriptor = [0u8; DESCRIPTOR_RECORD_SIZE];
        descriptor[descriptor_offsets::FIELD_15] = 0x22;
        assert_eq!(
            find_effect_by_descriptor_field_15(&effects, Some(0), &descriptor),
            Some(1)
        );
        // FIELD_15 = 0x99 -> no matching effect.
        descriptor[descriptor_offsets::FIELD_15] = 0x99;
        assert_eq!(
            find_effect_by_descriptor_field_15(&effects, Some(0), &descriptor),
            None
        );
    }

    #[test]
    fn total_effect_magnitude_sums_actor_and_loadout_items() {
        // Effects: actor's own list [0], and two loadout items' child lists [1],[2].
        let effects = vec![
            StackableItemChildEffectRecord {
                effect_magnitude: 5,
                ..stackable_item_child_effect(None, None, 0x0030)
            },
            StackableItemChildEffectRecord {
                effect_magnitude: 7,
                ..stackable_item_child_effect(None, None, 0x0030)
            },
            StackableItemChildEffectRecord {
                effect_magnitude: 100,
                ..stackable_item_child_effect(None, None, 0x0099) // other kind
            },
        ];
        // Two loadout items chained: item0 (child effect 1), item1 (child effect 2).
        let items = vec![
            StackableItemRecord {
                child_effect_head_record: Some(1),
                ..stackable_item(Some(1), None, Some(1))
            },
            StackableItemRecord {
                child_effect_head_record: Some(2),
                ..stackable_item(None, Some(0), Some(2))
            },
        ];

        // Kind 0x30: actor effect 0 (5) + item0 effect 1 (7) + item1 effect 2 (kind
        // 0x99, ignored) = 12.
        let total = total_effect_magnitude_of_kind(&effects, &items, Some(0), Some(0), 0x0030);
        assert_eq!(total, 12);
    }

    #[test]
    fn periodic_drain_scales_and_depletes() {
        // stat 100 * magnitude 50 = 5000 / 1000 = 5 damage; pool 20 -> 15.
        assert_eq!(
            plan_periodic_drain(100, 50, 20),
            PeriodicDrainOutcome {
                damage: 5,
                pool_after: 15,
                depleted: false,
            }
        );
        // stat 100 * magnitude 250 = 25000 / 1000 = 25 damage; pool 20 -> -5, depleted.
        assert_eq!(
            plan_periodic_drain(100, 250, 20),
            PeriodicDrainOutcome {
                damage: 25,
                pool_after: -5,
                depleted: true,
            }
        );
    }

    #[test]
    fn combined_effect_probability_sums_magnitudes_and_compares_roll() {
        let effects = vec![
            // code 0x412, magnitude 20
            StackableItemChildEffectRecord {
                effect_code: COMBINED_EFFECT_CODE_A,
                effect_magnitude: 20,
                ..stackable_item_child_effect(Some(1), None, 0)
            },
            // code 0x40e, magnitude 15
            StackableItemChildEffectRecord {
                effect_code: COMBINED_EFFECT_CODE_B,
                effect_magnitude: 15,
                ..stackable_item_child_effect(Some(2), Some(0), 0)
            },
            // other code -> ignored
            StackableItemChildEffectRecord {
                effect_code: 0x0001,
                effect_magnitude: 99,
                ..stackable_item_child_effect(None, Some(1), 0)
            },
        ];

        // base 10 + 20 + 15 = threshold 45.
        assert_eq!(
            sum_effect_magnitudes_by_code(&effects, Some(0), COMBINED_EFFECT_CODE_A),
            20
        );
        assert_eq!(
            sum_effect_magnitudes_by_code(&effects, Some(0), COMBINED_EFFECT_CODE_B),
            15
        );
        // roll 44 < 45 -> success; roll 45 not < 45 -> failure.
        assert!(plan_combined_effect_probability(&effects, Some(0), 10, 44));
        assert!(!plan_combined_effect_probability(&effects, Some(0), 10, 45));
    }

    #[test]
    fn effect_callback_dispatches_collects_kind_408_with_selectors() {
        let effects = vec![
            // 0: kind 0x408, selector 5 -> dispatch
            StackableItemChildEffectRecord {
                callback_selector: 5,
                ..stackable_item_child_effect(Some(1), None, EFFECT_CALLBACK_DISPATCH_KIND)
            },
            // 1: other kind -> skipped
            stackable_item_child_effect(Some(2), Some(0), 0x0001),
            // 2: kind 0x408, selector 0 -> found but not dispatched (no callback)
            StackableItemChildEffectRecord {
                callback_selector: 0,
                ..stackable_item_child_effect(Some(3), Some(1), EFFECT_CALLBACK_DISPATCH_KIND)
            },
            // 3: kind 0x408, selector 9 -> dispatch
            StackableItemChildEffectRecord {
                callback_selector: 9,
                ..stackable_item_child_effect(None, Some(2), EFFECT_CALLBACK_DISPATCH_KIND)
            },
        ];

        let dispatches = plan_effect_callback_dispatches(&effects, Some(0));

        assert_eq!(
            dispatches,
            vec![
                EffectCallbackDispatch {
                    effect_record: 0,
                    callback_selector: 5,
                },
                EffectCallbackDispatch {
                    effect_record: 3,
                    callback_selector: 9,
                },
            ]
        );
    }

    #[test]
    fn continuation_effect_menu_appends_matching_sub_items() {
        // head(0) -> sub1(effect,cont) -> sub2(no effect,cont) -> sub3(effect,stop)
        let items = vec![
            StackableItemRecord {
                inventory_flags: 0,
                ..stackable_item(Some(1), None, None)
            },
            StackableItemRecord {
                inventory_flags: CARRIED_INVENTORY_MENU_CONTINUATION_FLAG,
                ..stackable_item(Some(2), Some(0), Some(0))
            },
            StackableItemRecord {
                inventory_flags: CARRIED_INVENTORY_MENU_CONTINUATION_FLAG,
                ..stackable_item(Some(3), Some(1), None)
            },
            StackableItemRecord {
                inventory_flags: 0,
                ..stackable_item(None, Some(2), Some(1))
            },
        ];
        let effects = vec![
            StackableItemChildEffectRecord {
                effect_code: CONTINUATION_MENU_EFFECT_CODE,
                ..stackable_item_child_effect(None, None, 0)
            },
            StackableItemChildEffectRecord {
                effect_code: CONTINUATION_MENU_EFFECT_CODE,
                ..stackable_item_child_effect(None, None, 0)
            },
        ];

        let outcome = plan_continuation_effect_menu(&items, &effects, 0).unwrap();

        assert_eq!(outcome.appended_item_records, vec![1, 3]);
        assert_eq!(outcome.last_appended_item_record, Some(3));
    }

    #[test]
    fn continuation_effect_menu_stops_at_non_continuation_sub_item() {
        // head(0) -> sub1(no effect, no continuation flag): processed then stop.
        let items = vec![
            StackableItemRecord {
                inventory_flags: 0,
                ..stackable_item(Some(1), None, None)
            },
            StackableItemRecord {
                inventory_flags: 0,
                ..stackable_item(Some(2), Some(0), None)
            },
            // sub2 would match but is never reached (sub1 lacks continuation flag).
            StackableItemRecord {
                inventory_flags: 0,
                ..stackable_item(None, Some(1), Some(0))
            },
        ];
        let effects = vec![StackableItemChildEffectRecord {
            effect_code: CONTINUATION_MENU_EFFECT_CODE,
            ..stackable_item_child_effect(None, None, 0)
        }];

        let outcome = plan_continuation_effect_menu(&items, &effects, 0).unwrap();

        assert_eq!(outcome.appended_item_records, vec![]);
        assert_eq!(outcome.last_appended_item_record, None);
    }

    #[test]
    fn continuation_effect_menu_rejects_invalid_head() {
        let items = vec![stackable_item(None, None, None)];
        assert_eq!(plan_continuation_effect_menu(&items, &[], 99), None);
    }

    #[test]
    fn child_effect_record_initializer_sets_fields_and_clears_links() {
        let mut record = StackableItemChildEffectRecord {
            next_child_effect_record: Some(7),
            previous_child_effect_record: Some(8),
            effect_kind: 0,
            callback_selector: 0,
            effect_flags: 0xbeef,
            effect_code: 0,
            effect_parameter: 0,
            effect_magnitude: 0,
        };

        initialize_child_effect_record(&mut record, 0x0a, 0x11, 0x22, 0x33, 0x44);

        assert_eq!(
            record,
            StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: 0x0a,
                callback_selector: 0x44,
                effect_flags: 0xbeef, // +0x0c preserved
                effect_code: 0x33,
                effect_parameter: 0x11,
                effect_magnitude: 0x22,
            }
        );
    }

    #[test]
    fn scaled_object_placement_computes_quotient_plus_one() {
        let plan = plan_scaled_object_placement(ActorMapPosition::new(13, 14), 7, 20, 6);
        assert_eq!(
            plan,
            ScaledObjectPlacementPlan {
                object_record: 7,
                scaled_value: 4, // 20 / 6 = 3, + 1
                position: ActorMapPosition::new(13, 14),
            }
        );

        // Zero divisor -> quotient 0 -> value 1 (DOS idiv would trap here).
        let plan = plan_scaled_object_placement(ActorMapPosition::new(0, 0), 1, 99, 0);
        assert_eq!(plan.scaled_value, 1);
    }

    #[test]
    fn tile_object_quantity_adjust_out_of_bounds_is_noop() {
        let outcome = plan_tile_object_quantity_adjust(TileObjectQuantityAdjustContext {
            in_bounds: false,
            existing_object: Some(TileObjectMatch {
                object_record: 3,
                quantity: 5,
            }),
            object_kind: 7,
            quantity_factor_a: 2,
            quantity_factor_b: 3,
        });
        assert_eq!(outcome, TileObjectQuantityAdjustDecision::OutOfBounds);
    }

    #[test]
    fn tile_object_quantity_adjust_adds_to_existing() {
        let outcome = plan_tile_object_quantity_adjust(TileObjectQuantityAdjustContext {
            in_bounds: true,
            existing_object: Some(TileObjectMatch {
                object_record: 3,
                quantity: 5,
            }),
            object_kind: 7,
            quantity_factor_a: 2,
            quantity_factor_b: 4,
        });
        assert_eq!(
            outcome,
            TileObjectQuantityAdjustDecision::Adjusted {
                created_object: false,
                object_record: Some(3),
                quantity_after: 13, // 5 + 2*4
                detach_object: false,
            }
        );
    }

    #[test]
    fn tile_object_quantity_adjust_creates_when_absent() {
        let outcome = plan_tile_object_quantity_adjust(TileObjectQuantityAdjustContext {
            in_bounds: true,
            existing_object: None,
            object_kind: 7,
            quantity_factor_a: 3,
            quantity_factor_b: 4,
        });
        assert_eq!(
            outcome,
            TileObjectQuantityAdjustDecision::Adjusted {
                created_object: true,
                object_record: None,
                quantity_after: 12, // 0 + 3*4
                detach_object: false,
            }
        );
    }

    #[test]
    fn tile_object_quantity_adjust_detaches_at_zero() {
        // Existing quantity 6, add 0xfffa (as -6 * 1 wraps): reaches 0 -> detach.
        let outcome = plan_tile_object_quantity_adjust(TileObjectQuantityAdjustContext {
            in_bounds: true,
            existing_object: Some(TileObjectMatch {
                object_record: 3,
                quantity: 6,
            }),
            object_kind: 7,
            quantity_factor_a: -6,
            quantity_factor_b: 1,
        });
        assert_eq!(
            outcome,
            TileObjectQuantityAdjustDecision::Adjusted {
                created_object: false,
                object_record: Some(3),
                quantity_after: 0,
                detach_object: true,
            }
        );
    }

    fn tile_object(
        next: Option<usize>,
        previous: Option<usize>,
        flags: u16,
    ) -> StackableItemChildEffectRecord {
        StackableItemChildEffectRecord {
            next_child_effect_record: next,
            previous_child_effect_record: previous,
            effect_kind: 0,
            callback_selector: 0,
            effect_flags: flags,
            effect_code: 0,
            effect_parameter: 0,
            effect_magnitude: 0,
        }
    }

    #[test]
    fn attach_tile_object_allocates_slot_when_tile_has_none() {
        let mut objects = vec![tile_object(None, None, 0)];
        let mut slots = vec![None; 6];
        slots[1] = Some(99); // slot 1 occupied, slot 2 is first free
        let mut word4 = 0u16;

        let outcome = attach_tile_object(&mut objects, &mut slots, &mut word4, 0).unwrap();

        assert_eq!(outcome.slot, 2);
        assert!(outcome.allocated_new_slot);
        assert_eq!(word4, 2);
        assert_eq!(slots[2], Some(0));
    }

    #[test]
    fn attach_tile_object_prepends_to_existing_slot_list() {
        // Existing slot 3 heads old object 1; attach new object 0 (its chain 0->? none).
        let mut objects = vec![
            tile_object(None, None, 0), // new object
            tile_object(None, None, 0), // old head
        ];
        let mut slots = vec![None; 6];
        slots[3] = Some(1);
        let mut word4 = 3u16;

        let outcome = attach_tile_object(&mut objects, &mut slots, &mut word4, 0).unwrap();

        assert_eq!(outcome.slot, 3);
        assert!(!outcome.allocated_new_slot);
        assert_eq!(slots[3], Some(0)); // new object is now the head
        assert_eq!(objects[0].next_child_effect_record, Some(1)); // spliced old head after
        assert_eq!(objects[1].previous_child_effect_record, Some(0));
    }

    #[test]
    fn attach_tile_object_full_table_returns_none() {
        let mut objects = vec![tile_object(None, None, 0)];
        let mut slots: Vec<Option<usize>> = (0..2).map(Some).collect(); // no free slot in range
        let mut word4 = 0u16;

        assert_eq!(
            attach_tile_object(&mut objects, &mut slots, &mut word4, 0),
            None
        );
        assert_eq!(word4, 0); // unchanged on failure
    }

    #[test]
    fn detach_tile_object_single_slot_head_empties_slot() {
        let mut objects = vec![tile_object(None, None, 0)];
        let mut slots = vec![None; 4];
        slots[1] = Some(0);
        let mut word4 = 1u16;

        let outcome = detach_tile_object(&mut objects, &mut slots, &mut word4, 0).unwrap();

        assert_eq!(outcome.freed_span_records, vec![0]);
        assert!(outcome.slot_head_advanced);
        assert!(outcome.slot_emptied);
        assert_eq!(slots[1], None);
        assert_eq!(word4, 0);
        assert_eq!(objects[0].effect_flags, TILE_OBJECT_FREED_MARKER);
    }

    #[test]
    fn detach_tile_object_frees_whole_continuation_span() {
        let mut objects = vec![
            tile_object(Some(1), None, TILE_OBJECT_CONTINUATION_FLAG),
            tile_object(None, Some(0), 0),
        ];
        let mut slots = vec![None; 4];
        slots[1] = Some(0);
        let mut word4 = 1u16;

        let outcome = detach_tile_object(&mut objects, &mut slots, &mut word4, 0).unwrap();

        assert_eq!(outcome.freed_span_records, vec![0, 1]);
        assert_eq!(slots[1], None);
        assert_eq!(word4, 0);
        assert_eq!(objects[0].effect_flags, TILE_OBJECT_FREED_MARKER);
        assert_eq!(objects[1].effect_flags, TILE_OBJECT_FREED_MARKER);
    }

    #[test]
    fn detach_tile_object_middle_node_relinks_neighbors() {
        // slot head 0 -> object 1 -> follower 2; detach 1.
        let mut objects = vec![
            tile_object(Some(1), None, 0),
            tile_object(Some(2), Some(0), 0),
            tile_object(None, Some(1), 0),
        ];
        let mut slots = vec![None; 8];
        slots[5] = Some(0);
        let mut word4 = 5u16;

        let outcome = detach_tile_object(&mut objects, &mut slots, &mut word4, 1).unwrap();

        assert_eq!(outcome.freed_span_records, vec![1]);
        assert!(!outcome.slot_head_advanced); // object 1 was not the head
        assert_eq!(objects[0].next_child_effect_record, Some(2));
        assert_eq!(objects[2].previous_child_effect_record, Some(0));
        assert_eq!(slots[5], Some(0)); // slot head unchanged
        assert_eq!(word4, 5);
    }

    #[test]
    fn detach_tile_object_already_freed_is_noop() {
        let mut objects = vec![tile_object(None, None, TILE_OBJECT_FREED_MARKER)];
        let mut slots = vec![None; 4];
        let mut word4 = 0u16;

        assert_eq!(
            detach_tile_object(&mut objects, &mut slots, &mut word4, 0),
            None
        );
    }

    #[test]
    fn allocate_child_effect_record_initializes_detached() {
        let mut effects = vec![stackable_item_child_effect(None, None, 0x99)];

        let new = allocate_child_effect_record(&mut effects, 0x0a, 0x11, 0x22, 0x33, 0x44);

        assert_eq!(new, 1);
        assert_eq!(
            effects[1],
            StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: 0x0a,
                callback_selector: 0x44,
                effect_flags: 0,
                effect_code: 0x33,
                effect_parameter: 0x11,
                effect_magnitude: 0x22,
            }
        );
        // Existing record untouched.
        assert_eq!(effects[0].effect_kind, 0x99);
    }

    #[test]
    fn allocate_and_prepend_child_effect_into_empty_list() {
        let mut parent = stackable_item(None, None, None);
        let mut effects = Vec::new();

        let new = allocate_and_prepend_child_effect(
            &mut parent,
            &mut effects,
            0x0a,
            0x11,
            0x22,
            0x33,
            0x44,
        );

        assert_eq!(new, 0);
        assert_eq!(parent.child_effect_head_record, Some(0));
        assert_eq!(
            effects[0],
            StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: 0x0a,
                callback_selector: 0x44,
                effect_flags: 0,
                effect_code: 0x33,
                effect_parameter: 0x11,
                effect_magnitude: 0x22,
            }
        );
    }

    #[test]
    fn allocate_and_prepend_child_effect_links_old_head() {
        let mut parent = stackable_item(None, None, Some(0));
        let mut effects = vec![stackable_item_child_effect(None, None, 0x1000)];

        let new = allocate_and_prepend_child_effect(&mut parent, &mut effects, 0x0a, 0, 0, 0, 0);

        assert_eq!(new, 1);
        assert_eq!(parent.child_effect_head_record, Some(1));
        assert_eq!(effects[1].next_child_effect_record, Some(0));
        assert_eq!(effects[1].previous_child_effect_record, None);
        assert_eq!(effects[0].previous_child_effect_record, Some(1));
    }

    #[test]
    fn allocate_and_prepend_status_effect_uses_caller_head() {
        let mut head = Some(0usize);
        let mut effects = vec![stackable_item_child_effect(None, None, 0x2a)];

        let new = allocate_and_prepend_status_effect(&mut head, &mut effects, 0x38, 0, 5, 0, 13);

        assert_eq!(new, 1);
        assert_eq!(head, Some(1));
        assert_eq!(effects[1].effect_kind, 0x38);
        assert_eq!(effects[1].effect_magnitude, 5);
        assert_eq!(effects[1].next_child_effect_record, Some(0));
        assert_eq!(effects[0].previous_child_effect_record, Some(1));
    }

    #[test]
    fn read_command_exposes_original_flags_and_selection_mask() {
        assert_eq!(READ_SCROLL_ITEM_PRIMARY_MASK, 0x1000);
        assert_eq!(READ_COMMAND_BLIND_FLAG, 0x80);
        assert_eq!(READ_COMMAND_FLYING_FLAG, 0x10);
        assert_eq!(READ_COMMAND_VISIBILITY_BASELINE, 100);
    }

    #[test]
    fn read_command_status_notice_preempts_blindness_and_equipment_checks() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            actor_command_flags: ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG
                | READ_COMMAND_BLIND_FLAG,
            equipment_block_present: false,
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::BlockedByCurrentActorStatusNotice,
                message: Some(ReadCommandMessage::CurrentActorStatusNotice),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn read_command_blindness_preempts_lighting_check() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            actor_command_flags: READ_COMMAND_BLIND_FLAG,
            map_tile_visibility_score: -100,
            actor_vision_score: 0,
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::BlockedByBlindness,
                message: Some(ReadCommandMessage::Blind),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            outcome.message.and_then(ReadCommandMessage::text),
            Some(READ_COMMAND_BLIND_MESSAGE)
        );
    }

    #[test]
    fn read_command_blocks_when_tile_visibility_is_below_actor_adjusted_threshold() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            map_tile_visibility_score: 39,
            actor_vision_score: 60,
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::BlockedByDarkness {
                    map_tile_visibility_score: 39,
                    required_visibility_score: 40,
                },
                message: Some(ReadCommandMessage::TooDark),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            outcome.message.and_then(ReadCommandMessage::text),
            Some(READ_COMMAND_TOO_DARK_MESSAGE)
        );
    }

    #[test]
    fn read_command_allows_threshold_equality_before_hand_checks() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            map_tile_visibility_score: 40,
            actor_vision_score: 60,
            item_selection: ReadCommandItemSelection::Selected {
                item_record: SELECTED_READ_ITEM_RECORD,
            },
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::ContinueRead {
                    item_record: SELECTED_READ_ITEM_RECORD,
                },
                message: None,
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn read_command_without_equipment_reports_no_hands_before_flying() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            actor_command_flags: READ_COMMAND_FLYING_FLAG,
            equipment_block_present: false,
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::NoHands,
                message: Some(ReadCommandMessage::NoHands),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            outcome.message.and_then(ReadCommandMessage::text),
            Some(ITEM_ACTION_NO_HANDS_MESSAGE)
        );
    }

    #[test]
    fn read_command_blocks_flying_before_item_selection() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            actor_command_flags: READ_COMMAND_FLYING_FLAG,
            item_selection: ReadCommandItemSelection::Selected {
                item_record: SELECTED_READ_ITEM_RECORD,
            },
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::BlockedByFlying,
                message: Some(ReadCommandMessage::Flying),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            outcome.message.and_then(ReadCommandMessage::text),
            Some(READ_COMMAND_FLYING_MESSAGE)
        );
    }

    #[test]
    fn read_command_no_readable_options_returns_zero_without_extra_message() {
        let outcome = plan_read_command_entry(read_context());

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::NoReadableItems,
                message: None,
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
    }

    #[test]
    fn read_command_cancelled_selection_reports_nothing_read() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            item_selection: ReadCommandItemSelection::Cancelled,
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::NothingSelected,
                message: Some(ReadCommandMessage::NothingRead),
                final_dos_return: Some(READ_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            outcome.message.and_then(ReadCommandMessage::text),
            Some(READ_COMMAND_NOTHING_READ_MESSAGE)
        );
    }

    #[test]
    fn read_command_selected_item_continues_to_scroll_body() {
        let outcome = plan_read_command_entry(ReadCommandEntryContext {
            item_selection: ReadCommandItemSelection::Selected {
                item_record: SELECTED_READ_ITEM_RECORD,
            },
            ..read_context()
        });

        assert_eq!(
            outcome,
            ReadCommandEntryOutcome {
                decision: ReadCommandEntryDecision::ContinueRead {
                    item_record: SELECTED_READ_ITEM_RECORD,
                },
                message: None,
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn read_scroll_body_exposes_original_stack_and_visual_codes() {
        assert_eq!(READ_SCROLL_STACK_COUNT_EFFECT_CODE, 0x000a);
        assert_eq!(READ_SCROLL_VISUAL_EFFECT_CODE, 0x03f2);
        assert_eq!(READ_SCROLL_HAND_TWITCH_ROLL_LIMIT, 100);
        assert_eq!(READ_SCROLL_HAND_TWITCH_SCORE_MULTIPLIER, 7);
    }

    #[test]
    fn read_scroll_body_decrements_multi_scroll_stack_without_freeing_item() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            stack_count_effect: Some(read_scroll_stack_count_effect(3)),
            actor_turn_delay_before: 0xfffe,
            movement_turn_delay_cost: 7,
            ..read_scroll_context()
        });

        assert_eq!(
            outcome,
            ReadScrollBodyOutcome {
                decision: ReadScrollBodyDecision::DecrementStackAndRead {
                    item_record: SELECTED_READ_ITEM_RECORD,
                    effect_record: READ_STACK_COUNT_EFFECT_RECORD,
                },
                messages: vec![
                    ReadScrollBodyMessage::ReadSelectedItemName,
                    ReadScrollBodyMessage::ItemDisintegratesAfterRead,
                ],
                stack_update: Some(ReadScrollStackCountUpdate {
                    effect_record: READ_STACK_COUNT_EFFECT_RECORD,
                    remaining_count_after: 2,
                }),
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: vec![],
                item_position_update: Some(ReadScrollItemPositionUpdate {
                    item_record: SELECTED_READ_ITEM_RECORD,
                    position: ActorMapPosition::new(12, 34),
                }),
                visual_effect: ReadScrollVisualEffectPlan {
                    item_record: SELECTED_READ_ITEM_RECORD,
                    visual_effect_code: READ_SCROLL_VISUAL_EFFECT_CODE,
                },
                freed_item_record: None,
                applied_turn_delay: 7,
                accumulated_turn_delay: 5,
                final_dos_return: READ_SCROLL_SUCCESS_DOS_RETURN,
            }
        );
    }

    #[test]
    fn read_scroll_body_preserves_zero_stack_count_wrapping_decrement() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            stack_count_effect: Some(read_scroll_stack_count_effect(0)),
            ..read_scroll_context()
        });

        assert_eq!(
            outcome.stack_update,
            Some(ReadScrollStackCountUpdate {
                effect_record: READ_STACK_COUNT_EFFECT_RECORD,
                remaining_count_after: 0xffff,
            })
        );
        assert_eq!(outcome.freed_item_record, None);
    }

    #[test]
    fn read_scroll_body_count_one_disintegrates_and_clears_both_matching_hands() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            right_hand_item_record: Some(SELECTED_READ_ITEM_RECORD),
            left_hand_item_record: Some(SELECTED_READ_ITEM_RECORD),
            stack_count_effect: Some(read_scroll_stack_count_effect(1)),
            ..read_scroll_context()
        });

        assert_eq!(
            outcome,
            ReadScrollBodyOutcome {
                decision: ReadScrollBodyDecision::DisintegrateItem {
                    item_record: SELECTED_READ_ITEM_RECORD,
                },
                messages: vec![
                    ReadScrollBodyMessage::ReadSelectedItemName,
                    ReadScrollBodyMessage::ItemDisintegratesAfterRead,
                ],
                stack_update: None,
                hand_twitch_check: None,
                hand_twitch_carried_item_detach_request: None,
                cleared_equipment_slots: vec![
                    ReadScrollEquipmentSlot::RightHand,
                    ReadScrollEquipmentSlot::LeftHand,
                ],
                item_position_update: None,
                visual_effect: ReadScrollVisualEffectPlan {
                    item_record: SELECTED_READ_ITEM_RECORD,
                    visual_effect_code: READ_SCROLL_VISUAL_EFFECT_CODE,
                },
                freed_item_record: Some(SELECTED_READ_ITEM_RECORD),
                applied_turn_delay: 7,
                accumulated_turn_delay: 27,
                final_dos_return: READ_SCROLL_SUCCESS_DOS_RETURN,
            }
        );
    }

    #[test]
    fn read_scroll_body_non_hand_item_can_disintegrate_without_twitching() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 70,
            ..read_scroll_context()
        });

        assert_eq!(
            outcome.hand_twitch_check,
            Some(ReadScrollHandTwitchCheck {
                roll_1_to_100: 70,
                success_threshold: 70,
                hands_twitch: false,
            })
        );
        assert_eq!(outcome.hand_twitch_carried_item_detach_request, None);
        assert_eq!(
            outcome.messages,
            vec![
                ReadScrollBodyMessage::ReadSelectedItemName,
                ReadScrollBodyMessage::ItemDisintegratesAfterRead,
            ]
        );
        assert_eq!(outcome.freed_item_record, Some(SELECTED_READ_ITEM_RECORD));
    }

    #[test]
    fn read_scroll_body_non_hand_item_twitches_and_unlinks_from_carried_inventory() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            actor_combat_power_score: 10,
            hand_twitch_roll_1_to_100: 71,
            ..read_scroll_context()
        });

        assert_eq!(
            outcome.hand_twitch_check,
            Some(ReadScrollHandTwitchCheck {
                roll_1_to_100: 71,
                success_threshold: 70,
                hands_twitch: true,
            })
        );
        assert_eq!(
            outcome.hand_twitch_carried_item_detach_request,
            Some(SELECTED_READ_ITEM_RECORD)
        );
        assert_eq!(
            outcome.messages,
            vec![
                ReadScrollBodyMessage::ReadSelectedItemName,
                ReadScrollBodyMessage::HandsTwitch,
                ReadScrollBodyMessage::ItemDisintegratesAfterRead,
            ]
        );
    }

    #[test]
    fn read_scroll_body_twitch_threshold_preserves_wrapping_score_multiply() {
        let outcome = plan_read_scroll_body(ReadScrollBodyContext {
            actor_combat_power_score: i16::MAX,
            hand_twitch_roll_1_to_100: 1,
            ..read_scroll_context()
        });

        assert_eq!(
            outcome.hand_twitch_check,
            Some(ReadScrollHandTwitchCheck {
                roll_1_to_100: 1,
                success_threshold: 0x7ff9,
                hands_twitch: false,
            })
        );
    }

    #[test]
    fn read_scroll_body_messages_expose_recovered_text() {
        assert_eq!(
            ReadScrollBodyMessage::ReadSelectedItemName.text(),
            READ_SCROLL_READ_PREFIX_MESSAGE
        );
        assert_eq!(
            ReadScrollBodyMessage::HandsTwitch.text(),
            READ_SCROLL_HANDS_TWITCH_MESSAGE
        );
        assert_eq!(
            ReadScrollBodyMessage::ItemDisintegratesAfterRead.text(),
            READ_SCROLL_DISINTEGRATES_MESSAGE
        );
    }

    #[test]
    fn detach_carried_inventory_item_exposes_original_codes_and_returns() {
        assert_eq!(CARRIED_INVENTORY_DETACH_VISUAL_EFFECT_CODE, 0x03f0);
        assert_eq!(CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG, 0x0001);
        assert_eq!(CARRIED_INVENTORY_SELECTION_SUPPRESSED_FLAG, 0x0010);
        assert_eq!(CARRIED_INVENTORY_DESCRIPTOR_EXTENDED_CHAIN_FLAG, 0x8000);
        assert_eq!(CARRIED_INVENTORY_DETACH_MUTATED_DOS_RETURN, 0);
        assert_eq!(CARRIED_INVENTORY_DETACH_SKIPPED_DOS_RETURN, 1);
    }

    #[test]
    fn detach_carried_inventory_item_skips_null_or_missing_selection() {
        let mut records = [carried_inventory_item(None, None, 0, 0)];
        let mut head = Some(0);

        assert_eq!(
            detach_carried_inventory_item(
                &mut head,
                &mut records,
                ActorMapPosition::new(12, 34),
                None,
            ),
            DetachCarriedInventoryItemOutcome {
                decision: DetachCarriedInventoryItemDecision::MissingSelectedItem,
                carried_inventory_head_after: Some(0),
                previous_before_detached_chain: None,
                next_after_detached_chain: None,
                positioned_item_records: vec![],
                visual_effect: None,
                final_dos_return: CARRIED_INVENTORY_DETACH_SKIPPED_DOS_RETURN,
            }
        );
        assert_eq!(head, Some(0));

        assert_eq!(
            detach_carried_inventory_item(
                &mut head,
                &mut records,
                ActorMapPosition::new(12, 34),
                Some(99),
            )
            .decision,
            DetachCarriedInventoryItemDecision::SelectedItemNotCarried { item_record: 99 }
        );
        assert_eq!(head, Some(0));
        assert_eq!(records[0].map_position, ActorMapPosition::new(0, 0));
    }

    #[test]
    fn detach_carried_inventory_item_detaches_single_head_item() {
        let mut records = [
            carried_inventory_item(Some(1), None, 0, 0),
            carried_inventory_item(None, Some(0), 0, 0),
        ];
        let mut head = Some(0);

        let outcome = detach_carried_inventory_item(
            &mut head,
            &mut records,
            ActorMapPosition::new(12, 34),
            Some(0),
        );

        assert_eq!(
            outcome,
            DetachCarriedInventoryItemOutcome {
                decision: DetachCarriedInventoryItemDecision::Detached {
                    detached_head_record: 0,
                    detached_tail_record: 0,
                },
                carried_inventory_head_after: Some(1),
                previous_before_detached_chain: None,
                next_after_detached_chain: Some(1),
                positioned_item_records: vec![0],
                visual_effect: Some(CarriedInventoryDetachVisualEffect {
                    item_record: 0,
                    visual_effect_code: CARRIED_INVENTORY_DETACH_VISUAL_EFFECT_CODE,
                }),
                final_dos_return: CARRIED_INVENTORY_DETACH_MUTATED_DOS_RETURN,
            }
        );
        assert_eq!(head, Some(1));
        assert_eq!(records[0].next_carried_item_record, None);
        assert_eq!(records[0].previous_carried_item_record, None);
        assert_eq!(records[0].map_position, ActorMapPosition::new(12, 34));
        assert_eq!(records[1].previous_carried_item_record, None);
    }

    #[test]
    fn detach_carried_inventory_item_splices_middle_continuation_span() {
        let mut records = [
            carried_inventory_item(Some(1), None, 0, 0),
            carried_inventory_item(Some(2), Some(0), CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG, 0),
            carried_inventory_item(Some(3), Some(1), 0, 0),
            carried_inventory_item(None, Some(2), 0, 0),
        ];
        let mut head = Some(0);

        let outcome = detach_carried_inventory_item(
            &mut head,
            &mut records,
            ActorMapPosition::new(12, 34),
            Some(DETACHED_ITEM_RECORD),
        );

        assert_eq!(
            outcome.decision,
            DetachCarriedInventoryItemDecision::Detached {
                detached_head_record: 1,
                detached_tail_record: 2,
            }
        );
        assert_eq!(outcome.carried_inventory_head_after, Some(0));
        assert_eq!(outcome.previous_before_detached_chain, Some(0));
        assert_eq!(outcome.next_after_detached_chain, Some(3));
        assert_eq!(outcome.positioned_item_records, vec![1, 2]);
        assert_eq!(
            outcome.visual_effect,
            Some(CarriedInventoryDetachVisualEffect {
                item_record: DETACHED_ITEM_RECORD,
                visual_effect_code: CARRIED_INVENTORY_DETACH_VISUAL_EFFECT_CODE,
            })
        );
        assert_eq!(head, Some(0));
        assert_eq!(records[0].next_carried_item_record, Some(3));
        assert_eq!(records[1].previous_carried_item_record, None);
        assert_eq!(records[1].next_carried_item_record, Some(2));
        assert_eq!(records[2].previous_carried_item_record, Some(1));
        assert_eq!(records[2].next_carried_item_record, None);
        assert_eq!(records[3].previous_carried_item_record, Some(0));
        assert_eq!(records[1].map_position, ActorMapPosition::new(12, 34));
        assert_eq!(records[2].map_position, ActorMapPosition::new(12, 34));
        assert_eq!(records[3].map_position, ActorMapPosition::new(0, 0));
    }

    #[test]
    fn detach_carried_inventory_item_extended_descriptor_absorbs_suppressed_followers() {
        let mut records = [
            carried_inventory_item(
                Some(1),
                None,
                0,
                CARRIED_INVENTORY_DESCRIPTOR_EXTENDED_CHAIN_FLAG,
            ),
            carried_inventory_item(
                Some(2),
                Some(0),
                CARRIED_INVENTORY_SELECTION_SUPPRESSED_FLAG
                    | CARRIED_INVENTORY_CHAIN_CONTINUES_FLAG,
                0,
            ),
            carried_inventory_item(Some(3), Some(1), 0, 0),
            carried_inventory_item(None, Some(2), 0, 0),
        ];
        let mut head = Some(0);

        let outcome = detach_carried_inventory_item(
            &mut head,
            &mut records,
            ActorMapPosition::new(12, 34),
            Some(0),
        );

        assert_eq!(
            outcome.decision,
            DetachCarriedInventoryItemDecision::Detached {
                detached_head_record: 0,
                detached_tail_record: 2,
            }
        );
        assert_eq!(outcome.carried_inventory_head_after, Some(3));
        assert_eq!(outcome.positioned_item_records, vec![0, 1, 2]);
        assert_eq!(head, Some(3));
        assert_eq!(records[0].previous_carried_item_record, None);
        assert_eq!(records[0].next_carried_item_record, Some(1));
        assert_eq!(records[1].next_carried_item_record, Some(2));
        assert_eq!(records[2].next_carried_item_record, None);
        assert_eq!(records[3].previous_carried_item_record, None);
        assert_eq!(records[1].map_position, ActorMapPosition::new(12, 34));
        assert_eq!(records[2].map_position, ActorMapPosition::new(12, 34));
        assert_eq!(records[3].map_position, ActorMapPosition::new(0, 0));
    }

    #[test]
    fn zap_command_exposes_original_selection_and_effect_codes() {
        assert_eq!(ZAP_IN_HAND_ITEM_PRIMARY_MASK, 0x8000);
        assert_eq!(ZAP_BLOCKING_CONFUSION_EFFECT_CODE, 0x0089);
        assert_eq!(ZAP_ITEM_CHARGE_EFFECT_CODE, 0x000c);
        assert_eq!(ZAP_ITEM_VISUAL_EFFECT_CODE, 0x03fc);
    }

    #[test]
    fn zap_command_status_notice_preempts_confusion_and_equipment_checks() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            actor_is_current: true,
            actor_command_flags: ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG,
            confusion_effect_present: true,
            equipment_block_present: false,
            held_item_selection: selected_zap_item(Some(zap_charge_effect(2))),
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::BlockedByCurrentActorStatusNotice,
                message: Some(ZapCommandMessage::CurrentActorStatusNotice),
                final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
            }
        );
    }

    #[test]
    fn zap_command_confusion_effect_blocks_before_hand_checks() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            confusion_effect_present: true,
            equipment_block_present: false,
            held_item_selection: selected_zap_item(Some(zap_charge_effect(2))),
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::BlockedByConfusionEffect,
                message: Some(ZapCommandMessage::TooConfusedToZap),
                final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
            }
        );
        assert_eq!(
            outcome.message.and_then(ZapCommandMessage::text),
            Some(ZAP_COMMAND_CONFUSED_MESSAGE)
        );
    }

    #[test]
    fn zap_command_without_equipment_block_reports_no_hands() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            equipment_block_present: false,
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::NoHands,
                message: Some(ZapCommandMessage::NoHands),
                final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
            }
        );
        assert_eq!(
            outcome.message.and_then(ZapCommandMessage::text),
            Some(ITEM_ACTION_NO_HANDS_MESSAGE)
        );
    }

    #[test]
    fn zap_command_without_selected_item_reports_nothing_chosen() {
        let outcome = plan_zap_command_entry(zap_context());

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::NothingSelected,
                message: Some(ZapCommandMessage::NothingChosen),
                final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
            }
        );
        assert_eq!(
            outcome.message.and_then(ZapCommandMessage::text),
            Some(ITEM_ACTION_NOTHING_CHOSEN_MESSAGE)
        );
    }

    #[test]
    fn zap_command_selected_item_without_charge_effect_reports_no_charges() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            held_item_selection: selected_zap_item(None),
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::NoChargeEffect {
                    item_record: SELECTED_ZAP_ITEM_RECORD,
                },
                message: Some(ZapCommandMessage::NoChargeEffect),
                final_dos_return: ZAP_COMMAND_BLOCKED_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: None,
                accumulated_turn_delay: None,
            }
        );
        assert_eq!(
            outcome.message.and_then(ZapCommandMessage::text),
            Some(ZAP_COMMAND_NO_CHARGE_EFFECT_MESSAGE)
        );
    }

    #[test]
    fn zap_command_empty_charge_effect_spends_half_turn_delay_and_returns_success() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            held_item_selection: selected_zap_item(Some(zap_charge_effect(0))),
            actor_turn_delay_before: 0xfffe,
            movement_turn_delay_cost: 5,
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::EmptyChargeEffect {
                    item_record: SELECTED_ZAP_ITEM_RECORD,
                    effect_record: ZAP_CHARGE_EFFECT_RECORD,
                },
                message: Some(ZapCommandMessage::EmptyChargeEffect),
                final_dos_return: ZAP_COMMAND_SUCCESS_DOS_RETURN,
                visual_effect: None,
                charge_update: None,
                applied_turn_delay: Some(3),
                accumulated_turn_delay: Some(1),
            }
        );
        assert_eq!(
            outcome.message.and_then(ZapCommandMessage::text),
            Some(ZAP_COMMAND_EMPTY_CHARGE_EFFECT_MESSAGE)
        );
    }

    #[test]
    fn zap_command_positive_charge_decrements_charge_renders_item_and_spends_full_delay() {
        let outcome = plan_zap_command_entry(ZapCommandEntryContext {
            held_item_selection: selected_zap_item(Some(zap_charge_effect(2))),
            ..zap_context()
        });

        assert_eq!(
            outcome,
            ZapCommandEntryOutcome {
                decision: ZapCommandEntryDecision::ConsumeChargeAndZap {
                    item_record: SELECTED_ZAP_ITEM_RECORD,
                    effect_record: ZAP_CHARGE_EFFECT_RECORD,
                },
                message: None,
                final_dos_return: ZAP_COMMAND_SUCCESS_DOS_RETURN,
                visual_effect: Some(ZapVisualEffectPlan {
                    item_record: SELECTED_ZAP_ITEM_RECORD,
                    visual_effect_code: ZAP_ITEM_VISUAL_EFFECT_CODE,
                }),
                charge_update: Some(ZapItemChargeUpdate {
                    effect_record: ZAP_CHARGE_EFFECT_RECORD,
                    remaining_charges_after: 1,
                }),
                applied_turn_delay: Some(7),
                accumulated_turn_delay: Some(27),
            }
        );
    }

    #[test]
    fn plan_wear_command_entry_matches_14f3f_gates() {
        let ready = WearCommandEntryContext {
            actor_is_current: true,
            actor_command_flags: 0,
            carried_inventory_present: true,
            item_selection: WearCommandItemSelection::Selected { item_record: 3 },
        };
        assert_eq!(
            plan_wear_command_entry(WearCommandEntryContext {
                actor_command_flags: ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG,
                ..ready
            })
            .decision,
            WearCommandEntryDecision::BlockedByCurrentActorStatusNotice
        );
        assert_eq!(
            plan_wear_command_entry(WearCommandEntryContext {
                carried_inventory_present: false,
                ..ready
            }),
            WearCommandEntryOutcome {
                decision: WearCommandEntryDecision::EmptyPack,
                message: Some(WearCommandMessage::EmptyPack),
                final_dos_return: Some(WEAR_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            plan_wear_command_entry(WearCommandEntryContext {
                actor_command_flags: WEAR_COMMAND_FLYING_FLAG,
                ..ready
            })
            .message,
            Some(WearCommandMessage::Flying)
        );
        assert_eq!(
            plan_wear_command_entry(WearCommandEntryContext {
                item_selection: WearCommandItemSelection::Cancelled,
                ..ready
            })
            .decision,
            WearCommandEntryDecision::NothingSelected
        );
        assert_eq!(
            plan_wear_command_entry(ready).decision,
            WearCommandEntryDecision::ContinueWear { item_record: 3 }
        );
    }

    #[test]
    fn plan_take_off_command_entry_matches_15579_gates() {
        let ready = TakeOffCommandEntryContext {
            actor_is_current: true,
            actor_command_flags: 0,
            item_selection: TakeOffCommandItemSelection::Selected { item_record: 2 },
        };
        assert_eq!(
            plan_take_off_command_entry(TakeOffCommandEntryContext {
                actor_command_flags: ITEM_COMMAND_CURRENT_ACTOR_STATUS_NOTICE_FLAG,
                ..ready
            })
            .decision,
            TakeOffCommandEntryDecision::BlockedByCurrentActorStatusNotice
        );
        assert_eq!(
            plan_take_off_command_entry(TakeOffCommandEntryContext {
                item_selection: TakeOffCommandItemSelection::NoEquippedItems,
                ..ready
            })
            .decision,
            TakeOffCommandEntryDecision::NoEquippedItems
        );
        assert_eq!(
            plan_take_off_command_entry(ready),
            TakeOffCommandEntryOutcome {
                decision: TakeOffCommandEntryDecision::ContinueTakeOff { item_record: 2 },
                message: Some(TakeOffCommandMessage::SelectionPrompt),
                final_dos_return: None,
            }
        );
    }

    #[test]
    fn copy_actor_map_position_to_item_matches_160e5() {
        assert_eq!(
            copy_actor_map_position_to_item(0x0c, 0x1a),
            ActorItemMapPositionCopy {
                item_x: 0x0c,
                item_y: 0x1a,
            }
        );
    }

    #[test]
    fn plan_drop_command_entry_matches_1692d_gates() {
        let ready = DropCommandEntryContext {
            equipment_block_present: true,
            item_selection: DropCommandItemSelection::Selected { item_record: 5 },
            selected_item_requires_takeoff: false,
        };
        assert_eq!(
            plan_drop_command_entry(DropCommandEntryContext {
                equipment_block_present: false,
                ..ready
            }),
            DropCommandEntryOutcome {
                decision: DropCommandEntryDecision::NoHands,
                message: Some(DropCommandMessage::NoHands),
                final_dos_return: Some(DROP_COMMAND_BLOCKED_DOS_RETURN),
            }
        );
        assert_eq!(
            plan_drop_command_entry(DropCommandEntryContext {
                selected_item_requires_takeoff: true,
                ..ready
            })
            .decision,
            DropCommandEntryDecision::MustTakeOffFirst { item_record: 5 }
        );
        assert_eq!(
            plan_drop_command_entry(ready).decision,
            DropCommandEntryDecision::ContinueDrop { item_record: 5 }
        );
    }

    #[test]
    fn plan_loadout_descriptor_menu_matches_1704a_filter() {
        let mut slots = [LoadoutDescriptorMenuSlot {
            item_record: None,
            descriptor_category_mask: 0,
            pin_secondary_tag: false,
        }; LOADOUT_ITEM_SLOT_COUNT];
        slots[0] = LoadoutDescriptorMenuSlot {
            item_record: Some(10),
            descriptor_category_mask: 0x0002,
            pin_secondary_tag: false,
        };
        slots[1] = LoadoutDescriptorMenuSlot {
            item_record: Some(11),
            descriptor_category_mask: 0x0004,
            pin_secondary_tag: true,
        };
        slots[2] = LoadoutDescriptorMenuSlot {
            item_record: Some(12),
            descriptor_category_mask: 0x0008,
            pin_secondary_tag: false,
        };
        let plan = plan_loadout_descriptor_menu(true, 0x0006, &slots);
        assert_eq!(
            plan.appended,
            vec![
                LoadoutDescriptorMenuAppend {
                    slot_index: 0,
                    item_record: 10,
                    pin_label: false,
                },
                LoadoutDescriptorMenuAppend {
                    slot_index: 1,
                    item_record: 11,
                    pin_label: true,
                },
            ]
        );
        assert!(plan_loadout_descriptor_menu(false, 0, &slots)
            .appended
            .is_empty());
    }

    #[test]
    fn plan_kind_53_effect_search_command_matches_18526_entry() {
        let effects = [
            StackableItemChildEffectRecord {
                next_child_effect_record: Some(1),
                previous_child_effect_record: None,
                effect_kind: 0x10,
                callback_selector: 0,
                effect_flags: 0,
                effect_code: 0,
                effect_parameter: 0,
                effect_magnitude: 0,
            },
            StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: Some(0),
                effect_kind: KIND_53_EFFECT_SEARCH_KIND,
                callback_selector: 0,
                effect_flags: 0,
                effect_code: 0,
                effect_parameter: 0,
                effect_magnitude: 0,
            },
        ];
        assert_eq!(
            plan_kind_53_effect_search_command(&effects, Some(0)).decision,
            Kind53EffectSearchDecision::Continue { effect_record: 1 }
        );
        assert_eq!(
            plan_kind_53_effect_search_command(&effects, None).decision,
            Kind53EffectSearchDecision::MissingEffect
        );
    }
}
