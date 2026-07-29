//! The Rust port of the original program.
//!
//! This crate depends on neither the interpreter nor the DOS layer, which is
//! what stops segmented addressing reaching game logic: the types simply are
//! not in scope. Ports take and return ordinary Rust values; the shim that
//! adapts them to the original's register and stack conventions lives with the
//! machine, not here.
//!
//! Every port carries the address of the original it replaces. The address is
//! the identity -- names are ours and can change, but the offset is a fact
//! about the binary, and the machine checks the binary's hash before installing
//! any of this.

pub mod bgi;
pub mod dos;
pub mod glyph;
pub mod machine;
pub mod map;
pub mod mapgen;
pub mod records;
pub mod rules;
pub mod speaker;
pub mod strings;
pub mod tables;
pub mod turbo_c;
pub mod video;

pub use machine::{Flag, Machine, Ref, Reg};

/// What the caller is entitled to read once the call returns.
///
/// This is deliberately narrow. Turbo C's convention leaves AX, BX, CX, DX and
/// the flags scratch, so a port that produces the right answer while leaving
/// different rubbish in them is correct, and comparing them would report
/// differences that are not defects. But narrowing is also exactly how a wrong
/// port can look right, so what gets compared is declared per function and
/// written down here rather than assumed.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Returns {
    /// A 16-bit value in AX.
    Word,
    /// A 32-bit value in DX:AX.
    Long,
    /// A truth in the carry flag.
    Carry,
    /// A truth in the zero flag.
    Zero,
    /// An ordering in carry and zero together, as `cmp` leaves them. Anything
    /// a caller may follow with `ja`, `jb` or `jae` needs this rather than
    /// [`Returns::Zero`].
    Ordering,
    /// Values in named registers, for helpers taking and returning registers
    /// rather than following the C convention.
    Regs(&'static [Reg]),
}

/// A ported function, tied to the original it replaces.
#[derive(Clone, Copy)]
pub struct PortedFunction {
    pub name: &'static str,
    /// Offset within the program's load image.
    pub image_offset: u32,
    /// Whether the original is entered by a far call, which decides how it
    /// returns and where any stack arguments sit.
    pub far: bool,
    /// Instructions the original consumes, measured by running it.
    ///
    /// Measured, not counted from the listing: a port that replaces a call
    /// chain is charged for the whole chain, since the calls inside it no
    /// longer happen. `--example shadow` reports declared against measured and
    /// says which are wrong.
    ///
    /// The machine measures time in instructions, and the game seeds its
    /// random number generator from that clock, so a port that runs instantly
    /// does not merely finish sooner -- it changes which dungeon gets
    /// generated. Charging the port what the original cost keeps the two runs
    /// comparable.
    pub instruction_cost: u64,
    /// The port itself, reading and writing the machine directly because the
    /// originals do not share one calling convention.
    pub run: fn(&mut dyn Machine),
    /// What the caller may rely on, and therefore what gets compared when the
    /// port is checked against the original.
    pub returns: Returns,
    /// Bytes of arguments the original removes on its way out, as `ret n` does.
    ///
    /// Turbo C's own helpers clean up after themselves while ordinary C
    /// functions leave it to the caller, so this is not a property of the
    /// convention but of the individual function. Getting it wrong unbalances
    /// the stack, which does not fail where the mistake is.
    pub pops: u16,
}

impl std::fmt::Debug for PortedFunction {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{} @ MAJIK+{:#07X}", self.name, self.image_offset)
    }
}

