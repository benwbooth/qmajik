//! Direct translation of `recomp/source/worldsys.c`.
//!
//! The module keeps the recovered translation-unit boundary while replacing
//! serialized tables, list-table indices, and raw pointers with semantic Rust
//! records. Calls owned by other C units are explicit in [`WorldGameServices`].

use crate::model::{
    Actor, ActorModes, ActorStateFlags, Arena, EffectHandler, EffectRecord, EffectTag, GameInt,
    GameState, GameWord, Id, Item, ItemCatalog, ItemFlags, ItemKindCapabilities, ItemVariant,
    Position, TerrainKind,
};
use crate::platform::{KeyInput, MessageSink, RandomSource};

const RANDOM_TEXT_CHARACTER_BASE: u8 = b'@';
const RANDOM_TEXT_CHARACTER_COUNT: GameInt = 58;
const GEM_CHAIN_REQUIRED_VARIANT: u8 = 7;
const GEM_CHAIN_REQUIRED_FOLLOWERS: usize = 13;

const EFFECT_ENCHANTMENT: u16 = 4;
const EFFECT_QUANTITY: u16 = 10;
const EFFECT_ITEM_CHARGES: u16 = 12;
const EFFECT_ADJECTIVE: u16 = 28;
const EFFECT_SUFFIX: u16 = 45;
const EFFECT_CLOSED_CONTAINER: u16 = 84;
const EFFECT_CONCEALED_ITEM: u16 = 85;
const EFFECT_CURSE_INVERSION: u16 = 128;
const EFFECT_CONFUSION: u16 = 137;
const EFFECT_CORPSE: u16 = 141;
const EFFECT_BROKEN: u16 = 142;
const EFFECT_SECOND_NAME_OVERRIDE: u16 = 148;
const EFFECT_FIRST_NAME_OVERRIDE: u16 = 149;
const EFFECT_POWER_BONUS: u16 = 155;
const EFFECT_KNOWLEDGE: u16 = 168;
const EFFECT_ARMOUR: u16 = 1_034;
const EFFECT_TO_HIT_BONUS: u16 = 153;
const EFFECT_DAMAGE_BONUS: u16 = 154;
const BURNING_EFFECT: u16 = 32_768 | 18;
const MASTER_VARIANT_MARK: u16 = 32_768;

const TAG_TO_HIT_BONUS: u16 = 1_032;
const TAG_DAMAGE_BONUS: u16 = 1_033;
const TAG_ARMOUR_OR_POWER: u16 = 1_034;
const TAG_CONCEALED_ITEM: u16 = 1_043;
const TAG_SPELL_LIBRARY: u16 = 1_124;

const DESCRIPTOR_HAS_ARMOUR_DICE: u16 = 512;
const DESCRIPTOR_MAY_BE_BLESSED: u16 = 1_024;
const DESCRIPTOR_WITHHOLDS_APPRAISAL: u16 = 1_024;
const DESCRIPTOR_HAS_QUANTITY_DICE: u16 = 2_048;
const DESCRIPTOR_ANCHORS_PILE: u16 = 32_768;
const DESCRIPTOR_QUANTITY_DICE_MASK: GameWord = u8::MAX as GameWord;

const ITEM_QUANTITY_LABEL_ROLL_FACES: GameInt = 60;
const ITEM_QUANTITY_LABEL_THRESHOLD: GameInt = 21;
const ITEM_IDENTIFY_LEVEL_ADVANTAGE: GameInt = 7;
const ITEM_MATERIAL_TIN: GameInt = 0;
const ITEM_MATERIAL_STEEL: GameInt = 2;
const ITEM_MATERIAL_WOOD: GameInt = 36;
const ITEM_MATERIAL_IRON: GameInt = 46;
const ITEM_MATERIAL_SILVER: GameInt = 54;

const DOOR_ITEM_CLASS: u8 = 9;
const DOOR_ITEM_KIND: u8 = 4;
const GUARANTEED_DOOR_LEVEL_LIMIT: GameInt = 40;
const DOOR_ROLL_FACES: GameInt = 20;
const DOOR_PLACEMENT_THRESHOLD: GameInt = 16;
const FIXED_PROPERTY_LEVEL_LIMIT: GameInt = 6;
const COMMON_PROPERTY_THRESHOLD: GameInt = 15;

const RUBBLE_GLYPH: GameInt = 250;
const WALL_GLYPH: GameInt = 219;
const CONFUSION_GLYPH_FACES: GameInt = 58;
const CONFUSION_GLYPH_BASE: GameInt = 64;

const FACTORY_MINIMUM_LEVEL: GameInt = 1;
const FACTORY_MAXIMUM_LEVEL: GameInt = 30;
const FACTORY_GRADE_PER_QUALITY: u8 = 10;
const FACTORY_QUALITY_BASE: u8 = 2;
const FACTORY_PLAIN_QUALITY: u8 = 10;
const FACTORY_QUANTITY_ROLL_FACES: GameInt = 4;
const FACTORY_BONUS_ROLL_FACES: GameInt = 20;
const FACTORY_BONUS_ROLL_UNDER: GameInt = 14;
const FACTORY_CHAIN_STOPS_UNDER: GameInt = 11;
const FACTORY_BONUS_MINIMUM_LEVEL: GameInt = 3;
const FACTORY_POWER_LEVEL_DIVISOR: GameInt = 4;
const FACTORY_BLESSED_ROLL_FACES: GameInt = 3;
const FACTORY_BLESSED_LEVEL_DIVISOR: GameInt = 3;
const FACTORY_TO_HIT_MULTIPLIER: GameInt = 2;
const FACTORY_EXCLUDED_CLASS_LOW: u8 = 4;
const FACTORY_EXCLUDED_CLASS_HIGH: u8 = 6;

const STOCK_FIRST_DEPTH_BAND: GameInt = 5;
const STOCK_SECOND_DEPTH_BAND: GameInt = 15;
const STOCK_THIRD_DEPTH_BAND: GameInt = 30;
const STOCK_FIRST_COMMON_CHANCE: GameInt = 15;
const STOCK_SECOND_COMMON_CHANCE: GameInt = 30;
const STOCK_THIRD_COMMON_CHANCE: GameInt = 50;
const STOCK_DEEPEST_COMMON_CHANCE: GameInt = 75;
const STOCK_PRIMARY_CLASS_CHANCE: GameInt = 75;
const STOCK_SECONDARY_CLASS_CHANCE: GameInt = 51;
const STOCK_ITEMS_PER_LEVEL: GameInt = 8;
const STOCK_BASE_ITEMS: GameInt = 10;
const STOCK_MAXIMUM_ITEMS: GameInt = 40;
const STOCK_SPECIAL_LEVEL_LIMIT: GameInt = 6;
const STOCK_SPECIAL_ROLL_FACES: GameInt = 50;
const STOCK_SPECIAL_ROLL_UNDER: GameInt = 3;
const STOCK_ITEM_LEVEL_ROLL_FACES: GameInt = 8;
const STOCK_ITEM_LEVEL_MULTIPLIER: GameInt = 3;
const STOCK_ITEM_LEVEL_DIVISOR: GameInt = 5;
const STOCK_ITEM_LEVEL_ADJUSTMENT: GameInt = 4;
const STOCK_PILE_ROLL_FACES: GameInt = 4;
const STOCK_PILE_LEVEL_DIVISOR: GameInt = 5;
const STOCK_CONCEAL_ROLL_FACES: GameInt = 20;
const STOCK_CONCEAL_RUBBLE_UNDER: GameInt = 11;
const PERCENT_ROLL_FACES: GameInt = 100;
const STOCK_PRIMARY_ITEM_CLASS: u8 = 1;
const STOCK_SECONDARY_ITEM_CLASS: u8 = 2;
const STOCK_TERTIARY_ITEM_CLASS: u8 = 3;
const STOCK_EARLY_SPECIAL_ITEM_CLASS: u8 = 4;
const STOCK_NEVER_BURY_ITEM_CLASS: u8 = 8;
const STOCK_ALTERNATE_CLASS_ROLL_FACES: GameInt = 6;
const STOCK_ALTERNATE_CLASS_BASE: GameInt = 2;
const STOCK_ALTERNATE_PRIMARY_RESULT: GameInt = 3;
const STOCK_EARLY_SPECIAL_KIND: usize = 13;
const STOCK_EARLY_PRIMARY_KIND: usize = 18;

const HOARD_COLLAPSE_OVER: GameInt = 8;
const HOARD_COLLAPSED_COUNT: GameInt = 1;
const HOARD_CLASS_ROLL_FACES: GameInt = 8;
const HOARD_COMMON_CLASS_MAXIMUM: usize = 4;
const HOARD_COIN_CLASS: usize = 7;

const SPELLBOOK_DIVINE: u16 = 1;
const SPELLBOOK_ARCANE: u16 = 2;
const SPELLBOOK_ITEM_CLASS: u8 = 1;
const SPELLBOOK_ITEM_KIND: usize = 11;
const SPELLBOOK_ANCHOR_VARIANT: usize = 0;
const SPELLBOOK_FOLLOWER_VARIANT: usize = 3;
const SPELLBOOK_ITEM_LEVEL: GameInt = 1;
const SPELLBOOK_TITLE_FOLLOWERS: usize = 8;
const SPELLBOOK_MAXIMUM_LEVELS: usize = 7;
const SPELLBOOK_DIVINE_TITLE: GameInt = 7;
const SPELLBOOK_ARCANE_TITLE: GameInt = 8;
const SPELLBOOK_TRADITION_SHIFT: u32 = 6;
const SPELLBOOK_SELECTION_THRESHOLD: GameInt = 50;

const MATERIAL_REACTION_ROLL_FACES: GameInt = 20;
const MATERIAL_REACTION_POISON_THRESHOLD: GameInt = 3;
const SILVER_VULNERABILITY_EFFECT: u16 = 156;
const IRON_VULNERABILITY_EFFECT: u16 = 159;
const WOOD_VULNERABILITY_EFFECT: u16 = 160;

