# 0x20357 (25F8:24D7) — the sight visitor, 783 instructions

The last frontier function; everything else reached is blocked on known
machinery. 576 observed calls. Called by `visit_sight_ring` (ported) for every
border square of the sight box, args: (hero_row, hero_col, ring_row, ring_col).
Has ONE jump table, so any port of a caller must enter it at its true split
25F8:24D7 (block 0x1_DE80, offset 0x24D7) — already the case in map.rs.

Full listing: dump with `python3 tools/disasm.py 0x20357` (1595 lines with the
table annotated).

## Head decode (first ~60 lines)

- DS = 0x54B5. Locals 0x1C bytes.
- si = arg row, di = arg column (of the ring square; args 0/1 are the hero's).
- [bp-4] = hero(0x4867:[0x143] = image 0x406B3) flags+0x2D bit 8 (sees through
  walls); [bp-6] = hero flags+0x30 bit 0x80 (cannot-see flag).
- [bp-2] = 100 - stealth_after_effects(hero).
- [bp-0xa] = 1 when noticing_roll(si, di) > [bp-2] and not [bp-6] — "the square
  fails its noticing roll" (hidden?).
- Then reads terrain byte at [0x13b] table (row si × 0x64 + di × 2).

## Callees (counts)

- 8× 0x810:16BC draw_clipped_image (image 0x16BC)
- 8× near 0x1ADF → image 0x1F95F — PORTED (mark_line_seen, the FOV ray marker)
- 6× 0xC2D:1A33 → image 0x5C03 — PORTED (within_view)
- 6× near 0x2D44 / 6× near 0x2D17 → the ring clamps 0x20BC4 / 0x20B97
- 4× 0x25F8:34F9 → image 0x21379 — PORTED (adjust_square_property)
- 4× near 0x24D7 → ITSELF (0x20357 recurses!)
- 4× near 0x21F1 → image 0x20071 (unknown)
- 2× 0x3E35:E55 → 0x370A5 draw_map_square_at (ported)
- 2× 0x29C3:1C30 → 0x23760 noticing roll
- 1× 0x3D09:5 stealth, 1× 0x1305:1CB6 → 0xCABA square-takes?,
  1× 0x1511:EEF → image 0xDFFF (unknown)

NOTE the self-recursion (4 near calls to 0x24D7): a port must call back through
the machine at the true split so the hook re-fires onto the port; bounded by
the game's own logic.

## Next steps

1. Decode 0x20071 (254 instrs, draws a record's variant glyph at a square --
   head read: record->[8]&0x7FFF ×0x21 indexes the variant table, byte+4 is
   kept) and 0xDFFF (0x1511:EEF, size unknown).
2. Walk visitor.lst (scratchpad, or regenerate) in ~150-line chunks.
3. Port with all callees through the machine at TRUE SPLITS where emulated
   (the visitor itself has a jump table; so may 0x20071); verify against the
   576 observed calls.
