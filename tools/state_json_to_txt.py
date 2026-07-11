#!/usr/bin/env python3
"""Convert an emu_boot --capture-state JSON + a --capture-passability grid
into the flat .txt sidecar `qmajik lockstep-state` parses.

Usage: python3 tools/state_json_to_txt.py STATE.json PASS.txt OUT.txt

Line formats (space after the tag, comma-separated fields):
  seed N / depth N / nulltarget x,y
  grid v,v,...            (100 rows of 50 word6 values)
  pass 0101...            (100 rows of 50 passability bits)
  actor is_player,x,y,damage,type,sprite,state,status,save,potency,
        due,activity,turn_cost,band_span,band_level,pursuit_class,has_inv
  effect actor_index,kind,callback,flags,code,param,magnitude
"""
import json
import sys


def main():
    state_path, pass_path, out_path = sys.argv[1:4]
    state = json.load(open(state_path))
    pass_rows = [l.strip() for l in open(pass_path) if l.strip()]
    lines = [
        f"seed {state['rng_seed']}",
        f"depth {state['depth']}",
        f"nulltarget {state.get('null_target_x', 0)},{state.get('null_target_y', 0)}",
    ]
    for row in state["grid"]:
        lines.append("grid " + ",".join(str(v) for v in row))
    for row in pass_rows:
        lines.append("pass " + row)
    for i, a in enumerate(state["actors"]):
        raw = bytes.fromhex(a["raw"])
        due = int.from_bytes(raw[0x24:0x26], "little")
        fields = [
            int(a["is_player"]), a["x"], a["y"], a["hp"], a["type"],
            a["sprite"], a["state_2d"], a["status_30"], raw[0x28], raw[0x2A],
            due, raw[0x2F], a["desc_cost"],
            a.get("desc_max_hp", 0), a.get("desc_current_hp", 0),
            a.get("desc_pursuit_class", 0), int(a.get("has_inventory", False)),
            a.get("desc_speed", 0),
        ]
        lines.append("actor " + ",".join(str(v) for v in fields))
        for e in a["effects"]:
            lines.append(
                "effect " + ",".join(str(v) for v in (
                    i, e["kind"], e["callback"], e["flags"], e["code"],
                    e["param"], e["magnitude"],
                ))
            )
    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{len(state['actors'])} actors -> {out_path}")


if __name__ == "__main__":
    main()