/// Calls made by `worldsys.c` whose implementations belong to other recovered
/// translation units. Tests supply observable implementations; the completed
/// game wires these methods to their same-named Rust modules.
pub trait WorldGameServices: RandomSource + MessageSink + KeyInput {
    /// Test whether a position lies inside the allocated dungeon map.
    fn position_in_bounds(&mut self, game: &GameState, position: Position) -> bool;
    /// Link an item into the floor-object chain at its stored position.
    fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Option<Position>);
    /// Test line of sight from an actor to a map coordinate.
    fn can_see_coordinate(
        &mut self,
        game: &GameState,
        actor: Id<Actor>,
        position: Position,
    ) -> bool;
    /// Trigger the context-sensitive action attached to a special object.
    fn activate_special_object(&mut self, game: &mut GameState, actor: Id<Actor>);
    /// Produce the display name for a corpse and its original actor form.
    fn format_corpse_name(
        &mut self,
        game: &GameState,
        item: Id<Item>,
        effect: Id<EffectRecord>,
    ) -> String;
    /// Produce the observer-facing name of an actor.
    fn describe_actor(&mut self, game: &mut GameState, actor: Id<Actor>) -> String;
    /// Apply poison.
    fn apply_poison(&mut self, game: &mut GameState, actor: Id<Actor>, effect: EffectRecord);
    /// Roll dice total.
    fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt;
}

/// Gem victory messages.
pub const GEM_VICTORY_MESSAGES: [&str; 3] = [
    "you have collected all the gems!",
    "you are a winner!!!",
    "please retire this character",
];

/// The item factory's byte clear (image 0xD5D1; catalog 17).
/// C: `worldsys.c::clear_bytes`.
///
/// The C function accepted a pointer and byte count. A mutable slice carries
/// the same range explicitly and cannot clear beyond its owner.
// @c-function clear_bytes
pub fn clear_bytes(bytes: &mut [u8]) {
    bytes.fill(0);
}

/// Replace every character of a string with a random one from the
/// 58-character run starting at '@' (image 0xDECF).
/// C: `worldsys.c::randomize_text`.
///
/// Replace every byte of the logical string with the original 58-character
/// run immediately after `@`. The C terminator is excluded from the Rust
/// slice.
// @c-function randomize_text
pub fn randomize_text(random: &mut impl RandomSource, text: &mut [u8]) {
    for character in text {
        let choice = random.random_below(RANDOM_TEXT_CHARACTER_COUNT);
        *character = RANDOM_TEXT_CHARACTER_BASE + choice as u8;
    }
}

/// Accept an item-factory callback invocation that intentionally needs no work.
/// C: `worldsys.c::no_op_item_factory_callback`.
///
/// This is a genuine recovered callback whose contract is to accept the
/// factory context and report success without changing it.
// @c-function no_op_item_factory_callback
pub const fn no_op_item_factory_callback(_callback_context: GameInt) -> GameInt {
    0
}

/// Count the leading variants whose rank is available at `maximum_rank`.
/// C: `worldsys.c::count_entries_within_rank`.
// @c-function count_entries_within_rank
pub fn count_entries_within_rank(
    descriptors: &[ItemVariant],
    level: GameInt,
    maximum: usize,
) -> usize {
    descriptors
        .iter()
        .take(maximum)
        .take_while(|descriptor| GameInt::from(descriptor.rank) <= level)
        .count()
}

/// Return the number of structured enchantment choices on a variant.
/// C: `worldsys.c::count_paired_entries`.
///
/// The C catalog stored every enchantment choice as a word followed by a
/// separator word. `ItemVariant::enchantments` removes that serialized
/// separator, so its length is the recovered choice count.
// @c-function count_paired_entries
pub fn count_paired_entries(descriptor: &ItemVariant, _generation_level: GameInt) -> usize {
    descriptor.enchantments.len()
}

/// Return the number of item kinds defined for one top-level class.
/// C: `worldsys.c::count_table_entries`.
// @c-function count_table_entries
pub fn count_table_entries(catalog: &ItemCatalog, item_class: u8) -> usize {
    catalog.kinds(item_class).len()
}

/// Count property groups whose first template is within the item level.
/// C: `worldsys.c::count_groups_within_rank`.
///
/// Property groups remain ordered by minimum rank. As in C, the first group
/// that exceeds the requested level ends the scan.
// @c-function count_groups_within_rank
pub fn count_groups_within_rank(
    _catalog: &ItemCatalog,
    descriptor: &ItemVariant,
    maximum_level: GameInt,
) -> usize {
    descriptor
        .property_groups
        .iter()
        .take_while(|group| {
            group
                .first()
                .and_then(|recipe| recipe.first())
                .is_some_and(|template| template.magnitude <= maximum_level)
        })
        .count()
}

/// Return the word offset of one property group in the zero-ended list.
/// C: `worldsys.c::position_of_group`.
///
/// C returned an offset into a zero-delimited word array. The native catalog
/// stores property groups directly, so the semantic result is the selected
/// group itself. `wanted_group` retains the original one-based convention.
// @c-function position_of_group
pub fn position_of_group(
    descriptor: &ItemVariant,
    wanted_group: usize,
) -> Option<crate::model::PropertyGroup> {
    wanted_group
        .checked_sub(1)
        .and_then(|index| descriptor.property_groups.get(index))
        .copied()
}

/// Effect-chain tail insertion used by item and spell generation.
/// C: `worldsys.c::attach_generation_record`.
///
/// Append an effect at the tail of an intrusive chain and retain the supplied
/// flags on the appended record.
// @c-function attach_generation_record
pub fn attach_generation_record(
    records: &mut Arena<EffectRecord>,
    head: &mut Option<Id<EffectRecord>>,
    record: Id<EffectRecord>,
    flags: GameWord,
) {
    records.get_mut(record).flags.insert(flags);
    records.get_mut(record).next = None;

    let Some(mut tail) = *head else {
        records.get_mut(record).previous = None;
        *head = Some(record);
        return;
    };

    while let Some(next) = records.get(tail).next {
        tail = next;
    }
    records.get_mut(record).previous = Some(tail);
    records.get_mut(tail).next = Some(record);
}

/// Allocate and prepend one effect record in pool-header field order.
/// C: `worldsys.c::attach_item_effect`.
///
/// Allocate one effect and prepend it to the item's intrusive effect chain.
// @c-function attach_item_effect
pub fn attach_item_effect(
    game: &mut GameState,
    item: Id<Item>,
    kind: u16,
    strength: GameInt,
    magnitude: GameInt,
    tag: EffectTag,
    handler: EffectHandler,
) -> Id<EffectRecord> {
    let mut head = game.items.get(item).effects;
    let effect = game.effects.prepend(
        &mut head,
        EffectRecord {
            kind,
            strength,
            magnitude,
            tag,
            handler,
            ..EffectRecord::default()
        },
    );
    game.items.get_mut(item).effects = head;
    effect
}

fn effect_magnitude_sum(
    records: &Arena<EffectRecord>,
    mut cursor: Option<Id<EffectRecord>>,
    matches: impl Fn(&EffectRecord) -> bool,
) -> GameInt {
    let mut total: GameInt = 0;
    while let Some(effect_id) = cursor {
        let effect = records.get(effect_id);
        if matches(effect) {
            total = total.wrapping_add(effect.magnitude);
        }
        cursor = effect.next;
    }
    total
}

fn append_property_chain(
    game: &mut GameState,
    item: Id<Item>,
    recipe: crate::model::PropertyRecipe,
    item_level: GameInt,
) {
    for (index, template) in recipe.iter().copied().enumerate() {
        let action = template
            .effect
            .action_definition()
            .and_then(|id| game.type_catalog.action(id));
        let effect = game.effects.insert(EffectRecord {
            kind: template.effect.record_kind(),
            strength: action.map_or(0, |definition| definition.strength as GameInt),
            magnitude: if action.is_some() {
                item_level
            } else {
                template.magnitude
            },
            tag: template.into_tag.record_tag(),
            handler: template.into_handler,
            ..EffectRecord::default()
        });
        let flags = u16::from(index + 1 < recipe.len());
        let mut head = game.items.get(item).effects;
        attach_generation_record(&mut game.effects, &mut head, effect, flags);
        game.items.get_mut(item).effects = head;
    }
}

/// Build one concrete item and its generated effect/property chains.
/// C: `worldsys.c::manufacture_item`.
///
/// The C API used `-1` for random selections and offsets into serialized word
/// arrays. Rust uses `None` for random choices and structured zero-based
/// indices for variants, enchantments, and property groups.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct ItemManufactureRequest {
    /// Top-level catalog family, such as weapons, armour, or fixtures.
    pub item_class: u8,
    /// Semantic kind discriminator used by the recovered rules.
    pub kind: Option<usize>,
    /// Catalog variant selecting the concrete form.
    pub variant: Option<usize>,
    /// Generation strength used to filter rank-gated variants and properties.
    pub level: GameInt,
    /// Forced enchantment choice, or `None` to use the recovered random table.
    pub enchantment: Option<usize>,
    /// Forced generated-property group, or `None` to select by rank and RNG.
    pub property_group: Option<usize>,
}

