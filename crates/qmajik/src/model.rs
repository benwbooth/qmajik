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
pub(crate) fn test_item_classes(classes: Vec<Vec<ItemKind>>) -> &'static [ItemClassDefinition] {
    test_catalog_slice(
        classes
            .into_iter()
            .enumerate()
            .map(|(index, kinds)| ItemClassDefinition {
                class: ItemClass::from_index(index as u8)
                    .expect("test item class index must be valid"),
                kinds: test_catalog_slice(kinds),
            })
            .collect(),
    )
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
/// Stable key of one entry in [`TypeCatalog::actions`].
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

/// Semantic value written to the overloaded `tag` word of a live effect.
///
/// Most records use this word as an event, stacking, or lookup family. Item
/// adjective and suffix records instead store an action-definition key there;
/// the naming code follows that key to obtain player-facing text. Keeping the
/// alternatives distinct prevents those action keys from masquerading as
/// unexplained effect tags in immutable catalog data.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum CatalogRecordTag {
    /// No family or display-name reference is attached.
    #[default]
    None,
    /// An ordinary trigger, stacking, or lookup family.
    Family(EffectTag),
    /// Action text used as an item's adjective or `of ...` suffix.
    ActionName(ActionDefinitionId),
}

impl CatalogRecordTag {
    /// Convert the semantic catalog value to the overloaded live-record word.
    pub const fn record_tag(self) -> EffectTag {
        match self {
            Self::None => 0,
            Self::Family(tag) => tag,
            Self::ActionName(action) => action,
        }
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
    /// No actor capability or restriction modes are active.
    pub const NONE: Self = Self(0);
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
    /// Non-player/reserved class-table slot zero.
    pub const RESERVED_ZERO: Self = Self(0);
    /// Fighter player class.
    pub const FIGHTER: Self = Self(CharacterClass::Fighter as u8);
    /// Mage player class.
    pub const MAGE: Self = Self(CharacterClass::Mage as u8);
    /// Ranger player class.
    pub const RANGER: Self = Self(CharacterClass::Ranger as u8);
    /// Knight player class.
    pub const KNIGHT: Self = Self(CharacterClass::Knight as u8);
    /// Assassin player class.
    pub const ASSASSIN: Self = Self(CharacterClass::Assassin as u8);
    /// Monk player class.
    pub const MONK: Self = Self(CharacterClass::Monk as u8);
    /// Illusionist player class.
    pub const ILLUSIONIST: Self = Self(CharacterClass::Illusionist as u8);
    /// Necromancer player class.
    pub const NECROMANCER: Self = Self(CharacterClass::Necromancer as u8);
    /// Alchemist player class.
    pub const ALCHEMIST: Self = Self(CharacterClass::Alchemist as u8);
    /// Rogue player class.
    pub const ROGUE: Self = Self(CharacterClass::Rogue as u8);
    /// Thief player class.
    pub const THIEF: Self = Self(CharacterClass::Thief as u8);
    /// Priest player class.
    pub const PRIEST: Self = Self(CharacterClass::Priest as u8);
    /// Ninja player class.
    pub const NINJA: Self = Self(CharacterClass::Ninja as u8);
    /// Druid player class.
    pub const DRUID: Self = Self(CharacterClass::Druid as u8);
    /// Paladin player class.
    pub const PALADIN: Self = Self(CharacterClass::Paladin as u8);
    /// Reserved/non-player class-table slot sixteen.
    pub const RESERVED_SIXTEEN: Self = Self(16);
    /// Reserved/non-player class-table slot seventeen.
    pub const RESERVED_SEVENTEEN: Self = Self(17);
    /// Master-fighter player class.
    pub const MASTER_FIGHTER: Self = Self(CharacterClass::MasterFighter as u8);
    /// Master-thief player class.
    pub const MASTER_THIEF: Self = Self(CharacterClass::MasterThief as u8);
    /// Bishop player class.
    pub const BISHOP: Self = Self(CharacterClass::Bishop as u8);
    /// Samurai player class.
    pub const SAMURAI: Self = Self(CharacterClass::Samurai as u8);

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

/// Semantic identity of one slot in an actor's recovered equipment layout.
///
/// The discriminants preserve the array layout used by live actor state, while
/// catalog data and menu routing use names instead of bare array indexes.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum EquipmentSlot {
    /// Primary weapon or held item.
    #[default]
    RightHand = 0,
    /// Secondary weapon or held item.
    LeftHand = 1,
    /// Dedicated shield position.
    ShieldArm = 2,
    /// Belt-mounted equipment.
    Belt = 3,
    /// Helmet or other head covering.
    Head = 4,
    /// Necklace or neck-worn equipment.
    Neck = 5,
    /// Gloves or other hand covering.
    Hands = 6,
    /// Boots or other foot covering.
    Feet = 7,
    /// Right wrist.
    RightWrist = 8,
    /// Left wrist.
    LeftWrist = 9,
    /// Right ring finger.
    RightRingFinger = 10,
    /// Right index finger.
    RightIndexFinger = 11,
    /// Left ring finger.
    LeftRingFinger = 12,
    /// Left index finger.
    LeftIndexFinger = 13,
    /// Body armour.
    Armour = 14,
    /// Cloak worn over body armour.
    Cloak = 15,
}

impl EquipmentSlot {
    /// Convert the semantic slot to the live equipment-array index.
    pub const fn index(self) -> usize {
        self as usize
    }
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
    /// Player-facing definitions keyed by semantic equipment slot.
    pub equipment_slots: &'static [EquipmentSlotDefinition],
    /// Ordered slot candidates keyed by wearable item category.
    pub equipment_routes: &'static [EquipmentSlotRoute],
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// Ordered destination slots for one wearable item category.
pub struct EquipmentSlotRoute {
    /// Wear category represented by one low item-category bit.
    pub category: WearCategory,
    /// Preferred slot followed by every fallback candidate.
    pub slots: &'static [EquipmentSlot],
}

/// Semantic identity of a wearable item category.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum WearCategory {
    /// Rings, with four finger slots tried in order.
    #[default]
    Ring = 0,
    /// Body armour.
    Armour = 1,
    /// Cloaks.
    Cloak = 2,
    /// Helmets and other headwear.
    Head = 3,
    /// Necklaces and other neckwear.
    Neck = 4,
    /// Gloves and other hand coverings.
    Hands = 5,
    /// Boots and other footwear.
    Feet = 6,
    /// Wristwear, with the other wrist as fallback.
    Wrist = 7,
    /// Shields.
    Shield = 8,
    /// Belts.
    Belt = 9,
}

impl WearCategory {
    /// Every category in the bit order stored by item descriptors.
    pub const ALL: [Self; 10] = [
        Self::Ring,
        Self::Armour,
        Self::Cloak,
        Self::Head,
        Self::Neck,
        Self::Hands,
        Self::Feet,
        Self::Wrist,
        Self::Shield,
        Self::Belt,
    ];

