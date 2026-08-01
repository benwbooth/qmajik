/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2721_3cd2 at 2721:3cd2
 * Census entries: 1F31:3CD2
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_2721_3cd2(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  undefined2 uVar7;
  
  iVar4 = (int)DAT_5057_0135;
  uVar3 = DAT_5057_0135._2_2_;
  if ((((DAT_5057_0145 != param_1._2_2_) || (uVar6 = DAT_5057_0145, DAT_5057_0143 != (int)param_1))
      && (((DAT_5057_0135._2_2_ == DAT_5057_0145 && ((int)DAT_5057_0135 == DAT_5057_0143)) ||
          (uVar6 = DAT_5057_0135._2_2_,
          *(int *)((int)DAT_5057_0135 + 0xc) != 0 || *(int *)((int)DAT_5057_0135 + 0xe) != 0)))) ||
     ((*(int *)((int)DAT_5057_0135 + 0xc) != 0 || *(int *)((int)DAT_5057_0135 + 0xe) != 0 &&
      (*(int *)((int)param_1 + 0xc) == 0 && *(int *)((int)param_1 + 0xe) == 0)))) {
    *(uint *)((int)param_1 + 0x12) = DAT_5057_0135._2_2_;
    *(int *)((int)param_1 + 0x10) = iVar4;
    *(byte *)((int)param_1 + 0x30) = *(byte *)((int)param_1 + 0x30) & 0xfe;
    uVar6 = uVar3;
  }
  FUN_4625_1249(3,0x4fe3);
  uVar7 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
  uVar3 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                        *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                        *(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c));
  uVar6 = uVar6 | uVar3;
  if (uVar6 != 0) {
    if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
      uVar3 = DAT_5057_0145;
      uVar7 = FUN_1d01_05e5((int)param_2,param_2._2_2_);
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9d7,
                    (char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar7,uVar3);
    }
    else {
      uVar3 = DAT_5057_0145;
      uVar7 = FUN_1d01_05e5((int)param_2,param_2._2_2_);
      FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x9c7,
                    (char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar7,uVar3);
      uVar7 = FUN_1f48_005f((int)param_1,param_1._2_2_);
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar7,uVar3);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  FUN_1af5_1e4d(*(undefined1 *)((int)param_1 + 0x2b),*(undefined1 *)((int)param_1 + 0x2c),
                (int)param_2,param_2._2_2_);
  if ((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) {
    iVar4 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),0x1a)
    ;
    if (uVar6 != 0 || iVar4 != 0) {
      FUN_141d_2a22((int)param_1,param_1._2_2_,iVar4,uVar6);
    }
    uVar2 = *(undefined4 *)((uint)*(byte *)((int)param_2 + 0x13) * 4 + 0x4187);
    uVar2 = *(undefined4 *)((int)uVar2 + (uint)*(byte *)((int)param_2 + 0x12) * 0xb + 5);
    uVar7 = (undefined2)((ulong)uVar2 >> 0x10);
    uVar3 = 0;
    iVar4 = (int)uVar2 + (uint)*(byte *)((int)param_2 + 0xf) * 0x21;
    if ((*(uint *)(iVar4 + 0x1f) & 0x100) == 0) {
      uVar3 = (uint)*(byte *)((int)param_2 + 0xb) % 7;
      iVar4 = *(byte *)((int)param_2 + 0xb) / 7 + 1;
    }
    else {
      iVar4 = FUN_141d_1753(*(undefined2 *)(iVar4 + 0xe),*(undefined2 *)(iVar4 + 10),
                            *(undefined2 *)(iVar4 + 0xc));
    }
    FUN_141d_3151(*(undefined2 *)((int)param_2 + 0x14),*(undefined2 *)((int)param_2 + 0x16),0x402,
                  (int)param_1,param_1._2_2_);
    if (((*(int *)((int)param_2 + 0x10) == 0x80) || (iVar5 = FUN_174e_0573(0x14), 10 < iVar5)) ||
       (iVar5 = FUN_141d_2693(*(undefined2 *)((int)param_2 + 0x14),
                              *(undefined2 *)((int)param_2 + 0x16),0x41c), uVar3 == 0 && iVar5 == 0)
       ) {
      iVar4 = FUN_2721_419a((int)param_1,param_1._2_2_,iVar4);
      iVar5 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x40a,
                            *(undefined1 *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x1b));
      iVar4 = FUN_1d01_2316((int)param_1,param_1._2_2_,(int)param_2,param_2._2_2_,
                            iVar4 - (iVar4 * iVar5) / 100);
      piVar1 = (int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10);
      *piVar1 = *piVar1 - iVar4;
      if (((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) &&
         ((*(byte *)((int)param_1 + 0x2d) & 1) == 0)) {
        if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
          if ((*(byte *)((int)param_1 + 0x2d) & 4) != 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x9f5,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
          }
        }
        else if ((*(byte *)((int)param_1 + 0x2d) & 2) != 0) {
          uVar3 = DAT_5057_0145;
          uVar7 = FUN_1f48_005f((int)param_1,param_1._2_2_);
          FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa0e,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8,uVar7,uVar3);
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xa15,
                        (char *)s_sparkling_fountain_50ae_4ee9 + 8);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
      }
      if (((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) &&
         (*(int *)((int)*(undefined4 *)((int)param_1 + 0x14) + 0x10) < 0)) {
        FUN_1f48_1a4b((int)param_1,param_1._2_2_);
      }
      iVar4 = FUN_174e_0573(10);
      if (2 < iVar4) {
        return 1;
      }
      if (0x13 < *(byte *)((int)param_2 + 0xb)) {
        return 1;
      }
      if (*(int *)((int)param_2 + 0x10) == 0x80) {
        return 1;
      }
    }
    else {
      iVar4 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,*(undefined1 *)((int)param_1 + 0x2b),
                            *(undefined1 *)((int)param_1 + 0x2c));
      if (iVar4 != 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x9e6,(char *)s_sparkling_fountain_50ae_4ee9 + 8);
      }
      FUN_4625_1249(4);
      FUN_141d_3151(*(undefined2 *)((int)param_2 + 0x14),*(undefined2 *)((int)param_2 + 0x16),0x41c,
                    (int)param_2,param_2._2_2_);
    }
    FUN_3bd6_000b((int)param_2,param_2._2_2_,1,0);
  }
  return 1;
}

