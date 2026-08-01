/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_05d3 at 174e:05d3
 * Census entries: 0F5E:05D3
 */


undefined2 __cdecl16far
FUN_174e_05d3(undefined2 *param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4,
             undefined2 param_5,undefined2 param_6)

{
  undefined2 *puVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  puVar1 = (undefined2 *)param_1;
  puVar1[4] = param_2;
  puVar1[8] = param_3;
  puVar1[9] = param_4;
  puVar1[7] = param_5;
  puVar1[5] = param_6;
  puVar1[1] = 0;
  *param_1 = 0;
  puVar1[3] = 0;
  puVar1[2] = 0;
  return 0;
}

