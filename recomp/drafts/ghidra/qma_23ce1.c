/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_21b1 at 31b3:21b1
 * Census entries: 29C3:21B1
 */


undefined2 __cdecl16far FUN_31b3_21b1(undefined4 param_1,int param_2,int param_3)

{
  byte *pbVar1;
  uint uVar2;
  char *pcVar3;
  uint uVar4;
  undefined2 *puVar5;
  undefined2 uVar6;
  
  pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar6 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  puVar5 = (undefined2 *)
           ((int)DAT_50ac_0012 + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4)
  ;
  uVar2 = FUN_141d_2648(*puVar5,puVar5[1],0x25,0x4fe3);
  uVar4 = (uint)pcVar3 | uVar2;
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  if (uVar4 == 0) {
    uVar6 = FUN_31b3_00f9(0x25,0,*(undefined2 *)((int)param_1 + 0x12),0,0);
    FUN_1af5_019e(param_2,param_3,uVar6,uVar4);
  }
  else {
    *(int *)(uVar2 + 0x12) = *(int *)(uVar2 + 0x12) + *(int *)((int)param_1 + 0x12);
  }
  return 1;
}

