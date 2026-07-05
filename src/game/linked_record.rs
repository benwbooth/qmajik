/// Generic doubly-linked record overlay used by many record families (items,
/// effects, actors, map features) that share the same `next`/`previous` list
/// links and byte layout. Fields are intentionally offset-named because each
/// family reuses the same offsets for different things — do NOT rename to a
/// single family's meaning. Known per-family meanings of the shared offsets:
/// - `word_08` (`+0x08`): effect `effect_kind` / item `item_kind` (the primary
///   search key for `find_first_by_primary_word`).
/// - `word_0e` (`+0x0e`): effect `effect_code` (secondary search key), or the low
///   word of the `pointer_0e` far pointer in the entity-reference family.
/// - `word_10` (`+0x10`): record flags word.
/// - `pointer_16`/`pointer_12`/`pointer_0e`: far-pointer lookup keys used by the
///   entity-reference remove/gather family (`3441c`/`34484`/`344ec`).
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LinkedRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub word_08: u16,
    pub word_0e: u16,
    /// Record flags word `+0x10`.
    pub word_10: u16,
    /// Record pointer field `+0x16/+0x18` (a far pointer used as a lookup key by
    /// `3441c`), modeled as the referenced record index.
    pub pointer_16: Option<usize>,
    /// Record pointer field `+0x12/+0x14` (lookup key for `34484`).
    pub pointer_12: Option<usize>,
    /// Record pointer field `+0x0e/+0x10` (lookup key for `344ec`; for records in
    /// this reference family these bytes are a pointer, not the `word_0e`/`word_10`
    /// values used by other record families sharing the struct).
    pub pointer_0e: Option<usize>,
}

/// Record flag `+0x10 & 0x01`: the record folds into its predecessor's span
/// during the linked-record group walk (`127b:3524`, `1de8:0007`).
pub const SPAN_CONTINUATION_FLAG: u16 = 0x0001;

/// Entity record in the global entity list (`4057:013f`) as used by the
/// entity-reference gather `35af6`: a `+0x00/+0x02` next link, a target reference
/// pointer at `+0x0c/+0x0e`, and the two words `+0x10/+0x12` the gather clears.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct EntityReferenceRecord {
    pub next: Option<usize>,
    /// Target reference pointer `+0x0c/+0x0e`.
    pub reference: Option<usize>,
    pub word_10: u16,
    pub word_12: u16,
}

/// Maximum entries the entity-reference gather `35af6` collects (`cmp si,0x18`).
pub const ENTITY_GATHER_LIMIT: usize = 0x18;

/// Translation of the entity-reference gather `35af6`. It collects `target` (at
/// index 0) plus every entity in the list that references `target` through its
/// `+0x0c/+0x0e` pointer, up to `0x18` total, clearing each collected entity's
/// `+0x10/+0x12` words. The DOS routine stores the results in a global work array
/// and returns the count; this returns the collected record ids in order. Used to
/// gather all entities targeting an actor before reference cleanup (e.g. death).
pub fn gather_entities_referencing(
    records: &mut [EntityReferenceRecord],
    list_head: Option<usize>,
    target: usize,
) -> Vec<usize> {
    let mut gathered = vec![target];
    if let Some(record) = records.get_mut(target) {
        record.word_10 = 0;
        record.word_12 = 0;
    }

    let mut cursor = list_head;
    while let Some(index) = cursor {
        if gathered.len() >= ENTITY_GATHER_LIMIT {
            break;
        }
        let Some(record) = records.get(index) else {
            break;
        };
        let next = record.next;
        if record.reference == Some(target) {
            gathered.push(index);
            let record = &mut records[index];
            record.word_10 = 0;
            record.word_12 = 0;
        }
        cursor = next;
    }

    gathered
}

