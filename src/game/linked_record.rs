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
    /// Word `+0x0a` (callback selector / secondary param on effect-like records).
    pub word_0a: u16,
    /// Word `+0x0c` (effect flags / tertiary param).
    pub word_0c: u16,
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
    /// Timer / magnitude word `+0x1a`.
    pub word_1a: u16,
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

/// Translation of the byte zero-fill `0xd5d1`: write `0` into the first
/// `count` bytes of `buf` (clamped to `buf.len()`). The DOS routine walks a
/// far pointer by incrementing only the offset; typed callers pass a slice.
pub fn zero_fill_bytes(buf: &mut [u8], count: usize) {
    let n = count.min(buf.len());
    for b in &mut buf[..n] {
        *b = 0;
    }
}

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

/// Translation of the linked-list search `06818`. Walks `+0x00/+0x02` next
/// links from `head` and returns the first record whose primary word `+0x08`
/// equals `value` (effect/item kind). `None` when the list ends without a hit.
pub fn find_first_by_primary_word(
    records: &[LinkedRecord],
    head: Option<usize>,
    value: u16,
) -> Option<usize> {
    find_first_by(records, head, |record| record.word_08 == value)
}

/// Translation of the linked-list search `06863`. Same walk as
/// [`find_first_by_primary_word`], matching the secondary word `+0x0e`
/// (effect code / alternate key) instead of `+0x08`.
pub fn find_first_by_effect_word(
    records: &[LinkedRecord],
    head: Option<usize>,
    value: u16,
) -> Option<usize> {
    find_first_by(records, head, |record| record.word_0e == value)
}

/// Presence bits built by `06b61` from a record's far-pointer / timer fields:
/// `+0x16/+0x18` → `0x0001`, `+0x12/+0x14` → `0x0010`, `+0x0e/+0x10` → `0x0100`,
/// word `+0x1a` → `0x0200`.
pub const LINKED_RECORD_POINTER_16_PRESENT: u16 = 0x0001;
pub const LINKED_RECORD_POINTER_12_PRESENT: u16 = 0x0010;
pub const LINKED_RECORD_POINTER_0E_PRESENT: u16 = 0x0100;
pub const LINKED_RECORD_WORD_1A_PRESENT: u16 = 0x0200;

/// Translation of the pointer-presence mask `06b61`. Each `*_or` argument is the
/// DOS OR of the two words at that far-pointer slot (`+0x16|+0x18`, etc.);
/// `word_1a` is the timer word at `+0x1a`.
pub fn linked_record_pointer_presence_mask(
    pointer_16_or: u16,
    pointer_12_or: u16,
    pointer_0e_or: u16,
    word_1a: u16,
) -> u16 {
    let mut mask = 0u16;
    if pointer_16_or != 0 {
        mask |= LINKED_RECORD_POINTER_16_PRESENT;
    }
    if pointer_12_or != 0 {
        mask |= LINKED_RECORD_POINTER_12_PRESENT;
    }
    if pointer_0e_or != 0 {
        mask |= LINKED_RECORD_POINTER_0E_PRESENT;
    }
    if word_1a != 0 {
        mask |= LINKED_RECORD_WORD_1A_PRESENT;
    }
    mask
}

/// Known presence-mask keys dispatched by the entity-list driver `0706e`
/// (CS table at `041d:2f0c`). Unlisted masks fall through without a far call.
pub const ENTITY_LIST_DISPATCH_PRESENCE_MASKS: &[u16] = &[
    0x0000, 0x0001, 0x0010, 0x0011, 0x0100, 0x0101, 0x0110, 0x0111, 0x0201, 0x0301,
];

/// One matching entity visited by [`plan_entity_list_type_dispatch`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EntityListTypeDispatchVisit {
    pub record_index: usize,
    pub presence_mask: u16,
    pub charge_word_0c_is_zero: bool,
    pub dispatches_known_mask: bool,
}

/// Translation of the global entity-list processing driver `0706e`.
///
/// Walks `list_head` via `+0x00/+0x02`, keeps entries whose `word_08` equals
/// `sought_type`, builds the [`linked_record_pointer_presence_mask`] for each
/// match, and records whether that mask hits the recovered 10-entry dispatch
/// table. Far callbacks selected by the table remain caller boundaries.
pub fn plan_entity_list_type_dispatch(
    records: &[LinkedRecord],
    list_head: Option<usize>,
    sought_type: u16,
) -> Vec<EntityListTypeDispatchVisit> {
    let mut visits = Vec::new();
    let mut cursor = list_head;
    while let Some(index) = cursor {
        let Some(record) = records.get(index) else {
            break;
        };
        cursor = record.next;
        if record.word_08 != sought_type {
            continue;
        }
        let presence_mask = linked_record_pointer_presence_mask(
            u16::from(record.pointer_16.is_some()),
            u16::from(record.pointer_12.is_some()),
            u16::from(record.pointer_0e.is_some()),
            record.word_1a,
        );
        visits.push(EntityListTypeDispatchVisit {
            record_index: index,
            presence_mask,
            charge_word_0c_is_zero: record.word_0c == 0,
            dispatches_known_mask: ENTITY_LIST_DISPATCH_PRESENCE_MASKS.contains(&presence_mask),
        });
    }
    visits
}

