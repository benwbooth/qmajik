"""GDB-side extractor for the verified i686 item-factory image.

Run after stopping the modern i686 executable at main.  The output is a
semantic JSON oracle used to generate native-pointer tables; it is not game
source and does not alter the executable.
"""
import gdb
import json
import os


inferior = gdb.selected_inferior()
base = int(gdb.parse_and_eval("&item_definition_data"))
name_base = int(gdb.parse_and_eval("&item_name_data"))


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


enchantments = []
for index in range(21):
    address = base + index * 16
    enchantments.append({
        "index": index,
        "magnitude": s16(address),
        "effect_template_fields": list(read(address + 2, 6)),
        "dice_count": s16(address + 8),
        "dice_faces": s16(address + 10),
        "dice_base": s16(address + 12),
        "entry_tail": list(read(address + 14, 2)),
    })


generation_choices = [u16(base + 336 + index * 2) for index in range(654)]


properties = []
for index in range(444):
    address = base + 1644 + index * 10
    properties.append({
        "index": index,
        "kind": u16(address),
        "into_handler": u16(address + 2),
        "into_tag": s16(address + 4),
        "magnitude": s16(address + 6),
        "chain": u16(address + 8),
    })


variants = []
variant_base = base + 6084
for index in range(281):
    address = variant_base + index * 33
    name_address = pointer(address)
    enchantments_address = pointer(address + 21)
    properties_address = pointer(address + 25)
    variants.append({
        "index": index,
        "name": c_string(name_address),
        "name_offset": name_address - name_base if name_address else None,
        "primary_dice_count": s16(address + 4),
        "primary_dice_faces": s16(address + 6),
        "primary_dice_base": s16(address + 8),
        "secondary_dice_count": s16(address + 10),
        "secondary_dice_faces": s16(address + 12),
        "secondary_dice_base": s16(address + 14),
        "base_value": s16(address + 16),
        "rank": u8(address + 18),
        "grade": u8(address + 19),
        "appearance": u8(address + 20),
        "enchantments_factory_offset":
            enchantments_address - (base - 10)
            if enchantments_address else None,
        "properties_factory_offset":
            properties_address - (base - 10) if properties_address else None,
        "categories": u16(address + 29),
        "flags": u16(address + 31),
    })


terrain_variants = []
terrain_variant_base = base + 16325
for index in range(7):
    address = terrain_variant_base + index * 33
    name_address = pointer(address)
    enchantments_address = pointer(address + 21)
    properties_address = pointer(address + 25)
    terrain_variants.append({
        "index": index,
        "name": c_string(name_address),
        "name_offset": name_address - name_base if name_address else None,
        "primary_dice_count": s16(address + 4),
        "primary_dice_faces": s16(address + 6),
        "primary_dice_base": s16(address + 8),
        "secondary_dice_count": s16(address + 10),
        "secondary_dice_faces": s16(address + 12),
        "secondary_dice_base": s16(address + 14),
        "base_value": s16(address + 16),
        "rank": u8(address + 18),
        "grade": u8(address + 19),
        "appearance": u8(address + 20),
        "enchantments_factory_offset":
            enchantments_address - (base - 10)
            if enchantments_address else None,
        "properties_factory_offset":
            properties_address - (base - 10) if properties_address else None,
        "categories": u16(address + 29),
        "flags": u16(address + 31),
    })


classes = []
class_pointer_table = base + 16765
for class_index in range(10):
    address = pointer(class_pointer_table + class_index * 4)
    entries = []
    while u8(address) != 0:
        variants_address = pointer(address + 5)
        name_address = pointer(address + 1)
        entries.append({
            "glyph": u8(address),
            "name": c_string(name_address),
            "name_offset": name_address - name_base if name_address else None,
            "first_variant": (variants_address - variant_base) // 33,
            "variants_offset": variants_address - base,
            "rank_flags": u16(address + 9),
        })
        address += 11
    classes.append({"class": class_index, "entries": entries})


output = json.dumps({
    "enchantments": enchantments,
    "generation_choices": generation_choices,
    "properties": properties,
    "variants": variants,
    "terrain_variants": terrain_variants,
    "classes": classes,
    "name_bytes": list(read(name_base, 3986)),
}, indent=2)
output_path = os.environ.get("QMAJIK_ITEM_ORACLE_OUTPUT")
if output_path:
    with open(output_path, "w", encoding="utf-8") as output_file:
        output_file.write(output)
        output_file.write("\n")
else:
    print(output)
