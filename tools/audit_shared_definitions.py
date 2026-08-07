#!/usr/bin/env python3
"""Reject copied shared layouts, globals, constants, and opaque filenames.

This is a source-ownership audit, not a C compiler.  It deliberately checks
the failure modes that occurred during recovery while leaving ABI validation
to Turbo C/TLINK and tools/verify_exact.sh.
"""

from __future__ import print_function

import collections
import functools
import re
import sys
from pathlib import Path

from struct_fields import parse_file


ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "recomp" / "source"
SOURCE_SUFFIXES = {".c", ".C", ".h", ".H"}

OPAQUE_FILENAME = re.compile(
    r"^(?:c[0-9a-f]{3,}d?|efx[0-9a-f]+)\.[cC]$", re.IGNORECASE
)
STRUCT_START = re.compile(r"\bstruct\s+([A-Za-z_]\w*)\s*\{")
DEFINE = re.compile(r"^\s*#\s*define\s+([A-Z][A-Z0-9_]*)\b")
HEX_LITERAL = re.compile(r"\b0[xX][0-9a-fA-F]+[uUlL]*\b")
INLINED_BEGIN = re.compile(
    r"/\* ===== Begin inlined source: ([^ ]+\.[cC]) ===== \*/"
)
INLINED_END = re.compile(
    r"/\* ===== End inlined source: ([^ ]+\.[cC]) ===== \*/"
)

# These names configure fragment inclusion; they are not shared numeric
# constants.  Their repeated definitions are the include-fragment equivalent
# of compiler command-line selectors.
SELECTOR_MACROS = {
    "QMAJIK_FAR_STRING_IMPLEMENTATION",
    "QMAJIK_GAMESTATE_H",
    "QMAJIK_GAME_DATA_BASE",
    "QMAJIK_PART",
    "QMAJIK_SEGMENT",
    "QMAJIK_TURBO_CALL_HEADER",
    "QMAJIK_TYPE_BYTES",
}

INTENTIONAL_LAYOUT_EQUIVALENCE = {
    frozenset(
        {
            "cell_list_data_layout",
            "interaction_record",
            "counted_record",
            "record_slot",
            "reference_source_slot",
        }
    ),
    frozenset({"name_entry", "id_kind"}),
    frozenset({"viewport_type", "sequence_kind"}),
    frozenset({"timed_event", "ai_result", "filter_result"}),
    frozenset({"handslot_route", "direction_link", "reaction_requirement"}),
}

ACTOR_FIELDS = {
    "effects", "leader", "quarry", "stats", "inventory",
    "equipment_slots", "pending_action", "stored_moves", "variant",
    "kind_index", "level", "armour", "shield", "row", "column",
    "state_flags", "glyph", "temperament", "modes",
}
ITEM_FIELDS = {
    "level", "quality", "appearance", "grade", "row", "column",
    "variant", "flags", "kind", "item_class", "effects",
}
EFFECT_FIELDS = {"kind", "handler", "flags", "tag", "strength", "magnitude"}
GAME_STATE_FIELDS = {
    "chosen_rubble_glyph", "view_columns", "view_rows", "column_steps",
    "row_steps", "direction_turns", "glyph_echo", "map_showing",
    "help_and_message_storage", "view_run_image", "view_region_buffer",
    "grid", "reserved_runtime_pointer", "view_wipe_image", "view_top",
    "view_left", "view_transition_state", "game_clock", "dungeon_level",
    "event_allocator_state", "shown_top", "shown_left",
    "event_queue_prefix", "event_queue", "focus_actor", "message_line",
    "screen_cells", "creature_list", "hero",
}
GAME_STATE_OFFSET_MARKERS = {
    "QMAJIK_GRID_POINTER_OFFSET",
    "QMAJIK_TERRAIN_POINTER_OFFSET",
    "QMAJIK_ACTIVE_ACTOR_OFFSET",
    "QMAJIK_HERO_POINTER_OFFSET",
    "QMAJIK_DUNGEON_LEVEL_OFFSET",
}


def source_files():
    return sorted(
        path for path in SOURCE.iterdir()
        if path.is_file() and path.suffix in SOURCE_SUFFIXES
    )