/// Clear the reference/timer words `+0x0e..+0x18` on `record`, then prepend it
/// onto `list_head` and bump `list_count` — translation of free-list insert
/// `06ae0` (DOS head `4057:0123`, count `4057:00fe`).
pub fn clear_reference_fields_and_prepend(
    records: &mut [LinkedRecord],
    list_head: &mut Option<usize>,
    list_count: &mut u16,
    record: usize,
) {
    {
        let Some(node) = records.get_mut(record) else {
            return;
        };
        node.word_0e = 0;
        node.word_10 = 0;
        node.pointer_0e = None;
        node.pointer_12 = None;
        node.pointer_16 = None;
    }
    prepend_record(records, list_head, record);
    *list_count = list_count.wrapping_add(1);
}

/// Translation of `06a3c`: unlink `record` from the list headed by head-holder
/// `from_anchor`, then [`clear_reference_fields_and_prepend`] onto `free_head`
/// (DOS free list at `4057:0123`). A missing record is a no-op.
pub fn move_record_to_free_list(
    records: &mut [LinkedRecord],
    from_anchor: usize,
    free_head: &mut Option<usize>,
    free_count: &mut u16,
    record: usize,
) {
    if record >= records.len() {
        return;
    }
    remove_record_with_head_holder(records, from_anchor, record);
    clear_reference_fields_and_prepend(records, free_head, free_count, record);
}

/// Outcome of the free-list take / fresh-allocate helper `06979`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TakeOrAllocateRecord {
    /// Popped the free-list head (`4057:0123`) and decremented the count.
    FromFreeList { record: usize },
    /// Free list was empty; caller must supply a freshly allocated cleared record.
    NeedsFreshAllocation,
}

/// Translation of the free-list take half of `06979`: when `free_head` is
/// non-empty, pop it, clear link words, decrement `free_count`, and return the
/// record. When empty, returns [`TakeOrAllocateRecord::NeedsFreshAllocation`]
/// so the caller can allocate (DOS `1bbc:1433` size `0x1c`) and zero the same
/// fields.
pub fn take_record_from_free_list(
    records: &mut [LinkedRecord],
    free_head: &mut Option<usize>,
    free_count: &mut u16,
) -> TakeOrAllocateRecord {
    let Some(record) = *free_head else {
        return TakeOrAllocateRecord::NeedsFreshAllocation;
    };
    let Some(node) = records.get(record) else {
        return TakeOrAllocateRecord::NeedsFreshAllocation;
    };
    *free_head = node.next;
    if let Some(next) = *free_head {
        if let Some(next_node) = records.get_mut(next) {
            next_node.previous = None;
        }
    }
    if let Some(node) = records.get_mut(record) {
        *node = LinkedRecord::default();
    }
    *free_count = free_count.wrapping_sub(1);
    TakeOrAllocateRecord::FromFreeList { record }
}

/// Zero the link / key fields of a freshly allocated record — the clear half of
/// `06979` after `1bbc:1433` returns a new node.
pub fn clear_fresh_linked_record(record: &mut LinkedRecord) {
    *record = LinkedRecord::default();
}

/// Continuation bit on child-effect / status `+0x0c` used by detach `06eb5`.
pub const CHILD_SPAN_CONTINUATION_FLAG: u16 = 0x0001;
/// Freed-record sentinel in `+0x0c` / parent `+0x10` for detach gates.
pub const LINKED_RECORD_FREED_SENTINEL: u16 = 0x0080;

/// Outcome of the detach-span gate shared by `06eb5` / `06fba`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DetachChildSpanGate {
    /// DOS returns `1` (parent null/freed, or node already freed).
    EarlyReturn,
    /// Null node arg — DOS returns `0` with no unlink.
    NullNode,
    /// Proceed to unlink the continuation span.
    Continue,
}

