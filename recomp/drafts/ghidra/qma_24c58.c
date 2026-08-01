/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_3128 at 31b3:3128
 * Census entries: 29C3:3128
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_3128(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  undefined2 in_DX;
  uint uVar5;
  undefined2 uVar6;
  
  iVar1 = FUN_31b3_302d((int)param_1,param_1._2_2_,0,0x4fe3);
  if (iVar1 != 0) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x6ce,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    return 1;
  }
  uVar6 = (undefined2)((ulong)param_2 >> 0x10);
  iVar1 = (int)param_2;
  uVar2 = FUN_141d_2521((int)param_1,param_1._2_2_,0x38,0,*(undefined2 *)(iVar1 + 0x12),0,0);
  FUN_141d_26de(0,(int)param_1,param_1._2_2_,0,0,uVar2,in_DX,*(int *)(iVar1 + 0x12) * 3,0x8e,0);
  if ((DAT_5057_0145 != param_1._2_2_) || (DAT_5057_0143 != (int)param_1)) {
    uVar5 = DAT_5057_0145;
    uVar3 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                          *(undefined1 *)(DAT_5057_0143 + 0x2c),*(undefined1 *)((int)param_1 + 0x2b)
                          ,*(undefined1 *)((int)param_1 + 0x2c));
    uVar5 = uVar5 | uVar3;
    if (uVar5 == 0) {
      iVar4 = FUN_3bd6_14fc((int)param_1,param_1._2_2_,0x38);
      if (iVar4 < 0x4c) {
        return 1;
      }
      iVar4 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),
                            0xa9);
      if (uVar5 != 0 || iVar4 != 0) {
        return 1;
      }
      FUN_31b3_1399((int)param_1,param_1._2_2_,iVar1,uVar6);
      return 1;
    }
  }
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x690,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  else {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x698,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x6c1,
                (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

