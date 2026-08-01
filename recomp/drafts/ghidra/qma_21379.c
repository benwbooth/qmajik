/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_34f9 at 2de8:34f9
 * Census entries: 25F8:34F9
 */


undefined2 __cdecl16far
FUN_2de8_34f9(int param_1,int param_2,undefined2 param_3,int param_4,int param_5)

{
  byte *pbVar1;
  int iVar2;
  undefined2 *puVar3;
  undefined2 uVar4;
  int local_6;
  char *pcStack_4;
  
  iVar2 = FUN_174e_2374(param_1,param_2,0x4fe3);
  if (iVar2 != 0) {
    pcStack_4 = (char *)s_long_knife_50ae_43f6 + 6;
    uVar4 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
    puVar3 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 4) * 4);
    local_6 = FUN_141d_2648(*puVar3,puVar3[1],param_3);
    if (local_6 == 0 && pcStack_4 == (char *)0x0) {
      local_6 = FUN_31b3_00f9(param_3,0,0,0,0);
      FUN_1af5_019e(param_1,param_2,local_6,pcStack_4);
    }
    if ((local_6 != 0 || pcStack_4 != (char *)0x0) &&
       (*(int *)(local_6 + 0x12) = *(int *)(local_6 + 0x12) + param_4 * param_5,
       *(int *)(local_6 + 0x12) == 0)) {
      FUN_1af5_0004(param_1,param_2,local_6,pcStack_4);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
  }
  return 0;
}

