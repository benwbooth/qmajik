#!/usr/bin/env python3
"""Verify the recovered Turbo C data-block offsets in the native executable."""

import re
import struct
import subprocess
import sys


def load_symbols(executable):
    symbols = {}
    output = subprocess.check_output(["nm", "-n", executable], text=True)
    for line in output.splitlines():
        fields = line.split()
        if len(fields) == 3:
            symbols[fields[2]] = int(fields[0], 16)
    return symbols


def require_distance(symbols, later, earlier, expected):
    actual = symbols[later] - symbols[earlier]
    if actual != expected:
        raise SystemExit(
            f"native layout mismatch: {later} - {earlier} is {actual}, "
            f"expected {expected}"
        )


def load_data_word(executable, virtual_address):
    sections = subprocess.check_output(
        ["readelf", "-SW", executable], text=True
    )
    match = re.search(
        r"\]\s+\.data\s+\S+\s+([0-9a-fA-F]+)\s+"
        r"([0-9a-fA-F]+)\s+([0-9a-fA-F]+)",
        sections,
    )
    if match is None:
        raise SystemExit("native layout audit could not locate .data")
    section_address, file_offset, section_size = (
        int(value, 16) for value in match.groups()
    )
    relative_address = virtual_address - section_address
    if relative_address < 0 or relative_address + 4 > section_size:
        raise SystemExit("native layout audit address lies outside .data")
    with open(executable, "rb") as binary:
        binary.seek(file_offset + relative_address)
        return struct.unpack("<I", binary.read(4))[0]


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: audit_modern_layout.py <qmajik-c-modern>")
    symbols = load_symbols(sys.argv[1])

    # Display block 0x51940..0x522ED.  These checks cross the initialized and
    # historically zero-initialized declarations that Clang once separated.
    require_distance(symbols, "option_dwell_rate", "option_flash_rate", 2)
    require_distance(symbols, "video_class", "option_flash_rate", 2401)
    require_distance(symbols, "step_across", "video_class", 26)
    require_distance(symbols, "step_down", "video_class", 50)

    # Game-initialization DGROUP and its later prompt strings.
    require_distance(symbols, "movement_and_startup_data",
                     "gameinit_data_prefix", 26)
    game_data_base = symbols["gameinit_data_prefix"] - 10
    if symbols["startup_quit_question"] - game_data_base != 1063:
        raise SystemExit("native layout mismatch: quit prompt is not at 1063")
    if symbols["startup_help_hint"] - game_data_base != 1110:
        raise SystemExit("native layout mismatch: help hint is not at 1110")

    # Menu table and the adjacent text pool used by its pointer slots.
    require_distance(symbols, "menu_drop_put_prefix", "menu_display_data",
                     4742)
    require_distance(symbols, "menu_text_t", "menu_display_data", 5067)

    # Map collision messages are relocated pointers in the owning runtime
    # block.  This catches the exact failure that once printed just "T" for
    # "You run into the wall!".
    map_runtime = symbols["map_runtime_data"]
    message_slots = (
        (22, "map_wall_collision_text"),
        (26, "map_closed_door_text"),
        (30, "map_triggered_trap_text"),
    )
    for offset, message in message_slots:
        actual = load_data_word(sys.argv[1], map_runtime + offset)
        if actual != symbols[message]:
            raise SystemExit(
                f"native layout mismatch: map message slot {offset} "
                f"does not point to {message}"
            )
    print("modern native layout: recovered DGROUP offsets preserved")


if __name__ == "__main__":
    main()