/// Early gate of `06eb5` / `06fba`: parent must be live, node must be present and
/// not already marked freed (`+0xc == 0x80`).
pub fn plan_detach_child_span_gate(
    parent_present: bool,
    parent_word_10: u16,
    node: Option<usize>,
    node_word_0c: u16,
) -> DetachChildSpanGate {
    if !parent_present || parent_word_10 == LINKED_RECORD_FREED_SENTINEL {
        return DetachChildSpanGate::EarlyReturn;
    }
    let Some(_) = node else {
        return DetachChildSpanGate::NullNode;
    };
    if node_word_0c == LINKED_RECORD_FREED_SENTINEL {
        return DetachChildSpanGate::EarlyReturn;
    }
    DetachChildSpanGate::Continue
}

/// Translation of detach `06eb5`: walk the continuation span (`word_0c & 1`)
/// from `start`, unlink that span from its neighbors, advance `child_head` when
/// it pointed at the span start, and clear the span's outer links. Returns
/// `true` when DOS would return `1` (already-freed start).
pub fn detach_linked_continuation_span(
    child_head: &mut Option<usize>,
    records: &mut [LinkedRecord],
    start: usize,
) -> bool {
    if start >= records.len() {
        return true;
    }
    if records[start].word_0c == LINKED_RECORD_FREED_SENTINEL {
        return true;
    }

    let mut end = start;
    loop {
        if records[end].word_0c & CHILD_SPAN_CONTINUATION_FLAG == 0 {
            break;
        }
        let Some(next) = records[end].next else {
            break;
        };
        if next >= records.len() {
            break;
        }
        end = next;
    }

    let prev = records[start].previous;
    let next_after = records[end].next;

    if let Some(p) = prev {
        if let Some(prev_rec) = records.get_mut(p) {
            prev_rec.next = next_after;
        }
    }
    if let Some(n) = next_after {
        if let Some(next_rec) = records.get_mut(n) {
            next_rec.previous = prev;
        }
    }
    if *child_head == Some(start) {
        *child_head = next_after;
    }

    records[end].next = None;
    records[start].previous = None;
    false
}

/// Translation of tile-object detach `0af54` (span unlink + head advance) without
/// the aux dirty-bit side effect: same body as
/// [`detach_linked_continuation_span`]. Returns `true` when DOS takes an
/// early-return path (null/freed start).
pub fn detach_tile_object_continuation_span(
    tile_object_head: &mut Option<usize>,
    records: &mut [LinkedRecord],
    start: Option<usize>,
) -> bool {
    let Some(start) = start else {
        return true;
    };
    detach_linked_continuation_span(tile_object_head, records, start)
}

/// Translation of map feature-slot detach `0xbac8`: walk the continuation span
/// from `target` (`word_0c & 1`), unlink that span from its neighbors, and when
/// the tile's feature-slot head (`tile.word4` → `40ac:0012`) pointed at
/// `target`, advance it to the span's successor (clearing `word4` when empty).
/// Clears the span's outer links. Does not free/mark records (unlike `0xaf54`).
pub fn detach_map_tile_feature_span(
    tile: &mut crate::game::map::TileCell,
    feature_slot_table: &mut [Option<usize>],
    records: &mut [LinkedRecord],
    target: usize,
) -> bool {
    if target >= records.len() {
        return true;
    }

    let slot = tile.word4 as usize;
    let mut head = feature_slot_table.get(slot).copied().flatten();
    let was_slot_head = head == Some(target);
    let early = detach_linked_continuation_span(&mut head, records, target);
    if early {
        return true;
    }
    if was_slot_head {
        if let Some(entry) = feature_slot_table.get_mut(slot) {
            *entry = head;
        }
        if head.is_none() {
            tile.word4 = 0;
        }
    }
    false
}

/// Translation of `06fba` without the `+0xe == 0x3ee` descriptor callback: walk
/// the continuation span from `start` (same end rule as detach), then
/// [`detach_linked_continuation_span`]. Returns `true` when DOS returns `1`.
pub fn walk_and_detach_linked_continuation_span(
    parent_present: bool,
    parent_word_10: u16,
    child_head: &mut Option<usize>,
    records: &mut [LinkedRecord],
    start: Option<usize>,
) -> bool {
    match plan_detach_child_span_gate(
        parent_present,
        parent_word_10,
        start,
        start
            .and_then(|i| records.get(i))
            .map(|r| r.word_0c)
            .unwrap_or(0),
    ) {
        DetachChildSpanGate::EarlyReturn => true,
        DetachChildSpanGate::NullNode => false,
        DetachChildSpanGate::Continue => {
            detach_linked_continuation_span(child_head, records, start.unwrap())
        }
    }
}

