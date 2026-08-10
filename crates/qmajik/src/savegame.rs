//! Versioned native save-game format and filesystem policy.
//!
//! The DOS executable did not expose a save command. Native Rust therefore
//! stores the complete semantic world plus the mutable state once held in
//! separate C translation-unit data segments. Immutable catalogs remain
//! embedded in the executable and are reconstructed while loading.

use std::fs;
use std::path::{Path, PathBuf};

use crate::commands::CommandState;
use crate::deitysys::DeityState;
use crate::effacts::EffectActionState;
use crate::gameinit::GameInitState;
use crate::itemcmd::ItemCommandState;
use crate::model::{GameState, Position};
use crate::statall::StatState;

/// First native save format. Increment this when a migration is required.
const SAVE_FORMAT_VERSION: u32 = 1;
const SAVE_FILE_NAME: &str = "savegame.json";

/// Complete persistent state required to resume at the exact saved turn.
#[derive(serde::Deserialize, serde::Serialize)]
pub(crate) struct SaveGame {
    format_version: u32,
    pub(crate) game: GameState,
    pub(crate) game_init: GameInitState,
    pub(crate) runtime_game_init: GameInitState,
    pub(crate) effects: EffectActionState,
    pub(crate) command: CommandState,
    pub(crate) item_command: ItemCommandState,
    pub(crate) deities: DeityState,
    pub(crate) stat: StatState,
    pub(crate) random_state: u32,
    item_name_slots: Vec<String>,
    positioned_effect_origin: Position,
}

impl SaveGame {
    /// Capture live world, translated-unit, catalog scratch, and RNG state.
    #[allow(clippy::too_many_arguments)]
    pub(crate) fn capture(
        game: &GameState,
        game_init: &GameInitState,
        runtime_game_init: &GameInitState,
        effects: &EffectActionState,
        command: &CommandState,
        item_command: &ItemCommandState,
        deities: &DeityState,
        stat: &StatState,
        random_state: u32,
    ) -> Self {
        Self {
            format_version: SAVE_FORMAT_VERSION,
            game: game.clone(),
            game_init: game_init.clone(),
            runtime_game_init: runtime_game_init.clone(),
            effects: effects.clone(),
            command: command.clone(),
            item_command: item_command.clone(),
            deities: deities.clone(),
            stat: stat.clone(),
            random_state,
            item_name_slots: game.item_catalog.name_slots.clone(),
            positioned_effect_origin: game.type_catalog.positioned_effect_origin,
        }
    }

    /// Reattach embedded immutable catalogs and their saved mutable values.
    pub(crate) fn restore_catalogs(&mut self) {
        crate::catalogs::initialize_game_catalogs(&mut self.game);
        self.game.item_catalog.name_slots = std::mem::take(&mut self.item_name_slots);
        self.game.type_catalog.positioned_effect_origin = self.positioned_effect_origin;
    }
}

/// Resolve the single native save slot.
///
/// `QMAJIK_SAVE_PATH` is intended for tests and portable launchers. Otherwise
/// the slot follows the XDG data directory convention with a conventional
/// home-directory fallback.
pub(crate) fn save_path() -> PathBuf {
    if let Some(path) = std::env::var_os("QMAJIK_SAVE_PATH") {
        return PathBuf::from(path);
    }
    if let Some(data_home) = std::env::var_os("XDG_DATA_HOME") {
        return PathBuf::from(data_home).join("qmajik").join(SAVE_FILE_NAME);
    }
    if let Some(home) = std::env::var_os("HOME") {
        return PathBuf::from(home)
            .join(".local")
            .join("share")
            .join("qmajik")
            .join(SAVE_FILE_NAME);
    }
    PathBuf::from(SAVE_FILE_NAME)
}

