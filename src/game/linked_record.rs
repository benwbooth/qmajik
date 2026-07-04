#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LinkedRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub word_08: u16,
    pub word_0e: u16,
    /// Record flags word `+0x10`.
    pub word_10: u16,
}

/// Record flag `+0x10 & 0x01`: the record folds into its predecessor's span
/// during the linked-record group walk (`127b:3524`, `1de8:0007`).
pub const SPAN_CONTINUATION_FLAG: u16 = 0x0001;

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
            },
            LinkedRecord {
                next: None,
                previous: Some(2),
                word_08: 7,
                word_0e: 20,
                word_10: 0,
            },
            LinkedRecord {
                next: Some(1),
                previous: Some(0),
                word_08: 9,
                word_0e: 30,
                word_10: 0,
            },
            LinkedRecord {
                next: None,
                previous: None,
                word_08: 7,
                word_0e: 30,
                word_10: 0,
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
}
