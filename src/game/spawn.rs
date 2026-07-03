pub const SPAWN_DEPTH_MIN: i16 = 1;
pub const SPAWN_DEPTH_MAX: i16 = 0x1e;
pub const SPAWN_AUTO_INDEX: i16 = -1;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SpawnCategoryRecord<'a> {
    pub sentinel_byte_00: u8,
    pub variants_05: &'a [SpawnVariantRecord],
    pub variant_limit_word_09: usize,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct SpawnVariantRecord {
    pub minimum_depth_byte_12: u8,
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

fn nonnegative_index(value: i16) -> Option<usize> {
    usize::try_from(value).ok()
}

#[cfg(test)]
mod tests {
    use super::*;

    const VARIANTS: [SpawnVariantRecord; 4] = [
        SpawnVariantRecord {
            minimum_depth_byte_12: 1,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 5,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 10,
        },
        SpawnVariantRecord {
            minimum_depth_byte_12: 2,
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