    /// Bit tested in an item descriptor's wear-category mask.
    pub const fn mask(self) -> GameWord {
        1 << self as u8
    }
}

/// Caption and menu eligibility for one semantic equipment slot.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct EquipmentSlotDefinition {
    /// Slot described by this entry.
    pub slot: EquipmentSlot,
    /// Player-facing suffix used when listing an equipped item.
    pub caption: &'static str,
    /// Whether the slot may be selected as a pin/fastener anchor.
    pub accepts_fasteners: bool,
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
    /// Initial actor modes before the item-AI marker is removed.
    pub modes: ActorModes,
}

/// Stable monster-AI temperament stored in [`ActorDisposition`].
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum ActorTemperament {
    /// Avoids engagement unless the hero is sufficiently vulnerable.
    #[default]
    Timid = 0,
    /// Recovered temperament with no narrower behavior name yet.
    ReservedOne = 1,
    /// May reconsider pursuit on each AI decision.
    Reconsiders = 2,
    /// Recovered temperament with no narrower behavior name yet.
    ReservedThree = 3,
    /// One of the four dispositions that always accepts a visible quarry.
    AlwaysHuntsThree = 4,
    /// One of the four dispositions that always accepts a visible quarry.
    AlwaysHuntsFour = 5,
    /// Engages only when the hero is not too threatening.
    Wary = 6,
    /// One of the four dispositions that always accepts a visible quarry.
    AlwaysHuntsOne = 7,
    /// One of the four dispositions that always accepts a visible quarry.
    AlwaysHuntsTwo = 8,
}

