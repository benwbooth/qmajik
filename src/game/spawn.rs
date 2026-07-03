pub const SPAWN_DEPTH_MIN: i16 = 1;
pub const SPAWN_DEPTH_MAX: i16 = 0x1e;
pub const SPAWN_AUTO_INDEX: i16 = -1;
pub const SPAWN_RECORD_LINK_CHANGED_FLAG: u16 = 0x0001;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnCategoryRecord<'a> {
    pub sentinel_byte_00: u8,
    pub variants_05: &'a [SpawnVariantRecord],
    pub variant_limit_word_09: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnVariantRecord {
    pub minimum_depth_byte_12: u8,
    pub byte_13: u8,
    pub byte_14: u8,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnChildDefinition {
    pub minimum_depth_word_06: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnTableRequest {
    pub category_index_arg_08: i16,
    pub variant_index_arg_0a: i16,
    pub depth_arg_0c: i16,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnTableSelection {
    pub effective_depth: i16,
    pub category_index: usize,
    pub variant_index: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnedRecord {
    pub next: Option<usize>,
    pub previous: Option<usize>,
    pub depth_word_08: i16,
    pub byte_0b: u8,
    pub byte_0c: u8,
    pub variant_index_byte_0f: u8,
    pub flags_10: u16,
    pub category_index_byte_12: u8,
    pub family_selector_byte_13: u8,
}

pub const fn clamp_spawn_depth(depth: i16) -> i16 {
    if depth > SPAWN_DEPTH_MAX {
        SPAWN_DEPTH_MAX
    } else if depth < SPAWN_DEPTH_MIN {
        SPAWN_DEPTH_MIN
    } else {
        depth
    }
}

pub fn spawn_category_count(categories: &[SpawnCategoryRecord<'_>]) -> usize {
    categories
        .iter()
        .take_while(|category| category.sentinel_byte_00 != 0)
        .count()
}

pub fn spawn_variant_count_for_depth(
    variants: &[SpawnVariantRecord],
    variant_limit: usize,
    depth: i16,
) -> usize {
    let mut count = 0;
    while count < variant_limit {
        let Some(variant) = variants.get(count) else {
            break;
        };

        if i16::from(variant.minimum_depth_byte_12) > depth {
            break;
        }

        count += 1;
    }

    count
}

pub fn resolve_spawn_table_selection(
    categories: &[SpawnCategoryRecord<'_>],
    request: SpawnTableRequest,
    category_roll_1_to_count: u16,
    variant_roll_1_to_count: u16,
) -> Option<SpawnTableSelection> {
    let effective_depth = clamp_spawn_depth(request.depth_arg_0c);

    let category_index = if request.category_index_arg_08 == SPAWN_AUTO_INDEX {
        let count = spawn_category_count(categories);
        let index = usize::from(category_roll_1_to_count.saturating_sub(1));
        if index >= count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.category_index_arg_08)?
    };

    let category = categories.get(category_index)?;
    if category.sentinel_byte_00 == 0 {
        return None;
    }

    let variant_index = if request.variant_index_arg_0a < 0 {
        let count = spawn_variant_count_for_depth(
            category.variants_05,
            category.variant_limit_word_09,
            effective_depth,
        );
        if count < 1 {
            return None;
        }

        let index = usize::from(variant_roll_1_to_count.saturating_sub(1));
        if index >= count {
            return None;
        }
        index
    } else {
        nonnegative_index(request.variant_index_arg_0a)?
    };

    category.variants_05.get(variant_index)?;

    Some(SpawnTableSelection {
        effective_depth,
        category_index,
        variant_index,
    })
}

pub fn initialize_spawned_record(
    family_selector_arg_06: i16,
    selection: SpawnTableSelection,
    variant: SpawnVariantRecord,
) -> SpawnedRecord {
    SpawnedRecord {
        depth_word_08: selection.effective_depth,
        byte_0b: variant.byte_14,
        byte_0c: variant.byte_13,
        variant_index_byte_0f: selection.variant_index as u8,
        category_index_byte_12: selection.category_index as u8,
        family_selector_byte_13: family_selector_arg_06 as u8,
        ..SpawnedRecord::default()
    }
}

pub fn insert_spawned_record_after_head(
    records: &mut Vec<SpawnedRecord>,
    head: &mut Option<usize>,
    mut record: SpawnedRecord,
) -> usize {
    let new_index = records.len();

    if let Some(head_index) = *head {
        if let Some(head_record) = records.get_mut(head_index) {
            head_record.flags_10 |= SPAWN_RECORD_LINK_CHANGED_FLAG;
            let old_next = head_record.next;
            head_record.next = Some(new_index);

            record.previous = Some(head_index);
            record.next = old_next;

            if let Some(next_index) = old_next {
                record.flags_10 |= SPAWN_RECORD_LINK_CHANGED_FLAG;
                if let Some(next_record) = records.get_mut(next_index) {
                    next_record.previous = Some(new_index);
                }
            }
        } else {
            *head = Some(new_index);
        }
    } else {
        *head = Some(new_index);
    }

    records.push(record);
    new_index
}

pub fn spawn_group_item_count(words: &[u16]) -> usize {
    let mut index = 0;
    let mut count = 0;

    while words.get(index).copied().unwrap_or(0) != 0 {
        while words.get(index).copied().unwrap_or(0) != 0 {
            count += 1;
            index += 1;
        }

        index += 1;
    }

    count
}

pub fn spawn_child_group_count_for_depth(
    words: &[u16],
    definitions: &[SpawnChildDefinition],
    depth: i16,
) -> usize {
    let mut index = 0;
    let mut count = 0;

    while let Some(first_word) = words.get(index).copied().filter(|word| *word != 0) {
        let Some(definition) = definitions.get(first_word as usize) else {
            break;
        };

        if definition.minimum_depth_word_06 > depth {
            break;
        }

        count += 1;

        while words.get(index).copied().unwrap_or(0) != 0 {
            index += 1;
        }

        index += 1;
    }

    count
}

pub fn spawn_child_group_word_index(words: &[u16], one_based_group: u16) -> usize {
    if one_based_group == 0 {
        return 0;
    }

    let mut index = 0;
    let mut group = 1;

    while words.get(index).copied().unwrap_or(0) != 0 {
        if group == one_based_group {
            return index;
        }

        while words.get(index).copied().unwrap_or(0) != 0 {
            index += 1;
        }

        group += 1;
        index += 1;
    }

    0
}

fn nonnegative_index(value: i16) -> Option<usize> {
    usize::try_from(value).ok()
}

#[cfg(test)]
mod tests {
    use super::*;

    const VARIANTS: [SpawnVariantRecord; 4] = [
        SpawnVariantRecord {
            minimum_depth_byte_12: 1,
            byte_13: 0,
            byte_14: 0,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 5,
            byte_13: 0,
            byte_14: 0,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 10,
            byte_13: 0,
            byte_14: 0,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 2,
            byte_13: 0,
            byte_14: 0,
        },
    ];

    #[test]
    fn clamp_spawn_depth_matches_function_0e7c6_entry() {
        assert_eq!(clamp_spawn_depth(-5), 1);
        assert_eq!(clamp_spawn_depth(0), 1);
        assert_eq!(clamp_spawn_depth(1), 1);
        assert_eq!(clamp_spawn_depth(0x1e), 0x1e);
        assert_eq!(clamp_spawn_depth(0x1f), 0x1e);
    }

    #[test]
    fn spawn_category_count_matches_function_0e2ab_sentinel_scan() {
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 2,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 3,
                variants_05: &VARIANTS,
                variant_limit_word_09: 4,
            },
        ];

        assert_eq!(spawn_category_count(&categories), 2);
        assert_eq!(spawn_category_count(&categories[2..]), 0);
    }

    #[test]
    fn spawn_variant_count_for_depth_matches_function_0e22d_limit_and_threshold() {
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 0), 0);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 1), 1);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 4, 5), 2);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 2, 20), 2);
        assert_eq!(spawn_variant_count_for_depth(&VARIANTS, 9, 20), 4);
    }

    #[test]
    fn resolve_spawn_table_selection_matches_function_0e7c6_auto_indices() {
        let categories = [
            SpawnCategoryRecord {
                sentinel_byte_00: 1,
                variants_05: &VARIANTS,
                variant_limit_word_09: 3,
            },
            SpawnCategoryRecord {
                sentinel_byte_00: 0,
                variants_05: &[],
                variant_limit_word_09: 0,
            },
        ];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: SPAWN_AUTO_INDEX,
                    variant_index_arg_0a: SPAWN_AUTO_INDEX,
                    depth_arg_0c: 40,
                },
                1,
                2,
            ),
            Some(SpawnTableSelection {
                effective_depth: 0x1e,
                category_index: 0,
                variant_index: 1,
            })
        );
    }

    #[test]
    fn resolve_spawn_table_selection_aborts_when_auto_variant_count_is_empty() {
        const LATE_VARIANTS: [SpawnVariantRecord; 1] = [SpawnVariantRecord {
            minimum_depth_byte_12: 5,
            byte_13: 0,
            byte_14: 0,
        }];
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &LATE_VARIANTS,
            variant_limit_word_09: 1,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: SPAWN_AUTO_INDEX,
                    depth_arg_0c: 0,
                },
                1,
                1,
            ),
            None
        );
    }

    #[test]
    fn initialize_spawned_record_matches_function_0e7c6_field_copies() {
        assert_eq!(
            initialize_spawned_record(
                9,
                SpawnTableSelection {
                    effective_depth: 12,
                    category_index: 2,
                    variant_index: 3,
                },
                SpawnVariantRecord {
                    minimum_depth_byte_12: 1,
                    byte_13: 0x34,
                    byte_14: 0x56,
                },
            ),
            SpawnedRecord {
                next: None,
                previous: None,
                depth_word_08: 12,
                byte_0b: 0x56,
                byte_0c: 0x34,
                variant_index_byte_0f: 3,
                flags_10: 0,
                category_index_byte_12: 2,
                family_selector_byte_13: 9,
            }
        );
    }

    #[test]
    fn insert_spawned_record_after_head_matches_function_0e7c6_first_record() {
        let mut records = Vec::new();
        let mut head = None;

        assert_eq!(
            insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default()),
            0
        );

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, None);
        assert_eq!(records[0].previous, None);
        assert_eq!(records[0].flags_10, 0);
    }

    #[test]
    fn insert_spawned_record_after_head_matches_function_0e7c6_head_insertion() {
        let mut records = Vec::new();
        let mut head = None;

        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());
        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());
        insert_spawned_record_after_head(&mut records, &mut head, SpawnedRecord::default());

        assert_eq!(head, Some(0));
        assert_eq!(records[0].next, Some(2));
        assert_eq!(records[0].previous, None);
        assert_eq!(records[0].flags_10, SPAWN_RECORD_LINK_CHANGED_FLAG);

        assert_eq!(records[2].next, Some(1));
        assert_eq!(records[2].previous, Some(0));
        assert_eq!(records[2].flags_10, SPAWN_RECORD_LINK_CHANGED_FLAG);

        assert_eq!(records[1].next, None);
        assert_eq!(records[1].previous, Some(2));
        assert_eq!(records[1].flags_10, 0);
    }

    #[test]
    fn spawn_group_item_count_matches_function_0e259_zero_delimited_scan() {
        assert_eq!(spawn_group_item_count(&[]), 0);
        assert_eq!(spawn_group_item_count(&[0]), 0);
        assert_eq!(spawn_group_item_count(&[7, 8, 0, 9, 0, 0, 10]), 3);
        assert_eq!(spawn_group_item_count(&[7, 8]), 2);
    }

    #[test]
    fn spawn_child_group_count_for_depth_matches_function_0e2e3_depth_scan() {
        let definitions = [
            SpawnChildDefinition {
                minimum_depth_word_06: 0,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 1,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 3,
            },
            SpawnChildDefinition {
                minimum_depth_word_06: 10,
            },
        ];
        let words = [1, 2, 0, 3, 0, 0];

        assert_eq!(spawn_child_group_count_for_depth(&[], &definitions, 10), 0);
        assert_eq!(spawn_child_group_count_for_depth(&[0], &definitions, 10), 0);
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 0),
            0
        );
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 5),
            1
        );
        assert_eq!(
            spawn_child_group_count_for_depth(&words, &definitions, 10),
            2
        );
    }

    #[test]
    fn spawn_child_group_word_index_matches_function_0e35d_group_scan() {
        let words = [11, 12, 0, 13, 0, 14, 15, 16, 0, 0];

        assert_eq!(spawn_child_group_word_index(&words, 0), 0);
        assert_eq!(spawn_child_group_word_index(&words, 1), 0);
        assert_eq!(spawn_child_group_word_index(&words, 2), 3);
        assert_eq!(spawn_child_group_word_index(&words, 3), 5);
        assert_eq!(spawn_child_group_word_index(&words, 4), 0);
        assert_eq!(spawn_child_group_word_index(&[], 1), 0);
    }

    #[test]
    fn resolve_spawn_table_selection_uses_explicit_variant_index_without_depth_count() {
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &VARIANTS,
            variant_limit_word_09: 1,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: 2,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            Some(SpawnTableSelection {
                effective_depth: 1,
                category_index: 0,
                variant_index: 2,
            })
        );
    }

    #[test]
    fn resolve_spawn_table_selection_rejects_invalid_safe_indices() {
        let categories = [SpawnCategoryRecord {
            sentinel_byte_00: 1,
            variants_05: &VARIANTS,
            variant_limit_word_09: 4,
        }];

        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 1,
                    variant_index_arg_0a: 0,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            None
        );
        assert_eq!(
            resolve_spawn_table_selection(
                &categories,
                SpawnTableRequest {
                    category_index_arg_08: 0,
                    variant_index_arg_0a: 4,
                    depth_arg_0c: 1,
                },
                1,
                1,
            ),
            None
        );
    }
}