// @c-function manufacture_item
/// Resolve random request members, allocate the item, and attach catalog effects.
pub fn manufacture_item(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    request: ItemManufactureRequest,
) -> Option<Id<Item>> {
    let item_level = request
        .level
        .clamp(FACTORY_MINIMUM_LEVEL, FACTORY_MAXIMUM_LEVEL);
    let kind_index = request.kind.unwrap_or_else(|| {
        (services
            .random_below(count_table_entries(&game.item_catalog, request.item_class) as GameInt)
            - 1) as usize
    });
    let kind_entry = game.item_catalog.kinds(request.item_class)[kind_index].clone();
    let chosen_variant = match request.variant {
        Some(index) => index,
        None => {
            let limit = usize::from(kind_entry.random_variant_limit);
            let available = count_entries_within_rank(kind_entry.variants, item_level, limit);
            if available == 0 {
                return None;
            }
            (services.random_below(available as GameInt) - 1) as usize
        }
    };
    let descriptor = kind_entry.variants.get(chosen_variant)?.clone();

    let item = game.items.insert(Item {
        level: item_level,
        appearance: descriptor.appearance,
        grade: descriptor.grade,
        variant: chosen_variant as u8,
        item_class: request.item_class,
        kind: kind_index as u8,
        ..Item::default()
    });

    if descriptor.flags & DESCRIPTOR_HAS_ARMOUR_DICE != 0 {
        let dice = descriptor.primary_dice;
        let armour = services.roll_dice_total(dice.base, dice.count, dice.faces);
        attach_item_effect(game, item, EFFECT_ARMOUR, 0, armour, TAG_ARMOUR_OR_POWER, 0);
    }

    let chosen_enchantment = request.enchantment.or_else(|| {
        (!descriptor.enchantments.is_empty()).then(|| {
            (services.random_below(count_paired_entries(&descriptor, item_level) as GameInt) - 1)
                as usize
        })
    });

    let base_quality = if descriptor.grade == 0 {
        FACTORY_PLAIN_QUALITY
    } else {
        descriptor.grade / FACTORY_GRADE_PER_QUALITY + FACTORY_QUALITY_BASE
    };
    game.items.get_mut(item).quality =
        base_quality.wrapping_add(services.random_below(item_level) as u8);

    if let Some(choice_index) = chosen_enchantment {
        if let Some(definition) = descriptor.enchantments.get(choice_index).copied() {
            let quality_bonus = services.roll_dice_total(
                definition.dice.base,
                definition.dice.count,
                definition.dice.faces,
            );
            game.items.get_mut(item).quality = game
                .items
                .get(item)
                .quality
                .wrapping_add(quality_bonus as u8);
            attach_item_effect(
                game,
                item,
                EFFECT_ENCHANTMENT,
                0,
                definition.magnitude,
                0,
                0,
            );
        }
    }

    if descriptor.flags & DESCRIPTOR_HAS_QUANTITY_DICE != 0 {
        let dice_count = GameInt::from((descriptor.flags & DESCRIPTOR_QUANTITY_DICE_MASK) as u8);
        let quantity = services.roll_dice_total(0, dice_count, FACTORY_QUANTITY_ROLL_FACES);
        attach_item_effect(game, item, EFFECT_QUANTITY, 0, quantity, 0, 0);
    }

    if descriptor.flags & DESCRIPTOR_WITHHOLDS_APPRAISAL == 0 {
        game.items.get_mut(item).flags.insert(ItemFlags::APPRAISED);
    }

    let receives_random_properties =
        !(FACTORY_EXCLUDED_CLASS_LOW..=FACTORY_EXCLUDED_CLASS_HIGH).contains(&request.item_class);
    let mut skip_properties = false;
    if receives_random_properties {
        if descriptor.flags & DESCRIPTOR_HAS_ARMOUR_DICE != 0
            && services.random_below(FACTORY_BONUS_ROLL_FACES) < FACTORY_BONUS_ROLL_UNDER
        {
            game.items.get_mut(item).flags.insert(ItemFlags::CURSED);
            let power = if item_level < FACTORY_BONUS_MINIMUM_LEVEL {
                0
            } else {
                services.random_below(item_level / FACTORY_POWER_LEVEL_DIVISOR)
            };
            attach_item_effect(
                game,
                item,
                EFFECT_POWER_BONUS,
                0,
                power,
                TAG_ARMOUR_OR_POWER,
                0,
            );
            skip_properties =
                services.random_below(FACTORY_BONUS_ROLL_FACES) < FACTORY_CHAIN_STOPS_UNDER;
        }

        if !skip_properties
            && descriptor.categories & DESCRIPTOR_MAY_BE_BLESSED != 0
            && services.random_below(FACTORY_BONUS_ROLL_FACES) < FACTORY_BONUS_ROLL_UNDER
        {
            game.items.get_mut(item).flags.insert(ItemFlags::BLESSED);
            let to_hit = if item_level < FACTORY_BONUS_MINIMUM_LEVEL {
                0
            } else {
                (services.random_below(FACTORY_BLESSED_ROLL_FACES)
                    + item_level / FACTORY_BLESSED_LEVEL_DIVISOR)
                    * FACTORY_TO_HIT_MULTIPLIER
            };
            attach_item_effect(
                game,
                item,
                EFFECT_TO_HIT_BONUS,
                0,
                to_hit,
                TAG_TO_HIT_BONUS,
                0,
            );
            let damage = if item_level < FACTORY_BONUS_MINIMUM_LEVEL {
                0
            } else {
                services.random_below(item_level / FACTORY_BLESSED_LEVEL_DIVISOR)
            };
            attach_item_effect(
                game,
                item,
                EFFECT_DAMAGE_BONUS,
                0,
                damage,
                TAG_DAMAGE_BONUS,
                0,
            );
            skip_properties =
                services.random_below(FACTORY_BONUS_ROLL_FACES) < FACTORY_CHAIN_STOPS_UNDER;
        }

        if !skip_properties {
            let selected_group = match request.property_group {
                Some(index) => Some(index),
                None => {
                    let available =
                        count_groups_within_rank(&game.item_catalog, &descriptor, item_level);
                    (available != 0)
                        .then(|| (services.random_below(available as GameInt) - 1) as usize)
                }
            };
            if let Some(group) =
                selected_group.and_then(|index| descriptor.property_groups.get(index))
            {
                for recipe in *group {
                    append_property_chain(game, item, recipe, item_level);
                }
            }
        }
    }

    let effects = game.items.get(item).effects;
    if game
        .effects
        .find_by_kind(effects, EFFECT_CURSE_INVERSION)
        .is_some()
    {
        if game.items.get(item).flags.contains(ItemFlags::CURSED) {
            if let Some(effect) = game.effects.find_by_kind(effects, EFFECT_POWER_BONUS) {
                let magnitude = game.effects.get(effect).magnitude;
                game.effects.get_mut(effect).magnitude = magnitude.wrapping_neg();
            }
        } else if game.items.get(item).flags.contains(ItemFlags::BLESSED) {
            for kind in [EFFECT_TO_HIT_BONUS, EFFECT_DAMAGE_BONUS] {
                if let Some(effect) = game.effects.find_by_kind(effects, kind) {
                    let magnitude = game.effects.get(effect).magnitude;
                    game.effects.get_mut(effect).magnitude = magnitude.wrapping_neg();
                }
            }
        }
    }

    Some(item)
}

/// Carve a doorway square (terrain 3 becomes plain 6, walls 8 are left
/// alone) and usually furnish it with a door item (class 9, kind 4):
/// deep levels skip it one time in five; on shallow levels the door's
/// property group is forced to the common group three times in four.
/// C: `worldsys.c::place_door`.
// @c-function place_door
pub fn place_door(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    position: Position,
    level: GameInt,
) {
    if !services.position_in_bounds(game, position) {
        return;
    }
    let terrain = game.map.cell(position).terrain;
    if terrain == TerrainKind::WALL {
        return;
    }
    if terrain == TerrainKind::WALLED {
        game.map.cell_mut(position).terrain = TerrainKind::PLAIN;
    }
    if level > GUARANTEED_DOOR_LEVEL_LIMIT
        && services.random_below(DOOR_ROLL_FACES) < DOOR_PLACEMENT_THRESHOLD
    {
        return;
    }

    let mut cursor = game.map.cell(position).floor_items;
    while let Some(item) = cursor {
        let record = game.items.get(item);
        if record.item_class == DOOR_ITEM_CLASS && record.kind == DOOR_ITEM_KIND {
            return;
        }
        cursor = record.next;
    }

    let property_group = if level < FIXED_PROPERTY_LEVEL_LIMIT {
        if services.random_below(DOOR_ROLL_FACES) < COMMON_PROPERTY_THRESHOLD {
            Some(0)
        } else {
            Some(1)
        }
    } else {
        None
    };
    if let Some(door) = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class: DOOR_ITEM_CLASS,
            kind: Some(usize::from(DOOR_ITEM_KIND)),
            variant: None,
            level,
            enchantment: None,
            property_group,
        },
    ) {
        services.place_item(game, door, Some(position));
    }
}

/// Pick the glyph a map square shows: a confused hero sees a random glyph;
/// a concealment effect on the square, creature, or an unburied item
/// substitutes its magnitude (the rubble marker selects the shared glyph);
/// otherwise the visible
/// creature's glyph, the first unconcealed item's kind glyph, or the
/// terrain's glyph entry decides.
/// C: `worldsys.c::map_cell_glyph`.
// @c-function map_cell_glyph
pub fn map_cell_glyph(
    game: &GameState,
    services: &mut impl WorldGameServices,
    position: Position,
) -> u16 {
    let hero = game.hero.expect("map glyph selection requires the hero");
    if game
        .actors
        .get(hero)
        .state_flags
        .contains(ActorStateFlags::CONFUSED)
    {
        return (services.random_below(CONFUSION_GLYPH_FACES) + CONFUSION_GLYPH_BASE) as u16;
    }

    let cell = game.map.cell(position);
    if let Some(effect) = game.effects.find_by_tag(cell.effects, TAG_CONCEALED_ITEM) {
        let magnitude = game.effects.get(effect).magnitude;
        if magnitude == RUBBLE_GLYPH {
            return u16::from(game.chosen_rubble_glyph);
        }
        return magnitude as u16;
    }

    if let Some(actor) = cell.actor {
        let actor_record = game.actors.get(actor);
        let mut glyph = if !actor_record.state_flags.contains(ActorStateFlags::HIDDEN)
            || game
                .actors
                .get(hero)
                .state_flags
                .contains(ActorStateFlags::SEES_HIDDEN)
        {
            u16::from(actor_record.glyph)
        } else {
            0
        };
        if glyph != 0 {
            if let Some(effect) = game
                .effects
                .find_by_tag(actor_record.effects, TAG_CONCEALED_ITEM)
            {
                let magnitude = game.effects.get(effect).magnitude;
                glyph = if magnitude == RUBBLE_GLYPH {
                    u16::from(game.chosen_rubble_glyph)
                } else {
                    magnitude as u16
                };
            }
        }
        if glyph != 0 {
            return glyph;
        }
    }

    let mut item_cursor = cell.floor_items;
    while let Some(item) = item_cursor {
        let record = game.items.get(item);
        if !record.flags.contains(ItemFlags::IN_PILE) {
            if let Some(effect) = game.effects.find_by_tag(record.effects, TAG_CONCEALED_ITEM) {
                let magnitude = game.effects.get(effect).magnitude;
                if magnitude != RUBBLE_GLYPH {
                    return magnitude as u16;
                }
            }
        }
        if !record.flags.contains(ItemFlags::IN_PILE)
            && game
                .effects
                .find_by_kind(record.effects, EFFECT_CONCEALED_ITEM)
                .is_none()
        {
            return u16::from(game.item_catalog.kind(record.item_class, record.kind).glyph);
        }
        item_cursor = record.next;
    }

    let terrain = usize::from(cell.terrain.0);
    u16::from(
        game.item_catalog
            .terrain_or_fixture(TerrainKind(terrain as GameWord))
            .glyph,
    )
}

