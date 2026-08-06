#!/usr/bin/env python3
"""Generate canonical function API headers for the recovered C sources.

The original translation units declared callees independently, often with an
old-style ``function()`` declaration.  That was sufficient for Turbo C but it
leaves editors with thousands of disconnected declarations.  This generator
uses the recovered function definitions and program manifest to give every
game function one header owner.  Functions with more than one recovered
definition, and K&R definitions whose calling sequence is intentionally part
of the reconstruction, retain an unprototyped C89 declaration.
"""

from __future__ import annotations

import argparse
import collections
import json
import pathlib
import re
import subprocess
from dataclasses import dataclass


ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_ROOT = ROOT / "recomp" / "source"
MANIFEST_ROOT = ROOT / "recomp" / "manifests"
PROGRAM = ROOT / "recomp" / "program.json"
ABI_MANIFEST = ROOT / "recomp" / "function-api-abi.json"

UNIT_ORDER = [
    "gameinit", "mapall", "cellrm", "worldsys", "actorsys", "menuall",
    "commands", "itemcmd", "typeall", "statall", "effacts", "navall",
    "fightall", "itemall", "poolmem", "parley", "display", "statview",
    "deitysys",
]

UNIT_HEADERS = {
    "gameinit": "initapi.h",
    "mapall": "mapapi.h",
    "cellrm": "cellapi.h",
    "worldsys": "wrldapi.h",
    "actorsys": "actapi.h",
    "menuall": "menuapi.h",
    "commands": "cmdapi.h",
    "itemcmd": "itcapi.h",
    "typeall": "typeapi.h",
    "statall": "effapi.h",
    "effacts": "efxapi.h",
    "navall": "navapi.h",
    "fightall": "cmbtapi.h",
    "itemall": "itemapi.h",
    "poolmem": "poolapi.h",
    "parley": "parlapi.h",
    "display": "dspapi.h",
    "statview": "statapi.h",
    "deitysys": "godapi.h",
}

UNIT_CALL_HEADERS = {
    "gameinit": "gicall.h",
    "mapall": "mapcall.h",
    "cellrm": "cellcall.h",
    "worldsys": "wldcall.h",
    "actorsys": "actcall.h",
    "menuall": "mnucall.h",
    "commands": "cmdcall.h",
    "itemcmd": "itccall.h",
    "typeall": "typcall.h",
    "statall": "stacall.h",
    "effacts": "efxcall.h",
    "navall": "navcall.h",
    "fightall": "cmbcall.h",
    "itemall": "itmcall.h",
    "poolmem": "polcall.h",
    "parley": "prlcall.h",
    "display": "dspcall.h",
    "statview": "stvcall.h",
    "deitysys": "godcall.h",
}

# A few recovered callers deliberately observed only part of a return value.
# Keep those Turbo C declarations local to the generated translation-unit API;
# the semantic headers used by Clang still expose the definition's real type.
TURBO_UNIT_PROTOTYPE_OVERRIDES = {
    ("cellrm", "find_visible_actor"): "int find_visible_actor();",
    ("effacts", "adjust_scrolling_view"): "int adjust_scrolling_view();",
    ("itemall", "adjust_scrolling_view"): "int adjust_scrolling_view();",
    ("itemcmd", "find_visible_actor"): "int find_visible_actor();",
    ("mapall", "strlen"): "int strlen(char far *text);",
    ("parley", "find_visible_actor"): "int find_visible_actor();",
    ("poolmem", "find_visible_actor"): "int find_visible_actor();",
    ("statall", "apply_record_delta"): (
        "int apply_record_delta(qmajik_actor far *from, "
        "qmajik_actor far *to);"
    ),
    ("typeall", "find_visible_actor"): "int find_visible_actor();",
}

UNIT_TITLES = {
    "gameinit": "game initialization",
    "mapall": "map generation",
    "cellrm": "map cells and spatial lists",
    "worldsys": "world data and item definitions",
    "actorsys": "actors and actor behavior",
    "menuall": "menus, inventory, and equipment",
    "commands": "player commands",
    "itemcmd": "item commands and invocation",
    "typeall": "master type dispatch",
    "statall": "status-effect records",
    "effacts": "effect actions",
    "navall": "navigation and interaction",
    "fightall": "combat and collision",
    "itemall": "item effects and hazards",
    "poolmem": "pool allocation and intrusive lists",
    "parley": "parley and exchange",
    "display": "graphics and text display",
    "statview": "character status display",
    "deitysys": "deities, events, and time",
}

