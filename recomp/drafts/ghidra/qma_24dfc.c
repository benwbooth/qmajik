/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_32cc at 31b3:32cc
 * Census entries: 29C3:32CC
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_31b3_32cc(undefined4 param_1)

{
  byte *pbVar1;
  undefined1 uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  
  if ((DAT_5057_0135._2_2_ == param_1._2_2_) && ((int)DAT_5057_0135 == (int)param_1)) {
    if ((DAT_5057_0145 == param_1._2_2_) &&
       ((DAT_5057_0143 == (int)param_1 &&
        (iVar5 = DAT_5057_0145,
        iVar6 = FUN_141d_2648(*(undefined2 *)((int)param_1 + 8),*(undefined2 *)((int)param_1 + 10),
                              0x8a,0x4fe3), iVar5 != 0 || iVar6 != 0)))) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x6e2,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  uVar3 = (uint)*(byte *)((int)param_1 + 0x2b);
  uVar4 = (uint)*(byte *)((int)param_1 + 0x2c);
  FUN_4625_1249(0xd);
  FUN_1af5_107b((int)param_1,param_1._2_2_);
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    FUN_1000_11c6(((uVar3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                  ((uVar4 - DAT_5057_0116) + 1) * DAT_6194_09a3);
    uVar2 = FUN_1d01_0eef(uVar3,uVar4);
    iVar5 = FUN_141d_1a33(uVar3,uVar4);
    if (iVar5 != 0) {
      FUN_1000_16bc(((uVar3 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((uVar4 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
      DAT_5057_0060 = uVar2;
      FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x70c,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  pbVar1 = (byte *)((int)DAT_5057_013b + uVar3 * 100 + uVar4 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  do {
    do {
      iVar5 = FUN_174e_0573(0x61);
      iVar5 = iVar5 + 1;
      iVar6 = FUN_174e_0573(0x2f);
      iVar6 = iVar6 + 1;
      iVar7 = FUN_4eb8_0006(iVar5 - uVar3);
    } while (iVar7 < 10);
    iVar7 = FUN_4eb8_0006(iVar6 - uVar4);
  } while (((iVar7 < 10) || (iVar7 = FUN_174e_2374(iVar5,iVar6), iVar7 == 0)) ||
          (iVar7 = FUN_1af5_1b6a(iVar5,iVar6), iVar7 == 0));
  *(byte *)((int)param_1 + 0x30) = *(byte *)((int)param_1 + 0x30) & 0xfb;
  FUN_1af5_1f73(iVar5,iVar6,(int)param_1,param_1._2_2_);
  if ((DAT_5057_0145 == param_1._2_2_) && (DAT_5057_0143 == (int)param_1)) {
    iVar5 = FUN_141d_19e1(DAT_5057_0143,DAT_5057_0145);
    if (iVar5 == 0) {
      uVar8 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar5 = (int)_DAT_5057_0143;
      FUN_141d_153a(*(undefined1 *)(iVar5 + 0x2b),*(undefined1 *)(iVar5 + 0x2c),0,4,
                    CONCAT11(0x50,*(undefined1 *)(iVar5 + 0x2e)));
    }
    FUN_2de8_2d71((int)param_1,param_1._2_2_);
  }
  return 1;
}

