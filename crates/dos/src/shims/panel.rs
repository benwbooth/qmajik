//! The status panel beside the view: seven lines, each an icon, a caption and
//! a value, redrawn one line at a time by seven near-identical functions.
//!
//! The captions come from the format strings themselves -- "HPS:%d", "EPS:%lu",
//! "LEV:%d", "AC:%d", "MANA:%d", "TIME:%u" -- which is also what named these
//! ports. The first line is the place: "Royal City", "City Sewers", or
//! "DunLev %d" once the game moves underground.

use crate::shims::machine::{Machine, Ref, Reg};

/// Where the panel sits: this many squares along the row axis past the view's
/// extent, with lines spaced like message lines.
const VIEW_EXTENT: u32 = 0x4_057E;
const PANEL_GAP: u32 = 0x5_194E;
const CHAR_HEIGHT: u32 = 0x5_22E9;
const STEP_ACROSS: u32 = 0x5_22CB;
const TEXT_COLOUR: u32 = 0x5_22DD;
/// The scratch string every line is formatted into.
const PANEL_TEXT_BLOCK: u32 = 0x4_F0F0;
const PANEL_TEXT: u16 = 6;
/// The format strings, as offsets in their block.
const FORMATS_BLOCK: u32 = 0x5_26A0;
const ROYAL_CITY: u16 = 0x16C;
const CITY_SEWERS: u16 = 0x177;
const DUNGEON_FORMAT: u16 = 0x183;
const HITS_FORMAT: u16 = 0x18D;
const EXPERIENCE_FORMAT: u16 = 0x194;
const LEVEL_FORMAT: u16 = 0x19C;
const ARMOUR_FORMAT: u16 = 0x1A3;
const MANA_FORMAT: u16 = 0x1A9;
const TIME_FORMAT: u16 = 0x1B1;
/// What a line leans on. The formatter is entered at its wrapper's true
/// segment split -- see the note on `FORMATTER_BLOCK` in strings.rs.
const ICON_RUN: u32 = 0x0_774E;
const MOVE_PEN: u32 = 0x0_11C6;
const DRAW_TEXT: u32 = 0x3_6F9C;
const FORMAT_BLOCK: u32 = 0x3_F4A0;
const FORMAT_OFFSET: u16 = 0x43;
const TOTAL_EFFECTS: u32 = 0x2_DFF6;
/// The fields shown: on the creature, on its kind, and two globals.
const CREATURE_KIND: u32 = 0x14;
const KIND_HITS: u32 = 0x10;
const KIND_EXPERIENCE: u32 = 0x14;
const KIND_ARMOUR_BASE: u32 = 0x1B;
const KIND_MANA: u32 = 0x13;
const CREATURE_LEVEL: u32 = 0x28;
const GAME_TIME: u32 = 0x4_068E;
const DUNGEON_LEVEL: u32 = 0x4_0690;
/// The effect kind that adjusts armour.
const ARMOUR_EFFECTS: u16 = 0x40A;
/// The two places above ground.
const IN_ROYAL_CITY: u16 = 1;
const IN_CITY_SEWERS: u16 = 2;

/// Draw a line's icon and put the pen at its text position.
fn start_line(m: &mut dyn Machine, line: u16) {
    let across = m
        .read16(m.image(VIEW_EXTENT))
        .wrapping_add(m.read16(m.image(PANEL_GAP)));
    call_at(m, ICON_RUN, &[across, line]);
    let spacing = (m.read16(m.image(CHAR_HEIGHT)) as i16 / 2 + 5) as u16;
    let x = across.wrapping_mul(m.read16(m.image(STEP_ACROSS)));
    call_at(m, MOVE_PEN, &[x, spacing.wrapping_mul(line)]);
}

/// Print a string at the pen, in the text colour.
fn print(m: &mut dyn Machine, text: Ref) {
    let colour = m.read16(m.image(TEXT_COLOUR));
    let t = text.raw();
    call_at(m, DRAW_TEXT, &[colour, t as u16, (t >> 16) as u16]);
}

/// Format values into the panel's scratch string and print it.
fn format_and_print(m: &mut dyn Machine, format: u16, values: &[u16]) {
    let dest = m.ref_within(PANEL_TEXT_BLOCK, PANEL_TEXT).raw();
    let fmt = m.ref_within(FORMATS_BLOCK, format).raw();
    let mut arguments = vec![
        dest as u16,
        (dest >> 16) as u16,
        fmt as u16,
        (fmt >> 16) as u16,
    ];
    arguments.extend_from_slice(values);
    let target = m.ref_within(FORMAT_BLOCK, FORMAT_OFFSET);
    m.call_with(target, &arguments);
    let text = m.ref_within(PANEL_TEXT_BLOCK, PANEL_TEXT);
    print(m, text);
}