/// Compose the item's display name into the shared name buffer: burning
/// state (kind 0x8012), full name overrides (0x95/0x94), quantity
/// prefix (kind 10), broken state (0x8e), material (enchantment kind 4,
/// magnitude 0x36 silver / 0x2e iron / 0x24 wooden / 0 tin / 2 steel),
/// then - once identified (flag 2, granted by the shared_game_state.hero's kind-0xa8
/// knowledge effect or by the acting creature's level) and appraised
/// (flag 8) - adjectives (kind 0x1c), corpse names (0x8d), power and
/// to-hit/damage bonuses, "of X" suffixes (kind 0x2d) and charges
/// (kind 12).  A confused shared_game_state.hero (state bit 0x10 or a kind-0x89 effect)
/// sees the name scrambled.
/// C: `worldsys.c::format_item_display_name`.
// @c-function format_item_display_name
pub fn format_item_display_name(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    item: Id<Item>,
) -> String {
    let item_snapshot = game.items.get(item).clone();
    let mut display_name = String::new();
    let mut plural = false;

    if game
        .effects
        .find_by_kind(item_snapshot.effects, BURNING_EFFECT)
        .is_some()
    {
        display_name.push_str(" burning");
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(item_snapshot.effects, EFFECT_FIRST_NAME_OVERRIDE)
    {
        display_name.push(' ');
        display_name
            .push_str(&game.item_catalog.name_slots[game.effects.get(effect).magnitude as usize]);
        return display_name;
    }

    if let Some(effect) = game
        .effects
        .find_by_kind(item_snapshot.effects, EFFECT_QUANTITY)
    {
        let quantity = game.effects.get(effect).magnitude;
        if quantity != 1 {
            if services.random_below(ITEM_QUANTITY_LABEL_ROLL_FACES) < ITEM_QUANTITY_LABEL_THRESHOLD
            {
                display_name.push_str(" bunch of ");
            } else if services.random_below(ITEM_QUANTITY_LABEL_ROLL_FACES)
                < ITEM_QUANTITY_LABEL_THRESHOLD
            {
                display_name.push_str(" group of ");
            } else {
                display_name.push_str(" pile of ");
            }
            display_name.push_str(&quantity.to_string());
            plural = true;
        }
    }

    if let Some(effect) = game
        .effects
        .find_by_kind(item_snapshot.effects, EFFECT_SECOND_NAME_OVERRIDE)
    {
        display_name
            .push_str(&game.item_catalog.name_slots[game.effects.get(effect).magnitude as usize]);
        return display_name;
    }
    if game
        .effects
        .find_by_kind(item_snapshot.effects, EFFECT_BROKEN)
        .is_some()
    {
        display_name.push_str(" broken");
    }
    if let Some(effect) = game
        .effects
        .find_by_kind(item_snapshot.effects, EFFECT_ENCHANTMENT)
    {
        let material = match game.effects.get(effect).magnitude {
            ITEM_MATERIAL_SILVER => " silver",
            ITEM_MATERIAL_IRON => " iron",
            ITEM_MATERIAL_WOOD => " wooden",
            ITEM_MATERIAL_TIN => " tin",
            ITEM_MATERIAL_STEEL => " steel",
            _ => "",
        };
        display_name.push_str(material);
    }

    let hero = game.hero.expect("item naming requires the hero");
    let focus = game
        .focus_actor
        .expect("item naming requires a focus actor");
    let knowledge_identifies = game
        .effects
        .find_by_kind(game.actors.get(hero).effects, EFFECT_KNOWLEDGE)
        .is_some_and(|effect| game.effects.get(effect).magnitude >= item_snapshot.level);
    let level_identifies = GameInt::from(game.actors.get(focus).level)
        - ITEM_IDENTIFY_LEVEL_ADVANTAGE
        > item_snapshot.level;
    if knowledge_identifies || level_identifies {
        game.items.get_mut(item).flags.insert(ItemFlags::IDENTIFIED);
    }

    let identified_and_appraised = game.items.get(item).flags.contains(ItemFlags::IDENTIFIED)
        && game.items.get(item).flags.contains(ItemFlags::APPRAISED);
    if identified_and_appraised {
        let mut cursor = item_snapshot.effects;
        while let Some(effect) = game.effects.find_by_kind(cursor, EFFECT_ADJECTIVE) {
            display_name.push_str(
                game.type_catalog
                    .required_action(game.effects.get(effect).tag)
                    .name,
            );
            cursor = game.effects.get(effect).next;
        }

        if let Some(corpse) = game
            .effects
            .find_by_kind(item_snapshot.effects, EFFECT_CORPSE)
        {
            let corpse_name = services.format_corpse_name(game, item, corpse);
            display_name.push(' ');
            display_name.push_str(&corpse_name);
        } else {
            display_name.push(' ');
            display_name.push_str(
                game.item_catalog
                    .kind(item_snapshot.item_class, item_snapshot.kind)
                    .variants[usize::from(item_snapshot.variant)]
                .name,
            );
        }
        if plural {
            display_name.push('s');
        }

        if item_snapshot.flags.contains(ItemFlags::CURSED) {
            let total = effect_magnitude_sum(&game.effects, item_snapshot.effects, |effect| {
                effect.kind == EFFECT_POWER_BONUS
            });
            display_name.push_str(if total >= 0 { " +" } else { " " });
            display_name.push_str(&total.to_string());
        }
        if item_snapshot.flags.contains(ItemFlags::BLESSED) {
            for tag in [TAG_TO_HIT_BONUS, TAG_DAMAGE_BONUS] {
                let total = effect_magnitude_sum(&game.effects, item_snapshot.effects, |effect| {
                    effect.tag == tag
                });
                display_name.push_str(if total >= 0 { " +" } else { " " });
                display_name.push_str(&total.to_string());
            }
        }

        let mut suffix_cursor = item_snapshot.effects;
        let mut first_suffix = true;
        while let Some(effect) = game.effects.find_by_kind(suffix_cursor, EFFECT_SUFFIX) {
            if first_suffix {
                display_name.push_str(" of L");
                display_name.push_str(&item_snapshot.level.to_string());
                first_suffix = false;
            } else {
                display_name.push(',');
            }
            display_name.push_str(
                game.type_catalog
                    .required_action(game.effects.get(effect).tag)
                    .name,
            );
            suffix_cursor = game.effects.get(effect).next;
        }

        if let Some(effect) = game
            .effects
            .find_by_kind(item_snapshot.effects, EFFECT_ITEM_CHARGES)
        {
            display_name.push_str(" (");
            display_name.push_str(&game.effects.get(effect).magnitude.to_string());
            display_name.push(')');
        }
    } else {
        display_name.push(' ');
        display_name.push_str(
            game.item_catalog
                .kind(item_snapshot.item_class, item_snapshot.kind)
                .variants[usize::from(item_snapshot.variant)]
            .name,
        );
        if plural {
            display_name.push('s');
        }
    }

    if item_snapshot.flags.contains(ItemFlags::SHOP_STOCK) {
        display_name.push_str(", unpaid");
    }
    let hero_record = game.actors.get(hero);
    if hero_record.state_flags.contains(ActorStateFlags::CONFUSED)
        || game
            .effects
            .find_by_kind(hero_record.effects, EFFECT_CONFUSION)
            .is_some()
    {
        let mut bytes = display_name.into_bytes();
        randomize_text(services, &mut bytes);
        display_name = String::from_utf8(bytes).expect("randomized item names remain ASCII");
    }
    display_name
}

fn advance_past_chained_items(game: &GameState, mut item: Option<Id<Item>>) -> Option<Id<Item>> {
    while let Some(current) = item {
        let record = game.items.get(current);
        if !record.flags.contains(ItemFlags::CHAINED) {
            return record.next;
        }
        item = record.next;
    }
    None
}

/// Describe what lies on the hero's square: count the unconcealed items,
/// report a stumble when the square
/// cannot be reached, a pile when more than one shows, otherwise name
/// the single item ("hover over" when the hero is airborne) and offer
/// the sit prompt when its kind entry is the throne's.
/// C: `worldsys.c::inspect_current_cell`.
// @c-function inspect_current_cell
pub fn inspect_current_cell(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    first_item: Option<Id<Item>>,
) {
    let Some(first_item) = first_item else {
        return;
    };
    let position = Position::new(
        game.items.get(first_item).row,
        game.items.get(first_item).column,
    );
    let hero = game.hero.expect("cell inspection requires the hero");
    if game.map.cell(position).actor != Some(hero) {
        return;
    }

    let mut cursor = Some(first_item);
    let mut count = 0;
    let mut visible_item = first_item;
    while let Some(item) = cursor {
        let record = game.items.get(item);
        let concealed = game
            .effects
            .find_by_kind(record.effects, EFFECT_CONCEALED_ITEM)
            .is_some();
        let descriptor = &game
            .item_catalog
            .kind(record.item_class, record.kind)
            .variants[usize::from(record.variant)];
        if !concealed {
            count += 1;
            visible_item = item;
        }

        let anchor_hides_contents = descriptor.flags & DESCRIPTOR_ANCHORS_PILE != 0
            && (concealed
                || game
                    .effects
                    .find_by_kind(record.effects, EFFECT_CLOSED_CONTAINER)
                    .is_some());
        if anchor_hides_contents {
            cursor = advance_past_chained_items(game, cursor);
            while let Some(candidate) = cursor {
                if !game.items.get(candidate).flags.contains(ItemFlags::IN_PILE) {
                    break;
                }
                cursor = advance_past_chained_items(game, cursor);
            }
        } else {
            cursor = advance_past_chained_items(game, cursor);
        }
    }

    if count == 0 {
        return;
    }
    let can_see = services.can_see_coordinate(game, hero, position);
    if !can_see {
        services.write_message_line("You stumble over something");
        return;
    }
    if count > 1 {
        services.write_message_line("You see a pile of stuff");
        return;
    }

    let flying = game
        .actors
        .get(hero)
        .modes
        .contains(ActorModes::FLYING | ActorModes::LEVITATED);
    let name = format_item_display_name(game, services, visible_item);
    services.write_message_line(&format!(
        "{}{}",
        if flying {
            "You hover over a"
        } else {
            "You stand on a"
        },
        name
    ));
    if !flying
        && game
            .item_catalog
            .kind(
                game.items.get(visible_item).item_class,
                game.items.get(visible_item).kind,
            )
            .capabilities
            .contains(ItemKindCapabilities::THRONE)
    {
        services.write_message_line("sit on the throne? (y/n)");
        if services.read_key_code() == u16::from(b'y') {
            services.activate_special_object(game, hero);
        }
    }
}

fn insert_effect_after_head(game: &mut GameState, item: Id<Item>, effect: EffectRecord) {
    let Some(head) = game.items.get(item).effects else {
        let effect = game.effects.insert(effect);
        game.items.get_mut(item).effects = Some(effect);
        return;
    };
    let next = game.effects.get(head).next;
    let mut effect = effect;
    effect.previous = Some(head);
    effect.next = next;
    let effect = game.effects.insert(effect);
    game.effects.get_mut(head).next = Some(effect);
    if let Some(next) = next {
        game.effects.get_mut(next).previous = Some(effect);
    }
}

/// Stock a dungeon level with depth-weighted random items.  A descriptor's
/// pile flag may make an item the anchor for less-prominent followers, while
/// some first items receive a rubble/wall concealment effect.
/// C: `worldsys.c::populate_generated_items`.
// @c-function populate_generated_items
pub fn populate_generated_items(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    level: GameInt,
) {
    let common_item_threshold = if game.dungeon_level < STOCK_FIRST_DEPTH_BAND {
        STOCK_FIRST_COMMON_CHANCE
    } else if game.dungeon_level < STOCK_SECOND_DEPTH_BAND {
        STOCK_SECOND_COMMON_CHANCE
    } else if game.dungeon_level < STOCK_THIRD_DEPTH_BAND {
        STOCK_THIRD_COMMON_CHANCE
    } else {
        STOCK_DEEPEST_COMMON_CHANCE
    };
    let mut pile_anchor: Option<Id<Item>> = None;
    let mut pile_remaining = 0;
    let mut attempts = 0;
    let target_attempts = level
        .wrapping_mul(STOCK_ITEMS_PER_LEVEL)
        .wrapping_add(STOCK_BASE_ITEMS);

    while attempts < target_attempts {
        if attempts > STOCK_MAXIMUM_ITEMS {
            return;
        }

        let mut item_class = if services.random_below(PERCENT_ROLL_FACES) < common_item_threshold {
            if services.random_below(PERCENT_ROLL_FACES) < STOCK_PRIMARY_CLASS_CHANCE {
                STOCK_PRIMARY_ITEM_CLASS
            } else if services.random_below(PERCENT_ROLL_FACES) < STOCK_SECONDARY_CLASS_CHANCE {
                STOCK_SECONDARY_ITEM_CLASS
            } else {
                STOCK_TERTIARY_ITEM_CLASS
            }
        } else {
            let choice = services.random_below(STOCK_ALTERNATE_CLASS_ROLL_FACES)
                + STOCK_ALTERNATE_CLASS_BASE;
            if choice == STOCK_ALTERNATE_PRIMARY_RESULT {
                STOCK_PRIMARY_ITEM_CLASS
            } else {
                choice as u8
            }
        };

        let mut kind = (services
            .random_below(count_table_entries(&game.item_catalog, item_class) as GameInt)
            - 1) as usize;
        if game.dungeon_level < STOCK_SPECIAL_LEVEL_LIMIT
            && services.random_below(STOCK_SPECIAL_ROLL_FACES) < STOCK_SPECIAL_ROLL_UNDER
        {
            item_class = STOCK_EARLY_SPECIAL_ITEM_CLASS;
            kind = STOCK_EARLY_SPECIAL_KIND;
        } else if game.dungeon_level < STOCK_SPECIAL_LEVEL_LIMIT
            && services.random_below(STOCK_SPECIAL_ROLL_FACES) < STOCK_SPECIAL_ROLL_UNDER
        {
            item_class = STOCK_PRIMARY_ITEM_CLASS;
            kind = STOCK_EARLY_PRIMARY_KIND;
        }

        let item_level = services.random_below(STOCK_ITEM_LEVEL_ROLL_FACES)
            + level.wrapping_mul(STOCK_ITEM_LEVEL_MULTIPLIER) / STOCK_ITEM_LEVEL_DIVISOR
            - STOCK_ITEM_LEVEL_ADJUSTMENT;
        let Some(item) = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class,
                kind: Some(kind),
                variant: None,
                level: item_level,
                enchantment: None,
                property_group: None,
            },
        ) else {
            continue;
        };

        let mut placed_in_pile = false;
        if let Some(anchor) = pile_anchor {
            let item_record = game.items.get(item);
            let descriptor = &game
                .item_catalog
                .kind(item_record.item_class, item_record.kind)
                .variants[usize::from(item_record.variant)];
            if item_record.appearance < game.items.get(anchor).appearance
                && descriptor.flags & DESCRIPTOR_ANCHORS_PILE == 0
                && item_class != STOCK_NEVER_BURY_ITEM_CLASS
            {
                pile_remaining -= 1;
                let anchor_position =
                    Position::new(game.items.get(anchor).row, game.items.get(anchor).column);
                let anchor_next = game.items.get(anchor).next;
                {
                    let item_record = game.items.get_mut(item);
                    item_record.row = anchor_position.row;
                    item_record.column = anchor_position.column;
                    item_record.previous = Some(anchor);
                    item_record.next = anchor_next;
                    item_record.flags.insert(ItemFlags::IN_PILE);
                }
                if let Some(next) = anchor_next {
                    game.items.get_mut(next).previous = Some(item);
                }
                game.items.get_mut(anchor).next = Some(item);
                if pile_remaining == 0 {
                    pile_anchor = None;
                }
                placed_in_pile = true;
            }
        }

        if !placed_in_pile {
            if pile_anchor.is_none()
                && services.random_below(PERCENT_ROLL_FACES) < game.dungeon_level
            {
                let concealment = if services.random_below(STOCK_CONCEAL_ROLL_FACES)
                    < STOCK_CONCEAL_RUBBLE_UNDER
                {
                    RUBBLE_GLYPH
                } else {
                    WALL_GLYPH
                };
                insert_effect_after_head(
                    game,
                    item,
                    EffectRecord {
                        kind: EFFECT_CONCEALED_ITEM,
                        magnitude: concealment,
                        tag: TAG_CONCEALED_ITEM,
                        ..EffectRecord::default()
                    },
                );
            }
            services.place_item(game, item, None);
        }

        if pile_anchor.is_none() {
            let item_record = game.items.get(item);
            let descriptor = &game
                .item_catalog
                .kind(item_record.item_class, item_record.kind)
                .variants[usize::from(item_record.variant)];
            if descriptor.flags & DESCRIPTOR_ANCHORS_PILE != 0 {
                pile_remaining = services.random_below(STOCK_PILE_ROLL_FACES)
                    + level / STOCK_PILE_LEVEL_DIVISOR
                    - 1;
                if pile_remaining != 0 {
                    pile_anchor = Some(item);
                }
            }
        }
        attempts += 1;
    }
}

