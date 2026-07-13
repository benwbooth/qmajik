#!/usr/bin/env python3
"""Local QMajik reverse-engineering progress dashboard.

The dashboard is deliberately read-only.  It indexes the checked-in census,
semantic symbol ledger, raw ndisasm listing, original-code coverage dumps, Rust
source citations, and Git metadata.  Its metrics describe those artifacts; they
do not promote citation presence into an equivalence claim.

Run from anywhere:

    python3 tools/progress_dashboard.py

Then open http://127.0.0.1:8765/.
"""

from __future__ import annotations

import argparse
import bisect
import csv
import json
import mimetypes
import re
import subprocess
from dataclasses import dataclass
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import parse_qs, urlparse


ROOT = Path(__file__).resolve().parent.parent
STATIC_DIR = Path(__file__).resolve().parent / "dashboard"
DATA_REGION_START = 0x44000

ASM_LINE_RE = re.compile(
    r"^(?P<address>[0-9A-Fa-f]{8})\s{2}(?P<bytes>[0-9A-Fa-f]+)\s+(?P<instruction>.*)$"
)
RUST_FN_RE = re.compile(
    r"^\s*(?:pub(?:\([^)]*\))?\s+)?(?:async\s+)?(?:const\s+)?fn\s+([A-Za-z_][A-Za-z0-9_]*)"
)
FLAT_CITATION_RE = re.compile(r"\b0x([0-9A-Fa-f]{4,5})\b")
SEGMENT_CITATION_RE = re.compile(r"\b([0-9A-Fa-f]{4}):(?:0x)?([0-9A-Fa-f]{1,4})\b")
DIRECT_TARGET_RE = re.compile(r"\b(?:call|j[a-z]+)\s+(?:word\s+)?0x([0-9A-Fa-f]+)\b")
FAR_TARGET_RE = re.compile(
    r"\b(?:call|j[a-z]+)\s+word\s+0x([0-9A-Fa-f]+):word\s+0x([0-9A-Fa-f]+)"
)


@dataclass(frozen=True)
class SourceDefinition:
    path: str
    line: int
    name: str
    is_test: bool = False


@dataclass(frozen=True)
class SourceCitation:
    path: str
    line: int
    text: str


def _git(root: Path, *args: str) -> str:
    completed = subprocess.run(
        ["git", *args],
        cwd=root,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
        check=False,
    )
    return completed.stdout.rstrip("\n") if completed.returncode == 0 else ""


def _percent(numerator: int, denominator: int) -> float:
    return round(100.0 * numerator / denominator, 1) if denominator else 0.0


def _normalise_symbol(value: str) -> str:
    value = re.sub(r"[^a-z0-9]+", "_", value.lower()).strip("_")
    prefixes = (
        "plan_",
        "resolve_",
        "calculate_",
        "apply_",
        "finish_",
        "runtime_",
        "original_",
        "game_",
    )
    changed = True
    while changed:
        changed = False
        for prefix in prefixes:
            if value.startswith(prefix):
                value = value[len(prefix) :]
                changed = True
    return value


