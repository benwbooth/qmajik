#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct LinkedRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub word_08: u16,
    pub word_0e: u16,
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
            },
            LinkedRecord {
                next: None,
                previous: Some(2),
                word_08: 7,
                word_0e: 20,
            },
            LinkedRecord {
                next: Some(1),
                previous: Some(0),
                word_08: 9,
                word_0e: 30,
            },
            LinkedRecord {
                next: None,
                previous: None,
                word_08: 7,
                word_0e: 30,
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
        }];

        assert_eq!(find_first_by_primary_word(&records, Some(0), 3), None);
    }
}
