use std::{
    collections::BTreeMap,
    fs,
    path::{Path, PathBuf},
    time::{SystemTime, UNIX_EPOCH},
};

use qmajik::{
    game::spawn::{
        spawn_adventure_object_with_variant_word_lists, AdventureObjectDescriptorOutcome,
        AdventureObjectSharedSpawnTables, AdventureObjectSpawnRequest,
        AdventureObjectVariantWordLists, RandomSpawnEffectsResult, SpawnCategoryRecord,
        SpawnChildDefinition, SpawnChildRecord, SpawnDescriptorChildrenAllocationResult,
        SpawnDescriptorRecord, SpawnEffectTableRecord, SpawnTableSelection, SpawnVariantRecord,
        SpawnedRecord, SPAWN_EFFECT_CODE_WORD_LIST,
    },
    original::{
        adventure_object_tables::{
            parse_adventure_object_word_list, parse_referenced_adventure_object_spawn_tables,
            parse_spawn_child_definition, parse_spawn_descriptor_record,
            parse_spawn_effect_table_record, AdventureObjectDefinitionTable, FarPointer,
        },
        mz::MzInfo,
        packed::{
            parse_pic_mask_records, parse_terr_records, rebuild_pic_mask_records,
            rebuild_terr_records, split_pic_records, split_terr_records, PicMaskBitOrder,
            PicMaskFormat, PicMaskRecord, TerrFormat, TerrRecord, TerrainPixelFormat,
            TerrainTileBitmap,
        },
        rumors::RumorTable,
        sheets::{export_original_sheets, ExportedSheet},
    },
};

fn fixture(path: &str) -> String {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join(path)
        .to_string_lossy()
        .into_owned()
}

fn original_majik_load_image() -> Vec<u8> {
    let data = fs::read(fixture("original/game/qmajik/MAJIK.EXE")).unwrap();
    let info = MzInfo::parse(&data).unwrap();
    let image_end = info.file_image_bytes.min(data.len());
    data[info.header_bytes..image_end].to_vec()
}

#[test]
fn parses_original_majik_exe_header_and_relocations() {
    let data = fs::read(fixture("original/game/qmajik/MAJIK.EXE")).unwrap();
    let info = MzInfo::parse(&data).unwrap();
    let relocations = info.relocations(&data).unwrap();

    assert_eq!(info.file_len, 383_563);
    assert_eq!(info.file_image_bytes, 383_563);
    assert_eq!(info.header_bytes, 42_496);
    assert_eq!(info.load_image_bytes, 341_067);
    assert_eq!(info.header.e_crlc, 10_610);
    assert_eq!(info.header.e_lfarlc, 0x22);
    assert_eq!(info.header.e_cs, 0);
    assert_eq!(info.header.e_ip, 0);
    assert_eq!(info.header.e_ss, 0x5345);
    assert_eq!(info.header.e_sp, 0x00e6);

    assert_eq!(relocations.len(), 10_610);
    assert_eq!(relocations[0].segment, 0);
    assert_eq!(relocations[0].offset, 0x010b);
    assert_eq!(relocations[0].image_offset, 0x010b);
    assert_eq!(relocations[0].file_offset, Some(0x0000_a70b));
}

#[test]
fn decodes_original_adventure_object_spawn_table_counts() {
    let load_image = original_majik_load_image();
    let table = AdventureObjectDefinitionTable::parse_load_image(&load_image).unwrap();

    assert_eq!(table.groups().len(), 10);
    assert_eq!(
        table
            .groups()
            .iter()
            .map(|group| group.categories().len())
            .collect::<Vec<_>>(),
        [1, 31, 9, 8, 17, 9, 8, 3, 1, 10]
    );
    assert_eq!(
        table
            .groups()
            .iter()
            .map(|group| {
                group
                    .categories()
                    .iter()
                    .map(|category| usize::from(category.variant_count_word_09))
                    .sum::<usize>()
            })
            .collect::<Vec<_>>(),
        [8, 152, 39, 44, 86, 39, 44, 30, 2, 43]
    );
}

