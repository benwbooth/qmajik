/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_204d at 3bd6:204d
 * Census entries: 33E6:204D
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_3bd6_204d(undefined4 param_1,int param_2,uint param_3)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  char *pcVar5;
  char *pcVar6;
  char *pcVar7;
  int iVar8;
  uint uVar9;
  undefined2 uVar10;
  
  iVar2 = FUN_174e_2374(param_2,param_3,0x4fe3);
  if (iVar2 != 0) {
    uVar10 = (undefined2)((ulong)param_1 >> 0x10);
    iVar8 = (int)param_1;
    uVar9 = *(uint *)(iVar8 + 8) & 0x7fff;
    pcVar5 = (char *)s_broad_sword_50ae_43a2 + 5;
    iVar2 = *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 6);
    if ((iVar2 != 3) && (iVar2 != 8)) {
      iVar2 = FUN_31b3_00f9(0x429,_DAT_6000_53a4,*(undefined2 *)(iVar8 + 0x12),0x45e,0x11);
      *(uint *)(iVar2 + 0xc) = *(uint *)(iVar2 + 0xc) | 1;
      pcVar6 = pcVar5;
      iVar3 = FUN_31b3_00f9(0x47,0,param_2 << 8 | param_3,0,0);
      pcVar7 = pcVar6;
      FUN_31b3_01cb(iVar2,pcVar5,iVar3,pcVar6);
      *(uint *)(iVar3 + 0xc) = *(uint *)(iVar3 + 0xc) | 1;
      uVar4 = FUN_31b3_00f9(0x48,0,0xa7,0x413,0);
      FUN_31b3_01cb(iVar3,pcVar6,uVar4,pcVar7);
      if (*(int *)(uVar9 * 0x21 + 0x15) != 0) {
        uVar4 = (undefined2)((ulong)uVar9 * 0x21 >> 0x10);
        iVar8 = FUN_31b3_00f9(*(undefined2 *)((int)((ulong)uVar9 * 0x21) + 0x15),
                              *(undefined2 *)(uVar9 * 0x21 + 0xb),*(undefined2 *)(iVar8 + 0x12),
                              0x3f1,*(undefined2 *)(uVar9 * 0x21 + 0x11));
        *(uint *)(iVar8 + 0xc) = *(uint *)(iVar8 + 0xc) | 1;
        FUN_31b3_01cb(iVar2,pcVar5,iVar8,uVar4);
        *(uint *)(iVar2 + 0xc) = *(uint *)(iVar2 + 0xc) | 2;
      }
      FUN_1af5_019e(param_2,param_3,iVar2,pcVar5);
      pbVar1 = (byte *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2 + 1);
      *pbVar1 = *pbVar1 | 1;
      FUN_141d_26de(100,0,0,0,0,iVar2,pcVar5,500,0x97,0);
    }
  }
  return 0;
}

