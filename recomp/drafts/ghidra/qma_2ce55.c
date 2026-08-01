/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_10f5 at 3bd6:10f5
 * Census entries: 33E6:10F5
 */


bool __cdecl16far FUN_3bd6_10f5(undefined4 param_1,undefined4 param_2)

{
  undefined2 uVar1;
  bool bVar2;
  
  uVar1 = (undefined2)((ulong)param_1 >> 0x10);
  bVar2 = (*(byte *)((int)param_1 + 0x2d) & 0x80) == 0;
  if (bVar2) {
    FUN_141d_2521((int)param_1,uVar1,0x8014,0,*(undefined2 *)((int)param_2 + 0x12),0x3fe,0x2d,0x4fe3
                 );
  }
  return !bVar2;
}