fn call_at(m: &mut dyn Machine, at: u32, arguments: &[u16]) -> u16 {
    let target = m.ref_at(m.image(at));
    m.call_with(target, arguments)
}

/// The creature's kind, where most of the shown numbers live.
fn kind_of(m: &mut dyn Machine, creature: Ref) -> Ref {
    m.read_ref(m.bytes_of(creature) + CREATURE_KIND)
}

/// Original: MAJIK+0x38799 (4084:0049). Line one: where the party is.
pub fn panel_place_abi(m: &mut dyn Machine) {
    start_line(m, 1);
    match m.read16(m.image(DUNGEON_LEVEL)) {
        IN_ROYAL_CITY => {
            let label = m.ref_within(FORMATS_BLOCK, ROYAL_CITY);
            print(m, label);
        }
        IN_CITY_SEWERS => {
            let label = m.ref_within(FORMATS_BLOCK, CITY_SEWERS);
            print(m, label);
        }
        level => format_and_print(m, DUNGEON_FORMAT, &[level]),
    }
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x38883 (4084:0143). Line two: hit points.
pub fn panel_hits_abi(m: &mut dyn Machine) {
    start_line(m, 2);
    let creature = m.ref_arg(0);
    let kind = kind_of(m, creature);
    let hits = m.read16(m.bytes_of(kind) + KIND_HITS);
    format_and_print(m, HITS_FORMAT, &[hits]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x38924 (4084:01E4). Line three: experience, a long.
pub fn panel_experience_abi(m: &mut dyn Machine) {
    start_line(m, 3);
    let creature = m.ref_arg(0);
    let kind = kind_of(m, creature);
    let at = m.bytes_of(kind) + KIND_EXPERIENCE;
    let low = m.read16(at);
    let high = m.read16(at + 2);
    format_and_print(m, EXPERIENCE_FORMAT, &[low, high]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x389CC (4084:028C). Line four: character level.
pub fn panel_level_abi(m: &mut dyn Machine) {
    start_line(m, 4);
    let creature = m.ref_arg(0);
    let level = u16::from(m.read8(m.bytes_of(creature) + CREATURE_LEVEL));
    format_and_print(m, LEVEL_FORMAT, &[level]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x38A6E (4084:032E). Line five: armour class, which is the
/// kind's base run through the armour effects.
pub fn panel_armour_abi(m: &mut dyn Machine) {
    start_line(m, 5);
    let creature = m.ref_arg(0);
    let kind = kind_of(m, creature);
    let base = u16::from(m.read8(m.bytes_of(kind) + KIND_ARMOUR_BASE));
    let raw = creature.raw();
    let target = m.ref_at(m.image(TOTAL_EFFECTS));
    let armour = m.call_with(
        target,
        &[raw as u16, (raw >> 16) as u16, ARMOUR_EFFECTS, base],
    );
    format_and_print(m, ARMOUR_FORMAT, &[armour]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x38B28 (4084:03E8). Line six: mana.
pub fn panel_mana_abi(m: &mut dyn Machine) {
    start_line(m, 6);
    let creature = m.ref_arg(0);
    let kind = kind_of(m, creature);
    let mana = u16::from(m.read8(m.bytes_of(kind) + KIND_MANA));
    format_and_print(m, MANA_FORMAT, &[mana]);
    m.set_reg(Reg::Ax, 0);
}

/// Original: MAJIK+0x38BCF (4084:048F). Line seven: the game clock.
pub fn panel_time_abi(m: &mut dyn Machine) {
    start_line(m, 7);
    let time = m.read16(m.image(GAME_TIME));
    format_and_print(m, TIME_FORMAT, &[time]);
    m.set_reg(Reg::Ax, 0);
}

/// The five creature lines, as load-image offsets, in the order they are
/// refreshed.
const CREATURE_LINES: [u32; 5] = [0x3_8883, 0x3_8924, 0x3_89CC, 0x3_8A6E, 0x3_8B28];

/// Original: MAJIK+0x3874A (4084:000A), entered by far call, from 11 sites.
///
/// Refresh every panel line that depends on the creature: hits, experience,
/// level, armour and mana, in that order. The place and time lines are not
/// touched -- they change on their own schedule.
pub fn refresh_creature_panel_abi(m: &mut dyn Machine) {
    let creature = m.ref_arg(0).raw();
    for line in CREATURE_LINES {
        call_at(m, line, &[creature as u16, (creature >> 16) as u16]);
    }
    m.set_reg(Reg::Ax, 0);
}
