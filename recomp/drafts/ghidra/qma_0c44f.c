/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_14ff at 1af5:14ff
 * Census entries: 1305:14FF
 */


undefined2 __cdecl16far FUN_1af5_14ff(int param_1,int param_2)

{
  undefined4 uVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar2 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  if (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) != 0) {
    uVar1 = *(undefined4 *)
             ((int)DAT_50ac_000e +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) * 4);
    uVar3 = (undefined2)((ulong)uVar1 >> 0x10);
    uVar2 = (undefined2)uVar1;
    FUN_1af5_107b(uVar2,uVar3,0x4fe3,uVar2);
    FUN_227b_318a(uVar2,uVar3);
    FUN_437f_0555(uVar2,uVar3);
  }
  return 0;
}