class DashboardIndex:
    """Read-only materialized view of the repository analysis artifacts."""

    def __init__(self, root: Path = ROOT) -> None:
        self.root = root.resolve()
        self.refresh()

    def refresh(self) -> None:
        self.metadata = self._load_json("analysis/disasm/majik/meta/mz-header.json")
        self.functions = self._load_functions()
        self.function_addresses = [row["address"] for row in self.functions]
        self.function_by_address = {row["address"]: row for row in self.functions}
        self.parity = self._load_parity()
        self.source_lines, self.definitions, self.citations = self._load_rust_sources()
        self.explicit_mappings = self._load_explicit_mappings()
        self.asm_lines = self._load_assembly()
        self.asm_addresses = [line["address"] for line in self.asm_lines]
        (
            self.call_edges,
            self.reverse_call_edges,
            self.call_edge_sites,
            self.unresolved_direct_calls,
            self.indirect_call_counts,
        ) = self._build_static_call_graph()
        self.coverage, self.coverage_addresses = self._load_coverage()
        self.scenario_coverage = self._load_scenario_coverage()
        self._mapping_cache: dict[int, list[dict[str, Any]]] = {}
        self._detail_cache: dict[int, dict[str, Any]] = {}
        self.git = self._load_git_summary()
        self._decorate_functions()
        self.map_sections = self._build_map_sections()

    def _load_json(self, relative: str) -> dict[str, Any]:
        return json.loads((self.root / relative).read_text(encoding="utf-8"))

    def _load_functions(self) -> list[dict[str, Any]]:
        rows: list[dict[str, Any]] = []
        path = self.root / "docs/function-census.csv"
        with path.open(newline="", encoding="utf-8") as handle:
            for raw in csv.DictReader(handle):
                address = int(raw["flat_hex"], 16)
                rows.append(
                    {
                        "address": address,
                        "flat_hex": f"0x{address:05x}",
                        "seg_off": raw["seg_off"],
                        "in_degree": int(raw["in_degree"]),
                        "size": int(raw["size"]),
                        "class": raw["class"],
                        "citation_ported": raw["ported"] == "1",
                        "citation_documented": raw["documented"] == "1",
                        "citation_oracle": raw["oracle"] == "1",
                        "citation_status": raw["status"],
                    }
                )
        rows.sort(key=lambda row: row["address"])
        return rows

    def _load_parity(self) -> dict[int, dict[str, str]]:
        result: dict[int, dict[str, str]] = {}
        path = self.root / "docs/parity-symbols.csv"
        with path.open(newline="", encoding="utf-8") as handle:
            for raw in csv.DictReader(handle):
                try:
                    address = int(raw["flat_hex"], 16)
                except (KeyError, ValueError):
                    continue
                result[address] = dict(raw)
        return result

    def _load_explicit_mappings(self) -> dict[int, dict[str, Any]]:
        """Load reviewed ASM-to-Rust correspondence records.

        This manifest is intentionally separate from the semantic-name ledger.
        Its presence is the only fact the dashboard counts as a port mapping.
        """
        result: dict[int, dict[str, Any]] = {}
        path = self.root / "analysis/port-map.jsonl"
        if not path.exists():
            return result
        for line_number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            try:
                raw = json.loads(line)
                original = raw["original"]
                address = int(original["function"], 0)
                start = int(original["start"], 0)
                end = int(original["end"], 0)
            except (KeyError, TypeError, ValueError, json.JSONDecodeError) as error:
                raise ValueError(f"invalid analysis/port-map.jsonl line {line_number}: {error}") from error
            if address in result:
                raise ValueError(f"duplicate explicit port mapping for 0x{address:05x}")
            item = dict(raw)
            item["original"] = {**original, "address": address, "start_int": start, "end_int": end}
            result[address] = item
        return result

    def _load_rust_sources(
        self,
    ) -> tuple[
        dict[str, list[str]],
        list[SourceDefinition],
        dict[int, list[SourceCitation]],
    ]:
        files: dict[str, list[str]] = {}
        definitions: list[SourceDefinition] = []
        citations: dict[int, list[SourceCitation]] = {}
        for path in sorted((self.root / "src").rglob("*.rs")):
            relative = path.relative_to(self.root).as_posix()
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
            files[relative] = lines
            test_module_pending = False
            in_test_module = False
            for line_number, line in enumerate(lines, 1):
                stripped = line.strip()
                if stripped == "#[cfg(test)]":
                    test_module_pending = True
                elif test_module_pending and re.match(r"mod\s+tests\b", stripped):
                    in_test_module = True
                    test_module_pending = False
                fn_match = RUST_FN_RE.match(line)
                if fn_match:
                    definitions.append(
                        SourceDefinition(relative, line_number, fn_match.group(1), in_test_module)
                    )

                comment_at = line.find("//")
                if comment_at < 0:
                    continue
                comment = line[comment_at:]
                found: set[int] = set()
                for match in FLAT_CITATION_RE.finditer(comment):
                    found.add(int(match.group(1), 16))
                for match in SEGMENT_CITATION_RE.finditer(comment):
                    found.add(int(match.group(1), 16) * 16 + int(match.group(2), 16))
                for address in found:
                    citations.setdefault(address, []).append(
                        SourceCitation(relative, line_number, comment.strip())
                    )
        return files, definitions, citations

    def _load_assembly(self) -> list[dict[str, Any]]:
        lines: list[dict[str, Any]] = []
        path = self.root / "analysis/disasm/majik/raw/majik.ndisasm.asm"
        for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
            match = ASM_LINE_RE.match(raw)
            if not match:
                continue
            instruction = match.group("instruction").strip()
            mnemonic = instruction.split(None, 1)[0].lower() if instruction else ""
            target: int | None = None
            far = FAR_TARGET_RE.search(instruction)
            if far:
                target = int(far.group(1), 16) * 16 + int(far.group(2), 16)
            else:
                direct = DIRECT_TARGET_RE.search(instruction)
                if direct:
                    target = int(direct.group(1), 16)
            lines.append(
                {
                    "address": int(match.group("address"), 16),
                    "bytes": match.group("bytes"),
                    "instruction": instruction,
                    "mnemonic": mnemonic,
                    "is_call": mnemonic == "call",
                    "target": target,
                }
            )
        return lines

    def _function_containing(self, address: int) -> dict[str, Any] | None:
        index = bisect.bisect_right(self.function_addresses, address) - 1
        if index < 0:
            return None
        row = self.functions[index]
        end = min(row["address"] + row["size"], DATA_REGION_START)
        return row if row["address"] <= address < end else None

    def _build_static_call_graph(
        self,
    ) -> tuple[
        dict[int, set[int]],
        dict[int, set[int]],
        dict[tuple[int, int], list[int]],
        dict[int, set[int]],
        dict[int, int],
    ]:
        """Build a conservative graph from directly decoded CALL instructions.

        The source extents and target entry points are census-derived. Calls in
        the coarse data region are ignored. Direct targets that are not exact
        census entries and calls without an immediate target remain explicit.
        """
        edges: dict[int, set[int]] = {}
        reverse: dict[int, set[int]] = {}
        sites: dict[tuple[int, int], list[int]] = {}
        unresolved: dict[int, set[int]] = {}
        indirect: dict[int, int] = {}

        for line in self.asm_lines:
            if line["address"] >= DATA_REGION_START:
                break
            if not line["is_call"]:
                continue
            source_row = self._function_containing(line["address"])
            if source_row is None:
                continue
            source = source_row["address"]
            target = line["target"]
            if target is None:
                indirect[source] = indirect.get(source, 0) + 1
                continue
            target_row = self.function_by_address.get(target)
            if target_row is None or target >= DATA_REGION_START:
                unresolved.setdefault(source, set()).add(target)
                continue
            edges.setdefault(source, set()).add(target)
            reverse.setdefault(target, set()).add(source)
            sites.setdefault((source, target), []).append(line["address"])
        return edges, reverse, sites, unresolved, indirect

    @staticmethod
    def _read_coverage_file(path: Path) -> list[int]:
        addresses: set[int] = set()
        if not path.exists():
            return []
        for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
            raw = raw.strip()
            if not raw:
                continue
            try:
                addresses.add(int(raw, 0))
            except ValueError:
                continue
        return sorted(addresses)

    def _load_coverage(self) -> tuple[set[int], list[int]]:
        addresses = self._read_coverage_file(
            self.root / "analysis/coverage/oracle_suite_blocks.txt"
        )
        return set(addresses), addresses

    def _load_scenario_coverage(self) -> dict[str, list[int]]:
        result: dict[str, list[int]] = {}
        coverage_root = self.root / "analysis/coverage"
        for directory in (coverage_root / "suite", coverage_root / "cbcall"):
            if not directory.exists():
                continue
            for path in sorted(directory.glob("*.txt")):
                addresses = self._read_coverage_file(path)
                if addresses:
                    result[f"{directory.name}/{path.stem}"] = addresses
        return result

    def _load_git_summary(self) -> dict[str, Any]:
        dirty_output = _git(self.root, "status", "--porcelain")
        return {
            "branch": _git(self.root, "branch", "--show-current") or "detached",
            "commit": _git(self.root, "rev-parse", "HEAD"),
            "commit_short": _git(self.root, "rev-parse", "--short=12", "HEAD"),
            "dirty": bool(dirty_output),
            "dirty_paths": [line[3:] for line in dirty_output.splitlines() if len(line) > 3],
        }

    def _range_has_coverage(self, start: int, end: int) -> bool:
        index = bisect.bisect_left(self.coverage_addresses, start)
        return index < len(self.coverage_addresses) and self.coverage_addresses[index] < end

    def _scenario_names(self, start: int, end: int) -> list[str]:
        names: list[str] = []
        for name, addresses in self.scenario_coverage.items():
            index = bisect.bisect_left(addresses, start)
            if index < len(addresses) and addresses[index] < end:
                names.append(name)
        return names

    def _decorate_functions(self) -> None:
        for row in self.functions:
            address = row["address"]
            end = address + row["size"]
            parity = self.parity.get(address, {})
            row["semantic_name"] = parity.get("semantic_name") or f"sub_{address:05x}"
            row["module"] = parity.get("module") or "unassigned"
            row["port_status"] = parity.get("status") or "unmapped"
            row["port_depth"] = parity.get("port_depth") or ""
            row["notes"] = parity.get("notes") or ""
            row["coverage_hit"] = self._range_has_coverage(address, end)
            row["scenario_count"] = len(self._scenario_names(address, end))
            row["explicitly_mapped"] = address in self.explicit_mappings

    def _build_map_sections(self) -> list[dict[str, Any]]:
        """Partition the complete load image into non-overlapping map sections.

        Candidate extents are accepted only below the census' documented data
        boundary.  Gaps remain explicit instead of being silently attached to a
        neighbouring function.  The data tail is kept as a first-class section
        rather than displaying ndisasm's data-as-instructions decode as code.
        """
        image_end = int(self.metadata["header"]["load_image_bytes"])
        code_end = min(DATA_REGION_START, image_end)
        sections: list[dict[str, Any]] = []
        cursor = 0

        def append_unknown(start: int, end: int) -> None:
            if start >= end:
                return
            sections.append(
                {
                    "id": f"unknown-{start:05x}",
                    "start": start,
                    "end": end,
                    "size": end - start,
                    "kind": "unclassified",
                    "class": "unclassified",
                    "name": f"unclassified_{start:05x}",
                    "module": "unassigned",
                    "status": "unknown",
                    "coverage_hit": self._range_has_coverage(start, end),
                    "rust_mapping_claim": False,
                    "rust_mapping_suggestion": False,
                    "function_address": None,
                }
            )

        for row in self.functions:
            start = row["address"]
            if start >= code_end:
                break
            end = min(start + row["size"], code_end)
            if end <= cursor:
                continue
            if start > cursor:
                append_unknown(cursor, start)
            start = max(start, cursor)
            explicitly_mapped = row["address"] in self.explicit_mappings
            if row["class"] == "library":
                kind = "library"
            elif explicitly_mapped:
                kind = "game-explicit-mapped"
            elif row["citation_status"] == "gap":
                kind = "game-gap"
            elif row["citation_ported"]:
                kind = "game-rust-suggested"
            elif row["citation_documented"] or row["citation_oracle"]:
                kind = "game-documented"
            else:
                kind = "game-candidate"
            sections.append(
                {
                    "id": f"function-{row['address']:05x}",
                    "start": start,
                    "end": end,
                    "size": end - start,
                    "kind": kind,
                    "class": row["class"],
                    "name": row["semantic_name"],
                    "module": row["module"],
                    "status": row["citation_status"],
                    "port_depth": row["port_depth"],
                    "coverage_hit": self._range_has_coverage(start, end),
                    "rust_mapping_claim": explicitly_mapped,
                    "rust_mapping_suggestion": row["citation_ported"],
                    "function_address": row["address"],
                    "flat_hex": row["flat_hex"],
                    "seg_off": row["seg_off"],
                }
            )
            cursor = end

        append_unknown(cursor, code_end)
        if code_end < image_end:
            data_coverage_hits = [
                address for address in self.coverage_addresses if code_end <= address < image_end
            ]
            sections.append(
                {
                    "id": f"data-{code_end:05x}",
                    "start": code_end,
                    "end": image_end,
                    "size": image_end - code_end,
                    "kind": "data",
                    "class": "coarse-data-region",
                    "name": "embedded data, strings, tables, and unresolved ranges",
                    "module": "original-data",
                    "status": (
                        "coarse data boundary; "
                        f"{len(data_coverage_hits)} captured in-image execution address(es) conflict"
                    ),
                    "coverage_hit": bool(data_coverage_hits),
                    "coverage_conflicts": data_coverage_hits,
                    "rust_mapping_claim": False,
                    "rust_mapping_suggestion": False,
                    "function_address": None,
                }
            )

        assert sections, "address map must not be empty"
        assert sections[0]["start"] == 0, "address map must start at zero"
        assert sections[-1]["end"] == image_end, "address map must cover the load image"
        for left, right in zip(sections, sections[1:]):
            assert left["end"] == right["start"], "address map must be gapless"
        return sections

    def _definition_score(
        self,
        definition: SourceDefinition,
        semantic_name: str,
        module: str,
        notes: str,
        citations: list[SourceCitation],
    ) -> int:
        wanted = _normalise_symbol(semantic_name)
        actual = _normalise_symbol(definition.name)
        context = _normalise_symbol(f"{semantic_name} {notes}")
        score = 0
        if definition.name == semantic_name:
            score += 160
        if actual == wanted and wanted:
            score += 120
        if wanted and (wanted in actual or actual in wanted):
            score += 70
        wanted_tokens = {token for token in wanted.split("_") if len(token) > 2}
        actual_tokens = {token for token in actual.split("_") if len(token) > 2}
        score += 8 * len(wanted_tokens & actual_tokens)
        context_tokens = {token for token in context.split("_") if len(token) > 2}
        score += 10 * len(context_tokens & actual_tokens)
        if definition.name.startswith("from_") and definition.name[5:] in context_tokens:
            score += 45
        if Path(definition.path).stem == module:
            score += 45
        for citation in citations:
            if citation.path == definition.path:
                distance = abs(citation.line - definition.line)
                if distance <= 12:
                    score += 80 - distance * 4
                elif distance <= 60:
                    score += 15
        if definition.name.startswith(("resolve_", "plan_", "calculate_")):
            score += 5
        if definition.is_test:
            score -= 140
        return score

    def _source_snippet(self, definition: SourceDefinition) -> dict[str, Any]:
        lines = self.source_lines[definition.path]
        start_index = definition.line - 1
        depth = 0
        opened = False
        end_index = min(len(lines), start_index + 220)
        for index in range(start_index, end_index):
            line = lines[index]
            depth += line.count("{")
            if "{" in line:
                opened = True
            depth -= line.count("}")
            if opened and depth <= 0:
                end_index = index + 1
                break
        source = "\n".join(lines[start_index:end_index])
        reference_re = re.compile(rf"\b{re.escape(definition.name)}\b")
        production_references = 0
        for source_lines in self.source_lines.values():
            for line in source_lines:
                if line.strip() == "#[cfg(test)]":
                    break
                production_references += len(reference_re.findall(line))
        production_references = max(0, production_references - 1)
        return {
            "path": definition.path,
            "line": definition.line,
            "symbol": definition.name,
            "start_line": definition.line,
            "end_line": end_index,
            "line_count": end_index - start_index,
            "source": source,
            "is_test": definition.is_test,
            "production_references": production_references,
            "git": self._git_for_path(definition.path),
        }

    def _graph_node(self, address: int) -> dict[str, Any]:
        row = self.function_by_address[address]
        return {
            "address": address,
            "flat_hex": row["flat_hex"],
            "seg_off": row["seg_off"],
            "semantic_name": row["semantic_name"],
            "module": row["module"],
            "class": row["class"],
            "citation_status": row["citation_status"],
            "coverage_hit": row["coverage_hit"],
        }

    def call_graph_for(self, address: int) -> dict[str, Any]:
        callers = []
        for caller in sorted(self.reverse_call_edges.get(address, set())):
            node = self._graph_node(caller)
            node["site_count"] = len(self.call_edge_sites.get((caller, address), []))
            callers.append(node)
        callees = []
        for callee in sorted(self.call_edges.get(address, set())):
            node = self._graph_node(callee)
            node["site_count"] = len(self.call_edge_sites.get((address, callee), []))
            callees.append(node)
        return {
            "root": self._graph_node(address),
            "callers": callers,
            "callees": callees,
            "unresolved_direct_targets": [
                f"0x{target:05x}" for target in sorted(self.unresolved_direct_calls.get(address, set()))
            ],
            "indirect_call_sites": self.indirect_call_counts.get(address, 0),
            "warnings": [
                "Edges come only from direct CALL instructions decoded below 0x44000.",
                "Function boundaries and target entry points come from the heuristic census.",
                "Indirect calls remain unresolved and are not drawn as edges.",
            ],
        }

    def _git_for_path(self, relative: str) -> dict[str, Any]:
        output = _git(
            self.root,
            "log",
            "-1",
            "--format=%H%x09%h%x09%an%x09%aI%x09%s",
            "--",
            relative,
        )
        fields = output.split("\t", 4) if output else []
        status = _git(self.root, "status", "--porcelain", "--", relative)
        return {
            "commit": fields[0] if len(fields) > 0 else "",
            "commit_short": fields[1] if len(fields) > 1 else "",
            "author": fields[2] if len(fields) > 2 else "",
            "date": fields[3] if len(fields) > 3 else "",
            "subject": fields[4] if len(fields) > 4 else "",
            "dirty": bool(status),
        }

    def source_mappings(self, address: int) -> list[dict[str, Any]]:
        """Return heuristic candidates, never progress-counted mappings."""
        cached = self._mapping_cache.get(address)
        if cached is not None:
            return cached
        parity = self.parity.get(address, {})
        semantic_name = parity.get("semantic_name") or f"sub_{address:05x}"
        module = parity.get("module") or ""
        notes = parity.get("notes") or ""
        citations = self.citations.get(address, [])
        scored: list[tuple[int, SourceDefinition]] = []
        for definition in self.definitions:
            score = self._definition_score(definition, semantic_name, module, notes, citations)
            if score >= 20:
                scored.append((score, definition))
        scored.sort(
            key=lambda item: (
                item[1].is_test,
                -item[0],
                len(item[1].name),
                item[1].path,
                item[1].line,
            )
        )

        seen: set[tuple[str, int]] = set()
        mappings: list[dict[str, Any]] = []
        for score, definition in scored:
            key = (definition.path, definition.line)
            if key in seen:
                continue
            seen.add(key)
            mapping = self._source_snippet(definition)
            mapping["score"] = score
            mapping["citations"] = [
                {"line": citation.line, "text": citation.text}
                for citation in citations
                if citation.path == definition.path
            ]
            mappings.append(mapping)
            production_count = sum(not item["is_test"] for item in mappings)
            test_count = sum(item["is_test"] for item in mappings)
            if production_count >= 10 and test_count >= 2:
                break
        production = [mapping for mapping in mappings if not mapping["is_test"]]
        for index, mapping in enumerate(production):
            actual = _normalise_symbol(mapping["symbol"])
            wanted = _normalise_symbol(semantic_name)
            if index == 0:
                relationship = "primary suggested implementation"
            elif actual == wanted:
                relationship = "same-name implementation candidate"
            elif Path(mapping["path"]).stem == module:
                relationship = "possible decomposed piece"
            elif mapping["citations"]:
                relationship = "address-linked supporting code"
            else:
                relationship = "suggested supporting code"
            mapping["relationship"] = relationship
        for mapping in mappings:
            if mapping["is_test"]:
                mapping["relationship"] = "test-only evidence"
        self._mapping_cache[address] = mappings
        return mappings

    def explicit_mapping_for(self, address: int) -> dict[str, Any] | None:
        """Resolve a reviewed manifest record to source snippets."""
        raw = self.explicit_mappings.get(address)
        if raw is None:
            return None
        resolved = {key: value for key, value in raw.items() if key != "rust"}
        resolved_rust: list[dict[str, Any]] = []
        for link in raw.get("rust", []):
            path = link.get("path", "")
            display_symbol = link.get("symbol", "")
            function_name = display_symbol.rsplit("::", 1)[-1]
            definition = next(
                (
                    candidate
                    for candidate in self.definitions
                    if candidate.path == path and candidate.name == function_name
                ),
                None,
            )
            item = dict(link)
            item["display_symbol"] = display_symbol
            if definition is None:
                item.update(
                    {
                        "symbol": display_symbol,
                        "source_missing": True,
                        "source": "",
                        "git": self._git_for_path(path) if path else {},
                    }
                )
            else:
                snippet = self._source_snippet(definition)
                snippet["symbol"] = display_symbol
                snippet["source_missing"] = False
                item.update(snippet)
                item["display_symbol"] = display_symbol
            resolved_rust.append(item)
        resolved["rust"] = resolved_rust
        resolved["manifest_path"] = "analysis/port-map.jsonl"
        return resolved

    def _assembly_for(self, start: int, end: int) -> list[dict[str, Any]]:
        lo = bisect.bisect_left(self.asm_addresses, start)
        hi = bisect.bisect_left(self.asm_addresses, end)
        rows: list[dict[str, Any]] = []
        for line in self.asm_lines[lo:hi]:
            item = dict(line)
            item["address_hex"] = f"{line['address']:08X}"
            item["covered"] = line["address"] in self.coverage
            item["target_known"] = line["target"] in self.function_by_address
            rows.append(item)
        return rows

    def summary(self) -> dict[str, Any]:
        game = [row for row in self.functions if row["class"] == "game"]
        parity_rows = [row for row in game if row["address"] in self.parity]
        explicit = sum(row["address"] in self.explicit_mappings for row in game)
        citation_ported = sum(row["citation_ported"] for row in game)
        citation_documented = sum(row["citation_documented"] for row in game)
        citation_oracle = sum(row["citation_oracle"] for row in game)
        hit = sum(row["coverage_hit"] for row in game)
        gaps = sum(row["citation_status"] == "gap" for row in game)
        full = sum(row["port_depth"] == "full" for row in parity_rows)
        platform = sum(row["port_depth"] == "platform" for row in parity_rows)
        load_bytes = int(self.metadata["header"]["load_image_bytes"])
        listing_path = self.root / "analysis/disasm/majik/raw/majik.ndisasm.asm"
        return {
            "project": "QMajik",
            "binary": {
                "name": "MAJIK.EXE",
                "sha256": self.metadata["sha256"],
                "file_bytes": self.metadata["file_bytes"],
                "load_image_bytes": load_bytes,
                "listing_present": listing_path.exists(),
            },
            "git": self.git,
            "metrics": {
                "game_functions": len(game),
                "explicitly_mapped_functions": explicit,
                "explicitly_mapped_percent": _percent(explicit, len(game)),
                "unmapped_functions": len(game) - explicit,
                "citation_ported": citation_ported,
                "citation_ported_percent": _percent(citation_ported, len(game)),
                "citation_documented": citation_documented,
                "citation_oracle": citation_oracle,
                "citation_gaps": gaps,
                "semantic_symbols": len(parity_rows),
                "semantic_symbols_percent": _percent(len(parity_rows), len(game)),
                "full_depth_symbols": full,
                "platform_symbols": platform,
                "coverage_hit_functions": hit,
                "coverage_hit_percent": _percent(hit, len(game)),
                "coverage_block_entries": len(self.coverage),
                "coverage_scenarios": len(self.scenario_coverage),
                "address_map_sections": len(self.map_sections),
                "static_call_edges": sum(len(targets) for targets in self.call_edges.values()),
                "unresolved_direct_call_targets": sum(
                    len(targets) for targets in self.unresolved_direct_calls.values()
                ),
                "indirect_call_sites": sum(self.indirect_call_counts.values()),
            },
            "warnings": [
                "Function boundaries and game/library classes come from a heuristic census.",
                "Only reviewed records in analysis/port-map.jsonl count as mapped; name and citation matches are suggestions.",
                "Coverage files contain executed original block-entry addresses, not full instruction coverage.",
            ],
        }

    def assembly_map(self) -> dict[str, Any]:
        image_end = int(self.metadata["header"]["load_image_bytes"])
        byte_totals: dict[str, int] = {}
        for section in self.map_sections:
            byte_totals[section["kind"]] = byte_totals.get(section["kind"], 0) + section["size"]
        data_conflicts = [
            address
            for section in self.map_sections
            for address in section.get("coverage_conflicts", [])
        ]
        return {
            "start": 0,
            "end": image_end,
            "size": image_end,
            "row_bytes": 0x1000,
            "data_boundary": DATA_REGION_START,
            "sections": self.map_sections,
            "byte_totals": byte_totals,
            "data_region_coverage_conflicts": data_conflicts,
            "warnings": [
                "Candidate function boundaries below 0x44000 come from the heuristic census.",
                "The 0x44000 data boundary is coarse; tables and strings inside it are not yet split.",
                "Captured execution inside the coarse data region is surfaced as a classification conflict.",
                "Only analysis/port-map.jsonl records are colored as explicitly mapped; Rust citations remain suggestions.",
            ],
        }

    def function_list(
        self,
        *,
        query: str = "",
        status: str = "",
        module: str = "",
        coverage: str = "",
        include_library: bool = False,
    ) -> list[dict[str, Any]]:
        query = query.lower().strip()
        rows: list[dict[str, Any]] = []
        for row in self.functions:
            if not include_library and row["class"] != "game":
                continue
            if query and query not in " ".join(
                (row["flat_hex"], row["seg_off"], row["semantic_name"], row["module"])
            ).lower():
                continue
            if status == "explicitly-mapped" and not row["explicitly_mapped"]:
                continue
            if status == "not-explicitly-mapped" and row["explicitly_mapped"]:
                continue
            if (
                status
                and status not in {"explicitly-mapped", "not-explicitly-mapped"}
                and row["citation_status"] != status
                and row["port_status"] != status
            ):
                continue
            if module and row["module"] != module:
                continue
            if coverage == "hit" and not row["coverage_hit"]:
                continue
            if coverage == "dark" and row["coverage_hit"]:
                continue
            rows.append(dict(row))
        return rows

    def function_detail(self, address: int) -> dict[str, Any] | None:
        cached = self._detail_cache.get(address)
        if cached is not None:
            return cached
        row = self.function_by_address.get(address)
        if row is None:
            return None
        end = address + row["size"]
        scenarios = self._scenario_names(address, end)
        asm = self._assembly_for(address, end)
        detail = {
            **dict(row),
            "end": end,
            "end_hex": f"0x{end:05x}",
            "assembly": asm,
            "assembly_instruction_count": len(asm),
            "covered_block_entries": sum(line["covered"] for line in asm),
            "coverage_scenarios": scenarios,
            "explicit_mapping": self.explicit_mapping_for(address),
            "source_mappings": self.source_mappings(address),
            "source_citations": [
                {"path": citation.path, "line": citation.line, "text": citation.text}
                for citation in self.citations.get(address, [])
            ],
            "call_graph": self.call_graph_for(address),
        }
        self._detail_cache[address] = detail
        return detail


