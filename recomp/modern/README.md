# Modern SDL/DOS host layer

The recovered C remains the authoritative Turbo C 2.01 source.  Defining
`QMAJIK_MODERN` adds a host boundary without changing the default DOS
preprocessor path or its byte-exact output:

```sh
nix develop path:. -c tools/verify_modern_shim.sh
```

The adapter in `qmajik_modern.c` supplies the historical calls used by the
game:

- SDL2 window, software framebuffer, palette drawing, text, rectangles,
  lines, circles, and BGI-style image capture;
- SDL keyboard events for `bioskey`, `getch`, and `kbhit`;
- SDL timer pacing for `delay` and a square-wave PC speaker for `sound` and
  `nosound`;
- DOS-like file handles for `open`, `read`, `close`, and `filelength`, with
  `QMAJIK_GAME_ROOT` selecting the data directory;
- host allocation equivalents for `farmalloc` and `farfree`.

The source aliases are installed by `qapi.h` only when `QMAJIK_MODERN` is
defined.  The Turbo build never sees the aliases, SDL headers, or host
implementation.  The native layer deliberately keeps the original function
names out of its exported symbol namespace (`qmajik_host_*`) so it cannot
collide with POSIX `open`, `read`, or `close` declarations.

The adapter is a native-host boundary, not a claim of pixel identity with the
Borland BGI driver.  Host-created images round-trip through a small portable
format; file-loaded DOS BGI images are displayed as correctly sized
placeholders until their original planar payload is decoded.  That keeps the
host build deterministic and safe while preserving the exact DOS build as the
checksum oracle.

To run the recovered C game with the host boundary, build the executable and
use `tools/run_c_game.sh`.  It defaults to SDL's dummy video driver because
the SDL2-compat/X11/Mesa combination on some hosts crashes while creating a
window renderer; set `SDL_VIDEODRIVER` explicitly when testing another driver:

```sh
tools/run_c_game.sh
```