PUBLIC_HEADER_FUNCTIONS: set[str] = set()

# These interfaces require their full parameter types under Turbo C because
# they trigger a recovered width or near-to-far conversion at the call site.
FORCE_TYPED_PROTOTYPES = {
    "accumulate_record_value",
    "add_text_list_entry",
    "adjust_scrolling_view",
    "advance_calendar_clock",
    "apply_action_at_position",
    "apply_current_action_pair",
    "apply_pair_at_actor_position",
    "apply_pair_at_compact_position",
    "apply_poison_damage",
    "blink_map_position",
    "check_gem_win_condition",
    "choose_random_action",
    "clear_other_flags",
    "create_creature",
    "create_event_record",
    "decay_record",
    "dispatch_acting_item_failure",
    "dispatch_acting_item_success",
    "dispatch_acting_item_success_alt",
    "dispatch_item_action",
    "draw_time",
    "draw_game_text_at",
    "draw_game_text",
    "find_record_by_kind",
    "find_record_by_tag",
    "format_corpse_name",
    "gather_square_records",
    "help_screen",
    "initialize_level",
    "inspect_current_cell",
    "load_reaction_resource",
    "mark_square",
    "open_options_menu",
    "place_cell_payload",
    "place_near_actor",
    "pick_menu_object",
    "populate_actors",
    "redraw_current_game_screen",
    "report_cell_group_failure",
    "reset_square",
    "run_to_hit_handlers",
    "select_ability_from_menu",
    "select_menu_list_record",
    "set_square_kind",
    "show_cursed_item_message",
    "show_wall_collision_message",
    "spawn_timed_context_effect",
    "spread_map_effect",
    "strcat",
    "strcpy",
    "take_holder_of_creature",
    "take_holder_of_item",
    "trigger_cell_transition",
    "try_actor_direction_fallbacks",
    "unlink_and_recycle_record",
    "update_actor_directed_walk",
    "update_active_record_value",
    "write_message_line",
}

# Additional old-style exceptions discovered after the captured ABI manifest.
# All current direct-call exceptions are already represented by that manifest.
ABI_UNPROTOTYPED = set()

RUNTIME_TYPED_PROTOTYPES = {
    "__abs__": "int __abs__(int operand);",
    "farmalloc": "void far *farmalloc(unsigned long bytes);",
    "itoa": "char far *itoa(int value, char far *text, int radix);",
    "sprintf": (
        "int sprintf(char far *destination, const char far *format, ...);"
    ),
}

CANONICAL_PROTOTYPE_OVERRIDES = {
    "apply_record_delta": (
        "QMAJIK_RECORD_DELTA_RETURN apply_record_delta(qmajik_actor far *from, "
        "qmajik_actor far *to);"
    ),
    "attach_item_effect": (
        "QMAJIK_ATTACH_EFFECT_RETURN attach_item_effect();"
    ),
    "report_cell_group_failure": (
        "int report_cell_group_failure(char far *message);"
    ),
}

PRIVATE_RUNTIME_NAMES = {"_fgetc", "fclose", "fgetc", "fopen"}

COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)
DEFINITION_RE = re.compile(
    r"(?m)^([A-Za-z_][A-Za-z0-9_ \t]*"
    r"(?:\*+[A-Za-z0-9_ \t]*)*[A-Za-z_][A-Za-z0-9_]*"
    r"\s*\([^;{}]*?\))\s*\r?\n"
    r"(?:((?:[^#{}]*?;\s*\r?\n)+))?\{"
)
EXTERN_FUNCTION_RE = re.compile(
    r"(?ms)^extern[ \t]+([^;]+?(?:\([^;]*?\))[^;]*?)"
    r"[ \t]*;[ \t]*(?:/\*[^\r\n]*\*/[ \t]*)?\r?$"
)
DIRECT_FUNCTION_RE = re.compile(
    r"^[^()]*?\b([A-Za-z_]\w*)\s*\("
)


