export const meta = {
  name: 'parity-translate-selfcontained',
  description: 'Translate self-contained original functions to 1:1 Rust parity fns + difftests, verified 3000/3000 via the portrun-mem engine',
  phases: [{ title: 'Translate', detail: 'parallel agents translate + verify function batches in worktrees' }],
}

// 27 self-contained (no sub-calls, non-platform, real-boundary) reachable fns.
const FUNCS = [
  '0x0565b', '0x05bb1', '0x06923', '0x06ae0', '0x06b61', '0x06bb4', '0x07e2e',
  '0x096ea', '0x09757', '0x0bac8', '0x0e259', '0x0e2e3', '0x0e35d', '0x0ee1b',
  '0x129b6', '0x14e65', '0x1593a', '0x23760', '0x2d8e4', '0x33f57', '0x33fdb',
  '0x34107', '0x34233', '0x34554', '0x35af6', '0x3ed72', '0x3f5ec',
]

const BATCHES = []
for (let i = 0; i < FUNCS.length; i += 3) BATCHES.push(FUNCS.slice(i, i + 3))

const SCHEMA = {
  type: 'object',
  properties: {
    functions: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          addr: { type: 'string' },
          verified: { type: 'boolean', description: 'true iff difftest passes 3000/3000' },
          pass_count: { type: 'string', description: 'e.g. "3000/3000" or the failure' },
          rust_fn: { type: 'string', description: 'the pub fn sub_XXXXX(...) full source' },
          run_arm: { type: 'string', description: 'the run() match arm line' },
          py_helpers: { type: 'string', description: 'difftest.py helper fns (gen/setup/original)' },
          py_descriptor: { type: 'string', description: 'the DESCRIPTORS {...} entry' },
          notes: { type: 'string' },
        },
        required: ['addr', 'verified', 'rust_fn', 'run_arm', 'py_helpers', 'py_descriptor'],
      },
    },
  },
  required: ['functions'],
}

const prompt = (batch) => `You are translating DOS functions to faithful 1:1 Rust for a reverse-engineering port at /home/ben/src/qmajik. You are in an isolated git worktree — edit files, build, and verify freely.

TRANSLATE these functions to 1:1 parity: ${batch.join(', ')}

## Method (per function 0xADDR)
1. Read its disassembly: the function starts at that flat address in analysis/disasm/majik/raw/majik.ndisasm.asm (grep for the 8-hex-digit uppercase address, e.g. "0000565B"). Read until the 'retf'. These are SELF-CONTAINED (no call instructions) — translate the whole body.
2. Write a faithful, instruction-level Rust translation as \`pub fn sub_XXXXX(mem: &Mem, args...) -> RET\` (use \`&mut Mem\` if it writes memory) in src/game/parity.rs, just before the \`#[cfg(test)]\` module. Study the EXISTING sub_* fns there (sub_0e22d, sub_5c03, sub_b980, sub_6863, sub_d5d1) as templates. The Mem API: \`mem.r8(flat)\`, \`mem.r16(flat)\`, \`mem.r_far(flat)\` (reads off then seg, returns seg*16+off), \`mem.w8(flat,v)\`, \`mem.w16(flat,v)\`. Real-mode addressing: a far ptr [bp+6]/[bp+8] is (off, seg); flat = seg*16+off. \`mov ds,0x40ae\` then \`[X]\` means flat 0x40ae*16+X. Registers map to locals; \`shl ax,0x0\` in this disasm is actually \`shl ax,1\` (byte D1E0); track multiply/divide/sign carefully. Return AX as the fn's return (u16 for word returns; usize flat for far-ptr dx:ax returns where flat=dx*16+ax).
3. Add a match arm to the \`run()\` dispatcher in parity.rs: \`"sub_XXXXX" => sub_XXXXX(mem, args[0] as .., ..) as i64,\`
4. Add a difftest descriptor in tools/difftest.py. Study the EXISTING parity descriptors (search "1:1 parity/mem"): each has \`gen(lcg)\` (random input dict, use lcg.range(lo,hi)), a \`_original(orc,inp)\` that does \`orc.reset()\`, writes setup bytes with \`orc.w8(flat,byte)\`, calls \`orc.call_far(0xADDR, [arg_words...], cs=CS)\` and returns \`[ax & 0xFFFF]\` (or \`[dx*16+ax]\` for far-ptr returns, or \`[ax, orc.r8(cell), ...]\` for writes), and a DESCRIPTORS entry with \`"parity": True\`, \`"gen"\`, \`"mem_row": lambda inp: {"fn":"sub_XXXXX","args":[...],"writes":[(flat,byte)...],"reads":[flat...]}\`, \`"run_original"\`. The mem_row writes MUST place the same setup bytes the _original writes, so both operate on identical memory. Use \`_w16(off,val)\` helper for word writes. For CS: use cs = (0xADDR >> 4) so ip = 0xADDR & 0xf (works for self-contained fns). Put fixed test data in a mapped region like 0x62000 (seg 0x6200).
5. Build: \`nix develop -c cargo build --release --no-default-features\` (must succeed).
6. Verify: \`ROOT=$(pwd) nix-shell -p "python3.withPackages(ps: [ps.unicorn])" --run 'python3 tools/difftest.py'\` — your function's line must show 3000/3000 match. If it FAILS, debug (wrong cs, arg order, offset, sign, setup mismatch) and iterate until 3000/3000. If a function reads uninitialized runtime segments you cannot meaningfully set up, still translate it faithfully but set verified=false with a note.

## Return
For EACH function, return the exact rust_fn source, the run_arm, the py_helpers (all the def's you added), the py_descriptor (the {...} entry), verified (true only if 3000/3000), and pass_count. Return raw source text I can paste — do not abbreviate. Do NOT worry about file conflicts; I integrate all batches centrally. Iterate until every function you can verify passes 3000/3000.`

phase('Translate')
log(`Translating ${FUNCS.length} self-contained fns across ${BATCHES.length} worktree agents`)
const results = await parallel(
  BATCHES.map((batch, idx) => () =>
    agent(prompt(batch), {
      label: `batch-${idx}-${batch[0]}`,
      phase: 'Translate',
      schema: SCHEMA,
      isolation: 'worktree',
      effort: 'high',
    })
  )
)
const all = results.filter(Boolean).flatMap((r) => r.functions || [])
const verified = all.filter((f) => f.verified)
log(`Returned ${all.length} translations, ${verified.length} verified 3000/3000`)
return { total: all.length, verified: verified.length, functions: all }
