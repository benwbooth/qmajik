//! Direct translation of `recomp/source/worldsys.c`.
//!
//! This module is intentionally incomplete while the native model is being
//! established. Every function present here is translated behavior; the
//! coverage audit reports the remaining `worldsys.c` functions instead of
//! filling them with placeholders.

use crate::model::{
    Arena, EffectRecord, GameInt, GameWord, Id, Item, ItemCatalog, ItemKindRole, ItemVariant,
};
use crate::platform::{MessageSink, RandomSource};

const RANDOM_TEXT_CHARACTER_BASE: u8 = b'@';
const RANDOM_TEXT_CHARACTER_COUNT: GameInt = 58;
const GEM_CHAIN_REQUIRED_VARIANT: u8 = 7;
const GEM_CHAIN_REQUIRED_FOLLOWERS: usize = 13;

pub const GEM_VICTORY_MESSAGES: [&str; 3] = [
    "you have collected all the gems!",
    "you are a winner!!!",
    "please retire this character",
];

/// C: `worldsys.c::clear_bytes`.
///
/// The C function accepted a pointer and byte count. A mutable slice carries
/// the same range explicitly and cannot clear beyond its owner.
// @c-function clear_bytes
pub fn clear_bytes(bytes: &mut [u8]) {
    bytes.fill(0);
}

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

/// C: `worldsys.c::no_op_item_factory_callback`.
///
/// This is a genuine recovered callback whose contract is to accept the
/// factory context and report success without changing it.
// @c-function no_op_item_factory_callback
pub const fn no_op_item_factory_callback(_callback_context: GameInt) -> GameInt {
    0
}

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

/// C: `worldsys.c::count_paired_entries`.
///
/// The C catalog stored every enchantment choice as a word followed by a
/// separator word. `ItemVariant::enchantments` removes that serialized
/// separator, so its length is the recovered choice count.
// @c-function count_paired_entries
pub fn count_paired_entries(descriptor: &ItemVariant, _generation_level: GameInt) -> usize {
    descriptor.enchantments.len()
}

/// C: `worldsys.c::count_table_entries`.
// @c-function count_table_entries
pub fn count_table_entries(catalog: &ItemCatalog, item_class: u8) -> usize {
    catalog.class_tables[usize::from(item_class)].len()
}

/// C: `worldsys.c::count_groups_within_rank`.
///
/// Property groups remain ordered by minimum rank. As in C, the first group
/// that exceeds the requested level ends the scan.
// @c-function count_groups_within_rank
pub fn count_groups_within_rank(
    catalog: &ItemCatalog,
    descriptor: &ItemVariant,
    maximum_level: GameInt,
) -> usize {
    descriptor
        .property_groups
        .iter()
        .take_while(|group| {
            group
                .first()
                .is_some_and(|id| catalog.property_templates[*id].magnitude <= maximum_level)
        })
        .count()
}

/// C: `worldsys.c::position_of_group`.
///
/// C returned an offset into a zero-delimited word array. The native catalog
/// stores property groups directly, so the semantic result is the selected
/// group itself. `wanted_group` retains the original one-based convention.
// @c-function position_of_group
pub fn position_of_group(descriptor: &ItemVariant, wanted_group: usize) -> Option<&[usize]> {
    wanted_group
        .checked_sub(1)
        .and_then(|index| descriptor.property_groups.get(index))
        .map(Vec::as_slice)
}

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
    if catalog.kind(anchor.item_class, anchor.kind).role != ItemKindRole::GemChainAnchor
        || anchor.variant != GEM_CHAIN_REQUIRED_VARIANT
        || !anchor.flags.contains(crate::model::ItemFlags::CHAINED)
    {
        return false;
    }

    let mut cursor = anchor.next;
    let mut followers = 0;
    while let Some(item_id) = cursor {
        let follower = items.get(item_id);
        if catalog.kind(follower.item_class, follower.kind).role != ItemKindRole::GemChainFollower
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
    use crate::model::{GenerationTemplate, ItemFlags, ItemKind};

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
        let catalog = ItemCatalog {
            property_templates: vec![
                GenerationTemplate {
                    magnitude: 2,
                    ..GenerationTemplate::default()
                },
                GenerationTemplate {
                    magnitude: 5,
                    ..GenerationTemplate::default()
                },
                GenerationTemplate {
                    magnitude: 9,
                    ..GenerationTemplate::default()
                },
            ],
            ..ItemCatalog::default()
        };
        let descriptor = ItemVariant {
            property_groups: vec![vec![0], vec![1, 0], vec![2]],
            ..ItemVariant::default()
        };
        assert_eq!(count_groups_within_rank(&catalog, &descriptor, 6), 2);
        assert_eq!(position_of_group(&descriptor, 2), Some(&[1, 0][..]));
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
        let mut catalog = ItemCatalog {
            class_tables: vec![Vec::new()],
            ..Default::default()
        };
        catalog.class_tables[0].push(ItemKind {
            role: ItemKindRole::GemChainAnchor,
            ..ItemKind::default()
        });
        catalog.class_tables[0].push(ItemKind {
            role: ItemKindRole::GemChainFollower,
            ..ItemKind::default()
        });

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
            class_tables: vec![vec![
                ItemKind {
                    role: ItemKindRole::GemChainAnchor,
                    ..Default::default()
                },
                ItemKind::default(),
            ]],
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
}
