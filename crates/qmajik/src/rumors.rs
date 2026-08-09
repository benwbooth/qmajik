//! Decoded tavern rumors from the DOS `RUMORS.H` resource.
//!
//! The shipped file stores a decimal line count followed by text encrypted
//! with the game's 58-character rotation cipher. Keeping the decoded text here
//! makes the native port's actual game data reviewable while preserving the
//! original ordering used by the one-based random roll.

/// All 135 decoded rumors, in their original file order.
///
/// Spelling, capitalization, punctuation, and the trailing space on the gold
/// remark are intentional transcriptions of the shipped data.
pub const RUMORS: &[&str] = &[
    "don't eat yellow snow",
    "try throwing potions",
    "we all need prayer",
    "feed your head",
    "some monsters are sociable",
    "don't stand next to a thief",
    "feed your friends",
    "ever talk to a wizard?",
    "question authority!",
    "try wearing a GOD'S JEWEL",
    "collect 4 GEMS",
    "collect 15 GEMS",
    "collect 50 GEMS",
    "get a TIARA",
    "jump into a lava pool",
    "don't forget your sleep resist",
    "is that item known?",
    "is that food spoiled?",
    "is that weapon rusting?",
    "you CAN control demons!",
    "you CAN control elementals!",
    "you CAN control jellys!",
    "watch your step",
    "search in corners carefully",
    "flying is fun",
    "if you dig a hole deep enough, everyone will want to jump in it",
    "garble...garble...hmmmmm...wink!",
    "blecccchhh",
    "ptui!",
    "hold your key while using it",
    "so's yer muther!",
    "ever tried Monster Alfrrredo?",
    "heal the undead!",
    "there's a full moon soon in June",
    "weave spells on gems",
    "invoke items",
    "were is the enemy?",
    "my friend says: Don't hear, he can shout you",
    "try flinging herbs",
    "what is the sound of one hand clapping?",
    "the ZEN Master hits you with a stick",
    "the monster tapdances and farts",
    "a whisper, AZATHOTH",
    "a snicker, CTHULHU",
    "ksdj ihe hbld uefli!",
    "a sdd f bert ajkoinv!",
    "FEE FIE FOE FUM!!",
    "flyyyyyy me to the mooooon",
    "read runes!",
    "always avoid aardvarks assiduously",
    "don't fear the Reaper",
    "death is like sleep, only backwords",
    "I slime, therefore I'm...",
    "Yo mama!",
    "do basilisks dream of stone sheep?",
    "getting stoned is hazardous to your health",
    "beware the Ides of March",
    "don't take wooden nickels",
    "there's a sucker born every minute",
    "watch your back",
    "a demon a day keeps the doctor away",
    "death knows no fear",
    "ever fly a carpet?",
    "bats make good diversions",
    "Ok, here's the creek! Where's that paddle?",
    "monsters hide under water",
    "save those GEMS!",
    "the servant waits while the master baits",
    "riddle me this, Batman",
    "angry Gods make poor friends",
    "Gods frown on low value sacrifices",
    "if you push something hard enough, it will fall over",
    "if you dig a hole big enough, everyone will want to jump into it",
    "it goes in, it must come out",
    "too low a level gem for the spell will explode!",
    "thieves steal from the top of your pack",
    "I'M THE MIGHTY WIZARD!",
    "I don't think we're in Kansas anymore, Toto!",
    "I know a place where dreams are born...",
    "basilisks are a stony experience",
    "put the carpet in your hand",
    "put the rod in your hand",
    "don't offend the High Daemon",
    "ever poison your weapon?",
    "gnurps for moisture",
    "anyone ever tell you that you walk with an imp?",
    "no experience for killing with poison",
    "ever cook a cockatrice?",
    "do dragons delve depending on depth of dungeon?",
    "believe everything you are told",
    "believe nothing you are told",
    "forsooth!",
    "Aye, me matey...",
    "tick....tick....tick....",
    "I mean what I say I mean",
    "if your God is happy, you can see the light",
    "Gods tend to be from angry to VERY angry",
    "don't forget to collect torches!",
    "careful with that ax, Eugene",
    "can you jump very far?",
    "do your friends pick up stuff?",
    "if the shoe fits, do you wear it?",
    "have you read '100 WAYS TO KILL A SHOPKEEPER'?",
    "does the bluebird of happiness fly up your nose?",
    "priest classes can detect the God's demeanor",
    "there can be only one God at a time in effect",
    "the Gods can heal",
    "the Gods can show the light",
    "priests can affect the Gods strongly",
    "put an Orb in your hand",
    "put an Orb in your ear",
    "that armor you have is cursed!",
    "that weapon you have is cursed!",
    "Jose? Can you see?",
    "I once found a door that looked like a wall!",
    "did you search that last room?",
    "Beware the Jabberwock!",
    "Shun the frumious Bandersnatch!",
    "Face piles of trials with smiles.",
    "jump out of webs and pits",
    "give stuff to a monster and make a friend",
    "I'd kill for gold! ",
    "No, you're my friend, I kill you for nothing",
    "No! the RED zone is for loading and unloading only",
    "have you found the palace yet?",
    "the palace is hidden in the Royal City",
    "look to the West of the Warrens",
    "the Warrens are aMAZEing",
    "have you found the townhouses yet?",
    "don't do business with the Thieves' guild",
    "Thieves hide their home in the Warrens",
    "PSSST! The townhouses are north of the Palace!",
    "The Warrens are South of the Shops",
    "Have you mapped the Royal City?",
    "Don't tell anyone: there's nobody home in the townhouses",
];

#[cfg(test)]
mod tests {
    use super::RUMORS;
    use crate::statview::decode_rumor;

    /// Preserve a mechanically checkable link to the shipped DOS data without
    /// making the native runtime parse or decode that opaque file.
    #[test]
    fn decoded_table_matches_original_rumor_resource() {
        let encoded = include_bytes!("../../../original/game/qmajik/RUMORS.H") as &'static [u8];
        let mut lines = encoded.split(|byte| *byte == b'\n');
        let declared_count = std::str::from_utf8(lines.next().expect("rumor count line"))
            .expect("ASCII rumor count")
            .trim()
            .parse::<usize>()
            .expect("decimal rumor count");

        assert_eq!(declared_count, RUMORS.len());
        for (index, (encoded_line, expected)) in lines.zip(RUMORS).enumerate() {
            let mut decoded = encoded_line
                .strip_suffix(b"\r")
                .unwrap_or(encoded_line)
                .to_vec();
            decode_rumor(&mut decoded);
            assert_eq!(
                std::str::from_utf8(&decoded).expect("decoded ASCII rumor"),
                *expected,
                "rumor {} differs from RUMORS.H",
                index + 1
            );
        }
    }
}
