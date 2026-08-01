/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_4253 at 3f51:4253
 * Census entries: 3761:4253
 */


undefined2 __cdecl16far FUN_3f51_4253(undefined4 param_1,byte param_2)

{
  byte *pbVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  if ((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) {
    pbVar1 = (byte *)((int)param_1 + 0x30);
    *pbVar1 = *pbVar1 & ~param_2;
  }
  return 1;
}