@dataclass(frozen=True)
class Definition:
    name: str
    source: pathlib.Path
    signature: str
    return_type: str
    knr_declarations: str | None


def mask_comments(text: str) -> str:
    return COMMENT_RE.sub(
        lambda match: "".join("\n" if char == "\n" else " "
                              for char in match.group()),
        text,
    )


def normalize(text: str) -> str:
    return " ".join(text.split())


def function_name(declaration: str) -> str | None:
    match = DIRECT_FUNCTION_RE.match(declaration)
    return match.group(1) if match else None


def parse_definitions() -> dict[str, list[Definition]]:
    definitions: dict[str, list[Definition]] = collections.defaultdict(list)
    for source in sorted(SOURCE_ROOT.glob("*.c")):
        text = mask_comments(source.read_text(errors="surrogateescape"))
        for match in DEFINITION_RE.finditer(text):
            signature = normalize(match.group(1))
            name = function_name(signature)
            if name is None:
                continue
            return_type = normalize(signature[:signature.find(name)])
            definitions[name].append(
                Definition(
                    name=name,
                    source=source,
                    signature=signature,
                    return_type=return_type,
                    knr_declarations=(normalize(match.group(2))
                                      if match.group(2) else None),
                )
            )
    return definitions


def simple_typedefs() -> dict[str, str]:
    candidates: dict[str, set[str]] = collections.defaultdict(set)
    typedef_re = re.compile(
        r"(?m)^typedef[ \t]+([^;{}\r\n]+?)[ \t]+([A-Za-z_]\w*)"
        r"[ \t]*;[ \t]*\r?$"
    )
    for source in sorted(SOURCE_ROOT.glob("*.c")):
        text = mask_comments(source.read_text(errors="surrogateescape"))
        for match in typedef_re.finditer(text):
            base = normalize(match.group(1))
            alias = match.group(2)
            if "(" in base or "[" in base:
                continue
            candidates[alias].add(base)
        tagged_re = re.compile(
            r"typedef\s+(struct|union|enum)\s+([A-Za-z_]\w*)\s*"
            r"\{.*?\}\s*([A-Za-z_]\w*)\s*;",
            re.S,
        )
        for match in tagged_re.finditer(text):
            candidates[match.group(3)].add(
                f"{match.group(1)} {match.group(2)}"
            )
    return {
        alias: next(iter(bases))
        for alias, bases in candidates.items()
        if len(bases) == 1
    }


def canonicalize_aliases(text: str, aliases: dict[str, str]) -> str:
    result = text
    for _ in range(12):
        changed = False
        for alias in sorted(aliases, key=len, reverse=True):
            replaced = re.sub(
                rf"(?<!struct )(?<!union )(?<!enum )\b{re.escape(alias)}\b",
                aliases[alias],
                result,
            )
            if replaced != result:
                result = replaced
                changed = True
        if not changed:
            break
    return normalize(result)


def manifest_owners() -> tuple[dict[tuple[str, int], list[str]],
                               dict[str, list[str]]]:
    program = json.loads(PROGRAM.read_text())
    by_offset: dict[tuple[str, int], list[str]] = collections.defaultdict(list)
    by_manifest: dict[str, list[str]] = collections.defaultdict(list)
    for unit in program["source_units"]:
        if "verification_manifest" not in unit:
            continue
        manifest = pathlib.Path(unit["verification_manifest"]).stem
        owner = pathlib.Path(unit["source"]).stem
        if owner not in UNIT_ORDER:
            continue
        if owner not in by_manifest[manifest]:
            by_manifest[manifest].append(owner)
        for offset in unit.get("image_offsets", []):
            key = (manifest, offset)
            if owner not in by_offset[key]:
                by_offset[key].append(owner)
    return by_offset, by_manifest