/// Every function that has been ported.
///
/// A hook cannot exist without an entry here, so a ported function cannot end
/// up unreachable -- which is exactly what happened to the previous attempt.
pub const PORTED: &[PortedFunction] = &[
    PortedFunction {
        name: "long_multiply",
        image_offset: 0x0_3F66,
        far: true,
        instruction_cost: 14,
        run: turbo_c::long_multiply_abi,
        returns: Returns::Long,
        pops: 0,
    },
    PortedFunction {
        name: "position_in_bounds",
        image_offset: 0x0_9854,
        far: true,
        instruction_cost: 17,
        run: map::position_in_bounds_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "next_random",
        image_offset: 0x3_F00E,
        far: true,
        // Includes the multiply helper it calls, which a ported rand no longer
        // reaches.
        instruction_cost: 32,
        run: turbo_c::next_random_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "compare_pointers",
        image_offset: 0x0_3F45,
        far: true,
        instruction_cost: 17,
        run: turbo_c::compare_pointers_abi,
        returns: Returns::Ordering,
        pops: 0,
    },
    PortedFunction {
        name: "text_baseline_offset",
        image_offset: 0x0_395B,
        far: false,
        instruction_cost: 6,
        run: bgi::text_baseline_offset_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx]),
        pops: 0,
    },
    PortedFunction {
        name: "text_horizontal_offset",
        image_offset: 0x0_3982,
        far: false,
        instruction_cost: 6,
        run: bgi::text_horizontal_offset_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx]),
        pops: 0,
    },
    PortedFunction {
        name: "clip_point_visible",
        image_offset: 0x0_37AD,
        far: false,
        instruction_cost: 14,
        run: bgi::clip_point_visible_abi,
        returns: Returns::Carry,
        pops: 0,
    },
    PortedFunction {
        name: "offset_by_viewport",
        image_offset: 0x0_25AC,
        far: false,
        instruction_cost: 3,
        run: bgi::offset_by_viewport_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx]),
        pops: 0,
    },
    PortedFunction {
        name: "driver_vector_noop",
        image_offset: 0x0_24F7,
        far: false,
        instruction_cost: 1,
        run: bgi::driver_vector_noop_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "set_draw_colour",
        image_offset: 0x0_2704,
        far: false,
        instruction_cost: 2,
        run: bgi::set_draw_colour_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "set_fill_setting",
        image_offset: 0x0_2713,
        far: false,
        instruction_cost: 4,
        run: bgi::set_fill_setting_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "set_line_style",
        image_offset: 0x0_2744,
        far: false,
        instruction_cost: 4,
        run: bgi::set_line_style_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "set_clip_rectangle",
        image_offset: 0x0_254D,
        far: false,
        instruction_cost: 5,
        run: bgi::set_clip_rectangle_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "set_text_metrics",
        image_offset: 0x0_382A,
        far: false,
        instruction_cost: 3,
        run: bgi::set_text_metrics_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "advance_scaled_x",
        image_offset: 0x0_373E,
        far: false,
        instruction_cost: 5,
        run: bgi::advance_scaled_x_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Dx]),
        pops: 0,
    },
    PortedFunction {
        name: "advance_scaled_y",
        image_offset: 0x0_374F,
        far: false,
        instruction_cost: 5,
        run: bgi::advance_scaled_y_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Dx]),
        pops: 0,
    },
    PortedFunction {
        name: "clear_low_byte_and_carry",
        image_offset: 0x0_23C1,
        far: false,
        instruction_cost: 2,
        run: video::clear_low_byte_and_carry_abi,
        returns: Returns::Ordering,
        pops: 0,
    },
    PortedFunction {
        name: "swap_current_point",
        image_offset: 0x0_3729,
        far: false,
        instruction_cost: 7,
        run: bgi::swap_current_point_abi,
        returns: Returns::Regs(&[Reg::Ax]),
        pops: 0,
    },
    PortedFunction {
        name: "classify_video_mode",
        image_offset: 0x0_2391,
        far: false,
        instruction_cost: 6,
        run: video::classify_video_mode_abi,
        returns: Returns::Ordering,
        pops: 0,
    },
    PortedFunction {
        name: "stop_sound",
        image_offset: 0x3_F498,
        far: true,
        instruction_cost: 8,
        run: speaker::stop_sound_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "seed_random",
        image_offset: 0x3_EFF6,
        far: true,
        instruction_cost: 12,
        run: turbo_c::seed_random_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "take_pending_word",
        image_offset: 0x0_04CD,
        far: true,
        instruction_cost: 10,
        run: turbo_c::take_pending_word_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "pending_word_source",
        image_offset: 0x0_0FAE,
        far: true,
        instruction_cost: 9,
        run: turbo_c::pending_word_source_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "lookup_text_size",
        image_offset: 0x0_38DF,
        far: false,
        instruction_cost: 9,
        run: bgi::lookup_text_size_abi,
        returns: Returns::Regs(&[Reg::Bx, Reg::Cx]),
        pops: 0,
    },
    PortedFunction {
        name: "scale_span_to_pixels",
        image_offset: 0x0_3AC1,
        far: false,
        instruction_cost: 12,
        run: bgi::scale_span_to_pixels_abi,
        returns: Returns::Regs(&[Reg::Ax]),
        pops: 0,
    },
    PortedFunction {
        name: "long_remainder",
        image_offset: 0x0_411D,
        far: true,
        instruction_cost: 70,
        run: turbo_c::long_remainder_abi,
        returns: Returns::Long,
        // Turbo C's helper removes both 32-bit arguments itself.
        pops: 8,
    },
    PortedFunction {
        name: "mark_grid_entry",
        image_offset: 0x0_B980,
        far: true,
        instruction_cost: 22,
        run: map::mark_grid_entry_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "difficulty_at_position",
        image_offset: 0x2_3760,
        far: true,
        instruction_cost: 53,
        run: records::difficulty_at_position_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "matching_cell_near_step",
        image_offset: 0x0_C5B3,
        far: true,
        instruction_cost: 173,
        run: map::matching_cell_near_step_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "roll_die",
        image_offset: 0x0_7A53,
        far: true,
        instruction_cost: 82,
        run: rules::roll_die_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "start_sound",
        image_offset: 0x3_F465,
        far: true,
        instruction_cost: 26,
        run: speaker::start_sound_abi,
        returns: Returns::Regs(&[]),
        pops: 0,
    },
    PortedFunction {
        name: "within_view",
        image_offset: 0x0_5C03,
        far: true,
        instruction_cost: 25,
        run: map::within_view_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "find_record_by_kind",
        image_offset: 0x0_6818,
        far: true,
        instruction_cost: 48,
        run: records::find_record_by_kind_abi,
        returns: Returns::Long,
        pops: 0,
    },
    PortedFunction {
        name: "find_record_by_tag",
        image_offset: 0x0_6863,
        far: true,
        instruction_cost: 42,
        run: records::find_record_by_tag_abi,
        returns: Returns::Long,
        pops: 0,
    },
    PortedFunction {
        name: "append_record",
        image_offset: 0x0_EE1B,
        far: true,
        instruction_cost: 51,
        run: records::append_record_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "count_entries_within_rank",
        image_offset: 0x0_E22D,
        far: true,
        instruction_cost: 67,
        run: tables::count_entries_within_rank_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "count_paired_entries",
        image_offset: 0x0_E259,
        far: true,
        instruction_cost: 53,
        run: tables::count_paired_entries_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "count_table_entries",
        image_offset: 0x0_E2AB,
        far: true,
        instruction_cost: 111,
        run: tables::count_table_entries_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "count_groups_within_rank",
        image_offset: 0x0_E2E3,
        far: true,
        instruction_cost: 379,
        run: tables::count_groups_within_rank_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "position_of_group",
        image_offset: 0x0_E35D,
        far: true,
        instruction_cost: 170,
        run: tables::position_of_group_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "advance_pointer",
        image_offset: 0x0_3EEA,
        far: true,
        instruction_cost: 14,
        run: turbo_c::advance_pointer_abi,
        returns: Returns::Long,
        pops: 0,
    },
    PortedFunction {
        name: "set_record_state",
        image_offset: 0x3_3709,
        far: true,
        instruction_cost: 18,
        run: records::set_record_state_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "insert_record_after",
        image_offset: 0x2_1CFB,
        far: true,
        instruction_cost: 34,
        run: records::insert_record_after_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "count_kind_entries_within_rank",
        image_offset: 0x0_FA7F,
        far: true,
        instruction_cost: 116,
        run: tables::count_kind_entries_within_rank_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "free_record_list",
        image_offset: 0x3_3F57,
        far: true,
        instruction_cost: 45,
        run: records::free_record_list_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "clear_bytes",
        image_offset: 0x0_D5D1,
        far: true,
        instruction_cost: 255,
        run: tables::clear_bytes_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "reclaim_free_records",
        image_offset: 0x3_4233,
        far: true,
        instruction_cost: 26,
        run: records::reclaim_free_records_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "flanked_on_an_axis",
        image_offset: 0x0_7E2E,
        far: true,
        instruction_cost: 60,
        run: map::flanked_on_an_axis_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "reclaim_second_list",
        image_offset: 0x3_3FDB,
        far: true,
        instruction_cost: 20,
        run: records::reclaim_second_list_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "reclaim_third_list",
        image_offset: 0x3_4107,
        far: true,
        instruction_cost: 30,
        run: records::reclaim_third_list_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "concatenate",
        image_offset: 0x1_D08A,
        far: true,
        instruction_cost: 68,
        run: strings::concatenate_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "string_length",
        image_offset: 0x1_D0CA,
        far: true,
        instruction_cost: 168,
        run: strings::string_length_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "strings_differ",
        image_offset: 0x1_D0EB,
        far: true,
        instruction_cost: 27,
        run: strings::strings_differ_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "prepare_record",
        image_offset: 0x0_7AB3,
        far: true,
        instruction_cost: 24,
        run: records::prepare_record_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "record_within_view",
        image_offset: 0x0_5BB1,
        far: true,
        instruction_cost: 32,
        run: map::record_within_view_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "clamp_percentage",
        image_offset: 0x2_0B97,
        far: true,
        instruction_cost: 24,
        run: rules::clamp_percentage_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "copy_string",
        image_offset: 0x1_D058,
        far: true,
        instruction_cost: 87,
        run: strings::copy_string_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "clamp_to_fifty",
        image_offset: 0x2_0BC4,
        far: true,
        instruction_cost: 24,
        run: rules::clamp_to_fifty_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "hold_record",
        image_offset: 0x0_6923,
        far: true,
        instruction_cost: 30,
        run: records::hold_record_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "roll_dice_pool",
        image_offset: 0x0_5923,
        far: true,
        instruction_cost: 978,
        run: rules::roll_dice_pool_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "offset_two_by_viewport",
        image_offset: 0x0_25BE,
        far: false,
        instruction_cost: 13,
        run: bgi::offset_two_by_viewport_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx, Reg::Cx, Reg::Dx]),
        pops: 0,
    },
    PortedFunction {
        name: "free_owner_list",
        image_offset: 0x3_3EAE,
        far: true,
        instruction_cost: 194,
        run: records::free_owner_list_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "clear_position_records",
        image_offset: 0x0_C382,
        far: true,
        instruction_cost: 277,
        run: records::clear_position_records_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "set_position_kind",
        image_offset: 0x0_BA4E,
        far: true,
        instruction_cost: 51,
        run: records::set_position_kind_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "reset_position",
        image_offset: 0x0_B9B3,
        far: true,
        instruction_cost: 63,
        run: records::reset_position_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "position_is_free",
        image_offset: 0x0_CABA,
        far: true,
        instruction_cost: 58,
        run: records::position_is_free_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "position_has_no_blocker",
        image_offset: 0x0_CC06,
        far: true,
        instruction_cost: 74,
        run: records::position_has_no_blocker_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "set_current_position",
        image_offset: 0x0_255D,
        far: false,
        instruction_cost: 7,
        run: bgi::set_current_position_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx]),
        pops: 0,
    },
    PortedFunction {
        name: "reset_clip_to_screen",
        image_offset: 0x0_2541,
        far: false,
        instruction_cost: 9,
        run: bgi::reset_clip_to_screen_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx, Reg::Cx, Reg::Dx]),
        pops: 0,
    },
    PortedFunction {
        name: "offset_second_by_viewport",
        image_offset: 0x0_25C1,
        far: false,
        instruction_cost: 9,
        run: bgi::offset_second_by_viewport_abi,
        returns: Returns::Regs(&[Reg::Ax, Reg::Bx, Reg::Cx, Reg::Dx]),
        pops: 0,
    },
    PortedFunction {
        name: "write_standard_error",
        image_offset: 0x0_01A2,
        far: false,
        instruction_cost: 4,
        run: dos::write_standard_error_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "close_data_file",
        image_offset: 0x0_02B3,
        far: false,
        instruction_cost: 4,
        run: dos::close_data_file_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "key_waiting",
        image_offset: 0x3_EF16,
        far: true,
        instruction_cost: 8,
        run: dos::key_waiting_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "remember_marked_block",
        image_offset: 0x0_3AB2,
        far: false,
        instruction_cost: 6,
        run: bgi::remember_marked_block_abi,
        returns: Returns::Regs(&[Reg::Si]),
        pops: 0,
    },
    PortedFunction {
        name: "number_to_string",
        image_offset: 0x3_D8AC,
        far: true,
        instruction_cost: 73,
        run: turbo_c::number_to_string_abi,
        returns: Returns::Long,
        // The helper removes all seven of its argument words itself.
        pops: 14,
    },
    PortedFunction {
        name: "carve_room",
        image_offset: 0x0_869B,
        far: true,
        instruction_cost: 10485,
        run: mapgen::carve_room_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "read_bios_key",
        image_offset: 0x3_FDEF,
        far: true,
        instruction_cost: 37,
        run: dos::read_bios_key_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "read_key",
        image_offset: 0x0_72E4,
        far: true,
        instruction_cost: 65,
        run: dos::read_key_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "collect_eligible_records",
        image_offset: 0x1_1D39,
        far: true,
        instruction_cost: 231,
        run: tables::collect_eligible_records_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "band_of_five",
        image_offset: 0x1_170E,
        far: true,
        instruction_cost: 50,
        run: rules::band_of_five_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "glyph_at",
        image_offset: 0x0_DEFF,
        far: true,
        instruction_cost: 152,
        run: glyph::glyph_at_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "dig_corridor",
        image_offset: 0x0_8BCA,
        far: true,
        instruction_cost: 3302,
        run: mapgen::dig_corridor_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "current_table_entry",
        image_offset: 0x0_123F,
        far: true,
        instruction_cost: 12,
        run: turbo_c::current_table_entry_abi,
        returns: Returns::Long,
        pops: 0,
    },
    PortedFunction {
        name: "blank_screen",
        image_offset: 0x0_565B,
        far: true,
        instruction_cost: 105717,
        run: map::blank_screen_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "string_end",
        image_offset: 0x0_025A,
        far: false,
        instruction_cost: 16,
        run: strings::string_end_abi,
        returns: Returns::Long,
        pops: 4,
    },
    PortedFunction {
        name: "read_state_first",
        image_offset: 0x0_120B,
        far: true,
        instruction_cost: 6,
        run: turbo_c::read_state_first_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "read_state_second",
        image_offset: 0x0_1216,
        far: true,
        instruction_cost: 6,
        run: turbo_c::read_state_second_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "copy_bytes",
        image_offset: 0x0_41B7,
        far: true,
        instruction_cost: 17,
        run: turbo_c::copy_bytes_abi,
        returns: Returns::Regs(&[Reg::Cx]),
        pops: 8,
    },
    PortedFunction {
        name: "centred_roll",
        image_offset: 0x0_7A8D,
        far: true,
        instruction_cost: 103,
        run: rules::centred_roll_abi,
        returns: Returns::Word,
        pops: 0,
    },
    PortedFunction {
        name: "display_is_supported",
        image_offset: 0x0_23A0,
        far: false,
        instruction_cost: 10,
        run: video::display_is_supported_abi,
        returns: Returns::Carry,
        pops: 0,
    },
    PortedFunction {
        name: "display_is_old",
        image_offset: 0x0_2333,
        far: false,
        instruction_cost: 13,
        run: video::display_is_old_abi,
        returns: Returns::Carry,
        pops: 0,
    },
    PortedFunction {
        name: "copy_string_returning_end",
        image_offset: 0x0_01F7,
        far: false,
        instruction_cost: 26,
        run: strings::copy_string_returning_end_abi,
        returns: Returns::Long,
        pops: 8,
    },
    PortedFunction {
        name: "compare_bytes",
        image_offset: 0x0_0216,
        far: false,
        instruction_cost: 18,
        run: strings::compare_bytes_abi,
        returns: Returns::Word,
        pops: 10,
    },
];