impl ActorTemperament {
    /// Convert the stored zero-based temperament value into a semantic key.
    pub const fn from_ordinal(value: u8) -> Option<Self> {
        match value {
            0 => Some(Self::Timid),
            1 => Some(Self::ReservedOne),
            2 => Some(Self::Reconsiders),
            3 => Some(Self::ReservedThree),
            4 => Some(Self::AlwaysHuntsThree),
            5 => Some(Self::AlwaysHuntsFour),
            6 => Some(Self::Wary),
            7 => Some(Self::AlwaysHuntsOne),
            8 => Some(Self::AlwaysHuntsTwo),
            _ => None,
        }
    }
}

/// Stable species key stored in an actor record's `kind_index` byte.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum ActorSpeciesKind {
    /// Human heroes and townspeople.
    #[default]
    Human = 0,
    /// Mold and fungus creatures.
    Mold = 1,
    /// Ordinary and giant animals.
    Animal = 2,
    /// Undead creatures not covered by a narrower family.
    Undead = 3,
    /// Liches.
    Lich = 4,
    /// Vampires.
    Vampire = 5,
    /// Wraiths.
    Wraith = 6,
    /// Demons.
    Demon = 7,
    /// Devils.
    Devil = 8,
    /// Ghosts.
    Ghost = 9,
    /// Insects.
    Insect = 10,
    /// Dragons.
    Dragon = 11,
    /// Giants.
    Giant = 12,
    /// Orcs.
    Orc = 13,
    /// Goblins.
    Goblin = 14,
    /// Frogs.
    Frog = 15,
    /// Fairies.
    Fairy = 16,
    /// Carnivorous plants.
    CarnivorousPlant = 17,
    /// Trolls.
    Troll = 18,
    /// Jellies.
    Jelly = 19,
    /// Elementals.
    Elemental = 20,
    /// Angels.
    Angel = 21,
    /// Fish and aquatic creatures.
    Fish = 22,
}

impl ActorSpeciesKind {
    /// Convert a stored species byte into its semantic key.
    pub const fn from_index(index: u8) -> Option<Self> {
        match index {
            0 => Some(Self::Human),
            1 => Some(Self::Mold),
            2 => Some(Self::Animal),
            3 => Some(Self::Undead),
            4 => Some(Self::Lich),
            5 => Some(Self::Vampire),
            6 => Some(Self::Wraith),
            7 => Some(Self::Demon),
            8 => Some(Self::Devil),
            9 => Some(Self::Ghost),
            10 => Some(Self::Insect),
            11 => Some(Self::Dragon),
            12 => Some(Self::Giant),
            13 => Some(Self::Orc),
            14 => Some(Self::Goblin),
            15 => Some(Self::Frog),
            16 => Some(Self::Fairy),
            17 => Some(Self::CarnivorousPlant),
            18 => Some(Self::Troll),
            19 => Some(Self::Jelly),
            20 => Some(Self::Elemental),
            21 => Some(Self::Angel),
            22 => Some(Self::Fish),
            _ => None,
        }
    }
}

/// Player-facing relationship/alignment text keyed by temperament.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct TemperamentDescription {
    /// Temperament whose ordinal formerly selected this text by array index.
    pub temperament: ActorTemperament,
    /// Player-facing alignment phrase.
    pub text: &'static str,
}

/// How creature construction chooses the initial temperament.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum TemperamentProfile {
    /// Use one fixed temperament.
    #[default]
    Timid,
    /// Use the supplied fixed temperament.
    Fixed(ActorTemperament),
    /// Roll uniformly across the nine ordinary temperaments.
    Random,
    /// Use the recovered weighted timid-or-wary selection.
    MostlyTimid,
}

/// Semantic creature-generation behavior formerly packed into two masks.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActorGeneration {
    /// Scale level, defenses, attributes, and pace with dungeon depth.
    pub level_scaled: bool,
    /// Allocate equipment slots and generate an initial outfit.
    pub equipped: bool,
    /// Apply the special weapon/effect outfit branch.
    pub special_equipment: bool,
    /// Generate a divine spell library in the initial inventory.
    pub divine_library: bool,
    /// Generate an arcane spell library in the initial inventory.
    pub arcane_library: bool,
    /// Additional linked creatures created beside the first one.
    pub extra_pack_members: u8,
    /// Rule used to choose initial monster temperament.
    pub temperament: TemperamentProfile,
}

/// One innate capability applied while constructing an actor template.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ActorTemplateGrant {
    /// Attach a concrete effect record at the actor's generated level.
    Effect(ActorGrant),
    /// Let the actor perceive hidden creatures and objects.
    SeesHidden,
    /// Begin the actor hidden from ordinary sight.
    Hidden,
    /// Let sight checks pass through opaque terrain.
    SeesThroughWalls,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Complete catalog definition used to manufacture one actor form.
