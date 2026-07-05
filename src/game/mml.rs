//! BASIC `PLAY`-statement (MML) music emulation + a square-wave synth, ported from
//! the sibling `castleadv` project (which decodes CASTLE.EXE's `PLAY` strings the
//! same way). MAJIK's own title audio is algorithmic PC-speaker effects rather than
//! MML, but the note-based synth here gives us explicit, exact note durations — so
//! the intro tune plays at the right tempo instead of guessing the original's
//! CPU-speed calibration. [`synth`] renders `(freq_hz, dur_seconds)` note lists to
//! signed-16 mono samples; [`parse_mml`] turns MML strings into such a list.

/// Output sample rate (mono), matching the rest of the audio pipeline.
pub const SAMPLE_RATE: u32 = 22_050;
const AMPLITUDE: i16 = 8_000;

/// Render `(frequency Hz, duration s)` tones (freq `<= 0` = rest) into signed-16
/// mono square-wave samples, like a PC speaker, with a short click-avoiding fade.
pub fn synth(notes: &[(f32, f32)]) -> Vec<i16> {
    let mut pcm = Vec::new();
    for &(freq, dur) in notes {
        let samples = (dur * SAMPLE_RATE as f32) as usize;
        for n in 0..samples {
            let s = if freq <= 0.0 {
                0
            } else {
                let phase = (n as f32 * freq / SAMPLE_RATE as f32).fract();
                let amp = if phase < 0.5 { AMPLITUDE } else { -AMPLITUDE };
                let fade = (n.min(samples.saturating_sub(n)) as f32 / 128.0).min(1.0);
                (amp as f32 * fade) as i16
            };
            pcm.push(s);
        }
    }
    pcm
}

/// Parse a list of MML (BASIC `PLAY`) phrases into `(freq, dur)` notes. Supports
/// `T`empo, `O`ctave, `<`/`>`, note `L`ength, notes `A`-`G` with `#`/`+`/`-` and
/// dotted `.`, `P`/`R` rests, and `M`S/`M`L staccato/legato.
pub fn parse_mml(parts: &[&str]) -> Vec<(f32, f32)> {
    let mut notes = Vec::new();
    let mut octave: i32 = 4;
    let mut default_len: u32 = 4;
    let mut tempo: u32 = 120;
    let mut staccato = 1.0f32;

    let semitone = |c: char| match c {
        'C' => 0,
        'D' => 2,
        'E' => 4,
        'F' => 5,
        'G' => 7,
        'A' => 9,
        'B' => 11,
        _ => 0,
    };
    let note_dur = |len: u32, tempo: u32| (4.0 / len as f32) * (60.0 / tempo as f32);

    for part in parts {
        let up: Vec<char> = part.to_uppercase().chars().collect();
        let mut i = 0;
        while i < up.len() {
            let c = up[i];
            i += 1;
            match c {
                ' ' => {}
                'M' => {
                    if i < up.len() {
                        staccato = match up[i] {
                            'S' => 0.6,
                            'L' => 1.0,
                            _ => staccato,
                        };
                        i += 1;
                    }
                }
                'T' | 'O' | 'L' => {
                    let mut n = 0u32;
                    let mut any = false;
                    while i < up.len() && up[i].is_ascii_digit() {
                        n = n * 10 + up[i].to_digit(10).unwrap();
                        i += 1;
                        any = true;
                    }
                    if any {
                        match c {
                            'T' => tempo = n.max(32),
                            'O' => octave = n as i32,
                            'L' => default_len = n.max(1),
                            _ => {}
                        }
                    }
                }
                '>' => octave += 1,
                '<' => octave -= 1,
                'P' | 'R' => {
                    let mut n = default_len;
                    let mut got = 0u32;
                    let mut any = false;
                    while i < up.len() && up[i].is_ascii_digit() {
                        got = got * 10 + up[i].to_digit(10).unwrap();
                        i += 1;
                        any = true;
                    }
                    if any {
                        n = got.max(1);
                    }
                    notes.push((0.0, note_dur(n, tempo)));
                }
                'A'..='G' => {
                    let mut semi = semitone(c);
                    if i < up.len() && (up[i] == '#' || up[i] == '+') {
                        semi += 1;
                        i += 1;
                    } else if i < up.len() && up[i] == '-' {
                        semi -= 1;
                        i += 1;
                    }
                    let mut len = default_len;
                    let mut got = 0u32;
                    let mut any = false;
                    while i < up.len() && up[i].is_ascii_digit() {
                        got = got * 10 + up[i].to_digit(10).unwrap();
                        i += 1;
                        any = true;
                    }
                    if any {
                        len = got.max(1);
                    }
                    let mut dur = note_dur(len, tempo);
                    while i < up.len() && up[i] == '.' {
                        dur *= 1.5;
                        i += 1;
                    }
                    let freq = 261.63 * 2f32.powf((octave - 2) as f32 + semi as f32 / 12.0);
                    notes.push((freq, dur * staccato));
                    if staccato < 1.0 {
                        notes.push((0.0, dur * (1.0 - staccato)));
                    }
                }
                _ => {}
            }
        }
    }
    notes
}

/// The title low-note drone (sound-service selector `0x12`) as an explicit note
/// list: alternating ~40 Hz and ~100 Hz square tones in the original's block
/// pattern (1×40, 1×100, 3×40, 3×100, 3×40). Durations are set directly (the first
/// two blocks 1.4× longer, matching the RE'd `42000` vs `30000` args) so the tempo
/// is exact rather than derived from the CPU-speed calibration. Loops seamlessly.
pub fn title_drone_notes() -> Vec<(f32, f32)> {
    const LONG: f32 = 0.42;
    const SHORT: f32 = 0.30;
    let mut notes = vec![(40.0, LONG), (100.0, LONG)];
    for _ in 0..3 {
        notes.push((40.0, SHORT));
    }
    for _ in 0..3 {
        notes.push((100.0, SHORT));
    }
    for _ in 0..3 {
        notes.push((40.0, SHORT));
    }
    notes
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn synth_renders_tone_and_rest_lengths() {
        let pcm = synth(&[(100.0, 0.1), (0.0, 0.05)]);
        assert_eq!(pcm.len(), (0.15 * SAMPLE_RATE as f32) as usize);
        // The rest tail is silent.
        assert_eq!(pcm[pcm.len() - 1], 0);
    }

    #[test]
    fn parse_mml_reads_notes_tempo_and_rests() {
        // O2 A is the 440 Hz octave in this parser's convention; tempo 120,
        // quarter note = 0.5 s; then a quarter rest.
        let notes = parse_mml(&["T120 O2 L4 A P4"]);
        assert_eq!(notes.len(), 2);
        assert!((notes[0].0 - 440.0).abs() < 1.0); // A ≈ 440 Hz
        assert!((notes[0].1 - 0.5).abs() < 0.01);
        assert_eq!(notes[1].0, 0.0); // rest
    }

    #[test]
    fn title_drone_is_eleven_low_notes() {
        let notes = title_drone_notes();
        assert_eq!(notes.len(), 11);
        assert!(notes.iter().all(|&(f, _)| f == 40.0 || f == 100.0));
    }
}
