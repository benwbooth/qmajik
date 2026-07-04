# Porting Notes

## Graphics

- Prioritize the EGA graphics path for the Rust port. The original distribution
  includes EGA-specific picture and terrain resources (`EGAPIC`, `EGATERR`,
  `.EGA` art blobs) and the recovered strings mention EGA high-resolution mode.
- Keep CGA mode as a secondary compatibility target when practical. Treat
  `CGAPIC`, `CGAHPIC`, `CGATERR`, and `CGAHTERR` as separate mode-specific
  asset decoders/palettes rather than forcing them through an EGA-shaped API.
- Preserve graphics-mode choice in renderer-facing types, but keep gameplay
  logic mode-neutral unless oracle comparison shows a real gameplay dependency.
- Default new renderer and oracle-image work to the EGA path first. Add CGA or
  CGA high-resolution coverage when the code touches mode-specific resource
  decoding, palette selection, or original graphics-driver behavior.
- Code that selects original graphics resources should go through
  `QuickMajikGraphicsMode`: `PRIMARY_RENDERER_GRAPHICS_MODE` is EGA, while
  `EGA_FIRST_GRAPHICS_MODE_ORDER` keeps CGA color and CGA high-resolution as
  explicit compatibility modes.
- `.PIC` resources now decode to boolean sprite masks with mode-specific
  horizontal mask widths. Use `EGAPIC` masks as the first renderer feed, and
  keep final vertical orientation/palette choices behind oracle screenshot
  comparison.
- `.TERR` resources now decode to mode-specific terrain tile bitmaps. Use
  `EGATERR` row-major 4-plane tiles as the first gameplay renderer feed, while
  keeping `CGATERR` and `CGAHTERR` available through explicit CGA pixel formats.

## Audio

- Quick Majik uses DOS PC speaker sound. The Rust port should expose recovered
  sound effects as a small game-audio event stream such as tone frequency,
  duration, and silence gaps, then render that stream through the host audio
  backend.
- Do not model DOS PIT, port I/O, or segmented-memory side effects as gameplay
  APIs unless oracle comparison proves that hardware-level state changes affect
  gameplay. Keep any recovered speaker helper addresses in the decompilation
  map and comments, not in Rust symbol names.
- The recovered sound service dispatches selectors `0..=20`; all selector slots
  now have named `OriginalSoundEffect` variants and host-neutral
  `PcSpeakerEvent` plans in `qmajik::game::sound`. The event stream preserves
  fixed PIT-divisor tones, centered random-noise bursts, direct random tone
  runs, silence gaps, delay calls, and input-abort checks without exposing
  segmented-memory or port-I/O mechanics to gameplay code.
- Current known gameplay hooks: `TrapDoorNearMissOutcome::sound_selector`
  records trap-door near-miss selector `6`; successful current-player movement
  records selector `0`; and current-player occupied-actor interaction records
  attack-hit selector `1`. Melee hit attempts and current-player wall-digging
  both record selector `4`; wall-digging reaches it when a held digging tool is
  used against wall terrain. Actor advancement level-up records selector `8`;
  player death records selector `20`.
  Selector `6` maps to `OriginalSoundEffect::TrapDoorNearMiss`, a rising PC
  speaker sweep. Selector `0` maps to `OriginalSoundEffect::RollingCaveRumble`;
  selector `1` maps to `OriginalSoundEffect::LongRumbleRoll`; selector `4`
  maps to `OriginalSoundEffect::ChaoticSparkle`; selector `8` maps to
  `OriginalSoundEffect::ShortRisingSweep`; selector `20` maps to
  `OriginalSoundEffect::InterruptibleDeepPulseSequence`. Those non-trap-door
  names are recovered waveform names that now have concrete gameplay callers.
  Mapping the remaining selector names to roguelike events remains pending as
  more callers are decompiled. Host-duration calibration for the original DOS
  delay units also remains pending.
