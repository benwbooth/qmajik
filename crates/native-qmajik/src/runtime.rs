//! Composition of the translated game units with the native SDL backend.
//!
//! Gameplay remains in the file-for-file modules of `qmajik-native`; this
//! type owns the former translation-unit globals and routes every recovered
//! cross-unit call to its semantic Rust implementation.

use std::path::PathBuf;
use std::time::{SystemTime, UNIX_EPOCH};

use qmajik_native::commands::CommandState;
use qmajik_native::deitysys::DeityState;
use qmajik_native::display::{self, DisplayBackend, DisplayState};
use qmajik_native::effacts::EffectActionState;
use qmajik_native::gameinit::GameInitState;
use qmajik_native::itemcmd::ItemCommandState;
use qmajik_native::platform::{
    KeyCode, KeyInput, MessageSink, RandomSource, SoundEffect, SoundSink,
};

use crate::backend::NativeBackend;

/// The one native process state. The allocator handles embedded in the
/// translated unit states are linked to the same canonical allocator before
/// gameplay starts, mirroring the DOS executable's single set of pool globals.
pub struct NativeRuntime {
    pub backend: NativeBackend,
    pub display: DisplayState,
    pub effects: EffectActionState,
    pub command: CommandState,
    pub item_command: ItemCommandState,
    pub deities: DeityState,
}

impl NativeRuntime {
    pub fn new(game_root: PathBuf) -> Result<Self, String> {
        Ok(Self {
            backend: NativeBackend::new(game_root)?,
            display: DisplayState::default(),
            effects: EffectActionState::default(),
            command: CommandState::default(),
            item_command: ItemCommandState::default(),
            deities: DeityState::default(),
        })
    }

    pub fn link_allocator(&mut self, state: &GameInitState) {
        let allocator = state.map.stat.fight.item.command.pool.clone();
        self.effects.pool = allocator.clone();
        self.command.pool = allocator;
    }

    pub fn seed_random_from_system_clock(&mut self) {
        let elapsed = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap_or_default();
        let hundredths = elapsed.as_millis() / 10;
        let seed = (hundredths as u32) ^ (hundredths >> 32) as u32;
        self.backend.seed_random(seed);
    }
}

impl RandomSource for NativeRuntime {
    fn random_below(&mut self, upper: i16) -> i16 {
        assert!(upper > 0, "random upper bound must be positive");
        i16::try_from(u32::from(self.backend.random_u16()) % upper as u32 + 1)
            .expect("a positive i16 random bound produces an i16 result")
    }
}

impl MessageSink for NativeRuntime {
    fn write_message_line(&mut self, text: &str) {
        self.backend.write_message_line(text);
    }
}

impl KeyInput for NativeRuntime {
    fn read_key_code(&mut self) -> KeyCode {
        self.backend.read_key_code()
    }
}

impl SoundSink for NativeRuntime {
    fn play_sound_effect(&mut self, effect: SoundEffect) {
        display::play_sound_effect(&self.display, &mut self.backend, effect);
    }
}