pub struct ActorTemplate {
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Ranked form names eligible for this template. The entries are stored
    /// directly rather than as indexes into a parallel global array.
    pub form_names: &'static [BestiaryNameEntry],
    /// Hit-point roll and kill reward.
    pub hit_dice: ActorTemplateHitDice,
    /// Base combat, attribute, glyph, and behavior values.
    pub attributes: ActorTemplateAttributes,
    /// Level scaling, equipment, spell-library, pack, and temperament rules.
    pub generation: ActorGeneration,
    /// Explicit innate effects and visibility capabilities.
    pub grants: &'static [ActorTemplateGrant],
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Named species containing all of its legal actor forms.
pub struct ActorSpecies {
    /// Stable key stored in live actor records.
    pub kind: ActorSpeciesKind,
    /// Player-facing or catalog name.
    pub name: &'static str,
    /// Concrete templates selectable within the species.
    pub variants: &'static [ActorTemplate],
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// One innate effect definition embedded directly in an actor template.
pub struct ActorGrant {
    /// Direct effect kind or action definition used to create the live record.
    pub effect: CatalogEffect,
    /// Effect dispatcher selector.
    pub handler: EffectHandler,
    /// Trigger/stacking family, or an explicitly typed overloaded tag value.
    pub tag: CatalogRecordTag,
}

/// Base experience threshold keyed by actor/class variant.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ClassExperienceRequirement {
    /// Actor/class variant to which this threshold applies.
    pub variant: ActorVariant,
    /// Base EPS total before per-level doubling and capped increments.
    pub base: Experience,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Names, species templates, grants, XP thresholds, and death text.
pub struct BestiaryCatalog {
    /// Catalog-wide form name used by the one global disguise/name effect.
    pub global_form_name: &'static str,
    /// All actor species and their variants.
    pub species: &'static [ActorSpecies],
    /// Extra effect applied by the special-equipment generation branch.
    pub special_equipment_grant: ActorGrant,
    /// Alignment/relationship text keyed by actor temperament.
    pub temperament_descriptions: &'static [TemperamentDescription],
    /// Base advancement thresholds keyed by actor/class variant.
    pub experience_requirements: &'static [ClassExperienceRequirement],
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

/// Top-level item table selected by the `item_class` byte in live records.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum ItemClass {
    /// Corpses and remains.
    #[default]
    Corpses = 0,
    /// General portable objects, food, tools, and containers.
    GeneralItems = 1,
    /// Primary weapon definitions.
    Weapons = 2,
    /// Primary armour definitions.
    Armour = 3,
    /// Restricted magical objects and consumables.
    RestrictedMagic = 4,
    /// Secondary weapon definitions.
    SecondaryWeapons = 5,
    /// Secondary armour definitions.
    SecondaryArmour = 6,
    /// Treasure and valuables.
    Treasure = 7,
    /// Traps and hazards represented as item records.
    Traps = 8,
    /// Terrain, doors, and other map fixtures.
    TerrainAndFixtures = 9,
}

impl ItemClass {
    /// Convert a stored item-class byte into its semantic key.
    pub const fn from_index(index: u8) -> Option<Self> {
        match index {
            0 => Some(Self::Corpses),
            1 => Some(Self::GeneralItems),
            2 => Some(Self::Weapons),
            3 => Some(Self::Armour),
            4 => Some(Self::RestrictedMagic),
            5 => Some(Self::SecondaryWeapons),
            6 => Some(Self::SecondaryArmour),
            7 => Some(Self::Treasure),
            8 => Some(Self::Traps),
            9 => Some(Self::TerrainAndFixtures),
            _ => None,
        }
    }
}

/// Item kinds associated with one explicit top-level class key.
#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemClassDefinition {
    /// Semantic class selected by live item records.
    pub class: ItemClass,
    /// Kinds belonging to this class, in their recovered per-class order.
    pub kinds: &'static [ItemKind],
}

/// Semantic use and equipment categories carried by an item definition.
///
/// The DOS table packed the ten wear locations and six broader use classes
/// into one word. Keeping that exact word behind named constants preserves the
/// rules while making generated catalog rows self-explanatory.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ItemCategoryFlags(pub GameWord);

impl ItemCategoryFlags {
    /// No equipment location or broader use category.
    pub const NONE: Self = Self(0);
    /// May be worn in one of the four ring slots.
    pub const RING: Self = Self(1 << WearCategory::Ring as u8);
    /// May be worn in the body-armour slot.
    pub const ARMOUR: Self = Self(1 << WearCategory::Armour as u8);
    /// May be worn in the cloak slot.
    pub const CLOAK: Self = Self(1 << WearCategory::Cloak as u8);
    /// May be worn on the head.
    pub const HEAD: Self = Self(1 << WearCategory::Head as u8);
    /// May be worn on the neck.
    pub const NECK: Self = Self(1 << WearCategory::Neck as u8);
    /// May be worn on the hands.
    pub const HANDS: Self = Self(1 << WearCategory::Hands as u8);
    /// May be worn on the feet.
    pub const FEET: Self = Self(1 << WearCategory::Feet as u8);
    /// May be worn on either wrist.
    pub const WRIST: Self = Self(1 << WearCategory::Wrist as u8);
    /// May be worn in the dedicated shield-arm slot.
    pub const SHIELD: Self = Self(1 << WearCategory::Shield as u8);
    /// May be worn on the belt.
    pub const BELT: Self = Self(1 << WearCategory::Belt as u8);
    /// Weapon-category marker present on every generated weapon definition.
    pub const WEAPON: Self = Self(1 << 10);
    /// Occupies both hands when wielded.
    pub const TWO_HANDED: Self = Self(1 << 11);
    /// May be selected by the read command.
    pub const READABLE: Self = Self(1 << 12);
    /// May be selected by the quaff command.
    pub const QUAFFABLE: Self = Self(1 << 13);
    /// May be worn, or eaten for item classes whose command reuses this bit.
    pub const WEARABLE_OR_EDIBLE: Self = Self(1 << 14);
    /// May be selected as a wand-like held item.
    pub const WAND: Self = Self(1 << 15);

