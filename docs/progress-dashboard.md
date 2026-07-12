# Reverse-engineering progress dashboard

The local dashboard is a read-only view over the current QMajik analysis
artifacts. It joins:

- the `MAJIK.EXE` MZ manifest and byte-complete ndisasm listing;
- `docs/function-census.csv` candidate function boundaries and citation flags;
- `docs/parity-symbols.csv` semantic names and port-depth claims;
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

The dashboard deliberately avoids one overall completion percentage.

- **Original listing** means that the flat ndisasm listing contains the full MZ
  load image. It does not mean every byte is correctly classified as code/data.
- **Game candidates** come from the heuristic function census.
- **Semantic symbols** come from exact address rows in `parity-symbols.csv`.
- **Cited in Rust** means the census found an address citation somewhere within
  the candidate extent. It is not an equivalence claim.
- **Dynamically reached** means at least one captured original-code block-entry
  address falls inside the candidate extent.
- **Citation gaps** have no Rust, docs, or oracle address citation according to
  the census.

The function page exposes these caveats alongside the evidence so an agent or
reviewer can distinguish a mapping claim from actual execution coverage.

## Current scope

This first slice provides:

- filterable game-function navigation;
- semantic names and modules from the parity ledger;
- side-by-side original assembly and candidate Rust functions;
- clickable known assembly call/jump targets;
- original block-entry coverage gutters and per-scenario drill-down;
- exact source citations; and
- repository/file Git freshness.

The next data-model slice should replace the heuristic candidate extents with a
range-classification and evidence database. The UI and API are intentionally
separate from that future index, so the same dashboard can consume stronger
facts without being rewritten.
