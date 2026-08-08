"""Inspect the recovered i686 item catalog at the start of main.

This is a reverse-engineering aid, not game source.  It reports every
four-byte value in the item-catalog tail that resolves into either the item
definition object or its adjacent name pool.  The report makes the remaining
relocated records visible before they are rewritten as semantic C objects.
"""
import gdb
import json
import os


inferior = gdb.selected_inferior()
definition_base = int(gdb.parse_and_eval("&item_definition_data"))
definition_size = int(gdb.parse_and_eval("sizeof(item_definition_data)"))
name_base = int(gdb.parse_and_eval("&item_name_data"))
name_size = int(gdb.parse_and_eval("sizeof(item_name_data)"))


def read(address, length):
    return bytes(inferior.read_memory(address, length))


def c_string(address):
    data = bytearray()
    while len(data) < 160:
        value = read(address + len(data), 1)[0]
        if value == 0:
            try:
                return data.decode("latin-1")
            except UnicodeDecodeError:
                return None
        if value < 32 and value not in (9, 10, 13):
            return None
        data.append(value)
    return None


tail_start = 15324
tail = read(definition_base + tail_start, definition_size - tail_start)
candidates = []
for relative in range(len(tail) - 3):
    value = int.from_bytes(tail[relative:relative + 4], "little")
    entry = None
    if definition_base <= value < definition_base + definition_size:
        entry = {
            "target": "item_definition_data",
            "target_offset": value - definition_base,
        }
    elif name_base <= value < name_base + name_size:
        entry = {
            "target": "item_name_data",
            "target_offset": value - name_base,
            "text": c_string(value),
        }
    if entry is not None:
        entry["source_offset"] = tail_start + relative
        candidates.append(entry)


report = {
    "definition_size": definition_size,
    "name_base_distance": name_base - definition_base,
    "name_size": name_size,
    "tail_start": tail_start,
    "tail_hex": tail.hex(),
    "pointer_candidates": candidates,
}
output = json.dumps(report, indent=2)
output_path = os.environ.get("QMAJIK_ITEM_LAYOUT_OUTPUT")
if output_path:
    with open(output_path, "w", encoding="utf-8") as output_file:
        output_file.write(output)
        output_file.write("\n")
else:
    print(output)
