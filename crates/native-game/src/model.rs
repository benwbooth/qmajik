//! Shared semantic data model translated from the recovered C headers.
//!
//! The exact DOS build must preserve segmented pointer layouts. This native
//! model has a different job: relationships are typed arena identifiers and
//! serialized choice tables are structured collections. No gameplay code
//! indexes a record through byte offsets or stores host pointers in integers.

use std::marker::PhantomData;

pub type GameInt = i16;
pub type GameWord = u16;
pub type Experience = u32;
pub type EffectKind = u16;
pub type EffectTag = u16;
pub type EffectHandler = i16;
pub type GameClock = i16;
pub type StoredMoves = u16;
pub type HitPoints = i16;

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Position {
    pub row: u8,
    pub column: u8,
}

/// Numpad direction values used by the recovered movement tables.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum Direction {
    SouthWest = 1,
    South = 2,
    SouthEast = 3,
    West = 4,
    East = 6,
    NorthWest = 7,
    North = 8,
    NorthEast = 9,
}

impl Direction {
    pub const ALL: [Self; 8] = [
        Self::SouthWest,
        Self::South,
        Self::SouthEast,
        Self::West,
        Self::East,
        Self::NorthWest,
        Self::North,
        Self::NorthEast,
    ];

    pub const fn row_step(self) -> i16 {
        match self {
            Self::SouthWest | Self::West | Self::NorthWest => -1,
            Self::South | Self::North => 0,
            Self::SouthEast | Self::East | Self::NorthEast => 1,
        }
    }

    pub const fn column_step(self) -> i16 {
        match self {
            Self::SouthWest | Self::South | Self::SouthEast => 1,
            Self::West | Self::East => 0,
            Self::NorthWest | Self::North | Self::NorthEast => -1,
        }
    }

    pub const fn is_diagonal(self) -> bool {
        matches!(
            self,
            Self::SouthWest | Self::SouthEast | Self::NorthWest | Self::NorthEast
        )
    }

    pub const fn is_vertical(self) -> bool {
        matches!(self, Self::South | Self::North)
    }
}

impl Position {
    pub const fn new(row: u8, column: u8) -> Self {
        Self { row, column }
    }
}

/// Stable, typed identity for a record owned by an [`Arena`].
#[derive(Debug, Eq, Hash, PartialEq)]
pub struct Id<T> {
    index: u32,
    marker: PhantomData<fn() -> T>,
}

impl<T> Id<T> {
    pub const fn from_index(index: usize) -> Self {
        Self {
            index: index as u32,
            marker: PhantomData,
        }
    }

    pub const fn index(self) -> usize {
        self.index as usize
    }
}

impl<T> Clone for Id<T> {
    fn clone(&self) -> Self {
        *self
    }
}

impl<T> Copy for Id<T> {}

/// Append-only ownership for native game records. Recovered pool/free-list
/// behavior lives in `poolmem`; this container only supplies stable identity.
#[derive(Clone, Debug, Default)]
pub struct Arena<T> {
    records: Vec<T>,
}

impl<T> Arena<T> {
    pub fn insert(&mut self, value: T) -> Id<T> {
        let id = Id::from_index(self.records.len());
        self.records.push(value);
        id
    }

    pub fn get(&self, id: Id<T>) -> &T {
        &self.records[id.index()]
    }

    pub fn get_mut(&mut self, id: Id<T>) -> &mut T {
        &mut self.records[id.index()]
    }

    pub fn len(&self) -> usize {
        self.records.len()
    }

    pub fn is_empty(&self) -> bool {
        self.records.is_empty()
    }
}

impl Arena<EffectRecord> {
    pub fn find_by_kind(
        &self,
        mut cursor: Option<Id<EffectRecord>>,
        kind: EffectKind,
    ) -> Option<Id<EffectRecord>> {
        while let Some(record_id) = cursor {
            let record = self.get(record_id);
            if record.kind == kind {
                return Some(record_id);
            }
            cursor = record.next;
        }
        None
    }

