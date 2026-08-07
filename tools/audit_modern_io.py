#!/usr/bin/env python3
"""Prove that every historical I/O call is routed through the host shim."""

from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
SOURCE_ROOT = ROOT / "recomp" / "source"
MODERN_ROOT = ROOT / "recomp" / "modern"

IO_GROUPS = {
    "BGI graphics": {
        "initgraph", "closegraph", "restorecrtmode", "graphresult",
        "grapherrormsg", "getdrivername", "getgraphmode", "setgraphmode",
        "cleardevice", "setcolor", "setbkcolor", "setfillstyle",
        "setlinestyle", "setwritemode", "settextjustify", "settextstyle",
        "setusercharsize", "getviewsettings", "getx", "gety", "gotoxy",
        "moveto", "textheight", "textwidth", "outtext", "outtextxy",
        "putpixel", "rectangle", "line", "circle", "imagesize",
        "getimage", "putimage",
    },
    "keyboard and console": {
        "bioskey", "getch", "kbhit", "getc", "fflush",
    },
    "speaker and timing": {
        "delay", "sound", "nosound", "clock", "time", "rand", "srand",
    },
    "DOS files": {
        "open", "read", "close", "filelength", "fopen", "_fgetc",
        "fgetc", "fclose",
    },
    "DOS memory and far strings": {
        "farmalloc", "farfree", "strlen", "strcpy", "strcat", "itoa",
        "__abs__",
    },
}


def without_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//.*", "", text)


def macro_names(path: Path) -> set[str]:
    return set(re.findall(r"^#define\s+([A-Za-z_]\w*)\b", path.read_text(), re.M))


def main() -> int:
    aliases = macro_names(MODERN_ROOT / "qmajik_modern_aliases.h")
    source = "\n".join(
        without_comments(path.read_text(errors="replace"))
        for path in sorted(SOURCE_ROOT.glob("*.c"))
    )
    failed = False
    covered = 0

    for group, names in IO_GROUPS.items():
        used = sorted(
            name for name in names
            if re.search(rf"\b{re.escape(name)}\s*\(", source)
        )
        missing = sorted(name for name in used if name not in aliases)
        covered += len(used)
        print(f"{group}: {len(used)} historical calls routed")
        if missing:
            failed = True
            print("  missing aliases: " + ", ".join(missing), file=sys.stderr)

    all_known = set().union(*IO_GROUPS.values())
    required_but_absent = sorted(all_known - aliases)
    if required_but_absent:
        failed = True
        print("host alias surface is incomplete: " +
              ", ".join(required_but_absent), file=sys.stderr)

    if failed:
        return 1
    print(f"modern I/O audit: {covered} used entry points covered; "
          f"{len(all_known)} total entry points mapped")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
