# Modern SDL/DOS host layer

The recovered C remains the authoritative Turbo C 2.01 source.  Defining
`QMAJIK_MODERN` adds a host boundary without changing the default DOS
preprocessor path or its byte-exact output:

```sh
nix develop path:. -c tools/verify_modern_shim.sh
```

The adapter in `qmajik_modern.c` supplies the historical calls used by the
game. The modern executable uses native SDL3 with its GPU renderer; this avoids
the SDL2-compat/software-renderer bridges, which can crash inside Mesa before a
renderer is returned on this host.

It supplies:

- SDL window, software framebuffer, palette drawing, text, rectangles,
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

Build the recovered C executable by compiling the nineteen `recomp/source/*.c`
units with `QMAJIK_MODERN`, compiling `recomp/modern/qmajik_modern.c` with
`QMAJIK_MODERN`, then linking against SDL3.
`tools/verify_modern_shim.sh` performs the native SDL3 smoke and syntax checks.
