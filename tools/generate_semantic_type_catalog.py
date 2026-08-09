#!/usr/bin/env python3
"""Generate one readable action, handler, reaction, and text catalog."""
import argparse
import json
import re
from pathlib import Path


ACTION_COUNT = 177
HANDLER_COUNT = 178
REACTION_NAMES = [
    "reaction_scream", "reaction_twitch", "reaction_spin",
    "reaction_jump", "reaction_hiss", "reaction_growl",
    "reaction_run", "reaction_sway", "reaction_aggressive",
    "reaction_flinch", "reaction_tantrum", "reaction_moan",
    "reaction_charge",
]

TEXT_NAME_OVERRIDES = {
    9472: "reaction_scream_text",
    9489: "reaction_twitch_text",
    9509: "reaction_spin_text",
    9528: "reaction_jump_text",
    9544: "reaction_hiss_text",
    9552: "reaction_growl_text",
    9560: "reaction_run_text",
    9584: "reaction_sway_text",
    9606: "reaction_aggressive_text",
    9624: "reaction_flinch_text",
    9634: "reaction_tantrum_text",
    9652: "reaction_moan_text",
    9668: "reaction_charge_text",
    9677: "disguised_actor_subject_text",
    9687: "distant_actor_subject_text",
    9690: "visible_actor_subject_prefix_text",
    9695: "touch_internal_error_text",
    9701: "touch_prompt_text",
    9713: "action_aborted_text",
    9721: "target_too_far_text",
    9745: "touch_location_prompt_text",
    9797: "levitated_cannot_touch_text",
    9843: "nothing_to_touch_text",
    9866: "none_text",
    9871: "legacy_not_wearing_prefix",
}

OVERLAPS = {
    6657: ("qmajik_detect_food_text", 7, "food"),
    7508: ("qmajik_detect_evil_text", 8, "evil"),
    7521: ("qmajik_detect_good_text", 8, "good"),
}


def slug(text):
    value = text.strip().lower()
    value = value.replace("'", "")
    value = re.sub(r"[^a-z0-9]+", "_", value).strip("_")
    return value or "empty"


def c_string(text):
    result = '"'
    for byte in text.encode("latin-1"):
        if byte == 34:
            result += '\\"'
        elif byte == 92:
            result += "\\\\"
        elif byte == 10:
            result += "\\n"
        elif byte == 13:
            result += "\\r"
        elif byte == 9:
            result += "\\t"
        elif 32 <= byte <= 126:
            result += chr(byte)
        else:
            result += "\\%03o" % byte
    return result + '"'


def signed_word(little_endian_bytes):
    """Return the Turbo C signed int represented by two oracle bytes."""

    value = little_endian_bytes[0] | (little_endian_bytes[1] << 8)
    return value - 65536 if value >= 32768 else value


def scan_text(data):
    raw = bytes(data["text_bytes"])
    base = data["text_offset"]
    fields = []
    used_names = set()
    cursor = 0
    while cursor < len(raw):
        end = raw.find(b"\0", cursor)
        terminated = end >= 0
        if not terminated:
            end = len(raw)
        text = raw[cursor:end].decode("latin-1")
        offset = base + cursor
        name = TEXT_NAME_OVERRIDES.get(offset, slug(text) + "_text")
        original = name
        suffix = 2
        while name in used_names:
            name = original + "_%d" % suffix
            suffix += 1
        used_names.add(name)
        fields.append({
            "offset": offset,
            "name": name,
            "text": text,
            "size": end - cursor + (1 if terminated else 0),
            "terminated": terminated,
        })
        cursor = end + (1 if terminated else 0)
    return fields


def text_reference(offset, fields):
    if offset is None:
        return "0"
    for field in fields:
        start = field["offset"]
        end = start + field["size"]
        if start <= offset < end:
            base = "type_catalog.text.%s" % field["name"]
            if start in OVERLAPS:
                _, split, suffix = OVERLAPS[start]
                if offset == start:
                    return base + ".full_text"
                if offset == start + split:
                    return base + ".parts.%s" % suffix
            if offset != start:
                raise ValueError("unnamed interior text reference at %d" % offset)
            return base
    raise ValueError("text reference outside catalog: %d" % offset)