class DashboardHandler(BaseHTTPRequestHandler):
    server: "DashboardServer"

    def log_message(self, fmt: str, *args: object) -> None:
        print(f"{self.address_string()} - {fmt % args}")

    def _json(self, payload: Any, status: HTTPStatus = HTTPStatus.OK) -> None:
        body = json.dumps(payload, separators=(",", ":"), ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _static(self, relative: str) -> None:
        path = (STATIC_DIR / relative).resolve()
        if STATIC_DIR.resolve() not in path.parents or not path.is_file():
            self.send_error(HTTPStatus.NOT_FOUND)
            return
        body = path.read_bytes()
        content_type = mimetypes.guess_type(path.name)[0] or "application/octet-stream"
        self.send_response(HTTPStatus.OK)
        self.send_header("Content-Type", f"{content_type}; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        parsed = urlparse(self.path)
        if parsed.path == "/":
            self._static("index.html")
            return
        if parsed.path in ("/dashboard.css", "/dashboard.js"):
            self._static(parsed.path.lstrip("/"))
            return
        if parsed.path == "/api/summary":
            self._json(self.server.index.summary())
            return
        if parsed.path == "/api/map":
            self._json(self.server.index.assembly_map())
            return
        if parsed.path == "/api/functions":
            query = parse_qs(parsed.query)
            self._json(
                self.server.index.function_list(
                    query=query.get("q", [""])[0],
                    status=query.get("status", [""])[0],
                    module=query.get("module", [""])[0],
                    coverage=query.get("coverage", [""])[0],
                    include_library=query.get("library", ["0"])[0] == "1",
                )
            )
            return
        if parsed.path.startswith("/api/functions/"):
            raw_address = parsed.path.rsplit("/", 1)[-1]
            try:
                address = int(raw_address, 0)
            except ValueError:
                self._json({"error": "invalid address"}, HTTPStatus.BAD_REQUEST)
                return
            detail = self.server.index.function_detail(address)
            if detail is None:
                self._json({"error": "function not found"}, HTTPStatus.NOT_FOUND)
            else:
                self._json(detail)
            return
        self.send_error(HTTPStatus.NOT_FOUND)

    def do_POST(self) -> None:  # noqa: N802 - BaseHTTPRequestHandler API
        if urlparse(self.path).path != "/api/refresh":
            self.send_error(HTTPStatus.NOT_FOUND)
            return
        self.server.index.refresh()
        self._json(self.server.index.summary())


class DashboardServer(ThreadingHTTPServer):
    def __init__(self, address: tuple[str, int], index: DashboardIndex) -> None:
        self.index = index
        super().__init__(address, DashboardHandler)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument(
        "--summary",
        action="store_true",
        help="print the indexed summary as JSON instead of starting the server",
    )
    args = parser.parse_args()

    index = DashboardIndex(ROOT)
    if args.summary:
        print(json.dumps(index.summary(), indent=2))
        return

    server = DashboardServer((args.host, args.port), index)
    print(f"QMajik progress dashboard: http://{args.host}:{args.port}/")
    print("Press Ctrl-C to stop.")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
