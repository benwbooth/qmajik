#!/usr/bin/env python3
"""BFS route-planner over the captured passability grid: emit the arrow-key
sequence that walks the player from a start cell to a goal cell (8-way).
Usage: route_keys.py sx,sy gx,gy"""
import sys
from collections import deque

DIRS = {  # (dx, dy) -> key word
    (-1, -1): "home", (0, -1): "up", (1, -1): "pgup",
    (-1, 0): "left", (1, 0): "right",
    (-1, 1): "end", (0, 1): "down", (1, 1): "pgdn",
}


def main():
    g = [l.rstrip() for l in open("analysis/oracle/passability_1234.txt")]
    sx, sy = (int(v) for v in sys.argv[1].split(","))
    gx, gy = (int(v) for v in sys.argv[2].split(","))
    prev = {(sx, sy): None}
    q = deque([(sx, sy)])
    while q:
        x, y = q.popleft()
        if (x, y) == (gx, gy):
            break
        for (dx, dy), key in DIRS.items():
            nx, ny = x + dx, y + dy
            if 0 <= nx < 100 and 0 <= ny < 50 and (nx, ny) not in prev:
                # goal cell may be occupied (the bump IS the attack)
                if g[nx][ny] == "0" or (nx, ny) == (gx, gy):
                    prev[(nx, ny)] = ((x, y), key)
                    q.append((nx, ny))
    if (gx, gy) not in prev:
        print("UNREACHABLE")
        return
    keys = []
    cur = (gx, gy)
    while prev[cur]:
        cur, key = prev[cur]
        keys.append(key)
    print(",".join(reversed(keys)))


main()
