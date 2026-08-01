/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_0e55 at 3844:0e55
 * Census entries: 3054:0E55
 */


void __cdecl16far FUN_3844_0e55(undefined4 param_1,undefined4 param_2)

{
  undefined2 uVar1;
  undefined2 uVar2;
  
  uVar1 = (undefined2)((ulong)param_2 >> 0x10);
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  FUN_141d_097d((uint)*(byte *)((int)param_2 + 0x2b) - (uint)*(byte *)((int)param_1 + 0x2b),
                (uint)*(byte *)((int)param_2 + 0x2c) - (uint)*(byte *)((int)param_1 + 0x2c),0x4fe3);
  return;
}