#[test]
fn decodes_original_adventure_object_variant_fields_for_spawn() {
    let load_image = original_majik_load_image();
    let table = AdventureObjectDefinitionTable::parse_load_image(&load_image).unwrap();

    let short_sword = &table.groups()[2].categories()[0].variants()[0];
    assert_eq!(short_sword.name_pointer_00, FarPointer::new(0x40ae, 0x438a));
    assert_eq!(
        short_sword.effect_words_pointer_15,
        Some(FarPointer::new(0x40ae, 0x01c0))
    );
    assert_eq!(
        short_sword.child_group_words_pointer_19,
        Some(FarPointer::new(0x40ae, 0x023a))
    );
    assert_eq!(
        short_sword.to_spawn_variant_record(),
        SpawnVariantRecord {
            word_04_count: 2,
            word_06_limit: 2,
            word_08_base: 4,
            minimum_depth_byte_12: 1,
            byte_13: 10,
            byte_14: 5,
            word_1d_flags: 0x0400,
            word_1f_flags: 0x0100,
        }
    );

    let thors_hammer = &table.groups()[2].categories()[5].variants()[2];
    assert_eq!(
        thors_hammer.to_spawn_variant_record(),
        SpawnVariantRecord {
            word_04_count: 10,
            word_06_limit: 10,
            word_08_base: 10,
            minimum_depth_byte_12: 30,
            byte_13: 100,
            byte_14: 30,
            word_1d_flags: 0x0400,
            word_1f_flags: 0x0100,
        }
    );

    let plate_mail = &table.groups()[3].categories()[4].variants()[4];
    assert_eq!(plate_mail.effect_words_pointer_15, None);
    assert_eq!(
        plate_mail.child_group_words_pointer_19,
        Some(FarPointer::new(0x40ae, 0x064c))
    );
    assert_eq!(
        plate_mail.to_spawn_variant_record(),
        SpawnVariantRecord {
            word_04_count: 2,
            word_06_limit: 4,
            word_08_base: 2,
            minimum_depth_byte_12: 10,
            byte_13: 75,
            byte_14: 45,
            word_1d_flags: 0x0002,
            word_1f_flags: 0x0200,
        }
    );
}

#[test]
fn decodes_original_adventure_object_word_lists_and_spawn_tables() {
    let load_image = original_majik_load_image();
    let table = AdventureObjectDefinitionTable::parse_load_image(&load_image).unwrap();

    let short_sword = &table.groups()[2].categories()[0].variants()[0];
    let short_sword_effect_words =
        parse_adventure_object_word_list(&load_image, short_sword.effect_words_pointer_15.unwrap())
            .unwrap();
    assert_eq!(
        short_sword_effect_words.words(),
        &[1, 0, 2, 0, 3, 0, 4, 0, 0x13, 0, 0x0d, 0, 0]
    );
    let short_sword_child_words = parse_adventure_object_word_list(
        &load_image,
        short_sword.child_group_words_pointer_19.unwrap(),
    )
    .unwrap();
    assert_eq!(short_sword_child_words.words().len(), 70);
    assert_eq!(
        &short_sword_child_words.words()[..10],
        &[0x2e, 0, 0x24, 0x30, 0x0163, 0, 0x30, 0, 0x24, 0x0143]
    );
    assert_eq!(&short_sword_child_words.words()[68..], &[0, 0]);

    let thors_hammer = &table.groups()[2].categories()[5].variants()[2];
    let thors_hammer_effect_words = parse_adventure_object_word_list(
        &load_image,
        thors_hammer.effect_words_pointer_15.unwrap(),
    )
    .unwrap();
    assert_eq!(thors_hammer_effect_words.words(), &[3, 0, 0]);
    let thors_hammer_child_words = parse_adventure_object_word_list(
        &load_image,
        thors_hammer.child_group_words_pointer_19.unwrap(),
    )
    .unwrap();
    assert_eq!(thors_hammer_child_words.words(), &[0x98, 0x0103, 0, 0]);

    assert_eq!(
        parse_spawn_effect_table_record(&load_image, 2).unwrap(),
        SpawnEffectTableRecord {
            word_00: 0,
            word_08_count: 8,
            word_0a_limit: 5,
            word_0c_base: 8,
        }
    );
    assert_eq!(
        parse_spawn_child_definition(&load_image, 0x2e).unwrap(),
        SpawnChildDefinition {
            minimum_depth_word_06: 1,
        }
    );
    assert_eq!(
        parse_spawn_descriptor_record(&load_image, 0x2e).unwrap(),
        SpawnDescriptorRecord {
            word_00: 0x003e,
            word_02: 0x0048,
            word_04: 0x0402,
            word_06: 0x0001,
            word_08_next: 0x002f,
        }
    );
}