/// Translation of `1de8:0007` (`1de87` flat): counts span groups in a
/// `+0x00/+0x02`-linked record chain. Each iteration counts one group, then
/// folds in the continuation run (`+0x10 & 0x01`) and consumes one further
/// record past the run — the same walk shared with the carried-inventory menu
/// builder `127b:3524`. A pointer past the slice ends the walk, as a null far
/// pointer does in the DOS loop.
pub fn count_span_groups(records: &[LinkedRecord], head: Option<usize>) -> u16 {
    let mut count = 0u16;
    let mut cursor = head;

    while let Some(index) = cursor {
        if records.get(index).is_none() {
            // A pointer past the slice ends the walk (as a null far pointer does).
            break;
        }
        count = count.wrapping_add(1);

        // Follow the continuation run from the group head.
        let mut span_tail = index;
        while let Some(record) = records.get(span_tail) {
            match record.next {
                Some(next) if record.word_10 & SPAN_CONTINUATION_FLAG != 0 => span_tail = next,
                _ => break,
            }
        }

        cursor = records.get(span_tail).and_then(|record| record.next);
    }

    count
}

pub fn find_first_by_primary_word(
    records: &[LinkedRecord],
    head: Option<usize>,
    value: u16,
) -> Option<usize> {
    find_first_by(records, head, |record| record.word_08 == value)
}

pub fn find_first_by_effect_word(
    records: &[LinkedRecord],
    head: Option<usize>,
    value: u16,
) -> Option<usize> {
    find_first_by(records, head, |record| record.word_0e == value)
}

/// Translation of the global-list prepend helper `06923`. It links `record` at
/// the head of a `+0x00/+0x02` (next) / `+0x04/+0x06` (previous) doubly-linked
/// list: `record.next = *list_head`, `record.previous = None`, `*list_head =
/// record`, and — when the list was non-empty — the old head's `previous` is
/// pointed back at `record`. The DOS routine prepends to the global head at
/// `4057:0131`; here the head is a parameter so the caller supplies whichever
/// list. A record index past the slice is a no-op, as a null record pointer is
/// in the DOS routine.
pub fn prepend_record(records: &mut [LinkedRecord], list_head: &mut Option<usize>, record: usize) {
    let old_head = *list_head;

    let Some(new_head) = records.get_mut(record) else {
        return;
    };
    new_head.next = old_head;
    new_head.previous = None;

    *list_head = Some(record);

    if let Some(old) = old_head {
        if let Some(old_head_record) = records.get_mut(old) {
            old_head_record.previous = Some(record);
        }
    }
}

/// Translation of the insert-after splice helper `21cfb`. It inserts `record`
/// immediately after `anchor` in a `+0x00/+0x02` next / `+0x04/+0x06` previous
/// doubly-linked list: `record.previous = anchor`, `record.next = anchor.next`,
/// the old follower's previous (if any) is pointed back at `record`, and
/// `anchor.next = record`. Out-of-range indices make the call a no-op; the DOS
/// routine assumes valid, non-null pointers.
pub fn insert_record_after(records: &mut [LinkedRecord], anchor: usize, record: usize) {
    if anchor >= records.len() || record >= records.len() {
        return;
    }

    let anchor_next = records[anchor].next;

    let inserted = &mut records[record];
    inserted.previous = Some(anchor);
    inserted.next = anchor_next;

    if let Some(follower) = anchor_next {
        if let Some(follower_record) = records.get_mut(follower) {
            follower_record.previous = Some(record);
        }
    }

    records[anchor].next = Some(record);
}

/// Translation of the splice helper `360d6`. Like [`insert_record_after`] it
/// links `record` between `anchor` and `anchor.next` and relinks the old
/// follower's previous, but it clears `record.previous` to `None` instead of
/// pointing it back at `anchor`. This suits a head-holder `anchor` whose `next`
/// stores a list head: the inserted record becomes the new head with a null
/// previous. Out-of-range indices are a no-op.
pub fn insert_record_after_clearing_previous(
    records: &mut [LinkedRecord],
    anchor: usize,
    record: usize,
) {
    if anchor >= records.len() || record >= records.len() {
        return;
    }

    let anchor_next = records[anchor].next;

    let inserted = &mut records[record];
    inserted.next = anchor_next;
    inserted.previous = None;

    if let Some(follower) = anchor_next {
        if let Some(follower_record) = records.get_mut(follower) {
            follower_record.previous = Some(record);
        }
    }

    records[anchor].next = Some(record);
}

