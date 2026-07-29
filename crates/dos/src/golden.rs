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

/// The pack, from the game's own command summary at image 0x4078A:
/// "(i)nventory list". Not a guess.
pub const INVENTORY: u16 = 0x1769;

/// Through the opening screens and into a game.
pub const OPENING: [u16; 6] = [ENTER, ENTER, ENTER, 0x1F73, ENTER, ENTER];

/// Play: walk a circuit rather than a straight line, so the turn logic sees
/// each direction and the view window has to scroll both ways.
pub const PLAY: [u16; 26] = [
    LEFT, LEFT, DOWN, DOWN, RIGHT, RIGHT, UP, UP, DOWN, LEFT, UP, RIGHT, SPACE, DOWN, DOWN, DOWN,
    RIGHT, RIGHT, RIGHT, UP, UP, LEFT, DOWN, SPACE, INVENTORY, ESCAPE,
];

/// The whole session: boot, then the opening, then play.
pub fn session() -> impl Iterator<Item = Option<u16>> {
    std::iter::once(None)
        .chain(OPENING.map(Some))
        .chain(PLAY.map(Some))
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
