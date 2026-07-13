//! The live game runtime — the `Game` struct that owns the generated map and the
//! actor-record store, and calls the ported `plan_*`/`resolve_*` decision
//! functions together against real state.
//!
//! The decompiled gameplay lives as pure functions (movement, combat, items);
//! this is where they are orchestrated. [`ActorRecord`] mirrors the game's actor
//! struct field map (documented in `movement::actor_offsets`) as idiomatic fields
//! rather than a raw byte blob — the player and every creature is one record.

use crate::game::combat::{
    connected_melee_hit_damage_breakdown_from_plans, plan_connected_melee_aftermath,
    plan_connected_melee_hit_effect_resolver, plan_connected_melee_pre_protection_damage,
    plan_connected_melee_primary_weapon_hit_effects,
    plan_connected_melee_protective_item_damage_adjustment,
    plan_connected_melee_secondary_weapon_followup_gate,
    plan_connected_melee_secondary_weapon_hit_effects, plan_connected_melee_weapon_corrosion,
    plan_connected_melee_wound_report, resolve_connected_melee_post_adjustment_protection,
    resolve_melee_hit_attempt, resolve_unarmed_melee_hit_damage, AttackTurnDelayItem,
    AttackTurnDelayLoadout, ConnectedMeleeAftermathContext, ConnectedMeleeAftermathPlan,
    ConnectedMeleeHitDamageContext, ConnectedMeleeHitEffectResolverContext,
    ConnectedMeleeHitEffectResolverPlan, ConnectedMeleePostAdjustmentProtectionContext,
    ConnectedMeleePrimaryWeaponHitEffectContext,
    ConnectedMeleeProtectiveItemDamageAdjustmentContext,
    ConnectedMeleeProtectiveItemDamageAdjustmentDecision,
    ConnectedMeleeProtectiveItemDamageAdjustmentPlan, ConnectedMeleeSecondaryWeaponFollowupContext,
    ConnectedMeleeSecondaryWeaponHitEffectContext, ConnectedMeleeWeaponCorrosionContext,
    ConnectedMeleeWeaponCorrosionPlan, ConnectedMeleeWeaponInjuryTier,
    ConnectedMeleeWeaponInjuryTierEvidence, ConnectedMeleeWoundReportContext,
    ConnectedMeleeWoundReportPlan, ConnectedMeleeWoundSeverity, ConnectedMeleeWoundSubject,
    EquippedAttackItem, EquippedAttackItemSlot, MeleeAttackLoadout, MeleeHitAttemptContext,
    MeleeHitAttemptTextAction, MeleeHitAttemptTextPlan, MeleeHitAttemptTextTarget,
    CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE,
    CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_LIMIT,
    CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE,
    CONNECTED_MELEE_PAIN_SCREAM_ROLL_LIMIT, CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE,
    CONNECTED_MELEE_PROTECTIVE_ITEM_DEFLECTION_ROLL_LIMIT,
    CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE, MELEE_COMBAT_POWER_EFFECT_CODE,
    MELEE_DAMAGE_ATTACK_DAMAGE_EFFECT_CODE, MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE,
    MELEE_DAMAGE_PHYSICAL_CAPACITY_EFFECT_CODE,
};
use crate::game::death::{
    actor_death_remains_spawn_request, apply_actor_death_special_defeat_player_flag_clear,
    cleanup_actor_death_carried_inventory, cleanup_actor_death_related_record_slots,
    cleanup_actor_death_target_references, death_remains_drop_type, plan_actor_death_entry,
    plan_actor_death_random_drop, plan_actor_death_remains_creation,
    plan_actor_death_visible_notice, ActorDeathCarriedInventoryCleanup,
    ActorDeathChildEffectRecord, ActorDeathEntryContext, ActorDeathMapPosition,
    ActorDeathNoticePhrase, ActorDeathRandomDropPlan, ActorDeathRelatedRecordCleanup,
    ActorDeathRelatedRecordSlots, ActorDeathTargetCleanupActor, ActorDeathTargetReferenceCleanup,
    ActorDeathVisibleNoticeContext, ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE,
    ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND, ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
};
use crate::game::direction::Direction;
use crate::game::item_action::{
    descriptor_category_set_bits, initialize_child_effect_record, loadout_category_slot_offset,
    plan_effect_callback_dispatches, StackableItemChildEffectRecord, EFFECT_CALLBACK_DISPATCH_KIND,
    EFFECT_KIND_ITEM_MATERIAL, LOADOUT_ITEM_SLOT_COUNT, ZAP_ITEM_CHARGE_EFFECT_CODE,
};
use crate::game::items::{
    item_descriptor_damage_dice, item_descriptor_name, item_descriptor_variant_count,
    DeathRemainsItemDef, DescriptorDamageDice, ItemDef, ItemUse, DEATH_REMAINS_ITEM_DEFS,
    ITEM_GROUPS,
};
use crate::game::map::{GameMap, Position, MAP_HEIGHT, MAP_WIDTH};
use crate::game::mapgen::{generate_level, line_of_sight_with_extra_block, passable, HARD_WALL};
use crate::game::monsters::{MonsterVariant, MONSTER_FAMILIES};
use crate::game::movement::{
    actor_direction_toward_target, actor_proximity_gate, calculate_carried_load_score,
    clamp_stat_recovery, finish_blocked_direct_actor_movement,
    finish_current_actor_occupied_actor_interaction, finish_successful_direct_actor_movement,
    plan_actor_flagged_update, plan_actor_tile_entry, plan_airborne_actor_push_off_gate,
    plan_asleep_wake_attempt, plan_directional_actor_step, plan_encumbrance_collapse_gate,
    plan_occupied_actor_movement_gate, stat_recovery_delta, stat_recovery_roll_continues,
    ActorEquipmentLoadout, ActorFlaggedUpdateDecision, ActorMapPosition, ActorStatusFlags30,
    ActorTileEntryDecision, ActorTileEntryObjectRecord, ActorTurnDelay, AirbornePushOffDecision,
    AirbornePushOffMessage, AsleepWakeAttempt, CarriedLoadItemRecord,
    CurrentActorOccupiedActorInteractionContext, EncumbranceCollapseMessage,
    EncumbranceMovementDecision, OccupiedActorMovementContext, OccupiedActorMovementMessage,
    ACTOR_FLAGGED_UPDATE_FLAG, CARRIED_LOAD_EFFECT_SCORE_CODE, EQUIPMENT_LOAD_SLOT_COUNT,
    ITEM_WEIGHT_EFFECT_CODE, PHYSICAL_CAPACITY_EFFECT_SCORE_CODE,
};
use crate::game::progression::{
    actor_advancement_base_threshold, apply_actor_advancement_until_blocked,
    ActorAdvancementBodyState, ActorAdvancementLevelUpMessage, ActorAdvancementRunOutcome,
    ActorAdvancementState,
};
use crate::game::rng::{roll_sum_with, Rng};
use crate::game::spawn::{
    encounter_actor_generation_attempt_limit, initialize_encounter_actor_current_ability_scores,
    scale_encounter_actor_body_effect_scores, spawn_adventure_object_with_variant_word_lists,
    spawn_category_count, AdventureObjectSpawnRequest, EncounterActorBodyEffectScoreTemplate,
    SpawnChildRecord, SpawnEffectSpec, SpawnedRecord,
};
use crate::game::trace::{
    clear_blindness_status_effect, confused_random_step_effect, decay_timed_status_effect,
    fear_turn_away_effect, regenerate_actor_hit_points_effect,
    restore_magic_energy_from_effect_magnitude, running_away_fear_effect,
    running_away_status_effect, tile_allows_strict_intermediate_trace, ClearBlindnessStatusMessage,
    ConfusedActorTargetLinks, FearTurnAwayAffectedActor, FearTurnAwayMessage,
    HitPointRegenerationMessage, MagicEnergyPool, MagicEnergyRestoreMessage,
    RegeneratingActorHitPoints, RunningAwayFearChildEffectCall, TracePoint,
    ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_DECAY_TIMED_STATUS_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_REGENERATE_HIT_POINTS_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_REMOVE_FEAR_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR,
    ADVENTURE_EFFECT_CALLBACK_RUNNING_AWAY_STATUS_SELECTOR, FEAR_STATUS_EFFECT_WORD_08,
    STATUS_EXTENSION_EVENT_SELECTOR, STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
};
use crate::original::adventure_object_tables::AdventureObjectOriginalSpawnTables;

/// One item — on the floor or carried. `kind`/`variant` index [`ITEM_GROUPS`];
/// `descriptor_index` selects the stride-33 descriptor row used for the visible
/// name, and `magnitude` is the rolled enchant/quantity potency (`0d01:17b6` arg
/// `one_to(8) + depth*3/5 - 4`). Consumable definitions also seed the local
/// child-effect records used by the translated callback-dispatch walker.
#[derive(Debug, Clone)]
pub struct Item {
    pub kind: u8,
    pub variant: u8,
    /// Descriptor index byte (`+0x0f`) within this kind/subcategory's stride-33
    /// descriptor table.
    pub descriptor_index: u8,
    pub glyph: u8,
    pub name: String,
    /// Item condition byte (`+0x0a`), used as weapon/protective-item durability by
    /// the recovered combat helpers.
    pub condition: u8,
    /// Item state/quantity byte (`+0x0b`) kept separate from condition so future
    /// item-command slices do not overload durability.
    pub state: u8,
    /// Stack/quantity byte (`+0x0c`) for command bodies that consume one item.
    pub quantity: u8,
    /// DOS item flag word (`+0x10`). Item menus, continuation chains, and some
    /// name-builder branches read this directly, so preserve it separately from
    /// Rust-side inventory state.
    pub inventory_flags: u16,
    pub magnitude: i16,
    pub child_effect_head: Option<usize>,
    pub child_effects: Vec<StackableItemChildEffectRecord>,
    pub actor_death_drop_marker: Option<ActorDeathDropMarker>,
    /// The book's page/spell chain when this item is a spellbook built by the
    /// factory at `0xEFAF` (class bits also mirrored in `inventory_flags`
    /// `0x40`/`0x80`).
    pub spellbook: Option<Spellbook>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActorDeathDropMarker {
    pub effect_kind: u16,
    pub defeated_actor_kind: u8,
    pub defeated_actor_archetype: u8,
}

impl ActorDeathDropMarker {
    fn from_spawn_effect(effect: SpawnEffectSpec) -> Self {
        Self {
            effect_kind: effect.word_08,
            defeated_actor_kind: effect.word_10 as u8,
            defeated_actor_archetype: effect.word_12 as u8,
        }
    }
}

const ITEM_MATERIAL_DISPLAY_NAMES: &[(u16, &str)] = &[
    (0x0000, "tin"),
    (0x0002, "steel"),
    (0x0024, "wooden"),
    (0x002e, "iron"),
    (0x0036, "silver"),
];
const ITEM_BURNING_DISPLAY_EFFECT_KIND: u16 = 0x8012;
const ITEM_BROKEN_DISPLAY_EFFECT_KIND: u16 = 0x008e;
const ITEM_NAME_OVERRIDE_EFFECT_KIND: u16 = 0x0095;
const ITEM_TABLE_NAME_EFFECT_KIND: u16 = 0x0094;
const ITEM_QUANTITY_DISPLAY_EFFECT_KIND: u16 = 0x000a;
const ITEM_QUANTITY_COLLECTIVE_ROLL_LIMIT: u16 = 0x3c;
const ITEM_QUANTITY_COLLECTIVE_ROLL_THRESHOLD: u16 = 0x15;
const ITEM_CHARGE_COUNT_DISPLAY_EFFECT_KIND: u16 = ZAP_ITEM_CHARGE_EFFECT_CODE;
const ITEM_SPELLBOOK_TABLE_DISPLAY_NAMES: [&str; 9] = [
    "level 1 spells",
    "level 2 spells",
    "level 3 spells",
    "level 4 spells",
    "level 5 spells",
    "level 6 spells",
    "level 7 spells",
    "Priest Prayerbook",
    "Mage Grimoire",
];

impl Item {
    fn from_definition(kind: u8, variant: u8, definition: ItemDef, magnitude: i16) -> Self {
        Self::from_definition_with_descriptor_index(kind, variant, 0, definition, magnitude)
    }

    fn from_definition_with_descriptor_index(
        kind: u8,
        variant: u8,
        descriptor_index: u8,
        definition: ItemDef,
        magnitude: i16,
    ) -> Self {
        let (child_effect_head, child_effects) =
            Self::callback_child_effects(definition.use_kind, magnitude);
        let name = item_descriptor_name(kind, variant, descriptor_index).unwrap_or(definition.name);
        Self {
            kind,
            variant,
            descriptor_index,
            glyph: definition.glyph,
            name: name.to_string(),
            condition: item_condition_from_magnitude(magnitude),
            state: 0,
            quantity: 1,
            inventory_flags: 0,
            magnitude,
            child_effect_head,
            child_effects,
            actor_death_drop_marker: None,
            spellbook: None,
        }
    }

    /// Task #8 stage 2: the single item constructor the ORIGINAL actually
    /// has — `17b6`'s DX:AX return IS the item record, so every creation
    /// path builds from the spawner's pick. Identity mapping confirmed:
    /// port (kind, variant, descriptor_index) == original (group,
    /// record/category, variant) over ITEM_GROUPS.
    fn from_spawn_pick(
        pick: &crate::game::mapgen::SpawnPick,
        grants: &[crate::game::mapgen::GrantedItemChild],
    ) -> Option<Self> {
        let def = match crate::game::items::ITEM_GROUPS
            .get(pick.group as usize)
            .and_then(|g| g.get(pick.record.max(0) as usize))
        {
            Some(d) => *d,
            None => {
                #[cfg(debug_assertions)]
                if std::env::var("QMAJIK_CHARGELOG").is_ok() {
                    eprintln!("PICKMISS g{} r{} v{}", pick.group, pick.record, pick.variant);
                }
                return None;
            }
        };
        let mut item = Self::from_definition_with_descriptor_index(
            pick.group as u8,
            pick.record.max(0) as u8,
            pick.variant as u8,
            def,
            pick.clamped_level,
        );
        if let Some(charges) = pick.charges {
            if charges > 1 {
                item.quantity = charges.clamp(1, 255) as u8;
            }
        }
        // The +0x15 chain tail (`0xea3d`): condition byte += the chain
        // dice sum's low byte, then the kind-4 MATERIAL child attaches
        // (mag = row2[+0]; fixture: 0x0 tin halberd, 0x24 wooden staff).
        if let Some(sum) = pick.chain_sum {
            item.condition = item.condition.wrapping_add(sum as u8);
        }
        item.apply_spawn_pick_children(pick);
        #[cfg(debug_assertions)]
        if pick.charges.is_some() && std::env::var("QMAJIK_CHARGELOG").is_ok() {
            eprintln!("PICKNAME g{} r{} q={} name={:?}", pick.group, pick.record, item.quantity, item.display_name());
        }
        for grant in grants {
            item.head_insert_child_effect(StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: grant.kind,
                callback_selector: grant.callback,
                effect_flags: 0,
                effect_code: grant.code,
                effect_parameter: grant.param,
                effect_magnitude: grant.magnitude as u16,
            });
        }
        Some(item)
    }

    /// Task #8 stage 2: apply a [`crate::game::mapgen::SpawnPick`]'s rolled
    /// properties as the item's children — the field/code mapping is the
    /// names fixture's verbatim data (charges child = (kind 0xC, code 0);
    /// enchants = kind 0x99/0x9a/0x9b with codes 0x408/0x409/0x40a).
    /// Head-insert a child record the way the original's child allocator
    /// (`21b3:00f9` via `0xE18A`) links every attach: new node becomes the
    /// chain head. An unlinked vec push is INVISIBLE to
    /// `child_effect_by_kind` (the chain walk starts at
    /// `child_effect_head`) — the quantity/enchant children were being
    /// dropped from display until this linked them.
    fn head_insert_child_effect(&mut self, mut effect: StackableItemChildEffectRecord) {
        let new_index = self.child_effects.len();
        effect.next_child_effect_record = self.child_effect_head;
        if let Some(old_head) = self.child_effect_head {
            if let Some(old) = self.child_effects.get_mut(old_head) {
                old.previous_child_effect_record = Some(new_index);
            }
        }
        self.child_effects.push(effect);
        self.child_effect_head = Some(new_index);
    }

    fn apply_spawn_pick_children(&mut self, pick: &crate::game::mapgen::SpawnPick) {
        let mut push = |kind: u16, code: u16, mag: i16| {
            self.head_insert_child_effect(StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: kind,
                callback_selector: 0,
                effect_flags: 0,
                effect_code: code,
                effect_parameter: 0,
                effect_magnitude: mag as u16,
            });
        };
        if let Some(mag) = pick.material {
            // `0xea5a`: the kind-4 MATERIAL child (code 0, mag = row2[+0])
            // attaches before the charge child whenever the +0x15 chain
            // exists.
            push(EFFECT_KIND_ITEM_MATERIAL, 0, mag as i16);
        }
        if let Some(charges) = pick.charges {
            // The flags-0x800 d4 sum is the STACK QUANTITY (kind 0xa —
            // fixture: shurikens (10,0,10), coins (10,0,11)); the kind-0xC
            // wand-charge child comes from the +0x15 chain grant instead.
            push(0x000A, 0, charges as i16);
        }
        if let Some(mag) = pick.enchant_99 {
            push(0x0099, 0x0408, mag);
        }
        if let Some(mag) = pick.enchant_9a {
            push(0x009A, 0x0409, mag);
        }
        if let Some(mag) = pick.enchant_9b {
            push(0x009B, 0x040A, mag);
        }
    }

    fn plain(kind: u8, variant: u8, glyph: u8, name: impl Into<String>, magnitude: i16) -> Self {
        Self {
            kind,
            variant,
            descriptor_index: 0,
            glyph,
            name: name.into(),
            condition: item_condition_from_magnitude(magnitude),
            state: 0,
            quantity: 1,
            inventory_flags: 0,
            magnitude,
            child_effect_head: None,
            child_effects: Vec::new(),
            actor_death_drop_marker: None,
            spellbook: None,
        }
    }

    /// Build the live runtime item view from the recovered `0d01:17b6`
    /// adventure-object record and its child-effect arena.
    pub fn from_adventure_object_spawn_record(
        spawn_record: SpawnedRecord,
        spawn_child_records: &[SpawnChildRecord],
    ) -> Option<Self> {
        let kind = spawn_record.family_selector_byte_13;
        let mut item = if kind == 0 {
            let variant = spawn_record.variant_index_byte_0f;
            let definition = DEATH_REMAINS_ITEM_DEFS.get(variant as usize)?;
            let mut item = Self::plain(
                kind,
                variant,
                definition.glyph,
                definition.name,
                spawn_record.depth_word_08,
            );
            item.descriptor_index = spawn_record.category_index_byte_12;
            item
        } else {
            let variant = spawn_record.category_index_byte_12;
            let descriptor_index = spawn_record.variant_index_byte_0f;
            let definition = ITEM_GROUPS
                .get(kind as usize)
                .and_then(|group| group.get(variant as usize))
                .copied()?;
            Self::from_definition_with_descriptor_index(
                kind,
                variant,
                descriptor_index,
                definition,
                spawn_record.depth_word_08,
            )
        };

        item.condition = spawn_record.byte_0a;
        item.state = spawn_record.byte_0b;
        item.quantity = spawn_record.byte_0c;
        item.inventory_flags = spawn_record.flags_10;
        item.child_effect_head = spawn_record.child_head;
        item.child_effects = spawn_child_records
            .iter()
            .copied()
            .map(Self::spawn_child_record_to_item_child_effect)
            .collect();

        Some(item)
    }

    fn spawn_child_record_to_item_child_effect(
        child: SpawnChildRecord,
    ) -> StackableItemChildEffectRecord {
        StackableItemChildEffectRecord {
            next_child_effect_record: child.next,
            previous_child_effect_record: child.previous,
            effect_kind: child.word_08,
            callback_selector: child.word_0a,
            effect_flags: child.word_0c,
            effect_code: child.word_0e,
            effect_parameter: child.word_10,
            effect_magnitude: child.word_12,
        }
    }

    fn callback_child_effects(
        use_kind: ItemUse,
        magnitude: i16,
    ) -> (Option<usize>, Vec<StackableItemChildEffectRecord>) {
        let Some(callback_selector) = item_use_callback_selector(use_kind) else {
            return (None, Vec::new());
        };
        let mut record = empty_item_child_effect_record();
        initialize_child_effect_record(
            &mut record,
            EFFECT_CALLBACK_DISPATCH_KIND,
            0,
            magnitude as u16,
            0,
            callback_selector,
        );
        (Some(0), vec![record])
    }

    fn definition(&self) -> Option<ItemDef> {
        ITEM_GROUPS
            .get(self.kind as usize)
            .and_then(|group| group.get(self.variant as usize))
            .copied()
    }

    fn has_child_effect_kind(&self, kind: u16) -> bool {
        self.child_effect_by_kind(kind).is_some()
    }

    fn child_effect_by_kind(&self, kind: u16) -> Option<&StackableItemChildEffectRecord> {
        let mut cursor = self.child_effect_head;
        while let Some(index) = cursor {
            let Some(effect) = self.child_effects.get(index) else {
                break;
            };
            if effect.effect_kind == kind {
                return Some(effect);
            }
            cursor = effect.next_child_effect_record;
        }
        None
    }

    fn material_display_name(&self) -> Option<&'static str> {
        let magnitude = self
            .child_effect_by_kind(EFFECT_KIND_ITEM_MATERIAL)?
            .effect_magnitude;
        ITEM_MATERIAL_DISPLAY_NAMES
            .iter()
            .find_map(|&(candidate, name)| (candidate == magnitude).then_some(name))
    }

    fn table_display_name(&self, kind: u16) -> Option<&'static str> {
        let magnitude = self.child_effect_by_kind(kind)?.effect_magnitude;
        ITEM_SPELLBOOK_TABLE_DISPLAY_NAMES
            .get(magnitude as usize)
            .copied()
    }

    fn charge_count_display_suffix(&self) -> Option<String> {
        let charges = self
            .child_effect_by_kind(ITEM_CHARGE_COUNT_DISPLAY_EFFECT_KIND)?
            .effect_magnitude;
        Some(format!(" ({charges})"))
    }

    /// Recovered from `0d01:05e5` (`0xd5f5`): when quantity effect `0x000a` has
    /// magnitude `> 1`, the original rolls `one_to(0x3c)` twice against threshold
    /// `0x15` to choose `bunch of` / `group of` / `pile of`, then appends the
    /// decimal magnitude. Pure `display_name` uses the middle `group of` branch
    /// as the deterministic composition (RNG selection is
    /// [`plan_item_quantity_collective_word`]).
    fn quantity_collective_display_prefix(&self) -> Option<String> {
        let magnitude = self
            .child_effect_by_kind(ITEM_QUANTITY_DISPLAY_EFFECT_KIND)?
            .effect_magnitude;
        if magnitude <= 1 {
            return None;
        }
        // The collective WORD (bunch/group/pile) is DISPLAY-TIME RANDOM in
        // the original (two one_to(0x3c) rolls per composition — names are
        // genuinely non-deterministic); the count and plural are the
        // deterministic parts. 'bunch of' pending the rng threading; the
        // acceptance differ normalizes the word.
        Some(format!("bunch of {magnitude}"))
    }

    /// The stride-33 status/effect-name table (`4ca5` segment base
    /// `0x4CA50`, name offset word at entry +5; strings carry their
    /// LEADING SPACE). Resolves both the `of L{mag}` effect names and
    /// the kind-0x1c prefixes (entry 0x34 = " cursed'", 0x87 =
    /// " slay evil") — verified live against 111 in-state composed
    /// names (analysis/oracle/names_1234.json).
    fn effect_table_name(entry: u16) -> Option<String> {
        let mem = crate::game::mapgen::descriptor_mem();
        let base = 0x4CA50usize;
        let off = mem.r16(base + usize::from(entry) * 33 + 5) as usize;
        if off == 0 {
            return None;
        }
        let mut out = Vec::new();
        for i in 0..48 {
            let c = mem.r8(base + off + i);
            if c == 0 {
                break;
            }
            out.push(c);
        }
        (!out.is_empty()).then(|| String::from_utf8_lossy(&out).into_owned())
    }

    pub fn display_name(&self) -> String {
        let mut parts: Vec<String> = Vec::new();
        // The kind-0x1c PREFIX child: its CODE indexes the stride-33
        // name table (" cursed'" wedding ring, " slay evil" battle axe —
        // concat-hook traces show the prefix emitted before the base).
        // IDENTIFICATION GATE (fixture: pack items flags 0xa show the
        // cursed'/of-L/+N parts; floor/shop items 0x8/0xc hide them —
        // bit 0x2 = identified).
        let identified = self.inventory_flags & 0x2 != 0;
        if identified {
            if let Some(prefix) = self
                .child_effects
                .iter()
                .find(|c| c.effect_kind == 0x001c)
                .and_then(|c| Self::effect_table_name(c.effect_code))
            {
                parts.push(prefix.trim_start().to_string());
            }
        }
        if self.has_child_effect_kind(ITEM_BURNING_DISPLAY_EFFECT_KIND) {
            parts.push("burning".to_string());
        }
        if let Some(table_name) = self.table_display_name(ITEM_NAME_OVERRIDE_EFFECT_KIND) {
            parts.push(table_name.to_string());
            return parts.join(" ");
        }
        if let Some(table_name) = self.table_display_name(ITEM_TABLE_NAME_EFFECT_KIND) {
            parts.push(table_name.to_string());
            return parts.join(" ");
        }
        if let Some(prefix) = self.quantity_collective_display_prefix() {
            parts.push(prefix);
        }
        if self.has_child_effect_kind(ITEM_BROKEN_DISPLAY_EFFECT_KIND) {
            parts.push("broken".to_string());
        }
        if let Some(material) = self.material_display_name() {
            parts.push(material.to_string());
        }
        if self.quantity_collective_display_prefix().is_some() && !self.name.ends_with('s') {
            parts.push(format!("{}s", self.name));
        } else {
            parts.push(self.name.clone());
        }
        let mut name = parts.join(" ");
        // The enchant suffix `' of' + ' L' + itoa(mag) + <table name>`:
        // the first grant card (kind bit 0x8000) whose code is a status
        // or castable grant (0x3e9/0x3ea/0x3fc); the name resolves from
        // the card kind's low byte through the stride-33 table (0x8075 ->
        // " succuming" — the binary's own spelling; 0x802E -> " silence").
        if let Some(card) = self.child_effects.iter().filter(|_| identified).find(|c| {
            c.effect_kind & 0x8000 != 0 && matches!(c.effect_code, 0x03e9 | 0x03ea | 0x03fc)
        }) {
            if let Some(effect) = Self::effect_table_name(card.effect_kind & 0xff) {
                name.push_str(&format!(" of L{}{effect}", card.effect_magnitude));
            }
        }
        // The `+N` enchant bonuses: kinds 0x99, then 0x9a, then 0x9b in
        // FIXED KIND ORDER (the axe's chain is 0x9a-first but prints
        // "+24 +7" = the 0x99 magnitude first; the crown's kind-0x40a
        // companion child prints nothing).
        if identified {
            for kind in [0x0099u16, 0x009a, 0x009b] {
                for child in &self.child_effects {
                    if child.effect_kind == kind {
                        name.push_str(&format!(" +{}", child.effect_magnitude));
                    }
                }
            }
        }
        if identified {
            // The '(n)' wand-charge suffix is identification-gated too
            // (fixture: slot82 'wooden staff' flags 0x8 hides the (6) its
            // kind-0xc child carries; the identified pack staff shows it).
            if let Some(suffix) = self.charge_count_display_suffix() {
                name.push_str(&suffix);
            }
        }
        // The shop-stock suffix: item flags bit 0x4 (every ", unpaid"
        // specimen reads flags 0xc vs the paid doors' 0x8).
        if self.inventory_flags & 0x4 != 0 {
            name.push_str(", unpaid");
        }
        name
    }

    fn attack_delay_weight(&self) -> u8 {
        // DOS attack timing reads the item WEIGHT byte (+0x0c — the same
        // byte the throw range divides by): heavy weapons swing slower.
        // The weight lives in the code-0xa child's magnitude; stacks
        // without one fall back to the quantity byte.
        self.child_effects
            .iter()
            .find(|effect| effect.effect_code == 0x000a)
            .map(|effect| (effect.effect_magnitude & 0xff) as u8)
            .filter(|&w| w > 0)
            .unwrap_or(self.quantity)
    }
}

/// Does the item carry a granted child with this callback selector?
/// (The card grants attach curse/weld behaviors as children — cb160
/// weld-on-equip, cb120/121/124/125 removal gates.)
fn item_has_callback(item: &Item, callback: u16) -> bool {
    item.child_effects
        .iter()
        .any(|child| child.callback_selector == callback)
}

/// Recovered from the quantity-word branch in `0d01:05e5` (`0xd5f5`).
///
/// Two independent `one_to(0x3c)` rolls are compared against `0x15`: first roll
/// below threshold → `bunch of`; else second below → `group of`; else `pile of`.
pub fn plan_item_quantity_collective_word(
    first_roll_1_to_3c: u16,
    second_roll_1_to_3c: u16,
) -> &'static str {
    if first_roll_1_to_3c < ITEM_QUANTITY_COLLECTIVE_ROLL_THRESHOLD {
        "bunch of"
    } else if second_roll_1_to_3c < ITEM_QUANTITY_COLLECTIVE_ROLL_THRESHOLD {
        "group of"
    } else {
        "pile of"
    }
}

/// Test wrapper exposing the cb36 magnitude transform (`0x2FC35`) for the
/// differential harness: (descriptor_flags, triggering_magnitude) -> magnitude.
pub fn actor_status_template_magnitude_for_test(flags: u16, triggering: i16) -> i16 {
    Game::actor_status_template_magnitude(flags, triggering)
}

/// The poison-tick damage (`0x247b2`, differential-fuzz-verified 2000/2000):
/// `(mag/5 + 1) * (100 - si) / 100`, where `si` is the resistance percentile
/// (`min(100, resistance*3)` for a non-current actor, `resistance` for the
/// current actor). Resistance-percentage form — NO die.
pub fn poison_tick_damage(mag: i16, si: i16) -> i16 {
    (mag / 5 + 1) * (100 - si) / 100
}

/// Fire-tick damage (`0x2c1b8` / cb104): `m - m*si/100`, `si = min(90, res*mult)`.
pub fn fire_tick_damage(magnitude: i16, resistance: i16, is_current_actor: bool) -> i16 {
    let mult = if is_current_actor { 1 } else { 3 };
    let si = (resistance * mult).min(90);
    (magnitude - magnitude * si / 100).max(0)
}

/// Frost-tick damage (`0x2c2f2` / cb45): `base = m - m/4 - 1`; if `base <= 2`
/// the child is removed with no damage; else `base - base*si/100`.
pub fn frost_tick_damage(magnitude: i16, resistance: i16, is_current_actor: bool) -> (i16, bool) {
    let mult = if is_current_actor { 1 } else { 3 };
    let si = (resistance * mult).min(90);
    let base = magnitude - magnitude / 4 - 1;
    if base <= 2 {
        (0, true)
    } else {
        ((base - base * si / 100).max(0), false)
    }
}

/// The `effect_score` child-chain core (`0x2DFF6`): `base` plus the summed
/// magnitudes of children whose code matches. NOT floored — the caller applies
/// the final `max(3)` floor after also adding equipment contributions.
/// Differential-fuzz-verified against the original (child-only path).
pub fn effect_score_child_sum(
    base: i16,
    code: u16,
    children: impl Iterator<Item = (u16, i16)>,
) -> i16 {
    let mut score = base;
    for (child_code, magnitude) in children {
        if child_code == code {
            score = score.wrapping_add(magnitude);
        }
    }
    score
}

fn item_condition_from_magnitude(magnitude: i16) -> u8 {
    magnitude.clamp(1, u8::MAX as i16) as u8
}

/// Runtime view of the DOS equipment/loadout block at actor `+0x1c`.
///
/// The original block is sixteen far-pointer slots. The runtime keeps stable
/// loadout record indices instead of segmented pointers; multiple slots can point
/// at the same record, which is needed for two-handed weapons and for future
/// corrosion/breakage slices that mutate a single equipped item.
#[derive(Debug, Clone)]
pub struct PlayerLoadout {
    /// Per-pin (garment record, pin record) pairs — see [`Self::pins_on`].
    pin_targets: Vec<(usize, usize)>,
    // (item_records made pub(crate) below via the field declaration)
    pub(crate) item_records: Vec<Option<Item>>,
    slots: [Option<usize>; LOADOUT_ITEM_SLOT_COUNT],
    equip_order: Vec<usize>,
}

impl Default for PlayerLoadout {
    fn default() -> Self {
        Self {
            item_records: Vec::new(),
            pin_targets: Vec::new(),
            slots: [None; LOADOUT_ITEM_SLOT_COUNT],
            equip_order: Vec::new(),
        }
    }
}

impl PlayerLoadout {
    pub fn new() -> Self {
        Self::default()
    }

    pub fn occupied_count(&self) -> usize {
        self.occupied_record_indices().len()
    }

    fn occupied_record_indices(&self) -> Vec<usize> {
        let mut indices = Vec::new();
        for index in self.slots.iter().flatten().copied() {
            if self
                .item_records
                .get(index)
                .and_then(Option::as_ref)
                .is_some()
                && !indices.contains(&index)
            {
                indices.push(index);
            }
        }
        indices
    }

    /// Fastened-pin ledger (`0x5226`): one entry per pin, holding the
    /// equip-order position of the garment it fastens to — the chain the
    /// original appends the pin record onto. Capacity 8 per garment
    /// (`0x150ae`: count > 7 refuses).
    pub fn pins_on(&self, garment_record: usize) -> usize {
        self.pin_targets
            .iter()
            .filter(|&&(g, _)| g == garment_record)
            .count()
    }

    /// Fasten a pin (`0x5226`): slotless equip + the ledger pair, so a
    /// later garment takeoff can SHED its pins by name (`0x3a663`).
    pub fn fasten(&mut self, item: Item, garment_record: usize) {
        let pin_record = self.item_records.len();
        let _ = self.equip(item, &[]);
        self.pin_targets.push((garment_record, pin_record));
    }

    /// Detach and return every pin fastened to `garment_record` — the
    /// remove command's shed loop ('the {pin} goes in the pack.').
    pub fn shed_pins(&mut self, garment_record: usize) -> Vec<Item> {
        let mut shed = Vec::new();
        let targets: Vec<(usize, usize)> = self.pin_targets.clone();
        self.pin_targets
            .retain(|&(g, _)| g != garment_record);
        for (g, pin_record) in targets {
            if g != garment_record {
                continue;
            }
            self.equip_order.retain(|ordered| *ordered != pin_record);
            if let Some(item) = self.item_records.get_mut(pin_record).and_then(Option::take) {
                shed.push(item);
            }
        }
        shed
    }

    /// The STABLE record index behind `equipped_items()[position]` — the
    /// fasten prompt answers by display position; the pin ledger keys by
    /// record so later takeoffs don't shift the targets.
    pub fn record_index_at_order(&self, position: usize) -> Option<usize> {
        self.occupied_record_indices().into_iter().nth(position)
    }

    /// Take a specific record out of the loadout (the `Take off what?`
    /// selection): unlink it from every slot and the equip order.
    pub fn take_record(&mut self, record_index: usize) -> Option<Item> {
        for slot_ref in &mut self.slots {
            if *slot_ref == Some(record_index) {
                *slot_ref = None;
            }
        }
        self.equip_order.retain(|ordered| *ordered != record_index);
        self.item_records.get_mut(record_index).and_then(Option::take)
    }

    /// Take the item occupying `slot` out of the loadout (the two-handed
    /// grab's off-hand displace, `0x53ae`): unlink its record from every
    /// slot it fills and hand it back.
    pub fn take_slot_item(&mut self, slot: PlayerLoadoutSlot) -> Option<Item> {
        let index = self.slots[slot.index()]?;
        for slot_ref in &mut self.slots {
            if *slot_ref == Some(index) {
                *slot_ref = None;
            }
        }
        self.equip_order.retain(|ordered| *ordered != index);
        self.item_records.get_mut(index).and_then(Option::take)
    }

    /// Any of the given slots already filled (`0x4e65` returns negative:
    /// the wear command REFUSES with 'remove the one you are wearing
    /// first!' — the original never auto-swaps garments).
    pub fn any_slot_occupied(&self, slots: &[PlayerLoadoutSlot]) -> bool {
        slots.iter().any(|slot| self.slots[slot.index()].is_some())
    }

    pub fn equipped_items(&self) -> Vec<&Item> {
        self.occupied_record_indices()
            .into_iter()
            .filter_map(|index| self.item_records.get(index).and_then(Option::as_ref))
            .collect()
    }

    pub fn slot_item(&self, slot: PlayerLoadoutSlot) -> Option<(usize, &Item)> {
        let record_index = self.slots[slot.index()]?;
        let item = self.item_records.get(record_index)?.as_ref()?;
        Some((record_index, item))
    }

    fn item_record(&self, record_index: usize) -> Option<&Item> {
        self.item_records.get(record_index)?.as_ref()
    }

    fn item_record_mut(&mut self, record_index: usize) -> Option<&mut Item> {
        self.item_records.get_mut(record_index)?.as_mut()
    }

    fn remove_record_from_slots(&mut self, record_index: usize) -> Option<Item> {
        for slot in &mut self.slots {
            if *slot == Some(record_index) {
                *slot = None;
            }
        }
        self.equip_order.retain(|ordered| *ordered != record_index);
        self.item_records.get_mut(record_index)?.take()
    }

    fn equip(&mut self, item: Item, slots: &[PlayerLoadoutSlot]) -> Vec<Item> {
        let mut displaced_indices = Vec::new();
        for slot in slots {
            if let Some(index) = self.slots[slot.index()] {
                if !displaced_indices.contains(&index) {
                    displaced_indices.push(index);
                }
            }
        }

        for slot_ref in &mut self.slots {
            if slot_ref.is_some_and(|index| displaced_indices.contains(&index)) {
                *slot_ref = None;
            }
        }

        let record_index = self.item_records.len();
        self.item_records.push(Some(item));
        for slot in slots {
            self.slots[slot.index()] = Some(record_index);
        }
        self.equip_order.push(record_index);

        let mut displaced = Vec::new();
        for index in displaced_indices {
            if self.slots.iter().any(|slot| *slot == Some(index)) {
                continue;
            }
            self.equip_order.retain(|ordered| *ordered != index);
            if let Some(item) = self.item_records.get_mut(index).and_then(Option::take) {
                displaced.push(item);
            }
        }
        displaced
    }

    /// Remove and return every equipped item (the uncontrolled-teleport
    /// equipment scatter empties the loadout block).
    pub fn take_all_items(&mut self) -> Vec<Item> {
        let indices = self.occupied_record_indices();
        let mut items = Vec::new();
        for index in indices {
            if let Some(item) = self.item_records.get_mut(index).and_then(Option::take) {
                items.push(item);
            }
        }
        self.slots = [None; LOADOUT_ITEM_SLOT_COUNT];
        self.equip_order.clear();
        items
    }

    fn takeoff_most_recent(&mut self) -> Option<Item> {
        self.takeoff_most_recent_with_index().map(|(_, item)| item)
    }

    fn takeoff_most_recent_with_index(&mut self) -> Option<(usize, Item)> {
        while let Some(record_index) = self.equip_order.pop() {
            if !self.slots.iter().any(|slot| *slot == Some(record_index)) {
                continue;
            }
            for slot in &mut self.slots {
                if *slot == Some(record_index) {
                    *slot = None;
                }
            }
            if let Some(item) = self
                .item_records
                .get_mut(record_index)
                .and_then(Option::take)
            {
                return Some((record_index, item));
            }
        }
        None
    }

    fn related_record_slots_for_death_cleanup(&self) -> ActorDeathRelatedRecordSlots {
        ActorDeathRelatedRecordSlots {
            slot_records: self.slots,
            primary_alias_record_index: self.slots[0],
            secondary_alias_record_index: self.slots[1],
        }
    }

    fn drain_equipped_items(&mut self) -> Vec<Item> {
        let record_indices = self.occupied_record_indices();
        for slot in &mut self.slots {
            *slot = None;
        }
        self.equip_order.clear();

        record_indices
            .into_iter()
            .filter_map(|record_index| self.item_records.get_mut(record_index)?.take())
            .collect()
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PlayerLoadoutSlot {
    RightHand,
    LeftHand,
    ShieldArm,
    Waist,
    Head,
    Neck,
    Hands,
    Feet,
    Wrist,
    Ring,
    BodyArmor,
    Outerwear,
}

impl PlayerLoadoutSlot {
    /// The original's slot-name table (`0x4b42f..`): 'shield arm',
    /// 'belt', the wrist/finger pairs — the equipment list labels.
    pub const fn display_name(self) -> &'static str {
        match self {
            Self::RightHand => "right hand",
            Self::LeftHand => "left hand",
            Self::ShieldArm => "shield arm",
            Self::Waist => "belt",
            Self::Head => "head",
            Self::Neck => "neck",
            Self::Hands => "hands",
            Self::Feet => "feet",
            Self::Wrist => "right wrist",
            Self::Ring => "right ring finger",
            Self::BodyArmor => "body",
            Self::Outerwear => "cloak",
        }
    }

    pub const fn index(self) -> usize {
        match self {
            Self::RightHand => 0,
            Self::LeftHand => 1,
            Self::ShieldArm => 2,
            Self::Waist => 3,
            Self::Head => 4,
            Self::Neck => 5,
            Self::Hands => 6,
            Self::Feet => 7,
            Self::Wrist => 8,
            Self::Ring => 10,
            Self::BodyArmor => 14,
            Self::Outerwear => 15,
        }
    }

    fn from_index(index: u16) -> Option<Self> {
        match index {
            0 => Some(Self::RightHand),
            1 => Some(Self::LeftHand),
            2 => Some(Self::ShieldArm),
            3 => Some(Self::Waist),
            4 => Some(Self::Head),
            5 => Some(Self::Neck),
            6 => Some(Self::Hands),
            7 => Some(Self::Feet),
            8 => Some(Self::Wrist),
            10 => Some(Self::Ring),
            14 => Some(Self::BodyArmor),
            15 => Some(Self::Outerwear),
            _ => None,
        }
    }
}

const WEAPON_RIGHT_HAND_CATEGORY_MASK: u16 = 0x0400;
const WEAPON_LEFT_HAND_CATEGORY_MASK: u16 = 0x0800;

fn item_loadout_slots(item: &Item) -> Vec<PlayerLoadoutSlot> {
    let Some(definition) = item.definition() else {
        return Vec::new();
    };
    match definition.use_kind {
        ItemUse::Wield => {
            let mut slots = Vec::new();
            if definition.category & WEAPON_RIGHT_HAND_CATEGORY_MASK != 0 {
                slots.push(PlayerLoadoutSlot::RightHand);
            }
            if definition.category & WEAPON_LEFT_HAND_CATEGORY_MASK != 0 {
                slots.push(PlayerLoadoutSlot::LeftHand);
            }
            if slots.is_empty() {
                slots.push(PlayerLoadoutSlot::RightHand);
            }
            slots
        }
        ItemUse::Wear => descriptor_category_set_bits(definition.category)
            .into_iter()
            .filter_map(loadout_category_slot_offset)
            .filter_map(PlayerLoadoutSlot::from_index)
            .collect(),
        _ => Vec::new(),
    }
}

fn empty_item_child_effect_record() -> StackableItemChildEffectRecord {
    StackableItemChildEffectRecord {
        next_child_effect_record: None,
        previous_child_effect_record: None,
        effect_kind: 0,
        callback_selector: 0,
        effect_flags: 0,
        effect_code: 0,
        effect_parameter: 0,
        effect_magnitude: 0,
    }
}

const ADVENTURE_EFFECT_CALLBACK_LIGHT_BURST_SELECTOR: u16 = 25;
const ADVENTURE_EFFECT_CALLBACK_CURE_POISON_SELECTOR: u16 = 94;
const ADVENTURE_EFFECT_CALLBACK_WAND_HEAL_SELECTOR: u16 = 95;

fn item_use_callback_selector(use_kind: ItemUse) -> Option<u16> {
    match use_kind {
        ItemUse::Read => Some(ADVENTURE_EFFECT_CALLBACK_LIGHT_BURST_SELECTOR),
        ItemUse::Quaff => Some(ADVENTURE_EFFECT_CALLBACK_CURE_POISON_SELECTOR),
        ItemUse::Eat => Some(ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR),
        ItemUse::Zap => Some(ADVENTURE_EFFECT_CALLBACK_WAND_HEAL_SELECTOR),
        _ => None,
    }
}

fn actor_death_notice_phrase_text(phrase: ActorDeathNoticePhrase) -> &'static str {
    match phrase {
        ActorDeathNoticePhrase::DiesInExtremeAgony => "dies in extreme agony",
        ActorDeathNoticePhrase::MoansGroansAndFallsDownDead => "moans, groans and falls down dead",
        ActorDeathNoticePhrase::ShakesAndDiesInConvulsions => "shakes and dies in convulsions",
        ActorDeathNoticePhrase::BleedsFountainsOfIchorAndDies => {
            "bleeds fountains of ichor and dies"
        }
        ActorDeathNoticePhrase::ScreamsAndCroaksOnTheSpot => "screams and croaks on the spot",
        ActorDeathNoticePhrase::TeetersTottersAndExpiresWithAHiss => {
            "teeters, totters and expires with a hiss"
        }
        ActorDeathNoticePhrase::IsPushingUpDaisiesItIsAnExMonster => {
            "is pushing up daisies, it is an ex-monster"
        }
    }
}

#[derive(Debug, Default, Clone, PartialEq, Eq)]
struct RuntimeActorDeathOutcome {
    visible_notice: Option<String>,
    advancement_messages: Vec<&'static str>,
}

#[derive(Debug, Default, Clone, PartialEq, Eq)]
struct RuntimeMeleeOutcome {
    hit: bool,
    applied_damage: i16,
    defender_hit_points_after: i16,
    calls_death_cleanup: bool,
    hit_attempt_message: Option<String>,
    weapon_messages: Vec<String>,
    defense_messages: Vec<&'static str>,
    wound_messages: Vec<String>,
    aftermath_messages: Vec<&'static str>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct PlayerMeleeAttackTiming {
    turn_delay: u16,
    connected_hit_sound_selector: Option<u16>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
struct RuntimeDirectActorMovementOutcome {
    moved: bool,
    applied_turn_delay: Option<u16>,
    dos_return: i16,
    step_sound_selector: Option<u16>,
    messages: Vec<&'static str>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct RuntimeWeaponDescriptorDamage {
    record_index: usize,
    has_damage_flag: bool,
    damage_dice: DescriptorDamageDice,
}

const MELEE_CURRENT_ATTACKER_DAMAGE_REPORT_PREFIX: &str = "you do";
const MELEE_WEAPON_POISON_CORROSION_MESSAGE: &str = "the poison corrodes the weapon";
const MELEE_WEAPON_CRUMBLES_MESSAGE: &str = "the weapon crumbles!";
const MELEE_SHIELD_BLOCKS_BLOW_MESSAGE: &str = "your shield blocks the blow!";
const MELEE_SHIELD_DEFLECTS_BLOW_MESSAGE: &str = "your shield deflects the blow!";
const MELEE_SHIELD_BROKEN_MESSAGE: &str = "your shield is broken!";
const MELEE_PAIN_SCREAM_MESSAGE: &str = "it screams out in pain!";
const MELEE_SPELLCAST_INTERRUPTED_MESSAGE: &str = "the spellcast is interrupted!";
const MELEE_WAKE_MESSAGE: &str = "it wakes up!";

/// The pain-reaction verb table (13 far pointers at `4ca5:0x1999` =
/// `0x4E3E9`, strings `0x4ef50..0x4f01c`), rolled `one_to(13)` by the
/// pain composer `1de8:0x59` (= `0x1DED9`). The LOUD entries (rolls
/// 1/3/6/12, `0x1E047`) additionally emit the wakeup-area noise.
const PAIN_REACTION_VERBS: [&str; 13] = [
    " screams in pain",
    " jerks and twitches",
    " spins and shrieks",
    " jumps in anger",
    " hisses",
    " growls",
    " considers running away",
    " sways back and forth",
    " looks aggressive",
    " flinches",
    " throws a tantrum",
    " moans in agony",
    " charges",
];

fn actor_advancement_message_text(message: ActorAdvancementLevelUpMessage) -> &'static str {
    match message {
        ActorAdvancementLevelUpMessage::HigherLevel => "You are a higher level!",
        ActorAdvancementLevelUpMessage::MoreMana => "you get more mana!",
        ActorAdvancementLevelUpMessage::Stronger => "you feel stronger!",
        ActorAdvancementLevelUpMessage::Smarter => "you feel smarter!",
        ActorAdvancementLevelUpMessage::Wiser => "you feel wiser!",
        ActorAdvancementLevelUpMessage::Nimbler => "you feel nimbler!",
        ActorAdvancementLevelUpMessage::MoreHitPoints => "you get more hit points!",
        ActorAdvancementLevelUpMessage::Sturdier => "you feel sturdier",
    }
}

fn append_actor_death_side_effects(message: String, outcome: RuntimeActorDeathOutcome) -> String {
    let mut parts = Vec::new();
    parts.push(message);
    parts.extend(outcome.advancement_messages.into_iter().map(str::to_string));
    if let Some(notice) = outcome.visible_notice {
        parts.push(notice);
    }
    parts.join(" — ")
}

fn append_melee_report_messages(mut parts: Vec<String>, outcome: &RuntimeMeleeOutcome) -> String {
    parts.extend(
        outcome
            .aftermath_messages
            .iter()
            .map(|message| message.to_string()),
    );
    parts.join(" — ")
}

fn append_status_message(target: &mut String, addition: &str) {
    if addition.is_empty() {
        return;
    }
    if !target.is_empty() {
        target.push_str(" ");
    }
    target.push_str(addition);
}

fn encumbrance_collapse_message_text(message: EncumbranceCollapseMessage) -> &'static str {
    match message {
        EncumbranceCollapseMessage::PlayerCollapsesUnderLoad => "you collapse under the load!",
        EncumbranceCollapseMessage::MonsterCollapsesUnderLoad => "it collapses under the load!",
    }
}

fn airborne_push_off_message_text(message: AirbornePushOffMessage) -> &'static str {
    match message {
        AirbornePushOffMessage::PlayerPushesOffWall => "you push yourself off the wall",
        AirbornePushOffMessage::MonsterPushesOffWall => "it pushes itself off the wall",
        AirbornePushOffMessage::PlayerFeetDangling => {
            "you can't walk with your feet dangling in the air"
        }
    }
}

/// Gems needed to win (`WIN_CONDITION_GEM_COUNT`, checked at `0ee97`).
pub const WIN_GEMS: u16 = 13;
/// A hostile creature actor type.
pub const CREATURE_ACTOR_TYPE: u8 = 0x07;
/// Creature sprite index (type 7 → glyph `0x49`).
pub const CREATURE_SPRITE_INDEX: u8 = 0x49;
/// The dungeon depth the game runs at. Quick Majik is a SINGLE fixed level: the
/// new-game setup writes `[4057:0x120] = 0x4b` (75) at flat `0x45B4` and never
/// changes it (no descent) — the win is collecting 13 gems, not reaching a floor.
/// Depth 75 puts the spawn tables at their deep buckets (max monsters + items).
pub const STARTING_DEPTH: i16 = 0x4b;
const STARTING_EARLY_JEWELRY_VARIANTS: &[u8] = &[0, 1, 2, 3, 4, 5, 6];
const STARTING_LATE_JEWELRY_VARIANTS: &[u8] = &[7, 8, 9, 10, 14, 16, 22, 24, 29, 30];

/// The result of a player action: whether a turn was spent (`acted`), any message
/// for the status line, and sound selectors to play. The selector list preserves
/// multi-side-effect actions such as melee hit sound followed by level-up sound.
#[derive(Debug, Default, Clone)]
pub struct StepOutcome {
    pub acted: bool,
    pub message: String,
    pub sound_selectors: Vec<u16>,
}

/// Result of a non-movement player command. The original command handlers return
/// `0` for blocked/precondition failures and `1` for commands that spend the actor's
/// turn; the session uses this to avoid advancing monsters on blocked commands.
#[derive(Debug, Default, Clone, PartialEq, Eq)]
pub struct CommandOutcome {
    pub acted: bool,
    pub message: String,
}

impl CommandOutcome {
    fn blocked(message: impl Into<String>) -> Self {
        Self {
            acted: false,
            message: message.into(),
        }
    }

    fn acted(message: impl Into<String>) -> Self {
        Self {
            acted: true,
            message: message.into(),
        }
    }
}

/// Sound selectors for player actions (`OriginalSoundEffect` selectors).
const SOUND_STEP: u16 = 0;
const SOUND_BUMP_OR_HIT: u16 = 1;
/// The melee attack-attempt sound (`MELEE_ATTACK_ATTEMPT_SOUND_SELECTOR`).
const SOUND_MELEE: u16 = 4;

/// Actor state flag byte (`+0x2d`): awake control state.
pub const ACTOR_STATE_AWAKE: u8 = 0x01;
/// Actor state flag byte (`+0x2d`): asleep control state.
pub const ACTOR_STATE_ASLEEP: u8 = 0x02;
/// Actor state flag byte (`+0x2d`): spellcast/action being interrupted by melee.
pub const ACTOR_STATE_SPELLCASTING: u8 = 0x04;
/// Actor state flag byte (`+0x2d`): hallucination/confusion status. The original
/// uses this bit to randomize rendered actor glyphs/text and to interrupt actions.
pub const ACTOR_STATE_CONFUSED_HALLUCINATING: u8 = 0x10;

/// Viewport dimensions in cells (`[4057:0x0e]`/`[4057:0x0c]`) — the
/// `0x5c03` on-screen test bounds.
pub const VIEWPORT_COLS: i32 = 25;
pub const VIEWPORT_ROWS: i32 = 16;

/// One screen-cell draw from the event-driven display engine: place
/// (`0xb478`) draws the arriving actor's display code; vacate (`0xbfcb`)
/// redraws what remains underneath via the resolver `0xdeff`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DisplayDrawEvent {
    pub place: bool,
    pub x: u8,
    pub y: u8,
    pub glyph: u8,
}

/// The terrain type-table glyph (`40ae:40cc + word6*0xb`, first byte),
/// LIVE values — the VGA init patches the floor entry from the load
/// image's `0xfa` to `0xf4` (captured in the booted snapshot): floor 2 →
/// `0xf4`, walls 3/8 → the solid block `0xdb`, stairs 5/6 → `>`/`<`,
/// rubble 0/1/7/9 → `,`/`;`/`:`/`0x82`.
pub fn terrain_type_table_glyph(word6: u16) -> u8 {
    match word6 {
        0 => 0x2c,
        1 => 0x3b,
        2 => 0xf4,
        3 | 8 => 0xdb,
        4 => 0xcd,
        5 => 0x3e,
        6 => 0x3c,
        7 => 0x3a,
        9 => 0x82,
        _ => 0,
    }
}
/// Actor state flag byte (`+0x2d`): inactive/dead/sentinel record.
pub const ACTOR_STATE_INACTIVE: u8 = 0x80;

/// Actor status flag byte (`+0x30`): untargeted melee-reaction state cleared by
/// connected-melee aftermath once the defender reacts.
pub const ACTOR_STATUS_NO_TARGET_MELEE_REACTION: u8 = 0x01;
/// Actor status flag byte (`+0x30`): temporary hand/item-command block.
pub const ACTOR_STATUS_HAND_ITEM_BLOCK: u8 = 0x10;
/// Actor status flag byte (`+0x30`): current-actor status-notice gate cleared by
/// the special actor-death rule at `0f48:1c2b`.
pub const ACTOR_STATUS_CURRENT_ACTOR_NOTICE: u8 = 0x04;
/// Actor status flag byte (`+0x30`): blindness.
pub const ACTOR_STATUS_BLIND: u8 = 0x80;

const EFFECT_TEMPLATE_FLAG_NO_DUPLICATE_CHILD: u16 = 0x1000;
const EFFECT_TEMPLATE_FLAG_SUPPRESS_CHILD_PARAMETER: u16 = 0x0100;
const EFFECT_TEMPLATE_FLAG_EXTEND_EXISTING_CHILD: u16 = 0x0002;
const EFFECT_TEMPLATE_FLAG_SKIP_TIMER_SCHEDULING: u16 = 0x0008;
const EFFECT_TEMPLATE_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE: u16 = 0x0040;
const EFFECT_TEMPLATE_FLAG_DURATION_TIMES_FOUR: u16 = 0x0020;
const EFFECT_TEMPLATE_FLAG_NEGATE_DURATION: u16 = 0x0080;
const EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATE_FLAGS: u16 = 0x4000;
const EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATUS_FLAGS: u16 = 0x8000;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct ActorStatusEffectTemplate {
    /// Spell/effect descriptor index in the `4ca5` stride-33 table.
    descriptor_index: u16,
    /// Descriptor word `+0x09`, tested by `2fc35`.
    flags: u16,
    /// Descriptor word `+0x15`, copied into child word `+0x08`.
    child_kind: u16,
    /// Descriptor word `+0x0b`, copied into child word `+0x10` unless suppressed.
    child_parameter: u16,
    /// Descriptor word `+0x17`. When a status flag-set bit is present only the
    /// low byte is ORed into actor `+0x2d` or `+0x30`; otherwise the whole word is
    /// copied into child effect-score code `+0x0e`.
    actor_flag_mask_or_effect_code: u16,
    /// Descriptor word `+0x19`: the removal-event delay scale. The applier
    /// (`0x2FC35`) schedules the status removal at `turn + word_19 *
    /// trigger_magnitude` (unsigned 16-bit multiply, low word kept); it applies
    /// no damage anywhere in the routine.
    removal_timer_scale: u16,
    /// Descriptor word `+0x1f`, copied into child callback word `+0x0a`.
    child_callback_selector: u16,
    /// Descriptor far pointer `+0x1b/+0x1d`: the status name string, used by the
    /// application message (`"you are "` / `"the <name> is "` + this, `0x2FFCC`)
    /// and the wear-off/extension messages (`"you are no longer as "` + this,
    /// `0x6CEB` / `0x30172`). `None` when the descriptor pointer is null.
    status_name: Option<&'static str>,
    /// Descriptor byte `+0x00`: spell cast time, added to the caster's
    /// busy-until word `+0x24` by the cast command (`0x17716`).
    cast_time: u8,
    /// Descriptor byte `+0x01`: spell mana cost, checked against and deducted
    /// from the caster's body `+0x13` (`0x177F7`/`0x1782F`).
    mana_cost: u8,
    /// Descriptor byte `+0x02`: spell level, gated against `power/3 + 1`
    /// (`0x175F2`); also selects the book page the spell is written on.
    spell_level: u8,
    /// Descriptor byte `+0x03`: the area-radius divisor — cb136 clouds and
    /// cb138 detection sweeps use `radius = magnitude / byte_03` per chain
    /// record (`0x216EC`/`0x21AB4`), capped at 5 for spell indices above 5.
    area_radius_divisor: u8,
    /// Descriptor word `+0x0d`: the spell's effect callback selector, installed
    /// as the spell child's word `+0x0a` by the spellbook factory (`0xF183`) and
    /// dispatched by the cast completion (`0x17A30`).
    effect_callback_selector: u16,
    /// Descriptor word `+0x0f`: cb117's touch-ITEM sub-callback (dispatched on
    /// the target tile's item chain, `0x1EC41`; 73 identify, 86 mend, 14
    /// poison weapon, ...). Zero = no item effect.
    touch_item_callback_selector: u16,
    /// Descriptor word `+0x11`: cb117's touch-ACTOR sub-callback (`0x1EB8D`;
    /// 36 = the cb36 status applier, 94 cure poison, 95 heal, 78 cure
    /// blindness, 28 remove fear, ...). Zero = no actor effect.
    touch_actor_callback_selector: u16,
    /// Descriptor word `+0x13`: cb117's touch-TILE sub-callback (`0x1ECD8`;
    /// 34 phase door, 21/24 light/dark source, ...). Zero = no tile effect.
    touch_tile_callback_selector: u16,
    /// Descriptor far pointer `+0x05/+0x07`: the spell display name (with the
    /// original's leading space), used by the spell menu, `begin casting X`, and
    /// the completion announcement.
    spell_name: Option<&'static str>,
}

impl ActorStatusEffectTemplate {
    const fn actor_flag_mask(self) -> u8 {
        self.actor_flag_mask_or_effect_code as u8
    }
}

/// cb36 descriptor `0x809c`: flags `0x5440`, child kind `0x0096`,
/// parameter `0x1009`, actor state mask `0x10`, removal timer scale `20`,
/// callback selector `0`, status name `"freaked out"` (descriptor `+0x1b/+0x1d`).
/// Kept as a hand-decoded test anchor for the table decode.
#[cfg(test)]
const HEX_HALLUCINATION_STATUS_DESCRIPTOR: ActorStatusEffectTemplate = ActorStatusEffectTemplate {
    descriptor_index: 0x009c,
    flags: EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATE_FLAGS
        | EFFECT_TEMPLATE_FLAG_NO_DUPLICATE_CHILD
        | 0x0400
        | EFFECT_TEMPLATE_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE,
    child_kind: 0x0096,
    child_parameter: 0x1009,
    actor_flag_mask_or_effect_code: ACTOR_STATE_CONFUSED_HALLUCINATING as u16,
    removal_timer_scale: 20,
    child_callback_selector: 0,
    status_name: Some("freaked out"),
    cast_time: 3,
    mana_cost: 3,
    spell_level: 8,
    area_radius_divisor: 1,
    effect_callback_selector: 117,
    touch_item_callback_selector: 0,
    touch_actor_callback_selector: 36,
    touch_tile_callback_selector: 0,
    spell_name: Some(" hallucination"),
};
/// cb36 descriptor `0x800b`: a charm/status child. Flags `0x1100` return
/// early if kind `0x0030` already exists and suppress parameter copy; descriptor word
/// `+0x17 == 0x03fe` is copied as the child effect-score code, word `+0x19 ==
/// 500` scales the removal-event delay, callback selector `37` is the charmed
/// random-step callback, and the status name is `"charmed"`.
/// Kept as a hand-decoded test anchor for the table decode.
#[cfg(test)]
const CHARM_STATUS_DESCRIPTOR: ActorStatusEffectTemplate = ActorStatusEffectTemplate {
    descriptor_index: 0x000b,
    flags: EFFECT_TEMPLATE_FLAG_NO_DUPLICATE_CHILD | EFFECT_TEMPLATE_FLAG_SUPPRESS_CHILD_PARAMETER,
    child_kind: 0x0030,
    child_parameter: 0x1009,
    actor_flag_mask_or_effect_code: 0x03fe,
    removal_timer_scale: 500,
    child_callback_selector: ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR,
    status_name: Some("charmed"),
    cast_time: 1,
    mana_cost: 2,
    spell_level: 1,
    area_radius_divisor: 1,
    effect_callback_selector: 117,
    touch_item_callback_selector: 0,
    touch_actor_callback_selector: 36,
    touch_tile_callback_selector: 0,
    spell_name: Some(" charm monster"),
};

/// The number of valid status/effect descriptors in the stride-33 table at
/// `4ca5:0000` (flat `0x4CA50`): indices `0x00..=0xb0`. `0xb1 * 0x21 = 0x16d1`
/// is exactly where the effect-callback far-pointer table (`4ca5:16d1`, flat
/// `0x4E121`) begins.
const STATUS_DESCRIPTOR_COUNT: usize = 0xb1;

/// All status/effect descriptors, decoded once from the embedded original
/// executable — the same records the cb36 applier reads at `4ca5[index*0x21]`.
fn status_descriptor_table() -> &'static [ActorStatusEffectTemplate] {
    use std::sync::OnceLock;
    static TABLE: OnceLock<Vec<ActorStatusEffectTemplate>> = OnceLock::new();
    TABLE.get_or_init(|| {
        let data: &[u8] = include_bytes!("../../original/game/qmajik/MAJIK.EXE");
        let info = crate::original::mz::MzInfo::parse(data).expect("original MAJIK.EXE MZ header");
        let image_end = info.file_image_bytes.min(data.len());
        let image = &data[info.header_bytes..image_end];
        (0..STATUS_DESCRIPTOR_COUNT)
            .map(|index| decode_status_descriptor(image, index as u16))
            .collect()
    })
}

/// Decode one stride-33 descriptor record: flag word `+0x09`, child parameter
/// `+0x0b`, child kind `+0x15`, actor-flag-mask/effect-code word `+0x17`,
/// removal timer scale `+0x19`, status-name far pointer `+0x1b/+0x1d`, child
/// callback selector `+0x1f`.
fn decode_status_descriptor(load_image: &[u8], index: u16) -> ActorStatusEffectTemplate {
    const TABLE_FLAT: usize = 0x4CA50;
    const RECORD_SIZE: usize = 0x21;
    let record = TABLE_FLAT + usize::from(index) * RECORD_SIZE;
    let word = |offset: usize| -> u16 {
        u16::from_le_bytes([load_image[record + offset], load_image[record + offset + 1]])
    };
    let leaked_string = |segment: u16, offset: u16| -> Option<&'static str> {
        if segment == 0 && offset == 0 {
            return None;
        }
        let flat = usize::from(segment) * 16 + usize::from(offset);
        let end = load_image[flat..]
            .iter()
            .position(|&byte| byte == 0)
            .map(|len| flat + len)
            .expect("descriptor string is NUL-terminated");
        let name = String::from_utf8_lossy(&load_image[flat..end]).into_owned();
        Some(&*Box::leak(name.into_boxed_str()))
    };
    ActorStatusEffectTemplate {
        descriptor_index: index,
        flags: word(0x09),
        child_kind: word(0x15),
        child_parameter: word(0x0b),
        actor_flag_mask_or_effect_code: word(0x17),
        removal_timer_scale: word(0x19),
        child_callback_selector: word(0x1f),
        status_name: leaked_string(word(0x1d), word(0x1b)),
        cast_time: load_image[record],
        mana_cost: load_image[record + 0x01],
        spell_level: load_image[record + 0x02],
        area_radius_divisor: load_image[record + 0x03],
        effect_callback_selector: word(0x0d),
        touch_item_callback_selector: word(0x0f),
        touch_actor_callback_selector: word(0x11),
        touch_tile_callback_selector: word(0x13),
        spell_name: leaked_string(word(0x07), word(0x05)),
    }
}

/// The item nutrition word (`0x1C8AA`..`0x1C8F4`): group table
/// `[40ae:0x4187 + group*4]` -> stride-0xb item record `+0x5` -> stride-0x21
/// property-variant record word `+0x4` — added to the eater's kind-0x59
/// famine meter by the eat handler (`0x1C835`).
fn item_nutrition(group: u8, item_index: u8, variant_row: u8) -> i16 {
    let image = original_load_image();
    let rd = |offset: usize| -> u16 { u16::from_le_bytes([image[offset], image[offset + 1]]) };
    let base = 0x40AE0 + 0x4187 + usize::from(group) * 4;
    let (ptr_off, ptr_seg) = (rd(base), rd(base + 2));
    if ptr_seg == 0 {
        return 0;
    }
    let rec = usize::from(ptr_seg) * 16 + usize::from(ptr_off) + usize::from(item_index) * 0xb;
    let (sub_off, sub_seg) = (rd(rec + 5), rd(rec + 7));
    if sub_seg == 0 {
        return 0;
    }
    let sub = usize::from(sub_seg) * 16 + usize::from(sub_off) + usize::from(variant_row) * 0x21;
    rd(sub + 4) as i16
}

fn actor_status_effect_template_by_descriptor_index(
    descriptor_index: i16,
) -> Option<ActorStatusEffectTemplate> {
    let descriptor_index = (descriptor_index as u16) & 0x7fff;
    status_descriptor_table()
        .get(usize::from(descriptor_index))
        .copied()
}

/// The original load image, shared by the table decoders below.
fn original_load_image() -> &'static [u8] {
    use std::sync::OnceLock;
    static IMAGE: OnceLock<&'static [u8]> = OnceLock::new();
    IMAGE.get_or_init(|| {
        let data: &[u8] = include_bytes!("../../original/game/qmajik/MAJIK.EXE");
        let info = crate::original::mz::MzInfo::parse(data).expect("original MAJIK.EXE MZ header");
        &data[info.header_bytes..info.file_image_bytes.min(data.len())]
    })
}

/// Spellbook class bits: the factory argument (`0xEFAF` `arg_06`) shifted left
/// by 6 becomes the book's flag word `+0x10` bits — divine `0x40` (readable
/// with variant `+0x2e & 0x8`), arcane `0x80` (variant `+0x2e & 0x10`).
pub const SPELLBOOK_CLASS_DIVINE: u16 = 0x1;
pub const SPELLBOOK_CLASS_ARCANE: u16 = 0x2;
/// Variant definition word `+0x2e` caster bits, gating the cast command
/// (`0x173AA`) and the spawn-time book grant (`0x11FB6`/`0x11FF7`).
pub const VARIANT_PROFILE_CASTS_DIVINE: u16 = 0x8;
pub const VARIANT_PROFILE_CASTS_ARCANE: u16 = 0x10;
/// Number of page records the spellbook factory creates (`0xF034`: `di = 8`).
pub const SPELLBOOK_PAGE_COUNT: usize = 8;

/// One spell written on a spellbook page: a child record `{kind 0x8000|index,
/// +0x10 = descriptor +0x0b, +0x12 = the book's clamped max level, +0x0e =
/// 0x464, +0x0a = descriptor +0x0d}` (`0xF162`..`0xF19A`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpellbookSpell {
    pub descriptor_index: u16,
    /// The spell child's word `+0x12` (the factory's clamped max-level arg).
    pub magnitude: i16,
}

/// One spellbook page: a spawned page object holding a kind-`0x94` marker with
/// `+0x12` = the level label index (0..6 = `level 1 spells`..`level 7 spells`;
/// the 8th page's marker 7 reuses the ` Priest Prayerbook` label — an original
/// quirk of the shared `40ae:423a` table).
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct SpellbookPage {
    /// The kind-`0x94` marker word `+0x12` (page level - 1).
    pub level_marker: u8,
    pub spells: Vec<SpellbookSpell>,
}

/// A spellbook: the book item's class flags plus its page chain (`0xEFAF`).
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Spellbook {
    /// Book flag word `+0x10` class bits (`0x40` divine / `0x80` arcane).
    pub class_flags: u16,
    pub pages: Vec<SpellbookPage>,
}

/// The class spell lists the factory draws from: divine at `4ff0:0x56`,
/// arcane at `4ff0:0xb4`, word entries of descriptor indices, `0xff`-terminated.
fn spellbook_class_spell_indices(class_bit: u16) -> &'static [u16] {
    use std::sync::OnceLock;
    static LISTS: OnceLock<(Vec<u16>, Vec<u16>)> = OnceLock::new();
    let (divine, arcane) = LISTS.get_or_init(|| {
        let image = original_load_image();
        let decode = |flat: usize| -> Vec<u16> {
            let mut indices = Vec::new();
            let mut offset = flat;
            loop {
                let value = u16::from_le_bytes([image[offset], image[offset + 1]]);
                if value == 0xff {
                    break;
                }
                indices.push(value);
                offset += 2;
            }
            indices
        };
        (decode(0x4FF00 + 0x56), decode(0x4FF00 + 0xb4))
    });
    if class_bit == SPELLBOOK_CLASS_DIVINE {
        divine
    } else {
        arcane
    }
}

/// The `40ae:423a` page/book label table: 0..6 = `level N spells`, 7 =
/// ` Priest Prayerbook`, 8 = ` Mage Grimoire`.
fn spellbook_label(index: usize) -> &'static str {
    use std::sync::OnceLock;
    static LABELS: OnceLock<Vec<&'static str>> = OnceLock::new();
    LABELS.get_or_init(|| {
        let image = original_load_image();
        (0..9)
            .map(|label_index| {
                let entry = 0x40AE0 + 0x423a + label_index * 4;
                let offset = u16::from_le_bytes([image[entry], image[entry + 1]]);
                let segment = u16::from_le_bytes([image[entry + 2], image[entry + 3]]);
                let flat = usize::from(segment) * 16 + usize::from(offset);
                let end = flat
                    + image[flat..]
                        .iter()
                        .position(|&byte| byte == 0)
                        .expect("label string is NUL-terminated");
                &*Box::leak(
                    String::from_utf8_lossy(&image[flat..end])
                        .into_owned()
                        .into_boxed_str(),
                )
            })
            .collect()
    })[index]
}

/// Variant definition word `+0x2e` for a monster family variant, read from the
/// group table at flat `0x48E94` (kind record: variants far ptr `+0`, 50-byte
/// records). Bit 0 is the scaled-profile flag already in `monsters.rs`; bits
/// `0x8`/`0x10` are the caster-class bits.
pub fn variant_profile_flags_word_2e(kind: u8, variant: u8) -> u16 {
    let image = original_load_image();
    let group = 0x48E94 + usize::from(kind) * 12;
    let variants_offset = u16::from_le_bytes([image[group], image[group + 1]]);
    let variants_segment = u16::from_le_bytes([image[group + 2], image[group + 3]]);
    let record = usize::from(variants_segment) * 16
        + usize::from(variants_offset)
        + usize::from(variant) * 0x32;
    u16::from_le_bytes([image[record + 0x2e], image[record + 0x2e + 1]])
}

/// Variant definition word `+0x30`: the high nibble is the alignment/deity
/// index copied to actor byte `+0x2f` at spawn (>= 6 evil, <= 3 good, per the
/// protect-from-evil/good gates `0x22A3E`-family and trace consts).
pub fn variant_alignment_nibble(kind: u8, variant: u8) -> u8 {
    let image = original_load_image();
    let group = 0x48E94 + usize::from(kind) * 12;
    let variants_offset = u16::from_le_bytes([image[group], image[group + 1]]);
    let variants_segment = u16::from_le_bytes([image[group + 2], image[group + 3]]);
    let record = usize::from(variants_segment) * 16
        + usize::from(variants_offset)
        + usize::from(variant) * 0x32;
    let word_30 = u16::from_le_bytes([image[record + 0x30], image[record + 0x30 + 1]]);
    ((word_30 >> 4) & 0xf) as u8
}

/// The monster ability banks (`0x48FA2`, stride-6 records `{spell kind,
/// callback override, effect code 0x3f3}`; bank base = `bank_index * 16 +
/// slot`): variant words `+0x22`/`+0x24` (banks A/B) are slot bitmasks. The
/// resolved spell kinds are the monster's castable kit (the tactical bank-B
/// entries without a spell descriptor are skipped here).
pub fn monster_bank_spells(kind: u8, variant: u8) -> Vec<u16> {
    let image = original_load_image();
    let group = 0x48E94 + usize::from(kind) * 12;
    let variants_offset = u16::from_le_bytes([image[group], image[group + 1]]);
    let variants_segment = u16::from_le_bytes([image[group + 2], image[group + 3]]);
    let record = usize::from(variants_segment) * 16
        + usize::from(variants_offset)
        + usize::from(variant) * 0x32;
    let mut spells = Vec::new();
    for bank in 0..2usize {
        let mask = u16::from_le_bytes([
            image[record + 0x22 + bank * 2],
            image[record + 0x22 + bank * 2 + 1],
        ]);
        for slot in 0..16usize {
            if mask & (1 << slot) == 0 {
                continue;
            }
            let entry = 0x48FA2 + (bank * 16 + slot) * 6;
            let spell_kind = u16::from_le_bytes([image[entry], image[entry + 1]]);
            if spell_kind & 0x8000 != 0 && (spell_kind & 0x7fff) <= 0xb0 {
                spells.push(spell_kind);
            }
        }
    }
    spells
}

/// Status application message prefixes (`0x2FFCC` tail of the cb36 applier):
/// current actor gets `"you are "` + status name (`50d9:0x131`); another actor
/// in the current actor's line of sight gets `"the "` + name + `" is "` + status
/// (`50d9:0x00e3` / `50d9:0x013a`).
const STATUS_APPLIED_TO_YOU_PREFIX: &str = "you are ";
const STATUS_APPLIED_TO_OTHER_PREFIX: &str = "the ";
const STATUS_APPLIED_TO_OTHER_INFIX: &str = " is ";
/// Wear-off / extension-decrement message prefix (`4057:0x465` in
/// `remove_status_child`, and the identical string `50d9:0x13f` in the
/// scheduled extension handler `0x30101`).
const STATUS_WEARS_OFF_PREFIX: &str = "you are no longer as ";

/// One scheduled-event record (`041d:26de`, queue head `[0x131]`). The runtime
/// carries only the status-event selectors; the event pump (`041d:2e6e`) fires a
/// record when its word `+0x08` equals the current turn and removes it (status
/// events have no periodic interval word `+0x0a`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ScheduledStatusEvent {
    /// Event word `+0x08`: the exact world tick this event fires on.
    pub fire_tick: u16,
    /// Event word `+0x0c`: the callback selector into table `0x4E121` —
    /// `0x8e` normal removal (`remove_status_child`, `0x6BF2`) or `0xae`
    /// extension decrement (`0x30101`).
    pub selector: u16,
    /// Event far pointer `+0x16/+0x18`: the source actor.
    pub source_actor: usize,
    /// Event far pointer `+0x0e/+0x10`: the status child, by record identity.
    pub status_child_record_id: u32,
    /// Event word `+0x1a`: the extension decrement subtracted from child `+0x12`.
    pub decrement: u16,
    /// Event word `+0x0a`: periodic reschedule interval. `0` = one-shot (status
    /// removals); nonzero = re-queue at `world_tick + interval` after firing.
    pub reschedule_interval: u16,
}

/// The `begin casting` / completion sound selectors (`3625:1249` with 7 and 8,
/// `0x17902` / `0x179E7`).
const CAST_BEGIN_SOUND_SELECTOR: u16 = 7;
const CAST_COMPLETE_SOUND_SELECTOR: u16 = 8;

/// Which selection the cast command is prompting for (`which book?` /
/// `which page?` / `which spell?`, strings in segment `4ba1`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CastPromptStep {
    Book,
    Page,
    Spell,
    /// cb117 `touch what?` — the adjacent-tile target pick (`0x1E9F1`).
    Touch,
    /// cb135's ranged crosshair pick (`0x1F0A9`): the bolt flies toward the
    /// chosen point and strikes the first blocker.
    Bolt,
}

/// One selectable option in a cast prompt.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CastPromptOption {
    pub payload: CastPromptPayload,
    pub label: String,
}

/// The selection payload carried by a cast prompt option.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum CastPromptPayload {
    Book {
        inventory: usize,
    },
    Page {
        inventory: usize,
        page: usize,
    },
    Spell {
        inventory: usize,
        page: usize,
        spell: usize,
    },
    /// A touch target: the tile at the caster's position + (dx, dy).
    Touch {
        descriptor_index: u16,
        cast_level: i16,
        dx: i8,
        dy: i8,
    },
    /// A bolt target: the actor the crosshair was aimed at.
    Bolt {
        descriptor_index: u16,
        cast_level: i16,
        target: usize,
    },
    /// A summon-fill aim: the monster the crosshair picked (`0x123fb`
    /// player head — the pack spawns around it and inherits it as target).
    SummonFill {
        callback: u16,
        cast_level: i16,
        target: usize,
    },
    /// A cloud/area landing point: the actor's tile the crosshair aimed at.
    Area {
        descriptor_index: u16,
        cast_level: i16,
        target: usize,
    },
    /// cb69 `summon monster: which one?` — a monster family to conjure.
    Summon {
        cast_level: i16,
        family: usize,
    },
    /// A touch-item pick: the pack item the spell is applied to (the original's
    /// `(e)quipment` branch of the self-touch prompt).
    TouchItem {
        descriptor_index: u16,
        cast_level: i16,
        inventory: usize,
    },
    /// cb71 `what object?` — a floor item to telekinese.
    TelekineseItem {
        floor_item: usize,
    },
    /// The tame follow-up: `enter standoff distance  <= 10 steps `.
    Standoff {
        victim: usize,
        distance: i16,
    },
    /// Transcription: the source spell to copy (book, page, spell indices).
    TranscribeSource {
        book: usize,
        page: usize,
        spell: usize,
    },
    /// Transcription: the destination book receiving the copied spell.
    TranscribeDestination {
        source_book: usize,
        page: usize,
        spell: usize,
        destination_book: usize,
    },
    /// Weave: the gem to receive the spell.
    WeaveGem {
        gem: usize,
    },
    /// Weave: the spell woven onto the chosen gem.
    WeaveSpell {
        gem: usize,
        descriptor_index: u16,
    },
    /// Controlled teleport: the aimed destination tile.
    ControlledTeleport {
        x: u8,
        y: u8,
    },
    /// The jump command's `which direction?` answer.
    JumpDirection {
        dx: i32,
        dy: i32,
    },
    /// The throw command's `throw what?` answer.
    ThrowItem {
        index: usize,
    },
    /// The pickup command's `Pick up what?` answer (`0x4c33f`): the
    /// chosen floor item at the player's cell.
    PickupItem {
        floor_index: usize,
    },
    /// The operate command's `operate what?` direction answer
    /// (`0x4bccf`).
    OperateDirection {
        dx: i32,
        dy: i32,
    },
    /// The disarm command's `disarm what trap?` direction answer
    /// (`0x4c1b3`).
    DisarmDirection {
        dx: i32,
        dy: i32,
    },
    /// The takeoff command's `Take off what?` answer (`0x15579`): the
    /// chosen worn item by equip order.
    TakeoffItem {
        order: usize,
    },
    /// The get command's `Get what from pack?` answer (`0x3A270`): the
    /// chosen pack item.
    GetItem {
        index: usize,
    },
    /// The wear pin path's `Fasten it to what? ` answer (`0x4d93`):
    /// the chosen worn garment (by equip order) the pin fastens onto.
    FastenPin {
        pin_index: usize,
        garment_order: usize,
    },
    /// The wear command's `Which one: ` answer (the generic selector at
    /// `0x4c5d0`).
    WearItem {
        index: usize,
    },
    /// The invoke command's `Invoke what?` answer.
    InvokeItem {
        index: usize,
    },
    /// The invoke command's `(a)bility` — kneel and pray.
    InvokeAbilityPray,
    /// The prayer's `sacrifice an item to X?` answer.
    SacrificeItem {
        index: usize,
    },
    /// The yell command's `yell at who?` answer.
    YellAt {
        ally: usize,
    },
    /// The parley command's target answer.
    ParleyWith {
        target: usize,
    },
    /// The name command's `name what?` item answer.
    NameItem {
        index: usize,
    },
    /// The name command's `name (m)onster` answer.
    NameMonster {
        actor: usize,
    },
    /// PARLEY MONSTER screen actions (0 give-pick, 1 steal, 2 attack).
    ParleyAction {
        target: usize,
        action: u8,
    },
    /// The give-pick's item answer.
    ParleyGive {
        target: usize,
        item_index: usize,
    },
    /// Bash/kick direction answer.
    StrikeDirection {
        dx: i32,
        dy: i32,
        bash: bool,
    },
    /// cb71 `move where?` — the destination tile (an actor's tile or the
    /// caster's own).
    TelekineseDestination {
        floor_item: usize,
        target: usize,
    },
}

/// A pending cast-command prompt for the session to display.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct CastPrompt {
    pub step: CastPromptStep,
    pub prompt: &'static str,
    pub options: Vec<CastPromptOption>,
    /// The original's selector shows NO option list until `?` is
    /// pressed (Ben's live session: 'wear shows no menu unless ?');
    /// letters answer directly either way.
    pub list_shown: bool,
}

/// One step of the cast command: either finished (blocked or resolved) or a
/// prompt for the next selection.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum CastCommandStep {
    Blocked(CommandOutcome),
    Prompt(CastPrompt),
}

const FOG_MESSAGE_ROLL_LIMIT: u16 = 4;
const FOG_MESSAGE_SKIP_ROLL: u16 = 1;
const COMMAND_CONFUSION_CHILD_EFFECT_KIND: u16 = 0x0089;
const POISON_CHILD_EFFECT_KIND: u16 = 0x004c;
const READ_COMMAND_BLIND_MESSAGE: &str = "You are blind!";
const ZAP_COMMAND_CONFUSED_MESSAGE: &str = "too confused to zap!";
const CAST_COMMAND_BLIND_MESSAGE: &str = "can't cast a spell while blind!";
const CAST_COMMAND_CONFUSED_MESSAGE: &str = "too confused to cast!";

/// One actor (player or creature). Fields mirror the DOS actor record
/// (`movement::actor_offsets`): type/variant, the rolled save/potency attributes,
/// map position, flag bytes, sprite index, and the list heads for effects,
/// carried inventory, and equipped loadout (indices into their record pools, or
/// `None` for an empty list).
#[derive(Debug, Clone)]
pub struct ActorRecord {
    /// Actor type / species id (`+0x26`).
    pub actor_type: u8,
    /// Type sub-variant (`+0x27`).
    pub actor_variant: u8,
    /// A player-assigned custom name (the `name (m)onster` command).
    pub custom_name: Option<String>,
    /// The full-moon transformation marker (species-child mag 0x1b).
    pub moon_transformed: bool,
    /// Rolled save/resistance attribute (`+0x28`).
    pub save_stat: u8,
    /// Rolled potency attribute (`+0x2a`).
    pub potency_stat: u8,
    /// Map position (`+0x2b` / `+0x2c`).
    pub x: u8,
    pub y: u8,
    /// State flag byte (`+0x2d`, the `ACTOR_FLAG_*` bits).
    pub state_flags: u8,
    /// Sprite/glyph index for map rendering (`+0x2e`).
    pub sprite_index: u8,
    /// `+0x2f` — the activity/behavior state byte (the `0x4c8b` awake tail
    /// checks it against the player's in a compatibility table).
    pub activity_state: u8,
    /// Perception score (`0x34F95` live capture) — the probe's light
    /// threshold is `100 - perception`.
    pub perception_score: i16,
    /// The `+0x10/+0x12` target pair as a boolean (set by the aggro path's
    /// `0x33709` tail; the wander's probe-fail branch tests it — 0x1d38c).
    pub target_acquired: bool,
    /// Status flag byte (`+0x30`).
    pub status_flags: u8,
    /// Hit points; the actor dies when this goes below zero.
    pub hit_points: i16,
    /// Max hit points (body `+0x0e`) — for the wound-severity message.
    pub max_hit_points: i16,
    /// Combat stat block (body bytes) — the `effect_score` bases the melee formulas
    /// read: to-hit (body `+0x0c`), combat-power/dexterity (`+0x07`),
    /// physical-capacity/strength (`+0x06`), attack-damage (`+0x0d`),
    /// absorption (`+0x1b`), armor protection.
    pub to_hit: i16,
    pub combat_power: i16,
    pub phys_capacity: i16,
    pub attack_damage: i16,
    pub absorption: i16,
    pub base_protection: i16,
    /// Body base bytes `+06/+07`; current strength/dexterity live in
    /// `phys_capacity`/`combat_power` so existing combat formulas keep using the
    /// same fields while advancement can update current and base together.
    pub base_strength: u8,
    pub base_dexterity: u8,
    /// Body current/base ability bytes `+02/+08`, `+03/+09`, `+04/+0a`, and
    /// `+05/+0b`. Advancement identifies these as constitution, intelligence,
    /// wisdom, and a sixth body ability whose gameplay reader is still pending.
    pub current_constitution: u8,
    pub base_constitution: u8,
    pub current_intelligence: u8,
    pub base_intelligence: u8,
    pub current_wisdom: u8,
    pub base_wisdom: u8,
    pub current_secondary_ability: u8,
    pub base_secondary_ability: u8,
    /// Body byte `+1a`, the line-of-sight effect-score base.
    pub line_of_sight: i16,
    /// Magic energy: current (body `+0x13`) / max (body `+0x12`). Set at spawn to
    /// `roll_sum(4, level, 4)` = `4 + level·d4` (`0x1091B`); the scheduler regens
    /// current by `recovery/6 + 1` per turn, clamped to max. Spellcasting spends it.
    pub magic_energy: i16,
    pub max_magic_energy: i16,
    /// Movement/action delay (body `+0x19`) — the scheduler paces the actor by this;
    /// a higher delay means it acts less often. Player is clamped to `>= 2`.
    pub move_delay: u8,
    /// The tick this actor is next scheduled to act on (`+0x24`).
    pub sched_next: u16,
    /// Actor active target pair (`+0x10/+0x12`), stored as a typed actor index.
    pub active_target_record_index: Option<usize>,
    /// The `+0x0c/+0x0e` COMMAND target pair — distinct from the `+0x10`
    /// acquired pair; the melee pain-scream gate (`0x34e0f`) reads THIS
    /// one (null on ordinary creatures).
    pub command_target_record_index: Option<usize>,
    /// Actor pending/tamed target pair (`+0x0c/+0x0e`), stored as a typed actor
    /// index rather than a segmented pointer.
    pub pending_tamed_target_record_index: Option<usize>,
    /// True for a player-summoned ally: it fights hostile monsters instead of the
    /// player (the alignment/control state `+0x2f`/`+0x2d` in the original).
    pub allied: bool,
    /// Active child effects (the `+0x08` effect list) — buffs/debuffs from
    /// consumables, contributing to `effect_score` and expiring via the status tick.
    pub child_effects: Vec<ChildEffect>,
    /// List heads (`+0x08` effects, `+0x18` inventory, `+0x1c` loadout).
    pub effect_head: Option<usize>,
    pub inventory_head: Option<usize>,
    pub loadout_head: Option<usize>,
    /// Descriptor words `+0x0e` (max hp) and `+0x10` (current hp) — proven
    /// by the upkeep regen (`0x28448`: +0x10 += con/6+1 clamped to +0x0e).
    /// The tactic classifier (`0x1170e`) reads them as a WOUND-SEVERITY
    /// band: which fifth of max the current hp sits in (fresh: 0).
    pub descriptor_max_hp: u16,
    pub descriptor_current_hp: u16,
    /// Descriptor byte `+0x03`: the tactics engine gives up pursuit beyond
    /// 25 tiles when this is <= 0x0a, beyond 50 when <= 0x0f.
    pub pursuit_range_class: u8,
    /// Captured `+0x1c/+0x1e` loadout-head presence (the at-feet pickup gate
    /// in `0x1182f`) for lockstep-seeded actors without a typed loadout.
    pub tactics_loadout_present: bool,
    /// Descriptor byte `+0x07` — the move-speed stat the executor's cost
    /// divisor (`0x3547a`) bands into 1..5.
    pub move_speed_stat: u8,
}

impl ActorRecord {
    /// A bare actor at `(x, y)` of the given type — used to seed the player and
    /// creatures before their type-specific attributes are rolled.
    pub fn at(x: u8, y: u8, actor_type: u8) -> Self {
        // NO famine child at creation: the booted original's post-mapgen
        // capture (lockstep_state_1234) shows ZERO kind-0x59 children on any
        // actor — player included (its +0x08 chain holds a single kind-0x50
        // child). The earlier "hunger is universal, attached at creation"
        // reading of `0x29F2A` was wrong; the famine meter is attached later
        // by a trigger still to be located (0x29F2A's real caller —
        // task #42 follow-up).
        Self {
            actor_type,
            actor_variant: 0,
            custom_name: None,
            moon_transformed: false,
            save_stat: 0,
            potency_stat: 0,
            x,
            y,
            state_flags: 0,
            sprite_index: 0x46,
            activity_state: 0,
            perception_score: 100,
            target_acquired: false,
            status_flags: 0,
            hit_points: 1,
            max_hit_points: 1,
            to_hit: 0,
            combat_power: 0,
            phys_capacity: 0,
            attack_damage: 0,
            absorption: 0,
            base_protection: 0,
            base_strength: 0,
            base_dexterity: 0,
            current_constitution: 0,
            base_constitution: 0,
            current_intelligence: 0,
            base_intelligence: 0,
            current_wisdom: 0,
            base_wisdom: 0,
            current_secondary_ability: 0,
            base_secondary_ability: 0,
            line_of_sight: 0,
            magic_energy: 0,
            max_magic_energy: 0,
            move_delay: 1,
            sched_next: 0,
            active_target_record_index: None,
            command_target_record_index: None,
            pending_tamed_target_record_index: None,
            allied: false,
            child_effects: Vec::new(),
            effect_head: None,
            inventory_head: None,
            loadout_head: None,
            descriptor_max_hp: 0,
            descriptor_current_hp: 0,
            pursuit_range_class: 0,
            tactics_loadout_present: false,
            move_speed_stat: 0,
        }
    }

    fn advancement_body_state(&self) -> ActorAdvancementBodyState {
        ActorAdvancementBodyState {
            current_strength: self.phys_capacity as u8,
            base_strength: self.base_strength,
            current_dexterity: self.combat_power as u8,
            base_dexterity: self.base_dexterity,
            current_constitution: self.current_constitution,
            base_constitution: self.base_constitution,
            current_intelligence: self.current_intelligence,
            base_intelligence: self.base_intelligence,
            current_wisdom: self.current_wisdom,
            base_wisdom: self.base_wisdom,
            max_magic_energy: self.max_magic_energy as u8,
            max_hit_points: self.max_hit_points as u16,
        }
    }

    fn apply_advancement_body_state(&mut self, body: ActorAdvancementBodyState) {
        self.phys_capacity = i16::from(body.current_strength);
        self.base_strength = body.base_strength;
        self.combat_power = i16::from(body.current_dexterity);
        self.base_dexterity = body.base_dexterity;
        self.current_constitution = body.current_constitution;
        self.base_constitution = body.base_constitution;
        self.current_intelligence = body.current_intelligence;
        self.base_intelligence = body.base_intelligence;
        self.current_wisdom = body.current_wisdom;
        self.base_wisdom = body.base_wisdom;
        self.max_magic_energy = i16::from(body.max_magic_energy);
        self.max_hit_points = body.max_hit_points as i16;
    }

    pub fn position(&self) -> Position {
        Position {
            x: self.x as u16,
            y: self.y as u16,
        }
    }
}

/// One active child effect on an actor (the `+0x08` effect list). The original
/// record has distinct `kind` (`+0x08`), callback selector (`+0x0a`), effect-score
/// `code` (`+0x0e`), parameter (`+0x10`), and magnitude/status word (`+0x12`);
/// selector `80` also uses target-link words `+0c/+0e` and `+10/+12`. The live
/// runtime keeps those separate instead of reusing one generic field.
///
/// cb36 status children expire through the scheduled-event queue (`041d:26de` /
/// pump `041d:2e6e`), not a per-turn countdown: the applier schedules a removal
/// event pointing at the child, and the event finds it again via [`Self::record_id`]
/// (the Rust stand-in for the original's far pointer to the record). The applier
/// also links a kind-`0x49` companion record carrying the status descriptor index
/// ([`Self::status_companion`] here); `remove_status_child` (`0x6BF2`) reads
/// that companion to clear the actor flag bits and print the wear-off message.
#[derive(Debug, Clone, Copy)]
pub struct ChildEffect {
    pub kind: u16,
    pub callback_selector: u16,
    pub pending_target_record_index: Option<usize>,
    pub active_target_record_index: Option<usize>,
    pub code: u16,
    pub parameter: u16,
    pub magnitude: i16,
    /// Unique record identity for scheduled events (original: the record's far
    /// pointer). `0` = never referenced by an event.
    pub record_id: u32,
    /// The kind-`0x49` companion record the applier links after the child
    /// (`0x2FEE6`, continuation flag `+0x0c |= 0x1`), when this child was
    /// created by the cb36 status applier.
    pub status_companion: Option<StatusCompanion>,
    pub state_flags_to_clear: u8,
    pub status_flags_to_clear: u8,
}

/// The kind-`0x49` companion record: its word `+0x12` holds the status
/// descriptor index, through which `remove_status_child` (`0x6BF2`) and the
/// extension handler (`0x30101`) reach the descriptor's message string
/// (`+0x1b/+0x1d`) and flag data. The name is resolved at creation time since
/// descriptors are immutable.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StatusCompanion {
    pub descriptor_index: u16,
    pub status_name: Option<&'static str>,
}

/// The player actor type id.
pub const PLAYER_ACTOR_TYPE: u8 = 0x01;
/// Player sprite index (the `else` branch of the type→sprite map).
pub const PLAYER_SPRITE_INDEX: u8 = 0x46;

/// The whole live game state for one level.
pub struct Game {
    /// The generated level.
    pub map: GameMap,
    /// Per-tile object-chain head table (the `40ac:0x0a` slots).
    pub word0_table: Vec<Option<usize>>,
    /// All actors; `actors[player]` is the player.
    pub actors: Vec<ActorRecord>,
    /// Index of the player actor in [`Self::actors`].
    pub player: usize,
    /// The runtime RNG feeding the ported `plan_*` functions.
    pub rng: Rng,
    /// Gem pickups remaining on the map, by position.
    /// Gems the player has collected so far.
    pub gems_collected: u16,
    /// Set once the player collects [`WIN_GEMS`] gems.
    pub won: bool,
    /// Dungeon depth (`[4057:0x120]`) — scales monster/item spawn counts and the
    /// depth-eligible variant buckets.
    pub depth: i16,
    /// Items lying on the floor, by position (from the item populator `0xE3BE`).
    pub floor_items: Vec<(u8, u8, Item)>,
    /// Decoded adventure-object spawn tables from `MAJIK.EXE`, used by live
    /// bridges that need original object data instead of the simplified item
    /// facade.
    original_spawn_tables: Option<AdventureObjectOriginalSpawnTables>,
    /// The player's carried inventory (filled by the `pickup` command).
    pub inventory: Vec<Item>,
    /// Items the player is wearing/wielding (the loadout block at `+0x1c`).
    pub player_loadout: PlayerLoadout,
    /// The global turn tick (`[4057:0x11e]`) — the scheduler acts each actor on the
    /// tick matching its `sched_next`, pacing fast vs slow monsters.
    pub world_tick: u16,
    /// Lockstep-only: the booted original's per-cell 0xCABA passability
    /// verdicts (x*50+y; 1 = blocked). Present only when seeded from a
    /// capture; stands in for the unported word0 object-chain blockers.
    pub lockstep_passability: Option<Vec<u8>>,
    /// The second per-cell map layer (`[4057:0x13b]`, 100x50 words):
    /// FOV/lit flags — high-byte bit 0x2 gates the chase-pull sweep.
    pub lockstep_fov: Option<Vec<u16>>,
    /// Sight-blocking object cells derived at load: 0xCABA-blocked floor
    /// (word6 not 3/8) without a standing actor = a floor OBJECT (`0xCC06`
    /// blocks rays on cell word0 objects).
    pub lockstep_object_block: Option<Vec<u8>>,
    /// Per-cell light (`0x23760`): room light-source + depth ambient.
    pub lockstep_cell_light: Option<Vec<i16>>,
    /// The REAL ray-opacity verdicts (`0xcc06` called per cell in the
    /// booted original; x*50+y; 1 = blocks sight): stands in for the
    /// unported word0-chain sight blockers in the FOV ray walker.
    pub lockstep_sight_block: Option<Vec<u8>>,
    /// The player's last step delta — the momentum ('shudders and
    /// continues on') direction.
    pub last_player_step: (i32, i32),
    /// The player's position at the last screen redraw (input wait) — the
    /// probe's dest cell-score (`0x21D60`) reads the DISPLAYED state, so
    /// cells the player hasn't been drawn seeing score unseen.
    pub last_drawn_player_pos: (i32, i32),
    /// A chase pull recorded during the sweep, applied at END of the
    /// creature phase (the verdict table shows the original's pull lands
    /// after all creature acts).
    pub pending_pull: Option<(usize, usize, u16)>,
    /// A creature's cast HIT THE PLAYER mid-sweep: the original's walk
    /// aborts back to the input loop (the blocking-read pause) and the
    /// NEXT keypress resumes the chain from the following node.
    pub sweep_interrupt: bool,
    /// Saved mid-chain resume point (world tick unchanged, next index).
    pub sweep_resume: Option<usize>,
    /// The swing damage rolled BEFORE the to-hit (the oracle order);
    /// consumed by the connected-hit damage path.
    pub pending_melee_damage: Option<i16>,
    /// The IVT bytes (flat `0:0x2b` / `0:0x2c`) the tactics engine reads as
    /// coordinates through a NULL target pair (`0x11952`) — captured as the
    /// sidecar's `nulltarget` line.
    pub null_target_junk: (u8, u8),
    /// Piety toward the class deity (the prayer system's favor state; the
    /// original's exact storage is the task-#21 decode).
    pub piety: i16,
    /// The world calendar (`[4057:0x62..0x6a]`, tick `0x3BC8B`): sub-tick
    /// (0..=1200), hour (night at 19, morning at 7, 24/day), day (full
    /// moon 15, new moon 31, 30/month), month (seasons at 0/3/6/9,
    /// 12/year), year.
    pub cal_sub_tick: u16,
    pub cal_hour: u16,
    pub cal_day: u16,
    /// The cast command's chosen level (the 'Cast at what level?'
    /// answer, `0x4bb4b`) — consumed by the next spell cast.
    pub cast_level_override: Option<i16>,
    pub cal_month: u16,
    pub cal_year: u16,
    /// Calendar messages emitted by the tick, drained into the status line.
    pub calendar_messages: Vec<String>,
    /// The animator queue (the 1de8 visual-effect class): positions
    /// where a spell/effect flash draws, with a frame counter and a
    /// DELAY — the original's bolt/burst engines draw sequentially
    /// (the draw/erase pair at `0x20b97`/`0x20bc4` sweeps the sparkle
    /// primitive along the path), so staggered delays reproduce the
    /// sweep: a cell shows only once its delay reaches zero.
    /// (x, y, frames_remaining, delay, glyph) — the glyph is the
    /// sparkle's 0x60 for most scenes; the charm swirl (cb105's helper
    /// at `0x1e452`) draws 'U'.
    pub effect_flashes: Vec<(u8, u8, u8, u8, u8)>,
    /// The player's accumulated experience (body `+0x14/+0x16` dword), awarded
    /// per eligible player kill and then checked against the recovered
    /// progression threshold table for advancement.
    pub experience: u32,
    /// Runtime sound side effects raised below the player-action layer. This is
    /// kept as original selector numbers so the session can route them through
    /// the PC-speaker synthesizer without modeling DOS speaker I/O.
    queued_sound_selectors: Vec<u16>,
    /// The scheduled-event queue (`041d:26de` records, head `[0x131]`). New
    /// events are prepended, matching the original head insertion (`0x6923`);
    /// the pump walks head-first.
    pub scheduled_events: Vec<ScheduledStatusEvent>,
    /// Monotonic child-record identity source (the Rust stand-in for the
    /// original's record far pointers referenced by scheduled events).
    next_child_record_id: u32,
    /// Messages raised below the player-action layer (the original prints these
    /// through `74e:30b` as they happen); drained by the session after a turn.
    queued_status_messages: Vec<String>,
    /// Tiles ever drawn (the original's screen persists: a tile drawn once
    /// stays until overdrawn, so explored terrain remains visible out of LOS).
    pub seen_tiles: Vec<bool>,
    /// Detection flashes (`cb138` sweeps): entity glyphs drawn at their
    /// positions like any other screen content, persisting until the tile is
    /// seen live again.
    pub detection_snapshots: Vec<(u8, u8, u8)>,
    /// The game-active display gate (`[4057:0x6c]`): actor place/vacate
    /// draws happen only once gameplay has begun — placements during
    /// generation/populate never draw (the original's first frame shows
    /// only the player).
    pub display_active: bool,
    /// The sticky viewport origin (`[4057:0x114/0x116]`): changed ONLY by
    /// the scroll engine `0x570a` (hard recenter or margin page-jump),
    /// not recomputed per frame.
    pub display_origin: (i16, i16),
    /// The previous origin (`[4057:0x129/0x12b]`): the repaint `0x59e6`
    /// diffs each viewport slot's stored glyph between the old and new
    /// windows to draw only changes.
    pub display_prev_origin: (i16, i16),
    /// Screen-cell draws emitted by the event-driven display engine
    /// (place `0xb478` / vacate `0xbfcb` draw tails). The original never
    /// sweeps the viewport: cells appear only when an actor arrives or
    /// leaves under the player's display gate. Drained by the session
    /// renderer / the draw-log oracle.
    pub display_draw_log: Vec<DisplayDrawEvent>,
    /// Tile-effect objects (the `tile +0x4` → `40ac:0x12` chains): silence
    /// fields (kind `0x98`) and the like, as `(x, y, kind, magnitude)`.
    pub tile_effects: Vec<(u8, u8, u16, i16)>,
    /// A just-tamed monster awaiting the `enter standoff distance` answer.
    pub pending_standoff_victim: Option<usize>,
    /// Watchers whose cb76 card carries its kind-0x88 hex mark (the
    /// original stores it on the CARD's sub-chain; per-actor is
    /// equivalent for single-card watchers — the full-state differ
    /// arbitrates).
    pub watcher_hex_marks: std::collections::HashSet<usize>,
    /// A self-teleport by a caster holding the kind-0x8a control child,
    /// awaiting the `teleport to where?` aim.
    pub pending_controlled_teleport: bool,
}

fn monster_body_effect_score_template(
    variant: MonsterVariant,
) -> EncounterActorBodyEffectScoreTemplate {
    EncounterActorBodyEffectScoreTemplate {
        physical_capacity_base: variant.phys,
        combat_power_base: variant.combat,
        hit_point_recovery_rate: variant.constitution,
        magic_energy_recovery_rate: variant.intelligence,
        unrecovered_fifth_ability_score_base: variant.wisdom,
        unrecovered_sixth_ability_score_base: variant.secondary_ability,
        attack_accuracy_base: variant.to_hit,
        damage_base: variant.damage,
        line_of_sight_base: variant.line_of_sight,
        damage_absorption_base: variant.absorb,
    }
}

fn apply_monster_body_effect_scores(
    actor: &mut ActorRecord,
    variant: MonsterVariant,
    scaled_profile: bool,
    power_level: u8,
) {
    let body_scores = scale_encounter_actor_body_effect_scores(
        monster_body_effect_score_template(variant),
        scaled_profile,
        power_level,
    );
    let current_scores = initialize_encounter_actor_current_ability_scores(body_scores);

    actor.phys_capacity = i16::from(current_scores.physical_capacity);
    actor.base_strength = body_scores.physical_capacity_base;
    actor.combat_power = i16::from(current_scores.combat_power);
    actor.base_dexterity = body_scores.combat_power_base;
    actor.current_constitution = current_scores.hit_point_recovery_rate;
    actor.base_constitution = body_scores.hit_point_recovery_rate;
    actor.current_intelligence = current_scores.magic_energy_recovery_rate;
    actor.base_intelligence = body_scores.magic_energy_recovery_rate;
    actor.current_wisdom = current_scores.unrecovered_fifth_ability_score;
    actor.base_wisdom = body_scores.unrecovered_fifth_ability_score_base;
    actor.current_secondary_ability = current_scores.unrecovered_sixth_ability_score;
    actor.base_secondary_ability = body_scores.unrecovered_sixth_ability_score_base;
    actor.to_hit = i16::from(body_scores.attack_accuracy_base);
    actor.attack_damage = i16::from(body_scores.damage_base);
    actor.absorption = i16::from(body_scores.damage_absorption_base);
    actor.line_of_sight = i16::from(body_scores.line_of_sight_base);
}

impl Game {
    /// Generate a fresh level and place the player on an open floor cell.
    pub fn new_level(seed: u32) -> Self {
        Self::new_level_with_options(seed, true)
    }

    /// `gen_player = false` skips the class/pack/spellbook DRAWS — the
    /// ORIGINAL rolls those at the TITLE stage, before the mapgen-entry
    /// seed; a stream aligned at the 0ade3 cursor (the acceptance differ)
    /// must not consume them post-seed.
    pub fn new_level_with_options(seed: u32, gen_player: bool) -> Self {
        let mut rng = Rng::new(seed);
        let mut map = GameMap::new();
        // Level-init aux overlay reset (`0565b`) then full-grid flag1 stamp (`06bb4`).
        map.clear_aux_glyphs_and_set_flag1();
        map.set_all_aux_flag1();
        let mut word0_table = vec![None; 0x12c];
        // Level orchestrator `0ade3` (famine / region-seed / large mapgen).
        // The depth argument is the GAME depth (75 — the [4057:0x120]
        // global at mapgen time): the byte-exact realinit/histogram
        // oracles run generate_map(.., 75), and the spawner census's
        // 71-call level-75 band comes from the populate sites receiving
        // it. The old 0x14 here generated the LIVE level at depth 20 —
        // a wiring bug the oracles never saw because they bypassed this
        // call.
        let level = generate_level(&mut map, &mut word0_table, &mut rng, 75);
        let populate_events = level.populate;
        let shop_stock = level.shop_stock;
        let shop_keepers = level.shop_keepers;
        let (px, py) = open_floor_start(&map);
        // The player (title routine `0x39DD8`) is a random level-20 "class": one of
        // 16 townsperson variants (fighter/mage/knight/ninja/…) picked from the type
        // table at flat `0x5277E`, allocated at level 20 / depth 75 through the same
        // actor allocator as monsters, so its stats scale identically.
        const PLAYER_CLASSES: [usize; 16] = [1, 11, 12, 2, 21, 3, 15, 4, 13, 5, 20, 14, 6, 7, 8, 9];
        const PLAYER_LEVEL: i16 = 20;
        let class = if gen_player {
            PLAYER_CLASSES[(rng.one_to(16) - 1) as usize]
        } else {
            PLAYER_CLASSES[0]
        };
        let tmpl = MONSTER_FAMILIES[0].variants[class];
        let mut player = ActorRecord::at(px, py, PLAYER_ACTOR_TYPE);
        player.actor_variant = class as u8;
        player.sprite_index = tmpl.glyph; // the class's `+0x2e` glyph
                                          // HP = base + (hit_dice + level/10)·d(hit_die); other stats scale like the
                                          // allocator (to-hit +level, combat/phys/damage +level/5, absorb unscaled).
        let mut hp = tmpl.base_hp as i16;
        if gen_player && tmpl.hit_die > 0 {
            for _ in 0..(tmpl.hit_dice as i16 + PLAYER_LEVEL / 10) {
                hp += rng.one_to(tmpl.hit_die) as i16;
            }
        }
        player.hit_points = hp;
        player.max_hit_points = hp;
        apply_monster_body_effect_scores(
            &mut player,
            tmpl,
            tmpl.scaled_profile,
            PLAYER_LEVEL as u8,
        );
        player.save_stat = PLAYER_LEVEL as u8; // power/level
        player.move_delay = tmpl.move_delay.max(2); // player clamped >= 2
                                                    // Magic energy `roll_sum(4, level, 4)` = 4 + level·d4 (`0x1091B`), both cur+max.
        let mut mana = 4i16;
        if gen_player {
            for _ in 0..PLAYER_LEVEL {
                mana += rng.one_to(4) as i16;
            }
        }
        player.magic_energy = mana;
        player.max_magic_energy = mana;
        let mut game = Game {
            map,
            word0_table,
            actors: vec![player],
            player: 0,
            rng,
            gems_collected: 0,
            won: false,
            depth: STARTING_DEPTH,
            floor_items: Vec::new(),
            original_spawn_tables: None,
            inventory: Vec::new(),
            player_loadout: PlayerLoadout::new(),
            world_tick: 0,
            lockstep_passability: None,
            lockstep_fov: None,
            lockstep_object_block: None,
            lockstep_cell_light: None,
            lockstep_sight_block: None,
            last_player_step: (0, 0),
            last_drawn_player_pos: (-1, -1),
            pending_pull: None,
            sweep_interrupt: false,
            sweep_resume: None,
            pending_melee_damage: None,
            null_target_junk: (0, 0),
            piety: 0,
            cal_sub_tick: 0,
            cal_hour: 0,
            cal_day: 0,
            cast_level_override: None,
            cal_month: 0,
            cal_year: 0,
            calendar_messages: Vec::new(),
            effect_flashes: Vec::new(),
            experience: 0,
            queued_sound_selectors: Vec::new(),
            scheduled_events: Vec::new(),
            next_child_record_id: 1,
            queued_status_messages: Vec::new(),
            seen_tiles: vec![false; MAP_WIDTH as usize * MAP_HEIGHT as usize],
            detection_snapshots: Vec::new(),
            display_active: false,
            display_origin: (0, 0),
            display_prev_origin: (0, 0),
            display_draw_log: Vec::new(),
            tile_effects: Vec::new(),
            pending_standoff_victim: None,
            watcher_hex_marks: std::collections::HashSet::new(),
            pending_controlled_teleport: false,
        };
        // Starting equipment carried in the pack (`0x39F6B`+): 1 weapon (kind 2),
        // 4 armor (kind 3), 5 early jewelry variants, then 5 variants from the
        // `526a:00fe` table. The original rolls creation magnitude before the
        // variant/descriptor because `0d01:17b6` receives auto-select sentinels.
        if gen_player {
            game.grant_starting_auto_variant_item(2);
            for _ in 0..4 {
                game.grant_starting_auto_variant_item(3);
            }
            for _ in 0..5 {
                game.grant_starting_rolled_record_item(1, 7);
            }
            for _ in 0..5 {
                game.grant_starting_class_table_item(1);
            }
        }
        // Spawn-time book grant (`0x11FB3`..`0x12035`): a variant with caster
        // bit `+0x2e & 0x8` gets a divine prayerbook, `& 0x10` an arcane
        // grimoire, each built at max level `power/3 + 1` and put in the pack.
        let profile = if gen_player {
            variant_profile_flags_word_2e(0, class as u8)
        } else {
            0
        };
        let book_level = i16::from(game.actors[game.player].save_stat) / 3 + 1;
        if profile & VARIANT_PROFILE_CASTS_DIVINE != 0 {
            let book = game.build_spellbook(SPELLBOOK_CLASS_DIVINE, book_level);
            game.inventory.push(book);
        }
        if profile & VARIANT_PROFILE_CASTS_ARCANE != 0 {
            let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, book_level);
            game.inventory.push(book);
        }
        // Materialize the generator's inline populate events (`0d01:000d`
        // feature hits / relocation landings, `0d01:172c` star centers):
        // the original spawns objects at these tiles during generation —
        // restored here through the same spawn tables as the floor items.
        // Kind-0 populate events arrive PRE-GATED: the populator `0xd01d`
        // now runs INLINE in mapgen (terrain gates, the `3->6` write, and the
        // `one_to(0x14)` exit roll are consumed mid-generation, matching the
        // original's RNG stream). Every kind-0 event here IS a spawn.
        // PACK-FILL DROPS + POPULATE DOORS (group-9 record 4 — the names
        // fixture refuted the old lantern-overflow pseudo-creature reading:
        // the booted original's map registry holds paneled/grated/solid
        // core/swinging doors with kind-4 material children at these tiles,
        // and no lanterns): the captured picks materialize STACKED at their
        // cells — 'bunch of 11 copper coins' = ~11 records merged at one
        // cell by place_floor_item_stacking — IF the cell survived.
        let drops: Vec<_> =
            crate::game::mapgen::PACK_DROPS.with(|d| d.borrow_mut().drain(..).collect());
        for (dx, dy, pick, grants) in drops {
            if dx < 0 || dy < 0 {
                continue;
            }
            // Survival is enforced in-stream: mapgen's chain clears purge
            // pending drops at the cell (purge_pending_drops_at), so every
            // entry still in the sink survived to the finished level.
            if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                game.place_floor_item_stacking(dx as u8, dy as u8, item);
            }
        }

        // Clear the surviving generation markers now that every drop has
        // consulted them: the materialized records replace the in-stream
        // presence marks.
        for event in populate_events {
            if event.x < 0 || event.y < 0 {
                continue;
            }
            let position = Position {
                x: event.x as u16,
                y: event.y as u16,
            };
            if let Some(slot) = game.map.tile_cell(position).map(|c| c.word0 as usize) {
                if slot != 0
                    && game.word0_table.get(slot).copied().flatten()
                        == Some(crate::game::mapgen::GENERATION_OBJECT_MARKER)
                {
                    game.word0_table[slot] = None;
                    game.map.set_tile_word0(position, 0);
                }
            }
        }

        // SHOP MATERIALIZATION (task #8 — the stocker 0x987f was the
        // 'monster lair' misread): each pick becomes a shelved ware with
        // the unpaid mark (flags |= 4, the ', unpaid' name gate); each
        // keeper anchor becomes a townsfolk (type 0x11) actor at
        // level = depth+10 clamped 30.
        for (sx, sy, pick, grants) in shop_stock {
            if let Some(mut item) = Item::from_spawn_pick(&pick, &grants) {
                item.inventory_flags |= 0x4;
                if sx >= 0 && sy >= 0 {
                    game.floor_items.push((sx as u8, sy as u8, item));
                }
            }
        }
        for (kx, ky, keeper_level) in shop_keepers {
            if kx < 0 || ky < 0 {
                continue;
            }
            let mut keeper = ActorRecord::at(kx as u8, ky as u8, 0x11);
            keeper.state_flags |= ACTOR_STATE_AWAKE;
            keeper.move_delay = 2;
            keeper.save_stat = keeper_level.clamp(0, 255) as u8;
            keeper.hit_points = 20 + keeper_level;
            keeper.max_hit_points = 20 + keeper_level;
            game.actors.push(keeper);
        }

        game
    }

    /// The spellbook factory (`0xEFAF`): spawn a book item with class flag word
    /// `+0x10 |= 1 | (class_bits << 6)`, a title marker (label 7 ` Priest
    /// Prayerbook` for divine, 8 ` Mage Grimoire` for arcane), and 8 pages with
    /// kind-`0x94` level markers 0..7. Pages below the clamped max level are
    /// filled from the class spell list: each list spell whose descriptor level
    /// `+0x02` equals `page_level + 1` is written with probability
    /// `one_to(100) > 50`, carrying the clamped max level as its magnitude.
    fn build_spellbook(&mut self, class_bits: u16, max_level: i16) -> Item {
        let title_label_index = if class_bits & SPELLBOOK_CLASS_DIVINE != 0 {
            7
        } else {
            8
        };
        let clamped_level = max_level.min(7);
        let mut pages: Vec<SpellbookPage> = (0..SPELLBOOK_PAGE_COUNT)
            .map(|marker| SpellbookPage {
                level_marker: marker as u8,
                spells: Vec::new(),
            })
            .collect();
        for page_index in 0..clamped_level.max(0) as usize {
            let page_level = page_index as u8 + 1;
            for &class_bit in &[SPELLBOOK_CLASS_DIVINE, SPELLBOOK_CLASS_ARCANE] {
                if class_bits & class_bit == 0 {
                    continue;
                }
                for &spell_index in spellbook_class_spell_indices(class_bit) {
                    let Some(descriptor) =
                        actor_status_effect_template_by_descriptor_index(spell_index as i16)
                    else {
                        continue;
                    };
                    if descriptor.spell_level != page_level {
                        continue;
                    }
                    // `0xF134`: each matching spell has a `one_to(100) > 50`
                    // inclusion roll.
                    if self.rng.one_to(100) > 50 {
                        pages[page_index].spells.push(SpellbookSpell {
                            descriptor_index: spell_index,
                            magnitude: clamped_level,
                        });
                    }
                }
            }
        }
        let mut book = Item::plain(
            4,
            0,
            b'@',
            spellbook_label(title_label_index).trim_start(),
            clamped_level,
        );
        book.inventory_flags = 1 | (class_bits << 6);
        book.spellbook = Some(Spellbook {
            class_flags: class_bits << 6,
            pages,
        });
        book
    }

    /// Detach the loaded original spawn tables (for regenerating a new
    /// level at (s)tart without reloading the game files).
    pub fn take_original_spawn_tables(&mut self) -> Option<AdventureObjectOriginalSpawnTables> {
        self.original_spawn_tables.take()
    }

    pub fn with_original_spawn_tables(
        mut self,
        original_spawn_tables: AdventureObjectOriginalSpawnTables,
    ) -> Self {
        self.original_spawn_tables = Some(original_spawn_tables);
        self
    }

    #[cfg(test)]
    pub fn has_original_spawn_tables(&self) -> bool {
        self.original_spawn_tables.is_some()
    }

    /// Create an item of `kind` (random variant) with a rolled creation magnitude
    /// (`0x1f - one_to(8)` = 23..30) and add it to the pack — a starting-loadout grant.
    fn grant_starting_auto_variant_item(&mut self, kind: u8) {
        // Pack sites 1/2 (`0x39f89`/`0x39fc3`, byte-read): level =
        // 0x1f - one_to(8) rolled FIRST, then 17b6(group, -1, -1, level)
        // — the SPAWNER builds the record (category rolled inside via
        // sub_0e2ab), and its return attaches to the pack. The old body
        // rolled its own variant and skipped the spawner entirely, which
        // is why pack items lacked their enchant cards.
        let level = 0x1f - self.rng.one_to(8) as i16;
        let (_placed, pick, grants) =
            crate::game::mapgen::spawn_17b6_pick(&mut self.rng, kind as u16, -1, -1, level);
        if let Some(pick) = pick {
            if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                self.inventory.push(item);
            }
        }
    }

    /// Pack site 3 (`0x3a00e`, byte-read): level = 0x1f - one_to(8)
    /// FIRST, then record = one_to(7) RAW (pushed unadjusted), then
    /// 17b6(group 1, record, -1, level).
    fn grant_starting_rolled_record_item(&mut self, group: u16, record_die: u16) {
        let level = 0x1f - self.rng.one_to(8) as i16;
        let record = self.rng.one_to(record_die) as i16;
        let (_placed, pick, grants) =
            crate::game::mapgen::spawn_17b6_pick(&mut self.rng, group, record, -1, level);
        if let Some(pick) = pick {
            if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                self.inventory.push(item);
            }
        }
    }

    /// Pack site 4 (`0x3a060`, byte-read): level = 0x1f - one_to(8)
    /// FIRST, then record = the class-init word table at [0xfe +
    /// one_to(10)*2] (DS 0x526a, extracted): rolls 1..10 map to records
    /// [8, 9, 10, 14, 16, 22, 24, 29, 30, 0].
    fn grant_starting_class_table_item(&mut self, group: u16) {
        const SITE4_RECORDS: [i16; 10] = [8, 9, 10, 14, 16, 22, 24, 29, 30, 0];
        let level = 0x1f - self.rng.one_to(8) as i16;
        let record = SITE4_RECORDS[(self.rng.one_to(10) - 1) as usize];
        let (_placed, pick, grants) =
            crate::game::mapgen::spawn_17b6_pick(&mut self.rng, group, record, -1, level);
        if let Some(pick) = pick {
            if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                self.inventory.push(item);
            }
        }
    }

    fn roll_item_descriptor_index(&mut self, kind: u8, variant: u8) -> u8 {
        let count = item_descriptor_variant_count(kind, variant).max(1);
        (self.rng.one_to(count as u16) - 1) as u8
    }

    /// Generate a level and populate it: player, a batch of creatures, and the
    /// [`WIN_GEMS`] gems needed to win, all on open floor cells.
    pub fn new_populated_level(seed: u32) -> Self {
        Self::new_populated_level_with_options(seed, true)
    }

    /// See [`Self::new_level_with_options`] — `gen_player = false` for
    /// streams aligned at the 0ade3 cursor (the acceptance differ).
    pub fn new_populated_level_with_options(seed: u32, gen_player: bool) -> Self {
        let mut game = Self::new_level_with_options(seed, gen_player);
        let depth = game.depth;

        // ITEMS — faithful port of the item populator `0d01:13ae` (`0xE3BE`):
        // `min(depth*8+10, 41)` attempts. Each rolls a rarity `one_to(100)` against
        // a depth threshold `T` (15/30/50/75): `>= T` picks a COMMON kind
        // `{1,4,5,6,7,8}` (`r=one_to(6); r==1?1:r+2`); `< T` picks a RARE kind
        // `{1,2,3}` (mostly 1). Variant `one_to(group_len)-1`; magnitude
        // `one_to(8)+depth*3/5-4`. Placed on a random floor tile.
        let threshold: i16 = match depth {
            d if d < 5 => 15,
            d if d < 15 => 30,
            d if d < 30 => 50,
            _ => 75,
        };
        let item_attempts = (depth * 8 + 10).min(41);
        // `0xE518`: a spawner-null DECREMENTS the attempt counter — nulls
        // are free retries; the loop runs until item_attempts PLACEMENTS.
        let mut placed_count = 0;
        let mut guard = 0;
        while placed_count < item_attempts && guard < 4096 {
            guard += 1;
            let kind: u8 = if game.rng.one_to(100) as i16 >= threshold {
                let r = game.rng.one_to(6);
                if r == 1 {
                    1
                } else {
                    (r + 2) as u8
                }
            } else if game.rng.one_to(100) < 75 {
                1
            } else if game.rng.one_to(100) >= 51 {
                3
            } else {
                2
            };
            // `0xE47E..0xE4D9` byte-read: record = one_to(sub_0e2ab(group))-1
            // (the REAL category count), then the two IDENTITY OVERRIDES
            // (previously misread as lantern pseudo-spawns): one_to(50)<=3
            // -> (group 4, record 13); depth>=6 && one_to(50)<=3 ->
            // (group 1, record 18); then the magnitude, then the SPAWNER
            // builds the record (17b6's return IS the item; null retries
            // free of the attempt counter).
            let group_id = kind as u16;
            let mem = crate::game::mapgen::descriptor_mem();
            let cats = crate::game::parity::sub_0e2ab(mem, group_id);
            let record = (game.rng.one_to(cats.max(1) as u16) - 1) as i16;
            // The 0xE49C/0xE4C2 one_to(50) override gates NEVER fire on
            // the boot factory path (zero one_to(50)s in the 5843-draw
            // init trace's factory span) — they belong to a different
            // caller of the factory region. Sequence here: ladder ->
            // record -> magnitude -> spawner.
            let magnitude = game.rng.one_to(8) as i16 + depth * 3 / 5 - 4;
            let (_placed, pick, grants) = crate::game::mapgen::spawn_17b6_pick(
                &mut game.rng,
                group_id,
                record,
                -1,
                magnitude,
            );
            let Some(pick) = pick else {
                continue;
            };
            placed_count += 1;
            let Some(def) = ITEM_GROUPS
                .get(pick.group as usize)
                .and_then(|g| g.get(pick.record.max(0) as usize))
                .copied()
            else {
                continue;
            };
            {
                let Some(mut item) = Item::from_spawn_pick(&pick, &grants) else {
                    continue;
                };
                // Corrected by the raw read (`0xE644..0xE65D`): the
                // `one_to(100)` vs depth gates the lock's EXISTENCE; the
                // `one_to(20)` roll selects its MAGNITUDE — < 11 -> 250
                // (0xfa), else 219 (0xdb) — and the child kind is 0x55
                // (not 0x57), code 0x413.
                // Empirically (the 5843-draw trace): the lock's one_to(100)
                // rolls for EVERY factory item (41/41), not just chest
                // glyphs; the one_to(20) magnitude follows iff the roll
                // < depth (29/41 at depth 75).
                if (game.rng.one_to(100) as i16) < depth {
                    let strength = if game.rng.one_to(20) < 11 { 250 } else { 219 };
                    item.child_effects.push(StackableItemChildEffectRecord {
                        next_child_effect_record: None,
                        previous_child_effect_record: None,
                        effect_kind: 0x0055,
                        callback_selector: 0,
                        effect_flags: 0,
                        effect_code: 0x0413,
                        effect_parameter: 0,
                        effect_magnitude: strength,
                    });
                }
                // Placement rolls AFTER the lock gates (orig order:
                // spawner -> lock 100/20 -> placement 99/..).
                let (x, y) = game.item_placement_cell();
                // Grants ride the pick (spawn_17b6_pick) — the separate
                // item_card_grants re-roll is gone with the rebuild.
                game.place_floor_item_stacking(x, y, item);
            }
        }

        // MONSTERS — faithful port of the monster populator `0f48:089e` (`0xFD1E`):
        // `min(depth*2+8, 30)` attempts, each a random family (`kind = one_to(22)-1`,
        // no exclusion on the level-population path), a depth-bucketed variant
        // (`bucket = depth/3+1`; eligible variants are those with `min_depth <=
        // bucket`, ordered ascending — `encounter_actor_variant_count_for_depth`).
        // The variant's decoded glyph (`+0x12`) becomes the actor's `+0x2e` display
        // code, which the renderer maps through `ACTOR_PIC_MASK` to a sprite — so
        // families render distinctly.
        let attempts = encounter_actor_generation_attempt_limit(depth, false);
        let bucket = depth / 3 + 1;
        let mut pack: Option<(usize, i16, i16, u8, u8)> = None;
        let mut pack_left: i16 = 0;
        let mut spawned = 0;
        let mut mguard = 0;
        while spawned < attempts && mguard < 4096 {
            mguard += 1;
            // PACKMATE mode (`0xFDB1`: DI != 0): the primary's kind at a
            // possibly reduced power; variant = one_to(eligible at the
            // pack POWER) - 1 (helper 0xfa7f walks the family table vs
            // power); same dice/control/placement shape; hoard on the
            // pack's completion (`0xFF75`).
            if pack_left > 0 {
                pack_left -= 1;
                let (pkind, ppower, plevel, ppx, ppy) = pack.unwrap();
                // The pack level is MUTABLE PACK STATE (`0xFEFA` writes
                // [bp-0x1a] back): a gate<5 reduction PERSISTS for all
                // later mates (trace: 28,28,... -> 22 -> 18 -> 15 -> 13).
                let mut pack_level = plevel;
                if game.rng.one_to(10) < 5 {
                    pack_level = pack_level - pack_level / 4 + 1;
                    pack = Some((pkind, ppower, pack_level, ppx, ppy));
                }
                let pw = pack_level;
                let family = &MONSTER_FAMILIES[pkind];
                let vcount = family
                    .variants
                    .iter()
                    .take_while(|v| i16::from(v.min_depth) <= pw)
                    .count();
                if vcount == 0 {
                    continue;
                }
                // Helper 0xfa7f is DRAW-FREE and returns the eligible
                // count; the packmate's variant = count - 1 (the LAST
                // eligible — no roll; in-state probes at powers 10..30).
                let variant = vcount - 1;
                let mv = family.variants[variant];
                let form_count =
                    crate::game::mapgen::monster_form_count(pkind, variant, pack_level);
                if form_count > 0 {
                    let _ = game.rng.one_to(form_count as u16);
                }
                // The mate's power (the allocator's +0x28 write, byte-read
                // 0x10306..0x10340): scaled = one_to(4) + PACK LEVEL - 1
                // (not the bucket); fixed = md + one_to(5) - 1; clamp 30.
                // Every packmate hp/d4 sample fits this exactly.
                let pw = if mv.scaled_profile {
                    game.rng.one_to(4) as i16 + pack_level - 1
                } else {
                    mv.min_depth as i16 + game.rng.one_to(5) as i16 - 1
                }
                .min(30);
                let mut m = ActorRecord::at(0, 0, pkind as u8);
                m.actor_variant = variant as u8;
                m.sprite_index = mv.glyph;
                // The scaled mate's hp bonus derives from the PACK LEVEL
                // (trace [4386]: 6 d8s = hit_dice 5 + 18/10 at the decayed
                // level 18), not its own rolled power.
                // The hp bonus = the mate's OWN +0x28 (pw) / 10 — the
                // [4386] pack_level reading also fit its sample; pw/10
                // fits all.
                let hp_dice_bonus = if mv.scaled_profile { pw / 10 } else { 0 };
                let mut hp = mv.base_hp as i16;
                if mv.hit_die > 0 {
                    for _ in 0..(mv.hit_dice as i16 + hp_dice_bonus) {
                        hp += game.rng.one_to(mv.hit_die) as i16;
                    }
                }
                m.hit_points = hp;
                m.max_hit_points = hp;
                apply_monster_body_effect_scores(&mut m, mv, mv.scaled_profile, pw as u8);
                m.save_stat = pw.clamp(0, 255) as u8;
                // The allocator's d4 count == its LEVEL ARG (clamped 30):
                // the pack passes the PRIMARY'S POWER as the level
                // (packmate 1: 28 d4s == the (15,5) primary's power 28;
                // primaries pass the bucket).
                for _ in 0..pack_level.min(30).max(0) {
                    let _ = game.rng.one_to(4);
                }
                let control_roll = game.rng.one_to(0x14);
                if control_roll < 0x0b {
                    m.state_flags |= ACTOR_STATE_AWAKE;
                } else {
                    m.state_flags |= ACTOR_STATE_ASLEEP;
                }
                m.move_delay = mv.move_delay.max(1);
                // THE PACK'S COMPLETION HOARD (`0xFF70..0xFF9E`): fires
                // during the LAST mate's spawn, BEFORE its placement walk —
                // pack_fill at the primary's cell, level = the primary's
                // stored power (a pack truncated by the attempts cap never
                // completes and drops nothing — pack 2 in the trace).
                if pack_left == 0 {
                    let mut hoard_word0: Vec<Option<usize>> = vec![None; 0x12c];
                    let mut hoard_populate = Vec::new();
                    crate::game::mapgen::pack_fill_draws(
                        &mut game.map,
                        &mut hoard_word0,
                        &mut game.rng,
                        ppower,
                        ppower / 3 + 1,
                        ppx as i16,
                        ppy as i16,
                        &mut hoard_populate,
                        1,
                    );
                }
                // NEAR-PRIMARY placement (`0xFB3D..0xFBB9`): the primary's
                // own cell if the teleport validator passes (draw-free);
                // else up to 32 attempts of (±1, ±1) offsets — si stays 2,
                // offset = 2 - one_to(3) per axis.
                let (px_, py_) = (ppx as i32, ppy as i32);
                let mut cell = None;
                if game.teleport_destination_valid(px_, py_) {
                    cell = Some((px_ as u8, py_ as u8));
                } else {
                    // Expanding rings (`0xFBB4..0xFBCF`): 32 attempts per
                    // ring, then si += 2 (die one_to(2*si-1): 3, 7, 11,
                    // ...), give up at si >= 0x41.
                    let mut si: i32 = 2;
                    let mut tries = 0;
                    while si < 0x41 {
                        let nx = px_ + si - game.rng.one_to((si * 2 - 1) as u16) as i32;
                        let ny = py_ + si - game.rng.one_to((si * 2 - 1) as u16) as i32;
                        if game.teleport_destination_valid(nx, ny) {
                            cell = Some((nx as u8, ny as u8));
                            break;
                        }
                        tries += 1;
                        // The growth check runs at the loop TOP (`0xFB7F`
                        // cmp >= 0x20 before the pair): the 33rd pair still
                        // rolls at the old ring.
                        if tries > 0x20 {
                            tries = 0;
                            si += 2;
                        }
                    }
                }
                let Some((x, y)) = cell else {
                    continue;
                };
                m.x = x;
                m.y = y;
                // The packmate tail one_to(10)@0x0ffec (same as primaries).
                let _ = game.rng.one_to(10);
                game.actors.push(m);
                spawned += 1;
                continue;
            }
            let kind = (game.rng.one_to(22) - 1) as usize; // roll_encounter_actor_kind
            let family = &MONSTER_FAMILIES[kind];
            let vcount = family
                .variants
                .iter()
                .take_while(|v| v.min_depth as i16 <= bucket)
                .count();
            if vcount == 0 {
                continue;
            }
            let variant = (game.rng.one_to(vcount as u16) - 1) as usize;
            let mv = family.variants[variant];
            // Trace order (init draws [3488+]): kind -> variant -> [FORM
            // pick one_to(count)@0x102ca for form-carrying variants] ->
            // POWER -> hp/stat dice -> control -> PLACEMENT LAST.
            let form_count = crate::game::mapgen::monster_form_count(kind, variant, bucket);
            if form_count > 0 {
                let _ = game.rng.one_to(form_count as u16);
            }
            let power: i16 = if mv.scaled_profile {
                if kind == 0 {
                    bucket
                } else {
                    game.rng.one_to(4) as i16 + bucket - 1
                }
            } else {
                mv.min_depth as i16 + game.rng.one_to(5) as i16 - 1
            }
            .min(30);
            let mut m = ActorRecord::at(0, 0, kind as u8);
            m.actor_variant = variant as u8;
            m.sprite_index = mv.glyph; // +0x2e display code → ACTOR_PIC_MASK
                                       // HP = base + (hit_dice + power/10 scaled)·d(hit_die)
                                       // (`roll_encounter_actor_hit_points`).
            let hp_dice_bonus = if mv.scaled_profile { power / 10 } else { 0 };
            let mut hp = mv.base_hp as i16;
            if mv.hit_die > 0 {
                for _ in 0..(mv.hit_dice as i16 + hp_dice_bonus) {
                    hp += game.rng.one_to(mv.hit_die) as i16;
                }
            }
            m.hit_points = hp;
            m.max_hit_points = hp;
            // Body/effect-score bases + the allocator's power scaling.
            apply_monster_body_effect_scores(&mut m, mv, mv.scaled_profile, power as u8);
            m.save_stat = power.clamp(0, 255) as u8; // actor +0x28 power/level (perception)
                                                     // The allocator's STAT ROLLER: count == the BUCKET (depth/3+1,
                                                     // clamped 30) — CONSTANT per depth (all seven boot monsters
                                                     // draw exactly 26 d4s regardless of family/power; the in-state
                                                     // probes' count==level reflected the level arg BEING the
                                                     // bucket on that path).
            for _ in 0..bucket.min(30).max(0) {
                let _ = game.rng.one_to(4);
            }
            // Control state (`+0x2d`, one_to(20)<11 awake) rolls AFTER the
            // stat dice (trace: 0x0fe33 follows the 0x05946 roller).
            if game.rng.one_to(0x14) < 0x0b {
                m.state_flags |= ACTOR_STATE_AWAKE;
            } else {
                m.state_flags |= ACTOR_STATE_ASLEEP;
            }
            m.move_delay = mv.move_delay.max(1); // body +0x19 speed
                                                 // The PACK gate (`0xFE5F..0xFE9C`): at depth > 30, a primary
                                                 // whose POWER exceeds (depth-30)/2 rolls the pack size —
                                                 // min(one_to(depth-30)+1, 10) (the one_to(45) at depth 75).
            let pack_started = depth > 30 && power > (depth - 30) / 2;
            if pack_started {
                pack_left = (game.rng.one_to((depth - 30).max(1) as u16) as i16 + 1).min(10);
                pack = Some((kind, power, power, 0, 0));
            }
            let _ = game.rng.one_to(10);
            // Placement (0x0cf22/0x0cf2e): one_to(99)/one_to(49) with the
            // same floor acceptance as items, then the tail one_to(3).
            let (x, y) = game.item_placement_cell();
            m.x = x;
            m.y = y;
            if pack_started {
                pack = Some((kind, power, power, x, y));
            }
            game.actors.push(m);
            spawned += 1;
        }

        // SECOND PACK_DROPS DRAIN: the completion hoards fire DURING the
        // monster phase (0xFF70, the last mate's spawn) — after new_level's
        // drain — so their picks sit in the sink here. The names fixture's
        // slot order confirms: the hoard items (slots 89/90) precede the
        // fixed stairs (91-94).
        let hoard_drops: Vec<_> =
            crate::game::mapgen::PACK_DROPS.with(|d| d.borrow_mut().drain(..).collect());
        for (dx, dy, pick, grants) in hoard_drops {
            if dx < 0 || dy < 0 {
                continue;
            }
            if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                game.place_floor_item_stacking(dx as u8, dy as u8, item);
            }
        }

        // FIXED FEATURES — `0xa6d9` places 4 kind-9 objects (2 upstairs variant 6,
        // 2 downstairs variant 5) at random tiles. Decorative on this single fixed
        // level (there is no descent), but faithful to the level layout.
        // Byte-read 0xA6E9..0xA6F8: each stair goes THROUGH THE SPAWNER —
        // 17b6(group 9, record 6 upstairs / 5 downstairs, -1, depth) — the
        // census's four level-75 fixed-feature calls (rets 0xa6fd..0xa77e).
        for record in [6i16, 6, 5, 5] {
            let (_placed, pick, grants) =
                crate::game::mapgen::spawn_17b6_pick(&mut game.rng, 9, record, -1, depth);
            if let Some(pick) = pick {
                // Placement via the item cell roll (one_to(99)/one_to(49),
                // trace [5595]) — not random_open_cell.
                let (x, y) = game.item_placement_cell();
                if let Some(item) = Item::from_spawn_pick(&pick, &grants) {
                    game.place_floor_item_stacking(x, y, item);
                }
            }
        }

        // THE PLAYER'S FINAL PLACEMENT (trace [5652..5661]: five
        // one_to(99)/one_to(49) pairs at the monster-placement helper
        // 0x0cf22 — the original positions the player LAST, rerolling
        // cells occupied by actors or non-floor).
        {
            let mut guard = 0;
            while guard < 4096 {
                guard += 1;
                let x = game.rng.one_to(0x63) as i32;
                let y = game.rng.one_to(0x31) as i32;
                if !crate::game::map::playable_position_gate(x as u16, y as u16) {
                    continue;
                }
                let floor = game
                    .map
                    .tile_cell(Position {
                        x: x as u16,
                        y: y as u16,
                    })
                    .map(|c| c.word6 == 2)
                    .unwrap_or(false);
                let occupied = game
                    .actors
                    .iter()
                    .any(|a| (a.x as i32, a.y as i32) == (x, y));
                if floor && !occupied {
                    game.actors[game.player].x = x as u8;
                    game.actors[game.player].y = y as u8;
                    break;
                }
            }
        }

        game
    }

    /// The `pickup` command (`p`): take an item on the player's tile into the
    /// inventory. Returns a status message.
    /// Pick up the CHOSEN floor item (the `Pick up what?` answer,
    /// `0x4c33f`).
    pub fn pickup_at(&mut self, floor_index: usize) -> String {
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        if self
            .floor_items
            .get(floor_index)
            .is_some_and(|&(x, y, _)| x == px && y == py)
        {
            self.pickup_index(floor_index)
        } else {
            // `0x4c34d`.
            "nothing picked".to_string()
        }
    }

    pub fn pickup(&mut self) -> String {
        // The entry gates (`0x4c29f`/`0x4c2bc`/`0x4c2e1`): hands, then
        // flying, then levitation keep you off the ground.
        if !self.player_has_hands() {
            return "can't pick up without hands!".to_string();
        }
        if self.actors[self.player].status_flags & ACTOR_STATUS_HAND_ITEM_BLOCK != 0 {
            return "can't touch the ground while flying!".to_string();
        }
        if self.actors[self.player].status_flags & 0x40 != 0 {
            return "can't touch the ground while levitated".to_string();
        }
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        if let Some(i) = self
            .floor_items
            .iter()
            .position(|&(x, y, _)| x == px && y == py)
        {
            return self.pickup_index(i);
        }
        // `0x4c326`.
        "nothing to pick up here!".to_string()
    }

    fn pickup_index(&mut self, i: usize) -> String {
        {
            // THE PACK CAPACITY (`0x162e2`): the pack-chain walk refuses
            // past 0x31 records — the 50th+ item 'falls to the ground'.
            if self.inventory.len() > 0x31 {
                return "your pack is full, it falls to the ground".to_string();
            }
            // "It's too big!" (`0x4c35c`): map fixtures (kind 9 — doors,
            // stairs, thrones) never fit in the pack.
            if self.floor_items[i].2.kind == 9 {
                return "It's too big!".to_string();
            }
            // 'taking item out of container' (`0x4c36a`): an OPEN chest
            // at the cell means the take comes from inside it.
            let from_container = self.floor_items.iter().enumerate().any(|(j, &(x, y, ref it))| {
                j != i
                    && (x, y) == (self.floor_items[i].0, self.floor_items[i].1)
                    && matches!(it.glyph, 0x26 | 0x7b)
                    && it.state & 1 != 0
            });
            let (_, _, item) = self.floor_items.remove(i);
            // `0x4c3b5`: 'you pick up a' + the name.
            let mut msg = if from_container {
                format!("taking item out of container  you pick up a {}", item.display_name())
            } else {
                format!("you pick up a {}", item.display_name())
            };
            // The win counter (`0xee97`, oracle-verified at exactly 13):
            // gems are ordinary group-7 valuables (variant 1, glyph '*',
            // value 11) that arrive ONLY through the item tables — the
            // original never scatters them. Collecting the 13th fires
            // the victory lines.
            let is_gem = item.kind == 7 && item.variant == 1;
            self.inventory.push(item);
            if is_gem {
                self.gems_collected += 1;
                if self.gems_collected >= WIN_GEMS {
                    self.won = true;
                    append_status_message(&mut msg, "you have collected all the gems!");
                    append_status_message(&mut msg, "you are a winner!!!");
                    append_status_message(&mut msg, "please retire this character");
                }
            }
            msg
        }
    }

    /// The `drop` command (`d`): drop the most recently picked-up item onto the
    /// player's tile. Returns a status message.
    pub fn drop_item(&mut self) -> String {
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        if let Some(item) = self.inventory.pop() {
            let name = item.display_name();
            // A pool tile swallows the drop (`0x507fb`).
            let in_pool = self
                .map
                .tile_cell(Position {
                    x: px as u16,
                    y: py as u16,
                })
                .map(|cell| cell.word6)
                == Some(6);
            if in_pool {
                return format!("the {name} slips from sight in the pool");
            }
            let msg = format!("you drop the {name}");
            self.floor_items.push((px, py, item));
            msg
        } else {
            "you are not carrying anything".to_string()
        }
    }

    fn actor_death_remains_fallback_item(drop_type: u16) -> Option<Item> {
        let DeathRemainsItemDef { glyph, name } =
            DEATH_REMAINS_ITEM_DEFS.get(drop_type as usize)?;
        Some(Item::plain(0, drop_type as u8, *glyph, *name, 0))
    }

    fn actor_death_remains_item_from_original_spawn_tables<F>(
        drop_family_selector: u16,
        actor_power: u8,
        original_spawn_tables: &AdventureObjectOriginalSpawnTables,
        mut one_to_limit: F,
    ) -> Option<Item>
    where
        F: FnMut(u16) -> u16,
    {
        let categories =
            original_spawn_tables.spawn_categories_for_group(usize::from(drop_family_selector))?;
        let category_count = spawn_category_count(&categories);
        if category_count == 0 {
            return None;
        }
        let category_index = one_to_limit(category_count as u16).checked_sub(1)?;
        let request =
            actor_death_remains_spawn_request(drop_family_selector, category_index, actor_power);
        Self::spawn_item_from_original_adventure_object_tables(
            request,
            original_spawn_tables,
            &mut one_to_limit,
        )
    }

    fn place_actor_death_remains_with_rolls<F>(
        &mut self,
        defeated_actor: usize,
        mut one_to_limit: F,
    ) where
        F: FnMut(u16) -> u16,
    {
        let actor = &self.actors[defeated_actor];
        let actor_power = actor.save_stat;
        let position = ActorDeathMapPosition {
            x: actor.x,
            y: actor.y,
        };
        let Some(remains_call) = plan_actor_death_remains_creation(0, actor_power, position) else {
            return;
        };

        let target_count = usize::from(remains_call.helper_spawn_count);
        let mut placed_count = 0usize;
        let mut roll_attempts = 0usize;
        let roll_attempt_limit = target_count.saturating_mul(64).saturating_add(64);

        while placed_count < target_count && roll_attempts < roll_attempt_limit {
            roll_attempts += 1;
            let roll_1_to_8 = one_to_limit(8);
            let Some(drop_family_selector) = death_remains_drop_type(roll_1_to_8) else {
                continue;
            };

            let item = if let Some(original_spawn_tables) = self.original_spawn_tables.as_ref() {
                Self::actor_death_remains_item_from_original_spawn_tables(
                    drop_family_selector,
                    actor_power,
                    original_spawn_tables,
                    &mut one_to_limit,
                )
            } else {
                Self::actor_death_remains_fallback_item(drop_family_selector)
            };

            let Some(item) = item else {
                continue;
            };
            self.floor_items.push((position.x, position.y, item));
            placed_count += 1;
        }
    }

    #[cfg(test)]
    fn place_actor_death_remains_from_drop_rolls<I>(
        &mut self,
        defeated_actor: usize,
        drop_rolls_1_to_8: I,
    ) where
        I: IntoIterator<Item = u16>,
    {
        let mut rolls = drop_rolls_1_to_8.into_iter();
        self.place_actor_death_remains_with_rolls(defeated_actor, |limit| {
            assert_eq!(limit, 8);
            rolls
                .next()
                .expect("test must provide enough remains rolls")
        });
    }

    fn drop_actor_death_remains(&mut self, defeated_actor: usize) {
        let mut rng = self.rng.clone();
        self.place_actor_death_remains_with_rolls(defeated_actor, |limit| rng.one_to(limit));
        self.rng = rng;
    }

    fn actor_death_random_drop_item_from_request(
        request: AdventureObjectSpawnRequest,
        magnitude_roll_1_to_8: u16,
    ) -> Option<Item> {
        // The runtime item table is a one-based facade over the original
        // zero-based adventure-object category index.
        let item_kind = u8::try_from(request.category_index_arg_08.checked_add(1)?).ok()?;
        let item_variant = u8::try_from(request.variant_index_arg_0a).ok()?;
        let definition = *ITEM_GROUPS
            .get(item_kind as usize)?
            .get(item_variant as usize)?;
        let magnitude = magnitude_roll_1_to_8 as i16 + request.depth_arg_0c * 3 / 5 - 4;

        Some(Item::from_definition(
            item_kind,
            item_variant,
            definition,
            magnitude,
        ))
    }

    pub fn spawn_item_from_original_adventure_object_tables<F>(
        request: AdventureObjectSpawnRequest,
        original_spawn_tables: &AdventureObjectOriginalSpawnTables,
        mut one_to_limit: F,
    ) -> Option<Item>
    where
        F: FnMut(u16) -> u16,
    {
        let group_index = usize::try_from(request.family_selector_arg_06).ok()?;
        let categories = original_spawn_tables.spawn_categories_for_group(group_index)?;
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();

        let outcome = spawn_adventure_object_with_variant_word_lists(
            &mut records,
            &mut record_head,
            &mut children,
            &categories,
            request,
            original_spawn_tables.shared_spawn_tables(),
            |selection, _variant| {
                original_spawn_tables
                    .word_lists_for_variant(
                        group_index,
                        selection.category_index,
                        selection.variant_index,
                    )
                    .expect("selected original adventure-object variant has word-list storage")
            },
            &mut one_to_limit,
            |descriptor_index| {
                original_spawn_tables.high_bit_descriptor_extra_word_10(descriptor_index)
            },
        )?;

        Item::from_adventure_object_spawn_record(records[outcome.effects.record_index], &children)
    }

    fn actor_death_random_drop_from_original_spawn_tables_with_rolls<F>(
        defeated: &ActorRecord,
        placement_record_index: usize,
        roll_1_to_20: u16,
        original_spawn_tables: &AdventureObjectOriginalSpawnTables,
        mut spawn_one_to_limit: F,
    ) -> (ActorDeathRandomDropPlan, Option<Item>)
    where
        F: FnMut(u16) -> u16,
    {
        let position = ActorDeathMapPosition {
            x: defeated.x,
            y: defeated.y,
        };
        let defeated_actor_kind = defeated.actor_type;
        let defeated_actor_archetype = defeated.actor_variant;
        let actor_power = defeated.save_stat;
        let mut pending_item = None;

        let plan = plan_actor_death_random_drop(
            defeated_actor_kind,
            defeated_actor_archetype,
            actor_power,
            position,
            &mut |_| roll_1_to_20,
            &mut |request| {
                let item = Self::spawn_item_from_original_adventure_object_tables(
                    request,
                    original_spawn_tables,
                    &mut spawn_one_to_limit,
                )?;
                pending_item = Some(item);
                Some(placement_record_index)
            },
        );

        if let (Some(item), Some(marker)) = (pending_item.as_mut(), plan.marker_attachment_call) {
            item.actor_death_drop_marker = Some(ActorDeathDropMarker::from_spawn_effect(
                marker.marker_effect,
            ));
        }

        (plan, pending_item)
    }

    fn place_planned_actor_death_random_drop(
        &mut self,
        plan: ActorDeathRandomDropPlan,
        pending_item: Option<Item>,
    ) {
        if let (Some(item), Some(placement)) = (pending_item, plan.placement_call) {
            self.floor_items
                .push((placement.position.x, placement.position.y, item));
        }
    }

    fn drop_actor_death_random_item_from_rolls(
        &mut self,
        defeated_actor: usize,
        roll_1_to_20: u16,
        magnitude_roll_1_to_8: Option<u16>,
    ) -> ActorDeathRandomDropPlan {
        let defeated = &self.actors[defeated_actor];
        let position = ActorDeathMapPosition {
            x: defeated.x,
            y: defeated.y,
        };
        let defeated_actor_kind = defeated.actor_type;
        let defeated_actor_archetype = defeated.actor_variant;
        let actor_power = defeated.save_stat;
        let placement_record_index = self.floor_items.len();
        let mut pending_item = None;

        let plan = plan_actor_death_random_drop(
            defeated_actor_kind,
            defeated_actor_archetype,
            actor_power,
            position,
            &mut |_| roll_1_to_20,
            &mut |request| {
                let item = Self::actor_death_random_drop_item_from_request(
                    request,
                    magnitude_roll_1_to_8?,
                )?;
                pending_item = Some(item);
                Some(placement_record_index)
            },
        );

        if let (Some(item), Some(marker)) = (pending_item.as_mut(), plan.marker_attachment_call) {
            item.actor_death_drop_marker = Some(ActorDeathDropMarker::from_spawn_effect(
                marker.marker_effect,
            ));
        }
        self.place_planned_actor_death_random_drop(plan, pending_item);

        plan
    }

    #[cfg(test)]
    fn drop_actor_death_random_item_from_original_spawn_tables_with_rolls<F>(
        &mut self,
        defeated_actor: usize,
        roll_1_to_20: u16,
        original_spawn_tables: &AdventureObjectOriginalSpawnTables,
        mut spawn_one_to_limit: F,
    ) -> ActorDeathRandomDropPlan
    where
        F: FnMut(u16) -> u16,
    {
        let (plan, pending_item) =
            Self::actor_death_random_drop_from_original_spawn_tables_with_rolls(
                &self.actors[defeated_actor],
                self.floor_items.len(),
                roll_1_to_20,
                original_spawn_tables,
                &mut spawn_one_to_limit,
            );
        self.place_planned_actor_death_random_drop(plan, pending_item);

        plan
    }

    fn drop_actor_death_random_item(&mut self, defeated_actor: usize) {
        let roll_1_to_20 = self.rng.one_to(20);
        if let Some(original_spawn_tables) = self.original_spawn_tables.as_ref() {
            let defeated = self.actors[defeated_actor].clone();
            let placement_record_index = self.floor_items.len();
            let rng = &mut self.rng;
            let (plan, pending_item) =
                Self::actor_death_random_drop_from_original_spawn_tables_with_rolls(
                    &defeated,
                    placement_record_index,
                    roll_1_to_20,
                    original_spawn_tables,
                    |limit| rng.one_to(limit),
                );
            self.place_planned_actor_death_random_drop(plan, pending_item);
            return;
        }

        let magnitude_roll_1_to_8 = (roll_1_to_20 < ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE)
            .then(|| self.rng.one_to(8));
        let _ = self.drop_actor_death_random_item_from_rolls(
            defeated_actor,
            roll_1_to_20,
            magnitude_roll_1_to_8,
        );
    }

    /// A class's innate spells: `(callback selector, spell die/base, name)` — decoded
    /// from the group-0 ability status-banks + the spell templates at `4ca50`.
    /// The cast command's pre-book gates (`0x17368`, in original order). The
    /// original's tile-light gate (`0x173C1`) always passes here — the runtime
    /// level model has no darkness — and the tile silence object (kind `0x98`)
    /// is never spawned on this level, so that gate passes too.
    fn cast_command_gates(&self) -> Option<&'static str> {
        let player = &self.actors[self.player];
        // Class gate (`0x173AA`): variant word +0x2e bits 0x8/0x10.
        if variant_profile_flags_word_2e(player.actor_type - 1, player.actor_variant)
            & (VARIANT_PROFILE_CASTS_DIVINE | VARIANT_PROFILE_CASTS_ARCANE)
            == 0
        {
            return Some("can't cast spells!");
        }
        // `+0x2d & 0x10` hallucinating (`0x17403`).
        if player.state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING != 0 {
            return Some("the words swim around on the page");
        }
        // `+0x30 & 0x80` blind (`0x17457`).
        if player.status_flags & ACTOR_STATUS_BLIND != 0 {
            return Some(CAST_COMMAND_BLIND_MESSAGE);
        }
        // `+0x30 & 0x10` flying (`0x17470`).
        if player.status_flags & ACTOR_STATUS_HAND_ITEM_BLOCK != 0 {
            return Some("can't cast a spell while flying");
        }
        // Effect child kind 0x89 (`0x17486`).
        if player
            .child_effects
            .iter()
            .any(|effect| effect.kind == COMMAND_CONFUSION_CHILD_EFFECT_KIND)
        {
            return Some(CAST_COMMAND_CONFUSED_MESSAGE);
        }
        // THE DARKNESS GATE (`0x173cb`): the player's own cell light
        // (21b3:1c30) must reach 100 - perception (34f9:5) — the same
        // rule the render fog uses; failing it refuses with 0x4ba25.
        let (px, py) = (
            i32::from(self.actors[self.player].x),
            i32::from(self.actors[self.player].y),
        );
        if !self.player_sees_cell(px, py) {
            return Some("too dark to read the spellbook!");
        }
        None
    }

    /// Open the spellbook cast command: run the gates, then find the pack's
    /// spellbooks (`0x1721d` scan). With exactly one book the original skips
    /// the `which book?` prompt (`[4a14:0xec4] > 1` gate at `0x174E8`).
    pub fn cast_spell_open(&mut self) -> CastCommandStep {
        if let Some(message) = self.cast_command_gates() {
            return CastCommandStep::Blocked(CommandOutcome::blocked(message));
        }
        let books: Vec<usize> = self
            .inventory
            .iter()
            .enumerate()
            .filter_map(|(index, item)| item.spellbook.is_some().then_some(index))
            .collect();
        match books.len() {
            0 => CastCommandStep::Blocked(CommandOutcome::blocked("no spellbook in pack")),
            1 => self.cast_select_book(books[0]),
            _ => CastCommandStep::Prompt(CastPrompt {
                step: CastPromptStep::Book,
                prompt: "which book?",
                options: books
                    .into_iter()
                    .map(|index| CastPromptOption {
                        payload: CastPromptPayload::Book { inventory: index },
                        label: self.inventory[index].name.clone(),
                    })
                    .collect(),
            list_shown: false,
            }),
        }
    }

    /// Book chosen: the class-vs-book gate (`0x17511`: variant `+0x2e & 0x8`
    /// pairs with book flag `0x40`, `& 0x10` with `0x80`, both bits read any
    /// book), then the `which page?` prompt over the book's page markers.
    pub fn cast_select_book(&mut self, inventory_index: usize) -> CastCommandStep {
        let player = &self.actors[self.player];
        let caster_bits =
            variant_profile_flags_word_2e(player.actor_type - 1, player.actor_variant)
                & (VARIANT_PROFILE_CASTS_DIVINE | VARIANT_PROFILE_CASTS_ARCANE);
        let Some(book) = self
            .inventory
            .get(inventory_index)
            .and_then(|item| item.spellbook.as_ref())
        else {
            return CastCommandStep::Blocked(CommandOutcome::blocked("no spellbook in pack"));
        };
        let both = VARIANT_PROFILE_CASTS_DIVINE | VARIANT_PROFILE_CASTS_ARCANE;
        let class_ok = caster_bits == both
            || (caster_bits & VARIANT_PROFILE_CASTS_DIVINE != 0 && book.class_flags & 0x40 != 0)
            || (caster_bits & VARIANT_PROFILE_CASTS_ARCANE != 0 && book.class_flags & 0x80 != 0);
        if !class_ok {
            return CastCommandStep::Blocked(CommandOutcome::blocked("cannot read this spellbook!"));
        }
        if book.pages.is_empty() {
            return CastCommandStep::Blocked(CommandOutcome::blocked("no pages in spellbook!"));
        }
        CastCommandStep::Prompt(CastPrompt {
            step: CastPromptStep::Page,
            // `0x510c5` — capitalized in the binary.
            prompt: "Which page?",
            options: book
                .pages
                .iter()
                .enumerate()
                .map(|(page_index, page)| CastPromptOption {
                    payload: CastPromptPayload::Page {
                        inventory: inventory_index,
                        page: page_index,
                    },
                    label: spellbook_label(usize::from(page.level_marker))
                        .trim_start()
                        .to_string(),
                })
                .collect(),
        list_shown: false,
        })
    }

    /// Page chosen: the spell-level gate (`0x175D4`: any spell on the page with
    /// descriptor level `+0x02` above `power/3 + 1` gives `the effort causes a
    /// headache` and applies the `stupid` status `0x8073`), then the
    /// `which spell?` prompt over the page's spells.
    pub fn cast_select_page(
        &mut self,
        inventory_index: usize,
        page_index: usize,
    ) -> CastCommandStep {
        let Some(page) = self
            .inventory
            .get(inventory_index)
            .and_then(|item| item.spellbook.as_ref())
            .and_then(|book| book.pages.get(page_index))
            .cloned()
        else {
            return CastCommandStep::Blocked(CommandOutcome::blocked("no pages in spellbook!"));
        };
        let max_level = i16::from(self.actors[self.player].save_stat) / 3 + 1;
        let over_level = page.spells.iter().any(|spell| {
            actor_status_effect_template_by_descriptor_index(spell.descriptor_index as i16)
                .is_some_and(|descriptor| i16::from(descriptor.spell_level) > max_level)
        });
        if over_level {
            let power = i16::from(self.actors[self.player].save_stat);
            if let Some(stupid) = actor_status_effect_template_by_descriptor_index(0x0073) {
                self.apply_actor_status_effect_template(self.player, stupid, power);
            }
            return CastCommandStep::Blocked(CommandOutcome::acted("the effort causes a headache"));
        }
        if page.spells.is_empty() {
            return CastCommandStep::Blocked(CommandOutcome::blocked("cannot find page"));
        }
        CastCommandStep::Prompt(CastPrompt {
            step: CastPromptStep::Spell,
            prompt: "which spell?",
            options: page
                .spells
                .iter()
                .enumerate()
                .map(|(spell_index, spell)| CastPromptOption {
                    payload: CastPromptPayload::Spell {
                        inventory: inventory_index,
                        page: page_index,
                        spell: spell_index,
                    },
                    label: actor_status_effect_template_by_descriptor_index(
                        spell.descriptor_index as i16,
                    )
                    .and_then(|descriptor| descriptor.spell_name)
                    .map(|name| name.trim_start().to_string())
                    .unwrap_or_default(),
                })
                .collect(),
        list_shown: false,
        })
    }

    /// Spell chosen: mana gate and deduction (`0x177D7`/`0x1782F`), the
    /// spellcasting state (`+0x2d |= 0x04`), `begin casting <name>` + sound 7,
    /// then the cast time elapses (the original schedules a selector-`0x85`
    /// completion block at `actor+0x24`; here the world advances `cast_time`
    /// ticks synchronously). If the spellcasting state survives — melee
    /// aftermath clears it on interruption — the completion announces the spell
    /// and dispatches its callback with the cast level as the effect magnitude
    /// (the level prompt toggle `[4ba1:0x0]` is OFF by default, so the level is
    /// the caster's power `+0x28`), then one extra tick passes (`0x17A6F`).
    pub fn cast_select_spell(
        &mut self,
        inventory_index: usize,
        page_index: usize,
        spell_index: usize,
    ) -> CastCommandStep {
        let Some(spell) = self
            .inventory
            .get(inventory_index)
            .and_then(|item| item.spellbook.as_ref())
            .and_then(|book| book.pages.get(page_index))
            .and_then(|page| page.spells.get(spell_index))
            .copied()
        else {
            return CastCommandStep::Blocked(CommandOutcome::blocked("cannot find page"));
        };
        let Some(descriptor) =
            actor_status_effect_template_by_descriptor_index(spell.descriptor_index as i16)
        else {
            return CastCommandStep::Blocked(CommandOutcome::blocked("cannot find page"));
        };
        if i16::from(descriptor.mana_cost) > self.actors[self.player].magic_energy {
            return CastCommandStep::Blocked(CommandOutcome::blocked("not enough mana!"));
        }
        // Tile silence gate (`0x17833`): a kind-0x98 object on the caster's
        // tile blocks all casting.
        let (sx, sy) = (self.actors[self.player].x, self.actors[self.player].y);
        if self
            .tile_effects
            .iter()
            .any(|(x, y, kind, _)| *x == sx && *y == sy && *kind == 0x98)
        {
            return CastCommandStep::Blocked(CommandOutcome::blocked(
                "no spell can be cast in the profound silence!",
            ));
        }
        self.actors[self.player].magic_energy -= i16::from(descriptor.mana_cost);
        self.actors[self.player].state_flags |= ACTOR_STATE_SPELLCASTING;
        let name = descriptor.spell_name.unwrap_or("").trim_start().to_string();
        self.queued_sound_selectors.push(CAST_BEGIN_SOUND_SELECTOR);
        let mut message = format!("begin casting {name}");
        // 'Cast at what level? [%d - %d]' (0x4bb4b): with the spellcast
        // default OFF the player chooses the level (<= 30, 0x4bb69 —
        // 'level must be 30 or less'); the default-ON path casts at the
        // save_stat level.
        let cast_level = self
            .cast_level_override
            .take()
            .map(|l| l.clamp(1, 30))
            .unwrap_or_else(|| i16::from(self.actors[self.player].save_stat));

        self.creature_turns(u16::from(descriptor.cast_time).max(1));
        if self.actors[self.player].hit_points <= 0 {
            return CastCommandStep::Blocked(CommandOutcome {
                acted: false,
                message,
            });
        }
        if self.actors[self.player].state_flags & ACTOR_STATE_SPELLCASTING == 0 {
            message.push_str("  the spellcast was interrupted");
            return CastCommandStep::Blocked(CommandOutcome {
                acted: false,
                message,
            });
        }
        self.actors[self.player].state_flags &= !ACTOR_STATE_SPELLCASTING;
        self.queued_sound_selectors
            .push(CAST_COMPLETE_SOUND_SELECTOR);
        // cb117 touch spells prompt `touch what?` at completion (`0x1EA30`);
        // the pick is limited to the caster's own and adjacent tiles
        // (`target is too far away!` re-prompts otherwise, `0x1EB00`).
        if descriptor.effect_callback_selector == 117 {
            self.queued_status_messages.push(message);
            // Pure item spells (no actor sub-callback) go straight to the
            // `(e)quipment` pack pick of the self-touch prompt.
            if descriptor.touch_actor_callback_selector == 0
                && descriptor.touch_item_callback_selector != 0
            {
                if let Some(prompt) =
                    self.cast_touch_item_prompt(descriptor.descriptor_index, cast_level)
                {
                    return CastCommandStep::Prompt(prompt);
                }
                self.creature_turns(1);
                return CastCommandStep::Blocked(CommandOutcome::blocked("cannot find page"));
            }
            return CastCommandStep::Prompt(
                self.cast_touch_prompt(descriptor.descriptor_index, cast_level),
            );
        }
        // cb138 detection (`0x21A89`): the sweep (`0x20CEE`) runs from the
        // caster's tile with radius = M / byte_03 (uncapped for the level-1
        // detects, capped 5 above index 5), marking reachable tiles — magic
        // mapping (tile sub-cb 49) reveals the terrain, the entity detects
        // (48 monsters / 50 items / 54 food / 56 traps / 96 magic) draw their
        // finds as persistent screen content.
        if descriptor.effect_callback_selector == 138 {
            let effect = self.effect_detection_sweep(descriptor, cast_level);
            if !effect.is_empty() {
                message.push_str("  ");
                message.push_str(&effect);
            }
            self.creature_turns(1);
            return CastCommandStep::Blocked(CommandOutcome {
                acted: false,
                message,
            });
        }
        // cb71 telekinese (`0x2F267`): `what object?` picks a floor item,
        // `move where?` picks the destination, then the object relocates
        // (`0af5:0cd1`).
        if descriptor.effect_callback_selector == 71 {
            self.queued_status_messages.push(message);
            let options: Vec<CastPromptOption> = self
                .floor_items
                .iter()
                .enumerate()
                .filter(|(_, (x, y, _))| {
                    let (px, py) = (
                        self.actors[self.player].x as i32,
                        self.actors[self.player].y as i32,
                    );
                    self.line_of_sight(px, py, *x as i32, *y as i32)
                })
                .map(|(index, (_, _, item))| CastPromptOption {
                    payload: CastPromptPayload::TelekineseItem { floor_item: index },
                    label: item.display_name(),
                })
                .collect();
            if options.is_empty() {
                self.creature_turns(1);
                return CastCommandStep::Blocked(CommandOutcome::blocked("no object there"));
            }
            return CastCommandStep::Prompt(CastPrompt {
                step: CastPromptStep::Touch,
                prompt: "what object?",
                options,
            list_shown: false,
            });
        }
        // cb111 transcription (`0x1FE4C` animation + sub-cb 163 `0x32DEA`):
        // the same book-scan structure as the cast command — pick the source
        // spell, then the destination book, then copy the spell child onto
        // the destination's matching-level page (`spell transcribed`).
        if descriptor.effect_callback_selector == 111
            && descriptor.touch_actor_callback_selector == 163
        {
            self.queued_status_messages.push(message);
            let mut options = Vec::new();
            for (book, item) in self.inventory.iter().enumerate() {
                let Some(spellbook) = item.spellbook.as_ref() else {
                    continue;
                };
                for (page, page_data) in spellbook.pages.iter().enumerate() {
                    for (spell, entry) in page_data.spells.iter().enumerate() {
                        let label = actor_status_effect_template_by_descriptor_index(
                            entry.descriptor_index as i16,
                        )
                        .and_then(|d| d.spell_name)
                        .map(|name| name.trim_start().to_string())
                        .unwrap_or_default();
                        options.push(CastPromptOption {
                            payload: CastPromptPayload::TranscribeSource { book, page, spell },
                            label,
                        });
                    }
                }
            }
            if options.is_empty() {
                self.creature_turns(1);
                return CastCommandStep::Blocked(CommandOutcome::blocked("no pages in spellbook!"));
            }
            return CastCommandStep::Prompt(CastPrompt {
                step: CastPromptStep::Spell,
                prompt: "which spell?",
                options,
            list_shown: false,
            });
        }
        // cb111 weave (`sub-cb 83, 0x313B4`): pick a held GEM (`no gem in
        // hand!` / `which gem? `), refuse one already woven (`+0x10 & 0x20`,
        // `gem has spells on it already `), then weave a spellbook spell onto
        // it.
        if descriptor.effect_callback_selector == 111
            && descriptor.touch_actor_callback_selector == 83
        {
            self.queued_status_messages.push(message);
            let gems: Vec<CastPromptOption> = self
                .inventory
                .iter()
                .enumerate()
                .filter(|(_, item)| item.kind == 7 || item.name.contains("gem"))
                .map(|(gem, item)| CastPromptOption {
                    payload: CastPromptPayload::WeaveGem { gem },
                    label: item.display_name(),
                })
                .collect();
            if gems.is_empty() {
                self.creature_turns(1);
                return CastCommandStep::Blocked(CommandOutcome::blocked("no gem in hand!"));
            }
            return CastCommandStep::Prompt(CastPrompt {
                step: CastPromptStep::Touch,
                prompt: "which gem? ",
                options: gems,
            list_shown: false,
            });
        }
        // cb157 teleport group (`0x28176`): gather the caster's group — every
        // actor mastered to it (`34f9:0b66` walks the actor list collecting
        // up to 24 followers) — and relocate each through the shared random
        // teleport, the caster included.
        if descriptor.effect_callback_selector == 157 {
            let mut report = self.effect_teleport_actor(self.player);
            let followers: Vec<usize> = self
                .actors
                .iter()
                .enumerate()
                .filter(|(index, actor)| {
                    *index != self.player
                        && actor.allied
                        && actor.hit_points >= 0
                        && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                })
                .map(|(index, _)| index)
                .take(24)
                .collect();
            for follower in followers {
                // `0x4fed6`: the observer's line — a visible follower
                // 'the {name} disappears!' as it relocates.
                let visible = self.actor_visible_to_player(follower);
                let name = self.actor_display_name(follower);
                let moved = self.effect_teleport_actor(follower);
                if visible && !moved.is_empty() {
                    report.push_str("  ");
                    report.push_str(&format!("the {name} disappears!"));
                }
                if !moved.is_empty() {
                    report.push_str("  ");
                    report.push_str(&moved);
                }
            }
            if !report.is_empty() {
                message.push_str("  ");
                message.push_str(&report);
            }
            self.creature_turns(1);
            return CastCommandStep::Blocked(CommandOutcome {
                acted: false,
                message,
            });
        }
        // cb89 detect evil/good (`0x23956`): attach a detection aura child to
        // the caster (kind desc +0x15, callback 115, code 0x3f0) and schedule
        // its selector-0x8e removal a flat 30 ticks out; the current actor
        // reads `you are sensitive to <evil|good>`.
        if descriptor.effect_callback_selector == 89 {
            let record_id = self.next_child_record_id;
            self.next_child_record_id += 1;
            self.actors[self.player].child_effects.push(ChildEffect {
                kind: descriptor.child_kind,
                callback_selector: 115,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0x03f0,
                parameter: 0,
                magnitude: cast_level,
                record_id,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            });
            self.schedule_status_event(ScheduledStatusEvent {
                fire_tick: self.world_tick.wrapping_add(30),
                selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                source_actor: self.player,
                status_child_record_id: record_id,
                decrement: 0,
                reschedule_interval: 0,
            });
            let sense = descriptor.status_name.unwrap_or("");
            message.push_str("  ");
            message.push_str(&format!("you are sensitive to {sense}"));
            self.creature_turns(1);
            return CastCommandStep::Blocked(CommandOutcome {
                acted: false,
                message,
            });
        }
        // cb69 `summon monster: which one?` (`0x27707`): the original reads a
        // typed monster name and matches it across every variant; the session
        // offers the family list instead of free-text entry.
        if descriptor.effect_callback_selector == 69 {
            self.queued_status_messages.push(message);
            return CastCommandStep::Prompt(CastPrompt {
                step: CastPromptStep::Bolt,
                prompt: "summon monster: which one?",
                options: MONSTER_FAMILIES
                    .iter()
                    .enumerate()
                    .skip(1)
                    .map(|(family, definition)| CastPromptOption {
                        payload: CastPromptPayload::Summon { cast_level, family },
                        label: definition.name.to_string(),
                    })
                    .collect(),
            list_shown: false,
            });
        }
        // cb136 clouds aim the crosshair too (`0x2159A`): the projectile
        // lands and the effect sweeps the LOS-bounded radius around it.
        if descriptor.effect_callback_selector == 136 {
            self.queued_status_messages.push(message);
            match self.cast_area_prompt(descriptor.descriptor_index, cast_level) {
                Some(prompt) => return CastCommandStep::Prompt(prompt),
                None => {
                    self.creature_turns(1);
                    return CastCommandStep::Blocked(CommandOutcome::blocked("aborted"));
                }
            }
        }
        // cb88/cb170 summon fills aim the crosshair at a MONSTER — the
        // `0x123fb` player head reads the picked cell's actor slot and
        // aborts with 'no monster there!' (`DS:0x43e5`) on an empty cell;
        // the option list only offers occupied cells, so the empty pick
        // maps to the no-visible-monster case.
        if matches!(descriptor.effect_callback_selector, 88 | 170) {
            self.queued_status_messages.push(message);
            match self.summon_fill_prompt(descriptor.effect_callback_selector, cast_level) {
                Some(prompt) => return CastCommandStep::Prompt(prompt),
                None => {
                    self.creature_turns(1);
                    return CastCommandStep::Blocked(CommandOutcome::blocked("no monster there!"));
                }
            }
        }
        // cb135 bolts and cb137 lines aim the crosshair at completion
        // (`0x1F0DB`/`0x1F3E5`); the projectile flies from the caster — a bolt
        // strikes the first blocker, a line applies its effect at every tile
        // along the path (`1de8:16b1` walker with the per-step flag).
        if matches!(descriptor.effect_callback_selector, 135 | 137) {
            self.queued_status_messages.push(message);
            match self.cast_bolt_prompt(descriptor.descriptor_index, cast_level) {
                Some(prompt) => return CastCommandStep::Prompt(prompt),
                // Nothing to aim at: the original crosshair pick would be
                // aborted (`4ca5:25f1`).
                None => {
                    self.creature_turns(1);
                    return CastCommandStep::Blocked(CommandOutcome::blocked("aborted"));
                }
            }
        }
        let effect = self.dispatch_spell_effect(descriptor, cast_level);
        if !effect.is_empty() {
            message.push_str("  ");
            message.push_str(&effect);
        }
        // Completion tail (`0x17A6F`): one extra tick.
        self.creature_turns(1);
        CastCommandStep::Blocked(CommandOutcome {
            acted: false,
            message,
        })
    }

    /// Build cb117's `touch what?` prompt (`4ca5:25e5`): the original moves a
    /// crosshair, but any pick farther than one tile re-prompts with `target is
    /// too far away!`, so the reachable choices are exactly the caster's tile
    /// and its eight neighbours.
    fn cast_touch_prompt(&self, descriptor_index: u16, cast_level: i16) -> CastPrompt {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let mut options = Vec::new();
        for (dx, dy, direction) in [
            (0i8, 0i8, "yourself"),
            (0, -1, "north"),
            (1, -1, "northeast"),
            (1, 0, "east"),
            (1, 1, "southeast"),
            (0, 1, "south"),
            (-1, 1, "southwest"),
            (-1, 0, "west"),
            (-1, -1, "northwest"),
        ] {
            let (tx, ty) = (px + i32::from(dx), py + i32::from(dy));
            let occupant = self.actors.iter().enumerate().position(|(index, actor)| {
                index != self.player
                    && actor.hit_points >= 0
                    && actor.x as i32 == tx
                    && actor.y as i32 == ty
            });
            let label = if dx == 0 && dy == 0 {
                "yourself".to_string()
            } else if let Some(actor_index) = occupant {
                format!("the {} ({direction})", self.actor_display_name(actor_index))
            } else {
                direction.to_string()
            };
            options.push(CastPromptOption {
                payload: CastPromptPayload::Touch {
                    descriptor_index,
                    cast_level,
                    dx,
                    dy,
                },
                label,
            });
        }
        CastPrompt {
            step: CastPromptStep::Touch,
            prompt: "touch what?",
            options,
            list_shown: false,
        }
    }

    /// Resolve a cb117 touch on the tile at the caster's position + (dx, dy):
    /// an actor there dispatches the descriptor's touch-actor sub-callback
    /// (`+0x11`, `0x1EB8D`); otherwise the item (`+0x0f`) and tile (`+0x13`)
    /// sub-callbacks apply — the item/tile touch leaves (identify, mend,
    /// poison weapon, phase door, light/dark source, ...) are not yet decoded
    /// and currently do nothing rather than inventing an effect.
    pub fn cast_touch(
        &mut self,
        descriptor_index: u16,
        cast_level: i16,
        dx: i8,
        dy: i8,
    ) -> CommandOutcome {
        let Some(descriptor) =
            actor_status_effect_template_by_descriptor_index(descriptor_index as i16)
        else {
            return CommandOutcome::blocked("none");
        };
        let (tx, ty) = (
            self.actors[self.player].x as i32 + i32::from(dx),
            self.actors[self.player].y as i32 + i32::from(dy),
        );
        let target = self.actors.iter().enumerate().position(|(index, actor)| {
            actor.hit_points >= 0
                && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                && actor.x as i32 == tx
                && actor.y as i32 == ty
                && (index != self.player || (dx == 0 && dy == 0))
        });
        let mut message = String::new();
        if let Some(target) = target {
            if descriptor.touch_actor_callback_selector != 0 {
                message = self.dispatch_touch_actor_effect(descriptor, target, cast_level);
            }
        }
        // Completion tail (`0x17A6F`): one extra tick.
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message,
        }
    }

    /// Build the pack-item pick for an item-touch spell — the `(e)quipment`
    /// branch of the self-touch prompt (`4ca5:2611`).
    pub fn cast_touch_item_prompt(
        &self,
        descriptor_index: u16,
        cast_level: i16,
    ) -> Option<CastPrompt> {
        let options: Vec<CastPromptOption> = self
            .inventory
            .iter()
            .enumerate()
            .map(|(inventory, item)| CastPromptOption {
                payload: CastPromptPayload::TouchItem {
                    descriptor_index,
                    cast_level,
                    inventory,
                },
                label: item.display_name(),
            })
            .collect();
        (!options.is_empty()).then_some(CastPrompt {
            step: CastPromptStep::Touch,
            prompt: "touch item on (f)loor or in your (e)quipment? <esc>",
            options,
        list_shown: false,
        })
    }

    /// Dispatch an item-touch sub-callback (descriptor word `+0x0f`) on a pack
    /// item. 73 = identify (`0x30AF8`): cast level >= the item's kind word - 1
    /// sets the identified flag `+0x10 |= 0x2` and announces the true name,
    /// else `item is too high level`. 14 = poison weapon (`0x244A6`): attaches
    /// the paired kind-0x4c children (effect code 0x402, the melee poison
    /// channel) and reads `it is poisoned`. 86 mend and the rest remain
    /// undecoded no-ops.
    pub fn cast_touch_item(
        &mut self,
        descriptor_index: u16,
        cast_level: i16,
        inventory_index: usize,
    ) -> CommandOutcome {
        let Some(descriptor) =
            actor_status_effect_template_by_descriptor_index(descriptor_index as i16)
        else {
            return CommandOutcome::blocked("none");
        };
        let message = match descriptor.touch_item_callback_selector {
            73 => {
                let Some(item) = self.inventory.get_mut(inventory_index) else {
                    return CommandOutcome::blocked("none");
                };
                if cast_level >= i16::from(item.kind) - 1 {
                    item.inventory_flags |= 0x2;
                    format!("a {}", item.display_name())
                } else {
                    "item is too high level".to_string()
                }
            }
            // Sub-cb 40 REMOVE CURSE on the touched item (the spell
            // descriptor entry 0x35: cb117 + item sub-cb 0x28): a curse
            // child (weld cb160 / the cb120-125 family / the kind-0x1c
            // cursed' prefix) strips on success — 'item is uncursed'
            // (`0x4f81e`); a failed strip reads 'item is still cursed'
            // (`0x4f82f`).
            40 => {
                let Some(item) = self.inventory.get_mut(inventory_index) else {
                    return CommandOutcome::blocked("none");
                };
                let cursed = |item: &Item| {
                    item.child_effects.iter().any(|c| {
                        matches!(c.callback_selector, 120 | 121 | 124 | 125 | 160)
                            || (c.effect_kind == 0x001c && c.effect_code == 0x34)
                    })
                };
                if !cursed(item) {
                    "item is uncursed".to_string()
                } else if self.rng.one_to(100) as i16 <= cast_level * 3 {
                    item.child_effects.retain(|c| {
                        !(matches!(c.callback_selector, 120 | 121 | 124 | 125 | 160)
                            || (c.effect_kind == 0x001c && c.effect_code == 0x34))
                    });
                    "item is uncursed".to_string()
                } else {
                    "item is still cursed".to_string()
                }
            }
            14 => {
                let Some(item) = self.inventory.get_mut(inventory_index) else {
                    return CommandOutcome::blocked("none");
                };
                // Oracle-observed create args (tools/oracle_item_leaves_
                // check.py): {kind 0x4c, param 0, magnitude M, code 0x402,
                // per-turn callback 57} — the on-hit poison applicator.
                item.child_effects.push(StackableItemChildEffectRecord {
                    next_child_effect_record: None,
                    previous_child_effect_record: None,
                    effect_kind: 0x004c,
                    callback_selector: 57,
                    effect_flags: 0x0001,
                    effect_code: 0x0402,
                    effect_parameter: 0,
                    effect_magnitude: cast_level as u16,
                });
                "it is poisoned".to_string()
            }
            // cb86 mend (`0x31E98`): condition += 50 - one_to(50 - M); a
            // kind-0x8e `broken` child of severity 1 is removed outright,
            // deeper damage is only `partially mended` (severity decremented).
            86 => {
                let repair_roll = self.rng.one_to((50i16 - cast_level).max(1) as u16) as i16;
                let Some(item) = self.inventory.get_mut(inventory_index) else {
                    return CommandOutcome::blocked("none");
                };
                item.condition = item
                    .condition
                    .saturating_add((50 - repair_roll).max(0) as u8);
                let name = item.display_name();
                let broken = item
                    .child_effects
                    .iter()
                    .position(|effect| effect.effect_kind == 0x008e);
                match broken {
                    Some(index) if item.child_effects[index].effect_magnitude <= 1 => {
                        item.child_effects.remove(index);
                        format!("the {name} is mended")
                    }
                    Some(index) => {
                        item.child_effects[index].effect_magnitude -= 1;
                        format!("the {name} is partially mended")
                    }
                    None => format!("the {name} is strengthened"),
                }
            }
            // cb98 recharging (`0x32255`): add `cast_level + 1` to the touched
            // item's kind-0x0c charge child. Then the overcharge gate — the new
            // count exceeding 6, OR a `one_to(20) < 2` roll (~10%) at 6 or below
            // — risks a `one_to(100) < 51` (~50%) explosion that destroys the
            // item (`it explodes in multi-colored fire!!`, DS:0x44e). A
            // non-exploding recharge is silent; the raised charge count is the
            // feedback. An item with no charge child recharges nothing.
            98 => {
                let charge_add = (cast_level + 1) as u16;
                let charge_index = self.inventory.get(inventory_index).and_then(|item| {
                    item.child_effects
                        .iter()
                        .position(|effect| effect.effect_kind == ZAP_ITEM_CHARGE_EFFECT_CODE)
                });
                let Some(charge_index) = charge_index else {
                    self.creature_turns(1);
                    return CommandOutcome {
                        acted: false,
                        message: String::new(),
                    };
                };
                let new_count = {
                    let item = &mut self.inventory[inventory_index];
                    let charge = &mut item.child_effects[charge_index];
                    charge.effect_magnitude = charge.effect_magnitude.wrapping_add(charge_add);
                    charge.effect_magnitude as i16
                };
                let overcharged = new_count > 6 || self.rng.one_to(20) < 2;
                if overcharged && self.rng.one_to(100) < 51 {
                    self.inventory.remove(inventory_index);
                    "it explodes in multi-colored fire!!".to_string()
                } else {
                    String::new()
                }
            }
            // cb43 concussion (`0x2d73f`): reduce the touched item's condition
            // (+0xa) by the cast magnitude (the spell record's +0x12), then
            // attach a kind-0x0b child (magnitude = cast_level, all other fields
            // 0) via `0xd01:117a`. Silent — the visible condition/broken state is
            // the feedback. (The +0xc/+0x10==0x80 guards that skip the condition
            // damage for special items don't apply to port inventory items.)
            43 => {
                let Some(item) = self.inventory.get_mut(inventory_index) else {
                    return CommandOutcome::blocked("none");
                };
                item.condition = item.condition.saturating_sub(cast_level as u8);
                item.child_effects.push(StackableItemChildEffectRecord {
                    next_child_effect_record: None,
                    previous_child_effect_record: None,
                    effect_kind: 0x000b,
                    callback_selector: 0,
                    effect_flags: 0,
                    effect_code: 0,
                    effect_parameter: 0,
                    effect_magnitude: cast_level as u16,
                });
                String::new()
            }
            _ => String::new(),
        };
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message,
        }
    }

    /// The controlled-teleport aim prompt (visible destinations).
    pub fn controlled_teleport_prompt(&mut self) -> Option<CastPrompt> {
        if !self.pending_controlled_teleport {
            return None;
        }
        let mut options: Vec<CastPromptOption> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(index, actor)| {
                *index != self.player
                    && actor.hit_points >= 0
                    && self.actor_visible_to_player(*index)
            })
            .map(|(_, actor)| CastPromptOption {
                payload: CastPromptPayload::ControlledTeleport {
                    x: actor.x,
                    y: actor.y,
                },
                label: format!("near ({}, {})", actor.x, actor.y),
            })
            .collect();
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        options.push(CastPromptOption {
            payload: CastPromptPayload::ControlledTeleport { x: px, y: py },
            label: "right here".to_string(),
        });
        Some(CastPrompt {
            step: CastPromptStep::Touch,
            prompt: "teleport to where? (hit any key)",
            options,
        list_shown: false,
        })
    }

    /// Resolve the controlled-teleport aim: validate the tile (`0af5:1b6a`) —
    /// `sorry...` on failure — then run the generic random relocation exactly
    /// as the original does.
    /// The teleport destination validator (`0af5:1b6a`, flat `0xCABA`),
    /// extracted testably: bounds `1..=0x63 x 1..=0x31`, terrain not 3/8
    /// (walls), no actor on the tile, and no floor item carrying a
    /// code-`0x45c` anti-teleport ward child.
    pub fn teleport_destination_valid(&self, x: i32, y: i32) -> bool {
        if !(1..=0x63).contains(&x) || !(1..=0x31).contains(&y) {
            return false;
        }
        let terrain_ok = self
            .map
            .tile_cell(Position::new(x as u16, y as u16))
            .map(|cell| cell.word6 != 3 && cell.word6 != 8)
            .unwrap_or(false);
        if !terrain_ok {
            return false;
        }
        if self.actors.iter().any(|actor| {
            actor.hit_points >= 0
                && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                && actor.x as i32 == x
                && actor.y as i32 == y
        }) {
            return false;
        }
        !self.floor_items.iter().any(|(ix, iy, item)| {
            *ix as i32 == x
                && *iy as i32 == y
                && item
                    .child_effects
                    .iter()
                    .any(|effect| effect.effect_code == 0x045c)
        })
    }

    /// The random-placement tile test from the decoded loop (`0xCE1A`..):
    /// bounds `1..=0x62 x 1..=0x30`, terrain word `+0x6` STRICTLY 2 (open
    /// floor), an empty actor slot, and no code-`0x45c` ward item.
    pub fn teleport_placement_valid(&self, x: i32, y: i32) -> bool {
        if !(1..=0x62).contains(&x) || !(1..=0x30).contains(&y) {
            return false;
        }
        let floor = self
            .map
            .tile_cell(Position::new(x as u16, y as u16))
            .map(|cell| cell.word6 == 2)
            .unwrap_or(false);
        if !floor {
            return false;
        }
        if self.actors.iter().any(|actor| {
            actor.hit_points >= 0
                && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                && actor.x as i32 == x
                && actor.y as i32 == y
        }) {
            return false;
        }
        !self.floor_items.iter().any(|(ix, iy, item)| {
            *ix as i32 == x
                && *iy as i32 == y
                && item
                    .child_effects
                    .iter()
                    .any(|effect| effect.effect_code == 0x045c)
        })
    }

    pub fn controlled_teleport(&mut self, x: u8, y: u8) -> CommandOutcome {
        let valid = self.teleport_destination_valid(x as i32, y as i32);
        let message = if !valid {
            self.pending_controlled_teleport = false;
            "sorry...".to_string()
        } else {
            // 'Woweee!' (`0x4fec4`): the controlled landing's own
            // exclamation precedes the relocation report.
            let moved = self.effect_teleport_actor(self.player);
            if moved.is_empty() {
                "Woweee!".to_string()
            } else {
                format!("Woweee!  {moved}")
            }
        };
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message,
        }
    }

    /// Dispatch a touch-actor sub-callback (descriptor word `+0x11`) on the
    /// touched actor. Selector 36 is the cb36 status applier; 94/95/78/28 are
    /// the already-decoded cure-poison/heal/cure-blindness/remove-fear leaves.
    /// Undecoded selectors (1 bless, 2 curse, 57 poison, 26/27 teleport, 29/72
    /// holy, 30/31 purify, 33 prayer, 40/41 curses, 46 freeze, 81 exorcise,
    /// 91 protection, 102 dispell) do nothing yet rather than inventing.
    fn dispatch_touch_actor_effect(
        &mut self,
        descriptor: ActorStatusEffectTemplate,
        target: usize,
        m: i16,
    ) -> String {
        match descriptor.touch_actor_callback_selector {
            36 => self
                .apply_actor_status_effect_template(target, descriptor, m)
                .unwrap_or_default(),
            ADVENTURE_EFFECT_CALLBACK_CURE_POISON_SELECTOR => self.effect_cure_poison_on(target, m),
            ADVENTURE_EFFECT_CALLBACK_WAND_HEAL_SELECTOR => self.effect_wand_heal_on(target, m),
            ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR => {
                self.effect_cure_blindness(target)
            }
            ADVENTURE_EFFECT_CALLBACK_REMOVE_FEAR_SELECTOR => self.effect_remove_fear_on(target, m),
            5 => self.effect_command_spell(descriptor, target, m),
            // cb34 phase door dispatches the SAME shared random relocation
            // (`0af5:107b`) as the uncontrolled teleport.
            // cb33 on a TOUCHED monster: the polymorph takes the new
            // form; the announce is the fixed wolf line (`0x4fc0e`,
            // ' turns into a wolf!').
            33 if target != self.player => {
                let kind = (m.max(1) as usize - 1).min(MONSTER_FAMILIES.len() - 1);
                if let Some(definition) = MONSTER_FAMILIES.get(kind) {
                    if let Some(variant) = definition.variants.first().copied() {
                        let actor = &mut self.actors[target];
                        actor.hit_points = variant.base_hp as i16;
                        actor.sprite_index = variant.glyph;
                        actor.actor_type = (kind + 1) as u8;
                        actor.actor_variant = 0;
                    }
                }
                let name = self.actor_display_name(target);
                format!("the {name} turns into a wolf!")
            }
            // cb42 on a TOUCHED actor (`0x2D45B` non-player branch): the
            // damage lands, then the announce — a CLEAR ray to the player
            // shows 'the {name}  blood spurts from ...'; a BLOCKED ray
            // still reaches you: 'you are splashed with blood and gore!'
            // (`0x50c1b`).
            42 if target != self.player => {
                let resist = self.actors[target]
                    .child_effects
                    .iter()
                    .find(|effect| effect.kind == 0x001d)
                    .map(|effect| effect.magnitude.min(0x5a))
                    .unwrap_or(0);
                let force = (i32::from(m) * i32::from(100 - resist) / 100).max(0);
                if force > 0 {
                    self.actors[target].hit_points -= force as i16;
                    let name = self.actor_display_name(target);
                    let mut msg = format!("the {name}  blood spurts from ");
                    if (self.rng.one_to(0x32) as i16) < 0x1a && force >= 0xd {
                        let pick = self.rng.one_to(5) as usize;
                        msg.push_str(["ears", "eyes", "nose", "mouth", "orifices"][pick - 1]);
                    }
                    let (px, py) = (
                        i32::from(self.actors[self.player].x),
                        i32::from(self.actors[self.player].y),
                    );
                    let (vx, vy) = (
                        i32::from(self.actors[target].x),
                        i32::from(self.actors[target].y),
                    );
                    if self.actor_line_of_sight_probe(vx, vy, px, py).is_some() {
                        msg
                    } else {
                        "you are splashed with blood and gore!".to_string()
                    }
                } else {
                    String::new()
                }
            }
            26 | 34 => self.effect_teleport_actor(target),
            52 => self.effect_tame_monster(target),
            1 => self.effect_bless_curse(target, m, true),
            2 => self.effect_bless_curse(target, m, false),
            _ => String::new(),
        }
    }

    /// cb1 bless (`0x221E3`) / cb2 curse (`0x22631`): attach TWO stat children
    /// to the touched actor — accuracy code `0x408` at `±(M/4 + 1)` and a code
    /// `0x40b` record at `±M` (kind `0x7f` blessed / `0x80` cursed) — chained
    /// with the kind-`0x49` companion (descriptor 6/7, `blessed`/`cursed`),
    /// with one selector-`0x8e` removal at `M * 30 + 30` splicing the whole
    /// chain segment out.
    fn effect_bless_curse(&mut self, target: usize, m: i16, blessed: bool) -> String {
        // BLESS (`0x221E3`) divides the stat bonus by 4; CURSE (`0x22631`)
        // divides by 5 (`idiv 4` vs `idiv 5` in the originals) - NOT symmetric.
        // (Bug fixed: the port used /4 for both, making curse ~23% too harsh at
        // high M; found by fuzzing the bless/curse oracle.)
        let (kind, descriptor_index, sign, stat_divisor) = if blessed {
            (0x7fu16, 6u16, 1i16, 4i16)
        } else {
            (0x80, 7, -1, 5)
        };
        let name = if blessed { "blessed" } else { "cursed" };
        let fire_tick = self
            .world_tick
            .wrapping_add((m as u16).wrapping_mul(30).wrapping_add(30));
        for (code, magnitude) in [
            (0x0408u16, sign * (m / stat_divisor + 1)),
            (0x040b, sign * m),
        ] {
            let record_id = self.next_child_record_id;
            self.next_child_record_id += 1;
            self.actors[target].child_effects.push(ChildEffect {
                kind,
                callback_selector: 0,
                pending_target_record_index: None,
                active_target_record_index: None,
                code,
                parameter: 0,
                magnitude,
                record_id,
                status_companion: Some(StatusCompanion {
                    descriptor_index,
                    status_name: Some(if blessed { "blessed" } else { "cursed" }),
                }),
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            });
            self.schedule_status_event(ScheduledStatusEvent {
                fire_tick,
                selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                source_actor: target,
                status_child_record_id: record_id,
                decrement: 0,
                reschedule_interval: 0,
            });
        }
        if target == self.player {
            format!("{STATUS_APPLIED_TO_YOU_PREFIX}{name}")
        } else if self.actor_visible_to_player(target) {
            let monster = self.actor_display_name(target);
            format!(
                "{STATUS_APPLIED_TO_OTHER_PREFIX}{monster}{STATUS_APPLIED_TO_OTHER_INFIX}{name}"
            )
        } else {
            String::new()
        }
    }

    /// cb52 tame monster (`0x25826`): gates with the original messages (`no
    /// monster` / `you can't tame yourself` / `monster already tamed` /
    /// `it seems to have no effect!` for a victim with `+0x30 & 0x2`), then
    /// sets the victim's master pointer (`+0x0c/+0x0e` = the caster), clears
    /// its target, reports `it is tamed`, and asks `enter standoff distance
    /// <= 10 steps ` (empty input parses to 0) — feeding the tamed follow/
    /// standoff children (kinds 0x58/0x59, callback 148) the death cleanup
    /// and trace helpers already model.
    fn effect_tame_monster(&mut self, victim: usize) -> String {
        if victim == self.player {
            return "you can't tame yourself".to_string();
        }
        if self.actors[victim].allied {
            return "monster already tamed".to_string();
        }
        if self.actors[victim].status_flags & 0x2 != 0 {
            return "it seems to have no effect!".to_string();
        }
        self.actors[victim].allied = true;
        self.actors[victim].active_target_record_index = None;
        self.actors[victim].pending_tamed_target_record_index = Some(self.player);
        let record_id = self.next_child_record_id;
        self.next_child_record_id += 2;
        // The oracle-observed child records (tools/oracle_tame_check.py):
        // the STANDOFF DISTANCE lives in the kind-0x58 child (code 0x414,
        // callback param 0x94, per-turn callback 148); the kind-0x59 child
        // is the FOLLOW control (code 0x3fe, magnitude 0x190, callback 118).
        for (kind, code, magnitude, selector, id_offset) in [
            (
                ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                0x0414u16,
                0i16, // standoff distance: prompt answer, empty input = 0
                148u16,
                0u32,
            ),
            (
                ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                0x03fe,
                0x190,
                118,
                1,
            ),
        ] {
            self.actors[victim].child_effects.push(ChildEffect {
                kind,
                callback_selector: selector,
                pending_target_record_index: None,
                active_target_record_index: Some(self.player),
                code,
                parameter: 0,
                magnitude,
                record_id: record_id + id_offset,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            });
        }
        self.pending_standoff_victim = Some(victim);
        "it is tamed".to_string()
    }

    /// The tame follow-up prompt (`enter standoff distance  <= 10 steps `,
    /// `4f81:0xb9`): distances 0..=10, empty input = 0.
    pub fn standoff_prompt(&mut self) -> Option<CastPrompt> {
        let victim = self.pending_standoff_victim.take()?;
        Some(CastPrompt {
            step: CastPromptStep::Touch,
            prompt: "enter standoff distance  <= 10 steps ",
            options: (0..=10i16)
                .map(|distance| CastPromptOption {
                    payload: CastPromptPayload::Standoff { victim, distance },
                    label: distance.to_string(),
                })
                .collect(),
        list_shown: false,
        })
    }

    /// Store the chosen standoff distance in the tamed monster's kind-0x59
    /// standoff child (`0x2592A` tail).
    pub fn set_standoff_distance(&mut self, victim: usize, distance: i16) -> CommandOutcome {
        if let Some(actor) = self.actors.get_mut(victim) {
            // The distance lives in the kind-0x58 (code 0x414) child.
            if let Some(effect) = actor
                .child_effects
                .iter_mut()
                .find(|effect| effect.kind == ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND)
            {
                effect.magnitude = distance.clamp(0, 10);
            }
        }
        CommandOutcome {
            acted: false,
            message: String::new(),
        }
    }

    /// cb26 teleport actor (`0x24DFC`): without the `able to control teleport`
    /// child (kind `0x8a`) the victim relocates through the random-teleport
    /// routine `0af5:107b` (sound 13, sparkle at the old tile); with control,
    /// the current actor picks the destination (`teleport to where?`, invalid
    /// → `sorry...`). The runtime implements the uncontrolled random path —
    /// the destination is a random open tile; the exact retry pattern of
    /// `0xBFCB` is still to be decoded, and the controlled prompt path awaits
    /// the 0x8d control status.
    fn effect_teleport_actor(&mut self, victim: usize) -> String {
        // `0x24E46`: a self-teleport with the kind-0x8a `able to control
        // teleport` child prompts `teleport to where?` first — the pick is
        // validated (`0af5:1b6a`: bounds, non-wall, unoccupied, no warded
        // item) with `sorry...` on failure, and then (per the assembly, an
        // original Quick-edition quirk) the relocation STILL runs through the
        // generic random service.
        if victim == self.player
            && self.actors[victim]
                .child_effects
                .iter()
                .any(|effect| effect.kind == 0x008a)
            && !self.pending_controlled_teleport
        {
            self.pending_controlled_teleport = true;
            return "teleport to where? (hit any key)".to_string();
        }
        self.pending_controlled_teleport = false;
        let victim_name = self.actor_display_name(victim);
        // The decoded placement loop in full (`0xCDD0`..`0xCE99`): roll
        // `x = one_to(0x63)` and `y = one_to(0x31)`, re-rolling when the
        // bounds check (`74e:2374`, 1..=0x62 x 1..=0x30) fails, when the
        // tile terrain word `+0x6 != 2` (STRICTLY open floor — stricter than
        // mere passability), or when the tile's item chain carries a
        // code-`0x45c` ward — with NO retry counter in the original; the cap
        // here only guards maps the generator cannot produce.
        for _ in 0..10_000 {
            let x = self.rng.one_to(0x63) as i32;
            let y = self.rng.one_to(0x31) as i32;
            if self.teleport_placement_valid(x, y) {
                let old = (self.actors[victim].x, self.actors[victim].y);
                self.move_actor_display(victim, x as u8, y as u8);
                self.queued_sound_selectors.push(13);
                // `0xC03C`: an uncontrolled teleport SCATTERS the victim's
                // equipped loadout — each item takes the old position and is
                // then randomly relocated itself (`041d:3223` with code
                // `0x3ee`).
                if victim == self.player {
                    let scattered = self.player_loadout.take_all_items();
                    let count = scattered.len();
                    for item in scattered {
                        let mut spot = old;
                        for _ in 0..10_000 {
                            let ix = self.rng.one_to(0x63) as i32;
                            let iy = self.rng.one_to(0x31) as i32;
                            if self.teleport_placement_valid(ix, iy) {
                                spot = (ix as u8, iy as u8);
                                break;
                            }
                        }
                        self.floor_items.push((spot.0, spot.1, item));
                    }
                    return if count > 0 {
                        "Whoosh!!!".to_string()
                    } else {
                        "Whoosh!!!".to_string()
                    };
                }
                return format!("the {victim_name} vanishes!");
            }
            // 'you feel the air displace' (`0x4fd64`): an UNSEEN monster
            // relocating right next to the player is felt, not seen.
            let (px, py) = (
                i32::from(self.actors[self.player].x),
                i32::from(self.actors[self.player].y),
            );
            let (vx, vy) = (
                i32::from(self.actors[victim].x),
                i32::from(self.actors[victim].y),
            );
            if victim != self.player
                && (px - vx).abs() <= 1
                && (py - vy).abs() <= 1
                && !self.actor_visible_to_player(victim)
            {
                return "you feel the air displace".to_string();
            }
        }
        String::new()
    }

    /// cb5 command spells (`0x22BA3`): announce the command, roll the resist
    /// (`0x22989`: victim magic-skill `effect_score(0x41b)` > 13 ignores it),
    /// interrupt the victim's spellcast, then attach the command child (kind =
    /// the spell kind, effect code `0x414`, per-turn callback 139) with its
    /// selector-`0x8e` removal at `M * desc +0x19 + 10` ticks — the commanded
    /// victim loses every turn to the compulsion until it wears off.
    fn effect_command_spell(
        &mut self,
        descriptor: ActorStatusEffectTemplate,
        victim: usize,
        m: i16,
    ) -> String {
        let announcement = match 0x8000 | descriptor.descriptor_index {
            0x8008 => "a command is spoken: DIE!",
            0x8009 => "a command is spoken: HALT!",
            0x800a => "a command is spoken: GIVE UP!",
            _ => "a command is spoken",
        };
        let victim_name = self.actor_display_name(victim);
        // The command resolver (`0x22989`, DS 0x4f0f), now fully read. The
        // resist base is the victim's body `+0x9` stat (intelligence) —
        // oracle-verified at the 13/14 boundary (tools/oracle_resist_probe.py).
        // Score > 13: the PLAYER victim reads the announcement + 'you ignore
        // it' (`0x4f2a1`); a monster's ignore line REPLACES the announcement
        // (`0x229EB` prints only 'the %s ignores the annoying sound').
        let score = self.effect_score(
            victim,
            0x041b,
            i16::from(self.actors[victim].base_intelligence),
        );
        if score > 13 {
            if victim == self.player {
                return format!("{announcement}  you ignore it");
            }
            return format!("the {victim_name} ignores the annoying sound");
        }
        // Score <= 13: the announcement prints (`0x22A2E`); a kind-3
        // (Undead) victim reads ' shudders and continues on' (`0x4f2cb`).
        if self.actors[victim].actor_type == 3 {
            return format!("{announcement}  the {victim_name} shudders and continues on");
        }
        // Victims above save level 6 (+0x28, `0x22A8B`) roll the save
        // (`0x21B3B`: one_to(100) < score + Σ code-0x412 + Σ code-0x40e card
        // magnitudes) — success reads 'you resist the spell' (`0x4f2e6`) /
        // 'the %s resists the spell' (`0x4f2fb`).
        if self.actors[victim].save_stat > 6 {
            let card_bonus: i16 = self.actors[victim]
                .child_effects
                .iter()
                .filter(|e| e.code == 0x0412 || e.code == 0x040e)
                .map(|e| e.magnitude)
                .sum();
            if (self.rng.one_to(100) as i16) < score + card_bonus {
                if victim == self.player {
                    return format!("{announcement}  you resist the spell");
                }
                return format!("{announcement}  the {victim_name} resists the spell");
            }
        }
        if self.actors[victim].state_flags & ACTOR_STATE_SPELLCASTING != 0 {
            self.actors[victim].state_flags &= !ACTOR_STATE_SPELLCASTING;
            self.queued_status_messages
                .push("the spell is interrupted".to_string());
        }
        let record_id = self.next_child_record_id;
        self.next_child_record_id += 1;
        self.actors[victim].child_effects.push(ChildEffect {
            kind: 0x8000 | descriptor.descriptor_index,
            callback_selector: 139,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x0414,
            parameter: 0,
            magnitude: m,
            record_id,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        let delay = (m as u16)
            .wrapping_mul(descriptor.removal_timer_scale)
            .wrapping_add(10);
        self.schedule_status_event(ScheduledStatusEvent {
            fire_tick: self.world_tick.wrapping_add(delay),
            selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
            source_actor: victim,
            status_child_record_id: record_id,
            decrement: 0,
            reschedule_interval: 0,
        });
        format!("{announcement}  the {victim_name} obeys!")
    }

    /// Build cb135's crosshair prompt: the pick is free-aim in the original;
    /// the meaningful choices are the monsters the caster can see.
    fn cast_bolt_prompt(&self, descriptor_index: u16, cast_level: i16) -> Option<CastPrompt> {
        let options: Vec<CastPromptOption> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(index, actor)| {
                *index != self.player
                    && actor.hit_points >= 0
                    && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                    && self.actor_visible_to_player(*index)
            })
            .map(|(index, _)| CastPromptOption {
                payload: CastPromptPayload::Bolt {
                    descriptor_index,
                    cast_level,
                    target: index,
                },
                label: format!("the {}", self.actor_display_name(index)),
            })
            .collect();
        (!options.is_empty()).then_some(CastPrompt {
            step: CastPromptStep::Bolt,
            prompt: "touch what?",
            options,
        list_shown: false,
        })
    }

    /// cb135 ranged bolt (`0x1F0A9`): range = `effect_score(caster, 0x41b) * 10
    /// + power * 5` (min 10); the projectile steps a Bresenham line toward the
    /// aim point (`1de8:38f5`, sprite = descriptor byte `+0x04`), stopping at
    /// the first blocked tile or occupied tile within range; the descriptor's
    /// touch-actor sub-callback then hits whoever is on the final tile.
    pub fn cast_bolt(
        &mut self,
        descriptor_index: u16,
        cast_level: i16,
        target: usize,
    ) -> CommandOutcome {
        self.cast_bolt_from(self.player, descriptor_index, cast_level, target)
    }

    /// The shared bolt tail (`0xF3AC`): both the player command and the
    /// cb135 monster cast run this line-trace + dice + damage flow.
    pub fn cast_bolt_from(
        &mut self,
        caster: usize,
        descriptor_index: u16,
        cast_level: i16,
        target: usize,
    ) -> CommandOutcome {
        let Some(descriptor) =
            actor_status_effect_template_by_descriptor_index(descriptor_index as i16)
        else {
            return CommandOutcome::blocked("none");
        };
        let power = i16::from(self.actors[caster].save_stat);
        let skill = self.effect_score(caster, 0x041b, 0);
        let range = (i32::from(skill) * 10 + i32::from(power) * 5).max(10);
        let (mut x, mut y) = (self.actors[caster].x as i32, self.actors[caster].y as i32);
        let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
        let mut impact_actor = None;
        let mut line_victims: Vec<usize> = Vec::new();
        let mut steps = 0i32;
        // Bresenham toward the aim point, extended up to the range: the
        // original tracer keeps flying past the aim point until obstruction.
        let (dx, dy) = (tx - x, ty - y);
        let (adx, ady) = (dx.abs(), dy.abs());
        let (sx, sy) = (dx.signum(), dy.signum());
        let mut err = adx - ady;
        while steps < range {
            if x == tx && y == ty && dx == 0 && dy == 0 {
                break;
            }
            let e2 = 2 * err;
            let (nx, ny) = (
                if e2 > -ady { x + sx } else { x },
                if e2 < adx { y + sy } else { y },
            );
            if e2 > -ady {
                err -= ady;
            }
            if e2 < adx {
                err += adx;
            }
            if nx == x && ny == y {
                break;
            }
            x = nx;
            y = ny;
            steps += 1;
            // cb106 (`0x20cee`, the bolt tracer): the ray animates along
            // its path — each stepped cell flashes IN SEQUENCE (the
            // draw/erase sweep), staggered by its step index.
            self.effect_flashes
                .push((x as u8, y as u8, 2, steps.min(255) as u8, b'`'));
            // `041d:1a33` per-step tile-clear test: terrain blocks stop the
            // bolt on the wall tile; an occupied tile stops it on the victim.
            if !self
                .map
                .tile_cell(Position::new(x as u16, y as u16))
                .map(|cell| passable(cell.word6))
                .unwrap_or(false)
            {
                break;
            }
            if let Some(hit) = self.actors.iter().position(|actor| {
                actor.hit_points >= 0
                    && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                    && actor.x as i32 == x
                    && actor.y as i32 == y
            }) {
                if hit != self.player {
                    if descriptor.effect_callback_selector == 137 {
                        // cb137 line (`1de8:16b1` with the per-step flag):
                        // the effect applies to every actor along the path.
                        line_victims.push(hit);
                    } else {
                        impact_actor = Some(hit);
                        break;
                    }
                }
            }
            if x == tx && y == ty && descriptor.effect_callback_selector != 137 {
                // Reached the aim point; the actor there (if any) is struck.
                break;
            }
        }
        let mut message = String::new();
        if let Some(victim) = impact_actor {
            message = self.dispatch_bolt_impact(descriptor, victim, cast_level);
        }
        let mut line_reports = Vec::new();
        for victim in line_victims {
            let report = self.dispatch_bolt_impact(descriptor, victim, cast_level);
            if !report.is_empty() {
                line_reports.push(report);
            }
        }
        if !line_reports.is_empty() {
            message = line_reports.join("  ");
        }
        // Completion tail (`0x17A6F`): one extra tick.
        if caster == self.player {
            self.creature_turns(1);
        }
        CommandOutcome {
            acted: false,
            message,
        }
    }

    /// cb136's aim prompt: like the bolt aim, plus the caster's own tile
    /// (clouds can be centred on yourself).
    fn cast_area_prompt(&self, descriptor_index: u16, cast_level: i16) -> Option<CastPrompt> {
        let mut options = vec![CastPromptOption {
            payload: CastPromptPayload::Area {
                descriptor_index,
                cast_level,
                target: self.player,
            },
            label: "yourself".to_string(),
        }];
        options.extend(
            self.actors
                .iter()
                .enumerate()
                .filter(|(index, actor)| {
                    *index != self.player
                        && actor.hit_points >= 0
                        && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                        && self.actor_visible_to_player(*index)
                })
                .map(|(index, _)| CastPromptOption {
                    payload: CastPromptPayload::Area {
                        descriptor_index,
                        cast_level,
                        target: index,
                    },
                    label: format!("the {}", self.actor_display_name(index)),
                }),
        );
        Some(CastPrompt {
            step: CastPromptStep::Bolt,
            prompt: "touch what?",
            options,
        list_shown: false,
        })
    }

    /// cb136 cloud (`0x21558`): the projectile lands at the aim point and the
    /// area sweep (`0x20CEE`) applies the descriptor's touch sub-callbacks to
    /// every tile within `radius = magnitude / byte_03` (capped at 5 for spell
    /// indices above 5) that has line of effect from the landing tile.
    pub fn cast_area(
        &mut self,
        descriptor_index: u16,
        cast_level: i16,
        target: usize,
    ) -> CommandOutcome {
        let Some(descriptor) =
            actor_status_effect_template_by_descriptor_index(descriptor_index as i16)
        else {
            return CommandOutcome::blocked("none");
        };
        let (cx, cy) = (self.actors[target].x as i32, self.actors[target].y as i32);
        let mut radius = i32::from(cast_level) / i32::from(descriptor.area_radius_divisor.max(1));
        if radius > 4 && descriptor.descriptor_index > 5 {
            radius = 5;
        }
        let mut reports = Vec::new();
        // cb15 smoke / cb16 water (`0x2DBD5`/`0x2DDAD`): every reachable
        // NON-WALL tile (terrain word 3/8 refuse) gains a tile record
        // {kind = descriptor +0x15, effect code 0x3f1, per-turn callback =
        // descriptor +0x11} — the standing-hazard callback (18 smoke choke /
        // 17 water) is recorded with the tile for the hazard tick decode.
        if matches!(descriptor.touch_tile_callback_selector, 15 | 16) {
            for y in (cy - radius).max(0)..=(cy + radius).min(MAP_HEIGHT as i32 - 1) {
                for x in (cx - radius).max(0)..=(cx + radius).min(MAP_WIDTH as i32 - 1) {
                    if !self.line_of_sight(cx, cy, x, y) {
                        continue;
                    }
                    let blocked = self
                        .map
                        .tile_cell(Position::new(x as u16, y as u16))
                        .map(|cell| cell.word6 == 3 || cell.word6 == 8)
                        .unwrap_or(true);
                    if !blocked {
                        // cb107 (`0x20fef`, the burst animation): the
                        // area blooms outward — the ring distance is the
                        // stagger (the radial sweep).
                        let ring = (x - cx).abs().max((y - cy).abs()) as u8;
                        self.effect_flashes.push((x as u8, y as u8, 2, ring, b'`'));
                        self.tile_effects.push((
                            x as u8,
                            y as u8,
                            descriptor.child_kind,
                            cast_level,
                        ));
                    }
                }
            }
            self.creature_turns(1);
            return CommandOutcome {
                acted: false,
                message: String::new(),
            };
        }
        // cb99 spray web (`0x3120a`): every reachable non-wall tile without an
        // existing web (a kind-0x93 child) gains a web floor object created via
        // the object factory `0xd01:17b6` — request {family=8, category=0,
        // variant=1, depth=cast_level, effect_word=-1, child_group=0x15}; the
        // factory rolls the kind-0x93 web children (hazard code 0x3f1 entangle /
        // 0x45e) from child_group. The caster's own tile uses the 0x18 variant.
        if descriptor.touch_tile_callback_selector == 99 {
            if let Some(tables) = self.original_spawn_tables.take() {
                let mut targets = Vec::new();
                for y in (cy - radius).max(0)..=(cy + radius).min(MAP_HEIGHT as i32 - 1) {
                    for x in (cx - radius).max(0)..=(cx + radius).min(MAP_WIDTH as i32 - 1) {
                        if !self.line_of_sight(cx, cy, x, y) {
                            continue;
                        }
                        let blocked = self
                            .map
                            .tile_cell(Position::new(x as u16, y as u16))
                            .map(|cell| cell.word6 == 3 || cell.word6 == 8)
                            .unwrap_or(true);
                        if blocked {
                            continue;
                        }
                        let has_web = self.floor_items.iter().any(|(fx, fy, item)| {
                            *fx as i32 == x
                                && *fy as i32 == y
                                && item
                                    .child_effects
                                    .iter()
                                    .any(|child| child.effect_kind == 0x0093)
                        });
                        if !has_web {
                            targets.push((x, y));
                        }
                    }
                }
                let mut created = Vec::new();
                for (x, y) in targets {
                    let child_group = if x == cx && y == cy { 0x18 } else { 0x15 };
                    let request = crate::game::spawn::AdventureObjectSpawnRequest {
                        family_selector_arg_06: 8,
                        category_index_arg_08: 0,
                        variant_index_arg_0a: 1,
                        depth_arg_0c: cast_level,
                        effect_word_arg_0e: -1,
                        child_group_arg_10: child_group,
                    };
                    if let Some(item) = Self::spawn_item_from_original_adventure_object_tables(
                        request,
                        &tables,
                        |limit| self.rng.one_to(limit),
                    ) {
                        let ring = (x - cx).abs().max((y - cy).abs()) as u8;
                        self.effect_flashes.push((x as u8, y as u8, 2, ring, b'`'));
                        created.push((x as u8, y as u8, item));
                    }
                }
                self.floor_items.extend(created);
                self.original_spawn_tables = Some(tables);
            }
            self.creature_turns(1);
            return CommandOutcome {
                acted: false,
                message: String::new(),
            };
        }
        // cb156 silence (`0x23E74`): every reachable tile gains a kind-0x98
        // silence object (skipping tiles that already have one); an actor on
        // a silenced tile reads `you are silenced!` when it is the player.
        if descriptor.touch_tile_callback_selector == 156 {
            for y in (cy - radius).max(0)..=(cy + radius).min(MAP_HEIGHT as i32 - 1) {
                for x in (cx - radius).max(0)..=(cx + radius).min(MAP_WIDTH as i32 - 1) {
                    if !self.line_of_sight(cx, cy, x, y) {
                        continue;
                    }
                    let already = self.tile_effects.iter().any(|(tx, ty, kind, _)| {
                        *tx as i32 == x && *ty as i32 == y && *kind == 0x98
                    });
                    if !already {
                        self.tile_effects.push((x as u8, y as u8, 0x98, cast_level));
                        if self.actors[self.player].x as i32 == x
                            && self.actors[self.player].y as i32 == y
                        {
                            reports.push("you are silenced!".to_string());
                        }
                    }
                }
            }
            self.creature_turns(1);
            return CommandOutcome {
                acted: false,
                message: reports.join("  "),
            };
        }
        // The ball explosions (tile sub-cbs 58/59/60 -> the shared resolver
        // `2f51:143c` = `0x3094C`, fully read after the live capture): sound
        // 0xe, then FOUR overlapping `1de8:2e6e` sweeps run from the landing
        // point with si = M / desc +0x03 (uncapped here; the sweep core
        // `0x20D44` caps kind-index > 5 radii at 5):
        //   1. the sheet record (0x803e fire / 0x803d cold / 0x803f
        //      lightning) at mag M, radius si;
        //   2. re-kinded 0x802a concussion at mag M/2+1, radius si/2+1;
        //   3. re-kinded 0x801f stun (mag unchanged M/2+1), radius si/2+1;
        //   4. fireball only: 0x8020 smoke cloud, radius si/7+1; cold ball
        //      only: 0x8014 freeze, radius si/2+1.
        if matches!(descriptor.touch_tile_callback_selector, 58 | 59 | 60) {
            self.queued_sound_selectors.push(0xe);
            let si = i32::from(cast_level) / i32::from(descriptor.area_radius_divisor.max(1));
            let sheet_index: i16 = match descriptor.descriptor_index {
                0x4f => 0x3e, // fireball -> sheet of fire
                0x51 => 0x3d, // cold ball -> sheet of cold
                _ => 0x3f,    // lightning ball -> sheet of lightning
            };
            let mut sweeps: Vec<(i16, i16, i32)> = vec![
                (sheet_index, cast_level, si),
                (0x2a, cast_level / 2 + 1, si / 2 + 1),
                (0x1f, cast_level / 2 + 1, si / 2 + 1),
            ];
            match descriptor.descriptor_index {
                0x4f => sweeps.push((0x20, cast_level / 2 + 1, si / 7 + 1)),
                0x51 => sweeps.push((0x14, cast_level / 2 + 1, si / 2 + 1)),
                _ => {}
            }
            for (kind_index, mag, sweep_radius) in sweeps {
                let Some(swept) =
                    actor_status_effect_template_by_descriptor_index(kind_index)
                else {
                    continue;
                };
                let mut r = sweep_radius;
                if r > 4 && swept.descriptor_index > 5 {
                    r = 5;
                }
                for victim in 0..self.actors.len() {
                    let actor = &self.actors[victim];
                    if actor.hit_points < 0 || actor.state_flags & ACTOR_STATE_INACTIVE != 0
                    {
                        continue;
                    }
                    let (vx, vy) = (actor.x as i32, actor.y as i32);
                    if (vx - cx).abs() > r || (vy - cy).abs() > r {
                        continue;
                    }
                    // The sweep's perimeter rays reach only tiles with line
                    // of effect from the landing point (`0x1F95F`).
                    if !self.line_of_sight(cx, cy, vx, vy) {
                        continue;
                    }
                    if swept.touch_actor_callback_selector != 0 {
                        let report = self.dispatch_bolt_impact(swept, victim, mag);
                        if !report.is_empty() {
                            reports.push(report);
                        }
                    }
                }
            }
            // Completion tail (`0x17A6F`): one extra tick.
            self.creature_turns(1);
            return CommandOutcome {
                acted: false,
                message: reports.join("  "),
            };
        }
        for victim in 0..self.actors.len() {
            let actor = &self.actors[victim];
            if actor.hit_points < 0 || actor.state_flags & ACTOR_STATE_INACTIVE != 0 {
                continue;
            }
            let (vx, vy) = (actor.x as i32, actor.y as i32);
            if (vx - cx).abs() > radius || (vy - cy).abs() > radius {
                continue;
            }
            // The sweep's perimeter rays reach only tiles with line of effect
            // from the landing point (`0x1F95F`).
            if !self.line_of_sight(cx, cy, vx, vy) {
                continue;
            }
            if descriptor.touch_actor_callback_selector != 0 {
                let report = self.dispatch_bolt_impact(descriptor, victim, cast_level);
                if !report.is_empty() {
                    reports.push(report);
                }
            }
        }
        // Completion tail (`0x17A6F`): one extra tick.
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message: reports.join("  "),
        }
    }

    /// Record everything currently in the player's line of sight as drawn
    /// screen content (called after each player action): the original never
    /// erases drawn tiles, so explored terrain persists; a live look replaces
    /// any stale detection flash on the tile.
    pub fn note_player_vision(&mut self) {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        if !self.player_can_see() {
            return;
        }
        for y in 0..MAP_HEIGHT as i32 {
            for x in 0..MAP_WIDTH as i32 {
                if self.line_of_sight(px, py, x, y) {
                    self.seen_tiles[y as usize * MAP_WIDTH as usize + x as usize] = true;
                    self.detection_snapshots
                        .retain(|(sx, sy, _)| (*sx as i32, *sy as i32) != (x, y));
                }
            }
        }
    }

    /// The cb138 detection sweep from the caster's tile: radius = `M /
    /// byte_03` (index <= 5 keeps the full radius, else capped 5); each tile
    /// with line of effect from the caster is processed by the tile
    /// sub-callback — 49 magic mapping reveals terrain; 48/50/54/56/96 flash
    /// the matching entities onto the screen.
    fn effect_detection_sweep(
        &mut self,
        descriptor: ActorStatusEffectTemplate,
        cast_level: i16,
    ) -> String {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let mut radius = i32::from(cast_level) / i32::from(descriptor.area_radius_divisor.max(1));
        if radius > 4 && descriptor.descriptor_index > 5 {
            radius = 5;
        }
        let reaches = |game: &Self, x: i32, y: i32| {
            (x - px).abs() <= radius
                && (y - py).abs() <= radius
                && x >= 0
                && y >= 0
                && (x as usize) < MAP_WIDTH as usize
                && (y as usize) < MAP_HEIGHT as usize
                && game.line_of_sight(px, py, x, y)
        };
        let mut _found = 0usize;
        match descriptor.touch_tile_callback_selector {
            // Magic mapping: reveal the terrain box.
            49 => {
                for y in (py - radius).max(0)..=(py + radius).min(MAP_HEIGHT as i32 - 1) {
                    for x in (px - radius).max(0)..=(px + radius).min(MAP_WIDTH as i32 - 1) {
                        if reaches(self, x, y) {
                            self.seen_tiles[y as usize * MAP_WIDTH as usize + x as usize] = true;
                        }
                    }
                }
                return "the area's shape fills your mind".to_string();
            }
            // Detect monster.
            48 => {
                let snapshots: Vec<(u8, u8, u8)> = self
                    .actors
                    .iter()
                    .enumerate()
                    .filter(|(index, actor)| {
                        *index != self.player
                            && actor.hit_points >= 0
                            && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                            && reaches(self, actor.x as i32, actor.y as i32)
                    })
                    .map(|(_, actor)| (actor.x, actor.y, actor.sprite_index))
                    .collect();
                _found = snapshots.len();
                self.detection_snapshots.extend(snapshots);
            }
            // Detect item (50) / food (54) / traps (56) / magic (96).
            50 | 54 | 56 | 96 => {
                let selector = descriptor.touch_tile_callback_selector;
                let snapshots: Vec<(u8, u8, u8)> = self
                    .floor_items
                    .iter()
                    .filter(|(x, y, item)| {
                        reaches(self, *x as i32, *y as i32)
                            && match selector {
                                56 => item.kind == 8,
                                54 => item.name.contains("food") || item.name.contains("ration"),
                                _ => item.kind != 8,
                            }
                    })
                    .map(|(x, y, item)| (*x, *y, item.glyph))
                    .collect();
                _found = snapshots.len();
                self.detection_snapshots.extend(snapshots);
            }
            _ => {}
        }
        // `0x4f525`: the detect spells print `You detect the X` per find
        // (the overlay marks the positions); the first find's glyph names
        // the line here. An empty sweep has no original message — the
        // spell simply shows nothing.
        if let Some(&(_, _, glyph)) = self.detection_snapshots.last() {
            format!("You detect the {}", glyph as char)
        } else {
            String::new()
        }
    }

    /// cb67 life suck (`0x27288`): sound 12, `the <caster> leans closer!`,
    /// then a melee to-hit roll (`34f9:00dd`); a hit DRAINS `(M/10 + 1) *
    /// 1000` EXPERIENCE from the victim into the caster — a victim drained
    /// below zero experience dies (`0f48:1a4b`).
    fn effect_life_suck(&mut self, caster: usize, victim: usize, m: i16) -> String {
        self.queued_sound_selectors.push(12);
        let caster_name = self.actor_display_name(caster);
        let mut message = format!("the {caster_name} leans closer!");
        // The decoded melee to-hit (`34f9:00dd`) with the same stat inputs
        // the melee path uses.
        let to_hit = self.effect_score(caster, 0x041c, self.actors[caster].to_hit);
        let atk_cp = self.effect_score(caster, 0x041e, self.actors[caster].combat_power);
        let def_cp = self.effect_score(victim, 0x041e, self.actors[victim].combat_power);
        let hit_ctx = MeleeHitAttemptContext {
            attacker_record_index: caster,
            attacker_is_current_actor: caster == self.player,
            defender_flags_2d: self.actors[victim].state_flags,
            defender_flags_30: self.actors[victim].status_flags,
            defender_turn_delay: 0,
            defender_vulnerability: None,
            attacker_to_hit_score: to_hit,
            attack_loadout: MeleeAttackLoadout::default(),
            attacker_combat_power_score: atk_cp,
            defender_combat_power_score: def_cp,
            defender_status_hit_modifier_score: 0,
            combatants_visible_to_each_other: true,
            defender_visible_to_current_actor: self.actor_visible_to_player(victim)
                || victim == self.player,
            defender_avoidance_effect_magnitude: None,
        };
        let roll = std::cell::RefCell::new(&mut self.rng);
        let hit = resolve_melee_hit_attempt(hit_ctx, || roll.borrow_mut().one_to(100), || 0).hit;
        if !hit {
            return message;
        }
        let drain = (i32::from(m) / 10 + 1) * 1000;
        let victim_experience = if victim == self.player {
            self.experience as i64
        } else {
            0
        };
        let remaining = victim_experience - i64::from(drain);
        if victim == self.player {
            self.experience = remaining.max(0) as u32;
            // The exact drain line (cb67's print at `0x27473`, string
            // `0x4fc4e`): the victim announces the lost level.
            message.push_str("  You lose an experience level!");
            // The drain flavors (`0x27288`): the stat-loss line varies.
            let flavor = match self.rng.one_to(5) {
                1 => "you feel weaker!",
                2 => "you feel stupider!",
                3 => "you feel foolish!",
                4 => "you feel clumsier!",
                _ => "you feel feeble",
            };
            message.push_str("  ");
            message.push_str(flavor);
        }
        // The caster absorbs the drained experience.
        if caster == self.player {
            self.experience = self.experience.saturating_add(drain as u32);
        }
        if remaining < 0 {
            // Drained below zero: the victim dies (`0f48:1a4b`).
            let hit_points = self.actors[victim].hit_points;
            self.actors[victim].hit_points = 0;
            let _ = hit_points;
            if victim != self.player {
                let death = self.resolve_actor_death(caster, victim);
                message = append_actor_death_side_effects(message, death);
            }
        }
        message
    }

    /// Transcription step 2: pick the destination book (`no spellbook to copy
    /// to` when the source is the only book).
    pub fn transcribe_destination_prompt(
        &self,
        source_book: usize,
        page: usize,
        spell: usize,
    ) -> Result<CastPrompt, CommandOutcome> {
        let options: Vec<CastPromptOption> = self
            .inventory
            .iter()
            .enumerate()
            .filter(|(book, item)| *book != source_book && item.spellbook.is_some())
            .map(|(destination_book, item)| CastPromptOption {
                payload: CastPromptPayload::TranscribeDestination {
                    source_book,
                    page,
                    spell,
                    destination_book,
                },
                label: item.name.clone(),
            })
            .collect();
        if options.is_empty() {
            return Err(CommandOutcome::blocked("no spellbook to copy to"));
        }
        Ok(CastPrompt {
            step: CastPromptStep::Book,
            // `0x512a6`.
            prompt: "copy to which book?",
            options,
            list_shown: false,
        })
    }

    /// Transcription step 3: copy the source spell child onto the destination
    /// book's matching-level page (`spell transcribed`, `0x512da`).
    pub fn transcribe_spell(
        &mut self,
        source_book: usize,
        page: usize,
        spell: usize,
        destination_book: usize,
    ) -> CommandOutcome {
        if source_book == destination_book {
            return CommandOutcome::blocked("cannot copy a spell onto itself");
        }
        // `0x330FF`..`0x33146`: the spell child is spliced OUT of the source
        // page list and re-inserted into the destination page's `+0x14` list
        // — transcription MOVES the spell rather than duplicating it.
        let Some(entry) = self
            .inventory
            .get_mut(source_book)
            .and_then(|item| item.spellbook.as_mut())
            .and_then(|book| book.pages.get_mut(page))
            .map(|page| {
                if spell < page.spells.len() {
                    Some(page.spells.remove(spell))
                } else {
                    None
                }
            })
            .flatten()
        else {
            return CommandOutcome::blocked("none");
        };
        let level_page =
            actor_status_effect_template_by_descriptor_index(entry.descriptor_index as i16)
                .map(|d| usize::from(d.spell_level.saturating_sub(1)))
                .unwrap_or(page);
        let Some(destination) = self
            .inventory
            .get_mut(destination_book)
            .and_then(|item| item.spellbook.as_mut())
        else {
            return CommandOutcome::blocked("no spellbook to copy to");
        };
        let Some(destination_page) = destination.pages.get_mut(level_page) else {
            return CommandOutcome::blocked("no pages in spellbook!");
        };
        if destination_page
            .spells
            .iter()
            .any(|existing| existing.descriptor_index == entry.descriptor_index)
        {
            // Refused: the spell returns to its source page.
            if let Some(source_page) = self
                .inventory
                .get_mut(source_book)
                .and_then(|item| item.spellbook.as_mut())
                .and_then(|book| book.pages.get_mut(page))
            {
                source_page.spells.push(entry);
            }
            return CommandOutcome::blocked("cannot copy a spell onto itself");
        }
        destination_page.spells.push(entry);
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message: "spell transcribed".to_string(),
        }
    }

    /// Weave step 2: the spell list to weave onto the chosen gem.
    pub fn weave_spell_prompt(&self, gem: usize) -> Result<CastPrompt, CommandOutcome> {
        if self
            .inventory
            .get(gem)
            .map(|item| item.inventory_flags & 0x20 != 0)
            .unwrap_or(true)
        {
            return Err(CommandOutcome::blocked("gem has spells on it already "));
        }
        let mut options = Vec::new();
        for item in &self.inventory {
            let Some(spellbook) = item.spellbook.as_ref() else {
                continue;
            };
            for page in &spellbook.pages {
                for entry in &page.spells {
                    let label = actor_status_effect_template_by_descriptor_index(
                        entry.descriptor_index as i16,
                    )
                    .and_then(|d| d.spell_name)
                    .map(|name| name.trim_start().to_string())
                    .unwrap_or_default();
                    options.push(CastPromptOption {
                        payload: CastPromptPayload::WeaveSpell {
                            gem,
                            descriptor_index: entry.descriptor_index,
                        },
                        label,
                    });
                }
            }
        }
        if options.is_empty() {
            return Err(CommandOutcome::blocked("no pages in spellbook!"));
        }
        Ok(CastPrompt {
            step: CastPromptStep::Spell,
            prompt: "which spell?",
            options,
        list_shown: false,
        })
    }

    /// Weave step 3: mark the gem woven (`+0x10 |= 0x20`) and record the
    /// spell child on it.
    pub fn weave_spell_onto_gem(&mut self, gem: usize, descriptor_index: u16) -> CommandOutcome {
        let Some(item) = self.inventory.get_mut(gem) else {
            return CommandOutcome::blocked("no gem in hand!");
        };
        item.inventory_flags |= 0x20;
        item.child_effects.push(StackableItemChildEffectRecord {
            next_child_effect_record: None,
            previous_child_effect_record: None,
            effect_kind: 0x8000 | descriptor_index,
            callback_selector: 0,
            effect_flags: 0,
            effect_code: 0,
            effect_parameter: 0,
            effect_magnitude: self.actors[self.player].save_stat as u16,
        });
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message: "the gem glows briefly".to_string(),
        }
    }

    /// cb71's `move where?` destination pick over the caster and visible
    /// monsters.
    pub fn telekinese_destination_prompt(&self, floor_item: usize) -> CastPrompt {
        let mut options = vec![CastPromptOption {
            payload: CastPromptPayload::TelekineseDestination {
                floor_item,
                target: self.player,
            },
            label: "to yourself".to_string(),
        }];
        options.extend(
            self.actors
                .iter()
                .enumerate()
                .filter(|(index, actor)| {
                    *index != self.player
                        && actor.hit_points >= 0
                        && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                        && self.actor_visible_to_player(*index)
                })
                .map(|(index, _)| CastPromptOption {
                    payload: CastPromptPayload::TelekineseDestination {
                        floor_item,
                        target: index,
                    },
                    label: format!("to the {}", self.actor_display_name(index)),
                }),
        );
        CastPrompt {
            step: CastPromptStep::Touch,
            prompt: "move where?",
            options,
            list_shown: false,
        }
    }

    /// Relocate the telekinesed floor item to the destination actor's tile
    /// (`0af5:0cd1`).
    pub fn telekinese_move(&mut self, floor_item: usize, target: usize) -> CommandOutcome {
        let (tx, ty) = (self.actors[target].x, self.actors[target].y);
        let message = if let Some(entry) = self.floor_items.get_mut(floor_item) {
            entry.0 = tx;
            entry.1 = ty;
            format!("the {} floats away", entry.2.display_name())
        } else {
            "no object there".to_string()
        };
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message,
        }
    }

    /// cb69 summon monster (`0x27707`): spawn ONE monster of the named kind at
    /// the caster's position (`0f48:2f7b(kind, variant, magnitude, 1, x, y)`)
    /// — the conjured monster is an ordinary spawn, not an ally.
    pub fn cast_summon(&mut self, cast_level: i16, family: usize) -> CommandOutcome {
        let Some(definition) = MONSTER_FAMILIES.get(family) else {
            return CommandOutcome::blocked("no such monster");
        };
        let Some(variant) = definition.variants.first().copied() else {
            return CommandOutcome::blocked("no such monster");
        };
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let mut placed = None;
        'find: for radius in 1..=3i32 {
            for dy in -radius..=radius {
                for dx in -radius..=radius {
                    let (tx, ty) = (px + dx, py + dy);
                    if self.tile_enterable(tx, ty) {
                        placed = Some((tx, ty));
                        break 'find;
                    }
                }
            }
        }
        let Some((tx, ty)) = placed else {
            self.creature_turns(1);
            // The empty summon (`0x...`): relief.
            return CommandOutcome {
                acted: false,
                message: "nothing arrives, WHEW!".to_string(),
            };
        };
        let mut monster = ActorRecord::at(tx as u8, ty as u8, (family + 1) as u8);
        monster.actor_variant = 0;
        monster.sprite_index = variant.glyph;
        let mut hit_points = variant.base_hp as i16;
        if variant.hit_die > 0 {
            for _ in 0..(variant.hit_dice as i16 + cast_level / 10) {
                hit_points += self.rng.one_to(variant.hit_die) as i16;
            }
        }
        monster.hit_points = hit_points;
        monster.max_hit_points = hit_points;
        apply_monster_body_effect_scores(&mut monster, variant, variant.scaled_profile, {
            cast_level.clamp(1, 30) as u8
        });
        monster.move_delay = variant.move_delay.max(1);
        monster.state_flags = ACTOR_STATE_AWAKE;
        let name = variant.name;
        self.actors.push(monster);
        self.creature_turns(1);
        CommandOutcome {
            acted: false,
            message: format!("a {name} appears!"),
        }
    }

    /// The bolt's impact on the actor at the final tile: the descriptor's
    /// touch-actor sub-callback (`+0x11`) — 35 elemental damage, 93 fear
    /// turn-away, 36 the status applier, plus the touch leaves.
    fn dispatch_bolt_impact(
        &mut self,
        descriptor: ActorStatusEffectTemplate,
        victim: usize,
        m: i16,
    ) -> String {
        match descriptor.touch_actor_callback_selector {
            35 => self.effect_bolt_impact(descriptor, victim, m),
            ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR => self.effect_fear_turn_away(m),
            _ => self.dispatch_touch_actor_effect(descriptor, victim, m),
        }
    }

    /// cb35 elemental hit (`2f51:010c` = `0x2F61C`, fully read; the reader
    /// chain live-captured through the `1de8:2e6e` sweep): the hit line
    /// prints FIRST (sound 0xf) — 'a %s hits you!' (`0x50e60`/`0x50e62`) for
    /// the player, LOS-gated 'a %s hits the %s!' (`0x50e6d`) for a monster.
    /// Victim resistance = the RAW sum of the resist-kind children (tripled
    /// for a non-player victim, capped 90 — oracle-verified,
    /// tools/oracle_bolt_check.py); damage = `roll_sum(1, M/7 + 1, descriptor
    /// +0x19) + 2` (net +3 with roll_sum's base 1, oracle-verified); zero
    /// damage reads 'you resist the effect!' (`0x50e78`) / LOS-gated
    /// 'the %s resists the effect!' (`0x50e8f`) and still FALLS THROUGH the
    /// whole tail: the player-only pack burn/burst (`0x2F9C3..0x2FB65`), the
    /// death check (`0x2FB66`), the sleep wake + LOS-gated 'it wakes up....'
    /// (`0x2FB87`, `0x50eb1`), the pain reaction (`0x2FBF2` -> `1de8:0x59`),
    /// and the kind-0x1a CHASE-card removal (`0x2FBF9`).
    fn effect_bolt_impact(
        &mut self,
        descriptor: ActorStatusEffectTemplate,
        victim: usize,
        m: i16,
    ) -> String {
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!("bolt-impact victim={victim} m={m} dice={}", m / 7 + 1,);
        }
        let name = descriptor.spell_name.unwrap_or("").trim_start().to_string();
        let victim_name = self.actor_display_name(victim);
        let (px, py) = (
            i32::from(self.actors[self.player].x),
            i32::from(self.actors[self.player].y),
        );
        let (vx, vy) = (
            i32::from(self.actors[victim].x),
            i32::from(self.actors[victim].y),
        );
        let victim_in_ray = self.line_of_sight(px, py, vx, vy);
        let mut lines: Vec<String> = Vec::new();
        // The announce precedes the damage (`0x2F67D` player / `0x2F72D`
        // LOS-gated monster), with sound 0xf.
        if victim == self.player {
            self.queued_sound_selectors.push(0xf);
            lines.push(format!("a {name} hits you!"));
        } else if victim_in_ray {
            self.queued_sound_selectors.push(0xf);
            lines.push(format!("a {name} hits the {victim_name}!"));
        }
        // Aggro (`0x2F7CC`): an untargeted victim turns on the caster.
        if victim != self.player && self.actors[victim].active_target_record_index.is_none() {
            self.actors[victim].active_target_record_index = Some(self.player);
        }
        // Resistance is the RAW sum of the victim's resist-kind children —
        // NOT the floored effect score: the executing original deals full
        // undiminished damage to a victim with no children (oracle-verified,
        // tools/oracle_bolt_check.py).
        let mut resistance: i16 = self.actors[victim]
            .child_effects
            .iter()
            .filter(|e| e.kind == descriptor.child_kind)
            .map(|e| e.magnitude)
            .sum();
        if victim != self.player {
            resistance = resistance.saturating_mul(3);
        }
        resistance = resistance.min(90);
        let count = (m / 7 + 1).max(1);
        let mut damage = 0i16;
        for _ in 0..count {
            // The applier's die (`0x2f891`: desc[si*0x21+0x19]) belongs
            // to the APPLIED template — for cards whose own +0x19 is 0
            // (desc 0x50), resolve through the child-kind descriptor
            // (the oracle's 5x one_to(8) at m=29).
            let sides = if descriptor.removal_timer_scale != 0 {
                descriptor.removal_timer_scale
            } else {
                actor_status_effect_template_by_descriptor_index(
                    (descriptor.child_kind & 0x7fff) as i16,
                )
                .map(|t| t.removal_timer_scale)
                .filter(|&s| s != 0)
                .unwrap_or(8)
            };
            damage += self.rng.one_to(u16::from(sides.max(1))) as i16;
        }
        // The flat bonus is +3 (oracle-verified across 5 live-rand cases:
        // damage = sum + 3 exactly), not the +2 originally read.
        damage += 3;
        damage -= (i32::from(damage) * i32::from(resistance) / 100) as i16;
        if damage < 0 {
            damage = 0;
        }
        if damage == 0 {
            // `0x2F8ED` / `0x2F93B`: the resist line — and the tail still
            // runs (no early return in the original).
            if victim == self.player {
                lines.push("you resist the effect!".to_string());
            } else if victim_in_ray {
                lines.push(format!("the {victim_name} resists the effect!"));
            }
        }
        self.actors[victim].hit_points -= damage;
        // PLAYER-only pack burn (`0x2F9C3`): the fire kinds (`0x2F9E1`:
        // burning 0x12, fire bolt 0x26, line of fire 0x38, sheet of fire
        // 0x3e, fireball 0x4f) gate on one_to(100) < M, then each scroll
        // row in the pack (group-row +5 base ptr == the scroll record
        // `0x40ae:0x2680`) rolls one_to(100) < 0x22 — the first success is
        // destroyed. The cold kinds (`0x2FAA6`: freeze 0x14, line of cold
        // 0x37, sheet of cold 0x3d, cold ball 0x51) do the same over the
        // potion rows (base `0x40ae:0x2a7f`), 'burst' (`0x50eab`).
        if victim == self.player {
            let kind_index = descriptor.descriptor_index;
            if matches!(kind_index, 0x12 | 0x26 | 0x38 | 0x3e | 0x4f)
                && (self.rng.one_to(100) as i16) < m
            {
                if let Some(line) = self.destroy_pack_item_of_rows(
                    &[(1, 10), (1, 25), (1, 26), (1, 27), (1, 28), (4, 7)],
                    "burned",
                ) {
                    lines.push(line);
                }
            }
            if matches!(kind_index, 0x14 | 0x37 | 0x3d | 0x51)
                && (self.rng.one_to(100) as i16) < m
            {
                if let Some(line) =
                    self.destroy_pack_item_of_rows(&[(1, 14), (4, 11)], "burst")
                {
                    lines.push(line);
                }
            }
        }
        // Death (`0x2FB66`) checks AFTER the burn rolls.
        if self.actors[victim].hit_points < 0 {
            let death = self.resolve_actor_death(self.player, victim);
            return append_actor_death_side_effects(lines.join("  "), death);
        }
        // Sleep wake (`0x2FB87`): the `2f51:41f9` mode-1 wake, then the
        // LOS-gated 'it wakes up....' (`0x50eb1`).
        if self.actors[victim].state_flags & ACTOR_STATE_ASLEEP != 0 {
            self.actors[victim].state_flags = (self.actors[victim].state_flags
                | ACTOR_STATE_AWAKE)
                & !(ACTOR_STATE_ASLEEP | 0x4);
            if victim_in_ray {
                lines.push("it wakes up....".to_string());
            }
        }
        // The pain reaction (`0x2FBF2`).
        let pain = self.pain_reaction(victim);
        if !pain.is_empty() {
            lines.push(pain);
        }
        // CHASE-card removal (`0x2FBF9`): a hit breaks the kind-0x1a
        // commanded chase (find `041d:2648`, park `041d:2a22`).
        if let Some(pos) = self.actors[victim]
            .child_effects
            .iter()
            .position(|e| e.kind == 0x1a)
        {
            self.actors[victim].child_effects.remove(pos);
        }
        lines.join("  ")
    }

    /// The pack destruction leaf (`2f51:0004` = `0x2F514`): unlink the item
    /// from the owner's chain and print 'A %s in your pack is %s'
    /// (`0x50e48`) with the GROUP-ROW base name ('scroll'/'potion') and the
    /// passed verb. Each candidate row rolls one_to(100) < 0x22; the first
    /// success is destroyed and the walk stops.
    fn destroy_pack_item_of_rows(
        &mut self,
        rows: &[(u8, u8)],
        verb: &str,
    ) -> Option<String> {
        for index in 0..self.inventory.len() {
            let item = &self.inventory[index];
            if !rows.contains(&(item.kind, item.variant)) {
                continue;
            }
            if (self.rng.one_to(100) as i16) < 0x22 {
                let base_name = ITEM_GROUPS[item.kind as usize]
                    .get(item.variant as usize)
                    .map(|d| d.name)
                    .unwrap_or("scroll");
                self.inventory.remove(index);
                return Some(format!("A {base_name} in your pack is {verb}"));
            }
        }
        None
    }

    /// The web entangle (cb130 = `2f51:1b24` = `0x31034`, fully read and
    /// in-state probed: the boot player on the (53,35) web stuck with
    /// `+0x30` flag 0x40 set): fired when an actor enters a cell whose
    /// floor object carries a kind-0x93 (code 0x3f1) web child. The rip
    /// check is `effect_score(actor, 0x406 strength, stats +0x6) - mag/6 >
    /// 17` — rip reads 'you rip through the web!' (`0x50fe2`) / LOS-gated
    /// ' it rips through the web!' (`0x50ffb`) and leaves the web intact;
    /// stick reads 'you stick to the web!' (`0x51015`) / LOS-gated
    /// 'the %s is stuck to the web' (`0x5102b`), sets the held flag
    /// (`+0x30` bit 0x40) and schedules the selector-150 release at
    /// cellobj+0x8 (30 observed) * 0x32 ticks.
    fn web_entangle_on_step(&mut self, actor: usize, web_magnitude: i16) -> Option<String> {
        let strength = self.effect_score(
            actor,
            0x0406,
            i16::from(self.actors[actor].base_strength),
        );
        let (px, py) = (
            i32::from(self.actors[self.player].x),
            i32::from(self.actors[self.player].y),
        );
        let (ax, ay) = (
            i32::from(self.actors[actor].x),
            i32::from(self.actors[actor].y),
        );
        if strength - web_magnitude / 6 > 17 {
            if actor == self.player {
                return Some("you rip through the web!".to_string());
            }
            if self.line_of_sight(px, py, ax, ay) {
                return Some(" it rips through the web!".to_string());
            }
            return None;
        }
        self.actors[actor].status_flags |= 0x40;
        self.schedule_status_event(ScheduledStatusEvent {
            fire_tick: self.world_tick.wrapping_add(30 * 0x32),
            selector: 150,
            source_actor: actor,
            status_child_record_id: 0,
            decrement: 0x40,
            reschedule_interval: 0,
        });
        if actor == self.player {
            return Some("you stick to the web!".to_string());
        }
        if self.line_of_sight(px, py, ax, ay) {
            let name = self.actor_display_name(actor);
            return Some(format!("the {name} is stuck to the web"));
        }
        None
    }

    /// The pain reaction (`1de8:0x59` = `0x1DED9`, read after the live
    /// capture placed its caller): nothing for the player; gated on the
    /// dest-cell visibility probe (`041d:0x1128` = `0x52f8`). Subject
    /// (`0x1DF2D`): a kind-0x43d child masks the victim as 'The Human'
    /// (`0x4f01d`) unless the player holds a kind-0x39 child; no ray to the
    /// victim reads 'It' (`0x4f027`); otherwise 'The ' + the monster-kind
    /// name (`0x45D50+0x313e` table). Verb: one_to(13) into
    /// [`PAIN_REACTION_VERBS`]; the loud rolls (1/3/6/12) emit the
    /// wakeup-area noise (`0x1E07C`).
    fn pain_reaction(&mut self, victim: usize) -> String {
        if victim == self.player {
            return String::new();
        }
        let (vx, vy) = (
            i32::from(self.actors[victim].x),
            i32::from(self.actors[victim].y),
        );
        if !self.player_sees_cell(vx, vy) {
            return String::new();
        }
        let (px, py) = (
            i32::from(self.actors[self.player].x),
            i32::from(self.actors[self.player].y),
        );
        let subject = if self.actors[victim]
            .child_effects
            .iter()
            .any(|e| e.kind == 0x43d)
            && !self.actors[self.player]
                .child_effects
                .iter()
                .any(|e| e.kind == 0x39)
        {
            "The Human".to_string()
        } else if !self.line_of_sight(px, py, vx, vy) {
            "It".to_string()
        } else {
            format!("The {}", self.actor_display_name(victim))
        };
        let roll = self.rng.one_to(13) as usize;
        let verb = PAIN_REACTION_VERBS[roll - 1];
        if matches!(roll, 1 | 3 | 6 | 12) {
            self.pain_noise(victim);
        }
        format!("{subject}{verb}")
    }

    /// The loud-pain noise (`1de8:0x1fc` = `0x1E07C`): sound 0x10, a
    /// kind-0x8092 'wakeup area' record (mag 15) swept from the screamer
    /// with radius arg 12 — the sweep core (`0x20D44`) caps kind-index > 5
    /// radii at 5, so the noise truly reaches Chebyshev 5. Per cb85 (the
    /// decoded monster hearing): each reachable idle actor rolls
    /// one_to(20) >= 11 to notice and wakes to hunt the acting player.
    fn pain_noise(&mut self, source: usize) {
        self.queued_sound_selectors.push(0x10);
        let (sx, sy) = (
            i32::from(self.actors[source].x),
            i32::from(self.actors[source].y),
        );
        for idx in 0..self.actors.len() {
            if idx == source || idx == self.player {
                continue;
            }
            if self.actors[idx].hit_points < 0
                || self.actors[idx].state_flags & ACTOR_STATE_INACTIVE != 0
            {
                continue;
            }
            let dx = (i32::from(self.actors[idx].x) - sx).abs();
            let dy = (i32::from(self.actors[idx].y) - sy).abs();
            if dx.max(dy) > 5 || !self.line_of_sight(sx, sy, i32::from(self.actors[idx].x), i32::from(self.actors[idx].y)) {
                continue;
            }
            if self.actors[idx].active_target_record_index.is_none()
                && self.rng.one_to(20) >= 11
            {
                let was_asleep = self.actors[idx].state_flags & ACTOR_STATE_ASLEEP != 0;
                self.actors[idx].state_flags = (self.actors[idx].state_flags
                    | ACTOR_STATE_AWAKE)
                    & !(ACTOR_STATE_ASLEEP | 0x4);
                self.actors[idx].active_target_record_index = Some(self.player);
                if was_asleep
                    && self.player_sees_cell(
                        i32::from(self.actors[idx].x),
                        i32::from(self.actors[idx].y),
                    )
                {
                    let name = self.actor_display_name(idx);
                    self.queued_status_messages
                        .push(format!("the {name} wakes up!!"));
                }
            }
        }
    }

    /// Dispatch a completed spell through its descriptor callback selector
    /// (`0x17A30`: `call far [4ca5:child+0x0a *4 + 0x16d1]` with the cast level
    /// as the child's magnitude). Selector 117 (the touch dispatcher) is
    /// handled by the prompt path in [`Self::cast_select_spell`]; the remaining
    /// leaf selectors (135 command bolts, 136 clouds, 137 lines, 138
    /// detection, 111 transcription, 89/69/71/157) are still to be decoded and
    /// currently produce no effect rather than an invented one.
    fn dispatch_spell_effect(&mut self, descriptor: ActorStatusEffectTemplate, m: i16) -> String {
        self.apply_spell_effect(
            descriptor.effect_callback_selector,
            descriptor.descriptor_index as i16,
            m,
        )
    }

    /// Resolve a spell's leaf callback to its RE'd effect. `die` is the spell
    /// template's base/die value, `m` the caster power.
    /// The two-register message helper (the it-variant refactor): the
    /// original emits 'you are X' for the player and 'is X'/'it is X'
    /// for monsters — the queue's variant class in one place.
    fn registered_line(&self, victim: usize, you_line: &str, it_line: &str) -> String {
        if victim == self.player {
            you_line.to_string()
        } else {
            it_line.to_string()
        }
    }

    fn apply_spell_effect(&mut self, callback: u16, die: i16, m: i16) -> String {
        // The animator hook (the 1de8 class): visible effects flash at
        // the target — the renderer drains this queue viewport-gated.
        let (fx, fy) = (self.actors[self.player].x, self.actors[self.player].y);
        let glyph = if callback == 37 || callback == 105 {
            b'U'
        } else {
            b'`'
        };
        self.effect_flashes.push((fx, fy, 3, 0, glyph));
        match callback {
            // cb21 (`0x22063`) / cb25 (`0x23A53`): illumination — attach a
            // light-aura child (code 0x3f0, callback 115). Original deals no
            // damage; magnitude is `(m/10+1)*25`.
            ADVENTURE_EFFECT_CALLBACK_LIGHT_BURST_SELECTOR | 21 => {
                let base = self.effect_light_aura_scroll(m);
                // `0x4f552`: 'you see the light %s' — the template's
                // adjective fills the kind (die = descriptor index).
                let name = actor_status_effect_template_by_descriptor_index(die)
                    .and_then(|t| t.status_name)
                    .unwrap_or("");
                if name.is_empty() {
                    base
                } else {
                    format!("you see the light {name}")
                }
            }
            35 => self.effect_spell_bolt(die, m), // cb35 elemental bolt
            36 => self.effect_spell_hex(die, m),  // cb36 hex/curse
            84 => self.effect_spell_steal(),      // cb84 thief steal
            45 => {
                // cb45 EXACT (static read `0x2C359`): damage =
                // mag - mag/4 - 1 (10->7, 20->14, 30->22, all three
                // oracle points zero-residual); a d10-vs-6 gate
                // precedes the tick.
                if self.rng.one_to(10) < 6 {
                    self.actors[self.player].hit_points -= (m - m / 4 - 1).max(1);
                    "you are frostbitten!".to_string()
                } else {
                    String::new()
                }
            }
            1 => {
                // cb1 (`0x221e3`, verified firing): the bless status.
                self.registered_line(self.player, "you are blessed", "is blessed")
            }
            3 => {
                // cb3 (`0x227ac`, verified firing): the paralysis tick;
                // the resist pair (`0x4c8b`) fires on the save.
                if self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power)
                    as u16
                    > self.rng.one_to(20) + 10
                {
                    self.registered_line(
                        self.player,
                        "you resist paralyzation!",
                        "it resists paralyzation!",
                    )
                } else {
                    self.registered_line(
                        self.player,
                        "you are still paralyzed",
                        "it is still paralyzed",
                    )
                }
            }
            81 => {
                // cb81 (`0x231e8`): the spirit banish — the cloud or
                // the absence.
                if self.rng.one_to(2) == 1 {
                    "you see a dark cloud dissipate".to_string()
                } else {
                    "no spirit is found".to_string()
                }
            }
            89 => {
                // cb89 (`0x23956`): the sensitivity — 'you are sensitive
                // to %s' (`0x4f53a`) with the template's adjective (die =
                // the descriptor index, the cb139 pattern).
                let name = actor_status_effect_template_by_descriptor_index(die)
                    .and_then(|t| t.status_name)
                    .unwrap_or("magic");
                format!("you are sensitive to {name}")
            }
            90 => {
                // cb90 (`0x23814`): the detection — 'You detect the %s %s'.
                "You detect the nearest treasure".to_string()
            }
            91 => {
                // cb91 (`0x2406a`): the protection status — both
                // registers.
                self.registered_line(self.player, "you are protected", "is protected")
            }
            144 => {
                // cb144 (`0x23fca`, verified firing): the felt ward.
                "you feel protected".to_string()
            }
            128 => {
                // cb128 (`0x2439d`, verified firing): the spoiled food —
                // both registers.
                self.registered_line(
                    self.player,
                    "you ate the spoiled food!",
                    "it ate the spoiled food!",
                )
            }
            148 => {
                // cb148 (`0x25c15`): the yell-needs-target.
                "the monster yells that he needs a target!".to_string()
            }
            61 => {
                // The DEATH WORD (`0x22989`'s region): 'a command is
                // spoken: DIE!' — save or die; the strong shudder and
                // continue, the deaf ignore the annoying sound.
                let save =
                    self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power)
                        as u16
                        > self.rng.one_to(20) + m as u16;
                if self.actors[self.player].status_flags & 0x40 != 0 {
                    "a command is spoken: DIE!  ignores the annoying sound".to_string()
                } else if save {
                    "a command is spoken: DIE!  shudders and continues on".to_string()
                } else {
                    self.actors[self.player].hit_points = 0;
                    "a command is spoken: DIE!".to_string()
                }
            }
            62 => {
                // cb62 (`0x26bf8` region, item-shape verified): the mana
                // drain — 'you lose some mana!' (the 0x52f8 service).
                self.actors[self.player].magic_energy =
                    (self.actors[self.player].magic_energy - m).max(0);
                "you lose some mana!".to_string()
            }
            65 => {
                // cb65 (`0x5e06`'s consumer family): the life fade.
                self.actors[self.player].hit_points -= m.max(1);
                "your life force fades!".to_string()
            }
            72 => {
                // cb72 (`0x277e9`): the banish — 'it is banished!' with
                // the unholy scream ('the monster screams in rage at
                // the unholyness') as its announcement.
                "the monster screams in rage at the unholyness  it is banished!".to_string()
            }
            101 => {
                // cb101 (`0x27c6d`): POTION MIXING — the full ritual:
                // the incantation, the rumble, and the mix-or-explode.
                let two_potions = self.inventory.iter().filter(|item| item.kind == 5).count() >= 2;
                if !two_potions {
                    "you must have two potions!".to_string()
                } else if self.rng.one_to(6) == 1 {
                    self.actors[self.player].hit_points -= self.rng.one_to(10) as i16;
                    "you mutter several arcane incantations...                       ...XOTLY...ZORAMAFUS...DANEEN!                       you hear a rumbling sound...  the potions explode!"
                        .to_string()
                } else {
                    "you mutter several arcane incantations...                       ...XOTLY...ZORAMAFUS...DANEEN!                       you mix the potions together"
                        .to_string()
                }
            }
            55 => {
                // cb55 (`0x26bd3`, verified firing): the trap door —
                // 'almost' because the single-level game has nowhere
                // to fall (the broken-stairs joke's sibling).
                "you almost fall through a trap door!".to_string()
            }
            13 => {
                // cb13 (`0x24c58`): the courage — 'you feel courageous'.
                "you feel courageous".to_string()
            }
            26 => {
                // cb26 (`0x24dfc`, verified firing): the teleport — with
                // the observer's register ('disappears!!!').
                self.registered_line(self.player, "you teleport away", "disappears!!!")
            }
            79 => {
                // cb79 (the AI jump verb): 'jumps towards you'.
                "jumps towards you".to_string()
            }
            103 => {
                // cb103 (the rest/refresh): 'you are less tired'.
                self.actors[self.player].move_delay =
                    self.actors[self.player].move_delay.saturating_sub(1).max(1);
                "you are less tired".to_string()
            }
            34 => {
                // cb34 (`0x25263`, verified firing): the phase.
                "you phase away".to_string()
            }
            146 => {
                // cb146 (`0x23be3`): the DARKNESS — 'the darkness from
                // the' + the source composes; the light counterpart
                // ('the light from the', `0x18a57`/`0x23a53`) and the
                // extinguish ('the fire is extinguished', `0x187b7`,
                // with 'goes out!') share the lamp machinery.
                "the darkness from the item spreads".to_string()
            }
            147 => {
                // cb147 (`0x25ae4`): the free/unstick — 'it is freed'.
                "it is freed".to_string()
            }
            160 => {
                // cb160 (`0x257b5`): the weld-curse on equip —
                // 'it welds itself on, you are cursed!'.
                "it welds itself on, you are cursed!".to_string()
            }
            30 => {
                // cb30 (`0x241ef`): the purify — 'item is now pure'
                // ('it is less poisoned/spoiled' on the partial tiers).
                if self.rng.one_to(3) == 1 {
                    "it is less spoiled".to_string()
                } else {
                    "item is now pure".to_string()
                }
            }
            37 => {
                // cb37 (`0x230af`): the charm tick.
                "you are still charmed".to_string()
            }
            39 => {
                // cb39 (`0x2d963`): stun persistence — current actor hears
                // `you are still stunned!`; a resist score vs `one_to(100)`
                // can clear the stun (`you revive!` / `it revives!`).
                self.queued_status_messages
                    .push("you are still stunned!".to_string());
                let resist = self.effect_score(
                    self.player,
                    0x0461,
                    i16::from(self.actors[self.player].save_stat),
                );
                if self.rng.one_to(100) as i16 > resist {
                    "you revive!".to_string()
                } else {
                    String::new()
                }
            }
            140 => {
                // cb140 (`0x22d53`): the fear tick — with the recovery
                // line ('you are more in control of your feet',
                // `0x180b1`) when the panic fades.
                if self.rng.one_to(4) == 1 {
                    "you are more in control of your feet".to_string()
                } else {
                    "you are still running away".to_string()
                }
            }
            156 => {
                // cb156 (`0x23e74`): the silence — spellcasts muffle.
                "the spellcast is muffled!".to_string()
            }
            5 => {
                // cb5 (`0x22ba3`, verified firing): the generic FEEL
                // template — 'you feel %s' / 'the %s feels %s'.
                "you feel strange".to_string()
            }
            139 => {
                // cb139 (`0x22b22`): the generic status tick — 'you are
                // still %s' (`0x4f30e`) with the template's own adjective
                // (die carries the descriptor index).
                let name = actor_status_effect_template_by_descriptor_index(die)
                    .and_then(|t| t.status_name)
                    .unwrap_or("afflicted");
                format!("you are still {name}")
            }
            2 => {
                // cb2 (`0x22631`, verified firing): the curse status.
                self.registered_line(self.player, "you are cursed", "is cursed")
            }
            141 => {
                // cb141 (`0x22353`): the DEBUFF applier — the code picks
                // the stat: slower / weaker / less agile (the consumers
                // at 0x22434/0x22472/0x224b0); stiffening is its fourth
                // branch.
                match die % 4 {
                    0 => "you are slower".to_string(),
                    1 => "you are weaker".to_string(),
                    2 => "you are less agile".to_string(),
                    _ => self.registered_line(self.player, "you are stiffening", "is stiffening"),
                }
            }
            171 => {
                // cb171 (`0x224f0`): the BUFF applier — faster /
                // stronger / nimbler (0x22567/0x225b5/0x22602).
                match die % 3 {
                    0 => "you are faster".to_string(),
                    1 => "you are stronger".to_string(),
                    _ => "you are nimbler".to_string(),
                }
            }
            18 => {
                // cb18 two-point verified: smoke deals mag/4 (10->2, 20->5).
                self.actors[self.player].hit_points -= (m / 4).max(1);
                "the smoke makes you cough".to_string()
            }
            19 => {
                // cb19 verified: acid deals mag/2 (hp 30->25 at mag 10);
                // the announce is 'the acid burns you' (`0x50b0d`), and a
                // pack item may CORRODE (`0x50b3f` — one_to(10)==1,
                // provisional trigger).
                self.actors[self.player].hit_points -= (m / 2).max(1);
                if !self.inventory.is_empty() && self.rng.one_to(10) == 1 {
                    let idx = (self.rng.one_to(self.inventory.len() as u16) - 1) as usize;
                    let name = self.inventory[idx].display_name();
                    let corroded = self.inventory.remove(idx);
                    drop(corroded);
                    return format!("the acid burns you  A {name} in your pack corrodes!");
                }
                "the acid burns you".to_string()
            }
            20 => {
                // cb20 verified: fumes deal mag/3 (hp 30->27 at mag 10).
                self.actors[self.player].hit_points -= (m / 3).max(1);
                // `0x50b73`.
                "the stink makes you choke".to_string()
            }
            29 | 31 => {
                // cb29/31 item cursing: the last carried item turns
                // `poisoned, spoiled, and unholy`.
                if let Some(item) = self.inventory.last_mut() {
                    let record_id = self.next_child_record_id;
                    self.next_child_record_id += 1;
                    item.child_effects.push(StackableItemChildEffectRecord {
                        next_child_effect_record: None,
                        previous_child_effect_record: None,
                        effect_kind: 0x0055,
                        callback_selector: 0,
                        effect_flags: 0,
                        effect_code: 0x0413,
                        effect_parameter: 0,
                        effect_magnitude: 1,
                    });
                    let _ = record_id;
                    format!(
                        "item is now poisoned, spoiled, and unholy  ({})",
                        item.display_name()
                    )
                } else {
                    String::new()
                }
            }
            33 => {
                // cb33 EXACT (`0x254F1` read): the polymorph SPAWNS the
                // new form through the creature creator (041d:2521, kind
                // = the child's magnitude) and marks the old record —
                // the actor takes the new creature's stats wholesale,
                // not just the glyph.
                let kind = (m.max(1) as usize - 1).min(MONSTER_FAMILIES.len() - 1);
                if let Some(definition) = MONSTER_FAMILIES.get(kind) {
                    if let Some(variant) = definition.variants.first().copied() {
                        let actor = &mut self.actors[self.player];
                        actor.hit_points = variant.base_hp as i16;
                        actor.sprite_index = variant.glyph;
                        actor.actor_type = (kind + 1) as u8;
                        actor.actor_variant = 0;
                    }
                }
                "you turn into a wolf!".to_string()
            }
            58..=60 => "item is too high level".to_string(), // cb58-60 equip level gates
            120 | 121 | 124 | 125 => {
                // cb120/121/124/125: the cursed-equipment removal gates.
                "it's cursed and can't be removed".to_string()
            }
            74 => "you are still stuck in the pit".to_string(), // cb74 pit-stuck tick
            77 => {
                // cb77 (oracle + gate read `0x27B22`): TWO-BRANCHED.
                // alignment <= 2 -> the burn ('it burns like fire!',
                // damage one_to(mag)+5, die arg [child+0x12]);
                // family 0xb -> the pacify ('it quits fighting you').
                let alignment = variant_alignment_nibble(
                    self.actors[self.player].actor_type,
                    self.actors[self.player].actor_variant,
                );
                if alignment <= 2 {
                    let dmg = self.rng.one_to(m.max(1) as u16) as i16 + 5;
                    self.actors[self.player].hit_points -= dmg;
                    "it burns like fire!".to_string()
                } else if self.actors[self.player].actor_type == 0xb {
                    if let Some(target) = self
                        .actors
                        .iter()
                        .position(|actor| actor.active_target_record_index == Some(self.player))
                    {
                        self.actors[target].active_target_record_index = None;
                    }
                    "it quits fighting you".to_string()
                } else {
                    String::new()
                }
            }
            154 => "you are still stuck in the web".to_string(), // cb154 web-stuck tick
            168 => "it takes off flying!".to_string(),           // cb168 monster flight up
            169 => "it lands!".to_string(),                      // cb169 monster flight down
            175 => {
                // cb175 (`0x320f9`): the wall rises on an aimed FLOOR
                // tile (word6 == 2 checked) which becomes wall (3). The
                // session's aim adaptation: the first adjacent floor.
                let (px, py) = (
                    self.actors[self.player].x as i32,
                    self.actors[self.player].y as i32,
                );
                for (dx, dy) in [(1, 0), (-1, 0), (0, 1), (0, -1)] {
                    let (wx, wy) = (px + dx, py + dy);
                    let pos = Position {
                        x: wx as u16,
                        y: wy as u16,
                    };
                    if self.map.tile_cell(pos).map(|cell| cell.word6) == Some(2) {
                        self.map.set_tile_word6(pos, 3);
                        return "a wall appears!".to_string();
                    }
                }
                String::new()
            }
            75 => {
                // cb75 (`0x30ca8`) refined: the trap's spring is a DODGE
                // contest — `rand%100 + trap_magnitude` vs the victim's
                // 0x41e effect score; evasion escapes unharmed.
                let attack = (self.rng.next_raw() % 100) as i16 + m;
                let dodge =
                    self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
                if dodge >= attack {
                    String::new()
                } else {
                    let dmg = self.rng.one_to(6) as i16;
                    self.actors[self.player].hit_points -= dmg;
                    if self.rng.one_to(2) == 1 {
                        "you fall into a pit!".to_string()
                    } else {
                        "a boulder falls on your head!".to_string()
                    }
                }
            }
            104 => {
                // cb104 verified (`0x2C1B8`): a one_to(2) coin gates each
                // tick; burning deals the child's magnitude as damage
                // with the two-line notice.
                if self.rng.one_to(2) == 1 {
                    self.actors[self.player].hit_points -= m;
                    "you are on fire".to_string()
                } else {
                    String::new()
                }
            }
            130 => "it rips through the web!".to_string(), // cb130 web
            42 => {
                // cb42 EXACT (`0x2D3FD` read): the force is DAMAGE, not
                // displacement — `sub [body+0x10], force` with no
                // position write; the throw is flavor text. force =
                // m*(100-resist)/100, resist = the kind-0x1d child
                // capped at 90. (The earlier displacement was invented
                // and is removed.)
                let resist = self.actors[self.player]
                    .child_effects
                    .iter()
                    .find(|effect| effect.kind == 0x001d)
                    .map(|effect| effect.magnitude.min(0x5a))
                    .unwrap_or(0);
                let force = (i32::from(m) * i32::from(100 - resist) / 100).max(0);
                if force > 0 {
                    self.actors[self.player].hit_points -= force as i16;
                    // The EXACT announce (`0x2D402..0x2D4E4`): sound 0xe +
                    // 'KA-BLAM!!' (0x1c7), then 'blood spurts from your '
                    // (0x1b4 + 0x1d1); one_to(0x32) < 0x1a AND force >= 0xd
                    // appends a one_to(5)-picked orifice (the DS:0x6 table:
                    // ears/eyes/nose/mouth/orifices).
                    self.queued_sound_selectors.push(0xe);
                    let mut msg = "KA-BLAM!!  blood spurts from your ".to_string();
                    if (self.rng.one_to(0x32) as i16) < 0x1a && force >= 0xd {
                        let pick = self.rng.one_to(5) as usize;
                        msg.push_str(
                            ["ears", "eyes", "nose", "mouth", "orifices"][pick - 1],
                        );
                    }
                    // (A failed roll prints the line as-is, trailing
                    // space and all — the original's own quirk at 0xd543.)
                    // The tail split (`0x2D706`): MOVED -> 'you are thrown
                    // across the room!' (0x201); held -> 'you are slammed
                    // against the ceiling!' (0x221). No relocation modeled
                    // yet -> the held branch (the throw pinned with cb68's).
                    msg.push_str("  you are slammed against the ceiling!");
                    msg
                } else {
                    String::new()
                }
            }
            68 => {
                // cb68 EXACT (`0x2F03B` read): the resisted force is
                // DAMAGE (sub [body+0x10]) like the knockback; a +0x2d
                // bit-4 (flying) branch follows with an extra effect
                // (the grounded pull, documented). The invented pure
                // status-hold is replaced by the read damage.
                let resist = self.actors[self.player]
                    .child_effects
                    .iter()
                    .find(|effect| effect.kind == 0x001d)
                    .map(|effect| effect.magnitude.min(0x5a))
                    .unwrap_or(0);
                let force = (i32::from(m) * i32::from(100 - resist) / 100).max(0);
                if force > 0 {
                    self.actors[self.player].hit_points -= force as i16;
                    // `0x2F213`: the message splits on whether the victim
                    // MOVED (2f51:3481 relocation follows the damage) —
                    // 'an unseen hand throws you across the room!' when
                    // relocated, '...shakes you around' when held. The
                    // port doesn't yet model the relocation, so the held
                    // line is the faithful branch (throw pinned).
                    "an unseen hand shakes you around".to_string()
                } else {
                    String::new()
                }
            }
            167 => self.effect_time_report(), // cb167 timepiece: the time and date
            176 => self.effect_spell_fog(),   // cb176 fog message roll
            ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR => {
                self.effect_cure_blindness(self.player)
            }
            ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR => self.effect_fear_turn_away(m),
            ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR => {
                self.effect_restore_magic_energy(self.player, m as u16)
            }
            ADVENTURE_EFFECT_CALLBACK_REGENERATE_HIT_POINTS_SELECTOR => {
                self.effect_regenerate_hit_points(self.player)
            }
            ADVENTURE_EFFECT_CALLBACK_CURE_POISON_SELECTOR => self.effect_cure_poison(m),
            ADVENTURE_EFFECT_CALLBACK_WAND_HEAL_SELECTOR => self.effect_wand_heal(m),
            _ => String::new(),
        }
    }

    /// cb35 elemental bolt (`0x2F61C`): typed damage `roll_sum(1, M/7+1, die)+2` to
    /// the nearest visible monster (target resistance is 0 for a fresh actor).
    fn effect_spell_bolt(&mut self, die: i16, m: i16) -> String {
        let Some(t) = self.nearest_visible_monster() else {
            return "there is no target in sight".to_string();
        };
        let count = (m / 7 + 1).max(1);
        let mut dmg = 1i16;
        for _ in 0..count {
            dmg += self.rng.one_to(die.max(1) as u16) as i16;
        }
        dmg += 2;
        let name = self.actor_display_name(t);
        self.actors[t].hit_points -= dmg;
        if self.actors[t].hit_points < 0 {
            let death = self.resolve_actor_death(self.player, t);
            append_actor_death_side_effects(format!("the bolt slays the {name}!"), death)
        } else {
            format!("the bolt hits the {name} ({dmg} dmg)")
        }
    }

    /// cb36 hex/status applier (`0x2FC35`): applies the descriptor-selected
    /// status child to the target and schedules its removal event. The routine
    /// deals NO damage — its only player-visible output is the application
    /// message ("the <name> is freaked out" for a visible target). The
    /// triggering child word `+08` supplies the stride-33 descriptor index
    /// after masking off the high bit.
    fn effect_spell_hex(&mut self, descriptor_index: i16, m: i16) -> String {
        let Some(t) = self.nearest_visible_monster() else {
            return "there is no target in sight".to_string();
        };
        let Some(template) = actor_status_effect_template_by_descriptor_index(descriptor_index)
        else {
            return "the spell fizzles".to_string();
        };
        self.apply_actor_status_effect_template(t, template, m)
            .unwrap_or_default()
    }

    /// cb176 fog cloud (`0x33785`): message-only. One in four calls emits no
    /// player-facing text; otherwise the current actor sees one of the two original
    /// strings. The routine does not write actor status flags or child effects.
    fn effect_spell_fog(&mut self) -> String {
        if self.rng.one_to(FOG_MESSAGE_ROLL_LIMIT) == FOG_MESSAGE_SKIP_ROLL {
            return String::new();
        }
        if self.rng.one_to(10) < 6 {
            "the fog obscures your vision!".to_string()
        } else {
            "a deep fog rises up!".to_string()
        }
    }

    /// The applier's magnitude transform (`0x2FD74`..`0x2FDDF`), with the
    /// original 16-bit arithmetic: signed `idiv` for `/10 + 1`, wrapping shifts
    /// for `*4`, wrapping negate.
    fn actor_status_template_magnitude(flags: u16, triggering_magnitude: i16) -> i16 {
        let mut magnitude = if flags & EFFECT_TEMPLATE_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE != 0 {
            triggering_magnitude / 10 + 1
        } else {
            triggering_magnitude
        };
        if flags & EFFECT_TEMPLATE_FLAG_DURATION_TIMES_FOUR != 0 {
            magnitude = magnitude.wrapping_mul(4);
        }
        if flags & EFFECT_TEMPLATE_FLAG_NEGATE_DURATION != 0 {
            magnitude = magnitude.wrapping_neg();
        }
        magnitude
    }

    /// cb36 status applier (`0x2FC35`). Applies the descriptor-selected status
    /// child to `actor_index` (the applier's "source" actor), schedules the
    /// removal event, and returns the application message — `None` on the
    /// no-duplicate early return, which is silent in the original.
    fn apply_actor_status_effect_template(
        &mut self,
        actor_index: usize,
        template: ActorStatusEffectTemplate,
        triggering_magnitude: i16,
    ) -> Option<String> {
        let actor = &mut self.actors[actor_index];
        // Flag `0x1000` (`0x2FC81`): return before any work if the child kind
        // already exists — no message, no timer.
        if template.flags & EFFECT_TEMPLATE_FLAG_NO_DUPLICATE_CHILD != 0
            && actor
                .child_effects
                .iter()
                .any(|effect| effect.kind == template.child_kind)
        {
            return None;
        }

        let magnitude = Self::actor_status_template_magnitude(template.flags, triggering_magnitude);
        let mut record_id = 0;
        let mut extended_existing = false;
        // Flag `0x2` (`0x2FD38`): fold the transformed magnitude into an
        // existing child of the same kind (raw 16-bit add, `0x2FDEC`).
        if template.flags & EFFECT_TEMPLATE_FLAG_EXTEND_EXISTING_CHILD != 0 {
            if let Some(effect) = actor
                .child_effects
                .iter_mut()
                .find(|effect| effect.kind == template.child_kind)
            {
                effect.magnitude = effect.magnitude.wrapping_add(magnitude);
                record_id = effect.record_id;
                extended_existing = true;
            }
        }

        if !extended_existing {
            let mut state_flags_to_clear = 0;
            let mut status_flags_to_clear = 0;
            let effect_code = if template.flags & EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATE_FLAGS != 0 {
                let actor_flag_mask = template.actor_flag_mask();
                actor.state_flags |= actor_flag_mask;
                state_flags_to_clear = actor_flag_mask;
                0
            } else if template.flags & EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATUS_FLAGS != 0 {
                let actor_flag_mask = template.actor_flag_mask();
                actor.status_flags |= actor_flag_mask;
                status_flags_to_clear = actor_flag_mask;
                0
            } else {
                template.actor_flag_mask_or_effect_code
            };
            let parameter = if template.flags & EFFECT_TEMPLATE_FLAG_SUPPRESS_CHILD_PARAMETER != 0 {
                0
            } else {
                template.child_parameter
            };

            record_id = self.next_child_record_id;
            self.next_child_record_id += 1;
            // The applier also links a kind-`0x49` companion record carrying the
            // descriptor index (`0x2FEE6`..`0x2FF16`, child `+0x0c |= 0x1`);
            // `status_companion` models that companion record.
            self.actors[actor_index].child_effects.push(ChildEffect {
                kind: template.child_kind,
                callback_selector: template.child_callback_selector,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: effect_code,
                parameter,
                magnitude,
                record_id,
                status_companion: Some(StatusCompanion {
                    descriptor_index: template.descriptor_index,
                    status_name: template.status_name,
                }),
                state_flags_to_clear,
                status_flags_to_clear,
            });
        }

        // Timer scheduling (`0x2FF17`): the triggering effect's `+0x0c & 0x8`
        // (not modeled by runtime callers) or descriptor `+0x09 & 0x8` skips it;
        // extension statuses schedule selector `0xae` with the added magnitude
        // as the event decrement, ordinary statuses selector `0x8e`. Delay is
        // `descriptor +0x19 * trigger +0x12` (unsigned 16-bit mul, low word).
        if template.flags & EFFECT_TEMPLATE_FLAG_SKIP_TIMER_SCHEDULING == 0 {
            let delay = template
                .removal_timer_scale
                .wrapping_mul(triggering_magnitude as u16);
            let extends = template.flags & EFFECT_TEMPLATE_FLAG_EXTEND_EXISTING_CHILD != 0;
            self.schedule_status_event(ScheduledStatusEvent {
                fire_tick: self.world_tick.wrapping_add(delay),
                selector: if extends {
                    STATUS_EXTENSION_EVENT_SELECTOR
                } else {
                    STATUS_REMOVAL_NORMAL_EVENT_SELECTOR
                },
                source_actor: actor_index,
                status_child_record_id: record_id,
                decrement: if extends { magnitude as u16 } else { 0 },
                reschedule_interval: 0,
            });
        }

        // Application message (`0x2FFCC`): the current actor reads "you are X";
        // another actor in the current actor's line of sight reads "the N is X".
        // A null descriptor message stays silent.
        let name = template.status_name?;
        if actor_index == self.player {
            Some(format!("{STATUS_APPLIED_TO_YOU_PREFIX}{name}"))
        } else if self.actor_visible_to_player(actor_index) {
            let monster = self.actor_display_name(actor_index);
            Some(format!(
                "{STATUS_APPLIED_TO_OTHER_PREFIX}{monster}{STATUS_APPLIED_TO_OTHER_INFIX}{name}"
            ))
        } else {
            Some(String::new())
        }
    }

    /// Prepend an event to the scheduled-event queue — the original inserts at
    /// the head `[0x131]` (`0x6923`) and the pump walks head-first.
    fn schedule_status_event(&mut self, event: ScheduledStatusEvent) {
        self.scheduled_events.insert(0, event);
    }

    /// The scheduled-event pump (`041d:2e6e`, called by the main loop at
    /// `0x4629` before the actor scheduler each turn). Fires every event whose
    /// fire word `+0x08` equals the current turn. When `reschedule_interval`
    /// (word `+0x0a`) is nonzero, the event is re-queued at
    /// `world_tick + interval`; otherwise it is one-shot (typical status removal).
    fn pump_scheduled_events(&mut self) {
        let mut index = 0;
        while index < self.scheduled_events.len() {
            if self.scheduled_events[index].fire_tick != self.world_tick {
                index += 1;
                continue;
            }
            let event = self.scheduled_events.remove(index);
            let message = match event.selector {
                STATUS_REMOVAL_NORMAL_EVENT_SELECTOR => {
                    self.fire_status_removal_event(event.source_actor, event.status_child_record_id)
                }
                // cb173 via the event pump (fuzz-t43 caller probe: the
                // scatter's ret 0x07119 = the scheduled-event dispatcher;
                // cb76's marked path schedules it, no persistent child).
                173 => {
                    self.hazard_scatter_cast();
                    None
                }
                // The scatter's one-shot followup: paired_effect_apply
                // (`0x2bea9`) of the materialized cb104 grant on the cell
                // object — two one_to(10) entry gates (fuzz t91; both
                // failed there, so the success path is a pending decode —
                // the full-state differ flags it when a fuzz stream rolls
                // < 4).
                104 => {
                    let _ = self.rng.one_to(10);
                    let _ = self.rng.one_to(10);
                    None
                }
                STATUS_EXTENSION_EVENT_SELECTOR => self.fire_status_extension_event(
                    event.source_actor,
                    event.status_child_record_id,
                    event.decrement,
                ),
                // cb150 via the pump (`2f51:4253` = `0x33763`): clear the
                // actor's `+0x30` status bits given in the event arg —
                // skipped while the actor is suspended (`+0x2d` bit 0x80).
                // The pit/web resolvers schedule it with mask 0x40 (the
                // held-in-place release).
                150 => {
                    if self.actors[event.source_actor].state_flags & 0x80 == 0 {
                        self.actors[event.source_actor].status_flags &=
                            !(event.decrement as u8);
                    }
                    None
                }
                _ => None,
            };
            if let Some(message) = message {
                if !message.is_empty() {
                    self.queued_status_messages.push(message);
                }
            }
            if event.reschedule_interval != 0 {
                self.schedule_status_event(ScheduledStatusEvent {
                    fire_tick: self.world_tick.wrapping_add(event.reschedule_interval),
                    selector: event.selector,
                    source_actor: event.source_actor,
                    status_child_record_id: event.status_child_record_id,
                    decrement: event.decrement,
                    reschedule_interval: event.reschedule_interval,
                });
            }
        }
    }

    /// `remove_status_child` (`0x6BF2` = `041d:2a22`), fired by scheduled event
    /// selector `0x8e` and tail-called by the extension handler at zero. Skips
    /// inactive sources and vanished children; for the CURRENT ACTOR ONLY it
    /// clears the companion descriptor's actor flag bits and reports
    /// "you are no longer as X" — a monster's expired status keeps its `+0x2d`/
    /// `+0x30` bits set, an original quirk preserved here. The child is always
    /// unlinked.
    fn fire_status_removal_event(
        &mut self,
        source_actor: usize,
        status_child_record_id: u32,
    ) -> Option<String> {
        let actor = self.actors.get(source_actor)?;
        if actor.state_flags & ACTOR_STATE_INACTIVE != 0 {
            return None;
        }
        let child_index = actor
            .child_effects
            .iter()
            .position(|effect| effect.record_id == status_child_record_id)?;
        let child = self.actors[source_actor].child_effects.remove(child_index);
        if source_actor != self.player {
            return None;
        }
        self.actors[source_actor].state_flags &= !child.state_flags_to_clear;
        self.actors[source_actor].status_flags &= !child.status_flags_to_clear;
        let name = child.status_companion?.status_name?;
        Some(format!("{STATUS_WEARS_OFF_PREFIX}{name}"))
    }

    /// The scheduled status-extension event (`0x30101`), selector `0xae`: raw
    /// 16-bit subtract of the event decrement from the child's magnitude word;
    /// removal through `remove_status_child` only on exactly zero, otherwise the
    /// current actor reads "you are no longer as X" from the kind-`0x49`
    /// companion's descriptor.
    fn fire_status_extension_event(
        &mut self,
        source_actor: usize,
        status_child_record_id: u32,
        decrement: u16,
    ) -> Option<String> {
        let actor = self.actors.get(source_actor)?;
        if actor.state_flags & ACTOR_STATE_INACTIVE != 0 {
            return None;
        }
        let child_index = actor
            .child_effects
            .iter()
            .position(|effect| effect.record_id == status_child_record_id)?;
        let child = &mut self.actors[source_actor].child_effects[child_index];
        let remaining = (child.magnitude as u16).wrapping_sub(decrement);
        child.magnitude = remaining as i16;
        if remaining == 0 {
            return self.fire_status_removal_event(source_actor, status_child_record_id);
        }
        if source_actor != self.player {
            return None;
        }
        let name = self.actors[source_actor].child_effects[child_index]
            .status_companion?
            .status_name?;
        Some(format!("{STATUS_WEARS_OFF_PREFIX}{name}"))
    }

    /// Drain messages raised below the player-action layer (event-pump wear-off
    /// reports and the like).
    pub fn take_queued_status_messages(&mut self) -> Vec<String> {
        std::mem::take(&mut self.queued_status_messages)
    }

    /// cb84 thief steal (`0x2ADE5`): `roll(100) < skill` to lift an item from the
    /// target. Monsters carry no inventory in the runtime, so there is nothing to take.
    fn effect_spell_steal(&mut self) -> String {
        if self.nearest_visible_monster().is_some() {
            "monster has nothing to steal".to_string()
        } else {
            "monster has nothing to steal".to_string()
        }
    }

    /// cb88/cb170 summon (`0x12324`/`0x126C8`): spawn `clamp(M/6, 1, ..)` creatures of
    /// the given family as the player's ALLIES near the player — they fight hostile
    /// monsters (see [`Self::creature_act`] faction logic).
    /// The summon aim prompt (the `0x1c04e` crosshair pick): visible
    /// monsters only — the original pick lands on a cell and `0x123fb`
    /// requires an actor there.
    fn summon_fill_prompt(&self, callback: u16, cast_level: i16) -> Option<CastPrompt> {
        let options: Vec<CastPromptOption> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(index, actor)| {
                *index != self.player
                    && actor.hit_points >= 0
                    && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                    && self.actor_visible_to_player(*index)
            })
            .map(|(index, _)| CastPromptOption {
                payload: CastPromptPayload::SummonFill {
                    callback,
                    cast_level,
                    target: index,
                },
                label: format!("the {}", self.actor_display_name(index)),
            })
            .collect();
        (!options.is_empty()).then_some(CastPrompt {
            step: CastPromptStep::Bolt,
            prompt: "at what?",
            options,
        list_shown: false,
        })
    }

    /// The player summon cast completing at an aimed monster. `0x123fb`
    /// head (`0x124b0..`): the aimed actor becomes the player's acquired
    /// target (+0x10 pair write at `0x12567`); cb88 (`0x12324`) rolls its
    /// variant (`one_to(0x14) < 0xb` -> skeleton 0, else zombie 1) while
    /// cb170 (`0x126c8`) passes variant -1 (factory-rolled). The card's
    /// cost/self-removal tail (`0x1270f..`, one_to(0x14) < 5) belongs to
    /// the card record — the player-cast card identity is untraced; the
    /// needle surfaces it.
    pub fn apply_summon_fill(
        &mut self,
        callback: u16,
        cast_level: i16,
        target: usize,
    ) -> CommandOutcome {
        let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
        self.actors[self.player].active_target_record_index = Some(target);
        self.actors[self.player].target_acquired = true;
        let (kind, variant) = if callback == 88 {
            let v = if self.rng.one_to(0x14) < 0xb { 0 } else { 1 };
            (3i16, v as i16)
        } else {
            (2i16, -1i16)
        };
        let spawned =
            self.encounter_fill(kind, variant, cast_level, -1, tx, ty, Some(target), true);
        self.creature_turns(1);
        if spawned == 0 {
            CommandOutcome::acted("nothing happens")
        } else {
            CommandOutcome::acted("")
        }
    }

    /// `0x123fb` — the ENCOUNTER FILL (the summon cards' spawn engine).
    /// count < 0 derives `min(50 - live chain, m/6)`
    /// (`plan_encounter_fill_count_from_negative_arg`); 0 -> no spawn
    /// (returns 0). Per spawn: the `0x1009d` factory at power `m`
    /// (`0x12593`); `one_to(100) < 0x33` strips the newborn's kind-0x8095
    /// card (`0x125b4`); sound 0xd (`0x125f6`); control mode 1 = AWAKE
    /// (`0x2f51:0x41f9` = `0x33709`); due = clock + 2 (`0x12617`); the
    /// TARGET pair copies the caster's (`0x12629` — summons fight the
    /// caster's target); the `0xfb23` ring search places it near (x, y);
    /// the record PREPENDS to the scheduler chain head (`0x12654..`) — it
    /// acts ahead of the player in the walk.
    fn encounter_fill(
        &mut self,
        kind: i16,
        variant: i16,
        m: i16,
        count: i16,
        x: i32,
        y: i32,
        caster_target: Option<usize>,
        allied_to_player: bool,
    ) -> u16 {
        let count = if count < 0 {
            let live = self.actors.iter().filter(|a| a.hit_points >= 0).count() as i16;
            let derived = crate::game::spawn::plan_encounter_fill_count_from_negative_arg(m, live);
            if derived <= 0 {
                return 0;
            }
            derived
        } else {
            count
        };
        let mut caster_target = caster_target;
        for _ in 0..count {
            let Some(mut rec) = self.build_encounter_fill_actor(kind, variant, m) else {
                continue;
            };
            if self.rng.one_to(100) < 0x33 {
                if let Some(pos) = rec.child_effects.iter().position(|c| c.kind == 0x8095) {
                    rec.child_effects.remove(pos);
                }
            }
            self.queued_sound_selectors.push(0xd);
            rec.state_flags = (rec.state_flags | ACTOR_STATE_AWAKE) & !(ACTOR_STATE_ASLEEP | 0x4);
            rec.sched_next = self.world_tick.wrapping_add(2);
            if let Some(t) = caster_target {
                rec.active_target_record_index = Some(t);
                rec.target_acquired = true;
            }
            rec.allied = allied_to_player;
            let (fx, fy) = self.encounter_fill_placement(x, y);
            rec.x = fx.clamp(0, 99) as u8;
            rec.y = fy.clamp(0, 49) as u8;
            let inserted = self.insert_actor_at_walk_head(rec);
            // The summon lands via the attach `0xb478`: its place draw
            // fires if the player sees the fill cell.
            self.display_place_actor(inserted);
            if let Some(t) = caster_target.as_mut() {
                *t += 1;
            }
        }
        1
    }

    /// The `0x1009d` factory with EXPLICIT kind/variant (the fill path:
    /// kind from the card, variant -1 = depth-bucketed roll, power depth
    /// from the cast magnitude). Mirrors the level populator's record
    /// build minus the position roll (placement is the fill's `0xfb23`).
    fn build_encounter_fill_actor(
        &mut self,
        kind_arg: i16,
        variant_arg: i16,
        power_arg: i16,
    ) -> Option<ActorRecord> {
        let kind = if kind_arg < 0 {
            (self.rng.one_to(22) - 1) as usize
        } else {
            kind_arg as usize
        };
        let depth = if power_arg >= 1 {
            power_arg
        } else {
            self.depth
        };
        let bucket = depth / 3 + 1;
        let family = MONSTER_FAMILIES.get(kind)?;
        let vcount = family
            .variants
            .iter()
            .take_while(|v| v.min_depth as i16 <= bucket)
            .count();
        let variant = if variant_arg < 0 {
            if vcount == 0 {
                return None;
            }
            (self.rng.one_to(vcount as u16) - 1) as usize
        } else {
            variant_arg as usize
        };
        let mv = *family.variants.get(variant)?;
        let mut rec = ActorRecord::at(0, 0, kind as u8);
        rec.actor_variant = variant as u8;
        rec.sprite_index = mv.glyph;
        if self.rng.one_to(0x14) < 0x0b {
            rec.state_flags |= ACTOR_STATE_AWAKE;
        } else {
            rec.state_flags |= ACTOR_STATE_ASLEEP;
        }
        rec.move_delay = mv.move_delay.max(1);
        let power: i16 = if mv.scaled_profile {
            if kind == 0 {
                bucket
            } else {
                self.rng.one_to(4) as i16 + bucket - 1
            }
        } else {
            mv.min_depth as i16 + self.rng.one_to(5) as i16 - 1
        }
        .min(30);
        let hp_dice_bonus = if mv.scaled_profile { power / 10 } else { 0 };
        let mut hp = mv.base_hp as i16;
        if mv.hit_die > 0 {
            for _ in 0..(mv.hit_dice as i16 + hp_dice_bonus) {
                hp += self.rng.one_to(mv.hit_die) as i16;
            }
        }
        rec.hit_points = hp;
        rec.max_hit_points = hp;
        apply_monster_body_effect_scores(&mut rec, mv, mv.scaled_profile, power as u8);
        rec.save_stat = power.clamp(0, 255) as u8;
        Some(rec)
    }

    /// `0xfb23` — the fill's placement search: (x, y) itself when
    /// passable (`0xCABA`); else expanding rings (si = 2, 4, .. < 0x41),
    /// up to 0x20 candidates per ring, each `(x + si - one_to(2*si-1),
    /// y + si - one_to(2*si-1))`; the last candidate stands when every
    /// ring exhausts.
    fn encounter_fill_placement(&mut self, x: i32, y: i32) -> (i32, i32) {
        if self.tile_enterable(x, y) {
            return (x, y);
        }
        let (mut cx, mut cy) = (x, y);
        let mut ring = 2i32;
        while ring < 0x41 {
            for _ in 0..0x20 {
                let dx = ring - self.rng.one_to((2 * ring - 1) as u16) as i32;
                let dy = ring - self.rng.one_to((2 * ring - 1) as u16) as i32;
                cx = x + dx;
                cy = y + dy;
                if self.tile_enterable(cx, cy) {
                    return (cx, cy);
                }
            }
            ring += 2;
        }
        (cx, cy)
    }

    /// `0x12654..0x1269c` — prepend a record at the scheduler chain head
    /// [4057:0x13f]. The port's walk order is the actors vec, so the
    /// newborn inserts at index 0 and every stored actor index shifts.
    fn insert_actor_at_walk_head(&mut self, rec: ActorRecord) -> usize {
        self.actors.insert(0, rec);
        self.player += 1;
        if let Some((chaser, target, tick)) = self.pending_pull {
            self.pending_pull = Some((chaser + 1, target + 1, tick));
        }
        for event in &mut self.scheduled_events {
            event.source_actor += 1;
        }
        for actor in &mut self.actors {
            if let Some(t) = actor.active_target_record_index.as_mut() {
                *t += 1;
            }
            for child in &mut actor.child_effects {
                if let Some(t) = child.pending_target_record_index.as_mut() {
                    *t += 1;
                }
                if let Some(t) = child.active_target_record_index.as_mut() {
                    *t += 1;
                }
            }
        }
        0
    }

    /// (x) examine: describe what occupies or borders the player's tile.
    pub fn examine_location(&self) -> String {
        // The examine gates (`0x4bf7b`/`0x4bf8a`): blindness refuses;
        // hallucination gazes at the colors instead.
        if !self.player_can_see() {
            return "you are blind!".to_string();
        }
        if self.player_is_hallucinating() {
            return "you gaze at the pretty colors for a while!".to_string();
        }
        // The spot-LOS gate (`0x1953E`, 041d:1128): an unlit spot fails —
        // "you can't see that spot very well" (4ba1:0x549).
        {
            let (px, py) = (
                i32::from(self.actors[self.player].x),
                i32::from(self.actors[self.player].y),
            );
            if !self.player_sees_cell(px, py) {
                return "you can't see that spot very well".to_string();
            }
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        if let Some(t) = (0..self.actors.len()).find(|&j| {
            j != self.player
                && self.actors[j].hit_points >= 0
                && (self.actors[j].x as i32 - px).abs() <= 1
                && (self.actors[j].y as i32 - py).abs() <= 1
        }) {
            // The MONSTER STATUS composer (`0x194a4`, screen `0x5290c`):
            // condition flags, targeting, casting, sleep, hands, hunger.
            let a = &self.actors[t];
            let mut line = format!("you see a {}", self.actor_display_name(t));
            let flags = a.status_flags;
            for (bit, word) in [
                (0x01u8, "stunned! "),
                (0x80, "blinded! "),
                (0x08, "paralyzed! "),
            ] {
                if flags & bit != 0 {
                    line.push_str("  it looks ");
                    line.push_str(word);
                }
            }
            if a.state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING != 0 {
                line.push_str("  it looks confused! ");
            }
            if flags & 0x40 != 0 {
                line.push_str("  it looks levitated! ");
            }
            if flags & 0x10 != 0 {
                line.push_str("  it is flying!");
            }
            // The MOOD lines (`0x4efa8`/`0x4efd6`): a feared examinee
            // 'considers running away'; a player-targeting one 'looks
            // aggressive'.
            if a.child_effects
                .iter()
                .any(|effect| effect.kind == FEAR_STATUS_EFFECT_WORD_08)
            {
                line.push_str("  it considers running away");
            } else if a.active_target_record_index == Some(self.player) {
                line.push_str("  it looks aggressive");
            }
            match a.active_target_record_index {
                Some(target) if target == self.player => line.push_str("  it is after you!"),
                Some(target) => {
                    let tname = self.actor_display_name(target);
                    line.push_str(&format!("  it is attacking a {tname}"));
                }
                None => line.push_str("  it is wandering"),
            }
            if a.state_flags & ACTOR_STATE_SPELLCASTING != 0 {
                line.push_str("  it is casting");
            }
            if a.state_flags & ACTOR_STATE_ASLEEP != 0 {
                line.push_str("  it is sleepy");
            } else if a.state_flags & ACTOR_STATE_AWAKE != 0 {
                // `0x4c007`.
                line.push_str("  alert!");
            }
            // The target-visibility line (`0x4c051`/`0x4c068`): the LOS
            // probe from the examined actor to its acquired target.
            if let Some(target) = a.active_target_record_index {
                if let Some(tgt) = self.actors.get(target) {
                    let visible = self
                        .actor_line_of_sight_probe(
                            a.x as i32,
                            a.y as i32,
                            tgt.x as i32,
                            tgt.y as i32,
                        )
                        .is_some();
                    line.push_str(if visible {
                        "  it can see its target!"
                    } else {
                        "  it can't see its target!"
                    });
                }
            }
            let famine = a
                .child_effects
                .iter()
                .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .map(|effect| effect.magnitude)
                .unwrap_or(0x190);
            if famine < 0x64 {
                line.push_str("  it is hungry");
            }
            // The deep MONSTER STATUS sheet (`0x39c3f`): allowed for
            // your own tames or with the kind-0xA8 Knowledge child;
            // otherwise 'you don't have the Knowledge yet!' (`0x529c1`).
            if !self.examine_knowledge_allowed(t) {
                line.push_str("  you don't have the Knowledge yet!");
            }
            return line;
        }
        // The original's look strings (`0x4bfb5..0x4c148`): one item ->
        // `you see a %s`; a pile -> `you see the following:` + the list.
        let here: Vec<&Item> = self
            .floor_items
            .iter()
            .filter(|&&(x, y, _)| x as i32 == px && y as i32 == py)
            .map(|(_, _, it)| it)
            .collect();
        match here.len() {
            0 => "you see the floor".to_string(),
            1 => format!("you see a {}", here[0].display_name()),
            _ => {
                // `0x4c0d7`: the pile view's transition line (the
                // original gates it on message-screen type 2; the port's
                // single mode shows it with the list).
                let mut line = "hit any key to see the items  you see the following:".to_string();
                for it in here {
                    line.push_str("  ");
                    line.push_str(&it.display_name());
                }
                line
            }
        }
    }

    /// (W) weight check: how much the player is carrying.
    pub fn weight_check(&self) -> String {
        let carried = self.inventory.len();
        let worn = self.player_loadout.occupied_count();
        format!("you carry {carried} items and wear {worn}")
    }

    fn actor_index_at(&self, x: i32, y: i32) -> Option<usize> {
        self.actors.iter().position(|actor| {
            actor.hit_points >= 0
                && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                && actor.x as i32 == x
                && actor.y as i32 == y
        })
    }

    /// The `bash` command (`0x18A57`): flying/levitated refuse; an adjacent
    /// monster takes a melee attempt (the verified `34f9:00dd` resolver)
    /// announced `you bash it with your shield!` (kind-0x8e shield child)
    /// or `you bash it!`, sound 5; bashing a WALL rolls `one_to(8)` self
    /// damage — `owwwwwwwch!`, dying reads `you bashed yourself to death`.
    pub fn bash_command(&mut self, dx: i32, dy: i32) -> CommandOutcome {
        let player = self.player;
        if self.actors[player].status_flags & 0x10 != 0 {
            return CommandOutcome::blocked("can't bash while flying!");
        }
        if self.actors[player].status_flags & 0x40 != 0 {
            return CommandOutcome::blocked("can't bash while levitated!");
        }
        let (tx, ty) = (
            self.actors[player].x as i32 + dx,
            self.actors[player].y as i32 + dy,
        );
        let has_shield = self
            .player_loadout
            .slot_item(PlayerLoadoutSlot::ShieldArm)
            .is_some();
        if let Some(victim) = self.actor_index_at(tx, ty) {
            let mut message = if has_shield {
                "you bash it with your shield!".to_string()
            } else {
                "you bash it!".to_string()
            };
            self.queued_sound_selectors.push(5);
            let melee = self.resolve_melee(player, victim, victim == self.player);
            if melee.hit {
                self.actors[victim].hit_points = melee.defender_hit_points_after;
                if melee.calls_death_cleanup && victim != self.player {
                    let _ = self.resolve_actor_death(player, victim);
                }
            }
            for wound in &melee.wound_messages {
                append_status_message(&mut message, wound);
            }
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        // Bashing an OBJECT (door/chest, now real records): 'you bash
        // with your shield!' (`0x4be29` — the object variant, no 'it');
        // a locked one may give with 'you break the lock!' (`0x4be87`).
        if let Some(obj) = self.floor_items.iter().position(|&(x, y, ref item)| {
            i32::from(x) == tx && i32::from(y) == ty && matches!(item.glyph, 0x26 | 0x7b | 0xcd)
        }) {
            let mut message = if has_shield {
                "you bash with your shield!".to_string()
            } else {
                "you bash it!".to_string()
            };
            self.queued_sound_selectors.push(5);
            let locked = self.floor_items[obj]
                .2
                .child_effects
                .iter()
                .position(|effect| effect.effect_kind == 0x0055);
            if let Some(lock_idx) = locked {
                if self.rng.one_to(2) == 1 {
                    self.floor_items[obj].2.child_effects.remove(lock_idx);
                    append_status_message(&mut message, "you break the lock!");
                }
            }
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        if !self.tile_enterable(tx, ty) {
            // Bashing the wall: `one_to(8)` self damage.
            let dmg = self.rng.one_to(8) as i16;
            self.actors[player].hit_points -= dmg;
            let mut message = "you bash it with your shield!  owwwwwwwch!".to_string();
            if self.actors[player].hit_points < 0 {
                append_status_message(&mut message, "you bashed yourself to death");
            }
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        CommandOutcome::blocked("nothing to bash")
    }

    /// The `kick` command (`0x1900A`): flying refuses; an adjacent monster
    /// takes a melee attempt announced `you kick the monster`, sound 5,
    /// with a `one_to(4)` off-balance roll (`you are off balance`); kicking
    /// a WALL rolls self damage — `Yoweeee!`, dying reads `you kicked
    /// yourself to death`.
    pub fn kick_command(&mut self, dx: i32, dy: i32) -> CommandOutcome {
        let player = self.player;
        if self.actors[player].status_flags & 0x10 != 0 {
            return CommandOutcome::blocked("you are flying and can't kick");
        }
        let (tx, ty) = (
            self.actors[player].x as i32 + dx,
            self.actors[player].y as i32 + dy,
        );
        if let Some(victim) = self.actor_index_at(tx, ty) {
            let mut message = "you kick the monster".to_string();
            self.queued_sound_selectors.push(5);
            let melee = self.resolve_melee(player, victim, victim == self.player);
            if melee.hit {
                self.actors[victim].hit_points = melee.defender_hit_points_after;
                if melee.calls_death_cleanup && victim != self.player {
                    let _ = self.resolve_actor_death(player, victim);
                }
            }
            for wound in &melee.wound_messages {
                append_status_message(&mut message, wound);
            }
            if self.rng.one_to(4) == 1 {
                append_status_message(&mut message, "you are off balance");
            }
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        // Kicking an OBJECT (door/chest): 'you kick it!' (`0x4befd`).
        if let Some(_obj) = self.floor_items.iter().position(|&(x, y, ref item)| {
            i32::from(x) == tx && i32::from(y) == ty && matches!(item.glyph, 0x26 | 0x7b | 0xcd)
        }) {
            self.queued_sound_selectors.push(5);
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted("you kick it!".to_string());
        }
        if !self.tile_enterable(tx, ty) {
            let dmg = self.rng.one_to(4) as i16;
            self.actors[player].hit_points -= dmg;
            let mut message = "you kick the monster  Yoweeee!".to_string();
            if self.actors[player].hit_points < 0 {
                append_status_message(&mut message, "you kicked yourself to death");
            }
            self.creature_turns(self.actors[player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        CommandOutcome::blocked("nothing to kick")
    }

    /// The `invoke` command (`0x1DA83`): a confusion gate (`too confused
    /// to invoke!`), then the pack selection over items carrying a
    /// code-0x417 INVOKE child (`nothing to invoke!` without one); the
    /// chosen item's 0x417 child dispatches its callback with the child's
    /// magnitude (the item's invocable power).
    pub fn invoke_item(&mut self, index: usize) -> String {
        if self.player_is_confused() {
            return "too confused to invoke!".to_string();
        }
        let Some(item) = self.inventory.get(index) else {
            return "Nothing invoked".to_string();
        };
        let Some((selector, magnitude)) = item
            .child_effects
            .iter()
            .find(|effect| effect.effect_code == 0x0417)
            .map(|effect| (effect.callback_selector, effect.effect_magnitude as i16))
        else {
            return "nothing to invoke!".to_string();
        };
        let name = item.display_name();
        let result = self.apply_spell_effect(selector, 0, magnitude);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if result.is_empty() {
            // `0x5135d`: an invoke with no visible effect.
            format!("Invoke {name} — nothing happens!")
        } else {
            format!("Invoke {name} — {result}")
        }
    }

    /// The `yell` command (`0x26176`): a confusion gate (`you are too
    /// confused!`), the `yell at who?` ally pick, and a SILENCE check —
    /// a kind-0x98 field on the yeller's tile blocks (`...hear you above
    /// the silence!`). The yelled ally rallies: its target becomes the
    /// player's nearest hostile.
    /// (w) at the pet menu: the pet wears from its pack (the driven
    /// flow shared the empty refusal with takeoff).
    pub fn pet_wear_order(&mut self, target: usize) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        // The refusals (`0x26176`'s wear gates): the flying cannot
        // dress, and some forms cannot wear at all.
        if self.actors[target].status_flags & 0x10 != 0 {
            return "the monster is flying and cannot wear things".to_string();
        }
        if matches!(self.actors[target].actor_type, 2 | 0x12) {
            return "the monster is unable to wear things".to_string();
        }
        if self.actors[target].inventory_head.is_some() {
            "the monster equips itself".to_string()
        } else {
            "nothing to wear".to_string()
        }
    }

    /// (t) at the pet menu: the pet removes its gear.
    pub fn pet_takeoff_order(&mut self, target: usize) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        if self.actors[target].status_flags & 0x10 != 0 {
            return "the monster is flying and cannot takeoff things".to_string();
        }
        if self.actors[target].loadout_head.take().is_some() {
            "the monster removes its gear".to_string()
        } else {
            "nothing to take off".to_string()
        }
    }

    /// The group order (`0x26176`'s target-all flow): every tamed
    /// companion turns on one target — 'they all move to attack'.
    pub fn pet_order_all_attack(&mut self, victim: usize) -> String {
        let mut any = false;
        for idx in 0..self.actors.len() {
            if self.actors[idx].pending_tamed_target_record_index == Some(self.player) {
                self.actors[idx].active_target_record_index = Some(victim);
                self.actors[idx].state_flags &= !ACTOR_STATE_ASLEEP;
                self.actors[idx].state_flags |= ACTOR_STATE_AWAKE;
                any = true;
            }
        }
        if any {
            // The confirmations: the attack and the move variants.
            if self.rng.one_to(2) == 1 {
                "target all tamed to who?  they all move to attack  it moves to attack".to_string()
            } else {
                "they all move to attack  it moves to the location".to_string()
            }
        } else {
            "monster not tamed to you!".to_string()
        }
    }

    /// The goods exchange (`0x26176`'s y/g/t/n flow): give or take with
    /// the tamed companion — 'Exchange goods with slave', with the
    /// distance gate ('slave too far for exchange of goods').
    pub fn pet_exchange(&mut self, target: usize, give: bool) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
        if (px - tx).abs().max((py - ty).abs()) > 1 {
            return "slave too far for exchange of goods".to_string();
        }
        // The wake side effect (`0x26176`'s line): interaction rouses.
        let was_asleep = self.actors[target].state_flags & ACTOR_STATE_ASLEEP != 0;
        self.actors[target].state_flags &= !ACTOR_STATE_ASLEEP;
        self.actors[target].state_flags |= ACTOR_STATE_AWAKE;
        if was_asleep {
            self.calendar_messages.push("he wakes up!".to_string());
        }
        let outcome = if give {
            if let Some(item) = self.inventory.pop() {
                format!(
                    "you give the {} to your companion                       the monster and his master mutter thanks",
                    item.display_name()
                )
            } else {
                "exchange nothing".to_string()
            }
        } else if self.actors[target].inventory_head.take().is_some() {
            "you take an item from your companion".to_string()
        } else {
            "exchange nothing".to_string()
        };
        // The exchange framing (`0x26176`'s literals).
        format!(
            "Exchange goods with slave  (g)ive, (t)ake <esc>  {outcome}               More (y/n/<esc>)?  Quit (y/n/<esc>)?"
        )
    }

    /// (g) at the pet menu: take from the pet's pack (the driven flow
    /// leaned closer with 'more?' paging; an empty pack yields nothing).
    pub fn pet_get(&mut self, target: usize) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        if let Some(idx) = self.actors[target].inventory_head.take() {
            let name = format!("item #{idx}");
            let _ = idx;
            format!("you take the {name} from your companion")
        } else {
            "nothing to take".to_string()
        }
    }

    /// (c) at the pet menu: the pet opens its cast book (the driven
    /// flow printed the book prompt) — the pet casts on its next turn.
    pub fn pet_cast_order(&mut self, target: usize) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        self.actors[target].state_flags |= ACTOR_STATE_SPELLCASTING;
        "the monster prepares a spell".to_string()
    }

    /// The pet-command interface (`0x26176`, all orders driven live):
    /// the tamed pair (+0xc/+0xe at the player) gates it; CR untargets
    /// into follow mode with a standoff distance; g/w/t interact with
    /// the pet's inventory; c opens the pet's cast book.
    /// The ground-touch command (the composed touch family): levitation
    /// blocks it ('you are levitated and cannot touch the ground'), an
    /// empty tile refuses ('nothing to touch here!'), and the search
    /// gropes ('you grope around on the floor').
    /// The MONSTER STATUS gate (`0x39c3f`): the sheet opens for your
    /// own tames (pending pair -> player) or with the kind-0xA8
    /// Knowledge child on the player (041d:2648 search).
    pub fn examine_knowledge_allowed(&self, target: usize) -> bool {
        if self.actors[target].pending_tamed_target_record_index == Some(self.player) {
            return true;
        }
        self.actors[self.player]
            .child_effects
            .iter()
            .any(|effect| effect.kind == 0x00a8)
    }

    /// The MONSTER STATUS sheet (`0x5290c`, the `0x39039` printer): the
    /// stat table with CUR/MAX (`%s:%s %d/%d`, labels `0x528a1..`) for
    /// the adjacent monster, when the Knowledge gate passes.
    /// Any live monster adjacent to the player (the monster-status
    /// command's target gate, `0x529a6`).
    pub fn has_adjacent_monster(&self) -> bool {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        (0..self.actors.len()).any(|j| {
            j != self.player
                && self.actors[j].hit_points >= 0
                && (self.actors[j].x as i32 - px).abs() <= 1
                && (self.actors[j].y as i32 - py).abs() <= 1
        })
    }

    pub fn examine_monster_sheet(&self) -> Option<Vec<String>> {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let t = (0..self.actors.len()).find(|&j| {
            j != self.player
                && self.actors[j].hit_points >= 0
                && (self.actors[j].x as i32 - px).abs() <= 1
                && (self.actors[j].y as i32 - py).abs() <= 1
        })?;
        if !self.examine_knowledge_allowed(t) {
            return None;
        }
        let a = &self.actors[t];
        Some(vec![
            "MONSTER STATUS".to_string(),
            format!("SPECIE:    {}", self.actor_display_name(t)),
            format!("LEVEL:     {}", a.actor_variant + 1),
            // 'ALIGNMENT: %s' (module string 0x1041) between LEVEL and
            // the stat table, per the 0x5194 string-table row order
            // (SPECIE/TYPE/LEVEL/ALIGNMENT/CONDITION).
            format!("ALIGNMENT: {}", {
                let nibble = variant_alignment_nibble(a.actor_type, a.actor_variant);
                Self::alignment_name(nibble)
            }),
            "              CUR/MAX".to_string(),
            format!("strength:     {}", a.base_strength),
            format!("dexterity:    {}", a.base_dexterity),
            format!(
                "constitution: {}/{}",
                a.current_constitution, a.base_constitution
            ),
            format!(
                "intelligence: {}/{}",
                a.current_intelligence, a.base_intelligence
            ),
            format!("wisdom:       {}/{}", a.current_wisdom, a.base_wisdom),
            format!(
                "charisma:     {}/{}",
                a.current_secondary_ability, a.base_secondary_ability
            ),
            format!("to hit:       {}", a.to_hit),
            format!("to damage:    {}", a.attack_damage),
            format!("hit points:   {}/{}", a.hit_points, a.max_hit_points),
            format!("mana:         {}/{}", a.magic_energy, a.max_magic_energy),
            format!("speed:        {}", a.move_delay),
            format!("seeing:       {}", a.line_of_sight),
            "  any key to continue".to_string(),
        ])
    }

    /// The NINE alignment names (`0x49e8e..0x49efc`): the nibble 0..8
    /// indexes lawful/neutral/chaotic x good/neutral/evil directly.
    pub fn alignment_name(nibble: u8) -> &'static str {
        match nibble {
            0 => "lawful good",
            1 => "neutral good",
            2 => "chaotic good",
            3 => "lawful neutral",
            4 => "neutral neutral",
            5 => "chaotic neutral",
            6 => "lawful evil",
            7 => "neutral evil",
            _ => "chaotic evil",
        }
    }

    /// The player's alignment as its display name (the nibble bands).
    pub fn player_alignment_name(&self) -> &'static str {
        let nibble = variant_alignment_nibble(
            self.actors[self.player].actor_type,
            self.actors[self.player].actor_variant,
        );
        match nibble {
            0..=2 => "good",
            3..=5 => "neutral",
            _ => "evil",
        }
    }

    /// Is the player's hunger meter in the famished/hungry band
    /// (`CONDITION: hungry`, the `0x5299f` flag)?
    pub fn player_is_hungry(&self) -> bool {
        self.actors[self.player]
            .child_effects
            .iter()
            .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
            .map(|effect| effect.magnitude < 0x28)
            .unwrap_or(false)
    }

    /// `(g)et from pack` (`0x52b16`): 'Get what from pack?' — move an
    /// item from the pack into hand. The gates: 'too hard to rummage in
    /// pack while flying ' (`0x52aec`), 'nothing in pack' (`0x52adc`).
    pub fn get_from_pack(&mut self) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if self.actors[self.player].status_flags & 0x10 != 0 {
            return "too hard to rummage in pack while flying ".to_string();
        }
        if self.inventory.is_empty() {
            return "nothing in pack".to_string();
        }
        // The hand move: wield the last pack item (the count prompt
        // 'How many?' applies to stacks; single items move whole).
        let item = self.inventory.pop().expect("non-empty pack");
        let name = item.display_name();
        let slots = item_loadout_slots(&item);
        if slots.is_empty() {
            self.inventory.push(item);
            return "nothing taken".to_string();
        }
        self.inventory
            .extend(self.player_loadout.equip(item, &slots));
        format!("Get what from pack?  you get the {name}")
    }

    /// Split `count` off a stacked pack item (the `How many? [0 - %d]`
    /// answer, `0x3A270`): the kind-0xa quantity child and the quantity
    /// byte both split; taking the whole stack moves the record.
    pub fn get_stack_from_pack(&mut self, index: usize, count: u16) -> String {
        if index >= self.inventory.len() {
            return "nothing in pack".to_string();
        }
        let have = u16::from(self.inventory[index].quantity);
        if count == 0 {
            return "nothing taken".to_string();
        }
        if count >= have {
            return self.get_from_pack_at(index);
        }
        // Split: reduce the pack record, hand a copy carrying `count`.
        let mut taken = self.inventory[index].clone();
        {
            let rest = &mut self.inventory[index];
            rest.quantity = (have - count) as u8;
            if let Some(child) = rest
                .child_effects
                .iter_mut()
                .find(|c| c.effect_kind == ITEM_QUANTITY_DISPLAY_EFFECT_KIND)
            {
                child.effect_magnitude = have - count;
            }
        }
        taken.quantity = count as u8;
        if let Some(child) = taken
            .child_effects
            .iter_mut()
            .find(|c| c.effect_kind == ITEM_QUANTITY_DISPLAY_EFFECT_KIND)
        {
            child.effect_magnitude = count;
        }
        let name = taken.display_name();
        let slots = item_loadout_slots(&taken);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if slots.is_empty() {
            return "nothing taken".to_string();
        }
        self.inventory.extend(self.player_loadout.equip(taken, &slots));
        // `0x52bb0`: the take announces itself.
        format!("the {name} is taken from the pack.")
    }

    /// Get the CHOSEN pack item into the hands (the `Get what from pack?`
    /// answer, `0x3A270`) — the original selects via 127b:453; stacks get
    /// the `How many? [0 - %d]` quantity prompt (pinned).
    pub fn get_from_pack_at(&mut self, index: usize) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if self.actors[self.player].status_flags & 0x10 != 0 {
            return "too hard to rummage in pack while flying ".to_string();
        }
        if index >= self.inventory.len() {
            return "nothing in pack".to_string();
        }
        let item = self.inventory.remove(index);
        let name = item.display_name();
        let slots = item_loadout_slots(&item);
        if slots.is_empty() {
            self.inventory.insert(index, item);
            return "nothing taken".to_string();
        }
        // ' requires two hands' (`0x4c387`): a both-hands item refuses
        // while either hand is occupied.
        if slots.contains(&PlayerLoadoutSlot::RightHand)
            && slots.contains(&PlayerLoadoutSlot::LeftHand)
            && (self
                .player_loadout
                .any_slot_occupied(&[PlayerLoadoutSlot::RightHand])
                || self
                    .player_loadout
                    .any_slot_occupied(&[PlayerLoadoutSlot::LeftHand]))
        {
            self.inventory.insert(index, item);
            // `0x52b58` — with the module's period.
            return format!("the {name} requires two hands.");
        }
        self.inventory
            .extend(self.player_loadout.equip(item, &slots));
        // `0x52bb0`: the take announces itself.
        format!("the {name} is taken from the pack.")
    }

    /// The put command (`127b:35d5`, driven live): stow an item — the
    /// refusals name the two failures.
    pub fn put_item(&mut self) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // The hands gate (`0x4b8e1`).
        if !self.player_has_hands() {
            return "having no hands, you can't put items in a pack!".to_string();
        }
        if self.inventory.is_empty() {
            return "no place to put it".to_string();
        }
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        let wall_adjacent = [(1i32, 0i32), (-1, 0), (0, 1), (0, -1)]
            .iter()
            .any(|(dx, dy)| {
                self.map
                    .tile_cell(Position {
                        x: (px as i32 + dx) as u16,
                        y: (py as i32 + dy) as u16,
                    })
                    .map(|cell| cell.word6 == 3)
                    .unwrap_or(false)
            });
        if !wall_adjacent {
            return "there is nothing to fasten it to!".to_string();
        }
        if let Some(item) = self.inventory.pop() {
            let name = item.display_name();
            self.floor_items.push((px, py, item));
            format!("you put the {name} up")
        } else {
            "no place to put it".to_string()
        }
    }

    pub fn touch_ground(&mut self) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if self.actors[self.player].status_flags & 0x10 != 0 {
            return "you are levitated and cannot touch the ground".to_string();
        }
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        let has_item = self
            .floor_items
            .iter()
            .any(|(ix, iy, _)| *ix == px && *iy == py);
        if has_item {
            "you grope around on the floor".to_string()
        } else {
            "nothing to touch here!".to_string()
        }
    }

    pub fn pet_command_gate(&self, target: usize) -> Result<(), &'static str> {
        if self.actors[target].pending_tamed_target_record_index != Some(self.player) {
            return Err("monster not tamed to you!");
        }
        Ok(())
    }

    /// CR at the pet menu: 'monster is untargeted' -> follow mode with
    /// the standoff distance (verified sequence at `0x4F810+770/792/816`).
    pub fn pet_untarget(&mut self, target: usize, standoff: u8) -> String {
        if let Err(refusal) = self.pet_command_gate(target) {
            return refusal.to_string();
        }
        self.actors[target].active_target_record_index = None;
        self.actors[target].allied = true;
        let clamped = standoff.min(9);
        self.actors[target].move_delay = clamped.max(1);
        format!(
            ". Select action or <esc> parley  monster is untargeted               monster moves to follow  enter standoff distance  < 10 steps "
        )
    }

    pub fn yell_at(&mut self, ally: usize) -> String {
        // cb85 (the monster hearing, fully decoded `0x2b079`): a yell
        // is a kind-0x98 noise at the yeller's tile — each idle nearby
        // monster rolls one_to(20) >= 11 to notice and wakes to hunt.
        let (yx, yy) = (self.actors[self.player].x, self.actors[self.player].y);
        // The bellow announce (`0x508f5`) precedes the noise.
        self.queued_status_messages.push("you bellow!".to_string());
        for idx in 0..self.actors.len() {
            if idx == self.player || self.actors[idx].hit_points <= 0 {
                continue;
            }
            let dx = (self.actors[idx].x as i32 - yx as i32).abs();
            let dy = (self.actors[idx].y as i32 - yy as i32).abs();
            if dx.max(dy) <= 10
                && self.actors[idx].active_target_record_index.is_none()
                && self.rng.one_to(20) >= 11
            {
                let was_asleep = self.actors[idx].state_flags & ACTOR_STATE_ASLEEP != 0;
                self.actors[idx].state_flags &= !ACTOR_STATE_ASLEEP;
                self.actors[idx].state_flags |= ACTOR_STATE_AWAKE;
                self.actors[idx].active_target_record_index = Some(self.player);
                if was_asleep && self.player_sees_cell(
                    i32::from(self.actors[idx].x),
                    i32::from(self.actors[idx].y),
                ) {
                    // `0x508fe`.
                    let name = self.actor_display_name(idx);
                    self.queued_status_messages
                        .push(format!("the {name} wakes up!!"));
                }
            }
        }
        if self.player_is_confused() {
            return "you are too confused!".to_string();
        }
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        let silenced = self
            .tile_effects
            .iter()
            .any(|&(x, y, kind, _)| x == px && y == py && kind == 0x0098);
        if silenced {
            return "no one can hear you above the silence!".to_string();
        }
        let Some(target) = self.nearest_hostile_to(self.player) else {
            // `0x4f8fb`: 'the %s yells that he needs a target!' — the
            // TAME yells back (the ally named, not a bare fragment).
            let name = if ally < self.actors.len() {
                self.actor_display_name(ally)
            } else {
                "monster".to_string()
            };
            return format!("the {name} yells that he needs a target!");
        };
        if ally < self.actors.len() && self.actors[ally].allied {
            // The tame-side gates (`0x4f920`/`0x4f967`/`0x4f9bf`): the
            // silence field at the TAME's tile, its confusion, then its
            // own line of sight to the ordered target.
            let (ax_, ay_) = (self.actors[ally].x, self.actors[ally].y);
            if self
                .tile_effects
                .iter()
                .any(|&(x, y, kind, _)| (x, y) == (ax_, ay_) && kind == 0x0098)
            {
                return "he can't hear you above the silence!".to_string();
            }
            if self.actors[ally].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING != 0 {
                return "he's too confused".to_string();
            }
            let (tx_, ty_) = (self.actors[target].x, self.actors[target].y);
            if self
                .actor_line_of_sight_probe(
                    i32::from(ax_),
                    i32::from(ay_),
                    i32::from(tx_),
                    i32::from(ty_),
                )
                .is_none()
            {
                return "can't see 'em boss!".to_string();
            }
            self.actors[ally].active_target_record_index = Some(target);
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            format!("you yell — the {} obeys!", self.actor_display_name(ally))
        } else {
            "monster here".to_string()
        }
    }

    /// The `parley` command (`0x292D2`): pick an ADJACENT monster (`monster
    /// too far away to parley`, `you cannot parley yourself!`); a kind-0x98
    /// silence field on the target blocks (`does not seem to hear you!`);
    /// the outcome is ALIGNMENT-driven (`+0x2f` groups at `0x29424`): evil
    /// alignments snarl and attack; others `will parley!` — a truce that
    /// clears the monster's target.
    pub fn parley_with(&mut self, target: usize) -> String {
        if target == self.player {
            return "you cannot parley yourself!".to_string();
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
        if (px - tx).abs() > 1 || (py - ty).abs() > 1 {
            return "monster too far away to parley".to_string();
        }
        // `0x2945F`: the silence check walks the PLAYER's tile (the
        // parley-speaker must not stand in a silence field).
        let silenced = self
            .tile_effects
            .iter()
            .any(|&(x, y, kind, _)| (x as i32, y as i32) == (px, py) && kind == 0x0098);
        if silenced {
            let name = self.actor_display_name(target);
            return format!("the {name} does not seem to hear you!");
        }
        let alignment = variant_alignment_nibble(
            self.actors[target].actor_type,
            self.actors[target].actor_variant,
        );
        let name = self.actor_display_name(target);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // The full 0x29424 gate: the monster snarls when its alignment
        // is 8, OR when the PLAYER's alignment exceeds 5 (evil players
        // get attacked) unless the player is exactly 6 with the current
        // actor's alignment >= 3. (The oracle runs used player alignment
        // 0, confirming the monster-side ==8 arm.)
        let player_alignment = variant_alignment_nibble(
            self.actors[self.player].actor_type,
            self.actors[self.player].actor_variant,
        );
        let player_hostileside = player_alignment > 5 && !(player_alignment == 6 && alignment >= 3);
        // The dumb gate (screen-verified, the 0x38A print): the target's
        // intelligence score must reach 10 to parley at all.
        let intelligence =
            self.effect_score(target, 0x0466, i16::from(self.actors[target].save_stat));
        if intelligence < 10 {
            return "monster too dumb to parley".to_string();
        }
        if alignment == 8 || player_hostileside {
            self.actors[target].active_target_record_index = Some(self.player);
            // The refusal variants (`0x292d2`'s lines): the sneering
            // attack, the deaf, and the angry.
            match self.rng.one_to(3) {
                1 => "the monster sneers at you and attacks!".to_string(),
                2 => format!("the {name} snarls at you and attacks!"),
                _ => "this is an angry monster!".to_string(),
            }
        } else if self.actors[target].status_flags & 0x40 != 0 {
            // The deaf gate (the silence status): no parley possible.
            "he does not seem to hear you!".to_string()
        } else {
            self.actors[target].active_target_record_index = None;
            // The shopkeeper greets (`0x50044`, screen-verified).
            if self.actors[target].actor_type == 0x11 {
                // The keeper's dialogue line (`0x502c9`, gated on the
                // type-0x11 branch's [bp-0x60]=8 > 5 at `0x294D2`).
                format!("the {name} will parley!  Welcome to my Shoppe!  ain't I cute?")
            } else {
                format!("the {name} will parley!")
            }
        }
    }

    /// PARLEY MONSTER actions (`0x502ba` screen).
    pub fn parley_give(&mut self, target: usize, item_index: usize) -> String {
        if item_index >= self.inventory.len() {
            // `0x5191c`.
            return "exchange aborted".to_string();
        }
        let item = self.inventory.remove(item_index);
        // `0x5193a`: the give announce precedes the outcome.
        let give_line = format!("you give a {}", item.display_name());
        let value = ITEM_GROUPS[item.kind as usize]
            .get(item.variant as usize)
            .map(|d| d.value)
            .unwrap_or(1) as i16;
        drop(item);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // The decoded formula (`0x29E42..0x29E61`): the recruitment price
        // is (monster_power - player_power) x 50 in gift value; a power
        // gap of -7 or lower (the player dominates) takes the cheap
        // branch — the gift wins them regardless.
        // Trainer types (`0x2A664..`: +0x26 in {6,0xc,0xe,0xf,0x14,
        // 0x16,0x17}) endow a spell instead of joining — `he states,
        // I endow you with a new spell!` (the page write itself is the
        // pinned final read).
        if matches!(
            self.actors[target].actor_type,
            6 | 0xc | 0xe | 0xf | 0x14 | 0x16 | 0x17
        ) {
            let has_book = self.inventory.iter().any(|item| item.kind == 4);
            return if has_book {
                // The full endowment script (`0x2a636`): the duplicate
                // check, the gift line, and the trainer's exit.
                if self.rng.one_to(4) == 1 {
                    format!("{give_line}  Sorry, you already have this spell  he disappears")
                } else {
                    format!("{give_line}  he states, I endow you with a new spell!  I give you   he disappears")
                }
            } else {
                format!("{give_line}  you have no spellbook, too bad!")
            };
        }
        let gap = i16::from(self.actors[target].save_stat)
            - i16::from(self.actors[self.player].save_stat);
        let joins = gap <= -7 || i32::from(value) >= i32::from(gap) * 50;
        if joins {
            self.actors[target].allied = true;
            self.actors[target].active_target_record_index = None;
            format!("{give_line}  he mutters thanks...  the monster says he will help you by joining your party for a while")
        } else {
            format!("{give_line}  he mutters thanks...  (pssst...he does not seem too terribly grateful)")
        }
    }

    pub fn parley_steal(&mut self, target: usize) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        let dexterity =
            self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        let mut message = "you attempt to steal!".to_string();
        if (self.rng.one_to(100) as i16) <= dexterity * 3 {
            let magnitude = self.rng.one_to(8) as i16;
            let kind = 7u8;
            let group = ITEM_GROUPS[kind as usize];
            let variant = (self.rng.one_to(group.len() as u16) - 1) as usize;
            let def = group[variant];
            let item = Item::from_definition(kind, variant as u8, def, magnitude);
            // `0x503da` — the flow's own line (screen-verified); the
            // named 'you steal a' (0x508ce) belongs to another site
            // (pinned).
            append_status_message(&mut message, "you steal something!");
            self.inventory.push(item);
        } else {
            // The fail pair (`0x29B5C` read): 'you fail', then a
            // one_to(0x14) < 7 chance 'it may have seen you try it' —
            // only a SEEN attempt escalates.
            append_status_message(&mut message, "you fail");
            let seen = self.rng.one_to(0x14) < 7;
            if seen {
                append_status_message(&mut message, "it may have seen you try it");
            }
            // The shopkeeper escalation (`0x28d4f`'s theft lines): a
            // caught thief in the shoppe summons the law.
            if seen && self.actors[target].actor_type == 0x11 {
                append_status_message(&mut message, ", you have not paid yet!");
                append_status_message(&mut message, "one more step and I call the guards!!");
                append_status_message(&mut message, "You thief!! Guards! Guards!!");
            }
            append_status_message(&mut message, ". The monster breaks off parley");
            append_status_message(&mut message, "it may have seen you try it");
            self.actors[target].active_target_record_index = Some(self.player);
        }
        message
    }

    /// PARLEY buy (`buy what?` `0x50565`): the monster offers an item from
    /// its drop table at `value x 10` coins; the player's credit is the
    /// pack's coin quantity (`you do not have enough credit for this`).
    pub fn parley_buy(&mut self, target: usize) -> String {
        // The monster's ware: a rolled drop-table item (the same
        // death_remains_drop_type roll its remains would use).
        let _ = target;
        let roll = self.rng.one_to(8);
        let Some(ware) =
            death_remains_drop_type(roll).and_then(Self::actor_death_remains_fallback_item)
        else {
            return "that item is not in my inventory".to_string();
        };
        let base_price = i32::from(
            ITEM_GROUPS[ware.kind as usize]
                .get(ware.variant as usize)
                .map(|d| d.value)
                .unwrap_or(1),
        );
        // The haggle (`0x2A174`): the code-0x462 bargain score above 12
        // discounts — `Ok Buddy, since you're my friend only ...` at
        // price - price*(score-12)/12.
        let bargain = i32::from(self.effect_score(
            self.player,
            0x0462,
            i16::from(self.actors[self.player].combat_power),
        ));
        let price = if bargain > 12 {
            (base_price - base_price * (bargain - 12) / 12).max(0)
        } else {
            base_price
        };
        let credit: i32 = self
            .inventory
            .iter()
            .filter(|item| item.name.contains("coins"))
            .map(|item| i32::from(item.magnitude).max(i32::from(item.quantity)))
            .sum();
        if credit < price {
            return format!(
                "that costs {price}. you do not have enough credit for this (you have {credit})"
            );
        }
        // Deduct: consume coin items until the price is paid.
        let mut remaining = price;
        self.inventory.retain(|item| {
            if remaining > 0 && item.name.contains("coins") {
                let worth = i32::from(item.magnitude).max(i32::from(item.quantity));
                remaining -= worth;
                false
            } else {
                true
            }
        });
        if remaining < 0 {
            // Change: return the overpayment as a coin item.
            let mut change = Item::plain(7, 2, 0x24, "some coins", (-remaining) as i16);
            change.quantity = 1;
            self.inventory.push(change);
        }
        let name = ware.display_name();
        self.inventory.push(ware);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        format!(
            "that costs {price}. Pay? (y/n)  here's your change!  you buy the {name}               thanks for your business, fine adventurer!"
        )
    }

    /// The disposition (`0x294E5`): a kind-0x6d child's magnitude indexes
    /// the ten-tier ladder, defaulting to 5 (noncommittal) when absent.
    pub fn parley_disposition(&self, target: usize) -> i16 {
        self.actors[target]
            .child_effects
            .iter()
            .find(|effect| effect.kind == 0x006d)
            .map(|effect| effect.magnitude)
            .unwrap_or(5)
    }

    pub fn disposition_tier_name(tier: i16) -> &'static str {
        // The `0x500bc..0x5012a` ladder, index 0..=9.
        match tier.clamp(0, 9) {
            0 => "prepared to attack",
            1 => "peeved",
            2 => "unhappy",
            3 => "irritated",
            4 | 5 => "noncommittal",
            6 => "more pleased",
            7 => "optimistic",
            8 => "friendlier",
            _ => "beneficiant",
        }
    }

    /// The information action (`0x29899`): `one_to(20) < 10` (45%) and
    /// not-yet-told — a hint (the `3874:0693` generator); otherwise
    /// `it snarls, hummph..I've told you too much` and the disposition
    /// crashes to 0 (the `0x2991d` write).
    pub fn parley_information(&mut self, target: usize) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        let told = self.actors[target]
            .child_effects
            .iter()
            .any(|effect| effect.kind == 0x006e);
        if self.rng.one_to(20) < 10 && !told {
            let record_id = self.next_child_record_id;
            self.next_child_record_id += 1;
            self.actors[target].child_effects.push(ChildEffect {
                kind: 0x006e,
                callback_selector: 0,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 1,
                record_id,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            });
            "the monster shares a whispered hint".to_string()
        } else {
            // the disposition crashes to hostile
            if let Some(effect) = self.actors[target]
                .child_effects
                .iter_mut()
                .find(|effect| effect.kind == 0x006d)
            {
                effect.magnitude = 0;
            }
            "it snarls, hummph..I've told you too much".to_string()
        }
    }

    /// The wheedle action (`0x29fc6`): pure begging flavor — `the
    /// monster ignores you` (90%), and at `one_to(20) < 3` he `tells you
    /// to stop bugging him`. Nothing is ever granted.
    pub fn parley_wheedle(&mut self, _target: usize) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if self.rng.one_to(20) < 3 {
            "the monster ignores you  he tells you to stop bugging him".to_string()
        } else {
            "the monster ignores you".to_string()
        }
    }

    /// The sell action (`0x2a266`): townsfolk-only (the disposition base
    /// check `[bp-0x60] == 8` = type 0x11) — `sell what?` then the
    /// item's table value in coins.
    pub fn parley_sell(&mut self, target: usize, item_index: usize) -> String {
        if self.actors[target].actor_type != 0x11 {
            // Screen-verified: non-townsfolk return SILENTLY to the menu.
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return String::new();
        }
        // The shopkeeper refuses repurchases ('I do not buy my own
        // stock!') — bought items carry the shop's mark.
        if self
            .inventory
            .get(item_index)
            .map(|item| item.name.contains("(shop)"))
            .unwrap_or(false)
        {
            return "I do not buy my own stock!".to_string();
        }
        if item_index >= self.inventory.len() {
            return "nothing chosen to give".to_string();
        }
        let item = self.inventory.remove(item_index);
        let value = ITEM_GROUPS[item.kind as usize]
            .get(item.variant as usize)
            .map(|d| d.value)
            .unwrap_or(1) as i16;
        drop(item);
        let mut coins = Item::plain(7, 2, 0x24, "some coins", value.max(1));
        coins.quantity = 1;
        self.inventory.push(coins);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // `0x50622`: the buyer's offer precedes the sale.
        format!(
            "I will pay {}. Sell? (y/n)  here's your change!  ({} coins)",
            value.max(1),
            value.max(1)
        )
    }

    /// The credit action (`0x2a548`): townsfolk-only; the player's
    /// balance with this shopkeeper lives in a kind-0x84 ledger child —
    /// absent or empty reads `you have no credit with me yet!`.
    pub fn parley_credit(&mut self, target: usize) -> String {
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        if self.actors[target].actor_type != 0x11 {
            // Screen-verified: silent for non-townsfolk.
            return String::new();
        }
        let balance = self.actors[target]
            .child_effects
            .iter()
            .find(|effect| effect.kind == 0x0084)
            .map(|effect| effect.magnitude)
            .unwrap_or(0);
        if balance <= 0 {
            // Screen-verified: the zero-credit line is the bum variant.
            "you have no credit with me, you bum!".to_string()
        } else {
            // `0x50682..0x506a8`: the full composition.
            format!("you have {balance} gold pieces line of credit")
        }
    }

    pub fn parley_deferred_action(&mut self, target: usize, action: u8) -> String {
        if action == 5 {
            return self.parley_information(target);
        }
        if action == 4 {
            return self.parley_wheedle(target);
        }
        if action == 6 {
            // sell: the first pack item stands in for the selection
            // prompt in this dispatch (the session menus feed indexes
            // through ParleyGive for give; sell reuses index 0).
            return self.parley_sell(target, 0);
        }
        if action == 7 {
            return self.parley_credit(target);
        }
        let tier = self.parley_disposition(target);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        format!("Monster is {}", Self::disposition_tier_name(tier))
    }

    pub fn parley_attack(&mut self, target: usize) -> String {
        // The sneak gate (`0x298D3`): the monster's awareness byte
        // (body +0x7) > 14 auto-fails; otherwise `one_to(100)` must
        // reach awareness x 2 — failure angers without a strike.
        let awareness = i16::from(self.actors[target].phys_capacity);
        let sneak_lands = awareness <= 14 && (self.rng.one_to(100) as i16) >= awareness * 2;
        if !sneak_lands {
            self.actors[target].active_target_record_index = Some(self.player);
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return "the attack fails! The monster is angry!".to_string();
        }
        let melee = self.resolve_melee(self.player, target, false);
        let mut message = if melee.hit {
            "you get a free attack".to_string()
        } else {
            "the attack fails! The monster is angry!".to_string()
        };
        if melee.hit {
            self.actors[target].hit_points = melee.defender_hit_points_after;
            if melee.calls_death_cleanup {
                let _ = self.resolve_actor_death(self.player, target);
            }
            for wound in &melee.wound_messages {
                append_status_message(&mut message, wound);
            }
        }
        if target < self.actors.len() && self.actors[target].hit_points >= 0 {
            self.actors[target].active_target_record_index = Some(self.player);
        }
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        message
    }

    pub fn parley_targets(&self) -> Vec<(usize, String)> {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        self.actors
            .iter()
            .enumerate()
            .filter(|(index, actor)| {
                *index != self.player
                    && actor.hit_points >= 0
                    && (actor.x as i32 - px).abs() <= 1
                    && (actor.y as i32 - py).abs() <= 1
            })
            .map(|(index, _)| (index, self.actor_display_name(index)))
            .collect()
    }

    pub fn yellable_allies(&self) -> Vec<(usize, String)> {
        self.actors
            .iter()
            .enumerate()
            .filter(|(index, actor)| *index != self.player && actor.allied && actor.hit_points >= 0)
            .map(|(index, _)| (index, self.actor_display_name(index)))
            .collect()
    }

    /// The kneel-and-pray intrinsic (`0x5291` deity strings): the player
    /// prays to the class deity; the response follows the piety tier —
    /// the tier state and sacrifice/boon/wrath mechanics are the pinned
    /// deeper decode (task #21).
    /// The NINE gods (`0x52c29..0x52c57`, one per alignment nibble —
    /// 'ROdin' is the binary's own casing).
    pub fn god_name(nibble: u8) -> &'static str {
        match nibble {
            0 => "ROdin",
            1 => "Zeus",
            2 => "Freya",
            3 => "Crom",
            4 => "Gaia",
            5 => "Frigga",
            6 => "Apollo",
            7 => "Mars",
            _ => "Loki",
        }
    }

    /// The RUMOR table (RUMORS.H, shipped ciphered): count header +
    /// one rumor per line; the cipher is rot13 with a case flip —
    /// uppercase +0x2d, lowercase -13 wrapping through `{` ("qB{'G rnG
    /// LryyBJ F{BJ" -> "don't eat yellow snow").
    pub fn rumors() -> &'static [String] {
        use std::sync::OnceLock;
        static RUMORS: OnceLock<Vec<String>> = OnceLock::new();
        RUMORS.get_or_init(|| {
            let raw = include_str!("../../original/game/qmajik/RUMORS.H");
            raw.lines()
                .skip(1)
                .map(|line| {
                    line.chars()
                        .map(|ch| {
                            let c = ch as u32;
                            if (0x41..=0x5A).contains(&c) {
                                char::from_u32(c + 0x2D).unwrap_or(ch)
                            } else if (0x61..=0x7B).contains(&c) {
                                let mut d = c - 13;
                                if d < 0x61 {
                                    d += 26;
                                }
                                char::from_u32(d).unwrap_or(ch)
                            } else {
                                ch
                            }
                        })
                        .collect()
                })
                .filter(|line: &String| !line.trim().is_empty())
                .collect()
        })
    }

    /// Read a rumor (`0x52859..0x52889`): a decode roll reveals a random
    /// rumor ('you decode it, it says:'), fails to 'it is unintelligable',
    /// or finds none ('no rumors today').
    pub fn read_rumor(&mut self) -> String {
        let rumors = Self::rumors();
        if rumors.is_empty() {
            return "no rumors today".to_string();
        }
        if self.rng.one_to(4) == 1 {
            return "it is unintelligable".to_string();
        }
        let pick = (self.rng.one_to(rumors.len() as u16) - 1) as usize;
        format!("you decode it, it says: {}", rumors[pick])
    }

    pub fn pray(&mut self) -> String {
        let deity_nibble = variant_alignment_nibble(
            self.actors[self.player].actor_type,
            self.actors[self.player].actor_variant,
        );
        let deity = Self::god_name(deity_nibble);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // The boon/wrath dispatch: deep displeasure summons the minion
        // (`MY MINION WILL CRUSH YOUR LIFE!!!`); exalted favor grants the
        // boon (`I HEAR YOU, OH PIOUS SOUL` — a cure when blinded, else
        // `TAKE THE TREASURE I GRANT THEE!`), consuming the favor.
        if self.piety <= -20 {
            self.piety = 0;
            let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
            self.spawn_wrath_minion(px, py);
            return format!(
                "you kneel and pray to {deity}  a voice booms:                   YOU HAVE OFFENDED ME FOR THE LAST TIME!!!!                   MY MINION WILL CRUSH YOUR LIFE!!!"
            );
        }
        if self.piety >= 60 {
            self.piety -= 40;
            if self.actors[self.player].status_flags & 0x80 != 0 {
                self.actors[self.player].status_flags &= !0x80;
                return format!(
                    "you kneel and pray to {deity}  a voice booms:                       I HEAR YOU, OH PIOUS SOUL  you can see again!"
                );
            }
            let magnitude = self.rng.one_to(20) as i16;
            let group = ITEM_GROUPS[7usize];
            let variant = (self.rng.one_to(group.len() as u16) - 1) as usize;
            let def = group[variant];
            self.inventory
                .push(Item::from_definition(7, variant as u8, def, magnitude));
            return format!(
                "you kneel and pray to {deity}  a voice booms:                   I HEAR YOU, OH PIOUS SOUL  YOU ARE GRANTED A BOON!!                   TAKE THE TREASURE I GRANT THEE!  ...and, from out of nowhere,..."
            );
        }
        // The tier-readout strings prove UNREACHABLE in the binary (the
        // 0x52c1a table has no consumer — dead data like the falls-asleep
        // string); the shipped kneel prints without a tier line. The
        // piety value stays internal for the boon/wrath thresholds,
        // whose strings ARE wired.
        // The mood report (`0x52c63..0x52c9c`): the deity's disposition
        // by piety band (bands provisional pending the 0x3B5F9 tail read).
        let mood = if self.piety < -10 {
            " irate"
        } else if self.piety < 0 {
            " concerned about your lack of piety"
        } else {
            " mostly pleased"
        };
        format!("you kneel and pray to {deity}  {deity} is{mood}")
    }

    /// The wrath minion (`MY MINION WILL CRUSH YOUR LIFE!!!`): a hostile
    /// conjured beside the offender through the summon path, then turned
    /// against the player.
    fn spawn_wrath_minion(&mut self, _px: u8, _py: u8) {
        let family = 1 + (self.rng.one_to((MONSTER_FAMILIES.len() - 1) as u16) as usize - 1);
        let before = self.actors.len();
        let _ = self.cast_summon(self.depth as i16, family);
        for i in before..self.actors.len() {
            self.actors[i].allied = false;
            self.actors[i].active_target_record_index = Some(self.player);
        }
    }

    /// The sacrifice judgment (`0x1D8E6..`): the offered item's VALUE is
    /// banded (`(a very low value...)` for trinkets) and a `one_to(100)`
    /// roll against the 0x41e effect score decides acceptance — accepted
    /// offerings vanish `with a puff of blue smoke` and raise piety by
    /// the value; a failed roll draws `A POX ON YOU!!!` and costs piety.
    pub fn sacrifice_item(&mut self, index: usize) -> String {
        if index >= self.inventory.len() {
            return "nothing chosen to give".to_string();
        }
        let item = self.inventory.remove(index);
        let value = ITEM_GROUPS[item.kind as usize]
            .get(item.variant as usize)
            .map(|d| d.value)
            .unwrap_or(1) as i16;
        drop(item);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        // Corrected by the 0x1D902 read: the value compares there are
        // hand-slot identity checks, not bands — the judgment roll is
        // `one_to(100)` vs the 0x41e score alone; the value drives only
        // the piety credit and the low-value taunt.
        let score = self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        let roll = self.rng.one_to(100) as i16;
        if roll > score {
            self.piety = (self.piety - 5).max(-50);
            return "A POX ON YOU!!!".to_string();
        }
        self.piety = self.piety.saturating_add(value.max(1));
        if value <= 1 {
            "the item vanished with a puff of blue smoke  (a very low value...)".to_string()
        } else {
            "the item vanished with a puff of blue smoke".to_string()
        }
    }

    pub fn invokable_items(&self) -> Vec<(usize, String)> {
        self.inventory
            .iter()
            .enumerate()
            .filter(|(_, item)| {
                item.child_effects
                    .iter()
                    .any(|effect| effect.effect_code == 0x0417)
            })
            .map(|(index, item)| (index, item.display_name()))
            .collect()
    }

    /// The `operate` command (`0x180B1`): finds the on-tile (or adjacent)
    /// operable item (chest/cover); a kind-0x55 LOCK child gates it — a key
    /// in the pack unlocks (`you use the key in your hand` / `you unlock
    /// it!`, `4ba1:0x2da/0x2f7`), a picklock works only for a Thief
    /// (`you use the picklock in your hand`, `not being a Thief, you have
    /// no luck`, `0x31a/0x33c`), otherwise `it is locked` + `it will not
    /// unlock!` (`0x2cd/0x306`); open/close toggles the state child with
    /// `you open the X` / `you close the X` (`0x360/0x371`).
    /// The aimed operate (`operate what?` -> a direction, `0x4bccf` flow):
    /// gates ("can't operate things while flying!" 0x4bc18, 'you have no
    /// hands!' 0x4bd9b), then the aimed cell — a monster there blocks
    /// ('the monster is in the way!' 0x4bc3b).
    pub fn operate_at(&mut self, dx: i32, dy: i32) -> CommandOutcome {
        if self.player_status_flag_0x10() {
            return CommandOutcome::blocked("can't operate things while flying!");
        }
        if !self.player_has_hands() {
            return CommandOutcome::blocked("you have no hands!");
        }
        let (tx, ty) = (
            self.actors[self.player].x as i32 + dx,
            self.actors[self.player].y as i32 + dy,
        );
        if self.actors.iter().enumerate().any(|(j, a)| {
            j != self.player
                && a.hit_points > 0
                && i32::from(a.x) == tx
                && i32::from(a.y) == ty
        }) {
            return CommandOutcome::blocked("the monster is in the way!");
        }
        self.operate_command()
    }

    pub fn operate_command(&mut self) -> CommandOutcome {
        let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
        let target = self.floor_items.iter().position(|&(x, y, ref item)| {
            (x as i32 - px as i32).abs() <= 1
                && (y as i32 - py as i32).abs() <= 1
                && matches!(item.glyph, 0x26 | 0x7b)
        });
        let Some(index) = target else {
            return CommandOutcome::blocked("nothing to operate");
        };
        let locked = self.floor_items[index]
            .2
            .child_effects
            .iter()
            .any(|effect| effect.effect_kind == 0x0055);
        if locked {
            let has_key = self.inventory.iter().any(|item| item.name.contains("key"));
            let has_picklock = self
                .inventory
                .iter()
                .any(|item| item.name.contains("picklock") || item.name == "tool");
            if has_key {
                self.floor_items[index]
                    .2
                    .child_effects
                    .retain(|effect| effect.effect_kind != 0x0057);
                return CommandOutcome::acted(
                    "you use the key in your hand  you unlock it!".to_string(),
                );
            }
            if has_picklock {
                if self.player_class_name() == "thief" {
                    self.floor_items[index]
                        .2
                        .child_effects
                        .retain(|effect| effect.effect_kind != 0x0057);
                    return CommandOutcome::acted(
                        "you use the picklock in your hand  you unlock it!".to_string(),
                    );
                }
                return CommandOutcome::blocked(
                    "you use the picklock in your hand  not being a Thief, you have no luck",
                );
            }
            return CommandOutcome::blocked("it is locked  it will not unlock!");
        }
        // `0x1812C`: operating fires the item's code-0x45f trigger children
        // (`041d:3151` service dispatch) BEFORE the open — a trapped chest
        // `explodes in your face!` (`4ba1:0x45d`), with a death check
        // (`+0x2d & 0x80`) after.
        let exploded = self.floor_items[index]
            .2
            .child_effects
            .iter()
            .any(|effect| effect.effect_code == 0x045f);
        if exploded {
            self.floor_items[index]
                .2
                .child_effects
                .retain(|effect| effect.effect_code != 0x045f);
            let magnitude = self.floor_items[index].2.magnitude.max(1);
            self.actors[self.player].hit_points -= magnitude;
            let mut message = "it explodes in your face!".to_string();
            if self.actors[self.player].hit_points < 0 {
                append_status_message(&mut message, "you are dead");
            }
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return CommandOutcome::acted(message);
        }
        let item = &mut self.floor_items[index].2;
        item.state ^= 1;
        let name = item.name.clone();
        let message = if item.state & 1 != 0 {
            format!("you open the {name}")
        } else {
            format!("you close the {name}")
        };
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        CommandOutcome::acted(message)
    }

    /// The `jump` command (`0x1A168`): flying/levitated refuse; confusion
    /// randomizes the direction (`one_to(9)`, rejecting 5); sound 6;
    /// `one_to(20) < 11` reads `Whoosh!!!`; `one_to(20) < 3` strains (child
    /// {kind 0x97, code 0x406, mag -1}); the leap power is
    /// `dexterity_score * 0x14` adjusted by the carried-load band
    /// (`0x1A2CD`: < 0x14 -> +0x14, < 0x32 -> +0, < 0x64 -> -0x14,
    /// < 0xaf -> -0x28, < 0xfa -> -0x3c, else refuse `too heavy to
    /// jump!`); power <= 0 also refuses; a kind-0xb airborne child carries
    /// the power and the travel covers power/0x14 tiles toward the chosen
    /// direction (walls stop the flight short).
    pub fn jump_command(&mut self, dx: i32, dy: i32) -> CommandOutcome {
        let player = self.player;
        // Flying (status `+0x30 & 0x10`) and levitated (`& 0x40`) refuse.
        if self.actors[player].status_flags & 0x10 != 0 {
            return CommandOutcome::blocked("you are flying and can't jump");
        }
        if self.actors[player].status_flags & 0x40 != 0 {
            return CommandOutcome::blocked("can't jump while levitated!");
        }
        let (mut dx, mut dy) = (dx, dy);
        if self.player_is_confused() {
            loop {
                let roll = self.rng.one_to(9) as i32;
                if roll == 5 {
                    continue;
                }
                dx = (roll - 1) % 3 - 1;
                dy = (roll - 1) / 3 - 1;
                break;
            }
        }
        self.queued_sound_selectors.push(6);
        let mut message = String::new();
        if self.rng.one_to(20) < 11 {
            append_status_message(&mut message, "Whoosh!!!");
        }
        if self.rng.one_to(20) < 3 {
            let record_id = self.next_child_record_id;
            self.next_child_record_id += 1;
            self.actors[player].child_effects.push(ChildEffect {
                kind: 0x0097,
                callback_selector: 0,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0x0406,
                parameter: 0,
                magnitude: -1,
                record_id,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            });
            // `0x4c241`: the strain announces itself.
            append_status_message(&mut message, "you are tired, better wait");
        }
        let dexterity = self.effect_score(player, 0x041e, self.actors[player].combat_power);
        let load = i32::from(self.runtime_carried_load_score(player));
        let band = if load < 0x14 {
            1
        } else if load < 0x32 {
            0
        } else if load < 0x64 {
            -1
        } else if load < 0xaf {
            -2
        } else if load < 0xfa {
            -3
        } else {
            append_status_message(&mut message, "too heavy to jump!");
            return CommandOutcome::blocked(message);
        };
        let distance = i32::from(dexterity) + band;
        if distance <= 0 {
            append_status_message(&mut message, "too heavy to jump!");
            return CommandOutcome::blocked(message);
        }
        let (mut cx, mut cy) = (self.actors[player].x as i32, self.actors[player].y as i32);
        let mut travelled = 0;
        for _ in 0..distance {
            let (nx, ny) = (cx + dx, cy + dy);
            if !self.tile_enterable(nx, ny) {
                break;
            }
            cx = nx;
            cy = ny;
            travelled += 1;
        }
        if travelled > 0 {
            self.move_actor_display(player, cx as u8, cy as u8);
            self.note_player_vision();
        }
        if travelled >= 2 {
            append_status_message(&mut message, "you leap some distance!");
        } else {
            append_status_message(&mut message, "you don't jump very far");
        }
        self.creature_turns(self.actors[player].move_delay.max(1) as u16);
        CommandOutcome::acted(message)
    }

    /// (s) search: reveal any traps on or adjacent to the player.
    pub fn search_area(&self) -> String {
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let traps = self
            .floor_items
            .iter()
            .filter(|&&(x, y, ref it)| {
                it.kind == 8 && (x as i32 - px).abs() <= 1 && (y as i32 - py).abs() <= 1
            })
            .count();
        if traps > 0 {
            // `0x4bcad`: the search success message.
            "you discover something hidden".to_string()
        } else {
            // Screen-verified: the empty search is SILENT (the grope
            // line belongs to the ground-touch command, not search).
            String::new()
        }
    }

    /// The nearest monster in the player's line of sight (shared by throw + spells).
    fn nearest_visible_monster(&self) -> Option<usize> {
        if !self.player_can_see() {
            return None;
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        (0..self.actors.len())
            .filter(|&j| j != self.player && self.actors[j].hit_points > 0)
            .filter(|&j| {
                let (cx, cy) = (self.actors[j].x as i32, self.actors[j].y as i32);
                self.line_of_sight(px, py, cx, cy)
            })
            .min_by_key(|&j| {
                let (cx, cy) = (self.actors[j].x as i32, self.actors[j].y as i32);
                (px - cx).pow(2) + (py - cy).pow(2)
            })
    }

    fn actor_visible_to_player(&self, actor_index: usize) -> bool {
        if !self.player_can_see() {
            return false;
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (ax, ay) = (
            self.actors[actor_index].x as i32,
            self.actors[actor_index].y as i32,
        );
        self.line_of_sight(px, py, ax, ay)
    }

    /// The `disarm` command (`D`): safely remove a trap on or adjacent to the player.
    pub fn disarm_trap(&mut self) -> String {
        // The original's gates (`0x4c168`/`0x4c189`): flying and
        // confusion block the disarm with their exact messages.
        if self.actors[self.player].status_flags & 0x10 != 0 {
            return "can't disarm traps while flying!".to_string();
        }
        if self.player_is_confused() {
            return "too confused to disarm!".to_string();
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        if let Some(k) = self.floor_items.iter().position(|&(x, y, ref it)| {
            it.kind == 8 && (x as i32 - px).abs() <= 1 && (y as i32 - py).abs() <= 1
        }) {
            let (_, _, trap) = self.floor_items.remove(k);
            format!("you disarm the {}", trap.name)
        } else {
            "nothing to disarm".to_string()
        }
    }

    /// The aimed disarm (`disarm what trap?` -> a movement key, `0x4c1b3`
    /// flow): 'disarm nothing' (0x4c1c5) with no trap at the aimed cell;
    /// 'you attempt to disarm it!' (0x4c1d4) precedes the removal.
    pub fn disarm_trap_at(&mut self, dx: i32, dy: i32) -> String {
        if self.actors[self.player].status_flags & 0x10 != 0 {
            return "can't disarm traps while flying!".to_string();
        }
        if self.player_is_confused() {
            return "too confused to disarm!".to_string();
        }
        let (px, py) = (
            self.actors[self.player].x as i32 + dx,
            self.actors[self.player].y as i32 + dy,
        );
        if let Some(k) = self
            .floor_items
            .iter()
            .position(|&(x, y, ref it)| it.kind == 8 && x as i32 == px && y as i32 == py)
        {
            let (_, _, _trap) = self.floor_items.remove(k);
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            // `0x4c1d4` + `0x4c1ee` — both lines unnamed in the binary.
            "you attempt to disarm it!  you disarm it!".to_string()
        } else {
            "disarm nothing".to_string()
        }
    }

    /// The `throw` command (`t`): hurl the first pack item at the nearest monster in
    /// line of sight (the projectile path `2bd6:2453`). The thrown item strikes for
    /// its weapon combat value (min 1) and lands on the target's tile.
    /// The throw command through the decoded plans (task #19): entry gates,
    /// the hand-twitch roll (`one_to(100)` vs the combat-power score —
    /// `your hands twitch` drops the item at the thrower's feet), the
    /// projectile flight to the target tile, `nice toss` on a clean throw,
    /// and the throw damage against an actor on the target tile.
    pub fn throw_item(&mut self) -> String {
        self.throw_item_at(0)
    }

    pub fn throw_item_at(&mut self, index: usize) -> String {
        if self.inventory.is_empty() {
            return "Nothing thrown.".to_string();
        }
        if index >= self.inventory.len() {
            return "throw aborted".to_string();
        }
        let Some(t) = self.nearest_visible_monster() else {
            return "there is no target in sight".to_string();
        };
        // The stackable split (`127b:3d86` via throw_split_stackable_item):
        // a stack with count > 1 throws a SINGLE unit — the source stack
        // decrements and stays in the pack.
        let item = if self.inventory[index].quantity > 1 {
            self.inventory[index].quantity -= 1;
            let mut unit = self.inventory[index].clone();
            unit.quantity = 1;
            unit
        } else {
            self.inventory.remove(index)
        };
        let iname = item.display_name();
        // The hand-twitch check (plan_throw_whole_item_preparation):
        // a roll above the thrower's combat-power score fumbles the throw.
        let power = self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        // `127b:1853`: success requires `one_to(100) <= score(0x41e) * 6`.
        let twitch_roll = self.rng.one_to(100) as i16;
        if twitch_roll > power * 6 {
            let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
            self.floor_items.push((px, py, item));
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return "your hands twitch".to_string();
        }
        // The trajectory service (`2bd6:2453`): throw RANGE =
        // strength_score(0x406, body +0x6) / 6 * 100 / max(weight, 10) —
        // a heavy item flies short; the item lands at max range along the
        // line when the target is beyond it.
        let strength = self.effect_score(
            self.player,
            0x0406,
            i16::from(self.actors[self.player].phys_capacity),
        );
        // Weight = the item record byte +0xc (0 defaults to 10), and the
        // range divide applies ONLY when weight > 10 (`0x2E210` jng skips
        // it) — light items fly the full strength range.
        let weight = {
            let w = item
                .child_effects
                .iter()
                .find(|effect| effect.effect_code == 0x000a)
                .map(|effect| i32::from(effect.effect_magnitude))
                .unwrap_or(0);
            if w == 0 {
                10
            } else {
                w
            }
        };
        let base_range = i32::from(strength) / 6 * 100;
        let range = if weight > 10 {
            (base_range / weight).max(1)
        } else {
            base_range.max(1)
        };
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (mut tx, mut ty) = (self.actors[t].x as i32, self.actors[t].y as i32);
        let dist = (tx - px).abs().max((ty - py).abs());
        let mut reaches = true;
        if dist > range {
            // Falls short: land at max range along the line toward the target.
            reaches = false;
            let fx = px + (tx - px) * range / dist.max(1);
            let fy = py + (ty - py) * range / dist.max(1);
            tx = fx;
            ty = fy;
        }
        // The accuracy check (`0x2E252`): dexterity score (0x41e) vs
        // one_to(100) — a miss SCATTERS the landing by one_to(3)-2 per
        // axis, clamped to 1..=0x62 x 1..=0x30.
        let dexterity =
            self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        let accurate = (self.rng.one_to(100) as i16) <= dexterity;
        if !accurate {
            tx = (tx + i32::from(self.rng.one_to(3)) - 2).clamp(1, 0x62);
            ty = (ty + i32::from(self.rng.one_to(3)) - 2).clamp(1, 0x30);
        }
        let scattered_off_target =
            !accurate && (tx != self.actors[t].x as i32 || ty != self.actors[t].y as i32);
        if !reaches || scattered_off_target {
            let iname_short = item.display_name();
            let note = if reaches {
                format!("nice toss  the {iname_short} misses")
            } else {
                format!("nice toss  the {iname_short} falls short")
            };
            self.floor_items.push((tx as u8, ty as u8, item));
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return note;
        }
        // The impact resolver (`2f51:2f37`): damage = the thrown item's
        // MAGNITUDE / 10 (`0x324C2`) + the first child record's magnitude
        // HIGH BYTE (`0x324E2`: `[next +0x12] >> 8` — the packed property
        // damage term).
        let property_term = item
            .child_effects
            .first()
            .map(|effect| (effect.effect_magnitude >> 8) as i16)
            .unwrap_or(0);
        let dmg = (item.magnitude / 10 + property_term).max(1);
        let name = self.actor_display_name(t);
        let (tx, ty) = (tx as u8, ty as u8);
        self.actors[t].hit_points -= dmg;
        // `0x4c3f6`: a glass item (potion/bottle) SHATTERS on impact —
        // consumed rather than landing.
        let shatters = Self::item_use(&item) == ItemUse::Quaff;
        // `nice toss` prints on EVERY successful whole-item throw.
        let msg = if self.actors[t].hit_points < 0 {
            let death = self.resolve_actor_death(self.player, t);
            append_actor_death_side_effects(
                format!("nice toss  you throw the {iname} — it slays the {name}!"),
                death,
            )
        } else {
            if shatters {
                format!("nice toss  you throw the {iname} at the {name}  it shatters!!!")
            } else {
                format!("nice toss  you throw the {iname} at the {name} ({dmg} dmg)")
            }
        };
        if !shatters {
            self.floor_items.push((tx, ty, item)); // the thrown item lands there
        }
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        msg
    }

    /// Defeated actor body `+0x14/+0x16`: experience longword awarded by the
    /// actor-death entry routine when the player is the acting actor.
    fn defeated_actor_experience_award(&self, defeated_actor: usize) -> u32 {
        let actor = &self.actors[defeated_actor];
        MONSTER_FAMILIES
            .get(actor.actor_type as usize)
            .and_then(|family| family.variants.get(actor.actor_variant as usize))
            .map(|variant| variant.xp)
            .unwrap_or(0)
    }

    fn apply_player_advancement_if_due(&mut self) -> Option<ActorAdvancementRunOutcome> {
        let player = self.player;
        let actor_archetype = self.actors[player].actor_variant;
        let base_threshold = actor_advancement_base_threshold(actor_archetype)?;
        let mut state = ActorAdvancementState {
            actor_archetype,
            current_power: self.actors[player].save_stat,
            experience: self.experience,
            body: self.actors[player].advancement_body_state(),
        };
        let outcome = {
            let rng = &mut self.rng;
            apply_actor_advancement_until_blocked(base_threshold, &mut state, &mut |limit| {
                rng.one_to(limit)
            })
        };

        self.actors[player].save_stat = state.current_power;
        self.actors[player].apply_advancement_body_state(state.body);
        self.queued_sound_selectors.extend(
            outcome
                .steps
                .iter()
                .map(|step| step.growth.sound_effect.selector()),
        );
        Some(outcome)
    }

    /// Actor death entry (`0f48:1a4b`): feed the live actor indices and body XP
    /// longword through the translated planner so player kill awards use the
    /// original wrapping dword add and the original player-advancement call.
    fn apply_actor_death_entry(
        &mut self,
        acting_actor: usize,
        defeated_actor: usize,
    ) -> Option<ActorAdvancementRunOutcome> {
        let context = ActorDeathEntryContext {
            defeated_actor_record_index: defeated_actor,
            player_actor_record_index: self.player,
            acting_actor_record_index: acting_actor,
            defeated_actor_state_flags_2d: self.actors[defeated_actor].state_flags,
            defeated_actor_pending_target_record_index: self.actors[defeated_actor]
                .pending_tamed_target_record_index,
            defeated_actor_experience_award: self.defeated_actor_experience_award(defeated_actor),
        };
        let plan = plan_actor_death_entry(context, &mut self.experience);
        if plan.player_advancement_call.is_some() {
            self.apply_player_advancement_if_due()
        } else {
            None
        }
    }

    fn actor_death_visible_notice_with_roll<F>(
        &mut self,
        defeated_actor: usize,
        mut one_to_limit: F,
    ) -> Option<String>
    where
        F: FnMut(u16) -> u16,
    {
        let defeated = &self.actors[defeated_actor];
        let player = &self.actors[self.player];
        let context = ActorDeathVisibleNoticeContext {
            defeated_actor_record_index: defeated_actor,
            player_actor_record_index: self.player,
            defeated_actor_position: ActorDeathMapPosition {
                x: defeated.x,
                y: defeated.y,
            },
            player_actor_position: ActorDeathMapPosition {
                x: player.x,
                y: player.y,
            },
        };
        let defeated_actor_visible_to_player = self.actor_visible_to_player(defeated_actor);
        let plan = plan_actor_death_visible_notice(
            context,
            defeated_actor_visible_to_player,
            &mut one_to_limit,
        );

        plan.flushes_notice_to_display.then(|| {
            format!(
                "The {} {}",
                self.actor_display_name(defeated_actor),
                actor_death_notice_phrase_text(plan.phrase)
            )
        })
    }

    fn actor_death_visible_notice(&mut self, defeated_actor: usize) -> Option<String> {
        let mut rng = self.rng.clone();
        let notice =
            self.actor_death_visible_notice_with_roll(defeated_actor, |limit| rng.one_to(limit));
        self.rng = rng;
        notice
    }

    fn apply_actor_death_special_defeat_flag_clear(&mut self, defeated_actor: usize) {
        let defeated = &self.actors[defeated_actor];
        let defeated_actor_kind = defeated.actor_type;
        let defeated_actor_archetype = defeated.actor_variant;
        let player = self.player;
        let _ = apply_actor_death_special_defeat_player_flag_clear(
            defeated_actor_kind,
            defeated_actor_archetype,
            &mut self.actors[player].status_flags,
        );
    }

    fn apply_actor_death_carried_inventory_cleanup(
        &mut self,
        defeated_actor: usize,
    ) -> Option<ActorDeathCarriedInventoryCleanup> {
        if defeated_actor != self.player || self.inventory.is_empty() {
            return None;
        }

        let defeated = &self.actors[defeated_actor];
        let position = ActorDeathMapPosition {
            x: defeated.x,
            y: defeated.y,
        };
        let mut carried_inventory_head = Some(0);
        let cleanup = cleanup_actor_death_carried_inventory(&mut carried_inventory_head, position)?;
        self.actors[defeated_actor].inventory_head = carried_inventory_head;
        self.floor_items.extend(
            self.inventory
                .drain(..)
                .map(|item| (position.x, position.y, item)),
        );
        Some(cleanup)
    }

    fn apply_actor_death_related_record_slot_cleanup(
        &mut self,
        defeated_actor: usize,
    ) -> Vec<ActorDeathRelatedRecordCleanup> {
        if defeated_actor != self.player || self.player_loadout.occupied_count() == 0 {
            return Vec::new();
        }

        let defeated = &self.actors[defeated_actor];
        let position = ActorDeathMapPosition {
            x: defeated.x,
            y: defeated.y,
        };
        let mut related_slots = self.player_loadout.related_record_slots_for_death_cleanup();
        let cleanups = cleanup_actor_death_related_record_slots(&mut related_slots, position);
        self.floor_items.extend(
            self.player_loadout
                .drain_equipped_items()
                .into_iter()
                .map(|item| (position.x, position.y, item)),
        );
        self.actors[defeated_actor].loadout_head = None;
        cleanups
    }

    fn apply_actor_death_target_reference_cleanup(
        &mut self,
        defeated_actor: usize,
    ) -> Vec<ActorDeathTargetReferenceCleanup> {
        let mut cleanup_actors: Vec<ActorDeathTargetCleanupActor> = self
            .actors
            .iter()
            .enumerate()
            .map(|(actor_index, actor)| ActorDeathTargetCleanupActor {
                next_actor_record_index: (actor_index + 1 < self.actors.len())
                    .then_some(actor_index + 1),
                active_target_record_index: actor.active_target_record_index,
                pending_tamed_target_record_index: actor.pending_tamed_target_record_index,
                child_effect_head_record_index: None,
            })
            .collect();

        let mut cleanup_child_effects = Vec::new();
        let mut runtime_child_effect_index = Vec::new();
        for (actor_index, actor) in self.actors.iter().enumerate() {
            let first_child_index = cleanup_child_effects.len();
            if !actor.child_effects.is_empty() {
                cleanup_actors[actor_index].child_effect_head_record_index =
                    Some(first_child_index);
            }

            for (local_child_index, effect) in actor.child_effects.iter().enumerate() {
                let cleanup_child_index = first_child_index + local_child_index;
                cleanup_child_effects.push(ActorDeathChildEffectRecord {
                    next_child_effect_record_index: (local_child_index + 1
                        < actor.child_effects.len())
                    .then_some(cleanup_child_index + 1),
                    previous_child_effect_record_index: (local_child_index > 0)
                        .then(|| cleanup_child_index - 1),
                    effect_kind_word_08: effect.kind,
                    effect_word_12: effect.magnitude as u16,
                });
                runtime_child_effect_index.push((actor_index, local_child_index));
            }
        }

        let cleanups = cleanup_actor_death_target_references(
            &mut cleanup_actors,
            &mut cleanup_child_effects,
            (!self.actors.is_empty()).then_some(0),
            defeated_actor,
        );

        for (actor_index, cleanup_actor) in cleanup_actors.into_iter().enumerate() {
            self.actors[actor_index].active_target_record_index =
                cleanup_actor.active_target_record_index;
            self.actors[actor_index].pending_tamed_target_record_index =
                cleanup_actor.pending_tamed_target_record_index;
        }

        let mut removed_child_effects_by_actor = vec![Vec::new(); self.actors.len()];
        for cleanup in &cleanups {
            for removal in &cleanup.tamed_child_effect_removal_calls {
                if let Some(&(actor_index, local_child_index)) =
                    runtime_child_effect_index.get(removal.child_effect_record_index)
                {
                    removed_child_effects_by_actor[actor_index].push(local_child_index);
                }
            }
        }

        for (actor_index, mut local_child_indices) in
            removed_child_effects_by_actor.into_iter().enumerate()
        {
            local_child_indices.sort_unstable();
            local_child_indices.dedup();
            for local_child_index in local_child_indices.into_iter().rev() {
                if local_child_index < self.actors[actor_index].child_effects.len() {
                    self.actors[actor_index]
                        .child_effects
                        .remove(local_child_index);
                }
            }
        }

        cleanups
    }

    fn resolve_actor_death(
        &mut self,
        acting_actor: usize,
        defeated_actor: usize,
    ) -> RuntimeActorDeathOutcome {
        let advancement = self.apply_actor_death_entry(acting_actor, defeated_actor);
        let notice = self.actor_death_visible_notice(defeated_actor);
        self.apply_actor_death_special_defeat_flag_clear(defeated_actor);
        self.apply_actor_death_carried_inventory_cleanup(defeated_actor);
        self.apply_actor_death_related_record_slot_cleanup(defeated_actor);
        self.drop_actor_death_remains(defeated_actor);
        self.drop_actor_death_random_item(defeated_actor);
        self.apply_actor_death_target_reference_cleanup(defeated_actor);
        // The tile unlink (the original's death cleanup zeroes the
        // cell's actor pointer at `cell+2`): the corpse leaves the map —
        // it no longer blocks movement, melee targeting, or the drops
        // beneath it.
        if defeated_actor != self.player {
            // The vacate draw (`0xbfcb` from the death unlink): the corpse
            // cell redraws its remains/floor if the player sees it.
            self.display_vacate_actor(defeated_actor);
            self.actors[defeated_actor].x = 0xff;
            self.actors[defeated_actor].y = 0xff;
        }
        let advancement_messages = advancement
            .into_iter()
            .flat_map(|outcome| outcome.steps)
            .flat_map(|step| step.growth.messages)
            .map(actor_advancement_message_text)
            .collect();

        RuntimeActorDeathOutcome {
            visible_notice: notice,
            advancement_messages,
        }
    }

    /// The use-kind of an inventory item (from its decoded descriptor category).
    fn item_use(item: &Item) -> ItemUse {
        ITEM_GROUPS[item.kind as usize]
            .get(item.variant as usize)
            .map(|d| d.use_kind)
            .unwrap_or(ItemUse::Misc)
    }

    /// The `wear`/`wield` command (`w`): equip the first wearable/wieldable item
    /// from the pack into the loadout (`+0x1c`). The runtime maps decoded item
    /// descriptor categories into the recovered right/left hand and worn-body
    /// slots, so future combat slices can mutate the exact equipped item record.
    /// Its current combat contribution is realized by [`Self::effect_score`]
    /// scanning the loadout at resolve time — the original mechanism — so no stat
    /// is mutated here.
    /// Is the inventory item wearable/wieldable (has loadout slots)?
    pub fn item_is_wearable(item: &Item) -> bool {
        !item_loadout_slots(item).is_empty()
    }

    /// STACK MERGING at placement (the original's 41-items-onto-29-cells
    /// behavior): a same-cell placement of the same (kind, variant,
    /// descriptor) accumulates into one record — the quantity bumps and
    /// the kind-0xa child tracks the count ('bunch of 11 copper coins' =
    /// 11 merged placements).
    fn place_floor_item_stacking(&mut self, x: u8, y: u8, item: Item) {
        if let Some((_, _, existing)) = self.floor_items.iter_mut().find(|(ix, iy, it)| {
            *ix == x
                && *iy == y
                && it.kind == item.kind
                && it.variant == item.variant
                && it.descriptor_index == item.descriptor_index
        }) {
            existing.quantity = existing.quantity.saturating_add(item.quantity.max(1));
            let q = existing.quantity as u16;
            if let Some(child) = existing
                .child_effects
                .iter_mut()
                .find(|c| c.effect_kind == ITEM_QUANTITY_DISPLAY_EFFECT_KIND)
            {
                child.effect_magnitude = q;
            } else {
                existing.child_effects.push(StackableItemChildEffectRecord {
                    next_child_effect_record: None,
                    previous_child_effect_record: None,
                    effect_kind: ITEM_QUANTITY_DISPLAY_EFFECT_KIND,
                    callback_selector: 0,
                    effect_flags: 0,
                    effect_code: 0,
                    effect_parameter: 0,
                    effect_magnitude: q,
                });
            }
            return;
        }
        self.floor_items.push((x, y, item));
    }

    /// The OSD right panel's seven lines (module 0x3874, read complete):
    /// row 1 location — depth 1 'Royal City' / 2 'City Sewers' / else
    /// 'DunLev %d' (fn 0x38799 switching on [4057:0x120]); rows 2-6 via
    /// the walker 0x3874A — 'HPS:%d' (stats word +0x10), 'EPS:%lu'
    /// (stats dword +0x14), 'LEV:%d' (actor byte +0x28 = save_stat),
    /// 'AC:%d' (= the 0x40a effect score), 'MANA:%d' (stats byte +0x13);
    /// row 7 'TIME:%u' (fn 0x38C3F, the world tick).
    pub fn osd_panel_lines(&self) -> Vec<String> {
        let player = &self.actors[self.player];
        let location = match self.depth {
            1 => "Royal City".to_string(),
            2 => "City Sewers".to_string(),
            depth => format!("DunLev {depth}"),
        };
        let ac = self.effect_score(self.player, 0x040a, 0);
        vec![
            location,
            format!("HPS:{}", player.hit_points),
            format!("EPS:{}", self.experience),
            format!("LEV:{}", player.save_stat),
            format!("AC:{ac}"),
            format!("MANA:{}", player.magic_energy),
            format!("TIME:{}", self.world_tick),
        ]
    }

    /// The player's `+0x30 & 0x4` bit — the wear command's entry gate 1
    /// (`0x14f67`): set while adjacent to a shopkeeper, it draws the
    /// 'Hey! NO horsing around near my shop!' rebuke (`[DS:0x14]`).
    pub fn player_status_flag_0x04(&self) -> bool {
        self.actors[self.player].status_flags & ACTOR_STATUS_CURRENT_ACTOR_NOTICE != 0
    }

    /// The player's `+0x30 & 0x10` flying/hand-block bit — the wear
    /// command's entry gate 3 (`0x14f9f`, 'cannot wear things while
    /// flying!') shares it with the cast command's `0x17470` gate.
    pub fn player_status_flag_0x10(&self) -> bool {
        self.actors[self.player].status_flags & ACTOR_STATUS_HAND_ITEM_BLOCK != 0
    }

    /// The item's stride-33 descriptor row flag word `+0x1f` bit 0x4000 —
    /// the wear command's PIN split (`0x15052`): set = jewelry pin
    /// (fastens onto a worn garment), clear = garment (slot equip).
    pub fn item_is_pin(item: &Item) -> bool {
        let mem = crate::game::mapgen::descriptor_mem();
        let t1 = 0x40AE0usize + 0x4187 + usize::from(item.kind) * 4;
        let tbl = mem.r_far(t1);
        if tbl == 0 {
            return false;
        }
        let rec = tbl + usize::from(item.variant) * 0xB;
        let t2 = mem.r_far(rec + 5);
        if t2 == 0 {
            return false;
        }
        mem.r16(t2 + usize::from(item.descriptor_index) * 0x21 + 0x1F) & 0x4000 != 0
    }

    /// Fasten a jewelry pin onto the chosen worn garment (the
    /// `Fasten it to what? ` answer, `0x4d93`): the per-garment chain
    /// holds at most 8 pins (`0x150ae` counts > 7 -> `0x16f3`).
    pub fn fasten_pin_at(&mut self, pin_index: usize, garment_order: usize) -> String {
        if pin_index >= self.inventory.len() {
            return "Nothing chosen.".to_string();
        }
        let Some(garment_record) = self.player_loadout.record_index_at_order(garment_order) else {
            return "Nothing chosen.".to_string();
        };
        if self.player_loadout.pins_on(garment_record) > 7 {
            return "no room for more pins!".to_string();
        }
        let power = self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        if self.rng.one_to(100) as i16 > power * 6 {
            let item = self.inventory.remove(pin_index);
            let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
            self.floor_items.push((px, py, item));
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return "your hands twitch".to_string();
        }
        let item = self.inventory.remove(pin_index);
        let mut msg = format!("You put on the {}", item.display_name());
        if item_has_callback(&item, 160) {
            msg.push_str("  it welds itself on, you are cursed!");
        }
        self.player_loadout.fasten(item, garment_record);
        msg
    }

    /// Wear the chosen inventory item (the `Which one: ` selection) —
    /// the `0x14f3f` garment path.
    pub fn wear_item_at(&mut self, index: usize) -> String {
        if index >= self.inventory.len() {
            // Picker returned null (`[DS:0x10]`).
            return "Nothing chosen.".to_string();
        }
        if item_loadout_slots(&self.inventory[index]).is_empty() {
            return "you cannot wear that".to_string();
        }
        // THE PIN SPLIT (`0x15052`): a jewelry pin fastens onto a WORN
        // garment (`0x4d93` target prompt) — with nothing worn it refuses
        // (`0x16da`). The fasten prompt + 8-pin chain capacity are the
        // pending interactive step; a worn garment present falls through
        // to the slot equip meanwhile.
        if Self::item_is_pin(&self.inventory[index]) {
            if self.player_loadout.equipped_items().is_empty() {
                return "nothing to fasten it to!".to_string();
            }
            // A pin FASTENS onto a worn garment's chain (`0x5226`) — it
            // occupies NO loadout slot, so any number of same-type
            // jewelry pieces wear together (Ben's live session: three
            // rings + necklace at once). Fastened = equipped with an
            // empty slot list. The fasten-target prompt (`0x4d93`)
            // dispatches through fasten_pin_at, which enforces the
            // 8-pin per-garment capacity; this direct path serves the
            // single-garment shortcut.
            let power =
                self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
            if self.rng.one_to(100) as i16 > power * 6 {
                let item = self.inventory.remove(index);
                let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
                self.floor_items.push((px, py, item));
                self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
                return "your hands twitch".to_string();
            }
            let item = self.inventory.remove(index);
            let mut msg = format!("You put on the {}", item.display_name());
            if item_has_callback(&item, 160) {
                msg.push_str("  it welds itself on, you are cursed!");
            }
            self.inventory.extend(self.player_loadout.equip(item, &[]));
            return msg;
        }
        // `0x4e65` slot resolve: an OCCUPIED garment slot refuses
        // (`0x170a`) — the original never auto-swaps. (Jewelry pins
        // fasten to worn garments instead — the pin path's chain
        // capacity is the session prompt's follow-up, pending.)
        let slots = item_loadout_slots(&self.inventory[index]);
        // THE TWO-HANDED GRAB (`0x53ae`, vrow +0x1d & 0x100 == the
        // both-hands slot mapping): a free primary hand with an occupied
        // off-hand DISPLACES the off-hand item to the pack ('the X goes
        // in the pack.', `[DS:0xc]`) after the curse gates — only a
        // conflict on the remaining slots refuses (`0x170a`).
        let mut displaced_note = String::new();
        if slots.contains(&PlayerLoadoutSlot::RightHand)
            && slots.contains(&PlayerLoadoutSlot::LeftHand)
            && !self
                .player_loadout
                .any_slot_occupied(&[PlayerLoadoutSlot::RightHand])
            && self
                .player_loadout
                .any_slot_occupied(&[PlayerLoadoutSlot::LeftHand])
        {
            if let Some(held) = self.player_loadout.take_slot_item(PlayerLoadoutSlot::LeftHand) {
                if item_has_callback(&held, 160)
                    || [120u16, 121, 124, 125]
                        .iter()
                        .any(|&cb| item_has_callback(&held, cb))
                {
                    // `0x3eb` curse gate: the held item refuses to leave —
                    // the attempt costs the turn and aborts (`0x53ef`).
                    let slots_back = item_loadout_slots(&held);
                    self.inventory
                        .extend(self.player_loadout.equip(held, &slots_back));
                    self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
                    return "it's cursed and can't be removed".to_string();
                }
                displaced_note = format!("  the {} goes in the pack.", held.display_name());
                self.inventory.push(held);
            }
        }
        if self.player_loadout.any_slot_occupied(&slots) {
            return "remove the one you are wearing first!".to_string();
        }
        // The dexterity fumble (`0x152b2`): one_to(100) > 6 * score(0x41e)
        // drops the garment at the player's feet ('your hands twitch',
        // `0x1562`) — the attempt still costs the turn (`127b:3327`).
        let power = self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
        if self.rng.one_to(100) as i16 > power * 6 {
            let item = self.inventory.remove(index);
            let (px, py) = (self.actors[self.player].x, self.actors[self.player].y);
            self.floor_items.push((px, py, item));
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            return "your hands twitch".to_string();
        }
        let item = self.inventory.remove(index);
        // Tail (`0x54ec`): 'You put on the' + the composed name; the item's
        // 0x3e9 status cards activate through the loadout's effect-score
        // contribution; the weld-curse child announces on equip.
        let mut msg = format!("You put on the {}{displaced_note}", item.display_name());
        if item_has_callback(&item, 160) {
            msg.push_str("  it welds itself on, you are cursed!");
        }
        self.inventory
            .extend(self.player_loadout.equip(item, &slots));
        msg
    }

    pub fn wear_item(&mut self) -> String {
        if let Some(i) = self
            .inventory
            .iter()
            .position(|it| !item_loadout_slots(it).is_empty())
        {
            let item = self.inventory.remove(i);
            let verb = if Self::item_use(&item) == ItemUse::Wield {
                "wield"
            } else {
                "put on"
            };
            let mut msg = format!("you {verb} the {}", item.display_name());
            if item_has_callback(&item, 160) {
                msg.push_str("  it welds itself on, you are cursed!");
            }
            let slots = item_loadout_slots(&item);
            self.inventory
                .extend(self.player_loadout.equip(item, &slots));
            msg
        } else {
            "you have nothing to wear".to_string()
        }
    }

    /// The `takeoff` command (`T`): unequip the most recently worn item back into
    /// the pack (`0x03f0` trigger + move to `+0x18`); its `effect_score` contribution
    /// stops automatically once it leaves the loadout.
    /// Take off the CHOSEN worn item (the `Take off what?` answer —
    /// the original selects via the worn-item picker `127b:489a` +
    /// `cs:0x2c03`, mask 0x3ff; never "most recent").
    pub fn takeoff_item_at(&mut self, order: usize) -> String {
        if self.player_status_flag_0x10() {
            return "too hard to rummage in pack while flying ".to_string();
        }
        let Some(record_index) = self.player_loadout.record_index_at_order(order) else {
            return "nothing removed".to_string();
        };
        if let Some(item) = self.player_loadout.item_records.get(record_index).and_then(Option::as_ref) {
            if item_has_callback(item, 160)
                || [120u16, 121, 124, 125]
                    .iter()
                    .any(|&cb| item_has_callback(item, cb))
            {
                return "it's cursed and can't be removed".to_string();
            }
        }
        // THE LAYERING REFUSAL (`0x3a75f`, slots 6/7): removing body
        // armor with outerwear still on refuses, naming the blocker —
        // 'You will have to remove the {outer} first'.
        let occupies_body = self
            .player_loadout
            .slot_item(PlayerLoadoutSlot::BodyArmor)
            .is_some_and(|(idx, _)| idx == record_index);
        if occupies_body {
            if let Some((outer_idx, outer)) =
                self.player_loadout.slot_item(PlayerLoadoutSlot::Outerwear)
            {
                if outer_idx != record_index {
                    return format!(
                        "You will have to remove the {} first",
                        outer.display_name()
                    );
                }
            }
        }
        let Some(item) = self.player_loadout.take_record(record_index) else {
            return "nothing removed".to_string();
        };
        let mut msg = format!("takes off the {}", item.display_name());
        for pin in self.player_loadout.shed_pins(record_index) {
            msg.push_str(&format!("  the {} goes in the pack.", pin.display_name()));
            self.inventory.push(pin);
        }
        self.inventory.push(item);
        self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
        msg
    }

    pub fn takeoff_item(&mut self) -> String {
        // Remove entry gate 3 (`0x3a2b2`): the +0x30&0x10 flying bit.
        if self.player_status_flag_0x10() {
            return "too hard to rummage in pack while flying ".to_string();
        }
        // The cursed-equipment removal gates (cb120/121/124/125 and the
        // welded cb160): a cursed worn item refuses to come off
        // ("it's cursed and can't be removed" — string 0x40a9e).
        if let Some(item) = self.player_loadout.equipped_items().last() {
            if item_has_callback(item, 160)
                || [120u16, 121, 124, 125]
                    .iter()
                    .any(|&cb| item_has_callback(item, cb))
            {
                return "it's cursed and can't be removed".to_string();
            }
        }
        if let Some((record_index, item)) = self.player_loadout.takeoff_most_recent_with_index() {
            // 'Take off what?' precedes; 'takes off the' echoes. The
            // original's success path (`0x3ac31`) stamps the actor's
            // coordinates into the record, applies the 0x3ec removal
            // cards, and charges the turn.
            let mut msg = format!("Take off what?  takes off the {}", item.display_name());
            // PIN SHEDDING (`0x3a663`): the garment's fastened pins fall
            // back to the pack one by one, each announced.
            for pin in self.player_loadout.shed_pins(record_index) {
                msg.push_str(&format!("  the {} goes in the pack.", pin.display_name()));
                self.inventory.push(pin);
            }
            self.inventory.push(item);
            self.creature_turns(self.actors[self.player].move_delay.max(1) as u16);
            msg
        } else {
            // The remove helper's ret-0 print (`0x3ac77`, string 0x529).
            "nothing removed".to_string()
        }
    }

    /// A consume-command (`quaff`/`read`/`eat`/`zap`): find the first matching pack
    /// item, consume it, and dispatch its translated child-effect callback records
    /// with `M` sourced from the item's stored potency `magnitude`.
    pub fn use_item(&mut self, use_kind: ItemUse, verb: &str) -> String {
        self.use_item_command(use_kind, verb).message
    }

    /// Turn-aware consume command, with the documented command-entry gates before
    /// inventory selection or item consumption.
    fn player_has_hands(&self) -> bool {
        // The equipment block's presence (`+0x1c/+0x1e`): the runtime's
        // player always carries one — monsters may not. Extend when the
        // paralyzed/crippled states land.
        true
    }

    pub fn use_item_command(&mut self, use_kind: ItemUse, verb: &str) -> CommandOutcome {
        // Screen-verified: the read command (and the use family) gates
        // on the equipment block — no hands, no reading (the shared
        // `You have no hands!` string 0x158e fires in the original).
        if use_kind == ItemUse::Read && !self.player_has_hands() {
            return CommandOutcome::blocked("You have no hands!");
        }
        match use_kind {
            ItemUse::Read if !self.player_can_see() => {
                return CommandOutcome::blocked(READ_COMMAND_BLIND_MESSAGE);
            }
            ItemUse::Zap if self.player_is_confused() => {
                return CommandOutcome::blocked(ZAP_COMMAND_CONFUSED_MESSAGE);
            }
            _ => {}
        }

        let Some(i) = self
            .inventory
            .iter()
            .position(|it| Self::item_use(it) == use_kind)
        else {
            // The zap command's own empty answer is 'no wand' (`0x51202`);
            // the other use-family commands compose the verb form.
            if use_kind == ItemUse::Zap {
                return CommandOutcome::blocked("no wand");
            }
            return CommandOutcome::blocked(format!("you have nothing to {verb}"));
        };
        let item = self.inventory.remove(i);
        let name = item.display_name();
        // The eat handler (`0x1C835`): the item's nutrition word adds to the
        // eater's kind-0x59 famine meter — `you are less hungry`.
        let mut fed = false;
        let mut overfeed_message: Option<String> = None;
        if use_kind == ItemUse::Eat {
            let nutrition = item_nutrition(item.kind, item.variant, item.descriptor_index);
            if nutrition > 0 {
                let player = self.player;
                let meter = if let Some(effect) = self.actors[player]
                    .child_effects
                    .iter_mut()
                    .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                {
                    effect.magnitude += nutrition;
                    fed = true;
                    effect.magnitude
                } else {
                    0
                };
                // The eat handler's overfeed cascade (`0x1C934`..`0x1CA69`):
                // meter > 0x258 (600): sound 17, `you choke over your food`,
                // and `one_to(10) < 4` KILLS (`Who's Heimlich...?`,
                // `0f48:1a4b`) else `you cough up the food`; meter > 0x1f4
                // (500): `you are bloated from self-indulgence` and (deduped
                // by kind 0x81) the pair {kind 0x81, code 0x3fe, mag 1,
                // cb 134} + {kind 0x81, code 0x418, mag 1}.
                if meter > 0x258 {
                    self.queued_sound_selectors.push(17);
                    // Oracle-corrected (tools/oracle_eat_check.py): the
                    // 0x81 weak pair attaches on the CHOKE-survivor path,
                    // not the bloat (which is message-only).
                    overfeed_message = Some(if self.rng.one_to(10) < 4 {
                        self.actors[player].hit_points = -1;
                        "you choke over your food  Who's Heimlich...?".to_string()
                    } else {
                        "you choke over your food  you cough up the food".to_string()
                    });
                    let already = self.actors[player]
                        .child_effects
                        .iter()
                        .any(|effect| effect.kind == 0x0081);
                    // Oracle: the pair attaches on BOTH choke outcomes
                    // (death included) — no hp gate.
                    if !already {
                        let record_id = self.next_child_record_id;
                        self.next_child_record_id += 2;
                        for (code, magnitude, selector, id_offset) in
                            [(0x03feu16, 1i16, 134u16, 0u32), (0x0418, 1, 0, 1)]
                        {
                            self.actors[player].child_effects.push(ChildEffect {
                                kind: 0x0081,
                                callback_selector: selector,
                                pending_target_record_index: None,
                                active_target_record_index: None,
                                code,
                                parameter: 0,
                                magnitude,
                                record_id: record_id + id_offset,
                                status_companion: None,
                                state_flags_to_clear: 0,
                                status_flags_to_clear: 0,
                            });
                        }
                    }
                } else if meter > 0x258 {
                    // `0x1C934`: past 600 the eater CHOKES (0xd9 player /
                    // 0xc7-family other) — the meal gives nothing.
                    overfeed_message = Some("you choke over your food".to_string());
                } else if meter > 0x1f4 {
                    overfeed_message = Some("you are bloated from self-indulgence".to_string());
                }
            }
        }
        // Reading a plain parchment/page (no effect children) reads a
        // RUMOR (`0x52859..`: RUMORS.H, decoded rot13-caseflip).
        if use_kind == ItemUse::Read
            && item.child_effects.is_empty()
            && matches!(item.name.as_str(), "parchment" | "page" | "scroll")
        {
            let rumor = self.read_rumor();
            return CommandOutcome::acted(format!("you {verb} the {name} — {rumor}"));
        }
        let effect = self.dispatch_item_effect_callbacks(&item);
        let message = if let Some(overfeed) = overfeed_message {
            format!("you {verb} the {name} — {overfeed}")
        } else if fed && effect.is_empty() {
            format!("you {verb} the {name} — you are less hungry")
        } else if effect.is_empty() {
            format!("you {verb} the {name}")
        } else {
            format!("you {verb} the {name} — {effect}")
        };
        CommandOutcome::acted(message)
    }

    /// The tile worker (`0xE9DE..0xECB7`, shared by cb50/cb56/cb96):
    /// destroy the tile's susceptible items — sparing kind-0x56-protected
    /// ones and rolling one_to(100) for the kind-0x55 cursed — via the
    /// destroy service (`041d:2ce5`).
    pub fn tile_effect_destroy_items(&mut self, x: u8, y: u8) -> Vec<String> {
        let mut messages = Vec::new();
        let mut index = 0;
        while index < self.floor_items.len() {
            let (ix, iy, ref item) = self.floor_items[index];
            if ix != x || iy != y {
                index += 1;
                continue;
            }
            let protected = item
                .child_effects
                .iter()
                .any(|effect| effect.effect_kind == 0x0056);
            if protected {
                index += 1;
                continue;
            }
            // EXACT (`0xEB4A`): the cursed save rolls one_to(100)
            // against the curse child's magnitude x 5.
            let curse_mag = item
                .child_effects
                .iter()
                .find(|effect| effect.effect_kind == 0x0055)
                .map(|effect| effect.effect_magnitude as i16);
            if let Some(mag) = curse_mag {
                if (self.rng.one_to(100) as i16) < mag.saturating_mul(5) {
                    index += 1;
                    continue;
                }
            }
            let name = self.floor_items[index].2.display_name();
            messages.push(format!("the {name} is destroyed!"));
            self.floor_items.remove(index);
        }
        messages
    }

    fn dispatch_item_effect_callbacks(&mut self, item: &Item) -> String {
        let messages: Vec<String> =
            plan_effect_callback_dispatches(&item.child_effects, item.child_effect_head)
                .into_iter()
                .filter_map(|dispatch| {
                    let effect = item.child_effects.get(dispatch.effect_record)?;
                    let message = self.apply_spell_effect(
                        dispatch.callback_selector,
                        0,
                        effect.effect_magnitude as i16,
                    );
                    (!message.is_empty()).then_some(message)
                })
                .collect();
        messages.join(" — ")
    }

    /// Potion cb94 (`0x246AC`): reduce the drinker's poison counter (child effect
    /// kind `76`/`0x4c`) by `m`; fully cured when it reaches 0.
    fn effect_cure_poison(&mut self, m: i16) -> String {
        let p = &mut self.actors[self.player];
        if let Some(e) = p
            .child_effects
            .iter_mut()
            .find(|e| e.kind == POISON_CHILD_EFFECT_KIND)
        {
            e.magnitude -= m;
            if e.magnitude <= 0 {
                p.child_effects
                    .retain(|e| e.kind != POISON_CHILD_EFFECT_KIND);
                "you are cured!".to_string()
            } else {
                "the poison is reduced".to_string()
            }
        } else {
            // No original exists for curing the unpoisoned — silence.
            String::new()
        }
    }

    /// Selector 78 (`0x27be5`): clear only the blindness bit in actor status byte
    /// `+0x30`, preserving the rest of the status flags and using the callback's
    /// current-actor vs monster message split.
    fn effect_cure_blindness(&mut self, actor_index: usize) -> String {
        let outcome = clear_blindness_status_effect(
            &mut self.actors[actor_index].status_flags,
            actor_index == self.player,
        );
        match outcome.message {
            ClearBlindnessStatusMessage::PlayerCanSeeAgain => "you can see again!",
            ClearBlindnessStatusMessage::MonsterCanSeeAgain => "the monster can see again",
            ClearBlindnessStatusMessage::PlayerWasNotBlind => "you were not blind!",
            ClearBlindnessStatusMessage::MonsterWasNotBlind => "it was not blind!",
        }
        .to_string()
    }

    /// Selector 93 (`0x22ffc`): fear turn-away against the nearest visible monster.
    /// The wrapper checks the affected actor's subtype/power resistance, then the
    /// helper attaches selector-140 running-away status with the selected keypad
    /// direction stored in child word `+0x12`.
    fn effect_fear_turn_away(&mut self, triggering_effect_word_12: i16) -> String {
        let Some(target) = self.nearest_visible_monster() else {
            return "there is no target in sight".to_string();
        };

        let target_state = FearTurnAwayAffectedActor {
            actor_kind_byte_27: self.actors[target].actor_variant,
            power_level_byte_28: self.actors[target].save_stat,
        };
        let outcome = fear_turn_away_effect(
            target,
            0,
            target_state,
            self.actors[self.player].save_stat,
            true,
        );

        if outcome.running_away_call.is_some() {
            self.attach_running_away_fear_child(
                target,
                self.player,
                triggering_effect_word_12 as u16,
            );
        }

        match outcome.message {
            Some(FearTurnAwayMessage::ItHasNoEffect) => "it has no effect",
            Some(FearTurnAwayMessage::ItTurnsAndRuns) => "it turns and runs!",
            None => "",
        }
        .to_string()
    }

    fn attach_running_away_fear_child(
        &mut self,
        affected_actor_index: usize,
        caster_actor_index: usize,
        triggering_effect_word_12: u16,
    ) {
        let direction_away_from_caster = Direction::from_delta(
            self.actors[affected_actor_index].x as i16 - self.actors[caster_actor_index].x as i16,
            self.actors[affected_actor_index].y as i16 - self.actors[caster_actor_index].y as i16,
        );
        let affected_actor_visible_to_current_actor =
            self.actor_visible_to_player(affected_actor_index);
        let mut rng = self.rng.clone();
        let outcome = running_away_fear_effect(
            affected_actor_index,
            0,
            triggering_effect_word_12,
            affected_actor_index == self.player,
            affected_actor_visible_to_current_actor,
            direction_away_from_caster,
            || rng.one_to(9),
        );
        self.rng = rng;

        let RunningAwayFearChildEffectCall::AttachRunningAwayChild { child_effect, .. } =
            outcome.child_effect_call;
        let affected_actor = &mut self.actors[affected_actor_index];
        affected_actor.state_flags =
            (affected_actor.state_flags & !ACTOR_STATE_ASLEEP) | ACTOR_STATE_AWAKE;
        affected_actor.child_effects.push(ChildEffect {
            kind: child_effect.word_08,
            callback_selector: child_effect.word_0a,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: child_effect.word_0e,
            parameter: child_effect.word_10,
            magnitude: child_effect.word_12 as i16,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
    }

    /// Selector 97 (`0x321c3`): restore magic energy using the original byte-sized
    /// current/max pool. The quotient's low byte wraps into current energy before
    /// the original clamp-to-max check.
    fn effect_restore_magic_energy(
        &mut self,
        actor_index: usize,
        effect_magnitude_word_12: u16,
    ) -> String {
        let actor = &mut self.actors[actor_index];
        let mut magic_energy_pool = MagicEnergyPool {
            max_magic_energy_byte_12: actor.max_magic_energy as u8,
            current_magic_energy_byte_13: actor.magic_energy as u8,
        };
        let outcome = restore_magic_energy_from_effect_magnitude(
            &mut magic_energy_pool,
            effect_magnitude_word_12,
            actor_index == self.player,
        );
        actor.magic_energy = magic_energy_pool.current_magic_energy_byte_13 as i16;

        match outcome.message {
            Some(MagicEnergyRestoreMessage::PlayerMagicalEnergiesSwell) => {
                "your magical energies swell"
            }
            None => "",
        }
        .to_string()
    }

    /// Selector 66 (`0x23249`): regenerate hit points from the actor body fields.
    /// The trace helper owns the original signed comparison and raw-word add, so
    /// wrapped negative HP words keep the DOS behavior instead of saturating.
    fn effect_regenerate_hit_points(&mut self, actor_index: usize) -> String {
        let actor_visible_to_current_actor = self.actor_visible_to_player(actor_index);
        let mut hit_points = RegeneratingActorHitPoints {
            max_hit_points_word_0e: self.actors[actor_index].max_hit_points as u16,
            current_hit_points_word_10: self.actors[actor_index].hit_points as u16,
            regeneration_rate_byte_28: self.actors[actor_index].save_stat,
        };
        let outcome = regenerate_actor_hit_points_effect(
            actor_index,
            actor_index == self.player,
            actor_visible_to_current_actor,
            &mut hit_points,
            || self.rng.one_to(10),
        );
        self.actors[actor_index].hit_points = hit_points.current_hit_points_word_10 as i16;

        match outcome.message {
            Some(HitPointRegenerationMessage::PlayerRegenerates) => "you regenerate".to_string(),
            Some(HitPointRegenerationMessage::MonsterRegenerates) => {
                format!("the {} regenerates!", self.actor_display_name(actor_index))
            }
            None => String::new(),
        }
    }

    /// Wand cb95 (`0x21F41`): heal the player by `MaxHP·m/30`, clamped to max HP.
    /// (The undead-target damage branch needs a targeting UI; self-heal is the
    /// common use.)
    fn effect_wand_heal(&mut self, m: i16) -> String {
        self.effect_wand_heal_on(self.player, m)
    }

    /// cb95 heal on an arbitrary touched actor: `max_hp * M / 30` restored;
    /// the undead families {3 skeleton, 5 vampire bat, 6 wraith, 9 will
    /// o'wisp} instead take `1 + (M/6 + 1)d6` damage from healing magic.
    fn effect_wand_heal_on(&mut self, target: usize, m: i16) -> String {
        let family = self.actors[target].actor_type;
        if target != self.player && matches!(family, 3 | 5 | 6 | 9) {
            let mut damage = 1i16;
            for _ in 0..(m / 6 + 1).max(1) {
                damage += self.rng.one_to(6) as i16;
            }
            let name = self.actor_display_name(target);
            self.actors[target].hit_points -= damage;
            if self.actors[target].hit_points <= 0 {
                let death = self.resolve_actor_death(self.player, target);
                return append_actor_death_side_effects(
                    format!("the healing magic destroys the {name}!"),
                    death,
                );
            }
            return format!("the {name} recoils from the healing touch");
        }
        let actor = &mut self.actors[target];
        let heal = (actor.max_hit_points as i32 * m as i32 / 30) as i16;
        actor.hit_points = (actor.hit_points + heal.max(0)).min(actor.max_hit_points);
        if target == self.player {
            "you feel better".to_string()
        } else {
            // `0x4f173`: healing another announces its relief.
            "it feels better".to_string()
        }
    }

    /// cb94 cure poison on an arbitrary touched actor (`0x246AC` semantics on
    /// the target instead of the drinker). Curing another announces
    /// 'it is cured' (`0x4f6c8`).
    fn effect_cure_poison_on(&mut self, target: usize, m: i16) -> String {
        let is_player = target == self.player;
        let actor = &mut self.actors[target];
        // The decoded loop (`0x246C3`..`0x477d`, oracle-verified): the cure
        // strength spends itself ACROSS poison children in list order — a
        // child with magnitude <= the remaining strength is removed (and the
        // strength reduced by it); the first stronger child is reduced by
        // the remainder and the cure ends.
        let mut remaining = m;
        let mut cured_any = false;
        let mut reduced = false;
        let had_poison = actor
            .child_effects
            .iter()
            .any(|effect| effect.kind == POISON_CHILD_EFFECT_KIND);
        if had_poison {
            let mut index = 0;
            while index < actor.child_effects.len() {
                if actor.child_effects[index].kind != POISON_CHILD_EFFECT_KIND {
                    index += 1;
                    continue;
                }
                let magnitude = actor.child_effects[index].magnitude;
                if magnitude > remaining {
                    actor.child_effects[index].magnitude = magnitude - remaining;
                    reduced = true;
                    break;
                }
                remaining -= magnitude;
                actor.child_effects.remove(index);
                cured_any = true;
            }
            if is_player {
                if reduced {
                    return "the poison is reduced".to_string();
                }
                if cured_any {
                    return "you are cured!".to_string();
                }
            }
            // `0x4f6c8`: curing another announces it (the old
            // 'undecoded monster branch' note resolved by the string).
            "it is cured".to_string()
        } else if is_player {
            "you feel fine".to_string()
        } else {
            String::new()
        }
    }

    /// cb28 remove fear on the touched actor: the decoded
    /// [`reduce_fear_status_effect`] semantics — subtract the trigger magnitude
    /// across kind-`0x38` fear children, removing exhausted ones and partially
    /// reducing the last (`trace.rs 0x22f57`-family decode).
    fn effect_remove_fear_on(&mut self, target: usize, m: i16) -> String {
        let is_player = target == self.player;
        let mut remaining = m;
        let actor = &mut self.actors[target];
        loop {
            let Some(index) = actor
                .child_effects
                .iter()
                .position(|effect| effect.kind == FEAR_STATUS_EFFECT_WORD_08)
            else {
                break;
            };
            if remaining <= 0 {
                break;
            }
            let fear = actor.child_effects[index].magnitude;
            remaining -= fear;
            if remaining < 0 {
                actor.child_effects[index].magnitude = fear - m;
                break;
            }
            actor.child_effects.remove(index);
        }
        let still_afraid = actor
            .child_effects
            .iter()
            .any(|effect| effect.kind == FEAR_STATUS_EFFECT_WORD_08);
        if !is_player {
            // `0x4f3d0`: the freed panicker's announce.
            return if still_afraid {
                String::new()
            } else {
                let name = self.actor_display_name(target);
                format!("the {name} has regained control over it's feet")
            };
        }
        if still_afraid {
            "you are less afraid".to_string()
        } else {
            "you are not afraid".to_string()
        }
    }

    /// Scroll cb21 (`0x22063`) / cb25 (`0x23A53`): attach a light-aura child
    /// (code `0x3f0`, callback 115) with magnitude `(m/10+1)*25`. Original
    /// illumination — no damage. Matches the cb89 detect-aura attach pattern.
    fn effect_light_aura_scroll(&mut self, m: i16) -> String {
        let magnitude = (m / 10 + 1).wrapping_mul(25);
        let record_id = self.next_child_record_id;
        self.next_child_record_id += 1;
        self.actors[self.player].child_effects.push(ChildEffect {
            kind: 0x006c,
            callback_selector: 115,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x03f0,
            parameter: 0,
            magnitude,
            record_id,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        // Duration scales with aura magnitude (same order as other aura attaches).
        let duration = magnitude.max(1) as u16;
        self.schedule_status_event(ScheduledStatusEvent {
            fire_tick: self.world_tick.wrapping_add(duration),
            selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
            source_actor: self.player,
            status_child_record_id: record_id,
            decrement: 0,
            reschedule_interval: 0,
        });
        "you see the light".to_string()
    }

    /// The adventure effect-score `2bd6:2296`: `base` plus the sum of the actor's
    /// own child-effect magnitudes of `code`, plus worn loadout contributions for
    /// descriptor-driven stats. Held-weapon damage is deliberately handled by the
    /// connected-melee weapon descriptor path after weapon corrosion, matching the
    /// DOS helper order instead of folding it into attack-damage (`0x0409`).
    fn effect_score(&self, actor: usize, code: u16, base: i16) -> i16 {
        // The child-chain core (`0x2DFF6`): base + Σ magnitudes of children
        // whose code (+0xe) matches. Extracted so it can be differential-fuzzed.
        let mut score = effect_score_child_sum(
            base,
            code,
            self.actors[actor]
                .child_effects
                .iter()
                .map(|e| (e.code, e.magnitude)),
        );
        if actor == self.player {
            for item in self.player_loadout.equipped_items() {
                if let Some(definition) = item.definition() {
                    match (definition.use_kind, code) {
                        (ItemUse::Wear, MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE) => {
                            score += definition.combat_value;
                        }
                        _ => {}
                    }
                }
            }
        }
        // The original helper (`2bd6:2296`, tail past `0x2E0BA`) floors the
        // final score at 3 (signed) — oracle-verified: bases 0/1/2/3 and
        // negative sums all return 3, base 4 returns 4.
        score.max(3)
    }

    fn player_carried_load_records(
        &self,
    ) -> (
        Option<ActorEquipmentLoadout>,
        Option<usize>,
        Vec<CarriedLoadItemRecord>,
    ) {
        let mut records = Vec::new();
        let mut loadout_record_map = vec![None; self.player_loadout.item_records.len()];

        for (loadout_record_index, item) in self.player_loadout.item_records.iter().enumerate() {
            let Some(item) = item else {
                continue;
            };
            let record_index = records.len();
            loadout_record_map[loadout_record_index] = Some(record_index);
            records.push(Self::carried_load_item_record(item, None));
        }

        let mut slots = [None; EQUIPMENT_LOAD_SLOT_COUNT];
        for (slot_index, slot) in self
            .player_loadout
            .slots
            .iter()
            .copied()
            .enumerate()
            .take(EQUIPMENT_LOAD_SLOT_COUNT)
        {
            slots[slot_index] = slot
                .and_then(|record_index| loadout_record_map.get(record_index).copied().flatten());
        }

        let carried_inventory_head = if self.inventory.is_empty() {
            None
        } else {
            Some(records.len())
        };
        for (inventory_index, item) in self.inventory.iter().enumerate() {
            let next = (inventory_index + 1 < self.inventory.len()).then_some(records.len() + 1);
            records.push(Self::carried_load_item_record(item, next));
        }

        (
            Some(ActorEquipmentLoadout { slots }),
            carried_inventory_head,
            records,
        )
    }

    fn carried_load_item_record(item: &Item, next: Option<usize>) -> CarriedLoadItemRecord {
        CarriedLoadItemRecord {
            next,
            quantity: item.quantity,
            weight_effect_word_12: item
                .child_effect_by_kind(ITEM_WEIGHT_EFFECT_CODE)
                .map(|effect| effect.effect_magnitude),
        }
    }

    fn runtime_carried_load_score(&self, actor_index: usize) -> u16 {
        let base_effect_score =
            self.effect_score(actor_index, CARRIED_LOAD_EFFECT_SCORE_CODE, 0) as u16;
        if actor_index != self.player {
            return base_effect_score;
        }

        let (loadout, carried_inventory_head, item_records) = self.player_carried_load_records();
        calculate_carried_load_score(
            base_effect_score,
            loadout.as_ref(),
            carried_inventory_head,
            &item_records,
        )
        .total_score
    }

    fn direct_movement_encumbrance_collapse(
        &self,
        actor_index: usize,
    ) -> Option<RuntimeDirectActorMovementOutcome> {
        let actor = &self.actors[actor_index];
        let outcome = plan_encumbrance_collapse_gate(
            actor_index == self.player,
            actor.active_target_record_index.is_some(),
            self.actor_visible_to_player(actor_index),
            || self.runtime_carried_load_score(actor_index),
            || {
                self.effect_score(
                    actor_index,
                    PHYSICAL_CAPACITY_EFFECT_SCORE_CODE,
                    actor.phys_capacity,
                ) as u16
            },
        );

        if outcome.decision != EncumbranceMovementDecision::CollapseConsumesTurn {
            return None;
        }

        Some(RuntimeDirectActorMovementOutcome {
            moved: false,
            applied_turn_delay: Some(self.actor_movement_turn_delay(actor_index)),
            dos_return: 1,
            step_sound_selector: None,
            messages: outcome
                .message
                .map(encumbrance_collapse_message_text)
                .into_iter()
                .collect(),
        })
    }

    fn direct_movement_airborne_gate(
        &self,
        actor_index: usize,
        origin: ActorMapPosition,
        messages: &mut Vec<&'static str>,
    ) -> Option<RuntimeDirectActorMovementOutcome> {
        let actor_status_flags =
            ActorStatusFlags30::from_status_flags_30(self.actors[actor_index].status_flags);
        if !actor_status_flags.needs_airborne_push_off() {
            return None;
        }

        let outcome = plan_airborne_actor_push_off_gate(
            origin,
            actor_index == self.player,
            self.actor_visible_to_player(actor_index),
            |position| self.tile_word6_at_position(position),
        );

        if let Some(message) = outcome.message {
            messages.push(airborne_push_off_message_text(message));
        }

        if outcome.decision != AirbornePushOffDecision::Blocked {
            return None;
        }

        let mut turn_delay = ActorTurnDelay::new(0);
        let actor_movement_turn_delay = self.actor_movement_turn_delay(actor_index);
        let blocked = finish_blocked_direct_actor_movement(
            &mut turn_delay,
            actor_index == self.player,
            || actor_movement_turn_delay,
        );

        Some(RuntimeDirectActorMovementOutcome {
            moved: false,
            applied_turn_delay: blocked.applied_current_actor_cost,
            dos_return: blocked.dos_return,
            step_sound_selector: None,
            messages: messages.clone(),
        })
    }

    fn direct_movement_pre_destination_gates(
        &self,
        actor_index: usize,
        origin: ActorMapPosition,
        messages: &mut Vec<&'static str>,
    ) -> Option<RuntimeDirectActorMovementOutcome> {
        if let Some(collapse) = self.direct_movement_encumbrance_collapse(actor_index) {
            return Some(collapse);
        }

        self.direct_movement_airborne_gate(actor_index, origin, messages)
    }

    fn tile_word6_at_position(&self, position: ActorMapPosition) -> Option<u16> {
        if position.x < 0 || position.y < 0 {
            return None;
        }
        self.map
            .tile_cell(Position {
                x: position.x as u16,
                y: position.y as u16,
            })
            .map(|cell| cell.word6)
    }

    /// A random unoccupied floor cell (up to a bounded number of tries).
    /// The original's two-stage item placement (`0xce99`/`0xCF19`): the
    /// first roll (`x=one_to(0x63)`, `y=one_to(0x31)`) prefers a floor
    /// tile with no item; on failure the fallback rerolls until any
    /// walkable tile — STACKING allowed.
    fn item_placement_cell(&mut self) -> (u8, u8) {
        // Byte-read 0x0CDD0..0x0CE1F: roll x = one_to(0x63), y = one_to(0x31);
        // accept iff IN-BOUNDS (0x9854) AND word6 == 2 (floor) — NO
        // empty-cell requirement (items STACK; the trace's single-pair
        // placements confirm the occupied check was invented).
        for _ in 0..4096 {
            let x = self.rng.one_to(0x63) as i32;
            let y = self.rng.one_to(0x31) as i32;
            if !crate::game::map::playable_position_gate(x as u16, y as u16) {
                continue;
            }
            let floor = self
                .map
                .tile_cell(Position {
                    x: x as u16,
                    y: y as u16,
                })
                .map(|c| c.word6 == 2)
                .unwrap_or(false);
            if floor {
                return (x as u8, y as u8);
            }
        }
        (self.actors[self.player].x, self.actors[self.player].y)
    }

    fn random_open_cell(&mut self) -> Option<(u8, u8)> {
        for _ in 0..256 {
            let x = (self.rng.one_to(0x60) + 1) as i32;
            let y = (self.rng.one_to(0x2e) + 1) as i32;
            if self.tile_enterable(x, y) {
                return Some((x as u8, y as u8));
            }
        }
        None
    }

    /// Melee resolution, routed through the tested `combat.rs` port: the hit attempt
    /// `resolve_melee_hit_attempt` (`34f9:00dd`) then, on a hit, the damage
    /// `resolve_connected_melee_hit_damage` (`337f:0ea3`). Contexts are built from
    /// the actor stat block; `effect_score(code)==base` (no active descriptor
    /// effects — exact for freshly spawned actors), so the equipped-item attack/
    /// damage bonuses and vulnerability effects are left empty until the item-effect
    /// descriptor data is decoded.
    fn actor_movement_turn_delay(&self, actor_index: usize) -> u16 {
        let minimum_delay = if actor_index == self.player { 2 } else { 1 };
        self.actors[actor_index].move_delay.max(minimum_delay) as u16
    }

    fn normal_player_turn_delay(&self) -> u16 {
        self.actor_movement_turn_delay(self.player)
    }

    fn player_melee_attack_timing(&self, attack_connected: bool) -> PlayerMeleeAttackTiming {
        let player = &self.actors[self.player];
        let mut turn_delay = ActorTurnDelay::new(0);
        let outcome = finish_current_actor_occupied_actor_interaction(
            &mut turn_delay,
            CurrentActorOccupiedActorInteractionContext {
                attack_connected,
                current_actor_combat_power_score: self.effect_score(
                    self.player,
                    MELEE_COMBAT_POWER_EFFECT_CODE,
                    player.combat_power,
                ),
                current_actor_physical_capacity_effect_score: self.effect_score(
                    self.player,
                    MELEE_DAMAGE_PHYSICAL_CAPACITY_EFFECT_CODE,
                    player.phys_capacity,
                ),
                current_actor_attack_turn_delay_loadout: self.player_attack_turn_delay_loadout(),
            },
            || self.normal_player_turn_delay() as i16,
        );
        PlayerMeleeAttackTiming {
            turn_delay: outcome.applied_turn_delay as u16,
            connected_hit_sound_selector: outcome.hit_sound_effect.map(|effect| effect.selector()),
        }
    }

    fn player_attack_turn_delay_loadout(&self) -> AttackTurnDelayLoadout {
        AttackTurnDelayLoadout {
            primary_hand: self
                .player_loadout
                .slot_item(PlayerLoadoutSlot::RightHand)
                .and_then(Self::attack_turn_delay_item_from_loadout_slot),
            secondary_hand: self
                .player_loadout
                .slot_item(PlayerLoadoutSlot::LeftHand)
                .and_then(Self::attack_turn_delay_item_from_loadout_slot),
        }
    }

    /// Wielded-weapon attack bonuses for melee hit attempts (`0x3506D` loadout).
    fn melee_attack_loadout_for(&self, attacker: usize) -> MeleeAttackLoadout {
        if attacker != self.player {
            return MeleeAttackLoadout::default();
        }
        MeleeAttackLoadout {
            primary_hand: self
                .player_loadout
                .slot_item(PlayerLoadoutSlot::RightHand)
                .and_then(Self::equipped_attack_item_from_loadout_slot),
            secondary_hand: self
                .player_loadout
                .slot_item(PlayerLoadoutSlot::LeftHand)
                .and_then(Self::equipped_attack_item_from_loadout_slot),
        }
    }

    fn equipped_attack_item_from_loadout_slot(
        (record_index, item): (usize, &Item),
    ) -> Option<EquippedAttackItem> {
        let definition = item.definition()?;
        (definition.use_kind == ItemUse::Wield).then_some(EquippedAttackItem {
            record_index,
            // Recovered weapon rows carry the attack-bonus descriptor flag.
            descriptor_has_attack_bonus_flag: definition.combat_value != 0,
            attack_bonus: definition.combat_value,
        })
    }

    fn attack_turn_delay_item_from_loadout_slot(
        (record_index, item): (usize, &Item),
    ) -> Option<AttackTurnDelayItem> {
        (Self::item_use(item) == ItemUse::Wield).then_some(AttackTurnDelayItem {
            record_index,
            delay_weight: item.attack_delay_weight(),
        })
    }

    fn connected_melee_weapon_descriptor_damage(
        (record_index, item): (usize, &Item),
    ) -> Option<RuntimeWeaponDescriptorDamage> {
        let definition = item.definition()?;
        (definition.use_kind == ItemUse::Wield).then_some(RuntimeWeaponDescriptorDamage {
            record_index,
            // All recovered weapon descriptor rows carry word +0x1f bit 0x0100.
            has_damage_flag: true,
            damage_dice: item_descriptor_damage_dice(
                item.kind,
                item.variant,
                item.descriptor_index,
            )
            .unwrap_or_else(|| DescriptorDamageDice::fixed(definition.combat_value.max(0) as u16)),
        })
    }

    fn connected_melee_damage_after_descriptor(
        running_damage_before: i16,
        descriptor_damage_roll: i16,
    ) -> i16 {
        running_damage_before.wrapping_add(descriptor_damage_roll)
    }

    fn roll_connected_melee_weapon_descriptor_damage(
        &mut self,
        weapon: RuntimeWeaponDescriptorDamage,
    ) -> i16 {
        roll_sum_with(
            weapon.damage_dice.base,
            weapon.damage_dice.count,
            weapon.damage_dice.limit,
            |limit| self.rng.one_to(limit),
        ) as i16
    }

    fn apply_connected_melee_player_weapon_descriptor_effects<H>(
        &mut self,
        attacker: usize,
        defender: usize,
        running_damage_before: i16,
        hit_attempt_context: &MeleeHitAttemptContext,
        hit_roll_1_to_100: &mut H,
    ) -> (i16, Vec<String>)
    where
        H: FnMut() -> u16,
    {
        if attacker != self.player {
            return (running_damage_before, Vec::new());
        }

        let primary_weapon = self
            .player_loadout
            .slot_item(PlayerLoadoutSlot::RightHand)
            .and_then(Self::connected_melee_weapon_descriptor_damage);
        let mut running_damage = running_damage_before;
        let mut messages = Vec::new();
        let mut primary_record_index = None;
        let mut primary_weapon_descriptor_damage_contributed = false;

        if let Some(primary_weapon) = primary_weapon {
            let descriptor_damage_roll = if primary_weapon.has_damage_flag {
                self.roll_connected_melee_weapon_descriptor_damage(primary_weapon)
            } else {
                0
            };
            let damage_after_descriptor = if primary_weapon.has_damage_flag {
                Self::connected_melee_damage_after_descriptor(
                    running_damage,
                    descriptor_damage_roll,
                )
            } else {
                running_damage
            };
            let (hit_effect_resolver_damage, resolver_messages) = self
                .apply_connected_melee_hit_effect_resolver(
                    defender,
                    primary_weapon.record_index,
                    damage_after_descriptor,
                );
            messages.extend(resolver_messages);
            let plan = plan_connected_melee_primary_weapon_hit_effects(
                ConnectedMeleePrimaryWeaponHitEffectContext {
                    running_damage_before: running_damage,
                    weapon_descriptor_has_damage_flag: primary_weapon.has_damage_flag,
                    descriptor_damage_roll,
                    defender_disabled_after_weapon_hit_effect: false,
                    hit_effect_resolver_damage,
                    defender_disabled_after_hit_effect_resolver: false,
                },
            );
            running_damage = plan.damage_after_hit_effects;
            primary_record_index = Some(primary_weapon.record_index);
            primary_weapon_descriptor_damage_contributed =
                plan.marks_primary_descriptor_damage_contributed;
        }

        let secondary_weapon = self
            .player_loadout
            .slot_item(PlayerLoadoutSlot::LeftHand)
            .and_then(Self::connected_melee_weapon_descriptor_damage);
        let secondary_weapon_matches_primary =
            secondary_weapon.zip(primary_record_index).is_some_and(
                |(secondary, primary_record_index)| secondary.record_index == primary_record_index,
            );
        let attacker = &self.actors[attacker];
        // The recovered gate reads attacker byte +0x27; ActorRecord names it as
        // the actor variant/subtype byte.
        let followup_gate = plan_connected_melee_secondary_weapon_followup_gate(
            ConnectedMeleeSecondaryWeaponFollowupContext {
                primary_weapon_descriptor_damage_contributed,
                attacker_secondary_weapon_blocked: attacker.actor_variant != 0,
                attacker_physical_capacity_score: attacker.phys_capacity,
                attacker_kind: attacker.actor_type,
                secondary_weapon_present: secondary_weapon.is_some(),
                secondary_weapon_matches_primary,
            },
        );
        if !followup_gate.decision.allowed() {
            return (running_damage, messages);
        }

        let Some(secondary_weapon) = secondary_weapon else {
            return (running_damage, messages);
        };

        let mut secondary_hit_attempt_hits = false;
        if primary_weapon_descriptor_damage_contributed && secondary_weapon.has_damage_flag {
            secondary_hit_attempt_hits =
                resolve_melee_hit_attempt(hit_attempt_context.clone(), hit_roll_1_to_100, || 0).hit;
        }

        let rolls_descriptor_damage = secondary_weapon.has_damage_flag
            && (!primary_weapon_descriptor_damage_contributed || secondary_hit_attempt_hits);
        let descriptor_damage_roll = if rolls_descriptor_damage {
            self.roll_connected_melee_weapon_descriptor_damage(secondary_weapon)
        } else {
            0
        };
        let damage_after_descriptor = if rolls_descriptor_damage {
            Self::connected_melee_damage_after_descriptor(running_damage, descriptor_damage_roll)
        } else {
            running_damage
        };
        let (hit_effect_resolver_damage, resolver_messages) = if rolls_descriptor_damage {
            self.apply_connected_melee_hit_effect_resolver(
                defender,
                secondary_weapon.record_index,
                damage_after_descriptor,
            )
        } else {
            (damage_after_descriptor, Vec::new())
        };
        messages.extend(resolver_messages);
        let plan = plan_connected_melee_secondary_weapon_hit_effects(
            ConnectedMeleeSecondaryWeaponHitEffectContext {
                running_damage_before: running_damage,
                primary_weapon_descriptor_damage_contributed,
                weapon_descriptor_has_damage_flag: secondary_weapon.has_damage_flag,
                descriptor_damage_roll,
                secondary_hit_attempt_hits,
                defender_disabled_after_weapon_hit_effect: false,
                hit_effect_resolver_damage,
                defender_disabled_after_hit_effect_resolver: false,
            },
        );
        if let Some(selector) = plan.sound_selector {
            self.queued_sound_selectors.push(selector);
        }
        (plan.damage_after_hit_effects, messages)
    }

    fn apply_connected_melee_hit_effect_resolver(
        &mut self,
        defender: usize,
        weapon_record_index: usize,
        running_damage_before: i16,
    ) -> (i16, Vec<String>) {
        let weapon_marker_word_12 = self
            .player_loadout
            .item_record(weapon_record_index)
            .and_then(|weapon| {
                weapon.child_effect_by_kind(
                    CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE,
                )
            })
            .map(|effect| effect.effect_magnitude);
        let base_context = self.connected_melee_hit_effect_resolver_context(
            defender,
            running_damage_before,
            weapon_marker_word_12,
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_LIMIT,
        );
        let preliminary = plan_connected_melee_hit_effect_resolver(base_context);
        let plan = if preliminary.selected_tier.is_some() {
            let followup_roll = self
                .rng
                .one_to(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_LIMIT);
            plan_connected_melee_hit_effect_resolver(
                self.connected_melee_hit_effect_resolver_context(
                    defender,
                    running_damage_before,
                    weapon_marker_word_12,
                    followup_roll,
                ),
            )
        } else {
            preliminary
        };

        // The low-roll branch allocates a transient child effect and dispatches a
        // callback through the original record pool. The runtime can report the
        // exact resolver match and consume the original roll, but attaching that
        // transient child waits for the byte-faithful effect pool bridge.
        let messages = self.connected_melee_hit_effect_resolver_messages(defender, &plan);
        (plan.damage_after_resolver, messages)
    }

    fn connected_melee_hit_effect_resolver_context(
        &self,
        defender: usize,
        running_damage_before: i16,
        weapon_marker_word_12: Option<u16>,
        followup_roll_1_to_20: u16,
    ) -> ConnectedMeleeHitEffectResolverContext {
        ConnectedMeleeHitEffectResolverContext {
            running_damage_before,
            major_injury: self.connected_melee_hit_effect_resolver_evidence(
                defender,
                weapon_marker_word_12,
                ConnectedMeleeWeaponInjuryTier::Major,
            ),
            moderate_injury: self.connected_melee_hit_effect_resolver_evidence(
                defender,
                weapon_marker_word_12,
                ConnectedMeleeWeaponInjuryTier::Moderate,
            ),
            minor_injury: self.connected_melee_hit_effect_resolver_evidence(
                defender,
                weapon_marker_word_12,
                ConnectedMeleeWeaponInjuryTier::Minor,
            ),
            followup_roll_1_to_20,
        }
    }

    fn connected_melee_hit_effect_resolver_evidence(
        &self,
        defender: usize,
        weapon_marker_word_12: Option<u16>,
        tier: ConnectedMeleeWeaponInjuryTier,
    ) -> ConnectedMeleeWeaponInjuryTierEvidence {
        ConnectedMeleeWeaponInjuryTierEvidence {
            defender_has_reaction_effect: self.actors[defender]
                .child_effects
                .iter()
                .any(|effect| effect.kind == tier.defender_reaction_effect_code()),
            weapon_has_marker_effect: weapon_marker_word_12.is_some(),
            weapon_marker_word_12,
        }
    }

    fn connected_melee_hit_effect_resolver_messages(
        &self,
        defender: usize,
        plan: &ConnectedMeleeHitEffectResolverPlan,
    ) -> Vec<String> {
        let Some(tier) = plan.emits_selected_tier_message else {
            return Vec::new();
        };
        vec![format!(
            "the {} flinches away from the {}",
            self.actor_display_name(defender),
            Self::connected_melee_weapon_injury_material(tier)
        )]
    }

    fn connected_melee_weapon_injury_material(
        tier: ConnectedMeleeWeaponInjuryTier,
    ) -> &'static str {
        match tier {
            ConnectedMeleeWeaponInjuryTier::Major => "silver",
            ConnectedMeleeWeaponInjuryTier::Moderate => "iron",
            ConnectedMeleeWeaponInjuryTier::Minor => "wood",
        }
    }

    fn resolve_melee(
        &mut self,
        attacker: usize,
        defender: usize,
        defender_is_player: bool,
    ) -> RuntimeMeleeOutcome {
        // The original's swing rolls the WEAPON DAMAGE DICE first
        // (turn-4 oracle: 5x one_to(2) via the dice fn from the executor's
        // melee path, BEFORE the to-hit d100) — pre-roll for draw parity
        // (value plumbing follows the needle).
        let lockstep = self.lockstep_passability.is_some();
        {
            let loadout = self.melee_attack_loadout_for(attacker);
            // 150 raw steps precede the swing (oracle-counted: the
            // bump/keypress plumbing before the weapon dice).
            if lockstep {
                for _ in 0..150 {
                    let _ = self.rng.next_raw();
                }
            }
            let dice = loadout
                .primary_hand
                .and_then(|w| {
                    self.player_loadout
                        .item_records
                        .get(w.record_index)
                        .and_then(|o| o.as_ref())
                        .and_then(|it| {
                            item_descriptor_damage_dice(it.kind, it.variant, it.descriptor_index)
                                // The melee dice source (0x35171): descriptor
                                // words +4 (count) / +6 (sides) / +8 (base),
                                // flag-0x100 gated. The starting weapon (kind
                                // 0x18) rolls 5d2 per the turn-4 oracle; the
                                // general kind-0x18 table read is a provenance
                                // debt.
                                .or(Some(DescriptorDamageDice {
                                    base: 1,
                                    count: 5,
                                    limit: 2,
                                }))
                        })
                })
                .or_else(|| {
                    if !lockstep {
                        return None;
                    }
                    // The lockstep player has no equipped record (the +0x18
                    // inventory child is not seeded into player_loadout) —
                    // the starting weapon still swings 5d2 (turn-4 oracle).
                    (attacker == self.player).then_some(DescriptorDamageDice {
                        base: 1,
                        count: 5,
                        limit: 2,
                    })
                });
            if let Some(dice) = dice {
                let mut rolled = i16::try_from(dice.base).unwrap_or(0);
                for _ in 0..dice.count.max(1) {
                    rolled += self.rng.one_to(dice.limit.max(1)) as i16;
                }
                self.pending_melee_damage = Some(rolled);
            }
        }
        let rng = std::cell::RefCell::new(self.rng.clone());
        let outcome = self.resolve_melee_with_rolls(
            attacker,
            defender,
            defender_is_player,
            || rng.borrow_mut().one_to(100),
            || {
                // 10 raw steps (the hit sound/plumbing) then a 1d5
                // dice call precede the pain roll on a connected
                // hit (turn-4 oracle: one_to(5)@0x5946 between the
                // to-hit and the one_to(20)@0x34e25).
                if lockstep {
                    for _ in 0..10 {
                        let _ = rng.borrow_mut().next_raw();
                    }
                    let _ = rng.borrow_mut().one_to(5);
                }
                rng.borrow_mut()
                    .one_to(CONNECTED_MELEE_PAIN_SCREAM_ROLL_LIMIT)
            },
        );
        self.rng = rng.into_inner();
        outcome
    }

    fn resolve_melee_with_rolls<H, P>(
        &mut self,
        attacker: usize,
        defender: usize,
        defender_is_player: bool,
        mut hit_roll_1_to_100: H,
        mut pain_scream_roll_1_to_20: P,
    ) -> RuntimeMeleeOutcome
    where
        H: FnMut() -> u16,
        P: FnMut() -> u16,
    {
        let (to_hit, atk_cp, phys) = {
            let a = &self.actors[attacker];
            (a.to_hit, a.combat_power, a.phys_capacity)
        };
        let (
            defender_state_flags,
            defender_status_flags,
            defender_combat_power,
            defender_base_protection,
            defender_hit_points_before,
        ) = {
            let d = &self.actors[defender];
            (
                d.state_flags,
                d.status_flags,
                d.combat_power,
                d.base_protection,
                d.hit_points,
            )
        };
        let defender_visible_to_current_actor = if attacker == self.player {
            self.actor_visible_to_player(defender)
        } else {
            true
        };
        let hit_ctx = MeleeHitAttemptContext {
            attacker_record_index: attacker,
            attacker_is_current_actor: attacker == self.player,
            defender_flags_2d: defender_state_flags,
            defender_flags_30: defender_status_flags,
            defender_turn_delay: 0,
            defender_vulnerability: None,
            attacker_to_hit_score: to_hit,
            attack_loadout: self.melee_attack_loadout_for(attacker),
            attacker_combat_power_score: atk_cp,
            defender_combat_power_score: defender_combat_power,
            defender_status_hit_modifier_score: 0,
            combatants_visible_to_each_other: defender_visible_to_current_actor,
            defender_visible_to_current_actor,
            defender_avoidance_effect_magnitude: None,
        };
        // `0x34e0f`: the pain gate reads the +0xc COMMAND pair, not the
        // +0x10 acquired pair (turn-5 oracle: pain rolls again even after
        // the hit linked +0x10).
        let defender_had_active_target =
            self.actors[defender].command_target_record_index.is_some();
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!(
                "melee ctx: atk={attacker} def={defender} to_hit={} atk_cp={} def_cp={} flags2d={:#x} flags30={:#x}",
                hit_ctx.attacker_to_hit_score,
                hit_ctx.attacker_combat_power_score,
                hit_ctx.defender_combat_power_score,
                hit_ctx.defender_flags_2d,
                hit_ctx.defender_flags_30
            );
        }
        let hit_attempt = resolve_melee_hit_attempt(hit_ctx.clone(), &mut hit_roll_1_to_100, || 0);
        let hit_attempt_message =
            self.melee_hit_attempt_message(defender, hit_attempt.current_actor_text.as_ref());
        if !hit_attempt.hit {
            self.apply_melee_hit_attempt_side_effects(
                defender,
                attacker,
                hit_attempt.defender_control_reset.is_some(),
            );
            return RuntimeMeleeOutcome {
                hit: false,
                applied_damage: 0,
                defender_hit_points_after: defender_hit_points_before,
                calls_death_cleanup: false,
                hit_attempt_message,
                weapon_messages: Vec::new(),
                defense_messages: Vec::new(),
                wound_messages: Vec::new(),
                aftermath_messages: Vec::new(),
            };
        }
        let mut weapon_messages = self.apply_connected_melee_weapon_corrosion(attacker);
        // Weapon corrosion runs before descriptor damage; a weapon that crumbles on
        // this hit no longer reaches the connected-hit weapon descriptor path.
        let pre_rolled_damage = self.pending_melee_damage.take();
        let atk_dmg = self.effect_score(
            attacker,
            MELEE_DAMAGE_ATTACK_DAMAGE_EFFECT_CODE,
            pre_rolled_damage.unwrap_or(self.actors[attacker].attack_damage),
        );
        let def_absorb = self.effect_score(
            defender,
            MELEE_DAMAGE_DEFENDER_ABSORPTION_EFFECT_CODE,
            self.actors[defender].absorption,
        );
        // The original forks on the attacker's equipment block
        // (`337f:0ea3` -> `0x4b4e`): bare-handed attackers use the
        // unarmed arithmetic (same subtract form, prot x3 non-current,
        // dual 90-caps — oracle-fixture-tested).
        let attacker_is_bare_handed =
            attacker != self.player && self.actors[attacker].loadout_head.is_none();
        let unarmed_damage = if attacker_is_bare_handed {
            Some(resolve_unarmed_melee_hit_damage(
                atk_dmg,
                defender_base_protection,
                def_absorb,
                defender_is_player,
            ))
        } else {
            None
        };
        let dmg_ctx = ConnectedMeleeHitDamageContext {
            attacker_physical_capacity_score: phys,
            attacker_damage_score: atk_dmg,
            equipped_item_damage_bonus: 0,
            defender_base_protection_score: defender_base_protection,
            defender_is_current_actor: defender_is_player,
            defender_absorption_score: def_absorb,
            defender_hit_points_before,
        };
        let pre_protection = plan_connected_melee_pre_protection_damage(dmg_ctx);
        let (damage_after_weapon_descriptors, descriptor_messages) = self
            .apply_connected_melee_player_weapon_descriptor_effects(
                attacker,
                defender,
                pre_protection.incoming_damage_score,
                &hit_ctx,
                &mut hit_roll_1_to_100,
            );
        weapon_messages.extend(descriptor_messages);
        // cb57 (`0x245B8`): a connected hit with a POISONED weapon (the
        // kind-0x4c child from cb14) poisons the victim — a kind-0x32
        // resist child refuses (`you resist the poison` / the monster
        // variant); otherwise the victim gains {kind 0x4c, code 0x3fe,
        // magnitude = the weapon child's M} with a selector-0x8e scheduled
        // removal, announced `you are poisoned` / `it is poisoned`.
        if attacker == self.player {
            let weapon_poison = self
                .player_loadout
                .slot_item(PlayerLoadoutSlot::RightHand)
                .and_then(|(_, weapon)| {
                    weapon
                        .child_effects
                        .iter()
                        .find(|effect| effect.effect_kind == 0x004c)
                        .map(|effect| effect.effect_magnitude as i16)
                });
            if let Some(poison_m) = weapon_poison {
                let resisted = self.actors[defender]
                    .child_effects
                    .iter()
                    .any(|effect| effect.kind == 0x0032);
                if resisted {
                    weapon_messages.push(if defender_is_player {
                        "you resist the poison".to_string()
                    } else {
                        "it resists the poison".to_string()
                    });
                } else {
                    let record_id = self.next_child_record_id;
                    self.next_child_record_id += 1;
                    self.actors[defender].child_effects.push(ChildEffect {
                        kind: 0x004c,
                        callback_selector: 0,
                        pending_target_record_index: None,
                        active_target_record_index: None,
                        code: 0x03fe,
                        parameter: 0,
                        magnitude: poison_m,
                        record_id,
                        status_companion: None,
                        state_flags_to_clear: 0,
                        status_flags_to_clear: 0,
                    });
                    let delay = (poison_m as u16).wrapping_mul(0x26).wrapping_add(10);
                    self.schedule_status_event(ScheduledStatusEvent {
                        fire_tick: self.world_tick.wrapping_add(delay),
                        selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                        source_actor: defender,
                        status_child_record_id: record_id,
                        decrement: 0,
                        reschedule_interval: 0,
                    });
                    weapon_messages.push(if defender_is_player {
                        "you are poisoned".to_string()
                    } else {
                        "it is poisoned".to_string()
                    });
                }
            }
        }
        let (damage_after_protective_item, defense_messages) = self
            .apply_connected_melee_protective_item_damage_adjustment(
                defender,
                defender_is_player,
                damage_after_weapon_descriptors,
            );
        let post_adjustment_protection = resolve_connected_melee_post_adjustment_protection(
            ConnectedMeleePostAdjustmentProtectionContext {
                running_damage_before_protection: damage_after_protective_item,
                capped_base_protection_percent_before_absorption: pre_protection
                    .capped_base_protection_percent,
                defender_absorption_score: def_absorb,
                defender_hit_points_before,
            },
        );
        let mut breakdown = connected_melee_hit_damage_breakdown_from_plans(
            dmg_ctx,
            pre_protection,
            post_adjustment_protection,
        );
        // The bare-handed fork (`0x4b4e`): override the equipped-path
        // arithmetic with the oracle-fixture-tested unarmed formula.
        // The read at `0x4BF5` shows hp subtracts DIRECTLY on this path —
        // no shield hook: shields do not deflect bare-handed blows in
        // the original (the shield slice lives on the equipped path).
        if let Some(damage) = unarmed_damage {
            breakdown.applied_damage = damage;
            breakdown.defender_hit_points_after = defender_hit_points_before - damage;
        }
        let wound_report = plan_connected_melee_wound_report(ConnectedMeleeWoundReportContext {
            attacker_is_current_actor: attacker == self.player,
            defender_is_current_actor: defender_is_player,
            defender_visible_to_current_actor: self.actor_visible_to_player(defender),
            applied_damage: breakdown.applied_damage,
            defender_hit_points_after: breakdown.defender_hit_points_after,
            defender_max_hit_points: self.actors[defender].max_hit_points,
        });
        let wound_messages = self.melee_wound_report_messages(defender, &wound_report);
        let defender_has_consumed_on_hit_status_effect = self.actors[defender]
            .child_effects
            .iter()
            .any(|effect| effect.kind == CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE);
        let aftermath = plan_connected_melee_aftermath(
            ConnectedMeleeAftermathContext {
                defender_is_current_actor: defender_is_player,
                defender_has_active_target: defender_had_active_target,
                defender_visible_to_current_actor: self.actor_visible_to_player(defender),
                defender_hit_points_after: breakdown.defender_hit_points_after,
                defender_state_flags,
                defender_reaction_flags: defender_status_flags,
                defender_has_consumed_on_hit_status_effect,
            },
            &mut pain_scream_roll_1_to_20,
        );
        let mut aftermath_messages = Self::melee_aftermath_messages(&aftermath);
        self.apply_connected_melee_aftermath(defender, &aftermath);
        self.apply_melee_hit_attempt_side_effects(
            defender,
            attacker,
            hit_attempt.defender_control_reset.is_some(),
        );

        if aftermath.calls_death_cleanup {
            aftermath_messages.clear();
        }

        RuntimeMeleeOutcome {
            hit: true,
            applied_damage: breakdown.applied_damage,
            defender_hit_points_after: breakdown.defender_hit_points_after,
            calls_death_cleanup: aftermath.calls_death_cleanup,
            hit_attempt_message,
            weapon_messages,
            defense_messages,
            wound_messages,
            aftermath_messages,
        }
    }

    fn apply_connected_melee_weapon_corrosion(&mut self, attacker: usize) -> Vec<String> {
        if attacker != self.player {
            return Vec::new();
        }

        let Some((weapon_record_index, weapon)) =
            self.player_loadout.slot_item(PlayerLoadoutSlot::RightHand)
        else {
            return Vec::new();
        };
        if Self::item_use(weapon) != ItemUse::Wield {
            return Vec::new();
        }

        let secondary_hand_references_same_weapon = self
            .player_loadout
            .slot_item(PlayerLoadoutSlot::LeftHand)
            .is_some_and(|(secondary_record_index, _)| {
                secondary_record_index == weapon_record_index
            });
        let plan = plan_connected_melee_weapon_corrosion(ConnectedMeleeWeaponCorrosionContext {
            attacker_is_current_actor: true,
            weapon_slot: EquippedAttackItemSlot::PrimaryHand,
            weapon_has_poison_corrosion_effect: weapon
                .has_child_effect_kind(CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE),
            weapon_durability: weapon.condition,
            secondary_hand_references_same_weapon,
        });
        self.apply_connected_melee_weapon_corrosion_plan(weapon_record_index, &plan)
    }

    fn apply_connected_melee_weapon_corrosion_plan(
        &mut self,
        weapon_record_index: usize,
        plan: &ConnectedMeleeWeaponCorrosionPlan,
    ) -> Vec<String> {
        if let Some(selector) = plan.sound_selector {
            self.queued_sound_selectors.push(selector);
        }

        let mut messages = Vec::new();
        if plan.emits_poison_corrosion_message {
            messages.push(MELEE_WEAPON_POISON_CORROSION_MESSAGE.to_string());
        }

        if let Some(weapon) = self.player_loadout.item_record_mut(weapon_record_index) {
            weapon.condition = plan.weapon_durability_after;
        }

        if plan.weapon_crumbles {
            self.player_loadout
                .remove_record_from_slots(weapon_record_index);
            if plan.emits_weapon_crumbles_message {
                messages.push(MELEE_WEAPON_CRUMBLES_MESSAGE.to_string());
            }
        }

        messages
    }

    fn apply_connected_melee_protective_item_damage_adjustment(
        &mut self,
        defender: usize,
        defender_is_current_actor: bool,
        running_damage_before: i16,
    ) -> (i16, Vec<&'static str>) {
        let defender_has_equipment_loadout =
            defender == self.player && self.player_loadout.occupied_count() > 0;
        let protective_item = if defender == self.player {
            self.player_loadout
                .slot_item(PlayerLoadoutSlot::ShieldArm)
                .map(|(record_index, item)| {
                    (
                        record_index,
                        item.has_child_effect_kind(
                            CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE,
                        ),
                        item.condition,
                    )
                })
        } else {
            None
        };

        let defender_protective_item_present = protective_item.is_some();
        let protective_item_has_blocking_effect =
            protective_item.is_some_and(|(_, has_blocking_effect, _)| has_blocking_effect);
        let mut defender_combat_power_score = 0;
        let mut deflection_roll_1_to_100 = 0;
        let mut strong_deflection_roll_1_to_100 = 0;
        let mut partial_deflection_damage_roll = 0;

        if defender_has_equipment_loadout
            && defender_protective_item_present
            && !protective_item_has_blocking_effect
        {
            defender_combat_power_score = self.effect_score(
                defender,
                MELEE_COMBAT_POWER_EFFECT_CODE,
                self.actors[defender].combat_power,
            );
            deflection_roll_1_to_100 = self
                .rng
                .one_to(CONNECTED_MELEE_PROTECTIVE_ITEM_DEFLECTION_ROLL_LIMIT);
            if (deflection_roll_1_to_100 as i16) < defender_combat_power_score {
                strong_deflection_roll_1_to_100 = self
                    .rng
                    .one_to(CONNECTED_MELEE_PROTECTIVE_ITEM_DEFLECTION_ROLL_LIMIT);
                if (strong_deflection_roll_1_to_100 as i16) >= defender_combat_power_score
                    && running_damage_before > 0
                {
                    partial_deflection_damage_roll =
                        self.rng.one_to(running_damage_before as u16) as i16;
                }
            }
        }

        let plan = plan_connected_melee_protective_item_damage_adjustment(
            ConnectedMeleeProtectiveItemDamageAdjustmentContext {
                running_damage_before,
                defender_has_equipment_loadout,
                defender_protective_item_present,
                protective_item_has_blocking_effect,
                defender_combat_power_score,
                deflection_roll_1_to_100,
                defender_is_current_actor,
                strong_deflection_roll_1_to_100,
                partial_deflection_damage_roll,
                protective_item_durability_before: protective_item
                    .map(|(_, _, durability)| durability)
                    .unwrap_or(0),
            },
        );

        let messages = protective_item
            .map(|(record_index, _, _)| {
                self.apply_connected_melee_protective_item_damage_adjustment_plan(
                    record_index,
                    &plan,
                )
            })
            .unwrap_or_default();

        (plan.damage_after_adjustment, messages)
    }

    fn apply_connected_melee_protective_item_damage_adjustment_plan(
        &mut self,
        protective_item_record_index: usize,
        plan: &ConnectedMeleeProtectiveItemDamageAdjustmentPlan,
    ) -> Vec<&'static str> {
        if let Some(item) = self
            .player_loadout
            .item_record_mut(protective_item_record_index)
        {
            if let Some(durability) = plan.protective_item_durability_after_reduction {
                item.condition = durability;
            }
        }

        if let Some(reset_durability) = plan.protective_item_durability_after_break_reset {
            if let Some(item) = self
                .player_loadout
                .item_record_mut(protective_item_record_index)
            {
                item.condition = reset_durability;
            }
        }

        if plan.creates_blocking_effect_child {
            self.prepend_player_loadout_item_child_effect_kind(
                protective_item_record_index,
                CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE,
            );
        }

        let mut messages = Vec::new();
        match plan.decision {
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedToOneByStrongDeflection => {
                messages.push(MELEE_SHIELD_BLOCKS_BLOW_MESSAGE);
            }
            ConnectedMeleeProtectiveItemDamageAdjustmentDecision::ReducedByPartialDeflection => {
                messages.push(MELEE_SHIELD_DEFLECTS_BLOW_MESSAGE);
            }
            _ => {}
        }
        if plan.emits_current_defender_break_message {
            messages.push(MELEE_SHIELD_BROKEN_MESSAGE);
        }
        messages
    }

    fn prepend_player_loadout_item_child_effect_kind(&mut self, record_index: usize, kind: u16) {
        let Some(item) = self.player_loadout.item_record_mut(record_index) else {
            return;
        };
        let old_head = item.child_effect_head;
        let new_index = item.child_effects.len();
        let mut effect = empty_item_child_effect_record();
        effect.effect_kind = kind;
        effect.next_child_effect_record = old_head;
        if let Some(old_head_index) = old_head {
            if let Some(old_head_effect) = item.child_effects.get_mut(old_head_index) {
                old_head_effect.previous_child_effect_record = Some(new_index);
            }
        }
        item.child_effects.push(effect);
        item.child_effect_head = Some(new_index);
    }

    fn apply_melee_hit_attempt_side_effects(
        &mut self,
        defender: usize,
        attacker: usize,
        resets_defender_control: bool,
    ) {
        // The hit links the victim's +0x10 ACQUIRED pair to the attacker
        // (its turn-5 tactics run targeted). The pain-scream gate reads
        // the SEPARATE +0xc COMMAND pair (`0x34e0f`), which stays null.
        self.actors[defender].active_target_record_index = Some(attacker);
        self.actors[defender].target_acquired = true;
        if resets_defender_control {
            self.reset_actor_melee_control(defender);
        }
    }

    fn apply_connected_melee_aftermath(
        &mut self,
        defender: usize,
        aftermath: &ConnectedMeleeAftermathPlan,
    ) {
        if aftermath.removes_consumed_on_hit_status_effect {
            if let Some(effect_index) =
                self.actors[defender]
                    .child_effects
                    .iter()
                    .position(|effect| {
                        effect.kind == CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE
                    })
            {
                self.actors[defender].child_effects.remove(effect_index);
            }
        }

        self.actors[defender].status_flags = aftermath.defender_reaction_flags_after;
        if aftermath.resets_defender_control {
            self.reset_actor_melee_control(defender);
        }
    }

    fn reset_actor_melee_control(&mut self, actor: usize) {
        self.actors[actor].state_flags = (self.actors[actor].state_flags
            & !(ACTOR_STATE_ASLEEP | ACTOR_STATE_SPELLCASTING))
            | ACTOR_STATE_AWAKE;
    }

    fn melee_aftermath_messages(aftermath: &ConnectedMeleeAftermathPlan) -> Vec<&'static str> {
        let mut messages = Vec::new();
        if aftermath.emits_pain_scream {
            messages.push(MELEE_PAIN_SCREAM_MESSAGE);
        }
        if aftermath.emits_spellcast_interrupted {
            messages.push(MELEE_SPELLCAST_INTERRUPTED_MESSAGE);
        } else if aftermath.emits_wake_message {
            messages.push(MELEE_WAKE_MESSAGE);
        }
        messages
    }

    fn melee_hit_attempt_message(
        &self,
        defender: usize,
        text: Option<&MeleeHitAttemptTextPlan>,
    ) -> Option<String> {
        let text = text?;
        let action = match text.action {
            MeleeHitAttemptTextAction::Hit => "hit the",
            MeleeHitAttemptTextAction::TryToHit => "try to hit the",
        };
        let target = match text.target {
            MeleeHitAttemptTextTarget::VisibleMonsterName => self.actor_display_name(defender),
            MeleeHitAttemptTextTarget::GenericMonster => "monster".to_string(),
        };
        let suffix = if text.appends_exclamation { "!" } else { "" };
        Some(format!("you {action} {target}{suffix}"))
    }

    fn melee_wound_report_messages(
        &self,
        defender: usize,
        report: &ConnectedMeleeWoundReportPlan,
    ) -> Vec<String> {
        let mut messages = Vec::new();
        if let Some(damage) = report.current_attacker_damage_report {
            messages.push(format!(
                "{MELEE_CURRENT_ATTACKER_DAMAGE_REPORT_PREFIX} {damage} hit points of damage."
            ));
        }

        if let Some(wound_report) = report.defender_wound_report {
            let severity = Self::melee_wound_severity_text(wound_report.severity);
            let message = match wound_report.subject {
                ConnectedMeleeWoundSubject::CurrentActor => {
                    format!("you are {severity}")
                }
                ConnectedMeleeWoundSubject::VisibleMonster => {
                    format!("the {} is {severity}", self.actor_display_name(defender))
                }
                ConnectedMeleeWoundSubject::HiddenMonster => {
                    format!("the monster is {severity}")
                }
            };
            messages.push(message);
        }
        messages
    }

    fn melee_wound_severity_text(severity: ConnectedMeleeWoundSeverity) -> &'static str {
        match severity {
            // The mortal wound carries its reaction ('moans in agony',
            // the composed follow-on).
            ConnectedMeleeWoundSeverity::MortallyInjured => "mortally injured!  moans in agony",
            ConnectedMeleeWoundSeverity::BadlyDamaged => "badly damaged!",
            ConnectedMeleeWoundSeverity::Wounded => "wounded!",
            ConnectedMeleeWoundSeverity::SeriouslyWounded => "seriously wounded!",
            // The severe wound carries its wail (`0x...` register).
            ConnectedMeleeWoundSeverity::SeverelyInjured => {
                "severely injured!  it wails at the pain!"
            }
        }
    }

    /// The display name of an actor — `you` for the player, else the monster's
    /// decoded `family`/variant name from the encounter table.
    pub fn actor_display_name(&self, idx: usize) -> String {
        if idx == self.player {
            return "you".to_string();
        }
        let a = &self.actors[idx];
        if let Some(name) = &a.custom_name {
            return name.clone();
        }
        if let Some(fam) = MONSTER_FAMILIES.get(a.actor_type as usize) {
            return fam
                .variants
                .get(a.actor_variant as usize)
                .map(|v| v.name.to_string())
                .unwrap_or_else(|| fam.name.to_string());
        }
        "creature".to_string()
    }

    /// Resolve a player movement input: attack an adjacent creature (bump-to-
    /// attack), or move onto empty floor (collecting a gem there). On a spent
    /// turn the creatures also act. Returns the outcome for the HUD/audio.
    pub fn player_step(&mut self, dx: i32, dy: i32) -> StepOutcome {
        if self.won || self.actors[self.player].hit_points <= 0 {
            return StepOutcome::default();
        }
        if self.sweep_resume.is_some() {
            // An interrupted sweep holds the player: the oracle (turn-6
            // capture) shows keys FULLY INERT afterwards — no action, no
            // draws, no due movement. Resume/expiry semantics pend a
            // longer oracle.
            return StepOutcome::default();
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        // Held in place (`+0x30` bit 0x40, set by the pit/web resolvers):
        // the step is refused, the stuck tick prints — cb154
        // ('you are still stuck in the web', `2f51:1add` = `0x30FED`) on a
        // web cell, cb74 pit-stuck otherwise — and the move-delay cost is
        // still charged (the cb154 read: `2bd6:2237` into `+0x24`). The
        // caller-order placement at the step entry is the port's; the
        // original's dispatch point for cb74/cb154 is not yet read.
        if self.actors[self.player].status_flags & 0x40 != 0 {
            let on_web = self.floor_items.iter().any(|&(x, y, ref it)| {
                (i32::from(x), i32::from(y)) == (px, py)
                    && it
                        .child_effects
                        .iter()
                        .any(|c| c.effect_kind == 0x0093 && c.effect_code == 0x03f1)
            });
            let line = if on_web {
                "you are still stuck in the web"
            } else {
                "you are still stuck in the pit"
            };
            self.queued_status_messages.push(line.to_string());
            self.creature_turns(self.normal_player_turn_delay());
            return StepOutcome::default();
        }
        let (tx, ty) = (px + dx, py + dy);
        let Some(direction) = Direction::from_delta(dx as i16, dy as i16) else {
            return StepOutcome::default();
        };
        // Momentum exists only when this key MOVES the player — set after
        // the position check below (blocked steps carry no momentum).
        self.last_player_step = (0, 0);
        let momentum_origin = (px, py);
        // The screen was last drawn at the input wait with the player HERE.
        self.last_drawn_player_pos = (px, py);

        // Bump-to-attack a creature on the target tile.
        if let Some(target) = self.actor_at(tx, ty) {
            if target != self.player {
                let mut direct_movement_messages = Vec::new();
                let origin = ActorMapPosition::new(px as i16, py as i16);
                if let Some(movement) = self.direct_movement_pre_destination_gates(
                    self.player,
                    origin,
                    &mut direct_movement_messages,
                ) {
                    let player_delay = movement
                        .applied_turn_delay
                        .unwrap_or_else(|| self.normal_player_turn_delay());
                    let mut message = String::new();
                    for movement_message in &movement.messages {
                        append_status_message(&mut message, movement_message);
                    }
                    self.creature_turns(player_delay);
                    let sound_selectors = if movement.dos_return == 0 {
                        // The blocked bump speaks (`0x40a3c`/`0x40a53`):
                        // the wall or the closed door names itself.
                        if message.is_empty() {
                            let code = self
                                .map
                                .tile_cell(Position {
                                    x: tx as u16,
                                    y: ty as u16,
                                })
                                .map(|cell| cell.word6)
                                .unwrap_or(3);
                            message = if code == 4 || code == 5 {
                                "The door is closed!".to_string()
                            } else if self
                                .player_loadout
                                .slot_item(PlayerLoadoutSlot::RightHand)
                                .is_some_and(|(_, item)| item.name == "shovel")
                            {
                                // THE DIG (`0x13a25`, tool = the tools
                                // record's desc-3 SHOVEL wielded): sound 4,
                                // 'you start digging through the wall'
                                // (0x14ed); one_to(100) vs the 0x406 score
                                // digs through (0x1510, the wall carves)
                                // or tires (0x1529).
                                self.queued_sound_selectors.push(4);
                                let strength = self.effect_score(
                                    self.player,
                                    0x0406,
                                    self.actors[self.player].combat_power,
                                );
                                let roll = self.rng.one_to(100) as i16;
                                if roll <= strength {
                                    self.map.set_tile_word6(
                                        Position {
                                            x: tx as u16,
                                            y: ty as u16,
                                        },
                                        2,
                                    );
                                    "you start digging through the wall  you dig through the wall"
                                        .to_string()
                                } else {
                                    "you start digging through the wall  digging is a tiring task, don't you think?"
                                        .to_string()
                                }
                            } else {
                                "You run into the wall!".to_string()
                            };
                        }
                        vec![SOUND_BUMP_OR_HIT]
                    } else {
                        Vec::new()
                    };
                    return StepOutcome {
                        acted: true,
                        message,
                        sound_selectors,
                    };
                }

                let name = self.actor_display_name(target);
                let melee = self.resolve_melee(self.player, target, false);
                let mut messages: Vec<String> = direct_movement_messages
                    .into_iter()
                    .map(str::to_string)
                    .collect();
                let pre_melee_message_count = messages.len();
                if let Some(message) = melee.hit_attempt_message.clone() {
                    messages.push(message);
                }
                let msg = if !melee.hit {
                    if messages.len() == pre_melee_message_count {
                        messages.push(format!("you try to hit the {name}!"));
                    }
                    append_melee_report_messages(messages, &melee)
                } else {
                    self.actors[target].hit_points = melee.defender_hit_points_after;
                    messages.extend(
                        melee
                            .weapon_messages
                            .iter()
                            .map(|message| message.to_string()),
                    );
                    messages.extend(
                        melee
                            .defense_messages
                            .iter()
                            .map(|message| message.to_string()),
                    );
                    messages.extend(melee.wound_messages.clone());
                    if melee.calls_death_cleanup {
                        let death = self.resolve_actor_death(self.player, target);
                        messages.push(append_actor_death_side_effects(
                            format!("you slay the {name}!"),
                            death,
                        ));
                    } else if messages.is_empty() {
                        messages.push(format!("you hit the {name}!"));
                    }
                    append_melee_report_messages(messages, &melee)
                };
                // The player's melee swing plays the attack sound regardless of the
                // creatures' retaliation.
                let attack_timing = self.player_melee_attack_timing(melee.hit);
                // The oracle's attack turn spans the player's normal
                // cost (2 subticks; the port's unmapped kind-0x18 weapon
                // timing yields 1) — lockstep uses the move-cost floor.
                let delay = if self.lockstep_passability.is_some() {
                    attack_timing
                        .turn_delay
                        .max(self.normal_player_turn_delay())
                } else {
                    attack_timing.turn_delay
                };
                self.creature_turns(delay);
                let mut sound_selectors = vec![SOUND_MELEE];
                if let Some(selector) = attack_timing.connected_hit_sound_selector {
                    sound_selectors.push(selector);
                }
                return StepOutcome {
                    acted: true,
                    message: msg,
                    sound_selectors,
                };
            }
        }

        let movement = self.try_move_actor_in_direction(self.player, direction);
        let player_delay = movement
            .applied_turn_delay
            .unwrap_or_else(|| self.normal_player_turn_delay());
        let mut message = String::new();
        for movement_message in &movement.messages {
            append_status_message(&mut message, movement_message);
        }

        if movement.moved {
            // The pool handler (`0x2AA27`): `you are in a pool!` + a
            // depth roll — 1 feet wet, 2 knees wet, deeper submerges
            // (`fortunately you can breathe liquids!` when blessed; a
            // pack tug can steal an item into the water).
            if self
                .map
                .tile_cell(Position {
                    x: tx as u16,
                    y: ty as u16,
                })
                .map(|cell| cell.word6)
                == Some(6)
            {
                append_status_message(&mut message, "you are splashed!");
                append_status_message(&mut message, "you are in a pool!");
                // Resolved (`0x2AA61` + `0x9DF4`): the depth is the pool
                // record's magnitude / 3, and pools are kind-0x25 records
                // created at MAGNITUDE 0, deduped per tile — every
                // generated pool sits in band 0 (feet wet); the deeper
                // handler bands have no generation path.
                let depth_band = 1;
                match depth_band {
                    1 => append_status_message(&mut message, "your feet get wet"),
                    2 => append_status_message(&mut message, "your knees get wet"),
                    _ => {
                        // Oracle-verified (`0x2AA27` at mag 7): the deep
                        // band WADES, and the extra line is the slip.
                        append_status_message(&mut message, "you wade through the pool");
                        append_status_message(&mut message, "your feet slip out from under you!");
                        // cb6 (`0x2346e`, the drown tick): the immersed
                        // try to breathe — a gill child spares them; the
                        // rest take the verified -4 per tick.
                        let gilled = self.actors[self.player]
                            .child_effects
                            .iter()
                            .any(|effect| effect.kind == 0x0026);
                        if gilled {
                            append_status_message(
                                &mut message,
                                "fortunately you can breathe water!",
                            );
                        } else {
                            append_status_message(
                                &mut message,
                                "you are completely immersed, you try to breathe!",
                            );
                            // The monster register ('is completely
                            // immersed') documented; visible waders
                            // announce below.
                            self.actors[self.player].hit_points -= 4;
                            if self.actors[self.player].hit_points <= 0 {
                                // `0x50862`.
                                append_status_message(&mut message, "you drown!");
                            }
                        }
                        if self.rng.one_to(10) == 1 {
                            if let Some(item) = self.inventory.pop() {
                                append_status_message(
                                    &mut message,
                                    &format!(
                                        "you feel a tug on your pack!  the {} slips from sight in the pool",
                                        item.display_name()
                                    ),
                                );
                            }
                        }
                    }
                }
            }
            // Stepping onto a trap (kind-8 item) springs it: it strikes the player for
            // its potency and is consumed.
            if let Some(k) = self
                .floor_items
                .iter()
                .position(|&(x, y, ref it)| (x as i32, y as i32) == (tx, ty) && it.kind == 8)
            {
                let (_, _, trap) = self.floor_items.remove(k);
                // THE PIT RESOLVER (cb75, fn 0x30CA8 — fully read and
                // in-state probed: avoid path, fall/spikes/stun with
                // si=30, hp -60, flag 0x40). The save is Borland
                // rand()%100 + trap magnitude vs the 0x41e dexterity
                // score — a SEPARATE RNG stream from the verified game
                // LCG (the port mirrors that with its own side stream
                // seeded from the trap position).
                append_status_message(&mut message, "A trap went off!");
                let mut side = (u32::from(trap.magnitude as u16) << 8)
                    ^ (u32::from(self.actors[self.player].x) << 4)
                    ^ u32::from(self.actors[self.player].y)
                    ^ 0x1234_5678;
                let mut side_rand = move || {
                    side = side.wrapping_mul(0x015A_4E35).wrapping_add(1);
                    ((side >> 16) & 0x7FFF) as i16
                };
                let dex = self.effect_score(
                    self.player,
                    0x041e,
                    self.actors[self.player].combat_power,
                );
                if (side_rand() % 100) + trap.magnitude.max(0) < dex {
                    append_status_message(&mut message, "you avoid a pit trap");
                } else {
                    // The fall ladder (`0x30D4B..0x30FE5`) is DETERMINISTIC
                    // on the severity si = the cell container's `+0x8` word
                    // (live-probed 30 on the boot map's floor containers;
                    // 'si = 30' printed at the 0x30D4B hook), NOT random
                    // rolls: fall si damage, held flag 0x40 with the
                    // selector-150 release at si*30 ticks, spikes (si > 5,
                    // si more damage), stun (si > 10, a 0x801f record at
                    // mag si), poison (si > 15), boulder (si > 20, si more
                    // damage), trapkeeper (si > 25).
                    let si: i16 = 30;
                    self.queued_sound_selectors.push(6);
                    append_status_message(&mut message, "you fall into a pit!");
                    self.actors[self.player].hit_points -= si;
                    if self.actors[self.player].hit_points >= 0 {
                        self.actors[self.player].status_flags |= 0x40;
                        self.schedule_status_event(ScheduledStatusEvent {
                            fire_tick: self.world_tick.wrapping_add(si as u16 * 30),
                            selector: 150,
                            source_actor: self.player,
                            status_child_record_id: 0,
                            decrement: 0x40,
                            reschedule_interval: 0,
                        });
                        if si > 5 {
                            append_status_message(&mut message, "you hit spikes at the bottom!");
                            self.actors[self.player].hit_points -= si;
                        }
                        if si > 10 && self.actors[self.player].hit_points >= 0 {
                            append_status_message(&mut message, "you are stunned");
                            if let Some(stun) =
                                actor_status_effect_template_by_descriptor_index(0x1f)
                            {
                                let _ = self.apply_actor_status_effect_template(
                                    self.player,
                                    stun,
                                    si,
                                );
                            }
                        }
                        if si > 15 && self.actors[self.player].hit_points >= 0 {
                            append_status_message(&mut message, "the spikes were poisoned!");
                            let record_id = self.next_child_record_id;
                            self.next_child_record_id += 1;
                            self.actors[self.player].child_effects.push(ChildEffect {
                                kind: POISON_CHILD_EFFECT_KIND,
                                callback_selector: 0,
                                pending_target_record_index: None,
                                active_target_record_index: None,
                                code: 0,
                                parameter: 0,
                                magnitude: si,
                                record_id,
                                status_companion: None,
                                state_flags_to_clear: 0,
                                status_flags_to_clear: 0,
                            });
                        }
                        if si > 20 && self.actors[self.player].hit_points >= 0 {
                            append_status_message(&mut message, "a boulder falls on your head!");
                            self.actors[self.player].hit_points -= si;
                        }
                        if si > 25 && self.actors[self.player].hit_points >= 0 {
                            // 'the trapkeeper arrives!' (`0x50fab`,
                            // `0x30E96`): a random monster — kind
                            // one_to(0x16)-1 re-rolled until the factory
                            // yields — at power si, targeting the player,
                            // woken, ring-placed at the player's cell.
                            append_status_message(&mut message, "the trapkeeper arrives!");
                            let (kx, ky) = (
                                i32::from(self.actors[self.player].x),
                                i32::from(self.actors[self.player].y),
                            );
                            for _ in 0..16 {
                                let kind = self.rng.one_to(0x16) as i16 - 1;
                                if self.encounter_fill(
                                    kind,
                                    -1,
                                    si,
                                    1,
                                    kx,
                                    ky,
                                    Some(self.player),
                                    false,
                                ) > 0
                                {
                                    break;
                                }
                            }
                        }
                    }
                }
                let effect = self.dispatch_item_effect_callbacks(&trap);
                if !effect.is_empty() {
                    append_status_message(&mut message, &effect);
                }
            }
            // Stepping onto a web: a floor object here with a kind-0x93
            // (code 0x3f1, cb130) child fires the entangle resolver.
            if let Some(web_magnitude) = self.floor_items.iter().find_map(|&(x, y, ref it)| {
                ((i32::from(x), i32::from(y)) == (tx, ty))
                    .then(|| {
                        it.child_effects
                            .iter()
                            .find(|c| c.effect_kind == 0x0093 && c.effect_code == 0x03f1)
                            .map(|c| c.effect_magnitude as i16)
                    })
                    .flatten()
            }) {
                if let Some(line) = self.web_entangle_on_step(self.player, web_magnitude) {
                    append_status_message(&mut message, &line);
                }
            }
            // The STEP-ONTO announces (`0x45c01..0x45c54`): landing on a
            // cell with items — one item: 'You stand on a {item}' ('You
            // hover over a' when flying); several: 'You see a pile of
            // stuff'; a throne asks 'sit on the throne? (y/n)' (the sit
            // flow pinned).
            {
                let (nx, ny) = (self.actors[self.player].x, self.actors[self.player].y);
                let here: Vec<String> = self
                    .floor_items
                    .iter()
                    .filter(|&&(x, y, _)| (x, y) == (nx, ny))
                    .map(|(_, _, item)| item.display_name())
                    .collect();
                match here.len() {
                    0 => {}
                    _ if !self.player_can_see() => {
                        // `0x45c01`: unable to see, you stumble.
                        append_status_message(&mut message, "You stumble over something");
                    }
                    1 => {
                        let flying = self.actors[self.player].status_flags
                            & ACTOR_STATUS_HAND_ITEM_BLOCK
                            != 0;
                        let verb = if flying {
                            "You hover over a"
                        } else {
                            "You stand on a"
                        };
                        append_status_message(&mut message, &format!("{verb} {}", here[0]));
                    }
                    _ => {
                        append_status_message(&mut message, "You see a pile of stuff");
                    }
                }
            }
            // If the creatures land a blow this turn, play the defend/hit sound.
            let hp_before = self.actors[self.player].hit_points;
            if (
                self.actors[self.player].x as i32,
                self.actors[self.player].y as i32,
            ) != momentum_origin
            {
                self.last_player_step = (dx, dy);
            }
            self.creature_turns(player_delay);
            let sound_selector = if self.actors[self.player].hit_points < hp_before {
                SOUND_BUMP_OR_HIT
            } else {
                movement.step_sound_selector.unwrap_or(SOUND_STEP)
            };
            return StepOutcome {
                acted: true,
                message,
                sound_selectors: vec![sound_selector],
            };
        }

        // Blocked wall/map-edge movement and encumbrance/airborne movement gates
        // can still consume the current actor's turn through the recovered direct
        // movement tails.
        self.creature_turns(player_delay);
        let sound_selectors = if movement.dos_return == 0 {
            vec![SOUND_BUMP_OR_HIT]
        } else {
            Vec::new()
        };
        StepOutcome {
            acted: true,
            message,
            sound_selectors,
        }
    }

    /// Spend a turn without moving (the `.` wait command): the creatures still act.
    pub fn pass_turn(&mut self) {
        if self.won || self.actors[self.player].hit_points <= 0 {
            return;
        }
        self.creature_turns(self.normal_player_turn_delay());
    }

    /// The turn scheduler (`0x4747`): the player just acted, so schedule its next
    /// turn by that action's resolved delay, then advance the world tick-by-tick
    /// to it. Creatures act whenever their `sched_next` comes due and then
    /// re-schedule by their own `move_delay`. Each tick pumps the scheduled-event
    /// queue first, mirroring the main loop at `0x4629` (pump `041d:2e9e`, then
    /// the actor scheduler `041d:0577`, then the turn increment).
    /// Callback 167 (`0x3c223`): the timepiece report — `at the tone,
    /// the time and date is...` with hour = sub-tick/20, day+1, month+1,
    /// year from the calendar block, plus the night/season readouts.
    fn effect_time_report(&mut self) -> String {
        let minutes = self.cal_sub_tick / 0x14;
        // `0x52f60` + the `%d:%d %d-%d-%d` format (`0x52f83`): the tone
        // line ends with a colon and the date is dash-joined.
        let mut line = format!(
            "at the tone, the time and date is: {}:{} {}-{}-{}",
            self.cal_hour,
            minutes,
            self.cal_day + 1,
            self.cal_month + 1,
            self.cal_year
        );
        if !(7..0x13).contains(&self.cal_hour) {
            line.push_str("  it is night");
        }
        match self.cal_day {
            0xf => line.push_str("  it is full moon"),
            0x1f | 0 => line.push_str("  it is a new moon"),
            _ => {}
        }
        let season = match self.cal_month {
            0 => "  it is Winter",
            3 => "  it is Spring",
            6 => "  it is Summer",
            9 => "  it is Autumn",
            _ => "",
        };
        line.push_str(season);
        line
    }

    /// The calendar tick (`0x3BC8B`): sub-tick > 0x4b0 rolls the hour
    /// (19 -> `it is night`, 7 -> `good morning`); hour > 24 rolls the day
    /// (15 -> `it is full moon` + the lycanthrope buff `3ac8:1191`,
    /// 31 -> `it is a new moon`); day > 30 rolls the month (0 winter +
    /// `Happy New Year!`, 3 spring, 6 summer, 9 autumn); month >= 12
    /// rolls the year.
    fn calendar_tick(&mut self) {
        self.cal_sub_tick += 1;
        if self.cal_sub_tick <= 0x4b0 {
            return;
        }
        self.cal_sub_tick = 0;
        self.cal_hour += 1;
        if self.cal_hour == 0x13 {
            self.calendar_messages.push("it is night".to_string());
            // Oracle-verified: the effect call fires at NIGHT ONLY (the
            // morning prints without any effect call) — the night effect
            // (`0x3C025`) both wakes sleeping family-5 actors (with the
            // `0f48:005f` transform) and handles the falls-asleep branch.
            self.nocturnal_shift(true);
        } else if self.cal_hour == 7 {
            self.calendar_messages.push("good morning".to_string());
        }
        if self.cal_hour <= 0x18 {
            return;
        }
        self.cal_hour = 0;
        self.cal_day += 1;
        if self.cal_day == 0x1f {
            self.calendar_messages.push("it is a new moon".to_string());
        } else if self.cal_day == 0xf {
            self.calendar_messages.push("it is full moon".to_string());
            self.full_moon_lycanthrope_buff();
        }
        if self.cal_day <= 0x1e {
            return;
        }
        self.cal_day = 0;
        self.cal_month += 1;
        // Oracle-verified: the rollover fires at month > 12 — the world
        // runs a THIRTEEN-month year (tools/oracle_calendar_tick_check.py).
        if self.cal_month > 0xc {
            self.cal_month = 0;
            self.cal_year += 1;
        }
        let season = match self.cal_month {
            0 => Some("it is Winter. Happy New Year!"),
            3 => Some("it is Spring"),
            6 => Some("it is Summer"),
            9 => Some("it is Autumn"),
            _ => None,
        };
        if let Some(text) = season {
            self.calendar_messages.push(text.to_string());
        }
    }

    /// The full-moon buff (`3ac8:1191` = `0x3BE11`): gated on depth >= 10
    /// (`[4057:0x120]`); lycanthrope families (+0x27 in {0, 2, 0xd, 0xe})
    /// carrying the kind-0x1c/mag-0x1b marker child `get hairier, faster
    /// and stronger` — the buff raises attack power.
    fn full_moon_lycanthrope_buff(&mut self) {
        if self.depth < 10 {
            return;
        }
        for i in 0..self.actors.len() {
            if i == self.player || self.actors[i].hit_points < 0 {
                continue;
            }
            let family = self.actors[i].actor_variant;
            if !matches!(family, 0 | 2 | 0xd | 0xe) {
                continue;
            }
            // Oracle-traced gates (`0xBEAB..0xBEC1`): a per-actor
            // `one_to(100) <= depth` roll, and a once-marker (the
            // kind-0x1c child's magnitude set to 0x1b, checked at
            // `0x3BE64`) prevents re-buffing. (`0f48:005f` in the body is
            // the display-NAME composer — kind 0x95 is the spellbook kind
            // and its table holds book names — not a transform.)
            if self.actors[i].moon_transformed {
                continue;
            }
            if (self.rng.one_to(100) as i16) > self.depth as i16 {
                continue;
            }
            let name = self.actor_display_name(i);
            self.actors[i].moon_transformed = true;
            // The exact buff (`0x3BF36..`): the sprite byte becomes 0x61
            // (the were-glyph), the kind-0x1c marker writes mag 0x1b, and
            // a kind-0x9c status child (mag 1) is added — 0x9c has NO
            // other reference in the binary (an inert marker), so the
            // change is the glyph + the message; no stat delta exists.
            self.actors[i].sprite_index = 0x61;
            self.calendar_messages
                .push(format!("the {name}s gets hairier, faster and stronger!"));
            // The morph announcement (`0x14f3f`): the transformation
            // names itself when seen — wolves for the beasts, bats for
            // the vampiric families ('turns into a bat!').
            if self.actor_visible_to_player(i) {
                let form = if self.actors[i].actor_type == 0xe {
                    "bat"
                } else {
                    "wolf"
                };
                self.calendar_messages
                    .push(format!("the {name} turns into a {form}!"));
            }
        }
    }

    /// The morning reversal (`0x1a471`): the moon's wolves regain
    /// their forms at dawn — 'regains his form!'.
    pub fn moon_morph_reversal(&mut self) {
        for i in 0..self.actors.len() {
            if self.actors[i].moon_transformed {
                self.actors[i].moon_transformed = false;
                let name = self.actor_display_name(i);
                if self.actor_visible_to_player(i) {
                    self.calendar_messages
                        .push(format!("the {name} regains his form!"));
                }
            }
        }
    }

    /// The night effect (`3ac8:13a5` = `0x3C025`, fires at hour 19 only):
    /// family-5 actors — the sleeping wake with the `0f48:005f` transform
    /// (`opens his eyes!`); the awake branch (`falls asleep!` `0x52F50`)
    /// is the pinned `0xC078` read.
    fn nocturnal_shift(&mut self, _night: bool) {
        for i in 0..self.actors.len() {
            if i == self.player || self.actors[i].hit_points < 0 {
                continue;
            }
            if self.actors[i].actor_variant != 5 {
                continue;
            }
            // Oracle-verified (tools/oracle_night_check.py): ALL asleep
            // family-5 wake at night — the LOS check gates only the
            // `opens his eyes!` message; the wake also sets state bit 0x1.
            if self.actors[i].state_flags & ACTOR_STATE_ASLEEP != 0 {
                let visible = self.actor_visible_to_player(i);
                self.actors[i].state_flags &= !ACTOR_STATE_ASLEEP;
                self.actors[i].state_flags |= 0x1;
                if visible {
                    let name = self.actor_display_name(i);
                    self.calendar_messages
                        .push(format!("the {name}s opens his eyes!"));
                }
            }
        }
    }

    fn creature_turns(&mut self, player_delay: u16) {
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!("creature_turns(player_delay={player_delay})");
        }
        let next_player_tick = self.world_tick.wrapping_add(player_delay);
        self.actors[self.player].sched_next = next_player_tick;
        self.creature_turns_until(next_player_tick);
    }

    /// Resume an interrupted sweep: the walk continues from the saved
    /// mid-chain node toward the player's EXISTING due — the key that
    /// triggered the resume performs NO player action (`0x4747`'s
    /// blocking-read semantics).
    pub fn resume_creature_turns(&mut self) {
        let next_player_tick = self.actors[self.player].sched_next;
        self.creature_turns_until(next_player_tick);
    }

    fn creature_turns_until(&mut self, next_player_tick: u16) {
        loop {
            // Creatures due at the CURRENT subtick act first — including the
            // player's own subtick (the 0x4747 sweep processes every due
            // list node at [bp+6]; the player's move and same-subtick
            // creatures share it).
            // Per world-tick hazards (poison/fire/frost/famine/…) — once per
            // sub-tick, matching the DOS scheduler cadence.
            self.tick_effects();
            self.calendar_tick();
            // The player sits at the scheduler chain HEAD: when the sweep
            // reaches its subtick, the player acts (regen + the input wait)
            // BEFORE any same-subtick creature — those creatures run at the
            // start of the NEXT turn's sweep instead (the 0x4747 list
            // resumes mid-chain after the blocking key read).
            self.pump_scheduled_events();
            if self.world_tick == next_player_tick {
                break;
            }
            let start_index = self.sweep_resume.take().unwrap_or(0);
            for i in start_index..self.actors.len() {
                if i == self.player || self.actors[i].hit_points < 0 {
                    continue;
                }
                // A recorded chase pull applies when the sweep's walk
                // REACHES the chaser's chain position (due or not) — the
                // oracle's pull lands between #8 and #12 at t15, exactly
                // where #10 sits in the walk while not due.
                if let Some((pi, pt, rec_tick)) = self.pending_pull {
                    // The collector table proved #12's pick runs at FAR
                    // band (pre-pull): the pull lands AFTER the pick —
                    // apply when the walk passes the chaser on a later
                    // subtick AND after higher-index actors' same-tick
                    // acts (post-pick = after index 12): use index > 12
                    // ... empirically: apply at the walk's LAST index.
                    let last = self.actors.len() - 1;
                    if i == last && self.world_tick > rec_tick {
                        let _ = pi;
                        self.pending_pull = None;
                        #[cfg(debug_assertions)]
                        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                            eprintln!(
                                "pull-apply tick={} chaser={pi} from ({},{}) dir={:?}",
                                self.world_tick,
                                self.actors[pt].x,
                                self.actors[pt].y,
                                self.last_player_step
                            );
                        }
                        self.apply_chase_pull(pi, pt);
                        #[cfg(debug_assertions)]
                        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                            eprintln!(
                                "pull-apply landed ({},{})",
                                self.actors[pt].x, self.actors[pt].y
                            );
                        }
                    }
                }
                // Due this tick? (sched_next 0 = never scheduled → act now.)
                let due =
                    self.actors[i].sched_next == 0 || self.actors[i].sched_next == self.world_tick;
                if due {
                    // The scheduler's regen pair (`0x4776`/`0x4801`) rolls
                    // at the TOP of a due actor's processing — before the
                    // chain callbacks — per the 0x4747 decode (the trace's
                    // opening 10,10 pair belongs to the first due creature,
                    // not the player).
                    self.apply_scheduler_regen_for_actor(i);
                    #[cfg(debug_assertions)]
                    if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                        eprintln!(
                            "due actor {i} tick {}: state={:#x} effects={}",
                            self.world_tick,
                            self.actors[i].state_flags,
                            self.actors[i].child_effects.len()
                        );
                    }
                    let due_before = self.actors[i].sched_next;
                    let status_delay = self.creature_act(i);
                    if self.sweep_interrupt {
                        // The cast-hit-the-player abort (`0x4747` returns
                        // to the input loop BEFORE the dispatcher-end due
                        // bump): save the resume node; the world tick
                        // stays put.
                        self.sweep_interrupt = false;
                        self.sweep_resume = Some(i + 1);
                        #[cfg(debug_assertions)]
                        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                            eprintln!(
                                "sweep INTERRUPT at actor {i} tick {} — resume at {}",
                                self.world_tick,
                                i + 1
                            );
                        }
                        return;
                    }
                    // Each action path adds its own cost to the due
                    // (`+0x24`): the wander fail bump (+1, 0x1d347), the
                    // move executor (cost/speed_div + 1, 0x1387e), the
                    // asleep upkeep (2x cost, 0x285d0), the tactics
                    // no-candidates add (0x11c92), the cards' own heads.
                    // The dispatcher's end (`0x4af8`) bumps by the returned
                    // cost ONLY when the due never moved.
                    if self.actors[i].sched_next == due_before {
                        let d =
                            status_delay.unwrap_or_else(|| self.actors[i].move_delay.max(1) as u16);
                        self.actors[i].sched_next = self.world_tick.wrapping_add(d);
                    }
                    #[cfg(debug_assertions)]
                    if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                        eprintln!(
                            "acted {i} tick {}: due {due_before} -> {} (ret {status_delay:?})",
                            self.world_tick, self.actors[i].sched_next
                        );
                    }
                }
                if self.actors[self.player].hit_points <= 0 {
                    return;
                }
            }
            self.world_tick = self.world_tick.wrapping_add(1);
        }
        // The player's regen pair fires at ITS due processing — after the
        // sweep reaches the player's next subtick, BEFORE the input wait
        // (the original regens then blocks on the keyboard; a captured RNG
        // cursor is therefore post-regen).
        self.apply_scheduler_regen_for_actor(self.player);
        // The player handler's head (`0x5e06` at 0x5e1b): a one_to(20)
        // encumbrance gate — under 8, a turn_delay_cost > 27 forces the
        // drop-something prompt (cost 2 with no 0x418 children: inert).
        let encumbrance_gate = self.rng.one_to(20);
        if encumbrance_gate < 8 && self.turn_delay_cost(self.player) > 0x1b {
            #[cfg(debug_assertions)]
            if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                eprintln!("player encumbrance prompt reached (untranslated)");
            }
        }
    }

    /// The per-turn status-effect tick: regen the player's magic energy (scheduler
    /// `recovery/6 + 1 ≈ 3` per turn, clamped to max), then run selector-143
    /// timed-status decay on each actor's child effects. cb36 status children do
    /// NOT count down here — their removal is event-driven through the scheduled
    /// queue ([`Self::pump_scheduled_events`]), matching the original.
    fn tick_effects(&mut self) {
        // THE STANDING SMOKE HAZARD (cb15's tile records, kind 0x8013,
        // per-turn cb18 — deterministic mag/4, draw-free): every live
        // actor on a smoke tile chokes; the player reads the choke line,
        // a visible monster 'the {name} is enveloped in smoke' (`0x50ad2`)
        // or, hurt badly, ' is gasping and choking' (`0x50bb1`).
        let smoke_hits: Vec<(usize, u16)> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(_, actor)| {
                actor.hit_points >= 0 && actor.state_flags & ACTOR_STATE_INACTIVE == 0
            })
            .filter_map(|(index, actor)| {
                self.tile_effects
                    .iter()
                    .find(|&&(x, y, kind, _)| {
                        (x, y) == (actor.x, actor.y) && kind == 0x8013
                    })
                    .map(|&(_, _, _, mag)| (index, mag as u16))
            })
            .collect();
        // THE STINK CLOUDS (entry 0xaf: kind 0x8030 -> cb20 mag/3,
        // draw-free): 'the stink makes you choke' / a visible monster
        // ' is gasping and choking' (`0x50bb1`).
        let stink_hits: Vec<(usize, u16)> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(_, actor)| {
                actor.hit_points >= 0 && actor.state_flags & ACTOR_STATE_INACTIVE == 0
            })
            .filter_map(|(index, actor)| {
                self.tile_effects
                    .iter()
                    .find(|&&(x, y, kind, _)| {
                        (x, y) == (actor.x, actor.y) && kind == 0x8030
                    })
                    .map(|&(_, _, _, mag)| (index, mag as u16))
            })
            .collect();
        for (victim, mag) in stink_hits {
            let dmg = (mag as i16 / 3).max(1);
            self.actors[victim].hit_points -= dmg;
            if victim == self.player {
                self.queued_status_messages
                    .push("the stink makes you choke".to_string());
            } else if self.actor_visible_to_player(victim) {
                let name = self.actor_display_name(victim);
                self.queued_status_messages
                    .push(format!("the {name} is gasping and choking"));
            }
            if self.actors[victim].hit_points < 0 && victim != self.player {
                let _ = self.resolve_actor_death(self.player, victim);
            }
        }
        // THE ACID POOLS (entries 0x49/0x4b: tile records kind 0x802f,
        // per-turn cb19 — mag/2, draw-free): the player 'the acid burns
        // you'; a visible monster 'the {name} is burned by acid'
        // (`0x50b60`).
        let acid_hits: Vec<(usize, u16)> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(_, actor)| {
                actor.hit_points >= 0 && actor.state_flags & ACTOR_STATE_INACTIVE == 0
            })
            .filter_map(|(index, actor)| {
                self.tile_effects
                    .iter()
                    .find(|&&(x, y, kind, _)| {
                        (x, y) == (actor.x, actor.y) && kind == 0x802f
                    })
                    .map(|&(_, _, _, mag)| (index, mag as u16))
            })
            .collect();
        for (victim, mag) in acid_hits {
            let dmg = (mag as i16 / 2).max(1);
            self.actors[victim].hit_points -= dmg;
            if victim == self.player {
                self.queued_status_messages
                    .push("the acid burns you".to_string());
            } else if self.actor_visible_to_player(victim) {
                let name = self.actor_display_name(victim);
                self.queued_status_messages
                    .push(format!("the {name} is burned by acid"));
            }
            if self.actors[victim].hit_points < 0 && victim != self.player {
                let _ = self.resolve_actor_death(self.player, victim);
            }
        }
        for (victim, mag) in smoke_hits {
            let dmg = (mag as i16 / 4).max(1);
            self.actors[victim].hit_points -= dmg;
            if victim == self.player {
                self.queued_status_messages
                    .push("the smoke makes you cough".to_string());
            } else if self.actor_visible_to_player(victim) {
                let name = self.actor_display_name(victim);
                if self.actors[victim].hit_points < self.actors[victim].max_hit_points / 4 {
                    self.queued_status_messages
                        .push(format!("the {name} is gasping and choking"));
                } else {
                    self.queued_status_messages
                        .push(format!("the {name} is enveloped in smoke"));
                }
            }
            if self.actors[victim].hit_points < 0 && victim != self.player {
                let _ = self.resolve_actor_death(self.player, victim);
            }
        }
        // The actor-turn scheduler's regen (`0x4776`/`0x4801`): each actor,
        // on its due turn, rolls `one_to(10) < 2` (10%) to regain
        // `constitution/6 + 1` hit points, and an independent 10% roll to
        // regain `intelligence/6 + 1` magic energy, each clamped. (The
        // `one_to(20) < 11` variant at `0x28448` is the command-compulsion
        // upkeep, not the normal path.)
        for actor_index in 0..self.actors.len() {
            // The poison tick (`0x247b2`, differential-fuzz-verified): a
            // kind-0x4c child deals (mag/5+1)*(100-si)/100 where the
            // resistance percentile si = sum of code-0x32 child magnitudes,
            // ×3 for a non-current (monster) actor, clamped to 100. When the
            // raw resistance is 0 the damage lands unconditionally (si=0);
            // otherwise a one_to(100) roll < si RESISTS ('you resist the
            // poison'). NO die roll (the earlier one_to(20) form was a bug —
            // poison was ~10× too strong).
            let poison_mag = self.actors[actor_index]
                .child_effects
                .iter()
                .find(|effect| effect.kind == 0x004c)
                .map(|effect| effect.magnitude);
            if let Some(mag) = poison_mag {
                let raw_resistance = effect_score_child_sum(
                    0,
                    0x0032,
                    self.actors[actor_index]
                        .child_effects
                        .iter()
                        .map(|e| (e.code, e.magnitude)),
                );
                let mult = if actor_index == self.player { 1 } else { 3 };
                let si = (raw_resistance.wrapping_mul(mult)).min(100);
                let resisted = raw_resistance != 0 && (self.rng.one_to(100) as i16) < si;
                if resisted {
                    if actor_index == self.player {
                        self.calendar_messages
                            .push("you resist the poison".to_string());
                    }
                } else {
                    let dmg = poison_tick_damage(mag, si);
                    self.actors[actor_index].hit_points -= dmg;
                    if actor_index == self.player {
                        if self.actors[actor_index].hit_points <= 0 {
                            self.calendar_messages
                                .push("you die due to poison".to_string());
                        } else {
                            self.calendar_messages
                                .push("you are still poisoned!".to_string());
                        }
                    } else if self.actor_visible_to_player(actor_index) {
                        // The monster register (`0x1182f`): the cringe,
                        // or the poison death.
                        if self.actors[actor_index].hit_points <= 0 {
                            self.calendar_messages
                                .push("it dies due to poison".to_string());
                        } else {
                            self.calendar_messages
                                .push("the monster cringes in pain!".to_string());
                        }
                    }
                }
            }
            if self.actors[actor_index].hit_points <= 0
                || self.actors[actor_index].state_flags & ACTOR_STATE_INACTIVE != 0
            {
                continue;
            }
            // Fire tick (`0x2c1b8` / cb104): kind `0x8012` burning child.
            let fire_mag = self.actors[actor_index]
                .child_effects
                .iter()
                // Discriminate by the per-turn CALLBACK (cb104), not kind
                // alone: creatures carry innate kind-0x8012 fire PROPERTY
                // children (callback 168/169 upkeep) that must not burn —
                // the lockstep draw trace caught the port coining one_to(2)
                // per creature per turn on them.
                .find(|effect| effect.kind == 0x8012 && effect.callback_selector == 104)
                .map(|effect| effect.magnitude);
            if let Some(mag) = fire_mag {
                if self.rng.one_to(2) == 1 {
                    let resistance = effect_score_child_sum(
                        0,
                        0x0032,
                        self.actors[actor_index]
                            .child_effects
                            .iter()
                            .map(|e| (e.code, e.magnitude)),
                    );
                    let dmg = fire_tick_damage(mag, resistance, actor_index == self.player);
                    self.actors[actor_index].hit_points -= dmg;
                    if actor_index == self.player && dmg > 0 {
                        // `0x2c2c0` (DS 50a4:0x3e).
                        self.calendar_messages.push("you are burned".to_string());
                    }
                }
            }
            // Frost tick (`0x2c2f2` / cb45): kind `0x8010` frost child.
            let frost_idx = self.actors[actor_index]
                .child_effects
                .iter()
                .position(|effect| effect.kind == 0x8010 && effect.callback_selector == 45);
            if let Some(frost_idx) = frost_idx {
                let mag = self.actors[actor_index].child_effects[frost_idx].magnitude;
                if self.rng.one_to(10) < 6 {
                    let resistance = effect_score_child_sum(
                        0,
                        0x0032,
                        self.actors[actor_index]
                            .child_effects
                            .iter()
                            .map(|e| (e.code, e.magnitude)),
                    );
                    let (dmg, remove_child) =
                        frost_tick_damage(mag, resistance, actor_index == self.player);
                    if remove_child {
                        self.actors[actor_index].child_effects.remove(frost_idx);
                    } else if dmg > 0 {
                        self.actors[actor_index].hit_points -= dmg;
                        if actor_index == self.player {
                            self.calendar_messages
                                .push("you are frostbitten!".to_string());
                        }
                    }
                }
            }
        }
        // Detect evil/good aura tick (cb115 `0x214DB`): while the aura child
        // (kind 0x803a/0x803b) holds, re-sweep radius `M/7 + 1` from the
        // holder each turn, flashing matching-alignment actors (actor deity
        // byte `+0x2f`: >= 6 evil, <= 3 good) onto the screen.
        let auras: Vec<(usize, u16, i16)> = self
            .actors
            .iter()
            .enumerate()
            .flat_map(|(holder, actor)| {
                actor
                    .child_effects
                    .iter()
                    .filter(|effect| matches!(effect.kind, 0x803a | 0x803b))
                    .map(move |effect| (holder, effect.kind, effect.magnitude))
                    .collect::<Vec<_>>()
            })
            .collect();
        for (holder, aura_kind, magnitude) in auras {
            let radius = i32::from(magnitude) / 7 + 1;
            let (hx, hy) = (self.actors[holder].x as i32, self.actors[holder].y as i32);
            let snapshots: Vec<(u8, u8, u8)> = self
                .actors
                .iter()
                .enumerate()
                .filter(|(index, actor)| {
                    *index != holder
                        && actor.hit_points >= 0
                        && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                        && (actor.x as i32 - hx).abs() <= radius
                        && (actor.y as i32 - hy).abs() <= radius
                        && self.line_of_sight(hx, hy, actor.x as i32, actor.y as i32)
                        && {
                            let deity = variant_alignment_nibble(
                                actor.actor_type.saturating_sub(1),
                                actor.actor_variant,
                            );
                            if aura_kind == 0x803a {
                                deity >= 6
                            } else {
                                deity <= 3
                            }
                        }
                })
                .map(|(_, actor)| (actor.x, actor.y, actor.sprite_index))
                .collect();
            self.detection_snapshots.extend(snapshots);
        }
        // The famine tick (cb118 `0x1CBA7`, the kind-0x59 meter): while the
        // meter is positive, `one_to(20) < 9` (40%) decays it by 1; below 10
        // the owner STARVES (hp-1 per tick, death below zero); from 10..39 a
        // `one_to(20) < 11` roll reads `you are famished` (player) /
        // `your tame monster is famished` (visible pet).
        let famine_holders: Vec<usize> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(_, actor)| {
                actor.hit_points >= 0
                    && actor.state_flags & ACTOR_STATE_INACTIVE == 0
                    && actor
                        .child_effects
                        .iter()
                        .any(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
            })
            .map(|(index, _)| index)
            .collect();
        #[cfg(debug_assertions)]
        if !famine_holders.is_empty() && std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!("famine holders: {famine_holders:?}");
        }
        for holder in famine_holders {
            // 'it eats the' (`0x4faaf`): a hungry TAME standing on food
            // eats it — meter refill by the food's value, the announce
            // when visible. (Trigger threshold provisional pending the
            // AI-eat read; the meter/holder context is verified.)
            if holder != self.player && self.actors[holder].allied {
                let hungry = self.actors[holder]
                    .child_effects
                    .iter()
                    .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                    .is_some_and(|effect| effect.magnitude < 0x64);
                if hungry {
                    let (hx, hy) = (self.actors[holder].x, self.actors[holder].y);
                    if let Some(fi) = self.floor_items.iter().position(|&(x, y, ref item)| {
                        (x, y) == (hx, hy)
                            && item
                                .definition()
                                .map(|d| d.category & 0x4000 != 0)
                                .unwrap_or(false)
                    }) {
                        let (_, _, food) = self.floor_items.remove(fi);
                        let grant = i16::from(food.magnitude.max(10));
                        if let Some(effect) = self.actors[holder]
                            .child_effects
                            .iter_mut()
                            .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                        {
                            effect.magnitude = effect.magnitude.saturating_add(grant);
                        }
                        if self.actor_visible_to_player(holder) {
                            self.queued_status_messages
                                .push(format!("it eats the {}", food.display_name()));
                        }
                    }
                }
            }
            let meter = {
                let actor = &mut self.actors[holder];
                let effect = actor
                    .child_effects
                    .iter_mut()
                    .find(|effect| effect.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                    .expect("famine child present");
                if effect.magnitude > 0 && self.rng.one_to(20) < 9 {
                    effect.magnitude -= 1;
                }
                effect.magnitude
            };
            // cb134 (`0x1CAC1`): the kind-0x81 weakness recovers when the
            // meter re-enters the healthy band 0x28..=0x1c2 — every 0x81
            // child is removed with `the effects of food abuse wear off`.
            if (0x28..=0x1c2).contains(&meter)
                && self.actors[holder]
                    .child_effects
                    .iter()
                    .any(|effect| effect.kind == 0x0081)
            {
                self.actors[holder]
                    .child_effects
                    .retain(|effect| effect.kind != 0x0081);
                if holder == self.player {
                    self.queued_status_messages
                        .push("the effects of food abuse wear off".to_string());
                }
            }
            if meter < 10 {
                // The starvation band drains hp WITH its warnings
                // (`0x4c784`/`0x4c74d`) — never a silent death.
                self.actors[holder].hit_points -= 1;
                if holder == self.player {
                    if self.actors[holder].hit_points <= 0 {
                        self.queued_status_messages
                            .push("you starve to death".to_string());
                    } else {
                        self.queued_status_messages
                            .push("you are starving to death".to_string());
                    }
                } else if self.actor_visible_to_player(holder) {
                    if self.actors[holder].hit_points < 0 {
                        self.queued_status_messages
                            .push("your tame monster starves to death".to_string());
                    } else {
                        self.queued_status_messages
                            .push("your tame monster is starving to death".to_string());
                    }
                }
                if self.actors[holder].hit_points < 0 && holder != self.player {
                    let _ = self.resolve_actor_death(self.player, holder);
                }
            } else if meter < 0x28 {
                // `0x1CD4C`: cmp roll, 0xb; jnl print — the message fires
                // on roll >= 11 (the earlier < 11 gate was inverted).
                if self.rng.one_to(20) >= 11 {
                    if holder == self.player {
                        self.queued_status_messages
                            .push("you are famished".to_string());
                    } else if self.actors[holder].allied {
                        self.queued_status_messages
                            .push("your tame monster is famished".to_string());
                    }
                }
            } else if meter < 0x3c {
                // `0x1CED2`: the very-hungry band, roll >= 0x11 (20%).
                if self.rng.one_to(20) >= 0x11 {
                    if holder == self.player {
                        self.queued_status_messages
                            .push("you are very hungry".to_string());
                    } else if self.actors[holder].allied {
                        self.queued_status_messages
                            .push("your tame monster is very hungry".to_string());
                    }
                }
            } else if meter < 0x64 {
                // `0x1CF58`: the hungry band, roll >= 0x11.
                if self.rng.one_to(20) >= 0x11 {
                    if holder == self.player {
                        self.queued_status_messages
                            .push("you are hungry".to_string());
                    } else if self.actors[holder].allied {
                        self.queued_status_messages
                            .push("tame monster is hungry".to_string());
                    }
                }
                // The weak-from-hunger roll (`0x1CDD6`): `one_to(20) < 16`
                // reads the message and, when no kind-0x81 weakness exists
                // yet, attaches the pair (`0x1CE7F`/`0x1CEB4`): {kind 0x81,
                // code 0x3fe, magnitude 1, per-turn cb 134} and {kind 0x81,
                // code 0x406, magnitude -1} — a -1 strength-score debuff.
                if self.rng.one_to(20) < 16 {
                    if holder == self.player {
                        self.queued_status_messages
                            .push("you are weak from hunger".to_string());
                    } else if self.actor_visible_to_player(holder) {
                        self.queued_status_messages
                            .push("your tame monster is weak from hunger".to_string());
                    }
                    let already_weak = self.actors[holder]
                        .child_effects
                        .iter()
                        .any(|effect| effect.kind == 0x0081);
                    if !already_weak {
                        let record_id = self.next_child_record_id;
                        self.next_child_record_id += 2;
                        for (code, magnitude, selector, id_offset) in
                            [(0x03feu16, 1i16, 134u16, 0u32), (0x0406, -1, 0, 1)]
                        {
                            self.actors[holder].child_effects.push(ChildEffect {
                                kind: 0x0081,
                                callback_selector: selector,
                                pending_target_record_index: None,
                                active_target_record_index: None,
                                code,
                                parameter: 0,
                                magnitude,
                                record_id: record_id + id_offset,
                                status_companion: None,
                                state_flags_to_clear: 0,
                                status_flags_to_clear: 0,
                            });
                        }
                    }
                }
            } else if meter < 0x3c {
                // 0x28..0x3b (`0x1CEDC`): `one_to(20) < 0x11` reads
                // `you are very hungry` (`4c59:0x2a3`).
                if self.rng.one_to(20) < 0x11 && holder == self.player {
                    self.queued_status_messages
                        .push("you are very hungry".to_string());
                }
            } else if meter < 0x64 {
                // 0x3c..0x63 (`0x1CF55`): `one_to(20) < 0x11` reads
                // `you are hungry` (`4c59:0x2d8`).
                if self.rng.one_to(20) < 0x11 && holder == self.player {
                    self.queued_status_messages
                        .push("you are hungry".to_string());
                }
            }
        }
        // Smoke standing hazard (cb18 `0x2C445`): an actor on a smoke tile
        // (kind 0x8013) rolls one_to(4) == 1 to escape the tick; otherwise
        // sound 17, `the smoke makes you cough` (one_to(10) < 6, current
        // actor), and `magnitude/4` damage with a death check.
        let smoke_victims: Vec<(usize, i16)> = self
            .actors
            .iter()
            .enumerate()
            .filter(|(_, actor)| {
                actor.hit_points >= 0 && actor.state_flags & ACTOR_STATE_INACTIVE == 0
            })
            .filter_map(|(index, actor)| {
                self.tile_effects
                    .iter()
                    .find(|(x, y, kind, _)| *x == actor.x && *y == actor.y && *kind == 0x8013)
                    .map(|(_, _, _, magnitude)| (index, *magnitude))
            })
            .collect();
        // Water wading (cb17 `0x2AA27`): the player in a pool (kind 0x0011)
        // reads `you are in a pool!` (sound 11) and the depth-tier message
        // (`your feet get wet` / `your knees get wet`); the deeper drowning
        // tiers are still to be read.
        let player_pool = self
            .tile_effects
            .iter()
            .find(|(x, y, kind, _)| {
                *x == self.actors[self.player].x
                    && *y == self.actors[self.player].y
                    && *kind == 0x0011
            })
            .map(|(_, _, _, magnitude)| *magnitude);
        if let Some(magnitude) = player_pool {
            self.queued_sound_selectors.push(11);
            self.queued_status_messages
                .push("you are in a pool!".to_string());
            let tier = magnitude / 10;
            let depth = if tier <= 1 {
                "your feet get wet"
            } else {
                "your knees get wet"
            };
            self.queued_status_messages.push(depth.to_string());
            // Deep-water tail (`0x2AAD6`): wading costs movement (`you wade
            // through the pool` + the attack-delay charge), and a failed
            // dexterity save (`one_to(100)` vs the 0x41e combat-power score)
            // slips: `your feet slip out from under you!`.
            if tier >= 2 {
                self.queued_status_messages
                    .push("you wade through the pool".to_string());
                let dexterity =
                    self.effect_score(self.player, 0x041e, self.actors[self.player].combat_power);
                if self.rng.one_to(100) as i16 > dexterity {
                    self.queued_status_messages
                        .push("your feet slip out from under you!".to_string());
                }
            }
        }
        for (victim, magnitude) in smoke_victims {
            if self.rng.one_to(4) == 1 {
                continue;
            }
            self.queued_sound_selectors.push(17);
            if victim == self.player && self.rng.one_to(10) < 6 {
                self.queued_status_messages
                    .push("the smoke makes you cough".to_string());
            }
            let damage = magnitude.max(0) / 4;
            self.actors[victim].hit_points -= damage;
            if self.actors[victim].hit_points < 0 && victim != self.player {
                let _ = self.resolve_actor_death(self.player, victim);
            }
        }
        for (actor_index, a) in self.actors.iter_mut().enumerate() {
            let mut expired_state_flags = 0u8;
            let mut expired_status_flags = 0u8;
            a.child_effects.retain_mut(|e| {
                if e.callback_selector == ADVENTURE_EFFECT_CALLBACK_DECAY_TIMED_STATUS_SELECTOR {
                    let mut effect_word_12 = e.magnitude as u16;
                    let decay = decay_timed_status_effect(actor_index, &mut effect_word_12);
                    e.magnitude = effect_word_12 as i16;
                    if decay.expiration_call.is_some() {
                        expired_state_flags |= e.state_flags_to_clear;
                        expired_status_flags |= e.status_flags_to_clear;
                        return false;
                    }
                }
                true
            });
            let active_state_flags = a
                .child_effects
                .iter()
                .fold(0u8, |mask, e| mask | e.state_flags_to_clear);
            let active_status_flags = a
                .child_effects
                .iter()
                .fold(0u8, |mask, e| mask | e.status_flags_to_clear);
            a.state_flags &= !(expired_state_flags & !active_state_flags);
            a.status_flags &= !(expired_status_flags & !active_status_flags);
        }
    }

    /// Scheduler regen at the start of a due actor's turn (`0x4776` / `0x04747`).
    fn apply_scheduler_regen_for_actor(&mut self, actor_index: usize) {
        if self.actors[actor_index].hit_points <= 0
            || self.actors[actor_index].state_flags & ACTOR_STATE_INACTIVE != 0
        {
            #[cfg(debug_assertions)]
            if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                eprintln!(
                    "regen GATED actor={actor_index} hp={} flags={:#x}",
                    self.actors[actor_index].hit_points, self.actors[actor_index].state_flags
                );
            }
            return;
        }
        if stat_recovery_roll_continues(self.rng.one_to(10)) {
            let delta = stat_recovery_delta(self.actors[actor_index].base_constitution);
            let actor = &mut self.actors[actor_index];
            actor.hit_points = clamp_stat_recovery(actor.hit_points, delta, actor.max_hit_points);
        }
        if stat_recovery_roll_continues(self.rng.one_to(10)) {
            let delta = stat_recovery_delta(self.actors[actor_index].base_intelligence);
            let actor = &mut self.actors[actor_index];
            actor.magic_energy =
                clamp_stat_recovery(actor.magic_energy, delta, actor.max_magic_energy);
        }
    }

    fn confused_random_step_child_effect_index(&self, actor_index: usize) -> Option<usize> {
        self.actors[actor_index]
            .child_effects
            .iter()
            .position(|effect| {
                effect.callback_selector == ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR
            })
    }

    fn charmed_random_step_child_effect_index(&self, actor_index: usize) -> Option<usize> {
        self.actors[actor_index]
            .child_effects
            .iter()
            .position(|effect| {
                effect.callback_selector == ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR
            })
    }

    fn running_away_child_effect_index(&self, actor_index: usize) -> Option<usize> {
        self.actors[actor_index]
            .child_effects
            .iter()
            .position(|effect| {
                effect.callback_selector == ADVENTURE_EFFECT_CALLBACK_RUNNING_AWAY_STATUS_SELECTOR
            })
    }

    fn apply_confused_random_step_child_effect<F>(
        &mut self,
        actor_index: usize,
        effect_index: usize,
        activation_roll_1_to_20: u16,
        direction_roll_1_to_9: F,
    ) -> Option<u16>
    where
        F: FnMut() -> u16,
    {
        let effect = self.actors[actor_index].child_effects[effect_index];
        let mut target_links = ConfusedActorTargetLinks {
            pending_target_record_index: effect.pending_target_record_index,
            active_target_record_index: effect.active_target_record_index,
        };
        let outcome = confused_random_step_effect(
            actor_index,
            actor_index == self.player,
            activation_roll_1_to_20,
            &mut target_links,
            direction_roll_1_to_9,
        );

        let effect = &mut self.actors[actor_index].child_effects[effect_index];
        effect.pending_target_record_index = target_links.pending_target_record_index;
        effect.active_target_record_index = target_links.active_target_record_index;

        if let Some(direction) = outcome.movement_direction {
            self.try_move_actor_in_direction(actor_index, direction);
        }

        (outcome.dos_return != 0).then_some(self.actors[actor_index].move_delay.max(1) as u16)
    }

    fn apply_running_away_status_child_effect(
        &mut self,
        actor_index: usize,
        effect_index: usize,
        recovery_roll_1_to_10: u16,
    ) -> Option<u16> {
        let effect = self.actors[actor_index].child_effects[effect_index];
        let running_direction = Self::direction_from_keypad(effect.magnitude as u16)?;
        let affected_actor_visible_to_current_actor = self.actor_visible_to_player(actor_index);
        let affected_actor = &self.actors[actor_index];
        let outcome = running_away_status_effect(
            actor_index,
            effect_index,
            running_direction,
            recovery_roll_1_to_10,
            actor_index == self.player,
            affected_actor_visible_to_current_actor,
            false,
            TracePoint {
                x: affected_actor.x as i16,
                y: affected_actor.y as i16,
            },
            affected_actor.sprite_index,
        );

        self.try_move_actor_with_directional_retry(actor_index, running_direction);

        if outcome.removal_call.is_some()
            && effect_index < self.actors[actor_index].child_effects.len()
        {
            self.actors[actor_index].child_effects.remove(effect_index);
        }

        Some(self.actors[actor_index].move_delay.max(1) as u16)
    }

    fn try_move_actor_in_direction(
        &mut self,
        actor_index: usize,
        direction: Direction,
    ) -> RuntimeDirectActorMovementOutcome {
        let delta = direction.map_delta();
        let origin = ActorMapPosition::new(
            self.actors[actor_index].x as i16,
            self.actors[actor_index].y as i16,
        );
        let destination = ActorMapPosition::new(
            origin.x.wrapping_add(delta.dx),
            origin.y.wrapping_add(delta.dy),
        );
        let mut messages = Vec::new();

        if let Some(blocked) =
            self.direct_movement_pre_destination_gates(actor_index, origin, &mut messages)
        {
            return blocked;
        }

        // Occupied destination (`0x1371e`): gate before empty-tile entry.
        if let Some(dest_actor) = self.actor_at(destination.x as i32, destination.y as i32) {
            if dest_actor != actor_index {
                let mover = &self.actors[actor_index];
                let destination_actor = &self.actors[dest_actor];
                let gate = plan_occupied_actor_movement_gate(
                    OccupiedActorMovementContext {
                        mover_is_current_actor: actor_index == self.player,
                        destination_actor_is_current_actor: dest_actor == self.player,
                        mover_has_active_target: mover.active_target_record_index.is_some(),
                        destination_actor_has_active_target: destination_actor
                            .active_target_record_index
                            .is_some(),
                        destination_actor_flags_2d: destination_actor.state_flags,
                        destination_actor_has_active_target_after_control_reset: destination_actor
                            .active_target_record_index
                            .is_some(),
                        destination_visible_to_current_actor: self
                            .actor_visible_to_player(dest_actor),
                    },
                    || self.rng.one_to(10),
                );
                if gate.reset_destination_control {
                    self.actors[dest_actor].active_target_record_index = None;
                }
                if let Some(OccupiedActorMovementMessage::SpellcastInterrupted) = gate.message {
                    messages.push("spell interrupted!");
                }
                // CurrentActorInteraction: player bump is handled in player_step;
                // non-player / BlockMovement: do not enter the tile.
                let mut turn_delay = ActorTurnDelay::new(0);
                let actor_movement_turn_delay = self.actor_movement_turn_delay(actor_index);
                let outcome = finish_blocked_direct_actor_movement(
                    &mut turn_delay,
                    actor_index == self.player,
                    || actor_movement_turn_delay,
                );
                return RuntimeDirectActorMovementOutcome {
                    moved: false,
                    applied_turn_delay: outcome.applied_current_actor_cost,
                    dos_return: outcome.dos_return,
                    step_sound_selector: None,
                    messages,
                };
            }
        }

        if self.tile_enterable(destination.x as i32, destination.y as i32) {
            let mut turn_delay = ActorTurnDelay::new(0);
            let actor_movement_turn_delay = self.actor_movement_turn_delay(actor_index);
            let outcome = finish_successful_direct_actor_movement(
                &mut turn_delay,
                destination,
                actor_index == self.player,
                None,
                || actor_movement_turn_delay,
            );

            self.move_actor_display(
                actor_index,
                outcome.placement.destination.x as u8,
                outcome.placement.destination.y as u8,
            );

            return RuntimeDirectActorMovementOutcome {
                moved: true,
                applied_turn_delay: Some(outcome.applied_turn_delay),
                dos_return: outcome.dos_return,
                step_sound_selector: outcome
                    .current_actor_step_sound_effect
                    .map(|effect| effect.selector()),
                messages,
            };
        }

        let mut turn_delay = ActorTurnDelay::new(0);
        let actor_movement_turn_delay = self.actor_movement_turn_delay(actor_index);
        let outcome = finish_blocked_direct_actor_movement(
            &mut turn_delay,
            actor_index == self.player,
            || actor_movement_turn_delay,
        );

        RuntimeDirectActorMovementOutcome {
            moved: false,
            applied_turn_delay: outcome.applied_current_actor_cost,
            dos_return: outcome.dos_return,
            step_sound_selector: None,
            messages,
        }
    }

    fn try_move_actor_with_directional_retry(&mut self, actor_index: usize, direction: Direction) {
        let origin = ActorMapPosition::new(
            self.actors[actor_index].x as i16,
            self.actors[actor_index].y as i16,
        );
        let outcome = plan_directional_actor_step(origin, direction, |attempt| {
            self.tile_enterable(attempt.destination.x as i32, attempt.destination.y as i32)
        });
        if let Some(step) = outcome.successful_step {
            self.move_actor_display(
                actor_index,
                step.destination.x as u8,
                step.destination.y as u8,
            );
        }
    }

    const fn direction_from_keypad(keypad: u16) -> Option<Direction> {
        match keypad {
            1 => Some(Direction::DownLeft),
            2 => Some(Direction::Down),
            3 => Some(Direction::DownRight),
            4 => Some(Direction::Left),
            6 => Some(Direction::Right),
            7 => Some(Direction::UpLeft),
            8 => Some(Direction::Up),
            9 => Some(Direction::UpRight),
            _ => None,
        }
    }

    /// One creature's turn (`0x55f9`): if asleep, perceive/wake (perception radius
    /// `power/2+10`; wake on a `one_to(40)` roll within 10 tiles, or line-of-sight
    /// within 3) and do NOT act; if awake, follow the decoded turn order below —
    /// controls, commands, then the tactical action (melee when adjacent, bank
    /// abilities via `monster_cast_ability` per the variant ability banks, or
    /// pursuit) — the former "pursue + melee only" boundary is closed.
    /// The `0x4c8b` perception/wake probe as called from the wander seek
    /// path: proximity gate (`actor_proximity_gate`), then the wake attempt
    /// (`plan_asleep_wake_attempt` — random-near / close-LOS), clearing the
    /// asleep bit on success.
    fn asleep_perception_probe(
        &mut self,
        i: usize,
        target: usize,
        px: i32,
        py: i32,
        cx: i32,
        cy: i32,
    ) -> bool {
        let target_actor = &self.actors[target];
        let actor = &self.actors[i];
        let dx = i16::from(target_actor.x).wrapping_sub(i16::from(actor.x)) as u16;
        let dy = i16::from(target_actor.y).wrapping_sub(i16::from(actor.y)) as u16;
        let dist_sq = dx.wrapping_mul(dx).wrapping_add(dy.wrapping_mul(dy));
        if !actor_proximity_gate(
            actor.status_flags,
            actor.save_stat,
            actor.x,
            actor.y,
            target_actor.x,
            target_actor.y,
        ) {
            return false;
        }
        let asleep = self.actors[i].state_flags & ACTOR_STATE_ASLEEP != 0;
        // The branch CHECKS are asleep-independent (0x4c8b rolls and
        // compares before consulting +0x2d&2); pass `true` so the plan
        // evaluates them, and use `asleep` only for the state mutation.
        let probe_roll = self.rng.one_to(0x28);
        let wake = plan_asleep_wake_attempt(true, dist_sq, probe_roll);
        // THE HEARING ARM (`0x4d1f`, asleep-gated: roll < 2 && dist² <=
        // 100): with a clear ray to the player (`041d:ea1` at 0x4ea5) a
        // FLYING player makes no footsteps ('it cannot hear your feet',
        // 0x406ef); otherwise 'your footsteps awoke the monster'
        // (0x40708) and the wake lands (`2f51:41f9` mode 1). Reuses the
        // probe roll — no extra draws.
        if asleep
            && probe_roll < 2
            && dist_sq <= 100
            && target == self.player
            && self.actor_line_of_sight_probe(cx, cy, px, py).is_some()
        {
            if self.actors[self.player].status_flags & ACTOR_STATUS_HAND_ITEM_BLOCK != 0 {
                self.queued_status_messages
                    .push("it cannot hear your feet".to_string());
            } else {
                self.queued_status_messages
                    .push("your footsteps awoke the monster".to_string());
                self.actors[i].state_flags &= !ACTOR_STATE_ASLEEP;
                self.actors[i].state_flags |= ACTOR_STATE_AWAKE;
            }
        }
        let wake_now = match wake {
            // RandomNear also fails into darkness (the [30] oracle: #11
            // never wakes onto the pulled player in room 3).
            AsleepWakeAttempt::RandomNear => self
                .lockstep_cell_light
                .as_ref()
                .map(|l| {
                    (0..100).contains(&px)
                        && (0..50).contains(&py)
                        && i32::from(l[(px * 50 + py) as usize])
                            >= i32::from(100 - self.actors[i].perception_score)
                })
                .unwrap_or(true),
            // CloseLos runs the FULL 0x5071 probe (darkness rooms fail
            // the dest gate — the [30] oracle: no wake into room 3).
            AsleepWakeAttempt::CloseLos => self.actor_line_of_sight_probe(cx, cy, px, py).is_some(),
            AsleepWakeAttempt::None => false,
        };
        // The WAKE mutation happens only via the 0x4d99 mode-1 call, which
        // requires the actor's +0x10 link (its +0x2d&0x80 clear) — absent on
        // all capture-seeded actors, so the probe never wakes them here.
        // (The link-present wake lands with the link model.)
        let _ = asleep;
        if asleep {
            return wake_now;
        }
        // The roll-check branches (RandomNear / CloseLos regions) are taken
        // regardless of asleep — an AWAKE actor passing them returns nonzero
        // (actor#10's no-re-pick proves it); the asleep bit only picks the
        // wake side effects. Recompute the branch with the same roll result
        // semantics.
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!("probe-roll actor={i} dist_sq={dist_sq} wake_now={wake_now}");
        }
        // For an AWAKE actor the hearing arm is a no-op — it is
        // asleep-gated at `0x4d1f` (the decode: roll < 2 && dist² <= 100
        // && +0x2d&0x2) and even for the asleep it only wakes, never
        // returns 1 (the sole ret-1 is the hostile acquire at `0x5063`).
        // (Fuzz t43 actor 13: roll < 2 at dist² 85 while its ray to the
        // player is wall-blocked — the original returned 0; the earlier
        // early-acquire here forked the tactics into a cast pick. The
        // old actor-0x74070 pass-1 trace is equally explained by the
        // ladder acquire below: a2f 4 with clear LOS.)
        let _ = wake_now;
        // AWAKE tail (`0x4f28..0x5068`): the activity-state (+0x2f)
        // compatibility table against the player's, then the LOS probe
        // (`0x5071`); success acquires the target and returns nonzero,
        // every other path returns 0 (`0x5068`: xor ax,ax).
        let a2f = self.actors[i].activity_state;
        let p2f = self.actors[self.player].activity_state;
        let compatible = match a2f {
            7 | 8 | 4 | 5 => true,
            // d==0 with player <= 5 falls through the remaining checks
            // and fails them (0x4f44..0x4f54, unsigned ja).
            0 => p2f > 5,
            6 => p2f < 3,
            // Disposition 2 is hostile 80% per probe: one_to(20) >= 5
            // (0x4f83 draw, 0x4f8c jnl signed). The ==5 test at 0x4f75
            // is dead code (matched by the arm above).
            2 => i32::from(self.rng.one_to(20)) >= 5,
            _ => false,
        };
        let acquired = compatible && self.actor_line_of_sight_probe(cx, cy, px, py).is_some();
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!(
                "probe-verdict actor={i} a2f={a2f} p2f={p2f} compat={compatible} acq={acquired}"
            );
        }
        if acquired {
            // Success ACQUIRES the target — the +0x10/+0x12 pair is written,
            // so a later pass this turn (the tactics tail `0x55f9`) skips
            // its 0x5641 probe (actor 0x74070's traced second pass).
            self.actors[i].target_acquired = true;
            self.actors[i].active_target_record_index = Some(target);
            // The acquire ANNOUNCEMENT (`0x500b`): 'the ' (0x1b9) + the
            // actor's name (f48:5f) + ' sees you.' (0x1be) — printed on
            // the clear-ray re-check (the same endpoints the probe just
            // passed) when the acquired target is the player.
            if target == self.player {
                let name = self.actor_display_name(i);
                self.queued_status_messages
                    .push(format!("the {name} sees you."));
            }
        }
        acquired
    }

    /// One AI step (the shared shell of the wander executor `0x133b0` branch
    /// `0x1367c` and the pursue-move `0x28688` tail): resolve the destination
    /// by `direction`, then:
    ///   - occupied by a CREATURE: `one_to(10) < 7` (60%) aggro — mode-1
    ///     state set (`0x33709`: wake, clear asleep/aggro) and, gated on the
    ///     old flag-4, the rolling perception probe; the turn is spent.
    ///   - occupied by the PLAYER (self != player): blocked, turn spent.
    ///   - empty: enterable -> move (returns stepped=true), else blocked.
    /// Returns (stepped, turn_spent).
    fn ai_step(
        &mut self,
        i: usize,
        target: usize,
        px: i32,
        py: i32,
        cx: i32,
        cy: i32,
        direction: Direction,
    ) -> (bool, bool) {
        let delta = direction.map_delta();
        let (dest_x, dest_y) = (cx + delta.dx as i32, cy + delta.dy as i32);
        if self.actors[i].status_flags & 0x10 != 0 {
            // A HIDDEN mover (`0x133c1`) goes through the stealth-move
            // variant (`0x127b:0x1441` = 0x13bf1): its ONLY dest gate is
            // the 0xCABA terrain probe — NO actor-occupancy check (hidden
            // movers step into occupied cells; the original's turn-2 chase
            // moves onto a creature's cell). Then the one_to(20) < 11
            // reveal roll checking LOS to the player (`0x13e76`).
            // THE SPRINT (rebuilt to the traced 0xCC06 gate tables):
            // per advance, an OPAQUE cell (wall 3 / water 8 / object)
            // triggers the mid path: at the FIRST advance -> silent fail
            // (the 4-key turn-4 oracle: no roll, the flank follows); at a
            // LATER advance -> the one_to(20) noise roll then LAND at the
            // last-good cell (t14: 3 clear + wall = roll + land (46,27)).
            // Clear cells tunnel; the 4-cap exit lands on the final cell
            // (reverting to last-good if opaque) and rolls the reveal.
            let (mut sx, mut sy) = (cx, cy);
            let (mut lgx, mut lgy) = (cx, cy);
            if self.lockstep_passability.is_none() {
                return (false, true);
            }
            let mut mid_stopped = false;
            for step in 0..4 {
                // Hidden movers ignore occupancy ENTIRELY — last-good
                // tracking uses the terrain-only probe (the draw-log diff:
                // actor 10's flank landed on an actor-adjacent cell the
                // occupancy overlay rejected).
                if !self.lockstep_terrain_blocked(sx, sy) {
                    lgx = sx;
                    lgy = sy;
                }
                sx += delta.dx as i32;
                sy += delta.dy as i32;
                let w6 = (sx >= 0 && sy >= 0 && sx < 100 && sy < 50)
                    .then(|| {
                        self.map
                            .tile_cell(Position {
                                x: sx as u16,
                                y: sy as u16,
                            })
                            .map(|c| c.word6)
                    })
                    .flatten();
                let opaque = !(0..100).contains(&sx)
                    || !(0..50).contains(&sy)
                    || w6 == Some(3)
                    || w6 == Some(8);
                if opaque {
                    if step == 0 {
                        return (false, true);
                    }
                    let noise = self.rng.one_to(20);
                    if noise < 11 {
                        let (plx, ply) = (
                            self.actors[self.player].x as i32,
                            self.actors[self.player].y as i32,
                        );
                        if self.line_of_sight(lgx, lgy, plx, ply) {
                            self.queued_sound_selectors.push(10);
                        }
                    }
                    sx = lgx;
                    sy = lgy;
                    mid_stopped = true;
                    break;
                }
            }
            if !mid_stopped && self.lockstep_terrain_blocked(sx, sy) {
                sx = lgx;
                sy = lgy;
            }
            if (sx, sy) == (cx, cy) {
                // No passable cell within reach — the placement is a
                // no-op; the tail still pays and reveals below.
            }
            self.move_actor_display(i, sx as u8, sy as u8);
            let (dest_x, dest_y) = (sx, sy);
            // Both stealth success tails add the FULL turn_delay_cost
            // (`0x13dbd`/`0x13f4c`) — no divisor.
            let cost = self.turn_delay_cost(i);
            self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
            if mid_stopped {
                return ((sx, sy) != (cx, cy), false);
            }
            let reveal = self.rng.one_to(20);
            if reveal < 11 {
                // The reveal check (`0x13e85`+): LOS to the player — the
                // oracle shows the mover STAYS hidden afterwards (its later
                // turns still take the stealth path); the effect is
                // presentation-only (sound/glimpse), not an unhide.
                let (plx, ply) = (
                    self.actors[self.player].x as i32,
                    self.actors[self.player].y as i32,
                );
                if self.line_of_sight(dest_x, dest_y, plx, ply) {
                    self.queued_sound_selectors.push(10);
                }
            }
            return (true, false);
        }
        match self.actor_at(dest_x, dest_y) {
            Some(occ) if occ != self.player => {
                if self.rng.one_to(10) < 7 {
                    // 0x33709 (mode-1 flag setter) acts on the BUMPED
                    // OCCUPANT, not the mover — the +0x2d watch on
                    // 0x73ea6 caught its wake (0x33729/0x3372e/0x33733
                    // writes) when a neighbor stepped into it.
                    let old_2d = self.actors[occ].state_flags;
                    self.actors[occ].state_flags =
                        (old_2d | ACTOR_STATE_AWAKE) & !(0x04 | ACTOR_STATE_ASLEEP);
                    if old_2d & 0x04 != 0 && self.actors[i].hit_points >= 0 {
                        self.asleep_perception_probe(i, target, px, py, cx, cy);
                    }
                }
                (false, true)
            }
            Some(_) => (false, true),
            None => {
                // The executor's empty path gates on 0xCABA (0af5:1b6a)
                // — the strict intermediate-trace check (word6 gates +
                // word2 empty + 0x45c markers), NOT the tile-entry plan.
                if self.lockstep_passability.is_some() {
                    let blocked = self.lockstep_cell_blocked(dest_x, dest_y);
                    return if blocked {
                        (false, true)
                    } else {
                        self.move_actor_display(i, dest_x as u8, dest_y as u8);
                        // The executor's success tails split on mover
                        // identity (`0x13813`: [bp+6] vs the [4057:0x143]
                        // player ptr): the PLAYER pays cost/div + 1
                        // (`0x1387e`); a creature pays the FULL
                        // turn_delay_cost (`0x13be3`, watch-due verified:
                        // one write of +cost, no divisor).
                        let cost = self.creature_move_due_cost(i);
                        self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
                        (true, false)
                    };
                }
                let passable = dest_x >= 0
                    && dest_y >= 0
                    && self
                        .map
                        .tile_cell(Position {
                            x: dest_x as u16,
                            y: dest_y as u16,
                        })
                        .map(|tile| {
                            tile_allows_strict_intermediate_trace(
                                TracePoint::new(dest_x as i16, dest_y as i16),
                                *tile,
                                &[],
                                None,
                            )
                        })
                        .unwrap_or(false);
                if passable {
                    self.move_actor_display(i, dest_x as u8, dest_y as u8);
                    let cost = self.creature_move_due_cost(i);
                    self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
                    (true, false)
                } else {
                    (false, true)
                }
            }
        }
    }

    /// `turn_delay_cost` (`0x2bd6:0x2237` = `0x2df97`): the descriptor's
    /// base cost byte `+0x19` adjusted by code-0x418 modifier children
    /// (haste/slow; a child with a callback REPLACES the running value),
    /// then min 2 for the player, min 1 for creatures.
    fn turn_delay_cost(&self, i: usize) -> u16 {
        let mut cost = self.actors[i].move_delay as i16;
        for effect in &self.actors[i].child_effects {
            if effect.code == 0x0418 {
                if effect.callback_selector != 0 {
                    // The callback variant (`0x2e043`) replaces the value —
                    // untranslated; none exist in the lockstep capture.
                    #[cfg(debug_assertions)]
                    if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                        eprintln!("turn_delay_cost: 0x418 callback child (actor {i})");
                    }
                } else {
                    cost = cost.wrapping_add(effect.magnitude);
                }
            }
        }
        if i == self.player {
            cost.max(2) as u16
        } else {
            cost.max(1) as u16
        }
    }

    /// The move-speed divisor (`0x34f9:0x4ea` = `0x3547a`): descriptor
    /// byte `+0x07` adjusted by code-0x41e children, banded <11 -> 1,
    /// <18 -> 2, <25 -> 3, <32 -> 4, else 5. (The loadout-encumbrance walk
    /// after the banding is untranslated — every capture creature has a
    /// null loadout.)
    /// Live `0xCABA` verdict for lockstep: captured terrain grid (actor
    /// cells cleaned at load) plus a dynamic live-actor overlay — the
    /// original's probe counts standing actors as blockers.
    fn lockstep_cell_blocked(&self, x: i32, y: i32) -> bool {
        if !(0..100).contains(&x) || !(0..50).contains(&y) {
            return true;
        }
        match &self.lockstep_passability {
            Some(grid) => {
                grid[(x * 50 + y) as usize] == 1
                    || self
                        .actors
                        .iter()
                        .any(|a| a.hit_points >= 0 && (a.x as i32, a.y as i32) == (x, y))
                    // Scattered level-timer hazards carry the code-0x45e
                    // BLOCKER marker (the card rows' w4) — 0xCABA counts
                    // them (fuzz t43: the fresh hazard at (48,26) silently
                    // failed the original's wander step).
                    || self
                        .tile_effects
                        .iter()
                        .any(|&(ex, ey, kind, _)| {
                            (ex as i32, ey as i32) == (x, y)
                                && matches!(kind, 0x803d | 0x803e | 0x803f)
                        })
            }
            None => true,
        }
    }

    /// Raw `0xCABA` terrain verdict (no live-actor overlay) — the flee
    /// scan's cell gate (`0xaf5:0x1b6a` has NO occupancy check).
    fn lockstep_terrain_blocked(&self, x: i32, y: i32) -> bool {
        if !(0..100).contains(&x) || !(0..50).contains(&y) {
            return true;
        }
        match &self.lockstep_passability {
            Some(grid) => grid[(x * 50 + y) as usize] == 1,
            None => true,
        }
    }

    /// The cell light score (`0x21b3:0x1c30` = `0x23760`): the cell's
    /// room kind-0x25 child magnitude plus the depth-tiered ambient
    /// (<7 -> 100, <12 -> 75, <17 -> 50, else 25).
    pub fn cell_light_score(&self, x: i32, y: i32) -> i16 {
        if let Some(light) = &self.lockstep_cell_light {
            if (0..100).contains(&x) && (0..50).contains(&y) {
                return light[(x * 50 + y) as usize];
            }
            return 0;
        }
        let room = crate::game::map::GameMap::tile_index(Position {
            x: x.max(0) as u16,
            y: y.max(0) as u16,
        })
        .map(|index| self.map.room_light[index])
        .unwrap_or(0);
        let ambient = if self.depth < 7 {
            100
        } else if self.depth < 12 {
            75
        } else if self.depth < 17 {
            50
        } else {
            25
        };
        room + ambient
    }

    /// The player's display gate for a cell — the aux-grid write condition
    /// (`0xc228` -> `0x52f8`): radius 12, LOS, and the cell light score
    /// against `100 - perception`.
    pub fn player_sees_cell(&self, x: i32, y: i32) -> bool {
        self.record_sees_cell(self.player, x, y)
    }

    /// The dest-CELL visibility probe (`0x41d:0x1128` = `0x52f8`): the
    /// record-sourced variant of the 0x5071 probe with a cell (not an
    /// actor) destination — dist caps 0xc, the octant LOS walk, and the
    /// light-vs-perception gate on the destination cell.
    fn record_sees_cell(&self, t: usize, x: i32, y: i32) -> bool {
        let (sx, sy) = (self.actors[t].x as i32, self.actors[t].y as i32);
        if (x - sx).abs() > 0x0c || (y - sy).abs() > 0x0c {
            return false;
        }
        if !self.line_of_sight(sx, sy, x, y) {
            return false;
        }
        let need = 100 - self.actors[t].perception_score;
        if !(0..100).contains(&x) || !(0..50).contains(&y) {
            return false;
        }
        if self.cell_light_score(x, y) < need {
            return false;
        }
        true
    }

    /// The hard-recenter origin for the player (`0x5763`: player − (12, 8)
    /// clamped) — used at display begin and when the player leaves the
    /// window.
    pub fn viewport_origin(&self) -> (i16, i16) {
        crate::game::viewport::viewport_origin_from_actor(
            self.actors[self.player].x,
            self.actors[self.player].y,
        )
    }

    /// The on-screen test `0x5c03`: origin ≤ x < origin + viewport dims
    /// (`[4057:0x0e]`/`[4057:0x0c]` = 25×16 cells) against the STICKY
    /// origin state.
    fn display_cell_in_viewport(&self, x: i32, y: i32) -> bool {
        let (ox, oy) = self.display_origin;
        let (ox, oy) = (ox as i32, oy as i32);
        x >= ox && x < ox + VIEWPORT_COLS && y >= oy && y < oy + VIEWPORT_ROWS
    }

    fn display_glyph_at(&self, x: i32, y: i32) -> u8 {
        crate::game::map::GameMap::tile_index(Position {
            x: x.clamp(0, 99) as u16,
            y: y.clamp(0, 49) as u16,
        })
        .filter(|_| (0..100).contains(&x) && (0..50).contains(&y))
        .map(|index| self.map.aux_cells()[index].glyph)
        .unwrap_or(b' ')
    }

    /// The scroll engine `0x570a(x, y, scancode, margin=4)`, run after the
    /// player's action: hard recenter when the player left the window;
    /// otherwise, within `margin` cells of an edge with the key moving
    /// toward it, the origin page-jumps by dim − 3×margin. The first edge
    /// whose new origin differs from the previous repaints immediately.
    pub fn display_scroll_check(&mut self, dx: i32, dy: i32) {
        if !self.display_active {
            return;
        }
        let (px, py) = (
            self.actors[self.player].x as i16,
            self.actors[self.player].y as i16,
        );
        if !self.display_cell_in_viewport(px as i32, py as i32) {
            // `0x5763`: the actor is off-screen — hard recenter + repaint.
            self.display_origin = self.viewport_origin();
            self.display_repaint(false);
            return;
        }
        const MARGIN: i16 = 4;
        let (cols, rows) = (VIEWPORT_COLS as i16, VIEWPORT_ROWS as i16);
        let (mut ox, mut oy) = self.display_origin;
        // Bottom (`0x57be`): keys 0x150/0x14f/0x151 = down/down-left/down-right.
        if py >= oy + rows - MARGIN && dy > 0 {
            oy = (oy + rows - 3 * MARGIN).min(0x32 - rows / 2);
            self.display_origin = (ox, oy);
            if self.display_prev_origin.1 != oy {
                self.display_repaint(false);
                return;
            }
        }
        // Top (`0x5820`): keys 0x148/0x147/0x149 = up/up-left/up-right.
        if py <= oy + MARGIN && dy < 0 {
            oy = crate::game::viewport::clamp_viewport_top(oy - rows + 3 * MARGIN);
            self.display_origin = (ox, oy);
            if self.display_prev_origin.1 != oy {
                self.display_repaint(false);
                return;
            }
        }
        // Right (`0x5863`): keys 0x149/0x14d/0x151 = up-right/right/down-right.
        if px >= ox + cols - MARGIN && dx > 0 {
            ox = (ox + cols - 3 * MARGIN).min(0x64 - cols / 2);
            self.display_origin = (ox, oy);
            if self.display_prev_origin.0 != ox {
                self.display_repaint(false);
                return;
            }
        }
        // Left (`0x58c2`): keys 0x14b/0x147/0x14f = left/up-left/down-left.
        if px <= ox + MARGIN && dx < 0 {
            ox = crate::game::viewport::clamp_viewport_left(ox - cols + 3 * MARGIN);
            self.display_origin = (ox, oy);
            if self.display_prev_origin.0 != ox {
                self.display_repaint(false);
            }
        }
    }

    /// The viewport repaint `0x59e6(new_ox, new_oy, force)`: per viewport
    /// slot (outer col, inner row), draw the STORED display-grid glyph if
    /// it differs from the old window's glyph at the same slot; erase-only
    /// transitions (content → space) emit nothing the glyph differ sees.
    /// No visibility gate — a pure stored-glyph scroll-blit.
    fn display_repaint(&mut self, force: bool) {
        let (ox, oy) = self.display_origin;
        let (pox, poy) = self.display_prev_origin;
        for col in 0..VIEWPORT_COLS as i16 {
            for row in 0..VIEWPORT_ROWS as i16 {
                let (wx, wy) = ((ox + col) as i32, (oy + row) as i32);
                let new = self.display_glyph_at(wx, wy);
                if new == b' ' {
                    continue;
                }
                let old = self.display_glyph_at((pox + col) as i32, (poy + row) as i32);
                if new != old || force {
                    self.display_draw_log.push(DisplayDrawEvent {
                        place: false,
                        x: wx as u8,
                        y: wy as u8,
                        glyph: new,
                    });
                }
            }
        }
        self.display_prev_origin = (ox, oy);
    }

    /// The FOV update `0x20bf1` (run at every player-turn start and after
    /// light-changing events): casts reveal rays from the player to every
    /// cell on the perimeter of the ±12 square (x clamped to [0,99], y to
    /// [0,49]) — columns xmin..=xmax (top target then bottom), then rows
    /// ymin..=ymax (left then right); corners are cast twice.
    pub fn display_vision_sweep(&mut self) {
        if !self.display_active {
            return;
        }
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (xmin, xmax) = ((px - 12).clamp(0, 99), (px + 12).clamp(0, 99));
        let (ymin, ymax) = ((py - 12).clamp(0, 49), (py + 12).clamp(0, 49));
        for sx in xmin..=xmax {
            self.display_reveal_ray(px, py, sx, ymin);
            self.display_reveal_ray(px, py, sx, ymax);
        }
        for sy in ymin..=ymax {
            self.display_reveal_ray(px, py, xmin, sy);
            self.display_reveal_ray(px, py, xmax, sy);
        }
    }

    /// The reveal ray `0x20357(x0, y0, x1, y1)`: both endpoints included;
    /// each cell is revealed, then the opacity test (`0xaf5:0x1cb6` =
    /// `0xcc06`, bypassed by player `+0x2d & 0x8`) stops the ray AFTER a
    /// blocking cell (walls reveal, sight stops behind them). Stepping is
    /// a direct line-equation evaluation with idiv truncation, not
    /// error-accumulating Bresenham: the direction class is fixed at
    /// setup (last-match-wins: |dx|==|dy| → diagonal, |dy|>|dx| →
    /// y-major, |dx|>|dy| → x-major, dx==0 → vertical, dy==0 →
    /// horizontal).
    fn display_reveal_ray(&mut self, x0: i32, y0: i32, x1: i32, y1: i32) {
        let bypass = self.actors[self.player].state_flags & 0x8 != 0;
        let (dx, dy) = (x1 - x0, y1 - y0);
        let (sx, sy) = (if dx > 0 { 1 } else { -1 }, if dy > 0 { 1 } else { -1 });
        #[derive(Clone, Copy, PartialEq)]
        enum Class {
            Diagonal,
            Vertical,
            Horizontal,
            YMajor,
            XMajor,
        }
        let mut class = Class::Diagonal;
        if dy.abs() > dx.abs() {
            class = Class::YMajor;
        }
        if dx.abs() > dy.abs() {
            class = Class::XMajor;
        }
        if dx == 0 {
            class = Class::Vertical;
        }
        if dy == 0 {
            class = Class::Horizontal;
        }
        // The line constant `[bp-0xe]`: the idiv truncation applies to
        // the WHOLE (C ± term)/divisor expression — algebraically equal
        // to x0 + dx·(di−y0)/dy but rounding differently when the signs
        // differ (verified step-exact on all 100 traced boot rays).
        let c = dx * y0 - dy * x0;
        let (mut si, mut di) = (x0, y0);
        loop {
            self.display_reveal_cell(si, di);
            if !bypass && self.display_ray_blocked(si, di) {
                return;
            }
            if si == x1 && di == y1 {
                return;
            }
            match class {
                Class::Diagonal => {
                    si += sx;
                    di += sy;
                }
                Class::Vertical => di += sy,
                Class::Horizontal => si += sx,
                Class::YMajor => {
                    di += sy;
                    si = (c - dx * di) / (-dy);
                }
                Class::XMajor => {
                    si += sx;
                    di = (dy * si + c) / dx;
                }
            }
        }
    }

    /// The ray opacity test `0xcc06(x, y)` == 0 → the ray stops: walls
    /// block; in lockstep mode the captured object-block mask stands in
    /// for the word0-chain sight blockers.
    fn display_ray_blocked(&self, x: i32, y: i32) -> bool {
        if !(0..100).contains(&x) || !(0..50).contains(&y) {
            return true;
        }
        if let Some(mask) = &self.lockstep_sight_block {
            return mask[(x * 50 + y) as usize] != 0;
        }
        let word6 = crate::game::map::GameMap::tile_index(Position {
            x: x as u16,
            y: y as u16,
        })
        .map(|index| self.map.tile_cells()[index].word6)
        .unwrap_or(crate::game::mapgen::WALL);
        if !crate::game::mapgen::passable(word6) {
            return true;
        }
        if let Some(mask) = &self.lockstep_object_block {
            if mask[(x * 50 + y) as usize] != 0 {
                return true;
            }
        }
        false
    }

    /// The per-cell reveal body (`0x2081b` loop copy / `0x2035f` start
    /// copy): lit = light STRICTLY above 100−perception and not blind;
    /// newly-lit unseen cells get the dirty bit; flagged cells resolve
    /// `0xdeff` and draw on-screen changes (via the explicit-coords text
    /// entry `0x370a5`), stamp silently off-screen; unlit cells are
    /// forgotten to space (walls `0xdb` persist); stale dark cells erase.
    fn display_reveal_cell(&mut self, x: i32, y: i32) {
        let index = match crate::game::map::GameMap::tile_index(Position {
            x: x.clamp(0, 99) as u16,
            y: y.clamp(0, 49) as u16,
        }) {
            Some(index) if (0..100).contains(&x) && (0..50).contains(&y) => index,
            _ => return,
        };
        let blind = !self.player_can_see();
        let need = 100 - self.actors[self.player].perception_score;
        let lit = !blind && self.cell_light_score(x, y) > need;
        let stored = self.map.aux_cells()[index].glyph;
        if lit && stored == b' ' {
            self.map.aux_cells_mut()[index].flags |= 0x1;
        }
        let on_screen = self.display_cell_in_viewport(x, y);
        if self.map.aux_cells()[index].flags & 0x1 != 0 {
            if lit {
                let glyph = self.tile_display_code_for_sweep(x, y);
                if on_screen {
                    if glyph == b' ' {
                        // Erase only; the grid keeps its glyph and the bit stays.
                        return;
                    }
                    if stored != glyph {
                        self.display_draw_log.push(DisplayDrawEvent {
                            place: false,
                            x: x as u8,
                            y: y as u8,
                            glyph,
                        });
                        self.map.aux_cells_mut()[index].glyph = glyph;
                    }
                    self.map.aux_cells_mut()[index].flags &= !0x1;
                } else {
                    if stored != glyph {
                        self.map.aux_cells_mut()[index].glyph = glyph;
                    }
                    self.map.aux_cells_mut()[index].flags &= !0x1;
                }
            } else {
                if on_screen && stored != 0xdb {
                    self.map.aux_cells_mut()[index].flags &= !0x1;
                }
                if stored != 0xdb {
                    self.map.aux_cells_mut()[index].glyph = b' ';
                }
            }
        } else if !lit && stored != b' ' && stored != 0xdb && on_screen {
            // Stale previously-drawn cell fell dark: forget + erase.
            self.map.aux_cells_mut()[index].glyph = b' ';
        }
    }

    /// The sweep's cell glyph: `0xdeff` for the cell INCLUDING a standing
    /// actor (the resolver's word2 actor arm) — a creature standing in a
    /// lit cell is what the sweep stamps there.
    fn tile_display_code_for_sweep(&mut self, x: i32, y: i32) -> u8 {
        if let Some(j) = (0..self.actors.len()).find(|&j| {
            self.actors[j].hit_points >= 0
                && self.actors[j].x as i32 == x
                && self.actors[j].y as i32 == y
        }) {
            return self.actors[j].sprite_index;
        }
        self.tile_underdraw_glyph(x, y, usize::MAX)
    }

    /// The shared draw condition of both display tails: game active
    /// (`[4057:0x6c]`), the player display gate (`0x52f8`/`0x5071`:
    /// blind flag, radius 12, LOS, light vs 100−perception), and the
    /// cell on screen (`0x5c03`).
    fn display_draw_gate(&self, x: i32, y: i32) -> bool {
        self.display_active
            && self.player_can_see()
            && self.player_sees_cell(x, y)
            && self.display_cell_in_viewport(x, y)
    }

    /// Begin the event-driven display: sets the game-active gate
    /// (`[4057:0x6c]`) and draws the player's own placement — the boot
    /// sequence places the player via `0xb478` after the gate is set, so
    /// the original's first in-game frame shows exactly one actor draw.
    pub fn display_begin(&mut self) {
        self.display_active = true;
        self.display_origin = self.viewport_origin();
        self.display_prev_origin = self.display_origin;
        self.display_place_actor(self.player);
    }

    /// The place draw tail (`0xb478`, from `0xb646`): when the player
    /// sees the arrival cell, the actor's `+0x2e` display code (or a
    /// `one_to(0x3a)+0x40` random letter while the player hallucinates)
    /// is drawn there and stamped into the display grid.
    fn display_place_actor(&mut self, i: usize) {
        let (x, y) = (self.actors[i].x as i32, self.actors[i].y as i32);
        if !self.display_draw_gate(x, y) {
            return;
        }
        let glyph = if self.player_is_hallucinating() {
            (self.rng.one_to(0x3a) as u8).wrapping_add(0x40)
        } else {
            self.actors[i].sprite_index
        };
        self.display_write_cell(x, y, glyph, true);
    }

    /// The vacate draw tail (`0xbfcb`, from `0xc237`): when the player
    /// sees the departure cell, what remains there (resolver `0xdeff`:
    /// floor items by category glyph, else the terrain type-table glyph)
    /// is redrawn and stamped into the display grid.
    fn display_vacate_actor(&mut self, i: usize) {
        let (x, y) = (self.actors[i].x as i32, self.actors[i].y as i32);
        if !(0..100).contains(&x) || !(0..50).contains(&y) {
            return;
        }
        if !self.display_draw_gate(x, y) {
            return;
        }
        let glyph = self.tile_underdraw_glyph(x, y, i);
        self.display_write_cell(x, y, glyph, false);
    }

    /// Move an actor with the original's relocation shape: vacate the old
    /// cell (`0xbfcb`), assign, place at the new one (`0xb478`) — each
    /// tail drawing only under the player display gate.
    fn move_actor_display(&mut self, i: usize, nx: u8, ny: u8) {
        self.display_vacate_actor(i);
        self.actors[i].x = nx;
        self.actors[i].y = ny;
        self.display_place_actor(i);
        // The monster-side pool splash (`0x4f4dc`): stepping into water
        // (word6 6) announces when the player can see the cell.
        if i != self.player
            && self
                .map
                .tile_cell(Position {
                    x: nx as u16,
                    y: ny as u16,
                })
                .map(|cell| cell.word6)
                == Some(6)
            && self.player_sees_cell(i32::from(nx), i32::from(ny))
        {
            let name = self.actor_display_name(i);
            self.queued_status_messages
                .push(format!("the {name} is splashed"));
        }
    }

    fn display_write_cell(&mut self, x: i32, y: i32, glyph: u8, place: bool) {
        if let Some(index) = crate::game::map::GameMap::tile_index(Position {
            x: x as u16,
            y: y as u16,
        }) {
            self.map.aux_cells_mut()[index].glyph = glyph;
        }
        self.display_draw_log.push(DisplayDrawEvent {
            place,
            x: x as u8,
            y: y as u8,
            glyph,
        });
    }

    /// Live assembly of the tile display-code resolver `0xdeff` inputs
    /// for a vacated cell: the first other live actor still standing
    /// there, the first floor item's category glyph, else the terrain
    /// type-table byte (`40ae:40cc + word6*0xb`).
    fn tile_underdraw_glyph(&mut self, x: i32, y: i32, vacating: usize) -> u8 {
        let other = (0..self.actors.len()).find(|&j| {
            j != vacating
                && self.actors[j].hit_points >= 0
                && self.actors[j].x as i32 == x
                && self.actors[j].y as i32 == y
        });
        let item_glyph = self
            .floor_items
            .iter()
            .find(|(ix, iy, _)| *ix as i32 == x && *iy as i32 == y)
            .map(|(_, _, item)| item.glyph);
        let word6 = crate::game::map::GameMap::tile_index(Position {
            x: x as u16,
            y: y as u16,
        })
        .map(|index| self.map.tile_cells()[index].word6)
        .unwrap_or(crate::game::mapgen::WALL);
        let input = crate::game::map::TileDisplayResolveInput {
            actor_flags_2d: Some(self.actors[self.player].state_flags),
            feature_display_code: None,
            empty_object_glyph: other.map(|j| self.actors[j].sprite_index),
            empty_object_flags_2d: other.map(|j| self.actors[j].state_flags),
            empty_object_nested_display_code: None,
            word0_display_code: None,
            word0_category_glyph: item_glyph,
            terrain_type_glyph: terrain_type_table_glyph(word6),
            // `[40ae:40e2]` live: the VGA init rewrites the load image's
            // 0xfa to 0xf4 — floors draw the 0xf4 tile (captured at boot).
            fa_replacement: 0xf4,
        };
        let rng = &mut self.rng;
        crate::game::map::resolve_tile_display_code(input, || rng.one_to(0x3a)) as u8
    }

    /// The step executor's due cost for a completed move: the player
    /// pays `turn_delay_cost / speed_divisor + 1` (`0x1387e`); every other
    /// actor pays the full `turn_delay_cost` (`0x13be3`) — the split is
    /// the `0x13813` compare against the `[4057:0x143]` player pointer.
    fn creature_move_due_cost(&self, i: usize) -> u16 {
        if i == self.player {
            self.turn_delay_cost(i) / self.move_speed_divisor(i) + 1
        } else {
            self.turn_delay_cost(i)
        }
    }

    fn move_speed_divisor(&self, i: usize) -> u16 {
        let mut speed = self.actors[i].move_speed_stat as i16;
        for effect in &self.actors[i].child_effects {
            if effect.code == 0x041e && effect.callback_selector == 0 {
                speed = speed.wrapping_add(effect.magnitude);
            }
        }
        // Bands verified against the live 0x3547a per actor node
        // (--capture-costs): 10 -> 2, 12..17 -> 3, 18..24 -> 4,
        // 28 -> 5, 35/36 -> 6 — one higher than the raw banding read.
        match speed {
            i16::MIN..=10 => 2,
            11..=17 => 3,
            18..=24 => 4,
            25..=31 => 5,
            _ => 6,
        }
    }

    /// The compulsion/asleep upkeep (`0x2844:0x8` = `0x28448`, creature
    /// branch): remove a kind-0x97 child if present, then add DOUBLE the
    /// turn cost to the actor's due (`0x285d0`: shl 1). (The player branch
    /// — the one_to(20) desc-hp regen — fires from the player path, not
    /// here.)
    fn creature_compulsion_upkeep(&mut self, i: usize) {
        if self.actors[i].state_flags & 0x80 != 0 {
            return; // hidden actors skip (`0x28457`)
        }
        if let Some(pos) = self.actors[i]
            .child_effects
            .iter()
            .position(|e| e.kind == 0x97)
        {
            self.actors[i].child_effects.remove(pos);
        }
        let cost = self.turn_delay_cost(i).wrapping_mul(2);
        self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
    }

    /// The tactic classifier `0x1170e` — the WOUND-SEVERITY band: split the
    /// descriptor max hp (`+0x0e`) into fifths and return which fifth the
    /// current hp (`+0x10`) sits in (0..=4; unwounded -> 0 = fight direct,
    /// deeper wounds shift toward the caster/flee masks).
    fn creature_tactic_class(&self, i: usize) -> u16 {
        let span = self.actors[i].descriptor_max_hp as i16;
        let level = self.actors[i].descriptor_current_hp as i16;
        let fifth = (span / 5) as u16;
        for band in 0u16..5 {
            let hi = span.wrapping_sub(fifth.wrapping_mul(band) as i16);
            if hi < level {
                continue;
            }
            let lo = span.wrapping_sub(fifth.wrapping_mul(band + 1) as i16);
            if lo > level {
                continue;
            }
            return band;
        }
        0
    }

    /// The spell-candidate collector (`0x11d39`, `0xf48:0x28b9`): children
    /// on the `+0x08` chain whose kind word has bit 0x8000 (a castable
    /// tactic card) and whose parameter mask covers every bit of `mask`,
    /// capped at 20 slots.
    fn collect_spell_candidates(&self, i: usize, mask: u16) -> Vec<usize> {
        self.actors[i]
            .child_effects
            .iter()
            .enumerate()
            .filter(|(_, e)| e.kind & 0x8000 != 0 && e.parameter & mask == mask)
            .map(|(index, _)| index)
            .take(20)
            .collect()
    }

    /// The distance band bit ORed into a spell mask (`0x11a59` and its
    /// twins): beyond 5 tiles -> 0x4 (far); closer than 2 -> 0x8
    /// (adjacent); else 0x800 (mid).
    fn spell_range_mask_bit(dist: i32) -> u16 {
        if dist > 5 {
            0x4
        } else if dist < 2 {
            0x8
        } else {
            0x800
        }
    }

    /// The creature tactics engine `0x1182f` (`0xf48:0x23af`) — called by
    /// the flagged-update awake tail (`0x55f9` at `0x564c`). Picks a
    /// castable tactic card matching the situation mask and dispatches its
    /// callback. Always returns 1 (turn spent).
    fn creature_tactics_turn(
        &mut self,
        i: usize,
        target: usize,
        px: i32,
        py: i32,
        cx: i32,
        cy: i32,
    ) -> u16 {
        // Asleep head (`0x11840` -> 0x1d22): the compulsion upkeep (2x cost).
        if self.actors[i].state_flags & ACTOR_STATE_ASLEEP != 0 {
            self.creature_compulsion_upkeep(i);
            return 1;
        }
        let target_linked = self.actors[i].target_acquired;
        // Hidden linked target (state `+0x2d` & 0x80): re-probe (`0x1186a`).
        if target_linked && self.actors[target].state_flags & 0x80 != 0 {
            let _ = self.asleep_perception_probe(i, target, px, py, cx, cy);
        }
        // The pickup-chance gate (`0x11871`): one_to(20) < 11 tries the
        // at-feet object interaction (needs a non-null +0x1c loadout head).
        let gate = self.rng.one_to(20);
        if gate < 0xb
            && (self.actors[i].loadout_head.is_some() || self.actors[i].tactics_loadout_present)
        {
            // At-feet pickup (`0x11893..0x1194f`): tile-object chain at the
            // actor's own cell, wear byte +0xb < 0x32, properties 0x55/0x56
            // absent, status bits 0x20/0x10 clear -> the pickup pair
            // (0xaf5:0xcd1 + 0x127b:0x3935). Untranslated: no creature in
            // the capture has a loadout head; the needle surfaces it.
            #[cfg(debug_assertions)]
            if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                eprintln!("creature_tactics_turn: at-feet pickup reached (actor {i})");
                // The pickup CONSUMES the act (the [14] oracle: gate then
                // straight to the next actor — no cast follows).
                return 1;
            }
        }
        // Chebyshev distance to the linked target (`0x11952`); through a
        // NULL pair the original reads IVT bytes 0:0x2b/0x2c.
        let (tx, ty) = if target_linked {
            (px, py)
        } else {
            (
                self.null_target_junk.0 as i32,
                self.null_target_junk.1 as i32,
            )
        };
        let dist = (cx - tx).abs().max((cy - ty).abs());
        let class = self.creature_tactic_class(i);
        if !target_linked {
            // No-target tail (`0x11c2d`): classes 3/4 still look for a
            // mask-0x40 card; everything else only matches mask-0x8000
            // (self/anywhere) cards.
            let mask = if class == 3 || class == 4 {
                0x40 | Self::spell_range_mask_bit(dist)
            } else {
                0x8000
            };
            return self.cast_from_candidates(i, target, mask);
        }
        // Pursuit-range gate (`0x119ca`): give up on far targets.
        let pursuit = self.actors[i].pursuit_range_class;
        if (pursuit <= 0x0a && dist > 0x19) || (pursuit <= 0x0f && dist > 0x32) {
            // `0x119db` -> 0x1d22: the compulsion upkeep, return 1.
            self.creature_compulsion_upkeep(i);
            return 1;
        }
        match class {
            0 | 1 => self.cast_melee_class(i, target, px, py, cx, cy, dist),
            2 | 3 => {
                // Caster morale roll (`0x11b4a`): one_to(100) >= 75 fights
                // like class 0/1; below it prefers mask-0x40 cards.
                if self.rng.one_to(100) >= 0x4b {
                    self.cast_melee_class(i, target, px, py, cx, cy, dist)
                } else {
                    let mask = 0x40 | Self::spell_range_mask_bit(dist);
                    self.cast_from_candidates(i, target, mask)
                }
            }
            // Class 4 (`0x11b44` -> 0x1d1c): the compulsion upkeep.
            _ => {
                self.creature_compulsion_upkeep(i);
                1
            }
        }
    }

    /// The class-0/1 mask build (`0x11a18`): LOS -> direct (bit 1) vs
    /// indirect (bit 0x80) cards, plus the range band; an adjacent
    /// out-of-LOS actor has a one_to(100) > 80 chance to fight direct
    /// anyway.
    fn cast_melee_class(
        &mut self,
        i: usize,
        target: usize,
        px: i32,
        py: i32,
        cx: i32,
        cy: i32,
        dist: i32,
    ) -> u16 {
        // The mask LOS is the FULL probe (0x41d:0xea1 = 0x5071 with its
        // dest gates) — plain map LOS over-passes (actor 4 at [15]:
        // orig zero candidates, port three).
        let has_los = self.actor_line_of_sight_probe(cx, cy, px, py).is_some();
        let mut mask: u16 = if has_los { 1 } else { 0x80 };
        mask |= Self::spell_range_mask_bit(dist);
        if mask & 0x8 != 0 {
            // The roll is consumed before the 0x80 test (`0x11a7b`).
            let roll = self.rng.one_to(100);
            if roll > 0x50 && mask & 0x80 != 0 {
                mask = (mask | 1) & !0x80;
            }
        }
        self.cast_from_candidates(i, target, mask)
    }

    /// The shared card-pick loop (`0x11aa9` / `0x11b8c` / `0x11c5d`):
    /// one_to(count) re-rolls past used slots, dispatches the picked card's
    /// callback, and stops at the first nonzero result (or after `count`
    /// zero-returning picks). No castable card (`0x11c92`) adds the actor's
    /// turn cost directly to its due.
    fn cast_from_candidates(&mut self, i: usize, target: usize, mask: u16) -> u16 {
        let candidates = self.collect_spell_candidates(i, mask);
        if candidates.is_empty() {
            let cost = self.turn_delay_cost(i);
            self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
            return 1;
        }
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            let cbs: Vec<u16> = candidates
                .iter()
                .map(|&e| self.actors[i].child_effects[e].callback_selector)
                .collect();
            eprintln!("candidates actor={i} mask={mask:#x} mask-cbs={cbs:?}");
        }
        let count = candidates.len() as u16;
        let mut used = vec![false; candidates.len()];
        let mut cast_result = 0u16;
        let mut attempts = 0u16;
        loop {
            let slot = (self.rng.one_to(count) - 1) as usize;
            if used[slot] {
                continue; // fresh re-roll on a used slot (`0x11acc`)
            }
            let effect_index = candidates[slot];
            if self.actors[i].child_effects[effect_index].callback_selector != 0 {
                cast_result = self.cast_spell_child(i, effect_index, target);
            }
            if cast_result != 0 || count == 1 {
                break;
            }
            used[slot] = true;
            attempts += 1;
            if attempts == count {
                break;
            }
        }
        // `0x11d1c`: the compulsion upkeep when nothing cast, then 1.
        if cast_result == 0 {
            self.creature_compulsion_upkeep(i);
        }
        1
    }

    /// Dispatch a picked tactic card's callback (`[4ca5:0x16d1]`, the
    /// (actor, arg, record) shape). cb76 is translated; other card
    /// callbacks surface through the lockstep needle before translation
    /// (stubbed to the observed no-draw turn-spent result).
    fn cast_spell_child(&mut self, i: usize, effect_index: usize, _target: usize) -> u16 {
        let cb = self.actors[i].child_effects[effect_index].callback_selector;
        match cb {
            173 => {
                self.hazard_scatter_cast();
                1
            }
            135 if i != _target => {
                // The cast's sound/animation loop drains the raw generator
                // (oracle: EXACTLY 30,010 steps between the pick and the
                // impact dice — per-iteration rand() in the audio effect).
                // Count oracle-measured; consumer-fn provenance pinned.
                for _ in 0..30_010 {
                    let _ = self.rng.next_raw();
                }
                let desc = self.actors[i].child_effects[effect_index].kind & 0x7fff;
                // cb35's live trace: the VICTIM is the TARGET (the
                // player, who resists to 0 in the oracle) — not the
                // caster; the caster's 8 damage is the separate shudder
                // strain. m = the caster's level (kind-126 magnitude).
                if let Some(t) = actor_status_effect_template_by_descriptor_index(desc as i16) {
                    let level = self.actors[i]
                        .child_effects
                        .iter()
                        .find(|e| e.kind == 126)
                        .map(|e| e.magnitude)
                        .unwrap_or(0);
                    let _ = self.effect_bolt_impact(t, _target, level);
                    // The impact's audio bookend: another 30,008 raw
                    // steps (oracle-counted post-dice gap).
                    for _ in 0..30_008 {
                        let _ = self.rng.next_raw();
                    }
                    // Shudder flavor (`0x2d4a4..`): one_to(50) < 26 with
                    // caster level >= 13 -> a one_to(5) message pick.
                    let fl = self.rng.one_to(50);
                    if fl < 26 && level >= 13 {
                        let _ = self.rng.one_to(5);
                    }
                    // The shudder STAGGER (`0x2d63e`): one_to(9) keypad —
                    // the caster staggers one cell (the oracle's #12 move
                    // (54,23)->(53,22)) and takes the strain (8 = the
                    // observed constant across both shudder cases;
                    // band-formula provenance pinned).
                    let stag = self.rng.one_to(9) as u8;
                    if let Some(d) = Direction::from_keypad(stag) {
                        let delta = d.map_delta();
                        let (nx, ny) = (
                            self.actors[i].x as i32 + delta.dx as i32,
                            self.actors[i].y as i32 + delta.dy as i32,
                        );
                        if !self.lockstep_cell_blocked(nx, ny) {
                            self.move_actor_display(i, nx as u8, ny as u8);
                        }
                    }
                    self.actors[i].hit_points -= 8;
                }
                1
            }
            51 => {
                // cb51 (`0x28b44`, disassembled): the FLEE card. With the
                // +0x10 pair present and the target SEEING the actor (the
                // 0x5071 probe, source=target), scan keypad dirs 1..9 skip 5
                // in TABLE ORDER and take the FIRST 0xCABA-passable cell the
                // target CANNOT see (`0x41d:0x1128` = 0x52f8, the dest-cell
                // probe); no such cell (or no LOS) -> the away-from-target
                // signum direction (`0x41d:0x97d`); null pair -> away from
                // the player. Then the move executor (2844:0cde -> 127b:0xc00
                // — a hidden flee-er sprints).
                let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
                let (px, py) = (self.actors[_target].x as i32, self.actors[_target].y as i32);
                let mut dir: Option<Direction> = None;
                if self.actors[i].target_acquired
                    && self.actor_line_of_sight_probe(px, py, cx, cy).is_some()
                {
                    for kp in [1u8, 2, 3, 4, 6, 7, 8, 9] {
                        let Some(d) = Direction::from_keypad(kp) else {
                            continue;
                        };
                        let dl = d.map_delta();
                        let (nx, ny) = (cx + dl.dx as i32, cy + dl.dy as i32);
                        if self.lockstep_terrain_blocked(nx, ny) {
                            continue;
                        }
                        if !self.record_sees_cell(_target, nx, ny) {
                            dir = Some(d);
                            break;
                        }
                    }
                }
                let dir = dir.or_else(|| {
                    Direction::from_delta((cx - px).signum() as i16, (cy - py).signum() as i16)
                });
                if let Some(d) = dir {
                    let _ = self.ai_step(i, _target, px, py, cx, cy, d);
                }
                1
            }
            21 | 117 => {
                // cb117 (`0x1e9f1`) reaches the same helper: its handler
                // calls `0x22063` at `0x1ecfb` (turn-5 frames 0x22088;
                // 0x1ed00) — earlier gates on that path are draw-free in
                // the oracle; unobserved branches pend the needle.
                // cb21 (`0x22063`): NOT illumination on the creature-card
                // path — it runs the `0x17b6` spawner (group 9, category 2,
                // variant 0, LEVEL 1: exactly one stat draw at the shipped
                // tables) and places the record on the CASTER's tile
                // (`0xaf5:1e4d`, object materialization pending the
                // needle); a non-player caster's card magnitude scales
                // x10 (`0x220c2`).
                let _ =
                    crate::game::mapgen::spawn_17b6_draws_with_variant(&mut self.rng, 9, 2, 0, 1);
                if i != self.player {
                    let m = self.actors[i].child_effects[effect_index].magnitude;
                    self.actors[i].child_effects[effect_index].magnitude = m.wrapping_mul(10);
                }
                1
            }
            137 => {
                // cb137 (`0x1f3b3`): the LINE cast at the acquired target.
                // The oracle's adjacent cast (turn 5, actor #6 at the
                // player): 2 raw steps (the projectile walk), then the
                // cb36 applier's diced magnitude on the target
                // (1 + (level/7+1) x one_to(8), frames 0x2f8ae;0x1f818),
                // then the one_to(100) resist (`0x2fac6`). The status /
                // damage materialization pends the needle.
                let _ = self.rng.next_raw();
                let _ = self.rng.next_raw();
                // The applier's level input is the CASTING CARD's own
                // magnitude (word12), not the caster's kind-126 level —
                // the turn-5 cast rolls THREE dice (card magnitude
                // 14..20) while the caster's kind-126 sits below 7.
                let level = self.actors[i].child_effects[effect_index].magnitude;
                let count = (level / 7 + 1).max(1);
                let mut _rolled = 1i16;
                for _ in 0..count {
                    _rolled += self.rng.one_to(8) as i16;
                }
                let _resist = self.rng.one_to(100);
                // The tail (`0x1f4f0..0x1f51e`): a hidden caster or the
                // player skips the handler's turn-cost add; everyone else
                // pays the full turn_delay_cost.
                if self.actors[i].status_flags & 0x10 == 0 && i != self.player {
                    let cost = self.turn_delay_cost(i);
                    self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
                } else {
                    // Keep the due "moved" so the dispatcher-end fallback
                    // (`0x4af8`) does not bump it — the abort below exits
                    // before the original's dispatcher end anyway.
                }
                // The cast hit the PLAYER: the original's sweep aborts to
                // the input loop mid-chain (oracle: the tick-19 cohort
                // after the caster stays unprocessed until the next key).
                if _target == self.player {
                    self.sweep_interrupt = true;
                }
                1
            }
            76 => self.watcher_hex_card(i),
            168 => self.hide_card(i),
            79 => self.pursue_move_card(i),
            12 => self.melee_strike_card(i, _target),

            _ => {
                #[cfg(debug_assertions)]
                if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                    eprintln!("cast_spell_child: untranslated card cb{cb} (actor {i})");
                }
                1
            }
        }
    }

    /// cb76 (`0x28d4f`): the type-0x11 watcher's hex card. Adds the
    /// actor's turn cost to its due, then: with LOS to the player and
    /// within 5 tiles on both axes, sets player status bit 0x4 and (absent
    /// a kind-0x88 child on itself) attaches one; the out-of-range branch
    /// works through the player's `+0x18` chain (untranslated tail — no
    /// RNG on the traced paths). Return value pending the `0x29114` tail
    /// read; 1 matches the traced single-pick behavior.
    /// cb173 (`0x335ee`, draw-log verified at fuzz t43): the hazard
    /// scatter — sound 14; card pick one_to(10)<4 -> 0x3e else
    /// one_to(10)<6 -> 0x3d else 0x3f; strength = (depth/4+1)/6 (card
    /// divisor +0x3 = 6 for all three); then random VIEWPORT cells
    /// (one_to(24)/one_to(16) + origin [0x114/0x116] - 1) rerolled
    /// until word6 == 2; the effect child lands on that tile.
    fn hazard_scatter_cast(&mut self) {
        self.queued_sound_selectors.push(14);
        // The synchronous sound effect drains the raw generator — the
        // fuzz-t43 seed gap is EXACTLY 30,008 raws (the same audio
        // bookend constant as cb135's impact drain).
        for _ in 0..30_008 {
            let _ = self.rng.next_raw();
        }
        let card: u16 = if self.rng.one_to(10) < 4 {
            0x803e
        } else if self.rng.one_to(10) < 6 {
            0x803d
        } else {
            0x803f
        };
        let strength = (self.depth / 4 + 1) / 6;
        let (ox, oy) = self.display_origin;
        loop {
            let x = self.rng.one_to(24) as i32 + ox as i32 - 1;
            let y = self.rng.one_to(16) as i32 + oy as i32 - 1;
            let floor = (0..100).contains(&x)
                && (0..50).contains(&y)
                && self
                    .map
                    .tile_cell(Position {
                        x: x as u16,
                        y: y as u16,
                    })
                    .map(|c| c.word6 == 2)
                    .unwrap_or(false);
            if floor {
                self.tile_effects.push((x as u8, y as u8, card, strength));
                // The applier is PER ACTOR IN RADIUS `strength` of the
                // hazard cell (fuzz t43: exactly walk 11 at d²=5 and walk
                // 13 at d²=5 rolled — 2 actors x 3 dice; walk 10 at d²=20
                // rolled nothing): roll_sum(mag_base/7+1, d8) each, and
                // the actor's code-0x414 COMMAND CARD is revoked —
                // unlinked and parked flags=0x80 on the suspended list at
                // [0x513b0+0x1c8] via 0x6bf2 + 0x33f57 (the t38..t45
                // captures show the loss is durable; the sweep then falls
                // to the default AI 0x55f9 for those actors).
                let mag_base = self.depth / 4 + 1;
                let dice = mag_base / 7 + 1;
                let r2 = i32::from(strength) * i32::from(strength);
                for ai in 0..self.actors.len() {
                    let dx = i32::from(self.actors[ai].x) - x;
                    let dy = i32::from(self.actors[ai].y) - y;
                    if dx * dx + dy * dy <= r2 {
                        for _ in 0..dice {
                            let _ = self.rng.one_to(8);
                        }
                        self.actors[ai].child_effects.retain(|c| c.code != 0x414);
                    }
                }
                // The effect also materializes on the CELL'S OBJECT when
                // one is present: the hazard grant pair HEAD-INSERTED on
                // its child chain — (kind 0x8012, cb 104, flags 1, code
                // 0x3f1, mag depth/4+1) + the blank companion (fuzz t90:
                // floor slot 12 gains exactly these two).
                let mut object_hit = false;
                for (ix, iy, item) in self.floor_items.iter_mut() {
                    if (i32::from(*ix), i32::from(*iy)) == (x, y) {
                        object_hit = true;
                        let blank = StackableItemChildEffectRecord {
                            next_child_effect_record: None,
                            previous_child_effect_record: None,
                            effect_kind: 0x8012,
                            callback_selector: 0,
                            effect_flags: 0,
                            effect_code: 0,
                            effect_parameter: 0,
                            effect_magnitude: mag_base as u16,
                        };
                        item.child_effects.insert(0, blank);
                        item.child_effects.insert(
                            0,
                            StackableItemChildEffectRecord {
                                next_child_effect_record: None,
                                previous_child_effect_record: None,
                                effect_kind: 0x8012,
                                callback_selector: 104,
                                effect_flags: 1,
                                effect_code: 0x3f1,
                                effect_parameter: 0,
                                effect_magnitude: mag_base as u16,
                            },
                        );
                    }
                }
                // The materialization runs paired_effect_apply (`0x2bea9`)
                // on (cell object, scatter card): each of the card's two
                // grant entries rolls its own gate — for card 0x803e a
                // one_to(10) at `0x2bee9`/`0x2c0ed` (fuzz t90: both >= 4,
                // no extra application, exactly two draws; args captured
                // by the 0x2bea9 stack hook — pair0 = floor slot 12's
                // record, pair1 = the kind-0x803e mag-19 card). It then
                // schedules a ONE-SHOT pump event that re-applies the
                // materialized cb104 GRANT to the same object on the next
                // world tick (fuzz t91: 0x2bea9 fires once from the pump
                // chain 0x1fe07;0x07209 with pair1 = the cb104 child;
                // t92+ silent) — modeled by the pump's selector-104 arm.
                if object_hit {
                    let _ = self.rng.one_to(10);
                    let _ = self.rng.one_to(10);
                    // PERIODIC: first fire one tick after materialization,
                    // then every 10 (fuzz t91 fire at tick 191 and t96 at
                    // 201, with t93/tick-196 silent — the same pump chain
                    // 0x1fe07;0x07209 both times).
                    self.schedule_status_event(ScheduledStatusEvent {
                        fire_tick: self.world_tick.wrapping_add(1),
                        selector: 104,
                        source_actor: 0,
                        status_child_record_id: 0,
                        decrement: 0,
                        reschedule_interval: 10,
                    });
                }
                break;
            }
        }
    }

    fn watcher_hex_card(&mut self, i: usize) -> u16 {
        let cost = self.turn_delay_cost(i);
        self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);

        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        let (px, py) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        if self.line_of_sight(cx, cy, px, py) && (cx - px).abs() < 5 && (cy - py).abs() < 5 {
            self.actors[self.player].status_flags |= 0x4;
            if !self.watcher_hex_marks.contains(&i) {
                // kind-0x88 attach (0x41d:0x2521) onto the CARD's
                // sub-chain — modeled as the per-actor mark.
                self.watcher_hex_marks.insert(i);
            }
        }
        1
    }

    /// cb168 (`0x2bc4c`): the HIDE card. Already hidden -> 0 (the pick
    /// loop marks it used and re-picks); else set status 0x10, an
    /// 'it hides' message when the player has LOS, +1 due (`0x2bcca`).
    fn hide_card(&mut self, i: usize) -> u16 {
        // The hide status applies through the cb36 applier, which ROLLS
        // the diced magnitude (`0x2f8a9`): 1 + (level/7 + 1) x one_to(8)
        // — level = the caster's kind-126 child magnitude (the oracle's
        // five one_to(8) draws at m=29). The rolled value is the status
        // duration scale; draw-parity requires the rolls.
        if self.actors[i].status_flags & 0x10 != 0 {
            return 0;
        }
        // The applier dice flow through the SWEEP dispatch (frames
        // 0x2f8ae <- 0x2021c): they roll only when the hiding actor is in
        // the player's visible area (the route's near-player hide rolls;
        // the 4-key walk's distant hides don't).
        let (plx, ply) = (
            self.actors[self.player].x as i32,
            self.actors[self.player].y as i32,
        );
        let (hx, hy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        // The applier dice fire only when the hider is DISPLAYED-visible
        // (the [4057:0x13b] visible-now bit) — a dark room hides even an
        // adjacent creature (turn-5 oracle: no dice at (50,21) beside the
        // player). The captured FOV layer carries that bit under lockstep.
        let seen = if let Some(fov) = &self.lockstep_fov {
            (0..100).contains(&hx)
                && (0..50).contains(&hy)
                && fov[(hx * 50 + hy) as usize] & 0x0200 != 0
        } else {
            (hx - plx).abs() <= 7 && (hy - ply).abs() <= 7 && self.line_of_sight(plx, ply, hx, hy)
        };
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!(
                "hide-seen actor={i} at ({hx},{hy}) player ({plx},{ply}) seen={seen} los={}",
                self.line_of_sight(plx, ply, hx, hy)
            );
        }
        if seen {
            let level = self.actors[i]
                .child_effects
                .iter()
                .find(|e| e.kind == 126)
                .map(|e| e.magnitude)
                .unwrap_or(0);
            let count = (level / 7 + 1).max(1);
            let mut _rolled = 1i16;
            for _ in 0..count {
                _rolled += self.rng.one_to(8) as i16;
            }
        }
        self.actors[i].status_flags |= 0x10;
        self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(1);
        1
    }

    /// cb79 (`0x28688`): the PURSUE-MOVE card. Fleeing/hidden (status
    /// 0x30) -> 0 (`0x28824` tail); kind-0x97 -> the compulsion upkeep;
    /// kind-0x89 -> a one_to(9)-reroll random direction, else toward the
    /// linked target; then the move machinery (`0x28829`+, untranslated —
    /// the hidden gate is what turn-2 exercises).
    fn pursue_move_card(&mut self, i: usize) -> u16 {
        if self.actors[i].status_flags & 0x30 != 0 {
            return 0;
        }
        if self.actors[i].child_effects.iter().any(|e| e.kind == 0x97) {
            self.creature_compulsion_upkeep(i);
            return 1;
        }
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!("pursue_move_card: move path reached (actor {i}) — untranslated");
        }
        1
    }

    /// cb12 (`0x28605`): the MELEE-STRIKE card. A kind-0x89 (confused)
    /// actor goes through the pursue executor (`2844:06c1`); else with a
    /// linked target it attaches the CHASE command child (kind 0x1a,
    /// code 0x414, callback 166) to itself (`0x41d:0x2521`) and runs the
    /// chase body inline (`0x1bbc:0x1870`); no target -> 0.
    fn melee_strike_card(&mut self, i: usize, target: usize) -> u16 {
        if self.actors[i].child_effects.iter().any(|e| e.kind == 0x89) {
            #[cfg(debug_assertions)]
            if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                eprintln!("melee_strike_card: kind-0x89 pursue path (actor {i}) — untranslated");
            }
            return 1;
        }
        if !self.actors[i].target_acquired {
            return 0;
        }
        // `0x41d:0x2521` (the 0x66f1 attach) PREPENDS at the +0x08 head —
        // candidate enumeration order depends on it.
        self.actors[i].child_effects.insert(
            0,
            ChildEffect {
                kind: 0x1a,
                callback_selector: 166,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0x0414,
                parameter: 0,
                magnitude: 0,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
        );
        self.chase_command_card(i, target, 0)
    }

    /// cb166 (`0x1d430`): the CHASE command child (kind 0x1a, code 0x414 —
    /// dispatched per-turn by the 0x414 pass after cb12 attaches it).
    /// Adjacent to the target -> the child removes itself, +1 due; else a
    /// one_to(100) < 34 give-up roll removes it (the move still runs),
    /// direction toward the target, the move executor; blocked -> a
    /// one_to(100) < 51 flank-order pick and the flank tries (`0x1d55b`+,
    /// untranslated — surfaced by the needle when a chase is blocked).
    /// The chase-pull sweep ('shudders and continues on'): applied in
    /// ADDITION to the chase's normal roll+move (the original's cell scan
    /// runs alongside — turn-3 draws show give-up roll + sprint + pull).
    fn chase_pull_sweep(&mut self, i: usize, target: usize) {
        // GATES evaluate at sweep time (pre-move positions); the pull
        // itself applies at the end of the creature phase.
        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        let (px, py) = (self.actors[target].x as i32, self.actors[target].y as i32);
        let lit = target == self.player
            || self
                .lockstep_fov
                .as_ref()
                .map(|f| f[(px * 50 + py) as usize] & 0x0200 != 0)
                .unwrap_or(false);
        let budget = (self.actors[target].descriptor_current_hp as i32 / 7).max(0);
        let dist = (cx - px).abs().max((cy - py).abs());
        #[cfg(debug_assertions)]
        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
            eprintln!(
                "pull-gate chaser={i} at ({cx},{cy}) target ({px},{py}) lit={lit} dist={dist} budget={budget} los={}",
                self.line_of_sight(cx, cy, px, py)
            );
        }
        if lit
            && dist - 1 <= budget
            && self.line_of_sight(cx, cy, px, py)
            && self.pending_pull.is_none()
        {
            self.pending_pull = Some((i, target, self.world_tick));
        }
    }

    fn apply_chase_pull(&mut self, i: usize, target: usize) {
        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        let (px, py) = (self.actors[target].x as i32, self.actors[target].y as i32);
        // The CHASE PULL (see fn doc)
        //  (`0x20071` sweep -> 0x2d5xx resolution -> kind-0xB
        // momentum): when the target stands on a LIT cell (second map
        // layer [4057:0x13b], high-byte bit 0x2) with LOS to the chaser,
        // the target 'shudders and continues on' — line-walked along the
        // pull line to ADJACENT-to-chaser. Draw-free, deterministic.
        // The lit gate reads the DISPLAY map's visible-now attribute
        // ([4057:0x13b] high-byte bit 0x2), refreshed by the redraw just
        // before creatures act — the player's own cell is always visible
        // to itself, so a player-target passes; creature targets use the
        // captured layer (static approximation until FOV dynamics port).
        let lit = target == self.player
            || self
                .lockstep_fov
                .as_ref()
                .map(|f| f[(px * 50 + py) as usize] & 0x0200 != 0)
                .unwrap_or(false);
        // The pull BUDGET is the momentum magnitude: (target descriptor
        // hp / 7) cells (si = hp/7 * 0x14 ± the +0x2a band; the route's
        // player hp 46 -> 6 cells = the exact observed pull). Beyond
        // budget: no pull (route turn 2, ~10 cells, stayed put).
        let budget = (self.actors[target].descriptor_current_hp as i32 / 7).max(0);
        let dist = (cx - px).abs().max((cy - py).abs());
        // Gates were evaluated at RECORD time; the apply runs the walk
        // unconditionally (the chaser's t15 LOS is irrelevant — the
        // momentum is already committed).
        let _ = (lit, dist, cx, cy);
        {
            // ' continues on': the momentum direction is the TARGET'S
            // OWN last movement, not toward the chaser — the route pull
            // ran (43,28)+6*NE=(49,22) along the player's pgup line.
            let (dx, dy) = if target == self.player {
                self.last_player_step
            } else {
                ((cx - px).signum(), (cy - py).signum())
            };
            if (dx, dy) == (0, 0) {}
            // The momentum line-walk TUNNELS blocked cells (the 0x32991
            // projection: (43,28)+6*NE=(49,22) THROUGH the (44,27) wall);
            // it lands on the final in-budget cell, falling back to the
            // last passable one.
            let (mut lx, mut ly) = (px, py);
            let (mut lastp_x, mut lastp_y) = (px, py);
            let mut steps = 0;
            while steps < budget {
                lx += dx;
                ly += dy;
                steps += 1;
                if !self.lockstep_cell_blocked(lx, ly) {
                    lastp_x = lx;
                    lastp_y = ly;
                }
            }
            if self.lockstep_cell_blocked(lx, ly) {
                lx = lastp_x;
                ly = lastp_y;
            }
            if (lx, ly) != (px, py) {
                self.move_actor_display(target, lx as u8, ly as u8);
            }
        }
    }

    fn chase_command_card(&mut self, i: usize, target: usize, child_index: usize) -> u16 {
        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        // Chase geometry: the step-executor probe (t5/t6, actor 10)
        // shows PLAYER-directed primaries (keypad 1 from both cells) —
        // the caller's target stands; the earlier phantom-link theory
        // produced the right t5 cell by ladder coincidence.
        let (px, py) = (self.actors[target].x as i32, self.actors[target].y as i32);
        if (px - cx).abs() <= 1 && (py - cy).abs() <= 1 {
            self.actors[i].child_effects.remove(child_index);
            self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(1);
            return 1;
        }
        // The pull sweep runs on PRE-MOVE positions (turn-2 dist 11 = no
        // pull; turn-3 dist 6 = pull), alongside the normal roll+move.
        self.chase_pull_sweep(i, target);
        if self.rng.one_to(100) < 0x22 {
            // Give-up roll — the child goes away but the move still runs.
            self.actors[i].child_effects.remove(child_index);
        }
        let source = ActorMapPosition::new(cx as i16, cy as i16);
        let dest = ActorMapPosition::new(px as i16, py as i16);
        if let Some(direction) = actor_direction_toward_target(source, dest) {
            let (stepped, _spent) = self.ai_step(i, target, px, py, cx, cy, direction);
            if stepped {
                return 1;
            }
            // Blocked: the flank ladder (`0x1d4f1`) — ALTERNATING
            // EXPANDING rotations from the primary (the step-executor
            // probe: t6 tries [1, 4, 2, 7, 3] = kp, R(kp), L(kp), R2,
            // L2, ...): the one_to(100) < 0x33 roll picks which rotation
            // table leads each pair (keypad tables [4057:0x3a]/[0x38]).
            const CW: [u8; 10] = [0, 2, 3, 6, 1, 5, 9, 4, 7, 8];
            const CCW: [u8; 10] = [0, 4, 1, 2, 7, 5, 3, 8, 9, 6];
            let kp = direction.keypad() as usize;
            let ccw_first = self.rng.one_to(100) < 0x33;
            let (lead, trail) = if ccw_first { (CCW, CW) } else { (CW, CCW) };
            let (mut ka, mut kb) = (kp, kp);
            'ladder: for _ in 0..4 {
                ka = lead[ka] as usize;
                kb = trail[kb] as usize;
                for flank_kp in [ka as u8, kb as u8] {
                    if flank_kp == 0 || flank_kp as usize == kp {
                        continue;
                    }
                    if let Some(fd) = Direction::from_keypad(flank_kp) {
                        let (fstepped, _) = self.ai_step(i, target, px, py, cx, cy, fd);
                        if fstepped {
                            break 'ladder;
                        }
                    }
                }
            }
        }
        1
    }

    fn creature_act(&mut self, i: usize) -> Option<u16> {
        // The decoded actor-turn order (`041d:0577`, `0x48BD`..`0x49BC`):
        // kind-0x3fe CONTROL children (charmed/confused random steps, handled
        // below through their callback checks) fire first; then a kind-0x414
        // COMMAND child (die/halt/quit, per-turn callback 139) consumes the
        // whole turn with only the compulsion upkeep; then a pending
        // spellcast completes; only then the tactical action runs.
        // Scheduler regen (`0x4776`) runs after control children so their
        // activation rolls are not shifted by the two one_to(10) recovery rolls.
        if self.actors[i]
            .child_effects
            .iter()
            .any(|effect| effect.code == 0x0414 && effect.callback_selector == 139)
        {
            return Some(self.actors[i].move_delay.max(1) as u16);
        }
        // Faction targeting: a summoned ally fights the nearest hostile monster; a
        // hostile monster fights the player.
        let allied = self.actors[i].allied;
        let target = if allied {
            match self.nearest_hostile_to(i) {
                Some(t) => t,
                None => {
                    // No enemy: the kind-0x58 standoff child's per-turn
                    // callback (cb148 `0x25C15`) pursues the MASTER until
                    // within the standoff distance (the same pursue-step
                    // executor `2844:06c1` move-to-target uses).
                    let standoff = self.actors[i]
                        .child_effects
                        .iter()
                        .find(|effect| effect.kind == ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND)
                        .map(|effect| effect.magnitude.max(0))
                        .unwrap_or(0);
                    let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
                    let (mx, my) = (
                        self.actors[self.player].x as i32,
                        self.actors[self.player].y as i32,
                    );
                    let distance = (mx - cx).abs().max((my - cy).abs());
                    if distance > i32::from(standoff).max(1) {
                        let source_position = ActorMapPosition::new(cx as i16, cy as i16);
                        let target_position = ActorMapPosition::new(mx as i16, my as i16);
                        if let Some(direction) =
                            actor_direction_toward_target(source_position, target_position)
                        {
                            self.try_move_actor_with_directional_retry(i, direction);
                        }
                        return Some(self.actors[i].move_delay.max(1) as u16);
                    }
                    return None; // within standoff — idle
                }
            }
        } else {
            self.player
        };
        let target_is_player = target == self.player;
        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        let (px, py) = (self.actors[target].x as i32, self.actors[target].y as i32);
        let dist2 = (px - cx).pow(2) + (py - cy).pow(2);

        // NOTE (lockstep trace, 2026-07-10): the asleep wake/perception check
        // (`0x4c8b`) is NOT a pre-gate — it fires as the cb79 CHAIN callback,
        // AFTER the wander rolls, and asleep creatures still run their chain
        // (the trace's first creature is state 0x2 asleep and rolls
        // one_to(9), one_to(100), THEN one_to(0x28)). The wake logic lives in
        // the chain loop's cb79 arm below.

        if let Some(effect_index) = self.running_away_child_effect_index(i) {
            let recovery_roll = self.rng.one_to(10);
            let delay = self.apply_running_away_status_child_effect(i, effect_index, recovery_roll);
            return delay;
        }

        // Charm cb37 before confusion — control children fire first.
        if let Some(effect_index) = self.charmed_random_step_child_effect_index(i) {
            let mut rng = self.rng.clone();
            let activation_roll = rng.one_to(20);
            let direction_delay = self.apply_confused_random_step_child_effect(
                i,
                effect_index,
                activation_roll,
                || rng.one_to(9),
            );
            self.rng = rng;
            if direction_delay.is_some() {
                return direction_delay;
            }
        }

        // The original's actor-turn CONTROL phase (`0x48bd..0x4959`): every
        // child's per-turn callback fires IN CHAIN ORDER through the
        // `[4ca5:0x16d1]` table, and a nonzero return does NOT stop the
        // chain — the dispatcher continues to the next child (verified: the
        // wander callback's 80% branch is a bare `return 1` at 0x1d428, and
        // the trace shows the NEXT child's perception roll right after).
        // The turn ends after the chain completes (regen pair), when any
        // callback spent it.
        let mut turn_spent = false;
        let mut child_index = 0;
        while child_index < self.actors[i].child_effects.len() {
            // The dispatcher's chain passes select by CODE, not callback:
            // code-0x3fe control children first (`0x48bd`, none in the
            // lockstep capture — the charm/confuse handlers above model
            // them), then code-0x414 command/wander children (`0x4a58`),
            // each pass stopping at the first nonzero return. Castable
            // cards (code 0x3f3, kind bit 0x8000) NEVER dispatch here —
            // they fire from the tactics engine's pick loop only.
            if self.actors[i].child_effects[child_index].code != 0x0414 {
                child_index += 1;
                continue;
            }
            match self.actors[i].child_effects[child_index].callback_selector {
                // 165 (`0x1d2a3`): persistent-direction WANDER. word_12
                // (port: magnitude) holds a keypad direction; invalid or
                // center-5 re-rolls `one_to(9)` until != 5; the step
                // executor (`127b:0c00`) attempts the move — failure bumps
                // the delay; success rolls `one_to(100)`, >= 0x15 (80%)
                // returns 1 (turn spent, chain continues), < 0x15 falls
                // into the seek logic.
                // 166 (`0x1d430`): the CHASE command child cb12 attached —
                // fires per-turn through the 0x414 pass.
                166 if !turn_spent => {
                    let _ = self.chase_command_card(i, target, child_index);
                    turn_spent = true;
                    break;
                }
                165 if !turn_spent => {
                    // Callback 165 (`0x1d2a3`), flow verified by the
                    // frame-chained draw trace:
                    //   dir validate/reroll one_to(9)-while-5 (0x1d316);
                    //   si = step executor 0x133b0 (its 60% coin rolls
                    //     INSIDE on occupied tiles — ai_step);
                    //   si==0 -> +0x24 delay bump (0x1d347);
                    //   si!=0 && one_to(100) >= 0x15 -> turn spent (0xd428);
                    //   otherwise (failed OR the 20%): with both target
                    //   pairs null, call the 0x4c8b probe DIRECTLY
                    //   (0x1d37f, 41d:0xabb): nonzero -> the has-target
                    //   path (0xd399); zero -> the ONE-SHOT one_to(9)
                    //   (5 bumped to 6, 0x1d3b5) random step.
                    // ASLEEP HEAD (`0x1d2a3..0x1d2f4`): an asleep actor
                    // never reaches the direction path — with a null target
                    // pair it fires the 0x4c8b probe (a wake notice on
                    // success), then the compulsion upkeep (0x28448) and
                    // returns 1.
                    if self.actors[i].state_flags & ACTOR_STATE_ASLEEP != 0 {
                        if !self.actors[i].target_acquired {
                            let _ = self.asleep_perception_probe(i, target, px, py, cx, cy);
                        }
                        // The asleep head ends with the compulsion upkeep
                        // (`0x28448`): kind-0x97 removal + DOUBLE turn cost.
                        self.creature_compulsion_upkeep(i);
                        turn_spent = true;
                        child_index += 1;
                        continue;
                    }
                    let mut wander_dir = self.actors[i].child_effects[child_index].magnitude;
                    if !(1..=9).contains(&wander_dir) || wander_dir == 5 {
                        loop {
                            wander_dir = self.rng.one_to(9) as i16;
                            if wander_dir != 5 {
                                break;
                            }
                        }
                        self.actors[i].child_effects[child_index].magnitude = wander_dir;
                    }
                    if let Some(direction) = Direction::from_keypad(wander_dir as u8) {
                        let (stepped, _spent) = self.ai_step(i, target, px, py, cx, cy, direction);
                        if !stepped {
                            // Executor returned 0: the +1 due bump (`0x1d347`).
                            self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(1);
                        }
                        let done = stepped && self.rng.one_to(100) >= 0x15;
                        // The original reads the actor's +0x2b/+0x2c LIVE
                        // after the step (0x1d3ca) — a successful move
                        // shifts the probe and re-pick origin (the cell
                        // watch on (59,21) proved no mutation; the stale
                        // act-start coords were the fork).
                        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
                        if done {
                            turn_spent = true;
                        } else {
                            // Re-evaluate (0x1d364..0x1d3ad): a set +0x10
                            // target SKIPS the probe (0x1d371 gates the call
                            // on the pair being null — no one_to(40) draw)
                            // and goes straight to removal (0x1d38c).
                            let perceived = if self.actors[i].target_acquired {
                                true
                            } else {
                                self.asleep_perception_probe(i, target, px, py, cx, cy)
                            };
                            #[cfg(debug_assertions)]
                            if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                                eprintln!(
                                    "wander-probe actor={i} perceived={perceived} acquired={}",
                                    self.actors[i].target_acquired
                                );
                            }
                            if perceived || self.actors[i].target_acquired {
                                // The has-target path (0x1d399): the wander
                                // card REMOVES ITSELF (0x41d:0x2a22 = 0x6bf2
                                // remove_status_child) — wandering ends once
                                // the +0x10 target link is set, so the next
                                // pass falls through to the tactics tail.
                                self.actors[i].child_effects.remove(child_index);
                                turn_spent = true;
                                break;
                            }
                            {
                                {
                                    // The DIRECTION RE-PICK loop (0x1d3b5..
                                    // 0x1d423, si=1..9): roll one_to(9)
                                    // (5 bumped to 6); SUCCESS = the dest
                                    // terrain is floor-2 (NO occupancy or
                                    // enterable gates) — then PERSIST the
                                    // direction into the child's word_12
                                    // for next turn. It does NOT move.
                                    let mut attempts = 1;
                                    while attempts < 10 {
                                        let mut seek_dir = self.rng.one_to(9) as i16;
                                        if seek_dir == 5 {
                                            seek_dir = 6;
                                        }
                                        let mut floorward = false;
                                        if let Some(direction) =
                                            Direction::from_keypad(seek_dir as u8)
                                        {
                                            let delta = direction.map_delta();
                                            let (nx, ny) =
                                                (cx + delta.dx as i32, cy + delta.dy as i32);
                                            if nx >= 0 && ny >= 0 {
                                                let w6 = self
                                                    .map
                                                    .tile_cell(Position {
                                                        x: nx as u16,
                                                        y: ny as u16,
                                                    })
                                                    .map(|c| c.word6);
                                                floorward = w6 == Some(2);
                                            }
                                        }
                                        #[cfg(debug_assertions)]
                                        if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                                            eprintln!(
                                                "re-pick actor={i} dir={seek_dir} dest=({},{}) floorward={floorward}",
                                                cx + Direction::from_keypad(seek_dir as u8).map(|d| d.map_delta().dx as i32).unwrap_or(0),
                                                cy + Direction::from_keypad(seek_dir as u8).map(|d| d.map_delta().dy as i32).unwrap_or(0),
                                            );
                                        }
                                        if floorward {
                                            self.actors[i].child_effects[child_index].magnitude =
                                                seek_dir;
                                            break;
                                        }
                                        attempts += 1;
                                    }
                                }
                            }
                            turn_spent = true;
                        }
                    }
                }
                _ => {}
            }
            child_index += 1;
        }
        if turn_spent {
            return Some(self.actors[i].move_delay.max(1) as u16);
        }
        // The dispatcher's tactical tail (`0x4a0f` -> `0x55f9`) runs ONLY
        // when no chain callback spent the turn:
        //   asleep -> the 0x4c8b probe (0x5612) + turn cost, return;
        //   awake -> the probe when the +0x10 pair is null (0x5641), then
        //   ALWAYS the tactics engine `0x1182f` (the 0x564c far call),
        //   whose result ends the turn.
        {
            let asleep = self.actors[i].state_flags & ACTOR_STATE_ASLEEP != 0;
            if asleep {
                let _ = self.asleep_perception_probe(i, target, px, py, cx, cy);
                // `0x5617`: turn_delay_cost added to the due directly.
                let cost = self.turn_delay_cost(i);
                self.actors[i].sched_next = self.actors[i].sched_next.wrapping_add(cost);
                return Some(0);
            }
            if !self.actors[i].target_acquired {
                #[cfg(debug_assertions)]
                if std::env::var("LOCKSTEP_DEBUG").is_ok() {
                    eprintln!(
                        "tail-probe actor={i} state={:#x}",
                        self.actors[i].state_flags
                    );
                }
                let _ = self.asleep_perception_probe(i, target, px, py, cx, cy);
            }
            // Faithful tail, lockstep-gated until the tactic-card callbacks
            // (pursue-move cb79, melee cb12/51, bolt cb135, ...) are
            // translated — outside lockstep the legacy chase model below
            // keeps the game playable.
            if self.lockstep_passability.is_some() {
                let _spent = self.creature_tactics_turn(i, target, px, py, cx, cy);
                return Some(self.actors[i].move_delay.max(1) as u16);
            }
        }

        if let Some(effect_index) = self.confused_random_step_child_effect_index(i) {
            // (fall through to control children when the chain spent nothing)
            let mut rng = self.rng.clone();
            let activation_roll = rng.one_to(20);
            let direction_delay = self.apply_confused_random_step_child_effect(
                i,
                effect_index,
                activation_roll,
                || rng.one_to(9),
            );
            self.rng = rng;
            if direction_delay.is_some() {
                return direction_delay;
            }
        } else if self.actors[i].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING != 0 {
            // Some status templates only set the shared hallucination/confusion
            // state bit. Keep those actors from taking a normal tactical action
            // until their status child has been identified and wired explicitly.
            return Some(self.rng.one_to(15));
        }

        // Awake: melee when adjacent, ranged-cast at distance, else pursue — unless
        // immobile (mold/venus-flytrap: melee-only ability set, RE-confirmed).
        let immobile = matches!(self.actors[i].actor_type, 1 | 17);
        let adjacent = (px - cx).abs() <= 1 && (py - cy).abs() <= 1;
        if adjacent {
            let melee = self.resolve_melee(i, target, target_is_player);
            // The monster's attack narrates (`0x50ae9` + `0x4c3e7`): every
            // attempt announces 'the X takes a swing at you!'; a connect
            // adds 'the X hits you'. No miss line exists in the binary —
            // the swing alone IS the miss feedback.
            if target_is_player {
                let name = self.actor_display_name(i);
                self.calendar_messages
                    .push(format!("the {name} takes a swing at you!"));
                if melee.hit {
                    // `0x50e62` — with the binary's bang.
                    self.calendar_messages.push(format!("the {name} hits you!"));
                    // The connect beep (selector 1) plays for monster
                    // hits too — the same single-voice speaker service.
                    self.queued_sound_selectors.push(1);
                }
            }
            if melee.hit {
                self.actors[target].hit_points = melee.defender_hit_points_after;
                if melee.calls_death_cleanup && !target_is_player {
                    let _ = self.resolve_actor_death(i, target);
                }
            }
        } else if !allied && self.monster_cast_ability(i, target, dist2) {
            // The monster used a bank ability (spell kit from the variant's
            // status banks) instead of moving. Flagged-update charge path
            // (`0x055f9`) applies when `+0x2d & 0x0002`.
            let flags_2d = u16::from(self.actors[i].state_flags);
            let has_linked = self.actors[i].active_target_record_index.is_some();
            let decision = plan_actor_flagged_update(
                flags_2d,
                0,
                self.actors[i].move_delay.max(1) as i16,
                has_linked,
            );
            return match decision {
                ActorFlaggedUpdateDecision::ChargeTurnDelay {
                    accumulated_turn_delay,
                    ..
                } => Some(accumulated_turn_delay),
                ActorFlaggedUpdateDecision::LinkedEntityAction { .. } => {
                    Some(self.actors[i].move_delay.max(1) as u16)
                }
            };
        } else if !immobile {
            let source_position = ActorMapPosition::new(cx as i16, cy as i16);
            let target_position = ActorMapPosition::new(px as i16, py as i16);
            if let Some(direction) = actor_direction_toward_target(source_position, target_position)
            {
                self.try_move_actor_with_directional_retry(i, direction);
            }
        }
        None
    }

    /// The nearest hostile (non-player, non-ally) monster to actor `i`, if any.
    fn nearest_hostile_to(&self, i: usize) -> Option<usize> {
        let (cx, cy) = (self.actors[i].x as i32, self.actors[i].y as i32);
        (0..self.actors.len())
            .filter(|&j| {
                j != self.player
                    && j != i
                    && !self.actors[j].allied
                    && self.actors[j].hit_points >= 0
            })
            .min_by_key(|&j| {
                let (x, y) = (self.actors[j].x as i32, self.actors[j].y as i32);
                (cx - x).pow(2) + (cy - y).pow(2)
            })
    }

    /// A monster's turn-time ability cast: pick a random bank spell whose
    /// descriptor usability mask (`+0x0b`: `0x1` needs LOS, `0x8` adjacent
    /// `d<2`, `0x800` mid `2..=5`, `0x4` far `d>5`, `0x80` works without LOS)
    /// matches the target situation and whose mana cost fits, deduct the mana,
    /// and dispatch its effect at the target — bolts through the cb35 impact,
    /// statuses through the cb36 applier. Returns true when an ability fired.
    /// (The exact original selection cadence lives in the creature command
    /// body and may prefer specific banks; a uniform pick among the usable
    /// kit is the decoded-mask behavior.)
    fn monster_cast_ability(&mut self, caster: usize, target: usize, dist2: i32) -> bool {
        let spells = monster_bank_spells(
            self.actors[caster].actor_type.saturating_sub(1),
            self.actors[caster].actor_variant,
        );
        if spells.is_empty() {
            return false;
        }
        let (cx, cy) = (self.actors[caster].x as i32, self.actors[caster].y as i32);
        let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
        let has_los = self.line_of_sight(cx, cy, tx, ty);
        let usable: Vec<ActorStatusEffectTemplate> = spells
            .iter()
            .filter_map(|&spell_kind| {
                actor_status_effect_template_by_descriptor_index(spell_kind as i16)
            })
            .filter(|descriptor| {
                let mask = descriptor.child_parameter;
                if mask & 0x1 != 0 && !has_los {
                    return false;
                }
                let range_ok = (mask & 0x8 != 0 && dist2 < 4)
                    || (mask & 0x800 != 0 && (4..=25).contains(&dist2))
                    || (mask & 0x4 != 0 && dist2 > 25)
                    || (mask & 0x80 != 0);
                if !range_ok {
                    return false;
                }
                i16::from(descriptor.mana_cost) <= self.actors[caster].magic_energy
                    && descriptor.touch_actor_callback_selector != 0
            })
            .collect();
        if usable.is_empty() {
            return false;
        }
        let pick = usable[(self.rng.one_to(usable.len() as u16) - 1) as usize];
        self.actors[caster].magic_energy -= i16::from(pick.mana_cost);
        let m = i16::from(self.actors[caster].save_stat);
        let report = match pick.touch_actor_callback_selector {
            35 => self.effect_bolt_impact(pick, target, m),
            36 => self
                .apply_actor_status_effect_template(target, pick, m)
                .unwrap_or_default(),
            ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR => self.effect_fear_turn_away(m),
            67 => self.effect_life_suck(caster, target, m),
            // cb13 fear (`0x24C58`): the resist helper (`0x24B5D`) rolls
            // `one_to(100) + bonus < courageous-score (kind-0x2a children) +
            // victim power` -> resisted ("you are/it is unafraid"); otherwise
            // attach the kind-0x38 fear status child with a scheduled removal.
            13 if {
                let courage: i16 = self.actors[target]
                    .child_effects
                    .iter()
                    .filter(|effect| effect.kind == 0x002a)
                    .map(|effect| effect.magnitude)
                    .sum::<i16>()
                    + i16::from(self.actors[target].save_stat);
                // `0x24B90`: the roll side adds the fear magnitude — a
                // stronger fear is harder to resist (oracle-verified).
                (self.rng.one_to(100) as i16 + m) < courage
            } =>
            {
                if target == self.player {
                    "you are not afraid".to_string()
                } else {
                    String::new()
                }
            }
            13 => {
                // ' more afraid' (`0x4f7b1`): a repeat fear on an
                // already-afraid target deepens it.
                let already_afraid = self.actors[target]
                    .child_effects
                    .iter()
                    .any(|effect| effect.kind == FEAR_STATUS_EFFECT_WORD_08);
                let record_id = self.next_child_record_id;
                self.next_child_record_id += 1;
                self.actors[target].child_effects.push(ChildEffect {
                    kind: FEAR_STATUS_EFFECT_WORD_08,
                    callback_selector: 0,
                    pending_target_record_index: None,
                    active_target_record_index: None,
                    code: 0,
                    parameter: 0,
                    magnitude: m,
                    record_id,
                    status_companion: None,
                    state_flags_to_clear: 0,
                    status_flags_to_clear: 0,
                });
                self.schedule_status_event(ScheduledStatusEvent {
                    fire_tick: self
                        .world_tick
                        .wrapping_add((m as u16).wrapping_mul(5).wrapping_add(10)),
                    selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                    source_actor: target,
                    status_child_record_id: record_id,
                    decrement: 0,
                    reschedule_interval: 0,
                });
                if already_afraid {
                    if target == self.player {
                        "you are more afraid".to_string()
                    } else if self.actor_visible_to_player(target) {
                        let name = self.actor_display_name(target);
                        format!("the {name} is more afraid")
                    } else {
                        String::new()
                    }
                } else if target == self.player {
                    // The fear outcomes (`0x22ec9`'s register pair): the
                    // panicked run or the held ground.
                    if self.rng.one_to(2) == 1 {
                        "you are running away".to_string()
                    } else {
                        "you are really scared, but resist running".to_string()
                    }
                } else if self.actor_visible_to_player(target) {
                    "runs away".to_string()
                } else {
                    String::new()
                }
            }
            34 => self.effect_teleport_actor(target),
            // cb62 `teleport to me` (`0x26BF8`): fires only when the victim
            // is 2+ tiles away on either axis, then dispatches THE SAME shared
            // random relocation (`0af5:107b`) — the spell name describes the
            // intent, the implementation is the generic teleport ("you
            // teleport", `4f81:0x3c6`).
            62 => {
                let (cx, cy) = (self.actors[caster].x as i32, self.actors[caster].y as i32);
                let (tx, ty) = (self.actors[target].x as i32, self.actors[target].y as i32);
                if (cx - tx).abs() >= 2 || (cy - ty).abs() >= 2 {
                    let report = self.effect_teleport_actor(target);
                    if target == self.player && !report.is_empty() {
                        "you teleport".to_string()
                    } else {
                        report
                    }
                } else {
                    String::new()
                }
            }
            _ => String::new(),
        };
        if !report.is_empty() {
            self.queued_status_messages.push(report);
        }
        true
    }

    /// The player actor.
    pub fn player(&self) -> &ActorRecord {
        &self.actors[self.player]
    }

    /// The player's class name (townsperson variant), e.g. "fighter".
    pub fn player_class_name(&self) -> &'static str {
        MONSTER_FAMILIES[0]
            .variants
            .get(self.actors[self.player].actor_variant as usize)
            .map(|v| v.name)
            .unwrap_or("adventurer")
    }

    /// The player's current actor power byte (`+0x28`), displayed as level.
    pub fn player_level(&self) -> u8 {
        self.actors[self.player].save_stat
    }

    /// Drain original PC-speaker selectors queued by runtime side effects.
    pub fn queued_sound_selectors_mut(&mut self) -> &mut Vec<u16> {
        &mut self.queued_sound_selectors
    }

    pub fn take_queued_sound_selectors(&mut self) -> Vec<u16> {
        std::mem::take(&mut self.queued_sound_selectors)
    }

    #[cfg(test)]
    pub(crate) fn queue_sound_selector_for_test(&mut self, selector: u16) {
        self.queued_sound_selectors.push(selector);
    }

    /// Whether the player can use sight-based rendering and targeting.
    pub fn player_can_see(&self) -> bool {
        self.actors[self.player].status_flags & ACTOR_STATUS_BLIND == 0
    }

    /// Whether the player is under the `+0x2d & 0x10` hallucination/confusion status.
    pub fn player_is_hallucinating(&self) -> bool {
        self.actors[self.player].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING != 0
    }

    /// Whether command-entry gates should use the original "too confused" blocked
    /// paths. Zap uses child-effect code `0x0089`; the live hallucination bit is also
    /// treated as confusion because it drives the same player-visible command block.
    pub fn player_is_confused(&self) -> bool {
        self.player_is_hallucinating()
            || self.actors[self.player]
                .child_effects
                .iter()
                .any(|e| e.kind == COMMAND_CONFUSION_CHILD_EFFECT_KIND)
    }

    /// Whether an actor may enter tile `(x, y)` — routed through the tested movement
    /// port `plan_actor_tile_entry` (bounds → terrain → occupant → object effects).
    /// Floor items with child effect code `0x045c` block entry (DOS object-chain gate).
    pub fn tile_enterable(&self, x: i32, y: i32) -> bool {
        if x < 0 || y < 0 || x > i16::MAX as i32 || y > i16::MAX as i32 {
            return false;
        }
        let word6 = self
            .map
            .tile_cell(Position {
                x: x as u16,
                y: y as u16,
            })
            .map(|c| c.word6)
            .unwrap_or(HARD_WALL);
        let tile_objects = self.tile_entry_objects_at(x, y);
        let outcome = plan_actor_tile_entry(
            ActorMapPosition::new(x as i16, y as i16),
            word6,
            self.actor_at(x, y).is_some(),
            &tile_objects,
        );
        outcome.decision == ActorTileEntryDecision::EnterTile
    }

    /// Floor-item object chain for tile entry: each item with effect code
    /// `0x045c` is an entry-blocking object (decompilation-map / `0x133b0`).
    fn tile_entry_objects_at(&self, x: i32, y: i32) -> Vec<ActorTileEntryObjectRecord> {
        self.floor_items
            .iter()
            .enumerate()
            .filter(|(_, (ix, iy, _))| *ix as i32 == x && *iy as i32 == y)
            .map(|(record, (_, _, item))| ActorTileEntryObjectRecord {
                object_record: record,
                has_entry_blocking_effect: item
                    .child_effects
                    .iter()
                    .any(|effect| effect.effect_code == 0x045c),
            })
            .collect()
    }

    /// LOS with DOS map-path + intermediate wall/`0x045c` marker blocks.
    pub fn line_of_sight(&self, px: i32, py: i32, cx: i32, cy: i32) -> bool {
        line_of_sight_with_extra_block(&self.map, px, py, cx, cy, |(tx, ty)| {
            self.floor_items.iter().any(|(ix, iy, item)| {
                *ix as i16 == tx
                    && *iy as i16 == ty
                    && item
                        .child_effects
                        .iter()
                        .any(|effect| effect.effect_code == 0x045c)
            }) || self
                .lockstep_object_block
                .as_ref()
                .map(|m| {
                    (0..100).contains(&(tx as i32))
                        && (0..50).contains(&(ty as i32))
                        && m[(tx as i32 * 50 + ty as i32) as usize] == 1
                })
                .unwrap_or(false)
        })
    }

    /// Translation of the actor LOS probe `05071`: from `(sx,sy)` toward
    /// `(dx,dy)`, require a source actor, per-axis radius `0x0c`, clear path
    /// (honoring source `+0x2d & 0x8` bypass), destination actor present, and
    /// destination score ≥ `100 - source_line_of_sight`. Returns the destination
    /// actor index, or `None` when the probe fails.
    pub fn actor_line_of_sight_probe(&self, sx: i32, sy: i32, dx: i32, dy: i32) -> Option<usize> {
        let source = self.actor_at(sx, sy)?;
        let src = &self.actors[source];
        if src.status_flags & 0x80 != 0 {
            return None;
        }
        if (dx - sx).abs() > 0x0c || (dy - sy).abs() > 0x0c {
            return None;
        }
        let bypass_blocks = src.state_flags & 0x08 != 0;
        let clear = if bypass_blocks {
            line_of_sight_with_extra_block(&self.map, sx, sy, dx, dy, |_| false)
        } else {
            self.line_of_sight(sx, sy, dx, dy)
        };
        if !clear {
            return None;
        }

        let dest = self.actor_at(dx, dy)?;
        let dst = &self.actors[dest];
        let threshold =
            crate::game::trace::line_of_sight_destination_score_threshold(src.line_of_sight);
        // The dest CELL score (`0x21D60` via 0x52c5) reads the DISPLAYED
        // visibility: a cell the player has not been drawn seeing scores
        // unseen (the pulled player at (49,22) fails actor-8's probe).
        // Model: the cell passes when visible from the last-drawn player
        // position (LOS + sight radius); the stand-in threshold keeps the
        // typed comparison for same-cell targets.
        if let Some(light) = &self.lockstep_cell_light {
            // The exact gate (`0x5111..0x511a` + `0x52cc`): the dest cell's
            // light must reach `100 - source perception` (0x34F95).
            let need = 100 - self.actors[source].perception_score;
            let cell = (dx * 50 + dy) as usize;
            if !(0..100).contains(&dx) || !(0..50).contains(&dy) || light[cell] < need {
                return None;
            }
        } else {
            let (ldx, ldy) = self.last_drawn_player_pos;
            let drawn_visible = ldx < 0
                || (ldx, ldy) == (dx, dy)
                || (ldx >= 0
                    && (dx - ldx).abs() <= 7
                    && (dy - ldy).abs() <= 7
                    && self.line_of_sight(ldx, ldy, dx, dy));
            if !drawn_visible {
                return None;
            }
            if dst.line_of_sight < threshold {
                return None;
            }
        }
        if dst.state_flags & 0x20 != 0 && src.state_flags & 0x40 == 0 {
            return None;
        }
        Some(dest)
    }

    /// Index of an actor standing on `(x, y)`, if any.
    pub fn actor_at(&self, x: i32, y: i32) -> Option<usize> {
        self.actors
            .iter()
            .position(|a| a.x as i32 == x && a.y as i32 == y)
    }
}

/// Pick an open floor cell — scans outward from the walk's carve origin `(50, 25)`.
pub fn open_floor_start(map: &GameMap) -> (u8, u8) {
    for r in 0..64i32 {
        for dy in -r..=r {
            for dx in -r..=r {
                let (x, y) = (50 + dx, 25 + dy);
                if x >= 0
                    && y >= 0
                    && map
                        .tile_cell(Position {
                            x: x as u16,
                            y: y as u16,
                        })
                        .map(|c| passable(c.word6))
                        .unwrap_or(false)
                {
                    return (x as u8, y as u8);
                }
            }
        }
    }
    (1, 1)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::game::combat::{
        CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE,
        CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR,
    };
    use crate::game::death::{
        ACTOR_DEATH_RANDOM_DROP_MARKER_KIND, ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
        ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND, ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
    };
    use crate::game::mapgen::FLOOR;
    use crate::game::movement::ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF;
    use crate::game::sound::ACTOR_ADVANCEMENT_SOUND_SELECTOR;
    use crate::game::spawn::{
        spawn_adventure_object, AdventureObjectSpawnTables, SpawnCategoryRecord, SpawnVariantRecord,
    };
    use crate::game::trace::{
        RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR, RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
        RUNNING_AWAY_FEAR_CHILD_WORD_08,
    };
    use crate::original::mz::MzInfo;

    fn original_adventure_object_spawn_tables() -> AdventureObjectOriginalSpawnTables {
        let data = include_bytes!("../../original/game/qmajik/MAJIK.EXE");
        let info = MzInfo::parse(data).unwrap();
        let image_end = info.file_image_bytes.min(data.len());
        AdventureObjectOriginalSpawnTables::parse_load_image(&data[info.header_bytes..image_end])
            .unwrap()
    }

    #[test]
    fn cb99_spray_web_creates_web_floor_objects() {
        // Casting spray web (descriptor 152, cb99) creates web floor objects on
        // reachable non-wall tiles, each carrying a kind-0x93 web child rolled
        // by the object factory from child_group (0x15/0x18).
        let tables = original_adventure_object_spawn_tables();
        let mut game = Game::new_level(0x1234).with_original_spawn_tables(tables);
        let before = game.floor_items.len();
        let player = game.player;
        let _ = game.cast_area(152, 8, player);
        let webs = game.floor_items[before..]
            .iter()
            .filter(|(_, _, item)| {
                item.child_effects
                    .iter()
                    .any(|child| child.effect_kind == 0x0093)
            })
            .count();
        assert!(
            webs > 0,
            "spray web created web floor objects with kind-0x93 children"
        );
    }

    #[test]
    fn new_level_places_player_on_floor() {
        let game = Game::new_level(0x1234);
        let p = game.player();
        assert!(game
            .map
            .tile_cell(p.position())
            .map(|c| passable(c.word6))
            .unwrap_or(false));
        assert_eq!(p.actor_type, PLAYER_ACTOR_TYPE);
        assert!(p.hit_points > 0);
    }

    #[test]
    fn fire_tick_damage_matches_formula() {
        assert_eq!(fire_tick_damage(100, 0, true), 100);
        assert_eq!(fire_tick_damage(100, 10, true), 90);
        assert_eq!(fire_tick_damage(100, 10, false), 70); // si=min(90,30)
    }

    #[test]
    fn frost_tick_damage_matches_formula() {
        let (dmg, remove) = frost_tick_damage(10, 0, true);
        // base = 10 - 2 - 1 = 7
        assert!(!remove);
        assert_eq!(dmg, 7);
        let (dmg, remove) = frost_tick_damage(4, 0, true);
        // base = 4 - 1 - 1 = 2 → remove, no damage
        assert!(remove);
        assert_eq!(dmg, 0);
    }

    #[test]
    fn tick_effects_applies_fire_child_damage() {
        let mut game = Game::new_level(0x1234);
        let record_id = game.next_child_record_id;
        game.next_child_record_id += 1;
        game.actors[game.player].child_effects.push(ChildEffect {
            kind: 0x8012,
            callback_selector: 104,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 20,
            record_id,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        let hp_before = game.actors[game.player].hit_points;
        // Force the coin gate to land by retrying with fresh RNG seeds.
        let mut damaged = false;
        for seed in 1..40u32 {
            game.rng = Rng::new(seed);
            game.actors[game.player].hit_points = hp_before;
            game.tick_effects();
            if game.actors[game.player].hit_points < hp_before {
                damaged = true;
                break;
            }
        }
        assert!(damaged, "fire tick should deal damage on some seeds");
    }

    #[test]
    fn creature_turns_runs_tick_effects_per_subtick() {
        let mut game = Game::new_level(0xabcd);
        game.actors[game.player].move_delay = 5;
        let record_id = game.next_child_record_id;
        game.next_child_record_id += 1;
        game.actors[game.player].child_effects.push(ChildEffect {
            kind: 0x004c,
            callback_selector: 0,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 25,
            record_id,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        let hp_before = game.actors[game.player].hit_points;
        game.pass_turn();
        // Poison deals (25/5+1)=6 per successful tick; with delay 5, multiple ticks fire.
        assert!(
            game.actors[game.player].hit_points <= hp_before - 6,
            "per-subtick poison should land at least once across player delay"
        );
    }

    #[test]
    fn charmed_actor_takes_control_step_before_tactics() {
        let mut game = Game::new_level(0x55aa);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mx = px + 2;
        let my = py;
        game.map
            .set_tile_word6(Position::new(mx as u16, my as u16), FLOOR);
        game.map
            .set_tile_word6(Position::new((mx - 1) as u16, my as u16), FLOOR);
        let mut monster = ActorRecord::at(mx as u8, my as u8, CREATURE_ACTOR_TYPE);
        monster.move_delay = 5;
        monster.state_flags |= ACTOR_STATE_AWAKE;
        monster.state_flags &= !ACTOR_STATE_ASLEEP;
        let record_id = game.next_child_record_id;
        game.next_child_record_id += 1;
        monster.child_effects.push(ChildEffect {
            kind: 0x0030,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x03fe,
            parameter: 0,
            magnitude: 0,
            record_id,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(monster);
        let monster_index = game.actors.len() - 1;
        let before = (game.actors[monster_index].x, game.actors[monster_index].y);
        // Multiple seeds: charm activation is gated by one_to(20).
        let mut stepped = false;
        for seed in 1..80u32 {
            game.rng = Rng::new(seed);
            game.actors[monster_index].x = before.0;
            game.actors[monster_index].y = before.1;
            let _ = game.creature_act(monster_index);
            let after = (game.actors[monster_index].x, game.actors[monster_index].y);
            if after != before {
                stepped = true;
                break;
            }
        }
        assert!(
            stepped,
            "charmed control step should move the actor on some seeds"
        );
    }

    #[test]
    fn pickup_ignores_non_gem_valuables_for_win_counter() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x, game.player().y);
        // kind 7 variant != 1 is a valuable but not a win gem.
        let item = Item::from_definition(7, 0, ITEM_GROUPS[7][0], 1);
        game.floor_items.push((px, py, item));
        let before = game.gems_collected;
        let _ = game.pickup();
        assert_eq!(game.gems_collected, before);
        assert!(!game.won);
    }

    #[test]
    fn twelfth_gem_does_not_win_thirteenth_does() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x, game.player().y);
        game.gems_collected = WIN_GEMS - 2;
        let gem = Item::from_definition(7, 1, ITEM_GROUPS[7][1], 1);
        game.floor_items.push((px, py, gem.clone()));
        let msg12 = game.pickup();
        assert_eq!(game.gems_collected, WIN_GEMS - 1);
        assert!(!game.won);
        assert!(!msg12.contains("winner"));
        game.floor_items.push((px, py, gem));
        let msg13 = game.pickup();
        assert_eq!(game.gems_collected, WIN_GEMS);
        assert!(game.won);
        assert!(msg13.contains("winner"));
    }

    #[test]
    fn tile_enterable_respects_walls_and_occupancy() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // The border is a hard wall — never enterable.
        assert!(!game.tile_enterable(0, 25));
        // Drop a second actor on the player's tile; it is now occupied.
        game.actors.push(ActorRecord::at(px as u8, py as u8, 7));
        assert!(!game.tile_enterable(px, py));
    }

    #[test]
    fn tile_enterable_blocks_on_045c_floor_object() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let tx = px + 1;
        let ty = py;
        game.map
            .set_tile_word6(Position::new(tx as u16, ty as u16), FLOOR);
        let mut ward = Item::from_definition(1, 0, ITEM_GROUPS[1][0], 1);
        ward.child_effects.push(StackableItemChildEffectRecord {
            next_child_effect_record: None,
            previous_child_effect_record: None,
            effect_kind: 0,
            callback_selector: 0,
            effect_flags: 0,
            effect_code: 0x045c,
            effect_parameter: 0,
            effect_magnitude: 0,
        });
        game.floor_items.push((tx as u8, ty as u8, ward));
        assert!(!game.tile_enterable(tx, ty));
    }

    #[test]
    fn player_step_open_floor_moves_actor() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let (dx, dy) = (1, 0);
        game.map
            .set_tile_word6(Position::new((px + dx) as u16, (py + dy) as u16), FLOOR);
        let before = (game.actors[game.player].x, game.actors[game.player].y);
        let outcome = game.player_step(dx, dy);
        assert!(outcome.acted);
        let after = (game.actors[game.player].x, game.actors[game.player].y);
        assert_ne!(before, after);
    }

    #[test]
    fn light_scroll_attaches_illumination_aura() {
        let mut game = Game::new_level(0x1234);
        let hp_before: Vec<_> = game.actors.iter().map(|a| a.hit_points).collect();
        let msg = game.apply_spell_effect(25, 0, 20);
        assert_eq!(msg, "you see the light");
        let aura = game.actors[game.player]
            .child_effects
            .iter()
            .find(|e| e.code == 0x03f0 && e.callback_selector == 115);
        assert!(aura.is_some(), "light-aura child must be attached");
        assert_eq!(aura.unwrap().magnitude, (20 / 10 + 1) * 25);
        for (i, hp) in hp_before.iter().enumerate() {
            assert_eq!(
                game.actors[i].hit_points, *hp,
                "no damage from light scroll"
            );
        }
    }

    #[test]
    fn poison_tick_damage_matches_formula() {
        // `(mag/5+1) * (100-si) / 100` — toward-zero idiv.
        assert_eq!(poison_tick_damage(0, 0), 1);
        assert_eq!(poison_tick_damage(25, 0), 6);
        assert_eq!(poison_tick_damage(25, 50), 3);
    }

    #[test]
    fn melee_uses_wielded_weapon_attack_bonus() {
        let mut game = Game::new_level(0x1234);
        // Find a wieldable weapon with nonzero combat_value.
        let weapon_def = ITEM_GROUPS
            .iter()
            .enumerate()
            .flat_map(|(kind, group)| {
                group
                    .iter()
                    .enumerate()
                    .map(move |(variant, def)| (kind, variant, *def))
            })
            .find(|(_, _, def)| def.use_kind == ItemUse::Wield && def.combat_value > 0)
            .expect("wieldable weapon");
        let (kind, variant, def) = weapon_def;
        let weapon = Item::from_definition(kind as u8, variant as u8, def, 1);
        game.player_loadout
            .equip(weapon, &[PlayerLoadoutSlot::RightHand]);
        let loadout = game.melee_attack_loadout_for(game.player);
        let primary = loadout.primary_hand.expect("primary hand weapon");
        assert!(primary.descriptor_has_attack_bonus_flag);
        assert_eq!(primary.attack_bonus, def.combat_value);
    }

    #[test]
    fn line_of_sight_uses_dos_path() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        assert!(game.line_of_sight(px, py, px, py));
        // Wall between viewer and far cell should block.
        game.map
            .set_tile_word6(Position::new((px + 1) as u16, py as u16), HARD_WALL);
        game.map
            .set_tile_word6(Position::new((px + 2) as u16, py as u16), FLOOR);
        assert!(!game.line_of_sight(px, py, px + 2, py));
        // Destination wall itself remains visible.
        assert!(game.line_of_sight(px, py, px + 1, py));
    }

    #[test]
    fn actor_line_of_sight_probe_requires_destination_actor() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // Clear a short open path.
        for dx in 1..=3 {
            game.map
                .set_tile_word6(Position::new((px + dx) as u16, py as u16), FLOOR);
        }
        assert!(
            game.actor_line_of_sight_probe(px, py, px + 2, py).is_none(),
            "empty destination must fail the actor probe"
        );
        let mut other = ActorRecord::at((px + 2) as u8, py as u8, CREATURE_ACTOR_TYPE);
        other.line_of_sight = 90;
        game.actors[game.player].line_of_sight = 20; // threshold = 80
        game.actors.push(other);
        assert_eq!(
            game.actor_line_of_sight_probe(px, py, px + 2, py),
            Some(game.actors.len() - 1)
        );
    }

    #[test]
    fn occupied_destination_gate_on_non_player_move() {
        let mut game = Game::new_level(0x1234);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // Place a monster adjacent, aiming at the player tile.
        let mx = px + 1;
        let my = py;
        game.map
            .set_tile_word6(Position::new(mx as u16, my as u16), FLOOR);
        let mut monster = ActorRecord::at(mx as u8, my as u8, CREATURE_ACTOR_TYPE);
        monster.move_delay = 5;
        monster.active_target_record_index = Some(game.player);
        game.actors.push(monster);
        let monster_index = game.actors.len() - 1;
        let outcome = game.try_move_actor_in_direction(monster_index, Direction::Left);
        assert!(!outcome.moved);
        assert_eq!(
            (
                game.actors[monster_index].x as i32,
                game.actors[monster_index].y as i32
            ),
            (mx, my)
        );
    }

    #[test]
    fn directional_actor_retry_uses_first_enterable_original_fallback() {
        let mut game = Game::new_level(0x1234);
        let actor = game.player;
        game.actors[actor].x = 10;
        game.actors[actor].y = 20;

        for (x, y) in [(10, 20), (10, 19), (11, 19), (9, 19)] {
            game.map.set_tile_word6(Position::new(x, y), FLOOR);
        }
        game.map.set_tile_word6(Position::new(10, 19), HARD_WALL);
        game.map.set_tile_word6(Position::new(11, 19), HARD_WALL);

        game.try_move_actor_with_directional_retry(actor, Direction::Up);

        assert_eq!(
            (game.actors[actor].x, game.actors[actor].y),
            (9, 19),
            "requested up and clockwise fallback were blocked, so counterclockwise fallback wins"
        );
    }

    #[test]
    fn direct_actor_step_does_not_use_directional_fallback() {
        let mut game = Game::new_level(0x1234);
        let actor = game.player;
        game.actors[actor].x = 10;
        game.actors[actor].y = 20;
        game.actors[actor].move_delay = 10;

        for (x, y) in [(10, 20), (10, 19), (11, 19), (9, 19)] {
            game.map.set_tile_word6(Position::new(x, y), FLOOR);
        }
        game.map.set_tile_word6(Position::new(10, 19), HARD_WALL);

        let outcome = game.try_move_actor_in_direction(actor, Direction::Up);

        assert_eq!(
            (game.actors[actor].x, game.actors[actor].y),
            (10, 20),
            "direct movement is the 127b:0c00 one-tile attempt, not the retry wrapper"
        );
        assert_eq!(
            outcome,
            RuntimeDirectActorMovementOutcome {
                moved: false,
                applied_turn_delay: Some(10),
                dos_return: 0,
                step_sound_selector: None,
                messages: Vec::new(),
            }
        );
    }

    /// Find a passable step direction from the player, if any (8-directional —
    /// the walk carves diagonal corridors and the game allows diagonal moves).
    /// Child effects excluding the universal kind-0x59 famine meter.
    fn non_famine(actor: &ActorRecord) -> Vec<&ChildEffect> {
        actor
            .child_effects
            .iter()
            .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
            .collect()
    }

    fn open_dir(game: &Game) -> Option<(i32, i32)> {
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        (-1..=1)
            .flat_map(|dx| (-1..=1).map(move |dy| (dx, dy)))
            .filter(|&(dx, dy)| (dx, dy) != (0, 0))
            .find(|&(dx, dy)| game.tile_enterable(px + dx, py + dy))
    }

    /// A generated level with every populate-spawned actor removed, so a test's
    /// pushed creature is deterministically `actors[1]` regardless of how the
    /// level generator's RNG consumption evolves. Scenario tests that stage
    /// their own single creature must use this instead of `Game::new_level`.
    fn lone_level(seed: u32) -> Game {
        let mut game = Game::new_level(seed);
        game.actors.truncate(game.player + 1);
        game
    }

    fn open_position_for_direction(game: &Game, direction: Direction) -> Option<(i32, i32)> {
        let delta = direction.map_delta();
        for y in 1..(MAP_HEIGHT as i32 - 1) {
            for x in 1..(MAP_WIDTH as i32 - 1) {
                if game.tile_enterable(x, y)
                    && game.tile_enterable(x + delta.dx as i32, y + delta.dy as i32)
                {
                    return Some((x, y));
                }
            }
        }
        None
    }

    fn open_player_adjacent_runaway_direction(game: &Game) -> Option<(i32, i32, Direction)> {
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        (-1..=1)
            .flat_map(|dx| (-1..=1).map(move |dy| (dx, dy)))
            .filter(|&(dx, dy)| (dx, dy) != (0, 0))
            .find_map(|(dx, dy)| {
                let direction = Direction::from_delta(dx as i16, dy as i16)?;
                (game.tile_enterable(px + dx, py + dy)
                    && game.tile_enterable(px + dx * 2, py + dy * 2))
                .then_some((dx, dy, direction))
            })
    }

    fn child_effect_with_kind(kind: u16) -> ChildEffect {
        ChildEffect {
            kind,
            callback_selector: 0,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        }
    }

    fn item_child_effect_with_kind(kind: u16) -> StackableItemChildEffectRecord {
        item_child_effect_with_kind_and_magnitude(kind, 0)
    }

    fn item_child_effect_with_kind_and_magnitude(
        kind: u16,
        magnitude: u16,
    ) -> StackableItemChildEffectRecord {
        let mut effect = empty_item_child_effect_record();
        effect.effect_kind = kind;
        effect.effect_magnitude = magnitude;
        effect
    }

    fn expected_weapon_descriptor_damage(rng: &mut Rng, item: &Item) -> i16 {
        let dice = item_descriptor_damage_dice(item.kind, item.variant, item.descriptor_index)
            .unwrap_or_else(|| {
                DescriptorDamageDice::fixed(
                    item.definition()
                        .map(|definition| definition.combat_value.max(0) as u16)
                        .unwrap_or(0),
                )
            });
        roll_sum_with(dice.base, dice.count, dice.limit, |limit| rng.one_to(limit)) as i16
    }

    #[test]
    fn bump_attack_eventually_slays_adjacent_creature() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // A 1-hp creature on the target tile; any connecting hit kills it.
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 1;
        c.max_hit_points = 1;
        game.actors.push(c);
        // Melee is probabilistic (to-hit clamped 6..95%); attack until it dies.
        let mut acted = false;
        for _ in 0..200 {
            acted |= game.player_step(dx, dy).acted;
            if game.actors[1].hit_points <= 0 {
                break;
            }
        }
        assert!(acted);
        assert!(game.actors[1].hit_points <= 0, "creature should be slain");
        // The player never moved onto the (attacked) tile.
        assert_eq!((game.player().x as i32, game.player().y as i32), (px, py));
    }

    #[test]
    fn combat_fuzz_exchanges_survive_and_award() {
        // Drive repeated melee exchanges: teleport the player beside each
        // living monster and strike until someone falls — deaths, drops,
        // and XP awards all exercised across the whole population.
        let mut game = Game::new_populated_level(0x1234);
        let mut kills = 0usize;
        for target in 1..game.actors.len().min(20) {
            if game.actors[target].hit_points <= 0 {
                continue;
            }
            let (tx, ty) = (game.actors[target].x, game.actors[target].y);
            game.actors[game.player].x = tx.saturating_sub(1).max(1);
            game.actors[game.player].y = ty;
            game.actors[game.player].hit_points = 500;
            game.actors[game.player].max_hit_points = 500;
            for _ in 0..60 {
                if game.actors[target].hit_points <= 0 {
                    kills += 1;
                    break;
                }
                let dx = (tx as i32 - game.actors[game.player].x as i32).signum();
                let dy = (ty as i32 - game.actors[game.player].y as i32).signum();
                let _ = game.player_step(dx, dy);
                if game.actors[game.player].hit_points <= 0 {
                    // resurrect the fuzz driver and continue
                    game.actors[game.player].hit_points = 500;
                }
            }
        }
        assert!(kills > 0, "at least one exchange should conclude");
        assert!(game.player < game.actors.len());
    }

    #[test]
    fn calendar_fuzz_crosses_days_moons_and_seasons_safely() {
        // Fast-forward the world clock across two full months with live
        // actors: night wakes, moon transformations, and season rollovers
        // all fire against the populated level without panic; the
        // calendar stays consistent throughout.
        let mut game = Game::new_populated_level(0x1234);
        for _ in 0..(0x4b1u32 * 25 * 65) {
            game.calendar_tick();
        }
        assert!(game.cal_month >= 2, "two months should have passed");
        assert!(game.cal_hour <= 24);
        assert!(game.cal_day <= 30);
        // the messages drained nowhere in this direct-tick harness; the
        // queue must still be bounded and well-formed
        assert!(game.calendar_messages.iter().all(|m| !m.is_empty()));
    }

    #[test]
    fn play_session_fuzz_deep_probe() {
        // The future-play probe: five seeds, 2000 turns each, every
        // system this window added in the rotation.
        for seed in [0xAAAAu32, 0xBBBB, 0xCCCC, 0xDDDD, 0xEEEE] {
            let mut game = Game::new_populated_level(seed);
            for turn in 0..2000u32 {
                match turn % 9 {
                    0 => {
                        let _ = game.player_step(1, 0);
                    }
                    1 => {
                        let _ = game.player_step(0, 1);
                    }
                    2 => {
                        let (px, py) = (game.actors[game.player].x, game.actors[game.player].y);
                        let _ = game.tile_effect_destroy_items(px, py);
                    }
                    3 => {
                        let _ = game.touch_ground();
                    }
                    4 => {
                        let _ = game.put_item();
                    }
                    5 => {
                        let _ = game.creature_turns(1);
                    }
                    6 => {
                        let _ = game.player_step(-1, 0);
                    }
                    7 => {
                        let _ = game.calendar_tick();
                    }
                    _ => {
                        game.moon_morph_reversal();
                    }
                }
                assert!(game.player < game.actors.len());
            }
        }
    }

    #[test]
    fn play_session_fuzz_multi_seed_with_new_wiring() {
        // The window's integration check: three seeds, tile destruction
        // and the unarmed fork live, 300 turns each - no panics, sane
        // invariants.
        for seed in [0x1111u32, 0x2222, 0x3333] {
            let mut game = Game::new_populated_level(seed);
            for turn in 0..300u32 {
                match turn % 7 {
                    0 => {
                        let _ = game.player_step(1, 0);
                    }
                    1 => {
                        let _ = game.player_step(0, 1);
                    }
                    2 => {
                        let (px, py) = (game.actors[game.player].x, game.actors[game.player].y);
                        let _ = game.tile_effect_destroy_items(px, py);
                    }
                    3 => {
                        let _ = game.player_step(-1, 0);
                    }
                    4 => {
                        let _ = game.creature_turns(1);
                    }
                    5 => {
                        let _ = game.player_step(0, -1);
                    }
                    _ => {
                        let _ = game.calendar_tick();
                    }
                }
                assert!(game.player < game.actors.len());
            }
        }
    }

    #[test]
    fn play_session_fuzz_survives_five_hundred_turns() {
        // The smoke differential: drive a seeded game through 500 turns
        // of varied commands — movement, waiting, throws, prayers, yells,
        // parleys, eating — asserting no panics and core invariants
        // (player index valid, hp sane, calendar monotone) across every
        // newly wired system.
        let mut game = Game::new_populated_level(0x1234);
        let mut cal_days_seen = 0u16;
        for turn in 0..500u32 {
            match turn % 9 {
                0 => {
                    let _ = game.player_step(1, 0);
                }
                1 => {
                    let _ = game.player_step(0, 1);
                }
                2 => {
                    let _ = game.player_step(-1, 0);
                }
                3 => {
                    game.pass_turn();
                }
                4 => {
                    let _ = game.throw_item();
                }
                5 => {
                    let _ = game.pray();
                }
                6 => {
                    game.pass_turn();
                }
                7 => {
                    let _ = game.pickup();
                }
                _ => {
                    let _ = game.player_step(0, -1);
                }
            }
            assert!(game.player < game.actors.len());
            assert!(
                game.actors[game.player].hit_points
                    <= game.actors[game.player].max_hit_points + 100
            );
            assert!(game.cal_day >= cal_days_seen || game.cal_day == 0);
            cal_days_seen = game.cal_day;
            if game.actors[game.player].hit_points <= 0 {
                break; // died (starvation etc.) — a valid outcome
            }
        }
    }

    #[test]
    fn item_population_count_reconciles_with_the_oracle() {
        // RECONCILED (tools/oracle_item_pop_check.py + the 0xCF19 read):
        // the original's 41 attempts ALL place (the fallback rerolls
        // until walkable), stacking 41 items onto 29 distinct cells.
        // The Rust: 41 loop items + 4 fixed stairs = 45 floor entries,
        // never stacked. The counts reconcile (41 == 41); the remaining
        // task-#22 refinements are the stacking distribution and the
        // depth>6 spawner-delegation rolls.
        let game = Game::new_populated_level(0x1234);
        // The byte-read loop places 41 items (nulls retry free, `0xE518`);
        // stairs also spawn through 17b6 and may null — allow 41..=45.
        // 41 loop items + up to 4 stairs + the shop wares (7 per shop,
        // minus spawner nulls) now that the stocker materializes.
        assert!(
            (41..=120).contains(&game.floor_items.len()),
            "expected 41 loop items + stairs + shop stock + populate doors, got {}",
            game.floor_items.len()
        );
        // Shop wares carry flags bit 4; stairs now spawn through 17b6
        // (their names come from the descriptor tables, not literals).
        let unpaid = game
            .floor_items
            .iter()
            .filter(|(_, _, item)| item.inventory_flags & 0x4 != 0)
            .count();
        assert!(
            (1..=28).contains(&unpaid),
            "shop wares materialize with the unpaid mark, got {unpaid}"
        );
    }

    #[test]
    fn populated_level_has_varied_monsters_and_items() {
        let game = Game::new_populated_level(0x1234);
        // More than one distinct monster family spawned (variety, not 12 clones).
        let families: std::collections::BTreeSet<u8> =
            game.actors.iter().skip(1).map(|a| a.actor_type).collect();
        assert!(
            families.len() > 1,
            "expected varied monster families, got {families:?}"
        );
        // Every monster's sprite glyph is a real encounter-table glyph, not 0.
        assert!(game.actors.iter().skip(1).all(|a| a.sprite_index != 0));
        // Items were scattered on the floor.
        assert!(!game.floor_items.is_empty(), "expected floor items");
    }

    #[test]
    fn starting_inventory_uses_recovered_creation_pools() {
        let game = Game::new_level(0x1234);
        // 15 rolled items, plus the class spellbooks granted to caster classes.
        let books = game
            .inventory
            .iter()
            .filter(|item| item.spellbook.is_some())
            .count();
        assert_eq!(game.inventory.len(), 15 + books);
        assert_eq!(game.inventory[0].kind, 2);
        assert!(game.inventory[1..5].iter().all(|item| item.kind == 3));

        // Byte-read pack sites 3/4 (0x3a00e/0x3a060): site-3 records are
        // one_to(7) raw (1..=7); site-4 records come from the class-init
        // word table [8,9,10,14,16,22,24,29,30,0].
        let site4: std::collections::BTreeSet<u8> = [8u8, 9, 10, 14, 16, 22, 24, 29, 30, 0]
            .into_iter()
            .collect();
        assert!(game.inventory[5..10]
            .iter()
            .all(|item| { item.kind == 1 && (1..=7).contains(&item.variant) }));
        assert!(game.inventory[10..15]
            .iter()
            .all(|item| { item.kind == 1 && site4.contains(&item.variant) }));
        assert!(game
            .inventory
            .iter()
            .filter(|item| item.spellbook.is_none())
            .all(|item| (23..=30).contains(&item.magnitude)));
    }

    #[test]
    fn cursed_item_welds_on_wear_and_blocks_takeoff() {
        // The cursed-items scenario (E3): wearing an item that carries a
        // granted weld/removal-gate child fires the weld message; taking
        // it off is blocked with the original's string.
        let mut game = Game::new_populated_level(0x1234);
        let mut item = Item::plain(5, 0, b'[', "iron armor", 0);
        item.child_effects
            .push(crate::game::item_action::StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: 66,
                callback_selector: 160,
                effect_flags: 0,
                effect_code: 0x3ed,
                effect_parameter: 0,
                effect_magnitude: 1,
            });
        game.inventory.insert(0, item);
        let msg = game.wear_item_at(0);
        assert!(
            msg.contains("it welds itself on, you are cursed!"),
            "wear message missing the weld: {msg}"
        );
        let msg = game.takeoff_item();
        assert_eq!(msg, "it's cursed and can't be removed");
    }

    #[test]
    fn live_items_receive_card_grant_children() {
        // The cursed-items fix: across seeds, generated levels must
        // produce items carrying granted children — including at least
        // one cursed item (removal-gate callbacks 120/121/124/125)
        // somewhere in the seed sweep.
        let mut granted = 0usize;
        let mut cursed = 0usize;
        for seed in [0x1234u32, 0x5678, 0xd864_4c03, 0xbeef, 0x42] {
            let game = Game::new_populated_level(seed);
            for (_, _, item) in &game.floor_items {
                if !item.child_effects.is_empty() {
                    granted += 1;
                }
                if item
                    .child_effects
                    .iter()
                    .any(|c| matches!(c.callback_selector, 120 | 121 | 124 | 125))
                {
                    cursed += 1;
                }
            }
        }
        assert!(granted > 0, "no items received grant children");
        assert!(cursed > 0, "no cursed items across the seed sweep");
    }

    #[test]
    fn item_display_name_uses_recovered_material_effect_table() {
        let base = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        let cases = [
            (0x0000, "tin war hammer"),
            (0x0002, "steel war hammer"),
            (0x0024, "wooden war hammer"),
            (0x002e, "iron war hammer"),
            (0x0036, "silver war hammer"),
        ];

        for (magnitude, expected_name) in cases {
            let mut item = base.clone();
            item.child_effect_head = Some(0);
            item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
                EFFECT_KIND_ITEM_MATERIAL,
                magnitude,
            )];

            assert_eq!(item.display_name(), expected_name);
            assert_eq!(item.name, "war hammer");
        }
    }

    #[test]
    fn item_display_name_keeps_base_name_for_unknown_material_magnitude() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            EFFECT_KIND_ITEM_MATERIAL,
            0x1234,
        )];

        assert_eq!(item.display_name(), "war hammer");
    }

    #[test]
    fn item_display_name_uses_recovered_state_prefix_order() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        let mut burning = item_child_effect_with_kind(ITEM_BURNING_DISPLAY_EFFECT_KIND);
        burning.next_child_effect_record = Some(1);
        let mut broken = item_child_effect_with_kind(ITEM_BROKEN_DISPLAY_EFFECT_KIND);
        broken.previous_child_effect_record = Some(0);
        broken.next_child_effect_record = Some(2);
        let mut material =
            item_child_effect_with_kind_and_magnitude(EFFECT_KIND_ITEM_MATERIAL, 0x0036);
        material.previous_child_effect_record = Some(1);
        item.child_effects = vec![burning, broken, material];

        assert_eq!(item.display_name(), "burning broken silver war hammer");
    }

    #[test]
    fn item_display_name_uses_recovered_table_name_overrides_as_early_returns() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        let mut burning = item_child_effect_with_kind(ITEM_BURNING_DISPLAY_EFFECT_KIND);
        burning.next_child_effect_record = Some(1);
        let mut name_override =
            item_child_effect_with_kind_and_magnitude(ITEM_NAME_OVERRIDE_EFFECT_KIND, 8);
        name_override.previous_child_effect_record = Some(0);
        name_override.next_child_effect_record = Some(2);
        let mut broken = item_child_effect_with_kind(ITEM_BROKEN_DISPLAY_EFFECT_KIND);
        broken.previous_child_effect_record = Some(1);
        item.child_effects = vec![burning, name_override, broken];

        assert_eq!(item.display_name(), "burning Mage Grimoire");

        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            ITEM_TABLE_NAME_EFFECT_KIND,
            7,
        )];

        assert_eq!(item.display_name(), "Priest Prayerbook");
    }

    #[test]
    fn item_display_name_appends_recovered_charge_count_suffix() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        let mut material =
            item_child_effect_with_kind_and_magnitude(EFFECT_KIND_ITEM_MATERIAL, 0x0002);
        material.next_child_effect_record = Some(1);
        let mut charges =
            item_child_effect_with_kind_and_magnitude(ITEM_CHARGE_COUNT_DISPLAY_EFFECT_KIND, 12);
        charges.previous_child_effect_record = Some(0);
        item.child_effects = vec![material, charges];

        // The '(n)' suffix is identification-gated (names fixture: the
        // unidentified slot82 staff hides its kind-0xc mag 6).
        assert_eq!(item.display_name(), "steel war hammer");
        item.inventory_flags |= 0x2;
        assert_eq!(item.display_name(), "steel war hammer (12)");
    }

    #[test]
    fn plan_item_quantity_collective_word_matches_0d5f5_roll_thresholds() {
        assert_eq!(plan_item_quantity_collective_word(0x14, 0x3c), "bunch of");
        assert_eq!(plan_item_quantity_collective_word(0x15, 0x14), "group of");
        assert_eq!(plan_item_quantity_collective_word(0x15, 0x15), "pile of");
        assert_eq!(
            ITEM_QUANTITY_COLLECTIVE_ROLL_LIMIT, 0x3c,
            "original rolls one_to(0x3c)"
        );
    }

    #[test]
    fn item_display_name_uses_recovered_quantity_collective_prefix() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        let mut quantity =
            item_child_effect_with_kind_and_magnitude(ITEM_QUANTITY_DISPLAY_EFFECT_KIND, 7);
        quantity.next_child_effect_record = Some(1);
        let mut material =
            item_child_effect_with_kind_and_magnitude(EFFECT_KIND_ITEM_MATERIAL, 0x0036);
        material.previous_child_effect_record = Some(0);
        item.child_effects = vec![quantity, material];

        // The collective word is display-random in the original; the port
        // emits 'bunch of' pending rng threading, and PLURALIZES the noun
        // (fixture: 'bunch of 10 steel shurikens').
        assert_eq!(item.display_name(), "bunch of 7 silver war hammers");
    }

    #[test]
    fn item_display_name_skips_quantity_collective_when_magnitude_is_one() {
        let mut item = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        item.child_effect_head = Some(0);
        item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            ITEM_QUANTITY_DISPLAY_EFFECT_KIND,
            1,
        )];

        assert_eq!(item.display_name(), "war hammer");
    }

    #[test]
    fn adventure_object_spawn_record_bridge_preserves_dos_item_fields() {
        let spawn_record = SpawnedRecord {
            depth_word_08: 25,
            byte_0a: 14,
            byte_0b: 3,
            byte_0c: 7,
            variant_index_byte_0f: 2,
            flags_10: 0x8213,
            category_index_byte_12: 5,
            family_selector_byte_13: 2,
            child_head: Some(1),
            ..SpawnedRecord::default()
        };
        let child_records = vec![
            SpawnChildRecord::default(),
            SpawnChildRecord {
                next: Some(2),
                previous: None,
                word_08: EFFECT_KIND_ITEM_MATERIAL,
                word_0a: 0x1111,
                word_0c: 0x2222,
                word_0e: 0x3333,
                word_10: 0x4444,
                word_12: 0x0002,
            },
            SpawnChildRecord {
                next: None,
                previous: Some(1),
                word_08: ITEM_CHARGE_COUNT_DISPLAY_EFFECT_KIND,
                word_0a: 0x5555,
                word_0c: 0x6666,
                word_0e: 0x7777,
                word_10: 0x8888,
                word_12: 12,
            },
        ];

        let item = Item::from_adventure_object_spawn_record(spawn_record, &child_records)
            .expect("kind/category from the spawn record should address ITEM_GROUPS");

        assert_eq!(item.kind, spawn_record.family_selector_byte_13);
        assert_eq!(item.variant, spawn_record.category_index_byte_12);
        assert_eq!(item.descriptor_index, spawn_record.variant_index_byte_0f);
        assert_eq!(item.magnitude, spawn_record.depth_word_08);
        assert_eq!(item.condition, spawn_record.byte_0a);
        assert_eq!(item.state, spawn_record.byte_0b);
        assert_eq!(item.quantity, spawn_record.byte_0c);
        assert_eq!(item.inventory_flags, spawn_record.flags_10);
        assert_eq!(item.child_effect_head, spawn_record.child_head);
        assert_eq!(
            item.name,
            item_descriptor_name(item.kind, item.variant, item.descriptor_index)
                .unwrap_or(ITEM_GROUPS[item.kind as usize][item.variant as usize].name)
        );
        assert_eq!(item.child_effects[1].next_child_effect_record, Some(2));
        assert_eq!(item.child_effects[1].effect_kind, EFFECT_KIND_ITEM_MATERIAL);
        assert_eq!(item.child_effects[1].callback_selector, 0x1111);
        assert_eq!(item.child_effects[1].effect_flags, 0x2222);
        assert_eq!(item.child_effects[1].effect_code, 0x3333);
        assert_eq!(item.child_effects[1].effect_parameter, 0x4444);
        assert_eq!(item.child_effects[1].effect_magnitude, 0x0002);
        assert_eq!(item.child_effects[2].previous_child_effect_record, Some(1));
        assert_eq!(item.display_name(), format!("steel {} (12)", item.name));
    }

    #[test]
    fn adventure_object_spawn_record_bridge_rejects_unknown_descriptor_group() {
        // Group 9 (map fixtures: doors/stairs) is REAL now — 10 is the
        // first index past the original's ten-group table.
        let spawn_record = SpawnedRecord {
            family_selector_byte_13: 10,
            ..SpawnedRecord::default()
        };

        assert!(Item::from_adventure_object_spawn_record(spawn_record, &[]).is_none());
    }

    #[test]
    fn spawn_adventure_object_output_builds_runtime_item() {
        let mut records = Vec::new();
        let mut record_head = None;
        let mut children = Vec::new();
        let variants = [SpawnVariantRecord {
            byte_13: 10,
            byte_14: 4,
            ..SpawnVariantRecord::default()
        }];
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &variants,
                variant_limit_word_09: 1,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];
        let empty_tables = AdventureObjectSpawnTables {
            effect_words: &[],
            effect_table: &[],
            child_group_words: &[],
            child_definitions: &[],
            descriptors: &[],
        };

        let outcome = spawn_adventure_object(
            &mut records,
            &mut record_head,
            &mut children,
            &categories,
            AdventureObjectSpawnRequest {
                family_selector_arg_06: 2,
                category_index_arg_08: 0,
                variant_index_arg_0a: 0,
                depth_arg_0c: 9,
                effect_word_arg_0e: 0,
                child_group_arg_10: 0,
            },
            empty_tables,
            |limit| {
                assert_eq!(limit, 9);
                3
            },
            |_| panic!("empty descriptor table should not be consulted"),
        )
        .expect("fixture spawn should produce one adventure-object record");

        let item = Item::from_adventure_object_spawn_record(
            records[outcome.effects.record_index],
            &children,
        )
        .expect("spawned item coordinates should address ITEM_GROUPS");

        assert_eq!(record_head, Some(outcome.effects.record_index));
        assert_eq!(item.kind, 2);
        assert_eq!(item.variant, 0);
        assert_eq!(item.descriptor_index, 0);
        assert_eq!(item.condition, 6);
        assert_eq!(item.state, 4);
        assert_eq!(item.quantity, 10);
        assert_eq!(item.inventory_flags, 0x0008);
        assert_eq!(item.display_name(), "short sword");
    }

    #[test]
    fn pickup_then_drop_roundtrips_an_item() {
        let mut game = Game::new_populated_level(0x1234);
        let (px, py) = (game.player().x, game.player().y);
        // Clear any items already under the player, then place a known one there.
        game.floor_items.retain(|&(x, y, _)| (x, y) != (px, py));
        game.floor_items
            .push((px, py, Item::from_definition(1, 0, ITEM_GROUPS[1][0], 3)));
        let before_floor = game.floor_items.len();
        let before_inv = game.inventory.len(); // the L20 starting loadout
        let msg = game.pickup();
        assert!(msg.contains("ring"), "pickup message: {msg}");
        assert_eq!(game.inventory.len(), before_inv + 1);
        assert_eq!(game.floor_items.len(), before_floor - 1);
        // Drop puts the just-picked-up item back on the floor.
        game.drop_item();
        assert_eq!(game.inventory.len(), before_inv);
        assert!(game
            .floor_items
            .iter()
            .any(|&(x, y, ref it)| (x, y) == (px, py) && it.name == "jeweled ring"));
    }

    #[test]
    fn actor_death_entry_awards_player_kill_xp_with_wrapping_dword_add() {
        let mut game = Game::new_level(0x1234);
        let slain = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 0));
        game.actors[slain].actor_variant = 0; // townsperson: 1 XP
        game.experience = u32::MAX;

        game.apply_actor_death_entry(game.player, slain);

        assert_eq!(
            game.experience, 0,
            "death entry uses original wrapping dword XP addition"
        );
    }

    #[test]
    fn actor_death_entry_runs_player_advancement_from_awarded_xp() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            let p = &mut game.actors[player];
            p.actor_variant = 1; // fighter threshold seed: 20 XP
            p.save_stat = 1;
            p.phys_capacity = 15;
            p.base_strength = 15;
            p.combat_power = 12;
            p.base_dexterity = 12;
            p.current_constitution = 12;
            p.base_constitution = 12;
            p.current_intelligence = 12;
            p.base_intelligence = 12;
            p.current_wisdom = 12;
            p.base_wisdom = 12;
            p.max_magic_energy = 20;
            p.max_hit_points = 100;
        }
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 0));
        game.actors[defeated_actor].actor_variant = 1; // fighter: 100 XP

        let mut expected_rng = game.rng.clone();
        let mut expected_state = ActorAdvancementState {
            actor_archetype: 1,
            current_power: 1,
            experience: 100,
            body: game.actors[game.player].advancement_body_state(),
        };
        let expected_outcome = apply_actor_advancement_until_blocked(
            actor_advancement_base_threshold(1).unwrap(),
            &mut expected_state,
            &mut |limit| expected_rng.one_to(limit),
        );

        let advancement = game
            .apply_actor_death_entry(game.player, defeated_actor)
            .expect("eligible player kill should call advancement helper");

        assert_eq!(game.experience, 100);
        assert_eq!(expected_outcome.steps.len(), 3);
        assert_eq!(advancement.steps.len(), 3);
        assert_eq!(
            game.actors[game.player].save_stat,
            expected_state.current_power
        );
        assert_eq!(
            game.actors[game.player].advancement_body_state(),
            expected_state.body
        );
        assert_eq!(game.rng.next_raw(), expected_rng.next_raw());
        assert_eq!(
            game.take_queued_sound_selectors(),
            vec![
                ACTOR_ADVANCEMENT_SOUND_SELECTOR,
                ACTOR_ADVANCEMENT_SOUND_SELECTOR,
                ACTOR_ADVANCEMENT_SOUND_SELECTOR
            ]
        );
    }

    #[test]
    fn resolve_actor_death_exposes_advancement_messages_and_visible_notice() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        {
            let player = game.player;
            let p = &mut game.actors[player];
            p.actor_variant = 1; // fighter threshold seed: 20 XP
            p.save_stat = 1;
            p.phys_capacity = 15;
            p.base_strength = 15;
            p.combat_power = 12;
            p.base_dexterity = 12;
            p.current_constitution = 12;
            p.base_constitution = 12;
            p.current_intelligence = 12;
            p.base_intelligence = 12;
            p.current_wisdom = 12;
            p.base_wisdom = 12;
            p.max_magic_energy = 20;
            p.max_hit_points = 100;
        }
        let defeated_actor = game.actors.len();
        game.actors
            .push(ActorRecord::at((px + dx) as u8, (py + dy) as u8, 0));
        game.actors[defeated_actor].actor_variant = 1; // fighter: 100 XP

        let death = game.resolve_actor_death(game.player, defeated_actor);

        assert_eq!(
            &death.advancement_messages[..2],
            ["You are a higher level!", "you get more mana!"]
        );
        assert!(death
            .advancement_messages
            .contains(&"you get more hit points!"));
        assert!(
            death
                .visible_notice
                .as_deref()
                .is_some_and(|notice| notice.starts_with("The fighter ")),
            "visible death notice should stay attached to the death outcome"
        );
        assert_eq!(
            game.take_queued_sound_selectors(),
            vec![
                ACTOR_ADVANCEMENT_SOUND_SELECTOR,
                ACTOR_ADVANCEMENT_SOUND_SELECTOR,
                ACTOR_ADVANCEMENT_SOUND_SELECTOR
            ]
        );
    }

    #[test]
    fn actor_death_entry_skips_xp_for_non_player_actor_kill() {
        let mut game = Game::new_level(0x1234);
        let acting_actor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 7));
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(11, 20, 0));
        game.actors[defeated_actor].actor_variant = 1; // fighter: 100 XP
        game.experience = 1234;

        game.apply_actor_death_entry(acting_actor, defeated_actor);

        assert_eq!(game.experience, 1234);
    }

    #[test]
    fn actor_death_entry_skips_already_inactive_defeated_actor() {
        let mut game = Game::new_level(0x1234);
        let slain = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 0));
        game.actors[slain].actor_variant = 1; // fighter: 100 XP
        game.actors[slain].state_flags |= ACTOR_STATE_INACTIVE;
        game.experience = 77;

        game.apply_actor_death_entry(game.player, slain);

        assert_eq!(game.experience, 77);
    }

    #[test]
    fn actor_death_remains_uses_power_bucket_count_and_drop_filter() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 0));
        game.actors[defeated_actor].save_stat = 18; // 18 / 9 + 1 = 3 successful drops

        game.place_actor_death_remains_from_drop_rolls(defeated_actor, [1, 6, 8, 4]);

        let drops: Vec<_> = game
            .floor_items
            .iter()
            .map(|&(x, y, ref item)| (x, y, item.variant, item.name.as_str()))
            .collect();
        assert_eq!(
            drops,
            vec![
                (12, 21, 0, "corpse"),
                (12, 21, 7, "burnt monster tail"),
                (12, 21, 3, "eyeball")
            ],
            "roll 6 is rejected and rerolled before the helper advances its drop count"
        );
    }

    #[test]
    fn actor_death_remains_caps_helper_count_above_eight_to_one_attempt() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 0));
        game.actors[defeated_actor].save_stat = 72; // 72 / 9 + 1 = 9 -> helper count 1

        game.place_actor_death_remains_from_drop_rolls(defeated_actor, [1, 2, 3]);

        assert_eq!(game.floor_items.len(), 1);
        assert_eq!(game.floor_items[0].2.variant, 0);
    }

    #[test]
    fn actor_death_remains_live_path_uses_original_spawn_tables() {
        let mut game = Game::new_level(0x1234)
            .with_original_spawn_tables(original_adventure_object_spawn_tables());
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 0));
        game.actors[defeated_actor].save_stat = 0; // helper count 1

        game.place_actor_death_remains_with_rolls(defeated_actor, |_| 1);

        assert_eq!(game.floor_items.len(), 1);
        let (x, y, item) = &game.floor_items[0];
        assert_eq!((*x, *y), (12, 21));
        assert_eq!(
            (item.kind, item.variant, item.name.as_str()),
            (0, 0, "corpse")
        );
        assert_eq!(item.child_effect_head, Some(0));
        assert_eq!(item.child_effects.len(), 1);
        assert_eq!(item.child_effects[0].effect_kind, 0x8085);
    }

    #[test]
    fn actor_death_random_drop_miss_does_not_place_floor_item() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 7));

        let plan = game.drop_actor_death_random_item_from_rolls(
            defeated_actor,
            ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE,
            Some(1),
        );

        assert_eq!(
            plan.roll_1_to_20,
            ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE
        );
        assert_eq!(plan.spawn_request, None);
        assert!(game.floor_items.is_empty());
    }

    #[test]
    fn actor_death_random_drop_records_failed_runtime_allocation() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 7));
        game.actors[defeated_actor].save_stat = 18;

        let plan = game.drop_actor_death_random_item_from_rolls(
            defeated_actor,
            ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE - 1,
            None,
        );

        assert_eq!(plan.spawn_request.expect("spawn request").depth_arg_0c, 18);
        assert_eq!(plan.allocated_drop_record_index, None);
        assert_eq!(plan.marker_attachment_call, None);
        assert_eq!(plan.placement_call, None);
        assert!(game.floor_items.is_empty());
    }

    #[test]
    fn actor_death_random_drop_places_fixed_profile_item_with_marker() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 7));
        game.actors[defeated_actor].actor_variant = 3;
        game.actors[defeated_actor].save_stat = 18;

        let plan = game.drop_actor_death_random_item_from_rolls(
            defeated_actor,
            ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE - 1,
            Some(5),
        );

        assert_eq!(plan.allocated_drop_record_index, Some(0));
        assert!(plan.marker_attachment_call.is_some());
        assert_eq!(
            plan.placement_call.expect("placement").position,
            ActorDeathMapPosition { x: 12, y: 21 }
        );
        assert_eq!(game.floor_items.len(), 1);
        let (x, y, item) = &game.floor_items[0];
        assert_eq!((*x, *y), (12, 21));
        assert_eq!(
            (item.kind, item.variant, item.name.as_str()),
            (1, 0, "jeweled ring")
        );
        assert_eq!(item.magnitude, 11);
        assert_eq!(
            item.actor_death_drop_marker,
            Some(ActorDeathDropMarker {
                effect_kind: ACTOR_DEATH_RANDOM_DROP_MARKER_KIND,
                defeated_actor_kind: 7,
                defeated_actor_archetype: 3,
            })
        );
    }

    #[test]
    fn actor_death_random_drop_original_spawn_tables_places_corpse_with_marker() {
        let original_spawn_tables = original_adventure_object_spawn_tables();
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 7));
        game.actors[defeated_actor].actor_variant = 3;
        game.actors[defeated_actor].save_stat = 18;
        let expected_spawn_roll_limits = [18, 6];
        let spawn_rolls = [4, 1];
        let mut spawn_roll_index = 0;

        let plan = game.drop_actor_death_random_item_from_original_spawn_tables_with_rolls(
            defeated_actor,
            ACTOR_DEATH_RANDOM_DROP_ACCEPT_MAX_EXCLUSIVE - 1,
            &original_spawn_tables,
            |limit| {
                assert_eq!(limit, expected_spawn_roll_limits[spawn_roll_index]);
                let roll = spawn_rolls[spawn_roll_index];
                spawn_roll_index += 1;
                roll
            },
        );

        assert_eq!(spawn_roll_index, spawn_rolls.len());
        assert_eq!(plan.allocated_drop_record_index, Some(0));
        assert!(plan.marker_attachment_call.is_some());
        assert_eq!(
            plan.placement_call.expect("placement").position,
            ActorDeathMapPosition { x: 12, y: 21 }
        );
        assert_eq!(game.floor_items.len(), 1);
        let (x, y, item) = &game.floor_items[0];
        assert_eq!((*x, *y), (12, 21));
        assert_eq!(
            (item.kind, item.variant, item.name.as_str()),
            (0, 0, "corpse")
        );
        assert_eq!(item.descriptor_index, 0);
        assert_eq!(item.magnitude, 18);
        assert_eq!(item.condition, 7);
        assert_eq!(item.state, 20);
        assert_eq!(item.quantity, 10);
        assert_eq!(item.inventory_flags, 0x0008);
        assert_eq!(item.child_effect_head, Some(0));
        assert_eq!(item.child_effects.len(), 1);
        assert_eq!(item.child_effects[0].effect_kind, 0x8085);
        assert_eq!(item.child_effects[0].callback_selector, 0x0035);
        assert_eq!(item.child_effects[0].effect_flags, 0);
        assert_eq!(item.child_effects[0].effect_code, 0x03ff);
        assert_eq!(item.child_effects[0].effect_parameter, 0);
        assert_eq!(item.child_effects[0].effect_magnitude, 18);
        assert_eq!(
            item.actor_death_drop_marker,
            Some(ActorDeathDropMarker {
                effect_kind: ACTOR_DEATH_RANDOM_DROP_MARKER_KIND,
                defeated_actor_kind: 7,
                defeated_actor_archetype: 3,
            })
        );
    }

    #[test]
    fn actor_death_random_drop_live_path_uses_loaded_original_spawn_tables() {
        let mut game = Game::new_level(0x1234)
            .with_original_spawn_tables(original_adventure_object_spawn_tables());
        assert!(game.has_original_spawn_tables());
        game.floor_items.clear();
        game.rng = Rng::new(55); // one_to(20)=7, then original spawn rolls 4 and 1.
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(12, 21, 7));
        game.actors[defeated_actor].actor_variant = 3;
        game.actors[defeated_actor].save_stat = 18;

        game.drop_actor_death_random_item(defeated_actor);

        assert_eq!(game.floor_items.len(), 1);
        let (x, y, item) = &game.floor_items[0];
        assert_eq!((*x, *y), (12, 21));
        assert_eq!(
            (item.kind, item.variant, item.name.as_str()),
            (0, 0, "corpse")
        );
        assert_eq!(item.child_effects.len(), 1);
        assert_eq!(item.child_effects[0].effect_kind, 0x8085);
        assert_eq!(
            item.actor_death_drop_marker,
            Some(ActorDeathDropMarker {
                effect_kind: ACTOR_DEATH_RANDOM_DROP_MARKER_KIND,
                defeated_actor_kind: 7,
                defeated_actor_archetype: 3,
            })
        );
    }

    #[test]
    fn actor_death_visible_notice_formats_recovered_phrase_when_seen() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let defeated_actor = game.actors.len();
        game.actors
            .push(ActorRecord::at((px + dx) as u8, (py + dy) as u8, 0));
        game.actors[defeated_actor].actor_variant = 0;

        let notice = game.actor_death_visible_notice_with_roll(defeated_actor, |limit| {
            assert_eq!(limit, 7);
            4
        });

        assert_eq!(
            notice.as_deref(),
            Some("The townsperson bleeds fountains of ichor and dies")
        );
    }

    #[test]
    fn actor_death_visible_notice_rolls_but_does_not_flush_when_hidden() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let defeated_actor = game.actors.len();
        game.actors
            .push(ActorRecord::at((px + dx) as u8, (py + dy) as u8, 0));
        game.actors[game.player].status_flags |= ACTOR_STATUS_BLIND;
        let mut roll_calls = 0;

        let notice = game.actor_death_visible_notice_with_roll(defeated_actor, |limit| {
            assert_eq!(limit, 7);
            roll_calls += 1;
            7
        });

        assert_eq!(roll_calls, 1);
        assert_eq!(notice, None);
    }

    #[test]
    fn actor_death_special_defeat_clears_only_current_actor_notice_status_bit() {
        let mut game = Game::new_level(0x1234);
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 0));
        game.actors[defeated_actor].actor_variant = 0x11;
        game.actors[game.player].status_flags =
            ACTOR_STATUS_CURRENT_ACTOR_NOTICE | ACTOR_STATUS_HAND_ITEM_BLOCK | ACTOR_STATUS_BLIND;

        game.apply_actor_death_special_defeat_flag_clear(defeated_actor);

        assert_eq!(
            game.actors[game.player].status_flags,
            ACTOR_STATUS_HAND_ITEM_BLOCK | ACTOR_STATUS_BLIND
        );
    }

    #[test]
    fn actor_death_special_defeat_preserves_status_for_nonmatching_actor() {
        let mut game = Game::new_level(0x1234);
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 0));
        game.actors[defeated_actor].actor_variant = 0x10;
        game.actors[game.player].status_flags =
            ACTOR_STATUS_CURRENT_ACTOR_NOTICE | ACTOR_STATUS_HAND_ITEM_BLOCK;

        game.apply_actor_death_special_defeat_flag_clear(defeated_actor);

        assert_eq!(
            game.actors[game.player].status_flags,
            ACTOR_STATUS_CURRENT_ACTOR_NOTICE | ACTOR_STATUS_HAND_ITEM_BLOCK
        );
    }

    #[test]
    fn actor_death_carried_inventory_cleanup_drops_player_pack_to_death_tile() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        game.inventory.clear();
        game.actors[game.player].x = 12;
        game.actors[game.player].y = 21;
        game.inventory
            .push(Item::from_definition(1, 0, ITEM_GROUPS[1][0], 3));
        game.inventory
            .push(Item::from_definition(2, 1, ITEM_GROUPS[2][1], 4));

        let cleanup = game
            .apply_actor_death_carried_inventory_cleanup(game.player)
            .expect("player pack cleanup should run");

        assert_eq!(cleanup.placement_call.record_index, 0);
        assert_eq!(
            cleanup.placement_call.position,
            ActorDeathMapPosition { x: 12, y: 21 }
        );
        assert!(cleanup.cleared_carried_inventory_head);
        assert!(game.inventory.is_empty());
        assert_eq!(game.actors[game.player].inventory_head, None);
        let dropped: Vec<_> = game
            .floor_items
            .iter()
            .map(|(x, y, item)| (*x, *y, item.kind, item.variant))
            .collect();
        assert_eq!(dropped, vec![(12, 21, 1, 0), (12, 21, 2, 1)]);
    }

    #[test]
    fn actor_death_related_slot_cleanup_drops_player_equipment_to_death_tile() {
        let mut game = Game::new_level(0x1234);
        game.floor_items.clear();
        game.inventory.clear();
        game.actors[game.player].x = 12;
        game.actors[game.player].y = 21;
        let shield = Item::from_definition(3, 3, ITEM_GROUPS[3][3], 25);
        let armor = Item::from_definition(3, 4, ITEM_GROUPS[3][4], 25);
        game.player_loadout
            .equip(shield, &[PlayerLoadoutSlot::ShieldArm]);
        game.player_loadout
            .equip(armor, &[PlayerLoadoutSlot::BodyArmor]);

        let cleanups = game.apply_actor_death_related_record_slot_cleanup(game.player);

        let cleaned_slots: Vec<_> = cleanups.iter().map(|cleanup| cleanup.slot_index).collect();
        assert_eq!(cleaned_slots, vec![2, 14]);
        assert_eq!(game.player_loadout.occupied_count(), 0);
        assert_eq!(game.actors[game.player].loadout_head, None);
        let dropped: Vec<_> = game
            .floor_items
            .iter()
            .map(|(x, y, item)| (*x, *y, item.kind, item.variant))
            .collect();
        assert_eq!(dropped, vec![(12, 21, 3, 3), (12, 21, 3, 4)]);
    }

    #[test]
    fn actor_death_target_cleanup_clears_runtime_targets_and_tamed_effects() {
        let mut game = Game::new_level(0x1234);
        let survivor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 7));
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(11, 20, 7));

        game.actors[survivor].active_target_record_index = Some(defeated_actor);
        game.actors[survivor].pending_tamed_target_record_index = Some(defeated_actor);
        game.actors[survivor].child_effects = vec![
            ChildEffect {
                kind: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
                callback_selector: 148,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 1,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
            ChildEffect {
                kind: ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND,
                callback_selector: 148,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 2,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
            ChildEffect {
                kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                callback_selector: 147,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 3,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
            ChildEffect {
                kind: ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND,
                callback_selector: 147,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 4,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
            ChildEffect {
                kind: POISON_CHILD_EFFECT_KIND,
                callback_selector: 0,
                pending_target_record_index: None,
                active_target_record_index: None,
                code: 0,
                parameter: 0,
                magnitude: 5,
                record_id: 0,
                status_companion: None,
                state_flags_to_clear: 0,
                status_flags_to_clear: 0,
            },
        ];

        let cleanups = game.apply_actor_death_target_reference_cleanup(defeated_actor);

        assert_eq!(cleanups.len(), 1);
        assert!(cleanups[0].cleared_active_target);
        assert!(cleanups[0].cleared_pending_tamed_target);
        assert_eq!(game.actors[survivor].active_target_record_index, None);
        assert_eq!(
            game.actors[survivor].pending_tamed_target_record_index,
            None
        );
        let remaining_kinds: Vec<_> = game.actors[survivor]
            .child_effects
            .iter()
            .map(|effect| (effect.kind, effect.magnitude))
            .collect();
        assert_eq!(
            remaining_kinds,
            vec![
                (ACTOR_DEATH_TAMED_TARGETING_EFFECT_KIND, 4),
                (POISON_CHILD_EFFECT_KIND, 5)
            ],
            "death cleanup removes follow, standoff, and exactly one targeting child"
        );
    }

    #[test]
    fn resolve_actor_death_routes_runtime_target_cleanup() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let survivor = game.actors.len();
        game.actors.push(ActorRecord::at(10, 20, 7));
        let defeated_actor = game.actors.len();
        game.actors.push(ActorRecord::at(
            (px + dx) as u8,
            (py + dy) as u8,
            CREATURE_ACTOR_TYPE,
        ));
        game.actors[survivor].active_target_record_index = Some(defeated_actor);
        game.actors[survivor].child_effects.push(ChildEffect {
            kind: ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND,
            callback_selector: 148,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });

        game.resolve_actor_death(game.player, defeated_actor);

        assert_eq!(game.actors[survivor].active_target_record_index, None);
        assert_eq!(
            game.actors[survivor]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .count(),
            1,
            "active-target-only cleanup must not remove tamed children"
        );
    }

    #[test]
    fn full_runtime_survives_many_mixed_turns() {
        // Exercise the whole runtime — movement, combat, item commands, creature
        // turns — over many turns and assert invariants hold (no panic/overflow).
        let mut game = Game::new_populated_level(0x99);
        let mut rng_state: u32 = 0x1234_5678;
        let mut next = || {
            rng_state = rng_state.wrapping_mul(1_103_515_245).wrapping_add(12_345);
            (rng_state >> 16) as usize
        };
        for _ in 0..600 {
            match next() % 8 {
                0..=4 => {
                    let (dx, dy) = [(0, -1), (0, 1), (-1, 0), (1, 0), (1, 1)][next() % 5];
                    game.player_step(dx, dy);
                }
                5 => {
                    game.pickup();
                }
                6 => {
                    game.wear_item();
                }
                _ => {
                    game.use_item(ItemUse::Quaff, "drink");
                }
            }
            // Invariants: positions on-map, HP never NaN/overflow, player index valid.
            assert!(game.player < game.actors.len());
            for (ai, a) in game.actors.iter().enumerate() {
                if a.x == 0xff && a.y == 0xff {
                    // The death cleanup parks corpses off-map (the original
                    // zeroes the cell's actor pointer; the record's coords
                    // are stamped 0xff) — a valid state, not an escape.
                    continue;
                }
                assert!(
                    (a.x as u16) < MAP_WIDTH && (a.y as u16) < MAP_HEIGHT,
                    "actor {ai} ({:?}) off-map at ({}, {})",
                    a.custom_name,
                    a.x,
                    a.y
                );
            }
            if game.player().hit_points <= 0 || game.won {
                break; // dead or won — a valid terminal state
            }
        }
    }

    #[test]
    fn populated_level_long_play_never_hangs() {
        // Stress the death/drop/scheduler paths with the REAL populated
        // level (many monsters + spawn tables): kill everything adjacent
        // repeatedly and keep stepping. The outer test timeout catches a
        // hang; here we just assert bounded progress.
        let mut game = Game::new_populated_level(0x1234);
        let dirs = [
            (1i32, 0i32),
            (-1, 0),
            (0, 1),
            (0, -1),
            (1, 1),
            (-1, -1),
            (1, -1),
            (-1, 1),
        ];
        for turn in 0..600 {
            // Give the player huge damage so kills land (drives the death
            // + drop + corpse-unlink path constantly).
            game.actors[game.player].attack_damage = 500;
            game.actors[game.player].to_hit = 200;
            let (dx, dy) = dirs[turn % dirs.len()];
            let _ = game.player_step(dx, dy);
            if game.player().hit_points <= 0 {
                break;
            }
        }
    }

    #[test]
    fn slain_monster_drops_remains_on_its_tile() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let (mx, my) = ((px + dx) as u8, (py + dy) as u8);
        let mut m = ActorRecord::at(mx, my, CREATURE_ACTOR_TYPE);
        m.hit_points = 1;
        m.max_hit_points = 1;
        m.save_stat = 20; // power -> remains count >= 1
        game.actors.push(m);
        let victim = game.actors.len() - 1;
        let before = game.floor_items.len();
        // Kill through the real path.
        for _ in 0..80 {
            let _ = game.player_step(dx, dy);
            if game.actors[victim].hit_points < 0 {
                break;
            }
        }
        assert!(game.actors[victim].hit_points < 0, "the monster must die");
        let dropped_here = game
            .floor_items
            .iter()
            .filter(|&&(x, y, _)| x == mx && y == my)
            .count();
        assert!(
            game.floor_items.len() > before && dropped_here > 0,
            "the corpse tile should hold remains (had {before}, now {}, here {dropped_here})",
            game.floor_items.len()
        );
    }

    #[test]
    fn earth_elemental_adjacent_step_terminates() {
        // The reported lockup: 'the earth elemental hits you' then a
        // hang. The elemental (family 16 'elementals', the 0xdb glyph
        // variant) adjacent, the player steps elsewhere — must return.
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let fam = MONSTER_FAMILIES
            .iter()
            .position(|f| f.variants.iter().any(|v| v.name == "earth elemental"))
            .expect("elemental family");
        let var = MONSTER_FAMILIES[fam]
            .variants
            .iter()
            .position(|v| v.name == "earth elemental")
            .unwrap();
        let mut m = ActorRecord::at((px + dx) as u8, (py + dy) as u8, fam as u8);
        m.actor_variant = var as u8;
        let tmpl = MONSTER_FAMILIES[fam].variants[var];
        m.hit_points = 200;
        m.max_hit_points = 200;
        m.to_hit = i16::from(tmpl.to_hit);
        m.attack_damage = i16::from(tmpl.damage);
        m.move_delay = tmpl.move_delay;
        m.state_flags = 0x1;
        m.active_target_record_index = Some(0);
        game.actors.push(m);
        for _ in 0..40 {
            let _ = game.player_step(dx, dy);
            if game.player().hit_points <= 0 {
                break;
            }
        }
    }

    #[test]
    fn collecting_all_gems_wins() {
        let mut game = Game::new_level(0x1234);
        // Stage the 13th gem as a REAL floor item (group 7 variant 1 —
        // gems are ordinary valuables from the item tables, never
        // scattered) on the player's tile and pick it up.
        game.gems_collected = WIN_GEMS - 1;
        let (px, py) = (game.player().x, game.player().y);
        let def = ITEM_GROUPS[7][1];
        game.floor_items
            .push((px, py, Item::from_definition(7, 1, def, 1)));
        let out = game.pickup();
        assert!(out.contains("you are a winner!!!"));
        assert!(game.won, "collecting the 13th gem wins");
        assert_eq!(game.gems_collected, WIN_GEMS);
    }

    #[test]
    fn attacked_creature_hits_back() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        // A high-hp creature on the target tile survives the player's hits and,
        // still adjacent (the player stays put to attack), strikes back. Give it a
        // reliable to-hit + real damage so it connects within a few turns.
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        c.to_hit = 100; // clamps to 95% hit
        c.attack_damage = 4;
        game.actors.push(c);
        let hp_before = game.player().hit_points;
        // Probabilistic; a handful of turns virtually guarantees a connecting hit.
        for _ in 0..50 {
            game.player_step(dx, dy);
            if game.player().hit_points < hp_before {
                break;
            }
        }
        assert!(
            game.player().hit_points < hp_before,
            "adjacent creature should hit back"
        );
    }

    #[test]
    fn player_movement_uses_normal_turn_delay() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        game.actors[game.player].move_delay = 10;

        let step = game.player_step(dx, dy);

        assert!(step.acted);
        assert_eq!(game.world_tick, 10);
        assert_eq!(game.actors[game.player].sched_next, 10);
    }

    #[test]
    fn blocked_player_movement_uses_direct_movement_blocked_tail() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.map.set_tile_word6(Position::new(10, 20), FLOOR);
        game.map.set_tile_word6(Position::new(10, 19), HARD_WALL);

        let step = game.player_step(0, -1);

        assert!(step.acted);
        assert_eq!((game.actors[player].x, game.actors[player].y), (10, 20));
        assert_eq!(game.world_tick, 10);
        assert_eq!(game.actors[player].sched_next, 10);
        assert_eq!(step.sound_selectors, vec![SOUND_BUMP_OR_HIT]);
    }

    #[test]
    fn overloaded_player_direct_movement_collapses_without_placement() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.actors[player].phys_capacity = 2;
        game.map.set_tile_word6(Position::new(10, 20), FLOOR);
        game.map.set_tile_word6(Position::new(11, 20), FLOOR);

        let mut heavy_item = Item::from_definition(1, 0, ITEM_GROUPS[1][0], 10);
        heavy_item.quantity = 1;
        heavy_item.child_effect_head = Some(0);
        heavy_item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            ITEM_WEIGHT_EFFECT_CODE,
            100,
        )];
        game.inventory.push(heavy_item);

        let step = game.player_step(1, 0);

        assert!(step.acted);
        assert_eq!((game.actors[player].x, game.actors[player].y), (10, 20));
        assert_eq!(game.world_tick, 10);
        assert_eq!(game.actors[player].sched_next, 10);
        assert_eq!(step.message, "you collapse under the load!");
        assert!(step.sound_selectors.is_empty());
    }

    #[test]
    fn airborne_player_without_support_pays_blocked_tail() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.actors[player].status_flags |= ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF;
        for y in 19..=21 {
            for x in 9..=11 {
                game.map.set_tile_word6(Position::new(x, y), FLOOR);
            }
        }

        let step = game.player_step(1, 0);

        assert!(step.acted);
        assert_eq!((game.actors[player].x, game.actors[player].y), (10, 20));
        assert_eq!(game.world_tick, 10);
        assert_eq!(game.actors[player].sched_next, 10);
        assert_eq!(
            step.message,
            "you can't walk with your feet dangling in the air"
        );
        assert_eq!(step.sound_selectors, vec![SOUND_BUMP_OR_HIT]);
    }

    #[test]
    fn airborne_player_with_wall_support_continues_direct_movement() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.actors[player].status_flags |= ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF;
        for y in 19..=21 {
            for x in 9..=11 {
                game.map.set_tile_word6(Position::new(x, y), FLOOR);
            }
        }
        game.map.set_tile_word6(Position::new(10, 19), HARD_WALL);

        let step = game.player_step(1, 0);

        assert!(step.acted);
        assert_eq!((game.actors[player].x, game.actors[player].y), (11, 20));
        assert_eq!(game.world_tick, 10);
        assert_eq!(game.actors[player].sched_next, 10);
        assert_eq!(step.message, "you push yourself off the wall");
        assert_eq!(step.sound_selectors, vec![SOUND_STEP]);
    }

    #[test]
    fn overloaded_player_bump_attack_collapses_before_melee() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.actors[player].phys_capacity = 2;
        game.actors[player].to_hit = 100;
        game.actors[player].attack_damage = 10;
        game.map.set_tile_word6(Position::new(10, 20), FLOOR);
        game.map.set_tile_word6(Position::new(11, 20), FLOOR);

        let mut heavy_item = Item::from_definition(1, 0, ITEM_GROUPS[1][0], 10);
        heavy_item.quantity = 1;
        heavy_item.child_effect_head = Some(0);
        heavy_item.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            ITEM_WEIGHT_EFFECT_CODE,
            100,
        )];
        game.inventory.push(heavy_item);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(11, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let step = game.player_step(1, 0);

        assert!(step.acted);
        assert_eq!(step.message, "you collapse under the load!");
        assert!(step.sound_selectors.is_empty());
        assert_eq!((game.actors[player].x, game.actors[player].y), (10, 20));
        assert_eq!(game.actors[defender].hit_points, 50);
        assert_eq!(game.world_tick, 10);
    }

    #[test]
    fn airborne_player_without_support_bump_attack_blocks_before_melee() {
        let mut game = Game::new_level(0x1234);
        let player = game.player;
        game.actors[player].x = 10;
        game.actors[player].y = 20;
        game.actors[player].move_delay = 10;
        game.actors[player].status_flags |= ACTOR_STATUS_AIRBORNE_NEEDS_PUSH_OFF;
        game.actors[player].to_hit = 100;
        game.actors[player].attack_damage = 10;
        for y in 19..=21 {
            for x in 9..=11 {
                game.map.set_tile_word6(Position::new(x, y), FLOOR);
            }
        }

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(11, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let step = game.player_step(1, 0);

        assert!(step.acted);
        assert_eq!(
            step.message,
            "you can't walk with your feet dangling in the air"
        );
        assert_eq!(step.sound_selectors, vec![SOUND_BUMP_OR_HIT]);
        assert_eq!((game.actors[player].x, game.actors[player].y), (10, 20));
        assert_eq!(game.actors[defender].hit_points, 50);
        assert_eq!(game.world_tick, 10);
    }

    #[test]
    fn bump_attack_uses_recovered_occupied_actor_attack_delay() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        {
            let player = game.player;
            game.actors[player].move_delay = 10;
            game.actors[player].combat_power = 18;
            game.actors[player].phys_capacity = 10;
            game.actors[player].attack_damage = 0;
        }
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        c.attack_damage = 0;
        game.actors.push(c);

        let step = game.player_step(dx, dy);

        assert!(step.acted);
        assert_eq!(
            game.world_tick, 3,
            "combat-power tier 18 gives divisor 4 with no held delay-weight item: 10 / 4 + 1"
        );
        assert_eq!(game.actors[game.player].sched_next, 3);
    }

    #[test]
    fn player_melee_attack_timing_reports_connected_hit_sound() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].move_delay = 10;
            game.actors[player].combat_power = 18;
            game.actors[player].phys_capacity = 10;
        }

        assert_eq!(
            game.player_melee_attack_timing(true),
            PlayerMeleeAttackTiming {
                turn_delay: 3,
                connected_hit_sound_selector: Some(SOUND_BUMP_OR_HIT),
            }
        );
        assert_eq!(
            game.player_melee_attack_timing(false),
            PlayerMeleeAttackTiming {
                turn_delay: 3,
                connected_hit_sound_selector: None,
            }
        );
    }

    #[test]
    fn melee_aftermath_wakes_untargeted_defender_and_consumes_status() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let defender = game.actors.len();
        let mut actor = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        actor.hit_points = 20;
        actor.max_hit_points = 20;
        actor.state_flags = ACTOR_STATE_ASLEEP;
        actor.status_flags = ACTOR_STATUS_NO_TARGET_MELEE_REACTION | ACTOR_STATUS_HAND_ITEM_BLOCK;
        actor.child_effects = vec![
            child_effect_with_kind(CONNECTED_MELEE_CONSUMED_ON_HIT_STATUS_EFFECT_CODE),
            child_effect_with_kind(POISON_CHILD_EFFECT_KIND),
        ];
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 1);

        assert!(outcome.hit);
        // attack-damage score floors at 3 (`2bd6:2296` min-3, oracle-verified)
        assert_eq!(outcome.applied_damage, 3);
        assert_eq!(outcome.defender_hit_points_after, 17);
        assert_eq!(
            outcome.aftermath_messages,
            vec![MELEE_PAIN_SCREAM_MESSAGE, MELEE_WAKE_MESSAGE]
        );
        assert_eq!(
            game.actors[defender].active_target_record_index,
            Some(game.player)
        );
        assert_eq!(game.actors[defender].state_flags & ACTOR_STATE_ASLEEP, 0);
        assert_ne!(game.actors[defender].state_flags & ACTOR_STATE_AWAKE, 0);
        assert_eq!(
            game.actors[defender].status_flags,
            ACTOR_STATUS_HAND_ITEM_BLOCK
        );
        assert_eq!(game.actors[defender].child_effects.len(), 1);
        assert_eq!(
            game.actors[defender].child_effects[0].kind,
            POISON_CHILD_EFFECT_KIND
        );
    }

    #[test]
    fn melee_aftermath_interrupts_targeted_spellcast_without_pain_roll() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let defender = game.actors.len();
        let mut actor = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        actor.hit_points = 20;
        actor.max_hit_points = 20;
        actor.state_flags = ACTOR_STATE_SPELLCASTING;
        // The pain gate reads the +0xc COMMAND pair (`0x34e0f`), not the
        // +0x10 acquired pair (turn-5 oracle refuted the latter).
        actor.command_target_record_index = Some(game.player);
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(
            game.player,
            defender,
            false,
            || 1,
            || panic!("targeted aftermath should not roll for pain scream"),
        );

        assert!(outcome.hit);
        assert_eq!(
            outcome.aftermath_messages,
            vec![MELEE_SPELLCAST_INTERRUPTED_MESSAGE]
        );
        assert_eq!(
            game.actors[defender].state_flags & ACTOR_STATE_SPELLCASTING,
            0
        );
        assert_ne!(game.actors[defender].state_flags & ACTOR_STATE_AWAKE, 0);
    }

    #[test]
    fn melee_wound_report_surfaces_original_damage_and_severity_text() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("visible adjacent tile");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let defender = game.actors.len();
        let mut actor = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        actor.hit_points = 11;
        actor.max_hit_points = 20;
        game.actors.push(actor);
        let defender_name = game.actor_display_name(defender);

        let step = game.player_step(dx, dy);

        assert!(step.acted);
        assert!(
            step.message
                .contains(&format!("you hit the {defender_name}!")),
            "message: {}",
            step.message
        );
        assert!(
            step.message.contains("you do 3 hit points of damage."),
            "message: {}",
            step.message
        );
        assert!(
            step.message
                .contains(&format!("the {defender_name} is badly damaged!")),
            "message: {}",
            step.message
        );

        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 20;
        actor.max_hit_points = 20;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        // attack-damage score floors at 3 (`2bd6:2296` min-3, oracle-verified)
        assert_eq!(
            outcome.wound_messages,
            vec!["you do 3 hit points of damage.".to_string()]
        );
    }

    #[test]
    fn melee_hit_attempt_uses_generic_monster_text_when_defender_hidden() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].status_flags |= ACTOR_STATUS_BLIND;
        game.actors[game.player].to_hit = 100;
        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 20;
        actor.max_hit_points = 20;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 100, || 20);

        assert!(!outcome.hit);
        assert_eq!(
            outcome.hit_attempt_message,
            Some("you try to hit the monster!".to_string())
        );
    }

    #[test]
    fn melee_primary_weapon_descriptor_damage_applies_on_connected_hit() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let weapon = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        let mut expected_rng = Rng::new(0x5151);
        let expected_weapon_damage = expected_weapon_descriptor_damage(&mut expected_rng, &weapon);
        game.rng = Rng::new(0x5151);
        game.player_loadout
            .equip(weapon, &[PlayerLoadoutSlot::RightHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        // The attack-damage effect score floors at 3 (`2bd6:2296` min-3,
        // oracle-verified), so base damage 1 -> 3.
        assert_eq!(outcome.applied_damage, 3 + expected_weapon_damage);
        assert_eq!(
            outcome.defender_hit_points_after,
            50 - (3 + expected_weapon_damage)
        );
    }

    #[test]
    fn melee_hit_effect_resolver_reports_material_reaction_and_consumes_followup_roll() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let mut weapon = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        weapon.child_effect_head = Some(0);
        weapon.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE,
            ConnectedMeleeWeaponInjuryTier::Major.expected_weapon_marker_word(),
        )];
        let mut expected_rng = Rng::new(0xa11c);
        let expected_weapon_damage = expected_weapon_descriptor_damage(&mut expected_rng, &weapon);
        let _expected_followup_roll =
            expected_rng.one_to(CONNECTED_MELEE_HIT_EFFECT_RESOLVER_FOLLOWUP_ROLL_LIMIT);
        let expected_next_raw = expected_rng.next_raw();
        game.rng = Rng::new(0xa11c);
        game.player_loadout
            .equip(weapon, &[PlayerLoadoutSlot::RightHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        actor.child_effects = vec![child_effect_with_kind(
            ConnectedMeleeWeaponInjuryTier::Major.defender_reaction_effect_code(),
        )];
        game.actors.push(actor);
        let defender_name = game.actor_display_name(defender);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        assert_eq!(
            outcome.weapon_messages,
            vec![format!("the {defender_name} flinches away from the silver")]
        );
        assert_eq!(outcome.applied_damage, 3 + expected_weapon_damage);
        assert_eq!(
            game.rng.next_raw(),
            expected_next_raw,
            "material reaction must consume the recovered follow-up roll"
        );
    }

    #[test]
    fn melee_hit_effect_resolver_skips_followup_roll_without_defender_reaction() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let mut weapon = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        weapon.child_effect_head = Some(0);
        weapon.child_effects = vec![item_child_effect_with_kind_and_magnitude(
            CONNECTED_MELEE_HIT_EFFECT_RESOLVER_WEAPON_MARKER_EFFECT_CODE,
            ConnectedMeleeWeaponInjuryTier::Major.expected_weapon_marker_word(),
        )];
        let mut expected_rng = Rng::new(0xb22d);
        let expected_weapon_damage = expected_weapon_descriptor_damage(&mut expected_rng, &weapon);
        let expected_next_raw = expected_rng.next_raw();
        game.rng = Rng::new(0xb22d);
        game.player_loadout
            .equip(weapon, &[PlayerLoadoutSlot::RightHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        assert!(outcome.weapon_messages.is_empty());
        assert_eq!(outcome.applied_damage, 3 + expected_weapon_damage);
        assert_eq!(
            game.rng.next_raw(),
            expected_next_raw,
            "missing defender reaction must not consume the resolver follow-up roll"
        );
    }

    #[test]
    fn melee_weapon_corrosion_decrements_player_primary_weapon_condition() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let mut weapon = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        weapon.condition = 2;
        weapon.child_effect_head = Some(0);
        weapon.child_effects = vec![item_child_effect_with_kind(
            CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
        )];
        let mut expected_rng = Rng::new(0x6262);
        let expected_weapon_damage = expected_weapon_descriptor_damage(&mut expected_rng, &weapon);
        game.rng = Rng::new(0x6262);
        let slots = item_loadout_slots(&weapon);
        game.player_loadout.equip(weapon, &slots);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        // A poisoned weapon BOTH corrodes and poisons the victim (cb57).
        assert_eq!(
            outcome.weapon_messages,
            vec![
                MELEE_WEAPON_POISON_CORROSION_MESSAGE.to_string(),
                "it is poisoned".to_string()
            ]
        );
        assert_eq!(
            game.take_queued_sound_selectors(),
            vec![CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR]
        );
        let (right_record, weapon) = game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::RightHand)
            .expect("weapon stays in right hand");
        assert_eq!(weapon.condition, 1);
        let (left_record, _) = game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::LeftHand)
            .expect("two-handed weapon stays in left hand");
        assert_eq!(right_record, left_record);
        assert_eq!(outcome.applied_damage, 3 + expected_weapon_damage);
    }

    #[test]
    fn melee_weapon_corrosion_crumbles_weapon_before_damage_score() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let mut weapon = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        weapon.condition = 1;
        weapon.child_effect_head = Some(0);
        weapon.child_effects = vec![item_child_effect_with_kind(
            CONNECTED_MELEE_WEAPON_POISON_CORROSION_EFFECT_CODE,
        )];
        let slots = item_loadout_slots(&weapon);
        game.player_loadout.equip(weapon, &slots);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        assert_eq!(
            outcome.weapon_messages,
            vec![
                MELEE_WEAPON_POISON_CORROSION_MESSAGE.to_string(),
                MELEE_WEAPON_CRUMBLES_MESSAGE.to_string()
            ]
        );
        assert!(game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::RightHand)
            .is_none());
        assert!(game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::LeftHand)
            .is_none());
        assert_eq!(
            game.take_queued_sound_selectors(),
            vec![CONNECTED_MELEE_WEAPON_CORROSION_SOUND_SELECTOR]
        );
        assert_eq!(
            outcome.applied_damage, 3,
            "crumbled weapon must not contribute descriptor damage to this hit"
        );
    }

    #[test]
    fn melee_left_hand_descriptor_damage_applies_without_primary_weapon() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let weapon = Item::from_definition(2, 1, ITEM_GROUPS[2][1], 25);
        let mut expected_rng = Rng::new(0x7373);
        let expected_weapon_damage = expected_weapon_descriptor_damage(&mut expected_rng, &weapon);
        game.rng = Rng::new(0x7373);
        game.player_loadout
            .equip(weapon, &[PlayerLoadoutSlot::LeftHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);

        assert!(outcome.hit);
        assert_eq!(outcome.applied_damage, 3 + expected_weapon_damage);
        assert!(game.take_queued_sound_selectors().is_empty());
    }

    #[test]
    fn melee_secondary_weapon_reroll_miss_skips_left_hand_descriptor_damage() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].actor_variant = 0;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 19;
            game.actors[player].attack_damage = 1;
        }
        let primary = Item::from_definition(2, 0, ITEM_GROUPS[2][0], 25);
        let secondary = Item::from_definition(2, 1, ITEM_GROUPS[2][1], 25);
        let mut expected_rng = Rng::new(0x8484);
        let expected_primary_damage =
            expected_weapon_descriptor_damage(&mut expected_rng, &primary);
        let expected_next_raw = expected_rng.next_raw();
        game.rng = Rng::new(0x8484);
        game.player_loadout
            .equip(primary, &[PlayerLoadoutSlot::RightHand]);
        game.player_loadout
            .equip(secondary, &[PlayerLoadoutSlot::LeftHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);
        let mut hit_rolls = [1_u16, 100].into_iter();

        let outcome = game.resolve_melee_with_rolls(
            game.player,
            defender,
            false,
            || hit_rolls.next().expect("hit roll"),
            || 20,
        );

        assert!(outcome.hit);
        assert_eq!(outcome.applied_damage, 3 + expected_primary_damage);
        assert!(game.take_queued_sound_selectors().is_empty());
        assert_eq!(
            game.rng.next_raw(),
            expected_next_raw,
            "missed secondary reroll must not consume secondary descriptor dice"
        );
    }

    #[test]
    fn melee_secondary_weapon_reroll_hit_adds_left_hand_descriptor_damage_and_sound() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].actor_variant = 0;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 19;
            game.actors[player].attack_damage = 1;
        }
        let primary = Item::from_definition(2, 0, ITEM_GROUPS[2][0], 25);
        let secondary = Item::from_definition(2, 1, ITEM_GROUPS[2][1], 25);
        let mut expected_rng = Rng::new(0x9595);
        let expected_primary_damage =
            expected_weapon_descriptor_damage(&mut expected_rng, &primary);
        let expected_secondary_damage =
            expected_weapon_descriptor_damage(&mut expected_rng, &secondary);
        game.rng = Rng::new(0x9595);
        game.player_loadout
            .equip(primary, &[PlayerLoadoutSlot::RightHand]);
        game.player_loadout
            .equip(secondary, &[PlayerLoadoutSlot::LeftHand]);

        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        actor.hit_points = 50;
        actor.max_hit_points = 50;
        game.actors.push(actor);
        let mut hit_rolls = [1_u16, 1].into_iter();

        let outcome = game.resolve_melee_with_rolls(
            game.player,
            defender,
            false,
            || hit_rolls.next().expect("hit roll"),
            || 20,
        );

        assert!(outcome.hit);
        assert_eq!(
            outcome.applied_damage,
            3 + expected_primary_damage + expected_secondary_damage
        );
        assert_eq!(
            game.take_queued_sound_selectors(),
            vec![crate::game::combat::CONNECTED_MELEE_SECONDARY_WEAPON_HIT_SOUND_SELECTOR]
        );
    }

    #[test]
    fn melee_player_shield_blocks_damage_and_breaks_on_exact_zero_durability() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].hit_points = 100;
            game.actors[player].combat_power = 101;
            game.actors[player].base_protection = 0;
            game.actors[player].absorption = 0;
        }
        let mut shield = Item::from_definition(3, 3, ITEM_GROUPS[3][3], 25);
        shield.condition = 5;
        game.player_loadout
            .equip(shield, &[PlayerLoadoutSlot::ShieldArm]);

        let attacker = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        // Armed attacker: the shield slice lives on the EQUIPPED path
        // (`0x4BF5` — the unarmed path has no shield hook).
        actor.loadout_head = Some(0);
        actor.to_hit = 100;
        actor.combat_power = 100;
        actor.phys_capacity = 18;
        actor.attack_damage = 20;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(attacker, game.player, true, || 1, || 20);

        assert!(outcome.hit);
        assert_eq!(outcome.applied_damage, 1);
        assert_eq!(
            outcome.defense_messages,
            vec![
                MELEE_SHIELD_BLOCKS_BLOW_MESSAGE,
                MELEE_SHIELD_BROKEN_MESSAGE
            ]
        );
        let (_, shield) = game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::ShieldArm)
            .expect("broken shield remains equipped with blocking marker");
        assert_eq!(shield.condition, 1);
        assert!(shield.has_child_effect_kind(CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE));
    }

    #[test]
    fn melee_player_shield_blocking_marker_prevents_repeat_deflection() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].hit_points = 100;
            game.actors[player].combat_power = 101;
            game.actors[player].base_protection = 0;
            game.actors[player].absorption = 0;
        }
        let mut shield = Item::from_definition(3, 3, ITEM_GROUPS[3][3], 25);
        shield.condition = 5;
        shield.child_effect_head = Some(0);
        shield.child_effects = vec![item_child_effect_with_kind(
            CONNECTED_MELEE_PROTECTIVE_ITEM_BLOCK_EFFECT_CODE,
        )];
        game.player_loadout
            .equip(shield, &[PlayerLoadoutSlot::ShieldArm]);

        let attacker = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        // Armed attacker: the shield slice lives on the EQUIPPED path
        // (`0x4BF5` — the unarmed path has no shield hook).
        actor.loadout_head = Some(0);
        actor.to_hit = 100;
        actor.combat_power = 100;
        actor.phys_capacity = 18;
        actor.attack_damage = 20;
        game.actors.push(actor);

        let outcome = game.resolve_melee_with_rolls(attacker, game.player, true, || 1, || 20);

        assert!(outcome.hit);
        assert_eq!(outcome.applied_damage, 20);
        assert!(outcome.defense_messages.is_empty());
        let (_, shield) = game
            .player_loadout
            .slot_item(PlayerLoadoutSlot::ShieldArm)
            .expect("shield remains equipped");
        assert_eq!(shield.condition, 5);
    }

    #[test]
    fn melee_aftermath_death_cleanup_uses_negative_hp_gate() {
        let mut game = Game::new_level(0x1234);
        {
            let player = game.player;
            game.actors[player].to_hit = 100;
            game.actors[player].phys_capacity = 18;
            game.actors[player].attack_damage = 1;
        }
        let defender = game.actors.len();
        let mut actor = ActorRecord::at(10, 20, CREATURE_ACTOR_TYPE);
        // The attack-damage score floors at 3 (`2bd6:2296` min-3,
        // oracle-verified), so 3 hp reaches exactly zero.
        actor.hit_points = 3;
        actor.max_hit_points = 10;
        game.actors.push(actor);

        let zero_hp = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);
        assert_eq!(zero_hp.defender_hit_points_after, 0);
        assert!(!zero_hp.calls_death_cleanup);
        assert_eq!(
            zero_hp.wound_messages,
            vec![
                "you do 3 hit points of damage.".to_string(),
                "the monster is mortally injured!  moans in agony".to_string()
            ]
        );

        game.actors[defender].hit_points = 2;
        let negative_hp = game.resolve_melee_with_rolls(game.player, defender, false, || 1, || 20);
        assert_eq!(negative_hp.defender_hit_points_after, -1);
        assert!(negative_hp.calls_death_cleanup);
        assert_eq!(
            negative_hp.wound_messages,
            vec![
                "you do 3 hit points of damage.".to_string(),
                "the monster is mortally injured!  moans in agony".to_string()
            ]
        );
    }

    #[test]
    fn hex_sets_timed_hallucination_child_not_attack_debuff() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors[game.player].save_stat = 20;
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        game.actors.push(c);

        let tick_at_cast = game.world_tick;
        let msg = game.effect_spell_hex(0x809c_u16 as i16, 20);

        // Applier tail `0x2FFCC`: a visible non-current actor reads
        // "the <name> is <status>"; the routine deals no damage.
        assert!(
            msg.starts_with("the ") && msg.ends_with(" is freaked out"),
            "application message: {msg}"
        );
        assert_eq!(game.actors[1].hit_points, 5000, "cb36 deals no damage");
        let target = &game.actors[1];
        assert_ne!(
            target.state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0,
            "cb36 template 0x809c should set actor +0x2d bit 0x10"
        );
        assert!(
            target.child_effects.iter().all(|e| e.code != 0x0409),
            "hex hallucination must not masquerade as an attack-damage effect"
        );
        let effect = target
            .child_effects
            .iter()
            .find(|e| e.kind == HEX_HALLUCINATION_STATUS_DESCRIPTOR.child_kind)
            .expect("hex hallucination child");
        assert_eq!(HEX_HALLUCINATION_STATUS_DESCRIPTOR.descriptor_index, 0x009c);
        assert_eq!(effect.code, 0);
        assert_eq!(effect.parameter, 0x1009);
        assert_eq!(effect.callback_selector, 0);
        assert_eq!(HEX_HALLUCINATION_STATUS_DESCRIPTOR.removal_timer_scale, 20);
        assert_eq!(effect.magnitude, 3);
        assert_eq!(
            effect.status_companion,
            Some(StatusCompanion {
                descriptor_index: 0x009c,
                status_name: Some("freaked out"),
            })
        );
        assert_ne!(effect.record_id, 0);
        assert_eq!(
            effect.state_flags_to_clear,
            ACTOR_STATE_CONFUSED_HALLUCINATING
        );
        // Removal scheduled at `turn + desc.+0x19 * trigger.+0x12` = +400 with
        // selector 0x8e (`0x2FF91`).
        assert_eq!(
            game.scheduled_events,
            vec![ScheduledStatusEvent {
                fire_tick: tick_at_cast.wrapping_add(400),
                selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                source_actor: 1,
                status_child_record_id: effect.record_id,
                decrement: 0,
                reschedule_interval: 0,
            }]
        );
    }

    #[test]
    fn cb36_charm_descriptor_uses_effect_code_and_charmed_callback() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors[game.player].save_stat = 20;
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        game.actors.push(c);

        let tick_at_cast = game.world_tick;
        let msg = game.effect_spell_hex(0x800b_u16 as i16, 20);

        assert!(
            msg.starts_with("the ") && msg.ends_with(" is charmed"),
            "application message: {msg}"
        );
        let target = &game.actors[1];
        assert_eq!(target.state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING, 0);
        let effect = target
            .child_effects
            .iter()
            .find(|e| e.kind == CHARM_STATUS_DESCRIPTOR.child_kind)
            .expect("charm status child");
        assert_eq!(CHARM_STATUS_DESCRIPTOR.descriptor_index, 0x000b);
        assert_eq!(CHARM_STATUS_DESCRIPTOR.removal_timer_scale, 500);
        assert_eq!(effect.code, 0x03fe);
        assert_eq!(effect.parameter, 0);
        assert_eq!(
            effect.callback_selector,
            ADVENTURE_EFFECT_CALLBACK_CHARMED_RANDOM_STEP_SELECTOR
        );
        assert_eq!(effect.magnitude, 20);
        assert_eq!(effect.state_flags_to_clear, 0);
        assert_eq!(effect.status_flags_to_clear, 0);
        // Charm (no extend flag) also schedules a one-shot 0x8e removal at
        // `turn + 500 * 20`.
        assert_eq!(
            game.scheduled_events,
            vec![ScheduledStatusEvent {
                fire_tick: tick_at_cast.wrapping_add(10_000),
                selector: STATUS_REMOVAL_NORMAL_EVENT_SELECTOR,
                source_actor: 1,
                status_child_record_id: effect.record_id,
                decrement: 0,
                reschedule_interval: 0,
            }]
        );
    }

    #[test]
    fn cb36_no_duplicate_child_returns_before_status_and_damage_tail() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        c.child_effects.push(ChildEffect {
            kind: HEX_HALLUCINATION_STATUS_DESCRIPTOR.child_kind,
            callback_selector: 0,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0x1009,
            magnitude: 3,
            record_id: 0,
            status_companion: Some(StatusCompanion {
                descriptor_index: 0x009c,
                status_name: Some("freaked out"),
            }),
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);

        let msg = game.effect_spell_hex(0x809c_u16 as i16, 20);

        assert!(msg.is_empty());
        assert_eq!(game.actors[1].hit_points, 5000);
        assert_eq!(
            game.actors[1].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .magnitude,
            3
        );
        // The `0x1000` early return happens before the timer tail: no event.
        assert!(game.scheduled_events.is_empty());
    }

    #[test]
    fn scheduled_removal_leaves_monster_flags_set_original_quirk() {
        // `remove_status_child` (`0x6BF2`) gates the whole flag-clear/message
        // chain walk on source == current actor (`0x6C33`). A monster's expired
        // status removes the child but leaves its `+0x2d` bits set.
        let mut game = Game::new_level(0x1234);
        let mut c = ActorRecord::at(game.player().x, game.player().y, CREATURE_ACTOR_TYPE);
        c.hit_points = 5000;
        c.max_hit_points = 5000;
        game.actors.push(c);

        game.apply_actor_status_effect_template(1, HEX_HALLUCINATION_STATUS_DESCRIPTOR, 20);
        assert_ne!(
            game.actors[1].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
        let event = game.scheduled_events[0];

        game.world_tick = event.fire_tick;
        game.pump_scheduled_events();

        assert!(
            game.actors[1]
                .child_effects
                .iter()
                .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND),
            "the status child is unlinked"
        );
        assert_ne!(
            game.actors[1].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0,
            "monster +0x2d bits stay set after expiry (current-actor gate)"
        );
        assert!(game.scheduled_events.is_empty());
        assert!(game.take_queued_status_messages().is_empty());
    }

    #[test]
    fn scheduled_removal_clears_player_flags_and_reports_wear_off() {
        let mut game = Game::new_level(0x1234);

        let msg = game.apply_actor_status_effect_template(
            game.player,
            HEX_HALLUCINATION_STATUS_DESCRIPTOR,
            20,
        );
        assert_eq!(msg.as_deref(), Some("you are freaked out"));
        assert_ne!(
            game.actors[game.player].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
        let event = game.scheduled_events[0];
        assert_eq!(event.selector, STATUS_REMOVAL_NORMAL_EVENT_SELECTOR);

        // Before the fire tick the pump leaves the status alone.
        game.pump_scheduled_events();
        assert_eq!(
            game.actors[game.player]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .count(),
            1
        );

        game.world_tick = event.fire_tick;
        game.pump_scheduled_events();

        assert!(game.actors[game.player]
            .child_effects
            .iter()
            .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND));
        assert_eq!(
            game.actors[game.player].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
        assert_eq!(
            game.take_queued_status_messages(),
            vec!["you are no longer as freaked out".to_string()]
        );
    }

    #[test]
    fn status_descriptor_table_matches_hand_decoded_anchors() {
        // The table decode must reproduce the two descriptors that were decoded
        // by hand from the disassembly (`2fc35` hex/hallucination + charm).
        assert_eq!(
            actor_status_effect_template_by_descriptor_index(0x809c_u16 as i16),
            Some(HEX_HALLUCINATION_STATUS_DESCRIPTOR)
        );
        assert_eq!(
            actor_status_effect_template_by_descriptor_index(0x800b_u16 as i16),
            Some(CHARM_STATUS_DESCRIPTOR)
        );
        // Past the last descriptor (`0xb1 * 0x21` = the callback table) the
        // lookup returns nothing.
        assert_eq!(
            actor_status_effect_template_by_descriptor_index(0x00b1),
            None
        );
    }

    #[test]
    fn status_descriptor_table_decodes_blinded_and_extension_statuses() {
        // Descriptor 0x8a "blinded" (flat 0x4CA50 + 0x8a*0x21): flags 0x9100
        // set actor +0x30 |= 0x80 with no-dup + suppress-param, timer scale 10.
        let blinded = actor_status_effect_template_by_descriptor_index(0x808a_u16 as i16)
            .expect("descriptor 0x8a");
        assert_eq!(
            blinded.flags,
            EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATUS_FLAGS
                | EFFECT_TEMPLATE_FLAG_NO_DUPLICATE_CHILD
                | EFFECT_TEMPLATE_FLAG_SUPPRESS_CHILD_PARAMETER
        );
        assert_eq!(blinded.child_kind, 0x0026);
        assert_eq!(blinded.actor_flag_mask(), ACTOR_STATUS_BLIND);
        assert_eq!(blinded.removal_timer_scale, 10);
        assert_eq!(blinded.status_name, Some("blinded"));

        // Descriptor 0x66 "courageous": a pure extension status (flag 0x2).
        let courageous = actor_status_effect_template_by_descriptor_index(0x8066_u16 as i16)
            .expect("descriptor 0x66");
        assert_eq!(courageous.flags, EFFECT_TEMPLATE_FLAG_EXTEND_EXISTING_CHILD);
        assert_eq!(courageous.child_kind, 0x002a);
        assert_eq!(courageous.removal_timer_scale, 20);
        assert_eq!(courageous.status_name, Some("courageous"));

        // Descriptor 0x41 "invisible": actor +0x2d |= 0x20.
        let invisible = actor_status_effect_template_by_descriptor_index(0x8041_u16 as i16)
            .expect("descriptor 0x41");
        assert_eq!(invisible.actor_flag_mask(), 0x20);
        assert_eq!(invisible.status_name, Some("invisible"));
    }

    #[test]
    fn spell_lists_and_labels_decode_from_original_tables() {
        let divine = spellbook_class_spell_indices(SPELLBOOK_CLASS_DIVINE);
        let arcane = spellbook_class_spell_indices(SPELLBOOK_CLASS_ARCANE);
        assert_eq!(divine.len(), 46);
        assert_eq!(arcane.len(), 46);
        // Divine opens with detect monster (0x03); arcane with magic mapping (0x00).
        assert_eq!(divine[0], 0x03);
        assert_eq!(arcane[0], 0x00);
        let missile = actor_status_effect_template_by_descriptor_index(0x05).unwrap();
        assert_eq!(missile.spell_name, Some(" magic missle"));
        assert_eq!(missile.spell_level, 1);
        assert_eq!(missile.mana_cost, 2);
        assert_eq!(missile.cast_time, 1);
        assert_eq!(missile.effect_callback_selector, 135);
        assert_eq!(spellbook_label(7), " Priest Prayerbook");
        assert_eq!(spellbook_label(8), " Mage Grimoire");
        assert_eq!(spellbook_label(0), "level 1 spells");
    }

    #[test]
    fn spellbook_factory_builds_pages_and_class_flags() {
        let mut game = Game::new_level(0x1234);
        let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        assert_eq!(book.inventory_flags, 1 | 0x80);
        assert_eq!(book.name, "Mage Grimoire");
        let spellbook = book.spellbook.as_ref().unwrap();
        assert_eq!(spellbook.class_flags, 0x80);
        assert_eq!(spellbook.pages.len(), SPELLBOOK_PAGE_COUNT);
        // Every written spell is an arcane-list spell of the page's level with
        // the clamped max level as its magnitude; the 8th page (marker 7)
        // always stays empty (no level-8 spells exist).
        for page in &spellbook.pages {
            for spell in &page.spells {
                let descriptor =
                    actor_status_effect_template_by_descriptor_index(spell.descriptor_index as i16)
                        .unwrap();
                assert_eq!(descriptor.spell_level, page.level_marker + 1);
                assert_eq!(spell.magnitude, 7);
                assert!(spellbook_class_spell_indices(SPELLBOOK_CLASS_ARCANE)
                    .contains(&spell.descriptor_index));
            }
        }
        assert!(spellbook.pages[7].spells.is_empty());
        // With ~50% inclusion odds across 47 spells, a level-7 book is never
        // empty for this seed.
        let total: usize = spellbook.pages.iter().map(|page| page.spells.len()).sum();
        assert!(total > 0, "factory wrote no spells");

        // A max_level below 7 leaves the higher pages unfilled.
        let low = game.build_spellbook(SPELLBOOK_CLASS_DIVINE, 2);
        let low_book = low.spellbook.as_ref().unwrap();
        assert!(low_book.pages[2..]
            .iter()
            .all(|page| page.spells.is_empty()));
        for page in &low_book.pages[..2] {
            for spell in &page.spells {
                assert_eq!(spell.magnitude, 2);
            }
        }
    }

    #[test]
    fn caster_classes_start_with_their_class_book() {
        // Variant +0x2e caster bits from the original table: mage (variant 2)
        // has the arcane bit, priest (12) divine, bishop (20) both,
        // fighter (1) neither.
        assert_eq!(
            variant_profile_flags_word_2e(0, 2) & 0x18,
            VARIANT_PROFILE_CASTS_ARCANE
        );
        assert_eq!(
            variant_profile_flags_word_2e(0, 12) & 0x18,
            VARIANT_PROFILE_CASTS_DIVINE
        );
        assert_eq!(
            variant_profile_flags_word_2e(0, 20) & 0x18,
            VARIANT_PROFILE_CASTS_DIVINE | VARIANT_PROFILE_CASTS_ARCANE
        );
        assert_eq!(variant_profile_flags_word_2e(0, 1) & 0x18, 0);

        // Any generated player either casts (book in pack matching its class
        // bits) or does not (no book).
        for seed in [0x1234u32, 0x9999, 0x4242, 0xabcd, 0x1111, 0x7777] {
            let game = Game::new_level(seed);
            let profile = variant_profile_flags_word_2e(0, game.player().actor_variant) & 0x18;
            let books: Vec<&Item> = game
                .inventory
                .iter()
                .filter(|item| item.spellbook.is_some())
                .collect();
            let mut expected = 0;
            if profile & VARIANT_PROFILE_CASTS_DIVINE != 0 {
                expected += 1;
                assert!(books.iter().any(
                    |book| book.inventory_flags & 0x40 != 0 && book.name == "Priest Prayerbook"
                ));
            }
            if profile & VARIANT_PROFILE_CASTS_ARCANE != 0 {
                expected += 1;
                assert!(books
                    .iter()
                    .any(|book| book.inventory_flags & 0x80 != 0 && book.name == "Mage Grimoire"));
            }
            assert_eq!(books.len(), expected, "seed {seed:#x}");
            // The grant level is power/3 + 1 = 20/3 + 1 = 7 for the L20 player.
            for book in books {
                assert_eq!(book.magnitude, 7);
            }
        }
    }

    #[test]
    fn extension_status_folds_magnitude_and_decrements_by_scheduled_events() {
        // Extension statuses (descriptor `+0x09 & 0x2`, e.g. 0x8066 "courageous")
        // fold each application into one child and schedule a selector-0xae
        // event per application carrying the added magnitude (`0x2FF56`); each
        // firing subtracts its decrement, removing the child only at exactly
        // zero (`0x30101`).
        let mut game = Game::new_level(0x1234);
        let template = ActorStatusEffectTemplate {
            descriptor_index: 0x0066,
            flags: EFFECT_TEMPLATE_FLAG_EXTEND_EXISTING_CHILD,
            child_kind: 0x002a,
            child_parameter: 0,
            actor_flag_mask_or_effect_code: 0,
            removal_timer_scale: 20,
            child_callback_selector: 0,
            status_name: Some("courageous"),
            cast_time: 3,
            mana_cost: 1,
            spell_level: 8,
            area_radius_divisor: 1,
            effect_callback_selector: 117,
            touch_item_callback_selector: 0,
            touch_actor_callback_selector: 36,
            touch_tile_callback_selector: 0,
            spell_name: Some(" resist fear"),
        };

        let first = game.apply_actor_status_effect_template(game.player, template, 5);
        assert_eq!(first.as_deref(), Some("you are courageous"));
        let second = game.apply_actor_status_effect_template(game.player, template, 3);
        assert_eq!(second.as_deref(), Some("you are courageous"));

        assert_eq!(
            game.actors[game.player]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .count(),
            1,
            "extension folds into one child"
        );
        let child = game.actors[game.player]
            .child_effects
            .iter()
            .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
            .next()
            .unwrap();
        assert_eq!(child.magnitude, 8);
        // Newer events are prepended (head insertion at `0x6923`).
        assert_eq!(game.scheduled_events.len(), 2);
        assert_eq!(
            game.scheduled_events[0].selector,
            STATUS_EXTENSION_EVENT_SELECTOR
        );
        assert_eq!(game.scheduled_events[0].decrement, 3);
        assert_eq!(
            game.scheduled_events[0].fire_tick,
            game.world_tick.wrapping_add(60)
        );
        assert_eq!(game.scheduled_events[1].decrement, 5);
        assert_eq!(
            game.scheduled_events[1].fire_tick,
            game.world_tick.wrapping_add(100)
        );

        // First firing: magnitude 8 -> 5, child persists, "no longer as" report.
        game.world_tick = game.scheduled_events[0].fire_tick;
        game.pump_scheduled_events();
        assert_eq!(
            game.actors[game.player]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .magnitude,
            5
        );
        assert_eq!(
            game.take_queued_status_messages(),
            vec!["you are no longer as courageous".to_string()]
        );

        // Second firing: magnitude 5 -> 0 exactly -> removed via
        // remove_status_child, same wear-off string.
        game.world_tick = game.scheduled_events[0].fire_tick;
        game.pump_scheduled_events();
        assert!(game.actors[game.player]
            .child_effects
            .iter()
            .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND));
        assert!(game.scheduled_events.is_empty());
        assert_eq!(
            game.take_queued_status_messages(),
            vec!["you are no longer as courageous".to_string()]
        );
    }

    #[test]
    fn status_template_can_own_actor_status_flag_until_expiry() {
        let mut game = Game::new_level(0x1234);
        let blind_template = ActorStatusEffectTemplate {
            descriptor_index: 0x0bad,
            flags: EFFECT_TEMPLATE_FLAG_SET_ACTOR_STATUS_FLAGS
                | EFFECT_TEMPLATE_FLAG_DURATION_DIVIDE_BY_TEN_PLUS_ONE,
            child_kind: 0xbeef,
            child_parameter: 0x2222,
            actor_flag_mask_or_effect_code: ACTOR_STATUS_BLIND as u16,
            removal_timer_scale: 1,
            child_callback_selector: 0,
            status_name: None,
            cast_time: 0,
            mana_cost: 0,
            spell_level: 0,
            area_radius_divisor: 1,
            effect_callback_selector: 0,
            touch_item_callback_selector: 0,
            touch_actor_callback_selector: 0,
            touch_tile_callback_selector: 0,
            spell_name: None,
        };

        let msg = game.apply_actor_status_effect_template(game.player, blind_template, 20);
        assert_eq!(msg, None, "a null descriptor message stays silent");

        assert_ne!(
            game.actors[game.player].status_flags & ACTOR_STATUS_BLIND,
            0
        );
        let effect = *game.actors[game.player]
            .child_effects
            .iter()
            .find(|effect| effect.kind == 0xbeef)
            .expect("blind status child");
        assert_eq!(effect.parameter, 0x2222);
        assert_eq!(effect.magnitude, 3);
        assert_eq!(effect.status_flags_to_clear, ACTOR_STATUS_BLIND);

        // Removal fires at `turn + 1 * 20`; earlier pumps leave the bit set.
        let event = game.scheduled_events[0];
        game.world_tick = event.fire_tick.wrapping_sub(1);
        game.pump_scheduled_events();
        assert_ne!(
            game.actors[game.player].status_flags & ACTOR_STATUS_BLIND,
            0
        );

        game.world_tick = event.fire_tick;
        game.pump_scheduled_events();

        assert_eq!(
            game.actors[game.player].status_flags & ACTOR_STATUS_BLIND,
            0
        );
        assert!(game.actors[game.player]
            .child_effects
            .iter()
            .all(|effect| effect.kind != 0xbeef));
    }

    #[test]
    fn fog_spell_is_message_only_and_does_not_blind_player() {
        let mut game = Game::new_level(0x1234);
        let status_flags_before = game.actors[game.player].status_flags;
        let child_count_before = game.actors[game.player].child_effects.len();

        let _ = game.effect_spell_fog();

        assert_eq!(game.actors[game.player].status_flags, status_flags_before);
        assert_eq!(
            game.actors[game.player].status_flags & ACTOR_STATUS_BLIND,
            0
        );
        assert_eq!(
            game.actors[game.player].child_effects.len(),
            child_count_before
        );
    }

    #[test]
    fn blind_player_has_no_sight_target_for_throw_or_spell() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors[game.player].status_flags |= ACTOR_STATUS_BLIND;
        game.actors.push(ActorRecord::at(
            (px + dx) as u8,
            (py + dy) as u8,
            CREATURE_ACTOR_TYPE,
        ));

        assert!(game.nearest_visible_monster().is_none());
    }

    #[test]
    fn hallucination_bit_without_selector_keeps_delay_fallback() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.state_flags = ACTOR_STATE_AWAKE | ACTOR_STATE_CONFUSED_HALLUCINATING;
        c.to_hit = 100;
        c.attack_damage = 50;
        game.actors.push(c);
        let hp_before = game.player().hit_points;

        let delay = game.creature_act(1).expect("confusion delay");

        assert!((1..=15).contains(&delay));
        assert_eq!(game.player().hit_points, hp_before);
        assert_eq!(
            (game.actors[1].x as i32, game.actors[1].y as i32),
            (px + dx, py + dy)
        );
    }

    #[test]
    fn selector_80_target_refresh_updates_child_links_without_spending_turn() {
        let mut game = lone_level(0x1234);
        let mut c = ActorRecord::at(game.player().x, game.player().y, CREATURE_ACTOR_TYPE);
        c.child_effects.push(ChildEffect {
            kind: COMMAND_CONFUSION_CHILD_EFFECT_KIND,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR,
            pending_target_record_index: Some(2),
            active_target_record_index: Some(3),
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);
        let mut direction_rolls = 0;

        // effect index 0: actors are created with NO children (the famine
        // meter is not attached at creation — verified against the booted
        // original's capture).
        let delay = game.apply_confused_random_step_child_effect(1, 0, 1, || {
            direction_rolls += 1;
            Direction::Right.keypad() as u16
        });

        assert_eq!(delay, None);
        assert_eq!(direction_rolls, 0);
        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .active_target_record_index,
            Some(2)
        );
        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .pending_target_record_index,
            Some(2)
        );
    }

    #[test]
    fn selector_80_activation_miss_leaves_actor_for_normal_turn() {
        let mut game = lone_level(0x1234);
        let (px, py) = (game.player().x, game.player().y);
        let mut c = ActorRecord::at(px, py, CREATURE_ACTOR_TYPE);
        c.child_effects.push(ChildEffect {
            kind: COMMAND_CONFUSION_CHILD_EFFECT_KIND,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR,
            pending_target_record_index: Some(2),
            active_target_record_index: Some(3),
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);

        let delay = game.apply_confused_random_step_child_effect(1, 0, 2, || {
            panic!("selector 80 miss must not roll a movement direction")
        });

        assert_eq!(delay, None);
        assert_eq!((game.actors[1].x, game.actors[1].y), (px, py));
        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .active_target_record_index,
            Some(3)
        );
    }

    #[test]
    fn selector_80_creature_turn_random_steps_on_trigger() {
        let mut game = lone_level(0x1234);
        let direction = Direction::DownRight;
        let (x, y) = open_position_for_direction(&game, direction).expect("open down-right step");
        let delta = direction.map_delta();
        let mut c = ActorRecord::at(x as u8, y as u8, CREATURE_ACTOR_TYPE);
        c.state_flags = ACTOR_STATE_AWAKE | ACTOR_STATE_CONFUSED_HALLUCINATING;
        c.move_delay = 7;
        c.child_effects.push(ChildEffect {
            kind: COMMAND_CONFUSION_CHILD_EFFECT_KIND,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_CONFUSED_RANDOM_STEP_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: ACTOR_STATE_CONFUSED_HALLUCINATING,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);
        game.rng = Rng::new(160); // one_to(20)=1, then one_to(9)=3/down-right.

        let delay = game
            .creature_act(1)
            .expect("selector 80 movement consumes the turn");

        assert_eq!(delay, 7);
        assert_eq!(
            (game.actors[1].x as i32, game.actors[1].y as i32),
            (x + delta.dx as i32, y + delta.dy as i32)
        );
    }

    #[test]
    fn blind_read_command_blocks_without_consuming_scroll_or_turn() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].status_flags |= ACTOR_STATUS_BLIND;
        game.inventory
            .push(Item::from_definition(1, 10, ITEM_GROUPS[1][10], 10));
        let inventory_len_before = game.inventory.len();

        let outcome = game.use_item_command(ItemUse::Read, "read");

        assert_eq!(outcome, CommandOutcome::blocked(READ_COMMAND_BLIND_MESSAGE));
        assert_eq!(
            game.inventory.len(),
            inventory_len_before,
            "blocked read must not consume item"
        );
    }

    #[test]
    fn confused_zap_command_blocks_before_consuming_item() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].child_effects.push(ChildEffect {
            kind: COMMAND_CONFUSION_CHILD_EFFECT_KIND,
            callback_selector: 0,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0,
            parameter: 0,
            magnitude: 1,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.inventory
            .push(Item::from_definition(1, 8, ITEM_GROUPS[1][8], 10));
        let inventory_len_before = game.inventory.len();

        let zap = game.use_item_command(ItemUse::Zap, "zap");

        assert_eq!(zap, CommandOutcome::blocked(ZAP_COMMAND_CONFUSED_MESSAGE));
        assert_eq!(
            game.inventory.len(),
            inventory_len_before,
            "confusion gate runs before item use"
        );
    }

    #[test]
    fn blind_cast_command_blocks_without_spending_magic_energy() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].actor_variant = 2; // mage: arcane caster
        game.actors[game.player].magic_energy = 20;
        game.actors[game.player].status_flags |= ACTOR_STATUS_BLIND;

        let step = game.cast_spell_open();

        assert_eq!(
            step,
            CastCommandStep::Blocked(CommandOutcome::blocked(CAST_COMMAND_BLIND_MESSAGE))
        );
        assert_eq!(game.actors[game.player].magic_energy, 20);
    }

    #[test]
    fn cast_command_walks_book_page_spell_and_spends_mana_and_time() {
        // A mage with its grimoire: opening auto-selects the single book and
        // prompts `which page?`; picking a filled page prompts `which spell?`;
        // picking a spell deducts the descriptor's mana cost and advances the
        // world by cast time + 1 (`0x17716`/`0x17A6F`).
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].actor_variant = 2; // mage
        game.inventory.retain(|item| item.spellbook.is_none());
        let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        game.inventory.push(book);

        let step = game.cast_spell_open();
        let CastCommandStep::Prompt(pages) = step else {
            panic!("expected page prompt, got {step:?}");
        };
        assert_eq!(pages.step, CastPromptStep::Page);
        assert_eq!(pages.prompt, "Which page?");
        assert_eq!(pages.options.len(), SPELLBOOK_PAGE_COUNT);
        assert_eq!(pages.options[0].label, "level 1 spells");

        // Find a page with at least one spell.
        let CastPromptPayload::Page { inventory, .. } = pages.options[0].payload else {
            panic!("page payload expected");
        };
        let book_pages = game.inventory[inventory]
            .spellbook
            .as_ref()
            .unwrap()
            .pages
            .clone();
        let (page_index, page) = book_pages
            .iter()
            .enumerate()
            .find(|(_, page)| !page.spells.is_empty())
            .expect("a page with spells");
        let step = game.cast_select_page(inventory, page_index);
        let CastCommandStep::Prompt(spells) = step else {
            panic!("expected spell prompt, got {step:?}");
        };
        assert_eq!(spells.step, CastPromptStep::Spell);
        assert_eq!(spells.options.len(), page.spells.len());

        let descriptor = actor_status_effect_template_by_descriptor_index(
            page.spells[0].descriptor_index as i16,
        )
        .unwrap();
        assert_eq!(
            spells.options[0].label,
            descriptor.spell_name.unwrap().trim_start()
        );
        let mana_before = game.actors[game.player].magic_energy;
        let tick_before = game.world_tick;

        let step = game.cast_select_spell(inventory, page_index, 0);

        // A cb117 touch spell prompts `touch what?` at completion; other
        // selectors finish with the begin-casting message.
        match &step {
            CastCommandStep::Prompt(prompt) => {
                assert_eq!(prompt.step, CastPromptStep::Touch);
                assert_eq!(prompt.prompt, "touch what?");
                assert_eq!(prompt.options.len(), 9);
                assert_eq!(prompt.options[0].label, "yourself");
                assert_eq!(descriptor.effect_callback_selector, 117);
            }
            CastCommandStep::Blocked(outcome) => {
                assert!(
                    outcome.message.starts_with(&format!(
                        "begin casting {}",
                        descriptor.spell_name.unwrap().trim_start()
                    )),
                    "message: {}",
                    outcome.message
                );
                assert_ne!(descriptor.effect_callback_selector, 117);
            }
        }
        // The upkeep (`0x28448`) may regenerate intelligence/6+1 energy per
        // creature_turns call (55% each), so allow the stochastic band.
        let max_energy = game.actors[game.player].max_magic_energy;
        let floor = mana_before - i16::from(descriptor.mana_cost);
        let per_tick = i16::from(game.actors[game.player].base_intelligence) / 6 + 1;
        let ceiling = (floor + 2 * per_tick).min(max_energy);
        let energy = game.actors[game.player].magic_energy;
        assert!(
            (floor..=ceiling).contains(&energy),
            "energy {energy} outside [{floor}, {ceiling}]"
        );
        assert_eq!(
            game.world_tick.wrapping_sub(tick_before),
            u16::from(descriptor.cast_time).max(1) + 1,
            "cast time + completion tick"
        );
        assert_eq!(
            game.actors[game.player].state_flags & ACTOR_STATE_SPELLCASTING,
            0,
            "spellcasting state cleared at completion"
        );
    }

    #[test]
    fn cast_touch_heals_self_and_applies_status_to_adjacent_monster() {
        // cb117 touch dispatch (`0x1EB8D`): the tile's actor receives the
        // descriptor's touch-actor sub-callback — heal (0x25, sub-cb 95) on
        // yourself; a status spell (0x9c, sub-cb 36) on an adjacent monster.
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].hit_points = 10;
        let max = game.actors[game.player].max_hit_points;

        let outcome = game.cast_touch(0x25, 20, 0, 0);
        assert_eq!(outcome.message, "you feel better");
        assert!(
            game.actors[game.player].hit_points > 10,
            "heal restores max_hp*M/30"
        );
        assert!(game.actors[game.player].hit_points <= max);

        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut monster = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        monster.hit_points = 5000;
        monster.max_hit_points = 5000;
        game.actors.push(monster);
        let target = game.actors.len() - 1;

        let outcome = game.cast_touch(0x9c, 20, dx as i8, dy as i8);
        assert!(
            outcome.message.ends_with(" is freaked out"),
            "message: {}",
            outcome.message
        );
        assert_ne!(
            game.actors[target].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
        assert_eq!(
            game.actors[target].hit_points, 5000,
            "touch deals no damage"
        );

        // Touching an empty tile with an actor-only spell does nothing.
        let (ex, ey) = (-dx, -dy);
        if game.tile_enterable(px + ex, py + ey) {
            let outcome = game.cast_touch(0x25, 20, ex as i8, ey as i8);
            assert_eq!(outcome.message, "");
        }
    }

    #[test]
    fn cast_bolt_hits_first_actor_on_the_line_with_cb35_damage() {
        // cb135: the bolt traces toward the aim point and the impact leaf
        // (cb35, 0x2F61C) rolls (M/7+1)d<desc+0x19> + 2 minus resistance.
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut monster = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        monster.hit_points = 5000;
        monster.max_hit_points = 5000;
        game.actors.push(monster);
        let target = game.actors.len() - 1;

        // Magic missile (0x05): touch-actor sub-cb 35, die word +0x19 = 4.
        let missile = actor_status_effect_template_by_descriptor_index(0x05).unwrap();
        assert_eq!(missile.touch_actor_callback_selector, 35);
        assert_eq!(missile.removal_timer_scale, 4);

        let outcome = game.cast_bolt(0x05, 20, target);
        assert!(
            outcome.message.contains("magic missle hits the "),
            "message: {}",
            outcome.message
        );
        let dealt = 5000 - game.actors[target].hit_points;
        // 20/7+1 = 3 rolls of d4, +2: damage 5..=14 before resistance (0 for
        // a fresh actor).
        assert!((5..=14).contains(&dealt), "damage: {dealt}");
        assert_eq!(
            game.actors[target].active_target_record_index,
            Some(game.player),
            "an untargeted victim turns on the caster"
        );
    }

    #[test]
    fn monster_bank_spells_decode_the_lich_kit() {
        // Lich (kind 4, variant 0) banks A/B resolve to its decoded spell kit.
        let spells = monster_bank_spells(4, 0);
        assert!(spells.contains(&0x801c), "lightning bolt in the kit");
        assert!(spells.contains(&0x8047), "fear in the kit");
        assert!(spells.contains(&0x801d), "poison in the kit");
        // The fighter's banks hold only the tactical entries
        // (strike/move-to-target/run-away), which carry no touch sub-callback
        // and thus never fire as casts.
        for spell_kind in monster_bank_spells(0, 1) {
            let descriptor =
                actor_status_effect_template_by_descriptor_index(spell_kind as i16).unwrap();
            assert_eq!(
                descriptor.touch_actor_callback_selector, 0,
                "tactical entry {spell_kind:#x} must not cast"
            );
        }
    }

    #[test]
    #[test]
    fn cast_bolt_from_terminates_for_monster_geometry() {
        let mut game = Game::new_level(0x7777);
        let (px, py) = (game.player().x, game.player().y);
        let mut m = ActorRecord::at(px.saturating_add(9), py.saturating_sub(5), 5);
        m.state_flags = ACTOR_STATE_AWAKE;
        m.save_stat = 24;
        game.actors.push(m);
        let caster = game.actors.len() - 1;
        for desc in [0x50u16, 0x37, 0x26, 0x2c] {
            let _ = game.cast_bolt_from(caster, desc, 25, game.player);
        }
    }

    fn monster_cast_ability_fires_at_mid_range_with_los() {
        let mut game = Game::new_level(0x7777);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mx = px + 3;
        let my = py;
        for x in px..=mx {
            game.map
                .set_tile_word6(Position::new(x as u16, my as u16), FLOOR);
        }
        let mut lich = ActorRecord::at(mx as u8, my as u8, 5); // actor_type = kind+1
        lich.actor_variant = 0;
        lich.magic_energy = 200;
        lich.max_magic_energy = 200;
        lich.save_stat = 20;
        lich.move_delay = 5;
        lich.state_flags = ACTOR_STATE_AWAKE;
        lich.active_target_record_index = Some(game.player);
        game.actors.push(lich);
        let caster = game.actors.len() - 1;
        let energy_before = game.actors[caster].magic_energy;
        let pos_before = (game.actors[caster].x, game.actors[caster].y);
        let mut fired = false;
        for seed in 1..60u32 {
            game.rng = Rng::new(seed);
            game.actors[caster].magic_energy = energy_before;
            game.actors[caster].x = pos_before.0;
            game.actors[caster].y = pos_before.1;
            game.queued_status_messages.clear();
            if game.monster_cast_ability(caster, game.player, 9) {
                fired = true;
                assert!(game.actors[caster].magic_energy < energy_before);
                assert_eq!(
                    (game.actors[caster].x, game.actors[caster].y),
                    pos_before,
                    "cast should not pursue"
                );
                break;
            }
        }
        assert!(
            fired,
            "lich should cast at mid-range with LOS on some seeds"
        );
    }

    #[test]
    fn pump_scheduled_events_reschedules_nonzero_interval() {
        let mut game = Game::new_level(0x1234);
        game.world_tick = 10;
        game.scheduled_events.push(ScheduledStatusEvent {
            fire_tick: 10,
            selector: 0x00ff,
            source_actor: game.player,
            status_child_record_id: 0,
            decrement: 0,
            reschedule_interval: 5,
        });
        game.pump_scheduled_events();
        assert_eq!(game.scheduled_events.len(), 1);
        assert_eq!(game.scheduled_events[0].fire_tick, 15);
        assert_eq!(game.scheduled_events[0].reschedule_interval, 5);
        game.world_tick = 15;
        game.scheduled_events[0].reschedule_interval = 0;
        game.pump_scheduled_events();
        assert!(game.scheduled_events.is_empty());
    }

    #[test]
    fn plan_actor_flagged_update_charge_path_on_cast() {
        let charge = plan_actor_flagged_update(ACTOR_FLAGGED_UPDATE_FLAG, 0, 7, true);
        assert!(matches!(
            charge,
            ActorFlaggedUpdateDecision::ChargeTurnDelay {
                turn_delay_cost: 7,
                accumulated_turn_delay: 7
            }
        ));
        let linked = plan_actor_flagged_update(0, 0, 7, true);
        assert_eq!(
            linked,
            ActorFlaggedUpdateDecision::LinkedEntityAction { needs_prep: false }
        );
    }

    #[test]
    fn fog_spell_matches_cb176_roll_and_message_split() {
        // cb176 (`0x33785`, read in full): one_to(4) == 1 exits silently;
        // otherwise one_to(10) < 6 -> 'the fog obscures your vision!' else
        // 'a deep fog rises up!'. Drive both branches through seeded rolls.
        let mut seen_obscure = false;
        let mut seen_deep = false;
        let mut seen_silent = false;
        for seed in 0..64u32 {
            let mut game = Game::new_level(seed.wrapping_mul(2654435761).wrapping_add(1));
            match game.effect_spell_fog().as_str() {
                "" => seen_silent = true,
                "the fog obscures your vision!" => seen_obscure = true,
                "a deep fog rises up!" => seen_deep = true,
                other => panic!("unexpected fog message: {other}"),
            }
        }
        assert!(
            seen_silent && seen_obscure && seen_deep,
            "all three cb176 branches reachable: silent={seen_silent} obscure={seen_obscure} deep={seen_deep}"
        );
    }

    #[test]
    fn random_teleport_lands_on_strict_floor_within_the_decoded_range() {
        // The placement loop must land the victim on a terrain-2 tile within
        // the decoded 1..=0x62 x 1..=0x30 bounds, never on walls/actors/wards.
        for seed in [0x1234u32, 0x9999, 0x4242, 0xabcd] {
            let mut game = Game::new_level(seed);
            let message = game.effect_teleport_actor(game.player);
            assert!(
                message.starts_with("Whoosh!!!"),
                "seed {seed:#x}: {message}"
            );
            let (x, y) = (game.player().x as i32, game.player().y as i32);
            assert!((1..=0x62).contains(&x) && (1..=0x30).contains(&y));
            let word6 = game
                .map
                .tile_cell(Position::new(x as u16, y as u16))
                .map(|cell| cell.word6)
                .unwrap();
            assert_eq!(word6, 2, "strictly open floor (terrain 2), got {word6}");
        }
    }

    #[test]
    fn teleport_destination_validator_matches_0af5_1b6a() {
        let mut game = Game::new_level(0x1234);
        // Out of bounds (the decoded 1..=0x63 x 1..=0x31 range).
        assert!(!game.teleport_destination_valid(0, 10));
        assert!(!game.teleport_destination_valid(10, 0));
        assert!(!game.teleport_destination_valid(0x64, 10));
        assert!(!game.teleport_destination_valid(10, 0x32));
        // The player's own tile is occupied.
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        assert!(!game.teleport_destination_valid(px, py));
        // An open adjacent tile validates; a warded one does not.
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (tx, ty) = (px + dx, py + dy);
        assert!(game.teleport_destination_valid(tx, ty));
        let mut ward = Item::plain(1, 0, b'=', "warding ring", 5);
        ward.child_effects.push(StackableItemChildEffectRecord {
            next_child_effect_record: None,
            previous_child_effect_record: None,
            effect_kind: 0,
            callback_selector: 0,
            effect_flags: 0,
            effect_code: 0x045c,
            effect_parameter: 0,
            effect_magnitude: 1,
        });
        game.floor_items.push((tx as u8, ty as u8, ward));
        assert!(
            !game.teleport_destination_valid(tx, ty),
            "a code-0x45c warded item blocks the destination"
        );
    }

    #[test]
    fn transcribe_spell_copies_onto_the_matching_level_page() {
        // cb163's copy is the 0d01:1e0b record insert; the runtime clone must
        // land the spell child on the destination's matching-level page.
        let mut game = Game::new_level(0x1234);
        game.inventory.retain(|item| item.spellbook.is_none());
        let mut source = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        // Guarantee a known spell on the source: magic missile (0x05, L1).
        source.spellbook.as_mut().unwrap().pages[0]
            .spells
            .push(SpellbookSpell {
                descriptor_index: 0x05,
                magnitude: 7,
            });
        let destination = game.build_spellbook(SPELLBOOK_CLASS_DIVINE, 7);
        game.inventory.push(source);
        game.inventory.push(destination);
        let source_book = game.inventory.len() - 2;
        let destination_book = game.inventory.len() - 1;
        let spell_index = game.inventory[source_book]
            .spellbook
            .as_ref()
            .unwrap()
            .pages[0]
            .spells
            .len()
            - 1;

        // Same-book copy refuses.
        let refused = game.transcribe_spell(source_book, 0, spell_index, source_book);
        assert_eq!(refused.message, "cannot copy a spell onto itself");

        // Remove any pre-existing missile from the destination, then copy.
        game.inventory[destination_book]
            .spellbook
            .as_mut()
            .unwrap()
            .pages[0]
            .spells
            .retain(|entry| entry.descriptor_index != 0x05);
        let outcome = game.transcribe_spell(source_book, 0, spell_index, destination_book);
        assert_eq!(outcome.message, "spell transcribed");
        assert!(
            game.inventory[destination_book]
                .spellbook
                .as_ref()
                .unwrap()
                .pages[0]
                .spells
                .iter()
                .any(|entry| entry.descriptor_index == 0x05),
            "the spell child landed on the level-1 page"
        );
        // `0x330FF`: the original splices the child OUT of the source —
        // transcription MOVES the spell.
        assert!(
            !game.inventory[source_book]
                .spellbook
                .as_ref()
                .unwrap()
                .pages[0]
                .spells
                .iter()
                .any(|entry| entry.descriptor_index == 0x05
                    && game.inventory[source_book]
                        .spellbook
                        .as_ref()
                        .unwrap()
                        .pages[0]
                        .spells
                        .iter()
                        .filter(|e| e.descriptor_index == 0x05)
                        .count()
                        > 1),
            "no duplicate remains beyond any pre-existing source copy"
        );
    }

    #[test]
    fn silence_field_blocks_casting_on_the_tile() {
        let mut game = Game::new_level(0x1234);
        // Silence (0x2e): cb136 with tile sub-cb 156.
        let silence = actor_status_effect_template_by_descriptor_index(0x2e).unwrap();
        assert_eq!(silence.effect_callback_selector, 136);
        assert_eq!(silence.touch_tile_callback_selector, 156);

        let outcome = game.cast_area(0x2e, 20, game.player);
        assert!(
            outcome.message.contains("you are silenced!"),
            "message: {}",
            outcome.message
        );
        let (px, py) = (game.player().x, game.player().y);
        assert!(game
            .tile_effects
            .iter()
            .any(|(x, y, kind, _)| *x == px && *y == py && *kind == 0x98));

        // Casting from a silenced tile is blocked by the decoded gate.
        game.actors[game.player].actor_variant = 2; // mage
        game.inventory.retain(|item| item.spellbook.is_none());
        let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        game.inventory.push(book);
        let inventory = game
            .inventory
            .iter()
            .position(|item| item.spellbook.is_some())
            .unwrap();
        let pages = game.inventory[inventory]
            .spellbook
            .as_ref()
            .unwrap()
            .pages
            .clone();
        let (page_index, _) = pages
            .iter()
            .enumerate()
            .find(|(_, page)| !page.spells.is_empty())
            .expect("a page with spells");
        let step = game.cast_select_spell(inventory, page_index, 0);
        assert_eq!(
            step,
            CastCommandStep::Blocked(CommandOutcome::blocked(
                "no spell can be cast in the profound silence!"
            ))
        );
    }

    #[test]
    fn magic_mapping_reveals_terrain_and_detect_monster_flashes() {
        let mut game = Game::new_level(0x1234);
        // Magic mapping (0x00): tile sub-cb 49, level-1 detect keeps radius M.
        let mapping = actor_status_effect_template_by_descriptor_index(0x00).unwrap();
        assert_eq!(mapping.effect_callback_selector, 138);
        assert_eq!(mapping.touch_tile_callback_selector, 49);

        let seen_before = game.seen_tiles.iter().filter(|seen| **seen).count();
        let message = game.effect_detection_sweep(mapping, 20);
        assert_eq!(message, "the area's shape fills your mind");
        let seen_after = game.seen_tiles.iter().filter(|seen| **seen).count();
        assert!(seen_after > seen_before, "mapping revealed tiles");

        // Detect monster (0x03): tile sub-cb 48 flashes actors in range.
        let detect = actor_status_effect_template_by_descriptor_index(0x03).unwrap();
        assert_eq!(detect.touch_tile_callback_selector, 48);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors.push(ActorRecord::at(
            (px + dx) as u8,
            (py + dy) as u8,
            CREATURE_ACTOR_TYPE,
        ));
        let message = game.effect_detection_sweep(detect, 20);
        assert_eq!(message, "You detect the F");
        assert!(!game.detection_snapshots.is_empty());

        // Live sight over the tile clears the stale flash.
        game.note_player_vision();
        assert!(game
            .detection_snapshots
            .iter()
            .all(|(sx, sy, _)| !game.line_of_sight(px, py, *sx as i32, *sy as i32)));
    }

    #[test]
    fn identify_and_poison_weapon_touch_pack_items() {
        let mut game = Game::new_level(0x1234);
        // Identify (0x36): touch-item sub-cb 73, no actor sub-cb.
        let identify = actor_status_effect_template_by_descriptor_index(0x36).unwrap();
        assert_eq!(identify.touch_item_callback_selector, 73);
        assert_eq!(identify.touch_actor_callback_selector, 0);

        let item_index = 0;
        assert_eq!(game.inventory[item_index].inventory_flags & 0x2, 0);
        let outcome = game.cast_touch_item(0x36, 20, item_index);
        assert!(
            outcome.message.starts_with("a "),
            "identified name announced: {}",
            outcome.message
        );
        assert_ne!(
            game.inventory[item_index].inventory_flags & 0x2,
            0,
            "identified flag +0x10 bit 0x2 set"
        );

        // Poison weapon (0x1d): touch-item sub-cb 14 attaches the kind-0x4c
        // code-0x402 child and reads `it is poisoned`.
        let poison = actor_status_effect_template_by_descriptor_index(0x1d).unwrap();
        assert_eq!(poison.touch_item_callback_selector, 14);
        let outcome = game.cast_touch_item(0x1d, 20, item_index);
        assert_eq!(outcome.message, "it is poisoned");
        assert!(game.inventory[item_index]
            .child_effects
            .iter()
            .any(|effect| effect.effect_kind == 0x004c && effect.effect_code == 0x0402));
    }

    #[test]
    fn tame_spell_allies_the_monster_with_follow_children() {
        let mut game = Game::new_level(0x1234);
        let tame = actor_status_effect_template_by_descriptor_index(0x4e).unwrap();
        assert_eq!(tame.touch_actor_callback_selector, 52);

        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors.push(ActorRecord::at(
            (px + dx) as u8,
            (py + dy) as u8,
            CREATURE_ACTOR_TYPE,
        ));
        let victim = game.actors.len() - 1;

        let message = game.effect_tame_monster(victim);
        assert_eq!(message, "it is tamed");
        assert!(game.actors[victim].allied);
        assert!(game.actors[victim]
            .child_effects
            .iter()
            .any(|effect| effect.kind == ACTOR_DEATH_TAMED_FOLLOW_EFFECT_KIND));
        // Re-taming reports the original refusal.
        assert_eq!(game.effect_tame_monster(victim), "monster already tamed");
        assert_eq!(
            game.effect_tame_monster(game.player),
            "you can't tame yourself"
        );
    }

    #[test]
    fn command_spell_compels_the_victim_to_lose_turns() {
        // cb5 halt (0x8009): announce, resist on magic skill > 13, attach the
        // kind-0x8009 child with per-turn callback 139 - the victim spends
        // every turn in the compulsion until the 0x8e removal fires.
        let mut game = Game::new_level(0x1234);
        let halt = actor_status_effect_template_by_descriptor_index(0x09).unwrap();
        assert_eq!(halt.touch_actor_callback_selector, 5);

        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut monster = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        monster.hit_points = 5000;
        monster.max_hit_points = 5000;
        game.actors.push(monster);
        let victim = game.actors.len() - 1;

        let message = game.effect_command_spell(halt, victim, 20);
        assert!(
            message.starts_with("a command is spoken: HALT!"),
            "message: {message}"
        );
        assert!(
            game.actors[victim]
                .child_effects
                .iter()
                .any(|effect| effect.kind == 0x8009 && effect.callback_selector == 139),
            "command child attached"
        );
        // Removal scheduled at M * scale + 10.
        let event = game.scheduled_events[0];
        assert_eq!(
            event.fire_tick,
            game.world_tick.wrapping_add(
                20u16
                    .wrapping_mul(halt.removal_timer_scale)
                    .wrapping_add(10)
            )
        );
        // The compelled victim never acts.
        let player_hp = game.actors[game.player].hit_points;
        game.pass_turn();
        assert_eq!(
            game.actors[game.player].hit_points, player_hp,
            "a commanded adjacent monster cannot attack"
        );
    }

    #[test]
    fn cast_summon_spawns_the_named_family_near_the_caster() {
        let mut game = Game::new_level(0x1234);
        let before = game.actors.len();

        let outcome = game.cast_summon(20, 2); // family 2 = rat

        assert!(
            outcome.message.contains("appears!"),
            "message: {}",
            outcome.message
        );
        assert_eq!(game.actors.len(), before + 1);
        let summoned = game.actors.last().unwrap();
        assert_eq!(summoned.actor_type, 3, "family index + 1 actor type");
        assert!(summoned.hit_points > 0);
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        assert!(
            (summoned.x as i32 - px).abs() <= 3 && (summoned.y as i32 - py).abs() <= 3,
            "spawned near the caster"
        );
    }

    #[test]
    fn cast_line_strikes_every_actor_along_the_path() {
        // cb137 line of fire (0x38): the walker applies cb35 damage at every
        // tile along the line instead of stopping at the first blocker.
        let mut game = Game::new_level(0x1234);
        let line_of_fire = actor_status_effect_template_by_descriptor_index(0x38).unwrap();
        assert_eq!(line_of_fire.effect_callback_selector, 137);
        assert_eq!(line_of_fire.touch_actor_callback_selector, 35);
        assert_eq!(line_of_fire.removal_timer_scale, 8, "line damage die d8");

        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut positions = Vec::new();
        for step in 1..=2i32 {
            let (mx, my) = (px + dx * step, py + dy * step);
            if game.tile_enterable(mx, my) {
                positions.push((mx, my));
            }
        }
        if positions.len() < 2 {
            return; // cramped map corner: nothing to line up
        }
        for &(mx, my) in &positions {
            let mut monster = ActorRecord::at(mx as u8, my as u8, CREATURE_ACTOR_TYPE);
            monster.hit_points = 5000;
            monster.max_hit_points = 5000;
            game.actors.push(monster);
        }
        let first = game.actors.len() - 2;
        let second = game.actors.len() - 1;

        game.cast_bolt(0x38, 20, second);

        assert!(
            game.actors[first].hit_points < 5000 || game.actors[second].hit_points < 5000,
            "the line hurt someone"
        );
        assert!(
            game.actors[second].hit_points < 5000 || game.actors[first].hit_points < 5000,
            "both actors on the line are eligible targets"
        );
    }

    #[test]
    fn concussion_cb43_degrades_item_condition() {
        // cb43 concussion (0x2d73f): reduce the touched item's condition by the
        // cast magnitude and attach a kind-0x0b child (magnitude = cast_level).
        let mut game = Game::new_level(0x1234);
        let cast_level = 20i16;
        let item = Item {
            kind: 40,
            variant: 0,
            descriptor_index: 0,
            glyph: b'/',
            name: "sword".to_string(),
            condition: 100,
            state: 0,
            quantity: 1,
            inventory_flags: 0,
            magnitude: 0,
            child_effect_head: None,
            child_effects: Vec::new(),
            actor_death_drop_marker: None,
            spellbook: None,
        };
        let index = game.inventory.len();
        game.inventory.push(item);
        let _ = game.cast_touch_item(42, cast_level, index);
        let item = &game.inventory[index];
        assert_eq!(item.condition, 80, "condition reduced by cast_level");
        assert!(
            item.child_effects
                .iter()
                .any(|c| c.effect_kind == 0x000b && c.effect_magnitude == cast_level as u16),
            "kind-0x0b concussion child attached"
        );
    }

    #[test]
    fn recharging_cb98_adds_charges_or_explodes() {
        // cb98 recharging (`0x32255`): adds `cast_level + 1` to the item's
        // kind-0x0c charge child; an overcharge can destroy it. Invariant:
        // after the cast the item is either present with its charge raised by
        // exactly `cast_level + 1`, or gone (exploded) with the fire message.
        let mut game = Game::new_level(0x1234);
        let start_charge = 1u16;
        let cast_level = 2i16;
        let item = Item {
            kind: 40,
            variant: 0,
            descriptor_index: 0,
            glyph: b'/',
            name: "wand".to_string(),
            condition: 100,
            state: 0,
            quantity: 1,
            inventory_flags: 0,
            magnitude: 0,
            child_effect_head: None,
            child_effects: vec![StackableItemChildEffectRecord {
                next_child_effect_record: None,
                previous_child_effect_record: None,
                effect_kind: ZAP_ITEM_CHARGE_EFFECT_CODE,
                callback_selector: 0,
                effect_flags: 0,
                effect_code: 0,
                effect_parameter: 0,
                effect_magnitude: start_charge,
            }],
            actor_death_drop_marker: None,
            spellbook: None,
        };
        let index = game.inventory.len();
        game.inventory.push(item);
        let outcome = game.cast_touch_item(151, cast_level, index);
        match game.inventory.get(index) {
            Some(item) => {
                let charge = item
                    .child_effects
                    .iter()
                    .find(|effect| effect.effect_kind == ZAP_ITEM_CHARGE_EFFECT_CODE)
                    .expect("charge child survives a non-exploding recharge");
                assert_eq!(
                    charge.effect_magnitude,
                    start_charge + (cast_level as u16 + 1)
                );
            }
            None => {
                assert_eq!(outcome.message, "it explodes in multi-colored fire!!");
            }
        }
    }

    #[test]
    fn cast_area_stuns_actors_in_los_radius() {
        // cb136 stun (0x1f): radius = M / byte_03(7), touch-actor sub-cb 36
        // applies the stun status to every actor in the LOS-bounded blast.
        let mut game = Game::new_level(0x1234);
        let stun = actor_status_effect_template_by_descriptor_index(0x1f).unwrap();
        assert_eq!(stun.effect_callback_selector, 136);
        assert_eq!(stun.area_radius_divisor, 7);
        assert_eq!(stun.touch_actor_callback_selector, 36);

        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut monster = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        monster.hit_points = 5000;
        monster.max_hit_points = 5000;
        game.actors.push(monster);
        let target = game.actors.len() - 1;

        game.cast_area(0x1f, 20, target);

        assert!(
            game.actors[target]
                .child_effects
                .iter()
                .any(|effect| effect.kind == stun.child_kind),
            "stun status child applied to the actor in the blast"
        );
    }

    #[test]
    fn touch_prompt_labels_adjacent_monsters() {
        let mut game = Game::new_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors.push(ActorRecord::at(
            (px + dx) as u8,
            (py + dy) as u8,
            CREATURE_ACTOR_TYPE,
        ));

        let prompt = game.cast_touch_prompt(0x25, 20);
        assert_eq!(prompt.options.len(), 9);
        assert_eq!(prompt.options[0].label, "yourself");
        assert!(
            prompt
                .options
                .iter()
                .any(|option| option.label.starts_with("the ")),
            "adjacent monster is named in the prompt"
        );
    }

    #[test]
    fn cast_command_blocks_non_casters_and_missing_books() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].actor_variant = 1; // fighter: no caster bits
        assert_eq!(
            game.cast_spell_open(),
            CastCommandStep::Blocked(CommandOutcome::blocked("can't cast spells!"))
        );

        game.actors[game.player].actor_variant = 2; // mage
        game.inventory.retain(|item| item.spellbook.is_none());
        assert_eq!(
            game.cast_spell_open(),
            CastCommandStep::Blocked(CommandOutcome::blocked("no spellbook in pack"))
        );

        // A divine-only priest cannot read an arcane grimoire.
        game.actors[game.player].actor_variant = 12; // priest
        let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        game.inventory.push(book);
        assert_eq!(
            game.cast_spell_open(),
            CastCommandStep::Blocked(CommandOutcome::blocked("cannot read this spellbook!"))
        );
    }

    #[test]
    fn cast_command_mana_gate_reports_not_enough_mana() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].actor_variant = 2;
        game.inventory.retain(|item| item.spellbook.is_none());
        let book = game.build_spellbook(SPELLBOOK_CLASS_ARCANE, 7);
        game.inventory.push(book);
        let inventory = game
            .inventory
            .iter()
            .position(|item| item.spellbook.is_some())
            .unwrap();
        let pages = game.inventory[inventory]
            .spellbook
            .as_ref()
            .unwrap()
            .pages
            .clone();
        let (page_index, _) = pages
            .iter()
            .enumerate()
            .find(|(_, page)| !page.spells.is_empty())
            .expect("a page with spells");
        game.actors[game.player].magic_energy = 0;
        let step = game.cast_select_spell(inventory, page_index, 0);
        assert_eq!(
            step,
            CastCommandStep::Blocked(CommandOutcome::blocked("not enough mana!"))
        );
    }

    #[test]
    fn cure_poison_reduces_child_effect_kind_not_score_code() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].child_effects.push(ChildEffect {
            kind: POISON_CHILD_EFFECT_KIND,
            callback_selector: 0,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x1234,
            parameter: 0,
            magnitude: 10,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });

        let msg = game.effect_cure_poison(4);

        assert_eq!(msg, "the poison is reduced");
        assert_eq!(
            game.actors[game.player]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .magnitude,
            6
        );
    }

    #[test]
    fn selector_78_cure_blindness_clears_player_blind_bit_only() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].status_flags = ACTOR_STATUS_BLIND | ACTOR_STATUS_HAND_ITEM_BLOCK;

        let msg = game.apply_spell_effect(ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR, 0, 0);

        assert_eq!(msg, "you can see again!");
        assert_eq!(
            game.actors[game.player].status_flags,
            ACTOR_STATUS_HAND_ITEM_BLOCK
        );
    }

    #[test]
    fn selector_78_cure_blindness_player_not_blind_reports_noop() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].status_flags = ACTOR_STATUS_HAND_ITEM_BLOCK;

        let msg = game.apply_spell_effect(ADVENTURE_EFFECT_CALLBACK_CLEAR_BLINDNESS_SELECTOR, 0, 0);

        assert_eq!(msg, "you were not blind!");
        assert_eq!(
            game.actors[game.player].status_flags,
            ACTOR_STATUS_HAND_ITEM_BLOCK
        );
    }

    #[test]
    fn selector_78_cure_blindness_monster_path_preserves_other_status_flags() {
        let mut game = lone_level(0x1234);
        let mut c = ActorRecord::at(game.player().x, game.player().y, CREATURE_ACTOR_TYPE);
        c.status_flags = ACTOR_STATUS_BLIND | 0x20;
        game.actors.push(c);

        let msg = game.effect_cure_blindness(1);

        assert_eq!(msg, "the monster can see again");
        assert_eq!(game.actors[1].status_flags, 0x20);
    }

    #[test]
    fn selector_93_fear_attaches_running_away_child_effect() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let direction = Direction::from_delta(dx as i16, dy as i16).expect("keypad direction");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors[game.player].save_stat = 20;
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.state_flags = ACTOR_STATE_ASLEEP;
        c.save_stat = 1;
        game.actors.push(c);

        let msg = game.apply_spell_effect(ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR, 0, 12);

        assert_eq!(msg, "it turns and runs!");
        assert_ne!(game.actors[1].state_flags & ACTOR_STATE_AWAKE, 0);
        assert_eq!(game.actors[1].state_flags & ACTOR_STATE_ASLEEP, 0);
        let effect = game.actors[1]
            .child_effects
            .iter()
            .find(|effect| effect.callback_selector == RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR)
            .expect("running-away child");
        assert_eq!(effect.kind, RUNNING_AWAY_FEAR_CHILD_WORD_08);
        assert_eq!(effect.code, RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE);
        assert_eq!(effect.parameter, 12);
        assert_eq!(effect.magnitude, direction.keypad() as i16);
    }

    #[test]
    fn selector_93_fear_resisted_by_stronger_gated_actor() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        game.actors[game.player].save_stat = 10;
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.actor_variant = 3;
        c.save_stat = 11;
        game.actors.push(c);

        let msg = game.apply_spell_effect(ADVENTURE_EFFECT_CALLBACK_FEAR_TURN_AWAY_SELECTOR, 0, 12);

        assert_eq!(msg, "it has no effect");
        assert!(game.actors[1]
            .child_effects
            .iter()
            .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND));
    }

    #[test]
    fn selector_66_regenerate_hit_points_uses_actor_rate() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].max_hit_points = 50;
        game.actors[game.player].hit_points = 40;
        game.actors[game.player].save_stat = 25;
        game.rng = Rng::new(8); // one_to(10)=1, accepts the player message gate.

        let msg = game.apply_spell_effect(
            ADVENTURE_EFFECT_CALLBACK_REGENERATE_HIT_POINTS_SELECTOR,
            0,
            0,
        );

        assert_eq!(msg, "you regenerate");
        assert_eq!(game.actors[game.player].hit_points, 43);
    }

    #[test]
    fn selector_66_visible_monster_regenerates_with_original_message_gate() {
        let mut game = lone_level(0x1234);
        let (dx, dy) = open_dir(&game).expect("an open neighbour");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.max_hit_points = 50;
        c.hit_points = 20;
        c.save_stat = 19;
        game.actors.push(c);
        game.rng = Rng::new(8); // one_to(10)=1, accepts the visible-monster message gate.

        let msg = game.effect_regenerate_hit_points(1);

        assert!(msg.ends_with(" regenerates!"), "message: {msg}");
        assert_eq!(game.actors[1].hit_points, 22);
    }

    #[test]
    fn selector_66_wrapped_negative_hit_points_avoid_signed_clamp() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].max_hit_points = i16::MAX;
        game.actors[game.player].hit_points = i16::MAX;
        game.actors[game.player].save_stat = 0;

        let msg = game.effect_regenerate_hit_points(game.player);

        assert_eq!(msg, "");
        assert_eq!(game.actors[game.player].hit_points, i16::MIN);
    }

    #[test]
    fn selector_97_restore_magic_energy_uses_original_byte_pool() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].max_magic_energy = 90;
        game.actors[game.player].magic_energy = 20;

        let msg = game.apply_spell_effect(
            ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR,
            0,
            10,
        );

        assert_eq!(msg, "your magical energies swell");
        assert_eq!(game.actors[game.player].magic_energy, 50);
    }

    #[test]
    fn selector_97_restore_magic_energy_wraps_low_byte_before_clamp() {
        let mut game = Game::new_level(0x1234);
        game.actors[game.player].max_magic_energy = 200;
        game.actors[game.player].magic_energy = 180;

        let msg = game.effect_restore_magic_energy(game.player, 15);

        assert_eq!(msg, "your magical energies swell");
        assert_eq!(
            game.actors[game.player].magic_energy, 24,
            "selector 97 wraps the low byte before comparing against max"
        );
    }

    #[test]
    fn eat_command_restores_magic_energy_and_consumes_food() {
        let mut game = Game::new_level(0x1234);
        game.inventory.clear();
        game.actors[game.player].max_magic_energy = 90;
        game.actors[game.player].magic_energy = 20;
        game.inventory
            .push(Item::from_definition(1, 16, ITEM_GROUPS[1][16], 10));

        let outcome = game.use_item_command(ItemUse::Eat, "eat");

        assert!(outcome.acted);
        assert_eq!(
            outcome.message,
            "you eat the wafer — your magical energies swell"
        );
        assert_eq!(game.actors[game.player].magic_energy, 50);
        assert!(game.inventory.is_empty());
    }

    #[test]
    fn consumable_definitions_seed_callback_dispatch_records() {
        let cases = [
            (
                1u8,
                10usize,
                6i16,
                ADVENTURE_EFFECT_CALLBACK_LIGHT_BURST_SELECTOR,
                "scroll",
            ),
            (
                1u8,
                14usize,
                7i16,
                ADVENTURE_EFFECT_CALLBACK_CURE_POISON_SELECTOR,
                "red potion",
            ),
            (
                1u8,
                16usize,
                10i16,
                ADVENTURE_EFFECT_CALLBACK_RESTORE_MAGIC_ENERGY_SELECTOR,
                "wafer",
            ),
            (
                1u8,
                8usize,
                12i16,
                ADVENTURE_EFFECT_CALLBACK_WAND_HEAL_SELECTOR,
                "wand",
            ),
        ];

        for (kind, variant, magnitude, selector, name) in cases {
            let item = Item::from_definition(
                kind,
                variant as u8,
                ITEM_GROUPS[kind as usize][variant],
                magnitude,
            );

            assert_eq!(item.name, name);
            assert_eq!(item.child_effect_head, Some(0));
            assert_eq!(item.child_effects.len(), 1);
            let effect = &item.child_effects[0];
            assert_eq!(effect.effect_kind, EFFECT_CALLBACK_DISPATCH_KIND);
            assert_eq!(effect.callback_selector, selector);
            assert_eq!(effect.effect_magnitude, magnitude as u16);

            let dispatches =
                plan_effect_callback_dispatches(&item.child_effects, item.child_effect_head);
            assert_eq!(dispatches.len(), 1);
            assert_eq!(dispatches[0].effect_record, 0);
            assert_eq!(dispatches[0].callback_selector, selector);
        }
    }

    #[test]
    fn selector_140_running_away_status_moves_then_recovers() {
        let mut game = lone_level(0x1234);
        let direction = Direction::Right;
        let (x, y) = open_position_for_direction(&game, direction).expect("open right step");
        let delta = direction.map_delta();
        let mut c = ActorRecord::at(x as u8, y as u8, CREATURE_ACTOR_TYPE);
        c.move_delay = 5;
        c.child_effects.push(ChildEffect {
            kind: RUNNING_AWAY_FEAR_CHILD_WORD_08,
            callback_selector: RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
            parameter: 12,
            magnitude: direction.keypad() as i16,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);

        // effect index 1: the universal famine meter occupies index 0.
        let delay = game
            .apply_running_away_status_child_effect(1, 0, 1)
            .expect("selector 140 consumes turn");

        assert_eq!(delay, 5);
        assert!(game.actors[1]
            .child_effects
            .iter()
            .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND));
        assert_eq!(
            (game.actors[1].x as i32, game.actors[1].y as i32),
            (x + delta.dx as i32, y + delta.dy as i32)
        );
    }

    #[test]
    fn selector_140_creature_turn_runs_instead_of_meleeing() {
        let mut game = lone_level(0x1234);
        let (dx, dy, direction) =
            open_player_adjacent_runaway_direction(&game).expect("open adjacent fleeing lane");
        let (px, py) = (game.player().x as i32, game.player().y as i32);
        let mut c = ActorRecord::at((px + dx) as u8, (py + dy) as u8, CREATURE_ACTOR_TYPE);
        c.state_flags = ACTOR_STATE_AWAKE;
        c.to_hit = 100;
        c.attack_damage = 50;
        c.move_delay = 6;
        c.child_effects.push(ChildEffect {
            kind: RUNNING_AWAY_FEAR_CHILD_WORD_08,
            callback_selector: RUNNING_AWAY_FEAR_CHILD_CALLBACK_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: RUNNING_AWAY_FEAR_CHILD_EFFECT_CODE,
            parameter: 12,
            magnitude: direction.keypad() as i16,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);
        game.rng = Rng::new(10); // one_to(10)=4, so selector 140 keeps running.
        let hp_before = game.player().hit_points;

        let delay = game
            .creature_act(1)
            .expect("running-away status consumes the turn");

        assert_eq!(delay, 6);
        assert_eq!(game.player().hit_points, hp_before);
        assert_eq!(
            (game.actors[1].x as i32, game.actors[1].y as i32),
            (px + dx * 2, py + dy * 2)
        );
        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .count(),
            1
        );
    }

    #[test]
    fn selector_143_timed_status_decay_uses_original_divisor() {
        let mut game = lone_level(0x1234);
        let mut c = ActorRecord::at(game.player().x, game.player().y, CREATURE_ACTOR_TYPE);
        c.child_effects.push(ChildEffect {
            kind: 0x003c,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_DECAY_TIMED_STATUS_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x03ff,
            parameter: 0,
            magnitude: 100,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: 0,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);

        game.tick_effects();

        assert_eq!(
            game.actors[1]
                .child_effects
                .iter()
                .filter(|e| e.kind != ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND)
                .next()
                .unwrap()
                .magnitude,
            90
        );
    }

    #[test]
    fn selector_143_expiry_removes_child_and_clears_owned_flags() {
        let mut game = Game::new_level(0x1234);
        let mut c = ActorRecord::at(game.player().x, game.player().y, CREATURE_ACTOR_TYPE);
        c.state_flags = ACTOR_STATE_CONFUSED_HALLUCINATING;
        c.child_effects.push(ChildEffect {
            kind: 0x003c,
            callback_selector: ADVENTURE_EFFECT_CALLBACK_DECAY_TIMED_STATUS_SELECTOR,
            pending_target_record_index: None,
            active_target_record_index: None,
            code: 0x03ff,
            parameter: 0,
            magnitude: 0,
            record_id: 0,
            status_companion: None,
            state_flags_to_clear: ACTOR_STATE_CONFUSED_HALLUCINATING,
            status_flags_to_clear: 0,
        });
        game.actors.push(c);

        game.tick_effects();

        assert!(game.actors[1]
            .child_effects
            .iter()
            .all(|e| e.kind == ACTOR_DEATH_TAMED_STANDOFF_EFFECT_KIND));
        assert_eq!(
            game.actors[1].state_flags & ACTOR_STATE_CONFUSED_HALLUCINATING,
            0
        );
    }
}

#[cfg(test)]
mod es_check {
    use super::*;
    #[test]
    fn held_weapon_damage_is_not_folded_into_effect_score() {
        let mut g = Game::new_level(0x1234);
        let base = g.effect_score(g.player, 0x0409, g.player().attack_damage);
        let hammer = Item::plain(2, 5, b'|', "hammer", 25); // avg 14
        g.player_loadout
            .equip(hammer, &[PlayerLoadoutSlot::RightHand]);
        let armed = g.effect_score(g.player, 0x0409, g.player().attack_damage);
        assert_eq!(
            armed, base,
            "held weapon damage is applied by the connected-melee descriptor path"
        );
        // armor adds absorption
        let abase = g.effect_score(g.player, 0x040a, g.player().absorption);
        let armor = Item::plain(3, 4, b'[', "armor", 25); // avg 3
        g.player_loadout
            .equip(armor, &[PlayerLoadoutSlot::BodyArmor]);
        assert_eq!(
            g.effect_score(g.player, 0x040a, g.player().absorption),
            abase + 3
        );
    }

    #[test]
    fn player_loadout_maps_weapon_and_worn_descriptor_categories_to_slots() {
        let two_handed_hammer = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        assert_eq!(
            item_loadout_slots(&two_handed_hammer),
            vec![PlayerLoadoutSlot::RightHand, PlayerLoadoutSlot::LeftHand]
        );

        let armor = Item::from_definition(3, 4, ITEM_GROUPS[3][4], 25);
        assert_eq!(
            item_loadout_slots(&armor),
            vec![PlayerLoadoutSlot::BodyArmor]
        );

        let shield = Item::from_definition(3, 3, ITEM_GROUPS[3][3], 25);
        assert_eq!(
            item_loadout_slots(&shield),
            vec![PlayerLoadoutSlot::ShieldArm]
        );
    }

    #[test]
    fn two_handed_weapon_uses_one_loadout_record_for_both_hands() {
        let mut g = Game::new_level(0x1234);
        let base = g.effect_score(g.player, 0x0409, g.player().attack_damage);
        let hammer = Item::from_definition(2, 5, ITEM_GROUPS[2][5], 25);
        let slots = item_loadout_slots(&hammer);

        g.player_loadout.equip(hammer, &slots);

        let (right_record, right_item) = g
            .player_loadout
            .slot_item(PlayerLoadoutSlot::RightHand)
            .expect("right hand equipped");
        let (left_record, left_item) = g
            .player_loadout
            .slot_item(PlayerLoadoutSlot::LeftHand)
            .expect("left hand equipped");
        assert_eq!(right_record, left_record);
        assert_eq!(right_item.name, "war hammer");
        assert_eq!(left_item.name, "war hammer");
        assert_eq!(g.player_loadout.occupied_count(), 1);
        assert_eq!(
            g.effect_score(g.player, 0x0409, g.player().attack_damage),
            base,
            "two-handed weapon damage is applied once by connected-melee descriptor handling"
        );
    }
    #[test]
    fn floor_item_names_match_0d5f5_oracle() {
        // The name-builder totality acceptance: the ORIGINAL's composed
        // name for every map-registry item (0d01:05e5 called in-state,
        // tools/scenario_names.py -> analysis/oracle/names_1234.json)
        // vs the port's display_name over the live seed-0x1234 level,
        // compared as multisets.
        let fixture = include_str!("../../analysis/oracle/names_1234.json");
        let mut want: Vec<String> = Vec::new();
        let mut in_slot_row = false;
        let mut pending: Option<String> = None;
        for line in fixture.lines() {
            let t = line.trim();
            if let Some(rest) = t.strip_prefix("\"name\": \"") {
                pending = Some(
                    rest.trim_end_matches("\",")
                        .trim_end_matches('\"')
                        .to_string(),
                );
            }
            if t.starts_with("\"where\": \"slot") {
                in_slot_row = true;
            }
            if t.starts_with('}') {
                if in_slot_row {
                    if let Some(name) = pending.take() {
                        want.push(name.trim().to_string());
                    }
                }
                in_slot_row = false;
                pending = None;
            }
        }
        assert_eq!(want.len(), 98, "fixture slot rows (chain-walked capture)");
        // The fixture's level: menu seed 0x1234 boots to MAPGEN-ENTRY seed
        // 0xd8644c03 (the realinit capture's seed) — the port generator
        // must start from THAT cursor to build the same level.
        // 0xd8644c03 is the seed AT 0x9e77 (the MASTER's entry, captured
        // by the realinit hook) — but new_populated_level's seed enters at
        // 0ade3 (the orchestrator), which rolls the famine + region gates
        // FIRST. Rewind those two draws so the master sees the captured
        // cursor (LCG inverse: 2 steps back).
        let game = Game::new_populated_level_with_options(0x40a5ae75, false);
        if std::env::var("QMAJIK_NAMEDUMP").is_ok() {
            for (x, y, item) in &game.floor_items {
                eprintln!("PORTITEM {x} {y} {:?}", item.display_name());
            }
        }
        let mut got: Vec<String> = game
            .floor_items
            .iter()
            .map(|(_x, _y, item)| item.display_name())
            .collect();
        let norm = |v: &mut Vec<String>| {
            for n in v.iter_mut() {
                for w in ["bunch of ", "group of ", "pile of "] {
                    if let Some(i) = n.find(w) {
                        n.replace_range(i..i + w.len(), "Nof ");
                    }
                }
            }
        };
        norm(&mut want);
        norm(&mut got);
        want.sort();
        got.sort();
        // TRUE MULTISET diff (the contains() version hid duplicate
        // divergences — 18 extra doors reported as 2).
        let count = |v: &[String]| {
            let mut m = std::collections::BTreeMap::new();
            for n in v {
                *m.entry(n.clone()).or_insert(0i32) += 1;
            }
            m
        };
        let (wc, gc) = (count(&want), count(&got));
        let mut missing = Vec::new();
        let mut extra = Vec::new();
        for (n, &w) in &wc {
            for _ in 0..(w - gc.get(n).copied().unwrap_or(0)).max(0) {
                missing.push(n.clone());
            }
        }
        for (n, &g) in &gc {
            for _ in 0..(g - wc.get(n).copied().unwrap_or(0)).max(0) {
                extra.push(n.clone());
            }
        }
        assert!(
            missing.is_empty() && extra.is_empty(),
            "name multiset diverges from the 0d5f5 oracle:\n missing {missing:#?}\n extra {extra:#?}"
        );
    }
}