/// Translation of the head-holder remove helper `36134`. It unlinks `record`
/// from a `+0x00/+0x02` next / `+0x04/+0x06` previous doubly-linked list: if the
/// head-holder `anchor`'s next pointed at `record` it advances that next past it,
/// then relinks the forward neighbor's previous and the backward neighbor's next
/// around `record`, and finally clears `record`'s own next and previous links.
/// Out-of-range `anchor`/`record` indices are a no-op.
pub fn remove_record_with_head_holder(records: &mut [LinkedRecord], anchor: usize, record: usize) {
    if anchor >= records.len() || record >= records.len() {
        return;
    }

    let removed_next = records[record].next;
    let removed_previous = records[record].previous;

    if records[anchor].next == Some(record) {
        records[anchor].next = removed_next;
    }
    if let Some(next) = removed_next {
        if let Some(next_record) = records.get_mut(next) {
            next_record.previous = removed_previous;
        }
    }
    if let Some(previous) = removed_previous {
        if let Some(previous_record) = records.get_mut(previous) {
            previous_record.next = removed_next;
        }
    }

    let removed = &mut records[record];
    removed.next = None;
    removed.previous = None;
}

/// Shared body of the reference-cleanup remove family (`3441c`/`34484`/`344ec`):
/// walk the list held by `anchor` (from `anchor.next`) for the first record whose
/// `key_of` pointer equals `key`, remove it via the head-holder remove
/// (`337f:0d64` == `34554` == [`remove_record_with_head_holder`]), and return its
/// index; `None` when nothing matches or `anchor` is out of range.
fn find_and_remove_record_by(
    records: &mut [LinkedRecord],
    anchor: usize,
    key: Option<usize>,
    key_of: impl Fn(&LinkedRecord) -> Option<usize>,
) -> Option<usize> {
    let mut cursor = records.get(anchor)?.next;

    while let Some(index) = cursor {
        let record = records.get(index)?;
        if key_of(record) == key {
            remove_record_with_head_holder(records, anchor, index);
            return Some(index);
        }
        cursor = record.next;
    }

    None
}

/// Translation of the find-and-remove-by-key helper `3441c` — matches the
/// `+0x16/+0x18` pointer key.
pub fn find_and_remove_record_by_pointer_16(
    records: &mut [LinkedRecord],
    anchor: usize,
    key: Option<usize>,
) -> Option<usize> {
    find_and_remove_record_by(records, anchor, key, |record| record.pointer_16)
}

/// Translation of the reference-cleanup remove sibling `34484` — the same walk
/// and `34554` removal as `3441c`, matching the `+0x12/+0x14` pointer key.
pub fn find_and_remove_record_by_pointer_12(
    records: &mut [LinkedRecord],
    anchor: usize,
    key: Option<usize>,
) -> Option<usize> {
    find_and_remove_record_by(records, anchor, key, |record| record.pointer_12)
}

/// Translation of the reference-cleanup remove sibling `344ec` — the same walk
/// and `34554` removal as `3441c`, matching the `+0x0e/+0x10` pointer key.
pub fn find_and_remove_record_by_pointer_0e(
    records: &mut [LinkedRecord],
    anchor: usize,
    key: Option<usize>,
) -> Option<usize> {
    find_and_remove_record_by(records, anchor, key, |record| record.pointer_0e)
}

fn find_first_by(
    records: &[LinkedRecord],
    mut cursor: Option<usize>,
    predicate: impl Fn(&LinkedRecord) -> bool,
) -> Option<usize> {
    while let Some(index) = cursor {
        let record = records.get(index)?;
        if predicate(record) {
            return Some(index);
        }

        cursor = record.next;
    }

    None
}

#[cfg(test)]
mod tests {
    use super::*;

