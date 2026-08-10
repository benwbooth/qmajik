#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "$0")/.." && pwd)
build_root="$repo_root/recomp/build/modern-game"
object_root="$build_root/objects"
assembly_root="$build_root/assembly"
mkdir -p "$object_root" "$assembly_root"

compiler=${QMAJIK_CC:-${CC:-clang}}
compiler_target=$($compiler -dumpmachine)
case "$compiler_target" in
    i?86-*) ;;
    *)
        echo "modern C build requires the i686 shell:" >&2
        echo "  nix develop path:.#modern-c -c tools/build_modern_c.sh" >&2
        exit 2
        ;;
esac

read -r -a sdl_cflags <<<"$(pkg-config --cflags sdl3)"
read -r -a sdl_libs <<<"$(pkg-config --libs sdl3)"

source_common=(
    "$compiler" -std=c89 -O2 -g -DQMAJIK_MODERN
    -Qunused-arguments
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\""
    -Dfar= -Dnear= -Dhuge= -Dinterrupt= -Dpascal= -Dcdecl=
    -D__HUGE__=1 -D__TURBOC__=0x0201
    -fpack-struct=1 -fshort-enums
    # Turbo C keeps each translation unit's initialized and zero-initialized
    # DGROUP declarations in source order.  Keep Clang from separating zero
    # initializers into BSS, which would invalidate recovered field offsets.
    -fno-common -fno-zero-initialized-in-bss
    -Wno-int-conversion -Wno-incompatible-pointer-types
    -Wno-unknown-pragmas
    -include "$repo_root/recomp/modern/qmajik_dos_abi.h"
    -I"$repo_root/recomp/source"
    -I"$repo_root/recomp/modern"
    -I"$repo_root/recomp/candidates"
    -I"$repo_root/recomp/toolchains/tc201/TC/INCLUDE"
    "${sdl_cflags[@]}"
)

host_common=(
    "$compiler" -std=c89 -O2 -g -DQMAJIK_MODERN
    -Qunused-arguments
    "-DQMAJIK_DEFAULT_GAME_ROOT=\"$repo_root/original/game/qmajik\""
    -I"$repo_root/recomp/modern"
    "${sdl_cflags[@]}"
)

objects=()
for source_file in "$repo_root"/recomp/source/*.c; do
    source_name=$(basename "$source_file" .c)
    assembly_file="$assembly_root/$source_name.s"
    packed_assembly_file="$assembly_root/$source_name-packed.s"
    object_file="$object_root/$source_name.o"

    "${source_common[@]}" -w -S "$source_file" -o "$assembly_file"
    # Turbo C's default -a- mode byte-packs DGROUP data.  i686 Clang otherwise
    # pads scalar and pointer objects, breaking recovered anchors
    # that name later fields by their original byte offsets.  Clang marks
    # data alignment with zero-filled .p2align directives (code uses 0x90),
    # so remove those data-only boundaries before assembly.
    sed -E \
        -e 's/\.p2align[[:space:]]+[1-9], 0x0/.p2align\t0, 0x0/' \
        -e 's/(\.comm[[:space:]]+[^,]+,[^,]+),[2-9][0-9]*/\1,1/' \
        "$assembly_file" > "$packed_assembly_file"
    "$compiler" -Qunused-arguments -c "$packed_assembly_file" \
        -o "$object_file"
    objects+=("$object_file")
done

runtime_state_object="$object_root/qmajik_runtime_state.o"
"${source_common[@]}" -w -c \
    "$repo_root/recomp/modern/qmajik_runtime_state.c" \
    -o "$runtime_state_object"
objects+=("$runtime_state_object")

host_object="$object_root/qmajik_modern.o"
"${host_common[@]}" -w -c "$repo_root/recomp/modern/qmajik_modern.c" \
    -o "$host_object"
objects+=("$host_object")

"$compiler" -Qunused-arguments -g "${objects[@]}" "${sdl_libs[@]}" \
    -o "$build_root/qmajik-c-modern"

printf '%s\n' "$build_root/qmajik-c-modern"
