/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_0ea1 at 2721:0ea1
 * Census entries: 1F31:0EA1
 */


undefined2 __cdecl16far FUN_2721_0ea1(undefined4 param_1,undefined4 param_2)

{
  byte *pbVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  int in_DX;
  int iVar5;
  undefined2 uVar6;
  undefined2 uVar7;
  int iVar8;
  
  uVar7 = 0x4fe3;
  FUN_4625_1249(0,0x4fe3);
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  iVar5 = (int)param_2;
  iVar2 = FUN_141d_2648(*(undefined2 *)(iVar5 + 0x14),*(undefined2 *)(iVar5 + 0x16),0x54);
  if (iVar2 == 0 && in_DX == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(699,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
  }
  iVar8 = in_DX;
  iVar3 = FUN_141d_2648(*(undefined2 *)(iVar5 + 0x14),*(undefined2 *)(iVar5 + 0x16),0x55,uVar7,iVar2
                        ,in_DX);
  if (iVar3 != 0 || in_DX != 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x2bf,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
  }
  FUN_141d_3151(*(undefined2 *)(iVar5 + 0x14),*(undefined2 *)(iVar5 + 0x16),0x45f,(int)param_1,
                param_1._2_2_);
  if ((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) {
    iVar3 = FUN_141d_2648(*(undefined2 *)(iVar5 + 0x14),*(undefined2 *)(iVar5 + 0x16),0x57);
    if (iVar3 != 0 || in_DX != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2cd,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
    }
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      iVar2 = DAT_5057_0145;
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x360,
                    (char *)s_sparkling_fountain_50ae_4ee9 + 8);
      uVar6 = FUN_1d01_05e5(iVar5,uVar6);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar2);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    iVar3 = DAT_5057_0145;
    FUN_141d_2ce5(iVar5,uVar6,iVar2,iVar8);
    uVar4 = FUN_141d_2597(iVar5,uVar6,0x53,0,1,0,0);
    iVar2 = FUN_141d_2648(*(undefined2 *)(iVar5 + 0x14),*(undefined2 *)(iVar5 + 0x16),0x91,uVar7,
                          uVar4,iVar3);
    if (iVar2 != 0 || iVar3 != 0) {
      FUN_141d_2ce5(iVar5,uVar6,iVar2,iVar3);
    }
    pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(iVar5 + 0xd) * 100 +
                      (uint)*(byte *)(iVar5 + 0xe) * 2 + 1);
    *pbVar1 = *pbVar1 | 1;
    iVar2 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
    *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar2;
  }
  return 1;
}