def generate_header(data, fields):
    lines = [
        "#ifndef QMAJIK_SEMANTIC_TYPE_CATALOG_H",
        "#define QMAJIK_SEMANTIC_TYPE_CATALOG_H",
        "",
        '#include "effects.h"',
        "",
        "enum qmajik_type_catalog_capacity {",
        "    QMAJIK_ACTION_DEFINITION_COUNT = %d," % ACTION_COUNT,
        "    QMAJIK_EFFECT_HANDLER_COUNT = %d," % HANDLER_COUNT,
        "    QMAJIK_REACTION_MESSAGE_COUNT = 13,",
        "    QMAJIK_DIRECTION_OPPOSITE_COUNT = 10",
        "};",
        "",
        "typedef void (far *qmajik_untyped_effect_handler)();",
        "",
    ]
    for offset, (type_name, split, suffix) in OVERLAPS.items():
        field = next(field for field in fields if field["offset"] == offset)
        lines.extend([
            "typedef union %s {" % type_name,
            "    char full_text[%d];" % field["size"],
            "    struct {",
            "        char leading_text[%d];" % split,
            "        char %s[%d];" % (suffix, field["size"] - split),
            "    } parts;",
            "} %s;" % type_name,
            "",
        ])
    lines.extend([
        "typedef struct qmajik_type_text_catalog {",
    ])
    for field in fields:
        if field["offset"] in OVERLAPS:
            type_name = OVERLAPS[field["offset"]][0]
            lines.append("    %s %s;" % (type_name, field["name"]))
        else:
            lines.append("    char %s[%d];" % (field["name"], field["size"]))
    lines.extend([
        "} qmajik_type_text_catalog;",
        "",
        "typedef struct qmajik_type_catalog {",
        "    qmajik_action_definition action_definitions[",
        "        QMAJIK_ACTION_DEFINITION_COUNT];",
        "    qmajik_untyped_effect_handler effect_handlers[",
        "        QMAJIK_EFFECT_HANDLER_COUNT];",
        "    char far *reaction_messages[QMAJIK_REACTION_MESSAGE_COUNT];",
        "    int opposite_directions[QMAJIK_DIRECTION_OPPOSITE_COUNT];",
        "    int positioned_row;",
        "    int positioned_column;",
        "    qmajik_type_text_catalog text;",
        "} qmajik_type_catalog;",
        "",
        "extern qmajik_type_catalog type_catalog;",
        "",
        "#endif",
        "",
    ])
    return "\n".join(lines)


def generate_storage(data, fields):
    lines = [
        "/* Complete semantic action, handler, reaction, and text catalog. */",
        '#include "typecat.h"',
        "",
    ]
    lines.extend(["qmajik_type_catalog type_catalog = {", "    {"])
    for entry in data["definitions"]:
        title = entry["name"] or "unnamed action"
        lines.append("        /* %03d: %s */" % (entry["index"], title))
        lines.append("        { { %s }, %d, %d, %s," % (
            ", ".join(str(value) for value in entry["definition_parameters"]),
            entry["amount_divisor"], entry["glyph"],
            text_reference(entry["name_offset"], fields)))
        lines.append(
            "          0x%04xU, %d, %d, %d, %d, %d, %d," % (
                entry["flags"], entry["strength"], entry["handler"],
                entry["on_lying_handler"], entry["on_creature_handler"],
                entry["always_handler"], entry["effect_kind"]))
        lines.append("          { 0x%04xU }, { %d }, %s, %d }," % (
            entry["clear_mask"],
            signed_word(entry["expiry_parameters"]),
            text_reference(entry["gone_text_offset"], fields),
            signed_word(entry["definition_tail"])))
    lines.extend(["    },", "    {"])
    for entry in data["handlers"]:
        if entry["name"]:
            lines.append(
                "        (qmajik_untyped_effect_handler)%s, /* %d */" %
                (entry["name"], entry["index"]))
        else:
            lines.append("        0, /* %d: no handler */" % entry["index"])
    lines.extend(["    },", "    {"])
    for index, offset in enumerate(data["reaction_offsets"]):
        lines.append("        %s, /* %s */" % (
            text_reference(offset, fields), REACTION_NAMES[index]))
    lines.extend([
        "    },",
        "    { %s }," % ", ".join(
            str(value) for value in data["opposite_directions"]),
        "    %d," % data["positioned_row"],
        "    %d," % data["positioned_column"],
        "    {",
    ])
    for field in fields:
        literal = c_string(field["text"])
        if field["offset"] in OVERLAPS:
            lines.append("        { %s }, /* %s */" % (literal, field["name"]))
        else:
            lines.append("        %s, /* %s */" % (literal, field["name"]))
    lines.extend(["    }", "};", ""])
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("oracle", type=Path)
    parser.add_argument("source_directory", type=Path)
    arguments = parser.parse_args()
    data = json.loads(arguments.oracle.read_text(encoding="utf-8"))
    fields = scan_text(data)
    arguments.source_directory.joinpath("typecat.h").write_text(
        generate_header(data, fields), encoding="utf-8")
    arguments.source_directory.joinpath("typstore.h").write_text(
        generate_storage(data, fields), encoding="utf-8")


if __name__ == "__main__":
    main()