#[test]
fn decodes_referenced_original_adventure_object_spawn_table_spans() {
    let load_image = original_majik_load_image();
    let table = AdventureObjectDefinitionTable::parse_load_image(&load_image).unwrap();
    let referenced_tables =
        parse_referenced_adventure_object_spawn_tables(&load_image, &table).unwrap();

    assert_eq!(referenced_tables.effect_table_records.len(), 20);
    assert_eq!(referenced_tables.child_definition_records.len(), 442);
    assert_eq!(referenced_tables.descriptor_records.len(), 442);

    assert_eq!(
        referenced_tables.effect_table_records[1],
        SpawnEffectTableRecord {
            word_00: 0x002e,
            word_08_count: 8,
            word_0a_limit: 3,
            word_0c_base: 8,
        }
    );
    assert_eq!(
        referenced_tables.child_definition_records[0x2e],
        SpawnChildDefinition {
            minimum_depth_word_06: 1,
        }
    );
    assert_eq!(
        referenced_tables.descriptor_records[0x2e],
        SpawnDescriptorRecord {
            word_00: 0x003e,
            word_02: 0x0048,
            word_04: 0x0402,
            word_06: 0x0001,
            word_08_next: 0x002f,
        }
    );
}

#[test]
fn spawns_short_sword_from_original_adventure_object_tables() {
    let load_image = original_majik_load_image();
    let table = AdventureObjectDefinitionTable::parse_load_image(&load_image).unwrap();
    let weapon_group = &table.groups()[2];
    let short_sword = &weapon_group.categories()[0].variants()[0];

    let variant_rows = weapon_group
        .categories()
        .iter()
        .map(|category| {
            category
                .variants()
                .iter()
                .map(|variant| variant.to_spawn_variant_record())
                .collect::<Vec<_>>()
        })
        .collect::<Vec<_>>();
    let categories = weapon_group
        .categories()
        .iter()
        .zip(&variant_rows)
        .map(|(category, variants)| SpawnCategoryRecord {
            sentinel_byte_00: category.sentinel_byte_00,
            variants_05: variants,
            variant_limit_word_09: usize::from(category.variant_count_word_09),
        })
        .collect::<Vec<_>>();

    let short_sword_effect_words =
        parse_adventure_object_word_list(&load_image, short_sword.effect_words_pointer_15.unwrap())
            .unwrap();
    let short_sword_child_words = parse_adventure_object_word_list(
        &load_image,
        short_sword.child_group_words_pointer_19.unwrap(),
    )
    .unwrap();
    let referenced_tables =
        parse_referenced_adventure_object_spawn_tables(&load_image, &table).unwrap();

    let mut records = Vec::<SpawnedRecord>::new();
    let mut record_head = None;
    let mut children = Vec::<SpawnChildRecord>::new();
    let expected_roll_limits = [9, 3, 3, 3, 3, 3, 3, 3, 3, 20];
    let rolls = [4, 1, 1, 1, 1, 1, 1, 1, 1, 14];
    let mut roll_index = 0;

    let outcome = spawn_adventure_object_with_variant_word_lists(
        &mut records,
        &mut record_head,
        &mut children,
        &categories,
        AdventureObjectSpawnRequest {
            family_selector_arg_06: 2,
            category_index_arg_08: 0,
            variant_index_arg_0a: 0,
            depth_arg_0c: 9,
            effect_word_arg_0e: 0,
            child_group_arg_10: 0,
        },
        AdventureObjectSharedSpawnTables {
            effect_table: &referenced_tables.effect_table_records,
            child_definitions: &referenced_tables.child_definition_records,
            descriptors: &referenced_tables.descriptor_records,
        },
        |selection, variant| {
            assert_eq!(
                selection,
                SpawnTableSelection {
                    effective_depth: 9,
                    category_index: 0,
                    variant_index: 0,
                }
            );
            assert_eq!(variant, short_sword.to_spawn_variant_record());
            AdventureObjectVariantWordLists {
                effect_words: short_sword_effect_words.words(),
                child_group_words: short_sword_child_words.words(),
            }
        },
        |limit| {
            assert_eq!(limit, expected_roll_limits[roll_index]);
            let roll = rolls[roll_index];
            roll_index += 1;
            roll
        },
        |_| panic!("short sword descriptor chain should not use high-bit callbacks"),
    )
    .expect("original short sword should spawn");

    assert_eq!(roll_index, rolls.len());
    assert_eq!(
        outcome.selection,
        SpawnTableSelection {
            effective_depth: 9,
            category_index: 0,
            variant_index: 0,
        }
    );
    assert_eq!(outcome.effects.initial_effects.effect_word_index, 0);
    assert_eq!(outcome.effects.initial_effects.allocated_children, 1);
    assert_eq!(
        outcome.effects.random_effects,
        RandomSpawnEffectsResult {
            allocated_children: 0,
            jump_to_finalization: false,
            skipped_by_selector: false,
        }
    );
    assert_eq!(
        outcome.effects.descriptor_effects,
        AdventureObjectDescriptorOutcome::Allocated(SpawnDescriptorChildrenAllocationResult {
            allocated_children: 2,
            terminal_group_word_index: 1,
        })
    );

    assert_eq!(record_head, Some(0));
    assert_eq!(records.len(), 1);
    assert_eq!(records[0].depth_word_08, 9);
    assert_eq!(records[0].byte_0a, 23);
    assert_eq!(records[0].byte_0b, 5);
    assert_eq!(records[0].byte_0c, 10);
    assert_eq!(records[0].variant_index_byte_0f, 0);
    assert_eq!(records[0].flags_10, 0x0008);
    assert_eq!(records[0].category_index_byte_12, 0);
    assert_eq!(records[0].family_selector_byte_13, 2);
    assert_eq!(records[0].child_head, Some(0));

    assert_eq!(children.len(), 3);
    assert_eq!(children[0].previous, None);
    assert_eq!(children[0].next, Some(1));
    assert_eq!(children[0].word_08, SPAWN_EFFECT_CODE_WORD_LIST);
    assert_eq!(children[0].word_0a, 0);
    assert_eq!(children[0].word_0c, 0);
    assert_eq!(children[0].word_0e, 0);
    assert_eq!(children[0].word_10, 0);
    assert_eq!(children[0].word_12, 0x002e);

    assert_eq!(children[1].previous, Some(0));
    assert_eq!(children[1].next, Some(2));
    assert_eq!(children[1].word_08, 0x003e);
    assert_eq!(children[1].word_0a, 0x0048);
    assert_eq!(children[1].word_0c, 0x0001);
    assert_eq!(children[1].word_0e, 0x0402);
    assert_eq!(children[1].word_10, 0);
    assert_eq!(children[1].word_12, 0x0001);

    assert_eq!(children[2].previous, Some(1));
    assert_eq!(children[2].next, None);
    assert_eq!(children[2].word_08, 0x001c);
    assert_eq!(children[2].word_0a, 0);
    assert_eq!(children[2].word_0c, 0);
    assert_eq!(children[2].word_0e, 0x0031);
    assert_eq!(children[2].word_10, 0);
    assert_eq!(children[2].word_12, 0x0001);
}

