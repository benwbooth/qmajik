/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0ea3 at 437f:0ea3
 * Census entries: 3B8F:0EA3
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_437f_0ea3(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  char cVar2;
  undefined2 *puVar3;
  undefined4 uVar4;
  long lVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  uint uVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  int iVar13;
  int iVar14;
  undefined2 uVar15;
  bool bVar16;
  undefined2 uVar17;
  undefined2 uStack_1a;
  int local_a;
  
  uVar17 = 0x4fe3;
  iVar14 = (int)((ulong)param_1 >> 0x10);
  iVar12 = (int)param_1;
  iVar6 = FUN_3bd6_2296(iVar12,iVar14,0x406,*(undefined1 *)((int)*(undefined4 *)(iVar12 + 0x14) + 6)
                        ,0x4fe3);
  iVar7 = (int)((char *)s_you_must_have_two_potions__5f81_0601 + 0xd + iVar6) / 2;
  if (iVar7 < 0) {
    iVar7 = 0;
  }
  iVar8 = FUN_3bd6_2296(iVar12,iVar14,0x409,
                        *(undefined1 *)((int)*(undefined4 *)(iVar12 + 0x14) + 0xd),uVar17);
  iVar7 = iVar7 + iVar8;
  uVar9 = FUN_3bd6_2296((int)param_2,param_2._2_2_,0x1d,0);
  lVar5 = CONCAT22(DAT_5057_0145,uVar9);
  if ((DAT_5057_0145 != param_2._2_2_) || (DAT_5057_0143 != (int)param_2)) {
    lVar5 = (ulong)uVar9 * 3;
  }
  iVar8 = (int)((ulong)lVar5 >> 0x10);
  iVar10 = (int)lVar5;
  if (0x5a < iVar10) {
    iVar10 = 0x5a;
  }
  if (*(int *)(iVar12 + 0x1c) != 0 || *(int *)(iVar12 + 0x1e) != 0) {
    bVar16 = false;
    piVar1 = (int *)*(undefined4 *)(iVar12 + 0x1c);
    if (*piVar1 != 0 || ((int *)piVar1)[1] != 0) {
      uVar17 = (undefined2)((ulong)*(undefined4 *)*(undefined4 *)(iVar12 + 0x1c) >> 0x10);
      iVar11 = (int)*(undefined4 *)*(undefined4 *)(iVar12 + 0x1c);
      iVar13 = FUN_141d_2648(*(undefined2 *)(iVar11 + 0x14),*(undefined2 *)(iVar11 + 0x16),0x4c);
      if (iVar8 != 0 || iVar13 != 0) {
        FUN_4625_1249(0x13);
        if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar12)) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x278,0x613b);
        }
        *(char *)(iVar11 + 10) = *(char *)(iVar11 + 10) + -1;
        if (*(char *)(iVar11 + 10) == '\0') {
          piVar1 = (int *)*(undefined4 *)(iVar12 + 0x1c);
          uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar12 + 0x1c) >> 0x10);
          iVar8 = (int)*(undefined4 *)(iVar12 + 0x1c);
          if ((((int *)piVar1)[1] == *(int *)(iVar8 + 6)) && (*piVar1 == *(int *)(iVar8 + 4))) {
            uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar12 + 0x1c) >> 0x10);
            iVar8 = (int)*(undefined4 *)(iVar12 + 0x1c);
            *(undefined2 *)(iVar8 + 6) = 0;
            *(undefined2 *)(iVar8 + 4) = 0;
          }
          puVar3 = (undefined2 *)*(undefined4 *)(iVar12 + 0x1c);
          ((undefined2 *)puVar3)[1] = 0;
          *puVar3 = 0;
          if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar12)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x297,0x613b);
          }
          *(undefined1 *)(iVar11 + 0xd) = 0;
          *(undefined1 *)(iVar11 + 0xe) = 0;
          FUN_3bd6_000b(iVar11,uVar17,0);
        }
      }
      uVar4 = *(undefined4 *)((uint)*(byte *)(iVar11 + 0x13) * 4 + 0x4187);
      uVar4 = *(undefined4 *)((int)uVar4 + (uint)*(byte *)(iVar11 + 0x12) * 0xb + 5);
      uStack_1a = (undefined2)((ulong)uVar4 >> 0x10);
      iVar8 = 0;
      iVar13 = (int)uVar4 + (uint)*(byte *)(iVar11 + 0xf) * 0x21;
      bVar16 = (*(uint *)(iVar13 + 0x1f) & 0x100) != 0;
      if (bVar16) {
        iVar13 = FUN_141d_1753(*(undefined2 *)(iVar13 + 0xe),*(undefined2 *)(iVar13 + 10),
                               *(undefined2 *)(iVar13 + 0xc));
        iVar7 = iVar7 + iVar13;
      }
      FUN_141d_3151(*(undefined2 *)(iVar11 + 0x14),*(undefined2 *)(iVar11 + 0x16),0x402,(int)param_2
                    ,param_2._2_2_);
      if ((*(byte *)((int)param_2 + 0x2d) & 0x80) != 0) {
        return 1;
      }
      iVar7 = FUN_1d01_2316((int)param_2,param_2._2_2_,iVar11,uVar17,iVar7);
      if ((*(byte *)((int)param_2 + 0x2d) & 0x80) != 0) {
        return 1;
      }
    }
    cVar2 = *(char *)(iVar12 + 0x26);
    if (((!bVar16) ||
        (((*(char *)(iVar12 + 0x27) == '\0' && (0x12 < iVar6)) &&
         ((((cVar2 == '\x01' ||
            ((((cVar2 == '\x15' || (cVar2 == '\x04')) || (cVar2 == '\x05')) ||
             ((cVar2 == '\x03' || (cVar2 == '\r')))))) || (cVar2 == '\x0f')) || (cVar2 == '\x06'))))
        )) && (uVar17 = (undefined2)((ulong)*(undefined4 *)(iVar12 + 0x1c) >> 0x10),
              iVar6 = (int)*(undefined4 *)(iVar12 + 0x1c),
              *(int *)(iVar6 + 4) != 0 || *(int *)(iVar6 + 6) != 0)) {
      uVar17 = (undefined2)((ulong)*(undefined4 *)(iVar12 + 0x1c) >> 0x10);
      iVar6 = (int)*(undefined4 *)(iVar12 + 0x1c);
      iVar8 = *(int *)(iVar6 + 6);
      piVar1 = (int *)*(undefined4 *)(iVar12 + 0x1c);
      if ((iVar8 != ((int *)piVar1)[1]) || (*(int *)(iVar6 + 4) != *piVar1)) {
        uVar4 = *(undefined4 *)((int)*(undefined4 *)(iVar12 + 0x1c) + 4);
        uVar17 = (undefined2)((ulong)uVar4 >> 0x10);
        iVar13 = (int)uVar4;
        iVar6 = FUN_141d_2648(*(undefined2 *)(iVar13 + 0x14),*(undefined2 *)(iVar13 + 0x16),0x4c);
        if (iVar8 != 0 || iVar6 != 0) {
          FUN_4625_1249(0x13);
          if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar12)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x278,0x613b);
          }
          *(char *)(iVar13 + 10) = *(char *)(iVar13 + 10) + -1;
          if (*(char *)(iVar13 + 10) == '\0') {
            uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar12 + 0x1c) >> 0x10);
            iVar6 = (int)*(undefined4 *)(iVar12 + 0x1c);
            *(undefined2 *)(iVar6 + 6) = 0;
            *(undefined2 *)(iVar6 + 4) = 0;
            if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar12)) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x297,0x613b);
            }
            *(undefined1 *)(iVar13 + 0xd) = 0;
            *(undefined1 *)(iVar13 + 0xe) = 0;
            FUN_3bd6_000b(iVar13,uVar17,0);
          }
        }
        uVar4 = *(undefined4 *)((uint)*(byte *)(iVar13 + 0x13) * 4 + 0x4187);
        uVar4 = *(undefined4 *)((int)uVar4 + (uint)*(byte *)(iVar13 + 0x12) * 0xb + 5);
        uStack_1a = (undefined2)((ulong)uVar4 >> 0x10);
        iVar8 = 0;
        iVar6 = (int)uVar4 + (uint)*(byte *)(iVar13 + 0xf) * 0x21;
        if ((*(uint *)(iVar6 + 0x1f) & 0x100) != 0) {
          if (bVar16) {
            iVar11 = FUN_44f9_00dd(iVar12,iVar14,(int)param_2,param_2._2_2_);
            if (iVar11 == 0) goto LAB_437f_135e;
            FUN_4625_1249(1);
          }
          iVar6 = FUN_141d_1753(*(undefined2 *)(iVar6 + 0xe),*(undefined2 *)(iVar6 + 10),
                                *(undefined2 *)(iVar6 + 0xc));
          FUN_141d_3151(*(undefined2 *)(iVar13 + 0x14),*(undefined2 *)(iVar13 + 0x16),0x402,
                        (int)param_2,param_2._2_2_);
          if ((*(byte *)((int)param_2 + 0x2d) & 0x80) != 0) {
            return 1;
          }
          iVar7 = FUN_1d01_2316((int)param_2,param_2._2_2_,iVar13,uVar17,iVar7 + iVar6);
          if ((*(byte *)((int)param_2 + 0x2d) & 0x80) != 0) {
            return 1;
          }
        }
      }
    }
  }
