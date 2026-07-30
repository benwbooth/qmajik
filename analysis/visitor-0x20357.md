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
  1× 0x1511:EEF → image 0xDEFF — PORTED (glyph_at; the 0xDFFF in earlier notes was an arithmetic slip)

NOTE the self-recursion (4 near calls to 0x24D7): a port must call back through
the machine at the true split so the hook re-fires onto the port; bounded by
the game's own logic.

## Next steps

EVERY callee is now ported: mark_line_seen, adjust_square_property,
within_view, apply_ring_effect (0x20071), glyph_at (0xDEFF), the two ring
clamps still emulated (0x20B97/0x20BC4 -- small, no tables), plus stealth,
noticing_roll, draw_map_square_at, draw_clipped_image. Only the visitor itself
remains: walk its listing in ~150-line chunks and port, calling itself back
through the machine at its true split (25F8:24D7) for the 4 recursion sites.
Verify against the 576 observed calls.

## 0x20071 (25F8:21F1) partial decode, 254 instrs, 1 jump table

Draw a record's glyph at a square when it can be seen, and remember it.
Args: row, col, record far ptr, (more at [bp+0xe]+).

- glyph = byte at image 0x4CA50 + (record->[8] & 0x7FFF)*0x21 + 4 — a FIXED
  variant table at DS 0x54B5:0004, entry stride 0x21, glyph at +4.
- If terrain byte+1 lacks the seen bit (2) → jump 0x20309 (tail, undecoded).
- If glyph==0, or !within_view(row,col), or !creature_can_see(hero,row,col)
  (0x52F8, ported ✓, args hero/row/col) → 0x2019B (undecoded alternate path —
  probably draw the remembered terrain char instead).
- Else: move_to((row-VIEW_TOP+1)*STEP_ACROSS, (col-VIEW_LEFT+1)*STEP_DOWN);
  park glyph at 0x4867:[0x60]; draw_map_square(colour = 0x59A4:[0x999] — image
  0x522D9, the creature colour, NOT the text colour); then write the glyph into
  the TERRAIN table byte+0 for the square — the remembered character.
- Still to read: 0x2019B path, 0x20309 tail, the jump table, and its calls to
  stealth, noticing_roll, 0xDFFF (0x1511:EEF), draw_map_square_at, 4× within_view,
  4× draw_clipped_image, and 4× dispatches through the handler table
  es:[bx+0x16D1] (same table as total_effects).

Listing cached at scratchpad/glyph254.lst (regenerate with tools/disasm.py).

### 0x20071 continued (lines 110-200 of the listing)

After the visible-draw path the square's changed bit (1) is set too. Then, with
variant = image 0x4CA50 + (record->[8]&0x7FFF)*0x21:

- If variant->[0x11] word != 0: creature = *(creature_table[cell[row][col]+2]);
  if non-null, dispatch handler_table[variant->[0x11]] with (creature, record)
  through es:[bx+0x16D1]; keep the answer at [bp-2].
- If variant->[0xF] word != 0: lying = *(floor_table[cell+0]); if non-null,
  dispatch handler_table[variant->[0xF]] with (lying?, record) -- args pattern
  matches the creature case; answer at [bp-4]?; verify when porting.

So the "glyph drawer" is really "apply a ring effect to a square": draw it when
seen, then run the variant's creature-touched and thing-touched handlers.
Remaining to read: lines 200-254 (the 202A8..20309 region and the tail at
20309), the jump table's location, and the calls to stealth/noticing/0xDFFF/
draw_map_square_at/draw_clipped_image not yet seen in context.

## Visitor body, chunk 2 (lines 60-150; image 0x203F8-0x204E6)

- [bp-0x10] = terrain char at (si,di); si/di = the ring square (args 2/3).
- If [bp-0xa] ("square fails the hero's noticing roll", set in the head) AND
  char == 0x20: set the square's CHANGED bit.
- Test CHANGED bit: clear → jump 0x20654 (skip all drawing for this square).
- CHANGED and not hidden ([bp-0xa]==0) → 0x205AF (path A, undecoded).
- CHANGED and hidden: glyph = glyph_at(si,di) → [bp-8];
  - !within_view(si,di) → 0x2056D (undecoded);
  - glyph == 0x20 → 0x20520 (undecoded);
  - park glyph at 0x4867:[0x60]; if terrain_char == glyph → 0x2058E;
  - else draw_clipped_image(x=(si-VIEW_TOP+1)*STEP_ACROSS,
    y=(di-VIEW_LEFT+1)*STEP_DOWN, wipe image [0x110/0x112], 0) then continues
    at 0x204DB parking/drawing the glyph (chunk 3).