#[test]
fn decodes_original_rumors_resource() {
    let text = fs::read_to_string(fixture("original/game/qmajik/RUMORS.H")).unwrap();
    let table = RumorTable::parse(&text).unwrap();

    assert_eq!(table.expected_count(), 135);
    assert_eq!(table.rumors().len(), 135);
    assert_eq!(table.rumors()[0], "don't eat yellow snow");
    assert_eq!(table.rumors()[1], "try throwing potions");
    assert_eq!(
        table.rumors()[134],
        "Don't tell anyone: there's nobody home in the townhouses"
    );
}

#[test]
fn splits_original_picture_records_by_known_signatures() {
    let cga_pic = fs::read(fixture("original/game/qmajik/CGAPIC")).unwrap();
    let cga_hpic = fs::read(fixture("original/game/qmajik/CGAHPIC")).unwrap();
    let ega_pic = fs::read(fixture("original/game/qmajik/EGAPIC")).unwrap();
    let vga_pic = fs::read(fixture("original/game/qmajik/VGAPIC")).unwrap();

    assert_eq!(split_pic_records(&cga_pic, 18, 16, 9).len(), 155);
    assert_eq!(split_pic_records(&cga_hpic, 36, 26, 9).len(), 70);
    assert_eq!(split_pic_records(&ega_pic, 64, 24, 16).len(), 165);
    assert_eq!(split_pic_records(&vga_pic, 92, 24, 23).len(), 167);
}