/// Random record placement loop recovered from MAJIK.EXE.
/// C: `worldsys.c::drop_hoard`.
// @c-function drop_hoard
pub fn drop_hoard(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    level: GameInt,
    count: GameInt,
    position: Position,
) {
    let count = if count > HOARD_COLLAPSE_OVER {
        HOARD_COLLAPSED_COUNT
    } else {
        count
    };
    let mut placed = 0;
    while placed < count {
        let item_class = loop {
            let candidate = (services.random_below(HOARD_CLASS_ROLL_FACES) - 1) as usize;
            if candidate <= HOARD_COMMON_CLASS_MAXIMUM || candidate == HOARD_COIN_CLASS {
                break candidate;
            }
        };
        let kind = (services
            .random_below(count_table_entries(&game.item_catalog, item_class as u8) as GameInt)
            - 1) as usize;
        if let Some(item) = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: item_class as u8,
                kind: Some(kind),
                variant: None,
                level,
                enchantment: None,
                property_group: None,
            },
        ) {
            services.place_item(game, item, Some(position));
            placed += 1;
        }
    }
}

fn append_effect_to_item(game: &mut GameState, item: Id<Item>, effect: EffectRecord) {
    let effect_id = game.effects.insert(effect);
    let mut head = game.items.get(item).effects;
    attach_generation_record(&mut game.effects, &mut head, effect_id, 0);
    game.items.get_mut(item).effects = head;
}

