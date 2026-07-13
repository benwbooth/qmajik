# Reverse-engineering progress dashboard

The local dashboard is a read-only view over the current QMajik analysis
artifacts. It joins:

- the `MAJIK.EXE` MZ manifest and byte-complete ndisasm listing;
- `docs/function-census.csv` candidate function boundaries and citation flags;
- `docs/parity-symbols.csv` semantic names and port-depth claims;
- `analysis/port-map.jsonl` reviewed original-range to Rust-symbol mappings;
- Rust function definitions and exact address citations;
- `analysis/coverage/` original-code block-entry captures; and
- current Git branch, commit, dirty paths, and per-source-file history.

Start it from anywhere with:

```sh
python3 /home/ben/src/qmajik/tools/progress_dashboard.py
```

Then open <http://127.0.0.1:8765/>.

For a machine-readable summary without starting a server:

```sh
python3 tools/progress_dashboard.py --summary
```

Run its repository-backed tests with:

```sh
python3 -m unittest tools/test_progress_dashboard.py
```

## Metric meanings

The dashboard deliberately avoids one overall completion percentage. Its
**Explicit port map** number is the only port-mapping progress count: a function
enters it only after a reviewer records the original range, every corresponding
Rust symbol, the relationship between them, and evidence in
`analysis/port-map.jsonl`.

- **Original listing** means that the flat ndisasm listing contains the full MZ
  load image. It does not mean every byte is correctly classified as code/data.
- **Game candidates** come from the heuristic function census.
- **Semantic symbols** come from exact address rows in `parity-symbols.csv`.
- **Explicit port map** means a reviewed `analysis/port-map.jsonl` record exists.
  One original function may map to one Rust symbol, several decomposed symbols,
  or part of a larger Rust symbol. A record documents that organization; it is
  not by itself equivalence proof.
- **Rust suggestions** are fuzzy results from semantic names, modules, ledger
  notes, and exact-address comments. They never count as mapped.
- **Dynamically reached** means at least one captured original-code block-entry
  address falls inside the candidate extent.
- **Citation gaps** have no Rust, docs, or oracle address citation according to
  the census.

The function page shows every reviewed Rust piece expanded, including the
relationship explaining why a single original routine was split. Fuzzy results
appear separately under **Suggestions to investigate**. Test-only matches are
not presented as implementations.

## Recording a reviewed mapping

`analysis/port-map.jsonl` contains one JSON object per original candidate. The
original `function`, `start`, and `end` values use flat load-image addresses.
Each Rust item names a source path, a symbol, and its relationship to the
original. `mapping_kind` should state whether the translation is direct,
decomposed, merged, partial, or absent.

The initial reviewed example is `direction_keypad` at `0x04b4d`. Its one
148-byte original routine is explicitly represented by
`Direction::from_delta`, the extracted `sign` helper, and
`Direction::keypad`. In contrast, `parley` still has several plausible Rust
search results but no reviewed manifest record, so the dashboard reports it as
unmapped.

## Current scope

This first slice provides:

- a byte-total linear map from `0x00000` through `0x5344b`, rendered in
  `0x1000`-byte rows;
- clickable candidate spans that open the ASM/Rust comparison;
- a clickable per-function static call graph with callers, callees, unresolved
  direct targets, and indirect-call counts;
- explicit CRT/BGI, game-candidate, data, citation-gap, and unknown colors;
- filterable game-function navigation;
- semantic names and modules from the parity ledger;
- side-by-side original assembly, expanded reviewed Rust pieces, and clearly
  separated search suggestions;
- clickable known assembly call/jump targets;
- original block-entry coverage gutters and per-scenario drill-down;
- exact source citations; and
- repository/file Git freshness.

The next data-model slice should replace the heuristic candidate extents with a
range-classification and evidence database. The UI and API are intentionally
separate from that future index, so the same dashboard can consume stronger
facts without being rewritten.

The current map clips function candidates at the census' coarse `0x44000` data
boundary. It does not claim that the candidate boundaries below that address or
the internal structure of the data region are proven. Its invariant is narrower
and machine-tested: every byte in the load image appears exactly once, and every
unknown or coarsely classified span remains visible.
