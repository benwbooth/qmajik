//! Shared semantic data model translated from the recovered C headers.
//!
//! The exact DOS build must preserve segmented pointer layouts. This native
//! model has a different job: relationships are typed arena identifiers and
//! serialized choice tables are structured collections. No gameplay code
//! indexes a record through byte offsets or stores host pointers in integers.

use std::collections::BTreeMap;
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

/// Pack an action-definition key into the recovered live-record kind word.
pub const fn action_record_kind(action: ActionDefinitionId) -> EffectKind {
    (1 << 15) | action
}

/// Decode a live-record kind as an action-definition key.
pub const fn action_definition_from_record_kind(kind: EffectKind) -> Option<ActionDefinitionId> {
    if kind & (1 << 15) != 0 {
        Some(kind & ((1 << 15) - 1))
    } else {
        None
    }
}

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
        match self {
            Self::Kind(kind) => kind,
            Self::Action(action) => action_record_kind(action),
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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
#[derive(Debug, Eq, Hash, PartialEq, serde::Deserialize, serde::Serialize)]
#[serde(bound = "")]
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
#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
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

    /// Iterate over every allocated slot with its stable typed identity.
    ///
    /// Pool-managed records remain present after release, so callers that need
    /// only live objects must still inspect the record's semantic lifecycle
    /// flags.
    pub fn iter(&self) -> impl Iterator<Item = (Id<T>, &T)> {
        self.records
            .iter()
            .enumerate()
            .map(|(index, record)| (Id::from_index(index), record))
    }
}