#[test]
fn parses_original_picture_mask_records_and_roundtrips() {
    let cga_pic = fs::read(fixture("original/game/qmajik/CGAPIC")).unwrap();
    let cga_hpic = fs::read(fixture("original/game/qmajik/CGAHPIC")).unwrap();
    let ega_pic = fs::read(fixture("original/game/qmajik/EGAPIC")).unwrap();
    let vga_pic = fs::read(fixture("original/game/qmajik/VGAPIC")).unwrap();

    let cga_records = parse_pic_mask_records(&cga_pic, PicMaskFormat::CGAPIC).unwrap();
    let cga_hrecords = parse_pic_mask_records(&cga_hpic, PicMaskFormat::CGAHPIC).unwrap();
    let ega_records = parse_pic_mask_records(&ega_pic, PicMaskFormat::EGAPIC).unwrap();
    let vga_records = parse_pic_mask_records(&vga_pic, PicMaskFormat::VGAPIC).unwrap();

    assert_eq!(cga_records.len(), 155);
    assert_eq!(cga_hrecords.len(), 70);
    assert_eq!(ega_records.len(), 165);
    assert_eq!(vga_records.len(), 167);

    assert_eq!(rebuild_pic_mask_records(&cga_records), cga_pic);
    assert_eq!(rebuild_pic_mask_records(&cga_hrecords), cga_hpic);
    assert_eq!(rebuild_pic_mask_records(&ega_records), ega_pic);
    assert_eq!(rebuild_pic_mask_records(&vga_records), vga_pic);

    assert!(cga_records
        .iter()
        .all(|record| record.body.len() == PicMaskFormat::CGAPIC.body_len()));
    assert!(cga_hrecords
        .iter()
        .all(|record| record.body.len() == PicMaskFormat::CGAHPIC.body_len()));
    assert!(ega_records
        .iter()
        .all(|record| record.body.len() == PicMaskFormat::EGAPIC.body_len()));
    assert!(vga_records
        .iter()
        .all(|record| record.body.len() == PicMaskFormat::VGAPIC.body_len()));

    assert_eq!(
        padding_distribution(&cga_records),
        [(0, 111), (2, 33), (4, 11)]
    );
    assert_eq!(padding_distribution(&cga_hrecords), [(0, 70)]);
    assert_eq!(
        padding_distribution(&ega_records),
        [(0, 129), (2, 28), (4, 7), (6, 1)]
    );
    assert_eq!(
        padding_distribution(&vga_records),
        [(0, 133), (2, 25), (4, 9)]
    );

    assert_eq!(special_tail_distribution(&cga_records), [(0, 155)]);
    assert_eq!(special_tail_distribution(&cga_hrecords), [(0, 70)]);
    assert_eq!(special_tail_distribution(&ega_records), [(0, 165)]);
    assert_eq!(special_tail_distribution(&vga_records), [(0, 166), (96, 1)]);
    assert_eq!(
        &vga_records.last().unwrap().special_tail[..4],
        &[24, 0, 23, 0]
    );

    assert_eq!(
        cga_hrecords[0].masks().unwrap(),
        [
            0x0030_60c0,
            0x00b0_99d9,
            0x0030_03cc,
            0x00b0_9bdd,
            0x00b0_97de,
            0x00b0_f1cc,
            0x0070_60e0,
            0x0030_60c0,
            0x0010_6080,
        ]
    );
}

#[test]
fn decodes_original_picture_mask_bitmaps() {
    let cga_pic = fs::read(fixture("original/game/qmajik/CGAPIC")).unwrap();
    let cga_hpic = fs::read(fixture("original/game/qmajik/CGAHPIC")).unwrap();
    let ega_pic = fs::read(fixture("original/game/qmajik/EGAPIC")).unwrap();
    let vga_pic = fs::read(fixture("original/game/qmajik/VGAPIC")).unwrap();

    let cga_records = parse_pic_mask_records(&cga_pic, PicMaskFormat::CGAPIC).unwrap();
    let cga_hrecords = parse_pic_mask_records(&cga_hpic, PicMaskFormat::CGAHPIC).unwrap();
    let ega_records = parse_pic_mask_records(&ega_pic, PicMaskFormat::EGAPIC).unwrap();
    let vga_records = parse_pic_mask_records(&vga_pic, PicMaskFormat::VGAPIC).unwrap();

    assert_pic_bitmap_summary(&cga_records, 18, 16, 82, 6096);
    assert_pic_bitmap_summary(&cga_hrecords, 36, 26, 336, 19540);
    assert_pic_bitmap_summary(&ega_records, 64, 24, 448, 43912);
    assert_pic_bitmap_summary(&vga_records, 92, 24, 632, 62908);

    let ega_first = ega_records[0]
        .decode_mask_bitmap(PicMaskBitOrder::LowBitTop)
        .unwrap();
    assert_eq!(ega_first.pixel(16, 0), Some(true));
    assert_eq!(ega_first.pixel(15, 0), Some(false));
    assert_eq!(ega_first.pixel(20, 0), Some(false));
    assert_eq!(ega_first.pixel(0, 7), Some(true));
}

