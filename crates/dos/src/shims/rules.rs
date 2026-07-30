//! The game's own rules.

use crate::shims::machine::{signed, Machine, Reg};

/// Where the thing being measured hangs off its holder, and the two numbers
/// that describe it.
const HOLDER_MEASURED: u32 = 0x14;
const MEASURED_MAXIMUM: u32 = 0xE;
const MEASURED_CURRENT: u32 = 0x10;
/// How many bands the range is cut into.
const BANDS: i16 = 5;
use crate::shims::turbo_c::draw_random;

/// Original: MAJIK+0x05923 (0C2D:1753), entered by far call, 139 times from 12
/// sites.
///
/// Roll a pool of dice and add a base: the game's whole notion of a random
/// quantity, written the way a rulebook writes one.
///
/// A die of no faces returns the base *without rolling at all* -- not even
/// once, and without disturbing the generator. That is a stronger statement
/// than [`roll_die`]'s own guard, which still answers one per roll: here the
/// loop is skipped entirely, so a pool of five no-faced dice adds nothing
/// rather than five.
///
/// A count of zero or less also rolls nothing, because the count is signed and
/// tested before the first roll.
pub fn roll_dice_pool_abi(m: &mut dyn Machine) {
    let base = signed(m.arg16(0));
    let count = signed(m.arg16(1));
    let faces = signed(m.arg16(2));

    if faces == 0 {
        m.set_reg(Reg::Ax, base as u16);
        return;
    }

    let mut total = base;
    for _ in 0..count.max(0) {
        let (_, drawn) = draw_random(m);
        total = total.wrapping_add(port::dice::roll_die(signed(drawn), faces));
    }
    m.set_reg(Reg::Ax, total as u16);
}

pub fn roll_die_abi(m: &mut dyn Machine) {
    let faces = signed(m.arg16(0));
    if faces == 0 {
        // Deliberately before the draw: the original returns here without
        // touching the generator.
        m.set_reg(Reg::Ax, 1);
        return;
    }
    let (_, drawn) = draw_random(m);
    m.set_reg(Reg::Ax, port::dice::roll_die(signed(drawn), faces) as u16);
}

/// The largest value each clamp allows through.
///
/// Four of these exist, differing only in the ceiling, and each is written out
/// in full in the original. Two stop one below a round number -- ninety-nine
/// and forty-nine -- so neither can reach the total it is a fraction of. The
/// other two stop at particular sizes rather than near round ones.
const LARGEST_PERCENTAGE: i16 = 99;
const LARGEST_LEVEL_STEP: i16 = 49;
const LARGEST_SMALL_INDEX: i16 = 0x22;
const LARGEST_WIDE_INDEX: i16 = 0x4C;

/// The shared body: nought at the bottom, the given ceiling at the top.
///
/// The comparisons are signed, so a negative becomes nought rather than a very
/// large positive -- which is the only thing that makes these clamps and not
/// masks.
fn clamp_to(m: &mut dyn Machine, ceiling: i16) {
    let clamped = port::dice::clamp_to(signed(m.arg16(0)), ceiling);
    m.set_reg(Reg::Ax, clamped as u16);
}

/// Original: MAJIK+0x20B97 (25F8:2D17), entered by far call, 4 times from 3
/// sites.
///
/// Clamp a value into nought to ninety-nine.
///
/// The upper bound is ninety-nine rather than a hundred, so nothing that goes
/// through here can ever reach certainty -- whatever it measures always leaves
/// at least one chance in a hundred the other way.

pub fn clamp_percentage_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_PERCENTAGE);
}

/// Original: MAJIK+0x20BC4 (25F8:2D44), entered by far call, 4 times from 5
/// sites.
///
/// The same clamp against a different ceiling, one below fifty.
pub fn clamp_to_fifty_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_LEVEL_STEP);
}

/// Original: MAJIK+0x056B0 (0C2D:14E0), entered by far call, from 4 sites.
pub fn clamp_small_index_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_SMALL_INDEX);
}

/// Original: MAJIK+0x056DD (0C2D:150D), entered by far call, from 3 sites.
pub fn clamp_wide_index_abi(m: &mut dyn Machine) {
    clamp_to(m, LARGEST_WIDE_INDEX);
}

pub fn band_of_five_abi(m: &mut dyn Machine) {
    let holder = m.ref_arg(0);
    let measured = m.read_ref(m.bytes_of(holder) + HOLDER_MEASURED);
    let at = m.bytes_of(measured);
    let band = port::dice::band_of_five(
        signed(m.read16(at + MEASURED_MAXIMUM)),
        signed(m.read16(at + MEASURED_CURRENT)),
    );
    m.set_reg(Reg::Ax, band);
}