/// Atomically replace the native save slot after serializing a snapshot.
pub(crate) fn write(path: &Path, save: &SaveGame) -> Result<(), String> {
    let bytes = serde_json::to_vec(save).map_err(|error| format!("cannot encode save: {error}"))?;
    let parent = path
        .parent()
        .filter(|parent| !parent.as_os_str().is_empty());
    if let Some(parent) = parent {
        fs::create_dir_all(parent)
            .map_err(|error| format!("cannot create {}: {error}", parent.display()))?;
    }
    let file_name = path
        .file_name()
        .and_then(|name| name.to_str())
        .unwrap_or(SAVE_FILE_NAME);
    let temporary = path.with_file_name(format!(".{file_name}.tmp"));
    fs::write(&temporary, bytes)
        .map_err(|error| format!("cannot write {}: {error}", temporary.display()))?;
    fs::rename(&temporary, path)
        .map_err(|error| format!("cannot replace {}: {error}", path.display()))
}

/// Decode and validate the native save slot before mutating live gameplay.
pub(crate) fn read(path: &Path) -> Result<SaveGame, String> {
    let bytes =
        fs::read(path).map_err(|error| format!("cannot read {}: {error}", path.display()))?;
    let save: SaveGame =
        serde_json::from_slice(&bytes).map_err(|error| format!("invalid save file: {error}"))?;
    if save.format_version != SAVE_FORMAT_VERSION {
        return Err(format!(
            "unsupported save version {} (expected {})",
            save.format_version, SAVE_FORMAT_VERSION
        ));
    }
    Ok(save)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::model::{Difficulty, Item, ItemFlags, QuestItemRole};

    fn example_save() -> SaveGame {
        let mut game = GameState {
            difficulty: Difficulty::Original,
            dungeon_level: 12,
            game_clock: 321,
            ..GameState::default()
        };
        crate::catalogs::initialize_game_catalogs(&mut game);
        game.item_catalog.name_slots[0] = "Stormglass".to_owned();
        game.type_catalog.positioned_effect_origin = Position::new(17, 9);
        game.items.insert(Item {
            flags: ItemFlags(ItemFlags::IDENTIFIED),
            quest_role: QuestItemRole::Touchstone,
            ..Item::default()
        });
        SaveGame::capture(
            &game,
            &GameInitState::default(),
            &GameInitState::default(),
            &EffectActionState::default(),
            &CommandState::default(),
            &ItemCommandState::default(),
            &DeityState::default(),
            &StatState::default(),
            305_419_896,
        )
    }

    #[test]
    fn snapshot_round_trip_restores_semantic_and_mutable_catalog_state() {
        let encoded = serde_json::to_vec(&example_save()).expect("save should serialize");
        let mut decoded: SaveGame =
            serde_json::from_slice(&encoded).expect("save should deserialize");
        decoded.restore_catalogs();

        assert_eq!(decoded.game.difficulty, Difficulty::Original);
        assert_eq!(decoded.game.dungeon_level, 12);
        assert_eq!(decoded.game.game_clock, 321);
        assert_eq!(decoded.game.item_catalog.name_slots[0], "Stormglass");
        assert_eq!(
            decoded.game.type_catalog.positioned_effect_origin,
            Position::new(17, 9)
        );
        assert_eq!(
            decoded
                .game
                .items
                .get(crate::model::Id::from_index(0))
                .quest_role,
            QuestItemRole::Touchstone
        );
        assert_eq!(decoded.random_state, 305_419_896);
    }

    #[test]
    fn unknown_format_version_is_rejected() {
        let mut value = serde_json::to_value(example_save()).expect("save should serialize");
        value["format_version"] = serde_json::Value::from(SAVE_FORMAT_VERSION + 1);
        let path = std::env::temp_dir().join(format!(
            "qmajik-save-version-{}-{}.json",
            std::process::id(),
            std::thread::current().name().unwrap_or("test")
        ));
        fs::write(
            &path,
            serde_json::to_vec(&value).expect("value should serialize"),
        )
        .expect("temporary save should be writable");
        let error = read(&path).err().expect("newer save must be rejected");
        let _ = fs::remove_file(path);
        assert!(error.contains("unsupported save version"));
    }
}
