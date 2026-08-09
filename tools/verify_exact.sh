#!/usr/bin/env bash
# Recompile the named translation units, relink, and prove the rebuilt
# MAJIK.EXE is still byte-identical to the original.
#
#   tools/verify_exact.sh gameinit menuall ...   # recompile selected TUs first
#   tools/verify_exact.sh                        # clean full verification
set -e
cd "$(dirname "$0")/.."

declare -A FLAGS=(
  [gameinit]="-zCC041D0 -zSD40570"  [mapall]="-zCC074E0"
  [cellrm]="-zCC0AF50 -zSD40AC0"    [worldsys]="-zCC0D010"
  [actorsys]="-zCC0F480"            [menuall]="-zCC127B0"
  [commands]="-zCC17210 -zSD4BA10"   [itemcmd]="-zCC1BBC0"
  [typeall]="-zCC1DE80"             [statall]="-zCC21B30 -zSD4F0F0"
  [effacts]="-zCC254C0 -zSD4F810"     [navall]="-zCC28440 -zSD4FF00"
  [fightall]="-zCC2BD60"            [itemall]="-zCC2F510"
  [poolmem]="-zCC337F0 -zSD513B0"   [parley]="-zCC34F90 -zSD516D0"
  [display]="-zCC36250"             [statview]="-zCC38740"
  [deitysys]="-zCC3AC80 -zSD52BD0"
)

if (($# == 0)); then
  set -- gameinit mapall cellrm worldsys actorsys menuall commands itemcmd \
    typeall statall effacts navall fightall itemall poolmem parley display \
    statview deitysys
fi

for tu in "$@"; do
  extra=${FLAGS[$tu]:?unknown TU $tu}
  flagargs=""
  for f in $extra; do flagargs+=" --flag $f"; done
  echo "compile $tu"
  cargo run -q -p qmajik-recomp -- compile \
    --toolchain recomp/toolchains/tc201 \
    --source "recomp/source/$tu.c" \
    --flag -mh --flag -O --flag -Z --flag -k $flagargs >/dev/null
done

cargo run -q -p qmajik-recomp -- link \
  --manifest recomp/program.json \
  --toolchain recomp/toolchains/tc201 \
  --output recomp/build/verify \
  --reuse-objects >/dev/null

cargo run -q -p qmajik-recomp -- exe-diff \
  --original original/game/qmajik/MAJIK.EXE \
  --rebuilt recomp/build/verify/MAJIK.EXE >/dev/null \
  && echo "EXACT: still byte-identical"
