/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0afe at 1af5:0afe
 * Census entries: 1305:0AFE
 */


undefined2 __cdecl16far FUN_1af5_0afe(int param_1,int param_2,undefined2 param_3)

{
  int *piVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
  piVar1 = (int *)((int)DAT_50ac_000a +
                  *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
  if (*piVar1 != 0 || piVar1[1] != 0) {
    FUN_1af5_1432(param_1,param_2,0x4fe3);
  }
  *(undefined2 *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) = param_3;
  return 0;
}