def definition_owners(definitions: dict[str, list[Definition]]) -> dict[str, str]:
    by_offset, by_manifest = manifest_owners()
    owners: dict[str, set[str]] = collections.defaultdict(set)
    metadata_cache: dict[str, dict[str, list[int]]] = {}

    for name, entries in definitions.items():
        for entry in entries:
            manifest = entry.source.stem
            if manifest not in metadata_cache:
                metadata_path = MANIFEST_ROOT / f"{manifest}.json"
                function_offsets: dict[str, list[int]] = collections.defaultdict(list)
                if metadata_path.exists():
                    data = json.loads(metadata_path.read_text())
                    for function in data.get("functions", []):
                        public = function.get("public", "")
                        if public.startswith("_"):
                            function_offsets[public[1:]].append(
                                function["image_offset"]
                            )
                metadata_cache[manifest] = function_offsets

            for offset in metadata_cache[manifest].get(name, []):
                owners[name].update(by_offset.get((manifest, offset), []))
            if not owners[name]:
                owners[name].update(by_manifest.get(manifest, []))
            if not owners[name] and manifest in UNIT_ORDER:
                owners[name].add(manifest)

    order = {unit: index for index, unit in enumerate(UNIT_ORDER)}
    return {
        name: min(group, key=lambda unit: order[unit])
        if group else "gameinit"
        for name, group in owners.items()
    }


def parameter_count(declaration: str, name: str) -> int | None:
    start = declaration.find("(", declaration.find(name) + len(name))
    end = declaration.rfind(")")
    if start < 0 or end < start:
        return None
    parameters = declaration[start + 1:end].strip()
    if not parameters:
        return None
    if parameters == "void":
        return 0
    depth = 0
    count = 1
    for char in parameters:
        if char == "(":
            depth += 1
        elif char == ")":
            depth -= 1
        elif char == "," and depth == 0:
            count += 1
    return count


def canonical_prototypes(
    definitions: dict[str, list[Definition]], aliases: dict[str, str],
    declarations: dict[str, list[str]],
) -> dict[str, str]:
    prototypes: dict[str, str] = {}
    manifest_old_style = set()
    if ABI_MANIFEST.exists():
        manifest_old_style.update(
            json.loads(ABI_MANIFEST.read_text()).get("unprototyped", [])
        )
    retained_old_style: set[str] = set()
    for header in UNIT_HEADERS.values():
        path = SOURCE_ROOT / header
        if not path.exists():
            continue
        text = path.read_text(errors="surrogateescape")
        retained_old_style.update(
            match.group(1)
            for match in re.finditer(
                r"(?m)^[^;\r\n]*\b([A-Za-z_]\w*)\(\);[ \t]*\r?$",
                text,
            )
        )

    for name, entries in definitions.items():
        canonical_returns = {
            canonicalize_aliases(entry.return_type, aliases)
            for entry in entries
        }
        return_type = sorted(canonical_returns)[0]
        signatures = {
            canonicalize_aliases(entry.signature, aliases)
            for entry in entries
        }
        has_old_style_caller = any(
            re.search(rf"\b{re.escape(name)}\s*\(\s*\)$", declaration)
            for declaration in declarations.get(name, [])
        )
        definition_arity = parameter_count(entries[0].signature, name)
        has_different_arity = any(
            (arity := parameter_count(declaration, name)) is not None and
            definition_arity is not None and arity != definition_arity
            for declaration in declarations.get(name, [])
        )
        if len(canonical_returns) != 1 or len(signatures) != 1 or \
                any(entry.knr_declarations is not None for entry in entries) or \
                ((has_old_style_caller or has_different_arity or
                  name in ABI_UNPROTOTYPED or
                  name in manifest_old_style or
                  name in retained_old_style) and
                 name not in FORCE_TYPED_PROTOTYPES):
            prototypes[name] = f"{return_type} {name}();"
        else:
            prototypes[name] = f"{next(iter(signatures))};"
    prototypes.update(CANONICAL_PROTOTYPE_OVERRIDES)
    for name, prototype in list(prototypes.items()):
        if name in FORCE_TYPED_PROTOTYPES or prototype.endswith("();"):
            continue
        parameter_start = prototype.find("(", prototype.find(name) + len(name))
        parameter_end = prototype.rfind(")")
        if parameter_start < 0 or parameter_end < parameter_start:
            continue
        declaration_head = prototype[:parameter_start].rstrip()
        parameters = prototype[parameter_start:parameter_end + 1]
        prototypes[name] = (
            f"{declaration_head} QMAJIK_CALL_PARAMS({parameters});"
        )
    return prototypes


