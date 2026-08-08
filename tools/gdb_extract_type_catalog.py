"""Extract the complete semantic type/action catalog from the i686 build."""
import gdb
import json
import os


ACTION_COUNT = 177
ACTION_BYTES = 33
HANDLER_COUNT = 178
REACTION_COUNT = 13
TYPE_TEXT_OFFSET = 6629
TYPE_CATALOG_BYTES = 9888

inferior = gdb.selected_inferior()
base = int(gdb.parse_and_eval("&master_variant_table"))


def read(address, length):
    return bytes(inferior.read_memory(address, length))


def u8(address):
    return read(address, 1)[0]


def u16(address):
    return int.from_bytes(read(address, 2), "little")


def s16(address):
    value = u16(address)
    return value - 65536 if value >= 32768 else value


def pointer(address):
    return int.from_bytes(read(address, 4), "little")


def pointer_offset(address):
    value = pointer(address)
    return None if value == 0 else value - base


def c_string(address):
    if address == 0:
        return None
    data = bytearray()
    while True:
        byte = u8(address + len(data))
        if byte == 0:
            return data.decode("latin-1")
        data.append(byte)


definitions = []
for index in range(ACTION_COUNT):
    address = base + index * ACTION_BYTES
    definitions.append({
        "index": index,
        "definition_parameters": list(read(address, 3)),
        "amount_divisor": u8(address + 3),
        "glyph": u8(address + 4),
        "name": c_string(pointer(address + 5)),
        "name_offset": pointer_offset(address + 5),
        "flags": u16(address + 9),
        "strength": u16(address + 11),
        "handler": s16(address + 13),
        "on_lying_handler": s16(address + 15),
        "on_creature_handler": s16(address + 17),
        "always_handler": s16(address + 19),
        "effect_kind": s16(address + 21),
        "clear_mask": u16(address + 23),
        "expiry_parameters": list(read(address + 25, 2)),
        "gone_text": c_string(pointer(address + 27)),
        "gone_text_offset": pointer_offset(address + 27),
        "definition_tail": list(read(address + 31, 2)),
    })

handler_table = base + ACTION_COUNT * ACTION_BYTES
handlers = []
for index in range(HANDLER_COUNT):
    address = pointer(handler_table + index * 4)
    if address == 0:
        name = None
    else:
        description = gdb.execute(
            "info symbol 0x%x" % address, to_string=True).strip()
        name = description.split(" + ", 1)[0].split(" in section ", 1)[0]
    handlers.append({"index": index, "address": address, "name": name})

reaction_table = handler_table + HANDLER_COUNT * 4
reaction_offsets = [
    pointer_offset(reaction_table + index * 4)
    for index in range(REACTION_COUNT)
]
opposite_table = reaction_table + REACTION_COUNT * 4

output = {
    "definitions": definitions,
    "handlers": handlers,
    "reaction_offsets": reaction_offsets,
    "opposite_directions": [
        s16(opposite_table + index * 2) for index in range(10)
    ],
    "positioned_row": s16(base + 6625),
    "positioned_column": s16(base + 6627),
    "text_offset": TYPE_TEXT_OFFSET,
    "text_bytes": list(read(base + TYPE_TEXT_OFFSET,
                            TYPE_CATALOG_BYTES - TYPE_TEXT_OFFSET)),
}

serialized = json.dumps(output, indent=2)
output_path = os.environ.get("QMAJIK_TYPE_ORACLE_OUTPUT")
if output_path:
    with open(output_path, "w", encoding="utf-8") as output_file:
        output_file.write(serialized)
        output_file.write("\n")
else:
    print(serialized)
