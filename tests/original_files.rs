use std::{fs, path::Path};

use qmajik::original::{
    mz::MzInfo,
    packed::{split_pic_records, split_terr_records},
    rumors::RumorTable,
};

fn fixture(path: &str) -> String {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join(path)
        .to_string_lossy()
        .into_owned()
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