def local_extern_declarations() -> dict[str, list[str]]:
    declarations: dict[str, list[str]] = collections.defaultdict(list)
    for source in sorted(SOURCE_ROOT.glob("*.[cC]")):
        text = source.read_text(errors="surrogateescape")
        for match in EXTERN_FUNCTION_RE.finditer(text):
            declaration = normalize(match.group(1))
            name = function_name(declaration)
            if name is not None:
                declarations[name].append(declaration)
    return declarations


def head_extern_declarations() -> dict[str, list[str]]:
    declarations: dict[str, list[str]] = collections.defaultdict(list)
    for source in sorted(SOURCE_ROOT.glob("*.[cC]")):
        relative = source.relative_to(ROOT)
        result = subprocess.run(
            ["git", "show", f"HEAD:{relative}"],
            cwd=ROOT,
            check=False,
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
        )
        if result.returncode != 0:
            continue
        text = result.stdout.decode(errors="surrogateescape")
        for match in EXTERN_FUNCTION_RE.finditer(text):
            declaration = normalize(match.group(1))
            name = function_name(declaration)
            if name is not None:
                declarations[name].append(declaration)
    return declarations


def capture_head_abi() -> None:
    definitions = parse_definitions()
    declarations = head_extern_declarations()
    aliases = simple_typedefs()
    unprototyped = set(ABI_UNPROTOTYPED)
    for name, entries in definitions.items():
        if len(entries) != 1 or entries[0].knr_declarations is not None:
            unprototyped.add(name)
            continue
        definition_arity = parameter_count(entries[0].signature, name)
        for declaration in declarations.get(name, []):
            arity = parameter_count(declaration, name)
            if arity is None or (definition_arity is not None and
                                 arity != definition_arity):
                unprototyped.add(name)
                break
    unprototyped.difference_update(FORCE_TYPED_PROTOTYPES)
    runtime = {}
    for name in sorted(set(declarations) - set(definitions)):
        return_type = runtime_return_type(name, declarations[name], aliases)
        runtime[name] = RUNTIME_TYPED_PROTOTYPES.get(
            name, f"{return_type} {name}();"
        )
    payload = {
        "schema": 1,
        "note": ("Functions retaining C89 unspecified parameter lists because "
                 "their recovered callers use default promotions or word-level "
                 "far-pointer ABI conventions."),
        "unprototyped": sorted(unprototyped),
        "runtime": runtime,
    }
    ABI_MANIFEST.write_text(json.dumps(payload, indent=2) + "\n")


def return_type_of(declaration: str, name: str) -> str:
    return normalize(declaration[:declaration.find(name)])


def runtime_return_type(name: str, declarations: list[str],
                        aliases: dict[str, str]) -> str:
    returns = [canonicalize_aliases(return_type_of(item, name), aliases)
               for item in declarations]
    pointer_returns = [item for item in returns if "*" in item]
    if pointer_returns:
        if any("far" in item for item in pointer_returns):
            return "void far *"
        return "void *"
    if any(item in {"double", "long double"} for item in returns):
        return "double"
    if any("long" in item for item in returns):
        return "unsigned long" if any("unsigned" in item for item in returns) \
            else "long"
    if any(item != "void" for item in returns):
        return "int"
    return "void"


def header_guard(header: str) -> str:
    return "QMAJIK_" + re.sub(r"[^A-Za-z0-9]", "_", header).upper()


def write_header(path: pathlib.Path, title: str, declarations: list[str]) -> None:
    guard = header_guard(path.name)
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        '#include "apitypes.h"',
        "",
        f"/* Canonical C89 declarations for {title}. */",
    ]
    lines.extend(declarations)
    lines.extend(["", "#endif", ""])
    path.write_text("\n".join(lines))