Overall shape so far: the visitor decides, square by square on the ring,
whether what is remembered/shown needs redrawing as things move in and out of
the hero's sight, then applies ring effects. Continue from line 150.

## Chunk 3 (0x204E6-0x205D0)

Hidden-square redraw paths completed:
- glyph != 0x20, char != glyph: wipe with [0x110/0x112], then
  draw_map_square_at(colour=0, x, y, parked glyph at 0x4867:0x60); then
  0x2056D: terrain char = glyph; 0x2058E: clear CHANGED; → 0x20654.
- glyph == 0x20 (0x20520): just wipe → 0x20654.
- (char == glyph came straight to 0x2058E: clear CHANGED only.)
Coordinates throughout: x=(si-VIEW_TOP+1)*STEP_ACROSS,
y=(di-VIEW_LEFT+1)*STEP_DOWN.

Path A (0x205AF, changed and NOT hidden):
- !within_view(si,di) → 0x2062B (undecoded);
- terrain char == 0xDB (the wall/box glyph) → 0x2060D (undecoded);
- else wipe with [0x110/0x112]... (chunk 4 continues at 0x205D0).

## Chunk 4 (0x205D0-0x206E2)

- Path A finishes: wipe, clear CHANGED (0x2060D), then 0x2062B: if the
  remembered char isn't 0xDB it is erased to 0x20; then [bp-0xa] := 1 -- the
  hidden flag is REUSED as "this square is done being drawn".
- 0x20654 converge: when [bp-0xa]==0 (square visible and not yet handled):
  re-read char; 0x20 or 0xDB → 0x206FF; !within_view → 0x206FF; else erase the
  remembered char to 0x20 and wipe the square's pixels → chunk 5 at 0x206E2.

## Chunk 5 (0x206E2-0x20829) — the big correction

The visitor is a RAY WALKER, not a per-square handler. si/di are WALK CURSORS
starting at the hero (args 0/1) and stepping toward the ring square (args 2/3)
with the standard shape/jump-table stepping (table at cs:0x293B, image
0x207BB; same five shapes as the other walks; signed across/down copied over
the absolutes at 0x2079A before entry; loop entered at the test, 0x20B7C).

Everything in chunks 2-4 -- the remembered-character redraw -- happens PER WALK
STEP, not once. And the noticing roll repeats after every step at the stepped
(si,di): [bp-0xa] = noticing_roll(si,di) > [bp-2] (=100-hero stealth) and not
[bp-6] (hero cannot-see flag). The head's roll seeds the hero's own square.

Still to read: lines 470-1595 -- the rest of the loop body (where within_view
x4, draw_clipped_image x4, apply_ring_effect (0x21F1) x4, mark_line_seen x8,
the ring clamps, and the FOUR SELF-RECURSIONS live) and the loop tail/blocking
test at 0x20B7C on. The recursion sites suggest the ray SPLITS (spreading
sight around corners?): expect calls 0x24D7(new_row, new_col, ring...?).

## Chunk 6 (0x20829-0x20980)

The loop body REPEATS the redraw block of chunks 2-4 verbatim for the stepped
square -- the source clearly had one block used twice (hero's own square before
the loop, each stepped square inside it), and porting can share one Rust
function for both. Confirmed identical sequence: per-square notice roll into
[bp-0xa], blank+hidden marks CHANGED, changed-test → skip, hidden path via
glyph_at/within_view/wipe/draw_map_square_at(colour 0)/remember/clear-changed.

Still to read: lines 600-1595 (~500 instructions): the visible path of the
in-loop block, the terrain blocking test, the apply_ring_effect (0x21F1) call
sites, the mark_line_seen sites, the ring clamps, the four self-recursions,
and the loop tail at 0x20B7C. Continue with the same grep elision.

## COMPLETE (chunk 8, 0x20B24-0x20B96): the function ends at 0x20B96

The 783-instruction figure was callgraph overshoot: the retf is at 0x20B96
(~520 real instructions), and the "self-recursions"/0x21F1 calls in the survey
belong to the following functions (the two ring clamps and visit_sight_ring's
original). Loop tail: unless the hero sees through walls, blocks_sight(si,di)
(0xCC06) == 0 ends the ray; remaining recomputed from ring - cursor; both
exits return 0. Full structure: prologue square-pass on the hero's own square,
then walk toward the ring square doing a per-step noticing roll and the same
square-pass, stopping at sight-blocking squares. Ported as one shared
square-pass function used by prologue and loop, exactly as the binary shares
the code by duplication.