impl Arena<EffectRecord> {
    /// Find the first effect of `kind` in a linked effect chain.
    pub fn find_by_kind(
        &self,
        mut cursor: Option<Id<EffectRecord>>,
        kind: EffectKind,
    ) -> Option<Id<EffectRecord>> {
        // A valid intrusive chain cannot visit more records than the arena
        // contains. Bounding the walk also turns cyclic/dangling recovered
        // state into a failed lookup instead of a native hang or panic.
        for _ in 0..self.records.len() {
            let record_id = cursor?;
            let record = self.records.get(record_id.index())?;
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
        for _ in 0..self.records.len() {
            let record_id = cursor?;
            let record = self.records.get(record_id.index())?;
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Recovered `count d faces + base` random-value definition.
pub struct Dice {
    /// Number of dice to roll.
    pub count: GameInt,
    /// Number of faces on each die; zero denotes a fixed/base definition.
    pub faces: GameInt,
    /// Fixed amount added to the dice total.
    pub base: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Combinable lifecycle and chain flags stored on an effect.
pub struct EffectFlags(pub GameWord);

impl EffectFlags {
    /// The following record belongs to the same logical effect run.
    pub const CHAINED: GameWord = 1;
    /// Generated map field owns an auxiliary arrival-effect record.
    pub const HAS_AUXILIARY: GameWord = 1 << 1;
    /// A mutating item callback is currently executing this record.
    pub const HANDLER_RUNNING: GameWord = 1 << 3;
    /// Recovered alias: automatic expiry is suppressed for this record.
    pub const SUPPRESSES_EVENT: GameWord = 1 << 3;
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

/// Material identities stored as enchantment-effect magnitudes.
///
/// The enchantment table also contains non-material magic values, so parsing
/// is deliberately fallible. Gameplay that describes materials or applies a
/// material vulnerability should never compare the recovered magnitudes as
/// interchangeable integers.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(i16)]
pub enum ItemMaterial {
    /// Soft tin construction.
    Tin = 0,
    /// Hardened steel construction.
    Steel = 2,
    /// Wooden construction.
    Wood = 36,
    /// Iron construction.
    Iron = 46,
    /// Silver construction.
    Silver = 54,
}

impl ItemMaterial {
    /// Decode a material-valued enchantment magnitude.
    pub const fn from_magnitude(magnitude: GameInt) -> Option<Self> {
        match magnitude {
            0 => Some(Self::Tin),
            2 => Some(Self::Steel),
            36 => Some(Self::Wood),
            46 => Some(Self::Iron),
            54 => Some(Self::Silver),
            _ => None,
        }
    }

    /// Return the exact enchantment magnitude stored in an effect record.
    pub const fn magnitude(self) -> GameInt {
        self as GameInt
    }
}

/// Arcane/divine spell traditions selected for a generated spell library.
///
/// A library may contain either or both traditions, so this is a typed bitset
/// rather than an enum of mutually exclusive choices.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct SpellTraditions(pub GameWord);

impl SpellTraditions {
    /// No spell tradition selected.
    pub const NONE: Self = Self(0);
    /// Divine spells governed by wisdom.
    pub const DIVINE: Self = Self(1 << 0);
    /// Arcane spells governed by intelligence.
    pub const ARCANE: Self = Self(1 << 1);

    /// Return the recovered two-bit selection word.
    pub const fn bits(self) -> GameWord {
        self.0
    }

    /// Test whether at least one requested tradition is selected.
    pub const fn contains(self, traditions: Self) -> bool {
        self.0 & traditions.0 != 0
    }

    /// Return the union of two spell traditions.
    pub const fn union(self, other: Self) -> Self {
        Self(self.0 | other.0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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
    /// Optional role introduced by the restored native campaign.
    ///
    /// Ordinary recovered items use [`QuestItemRole::None`]. Keeping the role
    /// separate from the DOS catalog's variant byte avoids pretending that
    /// the missing commercial touchstone definition survived in shareware.
    pub quest_role: QuestItemRole,
}

impl Item {
    /// Return the item's current map coordinates.
    pub const fn position(&self) -> Position {
        Position::new(self.row, self.column)
    }

    /// Report whether this item is required to complete the native campaign.
    ///
    /// Campaign artifacts ignore ordinary durability loss because the
    /// recovered rules have no way to replace their missing commercial quest
    /// anchor, and a save must not permanently capture its accidental loss.
    pub const fn is_campaign_artifact(&self) -> bool {
        !matches!(self.quest_role, QuestItemRole::None)
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Campaign-only meaning carried by a live item.
///
/// The shareware data contains a victory test for a shield-like anchor whose
/// concrete definition is absent. The native full campaign marks its restored
/// touchstone explicitly instead of overloading an unrelated shield variant.
pub enum QuestItemRole {
    /// Ordinary recovered item with no campaign-specific identity.
    #[default]
    None,
    /// Shield-like touchstone to which the thirteen sapphires are fastened.
    Touchstone,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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
    /// The same template bit suppresses the ordinary random death hoard.
    pub const WITHHOLDS_DEATH_LOOT: u8 = 4;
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Actor template variant; for human heroes this is the character-class ID.
pub struct ActorVariant(pub u8);

/// Special values carried by an actor's adjective-effect magnitude.
///
/// Ordinary values index the current template's `form_names` slice. The were
/// transformation instead selects the catalog-wide prefix and therefore has
/// a distinct semantic identity.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(i16)]
pub enum ActorAdjective {
    /// Use the bestiary-wide `were` form prefix.
    Were = 27,
}

/// Every concrete template in the human-species catalog.
///
/// The playable subset is also represented by [`CharacterClass`]. This wider
/// enum is used by rules that intentionally recognize non-player human roles,
/// such as guards, shopkeepers, and the advanced lock-picking templates.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum HumanVariant {
    /// Ordinary non-player townsperson.
    Townsperson = 0,
    /// Fighter class template.
    Fighter = 1,
    /// Mage class template.
    Mage = 2,
    /// Ranger class template.
    Ranger = 3,
    /// Knight class template.
    Knight = 4,
    /// Assassin class template.
    Assassin = 5,
    /// Monk class template.
    Monk = 6,
    /// Illusionist class template.
    Illusionist = 7,
    /// Necromancer class template.
    Necromancer = 8,
    /// Alchemist class template.
    Alchemist = 9,
    /// Rogue class template.
    Rogue = 10,
    /// Thief class template.
    Thief = 11,
    /// Priest class template.
    Priest = 12,
    /// Ninja class template.
    Ninja = 13,
    /// Druid class template.
    Druid = 14,
    /// Paladin class template.
    Paladin = 15,
    /// City guard summoned by a shopkeeper.
    CityGuard = 16,
    /// Shopkeeper and level-guardian template.
    Shopkeeper = 17,
    /// Advanced fighter template.
    MasterFighter = 18,
    /// Advanced thief template.
    MasterThief = 19,
    /// Bishop class template.
    Bishop = 20,
    /// Samurai class template.
    Samurai = 21,
    /// Priestess non-player template.
    Priestess = 22,
    /// Cardinal non-player template.
    Cardinal = 23,
    /// Old-crone non-player template.
    OldCrone = 24,
    /// Witch non-player template.
    Witch = 25,
}

impl HumanVariant {
    /// Decode one human actor-variant byte.
    pub const fn from_index(index: u8) -> Option<Self> {
        match index {
            0 => Some(Self::Townsperson),
            1 => Some(Self::Fighter),
            2 => Some(Self::Mage),
            3 => Some(Self::Ranger),
            4 => Some(Self::Knight),
            5 => Some(Self::Assassin),
            6 => Some(Self::Monk),
            7 => Some(Self::Illusionist),
            8 => Some(Self::Necromancer),
            9 => Some(Self::Alchemist),
            10 => Some(Self::Rogue),
            11 => Some(Self::Thief),
            12 => Some(Self::Priest),
            13 => Some(Self::Ninja),
            14 => Some(Self::Druid),
            15 => Some(Self::Paladin),
            16 => Some(Self::CityGuard),
            17 => Some(Self::Shopkeeper),
            18 => Some(Self::MasterFighter),
            19 => Some(Self::MasterThief),
            20 => Some(Self::Bishop),
            21 => Some(Self::Samurai),
            22 => Some(Self::Priestess),
            23 => Some(Self::Cardinal),
            24 => Some(Self::OldCrone),
            25 => Some(Self::Witch),
            _ => None,
        }
    }
}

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

impl CharacterClass {
    /// Decode one human actor-variant byte as a playable class.
    pub const fn from_index(index: u8) -> Option<Self> {
        match index {
            1 => Some(Self::Fighter),
            2 => Some(Self::Mage),
            3 => Some(Self::Ranger),
            4 => Some(Self::Knight),
            5 => Some(Self::Assassin),
            6 => Some(Self::Monk),
            7 => Some(Self::Illusionist),
            8 => Some(Self::Necromancer),
            9 => Some(Self::Alchemist),
            10 => Some(Self::Rogue),
            11 => Some(Self::Thief),
            12 => Some(Self::Priest),
            13 => Some(Self::Ninja),
            14 => Some(Self::Druid),
            15 => Some(Self::Paladin),
            18 => Some(Self::MasterFighter),
            19 => Some(Self::MasterThief),
            20 => Some(Self::Bishop),
            21 => Some(Self::Samurai),
            _ => None,
        }
    }
}

/// Identity of one row in the recovered human-advancement table.
///
/// This domain is slightly wider than [`CharacterClass`]: townsperson, city
/// guard, and shopkeeper rows have defined thresholds even though they are not
/// player classes. It is nevertheless a closed 22-row identity set, so an
/// enum describes it more accurately than associated `ActorVariant` constants.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum AdvancementClass {
    /// Townsperson template row.
    #[default]
    Townsperson = 0,
    /// Fighter advancement row.
    Fighter = 1,
    /// Mage advancement row.
    Mage = 2,
    /// Ranger advancement row.
    Ranger = 3,
    /// Knight advancement row.
    Knight = 4,
    /// Assassin advancement row.
    Assassin = 5,
    /// Monk advancement row.
    Monk = 6,
    /// Illusionist advancement row.
    Illusionist = 7,
    /// Necromancer advancement row.
    Necromancer = 8,
    /// Alchemist advancement row.
    Alchemist = 9,
    /// Rogue advancement row.
    Rogue = 10,
    /// Thief advancement row.
    Thief = 11,
    /// Priest advancement row.
    Priest = 12,
    /// Ninja advancement row.
    Ninja = 13,
    /// Druid advancement row.
    Druid = 14,
    /// Paladin advancement row.
    Paladin = 15,
    /// City-guard template row.
    CityGuard = 16,
    /// Shopkeeper template row.
    Shopkeeper = 17,
    /// Master-fighter advancement row.
    MasterFighter = 18,
    /// Master-thief advancement row.
    MasterThief = 19,
    /// Bishop advancement row.
    Bishop = 20,
    /// Samurai advancement row.
    Samurai = 21,
}

impl AdvancementClass {
    /// Interpret an actor variant as a class-advancement row.
    pub const fn from_actor_variant(variant: ActorVariant) -> Option<Self> {
        match variant.0 {
            0 => Some(Self::Townsperson),
            1 => Some(Self::Fighter),
            2 => Some(Self::Mage),
            3 => Some(Self::Ranger),
            4 => Some(Self::Knight),
            5 => Some(Self::Assassin),
            6 => Some(Self::Monk),
            7 => Some(Self::Illusionist),
            8 => Some(Self::Necromancer),
            9 => Some(Self::Alchemist),
            10 => Some(Self::Rogue),
            11 => Some(Self::Thief),
            12 => Some(Self::Priest),
            13 => Some(Self::Ninja),
            14 => Some(Self::Druid),
            15 => Some(Self::Paladin),
            16 => Some(Self::CityGuard),
            17 => Some(Self::Shopkeeper),
            18 => Some(Self::MasterFighter),
            19 => Some(Self::MasterThief),
            20 => Some(Self::Bishop),
            21 => Some(Self::Samurai),
            _ => None,
        }
    }

    /// Recover the actor-variant byte used by mutable actor state.
    pub const fn actor_variant(self) -> ActorVariant {
        ActorVariant(self as u8)
    }
}

impl ActorVariant {
    /// Report whether level-up mana is derived from wisdom rather than
    /// intelligence for this actor form.
    pub const fn is_priestly(self) -> bool {
        self.0 == CharacterClass::Monk as u8
            || self.0 == CharacterClass::Priest as u8
            || self.0 == CharacterClass::Druid as u8
            || self.0 == CharacterClass::Paladin as u8
            || self.0 == CharacterClass::Bishop as u8
            || self.0 == HumanVariant::Priestess as u8
            || self.0 == HumanVariant::Cardinal as u8
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Mutable combat, advancement, and scheduling values for one actor.
pub struct ActorStats {
    /// Effective STR, DEX, CON, INT, WIS, and CHA after active effects.
    pub working_stats: [u8; ActorAttribute::ALL.len()],
    /// Persistent STR, DEX, CON, INT, WIS, and CHA before temporary effects.
    pub base_stats: [u8; ActorAttribute::ALL.len()],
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

/// Semantic index into the six-element attribute arrays in [`ActorStats`].
///
/// The recovered game calls the second attribute both agility and dexterity;
/// `Dexterity` is the canonical name here. Keeping the array for faithful
/// data flow while requiring this enum at access sites prevents unrelated
/// `usize` values from silently selecting an attribute.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum ActorAttribute {
    /// Physical power and carrying capacity.
    #[default]
    Strength = 0,
    /// Agility, coordination, and trap avoidance.
    Dexterity = 1,
    /// Toughness and hit-point growth.
    Constitution = 2,
    /// Reasoning and arcane spell power.
    Intelligence = 3,
    /// Judgment and divine spell power.
    Wisdom = 4,
    /// Social influence and trading aptitude.
    Charisma = 5,
}

impl ActorAttribute {
    /// Every base attribute in its stored array order.
    pub const ALL: [Self; 6] = [
        Self::Strength,
        Self::Dexterity,
        Self::Constitution,
        Self::Intelligence,
        Self::Wisdom,
        Self::Charisma,
    ];

    /// Convert the semantic attribute to its recovered array position.
    pub const fn index(self) -> usize {
        self as usize
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// The sixteen recovered body/hand equipment slots for one actor.
pub struct EquipmentSlots {
    /// Item identity occupying each recovered slot, or `None` when empty.
    pub items: [Option<Id<Item>>; EquipmentSlot::ALL.len()],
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
    /// Every equipment slot in its stored array order.
    pub const ALL: [Self; 16] = [
        Self::RightHand,
        Self::LeftHand,
        Self::ShieldArm,
        Self::Belt,
        Self::Head,
        Self::Neck,
        Self::Hands,
        Self::Feet,
        Self::RightWrist,
        Self::LeftWrist,
        Self::RightRingFinger,
        Self::RightIndexFinger,
        Self::LeftRingFinger,
        Self::LeftIndexFinger,
        Self::Armour,
        Self::Cloak,
    ];

    /// Convert the semantic slot to the live equipment-array index.
    pub const fn index(self) -> usize {
        self as usize
    }
}

impl EquipmentSlots {
    /// Return the item held in the right hand.
    pub fn right_hand(&self) -> Option<Id<Item>> {
        self.items[EquipmentSlot::RightHand.index()]
    }

    /// Return the item held in the left hand.
    pub fn left_hand(&self) -> Option<Id<Item>> {
        self.items[EquipmentSlot::LeftHand.index()]
    }

    /// Replace the right-hand item identity.
    pub fn set_right_hand(&mut self, item: Option<Id<Item>>) {
        self.items[EquipmentSlot::RightHand.index()] = item;
    }

    /// Replace the left-hand item identity.
    pub fn set_left_hand(&mut self, item: Option<Id<Item>>) {
        self.items[EquipmentSlot::LeftHand.index()] = item;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Copy, Debug, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Semantic callback scheduled by an [`EventRecord`].
pub enum EventCallback {
    /// Recurring level-wide maintenance callback.
    LevelPeriodic,
    /// Deeper level/world callback recovered from the second scheduler slot.
    LevelDeep,
    /// Finish a previously scheduled spell cast.
    SpellCompletion,
    /// Invoke one entry from the recovered effect/definition handler table.
    ///
    /// The runtime validates this open serialized selector against its closed
    /// `runtime::dispatch::DefinitionHandler` enum before dispatch.
    EffectHandler(EffectHandler),
}

impl Default for EventCallback {
    fn default() -> Self {
        Self::EffectHandler(0)
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
/// One inactive dungeon floor retained exactly as the player left it.
///
/// Records remain in the owning arenas in [`GameState`]; this snapshot keeps
/// the map and intrusive-list roots that make those records reachable again.
/// The party is detached before parking, so its live state can travel between
/// floors without being duplicated or rolled back.
pub struct DungeonLevelState {
    /// Terrain, explored/display state, and per-cell record roots.
    pub map: MapGrid,
    /// Head of this floor's non-party creature chain.
    pub creature_head: Option<Id<Actor>>,
    /// Scheduled effects and maintenance callbacks belonging to this floor.
    pub event_queue: Vec<Id<EventRecord>>,
    /// Scheduler clock when the floor stopped being active.
    pub parked_at_clock: GameClock,
    /// Rubble glyph selected when this floor was generated.
    pub chosen_rubble_glyph: u8,
    /// Whether this floor uses the reduced/scattered population layout.
    pub floor_scatter_enabled: bool,
}

#[derive(Clone, Debug, Default, serde::Deserialize, serde::Serialize)]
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
    /// Previously visited floors keyed by dungeon depth. The active floor
    /// remains in `map`, `creature_head`, and `event_queue`.
    pub dungeon_levels: BTreeMap<GameInt, DungeonLevelState>,
    /// Progress through the restored native campaign ending.
    pub campaign_status: CampaignStatus,
    /// Enemy population and hero-recovery rules selected for this quest.
    pub difficulty: Difficulty,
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
    #[serde(skip)]
    pub item_catalog: ItemCatalog,
    /// Action, spell, reaction, and condition definitions.
    #[serde(skip)]
    pub type_catalog: TypeCatalog,
    /// Actor templates, class thresholds, grants, and names.
    #[serde(skip)]
    pub bestiary: BestiaryCatalog,
    /// Menu labels, slot captions, and equipment routing.
    #[serde(skip)]
    pub menu_catalog: MenuCatalog,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// High-level state of the restored native campaign.
pub enum CampaignStatus {
    /// The hero is still exploring and assembling the sapphire chain.
    #[default]
    Exploring,
    /// The touchstone carries all thirteen sapphires and the ending is due.
    Victorious,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Native campaign difficulty selected before a new quest begins.
///
/// Difficulty changes only the deliberate balance adjustments introduced by
/// the full campaign. It never disables working stairs, quest placement, or
/// the restored ending.
pub enum Difficulty {
    /// The first restored full-campaign curve: fewer, calmer, slower-scaling
    /// enemies and twice the recovered hero regeneration chance.
    Story,
    /// A midpoint intended for a level-one campaign without removing danger.
    Balanced,
    /// Exact enemy and regeneration formulas recovered from the DOS game, and
    /// the default for new full-campaign quests.
    #[default]
    Original,
}

impl Difficulty {
    /// Presets in the order used by the title-screen selector.
    pub const ALL: [Self; 3] = [Self::Story, Self::Balanced, Self::Original];

    /// Short player-facing preset name.
    pub const fn label(self) -> &'static str {
        match self {
            Self::Story => "Story",
            Self::Balanced => "Balanced",
            Self::Original => "Original",
        }
    }

    /// Advance to the next title-screen preset.
    pub const fn next(self) -> Self {
        match self {
            Self::Story => Self::Balanced,
            Self::Balanced => Self::Original,
            Self::Original => Self::Story,
        }
    }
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
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

/// Stable alignment/AI disposition stored in [`ActorDisposition`].
///
/// The recovered table uses the conventional three-by-three alignment order.
/// Gameplay also assigns pursuit behavior to those same values, documented on
/// each variant below.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
#[repr(u8)]
pub enum ActorTemperament {
    /// Lawful good; avoids engagement unless the hero is sufficiently vulnerable.
    #[default]
    LawfulGood = 0,
    /// Neutral good; does not begin pursuit merely from seeing the hero.
    NeutralGood = 1,
    /// Chaotic good; may reconsider pursuit on each AI decision.
    ChaoticGood = 2,
    /// Lawful neutral; does not begin pursuit merely from seeing the hero.
    LawfulNeutral = 3,
    /// True neutral; always accepts a visible quarry.
    TrueNeutral = 4,
    /// Chaotic neutral; accepts a visible quarry but may reconsider pursuit.
    ChaoticNeutral = 5,
    /// Lawful evil; engages only when the hero is not too threatening.
    LawfulEvil = 6,
    /// Neutral evil; always accepts a visible quarry.
    NeutralEvil = 7,
    /// Chaotic evil; always accepts a visible quarry and rejects parley.
    ChaoticEvil = 8,
}

impl ActorTemperament {
    /// Every temperament in its recovered table order.
    pub const ALL: [Self; 9] = [
        Self::LawfulGood,
        Self::NeutralGood,
        Self::ChaoticGood,
        Self::LawfulNeutral,
        Self::TrueNeutral,
        Self::ChaoticNeutral,
        Self::LawfulEvil,
        Self::NeutralEvil,
        Self::ChaoticEvil,
    ];

    /// Convert the stored zero-based temperament value into a semantic key.
    pub const fn from_ordinal(value: u8) -> Option<Self> {
        match value {
            0 => Some(Self::LawfulGood),
            1 => Some(Self::NeutralGood),
            2 => Some(Self::ChaoticGood),
            3 => Some(Self::LawfulNeutral),
            4 => Some(Self::TrueNeutral),
            5 => Some(Self::ChaoticNeutral),
            6 => Some(Self::LawfulEvil),
            7 => Some(Self::NeutralEvil),
            8 => Some(Self::ChaoticEvil),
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
    /// Closed advancement-table row to which this threshold applies.
    pub class: AdvancementClass,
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

/// Kind keys within [`ItemClass::Armour`] and
/// [`ItemClass::SecondaryArmour`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum ArmourKind {
    /// Finger rings.
    Ring = 0,
    /// Boots and other footwear.
    Boots = 1,
    /// Helmets, crowns, and other headwear.
    Headwear = 2,
    /// Shields carried on the shield arm.
    Shield = 3,
    /// Body armour.
    BodyArmour = 4,
    /// Neck-worn amulets and necklaces.
    Neckwear = 5,
    /// Gloves and other hand coverings.
    Gloves = 6,
    /// Belts.
    Belt = 7,
    /// Cloaks.
    Cloak = 8,
    /// Wrist-worn bracers.
    Bracers = 9,
}

/// Kind keys within [`ItemClass::GeneralItems`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum GeneralItemKind {
    /// Finger ring.
    Ring = 0,
    /// Wrist bracelet.
    Bracelet = 1,
    /// Neck chain or necklace.
    Necklace = 2,
    /// Magical or decorative amulet.
    Amulet = 3,
    /// Pinned brooch.
    Brooch = 4,
    /// Feather item family.
    Feather = 5,
    /// Ear-worn jewelry.
    Earring = 6,
    /// Magical rod.
    Rod = 7,
    /// Magical wand.
    Wand = 8,
    /// Magical staff.
    Staff = 9,
    /// Readable scroll.
    Scroll = 10,
    /// Book and spellbook family.
    Book = 11,
    /// Inscribed rune.
    Rune = 12,
    /// Inscribed tablet.
    Tablet = 13,
    /// Drinkable potion.
    Potion = 14,
    /// Bottle or flask.
    Bottle = 15,
    /// Edible food.
    Food = 16,
    /// Covering or wrapping.
    Cover = 17,
    /// Portable light source.
    Light = 18,
    /// Chest or container.
    Chest = 19,
    /// Fountain-like activator.
    Fountain = 20,
    /// Throne-like activator.
    Throne = 21,
    /// Magical orb.
    Orb = 22,
    /// Key, picklock, shovel, or other tool.
    Tool = 23,
    /// Swallowed pill.
    Pill = 24,
    /// First special-scroll family preserved from the catalog.
    SpecialScrollOne = 25,
    /// Second special-scroll family preserved from the catalog.
    SpecialScrollTwo = 26,
    /// Third special-scroll family preserved from the catalog.
    SpecialScrollThree = 27,
    /// Fourth special-scroll family preserved from the catalog.
    SpecialScrollFour = 28,
    /// Portable fungus.
    Fungus = 29,
    /// Portable plant.
    Plant = 30,
}

/// Kind keys within [`ItemClass::RestrictedMagic`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum RestrictedMagicKind {
    /// Restricted magical ring.
    Ring = 0,
    /// Restricted magical bracelet.
    Bracelet = 1,
    /// Restricted magical necklace.
    Necklace = 2,
    /// Restricted magical amulet.
    Amulet = 3,
    /// Restricted magical brooch.
    Brooch = 4,
    /// Restricted magical feather.
    Feather = 5,
    /// Restricted magical earring.
    Earring = 6,
    /// Restricted magical scroll.
    Scroll = 7,
    /// Restricted magical book.
    Book = 8,
    /// Restricted magical rune.
    Rune = 9,
    /// Restricted magical tablet.
    Tablet = 10,
    /// Restricted magical potion.
    Potion = 11,
    /// Restricted magical bottle.
    Bottle = 12,
    /// Restricted magical cover.
    Cover = 13,
    /// Restricted magical fountain.
    Fountain = 14,
    /// Restricted magical throne.
    Throne = 15,
    /// Restricted magical pill.
    Pill = 16,
}

/// Concrete variants of the general-item spellbook kind used by libraries.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum SpellbookVariant {
    /// Bound spellbook used as the generated library anchor.
    Spellbook = 0,
    /// Tome cover variant.
    Tome = 1,
    /// Hardback cover variant.
    HardbackBook = 2,
    /// Individual chained spell-level page.
    Page = 3,
    /// Paperback cover variant.
    PaperbackBook = 4,
    /// Notebook cover variant.
    Notebook = 5,
}

/// Kind keys shared by the primary and secondary weapon classes.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum WeaponKind {
    /// Sword family.
    Sword = 0,
    /// Knife family.
    Knife = 1,
    /// Axe family.
    Axe = 2,
    /// Poleaxe family.
    Poleaxe = 3,
    /// Polearm family.
    Polearm = 4,
    /// Hammer family.
    Hammer = 5,
    /// Mace family.
    Mace = 6,
    /// Stave family.
    Stave = 7,
    /// Bow, sling, or other missile weapon.
    Missile = 8,
}

/// Kind keys within [`ItemClass::Treasure`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum TreasureKind {
    /// Ordinary valuable stones.
    Stone = 0,
    /// Gems, including the victory sapphire.
    Gem = 1,
    /// Coins, ingots, nuggets, and bars.
    Coins = 2,
}

/// Concrete variants of the treasure gem kind.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum GemVariant {
    /// Garnet gem.
    Garnet = 0,
    /// Crystal gem.
    Crystal = 1,
    /// Polished gem.
    Polished = 2,
    /// Faceted gem.
    Faceted = 3,
    /// Diamond gem.
    Diamond = 4,
    /// Ruby gem.
    Ruby = 5,
    /// Opal gem.
    Opal = 6,
    /// Sapphire used by the completed gem-chain victory condition.
    Sapphire = 7,
    /// Moonstone gem.
    Moonstone = 8,
    /// Bloodstone gem.
    Bloodstone = 9,
    /// Unique God's Jewel variant.
    GodsJewel = 10,
}

/// Concrete variants of the treasure coin kind.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum CoinVariant {
    /// Copper coin.
    Copper = 0,
    /// Silver coin.
    Silver = 1,
    /// Gold coin.
    Gold = 2,
    /// Platinum coin.
    Platinum = 3,
    /// Electrum coin.
    Electrum = 4,
    /// Mithral coin.
    Mithral = 5,
    /// Gold nugget.
    GoldNugget = 6,
    /// Silver ingot.
    SilverIngot = 7,
    /// Silver bar.
    SilverBar = 8,
    /// Gold bar.
    GoldBar = 9,
}

/// Kind keys within [`ItemClass::Traps`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum TrapKind {
    /// The sole trap item family.
    Trap = 0,
}

/// Concrete variants of the trap item kind.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum TrapVariant {
    /// Ordinary randomly manufactured trap.
    RandomTrap = 0,
    /// Trap record manufactured to carry a created field effect.
    CreatedField = 1,
}

/// Kind keys within [`ItemClass::TerrainAndFixtures`].
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum TerrainFixtureKind {
    /// Map fungus.
    Fungus = 0,
    /// Map plant.
    Plant = 1,
    /// Walkable floor definition.
    Floor = 2,
    /// Solid wall definition.
    Wall = 3,
    /// Openable or breakable door definition.
    Door = 4,
    /// Staircase leading down.
    Downstairs = 5,
    /// Staircase leading up.
    Upstairs = 6,
    /// Loose debris.
    Debris = 7,
    /// Alternate wall definition.
    AlternateWall = 8,
    /// Rubble left by a destroyed wall.
    Rubble = 9,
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
    /// All ten wearable equipment-location bits.
    pub const EQUIPMENT_LOCATIONS: Self = Self((1 << 10) - 1);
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
    /// Recovered generation alias: weapons are eligible for random blessing.
    pub const RANDOMLY_BLESSABLE: Self = Self(1 << 10);

    /// Return the exact packed word consumed by recovered gameplay rules.
    pub const fn bits(self) -> GameWord {
        self.0
    }

    /// Test whether any item category in `flags` is present.
    pub const fn contains(self, flags: Self) -> bool {
        self.0 & flags.0 != 0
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
    /// Catalog classification shared by foci, inscriptions, vessels, light
    /// sources, special fixtures, eyewear, and the touch stone.
    ///
    /// No translated gameplay branch reads this bit. Its name therefore
    /// records the proven data role without inventing an unobserved mechanic.
    pub const SPECIAL_CATALOG_MARKER: Self = Self(1 << 13);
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

    /// Test whether any descriptor behavior in `flags` is enabled.
    pub const fn contains(self, flags: Self) -> bool {
        self.0 & flags.0 != 0
    }

    /// Return the low-byte quantity-die count stored beside descriptor flags.
    pub const fn quantity_dice_count(self) -> u8 {
        self.0 as u8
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
    /// Marker present only on the catalog's wake-area action.
    ///
    /// The translated dispatcher already identifies that action by its
    /// handler; no recovered branch independently reads this marker.
    pub const WAKE_AREA_CATALOG_MARKER: Self = Self(1);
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

    /// Test whether any behavior in `flags` is enabled.
    pub const fn contains(self, flags: Self) -> bool {
        self.0 & flags.0 != 0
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

/// Semantic map-glyph bytes shared by terrain rendering and gameplay tests.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u8)]
pub enum TerrainGlyph {
    /// Solid wall glyph.
    Wall = 219,
    /// First interchangeable rubble glyph.
    RubbleOne = 242,
    /// Second interchangeable rubble glyph.
    RubbleTwo = 243,
    /// Third interchangeable rubble glyph.
    RubbleThree = 244,
    /// Fourth interchangeable rubble glyph.
    RubbleFour = 245,
    /// Primary rubble glyph.
    Rubble = 250,
}

impl TerrainGlyph {
    /// Rubble glyphs in the exact random-selection order used by map creation.
    pub const RUBBLE_CHOICES: [Self; 5] = [
        Self::Rubble,
        Self::RubbleOne,
        Self::RubbleTwo,
        Self::RubbleThree,
        Self::RubbleFour,
    ];

    /// Return the CP437 byte written to map/display state.
    pub const fn code(self) -> u8 {
        self as u8
    }

    /// Test whether a CP437 byte is one of the five rubble aliases.
    pub const fn is_rubble_code(code: u8) -> bool {
        code == Self::RubbleOne as u8
            || code == Self::RubbleTwo as u8
            || code == Self::RubbleThree as u8
            || code == Self::RubbleFour as u8
            || code == Self::Rubble as u8
    }
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Recovered terrain code stored in each dungeon cell.
pub struct TerrainKind(pub GameWord);

impl TerrainKind {
    /// Finalized ordinary walkable floor (terrain/fixture catalog kind 2).
    pub const FLOOR: Self = Self(TerrainFixtureKind::Floor as GameWord);
    /// Recovered working-state name for code 2. Map algorithms also use the
    /// finalized floor value to mark carved or occupied room/corridor cells.
    pub const OCCUPIED: Self = Self::FLOOR;
    /// Wall-generation marker used while rooms are carved.
    pub const WALLED: Self = Self(3);
    /// Ordinary walkable floor.
    pub const PLAIN: Self = Self(6);
    /// Solid opaque stone wall.
    pub const WALL: Self = Self(8);
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
/// Cached presentation state for one dungeon cell.
pub struct ScreenCell {
    /// Last selected map glyph or terrain-picture code.
    pub glyph: u8,
    /// Whether the renderer must repaint this cell.
    pub display_dirty: bool,
    /// Scratch mark used by bounded and spreading effect line passes.
    pub effect_marked: bool,
}

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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

#[derive(Clone, Debug, Default, Eq, PartialEq, serde::Deserialize, serde::Serialize)]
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
        let class = AdvancementClass::from_actor_variant(variant)?;
        self.experience_requirements
            .iter()
            .find(|entry| entry.class == class)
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

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn effect_lookup_stops_at_a_cyclic_chain() {
        const FIRST_KIND: EffectKind = 1;
        const FIRST_TAG: EffectTag = 2;
        const SECOND_KIND: EffectKind = 3;
        const SECOND_TAG: EffectTag = 4;
        const MISSING_KIND: EffectKind = 99;
        const MISSING_TAG: EffectTag = 99;

        let mut effects = Arena::default();
        let first = effects.insert(EffectRecord {
            kind: FIRST_KIND,
            tag: FIRST_TAG,
            ..EffectRecord::default()
        });
        let second = effects.insert(EffectRecord {
            kind: SECOND_KIND,
            tag: SECOND_TAG,
            previous: Some(first),
            next: Some(first),
            ..EffectRecord::default()
        });
        effects.get_mut(first).previous = Some(second);
        effects.get_mut(first).next = Some(second);

        assert_eq!(effects.find_by_kind(Some(first), MISSING_KIND), None);
        assert_eq!(effects.find_by_tag(Some(first), MISSING_TAG), None);
        assert_eq!(effects.find_by_kind(Some(first), SECOND_KIND), Some(second));
        assert_eq!(effects.find_by_tag(Some(first), SECOND_TAG), Some(second));
    }
}