def render_game_prototype(name: str, prototype: str) -> str:
    if name == "strcat":
        return "\n".join([
            "#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION",
            prototype,
            "#else",
            "#ifdef __clang__",
            "#include <string.h>",
            "#else",
            "char far *strcat(char far *destination, const char far *source);",
            "#endif",
            "#endif",
        ])
    if name == "strcpy":
        return "\n".join([
            "#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION",
            prototype,
            "#else",
            "#ifdef __clang__",
            "#include <string.h>",
            "#else",
            "char far *strcpy(char far *destination, const char far *source);",
            "#endif",
            "#endif",
        ])
    if name == "strlen":
        return "\n".join([
            "#ifdef QMAJIK_FAR_STRING_IMPLEMENTATION",
            prototype,
            "#else",
            "#ifdef __clang__",
            "#include <string.h>",
            "#else",
            "unsigned int strlen(const char far *text);",
            "#endif",
            "#endif",
        ])
    return prototype


def source_translation_unit_text(unit: str) -> str:
    seen: set[pathlib.Path] = set()
    fragments: list[str] = []

    def visit(path: pathlib.Path) -> None:
        path = path.resolve()
        if path in seen or not path.is_file():
            return
        seen.add(path)
        text = path.read_text(errors="surrogateescape")
        fragments.append(text)
        for include in re.findall(
            r'(?m)^#[ \t]*include[ \t]+"([^"\r\n]+\.[cC])"', text
        ):
            visit(SOURCE_ROOT / include)

    visit(SOURCE_ROOT / f"{unit}.c")
    return "\n".join(fragments)


