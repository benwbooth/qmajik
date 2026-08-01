/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2a2c at 354c:2a2c
 * Census entries: 2D5C:2A2C
 */


/* WARNING: Instruction at (ram,0x00031e0d) overlaps instruction at (ram,0x00031e0c)
    */
/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint __cdecl16far FUN_354c_2a2c(undefined4 param_1,undefined4 param_2)

{
  char *pcVar1;
  byte *pbVar2;
  int *piVar3;
  char cVar4;
  undefined4 uVar5;
  undefined1 extraout_AH;
  int iVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  char *pcVar11;
  char *pcVar12;
  uint uVar13;
  int iVar14;
  uint unaff_DI;
  undefined2 uVar15;
  uint uVar16;
  uint uVar17;
  undefined2 unaff_SS;
  bool bVar18;
  uint uStack_1e;
  uint uStack_1c;
  int iStack_e;
  char local_a;
  undefined1 uStack_9;
  int local_6;
  uint local_4;
  
  iStack_e = 0x4fe3;
  uVar16 = (uint)((ulong)param_1 >> 0x10);
  uVar13 = (uint)param_1;
  pcVar12 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar5 = *(undefined4 *)
           ((int)DAT_50ac_000a +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)(uVar13 + 0x2b) * 400 +
                   (uint)*(byte *)(uVar13 + 0x2c) * 8) * 4);
  uVar17 = (uint)((ulong)uVar5 >> 0x10);
  local_a = (char)uVar5;
  uStack_9 = (undefined1)((ulong)uVar5 >> 8);
  while (CONCAT11(uStack_9,local_a) != 0 || uVar17 != 0) {
    iVar14 = (uint)*(byte *)(CONCAT11(uStack_9,local_a) + 0x13) * 4;
    pcVar12 = (char *)s_long_knife_50ae_43f6 + 8;
    if (((char *)*(int *)(iVar14 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
       (*(int *)(iVar14 + 0x4187) + (uint)*(byte *)(CONCAT11(uStack_9,local_a) + 0x12) * 0xb ==
        0x3f4b)) break;
    iVar14 = (uint)*(byte *)(CONCAT11(uStack_9,local_a) + 0x13) * 4;
    pcVar12 = (char *)s_long_knife_50ae_43f6 + 8;
    if (((char *)*(int *)(iVar14 + 0x4189) == (char *)s_long_knife_50ae_43f6 + 8) &&
       (*(int *)(iVar14 + 0x4187) + (uint)*(byte *)(CONCAT11(uStack_9,local_a) + 0x12) * 0xb ==
        0x3f56)) break;
    uVar5 = *(undefined4 *)CONCAT22(uVar17,(undefined4 *)CONCAT11(uStack_9,local_a));
    uVar17 = (uint)((ulong)uVar5 >> 0x10);
    local_a = (char)uVar5;
    uStack_9 = (undefined1)((ulong)uVar5 >> 8);
  }
  if (CONCAT11(uStack_9,local_a) == 0 && uVar17 == 0) {
    return 0;
  }
  if (*(int *)(CONCAT11(uStack_9,local_a) + 8) < 5) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b();
  }
  uVar8 = FUN_174e_0573();
  iVar14 = FUN_31b3_00f9();
  uVar9 = uVar8 - 1;
  if (6 < uVar9) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b();
  }
  pcVar11 = pcVar12;
  switch(uVar9) {
  case 0:
    ((char *)s_you_can_see_again__5f81_05ae + 0xc)[uVar9 * 2 + uVar8] =
         ((char *)s_you_can_see_again__5f81_05ae + 0xc)[uVar9 * 2 + uVar8] + (char)pcVar12;
    if ((DAT_5057_0145 == uVar16) && (DAT_5057_0143 == uVar13)) {
      iVar14 = FUN_174e_0573();
      if (iVar14 < 6) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      }
    }
    else {
      uVar17 = DAT_5057_0145;
      iVar14 = FUN_174e_0573();
      if ((iVar14 < 6) && (iVar14 = FUN_141d_0ea1(), uVar17 != 0 || iVar14 != 0)) {
        FUN_2bbc_1498();
        FUN_1f48_005f();
        FUN_2bbc_14ca();
        FUN_2bbc_14ca();
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      }
    }
    if ((int)(uVar8 + 1) < 0) {
      iVar14 = 0;
    }
    else {
      iVar14 = (int)(uVar8 + 1) / 4;
    }
    piVar3 = (int *)((int)*(undefined4 *)(uVar13 + 0x14) + 0x10);
    *piVar3 = *piVar3 - iVar14;
    bVar18 = *(int *)((int)*(undefined4 *)(uVar13 + 0x14) + 0x10) < 0;
    if (bVar18) {
      FUN_1f48_1a4b();
    }
    return (uint)bVar18;
  case 1:
    pbVar2 = &stack0x26c4 + unaff_DI;
    *pbVar2 = *pbVar2 >> 3 | *pbVar2 << 5;
    while( true ) {
      FUN_1000_11c6();
      DAT_5057_0060 = (undefined1)param_1;
      FUN_4625_0d4c();
      for (local_4 = 1; (int)local_4 < 0x3e81; local_4 = local_4 + 1) {
      }
      FUN_1000_16bc();
      FUN_1000_11c6();
      DAT_5057_0060 = *(char *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2);
      if (DAT_5057_0060 != ' ') {
        FUN_4625_0d4c();
      }
      for (local_4 = 1; (int)local_4 < 0x3e81; local_4 = local_4 + 1) {
      }
      iVar14 = iVar14 + 1;
      if (2 < iVar14) break;
      FUN_1000_16bc();
    }
    return 0;
  case 2:
switchD_3000_803c_caseD_2:
    uVar15 = 0x6194;
    FUN_1000_16bc();
LAB_2de8_287f:
    do {
      uStack_1e = (int)param_2 - uVar8;
      uStack_1c = param_2._2_2_ - unaff_DI;
      uVar9 = (int)uStack_1e >> 0xf;
      iVar6 = (uStack_1e ^ uVar9) - uVar9;
      uVar10 = (int)uStack_1c >> 0xf;
      iVar7 = (uStack_1c ^ uVar10) - uVar10;
      pcVar11 = (char *)(uStack_1e * unaff_DI - uStack_1c * uVar8);
      if (iVar6 == iVar7) {
        iStack_e = 1;
      }
      if (iVar6 < iVar7) {
        iStack_e = 8;
      }
      if (iVar7 < iVar6) {
        iStack_e = 0x10;
      }
      if ((uStack_1e ^ uVar9) == uVar9) {
        iStack_e = 2;
      }
      if ((uStack_1c ^ uVar10) == uVar10) {
        iStack_e = 4;
      }
      while( true ) {
        if ((uStack_1e == 0) && (uStack_1c == 0)) {
          return 0;
        }
        uVar9 = iStack_e - 1;
        if (uVar9 < 0x10) break;
        bVar18 = false;
        iVar6 = FUN_31b3_1c30();
        if (((int)pcVar12 < iVar6) && (uVar17 == 0)) {
          bVar18 = true;
        }
        uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
        if ((bVar18) && (*(char *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) == ' ')) {
          pbVar2 = (byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1);
          *pbVar2 = *pbVar2 | 1;
        }
        pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
        uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
        if ((*(byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1) & 1) != 0) {
          if (bVar18) {
            uVar9 = FUN_1d01_0eef();
            local_a = (char)uVar9;
            iVar6 = FUN_141d_1a33();
            if (iVar6 == 0) {
LAB_2de8_2b47:
              *(char *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) = local_a;
            }
            else {
              if (uVar9 == 0x20) {
                uVar15 = 0x6194;
                pcVar11 = (char *)((ulong)((uVar8 - DAT_5057_0114) + 1) * (ulong)DAT_6194_098b >>
                                  0x10);
                FUN_1000_16bc();
                goto LAB_2de8_2c2e;
              }
              DAT_5057_0060 = local_a;
              if (uVar8 != uVar9) {
                FUN_1000_16bc();
                FUN_4625_0e55();
                goto LAB_2de8_2b47;
              }
            }
            pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
            uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
            pbVar2 = (byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1);
            *pbVar2 = *pbVar2 & 0xfe;
          }
          else {
            iVar6 = FUN_141d_1a33();
            uVar9 = DAT_5057_0112;
            uVar10 = uVar8;
            if (iVar6 != 0) {
              if (uVar8 != 0xdb) {
                FUN_1000_16bc();
                uVar10 = uVar9;
              }
              pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
              uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
              pbVar2 = (byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1);
              *pbVar2 = *pbVar2 & 0xfe;
            }
            if (uVar10 != 0xdb) {
              pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
              uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
              *(undefined1 *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) = 0x20;
            }
            bVar18 = true;
          }
        }
LAB_2de8_2c2e:
        if (!bVar18) {
          pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
          uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
          cVar4 = *(char *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2);
          if (((cVar4 != ' ') && (cVar4 != -0x25)) && (iVar6 = FUN_141d_1a33(), iVar6 != 0)) {
            *(undefined1 *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) = 0x20;
            uVar15 = 0x6194;
            pcVar11 = (char *)((ulong)((uVar8 - DAT_5057_0114) + 1) * (ulong)DAT_6194_098b >> 0x10);
            FUN_1000_16bc();
          }
        }
        if ((iVar14 == 0) && (iVar6 = FUN_1af5_1cb6(), iVar6 == 0)) {
          return 0;
        }
        uStack_1e = (int)param_2 - uVar8;
        uStack_1c = param_2._2_2_ - unaff_DI;
      }
      bVar18 = (int)uVar9 < 0;
      switch(uVar9) {
      case 0:
        goto LAB_354c_047a;
      case 1:
        s_no_monster_5f81_0058[8] = (char)uVar9;
        FUN_4625_0d4c();
        for (iVar6 = 0; iVar6 < 0x1389; iVar6 = iVar6 + 1) {
        }
        FUN_1000_16bc();
        FUN_1000_11c6();
        FUN_4625_0d4c();
        for (iVar6 = 0; iVar6 < 0x2711; iVar6 = iVar6 + 1) {
        }
        iVar6 = FUN_174e_0573();
        if (iVar6 < 4) {
          local_6._0_1_ = (char)iVar14;
          *(char *)(uVar13 + 10) = *(char *)(uVar13 + 10) - (char)local_6;
        }
        bVar18 = *(char *)(uVar13 + 10) == '\0';
        if (bVar18) {
          FUN_3bd6_000b();
        }
        return (uint)bVar18;
      case 2:
        bVar18 = false;
        uVar9 = uVar9 & 0x141d;
      case 0xf:
        *(int *)(uVar13 + 0x24) = *(int *)(uVar13 + 0x24) + CONCAT11((char)(uVar9 >> 8),-bVar18);
        FUN_141d_2521();
        FUN_141d_26de();
        if ((DAT_5057_0145 == uVar16) && (DAT_5057_0143 == uVar13)) {
          FUN_4f4a_0043();
        }
        else {
          FUN_1f48_005f();
          FUN_4f4a_0043();
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      default:
        uVar9 = uVar9 - *(byte *)(uVar13 + 0x2b);
        uVar17 = (int)uVar9 >> 0xf;
        if ((*(int *)((int)param_2 + 0x12) < (int)((uVar9 ^ uVar17) - uVar17)) ||
           (uVar17 = (uint)*(byte *)((int)*(undefined4 *)(uVar13 + 0xc) + 0x2c) -
                     (uint)*(byte *)(uVar13 + 0x2c), uVar9 = (int)uVar17 >> 0xf,
           *(int *)((int)param_2 + 0x12) < (int)((uVar17 ^ uVar9) - uVar9))) {
          FUN_141d_097d();
        }
        else {
          uVar17 = (uint)*(byte *)((int)*(undefined4 *)(uVar13 + 0xc) + 0x2b) -
                   (uint)*(byte *)(uVar13 + 0x2b);
          uVar9 = (int)uVar17 >> 0xf;
          if ((*(int *)((int)param_2 + 0x12) <= (int)((uVar17 ^ uVar9) - uVar9)) &&
             (uVar17 = (uint)*(byte *)((int)*(undefined4 *)(uVar13 + 0xc) + 0x2c) -
                       (uint)*(byte *)(uVar13 + 0x2c), uVar13 = (int)uVar17 >> 0xf,
             *(int *)((int)param_2 + 0x12) <= (int)((uVar17 ^ uVar13) - uVar13))) {
            FUN_3844_0008();
            return 1;
          }
          FUN_141d_097d();
        }
        FUN_3844_0cde();
        return 1;
      case 4:
        goto switchD_3000_07b6_caseD_4;
      case 5:
        piVar3 = (int *)(uVar9 * 2 + 0x12);
        *piVar3 = *piVar3 - iStack_e;
        local_4 = 0;
        local_6 = 0;
        while( true ) {
          if ((local_6 == 0 && local_4 == 0) || (iStack_e < 1)) {
            return 1;
          }
          if (iStack_e < *(int *)(local_6 + 0x12)) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b();
          }
          iStack_e = iStack_e - *(int *)(local_6 + 0x12);
          FUN_141d_2a22();
          if ((DAT_5057_0145 == uVar16) && (DAT_5057_0143 == uVar13)) break;
          local_4 = DAT_5057_0145;
          uVar17 = FUN_141d_0ea1();
          local_4 = local_4 | uVar17;
          if (local_4 != 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b();
          }
          local_6 = FUN_141d_2648();
        }
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      case 6:
        *(undefined1 *)((int)DAT_5057_013b + uVar9 * (int)pcVar11 + unaff_DI * 2) = (char)iStack_e;
        goto LAB_31b3_3516;
      case 7:
        uRam00064819 = uVar9;
        FUN_1000_16bc();
        iVar6 = ((unaff_DI - DAT_5057_0116) + 1) * DAT_6194_09a3;
        iStack_e = ((uVar8 - DAT_5057_0114) + 1) * DAT_6194_098b;
        FUN_4625_0e55();
        uVar17 = CONCAT11(extraout_AH,0x60);
        *(undefined1 *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) = 0x60;
        uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
        pbVar2 = (byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1);
        *pbVar2 = *pbVar2 & 0xfe;
        if (iVar6 == 0) {
          uVar15 = (undefined2)((ulong)DAT_5057_013b >> 0x10);
          cVar4 = *(char *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2);
          if ((cVar4 != ' ') && (cVar4 != -0x25)) goto code_r0x0003068b;
        }
        break;
      case 8:
        goto switchD_3000_07b6_caseD_8;
      case 10:
        do {
          if ((uVar8 == 0) ||
             (*(byte *)((int)*(undefined4 *)(uVar13 + 0x14) + 1) <=
              *(byte *)((int)*(undefined4 *)(uVar13 + 0x14) + 7))) {
            return 0;
          }
          pcVar1 = (char *)((int)*(undefined4 *)(uVar13 + 0x14) + 7);
          *pcVar1 = *pcVar1 + '\x01';
          uVar8 = uVar8 - 1;
        } while ((DAT_5057_0145 != uVar16) || (DAT_5057_0143 != uVar13));
        goto switchD_3000_07b6_caseD_4;
      case 0xb:
        iVar14 = FUN_141d_2648();
        if (pcVar11 != (char *)0x0 || iVar14 != 0) {
          if ((DAT_5057_0135._2_2_ == DAT_5057_0145) && ((uint)DAT_5057_0135 == DAT_5057_0143)) {
            FUN_4f4a_0043();
            if (uVar8 == 0x7d) {
              FUN_2bbc_14ca();
            }
            else {
              FUN_2bbc_14ca();
            }
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b();
          }
          piVar3 = (int *)((int)*(undefined4 *)(uVar13 + 0x14) + 0x10);
          *piVar3 = *piVar3 - (*(int *)((int)*(undefined4 *)(uVar13 + 0x14) + 0x10) / 6 + 1);
          if (*(int *)((int)*(undefined4 *)(uVar13 + 0x14) + 0x10) < 0) {
                    /* WARNING: Subroutine does not return */
            FUN_174e_030b();
          }
        }
        return 0;
      case 0xc:
                    /* WARNING: Bad instruction - Truncating control flow here */
        halt_baddata();
      case 0xd:
                    /* WARNING: Bad instruction - Truncating control flow here */
        halt_baddata();
      case 0xe:
        iVar14 = FUN_141d_2521();
        local_a = (char)pcVar11;
        uStack_9 = (undefined1)((uint)pcVar11 >> 8);
        *(uint *)(iVar14 + 0xc) = *(uint *)(iVar14 + 0xc) | 1;
        FUN_3bd6_1b84();
        FUN_31b3_00f9();
        FUN_31b3_01cb();
        FUN_3f51_3481();
        iVar14 = FUN_3bd6_2237();
        *(int *)(uVar13 + 0x24) = *(int *)(uVar13 + 0x24) + iVar14;
        return 1;
      }
    } while( true );
  case 4:
    if ((int)uVar13 < 0) {
      uVar13 = 0;
    }
    if (99 < (int)uVar13) {
      uVar13 = 99;
    }
    return uVar13;
  case 5:
    if ((DAT_5057_0135._2_2_ == uVar16) && ((uint)DAT_5057_0135 == uVar13)) {
      if ((DAT_5057_0145 == uVar16) &&
         ((DAT_5057_0143 == uVar13 &&
          (uVar17 = DAT_5057_0145, iVar14 = FUN_141d_2648(), uVar17 != 0 || iVar14 != 0)))) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b();
      }
    }
    uVar8 = (uint)*(byte *)(uVar13 + 0x2b);
    unaff_DI = (uint)*(byte *)(uVar13 + 0x2c);
    FUN_4625_1249();
    FUN_1af5_107b();
    if ((DAT_5057_0145 != uVar16) || (DAT_5057_0143 != uVar13)) {
LAB_31b3_3516:
      pbVar2 = (byte *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2 + 1);
      *pbVar2 = *pbVar2 | 1;
      do {
        do {
          FUN_174e_0573();
          FUN_174e_0573();
          iVar14 = FUN_4eb8_0006();
        } while (iVar14 < 10);
        iVar14 = FUN_4eb8_0006();
      } while (((iVar14 < 10) || (iVar14 = FUN_174e_2374(), iVar14 == 0)) ||
              (iVar14 = FUN_1af5_1b6a(), iVar14 == 0));
      *(byte *)(uVar13 + 0x30) = *(byte *)(uVar13 + 0x30) & 0xfb;
      FUN_1af5_1f73();
      if ((DAT_5057_0145 == uVar16) && (DAT_5057_0143 == uVar13)) {
        iVar14 = FUN_141d_19e1();
        if (iVar14 == 0) {
          FUN_141d_153a();
        }
        FUN_2de8_2d71();
      }
      return 1;
    }
    FUN_1000_11c6();
    uVar9 = FUN_1d01_0eef();
    iVar14 = FUN_141d_1a33();
    if (iVar14 == 0) goto LAB_31b3_34e9;
    FUN_1000_16bc();
    uVar9 = uVar9 & 0xff;
    pcVar11 = (char *)s_broad_sword_50ae_43a2 + 5;
    break;
  case 6:
    FUN_4eb9_000d();