#[test]
fn splits_original_terrain_records_by_known_signatures() {
    let cga_terr = fs::read(fixture("original/game/qmajik/CGATERR")).unwrap();
    let cga_hterr = fs::read(fixture("original/game/qmajik/CGAHTERR")).unwrap();
    let ega_terr = fs::read(fixture("original/game/qmajik/EGATERR")).unwrap();
    let vga_terr = fs::read(fixture("original/game/qmajik/VGATERR")).unwrap();

    let cga_records = split_terr_records(&cga_terr, 8, 8);
    let cga_hrecords = split_terr_records(&cga_hterr, 20, 8);
    let ega_records = split_terr_records(&ega_terr, 19, 15);
    let vga_records = split_terr_records(&vga_terr, 19, 22);

    assert_eq!(cga_records.len(), 6);
    assert_eq!(cga_hrecords.len(), 6);
    assert_eq!(ega_records.len(), 6);
    assert_eq!(vga_records.len(), 6);

    assert_eq!(
        cga_records
            .iter()
            .map(|record| record.offset)
            .collect::<Vec<_>>(),
        [0x0000, 0x002e, 0x005c, 0x008a, 0x00b8, 0x00e6]
    );
    assert_eq!(
        vga_records
            .iter()
            .map(|record| record.offset)
            .collect::<Vec<_>>(),
        [0x0000, 0x0126, 0x024c, 0x0372, 0x0498, 0x05be]
    );
}

#[test]
fn parses_original_terrain_records_and_roundtrips() {
    let cga_terr = fs::read(fixture("original/game/qmajik/CGATERR")).unwrap();
    let cga_hterr = fs::read(fixture("original/game/qmajik/CGAHTERR")).unwrap();
    let ega_terr = fs::read(fixture("original/game/qmajik/EGATERR")).unwrap();
    let vga_terr = fs::read(fixture("original/game/qmajik/VGATERR")).unwrap();

    let cga_records = parse_terr_records(&cga_terr, TerrFormat::CGATERR).unwrap();
    let cga_hrecords = parse_terr_records(&cga_hterr, TerrFormat::CGAHTERR).unwrap();
    let ega_records = parse_terr_records(&ega_terr, TerrFormat::EGATERR).unwrap();
    let vga_records = parse_terr_records(&vga_terr, TerrFormat::VGATERR).unwrap();

    assert_eq!(cga_records.len(), 6);
    assert_eq!(cga_hrecords.len(), 6);
    assert_eq!(ega_records.len(), 6);
    assert_eq!(vga_records.len(), 6);

    assert_eq!(rebuild_terr_records(&cga_records), cga_terr);
    assert_eq!(rebuild_terr_records(&cga_hrecords), cga_hterr);
    assert_eq!(rebuild_terr_records(&ega_records), ega_terr);
    assert_eq!(rebuild_terr_records(&vga_records), vga_terr);

    assert!(cga_records
        .iter()
        .all(|record| record.body.len() == TerrFormat::CGATERR.body_len));
    assert!(cga_hrecords
        .iter()
        .all(|record| record.body.len() == TerrFormat::CGAHTERR.body_len));
    assert!(ega_records
        .iter()
        .all(|record| record.body.len() == TerrFormat::EGATERR.body_len));
    assert!(vga_records
        .iter()
        .all(|record| record.body.len() == TerrFormat::VGATERR.body_len));

    assert_eq!(terr_trailer_distribution(&cga_records), [(2, 6)]);
    assert_eq!(terr_trailer_distribution(&cga_hrecords), [(0, 6)]);
    assert_eq!(terr_trailer_distribution(&ega_records), [(2, 6)]);
    assert_eq!(terr_trailer_distribution(&vga_records), [(2, 6)]);

    assert_eq!(terr_special_tail_distribution(&cga_records), [(0, 6)]);
    assert_eq!(terr_special_tail_distribution(&cga_hrecords), [(0, 6)]);
    assert_eq!(terr_special_tail_distribution(&ega_records), [(0, 6)]);
    assert_eq!(
        terr_special_tail_distribution(&vga_records),
        [(0, 5), (72, 1)]
    );

    assert_eq!(cga_records[0].trailer, &[0, 0]);
    assert_eq!(ega_records[0].trailer, &[0x9a, 0x45]);
    assert_eq!(vga_records.last().unwrap().trailer, &[0xb9, 0x08]);
    assert_eq!(
        &vga_records.last().unwrap().special_tail[..4],
        &[0x60, 0xff, 0xff, 0xf0]
    );
}