    pub fn find_by_tag(
        &self,
        mut cursor: Option<Id<EffectRecord>>,
        tag: EffectTag,
    ) -> Option<Id<EffectRecord>> {
        while let Some(record_id) = cursor {
            let record = self.get(record_id);
            if record.tag == tag {
                return Some(record_id);
            }
            cursor = record.next;
        }
        None
    }

    pub fn prepend(
        &mut self,
        head: &mut Option<Id<EffectRecord>>,
        mut record: EffectRecord,
    ) -> Id<EffectRecord> {
        record.previous = None;
        record.next = *head;
        let record_id = self.insert(record);
        if let Some(old_head) = *head {
            self.get_mut(old_head).previous = Some(record_id);
        }
        *head = Some(record_id);
        record_id
    }

    pub fn detach(&mut self, head: &mut Option<Id<EffectRecord>>, record_id: Id<EffectRecord>) {
        let record = self.get(record_id).clone();
        if let Some(previous) = record.previous {
            self.get_mut(previous).next = record.next;
        } else if *head == Some(record_id) {
            *head = record.next;
        }
        if let Some(next) = record.next {
            self.get_mut(next).previous = record.previous;
        }
        let detached = self.get_mut(record_id);
        detached.next = None;
        detached.previous = None;
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Dice {
    pub count: GameInt,
    pub faces: GameInt,
    pub base: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct EffectFlags(pub GameWord);

impl EffectFlags {
    /// The following record belongs to the same logical effect run.
    pub const CHAINED: GameWord = 1;
    pub const FREED: GameWord = 128;

    pub const fn contains(self, flags: GameWord) -> bool {
        self.0 & flags != 0
    }

    pub fn replace(&mut self, flags: GameWord) {
        self.0 = flags;
    }

    pub fn insert(&mut self, flags: GameWord) {
        self.0 |= flags;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct EffectRecord {
    pub next: Option<Id<EffectRecord>>,
    pub previous: Option<Id<EffectRecord>>,
    pub kind: EffectKind,
    pub handler: EffectHandler,
    pub flags: EffectFlags,
    pub tag: EffectTag,
    pub strength: GameInt,
    pub magnitude: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ItemFlags(pub GameWord);

impl ItemFlags {
    pub const CHAINED: GameWord = 1;
    pub const IDENTIFIED: GameWord = 2;
    pub const SHOP_STOCK: GameWord = 4;
    pub const APPRAISED: GameWord = 8;
    pub const IN_PILE: GameWord = 16;
    pub const SPELL_WOVEN: GameWord = 32;
    pub const FIRST_SPELL_TRADITION: GameWord = 64;
    pub const SECOND_SPELL_TRADITION: GameWord = 128;
    pub const IMPACT_PROTECTED: GameWord = 128;
    pub const BLESSED: GameWord = 256;
    pub const CURSED: GameWord = 512;
    pub const FREED: GameWord = 128;

    pub const fn contains(self, flags: GameWord) -> bool {
        self.0 & flags != 0
    }

    pub fn insert(&mut self, flags: GameWord) {
        self.0 |= flags;
    }

    pub fn remove(&mut self, flags: GameWord) {
        self.0 &= !flags;
    }

    pub fn replace(&mut self, flags: GameWord) {
        self.0 = flags;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct Item {
    pub next: Option<Id<Item>>,
    pub previous: Option<Id<Item>>,
    pub level: GameInt,
    /// Durability/craftsmanship byte from the original item record.
    pub quality: u8,
    pub appearance: u8,
    pub grade: u8,
    pub row: u8,
    pub column: u8,
    pub variant: u8,
    pub flags: ItemFlags,
    pub kind: u8,
    pub item_class: u8,
    pub effects: Option<Id<EffectRecord>>,
}

impl Item {
    pub const fn position(&self) -> Position {
        Position::new(self.row, self.column)
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorStateFlags(pub u8);

impl ActorStateFlags {
    pub const HUNTING: u8 = 1;
    pub const ASLEEP: u8 = 2;
    pub const CASTING: u8 = 4;
    pub const SEES_THROUGH_WALLS: u8 = 8;
    pub const CONFUSED: u8 = 16;
    pub const HIDDEN: u8 = 32;
    pub const SEES_HIDDEN: u8 = 64;
    pub const GONE: u8 = 128;

    pub const fn contains(self, flags: u8) -> bool {
        self.0 & flags != 0
    }

    pub fn replace(&mut self, flags: u8) {
        self.0 = flags;
    }

    pub fn insert(&mut self, flags: u8) {
        self.0 |= flags;
    }

    pub fn remove(&mut self, flags: u8) {
        self.0 &= !flags;
    }

    pub fn set_exclusive_mode(&mut self, mode: u8) {
        match mode {
            Self::HUNTING => self.0 = (self.0 | Self::HUNTING) & !Self::ASLEEP & !Self::CASTING,
            Self::ASLEEP => self.0 = (self.0 | Self::ASLEEP) & !Self::HUNTING & !Self::CASTING,
            Self::CASTING => self.0 = (self.0 | Self::CASTING) & !Self::HUNTING & !Self::ASLEEP,
            _ => {}
        }
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorModes(pub u8);

impl ActorModes {
    pub const NEVER_NOTICES: u8 = 1;
    pub const REJECTS_RECRUITING: u8 = 2;
    pub const SHOP_RESTRICTED: u8 = 4;
    /// The same recovered bit means that player commands are unavailable.
    pub const ACTION_BLOCKED: u8 = 4;
    pub const FLYING: u8 = 16;
    pub const LEVITATED: u8 = 32;
    /// Recovered alias: the same mode byte means wall-clinging to movement.
    pub const WALL_CLINGING: u8 = 32;
    pub const SCANS_FLOOR: u8 = 64;
    /// Recovered alias: the same bit means a trap or web is holding the actor.
    pub const HELD: u8 = 64;
    pub const CANNOT_SEE: u8 = 128;

    pub const fn contains(self, flags: u8) -> bool {
        self.0 & flags != 0
    }

    pub fn insert(&mut self, flags: u8) {
        self.0 |= flags;
    }

    pub fn remove(&mut self, flags: u8) {
        self.0 &= !flags;
    }

    pub fn clear_mask(&mut self, mask: u8) {
        self.0 &= !mask;
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorVariant(pub u8);

impl ActorVariant {
    pub const PRIESTLY: [u8; 7] = [6, 12, 14, 15, 20, 22, 23];

    pub const fn is_priestly(self) -> bool {
        matches!(self.0, 6 | 12 | 14 | 15 | 20 | 22 | 23)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ActorStats {
    pub working_stats: [u8; 6],
    pub base_stats: [u8; 6],
    pub to_hit: u8,
    pub damage: u8,
    pub maximum_hit_points: HitPoints,
    pub hit_points: HitPoints,
    pub maximum_mana: u8,
    pub mana: u8,
    pub experience: Experience,
    pub working_pace: u8,
    pub pace: u8,
    pub stealth: u8,
    pub armour_base: u8,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct EquipmentSlots {
    pub items: [Option<Id<Item>>; 16],
}

impl EquipmentSlots {
    pub const RIGHT_HAND: usize = 0;
    pub const LEFT_HAND: usize = 1;
    pub const SHIELD_ARM: usize = 2;

    pub fn right_hand(&self) -> Option<Id<Item>> {
        self.items[Self::RIGHT_HAND]
    }

    pub fn left_hand(&self) -> Option<Id<Item>> {
        self.items[Self::LEFT_HAND]
    }

    pub fn set_right_hand(&mut self, item: Option<Id<Item>>) {
        self.items[Self::RIGHT_HAND] = item;
    }

    pub fn set_left_hand(&mut self, item: Option<Id<Item>>) {
        self.items[Self::LEFT_HAND] = item;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct Actor {
    pub next: Option<Id<Actor>>,
    pub previous: Option<Id<Actor>>,
    pub effects: Option<Id<EffectRecord>>,
    pub leader: Option<Id<Actor>>,
    pub quarry: Option<Id<Actor>>,
    pub stats: ActorStats,
    pub inventory: Option<Id<Item>>,
    pub equipment: Option<EquipmentSlots>,
    pub pending_action: Option<Id<EventRecord>>,
    pub stored_moves: StoredMoves,
    /// Creature template variant. For the hero species this ordinal also
    /// selects the character class, which is why class-specific helpers live
    /// on [`ActorVariant`].
    pub variant: ActorVariant,
    pub kind_index: u8,
    pub level: u8,
    pub armour: u8,
    pub shield: u8,
    pub position: Position,
    pub state_flags: ActorStateFlags,
    pub glyph: u8,
    /// The original record uses one byte as a monster temperament or, for a
    /// worshipper, a deity ordinal. Keeping that shared semantic value in one
    /// field preserves the recovered alias without a C union or duplicated
    /// state.
    pub disposition: ActorDisposition,
    pub modes: ActorModes,
    pub name: String,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct ActorDisposition(pub u8);

impl Default for ActorDisposition {
    fn default() -> Self {
        Self(Deity::Gaia as u8)
    }
}

impl ActorDisposition {
    pub const fn temperament(self) -> u8 {
        self.0
    }

    pub fn set_temperament(&mut self, temperament: u8) {
        self.0 = temperament;
    }

    pub const fn deity(self) -> Deity {
        Deity::from_ordinal(self.0)
    }

    pub fn set_deity(&mut self, deity: Deity) {
        self.0 = deity as u8;
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum Deity {
    Odin = 0,
    Zeus = 1,
    Freya = 2,
    Crom = 3,
    #[default]
    Gaia = 4,
    Frigga = 5,
    Apollo = 6,
    Mars = 7,
    Loki = 8,
}

impl Deity {
    pub const ALL: [Self; 9] = [
        Self::Odin,
        Self::Zeus,
        Self::Freya,
        Self::Crom,
        Self::Gaia,
        Self::Frigga,
        Self::Apollo,
        Self::Mars,
        Self::Loki,
    ];

    pub const fn index(self) -> usize {
        self as usize
    }

    pub const fn from_roll(roll: GameInt) -> Self {
        Self::ALL[(roll - 1) as usize]
    }

    pub const fn from_ordinal(ordinal: u8) -> Self {
        Self::ALL[ordinal as usize]
    }

    pub const fn name(self) -> &'static str {
        match self {
            Self::Odin => "Odin",
            Self::Zeus => "Zeus",
            Self::Freya => "Freya",
            Self::Crom => "Crom",
            Self::Gaia => "Gaia",
            Self::Frigga => "Frigga",
            Self::Apollo => "Apollo",
            Self::Mars => "Mars",
            Self::Loki => "Loki",
        }
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Calendar {
    pub ticks: GameInt,
    pub hour: GameInt,
    pub day: GameInt,
    pub month: GameInt,
    pub year: GameInt,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum EventCallback {
    LevelPeriodic,
    LevelDeep,
    SpellCompletion,
    Other(GameInt),
}

impl Default for EventCallback {
    fn default() -> Self {
        Self::Other(0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct EventRecord {
    pub due_tick: GameClock,
    pub repeat_period: GameInt,
    pub callback: EventCallback,
    pub integer_argument: GameInt,
    pub held_effect: Option<Id<EffectRecord>>,
    pub held_item: Option<Id<Item>>,
    pub held_actor: Option<Id<Actor>>,
}

#[derive(Clone, Debug, Default)]
pub struct GameState {
    pub actors: Arena<Actor>,
    pub items: Arena<Item>,
    pub effects: Arena<EffectRecord>,
    pub event_records: Arena<EventRecord>,
    pub event_queue: Vec<Id<EventRecord>>,
    pub hero: Option<Id<Actor>>,
    pub focus_actor: Option<Id<Actor>>,
    pub creature_head: Option<Id<Actor>>,
    pub game_clock: GameClock,
    pub dungeon_level: GameInt,
    /// Whether casting asks for a level instead of using the hero's level.
    pub prompt_for_spell_level: bool,
    /// Terrain-art choice used for all five rubble character aliases.
    pub chosen_rubble_glyph: u8,
    pub viewport: Viewport,
    pub floor_scatter_enabled: bool,
    pub map_showing: bool,
    pub calendar: Calendar,
    pub map: MapGrid,
    pub item_catalog: ItemCatalog,
    pub type_catalog: TypeCatalog,
    pub bestiary: BestiaryCatalog,
    pub menu_catalog: MenuCatalog,
}

/// Text tables owned by the recovered menu/display data segment. Native code
/// keeps each entry as a string instead of reconstructing pointers into a
/// serialized byte image.
#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct MenuCatalog {
    pub label_templates: Vec<String>,
    pub equipment_slot_captions: Vec<String>,
    pub equipment_slot_enabled: [bool; 16],
    pub equipment_slot_routes: [EquipmentSlotRoute; 14],
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct EquipmentSlotRoute {
    pub slot: usize,
    pub fallback: Option<usize>,
}

/// Map cells currently framed by the gameplay viewport. The DOS renderer
/// stored these four values as unrelated globals; grouping them makes target
/// cursor scrolling explicit and host-independent.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Viewport {
    pub top: u8,
    pub left: u8,
    pub rows: u8,
    pub columns: u8,
    /// Origin represented by the cells currently painted by the host.
    /// Keeping this distinct from the desired origin preserves the recovered
    /// renderer's unchanged-cell suppression without storing a second screen
    /// image or performing pointer arithmetic.
    pub drawn_top: u8,
    pub drawn_left: u8,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct BestiaryNameEntry {
    pub name: String,
    pub rank: u8,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorTemplateHitDice {
    pub dice: Dice,
    pub experience: Experience,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorTemplateAttributes {
    pub glyph: u8,
    pub armour: u8,
    pub shield: u8,
    pub base_level: u8,
    pub pace: u8,
    pub strength: u8,
    pub intelligence: u8,
    pub agility: u8,
    pub wisdom: u8,
    pub constitution: u8,
    pub charisma: u8,
    pub to_hit: u8,
    pub damage: u8,
    pub armour_base: u8,
    pub stealth_base: u8,
    pub modes: u8,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorGrantMasks {
    pub tables: [GameWord; 6],
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ActorTemplate {
    pub name: String,
    /// Indices into [`BestiaryCatalog::name_entries`]. The serialized zero
    /// terminator is deliberately absent from this native representation.
    pub form_name_indices: Vec<usize>,
    pub hit_dice: ActorTemplateHitDice,
    pub attributes: ActorTemplateAttributes,
    pub grant_masks: ActorGrantMasks,
    pub traits: GameWord,
    pub flags: GameWord,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ActorSpecies {
    pub name: String,
    pub variants: Vec<ActorTemplate>,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorGrant {
    pub kind: EffectKind,
    pub handler: EffectHandler,
    pub tag: EffectTag,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct BestiaryCatalog {
    pub name_entries: Vec<BestiaryNameEntry>,
    pub species: Vec<ActorSpecies>,
    /// Seven sixteen-entry grant tables followed by the six-entry flag table.
    pub grant_tables: Vec<Vec<ActorGrant>>,
    pub related_choices: Vec<String>,
    pub experience_requirements: Vec<Experience>,
    pub death_phrases: Vec<String>,
    pub related_effect_kinds: Vec<EffectKind>,
}

impl GameState {
    pub fn prepend_creature(&mut self, actor: Id<Actor>) {
        let old_head = self.creature_head;
        self.actors.get_mut(actor).previous = None;
        self.actors.get_mut(actor).next = old_head;
        if let Some(old_head) = old_head {
            self.actors.get_mut(old_head).previous = Some(actor);
        }
        self.creature_head = Some(actor);
    }

    pub fn creature_ids(&self) -> Vec<Id<Actor>> {
        let mut ids = Vec::new();
        let mut cursor = self.creature_head;
        while let Some(actor_id) = cursor {
            ids.push(actor_id);
            cursor = self.actors.get(actor_id).next;
        }
        ids
    }
}

/// Semantic capabilities of an item-kind definition. The recovered C tested
/// table addresses to recognize these cases. A bit set is required because a
/// single kind can have several meanings: tools include both lock-opening and
/// digging variants, while fountains and thrones are also special activators.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ItemKindCapabilities(pub GameWord);

impl ItemKindCapabilities {
    pub const NONE: Self = Self(0);
    pub const GEM_CHAIN_ANCHOR: Self = Self(1 << 0);
    pub const GEM_CHAIN_FOLLOWER: Self = Self(1 << 1);
    pub const SCROLL: Self = Self(1 << 2);
    pub const POTION: Self = Self(1 << 3);
    pub const SPELLBOOK: Self = Self(1 << 4);
    pub const COIN: Self = Self(1 << 5);
    pub const THRONE: Self = Self(1 << 6);
    pub const FOUNTAIN: Self = Self(1 << 7);
    pub const DIGGING_TOOL: Self = Self(1 << 8);
    pub const DOOR: Self = Self(1 << 9);
    pub const LOCK_TOOL: Self = Self(1 << 10);
    pub const THROWABLE: Self = Self(1 << 11);
    pub const SPECIAL_ACTIVATOR: Self = Self(1 << 12);
    /// Definition entries that exist for map semantics but are deliberately
    /// omitted from the topmost lying-object display pass.
    pub const UNDRAWN_MAP_FEATURE: Self = Self(1 << 13);

    pub const fn contains(self, capability: Self) -> bool {
        self.0 & capability.0 == capability.0
    }

    pub const fn union(self, capability: Self) -> Self {
        Self(self.0 | capability.0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemKind {
    pub glyph: u8,
    pub name: String,
    pub variants: Vec<ItemVariant>,
    pub rank_flags: GameWord,
    pub capabilities: ItemKindCapabilities,
}

pub type EnchantmentDefinitionId = usize;
pub type PropertyTemplateId = usize;
pub type PropertyGroup = Vec<PropertyTemplateId>;

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemVariant {
    pub name: String,
    pub primary_dice: Dice,
    pub secondary_dice: Dice,
    pub base_value: GameInt,
    pub rank: u8,
    pub grade: u8,
    pub appearance: u8,
    pub enchantments: Vec<EnchantmentDefinitionId>,
    pub property_groups: Vec<PropertyGroup>,
    pub categories: GameWord,
    pub flags: GameWord,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct GenerationTemplate {
    pub kind: EffectKind,
    pub into_handler: EffectHandler,
    pub into_tag: EffectTag,
    pub magnitude: GameInt,
    pub chained_template: Option<PropertyTemplateId>,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct EnchantmentDefinition {
    pub magnitude: GameInt,
    pub dice: Dice,
}

/// Semantic alternatives stored in the recovered action table's
/// `applicability` union. An action either carries a mask to set/clear or an
/// actor kind used as an applicability gate; native code never aliases the
/// two through raw storage.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum ActionApplicability {
    #[default]
    None,
    ClearMask(GameWord),
    RequiredActorKind(u8),
}

/// Semantic alternatives stored in the recovered action table's `expiry`
/// union. `RequiredActorVariant(None)` is the original negative wildcard.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum ActionExpiry {
    #[default]
    None,
    DurationScale(GameInt),
    RequiredActorVariant(Option<u8>),
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum CraftAttachmentKind {
    #[default]
    Unsupported,
    Paired,
    Single,
}

impl ActionApplicability {
    pub const fn clear_mask(self) -> GameWord {
        match self {
            Self::ClearMask(mask) => mask,
            Self::None | Self::RequiredActorKind(_) => 0,
        }
    }
}

impl ActionExpiry {
    pub const fn duration_scale(self) -> GameInt {
        match self {
            Self::DurationScale(scale) => scale,
            Self::None | Self::RequiredActorVariant(_) => 0,
        }
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ActionDefinition {
    pub name: String,
    /// Short condition phrase shown by the monster-status screen. This was
    /// the recovered C definition's `gone_text` pointer.
    pub condition_text: String,
    pub action_cost: u8,
    pub mana_cost: u8,
    pub spell_level: u8,
    pub strength: GameWord,
    pub handler: GameInt,
    /// Travelling/area glyph and semantic handler selectors from the master
    /// action definition. The selectors are dispatched by `typeall`, never
    /// cast back into host function pointers.
    pub glyph: u8,
    pub on_creature_handler: GameInt,
    pub on_lying_handler: GameInt,
    pub always_handler: GameInt,
    /// The original table stores the radius/amount divisor in one byte.
    pub amount_divisor: u8,
    /// Signed 16-bit effect identifier from the original `int` field.
    pub effect_kind: GameInt,
    pub flags: GameWord,
    pub applicability: ActionApplicability,
    pub expiry: ActionExpiry,
    pub created_record_handler: GameInt,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct TypeCatalog {
    pub actions: Vec<ActionDefinition>,
    pub divine_spells: Vec<usize>,
    pub arcane_spells: Vec<usize>,
    /// One semantic craft route per action definition. This replaces the
    /// recovered parallel integer table.
    pub craft_attachments: Vec<CraftAttachmentKind>,
    /// Scratch origin used while a positioned chained action is expanded.
    pub positioned_effect_origin: Position,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemCatalog {
    pub class_tables: Vec<Vec<ItemKind>>,
    pub property_templates: Vec<GenerationTemplate>,
    pub enchantment_definitions: Vec<EnchantmentDefinition>,
    pub terrain_and_fixture_kinds: Vec<ItemKind>,
    pub name_slots: Vec<String>,
    /// Structured property-group selections for the two actor contexts used
    /// when an active field item is manufactured on an empty cell.
    pub hero_field_property_group: usize,
    pub other_field_property_group: usize,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct TerrainKind(pub GameWord);

impl TerrainKind {
    pub const OCCUPIED: Self = Self(2);
    pub const WALLED: Self = Self(3);
    pub const PLAIN: Self = Self(6);
    pub const WALL: Self = Self(8);
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ScreenCell {
    pub glyph: u8,
    pub display_dirty: bool,
    /// Scratch mark used by bounded and spreading effect line passes.
    pub effect_marked: bool,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct MapCell {
    pub terrain: TerrainKind,
    pub floor_items: Option<Id<Item>>,
    pub actor: Option<Id<Actor>>,
    pub effects: Option<Id<EffectRecord>>,
    pub screen: ScreenCell,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct MapGrid {
    cells: Vec<Vec<MapCell>>,
}

impl MapGrid {
    pub fn new(rows: usize, columns: usize) -> Self {
        Self {
            cells: vec![vec![MapCell::default(); columns]; rows],
        }
    }

    pub fn cell(&self, position: Position) -> &MapCell {
        &self.cells[usize::from(position.row)][usize::from(position.column)]
    }

    pub fn cell_mut(&mut self, position: Position) -> &mut MapCell {
        &mut self.cells[usize::from(position.row)][usize::from(position.column)]
    }

    pub fn contains(&self, position: Position) -> bool {
        self.cells
            .get(usize::from(position.row))
            .is_some_and(|row| row.get(usize::from(position.column)).is_some())
    }

    pub fn clear_list_heads(&mut self) {
        for row in &mut self.cells {
            for cell in row {
                cell.floor_items = None;
                cell.actor = None;
                cell.effects = None;
            }
        }
    }
}

impl ItemCatalog {
    pub fn kind(&self, item_class: u8, kind: u8) -> &ItemKind {
        &self.class_tables[usize::from(item_class)][usize::from(kind)]
    }
}
