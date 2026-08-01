/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_1a4b at 1f48:1a4b
 * Census entries: 1758:1A4B
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __cdecl16far FUN_1f48_1a4b(undefined4 param_1)

{
  uint *puVar1;
  int *piVar2;
  byte *pbVar3;
  uint uVar4;
  undefined4 uVar5;
  undefined4 *puVar6;
  int iVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  undefined2 uVar13;
  int iVar14;
  undefined2 uVar15;
  int local_16;
  undefined4 local_12;
  undefined4 *local_e;
  int iStack_c;
  
  iVar12 = (int)((ulong)param_1 >> 0x10);
  iVar9 = (int)param_1;
  if ((*(byte *)(iVar9 + 0x2d) & 0x80) == 0) {
    if ((DAT_5057_0145 == iVar12) && (DAT_5057_0143 == iVar9)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x4378,(char *)s_crow_feather_50ae_4919 + 0xc);
    }
    if (((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) &&
       (*(int *)(iVar9 + 0xc) == 0 && *(int *)(iVar9 + 0xe) == 0)) {
      uVar13 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x14) >> 0x10);
      iVar10 = (int)*(undefined4 *)(iVar9 + 0x14);
      iVar7 = *(int *)(iVar10 + 0x16);
      uVar4 = *(uint *)(iVar10 + 0x14);
      uVar13 = (undefined2)((ulong)*(undefined4 *)((int)DAT_5057_0135 + 0x14) >> 0x10);
      iVar10 = (int)*(undefined4 *)((int)DAT_5057_0135 + 0x14);
      puVar1 = (uint *)(iVar10 + 0x14);
      uVar8 = *puVar1;
      *puVar1 = *puVar1 + uVar4;
      piVar2 = (int *)(iVar10 + 0x16);
      *piVar2 = *piVar2 + iVar7 + (uint)CARRY2(uVar8,uVar4);
      FUN_4874_01e4((int)DAT_5057_0135,DAT_5057_0135._2_2_,0x4fe3);
      FUN_1f48_1724((int)DAT_5057_0135,DAT_5057_0135._2_2_);
    }
    if (((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((int)DAT_5057_0135 == DAT_5057_0143)) &&
       (*(int *)(iVar9 + 0xc) != 0 || *(int *)(iVar9 + 0xe) != 0)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x43af,(char *)s_crow_feather_50ae_4919 + 0xc);
    }
    iVar7 = DAT_5057_0135._2_2_;
    FUN_2bbc_1498(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x43cc,
                  (char *)s_crow_feather_50ae_4919 + 0xc);
    uVar13 = FUN_2de8_165f(iVar9,iVar12);
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,uVar13,iVar7);
    iVar10 = FUN_174e_0573(7);
    iVar10 = (iVar10 + -1) * 4;
    FUN_2bbc_14ca(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar10 + 0x3592),*(undefined2 *)(iVar10 + 0x3594));
    uVar13 = (undefined2)((ulong)_DAT_5057_0143 >> 0x10);
    iVar10 = FUN_141d_0ea1(*(undefined1 *)((int)_DAT_5057_0143 + 0x2b),
                           *(undefined1 *)((int)_DAT_5057_0143 + 0x2c),*(undefined1 *)(iVar9 + 0x2b)
                           ,*(undefined1 *)(iVar9 + 0x2c));
    if (iVar7 != 0 || iVar10 != 0) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
    }
    FUN_4874_01e4(DAT_5057_0143,DAT_5057_0145);
    if ((*(char *)(iVar9 + 0x27) == '\0') && (*(char *)(iVar9 + 0x26) == '\x11')) {
      pbVar3 = (byte *)((int)_DAT_5057_0143 + 0x30);
      *pbVar3 = *pbVar3 & 0xfb;
    }
    if (*(int *)(iVar9 + 0x18) != 0 || *(int *)(iVar9 + 0x1a) != 0) {
      FUN_1af5_032c(*(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c),
                    *(undefined2 *)(iVar9 + 0x18),*(undefined2 *)(iVar9 + 0x1a));
      *(undefined2 *)(iVar9 + 0x1a) = 0;
      *(undefined2 *)(iVar9 + 0x18) = 0;
    }
    if (*(int *)(iVar9 + 0x1c) != 0 || *(int *)(iVar9 + 0x1e) != 0) {
      local_12 = (undefined4 *)*(undefined4 *)(iVar9 + 0x1c);
      for (iVar7 = 0; iVar7 < 0x10; iVar7 = iVar7 + 1) {
        iVar14 = (int)((ulong)*local_12 >> 0x10);
        iVar10 = (int)*local_12;
        uVar13 = (undefined2)((ulong)local_12 >> 0x10);
        if (iVar10 != 0 || iVar14 != 0) {
          if (((iVar7 == 0) &&
              (uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10),
              iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c), *(int *)(iVar11 + 6) == iVar14)) &&
             (*(int *)(iVar11 + 4) == iVar10)) {
            uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
            iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c);
            *(undefined2 *)(iVar11 + 6) = 0;
            *(undefined2 *)(iVar11 + 4) = 0;
          }
          if (((iVar7 == 1) &&
              (uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10),
              iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c), *(int *)(iVar11 + 10) == iVar14)) &&
             (*(int *)(iVar11 + 8) == iVar10)) {
            uVar15 = (undefined2)((ulong)*(undefined4 *)(iVar9 + 0x1c) >> 0x10);
            iVar11 = (int)*(undefined4 *)(iVar9 + 0x1c);
            *(undefined2 *)(iVar11 + 10) = 0;
            *(undefined2 *)(iVar11 + 8) = 0;
          }
          FUN_1af5_032c(*(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c),iVar10,iVar14);
          *(undefined2 *)((int)(undefined4 *)local_12 + 2) = 0;
          *(undefined2 *)local_12 = 0;
        }
        local_12 = (undefined4 *)CONCAT22(uVar13,(undefined4 *)local_12 + 1);
      }
    }
    uVar5 = *(undefined4 *)((uint)*(byte *)(iVar9 + 0x27) * 0xc + 0x3144);
    uVar8 = 0;
    if ((*(byte *)((int)uVar5 + (uint)*(byte *)(iVar9 + 0x26) * 0x32 + 0x21) & 4) == 0) {
      uVar8 = (uint)*(byte *)(iVar9 + 0x28) % 9;
      FUN_1d01_172c(*(undefined1 *)(iVar9 + 0x28),*(byte *)(iVar9 + 0x28) / 9 + 1,
                    *(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c));
    }
    local_16 = 0;
    iVar7 = FUN_174e_0573(0x14);
    puVar6 = DAT_5057_013f;
    if ((iVar7 < 8) &&
       (local_16 = FUN_1d01_17b6(0,0,0,*(undefined1 *)(iVar9 + 0x28),0,0xffff),
       puVar6 = DAT_5057_013f, local_16 != 0 || uVar8 != 0)) {
      FUN_1d01_117a(local_16,uVar8,0x8d,*(undefined1 *)(iVar9 + 0x27),*(undefined1 *)(iVar9 + 0x26),
                    0,0);
      FUN_1af5_1e4d(*(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c),local_16,uVar8);
      puVar6 = DAT_5057_013f;
    }
    while( true ) {
      local_e = (undefined4 *)puVar6;
      iStack_c = (int)((ulong)puVar6 >> 0x10);
      if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
      if ((*(int *)((int)local_e + 0x12) == iVar12) && (*(int *)(local_e + 4) == iVar9)) {
        *(undefined2 *)((int)local_e + 0x12) = 0;
        *(undefined2 *)(local_e + 4) = 0;
      }
      iVar7 = *(int *)((int)local_e + 0xe);
      if ((iVar7 == iVar12) && (*(int *)(local_e + 3) == iVar9)) {
        *(undefined2 *)((int)local_e + 0xe) = 0;
        *(undefined2 *)(local_e + 3) = 0;
        iVar10 = FUN_141d_2648(*(undefined2 *)(local_e + 2),*(undefined2 *)((int)local_e + 10),0x58)
        ;
        if (iVar10 == 0 && iVar7 == 0) {
                    /* WARNING: Subroutine does not return */
          FUN_174e_030b(0x43d1,(char *)s_crow_feather_50ae_4919 + 0xc);
        }
        FUN_141d_2a22(local_e,iStack_c,iVar10,iVar7);
        iVar10 = FUN_141d_2648(*(undefined2 *)(local_e + 2),*(undefined2 *)((int)local_e + 10),0x59)
        ;
        if (iVar10 != 0 || iVar7 != 0) {
          FUN_141d_2a22(local_e,iStack_c,iVar10,iVar7);
        }
        iVar10 = FUN_141d_2648(*(undefined2 *)(local_e + 2),*(undefined2 *)((int)local_e + 10),0x81)
        ;
        if (iVar10 != 0 || iVar7 != 0) {
          FUN_141d_2a22(local_e,iStack_c,iVar10,iVar7);
        }
      }
      puVar6 = (undefined4 *)*puVar6;
    }
    FUN_1f48_1f8c(iVar9,iVar12);
    FUN_1af5_14ff(*(undefined1 *)(iVar9 + 0x2b),*(undefined1 *)(iVar9 + 0x2c));
  }
  else {
    local_16 = 0;
  }
  return local_16;
}

