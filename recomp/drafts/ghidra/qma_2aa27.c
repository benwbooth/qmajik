/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_25e7 at 3844:25e7
 * Census entries: 3054:25E7
 */


undefined2 __cdecl16far FUN_3844_25e7(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  
  uVar5 = 0x4fe3;
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x886,0x5ff0,0x4fe3);
  }
  uVar4 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = *(int *)((int)param_2 + 0x12) / 3;
  if (iVar2 == 0) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x899,0x5ff0,0x4fe3);
    }
  }
  else if (iVar2 == 1) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x8ab,0x5ff0,0x4fe3);
    }
  }
  else if (iVar2 == 2) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x8be,0x5ff0,0x4fe3);
    }
    iVar2 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
    *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar2 / 2 + 1;
    iVar2 = FUN_174e_0573(100);
    iVar3 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x41e,
                          *(undefined1 *)((int)*(undefined4 *)((int)param_1 + 0x14) + 7));
    if (iVar3 * 2 < iVar2) {
      if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x8d8,0x5ff0);
      }
      iVar2 = DAT_5057_0145;
      iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                            *(undefined1 *)((int)param_1 + 0x2c));
      if (iVar3 != 0) {
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
        uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,iVar2);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x8fb,0x5ff0);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
    }
  }
  else {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x919,0x5ff0,0x4fe3);
    }
    iVar2 = DAT_5057_0145;
    iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                          *(undefined1 *)((int)param_1 + 0x2c));
    if (iVar3 != 0) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
      uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,iVar2);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x94a,0x5ff0);
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    iVar3 = FUN_3bd6_2237((int)param_1,param_1._2_2_);
    *(int *)((int)param_1 + 0x24) = *(int *)((int)param_1 + 0x24) + iVar3;
    iVar3 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x5d)
    ;
    if (iVar2 == 0 && iVar3 == 0) {
      piVar1 = (int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10);
      *piVar1 = *piVar1 - (*(int *)((int)param_2 + 0x12) / 3 + 1);
      if (*(int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10) < 0) {
        if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x962,0x5ff0,uVar5);
        }
        iVar2 = DAT_5057_0145;
        iVar3 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                              *(undefined1 *)((int)param_1 + 0x2c));
        if (iVar3 == 0) {
          FUN_1f48_1a4b((int)param_1,param_1._2_2_);
          return 1;
        }
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
        uVar5 = FUN_1f48_005f((int)param_1,param_1._2_2_);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar5,iVar2);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x96d,0x5ff0);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
    }
    else if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x976,0x5ff0,uVar5);
    }
  }
  return 0;
}

