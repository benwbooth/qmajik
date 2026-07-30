"""Parse the sound jukebox's cases (0x37499) into Rust-ish calls.

Handles straight-line warble/delay/random sequences; prints !!markers where a
pattern needs a human. Extend per pattern -- do not hand-copy the numbers."""
# (survey version committed 2026-07-29; see analysis/bottlenecks.md)
