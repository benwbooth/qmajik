/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_010c at 3f51:010c
 * Census entries: 3761:010C
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 FUN_3f51_010c(undefined2 param_1,undefined4 param_2,undefined4 param_3)

{
  byte *pbVar1;
  undefined2 *puVar2;
  undefined4 *puVar3;
  undefined4 uVar4;
  bool bVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  char *pcVar9;
  char *extraout_DX;
  char *extraout_DX_00;
  int iVar10;
  int iVar11;
  uint uVar12;
  undefined2 uVar13;
  char *pcVar14;
  undefined2 uVar15;
  undefined4 *puStack_8;
  int iStack_6;
  int local_4;
  
  uVar13 = (undefined2)((ulong)param_3 >> 0x10);
  iVar10 = (int)param_3;
  uVar12 = *(uint *)(iVar10 + 8) & 0x7fff;
  pcVar14 = (char *)((ulong)param_2 >> 0x10);
  iVar11 = (int)param_2;
  pbVar1 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(iVar11 + 0x2b) * 100 +
                    (uint)*(byte *)(iVar11 + 0x2c) * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  if ((DAT_5057_0145 == pcVar14) && (DAT_5057_0143 == iVar11)) {
    FUN_4625_1249(0xf);
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd0,0x60d9);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(uVar12 * 0x21 + 5),*(undefined2 *)(uVar12 * 0x21 + 7));
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd2,0x60d9);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  pcVar9 = DAT_5057_0145;
  iVar6 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),*(undefined1 *)(DAT_5057_0143 + 0x2c),
                        *(undefined1 *)(iVar11 + 0x2b),*(undefined1 *)(iVar11 + 0x2c),0x4fe3);
  iVar7 = (int)DAT_5057_0135;
  if (pcVar9 != (char *)0x0 || iVar6 != 0) {
    FUN_4625_1249(0xf);
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xd0,0x60d9);
    uVar15 = (undefined2)((ulong)uVar12 * 0x21 >> 0x10);
    iVar10 = (int)((ulong)uVar12 * 0x21);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar10 + 5),*(undefined2 *)(iVar10 + 7));
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xdd,0x60d9);
    uVar13 = FUN_1f48_005f(iVar11,pcVar14);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar13,uVar15);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xdb,0x60d9);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  if ((((DAT_5057_0135._2_2_ != pcVar14) || ((int)DAT_5057_0135 != iVar11)) &&
      (*(int *)(iVar11 + 0xc) == 0 && *(int *)(iVar11 + 0xe) == 0)) &&
     ((DAT_5057_0135._2_2_ == DAT_5057_0145 && ((int)DAT_5057_0135 == DAT_5057_0143)))) {
    *(undefined2 *)(iVar11 + 0x12) = DAT_5057_0135._2_2_;
    *(int *)(iVar11 + 0x10) = iVar7;
  }
  local_4 = FUN_3bd6_14fc(iVar11,pcVar14,*(undefined2 *)(uVar12 * 0x21 + 0x15));
  if ((DAT_5057_0145 != pcVar14) || (DAT_5057_0143 != iVar11)) {
    local_4 = local_4 * 3;
  }
  if (0x5a < local_4) {
    local_4 = 0x5a;
  }
  iVar7 = FUN_141d_1753(1,*(int *)(iVar10 + 0x12) / 7 + 1,*(undefined2 *)(uVar12 * 0x21 + 0x19));
  iVar7 = (iVar7 + 2) - ((iVar7 + 2) * local_4) / 100;
  if (iVar7 < 0) {
    iVar7 = 0;
  }
  if (iVar7 != 0) {
    uVar13 = FUN_3f51_0483();
    return uVar13;
  }
  if ((DAT_5057_0145 == pcVar14) && (DAT_5057_0143 == iVar11)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0xe8,0x60d9);
  }
  pcVar9 = DAT_5057_0145;
  uVar8 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),*(undefined1 *)(DAT_5057_0143 + 0x2c),
                        *(undefined1 *)(iVar11 + 0x2b),*(undefined1 *)(iVar11 + 0x2c));
  uVar8 = (uint)pcVar9 | uVar8;
  if (uVar8 != 0) {
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xe3,0x60d9);
    uVar13 = FUN_1f48_005f(iVar11,pcVar14);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar13,uVar8);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xff,0x60d9);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  puVar2 = (undefined2 *)((int)*(undefined4 *)(iVar11 + 0x14) + 0x10);
  *puVar2 = *puVar2;
  if ((DAT_5057_0145 == pcVar14) && (DAT_5057_0143 == iVar11)) {
    FUN_4874_0143(iVar11,pcVar14);
  }
  pcVar9 = DAT_5057_0145;
  if ((DAT_5057_0145 == pcVar14) && (DAT_5057_0143 == iVar11)) {
    if ((((uVar12 == 0x26) || (((uVar12 == 0x4f || (uVar12 == 0x12)) || (uVar12 == 0x38)))) ||
        (uVar12 == 0x3e)) && (iVar7 = FUN_174e_0573(100), iVar7 < *(int *)(iVar10 + 0x12))) {
      puVar3 = (undefined4 *)*(undefined4 *)(iVar11 + 0x18);
      while( true ) {
        puStack_8 = (undefined4 *)puVar3;
        iStack_6 = (int)((ulong)puVar3 >> 0x10);
        if (puStack_8 == (undefined4 *)0x0 && iStack_6 == 0) break;
        uVar4 = *(undefined4 *)((uint)*(byte *)((int)puStack_8 + 0x13) * 4 + 0x4187);
        uVar15 = (undefined2)((ulong)uVar4 >> 0x10);
        iVar7 = (int)uVar4 + (uint)*(byte *)((int)puStack_8 + 0x12) * 0xb;
        pcVar9 = (char *)*(int *)(iVar7 + 7);
        if (((pcVar9 == (char *)s_long_knife_50ae_43f6 + 8) && (*(int *)(iVar7 + 5) == 0x2680)) &&
           (iVar7 = FUN_174e_0573(100), iVar7 < 0x22)) {
          FUN_3f51_0004(0x174e,iVar11,pcVar14,puStack_8,iStack_6,0x114,0x60d9);
          pcVar9 = extraout_DX;
          break;
        }
        puVar3 = (undefined4 *)*puVar3;
      }
    }
    if ((((uVar12 == 0x51) || (uVar12 == 0x14)) || ((uVar12 == 0x37 || (uVar12 == 0x3d)))) &&
       (iVar7 = FUN_174e_0573(100), iVar7 < *(int *)(iVar10 + 0x12))) {
      puVar3 = (undefined4 *)*(undefined4 *)(iVar11 + 0x18);
      while( true ) {
        puStack_8 = (undefined4 *)puVar3;
        iStack_6 = (int)((ulong)puVar3 >> 0x10);
        if (puStack_8 == (undefined4 *)0x0 && iStack_6 == 0) break;
        uVar4 = *(undefined4 *)((uint)*(byte *)((int)puStack_8 + 0x13) * 4 + 0x4187);
        uVar13 = (undefined2)((ulong)uVar4 >> 0x10);
        iVar10 = (int)uVar4 + (uint)*(byte *)((int)puStack_8 + 0x12) * 0xb;
        pcVar9 = (char *)*(int *)(iVar10 + 7);
        if (((pcVar9 == (char *)s_long_knife_50ae_43f6 + 8) && (*(int *)(iVar10 + 5) == 0x2a7f)) &&
           (iVar10 = FUN_174e_0573(100), iVar10 < 0x22)) {
          FUN_3f51_0004(0x174e,iVar11,pcVar14,puStack_8,iStack_6,0x11b,0x60d9);
          pcVar9 = extraout_DX_00;
          break;
        }
        puVar3 = (undefined4 *)*puVar3;
      }
    }
  }
  if (*(int *)((int)*(undefined4 *)(iVar11 + 0x14) + 0x10) < 0) {
    FUN_1f48_1a4b(iVar11,pcVar14);
    uVar13 = 1;
  }
  else {
    if ((*(byte *)(iVar11 + 0x2d) & 2) != 0) {
      FUN_3f51_41f9(iVar11,pcVar14,1);
      uVar13 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                             *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                             *(undefined1 *)(iVar11 + 0x2b),*(undefined1 *)(iVar11 + 0x2c));
      bVar5 = pcVar9 != (char *)0x0;
      pcVar9 = (char *)0x0;
      if (bVar5 || iVar10 != 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x121,0x60d9);
      }
    }
    FUN_2de8_0059(iVar11,pcVar14);
    iVar10 = FUN_141d_2648(*(undefined2 *)(iVar11 + 8),*(undefined2 *)(iVar11 + 10),0x1a);
    if (pcVar9 != (char *)0x0 || iVar10 != 0) {
      FUN_141d_2a22(iVar11,pcVar14,iVar10,pcVar9);
    }
    uVar13 = 0;
  }
  return uVar13;
}

