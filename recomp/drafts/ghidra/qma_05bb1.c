/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_19e1 at 141d:19e1
 * Census entries: 0C2D:19E1
 */


undefined2 __cdecl16far FUN_141d_19e1(undefined4 param_1)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  if (((((int)(uint)*(byte *)(iVar1 + 0x2b) < DAT_5057_0114) ||
       (DAT_5057_0114 + DAT_5057_000e <= (int)(uint)*(byte *)(iVar1 + 0x2b))) ||
      ((int)(uint)*(byte *)(iVar1 + 0x2c) < DAT_5057_0116)) ||
     (DAT_5057_0116 + DAT_5057_000c <= (int)(uint)*(byte *)(iVar1 + 0x2c))) {
    uVar2 = 0;
  }
  else {
    uVar2 = 1;
  }
  return uVar2;
}