/// Build nine chained spellbook items.  One title record labels the chain;
/// each requested level then receives randomly selected divine and/or arcane
/// spell records from the corresponding level band.
/// C: `worldsys.c::manufacture_spell_library`.
// @c-function manufacture_spell_library
pub fn manufacture_spell_library(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    traditions: GameWord,
    requested_levels: usize,
) -> Option<Id<Item>> {
    let anchor = manufacture_item(
        game,
        services,
        ItemManufactureRequest {
            item_class: SPELLBOOK_ITEM_CLASS,
            kind: Some(SPELLBOOK_ITEM_KIND),
            variant: Some(SPELLBOOK_ANCHOR_VARIANT),
            level: SPELLBOOK_ITEM_LEVEL,
            enchantment: None,
            property_group: None,
        },
    )?;
    game.items
        .get_mut(anchor)
        .flags
        .insert(ItemFlags::CHAINED | traditions.wrapping_shl(SPELLBOOK_TRADITION_SHIFT));
    append_effect_to_item(
        game,
        anchor,
        EffectRecord {
            kind: EFFECT_SECOND_NAME_OVERRIDE,
            magnitude: if traditions & SPELLBOOK_DIVINE != 0 {
                SPELLBOOK_DIVINE_TITLE
            } else {
                SPELLBOOK_ARCANE_TITLE
            },
            ..EffectRecord::default()
        },
    );

    for title in (0..SPELLBOOK_TITLE_FOLLOWERS).rev() {
        let follower = manufacture_item(
            game,
            services,
            ItemManufactureRequest {
                item_class: SPELLBOOK_ITEM_CLASS,
                kind: Some(SPELLBOOK_ITEM_KIND),
                variant: Some(SPELLBOOK_FOLLOWER_VARIANT),
                level: SPELLBOOK_ITEM_LEVEL,
                enchantment: None,
                property_group: None,
            },
        )?;
        append_effect_to_item(
            game,
            follower,
            EffectRecord {
                kind: EFFECT_SECOND_NAME_OVERRIDE,
                magnitude: title as GameInt,
                ..EffectRecord::default()
            },
        );
        let old_next = game.items.get(anchor).next;
        game.items.get_mut(follower).next = old_next;
        game.items.get_mut(anchor).next = Some(follower);
        if let Some(old_next) = old_next {
            game.items
                .get_mut(follower)
                .flags
                .insert(ItemFlags::CHAINED);
            game.items.get_mut(old_next).previous = Some(follower);
        }
    }

    let requested_levels = requested_levels.min(SPELLBOOK_MAXIMUM_LEVELS);
    let mut page = game.items.get(anchor).next;
    for level in 1..=requested_levels {
        let page_id = page.expect("spell library has one page for each requested level");
        let traditions_and_spells = [
            (SPELLBOOK_DIVINE, game.type_catalog.divine_spells),
            (SPELLBOOK_ARCANE, game.type_catalog.arcane_spells),
        ];
        for (tradition, spells) in traditions_and_spells {
            if traditions & tradition == 0 {
                continue;
            }
            for spell_id in spells.iter().copied() {
                let action = game
                    .type_catalog
                    .action(spell_id)
                    .expect("spell lists contain valid action identities");
                if usize::from(action.spell_level) != level {
                    continue;
                }
                if services.random_below(PERCENT_ROLL_FACES) > SPELLBOOK_SELECTION_THRESHOLD {
                    append_effect_to_item(
                        game,
                        page_id,
                        EffectRecord {
                            kind: spell_id | MASTER_VARIANT_MARK,
                            strength: action.strength as GameInt,
                            magnitude: requested_levels as GameInt,
                            tag: TAG_SPELL_LIBRARY,
                            handler: action.handler,
                            ..EffectRecord::default()
                        },
                    );
                }
            }
        }
        page = game.items.get(page_id).next;
    }
    Some(anchor)
}

/// Double the damage when the creature is vulnerable to the weapon's
/// material (silver/iron/wood, matched through the requirement table),
/// print the flinch message, and one time in twenty also poison the
/// creature at the weapon's level.  Returns the adjusted amount.
/// C: `worldsys.c::apply_material_reaction`.
// @c-function apply_material_reaction
pub fn apply_material_reaction(
    game: &mut GameState,
    services: &mut impl WorldGameServices,
    actor: Id<Actor>,
    source: Id<Item>,
    amount: GameInt,
) -> GameInt {
    const REACTIONS: [(u16, GameInt, &str); 3] = [
        (SILVER_VULNERABILITY_EFFECT, ITEM_MATERIAL_SILVER, "silver"),
        (IRON_VULNERABILITY_EFFECT, ITEM_MATERIAL_IRON, "iron"),
        (WOOD_VULNERABILITY_EFFECT, ITEM_MATERIAL_WOOD, "wood"),
    ];
    let source_material = game
        .effects
        .find_by_kind(game.items.get(source).effects, EFFECT_ENCHANTMENT)
        .map(|effect| game.effects.get(effect).magnitude);
    let matched_material = REACTIONS.iter().find(|(vulnerability, material, _)| {
        game.effects
            .find_by_kind(game.actors.get(actor).effects, *vulnerability)
            .is_some()
            && source_material == Some(*material)
    });
    let Some((_, _, material_name)) = matched_material else {
        return amount;
    };

    let actor_name = services.describe_actor(game, actor);
    services.write_message_line(&format!(
        "the {actor_name} flinches away from the {material_name}"
    ));
    if services.random_below(MATERIAL_REACTION_ROLL_FACES) < MATERIAL_REACTION_POISON_THRESHOLD {
        services.apply_poison(
            game,
            actor,
            EffectRecord {
                magnitude: game.items.get(source).level,
                ..EffectRecord::default()
            },
        );
    }
    amount.wrapping_mul(2)
}

/// Judge whether the worn item wins the game: the item itself must be
/// the shield-kind anchor at
/// variant seven, and exactly thirteen items of the second special kind
/// (the gem kind, again variant seven) must hang off its
/// flags-linked chain. On success the three victory messages print.
/// C: `worldsys.c::check_gem_win_condition`.
///
/// Validate the touchstone/gem chain and emit the original victory messages.
// @c-function check_gem_win_condition
pub fn check_gem_win_condition(
    items: &Arena<Item>,
    catalog: &ItemCatalog,
    item: Id<Item>,
    messages: &mut impl MessageSink,
) -> bool {
    if !is_gem_win_chain(items, catalog, item) {
        return false;
    }
    for message in GEM_VICTORY_MESSAGES {
        messages.write_message_line(message);
    }
    true
}