    /// Return the exact packed word consumed by recovered gameplay rules.
    pub const fn bits(self) -> GameWord {
        self.0
    }

    /// Return the union of two semantic category sets.
    pub const fn union(self, other: Self) -> Self {
        Self(self.0 | other.0)
    }
}

impl std::ops::BitAnd<GameWord> for ItemCategoryFlags {
    type Output = GameWord;

    fn bitand(self, rhs: GameWord) -> Self::Output {
        self.0 & rhs
    }
}

/// Semantic generation behaviors packed beside an item variant.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ItemDescriptorFlags(pub GameWord);

impl ItemDescriptorFlags {
    /// No generation behavior and no quantity-die count.
    pub const NONE: Self = Self(0);
    /// Primary dice describe weapon damage.
    pub const HAS_DAMAGE_DICE: Self = Self(1 << 8);
    /// Primary dice describe armour or quality.
    pub const HAS_ARMOUR_DICE: Self = Self(1 << 9);
    /// Item may be blessed; the same recovered bit can defer appraisal.
    pub const MAY_BE_BLESSED_OR_WITHHOLDS_APPRAISAL: Self = Self(1 << 10);
    /// The low byte gives the number of quantity dice to roll.
    pub const HAS_QUANTITY_DICE: Self = Self(1 << 11);
    /// Identical items may merge into one stack.
    pub const STACKABLE: Self = Self(1 << 12);
    /// Recovered descriptor behavior bit 13 has no proven reader yet.
    pub const UNRESOLVED_BIT_13: Self = Self(1 << 13);
    /// Item fastens to another item or remains visible inside a container.
    pub const FASTENS_OR_LISTS_WHEN_CONTAINED: Self = Self(1 << 14);
    /// Item anchors a pile or stops descriptor-effect traversal.
    pub const ANCHORS_PILE_OR_STOPS_EFFECTS: Self = Self(1 << 15);

    /// Construct the low-byte quantity value that accompanies
    /// [`Self::HAS_QUANTITY_DICE`].
    pub const fn quantity_dice(count: u8) -> Self {
        Self(count as GameWord)
    }

    /// Return the exact packed word consumed by recovered gameplay rules.
    pub const fn bits(self) -> GameWord {
        self.0
    }

    /// Return the union of two semantic descriptor sets.
    pub const fn union(self, other: Self) -> Self {
        Self(self.0 | other.0)
    }
}

impl std::ops::BitAnd<GameWord> for ItemDescriptorFlags {
    type Output = GameWord;

