# Original Game Inventory

## Source

- Title in eXoDOS metadata: `Quik Majik Adventure`
- eXoDOS ID/root: `qmajik`
- Source archive copied from:
  `/mnt/stuff/eXoDOS/eXo/eXoDOS/Quik Majik Adventure (1991).zip`
- eXoDOS wrapper/config copied from:
  `/mnt/stuff/eXoDOS/eXo/eXoDOS/!dos/qmajik`
- Archive SHA-256:
  `95720e7c9221c4b24f0cbe593bc97baaa82e6f4a9617b04836719eadef78a625`

The eXoDOS downloader index also references a small 2.7 KiB wrapper package and
the 197 KiB game payload. The 201,819-byte payload archive is the one imported
here.

## Local Layout

- `original/archive/Quik Majik Adventure (1991).zip`: untouched source archive
- `original/exodos/qmajik/`: eXoDOS launch wrapper and `dosbox.conf`
- `original/game/qmajik/`: extracted DOS game payload
- `analysis/images/`: PNG previews generated from bundled TIFF art

## Metadata

The LaunchBox/eXoDOS record identifies this as a 1991 MS-DOS game by
Neurosport, published by Neurosport, genre `Role-Playing`, source `Freeware`.
The eXoDOS notes describe it as the shareware version of `Majik Adventure` and
as a top-down graphical roguelike.

## Launch Behavior

The copied `dosbox.conf` mounts `eXo/eXoDOS`, changes into `qmajik`, and runs
`MAJIK.EXE` directly:

```dosini
mount c .\eXoDOS\
c:
cd qmajik
@majik
```

The repo dev shell provides DOSBox Staging 0.82.2. The repeatable oracle
launcher writes a clean DOSBox config and run directory:

```sh
nix develop path:/home/ben/src/qmajik -c ./tools/oracle_run_original.sh --dry-run
```

Screenshots are directed to `analysis/oracle/capture` by default. Optional
X11/Xwayland automation can send DOSBox screenshot hotkeys:

```sh
nix develop path:/home/ben/src/qmajik -c ./tools/oracle_run_original.sh --x11-capture --capture-delay 18
```

## Payload Notes

The zip contains 26 files, 576,163 bytes uncompressed.

Main files:

- `MAJIK.EXE`: 383,563-byte DOS MZ executable. Embedded strings identify
  Turbo C / Borland BGI usage and include many gameplay messages, commands,
  monsters, spells, and item prompts.
- `CNVRTG.EXE`: 30,953-byte DOS MZ helper. Strings indicate Borland BGI usage
  and references to `mlogocga`, `majlogo`, `drag1cga`, and TIFF conversion.
- `CGA.BGI`, `EGAVGA.BGI`: Borland graphics drivers.
- `CGAPIC`, `CGAHPIC`, `EGAPIC`, `VGAPIC`: custom picture/tile resources.
- `CGATERR`, `CGAHTERR`, `EGATERR`, `VGATERR`: custom terrain tile resources.
- `DRAG1.TIF`, `DRAG1CGA.TIF`, `DRAG2.TIF`, `MAJLOGO.TIF`, `MLOGOCGA.TIF`:
  monochrome TIFF art; converted previews are in `analysis/images/`.
- `DRAG1.EGA`, `DRAG2.EGA`, `MAJLOGO.EGA`: likely converted/raw EGA art blobs.
- `RUMORS.H`: text resource with 135 obfuscated rumor strings. The Rust
  decoder in `qmajik::original::rumors` recovers intended text.
- `README.DOC`, `FPIECE.TXT`, `FPIECE2.TXT`: plain text shareware docs.
- `UNPACK.BAT`: displays the text pieces and runs `CNVRTG.EXE`.

Early format read:

- The `.PIC` and `.TERR` files look like concatenated Borland/BGI-style image
  buffers or a close custom variant. Records appear to begin with little-endian
  width/height words.
- The game state, monster/spell/item definitions, and command handling are at
  least partly embedded in `MAJIK.EXE`; strings expose useful names, but the
  actual tables and random dungeon generation will need disassembly or runtime
  tracing.
- `RUMORS.H` is not compressed binary data. Its byte transform is pinned down
  and tested against the original file.
- The `.PIC` files are now parsed as concatenated mask records with exact
  byte-for-byte roundtrip preservation and decoded into mode-specific boolean
  sprite-mask bitmaps. The mask decoder treats each record as vertical bit
  columns stretched by the mode's horizontal mask width:
  - `CGAPIC`: 155 records, `18x16`, stride `9`, body `18` bytes; zero padding
    distribution `+0`: 111, `+2`: 33, `+4`: 11; decoded low-bit-top masks
    have 6,096 set pixels total.
  - `CGAHPIC`: 70 records, `36x26`, stride `9`, fixed body `36` bytes, no
    padding; decoded low-bit-top masks have 19,540 set pixels total.
  - `EGAPIC`: 165 records, `64x24`, stride `16`, body `64` bytes; zero padding
    distribution `+0`: 129, `+2`: 28, `+4`: 7, `+6`: 1; decoded low-bit-top
    masks have 43,912 set pixels total.
  - `VGAPIC`: 167 records, `92x24`, stride `23`, body `92` bytes; zero padding
    distribution `+0`: 133, `+2`: 25, `+4`: 9. The final record preserves a
    96-byte nonzero special tail beginning with `u16 24, u16 23`; decoded
    low-bit-top masks have 62,908 set pixels total.
- The `.TERR` files are now parsed with exact byte-for-byte roundtrip
  preservation and decoded into terrain tile bitmaps from the leading pixel
  data:
  - `CGATERR`: 6 records, `8x8`, 2-bit CGA color pixels plus 26 preserved tail
    bytes per record.
  - `CGAHTERR`: 6 records, `20x8`, 1-bit CGA high-resolution pixels plus 8
    preserved tail bytes per record.
  - `EGATERR`: 6 records, `19x15`, row-major EGA 4-plane pixels plus 26
    preserved tail bytes per record.
  - `VGATERR`: 6 records, `19x22`, row-major VGA 4-plane pixels plus 26
    preserved tail bytes for the first five records. The final record preserves
    a 72-byte nonzero special tail, for 98 preserved tail bytes total.
- Oracle-confirmed final screen orientation and palette/color mapping are still
  pending.
- Decoded resource sheets can be regenerated with:
  `cargo run -- export-sheets original/game/qmajik analysis/images/resource-sheets`.
  The exporter writes EGA sheets first, then CGA, CGA-hires, and VGA companion
  sheets for side-by-side inspection.

## Next Reverse-Engineering Targets

1. Run the game under DOSBox or a DOS debugger and capture screenshots for
   command UI, tile layout, and startup flow.
2. Capture oracle screenshots and compare them against exported EGA `.PIC` and
   `.TERR` sheets to pin final screen orientation and palette choices.
3. Decode `RUMORS.H` and extract clean text resources.
4. Build a strings/table map for `MAJIK.EXE`, then identify the dungeon
   generation, visibility, turn loop, commands, item tables, monster tables,
   and spell effects.