/// Advance past a continuation run (`word_0c & 1`) and one further record —
/// the scan step used by the child-tree walker `07321`.
fn advance_past_continuation_span(records: &[LinkedRecord], from: Option<usize>) -> Option<usize> {
    let mut scan = from;
    while let Some(index) = scan {
        let Some(record) = records.get(index) else {
            return None;
        };
        if record.word_0c & CHILD_SPAN_CONTINUATION_FLAG == 0 {
            break;
        }
        scan = record.next;
    }
    scan.and_then(|index| records.get(index).and_then(|r| r.next))
}

/// Translation of the child-tree walker `07321` without invoking the descriptor
/// far callback at `4ca5:16d1`. Walks from `head`, skipping continuation spans,
/// and returns the first record whose `word_0e == key` and `word_0a != 0` (the
/// node that would receive the callback). `None` when the walk ends with no
/// candidate — matching Mem fixtures that keep `+0xa == 0` and always see
/// DOS return `0`.
pub fn find_child_tree_callback_candidate(
    records: &[LinkedRecord],
    mut head: Option<usize>,
    key: u16,
) -> Option<usize> {
    while let Some(index) = head {
        let Some(record) = records.get(index) else {
            return None;
        };
        let child = record.next;
        let scan = advance_past_continuation_span(records, child);

        if record.word_0e == key && record.word_0a != 0 {
            return Some(index);
        }

        head = match child {
            Some(c)
                if records
                    .get(c)
                    .is_some_and(|r| r.word_0c != LINKED_RECORD_FREED_SENTINEL) =>
            {
                Some(c)
            }
            _ => scan,
        };
    }
    None
}

/// Translation of wrapper `074be`: run [`find_child_tree_callback_candidate`]
/// over `head` (DOS also passes `head[+0x8]` as the callback arg; unused when
/// no callback fires). Returns `true` when a callback candidate exists.
pub fn child_tree_has_callback_candidate(
    records: &[LinkedRecord],
    head: Option<usize>,
    key: u16,
) -> bool {
    find_child_tree_callback_candidate(records, head, key).is_some()
}

/// Stop conditions for the item-chain walker `073f3`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ItemChainWalkStop {
    /// Descriptor `+0x1f` bit `0x8000` — one-shot chain.
    pub one_shot: bool,
}

/// Translation of `073f3` without descriptor-table lookup or far callbacks:
/// walk a singly-linked item/record chain from `head`, running
/// [`find_child_tree_callback_candidate`] on each node's child tree, and stop
/// when the node is freed (`word_10 == 0x80`), `one_shot` is set, or
/// `word_10` lacks bit 0. Returns the first callback candidate found, else
/// `None` (DOS return 0 when fixtures keep selectors at 0).
pub fn walk_item_chain_for_child_callback_candidate(
    records: &[LinkedRecord],
    mut head: Option<usize>,
    key: u16,
    stop: ItemChainWalkStop,
) -> Option<usize> {
    while let Some(index) = head {
        let Some(record) = records.get(index) else {
            return None;
        };
        if let Some(hit) = find_child_tree_callback_candidate(records, Some(index), key) {
            return Some(hit);
        }
        if record.word_10 == LINKED_RECORD_FREED_SENTINEL
            || stop.one_shot
            || record.word_10 & 1 == 0
        {
            break;
        }
        head = record.next;
    }
    None
}

/// Field bundle written by the allocate-fill-prepend helper `068ae` before the
/// record is linked onto the global list (`06923`).
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LinkedRecordFill {
    pub word_08: u16,
    pub word_0a: u16,
    pub word_0c: u16,
    pub pointer_0e: Option<usize>,
    pub pointer_12: Option<usize>,
    pub pointer_16: Option<usize>,
    pub word_1a: u16,
}

/// Apply [`LinkedRecordFill`] onto `record` (the fill half of `068ae`).
pub fn fill_linked_record(record: &mut LinkedRecord, fill: LinkedRecordFill) {
    record.word_08 = fill.word_08;
    record.word_0a = fill.word_0a;
    record.word_0c = fill.word_0c;
    record.pointer_0e = fill.pointer_0e;
    record.pointer_12 = fill.pointer_12;
    record.pointer_16 = fill.pointer_16;
    record.word_1a = fill.word_1a;
    // When the overlay uses the word pair at +0x0e/+0x10 instead of pointer_0e,
    // leave word_0e/word_10 alone unless the fill supplied a pointer key.
    if fill.pointer_0e.is_none() {
        record.word_0e = 0;
        record.word_10 = 0;
    }
}