    fn bitand(self, rhs: GameWord) -> Self::Output {
        self.0 & rhs
    }
}

/// Ordered effect records that together implement one generated item property.
pub type PropertyRecipe = &'static [GenerationTemplate];
/// Alternative property recipes eligible for one random generation choice.
pub type PropertyGroup = &'static [PropertyRecipe];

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
    /// Always-eligible enchantment definitions, stored directly rather than as
    /// indexes into an unrelated global table.
    pub enchantments: &'static [EnchantmentDefinition],
    /// Random property alternatives considered during manufacture.
    pub property_groups: &'static [PropertyGroup],
    /// Named wear, weapon, and command-selection categories.
    pub categories: ItemCategoryFlags,
    /// Named generation and descriptor-chain behavior.
    pub flags: ItemDescriptorFlags,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
/// One definition in a possibly chained generated-property run.
pub struct GenerationTemplate {
    /// Direct effect kind or action definition created by this template.
    pub effect: CatalogEffect,
    /// Dispatcher to invoke when the property is transferred into an effect.
    pub into_handler: EffectHandler,
    /// Semantic value written to the generated effect's overloaded tag word.
    pub into_tag: CatalogRecordTag,
    /// Primary signed magnitude interpreted by the selected effect.
    pub magnitude: GameInt,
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

/// Combinable behavior selected by an [`ActionDefinition`].
///
/// These names replace bare catalog mask words while retaining the exact bits
/// consumed by the translated dispatch code.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct ActionDefinitionFlags(pub GameWord);

impl ActionDefinitionFlags {
    /// No optional action behavior.
    pub const NONE: Self = Self(0);
    /// Recovered behavior bit zero has no proven reader yet.
    pub const UNRESOLVED_BIT_0: Self = Self(1);
    /// Add repeated applications to the existing magnitude.
    pub const STACKS_AMOUNT: Self = Self(1 << 1);
    /// Do not schedule the ordinary automatic expiry event.
    pub const SUPPRESSES_EVENT: Self = Self(1 << 3);
    /// Draw or traverse the effect boundary.
    pub const DRAWS_BOUNDARY: Self = Self(1 << 4);
    /// Multiply the transferred magnitude by four.
    pub const QUADRUPLES_AMOUNT: Self = Self(1 << 5);
    /// Divide and bias the transferred magnitude.
    pub const REDUCES_AMOUNT: Self = Self(1 << 6);
    /// Negate the transferred magnitude.
    pub const NEGATES_AMOUNT: Self = Self(1 << 7);
    /// Write zero rather than the source strength into the new record.
    pub const ZEROES_STRENGTH: Self = Self(1 << 8);
    /// Redraw actor-occupied cells after application.
    pub const INVALIDATES_ACTORS: Self = Self(1 << 9);
    /// Redraw affected terrain cells after application.
    pub const INVALIDATES_TERRAIN: Self = Self(1 << 10);
    /// Keep only one effect belonging to this definition.
    pub const UNIQUE: Self = Self(1 << 12);
    /// Apply the definition to actor state flags.
    pub const MODIFIES_STATE: Self = Self(1 << 14);
    /// Apply the definition to actor modes, or clear them at expiry.
    pub const MODIFIES_MODES: Self = Self(1 << 15);

    /// Return the exact packed word consumed by recovered gameplay rules.
    pub const fn bits(self) -> GameWord {
        self.0
    }

    /// Return the union of two semantic action behaviors.
    pub const fn union(self, other: Self) -> Self {
        Self(self.0 | other.0)
    }
}

impl std::ops::BitAnd<GameWord> for ActionDefinitionFlags {
    type Output = GameWord;