/// Original: MAJIK+0x07A8D (0F5E:05AD), entered by far call.
///
/// A roll centred on a value: the base, plus a roll of the spread, less half
/// the spread.
///
/// The halving is truncating and the roll is one-based, so the result leans
/// *upward* of the base by half a point on an even spread -- a spread of four
/// gives base minus one to base plus two, not a symmetric range. Correcting
/// that would shift every value the game derives this way.

pub fn centred_roll_abi(m: &mut dyn Machine) {
    let base = signed(m.arg16(0));
    let spread = signed(m.arg16(1));
    let drawn = if spread == 0 {
        0
    } else {
        let (_, value) = draw_random(m);
        signed(value)
    };
    m.set_reg(
        Reg::Ax,
        port::dice::centred_roll(base, spread, drawn) as u16,
    );
}

/// WITHDRAWN without writing the port -- measured first, and the measurements
/// rule it out under the current harness. `--example probe5e06` reproduces
/// every number below.
///
/// Original: MAJIK+0x5E06 (0C2D:1C36), entered by far call from the one site
/// at MAJIK+0x49D4 -- the record-turn loop, on the branch it takes only for
/// the player. It is the player's whole turn at the keyboard: a pace check
/// with a y/n prompt, a status redraw, then a loop that blinks the cursor
/// over the player (MAJIK+0x5F34..0x6059 -- two counted delay loops of
/// 0x59A4:[0x10] and 0x59A4:[0x12] iterations, both 2000 in the golden
/// session), polls key availability (read_bios_key(1) at MAJIK+0x605E),
/// reads the key (read_key at MAJIK+0x606B), and dispatches it through a
/// 54-entry switch until a command consumes the turn. The switch's keys live
/// at 0C2D:1EB9 and its targets at 0C2D:1F25; the table disasm.py prints for
/// this function is wrong -- it resolves `jmp cs:[bx+0x6c]` as though BX
/// were zero and takes the entry count from an unrelated compare, so the
/// listing past MAJIK+0x6085 is another region entirely. The real cases run
/// MAJIK+0x6161..0x6666.
///
/// Measured over the golden session, ports installed, seed pinned -- the
/// lockstep reference machine's exact configuration:
///
/// - 3 entries; the first activation lives from key step 9 to key step 44,
///   reads 15 keys at its own read site, and runs 41 blink cycles.
/// - Self weight 992,160 instructions, of which 988,387 -- 99.6% -- are the
///   blink-and-poll loop. The weight this function was chosen for *is* the
///   between-key spin, not game logic; its heavy callees (visit_sight_ring,
///   redraw_moved_view, scroll_view_after_step, record_within_view, the
///   panel family, read_key itself) are already ported.
/// - On nine key steps the driver's 1,000,000-instruction budget ran out
///   inside this function's own body, mid-spin; on three of those the flow
///   was ten blink cycles, budget expiry, and the key -- pushed only when
///   `run` returned -- read on the next step. The instruction count at which
///   the key is seen is therefore a function of the harness's budget
///   boundary, which no port can observe: a port that spun inside `run_port`
///   would deadlock the driver (the next key is pushed only between runs),
///   and one that blocked with `take_key` would stop at a different count
///   than the reference's budget-fill. Zero-drift lockstep is unreachable by
///   construction, not by effort.
/// - On twenty-two further key steps the machine sat blocked in read_key
///   called from an *emulated handler this function had dispatched into*
///   (image +0x17B7E swallows the movement keys for twenty steps straight;
///   the help screen blocks in read_key_and_echo from +0x5D8C). A port
///   reaching such a handler through `call_with` is abandoned mid-callee the
///   moment it blocks -- `call_far` returns early on WaitingForKey with the
///   callee still on the machine's stack -- and the port cannot block in its
///   own body either: re-entry runs the whole function again, rolling the
///   entry pace die and re-running the pace bookkeeping a second time.
///
/// This is the input pump, and it is the pump analogue of trap 5's tone
/// sequencers: a function that waits for keys mid-body, or dispatches into
/// ones that do, stays emulated until a port can suspend and resume. Nothing
/// smaller inside it is separately hookable -- the spin is inline code, not a
/// callee.
pub const PLAYER_TURN: u32 = 0x0_5E06;
