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

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Dice {
    pub count: GameInt,
    pub faces: GameInt,
    pub base: GameInt,
}

#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct EffectFlags(pub GameWord);

impl EffectFlags {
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
    pub const IN_PILE: GameWord = 16;

    pub const fn contains(self, flags: GameWord) -> bool {
        self.0 & flags != 0
    }

    pub fn insert(&mut self, flags: GameWord) {
        self.0 |= flags;
    }
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct Item {
    pub next: Option<Id<Item>>,
    pub previous: Option<Id<Item>>,
    pub level: GameInt,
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

/// Semantic identity of item definitions that C compared by table address.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub enum ItemKindRole {
    #[default]
    Ordinary,
    GemChainAnchor,
    GemChainFollower,
}

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemKind {
    pub glyph: u8,
    pub name: String,
    pub variants: Vec<ItemVariant>,
    pub rank_flags: GameWord,
    pub role: ItemKindRole,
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

#[derive(Clone, Debug, Default, Eq, PartialEq)]
pub struct ItemCatalog {
    pub class_tables: Vec<Vec<ItemKind>>,
    pub property_templates: Vec<GenerationTemplate>,
}

impl ItemCatalog {
    pub fn kind(&self, item_class: u8, kind: u8) -> &ItemKind {
        &self.class_tables[usize::from(item_class)][usize::from(kind)]
    }
}
