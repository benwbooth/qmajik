/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2274 at 31b3:2274
 * Census entries: 29C3:2274
 */


undefined2 __cdecl16far FUN_31b3_2274(undefined4 param_1,int param_2,int param_3)

{
  byte *pbVar1;
  long lVar2;
  int iVar3;
  char *pcVar4;
  undefined2 uVar5;
  undefined2 *puVar6;
  undefined2 uVar7;
  
  pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar7 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  puVar6 = (undefined2 *)
           ((int)DAT_50ac_0012 + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4)
  ;
  iVar3 = FUN_141d_2648(*puVar6,puVar6[1],0x25,0x4fe3);
  uVar7 = (undefined2)((ulong)param_1 >> 0x10);
  if (pcVar4 == (char *)0x0 && iVar3 == 0) {
    lVar2 = (ulong)*(uint *)((int)param_1 + 0x12) * 0xffff;
    uVar5 = (undefined2)((ulong)lVar2 >> 0x10);
    uVar7 = FUN_31b3_00f9(0x25,0,(int)lVar2,0,0);
    FUN_1af5_019e(param_2,param_3,uVar7,uVar5);
  }
  else {
    *(int *)(iVar3 + 0x12) = *(int *)(iVar3 + 0x12) - *(int *)((int)param_1 + 0x12);
  }
  return 1;
}