    fn bitand(self, rhs: GameWord) -> Self::Output {
        self.0 & rhs
    }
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
    /// Stable named key used by effects, spells, and crafting data.
    pub id: ActionDefinitionId,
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
    /// Direct effect kind or action identity created by this definition.
    pub effect_kind: CatalogEffect,
    /// Named combinable behavior flags.
    pub flags: ActionDefinitionFlags,
    /// Typed interpretation of the recovered applicability union.
    pub applicability: ActionApplicability,
    /// Typed interpretation of the recovered expiry union.
    pub expiry: ActionExpiry,
    /// Handler assigned to a newly created effect record.
    pub created_record_handler: GameInt,
    /// Whether this action accepts a paired, single, or no crafted property.
    pub craft_attachment: CraftAttachmentKind,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Actions, spell lists, crafting routes, and positioned-action scratch state.
pub struct TypeCatalog {
    /// Master action definitions carrying explicit spell/effect keys.
    pub actions: &'static [ActionDefinition],
    /// Action identities appearing in divine spellbooks.
    pub divine_spells: &'static [ActionDefinitionId],
    /// Action identities appearing in arcane spellbooks.
    pub arcane_spells: &'static [ActionDefinitionId],
    /// Scratch origin used while a positioned chained action is expanded.
    pub positioned_effect_origin: Position,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
/// Complete item families plus generated-property and enchantment definitions.
pub struct ItemCatalog {
    /// Item kinds grouped by an explicit top-level class key.
    pub classes: &'static [ItemClassDefinition],
    /// Mutable player-assigned and generated-name storage.
    pub name_slots: Vec<String>,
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
    /// Return every item kind belonging to one top-level class identity.
    pub fn kinds(&self, item_class: u8) -> &[ItemKind] {
        let class = ItemClass::from_index(item_class)
            .unwrap_or_else(|| panic!("invalid item class {item_class}"));
        self.classes
            .iter()
            .find(|definition| definition.class == class)
            .unwrap_or_else(|| panic!("missing item class {class:?}"))
            .kinds
    }

    /// Return an item-kind definition by class and family index.
    pub fn kind(&self, item_class: u8, kind: u8) -> &ItemKind {
        &self.kinds(item_class)[usize::from(kind)]
    }

    /// Return a terrain or fixture definition from recovered item class nine.
    pub fn terrain_or_fixture(&self, terrain: TerrainKind) -> &ItemKind {
        &self.kinds(9)[usize::from(terrain.0)]
    }
}

impl BestiaryCatalog {
    /// Look up a species by the semantic key encoded in a live actor record.
    pub fn species(&self, kind_index: u8) -> Option<&ActorSpecies> {
        let kind = ActorSpeciesKind::from_index(kind_index)?;
        self.species.iter().find(|species| species.kind == kind)
    }

    /// Look up a known species, panicking only for corrupt state or an
    /// incomplete test fixture.
    pub fn required_species(&self, kind_index: u8) -> &ActorSpecies {
        self.species(kind_index)
            .unwrap_or_else(|| panic!("missing actor species {kind_index}"))
    }

    /// Look up the alignment phrase associated with a temperament key.
    pub fn temperament_description(&self, temperament: ActorTemperament) -> Option<&'static str> {
        self.temperament_descriptions
            .iter()
            .find(|entry| entry.temperament == temperament)
            .map(|entry| entry.text)
    }

    /// Look up a class threshold by its semantic actor variant key.
    pub fn experience_requirement(&self, variant: ActorVariant) -> Option<Experience> {
        self.experience_requirements
            .iter()
            .find(|entry| entry.variant == variant)
            .map(|entry| entry.base)
    }
}

impl MenuCatalog {
    /// Return the presentation definition for a semantic equipment slot.
    pub fn equipment_slot(&self, slot: EquipmentSlot) -> Option<&EquipmentSlotDefinition> {
        self.equipment_slots
            .iter()
            .find(|definition| definition.slot == slot)
    }

    /// Return the presentation definition for a live equipment-array index.
    pub fn equipment_slot_at(&self, index: usize) -> Option<&EquipmentSlotDefinition> {
        self.equipment_slots
            .iter()
            .find(|definition| definition.slot.index() == index)
    }

    /// Return the ordered equipment destinations for a wearable category.
    pub fn equipment_route(&self, category: WearCategory) -> Option<&EquipmentSlotRoute> {
        self.equipment_routes
            .iter()
            .find(|route| route.category == category)
    }
}

impl TypeCatalog {
    /// Look up an action definition by its stable semantic key.
    ///
    /// The lookup deliberately does not depend on the declaration order in
    /// `catalogs.rs`; generator reordering therefore cannot silently retarget a
    /// spell or effect.
    pub fn action(&self, id: ActionDefinitionId) -> Option<&ActionDefinition> {
        self.actions
            .binary_search_by_key(&id, |definition| definition.id)
            .ok()
            .map(|index| &self.actions[index])
    }

    /// Look up a known catalog action, panicking only for corrupt recovered
    /// state or an incomplete test fixture.
    pub fn required_action(&self, id: ActionDefinitionId) -> &ActionDefinition {
        self.action(id)
            .unwrap_or_else(|| panic!("missing action definition {id}"))
    }
}