@functools.lru_cache(maxsize=None)
def source_line_origins(path):
    """Map consolidated physical lines back to their former source section."""
    origins = {}
    stack = [[path.name, 0]]
    for number, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
        begin = INLINED_BEGIN.search(line)
        if begin:
            stack[-1][1] += 1
            origins[number] = (stack[-1][0], stack[-1][1])
            stack.append([begin.group(1), 0])
            continue
        end = INLINED_END.search(line)
        if end:
            if len(stack) == 1 or stack[-1][0] != end.group(1):
                raise ValueError("unbalanced inlined-source marker in %s:%d" %
                                 (path, number))
            stack.pop()
            origins[number] = (stack[-1][0], stack[-1][1])
            continue
        stack[-1][1] += 1
        origins[number] = (stack[-1][0], stack[-1][1])
    if len(stack) != 1:
        raise ValueError("unterminated inlined-source marker in %s" % path)
    return origins


def mask_comments_and_literals(text):
    """Replace comments and quoted contents while preserving line breaks."""
    result = []
    index = 0
    state = "code"
    while index < len(text):
        char = text[index]
        following = text[index + 1] if index + 1 < len(text) else ""
        if state == "code":
            if char == "/" and following == "*":
                result.extend("  ")
                index += 2
                state = "block"
                continue
            if char == "/" and following == "/":
                result.extend("  ")
                index += 2
                state = "line"
                continue
            if char == '"':
                result.append(" ")
                index += 1
                state = "string"
                continue
            if char == "'":
                result.append(" ")
                index += 1
                state = "character"
                continue
            result.append(char)
            index += 1
            continue
        if state == "block":
            if char == "*" and following == "/":
                result.extend("  ")
                index += 2
                state = "code"
            else:
                result.append("\n" if char == "\n" else " ")
                index += 1
            continue
        if state == "line":
            result.append("\n" if char == "\n" else " ")
            index += 1
            if char == "\n":
                state = "code"
            continue
        if char == "\\" and index + 1 < len(text):
            result.extend("  ")
            index += 2
        elif ((state == "string" and char == '"') or
              (state == "character" and char == "'")):
            result.append(" ")
            index += 1
            state = "code"
        else:
            result.append("\n" if char == "\n" else " ")
            index += 1
    return "".join(result)


def structures(path):
    text = mask_comments_and_literals(path.read_text(errors="replace"))
    for match in STRUCT_START.finditer(text):
        depth = 1
        index = match.end()
        while depth and index < len(text):
            if text[index] == "{":
                depth += 1
            elif text[index] == "}":
                depth -= 1
            index += 1
        body = text[match.end():index - 1]
        physical_line = text.count("\n", 0, match.start()) + 1
        origin, origin_line = source_line_origins(path)[physical_line]
        yield {
            "file": path,
            "tag": match.group(1),
            "line": physical_line,
            "origin": origin,
            "origin_line": origin_line,
            "body": body,
            "fields": structure_fields(body),
        }


def structure_fields(body):
    fields = []
    for declaration in body.split(";"):
        declaration = declaration.strip()
        if not declaration or "{" in declaration:
            continue
        for declarator in declaration.split(","):
            before_array = declarator.split("[", 1)[0]
            identifiers = re.findall(r"[A-Za-z_]\w*", before_array)
            if identifiers:
                fields.append(identifiers[-1])
    return fields


def allowed_selector(name):
    return name in SELECTOR_MACROS


def drop_conditional_regions(text):
    """Keep only physically unconditional lines for the global audit."""
    output = []
    depth = 0
    for line in text.splitlines(True):
        stripped = line.lstrip()
        if re.match(r"#\s*(if|ifdef|ifndef)\b", stripped):
            depth += 1
            output.append("\n" if line.endswith("\n") else "")
        elif re.match(r"#\s*endif\b", stripped):
            depth = max(0, depth - 1)
            output.append("\n" if line.endswith("\n") else "")
        elif re.match(r"#\s*(else|elif)\b", stripped):
            output.append("\n" if line.endswith("\n") else "")
        elif depth:
            output.append("\n" if line.endswith("\n") else "")
        else:
            output.append(line)
    return "".join(output)


