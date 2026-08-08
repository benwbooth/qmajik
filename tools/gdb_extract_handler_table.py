"""Extract the indexed effect-handler names from the verified i686 build."""
import gdb
import json
import os


inferior = gdb.selected_inferior()
table = int(gdb.parse_and_eval("&master_variant_table_end")) + 1584


def pointer(address):
    data = bytes(inferior.read_memory(address, 4))
    return int.from_bytes(data, "little")


handlers = []
for index in range(178):
    address = pointer(table + index * 4)
    description = gdb.execute(
        "info symbol 0x%x" % address, to_string=True).strip()
    name = description.split(" + ", 1)[0].split(" in section ", 1)[0]
    handlers.append({"index": index, "address": address, "name": name})

output = json.dumps({"handlers": handlers}, indent=2)
output_path = os.environ.get("QMAJIK_HANDLER_ORACLE_OUTPUT")
if output_path:
    with open(output_path, "w", encoding="utf-8") as output_file:
        output_file.write(output)
        output_file.write("\n")
else:
    print(output)
