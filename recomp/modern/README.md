# Modern SDL/DOS host layer

The recovered C remains the authoritative Turbo C 2.01 source. Defining
`QMAJIK_MODERN` adds a host boundary without changing the default DOS path or
its byte-exact output. The supported native build is an ordinary x86-64
executable:

```sh
nix develop path:.#modern64-c -c tools/build_modern64_c.sh
```

The adapter in `qmajik_modern.c` supplies the historical calls used by the
game. The modern executable uses native SDL3 with its GPU renderer; this avoids
the SDL2-compat/software-renderer bridges, which can crash inside Mesa before a
renderer is returned on this host.

It supplies:

- SDL window, software framebuffer, palette drawing, text, rectangles,
  lines, circles, and BGI-style image capture;
- SDL keyboard events for `bioskey`, `getch`, and `kbhit`;
- SDL timer pacing for `delay`; PC-speaker effects are skipped while the
  SDL3 audio backend is unfinished, instead of burning CPU on silent tones;
- the Turbo C `rand`/`srand` sequence and 16-bit recovered scalar fields;
- native 64-bit pointers in the same semantic structures used by DOS;
- DOS-like file handles for `open`, `read`, `close`, and `filelength`, with
  `QMAJIK_GAME_ROOT` selecting the data directory;
- host allocation equivalents for `farmalloc` and `farfree`.

The source aliases are installed by `qapi.h` only when `QMAJIK_MODERN` is
defined.  The Turbo build never sees the aliases, SDL headers, or host
implementation.  The native layer deliberately keeps the original function
names out of its exported symbol namespace (`qmajik_host_*`) so it cannot
collide with POSIX `open`, `read`, or `close` declarations.

The adapter decodes the original four-plane EGA/VGA BGI artwork, uses the same
planar representation for screen-image capture and restoration, and renders
the bitmap used by BGI's `DEFAULT_FONT`. The exact DOS build remains the
binary-identity oracle.

The build command compiles the nineteen `recomp/source/*.c` units and the host
adapter, then links
`recomp/build/modern64-game/qmajik-c-modern64` against SDL3. Fixed-width
aliases and typed structure fields preserve DOS scalar meanings; host pointers
are never reconstructed with byte-offset arithmetic.
The executable defaults to the game data in this checkout, so it can be run
directly without a launcher script. Set `QMAJIK_GAME_ROOT` only to override the
data directory. `QMAJIK_AUTOMATED_INPUT=xxs` supplies the two title-screen
keys and the new-game command for a noninteractive gameplay smoke test;
`QMAJIK_AUTOMATED_KEYS=2` remains available when only spaces are needed.
`tools/verify_modern_shim.sh` performs the semantic-access audit, native SDL3
gameplay smoke, and quit-path smoke.
