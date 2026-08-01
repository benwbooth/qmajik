/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_0a63 at 1af5:0a63
 * Census entries: 1305:0A63
 */


undefined2 __cdecl16far FUN_1af5_0a63(int param_1,int param_2)

{
  int *piVar1;
  undefined2 uVar2;
  
  uVar2 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
  piVar1 = (int *)((int)DAT_50ac_000a +
                  *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
  if (*piVar1 != 0 || piVar1[1] != 0) {
    FUN_1af5_1432(param_1,param_2,0x4fe3);
  }
  uVar2 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) != 2) {
    *(undefined2 *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) = 6;
  }
  return 0;
}

