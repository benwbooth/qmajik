/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_1592 at 1af5:1592
 * Census entries: 1305:1592
 */


undefined2 __cdecl16far FUN_1af5_1592(int param_1,int param_2)

{
  undefined2 *puVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar2 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) != 0) {
    uVar3 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar1 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
    FUN_437f_0767(*puVar1,puVar1[1],0x4fe3);
    uVar2 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar1 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
    puVar1[1] = 0;
    *puVar1 = 0;
    *(undefined2 *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) = 0;
  }
  return 0;
}

