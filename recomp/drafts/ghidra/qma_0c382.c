/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1432 at 1af5:1432
 * Census entries: 1305:1432
 */


undefined2 __cdecl16far FUN_1af5_1432(int param_1,int param_2)

{
  undefined2 *puVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar2 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) != 0) {
    uVar3 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar1 = (undefined2 *)
             ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
    FUN_437f_06be(*puVar1,puVar1[1],0x4fe3);
    uVar2 = (undefined2)((ulong)DAT_50ac_000a >> 0x10);
    puVar1 = (undefined2 *)
             ((int)DAT_50ac_000a + *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) * 4);
    puVar1[1] = 0;
    *puVar1 = 0;
    *(undefined2 *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8) = 0;
  }
  return 0;
}

