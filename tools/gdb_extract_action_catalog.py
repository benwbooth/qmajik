"""Extract the semantic action/effect catalog from the verified i686 build."""
import gdb
import json
import os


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
for index in range(129):
    address = base + index * 33
    definitions.append({
        "index": index,
        "definition_parameters": list(read(address, 3)),
        "amount_divisor": u8(address + 3),
        "glyph": u8(address + 4),
        "name": c_string(pointer(address + 5)),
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
        "definition_tail": list(read(address + 31, 2)),
    })


output = json.dumps({"definitions": definitions}, indent=2)
output_path = os.environ.get("QMAJIK_ACTION_ORACLE_OUTPUT")
if output_path:
    with open(output_path, "w", encoding="utf-8") as output_file:
        output_file.write(output)
        output_file.write("\n")
else:
    print(output)