LAB_437f_135e:
  iVar6 = FUN_141d_2693(*(undefined2 *)((int)param_2 + 8),*(undefined2 *)((int)param_2 + 10),0x405);
  if (iVar6 != 0 || iVar8 != 0) {
    puVar3 = (undefined2 *)(*(int *)(iVar6 + 10) * 4 + 0x16d1);
    (*(code *)*puVar3)(0x141d,(int)param_2,param_2._2_2_,iVar6,iVar8);
  }
  iVar7 = FUN_2721_419a((int)param_2,param_2._2_2_,iVar7);
  iVar6 = FUN_3bd6_2296((int)param_2,param_2._2_2_,0x40a,
                        *(undefined1 *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x1b));
  iVar10 = iVar10 + iVar6;
  if (0x5a < iVar10) {
    iVar10 = 0x5a;
  }
  iVar7 = iVar7 - (iVar7 * iVar10) / 100;
  if (iVar7 < 0) {
    iVar7 = 0;
  }
  piVar1 = (int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x10);
  *piVar1 = *piVar1 - iVar7;
  local_a = *(int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x10);
  if ((DAT_5057_0145 == iVar14) && (DAT_5057_0143 == iVar12)) {
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2ac,0x613b,iVar7);
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  if (local_a < 1) {
    local_a = 0;
  }
  else {
    local_a = *(int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0xe) / local_a;
  }
  if ((local_a == 0) || (1 < local_a)) {
    if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2dd,0x613b);
    }
    else {
      iVar6 = DAT_5057_0145;
      FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2cc,0x613b);
      uVar17 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
      iVar7 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                            *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                            *(undefined1 *)((int)param_2 + 0x2b),
                            *(undefined1 *)((int)param_2 + 0x2c));
      if (iVar7 == 0) {
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2d1,0x613b);
      }
      else {
        uVar17 = FUN_1f48_005f((int)param_2,param_2._2_2_);
        FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar17,iVar6);
      }
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x2d9,0x613b);
    }
    if (local_a < 5) {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                    *(undefined2 *)(local_a * 4 + 6),*(undefined2 *)(local_a * 4 + 8));
    }
    else {
      FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,DAT_613b_001a,
                    DAT_613b_001c);
    }
    if (((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) ||
       (iVar6 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                              *(undefined1 *)(DAT_5057_0143 + 0x2c),
                              *(undefined1 *)((int)param_2 + 0x2b),
                              *(undefined1 *)((int)param_2 + 0x2c)), iVar6 != 0)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
  }
  iVar6 = DAT_5057_0145;
  if ((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) {
    FUN_2de8_0059((int)param_2,param_2._2_2_);
  }
  else if ((*(int *)((int)param_2 + 0xc) == 0 && *(int *)((int)param_2 + 0xe) == 0) &&
          (iVar7 = FUN_174e_0573(0x14), iVar7 < 3)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x2e5,0x613b);
  }
  if (*(int *)((int)*(undefined4 *)((int)param_2 + 0x14) + 0x10) < 0) {
    FUN_1f48_1a4b((int)param_2,param_2._2_2_);
  }
  if ((*(byte *)((int)param_2 + 0x2d) & 0x80) == 0) {
    iVar7 = FUN_141d_2648(*(undefined2 *)((int)param_2 + 8),*(undefined2 *)((int)param_2 + 10),0x1a)
    ;
    if (iVar6 != 0 || iVar7 != 0) {
      FUN_141d_2a22((int)param_2,param_2._2_2_,iVar7,iVar6);
    }
    if (((DAT_5057_0145 == param_2._2_2_) && (DAT_5057_0143 == (int)param_2)) ||
       (*(int *)((int)param_2 + 0xc) != 0 || *(int *)((int)param_2 + 0xe) != 0)) {
      if ((*(byte *)((int)param_2 + 0x2d) & 1) != 0) {
        return 1;
      }
      iVar6 = FUN_141d_0ea1(*(undefined1 *)(DAT_5057_0143 + 0x2b),
                            *(undefined1 *)(DAT_5057_0143 + 0x2c),
                            *(undefined1 *)((int)param_2 + 0x2b),
                            *(undefined1 *)((int)param_2 + 0x2c));
      if (iVar6 != 0) {
        if ((*(byte *)((int)param_2 + 0x2d) & 4) != 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x2fd,0x613b);
        }
        goto LAB_437f_177d;
      }
    }
    else {
      *(byte *)((int)param_2 + 0x30) = *(byte *)((int)param_2 + 0x30) & 0xfe;
      if (((*(byte *)((int)param_2 + 0x2d) & 2) != 0) &&
         (uVar17 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10),
         iVar6 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                               *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),
                               *(undefined1 *)((int)param_2 + 0x2b),
                               *(undefined1 *)((int)param_2 + 0x2c)), iVar6 != 0)) {
LAB_437f_177d:
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x31b,0x613b);
      }
    }
    FUN_3f51_41f9((int)param_2,param_2._2_2_,1);
  }
  return 1;
}

