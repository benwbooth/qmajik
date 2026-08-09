//! Shared semantic data model translated from the recovered C headers.
//!
//! The exact DOS build must preserve segmented pointer layouts. This native
//! model has a different job: relationships are typed arena identifiers and
//! serialized choice tables are structured collections. No gameplay code
//! indexes a record through byte offsets or stores host pointers in integers.

use std::marker::PhantomData;

/// Leak an owned test fixture into an immutable catalog slice.
///
/// Production catalogs are compile-time data. Unit tests sometimes assemble
/// tiny definitions dynamically; leaking those process-lifetime fixtures
/// keeps the production model honest without adding ownership to every table.
#[cfg(test)]
pub(crate) fn test_catalog_slice<T: 'static>(values: Vec<T>) -> &'static [T] {
    Box::leak(values.into_boxed_slice())
}

/// Convert owned test fixture text into process-lifetime catalog text.
#[cfg(test)]
pub(crate) fn test_catalog_text(value: String) -> &'static str {
    Box::leak(value.into_boxed_str())
}

/// Convert owned item-class fixtures into the catalog's borrowed class shape.
#[cfg(test)]
pub(crate) fn test_item_classes(classes: Vec<Vec<ItemKind>>) -> Vec<&'static [ItemKind]> {
    classes.into_iter().map(test_catalog_slice).collect()
}

/// Signed 16-bit integer used wherever recovered Turbo C arithmetic must wrap
/// or compare with the original `int` width.
pub type GameInt = i16;
/// Unsigned 16-bit word used for masks, tags, and recovered `unsigned int`
/// values whose width affects gameplay.
pub type GameWord = u16;
/// Accumulated experience points; the DOS record stores this as 32 bits.
pub type Experience = u32;
/// Identifier selecting the meaning of an [`EffectRecord`].
pub type EffectKind = u16;
/// Zero-based index of one entry in [`TypeCatalog::actions`].
pub type ActionDefinitionId = u16;
/// Secondary effect-family identifier used for lookup and stacking rules.
pub type EffectTag = u16;
/// Recovered action/effect dispatch selector; negative values retain their
/// original sentinel meanings.
pub type EffectHandler = i16;
/// Wrapping scheduler tick in the original signed 16-bit time domain.
pub type GameClock = i16;
/// Banked scheduler credits available to an actor.
pub type StoredMoves = u16;
/// Signed current or maximum hit-point value.
pub type HitPoints = i16;

/// Semantic effect identity stored by immutable catalogs.
///
/// The DOS data format overloaded the high bit of an effect-kind word: a
/// clear bit meant an ordinary effect kind, while a set bit made the lower
/// fifteen bits an action-definition index. Keeping those cases as enum
/// variants makes catalog rows readable and confines packing to the boundary
/// where a live [`EffectRecord`] must reproduce the recovered representation.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum CatalogEffect {
    /// A direct effect kind compared by gameplay rules.
    Kind(EffectKind),
    /// An action definition whose strength and default handler seed a record.
    Action(ActionDefinitionId),
}

impl CatalogEffect {
    /// Convert the semantic identity to the packed word used by live records.
    pub const fn record_kind(self) -> EffectKind {
        const ACTION_REFERENCE_MARK: EffectKind = 1 << 15;
        match self {
            Self::Kind(kind) => kind,
            Self::Action(action) => ACTION_REFERENCE_MARK | action,
        }
    }

    /// Return the referenced action, or `None` for an ordinary effect kind.
    pub const fn action_definition(self) -> Option<ActionDefinitionId> {
        match self {
            Self::Kind(_) => None,
            Self::Action(action) => Some(action),
        }
    }
}

impl Default for CatalogEffect {
    fn default() -> Self {
        Self::Kind(0)
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Row and column of one cell in the generated dungeon.
pub struct Position {
    /// Dungeon-map row.
    pub row: u8,
    /// Dungeon-map column.
    pub column: u8,
}

/// Numpad direction values used by the recovered movement tables.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum Direction {
    /// One cell southwest.
    SouthWest = 1,
    /// One cell south.
    South = 2,
    /// One cell southeast.
    SouthEast = 3,
    /// One cell west.
    West = 4,
    /// One cell east.
    East = 6,
    /// One cell northwest.
    NorthWest = 7,
    /// One cell north.
    North = 8,
    /// One cell northeast.
    NorthEast = 9,
}

impl Direction {
    /// All eight directions in recovered numpad order.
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

    /// Return the signed row delta for one step.
    pub const fn row_step(self) -> i16 {
        match self {
            Self::SouthWest | Self::West | Self::NorthWest => -1,
            Self::South | Self::North => 0,
            Self::SouthEast | Self::East | Self::NorthEast => 1,
        }
    }

    /// Return the signed column delta for one step.
    pub const fn column_step(self) -> i16 {
        match self {
            Self::SouthWest | Self::South | Self::SouthEast => 1,
            Self::West | Self::East => 0,
            Self::NorthWest | Self::North | Self::NorthEast => -1,
        }
    }

    /// Report whether a step changes both map axes and therefore costs a
    /// diagonal movement increment.
    pub const fn is_diagonal(self) -> bool {
        matches!(
            self,
            Self::SouthWest | Self::SouthEast | Self::NorthWest | Self::NorthEast
        )
    }

    /// Report whether this is a due-north or due-south step.
    pub const fn is_vertical(self) -> bool {
        matches!(self, Self::South | Self::North)
    }
}

impl Position {
    /// Construct a position from its dungeon row and column.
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
    /// Construct an identity for an existing arena slot.
    pub const fn from_index(index: usize) -> Self {
        Self {
            index: index as u32,
            marker: PhantomData,
        }
    }

