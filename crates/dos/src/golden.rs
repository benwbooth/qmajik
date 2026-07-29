//! The scripted session every check runs against.
//!
//! Kept in one place because three separate tools replay it, and a port
//! verified against one script and measured against another is not verified at
//! all. Widening this is how ports stop being unverified: a port the script
//! never reaches has been written and installed and nothing more.

/// Keystrokes as the BIOS delivers them: scan code in the high byte, ASCII in
/// the low.
pub const ENTER: u16 = 0x1C0D;
pub const ESCAPE: u16 = 0x011B;
pub const SPACE: u16 = 0x3920;

/// Movement, on the roguelike keys the game uses.
pub const LEFT: u16 = 0x2368;
pub const DOWN: u16 = 0x246A;
pub const UP: u16 = 0x256B;
pub const RIGHT: u16 = 0x266C;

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
}

/// Keys the game may offer that this script never presses, listed so the gap is
/// visible rather than assumed away.
pub const NOT_EXERCISED: &[&str] = &[
    "inventory and item use",
    "casting",
    "descending or ascending",
    "saving and restoring",
    "dying",
];
