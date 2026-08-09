//! Native 64-bit entry point for Quik Majik Adventure.

use qmajik::gameinit::{self, GameInitState};
use qmajik::runtime::NativeRuntime;

fn main() {
    let resource_override = std::env::args_os().nth(1).map(Into::into);
    let mut runtime = NativeRuntime::new(resource_override).unwrap_or_else(|error| {
        eprintln!("cannot start the native SDL runtime: {error}");
        std::process::exit(1);
    });
    let mut state = GameInitState::default();
    runtime.link_allocator(&state);
    let _ = gameinit::main(&mut state, &mut runtime);
}
