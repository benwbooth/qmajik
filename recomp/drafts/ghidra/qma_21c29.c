/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_00f9 at 31b3:00f9
 * Census entries: 29C3:00F9
 */


undefined2 * __cdecl16far
FUN_31b3_00f9(undefined2 param_1,undefined2 param_2,undefined2 param_3,undefined2 param_4,
             undefined2 param_5)

{
  undefined2 *puVar1;
  undefined2 in_DX;
  undefined4 local_6;
  
  puVar1 = (undefined2 *)FUN_437f_000b(0x4fe3);
  local_6 = (undefined2 *)CONCAT22(in_DX,puVar1);
  puVar1[4] = param_1;
  puVar1[8] = param_2;
  puVar1[9] = param_3;
  puVar1[7] = param_4;
  puVar1[5] = param_5;
  puVar1[1] = 0;
  *local_6 = 0;
  puVar1[3] = 0;
  puVar1[2] = 0;
  return puVar1;
}