    /// Return the zero-based arena slot.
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
    /// Append a record and return its stable typed identity.
    pub fn insert(&mut self, value: T) -> Id<T> {
        let id = Id::from_index(self.records.len());
        self.records.push(value);
        id
    }

    /// Borrow the record identified by `id`.
    pub fn get(&self, id: Id<T>) -> &T {
        &self.records[id.index()]
    }

    /// Mutably borrow the record identified by `id`.
    pub fn get_mut(&mut self, id: Id<T>) -> &mut T {
        &mut self.records[id.index()]
    }

    /// Return the number of allocated slots, including detached records.
    pub fn len(&self) -> usize {
        self.records.len()
    }

    /// Report whether the arena contains no allocated slots.
    pub fn is_empty(&self) -> bool {
        self.records.is_empty()
    }
}

impl Arena<EffectRecord> {
    /// Find the first effect of `kind` in a linked effect chain.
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

    /// Find the first effect carrying `tag` in a linked effect chain.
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

    /// Allocate an effect and prepend it to a doubly linked chain.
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

    /// Unlink an effect without invalidating its stable arena identity.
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
/// Recovered `count d faces + base` random-value definition.
pub struct Dice {
    /// Number of dice to roll.
    pub count: GameInt,
    /// Number of faces on each die; zero denotes a fixed/base definition.
    pub faces: GameInt,
    /// Fixed amount added to the dice total.
    pub base: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Combinable lifecycle and chain flags stored on an effect.
pub struct EffectFlags(pub GameWord);

impl EffectFlags {
    /// The following record belongs to the same logical effect run.
    pub const CHAINED: GameWord = 1;
    /// Record has been returned to the recovered pool free list.
    pub const FREED: GameWord = 128;

    /// Test whether at least one requested lifecycle flag is set.
    pub const fn contains(self, flags: GameWord) -> bool {
        self.0 & flags != 0
    }

    /// Replace the complete flag word.
    pub fn replace(&mut self, flags: GameWord) {
        self.0 = flags;
    }

