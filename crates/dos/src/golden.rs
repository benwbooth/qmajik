//! The scripted session every check runs against.
//!
//! Kept in one place because three separate tools replay it, and a port
//! verified against one script and measured against another is not verified at
//! all. Widening this is how ports stop being unverified: a port the script
//! never reaches has been written and installed and nothing more.

/// Keystrokes as the BIOS delivers them: scan code in the high byte, ASCII in
/// the low.
///
/// Taken from the game's own command summary, which sits in the load image
/// around 0x4075B and lists every key it answers to: pickup, cast, inventory,
/// pack, wear, quaff, zap, eat, run, wait, operate, yell, equipment, drop,
/// throw, examine, search, bash, stairs, parley, disarm, kick, jump, name,
/// commune, weight, status. Anything below is read from there rather than
/// guessed -- a guess costs a whole verification cycle to disprove.
pub const ENTER: u16 = 0x1C0D;
pub const ESCAPE: u16 = 0x011B;
pub const SPACE: u16 = 0x3920;

/// Movement, on the roguelike keys the game uses.
pub const LEFT: u16 = 0x2368;
pub const DOWN: u16 = 0x246A;
pub const UP: u16 = 0x256B;
pub const RIGHT: u16 = 0x266C;

/// Commands, all taken from the summary rather than guessed at.
pub const INVENTORY: u16 = 0x1769;
pub const EQUIPMENT: u16 = 0x1265;
pub const STATUS: u16 = 0x1F53;
pub const WEIGHT: u16 = 0x1157;
pub const EXAMINE: u16 = 0x2D78;
pub const SEARCH: u16 = 0x1F73;
pub const WAIT: u16 = 0x342E;
pub const HELP: u16 = 0x353F;
pub const PICKUP: u16 = 0x1970;

/// The commands that only look, and so can be pressed in any order without
/// changing the game underneath. Each is followed by an escape, since the ones
/// that fill the screen wait to be dismissed and the ones that do not ignore it.
pub const LOOKING: [u16; 14] = [
    INVENTORY, ESCAPE, EQUIPMENT, ESCAPE, STATUS, ESCAPE, WEIGHT, ESCAPE, EXAMINE, ESCAPE, HELP,
    ESCAPE, SEARCH, WAIT,
];

/// Commands that change something: picking up whatever is underfoot, and a few
/// more steps afterwards so the turn that follows is exercised too.
pub const DOING: [u16; 5] = [PICKUP, DOWN, RIGHT, UP, LEFT];

/// Through the opening screens and into a game.
pub const OPENING: [u16; 6] = [ENTER, ENTER, ENTER, 0x1F73, ENTER, ENTER];

/// Play: walk a circuit rather than a straight line, so the turn logic sees
/// each direction and the view window has to scroll both ways.
pub const PLAY: [u16; 24] = [
    LEFT, LEFT, DOWN, DOWN, RIGHT, RIGHT, UP, UP, DOWN, LEFT, UP, RIGHT, SPACE, DOWN, DOWN, DOWN,
    RIGHT, RIGHT, RIGHT, UP, UP, LEFT, DOWN, SPACE,
];

/// The whole session: boot, then the opening, then play.
pub fn session() -> impl Iterator<Item = Option<u16>> {
    std::iter::once(None)
        .chain(OPENING.map(Some))
        .chain(PLAY.map(Some))
        .chain(LOOKING.map(Some))
        .chain(DOING.map(Some))
}

/// Keys the game may offer that this script never presses, listed so the gap is
/// visible rather than assumed away.
pub const NOT_EXERCISED: &[&str] = &[
    "item use, beyond opening the pack",
    "casting",
    "descending or ascending",
    "saving and restoring",
    "dying",
];