    fn records() -> [LinkedRecord; 4] {
        [
            LinkedRecord {
                next: Some(2),
                previous: None,
                word_08: 7,
                word_0e: 40,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
            },
            LinkedRecord {
                next: None,
                previous: Some(2),
                word_08: 7,
                word_0e: 20,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
            },
            LinkedRecord {
                next: Some(1),
                previous: Some(0),
                word_08: 9,
                word_0e: 30,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
            },
            LinkedRecord {
                next: None,
                previous: None,
                word_08: 7,
                word_0e: 30,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
            },
        ]
    }

    #[test]
    fn find_first_by_primary_word_matches_original() {
        let records = records();

        assert_eq!(find_first_by_primary_word(&records, Some(0), 7), Some(0));
        assert_eq!(find_first_by_primary_word(&records, Some(0), 9), Some(2));
        assert_eq!(find_first_by_primary_word(&records, Some(2), 7), Some(1));
        assert_eq!(find_first_by_primary_word(&records, Some(0), 99), None);
        assert_eq!(find_first_by_primary_word(&records, None, 7), None);
    }

    #[test]
    fn find_first_by_effect_word_matches_original() {
        let records = records();

        assert_eq!(find_first_by_effect_word(&records, Some(0), 40), Some(0));
        assert_eq!(find_first_by_effect_word(&records, Some(0), 30), Some(2));
        assert_eq!(find_first_by_effect_word(&records, Some(2), 20), Some(1));
        assert_eq!(find_first_by_effect_word(&records, Some(0), 99), None);
        assert_eq!(find_first_by_effect_word(&records, None, 30), None);
    }

    #[test]
    fn invalid_next_pointer_stops_search() {
        let records = [LinkedRecord {
            next: Some(99),
            previous: None,
            word_08: 1,
            word_0e: 2,
            word_10: 0,
            pointer_16: None,
            pointer_12: None,
            pointer_0e: None,
        }];

        assert_eq!(find_first_by_primary_word(&records, Some(0), 3), None);
    }

    fn span_record(next: Option<usize>, word_10: u16) -> LinkedRecord {
        LinkedRecord {
            next,
            previous: None,
            word_08: 0,
            word_0e: 0,
            word_10,
            pointer_16: None,
            pointer_12: None,
            pointer_0e: None,
        }
    }

    #[test]
    fn count_span_groups_folds_continuation_runs() {
        // A(0) -> B(cont) -> C(cont) -> D(0): B's continuation run swallows C and
        // the walk consumes D, so both groups {A} and {B..} count once each.
        let records = [
            span_record(Some(1), 0),
            span_record(Some(2), SPAN_CONTINUATION_FLAG),
            span_record(Some(3), SPAN_CONTINUATION_FLAG),
            span_record(None, 0),
        ];

        assert_eq!(count_span_groups(&records, Some(0)), 2);
    }

    #[test]
    fn count_span_groups_counts_each_plain_record() {
        let records = [span_record(Some(1), 0), span_record(None, 0)];

        assert_eq!(count_span_groups(&records, Some(0)), 2);
        assert_eq!(count_span_groups(&records, None), 0);
    }

    #[test]
    fn count_span_groups_stops_on_invalid_pointer() {
        let records = [span_record(Some(99), 0)];

        assert_eq!(count_span_groups(&records, Some(0)), 1);
    }

    #[test]
    fn prepend_record_into_empty_list() {
        let mut records = [span_record(Some(9), 0)];
        let mut head = None;

        prepend_record(&mut records, &mut head, 0);

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn prepend_record_links_old_head_backward() {
        let mut records = [span_record(None, 0), span_record(Some(7), 0)];
        let mut head = Some(0);

        prepend_record(&mut records, &mut head, 1);

        assert_eq!(head, Some(1));
        assert_eq!(records[1].next, Some(0));
        assert_eq!(records[1].previous, None);
        assert_eq!(records[0].previous, Some(1));
    }

    #[test]
    fn prepend_record_ignores_invalid_index() {
        let mut records = [span_record(None, 0)];
        let mut head = Some(0);

        prepend_record(&mut records, &mut head, 99);

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
    }

    #[test]
    fn insert_record_after_tail() {
        let mut records = [span_record(None, 0), span_record(None, 0)];

        insert_record_after(&mut records, 0, 1);

        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[1].previous, Some(0));
        assert_eq!(records[1].next, None);
    }

