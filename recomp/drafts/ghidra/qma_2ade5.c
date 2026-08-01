/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3844_29a5 at 3844:29a5
 * Census entries: 3054:29A5
 */


undefined2 __cdecl16far FUN_3844_29a5(undefined4 param_1)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  iVar2 = FUN_174e_0573(100,0x4fe3);
  iVar5 = (int)((ulong)param_1 >> 0x10);
  iVar4 = (int)param_1;
  iVar3 = FUN_3bd6_2296(iVar4,iVar5,0x41e,*(undefined1 *)((int)*(undefined4 *)(iVar4 + 0x14) + 7));
  if (iVar2 < iVar3) {
    if ((DAT_5057_0145 == iVar5) && (DAT_5057_0143 == iVar4)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x99b,0x5ff0);
    }
    if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x9b8,0x5ff0);
    }
  }
  iVar2 = FUN_44f9_00dd((int)DAT_5057_0135,DAT_5057_0135._2_2_,iVar4,iVar5);
  if (iVar2 != 0) {
    iVar2 = *(int *)(iVar4 + 0x1a);
    iVar3 = *(int *)(iVar4 + 0x18);
    if (iVar2 != 0 || iVar3 != 0) {
      FUN_227b_3327(iVar4,iVar5,iVar3,iVar2,uVar6,iVar3);
      FUN_227b_3935((int)DAT_5057_0135,DAT_5057_0135._2_2_,iVar3,iVar2);
      if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) {
        iVar4 = DAT_5057_0135._2_2_;
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9ce,0x5ff0);
        uVar6 = FUN_1d01_05e5(iVar3,iVar2);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar4);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      iVar2 = FUN_141d_1128(iVar4,iVar5,*(undefined1 *)((int)DAT_5057_0135 + 0x2b),
                            *(undefined1 *)((int)DAT_5057_0135 + 0x2c));
      if (((iVar2 != 0) && (DAT_5057_0145 == iVar5)) && (DAT_5057_0143 == iVar4)) {
        iVar2 = DAT_5057_0145;
        FUN_4625_1249(0xd);
        FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x125,0x5ff0);
        uVar6 = FUN_1f48_005f((int)DAT_5057_0135,DAT_5057_0135._2_2_);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar6,iVar2);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9da,0x5ff0);
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      if ((DAT_5057_0135._2_2_ != DAT_5057_0145) || ((int)DAT_5057_0135 != DAT_5057_0143)) {
        FUN_1af5_107b((int)DAT_5057_0135,DAT_5057_0135._2_2_);
        FUN_1af5_1f73(0,0,(int)DAT_5057_0135,DAT_5057_0135._2_2_);
      }
    }
  }
  iVar2 = FUN_3bd6_2237((int)DAT_5057_0135,DAT_5057_0135._2_2_);
  piVar1 = (int *)((int)DAT_5057_0135 + 0x24);
  *piVar1 = *piVar1 + iVar2;
  return 1;
}