#[test]
fn decodes_original_terrain_bitmaps_by_graphics_mode() {
    let cga_terr = fs::read(fixture("original/game/qmajik/CGATERR")).unwrap();
    let cga_hterr = fs::read(fixture("original/game/qmajik/CGAHTERR")).unwrap();
    let ega_terr = fs::read(fixture("original/game/qmajik/EGATERR")).unwrap();
    let vga_terr = fs::read(fixture("original/game/qmajik/VGATERR")).unwrap();

    let cga_records = parse_terr_records(&cga_terr, TerrFormat::CGATERR).unwrap();
    let cga_hrecords = parse_terr_records(&cga_hterr, TerrFormat::CGAHTERR).unwrap();
    let ega_records = parse_terr_records(&ega_terr, TerrFormat::EGATERR).unwrap();
    let vga_records = parse_terr_records(&vga_terr, TerrFormat::VGATERR).unwrap();

    let cga_bitmaps = decode_terrain_bitmaps(&cga_records, TerrainPixelFormat::CgaColor2Bit);
    let cga_hbitmaps =
        decode_terrain_bitmaps(&cga_hrecords, TerrainPixelFormat::CgaHighResolution1Bit);
    let ega_bitmaps = decode_terrain_bitmaps(&ega_records, TerrainPixelFormat::EgaVgaPlanar4Bit);
    let vga_bitmaps = decode_terrain_bitmaps(&vga_records, TerrainPixelFormat::EgaVgaPlanar4Bit);

    // Tiles are the stored header +1 on each axis (BGI getimage convention):
    // EGATERR 20×16, VGATERR 20×23, CGATERR 9×9, CGAHTERR 21×9.
    assert_terrain_bitmap_summary(&cga_bitmaps, 9, 9, &[(0, 304), (1, 6), (2, 91), (3, 85)]);
    assert_terrain_bitmap_summary(&cga_hbitmaps, 21, 9, &[(0, 1006), (1, 128)]);
    // Planes are MSB-colour-bit first (BGI getimage), so the wall brick is red (4)
    // and the rubble is blue (1), not green (2) / dark-grey (8).
    assert_terrain_bitmap_summary(
        &ega_bitmaps,
        20,
        16,
        &[(0, 1330), (1, 102), (4, 138), (15, 350)],
    );
    assert_terrain_bitmap_summary(
        &vga_bitmaps,
        20,
        23,
        &[(0, 1834), (1, 225), (4, 160), (15, 541)],
    );

    let ega_first = &ega_bitmaps[0];
    assert_eq!(ega_first.pixel(0, 0), Some(15));
    assert_eq!(ega_first.pixel(1, 0), Some(0));
    assert_eq!(ega_first.pixel(8, 0), Some(15));
    assert_eq!(ega_first.pixel(17, 0), Some(15));
    assert_eq!(ega_first.pixel(18, 0), Some(0));
    assert_eq!(ega_first.pixel(19, 0), Some(0)); // the previously-dropped last column

    assert!(cga_records
        .iter()
        .all(|record| record.preserved_terrain_tail_len(TerrainPixelFormat::CgaColor2Bit) == 15));
    assert!(cga_hrecords.iter().all(|record| record
        .preserved_terrain_tail_len(TerrainPixelFormat::CgaHighResolution1Bit)
        == 5));
    assert!(ega_records.iter().all(|record| record
        .preserved_terrain_tail_len(TerrainPixelFormat::EgaVgaPlanar4Bit)
        == 14));
    assert_eq!(
        vga_records
            .iter()
            .map(|record| record.preserved_terrain_tail_len(TerrainPixelFormat::EgaVgaPlanar4Bit))
            .collect::<Vec<_>>(),
        [14, 14, 14, 14, 14, 86]
    );
}

#[test]
fn exports_original_resource_sheets_to_pngs() {
    let output_dir = unique_temp_dir("qmajik-resource-sheets");

    let sheets = export_original_sheets(fixture("original/game/qmajik"), &output_dir).unwrap();

    assert_eq!(
        sheets.iter().map(sheet_summary).collect::<Vec<_>>(),
        [
            ("ega-terrain.png".to_owned(), 125, 16, 6),
            ("ega-pic-masks.png".to_owned(), 1039, 274, 165),
            ("cga-terrain.png".to_owned(), 59, 9, 6),
            ("cga-pic-masks.png".to_owned(), 303, 169, 155),
            ("cga-hires-terrain.png".to_owned(), 131, 9, 6),
            ("cga-hires-pic-masks.png".to_owned(), 591, 134, 70),
            ("vga-terrain.png".to_owned(), 125, 23, 6),
            ("vga-pic-masks.png".to_owned(), 1487, 274, 167),
        ]
    );
    for sheet in &sheets {
        assert_png_ihdr(sheet);
    }

    fs::remove_dir_all(output_dir).unwrap();
}