def top_level_statements(path):
    text = mask_comments_and_literals(
        drop_conditional_regions(path.read_text(errors="replace"))
    )
    lines = []
    for line in text.splitlines(True):
        lines.append("\n" if line.lstrip().startswith("#") else line)
    text = "".join(lines)

    statements = []
    current = []
    brace_depth = 0
    knr_header = False
    line_number = 1
    statement_line = 1
    for char in text:
        if char == "\n":
            line_number += 1
        if brace_depth:
            if char == "{":
                brace_depth += 1
            elif char == "}":
                brace_depth -= 1
            continue
        if char == "{":
            brace_depth = 1
            current = []
            knr_header = False
            statement_line = line_number
            continue
        if char == ";":
            statement = "".join(current) + ";"
            current = []
            if knr_header:
                statement_line = line_number
                continue
            if re.search(
                r"\)[\s\r\n]+[A-Za-z_][\w\s*]*(?:\[[^]]*\])?"
                r"[\s\r\n]*$", statement[:-1]
            ):
                knr_header = True
                statement_line = line_number
                continue
            statements.append((statement_line, statement))
            statement_line = line_number
            continue
        if not current and not char.isspace():
            statement_line = line_number
        current.append(char)
    return statements


def unconditional_external_storage(path):
    definitions = []
    for line, statement in top_level_statements(path):
        compact = " ".join(statement.split())
        if not compact or compact == ";":
            continue
        if re.search(r"\b(extern|typedef|static)\b", compact):
            continue
        if "(" in compact:
            continue
        declaration = compact[:-1].split("=", 1)[0]
        identifiers = re.findall(
            r"[A-Za-z_]\w*", re.sub(r"\[[^]]*\]", " ", declaration)
        )
        if identifiers:
            definitions.append((identifiers[-1], line))
    return definitions