def generate_headers() -> set[pathlib.Path]:
    definitions = parse_definitions()
    aliases = simple_typedefs()
    owners = definition_owners(definitions)
    declarations = local_extern_declarations()
    prototypes = canonical_prototypes(definitions, aliases, declarations)

    generated: set[pathlib.Path] = set()
    by_unit: dict[str, list[str]] = collections.defaultdict(list)
    for name, prototype in prototypes.items():
        if name not in PUBLIC_HEADER_FUNCTIONS:
            by_unit[owners[name]].append(
                render_game_prototype(name, prototype)
            )

    for unit in UNIT_ORDER:
        path = SOURCE_ROOT / UNIT_HEADERS[unit]
        write_header(path, UNIT_TITLES[unit], sorted(by_unit[unit]))
        generated.add(path)

    manifest = json.loads(ABI_MANIFEST.read_text()) \
        if ABI_MANIFEST.exists() else {}
    manifest_runtime = manifest.get("runtime", {})
    clang_standard_names = {
        "abs", "atol", "exit", "fclose", "fgetc", "fopen", "malloc",
        "printf", "sprintf",
    }
    runtime_prototypes: dict[str, str] = {}
    turbo_standard = []
    runtime_names = (((set(declarations) - set(definitions) -
                       PUBLIC_HEADER_FUNCTIONS) | set(manifest_runtime)) -
    PRIVATE_RUNTIME_NAMES)
    for name in sorted(runtime_names):
        if name in RUNTIME_TYPED_PROTOTYPES:
            declaration = RUNTIME_TYPED_PROTOTYPES[name]
        elif name in manifest_runtime:
            declaration = manifest_runtime[name]
        else:
            return_type = runtime_return_type(name, declarations[name], aliases)
            declaration = f"{return_type} {name}();"
        runtime_prototypes[name] = declaration

    runtime = []
    for name, declaration in runtime_prototypes.items():
        if name in clang_standard_names:
            turbo_standard.append(declaration)
        else:
            runtime.append(declaration)
    if turbo_standard:
        runtime.extend(["", "#ifndef __clang__"])
        runtime.extend(turbo_standard)
        runtime.append("#endif")
    runtime_path = SOURCE_ROOT / "runapi.h"
    write_header(runtime_path, "Turbo C, DOS, BIOS, and graphics runtime calls",
                 runtime)
    generated.add(runtime_path)

    for unit in UNIT_ORDER:
        unit_text = source_translation_unit_text(unit)
        # TYPEALL stores handler addresses in recovered dispatch tables; the
        # other units refer to their external functions as calls.
        game_reference_suffix = r"\b" if unit == "typeall" else r"\s*\("
        mentioned_game = sorted(
            name for name in prototypes
            if re.search(
                rf"\b{re.escape(name)}{game_reference_suffix}", unit_text
            )
        )
        mentioned_runtime = sorted(
            name for name in runtime_prototypes
            if re.search(rf"\b{re.escape(name)}\b", unit_text)
        )
        call_declarations = []
        for name in mentioned_game:
            override = TURBO_UNIT_PROTOTYPE_OVERRIDES.get((unit, name))
            call_declarations.append(
                override if override is not None
                else render_game_prototype(name, prototypes[name])
            )
        call_declarations.extend(
            runtime_prototypes[name] for name in mentioned_runtime
        )
        call_path = SOURCE_ROOT / UNIT_CALL_HEADERS[unit]
        write_header(
            call_path,
            f"the {UNIT_TITLES[unit]} Turbo C translation unit",
            call_declarations,
        )
        generated.add(call_path)

    type_path = SOURCE_ROOT / "apitypes.h"
    guard = header_guard(type_path.name)
    type_lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        '#include "actors.h"',
        '#include "events.h"',
        '#include "itemgen.h"',
        '#include "display.h"',
        '#include "menus.h"',
        '#include "deities.h"',
        '#include "poolmem.h"',
        "",
        "/* Clang receives full parameter checking.  Turbo C retains an",
        "   unspecified parameter list where a prototype could change the",
        "   recovered default-promotion and far-pointer calling sequence. */",
        "#ifdef __clang__",
        "#define QMAJIK_CALL_PARAMS(parameters) parameters",
        "#define QMAJIK_RECORD_DELTA_RETURN int",
        "#else",
        "#define QMAJIK_CALL_PARAMS(parameters) ()",
        "#define QMAJIK_RECORD_DELTA_RETURN void",
        "#endif",
        "#define QMAJIK_ATTACH_EFFECT_RETURN qmajik_factory_effect_record far *",
        "",
        "/* Tags used by typed interfaces whose full private layouts remain",
        "   in their owning implementation fragments. */",
    ]
    all_prototypes = "\n".join(prototypes.values())
    tags = sorted(set(re.findall(r"\b(struct|union)\s+([A-Za-z_]\w*)",
                                 all_prototypes)))
    type_lines.extend(f"{kind} {tag};" for kind, tag in tags)
    type_lines.extend(["", "#endif", ""])
    type_path.write_text("\n".join(type_lines))
    generated.add(type_path)

    umbrella = SOURCE_ROOT / "qapi.h"
    guard = header_guard(umbrella.name)
    umbrella_lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        "/* One declaration owner per recovered function.  The subsystem",
        "   split follows the nineteen exact Turbo C link units.  Old-style",
        "   declarations are retained here only where the recovered ABI needs",
        "   default promotions or word-level far-pointer calls. */",
        "#if defined(__clang__) || !defined(QMAJIK_TURBO_CALL_HEADER)",
        '#include "runapi.h"',
    ]
    umbrella_lines.extend(
        f'#include "{UNIT_HEADERS[unit]}"' for unit in UNIT_ORDER
    )
    umbrella_lines.extend([
        "#else",
        "#include QMAJIK_TURBO_CALL_HEADER",
        "#endif",
        "",
        "#endif",
        "",
    ])
    umbrella.write_text("\n".join(umbrella_lines))
    generated.add(umbrella)
    return generated


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true",
                        help="write the generated headers")
    parser.add_argument("--capture-head-abi", action="store_true",
                        help="record ABI-sensitive declarations from git HEAD")
    args = parser.parse_args()
    if not args.write and not args.capture_head_abi:
        definitions = parse_definitions()
        declarations = local_extern_declarations()
        print(f"definitions: {sum(map(len, definitions.values()))} sites, "
              f"{len(definitions)} names")
        print(f"local extern functions: {sum(map(len, declarations.values()))} "
              f"sites, {len(declarations)} names")
        return 0
    if args.write:
        generated = generate_headers()
        for path in sorted(generated):
            print(path.relative_to(ROOT))
    if args.capture_head_abi:
        capture_head_abi()
        print(ABI_MANIFEST.relative_to(ROOT))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
