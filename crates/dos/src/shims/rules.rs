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

/// WITHDRAWN without writing the port -- measured first, and the measurements
/// put it in [`PLAYER_TURN`]'s class one frame up. `--example probe4747`
/// reproduces every number below.
///
/// Original: MAJIK+0x4747 (0C2D:0577), entered by far call from 2 sites, 358
/// instructions. The phase turn loop: it walks the record list at 4867:013F
/// and, for every record whose phase word (+0x24) equals the argument, rolls
/// two d10s for hit-point and second-stat regeneration (clamped to the
/// maxima, with a panel redraw when the record is the player's), runs the
/// record's tag-0x3FE effects and then its tag-0x414 effects through the
/// handler table at 54B5:16D1, lets the record act -- [`PLAYER_TURN`] for the
/// player, the creature turn at MAJIK+0x55F9 for anything else, or the
/// quarry handler when state bit 4 is set -- redraws the hit-point line when
/// the player's total moved, and banks pace back into the phase word. After
/// every processed record the walk restarts from the list head, because
/// processing can unlink records.
///
/// Measured over the golden session, ports installed, seed pinned -- the
/// lockstep reference machine's exact configuration:
///
/// - 19 entries, processing 257 records over 275 head restarts and 5,257
///   plain advances; self weight 97,119 instructions.
/// - 191 dispatches through the 54B5:16D1 handler table, 106 creature turns,
///   and 3 calls into [`PLAYER_TURN`] -- every entry of the input pump in the
///   session happens *inside this function's own body*.
/// - The machine blocked for a keystroke 26 times while this function was on
///   the stack, across 2 of the 19 entries, and the driver's per-step
///   instruction budget ran out inside it on 16 steps.
///
/// A port reaching the pump through `call_with` is abandoned the moment the
/// pump blocks -- `call_far` returns early on WaitingForKey with the callee
/// still on the machine's stack -- and a port cannot block in its own body
/// either: re-entry runs the whole loop again, re-rolling every regeneration
/// die before the key is even looked at. Zero-drift lockstep is unreachable
/// by construction for the entries that contain the player's turn, which are
/// also the entries the function exists for. It stays emulated until a port
/// can suspend and resume.
pub const PHASE_TURN_LOOP: u32 = 0x0_4747;

/// WITHDRAWN without writing the port -- measured first, and the measurements
/// put it in [`PLAYER_TURN`]'s class. `--example probe1c04e` reproduces every
/// number below.
///
/// Original: MAJIK+0x1C04E (23CC:048E), entered by far call from 5 sites,
/// 4,444 walked instructions. The target picker: it answers the record's own
/// square through its two out-parameters, prompts "arrows to pick, Enter to
/// select or <esc>" (5469:0088), and then blinks a cursor over the picked
/// square -- draw, counted delay loops over 59A4:[0010] and 59A4:[0012],
/// redraw -- while polling `read_bios_key(1)` at +0x1C23B until a key is
/// waiting, reads it at +0x1C248 and dispatches it through the key table at
/// 23CC:06BF (arrows move the pick, Enter and escape leave). The chosen
/// action's cases run on through two more of its own read_key prompts
/// (+0x1D81B, a y/n; +0x1DD43, an i/a/escape) and seven dispatches into the
/// 54B5:16D1 handler table, so one call can consume several keys with
/// drawing between them.
///
/// Measured over the golden session, ports installed, seed pinned -- the
/// lockstep reference machine's exact configuration:
///
/// - 3 entries, 3 returns; each read one key (the dismissing escape) at the
///   pick dispatcher; the two inner prompts went unexercised.
/// - The machine never blocked for a key inside it -- the read is guarded by
///   the poll -- but on 3 steps, one per entry, the driver's per-step
///   instruction budget ran out mid-spin inside the blink loop, and the key
///   was seen only on the following step.
///
/// The spin is the pump problem without the block: how many blink cycles run
/// -- and so where the clock stands when the key is finally read -- is set by
/// when the driver pushes the next key, which a port cannot observe from
/// inside one call. A port that returned and was re-entered would redraw the
/// prompt and re-run the pace of the whole entry sequence, and one that
/// charged a constant would put the clock wherever the constant said rather
/// than at the budget boundary the original stops on. Zero-drift lockstep is
/// unreachable by construction; it stays emulated until a port can suspend
/// and resume.
pub const TARGET_PICKER: u32 = 0x1_C04E;