fn is_gem_win_chain(items: &Arena<Item>, catalog: &ItemCatalog, item: Id<Item>) -> bool {
    let anchor = items.get(item);
    if !catalog
        .kind(anchor.item_class, anchor.kind)
        .capabilities
        .contains(ItemKindCapabilities::GEM_CHAIN_ANCHOR)
        || anchor.variant != GEM_CHAIN_REQUIRED_VARIANT
        || !anchor.flags.contains(crate::model::ItemFlags::CHAINED)
    {
        return false;
    }

    let mut cursor = anchor.next;
    let mut followers = 0;
    while let Some(item_id) = cursor {
        let follower = items.get(item_id);
        if !catalog
            .kind(follower.item_class, follower.kind)
            .capabilities
            .contains(ItemKindCapabilities::GEM_CHAIN_FOLLOWER)
            || follower.variant != GEM_CHAIN_REQUIRED_VARIANT
        {
            return false;
        }
        followers += 1;
        if followers == GEM_CHAIN_REQUIRED_FOLLOWERS {
            return true;
        }
        cursor = if follower.flags.contains(crate::model::ItemFlags::CHAINED) {
            follower.next
        } else {
            None
        };
    }
    false
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{
        test_catalog_slice, test_item_classes, ActionApplicability, ActionDefinition, ActionExpiry,
        CatalogEffect, CraftAttachmentKind, Dice, EnchantmentDefinition, GenerationTemplate,
        ItemFlags, ItemKind, MapGrid,
    };
    use std::collections::VecDeque;

    struct SequenceRandom {
        values: Vec<GameInt>,
        next: usize,
    }

    impl RandomSource for SequenceRandom {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            let value = self.values[self.next];
            self.next += 1;
            assert!((1..=upper).contains(&value));
            value
        }
    }

    #[derive(Default)]
    struct Messages(Vec<String>);

    impl MessageSink for Messages {
        fn write_message_line(&mut self, text: &str) {
            self.0.push(text.to_owned());
        }
    }

    struct TestServices {
        random_values: VecDeque<GameInt>,
        messages: Vec<String>,
        placed: Vec<(Id<Item>, Option<Position>)>,
        visible: bool,
        key: u8,
        activations: usize,
        poisons: Vec<(Id<Actor>, EffectRecord)>,
        actor_name: String,
        corpse_name: String,
    }

    impl TestServices {
        fn with_random(values: impl IntoIterator<Item = GameInt>) -> Self {
            Self {
                random_values: values.into_iter().collect(),
                visible: true,
                key: b'n',
                actor_name: "creature".to_owned(),
                corpse_name: "corpse".to_owned(),
                messages: Vec::new(),
                placed: Vec::new(),
                activations: 0,
                poisons: Vec::new(),
            }
        }
    }

    impl RandomSource for TestServices {
        fn random_below(&mut self, upper: GameInt) -> GameInt {
            assert!(upper > 0, "the recovered random bound must be positive");
            let value = self
                .random_values
                .pop_front()
                .expect("test must specify every recovered random result");
            assert!((1..=upper).contains(&value), "{value} exceeds {upper}");
            value
        }
    }

    impl MessageSink for TestServices {
        fn write_message_line(&mut self, text: &str) {
            self.messages.push(text.to_owned());
        }
    }

    impl KeyInput for TestServices {
        fn read_key_code(&mut self) -> u16 {
            u16::from(self.key)
        }
    }

    impl WorldGameServices for TestServices {
        fn position_in_bounds(&mut self, game: &GameState, position: Position) -> bool {
            game.map.contains(position)
        }

        fn place_item(&mut self, game: &mut GameState, item: Id<Item>, position: Option<Position>) {
            let resolved = position.unwrap_or(Position::new(1, 1));
            let old_head = game.map.cell(resolved).floor_items;
            {
                let record = game.items.get_mut(item);
                record.row = resolved.row;
                record.column = resolved.column;
                record.previous = None;
                record.next = old_head;
            }
            if let Some(old_head) = old_head {
                game.items.get_mut(old_head).previous = Some(item);
            }
            game.map.cell_mut(resolved).floor_items = Some(item);
            self.placed.push((item, position));
        }

        fn can_see_coordinate(
            &mut self,
            _game: &GameState,
            _actor: Id<Actor>,
            _position: Position,
        ) -> bool {
            self.visible
        }

        fn activate_special_object(&mut self, _game: &mut GameState, _actor: Id<Actor>) {
            self.activations += 1;
        }

        fn format_corpse_name(
            &mut self,
            _game: &GameState,
            _item: Id<Item>,
            _effect: Id<EffectRecord>,
        ) -> String {
            self.corpse_name.clone()
        }

        fn describe_actor(&mut self, _game: &mut GameState, _actor: Id<Actor>) -> String {
            self.actor_name.clone()
        }

        fn apply_poison(&mut self, _game: &mut GameState, actor: Id<Actor>, effect: EffectRecord) {
            self.poisons.push((actor, effect));
        }

        fn roll_dice_total(&mut self, base: GameInt, count: GameInt, faces: GameInt) -> GameInt {
            if faces == 0 {
                return base;
            }
            let mut total = base;
            for _ in 0..count {
                total = total.wrapping_add(self.random_below(faces));
            }
            total
        }
    }

    fn game_with_hero() -> GameState {
        let mut game = GameState {
            map: MapGrid::new(4, 4),
            ..GameState::default()
        };
        let hero = game.actors.insert(Actor {
            level: 1,
            position: Position::new(1, 1),
            ..Actor::default()
        });
        game.hero = Some(hero);
        game.focus_actor = Some(hero);
        game.map.cell_mut(Position::new(1, 1)).actor = Some(hero);
        game
    }

    fn plain_kind(name: &'static str) -> ItemKind {
        ItemKind {
            glyph: b'!',
            name,
            variants: test_catalog_slice(vec![ItemVariant {
                name,
                rank: 1,
                ..ItemVariant::default()
            }]),
            random_variant_limit: 1,
            ..ItemKind::default()
        }
    }

    fn variant(rank: u8) -> ItemVariant {
        ItemVariant {
            rank,
            ..ItemVariant::default()
        }
    }

    #[test]
    fn clear_and_randomize_match_the_c_ranges() {
        let mut bytes = *b"Majik";
        clear_bytes(&mut bytes[1..4]);
        assert_eq!(bytes, [b'M', 0, 0, 0, b'k']);

        let mut random = SequenceRandom {
            values: vec![1, 2, 58],
            next: 0,
        };
        let mut text = *b"abc";
        randomize_text(&mut random, &mut text);
        assert_eq!(text, [b'A', b'B', b'z']);
    }

    #[test]
    fn rank_counts_stop_at_the_first_unavailable_entry() {
        let descriptors = [variant(1), variant(3), variant(7), variant(2)];
        assert_eq!(count_entries_within_rank(&descriptors, 4, 4), 2);
        assert_eq!(count_entries_within_rank(&descriptors, 9, 2), 2);
    }

    #[test]
    fn property_groups_use_named_templates_not_serialized_offsets() {
        let low = test_catalog_slice(vec![GenerationTemplate {
            magnitude: 2,
            ..GenerationTemplate::default()
        }]);
        let medium = test_catalog_slice(vec![GenerationTemplate {
            magnitude: 5,
            ..GenerationTemplate::default()
        }]);
        let high = test_catalog_slice(vec![GenerationTemplate {
            magnitude: 9,
            ..GenerationTemplate::default()
        }]);
        let middle_group = test_catalog_slice(vec![medium, low]);
        let descriptor = ItemVariant {
            property_groups: test_catalog_slice(vec![
                test_catalog_slice(vec![low]),
                middle_group,
                test_catalog_slice(vec![high]),
            ]),
            ..ItemVariant::default()
        };
        assert_eq!(
            count_groups_within_rank(&ItemCatalog::default(), &descriptor, 6),
            2
        );
        assert_eq!(position_of_group(&descriptor, 2), Some(middle_group));
        assert_eq!(position_of_group(&descriptor, 0), None);
    }

    #[test]
    fn generation_records_are_appended_with_bidirectional_links() {
        let mut records = Arena::default();
        let first = records.insert(EffectRecord::default());
        let second = records.insert(EffectRecord::default());
        let mut head = None;
        attach_generation_record(&mut records, &mut head, first, 0);
        attach_generation_record(&mut records, &mut head, second, 4);
        assert_eq!(head, Some(first));
        assert_eq!(records.get(first).next, Some(second));
        assert_eq!(records.get(second).previous, Some(first));
        assert_eq!(records.get(second).flags.0, 4);
    }

    #[test]
    fn thirteen_matching_followers_emit_the_original_win_messages() {
        let catalog = ItemCatalog {
            classes: test_item_classes(vec![vec![
                ItemKind {
                    capabilities: ItemKindCapabilities::GEM_CHAIN_ANCHOR,
                    ..ItemKind::default()
                },
                ItemKind {
                    capabilities: ItemKindCapabilities::GEM_CHAIN_FOLLOWER,
                    ..ItemKind::default()
                },
            ]]),
            ..Default::default()
        };

        let mut items = Arena::default();
        let anchor = items.insert(Item {
            item_class: 0,
            kind: 0,
            variant: GEM_CHAIN_REQUIRED_VARIANT,
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Item::default()
        });
        let mut previous = anchor;
        for index in 0..GEM_CHAIN_REQUIRED_FOLLOWERS {
            let follower = items.insert(Item {
                item_class: 0,
                kind: 1,
                variant: GEM_CHAIN_REQUIRED_VARIANT,
                flags: ItemFlags(if index + 1 < GEM_CHAIN_REQUIRED_FOLLOWERS {
                    ItemFlags::CHAINED
                } else {
                    0
                }),
                previous: Some(previous),
                ..Item::default()
            });
            items.get_mut(previous).next = Some(follower);
            previous = follower;
        }

        let mut messages = Messages::default();
        assert!(check_gem_win_condition(
            &items,
            &catalog,
            anchor,
            &mut messages
        ));
        assert_eq!(messages.0, GEM_VICTORY_MESSAGES);
    }

    #[test]
    fn wrong_follower_rejects_the_chain_without_messages() {
        let catalog = ItemCatalog {
            classes: test_item_classes(vec![vec![
                ItemKind {
                    capabilities: ItemKindCapabilities::GEM_CHAIN_ANCHOR,
                    ..Default::default()
                },
                ItemKind::default(),
            ]]),
            ..Default::default()
        };
        let mut items = Arena::default();
        let anchor = items.insert(Item {
            item_class: 0,
            kind: 0,
            variant: GEM_CHAIN_REQUIRED_VARIANT,
            flags: ItemFlags(ItemFlags::CHAINED),
            ..Default::default()
        });
        let wrong = items.insert(Item {
            item_class: 0,
            kind: 1,
            variant: GEM_CHAIN_REQUIRED_VARIANT,
            ..Default::default()
        });
        items.get_mut(anchor).next = Some(wrong);
        let mut messages = Messages::default();
        assert!(!check_gem_win_condition(
            &items,
            &catalog,
            anchor,
            &mut messages
        ));
        assert!(messages.0.is_empty());
    }

    #[test]
    fn item_effects_are_prepended_with_bidirectional_links() {
        let mut game = GameState::default();
        let old_head = game.effects.insert(EffectRecord {
            kind: 7,
            ..EffectRecord::default()
        });
        let item = game.items.insert(Item {
            effects: Some(old_head),
            ..Item::default()
        });
        let new_head = attach_item_effect(&mut game, item, 9, 2, 3, 4, 5);
        assert_eq!(game.items.get(item).effects, Some(new_head));
        assert_eq!(game.effects.get(new_head).next, Some(old_head));
        assert_eq!(game.effects.get(old_head).previous, Some(new_head));
        assert_eq!(game.effects.get(new_head).kind, 9);
        assert_eq!(game.effects.get(new_head).strength, 2);
        assert_eq!(game.effects.get(new_head).magnitude, 3);
        assert_eq!(game.effects.get(new_head).tag, 4);
        assert_eq!(game.effects.get(new_head).handler, 5);
    }

    #[test]
    fn item_factory_builds_quality_and_semantic_effect_chains() {
        let mut game = GameState::default();
        let enchantments = test_catalog_slice(vec![EnchantmentDefinition {
            magnitude: 54,
            dice: Dice {
                base: 1,
                count: 1,
                faces: 4,
            },
        }]);
        let suffix_recipe = test_catalog_slice(vec![GenerationTemplate {
            effect: CatalogEffect::Kind(EFFECT_SUFFIX),
            magnitude: 6,
            into_tag: crate::model::CatalogRecordTag::None,
            ..GenerationTemplate::default()
        }]);
        game.item_catalog.classes = test_item_classes(vec![vec![ItemKind {
            variants: test_catalog_slice(vec![ItemVariant {
                name: "blade",
                primary_dice: Dice {
                    base: 1,
                    count: 1,
                    faces: 6,
                },
                rank: 1,
                grade: 20,
                enchantments,
                property_groups: test_catalog_slice(vec![test_catalog_slice(vec![suffix_recipe])]),
                flags: crate::model::ItemDescriptorFlags(
                    DESCRIPTOR_HAS_ARMOUR_DICE | DESCRIPTOR_HAS_QUANTITY_DICE | 2,
                ),
                ..ItemVariant::default()
            }]),
            random_variant_limit: 1,
            ..ItemKind::default()
        }]]);
        let mut services = TestServices::with_random([3, 2, 4, 1, 2, 20]);
        let item = manufacture_item(
            &mut game,
            &mut services,
            ItemManufactureRequest {
                item_class: 0,
                kind: Some(0),
                variant: Some(0),
                level: 5,
                enchantment: Some(0),
                property_group: Some(0),
            },
        )
        .expect("the descriptor is available");
        let record = game.items.get(item);
        assert_eq!(record.level, 5);
        assert_eq!(record.quality, 11);
        assert!(record.flags.contains(ItemFlags::APPRAISED));
        assert_eq!(
            effect_magnitude_sum(&game.effects, record.effects, |effect| effect.kind
                == EFFECT_ARMOUR),
            4
        );
        assert_eq!(
            effect_magnitude_sum(&game.effects, record.effects, |effect| effect.kind
                == EFFECT_ENCHANTMENT),
            54
        );
        assert_eq!(
            effect_magnitude_sum(&game.effects, record.effects, |effect| effect.kind
                == EFFECT_QUANTITY),
            3
        );
        assert!(game
            .effects
            .find_by_kind(record.effects, EFFECT_SUFFIX)
            .is_some());
    }

    #[test]
    fn door_placement_carves_walled_terrain_and_selects_common_properties() {
        let mut game = game_with_hero();
        let first_door_recipe = test_catalog_slice(vec![GenerationTemplate {
            effect: CatalogEffect::Kind(70),
            magnitude: 1,
            ..GenerationTemplate::default()
        }]);
        let second_door_recipe = test_catalog_slice(vec![GenerationTemplate {
            effect: CatalogEffect::Kind(71),
            magnitude: 1,
            ..GenerationTemplate::default()
        }]);
        let mut fixtures = vec![plain_kind("unused"); 5];
        fixtures[4] = ItemKind {
            variants: test_catalog_slice(vec![ItemVariant {
                name: "door",
                rank: 1,
                property_groups: test_catalog_slice(vec![
                    test_catalog_slice(vec![first_door_recipe]),
                    test_catalog_slice(vec![second_door_recipe]),
                ]),
                ..ItemVariant::default()
            }]),
            random_variant_limit: 1,
            ..ItemKind::default()
        };
        let mut classes = vec![Vec::new(); 10];
        classes[9] = fixtures;
        game.item_catalog.classes = test_item_classes(classes);
        let position = Position::new(2, 2);
        game.map.cell_mut(position).terrain = TerrainKind::WALLED;
        let mut services = TestServices::with_random([1, 1, 1]);
        place_door(&mut game, &mut services, position, 3);
        assert_eq!(game.map.cell(position).terrain, TerrainKind::PLAIN);
        assert_eq!(services.placed.len(), 1);
        let door = services.placed[0].0;
        assert_eq!(game.items.get(door).item_class, DOOR_ITEM_CLASS);
        assert_eq!(game.items.get(door).kind, DOOR_ITEM_KIND);
        assert!(game
            .effects
            .find_by_kind(game.items.get(door).effects, 70)
            .is_some());
    }

    #[test]
    fn map_glyph_uses_the_rubble_fixture_for_cell_concealment() {
        let mut game = game_with_hero();
        game.chosen_rubble_glyph = b'#';
        let concealment = game.effects.insert(EffectRecord {
            tag: TAG_CONCEALED_ITEM,
            magnitude: RUBBLE_GLYPH,
            ..EffectRecord::default()
        });
        game.map.cell_mut(Position::new(2, 2)).effects = Some(concealment);
        let mut services = TestServices::with_random([]);
        assert_eq!(
            map_cell_glyph(&game, &mut services, Position::new(2, 2)),
            u16::from(b'#')
        );
    }

    #[test]
    fn item_name_formats_quantity_material_plural_and_shop_state() {
        let mut game = game_with_hero();
        game.item_catalog.classes = test_item_classes(vec![vec![plain_kind("sword")]]);
        let item = game.items.insert(Item {
            item_class: 0,
            kind: 0,
            flags: ItemFlags(ItemFlags::SHOP_STOCK),
            ..Item::default()
        });
        attach_item_effect(&mut game, item, EFFECT_QUANTITY, 0, 2, 0, 0);
        attach_item_effect(&mut game, item, EFFECT_ENCHANTMENT, 0, 54, 0, 0);
        let mut services = TestServices::with_random([1]);
        assert_eq!(
            format_item_display_name(&mut game, &mut services, item),
            " bunch of 2 silver swords, unpaid"
        );
    }

    #[test]
    fn throne_inspection_prompts_and_activates_on_yes() {
        let mut game = game_with_hero();
        let mut throne = plain_kind("throne");
        throne.capabilities = ItemKindCapabilities::THRONE;
        game.item_catalog.classes = test_item_classes(vec![vec![throne]]);
        let item = game.items.insert(Item {
            row: 1,
            column: 1,
            flags: ItemFlags(ItemFlags::IDENTIFIED | ItemFlags::APPRAISED),
            ..Item::default()
        });
        game.map.cell_mut(Position::new(1, 1)).floor_items = Some(item);
        let mut services = TestServices::with_random([]);
        services.key = b'y';
        inspect_current_cell(&mut game, &mut services, Some(item));
        assert_eq!(
            services.messages,
            ["You stand on a throne", "sit on the throne? (y/n)"]
        );
        assert_eq!(services.activations, 1);
    }

    #[test]
    fn material_vulnerability_doubles_damage_and_can_apply_poison() {
        let mut game = GameState::default();
        let actor = game.actors.insert(Actor::default());
        let source = game.items.insert(Item {
            level: 6,
            ..Item::default()
        });
        let vulnerability = game.effects.insert(EffectRecord {
            kind: 156,
            ..EffectRecord::default()
        });
        game.actors.get_mut(actor).effects = Some(vulnerability);
        attach_item_effect(&mut game, source, EFFECT_ENCHANTMENT, 0, 54, 0, 0);
        let mut services = TestServices::with_random([1]);
        assert_eq!(
            apply_material_reaction(&mut game, &mut services, actor, source, 7),
            14
        );
        assert_eq!(
            services.messages,
            ["the creature flinches away from the silver"]
        );
        assert_eq!(services.poisons.len(), 1);
        assert_eq!(services.poisons[0].1.magnitude, 6);
    }

    #[test]
    fn spell_library_builds_nine_ordered_pages_and_selected_spells() {
        let mut game = GameState::default();
        let mut classes = vec![Vec::new(); 2];
        classes[1] = vec![plain_kind("unused"); 12];
        let mut variants = vec![ItemVariant::default(); 4];
        variants[0].name = "library";
        variants[3].name = "page";
        classes[1][11] = ItemKind {
            variants: test_catalog_slice(variants),
            ..ItemKind::default()
        };
        game.item_catalog.classes = test_item_classes(classes);
        game.type_catalog.actions = test_catalog_slice(vec![ActionDefinition {
            id: 0,
            name: "spark",
            condition_text: "",
            action_cost: 0,
            mana_cost: 0,
            spell_level: 1,
            strength: 12,
            handler: 34,
            glyph: 0,
            on_creature_handler: 0,
            on_lying_handler: 0,
            always_handler: 0,
            amount_divisor: 0,
            effect_kind: CatalogEffect::Kind(0),
            flags: crate::model::ActionDefinitionFlags::NONE,
            applicability: ActionApplicability::None,
            expiry: ActionExpiry::None,
            created_record_handler: 0,
            craft_attachment: CraftAttachmentKind::Unsupported,
        }]);
        game.type_catalog.divine_spells = test_catalog_slice(vec![0_u16]);
        let mut random_values = vec![1; 9];
        random_values.push(51);
        let mut services = TestServices::with_random(random_values);
        let anchor = manufacture_spell_library(&mut game, &mut services, SPELLBOOK_DIVINE, 1)
            .expect("the spellbook variants exist");
        let mut cursor = Some(anchor);
        let mut title_values = Vec::new();
        while let Some(item) = cursor {
            let title = game
                .effects
                .find_by_kind(game.items.get(item).effects, EFFECT_SECOND_NAME_OVERRIDE)
                .expect("every library item has a title");
            title_values.push(game.effects.get(title).magnitude);
            cursor = game.items.get(item).next;
        }
        assert_eq!(title_values, [7, 0, 1, 2, 3, 4, 5, 6, 7]);
        let first_page = game.items.get(anchor).next.expect("first page");
        let spell = game
            .effects
            .find_by_tag(game.items.get(first_page).effects, TAG_SPELL_LIBRARY)
            .expect("the selected level-one divine spell is attached");
        assert_eq!(game.effects.get(spell).kind, MASTER_VARIANT_MARK);
        assert_eq!(game.effects.get(spell).strength, 12);
        assert_eq!(game.effects.get(spell).handler, 34);
    }

    #[test]
    fn oversized_hoards_collapse_to_one_placed_item() {
        let mut game = game_with_hero();
        game.item_catalog.classes = test_item_classes(vec![vec![plain_kind("coin")]]);
        let mut services = TestServices::with_random([1, 1, 1, 1]);
        drop_hoard(&mut game, &mut services, 3, 9, Position::new(2, 2));
        assert_eq!(services.placed.len(), 1);
        assert_eq!(services.placed[0].1, Some(Position::new(2, 2)));
    }

    #[test]
    fn stock_generation_places_the_recovered_base_ten_items() {
        let mut game = game_with_hero();
        game.dungeon_level = 10;
        game.item_catalog.classes = test_item_classes(vec![Vec::new(), vec![plain_kind("stock")]]);
        let mut services = TestServices::with_random(vec![1; 80]);
        populate_generated_items(&mut game, &mut services, 0);
        assert_eq!(services.placed.len(), 10);
        assert_eq!(game.items.len(), 10);
        assert!(services.random_values.is_empty());
    }
}