fn padding_distribution(records: &[PicMaskRecord<'_>]) -> Vec<(usize, usize)> {
    distribution(records.iter().map(|record| record.padding.len()))
}

fn special_tail_distribution(records: &[PicMaskRecord<'_>]) -> Vec<(usize, usize)> {
    distribution(records.iter().map(|record| record.special_tail.len()))
}

fn assert_pic_bitmap_summary(
    records: &[PicMaskRecord<'_>],
    width: u16,
    height: u16,
    first_set_pixels: usize,
    total_set_pixels: usize,
) {
    let bitmaps = records
        .iter()
        .map(|record| record.decode_mask_bitmap(PicMaskBitOrder::LowBitTop))
        .collect::<Result<Vec<_>, _>>()
        .unwrap();

    assert!(bitmaps
        .iter()
        .all(|bitmap| bitmap.width == width && bitmap.height == height));
    assert!(bitmaps.iter().all(|bitmap| bitmap.count_set_pixels() > 0));
    assert_eq!(bitmaps[0].count_set_pixels(), first_set_pixels);
    assert_eq!(
        bitmaps
            .iter()
            .map(|bitmap| bitmap.count_set_pixels())
            .sum::<usize>(),
        total_set_pixels
    );
}

fn terr_trailer_distribution(records: &[TerrRecord<'_>]) -> Vec<(usize, usize)> {
    distribution(records.iter().map(|record| record.trailer.len()))
}

fn terr_special_tail_distribution(records: &[TerrRecord<'_>]) -> Vec<(usize, usize)> {
    distribution(records.iter().map(|record| record.special_tail.len()))
}

fn decode_terrain_bitmaps(
    records: &[TerrRecord<'_>],
    pixel_format: TerrainPixelFormat,
) -> Vec<TerrainTileBitmap> {
    records
        .iter()
        .map(|record| record.decode_terrain_bitmap(pixel_format))
        .collect::<Result<Vec<_>, _>>()
        .unwrap()
}

fn assert_terrain_bitmap_summary(
    bitmaps: &[TerrainTileBitmap],
    width: u16,
    height: u16,
    expected_colors: &[(u8, usize)],
) {
    assert!(bitmaps
        .iter()
        .all(|bitmap| bitmap.width == width && bitmap.height == height));
    assert!(bitmaps
        .iter()
        .any(|bitmap| bitmap.count_nonzero_pixels() > 0));
    assert_eq!(terrain_color_distribution(bitmaps), expected_colors);
}

fn terrain_color_distribution(bitmaps: &[TerrainTileBitmap]) -> Vec<(u8, usize)> {
    let mut distribution = BTreeMap::new();
    for bitmap in bitmaps {
        for color in bitmap.pixels() {
            *distribution.entry(*color).or_insert(0) += 1;
        }
    }

    distribution.into_iter().collect()
}

fn unique_temp_dir(prefix: &str) -> PathBuf {
    let suffix = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap()
        .as_nanos();
    let path = std::env::temp_dir().join(format!("{prefix}-{}-{suffix}", std::process::id()));
    fs::create_dir_all(&path).unwrap();
    path
}

fn sheet_summary(sheet: &ExportedSheet) -> (String, u32, u32, usize) {
    (
        sheet
            .path
            .file_name()
            .unwrap()
            .to_string_lossy()
            .into_owned(),
        sheet.width,
        sheet.height,
        sheet.tiles,
    )
}

fn assert_png_ihdr(sheet: &ExportedSheet) {
    let png = fs::read(&sheet.path).unwrap();

    assert_eq!(&png[..8], b"\x89PNG\r\n\x1a\n");
    assert_eq!(&png[12..16], b"IHDR");
    assert_eq!(
        u32::from_be_bytes(png[16..20].try_into().unwrap()),
        sheet.width
    );
    assert_eq!(
        u32::from_be_bytes(png[20..24].try_into().unwrap()),
        sheet.height
    );
    assert_eq!(&png[png.len() - 8..png.len() - 4], b"IEND");
}

fn distribution(lengths: impl IntoIterator<Item = usize>) -> Vec<(usize, usize)> {
    let mut distribution = BTreeMap::new();
    for length in lengths {
        *distribution.entry(length).or_insert(0) += 1;
    }

    distribution.into_iter().collect()
}
