/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_03c0 at 1f48:03c0
 * Census entries: 1758:03C0
 */


undefined1 * __cdecl16far FUN_1f48_03c0(undefined2 param_1,undefined2 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  undefined2 uVar2;
  undefined1 local_32 [40];
  undefined4 local_a;
  undefined2 local_6;
  undefined2 local_4;
  
  uVar2 = (undefined2)((ulong)param_3 >> 0x10);
  local_a = *(undefined4 *)(*(int *)((int)param_3 + 0x10) * 0xc + 0x3144);
  uVar1 = *(undefined4 *)((int)local_a + *(int *)((int)param_3 + 0x12) * 0x32);
  local_4 = (undefined2)((ulong)uVar1 >> 0x10);
  local_6 = (undefined2)uVar1;
  FUN_2bbc_1498(local_32);
  FUN_2bbc_14ca(local_32);
  return local_32;
}

