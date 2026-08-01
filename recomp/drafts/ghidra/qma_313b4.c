/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_1ea4 at 3f51:1ea4
 * Census entries: 3761:1EA4
 */


undefined2 __cdecl16far FUN_3f51_1ea4(undefined4 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  int *piVar3;
  undefined2 *puVar4;
  long lVar5;
  int iVar6;
  uint uVar7;
  char *in_DX;
  uint uVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  undefined2 uVar12;
  char *pcVar13;
  undefined2 uVar14;
  int local_14;
  int local_10;
  char *pcStack_e;
  undefined2 local_c;
  char *local_a;
  undefined4 local_8;
  
  uVar12 = (undefined2)((ulong)param_1 >> 0x10);
  iVar9 = (int)param_1;
  if (*(int *)(iVar9 + 0x1c) == 0 && *(int *)(iVar9 + 0x1e) == 0) {
    uVar12 = 0;
  }
  else {
    local_10 = 0;
    pcStack_e = (char *)0x0;
    FUN_174e_0007(0x4fe3);
    FUN_227b_0076();
    pcVar13 = (char *)((ulong)*(undefined4 *)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
    iVar10 = (int)*(undefined4 *)*(undefined4 *)(iVar9 + 0x1c);
    if (iVar10 != 0 || pcVar13 != (char *)0x0) {
      uVar1 = *(undefined4 *)((uint)*(byte *)(iVar10 + 0x13) * 4 + 0x4187);
      uVar14 = (undefined2)((ulong)uVar1 >> 0x10);
      iVar11 = (int)uVar1 + (uint)*(byte *)(iVar10 + 0x12) * 0xb;
      in_DX = (char *)*(int *)(iVar11 + 7);
      if ((in_DX == (char *)s_long_knife_50ae_43f6 + 8) && (*(int *)(iVar11 + 5) == 0x321a)) {
        FUN_227b_00cb(iVar10,pcVar13,0,0);
        local_10 = iVar10;
        pcStack_e = pcVar13;
      }
    }
    uVar1 = *(undefined4 *)((int)*(undefined4 *)(iVar9 + 0x1c) + 4);
    pcVar13 = (char *)((ulong)uVar1 >> 0x10);
    iVar10 = (int)uVar1;
    if (iVar10 != 0 || pcVar13 != (char *)0x0) {
      uVar1 = *(undefined4 *)((uint)*(byte *)(iVar10 + 0x13) * 4 + 0x4187);
      uVar14 = (undefined2)((ulong)uVar1 >> 0x10);
      iVar11 = (int)uVar1 + (uint)*(byte *)(iVar10 + 0x12) * 0xb;
      in_DX = (char *)*(int *)(iVar11 + 7);
      if ((in_DX == (char *)s_long_knife_50ae_43f6 + 8) && (*(int *)(iVar11 + 5) == 0x321a)) {
        FUN_227b_00cb(iVar10,pcVar13,0,0);
        local_10 = iVar10;
        pcStack_e = pcVar13;
      }
    }
    if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2b6,0x60d9);
    }
    if (1 < DAT_5a14_0ec4) {
      local_10 = FUN_227b_0453(0x2c6,0x60d9,1);
      pcStack_e = in_DX;
    }
    if (local_10 == 0 && pcStack_e == (char *)0x0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2d2,0x60d9);
    }
    if ((*(uint *)(local_10 + 0x10) & 0x20) != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x2da,0x60d9);
    }
    iVar10 = *(int *)((int)param_2 + 0x12);
    iVar11 = iVar10 % 5;
    iVar10 = iVar10 / 5 + 1;
    if (0 < iVar10) {
      FUN_227b_0076();
      local_14 = FUN_2721_000d(iVar9,uVar12);
      if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x2f8,0x60d9);
      }
      if (1 < DAT_5a14_0ec4) {
        local_14 = FUN_227b_0453(0x30d,0x60d9,0);
      }
      if (local_14 != 0 || iVar11 != 0) {
        iVar6 = iVar11;
        FUN_227b_0076();
        local_14 = FUN_2721_00d9(local_14,iVar11);
        if (DAT_5a14_0ec4 == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x31e,0x60d9);
        }
        if (1 < DAT_5a14_0ec4) {
          local_14 = FUN_227b_0453(0x335,0x60d9,0);
        }
        if (local_14 != 0 || iVar6 != 0) {
          iVar11 = iVar6;
          FUN_227b_0076();
          puVar2 = (undefined4 *)*(undefined4 *)(local_14 + 0x14);
          while (local_8._0_2_ = (undefined4 *)puVar2, local_8._2_2_ = (int)((ulong)puVar2 >> 0x10),
                (undefined4 *)local_8 != (undefined4 *)0x0 || local_8._2_2_ != 0) {
            if (((*(uint *)((undefined4 *)local_8 + 2) & 0x8000) != 0) &&
               (*(int *)(*(int *)((undefined4 *)local_8 + 2) * 2 + 6) != 0)) {
              FUN_227b_00cb((undefined4 *)local_8,local_8._2_2_,0,0);
            }
            while (local_8 = puVar2, (*(uint *)((undefined4 *)local_8 + 3) & 1) != 0) {
              puVar2 = (undefined4 *)*local_8;
            }
            puVar2 = (undefined4 *)*local_8;
          }
          iVar6 = FUN_227b_086f(0x341,0x60d9,0);
          if (iVar6 == 0 && iVar11 == 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x319,0x60d9);
          }
          iVar10 = FUN_174e_0573(iVar10 * 3);
          if (iVar10 < 2) {
            piVar3 = (int *)*(undefined4 *)(iVar9 + 0x1c);
            if (((char *)((int *)piVar3)[1] == pcStack_e) && (*piVar3 == local_10)) {
              puVar4 = (undefined2 *)*(undefined4 *)(iVar9 + 0x1c);
              ((undefined2 *)puVar4)[1] = 0;
              *puVar4 = 0;
            }
            uVar14 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
            iVar10 = (int)*(undefined4 *)(iVar9 + 0x1c);
            if (((char *)*(int *)(iVar10 + 6) == pcStack_e) && (*(int *)(iVar10 + 4) == local_10)) {
              uVar14 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
              iVar9 = (int)*(undefined4 *)(iVar9 + 0x1c);
              *(undefined2 *)(iVar9 + 6) = 0;
              *(undefined2 *)(iVar9 + 4) = 0;
            }
            FUN_437f_06be(local_10,pcStack_e);
            FUN_4625_1249(0xe);
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b(0x34e,0x60d9);
          }
          uVar7 = *(byte *)(iVar9 + 0x28) / 2;
          uVar8 = (uint)*(byte *)(iVar9 + 0x28) % 2;
          iVar9 = *(int *)(*(int *)(iVar6 + 8) * 2 + 6);
          if (iVar9 == 1) {
            uVar12 = FUN_31b3_00f9(*(undefined2 *)(iVar6 + 8),*(undefined2 *)(iVar6 + 0x10),uVar7,
                                   0x3ec,0x6e);
            local_a = pcStack_e;
            FUN_1d01_1e0b(local_10 + 0x14,pcStack_e,uVar12,uVar8,1);
            local_c = FUN_31b3_00f9(*(undefined2 *)(iVar6 + 8),*(undefined2 *)(iVar6 + 0x10),uVar7,
                                    0x3eb,0x7b);
          }
          else {
            if (iVar9 != 2) {
                    /* WARNING: Subroutine does not return */
              FUN_174e_030b(0x380,0x60d9);
            }
            lVar5 = (ulong)(*(uint *)(iVar6 + 8) & 0x7fff) * 0x21;
            local_a = (char *)((ulong)lVar5 >> 0x10);
            local_c = FUN_31b3_00f9(*(undefined2 *)(iVar6 + 8),*(undefined2 *)(iVar6 + 0x10),uVar7,
                                    0x417,*(undefined2 *)((int)lVar5 + 0xd));
          }
          FUN_1d01_1e0b(local_10 + 0x14,pcStack_e,local_c,local_a,0);
          *(uint *)(local_10 + 0x10) = *(uint *)(local_10 + 0x10) | 0x20;
          FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x371,0x60d9);
          iVar9 = (*(uint *)(iVar6 + 8) & 0x7fff) * 0x21;
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                        *(undefined2 *)(iVar9 + 5),*(undefined2 *)(iVar9 + 7));
          FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x378,0x60d9);
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
        }
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x319,0x60d9);
    }
    FUN_3f51_23d7(local_10,pcStack_e,0x3ec);
    uVar12 = 1;
  }
  return uVar12;
}

