/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1904 at 31b3:1904
 * Census entries: 29C3:1904
 */


undefined2 __cdecl16far FUN_31b3_1904(undefined2 param_1,undefined2 param_2,undefined4 param_3)

{
  int iVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_3 >> 0x10);
  iVar1 = (int)param_3;
  *(int *)(iVar1 + 0x12) = *(int *)(iVar1 + 0x12) - *(int *)(iVar1 + 0x12) / 10;
  if (*(int *)(iVar1 + 0x12) < 1) {
    FUN_227b_000b(param_1,param_2,0x4fe3);
  }
  return 1;
}