LAB_354c_047a:
    FUN_141d_2521();
    FUN_31b3_00f9();
    FUN_31b3_01cb();
    FUN_141d_26de();
    *(undefined2 *)(uVar13 + 0x12) = 0;
    *(undefined2 *)(uVar13 + 0x10) = 0;
    FUN_3f51_41f9();
    pbVar2 = (byte *)((int)DAT_5057_013b + (uint)*(byte *)(uVar13 + 0x2b) * 100 +
                      (uint)*(byte *)(uVar13 + 0x2c) * 2 + 1);
    *pbVar2 = *pbVar2 | 1;
    return 1;
  }
switchD_3000_07b6_caseD_8:
  *(undefined1 *)((int)(undefined2 *)&DAT_4fe3_005f + 1) = (char)uVar9;
  FUN_4625_0d4c();
LAB_31b3_34e9:
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b();
code_r0x0003068b:
  iStack_e = 0x692;
  iVar6 = FUN_141d_1a33();
  uVar17 = unaff_DI;
  if (iVar6 != 0) goto code_r0x00030698;
  goto LAB_2de8_287f;
code_r0x00030698:
  *(undefined1 *)((int)DAT_5057_013b + uVar8 * 100 + unaff_DI * 2) = 0x20;
  uVar17 = 0;
  goto switchD_3000_803c_caseD_2;
switchD_3000_07b6_caseD_4:
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b();
}