    /// Set one or more flags without clearing existing ones.
    pub fn insert(&mut self, flags: GameWord) {
        self.0 |= flags;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// One enchantment, condition, property, or action parameter record.
pub struct EffectRecord {
    /// Next record in the recovered intrusive chain.
    pub next: Option<Id<EffectRecord>>,
    /// Previous record in the recovered intrusive chain.
    pub previous: Option<Id<EffectRecord>>,
    /// Semantic kind discriminator used by the recovered rules.
    pub kind: EffectKind,
    /// Dispatch selector used when the effect is applied or expires.
    pub handler: EffectHandler,
    /// Recovered combinable behavior flags.
    pub flags: EffectFlags,
    /// Family tag used by effect lookup and combination rules.
    pub tag: EffectTag,
    /// Secondary signed value interpreted by the selected effect.
    pub strength: GameInt,
    /// Primary signed magnitude interpreted by the selected effect.
    pub magnitude: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Combinable identity, inventory, and generation flags stored on an item.
pub struct ItemFlags(pub GameWord);

impl ItemFlags {
    /// Item continues a compound logical object.
    pub const CHAINED: GameWord = 1;
    /// True name and properties are known to the player.
    pub const IDENTIFIED: GameWord = 2;
    /// Item belongs to shop inventory rather than an ordinary carrier.
    pub const SHOP_STOCK: GameWord = 4;
    /// Monetary value has been appraised.
    pub const APPRAISED: GameWord = 8;
    /// Item is contained by a floor pile/container chain.
    pub const IN_PILE: GameWord = 16;
    /// Spell page has been modified by spell weaving.
    pub const SPELL_WOVEN: GameWord = 32;
    /// Spellbook or page belongs to the first (arcane) tradition.
    pub const FIRST_SPELL_TRADITION: GameWord = 64;
    /// Spellbook or page belongs to the second (divine) tradition.
    pub const SECOND_SPELL_TRADITION: GameWord = 128;
    /// Recovered context alias: the same bit prevents impact breakage.
    pub const IMPACT_PROTECTED: GameWord = 128;
    /// Item carries the blessed generation state.
    pub const BLESSED: GameWord = 256;
    /// Item carries the cursed generation state.
    pub const CURSED: GameWord = 512;
    /// Recovered context alias: the record is on the item free list.
    pub const FREED: GameWord = 128;

    /// Test whether at least one requested item flag is set.
    pub const fn contains(self, flags: GameWord) -> bool {
        self.0 & flags != 0
    }

    /// Set flags without clearing existing state.
    pub fn insert(&mut self, flags: GameWord) {
        self.0 |= flags;
    }

    /// Clear the requested flags.
    pub fn remove(&mut self, flags: GameWord) {
        self.0 &= !flags;
    }

    /// Replace the complete flag word.
    pub fn replace(&mut self, flags: GameWord) {
        self.0 = flags;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// One physical object, fixture, field carrier, or compound-object member.
pub struct Item {
    /// Next record in the recovered intrusive chain.
    pub next: Option<Id<Item>>,
    /// Previous record in the recovered intrusive chain.
    pub previous: Option<Id<Item>>,
    /// Generation/power level used for enchantments and scaling.
    pub level: GameInt,
    /// Durability/craftsmanship byte from the original item record.
    pub quality: u8,
    /// Unidentified appearance selector.
    pub appearance: u8,
    /// Weight/bulk contribution of one unit.
    pub grade: u8,
    /// Dungeon-map row.
    pub row: u8,
    /// Dungeon-map column.
    pub column: u8,
    /// Catalog variant selecting the concrete form.
    pub variant: u8,
    /// Recovered combinable behavior flags.
    pub flags: ItemFlags,
    /// Family index within `item_class`.
    pub kind: u8,
    /// Top-level item catalog class.
    pub item_class: u8,
    /// First effect attached to this record.
    pub effects: Option<Id<EffectRecord>>,
}

impl Item {
    /// Return the item's current map coordinates.
    pub const fn position(&self) -> Position {
        Position::new(self.row, self.column)
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Mutually interacting actor state bits used by AI and command scheduling.
pub struct ActorStateFlags(pub u8);

impl ActorStateFlags {
    /// Actor is awake and pursuing its quarry.
    pub const HUNTING: u8 = 1;
    /// Actor is asleep and does not take ordinary actions.
    pub const ASLEEP: u8 = 2;
    /// Actor has a spell-completion event pending.
    pub const CASTING: u8 = 4;
    /// Actor's perception ignores opaque cells.
    pub const SEES_THROUGH_WALLS: u8 = 8;
    /// Actor may substitute a random direction or action.
    pub const CONFUSED: u8 = 16;
    /// Actor is concealed from ordinary perception.
    pub const HIDDEN: u8 = 32;
    /// Actor can perceive hidden creatures.
    pub const SEES_HIDDEN: u8 = 64;
    /// Actor has left ordinary map participation.
    pub const GONE: u8 = 128;

    /// Test whether at least one requested actor-state bit is set.
    pub const fn contains(self, flags: u8) -> bool {
        self.0 & flags != 0
    }

    /// Replace the complete actor-state word.
    pub fn replace(&mut self, flags: u8) {
        self.0 = flags;
    }

    /// Set actor-state bits without disturbing unrelated state.
    pub fn insert(&mut self, flags: u8) {
        self.0 |= flags;
    }

    /// Clear actor-state bits without disturbing unrelated state.
    pub fn remove(&mut self, flags: u8) {
        self.0 &= !flags;
    }

    /// Select exactly one of hunting, sleeping, or casting while preserving
    /// unrelated state bits.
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
/// Context-dependent actor capability and restriction bits.
pub struct ActorModes(pub u8);

impl ActorModes {
    /// AI never performs its ordinary noticing transition.
    pub const NEVER_NOTICES: u8 = 1;
    /// Parley cannot turn this actor into a follower.
    pub const REJECTS_RECRUITING: u8 = 2;
    /// Recovered context bit restricting shop behavior.
    pub const SHOP_RESTRICTED: u8 = 4;
    /// The same recovered bit means that player commands are unavailable.
    pub const ACTION_BLOCKED: u8 = 4;
    /// Actor is flying above floor interactions.
    pub const FLYING: u8 = 16;
    /// Actor is levitated above the floor.
    pub const LEVITATED: u8 = 32;
    /// Recovered alias: the same mode byte means wall-clinging to movement.
    pub const WALL_CLINGING: u8 = 32;
    /// Actor AI considers objects lying in its cell.
    pub const SCANS_FLOOR: u8 = 64;
    /// Recovered alias: the same bit means a trap or web is holding the actor.
    pub const HELD: u8 = 64;
    /// Actor is unable to use ordinary sight.
    pub const CANNOT_SEE: u8 = 128;

    /// Test whether at least one requested actor-mode bit is set.
    pub const fn contains(self, flags: u8) -> bool {
        self.0 & flags != 0
    }

    /// Enable actor capabilities or restrictions selected by `flags`.
    pub fn insert(&mut self, flags: u8) {
        self.0 |= flags;
    }

    /// Disable actor capabilities or restrictions selected by `flags`.
    pub fn remove(&mut self, flags: u8) {
        self.0 &= !flags;
    }

    /// Clear all bits selected by `mask`.
    pub fn clear_mask(&mut self, mask: u8) {
        self.0 &= !mask;
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Actor template variant; for human heroes this is the character-class ID.
pub struct ActorVariant(pub u8);

/// Named human class variants used by hero selection and advancement tables.
///
/// `ActorVariant` remains the stored type because the same byte selects forms
/// for every monster species. This enum is the closed semantic subset for
/// human classes and prevents class policy from being expressed as raw bytes.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum CharacterClass {
    /// Direct weapon specialist.
    Fighter = 1,
    /// General arcane spellcaster.
    Mage = 2,
    /// Martial/arcane hybrid.
    Ranger = 3,
    /// Armoured physical specialist.
    Knight = 4,
    /// Accurate offensive specialist.
    Assassin = 5,
    /// Physical/divine hybrid.
    Monk = 6,
    /// Illusion-oriented arcane caster.
    Illusionist = 7,
    /// Death-oriented arcane caster.
    Necromancer = 8,
    /// Item/transformation-oriented arcane caster.
    Alchemist = 9,
    /// General item specialist; defined but absent from the shareware draw.
    Rogue = 10,
    /// Stealth and lock/trap specialist.
    Thief = 11,
    /// General divine spellcaster.
    Priest = 12,
    /// High-stat stealth fighter.
    Ninja = 13,
    /// Nature-oriented divine caster.
    Druid = 14,
    /// Armoured martial/divine hybrid.
    Paladin = 15,
    /// Advanced fighter template not used by the shareware hero draw.
    MasterFighter = 18,
    /// Advanced thief template not used by the shareware hero draw.
    MasterThief = 19,
    /// Dual arcane/divine caster included in the shareware hero draw.
    Bishop = 20,
    /// Advanced martial/arcane hybrid.
    Samurai = 21,
}

impl ActorVariant {
    /// Variants whose level-up mana gain is governed by wisdom.
    pub const PRIESTLY: [u8; 7] = [
        CharacterClass::Monk as u8,
        CharacterClass::Priest as u8,
        CharacterClass::Druid as u8,
        CharacterClass::Paladin as u8,
        CharacterClass::Bishop as u8,
        22, // Priestess actor form.
        23, // Cardinal actor form.
    ];

    /// Report whether level-up mana is derived from wisdom rather than
    /// intelligence for this actor form.
    pub const fn is_priestly(self) -> bool {
        self.0 == CharacterClass::Monk as u8
            || self.0 == CharacterClass::Priest as u8
            || self.0 == CharacterClass::Druid as u8
            || self.0 == CharacterClass::Paladin as u8
            || self.0 == CharacterClass::Bishop as u8
            || self.0 == 22
            || self.0 == 23
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Mutable combat, advancement, and scheduling values for one actor.
pub struct ActorStats {
    /// Effective STR, DEX, CON, INT, WIS, and CHA after active effects.
    pub working_stats: [u8; 6],
    /// Persistent STR, DEX, CON, INT, WIS, and CHA before temporary effects.
    pub base_stats: [u8; 6],
    /// Base percentage contribution to physical accuracy.
    pub to_hit: u8,
    /// Base physical damage before weapons and target mitigation.
    pub damage: u8,
    /// Maximum hit points.
    pub maximum_hit_points: HitPoints,
    /// Current hit points; zero or less is fatal.
    pub hit_points: HitPoints,
    /// Maximum mana.
    pub maximum_mana: u8,
    /// Current spendable spell mana.
    pub mana: u8,
    /// Total accumulated experience points displayed as `EPS`.
    pub experience: Experience,
    /// Effective scheduling pace after effects and encumbrance.
    pub working_pace: u8,
    /// Persistent scheduling pace before temporary modifiers.
    pub pace: u8,
    /// Base concealment/perception difficulty.
    pub stealth: u8,
    /// Base contribution used by the displayed effective armour class.
    pub armour_base: u8,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// The sixteen recovered body/hand equipment slots for one actor.
pub struct EquipmentSlots {
    /// Item identity occupying each recovered slot, or `None` when empty.
    pub items: [Option<Id<Item>>; 16],
}

impl EquipmentSlots {
    /// Right-hand slot index.
    pub const RIGHT_HAND: usize = 0;
    /// Left-hand slot index.
    pub const LEFT_HAND: usize = 1;
    /// Dedicated shield-arm slot index.
    pub const SHIELD_ARM: usize = 2;

    /// Return the item held in the right hand.
    pub fn right_hand(&self) -> Option<Id<Item>> {
        self.items[Self::RIGHT_HAND]
    }

    /// Return the item held in the left hand.
    pub fn left_hand(&self) -> Option<Id<Item>> {
        self.items[Self::LEFT_HAND]
    }

    /// Replace the right-hand item identity.
    pub fn set_right_hand(&mut self, item: Option<Id<Item>>) {
        self.items[Self::RIGHT_HAND] = item;
    }

    /// Replace the left-hand item identity.
    pub fn set_left_hand(&mut self, item: Option<Id<Item>>) {
        self.items[Self::LEFT_HAND] = item;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// One hero, follower, townsperson, monster, or generated cell entity.
pub struct Actor {
    /// Next record in the recovered intrusive chain.
    pub next: Option<Id<Actor>>,
    /// Previous record in the recovered intrusive chain.
    pub previous: Option<Id<Actor>>,
    /// First effect attached to this record.
    pub effects: Option<Id<EffectRecord>>,
    /// Party leader when this actor is a recruited follower.
    pub leader: Option<Id<Actor>>,
    /// Current AI pursuit or combat target.
    pub quarry: Option<Id<Actor>>,
    /// Combat, attribute, resource, and advancement values.
    pub stats: ActorStats,
    /// Head of the carried pack-item chain.
    pub inventory: Option<Id<Item>>,
    /// Body and hand slots; absent for actors without equipment storage.
    pub equipment: Option<EquipmentSlots>,
    /// Scheduled spell or other actor-owned event.
    pub pending_action: Option<Id<EventRecord>>,
    /// Banked scheduler credits used to decide when this actor acts again.
    pub stored_moves: StoredMoves,
    /// Creature template variant. For the hero species this ordinal also
    /// selects the character class, which is why class-specific helpers live
    /// on [`ActorVariant`].
    pub variant: ActorVariant,
    /// Index of the creature or item kind in its catalog.
    pub kind_index: u8,
    /// Character or creature level, capped at 30 during generation.
    pub level: u8,
    /// Generated armour defense used by combat resolution.
    pub armour: u8,
    /// Generated shield defense used by combat resolution.
    pub shield: u8,
    /// Current dungeon-map position.
    pub position: Position,
    /// Bit flags describing state.
    pub state_flags: ActorStateFlags,
    /// Original VGA map-symbol selector.
    pub glyph: u8,
    /// The original record uses one byte as a monster temperament or, for a
    /// worshipper, a deity ordinal. Keeping that shared semantic value in one
    /// field preserves the recovered alias without a C union or duplicated
    /// state.
    pub disposition: ActorDisposition,
    /// Recovered combinable actor-mode flags.
    pub modes: ActorModes,
    /// Player-facing or catalog name.
    pub name: String,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Shared byte interpreted as temperament for monsters or deity for worshippers.
pub struct ActorDisposition(pub u8);

impl Default for ActorDisposition {
    fn default() -> Self {
        Self(Deity::Gaia as u8)
    }
}

impl ActorDisposition {
    /// Read the underlying byte as a temperament rank.
    pub const fn temperament(self) -> u8 {
        self.0
    }

    /// Store a temperament rank in the shared byte.
    pub fn set_temperament(&mut self, temperament: u8) {
        self.0 = temperament;
    }

    /// Read the underlying byte as a deity ordinal.
    pub const fn deity(self) -> Deity {
        Deity::from_ordinal(self.0)
    }

    /// Store a deity ordinal in the shared byte.
    pub fn set_deity(&mut self, deity: Deity) {
        self.0 = deity as u8;
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
/// The nine deities tracked by prayer, favour, and calendar rules.
pub enum Deity {
    /// Odin, the first deity in the recovered prayer table.
    Odin = 0,
    /// Zeus, the second deity in the recovered prayer table.
    Zeus = 1,
    /// Freya, the third deity in the recovered prayer table.
    Freya = 2,
    /// Crom, the fourth deity in the recovered prayer table.
    Crom = 3,
    #[default]
    /// Gaia, the fifth deity in the recovered prayer table.
    Gaia = 4,
    /// Frigga, the sixth deity in the recovered prayer table.
    Frigga = 5,
    /// Apollo, the seventh deity in the recovered prayer table.
    Apollo = 6,
    /// Mars, the eighth deity in the recovered prayer table.
    Mars = 7,
    /// Loki, the ninth deity in the recovered prayer table.
    Loki = 8,
}

impl Deity {
    /// All deities in their recovered table order.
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

    /// Return the deity's catalog/favour-array index.
    pub const fn index(self) -> usize {
        self as usize
    }

    /// Convert a recovered one-based random roll to a deity.
    pub const fn from_roll(roll: GameInt) -> Self {
        Self::ALL[(roll - 1) as usize]
    }

    /// Convert a stored zero-based ordinal to a deity.
    pub const fn from_ordinal(ordinal: u8) -> Self {
        Self::ALL[ordinal as usize]
    }

    /// Return the player-facing deity name.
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
/// In-world calendar advanced separately from the action scheduler clock.
pub struct Calendar {
    /// Sub-hour calendar ticks.
    pub ticks: GameInt,
    /// Hour within the current day.
    pub hour: GameInt,
    /// Day within the current month.
    pub day: GameInt,
    /// Month within the current year.
    pub month: GameInt,
    /// Current in-world year.
    pub year: GameInt,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
/// Semantic callback scheduled by an [`EventRecord`].
pub enum EventCallback {
    /// Recurring level-wide maintenance callback.
    LevelPeriodic,
    /// Deeper level/world callback recovered from the second scheduler slot.
    LevelDeep,
    /// Finish a previously scheduled spell cast.
    SpellCompletion,
    /// Preserve a less common recovered numeric callback selector.
    Other(GameInt),
}

impl Default for EventCallback {
    fn default() -> Self {
        Self::Other(0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// One ordered scheduler entry for a spell, actor, effect, or level callback.
pub struct EventRecord {
    /// Wrapping game-clock tick at which the callback becomes due.
    pub due_tick: GameClock,
    /// Rescheduling interval, or zero for a one-shot event.
    pub repeat_period: GameInt,
    /// Semantic callback to dispatch.
    pub callback: EventCallback,
    /// Callback-specific recovered integer argument.
    pub integer_argument: GameInt,
    /// Effect kept reachable until the event fires.
    pub held_effect: Option<Id<EffectRecord>>,
    /// Item kept reachable until the event fires.
    pub held_item: Option<Id<Item>>,
    /// Actor kept reachable until the event fires.
    pub held_actor: Option<Id<Actor>>,
}

#[derive(Clone, Debug, Default)]
/// Canonical persistent world state shared by all translated gameplay modules.
pub struct GameState {
    /// Owning arena for every allocated actor record.
    pub actors: Arena<Actor>,
    /// Owning arena for every allocated item record.
    pub items: Arena<Item>,
    /// Owning arena for every allocated effect record.
    pub effects: Arena<EffectRecord>,
    /// Owning arena for every allocated scheduler record.
    pub event_records: Arena<EventRecord>,
    /// Ordered identities of active scheduler records.
    pub event_queue: Vec<Id<EventRecord>>,
    /// Player-controlled hero.
    pub hero: Option<Id<Actor>>,
    /// Actor currently represented by the side/status panel.
    pub focus_actor: Option<Id<Actor>>,
    /// Head of the world actor chain.
    pub creature_head: Option<Id<Actor>>,
    /// Wrapping action-scheduler clock displayed as `TIME`.
    pub game_clock: GameClock,
    /// Current dungeon depth displayed as `DunLev`.
    pub dungeon_level: GameInt,
    /// Whether casting asks for a level instead of using the hero's level.
    pub prompt_for_spell_level: bool,
    /// Terrain-art choice used for all five rubble character aliases.
    pub chosen_rubble_glyph: u8,
    /// Desired and last-painted map viewport origins.
    pub viewport: Viewport,
    /// Whether terrain generation may draw randomized floor variations.
    pub floor_scatter_enabled: bool,
    /// Whether the map view rather than an alternate panel is active.
    pub map_showing: bool,
    /// In-world date and hour state.
    pub calendar: Calendar,
    /// Terrain and per-cell entity heads.
    pub map: MapGrid,
    /// Item definitions, names, properties, and generation tables.
    pub item_catalog: ItemCatalog,
    /// Action, spell, reaction, and condition definitions.
    pub type_catalog: TypeCatalog,
    /// Actor templates, class thresholds, grants, and names.
    pub bestiary: BestiaryCatalog,
    /// Menu labels, slot captions, and equipment routing.
    pub menu_catalog: MenuCatalog,
}

/// Text tables owned by the recovered menu/display data segment. Native code
/// keeps each entry as a string instead of reconstructing pointers into a
/// serialized byte image.
#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct MenuCatalog {
    /// Formatting templates used by item and menu labels.
    pub label_templates: &'static [&'static str],
    /// Player-facing names of the sixteen equipment slots.
    pub equipment_slot_captions: &'static [&'static str],
    /// Whether each recovered equipment slot is selectable.
    pub equipment_slot_enabled: [bool; 16],
    /// Mapping from wearable categories to primary/fallback slots.
    pub equipment_slot_routes: [EquipmentSlotRoute; 14],
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Primary and fallback destination for one wearable item category.
pub struct EquipmentSlotRoute {
    /// Preferred equipment-slot index.
    pub slot: usize,
    /// Alternate slot when the preferred slot is occupied.
    pub fallback: Option<usize>,
}

/// Map cells currently framed by the gameplay viewport. The DOS renderer
/// stored these four values as unrelated globals; grouping them makes target
/// cursor scrolling explicit and host-independent.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Viewport {
    /// Desired topmost visible map row.
    pub top: u8,
    /// Desired leftmost visible map column.
    pub left: u8,
    /// Number of map rows in the view.
    pub rows: u8,
    /// Number of map columns in the view.
    pub columns: u8,
    /// Origin represented by the cells currently painted by the host.
    /// Keeping this distinct from the desired origin preserves the recovered
    /// renderer's unchanged-cell suppression without storing a second screen
    /// image or performing pointer arithmetic.
    pub drawn_top: u8,
    /// Left origin represented by the currently painted cells.
    pub drawn_left: u8,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Ranked prefix/form name used while describing generated actors.
pub struct BestiaryNameEntry {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Minimum generation rank at which this name is eligible.
    pub rank: u8,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Hit-point dice and kill reward attached to an actor template.
pub struct ActorTemplateHitDice {
    /// Base hit-point roll before level scaling.
    pub dice: Dice,
    /// Experience points awarded when this actor dies.
    pub experience: Experience,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Base generation, combat, attribute, glyph, and AI values for an actor form.
pub struct ActorTemplateAttributes {
    /// Exact original VGA map glyph selector.
    pub glyph: u8,
    /// Generated armour defense before level scaling.
    pub armour: u8,
    /// Generated shield defense before level scaling.
    pub shield: u8,
    /// Base level for non-levelled random generation.
    pub base_level: u8,
    /// Base scheduler pace; lower values generally act more often.
    pub pace: u8,
    /// Base strength attribute.
    pub strength: u8,
    /// Base intelligence attribute.
    pub intelligence: u8,
    /// Base agility/dexterity attribute.
    pub agility: u8,
    /// Base wisdom attribute.
    pub wisdom: u8,
    /// Base constitution attribute.
    pub constitution: u8,
    /// Base charisma attribute.
    pub charisma: u8,
    /// Base physical hit-chance contribution.
    pub to_hit: u8,
    /// Base physical damage contribution.
    pub damage: u8,
    /// Base displayed/effect-modified armour class.
    pub armour_base: u8,
    /// Base stealth/perception difficulty.
    pub stealth_base: u8,
    /// Initial [`ActorModes`] bits.
    pub modes: u8,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Bit selections into the recovered actor grant tables.
pub struct ActorGrantMasks {
    /// Six masks whose set bits select innate effects and traits.
    pub tables: [GameWord; 6],
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Complete catalog definition used to manufacture one actor form.
pub struct ActorTemplate {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Indices into [`BestiaryCatalog::name_entries`]. The serialized zero
    /// terminator is deliberately absent from this native representation.
    pub form_name_indices: &'static [usize],
    /// Hit-point roll and kill reward.
    pub hit_dice: ActorTemplateHitDice,
    /// Base combat, attribute, glyph, and behavior values.
    pub attributes: ActorTemplateAttributes,
    /// Innate effects selected from shared grant tables.
    pub grant_masks: ActorGrantMasks,
    /// Generation traits such as level scaling, equipment, and spellbooks.
    pub traits: GameWord,
    /// Additional recovered class/species behavior flags.
    pub flags: GameWord,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Named species containing all of its legal actor forms.
pub struct ActorSpecies {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Concrete templates selectable within the species.
    pub variants: &'static [ActorTemplate],
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// One innate effect definition selected by an actor grant mask.
pub struct ActorGrant {
    /// Direct effect kind or action definition used to create the live record.
    pub effect: CatalogEffect,
    /// Effect dispatcher selector.
    pub handler: EffectHandler,
    /// Effect family tag.
    pub tag: EffectTag,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Names, species templates, grants, XP thresholds, and death text.
pub struct BestiaryCatalog {
    /// Ranked form-name prefixes used in generated descriptions.
    pub name_entries: &'static [BestiaryNameEntry],
    /// All actor species and their variants.
    pub species: Vec<ActorSpecies>,
    /// Seven sixteen-entry grant tables followed by the six-entry flag table.
    pub grant_tables: &'static [&'static [ActorGrant]],
    /// Text choices used by related actor properties such as alignment.
    pub related_choices: &'static [&'static str],
    /// Base advancement thresholds indexed by human class variant.
    pub experience_requirements: &'static [Experience],
    /// Random prose appended when an actor dies.
    pub death_phrases: &'static [&'static str],
    /// Effect identities that actor creation copies or links together.
    pub related_effects: &'static [CatalogEffect],
}

impl GameState {
    /// Prepend an actor to the world's doubly linked creature chain.
    pub fn prepend_creature(&mut self, actor: Id<Actor>) {
        let old_head = self.creature_head;
        self.actors.get_mut(actor).previous = None;
        self.actors.get_mut(actor).next = old_head;
        if let Some(old_head) = old_head {
            self.actors.get_mut(old_head).previous = Some(actor);
        }
        self.creature_head = Some(actor);
    }

    /// Snapshot the world creature chain in traversal order.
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
    /// No special semantic capability.
    pub const NONE: Self = Self(0);
    /// Shield/touchstone-like object may anchor the recovered gem chain.
    pub const GEM_CHAIN_ANCHOR: Self = Self(1 << 0);
    /// Treasure gem may follow a valid chain anchor.
    pub const GEM_CHAIN_FOLLOWER: Self = Self(1 << 1);
    /// Scroll.
    pub const SCROLL: Self = Self(1 << 2);
    /// Potion.
    pub const POTION: Self = Self(1 << 3);
    /// Spellbook.
    pub const SPELLBOOK: Self = Self(1 << 4);
    /// Coin.
    pub const COIN: Self = Self(1 << 5);
    /// Throne.
    pub const THRONE: Self = Self(1 << 6);
    /// Fountain.
    pub const FOUNTAIN: Self = Self(1 << 7);
    /// Digging tool.
    pub const DIGGING_TOOL: Self = Self(1 << 8);
    /// Door.
    pub const DOOR: Self = Self(1 << 9);
    /// Lock tool.
    pub const LOCK_TOOL: Self = Self(1 << 10);
    /// Throwable.
    pub const THROWABLE: Self = Self(1 << 11);
    /// Special activator.
    pub const SPECIAL_ACTIVATOR: Self = Self(1 << 12);
    /// Definition entries that exist for map semantics but are deliberately
    /// omitted from the topmost lying-object display pass.
    pub const UNDRAWN_MAP_FEATURE: Self = Self(1 << 13);

    /// Test whether the actor possesses every requested capability bit.
    pub const fn contains(self, capability: Self) -> bool {
        self.0 & capability.0 == capability.0
    }

    /// Return the union of two capability sets.
    pub const fn union(self, capability: Self) -> Self {
        Self(self.0 | capability.0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Item family shared by several named variants and one map glyph.
pub struct ItemKind {
    /// Exact original VGA map-symbol selector.
    pub glyph: u8,
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Concrete definitions within this item family.
    pub variants: &'static [ItemVariant],
    /// Number of leading variants eligible for random generation. Explicit
    /// manufacture requests may still select later variants directly.
    pub random_variant_limit: GameWord,
    /// Named behaviors formerly recognized through table addresses.
    pub capabilities: ItemKindCapabilities,
}

/// Index of one base enchantment definition in [`ItemCatalog`].
pub type EnchantmentDefinitionId = usize;
/// Index of one chained generated-property template.
pub type PropertyTemplateId = usize;
/// Ordered alternatives eligible for one generated property choice.
pub type PropertyGroup = &'static [PropertyTemplateId];

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Concrete named item definition within an [`ItemKind`].
pub struct ItemVariant {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Primary use, damage, nutrition, or power dice as interpreted by kind.
    pub primary_dice: Dice,
    /// Secondary/impact dice as interpreted by kind.
    pub secondary_dice: Dice,
    /// Base appraisal value before properties and charisma adjustments.
    pub base_value: GameInt,
    /// Minimum generation rank/depth.
    pub rank: u8,
    /// Weight/bulk contribution of one item.
    pub grade: u8,
    /// Unidentified appearance selector.
    pub appearance: u8,
    /// Always-attached enchantment definitions.
    pub enchantments: &'static [EnchantmentDefinitionId],
    /// Random property alternatives considered during manufacture.
    pub property_groups: &'static [PropertyGroup],
    /// Wear/weapon/use category bits.
    pub categories: GameWord,
    /// Initial [`ItemFlags`] and generation behavior bits.
    pub flags: GameWord,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// One definition in a possibly chained generated-property run.
pub struct GenerationTemplate {
    /// Direct effect kind or action definition created by this template.
    pub effect: CatalogEffect,
    /// Dispatcher to invoke when the property is transferred into an effect.
    pub into_handler: EffectHandler,
    /// Family tag written to the generated effect.
    pub into_tag: EffectTag,
    /// Primary signed magnitude interpreted by the selected effect.
    pub magnitude: GameInt,
    /// Next property-template identity, if this definition continues a run.
    pub chained_template: Option<PropertyTemplateId>,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Magnitude roll for one built-in item enchantment.
pub struct EnchantmentDefinition {
    /// Primary signed magnitude interpreted by the selected effect.
    pub magnitude: GameInt,
    /// Random component added to the fixed magnitude.
    pub dice: Dice,
}

/// Semantic alternatives stored in the recovered action table's
/// `applicability` union. An action either carries a mask to set/clear or an
/// actor kind used as an applicability gate; native code never aliases the
/// two through raw storage.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum ActionApplicability {
    #[default]
    /// Action carries no applicability restriction.
    None,
    /// Mask cleared or tested by the selected action handler.
    ClearMask(GameWord),
    /// Action applies only to this actor-species kind.
    RequiredActorKind(u8),
}

/// Semantic alternatives stored in the recovered action table's `expiry`
/// union. `RequiredActorVariant(None)` is the original negative wildcard.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum ActionExpiry {
    #[default]
    /// Action carries no expiry parameter.
    None,
    /// Duration multiplier used when scheduling the effect.
    DurationScale(GameInt),
    /// Required actor form; `None` preserves the recovered negative wildcard.
    RequiredActorVariant(Option<u8>),
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// How an action accepts a property template during spell/item crafting.
pub enum CraftAttachmentKind {
    #[default]
    /// Action cannot accept this kind of crafted attachment.
    Unsupported,
    /// Action accepts the recovered paired attachment form.
    Paired,
    /// Action accepts the recovered single attachment form.
    Single,
}

impl ActionApplicability {
    /// Return the stored clear mask, or zero for the other alternatives.
    pub const fn clear_mask(self) -> GameWord {
        match self {
            Self::ClearMask(mask) => mask,
            Self::None | Self::RequiredActorKind(_) => 0,
        }
    }
}

impl ActionExpiry {
    /// Return the stored duration scale, or zero for the other alternatives.
    pub const fn duration_scale(self) -> GameInt {
        match self {
            Self::DurationScale(scale) => scale,
            Self::None | Self::RequiredActorVariant(_) => 0,
        }
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Complete definition of one spell, condition, or effect-table action.
pub struct ActionDefinition {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Short condition phrase shown by the monster-status screen. This was
    /// the recovered C definition's `gone_text` pointer.
    pub condition_text: &'static str,
    /// Scheduler cost charged for attempting the action.
    pub action_cost: u8,
    /// Mana consumed after the action passes initial validation.
    pub mana_cost: u8,
    /// Minimum spell tier used by capability and menu calculations.
    pub spell_level: u8,
    /// Definition-specific power/strength word.
    pub strength: GameWord,
    /// Primary action dispatcher selector.
    pub handler: GameInt,
    /// Travelling/area glyph and semantic handler selectors from the master
    /// action definition. The selectors are dispatched by `typeall`, never
    /// cast back into host function pointers.
    pub glyph: u8,
    /// Handler invoked when the action reaches an actor.
    pub on_creature_handler: GameInt,
    /// Handler invoked when the action reaches a floor object.
    pub on_lying_handler: GameInt,
    /// Handler invoked regardless of the target layer.
    pub always_handler: GameInt,
    /// The original table stores the radius/amount divisor in one byte.
    pub amount_divisor: u8,
    /// Signed 16-bit effect identifier from the original `int` field.
    pub effect_kind: GameInt,
    /// Recovered combinable behavior flags.
    pub flags: GameWord,
    /// Typed interpretation of the recovered applicability union.
    pub applicability: ActionApplicability,
    /// Typed interpretation of the recovered expiry union.
    pub expiry: ActionExpiry,
    /// Handler assigned to a newly created effect record.
    pub created_record_handler: GameInt,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Actions, spell lists, crafting routes, and positioned-action scratch state.
pub struct TypeCatalog {
    /// Master action definitions indexed by spell/effect selector.
    pub actions: &'static [ActionDefinition],
    /// Action indexes appearing in divine spellbooks.
    pub divine_spells: &'static [usize],
    /// Action indexes appearing in arcane spellbooks.
    pub arcane_spells: &'static [usize],
    /// One semantic craft route per action definition. This replaces the
    /// recovered parallel integer table.
    pub craft_attachments: &'static [CraftAttachmentKind],
    /// Scratch origin used while a positioned chained action is expanded.
    pub positioned_effect_origin: Position,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Complete item families plus generated-property and enchantment definitions.
pub struct ItemCatalog {
    /// Item kinds grouped by their top-level class number.
    pub class_tables: Vec<&'static [ItemKind]>,
    /// Templates used to generate chained magical properties.
    pub property_templates: &'static [GenerationTemplate],
    /// Fixed/random definitions for built-in enchantments.
    pub enchantment_definitions: &'static [EnchantmentDefinition],
    /// Mutable player-assigned and generated-name storage.
    pub name_slots: Vec<String>,
    /// Structured property-group selections for the two actor contexts used
    /// when an active field item is manufactured on an empty cell.
    pub hero_field_property_group: usize,
    /// Property-group index used for non-hero active field manufacture.
    pub other_field_property_group: usize,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Recovered terrain code stored in each dungeon cell.
pub struct TerrainKind(pub GameWord);

impl TerrainKind {
    /// Cell currently contains an occupying room/corridor feature.
    pub const OCCUPIED: Self = Self(2);
    /// Wall-generation marker used while rooms are carved.
    pub const WALLED: Self = Self(3);
    /// Ordinary walkable floor.
    pub const PLAIN: Self = Self(6);
    /// Solid opaque stone wall.
    pub const WALL: Self = Self(8);
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Cached presentation state for one dungeon cell.
pub struct ScreenCell {
    /// Last selected map glyph or terrain-picture code.
    pub glyph: u8,
    /// Whether the renderer must repaint this cell.
    pub display_dirty: bool,
    /// Scratch mark used by bounded and spreading effect line passes.
    pub effect_marked: bool,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Terrain plus the independent object, actor, effect, and display layers.
pub struct MapCell {
    /// Base terrain code.
    pub terrain: TerrainKind,
    /// Head of objects lying in the cell.
    pub floor_items: Option<Id<Item>>,
    /// Actor currently occupying the cell.
    pub actor: Option<Id<Actor>>,
    /// Head of fields and other cell-local effects.
    pub effects: Option<Id<EffectRecord>>,
    /// Cached glyph and dirty/algorithm scratch flags.
    pub screen: ScreenCell,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Rectangular dungeon storage indexed by semantic [`Position`].
pub struct MapGrid {
    cells: Vec<Vec<MapCell>>,
}

impl MapGrid {
    /// Allocate a map with `rows` by `columns` default cells.
    pub fn new(rows: usize, columns: usize) -> Self {
        Self {
            cells: vec![vec![MapCell::default(); columns]; rows],
        }
    }

    /// Borrow one cell; callers must supply an in-bounds position.
    pub fn cell(&self, position: Position) -> &MapCell {
        &self.cells[usize::from(position.row)][usize::from(position.column)]
    }

    /// Mutably borrow one cell; callers must supply an in-bounds position.
    pub fn cell_mut(&mut self, position: Position) -> &mut MapCell {
        &mut self.cells[usize::from(position.row)][usize::from(position.column)]
    }

    /// Test whether `position` addresses an allocated cell in this map.
    pub fn contains(&self, position: Position) -> bool {
        self.cells
            .get(usize::from(position.row))
            .is_some_and(|row| row.get(usize::from(position.column)).is_some())
    }

    /// Remove all per-cell actor, object, and effect heads while retaining terrain.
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
    /// Return an item-kind definition by class and family index.
    pub fn kind(&self, item_class: u8, kind: u8) -> &ItemKind {
        &self.class_tables[usize::from(item_class)][usize::from(kind)]
    }

    /// Return a terrain or fixture definition from recovered item class nine.
    pub fn terrain_or_fixture(&self, terrain: TerrainKind) -> &ItemKind {
        &self.class_tables[9][usize::from(terrain.0)]
    }
}