    #[test]
    fn insert_record_after_middle_relinks_follower() {
        // 0 -> 2 initially; insert 1 after 0 to get 0 -> 1 -> 2.
        let mut records = [span_record(Some(2), 0), span_record(None, 0), {
            let mut r = span_record(None, 0);
            r.previous = Some(0);
            r
        }];

        insert_record_after(&mut records, 0, 1);

        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[1].previous, Some(0));
        assert_eq!(records[1].next, Some(2));
        assert_eq!(records[2].previous, Some(1));
    }

    #[test]
    fn insert_record_after_ignores_invalid_index() {
        let mut records = [span_record(None, 0)];

        insert_record_after(&mut records, 0, 99);

        assert_eq!(records[0].next, None);
    }

    #[test]
    fn insert_record_after_clearing_previous_makes_new_head() {
        // anchor 0 is a head-holder whose next stores the list head (2).
        let mut records = [span_record(Some(2), 0), span_record(None, 0), {
            let mut r = span_record(None, 0);
            r.previous = Some(0);
            r
        }];

        insert_record_after_clearing_previous(&mut records, 0, 1);

        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[1].next, Some(2));
        assert_eq!(records[1].previous, None); // cleared, not pointed at anchor
        assert_eq!(records[2].previous, Some(1));
    }

    #[test]
    fn insert_record_after_clearing_previous_ignores_invalid_index() {
        let mut records = [span_record(None, 0)];

        insert_record_after_clearing_previous(&mut records, 0, 99);

        assert_eq!(records[0].next, None);
    }

    #[test]
    fn remove_record_with_head_holder_removes_list_head() {
        // holder 0 -> head 1 -> follower 2; remove head 1.
        let mut records = [
            span_record(Some(1), 0),
            {
                let mut r = span_record(Some(2), 0);
                r.previous = None; // list head
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(1);
                r
            },
        ];

        remove_record_with_head_holder(&mut records, 0, 1);

        assert_eq!(records[0].next, Some(2)); // holder advanced past head
        assert_eq!(records[2].previous, None);
        assert_eq!(records[1].next, None); // removed links cleared
        assert_eq!(records[1].previous, None);
    }

    #[test]
    fn remove_record_with_head_holder_removes_middle_node() {
        // holder 0 -> head 1 -> middle 2 -> tail 3; remove middle 2.
        let mut records = [
            span_record(Some(1), 0),
            {
                let mut r = span_record(Some(2), 0);
                r.previous = None;
                r
            },
            {
                let mut r = span_record(Some(3), 0);
                r.previous = Some(1);
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(2);
                r
            },
        ];

        remove_record_with_head_holder(&mut records, 0, 2);

        assert_eq!(records[0].next, Some(1)); // holder unchanged (head wasn't removed)
        assert_eq!(records[1].next, Some(3));
        assert_eq!(records[3].previous, Some(1));
        assert_eq!(records[2].next, None);
        assert_eq!(records[2].previous, None);
    }

    #[test]
    fn remove_record_with_head_holder_ignores_invalid_index() {
        let mut records = [span_record(Some(0), 0)];

        remove_record_with_head_holder(&mut records, 0, 99);

        assert_eq!(records[0].next, Some(0));
    }

    fn keyed_record(
        next: Option<usize>,
        previous: Option<usize>,
        key: Option<usize>,
    ) -> LinkedRecord {
        LinkedRecord {
            next,
            previous,
            word_08: 0,
            word_0e: 0,
            word_10: 0,
            pointer_16: key,
            pointer_12: None,
            pointer_0e: None,
        }
    }

    #[test]
    fn find_and_remove_record_by_pointer_16_removes_matching_middle_node() {
        // holder 0 -> node 1(key 10) -> node 2(key 20) -> node 3(key 30).
        let mut records = [
            keyed_record(Some(1), None, None),
            keyed_record(Some(2), None, Some(10)),
            keyed_record(Some(3), Some(1), Some(20)),
            keyed_record(None, Some(2), Some(30)),
        ];

        let removed = find_and_remove_record_by_pointer_16(&mut records, 0, Some(20));

        assert_eq!(removed, Some(2));
        assert_eq!(records[0].next, Some(1)); // holder head unchanged
        assert_eq!(records[1].next, Some(3)); // 1 now links past removed 2
        assert_eq!(records[3].previous, Some(1));
        assert_eq!(records[2].next, None); // removed record cleared
        assert_eq!(records[2].previous, None);
    }

    #[test]
    fn find_and_remove_record_by_pointer_12_and_0e_match_their_keys() {
        let mut base = LinkedRecord::default();
        base.next = Some(1);
        let mut node1 = LinkedRecord {
            next: Some(2),
            pointer_12: Some(77),
            pointer_0e: Some(88),
            ..LinkedRecord::default()
        };
        node1.previous = Some(0);
        let mut node2 = LinkedRecord::default();
        node2.previous = Some(1);

        let mut records = [base, node1, node2];

        // pointer_12 finder matches node 1 on its +0x12/+0x14 key.
        assert_eq!(
            find_and_remove_record_by_pointer_12(&mut records, 0, Some(77)),
            Some(1)
        );
        assert_eq!(records[0].next, Some(2)); // node 1 unlinked

        // Rebuild and match on the +0x0e/+0x10 key instead.
        let mut records = [
            {
                let mut r = LinkedRecord::default();
                r.next = Some(1);
                r
            },
            LinkedRecord {
                next: None,
                pointer_0e: Some(88),
                ..LinkedRecord::default()
            },
        ];
        records[1].previous = Some(0);
        assert_eq!(
            find_and_remove_record_by_pointer_0e(&mut records, 0, Some(88)),
            Some(1)
        );
        // No record matches an absent key.
        assert_eq!(
            find_and_remove_record_by_pointer_12(&mut records, 0, Some(999)),
            None
        );
    }

    fn entity(next: Option<usize>, reference: Option<usize>) -> EntityReferenceRecord {
        EntityReferenceRecord {
            next,
            reference,
            word_10: 0x1111,
            word_12: 0x2222,
        }
    }

    #[test]
    fn gather_entities_referencing_collects_target_and_referrers() {
        // list: 1 -> 2 -> 3; entities 1 and 3 reference target 0, entity 2 does not.
        let mut records = vec![
            entity(None, None), // 0 = target
            entity(Some(2), Some(0)),
            entity(Some(3), Some(9)),
            entity(None, Some(0)),
        ];

        let gathered = gather_entities_referencing(&mut records, Some(1), 0);

        assert_eq!(gathered, vec![0, 1, 3]);
        // Collected entities had +0x10/+0x12 cleared; the non-referrer kept them.
        assert_eq!((records[0].word_10, records[0].word_12), (0, 0));
        assert_eq!((records[1].word_10, records[1].word_12), (0, 0));
        assert_eq!((records[3].word_10, records[3].word_12), (0, 0));
        assert_eq!((records[2].word_10, records[2].word_12), (0x1111, 0x2222));
    }

    #[test]
    fn gather_entities_referencing_respects_limit() {
        // target plus 30 referrers, capped at 0x18 (24) total.
        let mut records = vec![entity(Some(1), None)];
        for i in 1..=30 {
            let next = if i < 30 { Some(i + 1) } else { None };
            records.push(entity(next, Some(0)));
        }
        let gathered = gather_entities_referencing(&mut records, Some(1), 0);
        assert_eq!(gathered.len(), ENTITY_GATHER_LIMIT);
    }

    #[test]
    fn find_and_remove_record_by_pointer_16_returns_none_when_absent() {
        let mut records = [
            keyed_record(Some(1), None, None),
            keyed_record(None, None, Some(10)),
        ];

        assert_eq!(
            find_and_remove_record_by_pointer_16(&mut records, 0, Some(999)),
            None
        );
        // List untouched.
        assert_eq!(records[0].next, Some(1));
        assert_eq!(records[1].next, None);
    }
}
