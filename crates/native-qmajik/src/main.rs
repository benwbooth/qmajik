//! Native 64-bit entry point for Quik Majik Adventure.

use std::path::PathBuf;

use qmajik_native::gameinit::{self, GameInitState};
use qmajik_native_app::runtime::NativeRuntime;

fn default_game_root() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../original/game/qmajik")
}

fn main() {
    let game_root = std::env::args_os()
        .nth(1)
        .map(PathBuf::from)
        .unwrap_or_else(default_game_root);
    if !game_root.is_dir() {
        eprintln!(
            "native game data directory does not exist: {}",
            game_root.display()
        );
        std::process::exit(2);
    }

    let mut runtime = NativeRuntime::new(game_root).unwrap_or_else(|error| {
        eprintln!("cannot start the native SDL runtime: {error}");
        std::process::exit(1);
    });
    let mut state = GameInitState::default();
    runtime.link_allocator(&state);
    let _ = gameinit::main(&mut state, &mut runtime);
}