/// Translation of `068ae`: take-or-allocate (`06979`), fill fields, prepend onto
/// `list_head` (`06923`). When the free list is empty, appends a cleared record
/// onto `records` (typed stand-in for DOS `1bbc:1433`). Returns the new record
/// index, or `None` only if allocation somehow fails to produce a slot.
pub fn allocate_fill_and_prepend_linked_record(
    records: &mut Vec<LinkedRecord>,
    free_head: &mut Option<usize>,
    free_count: &mut u16,
    list_head: &mut Option<usize>,
    fill: LinkedRecordFill,
) -> Option<usize> {
    let record = match take_record_from_free_list(records, free_head, free_count) {
        TakeOrAllocateRecord::FromFreeList { record } => record,
        TakeOrAllocateRecord::NeedsFreshAllocation => {
            let record = records.len();
            records.push(LinkedRecord::default());
            record
        }
    };
    fill_linked_record(&mut records[record], fill);
    prepend_record(records, list_head, record);
    Some(record)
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

/// Translation of the global-list unlink helper `127b:318a` (`0x1593a`).
///
/// Unlinks `record` from a `+0x00/+0x02` next / `+0x04/+0x06` previous list whose
/// head is the mutable `list_head` (DOS global `4057:013f/0141`): when the head
/// points at `record` it advances past it, neighbors are relinked around
/// `record`, and `record`'s own four link words are cleared. Returns the DOS
/// zero result. Out-of-range indices are a no-op that still returns `0`.
pub fn unlink_record_from_global_list(
    records: &mut [LinkedRecord],
    list_head: &mut Option<usize>,
    record: usize,
) -> u16 {
    const DOS_RETURN: u16 = 0;
    let Some(node) = records.get(record).copied() else {
        return DOS_RETURN;
    };
    let removed_next = node.next;
    let removed_previous = node.previous;

    if let Some(previous) = removed_previous {
        if let Some(previous_record) = records.get_mut(previous) {
            previous_record.next = removed_next;
        }
    }
    if *list_head == Some(record) {
        *list_head = removed_next;
    }
    if let Some(next) = removed_next {
        if let Some(next_record) = records.get_mut(next) {
            next_record.previous = removed_previous;
        }
    }
    if let Some(removed) = records.get_mut(record) {
        removed.next = None;
        removed.previous = None;
    }
    DOS_RETURN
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
                word_0a: 0,
                word_0c: 0,
                word_0e: 40,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
                word_1a: 0,
            },
            LinkedRecord {
                next: None,
                previous: Some(2),
                word_08: 7,
                word_0a: 0,
                word_0c: 0,
                word_0e: 20,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
                word_1a: 0,
            },
            LinkedRecord {
                next: Some(1),
                previous: Some(0),
                word_08: 9,
                word_0a: 0,
                word_0c: 0,
                word_0e: 30,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
                word_1a: 0,
            },
            LinkedRecord {
                next: None,
                previous: None,
                word_08: 7,
                word_0a: 0,
                word_0c: 0,
                word_0e: 30,
                word_10: 0,
                pointer_16: None,
                pointer_12: None,
                pointer_0e: None,
                word_1a: 0,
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
    fn linked_record_pointer_presence_mask_matches_original_bits() {
        assert_eq!(linked_record_pointer_presence_mask(0, 0, 0, 0), 0);
        assert_eq!(
            linked_record_pointer_presence_mask(1, 0, 0, 0),
            LINKED_RECORD_POINTER_16_PRESENT
        );
        assert_eq!(
            linked_record_pointer_presence_mask(0, 1, 0, 0),
            LINKED_RECORD_POINTER_12_PRESENT
        );
        assert_eq!(
            linked_record_pointer_presence_mask(0, 0, 1, 0),
            LINKED_RECORD_POINTER_0E_PRESENT
        );
        assert_eq!(
            linked_record_pointer_presence_mask(0, 0, 0, 1),
            LINKED_RECORD_WORD_1A_PRESENT
        );
        assert_eq!(
            linked_record_pointer_presence_mask(1, 1, 1, 1),
            LINKED_RECORD_POINTER_16_PRESENT
                | LINKED_RECORD_POINTER_12_PRESENT
                | LINKED_RECORD_POINTER_0E_PRESENT
                | LINKED_RECORD_WORD_1A_PRESENT
        );
    }

    #[test]
    fn plan_entity_list_type_dispatch_matches_0706e_walk_and_mask_table() {
        let records = [
            LinkedRecord {
                next: Some(1),
                word_08: 0x55,
                word_0c: 0,
                ..LinkedRecord::default()
            },
            LinkedRecord {
                next: Some(2),
                word_08: 0x99,
                ..LinkedRecord::default()
            },
            LinkedRecord {
                next: None,
                word_08: 0x55,
                word_0c: 3,
                pointer_16: Some(0),
                word_1a: 1,
                ..LinkedRecord::default()
            },
        ];
        let visits = plan_entity_list_type_dispatch(&records, Some(0), 0x55);
        assert_eq!(visits.len(), 2);
        assert_eq!(visits[0].record_index, 0);
        assert!(visits[0].charge_word_0c_is_zero);
        assert!(visits[0].dispatches_known_mask);
        assert_eq!(visits[0].presence_mask, 0);
        assert_eq!(visits[1].record_index, 2);
        assert!(!visits[1].charge_word_0c_is_zero);
        assert_eq!(
            visits[1].presence_mask,
            LINKED_RECORD_POINTER_16_PRESENT | LINKED_RECORD_WORD_1A_PRESENT
        );
        assert!(visits[1].dispatches_known_mask);
        assert!(plan_entity_list_type_dispatch(&records, Some(0), 0x11).is_empty());
    }

    #[test]
    fn clear_reference_fields_and_prepend_clears_and_counts() {
        let mut records = [span_record(None, 0), {
            let mut r = span_record(None, 0);
            r.word_0e = 0x45c;
            r.word_10 = 1;
            r.pointer_16 = Some(9);
            r.pointer_12 = Some(8);
            r.pointer_0e = Some(7);
            r
        }];
        let mut head = None;
        let mut count = 0u16;

        clear_reference_fields_and_prepend(&mut records, &mut head, &mut count, 1);

        assert_eq!(head, Some(1));
        assert_eq!(count, 1);
        assert_eq!(records[1].word_0e, 0);
        assert_eq!(records[1].word_10, 0);
        assert_eq!(records[1].pointer_16, None);
        assert_eq!(records[1].pointer_12, None);
        assert_eq!(records[1].pointer_0e, None);
        assert_eq!(records[1].previous, None);
    }

    #[test]
    fn move_record_to_free_list_unlinks_then_prepends() {
        // holder 0 -> 1 -> 2; move 1 onto free list.
        let mut records = [
            span_record(Some(1), 0),
            {
                let mut r = span_record(Some(2), 0);
                r.previous = None;
                r.pointer_16 = Some(3);
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(1);
                r
            },
        ];
        let mut free_head = None;
        let mut free_count = 0u16;

        move_record_to_free_list(&mut records, 0, &mut free_head, &mut free_count, 1);

        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[2].previous, None);
        assert_eq!(free_head, Some(1));
        assert_eq!(free_count, 1);
        assert_eq!(records[1].pointer_16, None);
        assert_eq!(records[1].next, None);
    }

    #[test]
    fn take_record_from_free_list_pops_and_clears() {
        let mut records = [
            span_record(None, 0),
            {
                let mut r = span_record(Some(2), 0);
                r.word_08 = 9;
                r.pointer_16 = Some(4);
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(1);
                r
            },
        ];
        let mut free_head = Some(1);
        let mut free_count = 2;

        assert_eq!(
            take_record_from_free_list(&mut records, &mut free_head, &mut free_count),
            TakeOrAllocateRecord::FromFreeList { record: 1 }
        );
        assert_eq!(free_head, Some(2));
        assert_eq!(free_count, 1);
        assert_eq!(records[1].word_08, 0);
        assert_eq!(records[1].pointer_16, None);
        assert_eq!(records[1].next, None);
        assert_eq!(records[2].previous, None);
    }

    #[test]
    fn take_record_from_free_list_empty_needs_fresh() {
        let mut records = [span_record(None, 0)];
        let mut free_head = None;
        let mut free_count = 0;
        assert_eq!(
            take_record_from_free_list(&mut records, &mut free_head, &mut free_count),
            TakeOrAllocateRecord::NeedsFreshAllocation
        );
    }

    #[test]
    fn allocate_fill_and_prepend_linked_record_from_free_list() {
        let mut records = vec![span_record(None, 0), {
            let mut r = span_record(Some(0), 0);
            r.word_08 = 1;
            r
        }];
        let mut free_head = Some(1);
        let mut free_count = 1;
        let mut list_head = None;
        let fill = LinkedRecordFill {
            word_08: 0x32,
            word_0a: 7,
            word_0c: 1,
            pointer_0e: Some(3),
            pointer_12: Some(4),
            pointer_16: Some(5),
            word_1a: 9,
        };
        let got = allocate_fill_and_prepend_linked_record(
            &mut records,
            &mut free_head,
            &mut free_count,
            &mut list_head,
            fill,
        );
        assert_eq!(got, Some(1));
        assert_eq!(list_head, Some(1));
        assert_eq!(free_head, Some(0));
        assert_eq!(free_count, 0);
        assert_eq!(records[1].word_08, 0x32);
        assert_eq!(records[1].word_0a, 7);
        assert_eq!(records[1].word_0c, 1);
        assert_eq!(records[1].pointer_16, Some(5));
        assert_eq!(records[1].word_1a, 9);
    }

    #[test]
    fn allocate_fill_and_prepend_linked_record_fresh_when_empty() {
        let mut records = Vec::new();
        let mut free_head = None;
        let mut free_count = 0;
        let mut list_head = None;
        let got = allocate_fill_and_prepend_linked_record(
            &mut records,
            &mut free_head,
            &mut free_count,
            &mut list_head,
            LinkedRecordFill {
                word_08: 0x45c,
                ..LinkedRecordFill::default()
            },
        );
        assert_eq!(got, Some(0));
        assert_eq!(list_head, Some(0));
        assert_eq!(records[0].word_08, 0x45c);
    }

    #[test]
    fn plan_detach_child_span_gate_matches_original() {
        assert_eq!(
            plan_detach_child_span_gate(false, 0, Some(0), 0),
            DetachChildSpanGate::EarlyReturn
        );
        assert_eq!(
            plan_detach_child_span_gate(true, LINKED_RECORD_FREED_SENTINEL, Some(0), 0),
            DetachChildSpanGate::EarlyReturn
        );
        assert_eq!(
            plan_detach_child_span_gate(true, 0, None, 0),
            DetachChildSpanGate::NullNode
        );
        assert_eq!(
            plan_detach_child_span_gate(true, 0, Some(0), LINKED_RECORD_FREED_SENTINEL),
            DetachChildSpanGate::EarlyReturn
        );
        assert_eq!(
            plan_detach_child_span_gate(true, 0, Some(0), 0),
            DetachChildSpanGate::Continue
        );
    }

    #[test]
    fn detach_linked_continuation_span_unlinks_and_advances_head() {
        // head 0 -> 1(cont) -> 2 -> 3; detach span starting at 1 through 2.
        let mut records = [
            span_record(Some(1), 0),
            {
                let mut r = span_record(Some(2), 0);
                r.previous = Some(0);
                r.word_0c = CHILD_SPAN_CONTINUATION_FLAG;
                r
            },
            {
                let mut r = span_record(Some(3), 0);
                r.previous = Some(1);
                r.word_0c = 0;
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(2);
                r
            },
        ];
        let mut head = Some(0);
        // Detach from 1: span is 1..2 (2 has no continuation bit).
        assert!(!detach_linked_continuation_span(&mut head, &mut records, 1));
        assert_eq!(records[0].next, Some(3));
        assert_eq!(records[3].previous, Some(0));
        assert_eq!(records[2].next, None);
        assert_eq!(records[1].previous, None);
        assert_eq!(head, Some(0));
    }

    #[test]
    fn detach_linked_continuation_span_advances_when_head_is_start() {
        let mut records = [
            {
                let mut r = span_record(Some(1), 0);
                r.word_0c = 0;
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(0);
                r
            },
        ];
        let mut head = Some(0);
        assert!(!detach_linked_continuation_span(&mut head, &mut records, 0));
        assert_eq!(head, Some(1));
        assert_eq!(records[1].previous, None);
    }

    #[test]
    fn detach_map_tile_feature_span_advances_word4_slot_head() {
        use crate::game::map::TileCell;

        let mut records = [
            {
                let mut r = span_record(Some(1), 0);
                r.word_0c = 0;
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(0);
                r
            },
        ];
        let mut tile = TileCell {
            word4: 2,
            ..TileCell::default()
        };
        let mut slots = vec![None; 8];
        slots[2] = Some(0);

        assert!(!detach_map_tile_feature_span(
            &mut tile,
            &mut slots,
            &mut records,
            0
        ));
        assert_eq!(slots[2], Some(1));
        assert_eq!(tile.word4, 2);
        assert_eq!(records[1].previous, None);

        assert!(!detach_map_tile_feature_span(
            &mut tile,
            &mut slots,
            &mut records,
            1
        ));
        assert_eq!(slots[2], None);
        assert_eq!(tile.word4, 0);
    }

    #[test]
    fn walk_and_detach_linked_continuation_span_gates_and_detaches() {
        let mut records = [span_record(Some(1), 0), {
            let mut r = span_record(None, 0);
            r.previous = Some(0);
            r
        }];
        let mut head = Some(0);
        assert!(walk_and_detach_linked_continuation_span(
            false,
            0,
            &mut head,
            &mut records,
            Some(0)
        ));
        assert!(!walk_and_detach_linked_continuation_span(
            true,
            0,
            &mut head,
            &mut records,
            None
        ));
        assert!(!walk_and_detach_linked_continuation_span(
            true,
            0,
            &mut head,
            &mut records,
            Some(0)
        ));
        assert_eq!(head, Some(1));
    }

    #[test]
    fn find_child_tree_callback_candidate_skips_zero_selector() {
        let mut records = [
            {
                let mut r = span_record(Some(1), 0);
                r.word_0e = 0x3f0;
                r.word_0a = 0; // no callback
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(0);
                r.word_0e = 0x3f0;
                r.word_0a = 5;
                r
            },
        ];
        assert_eq!(
            find_child_tree_callback_candidate(&records, Some(0), 0x3f0),
            Some(1)
        );
        records[1].word_0a = 0;
        assert_eq!(
            find_child_tree_callback_candidate(&records, Some(0), 0x3f0),
            None
        );
        assert!(!child_tree_has_callback_candidate(&records, Some(0), 0x3f0));
    }

    #[test]
    fn walk_item_chain_for_child_callback_candidate_stops_on_flag() {
        // one_shot still runs the tree walk on the first node, then stops the
        // outer chain — so a hit linked via first.next is still found.
        let records = [
            {
                let mut r = span_record(Some(1), 0);
                r.word_10 = 1;
                r.word_0e = 1;
                r.word_0a = 0;
                r
            },
            {
                let mut r = span_record(None, 0);
                r.previous = Some(0);
                r.word_10 = 1;
                r.word_0e = 0x3eb;
                r.word_0a = 3;
                r
            },
        ];
        assert_eq!(
            walk_item_chain_for_child_callback_candidate(
                &records,
                Some(0),
                0x3eb,
                ItemChainWalkStop { one_shot: false },
            ),
            Some(1)
        );
        assert_eq!(
            walk_item_chain_for_child_callback_candidate(
                &records,
                Some(0),
                0x3eb,
                ItemChainWalkStop { one_shot: true },
            ),
            Some(1)
        );

        // No candidate on the first node; one_shot prevents advancing the chain.
        let lonely = [{
            let mut r = span_record(None, 0);
            r.word_10 = 1;
            r.word_0e = 0x3eb;
            r.word_0a = 0;
            r
        }];
        assert_eq!(
            walk_item_chain_for_child_callback_candidate(
                &lonely,
                Some(0),
                0x3eb,
                ItemChainWalkStop { one_shot: true },
            ),
            None
        );
    }

    #[test]
    fn invalid_next_pointer_stops_search() {
        let records = [LinkedRecord {
            next: Some(99),
            previous: None,
            word_08: 1,
            word_0a: 0,
            word_0c: 0,
            word_0e: 2,
            word_10: 0,
            pointer_16: None,
            pointer_12: None,
            pointer_0e: None,
            word_1a: 0,
        }];

        assert_eq!(find_first_by_primary_word(&records, Some(0), 3), None);
    }

    fn span_record(next: Option<usize>, word_10: u16) -> LinkedRecord {
        LinkedRecord {
            next,
            previous: None,
            word_08: 0,
            word_0a: 0,
            word_0c: 0,
            word_0e: 0,
            word_10,
            pointer_16: None,
            pointer_12: None,
            pointer_0e: None,
            word_1a: 0,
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
    fn unlink_record_from_global_list_matches_1593a() {
        let mut records = [
            LinkedRecord {
                next: Some(1),
                previous: None,
                ..LinkedRecord::default()
            },
            LinkedRecord {
                next: Some(2),
                previous: Some(0),
                ..LinkedRecord::default()
            },
            LinkedRecord {
                next: None,
                previous: Some(1),
                ..LinkedRecord::default()
            },
        ];
        let mut head = Some(0);
        assert_eq!(
            unlink_record_from_global_list(&mut records, &mut head, 1),
            0
        );
        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[2].previous, Some(0));
        assert_eq!(records[1].next, None);
        assert_eq!(records[1].previous, None);

        assert_eq!(
            unlink_record_from_global_list(&mut records, &mut head, 0),
            0
        );
        assert_eq!(head, Some(2));
        assert_eq!(records[2].previous, None);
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
            word_0a: 0,
            word_0c: 0,
            word_0e: 0,
            word_10: 0,
            pointer_16: key,
            pointer_12: None,
            pointer_0e: None,
            word_1a: 0,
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
            word_1a: 0,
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
                word_1a: 0,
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

    #[test]
    fn zero_fill_bytes_clears_prefix_only() {
        let mut buf = [0xAAu8; 8];
        zero_fill_bytes(&mut buf, 5);
        assert_eq!(&buf[..5], &[0, 0, 0, 0, 0]);
        assert_eq!(&buf[5..], &[0xAA, 0xAA, 0xAA]);
        zero_fill_bytes(&mut buf, 0);
        assert_eq!(buf[5], 0xAA);
        zero_fill_bytes(&mut [1u8, 2], 100); // count clamped to len
    }
}