def main():
    errors = []
    paths = source_files()

    opaque = [path.name for path in paths if OPAQUE_FILENAME.match(path.name)]
    if opaque:
        errors.append("opaque recovered filenames: " + ", ".join(opaque))

    all_structures = []
    tags = collections.defaultdict(list)
    seen_structures = set()
    for path in paths:
        for record in structures(path):
            identity = (record["origin"], record["origin_line"], record["tag"])
            if identity in seen_structures:
                continue
            seen_structures.add(identity)
            all_structures.append(record)
            tags[record["tag"]].append(record)
    duplicate_tags = {tag: rows for tag, rows in tags.items() if len(rows) > 1}
    for tag, rows in sorted(duplicate_tags.items()):
        locations = ", ".join(
            "%s:%d" % (row["origin"], row["origin_line"]) for row in rows
        )
        errors.append("duplicate struct tag %s: %s" % (tag, locations))

    partial_clones = []
    for record in all_structures:
        if record["file"].suffix not in {".c", ".C"}:
            continue
        fields = set(record["fields"])
        reasons = []
        if {"next", "previous"}.issubset(fields):
            reasons.append("intrusive link header")
        if len(fields & ACTOR_FIELDS) >= 5:
            reasons.append("actor record")
        if len(fields & ITEM_FIELDS) >= 5:
            reasons.append("item record")
        if len(fields & EFFECT_FIELDS) >= 5:
            reasons.append("effect record")
        if len(fields & GAME_STATE_FIELDS) >= 3:
            reasons.append("game-state record")
        if len(set(re.findall(r"QMAJIK_[A-Z0-9_]+", record["body"])) &
               GAME_STATE_OFFSET_MARKERS) >= 1:
            reasons.append("offset-based game-state view")
        if reasons:
            partial_clones.append((record, sorted(set(reasons))))
    for record, reasons in partial_clones:
        errors.append(
            "%s:%d partial shared layout %s (%s)" % (
                record["file"].name, record["line"], record["tag"],
                ", ".join(reasons),
            )
        )

    parsed = collections.defaultdict(list)
    for path in sorted(SOURCE.glob("*.[cC]")):
        for row in parse_file(path):
            parsed[(row["file"], row["struct"])].append(row)
    layouts = collections.defaultdict(list)
    for key, rows in parsed.items():
        signature = tuple((row["offset"], row["size"]) for row in rows)
        layouts[signature].append(key)
    equivalent_groups = []
    for keys in layouts.values():
        if len(keys) < 2:
            continue
        names = frozenset(key[1] for key in keys)
        equivalent_groups.append(names)
        intentional = any(
            names.issubset(known_group)
            for known_group in INTENTIONAL_LAYOUT_EQUIVALENCE
        )
        if len(names) > 1 and not intentional:
            errors.append(
                "unexpected equal-layout structs: " + ", ".join(sorted(names))
            )

    macros = collections.defaultdict(list)
    for path in paths:
        origins = source_line_origins(path)
        for number, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
            match = DEFINE.match(line)
            if match:
                location = origins[number]
                if location not in macros[match.group(1)]:
                    macros[match.group(1)].append(location)
    repeated_cross_file = {
        name: locations for name, locations in macros.items()
        if len({location[0] for location in locations}) > 1
    }
    repeated_constants = {
        name: locations for name, locations in repeated_cross_file.items()
        if not allowed_selector(name)
    }
    for name, locations in sorted(repeated_constants.items()):
        errors.append(
            "repeated shared macro %s: %s" % (
                name,
                ", ".join("%s:%d" % item for item in locations),
            )
        )

    legacy_layout_sites = []
    for path in paths:
        for number, line in enumerate(
            path.read_text(errors="replace").splitlines(), 1
        ):
            if "QMAJIK_GAME_INITIALIZATION_DATA_LAYOUT" in line:
                legacy_layout_sites.append((path.name, number))
    if legacy_layout_sites:
        errors.append(
            "legacy conditional game-data layouts: " +
            ", ".join("%s:%d" % item for item in legacy_layout_sites)
        )

    data_accessor_sites = macros.get("QMAJIK_GAME_DATA_ADDRESS", [])
    if (len(data_accessor_sites) != 1 or
            data_accessor_sites[0][0] != "gstate.h"):
        errors.append(
            "canonical game-data accessor owner changed: " +
            (", ".join("%s:%d" % item for item in data_accessor_sites)
             or "missing")
        )

    storage = collections.defaultdict(list)
    for path in sorted(SOURCE.glob("*.[cC]")):
        for name, line in unconditional_external_storage(path):
            storage[name].append((path.name, line))
    duplicate_storage = {
        name: locations for name, locations in storage.items()
        if len(locations) > 1
    }
    for name, locations in sorted(duplicate_storage.items()):
        errors.append(
            "duplicate unconditional external storage %s: %s" % (
                name,
                ", ".join("%s:%d" % item for item in locations),
            )
        )

    # Generated serialized payloads intentionally use hexadecimal bytes.
    # In human-authored C, hexadecimal belongs in a named bit-mask define;
    # addresses remain hexadecimal in comments, which masking removes here.
    unnamed_hex = []
    for path in sorted(SOURCE.glob("*.c")):
        text = path.read_text(errors="replace")
        masked = mask_comments_and_literals(text)
        original_lines = text.splitlines()
        origins = source_line_origins(path)
        for number, line in enumerate(masked.splitlines(), 1):
            origin = origins[number][0]
            if origin == "typedata.c" or Path(origin).suffix == ".C":
                continue
            if not HEX_LITERAL.search(line):
                continue
            if DEFINE.match(line):
                continue
            unnamed_hex.append((path.name, number, original_lines[number - 1]))
    for name, number, line in unnamed_hex:
        errors.append(
            "%s:%d unnamed executable hexadecimal literal: %s" % (
                name, number, line.strip(),
            )
        )

    print("shared-definition audit")
    print("  opaque contextual filenames: %d" % len(opaque))
    print("  struct tags: %d; duplicate tags: %d" %
          (len(tags), len(duplicate_tags)))
    print("  partial canonical layouts in C fragments: %d" % len(partial_clones))
    print("  intentional equal-layout semantic groups: %d" %
          len(equivalent_groups))
    print("  repeated shared constant macros: %d" % len(repeated_constants))
    print("  intentional selector/guard macro names: %d" %
          (len(repeated_cross_file) - len(repeated_constants)))
    print("  legacy conditional game-data layouts: %d" %
          len(legacy_layout_sites))
    print("  canonical game-data accessor definitions: %d" %
          len(data_accessor_sites))
    print("  duplicate unconditional external storage names: %d" %
          len(duplicate_storage))
    print("  unnamed executable hexadecimal literals: %d" % len(unnamed_hex))

    if errors:
        for error in errors:
            print("FAIL: " + error, file=sys.stderr)
        return 1
    print("PASS: shared definitions have one source owner")
    return 0


if __name__ == "__main__":
    sys.exit(main())
